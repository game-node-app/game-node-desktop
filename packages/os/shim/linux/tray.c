/* A StatusNotifierItem with a menu, drawn by the desktop's own panel, and its notifications. */
#include "../work.h"

#include <gio/gio.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static const char xml[] =
    "<node><interface name='org.kde.StatusNotifierItem'>"
    "<property name='Category' type='s' access='read'/><property name='Id' type='s' access='read'/>"
    "<property name='Title' type='s' access='read'/><property name='Status' type='s' access='read'/>"
    "<property name='IconName' type='s' access='read'/><property name='IconThemePath' type='s' access='read'/>"
    "<property name='IconPixmap' type='a(iiay)' access='read'/>"
    "<property name='ToolTip' type='(sa(iiay)ss)' access='read'/>"
    "<property name='ItemIsMenu' type='b' access='read'/><property name='Menu' type='o' access='read'/>"
    "<method name='Activate'><arg type='i' direction='in'/><arg type='i' direction='in'/></method>"
    "<method name='SecondaryActivate'><arg type='i' direction='in'/><arg type='i' direction='in'/></method>"
    "<method name='ContextMenu'><arg type='i' direction='in'/><arg type='i' direction='in'/></method>"
    "<method name='Scroll'><arg type='i' direction='in'/><arg type='s' direction='in'/></method>"
    "</interface><interface name='com.canonical.dbusmenu'>"
    "<property name='Version' type='u' access='read'/><property name='Status' type='s' access='read'/>"
    "<property name='TextDirection' type='s' access='read'/><property name='IconThemePath' type='as' access='read'/>"
    "<method name='GetLayout'><arg type='i' direction='in'/><arg type='i' direction='in'/><arg type='as' direction='in'/>"
    "<arg type='u' direction='out'/><arg type='(ia{sv}av)' direction='out'/></method>"
    "<method name='GetGroupProperties'><arg type='ai' direction='in'/><arg type='as' direction='in'/>"
    "<arg type='a(ia{sv})' direction='out'/></method>"
    "<method name='GetProperty'><arg type='i' direction='in'/><arg type='s' direction='in'/><arg type='v' direction='out'/></method>"
    "<method name='Event'><arg type='i' direction='in'/><arg type='s' direction='in'/><arg type='v' direction='in'/>"
    "<arg type='u' direction='in'/></method>"
    "<method name='EventGroup'><arg type='a(isvu)' direction='in'/><arg type='ai' direction='out'/></method>"
    "<method name='AboutToShow'><arg type='i' direction='in'/><arg type='b' direction='out'/></method>"
    "<signal name='LayoutUpdated'><arg type='u'/><arg type='i'/></signal></interface></node>";

/* The numbers of the menu lines. A game has GAME plus its own number, which the app never gives to another one. */
enum { OPEN = 1, QUIT = 2, RUNNING = 3, LINE = 4, GAME = 100 };
enum { GAMES = 5, LABEL = 512, MENU_ROWS = GAMES + 5 };

struct game { int number; char label[LABEL]; };

static struct {
    uint8_t pixels[64 * 64 * 4];
    int side;
    char title[64], open[128], quit[128], running[LABEL];
    struct game games[GAMES];
} tray;

static GMainContext *tray_context;
static GDBusConnection *tray_bus;
static guint tray_revision = 1;

static void event_name(const char *name) { gnos_event_push(name, strlen(name)); }

static GVariant *icon(void) {
    GVariantBuilder b;
    g_variant_builder_init(&b, G_VARIANT_TYPE("a(iiay)"));
    g_variant_builder_add(&b, "(ii@ay)", tray.side, tray.side,
                          g_variant_new_fixed_array(G_VARIANT_TYPE_BYTE, tray.pixels, (gsize)(tray.side * tray.side * 4), 1));
    return g_variant_builder_end(&b);
}

static GVariant *item_props(int id) {
    GVariantBuilder b;
    g_variant_builder_init(&b, G_VARIANT_TYPE("a{sv}"));
    if (id == OPEN) g_variant_builder_add(&b, "{sv}", "label", g_variant_new_string(tray.open));
    if (id == QUIT) g_variant_builder_add(&b, "{sv}", "label", g_variant_new_string(tray.quit));
    if (id == RUNNING) {
        g_variant_builder_add(&b, "{sv}", "label", g_variant_new_string(tray.running));
        g_variant_builder_add(&b, "{sv}", "enabled", g_variant_new_boolean(FALSE));
    }
    if (id == LINE) g_variant_builder_add(&b, "{sv}", "type", g_variant_new_string("separator"));
    for (int n = 0; n < GAMES; n++)
        if (tray.games[n].number > 0 && id == GAME + tray.games[n].number)
            g_variant_builder_add(&b, "{sv}", "label", g_variant_new_string(tray.games[n].label));
    if (id == 0) g_variant_builder_add(&b, "{sv}", "children-display", g_variant_new_string("submenu"));
    return g_variant_builder_end(&b);
}

/* The lines of the menu from top to bottom. */
static int menu_rows(int rows[MENU_ROWS]) {
    int count = 0;
    if (tray.running[0] != 0) rows[count++] = RUNNING;
    for (int n = 0; n < GAMES; n++)
        if (tray.games[n].number > 0) rows[count++] = GAME + tray.games[n].number;
    if (count > 0) rows[count++] = LINE;
    rows[count++] = OPEN;
    rows[count++] = QUIT;
    return count;
}

/* The panel can still show an older menu, so a game does not have to be in the list any more. */
static void clicked(int id) {
    if (id == OPEN) event_name("show");
    if (id == QUIT) event_name("quit");
    if (id > GAME) {
        char line[32];
        snprintf(line, sizeof line, "play %d", id - GAME);
        event_name(line);
    }
}

static void on_call(GDBusConnection *bus, const char *sender, const char *path, const char *iface, const char *method,
                    GVariant *args, GDBusMethodInvocation *call, gpointer data) {
    (void)bus, (void)sender, (void)path, (void)iface, (void)data;
    if (strcmp(method, "Activate") == 0 || strcmp(method, "SecondaryActivate") == 0) {
        event_name("show");
    } else if (strcmp(method, "GetLayout") == 0) {
        GVariantBuilder rows;
        g_variant_builder_init(&rows, G_VARIANT_TYPE("av"));
        int ids[MENU_ROWS];
        int count = menu_rows(ids);
        for (int n = 0; n < count; n++)
            g_variant_builder_add(&rows, "v", g_variant_new("(i@a{sv}av)", ids[n], item_props(ids[n]), NULL));
        g_dbus_method_invocation_return_value(call, g_variant_new("(u(i@a{sv}av))", tray_revision, 0, item_props(0), &rows));
        return;
    } else if (strcmp(method, "GetGroupProperties") == 0) {
        GVariantBuilder rows;
        g_variant_builder_init(&rows, G_VARIANT_TYPE("a(ia{sv})"));
        int ids[MENU_ROWS];
        int count = menu_rows(ids);
        g_variant_builder_add(&rows, "(i@a{sv})", 0, item_props(0));
        for (int n = 0; n < count; n++) g_variant_builder_add(&rows, "(i@a{sv})", ids[n], item_props(ids[n]));
        g_dbus_method_invocation_return_value(call, g_variant_new("(a(ia{sv}))", &rows));
        return;
    } else if (strcmp(method, "GetProperty") == 0) {
        g_dbus_method_invocation_return_value(call, g_variant_new("(v)", g_variant_new_string("")));
        return;
    } else if (strcmp(method, "Event") == 0) {
        int id = 0;
        const char *kind = "";
        g_variant_get(args, "(i&svu)", &id, &kind, NULL, NULL);
        if (strcmp(kind, "clicked") == 0) clicked(id);
    } else if (strcmp(method, "EventGroup") == 0) {
        GVariantIter *list = NULL;
        int id = 0;
        const char *kind = "";
        g_variant_get(args, "(a(isvu))", &list);
        while (g_variant_iter_next(list, "(i&svu)", &id, &kind, NULL, NULL))
            if (strcmp(kind, "clicked") == 0) clicked(id);
        g_variant_iter_free(list);
        g_dbus_method_invocation_return_value(call, g_variant_new("(ai)", NULL));
        return;
    } else if (strcmp(method, "AboutToShow") == 0) {
        g_dbus_method_invocation_return_value(call, g_variant_new("(b)", FALSE));
        return;
    }
    g_dbus_method_invocation_return_value(call, NULL);
}

static GVariant *on_get(GDBusConnection *bus, const char *sender, const char *path, const char *iface, const char *name,
                        GError **error, gpointer data) {
    (void)bus, (void)sender, (void)path, (void)error, (void)data;
    if (strcmp(iface, "com.canonical.dbusmenu") == 0) {
        if (strcmp(name, "Version") == 0) return g_variant_new_uint32(3);
        if (strcmp(name, "Status") == 0) return g_variant_new_string("normal");
        if (strcmp(name, "TextDirection") == 0) return g_variant_new_string("ltr");
        return g_variant_new_strv(NULL, 0);
    }
    if (strcmp(name, "Category") == 0) return g_variant_new_string("ApplicationStatus");
    if (strcmp(name, "Id") == 0) return g_variant_new_string("gamenode");
    if (strcmp(name, "Title") == 0) return g_variant_new_string(tray.title);
    if (strcmp(name, "Status") == 0) return g_variant_new_string("Active");
    if (strcmp(name, "IconPixmap") == 0) return icon();
    if (strcmp(name, "ToolTip") == 0) return g_variant_new("(s@a(iiay)ss)", "", icon(), tray.title, "");
    if (strcmp(name, "ItemIsMenu") == 0) return g_variant_new_boolean(FALSE);
    if (strcmp(name, "Menu") == 0) return g_variant_new_object_path("/MenuBar");
    return g_variant_new_string("");
}

static const GDBusInterfaceVTable table = {on_call, on_get, NULL, {0}};
static char bus_name[64];

static void on_watcher(GDBusConnection *bus, const char *name, const char *owner, gpointer data) {
    (void)name, (void)owner, (void)data;
    g_dbus_connection_call(bus, "org.kde.StatusNotifierWatcher", "/StatusNotifierWatcher",
                           "org.kde.StatusNotifierWatcher", "RegisterStatusNotifierItem", g_variant_new("(s)", bus_name),
                           NULL, G_DBUS_CALL_FLAGS_NONE, -1, NULL, NULL, NULL);
    event_name("tray on");
}

static void on_no_watcher(GDBusConnection *bus, const char *name, gpointer data) {
    (void)bus, (void)name, (void)data;
    event_name("tray off");
}

/* --- notifications ---------------------------------------------------------------------------- */

#define NOTES "org.freedesktop.Notifications"
#define NOTES_PATH "/org/freedesktop/Notifications"

/* The last message; the next one takes its place. Only the thread of the tray uses it. */
static guint32 note_id;

static void on_noted(GObject *bus, GAsyncResult *result, gpointer data) {
    (void)data;
    GVariant *out = g_dbus_connection_call_finish(G_DBUS_CONNECTION(bus), result, NULL);
    if (out == NULL) return;
    if (g_variant_is_of_type(out, G_VARIANT_TYPE("(u)"))) g_variant_get(out, "(u)", &note_id);
    g_variant_unref(out);
}

static void on_note_action(GDBusConnection *bus, const char *sender, const char *path, const char *iface, const char *name,
                           GVariant *args, gpointer data) {
    (void)bus, (void)sender, (void)path, (void)iface, (void)name, (void)data;
    guint32 id = 0;
    const char *action = "";
    if (!g_variant_is_of_type(args, G_VARIANT_TYPE("(us)"))) return;
    g_variant_get(args, "(u&s)", &id, &action);
    if (id != 0 && id == note_id && strcmp(action, "default") == 0) event_name("recap");
}

struct note { char title[256], text[512]; };

static gboolean show_note(gpointer data) {
    struct note *next = data;
    if (tray_bus == NULL) return G_SOURCE_REMOVE;
    GVariantBuilder actions, hints;
    g_variant_builder_init(&actions, G_VARIANT_TYPE("as"));
    g_variant_builder_add(&actions, "s", "default");
    g_variant_builder_add(&actions, "s", tray.open);
    g_variant_builder_init(&hints, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&hints, "{sv}", "desktop-entry", g_variant_new_string("gamenode"));
    g_dbus_connection_call(tray_bus, NOTES, NOTES_PATH, NOTES, "Notify",
                           g_variant_new("(susssasa{sv}i)", "GameNode", note_id, "", next->title, next->text, &actions, &hints, -1),
                           G_VARIANT_TYPE("(u)"), G_DBUS_CALL_FLAGS_NONE, -1, NULL, on_noted, NULL);
    return G_SOURCE_REMOVE;
}

static void run_tray(void *data) {
    (void)data;
    GMainContext *context = g_main_context_new();
    g_atomic_pointer_set(&tray_context, context);
    g_main_context_push_thread_default(context);
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
    if (bus == NULL) {
        event_name("tray off");
        return;
    }
    tray_bus = bus;
    g_dbus_connection_set_exit_on_close(bus, FALSE);
    GDBusNodeInfo *info = g_dbus_node_info_new_for_xml(xml, NULL);
    g_dbus_connection_register_object(bus, "/StatusNotifierItem", info->interfaces[0], &table, NULL, NULL, NULL);
    g_dbus_connection_register_object(bus, "/MenuBar", info->interfaces[1], &table, NULL, NULL, NULL);
    snprintf(bus_name, sizeof bus_name, "org.kde.StatusNotifierItem-%d-1", (int)getpid());
    g_bus_own_name_on_connection(bus, bus_name, G_BUS_NAME_OWNER_FLAGS_NONE, NULL, NULL, NULL, NULL);
    g_dbus_connection_signal_subscribe(bus, NOTES, NOTES, "ActionInvoked", NOTES_PATH, NULL, G_DBUS_SIGNAL_FLAGS_NONE,
                                       on_note_action, NULL, NULL);
    g_bus_watch_name_on_connection(bus, "org.kde.StatusNotifierWatcher", G_BUS_NAME_WATCHER_FLAGS_NONE, on_watcher,
                                   on_no_watcher, NULL, NULL);
    for (;;) g_main_context_iteration(context, TRUE);
}

static void put(char *to, size_t room, const uint8_t *text, size_t len) {
    if (len >= room) {
        len = room - 1;
        while (len > 0 && (text[len] & 0xC0) == 0x80) len--; /* no half letters */
    }
    memcpy(to, text, len);
    to[len] = 0;
}

/* `pixels` are square RGBA rows. Menu clicks arrive as the events "show", "quit" and "play" with a number. */
int32_t gnos_tray(const uint8_t *pixels, size_t pixels_len, uint32_t side, const uint8_t *title, size_t title_len,
                  const uint8_t *open, size_t open_len, const uint8_t *quit, size_t quit_len) {
    if (side == 0 || side > 64 || pixels_len != (size_t)side * side * 4 || tray.side != 0) return GNOS_ERR_FAILED;
    for (size_t at = 0; at < pixels_len; at += 4) {
        tray.pixels[at] = pixels[at + 3]; /* ARGB in network order */
        memcpy(tray.pixels + at + 1, pixels + at, 3);
    }
    tray.side = (int)side;
    put(tray.title, sizeof tray.title, title, title_len);
    put(tray.open, sizeof tray.open, open, open_len);
    put(tray.quit, sizeof tray.quit, quit, quit_len);
    return gnos_thread(run_tray, NULL) ? GNOS_OK : GNOS_ERR_FAILED;
}

struct tray_text { char title[64], open[128], quit[128], running[LABEL]; struct game games[GAMES]; };

/* `games` has a number, a tab and a label in each line. */
static void put_games(struct game *to, const uint8_t *text, size_t len) {
    size_t at = 0;
    for (int n = 0; n < GAMES && at < len; n++) {
        int number = 0;
        while (at < len && text[at] >= '0' && text[at] <= '9' && number < 100000000) number = number * 10 + (text[at++] - '0');
        size_t from = at < len && text[at] == '\t' ? at + 1 : at;
        while (at < len && text[at] != '\n') at++;
        to[n].number = number;
        put(to[n].label, sizeof to[n].label, text + from, at - from);
        at++;
    }
}

static gboolean set_text(gpointer data) {
    struct tray_text *next = data;
    memcpy(tray.title, next->title, sizeof tray.title);
    memcpy(tray.open, next->open, sizeof tray.open);
    memcpy(tray.quit, next->quit, sizeof tray.quit);
    memcpy(tray.running, next->running, sizeof tray.running);
    memcpy(tray.games, next->games, sizeof tray.games);
    tray_revision++;
    if (tray_bus != NULL) {
        g_dbus_connection_emit_signal(tray_bus, NULL, "/StatusNotifierItem", "org.kde.StatusNotifierItem", "NewTitle", NULL, NULL);
        g_dbus_connection_emit_signal(tray_bus, NULL, "/StatusNotifierItem", "org.kde.StatusNotifierItem", "NewToolTip", NULL, NULL);
        g_dbus_connection_emit_signal(tray_bus, NULL, "/MenuBar", "com.canonical.dbusmenu", "LayoutUpdated",
                                      g_variant_new("(ui)", tray_revision, 0), NULL);
    }
    return G_SOURCE_REMOVE;
}

void gnos_tray_text(const uint8_t *title, size_t title_len, const uint8_t *running, size_t running_len, const uint8_t *games,
                    size_t games_len, const uint8_t *open, size_t open_len, const uint8_t *quit, size_t quit_len) {
    GMainContext *context = g_atomic_pointer_get(&tray_context);
    if (context == NULL) return;
    struct tray_text *next = g_new0(struct tray_text, 1);
    put(next->title, sizeof next->title, title, title_len);
    put(next->open, sizeof next->open, open, open_len);
    put(next->quit, sizeof next->quit, quit, quit_len);
    put(next->running, sizeof next->running, running, running_len);
    put_games(next->games, games, games_len);
    GSource *source = g_idle_source_new();
    g_source_set_callback(source, set_text, next, g_free);
    g_source_attach(source, context);
    g_source_unref(source);
}

void gnos_notify(const uint8_t *title, size_t title_len, const uint8_t *text, size_t text_len) {
    GMainContext *context = g_atomic_pointer_get(&tray_context);
    if (context == NULL) return;
    struct note *next = g_new0(struct note, 1);
    put(next->title, sizeof next->title, title, title_len);
    put(next->text, sizeof next->text, text, text_len);
    GSource *source = g_idle_source_new();
    g_source_set_callback(source, show_note, next, g_free);
    g_source_attach(source, context);
    g_source_unref(source);
}

/* The panel removes the item when this process ends. */
void gnos_tray_end(void) {}

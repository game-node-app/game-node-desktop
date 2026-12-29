/* Linux: Secret Service and portal calls over D-Bus, processes and the single-instance socket. */
#include "../work.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <gio/gio.h>
#include <gio/gunixfdlist.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <unistd.h>

/* --- Secret Service --------------------------------------------------------------------------- */

#define SECRETS "org.freedesktop.secrets"
#define SECRETS_PATH "/org/freedesktop/secrets"
#define SERVICE "org.freedesktop.Secret.Service"
#define CALL_MS 15000

static GVariant *secrets_call(GDBusConnection *bus, const char *path, const char *iface, const char *method,
                              GVariant *args, const char *reply, GError **error) {
    return g_dbus_connection_call_sync(bus, SECRETS, path, iface, method, args,
                                       reply != NULL ? G_VARIANT_TYPE(reply) : NULL, G_DBUS_CALL_FLAGS_NONE, CALL_MS,
                                       NULL, error);
}

static GVariant *bus_call(GDBusConnection *bus, const char *method, GVariant *args, const char *reply) {
    return g_dbus_connection_call_sync(bus, "org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", method,
                                       args, G_VARIANT_TYPE(reply), G_DBUS_CALL_FLAGS_NONE, CALL_MS, NULL, NULL);
}

/* The program that is the Secret Service now; NULL when there is none. The caller frees it. */
static char *secrets_owner(GDBusConnection *bus) {
    GVariant *r = bus_call(bus, "GetNameOwner", g_variant_new("(s)", SECRETS), "(s)");
    if (r == NULL) return NULL;
    char *owner = NULL;
    g_variant_get(r, "(s)", &owner);
    g_variant_unref(r);
    return owner;
}

static int secrets_running(GDBusConnection *bus) {
    char *owner = secrets_owner(bus);
    g_free(owner);
    return owner != NULL;
}

static int can_activate(GDBusConnection *bus, const char *name) {
    GVariant *r = bus_call(bus, "ListActivatableNames", NULL, "(as)");
    if (r == NULL) return 0;
    const char **names = NULL;
    g_variant_get(r, "(^a&s)", &names);
    int found = g_strv_contains(names, name);
    g_free(names);
    g_variant_unref(r);
    return found;
}

/* KWallet is the Secret Service of Plasma, but the bus can start it only by this other name. */
#define KWALLET "org.kde.secretservicecompat"
#define KWALLET_MS 3000

/* Whether there is a Secret Service. At the start of a Plasma session this program can come before KWallet, and then a
 * saved sign-in would look as if it was never there. So KWallet gets some time to come by itself: the one that the
 * sign-in to the computer starts knows the password. After that the bus starts it. Only the first call waits: where
 * KWallet is switched off, the others know it. */
static int secrets_ready(GDBusConnection *bus) {
    static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
    static int waited = 0;
    if (secrets_running(bus)) return 1;
    /* The bus starts the services that it knows by the usual name. */
    if (can_activate(bus, SECRETS)) return 1;
    pthread_mutex_lock(&lock);
    int ready = secrets_running(bus);
    if (!ready && !waited && can_activate(bus, KWALLET)) {
        gint64 end = g_get_monotonic_time() + KWALLET_MS * 1000;
        while (!(ready = secrets_running(bus)) && !gnos_work_cancelled() && g_get_monotonic_time() < end) g_usleep(50000);
        if (!ready && !gnos_work_cancelled()) {
            GVariant *r = bus_call(bus, "StartServiceByName", g_variant_new("(su)", KWALLET, 0), "(u)");
            if (r != NULL) g_variant_unref(r);
            ready = secrets_running(bus);
        }
    }
    if (!gnos_work_cancelled()) waited = 1;
    pthread_mutex_unlock(&lock);
    return ready;
}

/* What a failed call means. Only without a Secret Service may a secret go to a file, so one that is there and is slow
 * or has a problem is something else. */
static int32_t secrets_error(GDBusConnection *bus) { return secrets_running(bus) ? GNOS_ERR_FAILED : GNOS_ERR_UNSUPPORTED; }

typedef struct {
    int done;
    int dismissed;
    GVariant *result;
} Prompt;

static void on_prompt(GDBusConnection *bus, const char *sender, const char *path, const char *iface,
                      const char *name, GVariant *args, gpointer data) {
    (void)bus, (void)sender, (void)path, (void)iface, (void)name;
    Prompt *p = data;
    gboolean dismissed = TRUE;
    g_variant_get(args, "(bv)", &dismissed, &p->result);
    p->dismissed = dismissed;
    p->done = 1;
}

#define PROMPT_MS 120000

/* Runs a prompt of the keyring, for example its unlock window. `/` means there is none. With `patient` it waits for the
 * user as long as the window can be there: after an automatic login nobody may be at the computer for a long time. */
static int run_prompt(GDBusConnection *bus, const char *path, int patient) {
    if (strcmp(path, "/") == 0) return 1;
    Prompt p = {0, 1, NULL};
    char *owner = secrets_owner(bus);
    guint sub = g_dbus_connection_signal_subscribe(bus, SECRETS, "org.freedesktop.Secret.Prompt", "Completed", path,
                                                   NULL, G_DBUS_SIGNAL_FLAGS_NONE, on_prompt, &p, NULL);
    GVariant *r = secrets_call(bus, path, "org.freedesktop.Secret.Prompt", "Prompt", g_variant_new("(s)", ""), NULL, NULL);
    if (r != NULL) {
        g_variant_unref(r);
        gint64 now = g_get_monotonic_time(), end = now + PROMPT_MS * (gint64)1000, look = now + G_USEC_PER_SEC;
        while (!p.done && !gnos_work_cancelled() && (patient || now < end)) {
            if (g_main_context_iteration(g_main_context_get_thread_default(), FALSE)) continue;
            g_usleep(20000);
            now = g_get_monotonic_time();
            if (now < look) continue;
            /* The window ends with the program that showed it. */
            look = now + 2 * G_USEC_PER_SEC;
            char *present = secrets_owner(bus);
            int same = g_strcmp0(owner, present) == 0;
            g_free(present);
            if (!same) break;
        }
    }
    g_dbus_connection_signal_unsubscribe(bus, sub);
    g_free(owner);
    if (p.result != NULL) g_variant_unref(p.result);
    return p.done && !p.dismissed;
}

static GVariant *attributes(const char *service, const char *key) {
    GVariantBuilder b;
    g_variant_builder_init(&b, G_VARIANT_TYPE("a{ss}"));
    g_variant_builder_add(&b, "{ss}", "service", service);
    g_variant_builder_add(&b, "{ss}", "username", key);
    return g_variant_builder_end(&b);
}

static int unlock(GDBusConnection *bus, const char *path, int patient) {
    const char *list[2] = {path, NULL};
    GVariant *r = secrets_call(bus, SECRETS_PATH, SERVICE, "Unlock", g_variant_new("(^ao)", list), "(aoo)", NULL);
    if (r == NULL) return 0;
    const char *prompt = "/";
    g_variant_get(r, "(ao&o)", NULL, &prompt);
    int ok = run_prompt(bus, prompt, patient);
    g_variant_unref(r);
    return ok;
}

/* The path of the item with these attributes; the caller frees it. */
static char *find_item(GDBusConnection *bus, const char *service, const char *key, int patient, int32_t *status) {
    if (!secrets_ready(bus)) {
        *status = GNOS_ERR_UNSUPPORTED;
        return NULL;
    }
    GVariant *r = secrets_call(bus, SECRETS_PATH, SERVICE, "SearchItems",
                               g_variant_new("(@a{ss})", attributes(service, key)), "(aoao)", NULL);
    if (r == NULL) {
        *status = secrets_error(bus);
        return NULL;
    }
    GVariant *open = g_variant_get_child_value(r, 0);
    GVariant *locked = g_variant_get_child_value(r, 1);
    char *path = NULL;
    *status = GNOS_ERR_NOT_FOUND;
    if (g_variant_n_children(open) > 0) {
        g_variant_get_child(open, 0, "o", &path);
        *status = GNOS_OK;
    } else if (g_variant_n_children(locked) > 0) {
        g_variant_get_child(locked, 0, "o", &path);
        if (unlock(bus, path, patient)) {
            *status = GNOS_OK;
        } else {
            *status = GNOS_ERR_DENIED;
            g_free(path);
            path = NULL;
        }
    }
    g_variant_unref(open);
    g_variant_unref(locked);
    g_variant_unref(r);
    return path;
}

static char *open_session(GDBusConnection *bus) {
    GVariant *r = secrets_call(bus, SECRETS_PATH, SERVICE, "OpenSession",
                               g_variant_new("(sv)", "plain", g_variant_new_string("")), "(vo)", NULL);
    if (r == NULL) return NULL;
    char *path = NULL;
    g_variant_get(r, "(vo)", NULL, &path);
    g_variant_unref(r);
    return path;
}

static int32_t secret_get(GDBusConnection *bus, const char *service, const char *key, GnosBuffer *out) {
    int32_t status = GNOS_OK;
    char *item = find_item(bus, service, key, 1, &status);
    if (item == NULL) return status;
    status = GNOS_ERR_FAILED;
    char *session = open_session(bus);
    if (session != NULL) {
        GVariant *r = secrets_call(bus, item, "org.freedesktop.Secret.Item", "GetSecret", g_variant_new("(o)", session),
                                   "((oayays))", NULL);
        if (r != NULL) {
            GVariant *secret = g_variant_get_child_value(r, 0);
            GVariant *value = g_variant_get_child_value(secret, 2);
            gsize len = 0;
            const void *data = g_variant_get_fixed_array(value, &len, 1);
            if (gnos_buffer_add(out, data, len)) status = GNOS_OK;
            g_variant_unref(value);
            g_variant_unref(secret);
            g_variant_unref(r);
        }
        g_free(session);
    }
    g_free(item);
    return status;
}

/* The collection that the alias `default` names; "/" when there is none. NULL when the service cannot answer. */
static char *read_default(GDBusConnection *bus) {
    GVariant *r = secrets_call(bus, SECRETS_PATH, SERVICE, "ReadAlias", g_variant_new("(s)", "default"), "(o)", NULL);
    if (r == NULL) return NULL;
    char *path = NULL;
    g_variant_get(r, "(o)", &path);
    g_variant_unref(r);
    return path;
}

/* The collection for a new secret. A keyring without a default collection is asked to make one: it shows its own
 * window, in which the user chooses a password. Only saving comes here, so reading never opens that window. */
static char *default_collection(GDBusConnection *bus, int32_t *status) {
    char *path = read_default(bus);
    /* A service without ReadAlias: the alias path, as before. */
    if (path == NULL) return g_strdup(SECRETS_PATH "/aliases/default");
    if (strcmp(path, "/") != 0) return path;
    g_free(path);
    GVariantBuilder props;
    g_variant_builder_init(&props, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&props, "{sv}", "org.freedesktop.Secret.Collection.Label", g_variant_new_string("Default keyring"));
    GVariant *r = secrets_call(bus, SECRETS_PATH, SERVICE, "CreateCollection", g_variant_new("(a{sv}s)", &props, "default"),
                               "(oo)", NULL);
    if (r == NULL) {
        *status = GNOS_ERR_FAILED;
        return NULL;
    }
    const char *made = "/", *prompt = "/";
    g_variant_get(r, "(&o&o)", &made, &prompt);
    int ok = strcmp(made, "/") != 0 || run_prompt(bus, prompt, 0);
    g_variant_unref(r);
    if (!ok) {
        *status = GNOS_ERR_DENIED;
        return NULL;
    }
    path = read_default(bus);
    if (path == NULL || strcmp(path, "/") == 0) {
        g_free(path);
        *status = GNOS_ERR_FAILED;
        return NULL;
    }
    return path;
}

static int32_t secret_set(GDBusConnection *bus, const char *service, const char *key, const char *value) {
    if (!secrets_ready(bus)) return GNOS_ERR_UNSUPPORTED;
    char *session = open_session(bus);
    if (session == NULL) return secrets_error(bus);
    int32_t found = GNOS_OK;
    char *collection = default_collection(bus, &found);
    if (collection == NULL) {
        g_free(session);
        return found;
    }
    if (!unlock(bus, collection, 0)) {
        g_free(collection);
        g_free(session);
        return GNOS_ERR_DENIED;
    }
    GVariantBuilder props;
    g_variant_builder_init(&props, G_VARIANT_TYPE("a{sv}"));
    char *label = g_strdup_printf("%s: %s", service, key);
    g_variant_builder_add(&props, "{sv}", "org.freedesktop.Secret.Item.Label", g_variant_new_string(label));
    g_variant_builder_add(&props, "{sv}", "org.freedesktop.Secret.Item.Attributes", attributes(service, key));
    GVariant *secret =
        g_variant_new("(o@ay@ays)", session, g_variant_new_fixed_array(G_VARIANT_TYPE_BYTE, "", 0, 1),
                      g_variant_new_fixed_array(G_VARIANT_TYPE_BYTE, value, strlen(value), 1), "text/plain");
    GVariant *r = secrets_call(bus, collection, "org.freedesktop.Secret.Collection", "CreateItem",
                               g_variant_new("(a{sv}@(oayays)b)", &props, secret, TRUE), "(oo)", NULL);
    int32_t status = GNOS_ERR_FAILED;
    if (r != NULL) {
        const char *prompt = "/";
        g_variant_get(r, "(&o&o)", NULL, &prompt);
        if (run_prompt(bus, prompt, 0)) status = GNOS_OK;
        g_variant_unref(r);
    }
    g_free(label);
    g_free(collection);
    g_free(session);
    return status;
}

static int32_t secret_delete(GDBusConnection *bus, const char *service, const char *key) {
    int32_t status = GNOS_OK;
    char *item = find_item(bus, service, key, 0, &status);
    if (item == NULL) return status == GNOS_ERR_NOT_FOUND ? GNOS_OK : status;
    GVariant *r = secrets_call(bus, item, "org.freedesktop.Secret.Item", "Delete", NULL, "(o)", NULL);
    g_free(item);
    if (r == NULL) return GNOS_ERR_FAILED;
    const char *prompt = "/";
    g_variant_get(r, "(&o)", &prompt);
    status = run_prompt(bus, prompt, 0) ? GNOS_OK : GNOS_ERR_FAILED;
    g_variant_unref(r);
    return status;
}

/* --- file chooser portal ---------------------------------------------------------------------- */

typedef struct {
    int done;
    guint32 code;
    char *path;
} Choice;

static void on_choice(GDBusConnection *bus, const char *sender, const char *path, const char *iface,
                      const char *name, GVariant *args, gpointer data) {
    (void)bus, (void)sender, (void)path, (void)iface, (void)name;
    Choice *c = data;
    GVariant *results = NULL;
    g_variant_get(args, "(u@a{sv})", &c->code, &results);
    const char **uris = NULL;
    if (g_variant_lookup(results, "uris", "^a&s", &uris)) {
        if (uris[0] != NULL) c->path = g_filename_from_uri(uris[0], NULL, NULL);
        g_free(uris);
    }
    g_variant_unref(results);
    c->done = 1;
}

static int32_t pick_with_program(const char *title, int folder, const char *save, GnosBuffer *out) {
    char *zenity = g_find_program_in_path("zenity");
    char *kdialog = zenity == NULL ? g_find_program_in_path("kdialog") : NULL;
    if (zenity == NULL && kdialog == NULL) return GNOS_ERR_UNSUPPORTED;
    char *text = NULL;
    int status = 0;
    char *zenity_args[] = {zenity, "--file-selection", "--title", (char *)title, folder ? "--directory" : save != NULL ? "--save" : NULL,
                           "--confirm-overwrite", "--filename", (char *)save, NULL};
    char *kdialog_args[] = {kdialog, folder ? "--getexistingdirectory" : save != NULL ? "--getsavefilename" : "--getopenfilename", (char *)save, NULL};
    if (save == NULL) zenity_args[5] = NULL;
    gboolean ran = g_spawn_sync(NULL, zenity != NULL ? zenity_args : kdialog_args, NULL, G_SPAWN_STDERR_TO_DEV_NULL,
                                NULL, NULL, &text, NULL, &status, NULL);
    g_free(zenity);
    g_free(kdialog);
    if (!ran) return GNOS_ERR_FAILED;
    g_strchomp(text);
    int32_t result = status != 0 || text[0] == 0 ? GNOS_ERR_CANCELLED : GNOS_OK;
    if (result == GNOS_OK) gnos_buffer_text(out, text);
    g_free(text);
    return result;
}

/* `patterns` is a `;` list such as `*.png;*.jpg`; empty allows every file. `save` is the name to offer for a new
 * file, or NULL to choose one that is there. */
static int32_t pick(GDBusConnection *bus, const char *title, const char *kind, const char *patterns, int folder,
                    const char *save, GnosBuffer *out) {
    static gint serial = 0;
    char *token = g_strdup_printf("gamenode%d_%d", (int)getpid(), g_atomic_int_add(&serial, 1));
    char *name = g_strdup(g_dbus_connection_get_unique_name(bus) + 1);
    g_strdelimit(name, ".", '_');
    char *request = g_strdup_printf("/org/freedesktop/portal/desktop/request/%s/%s", name, token);
    Choice c = {0, 2, NULL};
    guint sub = g_dbus_connection_signal_subscribe(bus, "org.freedesktop.portal.Desktop", "org.freedesktop.portal.Request",
                                                   "Response", request, NULL, G_DBUS_SIGNAL_FLAGS_NONE, on_choice, &c, NULL);
    GVariantBuilder opts;
    g_variant_builder_init(&opts, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&opts, "{sv}", "handle_token", g_variant_new_string(token));
    if (folder) g_variant_builder_add(&opts, "{sv}", "directory", g_variant_new_boolean(TRUE));
    if (save != NULL) g_variant_builder_add(&opts, "{sv}", "current_name", g_variant_new_string(save));
    if (patterns[0] != 0) {
        GVariantBuilder globs;
        g_variant_builder_init(&globs, G_VARIANT_TYPE("a(us)"));
        char **part = g_strsplit(patterns, ";", -1);
        for (int n = 0; part[n] != NULL; n++) g_variant_builder_add(&globs, "(us)", 0u, part[n]);
        g_strfreev(part);
        GVariantBuilder filters;
        g_variant_builder_init(&filters, G_VARIANT_TYPE("a(sa(us))"));
        g_variant_builder_add(&filters, "(sa(us))", kind, &globs);
        g_variant_builder_add(&opts, "{sv}", "filters", g_variant_builder_end(&filters));
    }
    GVariant *r = g_dbus_connection_call_sync(bus, "org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop",
                                              "org.freedesktop.portal.FileChooser", save != NULL ? "SaveFile" : "OpenFile",
                                              g_variant_new("(ssa{sv})", "", title, &opts), G_VARIANT_TYPE("(o)"),
                                              G_DBUS_CALL_FLAGS_NONE, CALL_MS, NULL, NULL);
    int32_t status;
    if (r == NULL) {
        status = pick_with_program(title, folder, save, out);
    } else {
        g_variant_unref(r);
        while (!c.done) {
            if (!g_main_context_iteration(g_main_context_get_thread_default(), FALSE)) g_usleep(20000);
        }
        status = c.code == 0 && c.path != NULL ? GNOS_OK : c.code == 1 ? GNOS_ERR_CANCELLED : GNOS_ERR_FAILED;
        if (status == GNOS_OK) gnos_buffer_text(out, c.path);
    }
    g_dbus_connection_signal_unsubscribe(bus, sub);
    g_free(c.path);
    g_free(request);
    g_free(name);
    g_free(token);
    return status;
}

/* --- processes -------------------------------------------------------------------------------- */

static size_t read_proc(int pid, const char *leaf, char *out, size_t room) {
    char path[64];
    snprintf(path, sizeof path, "/proc/%d/%s", pid, leaf);
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return 0;
    size_t len = 0;
    while (len + 1 < room) {
        ssize_t got = read(fd, out + len, room - 1 - len);
        if (got <= 0) break;
        len += (size_t)got;
    }
    close(fd);
    out[len] = 0;
    return len;
}

static const char *base_name(const char *path) {
    const char *slash = strrchr(path, '/');
    return slash != NULL ? slash + 1 : path;
}

/* A rule is a list of fields that start with a letter and end with a NUL (`rule_text` in desk.blood):
 * n name, d digits, m marker argument, a argument, p program, f part of a path, v variable, l variable with a folder,
 * g variable with the name of the game. */
typedef struct {
    const char *at, *end;
} Rule;

#define ID_ROOM 65
/* A name can be a path, such as the folder in WINEPREFIX. */
#define NAME_ROOM 4098
#define PROC_TEXT_ROOM 262144

static Rule read_rule(char *text) {
    Rule r = {text, text + strlen(text)};
    for (char *c = text; *c != 0; c++)
        if (*c == '\x1f') *c = 0;
    return r;
}

/* The next value with this letter after `last`, or the first one when `last` is NULL. */
static const char *rule_next(const Rule *r, char kind, const char *last) {
    for (const char *f = last == NULL ? r->at : last + strlen(last) + 1; f < r->end; f += strlen(f) + 1)
        if (f[0] == kind && f[1] != 0) return f + 1;
    return NULL;
}

static int rule_wants(const Rule *r, const char *exe) {
    int named = 0;
    for (const char *f = NULL; (f = rule_next(r, 'f', f)) != NULL;) {
        named = 1;
        if (strstr(exe, f) != NULL) return 1;
    }
    for (const char *p = NULL; (p = rule_next(r, 'p', p)) != NULL;) {
        named = 1;
        if (strcmp(base_name(exe), p) == 0) return 1;
    }
    return !named && rule_next(r, 'v', NULL) != NULL;
}

static int folded_char(unsigned char c) {
    if (c == '\\') c = '/';
    return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

/* Whether `text` contains `part`, ignoring case and taking a backslash as a slash. */
static int part_in(const char *text, const char *part) {
    size_t plen = strlen(part);
    if (plen == 0) return 0;
    for (size_t at = 0; text[at] != 0; at++) {
        size_t k = 0;
        while (k < plen && text[at + k] != 0 && folded_char((unsigned char)text[at + k]) == folded_char((unsigned char)part[k])) k++;
        if (k == plen) return 1;
    }
    return 0;
}

/* A process that `skip` names gives no answer for this rule. `line` has PROC_TEXT_ROOM bytes. */
static int rule_skipped(const Rule *r, int pid, char *line) {
    const char *first = rule_next(r, 's', NULL);
    if (first == NULL) return 0;
    size_t len = read_proc(pid, "cmdline", line, PROC_TEXT_ROOM);
    if (len == 0) return 0;
    for (const char *s = NULL; (s = rule_next(r, 's', s)) != NULL;)
        if (part_in(line, s)) return 1;
    return 0;
}

static int game_id(const Rule *r, const char *text, size_t len, char out[ID_ROOM]) {
    const char *most = rule_next(r, 'd', NULL);
    size_t digits = most != NULL ? strtoul(most, NULL, 10) : 0;
    if (len == 0 || len >= ID_ROOM || (digits > 0 && len > digits)) return 0;
    for (size_t n = 0; n < len; n++)
        if (!(digits > 0 ? g_ascii_isdigit(text[n]) : g_ascii_isalnum(text[n]) || strchr("-_.", text[n]) != NULL)) return 0;
    memcpy(out, text, len);
    out[len] = 0;
    return 1;
}

/* The value of `name` when `entry` is `name=value`. */
static const char *value_of(const char *entry, const char *name) {
    size_t len = strlen(name);
    return strncmp(entry, name, len) == 0 && entry[len] == '=' ? entry + len + 1 : NULL;
}

/* The name of a game after a `=`, which no id has. */
static int game_name(const char *text, char out[NAME_ROOM]) {
    size_t len = strlen(text);
    if (len == 0 || len + 2 > NAME_ROOM || !g_utf8_validate(text, -1, NULL)) return 0;
    for (size_t n = 0; n < len; n++)
        if ((unsigned char)text[n] < 32) return 0;
    out[0] = '=';
    memcpy(out + 1, text, len + 1);
    return 1;
}

static int rule_name(const Rule *r, const char *text, size_t len, char out[NAME_ROOM]) {
    for (const char *g = NULL; (g = rule_next(r, 'g', g)) != NULL;)
        for (size_t at = 0; at < len; at += strlen(text + at) + 1) {
            const char *value = value_of(text + at, g);
            if (value != NULL && game_name(value, out)) return 1;
        }
    return 0;
}

/* `text` and `line` have PROC_TEXT_ROOM bytes. */
static int rule_answer(const Rule *r, int pid, char *text, char *line, char out[NAME_ROOM]) {
    size_t len = read_proc(pid, "environ", text, PROC_TEXT_ROOM);
    for (const char *v = NULL; (v = rule_next(r, 'v', v)) != NULL;)
        for (size_t at = 0; at < len; at += strlen(text + at) + 1) {
            const char *value = value_of(text + at, v);
            if (value != NULL && game_id(r, value, strlen(value), out)) return 1;
        }
    for (const char *l = NULL; (l = rule_next(r, 'l', l)) != NULL;)
        for (size_t at = 0; at < len; at += strlen(text + at) + 1) {
            const char *value = value_of(text + at, l);
            if (value == NULL) continue;
            size_t end = strlen(value);
            while (end > 0 && value[end - 1] == '/') end--;
            size_t from = end;
            while (from > 0 && value[from - 1] != '/') from--;
            if (game_id(r, value + from, end - from, out)) return 1;
        }
    const char *marker = rule_next(r, 'm', NULL), *argument = rule_next(r, 'a', NULL);
    if (marker == NULL || argument == NULL) return rule_name(r, text, len, out);
    size_t size = read_proc(pid, "cmdline", line, PROC_TEXT_ROOM);
    int marked = 0;
    for (size_t at = 0; at < size; at += strlen(line + at) + 1) marked |= strcmp(line + at, marker) == 0;
    size_t skip = strlen(argument);
    for (size_t at = 0; marked && at < size; at += strlen(line + at) + 1)
        if (strncmp(line + at, argument, skip) == 0 && game_id(r, line + at + skip, strlen(line + at + skip), out)) return 1;
    return rule_name(r, text, len, out);
}

static long long cached_boot_time(void) {
    static _Atomic long long cached = 0;
    long long v = cached;
    if (v > 0) return v;
    char line[512];
    FILE *file = fopen("/proc/stat", "re");
    if (file == NULL) return 0;
    while (fgets(line, sizeof line, file) != NULL)
        if (sscanf(line, "btime %lld", &v) == 1) break;
    fclose(file);
    if (v > 0) cached = v;
    return v;
}

static int parse_stat(const char *text, int *parent, unsigned long long *started) {
    const char *rest = strrchr(text, ')');
    if (rest == NULL) return 0;
    return sscanf(rest + 1,
                  " %*c %d %*d %*d %*d %*d %*u %*u %*u %*u %*u %*u %*u %*d %*d %*d %*d %*d %*d %llu",
                  parent, started) == 2;
}

/* One line per process: pid, parent, start time in milliseconds, `name:id` of each rule that found an id (or
 * `name:=` and the name of the game) with \x1f between them, and the executable. */
static int32_t processes(char **arg, int count, GnosBuffer *out) {
    Rule rules[256];
    for (int n = 0; n < count; n++) rules[n] = read_rule(arg[n]);
    static _Thread_local char text[8192];
    long long boot = cached_boot_time();
    long ticks = sysconf(_SC_CLK_TCK);
    DIR *dir = opendir("/proc");
    if (dir == NULL || boot == 0) {
        if (dir != NULL) closedir(dir);
        return GNOS_ERR_FAILED;
    }
    /* On the heap: every thread of the program would get its own copy of a thread-local one. */
    char *env = malloc(PROC_TEXT_ROOM), *line = malloc(PROC_TEXT_ROOM);
    if (env == NULL || line == NULL) {
        free(env);
        free(line);
        closedir(dir);
        return GNOS_ERR_FAILED;
    }
    struct dirent *item;
    while ((item = readdir(dir)) != NULL) {
        int pid = atoi(item->d_name);
        if (pid <= 0) continue;
        char link[64], exe[4096];
        snprintf(link, sizeof link, "/proc/%d/exe", pid);
        ssize_t len = readlink(link, exe, sizeof exe - 1);
        if (len <= 0) continue;
        exe[len] = 0;
        char *gone = strstr(exe, " (deleted)");
        if (gone != NULL && gone[10] == 0) *gone = 0;
        /* One bad name must not make the whole answer unreadable. */
        if (strchr(exe, '\n') != NULL || strchr(exe, '\t') != NULL || !g_utf8_validate(exe, -1, NULL)) continue;
        if (read_proc(pid, "stat", text, sizeof text) == 0) continue;
        int parent = 0;
        unsigned long long started = 0;
        if (!parse_stat(text, &parent, &started)) continue;
        char head[96];
        snprintf(head, sizeof head, "%d\t%d\t%lld\t", pid, parent,
                 boot * 1000 + (long long)(started * 1000 / (unsigned long long)ticks));
        gnos_buffer_text(out, head);
        int found = 0;
        for (int n = 0; n < count; n++) {
            char id[NAME_ROOM];
            const char *name = rule_next(&rules[n], 'n', NULL);
            if (name == NULL || !rule_wants(&rules[n], exe) || rule_skipped(&rules[n], pid, line) || !rule_answer(&rules[n], pid, env, line, id)) continue;
            if (found++ > 0) gnos_buffer_text(out, "\x1f");
            gnos_buffer_text(out, name);
            gnos_buffer_text(out, ":");
            gnos_buffer_text(out, id);
        }
        gnos_buffer_text(out, "\t");
        gnos_buffer_text(out, exe);
        gnos_buffer_text(out, "\n");
    }
    free(env);
    free(line);
    closedir(dir);
    return GNOS_OK;
}

/* The arguments of one process, each with a NUL behind it. One that is not text is left out. */
static int32_t arguments(const char *pid, GnosBuffer *out) {
    static _Thread_local char line[262144];
    size_t size = read_proc(atoi(pid), "cmdline", line, sizeof line);
    if (size == 0) return GNOS_ERR_NOT_FOUND;
    for (size_t at = 0; at < size; at += strlen(line + at) + 1)
        if (g_utf8_validate(line + at, -1, NULL)) gnos_buffer_add(out, line + at, strlen(line + at) + 1);
    return GNOS_OK;
}

/* Runs a program without a window. The first line of the answer is its exit code. */
/* The program gets a process group of its own, so that the limit stops its children too. */
static void own_group(gpointer data) {
    (void)data;
    setpgid(0, 0);
}

/* Reads what is in the pipe now. 0 when it is empty, -1 at its end. */
static int read_ready(int fd, int wait_ms, GnosBuffer *text) {
    struct pollfd p = {.fd = fd, .events = POLLIN};
    int ready = poll(&p, 1, wait_ms);
    if (ready < 0) return errno == EINTR ? 0 : -1;
    if (ready == 0) return 0;
    char part[65536];
    ssize_t got = read(fd, part, sizeof part);
    if (got > 0) return gnos_buffer_add(text, part, (size_t)got) ? 1 : -1;
    if (got < 0 && (errno == EINTR || errno == EAGAIN)) return 0;
    return -1;
}

/* Runs `arg[2]` in the folder `arg[1]` and waits for it. `arg[0]` is the limit in seconds, "0" for none. At the
 * limit the program and its children are stopped, the output is dropped and the answer is GNOS_ERR_TIMED_OUT,
 * whatever the exit code. When the program ends, what it wrote is read and a child that keeps the pipe open is
 * not waited for. */
static int32_t run_program(char **arg, int count, GnosBuffer *out) {
    char *argv[258] = {0};
    for (int n = 2; n < count && n - 2 < 257; n++) argv[n - 2] = arg[n];
    char *rest = NULL;
    errno = 0;
    unsigned long long seconds = strtoull(arg[0], &rest, 10);
    if (rest == arg[0] || *rest != 0 || errno != 0) return GNOS_ERR_FAILED;
    if (seconds > 31536000ull) seconds = 31536000ull;
    gint64 end = seconds > 0 ? g_get_monotonic_time() + (gint64)seconds * G_USEC_PER_SEC : 0;
    GPid pid = 0;
    int from = -1;
    GError *error = NULL;
    if (!g_spawn_async_with_pipes(arg[1][0] != 0 ? arg[1] : NULL, argv, NULL,
                                  G_SPAWN_STDERR_TO_DEV_NULL | G_SPAWN_SEARCH_PATH | G_SPAWN_DO_NOT_REAP_CHILD, own_group,
                                  NULL, &pid, NULL, &from, NULL, &error)) {
        int32_t status = g_error_matches(error, G_SPAWN_ERROR, G_SPAWN_ERROR_NOENT)   ? GNOS_ERR_NOT_FOUND
                         : g_error_matches(error, G_SPAWN_ERROR, G_SPAWN_ERROR_ACCES) ? GNOS_ERR_DENIED
                                                                                      : GNOS_ERR_FAILED;
        g_clear_error(&error);
        return status;
    }
    GnosBuffer text = {0};
    int code = 0, ended = 0, late = 0, cancelled = 0;
    for (;;) {
        if (gnos_work_cancelled()) {
            cancelled = 1;
            break;
        }
        pid_t got = waitpid(pid, &code, WNOHANG);
        if (got == pid) {
            ended = 1;
            /* All that the program wrote is in the pipe now. */
            while (from >= 0 && read_ready(from, 0, &text) > 0) {}
            break;
        }
        if (got < 0 && errno != EINTR) break;
        int wait_ms = from >= 0 ? 100 : 10;
        if (end != 0) {
            gint64 left = (end - g_get_monotonic_time()) / 1000;
            if (left <= 0) {
                late = 1;
                break;
            }
            if (left < wait_ms) wait_ms = (int)left;
        }
        if (from < 0) {
            g_usleep((gulong)wait_ms * 1000);
        } else if (read_ready(from, wait_ms, &text) < 0) {
            close(from);
            from = -1;
        }
    }
    if (from >= 0) close(from);
    if (!ended) {
        if (late || cancelled) {
            kill(-pid, SIGKILL);
            kill(pid, SIGKILL);
        }
        while (waitpid(pid, &code, 0) < 0 && errno == EINTR) {}
    }
    g_spawn_close_pid(pid);
    int32_t status = cancelled ? GNOS_ERR_CANCELLED : late ? GNOS_ERR_TIMED_OUT : GNOS_OK;
    if (!late && !cancelled) {
        char head[24];
        snprintf(head, sizeof head, "%d\n", ended && WIFEXITED(code) ? WEXITSTATUS(code) : -1);
        gnos_buffer_text(out, head);
        if (text.len > 0) gnos_buffer_add(out, text.data, text.len);
    }
    free(text.data);
    return status;
}

static void own_session(gpointer data) {
    (void)data;
    setsid();
}

static int32_t spawn_status(GError *error) {
    int32_t status = g_error_matches(error, G_SPAWN_ERROR, G_SPAWN_ERROR_NOENT)   ? GNOS_ERR_NOT_FOUND
                     : g_error_matches(error, G_SPAWN_ERROR, G_SPAWN_ERROR_ACCES) ? GNOS_ERR_DENIED
                                                                                  : GNOS_ERR_FAILED;
    g_clear_error(&error);
    return status;
}

static int32_t log_status(int err) {
    if (err == ENOENT) return GNOS_ERR_NOT_FOUND;
    if (err == EACCES || err == EPERM || err == ELOOP || err == EISDIR) return GNOS_ERR_DENIED;
    return GNOS_ERR_FAILED;
}

/* Starts a program in its own session, with `env`, and puts its output in `log` when that is not empty. The answer
 * is its process id. */
static int32_t spawn_common(const char *dir, const char *log, char **argv, gchar **env, GnosBuffer *out) {
    int log_fd = -1;
    int none_fd = open("/dev/null", O_RDWR | O_CLOEXEC);
    if (none_fd < 0) {
        g_strfreev(env);
        return GNOS_ERR_FAILED;
    }
    if (log[0] != 0) {
        log_fd = open(log, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW | O_CLOEXEC, 0600);
        if (log_fd < 0) {
            int32_t status = log_status(errno);
            close(none_fd);
            g_strfreev(env);
            return status;
        }
        (void)fchmod(log_fd, 0600);
    }
    int output_fd = log_fd >= 0 ? log_fd : none_fd;
    GPid pid = 0;
    GError *error = NULL;
    gboolean ok = g_spawn_async_with_fds(dir[0] != 0 ? dir : NULL, argv, env, G_SPAWN_SEARCH_PATH, own_session, NULL,
                                         &pid, none_fd, output_fd, output_fd, &error);
    if (log_fd >= 0) close(log_fd);
    close(none_fd);
    if (!ok) {
        int32_t status = spawn_status(error);
        g_strfreev(env);
        return status;
    }
    g_strfreev(env);
    char head[24];
    snprintf(head, sizeof head, "%d", (int)pid);
    gnos_buffer_text(out, head);
    return GNOS_OK;
}

/* Starts a program that outlives this one. The answer is its process id. */
static int32_t spawn_program(char **arg, int count, GnosBuffer *out) {
    char *argv[258] = {0};
    for (int n = 1; n < count && n - 1 < 257; n++) argv[n - 1] = arg[n];
    return spawn_common(arg[0], "", argv, g_get_environ(), out);
}

/* `arg[0]` is the log, `arg[1]` the folder, `arg[2]` the count of variable pairs, then their names and values, then
 * the program and its arguments. */
static int32_t spawn_with_program(char **arg, int count, GnosBuffer *out) {
    if (count < 4) return GNOS_ERR_FAILED;
    char *rest = NULL;
    errno = 0;
    long pairs = strtol(arg[2], &rest, 10);
    if (rest == arg[2] || *rest != 0 || errno != 0 || pairs < 0 || pairs > 200) return GNOS_ERR_FAILED;
    int at = 3 + (int)pairs * 2;
    if (at >= count) return GNOS_ERR_FAILED;
    char *argv[258] = {0};
    int n = 0;
    for (int i = at; i < count && n < 257; i++) argv[n++] = arg[i];
    gchar **env = g_get_environ();
    for (int i = 0; i < (int)pairs; i++) {
        const char *name = arg[3 + 2 * i], *value = arg[4 + 2 * i];
        if (name[0] == 0 || strchr(name, '=') != NULL) {
            g_strfreev(env);
            return GNOS_ERR_FAILED;
        }
        env = g_environ_setenv(env, name, value, TRUE);
    }
    return spawn_common(arg[1], arg[0], argv, env, out);
}

/* --- stopping processes by a variable ---------------------------------------------------------- */

static int open_pidfd(pid_t pid) {
#ifdef SYS_pidfd_open
    return (int)syscall(SYS_pidfd_open, pid, 0);
#else
    errno = ENOSYS;
    (void)pid;
    return -1;
#endif
}

static int send_pidfd(int fd, int sig) {
#ifdef SYS_pidfd_send_signal
    return (int)syscall(SYS_pidfd_send_signal, fd, sig, NULL, 0);
#else
    errno = ENOSYS;
    (void)fd, (void)sig;
    return -1;
#endif
}

/* Whether the environment of `pid` has `entry` as one whole item. */
static int has_env_entry(int pid, const char *entry, size_t elen, char *text, size_t room) {
    size_t len = read_proc(pid, "environ", text, room);
    for (size_t at = 0; at < len;) {
        size_t n = strnlen(text + at, len - at);
        if (n == len - at) break;
        if (n == elen && memcmp(text + at, entry, elen) == 0) return 1;
        at += n + 1;
    }
    return 0;
}

/* Sends `sig` to every process of this user, not this one, with `entry` in its environment. Returns how many such
 * processes were seen, or -1 when /proc cannot be read. */
static int scan_marked(const char *entry, size_t elen, int sig, int self, char *text, size_t room) {
    DIR *dir = opendir("/proc");
    if (dir == NULL) return -1;
    int found = 0;
    struct dirent *item;
    uid_t uid = getuid();
    while ((item = readdir(dir)) != NULL) {
        int pid = atoi(item->d_name);
        if (pid <= 0 || pid == self) continue;
        char where[64];
        struct stat st;
        snprintf(where, sizeof where, "/proc/%d", pid);
        if (stat(where, &st) != 0 || st.st_uid != uid) continue;
        char info[4096];
        int parent = 0;
        unsigned long long started = 0;
        if (read_proc(pid, "stat", info, sizeof info) == 0 || !parse_stat(info, &parent, &started)) continue;
        if (!has_env_entry(pid, entry, elen, text, room)) continue;
        int fd = open_pidfd(pid);
        if (fd >= 0) {
            unsigned long long again = 0;
            if (read_proc(pid, "stat", info, sizeof info) > 0 && parse_stat(info, &parent, &again) && again == started) {
                found++;
                (void)send_pidfd(fd, sig);
            }
            close(fd);
        } else {
            unsigned long long again = 0;
            if (read_proc(pid, "stat", info, sizeof info) > 0 && parse_stat(info, &parent, &again) && again == started) {
                found++;
                (void)kill((pid_t)pid, sig);
            }
        }
    }
    closedir(dir);
    return found;
}

static int32_t stop_marked(const char *name, const char *value) {
    if (name[0] == 0 || strchr(name, '=') != NULL) return GNOS_ERR_FAILED;
    size_t nlen = strlen(name), vlen = strlen(value), elen = nlen + 1 + vlen;
    char *entry = malloc(elen + 1);
    char *text = malloc(PROC_TEXT_ROOM);
    if (entry == NULL || text == NULL) {
        free(entry);
        free(text);
        return GNOS_ERR_FAILED;
    }
    memcpy(entry, name, nlen);
    entry[nlen] = '=';
    memcpy(entry + nlen + 1, value, vlen);
    entry[elen] = 0;
    int self = (int)getpid();
    int32_t status = GNOS_OK;
    gint64 deadline = g_get_monotonic_time() + 3 * G_USEC_PER_SEC;
    int left = 0;
    for (;;) {
        int found = scan_marked(entry, elen, SIGTERM, self, text, PROC_TEXT_ROOM);
        if (found < 0) {
            status = GNOS_ERR_FAILED;
            break;
        }
        if (found == 0) {
            left = 0;
            break;
        }
        if (g_get_monotonic_time() >= deadline) {
            left = found;
            break;
        }
        g_usleep(200000);
    }
    if (status == GNOS_OK && left > 0) {
        gint64 end = g_get_monotonic_time() + 2 * G_USEC_PER_SEC;
        for (;;) {
            int found = scan_marked(entry, elen, SIGKILL, self, text, PROC_TEXT_ROOM);
            if (found < 0) {
                status = GNOS_ERR_FAILED;
                break;
            }
            if (found == 0) break;
            if (g_get_monotonic_time() >= end) break;
            g_usleep(50000);
        }
    }
    free(entry);
    free(text);
    return status;
}

/* --- clipboard -------------------------------------------------------------------------------- */

/* The clipboard service of KDE keeps the text itself. Other desktops have no such service. */
static int32_t copy_text(GDBusConnection *bus, const char *text) {
    if (!g_utf8_validate(text, -1, NULL)) return GNOS_ERR_FAILED;
    GVariant *r = g_dbus_connection_call_sync(bus, "org.kde.klipper", "/klipper", "org.kde.klipper.klipper",
                                              "setClipboardContents", g_variant_new("(s)", text), NULL,
                                              G_DBUS_CALL_FLAGS_NO_AUTO_START, 2000, NULL, NULL);
    if (r == NULL) return GNOS_ERR_UNSUPPORTED;
    g_variant_unref(r);
    return GNOS_OK;
}

#define GIVE_MS 5000

/* Runs a program with `arg[0]` as its input and waits until it ends well. A clipboard program leaves a child
 * behind that owns the text, so the program gets its own session and no pipe that the child would hold. */
static int32_t give_text(char **arg, int count) {
    int input = memfd_create("gamenode-text", MFD_CLOEXEC);
    int none = open("/dev/null", O_WRONLY | O_CLOEXEC);
    size_t len = strlen(arg[0]), at = 0;
    while (input >= 0 && at < len) {
        ssize_t put = write(input, arg[0] + at, len - at);
        if (put < 0 && errno == EINTR) continue;
        if (put <= 0) break;
        at += (size_t)put;
    }
    int32_t status = GNOS_ERR_FAILED;
    if (input >= 0 && none >= 0 && at == len && lseek(input, 0, SEEK_SET) == 0) {
        char *argv[258] = {0};
        for (int n = 1; n < count; n++) argv[n - 1] = arg[n];
        GPid pid = 0;
        GError *error = NULL;
        if (g_spawn_async_with_fds(NULL, argv, NULL, G_SPAWN_SEARCH_PATH | G_SPAWN_DO_NOT_REAP_CHILD, own_session, NULL,
                                   &pid, input, none, none, &error)) {
            gint64 end = g_get_monotonic_time() + GIVE_MS * 1000;
            int code = 0;
            pid_t got;
            while ((got = waitpid(pid, &code, WNOHANG)) == 0 && g_get_monotonic_time() < end) g_usleep(5000);
            if (got == 0) {
                kill(-pid, SIGKILL);
                waitpid(pid, &code, 0);
            } else if (got == pid && WIFEXITED(code) && WEXITSTATUS(code) == 0) {
                status = GNOS_OK;
            }
        } else {
            if (g_error_matches(error, G_SPAWN_ERROR, G_SPAWN_ERROR_NOENT)) status = GNOS_ERR_NOT_FOUND;
            g_clear_error(&error);
        }
    }
    if (input >= 0) close(input);
    if (none >= 0) close(none);
    return status;
}

int32_t gnos_open(const uint8_t *target, size_t len, int32_t wait);

static int32_t with_bus(int32_t op, char **arg, int count, GnosBuffer *out) {
    char *address = g_dbus_address_get_for_bus_sync(G_BUS_TYPE_SESSION, NULL, NULL);
    GDBusConnection *bus = address == NULL ? NULL
                                           : g_dbus_connection_new_for_address_sync(
                                                 address,
                                                 G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT |
                                                     G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION,
                                                 NULL, NULL, NULL);
    g_free(address);
    const char *save = op == GNOS_OP_PICK_SAVE && count == 4 ? arg[3] : NULL;
    int picker = op == GNOS_OP_PICK_FILE || op == GNOS_OP_PICK_FOLDER || save != NULL;
    if (bus == NULL) return picker ? pick_with_program(arg[0], op == GNOS_OP_PICK_FOLDER, save, out) : GNOS_ERR_UNSUPPORTED;
    int32_t status = GNOS_ERR_FAILED;
    if (op == GNOS_OP_SECRET_GET && count == 2) status = secret_get(bus, arg[0], arg[1], out);
    if (op == GNOS_OP_SECRET_SET && count == 3) status = secret_set(bus, arg[0], arg[1], arg[2]);
    if (op == GNOS_OP_SECRET_DELETE && count == 2) status = secret_delete(bus, arg[0], arg[1]);
    if (op == GNOS_OP_PICK_FILE && count == 3) status = pick(bus, arg[0], arg[1], arg[2], 0, NULL, out);
    if (op == GNOS_OP_PICK_FOLDER && count >= 1) status = pick(bus, arg[0], "", "", 1, NULL, out);
    if (save != NULL) status = pick(bus, arg[0], arg[1], arg[2], 0, save, out);
    if (op == GNOS_OP_COPY && count == 1) status = copy_text(bus, arg[0]);
    g_dbus_connection_close_sync(bus, NULL, NULL);
    g_object_unref(bus);
    return status;
}

int32_t gnos_work_run(int32_t op, char **arg, int count, GnosBuffer *out) {
    if (op == GNOS_OP_PROCESSES) return processes(arg, count, out);
    if (count < 1) return GNOS_ERR_FAILED;
    if (op == GNOS_OP_ARGUMENTS && count == 1) return arguments(arg[0], out);
    if (op == GNOS_OP_INSPECT && count == 1) return gnos_inspect(arg[0], out);
    if (op == GNOS_OP_FOLDER && count == 1) return gnos_folder(arg[0], out);
    if (op == GNOS_OP_PROGRAMS && count == 1) return gnos_programs(arg[0], out);
    if (op == GNOS_OP_RUN && count > 2) return run_program(arg, count, out);
    if (op == GNOS_OP_SPAWN && count > 1) return spawn_program(arg, count, out);
    if (op == GNOS_OP_SPAWN_WITH && count > 3) return spawn_with_program(arg, count, out);
    if (op == GNOS_OP_STOP_MARKED && count == 2) return stop_marked(arg[0], arg[1]);
    if (op == GNOS_OP_GIVE && count > 1) return give_text(arg, count);
    if (op == GNOS_OP_OPEN) return gnos_open((const uint8_t *)arg[0], strlen(arg[0]), 1);
    GMainContext *context = g_main_context_new();
    g_main_context_push_thread_default(context);
    int32_t status = with_bus(op, arg, count, out);
    while (g_main_context_iteration(context, FALSE)) {
    }
    g_main_context_pop_thread_default(context);
    g_main_context_unref(context);
    return status;
}

int32_t gnos_kill(uint32_t pid) { return kill((pid_t)pid, SIGTERM) == 0 ? GNOS_OK : GNOS_ERR_FAILED; }

/* --- single instance -------------------------------------------------------------------------- */

static int listener = -1;

static void serve(void *data) {
    (void)data;
    static char text[8400];
    for (;;) {
        int peer = accept4(listener, NULL, NULL, SOCK_CLOEXEC);
        if (peer < 0) {
            if (errno == EINTR) continue;
            return;
        }
        struct ucred who;
        socklen_t size = sizeof who;
        struct timeval limit = {2, 0};
        setsockopt(peer, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit);
        if (getsockopt(peer, SOL_SOCKET, SO_PEERCRED, &who, &size) == 0 && who.uid == getuid()) {
            size_t len = 0;
            ssize_t got;
            while (len < sizeof text && (got = read(peer, text + len, sizeof text - len)) > 0) len += (size_t)got;
            if (len < sizeof text) gnos_event_push(text, len);
            memset(text, 0, len);
        }
        close(peer);
    }
}

/* `dir` belongs to this user. 1: this is the first process. 0: `text` went to the running one. */
int32_t gnos_instance(const uint8_t *dir, size_t dir_len, const uint8_t *text, size_t text_len) {
    char lock[GNOS_PATH_MAX];
    struct sockaddr_un at = {.sun_family = AF_UNIX};
    if (dir_len == 0 || dir_len + 16 > sizeof lock) return -1;
    /* The lock alone decides who is first. Without the socket, which a long path makes impossible, the first one
     * runs all the same: it only cannot be told to show its window. */
    int room = dir_len + 16 <= sizeof at.sun_path;
    snprintf(lock, sizeof lock, "%.*s/instance.lock", (int)dir_len, (const char *)dir);
    if (room) snprintf(at.sun_path, sizeof at.sun_path, "%.*s/instance.sock", (int)dir_len, (const char *)dir);
    int held = open(lock, O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (held < 0) return -1;
    /* A file system without locks answers with another error. Then nobody can tell, and the app must still start. */
    if (flock(held, LOCK_EX | LOCK_NB) == 0 || errno != EWOULDBLOCK) {
        if (!room) return 1;
        unlink(at.sun_path);
        listener = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
        if (listener < 0 || bind(listener, (struct sockaddr *)&at, sizeof at) != 0 || listen(listener, 8) != 0) return 1;
        chmod(at.sun_path, 0600);
        gnos_thread(serve, NULL);
        return 1;
    }
    close(held);
    if (!room) return -1;
    for (int attempt = 0; attempt < 40; attempt++) {
        int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
        if (fd < 0) return -1;
        if (connect(fd, (struct sockaddr *)&at, sizeof at) == 0) {
            ssize_t sent = send(fd, text, text_len, MSG_NOSIGNAL);
            close(fd);
            return sent == (ssize_t)text_len ? 0 : -1;
        }
        close(fd);
        usleep(50000);
    }
    return -1;
}

/* --- registry (Windows only) ------------------------------------------------------------------ */

int64_t gnos_reg_get(const uint8_t *key, size_t key_len, const uint8_t *name, size_t name_len, uint8_t *out, size_t room) {
    (void)key, (void)key_len, (void)name, (void)name_len, (void)out, (void)room;
    return -1;
}
int64_t gnos_reg_keys(const uint8_t *key, size_t key_len, uint8_t *out, size_t room) {
    (void)key, (void)key_len, (void)out, (void)room;
    return -1;
}
int32_t gnos_reg_set(const uint8_t *key, size_t key_len, const uint8_t *name, size_t name_len, const uint8_t *value,
                     size_t value_len) {
    (void)key, (void)key_len, (void)name, (void)name_len, (void)value, (void)value_len;
    return GNOS_ERR_UNSUPPORTED;
}
int32_t gnos_reg_delete(const uint8_t *key, size_t key_len, const uint8_t *name, size_t name_len) {
    (void)key, (void)key_len, (void)name, (void)name_len;
    return GNOS_ERR_UNSUPPORTED;
}
int32_t gnos_portuguese(void) { return -1; }

/* --- this program --- */

/* Copies PNG bytes to the Linux clipboard via wl-copy (Wayland) or xclip (X11), spawned in a detached
 * session with a memfd stdin so the clipboard owner outlives this short-lived card-render process. */
static int32_t give_bytes(const uint8_t *data, size_t len, char *const argv[]) {
    int input = memfd_create("gamenode-image", MFD_CLOEXEC);
    int none = open("/dev/null", O_WRONLY | O_CLOEXEC);
    size_t at = 0;
    while (input >= 0 && at < len) {
        ssize_t put = write(input, data + at, len - at);
        if (put < 0 && errno == EINTR) continue;
        if (put <= 0) break;
        at += (size_t)put;
    }
    int32_t status = GNOS_ERR_FAILED;
    if (input >= 0 && none >= 0 && at == len && lseek(input, 0, SEEK_SET) == 0) {
        GPid pid = 0;
        GError *error = NULL;
        if (g_spawn_async_with_fds(NULL, (gchar **)argv, NULL, G_SPAWN_SEARCH_PATH | G_SPAWN_DO_NOT_REAP_CHILD, own_session,
                                   NULL, &pid, input, none, none, &error)) {
            gint64 end = g_get_monotonic_time() + GIVE_MS * 1000;
            int code = 0;
            pid_t got;
            while ((got = waitpid(pid, &code, WNOHANG)) == 0 && g_get_monotonic_time() < end) g_usleep(5000);
            if (got == 0) {
                kill(-pid, SIGKILL);
                waitpid(pid, &code, 0);
            } else if (got == pid && WIFEXITED(code) && WEXITSTATUS(code) == 0) {
                status = GNOS_OK;
            }
        } else {
            if (g_error_matches(error, G_SPAWN_ERROR, G_SPAWN_ERROR_NOENT)) status = GNOS_ERR_NOT_FOUND;
            g_clear_error(&error);
        }
    }
    if (input >= 0) close(input);
    if (none >= 0) close(none);
    return status;
}

int32_t gnos_copy_image(const uint8_t *png, size_t png_len, const uint8_t *pixels, size_t pixels_len, uint32_t w, uint32_t h) {
    (void)pixels, (void)pixels_len, (void)w, (void)h;
    if (png == NULL || png_len == 0 || png_len > 64u * 1024u * 1024u) return GNOS_ERR_FAILED;
    char *const wl_args[] = {"wl-copy", "--type", "image/png", NULL};
    char *const x11_args[] = {"xclip", "-selection", "clipboard", "-t", "image/png", "-i", NULL};
    const char *wl = getenv("WAYLAND_DISPLAY");
    const char *x11 = getenv("DISPLAY");
    int has_wl = wl != NULL && wl[0] != 0;
    int has_x11 = x11 != NULL && x11[0] != 0;
    char *const *order[2];
    int count = 0;
    if (has_wl) order[count++] = wl_args;
    if (has_x11) order[count++] = x11_args;
    if (count == 0) {
        order[count++] = wl_args;
        order[count++] = x11_args;
    }
    int found = 0;
    for (int i = 0; i < count; i++) {
        int32_t st = give_bytes(png, png_len, order[i]);
        if (st == GNOS_OK) return GNOS_OK;
        if (st != GNOS_ERR_NOT_FOUND) found = 1;
    }
    return found ? GNOS_ERR_FAILED : GNOS_ERR_UNSUPPORTED;
}

uint64_t gnos_exe(uint8_t *out, size_t cap) {
    ssize_t n = readlink("/proc/self/exe", (char *)out, cap);
    return n > 0 && (size_t)n < cap ? (uint64_t)n : 0;
}

void gnos_leave(int32_t code) { _exit(code); }

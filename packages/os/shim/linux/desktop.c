/* Linux: Secret Service and portal calls over D-Bus, processes and the single-instance socket. */
#include "../work.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <gio/gio.h>
#include <gio/gunixfdlist.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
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

/* Runs a prompt of the keyring, for example its unlock window. `/` means there is none. */
static int run_prompt(GDBusConnection *bus, const char *path) {
    if (strcmp(path, "/") == 0) return 1;
    Prompt p = {0, 1, NULL};
    guint sub = g_dbus_connection_signal_subscribe(bus, SECRETS, "org.freedesktop.Secret.Prompt", "Completed", path,
                                                   NULL, G_DBUS_SIGNAL_FLAGS_NONE, on_prompt, &p, NULL);
    GVariant *r = secrets_call(bus, path, "org.freedesktop.Secret.Prompt", "Prompt", g_variant_new("(s)", ""), NULL, NULL);
    if (r != NULL) {
        g_variant_unref(r);
        gint64 end = g_get_monotonic_time() + 120 * G_USEC_PER_SEC;
        while (!p.done && g_get_monotonic_time() < end) {
            if (!g_main_context_iteration(g_main_context_get_thread_default(), FALSE)) g_usleep(20000);
        }
    }
    g_dbus_connection_signal_unsubscribe(bus, sub);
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

static int unlock(GDBusConnection *bus, const char *path) {
    const char *list[2] = {path, NULL};
    GVariant *r = secrets_call(bus, SECRETS_PATH, SERVICE, "Unlock", g_variant_new("(^ao)", list), "(aoo)", NULL);
    if (r == NULL) return 0;
    const char *prompt = "/";
    g_variant_get(r, "(ao&o)", NULL, &prompt);
    int ok = run_prompt(bus, prompt);
    g_variant_unref(r);
    return ok;
}

/* The path of the item with these attributes; the caller frees it. */
static char *find_item(GDBusConnection *bus, const char *service, const char *key, int32_t *status) {
    GError *error = NULL;
    GVariant *r = secrets_call(bus, SECRETS_PATH, SERVICE, "SearchItems",
                               g_variant_new("(@a{ss})", attributes(service, key)), "(aoao)", &error);
    if (r == NULL) {
        *status = GNOS_ERR_UNSUPPORTED;
        g_clear_error(&error);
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
        if (unlock(bus, path)) {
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
    char *item = find_item(bus, service, key, &status);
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

static int32_t secret_set(GDBusConnection *bus, const char *service, const char *key, const char *value) {
    char *session = open_session(bus);
    if (session == NULL) return GNOS_ERR_UNSUPPORTED;
    const char *collection = SECRETS_PATH "/aliases/default";
    if (!unlock(bus, collection)) {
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
        if (run_prompt(bus, prompt)) status = GNOS_OK;
        g_variant_unref(r);
    }
    g_free(label);
    g_free(session);
    return status;
}

static int32_t secret_delete(GDBusConnection *bus, const char *service, const char *key) {
    int32_t status = GNOS_OK;
    char *item = find_item(bus, service, key, &status);
    if (item == NULL) return status == GNOS_ERR_NOT_FOUND ? GNOS_OK : status;
    GVariant *r = secrets_call(bus, item, "org.freedesktop.Secret.Item", "Delete", NULL, "(o)", NULL);
    g_free(item);
    if (r == NULL) return GNOS_ERR_FAILED;
    const char *prompt = "/";
    g_variant_get(r, "(&o)", &prompt);
    status = run_prompt(bus, prompt) ? GNOS_OK : GNOS_ERR_FAILED;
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

static int32_t pick_with_program(const char *title, int folder, GnosBuffer *out) {
    char *zenity = g_find_program_in_path("zenity");
    char *kdialog = zenity == NULL ? g_find_program_in_path("kdialog") : NULL;
    if (zenity == NULL && kdialog == NULL) return GNOS_ERR_UNSUPPORTED;
    char *text = NULL;
    int status = 0;
    char *zenity_args[] = {zenity, "--file-selection", "--title", (char *)title, folder ? "--directory" : NULL, NULL};
    char *kdialog_args[] = {kdialog, folder ? "--getexistingdirectory" : "--getopenfilename", NULL};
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

/* `patterns` is a `;` list such as `*.png;*.jpg`; empty allows every file. */
static int32_t pick(GDBusConnection *bus, const char *title, const char *kind, const char *patterns, int folder,
                    GnosBuffer *out) {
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
                                              "org.freedesktop.portal.FileChooser", "OpenFile",
                                              g_variant_new("(ssa{sv})", "", title, &opts), G_VARIANT_TYPE("(o)"),
                                              G_DBUS_CALL_FLAGS_NONE, CALL_MS, NULL, NULL);
    int32_t status;
    if (r == NULL) {
        status = pick_with_program(title, folder, out);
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

/* Processes that Steam starts carry the application id in their environment. */
static int may_be_steam(const char *exe) {
    static const char *names[] = {"reaper", "pv-adverb", "srt-bwrap", "srt-launcher-service", "steam-runtime-supervisor",
                                  "steam-runtime-launch-client", "proton", "wine-preloader", "wine64-preloader",
                                  "wineserver", "winedevice.exe"};
    if (strstr(exe, "/steamapps/") != NULL || strstr(exe, "/Steam/steamrt") != NULL) return 1;
    for (size_t n = 0; n < sizeof names / sizeof *names; n++)
        if (strcmp(base_name(exe), names[n]) == 0) return 1;
    return 0;
}

static int app_id(const char *text, char out[12]) {
    size_t len = strlen(text);
    if (len == 0 || len > 10 || strspn(text, "0123456789") != len) return 0;
    memcpy(out, text, len + 1);
    return 1;
}

static void steam_app(int pid, char out[12]) {
    static _Thread_local char text[65536];
    static const char *keys[] = {"STEAM_COMPAT_APP_ID=", "SteamAppId=", "SteamGameId="};
    out[0] = 0;
    size_t len = read_proc(pid, "environ", text, sizeof text);
    for (size_t k = 0; k < 3; k++)
        for (size_t at = 0; at < len; at += strlen(text + at) + 1)
            if (strncmp(text + at, keys[k], strlen(keys[k])) == 0 && app_id(text + at + strlen(keys[k]), out)) return;
    for (size_t at = 0; at < len; at += strlen(text + at) + 1) {
        if (strncmp(text + at, "STEAM_COMPAT_DATA_PATH=", 23) != 0) continue;
        char *path = text + at;
        size_t end = strlen(path);
        while (end > 0 && path[end - 1] == '/') end--;
        char last[16] = {0};
        size_t from = end;
        while (from > 0 && path[from - 1] != '/' && path[from - 1] != '=') from--;
        if (end - from < sizeof last) memcpy(last, path + from, end - from);
        if (app_id(last, out)) return;
        break;
    }
    len = read_proc(pid, "cmdline", text, sizeof text);
    int launch = 0;
    for (size_t at = 0; at < len; at += strlen(text + at) + 1) launch |= strcmp(text + at, "SteamLaunch") == 0;
    for (size_t at = 0; launch && at < len; at += strlen(text + at) + 1)
        if (strncmp(text + at, "AppId=", 6) == 0 && app_id(text + at + 6, out)) return;
}

/* One line per process: pid, parent, start time in milliseconds, Steam id, executable. */
static int32_t processes(GnosBuffer *out) {
    static _Thread_local char text[8192];
    long long boot = 0;
    FILE *file = fopen("/proc/stat", "re");
    if (file == NULL) return GNOS_ERR_FAILED;
    while (fgets(text, sizeof text, file) != NULL)
        if (sscanf(text, "btime %lld", &boot) == 1) break;
    fclose(file);
    long ticks = sysconf(_SC_CLK_TCK);
    DIR *dir = opendir("/proc");
    if (dir == NULL || boot == 0) {
        if (dir != NULL) closedir(dir);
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
        if (strchr(exe, '\n') != NULL || strchr(exe, '\t') != NULL) continue;
        if (read_proc(pid, "stat", text, sizeof text) == 0) continue;
        char *rest = strrchr(text, ')');
        int parent = 0;
        unsigned long long started = 0;
        if (rest == NULL || sscanf(rest + 1,
                                   " %*c %d %*d %*d %*d %*d %*u %*u %*u %*u %*u %*u %*u %*d %*d %*d %*d %*d %*d %llu",
                                   &parent, &started) != 2)
            continue;
        char app[12] = {0};
        if (may_be_steam(exe)) steam_app(pid, app);
        char head[96];
        snprintf(head, sizeof head, "%d\t%d\t%lld\t%s\t", pid, parent,
                 boot * 1000 + (long long)(started * 1000 / (unsigned long long)ticks), app);
        gnos_buffer_text(out, head);
        gnos_buffer_text(out, exe);
        gnos_buffer_text(out, "\n");
    }
    closedir(dir);
    return GNOS_OK;
}

/* Runs a program without a window. The first line of the answer is its exit code. */
static int32_t run_program(char **arg, int count, GnosBuffer *out) {
    char *argv[258] = {0};
    for (int n = 1; n < count; n++) argv[n - 1] = arg[n];
    char *text = NULL;
    int status = 0;
    if (!g_spawn_sync(arg[0][0] != 0 ? arg[0] : NULL, argv, NULL, G_SPAWN_STDERR_TO_DEV_NULL | G_SPAWN_SEARCH_PATH, NULL,
                      NULL, &text, NULL, &status, NULL))
        return GNOS_ERR_FAILED;
    char head[24];
    snprintf(head, sizeof head, "%d\n", WIFEXITED(status) ? WEXITSTATUS(status) : -1);
    gnos_buffer_text(out, head);
    gnos_buffer_text(out, text);
    g_free(text);
    return GNOS_OK;
}

static void own_session(gpointer data) {
    (void)data;
    setsid();
}

/* Starts a program that outlives this one. The answer is its process id. */
static int32_t spawn_program(char **arg, int count, GnosBuffer *out) {
    char *argv[258] = {0};
    for (int n = 1; n < count; n++) argv[n - 1] = arg[n];
    GPid pid = 0;
    GError *error = NULL;
    if (!g_spawn_async(arg[0][0] != 0 ? arg[0] : NULL, argv, NULL,
                       G_SPAWN_STDOUT_TO_DEV_NULL | G_SPAWN_STDERR_TO_DEV_NULL | G_SPAWN_SEARCH_PATH, own_session, NULL,
                       &pid, &error)) {
        int32_t status = g_error_matches(error, G_SPAWN_ERROR, G_SPAWN_ERROR_NOENT)   ? GNOS_ERR_NOT_FOUND
                         : g_error_matches(error, G_SPAWN_ERROR, G_SPAWN_ERROR_ACCES) ? GNOS_ERR_DENIED
                                                                                      : GNOS_ERR_FAILED;
        g_clear_error(&error);
        return status;
    }
    char head[24];
    snprintf(head, sizeof head, "%d", (int)pid);
    gnos_buffer_text(out, head);
    return GNOS_OK;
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
    int picker = op == GNOS_OP_PICK_FILE || op == GNOS_OP_PICK_FOLDER;
    if (bus == NULL) return picker ? pick_with_program(arg[0], op == GNOS_OP_PICK_FOLDER, out) : GNOS_ERR_UNSUPPORTED;
    int32_t status = GNOS_ERR_FAILED;
    if (op == GNOS_OP_SECRET_GET && count == 2) status = secret_get(bus, arg[0], arg[1], out);
    if (op == GNOS_OP_SECRET_SET && count == 3) status = secret_set(bus, arg[0], arg[1], arg[2]);
    if (op == GNOS_OP_SECRET_DELETE && count == 2) status = secret_delete(bus, arg[0], arg[1]);
    if (op == GNOS_OP_PICK_FILE && count == 3) status = pick(bus, arg[0], arg[1], arg[2], 0, out);
    if (op == GNOS_OP_PICK_FOLDER && count >= 1) status = pick(bus, arg[0], "", "", 1, out);
    g_dbus_connection_close_sync(bus, NULL, NULL);
    g_object_unref(bus);
    return status;
}

int32_t gnos_work_run(int32_t op, char **arg, int count, GnosBuffer *out) {
    if (op == GNOS_OP_PROCESSES) return processes(out);
    if (count < 1) return GNOS_ERR_FAILED;
    if (op == GNOS_OP_INSPECT && count == 1) return gnos_inspect(arg[0], out);
    if (op == GNOS_OP_FOLDER && count == 1) return gnos_folder(arg[0], out);
    if (op == GNOS_OP_PROGRAMS && count == 1) return gnos_programs(arg[0], out);
    if (op == GNOS_OP_RUN && count > 1) return run_program(arg, count, out);
    if (op == GNOS_OP_SPAWN && count > 1) return spawn_program(arg, count, out);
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
    if (dir_len == 0 || dir_len + 16 > sizeof at.sun_path) return -1;
    snprintf(lock, sizeof lock, "%.*s/instance.lock", (int)dir_len, (const char *)dir);
    snprintf(at.sun_path, sizeof at.sun_path, "%.*s/instance.sock", (int)dir_len, (const char *)dir);
    int held = open(lock, O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (held < 0) return -1;
    if (flock(held, LOCK_EX | LOCK_NB) == 0) {
        unlink(at.sun_path);
        listener = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
        if (listener < 0 || bind(listener, (struct sockaddr *)&at, sizeof at) != 0 || listen(listener, 8) != 0) return -1;
        chmod(at.sun_path, 0600);
        return gnos_thread(serve, NULL) ? 1 : -1;
    }
    close(held);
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

uint64_t gnos_exe(uint8_t *out, size_t cap) {
    ssize_t n = readlink("/proc/self/exe", (char *)out, cap);
    return n > 0 && (size_t)n < cap ? (uint64_t)n : 0;
}

void gnos_leave(int32_t code) { _exit(code); }

// The sign-in window of a store: WebKitGTK with its own temporary profile.
#include "../login.h"
#include <gtk/gtk.h>
#include <webkit2/webkit2.h>
#include <string.h>

typedef struct {
    char **hosts, **urls, **names;
    const char *origin, *script, *control;
    GtkWidget *window;
    WebKitWebView *view;
    /// Extra windows that the sign-in page opened, such as a console provider's login.
    GPtrArray *popups;
    WebKitWebView *asking_view;
    GPtrArray *found; // name, value, name, value …
    guint url_at;
    gboolean asking;
    /* The user clicked a link to another host; the page of the window that it gives opens in the browser. */
    gboolean clicked;
    int result;
    char *out;
    size_t room;
} Login;

enum { ALLOWED, BLANK, OTHER_HTTPS, REFUSED };

/* A host of the manifest or one below it, `about:blank`, another `https` host, or anything else, such as an
 * address with a user name. */
static int kind_of(char **hosts, const char *uri) {
    if (!strcmp(uri, "about:blank")) return BLANK;
    g_autoptr(GUri) u = g_uri_parse(uri, G_URI_FLAGS_NONE, NULL);
    if (!u || g_strcmp0(g_uri_get_scheme(u), "https") || !g_uri_get_host(u) || !*g_uri_get_host(u) || g_uri_get_userinfo(u)) return REFUSED;
    g_autofree char *host = g_ascii_strdown(g_uri_get_host(u), -1);
    for (char **h = hosts; *h; h++) {
        size_t n = strlen(host), m = strlen(*h);
        if (!**h) continue;
        if (!strcmp(host, *h) || (n > m && host[n - m - 1] == '.' && !strcmp(host + n - m, *h))) return ALLOWED;
    }
    return OTHER_HTTPS;
}

static gboolean allowed_window(Login *l, const char *uri) { int k = kind_of(l->hosts, uri); return k == ALLOWED || k == BLANK; }

/* What the window does with an address. At the start of a navigation WebKitGTK does not tell a frame from the
 * page of the window; at its answer it does. So a frame may load another https host, and the page may not. */
static int rule(char **hosts, const char *uri, int stage, int clicked) {
    int kind = kind_of(hosts, uri);
    if (stage == GNLOGIN_START) return kind == REFUSED ? GNLOGIN_STOP : GNLOGIN_GO;
    if (stage == GNLOGIN_FRAME) return kind == REFUSED ? GNLOGIN_STOP : GNLOGIN_GO;
    if (kind == ALLOWED || kind == BLANK) return GNLOGIN_GO;
    return kind == OTHER_HTTPS && clicked ? GNLOGIN_OPEN : GNLOGIN_STOP;
}

int32_t gnlogin_decide(const char *hosts, size_t hosts_len, const char *uri, size_t uri_len, int32_t stage, int32_t clicked) {
    g_autofree char *h = g_strndup(hosts, hosts_len), *u = g_strndup(uri, uri_len);
    g_auto(GStrv) list = g_strsplit(h, "\n", 0);
    return rule(list, u, stage, clicked);
}

static void outside(const char *uri) { if (g_str_has_prefix(uri, "https://")) g_app_info_launch_default_for_uri(uri, NULL, NULL); }

static gboolean at_origin_view(WebKitWebView *view, const char *origin) {
    const char *uri = webkit_web_view_get_uri(view);
    size_t n = strlen(origin);
    return uri && !strncmp(uri, origin, n) && (uri[n] == 0 || uri[n] == '/' || uri[n] == '?' || uri[n] == '#');
}

static gboolean decide(WebKitWebView *v, WebKitPolicyDecision *d, WebKitPolicyDecisionType type, gpointer data) {
    Login *l = data;
    if (type == WEBKIT_POLICY_DECISION_TYPE_RESPONSE) {
        WebKitResponsePolicyDecision *r = WEBKIT_RESPONSE_POLICY_DECISION(d);
        const char *uri = webkit_uri_response_get_uri(webkit_response_policy_decision_get_response(r));
        gboolean page = webkit_response_policy_decision_is_main_frame_main_resource(r);
        int act = rule(l->hosts, uri ? uri : "", page ? GNLOGIN_PAGE : GNLOGIN_FRAME, l->clicked);
        if (page) l->clicked = FALSE;
        if (act == GNLOGIN_GO) return FALSE;
        if (act == GNLOGIN_OPEN) outside(uri);
        webkit_policy_decision_ignore(d);
        return TRUE;
    }
    WebKitNavigationAction *a = webkit_navigation_policy_decision_get_navigation_action(WEBKIT_NAVIGATION_POLICY_DECISION(d));
    const char *uri = webkit_uri_request_get_uri(webkit_navigation_action_get_request(a));
    if (type == WEBKIT_POLICY_DECISION_TYPE_NEW_WINDOW_ACTION) {
        // A new window of a named host is a sign-in step (for example a console provider); another host opens outside.
        if (!allowed_window(l, uri)) { if (uri) outside(uri); webkit_policy_decision_ignore(d); return TRUE; }
        webkit_policy_decision_use(d);
        return TRUE;
    }
    // A frame inside an allowed page (a captcha, for example) loads what it needs; the answer decides for the page.
    if (rule(l->hosts, uri, GNLOGIN_START, 0) == GNLOGIN_STOP) { webkit_policy_decision_ignore(d); return TRUE; }
    if (kind_of(l->hosts, uri) == OTHER_HTTPS && webkit_navigation_action_is_user_gesture(a)) l->clicked = TRUE;
    webkit_policy_decision_use(d);
    return TRUE;
}

static void popup_closed(GtkWidget *widget, gpointer data) {
    Login *l = data;
    g_ptr_array_remove(l->popups, widget);
}

/// The page of a popup called `window.close()`.
static void popup_wants_close(WebKitWebView *view, gpointer data) {
    (void)data;
    GtkWidget *window = g_object_get_data(G_OBJECT(view), "gamenode-window");
    if (window != NULL) gtk_widget_destroy(window);
}

/// A new window that the sign-in page opened, with the same temporary profile and policy as the main one.
static GtkWidget *on_create(WebKitWebView *view, WebKitNavigationAction *action, gpointer data) {
    Login *l = data;
    const char *uri = webkit_uri_request_get_uri(webkit_navigation_action_get_request(action));
    if (!allowed_window(l, uri)) { if (uri) outside(uri); return NULL; }
    WebKitWebView *popup = WEBKIT_WEB_VIEW(webkit_web_view_new_with_related_view(view));
    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    const char *title = gtk_window_get_title(GTK_WINDOW(l->window));
    gtk_window_set_title(GTK_WINDOW(window), title ? title : "Sign in");
    gtk_window_set_default_size(GTK_WINDOW(window), 600, 760);
    gtk_container_add(GTK_CONTAINER(window), GTK_WIDGET(popup));
    g_object_set_data(G_OBJECT(popup), "gamenode-window", window);
    g_signal_connect(popup, "decide-policy", G_CALLBACK(decide), l);
    g_signal_connect(popup, "create", G_CALLBACK(on_create), l);
    g_signal_connect(popup, "close", G_CALLBACK(popup_wants_close), l);
    g_signal_connect(popup, "destroy", G_CALLBACK(popup_closed), l);
    g_ptr_array_add(l->popups, popup);
    gtk_widget_show_all(window);
    return GTK_WIDGET(popup);
}

static void finish(Login *l, int result) { l->result = result; gtk_main_quit(); }

static void give(Login *l) {
    GString *s = g_string_new(NULL);
    for (guint i = 0; i + 1 < l->found->len; i += 2)
        g_string_append_printf(s, "%s%s=%s", s->len ? "; " : "", (char *)l->found->pdata[i], (char *)l->found->pdata[i + 1]);
    // The first name is the cookie that only a signed-in account has.
    gboolean in = FALSE;
    for (guint i = 0; i < l->found->len; i += 2) in |= l->names[0] && !strcmp(l->found->pdata[i], l->names[0]);
    if (!in || !s->len || s->len >= l->room) { g_string_free(s, TRUE); l->asking = FALSE; return; }
    memcpy(l->out, s->str, s->len + 1);
    g_string_free(s, TRUE);
    finish(l, 0);
}

static void next_url(Login *l);

static void got_cookies(GObject *o, GAsyncResult *r, gpointer data) {
    Login *l = data;
    GList *all = webkit_cookie_manager_get_cookies_finish(WEBKIT_COOKIE_MANAGER(o), r, NULL);
    for (char **n = l->names; *n; n++) {
        gboolean have = FALSE;
        for (guint i = 0; i < l->found->len; i += 2) have |= !strcmp(l->found->pdata[i], *n);
        for (GList *c = all; c && !have; c = c->next) {
            const char *value = soup_cookie_get_value(c->data);
            if (strcmp(soup_cookie_get_name(c->data), *n) || !value || !*value) continue;
            g_ptr_array_add(l->found, g_strdup(*n));
            g_ptr_array_add(l->found, g_strdup(value));
            have = TRUE;
        }
    }
    g_list_free_full(all, (GDestroyNotify)soup_cookie_free);
    l->url_at++;
    next_url(l);
}

static void next_url(Login *l) {
    if (!l->urls[l->url_at]) {
        if (l->asking_view && at_origin_view(l->asking_view, l->origin)) give(l); else l->asking = FALSE;
        return;
    }
    WebKitWebsiteDataManager *m = webkit_web_view_get_website_data_manager(l->view);
    webkit_cookie_manager_get_cookies(webkit_website_data_manager_get_cookie_manager(m), l->urls[l->url_at], NULL, got_cookies, l);
}

static void collect(Login *l) {
    g_ptr_array_set_size(l->found, 0);
    l->url_at = 0;
    next_url(l);
}

static void probed(GObject *o, GAsyncResult *r, gpointer data) {
    Login *l = data;
    WebKitWebView *view = WEBKIT_WEB_VIEW(o);
    JSCValue *v = webkit_web_view_evaluate_javascript_finish(view, r, NULL);
    gboolean yes = v && !jsc_value_is_null(v) && !jsc_value_is_undefined(v) && at_origin_view(view, l->origin);
    if (yes && (!l->names[0] || !*l->names[0])) {
        char *text = jsc_value_to_json(v, 0);
        size_t n = text ? strlen(text) : 0;
        if (n && n < l->room) { memcpy(l->out, text, n + 1); finish(l, 0); } else l->asking = FALSE;
        g_free(text);
        g_object_unref(v);
        return;
    }
    if (v) g_object_unref(v);
    if (yes) collect(l); else l->asking = FALSE;
}

static WebKitWebView *origin_view(Login *l) {
    if (at_origin_view(l->view, l->origin) && !webkit_web_view_is_loading(l->view)) return l->view;
    for (guint i = 0; i < l->popups->len; i++) {
        WebKitWebView *view = g_ptr_array_index(l->popups, i);
        if (at_origin_view(view, l->origin) && !webkit_web_view_is_loading(view)) return view;
    }
    return NULL;
}

static gboolean look(gpointer data) {
    Login *l = data;
    if (!l->asking) {
        WebKitWebView *view = origin_view(l);
        if (view != NULL) {
            l->asking = TRUE;
            l->asking_view = view;
            if (!*l->script) collect(l);
            else webkit_web_view_evaluate_javascript(view, l->script, -1, NULL, NULL, NULL, probed, l);
        }
    }
    return G_SOURCE_CONTINUE;
}

static gboolean control(gpointer data) {
    Login *l = data;
    char *text = NULL;
    if (*l->control && g_file_get_contents(l->control, &text, NULL, NULL)) {
        if (g_str_has_prefix(text, "close")) finish(l, 1);
        else if (g_str_has_prefix(text, "focus")) { remove(l->control); gtk_window_present(GTK_WINDOW(l->window)); }
        g_free(text);
    }
    return G_SOURCE_CONTINUE;
}

static gboolean expired(gpointer data) { finish(data, 2); return G_SOURCE_REMOVE; }
static void closed(GtkWidget *w, gpointer data) { finish(data, 1); }

int gnlogin_run(const char *text, size_t len, uint32_t width, uint32_t height, uint32_t seconds, char *out, size_t room) {
    if (!gtk_init_check(NULL, NULL)) return 3;
    g_auto(GStrv) p = g_strsplit(text, "\x1e", 0);
    if (g_strv_length(p) < 9) return 3;
    Login l = { .origin = p[6], .script = p[7], .control = p[8], .out = out, .room = room, .result = 3, .found = g_ptr_array_new_with_free_func(g_free), .popups = g_ptr_array_new() };
    l.hosts = g_strsplit(p[3], "\n", 0);
    l.urls = g_strsplit(p[4], "\n", 0);
    l.names = g_strsplit(p[5], "\n", 0);
    WebKitWebsiteDataManager *m = webkit_website_data_manager_new("base-data-directory", p[2], "base-cache-directory", p[2], NULL);
    WebKitWebContext *c = webkit_web_context_new_with_website_data_manager(m);
    l.view = WEBKIT_WEB_VIEW(webkit_web_view_new_with_context(c));
    l.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(l.window), p[0]);
    gtk_window_set_default_size(GTK_WINDOW(l.window), (int)width, (int)height);
    gtk_container_add(GTK_CONTAINER(l.window), GTK_WIDGET(l.view));
    g_signal_connect(l.view, "decide-policy", G_CALLBACK(decide), &l);
    g_signal_connect(l.view, "create", G_CALLBACK(on_create), &l);
    g_signal_connect(l.window, "destroy", G_CALLBACK(closed), &l);
    webkit_web_view_load_uri(l.view, p[1]);
    gtk_widget_show_all(l.window);
    gtk_window_present(GTK_WINDOW(l.window));
    g_timeout_add(1000, look, &l);
    g_timeout_add(250, control, &l);
    g_timeout_add_seconds(seconds, expired, &l);
    gtk_main();
    g_ptr_array_free(l.popups, TRUE);
    return l.result;
}

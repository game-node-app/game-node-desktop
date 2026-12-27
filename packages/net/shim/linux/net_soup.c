/* Linux HTTP shim over libsoup 3 (GnuTLS): raw responses, no redirects, no cookies, no proxy
 * unless asked, certificate verification always on. Each request owns a private GMainContext.
 * Requests to one origin share a SoupSession, and so its connections, for as long as they come close
 * together. The session has no cookie jar, and no request uses its authentication cache. What a
 * request says about its user is in its own headers, so a connection knows nothing about a user.
 * Decompression and policy (budgets, redirects, address checks) live in Blood. */
#include "../net_errors.h"

#include <gio/gio.h>
#include <glib.h>
#include <libsoup/soup.h>
#include <libsoup/soup-content-decoder.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Limits of the shared connections. A request above them gets a connection of its own, and never waits. */
#define POOLS 8
#define POOL_USERS 6
#define POOL_CONNECTIONS 8
/* Below the time after which common servers and routers forget a quiet connection. */
#define POOL_REST_US (30 * G_USEC_PER_SEC)
/* How long a used connection may leave a sent request without a sign of life from the other computer. */
#define DEAD_AFTER_MS 5000u

/* The connections to one origin, through one choice of proxy. */
typedef struct Pool {
    char *key;
    SoupSession *session;
    int users;
    int listed;
    gint64 used_us;
    gint64 slept_us;
    struct Pool *next;
} Pool;

typedef struct NetCancel {
    atomic_int refs;
    atomic_int triggered;
    GCancellable *cancellable;
} NetCancel;

typedef struct NetTransfer {
    GMainContext *ctx;
    SoupSession *session;
    Pool *pool; /* NULL when the session belongs to this transfer alone */
    GSocket *socket; /* of a connection that this transfer opened */
    char *proxies;
    SoupMessage *msg;
    GInputStream *stream;
    GCancellable *cancellable;
    NetCancel *token;
    gulong token_handler;
    GSource *timer;
    gint64 total_deadline_us;
    gint64 connect_deadline_us;
    gint64 connect_us;
    gint64 idle_us;
    gint64 idle_deadline_us;
    int connected;
    int opened; /* this transfer opened a connection */
    int repeated;
    int failed;
    int timed_out;
    int connect_timed_out;
    atomic_int user_cancelled;
    int op_done;
    GError *op_error;
    gssize op_result;
    int has_status;
    guint status;
    uint8_t *header_blob;
    size_t header_blob_len;
} NetTransfer;

static GMutex pool_lock;
static GCond pool_wake;
static Pool *pools;
static int sweeping;
static gint64 pool_rest_us = POOL_REST_US;

/* For the tests, which cannot wait for the real time. */
void blood_net_rest_ms(uint32_t ms) {
    g_mutex_lock(&pool_lock);
    pool_rest_us = ms == 0u ? POOL_REST_US : (gint64)ms * 1000;
    g_cond_signal(&pool_wake);
    g_mutex_unlock(&pool_lock);
}

/* This clock goes on while the computer sleeps. */
static gint64 boot_time(void) {
    struct timespec now;
    if (clock_gettime(CLOCK_BOOTTIME, &now) != 0) return g_get_monotonic_time();
    return (gint64)now.tv_sec * G_USEC_PER_SEC + now.tv_nsec / 1000;
}

static gint64 slept_time(void) { return boot_time() - g_get_monotonic_time(); }

static SoupSession *new_session(int use_proxy, guint connections) {
    GProxyResolver *resolver = use_proxy == 0 ? g_simple_proxy_resolver_new(NULL, NULL) : g_object_ref(g_proxy_resolver_get_default());
    SoupSession *session = soup_session_new_with_options(
        "max-conns", connections, "max-conns-per-host", connections,
        "timeout", 0u, "idle-timeout", 0u, "proxy-resolver", resolver, NULL);
    if (resolver != NULL) g_object_unref(resolver);
    /* Decompression is done by Blood so decoded budgets apply; libsoup must not add
     * Accept-Encoding or strip Content-Encoding behind our back. */
    if (session != NULL) soup_session_remove_feature_by_type(session, SOUP_TYPE_CONTENT_DECODER);
    return session;
}

/* Takes the pool out of the list. The caller holds the lock. */
static void unlist(Pool *pool) {
    if (!pool->listed) return;
    Pool **at = &pools;
    while (*at != pool) at = &(*at)->next;
    *at = pool->next;
    pool->next = NULL;
    pool->listed = 0;
}

/* Closes the connections of a chain of pools that nobody uses or can find. Not under the lock. */
static void close_pools(Pool *chain) {
    while (chain != NULL) {
        Pool *next = chain->next;
        soup_session_abort(chain->session);
        g_object_unref(chain->session);
        g_free(chain->key);
        g_free(chain);
        chain = next;
    }
}

/* Unlists the pools that rested for too long, and gives them. The caller holds the lock. */
static Pool *take_rested(void) {
    Pool *chain = NULL;
    gint64 now = boot_time();
    for (Pool *pool = pools; pool != NULL;) {
        Pool *next = pool->next;
        if (pool->users == 0 && now - pool->used_us >= pool_rest_us) {
            unlist(pool);
            pool->next = chain;
            chain = pool;
        }
        pool = next;
    }
    return chain;
}

/* Closes the connections that rest, and ends when none is left. */
static gpointer sweep(gpointer data) {
    (void)data;
    g_mutex_lock(&pool_lock);
    for (;;) {
        Pool *rested = take_rested();
        if (rested != NULL) {
            g_mutex_unlock(&pool_lock);
            close_pools(rested);
            g_mutex_lock(&pool_lock);
            continue;
        }
        gint64 first = 0;
        for (Pool *pool = pools; pool != NULL; pool = pool->next) {
            if (pool->users == 0 && (first == 0 || pool->used_us < first)) first = pool->used_us;
        }
        /* The end of a transfer starts this thread again. */
        if (first == 0) break;
        gint64 left = first + pool_rest_us - boot_time();
        g_cond_wait_until(&pool_wake, &pool_lock, g_get_monotonic_time() + MAX(left, 1000));
    }
    sweeping = 0;
    g_mutex_unlock(&pool_lock);
    return NULL;
}

/* The pool for `key`, or NULL when the limits are reached. */
static Pool *take_pool(const char *key, int use_proxy) {
    g_mutex_lock(&pool_lock);
    Pool *closing = take_rested();
    gint64 slept = slept_time();
    Pool *found = NULL;
    Pool *oldest = NULL;
    int count = 0;
    for (Pool *pool = pools; pool != NULL;) {
        Pool *next = pool->next;
        if (slept - pool->slept_us > G_USEC_PER_SEC) {
            /* The computer slept since then: the other side has probably forgotten these connections. */
            unlist(pool);
            if (pool->users == 0) {
                pool->next = closing;
                closing = pool;
            }
        } else {
            count++;
            if (strcmp(pool->key, key) == 0) found = pool;
            if (pool->users == 0 && (oldest == NULL || pool->used_us < oldest->used_us)) oldest = pool;
        }
        pool = next;
    }
    if (found == NULL && (count < POOLS || oldest != NULL)) {
        SoupSession *session = new_session(use_proxy, POOL_CONNECTIONS);
        if (session != NULL) {
            if (count >= POOLS) {
                unlist(oldest);
                oldest->next = closing;
                closing = oldest;
            }
            found = g_new0(Pool, 1);
            found->key = g_strdup(key);
            found->session = session;
            found->slept_us = slept;
            found->listed = 1;
            found->next = pools;
            pools = found;
        }
    }
    if (found != NULL && found->users >= POOL_USERS) found = NULL;
    if (found != NULL) found->users++;
    g_mutex_unlock(&pool_lock);
    close_pools(closing);
    return found;
}

/* Ends one use. After a failure no later request may use these connections. */
static void give_pool(Pool *pool, int failed) {
    g_mutex_lock(&pool_lock);
    pool->users--;
    pool->used_us = boot_time();
    if (failed) unlist(pool);
    int closing = !pool->listed && pool->users == 0;
    if (!closing && pool->users == 0 && !sweeping) {
        GThread *thread = g_thread_try_new("net-rest", sweep, NULL, NULL);
        if (thread != NULL) {
            sweeping = 1;
            g_thread_unref(thread);
        } else {
            unlist(pool);
            closing = 1;
        }
    }
    g_mutex_unlock(&pool_lock);
    if (closing) close_pools(pool);
}

static NetCancel *cancel_of(uint64_t handle) {
    return (NetCancel *)(uintptr_t)handle;
}

static char *copy_text(const uint8_t *data, size_t len) {
    char *out = (char *)malloc(len + 1u);
    if (out == NULL) return NULL;
    if (len > 0u && data != NULL) memcpy(out, data, len);
    out[len] = '\0';
    return out;
}

uint64_t blood_net_cancel_new(void) {
    NetCancel *c = (NetCancel *)calloc(1u, sizeof(NetCancel));
    if (c == NULL) return 0u;
    atomic_init(&c->refs, 1);
    atomic_init(&c->triggered, 0);
    c->cancellable = g_cancellable_new();
    if (c->cancellable == NULL) {
        free(c);
        return 0u;
    }
    return (uint64_t)(uintptr_t)c;
}

uint64_t blood_net_cancel_share(uint64_t handle) {
    NetCancel *c = cancel_of(handle);
    if (c == NULL) return 0u;
    atomic_fetch_add(&c->refs, 1);
    return handle;
}

void blood_net_cancel_trigger(uint64_t handle) {
    NetCancel *c = cancel_of(handle);
    if (c == NULL) return;
    atomic_store(&c->triggered, 1);
    if (c->cancellable != NULL) g_cancellable_cancel(c->cancellable);
}

int32_t blood_net_cancel_triggered(uint64_t handle) {
    NetCancel *c = cancel_of(handle);
    if (c == NULL) return 0;
    return atomic_load(&c->triggered) != 0 ? 1 : 0;
}

void blood_net_cancel_release(uint64_t handle) {
    NetCancel *c = cancel_of(handle);
    if (c == NULL) return;
    if (atomic_fetch_sub(&c->refs, 1) == 1) {
        if (c->cancellable != NULL) g_object_unref(c->cancellable);
        free(c);
    }
}

static gboolean on_deadline(gpointer data) {
    NetTransfer *t = (NetTransfer *)data;
    gint64 now = g_get_monotonic_time();
    if (t->total_deadline_us > 0 && now >= t->total_deadline_us) {
        t->timed_out = 1;
    } else if (!t->connected && t->connect_deadline_us > 0 && now >= t->connect_deadline_us) {
        t->connect_timed_out = 1;
    } else if (t->idle_deadline_us > 0 && now >= t->idle_deadline_us) {
        t->timed_out = 1;
    } else {
        t->timed_out = 1;
    }
    if (t->cancellable != NULL) g_cancellable_cancel(t->cancellable);
    return G_SOURCE_REMOVE;
}

static void arm_timer(NetTransfer *t) {
    if (t->timer != NULL) {
        g_source_destroy(t->timer);
        g_source_unref(t->timer);
        t->timer = NULL;
    }
    gint64 deadline = 0;
    if (t->total_deadline_us > 0) deadline = t->total_deadline_us;
    if (!t->connected && t->connect_deadline_us > 0 &&
        (deadline == 0 || t->connect_deadline_us < deadline)) {
        deadline = t->connect_deadline_us;
    }
    if (t->idle_deadline_us > 0 && (deadline == 0 || t->idle_deadline_us < deadline)) {
        deadline = t->idle_deadline_us;
    }
    if (deadline == 0) return;
    gint64 now = g_get_monotonic_time();
    gint64 remain = deadline - now;
    guint ms = remain <= 0 ? 1u : (guint)((remain + 999) / 1000);
    GSource *source = g_timeout_source_new(ms);
    g_source_set_callback(source, on_deadline, t, NULL);
    g_source_attach(source, t->ctx);
    t->timer = source;
}

static void on_network_event(SoupMessage *msg, GSocketClientEvent event, GIOStream *connection, gpointer data) {
    (void)msg;
    NetTransfer *t = (NetTransfer *)data;
    t->opened = 1;
    if (event == G_SOCKET_CLIENT_CONNECTED && G_IS_SOCKET_CONNECTION(connection)) {
        g_set_object(&t->socket, g_socket_connection_get_socket(G_SOCKET_CONNECTION(connection)));
    }
    if (!t->connected && event == G_SOCKET_CLIENT_COMPLETE) {
        t->connected = 1;
        arm_timer(t);
    }
}

/* A used connection has no network events, so the wait for a connection ends here too. */
static void on_starting(SoupMessage *msg, gpointer data) {
    (void)msg;
    NetTransfer *t = (NetTransfer *)data;
    if (!t->connected) {
        t->connected = 1;
        arm_timer(t);
    }
}

/* A request goes out for the second and last time, on a connection that nobody used. */
static void repeat_fresh(NetTransfer *t) {
    t->repeated = 1;
    t->connected = 0;
    if (t->connect_us > 0) t->connect_deadline_us = g_get_monotonic_time() + t->connect_us;
    soup_message_add_flags(t->msg, SOUP_MESSAGE_NEW_CONNECTION);
    arm_timer(t);
}

/* libsoup itself repeats a GET when a used connection was closed before the first byte of an answer. */
static void on_restarted(SoupMessage *msg, gpointer data) {
    (void)msg;
    repeat_fresh((NetTransfer *)data);
}

static void on_token_cancelled(GCancellable *cancellable, gpointer data) {
    (void)cancellable;
    NetTransfer *t = (NetTransfer *)data;
    atomic_store(&t->user_cancelled, 1);
    if (t->cancellable != NULL) g_cancellable_cancel(t->cancellable);
}

static int32_t classify_error(NetTransfer *t, const GError *error) {
    if (atomic_load(&t->user_cancelled) || (t->token != NULL && atomic_load(&t->token->triggered) != 0)) {
        return BLOOD_NET_ERR_CANCELLED;
    }
    if (t->timed_out || t->connect_timed_out) return BLOOD_NET_ERR_TIMEOUT;
    if (error == NULL) return BLOOD_NET_ERR_PROTOCOL;
    if (error->domain == G_TLS_ERROR) return BLOOD_NET_ERR_TLS;
    if (error->domain == G_RESOLVER_ERROR) return BLOOD_NET_ERR_DNS;
    if (error->domain == SOUP_SESSION_ERROR) return BLOOD_NET_ERR_PROTOCOL;
    if (error->domain == G_IO_ERROR) {
        switch (error->code) {
            case G_IO_ERROR_CANCELLED:
                return atomic_load(&t->user_cancelled) ? BLOOD_NET_ERR_CANCELLED : BLOOD_NET_ERR_TIMEOUT;
            case G_IO_ERROR_TIMED_OUT:
                return BLOOD_NET_ERR_TIMEOUT;
            case G_IO_ERROR_HOST_NOT_FOUND:
                return BLOOD_NET_ERR_DNS;
            case G_IO_ERROR_CONNECTION_REFUSED:
            case G_IO_ERROR_NETWORK_UNREACHABLE:
            case G_IO_ERROR_HOST_UNREACHABLE:
            case G_IO_ERROR_PROXY_FAILED:
            case G_IO_ERROR_PROXY_AUTH_FAILED:
            case G_IO_ERROR_PROXY_NEED_AUTH:
            case G_IO_ERROR_PROXY_NOT_ALLOWED:
            case G_IO_ERROR_NOT_CONNECTED:
            case G_IO_ERROR_ADDRESS_IN_USE:
                return BLOOD_NET_ERR_CONNECT;
            case G_IO_ERROR_PARTIAL_INPUT:
            case G_IO_ERROR_INVALID_DATA:
                return BLOOD_NET_ERR_PROTOCOL;
            default:
                return BLOOD_NET_ERR_IO;
        }
    }
    return BLOOD_NET_ERR_IO;
}

static void on_send_ready(GObject *source, GAsyncResult *result, gpointer data) {
    NetTransfer *t = (NetTransfer *)data;
    GError *error = NULL;
    t->stream = soup_session_send_finish(SOUP_SESSION(source), result, &error);
    t->op_error = error;
    t->op_done = 1;
}

static void on_read_ready(GObject *source, GAsyncResult *result, gpointer data) {
    NetTransfer *t = (NetTransfer *)data;
    GError *error = NULL;
    t->op_result = g_input_stream_read_finish(G_INPUT_STREAM(source), result, &error);
    t->op_error = error;
    t->op_done = 1;
}

static void on_proxies(GObject *source, GAsyncResult *result, gpointer data) {
    NetTransfer *t = (NetTransfer *)data;
    char **list = g_proxy_resolver_lookup_finish(G_PROXY_RESOLVER(source), result, &t->op_error);
    if (list != NULL) t->proxies = g_strjoinv(" ", list);
    g_strfreev(list);
    t->op_done = 1;
}

/* An iteration that dispatched nothing is not the end: the wake-up can come early. */
static void pump_op(NetTransfer *t) {
    while (!t->op_done) g_main_context_iteration(t->ctx, TRUE);
}

static void send_message(NetTransfer *t) {
    t->op_done = 0;
    /* libsoup never lets a thread use an HTTP/2 connection that another thread opened. It forgets this
     * choice at the end of a message. */
    soup_message_set_force_http1(t->msg, TRUE);
    soup_session_send_async(t->session, t->msg, G_PRIORITY_DEFAULT, t->cancellable, on_send_ready, t);
    pump_op(t);
}

static int stopped(NetTransfer *t) {
    return atomic_load(&t->user_cancelled) || t->timed_out || t->connect_timed_out;
}

/* Early versions of libsoup 3 do not let several threads use one session. The shared connections were tested with
 * 3.6, so an older library on the computer of the user gets a session for each request, as before. */
static int may_share_session(void) {
    return soup_get_major_version() == 3 && soup_get_minor_version() >= 6;
}

/* Finds the session for the message. A write gets a new connection: on a used one that the server
 * just closed, nobody could tell whether the write arrived. So does an address with a password. */
static void choose_session(NetTransfer *t, int use_proxy) {
    GUri *uri = soup_message_get_uri(t->msg);
    const char *method = soup_message_get_method(t->msg);
    int read_only = strcmp(method, "GET") == 0 || strcmp(method, "HEAD") == 0;
    if (!read_only) soup_message_add_flags(t->msg, SOUP_MESSAGE_NEW_CONNECTION);
    if (g_uri_get_userinfo(uri) == NULL && may_share_session()) {
        char *origin = g_uri_join(G_URI_FLAGS_NONE, g_uri_get_scheme(uri), NULL, g_uri_get_host(uri), g_uri_get_port(uri), "", NULL, NULL);
        int known = 1;
        /* The user can change the proxy while a connection is open, so it is a part of the key. */
        if (use_proxy != 0) {
            t->op_done = 0;
            g_proxy_resolver_lookup_async(g_proxy_resolver_get_default(), origin, t->cancellable, on_proxies, t);
            pump_op(t);
            known = t->proxies != NULL;
            g_clear_error(&t->op_error);
        }
        if (known && !stopped(t)) {
            char *key = g_strdup_printf("%d %s %s", use_proxy != 0, origin, t->proxies != NULL ? t->proxies : "");
            t->pool = take_pool(key, use_proxy);
            g_free(key);
        }
        g_free(origin);
    }
    if (t->pool != NULL) {
        t->session = g_object_ref(t->pool->session);
    } else {
        soup_message_add_flags(t->msg, SOUP_MESSAGE_NEW_CONNECTION);
        t->session = new_session(use_proxy, 1u);
    }
}

static void collect_headers(NetTransfer *t) {
    SoupMessageHeaders *headers = soup_message_get_response_headers(t->msg);
    SoupMessageHeadersIter iter;
    soup_message_headers_iter_init(&iter, headers);
    GString *blob = g_string_new(NULL);
    const char *name = NULL;
    const char *value = NULL;
    while (soup_message_headers_iter_next(&iter, &name, &value)) {
        if (name == NULL || value == NULL) continue;
        for (const char *p = name; *p != '\0'; ++p) {
            g_string_append_c(blob, g_ascii_tolower((guchar)*p));
        }
        g_string_append(blob, ": ");
        for (const char *p = value; *p != '\0'; ++p) {
            if (*p != '\r' && *p != '\n') g_string_append_c(blob, *p);
        }
        g_string_append_c(blob, '\n');
    }
    t->header_blob_len = blob->len;
    t->header_blob = (uint8_t *)g_string_free(blob, FALSE);
}

static int append_request_headers(SoupMessage *msg, const uint8_t *blob, size_t blob_len) {
    size_t i = 0;
    while (i < blob_len) {
        size_t end = i;
        while (end < blob_len && blob[end] != '\n') ++end;
        size_t line_end = end;
        if (line_end > i && blob[line_end - 1u] == '\r') --line_end;
        if (line_end > i) {
            size_t colon = i;
            while (colon < line_end && blob[colon] != ':') ++colon;
            if (colon == line_end) return BLOOD_NET_ERR_PROTOCOL;
            size_t name_end = colon;
            while (name_end > i && (blob[name_end - 1u] == ' ' || blob[name_end - 1u] == '\t')) --name_end;
            size_t value_at = colon + 1u;
            while (value_at < line_end && (blob[value_at] == ' ' || blob[value_at] == '\t')) ++value_at;
            char *name = copy_text(blob + i, name_end - i);
            char *value = copy_text(blob + value_at, line_end - value_at);
            if (name == NULL || value == NULL) {
                free(name);
                free(value);
                return BLOOD_NET_ERR_IO;
            }
            soup_message_headers_append(soup_message_get_request_headers(msg), name, value);
            free(name);
            free(value);
        }
        i = end + 1u;
    }
    return BLOOD_NET_OK;
}

static void free_transfer(NetTransfer *t) {
    if (t == NULL) return;
    if (t->timer != NULL) {
        g_source_destroy(t->timer);
        g_source_unref(t->timer);
    }
    if (t->token != NULL) {
        if (t->cancellable != NULL && t->token_handler != 0) {
            g_cancellable_disconnect(t->token->cancellable, t->token_handler);
        }
        blood_net_cancel_release((uint64_t)(uintptr_t)t->token);
    }
    if (t->cancellable != NULL) g_object_unref(t->cancellable);
    if (t->stream != NULL) g_object_unref(t->stream);
    if (t->session != NULL) {
        if (t->pool == NULL) soup_session_abort(t->session);
        g_object_unref(t->session);
    }
    if (t->msg != NULL) {
        g_signal_handlers_disconnect_by_data(t->msg, t);
        g_object_unref(t->msg);
    }
    if (t->socket != NULL) g_object_unref(t->socket);
    if (t->ctx != NULL) {
        while (g_main_context_iteration(t->ctx, FALSE)) {}
        g_main_context_pop_thread_default(t->ctx);
        g_main_context_unref(t->ctx);
    }
    if (t->pool != NULL) give_pool(t->pool, t->failed && !atomic_load(&t->user_cancelled));
    g_free(t->proxies);
    g_free(t->header_blob);
    free(t);
}

int64_t blood_net_send(
    const uint8_t *url, size_t url_len,
    const uint8_t *method, size_t method_len,
    const uint8_t *headers, size_t headers_len,
    const uint8_t *body, size_t body_len,
    const uint8_t *user_agent, size_t user_agent_len,
    int32_t use_proxy,
    uint32_t connect_timeout_ms,
    uint32_t total_timeout_ms,
    uint64_t cancel_token,
    uint32_t idle_timeout_ms
) {
    if (cancel_token != 0u && blood_net_cancel_triggered(cancel_token) != 0) {
        return BLOOD_NET_ERR_CANCELLED;
    }
    char *url_text = copy_text(url, url_len);
    char *method_text = (method_len > 0u && method != NULL) ? copy_text(method, method_len) : copy_text((const uint8_t *)"GET", 3u);
    char *ua_text = (user_agent_len > 0u && user_agent != NULL) ? copy_text(user_agent, user_agent_len) : NULL;
    if (url_text == NULL || method_text == NULL) {
        free(url_text);
        free(method_text);
        free(ua_text);
        return BLOOD_NET_ERR_IO;
    }

    NetTransfer *t = (NetTransfer *)calloc(1u, sizeof(NetTransfer));
    if (t == NULL) {
        free(url_text);
        free(method_text);
        free(ua_text);
        return BLOOD_NET_ERR_IO;
    }
    t->ctx = g_main_context_new();
    t->cancellable = g_cancellable_new();
    if (t->ctx == NULL || t->cancellable == NULL) {
        if (t->ctx != NULL) g_main_context_unref(t->ctx);
        t->ctx = NULL;
        free(url_text);
        free(method_text);
        free(ua_text);
        free_transfer(t);
        return BLOOD_NET_ERR_IO;
    }
    /* The session, its streams and its teardown all need this context; see free_transfer. */
    g_main_context_push_thread_default(t->ctx);
    gint64 now = g_get_monotonic_time();
    if (total_timeout_ms > 0u) t->total_deadline_us = now + (gint64)total_timeout_ms * 1000;
    t->connect_us = (gint64)connect_timeout_ms * 1000;
    if (connect_timeout_ms > 0u) t->connect_deadline_us = now + t->connect_us;
    if (idle_timeout_ms > 0u) {
        t->idle_us = (gint64)idle_timeout_ms * 1000;
        t->idle_deadline_us = now + t->idle_us;
    }
    if (cancel_token != 0u) {
        NetCancel *token = cancel_of(blood_net_cancel_share(cancel_token));
        t->token = token;
        if (token != NULL) {
            if (atomic_load(&token->triggered) != 0) {
                t->user_cancelled = 1;
                g_cancellable_cancel(t->cancellable);
            } else {
                t->token_handler = g_cancellable_connect(token->cancellable, G_CALLBACK(on_token_cancelled), t, NULL);
            }
        }
    }

    t->msg = soup_message_new(method_text, url_text);
    free(url_text);
    free(method_text);
    if (t->msg == NULL) {
        free(ua_text);
        free_transfer(t);
        return BLOOD_NET_ERR_BAD_URL;
    }
    soup_message_set_flags(t->msg, SOUP_MESSAGE_NO_REDIRECT | SOUP_MESSAGE_DO_NOT_USE_AUTH_CACHE);
    g_signal_connect(t->msg, "network-event", G_CALLBACK(on_network_event), t);
    g_signal_connect(t->msg, "starting", G_CALLBACK(on_starting), t);
    g_signal_connect(t->msg, "restarted", G_CALLBACK(on_restarted), t);

    int32_t header_status = append_request_headers(t->msg, headers, headers_len);
    soup_message_headers_replace(soup_message_get_request_headers(t->msg), "User-Agent",
                                 ua_text != NULL ? ua_text : "GameNode-Desktop/0.1.0 plugin-fetch");
    free(ua_text);
    if (header_status != BLOOD_NET_OK) {
        free_transfer(t);
        return header_status;
    }
    if (body_len > 0u && body != NULL) {
        GBytes *bytes = g_bytes_new(body, body_len);
        soup_message_set_request_body_from_bytes(t->msg, NULL, bytes);
        g_bytes_unref(bytes);
    }

    if (!atomic_load(&t->user_cancelled)) {
        arm_timer(t);
        choose_session(t, use_proxy);
        if (t->session != NULL && !stopped(t)) {
            send_message(t);
            /* The used connection was dead, for example after a change of the network. A request that can
             * change something has a new connection, so it never comes here. */
            if (t->op_error != NULL && t->pool != NULL && !t->opened && !t->repeated && !stopped(t)) {
                g_clear_error(&t->op_error);
                t->failed = 1;
                repeat_fresh(t);
                send_message(t);
            }
        }
    }

    if (stopped(t) || t->op_error != NULL) {
        int32_t code = classify_error(t, t->op_error);
        if (t->op_error != NULL) g_error_free(t->op_error);
        t->failed = 1;
        free_transfer(t);
        return code;
    }
    if (t->stream == NULL) {
        free_transfer(t);
        return BLOOD_NET_ERR_PROTOCOL;
    }
    t->status = soup_message_get_status(t->msg);
    t->has_status = 1;
    /* The request is out, so from here this limit is only for the next request on this connection. */
    if (t->socket != NULL && t->pool != NULL) {
        guint limit = DEAD_AFTER_MS;
        setsockopt(g_socket_get_fd(t->socket), IPPROTO_TCP, TCP_USER_TIMEOUT, &limit, sizeof(limit));
    }
    collect_headers(t);
    if (t->idle_us > 0) t->idle_deadline_us = g_get_monotonic_time() + t->idle_us;
    return (int64_t)(uintptr_t)t;
}

int32_t blood_net_status(uint64_t handle) {
    NetTransfer *t = (NetTransfer *)(uintptr_t)handle;
    if (t == NULL || !t->has_status) return -1;
    return (int32_t)t->status;
}

int64_t blood_net_headers_len(uint64_t handle) {
    NetTransfer *t = (NetTransfer *)(uintptr_t)handle;
    if (t == NULL) return BLOOD_NET_ERR_PROTOCOL;
    return (int64_t)t->header_blob_len;
}

int64_t blood_net_copy_headers(uint64_t handle, uint8_t *out, size_t out_len) {
    NetTransfer *t = (NetTransfer *)(uintptr_t)handle;
    if (t == NULL) return BLOOD_NET_ERR_PROTOCOL;
    if (out_len < t->header_blob_len) return BLOOD_NET_ERR_TOO_LARGE;
    if (t->header_blob_len > 0u && out != NULL) memcpy(out, t->header_blob, t->header_blob_len);
    return (int64_t)t->header_blob_len;
}

int64_t blood_net_read(uint64_t handle, uint8_t *out, size_t out_len) {
    NetTransfer *t = (NetTransfer *)(uintptr_t)handle;
    if (t == NULL) return BLOOD_NET_ERR_PROTOCOL;
    if (out_len == 0u) return 0;
    if (out == NULL) return BLOOD_NET_ERR_PROTOCOL;
    if (t->stream == NULL) return 0;
    if (atomic_load(&t->user_cancelled) || t->timed_out) return classify_error(t, NULL);
    t->op_done = 0;
    t->op_result = 0;
    t->op_error = NULL;
    if (t->idle_us > 0) t->idle_deadline_us = g_get_monotonic_time() + t->idle_us;
    arm_timer(t);
    g_input_stream_read_async(t->stream, out, out_len, G_PRIORITY_DEFAULT, t->cancellable, on_read_ready, t);
    pump_op(t);
    if (stopped(t)) {
        t->failed = 1;
        if (t->op_error != NULL) g_error_free(t->op_error);
        return classify_error(t, NULL);
    }
    if (t->op_error != NULL) {
        t->failed = 1;
        int32_t code = classify_error(t, t->op_error);
        g_error_free(t->op_error);
        t->op_error = NULL;
        return code;
    }
    if (t->op_result < 0) return BLOOD_NET_ERR_IO;
    return (int64_t)t->op_result;
}

void blood_net_close(uint64_t handle) {
    NetTransfer *t = (NetTransfer *)(uintptr_t)handle;
    if (t == NULL) return;
    free_transfer(t);
}

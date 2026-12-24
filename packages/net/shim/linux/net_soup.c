/* Linux HTTP shim over libsoup 3 (GnuTLS): raw responses, no redirects, no cookies, no proxy
 * unless asked, certificate verification always on. Each request owns a private GMainContext and
 * a fresh SoupSession so no connection, authentication state or cookie can leak to another call.
 * Decompression and policy (budgets, redirects, address checks) live in Blood. */
#include "../net_errors.h"

#include <gio/gio.h>
#include <glib.h>
#include <libsoup/soup.h>
#include <libsoup/soup-content-decoder.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct NetCancel {
    atomic_int refs;
    atomic_int triggered;
    GCancellable *cancellable;
} NetCancel;

typedef struct NetTransfer {
    GMainContext *ctx;
    SoupSession *session;
    SoupMessage *msg;
    GInputStream *stream;
    GCancellable *cancellable;
    NetCancel *token;
    gulong token_handler;
    GSource *timer;
    gint64 total_deadline_us;
    gint64 connect_deadline_us;
    int connected;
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
    (void)connection;
    NetTransfer *t = (NetTransfer *)data;
    if (!t->connected && event == G_SOCKET_CLIENT_COMPLETE) {
        t->connected = 1;
        arm_timer(t);
    }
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

/* An iteration that dispatched nothing is not the end: the wake-up can come early. */
static void pump_op(NetTransfer *t) {
    while (!t->op_done) g_main_context_iteration(t->ctx, TRUE);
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
        soup_session_abort(t->session);
        g_object_unref(t->session);
    }
    if (t->msg != NULL) {
        g_signal_handlers_disconnect_by_func(t->msg, (gpointer)on_network_event, t);
        g_object_unref(t->msg);
    }
    if (t->ctx != NULL) {
        while (g_main_context_iteration(t->ctx, FALSE)) {}
        g_main_context_pop_thread_default(t->ctx);
        g_main_context_unref(t->ctx);
    }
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
    uint64_t cancel_token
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
    if (connect_timeout_ms > 0u) t->connect_deadline_us = now + (gint64)connect_timeout_ms * 1000;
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

    GProxyResolver *resolver = NULL;
    if (use_proxy == 0) resolver = g_simple_proxy_resolver_new(NULL, NULL);
    else resolver = g_object_ref(g_proxy_resolver_get_default());
    t->session = soup_session_new_with_options(
        "user-agent", ua_text != NULL ? ua_text : "GameNode-Desktop/0.1.0 plugin-fetch",
        "max-conns", 1u,
        "max-conns-per-host", 1u,
        "timeout", 0u,
        "idle-timeout", 0u,
        "proxy-resolver", resolver,
        NULL
    );
    if (resolver != NULL) g_object_unref(resolver);
    free(ua_text);
    if (t->session == NULL) {
        free(url_text);
        free(method_text);
        free_transfer(t);
        return BLOOD_NET_ERR_IO;
    }
    /* Decompression is done by Blood so decoded budgets apply; libsoup must not add
     * Accept-Encoding or strip Content-Encoding behind our back. */
    soup_session_remove_feature_by_type(t->session, SOUP_TYPE_CONTENT_DECODER);

    t->msg = soup_message_new(method_text, url_text);
    free(url_text);
    free(method_text);
    if (t->msg == NULL) {
        free_transfer(t);
        return BLOOD_NET_ERR_BAD_URL;
    }
    soup_message_set_flags(t->msg, SOUP_MESSAGE_NO_REDIRECT | SOUP_MESSAGE_NEW_CONNECTION | SOUP_MESSAGE_DO_NOT_USE_AUTH_CACHE);
    g_signal_connect(t->msg, "network-event", G_CALLBACK(on_network_event), t);

    int32_t header_status = append_request_headers(t->msg, headers, headers_len);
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
        t->op_done = 0;
        soup_session_send_async(t->session, t->msg, G_PRIORITY_DEFAULT, t->cancellable, on_send_ready, t);
        pump_op(t);
    } else {
        t->op_done = 1;
    }

    if (atomic_load(&t->user_cancelled) || t->timed_out || t->connect_timed_out) {
        int32_t code = classify_error(t, t->op_error);
        if (t->op_error != NULL) g_error_free(t->op_error);
        free_transfer(t);
        return code;
    }
    if (t->op_error != NULL) {
        int32_t code = classify_error(t, t->op_error);
        g_error_free(t->op_error);
        free_transfer(t);
        return code;
    }
    if (t->stream == NULL) {
        free_transfer(t);
        return BLOOD_NET_ERR_PROTOCOL;
    }
    t->status = soup_message_get_status(t->msg);
    t->has_status = 1;
    collect_headers(t);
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
    arm_timer(t);
    g_input_stream_read_async(t->stream, out, out_len, G_PRIORITY_DEFAULT, t->cancellable, on_read_ready, t);
    pump_op(t);
    if (atomic_load(&t->user_cancelled) || t->timed_out || t->connect_timed_out) {
        if (t->op_error != NULL) g_error_free(t->op_error);
        return classify_error(t, NULL);
    }
    if (t->op_error != NULL) {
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

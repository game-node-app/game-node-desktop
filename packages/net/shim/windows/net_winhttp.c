/* Windows HTTP shim over WinHTTP: raw responses, no redirects, no cookies, no proxy unless asked,
 * certificate verification always on. Asynchronous WinHTTP calls are waited on with an event so
 * deadlines and cancellation can close the request promptly. Decompression and policy live in
 * Blood; nothing here logs. */
#define _WIN32_WINNT 0x0A00
#include "../net_errors.h"

#include <windows.h>
#include <winhttp.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

typedef struct NetCancel {
    LONG refs;
    volatile LONG triggered;
    HANDLE event;
} NetCancel;

typedef struct NetBuf {
    char *data;
    size_t len;
    size_t cap;
} NetBuf;

struct Shared;

typedef struct NetTransfer {
    CRITICAL_SECTION lock;
    int lock_ready;
    HANDLE op_event;
    HANDLE closing_event;
    HINTERNET hSession;
    struct Shared *shared; /* NULL when the session belongs to this transfer alone */
    HINTERNET hConnect;
    HINTERNET hRequest;
    NetCancel *token;
    int op_done;
    DWORD op_error;
    DWORD bytes_read;
    int connected;
    int has_status;
    int status;
    uint8_t *header_blob;
    size_t header_blob_len;
    ULONGLONG total_deadline;
    ULONGLONG connect_deadline;
    DWORD idle_ms;
    ULONGLONG idle_deadline;
} NetTransfer;

static NetCancel *cancel_of(uint64_t handle) {
    return (NetCancel *)(uintptr_t)handle;
}

uint64_t blood_net_cancel_new(void) {
    NetCancel *c = (NetCancel *)calloc(1u, sizeof(NetCancel));
    if (c == NULL) return 0u;
    c->event = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (c->event == NULL) {
        free(c);
        return 0u;
    }
    c->refs = 1;
    c->triggered = 0;
    return (uint64_t)(uintptr_t)c;
}

uint64_t blood_net_cancel_share(uint64_t handle) {
    NetCancel *c = cancel_of(handle);
    if (c == NULL) return 0u;
    InterlockedIncrement(&c->refs);
    return handle;
}

void blood_net_cancel_trigger(uint64_t handle) {
    NetCancel *c = cancel_of(handle);
    if (c == NULL) return;
    InterlockedExchange(&c->triggered, 1);
    SetEvent(c->event);
}

int32_t blood_net_cancel_triggered(uint64_t handle) {
    NetCancel *c = cancel_of(handle);
    if (c == NULL) return 0;
    return InterlockedCompareExchange(&c->triggered, 0, 0) != 0 ? 1 : 0;
}

void blood_net_cancel_release(uint64_t handle) {
    NetCancel *c = cancel_of(handle);
    if (c == NULL) return;
    if (InterlockedDecrement(&c->refs) == 0) {
        if (c->event != NULL) CloseHandle(c->event);
        free(c);
    }
}

static wchar_t *utf8_to_wide(const uint8_t *text, size_t len, int *out_len) {
    if (out_len != NULL) *out_len = 0;
    if (len == 0u) {
        wchar_t *empty = (wchar_t *)calloc(1u, sizeof(wchar_t));
        return empty;
    }
    int needed = MultiByteToWideChar(CP_UTF8, 0, (const char *)text, (int)len, NULL, 0);
    if (needed <= 0) return NULL;
    wchar_t *out = (wchar_t *)calloc((size_t)needed + 1u, sizeof(wchar_t));
    if (out == NULL) return NULL;
    int written = MultiByteToWideChar(CP_UTF8, 0, (const char *)text, (int)len, out, needed);
    if (written <= 0) {
        free(out);
        return NULL;
    }
    if (out_len != NULL) *out_len = written;
    return out;
}

static int32_t map_winhttp_error(DWORD error) {
    switch (error) {
        case ERROR_WINHTTP_TIMEOUT:
            return BLOOD_NET_ERR_TIMEOUT;
        case ERROR_WINHTTP_NAME_NOT_RESOLVED:
            return BLOOD_NET_ERR_DNS;
        case ERROR_WINHTTP_INVALID_URL:
        case ERROR_WINHTTP_UNRECOGNIZED_SCHEME:
            return BLOOD_NET_ERR_BAD_URL;
        case ERROR_WINHTTP_CANNOT_CONNECT:
        case ERROR_WINHTTP_CONNECTION_ERROR:
            return BLOOD_NET_ERR_CONNECT;
        case ERROR_WINHTTP_SECURE_FAILURE:
        case ERROR_WINHTTP_SECURE_CERT_DATE_INVALID:
        case ERROR_WINHTTP_SECURE_CERT_CN_INVALID:
        case ERROR_WINHTTP_SECURE_INVALID_CA:
        case ERROR_WINHTTP_SECURE_CERT_REV_FAILED:
        case ERROR_WINHTTP_SECURE_CHANNEL_ERROR:
        case ERROR_WINHTTP_SECURE_INVALID_CERT:
        case ERROR_WINHTTP_SECURE_CERT_REVOKED:
        case ERROR_WINHTTP_SECURE_CERT_WRONG_USAGE:
        case ERROR_WINHTTP_CLIENT_AUTH_CERT_NEEDED:
        case ERROR_WINHTTP_SECURE_FAILURE_PROXY:
            return BLOOD_NET_ERR_TLS;
        case ERROR_WINHTTP_OPERATION_CANCELLED:
        case ERROR_WINHTTP_SHUTDOWN:
            return BLOOD_NET_ERR_CANCELLED;
        case ERROR_WINHTTP_INVALID_SERVER_RESPONSE:
        case ERROR_WINHTTP_INVALID_HEADER:
        case ERROR_WINHTTP_HEADER_NOT_FOUND:
        case ERROR_WINHTTP_HEADER_COUNT_EXCEEDED:
        case ERROR_WINHTTP_HEADER_SIZE_OVERFLOW:
        case ERROR_WINHTTP_CHUNKED_ENCODING_HEADER_SIZE_OVERFLOW:
        case ERROR_WINHTTP_REDIRECT_FAILED:
        case ERROR_WINHTTP_HTTP_PROTOCOL_MISMATCH:
            return BLOOD_NET_ERR_PROTOCOL;
        default:
            if (error == ERROR_WINHTTP_INCORRECT_HANDLE_STATE ||
                error == ERROR_WINHTTP_CANNOT_CALL_BEFORE_SEND ||
                error == ERROR_WINHTTP_CANNOT_CALL_AFTER_SEND) {
                return BLOOD_NET_ERR_PROTOCOL;
            }
            return BLOOD_NET_ERR_IO;
    }
}

static void buf_free(NetBuf *b) {
    free(b->data);
    b->data = NULL;
    b->len = 0;
    b->cap = 0;
}

static int buf_reserve(NetBuf *b, size_t extra) {
    if (extra > SIZE_MAX - b->len) return 0;
    size_t need = b->len + extra;
    if (need <= b->cap) return 1;
    size_t cap = b->cap == 0u ? 256u : b->cap;
    while (cap < need) {
        if (cap > SIZE_MAX / 2u) {
            cap = need;
            break;
        }
        cap *= 2u;
    }
    char *grown = (char *)realloc(b->data, cap);
    if (grown == NULL) return 0;
    b->data = grown;
    b->cap = cap;
    return 1;
}

static int buf_append(NetBuf *b, const char *data, size_t len) {
    if (!buf_reserve(b, len)) return 0;
    if (len > 0u) memcpy(b->data + b->len, data, len);
    b->len += len;
    return 1;
}

static int buf_append_char(NetBuf *b, char c) {
    return buf_append(b, &c, 1u);
}

/* Collects the raw response header block (status line + CRLF headers) into canonical
 * "name: value\n" lines with lowercase names, matching the Linux shim. */
static int collect_headers(NetTransfer *t) {
    DWORD needed = 0;
    if (!WinHttpQueryHeaders(t->hRequest, WINHTTP_QUERY_RAW_HEADERS_CRLF, WINHTTP_HEADER_NAME_BY_INDEX,
                             WINHTTP_NO_OUTPUT_BUFFER, &needed, WINHTTP_NO_HEADER_INDEX)) {
        if (GetLastError() != ERROR_INSUFFICIENT_BUFFER) return 0;
    }
    if (needed == 0u) {
        t->header_blob = NULL;
        t->header_blob_len = 0u;
        return 1;
    }
    wchar_t *raw = (wchar_t *)malloc((size_t)needed);
    if (raw == NULL) return 0;
    DWORD got = needed;
    if (!WinHttpQueryHeaders(t->hRequest, WINHTTP_QUERY_RAW_HEADERS_CRLF, WINHTTP_HEADER_NAME_BY_INDEX,
                             raw, &got, WINHTTP_NO_HEADER_INDEX)) {
        free(raw);
        return 0;
    }
    int chars = (int)(got / sizeof(wchar_t));
    int utf8_len = WideCharToMultiByte(CP_UTF8, 0, raw, chars, NULL, 0, NULL, NULL);
    if (utf8_len < 0) {
        free(raw);
        return 0;
    }
    char *utf8 = (char *)malloc((size_t)utf8_len + 1u);
    if (utf8 == NULL) {
        free(raw);
        return 0;
    }
    if (utf8_len > 0) WideCharToMultiByte(CP_UTF8, 0, raw, chars, utf8, utf8_len, NULL, NULL);
    utf8[utf8_len] = '\0';
    free(raw);

    NetBuf blob = {NULL, 0u, 0u};
    NetBuf current = {NULL, 0u, 0u};
    size_t pos = 0u;
    size_t text_len = (size_t)utf8_len;
    /* Skip the status line. */
    while (pos < text_len && utf8[pos] != '\n') ++pos;
    if (pos < text_len) ++pos;
    int has_current = 0;
    while (pos < text_len) {
        size_t line_start = pos;
        while (pos < text_len && utf8[pos] != '\n') ++pos;
        size_t line_end = pos;
        if (pos < text_len) ++pos;
        if (line_end > line_start && utf8[line_end - 1u] == '\r') --line_end;
        if (line_end == line_start) continue;
        int folded = utf8[line_start] == ' ' || utf8[line_start] == '\t';
        if (folded) {
            if (!has_current) continue;
            size_t at = line_start;
            while (at < line_end && (utf8[at] == ' ' || utf8[at] == '\t')) ++at;
            if (current.len > 0u && current.data[current.len - 1u] != ' ') buf_append_char(&current, ' ');
            buf_append(&current, utf8 + at, line_end - at);
            continue;
        }
        if (has_current) {
            buf_append(&blob, current.data, current.len);
            buf_append_char(&blob, '\n');
        }
        current.len = 0u;
        has_current = 1;
        size_t colon = line_start;
        while (colon < line_end && utf8[colon] != ':') ++colon;
        if (colon >= line_end) {
            /* Malformed header line: skip it instead of passing it through. */
            has_current = 0;
            continue;
        }
        size_t name_end = colon;
        while (name_end > line_start && (utf8[name_end - 1u] == ' ' || utf8[name_end - 1u] == '\t')) --name_end;
        if (!buf_reserve(&current, (name_end - line_start) + 2u)) {
            buf_free(&blob);
            buf_free(&current);
            free(utf8);
            return 0;
        }
        for (size_t i = line_start; i < name_end; ++i) {
            unsigned char c = (unsigned char)utf8[i];
            if (c >= 'A' && c <= 'Z') c = (unsigned char)(c + 32);
            current.data[current.len++] = (char)c;
        }
        current.data[current.len++] = ':';
        current.data[current.len++] = ' ';
        size_t value_at = colon + 1u;
        while (value_at < line_end && (utf8[value_at] == ' ' || utf8[value_at] == '\t')) ++value_at;
        size_t value_end = line_end;
        while (value_end > value_at && (utf8[value_end - 1u] == ' ' || utf8[value_end - 1u] == '\t')) --value_end;
        for (size_t i = value_at; i < value_end; ++i) {
            char c = utf8[i];
            if (c == '\r' || c == '\n') c = ' ';
            buf_append_char(&current, c);
        }
    }
    if (has_current) {
        buf_append(&blob, current.data, current.len);
        buf_append_char(&blob, '\n');
    }
    buf_free(&current);
    free(utf8);
    t->header_blob = (uint8_t *)blob.data;
    t->header_blob_len = blob.len;
    return 1;
}

static void CALLBACK on_status(
    HINTERNET hInternet,
    DWORD_PTR dwContext,
    DWORD dwStatus,
    LPVOID info,
    DWORD infoLen
) {
    NetTransfer *t = (NetTransfer *)(uintptr_t)dwContext;
    if (t == NULL) {
        DWORD_PTR ctx = 0u;
        DWORD ctx_len = (DWORD)sizeof(ctx);
        if (WinHttpQueryOption(hInternet, WINHTTP_OPTION_CONTEXT_VALUE, &ctx, &ctx_len) && ctx != 0u) {
            t = (NetTransfer *)(uintptr_t)ctx;
        }
    }
    if (t == NULL) return;
    int start_receive = 0;
    EnterCriticalSection(&t->lock);
    if (hInternet == t->hRequest) {
        switch (dwStatus) {
            case WINHTTP_CALLBACK_STATUS_SENDREQUEST_COMPLETE:
                t->connected = 1;
                start_receive = 1;
                break;
            case WINHTTP_CALLBACK_STATUS_HEADERS_AVAILABLE:
                t->op_done = 1;
                SetEvent(t->op_event);
                break;
            case WINHTTP_CALLBACK_STATUS_READ_COMPLETE:
                t->bytes_read = infoLen;
                t->op_done = 1;
                SetEvent(t->op_event);
                break;
            case WINHTTP_CALLBACK_STATUS_REQUEST_ERROR:
                if (info != NULL && infoLen >= (DWORD)sizeof(WINHTTP_ASYNC_RESULT)) {
                    const WINHTTP_ASYNC_RESULT *result = (const WINHTTP_ASYNC_RESULT *)info;
                    t->op_error = result->dwError != 0u ? result->dwError : ERROR_WINHTTP_GLOBAL_CALLBACK_FAILED;
                } else {
                    t->op_error = ERROR_WINHTTP_GLOBAL_CALLBACK_FAILED;
                }
                t->op_done = 1;
                SetEvent(t->op_event);
                break;
            case WINHTTP_CALLBACK_STATUS_SECURE_FAILURE:
                t->op_error = ERROR_WINHTTP_SECURE_FAILURE;
                t->op_done = 1;
                SetEvent(t->op_event);
                break;
            case WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING:
                SetEvent(t->closing_event);
                break;
            default:
                break;
        }
    }
    LeaveCriticalSection(&t->lock);
    if (start_receive) {
        if (!WinHttpReceiveResponse(hInternet, NULL)) {
            DWORD error = GetLastError();
            if (error != ERROR_IO_PENDING) {
                EnterCriticalSection(&t->lock);
                if (hInternet == t->hRequest && !t->op_done) {
                    t->op_error = error;
                    t->op_done = 1;
                    SetEvent(t->op_event);
                }
                LeaveCriticalSection(&t->lock);
            }
        }
    }
}

/* Defined in transfer.c. */
int32_t blood_net_may_share(const uint8_t *method, size_t method_len, const uint8_t *agent, size_t agent_len);

/* Sessions that keep their connections for the next request, one for each agent and choice of proxy. */
#define SHARED 4
/* After this time without a request the other side can have forgotten the connections, so a new session
 * takes over. The clock goes on while the computer sleeps. */
#define SHARED_REST_MS 30000u

typedef struct Shared {
    HINTERNET session;
    wchar_t *agent;
    int use_proxy;
    int users;
    ULONGLONG used;
} Shared;

static SRWLOCK g_shared_lock = SRWLOCK_INIT;
static Shared g_shared[SHARED];

static HINTERNET open_session(const wchar_t *agent, int use_proxy) {
    DWORD access = use_proxy ? WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY : WINHTTP_ACCESS_TYPE_NO_PROXY;
    HINTERNET s = WinHttpOpen(agent, access, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, WINHTTP_FLAG_ASYNC);
    if (s == NULL && use_proxy) {
        s = WinHttpOpen(agent, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, WINHTTP_FLAG_ASYNC);
    }
    if (s != NULL) WinHttpSetTimeouts(s, 0, 0, 0, 0);
    return s;
}

/* NULL when all places are taken, or no session opens. */
static Shared *take_shared(const wchar_t *agent, int use_proxy) {
    Shared *found = NULL;
    HINTERNET old = NULL;
    AcquireSRWLockExclusive(&g_shared_lock);
    for (int n = 0; n < SHARED && found == NULL; ++n) {
        Shared *at = &g_shared[n];
        if (at->agent == NULL) {
            at->agent = _wcsdup(agent);
            if (at->agent == NULL) break;
            at->use_proxy = use_proxy;
        }
        if (at->use_proxy == use_proxy && wcscmp(at->agent, agent) == 0) found = at;
    }
    if (found != NULL) {
        if (found->session != NULL && found->users == 0 && GetTickCount64() - found->used > SHARED_REST_MS) {
            old = found->session;
            found->session = NULL;
        }
        if (found->session == NULL) found->session = open_session(agent, use_proxy);
        if (found->session != NULL) found->users++;
        else found = NULL;
    }
    ReleaseSRWLockExclusive(&g_shared_lock);
    if (old != NULL) WinHttpCloseHandle(old);
    return found;
}

static void give_shared(Shared *shared) {
    AcquireSRWLockExclusive(&g_shared_lock);
    shared->users--;
    shared->used = GetTickCount64();
    ReleaseSRWLockExclusive(&g_shared_lock);
}

static void close_request_sync(NetTransfer *t) {
    if (t->hRequest == NULL) return;
    ResetEvent(t->closing_event);
    HINTERNET request = t->hRequest;
    WinHttpCloseHandle(request);
    WaitForSingleObject(t->closing_event, INFINITE);
    EnterCriticalSection(&t->lock);
    t->hRequest = NULL;
    LeaveCriticalSection(&t->lock);
}

static void free_transfer(NetTransfer *t) {
    if (t == NULL) return;
    close_request_sync(t);
    if (t->hConnect != NULL) {
        WinHttpCloseHandle(t->hConnect);
        t->hConnect = NULL;
    }
    if (t->shared != NULL) give_shared(t->shared);
    else if (t->hSession != NULL) WinHttpCloseHandle(t->hSession);
    t->shared = NULL;
    t->hSession = NULL;
    if (t->token != NULL) {
        blood_net_cancel_release((uint64_t)(uintptr_t)t->token);
        t->token = NULL;
    }
    if (t->op_event != NULL) CloseHandle(t->op_event);
    if (t->closing_event != NULL) CloseHandle(t->closing_event);
    if (t->lock_ready) DeleteCriticalSection(&t->lock);
    free(t->header_blob);
    free(t);
}

/* Waits for the current asynchronous WinHTTP operation. Returns BLOOD_NET_OK, timeout or cancel
 * status, or a mapped WinHTTP error; the callback fills op_error for request failures. */
static int32_t wait_op(NetTransfer *t, int connect_phase) {
    for (;;) {
        EnterCriticalSection(&t->lock);
        int done = t->op_done;
        int connected = t->connected;
        LeaveCriticalSection(&t->lock);
        if (done) return BLOOD_NET_OK;

        ULONGLONG now = GetTickCount64();
        ULONGLONG deadline = 0u;
        if (t->total_deadline != 0u) deadline = t->total_deadline;
        if (connect_phase && !connected && t->connect_deadline != 0u &&
            (deadline == 0u || t->connect_deadline < deadline)) {
            deadline = t->connect_deadline;
        }
        if (t->idle_deadline != 0u && (deadline == 0u || t->idle_deadline < deadline)) {
            deadline = t->idle_deadline;
        }
        DWORD timeout = INFINITE;
        if (deadline != 0u) {
            if (now >= deadline) return BLOOD_NET_ERR_TIMEOUT;
            ULONGLONG remain = deadline - now;
            timeout = remain > 0x7fffffffu ? 0x7fffffffu : (DWORD)remain;
        }
        HANDLE handles[2];
        DWORD count = 1u;
        handles[0] = t->op_event;
        if (t->token != NULL) handles[count++] = t->token->event;
        DWORD waited = WaitForMultipleObjects(count, handles, FALSE, timeout);
        if (waited == WAIT_OBJECT_0) {
            EnterCriticalSection(&t->lock);
            done = t->op_done;
            LeaveCriticalSection(&t->lock);
            if (done) return BLOOD_NET_OK;
        } else if (count == 2u && waited == WAIT_OBJECT_0 + 1u) {
            return BLOOD_NET_ERR_CANCELLED;
        } else if (waited == WAIT_TIMEOUT) {
            continue;
        } else {
            return BLOOD_NET_ERR_IO;
        }
    }
}

static int32_t wait_result(NetTransfer *t, int connect_phase) {
    int32_t status = wait_op(t, connect_phase);
    if (status == BLOOD_NET_OK) {
        EnterCriticalSection(&t->lock);
        DWORD error = t->op_error;
        LeaveCriticalSection(&t->lock);
        if (error != 0u) status = map_winhttp_error(error);
    }
    if (status != BLOOD_NET_OK) {
        close_request_sync(t);
        return status;
    }
    return BLOOD_NET_OK;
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
    wchar_t *w_url = utf8_to_wide(url, url_len, NULL);
    wchar_t *w_method = (method_len > 0u && method != NULL)
        ? utf8_to_wide(method, method_len, NULL)
        : utf8_to_wide((const uint8_t *)"GET", 3u, NULL);
    wchar_t *w_agent = (user_agent_len > 0u && user_agent != NULL)
        ? utf8_to_wide(user_agent, user_agent_len, NULL)
        : utf8_to_wide((const uint8_t *)"GameNode-Desktop/0.1.0 plugin-fetch", 34u, NULL);
    wchar_t *w_headers = NULL;
    if (w_url == NULL || w_method == NULL || w_agent == NULL) {
        free(w_url);
        free(w_method);
        free(w_agent);
        return BLOOD_NET_ERR_BAD_URL;
    }

    int header_chars = 0;
    if (headers_len > 0u && headers != NULL) {
        /* WinHttpSendRequest wants CRLF line endings; accept the shared LF blob. */
        NetBuf crlf = {NULL, 0u, 0u};
        for (size_t i = 0u; i < headers_len; ++i) {
            char c = (char)headers[i];
            if (c == '\n' && (i == 0u || headers[i - 1u] != '\r')) buf_append_char(&crlf, '\r');
            buf_append_char(&crlf, c);
        }
        if (crlf.len == 0u || crlf.data[crlf.len - 1u] != '\n') {
            if (crlf.len > 0u && crlf.data[crlf.len - 1u] != '\r') buf_append_char(&crlf, '\r');
            buf_append_char(&crlf, '\n');
        }
        w_headers = utf8_to_wide((const uint8_t *)crlf.data, crlf.len, &header_chars);
        buf_free(&crlf);
        if (w_headers == NULL) {
            free(w_url);
            free(w_method);
            free(w_agent);
            return BLOOD_NET_ERR_IO;
        }
    }

    NetTransfer *t = (NetTransfer *)calloc(1u, sizeof(NetTransfer));
    if (t == NULL) {
        free(w_url);
        free(w_method);
        free(w_agent);
        free(w_headers);
        return BLOOD_NET_ERR_IO;
    }
    InitializeCriticalSection(&t->lock);
    t->lock_ready = 1;
    t->op_event = CreateEventW(NULL, TRUE, FALSE, NULL);
    t->closing_event = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (t->op_event == NULL || t->closing_event == NULL) {
        free(w_url);
        free(w_method);
        free(w_agent);
        free(w_headers);
        free_transfer(t);
        return BLOOD_NET_ERR_IO;
    }
    ULONGLONG now = GetTickCount64();
    if (total_timeout_ms > 0u) t->total_deadline = now + (ULONGLONG)total_timeout_ms;
    if (connect_timeout_ms > 0u) t->connect_deadline = now + (ULONGLONG)connect_timeout_ms;
    if (idle_timeout_ms > 0u) {
        t->idle_ms = idle_timeout_ms;
        t->idle_deadline = now + (ULONGLONG)idle_timeout_ms;
    }
    if (cancel_token != 0u) {
        NetCancel *token = cancel_of(blood_net_cancel_share(cancel_token));
        t->token = token;
        if (token == NULL || InterlockedCompareExchange(&token->triggered, 0, 0) != 0) {
            free(w_url);
            free(w_method);
            free(w_agent);
            free(w_headers);
            free_transfer(t);
            return BLOOD_NET_ERR_CANCELLED;
        }
    }

    /* Crack the URL into components without userinfo using one contiguous scratch block. */
    DWORD cap = (DWORD)wcslen(w_url) + 2u;
    wchar_t *scratch = (wchar_t *)calloc((size_t)cap * 6u, sizeof(wchar_t));
    if (scratch == NULL) {
        free(w_url); free(w_method); free(w_agent); free(w_headers);
        free_transfer(t);
        return BLOOD_NET_ERR_IO;
    }
    wchar_t *scheme = scratch;
    wchar_t *host = scratch + cap;
    wchar_t *path = scratch + (size_t)cap * 2u;
    wchar_t *extra = scratch + (size_t)cap * 3u;
    wchar_t *user = scratch + (size_t)cap * 4u;
    wchar_t *pass = scratch + (size_t)cap * 5u;
    URL_COMPONENTS uc;
    memset(&uc, 0, sizeof(uc));
    uc.dwStructSize = sizeof(uc);
    uc.lpszScheme = scheme;
    uc.dwSchemeLength = cap;
    uc.lpszHostName = host;
    uc.dwHostNameLength = cap;
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = cap;
    uc.lpszExtraInfo = extra;
    uc.dwExtraInfoLength = cap;
    uc.lpszUserName = user;
    uc.dwUserNameLength = cap;
    uc.lpszPassword = pass;
    uc.dwPasswordLength = cap;
    if (!WinHttpCrackUrl(w_url, 0u, ICU_REJECT_USERPWD, &uc) ||
        (uc.nScheme != INTERNET_SCHEME_HTTP && uc.nScheme != INTERNET_SCHEME_HTTPS) ||
        uc.dwHostNameLength == 0u) {
        free(scratch);
        free(w_url); free(w_method); free(w_agent); free(w_headers);
        free_transfer(t);
        return BLOOD_NET_ERR_BAD_URL;
    }
    int secure = uc.nScheme == INTERNET_SCHEME_HTTPS;

    size_t target_cap = (size_t)uc.dwUrlPathLength + (size_t)uc.dwExtraInfoLength + 2u;
    wchar_t *w_target = (wchar_t *)calloc(target_cap, sizeof(wchar_t));
    if (w_target == NULL) {
        free(scratch);
        free(w_url); free(w_method); free(w_agent); free(w_headers);
        free_transfer(t);
        return BLOOD_NET_ERR_IO;
    }
    size_t target_len = 0u;
    if (uc.dwUrlPathLength == 0u) {
        w_target[target_len++] = L'/';
    } else {
        for (DWORD i = 0; i < uc.dwUrlPathLength; ++i) w_target[target_len++] = path[i];
    }
    for (DWORD i = 0; i < uc.dwExtraInfoLength; ++i) w_target[target_len++] = extra[i];
    w_target[target_len] = L'\0';

    /* Strip IPv6 brackets for WinHttpConnect if WinHttpCrackUrl kept them. */
    wchar_t *server_name = host;
    size_t host_len = wcslen(host);
    if (host_len >= 2u && host[0] == L'[' && host[host_len - 1u] == L']') {
        host[host_len - 1u] = L'\0';
        server_name = host + 1;
    }

    if (blood_net_may_share(method, method_len, user_agent, user_agent_len)) t->shared = take_shared(w_agent, use_proxy != 0);
    t->hSession = t->shared != NULL ? t->shared->session : open_session(w_agent, use_proxy != 0);
    if (t->hSession == NULL) {
        DWORD error = GetLastError();
        free(scratch);
        free(w_url); free(w_method); free(w_agent); free(w_headers); free(w_target);
        free_transfer(t);
        return map_winhttp_error(error);
    }
    t->hConnect = WinHttpConnect(t->hSession, server_name, uc.nPort, 0);
    if (t->hConnect == NULL) {
        DWORD error = GetLastError();
        free(scratch);
        free(w_url); free(w_method); free(w_agent); free(w_headers); free(w_target);
        free_transfer(t);
        return map_winhttp_error(error);
    }
    t->hRequest = WinHttpOpenRequest(
        t->hConnect,
        w_method,
        w_target,
        NULL,
        WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES,
        secure ? WINHTTP_FLAG_SECURE : 0
    );
    if (t->hRequest == NULL) {
        DWORD error = GetLastError();
        free(scratch);
        free(w_url); free(w_method); free(w_agent); free(w_headers); free(w_target);
        free_transfer(t);
        return map_winhttp_error(error);
    }
    if (WinHttpSetStatusCallback(t->hRequest, on_status, WINHTTP_CALLBACK_FLAG_ALL_NOTIFICATIONS, 0) ==
        WINHTTP_INVALID_STATUS_CALLBACK) {
        free(scratch);
        free(w_url); free(w_method); free(w_agent); free(w_headers); free(w_target);
        free_transfer(t);
        return BLOOD_NET_ERR_IO;
    }
    DWORD disable = WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_REDIRECTS | WINHTTP_DISABLE_AUTHENTICATION;
    WinHttpSetOption(t->hRequest, WINHTTP_OPTION_DISABLE_FEATURE, &disable, (DWORD)sizeof(disable));
    DWORD redirect_policy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    WinHttpSetOption(t->hRequest, WINHTTP_OPTION_REDIRECT_POLICY, &redirect_policy, (DWORD)sizeof(redirect_policy));
    DWORD protocols = WINHTTP_PROTOCOL_FLAG_HTTP2;
    WinHttpSetOption(t->hRequest, WINHTTP_OPTION_ENABLE_HTTP_PROTOCOL, &protocols, (DWORD)sizeof(protocols));
    NetTransfer *self = t;
    WinHttpSetOption(t->hRequest, WINHTTP_OPTION_CONTEXT_VALUE, &self, (DWORD)sizeof(self));

    free(scratch);
    free(w_url); free(w_method); free(w_agent); free(w_target);

    LPVOID body_ptr = (body_len > 0u && body != NULL) ? (LPVOID)(uintptr_t)body : WINHTTP_NO_REQUEST_DATA;
    BOOL sent = WinHttpSendRequest(
        t->hRequest,
        header_chars > 0 ? w_headers : WINHTTP_NO_ADDITIONAL_HEADERS,
        (DWORD)header_chars,
        body_ptr,
        (DWORD)body_len,
        (DWORD_PTR)body_len,
        (DWORD_PTR)t
    );
    free(w_headers);
    if (!sent) {
        DWORD error = GetLastError();
        if (error != ERROR_IO_PENDING) {
            free_transfer(t);
            return map_winhttp_error(error);
        }
    }
    int32_t status = wait_result(t, 1);
    if (status != BLOOD_NET_OK) {
        free_transfer(t);
        return status;
    }
    EnterCriticalSection(&t->lock);
    t->op_done = 0;
    t->op_error = 0;
    LeaveCriticalSection(&t->lock);

    DWORD code = 0u;
    DWORD code_len = (DWORD)sizeof(code);
    if (!WinHttpQueryHeaders(t->hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &code, &code_len, WINHTTP_NO_HEADER_INDEX)) {
        DWORD error = GetLastError();
        free_transfer(t);
        return map_winhttp_error(error);
    }
    if (!collect_headers(t)) {
        free_transfer(t);
        return BLOOD_NET_ERR_IO;
    }
    t->status = (int)code;
    t->has_status = 1;
    ResetEvent(t->op_event);
    if (t->idle_ms != 0u) t->idle_deadline = GetTickCount64() + (ULONGLONG)t->idle_ms;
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
    if (t->hRequest == NULL) return BLOOD_NET_ERR_CANCELLED;
    EnterCriticalSection(&t->lock);
    t->op_done = 0;
    t->op_error = 0;
    t->bytes_read = 0;
    LeaveCriticalSection(&t->lock);
    ResetEvent(t->op_event);
    if (t->idle_ms != 0u) t->idle_deadline = GetTickCount64() + (ULONGLONG)t->idle_ms;
    DWORD want = out_len > (size_t)0x7fffffffu ? (DWORD)0x7fffffffu : (DWORD)out_len;
    BOOL started = WinHttpReadData(t->hRequest, out, want, NULL);
    if (!started) {
        DWORD error = GetLastError();
        if (error != ERROR_IO_PENDING) {
            return map_winhttp_error(error);
        }
    }
    int32_t status = wait_result(t, 0);
    if (status != BLOOD_NET_OK) return status;
    EnterCriticalSection(&t->lock);
    DWORD got = t->bytes_read;
    LeaveCriticalSection(&t->lock);
    return (int64_t)got;
}

void blood_net_close(uint64_t handle) {
    NetTransfer *t = (NetTransfer *)(uintptr_t)handle;
    if (t == NULL) return;
    free_transfer(t);
}

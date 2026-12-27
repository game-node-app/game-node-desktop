/* One HTTP transfer on its own thread. Blood's worker threads must not wait inside C, so the
 * caller starts a transfer, then asks for its state until it ends. */
#include "net_errors.h"

#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <process.h>
#include <windows.h>
#else
#include <pthread.h>
#endif

int64_t blood_net_send(
    const uint8_t *url, size_t url_len, const uint8_t *method, size_t method_len,
    const uint8_t *headers, size_t headers_len, const uint8_t *body, size_t body_len,
    const uint8_t *user_agent, size_t user_agent_len, int32_t use_proxy,
    uint32_t connect_timeout_ms, uint32_t total_timeout_ms, uint64_t cancel_token,
    uint32_t idle_timeout_ms);
int32_t blood_net_status(uint64_t handle);
int64_t blood_net_headers_len(uint64_t handle);
int64_t blood_net_copy_headers(uint64_t handle, uint8_t *out, size_t out_len);
int64_t blood_net_read(uint64_t handle, uint8_t *out, size_t out_len);
void blood_net_close(uint64_t handle);
uint64_t blood_net_cancel_new(void);
uint64_t blood_net_cancel_share(uint64_t handle);
void blood_net_cancel_trigger(uint64_t handle);
void blood_net_cancel_release(uint64_t handle);

/* Whether the Windows client may send this request on a connection that an earlier request opened. Only
 * our own requests that change nothing: on a used connection that the server just closed, nobody could
 * tell whether a write arrived. It is here so that the tests on Linux reach it. */
int32_t blood_net_may_share(const uint8_t *method, size_t method_len, const uint8_t *agent, size_t agent_len) {
    static const char own[] = "GameNode-Desktop";
    size_t len = sizeof(own) - 1;
    int reads = (method_len == 3 && memcmp(method, "GET", 3) == 0) || (method_len == 4 && memcmp(method, "HEAD", 4) == 0);
    return reads && agent_len >= len && memcmp(agent, own, len) == 0 && (agent_len == len || agent[len] == '/');
}

typedef struct {
    uint8_t *data;
    size_t len;
} Part;

/* Progress of the transfers that asked for a slot; slot 0 is shared by all the others. */
#define SLOTS 16
static _Atomic uint64_t progress[SLOTS];

typedef struct {
    Part url, method, request_headers, request_body, user_agent, file;
    int32_t use_proxy;
    uint32_t connect_ms, total_ms, idle_ms;
    uint64_t max_bytes;
    uint64_t cancel;
    Part headers, body;
    int32_t status; /* HTTP status, or a negative error */
    uint64_t received;
    uint64_t slot;
    _Atomic int done;
    _Atomic int owners;
} Transfer;

static Part copy_part(const uint8_t *data, size_t len) {
    Part part = {NULL, len};
    part.data = malloc(len + 1);
    if (part.data == NULL) {
        part.len = 0;
        return part;
    }
    if (len > 0) memcpy(part.data, data, len);
    part.data[len] = 0;
    return part;
}

/* Request parts can hold a credential, so they are cleared before they are freed. */
static void wipe_part(Part *part) {
    if (part->data != NULL) {
        volatile uint8_t *at = part->data;
        for (size_t n = 0; n < part->len; n++) at[n] = 0;
        free(part->data);
    }
    part->data = NULL;
    part->len = 0;
}

static void drop_owner(Transfer *t) {
    if (atomic_fetch_sub(&t->owners, 1) != 1) return;
    wipe_part(&t->url);
    wipe_part(&t->method);
    wipe_part(&t->request_headers);
    wipe_part(&t->request_body);
    wipe_part(&t->user_agent);
    wipe_part(&t->file);
    wipe_part(&t->headers);
    wipe_part(&t->body);
    blood_net_cancel_release(t->cancel);
    free(t);
}

static FILE *open_file(const Part *path) {
#ifdef _WIN32
    int n = MultiByteToWideChar(CP_UTF8, 0, (const char *)path->data, -1, NULL, 0);
    if (n <= 0) return NULL;
    wchar_t *wide = malloc(sizeof(wchar_t) * (size_t)n);
    if (wide == NULL) return NULL;
    MultiByteToWideChar(CP_UTF8, 0, (const char *)path->data, -1, wide, n);
    FILE *file = _wfopen(wide, L"wb");
    free(wide);
    return file;
#else
    return fopen((const char *)path->data, "wb");
#endif
}

static int32_t read_body(Transfer *t, uint64_t handle) {
    size_t room = 1 << 16;
    uint8_t *chunk = malloc(room);
    if (chunk == NULL) return BLOOD_NET_ERR_IO;
    FILE *file = NULL;
    int ok_status = t->status >= 200 && t->status < 300;
    if (t->file.len > 0 && ok_status) {
        file = open_file(&t->file);
        if (file == NULL) {
            free(chunk);
            return BLOOD_NET_ERR_IO;
        }
    }
    size_t capacity = 0;
    int32_t result = BLOOD_NET_OK;
    for (;;) {
        int64_t got = blood_net_read(handle, chunk, room);
        if (got == 0) break;
        if (got < 0) {
            result = (int32_t)got;
            break;
        }
        uint64_t total = t->received + (uint64_t)got;
        if (total > t->max_bytes) {
            result = BLOOD_NET_ERR_TOO_LARGE;
            break;
        }
        if (file != NULL) {
            if (fwrite(chunk, 1, (size_t)got, file) != (size_t)got) {
                result = BLOOD_NET_ERR_IO;
                break;
            }
        } else {
            if (t->body.len + (size_t)got > capacity) {
                size_t next = capacity == 0 ? room : capacity * 2;
                uint8_t *grown = realloc(t->body.data, next);
                if (grown == NULL) {
                    result = BLOOD_NET_ERR_IO;
                    break;
                }
                t->body.data = grown;
                capacity = next;
            }
            memcpy(t->body.data + t->body.len, chunk, (size_t)got);
            t->body.len += (size_t)got;
        }
        t->received = total;
        atomic_store(&progress[t->slot], total);
    }
    if (file != NULL && fclose(file) != 0 && result == BLOOD_NET_OK) result = BLOOD_NET_ERR_IO;
    free(chunk);
    return result;
}

static void run(Transfer *t) {
    int64_t handle = blood_net_send(
        t->url.data, t->url.len, t->method.data, t->method.len, t->request_headers.data,
        t->request_headers.len, t->request_body.data, t->request_body.len, t->user_agent.data,
        t->user_agent.len, t->use_proxy, t->connect_ms, t->total_ms, t->cancel, t->idle_ms);
    if (handle <= 0) {
        t->status = handle == 0 ? BLOOD_NET_ERR_PROTOCOL : (int32_t)handle;
    } else {
        t->status = blood_net_status((uint64_t)handle);
        int64_t size = blood_net_headers_len((uint64_t)handle);
        if (size > 0) {
            t->headers.data = malloc((size_t)size);
            if (t->headers.data != NULL) {
                int64_t copied = blood_net_copy_headers((uint64_t)handle, t->headers.data, (size_t)size);
                t->headers.len = copied > 0 ? (size_t)copied : 0;
            }
        }
        if (t->status > 0) {
            int32_t result = read_body(t, (uint64_t)handle);
            if (result != BLOOD_NET_OK) t->status = result;
        }
        blood_net_close((uint64_t)handle);
    }
    atomic_store(&t->done, 1);
    drop_owner(t);
}

#ifdef _WIN32
static unsigned __stdcall thread_main(void *data) {
    run((Transfer *)data);
    return 0;
}
#else
static void *thread_main(void *data) {
    run((Transfer *)data);
    return NULL;
}
#endif

/* Starts a transfer. A `file` that is not empty receives a 2xx body in place of memory. */
uint64_t blood_net_start(
    const uint8_t *url, size_t url_len, const uint8_t *method, size_t method_len,
    const uint8_t *headers, size_t headers_len, const uint8_t *body, size_t body_len,
    const uint8_t *user_agent, size_t user_agent_len, const uint8_t *file, size_t file_len,
    int32_t use_proxy, uint32_t connect_ms, uint32_t total_ms, uint64_t max_bytes, uint64_t slot,
    uint32_t idle_ms) {
    Transfer *t = calloc(1, sizeof(Transfer));
    if (t == NULL) return 0;
    t->url = copy_part(url, url_len);
    t->method = copy_part(method, method_len);
    t->request_headers = copy_part(headers, headers_len);
    t->request_body = copy_part(body, body_len);
    t->user_agent = copy_part(user_agent, user_agent_len);
    t->file = copy_part(file, file_len);
    t->use_proxy = use_proxy;
    t->connect_ms = connect_ms;
    t->total_ms = total_ms;
    t->idle_ms = idle_ms;
    t->max_bytes = max_bytes;
    t->slot = slot < SLOTS ? slot : 0;
    atomic_store(&progress[t->slot], 0);
    t->cancel = blood_net_cancel_new();
    atomic_store(&t->owners, 2);
#ifdef _WIN32
    HANDLE thread = (HANDLE)_beginthreadex(NULL, 0, thread_main, t, 0, NULL);
    int started = thread != NULL;
    if (started) CloseHandle(thread);
#else
    pthread_t thread;
    int started = pthread_create(&thread, NULL, thread_main, t) == 0;
    if (started) pthread_detach(thread);
#endif
    if (!started) {
        t->status = BLOOD_NET_ERR_IO;
        atomic_store(&t->done, 1);
        drop_owner(t);
    }
    return (uint64_t)(uintptr_t)t;
}

static Transfer *transfer_of(uint64_t id) { return (Transfer *)(uintptr_t)id; }

int32_t blood_net_done(uint64_t id) { return atomic_load(&transfer_of(id)->done); }
uint64_t blood_net_received(uint64_t slot) { return atomic_load(&progress[slot < SLOTS ? slot : 0]); }
int32_t blood_net_result(uint64_t id) { return transfer_of(id)->status; }
void blood_net_stop(uint64_t id) { blood_net_cancel_trigger(transfer_of(id)->cancel); }

/* `part` is 0 for the headers and 1 for the body. With a short buffer only the size is given. */
uint64_t blood_net_take(uint64_t id, int32_t part, uint8_t *out, size_t out_len) {
    Part *from = part == 0 ? &transfer_of(id)->headers : &transfer_of(id)->body;
    if (from->len > 0 && out_len >= from->len) memcpy(out, from->data, from->len);
    return from->len;
}

void blood_net_free(uint64_t id) { drop_owner(transfer_of(id)); }

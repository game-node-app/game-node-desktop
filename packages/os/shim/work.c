#include "work.h"

#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <process.h>
#include <windows.h>
#else
#include <pthread.h>
#endif

int gnos_buffer_add(GnosBuffer *b, const void *data, size_t len) {
    if (b->len + len + 1 > b->room) {
        size_t room = b->room == 0 ? 256 : b->room;
        while (room < b->len + len + 1) room *= 2;
        uint8_t *grown = realloc(b->data, room);
        if (grown == NULL) return 0;
        b->data = grown;
        b->room = room;
    }
    if (len > 0) memcpy(b->data + b->len, data, len);
    b->len += len;
    b->data[b->len] = 0;
    return 1;
}

int gnos_buffer_text(GnosBuffer *b, const char *text) { return gnos_buffer_add(b, text, strlen(text)); }

typedef struct {
    void (*body)(void *);
    void *data;
} ThreadStart;

#ifdef _WIN32
static unsigned __stdcall thread_main(void *raw) {
#else
static void *thread_main(void *raw) {
#endif
    ThreadStart start = *(ThreadStart *)raw;
    free(raw);
    start.body(start.data);
    return 0;
}

int gnos_thread(void (*body)(void *), void *data) {
    ThreadStart *start = malloc(sizeof(ThreadStart));
    if (start == NULL) return 0;
    start->body = body;
    start->data = data;
#ifdef _WIN32
    HANDLE thread = (HANDLE)_beginthreadex(NULL, 0, thread_main, start, 0, NULL);
    if (thread != NULL) {
        CloseHandle(thread);
        return 1;
    }
#else
    pthread_t thread;
    if (pthread_create(&thread, NULL, thread_main, start) == 0) {
        pthread_detach(thread);
        return 1;
    }
#endif
    free(start);
    return 0;
}

typedef struct {
    int32_t op;
    GnosBuffer in, out;
    int32_t status;
    _Atomic int done;
    _Atomic int owners;
    _Atomic int cancel;
} Work;

static _Thread_local Work *current_work;

int gnos_work_cancelled(void) {
    Work *w = current_work;
    return w != NULL && atomic_load(&w->cancel) != 0;
}

void gnos_work_cancel(uint64_t id);

static _Atomic int secrets_hurry;
int gnos_secrets_hurried(void) { return atomic_load(&secrets_hurry); }
void gnos_secrets_hurry(void);
void gnos_secrets_hurry(void) { atomic_store(&secrets_hurry, 1); }

/* The parts can hold a credential. */
static void wipe(GnosBuffer *b) {
    volatile uint8_t *at = b->data;
    for (size_t n = 0; n < b->len; n++) at[n] = 0;
    free(b->data);
    memset(b, 0, sizeof *b);
}

static void drop_owner(Work *w) {
    if (atomic_fetch_sub(&w->owners, 1) != 1) return;
    wipe(&w->in);
    wipe(&w->out);
    free(w);
}

static void work_body(void *data) {
    Work *w = data;
    char *arg[256];
    int count = 0;
    size_t at = 0;
    while (at < w->in.len && count < 256) {
        arg[count++] = (char *)w->in.data + at;
        at += strlen((char *)w->in.data + at) + 1;
    }
    current_work = w;
    w->status = w->op == GNOS_OP_UNPACK && count == 3 ? gnos_unpack(arg[0], arg[1], strtoull(arg[2], NULL, 10), &w->out) : gnos_work_run(w->op, arg, count, &w->out);
    current_work = NULL;
    atomic_store(&w->done, 1);
    drop_owner(w);
}

/* `payload` is a list of strings, each ended by a NUL. */
uint64_t gnos_work_start(int32_t op, const uint8_t *payload, size_t len) {
    Work *w = calloc(1, sizeof(Work));
    if (w == NULL) return 0;
    w->op = op;
    atomic_store(&w->owners, 2);
    if (!gnos_buffer_add(&w->in, payload, len) || !gnos_thread(work_body, w)) {
        wipe(&w->in);
        free(w);
        return 0;
    }
    return (uint64_t)(uintptr_t)w;
}

static Work *work_of(uint64_t id) { return (Work *)(uintptr_t)id; }
int32_t gnos_work_done(uint64_t id) { return atomic_load(&work_of(id)->done); }
int32_t gnos_work_status(uint64_t id) { return work_of(id)->status; }
uint64_t gnos_work_take(uint64_t id, uint8_t *out, size_t room) {
    GnosBuffer *from = &work_of(id)->out;
    if (from->len > 0 && room >= from->len) memcpy(out, from->data, from->len);
    return from->len;
}
void gnos_work_free(uint64_t id) { drop_owner(work_of(id)); }
void gnos_work_cancel(uint64_t id) { atomic_store(&work_of(id)->cancel, 1); }

/* --- events ----------------------------------------------------------------------------------- */

#define EVENT_SLOTS 32
#define LINE_ROOM 8400

typedef struct {
    size_t len;
    char text[LINE_ROOM];
} EventSlot;

static EventSlot slots[EVENT_SLOTS];
static unsigned slot_first, slot_count;
static atomic_flag slot_lock = ATOMIC_FLAG_INIT;

static void hold(void) {
    while (atomic_flag_test_and_set(&slot_lock)) {
    }
}
static void release(void) { atomic_flag_clear(&slot_lock); }

void gnos_event_push(const char *text, size_t len) {
    if (len == 0 || len > LINE_ROOM) return;
    hold();
    if (slot_count < EVENT_SLOTS) {
        EventSlot *slot = &slots[(slot_first + slot_count) % EVENT_SLOTS];
        memcpy(slot->text, text, len);
        slot->len = len;
        slot_count++;
    }
    release();
}

/* The oldest event into `out`; 0 when there is none. When `room == 0`, returns pending length without popping. */
uint64_t gnos_event_take(uint8_t *out, size_t room) {
    size_t len = 0;
    hold();
    if (slot_count > 0) {
        EventSlot *slot = &slots[slot_first];
        if (room == 0) {
            len = slot->len;
        } else {
            len = slot->len <= room ? slot->len : room;
            memcpy(out, slot->text, len);
            memset(slot->text, 0, slot->len);
            slot_first = (slot_first + 1) % EVENT_SLOTS;
            slot_count--;
        }
    }
    release();
    return len;
}

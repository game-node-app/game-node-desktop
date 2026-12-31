/* Slow system calls on their own thread, and the small queue of outside events. */
#ifndef GNOS_WORK_H
#define GNOS_WORK_H

#include "gnos.h"

#define GNOS_OP_SECRET_GET 1
#define GNOS_OP_SECRET_SET 2
#define GNOS_OP_SECRET_DELETE 3
#define GNOS_OP_PICK_FILE 4
#define GNOS_OP_PICK_FOLDER 5
#define GNOS_OP_PROCESSES 6
#define GNOS_OP_RUN 7
#define GNOS_OP_SPAWN 8
#define GNOS_OP_OPEN 9
#define GNOS_OP_INSPECT 10
#define GNOS_OP_FOLDER 11
#define GNOS_OP_PROGRAMS 12
#define GNOS_OP_UNPACK 13
#define GNOS_OP_COPY 14
#define GNOS_OP_GIVE 15
#define GNOS_OP_PICK_SAVE 16
#define GNOS_OP_ARGUMENTS 17
#define GNOS_OP_SPAWN_WITH 18
#define GNOS_OP_STOP_MARKED 19
/* RTSS, the overlay of games on Windows. */
#define GNOS_OP_ELEVATE 20
#define GNOS_OP_RTSS_CLOSE 21
#define GNOS_OP_RTSS_HOTKEY 22
#define GNOS_OP_RTSS_LIMIT 23
#define GNOS_OP_RTSS_STATE 24
#define GNOS_OP_RTSS_STATS 25
#define GNOS_OP_ANSI 26

typedef struct {
    uint8_t *data;
    size_t len, room;
} GnosBuffer;

int gnos_buffer_add(GnosBuffer *b, const void *data, size_t len);
int gnos_buffer_text(GnosBuffer *b, const char *text);

/* Each platform supplies this. `arg` holds `count` NUL-terminated UTF-8 strings. */
int32_t gnos_work_run(int32_t op, char **arg, int count, GnosBuffer *out);

/* Non-zero when the task waiting for the work asked it to stop. */
int gnos_work_cancelled(void);

/* Non-zero when the program ends, so nothing may wait for the user without a limit any more. */
int gnos_secrets_hurried(void);

int32_t gnos_inspect(const char *path, GnosBuffer *out);
int32_t gnos_folder(const char *path, GnosBuffer *out);
int32_t gnos_programs(const char *folder, GnosBuffer *out);
int32_t gnos_unpack(const char *archive, const char *dest, uint64_t limit, GnosBuffer *out);

/* Adds one line for `gnos_event_take`; safe from any thread. */
void gnos_event_push(const char *text, size_t len);

/* Starts a detached thread. */
int gnos_thread(void (*body)(void *), void *data);

#endif

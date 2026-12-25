/* gn.os C shim: shared declarations and status codes.
 *
 * Every symbol is named `gnos_*` and every function returns an `i32` status or a small value so
 * the Blood side keeps all policy (validation, paging, ordering) and the C side only makes the
 * system call. Strings cross as (pointer, length) pairs; a function that needs a NUL-terminated
 * string copies into its own stack buffer of GNOS_PATH_MAX.
 */
#ifndef GNOS_H
#define GNOS_H

#include <stddef.h>
#include <stdint.h>

/* Status codes shared by both platforms. */
#define GNOS_OK 0
#define GNOS_ERR_CANCELLED 1
#define GNOS_ERR_UNSUPPORTED 2
#define GNOS_ERR_NO_HANDLER 3
#define GNOS_ERR_DENIED 4
#define GNOS_ERR_NOT_FOUND 5
#define GNOS_ERR_NOT_A_FILE 6
#define GNOS_ERR_NOT_A_DIRECTORY 7
#define GNOS_ERR_TOO_LARGE 8
#define GNOS_ERR_OUT_OF_RANGE 9
#define GNOS_ERR_LOCKED 10
#define GNOS_ERR_ROOT_CHANGED 11
#define GNOS_ERR_FAILED 12
#define GNOS_ERR_BUSY 13
/* A program that the caller let run for a limited time did not end in it. */
#define GNOS_ERR_TIMED_OUT 14

/* Longest path either platform accepts in UTF-8 bytes, plus one for a NUL. */
#define GNOS_PATH_MAX 4096

/* Maximum bytes read for one `/proc` metadata file. */
#define GNOS_METADATA_LIMIT 65536

#endif

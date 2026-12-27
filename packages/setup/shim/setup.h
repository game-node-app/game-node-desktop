/* The windows and the shell calls of the installer. Every text ends with a NUL that its length counts. */
#pragma once
#include <stddef.h>
#include <stdint.h>

/* Restricts the process DLL search path to System32 before any Shell/COM call. */
void gnsetup_harden(void);

/* Asks a question. `texts` holds, separated by 0x1e: title, heading, text, yes, no, check box. Without
 * `no` it is only a message, and without the last text there is no check box. `kind`: 0 plain, 1 error.
 * Answers 1 for yes, plus 2 when the box is checked. */
int32_t gnsetup_ask(const char *texts, size_t len, int32_t kind);
/* A window with a bar, on a thread of its own. `texts` holds title and heading. */
int32_t gnsetup_progress_open(const char *texts, size_t len);
void gnsetup_progress(int32_t percent);
void gnsetup_progress_close(void);
/* The folder of the start menu (0) or of the desktop (1). Answers the length. */
size_t gnsetup_folder(int32_t which, char *out, size_t room);
/* Makes a shortcut to a program. 0 is good. */
int32_t gnsetup_shortcut(const char *link, size_t link_len, const char *target, size_t target_len, const char *dir, size_t dir_len);
/* The program that a shortcut starts. Answers the length. */
size_t gnsetup_shortcut_target(const char *link, size_t link_len, char *out, size_t room);
int32_t gnsetup_number(const char *key, size_t key_len, const char *name, size_t name_len, uint32_t value);
/* Removes a key of the current user with everything below it. 0 is good, also when it is not there. */
int32_t gnsetup_drop_key(const char *key, size_t key_len);

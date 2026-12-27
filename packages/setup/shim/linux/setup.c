/* The installer is for Windows. These let its rules build and run in tests. */
#include "../setup.h"

void gnsetup_harden(void) {}
int32_t gnsetup_ask(const char *texts, size_t len, int32_t kind) { return 0; }
int32_t gnsetup_progress_open(const char *texts, size_t len) { return 0; }
void gnsetup_progress(int32_t percent) {}
void gnsetup_progress_close(void) {}
size_t gnsetup_folder(int32_t which, char *out, size_t room) { return 0; }
int32_t gnsetup_shortcut(const char *link, size_t link_len, const char *target, size_t target_len, const char *dir, size_t dir_len) { return 1; }
size_t gnsetup_shortcut_target(const char *link, size_t link_len, char *out, size_t room) { return 0; }
int32_t gnsetup_number(const char *key, size_t key_len, const char *name, size_t name_len, uint32_t value) { return 1; }
int32_t gnsetup_drop_key(const char *key, size_t key_len) { return 1; }

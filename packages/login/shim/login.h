// One store sign-in window. The caller runs it on the main thread of its own process.
#pragma once
#include <stddef.h>
#include <stdint.h>

// `text` ends with a NUL that `len` counts, and holds, separated by 0x1e: title, start address, profile folder, hosts, cookie addresses,
// cookie names (each list separated by new lines), origin, script, control file.
// The window ends when a page of the origin is open and the first cookie name has a value. A script
// that is not empty must also give a value that is not null. Without cookie names, that value is the
// answer.
// The control file may hold `focus` or `close`. Results: 0 signed in (`out` holds the cookies as
// `name=value; name=value`, or the value of the script as JSON), 1 closed, 2 too late, 3 the window could not open.
int gnlogin_run(const char *text, size_t len, uint32_t width, uint32_t height, uint32_t seconds, char *out, size_t room);

// The rule for an address in the sign-in window (Linux). `stage`: the start of a navigation, the answer for the page
// of the window, or the answer for a frame. `clicked`: the user clicked a link to another host before.
enum { GNLOGIN_START = 0, GNLOGIN_PAGE = 1, GNLOGIN_FRAME = 2 };
enum { GNLOGIN_GO = 0, GNLOGIN_STOP = 1, GNLOGIN_OPEN = 2 };
int32_t gnlogin_decide(const char *hosts, size_t hosts_len, const char *uri, size_t uri_len, int32_t stage, int32_t clicked);

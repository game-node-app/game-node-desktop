/* Helpers of desktop.c that the other files of the Windows part use too. */
#ifndef GNOS_WINDOWS_HELPERS_H
#define GNOS_WINDOWS_HELPERS_H

#include "../work.h"

#include <windows.h>

wchar_t *wide(const char *text);
void add_wide(GnosBuffer *out, const wchar_t *text);
int32_t status_of(DWORD error);
wchar_t *command_line(char **arg, int from, int count);

int32_t gnos_rtss_work(int32_t op, char **arg, int count, GnosBuffer *out);

#endif

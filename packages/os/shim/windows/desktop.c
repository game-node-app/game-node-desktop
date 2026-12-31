/* Windows: Credential Manager, file dialogs, processes, registry, tray and the single instance. */
#include "../work.h"
#include "helpers.h"

#include <windows.h>
#include <initguid.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <tlhelp32.h>
#include <wincred.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static wchar_t *wide_n(const char *text, size_t len) {
    if (len == 0) return calloc(1, sizeof(wchar_t));
    if (text == NULL || len > (size_t)INT_MAX || memchr(text, 0, len) != NULL) return NULL;
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, (int)len, NULL, 0);
    if (n <= 0) return NULL;
    wchar_t *out = calloc((size_t)n + 1, sizeof(wchar_t));
    if (out == NULL) return NULL;
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, (int)len, out, n) <= 0) {
        free(out);
        return NULL;
    }
    return out;
}
wchar_t *wide(const char *text) { return wide_n(text, strlen(text)); }

void add_wide(GnosBuffer *out, const wchar_t *text) {
    int n = WideCharToMultiByte(CP_UTF8, 0, text, -1, NULL, 0, NULL, NULL);
    if (n <= 1) return;
    char *narrow = malloc((size_t)n);
    if (narrow == NULL) return;
    WideCharToMultiByte(CP_UTF8, 0, text, -1, narrow, n, NULL, NULL);
    gnos_buffer_add(out, narrow, (size_t)n - 1);
    free(narrow);
}

int32_t status_of(DWORD error) {
    switch (error) {
        case ERROR_FILE_NOT_FOUND:
        case ERROR_PATH_NOT_FOUND:
        case ERROR_NOT_FOUND:
            return GNOS_ERR_NOT_FOUND;
        case ERROR_ACCESS_DENIED:
        case ERROR_CANCELLED:
            return GNOS_ERR_DENIED;
        default:
            return GNOS_ERR_FAILED;
    }
}

/* --- Credential Manager ----------------------------------------------------------------------- */

static wchar_t *credential_target(const char *service, const char *key) {
    char text[512];
    snprintf(text, sizeof text, "%s/%s", service, key);
    return wide(text);
}

/* Credential Manager keeps at most 2560 bytes per item, so a longer value takes more items. */
#define PIECE CRED_MAX_CREDENTIAL_BLOB_SIZE

static int32_t secret_delete(const char *service, const char *key) {
    char name[256];
    for (int n = 0; n < 8; n++) {
        snprintf(name, sizeof name, n == 0 ? "%s" : "%s#%d", key, n);
        wchar_t *target = credential_target(service, name);
        BOOL ok = CredDeleteW(target, CRED_TYPE_GENERIC, 0);
        DWORD error = GetLastError();
        free(target);
        if (!ok && error != ERROR_NOT_FOUND) return status_of(error);
        if (!ok) break;
    }
    return GNOS_OK;
}

static int32_t secret_set(const char *service, const char *key, const char *value) {
    size_t len = strlen(value);
    if (len > PIECE * 8) return GNOS_ERR_TOO_LARGE;
    int32_t cleared = secret_delete(service, key);
    if (cleared != GNOS_OK) return cleared;
    char name[256];
    for (int n = 0; n == 0 || (size_t)n * PIECE < len; n++) {
        snprintf(name, sizeof name, n == 0 ? "%s" : "%s#%d", key, n);
        size_t from = (size_t)n * PIECE, size = len - from < PIECE ? len - from : PIECE;
        CREDENTIALW item = {0};
        item.Type = CRED_TYPE_GENERIC;
        item.TargetName = credential_target(service, name);
        item.UserName = wide(key);
        item.CredentialBlob = (BYTE *)value + from;
        item.CredentialBlobSize = (DWORD)size;
        item.Persist = CRED_PERSIST_LOCAL_MACHINE;
        BOOL ok = CredWriteW(&item, 0);
        DWORD error = GetLastError();
        free(item.TargetName);
        free(item.UserName);
        if (!ok) return status_of(error);
    }
    return GNOS_OK;
}

static int32_t secret_get(const char *service, const char *key, GnosBuffer *out) {
    char name[256];
    for (int n = 0; n < 8; n++) {
        snprintf(name, sizeof name, n == 0 ? "%s" : "%s#%d", key, n);
        wchar_t *target = credential_target(service, name);
        CREDENTIALW *item = NULL;
        BOOL ok = CredReadW(target, CRED_TYPE_GENERIC, 0, &item);
        DWORD error = GetLastError();
        free(target);
        if (!ok) {
            if (error == ERROR_NOT_FOUND) return n == 0 ? GNOS_ERR_NOT_FOUND : GNOS_OK;
            return status_of(error);
        }
        DWORD size = item->CredentialBlobSize;
        gnos_buffer_add(out, item->CredentialBlob, size);
        SecureZeroMemory(item->CredentialBlob, size);
        CredFree(item);
        if (size < PIECE) break;
    }
    return GNOS_OK;
}

/* --- file dialogs ----------------------------------------------------------------------------- */

static BOOL CALLBACK own_window(HWND window, LPARAM data) {
    DWORD pid = 0;
    GetWindowThreadProcessId(window, &pid);
    if (pid == GetCurrentProcessId() && IsWindowVisible(window) && GetWindow(window, GW_OWNER) == NULL) {
        *(HWND *)data = window;
        return FALSE;
    }
    return TRUE;
}

/* `save` is the name to offer for a new file, or NULL to choose one that is there. */
static int32_t pick(const char *title, const char *kind, const char *patterns, int folder, const char *save, GnosBuffer *out) {
    HRESULT started = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    IFileDialog *dialog = NULL;
    int32_t status = GNOS_ERR_FAILED;
    if (SUCCEEDED(CoCreateInstance(save != NULL ? &CLSID_FileSaveDialog : &CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, &IID_IFileDialog, (void **)&dialog))) {
        wchar_t *caption = wide(title), *label = wide(kind), *spec = wide(patterns);
        COMDLG_FILTERSPEC filter = {label, spec};
        FILEOPENDIALOGOPTIONS options = 0;
        dialog->lpVtbl->GetOptions(dialog, &options);
        dialog->lpVtbl->SetOptions(dialog, options | FOS_FORCEFILESYSTEM | FOS_NOCHANGEDIR | (folder ? FOS_PICKFOLDERS : save != NULL ? FOS_OVERWRITEPROMPT : FOS_FILEMUSTEXIST));
        dialog->lpVtbl->SetTitle(dialog, caption);
        if (patterns[0] != 0) dialog->lpVtbl->SetFileTypes(dialog, 1, &filter);
        if (save != NULL) {
            wchar_t *offered = wide(save);
            const wchar_t *dot = offered == NULL ? NULL : wcsrchr(offered, L'.');
            if (offered != NULL) dialog->lpVtbl->SetFileName(dialog, offered);
            if (dot != NULL) dialog->lpVtbl->SetDefaultExtension(dialog, dot + 1);
            free(offered);
        }
        HWND owner = NULL;
        EnumWindows(own_window, (LPARAM)&owner);
        HRESULT shown = dialog->lpVtbl->Show(dialog, owner);
        if (shown == HRESULT_FROM_WIN32(ERROR_CANCELLED)) status = GNOS_ERR_CANCELLED;
        IShellItem *item = NULL;
        if (SUCCEEDED(shown) && SUCCEEDED(dialog->lpVtbl->GetResult(dialog, &item))) {
            PWSTR path = NULL;
            if (SUCCEEDED(item->lpVtbl->GetDisplayName(item, SIGDN_FILESYSPATH, &path))) {
                add_wide(out, path);
                CoTaskMemFree(path);
                status = GNOS_OK;
            }
            item->lpVtbl->Release(item);
        }
        dialog->lpVtbl->Release(dialog);
        free(caption);
        free(label);
        free(spec);
    }
    if (SUCCEEDED(started)) CoUninitialize();
    return status;
}

/* --- processes -------------------------------------------------------------------------------- */

/* One line per process: pid, parent, start time in milliseconds, empty, executable. The rules that find a game id
 * are only for Linux; here a game is known by its folder. */
static int32_t processes(GnosBuffer *out) {
    HANDLE all = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (all == INVALID_HANDLE_VALUE) return GNOS_ERR_FAILED;
    PROCESSENTRY32W item = {.dwSize = sizeof item};
    wchar_t *path = malloc(32768 * sizeof(wchar_t));
    char *utf8 = malloc(32768 * 3);
    for (BOOL more = Process32FirstW(all, &item); more && path != NULL && utf8 != NULL; more = Process32NextW(all, &item)) {
        HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, item.th32ProcessID);
        if (process == NULL) continue;
        DWORD len = 32768;
        FILETIME made, ended, kernel, user;
        if (QueryFullProcessImageNameW(process, 0, path, &len) && GetProcessTimes(process, &made, &ended, &kernel, &user)) {
            unsigned long long at = ((unsigned long long)made.dwHighDateTime << 32 | made.dwLowDateTime) / 10000ull;
            char head[96];
            snprintf(head, sizeof head, "%lu\t%lu\t%llu\t\t", item.th32ProcessID, item.th32ParentProcessID,
                     at > 11644473600000ull ? at - 11644473600000ull : 0ull);
            gnos_buffer_text(out, head);
            int ulen = WideCharToMultiByte(CP_UTF8, 0, path, (int)len, utf8, 32768 * 3 - 1, NULL, NULL);
            if (ulen > 0) gnos_buffer_add(out, utf8, (size_t)ulen);
            gnos_buffer_text(out, "\n");
        }
        CloseHandle(process);
    }
    free(utf8);
    free(path);
    CloseHandle(all);
    return GNOS_OK;
}

/* The arguments of one process, each with a NUL behind it. `QueryFullProcessImageName` needs the same right, so this
 * works for each process that the list has. Windows has this question since version 8.1. */
static int32_t arguments(const char *pid, GnosBuffer *out) {
    typedef LONG(WINAPI * Query)(HANDLE, int, void *, ULONG, ULONG *);
    typedef struct {
        USHORT size, room;
        wchar_t *text;
    } Text;
    HMODULE system = GetModuleHandleW(L"ntdll.dll");
    Query query = system != NULL ? (Query)(void *)GetProcAddress(system, "NtQueryInformationProcess") : NULL;
    if (query == NULL) return GNOS_ERR_UNSUPPORTED;
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, (DWORD)strtoul(pid, NULL, 10));
    if (process == NULL) return GNOS_ERR_NOT_FOUND;
    /* The longest line of a program has 32767 signs. */
    ULONG room = sizeof(Text) + 65536 + 16, used = 0;
    Text *line = calloc(1, room);
    int32_t status = GNOS_ERR_FAILED;
    if (line != NULL && query(process, 60, line, room - sizeof(wchar_t), &used) >= 0 && line->text != NULL && line->size > 0) {
        line->text[line->size / sizeof(wchar_t)] = 0;
        int count = 0;
        wchar_t **list = CommandLineToArgvW(line->text, &count);
        for (int n = 0; list != NULL && n < count; n++) {
            add_wide(out, list[n]);
            gnos_buffer_add(out, "", 1);
        }
        if (list != NULL) status = GNOS_OK;
        LocalFree(list);
    }
    free(line);
    CloseHandle(process);
    return status;
}

/* Quotes one argument the way the Microsoft C runtime reads it back. */
static void add_argument(GnosBuffer *line, const char *text) {
    if (line->len > 0) gnos_buffer_text(line, " ");
    if (text[0] != 0 && strpbrk(text, " \t\n\v\"") == NULL) {
        gnos_buffer_text(line, text);
        return;
    }
    gnos_buffer_text(line, "\"");
    size_t slashes = 0;
    for (const char *at = text;; at++) {
        if (*at == '\\') {
            slashes++;
            continue;
        }
        size_t copies = *at == '"' || *at == 0 ? slashes * 2 : slashes;
        while (copies-- > 0) gnos_buffer_text(line, "\\");
        slashes = 0;
        if (*at == 0) break;
        if (*at == '"') gnos_buffer_text(line, "\\");
        gnos_buffer_add(line, at, 1);
    }
    gnos_buffer_text(line, "\"");
}

wchar_t *command_line(char **arg, int from, int count) {
    GnosBuffer line = {0};
    for (int n = from; n < count; n++) add_argument(&line, arg[n]);
    wchar_t *out = line.data != NULL ? wide((char *)line.data) : NULL;
    free(line.data);
    return out;
}

/* A program that tells this much is stopped. */
#define RUN_LIMIT_BYTES (16u * 1024 * 1024)

typedef struct {
    HANDLE process;
    volatile LONG late;
} RunLimit;

/* The flag is set before the program is stopped, so its exit code cannot hide that the limit ended it. */
static void CALLBACK run_too_long(void *data, BOOLEAN timed_out) {
    RunLimit *limit = data;
    if (!timed_out) return;
    InterlockedExchange(&limit->late, 1);
    TerminateProcess(limit->process, 1);
}

/* `arg[0]` is the limit in seconds, "0" for none; `arg[1]` the folder; then the program and its arguments. */
static int32_t run_program(char **arg, int count, GnosBuffer *out) {
    char *rest = NULL;
    unsigned long long seconds = _strtoui64(arg[0], &rest, 10);
    if (rest == arg[0] || *rest != 0) return GNOS_ERR_FAILED;
    /* A wait of the thread pool takes milliseconds in a DWORD, and INFINITE is its largest value. */
    DWORD wait_ms = seconds == 0 ? INFINITE : seconds >= (INFINITE - 1) / 1000 ? INFINITE - 1 : (DWORD)(seconds * 1000);
    SECURITY_ATTRIBUTES shared = {sizeof shared, NULL, TRUE};
    HANDLE from = NULL, to = NULL;
    if (!CreatePipe(&from, &to, &shared, 0)) return GNOS_ERR_FAILED;
    SetHandleInformation(from, HANDLE_FLAG_INHERIT, 0);
    HANDLE none = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &shared, OPEN_EXISTING, 0, NULL);
    STARTUPINFOW start = {.cb = sizeof start, .dwFlags = STARTF_USESTDHANDLES, .hStdInput = none, .hStdOutput = to, .hStdError = none};
    PROCESS_INFORMATION info = {0};
    wchar_t *line = command_line(arg, 2, count), *dir = arg[1][0] != 0 ? wide(arg[1]) : NULL;
    BOOL ok = CreateProcessW(NULL, line, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, dir, &start, &info);
    DWORD error = GetLastError();
    free(line);
    free(dir);
    CloseHandle(to);
    CloseHandle(none);
    int32_t status = ok ? GNOS_OK : status_of(error);
    if (ok) {
        GnosBuffer text = {0};
        char part[4096];
        DWORD got = 0, code = 1;
        RunLimit limit = {info.hProcess, 0};
        HANDLE timer = NULL;
        if (wait_ms != INFINITE && !RegisterWaitForSingleObject(&timer, info.hProcess, run_too_long, &limit, wait_ms, WT_EXECUTEONLYONCE)) timer = NULL;
        while (ReadFile(from, part, sizeof part, &got, NULL) && got > 0) {
            if (text.len > RUN_LIMIT_BYTES) TerminateProcess(info.hProcess, 1); else gnos_buffer_add(&text, part, got);
        }
        WaitForSingleObject(info.hProcess, INFINITE);
        /* Waits until a callback that runs has ended, so `limit` lives as long as it is used. */
        if (timer != NULL) UnregisterWaitEx(timer, INVALID_HANDLE_VALUE);
        GetExitCodeProcess(info.hProcess, &code);
        if (InterlockedCompareExchange(&limit.late, 0, 0) != 0) {
            status = GNOS_ERR_TIMED_OUT;
        } else {
            char head[24];
            snprintf(head, sizeof head, "%ld\n", (long)code);
            gnos_buffer_text(out, head);
            gnos_buffer_add(out, text.data, text.len);
        }
        free(text.data);
        CloseHandle(info.hThread);
        CloseHandle(info.hProcess);
    }
    CloseHandle(from);
    return status;
}

static int32_t spawn_program(char **arg, int count, GnosBuffer *out) {
    wchar_t *line = command_line(arg, 1, count), *exe = wide(arg[1]), *dir = arg[0][0] != 0 ? wide(arg[0]) : NULL;
    STARTUPINFOW start = {.cb = sizeof start};
    PROCESS_INFORMATION info = {0};
    DWORD pid = 0;
    int32_t status = GNOS_OK;
    if (CreateProcessW(exe, line, NULL, NULL, FALSE, DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP | CREATE_BREAKAWAY_FROM_JOB, NULL, dir, &start, &info) ||
        CreateProcessW(exe, line, NULL, NULL, FALSE, DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP, NULL, dir, &start, &info)) {
        pid = info.dwProcessId;
        AllowSetForegroundWindow(pid);
        CloseHandle(info.hThread);
        CloseHandle(info.hProcess);
    } else if (GetLastError() == ERROR_ELEVATION_REQUIRED) {
        wchar_t *rest = command_line(arg, 2, count);
        SHELLEXECUTEINFOW run = {.cbSize = sizeof run, .fMask = SEE_MASK_NOCLOSEPROCESS, .lpFile = exe, .lpParameters = rest, .lpDirectory = dir, .nShow = SW_SHOWNORMAL};
        if (ShellExecuteExW(&run)) {
            if (run.hProcess != NULL) {
                pid = GetProcessId(run.hProcess);
                CloseHandle(run.hProcess);
            }
        } else {
            status = status_of(GetLastError());
        }
        free(rest);
    } else {
        status = status_of(GetLastError());
    }
    free(line);
    free(exe);
    free(dir);
    char head[24];
    snprintf(head, sizeof head, "%lu", pid);
    if (status == GNOS_OK) gnos_buffer_text(out, head);
    return status;
}

/* --- clipboard -------------------------------------------------------------------------------- */

typedef struct {
    UINT format;
    HGLOBAL block;
} ClipItem;

/* A block that the clipboard can own, or NULL. */
static HGLOBAL clip_block(const void *data, size_t bytes) {
    HGLOBAL block = GlobalAlloc(GMEM_MOVEABLE, bytes);
    void *to = block != NULL ? GlobalLock(block) : NULL;
    if (to == NULL) {
        if (block != NULL) GlobalFree(block);
        return NULL;
    }
    memcpy(to, data, bytes);
    GlobalUnlock(block);
    return block;
}

/* The clipboard needs a window as its owner while the data goes in. Then the system keeps the data.
   This takes the blocks, also when it fails. */
static int32_t clip_put(ClipItem *item, int count) {
    int ready = 1;
    for (int n = 0; n < count; n++) ready = ready && item[n].block != NULL;
    HWND owner = ready ? CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, GetModuleHandleW(NULL), NULL) : NULL;
    int32_t status = GNOS_ERR_FAILED;
    /* Another program can hold the clipboard for a moment. */
    for (int n = 0; owner != NULL && n < 25; n++) {
        if (OpenClipboard(owner)) {
            if (EmptyClipboard()) {
                status = GNOS_OK;
                for (int k = 0; k < count; k++) {
                    if (SetClipboardData(item[k].format, item[k].block) != NULL) item[k].block = NULL; else status = GNOS_ERR_FAILED;
                }
            }
            CloseClipboard();
            break;
        }
        Sleep(20);
    }
    if (owner != NULL) DestroyWindow(owner);
    for (int n = 0; n < count; n++) if (item[n].block != NULL) GlobalFree(item[n].block);
    return status;
}

static int32_t copy_text(const char *text) {
    wchar_t *from = wide(text);
    if (from == NULL) return GNOS_ERR_FAILED;
    ClipItem item = {CF_UNICODETEXT, clip_block(from, (wcslen(from) + 1) * sizeof(wchar_t))};
    free(from);
    return clip_put(&item, 1);
}

/* Chat programs read the PNG file; older programs read the bitmap, whose last line comes first. */
int32_t gnos_copy_image(const uint8_t *png, size_t png_len, const uint8_t *pixels, size_t pixels_len, uint32_t w, uint32_t h) {
    if (png_len == 0 || w == 0 || h == 0 || w > 8192 || h > 8192 || pixels_len != (size_t)w * h * 4) return GNOS_ERR_FAILED;
    BITMAPINFOHEADER head = {.biSize = sizeof head, .biWidth = (LONG)w, .biHeight = (LONG)h, .biPlanes = 1, .biBitCount = 32, .biCompression = BI_RGB, .biSizeImage = (DWORD)pixels_len};
    uint8_t *dib = malloc(sizeof head + pixels_len);
    if (dib == NULL) return GNOS_ERR_FAILED;
    memcpy(dib, &head, sizeof head);
    for (uint32_t y = 0; y < h; y++) {
        const uint8_t *from = pixels + (size_t)(h - 1 - y) * w * 4;
        uint8_t *to = dib + sizeof head + (size_t)y * w * 4;
        for (uint32_t x = 0; x < w; x++, from += 4, to += 4) {
            to[0] = from[2];
            to[1] = from[1];
            to[2] = from[0];
            to[3] = from[3];
        }
    }
    ClipItem item[2] = {{RegisterClipboardFormatW(L"PNG"), clip_block(png, png_len)}, {CF_DIB, clip_block(dib, sizeof head + pixels_len)}};
    free(dib);
    return clip_put(item, 2);
}

int32_t gnos_open(const uint8_t *target, size_t len, int32_t wait);

int32_t gnos_work_run(int32_t op, char **arg, int count, GnosBuffer *out) {
    if (op >= GNOS_OP_ELEVATE) return gnos_rtss_work(op, arg, count, out);
    if (op == GNOS_OP_PROCESSES) return processes(out);
    if (op == GNOS_OP_ARGUMENTS && count == 1) return arguments(arg[0], out);
    if (op == GNOS_OP_SECRET_GET && count == 2) return secret_get(arg[0], arg[1], out);
    if (op == GNOS_OP_SECRET_SET && count == 3) return secret_set(arg[0], arg[1], arg[2]);
    if (op == GNOS_OP_SECRET_DELETE && count == 2) return secret_delete(arg[0], arg[1]);
    if (op == GNOS_OP_PICK_FILE && count == 3) return pick(arg[0], arg[1], arg[2], 0, NULL, out);
    if (op == GNOS_OP_PICK_FOLDER && count >= 1) return pick(arg[0], "", "", 1, NULL, out);
    if (op == GNOS_OP_PICK_SAVE && count == 4) return pick(arg[0], arg[1], arg[2], 0, arg[3], out);
    if (op == GNOS_OP_INSPECT && count == 1) return gnos_inspect(arg[0], out);
    if (op == GNOS_OP_FOLDER && count == 1) return gnos_folder(arg[0], out);
    if (op == GNOS_OP_PROGRAMS && count == 1) return gnos_programs(arg[0], out);
    if (op == GNOS_OP_RUN && count > 2) return run_program(arg, count, out);
    if (op == GNOS_OP_SPAWN && count > 1) return spawn_program(arg, count, out);
    if (op == GNOS_OP_SPAWN_WITH || op == GNOS_OP_STOP_MARKED) return GNOS_ERR_UNSUPPORTED;
    if (op == GNOS_OP_COPY && count == 1) return copy_text(arg[0]);
    if (op == GNOS_OP_OPEN && count == 1) {
        HRESULT started = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        int32_t status = gnos_open((const uint8_t *)arg[0], strlen(arg[0]), 1);
        if (SUCCEEDED(started)) CoUninitialize();
        return status;
    }
    return GNOS_ERR_FAILED;
}

static BOOL CALLBACK close_window(HWND window, LPARAM data) {
    DWORD pid = 0;
    GetWindowThreadProcessId(window, &pid);
    if (pid == (DWORD)data && IsWindowVisible(window)) PostMessageW(window, WM_CLOSE, 0, 0);
    return TRUE;
}

/* Asks the program to close; one without a window is ended. */
int32_t gnos_kill(uint32_t pid) {
    HANDLE process = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, pid);
    if (process == NULL) return status_of(GetLastError());
    EnumWindows(close_window, (LPARAM)pid);
    int32_t status = GNOS_OK;
    if (WaitForSingleObject(process, 1500) == WAIT_TIMEOUT && !TerminateProcess(process, 1)) status = status_of(GetLastError());
    CloseHandle(process);
    return status;
}

/* --- registry --------------------------------------------------------------------------------- */

/* `HKLM\...` reads the machine hive; every other key is in the current user's hive. */
static HKEY hive_of(const uint8_t **key, size_t *len) {
    if (*len > 5 && memcmp(*key, "HKLM\\", 5) == 0) {
        *key += 5;
        *len -= 5;
        return HKEY_LOCAL_MACHINE;
    }
    if (*len > 5 && memcmp(*key, "HKCU\\", 5) == 0) {
        *key += 5;
        *len -= 5;
    }
    return HKEY_CURRENT_USER;
}

int64_t gnos_reg_get(const uint8_t *key, size_t key_len, const uint8_t *name, size_t name_len, uint8_t *out, size_t room) {
    HKEY hive = hive_of(&key, &key_len);
    wchar_t *path = wide_n((const char *)key, key_len), *value = wide_n((const char *)name, name_len);
    if (path == NULL || value == NULL) {
        free(path);
        free(value);
        return -1;
    }
    wchar_t text[4096];
    DWORD size = sizeof text;
    LSTATUS status = RegGetValueW(hive, path, value, RRF_RT_REG_SZ, NULL, text, &size);
    if (status != 0) status = RegGetValueW(hive, path, value, RRF_RT_REG_SZ | RRF_SUBKEY_WOW6432KEY, NULL, text, (size = sizeof text, &size));
    free(path);
    free(value);
    if (status != 0) return -1;
    GnosBuffer b = {0};
    add_wide(&b, text);
    int64_t len = b.len <= room ? (int64_t)b.len : -1;
    if (len > 0) memcpy(out, b.data, b.len);
    free(b.data);
    return len;
}

/* The names of the keys below `key`, each with a line end after it. Gives the size of the list, and copies it only
   when it fits in `room`. -1 when the key is not there, -2 when it cannot be read. */
int64_t gnos_reg_keys(const uint8_t *key, size_t key_len, uint8_t *out, size_t room) {
    HKEY hive = hive_of(&key, &key_len), open = NULL;
    wchar_t *path = wide_n((const char *)key, key_len);
    if (path == NULL) return -2;
    LSTATUS status = RegOpenKeyExW(hive, path, 0, KEY_ENUMERATE_SUB_KEYS, &open);
    free(path);
    if (status != 0) return status == ERROR_FILE_NOT_FOUND || status == ERROR_PATH_NOT_FOUND ? -1 : -2;
    GnosBuffer b = {0};
    int kept = 1;
    for (DWORD at = 0; kept; at++) {
        wchar_t name[256]; /* Windows allows 255 letters. */
        DWORD len = 256;
        status = RegEnumKeyExW(open, at, name, &len, NULL, NULL, NULL, NULL);
        if (status != 0) break;
        add_wide(&b, name);
        kept = gnos_buffer_add(&b, "\n", 1);
    }
    RegCloseKey(open);
    int64_t size = kept && status == ERROR_NO_MORE_ITEMS ? (int64_t)b.len : -2;
    if (size > 0 && b.len <= room) memcpy(out, b.data, b.len);
    free(b.data);
    return size;
}

int32_t gnos_reg_set(const uint8_t *key, size_t key_len, const uint8_t *name, size_t name_len, const uint8_t *value, size_t value_len) {
    if (hive_of(&key, &key_len) != HKEY_CURRENT_USER || key_len == 0) return GNOS_ERR_DENIED;
    if (memchr(key, 0, key_len) != NULL || (name_len > 0 && memchr(name, 0, name_len) != NULL) ||
        (value_len > 0 && memchr(value, 0, value_len) != NULL)) return GNOS_ERR_DENIED;
    wchar_t *path = wide_n((const char *)key, key_len), *label = wide_n((const char *)name, name_len), *text = wide_n((const char *)value, value_len);
    if (path == NULL || path[0] == 0 || label == NULL || text == NULL) {
        free(path);
        free(label);
        free(text);
        return GNOS_ERR_FAILED;
    }
    LSTATUS status = RegSetKeyValueW(HKEY_CURRENT_USER, path, label, REG_SZ, text, (DWORD)((wcslen(text) + 1) * sizeof(wchar_t)));
    free(path);
    free(label);
    free(text);
    return status == 0 ? GNOS_OK : status_of((DWORD)status);
}

/* Deletes one value, or with an empty `name` the whole key. Never passes NULL or L"" to RegDeleteTreeW. */
int32_t gnos_reg_delete(const uint8_t *key, size_t key_len, const uint8_t *name, size_t name_len) {
    if (hive_of(&key, &key_len) != HKEY_CURRENT_USER || key_len < 12) return GNOS_ERR_DENIED;
    if (memchr(key, 0, key_len) != NULL || (name_len > 0 && memchr(name, 0, name_len) != NULL)) return GNOS_ERR_DENIED;
    wchar_t *path = wide_n((const char *)key, key_len);
    wchar_t *label = name_len > 0 ? wide_n((const char *)name, name_len) : NULL;
    if (path == NULL || wcslen(path) < 12 || (name_len > 0 && (label == NULL || label[0] == 0))) {
        free(path);
        free(label);
        return GNOS_ERR_DENIED;
    }
    LSTATUS status = name_len == 0 ? RegDeleteTreeW(HKEY_CURRENT_USER, path) : RegDeleteKeyValueW(HKEY_CURRENT_USER, path, label);
    free(path);
    free(label);
    return status == 0 || status == ERROR_FILE_NOT_FOUND ? GNOS_OK : status_of((DWORD)status);
}

/* 1 when Windows shows Portuguese. */
int32_t gnos_portuguese(void) { return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_PORTUGUESE; }

/* --- single instance -------------------------------------------------------------------------- */

static wchar_t pipe_name[128];

static void serve(void *data) {
    HANDLE pipe = data;
    static char text[8400];
    for (;;) {
        if (ConnectNamedPipe(pipe, NULL) || GetLastError() == ERROR_PIPE_CONNECTED) {
            DWORD len = 0, got = 0;
            while (len < sizeof text && ReadFile(pipe, text + len, sizeof text - len, &got, NULL) && got > 0) len += got;
            if (len < sizeof text) gnos_event_push(text, len);
            SecureZeroMemory(text, sizeof text);
        }
        DisconnectNamedPipe(pipe);
    }
}

int32_t gnos_instance(const uint8_t *dir, size_t dir_len, const uint8_t *text, size_t text_len) {
    unsigned long long hash = 1469598103934665603ull;
    for (size_t n = 0; n < dir_len; n++) hash = (hash ^ dir[n]) * 1099511628211ull;
    swprintf(pipe_name, 128, L"\\\\.\\pipe\\gamenode-desktop-%016llx", hash);
    HANDLE pipe = CreateNamedPipeW(pipe_name, PIPE_ACCESS_INBOUND | FILE_FLAG_FIRST_PIPE_INSTANCE,
                                   PIPE_TYPE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS, 1, 0, 8400, 0, NULL);
    /* The pipe itself says who is first, also when nobody can read from it. */
    if (pipe != INVALID_HANDLE_VALUE) { gnos_thread(serve, pipe); return 1; }
    for (int attempt = 0; attempt < 40; attempt++) {
        HANDLE to = CreateFileW(pipe_name, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, SECURITY_SQOS_PRESENT | SECURITY_IDENTIFICATION, NULL);
        if (to != INVALID_HANDLE_VALUE) {
            ULONG owner = 0;
            if (GetNamedPipeServerProcessId(to, &owner)) AllowSetForegroundWindow(owner);
            DWORD sent = 0;
            BOOL ok = WriteFile(to, text, (DWORD)text_len, &sent, NULL) && sent == text_len;
            CloseHandle(to);
            return ok ? 0 : -1;
        }
        WaitNamedPipeW(pipe_name, 50);
        Sleep(20);
    }
    return -1;
}

/* --- tray ------------------------------------------------------------------------------------- */

#define TRAY_MESSAGE (WM_APP + 1)
#define TRAY_TEXT (WM_APP + 2)
#define TRAY_NOTE (WM_APP + 3)

/* The menu lines. A game has GAME plus its own number, which the app never gives to another one. */
enum { OPEN = 1, QUIT = 2, GAME = 100, GAMES = 5, LABEL = 256 };

struct game { int number; wchar_t label[LABEL]; };
struct tray_text { wchar_t title[64], open[128], quit[128], running[LABEL]; struct game games[GAMES]; };
struct note { wchar_t title[64], text[256]; };

static struct {
    HICON icon;
    HWND window;
    wchar_t title[64], open[128], quit[128], running[LABEL];
    struct game games[GAMES];
} tray;

static void push(const char *name) { gnos_event_push(name, strlen(name)); }

static NOTIFYICONDATAW tray_data(void) {
    NOTIFYICONDATAW d = {.cbSize = sizeof d, .hWnd = tray.window, .uID = 1};
    d.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    d.uCallbackMessage = TRAY_MESSAGE;
    d.hIcon = tray.icon;
    wcsncpy(d.szTip, tray.title, 63);
    return d;
}

/* Adds the icon, or changes it when the taskbar makes it again and it is still there. */
static int tray_show_icon(void) {
    if (tray.window == NULL) return 0;
    NOTIFYICONDATAW d = tray_data();
    if (Shell_NotifyIconW(NIM_ADD, &d)) return 1;
    return Shell_NotifyIconW(NIM_MODIFY, &d) ? 1 : 0;
}

/* The large icon of the program. The one of the tray has 32 pixels, and Windows would enlarge it. */
static HICON program_icon(void) {
    static HICON icon = NULL;
    if (icon == NULL) icon = LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(1), IMAGE_ICON, 256, 256, 0);
    return icon != NULL ? icon : tray.icon;
}

static LRESULT CALLBACK tray_window(HWND window, UINT message, WPARAM w, LPARAM l) {
    static UINT restarted = 0;
    if (message == WM_CREATE) restarted = RegisterWindowMessageW(L"TaskbarCreated");
    if (restarted != 0 && message == restarted) push(tray_show_icon() ? "tray on" : "tray off");
    if (message == TRAY_TEXT) {
        struct tray_text *next = (struct tray_text *)l;
        memcpy(tray.title, next->title, sizeof tray.title);
        memcpy(tray.open, next->open, sizeof tray.open);
        memcpy(tray.quit, next->quit, sizeof tray.quit);
        memcpy(tray.running, next->running, sizeof tray.running);
        memcpy(tray.games, next->games, sizeof tray.games);
        free(next);
        NOTIFYICONDATAW d = tray_data();
        Shell_NotifyIconW(NIM_MODIFY, &d);
        return 0;
    }
    if (message == TRAY_NOTE) {
        struct note *next = (struct note *)l;
        NOTIFYICONDATAW d = tray_data();
        d.uFlags |= NIF_INFO;
        wcsncpy(d.szInfoTitle, next->title, 63);
        wcsncpy(d.szInfo, next->text, 255);
        free(next);
        d.dwInfoFlags = NIIF_USER | NIIF_LARGE_ICON | NIIF_RESPECT_QUIET_TIME;
        d.hBalloonIcon = program_icon();
        if (!Shell_NotifyIconW(NIM_MODIFY, &d)) {
            /* Without the picture, when the system does not take its size. */
            d.dwInfoFlags = NIIF_NONE | NIIF_RESPECT_QUIET_TIME;
            d.hBalloonIcon = NULL;
            Shell_NotifyIconW(NIM_MODIFY, &d);
        }
        return 0;
    }
    if (message == TRAY_MESSAGE && LOWORD(l) == NIN_BALLOONUSERCLICK) push("recap");
    if (message == TRAY_MESSAGE && (LOWORD(l) == WM_LBUTTONUP || LOWORD(l) == WM_LBUTTONDBLCLK)) push("show");
    if (message == TRAY_MESSAGE && LOWORD(l) == WM_RBUTTONUP) {
        HMENU menu = CreatePopupMenu();
        if (tray.running[0] != 0) AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, tray.running);
        for (int n = 0; n < GAMES; n++)
            if (tray.games[n].number > 0) AppendMenuW(menu, MF_STRING, (UINT_PTR)(GAME + tray.games[n].number), tray.games[n].label);
        if (GetMenuItemCount(menu) > 0) AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
        AppendMenuW(menu, MF_STRING, OPEN, tray.open);
        AppendMenuW(menu, MF_STRING, QUIT, tray.quit);
        POINT at;
        GetCursorPos(&at);
        SetForegroundWindow(window);
        int id = (int)TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, at.x, at.y, 0, window, NULL);
        DestroyMenu(menu);
        if (id == OPEN) push("show");
        if (id == QUIT) push("quit");
        if (id > GAME) {
            char line[32];
            snprintf(line, sizeof line, "play %d", id - GAME);
            push(line);
        }
    }
    return DefWindowProcW(window, message, w, l);
}

static void run_tray(void *data) {
    (void)data;
    WNDCLASSW kind = {.lpfnWndProc = tray_window, .hInstance = GetModuleHandleW(NULL), .lpszClassName = L"GameNodeTray"};
    RegisterClassW(&kind);
    tray.window = CreateWindowExW(WS_EX_TOOLWINDOW, L"GameNodeTray", L"", WS_POPUP, 0, 0, 0, 0, NULL, NULL, kind.hInstance, NULL);
    push(tray_show_icon() ? "tray on" : "tray off");
    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) DispatchMessageW(&m);
}

static void put(wchar_t *to, size_t room, const uint8_t *text, size_t len) {
    wchar_t *from = wide_n((const char *)text, len);
    if (from != NULL) wcsncpy(to, from, room - 1);
    free(from);
}

/* `games` has a number, a tab and a label in each line. */
static void put_games(struct game *to, const uint8_t *text, size_t len) {
    size_t at = 0;
    for (int n = 0; n < GAMES && at < len; n++) {
        int number = 0;
        while (at < len && text[at] >= '0' && text[at] <= '9' && number < 100000000) number = number * 10 + (text[at++] - '0');
        size_t from = at < len && text[at] == '\t' ? at + 1 : at;
        while (at < len && text[at] != '\n') at++;
        to[n].number = number;
        put(to[n].label, LABEL, text + from, at - from);
        at++;
    }
}

static HICON icon_from(const uint8_t *rgba, int side) {
    BITMAPV5HEADER head = {.bV5Size = sizeof head, .bV5Width = side, .bV5Height = -side, .bV5Planes = 1, .bV5BitCount = 32, .bV5Compression = BI_BITFIELDS};
    head.bV5RedMask = 0x00FF0000, head.bV5GreenMask = 0x0000FF00, head.bV5BlueMask = 0x000000FF, head.bV5AlphaMask = 0xFF000000;
    void *bits = NULL;
    HDC screen = GetDC(NULL);
    HBITMAP color = CreateDIBSection(screen, (BITMAPINFO *)&head, DIB_RGB_COLORS, &bits, NULL, 0);
    ReleaseDC(NULL, screen);
    HBITMAP mask = CreateBitmap(side, side, 1, 1, NULL);
    if (color == NULL || mask == NULL) return NULL;
    uint8_t *to = bits;
    for (int n = 0; n < side * side; n++) {
        to[n * 4] = rgba[n * 4 + 2];
        to[n * 4 + 1] = rgba[n * 4 + 1];
        to[n * 4 + 2] = rgba[n * 4];
        to[n * 4 + 3] = rgba[n * 4 + 3];
    }
    ICONINFO info = {TRUE, 0, 0, mask, color};
    HICON icon = CreateIconIndirect(&info);
    DeleteObject(color);
    DeleteObject(mask);
    return icon;
}

int32_t gnos_tray(const uint8_t *pixels, size_t pixels_len, uint32_t side, const uint8_t *title, size_t title_len,
                  const uint8_t *open, size_t open_len, const uint8_t *quit, size_t quit_len) {
    if (side == 0 || side > 256 || pixels_len != (size_t)side * side * 4 || tray.icon != NULL) return GNOS_ERR_FAILED;
    tray.icon = icon_from(pixels, (int)side);
    if (tray.icon == NULL) return GNOS_ERR_FAILED;
    put(tray.title, 64, title, title_len);
    put(tray.open, 128, open, open_len);
    put(tray.quit, 128, quit, quit_len);
    return gnos_thread(run_tray, NULL) ? GNOS_OK : GNOS_ERR_FAILED;
}

void gnos_tray_text(const uint8_t *title, size_t title_len, const uint8_t *running, size_t running_len, const uint8_t *games,
                    size_t games_len, const uint8_t *open, size_t open_len, const uint8_t *quit, size_t quit_len) {
    struct tray_text *next = tray.window != NULL ? calloc(1, sizeof *next) : NULL;
    if (next == NULL) return;
    put(next->title, 64, title, title_len);
    put(next->open, 128, open, open_len);
    put(next->quit, 128, quit, quit_len);
    put(next->running, LABEL, running, running_len);
    put_games(next->games, games, games_len);
    if (!PostMessageW(tray.window, TRAY_TEXT, 0, (LPARAM)next)) free(next);
}

void gnos_notify(const uint8_t *title, size_t title_len, const uint8_t *text, size_t text_len) {
    struct note *next = tray.window != NULL ? calloc(1, sizeof *next) : NULL;
    if (next == NULL) return;
    put(next->title, 64, title, title_len);
    put(next->text, 256, text, text_len);
    if (!PostMessageW(tray.window, TRAY_NOTE, 0, (LPARAM)next)) free(next);
}

void gnos_tray_end(void) {
    if (tray.window == NULL) return;
    NOTIFYICONDATAW d = tray_data();
    Shell_NotifyIconW(NIM_DELETE, &d);
}

/* --- this program ----------------------------------------------------------------------------- */

uint64_t gnos_exe(uint8_t *out, size_t cap) {
    static wchar_t path[32768];
    DWORD n = GetModuleFileNameW(NULL, path, 32768);
    if (n == 0 || n >= 32768) return 0;
    int len = WideCharToMultiByte(CP_UTF8, 0, path, (int)n, (char *)out, (int)cap, NULL, NULL);
    return len > 0 ? (uint64_t)len : 0;
}

void gnos_leave(int32_t code) { ExitProcess((UINT)code); }

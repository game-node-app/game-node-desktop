/* Windows: what a game folder holds. Nothing here starts a program. */
#include "../work.h"

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PROGRAM_ROOM 4000

static void text_of(GnosBuffer *out, const wchar_t *text, int len) {
    int n = WideCharToMultiByte(CP_UTF8, 0, text, len, NULL, 0, NULL, NULL);
    if (n <= 0) return;
    char *narrow = malloc((size_t)n);
    if (narrow == NULL) return;
    WideCharToMultiByte(CP_UTF8, 0, text, len, narrow, n, NULL, NULL);
    /* The separators must not come from a file. */
    for (int k = 0; k < n; k++) if (narrow[k] == 0x1e || narrow[k] == 0x1f || narrow[k] == 0) narrow[k] = ' ';
    gnos_buffer_add(out, narrow, (size_t)n);
    free(narrow);
}

static wchar_t *wide(const char *text) {
    int n = MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0);
    wchar_t *out = calloc((size_t)n + 1, sizeof(wchar_t));
    if (out != NULL) MultiByteToWideChar(CP_UTF8, 0, text, -1, out, n);
    return out;
}

static HANDLE open_any(const wchar_t *path, DWORD access) {
    return CreateFileW(path, access, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
}

/* The path without links, as `C:\...` or `\\server\share\...`. */
static wchar_t *canonical(HANDLE file) {
    wchar_t *path = calloc(32768, sizeof(wchar_t));
    DWORD n = path != NULL ? GetFinalPathNameByHandleW(file, path, 32767, FILE_NAME_NORMALIZED | VOLUME_NAME_DOS) : 0;
    if (n == 0 || n >= 32767) {
        free(path);
        return NULL;
    }
    if (wcsncmp(path, L"\\\\?\\UNC\\", 8) == 0) {
        path[6] = L'\\';
        memmove(path, path + 6, (n - 5) * sizeof(wchar_t));
    } else if (wcsncmp(path, L"\\\\?\\", 4) == 0) {
        memmove(path, path + 4, (n - 3) * sizeof(wchar_t));
    }
    return path;
}

static uint32_t le32(const uint8_t *b) { return b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24; }
static uint32_t le16(const uint8_t *b) { return b[0] | (uint32_t)b[1] << 8; }

static int read_at(HANDLE file, uint64_t at, void *to, DWORD len) {
    LARGE_INTEGER where = {.QuadPart = (LONGLONG)at};
    DWORD got = 0;
    return SetFilePointerEx(file, where, NULL, FILE_BEGIN) && ReadFile(file, to, len, &got, NULL) && got == len;
}

/* A 32-bit or 64-bit x86 program with windows or a console; not a library. */
static int is_program(HANDLE file, uint64_t size) {
    uint8_t dos[64], head[24], optional[4096];
    if (!read_at(file, 0, dos, 64) || dos[0] != 'M' || dos[1] != 'Z') return 0;
    uint32_t at = le32(dos + 60);
    if (at > 16u * 1024 * 1024 || !read_at(file, at, head, 24) || memcmp(head, "PE\0\0", 4) != 0) return 0;
    uint32_t machine = le16(head + 4), sections = le16(head + 6), room = le16(head + 20), flags = le16(head + 22);
    if ((machine != 0x14c && machine != 0x8664) || sections == 0 || sections > 96 || !(flags & 2) || (flags & 0x2000)) return 0;
    if (room < 96 || room > 4096 || !read_at(file, (uint64_t)at + 24, optional, room)) return 0;
    uint32_t magic = le16(optional), kind = le16(optional + 68);
    return (magic == 0x10b || magic == 0x20b) && (kind == 2 || kind == 3) && size >= (uint64_t)at + 24 + room + sections * 40ull;
}

/* The product, the description and the original name from the version resource. */
static void add_version(GnosBuffer *out, const wchar_t *path) {
    static const wchar_t *const names[3] = {L"ProductName", L"FileDescription", L"OriginalFilename"};
    DWORD zero = 0, len = GetFileVersionInfoSizeW(path, &zero);
    uint8_t *data = len > 0 && len <= 4u * 1024 * 1024 ? malloc(len) : NULL;
    int ok = data != NULL && GetFileVersionInfoW(path, 0, len, data);
    uint32_t *pairs = NULL;
    UINT pair_bytes = 0;
    if (ok && (!VerQueryValueW(data, L"\\VarFileInfo\\Translation", (void **)&pairs, &pair_bytes) || pair_bytes > 4096)) pair_bytes = 0;
    for (int n = 0; n < 3; n++) {
        gnos_buffer_add(out, "\x1f", 1);
        for (UINT k = 0; ok && k <= pair_bytes / 4; k++) {
            uint32_t pair = k == 0 ? 0x04b00409u : pairs[k - 1];
            wchar_t key[96], *value = NULL;
            UINT count = 0;
            swprintf(key, 96, L"\\StringFileInfo\\%04x%04x\\%ls", pair & 0xffff, pair >> 16, names[n]);
            if (!VerQueryValueW(data, key, (void **)&value, &count) || value == NULL || count == 0 || count > 4096) continue;
            UINT used = 0;
            while (used < count && value[used] != 0) used++;
            UINT blank = 0;
            while (blank < used && value[blank] <= L' ') blank++;
            if (blank == used) continue;
            text_of(out, value, (int)used);
            break;
        }
    }
    free(data);
}

/* One record: path, identity, size, time, program or not, product, description, original name, program for Windows or not. */
static int add_file(GnosBuffer *out, const wchar_t *path) {
    HANDLE file = open_any(path, GENERIC_READ);
    BY_HANDLE_FILE_INFORMATION info;
    if (file == INVALID_HANDLE_VALUE) return 0;
    wchar_t *full = NULL;
    int ok = GetFileInformationByHandle(file, &info) && !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && (full = canonical(file)) != NULL;
    if (ok) {
        uint64_t size = (uint64_t)info.nFileSizeHigh << 32 | info.nFileSizeLow;
        uint64_t time = (uint64_t)info.ftLastWriteTime.dwHighDateTime << 32 | info.ftLastWriteTime.dwLowDateTime;
        const wchar_t *end = wcsrchr(full, L'.');
        int program = end != NULL && _wcsicmp(end, L".exe") == 0 && is_program(file, size);
        char numbers[160];
        text_of(out, full, (int)wcslen(full));
        snprintf(numbers, sizeof numbers, "\x1f%lu:%lu:%lu\x1f%llu\x1f%llu\x1f%d", (unsigned long)info.dwVolumeSerialNumber,
                 (unsigned long)info.nFileIndexHigh, (unsigned long)info.nFileIndexLow, (unsigned long long)size, (unsigned long long)time,
                 program);
        gnos_buffer_text(out, numbers);
        add_version(out, full);
        gnos_buffer_text(out, program ? "\x1f" "1" : "\x1f" "0");
    }
    free(full);
    CloseHandle(file);
    return ok;
}

int32_t gnos_inspect(const char *path, GnosBuffer *out) {
    wchar_t *at = wide(path);
    int ok = at != NULL && add_file(out, at);
    free(at);
    return ok ? GNOS_OK : GNOS_ERR_NOT_FOUND;
}

int32_t gnos_folder(const char *path, GnosBuffer *out) {
    wchar_t *at = wide(path), *full = NULL;
    HANDLE dir = at != NULL ? open_any(at, 0) : INVALID_HANDLE_VALUE;
    BY_HANDLE_FILE_INFORMATION info;
    free(at);
    if (dir == INVALID_HANDLE_VALUE) return GNOS_ERR_NOT_FOUND;
    if (GetFileInformationByHandle(dir, &info) && (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) full = canonical(dir);
    CloseHandle(dir);
    if (full == NULL) return GNOS_ERR_NOT_FOUND;
    text_of(out, full, (int)wcslen(full));
    free(full);
    return GNOS_OK;
}

typedef struct { int seen, programs, cut; } Walk;

static void walk(GnosBuffer *out, const wchar_t *dir, int depth, Walk *w) {
    size_t len = wcslen(dir);
    wchar_t *path = calloc(len + MAX_PATH + 8, sizeof(wchar_t));
    if (path == NULL) return;
    wcscpy(path, dir);
    if (len > 0 && path[len - 1] != L'\\') path[len++] = L'\\';
    wcscpy(path + len, L"*");
    WIN32_FIND_DATAW e;
    HANDLE find = FindFirstFileExW(path, FindExInfoBasic, &e, FindExSearchNameMatch, NULL, FIND_FIRST_EX_LARGE_FETCH);
    if (find == INVALID_HANDLE_VALUE) w->cut = 1;
    else {
        do {
            if (wcscmp(e.cFileName, L".") == 0 || wcscmp(e.cFileName, L"..") == 0) continue;
            if (++w->seen > 10000 || w->programs >= PROGRAM_ROOM) { w->cut = 1; break; }
            if (e.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue;
            wcscpy(path + len, e.cFileName);
            if (e.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                if (depth < 8) walk(out, path, depth + 1, w); else w->cut = 1;
                continue;
            }
            const wchar_t *end = wcsrchr(e.cFileName, L'.');
            if (end == NULL || _wcsicmp(end, L".exe") != 0) continue;
            size_t before = out->len;
            gnos_buffer_add(out, "\x1e", 1);
            if (add_file(out, path)) w->programs++; else out->len = before;
        } while (w->seen <= 10000 && FindNextFileW(find, &e));
        FindClose(find);
    }
    free(path);
}

/* All programs below a folder. The first record is 1 when the search had to stop early. */
int32_t gnos_programs(const char *folder, GnosBuffer *out) {
    wchar_t *at = wide(folder);
    if (at == NULL) return GNOS_ERR_FAILED;
    Walk w = {0};
    gnos_buffer_add(out, "0", 1);
    walk(out, at, 0, &w);
    if (w.cut) out->data[0] = '1';
    free(at);
    return GNOS_OK;
}

/* --- folder notices --------------------------------------------------------------------------- */

static CRITICAL_SECTION folders_lock;
static INIT_ONCE folders_once = INIT_ONCE_STATIC_INIT;
static HANDLE folders_stop;

static BOOL CALLBACK folders_init(PINIT_ONCE once, PVOID a, PVOID *b) {
    (void)once, (void)a, (void)b;
    InitializeCriticalSection(&folders_lock);
    return TRUE;
}

typedef struct { HANDLE stop, seen[MAXIMUM_WAIT_OBJECTS]; DWORD count; } Folders;

static void run_folders(void *data) {
    Folders *f = data;
    for (;;) {
        DWORD hit = WaitForMultipleObjects(f->count, f->seen, FALSE, INFINITE);
        if (hit == WAIT_OBJECT_0 || hit >= WAIT_OBJECT_0 + f->count) break;
        gnos_event_push("folders changed", 15);
        /* A busy folder tells once a second. */
        if (WaitForSingleObject(f->stop, 1000) == WAIT_OBJECT_0) break;
        if (!FindNextChangeNotification(f->seen[hit - WAIT_OBJECT_0])) break;
    }
    for (DWORD n = 1; n < f->count; n++) FindCloseChangeNotification(f->seen[n]);
    CloseHandle(f->stop);
    free(f);
}

/* Watches these folders, a NUL-ended list, in place of the earlier ones. */
void gnos_folders(const uint8_t *list, size_t len) {
    InitOnceExecuteOnce(&folders_once, folders_init, NULL, NULL);
    EnterCriticalSection(&folders_lock);
    if (folders_stop != NULL) { SetEvent(folders_stop); CloseHandle(folders_stop); folders_stop = NULL; }
    Folders *f = calloc(1, sizeof *f);
    if (f != NULL) {
        f->stop = CreateEventW(NULL, TRUE, FALSE, NULL);
        f->seen[f->count++] = f->stop;
        for (size_t at = 0; at < len && f->count < MAXIMUM_WAIT_OBJECTS; at += strlen((const char *)list + at) + 1) {
            wchar_t *path = wide((const char *)list + at);
            HANDLE h = path != NULL ? FindFirstChangeNotificationW(path, TRUE, FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME | FILE_NOTIFY_CHANGE_SIZE | FILE_NOTIFY_CHANGE_LAST_WRITE) : INVALID_HANDLE_VALUE;
            free(path);
            if (h != INVALID_HANDLE_VALUE) f->seen[f->count++] = h;
        }
        HANDLE copy = NULL;
        DuplicateHandle(GetCurrentProcess(), f->stop, GetCurrentProcess(), &copy, 0, FALSE, DUPLICATE_SAME_ACCESS);
        if (f->count > 1 && gnos_thread(run_folders, f)) folders_stop = copy;
        else {
            if (copy != NULL) CloseHandle(copy);
            for (DWORD n = 1; n < f->count; n++) FindCloseChangeNotification(f->seen[n]);
            CloseHandle(f->stop);
            free(f);
        }
    }
    LeaveCriticalSection(&folders_lock);
}

/* Windows: what GameNode needs of RivaTuner Statistics Server (RTSS): a start with administrator rights, keys,
 * the window and the shared memory of RTSS, and its profile exports. The offsets of the shared memory are those
 * of `RTSSSharedMemory.h` of the SDK of RTSS. */
#include "helpers.h"

#include <shellapi.h>
#include <objbase.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --- administrator rights --------------------------------------------------------------------- */

/* `arg[0]` is the program. The answer is its exit code; a "no" of the user is `GNOS_ERR_DENIED`. */
static int32_t elevate(char **arg, int count, GnosBuffer *out) {
    wchar_t *file = wide(arg[0]);
    wchar_t *parameters = count > 1 ? command_line(arg, 1, count) : NULL;
    if (file == NULL || (count > 1 && parameters == NULL)) {
        free(file);
        free(parameters);
        return GNOS_ERR_FAILED;
    }
    HRESULT started = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    SHELLEXECUTEINFOW info = {.cbSize = sizeof info, .fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC,
                              .lpVerb = L"runas", .lpFile = file, .lpParameters = parameters, .nShow = SW_HIDE};
    int32_t status = GNOS_OK;
    if (!ShellExecuteExW(&info)) {
        status = status_of(GetLastError());
    } else if (info.hProcess == NULL) {
        status = GNOS_ERR_FAILED;
    } else {
        DWORD code = 1;
        if (WaitForSingleObject(info.hProcess, INFINITE) == WAIT_OBJECT_0 && GetExitCodeProcess(info.hProcess, &code)) {
            char text[16];
            snprintf(text, sizeof text, "%lu", (unsigned long)code);
            gnos_buffer_text(out, text);
        } else {
            status = GNOS_ERR_FAILED;
        }
        CloseHandle(info.hProcess);
    }
    if (SUCCEEDED(started)) CoUninitialize();
    free(file);
    free(parameters);
    return status;
}

/* --- keys ------------------------------------------------------------------------------------- */

uint32_t gnos_modifiers(void) {
    uint32_t mask = 0;
    if (GetAsyncKeyState(VK_MENU) & 0x8000) mask |= MOD_ALT;
    if (GetAsyncKeyState(VK_CONTROL) & 0x8000) mask |= MOD_CONTROL;
    if (GetAsyncKeyState(VK_SHIFT) & 0x8000) mask |= MOD_SHIFT;
    if ((GetAsyncKeyState(VK_LWIN) | GetAsyncKeyState(VK_RWIN)) & 0x8000) mask |= MOD_WIN;
    return mask;
}

/* The integrity level of a process, or `MAXDWORD` when the system does not let us read it: then it has more rights. */
static DWORD level_of(HANDLE process) {
    HANDLE token = NULL;
    if (!OpenProcessToken(process, TOKEN_QUERY, &token)) return MAXDWORD;
    union { TOKEN_MANDATORY_LABEL label; BYTE room[sizeof(TOKEN_MANDATORY_LABEL) + SECURITY_MAX_SID_SIZE]; } got;
    DWORD length = 0, level = MAXDWORD;
    if (GetTokenInformation(token, TokenIntegrityLevel, &got, sizeof got, &length))
        level = *GetSidSubAuthority(got.label.Label.Sid, *GetSidSubAuthorityCount(got.label.Label.Sid) - 1u);
    CloseHandle(token);
    return level;
}

/* Windows drops a sent key without a word while such a window is in front; the secure desktop has no window. */
int32_t gnos_front_elevated(void) {
    HWND front = GetForegroundWindow();
    if (front == NULL) return 1;
    DWORD pid = 0;
    GetWindowThreadProcessId(front, &pid);
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (process == NULL) return 1;
    DWORD theirs = level_of(process);
    CloseHandle(process);
    return theirs > level_of(GetCurrentProcess()) ? 1 : 0;
}

uint32_t gnos_front_pid(void) {
    HWND front = GetForegroundWindow();
    DWORD pid = 0;
    if (front != NULL) GetWindowThreadProcessId(front, &pid);
    return pid;
}

static void key_input(INPUT *input, UINT vk, int up) {
    input->type = INPUT_KEYBOARD;
    input->ki.wScan = (WORD)MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    input->ki.dwFlags = KEYEVENTF_SCANCODE | (up ? KEYEVENTF_KEYUP : 0);
}

int32_t gnos_send_key(uint32_t modifiers, uint32_t key) {
    static const struct { uint32_t bit; UINT vk; } order[] = {{MOD_CONTROL, VK_CONTROL}, {MOD_SHIFT, VK_SHIFT}, {MOD_ALT, VK_MENU}};
    INPUT input[8] = {0};
    int n = 0;
    for (int i = 0; i < 3; i++)
        if (modifiers & order[i].bit) key_input(&input[n++], order[i].vk, 0);
    key_input(&input[n++], key, 0);
    key_input(&input[n++], key, 1);
    for (int i = 2; i >= 0; i--)
        if (modifiers & order[i].bit) key_input(&input[n++], order[i].vk, 1);
    return SendInput((UINT)n, input, sizeof input[0]) == (UINT)n ? GNOS_OK : GNOS_ERR_DENIED;
}

/* One global combination, on a thread of its own: Windows posts `WM_HOTKEY` to the thread that registered it. */
static struct {
    SRWLOCK lock;
    DWORD thread;
    HANDLE answered;
    int32_t status;
} hotkey = {.lock = SRWLOCK_INIT};

#define HOTKEY_ID 1

static void run_hotkey(void *data) {
    MSG m;
    PeekMessageW(&m, NULL, WM_USER, WM_USER, PM_NOREMOVE);
    hotkey.thread = GetCurrentThreadId();
    SetEvent((HANDLE)data);
    while (GetMessageW(&m, NULL, 0, 0) > 0) {
        if (m.message == WM_HOTKEY) {
            gnos_event_push("hotkey", 6);
        } else if (m.message == WM_APP) {
            UnregisterHotKey(NULL, HOTKEY_ID);
            hotkey.status = GNOS_OK;
            if (m.lParam != 0 && !RegisterHotKey(NULL, HOTKEY_ID, (UINT)m.wParam | MOD_NOREPEAT, (UINT)m.lParam))
                hotkey.status = GetLastError() == ERROR_HOTKEY_ALREADY_REGISTERED ? GNOS_ERR_BUSY : GNOS_ERR_FAILED;
            SetEvent(hotkey.answered);
        }
    }
}

static int start_hotkey_thread(void) {
    if (hotkey.thread != 0) return 1;
    hotkey.answered = CreateEventW(NULL, FALSE, FALSE, NULL);
    HANDLE ready = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (hotkey.answered == NULL || ready == NULL || !gnos_thread(run_hotkey, ready)) return 0;
    WaitForSingleObject(ready, INFINITE);
    CloseHandle(ready);
    return 1;
}

/* A key of 0 releases the combination. The answer is "ok", or "busy" when another program has it. */
static int32_t set_hotkey(const char *modifiers, const char *key, GnosBuffer *out) {
    UINT mask = (UINT)strtoul(modifiers, NULL, 10);
    UINT vk = (UINT)strtoul(key, NULL, 10);
    AcquireSRWLockExclusive(&hotkey.lock);
    int32_t status = GNOS_ERR_FAILED;
    if (start_hotkey_thread() && PostThreadMessageW(hotkey.thread, WM_APP, (WPARAM)mask, (LPARAM)vk) &&
        WaitForSingleObject(hotkey.answered, 5000) == WAIT_OBJECT_0)
        status = hotkey.status;
    ReleaseSRWLockExclusive(&hotkey.lock);
    if (status == GNOS_ERR_FAILED) return status;
    gnos_buffer_text(out, status == GNOS_OK ? "ok" : "busy");
    return GNOS_OK;
}

/* --- the window of RTSS ----------------------------------------------------------------------- */

static int rtss_runs(void) {
    HANDLE list = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (list == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W entry = {.dwSize = sizeof entry};
    int found = 0;
    for (BOOL more = Process32FirstW(list, &entry); more && !found; more = Process32NextW(list, &entry))
        found = _wcsicmp(entry.szExeFile, L"RTSS.exe") == 0;
    CloseHandle(list);
    return found;
}

/* `WM_CLOSE` leaves RTSS running; `WM_QUIT` to the thread of its main window ends it, and it then saves its
 * settings. The answer is "1" when it ran and ended, and "0" when it did not run. */
static int32_t close_rtss(const char *milliseconds, GnosBuffer *out) {
    DWORD wait = (DWORD)strtoul(milliseconds, NULL, 10);
    HWND window = FindWindowW(NULL, L"RivaTunerStatisticsServer");
    if (window == NULL) {
        if (rtss_runs()) return GNOS_ERR_FAILED;
        gnos_buffer_text(out, "0");
        return GNOS_OK;
    }
    DWORD pid = 0;
    DWORD thread = GetWindowThreadProcessId(window, &pid);
    HANDLE process = OpenProcess(SYNCHRONIZE, FALSE, pid);
    if (process == NULL) return status_of(GetLastError());
    int32_t status = GNOS_OK;
    if (!PostThreadMessageW(thread, WM_QUIT, 0, 0)) status = status_of(GetLastError());
    else if (WaitForSingleObject(process, wait) != WAIT_OBJECT_0) status = GNOS_ERR_TIMED_OUT;
    else gnos_buffer_text(out, "1");
    CloseHandle(process);
    return status;
}

/* --- profiles --------------------------------------------------------------------------------- */

typedef void (*LoadProfileFn)(LPCSTR);
typedef void (*SaveProfileFn)(LPCSTR);
typedef BOOL (*ProfilePropertyFn)(LPCSTR, LPBYTE, DWORD);
typedef void (*UpdateProfilesFn)(void);

/* The text in the code page of Windows, as RTSS takes it; NULL when a character has no place in it. */
static char *ansi_of(const char *text) {
    wchar_t *from = wide(text);
    if (from == NULL) return NULL;
    BOOL lost = FALSE;
    BOOL utf8 = GetACP() == CP_UTF8;
    DWORD flags = utf8 ? 0 : WC_NO_BEST_FIT_CHARS;
    int n = WideCharToMultiByte(CP_ACP, flags, from, -1, NULL, 0, NULL, utf8 ? NULL : &lost);
    char *out = n > 0 && !lost ? malloc((size_t)n) : NULL;
    if (out != NULL) WideCharToMultiByte(CP_ACP, flags, from, -1, out, n, NULL, NULL);
    free(from);
    return out;
}

/* `arg`: the path of RTSSHooks64.dll, the profile ("" is the global one), and the limit, or "" to only make RTSS
 * read its profiles again. The answer is the limit that the profile has then. */
static int32_t limit(char **arg, GnosBuffer *out) {
    wchar_t *path = wide(arg[0]);
    char *profile = ansi_of(arg[1]);
    HMODULE module = path != NULL && profile != NULL ? LoadLibraryExW(path, NULL, LOAD_WITH_ALTERED_SEARCH_PATH) : NULL;
    free(path);
    if (module == NULL) {
        free(profile);
        return GNOS_ERR_NOT_FOUND;
    }
    LoadProfileFn load = (LoadProfileFn)(void *)GetProcAddress(module, "LoadProfile");
    SaveProfileFn save = (SaveProfileFn)(void *)GetProcAddress(module, "SaveProfile");
    ProfilePropertyFn get = (ProfilePropertyFn)(void *)GetProcAddress(module, "GetProfileProperty");
    ProfilePropertyFn set = (ProfilePropertyFn)(void *)GetProcAddress(module, "SetProfileProperty");
    UpdateProfilesFn update = (UpdateProfilesFn)(void *)GetProcAddress(module, "UpdateProfiles");
    int32_t status = GNOS_ERR_UNSUPPORTED;
    if (load != NULL && save != NULL && get != NULL && set != NULL && update != NULL) {
        status = GNOS_OK;
        DWORD value = 0;
        if (arg[2][0] != 0) {
            value = (DWORD)strtoul(arg[2], NULL, 10);
            /* RTSS divides the limit by the denominator: with a former 100, a limit of 60 would be 0.6 FPS. */
            DWORD one = 1;
            load(profile);
            if (!set("FramerateLimitDenominator", (LPBYTE)&one, sizeof one) || !set("FramerateLimit", (LPBYTE)&value, sizeof value)) status = GNOS_ERR_FAILED;
            else save(profile);
        }
        if (status == GNOS_OK) {
            update();
            DWORD got = 0;
            load(profile);
            if (!get("FramerateLimit", (LPBYTE)&got, sizeof got)) status = GNOS_ERR_FAILED;
            DWORD by = 0;
            if (arg[2][0] != 0 && (!get("FramerateLimitDenominator", (LPBYTE)&by, sizeof by) || by != 1)) status = GNOS_ERR_FAILED;
            char text[16];
            snprintf(text, sizeof text, "%lu", (unsigned long)got);
            if (status == GNOS_OK) gnos_buffer_text(out, text);
        }
    }
    FreeLibrary(module);
    free(profile);
    return status;
}

/* --- the shared memory ------------------------------------------------------------------------ */

#define RTSS_SIGNATURE 0x52545353u /* 'RTSS' */
#define OSD_OWNER 256u
#define OSD_EX 512u
#define OSD_EX2 266752u
#define APP_NAME 4u
#define APP_STAT_FLAGS 284u

typedef struct {
    HANDLE mapping;
    uint8_t *view;
    size_t size;
    DWORD version, app_size, app_at, app_count, osd_size, osd_at, osd_count;
} Shared;

static void shared_close(Shared *s) {
    if (s->view != NULL) UnmapViewOfFile(s->view);
    if (s->mapping != NULL) CloseHandle(s->mapping);
}

static int inside(const Shared *s, DWORD at, DWORD size, DWORD count) {
    return size != 0 && at <= s->size && (uint64_t)size * count <= (uint64_t)(s->size - at);
}

/* Windows drops the memory when RTSS ends, so `GNOS_ERR_NOT_FOUND` says that it does not run. */
static int32_t shared_open(Shared *s, int write) {
    memset(s, 0, sizeof *s);
    DWORD access = write ? FILE_MAP_READ | FILE_MAP_WRITE : FILE_MAP_READ;
    s->mapping = OpenFileMappingW(access, FALSE, L"RTSSSharedMemoryV2");
    if (s->mapping == NULL) return status_of(GetLastError());
    s->view = MapViewOfFile(s->mapping, access, 0, 0, 0);
    MEMORY_BASIC_INFORMATION region;
    if (s->view == NULL || VirtualQuery(s->view, &region, sizeof region) == 0 || region.RegionSize < 36) {
        shared_close(s);
        return GNOS_ERR_FAILED;
    }
    s->size = region.RegionSize;
    DWORD head[8];
    memcpy(head, s->view, sizeof head);
    s->version = head[1];
    s->app_size = head[2];
    s->app_at = head[3];
    s->app_count = head[4];
    s->osd_size = head[5];
    s->osd_at = head[6];
    s->osd_count = head[7];
    if (head[0] != RTSS_SIGNATURE || (s->version >> 16) != 2 || !inside(s, s->app_at, s->app_size, s->app_count) ||
        !inside(s, s->osd_at, s->osd_size, s->osd_count)) {
        shared_close(s);
        return head[0] == RTSS_SIGNATURE ? GNOS_ERR_UNSUPPORTED : GNOS_ERR_NOT_FOUND;
    }
    return GNOS_OK;
}

/* Adds a text of the memory, which is in the code page of Windows and may fill its room without a final zero. */
static void add_ansi(GnosBuffer *out, const uint8_t *text, size_t room) {
    size_t length = strnlen((const char *)text, room);
    if (length == 0) return;
    wchar_t *to = calloc(length + 1, sizeof *to);
    if (to == NULL) return;
    if (MultiByteToWideChar(CP_ACP, 0, (const char *)text, (int)length, to, (int)length) > 0) add_wide(out, to);
    free(to);
}

/* Records that end with \x1e: "v" and the version, "s" and the text of the slot of OverlayEditor, and for each
 * program with a 3D window "a", its process, \x1f and its path. */
static int32_t state(GnosBuffer *out) {
    Shared s;
    int32_t status = shared_open(&s, 0);
    if (status != GNOS_OK) return status;
    char line[32];
    snprintf(line, sizeof line, "v%lu\x1e", (unsigned long)s.version);
    gnos_buffer_text(out, line);
    for (DWORD n = 0; n < s.osd_count && s.osd_size >= OSD_EX; n++) {
        const uint8_t *entry = s.view + s.osd_at + (size_t)n * s.osd_size;
        if (strncmp((const char *)entry + OSD_OWNER, "RTSSOverlayEditor", 256) != 0) continue;
        gnos_buffer_text(out, "s");
        if (s.osd_size >= OSD_EX2 + 32768u) add_ansi(out, entry + OSD_EX2, 32768);
        if (s.osd_size >= OSD_EX + 4096u) add_ansi(out, entry + OSD_EX, 4096);
        add_ansi(out, entry, 256);
        gnos_buffer_text(out, "\x1e");
        break;
    }
    for (DWORD n = 0; n < s.app_count && s.app_size >= APP_NAME + 260u; n++) {
        const uint8_t *entry = s.view + s.app_at + (size_t)n * s.app_size;
        DWORD pid;
        memcpy(&pid, entry, sizeof pid);
        if (pid == 0) continue;
        snprintf(line, sizeof line, "a%lu\x1f", (unsigned long)pid);
        gnos_buffer_text(out, line);
        add_ansi(out, entry + APP_NAME, 260);
        gnos_buffer_text(out, "\x1e");
    }
    shared_close(&s);
    return GNOS_OK;
}

/* RTSS measures the average and the 1% low of a program only while its statistics are on. */
static int32_t statistics(const char *process) {
    DWORD wanted = (DWORD)strtoul(process, NULL, 10);
    Shared s;
    int32_t status = shared_open(&s, 1);
    if (status != GNOS_OK) return status;
    status = s.version >= 0x20005u && s.app_size >= APP_STAT_FLAGS + 4u ? GNOS_ERR_NOT_FOUND : GNOS_ERR_UNSUPPORTED;
    for (DWORD n = 0; n < s.app_count && status != GNOS_ERR_UNSUPPORTED; n++) {
        uint8_t *entry = s.view + s.app_at + (size_t)n * s.app_size;
        DWORD pid;
        memcpy(&pid, entry, sizeof pid);
        if (pid == 0 || pid != wanted) continue;
        DWORD on = 1;
        memcpy(entry + APP_STAT_FLAGS, &on, sizeof on);
        status = GNOS_OK;
    }
    shared_close(&s);
    return status;
}

int32_t gnos_rtss_work(int32_t op, char **arg, int count, GnosBuffer *out) {
    if (op == GNOS_OP_ELEVATE && count >= 1) return elevate(arg, count, out);
    if (op == GNOS_OP_RTSS_CLOSE && count == 1) return close_rtss(arg[0], out);
    if (op == GNOS_OP_RTSS_HOTKEY && count == 2) return set_hotkey(arg[0], arg[1], out);
    if (op == GNOS_OP_RTSS_LIMIT && count == 3) return limit(arg, out);
    if (op == GNOS_OP_RTSS_STATE) return state(out);
    if (op == GNOS_OP_RTSS_STATS && count == 1) return statistics(arg[0]);
    if (op == GNOS_OP_ANSI && count == 1) {
        char *text = ansi_of(arg[0]);
        if (text == NULL) return GNOS_ERR_FAILED;
        gnos_buffer_text(out, text);
        free(text);
        return GNOS_OK;
    }
    return GNOS_ERR_FAILED;
}

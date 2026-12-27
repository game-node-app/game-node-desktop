/* The windows of the installer are the task dialogs of Windows, so they look like the system. */
#define COBJMACROS
#include "../setup.h"

#include <windows.h>
#include <initguid.h>
#include <commctrl.h>
#include <knownfolders.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <stdlib.h>
#include <string.h>

static INIT_ONCE dll_once = INIT_ONCE_STATIC_INIT;

static BOOL CALLBACK dll_init(PINIT_ONCE once, PVOID param, PVOID *context) {
    (void)once; (void)param; (void)context;
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    return TRUE;
}

void gnsetup_harden(void) {
    InitOnceExecuteOnce(&dll_once, dll_init, NULL, NULL);
}

static wchar_t *wide(const char *s, size_t len) {
    int n = len == 0 ? 0 : MultiByteToWideChar(CP_UTF8, 0, s, (int)len, NULL, 0);
    wchar_t *out = calloc((size_t)n + 1, sizeof *out);
    if (out != NULL && n > 0) MultiByteToWideChar(CP_UTF8, 0, s, (int)len, out, n);
    return out;
}

static size_t narrow(const wchar_t *s, char *out, size_t room) {
    int n = WideCharToMultiByte(CP_UTF8, 0, s, -1, NULL, 0, NULL, NULL);
    if (n <= 1 || (size_t)n > room) return 0;
    WideCharToMultiByte(CP_UTF8, 0, s, -1, out, n, NULL, NULL);
    return (size_t)n - 1;
}

/* Cuts the texts at 0x1e; a text that is not there is empty. */
static void cut(wchar_t *all, wchar_t **part, int count) {
    static wchar_t none[1];
    for (int n = 0; n < count; n++) part[n] = none;
    for (int n = 0; n < count && all != NULL; n++) {
        part[n] = all;
        all = wcschr(all, 0x1e);
        if (all != NULL) *all++ = 0;
    }
}

int32_t gnsetup_ask(const char *texts, size_t len, int32_t kind) {
    gnsetup_harden();
    wchar_t *all = wide(texts, len), *p[6];
    cut(all, p, 6);
    TASKDIALOG_BUTTON buttons[2] = {{101, p[3]}, {IDCANCEL, p[4]}};
    TASKDIALOGCONFIG c = {0};
    c.cbSize = sizeof c;
    c.hInstance = GetModuleHandleW(NULL);
    c.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION | TDF_POSITION_RELATIVE_TO_WINDOW | TDF_VERIFICATION_FLAG_CHECKED;
    c.pszWindowTitle = p[0];
    c.pszMainInstruction = p[1];
    c.pszContent = p[2];
    c.pszMainIcon = kind == 1 ? TD_ERROR_ICON : MAKEINTRESOURCEW(1);
    c.pButtons = buttons;
    c.cButtons = p[4][0] ? 2 : 1;
    c.nDefaultButton = 101;
    if (p[5][0]) c.pszVerificationText = p[5];
    int pressed = 0;
    BOOL checked = FALSE;
    HRESULT r = TaskDialogIndirect(&c, &pressed, NULL, &checked);
    free(all);
    if (FAILED(r) || pressed != 101) return 0;
    return 1 | (checked ? 2 : 0);
}

/* --- progress ----------------------------------------------------------------------------------- */

static wchar_t *bar_texts, *bar_part[2];
static HANDLE bar_thread;
static volatile HWND bar_window;
static volatile LONG bar_percent, bar_done;

static HRESULT CALLBACK bar_call(HWND window, UINT what, WPARAM w, LPARAM l, LONG_PTR data) {
    (void)w; (void)l; (void)data;
    if (what == TDN_CREATED) {
        bar_window = window;
        SendMessageW(window, TDM_ENABLE_BUTTON, IDCANCEL, FALSE);
    }
    if (what == TDN_TIMER) {
        SendMessageW(window, TDM_SET_PROGRESS_BAR_POS, (WPARAM)bar_percent, 0);
        if (bar_done) { SendMessageW(window, TDM_ENABLE_BUTTON, IDCANCEL, TRUE); SendMessageW(window, TDM_CLICK_BUTTON, IDCANCEL, 0); }
    }
    /* The files are half in place, so the window cannot be closed before the end. */
    if (what == TDN_BUTTON_CLICKED && !bar_done) return S_FALSE;
    return S_OK;
}

static DWORD WINAPI bar_run(void *data) {
    (void)data;
    TASKDIALOGCONFIG c = {0};
    c.cbSize = sizeof c;
    c.hInstance = GetModuleHandleW(NULL);
    c.dwFlags = TDF_SHOW_PROGRESS_BAR | TDF_CALLBACK_TIMER | TDF_CAN_BE_MINIMIZED;
    c.dwCommonButtons = TDCBF_CANCEL_BUTTON;
    c.pszWindowTitle = bar_part[0];
    c.pszMainInstruction = bar_part[1];
    c.pszMainIcon = MAKEINTRESOURCEW(1);
    c.pfCallback = bar_call;
    TaskDialogIndirect(&c, NULL, NULL, NULL);
    return 0;
}

int32_t gnsetup_progress_open(const char *texts, size_t len) {
    gnsetup_harden();
    bar_texts = wide(texts, len);
    cut(bar_texts, bar_part, 2);
    bar_percent = 0;
    bar_done = 0;
    bar_thread = CreateThread(NULL, 0, bar_run, NULL, 0, NULL);
    return bar_thread != NULL;
}

void gnsetup_progress(int32_t percent) { InterlockedExchange(&bar_percent, percent); }

void gnsetup_progress_close(void) {
    if (bar_thread == NULL) return;
    InterlockedExchange(&bar_done, 1);
    WaitForSingleObject(bar_thread, 5000);
    CloseHandle(bar_thread);
    bar_thread = NULL;
}

/* --- the shell ---------------------------------------------------------------------------------- */

size_t gnsetup_folder(int32_t which, char *out, size_t room) {
    gnsetup_harden();
    wchar_t *path = NULL;
    size_t n = 0;
    if (SUCCEEDED(SHGetKnownFolderPath(which == 0 ? &FOLDERID_Programs : &FOLDERID_Desktop, 0, NULL, &path))) n = narrow(path, out, room);
    CoTaskMemFree(path);
    return n;
}

int32_t gnsetup_shortcut(const char *link, size_t link_len, const char *target, size_t target_len, const char *dir, size_t dir_len) {
    gnsetup_harden();
    wchar_t *l = wide(link, link_len), *t = wide(target, target_len), *d = wide(dir, dir_len);
    HRESULT start = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    IShellLinkW *s = NULL;
    IPersistFile *f = NULL;
    HRESULT r = CoCreateInstance(&CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, &IID_IShellLinkW, (void **)&s);
    if (SUCCEEDED(r)) r = IShellLinkW_SetPath(s, t);
    if (SUCCEEDED(r)) r = IShellLinkW_SetWorkingDirectory(s, d);
    if (SUCCEEDED(r)) r = IShellLinkW_SetIconLocation(s, t, 0);
    if (SUCCEEDED(r)) r = IShellLinkW_QueryInterface(s, &IID_IPersistFile, (void **)&f);
    if (SUCCEEDED(r)) r = IPersistFile_Save(f, l, TRUE);
    if (f != NULL) IPersistFile_Release(f);
    if (s != NULL) IShellLinkW_Release(s);
    if (SUCCEEDED(start)) CoUninitialize();
    free(l); free(t); free(d);
    return SUCCEEDED(r) ? 0 : 1;
}

size_t gnsetup_shortcut_target(const char *link, size_t link_len, char *out, size_t room) {
    gnsetup_harden();
    wchar_t *l = wide(link, link_len), path[32768] = {0};
    HRESULT start = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    IShellLinkW *s = NULL;
    IPersistFile *f = NULL;
    HRESULT r = CoCreateInstance(&CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, &IID_IShellLinkW, (void **)&s);
    if (SUCCEEDED(r)) r = IShellLinkW_QueryInterface(s, &IID_IPersistFile, (void **)&f);
    if (SUCCEEDED(r)) r = IPersistFile_Load(f, l, STGM_READ);
    if (SUCCEEDED(r)) r = IShellLinkW_GetPath(s, path, 32768, NULL, SLGP_RAWPATH);
    if (f != NULL) IPersistFile_Release(f);
    if (s != NULL) IShellLinkW_Release(s);
    if (SUCCEEDED(start)) CoUninitialize();
    free(l);
    return SUCCEEDED(r) ? narrow(path, out, room) : 0;
}

/* --- the registry of the current user ------------------------------------------------------------- */

int32_t gnsetup_number(const char *key, size_t key_len, const char *name, size_t name_len, uint32_t value) {
    wchar_t *k = wide(key, key_len), *n = wide(name, name_len);
    DWORD number = value;
    LSTATUS r = RegSetKeyValueW(HKEY_CURRENT_USER, k, n, REG_DWORD, &number, sizeof number);
    free(k); free(n);
    return r == ERROR_SUCCESS ? 0 : 1;
}

int32_t gnsetup_drop_key(const char *key, size_t key_len) {
    gnsetup_harden();
    wchar_t *k = wide(key, key_len);
    LSTATUS r = k != NULL && k[0] ? RegDeleteTreeW(HKEY_CURRENT_USER, k) : ERROR_INVALID_PARAMETER;
    free(k);
    return r == ERROR_SUCCESS || r == ERROR_FILE_NOT_FOUND ? 0 : 1;
}

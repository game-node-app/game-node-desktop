// The sign-in window of a store: WebView2 with its own temporary profile.
#define COBJMACROS
#define CINTERFACE
#include "../login.h"
#include <windows.h>
#include <ole2.h>
#include <oleauto.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "WebView2.h"

typedef struct Login Login;
// Every callback object has the same shape: a table, a count nobody needs, and the login.
typedef struct { const void *vtbl; Login *login; } Handler;

struct Login {
    wchar_t *part[9];
    wchar_t *cookies[16];
    char *names[16], *values[16];
    int name_count, url_at;
    HWND window;
    ICoreWebView2Environment *env;
    ICoreWebView2Controller *controller;
    ICoreWebView2 *view;
    ICoreWebView2CookieManager *jar;
    int asking, result;
    ULONGLONG start, limit, looked;
    char *out;
    size_t room;
    Handler on_env, on_controller, on_nav, on_new, on_script, on_cookies;
};

static HRESULT STDMETHODCALLTYPE same(void *self, REFIID id, void **out) { (void)id; *out = self; return S_OK; }
static ULONG STDMETHODCALLTYPE count(void *self) { (void)self; return 1; }

static wchar_t *wide(const char *s, size_t n) {
    int w = MultiByteToWideChar(CP_UTF8, 0, s, (int)n, NULL, 0);
    wchar_t *out = calloc((size_t)w + 1, sizeof *out);
    MultiByteToWideChar(CP_UTF8, 0, s, (int)n, out, w);
    return out;
}

static char *narrow(const wchar_t *s) {
    int n = WideCharToMultiByte(CP_UTF8, 0, s, -1, NULL, 0, NULL, NULL);
    char *out = calloc((size_t)n + 1, 1);
    WideCharToMultiByte(CP_UTF8, 0, s, -1, out, n, NULL, NULL);
    return out;
}

static void finish(Login *l, int result) { if (l->result < 0) { l->result = result; PostQuitMessage(0); } }

// The host must be one of the list or end with ".<host>". A user name in the address is refused.
static int allowed(Login *l, const wchar_t *uri) {
    if (_wcsnicmp(uri, L"https://", 8)) return 0;
    const wchar_t *h = uri + 8;
    size_t n = wcscspn(h, L"/?#");
    for (size_t i = 0; i < n; i++) if (h[i] == L'@' || h[i] == L'\\') return 0;
    size_t port = wcscspn(h, L":");
    if (port < n) n = port;
    for (const wchar_t *p = l->part[3]; *p;) {
        size_t m = wcscspn(p, L"\n");
        if (m && ((n == m && !_wcsnicmp(h, p, m)) || (n > m && h[n - m - 1] == L'.' && !_wcsnicmp(h + n - m, p, m)))) return 1;
        p += m + (p[m] != 0);
    }
    return 0;
}

static void outside(const wchar_t *uri) { if (!_wcsnicmp(uri, L"https://", 8)) ShellExecuteW(NULL, L"open", uri, NULL, NULL, SW_SHOWNORMAL); }

static int at_origin(Login *l) {
    LPWSTR uri = NULL;
    if (!l->view || FAILED(ICoreWebView2_get_Source(l->view, &uri)) || !uri) return 0;
    size_t n = wcslen(l->part[6]);
    int ok = !wcsncmp(uri, l->part[6], n) && (!uri[n] || uri[n] == L'/' || uri[n] == L'?' || uri[n] == L'#');
    CoTaskMemFree(uri);
    return ok;
}

static HRESULT STDMETHODCALLTYPE nav(ICoreWebView2NavigationStartingEventHandler *self, ICoreWebView2 *v, ICoreWebView2NavigationStartingEventArgs *a) {
    (void)v;
    Login *l = ((Handler *)self)->login;
    LPWSTR uri = NULL;
    if (FAILED(ICoreWebView2NavigationStartingEventArgs_get_Uri(a, &uri)) || !uri) return S_OK;
    if (!allowed(l, uri) && wcscmp(uri, L"about:blank")) {
        BOOL user = FALSE;
        ICoreWebView2NavigationStartingEventArgs_put_Cancel(a, TRUE);
        ICoreWebView2NavigationStartingEventArgs_get_IsUserInitiated(a, &user);
        if (user) outside(uri);
    }
    CoTaskMemFree(uri);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE opened(ICoreWebView2NewWindowRequestedEventHandler *self, ICoreWebView2 *v, ICoreWebView2NewWindowRequestedEventArgs *a) {
    (void)v;
    Login *l = ((Handler *)self)->login;
    LPWSTR uri = NULL;
    ICoreWebView2NewWindowRequestedEventArgs_put_Handled(a, TRUE);
    if (SUCCEEDED(ICoreWebView2NewWindowRequestedEventArgs_get_Uri(a, &uri)) && uri) { if (!allowed(l, uri)) outside(uri); CoTaskMemFree(uri); }
    return S_OK;
}

static void next_url(Login *l);

static HRESULT STDMETHODCALLTYPE got(ICoreWebView2GetCookiesCompletedHandler *self, HRESULT hr, ICoreWebView2CookieList *list) {
    Login *l = ((Handler *)self)->login;
    UINT n = 0;
    if (SUCCEEDED(hr) && list) ICoreWebView2CookieList_get_Count(list, &n);
    for (UINT i = 0; i < n; i++) {
        ICoreWebView2Cookie *c = NULL;
        LPWSTR name = NULL, value = NULL;
        if (FAILED(ICoreWebView2CookieList_GetValueAtIndex(list, i, &c)) || !c) continue;
        ICoreWebView2Cookie_get_Name(c, &name);
        ICoreWebView2Cookie_get_Value(c, &value);
        char *key = narrow(name ? name : L"");
        for (int k = 0; k < l->name_count; k++) if (!l->values[k] && value && *value && !strcmp(key, l->names[k])) l->values[k] = narrow(value);
        free(key);
        CoTaskMemFree(name);
        CoTaskMemFree(value);
        ICoreWebView2Cookie_Release(c);
    }
    l->url_at++;
    next_url(l);
    return S_OK;
}

static void next_url(Login *l) {
    const wchar_t *p = l->part[4];
    for (int i = 0; i < l->url_at && *p; i++) { p += wcscspn(p, L"\n"); if (*p) p++; }
    if (*p) {
        size_t n = wcscspn(p, L"\n");
        wchar_t *url = calloc(n + 1, sizeof *url);
        memcpy(url, p, n * sizeof *url);
        HRESULT hr = ICoreWebView2CookieManager_GetCookies(l->jar, url, (ICoreWebView2GetCookiesCompletedHandler *)&l->on_cookies);
        free(url);
        if (FAILED(hr)) l->asking = 0;
        return;
    }
    size_t at = 0;
    // The first name is the cookie that only a signed-in account has.
    if (at_origin(l) && l->name_count && l->values[0]) for (int k = 0; k < l->name_count; k++) {
        if (!l->values[k]) continue;
        int w = snprintf(l->out + at, l->room - at, "%s%s=%s", at ? "; " : "", l->names[k], l->values[k]);
        if (w < 0 || (size_t)w >= l->room - at) { at = 0; break; }
        at += (size_t)w;
    }
    if (at) finish(l, 0); else l->asking = 0;
}

static void collect(Login *l) {
    for (int k = 0; k < l->name_count; k++) { free(l->values[k]); l->values[k] = NULL; }
    l->url_at = 0;
    next_url(l);
}

static HRESULT STDMETHODCALLTYPE scripted(ICoreWebView2ExecuteScriptCompletedHandler *self, HRESULT hr, LPCWSTR json) {
    Login *l = ((Handler *)self)->login;
    if (FAILED(hr) || !json || !wcscmp(json, L"null") || !at_origin(l)) { l->asking = 0; return S_OK; }
    if (!*l->part[5]) {
        char *text = narrow(json);
        size_t n = strlen(text);
        if (n < l->room) { memcpy(l->out, text, n + 1); finish(l, 0); } else l->asking = 0;
        free(text);
        return S_OK;
    }
    collect(l);
    return S_OK;
}

static void fill(Login *l) {
    RECT r;
    GetClientRect(l->window, &r);
    if (l->controller) ICoreWebView2Controller_put_Bounds(l->controller, r);
}

static HRESULT STDMETHODCALLTYPE controlled(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *self, HRESULT hr, ICoreWebView2Controller *c) {
    Login *l = ((Handler *)self)->login;
    ICoreWebView2_2 *two = NULL;
    EventRegistrationToken token;
    if (FAILED(hr) || !c) { finish(l, 3); return S_OK; }
    l->controller = c;
    ICoreWebView2Controller_AddRef(c);
    ICoreWebView2Controller_get_CoreWebView2(c, &l->view);
    if (FAILED(ICoreWebView2_QueryInterface(l->view, &IID_ICoreWebView2_2, (void **)&two)) || FAILED(ICoreWebView2_2_get_CookieManager(two, &l->jar))) { finish(l, 3); return S_OK; }
    ICoreWebView2_2_Release(two);
    ICoreWebView2_add_NavigationStarting(l->view, (ICoreWebView2NavigationStartingEventHandler *)&l->on_nav, &token);
    ICoreWebView2_add_NewWindowRequested(l->view, (ICoreWebView2NewWindowRequestedEventHandler *)&l->on_new, &token);
    fill(l);
    ICoreWebView2_Navigate(l->view, l->part[1]);
    ICoreWebView2Controller_MoveFocus(c, COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE ready(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *self, HRESULT hr, ICoreWebView2Environment *env) {
    Login *l = ((Handler *)self)->login;
    if (FAILED(hr) || !env) { finish(l, 3); return S_OK; }
    l->env = env;
    ICoreWebView2Environment_AddRef(env);
    if (FAILED(ICoreWebView2Environment_CreateCoreWebView2Controller(env, l->window, (ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *)&l->on_controller))) finish(l, 3);
    return S_OK;
}

#define TABLE(name, kind, call) static kind##Vtbl name = { (void *)same, (void *)count, (void *)count, call }
TABLE(t_env, ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler, ready);
TABLE(t_controller, ICoreWebView2CreateCoreWebView2ControllerCompletedHandler, controlled);
TABLE(t_nav, ICoreWebView2NavigationStartingEventHandler, nav);
TABLE(t_new, ICoreWebView2NewWindowRequestedEventHandler, opened);
TABLE(t_script, ICoreWebView2ExecuteScriptCompletedHandler, scripted);
TABLE(t_cookies, ICoreWebView2GetCookiesCompletedHandler, got);

static void control(Login *l) {
    HANDLE f = CreateFileW(l->part[8], GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    char text[16] = {0};
    DWORD n = 0;
    if (f == INVALID_HANDLE_VALUE) return;
    ReadFile(f, text, sizeof text - 1, &n, NULL);
    CloseHandle(f);
    if (!strncmp(text, "close", 5)) finish(l, 1);
    else if (!strncmp(text, "focus", 5)) {
        DeleteFileW(l->part[8]);
        if (IsIconic(l->window)) ShowWindow(l->window, SW_RESTORE);
        SetForegroundWindow(l->window);
    }
}

static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
    Login *l = (Login *)GetWindowLongPtrW(w, GWLP_USERDATA);
    if (!l) return DefWindowProcW(w, m, a, b);
    if (m == WM_SIZE) fill(l);
    if (m == WM_CLOSE) { finish(l, 1); return 0; }
    if (m == WM_TIMER) {
        ULONGLONG now = GetTickCount64();
        control(l);
        if (now - l->start > l->limit) finish(l, 2);
        // An answer can get lost when the page changes meanwhile: ask again after a while.
        else if (l->jar && (!l->asking || now - l->looked > 5000) && now - l->looked > 1000 && at_origin(l)) {
            l->asking = 1;
            l->looked = now;
            if (!*l->part[7]) collect(l);
            else if (FAILED(ICoreWebView2_ExecuteScript(l->view, l->part[7], (ICoreWebView2ExecuteScriptCompletedHandler *)&l->on_script))) l->asking = 0;
        }
        return 0;
    }
    return DefWindowProcW(w, m, a, b);
}

typedef HRESULT(STDAPICALLTYPE *CreateEnv)(PCWSTR, PCWSTR, ICoreWebView2EnvironmentOptions *, ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *);

static HMODULE load_webview2(void) {
    wchar_t path[32768];
    DWORD n = GetModuleFileNameW(NULL, path, 32768);
    if (n == 0 || n >= 32768) return NULL;
    wchar_t *slash = wcsrchr(path, L'\\');
    wchar_t *fslash = wcsrchr(path, L'/');
    if (fslash != NULL && (slash == NULL || fslash > slash)) slash = fslash;
    if (slash == NULL) return NULL;
    static const wchar_t dll[] = L"WebView2Loader.dll";
    size_t dir_len = (size_t)(slash - path) + 1;
    if (dir_len + sizeof(dll) / sizeof(dll[0]) > 32768) return NULL;
    memcpy(slash + 1, dll, sizeof(dll));
    return LoadLibraryExW(path, NULL, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
}

int gnlogin_run(const char *text, size_t len, uint32_t width, uint32_t height, uint32_t seconds, char *out, size_t room) {
    static Login l;
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    int n = 0;
    for (const char *p = text; n < 9; n++) {
        size_t m = strcspn(p, "\x1e");
        l.part[n] = wide(p, m);
        if (n == 5) for (const char *q = p, *end = p + m; q < end && l.name_count < 16;) {
            size_t k = 0;
            while (q + k < end && q[k] != '\n') k++;
            l.names[l.name_count] = calloc(k + 1, 1);
            memcpy(l.names[l.name_count++], q, k);
            q += k + 1;
        }
        if (!p[m]) { n++; break; }
        p += m + 1;
    }
    if (n < 9) return 3;
    l.out = out; l.room = room; l.result = -1; l.start = GetTickCount64(); l.limit = (ULONGLONG)seconds * 1000;
    l.on_env = (Handler){ &t_env, &l }; l.on_controller = (Handler){ &t_controller, &l }; l.on_nav = (Handler){ &t_nav, &l };
    l.on_new = (Handler){ &t_new, &l }; l.on_script = (Handler){ &t_script, &l }; l.on_cookies = (Handler){ &t_cookies, &l };
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if (FAILED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED))) return 3;
    HMODULE lib = load_webview2();
    CreateEnv create = lib ? (CreateEnv)(void *)GetProcAddress(lib, "CreateCoreWebView2EnvironmentWithOptions") : NULL;
    if (!create) return 3;
    WNDCLASSW c = { .lpfnWndProc = proc, .hInstance = GetModuleHandleW(NULL), .lpszClassName = L"GameNodeStoreLogin", .hIcon = LoadIconW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(1)), .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW), .hbrBackground = (HBRUSH)(COLOR_WINDOW + 1) };
    RegisterClassW(&c);
    UINT dpi = GetDpiForSystem();
    RECT r = { 0, 0, MulDiv((int)width, (int)dpi, 96), MulDiv((int)height, (int)dpi, 96) };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    l.window = CreateWindowW(c.lpszClassName, l.part[0], WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, NULL, NULL, c.hInstance, NULL);
    if (!l.window) return 3;
    SetWindowLongPtrW(l.window, GWLP_USERDATA, (LONG_PTR)&l);
    ShowWindow(l.window, SW_SHOW);
    SetForegroundWindow(l.window);
    SetTimer(l.window, 1, 250, NULL);
    if (FAILED(create(NULL, l.part[2], NULL, (ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *)&l.on_env))) finish(&l, 3);
    MSG m;
    while (l.result < 0 && GetMessageW(&m, NULL, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    if (l.controller) ICoreWebView2Controller_Close(l.controller);
    DestroyWindow(l.window);
    return l.result < 0 ? 1 : l.result;
}

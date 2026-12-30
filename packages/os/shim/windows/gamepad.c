/* Windows gamepad (dynamic XInput + battery + rumble) and display enumeration (Win32).
 *
 * Dynamically loads `xinput1_4.dll` (or `xinput9_1_0.dll`) so no extra import library is needed
 * and the binary runs cleanly on every Windows 10/11 machine even without an XInput controller.
 */
#include "gnos.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define GP_BIT_A      (1u << 0)
#define GP_BIT_B      (1u << 1)
#define GP_BIT_X      (1u << 2)
#define GP_BIT_Y      (1u << 3)
#define GP_BIT_UP     (1u << 4)
#define GP_BIT_DOWN   (1u << 5)
#define GP_BIT_LEFT   (1u << 6)
#define GP_BIT_RIGHT  (1u << 7)
#define GP_BIT_LB     (1u << 8)
#define GP_BIT_RB     (1u << 9)
#define GP_BIT_LT     (1u << 10)
#define GP_BIT_RT     (1u << 11)
#define GP_BIT_MENU   (1u << 12)
#define GP_BIT_VIEW   (1u << 13)
#define GP_BIT_GUIDE  (1u << 14)

#define GP_KIND_NONE  0
#define GP_KIND_XBOX  1

typedef struct {
    WORD wButtons;
    BYTE bLeftTrigger;
    BYTE bRightTrigger;
    SHORT sThumbLX;
    SHORT sThumbLY;
    SHORT sThumbRX;
    SHORT sThumbRY;
} XINPUT_GAMEPAD_MIN;

typedef struct {
    DWORD dwPacketNumber;
    XINPUT_GAMEPAD_MIN Gamepad;
} XINPUT_STATE_MIN;

typedef struct {
    WORD wLeftMotorSpeed;
    WORD wRightMotorSpeed;
} XINPUT_VIBRATION_MIN;

typedef struct {
    BYTE BatteryType;
    BYTE BatteryLevel;
} XINPUT_BATTERY_MIN;

typedef DWORD (WINAPI *PFN_XInputGetState)(DWORD, XINPUT_STATE_MIN *);
typedef DWORD (WINAPI *PFN_XInputSetState)(DWORD, XINPUT_VIBRATION_MIN *);
typedef DWORD (WINAPI *PFN_XInputGetBattery)(DWORD, BYTE, XINPUT_BATTERY_MIN *);

static int g_xinput_init = 0;
static PFN_XInputGetState g_get_state_ex = NULL;
static PFN_XInputGetState g_get_state = NULL;
static PFN_XInputSetState g_set_state = NULL;
static PFN_XInputGetBattery g_get_battery = NULL;
static int g_active_slot = -1;
static ULONGLONG g_rumble_until = 0;

static void init_xinput(void) {
    if (g_xinput_init) return;
    g_xinput_init = 1;
    HMODULE mod = LoadLibraryW(L"xinput1_4.dll");
    if (mod == NULL) mod = LoadLibraryW(L"xinput1_3.dll");
    if (mod == NULL) mod = LoadLibraryW(L"xinput9_1_0.dll");
    if (mod == NULL) return;
    /* Ordinal 100 in xinput1_4/1_3 is XInputGetStateEx which also reports the Guide button (0x0400). */
    g_get_state_ex = (PFN_XInputGetState)(void *)GetProcAddress(mod, (LPCSTR)(uintptr_t)100);
    g_get_state = (PFN_XInputGetState)(void *)GetProcAddress(mod, "XInputGetState");
    g_set_state = (PFN_XInputSetState)(void *)GetProcAddress(mod, "XInputSetState");
    g_get_battery = (PFN_XInputGetBattery)(void *)GetProcAddress(mod, "XInputGetBatteryInformation");
}

int32_t gnos_gamepad_poll(uint32_t *buttons, int32_t *kind, int32_t *battery, int32_t *wired,
                          uint8_t *name_out, size_t name_cap) {
    init_xinput();
    PFN_XInputGetState fn = g_get_state_ex != NULL ? g_get_state_ex : g_get_state;
    if (fn == NULL) {
        *buttons = 0;
        *kind = GP_KIND_NONE;
        *battery = -1;
        *wired = 0;
        return -1;
    }

    if (g_rumble_until != 0 && GetTickCount64() >= g_rumble_until) {
        g_rumble_until = 0;
        if (g_active_slot >= 0 && g_set_state != NULL) {
            XINPUT_VIBRATION_MIN zero = {0, 0};
            (void)g_set_state((DWORD)g_active_slot, &zero);
        }
    }

    XINPUT_STATE_MIN st;
    int slot = -1;
    if (g_active_slot >= 0 && fn((DWORD)g_active_slot, &st) == ERROR_SUCCESS) {
        slot = g_active_slot;
    } else {
        for (int i = 0; i < 4; i++) {
            if (fn((DWORD)i, &st) == ERROR_SUCCESS) {
                slot = i;
                break;
            }
        }
    }
    g_active_slot = slot;
    if (slot < 0) {
        *buttons = 0;
        *kind = GP_KIND_NONE;
        *battery = -1;
        *wired = 0;
        return -1;
    }

    WORD b = st.Gamepad.wButtons;
    uint32_t mask = 0;
    if (b & 0x1000u) mask |= GP_BIT_A;
    if (b & 0x2000u) mask |= GP_BIT_B;
    if (b & 0x4000u) mask |= GP_BIT_X;
    if (b & 0x8000u) mask |= GP_BIT_Y;
    if ((b & 0x0001u) || st.Gamepad.sThumbLY > 18000) mask |= GP_BIT_UP;
    if ((b & 0x0002u) || st.Gamepad.sThumbLY < -18000) mask |= GP_BIT_DOWN;
    if ((b & 0x0004u) || st.Gamepad.sThumbLX < -18000) mask |= GP_BIT_LEFT;
    if ((b & 0x0008u) || st.Gamepad.sThumbLX > 18000) mask |= GP_BIT_RIGHT;
    if (b & 0x0100u) mask |= GP_BIT_LB;
    if (b & 0x0200u) mask |= GP_BIT_RB;
    if (st.Gamepad.bLeftTrigger > 90) mask |= GP_BIT_LT;
    if (st.Gamepad.bRightTrigger > 90) mask |= GP_BIT_RT;
    if (b & 0x0010u) mask |= GP_BIT_MENU;
    if (b & 0x0020u) mask |= GP_BIT_VIEW;
    if (b & 0x0400u) mask |= GP_BIT_GUIDE;

    int batt = -1;
    int is_wired = 1;
    if (g_get_battery != NULL) {
        XINPUT_BATTERY_MIN bi;
        memset(&bi, 0, sizeof(bi));
        if (g_get_battery((DWORD)slot, 0 /* BATTERY_DEVTYPE_GAMEPAD */, &bi) == ERROR_SUCCESS) {
            if (bi.BatteryType == 1 /* WIRED */) {
                is_wired = 1;
                batt = -1;
            } else if (bi.BatteryType == 2 || bi.BatteryType == 3 /* ALKALINE / NIMH */) {
                is_wired = 0;
                if (bi.BatteryLevel == 0) batt = 10;
                else if (bi.BatteryLevel == 1) batt = 35;
                else if (bi.BatteryLevel == 2) batt = 70;
                else batt = 95;
            }
        }
    }

    *buttons = mask;
    *kind = GP_KIND_XBOX;
    *battery = batt;
    *wired = is_wired;
    const char *label = "Xbox Controller";
    size_t len = strlen(label);
    if (len > name_cap) len = name_cap;
    if (len > 0 && name_out != NULL) memcpy(name_out, label, len);
    return (int32_t)len;
}

int32_t gnos_gamepad_rumble(uint32_t strength_pct, uint32_t ms) {
    init_xinput();
    if (g_active_slot < 0 || g_set_state == NULL) return GNOS_ERR_UNSUPPORTED;
    if (strength_pct > 100u) strength_pct = 100u;
    if (ms > 500u) ms = 500u;
    WORD mag = (WORD)((strength_pct * 65535u) / 100u);
    XINPUT_VIBRATION_MIN vib = {mag, mag};
    if (g_set_state((DWORD)g_active_slot, &vib) != ERROR_SUCCESS) return GNOS_ERR_FAILED;
    g_rumble_until = GetTickCount64() + (ULONGLONG)ms;
    return GNOS_OK;
}

typedef struct {
    uint8_t *out;
    size_t cap;
    size_t pos;
    int index;
} DispCtx;

/* The name on the monitor itself. `EnumDisplayDevices` says "Generic PnP Monitor" for almost each one. */
static BOOL monitor_name(const WCHAR *path, char *out, int cap) {
    DISPLAYCONFIG_PATH_INFO paths[32];
    DISPLAYCONFIG_MODE_INFO modes[64];
    UINT32 np = 32, nm = 64;
    if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &np, paths, &nm, modes, NULL) != ERROR_SUCCESS) return FALSE;
    for (UINT32 i = 0; i < np; i++) {
        DISPLAYCONFIG_TARGET_DEVICE_NAME t;
        memset(&t, 0, sizeof(t));
        t.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME;
        t.header.size = sizeof(t);
        t.header.adapterId = paths[i].targetInfo.adapterId;
        t.header.id = paths[i].targetInfo.id;
        if (DisplayConfigGetDeviceInfo(&t.header) != ERROR_SUCCESS || _wcsicmp(t.monitorDevicePath, path) != 0) continue;
        return t.monitorFriendlyDeviceName[0] != 0
            && WideCharToMultiByte(CP_UTF8, 0, t.monitorFriendlyDeviceName, -1, out, cap, NULL, NULL) > 0;
    }
    return FALSE;
}

/* The id is the interface path of the monitor, because Windows can number `\\.\DISPLAY1` again. The
 * window accepts both: see `blood_ui_fullscreen_on`. */
static BOOL CALLBACK enum_mon_proc(HMONITOR mon, HDC dc, LPRECT rect, LPARAM lp) {
    (void)dc;
    (void)rect;
    DispCtx *ctx = (DispCtx *)lp;
    MONITORINFOEXW mi;
    memset(&mi, 0, sizeof(mi));
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(mon, (LPMONITORINFO)&mi)) return TRUE;

    char id_utf8[512];
    int idn = WideCharToMultiByte(CP_UTF8, 0, mi.szDevice, -1, id_utf8, (int)sizeof(id_utf8), NULL, NULL);
    if (idn <= 0) snprintf(id_utf8, sizeof(id_utf8), "DISPLAY%d", ctx->index + 1);

    char name_utf8[128];
    name_utf8[0] = 0;
    DISPLAY_DEVICEW dd;
    memset(&dd, 0, sizeof(dd));
    dd.cb = sizeof(dd);
    if (EnumDisplayDevicesW(mi.szDevice, 0, &dd, EDD_GET_DEVICE_INTERFACE_NAME)) {
        char path[512];
        if (dd.DeviceID[0] != 0 && WideCharToMultiByte(CP_UTF8, 0, dd.DeviceID, -1, path, (int)sizeof(path), NULL, NULL) > 0) {
            memcpy(id_utf8, path, sizeof(id_utf8));
        }
        if (!monitor_name(dd.DeviceID, name_utf8, (int)sizeof(name_utf8)) && dd.DeviceString[0] != 0) {
            (void)WideCharToMultiByte(CP_UTF8, 0, dd.DeviceString, -1, name_utf8, (int)sizeof(name_utf8), NULL, NULL);
        }
    }
    if (name_utf8[0] == 0) {
        snprintf(name_utf8, sizeof(name_utf8), "Display %d", ctx->index + 1);
    }

    int w = (int)(mi.rcMonitor.right - mi.rcMonitor.left);
    int h = (int)(mi.rcMonitor.bottom - mi.rcMonitor.top);
    int x = (int)mi.rcMonitor.left;
    int y = (int)mi.rcMonitor.top;
    int primary = (mi.dwFlags & MONITORINFOF_PRIMARY) != 0 ? 1 : 0;

    char line[768];
    int ln = snprintf(line, sizeof(line), "%s\t%s\t%d\t%d\t%d\t%d\t%d\n",
                      id_utf8, name_utf8, w, h, x, y, primary);
    if (ln > 0 && ln < (int)sizeof(line) && ctx->pos + (size_t)ln <= ctx->cap) {
        memcpy(ctx->out + ctx->pos, line, (size_t)ln);
        ctx->pos += (size_t)ln;
    }
    ctx->index++;
    return TRUE;
}

uint64_t gnos_displays(uint8_t *out, size_t cap) {
    if (out == NULL || cap == 0) return 0;
    DispCtx ctx = { out, cap, 0, 0 };
    (void)EnumDisplayMonitors(NULL, NULL, enum_mon_proc, (LPARAM)&ctx);
    return (uint64_t)ctx.pos;
}

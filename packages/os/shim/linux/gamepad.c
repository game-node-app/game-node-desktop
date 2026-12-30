/* Linux gamepad (evdev + sysfs battery + FF_RUMBLE) and display enumeration (DRM sysfs).
 *
 * Non-blocking: every poll drains pending evdev events with O_NONBLOCK and rescans `/dev/input`
 * at most once per second when no controller is open. Zero extra shared-library dependencies.
 */
#include "gnos.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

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
#define GP_KIND_PS    2
#define GP_KIND_NINT  3

#define BITS_PER_LONG (sizeof(unsigned long) * 8)
#define NBITS(x) ((((x) - 1) / BITS_PER_LONG) + 1)
#define TEST_BIT(bit, arr) (((arr)[(bit) / BITS_PER_LONG] >> ((bit) % BITS_PER_LONG)) & 1UL)

typedef struct {
    int fd;
    int kind;
    int wired;
    int battery;
    int ff_id;
    int has_ff;
    char name[128];
    char event_name[64];
    uint32_t btn_bits;
    int hat_x;
    int hat_y;
    int lx;
    int ly;
    int lx_min;
    int lx_max;
    int ly_min;
    int ly_max;
    int lt;
    int rt;
    int lt_min;
    int lt_max;
    int rt_min;
    int rt_max;
    int lt_code;
    int rt_code;
    int lt_down;
    int rt_down;
    int dropped;
    int64_t last_scan_ms;
    int64_t last_batt_ms;
} LinuxGamepad;

static LinuxGamepad g_pad = { .fd = -1, .ff_id = -1, .battery = -1, .lt_code = -1, .rt_code = -1 };

static int64_t now_ms(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0;
    return (int64_t)ts.tv_sec * 1000 + (int64_t)(ts.tv_nsec / 1000000);
}

static void gp_close(void) {
    if (g_pad.fd >= 0) {
        if (g_pad.ff_id >= 0) {
            (void)ioctl(g_pad.fd, EVIOCRMFF, g_pad.ff_id);
        }
        close(g_pad.fd);
    }
    int64_t scan = g_pad.last_scan_ms;
    memset(&g_pad, 0, sizeof(g_pad));
    g_pad.fd = -1;
    g_pad.ff_id = -1;
    g_pad.battery = -1;
    g_pad.lt_code = -1;
    g_pad.rt_code = -1;
    g_pad.last_scan_ms = scan;
}

static int classify_vendor(uint16_t vendor, const char *name) {
    if (vendor == 0x054Cu) return GP_KIND_PS;
    if (vendor == 0x057Eu) return GP_KIND_NINT;
    if (name != NULL) {
        if (strstr(name, "DualSense") != NULL || strstr(name, "DualShock") != NULL ||
            strstr(name, "PlayStation") != NULL || strstr(name, "Sony") != NULL) {
            return GP_KIND_PS;
        }
        if (strstr(name, "Nintendo") != NULL || strstr(name, "Pro Controller") != NULL ||
            strstr(name, "Joy-Con") != NULL) {
            return GP_KIND_NINT;
        }
    }
    return GP_KIND_XBOX;
}

static int read_int_file(const char *path, int *out) {
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return 0;
    char buf[64];
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n <= 0) return 0;
    buf[n] = 0;
    *out = atoi(buf);
    return 1;
}

/* Battery of this controller only. The input device is a child of the device that also owns the
 * battery (hid-playstation, hid-nintendo, xpadneo, xone), so the battery of a keyboard, a mouse
 * or another controller never matches. The way it is connected does not follow from a battery:
 * a DualSense on a USB cable has one too. */
static void refresh_battery(void) {
    g_pad.battery = -1;
    char link[320];
    snprintf(link, sizeof(link), "/sys/class/input/%s/device", g_pad.event_name);
    char *pad = realpath(link, NULL);
    if (pad == NULL) return;
    DIR *dir = opendir("/sys/class/power_supply");
    if (dir == NULL) {
        free(pad);
        return;
    }
    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL) {
        if (ent->d_name[0] == '.') continue;
        char p[320];
        snprintf(p, sizeof(p), "/sys/class/power_supply/%s/device", ent->d_name);
        char *owner = realpath(p, NULL);
        if (owner == NULL) continue;
        size_t n = strlen(owner);
        int same = strncmp(pad, owner, n) == 0 && (pad[n] == '/' || pad[n] == 0);
        free(owner);
        if (!same) continue;
        snprintf(p, sizeof(p), "/sys/class/power_supply/%s/capacity", ent->d_name);
        int cap = -1;
        if (read_int_file(p, &cap) && cap >= 0 && cap <= 100) {
            g_pad.battery = cap;
            break;
        }
    }
    closedir(dir);
    free(pad);
}

static int try_open_event(const char *ev_name) {
    char path[128];
    snprintf(path, sizeof(path), "/dev/input/%s", ev_name);
    int fd = open(path, O_RDWR | O_NONBLOCK | O_CLOEXEC);
    int rw = 1;
    if (fd < 0) {
        fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        rw = 0;
    }
    if (fd < 0) return 0;

    unsigned long evbits[NBITS(EV_MAX)] = {0};
    unsigned long keybits[NBITS(KEY_MAX)] = {0};
    unsigned long absbits[NBITS(ABS_MAX)] = {0};
    if (ioctl(fd, EVIOCGBIT(0, sizeof(evbits)), evbits) < 0 ||
        ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keybits)), keybits) < 0) {
        close(fd);
        return 0;
    }
    /* Require standard gamepad face buttons (BTN_SOUTH/BTN_GAMEPAD and BTN_EAST). */
    if (!TEST_BIT(EV_KEY, evbits) || !TEST_BIT(BTN_SOUTH, keybits) || !TEST_BIT(BTN_EAST, keybits)) {
        close(fd);
        return 0;
    }
    (void)ioctl(fd, EVIOCGBIT(EV_ABS, sizeof(absbits)), absbits);

    struct input_id id;
    memset(&id, 0, sizeof(id));
    (void)ioctl(fd, EVIOCGID, &id);

    char name[128];
    memset(name, 0, sizeof(name));
    if (ioctl(fd, EVIOCGNAME(sizeof(name) - 1), name) < 0 || name[0] == 0) {
        snprintf(name, sizeof(name), "Controller");
    }

    g_pad.fd = fd;
    g_pad.kind = classify_vendor(id.vendor, name);
    g_pad.wired = (id.bustype == BUS_USB) ? 1 : 0;
    snprintf(g_pad.name, sizeof(g_pad.name), "%s", name);
    snprintf(g_pad.event_name, sizeof(g_pad.event_name), "%s", ev_name);
    g_pad.ff_id = -1;
    g_pad.has_ff = 0;

    if (rw && TEST_BIT(EV_FF, evbits)) {
        unsigned long ffbits[NBITS(FF_MAX)] = {0};
        if (ioctl(fd, EVIOCGBIT(EV_FF, sizeof(ffbits)), ffbits) >= 0 && TEST_BIT(FF_RUMBLE, ffbits)) {
            g_pad.has_ff = 1;
        }
    }

    struct input_absinfo ai;
    if (TEST_BIT(ABS_X, absbits) && ioctl(fd, EVIOCGABS(ABS_X), &ai) == 0 && ai.maximum > ai.minimum) {
        g_pad.lx_min = ai.minimum;
        g_pad.lx_max = ai.maximum;
    } else {
        g_pad.lx_min = -32768;
        g_pad.lx_max = 32767;
    }
    /* Start sticks centered so Bluetooth HID drivers that report 0 on 0..65535 before the first
     * input event do not latch a phantom Left/Up press. */
    g_pad.lx = (int)(((int64_t)g_pad.lx_min + (int64_t)g_pad.lx_max) / 2);

    if (TEST_BIT(ABS_Y, absbits) && ioctl(fd, EVIOCGABS(ABS_Y), &ai) == 0 && ai.maximum > ai.minimum) {
        g_pad.ly_min = ai.minimum;
        g_pad.ly_max = ai.maximum;
    } else {
        g_pad.ly_min = -32768;
        g_pad.ly_max = 32767;
    }
    g_pad.ly = (int)(((int64_t)g_pad.ly_min + (int64_t)g_pad.ly_max) / 2);

    g_pad.lt_code = -1;
    g_pad.rt_code = -1;
    g_pad.lt_down = 0;
    g_pad.rt_down = 0;

    /* Trigger axis mapping across Linux drivers:
     * 1. Bluetooth Xbox One/Series, hid-microsoft, xpadneo, and many 8BitDo controllers expose
     *    triggers on ABS_BRAKE (LT) and ABS_GAS (RT), while ABS_Z/ABS_RZ carry the right stick!
     * 2. Standard kernel gamepad drivers (xpad, xone, hid-playstation DualSense/DS4, Steam Deck)
     *    expose the right stick on ABS_RX/ABS_RY and the triggers on ABS_Z (LT) / ABS_RZ (RT).
     * 3. Controllers with digital triggers only (e.g. Switch Pro) use BTN_TL2/BTN_TR2 in map_key. */
    if (TEST_BIT(ABS_BRAKE, absbits) && ioctl(fd, EVIOCGABS(ABS_BRAKE), &ai) == 0 && ai.maximum > ai.minimum) {
        g_pad.lt_code = ABS_BRAKE;
        g_pad.lt_min = ai.minimum;
        g_pad.lt_max = ai.maximum;
        g_pad.lt = ai.minimum;
    }
    if (TEST_BIT(ABS_GAS, absbits) && ioctl(fd, EVIOCGABS(ABS_GAS), &ai) == 0 && ai.maximum > ai.minimum) {
        g_pad.rt_code = ABS_GAS;
        g_pad.rt_min = ai.minimum;
        g_pad.rt_max = ai.maximum;
        g_pad.rt = ai.minimum;
    }
    int has_rstick_rxy = TEST_BIT(ABS_RX, absbits) && TEST_BIT(ABS_RY, absbits);
    if (g_pad.lt_code < 0 && has_rstick_rxy && TEST_BIT(ABS_Z, absbits) &&
        ioctl(fd, EVIOCGABS(ABS_Z), &ai) == 0 && ai.maximum > ai.minimum) {
        g_pad.lt_code = ABS_Z;
        g_pad.lt_min = ai.minimum;
        g_pad.lt_max = ai.maximum;
        g_pad.lt = ai.minimum;
    }
    if (g_pad.rt_code < 0 && has_rstick_rxy && TEST_BIT(ABS_RZ, absbits) &&
        ioctl(fd, EVIOCGABS(ABS_RZ), &ai) == 0 && ai.maximum > ai.minimum) {
        g_pad.rt_code = ABS_RZ;
        g_pad.rt_min = ai.minimum;
        g_pad.rt_max = ai.maximum;
        g_pad.rt = ai.minimum;
    }
    refresh_battery();
    g_pad.last_batt_ms = now_ms();
    return 1;
}

static void gp_scan(void) {
    DIR *dir = opendir("/dev/input");
    if (dir == NULL) return;
    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL) {
        if (strncmp(ent->d_name, "event", 5) != 0) continue;
        if (try_open_event(ent->d_name)) break;
    }
    closedir(dir);
}

static uint32_t map_key(uint16_t code, int kind) {
    switch (code) {
        case BTN_SOUTH: return GP_BIT_A;
        case BTN_EAST: return GP_BIT_B;
        /* Linux evdev quirk: Xbox drivers (xpad, xone, xpadneo, hid-microsoft, hid-generic)
         * map face buttons by label so Xbox X (left) is BTN_X == BTN_NORTH (0x133) and
         * Xbox Y (top) is BTN_Y == BTN_WEST (0x134). PlayStation (hid-playstation) and
         * Nintendo (hid-nintendo) follow the positional spec (BTN_WEST = left, BTN_NORTH = top). */
        case BTN_X: return (kind == GP_KIND_XBOX) ? GP_BIT_X : GP_BIT_Y;
        case BTN_Y: return (kind == GP_KIND_XBOX) ? GP_BIT_Y : GP_BIT_X;
        case BTN_DPAD_UP: return GP_BIT_UP;
        case BTN_DPAD_DOWN: return GP_BIT_DOWN;
        case BTN_DPAD_LEFT: return GP_BIT_LEFT;
        case BTN_DPAD_RIGHT: return GP_BIT_RIGHT;
        case BTN_TL: return GP_BIT_LB;
        case BTN_TR: return GP_BIT_RB;
        case BTN_TL2: return GP_BIT_LT;
        case BTN_TR2: return GP_BIT_RT;
        case BTN_START: return GP_BIT_MENU;
        case BTN_SELECT:
        case KEY_BACK: return GP_BIT_VIEW;
        case BTN_MODE:
        case KEY_HOMEPAGE: return GP_BIT_GUIDE;
        default: return 0u;
    }
}

static int axis_dir(int val, int mn, int mx) {
    int64_t span = (int64_t)mx - (int64_t)mn;
    if (span <= 0) return 0;
    int64_t mid = ((int64_t)mn + (int64_t)mx) / 2;
    int64_t half = span / 2;
    int64_t d = (int64_t)val - mid;
    int64_t dead = (half * 55) / 100;
    if (d < -dead) return -1;
    if (d > dead) return 1;
    return 0;
}

static int trigger_next(int prev, int val, int mn, int mx) {
    int64_t span = (int64_t)mx - (int64_t)mn;
    if (span <= 0) return 0;
    int64_t rel = (int64_t)val - (int64_t)mn;
    if (prev) return rel > (span * 20) / 100;
    return rel > (span * 35) / 100;
}

static void read_axis(int code, int *out) {
    struct input_absinfo ai;
    if (code >= 0 && ioctl(g_pad.fd, EVIOCGABS(code), &ai) == 0) *out = ai.value;
}

/* The kernel lost events: asks for the state of every button and axis that is in use. */
static void gp_resync(void) {
    unsigned long keys[NBITS(KEY_MAX)] = {0};
    if (ioctl(g_pad.fd, EVIOCGKEY(sizeof(keys)), keys) >= 0) {
        g_pad.btn_bits = 0;
        for (int code = 0; code < KEY_MAX; code++) {
            if (TEST_BIT(code, keys)) g_pad.btn_bits |= map_key((uint16_t)code, g_pad.kind);
        }
    }
    read_axis(ABS_HAT0X, &g_pad.hat_x);
    read_axis(ABS_HAT0Y, &g_pad.hat_y);
    read_axis(ABS_X, &g_pad.lx);
    read_axis(ABS_Y, &g_pad.ly);
    read_axis(g_pad.lt_code, &g_pad.lt);
    read_axis(g_pad.rt_code, &g_pad.rt);
}

int32_t gnos_gamepad_poll(uint32_t *buttons, int32_t *kind, int32_t *battery, int32_t *wired,
                          uint8_t *name_out, size_t name_cap) {
    int64_t t = now_ms();
    if (g_pad.fd < 0) {
        if (t - g_pad.last_scan_ms >= 900 || g_pad.last_scan_ms == 0) {
            g_pad.last_scan_ms = t;
            gp_scan();
        }
    }
    if (g_pad.fd < 0) {
        *buttons = 0;
        *kind = GP_KIND_NONE;
        *battery = -1;
        *wired = 0;
        return -1;
    }

    struct input_event ev;
    for (;;) {
        ssize_t n = read(g_pad.fd, &ev, sizeof(ev));
        if (n == (ssize_t)sizeof(ev)) {
            /* After SYN_DROPPED, the events up to the next report are not complete. */
            if (ev.type == EV_SYN && ev.code == SYN_DROPPED) g_pad.dropped = 1;
            if (g_pad.dropped) {
                if (ev.type == EV_SYN && ev.code == SYN_REPORT) {
                    g_pad.dropped = 0;
                    gp_resync();
                }
                continue;
            }
            if (ev.type == EV_KEY) {
                uint32_t bit = map_key(ev.code, g_pad.kind);
                if (bit != 0u) {
                    if (ev.value != 0) g_pad.btn_bits |= bit;
                    else g_pad.btn_bits &= ~bit;
                }
            } else if (ev.type == EV_ABS) {
                if (ev.code == ABS_HAT0X) g_pad.hat_x = ev.value;
                else if (ev.code == ABS_HAT0Y) g_pad.hat_y = ev.value;
                else if (ev.code == ABS_X) g_pad.lx = ev.value;
                else if (ev.code == ABS_Y) g_pad.ly = ev.value;
                else if (g_pad.lt_code >= 0 && ev.code == (uint16_t)g_pad.lt_code) g_pad.lt = ev.value;
                else if (g_pad.rt_code >= 0 && ev.code == (uint16_t)g_pad.rt_code) g_pad.rt = ev.value;
            }
            continue;
        }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) break;
        /* Device disconnected (ENODEV) or unreadable. */
        gp_close();
        *buttons = 0;
        *kind = GP_KIND_NONE;
        *battery = -1;
        *wired = 0;
        return -1;
    }

    if (t - g_pad.last_batt_ms >= 15000) {
        g_pad.last_batt_ms = t;
        refresh_battery();
    }

    uint32_t mask = g_pad.btn_bits;
    int sx = axis_dir(g_pad.lx, g_pad.lx_min, g_pad.lx_max);
    int sy = axis_dir(g_pad.ly, g_pad.ly_min, g_pad.ly_max);
    if (g_pad.hat_x < 0 || sx < 0) mask |= GP_BIT_LEFT;
    if (g_pad.hat_x > 0 || sx > 0) mask |= GP_BIT_RIGHT;
    if (g_pad.hat_y < 0 || sy < 0) mask |= GP_BIT_UP;
    if (g_pad.hat_y > 0 || sy > 0) mask |= GP_BIT_DOWN;
    if (g_pad.lt_code >= 0) {
        g_pad.lt_down = trigger_next(g_pad.lt_down, g_pad.lt, g_pad.lt_min, g_pad.lt_max);
        if (g_pad.lt_down) mask |= GP_BIT_LT;
    }
    if (g_pad.rt_code >= 0) {
        g_pad.rt_down = trigger_next(g_pad.rt_down, g_pad.rt, g_pad.rt_min, g_pad.rt_max);
        if (g_pad.rt_down) mask |= GP_BIT_RT;
    }

    *buttons = mask;
    *kind = g_pad.kind;
    *battery = g_pad.battery;
    *wired = g_pad.wired;
    size_t len = strlen(g_pad.name);
    if (len > name_cap) len = name_cap;
    if (len > 0 && name_out != NULL) memcpy(name_out, g_pad.name, len);
    return (int32_t)len;
}

int32_t gnos_gamepad_rumble(uint32_t strength_pct, uint32_t ms) {
    if (g_pad.fd < 0 || !g_pad.has_ff) return GNOS_ERR_UNSUPPORTED;
    if (strength_pct > 100u) strength_pct = 100u;
    if (ms > 500u) ms = 500u;
    uint16_t mag = (uint16_t)((strength_pct * 65535u) / 100u);
    struct ff_effect eff;
    memset(&eff, 0, sizeof(eff));
    eff.type = FF_RUMBLE;
    eff.id = (int16_t)g_pad.ff_id;
    eff.u.rumble.strong_magnitude = mag;
    eff.u.rumble.weak_magnitude = mag;
    eff.replay.length = (uint16_t)ms;
    eff.replay.delay = 0;
    if (ioctl(g_pad.fd, EVIOCSFF, &eff) < 0) return GNOS_ERR_FAILED;
    g_pad.ff_id = eff.id;
    struct input_event play;
    memset(&play, 0, sizeof(play));
    play.type = EV_FF;
    play.code = (uint16_t)eff.id;
    play.value = 1;
    if (write(g_pad.fd, &play, sizeof(play)) < 0) return GNOS_ERR_FAILED;
    return GNOS_OK;
}

/* Extracts monitor display name from EDID descriptor 0xFC if present. */
static void edid_monitor_name(const char *edid_path, char *out, size_t cap) {
    out[0] = 0;
    int fd = open(edid_path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return;
    uint8_t buf[256];
    ssize_t n = read(fd, buf, sizeof(buf));
    close(fd);
    if (n < 128) return;
    for (int off = 54; off <= 108; off += 18) {
        if (buf[off] == 0 && buf[off + 1] == 0 && buf[off + 2] == 0 && buf[off + 3] == 0xFC) {
            size_t j = 0;
            for (int k = 5; k < 18 && j + 1 < cap; k++) {
                uint8_t c = buf[off + k];
                if (c == '\n' || c == 0) break;
                if (c >= 32 && c < 127) out[j++] = (char)c;
            }
            while (j > 0 && out[j - 1] == ' ') j--;
            out[j] = 0;
            return;
        }
    }
}

/* Lists connected displays from DRM sysfs as `id\tname\tw\th\tx\ty\tprimary\n`. The id has the card,
 * because two cards can have a connector of the same name. The size is the one that the display
 * prefers. sysfs does not say which display is the primary one, so none is. */
uint64_t gnos_displays(uint8_t *out, size_t cap) {
    if (out == NULL || cap == 0) return 0;
    DIR *dir = opendir("/sys/class/drm");
    if (dir == NULL) return 0;
    size_t pos = 0;
    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL) {
        if (strncmp(ent->d_name, "card", 4) != 0) continue;
        const char *dash = strchr(ent->d_name, '-');
        if (dash == NULL || dash[1] == 0) continue;
        char status_path[320];
        snprintf(status_path, sizeof(status_path), "/sys/class/drm/%s/status", ent->d_name);
        int fd = open(status_path, O_RDONLY | O_CLOEXEC);
        if (fd < 0) continue;
        char st[32];
        ssize_t sn = read(fd, st, sizeof(st) - 1);
        close(fd);
        if (sn <= 0) continue;
        st[sn] = 0;
        if (strncmp(st, "connected", 9) != 0) continue;

        char modes_path[320];
        snprintf(modes_path, sizeof(modes_path), "/sys/class/drm/%s/modes", ent->d_name);
        fd = open(modes_path, O_RDONLY | O_CLOEXEC);
        int w = 1920, h = 1080;
        if (fd >= 0) {
            char mb[64];
            ssize_t mn = read(fd, mb, sizeof(mb) - 1);
            close(fd);
            if (mn > 0) {
                mb[mn] = 0;
                int pw = 0, ph = 0;
                if (sscanf(mb, "%dx%d", &pw, &ph) == 2 && pw > 0 && ph > 0) {
                    w = pw;
                    h = ph;
                }
            }
        }

        char edid_path[320];
        snprintf(edid_path, sizeof(edid_path), "/sys/class/drm/%s/edid", ent->d_name);
        char friendly[64];
        edid_monitor_name(edid_path, friendly, sizeof(friendly));
        const char *label = friendly[0] != 0 ? friendly : dash + 1;
        char line[256];
        int ln = snprintf(line, sizeof(line), "%s\t%s\t%d\t%d\t0\t0\t0\n", ent->d_name, label, w, h);
        if (ln > 0 && ln < (int)sizeof(line) && pos + (size_t)ln <= cap) {
            memcpy(out + pos, line, (size_t)ln);
            pos += (size_t)ln;
        }
    }
    closedir(dir);
    return (uint64_t)pos;
}

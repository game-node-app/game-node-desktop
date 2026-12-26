/* Linux shim: process-level calls that portable Blood and `std` cannot make. */
#include "gnos.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sys/utsname.h>

/* Copies `len` bytes of `text` into `out` as a NUL-terminated string. A text longer than the
 * buffer, or one holding a NUL, is refused so a caller never silently loses bytes. */
static int copy_path(const uint8_t *text, size_t len, char out[GNOS_PATH_MAX]) {
    if (len == 0 || len >= GNOS_PATH_MAX) {
        return GNOS_ERR_FAILED;
    }
    if (memchr(text, 0, len) != NULL) {
        return GNOS_ERR_FAILED;
    }
    memcpy(out, text, len);
    out[len] = 0;
    return GNOS_OK;
}

int32_t gnos_abi_version(void) { return 1; }

/* Runs `xdg-open` with `target`. When `wait` is set, starts it in its own session with null stdio
 * and waits up to 5 seconds so a missing handler reports NoHandler while a newly-started store
 * launcher never blocks the caller indefinitely. */
int32_t gnos_open(const uint8_t *target, size_t len, int32_t wait) {
    char path[GNOS_PATH_MAX];
    if (copy_path(target, len, path) != GNOS_OK) {
        return GNOS_ERR_FAILED;
    }
    pid_t pid = fork();
    if (pid < 0) {
        return GNOS_ERR_FAILED;
    }
    if (pid == 0) {
        setsid();
        if (!wait) {
            pid_t grand = fork();
            if (grand < 0) _exit(127);
            if (grand > 0) _exit(0);
        }
        int devnull = open("/dev/null", O_RDWR);
        if (devnull >= 0) {
            dup2(devnull, 0);
            dup2(devnull, 1);
            dup2(devnull, 2);
            if (devnull > 2) {
                close(devnull);
            }
        }
        execlp("xdg-open", "xdg-open", path, (char *)NULL);
        _exit(127);
    }
    if (!wait) {
        int ignored = 0;
        while (waitpid(pid, &ignored, 0) < 0 && errno == EINTR) {}
        return GNOS_OK;
    }
    int status = 0;
    for (int i = 0; i < 500; i++) {
        pid_t got = waitpid(pid, &status, WNOHANG);
        if (got == pid) {
            if (WIFEXITED(status)) {
                int code = WEXITSTATUS(status);
                if (code == 127) {
                    return GNOS_ERR_NO_HANDLER;
                }
                if (code != 0) {
                    return GNOS_ERR_FAILED;
                }
                return GNOS_OK;
            }
            return GNOS_ERR_FAILED;
        }
        if (got < 0) {
            if (errno == EINTR) {
                continue;
            }
            return GNOS_ERR_FAILED;
        }
        usleep(10000);
    }
    /* Still running after 5 s: the handler launched a foreground client (e.g. an AppImage). */
    return GNOS_OK;
}

int32_t gnos_chmod(const uint8_t *path, size_t len, uint32_t mode) {
    char text[GNOS_PATH_MAX];
    if (copy_path(path, len, text) != GNOS_OK) {
        return GNOS_ERR_FAILED;
    }
    return chmod(text, (mode_t)mode) == 0 ? GNOS_OK : GNOS_ERR_FAILED;
}

void gnos_extract_images(void) { (void)setenv("APPIMAGE_EXTRACT_AND_RUN", "1", 1); }

void gnos_unset(const uint8_t *name, size_t len) {
    char text[GNOS_PATH_MAX];
    if (copy_path(name, len, text) == GNOS_OK) {
        (void)unsetenv(text);
    }
}

uint64_t gnos_uid(void) { return (uint64_t)getuid(); }

uint32_t gnos_fixed_drives(void) { return 0; }

/* Free bytes available to the current user on the volume that holds `path`. */
uint64_t gnos_free_space(const uint8_t *path, size_t len) {
    char text[GNOS_PATH_MAX];
    if (copy_path(path, len, text) != GNOS_OK) {
        return 0;
    }
    struct statvfs stats;
    if (statvfs(text, &stats) != 0) {
        return 0;
    }
    return (uint64_t)stats.f_bavail * (uint64_t)stats.f_frsize;
}

/* Total and free bytes of the volume that holds `path`, or zero when unavailable. */
int32_t gnos_capacity_and_free(const uint8_t *path, size_t len, uint64_t *total,
                                     uint64_t *free_bytes) {
    char text[GNOS_PATH_MAX];
    if (copy_path(path, len, text) != GNOS_OK) {
        return GNOS_ERR_FAILED;
    }
    struct statvfs stats;
    if (statvfs(text, &stats) != 0) {
        return GNOS_ERR_FAILED;
    }
    *total = (uint64_t)stats.f_blocks * (uint64_t)stats.f_frsize;
    *free_bytes = (uint64_t)stats.f_bavail * (uint64_t)stats.f_frsize;
    return GNOS_OK;
}

/* Writes the machine architecture into `out`, answering its length or 0. */
uint64_t gnos_arch(uint8_t *out, size_t cap) {
    struct utsname info;
    if (uname(&info) != 0) {
        return 0;
    }
    size_t len = strlen(info.machine);
    if (len > cap) {
        return 0;
    }
    memcpy(out, info.machine, len);
    return (uint64_t)len;
}

/* Reads a file, asking the kernel for at most GNOS_METADATA_LIMIT bytes. */
int64_t gnos_read_bounded(const uint8_t *path, size_t len, uint8_t *out, size_t cap) {
    char text[GNOS_PATH_MAX];
    if (copy_path(path, len, text) != GNOS_OK || cap > GNOS_METADATA_LIMIT) {
        return -1;
    }
    int fd = open(text, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0) {
        return -1;
    }
    size_t done = 0;
    while (done < cap) {
        ssize_t got = read(fd, out + done, cap - done);
        if (got < 0) {
            if (errno == EINTR) {
                continue;
            }
            close(fd);
            return -1;
        }
        if (got == 0) {
            break;
        }
        done += (size_t)got;
    }
    close(fd);
    return (int64_t)done;
}

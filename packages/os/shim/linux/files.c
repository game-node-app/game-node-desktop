/* Linux: what a game folder holds and watched-folder change notices. A program is a file somebody may run. */
#include "../work.h"

#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/eventfd.h>
#include <sys/inotify.h>
#include <sys/stat.h>
#include <unistd.h>

static int add_file(GnosBuffer *out, const char *path) {
    char full[PATH_MAX], numbers[160];
    struct stat s;
    if (realpath(path, full) == NULL || stat(full, &s) != 0 || !S_ISREG(s.st_mode)) return 0;
    if (strpbrk(full, "\x1e\x1f") != NULL) return 0;
    gnos_buffer_text(out, full);
    snprintf(numbers, sizeof numbers, "\x1flinux:%llu:%llu\x1f%llu\x1f%lld\x1f%d\x1f\x1f\x1f", (unsigned long long)s.st_dev,
             (unsigned long long)s.st_ino, (unsigned long long)s.st_size, (long long)s.st_mtime, (s.st_mode & 0111) != 0);
    gnos_buffer_text(out, numbers);
    return 1;
}

int32_t gnos_inspect(const char *path, GnosBuffer *out) { return add_file(out, path) ? GNOS_OK : GNOS_ERR_NOT_FOUND; }

int32_t gnos_folder(const char *path, GnosBuffer *out) {
    char full[PATH_MAX];
    struct stat s;
    if (realpath(path, full) == NULL || stat(full, &s) != 0 || !S_ISDIR(s.st_mode)) return GNOS_ERR_NOT_FOUND;
    gnos_buffer_text(out, full);
    return GNOS_OK;
}

typedef struct { int seen, cut; } Walk;

static void walk(GnosBuffer *out, const char *dir, int depth, Walk *w) {
    DIR *d = opendir(dir);
    if (d == NULL) {
        w->cut = 1;
        return;
    }
    for (struct dirent *e; (e = readdir(d)) != NULL;) {
        char path[PATH_MAX];
        struct stat s;
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        if (++w->seen > 10000) { w->cut = 1; break; }
        if ((size_t)snprintf(path, sizeof path, "%s/%s", dir, e->d_name) >= sizeof path || lstat(path, &s) != 0) continue;
        if (S_ISDIR(s.st_mode)) {
            if (depth < 8) walk(out, path, depth + 1, w); else w->cut = 1;
        } else if (S_ISREG(s.st_mode) && (s.st_mode & 0111) != 0) {
            size_t before = out->len;
            gnos_buffer_add(out, "\x1e", 1);
            if (!add_file(out, path)) out->len = before;
        }
    }
    closedir(d);
}

int32_t gnos_programs(const char *folder, GnosBuffer *out) {
    Walk w = {0};
    gnos_buffer_add(out, "0", 1);
    walk(out, folder, 0, &w);
    if (w.cut) out->data[0] = '1';
    return GNOS_OK;
}

/* --- watched folder change notices (inotify) ------------------------------------------------- */

static pthread_mutex_t folders_lock = PTHREAD_MUTEX_INITIALIZER;
static int folders_stop = -1;

typedef struct {
    int ifd;
    int stop;
} Folders;

static void add_watch_tree(int ifd, const char *dir, int depth, int *watches) {
    if (*watches >= 256) return;
    int wd = inotify_add_watch(ifd, dir, IN_CREATE | IN_DELETE | IN_MOVED_FROM | IN_MOVED_TO | IN_CLOSE_WRITE | IN_DELETE_SELF | IN_MOVE_SELF);
    if (wd < 0) return;
    (*watches)++;
    if (depth >= 2) return;
    DIR *d = opendir(dir);
    if (d == NULL) return;
    for (struct dirent *e; (e = readdir(d)) != NULL && *watches < 256;) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        char path[PATH_MAX];
        struct stat s;
        if ((size_t)snprintf(path, sizeof path, "%s/%s", dir, e->d_name) >= sizeof path || lstat(path, &s) != 0) continue;
        if (S_ISDIR(s.st_mode)) add_watch_tree(ifd, path, depth + 1, watches);
    }
    closedir(d);
}

static void run_folders(void *data) {
    Folders *f = data;
    struct pollfd pfds[2] = {
        {.fd = f->stop, .events = POLLIN},
        {.fd = f->ifd, .events = POLLIN},
    };
    char buf[4096] __attribute__((aligned(__alignof__(struct inotify_event))));
    for (;;) {
        int ready = poll(pfds, 2, -1);
        if (ready < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if (pfds[0].revents & (POLLIN | POLLERR | POLLHUP)) break;
        if (pfds[1].revents & POLLIN) {
            while (read(f->ifd, buf, sizeof buf) > 0) {}
            gnos_event_push("folders changed", 15);
            /* A busy folder tells at most once a second. */
            struct pollfd wait_stop = {.fd = f->stop, .events = POLLIN};
            if (poll(&wait_stop, 1, 1000) > 0) break;
        }
    }
    close(f->ifd);
    close(f->stop);
    free(f);
}

/* Watches these folders, a NUL-ended list, in place of the earlier ones. */
void gnos_folders(const uint8_t *list, size_t len) {
    pthread_mutex_lock(&folders_lock);
    if (folders_stop >= 0) {
        uint64_t one = 1;
        (void)write(folders_stop, &one, sizeof one);
        close(folders_stop);
        folders_stop = -1;
    }
    if (len > 0) {
        int ifd = inotify_init1(IN_CLOEXEC | IN_NONBLOCK);
        int stop = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
        int watches = 0;
        if (ifd >= 0 && stop >= 0) {
            for (size_t at = 0; at < len && watches < 256; at += strlen((const char *)list + at) + 1) {
                const char *path = (const char *)list + at;
                if (path[0] != 0) add_watch_tree(ifd, path, 0, &watches);
            }
        }
        int dup_stop = watches > 0 ? dup(stop) : -1;
        Folders *f = dup_stop >= 0 ? calloc(1, sizeof *f) : NULL;
        if (f != NULL) {
            f->ifd = ifd;
            f->stop = stop;
            if (gnos_thread(run_folders, f)) {
                folders_stop = dup_stop;
            } else {
                close(dup_stop);
                close(ifd);
                close(stop);
                free(f);
            }
        } else {
            if (dup_stop >= 0) close(dup_stop);
            if (ifd >= 0) close(ifd);
            if (stop >= 0) close(stop);
        }
    }
    pthread_mutex_unlock(&folders_lock);
}

/* Linux: what a game folder holds. A program is a file somebody may run. */
#include "../work.h"

#include <dirent.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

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

/* Watched folders exist only on Windows; see docs/drm-free-games.md. */
void gnos_folders(const uint8_t *list, size_t len) { (void)list, (void)len; }

/* Opens a file, finds its format by its first bytes, and reads bytes at any place. */
#include "image.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#define seek_to _fseeki64
#define tell_at _ftelli64
#define same_text _stricmp
#define same_start _strnicmp
#else
#include <fcntl.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#define seek_to fseeko
#define tell_at ftello
#define same_text strcasecmp
#define same_start strncasecmp
#endif

int image_damaged = 0;
uint32_t image_console = 0;
const char *image_extensions = "";

#ifdef _WIN32
static wchar_t *utf8_to_wide(const char *path) {
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, NULL, 0);
    if (n <= 0) return NULL;
    wchar_t *at = calloc((size_t)n + 1, sizeof(wchar_t));
    if (at == NULL) return NULL;
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, at, n) <= 0) {
        free(at);
        return NULL;
    }
    return at;
}
#endif

static FILE *open_file(const char *path) {
#ifdef _WIN32
    wchar_t *at = utf8_to_wide(path);
    if (at == NULL) return NULL;
    HANDLE h = CreateFileW(at, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    free(at);
    if (h == INVALID_HANDLE_VALUE) return NULL;
    BY_HANDLE_FILE_INFORMATION info;
    if (GetFileType(h) != FILE_TYPE_DISK || !GetFileInformationByHandle(h, &info) || (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
        CloseHandle(h);
        return NULL;
    }
    CloseHandle(h);
    at = utf8_to_wide(path);
    if (at == NULL) return NULL;
    FILE *file = _wfopen(at, L"rb");
    free(at);
    return file;
#else
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return NULL;
    struct stat st;
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) {
        close(fd);
        return NULL;
    }
    FILE *file = fdopen(fd, "rb");
    if (file == NULL) close(fd);
    return file;
#endif
}

/* Resolves a relative entry from a manifest (.m3u, .cue, .gdi) strictly inside the manifest's directory.
 * Rejects absolute paths, drive letters, UNC paths, `..`, symlinks, and non-regular files. */
char *image_beside(const char *manifest_path, const char *entry, size_t entry_len) {
    if (manifest_path == NULL || entry == NULL || entry_len == 0 || entry_len >= 4096) return NULL;
    if (entry[0] == '/' || entry[0] == '\\') return NULL;
    for (size_t k = 0; k < entry_len; k++) {
        unsigned char c = (unsigned char)entry[k];
        if (c < 32 || c == ':') return NULL;
    }
    /* Normalize separators and validate every path segment before touching the filesystem. */
    char rel[4096];
    memcpy(rel, entry, entry_len);
    rel[entry_len] = 0;
    for (size_t k = 0; k < entry_len; k++) {
        if (rel[k] == '\\') rel[k] = '/';
    }
    size_t seg_count = 0;
    const char *segs[128];
    size_t seg_lens[128];
    for (size_t at = 0; at < entry_len;) {
        size_t start = at;
        while (at < entry_len && rel[at] != '/') at++;
        size_t slen = at - start;
        if (slen == 0 || (slen == 1 && rel[start] == '.') || (slen == 2 && rel[start] == '.' && rel[start + 1] == '.')) return NULL;
        if (seg_count >= 128) return NULL;
        segs[seg_count] = rel + start;
        seg_lens[seg_count] = slen;
        seg_count++;
        if (at < entry_len && rel[at] == '/') {
            at++;
            if (at == entry_len) return NULL; /* trailing slash */
        }
    }
    if (seg_count == 0) return NULL;

    size_t folder = 0;
    for (size_t k = 0; manifest_path[k]; k++) {
        if (manifest_path[k] == '/' || manifest_path[k] == '\\') folder = k + 1;
    }

#ifdef _WIN32
    char *dir = folder > 0 ? malloc(folder + 1) : strdup(".");
    if (dir == NULL) return NULL;
    if (folder > 0) {
        memcpy(dir, manifest_path, folder);
        dir[folder] = 0;
    }
    char *out = malloc(folder + entry_len + 1);
    if (out == NULL) { free(dir); return NULL; }
    memcpy(out, manifest_path, folder);
    size_t pos = folder;
    int ok = 1;
    for (size_t s = 0; s < seg_count && ok; s++) {
        if (s > 0) out[pos++] = '\\';
        memcpy(out + pos, segs[s], seg_lens[s]);
        pos += seg_lens[s];
        out[pos] = 0;
        wchar_t *wcur = utf8_to_wide(out);
        DWORD attrs = wcur != NULL ? GetFileAttributesW(wcur) : INVALID_FILE_ATTRIBUTES;
        free(wcur);
        if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & FILE_ATTRIBUTE_REPARSE_POINT)) ok = 0;
        else if (s + 1 < seg_count && !(attrs & FILE_ATTRIBUTE_DIRECTORY)) ok = 0;
        else if (s + 1 == seg_count && (attrs & FILE_ATTRIBUTE_DIRECTORY)) ok = 0;
    }
    if (ok) {
        wchar_t *wdir = utf8_to_wide(dir);
        wchar_t *wfile = utf8_to_wide(out);
        HANDLE hd = wdir != NULL ? CreateFileW(wdir, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL) : INVALID_HANDLE_VALUE;
        HANDLE hf = wfile != NULL ? CreateFileW(wfile, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, NULL) : INVALID_HANDLE_VALUE;
        free(wdir);
        free(wfile);
        if (hd == INVALID_HANDLE_VALUE || hf == INVALID_HANDLE_VALUE || GetFileType(hf) != FILE_TYPE_DISK) {
            ok = 0;
        } else {
            wchar_t *dpath = calloc(32768, sizeof(wchar_t));
            wchar_t *fpath = calloc(32768, sizeof(wchar_t));
            DWORD dn = dpath != NULL ? GetFinalPathNameByHandleW(hd, dpath, 32767, FILE_NAME_NORMALIZED | VOLUME_NAME_DOS) : 0;
            DWORD fn = fpath != NULL ? GetFinalPathNameByHandleW(hf, fpath, 32767, FILE_NAME_NORMALIZED | VOLUME_NAME_DOS) : 0;
            if (dn == 0 || fn == 0 || dn >= 32767 || fn >= 32767) {
                ok = 0;
            } else {
                while (dn > 0 && dpath[dn - 1] == L'\\') dpath[--dn] = 0;
                if (fn <= dn || _wcsnicmp(fpath, dpath, dn) != 0 || fpath[dn] != L'\\') ok = 0;
            }
            free(dpath);
            free(fpath);
        }
        if (hd != INVALID_HANDLE_VALUE) CloseHandle(hd);
        if (hf != INVALID_HANDLE_VALUE) CloseHandle(hf);
    }
    free(dir);
    if (!ok) { free(out); return NULL; }
    return out;
#else
    char *dir = folder > 0 ? malloc(folder + 1) : strdup(".");
    if (dir == NULL) return NULL;
    if (folder > 0) {
        memcpy(dir, manifest_path, folder);
        dir[folder] = 0;
    }
    int cur_fd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    free(dir);
    if (cur_fd < 0) return NULL;
    int ok = 1;
    for (size_t s = 0; s < seg_count && ok; s++) {
        char part[4096];
        memcpy(part, segs[s], seg_lens[s]);
        part[seg_lens[s]] = 0;
        if (s + 1 < seg_count) {
            int next_fd = openat(cur_fd, part, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
            close(cur_fd);
            cur_fd = next_fd;
            if (cur_fd < 0) ok = 0;
        } else {
            struct stat st;
            if (fstatat(cur_fd, part, &st, AT_SYMLINK_NOFOLLOW) != 0 || !S_ISREG(st.st_mode)) ok = 0;
            close(cur_fd);
            cur_fd = -1;
        }
    }
    if (cur_fd >= 0) close(cur_fd);
    if (!ok) return NULL;
    char *out = malloc(folder + entry_len + 1);
    if (out == NULL) return NULL;
    memcpy(out, manifest_path, folder);
    memcpy(out + folder, rel, entry_len + 1);
    return out;
#endif
}

int has_extension(const char *path, const char *extension) {
    size_t n = strlen(path), k = strlen(extension);
    return n > k && path[n - k - 1] == '.' && same_text(path + n - k, extension) == 0;
}

int extension_in(const char *name, const char *list) {
    const char *dot = strrchr(name, '.');
    if (dot == NULL) return 0;
    size_t len = strlen(++dot);
    while (*list) {
        size_t n = strcspn(list, "|");
        if (n == len && n > 0 && same_start(list, dot, n) == 0) return 1;
        list += n;
        if (*list == '|') list++;
    }
    return 0;
}

void *image_make(size_t size, Image *from) {
    Image *image = calloc(1, size);
    if (image == NULL) { image_close(from); return NULL; }
    image->from = from;
    image->held_index = NO_BLOCK;
    return image;
}

void image_close(Image *image) {
    if (image == NULL) return;
    if (image->close != NULL) image->close(image);
    image_close(image->from);
    free(image->held);
    free(image);
}

Image *image_refuse(void *image) {
    image_close(image);
    return NULL;
}

static int read_blocks(Image *image, uint64_t at, uint8_t *to, size_t count) {
    if (image->held == NULL && (image->held = malloc(image->block)) == NULL) return 0;
    while (count > 0) {
        uint64_t index = at / image->block;
        size_t skip = (size_t)(at % image->block), n = image->block - skip;
        if (n > count) n = count;
        if (index != image->held_index) {
            image->held_index = NO_BLOCK;
            if (!image->load(image, index, image->held)) return 0;
            image->held_index = index;
        }
        memcpy(to, image->held + skip, n);
        at += n; to += n; count -= n;
    }
    return 1;
}

size_t image_read(Image *image, uint64_t at, void *to, size_t count) {
    if (at >= image->size) return 0;
    if (count > image->size - at) count = (size_t)(image->size - at);
    if (image->load != NULL ? read_blocks(image, at, to, count) : image->read(image, at, to, count)) return count;
    image_damaged = 1;
    return 0;
}

int image_exact(Image *image, uint64_t at, void *to, size_t count) { return image_read(image, at, to, count) == count; }

/* ---- The file as it is ---- */

/* `.wbfs` files may go on in `.wbf1`, `.wbf2` and so on. */
#define MAX_PARTS 10
typedef struct {
    Image base;
    int count;
    struct { FILE *file; uint64_t start, size, at; } parts[MAX_PARTS];
} Raw;

static int raw_read(Image *image, uint64_t at, uint8_t *to, size_t count) {
    Raw *raw = (Raw *)image;
    for (int k = 0; k < raw->count && count > 0; k++) {
        uint64_t start = raw->parts[k].start, size = raw->parts[k].size;
        if (at < start || at >= start + size) continue;
        size_t n = count;
        if (n > start + size - at) n = (size_t)(start + size - at);
        if (raw->parts[k].at != at - start && seek_to(raw->parts[k].file, (int64_t)(at - start), SEEK_SET) != 0) return 0;
        raw->parts[k].at = NO_BLOCK;
        if (fread(to, 1, n, raw->parts[k].file) != n) return 0;
        raw->parts[k].at = at - start + n;
        at += n; to += n; count -= n;
    }
    return count == 0;
}

static void raw_close(Image *image) {
    Raw *raw = (Raw *)image;
    for (int k = 0; k < raw->count; k++) fclose(raw->parts[k].file);
}

static int raw_add(Raw *raw, const char *path) {
    FILE *file = open_file(path);
    if (file == NULL) return 0;
    int64_t size = seek_to(file, 0, SEEK_END) == 0 ? (int64_t)tell_at(file) : -1;
    if (size < 0 || (uint64_t)size > IMAGE_LIMIT) { fclose(file); return 0; }
    raw->parts[raw->count].file = file;
    raw->parts[raw->count].start = raw->base.size;
    raw->parts[raw->count].size = (uint64_t)size;
    raw->parts[raw->count].at = NO_BLOCK;
    raw->base.size += (uint64_t)size;
    raw->count++;
    return 1;
}

Image *image_raw(const char *path) {
    Raw *raw = image_make(sizeof *raw, NULL);
    if (raw == NULL) return NULL;
    raw->base.read = raw_read;
    raw->base.close = raw_close;
    if (!raw_add(raw, path)) return image_refuse(raw);
    if (has_extension(path, "wbfs")) {
        size_t n = strlen(path);
        char *next = malloc(n + 1);
        if (next == NULL) return image_refuse(raw);
        memcpy(next, path, n + 1);
        for (char k = '1'; k <= '9'; k++) { next[n - 1] = k; if (!raw_add(raw, next)) break; }
        free(next);
    }
    return &raw->base;
}

typedef struct { Image base; uint8_t *data; } Memory;
static int memory_read(Image *image, uint64_t at, uint8_t *to, size_t count) { memcpy(to, ((Memory *)image)->data + at, count); return 1; }
static void memory_close(Image *image) { free(((Memory *)image)->data); }

Image *image_memory(uint8_t *data, uint64_t size) {
    Memory *memory = image_make(sizeof *memory, NULL);
    if (memory == NULL) { free(data); return NULL; }
    memory->base.size = size;
    memory->base.read = memory_read;
    memory->base.close = memory_close;
    memory->data = data;
    return &memory->base;
}

/* ---- Which reader ---- */

Image *image_open(const char *path) {
    Image *raw = image_raw(path);
    if (raw == NULL) return NULL;
    uint8_t head[8] = {0};
    int archive = has_extension(path, "zip") || has_extension(path, "7z");
    if (raw->size < sizeof head || !image_exact(raw, 0, head, sizeof head)) {
        if (!archive) return raw;
        image_damaged = 1;
        image_close(raw);
        return NULL;
    }
    int nintendo = image_console == CONSOLE_GAMECUBE || image_console == CONSOLE_WII;
    Image *image = raw;
    /* A cartridge can start with any bytes, so an archive must also have the name of one. */
    if (has_extension(path, "zip")) image = open_zip(raw);
    else if (has_extension(path, "7z")) image = open_7z(raw);
    else if (memcmp(head, "MComprHD", 8) == 0) image = open_chd(raw);
    else if (nintendo && memcmp(head, "CISO", 4) == 0) image = open_ciso(raw);
    else if (nintendo && memcmp(head, "\x01\xc0\x0b\xb1", 4) == 0) image = open_gcz(raw);
    else if (nintendo && memcmp(head, "WBFS", 4) == 0) image = open_wbfs(raw);
    else if (nintendo && (memcmp(head, "WIA\1", 4) == 0 || memcmp(head, "RVZ\1", 4) == 0)) image = open_wia(raw);
    else if (memcmp(head, "CISO", 4) == 0 || memcmp(head, "ZISO", 4) == 0) image = open_cso(raw);
    else if (memcmp(head, "ECM\0", 4) == 0) image = open_ecm(raw);
    else if (has_extension(path, "gz") && memcmp(head, "\x1f\x8b\x08", 3) == 0) image = open_gz(raw);
    /* The hash of a PSP game in a `.pbp` is that of the whole file. */
    else if (image_console != CONSOLE_PSP && memcmp(head, "\0PBP", 4) == 0) image = open_pbp(raw);
    if (image == NULL || image->size > IMAGE_LIMIT) { image_damaged = 1; image_close(image); return NULL; }
    return image;
}

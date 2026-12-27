/* Opens .7z packages with the decoder of the LZMA SDK (`lzma/`, public domain). The package is
 * untrusted: every name is checked, links are refused, memory and solid-block decompression are
 * bounded, and extracted files never follow symlinks or overwrite existing targets. */
#include "lzma/Precomp.h"

#include "lzma/7z.h"
#include "lzma/7zAlloc.h"
#include "lzma/7zCrc.h"
#include "work.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#define NAME_ROOM 4096
#define MAX_FILES 65536u
#define UNIT_LIMIT (512u << 20)
#define HEADER_MEM_LIMIT (64u << 20)
#define TEMP_MEM_LIMIT (128u << 20)
#define ALLOC_HDR 16u

typedef struct {
    ISzAlloc vt;
    size_t used;
    size_t limit;
} BoundedAlloc;

static void *bounded_alloc(ISzAllocPtr p, size_t size) {
    BoundedAlloc *a = (BoundedAlloc *)p;
    if (size == 0) return NULL;
    if (size > a->limit || a->used > a->limit - size || size > SIZE_MAX - ALLOC_HDR) return NULL;
    uint8_t *raw = malloc(size + ALLOC_HDR);
    if (raw == NULL) return NULL;
    memcpy(raw, &size, sizeof size);
    a->used += size;
    return raw + ALLOC_HDR;
}

static void bounded_free(ISzAllocPtr p, void *address) {
    if (address == NULL) return;
    BoundedAlloc *a = (BoundedAlloc *)p;
    uint8_t *raw = (uint8_t *)address - ALLOC_HDR;
    size_t size = 0;
    memcpy(&size, raw, sizeof size);
    a->used = a->used >= size ? a->used - size : 0;
    free(raw);
}

#ifdef _WIN32
static wchar_t *wide(const char *text) {
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, NULL, 0);
    if (n <= 0) return NULL;
    wchar_t *out = calloc((size_t)n + 1, sizeof(wchar_t));
    if (out == NULL) return NULL;
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, out, n) <= 0) {
        free(out);
        return NULL;
    }
    return out;
}
static FILE *open_read_file(const char *path) {
    wchar_t *at = wide(path);
    FILE *file = at != NULL ? _wfopen(at, L"rb") : NULL;
    free(at);
    return file;
}
static int make_dir(const char *path) {
    wchar_t *at = wide(path);
    if (at == NULL) return 0;
    if (CreateDirectoryW(at, NULL)) {
        free(at);
        return 1;
    }
    int ok = 0;
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        DWORD attrs = GetFileAttributesW(at);
        ok = attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0 && (attrs & FILE_ATTRIBUTE_REPARSE_POINT) == 0;
    }
    free(at);
    return ok;
}
static int write_new_file(const char *path, const Byte *data, size_t len) {
    wchar_t *at = wide(path);
    if (at == NULL) return 0;
    HANDLE h = CreateFileW(at, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    free(at);
    if (h == INVALID_HANDLE_VALUE) return 0;
    int ok = 1;
    size_t off = 0;
    while (off < len) {
        DWORD chunk = (len - off) > 0x10000000u ? 0x10000000u : (DWORD)(len - off);
        DWORD wrote = 0;
        if (!WriteFile(h, data + off, chunk, &wrote, NULL) || wrote == 0) { ok = 0; break; }
        off += wrote;
    }
    if (!CloseHandle(h)) ok = 0;
    return ok;
}
#define seek_to _fseeki64
#define tell_at _ftelli64
#else
static FILE *open_read_file(const char *path) { return fopen(path, "rb"); }
static int make_dir(const char *path) {
    if (mkdir(path, 0755) == 0) return 1;
    if (errno != EEXIST) return 0;
    struct stat st;
    return lstat(path, &st) == 0 && S_ISDIR(st.st_mode);
}
static int write_new_file(const char *path, const Byte *data, size_t len) {
    int fd = open(path, O_CREAT | O_EXCL | O_WRONLY | O_NOFOLLOW | O_CLOEXEC, 0644);
    if (fd < 0) return 0;
    int ok = 1;
    size_t off = 0;
    while (off < len) {
        ssize_t n = write(fd, data + off, len - off);
        if (n < 0) {
            if (errno == EINTR) continue;
            ok = 0;
            break;
        }
        if (n == 0) { ok = 0; break; }
        off += (size_t)n;
    }
    if (close(fd) != 0) ok = 0;
    return ok;
}
#define seek_to fseeko
#define tell_at ftello
#endif

typedef struct {
    ISeekInStream vt;
    FILE *file;
} Source;

static SRes source_read(ISeekInStreamPtr p, void *to, size_t *size) {
    Source *s = Z7_CONTAINER_FROM_VTBL(p, Source, vt);
    if (*size > 0) *size = fread(to, 1, *size, s->file);
    return ferror(s->file) ? SZ_ERROR_READ : SZ_OK;
}

static SRes source_seek(ISeekInStreamPtr p, Int64 *at, ESzSeek from) {
    Source *s = Z7_CONTAINER_FROM_VTBL(p, Source, vt);
    if (seek_to(s->file, *at, from == SZ_SEEK_SET ? SEEK_SET : from == SZ_SEEK_CUR ? SEEK_CUR : SEEK_END) != 0) return SZ_ERROR_READ;
    *at = tell_at(s->file);
    return SZ_OK;
}

static int to_utf8(const UInt16 *from, size_t count, char *out) {
    size_t at = 0;
    for (size_t n = 0; n < count && from[n] != 0; n++) {
        uint32_t c = from[n];
        if (c >= 0xd800 && c < 0xdc00 && n + 1 < count && from[n + 1] >= 0xdc00 && from[n + 1] < 0xe000) c = 0x10000 + ((c - 0xd800) << 10) + (from[++n] - 0xdc00u);
        else if (c >= 0xd800 && c < 0xe000) return 0;
        if (at + 5 > NAME_ROOM) return 0;
        if (c < 0x80) out[at++] = (char)c;
        else if (c < 0x800) { out[at++] = (char)(0xc0 | c >> 6); out[at++] = (char)(0x80 | (c & 63)); }
        else if (c < 0x10000) { out[at++] = (char)(0xe0 | c >> 12); out[at++] = (char)(0x80 | (c >> 6 & 63)); out[at++] = (char)(0x80 | (c & 63)); }
        else { out[at++] = (char)(0xf0 | c >> 18); out[at++] = (char)(0x80 | (c >> 12 & 63)); out[at++] = (char)(0x80 | (c >> 6 & 63)); out[at++] = (char)(0x80 | (c & 63)); }
    }
    out[at] = 0;
    return 1;
}

/* Makes `name` a plain path below the target: 1 when good, 0 when it must be refused. */
static int clean_name(char *name) {
    for (char *c = name; *c; c++) {
        if (*c == '\\') *c = '/';
        if (*c == ':' || (unsigned char)*c < 32) return 0;
    }
    if (name[0] == '/') return 0;
    while (name[0] == '.' && name[1] == '/') memmove(name, name + 2, strlen(name + 2) + 1);
    if (strcmp(name, ".") == 0) name[0] = 0;
    size_t len = strlen(name);
    while (len > 0 && name[len - 1] == '/') name[--len] = 0;
    for (char *part = name; *part;) {
        size_t n = strcspn(part, "/");
        if (n == 0 || (n == 1 && part[0] == '.') || (n == 2 && part[0] == '.' && part[1] == '.')) return 0;
        part += n;
        if (*part == '/') part++;
    }
    return 1;
}

static int make_dirs(char *path, size_t root, int whole) {
    for (char *c = path + root + 1; *c; c++) {
        if (*c != '/') continue;
        *c = 0;
        int ok = make_dir(path);
        *c = '/';
        if (!ok) return 0;
    }
    return !whole || make_dir(path);
}

static const char *walk(CSzArEx *db, ILookInStreamPtr look, const char *dest, uint64_t limit, GnosBuffer *out, BoundedAlloc *heap, BoundedAlloc *temp) {
    if (db->NumFiles > MAX_FILES) return "archive has too many entries";
    uint64_t unit_cap = limit < UNIT_LIMIT ? limit : UNIT_LIMIT;
    heap->limit = (size_t)unit_cap + HEADER_MEM_LIMIT;
    UInt32 block = 0xffffffff;
    Byte *unit = NULL;
    size_t unit_size = 0, root = strlen(dest);
    uint64_t total = 0, solid_total = 0;
    const char *why = NULL;
    UInt16 *wide_name = malloc((NAME_ROOM + 1) * sizeof(UInt16));
    char *name = malloc(NAME_ROOM), *path = malloc(root + NAME_ROOM + 2);
    if (wide_name == NULL || name == NULL || path == NULL) why = "not enough memory";
    if (why == NULL && root > 0 && !make_dir(dest)) why = "a folder could not be made";
    for (UInt32 n = 0; why == NULL && n < db->NumFiles; n++) {
        int folder = SzArEx_IsDir(db, n) ? 1 : 0;
        size_t count = SzArEx_GetFileNameUtf16(db, n, NULL);
        if (count > NAME_ROOM) { why = "a name in the archive is too long"; break; }
        SzArEx_GetFileNameUtf16(db, n, wide_name);
        if (!to_utf8(wide_name, count, name) || !clean_name(name)) { why = "forbidden path in the archive"; break; }
        if (SzBitWithVals_Check(&db->Attribs, n)) {
            UInt32 marks = db->Attribs.Vals[n];
            if ((marks & 0x400) || ((marks & 0x8000) && (marks >> 16 & 0170000) == 0120000)) { why = "symbolic link in the archive"; break; }
        }
        if (name[0] == 0) continue;
        uint64_t size = folder ? 0 : SzArEx_GetFileSize(db, n);
        if (size > limit || size > limit - total) { why = "archive exceeds the extraction limit"; break; }
        total += size;
        if (!folder) {
            UInt32 in = db->FileToFolder[n];
            if (in != (UInt32)-1 && SzAr_GetFolderUnpackSize(&db->db, in) > unit_cap) {
                why = "archive exceeds the extraction limit";
                break;
            }
        }
        char row[64];
        gnos_buffer_text(out, name);
        snprintf(row, sizeof row, "\x1f%llu\x1f%d\x1e", (unsigned long long)size, folder);
        gnos_buffer_text(out, row);
        if (root == 0) continue;
        snprintf(path, root + NAME_ROOM + 2, "%s/%s", dest, name);
        if (!make_dirs(path, root, folder)) { why = "a folder could not be made"; break; }
        if (folder) continue;
        size_t from = 0, len = 0;
        UInt32 in = db->FileToFolder[n];
        if (in != (UInt32)-1 && in != block) {
            uint64_t folder_size = SzAr_GetFolderUnpackSize(&db->db, in);
            if (folder_size > unit_cap || folder_size > limit - solid_total) {
                why = "archive exceeds the extraction limit";
                break;
            }
            solid_total += folder_size;
        }
        SRes res = SzArEx_Extract(db, look, n, &block, &unit, &unit_size, &from, &len, &heap->vt, &temp->vt);
        if (res != SZ_OK) { why = res == SZ_ERROR_UNSUPPORTED ? "unsupported compression method" : res == SZ_ERROR_CRC ? "checksum error in the archive" : res == SZ_ERROR_MEM ? "archive exceeds the memory limit" : "the archive is damaged"; break; }
        if (len != size) { why = "the archive is damaged"; break; }
        if (!write_new_file(path, unit + from, len)) why = "a file could not be written";
    }
    ISzAlloc_Free(&heap->vt, unit);
    free(wide_name);
    free(name);
    free(path);
    return why;
}

/* Lists `archive`, and puts its files in `dest` when that is not empty. The answer starts with an
 * error text (empty when all is well) and `\x1e`; then one row for each entry. */
int32_t gnos_unpack(const char *archive, const char *dest, uint64_t limit, GnosBuffer *out) {
    BoundedAlloc heap = {.vt = {bounded_alloc, bounded_free}, .used = 0, .limit = HEADER_MEM_LIMIT};
    BoundedAlloc temp = {.vt = {bounded_alloc, bounded_free}, .used = 0, .limit = TEMP_MEM_LIMIT};
    GnosBuffer rows = {0};
    Source source = {.vt = {source_read, source_seek}, .file = open_read_file(archive)};
    if (source.file == NULL) return GNOS_ERR_NOT_FOUND;
    CLookToRead2 look;
    LookToRead2_CreateVTable(&look, False);
    look.bufSize = 1 << 18;
    look.buf = malloc(look.bufSize);
    look.realStream = &source.vt;
    LookToRead2_INIT(&look)
    CrcGenerateTable();
    CSzArEx db;
    SzArEx_Init(&db);
    const char *why = "not enough memory";
    if (look.buf != NULL) {
        SRes open_res = SzArEx_Open(&db, &look.vt, &heap.vt, &temp.vt);
        why = open_res == SZ_OK ? NULL : open_res == SZ_ERROR_MEM ? "archive exceeds the memory limit" : "this is not a good 7z archive";
        if (why == NULL) why = walk(&db, &look.vt, dest, limit, &rows, &heap, &temp);
    }
    SzArEx_Free(&db, &heap.vt);
    free(look.buf);
    fclose(source.file);
    gnos_buffer_text(out, why != NULL ? why : "");
    gnos_buffer_text(out, "\x1e");
    if (why == NULL) gnos_buffer_add(out, rows.data, rows.len);
    free(rows.data);
    return GNOS_OK;
}

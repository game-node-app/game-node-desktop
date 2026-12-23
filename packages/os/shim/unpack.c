/* Opens .7z packages with the decoder of the LZMA SDK (`lzma/`, public domain). The package is
 * untrusted: every name is checked, links are refused and the output has a limit. */
#include "lzma/Precomp.h"

#include "lzma/7z.h"
#include "lzma/7zAlloc.h"
#include "lzma/7zCrc.h"
#include "work.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/stat.h>
#endif

#define NAME_ROOM 4096
#define UNIT_LIMIT (1u << 30)

#ifdef _WIN32
static wchar_t *wide(const char *text) {
    int n = MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0);
    wchar_t *out = calloc((size_t)n + 1, sizeof(wchar_t));
    if (out != NULL) MultiByteToWideChar(CP_UTF8, 0, text, -1, out, n);
    return out;
}
static FILE *open_file(const char *path, const char *mode) {
    wchar_t *at = wide(path), how[4] = {(wchar_t)mode[0], (wchar_t)mode[1], 0, 0};
    FILE *file = at != NULL ? _wfopen(at, how) : NULL;
    free(at);
    return file;
}
static int make_dir(const char *path) {
    wchar_t *at = wide(path);
    int ok = at != NULL && (CreateDirectoryW(at, NULL) || GetLastError() == ERROR_ALREADY_EXISTS);
    free(at);
    return ok;
}
#define seek_to _fseeki64
#define tell_at _ftelli64
#else
static FILE *open_file(const char *path, const char *mode) { return fopen(path, mode); }
static int make_dir(const char *path) { return mkdir(path, 0755) == 0 || errno == EEXIST; }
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

static const char *walk(CSzArEx *db, ILookInStreamPtr look, const char *dest, uint64_t limit, GnosBuffer *out, ISzAllocPtr heap, ISzAllocPtr temp) {
    UInt32 block = 0xffffffff;
    Byte *unit = NULL;
    size_t unit_size = 0, root = strlen(dest);
    uint64_t total = 0;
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
        total += size;
        if (size > limit || total > limit) { why = "archive exceeds the extraction limit"; break; }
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
        if (in != (UInt32)-1 && SzAr_GetFolderUnpackSize(&db->db, in) > UNIT_LIMIT) { why = "archive exceeds the extraction limit"; break; }
        SRes res = SzArEx_Extract(db, look, n, &block, &unit, &unit_size, &from, &len, heap, temp);
        if (res != SZ_OK) { why = res == SZ_ERROR_UNSUPPORTED ? "unsupported compression method" : res == SZ_ERROR_CRC ? "checksum error in the archive" : "the archive is damaged"; break; }
        FILE *file = open_file(path, "wb");
        int ok = file != NULL && fwrite(unit + from, 1, len, file) == len;
        if (file != NULL && fclose(file) != 0) ok = 0;
        if (!ok) why = "a file could not be written";
    }
    ISzAlloc_Free(heap, unit);
    free(wide_name);
    free(name);
    free(path);
    return why;
}

/* Lists `archive`, and puts its files in `dest` when that is not empty. The answer starts with an
 * error text (empty when all is well) and `\x1e`; then one row for each entry. */
int32_t gnos_unpack(const char *archive, const char *dest, uint64_t limit, GnosBuffer *out) {
    static const ISzAlloc heap = {SzAlloc, SzFree}, temp = {SzAllocTemp, SzFreeTemp};
    GnosBuffer rows = {0};
    Source source = {.vt = {source_read, source_seek}, .file = open_file(archive, "rb")};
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
        why = SzArEx_Open(&db, &look.vt, &heap, &temp) == SZ_OK ? NULL : "this is not a good 7z archive";
        if (why == NULL) why = walk(&db, &look.vt, dest, limit, &rows, &heap, &temp);
    }
    SzArEx_Free(&db, &heap);
    free(look.buf);
    fclose(source.file);
    gnos_buffer_text(out, why != NULL ? why : "");
    gnos_buffer_text(out, "\x1e");
    if (why == NULL) gnos_buffer_add(out, rows.data, rows.len);
    free(rows.data);
    return GNOS_OK;
}

/* The game inside a `.zip` or `.7z`: the first file with the extension of a game of its console, as emulators open it. */
#include "lzma/Precomp.h"

#include "lzma/7z.h"
#include "lzma/7zAlloc.h"
#include "lzma/7zCrc.h"

#include "image.h"

#include <stdlib.h>
#include <string.h>

#define MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#include "libchdr/deps/miniz-3.1.1/miniz.h"

/* The largest cartridge has 512 MiB. A solid archive is opened whole, so it may hold a few more files. */
#define UNPACK_LIMIT (UINT64_C(1) << 30)

static size_t zip_source(void *from, mz_uint64 at, void *to, size_t count) { return image_read(from, at, to, count); }

Image *open_zip(Image *from) {
    mz_zip_archive zip;
    memset(&zip, 0, sizeof zip);
    zip.m_pRead = zip_source;
    zip.m_pIO_opaque = from;
    uint8_t *data = NULL;
    size_t size = 0;
    if (mz_zip_reader_init(&zip, from->size, 0)) {
        for (mz_uint k = 0; k < mz_zip_reader_get_num_files(&zip); k++) {
            mz_zip_archive_file_stat file;
            if (!mz_zip_reader_file_stat(&zip, k, &file) || file.m_is_directory || !extension_in(file.m_filename, image_extensions)) continue;
            if (file.m_uncomp_size > 0 && file.m_uncomp_size <= UNPACK_LIMIT) data = mz_zip_reader_extract_to_heap(&zip, k, &size, 0);
            break;
        }
        mz_zip_reader_end(&zip);
    }
    image_close(from);
    return data != NULL ? image_memory(data, size) : NULL;
}

typedef struct { ISeekInStream vt; Image *image; uint64_t at; } Source;

static SRes source_read(ISeekInStreamPtr p, void *to, size_t *size) {
    Source *s = Z7_CONTAINER_FROM_VTBL(p, Source, vt);
    *size = image_read(s->image, s->at, to, *size);
    s->at += *size;
    return SZ_OK;
}
static SRes source_seek(ISeekInStreamPtr p, Int64 *at, ESzSeek from) {
    Source *s = Z7_CONTAINER_FROM_VTBL(p, Source, vt);
    int64_t base = from == SZ_SEEK_SET ? 0 : from == SZ_SEEK_CUR ? (int64_t)s->at : (int64_t)s->image->size;
    if (*at < -base) return SZ_ERROR_READ;
    s->at = (uint64_t)(base + *at);
    *at = (Int64)s->at;
    return SZ_OK;
}

/* Only the extension is compared, so a letter outside ASCII becomes a sign that no extension has. */
static int is_game(const CSzArEx *db, UInt32 n) {
    UInt16 wide[1024];
    char name[1024];
    size_t count = SzArEx_GetFileNameUtf16(db, n, NULL);
    if (SzArEx_IsDir(db, n) || count == 0 || count > 1024) return 0;
    SzArEx_GetFileNameUtf16(db, n, wide);
    for (size_t k = 0; k < count; k++) name[k] = wide[k] < 128 ? (char)wide[k] : '?';
    return extension_in(name, image_extensions);
}

Image *open_7z(Image *from) {
    static const ISzAlloc heap = {SzAlloc, SzFree}, temp = {SzAllocTemp, SzFreeTemp};
    Source source = {.vt = {source_read, source_seek}, .image = from};
    CLookToRead2 look;
    LookToRead2_CreateVTable(&look, False);
    look.bufSize = 1 << 18;
    look.buf = malloc(look.bufSize);
    look.realStream = &source.vt;
    LookToRead2_INIT(&look)
    CrcGenerateTable();
    CSzArEx db;
    SzArEx_Init(&db);
    uint8_t *data = NULL;
    uint64_t size = 0;
    if (look.buf != NULL && SzArEx_Open(&db, &look.vt, &heap, &temp) == SZ_OK) {
        for (UInt32 n = 0; n < db.NumFiles; n++) {
            if (!is_game(&db, n)) continue;
            UInt32 in = db.FileToFolder[n], block = 0xffffffff;
            size = SzArEx_GetFileSize(&db, n);
            if (in == (UInt32)-1 || size == 0 || size > UNPACK_LIMIT || SzAr_GetFolderUnpackSize(&db.db, in) > UNPACK_LIMIT) break;
            Byte *unit = NULL;
            size_t unit_size = 0, start = 0, len = 0;
            if (SzArEx_Extract(&db, &look.vt, n, &block, &unit, &unit_size, &start, &len, &heap, &temp) == SZ_OK && len == size && (data = malloc((size_t)size)) != NULL) memcpy(data, unit + start, (size_t)size);
            ISzAlloc_Free(&heap, unit);
            break;
        }
    }
    SzArEx_Free(&db, &heap);
    free(look.buf);
    image_close(from);
    return data != NULL ? image_memory(data, size) : NULL;
}

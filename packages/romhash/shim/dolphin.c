/* `.wia` and `.rvz`, the compressed discs of GameCube and Wii. Written from the description of the format in
 * docs/WiaAndRvz.md of Dolphin.
 *
 * The data of a Wii partition is in the file without its encryption and without its hashes. A disc has both, and the
 * hash of RetroAchievements reads the disc. So the reader makes 64 sectors of a partition at a time: their hashes, the
 * differences that the file lists, and the encryption. */
#include "image.h"

#include "crypt.h"

#include <stdlib.h>
#include <string.h>

#include "bzip2/bzlib.h"
#include "libchdr/deps/zstd-1.5.7/zstd.h"
#include "lzma/Precomp.h"
#include "lzma/7zAlloc.h"
#include "lzma/Lzma2Dec.h"
#include "lzma/LzmaDec.h"

#define SECTOR 0x8000u         /* of the disc */
#define SECTOR_DATA 0x7c00u    /* without the hashes */
#define HASHES 0x400u
#define UNIT_SECTORS 64u       /* the hashes of 64 sectors belong together */
#define UNIT (SECTOR * UNIT_SECTORS)
#define EXCEPTION 22u
#define MAX_EXCEPTIONS 3328u
#define MAX_CHUNK (128u << 20)

enum { NONE, PURGE, BZIP2, LZMA, LZMA2, ZSTD };

typedef struct { uint32_t first, count, group, groups; } PartData;
typedef struct { AesKey key; PartData data[2]; } Part;
typedef struct { uint64_t at, size; uint32_t group, groups; } RawData;

typedef struct {
    Image base;
    int rvz;
    uint32_t method, chunk;
    uint8_t props[8];
    int props_len;
    uint8_t start[0x80];
    Part *parts;
    uint32_t part_count;
    RawData *raws;
    uint32_t raw_count;
    uint8_t *groups;
    uint32_t group_count, group_size;
    /* The last opened group: its lists of differences, then its data. */
    uint8_t *packed, *opened, *plain;
    size_t opened_room, plain_want;
    uint64_t plain_group, plain_offset;
    uint32_t plain_lists;
    uint8_t *lists[MAX_CHUNK / UNIT];
    /* The last made 64 sectors of a partition. */
    uint8_t *unit;
    uint64_t unit_at;
} Wia;

/* ---- Decompression ---- */

static const ISzAlloc heap = {SzAlloc, SzFree};

/* The number of bytes that came out, or 0. */
static size_t unpack(const Wia *w, uint32_t method, const uint8_t *from, size_t size, uint8_t *to, size_t room) {
    if (method == NONE) {
        if (size > room) return 0;
        memcpy(to, from, size);
        return size;
    }
    if (method == BZIP2) {
        unsigned int out = (unsigned int)room;
        return BZ2_bzBuffToBuffDecompress((char *)to, &out, (char *)(uintptr_t)from, (unsigned int)size, 0, 0) == BZ_OK ? out : 0;
    }
    if (method == ZSTD) {
        size_t out = ZSTD_decompress(to, room, from, size);
        return ZSTD_isError(out) ? 0 : out;
    }
    SizeT out = room, in = size;
    ELzmaStatus status;
    SRes res = method == LZMA && w->props_len >= 5 ? LzmaDecode(to, &out, from, &in, w->props, 5, LZMA_FINISH_ANY, &status, &heap)
             : method == LZMA2 && w->props_len >= 1 ? Lzma2Decode(to, &out, from, &in, w->props[0], LZMA_FINISH_ANY, &status, &heap)
             : SZ_ERROR_UNSUPPORTED;
    return res == SZ_OK ? out : 0;
}

/* PURGE keeps the parts of the data that are not zero, and a checksum of the lists and these parts. */
static int unpurge(const uint8_t *whole, const uint8_t *from, size_t size, uint8_t *to, size_t want) {
    size_t before = (size_t)(from - whole);
    uint8_t sum[20];
    if (size < 20) return 0;
    size -= 20;
    sha1(whole, before + size, sum);
    if (memcmp(sum, from + size, 20) != 0) return 0;
    memset(to, 0, want);
    while (size >= 8) {
        uint32_t at = be32(from), n = be32(from + 4);
        from += 8; size -= 8;
        if (n > size || at > want || n > want - at) return 0;
        memcpy(to + at, from, n);
        from += n; size -= n;
    }
    return size == 0;
}

/* The padding of a disc: numbers that follow from 17 words. */
typedef struct { uint32_t words[521]; size_t at; } Padding;
static void padding_step(Padding *p) {
    for (int k = 0; k < 32; k++) p->words[k] ^= p->words[k + 521 - 32];
    for (int k = 32; k < 521; k++) p->words[k] ^= p->words[k - 32];
}
static void padding_start(Padding *p, const uint8_t seed[68], uint64_t offset) {
    for (int k = 0; k < 17; k++) p->words[k] = be32(seed + k * 4);
    for (int k = 17; k < 521; k++) p->words[k] = p->words[k - 17] << 23 ^ p->words[k - 16] >> 9 ^ p->words[k - 1];
    for (int k = 0; k < 4; k++) padding_step(p);
    p->at = (size_t)(offset % SECTOR);
    while (p->at >= sizeof p->words) { padding_step(p); p->at -= sizeof p->words; }
}
static void padding_bytes(Padding *p, uint8_t *to, size_t count) {
    while (count-- > 0) {
        if (p->at == sizeof p->words) { padding_step(p); p->at = 0; }
        uint32_t v = p->words[p->at / 4];
        static const int shift[4] = {24, 18, 8, 0};
        *to++ = (uint8_t)(v >> shift[p->at++ % 4]);
    }
}

static int unpack_padding(const uint8_t *from, size_t size, uint8_t *to, size_t want, uint64_t offset) {
    size_t out = 0;
    while (out < want) {
        if (size < 4) return 0;
        uint32_t n = be32(from);
        int made = n >> 31 != 0;
        n &= 0x7fffffff;
        from += 4; size -= 4;
        if (n > want - out) return 0;
        if (made) {
            Padding p;
            if (size < 68) return 0;
            padding_start(&p, from, offset + out);
            padding_bytes(&p, to + out, n);
            from += 68; size -= 68;
        } else {
            if (n > size) return 0;
            memcpy(to + out, from, n);
            from += n; size -= n;
        }
        out += n;
    }
    return 1;
}

/* Opens a group into `plain`, with `want` bytes and `lists` lists of differences. `offset` is the place of the data for the padding. */
static int open_group(Wia *w, uint64_t group, size_t want, uint32_t lists, uint64_t offset) {
    if (w->plain_group == group && w->plain_want == want && w->plain_lists == lists && w->plain_offset == offset) return 1;
    w->plain_group = NO_BLOCK;
    w->plain_want = 0;
    w->plain_lists = 0;
    w->plain_offset = 0;
    memset(w->lists, 0, sizeof w->lists);
    if (group >= w->group_count || want > w->chunk || lists > MAX_CHUNK / UNIT) return 0;
    const uint8_t *row = w->groups + group * w->group_size;
    uint32_t size = be32(row + 4), packed = w->rvz ? be32(row + 8) : 0, method = w->method;
    if (w->rvz) { if (size >> 31 == 0) method = NONE; size &= 0x7fffffff; }
    static uint8_t empty[2];
    if (size == 0) {
        memset(w->plain, 0, w->chunk);
        for (uint32_t k = 0; k < lists; k++) w->lists[k] = empty;
        w->plain_group = group;
        w->plain_want = want;
        w->plain_lists = lists;
        w->plain_offset = offset;
        return 1;
    }
    if (size > w->opened_room || !image_exact(w->base.from, (uint64_t)be32(row) * 4, w->packed, size)) return 0;
    size_t len = size, at = 0;
    if (method == NONE || method == PURGE) memcpy(w->opened, w->packed, size);
    else if ((len = unpack(w, method, w->packed, size, w->opened, w->opened_room)) == 0) return 0;
    for (uint32_t k = 0; k < lists; k++) {
        if (len - at < 2) return 0;
        w->lists[k] = w->opened + at;
        uint32_t n = be16(w->opened + at);
        if (n > MAX_EXCEPTIONS || (size_t)n * EXCEPTION > len - at - 2) return 0;
        at += 2 + (size_t)n * EXCEPTION;
    }
    if (method == NONE || method == PURGE) at = lists > 0 ? (at + 3) & ~(size_t)3 : at;
    if (at > len) return 0;
    if (want < w->chunk) memset(w->plain + want, 0, w->chunk - want);
    if (method == PURGE) { if (!unpurge(w->opened, w->opened + at, len - at, w->plain, want)) return 0; }
    else if (packed != 0) { if (packed > len - at || !unpack_padding(w->opened + at, packed, w->plain, want, offset)) return 0; }
    else { if (len - at < want) return 0; memcpy(w->plain, w->opened + at, want); }
    w->plain_group = group;
    w->plain_want = want;
    w->plain_lists = lists;
    w->plain_offset = offset;
    return 1;
}

/* ---- Wii partitions ---- */

static void put_exceptions(uint8_t *unit, const uint8_t *list, uint32_t first_sector) {
    uint32_t count = be16(list);
    for (uint32_t k = 0; k < count; k++) {
        const uint8_t *e = list + 2 + k * EXCEPTION;
        uint32_t at = first_sector * HASHES + be16(e);
        for (uint32_t n = 0; n < 20; n++, at++) if (at / HASHES < UNIT_SECTORS) unit[at / HASHES * SECTOR + at % HASHES] = e[2 + n];
    }
}

static void make_hashes(uint8_t *unit) {
    uint8_t second[8][20];
    for (uint32_t s = 0; s < UNIT_SECTORS; s++) {
        uint8_t *sector = unit + s * SECTOR;
        memset(sector, 0, HASHES);
        for (uint32_t k = 0; k < 31; k++) sha1(sector + HASHES + k * 0x400, 0x400, sector + k * 20);
    }
    for (uint32_t group = 0; group < 8; group++) {
        uint8_t *first = unit + group * 8 * SECTOR;
        for (uint32_t k = 0; k < 8; k++) sha1(first + k * SECTOR, 31 * 20, first + 0x280 + k * 20);
        for (uint32_t k = 1; k < 8; k++) memcpy(first + k * SECTOR + 0x280, first + 0x280, 8 * 20);
        sha1(first + 0x280, 8 * 20, second[group]);
    }
    for (uint32_t s = 0; s < UNIT_SECTORS; s++) memcpy(unit + s * SECTOR + 0x340, second, sizeof second);
}

/* Makes the 64 sectors from `at`, which is a place in sectors from the start of `data`. */
static int make_unit(Wia *w, const Part *part, const PartData *data, uint32_t at) {
    uint64_t name = (uint64_t)(data->first + at);
    if (w->unit_at == name) return 1;
    w->unit_at = NO_BLOCK;
    uint32_t have = data->count - at < UNIT_SECTORS ? data->count - at : UNIT_SECTORS, chunk = w->chunk / SECTOR;
    memset(w->unit, 0, UNIT);
    /* The lists come after the hashes, but a small group is gone when the next one is open. */
    uint8_t *kept = NULL, *lists[UNIT_SECTORS];
    uint32_t firsts[UNIT_SECTORS], count = 0;
    int good = 1;
    if (chunk < UNIT_SECTORS && (kept = malloc((size_t)UNIT_SECTORS * (2 + MAX_EXCEPTIONS * EXCEPTION))) == NULL) return 0;
    for (uint32_t s = 0; good && s < have;) {
        uint32_t index = (at + s) / chunk, inside = (at + s) % chunk;
        uint32_t left = data->count - index * chunk, whole = left < chunk ? left : chunk, n = whole - inside < have - s ? whole - inside : have - s;
        uint64_t offset = ((uint64_t)(data->first - part->data[0].first) + (uint64_t)index * chunk) * SECTOR_DATA;
        if (index >= data->groups || !open_group(w, (uint64_t)data->group + index, (size_t)whole * SECTOR_DATA, chunk < UNIT_SECTORS ? 1 : chunk / UNIT_SECTORS, offset)) { good = 0; break; }
        for (uint32_t k = 0; k < n; k++) memcpy(w->unit + (s + k) * SECTOR + HASHES, w->plain + (size_t)(inside + k) * SECTOR_DATA, SECTOR_DATA);
        if (kept != NULL) {
            if (w->lists[0] == NULL) { good = 0; break; }
            lists[count] = kept + (size_t)count * (2 + MAX_EXCEPTIONS * EXCEPTION);
            memcpy(lists[count], w->lists[0], 2 + (size_t)be16(w->lists[0]) * EXCEPTION);
        } else {
            uint32_t li = inside / UNIT_SECTORS;
            if (li >= w->plain_lists || w->lists[li] == NULL) { good = 0; break; }
            lists[count] = w->lists[li];
        }
        firsts[count++] = s;
        s += n;
    }
    if (good) {
        make_hashes(w->unit);
        for (uint32_t k = 0; k < count; k++) put_exceptions(w->unit, lists[k], firsts[k]);
        static const uint8_t zero[16];
        for (uint32_t s = 0; s < have; s++) {
            uint8_t *sector = w->unit + s * SECTOR;
            aes_encrypt(&part->key, zero, sector, HASHES);
            aes_encrypt(&part->key, sector + 0x3d0, sector + HASHES, SECTOR_DATA);
        }
        w->unit_at = name;
    }
    free(kept);
    return good;
}

/* ---- The disc ---- */

static int wia_read(Image *image, uint64_t at, uint8_t *to, size_t count) {
    Wia *w = (Wia *)image;
    while (count > 0) {
        size_t n = 0;
        uint64_t next = image->size;
        if (at < sizeof w->start) {
            n = sizeof w->start - (size_t)at < count ? sizeof w->start - (size_t)at : count;
            memcpy(to, w->start + at, n);
        }
        for (uint32_t k = 0; n == 0 && k < w->part_count * 2; k++) {
            const Part *part = &w->parts[k / 2];
            const PartData *data = &part->data[k % 2];
            uint64_t first = (uint64_t)data->first * SECTOR, end = first + (uint64_t)data->count * SECTOR;
            if (at < first) { if (data->count > 0 && first < next) next = first; continue; }
            if (at >= end) continue;
            uint32_t unit = (uint32_t)((at - first) / UNIT) * UNIT_SECTORS;
            if (!make_unit(w, part, data, unit)) return 0;
            uint64_t skip = (at - first) % UNIT, left = UNIT - skip < end - at ? UNIT - skip : end - at;
            n = left < count ? (size_t)left : count;
            memcpy(to, w->unit + skip, n);
        }
        for (uint32_t k = 0; n == 0 && k < w->raw_count; k++) {
            const RawData *raw = &w->raws[k];
            if (at < raw->at) { if (raw->size > 0 && raw->at < next) next = raw->at; continue; }
            if (at >= raw->at + raw->size) continue;
            uint64_t index = (at - raw->at) / w->chunk, inside = (at - raw->at) % w->chunk, left = raw->size - index * w->chunk;
            size_t whole = left < w->chunk ? (size_t)left : w->chunk;
            if (index >= raw->groups || !open_group(w, raw->group + index, whole, 0, raw->at + index * w->chunk)) return 0;
            n = whole - (size_t)inside < count ? whole - (size_t)inside : count;
            memcpy(to, w->plain + inside, n);
        }
        if (n == 0) {
            /* No part of the file has these bytes, so nothing is there. */
            n = next - at < count ? (size_t)(next - at) : count;
            memset(to, 0, n);
        }
        at += n; to += n; count -= n;
    }
    return 1;
}

static void wia_close(Image *image) {
    Wia *w = (Wia *)image;
    free(w->parts); free(w->raws); free(w->groups);
    free(w->packed); free(w->opened); free(w->plain); free(w->unit);
}

/* Reads a table that is compressed as a whole. */
static uint8_t *read_table(Wia *w, uint64_t at, uint32_t packed, uint64_t size) {
    if (packed > w->base.from->size || size > (256u << 20)) return NULL;
    uint8_t *from = malloc((size_t)packed + 1), *to = malloc((size_t)size + 1);
    int good = from != NULL && to != NULL && (size == 0 || (image_exact(w->base.from, at, from, packed)
        && (w->method == PURGE ? unpurge(from, from, packed, to, (size_t)size) : unpack(w, w->method, from, packed, to, (size_t)size) == size)));
    free(from);
    if (good) return to;
    free(to);
    return NULL;
}

Image *open_wia(Image *from) {
    Wia *w = image_make(sizeof *w, from);
    if (w == NULL) return NULL;
    w->base.close = wia_close;
    w->base.read = wia_read;
    w->plain_group = w->unit_at = NO_BLOCK;
    uint8_t head[0x48], disc[0xdc] = {0}, sum[20];
    if (!image_exact(from, 0, head, sizeof head)) return image_refuse(w);
    sha1(head, 0x34, sum);
    uint32_t disc_size = be32(head + 12);
    if (memcmp(sum, head + 0x34, 20) != 0 || be32(head + 8) > 0x01000000 || disc_size < 0xd5 || disc_size > sizeof disc) return image_refuse(w);
    if (!image_exact(from, sizeof head, disc, disc_size)) return image_refuse(w);
    sha1(disc, disc_size, sum);
    if (memcmp(sum, head + 0x10, 20) != 0) return image_refuse(w);
    w->rvz = head[0] == 'R';
    w->base.size = be64(head + 0x24);
    w->method = be32(disc + 4);
    w->chunk = be32(disc + 12);
    memcpy(w->start, disc + 16, sizeof w->start);
    w->part_count = be32(disc + 0x90);
    uint32_t part_size = be32(disc + 0x94);
    w->raw_count = be32(disc + 0xb4);
    w->group_count = be32(disc + 0xc4);
    w->group_size = w->rvz ? 12 : 8;
    w->props_len = disc[0xd4] <= 7 ? disc[0xd4] : 0;
    memcpy(w->props, disc + 0xd5, 7);
    int small = w->rvz && w->chunk >= SECTOR && w->chunk < UNIT && (w->chunk & (w->chunk - 1)) == 0;
    if ((!small && (w->chunk == 0 || w->chunk % UNIT != 0)) || w->chunk > MAX_CHUNK || w->method > (w->rvz ? ZSTD : LZMA2) || (w->rvz && w->method == PURGE)) return image_refuse(w);
    if (w->base.size > IMAGE_LIMIT || w->part_count > 1024 || part_size > 4096 || w->raw_count > (1u << 20)) return image_refuse(w);

    uint8_t *rows = malloc((size_t)w->part_count * part_size + 1);
    w->parts = calloc(w->part_count + 1, sizeof *w->parts);
    int good = rows != NULL && w->parts != NULL && image_read(from, be64(disc + 0x98), rows, (size_t)w->part_count * part_size) == (size_t)w->part_count * part_size;
    if (good) { sha1(rows, (size_t)w->part_count * part_size, sum); good = memcmp(sum, disc + 0xa0, 20) == 0; }
    for (uint32_t k = 0; good && k < w->part_count; k++) {
        uint8_t row[0x30] = {0};
        memcpy(row, rows + (size_t)k * part_size, part_size < sizeof row ? part_size : sizeof row);
        aes_key(&w->parts[k].key, row);
        for (int n = 0; n < 2; n++) {
            const uint8_t *p = row + 16 + n * 16;
            PartData data = {be32(p), be32(p + 4), be32(p + 8), be32(p + 12)};
            w->parts[k].data[n] = data;
            good = good && (uint64_t)data.first + data.count <= IMAGE_LIMIT / SECTOR;
        }
        const PartData *d = w->parts[k].data;
        /* The second part goes on with the hashes of the first one, so it must start with 64 new sectors. */
        if (d[1].count > 0 && (d[1].first < d[0].first || (d[1].first - d[0].first) % UNIT_SECTORS != 0)) good = 0;
    }
    free(rows);
    rows = good ? read_table(w, be64(disc + 0xb8), be32(disc + 0xc0), (uint64_t)w->raw_count * 24) : NULL;
    w->raws = calloc(w->raw_count + 1, sizeof *w->raws);
    good = rows != NULL && w->raws != NULL;
    for (uint32_t k = 0; good && k < w->raw_count; k++) {
        const uint8_t *p = rows + (size_t)k * 24;
        RawData raw = {be64(p), be64(p + 8), be32(p + 16), be32(p + 20)};
        if (raw.at > IMAGE_LIMIT || raw.size > IMAGE_LIMIT) good = 0;
        raw.size += raw.at % SECTOR;
        raw.at -= raw.at % SECTOR;
        w->raws[k] = raw;
    }
    free(rows);
    if (good) w->groups = read_table(w, be64(disc + 0xc8), be32(disc + 0xd0), (uint64_t)w->group_count * w->group_size);
    /* Room for the data, the padding seeds in it, and every list. */
    uint32_t lists = w->chunk < UNIT ? 1 : w->chunk / UNIT;
    w->opened_room = (size_t)w->chunk + w->chunk / 8 + 4096 + (size_t)lists * (4 + MAX_EXCEPTIONS * EXCEPTION);
    w->packed = malloc(w->opened_room);
    w->opened = malloc(w->opened_room);
    w->plain = calloc(1, w->chunk);
    w->unit = calloc(1, UNIT);
    if (w->groups == NULL || w->packed == NULL || w->opened == NULL || w->plain == NULL || w->unit == NULL) return image_refuse(w);
    return &w->base;
}

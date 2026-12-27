/* Readers for images in compressed blocks: `.gz`, `.cso`, `.zso`, `.ecm`, `.pbp` of PlayStation, `.gcz`, `.ciso` of
 * Dolphin and `.wbfs`. */
#include "image.h"

#include <stdlib.h>
#include <string.h>

#define MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#include "libchdr/deps/miniz-3.1.1/miniz.h"

void ecc_generate(uint8_t *sector); /* libchdr */

#define MAX_BLOCK (32u << 20)
#define MAX_TABLE (64u << 20)
#define MAX_ECM_RUNS (1u << 20)
#define MAX_GZ_STATES 4096u

/* One deflate block that must give exactly `want` bytes. */
int inflate_block(const uint8_t *from, size_t size, uint8_t *to, size_t want, int zlib) {
    return tinfl_decompress_mem_to_mem(to, want, from, size, (zlib ? TINFL_FLAG_PARSE_ZLIB_HEADER : 0) | TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF) == want;
}

/* One LZ4 block that must give exactly `want` bytes. Bytes after it are padding. */
int lz4_block(const uint8_t *from, size_t size, uint8_t *to, size_t want) {
    size_t in = 0, out = 0;
    while (in < size) {
        uint8_t token = from[in++];
        size_t n = token >> 4;
        if (n == 15) for (uint8_t more = 255; more == 255; n += more) { if (in >= size) return 0; more = from[in++]; }
        if (n > size - in || n > want - out) return 0;
        memcpy(to + out, from + in, n);
        in += n; out += n;
        if (out == want) return 1;
        if (size - in < 2) return 0;
        size_t back = le16(from + in);
        in += 2;
        n = token & 15;
        if (n == 15) for (uint8_t more = 255; more == 255; n += more) { if (in >= size) return 0; more = from[in++]; }
        n += 4;
        if (back == 0 || back > out || n > want - out) return 0;
        for (size_t k = 0; k < n; k++, out++) to[out] = to[out - back];
        if (out == want) return 1;
    }
    return out == want;
}

/* ---- .gz ---- */

/* A stream is read from its start, so the state is kept every 32 MiB and a jump goes on from the nearest one. */
#define GZ_BLOCK (1u << 20)
#define GZ_STEP (32u << 20)
#define GZ_INPUT 65536u
typedef struct {
    uint64_t in, out;
    tinfl_decompressor inflate;
    uint8_t window[TINFL_LZ_DICT_SIZE];
} GzState;
typedef struct {
    Image base;
    uint64_t end;
    GzState now;
    GzState **saved;
    size_t count, room;
    uint64_t input_at;
    size_t input_len;
    uint8_t input[GZ_INPUT];
} Gz;

static int gz_save(Gz *gz) {
    if (gz->count >= MAX_GZ_STATES) return 0;
    if (gz->count == gz->room) {
        size_t room = gz->room ? gz->room * 2 : 16;
        GzState **more = realloc(gz->saved, room * sizeof *more);
        if (more == NULL) return 0;
        gz->saved = more;
        gz->room = room;
    }
    GzState *copy = malloc(sizeof *copy);
    if (copy == NULL) return 0;
    *copy = gz->now;
    gz->saved[gz->count++] = copy;
    return 1;
}

static int gz_load(Image *image, uint64_t index, uint8_t *to) {
    Gz *gz = (Gz *)image;
    uint64_t at = index * GZ_BLOCK, stop = at + GZ_BLOCK < image->size ? at + GZ_BLOCK : image->size;
    size_t best = 0;
    while (best + 1 < gz->count && gz->saved[best + 1]->out <= at) best++;
    if (gz->now.out > at || gz->saved[best]->out > gz->now.out) gz->now = *gz->saved[best];
    while (gz->now.out < stop) {
        GzState *s = &gz->now;
        if (gz->saved[gz->count - 1]->out + GZ_STEP <= s->out && !gz_save(gz)) return 0;
        if (s->in < gz->input_at || s->in >= gz->input_at + gz->input_len) {
            gz->input_at = s->in;
            gz->input_len = s->in < gz->end ? image_read(image->from, s->in, gz->input, gz->end - s->in < GZ_INPUT ? (size_t)(gz->end - s->in) : GZ_INPUT) : 0;
            if (gz->input_len == 0) return 0;
        }
        size_t skip = (size_t)(s->in - gz->input_at), in = gz->input_len - skip, place = (size_t)(s->out % TINFL_LZ_DICT_SIZE), out = TINFL_LZ_DICT_SIZE - place;
        int more = gz->input_at + gz->input_len < gz->end;
        tinfl_status status = tinfl_decompress(&s->inflate, gz->input + skip, &in, s->window, s->window + place, &out, more ? TINFL_FLAG_HAS_MORE_INPUT : 0);
        if (status < TINFL_STATUS_DONE) return 0;
        uint64_t first = s->out > at ? s->out : at, last = s->out + out < stop ? s->out + out : stop;
        if (first < last) memcpy(to + (first - at), s->window + place + (first - s->out), (size_t)(last - first));
        s->in += in;
        s->out += out;
        if (status == TINFL_STATUS_DONE && s->out < stop) return 0;
        if (in == 0 && out == 0) return 0;
    }
    return 1;
}

static void gz_close(Image *image) {
    Gz *gz = (Gz *)image;
    for (size_t k = 0; k < gz->count; k++) free(gz->saved[k]);
    free(gz->saved);
}

Image *open_gz(Image *from) {
    Gz *gz = image_make(sizeof *gz, from);
    if (gz == NULL) return NULL;
    gz->base.close = gz_close;
    uint8_t head[10], tail[8], c;
    if (from->size < 18 || !image_exact(from, 0, head, 10) || !image_exact(from, from->size - 8, tail, 8)) return image_refuse(gz);
    uint64_t at = 10;
    gz->end = from->size - 8;
    if (head[3] & 4) {
        if (!image_exact(from, at, tail, 2)) return image_refuse(gz);
        at += 2 + le16(tail);
        if (!image_exact(from, from->size - 8, tail, 8)) return image_refuse(gz);
    }
    for (int text = 8; text <= 16; text *= 2) if (head[3] & text) do { if (at >= gz->end || !image_exact(from, at++, &c, 1)) return image_refuse(gz); } while (c != 0);
    if (head[3] & 2) at += 2;
    if (at >= gz->end) return image_refuse(gz);
    /* The size has 32 bits. A stream cannot be much larger than what is inside, so 4 GiB are added until it fits. */
    uint64_t size = le32(tail + 4);
    while (size + (size >> 10) + 4096 < gz->end - at) size += UINT64_C(1) << 32;
    gz->base.size = size;
    gz->base.block = GZ_BLOCK;
    gz->base.load = gz_load;
    gz->now.in = at;
    tinfl_init(&gz->now.inflate);
    if (!gz_save(gz)) return image_refuse(gz);
    return &gz->base;
}

/* ---- .cso and .zso ---- */

typedef struct {
    Image base;
    uint32_t *index;
    uint64_t count;
    int shift, version, lz4;
    uint8_t *packed;
    size_t packed_room;
} Cso;

static int cso_load(Image *image, uint64_t index, uint8_t *to) {
    Cso *cso = (Cso *)image;
    uint32_t entry = cso->index[index];
    uint64_t at = (uint64_t)(entry & 0x7fffffff) << cso->shift, end = (uint64_t)(cso->index[index + 1] & 0x7fffffff) << cso->shift;
    uint64_t left = image->size - index * image->block;
    size_t want = left < image->block ? (size_t)left : image->block;
    if (end < at) return 0;
    size_t size = end - at < cso->packed_room ? (size_t)(end - at) : cso->packed_room;
    int plain = cso->version == 2 ? size >= image->block : (entry >> 31) != 0;
    if (plain) return image_exact(image->from, at, to, want);
    /* The last block may be shorter than its room in the file. */
    size = image_read(image->from, at, cso->packed, size);
    if (cso->lz4 || (cso->version == 2 && entry >> 31)) return lz4_block(cso->packed, size, to, want);
    return inflate_block(cso->packed, size, to, want, 0);
}

static void cso_close(Image *image) { free(((Cso *)image)->index); free(((Cso *)image)->packed); }

Image *open_cso(Image *from) {
    Cso *cso = image_make(sizeof *cso, from);
    if (cso == NULL) return NULL;
    cso->base.close = cso_close;
    uint8_t head[24];
    if (!image_exact(from, 0, head, sizeof head)) return image_refuse(cso);
    cso->base.size = le64(head + 8);
    cso->base.block = le32(head + 16);
    cso->version = head[20];
    cso->shift = head[21];
    cso->lz4 = head[0] == 'Z';
    if (cso->base.size > IMAGE_LIMIT || cso->base.block < 512 || cso->base.block > MAX_BLOCK || cso->version > 2 || cso->shift > 16) return image_refuse(cso);
    cso->count = (cso->base.size + cso->base.block - 1) / cso->base.block;
    if (cso->count == 0 || cso->count > MAX_TABLE / 4 - 1 || (cso->count + 1) * 4 > from->size) return image_refuse(cso);
    cso->index = malloc((size_t)(cso->count + 1) * 4);
    cso->packed_room = cso->base.block * 2 + ((size_t)1 << cso->shift);
    cso->packed = malloc(cso->packed_room);
    if (cso->index == NULL || cso->packed == NULL || !image_exact(from, 24, cso->index, (size_t)(cso->count + 1) * 4)) return image_refuse(cso);
    for (uint64_t k = 0; k <= cso->count; k++) cso->index[k] = le32((uint8_t *)&cso->index[k]);
    cso->base.load = cso_load;
    return &cso->base;
}

/* ---- .ecm ---- */

/* The file has a disc without the checksums of its sectors. Each run is some plain bytes or some sectors of one kind. */
typedef struct { uint64_t in, out; uint32_t count, kind; } EcmRun;
static const uint32_t ecm_in[4] = {1, 0x803, 0x804, 0x918}, ecm_out[4] = {1, 2352, 2336, 2336};
typedef struct {
    Image base;
    EcmRun *runs;
    size_t count, room;
    uint32_t edc[256];
} Ecm;

typedef struct { Image *from; uint64_t at; size_t len; uint8_t bytes[65536]; } Cursor;
static int cursor_byte(Cursor *c, uint64_t at, uint8_t *to) {
    if (at < c->at || at >= c->at + c->len) {
        c->at = at;
        c->len = image_read(c->from, at, c->bytes, sizeof c->bytes);
        if (c->len == 0) return 0;
    }
    *to = c->bytes[at - c->at];
    return 1;
}

static uint32_t ecm_sum(const Ecm *ecm, const uint8_t *bytes, size_t n) {
    uint32_t sum = 0;
    while (n--) sum = sum >> 8 ^ ecm->edc[(sum ^ *bytes++) & 255];
    return sum;
}
static void put_le32(uint8_t *to, uint32_t v) { for (int k = 0; k < 4; k++) to[k] = (uint8_t)(v >> (8 * k)); }

/* Makes one sector again, and gives the part of it that the run stands for. */
static int ecm_sector(Ecm *ecm, uint64_t in, uint32_t kind, uint8_t *s) {
    memset(s, 0, 2352);
    memset(s + 1, 0xff, 10);
    if (kind == 1) {
        s[15] = 1;
        if (!image_exact(ecm->base.from, in, s + 12, 3) || !image_exact(ecm->base.from, in + 3, s + 16, 2048)) return 0;
        put_le32(s + 2064, ecm_sum(ecm, s, 2064));
        ecc_generate(s);
        return 1;
    }
    s[15] = 2;
    if (!image_exact(ecm->base.from, in, s + 20, ecm_in[kind])) return 0;
    memcpy(s + 16, s + 20, 4);
    size_t data = kind == 2 ? 2048 : 2324;
    put_le32(s + 24 + data, ecm_sum(ecm, s + 16, 8 + data));
    if (kind == 2) ecc_generate(s);
    return 1;
}

static int ecm_read(Image *image, uint64_t at, uint8_t *to, size_t count) {
    Ecm *ecm = (Ecm *)image;
    uint8_t sector[2352];
    size_t low = 0, high = ecm->count;
    while (high - low > 1) { size_t mid = low + (high - low) / 2; if (ecm->runs[mid].out <= at) low = mid; else high = mid; }
    for (; count > 0; low++) {
        if (low >= ecm->count) return 0;
        EcmRun run = ecm->runs[low];
        uint64_t end = run.out + (uint64_t)run.count * ecm_out[run.kind];
        while (count > 0 && at < end) {
            uint64_t skip = at - run.out;
            size_t n;
            if (run.kind == 0) {
                n = end - at < count ? (size_t)(end - at) : count;
                if (!image_exact(image->from, run.in + skip, to, n)) return 0;
            } else {
                uint32_t size = ecm_out[run.kind], inside = (uint32_t)(skip % size);
                n = size - inside < count ? size - inside : count;
                if (!ecm_sector(ecm, run.in + skip / size * ecm_in[run.kind], run.kind, sector)) return 0;
                memcpy(to, sector + (run.kind == 1 ? 0 : 16) + inside, n);
            }
            at += n; to += n; count -= n;
        }
    }
    return 1;
}

static void ecm_close(Image *image) { free(((Ecm *)image)->runs); }

Image *open_ecm(Image *from) {
    Ecm *ecm = image_make(sizeof *ecm, from);
    Cursor *cursor = ecm != NULL ? calloc(1, sizeof *cursor) : NULL;
    if (cursor == NULL) return image_refuse(ecm);
    cursor->from = from;
    ecm->base.close = ecm_close;
    ecm->base.read = ecm_read;
    for (uint32_t k = 0; k < 256; k++) { uint32_t v = k; for (int b = 0; b < 8; b++) v = v >> 1 ^ (v & 1 ? 0xD8018001u : 0); ecm->edc[k] = v; }
    uint64_t in = 4, out = 0;
    int good = 0;
    for (;;) {
        uint8_t c;
        if (!cursor_byte(cursor, in++, &c)) break;
        uint32_t kind = c & 3;
        uint64_t n = c >> 2 & 31;
        int bits = 5;
        while (c & 0x80 && bits < 33 && cursor_byte(cursor, in++, &c)) { n |= (uint64_t)(c & 0x7f) << bits; bits += 7; }
        if (c & 0x80) break;
        if ((n & 0xffffffff) == 0xffffffff) { good = in + 4 <= from->size; break; }
        if (n >= 0x80000000) break;
        n++;
        if (n > (from->size - in) / ecm_in[kind] || n > (IMAGE_LIMIT - out) / ecm_out[kind]) break;
        if (ecm->count >= MAX_ECM_RUNS) break;
        if (ecm->count == ecm->room) {
            size_t room = ecm->room ? ecm->room * 2 : 1024;
            EcmRun *more = realloc(ecm->runs, room * sizeof *more);
            if (more == NULL) break;
            ecm->runs = more;
            ecm->room = room;
        }
        ecm->runs[ecm->count++] = (EcmRun){in, out, (uint32_t)n, kind};
        in += n * ecm_in[kind];
        out += n * ecm_out[kind];
    }
    free(cursor);
    ecm->base.size = out;
    return good && ecm->count > 0 ? &ecm->base : image_refuse(ecm);
}

/* ---- .pbp with a PlayStation disc ---- */

#define PBP_BLOCK 0x9300u
#define PBP_ENTRIES ((0x100000 - 0x4000) / 32)
typedef struct { Image base; uint64_t data; struct { uint32_t at, size; } blocks[PBP_ENTRIES]; uint8_t packed[PBP_BLOCK]; } Pbp;

static int pbp_load(Image *image, uint64_t index, uint8_t *to) {
    Pbp *pbp = (Pbp *)image;
    uint32_t size = pbp->blocks[index].size;
    uint64_t at = pbp->data + pbp->blocks[index].at;
    if (size == PBP_BLOCK) return image_exact(image->from, at, to, PBP_BLOCK);
    return image_exact(image->from, at, pbp->packed, size) && inflate_block(pbp->packed, size, to, PBP_BLOCK, 0);
}

Image *open_pbp(Image *from) {
    Pbp *pbp = image_make(sizeof *pbp, from);
    if (pbp == NULL) return NULL;
    uint8_t head[40], name[16], four[4], row[32];
    if (!image_exact(from, 0, head, sizeof head)) return image_refuse(pbp);
    uint64_t disc = le32(head + 36);
    if (!image_exact(from, disc, name, 16)) return image_refuse(pbp);
    /* With more discs, the hash is that of the first one. */
    if (memcmp(name, "PSTITLEIMG000000", 16) == 0) {
        if (!image_exact(from, disc + 0x200, four, 4)) return image_refuse(pbp);
        disc += le32(four);
        if (!image_exact(from, disc, name, 16)) return image_refuse(pbp);
    }
    if (memcmp(name, "PSISOIMG0000", 12) != 0) return image_refuse(pbp);
    pbp->data = disc + 0x100000;
    uint64_t count = 0;
    for (; count < PBP_ENTRIES; count++) {
        if (!image_exact(from, disc + 0x4000 + count * 32, row, 32)) return image_refuse(pbp);
        uint32_t size = le16(row + 4);
        if (size == 0) break;
        if (size > PBP_BLOCK) return image_refuse(pbp);
        pbp->blocks[count].at = le32(row);
        pbp->blocks[count].size = size;
    }
    if (count == 0) return image_refuse(pbp);
    pbp->base.size = count * PBP_BLOCK;
    pbp->base.block = PBP_BLOCK;
    pbp->base.load = pbp_load;
    return &pbp->base;
}

/* ---- .gcz ---- */

typedef struct { Image base; uint8_t *table, *packed; uint64_t count, packed_size, data; } Gcz;

static int gcz_load(Image *image, uint64_t index, uint8_t *to) {
    Gcz *gcz = (Gcz *)image;
    uint64_t at = le64(gcz->table + index * 8), end = index + 1 < gcz->count ? le64(gcz->table + index * 8 + 8) & ~(UINT64_C(1) << 63) : gcz->packed_size;
    int plain = at >> 63 != 0;
    at &= ~(UINT64_C(1) << 63);
    if (end < at || end - at > image->block) return 0;
    size_t size = (size_t)(end - at);
    if (!image_exact(image->from, gcz->data + at, gcz->packed, size)) return 0;
    if (mz_adler32(MZ_ADLER32_INIT, gcz->packed, size) != le32(gcz->table + gcz->count * 8 + index * 4)) return 0;
    if (!plain) return inflate_block(gcz->packed, size, to, image->block, 1);
    if (size != image->block) return 0;
    memcpy(to, gcz->packed, size);
    return 1;
}

static void gcz_close(Image *image) { free(((Gcz *)image)->table); free(((Gcz *)image)->packed); }

Image *open_gcz(Image *from) {
    Gcz *gcz = image_make(sizeof *gcz, from);
    if (gcz == NULL) return NULL;
    gcz->base.close = gcz_close;
    uint8_t head[32];
    if (!image_exact(from, 0, head, sizeof head)) return image_refuse(gcz);
    gcz->packed_size = le64(head + 8);
    gcz->base.size = le64(head + 16);
    gcz->base.block = le32(head + 24);
    gcz->count = le32(head + 28);
    if (gcz->base.block < 512 || gcz->base.block > MAX_BLOCK || gcz->base.size > IMAGE_LIMIT || gcz->count == 0 || gcz->count > MAX_TABLE / 12 || gcz->count * 12 > from->size - 32) return image_refuse(gcz);
    if (gcz->count != (gcz->base.size + gcz->base.block - 1) / gcz->base.block) return image_refuse(gcz);
    gcz->data = 32 + gcz->count * 12;
    gcz->table = malloc((size_t)gcz->count * 12 + 1);
    gcz->packed = malloc(gcz->base.block);
    if (gcz->table == NULL || gcz->packed == NULL || !image_exact(from, 32, gcz->table, (size_t)gcz->count * 12)) return image_refuse(gcz);
    gcz->base.load = gcz_load;
    return &gcz->base;
}

/* ---- .ciso of Dolphin and .wbfs: parts of a disc without the unused ones ---- */

typedef struct { Image base; uint64_t part; uint32_t count; uint64_t *places; } Sparse;

static int sparse_read(Image *image, uint64_t at, uint8_t *to, size_t count) {
    Sparse *sparse = (Sparse *)image;
    while (count > 0) {
        uint64_t index = at / sparse->part, skip = at % sparse->part;
        size_t n = sparse->part - skip < count ? (size_t)(sparse->part - skip) : count;
        uint64_t place = sparse->places[index];
        if (place == NO_BLOCK) memset(to, 0, n);
        else if (!image_exact(image->from, place + skip, to, n)) return 0;
        at += n; to += n; count -= n;
    }
    return 1;
}

static void sparse_close(Image *image) { free(((Sparse *)image)->places); }

static Sparse *sparse_make(Image *from, uint64_t part, uint32_t count) {
    Sparse *sparse = image_make(sizeof *sparse, from);
    if (sparse == NULL) return NULL;
    sparse->base.read = sparse_read;
    sparse->base.close = sparse_close;
    sparse->base.size = part * count;
    sparse->part = part;
    sparse->count = count;
    sparse->places = malloc((size_t)count * sizeof(uint64_t) + 1);
    return sparse->places != NULL ? sparse : (Sparse *)image_refuse(sparse);
}

#define CISO_HEAD 0x8000u
Image *open_ciso(Image *from) {
    uint8_t *head = malloc(CISO_HEAD);
    uint32_t part = head != NULL && image_exact(from, 0, head, CISO_HEAD) ? le32(head + 4) : 0;
    Sparse *sparse = NULL;
    if (part >= 0x8000 && part <= (64u << 20)) sparse = sparse_make(from, part, CISO_HEAD - 8);
    else image_close(from);
    uint64_t at = CISO_HEAD;
    if (sparse != NULL) for (uint32_t k = 0; k < sparse->count; k++) {
        sparse->places[k] = head[8 + k] == 1 ? at : NO_BLOCK;
        if (head[8 + k] == 1) at += part;
    }
    free(head);
    return (Image *)sparse;
}

#define WII_SECTORS (143432u * 2)
Image *open_wbfs(Image *from) {
    uint8_t head[512], row[2];
    if (!image_exact(from, 0, head, sizeof head)) return image_refuse(from);
    int hd = head[8], part = head[9];
    if (hd < 9 || hd > 16 || part < 15 || part > 30 || part < hd) return image_refuse(from);
    uint32_t count = WII_SECTORS >> (part - 15), slot = 0;
    while (slot < sizeof head - 12 && head[12 + slot] == 0) slot++;
    if (slot == sizeof head - 12) return image_refuse(from);
    uint64_t sector = UINT64_C(1) << hd, info = (0x100 + (uint64_t)count * 2 + sector - 1) / sector * sector;
    Sparse *sparse = sparse_make(from, UINT64_C(1) << part, count);
    if (sparse == NULL) return NULL;
    for (uint32_t k = 0; k < count; k++) {
        if (!image_exact(from, sector + slot * info + 0x100 + (uint64_t)k * 2, row, 2)) return image_refuse(sparse);
        sparse->places[k] = be16(row) != 0 ? (uint64_t)be16(row) << part : NO_BLOCK;
    }
    return &sparse->base;
}

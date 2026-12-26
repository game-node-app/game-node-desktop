/* `.chd` through libchdr: the bytes of the disc, and its list of tracks. */
#include "image.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libchdr/include/libchdr/chd.h"

#define MAX_TRACKS 99
typedef struct {
    Image base;
    chd_file *chd;
    /* libchdr reads through this place in the file below. */
    uint64_t at;
    uint32_t count;
    ChdTrack tracks[MAX_TRACKS];
} Chd;

static uint64_t file_size(void *p) { return ((Chd *)p)->base.from->size; }
static size_t file_read(void *to, size_t size, size_t count, void *p) {
    Chd *chd = p;
    size_t n = size > 0 ? image_read(chd->base.from, chd->at, to, size * count) : 0;
    chd->at += n;
    return size > 0 ? n / size : 0;
}
static int file_seek(void *p, int64_t at, int from) {
    Chd *chd = p;
    int64_t base = from == SEEK_SET ? 0 : from == SEEK_CUR ? (int64_t)chd->at : (int64_t)chd->base.from->size;
    if (at < -base) return -1;
    chd->at = (uint64_t)(base + at);
    return 0;
}
static int file_close(void *p) { (void)p; return 0; }

static int chd_load(Image *image, uint64_t index, uint8_t *to) { return chd_read(((Chd *)image)->chd, (uint32_t)index, to) == CHDERR_NONE; }

static void chd_end(Image *image) { if (((Chd *)image)->chd != NULL) chd_close(((Chd *)image)->chd); }

/* A number after a name such as `FRAMES:`. */
static uint32_t number_of(const char *text, const char *name) {
    size_t n = strlen(name);
    for (const char *at = text; (at = strstr(at, name)) != NULL; at += n) if (at == text || at[-1] == ' ') return (uint32_t)strtoul(at + n, NULL, 10);
    return 0;
}

static void read_tracks(Chd *chd) {
    static const uint32_t tags[3] = {CDROM_TRACK_METADATA2_TAG, CDROM_TRACK_METADATA_TAG, GDROM_TRACK_METADATA_TAG};
    char text[512];
    while (chd->count < MAX_TRACKS) {
        uint32_t len = 0, k = 0;
        for (; k < 3; k++) if (chd_get_metadata(chd->chd, tags[k], chd->count, text, sizeof text - 1, &len, NULL, NULL) == CHDERR_NONE) break;
        if (k == 3) return;
        text[len < sizeof text ? len : sizeof text - 1] = 0;
        ChdTrack *t = &chd->tracks[chd->count++];
        t->id = number_of(text, "TRACK:");
        t->frames = number_of(text, "FRAMES:");
        t->pregap = number_of(text, "PREGAP:");
        t->pad = number_of(text, "PAD:");
        const char *type = strstr(text, " TYPE:"), *gap = strstr(text, "PGTYPE:");
        if (type != NULL) sscanf(type + 6, "%31s", t->type);
        t->stored_pregap = gap != NULL && gap[7] == 'V';
    }
}

uint32_t chd_tracks(Image *image, const ChdTrack **tracks) {
    if (image->load != chd_load) return 0;
    *tracks = ((Chd *)image)->tracks;
    return ((Chd *)image)->count;
}

Image *open_chd(Image *from) {
    static const core_file_callbacks calls = {file_size, file_read, file_close, file_seek};
    Chd *chd = image_make(sizeof *chd, from);
    if (chd == NULL) return NULL;
    chd->base.close = chd_end;
    /* A file that needs another one for its data is refused here. */
    if (chd_open_core_file_callbacks(&calls, chd, CHD_OPEN_READ, NULL, &chd->chd) != CHDERR_NONE) { chd->chd = NULL; return image_refuse(chd); }
    const chd_header *header = chd_get_header(chd->chd);
    if (header->hunkbytes == 0 || header->hunkbytes > (64u << 20) || header->logicalbytes > IMAGE_LIMIT || header->logicalbytes > (uint64_t)header->totalhunks * header->hunkbytes) return image_refuse(chd);
    chd->base.size = header->logicalbytes;
    chd->base.block = header->hunkbytes;
    chd->base.load = chd_load;
    read_tracks(chd);
    return &chd->base;
}

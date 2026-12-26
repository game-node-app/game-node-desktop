/* Opens one track of a disc: from `.cue`, `.gdi`, `.ccd` with `.img`, `.mds` with `.mdf`, `.chd` or a plain image.
 * rcheevos has a reader for some of these, but it trusts the text of the list. The numbers here follow its rules. */
#include "disc.h"

#include "image.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define same_start _strnicmp
#else
#include <strings.h>
#define same_start strncasecmp
#endif

typedef struct {
    uint32_t id, session;
    int data;
    /* The number of its first stored sector on the disc, how many of the first ones are the gap before the track, and its
     * length when known. */
    uint32_t start, gap, sectors;
    /* The place of the first stored sector in the file, and the step to the next one. */
    uint64_t at;
    uint32_t step;
    /* How a sector is stored, when its first bytes do not tell. */
    uint32_t size, header, payload;
    /* The file of the track, when the list names one for each. */
    char *file;
} Listed;

typedef struct { Image *image; Listed track; } Track;

/* ---- Lists of tracks ---- */

#define MAX_LIST 128
typedef struct { Listed rows[MAX_LIST]; uint32_t count; } List;

static Listed *list_add(List *list) {
    if (list->count == MAX_LIST) return NULL;
    Listed *t = &list->rows[list->count++];
    memset(t, 0, sizeof *t);
    t->session = 1;
    return t;
}

/* The bytes of a sector that belong to the game, for each kind of track. */
static void set_kind(Listed *t, uint32_t size, uint32_t mode) {
    t->data = mode != 0;
    t->size = size;
    t->payload = mode == 0 ? 2352 : 2048;
    t->header = mode == 0 || size == 2048 ? 0 : size == 2336 ? 8 : mode == 1 ? 16 : 24;
}

#define CHD_FRAME 2448u
static int list_chd(Image *image, List *list) {
    const ChdTrack *tracks;
    uint32_t count = chd_tracks(image, &tracks);
    uint64_t frame = 0;
    uint32_t sector = 0;
    for (uint32_t k = 0; k < count; k++) {
        const ChdTrack *c = &tracks[k];
        Listed *t = list_add(list);
        if (t == NULL) return 0;
        t->id = c->id;
        const char *type = c->type;
        uint32_t mode = strncmp(type, "MODE1", 5) == 0 ? 1 : strncmp(type, "MODE2", 5) == 0 ? 2 : 0;
        uint32_t size = strstr(type, "RAW") != NULL || strstr(type, "2352") != NULL || mode == 0 ? 2352 : strcmp(type, "MODE2") == 0 || strstr(type, "2336") != NULL || strstr(type, "FORM_MIX") != NULL ? 2336 : 2048;
        set_kind(t, size, mode);
        uint32_t stored = c->stored_pregap ? c->pregap : 0;
        if (stored > c->frames) return 0;
        /* A gap that is not in the file still counts on the disc, but the numbers start at the first track. */
        if (!c->stored_pregap && k > 0) sector += c->pregap;
        t->start = sector;
        t->gap = stored;
        t->sectors = c->frames - stored - (c->pad < c->frames - stored ? c->pad : 0);
        t->at = frame * CHD_FRAME;
        t->step = CHD_FRAME;
        sector += c->frames;
        frame += ((uint64_t)c->frames + 3) / 4 * 4;
    }
    return count > 0;
}

/* One line of an ini file at a time, without the spaces around it. */
static int next_line(const char **text, char *line, size_t room) {
    while (**text == '\r' || **text == '\n' || **text == ' ' || **text == '\t') (*text)++;
    if (**text == 0) return 0;
    size_t n = strcspn(*text, "\r\n"), keep = n < room ? n : room - 1;
    memcpy(line, *text, keep);
    while (keep > 0 && (line[keep - 1] == ' ' || line[keep - 1] == '\t')) keep--;
    line[keep] = 0;
    *text += n;
    return 1;
}

/* The whole text of a list, which the caller frees. */
static char *read_text(const char *path) {
    Image *file = image_raw(path);
    char *text = file != NULL && file->size < (1u << 20) ? calloc(1, (size_t)file->size + 1) : NULL;
    if (text != NULL && !image_exact(file, 0, text, (size_t)file->size)) { free(text); text = NULL; }
    image_close(file);
    return text;
}

/* The path of a file that a list names. Its folder is the one of the list. */
static char *path_beside(const char *path, const char *name, size_t len) {
    size_t folder = 0;
    for (size_t k = 0; path[k]; k++) if (path[k] == '/' || path[k] == '\\') folder = k + 1;
    char *out = calloc(1, folder + len + 1);
    if (out == NULL) return NULL;
    memcpy(out, path, folder);
    memcpy(out + folder, name, len);
    return out;
}

/* The next word of a line, or what is between quotes. Its length; `line` goes on after it. */
static size_t next_word(const char **line, const char **word) {
    *line += strspn(*line, " \t");
    char stop = **line == '"' ? '"' : 0;
    if (stop) (*line)++;
    *word = *line;
    size_t n = stop ? strcspn(*line, "\"") : strcspn(*line, " \t");
    *line += n;
    if (stop && **line == '"') (*line)++;
    return n;
}

static uint64_t file_size(const char *path) {
    Image *image = image_open(path);
    uint64_t size = image != NULL ? image->size : 0;
    image_close(image);
    return size;
}

static int list_cue(const char *path, List *list) {
    char *text = read_text(path), line[1024];
    if (text == NULL) return 0;
    const char *at = text;
    char *file = NULL;
    /* `before` is the number of sectors in the files before this one. The rest is for the last track. */
    uint32_t before = 0, session = 1, last_first = 0;
    uint64_t size = 0;
    Listed *track = NULL;
    int good = 1, indexed = 1, same_file = 0;
    while (good && next_line(&at, line, sizeof line)) {
        const char *rest = line, *word;
        size_t n = next_word(&rest, &word);
        if (n == 4 && same_start(word, "FILE", 4) == 0) {
            if (file != NULL && track != NULL) {
                uint64_t left = size > track->at ? (size - track->at) / track->step : 0;
                if (track->sectors == 0) track->sectors = (uint32_t)left;
                before += last_first + (uint32_t)left;
            }
            free(file);
            n = next_word(&rest, &word);
            file = path_beside(path, word, n);
            size = file != NULL ? file_size(file) : 0;
            same_file = 0;
            last_first = 0;
        } else if (n == 5 && same_start(word, "TRACK", 5) == 0) {
            uint64_t from = track != NULL && same_file ? track->at : 0;
            uint32_t step = track != NULL && same_file ? track->step : 0;
            if (file == NULL || !indexed || (track = list_add(list)) == NULL) { good = 0; break; }
            track->id = (uint32_t)strtoul(rest, NULL, 10);
            next_word(&rest, &word);
            n = next_word(&rest, &word);
            uint32_t mode = n >= 5 && same_start(word, "MODE", 4) == 0 ? (word[4] == '1' ? 1 : 2) : 0;
            uint32_t bytes = mode != 0 && n > 6 ? (uint32_t)strtoul(word + 6, NULL, 10) : 2352;
            if (bytes != 2048 && bytes != 2336 && bytes != 2352 && bytes != 2448) bytes = 2352;
            set_kind(track, bytes == 2448 ? 2352 : bytes, mode);
            track->step = bytes;
            track->session = session;
            /* Its place in the file follows from the first index. */
            track->at = from;
            track->gap = step;
            track->file = strdup(file);
            indexed = 0;
        } else if (n == 5 && same_start(word, "INDEX", 5) == 0 && track != NULL) {
            unsigned number = 0, m = 0, s = 0, f = 0;
            if (sscanf(rest, "%u %u:%u:%u", &number, &m, &s, &f) != 4 || m > 999 || s > 59 || f > 74) continue;
            uint32_t sector = (m * 60 + s) * 75 + f;
            if (!indexed) {
                if (sector < last_first) { good = 0; break; }
                uint32_t step = track->gap, length = sector - last_first;
                if (step != 0 && list->count > 1) list->rows[list->count - 2].sectors = length;
                track->at = step != 0 ? track->at + (uint64_t)length * step : (uint64_t)sector * track->step;
                track->start = before + sector;
                track->gap = 0;
                last_first = sector;
                indexed = same_file = 1;
            }
            if (number == 1 && sector >= last_first) track->gap = sector - last_first;
        } else if (n == 3 && same_start(word, "REM", 3) == 0) {
            n = next_word(&rest, &word);
            if (n == 7 && same_start(word, "SESSION", 7) == 0) session = (uint32_t)strtoul(rest, NULL, 10);
        }
    }
    if (good && track != NULL && size > track->at) track->sectors = (uint32_t)((size - track->at) / track->step);
    free(file);
    free(text);
    return good && indexed && list->count > 0;
}

static int list_gdi(const char *path, List *list) {
    char *text = read_text(path), line[1024];
    if (text == NULL) return 0;
    const char *at = text;
    int good = next_line(&at, line, sizeof line);
    while (good && next_line(&at, line, sizeof line)) {
        unsigned id = 0, sector = 0, kind = 0, size = 0;
        int used = 0;
        if (sscanf(line, "%u %u %u %u%n", &id, &sector, &kind, &size, &used) != 4) continue;
        const char *rest = line + used, *word;
        size_t n = next_word(&rest, &word);
        Listed *t = n > 0 && (size == 2048 || size == 2336 || size == 2352) ? list_add(list) : NULL;
        if (t == NULL || (t->file = path_beside(path, word, n)) == NULL) { good = 0; break; }
        t->id = id;
        t->start = sector;
        t->step = size;
        set_kind(t, size, kind == 4 ? 1 : 0);
        t->sectors = (uint32_t)(file_size(t->file) / size);
    }
    free(text);
    return good && list->count > 0;
}

static int list_ccd(const char *path, List *list) {
    char *text = read_text(path);
    if (text == NULL) return 0;
    const char *at = text;
    char line[256];
    long point = 0, control = 0, sector = 0, session = 1;
    int entry = 0, more = 1;
    while (more) {
        more = next_line(&at, line, sizeof line);
        if (!more || line[0] == '[') {
            if (entry && point >= 1 && point <= 99 && sector >= 0) {
                Listed *t = list_add(list);
                if (t == NULL) break;
                t->id = (uint32_t)point;
                t->session = (uint32_t)session;
                set_kind(t, 2352, control & 4 ? 1 : 0);
                t->start = (uint32_t)sector;
                t->at = (uint64_t)sector * 2352;
                t->step = 2352;
            }
            entry = more && strncmp(line, "[Entry ", 7) == 0;
            point = control = 0;
            sector = -1;
            session = 1;
        } else if (entry) {
            char *is = strchr(line, '=');
            if (is == NULL) continue;
            *is++ = 0;
            long v = strtol(is, NULL, 0);
            if (strcmp(line, "Session") == 0) session = v;
            else if (strcmp(line, "Point") == 0) point = v;
            else if (strcmp(line, "Control") == 0) control = v;
            else if (strcmp(line, "PLBA") == 0) sector = v;
        }
    }
    free(text);
    return list->count > 0;
}

static int list_mds(const char *path, List *list) {
    Image *file = image_raw(path);
    if (file == NULL) return 0;
    uint8_t head[0x58], session[24], block[80];
    int good = image_exact(file, 0, head, sizeof head) && memcmp(head, "MEDIA DESCRIPTOR", 16) == 0;
    uint32_t sessions = good ? le16(head + 0x14) : 0;
    for (uint32_t s = 0; good && s < sessions; s++) {
        if (!image_exact(file, le32(head + 0x50) + (uint64_t)s * 24, session, 24)) { good = 0; break; }
        for (uint32_t b = 0; b < session[10]; b++) {
            if (!image_exact(file, le32(session + 20) + (uint64_t)b * 80, block, 80)) { good = 0; break; }
            if (block[4] < 1 || block[4] > 99) continue;
            Listed *t = list_add(list);
            if (t == NULL) { good = 0; break; }
            t->id = block[4];
            t->session = s + 1;
            t->step = le16(block + 16);
            /* The low bits tell the mode; a sector can have 96 more bytes of subcode. */
            uint32_t kind = block[0] & 7, size = block[1] != 0 && t->step >= 96 ? t->step - 96 : t->step;
            set_kind(t, size, kind == 1 ? 0 : kind == 2 ? 1 : 2);
            t->start = le32(block + 0x24);
            t->at = le64(block + 0x28);
            if (t->step < 2048 || t->at > IMAGE_LIMIT) good = 0;
        }
    }
    image_close(file);
    return good && list->count > 0;
}

/* ---- One track ---- */

static const uint8_t sync[12] = {0, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 0};

static uint32_t bcd(uint8_t v) { return (v >> 4) * 10u + (v & 15u); }

/* The table of contents is in sector 16 of a track with files. Its first bytes tell how the sectors are stored, also when
 * the list says something else. */
static void look(Image *image, Listed *t, int may_lie) {
    const uint32_t steps[3] = {t->step, 2352, 2048};
    for (int k = 0; k < (may_lie ? 3 : 1); k++) {
        uint8_t head[32];
        if (!image_exact(image, t->at + (16 + (uint64_t)t->gap) * steps[k], head, sizeof head)) continue;
        if (steps[k] != 2048 && memcmp(head, sync, 12) == 0) {
            t->step = steps[k];
            t->size = 2352;
            t->payload = 2048;
            t->header = memcmp(head + 25, "CD001", 5) == 0 ? 24 : 16;
            uint32_t number = (bcd(head[12]) * 60 + bcd(head[13])) * 75 + bcd(head[14]);
            if (number >= 150 + 16 + t->gap) t->start = number - 150 - 16 - t->gap;
            return;
        }
        if (steps[k] == 2048 && memcmp(head + 1, "CD001", 5) == 0) { t->step = 2048; set_kind(t, 2048, 1); return; }
    }
}

/* A file without a list has one track. */
static int whole(Image *image, Listed *t) {
    /* The third one is a raw sector with its subcode. */
    static const uint32_t steps[3] = {2352, 2048, 2448};
    uint8_t head[32];
    t->id = t->session = 1;
    for (int k = 0; k < 3; k++) {
        t->step = steps[k];
        if (!image_exact(image, 16 * (uint64_t)t->step, head, sizeof head)) continue;
        if (t->step == 2048 ? memcmp(head + 1, "CD001", 5) != 0 : memcmp(head, sync, 12) != 0) continue;
        set_kind(t, t->step == 2048 ? 2048 : 2352, 1);
        look(image, t, 0);
        return 1;
    }
    /* No table of contents: only the size can tell. */
    if (image->size % 2352 == 0) { t->step = 2352; set_kind(t, 2352, 2); return 1; }
    if (image->size % 2048 == 0) { t->step = 2048; set_kind(t, 2048, 1); return 1; }
    if (image->size % 2336 == 0) { t->step = 2336; set_kind(t, 2336, 2); return 1; }
    return 0;
}

static const Listed *choose(List *list, uint32_t track, uint64_t end) {
    const Listed *best = NULL;
    uint64_t most = 0;
    for (uint32_t k = 0; k < list->count; k++) {
        Listed *t = &list->rows[k];
        if (track == t->id || (track == RC_HASH_CDTRACK_FIRST_DATA && t->data) || (track == RC_HASH_CDTRACK_FIRST_OF_SECOND_SESSION && t->session == 2)) return t;
        if (track == RC_HASH_CDTRACK_LAST) best = t;
        if (track == RC_HASH_CDTRACK_LARGEST && t->data) {
            uint64_t next = k + 1 < list->count ? list->rows[k + 1].at : end;
            uint64_t sectors = t->sectors > 0 ? t->sectors : next > t->at ? (next - t->at) / t->step : 0;
            if (best == NULL || sectors > most) { best = t; most = sectors; }
        }
    }
    return best;
}

/* The image beside a list of tracks: the same name with another extension. */
static Image *beside(const char *path, const char *small, const char *large) {
    size_t n = strlen(path);
    char *name = malloc(n + 1);
    Image *image = NULL;
    if (name == NULL) return NULL;
    memcpy(name, path, n + 1);
    memcpy(name + n - 3, small, 3);
    if ((image = image_raw(name)) == NULL) { memcpy(name + n - 3, large, 3); image = image_raw(name); }
    free(name);
    return image;
}

static void *open_track(const char *unused, uint32_t number, const rc_hash_iterator_t *iterator) {
    (void)unused;
    const char *path = iterator->userdata;
    Track *t = calloc(1, sizeof *t);
    List *list = calloc(1, sizeof *list);
    if (t == NULL || list == NULL) { free(t); free(list); return NULL; }
    if (number == 0) number = RC_HASH_CDTRACK_LARGEST;
    int listed = 1, files = has_extension(path, "cue") || has_extension(path, "gdi");
    const ChdTrack *rows;
    if (has_extension(path, "cue")) listed = list_cue(path, list) ? 1 : -1;
    else if (has_extension(path, "gdi")) listed = list_gdi(path, list) ? 1 : -1;
    else if (has_extension(path, "ccd")) { listed = list_ccd(path, list) ? 1 : -1; t->image = beside(path, "img", "IMG"); }
    else if (has_extension(path, "mds")) { listed = list_mds(path, list) ? 1 : -1; t->image = beside(path, "mdf", "MDF"); }
    else {
        t->image = image_open(path);
        listed = t->image == NULL || chd_tracks(t->image, &rows) == 0 ? 0 : list_chd(t->image, list) ? 1 : -1;
    }
    int good = 0;
    if (listed == 1) {
        const Listed *row = choose(list, number, t->image != NULL ? t->image->size : 0);
        if (row != NULL) {
            t->track = *row;
            if (files && row->file != NULL) t->image = image_open(row->file);
            good = t->image != NULL;
            if (good && row->data) look(t->image, &t->track, files);
        }
    } else if (listed == 0) good = t->image != NULL && (number <= 1 || number > 99) && whole(t->image, &t->track);
    for (uint32_t k = 0; k < list->count; k++) free(list->rows[k].file);
    free(list);
    t->track.file = NULL;
    if (good) return t;
    image_close(t->image);
    free(t);
    return NULL;
}

static size_t read_sector(void *handle, uint32_t sector, void *to, size_t count) {
    Track *t = handle;
    if (sector < t->track.start) return 0;
    uint64_t at = t->track.at + (uint64_t)(sector - t->track.start) * t->track.step + t->track.header;
    size_t total = 0;
    while (count > 0) {
        size_t want = count < t->track.payload ? count : t->track.payload, n = image_read(t->image, at, (uint8_t *)to + total, want);
        total += n;
        if (n < want) break;
        count -= n;
        at += t->track.step;
    }
    return total;
}

static void close_track(void *handle) {
    Track *t = handle;
    if (t == NULL) return;
    image_close(t->image);
    free(t);
}

static uint32_t first_sector(void *handle) {
    Track *t = handle;
    return t->track.start + t->track.gap;
}

void disc_reader(rc_hash_cdreader_t *reader) {
    memset(reader, 0, sizeof *reader);
    reader->open_track_iterator = open_track;
    reader->read_sector = read_sector;
    reader->close_track = close_track;
    reader->first_track_sector = first_sector;
}

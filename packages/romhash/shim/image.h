/* A game file as the plain image that is inside it. Every reader gives the same three things: the size, bytes at
 * any place, and an end. The files are untrusted: a reader checks each number before it uses it. */
#ifndef GN_IMAGE_H
#define GN_IMAGE_H

#include <stddef.h>
#include <stdint.h>

/* The numbers of RetroAchievements for the consoles that need a rule here. */
#define CONSOLE_PLAYSTATION 12
#define CONSOLE_GAMECUBE 16
#define CONSOLE_WII 19
#define CONSOLE_ARCADE 27
#define CONSOLE_PSP 41
#define CONSOLE_PC_ENGINE_CD 76

/* No game is larger than this, so a larger size is a damaged file. */
#define IMAGE_LIMIT (UINT64_C(1) << 40)
#define NO_BLOCK UINT64_MAX

typedef struct Image Image;
struct Image {
    uint64_t size;
    /* Reads bytes that are all inside the image. 0 when the file is damaged. */
    int (*read)(Image *image, uint64_t at, uint8_t *to, size_t count);
    /* Frees what the reader keeps. The file below and the held block are freed by `image_close`. */
    void (*close)(Image *image);
    Image *from;

    /* For readers that work with whole blocks: they set `block` and `load` in place of `read`. */
    uint32_t block;
    int (*load)(Image *image, uint64_t index, uint8_t *to);
    uint8_t *held;
    uint64_t held_index;
};

/* 1 after a file broke its own rules. The hash of such a file is not used. */
extern int image_damaged;
/* The console and the file name extensions of its games, `|` between them. They choose the reader and the file in an archive. */
extern uint32_t image_console;
extern const char *image_extensions;

/* Opens a file as its plain image, or gives NULL. */
Image *image_open(const char *path);
void image_close(Image *image);
/* The number of bytes read; fewer at the end, 0 when the file is damaged. */
size_t image_read(Image *image, uint64_t at, void *to, size_t count);
/* 1 when all bytes were read. */
int image_exact(Image *image, uint64_t at, void *to, size_t count);

/* For the readers: zeroed memory for `size` bytes that start with an `Image`; the file below belongs to it then. */
void *image_make(size_t size, Image *from);
/* The file as it is. */
Image *image_raw(const char *path);
/* Bytes in memory, which the image frees. */
Image *image_memory(uint8_t *data, uint64_t size);
/* Closes a reader that could not start. */
Image *image_refuse(void *image);

/* Each of these takes the file below when it can read it; otherwise it closes it and answers NULL. */
Image *open_gz(Image *from);
Image *open_cso(Image *from);
Image *open_ecm(Image *from);
Image *open_pbp(Image *from);
Image *open_gcz(Image *from);
Image *open_ciso(Image *from);
Image *open_wbfs(Image *from);
Image *open_wia(Image *from);
Image *open_zip(Image *from);
Image *open_7z(Image *from);
Image *open_chd(Image *from);

/* The track list of a `.chd`, or 0 when it has none. Kept by the image. */
typedef struct {
    uint32_t id, frames, pregap, pad;
    int stored_pregap;
    char type[32];
} ChdTrack;
uint32_t chd_tracks(Image *image, const ChdTrack **tracks);

int inflate_block(const uint8_t *from, size_t size, uint8_t *to, size_t want, int zlib);
int lz4_block(const uint8_t *from, size_t size, uint8_t *to, size_t want);

int has_extension(const char *path, const char *extension);
/* 1 when the extension of a file name is in a list with `|` between its parts. */
int extension_in(const char *name, const char *list);
/* Resolves a relative entry from a manifest (.m3u, .cue, .gdi) strictly inside the manifest's directory.
 * Rejects absolute paths, drive letters, UNC paths, `..`, symlinks, and non-regular files. Caller frees. */
char *image_beside(const char *manifest_path, const char *entry, size_t entry_len);

static inline uint32_t le16(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8; }
static inline uint32_t le32(const uint8_t *p) { return le16(p) | le16(p + 2) << 16; }
static inline uint64_t le64(const uint8_t *p) { return le32(p) | (uint64_t)le32(p + 4) << 32; }
static inline uint32_t be16(const uint8_t *p) { return (uint32_t)p[0] << 8 | p[1]; }
static inline uint32_t be32(const uint8_t *p) { return be16(p) << 16 | be16(p + 2); }
static inline uint64_t be64(const uint8_t *p) { return (uint64_t)be32(p) << 32 | be32(p + 4); }

#endif

/* The hash of a game file with the rules of RetroAchievements. rcheevos has the rules; every file that it opens goes
 * through the readers of `image.h`. */
#include "disc.h"
#include "image.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { Image *image; int64_t at; } File;

/* rcheevos opens one file only: the game. */
static const char *game;
static void *file_open(const char *unused) {
    (void)unused;
    File *file = calloc(1, sizeof *file);
    if (file != NULL && (file->image = image_open(game)) != NULL) return file;
    free(file);
    return NULL;
}
static void file_seek(void *handle, int64_t offset, int origin) {
    File *file = handle;
    int64_t at = offset + (origin == SEEK_CUR ? file->at : origin == SEEK_END ? (int64_t)file->image->size : 0);
    file->at = at < 0 ? 0 : at;
}
static int64_t file_tell(void *handle) { return ((File *)handle)->at; }
static size_t file_read(void *handle, void *to, size_t count) {
    File *file = handle;
    size_t n = image_read(file->image, (uint64_t)file->at, to, count);
    file->at += (int64_t)n;
    /* Some rules do not look at the count, so what is missing must not be old memory. */
    if (n < count) memset((uint8_t *)to + n, 0, count - n);
    return n;
}
static void file_close(void *handle) { image_close(((File *)handle)->image); free(handle); }

static void use(uint32_t console, const char *extensions) {
    image_console = console;
    image_extensions = extensions;
    image_damaged = 0;
}

/* The first file that a `.m3u` names, or NULL. */
static char *first_of_list(const char *path) {
    Image *list = image_raw(path);
    char text[4096] = {0};
    if (list == NULL) return NULL;
    size_t n = image_read(list, 0, text, sizeof text - 1);
    image_close(list);
    text[n] = 0;
    char *at = memcmp(text, "\xef\xbb\xbf", 3) == 0 ? text + 3 : text;
    for (; *at; at += strcspn(at, "\r\n"), at += strspn(at, "\r\n")) {
        size_t skip = strspn(at, " \t");
        at += skip;
        size_t len = strcspn(at, "\r\n");
        if (len == 0 || at[0] == '#') continue;
        while (len > 0 && (at[len - 1] == ' ' || at[len - 1] == '\t')) len--;
        at[len] = 0;
        /* Some lists were made on the other system. */
        int full = at[0] == '/' || at[0] == '\\' || (at[0] != 0 && at[1] == ':');
        size_t folder = 0;
        for (size_t k = 0; !full && path[k]; k++) if (path[k] == '/' || path[k] == '\\') folder = k + 1;
#ifndef _WIN32
        for (char *c = at; !full && *c; c++) if (*c == '\\') *c = '/';
#endif
        char *out = malloc(folder + len + 1);
        if (out == NULL) return NULL;
        memcpy(out, path, folder);
        memcpy(out + folder, at, len + 1);
        return out;
    }
    return NULL;
}

/* The app calls these two. A text comes with its length and has a zero at its end. */

/* Writes the hash as 32 letters and a zero. 0 when there is one, 1 when the file gives none. */
int32_t gnromhash_hash(uint32_t console, const char *path, uint64_t path_len, const char *extensions, uint64_t extensions_len, char *out, uint64_t out_len) {
    (void)path_len; (void)extensions_len;
    if (out_len < 33) return 1;
    use(console, extensions);
    /* The hash of an arcade game is that of its name, so nothing else would notice that the file is gone. */
    if (console == CONSOLE_ARCADE) {
        Image *file = image_raw(path);
        if (file == NULL) return 1;
        image_close(file);
    }
    char *first = NULL;
    if (has_extension(path, "m3u")) {
        first = first_of_list(path);
        if (first == NULL || has_extension(first, "m3u")) { free(first); return 1; }
        path = first;
    }
    /* rcheevos looks at the name for its extension, and for an arcade game. It reads a few letters before a short one, so
     * the name gets a start. For PC Engine CD it knows a disc by two extensions, and takes another file for a cartridge. */
    size_t len = strlen(path);
    char *name = malloc(len + 9);
    if (name == NULL) { free(first); return 1; }
    memcpy(name, "////////", 8);
    memcpy(name + 8, path, len + 1);
    if (console == CONSOLE_PC_ENGINE_CD && extension_in(path, "ccd|mds")) memcpy(name + 8 + len - 3, "chd", 3);
    game = path;
    rc_hash_iterator_t it;
    rc_hash_initialize_iterator(&it, name, NULL, 0);
    memset(&it.callbacks, 0, sizeof it.callbacks);
    it.callbacks.filereader = (rc_hash_filereader_t){file_open, file_seek, file_tell, file_read, file_close};
    disc_reader(&it.callbacks.cdreader);
    it.userdata = (void *)(uintptr_t)path;
    char hash[33] = {0};
    int made = rc_hash_generate(hash, console, &it) && !image_damaged && strlen(hash) == 32;
    rc_hash_destroy_iterator(&it);
    free(name);
    free(first);
    if (made) memcpy(out, hash, 33);
    return made ? 0 : 1;
}

/* For the tests: bytes of the plain image. The count, or -1 when the file cannot be read. */
int64_t gnromhash_read(uint32_t console, const char *path, uint64_t path_len, const char *extensions, uint64_t extensions_len, uint64_t at, uint8_t *out, uint64_t count) {
    (void)path_len; (void)extensions_len;
    use(console, extensions);
    Image *image = image_open(path);
    if (image == NULL) return -1;
    size_t n = image_read(image, at, out, (size_t)count);
    image_close(image);
    return image_damaged ? -1 : (int64_t)n;
}

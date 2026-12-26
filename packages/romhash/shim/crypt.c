/* SHA-1 (FIPS 180-4) and the encryption of AES-128 (FIPS 197). */
#include "crypt.h"

#include <string.h>

static uint32_t left(uint32_t v, int n) { return v << n | v >> (32 - n); }

static void sha1_block(uint32_t h[5], const uint8_t *p) {
    uint32_t w[80];
    for (int k = 0; k < 16; k++) w[k] = (uint32_t)p[k * 4] << 24 | (uint32_t)p[k * 4 + 1] << 16 | (uint32_t)p[k * 4 + 2] << 8 | p[k * 4 + 3];
    for (int k = 16; k < 80; k++) w[k] = left(w[k - 3] ^ w[k - 8] ^ w[k - 14] ^ w[k - 16], 1);
    uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
    for (int k = 0; k < 80; k++) {
        uint32_t f = k < 20 ? (b & c) | (~b & d) : k < 40 ? b ^ c ^ d : k < 60 ? (b & c) | (b & d) | (c & d) : b ^ c ^ d;
        uint32_t t = left(a, 5) + f + e + w[k] + (k < 20 ? 0x5a827999u : k < 40 ? 0x6ed9eba1u : k < 60 ? 0x8f1bbcdcu : 0xca62c1d6u);
        e = d; d = c; c = left(b, 30); b = a; a = t;
    }
    h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e;
}

void sha1(const uint8_t *data, size_t size, uint8_t out[20]) {
    uint32_t h[5] = {0x67452301u, 0xefcdab89u, 0x98badcfeu, 0x10325476u, 0xc3d2e1f0u};
    size_t at = 0;
    for (; size - at >= 64; at += 64) sha1_block(h, data + at);
    uint8_t last[128] = {0};
    size_t rest = size - at, room = rest < 56 ? 64 : 128;
    memcpy(last, data + at, rest);
    last[rest] = 0x80;
    for (int k = 0; k < 8; k++) last[room - 1 - k] = (uint8_t)((uint64_t)size * 8 >> (8 * k));
    sha1_block(h, last);
    if (room == 128) sha1_block(h, last + 64);
    for (int k = 0; k < 20; k++) out[k] = (uint8_t)(h[k / 4] >> (24 - 8 * (k % 4)));
}

static uint8_t box[256];
static uint32_t round_table[4][256];

static void aes_tables(void) {
    if (box[0] != 0) return;
    /* Every number but 0 is a power of 3 in the field, and the power 255 - n of 3 is its inverse. */
    uint8_t power[256], log[256] = {0}, v = 1;
    for (int k = 0; k < 256; k++) { power[k] = v; if (k < 255) log[v] = (uint8_t)k; v = (uint8_t)(v ^ v << 1 ^ (v & 0x80 ? 0x1b : 0)); }
    for (int k = 0; k < 256; k++) {
        uint8_t i = k == 0 ? 0 : power[(255 - log[k]) % 255], s = 0x63;
        for (int n = 0; n < 5; n++) s ^= (uint8_t)(i << n | i >> (8 - n));
        box[k] = s;
        uint8_t twice = (uint8_t)(s << 1 ^ (s & 0x80 ? 0x1b : 0));
        uint32_t row = (uint32_t)twice << 24 | (uint32_t)s << 16 | (uint32_t)s << 8 | (uint8_t)(twice ^ s);
        for (int n = 0; n < 4; n++) round_table[n][k] = n == 0 ? row : row >> (8 * n) | row << (32 - 8 * n);
    }
}

static uint32_t word(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static uint32_t boxed(uint32_t v) { return (uint32_t)box[v >> 24] << 24 | (uint32_t)box[v >> 16 & 255] << 16 | (uint32_t)box[v >> 8 & 255] << 8 | box[v & 255]; }

void aes_key(AesKey *key, const uint8_t bytes[16]) {
    aes_tables();
    uint32_t *w = key->words, extra = 1;
    for (int k = 0; k < 4; k++) w[k] = word(bytes + k * 4);
    for (int k = 4; k < 44; k++) {
        uint32_t t = w[k - 1];
        if (k % 4 == 0) { t = boxed(left(t, 8)) ^ extra << 24; extra = extra << 1 ^ (extra & 0x80 ? 0x11b : 0); }
        w[k] = w[k - 4] ^ t;
    }
}

void aes_encrypt(const AesKey *key, const uint8_t start[16], uint8_t *data, size_t size) {
    uint32_t s[4], t[4];
    for (int k = 0; k < 4; k++) s[k] = word(start + k * 4);
    for (; size >= 16; size -= 16, data += 16) {
        const uint32_t *w = key->words;
        for (int k = 0; k < 4; k++) s[k] ^= word(data + k * 4) ^ w[k];
        for (int n = 1; n < 10; n++) {
            w += 4;
            for (int k = 0; k < 4; k++) t[k] = round_table[0][s[k] >> 24] ^ round_table[1][s[(k + 1) % 4] >> 16 & 255] ^ round_table[2][s[(k + 2) % 4] >> 8 & 255] ^ round_table[3][s[(k + 3) % 4] & 255] ^ w[k];
            memcpy(s, t, sizeof s);
        }
        w += 4;
        for (int k = 0; k < 4; k++) t[k] = ((uint32_t)box[s[k] >> 24] << 24 | (uint32_t)box[s[(k + 1) % 4] >> 16 & 255] << 16 | (uint32_t)box[s[(k + 2) % 4] >> 8 & 255] << 8 | box[s[(k + 3) % 4] & 255]) ^ w[k];
        for (int k = 0; k < 4; k++) { s[k] = t[k]; for (int b = 0; b < 4; b++) data[k * 4 + b] = (uint8_t)(t[k] >> (24 - 8 * b)); }
    }
}

/* SHA-1 and AES-128, which the sectors of a Wii partition need. */
#ifndef GN_CRYPT_H
#define GN_CRYPT_H
#include <stddef.h>
#include <stdint.h>

void sha1(const uint8_t *data, size_t size, uint8_t out[20]);

typedef struct { uint32_t words[44]; } AesKey;
void aes_key(AesKey *key, const uint8_t bytes[16]);
/* CBC over whole blocks, in place. */
void aes_encrypt(const AesKey *key, const uint8_t start[16], uint8_t *data, size_t size);
#endif

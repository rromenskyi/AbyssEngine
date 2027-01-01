// The hash function of FIPS 180-4
#include "Sha256.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define BLOCK_SIZE  64
#define LENGTH_SIZE 8

static const uint32_t round_constants[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};

typedef struct Sha256 {
    uint32_t state[8];
    uint64_t size;
    uint8_t  block[BLOCK_SIZE];
} Sha256;

static uint32_t Sha256__Rotate(uint32_t value, int count) { return (value >> count) | (value << (32 - count)); }

static void Sha256__AddBlock(Sha256 *hash) {
    uint32_t words[64];
    uint32_t s[8];
    for (int i = 0; i < 16; i++) {
        const uint8_t *bytes = &hash->block[i * 4];
        words[i] = ((uint32_t)bytes[0] << 24) | ((uint32_t)bytes[1] << 16) | ((uint32_t)bytes[2] << 8) | bytes[3];
    }
    for (int i = 16; i < 64; i++) {
        const uint32_t a = words[i - 15];
        const uint32_t b = words[i - 2];
        words[i]         = words[i - 16] + (Sha256__Rotate(a, 7) ^ Sha256__Rotate(a, 18) ^ (a >> 3)) + words[i - 7] +
                   (Sha256__Rotate(b, 17) ^ Sha256__Rotate(b, 19) ^ (b >> 10));
    }
    memcpy(s, hash->state, sizeof(s));
    for (int i = 0; i < 64; i++) {
        const uint32_t first = s[7] + (Sha256__Rotate(s[4], 6) ^ Sha256__Rotate(s[4], 11) ^ Sha256__Rotate(s[4], 25)) +
                               ((s[4] & s[5]) ^ (~s[4] & s[6])) + round_constants[i] + words[i];
        const uint32_t second = (Sha256__Rotate(s[0], 2) ^ Sha256__Rotate(s[0], 13) ^ Sha256__Rotate(s[0], 22)) +
                                ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2]));
        memmove(&s[1], &s[0], 7 * sizeof(uint32_t));
        s[4] += first;
        s[0]  = first + second;
    }
    for (int i = 0; i < 8; i++) {
        hash->state[i] += s[i];
    }
}

static Sha256 Sha256__Start(void) {
    return (Sha256){
        .state = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19}
    };
}

static void Sha256__Add(Sha256 *hash, const uint8_t *data, size_t size) {
    while (size > 0) {
        const size_t used  = (size_t)(hash->size % BLOCK_SIZE);
        const size_t count = size < BLOCK_SIZE - used ? size : BLOCK_SIZE - used;
        memcpy(&hash->block[used], data, count);
        hash->size += count;
        data       += count;
        size       -= count;
        if (used + count == BLOCK_SIZE) {
            Sha256__AddBlock(hash);
        }
    }
}

static void Sha256__Complete(Sha256 *hash) {
    static const uint8_t padding[BLOCK_SIZE] = {0x80};
    const uint64_t       bits                = hash->size * 8;
    const size_t         used                = (size_t)(hash->size % BLOCK_SIZE);
    const size_t         end                 = BLOCK_SIZE - LENGTH_SIZE;
    uint8_t              length[LENGTH_SIZE];
    for (int i = 0; i < LENGTH_SIZE; i++) {
        length[i] = (uint8_t)(bits >> (56 - (i * 8)));
    }
    Sha256__Add(hash, padding, used < end ? end - used : BLOCK_SIZE + end - used);
    Sha256__Add(hash, length, sizeof(length));
}

static void Sha256__Finish(Sha256 *hash, char *result) {
    Sha256__Complete(hash);
    for (size_t i = 0; i < 8; i++) {
        snprintf(&result[i * 8], 9, "%08x", (unsigned)hash->state[i]);
    }
}

void Sha256_HashData(const void *data, size_t size, char result[SHA256_TEXT_LENGTH + 1]) {
    Sha256 hash = Sha256__Start();
    Sha256__Add(&hash, data, size);
    Sha256__Finish(&hash, result);
}

bool Sha256_HashFile(const char *path, char result[SHA256_TEXT_LENGTH + 1]) {
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return false;
    }
    Sha256  hash = Sha256__Start();
    uint8_t buffer[16384];
    size_t  count;
    while ((count = fread(buffer, 1, sizeof(buffer), file)) > 0) {
        Sha256__Add(&hash, buffer, count);
    }
    const bool complete = ferror(file) == 0;
    fclose(file);
    Sha256__Finish(&hash, result);
    return complete;
}

static void Sha256__FinishBytes(Sha256 *hash, uint8_t result[SHA256_SIZE]) {
    Sha256__Complete(hash);
    for (int i = 0; i < SHA256_SIZE; i++) {
        result[i] = (uint8_t)(hash->state[i / 4] >> (24 - ((i % 4) * 8)));
    }
}

void Sha256_Sign(const void *key, size_t key_size, const void *data, size_t size, uint8_t result[SHA256_SIZE]) {
    uint8_t inner[BLOCK_SIZE] = {0};
    uint8_t outer[BLOCK_SIZE];
    if (key_size > BLOCK_SIZE) {
        Sha256 hash = Sha256__Start();
        Sha256__Add(&hash, key, key_size);
        Sha256__FinishBytes(&hash, inner);
    } else {
        memcpy(inner, key, key_size);
    }
    for (int i = 0; i < BLOCK_SIZE; i++) {
        outer[i]  = inner[i] ^ 0x5C;
        inner[i] ^= 0x36;
    }
    Sha256 hash = Sha256__Start();
    Sha256__Add(&hash, inner, sizeof(inner));
    Sha256__Add(&hash, data, size);
    Sha256__FinishBytes(&hash, result);
    hash = Sha256__Start();
    Sha256__Add(&hash, outer, sizeof(outer));
    Sha256__Add(&hash, result, SHA256_SIZE);
    Sha256__FinishBytes(&hash, result);
}

#ifndef ABYSS_SHA256_H
#define ABYSS_SHA256_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SHA256_TEXT_LENGTH 64
#define SHA256_SIZE        32

// The hash as lower case hexadecimal digits
void Sha256_HashData(const void *data, size_t size, char result[SHA256_TEXT_LENGTH + 1]);
bool Sha256_HashFile(const char *path, char result[SHA256_TEXT_LENGTH + 1]); // False if it cannot be read

// Only who knows the key can make the same signature for the same data (HMAC of RFC 2104)
void Sha256_Sign(const void *key, size_t key_size, const void *data, size_t size, uint8_t result[SHA256_SIZE]);

#endif // ABYSS_SHA256_H

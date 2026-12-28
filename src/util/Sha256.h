#ifndef ABYSS_SHA256_H
#define ABYSS_SHA256_H

#include <stdbool.h>
#include <stddef.h>

#define SHA256_TEXT_LENGTH 64

// The hash as lower case hexadecimal digits
void Sha256_HashData(const void *data, size_t size, char result[SHA256_TEXT_LENGTH + 1]);
bool Sha256_HashFile(const char *path, char result[SHA256_TEXT_LENGTH + 1]); // False if it cannot be read

#endif // ABYSS_SHA256_H

#ifdef _WIN32
#define _CRT_RAND_S // NOLINT: the name is that of the system
#endif
#include "Random.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool Random_Fill(void *data, size_t size) {
#ifdef _WIN32
    for (size_t i = 0; i < size; i++) {
        unsigned value;
        if (rand_s(&value) != 0) {
            return false;
        }
        ((unsigned char *)data)[i] = (unsigned char)value;
    }
    return true;
#else  // _WIN32
    FILE *file = fopen("/dev/urandom", "rb");
    if (file == NULL) {
        return false;
    }
    const bool complete = fread(data, 1, size, file) == size;
    fclose(file);
    return complete;
#endif // _WIN32
}

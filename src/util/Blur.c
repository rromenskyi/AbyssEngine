#include "Blur.h"
#include <stdlib.h>
#include <string.h>

#define CHANNELS 4 // The first one is alpha

static uint32_t Blur__Mix(uint32_t old, uint32_t blurred, uint32_t strength) {
    return ((old * (256 - strength)) + (blurred * strength) + 128) >> 8;
}

static uint32_t Blur__GetPixel(const uint32_t *source, int width, int height, int x, int y, uint32_t strength,
                               bool soft_edges) {
    static const uint32_t weights[3]     = {1, 2, 1};
    const uint32_t        old            = source[((size_t)y * (size_t)width) + (size_t)x];
    uint32_t              sums[CHANNELS] = {0};
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            if (x + dx < 0 || y + dy < 0 || x + dx >= width || y + dy >= height) {
                continue;
            }
            const uint32_t pixel  = source[((size_t)(y + dy) * (size_t)width) + (size_t)(x + dx)];
            const uint32_t alpha  = (pixel & 0xFF) * weights[dx + 1] * weights[dy + 1];
            sums[0]              += alpha;
            for (int i = 1; i < CHANNELS; i++) {
                sums[i] += ((pixel >> (i * 8)) & 0xFF) * alpha;
            }
        }
    }
    // The pixel itself is not transparent, so the sum cannot be zero. The weights add up to 16.
    uint32_t result = soft_edges ? Blur__Mix(old & 0xFF, sums[0] / 16, strength) : old & 0xFF;
    for (int i = 1; i < CHANNELS; i++) {
        result |= Blur__Mix((old >> (i * 8)) & 0xFF, sums[i] / sums[0], strength) << (i * 8);
    }
    return result;
}

void Blur_Apply(uint32_t *pixels, int width, int height, float strength, bool soft_edges) {
    if (width <= 0 || height <= 0 || !(strength > 0)) {
        return;
    }
    const uint32_t amount = strength >= 1 ? 256 : (uint32_t)(strength * 256);
    const size_t   size   = (size_t)width * (size_t)height * sizeof(uint32_t);
    uint32_t      *source = malloc(size);
    if (source == NULL) {
        return; // A sharp image is better than none
    }
    memcpy(source, pixels, size);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            const size_t index = ((size_t)y * (size_t)width) + (size_t)x;
            if ((source[index] & 0xFF) != 0) {
                pixels[index] = Blur__GetPixel(source, width, height, x, y, amount, soft_edges);
            }
        }
    }
    free(source);
}

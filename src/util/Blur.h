#ifndef ABYSS_BLUR_H
#define ABYSS_BLUR_H

#include <stdbool.h>
#include <stdint.h>

// Softens an image with the alpha channel in the lowest byte. Strength goes from 0 to 1. Transparent pixels stay
// transparent and never bleed into others. Images that have to fit together must keep their edges.
void Blur_Apply(uint32_t *pixels, int width, int height, float strength, bool soft_edges);

#endif // ABYSS_BLUR_H

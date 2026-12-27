#ifndef ABYSS_PNG_IMAGE_H
#define ABYSS_PNG_IMAGE_H

#include <stddef.h>
#include <stdint.h>

// Returns the pixels, four bytes each in the order red, green, blue and opacity, or NULL if the data is not a valid
// image. Free the result with free().
uint8_t *PngImage_Decode(const uint8_t *data, size_t size, int *width, int *height);

#endif // ABYSS_PNG_IMAGE_H

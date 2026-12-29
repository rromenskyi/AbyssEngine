#ifndef ABYSS_ENLARGE_H
#define ABYSS_ENLARGE_H

#include <stdbool.h>
#include <stdint.h>

// Makes an image twice as large, with the alpha channel in the lowest byte. Pixels are mixed along the lines of the
// image and hardly across them, so outlines stay sharp without steps. Transparent pixels never bleed into others.
// Images that have to fit together must keep their edges. The result has room for four times as many pixels. Returns
// false if out of memory.
bool Enlarge_Double(const uint32_t *source, int width, int height, bool soft_edges, uint32_t *result);

#endif // ABYSS_ENLARGE_H

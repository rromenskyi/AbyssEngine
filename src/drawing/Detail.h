#ifndef ABYSS_DETAIL_H
#define ABYSS_DETAIL_H

#include <SDL3/SDL.h>
#include <stdbool.h>
#include <stdint.h>

// The picture of the game may have more pixels than the images of the game files. Everything is still placed and
// measured in pixels of the game.
int Detail_GetScale(void); // Pixels of the picture for each of the game, 1 or 2

// Creates a texture from an image with the alpha channel in the lowest byte, softened or enlarged as the user wants it.
// It has to be drawn with the size of the image. Changes the pixels. Returns NULL if it cannot be created.
SDL_Texture *Detail_CreateTexture(uint32_t *pixels, int width, int height, bool soft_edges);

// The same for an image that is drawn larger than it is, 1 or 2 times
SDL_Texture *Detail_CreateLargeTexture(uint32_t *pixels, int width, int height, bool soft_edges, int size);

#endif // ABYSS_DETAIL_H

#ifndef ABYSS_SCREEN_H
#define ABYSS_SCREEN_H

#include <SDL3/SDL.h>
#include <stdbool.h>

// The picture of the game has 800x600 pixels, or twice as many each way with fine textures, and is stretched to the
// window. Everybody draws as if it had 800x600. Texts and the cursor can be drawn with all pixels of the window
// instead. They still are above everything that was drawn before and below everything after.

void Screen_CreateSingleton(void);
void Screen_DestroySingleton(void);
void Screen_Begin(void); // Clears the picture, call it before everything is drawn
void Screen_End(void);   // Puts the picture on the window

// Pixels of the window for each pixel of the game. Returns 1 if there is no difference.
float Screen_GetScale(void);

// Draws a texture that was made for the scale. The area is in pixels of the game.
void Screen_DrawSharp(SDL_Texture *texture, const SDL_FRect *source, const SDL_FRect *area);

#endif // ABYSS_SCREEN_H

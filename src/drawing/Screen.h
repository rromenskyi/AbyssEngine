#ifndef ABYSS_SCREEN_H
#define ABYSS_SCREEN_H

#include <SDL3/SDL.h>
#include <stdbool.h>

// The picture of the game has 600 pixels from top to bottom, or twice as many with fine textures, and is stretched to
// the window. Everybody draws and counts as if it had 800 from left to right. In a wide window there is a margin on
// both sides, with negative places on the left, where the game shows more of its world. Texts and the cursor can be
// drawn with all pixels of the window instead. They still are above everything that was drawn before and below
// everything after.
#define SCREEN_GAME_WIDTH  800
#define SCREEN_GAME_HEIGHT 600

int Screen_GetMargin(void); // Pixels of the game on each side

void Screen_CreateSingleton(void);
void Screen_DestroySingleton(void);
void Screen_Begin(void); // Clears the picture, call it before everything is drawn
void Screen_End(void);   // Puts the picture on the window

// Pixels of the window for each pixel of the game. Returns 1 if there is no difference.
float Screen_GetScale(void);

// Draws a texture that was made for the scale. The area is in pixels of the game.
void Screen_DrawSharp(SDL_Texture *texture, const SDL_FRect *source, const SDL_FRect *area);

#endif // ABYSS_SCREEN_H

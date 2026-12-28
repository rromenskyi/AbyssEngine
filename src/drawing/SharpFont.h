#ifndef ABYSS_SHARP_FONT_H
#define ABYSS_SHARP_FONT_H

#include <SDL3/SDL.h>
#include <stdbool.h>

// An outline font of the user, which can be drawn in any size. The game itself only has images of letters.
typedef struct SharpFont SharpFont;

// What the images of the letters look like. Sizes are in pixels of the game.
typedef struct TextStyle {
    float     capital_height;
    float     baseline; // Below the top of the text
    int       width;    // Of the whole text
    int       height;
    SDL_Color color;
} TextStyle;

// Returns the font that looks like one of the game, or NULL if the user has none. The path is that of the images.
const SharpFont *SharpFont_Find(const char *path);
void             SharpFont_DestroyAll(void);

// Returns a texture that is larger than the text by the scale, or NULL if a letter is missing
SDL_Texture *SharpFont_Render(const SharpFont *font, const char *text, const TextStyle *style, float scale);

#endif // ABYSS_SHARP_FONT_H

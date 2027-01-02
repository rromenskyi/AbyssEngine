#ifndef ABYSS_DRAW_H
#define ABYSS_DRAW_H

#include <SDL3/SDL.h>

// SDL draws at places between the pixels. The game counts whole ones, for which these are shorter.
void Draw_Texture(SDL_Texture *texture, const SDL_Rect *source, const SDL_Rect *area); // NULL stands for all of it
void Draw_Fill(const SDL_Rect *area);                                                  // In the current color
void Draw_Outline(const SDL_Rect *area);

// Everything is drawn this much further to the right, see Screen.h. So is what the clip lets through.
void Draw_SetOffset(int x);
int  Draw_GetOffset(void);
void Draw_SetClip(const SDL_Rect *area); // NULL for no limit

// Darkens a part of the window and draws a line around it, for texts on a picture
void Draw_Panel(const SDL_Rect *area);

#endif // ABYSS_DRAW_H

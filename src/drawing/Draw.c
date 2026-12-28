#include "Draw.h"
#include "../common/Globals.h"

void Draw_Texture(SDL_Texture *texture, const SDL_Rect *source, const SDL_Rect *area) {
    SDL_FRect from;
    SDL_FRect to;
    if (source != NULL) {
        SDL_RectToFRect(source, &from);
    }
    if (area != NULL) {
        SDL_RectToFRect(area, &to);
    }
    SDL_RenderTexture(sdl_renderer, texture, source == NULL ? NULL : &from, area == NULL ? NULL : &to);
}

void Draw_Fill(const SDL_Rect *area) {
    SDL_FRect to;
    SDL_RectToFRect(area, &to);
    SDL_RenderFillRect(sdl_renderer, &to);
}

void Draw_Outline(const SDL_Rect *area) {
    SDL_FRect to;
    SDL_RectToFRect(area, &to);
    SDL_RenderRect(sdl_renderer, &to);
}

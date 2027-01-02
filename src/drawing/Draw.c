#include "Draw.h"
#include "../common/Globals.h"

static int offset_x;

void Draw_SetOffset(int x) { offset_x = x; }

int Draw_GetOffset(void) { return offset_x; }

static SDL_FRect Draw__GetArea(const SDL_Rect *area) {
    return (SDL_FRect){(float)(area->x + offset_x), (float)area->y, (float)area->w, (float)area->h};
}

void Draw_SetClip(const SDL_Rect *area) {
    if (area == NULL) {
        SDL_SetRenderClipRect(sdl_renderer, NULL);
        return;
    }
    const SDL_Rect clip = {area->x + offset_x, area->y, area->w, area->h};
    SDL_SetRenderClipRect(sdl_renderer, &clip);
}

void Draw_Texture(SDL_Texture *texture, const SDL_Rect *source, const SDL_Rect *area) {
    SDL_FRect from;
    SDL_FRect to;
    if (source != NULL) {
        SDL_RectToFRect(source, &from);
    }
    if (area != NULL) {
        to = Draw__GetArea(area);
    }
    SDL_RenderTexture(sdl_renderer, texture, source == NULL ? NULL : &from, area == NULL ? NULL : &to);
}

void Draw_Fill(const SDL_Rect *area) {
    const SDL_FRect to = Draw__GetArea(area);
    SDL_RenderFillRect(sdl_renderer, &to);
}

void Draw_Outline(const SDL_Rect *area) {
    const SDL_FRect to = Draw__GetArea(area);
    SDL_RenderRect(sdl_renderer, &to);
}

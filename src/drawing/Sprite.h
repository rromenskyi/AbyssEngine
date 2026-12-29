#ifndef ABYSS_SPRITE_H
#define ABYSS_SPRITE_H

#include <SDL3/SDL.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct Sprite Sprite;

Sprite  *Sprite_Create(const char *path, const char *palette_name);
Sprite  *Sprite_CreateLarge(const char *path, const char *palette_name, int size); // Is drawn that many times larger
void     Sprite_Destroy(Sprite **sprite);
void     Sprite_SetBlendMode(const Sprite *sprite, SDL_BlendMode blend_mode);
void     Sprite_SetColorMod(const Sprite *sprite, uint8_t r, uint8_t g, uint8_t b);
void     Sprite_SetPlayLength(Sprite *sprite, double play_length);
uint32_t Sprite_GetFrameCount(const Sprite *sprite);
void     Sprite_GetFrameSize(const Sprite *sprite, uint32_t frame_index, int *width, int *height);
void     Sprite_Draw(const Sprite *sprite, uint32_t frame_index, int x, int y);
void     Sprite_DrawMulti(const Sprite *sprite, uint32_t frame_index, int x, int y, int frames_x, int frames_y);
void     Sprite_DrawFitted(const Sprite *sprite, uint32_t frame_index, const SDL_Rect *area); // Fills the area
void     Sprite_DrawAnimated(Sprite *sprite, int x, int y);

#endif // ABYSS_SPRITE_H

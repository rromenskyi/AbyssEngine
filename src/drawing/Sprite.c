#include "Sprite.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../types/DC6.h"
#include "../types/Palette.h"
#include "Detail.h"
#include "Draw.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

typedef struct SpriteFrame {
    SDL_Texture *texture;
    uint32_t     width;
    uint32_t     height;
    int32_t      offset_x;
    int32_t      offset_y;
} SpriteFrame;

struct Sprite {
    struct SpriteFrame *frames;
    uint32_t            frame_count;
    double              play_length;
    uint32_t            ticks_per_frame;
    uint64_t            last_ticks;
    uint32_t            animation_index;
};

void Sprite__LoadDC6(Sprite *sprite, const char *path, const char *palette_name, int size);

char *get_extension(const char *path) {
    const char *ext = strrchr(path, '.') + 1;
    if (strlen(path) <= (size_t)(ext - path)) {
        LOG_FATAL("Invalid path extension for '%s'.", path);
    }

    char *result = strdup(ext);
    for (char *ch = result; *ch; ch++) {
        *ch = (char)tolower((int)*ch);
    }

    return result;
}

Sprite *Sprite_Create(const char *path, const char *palette_name) { return Sprite_CreateLarge(path, palette_name, 1); }

Sprite *Sprite_CreateLarge(const char *path, const char *palette_name, int size) {
    Sprite *result = malloc(sizeof(Sprite));
    FAIL_IF_NULL(result);

    memset(result, 0, sizeof(Sprite));

    char *file_ext = get_extension(path);

    if (strcmp(file_ext, "dc6") == 0) {
        Sprite__LoadDC6(result, path, palette_name, size);
    } else {
        LOG_FATAL("Could not load Sprite: '%s' is an unsupported file extension.", file_ext);
    }

    free(file_ext);
    return result;
}

void Sprite__LoadDC6(Sprite *sprite, const char *path, const char *palette_name, int size) {
    struct DC6 *dc6 = DC6_Load(path);
    if (dc6 == NULL) {
        sprite->frame_count     = 1;
        sprite->frames          = malloc(sizeof(SpriteFrame));
        sprite->last_ticks      = SDL_GetTicks();
        sprite->animation_index = 0;
        FAIL_IF_NULL(sprite->frames);

        sprite->frames[0].width    = 1;
        sprite->frames[0].height   = 1;
        sprite->frames[0].offset_x = 0;
        sprite->frames[0].offset_y = 0;
        sprite->frames[0].texture =
            SDL_CreateTexture(sdl_renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STATIC, 1, 1);
        FAIL_IF_NULL(sprite->frames[0].texture);
        uint32_t blank = 0;
        SDL_UpdateTexture(sprite->frames[0].texture, NULL, &blank, 4);
        Sprite_SetPlayLength(sprite, 1.0f);
        LOG_WARN("Created blank placeholder sprite for '%s'", path);
        return;
    }
    const struct Palette *Palette = Palette_Get(palette_name);

    sprite->frame_count     = DC6_GetTotalFrameCount(dc6);
    sprite->frames          = malloc(sizeof(SpriteFrame) * sprite->frame_count);
    sprite->last_ticks      = SDL_GetTicks();
    sprite->animation_index = 0;

    FAIL_IF_NULL(sprite->frames);

    Sprite_SetPlayLength(sprite, 1.0f);

    for (uint32_t i = 0; i < sprite->frame_count; i++) {
        SpriteFrame   *spr_frame        = &sprite->frames[i];
        const uint8_t *frame_pixel_data = DC6_GetFramePixelData(dc6, i);

        DC6_GetFrameSize(dc6, i, &spr_frame->width, &spr_frame->height);
        DC6_GetFrameOffset(dc6, i, &spr_frame->offset_x, &spr_frame->offset_y);

        uint32_t *pixels = malloc((size_t)spr_frame->width * spr_frame->height * 4);
        FAIL_IF_NULL(pixels);
        memset(pixels, 0, (size_t)spr_frame->width * spr_frame->height * 4);

        for (uint32_t idx = 0; idx < (spr_frame->width * spr_frame->height); idx++) {
            pixels[idx] = Palette->entries[frame_pixel_data[idx]];
        }

        // Panels consist of several images that have to fit together
        spr_frame->texture =
            Detail_CreateLargeTexture(pixels, (int)spr_frame->width, (int)spr_frame->height, false, size);
        free(pixels);
    }

    DC6_Destroy(&dc6);
}

void Sprite_Destroy(Sprite **sprite) {
    for (uint32_t i = 0; i < (*sprite)->frame_count; i++) {
        SDL_DestroyTexture((*sprite)->frames[i].texture);
    }

    free((*sprite)->frames);

    free(*sprite);
    *sprite = NULL;
}

uint32_t Sprite_GetFrameCount(const Sprite *sprite) { return sprite->frame_count; }

void Sprite_GetFrameSize(const Sprite *sprite, uint32_t frame_index, int *width, int *height) {
    *width  = (int)sprite->frames[frame_index].width;
    *height = (int)sprite->frames[frame_index].height;
}

void Sprite_Draw(const Sprite *sprite, uint32_t frame_index, int x, int y) {
    const SpriteFrame *frame = &sprite->frames[frame_index];

    const SDL_Rect dest = {x + frame->offset_x, y - (int)frame->height + frame->offset_y, (int)frame->width,
                           (int)frame->height};

    Draw_Texture(frame->texture, NULL, &dest);
}

void Sprite_DrawFitted(const Sprite *sprite, uint32_t frame_index, const SDL_Rect *area) {
    Draw_Texture(sprite->frames[frame_index].texture, NULL, area);
}

void Sprite_DrawAnimated(Sprite *sprite, int x, int y) {
    if (sprite->ticks_per_frame == 0) {
        LOG_FATAL("Attempted to animate a Sprite with no ticks per frame!");
    }

    const uint64_t cur_ticks  = SDL_GetTicks();
    uint64_t       tick_delta = cur_ticks - sprite->last_ticks;

    while (tick_delta >= sprite->ticks_per_frame) {
        sprite->last_ticks += sprite->ticks_per_frame;
        tick_delta         -= sprite->ticks_per_frame;
        if (++sprite->animation_index >= sprite->frame_count) {
            sprite->animation_index = 0;
        }
    }

    Sprite_Draw(sprite, (uint8_t)sprite->animation_index, x, y);
}

void Sprite_DrawMulti(const Sprite *sprite, uint32_t frame_index, int x, int y, int frames_x, int frames_y) {
    int cur_x     = x;
    int cur_y     = y;
    int cur_frame = frame_index;

    for (int py = 0; py < frames_y; py++) {
        for (int px = 0; px < frames_x; px++) {
            const SpriteFrame *frame = &sprite->frames[cur_frame++];
            SDL_Rect           dest  = {cur_x, cur_y, (int)frame->width, (int)frame->height};
            Draw_Texture(frame->texture, NULL, &dest);
            cur_x += (int)sprite->frames[cur_frame - 1].width;
        }
        cur_x  = x;
        cur_y += (int)sprite->frames[cur_frame - 1].height;
    }
}

void Sprite_SetBlendMode(const Sprite *sprite, SDL_BlendMode blend_mode) {
    for (uint32_t frame_idx = 0; frame_idx < sprite->frame_count; frame_idx++) {
        SDL_SetTextureBlendMode(sprite->frames[frame_idx].texture, blend_mode);
    }
}

void Sprite_SetColorMod(const Sprite *sprite, uint8_t r, uint8_t g, uint8_t b) {
    for (uint32_t frame_idx = 0; frame_idx < sprite->frame_count; frame_idx++) {
        SDL_SetTextureColorMod(sprite->frames[frame_idx].texture, r, g, b);
    }
}

void Sprite_SetPlayLength(Sprite *sprite, const double play_length) {
    sprite->play_length     = play_length;
    sprite->ticks_per_frame = (uint32_t)((1000 * play_length) / (double)sprite->frame_count);
}

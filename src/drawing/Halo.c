#include "Halo.h"
#include "../common/FileManager.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../types/DCC.h"
#include "../types/Palette.h"
#include "Detail.h"
#include "Draw.h"
#include <stdio.h>
#include <stdlib.h>

#define FRAME_TIME 62.5 // Milliseconds

typedef struct HaloFrame {
    SDL_Texture *texture; // NULL if it is empty
    SDL_Rect     bounds;
} HaloFrame;

typedef struct HaloImages {
    HaloFrame *frames;
    int        count;
} HaloImages;

struct Halo {
    HaloImages start;
    HaloImages back;
    HaloImages front;
    bool       active;
    double     age; // Milliseconds
};

static void Halo__LoadFrame(HaloFrame *result, const DCCFrame *frame, const Palette *palette) {
    const size_t count = (size_t)frame->width * (size_t)frame->height;
    if (count == 0) {
        return;
    }
    uint32_t *pixels = calloc(count, sizeof(uint32_t));
    FAIL_IF_NULL(pixels);
    for (size_t i = 0; i < count; i++) {
        pixels[i] = frame->pixels[i] == 0 ? 0 : palette->entries[frame->pixels[i]];
    }
    result->bounds  = (SDL_Rect){frame->left, frame->top, frame->width, frame->height};
    result->texture = Detail_CreateTexture(pixels, frame->width, frame->height, true);
    if (result->texture != NULL) {
        SDL_SetTextureBlendMode(result->texture, SDL_BLENDMODE_ADD);
    }
    free(pixels);
}

static HaloImages Halo__Load(const char *name, const Palette *palette) {
    HaloImages result = {NULL, 0};
    char       path[128];
    snprintf(path, sizeof(path), OVERLAY_IMAGE_PATH, name);
    if (!FileManager_FileExists(path)) {
        LOG_WARN("No image '%s' for a skill", path);
        return result;
    }
    size_t        size;
    uint8_t      *data = FileManager_ReadFile(path, &size);
    DCCDirection *file = DCC_DecodeDirection(data, size, 0);
    free(data);
    if (file != NULL && file->frame_count > 0) {
        result.count  = (int)file->frame_count;
        result.frames = calloc(file->frame_count, sizeof(HaloFrame));
        FAIL_IF_NULL(result.frames);
        for (int i = 0; i < result.count; i++) {
            Halo__LoadFrame(&result.frames[i], &file->frames[i], palette);
        }
    }
    DCC_DestroyDirection(&file);
    return result;
}

static void Halo__Free(HaloImages *images) {
    for (int i = 0; i < images->count; i++) {
        SDL_DestroyTexture(images->frames[i].texture);
    }
    free(images->frames);
}

Halo *Halo_Create(const char *start, const char *back, const char *front, const char *palette_name) {
    Halo *result = calloc(1, sizeof(Halo));
    FAIL_IF_NULL(result);
    const Palette *palette = Palette_Get(palette_name);
    result->start          = Halo__Load(start, palette);
    result->back           = Halo__Load(back, palette);
    result->front          = Halo__Load(front, palette);
    return result;
}

void Halo_Destroy(Halo **halo) {
    if (*halo == NULL) {
        return;
    }
    Halo__Free(&(*halo)->start);
    Halo__Free(&(*halo)->back);
    Halo__Free(&(*halo)->front);
    free(*halo);
    *halo = NULL;
}

void Halo_Update(Halo *halo, bool active, uint64_t delta) {
    halo->age    = active && halo->active ? halo->age + (double)delta : 0;
    halo->active = active;
}

static void Halo__Draw(const HaloImages *images, int frame, int x, int y) {
    if (images->count == 0) {
        return;
    }
    const HaloFrame *image = &images->frames[frame % images->count];
    if (image->texture != NULL) {
        const SDL_Rect dest = {x + image->bounds.x, y + image->bounds.y, image->bounds.w, image->bounds.h};
        Draw_Texture(image->texture, NULL, &dest);
    }
}

void Halo_DrawBack(const Halo *halo, int x, int y) {
    const int frame = (int)(halo->age / FRAME_TIME);
    if (halo->active && frame >= halo->start.count) {
        Halo__Draw(&halo->back, frame - halo->start.count, x, y);
    }
}

void Halo_DrawFront(const Halo *halo, int x, int y) {
    const int frame = (int)(halo->age / FRAME_TIME);
    if (halo->active && frame < halo->start.count) {
        Halo__Draw(&halo->start, frame, x, y);
    } else if (halo->active) {
        Halo__Draw(&halo->front, frame - halo->start.count, x, y);
    }
}

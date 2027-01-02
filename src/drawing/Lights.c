#include "Lights.h"
#include "../common/AbyssConfiguration.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "Draw.h"
#include "Screen.h"
#include <math.h>
#include <stdlib.h>

#define MAP_WIDTH  720 // Light is soft, so half of the size is enough. In the widest window all of it is used
#define MAP_HEIGHT 300
#define SPOT_SIZE  128
#define SPOT_CORE  0.3 // This part of the radius is fully lit
#define RAY_HEIGHT 520 // Pixels of the game
#define RAY_SLOPE  150 // How far to the side it comes from
#define RAY_TOP    18  // Half of its width there, and on the ground
#define RAY_BOTTOM 46
#define RAY_LIGHT  0.34F
#define RAY_ROWS   5

struct Lights {
    SDL_Texture *map;  // NULL if the renderer cannot do it
    SDL_Texture *spot; // White in the middle
    SDL_Texture *old_target;
};

static SDL_Texture *Lights__CreateSpot(void) {
    static uint32_t pixels[SPOT_SIZE * SPOT_SIZE];
    for (int y = 0; y < SPOT_SIZE; y++) {
        for (int x = 0; x < SPOT_SIZE; x++) {
            const double   center       = (SPOT_SIZE - 1) / 2.0;
            const double   distance     = hypot(x - center, y - center) / center;
            const double   fading       = distance <= SPOT_CORE ? 0 : (distance - SPOT_CORE) / (1 - SPOT_CORE);
            const double   light        = distance >= 1 ? 0 : (1 + cos(fading * 3.14159265358979323846)) / 2;
            const uint32_t opacity      = (uint32_t)lround(light * 0xFF);
            pixels[(y * SPOT_SIZE) + x] = 0xFFFFFF00U | opacity;
        }
    }
    SDL_Texture *result =
        SDL_CreateTexture(sdl_renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STATIC, SPOT_SIZE, SPOT_SIZE);
    if (result != NULL) {
        SDL_UpdateTexture(result, NULL, pixels, SPOT_SIZE * (int)sizeof(uint32_t));
        SDL_SetTextureBlendMode(result, SDL_BLENDMODE_ADD);
    }
    return result;
}

Lights *Lights_Create(void) {
    Lights *result = calloc(1, sizeof(Lights));
    FAIL_IF_NULL(result);
    result->spot = Lights__CreateSpot();
    result->map =
        SDL_CreateTexture(sdl_renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, MAP_WIDTH, MAP_HEIGHT);
    if (result->map == NULL || result->spot == NULL || !SDL_SetTextureBlendMode(result->map, SDL_BLENDMODE_MOD)) {
        LOG_WARN("There is no darkness: %s", SDL_GetError());
        if (result->map != NULL) {
            SDL_DestroyTexture(result->map);
        }
        result->map = NULL;
    }
    if (result->map != NULL) {
        SDL_SetTextureScaleMode(result->map, SDL_SCALEMODE_LINEAR);
        SDL_SetTextureScaleMode(result->spot, SDL_SCALEMODE_LINEAR);
    }
    return result;
}

void Lights_Destroy(Lights **lights) {
    if (*lights == NULL) {
        return;
    }
    if ((*lights)->map != NULL) {
        SDL_DestroyTexture((*lights)->map);
    }
    if ((*lights)->spot != NULL) {
        SDL_DestroyTexture((*lights)->spot);
    }
    free(*lights);
    *lights = NULL;
}

void Lights_Begin(Lights *lights, float brightness) {
    if (lights->map == NULL) {
        return;
    }
    const uint8_t gray = (uint8_t)lroundf(brightness * 0xFF);
    lights->old_target = SDL_GetRenderTarget(sdl_renderer);
    SDL_SetRenderTarget(sdl_renderer, lights->map);
    SDL_SetRenderDrawColor(sdl_renderer, gray, gray, gray, 0xFF);
    SDL_RenderClear(sdl_renderer);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF); // Used to clear the screen
}

void Lights_Add(Lights *lights, int x, int y, int radius, float strength) {
    if (lights->map == NULL) {
        return;
    }
    // The ground is seen from the side, so circles on it are only half as high
    const SDL_Rect area = {(x - radius + Screen_GetMargin()) / 2, (y - (radius / 2)) / 2, radius, radius / 2};
    SDL_SetTextureAlphaMod(lights->spot, (uint8_t)lroundf(strength * 0xFF));
    SDL_FRect place;
    SDL_RectToFRect(&area, &place);
    SDL_RenderTexture(sdl_renderer, lights->spot, NULL, &place); // The map has places of its own
}

void Lights_End(Lights *lights) {
    if (lights->map == NULL) {
        return;
    }
    SDL_SetRenderTarget(sdl_renderer, lights->old_target);
    const int      width = SCREEN_GAME_WIDTH + (2 * Screen_GetMargin());
    const SDL_Rect part  = {0, 0, width / 2, MAP_HEIGHT};
    const SDL_Rect whole = {-Screen_GetMargin(), 0, width, SCREEN_GAME_HEIGHT};
    Draw_Texture(lights->map, &part, &whole);
}

void Lights_DrawRay(int x, int y, float strength) {
    // Bright in the middle, and fading to both sides and to both ends
    static const struct {
        float way; // From the top to the ground
        float light;
    } rows[RAY_ROWS] = {
        {0.0F,  0.0F},
        {0.4F,  0.5F},
        {0.82F, 1.0F},
        {0.95F, 0.6F},
        {1.03F, 0.0F}
    };
    SDL_Vertex corners[RAY_ROWS * 3];
    int        order[(RAY_ROWS - 1) * 12];
    int        count = 0;
    for (int i = 0; i < RAY_ROWS * 3; i++) {
        const float way   = rows[i / 3].way;
        const int   side  = (i % 3) - 1;
        const float width = RAY_TOP + ((RAY_BOTTOM - RAY_TOP) * way);
        const float alpha = side == 0 ? RAY_LIGHT * strength * rows[i / 3].light : 0;
        corners[i]        = (SDL_Vertex){
                   .position = {(float)(x + Draw_GetOffset()) + ((float)side * width) + (RAY_SLOPE * (1 - way)),
                                (float)y - (RAY_HEIGHT * (1 - way))},
                   .color    = {1.0F, 0.95F, 0.78F, alpha}
        };
    }
    for (int i = 0; i < (RAY_ROWS - 1) * 2; i++) {
        const int first  = (i / 2 * 3) + (i % 2);
        const int quad[] = {first, first + 1, first + 3, first + 1, first + 4, first + 3};
        for (int k = 0; k < 6; k++) {
            order[count++] = quad[k];
        }
    }
    SDL_BlendMode old;
    SDL_GetRenderDrawBlendMode(sdl_renderer, &old);
    SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_ADD);
    SDL_RenderGeometry(sdl_renderer, NULL, corners, RAY_ROWS * 3, order, count);
    SDL_SetRenderDrawBlendMode(sdl_renderer, old);
}

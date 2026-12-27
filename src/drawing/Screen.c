#include "Screen.h"
#include "../common/AbyssConfiguration.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include <math.h>

#define WIDTH       800
#define HEIGHT      600
#define SOFT_WIDTH  (WIDTH / 2) // The picture that is compared with the sharp one
#define SOFT_HEIGHT (HEIGHT / 2)
#define MARGIN      2 // Around the parts that are copied for a sharp image
#define MIN_SCALE   1.1F

static struct {
    SDL_Texture  *base;  // The picture of the game. Parts that are already in the frame are transparent
    SDL_Texture  *frame; // The same with all pixels of the window, NULL if that is not possible or of no use
    SDL_Texture  *soft;
    int           frame_width;
    int           frame_height;
    bool          layered; // The renderer can put the parts together
    SDL_BlendMode subtract;
} screen;

static SDL_Texture *Screen__CreateTarget(int width, int height, const char *quality) {
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, quality);
    SDL_Texture *result =
        SDL_CreateTexture(sdl_renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, width, height);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, AbyssConfiguration_GetScaleQuality());
    if (result == NULL) {
        LOG_WARN("Could not create a picture with %dx%d pixels: %s", width, height, SDL_GetError());
    }
    return result;
}

void Screen_CreateSingleton(void) {
    const bool smooth = AbyssConfiguration_GetSmoothing();
    // The colors in the base are already multiplied with their opacity
    const SDL_BlendMode layers =
        SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD,
                                   SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD);
    screen.subtract =
        SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_SRC_ALPHA, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_REV_SUBTRACT,
                                   SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_ADD);
    screen.base    = Screen__CreateTarget(WIDTH, HEIGHT, smooth ? "linear" : "nearest");
    screen.layered = screen.base != NULL && SDL_SetTextureBlendMode(screen.base, layers) == 0;
    if (!screen.layered) {
        LOG_WARN("Texts cannot be drawn with all pixels of the window");
    }
}

static void Screen__DestroyTexture(SDL_Texture **texture) {
    if (*texture != NULL) {
        SDL_DestroyTexture(*texture);
        *texture = NULL;
    }
}

void Screen_DestroySingleton(void) {
    Screen__DestroyTexture(&screen.soft);
    Screen__DestroyTexture(&screen.frame);
    Screen__DestroyTexture(&screen.base);
}

// The size of the window may change at any time
static void Screen__UpdateFrame(void) {
    int window_width;
    int window_height;
    if (!screen.layered || SDL_GetRendererOutputSize(sdl_renderer, &window_width, &window_height) != 0) {
        return;
    }
    const float scale  = SDL_min((float)window_width / WIDTH, (float)window_height / HEIGHT);
    const int   width  = (int)lroundf(scale * WIDTH);
    const int   height = (int)lroundf(scale * HEIGHT);
    if (width == screen.frame_width && height == screen.frame_height) {
        return;
    }
    Screen__DestroyTexture(&screen.frame);
    Screen__DestroyTexture(&screen.soft);
    screen.frame_width  = width;
    screen.frame_height = height;
    if (scale < MIN_SCALE) {
        return;
    }
    screen.frame = Screen__CreateTarget(width, height, "linear");
    if (screen.frame != NULL && AbyssConfiguration_GetSharpness() > 0) {
        screen.soft = Screen__CreateTarget(SOFT_WIDTH, SOFT_HEIGHT, "linear");
        if (screen.soft != NULL && SDL_SetTextureBlendMode(screen.soft, screen.subtract) != 0) {
            Screen__DestroyTexture(&screen.soft);
        }
    }
}

float Screen_GetScale(void) { return screen.frame == NULL ? 1 : (float)screen.frame_width / WIDTH; }

static void Screen__Clear(SDL_Texture *target) {
    SDL_SetRenderTarget(sdl_renderer, target);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF);
    SDL_RenderClear(sdl_renderer);
}

void Screen_Begin(void) {
    Screen__UpdateFrame();
    if (screen.frame != NULL) {
        Screen__Clear(screen.frame);
    }
    Screen__Clear(screen.base); // The window itself if there is no base
}

static SDL_FRect Screen__Stretch(const SDL_FRect *area) {
    const float x = (float)screen.frame_width / WIDTH;
    const float y = (float)screen.frame_height / HEIGHT;
    return (SDL_FRect){area->x * x, area->y * y, area->w * x, area->h * y};
}

void Screen_DrawSharp(SDL_Texture *texture, const SDL_Rect *source, const SDL_FRect *area) {
    if (screen.frame == NULL) {
        SDL_RenderCopyF(sdl_renderer, texture, source, area);
        return;
    }
    const SDL_Rect picture = {0, 0, WIDTH, HEIGHT};
    const int      left    = (int)floorf(area->x) - MARGIN;
    const int      top     = (int)floorf(area->y) - MARGIN;
    const SDL_Rect wanted  = {left, top, (int)ceilf(area->x + area->w) + MARGIN - left,
                              (int)ceilf(area->y + area->h) + MARGIN - top};
    SDL_Rect       part;
    SDL_Rect       clip;
    if (!SDL_IntersectRect(&wanted, &picture, &part)) {
        return;
    }
    const bool clipped = SDL_RenderIsClipEnabled(sdl_renderer);
    SDL_RenderGetClipRect(sdl_renderer, &clip);
    SDL_RenderSetClipRect(sdl_renderer, NULL);

    // Everything that is below the image goes to the frame first
    const SDL_FRect part_area = {(float)part.x, (float)part.y, (float)part.w, (float)part.h};
    const SDL_FRect part_dest = Screen__Stretch(&part_area);
    const SDL_FRect dest      = Screen__Stretch(area);
    SDL_SetRenderTarget(sdl_renderer, screen.frame);
    SDL_RenderCopyF(sdl_renderer, screen.base, &part, &part_dest);
    if (clipped) {
        const SDL_FRect clip_area  = {(float)clip.x, (float)clip.y, (float)clip.w, (float)clip.h};
        const SDL_FRect clip_dest  = Screen__Stretch(&clip_area);
        const SDL_Rect  frame_clip = {(int)clip_dest.x, (int)clip_dest.y, (int)clip_dest.w, (int)clip_dest.h};
        SDL_RenderSetClipRect(sdl_renderer, &frame_clip);
    }
    SDL_RenderCopyF(sdl_renderer, texture, source, &dest);
    SDL_RenderSetClipRect(sdl_renderer, NULL);

    // A border stays in the base, otherwise the transparent part would shine through at the edges
    SDL_SetRenderTarget(sdl_renderer, screen.base);
    const SDL_Rect inner = {part.x + 1, part.y + 1, part.w - 2, part.h - 2};
    if (inner.w > 0 && inner.h > 0) {
        SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_NONE);
        SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0);
        SDL_RenderFillRect(sdl_renderer, &inner);
    }
    SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF);
    if (clipped) {
        SDL_RenderSetClipRect(sdl_renderer, &clip);
    }
}

// Adds the difference to a softer picture
static void Screen__Sharpen(void) {
    const uint8_t strength = (uint8_t)lroundf(AbyssConfiguration_GetSharpness() * 0xFF);
    SDL_SetTextureAlphaMod(screen.soft, strength);
    SDL_RenderCopy(sdl_renderer, screen.soft, NULL, NULL);
    SDL_SetTextureBlendMode(screen.frame, SDL_BLENDMODE_ADD);
    SDL_SetTextureAlphaMod(screen.frame, strength);
    SDL_RenderCopy(sdl_renderer, screen.frame, NULL, NULL);
    SDL_SetTextureAlphaMod(screen.frame, 0xFF);
}

void Screen_End(void) {
    if (screen.base == NULL) {
        return;
    }
    SDL_Texture *result = screen.base;
    if (screen.frame != NULL) {
        SDL_SetRenderTarget(sdl_renderer, screen.frame);
        SDL_RenderCopy(sdl_renderer, screen.base, NULL, NULL);
        SDL_SetTextureBlendMode(screen.frame, SDL_BLENDMODE_NONE);
        result = screen.frame;
    }
    if (screen.soft != NULL && screen.frame != NULL) {
        SDL_SetRenderTarget(sdl_renderer, screen.soft);
        SDL_RenderCopy(sdl_renderer, screen.frame, NULL, NULL);
    }
    Screen__Clear(NULL);
    SDL_RenderCopy(sdl_renderer, result, NULL, NULL);
    if (screen.soft != NULL && screen.frame != NULL) {
        Screen__Sharpen();
    }
}

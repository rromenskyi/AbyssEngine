#include "Screen.h"
#include "../common/AbyssConfiguration.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "Detail.h"
#include "Draw.h"
#include <math.h>

#define HEIGHT      SCREEN_GAME_HEIGHT
#define MAX_MARGIN  320 // Wider windows have black bars
#define SOFT_HEIGHT (HEIGHT / 2)
#define MARGIN      2 // Around the parts that are copied for a sharp image
#define MIN_SCALE   1.1F

static struct {
    SDL_Texture  *base;  // The picture of the game. Parts that are already in the frame are transparent
    SDL_Texture  *frame; // The same with all pixels of the window, NULL if that is not possible or of no use
    SDL_Texture  *soft;
    int           margin;
    int           frame_width;
    int           frame_height;
    bool          layered; // The renderer can put the parts together
    SDL_BlendMode subtract;
} screen;

int Screen_GetMargin(void) { return screen.margin; }

static int Screen__GetWidth(void) { return SCREEN_GAME_WIDTH + (2 * screen.margin); }

static SDL_Texture *Screen__CreateTarget(int width, int height, SDL_ScaleMode mode) {
    SDL_Texture *result =
        SDL_CreateTexture(sdl_renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, width, height);
    if (result == NULL) {
        LOG_WARN("Could not create a picture with %dx%d pixels: %s", width, height, SDL_GetError());
    } else {
        SDL_SetTextureScaleMode(result, mode);
    }
    return result;
}

static void Screen__CreateBase(void) {
    const int detail = Detail_GetScale();
    // The colors in the base are already multiplied with their opacity
    const SDL_BlendMode layers =
        SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD,
                                   SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD);
    screen.base =
        Screen__CreateTarget(Screen__GetWidth() * detail, HEIGHT * detail,
                             AbyssConfiguration_GetSmoothing() ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);
    screen.layered = screen.base != NULL && SDL_SetTextureBlendMode(screen.base, layers);
    if (!screen.layered) {
        LOG_WARN("Texts cannot be drawn with all pixels of the window");
    }
}

void Screen_CreateSingleton(void) {
    screen.subtract =
        SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_SRC_ALPHA, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_REV_SUBTRACT,
                                   SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_ADD);
    SDL_SetRenderLogicalPresentation(sdl_renderer, Screen__GetWidth(), HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    Screen__CreateBase();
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

// A wide window shows more instead of black bars
static void Screen__UpdateMargin(void) {
    int width;
    int height;
    if (!SDL_GetRenderOutputSize(sdl_renderer, &width, &height) || height <= 0) {
        return;
    }
    const int wanted = ((int)((int64_t)width * HEIGHT / height) - SCREEN_GAME_WIDTH) / 2;
    const int margin = SDL_clamp(wanted, 0, MAX_MARGIN);
    if (margin == screen.margin) {
        return;
    }
    screen.margin = margin;
    SDL_SetRenderLogicalPresentation(sdl_renderer, Screen__GetWidth(), HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    Screen__DestroyTexture(&screen.base);
    Screen__CreateBase();
    Screen__DestroyTexture(&screen.frame);
    Screen__DestroyTexture(&screen.soft);
    screen.frame_width  = 0;
    screen.frame_height = 0;
}

// The size of the window may change at any time
static void Screen__UpdateFrame(void) {
    int window_width;
    int window_height;
    if (!screen.layered || !SDL_GetRenderOutputSize(sdl_renderer, &window_width, &window_height)) {
        return;
    }
    const float scale  = SDL_min((float)window_width / (float)Screen__GetWidth(), (float)window_height / HEIGHT);
    const int   width  = (int)lroundf(scale * (float)Screen__GetWidth());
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
    screen.frame = Screen__CreateTarget(width, height, SDL_SCALEMODE_LINEAR);
    if (screen.frame != NULL && AbyssConfiguration_GetSharpness() > 0) {
        screen.soft = Screen__CreateTarget(Screen__GetWidth() / 2, SOFT_HEIGHT, SDL_SCALEMODE_LINEAR);
        if (screen.soft != NULL && !SDL_SetTextureBlendMode(screen.soft, screen.subtract)) {
            Screen__DestroyTexture(&screen.soft);
        }
    }
}

float Screen_GetScale(void) { return screen.frame == NULL ? 1 : (float)screen.frame_width / (float)Screen__GetWidth(); }

// Every target has its own scale
static void Screen__UseBase(void) {
    SDL_SetRenderTarget(sdl_renderer, screen.base);
    if (screen.base != NULL) {
        SDL_SetRenderScale(sdl_renderer, (float)Detail_GetScale(), (float)Detail_GetScale());
    }
}

static void Screen__Clear(SDL_Texture *target) {
    SDL_SetRenderTarget(sdl_renderer, target);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF);
    SDL_RenderClear(sdl_renderer);
}

void Screen_Begin(void) {
    SDL_SetRenderTarget(sdl_renderer, NULL);
    Screen__UpdateMargin();
    Draw_SetOffset(screen.margin);
    Screen__UpdateFrame();
    if (screen.frame != NULL) {
        Screen__Clear(screen.frame);
    }
    Screen__Clear(screen.base); // The window itself if there is no base
    Screen__UseBase();
}

static SDL_FRect Screen__Stretch(const SDL_FRect *area) {
    const float x = (float)screen.frame_width / (float)Screen__GetWidth();
    const float y = (float)screen.frame_height / HEIGHT;
    return (SDL_FRect){area->x * x, area->y * y, area->w * x, area->h * y};
}

void Screen_DrawSharp(SDL_Texture *texture, const SDL_FRect *source, const SDL_FRect *place) {
    const SDL_FRect  moved = {place->x + (float)Draw_GetOffset(), place->y, place->w, place->h};
    const SDL_FRect *area  = &moved;
    if (screen.frame == NULL) {
        SDL_RenderTexture(sdl_renderer, texture, source, area);
        return;
    }
    const SDL_Rect picture = {0, 0, Screen__GetWidth(), HEIGHT};
    const int      left    = (int)floorf(area->x) - MARGIN;
    const int      top     = (int)floorf(area->y) - MARGIN;
    const SDL_Rect wanted  = {left, top, (int)ceilf(area->x + area->w) + MARGIN - left,
                              (int)ceilf(area->y + area->h) + MARGIN - top};
    SDL_Rect       part;
    SDL_Rect       clip;
    if (!SDL_GetRectIntersection(&wanted, &picture, &part)) {
        return;
    }
    const bool clipped = SDL_RenderClipEnabled(sdl_renderer);
    SDL_GetRenderClipRect(sdl_renderer, &clip);
    SDL_SetRenderClipRect(sdl_renderer, NULL);

    // Everything that is below the image goes to the frame first
    const SDL_FRect part_area = {(float)part.x, (float)part.y, (float)part.w, (float)part.h};
    const SDL_FRect part_dest = Screen__Stretch(&part_area);
    const SDL_FRect dest      = Screen__Stretch(area);
    SDL_SetRenderTarget(sdl_renderer, screen.frame);
    const float     detail      = (float)Detail_GetScale();
    const SDL_FRect part_source = {part_area.x * detail, part_area.y * detail, part_area.w * detail,
                                   part_area.h * detail};
    SDL_RenderTexture(sdl_renderer, screen.base, &part_source, &part_dest);
    if (clipped) {
        const SDL_FRect clip_area  = {(float)clip.x, (float)clip.y, (float)clip.w, (float)clip.h};
        const SDL_FRect clip_dest  = Screen__Stretch(&clip_area);
        const SDL_Rect  frame_clip = {(int)clip_dest.x, (int)clip_dest.y, (int)clip_dest.w, (int)clip_dest.h};
        SDL_SetRenderClipRect(sdl_renderer, &frame_clip);
    }
    SDL_RenderTexture(sdl_renderer, texture, source, &dest);
    SDL_SetRenderClipRect(sdl_renderer, NULL);

    // A border stays in the base, otherwise the transparent part would shine through at the edges
    Screen__UseBase();
    const SDL_Rect inner = {part.x + 1, part.y + 1, part.w - 2, part.h - 2};
    if (inner.w > 0 && inner.h > 0) {
        SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_NONE);
        SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0);
        SDL_FRect hole;
        SDL_RectToFRect(&inner, &hole);
        SDL_RenderFillRect(sdl_renderer, &hole);
    }
    SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF);
    if (clipped) {
        SDL_SetRenderClipRect(sdl_renderer, &clip);
    }
}

// Adds the difference to a softer picture
static void Screen__Sharpen(void) {
    const uint8_t strength = (uint8_t)lroundf(AbyssConfiguration_GetSharpness() * 0xFF);
    SDL_SetTextureAlphaMod(screen.soft, strength);
    SDL_RenderTexture(sdl_renderer, screen.soft, NULL, NULL);
    SDL_SetTextureBlendMode(screen.frame, SDL_BLENDMODE_ADD);
    SDL_SetTextureAlphaMod(screen.frame, strength);
    SDL_RenderTexture(sdl_renderer, screen.frame, NULL, NULL);
    SDL_SetTextureAlphaMod(screen.frame, 0xFF);
}

void Screen_End(void) {
    if (screen.base == NULL) {
        return;
    }
    SDL_Texture *result = screen.base;
    if (screen.frame != NULL) {
        SDL_SetRenderTarget(sdl_renderer, screen.frame);
        SDL_RenderTexture(sdl_renderer, screen.base, NULL, NULL);
        SDL_SetTextureBlendMode(screen.frame, SDL_BLENDMODE_NONE);
        result = screen.frame;
    }
    if (screen.soft != NULL && screen.frame != NULL) {
        SDL_SetRenderTarget(sdl_renderer, screen.soft);
        SDL_RenderTexture(sdl_renderer, screen.frame, NULL, NULL);
    }
    Screen__Clear(NULL);
    SDL_RenderTexture(sdl_renderer, result, NULL, NULL);
    if (screen.soft != NULL && screen.frame != NULL) {
        Screen__Sharpen();
    }
}

#include "SharpFont.h"
#include "../common/FileManager.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#ifdef __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#endif
#include "../../external/stb/stb_truetype.h"
#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif

#define MAX_STRETCH 1.25F // Texts keep the width they have in the game, within these limits
#define MIN_STRETCH 0.8F

struct SharpFont {
    const char    *path;
    bool           loaded; // Or not found
    uint8_t       *data;
    stbtt_fontinfo info;
};

static SharpFont fonts[] = {{.path = SHARP_FONT_TITLE}, {.path = SHARP_FONT_FORMAL}};

const SharpFont *SharpFont_Find(const char *path) {
    SharpFont *font = &fonts[strstr(path, "formal") != NULL ? 1 : 0];
    if (!font->loaded) {
        font->loaded = true;
        size_t size  = 0;
        if (FileManager_FileExists(font->path)) {
            font->data = FileManager_ReadFile(font->path, &size);
        }
        if (font->data != NULL && (size < 64 || !stbtt_InitFont(&font->info, font->data, 0))) {
            LOG_WARN("The font '%s' cannot be used", font->path);
            free(font->data);
            font->data = NULL;
        }
    }
    return font->data == NULL ? NULL : font;
}

void SharpFont_DestroyAll(void) {
    for (size_t i = 0; i < sizeof(fonts) / sizeof(fonts[0]); i++) {
        free(fonts[i].data);
        fonts[i].data   = NULL;
        fonts[i].loaded = false;
    }
}

static float SharpFont__GetCapitalHeight(const SharpFont *font) {
    int left;
    int bottom;
    int right;
    int top;
    return stbtt_GetCodepointBox(&font->info, 'H', &left, &bottom, &right, &top) ? (float)top : 0;
}

// The width in units of the font, or zero if a letter is missing
static float SharpFont__Measure(const SharpFont *font, const char *text) {
    float result = 0;
    for (const uint8_t *ch = (const uint8_t *)text; *ch != '\0'; ch++) {
        int advance;
        int bearing;
        if (*ch != ' ' && stbtt_FindGlyphIndex(&font->info, *ch) == 0) {
            return 0;
        }
        stbtt_GetCodepointHMetrics(&font->info, *ch, &advance, &bearing);
        result += (float)(advance + stbtt_GetCodepointKernAdvance(&font->info, ch[0], ch[1]));
    }
    return result;
}

static void SharpFont__DrawLetter(const SharpFont *font, int letter, float x, float baseline, float scale_x,
                                  float scale_y, uint8_t *opacity, int width, int height) {
    int            letter_width;
    int            letter_height;
    int            left;
    int            top;
    const float    whole  = floorf(x);
    unsigned char *pixels = stbtt_GetCodepointBitmapSubpixel(&font->info, scale_x, scale_y, x - whole, 0, letter,
                                                             &letter_width, &letter_height, &left, &top);
    for (int row = 0; pixels != NULL && row < letter_height; row++) {
        for (int column = 0; column < letter_width; column++) {
            const int target_x = (int)whole + left + column;
            const int target_y = (int)lroundf(baseline) + top + row;
            if (target_x >= 0 && target_y >= 0 && target_x < width && target_y < height) {
                uint8_t      *target = &opacity[(target_y * width) + target_x];
                const uint8_t value  = pixels[(row * letter_width) + column];
                *target              = *target > value ? *target : value;
            }
        }
    }
    stbtt_FreeBitmap(pixels, NULL);
}

SDL_Texture *SharpFont_Render(const SharpFont *font, const char *text, const TextStyle *style, float scale) {
    const float capital = SharpFont__GetCapitalHeight(font);
    const float length  = SharpFont__Measure(font, text);
    const int   width   = (int)ceilf((float)style->width * scale);
    const int   height  = (int)ceilf((float)style->height * scale);
    if (capital <= 0 || length <= 0 || style->capital_height <= 0 || width <= 0 || height <= 0) {
        return NULL;
    }
    const float normal  = style->capital_height * scale / capital;
    const float wanted  = (float)style->width * scale / (length * normal);
    const float stretch = SDL_clamp(wanted, MIN_STRETCH, MAX_STRETCH);
    // Texts that are still too long get smaller, so that nothing is cut off
    const float scale_y = normal * SDL_min(wanted / stretch, 1);
    const float scale_x = scale_y * stretch;
    uint8_t    *opacity = calloc((size_t)width * (size_t)height, 1);
    uint32_t   *pixels  = malloc((size_t)width * (size_t)height * sizeof(uint32_t));
    FAIL_IF_NULL(opacity);
    FAIL_IF_NULL(pixels);
    float x = ((float)width - (length * scale_x)) / 2;
    for (const uint8_t *ch = (const uint8_t *)text; *ch != '\0'; ch++) {
        int advance;
        int bearing;
        SharpFont__DrawLetter(font, *ch, x, style->baseline * scale, scale_x, scale_y, opacity, width, height);
        stbtt_GetCodepointHMetrics(&font->info, *ch, &advance, &bearing);
        x += (float)(advance + stbtt_GetCodepointKernAdvance(&font->info, ch[0], ch[1])) * scale_x;
    }
    const uint32_t color =
        (uint32_t)style->color.r << 24 | (uint32_t)style->color.g << 16 | (uint32_t)style->color.b << 8;
    for (int i = 0; i < width * height; i++) {
        pixels[i] = color | opacity[i];
    }
    SDL_Texture *result =
        SDL_CreateTexture(sdl_renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STATIC, width, height);
    if (result != NULL) {
        SDL_UpdateTexture(result, NULL, pixels, width * (int)sizeof(uint32_t));
        SDL_SetTextureBlendMode(result, SDL_BLENDMODE_BLEND);
    }
    free(pixels);
    free(opacity);
    return result;
}

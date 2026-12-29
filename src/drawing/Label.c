#include "Label.h"
#include "../common/AbyssConfiguration.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "Draw.h"
#include "Screen.h"
#include "SharpFont.h"
#include <stdio.h>

struct Label {
    DC6             *DC6;
    Font            *Font;
    const Palette   *Palette;
    SDL_Texture     *texture;
    uint16_t         width;
    uint16_t         height;
    label_align_t    horizontal_align;
    label_align_t    vertical_align;
    int              offset_x;
    int              offset_y;
    char            *text;
    SDL_Color        color;
    const SharpFont *sharp_font; // NULL if there is none
    SDL_Texture     *sharp_texture;
    int              sharp_height; // In pixels of the game
    float            sharp_scale;  // The scale the texture was made for, zero if it was not tried yet
};

void Label__UpdateOffsets(Label *Label);
void Label__ApplyColor(const Label *label);

static void Label__DestroySharp(Label *label) {
    if (label->sharp_texture != NULL) {
        SDL_DestroyTexture(label->sharp_texture);
    }
    label->sharp_texture = NULL;
    label->sharp_scale   = 0;
}

Label *Label_Create(const char *font_path, const char *palette_name) {
    char dc6_path[4096];

    Label *result = malloc(sizeof(Label));
    FAIL_IF_NULL(result);
    memset(result, 0, sizeof(Label));

    memset(dc6_path, 0, sizeof(dc6_path));
    snprintf(dc6_path, sizeof(dc6_path), font_path, AbyssConfiguration_GetLocale());
    strncat(dc6_path, ".DC6", sizeof(dc6_path) - strlen(dc6_path) - 1);

    result->color      = (SDL_Color){0xFF, 0xFF, 0xFF, 0xFF};
    result->Font       = Font_Load(font_path);
    result->DC6        = DC6_Load(dc6_path);
    result->Palette    = Palette_Get(palette_name);
    result->sharp_font = SharpFont_Find(font_path);

    return result;
}

void Label_Destroy(Label **label) {
    if ((*label)->texture != NULL) {
        SDL_DestroyTexture((*label)->texture);
    }

    Label__DestroySharp(*label);

    if ((*label)->text != NULL) {
        free((*label)->text);
    }

    Font_Destroy((*label)->Font);
    DC6_Destroy(&(*label)->DC6);

    free((*label));
    *label = NULL;
}

void Label_InitializeCaches(void) { LOG_DEBUG("Initializing Label caches..."); }

void Label_FinalizeCaches(void) { LOG_DEBUG("Finalizing Label caches..."); }

void Label_SetText(Label *label, const char *text) {
    if (label->text != NULL && text != NULL && strcmp(label->text, text) == 0) {
        return;
    }

    if (label->texture != NULL) {
        SDL_DestroyTexture(label->texture);
        label->texture = NULL;
    }

    Label__DestroySharp(label);
    free(label->text);
    label->text   = NULL;
    label->width  = 0;
    label->height = 0;

    if (text == NULL || text[0] == '\0') {
        return;
    }

    label->text = strdup(text);
    FAIL_IF_NULL(label->text);

    for (const char *ch = text; *ch; ch++) {
        uint16_t frame_index;
        uint8_t  frame_width;
        uint32_t frame_height;

        Font_GetGlyphMetrics(label->Font, (uint8_t)*ch, &frame_index, &frame_width, NULL);
        DC6_GetFrameSize(label->DC6, frame_index, NULL, &frame_height);

        label->width  += frame_width;
        label->height  = label->height > frame_height ? label->height : frame_height;
    }

    if (label->width == 0 || label->height == 0) {
        return;
    }

    label->texture = SDL_CreateTexture(sdl_renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STATIC, label->width,
                                       label->height);
    FAIL_IF_NULL(label->texture);

    uint32_t *pixels = malloc((label->width * label->height) * sizeof(uint32_t));
    FAIL_IF_NULL(pixels);
    memset(pixels, 0, (label->width * label->height) * sizeof(uint32_t));

    int offset_x = 0;
    for (const char *ch = text; *ch; ch++) {
        uint16_t frame_index;
        uint32_t frame_width;
        uint8_t  glyph_width;
        uint32_t frame_height;

        Font_GetGlyphMetrics(label->Font, (uint8_t)*ch, &frame_index, &glyph_width, NULL);
        DC6_GetFrameSize(label->DC6, frame_index, &frame_width, &frame_height);

        const uint8_t *frame_pixel_data = DC6_GetFramePixelData(label->DC6, frame_index);

        for (uint32_t y = 0; y < frame_height; y++) {
            if (y >= label->height) {
                break;
            }
            for (uint32_t x = 0; x < frame_width; x++) {
                if (x + offset_x >= label->width) {
                    break;
                }
                const uint8_t  palette_index = frame_pixel_data[(y * frame_width) + x];
                const uint32_t pixel_index   = (y * label->width) + x + offset_x;

                if (palette_index == 0) {
                    continue;
                }

                pixels[pixel_index] = label->Palette->entries[palette_index];
            }
        }

        offset_x += glyph_width;
    }

    SDL_UpdateTexture(label->texture, NULL, pixels, label->width * 4);
    SDL_SetTextureBlendMode(label->texture, SDL_BLENDMODE_BLEND);
    free(pixels);

    Label__ApplyColor(label);

    Label__UpdateOffsets(label);
}

// Finds out what the text looks like, so that the sharp one takes its place
static TextStyle Label__GetStyle(const Label *label) {
    TextStyle result = {.width = label->width, .height = label->height};
    uint16_t  frame;
    uint32_t  width;
    uint32_t  height;
    int       top     = -1;
    int       bottom  = -1;
    uint32_t  sums[3] = {0, 0, 0};
    uint32_t  count   = 0;
    Font_GetGlyphMetrics(label->Font, 'H', &frame, NULL, NULL);
    DC6_GetFrameSize(label->DC6, frame, &width, &height);
    const uint8_t *pixels = DC6_GetFramePixelData(label->DC6, frame);
    // Letters are darker at their edges, take the colors of the brighter half
    uint32_t brightest = 0;
    for (int pass = 0; pass < 2; pass++) {
        for (uint32_t i = 0; i < width * height; i++) {
            const uint32_t color = pixels[i] == 0 ? 0 : label->Palette->entries[pixels[i]];
            const uint32_t light = (color >> 24) + ((color >> 16) & 0xFF) + ((color >> 8) & 0xFF);
            if (pixels[i] == 0) {
                continue;
            }
            if (pass == 0) {
                brightest = light > brightest ? light : brightest;
                top       = top < 0 ? (int)(i / width) : top;
                bottom    = (int)(i / width);
            } else if (light * 2 >= brightest) {
                for (int channel = 0; channel < 3; channel++) {
                    sums[channel] += (color >> (24 - (channel * 8))) & 0xFF;
                }
                count++;
            }
        }
    }
    if (count > 0) {
        result.capital_height  = (float)(bottom - top + 1);
        result.height         += (bottom - top + 1) / 2; // For the parts below the line
        result.baseline        = (float)(bottom + 1);
        result.color =
            (SDL_Color){(uint8_t)(sums[0] / count), (uint8_t)(sums[1] / count), (uint8_t)(sums[2] / count), 0xFF};
    }
    return result;
}

void Label_Draw(Label *label, int x, int y) {
    if (label->texture == NULL) {
        return;
    }
    const float scale = Screen_GetScale();
    if (scale > 1 && label->sharp_font != NULL && label->sharp_scale != scale) {
        Label__DestroySharp(label);
        const TextStyle style = Label__GetStyle(label);
        label->sharp_texture  = SharpFont_Render(label->sharp_font, label->text, &style, scale);
        label->sharp_scale    = scale;
        label->sharp_height   = style.height;
        Label__ApplyColor(label);
    }
    if (scale > 1 && label->sharp_texture != NULL) {
        const SDL_FRect area = {(float)(x + label->offset_x), (float)(y + label->offset_y), (float)label->width,
                                (float)label->sharp_height};
        Screen_DrawSharp(label->sharp_texture, NULL, &area);
        return;
    }
    const SDL_Rect dest = {x + label->offset_x, y + label->offset_y, label->width, label->height};
    Draw_Texture(label->texture, NULL, &dest);
}

int Label_GetWidth(const Label *Label) { return Label->width; }

void Label_SetColor(Label *label, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    label->color = (SDL_Color){r, g, b, a};
    if (label->texture != NULL) {
        Label__ApplyColor(label);
    }
}

void Label__ApplyColor(const Label *label) {
    SDL_SetTextureColorMod(label->texture, label->color.r, label->color.g, label->color.b);
    SDL_SetTextureAlphaMod(label->texture, label->color.a);
    if (label->sharp_texture != NULL) {
        SDL_SetTextureColorMod(label->sharp_texture, label->color.r, label->color.g, label->color.b);
        SDL_SetTextureAlphaMod(label->sharp_texture, label->color.a);
    }
}

void Label_SetAlignment(Label *label, label_align_t horizontal, label_align_t vertical) {
    label->horizontal_align = horizontal;
    label->vertical_align   = vertical;
    Label__UpdateOffsets(label);
}
void Label__UpdateOffsets(Label *label) {
    switch (label->horizontal_align) {
    case LABEL_ALIGN_BEGIN:
        label->offset_x = 0;
        break;
    case LABEL_ALIGN_CENTER:
        label->offset_x = -label->width / 2;
        break;
    case LABEL_ALIGN_END:
        label->offset_x = -label->width;
        break;
    default:
        LOG_FATAL("Invalid horizontal alignment value: %d", label->horizontal_align);
    }

    switch (label->vertical_align) {
    case LABEL_ALIGN_BEGIN:
        label->offset_y = 0;
        break;
    case LABEL_ALIGN_CENTER:
        label->offset_y = -label->height / 2;
        break;
    case LABEL_ALIGN_END:
        label->offset_y = -label->height;
        break;
    default:
        LOG_FATAL("Invalid vertical alignment value: %d", label->vertical_align);
    }
}

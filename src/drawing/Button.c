#include "Button.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../managers/InputManager.h"
#include "Label.h"
#include "Sprite.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUTTON_FRAME_NORMAL 0
#define BUTTON_MAX_LINES    2
#define BUTTON_LINE_HEIGHT  16

typedef struct ButtonStyleInfo {
    const char *sprite_path;
    int         width;
    int         height;
    int         segments; // Horizontal frames per state; the pressed frames follow the normal ones
} ButtonStyleInfo;

static const ButtonStyleInfo button_styles[] = {
    [BUTTON_STYLE_WIDE]   = {WIDE_BUTTON_BLANK,   272, 35, 2},
    [BUTTON_STYLE_MEDIUM] = {MEDIUM_BUTTON_BLANK, 128, 35, 1},
    [BUTTON_STYLE_TALL]   = {TALL_BUTTON_BLANK,   168, 60, 1},
    [BUTTON_STYLE_SMALL]  = {SMALL_BUTTON_BLANK,  96,  32, 1},
};

struct Button {
    const ButtonStyleInfo *style;
    Sprite                *sprite;
    Label                 *labels[BUTTON_MAX_LINES];
    int                    line_count;
    int                    x;
    int                    y;
    bool                   mouse_was_down;
    bool                   armed; // The current mouse press started on this button
    bool                   hovered;
    bool                   enabled;
};

Button *Button_Create(ButtonStyle style, const char *text, int x, int y) {
    Button *result = malloc(sizeof(Button));
    FAIL_IF_NULL(result);
    memset(result, 0, sizeof(Button));

    result->style   = &button_styles[style];
    result->x       = x;
    result->y       = y;
    result->enabled = true;

    result->sprite = Sprite_Create(result->style->sprite_path, PALETTE_UNITS);
    Sprite_SetBlendMode(result->sprite, SDL_BLENDMODE_BLEND);

    while (text != NULL && result->line_count < BUTTON_MAX_LINES) {
        char        line[64];
        const char *line_end = strchr(text, '\n');
        const int   length   = (int)(line_end == NULL ? strlen(text) : (size_t)(line_end - text));
        snprintf(line, sizeof(line), "%.*s", length, text);

        Label *label = Label_Create(FONTS_FONTEXOCET10, PALETTE_UNITS);
        Label_SetText(label, line);
        Label_SetColor(label, 0x64, 0x64, 0x64, 0xFF);
        Label_SetAlignment(label, LABEL_ALIGN_CENTER, LABEL_ALIGN_CENTER);
        result->labels[result->line_count++] = label;

        text = line_end == NULL ? NULL : line_end + 1;
    }

    return result;
}

void Button_Destroy(Button **button) {
    for (int i = 0; i < (*button)->line_count; i++) {
        Label_Destroy(&(*button)->labels[i]);
    }
    Sprite_Destroy(&(*button)->sprite);

    free(*button);
    *button = NULL;
}

void Button_SetEnabled(Button *button, bool enabled) {
    if (button->enabled == enabled) {
        return;
    }

    const uint8_t brightness = enabled ? 0xFF : 0x80;
    button->enabled          = enabled;
    button->armed            = false;
    Sprite_SetColorMod(button->sprite, brightness, brightness, brightness);
}

void Button_Draw(const Button *button) {
    const bool pressed = button->armed && button->hovered;
    const int  offset  = pressed ? 2 : 0;

    Sprite_DrawMulti(button->sprite, pressed ? button->style->segments : BUTTON_FRAME_NORMAL, button->x, button->y,
                     button->style->segments, 1);

    const int first_line_y =
        button->y + (button->style->height / 2) - ((button->line_count - 1) * BUTTON_LINE_HEIGHT / 2);
    for (int i = 0; i < button->line_count; i++) {
        Label_Draw(button->labels[i], button->x + (button->style->width / 2) - offset,
                   first_line_y + (i * BUTTON_LINE_HEIGHT) + offset);
    }
}

bool Button_Update(Button *button) {
    int  mouse_x;
    int  mouse_y;
    bool mouse_down;
    InputManager_GetMousePosition(&mouse_x, &mouse_y);
    InputManager_GetMouseButtons(&mouse_down, NULL, NULL);

    button->hovered = mouse_x >= button->x && mouse_x < button->x + button->style->width && mouse_y >= button->y &&
                      mouse_y < button->y + button->style->height;

    bool clicked = false;
    if (mouse_down && !button->mouse_was_down) {
        button->armed = button->enabled && button->hovered;
    } else if (!mouse_down) {
        clicked       = button->armed && button->hovered;
        button->armed = false;
    }

    button->mouse_was_down = mouse_down;
    return clicked;
}

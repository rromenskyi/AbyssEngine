#include "TextBox.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../managers/InputManager.h"
#include "../managers/TouchManager.h"
#include "Label.h"
#include "Sprite.h"
#include <stdlib.h>
#include <string.h>

#define TEXTBOX_WIDTH       169
#define TEXTBOX_HEIGHT      26
#define TEXTBOX_PADDING     6
#define TEXTBOX_CARET_WIDTH 8
#define TEXTBOX_BLINK_MS    500
#define TEXTBOX_EDIT_Y      145 // While the keyboard covers the lower part of the screen
#define TEXTBOX_TOUCH_EDGE  12  // Fingers do not have to be exact

struct TextBox {
    Sprite       *sprite;
    Label        *label;
    TextBoxFilter filter;
    char         *text;
    uint32_t      max_length;
    int           x;
    int           y;
    uint64_t      blink_time;
    bool          editing; // Always with a keyboard, with fingers only after touching it
    bool          mouse_was_down;
};

TextBox *TextBox_Create(int x, int y, uint32_t max_length, TextBoxFilter filter) {
    TextBox *result = malloc(sizeof(TextBox));
    FAIL_IF_NULL(result);
    memset(result, 0, sizeof(TextBox));

    result->x          = x;
    result->y          = y;
    result->max_length = max_length;
    result->filter     = filter;
    result->text       = calloc(max_length + 1, 1);
    FAIL_IF_NULL(result->text);

    result->sprite = Sprite_Create(TEXTBOX_BLANK, PALETTE_UNITS);
    result->label  = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->label, LABEL_ALIGN_BEGIN, LABEL_ALIGN_CENTER);

    result->mouse_was_down = true;
    result->editing        = !TouchManager_IsActive();
    if (result->editing) {
        InputManager_StartTextInput();
    }
    return result;
}

void TextBox_Destroy(TextBox **text_box) {
    InputManager_StopTextInput();

    Label_Destroy(&(*text_box)->label);
    Sprite_Destroy(&(*text_box)->sprite);

    free((*text_box)->text);
    free(*text_box);
    *text_box = NULL;
}

static int TextBox__GetY(const TextBox *text_box) {
    return text_box->editing && TouchManager_IsActive() ? SDL_min(text_box->y, TEXTBOX_EDIT_Y) : text_box->y;
}

static void TextBox__SetEditing(TextBox *text_box, bool editing) {
    if (text_box->editing == editing) {
        return;
    }
    text_box->editing = editing;
    if (editing) {
        InputManager_StartTextInput();
        InputManager_SetTextInput(text_box->text);
    } else {
        InputManager_StopTextInput();
    }
}

// The keyboard on the screen comes when the text box is touched, and goes with any other touch
static void TextBox__UpdateTouch(TextBox *text_box, bool active) {
    SDL_Point      point;
    bool           down;
    const SDL_Rect area = {text_box->x - TEXTBOX_TOUCH_EDGE, TextBox__GetY(text_box) - TEXTBOX_TOUCH_EDGE,
                           TEXTBOX_WIDTH + (2 * TEXTBOX_TOUCH_EDGE), TEXTBOX_HEIGHT + (2 * TEXTBOX_TOUCH_EDGE)};
    InputManager_GetMousePosition(&point.x, &point.y);
    InputManager_GetMouseButtons(&down, NULL, NULL);
    if (down && !text_box->mouse_was_down) {
        TextBox__SetEditing(text_box, active && SDL_PointInRect(&point, &area));
    }
    text_box->mouse_was_down = down;
    if (!active || InputManager_IsKeyPressed(SDL_SCANCODE_RETURN) || !InputManager_IsTextInputActive()) {
        TextBox__SetEditing(text_box, false); // Also after the system has closed the keyboard
    }
}

void TextBox_Draw(const TextBox *text_box) {
    const int y = TextBox__GetY(text_box);
    Sprite_DrawMulti(text_box->sprite, 0, text_box->x, y, 1, 1);

    // Text that is too long is scrolled so that its end stays visible
    const SDL_Rect clip = {text_box->x + TEXTBOX_PADDING, y, TEXTBOX_WIDTH - (2 * TEXTBOX_PADDING), TEXTBOX_HEIGHT};
    const int      text_width = Label_GetWidth(text_box->label);
    const int      overflow   = text_width + TEXTBOX_CARET_WIDTH - clip.w;
    const int      text_x     = clip.x - (overflow > 0 ? overflow : 0);
    const int      text_y     = y + (TEXTBOX_HEIGHT / 2);

    SDL_RenderSetClipRect(sdl_renderer, &clip);
    Label_Draw(text_box->label, text_x, text_y);
    if (text_box->editing && (text_box->blink_time / TEXTBOX_BLINK_MS) % 2 == 0) {
        const SDL_Rect caret = {text_x + text_width + 1, text_y + 5, TEXTBOX_CARET_WIDTH - 1, 2};
        SDL_SetRenderDrawColor(sdl_renderer, 0xFF, 0xFF, 0xFF, 0xFF);
        SDL_RenderFillRect(sdl_renderer, &caret);
        SDL_SetRenderDrawColor(sdl_renderer, 0x00, 0x00, 0x00, 0xFF); // Also used to clear the screen
    }
    SDL_RenderSetClipRect(sdl_renderer, NULL);
}

const char *TextBox_GetText(const TextBox *text_box) { return text_box->text; }

void TextBox_Update(TextBox *text_box, uint64_t delta, bool active) {
    text_box->blink_time += delta;
    if (TouchManager_IsActive()) {
        TextBox__UpdateTouch(text_box, active);
        if (!text_box->editing) {
            return;
        }
    }

    const char *input = InputManager_GetTextInput();
    if (strcmp(input, text_box->text) == 0) {
        return;
    }

    if (active) {
        uint32_t length = 0;
        memset(text_box->text, 0, text_box->max_length + 1);
        for (const char *ch = input; *ch && length < text_box->max_length; ch++) {
            if (text_box->filter == NULL || text_box->filter(text_box->text, *ch)) {
                text_box->text[length++] = *ch;
            }
        }
        Label_SetText(text_box->label, text_box->text);
        text_box->blink_time = 0;
    }

    // Drop everything that was not accepted, so that backspace removes the last visible character
    InputManager_SetTextInput(text_box->text);
}

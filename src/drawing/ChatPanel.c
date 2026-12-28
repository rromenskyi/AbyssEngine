#include "ChatPanel.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../managers/InputManager.h"
#include "../managers/TouchManager.h"
#include "Label.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINES   6
#define LINE_TIME   12000 // Milliseconds
#define LINE_HEIGHT 18
#define TEXT_X      14
#define FIRST_Y     170 // Above it is the picture of the hireling
#define INPUT_Y     145 // The keyboard of an iPad covers the lower half
#define SPEAKERS_X  790
#define SPEAKERS_Y  32
#define CARET_TIME  500

typedef struct ChatLine {
    Label *label;
    int    time; // Until it disappears
} ChatLine;

struct ChatPanel {
    ChatLine lines[MAX_LINES]; // The newest is the last one
    Label   *input;
    Label   *speakers;
    bool     writing;
    bool     enter_was_down;
    bool     escape_was_down;
    uint64_t caret_time;
};

static Label *ChatPanel__CreateLabel(label_align_t align) {
    Label *result = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result, align, LABEL_ALIGN_BEGIN);
    return result;
}

ChatPanel *ChatPanel_Create(void) {
    ChatPanel *result = calloc(1, sizeof(ChatPanel));
    FAIL_IF_NULL(result);
    result->enter_was_down  = true;
    result->escape_was_down = true;
    result->input           = ChatPanel__CreateLabel(LABEL_ALIGN_BEGIN);
    result->speakers        = ChatPanel__CreateLabel(LABEL_ALIGN_END);
    Label_SetColor(result->input, 0xFF, 0xE0, 0x90, 0xFF);
    Label_SetColor(result->speakers, 0x80, 0xC0, 0xFF, 0xFF);
    for (int i = 0; i < MAX_LINES; i++) {
        result->lines[i].label = ChatPanel__CreateLabel(LABEL_ALIGN_BEGIN);
    }
    return result;
}

void ChatPanel_Destroy(ChatPanel **panel) {
    if (*panel == NULL) {
        return;
    }
    if ((*panel)->writing) {
        InputManager_StopTextInput();
    }
    for (int i = 0; i < MAX_LINES; i++) {
        Label_Destroy(&(*panel)->lines[i].label);
    }
    Label_Destroy(&(*panel)->input);
    Label_Destroy(&(*panel)->speakers);
    free(*panel);
    *panel = NULL;
}

void ChatPanel_Add(ChatPanel *panel, const char *name, const char *text) {
    char           line[CHAT_TEXT_LENGTH + HERO_NAME_MAX_LENGTH + 4];
    const ChatLine oldest = panel->lines[0];
    memmove(&panel->lines[0], &panel->lines[1], (MAX_LINES - 1) * sizeof(ChatLine));
    snprintf(line, sizeof(line), "%s: %s", name, text);
    panel->lines[MAX_LINES - 1] = (ChatLine){oldest.label, LINE_TIME};
    Label_SetText(oldest.label, line);
}

bool ChatPanel_IsWriting(const ChatPanel *panel) { return panel != NULL && panel->writing; }

void ChatPanel_SetSpeakers(ChatPanel *panel, const char *names) { Label_SetText(panel->speakers, names); }

// The letters of the game do not have more
static void ChatPanel__Copy(const char *source, char text[CHAT_TEXT_LENGTH + 1]) {
    size_t length = 0;
    for (; *source != '\0' && length < CHAT_TEXT_LENGTH; source++) {
        if (*source >= ' ' && *source <= '~') {
            text[length++] = *source;
        }
    }
    text[length] = '\0';
}

static void ChatPanel__SetWriting(ChatPanel *panel, bool writing) {
    panel->writing = writing;
    if (writing) {
        InputManager_StartTextInput();
    } else {
        InputManager_StopTextInput();
    }
}

bool ChatPanel_Update(ChatPanel *panel, uint64_t delta, char text[CHAT_TEXT_LENGTH + 1]) {
    const bool alt = InputManager_IsKeyPressed(SDL_SCANCODE_LALT) || InputManager_IsKeyPressed(SDL_SCANCODE_RALT);
    const bool window_key = alt && !TouchManager_IsActive(); // There is no window to change on tablets
    const bool enter_down =
        !window_key && (InputManager_IsKeyPressed(SDL_SCANCODE_RETURN) || // With Alt it is for the window
                        InputManager_IsKeyPressed(SDL_SCANCODE_KP_ENTER));
    const bool escape_down = InputManager_IsKeyPressed(SDL_SCANCODE_ESCAPE);
    const bool enter_hit   = enter_down && !panel->enter_was_down;
    const bool escape_hit  = escape_down && !panel->escape_was_down;
    panel->enter_was_down  = enter_down;
    panel->escape_was_down = escape_down;
    for (int i = 0; i < MAX_LINES; i++) {
        panel->lines[i].time -= SDL_min(panel->lines[i].time, (int)SDL_min(delta, 1000));
    }
    if (!panel->writing) {
        if (enter_hit) {
            ChatPanel__SetWriting(panel, true);
        }
        return false;
    }
    char line[CHAT_TEXT_LENGTH + 4];
    ChatPanel__Copy(InputManager_GetTextInput(), text);
    panel->caret_time += delta;
    snprintf(line, sizeof(line), "> %s%s", text, panel->caret_time / CARET_TIME % 2 == 0 ? "_" : "");
    Label_SetText(panel->input, line);
    // Tablets have a key that only hides the keyboard
    const bool hidden = TouchManager_IsActive() && !InputManager_IsTextInputActive();
    if (enter_hit || escape_hit || hidden) {
        ChatPanel__SetWriting(panel, false);
    }
    return enter_hit && text[0] != '\0';
}

void ChatPanel_Draw(const ChatPanel *panel) {
    for (int i = 0; i < MAX_LINES; i++) {
        if (panel->lines[i].time > 0) {
            Label_Draw(panel->lines[i].label, TEXT_X, FIRST_Y + (i * LINE_HEIGHT));
        }
    }
    if (panel->writing) {
        const SDL_Rect back = {TEXT_X - 6, INPUT_Y - 3, 620, LINE_HEIGHT + 4};
        SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xB0);
        SDL_RenderFillRect(sdl_renderer, &back);
        SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF); // Used to clear the screen
        Label_Draw(panel->input, TEXT_X, INPUT_Y);
    }
    Label_Draw(panel->speakers, SPEAKERS_X, SPEAKERS_Y);
}

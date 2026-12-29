#include "Dialog.h"
#include "../audio/GameSound.h"
#include "../common/GameText.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../common/TextLines.h"
#include "../managers/AudioManager.h"
#include "../managers/InputManager.h"
#include "../managers/TouchManager.h"
#include "Draw.h"
#include "Label.h"
#include <stdlib.h>

#define CENTER_X      400
#define TOP           70
#define MENU_WIDTH    220 // Or more for long texts
#define MENU_MARGIN   20
#define TEXT_WIDTH    420
#define TITLE_HEIGHT  30
#define ROW_HEIGHT    20
#define VISIBLE_LINES 9
#define TOUCH_WIDTH   340 // The menu for fingers
#define TOUCH_ROW     46
#define TOUCH_TITLE   38
#define TEXT_COLUMNS  50
#define READING_TIME  60   // Milliseconds per character, if there is no sound
#define CLOSING_TIME  2000 // The text stays for a moment after the last word

struct Dialog {
    DataTable   *sounds;
    Label       *title;
    Label       *choice_labels[DIALOG_CHOICE_COUNT];
    Label       *line_labels[VISIBLE_LINES + 1]; // One more, because lines may be visible in part
    DialogChoice choices[DIALOG_CHOICE_COUNT];
    int          choice_count; // Zero if the menu is closed
    bool         speaking;
    TextLines    text;
    uint32_t     elapsed;
    uint32_t     duration;
    bool         mouse_was_down;
    bool         armed; // The mouse button was pressed while the dialog was open
    DialogChoice pressed;
};

Dialog *Dialog_Create(void) {
    static const struct {
        const char *key;
        const char *fallback;
    } names[DIALOG_CHOICE_COUNT] = {
        [DIALOG_CHOICE_QUEST]        = {"qstsa1q1",        "Den of Evil"            },
        [DIALOG_CHOICE_RAVEN]        = {"qstsa1q2",        "Sisters' Burial Grounds"},
        [DIALOG_CHOICE_HIRE]         = {"NPCMenuHire",     "hire"                   },
        [DIALOG_CHOICE_REVIVE]       = {"hireresurrect",   "resurrect"              },
        [DIALOG_CHOICE_OFFER_1]      = {"NPCMenuHire",     "hire"                   },
        [DIALOG_CHOICE_OFFER_2]      = {"NPCMenuHire",     "hire"                   },
        [DIALOG_CHOICE_OFFER_3]      = {"NPCMenuHire",     "hire"                   },
        [DIALOG_CHOICE_INTRODUCTION] = {"Intro",           "introduction"           },
        [DIALOG_CHOICE_GOSSIP]       = {"NPCGossipMenu",   "gossip"                 },
        [DIALOG_CHOICE_TRADE]        = {"NPCMenuTrade",    "trade"                  },
        [DIALOG_CHOICE_GAMBLE]       = {"NPCMenuGamble",   "gamble"                 },
        [DIALOG_CHOICE_CAIN]         = {"qstsa1q4",        "The Search for Cain"    },
        [DIALOG_CHOICE_IDENTIFY]     = {"NPCMenuIdentify", "identify items"         },
        [DIALOG_CHOICE_NAME]         = {"",                "your name on an item"   },
        [DIALOG_CHOICE_LEAVE]        = {"NPCMenuLeave",    "leave"                  },
    };
    Dialog *result = calloc(1, sizeof(Dialog));
    FAIL_IF_NULL(result);
    result->sounds = GameSound_LoadTable();
    result->title  = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->title, LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);
    Label_SetColor(result->title, 0xC8, 0xB0, 0x70, 0xFF);
    for (int i = 0; i < DIALOG_CHOICE_COUNT; i++) {
        result->choice_labels[i] = Label_Create(TouchManager_IsActive() ? FONTS_FONT24 : FONTS_FONT16, PALETTE_UNITS);
        Label_SetAlignment(result->choice_labels[i], LABEL_ALIGN_CENTER, LABEL_ALIGN_CENTER);
        Label_SetText(result->choice_labels[i], GameText_Get(names[i].key, names[i].fallback));
    }
    for (int i = 0; i <= VISIBLE_LINES; i++) {
        result->line_labels[i] = Label_Create(FONTS_FONT16, PALETTE_UNITS);
        Label_SetAlignment(result->line_labels[i], LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);
    }
    return result;
}

void Dialog_Destroy(Dialog **dialog) {
    if (*dialog == NULL) {
        return;
    }
    AudioManager_StopSpeech();
    DataTable_Destroy(&(*dialog)->sounds);
    Label_Destroy(&(*dialog)->title);
    for (int i = 0; i < DIALOG_CHOICE_COUNT; i++) {
        Label_Destroy(&(*dialog)->choice_labels[i]);
    }
    for (int i = 0; i <= VISIBLE_LINES; i++) {
        Label_Destroy(&(*dialog)->line_labels[i]);
    }
    free(*dialog);
    *dialog = NULL;
}

void Dialog_Open(Dialog *dialog, const char *name, unsigned choices) {
    Label_SetText(dialog->title, name);
    dialog->choice_count = 0;
    for (int i = 0; i < DIALOG_CHOICE_COUNT; i++) {
        if ((choices & (1U << i)) != 0) {
            dialog->choices[dialog->choice_count++] = (DialogChoice)i;
        }
    }
    dialog->speaking = false;
    dialog->armed    = false;
}

void Dialog_SetChoiceText(Dialog *dialog, DialogChoice choice, const char *text) {
    Label_SetText(dialog->choice_labels[choice], text);
}

static uint32_t Dialog__Speak(const Dialog *dialog, const char *sound) {
    const GameSound speech = GameSound_Find(dialog->sounds, sound);
    return speech.path[0] == '\0' ? 0 : AudioManager_PlaySpeech(speech.path, speech.volume);
}

void Dialog_PlayVoice(const Dialog *dialog, const char *sound) { Dialog__Speak(dialog, sound); }

void Dialog_Say(Dialog *dialog, const SpokenLine *line) {
    const char *text = GameText_Get(line->text, "...");
    // Many texts start with a line that holds nothing but the speed in which they move
    const size_t digits = strspn(text, "0123456789");
    if (digits > 0 && text[digits] == '\n') {
        text += digits + 1;
    }
    TextLines_Split(&dialog->text, text, TEXT_COLUMNS);
    dialog->duration = Dialog__Speak(dialog, line->sound);
    if (dialog->duration == 0) {
        dialog->duration = (uint32_t)strlen(text) * READING_TIME;
    }
    dialog->elapsed  = 0;
    dialog->speaking = true;
}

bool Dialog_IsOpen(const Dialog *dialog) { return dialog->choice_count > 0; }

void Dialog_Close(Dialog *dialog) {
    if (Dialog_IsOpen(dialog)) {
        AudioManager_StopSpeech();
        dialog->choice_count = 0;
        dialog->speaking     = false;
    }
}

bool Dialog_GoBack(Dialog *dialog) {
    if (!Dialog_IsOpen(dialog)) {
        return false;
    }
    if (dialog->speaking) {
        AudioManager_StopSpeech();
        dialog->speaking = false;
    } else {
        Dialog_Close(dialog);
    }
    return true;
}

static int Dialog__GetRowHeight(void) { return TouchManager_IsActive() ? TOUCH_ROW : ROW_HEIGHT; }

static int Dialog__GetTitleHeight(void) { return TouchManager_IsActive() ? TOUCH_TITLE : TITLE_HEIGHT; }

static SDL_Rect Dialog__GetMenuBounds(const Dialog *dialog) {
    int width = TouchManager_IsActive() ? TOUCH_WIDTH : MENU_WIDTH;
    for (int i = 0; i < dialog->choice_count; i++) {
        width = SDL_max(width, Label_GetWidth(dialog->choice_labels[dialog->choices[i]]) + (2 * MENU_MARGIN));
    }
    return (SDL_Rect){CENTER_X - (width / 2), TOP, width,
                      Dialog__GetTitleHeight() + (dialog->choice_count * Dialog__GetRowHeight()) + 5};
}

static DialogChoice Dialog__FindChoice(const Dialog *dialog) {
    const SDL_Rect bounds = Dialog__GetMenuBounds(dialog);
    int            x;
    int            y;
    InputManager_GetMousePosition(&x, &y);
    const int first = bounds.y + Dialog__GetTitleHeight();
    const int row   = y < first ? -1 : (y - first) / Dialog__GetRowHeight();
    if (x < bounds.x || x >= bounds.x + bounds.w || row < 0 || row >= dialog->choice_count) {
        return NO_DIALOG_CHOICE;
    }
    return dialog->choices[row];
}

static bool Dialog__IsMouseOverMenu(const Dialog *dialog) {
    const SDL_Rect bounds = Dialog__GetMenuBounds(dialog);
    SDL_Point      mouse;
    InputManager_GetMousePosition(&mouse.x, &mouse.y);
    return SDL_PointInRect(&mouse, &bounds);
}

DialogChoice Dialog_Update(Dialog *dialog, uint64_t delta) {
    bool mouse_down;
    InputManager_GetMouseButtons(&mouse_down, NULL, NULL);
    const bool pressed     = mouse_down && !dialog->mouse_was_down;
    const bool released    = !mouse_down && dialog->armed;
    dialog->mouse_was_down = mouse_down;
    if (!Dialog_IsOpen(dialog)) {
        return NO_DIALOG_CHOICE;
    }
    if (dialog->speaking) {
        dialog->elapsed += (uint32_t)delta;
        if (pressed || dialog->elapsed > dialog->duration + CLOSING_TIME) {
            Dialog_GoBack(dialog);
        }
        return NO_DIALOG_CHOICE;
    }
    if (pressed) {
        dialog->armed   = true;
        dialog->pressed = Dialog__FindChoice(dialog);
        return NO_DIALOG_CHOICE;
    }
    // Wait for the release, otherwise the same click would also reach the panel that opens now
    if (!released) {
        return NO_DIALOG_CHOICE;
    }
    dialog->armed             = false;
    const DialogChoice choice = Dialog__FindChoice(dialog);
    if (choice == NO_DIALOG_CHOICE && dialog->pressed == NO_DIALOG_CHOICE && !Dialog__IsMouseOverMenu(dialog)) {
        Dialog_Close(dialog);
    }
    return choice == dialog->pressed ? choice : NO_DIALOG_CHOICE;
}

static void Dialog__DrawBox(const SDL_Rect *bounds) {
    SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xC8);
    Draw_Fill(bounds);
    SDL_SetRenderDrawColor(sdl_renderer, 0x60, 0x50, 0x30, 0xFF);
    Draw_Outline(bounds);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF); // Used to clear the screen
}

static void Dialog__DrawText(const Dialog *dialog) {
    const SDL_Rect bounds = {CENTER_X - (TEXT_WIDTH / 2), TOP, TEXT_WIDTH,
                             TITLE_HEIGHT + (SDL_min(dialog->text.count, VISIBLE_LINES) * ROW_HEIGHT) + 8};
    const SDL_Rect view   = {bounds.x, TOP + TITLE_HEIGHT, bounds.w, bounds.h - TITLE_HEIGHT - 5};
    Dialog__DrawBox(&bounds);
    Label_Draw(dialog->title, CENTER_X, TOP + 6);

    // Long texts move along with the voice, but not before the first lines could be read
    const int    hidden = SDL_max(dialog->text.count - VISIBLE_LINES, 0) * ROW_HEIGHT;
    const double total  = (double)dialog->text.count * ROW_HEIGHT;
    const double spoken = total * dialog->elapsed / SDL_max(dialog->duration, 1U);
    const int    offset = (int)SDL_clamp(spoken - (VISIBLE_LINES * ROW_HEIGHT / 2.0), 0, hidden);
    SDL_SetRenderClipRect(sdl_renderer, &view);
    for (int i = offset / ROW_HEIGHT; i < dialog->text.count && (i * ROW_HEIGHT) - offset < view.h; i++) {
        Label *label = dialog->line_labels[i % (VISIBLE_LINES + 1)];
        Label_SetText(label, dialog->text.lines[i]);
        Label_Draw(label, CENTER_X, view.y + (i * ROW_HEIGHT) - offset);
    }
    SDL_SetRenderClipRect(sdl_renderer, NULL);
}

void Dialog_Draw(const Dialog *dialog) {
    if (!Dialog_IsOpen(dialog)) {
        return;
    }
    if (dialog->speaking) {
        Dialog__DrawText(dialog);
        return;
    }
    const SDL_Rect     bounds  = Dialog__GetMenuBounds(dialog);
    const DialogChoice hovered = Dialog__FindChoice(dialog);
    Dialog__DrawBox(&bounds);
    Label_Draw(dialog->title, CENTER_X, TOP + 6);
    for (int i = 0; i < dialog->choice_count; i++) {
        Label *label = dialog->choice_labels[dialog->choices[i]];
        Label_SetColor(label, hovered == dialog->choices[i] ? 0x70 : 0xFF, hovered == dialog->choices[i] ? 0x90 : 0xFF,
                       0xFF, 0xFF);
        const int row = Dialog__GetRowHeight();
        const int y   = TOP + Dialog__GetTitleHeight() + (i * row);
        if (TouchManager_IsActive()) {
            const SDL_Rect line = {bounds.x, y, bounds.w, 1};
            SDL_SetRenderDrawColor(sdl_renderer, 0x60, 0x50, 0x30, 0x80);
            Draw_Fill(&line);
            SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF); // Used to clear the screen
        }
        Label_Draw(label, CENTER_X, y + (row / 2));
    }
}

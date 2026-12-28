#include "HelpPanel.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../managers/InputManager.h"
#include "Label.h"
#include <SDL2/SDL.h>
#include <stdlib.h>

#define AREA_X     130
#define AREA_Y     40
#define AREA_WIDTH 540
#define KEY_X      (AREA_X + 25)
#define TEXT_X     (AREA_X + 190)
#define FIRST_Y    (AREA_Y + 52)
#define ROW_HEIGHT 22
#ifdef __APPLE__
#define NAMES_KEY "Command or Alt"
#else
#define NAMES_KEY "Alt"
#endif
#define SHADE 0xC8

static const struct {
    const char *key;
    const char *text;
} rows[] = {
    {"Left button",  "Walk, attack, pick up"            },
    {"Right button", "Use the chosen skill"             },
    {"Shift",        "Attack without walking"           },
    {NAMES_KEY,      "Names of what lies on the ground" },
    {"R",            "Walk or run"                      },
    {"1 - 4",        "Use a potion from the belt"       },
    {"F1 - F8",      "Choose or assign a skill"         },
    {"W",            "Other weapons"                    },
    {"I or B",       "Inventory"                        },
    {"C or A",       "Character"                        },
    {"S",            "Skills"                           },
    {"O",            "Things of the hireling"           },
    {"Q",            "Quests"                           },
    {"Tab",          "Map"                              },
    {"Space",        "Close everything"                 },
    {"Esc",          "Close, or save and leave the game"},
    {"Enter",        "Write to the other players"       },
    {"V",            "Talk to them while held"          },
    {"H",            "This help"                        }
};
#define ROW_COUNT (sizeof(rows) / sizeof(rows[0]))

struct HelpPanel {
    Label *title;
    Label *keys[ROW_COUNT];
    Label *texts[ROW_COUNT];
    bool   open;
    bool   key_was_down;
};

HelpPanel *HelpPanel_Create(void) {
    HelpPanel *result = calloc(1, sizeof(HelpPanel));
    FAIL_IF_NULL(result);
    result->key_was_down = true;
    result->title        = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->title, LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);
    Label_SetColor(result->title, 0xC8, 0xB0, 0x70, 0xFF);
    Label_SetText(result->title, "Help");
    for (size_t i = 0; i < ROW_COUNT; i++) {
        result->keys[i]  = Label_Create(FONTS_FONT16, PALETTE_UNITS);
        result->texts[i] = Label_Create(FONTS_FONT16, PALETTE_UNITS);
        Label_SetColor(result->keys[i], 0xC8, 0xB0, 0x70, 0xFF);
        Label_SetText(result->keys[i], rows[i].key);
        Label_SetText(result->texts[i], rows[i].text);
    }
    return result;
}

void HelpPanel_Destroy(HelpPanel **panel) {
    if (*panel == NULL) {
        return;
    }
    Label_Destroy(&(*panel)->title);
    for (size_t i = 0; i < ROW_COUNT; i++) {
        Label_Destroy(&(*panel)->keys[i]);
        Label_Destroy(&(*panel)->texts[i]);
    }
    free(*panel);
    *panel = NULL;
}

void HelpPanel_Update(HelpPanel *panel) {
    const bool down     = InputManager_IsKeyPressed(SDL_SCANCODE_H);
    panel->open         = panel->open != (down && !panel->key_was_down);
    panel->key_was_down = down;
}

bool HelpPanel_Close(HelpPanel *panel) {
    const bool result = panel != NULL && panel->open;
    if (result) {
        panel->open = false;
    }
    return result;
}

void HelpPanel_Draw(const HelpPanel *panel) {
    if (panel == NULL || !panel->open) {
        return;
    }
    const SDL_Rect area = {AREA_X, AREA_Y, AREA_WIDTH, FIRST_Y - AREA_Y + ((int)ROW_COUNT * ROW_HEIGHT) + 12};
    SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, SHADE);
    SDL_RenderFillRect(sdl_renderer, &area);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF);
    Label_Draw(panel->title, AREA_X + (AREA_WIDTH / 2), AREA_Y + 16);
    for (size_t i = 0; i < ROW_COUNT; i++) {
        const int y = FIRST_Y + ((int)i * ROW_HEIGHT);
        Label_Draw(panel->keys[i], KEY_X, y);
        Label_Draw(panel->texts[i], TEXT_X, y);
    }
}

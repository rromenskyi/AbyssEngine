#include "CharacterPanel.h"
#include "../common/GameText.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "Label.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define BUTTON_X     124
#define BUTTON_SIZE  30
#define LABEL_OFFSET 5
#define VALUE_OFFSET 2
#define POINTS_X     5
#define POINTS_Y     348

// The rows of the attributes in the image, in the order of the attributes
static const int attribute_rows[HERO_ATTRIBUTE_COUNT] = {82, 144, 230, 292};

struct CharacterPanel {
    int     x;
    int     y;
    Sprite *background;
    Sprite *points;
    Label  *label; // For names
    Label  *value;
};

CharacterPanel *CharacterPanel_Create(int x, int y, const char *palette_name) {
    CharacterPanel *result = calloc(1, sizeof(CharacterPanel));
    FAIL_IF_NULL(result);
    result->x          = x;
    result->y          = y;
    result->background = Sprite_Create(PANEL_INVENTORY, palette_name); // Its first image is the one for the character
    result->points     = Sprite_Create(PANEL_STAT_POINTS, palette_name);
    result->label      = Label_Create(FONTS_FONTFORMAL10, PALETTE_UNITS);
    result->value      = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Sprite_SetBlendMode(result->background, SDL_BLENDMODE_BLEND);
    Sprite_SetBlendMode(result->points, SDL_BLENDMODE_BLEND);
    Label_SetAlignment(result->label, LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);
    Label_SetAlignment(result->value, LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);
    return result;
}

void CharacterPanel_Destroy(CharacterPanel **panel) {
    if (*panel == NULL) {
        return;
    }
    Sprite_Destroy(&(*panel)->background);
    Sprite_Destroy(&(*panel)->points);
    Label_Destroy(&(*panel)->label);
    Label_Destroy(&(*panel)->value);
    free(*panel);
    *panel = NULL;
}

SDL_Rect CharacterPanel_GetCloseArea(const CharacterPanel *panel) {
    return (SDL_Rect){panel->x + 128, panel->y + 388, 32, 32};
}

static SDL_Rect CharacterPanel__GetButtonArea(const CharacterPanel *panel, int attribute) {
    return (SDL_Rect){panel->x + BUTTON_X, panel->y + attribute_rows[attribute] - 5, BUTTON_SIZE, BUTTON_SIZE};
}

HeroAttribute CharacterPanel_FindButton(const CharacterPanel *panel, int x, int y) {
    const SDL_Point point = {x, y};
    for (int i = 0; i < HERO_ATTRIBUTE_COUNT; i++) {
        const SDL_Rect area = CharacterPanel__GetButtonArea(panel, i);
        if (SDL_PointInRect(&point, &area)) {
            return (HeroAttribute)i;
        }
    }
    return HERO_ATTRIBUTE_COUNT;
}

// Writes into the middle between two positions
static void CharacterPanel__Write(const CharacterPanel *panel, Label *label, int left, int right, int y,
                                  const char *text) {
    Label_SetText(label, text);
    Label_Draw(label, panel->x + ((left + right) / 2), panel->y + y);
}

static void CharacterPanel__WriteName(const CharacterPanel *panel, int left, int right, int row, const char *text) {
    CharacterPanel__Write(panel, panel->label, left, right, row + LABEL_OFFSET, text);
}

static void CharacterPanel__WriteNumber(const CharacterPanel *panel, int left, int right, int row, int64_t number) {
    char text[32];
    snprintf(text, sizeof(text), "%lld", (long long)number);
    CharacterPanel__Write(panel, panel->value, left, right, row + VALUE_OFFSET, text);
}

static void CharacterPanel__DrawHeader(const CharacterPanel *panel, const CharacterView *view) {
    CharacterPanel__Write(panel, panel->value, 9, 184, 11, view->name);
    CharacterPanel__Write(panel, panel->value, 191, 312, 11, HeroClass_GetName(view->hero_class));
    CharacterPanel__Write(panel, panel->label, 9, 55, 33, GameText_Get("strchrlvl", "Level"));
    CharacterPanel__WriteNumber(panel, 9, 55, 46, view->level);
    CharacterPanel__Write(panel, panel->label, 63, 184, 33, GameText_Get("strchrexp", "Experience"));
    CharacterPanel__WriteNumber(panel, 63, 184, 46, view->experience);
    CharacterPanel__Write(panel, panel->label, 191, 312, 33, GameText_Get("strchrnxtlvl", "Next Level"));
    if (view->next_level != INT64_MAX) {
        CharacterPanel__WriteNumber(panel, 191, 312, 46, view->next_level);
    }
}

static void CharacterPanel__DrawFight(const CharacterPanel *panel, const CharacterView *view) {
    static const int damage_rows[] = {82, 106};
    static const int attack_rows[] = {144, 168};
    for (int i = 0; i < 2; i++) {
        const DamageRange *damage = &view->damages[i];
        char               text[32];
        snprintf(text, sizeof(text), "%d-%d", (int)floor(damage->min), (int)ceil(damage->max));
        CharacterPanel__WriteName(panel, 160, 260, damage_rows[i], damage->skill);
        CharacterPanel__Write(panel, panel->value, 260, 312, damage_rows[i] + VALUE_OFFSET, text);
        CharacterPanel__WriteName(panel, 160, 270, attack_rows[i], "Attack Rating");
        if (damage->attack_rating > 0) {
            CharacterPanel__WriteNumber(panel, 270, 312, attack_rows[i], damage->attack_rating);
        }
    }
    CharacterPanel__WriteName(panel, 160, 270, 192, GameText_Get("strchrdef", "Defense"));
    CharacterPanel__WriteNumber(panel, 270, 312, 192, view->defense);
}

// Shows the largest and the current value
static void CharacterPanel__DrawPair(const CharacterPanel *panel, int row, const char *name, int max, int current) {
    CharacterPanel__WriteName(panel, 160, 230, row, name);
    CharacterPanel__WriteNumber(panel, 230, 270, row, max);
    CharacterPanel__WriteNumber(panel, 270, 312, row, current);
}

void CharacterPanel_Draw(const CharacterPanel *panel, const CharacterView *view, const Sprite *point_buttons) {
    static const char *const names[HERO_ATTRIBUTE_COUNT][2] = {
        {"strchrstr", "Strength" },
        {"strchrdex", "Dexterity"},
        {"strchrvit", "Vitality" },
        {"strchreng", "Energy"   }
    };
    // TODO: Resistances, once items or skills give any
    static const char *const resistances[] = {"Fire Resist", "Cold Resist", "Lightning Resist", "Poison Resist"};
    Sprite_DrawMulti(panel->background, 0, panel->x, panel->y, 2, 2);
    CharacterPanel__DrawHeader(panel, view);
    for (int i = 0; i < HERO_ATTRIBUTE_COUNT; i++) {
        const SDL_Rect area = CharacterPanel__GetButtonArea(panel, i);
        CharacterPanel__WriteName(panel, 9, 75, attribute_rows[i], GameText_Get(names[i][0], names[i][1]));
        CharacterPanel__WriteNumber(panel, 77, 115, attribute_rows[i], view->attributes[i]);
        if (view->points > 0) {
            Sprite_DrawMulti(point_buttons, 0, area.x, area.y, 1, 1);
        }
    }
    CharacterPanel__DrawFight(panel, view);
    CharacterPanel__DrawPair(panel, 230, GameText_Get("strchrstm", "Stamina"), view->stamina, view->stamina);
    CharacterPanel__DrawPair(panel, 254, GameText_Get("strchrlif", "Life"), view->max_life, view->life);
    CharacterPanel__DrawPair(panel, 292, GameText_Get("strchrman", "Mana"), view->max_mana, view->mana);
    for (int i = 0; i < 4; i++) {
        CharacterPanel__WriteName(panel, 173, 270, 331 + (i * 24), resistances[i]);
        CharacterPanel__WriteNumber(panel, 270, 312, 331 + (i * 24), 0);
    }
    if (view->points > 0) {
        Sprite_DrawMulti(panel->points, 0, panel->x + POINTS_X, panel->y + POINTS_Y, 1, 1);
        CharacterPanel__WriteName(panel, POINTS_X + 6, POINTS_X + 86, POINTS_Y,
                                  GameText_Get("strchrstat", "Stat Points"));
        CharacterPanel__WriteNumber(panel, POINTS_X + 88, POINTS_X + 128, POINTS_Y, view->points);
    }
}

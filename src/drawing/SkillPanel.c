#include "SkillPanel.h"
#include "../common/GameText.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "Label.h"
#include <stdio.h>
#include <stdlib.h>

#define FRAMES_PER_PAGE 4 // The first page of the image has the tabs behind the others
#define FRAME_WIDTH     256
#define FRAME_HEIGHT    256
#define ICON_X          15
#define ICON_Y          14
#define ICON_PITCH_X    69
#define ICON_PITCH_Y    68
#define LEVEL_X         51 // Relative to the icon
#define LEVEL_Y         44
#define TAB_X           230
#define TAB_Y           108
#define TAB_WIDTH       90
#define TAB_HEIGHT      108
#define TAB_LINES       3
#define LINE_HEIGHT     15
#define POINTS_X        275
#define POINTS_Y        64
#define POINTS_TITLE_Y  10
#define CLOSE_Y         384
#define CLOSE_SIZE      32
#define FIRST_LATER_ID  221 // The texts of the skills of the expansion are counted in another way

struct SkillPanel {
    int       x;
    int       y;
    HeroClass hero_class;
    Sprite   *background;
    Label    *label;
    int       page;
};

SkillPanel *SkillPanel_Create(int x, int y, HeroClass hero_class, const char *palette_name) {
    static const char letters[HERO_CLASS_COUNT] = {[HERO_CLASS_AMAZON] = 'a',      [HERO_CLASS_ASSASSIN] = 'i',
                                                   [HERO_CLASS_NECROMANCER] = 'n', [HERO_CLASS_BARBARIAN] = 'b',
                                                   [HERO_CLASS_PALADIN] = 'p',     [HERO_CLASS_SORCERESS] = 's',
                                                   [HERO_CLASS_DRUID] = 'd'};
    char              path[64];
    SkillPanel       *result = calloc(1, sizeof(SkillPanel));
    FAIL_IF_NULL(result);
    snprintf(path, sizeof(path), PANEL_SKILL_TREE, letters[hero_class]);
    result->x          = x;
    result->y          = y;
    result->hero_class = hero_class;
    result->background = Sprite_Create(path, palette_name);
    result->label      = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Sprite_SetBlendMode(result->background, SDL_BLENDMODE_BLEND);
    Label_SetAlignment(result->label, LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);
    return result;
}

void SkillPanel_Destroy(SkillPanel **panel) {
    if (*panel == NULL) {
        return;
    }
    Sprite_Destroy(&(*panel)->background);
    Label_Destroy(&(*panel)->label);
    free(*panel);
    *panel = NULL;
}

SDL_Rect SkillPanel_GetIconArea(const SkillPanel *panel, const SkillInfo *info) {
    return (SDL_Rect){panel->x + ICON_X + (info->column * ICON_PITCH_X), panel->y + ICON_Y + (info->row * ICON_PITCH_Y),
                      SKILL_ICON_SIZE, SKILL_ICON_SIZE};
}

// The first page has the lowest tab
static SDL_Rect SkillPanel__GetTabArea(const SkillPanel *panel, int page) {
    return (SDL_Rect){panel->x + TAB_X, panel->y + TAB_Y + ((SKILL_PAGES - 1 - page) * TAB_HEIGHT), TAB_WIDTH,
                      TAB_HEIGHT};
}

// The place for the button is where the last row has no skill
SDL_Rect SkillPanel_GetCloseArea(const SkillPanel *panel, const Skills *skills) {
    static const int positions[SKILL_COLUMNS] = {15, 100, 171};
    bool             used[SKILL_COLUMNS]      = {false};
    for (int i = 0; i < skills->count; i++) {
        if (skills->infos[i].page == panel->page && skills->infos[i].row == SKILL_ROWS - 1) {
            used[skills->infos[i].column] = true;
        }
    }
    const int column = !used[0] ? 0 : (!used[2] ? 2 : 1);
    return (SDL_Rect){panel->x + positions[column], panel->y + CLOSE_Y, CLOSE_SIZE, CLOSE_SIZE};
}

int SkillPanel_FindSkill(const SkillPanel *panel, const Skills *skills, int x, int y) {
    const SDL_Point point = {x, y};
    for (int i = 0; i < skills->count; i++) {
        const SDL_Rect area = SkillPanel_GetIconArea(panel, &skills->infos[i]);
        if (skills->infos[i].page == panel->page && SDL_PointInRect(&point, &area)) {
            return i;
        }
    }
    return NO_SKILL;
}

bool SkillPanel_Click(SkillPanel *panel, Skills *skills, int hero_level, int *points, int x, int y) {
    const SDL_Point point = {x, y};
    for (int i = 0; i < SKILL_PAGES; i++) {
        const SDL_Rect area = SkillPanel__GetTabArea(panel, i);
        if (SDL_PointInRect(&point, &area)) {
            panel->page = i;
            return false;
        }
    }
    const int index = SkillPanel_FindSkill(panel, skills, x, y);
    return index != NO_SKILL && Skills_Learn(skills, index, hero_level, points);
}

static const char *SkillPanel__GetText(const SkillInfo *info, const char *old_key, const char *later_key,
                                       const char *fallback) {
    char key[32];
    if (info->id < FIRST_LATER_ID) {
        snprintf(key, sizeof(key), "%s%d", old_key, info->id);
    } else {
        snprintf(key, sizeof(key), "%s%d", later_key, info->id + 1);
    }
    return GameText_Get(key, fallback);
}

const char *SkillPanel_GetName(const SkillInfo *info) {
    return SkillPanel__GetText(info, "skillname", "Skillname", info->name);
}

const char *SkillPanel_GetDescription(const SkillInfo *info) {
    return SkillPanel__GetText(info, "skillsd", "Skillsd", "");
}

static void SkillPanel__DrawFrames(const SkillPanel *panel, int page) {
    for (int i = 0; i < FRAMES_PER_PAGE; i++) {
        Sprite_DrawMulti(panel->background, (uint8_t)((page * FRAMES_PER_PAGE) + i), panel->x + ((i % 2) * FRAME_WIDTH),
                         panel->y + ((i / 2) * FRAME_HEIGHT), 1, 1);
    }
}

static void SkillPanel__DrawText(const SkillPanel *panel, int x, int y, const char *text) {
    Label_SetText(panel->label, text);
    Label_Draw(panel->label, panel->x + x, panel->y + y);
}

static void SkillPanel__DrawTabs(const SkillPanel *panel) {
    // Numbers of the texts of the game, zero for no text
    static const int texts[HERO_CLASS_COUNT][SKILL_PAGES][TAB_LINES] = {
        [HERO_CLASS_AMAZON]      = {{10, 11, 4}, {8, 9, 4},   {6, 7, 4}  },
        [HERO_CLASS_ASSASSIN]    = {{30, 0, 0},  {31, 32, 0}, {33, 34, 0}},
        [HERO_CLASS_NECROMANCER] = {{19, 0, 0},  {17, 18, 5}, {16, 5, 0} },
        [HERO_CLASS_BARBARIAN]   = {{21, 4, 0},  {21, 22, 0}, {20, 0, 0} },
        [HERO_CLASS_PALADIN]     = {{15, 4, 0},  {14, 13, 0}, {12, 13, 0}},
        [HERO_CLASS_SORCERESS]   = {{25, 5, 0},  {24, 5, 0},  {23, 5, 0} },
        [HERO_CLASS_DRUID]       = {{26, 0, 0},  {27, 28, 0}, {29, 0, 0} },
    };
    for (int page = 0; page < SKILL_PAGES; page++) {
        const SDL_Rect area  = SkillPanel__GetTabArea(panel, page);
        const int     *lines = texts[panel->hero_class][page];
        int            count = 0;
        while (count < TAB_LINES && lines[count] != 0) {
            count++;
        }
        for (int i = 0; i < count; i++) {
            char key[16];
            snprintf(key, sizeof(key), "StrSklTree%d", lines[i]);
            SkillPanel__DrawText(panel, TAB_X + (TAB_WIDTH / 2),
                                 area.y - panel->y + ((TAB_HEIGHT - (count * LINE_HEIGHT)) / 2) + (i * LINE_HEIGHT),
                                 GameText_Get(key, ""));
        }
    }
}

void SkillPanel_Draw(const SkillPanel *panel, const Skills *skills, const Sprite *icons, int hero_level, int points) {
    char text[16];
    SkillPanel__DrawFrames(panel, 0);
    SkillPanel__DrawFrames(panel, panel->page + 1);
    SkillPanel__DrawTabs(panel);
    SkillPanel__DrawText(panel, POINTS_X, POINTS_TITLE_Y, "Skill");
    SkillPanel__DrawText(panel, POINTS_X, POINTS_TITLE_Y + LINE_HEIGHT, "points");
    snprintf(text, sizeof(text), "%d", points);
    SkillPanel__DrawText(panel, POINTS_X, POINTS_Y, text);
    for (int i = 0; i < skills->count; i++) {
        const SkillInfo *info = &skills->infos[i];
        if (info->page != panel->page) {
            continue;
        }
        const SDL_Rect area = SkillPanel_GetIconArea(panel, info);
        // Bright ones are known or can be learned now
        const bool    bright = skills->levels[i] > 0 || Skills_GetObstacle(skills, i, hero_level, points) == NULL;
        const uint8_t shade  = bright ? 0xFF : 0x60;
        Sprite_SetColorMod(icons, shade, shade, shade);
        Sprite_DrawMulti(icons, (uint8_t)info->icon, area.x, area.y, 1, 1);
        if (skills->levels[i] > 0) {
            snprintf(text, sizeof(text), "%d", Skills_GetLevel(skills, i));
            SkillPanel__DrawText(panel, area.x - panel->x + LEVEL_X, area.y - panel->y + LEVEL_Y, text);
        }
    }
    Sprite_SetColorMod(icons, 0xFF, 0xFF, 0xFF);
}

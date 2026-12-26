#include "SkillPanel.h"
#include "../common/FileManager.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../drawing/Button.h"
#include "../drawing/Label.h"
#include "../drawing/Sprite.h"
#include "../managers/InputManager.h"
#include <stdlib.h>

#define PANEL_WIDTH   320
#define PANEL_HEIGHT  480
#define CELL_SIZE     40
#define CELL_PITCH    48
#define ICON_SIZE     32
#define PAGE_COUNT    SKILL_PAGES
#define ROW_COUNT     SKILL_ROWS
#define COLUMN_COUNT  SKILL_COLUMNS
#define ICON_OFFSET_X 4
#define ICON_OFFSET_Y 4
#define TITLE_Y       16
#define LEVEL_Y       40
#define POINTS_Y      64
#define HELP_Y        440

struct SkillPanel {
    int     x;
    int     y;
    bool    open;
    Sprite *background;
    Sprite *page_sprite;
    Sprite *skill_icon_sprite;
    Label  *title_label;
    Label  *level_label;
    Label  *points_label;
    Label  *skill_name_label;
    Label  *skill_desc_label;
    Button *page_buttons[PAGE_COUNT];
    int     page;
};

static SDL_Rect SkillPanel__GetCell(int column, int row) {
    return (SDL_Rect){CELL_PITCH * column, CELL_PITCH * row, CELL_SIZE, CELL_SIZE};
}

static int SkillPanel__SkillIndex(const SkillInfo *infos, int count, int page, int row, int column) {
    for (int i = 0; i < count; i++) {
        if (infos[i].page == page && infos[i].row == row && infos[i].column == column) {
            return i;
        }
    }
    return NO_SKILL;
}

static bool SkillPanel__IsHovered(const SkillPanel *panel, int x, int y, int column, int row) {
    const SDL_Rect  cell  = SkillPanel__GetCell(column, row);
    const SDL_Point point = {x - panel->x, y - panel->y};
    return SDL_PointInRect(&point, &cell);
}

SkillPanel *SkillPanel_Create(int x, int y, const char *palette_name) {
    SkillPanel *result = calloc(1, sizeof(SkillPanel));
    FAIL_IF_NULL(result);
    result->x = x;
    result->y = y;

    result->background        = Sprite_Create("/data/global/ui/MENU/skillbackground.dc6", palette_name);
    result->page_sprite       = Sprite_Create("/data/global/ui/MENU/skilltabs.dc6", palette_name);
    result->skill_icon_sprite = Sprite_Create(PANEL_SKILL_ICONS, palette_name);

    result->title_label      = Label_Create(FONTS_FONTFORMAL12, palette_name);
    result->level_label      = Label_Create(FONTS_FONT16, palette_name);
    result->points_label     = Label_Create(FONTS_FONT16, palette_name);
    result->skill_name_label = Label_Create(FONTS_FONT16, palette_name);
    result->skill_desc_label = Label_Create(FONTS_FONT16, palette_name);

    const int page_x[] = {10, 140, 270};
    for (int i = 0; i < PAGE_COUNT; i++) {
        char text[16];
        snprintf(text, sizeof(text), "Page %d", i + 1);
        result->page_buttons[i] = Button_Create(BUTTON_STYLE_MEDIUM, text, result->x + page_x[i], result->y + 100);
    }
    return result;
}

void SkillPanel_Destroy(SkillPanel **panel) {
    if (*panel == NULL) {
        return;
    }
    SkillPanel *old = *panel;
    Sprite_Destroy(&old->background);
    Sprite_Destroy(&old->page_sprite);
    Sprite_Destroy(&old->skill_icon_sprite);
    Label_Destroy(&old->title_label);
    Label_Destroy(&old->level_label);
    Label_Destroy(&old->points_label);
    Label_Destroy(&old->skill_name_label);
    Label_Destroy(&old->skill_desc_label);
    for (int i = 0; i < PAGE_COUNT; i++) {
        Button_Destroy(&old->page_buttons[i]);
    }
    free(old);
    *panel = NULL;
}

void SkillPanel_Toggle(SkillPanel *panel, Skills *skills, int hero_level) {
    (void)skills;
    (void)hero_level;
    panel->open = !panel->open;
}

bool SkillPanel_IsOpen(const SkillPanel *panel) { return panel->open; }

bool SkillPanel_Update(SkillPanel *panel, Skills *skills, int hero_level, int *skill_points) {
    if (!panel->open) {
        return false;
    }
    bool learned = false;
    int  x;
    int  y;
    InputManager_GetMousePosition(&x, &y);
    bool mouse_down;
    InputManager_GetMouseButtons(&mouse_down, NULL, NULL);
    static bool mouse_was_down = true;
    if (mouse_down && !mouse_was_down) {
        for (int column = 0; column < COLUMN_COUNT && !learned; column++) {
            for (int row = 0; row < ROW_COUNT && !learned; row++) {
                const int index = SkillPanel__SkillIndex(skills->infos, skills->count, panel->page, row, column);
                if (index == NO_SKILL) {
                    continue;
                }
                if (SkillPanel__IsHovered(panel, x, y, column, row)) {
                    learned = Skills_Learn(skills, index, hero_level, skill_points);
                }
            }
        }
    }
    mouse_was_down = mouse_down;
    return learned;
}

void SkillPanel_Draw(SkillPanel *panel, const Skills *skills, int hero_level, int skill_points) {
    if (!panel->open) {
        return;
    }
    Sprite_DrawMulti(panel->background, 0, panel->x, panel->y, 1, 1);
    Label_SetText(panel->title_label, "Skill Tree");
    Label_SetColor(panel->title_label, 0xFF, 0xFF, 0xFF, 0xFF);
    Label_Draw(panel->title_label, panel->x + PANEL_WIDTH / 2, panel->y + TITLE_Y);

    char text[64];
    snprintf(text, sizeof(text), "Level %d", hero_level);
    Label_SetText(panel->level_label, text);
    Label_Draw(panel->level_label, panel->x + PANEL_WIDTH / 2, panel->y + LEVEL_Y);

    snprintf(text, sizeof(text), "Points: %d", skill_points);
    Label_SetText(panel->points_label, text);
    Label_Draw(panel->points_label, panel->x + PANEL_WIDTH / 2, panel->y + POINTS_Y);

    // Draw all skills on the current page
    for (int column = 0; column < COLUMN_COUNT; column++) {
        for (int row = 0; row < ROW_COUNT; row++) {
            const int index = SkillPanel__SkillIndex(skills->infos, skills->count, panel->page, row, column);
            if (index == NO_SKILL) {
                continue;
            }
            const SkillInfo *info = &skills->infos[index];
            const SDL_Rect   cell = SkillPanel__GetCell(column, row);
            if (skills->levels[index] > 0) {
                SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(sdl_renderer, 0x80, 0x80, 0x00, 0x80);
                SDL_Rect fill = {panel->x + cell.x, panel->y + cell.y, cell.w, cell.h};
                SDL_RenderFillRect(sdl_renderer, &fill);
                SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF);
            }
            if (info->icon > 0 && (uint32_t)info->icon < Sprite_GetFrameCount(panel->skill_icon_sprite)) {
                int width;
                int height;
                Sprite_GetFrameSize(panel->skill_icon_sprite, (uint8_t)info->icon, &width, &height);
                Sprite_Draw(panel->skill_icon_sprite, (uint8_t)info->icon, panel->x + cell.x + ICON_OFFSET_X,
                            panel->y + cell.y + ICON_OFFSET_Y);
            } else {
                SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(sdl_renderer, 0x40, 0x40, 0x40, 0xC0);
                SDL_Rect fill = {panel->x + cell.x + ICON_OFFSET_X, panel->y + cell.y + ICON_OFFSET_Y, ICON_SIZE,
                                 ICON_SIZE};
                SDL_RenderFillRect(sdl_renderer, &fill);
                SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF);
            }
            // Level number
            if (skills->levels[index] > 0) {
                char level_text[8];
                snprintf(level_text, sizeof(level_text), "%d", skills->levels[index]);
                Label_SetText(panel->skill_name_label, level_text);
                Label_Draw(panel->skill_name_label, panel->x + cell.x + cell.w - 10, panel->y + cell.y + cell.h - 12);
            }
        }
    }
    Label_SetText(panel->skill_desc_label, "Click a skill to learn it");
    Label_Draw(panel->skill_desc_label, panel->x + PANEL_WIDTH / 2, panel->y + HELP_Y);
}

#include "WaypointPanel.h"
#include "../common/FileManager.h"
#include "../common/GameText.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../types/DataTable.h"
#include "Label.h"
#include "Sprite.h"
#include <stdlib.h>

#define WIDTH          320
#define ROW_COUNT      9
#define WAYPOINT_COUNT 39
#define ACT_COUNT      5
#define TAB_HEIGHT     30
#define TAB_WIDTH      63
#define TITLE_Y        34
#define ROW_X          16 // Of the first icon, relative to the panel
#define ROW_Y          58
#define ROW_PITCH      36
#define ROW_WIDTH      285
#define ICON_SIZE      32
#define TEXT_X         60
#define FRAME_KNOWN    0
#define FRAME_CURRENT  2
#define FRAME_UNKNOWN  3

// The number of the first waypoint of each act, and the end
static const int first_waypoints[ACT_COUNT + 1] = {0, 9, 18, 27, 30, WAYPOINT_COUNT};

struct WaypointPanel {
    int     x;
    int     y;
    int     act; // That is shown, starts at 0
    Sprite *background;
    Sprite *icons;
    Sprite *tabs;
    Label  *title;
    Label  *names[WAYPOINT_COUNT];
};

static Sprite *WaypointPanel__CreateSprite(const char *path, const char *palette_name) {
    Sprite *result = Sprite_Create(path, palette_name);
    Sprite_SetBlendMode(result, SDL_BLENDMODE_BLEND);
    return result;
}

WaypointPanel *WaypointPanel_Create(int x, int y, const char *palette_name) {
    WaypointPanel *result = calloc(1, sizeof(WaypointPanel));
    FAIL_IF_NULL(result);
    result->x          = x;
    result->y          = y;
    result->background = WaypointPanel__CreateSprite(PANEL_WAYPOINT_BACK, palette_name);
    result->icons      = WaypointPanel__CreateSprite(PANEL_WAYPOINT_ICONS, palette_name);
    result->tabs       = WaypointPanel__CreateSprite(PANEL_WAYPOINT_TABS, palette_name);
    result->title      = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->title, LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);
    Label_SetColor(result->title, 0xC8, 0xB0, 0x70, 0xFF);
    Label_SetText(result->title, GameText_Get("waypointsheader", "Choose your destination"));

    size_t     size;
    uint8_t   *data   = FileManager_ReadFile(TABLE_LEVELS, &size);
    DataTable *levels = DataTable_Parse((const char *)data, size);
    FAIL_IF_NULL(levels);
    free(data);
    for (int i = 0; i < WAYPOINT_COUNT; i++) {
        // Other levels have a number that is out of range. The first row has an id of zero and is no level.
        int row = DATA_TABLE_NOT_FOUND;
        for (int k = 0; k < DataTable_GetRowCount(levels) && row == DATA_TABLE_NOT_FOUND; k++) {
            row = DataTable_GetInt(levels, k, "Id") > 0 && DataTable_GetInt(levels, k, "Waypoint") == i ? k : row;
        }
        const char *name = row == DATA_TABLE_NOT_FOUND ? "" : DataTable_GetString(levels, row, "LevelName");
        result->names[i] = Label_Create(FONTS_FONT16, PALETTE_UNITS);
        Label_SetAlignment(result->names[i], LABEL_ALIGN_BEGIN, LABEL_ALIGN_CENTER);
        Label_SetText(result->names[i], GameText_Get(name, name));
    }
    DataTable_Destroy(&levels);
    return result;
}

void WaypointPanel_Destroy(WaypointPanel **panel) {
    if (*panel == NULL) {
        return;
    }
    Sprite_Destroy(&(*panel)->background);
    Sprite_Destroy(&(*panel)->icons);
    Sprite_Destroy(&(*panel)->tabs);
    Label_Destroy(&(*panel)->title);
    for (int i = 0; i < WAYPOINT_COUNT; i++) {
        Label_Destroy(&(*panel)->names[i]);
    }
    free(*panel);
    *panel = NULL;
}

void WaypointPanel_Open(WaypointPanel *panel, int current) {
    panel->act = 0;
    while (panel->act + 1 < ACT_COUNT && current >= first_waypoints[panel->act + 1]) {
        panel->act++;
    }
}

bool WaypointPanel_ClickTab(WaypointPanel *panel, int x, int y) {
    const int tab = (x - panel->x - 2) / TAB_WIDTH;
    if (x < panel->x + 2 || tab >= ACT_COUNT || y < panel->y || y >= panel->y + TAB_HEIGHT) {
        return false;
    }
    panel->act = tab;
    return true;
}

int WaypointPanel_FindAt(const WaypointPanel *panel, int x, int y) {
    const int from_x = x - panel->x - ROW_X;
    const int from_y = y - panel->y - ROW_Y;
    if (from_x < 0 || from_x >= ROW_WIDTH || from_y < 0 || from_y >= ROW_COUNT * ROW_PITCH) {
        return NO_WAYPOINT;
    }
    const int result = first_waypoints[panel->act] + (from_y / ROW_PITCH);
    return result < first_waypoints[panel->act + 1] ? result : NO_WAYPOINT;
}

void WaypointPanel_Draw(WaypointPanel *panel, uint64_t known, int current, int mouse_x, int mouse_y) {
    const int pointed = WaypointPanel_FindAt(panel, mouse_x, mouse_y);
    Sprite_DrawMulti(panel->background, 0, panel->x, panel->y, 2, 2);
    for (int i = 0; i < ACT_COUNT; i++) {
        Sprite_DrawMulti(panel->tabs, (uint32_t)((i * 2) + (i == panel->act ? 0 : 1)), panel->x + 2 + (i * TAB_WIDTH),
                         panel->y, 1, 1);
    }
    Label_Draw(panel->title, panel->x + (WIDTH / 2), panel->y + TITLE_Y);
    for (int i = first_waypoints[panel->act]; i < first_waypoints[panel->act + 1]; i++) {
        const int  y     = panel->y + ROW_Y + ((i - first_waypoints[panel->act]) * ROW_PITCH);
        const bool found = (known & (1ULL << i)) != 0;
        const int  frame = i == current ? FRAME_CURRENT : (found ? FRAME_KNOWN : FRAME_UNKNOWN);
        Sprite_DrawMulti(panel->icons, (uint32_t)frame, panel->x + ROW_X + 1, y + 1, 1, 1);
        if (!found) {
            Label_SetColor(panel->names[i], 0x60, 0x60, 0x60, 0xFF);
        } else if (i == current || i == pointed) {
            Label_SetColor(panel->names[i], 0x70, 0x90, 0xFF, 0xFF);
        } else {
            Label_SetColor(panel->names[i], 0xFF, 0xFF, 0xFF, 0xFF);
        }
        Label_Draw(panel->names[i], panel->x + TEXT_X, y + (ICON_SIZE / 2));
    }
}

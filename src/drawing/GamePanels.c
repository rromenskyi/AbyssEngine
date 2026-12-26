#include "GamePanels.h"
#include "../common/FileManager.h"
#include "../common/Globals.h"
#include "../common/HeroTable.h"
#include "../common/Logging.h"
#include "../managers/InputManager.h"
#include "../types/DataTable.h"
#include "Cursor.h"
#include "Label.h"
#include "Sprite.h"
#include <stdlib.h>
#include <string.h>

#define SCREEN_WIDTH     800
#define SCREEN_HEIGHT    600
#define CONTROL_HEIGHT   55
#define CORNER_WIDTH     165 // The globes and the skills next to them
#define CORNER_HEIGHT    104
#define GLOBE_SIZE       80
#define GLOBE_Y          506
#define LIFE_X           29
#define MANA_X           691
#define PANEL_Y          60
#define INVENTORY_X      400
#define STASH_X          80
#define CELL_SIZE        29
#define BELT_X           422
#define BELT_Y           561
#define BELT_PITCH       31
#define BELT_SIZE        29
#define MINI_X           324
#define MINI_Y           519
#define MINI_WIDTH       152
#define MINI_HEIGHT      26
#define MESSAGE_TIME     3000
#define FRAME_ATTACK     2
#define FRAME_CLOSE      10
#define INVENTORY_FRAMES 4 // The first ones are for the smaller screen

enum OpenPanel { PANEL_NONE, PANEL_ONLY_INVENTORY, PANEL_STASH_AND_INVENTORY };

enum PanelButton {
    BUTTON_RUN,
    BUTTON_MENU,
    BUTTON_LEFT_SKILL,
    BUTTON_RIGHT_SKILL,
    BUTTON_CLOSE_INVENTORY,
    BUTTON_CLOSE_STASH,
    BUTTON_MINI_FIRST,
    BUTTON_MINI_CHARACTER = BUTTON_MINI_FIRST,
    BUTTON_MINI_INVENTORY,
    BUTTON_MINI_SKILLS,
    BUTTON_MINI_MAP,
    BUTTON_MINI_MESSAGES,
    BUTTON_MINI_QUESTS,
    BUTTON_MINI_OPTIONS,
    BUTTON_COUNT,
    BUTTON_NONE
};

typedef struct ButtonInfo {
    SDL_Rect    bounds;
    const char *name;
    int         frame; // Of the mini panel
    bool        missing;
} ButtonInfo;

static const ButtonInfo button_infos[BUTTON_COUNT] = {
    [BUTTON_RUN]             = {{255, 571, 16, 20}, "Run/Walk",      0,  false},
    [BUTTON_MENU]            = {{392, 561, 15, 24}, "Mini Panel",    0,  false},
    [BUTTON_LEFT_SKILL]      = {{117, 552, 48, 48}, "Left Skill",    0,  true },
    [BUTTON_RIGHT_SKILL]     = {{635, 552, 48, 48}, "Right Skill",   0,  true },
    [BUTTON_CLOSE_INVENTORY] = {{418, 445, 32, 32}, "Close",         0,  false},
    [BUTTON_CLOSE_STASH]     = {{353, 445, 32, 32}, "Close",         0,  false},
    [BUTTON_MINI_CHARACTER]  = {{327, 522, 20, 20}, "Character",     0,  true },
    [BUTTON_MINI_INVENTORY]  = {{348, 522, 20, 20}, "Inventory (I)", 2,  false},
    [BUTTON_MINI_SKILLS]     = {{369, 522, 20, 20}, "Skill Tree",    4,  true },
    [BUTTON_MINI_MAP]        = {{390, 522, 20, 20}, "Automap",       8,  true },
    [BUTTON_MINI_MESSAGES]   = {{411, 522, 20, 20}, "Message Log",   10, true },
    [BUTTON_MINI_QUESTS]     = {{432, 522, 20, 20}, "Quest Log",     12, true },
    [BUTTON_MINI_OPTIONS]    = {{453, 522, 20, 20}, "Game Menu",     14, true },
};

// Column prefixes in the inventory table
static const char *const slot_columns[EQUIPMENT_SLOT_COUNT] = {
    [EQUIPMENT_SLOT_HEAD] = "head",       [EQUIPMENT_SLOT_NECK] = "neck",     [EQUIPMENT_SLOT_TORSO] = "torso",
    [EQUIPMENT_SLOT_RIGHT_ARM] = "rArm",  [EQUIPMENT_SLOT_LEFT_ARM] = "lArm", [EQUIPMENT_SLOT_RIGHT_HAND] = "rHand",
    [EQUIPMENT_SLOT_LEFT_HAND] = "lHand", [EQUIPMENT_SLOT_BELT] = "belt",     [EQUIPMENT_SLOT_FEET] = "feet",
    [EQUIPMENT_SLOT_GLOVES] = "gloves",
};

typedef struct ItemImage {
    const ItemKind *kind;
    Sprite         *sprite; // NULL if there is no image
} ItemImage;

// A place for items on the screen
typedef struct ItemSpot {
    ItemPlace place;
    int       x;
    int       y;
} ItemSpot;

struct GamePanels {
    HeroSave         hero; // A copy, the caller may switch to another hero before the last save
    const char      *palette_name;
    HeroStats        stats;
    ItemTable       *item_table;
    Inventory        inventory;
    HeroItem         unknown_items[HERO_ITEMS_MAX]; // Kept in the file, but not shown
    int              unknown_count;
    bool             changed;
    SDL_Rect         slots[EQUIPMENT_SLOT_COUNT];
    SDL_Point        backpack;
    SDL_Point        stash;
    ItemImage       *images;
    int              image_count;
    Sprite          *control_sprite;
    Sprite          *globe_sprite;
    Sprite          *overlap_sprite;
    Sprite          *inventory_sprite;
    Sprite          *stash_sprite;
    Sprite          *border_sprite;
    Sprite          *button_sprite;
    Sprite          *run_sprite;
    Sprite          *menu_sprite;
    Sprite          *mini_sprite;
    Sprite          *mini_button_sprite;
    Sprite          *skill_sprite;
    Label           *hint_labels[2];
    Label           *message_label;
    uint64_t         message_time;
    enum OpenPanel   open;
    enum PanelButton armed; // The current mouse press started on this button
    bool             mini_open;
    bool             running;
    bool             mouse_was_down;
    bool             key_was_down;
};

static Sprite *GamePanels__CreateSprite(const char *path, const char *palette_name) {
    Sprite *result = Sprite_Create(path, palette_name);
    Sprite_SetBlendMode(result, SDL_BLENDMODE_BLEND);
    return result;
}

static void GamePanels__LoadLayout(GamePanels *panels) {
    size_t     size;
    uint8_t   *data  = FileManager_ReadFile(TABLE_INVENTORY, &size);
    DataTable *table = DataTable_Parse((const char *)data, size);
    FAIL_IF_NULL(table);
    free(data);

    // The rows ending with a 2 are for 800x600
    char name[32];
    snprintf(name, sizeof(name), "%s2", HeroClass_GetName(panels->hero.hero_class));
    const int hero_row  = DataTable_FindRowByText(table, "class", name);
    const int stash_row = DataTable_FindRowByText(table, "class", "Big Bank Page2");
    if (hero_row == DATA_TABLE_NOT_FOUND || stash_row == DATA_TABLE_NOT_FOUND) {
        LOG_ERROR("The layout of the inventory was not found");
    }
    for (int i = 0; i < EQUIPMENT_SLOT_COUNT; i++) {
        int                      values[4];
        static const char *const suffixes[4] = {"Left", "Top", "Width", "Height"};
        for (int k = 0; k < 4; k++) {
            snprintf(name, sizeof(name), "%s%s", slot_columns[i], suffixes[k]);
            values[k] = DataTable_GetInt(table, hero_row, name);
        }
        panels->slots[i] = (SDL_Rect){values[0], values[1], values[2], values[3]};
    }
    panels->backpack.x = DataTable_GetInt(table, hero_row, "gridLeft");
    panels->backpack.y = DataTable_GetInt(table, hero_row, "gridTop");
    panels->stash.x    = DataTable_GetInt(table, stash_row, "gridLeft");
    panels->stash.y    = DataTable_GetInt(table, stash_row, "gridTop");
    DataTable_Destroy(&table);
}

static void GamePanels__ShowMessage(GamePanels *panels, const char *text) {
    Label_SetText(panels->message_label, text);
    panels->message_time = MESSAGE_TIME;
}

static void GamePanels__Save(GamePanels *panels) {
    if (!panels->changed) {
        return;
    }
    HeroSave *hero   = &panels->hero;
    hero->has_items  = true;
    hero->item_count = 0;
    for (int i = 0; i < panels->inventory.count; i++) {
        hero->items[hero->item_count++] = panels->inventory.items[i].saved;
    }
    for (int i = 0; i < panels->unknown_count; i++) {
        hero->items[hero->item_count++] = panels->unknown_items[i];
    }
    panels->changed = false;
    if (HeroSave_Save(hero) != HERO_SAVE_OK) {
        LOG_ERROR("Could not save hero '%s'", hero->name);
        GamePanels__ShowMessage(panels, "The hero could not be saved");
    }
}

static void GamePanels__LoadItems(GamePanels *panels) {
    const HeroSave *hero = &panels->hero;
    for (int i = 0; i < hero->item_count; i++) {
        const ItemKind *kind = ItemTable_Find(panels->item_table, hero->items[i].code);
        if (kind == NULL || !Inventory_Add(&panels->inventory, kind, &hero->items[i])) {
            LOG_WARN("Item '%s' cannot be shown", hero->items[i].code);
            panels->unknown_items[panels->unknown_count++] = hero->items[i];
        }
    }
}

GamePanels *GamePanels_Create(const HeroSave *hero, const char *palette_name) {
    GamePanels *result = calloc(1, sizeof(GamePanels));
    FAIL_IF_NULL(result);
    result->hero           = *hero;
    result->palette_name   = palette_name;
    result->armed          = BUTTON_NONE;
    result->mouse_was_down = true;
    result->key_was_down   = true;

    result->control_sprite     = GamePanels__CreateSprite(PANEL_CONTROL, palette_name);
    result->globe_sprite       = GamePanels__CreateSprite(PANEL_GLOBES, palette_name);
    result->overlap_sprite     = GamePanels__CreateSprite(PANEL_GLOBE_OVERLAP, palette_name);
    result->inventory_sprite   = GamePanels__CreateSprite(PANEL_INVENTORY, palette_name);
    result->stash_sprite       = GamePanels__CreateSprite(PANEL_STASH, palette_name);
    result->border_sprite      = GamePanels__CreateSprite(PANEL_BORDER, palette_name);
    result->button_sprite      = GamePanels__CreateSprite(PANEL_BUTTONS, palette_name);
    result->run_sprite         = GamePanels__CreateSprite(PANEL_RUN_BUTTON, palette_name);
    result->menu_sprite        = GamePanels__CreateSprite(PANEL_MENU_BUTTON, palette_name);
    result->mini_sprite        = GamePanels__CreateSprite(PANEL_MINI, palette_name);
    result->mini_button_sprite = GamePanels__CreateSprite(PANEL_MINI_BUTTONS, palette_name);
    result->skill_sprite       = GamePanels__CreateSprite(PANEL_SKILL_ICONS, palette_name);
    for (int i = 0; i < 2; i++) {
        result->hint_labels[i] = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    }
    result->message_label = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->message_label, LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);

    HeroTable *hero_table = HeroTable_Create();
    result->item_table    = ItemTable_Create();
    result->stats         = HeroTable_GetStats(hero_table, hero->hero_class, hero->level);
    GamePanels__LoadLayout(result);
    if (hero->has_items) {
        GamePanels__LoadItems(result);
    } else {
        HeroTable_AddFirstItems(hero_table, hero->hero_class, result->item_table, &result->inventory);
        result->changed = true;
        GamePanels__Save(result);
    }
    HeroTable_Destroy(&hero_table);
    return result;
}

void GamePanels_Destroy(GamePanels **panels) {
    if (*panels == NULL) {
        return;
    }
    GamePanels *old = *panels;
    GamePanels__Save(old);
    Cursor_SetVisible(true);
    for (int i = 0; i < old->image_count; i++) {
        if (old->images[i].sprite != NULL) {
            Sprite_Destroy(&old->images[i].sprite);
        }
    }
    free(old->images);
    Sprite_Destroy(&old->control_sprite);
    Sprite_Destroy(&old->globe_sprite);
    Sprite_Destroy(&old->overlap_sprite);
    Sprite_Destroy(&old->inventory_sprite);
    Sprite_Destroy(&old->stash_sprite);
    Sprite_Destroy(&old->border_sprite);
    Sprite_Destroy(&old->button_sprite);
    Sprite_Destroy(&old->run_sprite);
    Sprite_Destroy(&old->menu_sprite);
    Sprite_Destroy(&old->mini_sprite);
    Sprite_Destroy(&old->mini_button_sprite);
    Sprite_Destroy(&old->skill_sprite);
    Label_Destroy(&old->hint_labels[0]);
    Label_Destroy(&old->hint_labels[1]);
    Label_Destroy(&old->message_label);
    ItemTable_Destroy(&old->item_table);
    free(old);
    *panels = NULL;
}

static bool GamePanels__Contains(const SDL_Rect *rect, int x, int y) {
    const SDL_Point point = {x, y};
    return SDL_PointInRect(&point, rect);
}

static bool GamePanels__IsButtonVisible(const GamePanels *panels, enum PanelButton button) {
    switch (button) {
    case BUTTON_CLOSE_INVENTORY:
        return panels->open != PANEL_NONE;
    case BUTTON_CLOSE_STASH:
        return panels->open == PANEL_STASH_AND_INVENTORY;
    default:
        return button < BUTTON_MINI_FIRST || panels->mini_open;
    }
}

static enum PanelButton GamePanels__FindButton(const GamePanels *panels, int x, int y) {
    for (enum PanelButton i = 0; i < BUTTON_COUNT; i++) {
        if (GamePanels__IsButtonVisible(panels, i) && GamePanels__Contains(&button_infos[i].bounds, x, y)) {
            return i;
        }
    }
    return BUTTON_NONE;
}

bool GamePanels_IsMouseOver(const GamePanels *panels) {
    const SDL_Rect mini = {MINI_X, MINI_Y, MINI_WIDTH, MINI_HEIGHT};
    int            x;
    int            y;
    InputManager_GetMousePosition(&x, &y);
    return y >= SCREEN_HEIGHT - CONTROL_HEIGHT ||
           (y >= SCREEN_HEIGHT - CORNER_HEIGHT && (x < CORNER_WIDTH || x >= SCREEN_WIDTH - CORNER_WIDTH)) ||
           panels->open == PANEL_STASH_AND_INVENTORY || (panels->open == PANEL_ONLY_INVENTORY && x >= INVENTORY_X) ||
           (panels->mini_open && GamePanels__Contains(&mini, x, y));
}

int GamePanels_GetViewCenter(const GamePanels *panels) {
    return panels->open == PANEL_ONLY_INVENTORY ? INVENTORY_X / 2 : SCREEN_WIDTH / 2;
}

void GamePanels_OpenStash(GamePanels *panels) { panels->open = PANEL_STASH_AND_INVENTORY; }

bool GamePanels_Close(GamePanels *panels) {
    if (panels->open == PANEL_NONE) {
        return false;
    }
    panels->open = PANEL_NONE;
    GamePanels__Save(panels);
    return true;
}

static void GamePanels__ToggleInventory(GamePanels *panels) {
    if (!GamePanels_Close(panels)) {
        panels->open = PANEL_ONLY_INVENTORY;
    }
}

void GamePanels_ToggleRunning(GamePanels *panels) { panels->running = !panels->running; }

bool GamePanels_IsRunning(const GamePanels *panels) { return panels->running; }

// Finds the cell below the mouse. If there is an item in the hand, it is centered around the mouse.
static bool GamePanels__FindCell(const ItemKind *held, SDL_Point grid, int columns, int rows, int x, int y,
                                 ItemSpot *spot) {
    const SDL_Rect bounds = {grid.x, grid.y, columns * CELL_SIZE, rows * CELL_SIZE};
    if (!GamePanels__Contains(&bounds, x, y)) {
        return false;
    }
    spot->x = (x - grid.x) / CELL_SIZE;
    spot->y = (y - grid.y) / CELL_SIZE;
    if (held != NULL) {
        const int left = x - grid.x - ((held->width - 1) * CELL_SIZE / 2);
        const int top  = y - grid.y - ((held->height - 1) * CELL_SIZE / 2);
        spot->x        = SDL_clamp(left / CELL_SIZE, 0, columns - held->width);
        spot->y        = SDL_clamp(top / CELL_SIZE, 0, rows - held->height);
    }
    return true;
}

static bool GamePanels__FindSpot(const GamePanels *panels, int x, int y, ItemSpot *spot) {
    const int       index = Inventory_FindHeld(&panels->inventory);
    const ItemKind *held  = index == NO_ITEM ? NULL : panels->inventory.items[index].kind;
    if (panels->open != PANEL_NONE) {
        for (int i = 0; i < EQUIPMENT_SLOT_COUNT; i++) {
            if (GamePanels__Contains(&panels->slots[i], x, y)) {
                *spot = (ItemSpot){ITEM_PLACE_EQUIPMENT, i, 0};
                return true;
            }
        }
        spot->place = ITEM_PLACE_BACKPACK;
        if (GamePanels__FindCell(held, panels->backpack, BACKPACK_COLUMNS, BACKPACK_ROWS, x, y, spot)) {
            return true;
        }
    }
    spot->place = ITEM_PLACE_STASH;
    if (panels->open == PANEL_STASH_AND_INVENTORY &&
        GamePanels__FindCell(held, panels->stash, STASH_COLUMNS, STASH_ROWS, x, y, spot)) {
        return true;
    }
    for (int i = 0; i < BELT_COLUMNS; i++) {
        const SDL_Rect bounds = {BELT_X + (i * BELT_PITCH), BELT_Y, BELT_SIZE, BELT_SIZE};
        if (GamePanels__Contains(&bounds, x, y)) {
            *spot = (ItemSpot){ITEM_PLACE_BELT, i, 0};
            return true;
        }
    }
    return false;
}

// Returns the area covered by an item of the given size, in cells
static SDL_Rect GamePanels__GetArea(const GamePanels *panels, const ItemSpot *spot, int width, int height) {
    switch (spot->place) {
    case ITEM_PLACE_EQUIPMENT:
        return panels->slots[spot->x];
    case ITEM_PLACE_BELT:
        return (SDL_Rect){BELT_X + (spot->x * BELT_PITCH), BELT_Y, BELT_SIZE, BELT_SIZE};
    default: {
        const SDL_Point grid = spot->place == ITEM_PLACE_STASH ? panels->stash : panels->backpack;
        return (SDL_Rect){grid.x + (spot->x * CELL_SIZE), grid.y + (spot->y * CELL_SIZE), width * CELL_SIZE,
                          height * CELL_SIZE};
    }
    }
}

static void GamePanels__ClickItem(GamePanels *panels, int x, int y) {
    ItemSpot spot;
    if (!GamePanels__FindSpot(panels, x, y, &spot)) {
        return;
    }
    if (Inventory_FindHeld(&panels->inventory) == NO_ITEM) {
        const int index  = Inventory_FindAt(&panels->inventory, spot.place, spot.x, spot.y);
        panels->changed |= Inventory_PickUp(&panels->inventory, index);
    } else {
        panels->changed |= Inventory_PutDown(&panels->inventory, spot.place, spot.x, spot.y);
    }
}

static void GamePanels__ClickButton(GamePanels *panels, enum PanelButton button) {
    if (button_infos[button].missing) {
        char text[64];
        snprintf(text, sizeof(text), "%s: not implemented yet", button_infos[button].name);
        GamePanels__ShowMessage(panels, text);
        return;
    }
    switch (button) {
    case BUTTON_RUN:
        GamePanels_ToggleRunning(panels);
        break;
    case BUTTON_MENU:
        panels->mini_open = !panels->mini_open;
        break;
    case BUTTON_MINI_INVENTORY:
        GamePanels__ToggleInventory(panels);
        break;
    default:
        GamePanels_Close(panels);
        break;
    }
}

void GamePanels_Update(GamePanels *panels, uint64_t delta) {
    int  x;
    int  y;
    bool mouse_down;
    InputManager_GetMousePosition(&x, &y);
    InputManager_GetMouseButtons(&mouse_down, NULL, NULL);
    panels->message_time -= SDL_min(panels->message_time, delta);

    const bool key_down = InputManager_IsKeyPressed(SDL_SCANCODE_I) || InputManager_IsKeyPressed(SDL_SCANCODE_B);
    if (key_down && !panels->key_was_down) {
        GamePanels__ToggleInventory(panels);
    }
    panels->key_was_down = key_down;

    const enum PanelButton button = GamePanels__FindButton(panels, x, y);
    if (mouse_down && !panels->mouse_was_down) {
        panels->armed = button;
        if (button == BUTTON_NONE) {
            GamePanels__ClickItem(panels, x, y);
        }
    } else if (!mouse_down) {
        if (panels->armed != BUTTON_NONE && panels->armed == button) {
            GamePanels__ClickButton(panels, button);
        }
        panels->armed = BUTTON_NONE;
    }
    panels->mouse_was_down = mouse_down;
    Cursor_SetVisible(Inventory_FindHeld(&panels->inventory) == NO_ITEM);
}

// Images are loaded when they are needed for the first time
static const Sprite *GamePanels__GetImage(GamePanels *panels, const ItemKind *kind) {
    for (int i = 0; i < panels->image_count; i++) {
        if (panels->images[i].kind == kind) {
            return panels->images[i].sprite;
        }
    }
    ItemImage image = {kind, NULL};
    char      path[128];
    snprintf(path, sizeof(path), ITEM_IMAGE_PATH, kind->image);
    if (FileManager_FileExists(path)) {
        image.sprite = GamePanels__CreateSprite(path, panels->palette_name);
    } else {
        LOG_WARN("No image for item '%s'", kind->code);
    }
    panels->images = realloc(panels->images, (size_t)(panels->image_count + 1) * sizeof(ItemImage));
    FAIL_IF_NULL(panels->images);
    panels->images[panels->image_count++] = image;
    return image.sprite;
}

static void GamePanels__DrawFrame(const Sprite *sprite, int frame, int x, int y) {
    Sprite_DrawMulti(sprite, (uint8_t)frame, x, y, 1, 1);
}

static void GamePanels__DrawItem(GamePanels *panels, const ItemKind *kind, int center_x, int center_y) {
    const Sprite *sprite = GamePanels__GetImage(panels, kind);
    if (sprite != NULL) {
        int width;
        int height;
        Sprite_GetFrameSize(sprite, 0, &width, &height);
        GamePanels__DrawFrame(sprite, 0, center_x - (width / 2), center_y - (height / 2));
    }
}

static void GamePanels__Fill(const SDL_Rect *rect, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(sdl_renderer, r, g, b, a);
    SDL_RenderFillRect(sdl_renderer, rect);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF); // Used to clear the screen
}

static void GamePanels__DrawControl(const GamePanels *panels, enum PanelButton pressed) {
    static const int positions[] = {0, 165, 293, 421, 549, 683};
    for (int i = 0; i < 6; i++) {
        int width;
        int height;
        Sprite_GetFrameSize(panels->control_sprite, (uint8_t)i, &width, &height);
        GamePanels__DrawFrame(panels->control_sprite, i, positions[i], SCREEN_HEIGHT - height);
    }
    // TODO: Empty the globes once life and mana can be lost
    GamePanels__DrawFrame(panels->globe_sprite, 0, LIFE_X, GLOBE_Y);
    GamePanels__DrawFrame(panels->globe_sprite, 1, MANA_X, GLOBE_Y);
    GamePanels__DrawFrame(panels->overlap_sprite, 0, 28, 507);
    GamePanels__DrawFrame(panels->overlap_sprite, 1, 690, 503);
    GamePanels__DrawFrame(panels->skill_sprite, FRAME_ATTACK, button_infos[BUTTON_LEFT_SKILL].bounds.x,
                          button_infos[BUTTON_LEFT_SKILL].bounds.y);
    GamePanels__DrawFrame(panels->skill_sprite, FRAME_ATTACK, button_infos[BUTTON_RIGHT_SKILL].bounds.x,
                          button_infos[BUTTON_RIGHT_SKILL].bounds.y);

    // Running in a town does not cost any stamina, so the bar is always full
    const SDL_Rect stamina = {273, 573, 100, 15};
    GamePanels__Fill(&stamina, 0xB0, 0x90, 0x38, 0xA0);

    GamePanels__DrawFrame(panels->run_sprite, (panels->running ? 2 : 0) + (pressed == BUTTON_RUN),
                          button_infos[BUTTON_RUN].bounds.x, button_infos[BUTTON_RUN].bounds.y);
    GamePanels__DrawFrame(panels->menu_sprite, (panels->mini_open ? 2 : 0) + (pressed == BUTTON_MENU),
                          button_infos[BUTTON_MENU].bounds.x, button_infos[BUTTON_MENU].bounds.y);
    if (panels->mini_open) {
        GamePanels__DrawFrame(panels->mini_sprite, 0, MINI_X, MINI_Y);
        for (enum PanelButton i = BUTTON_MINI_FIRST; i < BUTTON_COUNT; i++) {
            GamePanels__DrawFrame(panels->mini_button_sprite, button_infos[i].frame + (pressed == i),
                                  button_infos[i].bounds.x, button_infos[i].bounds.y);
        }
    }
}

static void GamePanels__DrawOpenPanels(const GamePanels *panels, enum PanelButton pressed) {
    if (panels->open == PANEL_NONE) {
        return;
    }
    Sprite_DrawMulti(panels->inventory_sprite, INVENTORY_FRAMES, INVENTORY_X, PANEL_Y, 2, 2);
    Sprite_DrawMulti(panels->border_sprite, 5, INVENTORY_X - 1, 0, 2, 1);
    GamePanels__DrawFrame(panels->border_sprite, 7, 713, 256);
    GamePanels__DrawFrame(panels->border_sprite, 8, 544, 487);
    GamePanels__DrawFrame(panels->border_sprite, 9, INVENTORY_X - 1, 487);
    GamePanels__DrawFrame(panels->button_sprite, FRAME_CLOSE + (pressed == BUTTON_CLOSE_INVENTORY),
                          button_infos[BUTTON_CLOSE_INVENTORY].bounds.x, button_infos[BUTTON_CLOSE_INVENTORY].bounds.y);
    if (panels->open != PANEL_STASH_AND_INVENTORY) {
        return;
    }
    Sprite_DrawMulti(panels->stash_sprite, 0, STASH_X, PANEL_Y, 2, 2);
    Sprite_DrawMulti(panels->border_sprite, 0, 0, 0, 2, 1);
    GamePanels__DrawFrame(panels->border_sprite, 2, 0, 256);
    Sprite_DrawMulti(panels->border_sprite, 3, 0, 487, 2, 1);
    GamePanels__DrawFrame(panels->button_sprite, FRAME_CLOSE + (pressed == BUTTON_CLOSE_STASH),
                          button_infos[BUTTON_CLOSE_STASH].bounds.x, button_infos[BUTTON_CLOSE_STASH].bounds.y);
}

static void GamePanels__DrawItems(GamePanels *panels) {
    for (int i = 0; i < panels->inventory.count; i++) {
        const InventoryItem *item = &panels->inventory.items[i];
        const ItemSpot       spot = {item->saved.place, item->saved.x, item->saved.y};
        if (spot.place == ITEM_PLACE_HAND ||
            (spot.place == ITEM_PLACE_STASH && panels->open != PANEL_STASH_AND_INVENTORY) ||
            (spot.place != ITEM_PLACE_BELT && panels->open == PANEL_NONE)) {
            continue;
        }
        const SDL_Rect area = GamePanels__GetArea(panels, &spot, item->kind->width, item->kind->height);
        if (spot.place != ITEM_PLACE_BELT) {
            GamePanels__Fill(&area, 0x20, 0x20, 0x80, 0x40);
        }
        GamePanels__DrawItem(panels, item->kind, area.x + (area.w / 2), area.y + (area.h / 2));
    }
}

// Draws one or two lines above an area
static void GamePanels__DrawHint(GamePanels *panels, const SDL_Rect *area, const char *first, const char *second) {
    Label_SetText(panels->hint_labels[0], first);
    Label_SetText(panels->hint_labels[1], second);
    const int first_width  = Label_GetWidth(panels->hint_labels[0]);
    const int second_width = Label_GetWidth(panels->hint_labels[1]);
    const int width        = SDL_max(first_width, second_width) + 10;
    const int height       = second[0] == '\0' ? 20 : 38;
    const int x            = SDL_clamp(area->x + (area->w / 2) - (width / 2), 0, SCREEN_WIDTH - width);
    const int y            = SDL_max(area->y - height, 0);

    const SDL_Rect background = {x, y, width, height};
    GamePanels__Fill(&background, 0, 0, 0, 0xC0);
    Label_Draw(panels->hint_labels[0], x + ((width - first_width) / 2), y + 2);
    Label_Draw(panels->hint_labels[1], x + ((width - second_width) / 2), y + 20);
}

static void GamePanels__DrawHints(GamePanels *panels, int x, int y) {
    char                   text[64] = "";
    const SDL_Rect         life     = {LIFE_X, GLOBE_Y, GLOBE_SIZE, GLOBE_SIZE};
    const SDL_Rect         mana     = {MANA_X, GLOBE_Y, GLOBE_SIZE, GLOBE_SIZE};
    const SDL_Rect         stamina  = {273, 571, 101, 18};
    const enum PanelButton button   = GamePanels__FindButton(panels, x, y);
    ItemSpot               spot;
    if (button != BUTTON_NONE) {
        GamePanels__DrawHint(panels, &button_infos[button].bounds, button_infos[button].name, "");
    } else if (GamePanels__Contains(&life, x, y)) {
        snprintf(text, sizeof(text), "Life: %d / %d", panels->stats.life, panels->stats.life);
        GamePanels__DrawHint(panels, &life, text, "");
    } else if (GamePanels__Contains(&mana, x, y)) {
        snprintf(text, sizeof(text), "Mana: %d / %d", panels->stats.mana, panels->stats.mana);
        GamePanels__DrawHint(panels, &mana, text, "");
    } else if (GamePanels__Contains(&stamina, x, y)) {
        snprintf(text, sizeof(text), "Stamina: %d / %d", panels->stats.stamina, panels->stats.stamina);
        GamePanels__DrawHint(panels, &stamina, text, "");
    } else if (GamePanels__FindSpot(panels, x, y, &spot)) {
        const int index = Inventory_FindAt(&panels->inventory, spot.place, spot.x, spot.y);
        if (index == NO_ITEM) {
            return;
        }
        const InventoryItem *item = &panels->inventory.items[index];
        const ItemSpot       top  = {item->saved.place, item->saved.x, item->saved.y};
        const SDL_Rect       area = GamePanels__GetArea(panels, &top, item->kind->width, item->kind->height);
        if (item->saved.quantity > 0) {
            snprintf(text, sizeof(text), "Quantity: %d", item->saved.quantity);
        }
        GamePanels__DrawHint(panels, &area, item->kind->name, text);
    }
}

static void GamePanels__DrawHeldItem(GamePanels *panels, int held, int x, int y) {
    const ItemKind *kind = panels->inventory.items[held].kind;
    ItemSpot        spot;
    if (GamePanels__FindSpot(panels, x, y, &spot)) {
        // Try it with a copy
        Inventory      copy = panels->inventory;
        const bool     fits = Inventory_PutDown(&copy, spot.place, spot.x, spot.y);
        const SDL_Rect area = GamePanels__GetArea(panels, &spot, kind->width, kind->height);
        GamePanels__Fill(&area, fits ? 0x00 : 0xC0, fits ? 0xA0 : 0x00, 0x00, 0x50);
    }
    GamePanels__DrawItem(panels, kind, x, y);
}

void GamePanels_Draw(GamePanels *panels) {
    int x;
    int y;
    InputManager_GetMousePosition(&x, &y);
    const enum PanelButton hovered = GamePanels__FindButton(panels, x, y);
    const enum PanelButton pressed = panels->armed == hovered ? hovered : BUTTON_NONE;

    GamePanels__DrawOpenPanels(panels, pressed);
    GamePanels__DrawControl(panels, pressed);
    GamePanels__DrawItems(panels);
    if (panels->message_time > 0) {
        Label_Draw(panels->message_label, SCREEN_WIDTH / 2, 35);
    }

    const int held = Inventory_FindHeld(&panels->inventory);
    if (held == NO_ITEM) {
        GamePanels__DrawHints(panels, x, y);
    } else {
        GamePanels__DrawHeldItem(panels, held, x, y);
    }
}

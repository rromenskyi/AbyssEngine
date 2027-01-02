#include "GamePanels.h"
#include "../audio/GameSound.h"
#include "../common/Cube.h"
#include "../common/FileManager.h"
#include "../common/GameText.h"
#include "../common/Globals.h"
#include "../common/HeroTable.h"
#include "../common/Hirelings.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../common/Shop.h"
#include "../common/SkillText.h"
#include "../managers/InputManager.h"
#include "../managers/TouchManager.h"
#include "CharacterPanel.h"
#include "Cursor.h"
#include "Draw.h"
#include "Label.h"
#include "QuestPanel.h"
#include "SkillPanel.h"
#include "Sprite.h"
#include "WaypointPanel.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SCREEN_WIDTH            800
#define SCREEN_HEIGHT           600
#define CONTROL_HEIGHT          55
#define CORNER_WIDTH            165 // The globes and the skills next to them
#define CORNER_HEIGHT           104
#define GLOBE_SIZE              80
#define GLOBE_Y                 506
#define LIFE_X                  29
#define MANA_X                  691
#define PANEL_Y                 60
#define INVENTORY_X             400
#define STASH_X                 80
#define CELL_SIZE               29
#define SHOP_GRID_X             96
#define SHOP_GRID_Y             123
#define SHOP_TAB_X              82
#define SHOP_TAB_WIDTH          79
#define SHOP_TAB_HEIGHT         31
#define SHOP_GOLD_X             106
#define SHOP_GOLD_Y             421
#define BELT_X                  422
#define BELT_Y                  561
#define BELT_PITCH              31
#define BELT_SIZE               29
#define MINI_X                  324
#define MINI_Y                  519
#define MINI_WIDTH              152
#define MINI_HEIGHT             26
#define CARD_BUTTONS            4 // At most
#define CARD_WIDTH              112
#define CARD_HEIGHT             46
#define CARD_Y                  496 // Below the other panels
#define NO_SLOT                 (-1)
#define TOUCH_SLOTS             3 // Buttons for skills
#define MINI_TOUCH_SCALE        2 // For fingers, still fits below the other panels
#define MESSAGE_TIME            3000
#define MESSAGE_STEP            100
#define FRAME_ATTACK            2
#define FRAME_CLOSE             10
#define HEALING_SPEED           12 // Life per second
#define MANA_SPEED              20
#define MANA_TIME               120.0 // Seconds until all mana comes back by itself
#define TABS_LEFT_X             416   // The images of the second weapon and shield
#define TABS_RIGHT_X            647
#define TABS_Y                  83
#define SECOND_SET_X            5 // The slots of the second set are moved a little
#define SECOND_SET_Y            (-1)
#define EXPERIENCE_X            256
#define EXPERIENCE_Y            560
#define EXPERIENCE_WIDTH        120
#define EXPERIENCE_HEIGHT       3
#define CHOICE_Y                498 // Of the row of skills to choose from
#define CHOICE_COLUMNS          10
#define HINT_LINES              30
#define LINE_HEIGHT             16
#define GAMBLE_AHEAD            5 // Levels that things to gamble for may be above the hero
#define GAMBLE_SPREAD           10
#define ALLIES_X                8 // Pictures of those who fight for the hero
#define ALLIES_Y                8
#define ALLIES_PITCH            56
#define LIFE_BAR_HEIGHT         4
#define HIRELING_LEFT_X         5 // Relative to the panel
#define HIRELING_RIGHT_X        162
#define HIRELING_ROWS_Y         267
#define HIRELING_ROW_HEIGHT     24
#define HIRELING_NAME_WIDTH     100
#define HIRELING_VALUE_X        102
#define HIRELING_VALUE_WIDTH    50
#define LOW_LIFE                0.35
#define BLOCK_MAX               75
#define BLOW_WEAR               25 // One of so many blows costs the weapon a point of durability
#define ARMOR_WEAR              10 // The same for the armor
#define WEAR_WARNING            5
#define REPAIR_PART             4 // Our own choice: a full repair costs this part of the value
#define SOCKET_SIZE             28
#define BLIND_CHANCE            25 // Percent, the tables do not tell
#define FREEZE_CHANCE           20
#define SLOW_TIME               4000 // Milliseconds
#define MAGIC_FILE_COUNT        11
#define RESISTANCE_MAX          75
#define RESISTANCE_LIMIT        95 // With items that raise the other one
#define IZUAL_POINTS            2
#define TOME_POINTS             5   // The reward for the book of Lam Esen
#define ABSORB_MAX              40  // Percent
#define IMBUE_LEVELS            4   // Above the hero, our own choice
#define NAME_PRICE              400 // Of the name on an item, and for each level of the hero
#define NAME_PRICE_GAIN         40
#define SELF_REPAIR_TIME        400000 // Milliseconds, divided by the value of the property
#define TICKS_PER_SECOND        25
#define PERCENT(value, percent) ((value) * (100 + (percent)) / 100)
#define STASH_GOLD_X            183 // In the upper field of the panel
#define STASH_GOLD_Y            84
#define GOLD_X                  484
#define GOLD_Y                  451
#define INVENTORY_FRAMES        4 // The first ones are for the smaller screen

// One panel fits on each side of the screen. The stash and the shops need the inventory next to them.
enum LeftPanel {
    LEFT_NONE,
    LEFT_QUESTS,
    LEFT_WAYPOINTS,
    LEFT_CHARACTER,
    LEFT_STASH,
    LEFT_CUBE,
    LEFT_HIRELING,
    LEFT_SHOP
};
enum RightPanel { RIGHT_NONE, RIGHT_SKILLS, RIGHT_INVENTORY };

enum PanelButton {
    BUTTON_RUN,
    BUTTON_MENU,
    BUTTON_LEFT_SKILL,
    BUTTON_RIGHT_SKILL,
    BUTTON_CLOSE_INVENTORY,
    BUTTON_CLOSE_STASH,
    BUTTON_CLOSE_QUESTS,
    BUTTON_CLOSE_WAYPOINTS,
    BUTTON_CLOSE_SKILLS,
    BUTTON_CLOSE_CHARACTER,
    BUTTON_NEW_STATS,
    BUTTON_NEW_SKILLS,
    BUTTON_FIRST_SET,
    BUTTON_SECOND_SET,
    BUTTON_FIRST_SHIELD,
    BUTTON_SECOND_SHIELD,
    BUTTON_REPAIR,
    BUTTON_TRANSMUTE,
    BUTTON_PUT_GOLD,
    BUTTON_TAKE_GOLD,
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
    [BUTTON_RUN]             = {{255, 571, 16, 20},  "Run/Walk",         0,  false},
    [BUTTON_MENU]            = {{392, 561, 15, 24},  "Mini Panel",       0,  false},
    [BUTTON_LEFT_SKILL]      = {{117, 552, 48, 48},  "Left Skill",       0,  false},
    [BUTTON_RIGHT_SKILL]     = {{635, 552, 48, 48},  "Right Skill",      0,  false},
    [BUTTON_CLOSE_INVENTORY] = {{418, 445, 32, 32},  "Close",            0,  false},
    [BUTTON_CLOSE_STASH]     = {{353, 445, 32, 32},  "Close",            0,  false},
    [BUTTON_CLOSE_SKILLS]    = {{0, 0, 0, 0},        "Close",            0,  false}, // Its place depends on the page
    [BUTTON_CLOSE_CHARACTER] = {{0, 0, 0, 0},        "Close",            0,  false}, // The panel knows its place
    [BUTTON_NEW_STATS]       = {{206, 562, 30, 30},  "New Stats",        0,  false},
    [BUTTON_NEW_SKILLS]      = {{563, 562, 30, 30},  "New Skill",        0,  false},
    [BUTTON_FIRST_SET]       = {{417, 84, 30, 19},   "Swap Weapons (W)", 0,  false},
    [BUTTON_SECOND_SET]      = {{452, 84, 30, 19},   "Swap Weapons (W)", 0,  false},
    [BUTTON_FIRST_SHIELD]    = {{648, 84, 30, 19},   "Swap Weapons (W)", 0,  false},
    [BUTTON_SECOND_SHIELD]   = {{683, 84, 30, 19},   "Swap Weapons (W)", 0,  false},
    [BUTTON_REPAIR]          = {{300, 445, 32, 32},  "Repair",           18, false},
    [BUTTON_TRANSMUTE]       = {{175, 320, 130, 34}, "Transmute",        0,  false},
    [BUTTON_PUT_GOLD]        = {{95, 455, 100, 30},  "Store Gold",       0,  false},
    [BUTTON_TAKE_GOLD]       = {{205, 455, 100, 30}, "Take Gold",        0,  false},
    [BUTTON_CLOSE_QUESTS]    = {{357, 450, 32, 32},  "Close",            0,  false},
    [BUTTON_CLOSE_WAYPOINTS] = {{352, 446, 32, 32},  "Close",            0,  false},
    [BUTTON_MINI_CHARACTER]  = {{327, 522, 20, 20},  "Character (C)",    0,  false},
    [BUTTON_MINI_INVENTORY]  = {{348, 522, 20, 20},  "Inventory (I)",    2,  false},
    [BUTTON_MINI_SKILLS]     = {{369, 522, 20, 20},  "Skill Tree (S)",   4,  false},
    [BUTTON_MINI_MAP]        = {{390, 522, 20, 20},  "Automap (Tab)",    8,  false},
    [BUTTON_MINI_MESSAGES]   = {{411, 522, 20, 20},  "Message Log",      10, true },
    [BUTTON_MINI_QUESTS]     = {{432, 522, 20, 20},  "Quest Log (Q)",    12, false},
    [BUTTON_MINI_OPTIONS]    = {{453, 522, 20, 20},  "Game Menu (Esc)",  14, false},
};

static const char *const tab_names[SHOP_TAB_COUNT] = {[SHOP_TAB_ARMOR]        = "Armor",
                                                      [SHOP_TAB_WEAPONS]      = "Weapons",
                                                      [SHOP_TAB_MORE_WEAPONS] = "Weapons",
                                                      [SHOP_TAB_MISC]         = "Misc"};

// Rows of the table of traders
static const char *const trader_rows[TRADER_COUNT] = {
    [TRADER_AKARA] = "akara",     [TRADER_GHEED] = "gheed",       [TRADER_CHARSI] = "charsi",
    [TRADER_FARA] = "fara",       [TRADER_LYSANDER] = "lysander", [TRADER_DROGNAN] = "drognan",
    [TRADER_ELZIX] = "elzix",     [TRADER_HRATLI] = "hratli",     [TRADER_ORMUS] = "ormus",
    [TRADER_ALKOR] = "alkor",     [TRADER_ASHEARA] = "asheara",   [TRADER_HALBU] = "halbu",
    [TRADER_JAMELLA] = "jamella", [TRADER_LARZUK] = "larzuk",     [TRADER_MALAH] = "malah",
    [TRADER_ANYA] = "drehya"};

// Column prefixes in the inventory table
static const char *const slot_columns[EQUIPMENT_SLOT_COUNT] = {
    [EQUIPMENT_SLOT_HEAD] = "head",       [EQUIPMENT_SLOT_NECK] = "neck",     [EQUIPMENT_SLOT_TORSO] = "torso",
    [EQUIPMENT_SLOT_RIGHT_ARM] = "rArm",  [EQUIPMENT_SLOT_LEFT_ARM] = "lArm", [EQUIPMENT_SLOT_RIGHT_HAND] = "rHand",
    [EQUIPMENT_SLOT_LEFT_HAND] = "lHand", [EQUIPMENT_SLOT_BELT] = "belt",     [EQUIPMENT_SLOT_FEET] = "feet",
    [EQUIPMENT_SLOT_GLOVES] = "gloves",
};

typedef struct ItemImage {
    char    name[16]; // Of the file
    Sprite *sprite;   // NULL if there is none
} ItemImage;

// A place for items on the screen
typedef struct ItemSpot {
    ItemPlace place;
    int       x;
    int       y;
} ItemSpot;

// What fingers can do with a thing. It is asked for with buttons, because fingers slip and cannot just point.
typedef enum CardKind { CARD_NONE, CARD_ITEM, CARD_WARE, CARD_SALE, CARD_SOCKET } CardKind;

typedef enum CardAction {
    CARD_ACTION_NONE,
    CARD_ACTION_USE,
    CARD_ACTION_TAKE_OFF,
    CARD_ACTION_STORE, // Into the stash, or out of it
    CARD_ACTION_SELL,
    CARD_ACTION_DROP,
    CARD_ACTION_BUY,
    CARD_ACTION_INSERT,
    CARD_ACTION_CLOSE
} CardAction;

typedef struct Card {
    CardKind  kind;
    SDL_Point place; // Of the item on the screen, or where the one in the hand was let go
} Card;

struct GamePanels {
    HeroSave         hero; // A copy, the caller may switch to another hero before the last save
    const char      *palette_name;
    HeroStats        stats;
    double           life;
    Stamina          stamina;
    double           healing; // Life that the last potions will still give
    double           mana;
    double           mana_healing;
    HeroTable       *hero_table;
    ItemTable       *item_table;
    Inventory        inventory;
    HeroItem         unknown_items[HERO_ITEMS_MAX]; // Kept in the file, but not shown
    int              unknown_count;
    bool             changed;
    bool             in_town;
    Complaint        complaint; // For the scene
    bool             portal_used;
    bool             map_used;
    bool             game_menu_used;
    SDL_Rect         slots[EQUIPMENT_SLOT_COUNT];
    SDL_Point        backpack;
    SDL_Point        stash;
    SDL_Point        cube_grid;
    Cube            *cube;
    Sprite          *cube_sprite;
    bool             cube_missing; // There was no room for it
    Shop             shops[TRADER_COUNT];
    Shop             gamble; // Used instead while the hero gambles
    bool             gambling;
    bool             stocked[TRADER_COUNT]; // The wares stay the same until the game is left
    Trader           trader;
    ShopTab          tab;
    uint32_t         random;
    ItemImage       *images;
    int              image_count;
    Sprite          *control_sprite;
    Sprite          *globe_sprite;
    Sprite          *overlap_sprite;
    Sprite          *inventory_sprite;
    Sprite          *stash_sprite;
    Sprite          *shop_sprite;
    Sprite          *tab_sprite;
    Sprite          *border_sprite;
    Sprite          *button_sprite;
    Sprite          *run_sprite;
    Sprite          *menu_sprite;
    Sprite          *mini_sprite;
    Sprite          *mini_button_sprite;
    Sprite          *skill_sprite;
    Sprite          *gold_sprite;
    Label           *gold_label;
    Label           *tab_labels[SHOP_TAB_COUNT];
    Label           *hint_labels[2];
    Label           *message_label;
    uint64_t         message_time;
    enum LeftPanel   left;
    enum RightPanel  right;
    enum PanelButton armed; // The current mouse press started on this button
    bool             mini_open;
    bool             running;
    bool             mouse_was_down;
    bool             key_was_down;
    bool             quest_key_was_down;
    QuestPanel      *quests;
    int              cairn_order[CAIRN_STONES];
    WaypointPanel   *waypoints;
    int              waypoint;        // Where the hero stands
    int              chosen_waypoint; // To go to, or NO_WAYPOINT
    int              monsters_left;
    bool             right_was_down;
    bool             belt_was_down[BELT_COLUMNS];
    Skills           skills;
    SkillPanel      *skill_panel;
    CharacterPanel  *character_panel;
    Sprite          *weapon_tabs;
    Sprite          *point_buttons;
    bool             character_key_was_down;
    bool             swap_key_was_down;
    bool             skill_key_was_down;
    bool             hotkeys_were_down[HERO_HOTKEY_COUNT];
    Sprite          *class_icons;
    Card             card;
    bool             dropping;
    Label           *card_label;
    int              slot;       // The button for fingers that gets the chosen skill, or NO_SLOT
    enum PanelButton choosing;   // The button of the skill that is being chosen, or BUTTON_NONE
    int              guard;      // Percent of defense during an attack
    int              identifier; // The scroll or book that waits for an item, or NO_ITEM
    Label           *lines[HINT_LINES];
    DataTable       *skill_table;
    DataTable       *magic_files[MAGIC_FILE_COUNT];
    MagicTables      magic;
    HeroItem         set_bonus;                     // What the parts of sets add together
    uint32_t         worn_state;                    // Changes with everything that is worn
    bool             works[HERO_ITEMS_MAX];         // The items that are worn, not broken and not too heavy
    Sprite          *other_icons[HERO_CLASS_COUNT]; // For skills of other classes
    Sprite          *socket_sprite;
    Sprite          *portrait; // Of the hireling
    HirelingKind     portrait_kind;
    DataTable       *hireling_table;
    double           hireling_life;
    Sprite          *hireling_sprite;
    SDL_Rect         hireling_slots[EQUIPMENT_SLOT_COUNT]; // Empty for those that do not exist
    uint32_t         hireling_state;                       // Changes with everything that is worn
    bool             hireling_changed;
    uint32_t         repair_time;
    bool             naming;      // The next item that is clicked gets the name of the hero
    const char      *cow_refusal; // Why the way to the cows cannot be opened now, or NULL
    bool             cow_portal;  // It was opened just now
    bool             drilling;    // Or it gets sockets
    bool             engraving;   // Or a name without a price
    bool             imbuing;     // Or it becomes a rare one, naming is set as well
    double           hireling_healing;
    GameSound        thanks_sound; // The hireling likes what it gets
    GameSound        refusal_sound;
    GameSound        coin_sound; // Gold changes hands
    GameSound        cube_sound;
    GameSound        level_sound;
    GameSound        hireling_sound;
    GameSound        repair_sound;
    GameSound        drink_sound;
    GameSound        scroll_sound;
    bool             hireling_key_was_down;
};

static Sprite *GamePanels__CreateSprite(const char *path, const char *palette_name) {
    Sprite *result = Sprite_Create(path, palette_name);
    Sprite_SetBlendMode(result, SDL_BLENDMODE_BLEND);
    return result;
}

static SDL_Rect GamePanels__ReadSlot(const DataTable *table, int row, const char *prefix) {
    static const char *const suffixes[4] = {"Left", "Top", "Width", "Height"};
    int                      values[4];
    for (int i = 0; i < 4; i++) {
        char name[32];
        snprintf(name, sizeof(name), "%s%s", prefix, suffixes[i]);
        values[i] = DataTable_GetInt(table, row, name);
    }
    return (SDL_Rect){values[0], values[1], values[2], values[3]};
}

static Cube *GamePanels__LoadCube(void) {
    size_t     size;
    uint8_t   *data  = FileManager_ReadFile(TABLE_CUBE, &size);
    DataTable *table = DataTable_Parse((const char *)data, size);
    FAIL_IF_NULL(table);
    Cube *result = Cube_Create(table);
    FAIL_IF_NULL(result);
    if (Cube_GetCount(result) == 0) {
        LOG_WARN("The table with the recipes of the cube has an unknown form");
    }
    DataTable_Destroy(&table);
    free(data);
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
        panels->slots[i] = GamePanels__ReadSlot(table, hero_row, slot_columns[i]);
    }
    const int hireling_row = DataTable_FindRowByText(table, "class", "Hireling2");
    for (int i = 0; i < EQUIPMENT_SLOT_COUNT; i++) {
        if (i == EQUIPMENT_SLOT_HEAD || i == EQUIPMENT_SLOT_TORSO || i == EQUIPMENT_SLOT_RIGHT_ARM ||
            i == EQUIPMENT_SLOT_LEFT_ARM) {
            panels->hireling_slots[i] = GamePanels__ReadSlot(table, hireling_row, slot_columns[i]);
        }
    }
    panels->backpack.x  = DataTable_GetInt(table, hero_row, "gridLeft");
    panels->backpack.y  = DataTable_GetInt(table, hero_row, "gridTop");
    panels->stash.x     = DataTable_GetInt(table, stash_row, "gridLeft");
    panels->stash.y     = DataTable_GetInt(table, stash_row, "gridTop");
    const int cube_row  = DataTable_FindRowByText(table, "class", "Transmogrify Box2");
    panels->cube_grid.x = DataTable_GetInt(table, cube_row, "gridLeft");
    panels->cube_grid.y = DataTable_GetInt(table, cube_row, "gridTop");
    DataTable_Destroy(&table);
}

static void GamePanels__ShowMessage(GamePanels *panels, const char *text) {
    Label_SetText(panels->message_label, text);
    panels->message_time = MESSAGE_TIME;
}

// Also lets the hero say so
static void GamePanels__Refuse(GamePanels *panels, Complaint complaint, const char *text) {
    GamePanels__ShowMessage(panels, text);
    panels->complaint = complaint;
}

static int GamePanels__GetProperty(const HeroItem *item, ItemStat stat) {
    for (int i = 0; !item->unidentified && i < item->property_count; i++) {
        if (item->properties[i].stat == stat) {
            return item->properties[i].value;
        }
    }
    return 0;
}

// The value of a stat, with what it gains at each level of the hero
static int GamePanels__SumProperties(const HeroItem *item, ItemStat stat, int level) {
    int result = 0;
    for (int i = 0; i < item->property_count; i++) {
        const ItemProperty *property = &item->properties[i];
        if (property->stat == stat) {
            result += property->value;
        } else if (ItemStat_GetPerLevel(property->stat) == stat) {
            result += property->value * level / 8;
        }
    }
    return result;
}

int GamePanels_GetItemStat(const GamePanels *panels, ItemStat stat) {
    const int level  = panels->hero.level;
    int       result = GamePanels__SumProperties(&panels->set_bonus, stat, level);
    for (int i = 0; i < panels->inventory.count; i++) {
        const HeroItem *item  = &panels->inventory.items[i].saved;
        result               += panels->works[i] ? GamePanels__SumProperties(item, stat, level) : 0;
    }
    return result;
}

static bool GamePanels__IsBroken(const InventoryItem *item) {
    const int max = ItemMagic_GetMaxDurability(item->kind, &item->saved);
    return max > 0 && item->saved.wear >= max;
}

static int GamePanels__EaseRequirement(const HeroItem *item, int required) {
    return SDL_max(required * (100 + GamePanels__GetProperty(item, ITEM_STAT_REQUIREMENTS)) / 100, 0);
}

// Returns whether the hero can use an item. An item does not help to fulfill its own requirements.
static bool GamePanels__IsAllowed(const GamePanels *panels, int index) {
    const InventoryItem *item  = &panels->inventory.items[index];
    const HeroItem      *saved = &item->saved;
    const ItemKind       form  = ItemMagic_GetForm(item->kind, saved);
    const int           *have  = panels->stats.attributes;
    const int            level = panels->hero.level;
    const int own_strength     = panels->works[index] ? GamePanels__SumProperties(saved, ITEM_STAT_STRENGTH, level) : 0;
    const int own_dexterity = panels->works[index] ? GamePanels__SumProperties(saved, ITEM_STAT_DEXTERITY, level) : 0;
    return (item->kind->hero_class == HERO_CLASS_COUNT || item->kind->hero_class == (int)panels->hero.hero_class) &&
           level >= SDL_max(item->kind->required_level, saved->required_level) &&
           have[HERO_ATTRIBUTE_STRENGTH] - own_strength >= GamePanels__EaseRequirement(saved, form.required_strength) &&
           have[HERO_ATTRIBUTE_DEXTERITY] - own_dexterity >=
               GamePanels__EaseRequirement(saved, form.required_dexterity);
}

static const ItemKind *GamePanels__GetWeapon(const GamePanels *panels) {
    for (int i = 0; i < panels->inventory.count; i++) {
        const InventoryItem *item = &panels->inventory.items[i];
        if (panels->works[i] && item->kind->weapon) {
            return item->kind;
        }
    }
    return NULL;
}

static bool GamePanels__HasHireling(const GamePanels *panels);

SkillBonuses GamePanels_GetBonuses(const GamePanels *panels) {
    SkillBonuses result   = Skills_GetBonuses(&panels->skills, GamePanels__GetWeapon(panels));
    result.attack        += GamePanels_GetItemStat(panels, ITEM_STAT_ATTACK_PERCENT);
    result.attack_speed  += GamePanels_GetItemStat(panels, ITEM_STAT_ATTACK_SPEED);
    result.walk_speed    += GamePanels_GetItemStat(panels, ITEM_STAT_WALK_SPEED);
    result.mana_recovery += GamePanels_GetItemStat(panels, ITEM_STAT_MANA_RECOVERY);
    result.life          += GamePanels_GetItemStat(panels, ITEM_STAT_LIFE_PERCENT);
    result.mana          += GamePanels_GetItemStat(panels, ITEM_STAT_MANA_PERCENT);
    result.critical      += GamePanels_GetItemStat(panels, ITEM_STAT_DOUBLE_DAMAGE);
    result.cast_speed    += GamePanels_GetItemStat(panels, ITEM_STAT_CAST_SPEED);
    result.hit_recovery  += GamePanels_GetItemStat(panels, ITEM_STAT_HIT_RECOVERY);
    result.pierce        += GamePanels_GetItemStat(panels, ITEM_STAT_PIERCE);
    if (GamePanels__HasHireling(panels)) {
        Hirelings_AddAura(&panels->hero.hireling, &result);
    }
    // The table counts in parts of 256 for each tick
    result.life_recovery += GamePanels_GetItemStat(panels, ITEM_STAT_LIFE_RECOVERY) * TICKS_PER_SECOND / 256.0;
    return result;
}

static int GamePanels__AddSkillLevels(const HeroItem *item, const SkillInfo *info) {
    int result = 0;
    for (int i = 0; i < item->property_count; i++) {
        const ItemProperty *property = &item->properties[i];
        const bool          fits     = property->stat == ITEM_STAT_ALL_SKILLS ||
                          (property->stat == ITEM_STAT_CLASS_SKILLS && property->param == info->hero_class) ||
                          (property->stat == ITEM_STAT_PAGE_SKILLS &&
                           property->param == (info->hero_class * SKILL_PAGES) + info->page) ||
                          (property->stat == ITEM_STAT_SKILL && property->param == info->id);
        result += fits ? property->value : 0;
    }
    return result;
}

static int GamePanels__GetSkillBonus(const GamePanels *panels, const SkillInfo *info) {
    int result = GamePanels__AddSkillLevels(&panels->set_bonus, info);
    for (int i = 0; i < panels->inventory.count; i++) {
        result += panels->works[i] ? GamePanels__AddSkillLevels(&panels->inventory.items[i].saved, info) : 0;
    }
    return result;
}

// Looking up sets and skills takes time, so it is only done when something changes
static void GamePanels__UpdateWorn(GamePanels *panels) {
    const HeroItem *worn[EQUIPMENT_SLOT_COUNT];
    SkillCharges    charges[SKILL_BORROWED_MAX];
    int             worn_count   = 0;
    int             charge_count = 0;
    uint32_t        state        = 5381 + (uint32_t)panels->inventory.count;
    for (int i = 0; i < panels->inventory.count; i++) {
        const HeroItem *item = &panels->inventory.items[i].saved;
        if (!panels->works[i]) {
            continue;
        }
        state = (state * 33) ^ ((uint32_t)i + ((uint32_t)item->origin << 8) + ((uint32_t)item->charge_skill << 16));
        state = (state * 33) ^ (uint32_t)item->charges;
        for (int k = 0; k < item->property_count; k++) {
            state = (state * 33) ^ (uint32_t)(item->properties[k].stat + (item->properties[k].value * 128));
        }
        if (worn_count < EQUIPMENT_SLOT_COUNT) {
            worn[worn_count++] = item;
        }
        if (item->charge_skill != 0 && charge_count < SKILL_BORROWED_MAX) {
            charges[charge_count++] = (SkillCharges){item->charge_skill, item->charge_level, item->charges};
        }
    }
    if (state == panels->worn_state) {
        return;
    }
    panels->worn_state = state;
    ItemMagic_GetSetBonus(&panels->magic, worn, worn_count, &panels->set_bonus);
    Skills_SetBorrowed(&panels->skills, panels->skill_table, charges, charge_count);
    for (int i = 0; i < panels->skills.count; i++) {
        panels->skills.bonus[i] = GamePanels__GetSkillBonus(panels, &panels->skills.infos[i]);
    }
}

static bool GamePanels__HasHireling(const GamePanels *panels) {
    return panels->hero.hireling.name != 0 && !panels->hero.hireling.dead;
}

static bool GamePanels__CanHirelingUse(const GamePanels *panels, const InventoryItem *item) {
    const HeroHireling *hireling = &panels->hero.hireling;
    const DataTable    *table    = panels->hireling_table;
    const ItemKind      form     = ItemMagic_GetForm(item->kind, &item->saved);
    return !item->saved.unidentified && !GamePanels__IsBroken(item) &&
           hireling->level >= SDL_max(item->kind->required_level, item->saved.required_level) &&
           Hirelings_GetStrength(table, hireling) >=
               GamePanels__EaseRequirement(&item->saved, form.required_strength) &&
           Hirelings_GetDexterity(table, hireling) >=
               GamePanels__EaseRequirement(&item->saved, form.required_dexterity);
}

Summon GamePanels_GetHirelingSummon(const GamePanels *panels) {
    const InventoryItem *worn[EQUIPMENT_SLOT_COUNT];
    int                  count = 0;
    for (int i = 0; i < panels->inventory.count && count < EQUIPMENT_SLOT_COUNT; i++) {
        const InventoryItem *item = &panels->inventory.items[i];
        if (item->saved.place == ITEM_PLACE_HIRELING && GamePanels__CanHirelingUse(panels, item)) {
            worn[count++] = item;
        }
    }
    return Hirelings_GetSummon(panels->hireling_table, &panels->hero.hireling, worn, count);
}

static void GamePanels__UpdateHirelingState(GamePanels *panels) {
    uint32_t state = 5381;
    for (int i = 0; i < panels->inventory.count; i++) {
        const HeroItem *item = &panels->inventory.items[i].saved;
        if (item->place != ITEM_PLACE_HIRELING) {
            continue;
        }
        for (const char *ch = item->code; *ch != '\0'; ch++) {
            state = (state * 33) ^ (uint8_t)*ch;
        }
        state = (state * 33) ^ (uint32_t)(item->unidentified + (item->ethereal * 2) + ((int)item->grade * 4));
        for (int k = 0; k < item->property_count; k++) {
            state = (state * 33) ^ (uint32_t)(item->properties[k].stat + (item->properties[k].value * 128));
        }
    }
    panels->hireling_changed |= state != panels->hireling_state;
    panels->hireling_state    = state;
}

bool GamePanels_TakeHirelingChange(GamePanels *panels) {
    const bool result        = panels->hireling_changed;
    panels->hireling_changed = false;
    return result;
}

double GamePanels_TakeHirelingHealing(GamePanels *panels) {
    const double result      = panels->hireling_healing;
    panels->hireling_healing = 0;
    return result;
}

// Charms only have to be carried
static bool GamePanels__IsInUse(const InventoryItem *item) {
    return item->saved.place == ITEM_PLACE_EQUIPMENT ||
           (item->saved.place == ITEM_PLACE_BACKPACK && ItemMagic_IsCharm(item->kind));
}

// In how many difficulties somebody has given a reward that stays for ever
static int GamePanels__CountRewards(const GamePanels *panels, QuestId quest, int stage) {
    int result = 0;
    for (int i = 0; i < DIFFICULTY_COUNT; i++) {
        result += HeroSave_GetStage(&panels->hero, (Difficulty)i, quest) >= stage ? 1 : 0;
    }
    return result;
}

// Has to be called after everything that changes the hero or the items that are worn
static void GamePanels__UpdateStats(GamePanels *panels) {
    static const ItemStat stats[HERO_ATTRIBUTE_COUNT] = {ITEM_STAT_STRENGTH, ITEM_STAT_DEXTERITY, ITEM_STAT_VITALITY,
                                                         ITEM_STAT_ENERGY};
    int                   added[HERO_ATTRIBUTE_COUNT];
    for (int i = 0; i < HERO_ITEMS_MAX; i++) {
        const InventoryItem *item = &panels->inventory.items[i];
        panels->works[i] = i < panels->inventory.count && GamePanels__IsInUse(item) && !item->saved.unidentified &&
                           !GamePanels__IsBroken(item) && GamePanels__IsAllowed(panels, i);
    }
    GamePanels__UpdateHirelingState(panels);
    GamePanels__UpdateWorn(panels);
    for (int i = 0; i < HERO_ATTRIBUTE_COUNT; i++) {
        added[i] = panels->hero.attributes[i] + GamePanels_GetItemStat(panels, stats[i]);
    }
    panels->stats          = HeroTable_GetStats(panels->hero_table, panels->hero.hero_class, panels->hero.level, added);
    panels->stats.life    += GamePanels_GetItemStat(panels, ITEM_STAT_LIFE);
    panels->stats.life    += GamePanels__CountRewards(panels, QUEST_BIRD, BIRD_QUEST_REWARDED) * BIRD_QUEST_LIFE;
    panels->stats.mana    += GamePanels_GetItemStat(panels, ITEM_STAT_MANA);
    panels->stats.stamina += GamePanels_GetItemStat(panels, ITEM_STAT_STAMINA);
}

int GamePanels_GetLifePercent(const GamePanels *panels) {
    return SDL_clamp((int)(panels->life * 100 / SDL_max(GamePanels_GetMaxLife(panels), 1)), 0, 100);
}

int GamePanels_GetMaxLife(const GamePanels *panels) {
    return PERCENT(panels->stats.life, GamePanels_GetBonuses(panels).life);
}

static int GamePanels__GetMaxMana(const GamePanels *panels) {
    return PERCENT(panels->stats.mana, GamePanels_GetBonuses(panels).mana);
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
    Skills_Store(&panels->skills, hero);
    panels->changed = HeroSave_Save(hero) != HERO_SAVE_OK; // Otherwise the next time tries it again
    if (panels->changed) {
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

// Charms had no properties in older versions
static void GamePanels__RepairCharms(GamePanels *panels) {
    for (int i = 0; i < panels->inventory.count; i++) {
        InventoryItem *item = &panels->inventory.items[i];
        if (ItemMagic_IsCharm(item->kind) && item->saved.quality == ITEM_QUALITY_NORMAL &&
            ItemMagic_Improve(&panels->magic, item->kind, SDL_max(panels->hero.level, item->kind->level),
                              ITEM_QUALITY_MAGIC, &panels->random, &item->saved)) {
            panels->changed = true;
        }
    }
}

static Sprite *GamePanels__LoadIcons(HeroClass hero_class, const char *palette_name) {
    static const char *const letters[HERO_CLASS_COUNT] = {
        [HERO_CLASS_AMAZON] = "Am",    [HERO_CLASS_ASSASSIN] = "As", [HERO_CLASS_NECROMANCER] = "Ne",
        [HERO_CLASS_BARBARIAN] = "Ba", [HERO_CLASS_PALADIN] = "Pa",  [HERO_CLASS_SORCERESS] = "So",
        [HERO_CLASS_DRUID] = "Dr"};
    char path[64];
    snprintf(path, sizeof(path), PANEL_CLASS_ICONS, letters[hero_class]);
    return GamePanels__CreateSprite(path, palette_name);
}

static const Sprite *GamePanels__GetIcons(GamePanels *panels, int hero_class) {
    if (hero_class == (int)panels->hero.hero_class || hero_class >= HERO_CLASS_COUNT) {
        return panels->class_icons;
    }
    if (panels->other_icons[hero_class] == NULL) {
        panels->other_icons[hero_class] = GamePanels__LoadIcons((HeroClass)hero_class, panels->palette_name);
    }
    return panels->other_icons[hero_class];
}

static void GamePanels__LoadMagic(GamePanels *panels) {
    static const char *const paths[MAGIC_FILE_COUNT] = {TABLE_ITEM_TYPES,    TABLE_MAGIC_PREFIXES, TABLE_MAGIC_SUFFIXES,
                                                        TABLE_RARE_PREFIXES, TABLE_RARE_SUFFIXES,  TABLE_UNIQUE_ITEMS,
                                                        TABLE_SETS,          TABLE_GEMS,           TABLE_RUNEWORDS,
                                                        TABLE_SUPERIOR,      TABLE_LOW_QUALITY};
    DataTable              **files                   = panels->magic_files;
    for (int i = 0; i < MAGIC_FILE_COUNT; i++) {
        size_t   size;
        uint8_t *data = FileManager_ReadFile(paths[i], &size);
        files[i]      = DataTable_Parse((const char *)data, size);
        FAIL_IF_NULL(files[i]);
        free(data);
    }
    panels->magic = (MagicTables){
        .types     = files[0],
        .affixes   = {files[1], files[2]},
        .names     = {files[3], files[4]},
        .uniques   = files[5],
        .sets      = files[6],
        .gems      = files[7],
        .runewords = files[8],
        .superior  = files[9],
        .low       = files[10],
        .translate = GameText_Get
    };
}

const MagicTables *GamePanels_GetMagic(const GamePanels *panels) { return &panels->magic; }

// Everything that depends on who follows the hero
static void GamePanels__UpdatePortrait(GamePanels *panels) {
    static const char *const paths[] = {[HIRELING_ORIGIN_ROGUES]     = HIRELING_PORTRAIT,
                                        [HIRELING_ORIGIN_GUARDS]     = HIRELING_PORTRAIT_GUARD,
                                        [HIRELING_ORIGIN_WOLVES]     = HIRELING_PORTRAIT_WOLF,
                                        [HIRELING_ORIGIN_BARBARIANS] = HIRELING_PORTRAIT_BARB};
    const HirelingKind       kind    = panels->hero.hireling.kind;
    panels->inventory.hireling       = kind;
    if (panels->portrait != NULL && panels->portrait_kind == kind) {
        return;
    }
    if (panels->portrait != NULL) {
        Sprite_Destroy(&panels->portrait);
    }
    panels->portrait      = GamePanels__CreateSprite(paths[Hirelings_GetOrigin(kind)], panels->palette_name);
    panels->portrait_kind = kind;
}

// Grows from the middle of its lower edge
static SDL_Rect GamePanels__GetMiniArea(void) {
    const int scale = TouchManager_IsActive() ? MINI_TOUCH_SCALE : 1;
    return (SDL_Rect){MINI_X - (MINI_WIDTH * (scale - 1) / 2), MINI_Y - (MINI_HEIGHT * (scale - 1)), MINI_WIDTH * scale,
                      MINI_HEIGHT * scale};
}

static int GamePanels__GetMaxStamina(const GamePanels *panels);

GamePanels *GamePanels_Create(const HeroSave *hero, const char *palette_name) {
    GamePanels *result = calloc(1, sizeof(GamePanels));
    FAIL_IF_NULL(result);
    result->hero             = *hero;
    result->palette_name     = palette_name;
    result->armed            = BUTTON_NONE;
    result->choosing         = BUTTON_NONE;
    result->slot             = NO_SLOT;
    result->identifier       = NO_ITEM;
    result->right_was_down   = true;
    result->random           = (uint32_t)time(NULL);
    result->mouse_was_down   = true;
    result->key_was_down     = true;
    result->monsters_left    = UNKNOWN_MONSTER_COUNT;
    result->quests           = QuestPanel_Create(STASH_X, PANEL_Y, palette_name);
    result->waypoints        = WaypointPanel_Create(STASH_X, PANEL_Y, palette_name);
    result->chosen_waypoint  = NO_WAYPOINT;
    result->hero.waypoints  |= 1; // The one of the town

    result->control_sprite   = GamePanels__CreateSprite(PANEL_CONTROL, palette_name);
    result->globe_sprite     = GamePanels__CreateSprite(PANEL_GLOBES, palette_name);
    result->overlap_sprite   = GamePanels__CreateSprite(PANEL_GLOBE_OVERLAP, palette_name);
    result->inventory_sprite = GamePanels__CreateSprite(PANEL_INVENTORY, palette_name);
    result->stash_sprite     = GamePanels__CreateSprite(PANEL_STASH, palette_name);
    result->cube_sprite      = GamePanels__CreateSprite(PANEL_CUBE, palette_name);
    result->cube             = GamePanels__LoadCube();
    result->shop_sprite      = GamePanels__CreateSprite(PANEL_SHOP, palette_name);
    result->tab_sprite       = GamePanels__CreateSprite(PANEL_SHOP_TABS, palette_name);
    result->border_sprite    = GamePanels__CreateSprite(PANEL_BORDER, palette_name);
    result->button_sprite    = GamePanels__CreateSprite(PANEL_BUTTONS, palette_name);
    result->run_sprite       = GamePanels__CreateSprite(PANEL_RUN_BUTTON, palette_name);
    result->running          = TouchManager_IsActive(); // There is no key to hold or to press
    result->menu_sprite      = GamePanels__CreateSprite(PANEL_MENU_BUTTON, palette_name);
    // Fingers get larger ones
    const int mini_size        = GamePanels__GetMiniArea().w / MINI_WIDTH;
    result->mini_sprite        = Sprite_CreateLarge(PANEL_MINI, palette_name, mini_size);
    result->mini_button_sprite = Sprite_CreateLarge(PANEL_MINI_BUTTONS, palette_name, mini_size);
    result->skill_sprite       = GamePanels__CreateSprite(PANEL_SKILL_ICONS, palette_name);
    result->weapon_tabs        = GamePanels__CreateSprite(PANEL_WEAPON_TABS, palette_name);
    result->point_buttons      = GamePanels__CreateSprite(PANEL_NEW_POINTS, palette_name);
    result->character_panel    = CharacterPanel_Create(STASH_X, PANEL_Y, palette_name);
    result->gold_sprite        = GamePanels__CreateSprite(PANEL_GOLD_BUTTON, palette_name);
    result->gold_label         = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    for (int i = 0; i < 2; i++) {
        result->hint_labels[i] = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    }
    for (int i = 0; i < HINT_LINES; i++) {
        result->lines[i] = Label_Create(FONTS_FONT16, PALETTE_UNITS);
        Label_SetAlignment(result->lines[i], LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);
    }
    for (int i = 0; i < SHOP_TAB_COUNT; i++) {
        result->tab_labels[i] = Label_Create(FONTS_FONT16, PALETTE_UNITS);
        Label_SetAlignment(result->tab_labels[i], LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);
        Label_SetText(result->tab_labels[i], tab_names[i]);
    }
    result->card_label    = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    result->message_label = Label_Create(FONTS_FONT16, PALETTE_UNITS);
    Label_SetAlignment(result->card_label, LABEL_ALIGN_CENTER, LABEL_ALIGN_CENTER);
    Label_SetAlignment(result->message_label, LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);

    result->hero_table = HeroTable_Create();
    result->item_table = ItemTable_Create();
    result->stats      = HeroTable_GetStats(result->hero_table, hero->hero_class, hero->level, hero->attributes);
    result->life       = result->stats.life;

    {
        size_t     size;
        uint8_t   *data  = FileManager_ReadFile(TABLE_SKILLS, &size);
        DataTable *table = DataTable_Parse((const char *)data, size);
        FAIL_IF_NULL(table);
        free(data);
        Skills_Load(&result->skills, table, hero);
        result->skill_table = table;
        GamePanels__LoadMagic(result);
        result->socket_sprite  = GamePanels__CreateSprite(PANEL_SOCKET, palette_name);
        DataTable *sounds      = GameSound_LoadTable();
        result->coin_sound     = GameSound_Find(sounds, "ESOUND_ITEM_GOLD");
        result->cube_sound     = GameSound_Find(sounds, "ESOUND_QUEST_HORADRIC_STAFF_LIGHT");
        result->level_sound    = GameSound_Find(sounds, "ESOUND_CURSOR_LEVEL_UP");
        result->hireling_sound = GameSound_Find(sounds, "ESOUND_CURSOR_LEVEL_UP_HIRELING");
        result->drink_sound    = GameSound_Find(sounds, "ESOUND_ITEM_POTION_DRINK");
        result->scroll_sound   = GameSound_Find(sounds, "ESOUND_ITEM_SCROLL");
        result->repair_sound   = GameSound_Find(sounds, "ESOUND_CURSOR_REPAIR_ITEM");
        result->thanks_sound   = GameSound_Find(sounds, "ESOUND_HIREABLE_FEMALE_I_WILL_USE_THAT");
        result->refusal_sound  = GameSound_Find(sounds, "ESOUND_HIREABLE_FEMALE_I_CANT_USE_THAT_YET");
        DataTable_Destroy(&sounds);
        result->hireling_sprite = GamePanels__CreateSprite(PANEL_HIRELING, palette_name);
        GamePanels__UpdatePortrait(result);
        data                   = FileManager_ReadFile(TABLE_HIRELINGS, &size);
        result->hireling_table = DataTable_Parse((const char *)data, size);
        FAIL_IF_NULL(result->hireling_table);
        free(data);
        result->class_icons = GamePanels__LoadIcons(hero->hero_class, palette_name);
        result->skill_panel = SkillPanel_Create(INVENTORY_X, PANEL_Y, hero->hero_class, palette_name);
    }
    GamePanels__LoadLayout(result);
    if (hero->has_items) {
        GamePanels__LoadItems(result);
    } else {
        HeroTable_AddFirstItems(result->hero_table, hero->hero_class, result->item_table, &result->inventory);
        result->changed = true;
        GamePanels__Save(result);
    }
    GamePanels__RepairCharms(result);
    GamePanels__UpdateStats(result);
    result->life = GamePanels_GetMaxLife(result);
    Stamina_Fill(&result->stamina, GamePanels__GetMaxStamina(result));
    result->mana = GamePanels__GetMaxMana(result);
    return result;
}

void GamePanels_Save(GamePanels *panels) { GamePanels__Save(panels); }

void GamePanels_Destroy(GamePanels **panels) {
    if (*panels == NULL) {
        return;
    }
    GamePanels *old = *panels;
    GamePanels__Save(old);
    Cursor_SetVisible(true);
    Cursor_SetType(CURSOR_STANDARD);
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
    Sprite_Destroy(&old->cube_sprite);
    Cube_Destroy(&old->cube);
    Sprite_Destroy(&old->shop_sprite);
    Sprite_Destroy(&old->tab_sprite);
    Sprite_Destroy(&old->border_sprite);
    Sprite_Destroy(&old->button_sprite);
    Sprite_Destroy(&old->run_sprite);
    Sprite_Destroy(&old->menu_sprite);
    Sprite_Destroy(&old->mini_sprite);
    Sprite_Destroy(&old->mini_button_sprite);
    Sprite_Destroy(&old->skill_sprite);
    Sprite_Destroy(&old->gold_sprite);
    for (int i = 0; i < SHOP_TAB_COUNT; i++) {
        Label_Destroy(&old->tab_labels[i]);
    }
    Label_Destroy(&old->gold_label);
    Label_Destroy(&old->hint_labels[0]);
    Label_Destroy(&old->hint_labels[1]);
    Label_Destroy(&old->message_label);
    Label_Destroy(&old->card_label);
    QuestPanel_Destroy(&old->quests);
    WaypointPanel_Destroy(&old->waypoints);
    SkillPanel_Destroy(&old->skill_panel);
    for (int i = 0; i < HINT_LINES; i++) {
        Label_Destroy(&old->lines[i]);
    }
    CharacterPanel_Destroy(&old->character_panel);
    DataTable_Destroy(&old->skill_table);
    Sprite_Destroy(&old->portrait);
    Sprite_Destroy(&old->hireling_sprite);
    DataTable_Destroy(&old->hireling_table);
    for (int i = 0; i < MAGIC_FILE_COUNT; i++) {
        DataTable_Destroy(&old->magic_files[i]);
    }
    for (int i = 0; i < HERO_CLASS_COUNT; i++) {
        if (old->other_icons[i] != NULL) {
            Sprite_Destroy(&old->other_icons[i]);
        }
    }
    Sprite_Destroy(&old->socket_sprite);
    Sprite_Destroy(&old->weapon_tabs);
    Sprite_Destroy(&old->point_buttons);
    Sprite_Destroy(&old->class_icons);
    ItemTable_Destroy(&old->item_table);
    HeroTable_Destroy(&old->hero_table);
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
        return panels->right == RIGHT_INVENTORY;
    case BUTTON_CLOSE_QUESTS:
        return panels->left == LEFT_QUESTS;
    case BUTTON_CLOSE_WAYPOINTS:
        return panels->left == LEFT_WAYPOINTS;
    case BUTTON_CLOSE_STASH:
        return panels->left >= LEFT_STASH;
    case BUTTON_CLOSE_SKILLS:
        return panels->right == RIGHT_SKILLS;
    case BUTTON_CLOSE_CHARACTER:
        return panels->left == LEFT_CHARACTER;
    case BUTTON_NEW_STATS:
        return panels->hero.attribute_points > 0;
    case BUTTON_NEW_SKILLS:
        return panels->hero.skill_points > 0;
    case BUTTON_TRANSMUTE:
        return panels->left == LEFT_CUBE;
    case BUTTON_PUT_GOLD:
    case BUTTON_TAKE_GOLD:
        return panels->left == LEFT_STASH;
    case BUTTON_REPAIR:
        return panels->left == LEFT_SHOP && Shop_CanRepair(panels->trader);
    case BUTTON_FIRST_SET:
    case BUTTON_SECOND_SET:
    case BUTTON_FIRST_SHIELD:
    case BUTTON_SECOND_SHIELD:
        return panels->right == RIGHT_INVENTORY;
    default:
        return button < BUTTON_MINI_FIRST || panels->mini_open;
    }
}

static SDL_Rect GamePanels__GetButtonArea(const GamePanels *panels, enum PanelButton button) {
    if (button >= BUTTON_MINI_FIRST && button < BUTTON_COUNT) {
        const SDL_Rect mini  = GamePanels__GetMiniArea();
        const SDL_Rect area  = button_infos[button].bounds;
        const int      scale = mini.w / MINI_WIDTH;
        return (SDL_Rect){mini.x + ((area.x - MINI_X) * scale), mini.y + ((area.y - MINI_Y) * scale), area.w * scale,
                          area.h * scale};
    }
    if (button == BUTTON_RUN && TouchManager_IsActive()) {
        return (SDL_Rect){238, 552, 62, 48};
    }
    if (button == BUTTON_MENU && TouchManager_IsActive()) {
        return (SDL_Rect){376, 548, 46, 52}; // More than its image, up to the belt
    }
    if (button == BUTTON_CLOSE_CHARACTER) {
        return CharacterPanel_GetCloseArea(panels->character_panel);
    }
    return button == BUTTON_CLOSE_SKILLS ? SkillPanel_GetCloseArea(panels->skill_panel, &panels->skills)
                                         : button_infos[button].bounds;
}

static enum PanelButton GamePanels__FindButton(const GamePanels *panels, int x, int y) {
    for (enum PanelButton i = 0; i < BUTTON_COUNT; i++) {
        const SDL_Rect area = GamePanels__GetButtonArea(panels, i);
        if (GamePanels__IsButtonVisible(panels, i) && GamePanels__Contains(&area, x, y)) {
            return i;
        }
    }
    return BUTTON_NONE;
}

static bool       GamePanels__IsOverPortrait(const GamePanels *panels, int x, int y);
static CardAction GamePanels__FindCardAction(const GamePanels *panels, int x, int y);

bool GamePanels_IsOver(const GamePanels *panels, int x, int y) {
    const SDL_Rect mini = GamePanels__GetMiniArea();
    return panels->choosing != BUTTON_NONE ||
           ((panels->identifier != NO_ITEM || panels->naming) && TouchManager_IsActive()) ||
           GamePanels__FindCardAction(panels, x, y) != CARD_ACTION_NONE || y >= SCREEN_HEIGHT - CONTROL_HEIGHT ||
           (y >= SCREEN_HEIGHT - CORNER_HEIGHT && (x < CORNER_WIDTH || x >= SCREEN_WIDTH - CORNER_WIDTH)) ||
           (panels->right != RIGHT_NONE && x >= INVENTORY_X) || (panels->left != LEFT_NONE && x < INVENTORY_X) ||
           (panels->mini_open && GamePanels__Contains(&mini, x, y)) || GamePanels__IsOverPortrait(panels, x, y);
}

bool GamePanels_IsMouseOver(const GamePanels *panels) {
    int x;
    int y;
    InputManager_GetMousePosition(&x, &y);
    return GamePanels_IsOver(panels, x, y);
}

int GamePanels_FindBelt(int x, int y) {
    const bool over = y >= BELT_Y && y < BELT_Y + BELT_SIZE && x >= BELT_X && x < BELT_X + (BELT_COLUMNS * BELT_PITCH);
    return over ? (x - BELT_X) / BELT_PITCH : -1;
}

static int GamePanels__FindWare(const GamePanels *panels, int x, int y);

bool GamePanels_IsHolding(const GamePanels *panels) { return Inventory_FindHeld(&panels->inventory) != NO_ITEM; }

int GamePanels_GetViewCenter(const GamePanels *panels) {
    if ((panels->left == LEFT_NONE) == (panels->right == RIGHT_NONE)) {
        return SCREEN_WIDTH / 2;
    }
    return panels->left == LEFT_NONE ? INVENTORY_X / 2 : (INVENTORY_X + SCREEN_WIDTH) / 2;
}

void GamePanels_OpenStash(GamePanels *panels) {
    panels->left  = LEFT_STASH;
    panels->right = RIGHT_INVENTORY;
}

const ItemKind *GamePanels_GetWeapon(const GamePanels *panels) { return GamePanels__GetWeapon(panels); }

bool GamePanels_KnowsWaypoint(const GamePanels *panels, int waypoint) {
    return waypoint >= 0 && (panels->hero.waypoints & (1ULL << waypoint)) != 0;
}

void GamePanels_OpenWaypoints(GamePanels *panels, int waypoint) {
    if (!GamePanels_KnowsWaypoint(panels, waypoint)) {
        panels->hero.waypoints |= 1ULL << waypoint;
        panels->changed         = true;
        GamePanels__ShowMessage(panels, "You found a waypoint");
    }
    WaypointPanel_Open(panels->waypoints, waypoint);
    panels->waypoint = waypoint;
    panels->left     = LEFT_WAYPOINTS;
}

void GamePanels_CloseWaypoints(GamePanels *panels) {
    if (panels->left == LEFT_WAYPOINTS) {
        panels->left = LEFT_NONE;
    }
}

int GamePanels_TakeWaypoint(GamePanels *panels) {
    const int result        = panels->chosen_waypoint;
    panels->chosen_waypoint = NO_WAYPOINT;
    return result;
}

void GamePanels_ShowMessage(GamePanels *panels, const char *text) { GamePanels__ShowMessage(panels, text); }

void GamePanels_Refuse(GamePanels *panels, Complaint complaint, const char *text) {
    GamePanels__Refuse(panels, complaint, text);
}

static ShopRates GamePanels__LoadRates(Trader trader) {
    size_t     size;
    uint8_t   *data  = FileManager_ReadFile(TABLE_TRADERS, &size);
    DataTable *table = DataTable_Parse((const char *)data, size);
    FAIL_IF_NULL(table);
    free(data);
    const int row    = DataTable_FindRowByText(table, "npc", trader_rows[trader]);
    ShopRates result = {DataTable_GetInt(table, row, "buy mult"), DataTable_GetInt(table, row, "sell mult"),
                        DataTable_GetInt(table, row, "max buy")};
    DataTable_Destroy(&table);
    // Nobody may get rich by selling and buying the same thing
    if (result.buy <= 0 || result.sell < result.buy || result.max_buy <= 0) {
        LOG_ERROR("No usable prices for '%s'", trader_rows[trader]);
        result = (ShopRates){512, 1024, 5000};
    }
    return result;
}

void GamePanels_OpenShop(GamePanels *panels, Trader trader) {
    Shop *shop = &panels->shops[trader];
    if (!panels->stocked[trader]) {
        panels->stocked[trader] = true;
        shop->rates             = GamePanels__LoadRates(trader);
        for (int i = 0; i < ItemTable_GetCount(panels->item_table); i++) {
            Shop_Stock(shop, trader, ItemTable_GetKind(panels->item_table, i), panels->hero.level, &panels->random);
        }
    }
    panels->trader   = trader;
    panels->gambling = false;
    panels->tab      = trader == TRADER_AKARA || trader == TRADER_LYSANDER || trader == TRADER_ALKOR ? SHOP_TAB_MISC
                                                                                                     : SHOP_TAB_WEAPONS;
    panels->left     = LEFT_SHOP;
    panels->right    = RIGHT_INVENTORY;
}

void GamePanels_OpenGamble(GamePanels *panels, Trader trader) {
    const int        level = panels->hero.level;
    const int        total = ItemTable_GetCount(panels->item_table);
    const ItemKind **kinds = calloc((size_t)total, sizeof(ItemKind *));
    FAIL_IF_NULL(kinds);
    int count = 0;
    GamePanels_OpenShop(panels, trader);
    panels->gamble   = (Shop){.rates = panels->shops[trader].rates};
    panels->gambling = true;
    for (int i = 0; i < total; i++) {
        const ItemKind *kind = ItemTable_GetKind(panels->item_table, i);
        if (!ItemMagic_IsPossible(kind) || !kind->spawnable || kind->socketable || ItemMagic_IsCharm(kind) ||
            kind->level > level + GAMBLE_AHEAD) {
            continue;
        }
        kinds[count++] = kind;
        if (ItemMagic_IsJewelry(kind)) { // There are always some of them
            Shop_Add(&panels->gamble, kind, 0, false);
        }
    }
    Shop_StockGamble(&panels->gamble, kinds, count, level, &panels->random);
    free(kinds);
}

static const Shop *GamePanels__GetShop(const GamePanels *panels) {
    return panels->gambling ? &panels->gamble : &panels->shops[panels->trader];
}

bool GamePanels_IsOpen(const GamePanels *panels) { return panels->left != LEFT_NONE || panels->right != RIGHT_NONE; }

bool GamePanels_IsTrading(const GamePanels *panels) { return panels->left == LEFT_SHOP; }

bool GamePanels_Close(GamePanels *panels) {
    if (panels->choosing != BUTTON_NONE) {
        panels->choosing = BUTTON_NONE;
        panels->slot     = NO_SLOT;
        return true;
    }
    if (!GamePanels_IsOpen(panels)) {
        return false;
    }
    panels->left  = LEFT_NONE;
    panels->right = RIGHT_NONE;
    GamePanels__Save(panels);
    return true;
}

// Closing the inventory also ends what needs it
static void GamePanels__ToggleRight(GamePanels *panels, enum RightPanel panel) {
    panels->right = panels->right == panel ? RIGHT_NONE : panel;
    if (panels->left >= LEFT_STASH && panels->right != RIGHT_INVENTORY) {
        panels->left = LEFT_NONE;
    }
    GamePanels__Save(panels);
}

static void GamePanels__ToggleLeft(GamePanels *panels, enum LeftPanel panel) {
    panels->left = panels->left == panel ? LEFT_NONE : panel;
    GamePanels__Save(panels);
}

static void GamePanels__SwapSets(GamePanels *panels) {
    Inventory_SwapSets(&panels->inventory);
    panels->hero.second_set = !panels->hero.second_set;
    panels->changed         = true;
}

static void GamePanels__AddAttribute(GamePanels *panels, HeroAttribute attribute) {
    HeroSave *hero = &panels->hero;
    if (attribute == HERO_ATTRIBUTE_COUNT || hero->attribute_points <= 0 ||
        hero->attributes[attribute] >= HERO_ATTRIBUTE_MAX) {
        return;
    }
    const HeroStats old = panels->stats;
    hero->attributes[attribute]++;
    hero->attribute_points--;
    GamePanels__UpdateStats(panels);
    panels->life    += panels->stats.life - old.life;
    panels->mana    += panels->stats.mana - old.mana;
    panels->changed  = true;
}

const Skills *GamePanels_GetSkills(const GamePanels *panels) { return &panels->skills; }

int GamePanels_GetChosenSkill(const GamePanels *panels, bool right) {
    return right ? panels->skills.right : panels->skills.left;
}

static bool GamePanels__HasShield(const GamePanels *panels) {
    for (int i = 0; i < panels->inventory.count; i++) {
        const InventoryItem *item = &panels->inventory.items[i];
        if (item->saved.place == ITEM_PLACE_EQUIPMENT && item->kind->component == BODY_PART_SHIELD) {
            return true;
        }
    }
    return false;
}

Complaint GamePanels_TakeComplaint(GamePanels *panels) {
    const Complaint result = panels->complaint;
    panels->complaint      = COMPLAINT_NONE;
    return result;
}

bool GamePanels_LacksMana(const GamePanels *panels, int index) {
    return !Skills_IsBorrowed(&panels->skills, index) &&
           panels->mana < Skills_GetMana(&panels->skills.infos[index], Skills_GetLevel(&panels->skills, index));
}

const char *GamePanels_GetSkillObstacle(const GamePanels *panels, int index) {
    const SkillInfo *info     = &panels->skills.infos[index];
    const char      *obstacle = Skills_GetWeaponObstacle(info, GamePanels__GetWeapon(panels));
    if (obstacle == NULL) {
        obstacle = Skills_GetShapeObstacle(&panels->skills, index);
    }
    if (obstacle != NULL) {
        return obstacle;
    }
    if ((info->id == SKILL_SMITE || info->id == SKILL_HOLY_SHIELD) && !GamePanels__HasShield(panels)) {
        return "This skill needs a shield";
    }
    if (panels->in_town && !info->in_town) {
        return "This skill cannot be used in the town";
    }
    if (Skills_IsBorrowed(&panels->skills, index)) {
        return panels->skills.charges[index] > 0 ? NULL : "There are no charges left";
    }
    if (GamePanels_LacksMana(panels, index)) {
        return "You do not have enough mana";
    }
    return info->delay > 0 && panels->skills.delay > 0 ? "" : NULL;
}

void GamePanels_PayForSkill(GamePanels *panels, int index) {
    const SkillInfo *info = &panels->skills.infos[index];
    for (int i = 0; Skills_IsBorrowed(&panels->skills, index) && i < panels->inventory.count; i++) {
        HeroItem *item = &panels->inventory.items[i].saved;
        if (panels->works[i] && item->charge_skill == info->id && item->charges > 0) {
            item->charges--;
            panels->changed = true;
            return;
        }
    }
    panels->mana = SDL_max(panels->mana - Skills_GetMana(info, Skills_GetLevel(&panels->skills, index)), 0);
    if (info->delay > 0) {
        panels->skills.delay = info->delay;
    }
}

void GamePanels_StartBuff(GamePanels *panels, int index) { Skills_StartBuff(&panels->skills, index); }

void GamePanels_SetAllies(GamePanels *panels, int skill, int count) { panels->skills.allies[skill] = count; }

void GamePanels_BuildUp(GamePanels *panels, int index) { Skills_BuildUp(&panels->skills, index); }

void GamePanels_ClearStored(GamePanels *panels) { Skills_ClearStored(&panels->skills); }

void GamePanels_EndShape(GamePanels *panels) { Skills_EndShape(&panels->skills); }

void GamePanels_SetGuard(GamePanels *panels, int percent) { panels->guard = percent; }

void GamePanels_Heal(GamePanels *panels, double life, double mana) {
    panels->life = SDL_min(panels->life + life, GamePanels_GetMaxLife(panels));
    panels->mana = SDL_min(panels->mana + mana, GamePanels__GetMaxMana(panels));
}

void GamePanels_HealPart(GamePanels *panels, int life, int mana) {
    GamePanels_Heal(panels, GamePanels_GetMaxLife(panels) * life / 100.0,
                    GamePanels__GetMaxMana(panels) * mana / 100.0);
}

void GamePanels_LoseLife(GamePanels *panels, double amount) {
    panels->life = SDL_max(panels->life - amount, SDL_min(panels->life, 1));
}

int GamePanels_GetQuest(const GamePanels *panels, QuestId quest) { return panels->hero.quests[quest]; }

const int *GamePanels_GetQuests(const GamePanels *panels) { return panels->hero.quests; }

void GamePanels_SetQuest(GamePanels *panels, QuestId quest, int stage) {
    HeroSave *hero = &panels->hero;
    if (stage == hero->quests[quest]) {
        return;
    }
    if ((quest == QUEST_DEN || quest == QUEST_RADAMENT) && stage == QUEST_STAGE_REWARDED) {
        hero->skill_points = SDL_min(hero->skill_points + 1, HERO_SKILL_POINT_MAX);
        GamePanels__ShowMessage(panels, "You got a skill point");
    }
    if (quest == QUEST_IZUAL && stage == QUEST_STAGE_REWARDED) {
        hero->skill_points = SDL_min(hero->skill_points + IZUAL_POINTS, HERO_SKILL_POINT_MAX);
        GamePanels__ShowMessage(panels, "You got two skill points");
    }
    if (quest == QUEST_TOME && stage == QUEST_STAGE_REWARDED) {
        hero->attribute_points = SDL_min(hero->attribute_points + TOME_POINTS, HERO_ATTRIBUTE_MAX);
        GamePanels__ShowMessage(panels, "You got five points for your attributes");
    }
    hero->quests[quest] = stage;
    panels->changed     = true;
    if (quest == QUEST_BIRD && stage == BIRD_QUEST_REWARDED) {
        GamePanels__UpdateStats(panels);
        panels->life += BIRD_QUEST_LIFE;
        GamePanels__ShowMessage(panels, "The Potion of Life makes you stronger for ever");
    }
    if (quest == QUEST_ICE && stage == ICE_QUEST_THANKED) {
        GamePanels__ShowMessage(panels, "The scroll of Malah raises all your resistances for ever");
    }
    GamePanels__Save(panels);
}

const HeroHireling *GamePanels_GetHireling(const GamePanels *panels) { return &panels->hero.hireling; }

const DataTable *GamePanels_GetHirelingTable(const GamePanels *panels) { return panels->hireling_table; }

const char *GamePanels_GetHirelingName(const HeroHireling *hireling) {
    char key[16];
    Hirelings_GetNameKey(hireling, key, sizeof(key));
    return GameText_Get(key, "Your companion");
}

bool GamePanels_Hire(GamePanels *panels, const HeroHireling *hireling, int price) {
    if (price > panels->hero.gold) {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE, "You do not have enough gold");
        return false;
    }
    // What somebody else has worn goes to the backpack if it is of no use now
    Inventory copy = panels->inventory;
    for (int i = copy.count - 1; i >= 0; i--) {
        InventoryItem item = copy.items[i];
        if (item.saved.place != ITEM_PLACE_HIRELING ||
            Inventory_IsForHireling(hireling->kind, item.kind, item.saved.x)) {
            continue;
        }
        Inventory_Remove(&copy, i);
        if (!Inventory_Carry(&copy, item.kind, &item.saved)) {
            GamePanels__Refuse(panels, COMPLAINT_CARRY, "Your backpack has no room for the things of the one before");
            return false;
        }
    }
    panels->inventory  = copy;
    panels->hero.gold -= price;
    if (price > 0) {
        GameSound_Play(&panels->coin_sound);
    }
    panels->hero.hireling      = *hireling;
    panels->hero.hireling.dead = false;
    panels->changed            = true;
    GamePanels__UpdatePortrait(panels);
    GamePanels__Save(panels);
    return true;
}

void GamePanels_LoseHireling(GamePanels *panels) {
    panels->hero.hireling.dead = true;
    panels->changed            = true;
    GamePanels__Save(panels);
}

bool GamePanels_TeachHireling(GamePanels *panels, int experience, int monster_level) {
    HeroHireling *hireling = &panels->hero.hireling;
    if (!GamePanels__HasHireling(panels)) {
        return false;
    }
    panels->changed = true;
    if (!Hirelings_AddExperience(panels->hireling_table, hireling,
                                 Combat_ScaleExperience(experience, hireling->level, monster_level),
                                 panels->hero.level)) {
        return false;
    }
    GameSound_Play(&panels->hireling_sound);
    return true;
}

void GamePanels_SetHirelingLife(GamePanels *panels, double part) { panels->hireling_life = part; }

void GamePanels_SetCairnOrder(GamePanels *panels, const int order[CAIRN_STONES]) {
    memcpy(panels->cairn_order, order, sizeof(panels->cairn_order));
}

int GamePanels_IdentifyAll(GamePanels *panels) {
    int result = 0;
    for (int i = 0; i < panels->inventory.count; i++) {
        HeroItem *item = &panels->inventory.items[i].saved;
        if (item->unidentified && item->place != ITEM_PLACE_STASH) {
            item->unidentified = false;
            panels->changed    = true;
            result++;
        }
    }
    return result;
}

void GamePanels_SetMonstersLeft(GamePanels *panels, int count) { panels->monsters_left = count; }

void GamePanels_ToggleRunning(GamePanels *panels) { panels->running = !panels->running; }

bool GamePanels_IsRunning(const GamePanels *panels) { return panels->running && !panels->stamina.tired; }

static int GamePanels__GetMaxStamina(const GamePanels *panels) {
    return panels->stats.stamina * (100 + GamePanels_GetBonuses(panels).stamina) / 100;
}

void GamePanels_UseStamina(GamePanels *panels, StaminaUse use, uint64_t delta) {
    Stamina_Update(&panels->stamina, GamePanels__GetMaxStamina(panels), panels->stats.run_drain, use,
                   (double)delta / 1000.0);
}

static Fighter GamePanels__GetFighter(const GamePanels *panels, bool thrown) {
    const HeroStats *stats     = &panels->stats;
    Fighter          result    = {.level = panels->hero.level,
                                  .attack_rating = (stats->attributes[HERO_ATTRIBUTE_DEXTERITY] * 5) - 35 + stats->attack_bonus,
                                  .defense = stats->attributes[HERO_ATTRIBUTE_DEXTERITY] / 4};
    const int        strength  = stats->attributes[HERO_ATTRIBUTE_STRENGTH];
    const int        dexterity = stats->attributes[HERO_ATTRIBUTE_DEXTERITY];
    AttributeDamage  added     = Combat_GetAttributeDamage(strength, 100, dexterity, 0);
    result.min_damage          = 1 + added.min; // With bare hands
    result.max_damage          = 2 + added.max;
    bool armed                 = false;
    bool shield                = false;
    for (int i = 0; i < panels->inventory.count; i++) {
        const InventoryItem *item = &panels->inventory.items[i];
        armed |= item->saved.place == ITEM_PLACE_EQUIPMENT && item->kind->quiver && item->saved.quantity > 0;
    }
    for (int i = 0; i < panels->inventory.count; i++) {
        const InventoryItem *item = &panels->inventory.items[i];
        if (!panels->works[i]) {
            continue;
        }
        const ItemKind form  = ItemMagic_GetForm(item->kind, &item->saved);
        result.defense      += PERCENT(
            form.defense, GamePanels__SumProperties(&item->saved, ITEM_STAT_DEFENSE_PERCENT, panels->hero.level));
        shield       |= item->kind->component == BODY_PART_SHIELD;
        result.block += item->kind->block;
        // A bow without arrows is no better than bare hands
        if (item->kind->weapon && (item->kind->ammunition[0] == '\0' || armed)) {
            added =
                Combat_GetAttributeDamage(strength, item->kind->strength_bonus, dexterity, item->kind->dexterity_bonus);
            const int percent = 100 + added.percent +
                                GamePanels__SumProperties(&item->saved, ITEM_STAT_DAMAGE_PERCENT, panels->hero.level);
            const int min     = thrown ? form.min_throw : form.min_damage;
            const int max     = thrown ? form.max_throw : form.max_damage;
            result.min_damage = (min * percent / 100) + added.min;
            result.max_damage = (max * percent / 100) + added.max;
        }
    }
    // Without a shield nothing is blocked
    result.block =
        shield ? SDL_min(result.block + stats->block + GamePanels_GetItemStat(panels, ITEM_STAT_BLOCK), BLOCK_MAX) : 0;
    result.defense         += GamePanels_GetItemStat(panels, ITEM_STAT_DEFENSE);
    result.melee_defense    = GamePanels_GetItemStat(panels, ITEM_STAT_MELEE_DEFENSE);
    result.missile_defense  = GamePanels_GetItemStat(panels, ITEM_STAT_MISSILE_DEFENSE);
    result.thorns =
        GamePanels_GetItemStat(panels, ITEM_STAT_THORNS) + GamePanels_GetItemStat(panels, ITEM_STAT_LIGHTNING_THORNS);
    result.attack_rating       += GamePanels_GetItemStat(panels, ITEM_STAT_ATTACK);
    result.min_damage          += GamePanels_GetItemStat(panels, ITEM_STAT_MIN_DAMAGE);
    result.max_damage          += GamePanels_GetItemStat(panels, ITEM_STAT_MAX_DAMAGE);
    result.max_damage           = SDL_max(result.max_damage, result.min_damage);
    const SkillBonuses bonuses  = GamePanels_GetBonuses(panels);
    result.attack_rating        = PERCENT(result.attack_rating, bonuses.attack);
    result.defense              = SDL_max(PERCENT(result.defense, bonuses.defense + panels->guard), 0);
    result.dodge                = bonuses.dodge;
    result.avoid                = bonuses.avoid;
    result.block                = shield ? SDL_min(result.block + bonuses.block, BLOCK_MAX) : 0;
    result.thorns              += bonuses.retaliation;
    result.thorns_percent       = bonuses.thorns;
    result.min_damage           = PERCENT(result.min_damage, bonuses.damage);
    result.max_damage           = PERCENT(result.max_damage, bonuses.damage);
    return result;
}

Fighter GamePanels_GetFighter(const GamePanels *panels) { return GamePanels__GetFighter(panels, false); }

const ItemKind *GamePanels_GetThrow(const GamePanels *panels, Hit *hit) {
    const int index = Inventory_FindThrown(&panels->inventory);
    if (index == NO_ITEM) {
        return NULL;
    }
    const ItemKind *kind = panels->inventory.items[index].kind;
    *hit                 = (Hit){.fighter  = GamePanels__GetFighter(panels, true),
                                 .critical = GamePanels_GetBonuses(panels).critical,
                                 .far      = true};
    if (kind->grenade) {
        // They never miss. Strong heroes throw them a bit harder, that is our own choice.
        const AttributeDamage added =
            Combat_GetAttributeDamage(panels->stats.attributes[HERO_ATTRIBUTE_STRENGTH], 100, 0, 0);
        hit->min[ELEMENT_PHYSICAL]     = kind->min_throw + added.min;
        hit->max[ELEMENT_PHYSICAL]     = kind->max_throw + added.max;
        hit->min[kind->throw_element] += kind->min_throw_element;
        hit->max[kind->throw_element] += kind->max_throw_element;
    } else {
        hit->weapon = true;
        GamePanels_AddItemDamage(panels, hit);
    }
    return kind;
}

static bool GamePanels__IsForCrossbows(const char *quiver_type) { return strcmp(quiver_type, "xboq") == 0; }

Shot GamePanels_GetShot(GamePanels *panels) {
    const ItemKind *launcher = Inventory_GetLauncher(&panels->inventory);
    if (Skills_GetShape(&panels->skills) != HERO_SHAPE_HUMAN) {
        return SHOT_NONE;
    }
    if (launcher == NULL) {
        return Inventory_FindThrown(&panels->inventory) == NO_ITEM ? SHOT_NONE : SHOT_THROW;
    }
    if (!Inventory_Reload(&panels->inventory)) {
        return SHOT_EMPTY;
    }
    return GamePanels__IsForCrossbows(launcher->ammunition) ? SHOT_BOLT : SHOT_ARROW;
}

Shot GamePanels_TakeShot(GamePanels *panels) {
    const Shot result = GamePanels_GetShot(panels);
    if (result == SHOT_THROW) {
        Inventory_Throw(&panels->inventory);
        GamePanels__UpdateStats(panels);
        panels->changed = true;
    } else if (result > SHOT_EMPTY) {
        Inventory_UseAmmunition(&panels->inventory);
        panels->changed = true;
        if (GamePanels_GetShot(panels) == SHOT_EMPTY) {
            GamePanels__ShowMessage(panels,
                                    result == SHOT_BOLT ? "That was your last bolt" : "That was your last arrow");
        }
    }
    return result;
}

static const char *GamePanels__GetQuiverHint(const ItemKind *kind) {
    if (!kind->quiver) {
        return "";
    }
    return GamePanels__IsForCrossbows(kind->type) ? ", for crossbows" : ", for bows";
}

void GamePanels_ExplainEmpty(GamePanels *panels) {
    const ItemKind *launcher = Inventory_GetLauncher(&panels->inventory);
    if (launcher == NULL) {
        return;
    }
    const bool crossbow = GamePanels__IsForCrossbows(launcher->ammunition);
    bool       wrong    = false; // The hero carries a quiver, but for the other kind of weapon
    for (int i = 0; i < panels->inventory.count; i++) {
        const InventoryItem *item = &panels->inventory.items[i];
        wrong |= item->kind->quiver && item->saved.place == ITEM_PLACE_BACKPACK && item->saved.quantity > 0 &&
                 strcmp(item->kind->type, launcher->ammunition) != 0;
    }
    if (crossbow) {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE,
                           wrong ? "A crossbow needs bolts, arrows are for bows" : "You have no bolts");
    } else {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE,
                           wrong ? "A bow needs arrows, bolts are for crossbows" : "You have no arrows");
    }
}

HeroLook GamePanels_GetLook(const GamePanels *panels) { return HeroLook_Create(&panels->inventory); }

void GamePanels_SetInTown(GamePanels *panels, bool in_town) { panels->in_town = in_town; }

void GamePanels_SetAct(GamePanels *panels, int act) { QuestPanel_ShowAct(panels->quests, act); }

bool GamePanels_TakePortal(GamePanels *panels) {
    const bool result   = panels->portal_used;
    panels->portal_used = false;
    return result;
}

// Things that are worn out do nothing until they are repaired
static void GamePanels__WearOut(GamePanels *panels, int index) {
    InventoryItem *item = &panels->inventory.items[index];
    const int      max  = ItemMagic_GetMaxDurability(item->kind, &item->saved);
    char           text[96];
    if (max == 0 || item->saved.wear >= max) {
        return;
    }
    item->saved.wear++;
    panels->changed = true;
    if (item->saved.wear == max) {
        snprintf(text, sizeof(text), "%s is broken", item->kind->name);
        GamePanels__ShowMessage(panels, text);
    } else if (max - item->saved.wear == WEAR_WARNING) {
        snprintf(text, sizeof(text), "%s will break soon", item->kind->name);
        GamePanels__ShowMessage(panels, text);
    }
}

void GamePanels_WearWeapon(GamePanels *panels) {
    for (int i = 0; i < panels->inventory.count; i++) {
        if (panels->works[i] && panels->inventory.items[i].kind->weapon &&
            Combat_Random(&panels->random, BLOW_WEAR) == 0) {
            GamePanels__WearOut(panels, i);
        }
    }
}

void GamePanels_WearArmor(GamePanels *panels) {
    int      index = NO_ITEM;
    uint32_t count = 0;
    for (int i = 0; i < panels->inventory.count; i++) {
        if (panels->works[i] && panels->inventory.items[i].kind->defense > 0 &&
            Combat_Random(&panels->random, ++count) == 0) {
            index = i;
        }
    }
    if (index != NO_ITEM && Combat_Random(&panels->random, ARMOR_WEAR) == 0) {
        GamePanels__WearOut(panels, index);
    }
}

// Of everything that is worn, with the second set
static int GamePanels__GetRepairCost(const GamePanels *panels) {
    int result = 0;
    for (int i = 0; i < panels->inventory.count; i++) {
        const InventoryItem *item = &panels->inventory.items[i];
        const int            max  = ItemMagic_GetMaxDurability(item->kind, &item->saved);
        if (max > 0 && item->saved.wear > 0 && !item->saved.ethereal &&
            (item->saved.place == ITEM_PLACE_EQUIPMENT || item->saved.place == ITEM_PLACE_SECOND_SET)) {
            result += SDL_max(item->kind->cost * SDL_min(item->saved.wear, max) / max / REPAIR_PART, 1);
        }
    }
    return result;
}

static void GamePanels__Repair(GamePanels *panels) {
    const int cost = GamePanels__GetRepairCost(panels);
    if (cost == 0) {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE, "Nothing has to be repaired");
        return;
    }
    if (cost > panels->hero.gold) {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE, "You do not have enough gold");
        return;
    }
    for (int i = 0; i < panels->inventory.count; i++) {
        HeroItem *item = &panels->inventory.items[i].saved;
        if ((item->place == ITEM_PLACE_EQUIPMENT || item->place == ITEM_PLACE_SECOND_SET) && !item->ethereal) {
            item->wear = 0;
        }
    }
    panels->hero.gold -= cost;
    GameSound_Play(&panels->repair_sound);
    panels->changed = true;
    GamePanels__ShowMessage(panels, "Everything is repaired");
}

static int GamePanels__GetResistance(const GamePanels *panels, ItemStat stat) {
    const SkillBonuses bonuses                  = GamePanels_GetBonuses(panels);
    const Element      element                  = stat == ITEM_STAT_FIRE_RESISTANCE        ? ELEMENT_FIRE
                                                  : stat == ITEM_STAT_COLD_RESISTANCE      ? ELEMENT_COLD
                                                  : stat == ITEM_STAT_LIGHTNING_RESISTANCE ? ELEMENT_LIGHTNING
                                                                                           : ELEMENT_POISON;
    const ItemStat     more                     = element == ELEMENT_FIRE        ? ITEM_STAT_MAX_FIRE_RESISTANCE
                                                  : element == ELEMENT_COLD      ? ITEM_STAT_MAX_COLD_RESISTANCE
                                                  : element == ELEMENT_LIGHTNING ? ITEM_STAT_MAX_LIGHTNING_RESISTANCE
                                                                                 : ITEM_STAT_MAX_POISON_RESISTANCE;
    static const int   losses[DIFFICULTY_COUNT] = {0, 35, 90}; // Our own numbers
    const int scroll = (GamePanels__CountRewards(panels, QUEST_ICE, ICE_QUEST_THANKED) * ICE_QUEST_RESISTANCE) -
                       losses[panels->hero.difficulty];
    const int max = RESISTANCE_MAX + GamePanels_GetItemStat(panels, more) +
                    GamePanels_GetItemStat(panels, ITEM_STAT_MAX_ALL_RESISTANCES);
    return SDL_min(GamePanels_GetItemStat(panels, stat) + GamePanels_GetItemStat(panels, ITEM_STAT_ALL_RESISTANCES) +
                       bonuses.resistances[element] + scroll,
                   SDL_min(max, RESISTANCE_LIMIT));
}

int GamePanels_ReduceBlow(const GamePanels *panels, int damage) {
    const int part = SDL_min(GamePanels_GetItemStat(panels, ITEM_STAT_DAMAGE_REDUCTION_PERCENT), RESISTANCE_MAX);
    return SDL_max((damage * (100 - part) / 100) - GamePanels_GetItemStat(panels, ITEM_STAT_DAMAGE_REDUCTION), 0);
}

int GamePanels_ReduceFire(GamePanels *panels, int damage) {
    const int reduced = SDL_max(damage - GamePanels_GetItemStat(panels, ITEM_STAT_MAGIC_REDUCTION), 0);
    const int rest    = (reduced * (100 - GamePanels__GetResistance(panels, ITEM_STAT_FIRE_RESISTANCE)) + 99) / 100;
    const int part    = SDL_min(GamePanels_GetItemStat(panels, ITEM_STAT_ABSORB_FIRE_PERCENT), ABSORB_MAX);
    const int taken   = SDL_min((rest * part / 100) + GamePanels_GetItemStat(panels, ITEM_STAT_ABSORB_FIRE), rest);
    if (taken > 0 && !GamePanels_IsDead(panels)) { // It heals instead
        GamePanels_Heal(panels, taken, 0);
    }
    return rest - taken;
}

void GamePanels_AddItemDamage(const GamePanels *panels, Hit *hit) {
    static const int stats[][3] = {
        {ELEMENT_FIRE,      ITEM_STAT_MIN_FIRE,      ITEM_STAT_MAX_FIRE     },
        {ELEMENT_COLD,      ITEM_STAT_MIN_COLD,      ITEM_STAT_MAX_COLD     },
        {ELEMENT_LIGHTNING, ITEM_STAT_MIN_LIGHTNING, ITEM_STAT_MAX_LIGHTNING}
    };
    for (size_t i = 0; i < SDL_arraysize(stats); i++) {
        const int min          = GamePanels_GetItemStat(panels, (ItemStat)stats[i][1]);
        hit->min[stats[i][0]] += min;
        hit->max[stats[i][0]] += SDL_max(GamePanels_GetItemStat(panels, (ItemStat)stats[i][2]), min);
    }
    const SkillBonuses bonuses = GamePanels_GetBonuses(panels);
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        hit->min[i] += bonuses.min_extra[i];
        hit->max[i] += bonuses.max_extra[i];
    }
    hit->pierce           = bonuses.pierce;
    hit->undead_damage    = GamePanels_GetItemStat(panels, ITEM_STAT_UNDEAD_DAMAGE);
    hit->undead_attack    = GamePanels_GetItemStat(panels, ITEM_STAT_UNDEAD_ATTACK);
    hit->demon_damage     = GamePanels_GetItemStat(panels, ITEM_STAT_DEMON_DAMAGE);
    hit->demon_attack     = GamePanels_GetItemStat(panels, ITEM_STAT_DEMON_ATTACK);
    hit->crush            = GamePanels_GetItemStat(panels, ITEM_STAT_CRUSHING_BLOW);
    hit->wounds           = GamePanels_GetItemStat(panels, ITEM_STAT_OPEN_WOUNDS);
    hit->scare            = GamePanels_GetItemStat(panels, ITEM_STAT_SCARES) * 100 / 128;
    hit->blind            = GamePanels_GetItemStat(panels, ITEM_STAT_BLINDS) > 0 ? BLIND_CHANCE : 0;
    hit->freeze           = GamePanels_GetItemStat(panels, ITEM_STAT_FREEZES) > 0 ? FREEZE_CHANCE : 0;
    hit->defense_cut      = GamePanels_GetItemStat(panels, ITEM_STAT_DEFENSE_CUT);
    hit->ignores_defense |= GamePanels_GetItemStat(panels, ITEM_STAT_IGNORE_DEFENSE) > 0;
    if (GamePanels_GetItemStat(panels, ITEM_STAT_SLOWS) > 0) {
        hit->chill = SDL_max(hit->chill, SLOW_TIME);
    }
    for (int i = 0; i < panels->inventory.count; i++) {
        if (panels->works[i]) {
            ItemMagic_AddPoison(&panels->inventory.items[i].saved, &hit->min[ELEMENT_POISON], &hit->max[ELEMENT_POISON],
                                &hit->poison_time);
        }
    }
    ItemMagic_AddPoison(&panels->set_bonus, &hit->min[ELEMENT_POISON], &hit->max[ELEMENT_POISON], &hit->poison_time);
    if (GamePanels_GetItemStat(panels, ITEM_STAT_KNOCKBACK) > 0) {
        hit->push = SDL_max(hit->push, 1);
    }
    hit->chill = SDL_max(hit->chill, GamePanels_GetItemStat(panels, ITEM_STAT_COLD_TIME) * 1000 / TICKS_PER_SECOND);
}

void GamePanels_Steal(GamePanels *panels, double damage, const Hit *hit) {
    const SkillBonuses bonuses = GamePanels_GetBonuses(panels);
    const int life = GamePanels_GetItemStat(panels, ITEM_STAT_LIFE_STEAL) + bonuses.life_steal + hit->life_steal;
    const int mana = GamePanels_GetItemStat(panels, ITEM_STAT_MANA_STEAL) + bonuses.mana_steal + hit->mana_steal;
    GamePanels_Heal(panels, damage * life / 100, damage * mana / 100);
}

bool GamePanels_TakeMap(GamePanels *panels) {
    const bool result = panels->map_used;
    panels->map_used  = false;
    return result;
}

bool GamePanels_TakeGameMenu(GamePanels *panels) {
    const bool result      = panels->game_menu_used;
    panels->game_menu_used = false;
    return result;
}

void GamePanels_TakeDamage(GamePanels *panels, int damage) {
    panels->mana = SDL_min(panels->mana + (damage * GamePanels_GetItemStat(panels, ITEM_STAT_DAMAGE_TO_MANA) / 100.0),
                           GamePanels__GetMaxMana(panels));
    const SkillBonuses bonuses = GamePanels_GetBonuses(panels);
    double             rest    = Skills_Absorb(&panels->skills, damage);
    if (bonuses.mana_shield > 0 && bonuses.mana_price > 0) {
        const double taken  = SDL_min(rest * bonuses.mana_shield / 100, panels->mana * 100 / bonuses.mana_price);
        panels->mana       -= taken * bonuses.mana_price / 100;
        rest               -= taken;
    }
    panels->life = SDL_max(panels->life - rest, 0);
    if (GamePanels_IsDead(panels)) {
        panels->life    = 0;
        panels->healing = 0;
    }
}

// Less than one point of life would be shown as zero
int GamePanels_GetHeroLevel(const GamePanels *panels) { return panels->hero.level; }

bool GamePanels_IsDead(const GamePanels *panels) { return panels->life < 1; }

void GamePanels_Revive(GamePanels *panels) {
    Stamina_Fill(&panels->stamina, GamePanels__GetMaxStamina(panels));
    panels->life         = GamePanels_GetMaxLife(panels);
    panels->mana         = GamePanels__GetMaxMana(panels);
    panels->healing      = 0;
    panels->mana_healing = 0;
}

void GamePanels_RaiseLevel(GamePanels *panels) {
    HeroSave *hero = &panels->hero;
    if (hero->level >= HERO_LEVEL_MAX) {
        return;
    }
    hero->experience = HeroTable_GetNextLevel(panels->hero_table, hero->hero_class, hero->level);
    GamePanels_AddExperience(panels, 0, hero->level);
}

void GamePanels_AddExperience(GamePanels *panels, int experience, int monster_level) {
    HeroSave *hero    = &panels->hero;
    hero->experience += Combat_ScaleExperience(experience, hero->level, monster_level);
    panels->mana =
        SDL_min(panels->mana + GamePanels_GetItemStat(panels, ITEM_STAT_MANA_PER_KILL), GamePanels__GetMaxMana(panels));
    panels->changed = true;
    const int old   = hero->level;
    while (hero->experience >= HeroTable_GetNextLevel(panels->hero_table, hero->hero_class, hero->level)) {
        hero->level++;
    }
    if (hero->level != old) {
        char text[64];
        GamePanels__UpdateStats(panels);
        GamePanels_Revive(panels);
        hero->skill_points = SDL_min(hero->skill_points + hero->level - old, HERO_SKILL_POINT_MAX);
        hero->attribute_points =
            SDL_min(hero->attribute_points + ((hero->level - old) * HERO_LEVEL_POINTS), HERO_ATTRIBUTE_MAX);
        snprintf(text, sizeof(text), "Welcome to level %d!", hero->level);
        GamePanels__ShowMessage(panels, text);
        GameSound_Play(&panels->level_sound);
        GamePanels__Save(panels);
    }
}

const ItemTable *GamePanels_GetItemTable(const GamePanels *panels) { return panels->item_table; }

static bool GamePanels__Take(GamePanels *panels, const ItemKind *kind, const HeroItem *found, bool hold) {
    if (Inventory_AddToBook(&panels->inventory, kind)) {
        panels->changed = true;
        return true;
    }
    HeroItem item = *found;
    snprintf(item.code, sizeof(item.code), "%s", kind->code);
    // Unknown items need room in the file, too
    if (panels->inventory.count + panels->unknown_count >= HERO_ITEMS_MAX ||
        (!Inventory_Carry(&panels->inventory, kind, &item) &&
         !(hold && Inventory_Hold(&panels->inventory, kind, &item)))) {
        return false;
    }
    panels->changed = true;
    return true;
}

bool GamePanels_PickUp(GamePanels *panels, const ItemKind *kind, const HeroItem *found) {
    const bool result = GamePanels__Take(panels, kind, found, false);
    if (!result) {
        GamePanels__ShowMessage(panels, "There is no room for it");
    }
    return result;
}

bool GamePanels_TakeLoot(GamePanels *panels, const ItemKind *kind, const HeroItem *found) {
    return GamePanels__Take(panels, kind, found, panels->right == RIGHT_INVENTORY);
}

int GamePanels_AddGold(GamePanels *panels, int amount) {
    const int room  = SDL_max((panels->hero.level * HERO_GOLD_PER_LEVEL) - panels->hero.gold, 0);
    const int taken = SDL_min(amount, room);
    if (taken < amount) {
        GamePanels__Refuse(panels, COMPLAINT_CARRY, "You cannot carry more gold");
    }
    panels->hero.gold += taken;
    if (taken > 0) {
        GameSound_Play(&panels->coin_sound);
    }
    panels->changed |= taken > 0;
    return taken;
}

const ItemKind *GamePanels_TakeHeld(GamePanels *panels, HeroItem *item) {
    const int held = Inventory_FindHeld(&panels->inventory);
    if (held == NO_ITEM) {
        return NULL;
    }
    const ItemKind *result = panels->inventory.items[held].kind;
    if (strcmp(result->code, CUBE_CODE) == 0) { // What is in there would be lost
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE, "You should keep the cube");
        return NULL;
    }
    *item = panels->inventory.items[held].saved;
    Inventory_Remove(&panels->inventory, held);
    panels->changed = true;
    return result;
}

// Our own choice. Traders do not pay for what they cannot see.
static int GamePanels__GetOffer(const GamePanels *panels, const InventoryItem *item) {
    static const int factors[ITEM_QUALITY_COUNT] = {1, 3, 6, 8, 10};
    const Shop      *shop                        = &panels->shops[panels->trader];
    const int        factor                      = item->saved.unidentified ? 1 : factors[item->saved.quality];
    const int        offer                       = Shop_GetOffer(shop, item->kind, item->saved.quantity) * factor;
    return SDL_min(item->saved.grade >= ITEM_GRADE_LOW ? SDL_max(offer / 2, 1) : offer, shop->rates.max_buy);
}

// Returns the index of the ware at a position on the screen or NO_WARE
static int GamePanels__FindWare(const GamePanels *panels, int x, int y) {
    if (!GamePanels_IsTrading(panels) || x < SHOP_GRID_X || y < SHOP_GRID_Y) {
        return NO_WARE;
    }
    return Shop_FindAt(GamePanels__GetShop(panels), panels->tab, (x - SHOP_GRID_X) / CELL_SIZE,
                       (y - SHOP_GRID_Y) / CELL_SIZE);
}

static void GamePanels__Buy(GamePanels *panels, int index) {
    Shop          *shop  = panels->gambling ? &panels->gamble : &panels->shops[panels->trader];
    const ShopWare ware  = shop->wares[index];
    const int      price = Shop_GetPrice(shop, ware.kind, ware.quantity);
    HeroItem       item  = {.quantity = ware.quantity};
    if (price > panels->hero.gold) {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE, "You do not have enough gold");
        return;
    }
    if (panels->gambling) {
        const int spread = (int)Combat_Random(&panels->random, GAMBLE_SPREAD) - (GAMBLE_SPREAD / 2);
        ItemMagic_Enchant(&panels->magic, ware.kind, SDL_max(panels->hero.level + spread, 1),
                          Shop_RollGamble(&panels->random), &panels->random, &item);
        item.unidentified = false;
    }
    if (GamePanels_PickUp(panels, ware.kind, &item)) {
        panels->hero.gold -= price;
        GameSound_Play(&panels->coin_sound);
        Shop_Remove(shop, index);
    }
}

static bool GamePanels__IsCube(const ItemKind *kind) { return strcmp(kind->code, CUBE_CODE) == 0; }

static void GamePanels__Sell(GamePanels *panels, int index) {
    if (index == NO_ITEM) {
        return;
    }
    Shop               *shop = &panels->shops[panels->trader];
    const InventoryItem item = panels->inventory.items[index];
    if (GamePanels__IsCube(item.kind)) {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE, "Nobody wants to buy the cube");
        return;
    }
    const int offer = GamePanels__GetOffer(panels, &item);
    if (offer > (panels->hero.level * HERO_GOLD_PER_LEVEL) - panels->hero.gold) {
        GamePanels__Refuse(panels, COMPLAINT_CARRY, "You cannot carry more gold");
        return;
    }
    char text[96];
    snprintf(text, sizeof(text), "%s sold for %d gold", item.kind->name, offer);
    GamePanels__ShowMessage(panels, text);
    panels->hero.gold += offer;
    GameSound_Play(&panels->coin_sound);
    panels->changed = true;
    Inventory_Remove(&panels->inventory, index);
    // It can be bought back, unless the trader has no room for it. Shops cannot hold magic items yet.
    if (item.saved.quality == ITEM_QUALITY_NORMAL && item.saved.grade == ITEM_GRADE_NORMAL && !item.saved.ethereal) {
        Shop_Add(shop, item.kind, item.saved.quantity, false);
    }
}

// Returns false if the mouse is not over the shop
static bool GamePanels__ClickShop(GamePanels *panels, int x, int y) {
    const SDL_Rect tabs = {SHOP_TAB_X, PANEL_Y, SHOP_TAB_COUNT * SHOP_TAB_WIDTH, SHOP_TAB_HEIGHT};
    const SDL_Rect grid = {SHOP_GRID_X, SHOP_GRID_Y, SHOP_COLUMNS * CELL_SIZE, SHOP_ROWS * CELL_SIZE};
    if (!GamePanels_IsTrading(panels)) {
        return false;
    }
    if (GamePanels__Contains(&tabs, x, y)) {
        panels->tab = (ShopTab)((x - SHOP_TAB_X) / SHOP_TAB_WIDTH);
        return true;
    }
    if (!GamePanels__Contains(&grid, x, y)) {
        return false;
    }
    const int held = Inventory_FindHeld(&panels->inventory);
    const int ware = GamePanels__FindWare(panels, x, y);
    if (held != NO_ITEM && TouchManager_IsActive()) {
        panels->card = (Card){
            CARD_SALE, {x, y}
        };
    } else if (held != NO_ITEM) {
        GamePanels__Sell(panels, held);
    } else if (ware != NO_WARE) {
        GamePanels__Buy(panels, ware);
    }
    return true;
}

static bool GamePanels__CanWear(GamePanels *panels, int index) {
    if (panels->inventory.items[index].saved.unidentified) {
        GamePanels__Refuse(panels, COMPLAINT_USE, "Identify it with a scroll first");
        return false;
    }
    if (!GamePanels__IsAllowed(panels, index)) {
        GamePanels__Refuse(panels, COMPLAINT_USE, "You cannot use this yet");
        return false;
    }
    return true;
}

static bool GamePanels__FitsSocket(const GamePanels *panels, int held, int index) {
    if (index == NO_ITEM || !panels->inventory.items[held].kind->socketable) {
        return false;
    }
    HeroItem copy = panels->inventory.items[index].saved;
    return ItemMagic_Insert(&panels->magic, panels->inventory.items[index].kind, &copy,
                            panels->inventory.items[held].kind, &panels->inventory.items[held].saved);
}

// Returns false if the item in the hand does not belong into a socket of the other one
static bool GamePanels__FillSocket(GamePanels *panels, int held, int index) {
    if (index == NO_ITEM || !panels->inventory.items[held].kind->socketable) {
        return false;
    }
    InventoryItem       *item = &panels->inventory.items[index];
    const InventoryItem *gem  = &panels->inventory.items[held];
    if (!ItemMagic_Insert(&panels->magic, item->kind, &item->saved, gem->kind, &gem->saved)) {
        return false;
    }
    if (item->saved.quality == ITEM_QUALITY_NORMAL && item->saved.title[0] != '\0') {
        GamePanels__ShowMessage(panels, item->saved.title); // A runeword
    }
    Inventory_Remove(&panels->inventory, held);
    panels->changed = true;
    return true;
}

static void GamePanels__Equip(GamePanels *panels, int index) {
    if (!GamePanels__CanWear(panels, index)) {
        return;
    }
    const ItemKind *kind     = panels->inventory.items[index].kind;
    const ItemKind *launcher = Inventory_GetLauncher(&panels->inventory);
    if (kind->quiver && launcher != NULL && strcmp(kind->type, launcher->ammunition) != 0) {
        // It would only take the bow out of the hands
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE,
                           GamePanels__IsForCrossbows(kind->type) ? "Bolts are for crossbows" : "Arrows are for bows");
        return;
    }
    if (Inventory_Equip(&panels->inventory, index)) {
        panels->changed = true;
    } else {
        GamePanels__Refuse(panels, COMPLAINT_CARRY, "There is no room for what you wear now");
    }
}

// Books hold several scrolls and stay when they are empty
static void GamePanels__OpenPortal(GamePanels *panels, int index, bool book) {
    HeroItem *item = &panels->inventory.items[index].saved;
    if (panels->in_town) {
        GamePanels__Refuse(panels, COMPLAINT_TOWN, "You are already in the town");
        return;
    }
    if (book && item->quantity <= 0) {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE, "The book is empty");
        return;
    }
    if (book) {
        item->quantity--;
    } else {
        Inventory_Remove(&panels->inventory, index);
    }
    panels->portal_used = true;
    panels->changed     = true;
    GameSound_Play(&panels->scroll_sound);
}

// Returns why an item is of no use now, or NULL
static const char *GamePanels__GetObstacle(const ItemKind *kind) {
    if (strcmp(kind->type, "key") == 0) {
        return "There is nothing to unlock";
    }
    return kind->socketable ? "Put it into an item with an empty socket" : NULL;
}

// Potions for stamina, against poison and cold can be drunk like all others
// TODO: Poison and cold do not exist yet
static bool GamePanels__IsOtherPotion(const ItemKind *kind) {
    return strcmp(kind->type, "spot") == 0 || strcmp(kind->type, "apot") == 0 || strcmp(kind->type, "wpot") == 0;
}

static bool GamePanels__IsIdentifier(const ItemKind *kind) {
    return strcmp(kind->code, "isc") == 0 || strcmp(kind->code, "ibk") == 0;
}

// The next click chooses the item
static void GamePanels__StartIdentifying(GamePanels *panels, int index) {
    const InventoryItem *identifier = &panels->inventory.items[index];
    bool                 useful     = false;
    for (int i = 0; i < panels->inventory.count; i++) {
        useful |= panels->inventory.items[i].saved.unidentified;
    }
    if (!useful) {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE, "There is nothing to identify");
    } else if (strcmp(identifier->kind->code, "ibk") == 0 && identifier->saved.quantity <= 0) {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE, "The book is empty");
    } else {
        panels->identifier = index;
        panels->naming     = false;
        panels->right      = RIGHT_INVENTORY;
        GamePanels__ShowMessage(panels,
                                TouchManager_IsActive() ? "Touch the item to identify" : "Click the item to identify");
    }
}

static void GamePanels__Identify(GamePanels *panels, int index) {
    const int identifier = panels->identifier;
    panels->identifier   = NO_ITEM;
    if (index == NO_ITEM || !panels->inventory.items[index].saved.unidentified) {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE, "There is nothing to identify");
        return;
    }
    panels->inventory.items[index].saved.unidentified = false;
    GamePanels__ShowMessage(panels, panels->inventory.items[index].saved.title);
    GameSound_Play(&panels->scroll_sound);
    if (strcmp(panels->inventory.items[identifier].kind->code, "ibk") == 0) {
        panels->inventory.items[identifier].saved.quantity--;
    } else {
        Inventory_Remove(&panels->inventory, identifier);
    }
    panels->changed = true;
}

typedef struct Potion {
    const char *code;
    int         life;
    int         mana;
    int         percent; // Of both, given at once
} Potion;

// The table of items does not say how much the potions give. Returns NULL for everything else.
static const Potion *GamePanels__FindPotion(const ItemKind *kind) {
    static const Potion potions[] = {
        {"hp1", 30,  0,   0  },
        {"hp2", 60,  0,   0  },
        {"hp3", 100, 0,   0  },
        {"hp4", 180, 0,   0  },
        {"hp5", 320, 0,   0  },
        {"mp1", 0,   20,  0  },
        {"mp2", 0,   40,  0  },
        {"mp3", 0,   80,  0  },
        {"mp4", 0,   150, 0  },
        {"mp5", 0,   250, 0  },
        {"rvs", 0,   0,   35 },
        {"rvl", 0,   0,   100}
    };
    for (size_t i = 0; i < SDL_arraysize(potions); i++) {
        if (strcmp(kind->code, potions[i].code) == 0) {
            return &potions[i];
        }
    }
    return NULL;
}

static void GamePanels__UseItem(GamePanels *panels, int index) {
    if (index == NO_ITEM || GamePanels_IsDead(panels)) {
        return;
    }
    const ItemKind *kind = panels->inventory.items[index].kind;
    if (kind->slots != 0) {
        GamePanels__Equip(panels, index);
        return;
    }
    if (strcmp(kind->code, "tsc") == 0 || strcmp(kind->code, "tbk") == 0) {
        GamePanels__OpenPortal(panels, index, strcmp(kind->code, "tbk") == 0);
        return;
    }
    if (GamePanels__IsIdentifier(kind)) {
        GamePanels__StartIdentifying(panels, index);
        return;
    }
    if (GamePanels__IsCube(kind)) {
        panels->left  = LEFT_CUBE;
        panels->right = RIGHT_INVENTORY;
        return;
    }
    const char *obstacle = GamePanels__GetObstacle(kind);
    if (obstacle != NULL) {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE, obstacle);
        return;
    }
    const Potion *potion = GamePanels__FindPotion(kind);
    if (potion != NULL) {
        const int max_life = GamePanels_GetMaxLife(panels);
        const int max_mana = GamePanels__GetMaxMana(panels);
        GameSound_Play(&panels->drink_sound);
        panels->healing      += potion->life;
        panels->mana_healing += potion->mana;
        panels->life          = SDL_min(panels->life + (max_life * potion->percent / 100.0), max_life);
        panels->mana          = SDL_min(panels->mana + (max_mana * potion->percent / 100.0), max_mana);
        panels->changed       = true;
        Inventory_Remove(&panels->inventory, index);
        return;
    }
    if (GamePanels__IsOtherPotion(kind)) {
        GameSound_Play(&panels->drink_sound);
        if (strcmp(kind->type, "spot") == 0) {
            Stamina_Drink(&panels->stamina, GamePanels__GetMaxStamina(panels));
        }
        panels->changed = true;
        Inventory_Remove(&panels->inventory, index);
        return;
    }
    char text[96];
    snprintf(text, sizeof(text), "%s cannot be used", kind->name);
    GamePanels__ShowMessage(panels, text);
}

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

static SDL_Rect GamePanels__GetSlot(const GamePanels *panels, int slot) {
    SDL_Rect result = panels->slots[slot];
    if (panels->hero.second_set && (slot == EQUIPMENT_SLOT_RIGHT_ARM || slot == EQUIPMENT_SLOT_LEFT_ARM)) {
        result.x += SECOND_SET_X;
        result.y += SECOND_SET_Y;
    }
    return result;
}

static bool GamePanels__FindSpot(const GamePanels *panels, int x, int y, ItemSpot *spot) {
    const int       index = Inventory_FindHeld(&panels->inventory);
    const ItemKind *held  = index == NO_ITEM ? NULL : panels->inventory.items[index].kind;
    if (panels->right == RIGHT_INVENTORY) {
        for (int i = 0; i < EQUIPMENT_SLOT_COUNT; i++) {
            const SDL_Rect area = GamePanels__GetSlot(panels, i);
            if (GamePanels__Contains(&area, x, y)) {
                *spot = (ItemSpot){ITEM_PLACE_EQUIPMENT, i, 0};
                return true;
            }
        }
        for (int i = 0; panels->left == LEFT_HIRELING && i < EQUIPMENT_SLOT_COUNT; i++) {
            if (GamePanels__Contains(&panels->hireling_slots[i], x, y)) {
                *spot = (ItemSpot){ITEM_PLACE_HIRELING, i, 0};
                return true;
            }
        }
        spot->place = ITEM_PLACE_BACKPACK;
        if (GamePanels__FindCell(held, panels->backpack, BACKPACK_COLUMNS, BACKPACK_ROWS, x, y, spot)) {
            return true;
        }
    }
    spot->place = ITEM_PLACE_STASH;
    if (panels->left == LEFT_STASH &&
        GamePanels__FindCell(held, panels->stash, STASH_COLUMNS, STASH_ROWS, x, y, spot)) {
        return true;
    }
    spot->place = ITEM_PLACE_CUBE;
    if (panels->left == LEFT_CUBE &&
        GamePanels__FindCell(held, panels->cube_grid, CUBE_COLUMNS, CUBE_ROWS, x, y, spot)) {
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
        return GamePanels__GetSlot(panels, spot->x);
    case ITEM_PLACE_HIRELING:
        return panels->hireling_slots[spot->x];
    case ITEM_PLACE_BELT:
        return (SDL_Rect){BELT_X + (spot->x * BELT_PITCH), BELT_Y, BELT_SIZE, BELT_SIZE};
    default: {
        const SDL_Point grid = spot->place == ITEM_PLACE_STASH  ? panels->stash
                               : spot->place == ITEM_PLACE_CUBE ? panels->cube_grid
                                                                : panels->backpack;
        return (SDL_Rect){grid.x + (spot->x * CELL_SIZE), grid.y + (spot->y * CELL_SIZE), width * CELL_SIZE,
                          height * CELL_SIZE};
    }
    }
}

// TODO: The men have voices of their own
static void GamePanels__SayAsHireling(const GamePanels *panels, const GameSound *sound) {
    if (Hirelings_GetOrigin(panels->hero.hireling.kind) == HIRELING_ORIGIN_ROGUES) {
        GameSound_Play(sound);
    }
}

static void GamePanels__GiveItem(GamePanels *panels, int held, int slot) {
    static const char *const wanted[] = {[HIRELING_ORIGIN_ROGUES] = "Rogues only use bows, armor and helmets there",
                                         [HIRELING_ORIGIN_GUARDS] = "Guards only use spears, armor and helmets there",
                                         [HIRELING_ORIGIN_WOLVES] = "Iron Wolves use a sword and a shield there",
                                         [HIRELING_ORIGIN_BARBARIANS] = "Barbarians use swords for one hand there"};
    const bool               usable   = GamePanels__CanHirelingUse(panels, &panels->inventory.items[held]);
    if (usable && Inventory_PutDown(&panels->inventory, ITEM_PLACE_HIRELING, slot, 0)) {
        panels->changed = true;
        GamePanels__SayAsHireling(panels, &panels->thanks_sound);
        return;
    }
    if (panels->inventory.items[held].saved.unidentified) {
        GamePanels__Refuse(panels, COMPLAINT_USE, "Identify it with a scroll first");
        return;
    }
    GamePanels__ShowMessage(panels, usable ? wanted[Hirelings_GetOrigin(panels->hero.hireling.kind)]
                                           : "Your companion cannot use this yet");
    GamePanels__SayAsHireling(panels, &panels->refusal_sound);
}

static SDL_Rect GamePanels__GetPortrait(const GamePanels *panels) {
    int width;
    int height;
    Sprite_GetFrameSize(panels->portrait, 0, &width, &height);
    return (SDL_Rect){ALLIES_X, ALLIES_Y + LIFE_BAR_HEIGHT + 1, width, height};
}

// The picture is hidden behind the panels on the left
static bool GamePanels__IsOverPortrait(const GamePanels *panels, int x, int y) {
    const SDL_Rect area = GamePanels__GetPortrait(panels);
    return GamePanels__HasHireling(panels) && panels->left == LEFT_NONE && GamePanels__Contains(&area, x, y);
}

static void GamePanels__ToggleHireling(GamePanels *panels) {
    if (!GamePanels__HasHireling(panels)) {
        GamePanels__ShowMessage(panels, "Nobody follows you. Ask Kashya or Warriv");
        return;
    }
    GamePanels__ToggleLeft(panels, LEFT_HIRELING);
    panels->right = panels->left == LEFT_HIRELING ? RIGHT_INVENTORY : panels->right;
}

// A potion in the hand goes to the hireling
static void GamePanels__HealHireling(GamePanels *panels) {
    const int     held   = Inventory_FindHeld(&panels->inventory);
    const Potion *potion = held == NO_ITEM ? NULL : GamePanels__FindPotion(panels->inventory.items[held].kind);
    if (potion == NULL || (potion->life == 0 && potion->percent == 0)) {
        GamePanels__ShowMessage(panels, held == NO_ITEM ? "Right click: her things" : "Only healing potions help her");
        return;
    }
    if (panels->hireling_life >= 1) {
        GamePanels__ShowMessage(panels, "She is not hurt");
        return;
    }
    GameSound_Play(&panels->drink_sound);
    panels->hireling_healing += potion->life + (GamePanels_GetHirelingSummon(panels).life * potion->percent / 100.0);
    panels->changed           = true;
    Inventory_Remove(&panels->inventory, held);
}

int GamePanels_GetNamePrice(const GamePanels *panels) { return NAME_PRICE + (panels->hero.level * NAME_PRICE_GAIN); }

// Somebody waits for the hero to choose an item
static void GamePanels__StartService(GamePanels *panels) {
    panels->naming     = true;
    panels->imbuing    = false;
    panels->drilling   = false;
    panels->engraving  = false;
    panels->identifier = NO_ITEM;
    panels->right      = RIGHT_INVENTORY;
}

void GamePanels_StartNaming(GamePanels *panels) {
    if (panels->hero.gold < GamePanels_GetNamePrice(panels)) {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE, "You do not have enough gold");
        return;
    }
    GamePanels__StartService(panels);
    GamePanels__ShowMessage(panels, TouchManager_IsActive() ? "Touch the item that gets your name"
                                                            : "Click the item that gets your name");
}

void GamePanels_StartImbuing(GamePanels *panels) {
    GamePanels__StartService(panels);
    panels->imbuing = true;
    GamePanels__ShowMessage(panels, TouchManager_IsActive() ? "Touch a plain item without sockets"
                                                            : "Click a plain item without sockets");
}

void GamePanels_StartDrilling(GamePanels *panels) {
    GamePanels__StartService(panels);
    panels->drilling = true;
    GamePanels__ShowMessage(panels, TouchManager_IsActive() ? "Touch an item without sockets"
                                                            : "Click an item without sockets");
}

void GamePanels_StartEngraving(GamePanels *panels) {
    GamePanels__StartService(panels);
    panels->engraving = true;
    GamePanels__ShowMessage(panels, TouchManager_IsActive() ? "Touch the item that gets your name"
                                                            : "Click the item that gets your name");
}

static void GamePanels__DrillItem(GamePanels *panels, int index) {
    InventoryItem *item = index == NO_ITEM ? NULL : &panels->inventory.items[index];
    panels->naming      = false;
    if (item == NULL || !ItemMagic_DrillSockets(item->kind, &panels->random, &item->saved)) {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE, "Larzuk cannot add sockets to this");
        return;
    }
    GameSound_Play(&panels->repair_sound);
    GamePanels__ShowMessage(panels, "Larzuk has added sockets");
    GamePanels_SetQuest(panels, QUEST_SIEGE, QUEST_STAGE_REWARDED);
}

static void GamePanels__ImbueItem(GamePanels *panels, int index) {
    InventoryItem *item = index == NO_ITEM ? NULL : &panels->inventory.items[index];
    panels->naming      = false;
    if (item == NULL || (!item->kind->weapon && item->kind->defense <= 0) || !ItemMagic_IsPossible(item->kind) ||
        item->saved.quality != ITEM_QUALITY_NORMAL || item->saved.socket_count > 0) {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE,
                           "Charsi can only improve a plain weapon or armor without sockets");
        return;
    }
    HeroItem *saved = &item->saved;
    if (!ItemMagic_Improve(&panels->magic, item->kind, panels->hero.level + IMBUE_LEVELS, ITEM_QUALITY_RARE,
                           &panels->random, saved)) {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE, "Charsi cannot improve this. Bring her something else");
        return;
    }
    saved->unidentified = false;
    GameSound_Play(&panels->repair_sound);
    GamePanels__ShowMessage(panels, saved->title);
    GamePanels_SetQuest(panels, QUEST_TOOLS, QUEST_STAGE_REWARDED);
}

static void GamePanels__NameItem(GamePanels *panels, int index) {
    if (panels->imbuing) {
        GamePanels__ImbueItem(panels, index);
        return;
    }
    if (panels->drilling) {
        GamePanels__DrillItem(panels, index);
        return;
    }
    InventoryItem *item = index == NO_ITEM ? NULL : &panels->inventory.items[index];
    panels->naming      = false;
    if (item == NULL || item->saved.unidentified || item->saved.maker[0] != '\0' ||
        (!item->kind->weapon && item->kind->defense <= 0)) {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE, "This cannot get a name");
        return;
    }
    const int price = panels->engraving ? 0 : GamePanels_GetNamePrice(panels);
    if (panels->hero.gold < price) { // It may be in the stash by now
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE, "You do not have enough gold");
        return;
    }
    char text[ITEM_TITLE_MAX_LENGTH + HERO_NAME_MAX_LENGTH + 8];
    snprintf(item->saved.maker, sizeof(item->saved.maker), "%s", panels->hero.name);
    ItemMagic_DescribeName(&panels->magic, item->kind, &item->saved, text, sizeof(text));
    panels->hero.gold -= price;
    GameSound_Play(&panels->coin_sound);
    panels->changed = true;
    GamePanels__ShowMessage(panels, text);
    if (panels->engraving) {
        GamePanels_SetQuest(panels, QUEST_BETRAYAL, QUEST_STAGE_REWARDED);
    }
}

static void GamePanels__ClickItem(GamePanels *panels, int x, int y) {
    ItemSpot   spot;
    const bool found = GamePanels__FindSpot(panels, x, y, &spot);
    const int  index = found ? Inventory_FindAt(&panels->inventory, spot.place, spot.x, spot.y) : NO_ITEM;
    const int  held  = Inventory_FindHeld(&panels->inventory);
    if (panels->identifier != NO_ITEM) {
        GamePanels__Identify(panels, index);
    } else if (panels->naming) {
        GamePanels__NameItem(panels, index);
    } else if (!found) {
        return;
    } else if (held == NO_ITEM) {
        panels->changed |= Inventory_PickUp(&panels->inventory, index);
    } else if (TouchManager_IsActive() && GamePanels__FitsSocket(panels, held, index)) {
        panels->card = (Card){
            CARD_SOCKET, {x, y}
        };
    } else if (GamePanels__FillSocket(panels, held, index)) {
        return;
    } else if (spot.place == ITEM_PLACE_HIRELING) {
        GamePanels__GiveItem(panels, held, spot.x);
    } else if (spot.place != ITEM_PLACE_EQUIPMENT || GamePanels__CanWear(panels, held)) {
        panels->changed |= Inventory_PutDown(&panels->inventory, spot.place, spot.x, spot.y);
    }
}

// Returns the item that the card is about, or NO_ITEM
static int GamePanels__FindCardItem(const GamePanels *panels) {
    ItemSpot spot;
    return GamePanels__FindSpot(panels, panels->card.place.x, panels->card.place.y, &spot)
               ? Inventory_FindAt(&panels->inventory, spot.place, spot.x, spot.y)
               : NO_ITEM;
}

// Lists what can be done now. Returns the number of actions, zero if there is no card.
static int GamePanels__ListCard(const GamePanels *panels, CardAction actions[CARD_BUTTONS]) {
    const bool held  = GamePanels_IsHolding(panels);
    int        count = 0;
    switch (panels->card.kind) {
    case CARD_ITEM: {
        const int index = held ? NO_ITEM : GamePanels__FindCardItem(panels);
        if (index == NO_ITEM) {
            break;
        }
        const InventoryItem *item  = &panels->inventory.items[index];
        const ItemPlace      place = item->saved.place;
        const bool           worn  = place == ITEM_PLACE_EQUIPMENT || place == ITEM_PLACE_HIRELING;
        const bool           used =
            item->kind->beltable || GamePanels__IsIdentifier(item->kind) || GamePanels__IsCube(item->kind);
        if (worn) {
            actions[count++] = CARD_ACTION_TAKE_OFF;
        } else if (item->kind->slots != 0 || used) {
            actions[count++] = CARD_ACTION_USE;
        }
        if ((panels->left == LEFT_STASH || (panels->left == LEFT_CUBE && !GamePanels__IsCube(item->kind))) && !worn) {
            actions[count++] = CARD_ACTION_STORE;
        }
        if (GamePanels_IsTrading(panels) && place == ITEM_PLACE_BACKPACK) {
            actions[count++] = CARD_ACTION_SELL;
        }
        if (!GamePanels__IsCube(item->kind)) {
            actions[count++] = CARD_ACTION_DROP;
        }
        break;
    }
    case CARD_WARE:
        if (!held && GamePanels__FindWare(panels, panels->card.place.x, panels->card.place.y) != NO_WARE) {
            actions[count++] = CARD_ACTION_BUY;
            actions[count++] = CARD_ACTION_CLOSE;
        }
        break;
    case CARD_SALE:
        if (held && GamePanels_IsTrading(panels)) {
            actions[count++] = CARD_ACTION_SELL;
            actions[count++] = CARD_ACTION_CLOSE;
        }
        break;
    case CARD_SOCKET:
        if (held && GamePanels__FindCardItem(panels) != NO_ITEM) {
            actions[count++] = CARD_ACTION_INSERT;
            actions[count++] = CARD_ACTION_CLOSE;
        }
        break;
    default:
        break;
    }
    return count;
}

static SDL_Rect GamePanels__GetCardArea(int position, int count) {
    return (SDL_Rect){(SCREEN_WIDTH / 2) - (count * CARD_WIDTH / 2) + (position * CARD_WIDTH) + 2, CARD_Y,
                      CARD_WIDTH - 4, CARD_HEIGHT};
}

static CardAction GamePanels__FindCardAction(const GamePanels *panels, int x, int y) {
    CardAction actions[CARD_BUTTONS];
    const int  count = GamePanels__ListCard(panels, actions);
    for (int i = 0; i < count; i++) {
        const SDL_Rect area = GamePanels__GetCardArea(i, count);
        if (GamePanels__Contains(&area, x, y)) {
            return actions[i];
        }
    }
    return CARD_ACTION_NONE;
}

// Puts an item, or the one in the hand, into the first place with enough room. Returns false if there is none.
static bool GamePanels__MoveTo(GamePanels *panels, int index, ItemPlace place) {
    const bool stash   = place == ITEM_PLACE_STASH;
    const bool cube    = place == ITEM_PLACE_CUBE;
    const int  columns = stash ? STASH_COLUMNS : (cube ? CUBE_COLUMNS : BACKPACK_COLUMNS);
    const int  rows    = stash ? STASH_ROWS : (cube ? CUBE_ROWS : BACKPACK_ROWS);
    Inventory  start   = panels->inventory;
    if (Inventory_FindHeld(&start) == NO_ITEM && !Inventory_PickUp(&start, index)) {
        return false;
    }
    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < columns; x++) {
            Inventory copy = start;
            if (Inventory_PutDown(&copy, place, x, y) && Inventory_FindHeld(&copy) == NO_ITEM) {
                panels->inventory = copy;
                panels->changed   = true;
                return true;
            }
        }
    }
    GamePanels__Refuse(panels, COMPLAINT_CARRY,
                       stash  ? "There is no room in the stash"
                       : cube ? "There is no room in the cube"
                              : "There is no room in the backpack");
    return false;
}

// Replaces what is in the cube with what comes out of it
static void GamePanels__OpenCowPortal(GamePanels *panels) {
    if (panels->cow_refusal != NULL) {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE, panels->cow_refusal);
        return;
    }
    for (int i = panels->inventory.count - 1; i >= 0; i--) {
        if (panels->inventory.items[i].saved.place == ITEM_PLACE_CUBE) {
            Inventory_Remove(&panels->inventory, i);
        }
    }
    panels->identifier = NO_ITEM;
    panels->cow_portal = true;
    panels->changed    = true;
    GameSound_Play(&panels->cube_sound);
    GamePanels__Save(panels);
}

void GamePanels_SetCowRefusal(GamePanels *panels, const char *text) { panels->cow_refusal = text; }

bool GamePanels_TakeCowPortal(GamePanels *panels) {
    const bool result  = panels->cow_portal;
    panels->cow_portal = false;
    return result;
}

static void GamePanels__Transmute(GamePanels *panels) {
    const InventoryItem *items[CUBE_ITEMS_MAX];
    int                  count = 0;
    for (int i = 0; i < panels->inventory.count && count < CUBE_ITEMS_MAX; i++) {
        if (panels->inventory.items[i].saved.place == ITEM_PLACE_CUBE) {
            items[count++] = &panels->inventory.items[i];
        }
    }
    const int recipe = Cube_Find(panels->cube, items, count);
    if (Cube_IsPortal(panels->cube, recipe)) {
        GamePanels__OpenCowPortal(panels);
        return;
    }
    const ItemKind *kind =
        recipe == NO_RECIPE ? NULL
                            : ItemTable_Find(panels->item_table, Cube_GetProduct(panels->cube, recipe, items, count));
    if (kind == NULL) {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE, count == 0 ? "The cube is empty" : "Nothing happens");
        return;
    }
    Inventory copy    = panels->inventory;
    HeroItem  product = Cube_Make(panels->cube, recipe, &panels->magic, kind, panels->hero.level, &panels->random);
    for (int i = copy.count - 1; i >= 0; i--) {
        if (copy.items[i].saved.place == ITEM_PLACE_CUBE) {
            Inventory_Remove(&copy, i);
        }
    }
    product.place = ITEM_PLACE_CUBE;
    if (!Inventory_Add(&copy, kind, &product)) {
        GamePanels__Refuse(panels, COMPLAINT_CARRY, "There is no room for what would come out");
        return;
    }
    char text[96];
    snprintf(text, sizeof(text), "You made: %s", product.title[0] != '\0' ? product.title : kind->name);
    GamePanels__ShowMessage(panels, text);
    GameSound_Play(&panels->cube_sound);
    panels->inventory  = copy;
    panels->identifier = NO_ITEM; // The scroll may have another place in the list now
    panels->changed    = true;
    GamePanels__Save(panels);
}

// Everybody who has found the cube gets one, as soon as there is room for it
static void GamePanels__GiveCube(GamePanels *panels) {
    const ItemKind *kind = ItemTable_Find(panels->item_table, CUBE_CODE);
    if ((panels->hero.quests[QUEST_STAFF] & STAFF_QUEST_CUBE) == 0 || kind == NULL) {
        return;
    }
    for (int i = 0; i < panels->inventory.count; i++) {
        if (GamePanels__IsCube(panels->inventory.items[i].kind)) {
            return;
        }
    }
    HeroItem cube = {.place = ITEM_PLACE_BACKPACK};
    snprintf(cube.code, sizeof(cube.code), "%s", CUBE_CODE);
    const bool given = panels->inventory.count + panels->unknown_count < HERO_ITEMS_MAX &&
                       Inventory_Carry(&panels->inventory, kind, &cube);
    if (given) {
        GamePanels__ShowMessage(panels, "The Horadric Cube is in your backpack. Use it to open it");
        panels->changed = true;
    } else if (!panels->cube_missing) {
        GamePanels__ShowMessage(panels, "Make room in your backpack for the Horadric Cube");
    }
    panels->cube_missing = !given;
}

static void GamePanels__UseCard(GamePanels *panels, CardAction action) {
    const Card card  = panels->card;
    const int  held  = Inventory_FindHeld(&panels->inventory);
    const int  index = held == NO_ITEM ? GamePanels__FindCardItem(panels) : held;
    panels->card     = (Card){0};
    switch (action) {
    case CARD_ACTION_USE:
        GamePanels__UseItem(panels, index);
        break;
    case CARD_ACTION_TAKE_OFF:
        GamePanels__MoveTo(panels, index, ITEM_PLACE_BACKPACK);
        break;
    case CARD_ACTION_STORE:
        GamePanels__MoveTo(panels, index,
                           panels->inventory.items[index].saved.place != ITEM_PLACE_BACKPACK ? ITEM_PLACE_BACKPACK
                           : panels->left == LEFT_CUBE                                       ? ITEM_PLACE_CUBE
                                                                                             : ITEM_PLACE_STASH);
        break;
    case CARD_ACTION_SELL:
        GamePanels__Sell(panels, index);
        break;
    case CARD_ACTION_DROP:
        panels->dropping = Inventory_PickUp(&panels->inventory, index);
        break;
    case CARD_ACTION_BUY:
        GamePanels__Buy(panels, GamePanels__FindWare(panels, card.place.x, card.place.y));
        break;
    case CARD_ACTION_INSERT: {
        ItemSpot spot;
        if (GamePanels__FindSpot(panels, card.place.x, card.place.y, &spot)) {
            GamePanels__FillSocket(panels, held, Inventory_FindAt(&panels->inventory, spot.place, spot.x, spot.y));
        }
        break;
    }
    default:
        if (held != NO_ITEM) { // Nothing happens to it
            GamePanels__MoveTo(panels, held, ITEM_PLACE_BACKPACK);
        }
        break;
    }
}

const ItemKind *GamePanels_TakeDropped(GamePanels *panels, HeroItem *item) {
    const bool dropping = panels->dropping;
    panels->dropping    = false;
    return dropping ? GamePanels_TakeHeld(panels, item) : NULL;
}

TouchPlace GamePanels_GetTouchPlace(const GamePanels *panels, int x, int y) {
    ItemSpot spot;
    if (panels->choosing != BUTTON_NONE || panels->identifier != NO_ITEM || panels->naming ||
        GamePanels__FindCardAction(panels, x, y) != CARD_ACTION_NONE) {
        return TOUCH_PLACE_MENU;
    }
    if (GamePanels_IsHolding(panels)) {
        return TOUCH_PLACE_HAND;
    }
    if (GamePanels__FindWare(panels, x, y) != NO_WARE) {
        return TOUCH_PLACE_WARE;
    }
    if (GamePanels_FindBelt(x, y) >= 0) {
        return TOUCH_PLACE_BELT;
    }
    return GamePanels__FindSpot(panels, x, y, &spot) &&
                   Inventory_FindAt(&panels->inventory, spot.place, spot.x, spot.y) != NO_ITEM
               ? TOUCH_PLACE_ITEM
               : TOUCH_PLACE_MENU;
}

// Items are used with the right mouse button, those in the belt also with the number keys. It also buys, but never
// sells: for that the item has to be carried to the trader.
static void GamePanels__UpdateUse(GamePanels *panels, int x, int y) {
    bool     right_down;
    ItemSpot spot;
    InputManager_GetMouseButtons(NULL, NULL, &right_down);
    if (right_down && !panels->right_was_down && TouchManager_IsActive() && GamePanels_FindBelt(x, y) < 0) {
        const bool ware = GamePanels__FindWare(panels, x, y) != NO_WARE;
        panels->card    = (Card){
            ware ? CARD_WARE : CARD_ITEM, {x, y}
        };
    } else if (right_down && !panels->right_was_down && (panels->identifier != NO_ITEM || panels->naming)) {
        panels->identifier = NO_ITEM; // Changed the mind
        panels->naming     = false;
    } else if (right_down && !panels->right_was_down && GamePanels__IsOverPortrait(panels, x, y)) {
        GamePanels__ToggleHireling(panels);
    } else if (right_down && !panels->right_was_down && Inventory_FindHeld(&panels->inventory) == NO_ITEM &&
               GamePanels__FindWare(panels, x, y) != NO_WARE) {
        GamePanels__Buy(panels, GamePanels__FindWare(panels, x, y));
    } else if (right_down && !panels->right_was_down && Inventory_FindHeld(&panels->inventory) == NO_ITEM &&
               GamePanels__FindSpot(panels, x, y, &spot) && spot.place != ITEM_PLACE_EQUIPMENT &&
               spot.place != ITEM_PLACE_HIRELING) {
        GamePanels__UseItem(panels, Inventory_FindAt(&panels->inventory, spot.place, spot.x, spot.y));
    }
    panels->right_was_down = right_down;
    for (int i = 0; i < BELT_COLUMNS; i++) {
        const bool down = InputManager_IsKeyPressed((SDL_Scancode)(SDL_SCANCODE_1 + i));
        if (down && !panels->belt_was_down[i]) {
            panels->identifier = NO_ITEM; // Items may move now
            panels->naming     = false;
            GamePanels__UseItem(panels, Inventory_FindAt(&panels->inventory, ITEM_PLACE_BELT, i, 0));
        }
        panels->belt_was_down[i] = down;
    }
}

static int GamePanels__GetStashRoom(const GamePanels *panels) {
    return HERO_STASH_GOLD + (panels->hero.level * HERO_STASH_GOLD_GAIN);
}

// Into the stash, or out of it for amounts below zero. What does not fit stays where it is.
static void GamePanels__MoveGold(GamePanels *panels, int amount) {
    HeroSave *hero = &panels->hero;
    const int room = SDL_max(GamePanels__GetStashRoom(panels) - hero->stash_gold, 0);
    const int free = SDL_max((hero->level * HERO_GOLD_PER_LEVEL) - hero->gold, 0);
    const int real = SDL_clamp(amount, -SDL_min(free, hero->stash_gold), SDL_min(room, hero->gold));
    if (real != amount) {
        GamePanels__Refuse(panels, COMPLAINT_CARRY,
                           amount > 0 ? "The stash cannot hold more gold" : "You cannot carry more gold");
    }
    hero->gold       -= real;
    hero->stash_gold += real;
    panels->changed  |= real != 0;
    if (real != 0) {
        GameSound_Play(&panels->coin_sound);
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
        GamePanels__ToggleRight(panels, RIGHT_INVENTORY);
        break;
    case BUTTON_MINI_QUESTS:
        GamePanels__ToggleLeft(panels, LEFT_QUESTS);
        break;
    case BUTTON_NEW_SKILLS:
    case BUTTON_MINI_SKILLS:
        GamePanels__ToggleRight(panels, RIGHT_SKILLS);
        break;
    case BUTTON_NEW_STATS:
    case BUTTON_MINI_CHARACTER:
        GamePanels__ToggleLeft(panels, LEFT_CHARACTER);
        break;
    case BUTTON_REPAIR:
        GamePanels__Repair(panels);
        break;
    case BUTTON_TRANSMUTE:
        GamePanels__Transmute(panels);
        break;
    case BUTTON_PUT_GOLD:
        GamePanels__MoveGold(panels, panels->hero.gold);
        break;
    case BUTTON_TAKE_GOLD:
        GamePanels__MoveGold(panels, -panels->hero.stash_gold);
        break;
    case BUTTON_FIRST_SET:
    case BUTTON_FIRST_SHIELD:
    case BUTTON_SECOND_SET:
    case BUTTON_SECOND_SHIELD:
        if (panels->hero.second_set != (button == BUTTON_SECOND_SET || button == BUTTON_SECOND_SHIELD)) {
            GamePanels__SwapSets(panels);
        }
        break;
    case BUTTON_MINI_MAP:
        panels->map_used = true;
        break;
    case BUTTON_MINI_OPTIONS:
        panels->game_menu_used = true;
        break;
    case BUTTON_LEFT_SKILL:
    case BUTTON_RIGHT_SKILL:
        if (button == BUTTON_RIGHT_SKILL && TouchManager_IsActive()) {
            GamePanels_ChooseSlot(panels, 0);
            break;
        }
        panels->choosing = button;
        panels->slot     = NO_SLOT;
        break;
    case BUTTON_CLOSE_INVENTORY:
        GamePanels__ToggleRight(panels, RIGHT_INVENTORY);
        break;
    case BUTTON_CLOSE_SKILLS:
        GamePanels__ToggleRight(panels, RIGHT_SKILLS);
        break;
    default: // The buttons of the panels on the left
        GamePanels__ToggleLeft(panels, panels->left);
        break;
    }
}

// Lists the skills for a mouse button, the normal attack comes first. Returns their number.
static int GamePanels__ListChoices(const GamePanels *panels, int choices[SKILL_SLOT_COUNT + 1]) {
    int count = 0;
    for (int i = NO_SKILL; i < Skills_GetTotal(&panels->skills); i++) {
        if (Skills_CanSelect(&panels->skills, i, panels->choosing == BUTTON_RIGHT_SKILL)) {
            choices[count++] = i;
        }
    }
    return count;
}

// The choices are in rows above the button, from the side of the screen to the middle
static SDL_Rect GamePanels__GetChoiceArea(const GamePanels *panels, int position) {
    const int column = position % CHOICE_COLUMNS;
    const int left   = button_infos[panels->choosing].bounds.x;
    return (SDL_Rect){panels->choosing == BUTTON_RIGHT_SKILL ? left - (column * SKILL_ICON_SIZE)
                                                             : left + (column * SKILL_ICON_SIZE),
                      CHOICE_Y - (position / CHOICE_COLUMNS * SKILL_ICON_SIZE), SKILL_ICON_SIZE, SKILL_ICON_SIZE};
}

// Returns false if there is no choice below the mouse
static bool GamePanels__FindChoice(const GamePanels *panels, int x, int y, int *index, SDL_Rect *area) {
    int choices[SKILL_SLOT_COUNT + 1];
    if (panels->choosing == BUTTON_NONE) {
        return false;
    }
    const int count = GamePanels__ListChoices(panels, choices);
    for (int i = 0; i < count; i++) {
        *area  = GamePanels__GetChoiceArea(panels, i);
        *index = choices[i];
        if (GamePanels__Contains(area, x, y)) {
            return true;
        }
    }
    return false;
}

// Every skill has only one key
static void GamePanels__SetHotkey(GamePanels *panels, int key, int index) {
    int *hotkeys = panels->skills.hotkeys;
    for (int i = 0; i < HERO_HOTKEY_COUNT; i++) {
        hotkeys[i] = hotkeys[i] == index ? NO_SKILL : hotkeys[i];
    }
    hotkeys[key]    = index;
    panels->changed = true;
}

int GamePanels_GetSlotSkill(const GamePanels *panels, int slot) {
    const int index = panels->skills.hotkeys[slot];
    return index != NO_SKILL && Skills_CanSelect(&panels->skills, index, true) ? index : NO_SKILL;
}

void GamePanels_ChooseSlot(GamePanels *panels, int slot) {
    char text[64];
    snprintf(text, sizeof(text), "Choose the skill for button %d", slot + 1);
    GamePanels__ShowMessage(panels, text);
    panels->choosing = BUTTON_RIGHT_SKILL;
    panels->slot     = slot;
}

// New skills are ready at once if there is a button for them
static void GamePanels__FillSlots(GamePanels *panels) {
    for (int i = 0; i < Skills_GetTotal(&panels->skills); i++) {
        bool used = false;
        int  slot = NO_SLOT;
        for (int k = 0; k < HERO_HOTKEY_COUNT; k++) {
            used |= panels->skills.hotkeys[k] == i;
        }
        for (int k = TOUCH_SLOTS - 1; k >= 0; k--) {
            slot = panels->skills.hotkeys[k] == NO_SKILL ? k : slot;
        }
        if (!used && slot != NO_SLOT && Skills_CanSelect(&panels->skills, i, true)) {
            GamePanels__SetHotkey(panels, slot, i);
        }
    }
}

static void GamePanels__ChooseSkill(GamePanels *panels, int index, bool right) {
    if (right) {
        panels->skills.right = index;
    } else {
        panels->skills.left = index;
    }
    panels->changed = true;
}

// A function key is given to the skill below the mouse while one is chosen. Otherwise it selects its skill.
static void GamePanels__UpdateHotkeys(GamePanels *panels, int x, int y) {
    Skills *skills = &panels->skills;
    for (int i = 0; i < HERO_HOTKEY_COUNT; i++) {
        const bool down = InputManager_IsKeyPressed((SDL_Scancode)(SDL_SCANCODE_F1 + i));
        const bool hit  = down && !panels->hotkeys_were_down[i];
        int        index;
        SDL_Rect   area;
        panels->hotkeys_were_down[i] = down;
        if (!hit) {
            continue;
        }
        if (panels->choosing == BUTTON_NONE) {
            if (skills->hotkeys[i] != NO_SKILL && Skills_CanSelect(skills, skills->hotkeys[i], true)) {
                GamePanels__ChooseSkill(panels, skills->hotkeys[i], true);
            }
        } else if (GamePanels__FindChoice(panels, x, y, &index, &area) && index != NO_SKILL) {
            GamePanels__SetHotkey(panels, i, index);
        }
    }
}

static void GamePanels__UpdateLife(GamePanels *panels, double seconds) {
    const SkillBonuses bonuses  = GamePanels_GetBonuses(panels);
    const int          max_life = GamePanels_GetMaxLife(panels);
    const int          max_mana = GamePanels__GetMaxMana(panels);
    if (GamePanels_IsDead(panels)) {
        return;
    }
    const double healed  = SDL_min(panels->healing, HEALING_SPEED * seconds);
    const double drunk   = SDL_min(panels->mana_healing, MANA_SPEED * seconds);
    const double regain  = max_mana / MANA_TIME * (100 + bonuses.mana_recovery) / 100 * seconds;
    panels->life         = SDL_min(panels->life + healed + (bonuses.life_recovery * seconds), max_life);
    panels->mana         = SDL_min(panels->mana + drunk + regain, max_mana);
    panels->healing      = panels->life < max_life ? panels->healing - healed : 0;
    panels->mana_healing = panels->mana < max_mana ? panels->mana_healing - drunk : 0;
}

// Some things repair themselves, and some quivers fill up again
static void GamePanels__UpdateSelfRepair(GamePanels *panels, uint32_t delta) {
    static const ItemStat stats[2]  = {ITEM_STAT_REPAIRS, ITEM_STAT_REPLENISHES};
    panels->repair_time            += delta;
    if (panels->repair_time < 1000) {
        return;
    }
    panels->repair_time -= 1000;
    for (int i = 0; i < panels->inventory.count; i++) {
        InventoryItem *item = &panels->inventory.items[i];
        for (int k = 0; k < 2 && item->saved.place == ITEM_PLACE_EQUIPMENT; k++) {
            const int speed = GamePanels__GetProperty(&item->saved, stats[k]);
            const int max   = item->kind->max_stack;
            if (speed <= 0 || Combat_Random(&panels->random, SDL_max(SELF_REPAIR_TIME / 1000 / speed, 1)) != 0) {
                continue;
            }
            if (k == 0 && item->saved.wear > 0) {
                item->saved.wear--;
                panels->changed = true;
            } else if (k == 1 && item->saved.quantity > 0 && item->saved.quantity < max) {
                item->saved.quantity++;
                panels->changed = true;
            }
        }
    }
}

int GamePanels_RollCast(GamePanels *panels, ItemStat stat, int *level) {
    for (int i = 0; i < panels->inventory.count; i++) {
        const HeroItem *item = &panels->inventory.items[i].saved;
        for (int k = 0; panels->works[i] && k < item->property_count; k++) {
            const ItemProperty *property = &item->properties[k];
            if (property->stat == stat &&
                Combat_Random(&panels->random, 100) < (uint32_t)(property->value / ITEM_CAST_CHANCE)) {
                *level = SDL_max(property->value % ITEM_CAST_CHANCE, 1);
                return property->param;
            }
        }
    }
    return 0;
}

const DataTable *GamePanels_GetSkillTable(const GamePanels *panels) { return panels->skill_table; }

void GamePanels_UpdateTime(GamePanels *panels, uint64_t delta) {
    // Nobody can read while the game loads something
    panels->message_time -= SDL_min(panels->message_time, SDL_min(delta, MESSAGE_STEP));
    GamePanels__UpdateStats(panels);
    Skills_Update(&panels->skills, (int)SDL_min(delta, 1000));
    GamePanels__UpdateSelfRepair(panels, (uint32_t)SDL_min(delta, 1000));
    if (TouchManager_IsActive()) {
        GamePanels__FillSlots(panels);
    }
    GamePanels__UpdateLife(panels, (double)delta / 1000.0);
}

void GamePanels_Update(GamePanels *panels, uint64_t delta) {
    int  x;
    int  y;
    bool mouse_down;
    InputManager_GetMousePosition(&x, &y);
    InputManager_GetMouseButtons(&mouse_down, NULL, NULL);

    GamePanels_UpdateTime(panels, delta);
    GamePanels__GiveCube(panels);
    if (mouse_down && !panels->mouse_was_down && panels->card.kind != CARD_NONE) {
        const CardAction action = GamePanels__FindCardAction(panels, x, y);
        if (action != CARD_ACTION_NONE) {
            GamePanels__UseCard(panels, action);
            panels->mouse_was_down = true; // Not meant for what is below
        }
        panels->card = (Card){0};
    }
    GamePanels__UpdateUse(panels, x, y);
    GamePanels__UpdateHotkeys(panels, x, y);

    const bool key_down = InputManager_IsKeyPressed(SDL_SCANCODE_I) || InputManager_IsKeyPressed(SDL_SCANCODE_B);
    if (key_down && !panels->key_was_down) {
        GamePanels__ToggleRight(panels, RIGHT_INVENTORY);
    }
    panels->key_was_down = key_down;

    const bool quest_key_down = InputManager_IsKeyPressed(SDL_SCANCODE_Q);
    if (quest_key_down && !panels->quest_key_was_down) {
        GamePanels__ToggleLeft(panels, LEFT_QUESTS);
    }
    panels->quest_key_was_down = quest_key_down;

    const bool skill_key_down = InputManager_IsKeyPressed(SDL_SCANCODE_S);
    if (skill_key_down && !panels->skill_key_was_down) {
        GamePanels__ToggleRight(panels, RIGHT_SKILLS);
    }
    panels->skill_key_was_down = skill_key_down;

    const bool character_key_down =
        InputManager_IsKeyPressed(SDL_SCANCODE_C) || InputManager_IsKeyPressed(SDL_SCANCODE_A);
    if (character_key_down && !panels->character_key_was_down) {
        GamePanels__ToggleLeft(panels, LEFT_CHARACTER);
    }
    panels->character_key_was_down = character_key_down;

    const bool swap_key_down = InputManager_IsKeyPressed(SDL_SCANCODE_W);
    if (swap_key_down && !panels->swap_key_was_down && !GamePanels_IsDead(panels)) {
        GamePanels__SwapSets(panels);
    }
    panels->swap_key_was_down = swap_key_down;

    const bool hireling_key_down = InputManager_IsKeyPressed(SDL_SCANCODE_O);
    if (hireling_key_down && !panels->hireling_key_was_down) {
        GamePanels__ToggleHireling(panels);
    }
    panels->hireling_key_was_down = hireling_key_down;
    if (panels->left == LEFT_HIRELING && !GamePanels__HasHireling(panels)) {
        panels->left = LEFT_NONE;
    }

    const enum PanelButton button = GamePanels__FindButton(panels, x, y);
    if (mouse_down && !panels->mouse_was_down && panels->choosing != BUTTON_NONE) {
        int       index;
        SDL_Rect  area;
        const int slot = panels->slot;
        panels->slot   = NO_SLOT;
        if (!GamePanels__FindChoice(panels, x, y, &index, &area)) {
            const bool next  = slot != NO_SLOT && slot + 1 < TOUCH_SLOTS && button == BUTTON_RIGHT_SKILL;
            panels->choosing = BUTTON_NONE;
            if (next) { // Touching the same place again goes on to the next button
                GamePanels_ChooseSlot(panels, slot + 1);
            }
        } else {
            if (slot == NO_SLOT) {
                GamePanels__ChooseSkill(panels, index, panels->choosing == BUTTON_RIGHT_SKILL);
            } else if (index != NO_SKILL) {
                GamePanels__SetHotkey(panels, slot, index);
            }
            panels->choosing = BUTTON_NONE;
        }
    } else if (mouse_down && !panels->mouse_was_down) {
        panels->armed = button;
        if (GamePanels__IsOverPortrait(panels, x, y) && TouchManager_IsActive() && !GamePanels_IsHolding(panels)) {
            GamePanels__ToggleHireling(panels);
        } else if (GamePanels__IsOverPortrait(panels, x, y)) {
            GamePanels__HealHireling(panels);
        }
        if (button == BUTTON_NONE && panels->left == LEFT_CHARACTER) {
            GamePanels__AddAttribute(panels, CharacterPanel_FindButton(panels->character_panel, x, y));
        }
        if (button == BUTTON_NONE && panels->right == RIGHT_SKILLS) {
            panels->changed |= SkillPanel_Click(panels->skill_panel, &panels->skills, panels->hero.level,
                                                &panels->hero.skill_points, x, y);
        }
        if (button == BUTTON_NONE && panels->left == LEFT_QUESTS) {
            QuestPanel_Click(panels->quests, x, y);
        }
        if (button == BUTTON_NONE && panels->left == LEFT_WAYPOINTS) {
            const bool tab      = WaypointPanel_ClickTab(panels->waypoints, x, y);
            const int  waypoint = tab ? NO_WAYPOINT : WaypointPanel_FindAt(panels->waypoints, x, y);
            if (waypoint != panels->waypoint && GamePanels_KnowsWaypoint(panels, waypoint)) {
                panels->chosen_waypoint = waypoint;
                GamePanels_Close(panels);
            }
        }
        if (button == BUTTON_NONE &&
            (panels->identifier != NO_ITEM || panels->naming || !GamePanels__ClickShop(panels, x, y))) {
            GamePanels__ClickItem(panels, x, y);
        }
    } else if (!mouse_down) {
        if (panels->armed != BUTTON_NONE && panels->armed == button) {
            GamePanels__ClickButton(panels, button);
        }
        panels->armed = BUTTON_NONE;
    }
    panels->mouse_was_down = mouse_down;
    if (panels->right != RIGHT_INVENTORY) {
        panels->identifier = NO_ITEM; // There is nothing left to choose from
        panels->naming     = false;
    }
    Cursor_SetVisible(Inventory_FindHeld(&panels->inventory) == NO_ITEM);
    Cursor_SetType(panels->identifier != NO_ITEM ? CURSOR_IDENTIFY : CURSOR_STANDARD);
}

// Images are loaded when they are needed for the first time
static const Sprite *GamePanels__GetImage(GamePanels *panels, const char *name) {
    for (int i = 0; i < panels->image_count; i++) {
        if (strcmp(panels->images[i].name, name) == 0) {
            return panels->images[i].sprite;
        }
    }
    ItemImage image = {.sprite = NULL};
    snprintf(image.name, sizeof(image.name), "%s", name);
    char path[128];
    snprintf(path, sizeof(path), ITEM_IMAGE_PATH, name);
    if (FileManager_FileExists(path)) {
        image.sprite = GamePanels__CreateSprite(path, panels->palette_name);
    } else {
        LOG_WARN("No image '%s' for an item", name);
    }
    panels->images = realloc(panels->images, (size_t)(panels->image_count + 1) * sizeof(ItemImage));
    FAIL_IF_NULL(panels->images);
    panels->images[panels->image_count++] = image;
    return image.sprite;
}

static void GamePanels__DrawFrame(const Sprite *sprite, int frame, int x, int y) {
    Sprite_DrawMulti(sprite, (uint8_t)frame, x, y, 1, 1);
}

static void GamePanels__DrawImage(GamePanels *panels, const char *name, int center_x, int center_y) {
    const Sprite *sprite = GamePanels__GetImage(panels, name);
    if (sprite != NULL) {
        int width;
        int height;
        Sprite_GetFrameSize(sprite, 0, &width, &height);
        GamePanels__DrawFrame(sprite, 0, center_x - (width / 2), center_y - (height / 2));
    }
}

static void GamePanels__DrawItem(GamePanels *panels, const ItemKind *kind, int center_x, int center_y) {
    GamePanels__DrawImage(panels, kind->image, center_x, center_y);
}

static void GamePanels__Fill(const SDL_Rect *rect, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(sdl_renderer, r, g, b, a);
    Draw_Fill(rect);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF); // Used to clear the screen
}

// The globes empty from the top
static void GamePanels__DrawGlobe(const GamePanels *panels, int frame, int x, double part) {
    const int      empty = (int)(GLOBE_SIZE * (1 - SDL_clamp(part, 0, 1)));
    const SDL_Rect full  = {x, GLOBE_Y + empty, GLOBE_SIZE, GLOBE_SIZE - empty};
    if (full.h > 0) {
        Draw_SetClip(&full);
        GamePanels__DrawFrame(panels->globe_sprite, frame, x, GLOBE_Y);
        Draw_SetClip(NULL);
    }
}

static void GamePanels__DrawSkill(GamePanels *panels, int index, int x, int y) {
    if (index == NO_SKILL) {
        GamePanels__DrawFrame(panels->skill_sprite, FRAME_ATTACK, x, y);
        return;
    }
    // Skills that cannot be used now are dark
    const char   *obstacle = GamePanels_GetSkillObstacle(panels, index);
    const uint8_t shade    = obstacle == NULL ? 0xFF : 0x60;
    const Sprite *icons    = GamePanels__GetIcons(panels, panels->skills.infos[index].hero_class);
    Sprite_SetColorMod(icons, shade, shade, shade);
    GamePanels__DrawFrame(icons, panels->skills.infos[index].icon, x, y);
    Sprite_SetColorMod(icons, 0xFF, 0xFF, 0xFF);
}

// Icons of skills in the middle of a larger button
static void GamePanels__DrawIcon(GamePanels *panels, int index, const SDL_Rect *area) {
    GamePanels__DrawSkill(panels, index, area->x + ((area->w - SKILL_ICON_SIZE) / 2),
                          area->y + ((area->h - SKILL_ICON_SIZE) / 2));
}

bool GamePanels_DrawSlot(GamePanels *panels, int slot, const SDL_Rect *area) {
    const int index = GamePanels_GetSlotSkill(panels, slot);
    if (index == NO_SKILL) {
        return false;
    }
    GamePanels__DrawIcon(panels, index, area);
    if (Skills_IsActive(&panels->skills, index)) {
        SDL_SetRenderDrawColor(sdl_renderer, 0xFF, 0xE0, 0x60, 0xFF);
        Draw_Outline(area);
    }
    return true;
}

void GamePanels_DrawAttack(GamePanels *panels, const SDL_Rect *area) {
    GamePanels__DrawIcon(panels, panels->skills.left, area);
}

static int GamePanels__FindHealth(const GamePanels *panels) {
    for (int i = 0; i < BELT_COLUMNS; i++) {
        const int     index  = Inventory_FindAt(&panels->inventory, ITEM_PLACE_BELT, i, 0);
        const Potion *potion = index == NO_ITEM ? NULL : GamePanels__FindPotion(panels->inventory.items[index].kind);
        if (potion != NULL && (potion->life > 0 || potion->percent > 0)) {
            return index;
        }
    }
    return NO_ITEM;
}

void GamePanels_DrinkHealth(GamePanels *panels) {
    const int index = GamePanels__FindHealth(panels);
    if (index == NO_ITEM) {
        GamePanels__Refuse(panels, COMPLAINT_IMPOSSIBLE, "There are no healing potions in the belt");
    } else {
        panels->identifier = NO_ITEM; // Items may move now
        panels->naming     = false;
        GamePanels__UseItem(panels, index);
    }
}

bool GamePanels_DrawHealth(GamePanels *panels, const SDL_Rect *area) {
    const int index = GamePanels__FindHealth(panels);
    if (index == NO_ITEM) {
        return false;
    }
    GamePanels__DrawItem(panels, panels->inventory.items[index].kind, area->x + (area->w / 2), area->y + (area->h / 2));
    return true;
}

void GamePanels_StartAura(GamePanels *panels, int index) { GamePanels__ChooseSkill(panels, index, true); }

static void GamePanels__DrawChoices(GamePanels *panels) {
    int choices[SKILL_SLOT_COUNT + 1];
    if (panels->choosing == BUTTON_NONE) {
        return;
    }
    const int count = GamePanels__ListChoices(panels, choices);
    for (int i = 0; i < count; i++) {
        const SDL_Rect area = GamePanels__GetChoiceArea(panels, i);
        GamePanels__DrawSkill(panels, choices[i], area.x, area.y);
        for (int k = 0; choices[i] != NO_SKILL && k < HERO_HOTKEY_COUNT; k++) {
            if (panels->skills.hotkeys[k] == choices[i]) {
                char text[8];
                snprintf(text, sizeof(text), TouchManager_IsActive() ? "%d" : "F%d", k + 1);
                Label_SetText(panels->hint_labels[0], text);
                Label_Draw(panels->hint_labels[0], area.x + 4, area.y + 2);
            }
        }
    }
}

// The part of the experience for the next level that the hero already has
static double GamePanels__GetProgress(const GamePanels *panels) {
    const HeroSave *hero = &panels->hero;
    const int64_t   next = HeroTable_GetNextLevel(panels->hero_table, hero->hero_class, hero->level);
    const int64_t   first =
        hero->level > 1 ? HeroTable_GetNextLevel(panels->hero_table, hero->hero_class, hero->level - 1) : 0;
    if (next == INT64_MAX || next <= first) {
        return 1;
    }
    return SDL_clamp((double)(hero->experience - first) / (double)(next - first), 0, 1);
}

static void GamePanels__DrawControl(GamePanels *panels, enum PanelButton pressed) {
    static const int positions[] = {0, 165, 293, 421, 549, 683};
    for (int i = 0; i < 6; i++) {
        int width;
        int height;
        Sprite_GetFrameSize(panels->control_sprite, (uint8_t)i, &width, &height);
        GamePanels__DrawFrame(panels->control_sprite, i, positions[i], SCREEN_HEIGHT - height);
    }
    GamePanels__DrawGlobe(panels, 0, LIFE_X, panels->life / GamePanels_GetMaxLife(panels));
    GamePanels__DrawGlobe(panels, 1, MANA_X, panels->mana / GamePanels__GetMaxMana(panels));
    GamePanels__DrawFrame(panels->overlap_sprite, 0, 28, 507);
    GamePanels__DrawFrame(panels->overlap_sprite, 1, 690, 503);
    GamePanels__DrawSkill(panels, panels->skills.left, button_infos[BUTTON_LEFT_SKILL].bounds.x,
                          button_infos[BUTTON_LEFT_SKILL].bounds.y);
    GamePanels__DrawSkill(panels, panels->skills.right, button_infos[BUTTON_RIGHT_SKILL].bounds.x,
                          button_infos[BUTTON_RIGHT_SKILL].bounds.y);

    const SDL_Rect experience = {EXPERIENCE_X, EXPERIENCE_Y, (int)(EXPERIENCE_WIDTH * GamePanels__GetProgress(panels)),
                                 EXPERIENCE_HEIGHT};
    GamePanels__Fill(&experience, 0xD0, 0xC8, 0xB0, 0xFF);

    // Red if the hero has to walk
    const double   rest    = panels->stamina.amount / SDL_max(GamePanels__GetMaxStamina(panels), 1);
    const SDL_Rect stamina = {273, 573, (int)(100 * SDL_min(rest, 1)), 15};
    GamePanels__Fill(&stamina, 0xB0, panels->stamina.tired ? 0x30 : 0x90, panels->stamina.tired ? 0x20 : 0x38, 0xA0);

    GamePanels__DrawFrame(panels->run_sprite, (panels->running ? 2 : 0) + (pressed == BUTTON_RUN),
                          button_infos[BUTTON_RUN].bounds.x, button_infos[BUTTON_RUN].bounds.y);
    GamePanels__DrawFrame(panels->menu_sprite, (panels->mini_open ? 2 : 0) + (pressed == BUTTON_MENU),
                          button_infos[BUTTON_MENU].bounds.x, button_infos[BUTTON_MENU].bounds.y);
    for (enum PanelButton i = BUTTON_NEW_STATS; i <= BUTTON_NEW_SKILLS; i++) {
        if (GamePanels__IsButtonVisible(panels, i)) {
            GamePanels__DrawFrame(panels->point_buttons, pressed == i, button_infos[i].bounds.x,
                                  button_infos[i].bounds.y);
        }
    }
    if (panels->mini_open) {
        const SDL_Rect mini = GamePanels__GetMiniArea();
        Sprite_DrawFitted(panels->mini_sprite, 0, &mini);
        for (enum PanelButton i = BUTTON_MINI_FIRST; i < BUTTON_COUNT; i++) {
            const SDL_Rect area = GamePanels__GetButtonArea(panels, i);
            Sprite_DrawFitted(panels->mini_button_sprite, (uint32_t)(button_infos[i].frame + (pressed == i)), &area);
        }
    }
}

static void GamePanels__DrawShop(GamePanels *panels) {
    const Shop *shop = GamePanels__GetShop(panels);
    char        gold[32];
    Sprite_DrawMulti(panels->shop_sprite, 0, STASH_X, PANEL_Y, 2, 2);
    for (int i = 0; i < SHOP_TAB_COUNT; i++) {
        const int x = SHOP_TAB_X + (i * SHOP_TAB_WIDTH);
        // The images of the tabs in the background follow those in the foreground
        GamePanels__DrawFrame(panels->tab_sprite, i + (panels->tab == (ShopTab)i ? 0 : SHOP_TAB_COUNT), x, PANEL_Y);
        Label_Draw(panels->tab_labels[i], x + (SHOP_TAB_WIDTH / 2), PANEL_Y + 8);
    }
    for (int i = 0; i < shop->count; i++) {
        const ShopWare *ware = &shop->wares[i];
        if (ware->tab != panels->tab) {
            continue;
        }
        const SDL_Rect area  = {SHOP_GRID_X + (ware->x * CELL_SIZE), SHOP_GRID_Y + (ware->y * CELL_SIZE),
                                ware->kind->width * CELL_SIZE, ware->kind->height * CELL_SIZE};
        const bool     cheap = Shop_GetPrice(shop, ware->kind, ware->quantity) <= panels->hero.gold;
        GamePanels__Fill(&area, cheap ? 0x20 : 0x80, 0x20, cheap ? 0x80 : 0x20, 0x40);
        GamePanels__DrawItem(panels, ware->kind, area.x + (area.w / 2), area.y + (area.h / 2));
    }
    snprintf(gold, sizeof(gold), "Gold: %d", panels->hero.gold);
    Label_SetText(panels->gold_label, gold);
    Label_Draw(panels->gold_label, SHOP_GOLD_X, SHOP_GOLD_Y);
}

static void GamePanels__DrawLeftBorder(const GamePanels *panels, enum PanelButton close, enum PanelButton pressed) {
    Sprite_DrawMulti(panels->border_sprite, 0, 0, 0, 2, 1);
    GamePanels__DrawFrame(panels->border_sprite, 2, 0, 256);
    Sprite_DrawMulti(panels->border_sprite, 3, 0, 487, 2, 1);
    const SDL_Rect area = GamePanels__GetButtonArea(panels, close);
    GamePanels__DrawFrame(panels->button_sprite, FRAME_CLOSE + (pressed == close), area.x, area.y);
}

static void GamePanels__DrawRightBorder(const GamePanels *panels) {
    Sprite_DrawMulti(panels->border_sprite, 5, INVENTORY_X - 1, 0, 2, 1);
    GamePanels__DrawFrame(panels->border_sprite, 7, 713, 256);
    GamePanels__DrawFrame(panels->border_sprite, 8, 544, 487);
    GamePanels__DrawFrame(panels->border_sprite, 9, INVENTORY_X - 1, 487);
}

static DamageRange GamePanels__GetDamage(const GamePanels *panels, int index) {
    const Fighter hero   = GamePanels_GetFighter(panels);
    DamageRange   result = {"Attack", hero.min_damage, hero.max_damage, hero.attack_rating};
    Hit           plain  = {.fighter = hero};
    GamePanels_AddItemDamage(panels, &plain);
    Hit             thrown;
    const ItemKind *weapon = index == NO_SKILL ? GamePanels_GetThrow(panels, &thrown) : NULL;
    if (weapon != NULL) {
        result = (DamageRange){"Throw", weapon->grenade ? 0 : thrown.fighter.min_damage,
                               weapon->grenade ? 0 : thrown.fighter.max_damage, hero.attack_rating};
        plain  = thrown;
    }
    if (index == NO_SKILL) {
        for (int i = 0; i < ELEMENT_COUNT; i++) {
            result.min += plain.min[i];
            result.max += plain.max[i];
        }
        return result;
    }
    const SkillInfo   *info    = &panels->skills.infos[index];
    const SkillBonuses bonuses = GamePanels_GetBonuses(panels);
    const Hit          hit     = Skills_GetHit(info, Skills_GetLevel(&panels->skills, index), &hero, &bonuses);
    snprintf(result.skill, sizeof(result.skill), "%s", SkillPanel_GetName(info));
    result.min           = hit.weapon ? hit.fighter.min_damage : 0;
    result.max           = hit.weapon ? hit.fighter.max_damage : 0;
    result.attack_rating = hit.weapon ? hit.fighter.attack_rating : 0;
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        result.min += hit.min[i] + (hit.weapon ? plain.min[i] : 0);
        result.max += hit.max[i] + (hit.weapon ? plain.max[i] : 0);
    }
    return result;
}

static CharacterView GamePanels__GetView(const GamePanels *panels) {
    const HeroSave *hero   = &panels->hero;
    CharacterView   result = {
          .name        = hero->name,
          .hero_class  = hero->hero_class,
          .level       = hero->level,
          .experience  = hero->experience,
          .next_level  = HeroTable_GetNextLevel(panels->hero_table, hero->hero_class, hero->level),
          .points      = hero->attribute_points,
          .damages     = {GamePanels__GetDamage(panels, panels->skills.left),
                          GamePanels__GetDamage(panels, panels->skills.right)},
          .defense     = GamePanels_GetFighter(panels).defense,
          .stamina     = (int)panels->stamina.amount,
          .max_stamina = GamePanels__GetMaxStamina(panels),
          .life        = (int)ceil(panels->life),
          .max_life    = GamePanels_GetMaxLife(panels),
          .mana        = (int)panels->mana,
          .max_mana    = GamePanels__GetMaxMana(panels)
    };
    memcpy(result.attributes, panels->stats.attributes, sizeof(result.attributes));
    for (int i = 0; i < 4; i++) {
        static const ItemStat resistances[] = {ITEM_STAT_FIRE_RESISTANCE, ITEM_STAT_COLD_RESISTANCE,
                                               ITEM_STAT_LIGHTNING_RESISTANCE, ITEM_STAT_POISON_RESISTANCE};
        result.resistances[i]               = GamePanels__GetResistance(panels, resistances[i]);
    }
    return result;
}

// Positions are relative to the panel
static void GamePanels__DrawField(GamePanels *panels, int x, int y, int width, const char *text) {
    Label *label = panels->hint_labels[0];
    Label_SetText(label, text);
    Label_Draw(label, STASH_X + x + ((width - Label_GetWidth(label)) / 2), PANEL_Y + y);
}

static void GamePanels__DrawHirelingRow(GamePanels *panels, int index, const char *name, const char *value) {
    const int x = index % 2 == 0 ? HIRELING_LEFT_X : HIRELING_RIGHT_X;
    const int y = HIRELING_ROWS_Y + (index / 2 * HIRELING_ROW_HEIGHT);
    GamePanels__DrawField(panels, x, y, HIRELING_NAME_WIDTH, name);
    GamePanels__DrawField(panels, x + HIRELING_VALUE_X, y, HIRELING_VALUE_WIDTH, value);
}

static void GamePanels__DrawHirelingPanel(GamePanels *panels) {
    const HeroHireling *hireling = &panels->hero.hireling;
    const Summon        summon   = GamePanels_GetHirelingSummon(panels);
    const Hit          *special  = &summon.special_hit;
    double              min      = 0;
    double              max      = 0;
    char                text[64];
    Sprite_DrawMulti(panels->hireling_sprite, 0, STASH_X, PANEL_Y, 2, 2);
    GamePanels__DrawField(panels, 3, 199, 155, GamePanels_GetHirelingName(hireling));
    snprintf(text, sizeof(text), "Life: %d / %d", (int)(summon.life * panels->hireling_life), summon.life);
    GamePanels__DrawField(panels, 160, 199, 158, text);
    GamePanels__DrawField(panels, 5, 233, 124, "Level");
    snprintf(text, sizeof(text), "%d", hireling->level);
    GamePanels__DrawField(panels, 135, 233, 50, text);
    snprintf(text, sizeof(text), "Exp: %lld", (long long)hireling->experience);
    GamePanels__DrawField(panels, 191, 233, 124, text);

    snprintf(text, sizeof(text), "%d", Hirelings_GetStrength(panels->hireling_table, hireling));
    GamePanels__DrawHirelingRow(panels, 0, "Strength", text);
    snprintf(text, sizeof(text), "%d-%d", summon.min_damage, summon.max_damage);
    GamePanels__DrawHirelingRow(panels, 1, "Damage", text);
    snprintf(text, sizeof(text), "%d", Hirelings_GetDexterity(panels->hireling_table, hireling));
    GamePanels__DrawHirelingRow(panels, 2, "Dexterity", text);
    snprintf(text, sizeof(text), "%d", summon.attack);
    GamePanels__DrawHirelingRow(panels, 3, "Attack", text);
    snprintf(text, sizeof(text), "%d", summon.defense);
    GamePanels__DrawHirelingRow(panels, 4, "Defense", text);
    snprintf(text, sizeof(text), "%d%%", summon.special_chance);
    GamePanels__DrawHirelingRow(panels, 5, Hirelings_GetTrade(hireling->kind), text);
    snprintf(text, sizeof(text), "%.1f", 1000.0 / SDL_max(summon.pause, 1));
    GamePanels__DrawHirelingRow(panels, 6, "Speed", text);
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        min += special->min[i];
        max += special->max[i];
    }
    if (summon.shot == SUMMON_SHOT_NONE) { // The hard blows
        min += special->fighter.min_damage;
        max += special->fighter.max_damage;
    }
    snprintf(text, sizeof(text), "%.0f-%.0f", min, max);
    GamePanels__DrawHirelingRow(panels, 7, "Special", text);
}

static void GamePanels__DrawTextButton(GamePanels *panels, const SDL_Rect *area, const char *text, bool pressed);

static void GamePanels__DrawStashGold(GamePanels *panels, enum PanelButton pressed) {
    char text[48];
    snprintf(text, sizeof(text), "%d / %d", panels->hero.stash_gold, GamePanels__GetStashRoom(panels));
    Label_SetText(panels->gold_label, text);
    Label_Draw(panels->gold_label, STASH_GOLD_X, STASH_GOLD_Y);
    GamePanels__DrawTextButton(panels, &button_infos[BUTTON_PUT_GOLD].bounds, "Put in", pressed == BUTTON_PUT_GOLD);
    GamePanels__DrawTextButton(panels, &button_infos[BUTTON_TAKE_GOLD].bounds, "Take out", pressed == BUTTON_TAKE_GOLD);
}

static void GamePanels__DrawLeftPanel(GamePanels *panels, enum PanelButton pressed) {
    if (panels->left == LEFT_QUESTS) {
        QuestPanel_Draw(panels->quests, &panels->hero, panels->monsters_left, panels->cairn_order);
        GamePanels__DrawLeftBorder(panels, BUTTON_CLOSE_QUESTS, pressed);
    } else if (panels->left == LEFT_WAYPOINTS) {
        int x;
        int y;
        InputManager_GetMousePosition(&x, &y);
        WaypointPanel_Draw(panels->waypoints, panels->hero.waypoints, panels->waypoint, x, y);
        GamePanels__DrawLeftBorder(panels, BUTTON_CLOSE_WAYPOINTS, pressed);
    } else if (panels->left == LEFT_CHARACTER) {
        const CharacterView view = GamePanels__GetView(panels);
        CharacterPanel_Draw(panels->character_panel, &view, panels->point_buttons);
        GamePanels__DrawLeftBorder(panels, BUTTON_CLOSE_CHARACTER, pressed);
    } else if (panels->left == LEFT_SHOP) {
        GamePanels__DrawShop(panels);
        if (GamePanels__IsButtonVisible(panels, BUTTON_REPAIR)) {
            const ButtonInfo *repair = &button_infos[BUTTON_REPAIR];
            GamePanels__DrawFrame(panels->button_sprite, repair->frame + (pressed == BUTTON_REPAIR), repair->bounds.x,
                                  repair->bounds.y);
        }
        GamePanels__DrawLeftBorder(panels, BUTTON_CLOSE_STASH, pressed);
    } else if (panels->left == LEFT_HIRELING) {
        GamePanels__DrawHirelingPanel(panels);
        GamePanels__DrawLeftBorder(panels, BUTTON_CLOSE_STASH, pressed);
    } else if (panels->left == LEFT_CUBE) {
        Sprite_DrawMulti(panels->cube_sprite, 0, STASH_X, PANEL_Y, 2, 2);
        GamePanels__DrawTextButton(panels, &button_infos[BUTTON_TRANSMUTE].bounds, "Transmute",
                                   pressed == BUTTON_TRANSMUTE);
        GamePanels__DrawLeftBorder(panels, BUTTON_CLOSE_STASH, pressed);
    } else if (panels->left == LEFT_STASH) {
        Sprite_DrawMulti(panels->stash_sprite, 0, STASH_X, PANEL_Y, 2, 2);
        GamePanels__DrawStashGold(panels, pressed);
        GamePanels__DrawLeftBorder(panels, BUTTON_CLOSE_STASH, pressed);
    }
}

static void GamePanels__DrawInventory(GamePanels *panels) {
    char gold[16];
    Sprite_DrawMulti(panels->inventory_sprite, INVENTORY_FRAMES, INVENTORY_X, PANEL_Y, 2, 2);
    if (panels->hero.second_set) {
        GamePanels__DrawFrame(panels->weapon_tabs, 0, TABS_LEFT_X, TABS_Y);
        GamePanels__DrawFrame(panels->weapon_tabs, 1, TABS_RIGHT_X, TABS_Y);
    }
    snprintf(gold, sizeof(gold), "%d", panels->hero.gold);
    GamePanels__DrawFrame(panels->gold_sprite, 0, GOLD_X, GOLD_Y);
    Label_SetText(panels->gold_label, gold);
    Label_Draw(panels->gold_label, GOLD_X + 28, GOLD_Y + 2);
}

static void GamePanels__DrawRightPanel(GamePanels *panels, enum PanelButton pressed) {
    if (panels->right == RIGHT_NONE) {
        return;
    }
    const bool             skills = panels->right == RIGHT_SKILLS;
    const enum PanelButton close  = skills ? BUTTON_CLOSE_SKILLS : BUTTON_CLOSE_INVENTORY;
    const SDL_Rect         area   = GamePanels__GetButtonArea(panels, close);
    if (skills) {
        SkillPanel_Draw(panels->skill_panel, &panels->skills, panels->class_icons, panels->hero.level,
                        panels->hero.skill_points);
    } else {
        GamePanels__DrawInventory(panels);
    }
    GamePanels__DrawRightBorder(panels);
    GamePanels__DrawFrame(panels->button_sprite, FRAME_CLOSE + (pressed == close), area.x, area.y);
}

// Sockets are shown while the mouse is over the item, or while there is something for them in the hand
static void GamePanels__DrawSockets(GamePanels *panels, const InventoryItem *item, const SDL_Rect *area) {
    const int held = Inventory_FindHeld(&panels->inventory);
    int       x;
    int       y;
    InputManager_GetMousePosition(&x, &y);
    if (!GamePanels__Contains(area, x, y) && (held == NO_ITEM || !panels->inventory.items[held].kind->socketable)) {
        return;
    }
    const int count   = item->saved.socket_count;
    const int columns = item->kind->width > 1 && count > item->kind->height ? 2 : 1;
    const int rows    = (count + columns - 1) / columns;
    for (int i = 0; i < count; i++) {
        const int center_x = area->x + (area->w * (((i % columns) * 2) + 1) / (columns * 2));
        const int center_y = area->y + (area->h * (((i / columns) * 2) + 1) / (rows * 2));
        GamePanels__DrawFrame(panels->socket_sprite, 0, center_x - (SOCKET_SIZE / 2), center_y - (SOCKET_SIZE / 2));
        const ItemKind *gem =
            i < item->saved.gem_count ? ItemTable_Find(panels->item_table, item->saved.gems[i]) : NULL;
        if (gem != NULL) {
            GamePanels__DrawItem(panels, gem, center_x, center_y);
        }
    }
}

static void GamePanels__DrawItems(GamePanels *panels) {
    for (int i = 0; i < panels->inventory.count; i++) {
        const InventoryItem *item = &panels->inventory.items[i];
        const ItemSpot       spot = {item->saved.place, item->saved.x, item->saved.y};
        if (spot.place == ITEM_PLACE_HAND || spot.place == ITEM_PLACE_SECOND_SET ||
            (spot.place == ITEM_PLACE_STASH && panels->left != LEFT_STASH) ||
            (spot.place == ITEM_PLACE_CUBE && panels->left != LEFT_CUBE) ||
            (spot.place == ITEM_PLACE_HIRELING && panels->left != LEFT_HIRELING) ||
            (spot.place != ITEM_PLACE_BELT && panels->right != RIGHT_INVENTORY)) {
            continue;
        }
        const SDL_Rect area = GamePanels__GetArea(panels, &spot, item->kind->width, item->kind->height);
        if (spot.place != ITEM_PLACE_BELT) {
            const bool useless = (spot.place == ITEM_PLACE_EQUIPMENT && !panels->works[i] && !item->kind->quiver) ||
                                 (spot.place == ITEM_PLACE_HIRELING && !GamePanels__CanHirelingUse(panels, item));
            const bool unknown = item->saved.unidentified || useless;
            GamePanels__Fill(&area, unknown ? 0xA0 : 0x20, 0x20, unknown ? 0x20 : 0x80, 0x40);
        }
        GamePanels__DrawImage(panels, Inventory_GetImage(item->kind, &item->saved), area.x + (area.w / 2),
                              area.y + (area.h / 2));
        if (item->saved.socket_count > 0 && spot.place != ITEM_PLACE_BELT) {
            GamePanels__DrawSockets(panels, item, &area);
        }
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

static void GamePanels__DrawSkillHint(GamePanels *panels, const SDL_Rect *area, int index, const char *help) {
    char text[96] = "Attack";
    if (index != NO_SKILL) {
        const SkillInfo *info = &panels->skills.infos[index];
        if (Skills_IsBorrowed(&panels->skills, index)) {
            snprintf(text, sizeof(text), "%s, charges: %d", SkillPanel_GetName(info), panels->skills.charges[index]);
            GamePanels__DrawHint(panels, area, text, help);
            return;
        }
        snprintf(text, sizeof(text), "%s, mana: %.1f", SkillPanel_GetName(info),
                 Skills_GetMana(info, Skills_GetLevel(&panels->skills, index)));
    }
    GamePanels__DrawHint(panels, area, text, help);
}

SDL_Color GamePanels_GetColor(const HeroItem *item) {
    static const SDL_Color colors[ITEM_QUALITY_COUNT] = {
        {0xFF, 0xFF, 0xFF, 0xFF},
        {0x78, 0x78, 0xFF, 0xFF},
        {0xFF, 0xFF, 0x60, 0xFF},
        {0x30, 0xE0, 0x30, 0xFF},
        {0xC8, 0xB0, 0x78, 0xFF}
    };
    // Runewords look like unique items
    const bool runeword = item->quality == ITEM_QUALITY_NORMAL && item->title[0] != '\0';
    if (item->quality == ITEM_QUALITY_NORMAL && !runeword &&
        (item->grade >= ITEM_GRADE_LOW || item->ethereal || item->socket_count > 0)) {
        return (SDL_Color){0xA0, 0xA0, 0xA0, 0xFF};
    }
    return colors[runeword ? ITEM_QUALITY_UNIQUE : item->quality];
}

static void GamePanels__AddLine(GamePanels *panels, int *count, SDL_Color color, const char *text) {
    if (text[0] != '\0' && *count < HINT_LINES) {
        Label *label = panels->lines[(*count)++];
        Label_SetText(label, text);
        Label_SetColor(label, color.r, color.g, color.b, color.a);
    }
}

// Shows the lines above an area, or below it if there is not enough room
static void GamePanels__DrawLines(GamePanels *panels, const SDL_Rect *area, int count) {
    int width = 0;
    for (int i = 0; i < count; i++) {
        width = SDL_max(width, Label_GetWidth(panels->lines[i]) + 12);
    }
    const int      height     = (count * LINE_HEIGHT) + 6;
    const int      x          = SDL_clamp(area->x + (area->w / 2) - (width / 2), 0, SCREEN_WIDTH - width);
    const int      above      = area->y - height;
    const int      y          = above >= 0 ? above : SDL_max(SDL_min(area->y + area->h, SCREEN_HEIGHT - height), 0);
    const SDL_Rect background = {x, y, width, height};
    GamePanels__Fill(&background, 0, 0, 0, 0xD0);
    for (int i = 0; i < count; i++) {
        Label_Draw(panels->lines[i], x + (width / 2), y + 3 + (i * LINE_HEIGHT));
    }
}

// Requirements that are not fulfilled are red
static void GamePanels__AddRequirement(GamePanels *panels, int *count, const char *name, int required, int have) {
    const SDL_Color white = {0xFF, 0xFF, 0xFF, 0xFF};
    const SDL_Color red   = {0xFF, 0x50, 0x50, 0xFF};
    char            text[64];
    if (required > 0) {
        snprintf(text, sizeof(text), "%s %d", name, required);
        GamePanels__AddLine(panels, count, have >= required ? white : red, text);
    }
}

static void GamePanels__AddRequirements(GamePanels *panels, int *count, const InventoryItem *item) {
    const ItemKind *kind                       = item->kind;
    const HeroItem *saved                      = &item->saved;
    const ItemKind  form                       = ItemMagic_GetForm(kind, saved);
    const int       max                        = ItemMagic_GetMaxDurability(kind, saved);
    const bool      hers                       = saved->place == ITEM_PLACE_HIRELING;
    const int       have[HERO_ATTRIBUTE_COUNT] = {
        [HERO_ATTRIBUTE_STRENGTH]  = hers ? Hirelings_GetStrength(panels->hireling_table, &panels->hero.hireling)
                                                : panels->stats.attributes[HERO_ATTRIBUTE_STRENGTH],
        [HERO_ATTRIBUTE_DEXTERITY] = hers ? Hirelings_GetDexterity(panels->hireling_table, &panels->hero.hireling)
                                                : panels->stats.attributes[HERO_ATTRIBUTE_DEXTERITY]};
    const SDL_Color white = {0xFF, 0xFF, 0xFF, 0xFF};
    const SDL_Color red   = {0xFF, 0x50, 0x50, 0xFF};
    char            text[64];
    if (kind->component == BODY_PART_SHIELD) {
        snprintf(text, sizeof(text), "Chance to Block: %d%%", SDL_min(kind->block + panels->stats.block, BLOCK_MAX));
        GamePanels__AddLine(panels, count, white, text);
    }
    if (max > 0) {
        snprintf(text, sizeof(text), "Durability: %d of %d", SDL_max(max - saved->wear, 0), max);
        GamePanels__AddLine(panels, count, saved->wear >= max ? red : white, text);
    }
    if (kind->hero_class != HERO_CLASS_COUNT) {
        snprintf(text, sizeof(text), "(%s Only)", HeroClass_GetName((HeroClass)kind->hero_class));
        GamePanels__AddLine(panels, count, kind->hero_class == (int)panels->hero.hero_class || hers ? white : red,
                            text);
    }
    GamePanels__AddRequirement(panels, count,
                               "Required Strength:", GamePanels__EaseRequirement(saved, form.required_strength),
                               have[HERO_ATTRIBUTE_STRENGTH]);
    GamePanels__AddRequirement(panels, count,
                               "Required Dexterity:", GamePanels__EaseRequirement(saved, form.required_dexterity),
                               have[HERO_ATTRIBUTE_DEXTERITY]);
    const int level = SDL_max(kind->required_level, saved->unidentified ? 0 : saved->required_level);
    GamePanels__AddRequirement(panels, count, "Required Level:", level > 1 ? level : 0,
                               hers ? panels->hero.hireling.level : panels->hero.level);
}

static int GamePanels__FindCharged(const GamePanels *panels, int id) {
    for (int i = panels->skills.count; i < Skills_GetTotal(&panels->skills); i++) {
        if (panels->skills.infos[i].id == id) {
            return i;
        }
    }
    return NO_SKILL;
}

// The skill is only loaded while the item is worn, so look up its name
static void GamePanels__DescribeCharges(const GamePanels *panels, const HeroItem *item, char *text, size_t size) {
    SkillInfo info = {.id = item->charge_skill};
    snprintf(info.name, sizeof(info.name), "%s",
             DataTable_GetString(panels->skill_table, DataTable_FindRow(panels->skill_table, "Id", info.id), "skill"));
    snprintf(text, size, "Level %d %s (%d/%d Charges)", item->charge_level, SkillPanel_GetName(&info), item->charges,
             item->max_charges);
}

static void GamePanels__DescribePoison(const HeroItem *item, char *text, size_t size) {
    double min  = 0;
    double max  = 0;
    int    time = 0;
    ItemMagic_AddPoison(item, &min, &max, &time);
    text[0] = '\0';
    if (time > 0) {
        snprintf(text, size, "Adds %.0f-%.0f Poison Damage over %g Seconds", min, max, time / 1000.0);
    }
}

static void GamePanels__DescribeProperty(const GamePanels *panels, const ItemProperty *property, char *text,
                                         size_t size) {
    static const char *const moments[] = {"on Striking", "on Attack", "when Struck"};
    if (!ItemStat_IsCast(property->stat)) {
        ItemProperty_Describe(property, text, size);
        return;
    }
    SkillInfo info = {.id = property->param};
    snprintf(info.name, sizeof(info.name), "%s",
             DataTable_GetString(panels->skill_table, DataTable_FindRow(panels->skill_table, "Id", info.id), "skill"));
    snprintf(text, size, "%d%% Chance to Cast Level %d %s %s", property->value / ITEM_CAST_CHANCE,
             property->value % ITEM_CAST_CHANCE, SkillPanel_GetName(&info),
             moments[property->stat - ITEM_STAT_CAST_ON_HIT]);
}

// What gems and runes do in different things
static void GamePanels__AddGemLines(GamePanels *panels, int *count, const ItemKind *kind) {
    static const char *const uses[SOCKET_USE_COUNT] = {"Weapons", "Armor and helmets", "Shields"};
    const SDL_Color          gold                   = {0xE0, 0xC8, 0x80, 0xFF};
    const SDL_Color          blue                   = {0x78, 0x78, 0xFF, 0xFF};
    for (int use = 0; use < SOCKET_USE_COUNT; use++) {
        const HeroItem item = ItemMagic_PreviewGem(&panels->magic, kind, (SocketUse)use);
        if (item.property_count > 0) {
            GamePanels__AddLine(panels, count, gold, uses[use]);
        }
        for (int i = 0; i < item.property_count; i++) {
            char text[96];
            ItemProperty_Describe(&item.properties[i], text, sizeof(text));
            GamePanels__AddLine(panels, count, blue, text);
        }
        char text[96];
        GamePanels__DescribePoison(&item, text, sizeof(text));
        GamePanels__AddLine(panels, count, blue, text);
    }
}

// Everything about an item, and what a click does with it
static void GamePanels__DrawItemHint(GamePanels *panels, const SDL_Rect *area, const InventoryItem *item,
                                     const char *help) {
    const SDL_Color white = {0xFF, 0xFF, 0xFF, 0xFF};
    const SDL_Color blue  = {0x78, 0x78, 0xFF, 0xFF};
    const SDL_Color red   = {0xFF, 0x50, 0x50, 0xFF};
    const SDL_Color gray  = {0xA0, 0xA0, 0xA0, 0xFF};
    const ItemKind *kind  = item->kind;
    const HeroItem *saved = &item->saved;
    const bool      known = !saved->unidentified && saved->title[0] != '\0';
    char            text[96];
    int             count = 0;
    const int       level = panels->hero.level;
    const ItemKind  form  = ItemMagic_GetForm(kind, saved);
    ItemMagic_DescribeName(&panels->magic, kind, saved, text, sizeof(text));
    GamePanels__AddLine(panels, &count, GamePanels_GetColor(saved), text);
    if (known && saved->quality != ITEM_QUALITY_MAGIC) {
        GamePanels__AddLine(panels, &count, GamePanels_GetColor(saved), kind->name);
    }
    if (kind->weapon) {
        const int percent =
            100 + (saved->unidentified ? 0 : GamePanels__SumProperties(saved, ITEM_STAT_DAMAGE_PERCENT, level));
        snprintf(text, sizeof(text), "Damage: %d to %d",
                 (form.min_damage * percent / 100) + GamePanels__GetProperty(saved, ITEM_STAT_MIN_DAMAGE),
                 (form.max_damage * percent / 100) + GamePanels__GetProperty(saved, ITEM_STAT_MAX_DAMAGE));
        GamePanels__AddLine(panels, &count, white, text);
    }
    if (kind->defense > 0) {
        const int percent =
            100 + (saved->unidentified ? 0 : GamePanels__SumProperties(saved, ITEM_STAT_DEFENSE_PERCENT, level));
        snprintf(text, sizeof(text), "Defense: %d",
                 (form.defense * percent / 100) + GamePanels__GetProperty(saved, ITEM_STAT_DEFENSE));
        GamePanels__AddLine(panels, &count, white, text);
    }
    GamePanels__AddRequirements(panels, &count, item);
    for (int i = 0; !saved->unidentified && i < saved->property_count; i++) {
        GamePanels__DescribeProperty(panels, &saved->properties[i], text, sizeof(text));
        GamePanels__AddLine(panels, &count, blue, text);
    }
    if (!saved->unidentified) {
        GamePanels__DescribePoison(saved, text, sizeof(text));
        GamePanels__AddLine(panels, &count, blue, text);
    }
    GamePanels__AddLine(panels, &count, gray, saved->ethereal ? "Ethereal (Cannot be Repaired)" : "");
    if (kind->socketable) {
        GamePanels__AddGemLines(panels, &count, kind);
    }
    if (!saved->unidentified && saved->charge_skill != 0) {
        const int index = GamePanels__FindCharged(panels, saved->charge_skill);
        snprintf(text, sizeof(text), "Level %d %s (%d/%d Charges)", saved->charge_level,
                 index == NO_SKILL ? "Skill" : SkillPanel_GetName(&panels->skills.infos[index]), saved->charges,
                 saved->max_charges);
        if (index == NO_SKILL) {
            GamePanels__DescribeCharges(panels, saved, text, sizeof(text));
        }
        GamePanels__AddLine(panels, &count, blue, text);
    }
    if (saved->socket_count > 0) {
        snprintf(text, sizeof(text), "Socketed (%d)%s", saved->socket_count,
                 saved->gem_count < saved->socket_count ? ", some are empty" : "");
        GamePanels__AddLine(panels, &count, blue, text);
    }
    if (known && saved->quality == ITEM_QUALITY_SET) {
        snprintf(text, sizeof(text), "Part of: %s", ItemMagic_GetSetName(&panels->magic, saved));
        GamePanels__AddLine(panels, &count, GamePanels_GetColor(saved), text);
    }
    GamePanels__AddLine(panels, &count, red, saved->unidentified ? "Unidentified" : "");
    GamePanels__AddLine(panels, &count, gray, help);

    GamePanels__DrawLines(panels, area, count);
}

static void GamePanels__AddSkillLevel(GamePanels *panels, int *count, int index, int points, const char *title) {
    const SDL_Color    white   = {0xFF, 0xFF, 0xFF, 0xFF};
    const SDL_Color    gold    = {0xE0, 0xC8, 0x80, 0xFF};
    const Fighter      hero    = GamePanels__GetFighter(panels, false);
    const SkillBonuses bonuses = GamePanels_GetBonuses(panels);
    const SkillText    text    = SkillText_Describe(&panels->skills, index, points, &hero, &bonuses);
    GamePanels__AddLine(panels, count, gold, title);
    for (int i = 0; i < text.count; i++) {
        GamePanels__AddLine(panels, count, white, text.lines[i]);
    }
}

// Tells what a skill does now and with one more point, and why it cannot be learned
static void GamePanels__DrawTreeHint(GamePanels *panels, int index) {
    const SDL_Color  green    = {0x30, 0xE0, 0x30, 0xFF};
    const SDL_Color  white    = {0xFF, 0xFF, 0xFF, 0xFF};
    const SDL_Color  red      = {0xFF, 0x50, 0x50, 0xFF};
    const SkillInfo *info     = &panels->skills.infos[index];
    const SDL_Rect   area     = SkillPanel_GetIconArea(panels->skill_panel, info);
    const int        level    = panels->hero.level;
    const int        points   = panels->skills.levels[index];
    const char      *obstacle = Skills_GetObstacle(&panels->skills, index, level, panels->hero.skill_points);
    int              count    = 0;
    char             text[64] = "";
    GamePanels__AddLine(panels, &count, green, SkillPanel_GetName(info));
    GamePanels__AddLine(panels, &count, white, SkillPanel_GetDescription(info));
    if (level < info->required_level + points) {
        snprintf(text, sizeof(text), "Required level: %d", info->required_level + points);
        obstacle = info->kind == SKILL_KIND_MISSING ? obstacle : text;
    }
    GamePanels__AddLine(panels, &count, red, obstacle == NULL ? "" : obstacle);
    if (points > 0) {
        char title[64];
        snprintf(title, sizeof(title), "Current level: %d", Skills_GetLevel(&panels->skills, index));
        GamePanels__AddSkillLevel(panels, &count, index, points, title);
    }
    if (points < HERO_SKILL_LEVEL_MAX && info->kind != SKILL_KIND_MISSING) {
        GamePanels__AddSkillLevel(panels, &count, index, points + 1, points > 0 ? "Next level" : "First level");
    }
    GamePanels__DrawLines(panels, &area, count);
}

static void GamePanels__DrawHints(GamePanels *panels, int x, int y) {
    char                   text[64]   = "";
    const SDL_Rect         life       = {LIFE_X, GLOBE_Y, GLOBE_SIZE, GLOBE_SIZE};
    const SDL_Rect         mana       = {MANA_X, GLOBE_Y, GLOBE_SIZE, GLOBE_SIZE};
    const SDL_Rect         stamina    = {273, 571, 101, 18};
    const SDL_Rect         experience = {EXPERIENCE_X, EXPERIENCE_Y - 2, EXPERIENCE_WIDTH, EXPERIENCE_HEIGHT + 5};
    const enum PanelButton button     = GamePanels__FindButton(panels, x, y);
    ItemSpot               spot;
    int                    skill;
    SDL_Rect               choice;
    if (panels->choosing != BUTTON_NONE) {
        if (GamePanels__FindChoice(panels, x, y, &skill, &choice)) {
            GamePanels__DrawSkillHint(panels, &choice, skill, TouchManager_IsActive() ? "" : "F1 to F8: set the key");
        }
    } else if (button == BUTTON_LEFT_SKILL || button == BUTTON_RIGHT_SKILL) {
        GamePanels__DrawSkillHint(panels, &button_infos[button].bounds,
                                  button == BUTTON_LEFT_SKILL ? panels->skills.left : panels->skills.right,
                                  TouchManager_IsActive() ? "" : "Click: choose another skill");
    } else if (button == BUTTON_REPAIR) {
        snprintf(text, sizeof(text), "Repair everything: %d gold", GamePanels__GetRepairCost(panels));
        GamePanels__DrawHint(panels, &button_infos[button].bounds, text, "");
    } else if (button != BUTTON_NONE) {
        const SDL_Rect area = GamePanels__GetButtonArea(panels, button);
        GamePanels__DrawHint(panels, &area, button_infos[button].name, "");
    } else if (panels->right == RIGHT_SKILLS &&
               SkillPanel_FindSkill(panels->skill_panel, &panels->skills, x, y) != NO_SKILL) {
        GamePanels__DrawTreeHint(panels, SkillPanel_FindSkill(panels->skill_panel, &panels->skills, x, y));
    } else if (GamePanels__Contains(&life, x, y)) {
        char          second[96];
        const int64_t next = HeroTable_GetNextLevel(panels->hero_table, panels->hero.hero_class, panels->hero.level);
        snprintf(text, sizeof(text), "Life: %d / %d", (int)ceil(panels->life), GamePanels_GetMaxLife(panels));
        if (next == INT64_MAX) {
            snprintf(second, sizeof(second), "Level %d", panels->hero.level);
        } else {
            snprintf(second, sizeof(second), "Level %d, experience: %lld / %lld", panels->hero.level,
                     (long long)panels->hero.experience, (long long)next);
        }
        GamePanels__DrawHint(panels, &life, text, second);
    } else if (GamePanels__Contains(&experience, x, y)) {
        const int64_t next = HeroTable_GetNextLevel(panels->hero_table, panels->hero.hero_class, panels->hero.level);
        if (next == INT64_MAX) {
            snprintf(text, sizeof(text), "Experience: %lld", (long long)panels->hero.experience);
        } else {
            snprintf(text, sizeof(text), "Experience: %lld / %lld", (long long)panels->hero.experience,
                     (long long)next);
        }
        GamePanels__DrawHint(panels, &experience, text, "");
    } else if (GamePanels__IsOverPortrait(panels, x, y)) {
        const SDL_Rect portrait = GamePanels__GetPortrait(panels);
        const SDL_Rect below    = {portrait.x + 60, portrait.y + 90, portrait.w, portrait.h};
        snprintf(text, sizeof(text), TouchManager_IsActive() ? "%s, level %d" : "%s, level %d. Right click: things (O)",
                 GamePanels_GetHirelingName(&panels->hero.hireling), panels->hero.hireling.level);
        GamePanels__DrawHint(panels, &below, text, "Drop a healing potion here");
    } else if (GamePanels__Contains(&mana, x, y)) {
        snprintf(text, sizeof(text), "Mana: %d / %d", (int)panels->mana, GamePanels__GetMaxMana(panels));
        GamePanels__DrawHint(panels, &mana, text, "");
    } else if (GamePanels__Contains(&stamina, x, y)) {
        snprintf(text, sizeof(text), "Stamina: %d / %d", (int)panels->stamina.amount,
                 GamePanels__GetMaxStamina(panels));
        GamePanels__DrawHint(panels, &stamina, text, "");
    } else if (GamePanels__FindWare(panels, x, y) != NO_WARE) {
        const Shop     *shop = GamePanels__GetShop(panels);
        const ShopWare *ware = &shop->wares[GamePanels__FindWare(panels, x, y)];
        const SDL_Rect  area = {SHOP_GRID_X + (ware->x * CELL_SIZE), SHOP_GRID_Y + (ware->y * CELL_SIZE),
                                ware->kind->width * CELL_SIZE, ware->kind->height * CELL_SIZE};
        const int       cost = Shop_GetPrice(shop, ware->kind, ware->quantity);
        if (ware->quantity > 0) {
            snprintf(text, sizeof(text), "Price: %d, quantity: %d%s", cost, ware->quantity,
                     GamePanels__GetQuiverHint(ware->kind));
        } else {
            snprintf(text, sizeof(text), "Price: %d", cost);
        }
        const InventoryItem item = {
            ware->kind, {.quantity = ware->quantity, .unidentified = panels->gambling}
        };
        GamePanels__DrawItemHint(panels, &area, &item, text);
    } else if (GamePanels__FindSpot(panels, x, y, &spot)) {
        const int index = Inventory_FindAt(&panels->inventory, spot.place, spot.x, spot.y);
        if (index == NO_ITEM) {
            return;
        }
        const InventoryItem *item = &panels->inventory.items[index];
        const ItemSpot       top  = {item->saved.place, item->saved.x, item->saved.y};
        const SDL_Rect       area = GamePanels__GetArea(panels, &top, item->kind->width, item->kind->height);
        if (panels->identifier != NO_ITEM && item->saved.unidentified) {
            snprintf(text, sizeof(text), "Click: identify");
        } else if (GamePanels_IsTrading(panels) && spot.place == ITEM_PLACE_BACKPACK) {
            snprintf(text, sizeof(text), "Sells for %d", GamePanels__GetOffer(panels, item));
        } else if (item->saved.quantity > 0) {
            snprintf(text, sizeof(text), "Quantity: %d%s", item->saved.quantity, GamePanels__GetQuiverHint(item->kind));
        } else if (item->kind->slots != 0 && spot.place != ITEM_PLACE_EQUIPMENT && spot.place != ITEM_PLACE_HIRELING &&
                   !item->saved.unidentified) {
            snprintf(text, sizeof(text), TouchManager_IsActive() ? "" : "Right click: put on");
        } else if (item->kind->beltable || GamePanels__IsIdentifier(item->kind)) {
            snprintf(text, sizeof(text), TouchManager_IsActive() ? "" : "Right click: use");
        }
        GamePanels__DrawItemHint(panels, &area, item, text);
    }
}

static void GamePanels__DrawHeldItem(GamePanels *panels, int held, int x, int y) {
    const ItemKind *kind = panels->inventory.items[held].kind;
    ItemSpot        spot;
    if (GamePanels__FindSpot(panels, x, y, &spot)) {
        // Try it with a copy
        Inventory  copy = panels->inventory;
        const bool fits = Inventory_PutDown(&copy, spot.place, spot.x, spot.y);
        SDL_Rect   area = GamePanels__GetArea(panels, &spot, kind->width, kind->height);
        // Show all of the thing that it goes into
        int       receiver = Inventory_FindReceiver(&panels->inventory, spot.place, spot.x, spot.y);
        const int below    = Inventory_FindAt(&panels->inventory, spot.place, spot.x, spot.y);
        if (below != NO_ITEM && kind->socketable) {
            HeroItem filled = panels->inventory.items[below].saved;
            if (ItemMagic_Insert(&panels->magic, panels->inventory.items[below].kind, &filled, kind,
                                 &panels->inventory.items[held].saved)) {
                receiver = below;
            }
        }
        if (receiver != NO_ITEM) {
            const InventoryItem *item  = &panels->inventory.items[receiver];
            const ItemSpot       whole = {item->saved.place, item->saved.x, item->saved.y};
            area                       = GamePanels__GetArea(panels, &whole, item->kind->width, item->kind->height);
        }
        GamePanels__Fill(&area, fits ? 0x00 : 0xC0, fits ? 0xA0 : 0x00, 0x00, 0x50);
    }
    if (held != NO_ITEM) {
        GamePanels__DrawImage(panels, Inventory_GetImage(kind, &panels->inventory.items[held].saved), x, y);
    } else {
        GamePanels__DrawItem(panels, kind, x, y);
    }
}

// The picture with a bar for the life and the name. Returns the place for the next picture.
static int GamePanels__DrawHireling(GamePanels *panels) {
    const HeroHireling *hireling = &panels->hero.hireling;
    if (!GamePanels__HasHireling(panels) || panels->left != LEFT_NONE) {
        return ALLIES_X;
    }
    int width;
    int height;
    Sprite_GetFrameSize(panels->portrait, 0, &width, &height);
    const SDL_Rect back  = {ALLIES_X, ALLIES_Y, width, LIFE_BAR_HEIGHT};
    const SDL_Rect bar   = {ALLIES_X, ALLIES_Y, (int)(width * panels->hireling_life), LIFE_BAR_HEIGHT};
    const bool     low   = panels->hireling_life < LOW_LIFE;
    const int      label = ALLIES_Y + LIFE_BAR_HEIGHT + height + 3;
    GamePanels__Fill(&back, 0x00, 0x00, 0x00, 0xC0);
    GamePanels__Fill(&bar, low ? 0xC0 : 0x20, low ? 0x20 : 0xA0, 0x20, 0xFF);
    GamePanels__DrawFrame(panels->portrait, 0, ALLIES_X, ALLIES_Y + LIFE_BAR_HEIGHT + 1);
    Label_SetText(panels->hint_labels[0], GamePanels_GetHirelingName(hireling));
    Label_Draw(panels->hint_labels[0], ALLIES_X, label);
    return ALLIES_X + SDL_max(width, Label_GetWidth(panels->hint_labels[0])) + ALLIES_X;
}

static void GamePanels__DrawAllies(GamePanels *panels) {
    int x = GamePanels__DrawHireling(panels);
    for (int i = 0; i < Skills_GetTotal(&panels->skills) && panels->left == LEFT_NONE; i++) {
        if (panels->skills.allies[i] == 0) {
            continue;
        }
        const SkillInfo *info  = &panels->skills.infos[i];
        const Sprite    *icons = GamePanels__GetIcons(panels, info->hero_class);
        if (info->id == SKILL_BONE_WALL || info->id == SKILL_BONE_PRISON) {
            continue;
        }
        char text[16];
        GamePanels__DrawFrame(icons, info->icon, x, ALLIES_Y);
        snprintf(text, sizeof(text), "x%d", panels->skills.allies[i]);
        Label_SetText(panels->hint_labels[0], text);
        Label_Draw(panels->hint_labels[0], x + ((SKILL_ICON_SIZE - Label_GetWidth(panels->hint_labels[0])) / 2),
                   ALLIES_Y + SKILL_ICON_SIZE + 2);
        x += ALLIES_PITCH;
    }
}

static void GamePanels__DrawTextButton(GamePanels *panels, const SDL_Rect *area, const char *text, bool pressed) {
    GamePanels__Fill(area, pressed ? 0x40 : 0x18, pressed ? 0x28 : 0x10, 0x08, 0xF0);
    SDL_SetRenderDrawColor(sdl_renderer, 0xC7, 0xB3, 0x77, 0xFF);
    Draw_Outline(area);
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF); // Used to clear the screen
    Label_SetText(panels->card_label, text);
    Label_Draw(panels->card_label, area->x + (area->w / 2), area->y + (area->h / 2));
}

static void GamePanels__DrawCard(GamePanels *panels) {
    static const char *const names[] = {
        [CARD_ACTION_USE] = "Use",       [CARD_ACTION_TAKE_OFF] = "Take off", [CARD_ACTION_STORE] = "Store",
        [CARD_ACTION_SELL] = "Sell",     [CARD_ACTION_DROP] = "Drop",         [CARD_ACTION_BUY] = "Buy",
        [CARD_ACTION_INSERT] = "Insert", [CARD_ACTION_CLOSE] = "Cancel"};
    CardAction actions[CARD_BUTTONS];
    const int  count = GamePanels__ListCard(panels, actions);
    const int  held  = Inventory_FindHeld(&panels->inventory);
    const int  index = held == NO_ITEM ? GamePanels__FindCardItem(panels) : held;
    for (int i = 0; i < count; i++) {
        const SDL_Rect       area = GamePanels__GetCardArea(i, count);
        const InventoryItem *item = index == NO_ITEM ? NULL : &panels->inventory.items[index];
        char                 text[32];
        snprintf(text, sizeof(text), "%s", names[actions[i]]);
        if (actions[i] == CARD_ACTION_USE && item->kind->slots != 0) {
            snprintf(text, sizeof(text), "Put on");
        } else if (actions[i] == CARD_ACTION_STORE && item->saved.place == ITEM_PLACE_STASH) {
            snprintf(text, sizeof(text), "Take");
        } else if (actions[i] == CARD_ACTION_SELL) {
            snprintf(text, sizeof(text), "Sell: %d", GamePanels__GetOffer(panels, item));
        } else if (actions[i] == CARD_ACTION_BUY) {
            const Shop     *shop = GamePanels__GetShop(panels);
            const ShopWare *ware =
                &shop->wares[GamePanels__FindWare(panels, panels->card.place.x, panels->card.place.y)];
            snprintf(text, sizeof(text), "Buy: %d", Shop_GetPrice(shop, ware->kind, ware->quantity));
        }
        GamePanels__DrawTextButton(panels, &area, text, false);
    }
}

void GamePanels_Draw(GamePanels *panels) {
    int x;
    int y;
    InputManager_GetMousePosition(&x, &y);
    const enum PanelButton hovered = GamePanels__FindButton(panels, x, y);
    const enum PanelButton pressed = panels->armed == hovered ? hovered : BUTTON_NONE;

    GamePanels__DrawAllies(panels);
    GamePanels__DrawRightPanel(panels, pressed);
    GamePanels__DrawLeftPanel(panels, pressed);
    GamePanels__DrawControl(panels, pressed);
    GamePanels__DrawItems(panels);
    GamePanels__DrawChoices(panels);
    if (panels->message_time > 0) {
        Label_Draw(panels->message_label, SCREEN_WIDTH / 2, 35);
    }

    const int  held = Inventory_FindHeld(&panels->inventory);
    CardAction actions[CARD_BUTTONS];
    if (GamePanels__ListCard(panels, actions) > 0) {
        x = panels->card.place.x;
        y = panels->card.place.y;
    }
    if (held == NO_ITEM) {
        GamePanels__DrawHints(panels, x, y);
    } else {
        GamePanels__DrawHeldItem(panels, held, x, y);
    }
    GamePanels__DrawCard(panels);
}

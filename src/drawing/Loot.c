#include "Loot.h"
#include "../audio/GameSound.h"
#include "../common/FileManager.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../common/Walker.h"
#include "Sprite.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define FRAME_TIME       40                // Milliseconds
#define LAND_TIME        (12 * FRAME_TIME) // Most images reach the ground at this frame, the others at most four away
#define DROP_RADIUS      6                 // Subtiles
#define GOLD_FRAMES      17                // Of each size of a pile, the image has several
#define MAX_RESERVATIONS 32
#define RESERVE_TIME     3000
#define OLD_AGE          60000 // Fell down long ago
#define MIN_TARGET       14    // Half the size of the area that can be clicked, small items are hard to hit

#define FALLING_SOUND 0
#define SOUND_COUNT   43

// The item tables refer to sounds by number. The numbers were matched with the names by the items that use them.
static const char *const sound_names[SOUND_COUNT] = {"FLIPPY",
                                                     "AMULET",
                                                     "BELT",
                                                     "BOOK",
                                                     "BOOTS",
                                                     "BOW",
                                                     "CAP",
                                                     "CHAINARMOR",
                                                     "CROSSBOW",
                                                     "GEM",
                                                     "GLOVES",
                                                     "GOLD",
                                                     "HELM",
                                                     "HERB",
                                                     "JAVELINS",
                                                     "KEY",
                                                     "LARGEMETALWEAPON",
                                                     "LIGHTARMOR",
                                                     "METALSHIELD",
                                                     "MONSTERBONE",
                                                     "MONSTERGUTS",
                                                     "PLATEARMOR",
                                                     "POTION",
                                                     "QUIVER",
                                                     "RARE",
                                                     "RING",
                                                     "SCROLL",
                                                     "SMALLMETALWEAPON",
                                                     "STAFF",
                                                     "SWORD",
                                                     "WAND",
                                                     "WHIP",
                                                     "WOODSHIELD",
                                                     "BOOTSCHAIN",
                                                     "BOOTSMETAL",
                                                     "GLOVESCHAIN",
                                                     "GLOVESMETAL",
                                                     "CHARM",
                                                     "JEWEL",
                                                     "RUNE",
                                                     "WOODWEAPONLARGE",
                                                     "HEAD",
                                                     "ORB"};

typedef struct GroundImage {
    char    name[16];
    Sprite *sprite; // NULL if there is no image
} GroundImage;

typedef struct GroundItem {
    const ItemKind *kind;
    Sprite         *sprite;
    HeroItem        item; // Its quantity and magic
    PathPoint       cell;
    uint32_t        age; // Milliseconds since it was dropped
    uint32_t        id;  // Zero if nobody else knows about it
} GroundItem;

// Something will be there soon
typedef struct Reservation {
    PathPoint cell;
    uint32_t  time; // Milliseconds until it is forgotten
} Reservation;

struct Loot {
    const LevelMap *map;
    const char     *palette_name;
    GroundItem     *items;
    size_t          count;
    size_t          capacity;
    GroundImage    *images;
    size_t          image_count;
    GameSound       sounds[SOUND_COUNT];
    Reservation     reservations[MAX_RESERVATIONS];
    int             next_reservation;
};

static void Loot__LoadSounds(Loot *loot) {
    DataTable *table = GameSound_LoadTable();
    for (int i = 0; i < SOUND_COUNT; i++) {
        char handle[48];
        snprintf(handle, sizeof(handle), "ESOUND_ITEM_%s", sound_names[i]);
        loot->sounds[i] = GameSound_Find(table, handle);
    }
    DataTable_Destroy(&table);
}

static void Loot__PlaySound(const Loot *loot, int sound) {
    if (sound >= 0 && sound < SOUND_COUNT) {
        GameSound_Play(&loot->sounds[sound]);
    }
}

Loot *Loot_Create(const LevelMap *map, const char *palette_name) {
    Loot *result = calloc(1, sizeof(Loot));
    FAIL_IF_NULL(result);
    result->map          = map;
    result->palette_name = palette_name;
    Loot__LoadSounds(result);
    return result;
}

void Loot_Destroy(Loot **loot) {
    if (*loot == NULL) {
        return;
    }
    for (size_t i = 0; i < (*loot)->image_count; i++) {
        if ((*loot)->images[i].sprite != NULL) {
            Sprite_Destroy(&(*loot)->images[i].sprite);
        }
    }
    free((*loot)->images);
    free((*loot)->items);
    free(*loot);
    *loot = NULL;
}

// Images are loaded when they are needed for the first time
static Sprite *Loot__GetImage(Loot *loot, const char *name) {
    for (size_t i = 0; i < loot->image_count; i++) {
        if (strcmp(loot->images[i].name, name) == 0) {
            return loot->images[i].sprite;
        }
    }
    GroundImage image = {.sprite = NULL};
    char        path[128];
    snprintf(image.name, sizeof(image.name), "%s", name);
    snprintf(path, sizeof(path), ITEM_IMAGE_PATH, name);
    if (name[0] != '\0' && FileManager_FileExists(path)) {
        image.sprite = Sprite_Create(path, loot->palette_name);
        Sprite_SetBlendMode(image.sprite, SDL_BLENDMODE_BLEND);
    } else {
        LOG_WARN("No image '%s' for an item on the ground", name);
    }
    GroundImage *images = realloc(loot->images, (loot->image_count + 1) * sizeof(GroundImage));
    FAIL_IF_NULL(images);
    loot->images                      = images;
    loot->images[loot->image_count++] = image;
    return image.sprite;
}

static bool Loot__IsTaken(const Loot *loot, PathPoint cell) {
    for (size_t i = 0; i < loot->count; i++) {
        if (abs(loot->items[i].cell.x - cell.x) < 2 && abs(loot->items[i].cell.y - cell.y) < 2) {
            return true;
        }
    }
    for (int i = 0; i < MAX_RESERVATIONS; i++) {
        const Reservation *reservation = &loot->reservations[i];
        if (reservation->time > 0 && abs(reservation->cell.x - cell.x) < 2 && abs(reservation->cell.y - cell.y) < 2) {
            return true;
        }
    }
    return false;
}

// Looks for the closest place that can be reached in a straight line, so that nothing ends up behind a wall
static PathPoint Loot__FindPlace(const Loot *loot, PathPoint center) {
    const PathGrid grid     = LevelMap_GetCollision(loot->map);
    const Walker   origin   = {.x = center.x + 0.5, .y = center.y + 0.5};
    PathPoint      result   = center;
    int            shortest = INT32_MAX;
    for (int y = -DROP_RADIUS; y <= DROP_RADIUS; y++) {
        for (int x = -DROP_RADIUS; x <= DROP_RADIUS; x++) {
            const PathPoint cell     = {center.x + x, center.y + y};
            const int       distance = (x * x) + (y * y);
            if (distance < shortest && !PathFinder_IsBlocked(&grid, cell.x, cell.y) && !Loot__IsTaken(loot, cell) &&
                Walker_IsWayFree(&origin, &grid, cell)) {
                shortest = distance;
                result   = cell;
            }
        }
    }
    return result;
}

void Loot_Add(Loot *loot, const ItemKind *kind, const HeroItem *dropped, PathPoint cell, uint32_t id, bool old) {
    if (loot->count == loot->capacity) {
        loot->capacity    = loot->capacity == 0 ? 32 : loot->capacity * 2;
        GroundItem *items = realloc(loot->items, loot->capacity * sizeof(GroundItem));
        FAIL_IF_NULL(items);
        loot->items = items;
    }
    const GroundItem item      = {.kind   = kind,
                                  .sprite = Loot__GetImage(loot, kind->ground_image),
                                  .item   = *dropped,
                                  .cell   = cell,
                                  .age    = old ? OLD_AGE : 0,
                                  .id     = id};
    loot->items[loot->count++] = item;
    for (int i = 0; i < MAX_RESERVATIONS; i++) {
        Reservation *reservation = &loot->reservations[i];
        if (reservation->cell.x == cell.x && reservation->cell.y == cell.y) {
            reservation->time = 0;
        }
    }
    if (!old) {
        Loot__PlaySound(loot, FALLING_SOUND);
    }
}

void Loot_Drop(Loot *loot, const ItemKind *kind, const HeroItem *item, double x, double y) {
    Loot_Add(loot, kind, item, Loot__FindPlace(loot, (PathPoint){(int)floor(x), (int)floor(y)}), 0, false);
}

PathPoint Loot_ReservePlace(Loot *loot, double x, double y) {
    const PathPoint cell                       = Loot__FindPlace(loot, (PathPoint){(int)floor(x), (int)floor(y)});
    loot->reservations[loot->next_reservation] = (Reservation){cell, RESERVE_TIME};
    loot->next_reservation                     = (loot->next_reservation + 1) % MAX_RESERVATIONS;
    return cell;
}

void Loot_Clear(Loot *loot) { loot->count = 0; }

int Loot_FindId(const Loot *loot, uint32_t id) {
    for (size_t i = 0; i < loot->count; i++) {
        if (loot->items[i].id == id) {
            return (int)i;
        }
    }
    return NO_LOOT;
}

uint32_t Loot_GetId(const Loot *loot, int index) { return loot->items[index].id; }

void Loot_SetQuantity(Loot *loot, int index, int quantity) { loot->items[index].item.quantity = quantity; }

void Loot_Remove(Loot *loot, int index) {
    loot->count--;
    for (size_t i = (size_t)index; i < loot->count; i++) {
        loot->items[i] = loot->items[i + 1];
    }
}

// The images of gold are those of small and larger piles, one after the other. The limits are our own choice.
static uint32_t Loot__GetFrame(const GroundItem *item) {
    static const int limits[] = {20, 100, 500};
    const uint32_t   count    = Sprite_GetFrameCount(item->sprite);
    const uint32_t   sizes    = strcmp(item->kind->code, "gld") == 0 ? SDL_max(count / GOLD_FRAMES, 1U) : 1;
    const uint32_t   frames   = count / sizes;
    uint32_t         size     = 0;
    while (size + 1 < sizes && size < SDL_arraysize(limits) && item->item.quantity >= limits[size]) {
        size++;
    }
    return (size * frames) + SDL_min(item->age / FRAME_TIME, frames - 1);
}

void Loot_Update(Loot *loot, uint64_t delta) {
    for (int i = 0; i < MAX_RESERVATIONS; i++) {
        loot->reservations[i].time -= SDL_min(loot->reservations[i].time, (uint32_t)delta);
    }
    for (size_t i = 0; i < loot->count; i++) {
        GroundItem *item    = &loot->items[i];
        const bool  falling = item->age < LAND_TIME;
        // Stop counting long after the end of the animation
        item->age = SDL_min(item->age + (uint32_t)delta, (uint32_t)OLD_AGE);
        if (falling && item->age >= LAND_TIME && item->kind->sound != FALLING_SOUND) {
            Loot__PlaySound(loot, item->kind->sound);
        }
    }
}

static void Loot__Draw(void *context, int screen_x, int screen_y) {
    const GroundItem *item = context;
    if (item->sprite != NULL) {
        Sprite_Draw(item->sprite, Loot__GetFrame(item), screen_x, screen_y);
    }
}

size_t Loot_GetCount(const Loot *loot) { return loot->count; }

void Loot_GetMapObjects(Loot *loot, MapObject *result) {
    for (size_t i = 0; i < loot->count; i++) {
        GroundItem *item = &loot->items[i];
        result[i]        = (MapObject){item->cell.x + 0.5, item->cell.y + 0.5, Loot__Draw, item, false, NULL};
    }
}

int Loot_FindAt(const Loot *loot, int world_x, int world_y) {
    int    result   = NO_LOOT;
    double shortest = 0;
    for (size_t i = 0; i < loot->count; i++) {
        const GroundItem *item   = &loot->items[i];
        int               width  = 0;
        int               height = 0;
        double            x;
        double            y;
        LevelMap_SubtileToWorld(item->cell.x + 0.5, item->cell.y + 0.5, &x, &y);
        if (item->sprite != NULL) {
            Sprite_GetFrameSize(item->sprite, Loot__GetFrame(item), &width, &height);
        }
        const double distance_x = fabs(world_x - x);
        const double distance_y = fabs(world_y - (y - (height / 2.0)));
        if (distance_x <= SDL_max(width / 2, MIN_TARGET) && distance_y <= SDL_max(height / 2, MIN_TARGET) &&
            (result == NO_LOOT || distance_x + distance_y < shortest)) {
            shortest = distance_x + distance_y;
            result   = (int)i;
        }
    }
    return result;
}

const ItemKind *Loot_GetKind(const Loot *loot, int index) { return loot->items[index].kind; }

const HeroItem *Loot_GetItem(const Loot *loot, int index) { return &loot->items[index].item; }

PathPoint Loot_GetCell(const Loot *loot, int index) { return loot->items[index].cell; }

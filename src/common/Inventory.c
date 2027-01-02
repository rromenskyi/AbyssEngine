#include "Inventory.h"
#include <string.h>

static const int place_columns[ITEM_PLACE_COUNT] = {
    [ITEM_PLACE_HAND]       = 1,
    [ITEM_PLACE_BACKPACK]   = BACKPACK_COLUMNS,
    [ITEM_PLACE_STASH]      = STASH_COLUMNS,
    [ITEM_PLACE_BELT]       = BELT_COLUMNS,
    [ITEM_PLACE_EQUIPMENT]  = EQUIPMENT_SLOT_COUNT,
    [ITEM_PLACE_SECOND_SET] = EQUIPMENT_SLOT_COUNT,
    [ITEM_PLACE_HIRELING]   = EQUIPMENT_SLOT_COUNT,
    [ITEM_PLACE_CUBE]       = CUBE_COLUMNS,
};
static const int place_rows[ITEM_PLACE_COUNT] = {
    [ITEM_PLACE_HAND] = 1,           [ITEM_PLACE_BACKPACK] = BACKPACK_ROWS,
    [ITEM_PLACE_STASH] = STASH_ROWS, [ITEM_PLACE_BELT] = 1,
    [ITEM_PLACE_EQUIPMENT] = 1,      [ITEM_PLACE_SECOND_SET] = 1,
    [ITEM_PLACE_HIRELING] = 1,       [ITEM_PLACE_CUBE] = CUBE_ROWS,
};

static bool Inventory__IsGrid(ItemPlace place) {
    return place == ITEM_PLACE_BACKPACK || place == ITEM_PLACE_STASH || place == ITEM_PLACE_CUBE;
}

static bool Inventory__IsArm(int slot) { return slot == EQUIPMENT_SLOT_RIGHT_ARM || slot == EQUIPMENT_SLOT_LEFT_ARM; }

// Nobody uses what is made for a class, except for the bows of Amazons, which rogues know
bool Inventory_IsForHireling(HirelingKind hireling, const ItemKind *kind, int slot) {
    const bool common = kind->hero_class == HERO_CLASS_COUNT;
    if (slot == EQUIPMENT_SLOT_HEAD || slot == EQUIPMENT_SLOT_TORSO) {
        return common;
    }
    if (slot == EQUIPMENT_SLOT_LEFT_ARM) {
        return common && hireling >= HIRELING_KIND_WOLF_FIRE && hireling <= HIRELING_KIND_WOLF_LIGHTNING &&
               !kind->weapon && !kind->quiver;
    }
    if (slot != EQUIPMENT_SLOT_RIGHT_ARM || !kind->weapon) {
        return false;
    }
    if (hireling <= HIRELING_KIND_COLD) {
        return strcmp(kind->ammunition, "bowq") == 0;
    }
    if (hireling <= HIRELING_KIND_AIM) {
        return common && (strcmp(kind->type, "spea") == 0 || strcmp(kind->type, "pole") == 0);
    }
    return common && strcmp(kind->type, "swor") == 0 && !kind->two_handed;
}

static bool Inventory__Fits(const Inventory *inventory, const ItemKind *kind, ItemPlace place, int x, int y) {
    const int width  = Inventory__IsGrid(place) ? kind->width : 1;
    const int height = Inventory__IsGrid(place) ? kind->height : 1;
    if (x < 0 || y < 0 || x > place_columns[place] - width || y > place_rows[place] - height) {
        return false;
    }
    if (place == ITEM_PLACE_CUBE && strcmp(kind->code, CUBE_CODE) == 0) {
        return false; // Not into itself
    }
    if (place == ITEM_PLACE_BELT) {
        return kind->beltable && kind->width == 1 && kind->height == 1;
    }
    if ((place == ITEM_PLACE_SECOND_SET && !Inventory__IsArm(x)) ||
        (place == ITEM_PLACE_HIRELING && !Inventory_IsForHireling(inventory->hireling, kind, x))) {
        return false;
    }
    return Inventory__IsGrid(place) || place == ITEM_PLACE_HAND || (kind->slots & (1U << x)) != 0;
}

// TODO: Barbarians and assassins can use two weapons at once
static bool Inventory__CanHoldBoth(const ItemKind *a, const ItemKind *b) {
    if (a->quiver || b->quiver) {
        const ItemKind *quiver = a->quiver ? a : b;
        const ItemKind *weapon = a->quiver ? b : a;
        return weapon->weapon && strcmp(weapon->ammunition, quiver->type) == 0;
    }
    return a->weapon != b->weapon && !a->two_handed && !b->two_handed;
}

static bool Inventory__IsInTheWay(const InventoryItem *item, const ItemKind *kind, ItemPlace place, int x, int y) {
    const HeroItem *other = &item->saved;
    if (other->place != place) {
        return false;
    }
    if (Inventory__IsGrid(place)) {
        return x < other->x + item->kind->width && other->x < x + kind->width && y < other->y + item->kind->height &&
               other->y < y + kind->height;
    }
    if (other->x == x) {
        return true;
    }
    const bool both_arms = (place == ITEM_PLACE_EQUIPMENT || place == ITEM_PLACE_SECOND_SET) && Inventory__IsArm(x) &&
                           Inventory__IsArm(other->x);
    return both_arms && !Inventory__CanHoldBoth(item->kind, kind);
}

// Returns the number of items in the way and stores the last one
static int Inventory__CountInTheWay(const Inventory *inventory, const ItemKind *kind, ItemPlace place, int x, int y,
                                    int *index) {
    int result = 0;
    for (int i = 0; i < inventory->count; i++) {
        if (Inventory__IsInTheWay(&inventory->items[i], kind, place, x, y)) {
            *index = i;
            result++;
        }
    }
    return result;
}

int Inventory_FindAt(const Inventory *inventory, ItemPlace place, int x, int y) {
    for (int i = 0; i < inventory->count; i++) {
        const InventoryItem *item   = &inventory->items[i];
        const int            width  = Inventory__IsGrid(place) ? item->kind->width : 1;
        const int            height = Inventory__IsGrid(place) ? item->kind->height : 1;
        if (item->saved.place == place && x >= item->saved.x && x < item->saved.x + width && y >= item->saved.y &&
            y < item->saved.y + height) {
            return i;
        }
    }
    return NO_ITEM;
}

int Inventory_FindHeld(const Inventory *inventory) { return Inventory_FindAt(inventory, ITEM_PLACE_HAND, 0, 0); }

static void Inventory__Move(InventoryItem *item, ItemPlace place, int x, int y) {
    item->saved.place = place;
    item->saved.x     = x;
    item->saved.y     = y;
}

bool Inventory_PickUp(Inventory *inventory, int index) {
    if (index < 0 || index >= inventory->count || Inventory_FindHeld(inventory) != NO_ITEM) {
        return false;
    }
    Inventory__Move(&inventory->items[index], ITEM_PLACE_HAND, 0, 0);
    return true;
}

static bool Inventory__IsBookFor(const ItemKind *book, const ItemKind *scroll) {
    return (strcmp(book->code, "tbk") == 0 && strcmp(scroll->code, "tsc") == 0) ||
           (strcmp(book->code, "ibk") == 0 && strcmp(scroll->code, "isc") == 0);
}

// Moves as much as possible from one stack to another. Returns false if nothing was moved.
static bool Inventory__Join(Inventory *inventory, int from, int to) {
    InventoryItem *source = &inventory->items[from];
    InventoryItem *target = &inventory->items[to];
    const int      room   = target->kind->max_stack - target->saved.quantity;
    if (room <= 0) {
        return false;
    }
    if (Inventory__IsBookFor(target->kind, source->kind)) {
        target->saved.quantity++;
        Inventory_Remove(inventory, from);
        return true;
    }
    if (target->kind != source->kind) {
        return false;
    }
    const int moved         = source->saved.quantity < room ? source->saved.quantity : room;
    target->saved.quantity += moved;
    source->saved.quantity -= moved;
    if (source->saved.quantity <= 0) {
        Inventory_Remove(inventory, from);
    }
    return true;
}

const char *Inventory_GetImage(const ItemKind *kind, const HeroItem *item) {
    if (kind->variant_count == 0 || item->quality == ITEM_QUALITY_NORMAL) {
        return kind->image;
    }
    uint32_t hash = 2166136261U;
    for (int i = 0; i < item->property_count; i++) {
        const int fields[] = {(int)item->properties[i].stat, item->properties[i].value};
        for (int k = 0; k < 2; k++) {
            hash = (hash ^ (uint32_t)fields[k]) * 16777619U;
        }
    }
    return kind->variants[(hash >> 8) % (uint32_t)kind->variant_count];
}

bool Inventory_AddToBook(Inventory *inventory, const ItemKind *kind) {
    for (int i = 0; i < inventory->count; i++) {
        InventoryItem *book = &inventory->items[i];
        if (book->saved.place == ITEM_PLACE_BACKPACK && Inventory__IsBookFor(book->kind, kind) &&
            book->saved.quantity < book->kind->max_stack) {
            book->saved.quantity++;
            return true;
        }
    }
    return false;
}

int Inventory_FindReceiver(const Inventory *inventory, ItemPlace place, int x, int y) {
    const int held  = Inventory_FindHeld(inventory);
    int       other = NO_ITEM;
    if (held == NO_ITEM || place == ITEM_PLACE_HAND ||
        !Inventory__Fits(inventory, inventory->items[held].kind, place, x, y) ||
        Inventory__CountInTheWay(inventory, inventory->items[held].kind, place, x, y, &other) != 1) {
        return NO_ITEM;
    }
    Inventory copy = *inventory; // Joining changes it
    return Inventory__Join(&copy, held, other) ? other : NO_ITEM;
}

bool Inventory_PutDown(Inventory *inventory, ItemPlace place, int x, int y) {
    const int held = Inventory_FindHeld(inventory);
    if (held == NO_ITEM || place == ITEM_PLACE_HAND ||
        !Inventory__Fits(inventory, inventory->items[held].kind, place, x, y)) {
        return false;
    }
    int       other = NO_ITEM;
    const int count = Inventory__CountInTheWay(inventory, inventory->items[held].kind, place, x, y, &other);
    if (count > 1) {
        return false;
    }
    if (count == 1 && Inventory__Join(inventory, held, other)) {
        return true;
    }
    Inventory__Move(&inventory->items[held], place, x, y);
    if (count == 1) {
        Inventory__Move(&inventory->items[other], ITEM_PLACE_HAND, 0, 0);
    }
    return true;
}

static bool Inventory__AddAt(Inventory *inventory, const ItemKind *kind, const HeroItem *item, ItemPlace place, int x,
                             int y) {
    int other;
    if (!Inventory__Fits(inventory, kind, place, x, y) ||
        Inventory__CountInTheWay(inventory, kind, place, x, y, &other) > 0) {
        return false;
    }
    InventoryItem *added = &inventory->items[inventory->count++];
    added->kind          = kind;
    added->saved         = *item;
    Inventory__Move(added, place, x, y);
    return true;
}

static bool Inventory__AddAnywhere(Inventory *inventory, const ItemKind *kind, const HeroItem *item, ItemPlace place) {
    for (int y = 0; y < place_rows[place]; y++) {
        for (int x = 0; x < place_columns[place]; x++) {
            if (Inventory__AddAt(inventory, kind, item, place, x, y)) {
                return true;
            }
        }
    }
    return false;
}

bool Inventory_Add(Inventory *inventory, const ItemKind *kind, const HeroItem *item) {
    if (inventory->count >= HERO_ITEMS_MAX) {
        return false;
    }
    return Inventory__AddAt(inventory, kind, item, item->place, item->x, item->y) ||
           (kind->prefers_belt && Inventory__AddAnywhere(inventory, kind, item, ITEM_PLACE_BELT)) ||
           Inventory__AddAnywhere(inventory, kind, item, ITEM_PLACE_BACKPACK) ||
           Inventory__AddAnywhere(inventory, kind, item, ITEM_PLACE_STASH);
}

bool Inventory_Hold(Inventory *inventory, const ItemKind *kind, const HeroItem *item) {
    HeroItem held = *item;
    held.place    = ITEM_PLACE_HAND;
    held.x        = 0;
    held.y        = 0;
    return Inventory_FindHeld(inventory) == NO_ITEM && Inventory_Add(inventory, kind, &held);
}

bool Inventory_Carry(Inventory *inventory, const ItemKind *kind, const HeroItem *item) {
    return inventory->count < HERO_ITEMS_MAX &&
           ((kind->prefers_belt && Inventory__AddAnywhere(inventory, kind, item, ITEM_PLACE_BELT)) ||
            Inventory__AddAnywhere(inventory, kind, item, ITEM_PLACE_BACKPACK));
}

bool Inventory_Equip(Inventory *inventory, int index) {
    if (index < 0 || index >= inventory->count || inventory->items[index].saved.place == ITEM_PLACE_EQUIPMENT) {
        return false;
    }
    const InventoryItem item   = inventory->items[index];
    int                 slot   = NO_ITEM;
    int                 fewest = 0;
    int                 other  = NO_ITEM;
    for (int i = 0; i < EQUIPMENT_SLOT_COUNT; i++) {
        const int count = Inventory__CountInTheWay(inventory, item.kind, ITEM_PLACE_EQUIPMENT, i, 0, &other);
        if (Inventory__Fits(inventory, item.kind, ITEM_PLACE_EQUIPMENT, i, 0) && (slot == NO_ITEM || count < fewest)) {
            slot   = i;
            fewest = count;
        }
    }
    if (slot == NO_ITEM) {
        return false;
    }

    Inventory     copy = *inventory;
    InventoryItem worn[2]; // A two-handed weapon may replace a weapon and a shield
    int           worn_count = 0;
    Inventory_Remove(&copy, index);
    while (worn_count < 2 && Inventory__CountInTheWay(&copy, item.kind, ITEM_PLACE_EQUIPMENT, slot, 0, &other) > 0) {
        worn[worn_count++] = copy.items[other];
        Inventory_Remove(&copy, other);
    }
    if (!Inventory__AddAt(&copy, item.kind, &item.saved, ITEM_PLACE_EQUIPMENT, slot, 0)) {
        return false;
    }
    for (int i = 0; i < worn_count; i++) {
        const InventoryItem *old = &worn[i];
        if (!Inventory__AddAt(&copy, old->kind, &old->saved, item.saved.place, item.saved.x, item.saved.y) &&
            !Inventory__AddAnywhere(&copy, old->kind, &old->saved, ITEM_PLACE_BACKPACK)) {
            return false;
        }
    }
    *inventory = copy;
    return true;
}

void Inventory_SwapSets(Inventory *inventory) {
    for (int i = 0; i < inventory->count; i++) {
        HeroItem *item = &inventory->items[i].saved;
        if (item->place == ITEM_PLACE_SECOND_SET) {
            item->place = ITEM_PLACE_EQUIPMENT;
        } else if (item->place == ITEM_PLACE_EQUIPMENT && Inventory__IsArm(item->x)) {
            item->place = ITEM_PLACE_SECOND_SET;
        }
    }
}

const ItemKind *Inventory_GetLauncher(const Inventory *inventory) {
    for (int i = 0; i < inventory->count; i++) {
        const InventoryItem *item = &inventory->items[i];
        if (item->saved.place == ITEM_PLACE_EQUIPMENT && item->kind->weapon && item->kind->ammunition[0] != '\0') {
            return item->kind;
        }
    }
    return NULL;
}

static int Inventory__FindQuiver(const Inventory *inventory, const char *type, ItemPlace place) {
    for (int i = 0; i < inventory->count; i++) {
        const InventoryItem *item = &inventory->items[i];
        if (item->saved.place == place && item->kind->quiver && strcmp(item->kind->type, type) == 0 &&
            (place == ITEM_PLACE_EQUIPMENT || item->saved.quantity > 0)) {
            return i;
        }
    }
    return NO_ITEM;
}

bool Inventory_Reload(Inventory *inventory) {
    const ItemKind *launcher = Inventory_GetLauncher(inventory);
    if (launcher == NULL) {
        return false;
    }
    const int used = Inventory__FindQuiver(inventory, launcher->ammunition, ITEM_PLACE_EQUIPMENT);
    if (used != NO_ITEM && inventory->items[used].saved.quantity > 0) {
        return true;
    }
    Inventory_Remove(inventory, used); // Empty
    return Inventory_Equip(inventory, Inventory__FindQuiver(inventory, launcher->ammunition, ITEM_PLACE_BACKPACK));
}

bool Inventory_UseAmmunition(Inventory *inventory) {
    if (!Inventory_Reload(inventory)) {
        return false;
    }
    const ItemKind *launcher = Inventory_GetLauncher(inventory);
    const int       used     = Inventory__FindQuiver(inventory, launcher->ammunition, ITEM_PLACE_EQUIPMENT);
    inventory->items[used].saved.quantity--;
    Inventory_Reload(inventory);
    return true;
}

int Inventory_FindThrown(const Inventory *inventory) {
    for (int i = 0; i < inventory->count; i++) {
        const InventoryItem *item = &inventory->items[i];
        if (item->saved.place == ITEM_PLACE_EQUIPMENT && item->kind->missile > 0 && item->saved.quantity > 0) {
            return i;
        }
    }
    return NO_ITEM;
}

void Inventory_Throw(Inventory *inventory) {
    const int index = Inventory_FindThrown(inventory);
    if (index == NO_ITEM || --inventory->items[index].saved.quantity > 0) {
        return;
    }
    const ItemKind *kind = inventory->items[index].kind;
    Inventory_Remove(inventory, index);
    for (int i = 0; i < inventory->count; i++) {
        const InventoryItem *item = &inventory->items[i];
        if (item->kind == kind && item->saved.place == ITEM_PLACE_BACKPACK && item->saved.quantity > 0) {
            Inventory_Equip(inventory, i);
            return;
        }
    }
}

void Inventory_Remove(Inventory *inventory, int index) {
    if (index < 0 || index >= inventory->count) {
        return;
    }
    inventory->count--;
    for (int i = index; i < inventory->count; i++) {
        inventory->items[i] = inventory->items[i + 1];
    }
}

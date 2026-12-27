#ifndef ABYSS_ITEM_PROPERTIES_H
#define ABYSS_ITEM_PROPERTIES_H

#include <stddef.h>

// What magic items can change
typedef enum ItemStat {
    ITEM_STAT_STRENGTH,
    ITEM_STAT_DEXTERITY,
    ITEM_STAT_VITALITY,
    ITEM_STAT_ENERGY,
    ITEM_STAT_LIFE,
    ITEM_STAT_MANA,
    ITEM_STAT_STAMINA,
    ITEM_STAT_DEFENSE,
    ITEM_STAT_DEFENSE_PERCENT, // Of this item
    ITEM_STAT_ATTACK,
    ITEM_STAT_ATTACK_PERCENT,
    ITEM_STAT_DAMAGE_PERCENT,
    ITEM_STAT_MIN_DAMAGE,
    ITEM_STAT_MAX_DAMAGE,
    ITEM_STAT_MIN_FIRE,
    ITEM_STAT_MAX_FIRE,
    ITEM_STAT_MIN_COLD,
    ITEM_STAT_MAX_COLD,
    ITEM_STAT_COLD_TIME, // In ticks
    ITEM_STAT_MIN_LIGHTNING,
    ITEM_STAT_MAX_LIGHTNING,
    ITEM_STAT_FIRE_RESISTANCE,
    ITEM_STAT_COLD_RESISTANCE,
    ITEM_STAT_LIGHTNING_RESISTANCE,
    ITEM_STAT_POISON_RESISTANCE,
    ITEM_STAT_ALL_RESISTANCES,
    ITEM_STAT_LIFE_STEAL, // Percent of the damage
    ITEM_STAT_MANA_STEAL,
    ITEM_STAT_MANA_PER_KILL,
    ITEM_STAT_LIFE_RECOVERY,
    ITEM_STAT_MANA_RECOVERY,
    ITEM_STAT_ATTACK_SPEED,
    ITEM_STAT_WALK_SPEED,
    ITEM_STAT_MAGIC_FIND,
    ITEM_STAT_GOLD_FIND,
    ITEM_STAT_DAMAGE_REDUCTION,
    ITEM_STAT_MAGIC_REDUCTION,
    ITEM_STAT_COUNT
} ItemStat;

typedef struct ItemProperty {
    ItemStat stat;
    int      value;
} ItemProperty;

const char *ItemStat_GetCode(ItemStat stat); // As in the tables of the game
ItemStat    ItemStat_Find(const char *code); // Returns ITEM_STAT_COUNT for everything that does not work yet
void        ItemProperty_Describe(const ItemProperty *property, char *text, size_t size); // May be empty

#endif // ABYSS_ITEM_PROPERTIES_H

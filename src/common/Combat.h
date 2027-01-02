#ifndef ABYSS_COMBAT_H
#define ABYSS_COMBAT_H

#include <stdbool.h>
#include <stdint.h>

// What decides a fight, for heroes and monsters alike
typedef struct Fighter {
    int level;
    int attack_rating;
    int min_chance; // Percent of blows that always hit, zero for the usual minimum
    int defense;
    int min_damage;
    int max_damage;
    int block;          // Chance to stop a blow, in percent
    int dodge;          // Chance to avoid a blow, in percent
    int avoid;          // The same for missiles
    int thorns;         // What a blow costs the attacker
    int thorns_percent; // The same as a part of its damage
    int melee_defense;  // Further defense against blows, and against missiles
    int missile_defense;
} Fighter;

typedef enum Element {
    ELEMENT_PHYSICAL,
    ELEMENT_FIRE,
    ELEMENT_COLD,
    ELEMENT_LIGHTNING,
    ELEMENT_MAGIC,
    ELEMENT_POISON,
    ELEMENT_COUNT
} Element;

// A blow, an arrow or a spell on its way to a target
typedef struct Hit {
    Fighter fighter;
    bool    weapon;             // Adds the damage of the fighter, but may miss. Everything else always hits
    double  min[ELEMENT_COUNT]; // Further damage
    double  max[ELEMENT_COUNT];
    Element weapon_element; // What the damage of the weapon turns into
    int     critical;       // Chance to double the damage of the weapon, in percent
    int     chill;          // Milliseconds the target is slow
    int     stun;           // Milliseconds the target cannot move
    double  push;           // How far the target is thrown back, in subtiles
    int     pierce;         // Chance that a missile goes on, in percent
    int     jumps;          // How many further targets lightning goes to
    int     split;          // How many new missiles come out of one that ends
    int     poison_time;    // Milliseconds in which the poison does its damage, zero for the usual time
    int     convert;        // Chance that the target changes sides for a while, in percent
    int     convert_time;
    int     life_steal; // Of the damage of a blow, in percent
    int     mana_steal;
    bool    undead_only;
    int     undead_damage; // Percent that are added to the damage of the weapon against the undead
    int     undead_attack;
    int     demon_damage; // The same for demons
    int     demon_attack;
    bool    far;    // Of a missile, crushing blows are weaker then
    int     crush;  // Chance to take a part of the life that is left, in percent
    int     wounds; // Chance that the target bleeds, in percent
    int     blind;  // Chance that it sees nobody, in percent
    int     scare;  // Chance that it runs away, in percent
    int     freeze; // Chance that it cannot move for a moment, in percent
    bool    ignores_defense;
    int     defense_cut; // Percent of the defense that does not help
} Hit;

uint32_t Combat_Random(uint32_t *state, uint32_t limit);                      // Below the limit, which is not zero
int      Combat_GetHitChance(const Fighter *attacker, const Fighter *target); // In percent
int      Combat_Strike(const Fighter *attacker, const Fighter *target, uint32_t *random); // The damage, zero if missed

// The poison that does its work later. Only for hits that did not miss.
double Combat_GetPoison(const Hit *hit, const int resistances[ELEMENT_COUNT], uint32_t *random);

// The damage after the resistances of the target, without poison, which are in percent. Zero if it missed.
double Combat_Hit(const Hit *hit, const Fighter *target, const int resistances[ELEMENT_COUNT], uint32_t *random);

bool Combat_IsStaggering(int damage, int max_life); // Whether a hit interrupts the target

// Heroes learn less from monsters far below their level
int Combat_ScaleExperience(int experience, int hero_level, int monster_level);

// How much the attributes of a hero add to the damage of a weapon. The bonuses say how useful each attribute is for the
// weapon, in percent.
typedef struct AttributeDamage {
    int percent;
    int min; // Added after the percentage, so that weak weapons get better, too
    int max;
} AttributeDamage;

AttributeDamage Combat_GetAttributeDamage(int strength, int strength_bonus, int dexterity, int dexterity_bonus);

#endif // ABYSS_COMBAT_H

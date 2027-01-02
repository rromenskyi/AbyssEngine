#ifndef ABYSS_MONSTERS_H
#define ABYSS_MONSTERS_H

#include "../common/Combat.h"
#include "../common/HeroSave.h"
#include "../common/MonsterRecord.h"
#include "../common/Skills.h"
#include "Character.h"
#include "LevelMap.h"

#define MONSTERS_MAX_ALLIES 24

// Called for each monster that dies
typedef void (*MonsterKillCallback)(void *context, int monster);

// The monsters of a level. They are referred to by index, or by NOBODY.
typedef struct Monsters Monsters;

// Spreads the monsters of a level over its parts that can be reached from the start
Monsters *Monsters_Create(const LevelMap *map, int level_id, PathPoint start, const char *palette_name, uint32_t seed,
                          Difficulty difficulty);
void      Monsters_Destroy(Monsters **monsters);

// A hero that monsters may attack
typedef struct MonsterTarget {
    const Fighter *fighter; // NULL if the hero cannot be attacked now
    double         x;       // In subtiles
    double         y;
    int            damage; // Done to the hero in the update
} MonsterTarget;

// The monsters go for the closest one. The first target is the hero at this computer, the others only matter if there
// are several players.
void Monsters_Update(Monsters *monsters, uint64_t delta, MonsterTarget *targets, int target_count);

// If another player controls the monsters, they only do what the records say, and everything that is done to them here
// becomes an order for that player. Nobody dies before a record says so. Allies of the hero stay under control.
void Monsters_SetRemote(Monsters *monsters, bool remote);
bool Monsters_IsRemote(const Monsters *monsters);
bool Monsters_TakeOrder(Monsters *monsters, MonsterOrder *order); // Returns false if there are no more
void Monsters_Obey(Monsters *monsters, const MonsterOrder *order, MonsterKillCallback on_kill, void *context);

// Writes those that have changed since the last call, returns how many. All have changed after taking control.
int Monsters_CollectChanges(Monsters *monsters, MonsterRecord *result, int max);

// Returns true if the monster died because of that, which is no news if the state is an old one
bool Monsters_ApplyRecord(Monsters *monsters, const MonsterRecord *record, bool old);

// Adds a monster with its own name, as listed in the table of unique monsters, and its companions. It waits around
// its home, or far away from the start if that is NULL.
// Hides a monster as if it had never been there, until it is called
void Monsters_Hide(Monsters *monsters, int index);
void Monsters_Show(Monsters *monsters, int index);           // Only if it is hidden and nobody else controls them
bool Monsters_IsAsleep(const Monsters *monsters, int index); // Hidden and never called

void Monsters_AddMachine(Monsters *monsters, const char *name, PathPoint cell); // A catapult, by its class
int  Monsters_AddUnique(Monsters *monsters, const char *name, PathPoint start, const PathPoint *home);

// Adds Blood Raven at her place. She shoots, walks around and calls the dead out of their graves, who die with her.
// Returns her index or NOBODY.
int Monsters_AddBoss(Monsters *monsters, const char *name, PathPoint home);

int Monsters_CountAlive(const Monsters *monsters);

size_t      Monsters_GetCount(const Monsters *monsters);
void        Monsters_GetMapObjects(Monsters *monsters, MapObject *result);                  // Has room for all of them
int         Monsters_FindAt(Monsters *monsters, int world_x, int world_y);                  // Only finds those alive
int         Monsters_FindNear(const Monsters *monsters, double x, double y, double radius); // The closest one alive
const char *Monsters_GetName(const Monsters *monsters, int index);
bool        Monsters_IsUnique(const Monsters *monsters, int index);
bool        Monsters_IsAlive(const Monsters *monsters, int index);
double      Monsters_GetLife(const Monsters *monsters, int index); // Between 0 and 1
int         Monsters_GetLevel(const Monsters *monsters, int index);
const char *Monsters_GetTreasure(const Monsters *monsters, int index); // Name of its treasure class
int         Monsters_GetExperience(const Monsters *monsters, int index);
void        Monsters_GetPosition(const Monsters *monsters, int index, double *x, double *y); // In subtiles

// Something a monster shoots at the hero, in subtiles
typedef struct MonsterShot {
    double x;
    double y;
    double direction_x;
    double direction_y;
    int    damage;  // Zero if it misses
    int    missile; // Its number in the table of missiles, or zero for the fire of shamans
} MonsterShot;

bool Monsters_TakeShot(Monsters    *monsters,
                       MonsterShot *shot);     // Returns false if there are no more since the last update
int  Monsters_TakePierced(Monsters *monsters); // Killed by thorns or allies since the last update, or NOBODY
bool Monsters_WasRaised(const Monsters *monsters,
                        int             index); // It was dead before or was called, so there is nothing to gain

// Lasting effects of skills. A new curse replaces the old one.
typedef enum Curse {
    CURSE_NONE,
    CURSE_AMPLIFY,      // Takes more damage of weapons, the amount is in percent
    CURSE_WEAKEN,       // Does less damage
    CURSE_CLOAK,        // Sees nobody and has less defense
    CURSE_SIGHT,        // Less defense
    CURSE_BLIND,        // Sees only what is very close
    CURSE_MAIDEN,       // Its blows hurt itself
    CURSE_LIFE_TAP,     // Blows of the hero heal the hero
    CURSE_CONFUSE,      // Attacks other monsters
    CURSE_ATTRACT,      // Other monsters attack it
    CURSE_DECREPIFY,    // Slow, weak and easily hurt
    CURSE_LOWER_RESIST, // Of all elements
    CURSE_TAUNT,        // Weak, but comes closer
    CURSE_BATTLE_CRY,   // Weak and with less defense
    CURSE_CONVERT,      // Fights for the hero for a while
    CURSE_FREEZE,       // Slow
    CURSE_CONVICTION,   // Less defense and resistance
    CURSE_COUNT
} Curse;

// A circle on the map, in subtiles
typedef struct Circle {
    double x;
    double y;
    double radius;
} Circle;

// Returns the damage, which is zero if it missed. Check with Monsters_IsAlive whether the monster died.
double Monsters_Hit(Monsters *monsters, int index, const Hit *hit);

// Hits all monsters in the circle except for one, which may be NOBODY. Walls protect them.
void Monsters_HitAll(Monsters *monsters, Circle circle, int except, const Hit *hit, MonsterKillCallback on_kill,
                     void *context);
void Monsters_Drain(Monsters *monsters, Circle circle, int percent); // Of the life they still have, never kills
void Monsters_Scare(Monsters *monsters, Circle circle, int milliseconds);
void Monsters_Curse(Monsters *monsters, Circle circle, Curse curse, int percent, int milliseconds);

// Auras do not replace curses
void   Monsters_Touch(Monsters *monsters, Circle circle, Curse aura, int percent, int milliseconds);
double Monsters_TakeHealing(Monsters *monsters); // What Life Tap gave since the last time

// Uses up the closest dead monster in the circle. Returns NOBODY if there is none.
int Monsters_FindCorpse(const Monsters *monsters, Circle circle); // The same without taking it
int Monsters_TakeCorpse(Monsters *monsters, Circle circle);
int Monsters_GetMaxLife(const Monsters *monsters, int index);

// Those who fight for the hero are not counted by the other functions. The place has a radius if a corpse is needed.
// Returns false if there is none. When there are too many, the oldest one leaves.
// The image of the hero is only used by shadows
bool Monsters_Summon(Monsters *monsters, const Summon *summon, Circle place, const Character *hero);

// Something that an ally shoots. The direction is in subtiles.
typedef struct AllyShot {
    SummonShot kind;
    int        count;
    Hit        hit;
    double     x;
    double     y;
    double     direction_x;
    double     direction_y;
} AllyShot;

bool Monsters_TakeAllyShot(Monsters *monsters, AllyShot *shot);          // Returns false if there is none left
void Monsters_MoveAllies(Monsters *from, Monsters *to, PathPoint place); // To another level
// The same for a map that continues the old one, where nobody notices the change. Places there are smaller by x and y.
void   Monsters_ShiftAllies(Monsters *from, Monsters *to, PathPoint place, int x, int y);
void   Monsters_Animate(Monsters *monsters, uint64_t delta);           // For a map that is only seen from another one
void   Monsters_ImproveAlly(Monsters *monsters, const Summon *summon); // The first one of that skill
void   Monsters_HealAlly(Monsters *monsters, int skill, double life);  // By so many points
void   Monsters_DismissAllies(Monsters *monsters);
int    Monsters_GetAllyCount(const Monsters *monsters);
int    Monsters_CountAllies(const Monsters *monsters, int skill); // Called by the skill with this id
double Monsters_GetAllyLife(const Monsters *monsters, int skill); // Of the first one, between 0 and 1. Zero if none
bool   Monsters_GetAllyPosition(const Monsters *monsters, int index, double *x, double *y); // False if it is dying

// Those who fight for other players. They are only images here, but monsters may attack them.
int  Monsters_CollectAllies(const Monsters *monsters, AllyRecord result[ALLY_RECORDS_MAX]); // The own ones
void Monsters_SetGuests(Monsters *monsters, int player, const AllyRecord *records, int count, const Character *hero);
void Monsters_DismissGuests(Monsters *monsters, int player);

// What monsters did to a guest, its player has to know
typedef struct GuestWound {
    int player;
    int number;
    int damage;
} GuestWound;

bool Monsters_TakeWound(Monsters *monsters, GuestWound *wound); // Returns false if there are no more
void Monsters_HurtAlly(Monsters *monsters, int number, int damage);

// Shots that are aimed at the hero may meet an ally. Returns false if there is none.
bool Monsters_HurtAllyAt(Monsters *monsters, double x, double y, double radius, int damage);

size_t Monsters_GetObjectCount(const Monsters *monsters); // Of everybody

// How much light somebody gives, in the units of the table. The index goes up to the number of objects.
int Monsters_GetLight(const Monsters *monsters, int index, double *x, double *y);

#endif // ABYSS_MONSTERS_H

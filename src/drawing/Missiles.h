#ifndef ABYSS_MISSILES_H
#define ABYSS_MISSILES_H

#include "Monsters.h"

// To add one, describe it in the table in Missiles.c
typedef enum MissileKind {
    NO_MISSILE,
    MISSILE_ARROW,
    MISSILE_BOLT,
    MISSILE_MAGIC_ARROW,
    MISSILE_FIRE_ARROW,
    MISSILE_COLD_ARROW,
    MISSILE_ICE_ARROW,
    MISSILE_EXPLODING_ARROW,
    MISSILE_FIRE_BOLT,
    MISSILE_FIRE_BALL,
    MISSILE_CHARGED_BOLT,
    MISSILE_ICE_BOLT,
    MISSILE_ICE_BLAST,
    MISSILE_GLACIAL_SPIKE,
    MISSILE_TEETH,
    MISSILE_BONE_SPEAR,
    MISSILE_HOLY_BOLT,
    MISSILE_FIRESTORM,
    MISSILE_MOLTEN_BOULDER,
    MISSILE_ARCTIC_BLAST,
    MISSILE_TWISTER,
    MISSILE_TORNADO,
    MISSILE_FIRE_BOMB,
    MISSILE_JAVELIN,
    MISSILE_GLAIVE,
    MISSILE_THROWN_AXE,
    MISSILE_THROWN_KNIFE,
    MISSILE_OIL_POTION,
    MISSILE_EXPLOSIVE_POTION,
    MISSILE_FULMINATING_POTION,
    MISSILE_RANCID_POTION,
    MISSILE_CHOKING_POTION,
    MISSILE_STRANGLING_POTION,
    MISSILE_POISON_JAVELIN,
    MISSILE_LIGHTNING_JAVELIN,
    MISSILE_PLAGUE_JAVELIN,
    MISSILE_LIGHTNING_FURY,
    MISSILE_GUIDED_ARROW,
    MISSILE_IMMOLATION_ARROW,
    MISSILE_FREEZING_ARROW,
    MISSILE_INFERNO,
    MISSILE_LIGHTNING,
    MISSILE_CHAIN_LIGHTNING,
    MISSILE_FROZEN_ORB,
    MISSILE_ORB_BOLT,
    MISSILE_POISON_NOVA,
    MISSILE_BONE_SPIRIT,
    MISSILE_BLESSED_HAMMER,
    MISSILE_BLADE,
    MISSILE_METEOR,
    MISSILE_BLIZZARD,
    MISSILE_ICE_SHARD,
    MISSILE_FISSURE,
    MISSILE_VENT,
    MISSILE_VOLCANO,
    MISSILE_VOLCANO_ROCK,
    MISSILE_HEAVEN_BOLT,
    MISSILE_HEAVEN_RAY,
    MISSILE_ARMAGEDDON_ROCK,
    MISSILE_WALL_FIRE,
    MISSILE_LOW_FIRE,
    MISSILE_POISON_CLOUD,
    MISSILE_SHOCK_WEB,
    MISSILE_CREEPER,
    MISSILE_SHOCK_WAVE,
    MISSILE_NOVA, // The rest is only for show
    MISSILE_LIGHTNING_PIECE,
    MISSILE_THUNDER,
    MISSILE_METEOR_MARK,
    MISSILE_ORB_EXPLOSION,
    MISSILE_SPIRIT_EXPLOSION,
    MISSILE_SHARD_EXPLOSION,
    MISSILE_WARCRY,
    MISSILE_HURRICANE,
    MISSILE_VINE,
    MISSILE_FROST_NOVA,
    MISSILE_GROUND_FIRE,
    MISSILE_FIRE_EXPLOSION,
    MISSILE_BIG_EXPLOSION,
    MISSILE_BOMB_EXPLOSION,
    MISSILE_ICE_EXPLOSION,
    MISSILE_FREEZE_EXPLOSION,
    MISSILE_TEETH_EXPLOSION,
    MISSILE_CORPSE_EXPLOSION,
    MISSILE_SHAMAN_FIRE,
    MISSILE_SHAMAN_EXPLOSION,
    MISSILE_ROGUE_ARROW, // These fly at the hero
    MISSILE_SKELETON_ARROW,
    MISSILE_RAVEN_FIRE, // Of Blood Raven
    MISSILE_QUILL,
    MISSILE_CATAPULT_SPIKE,
    MISSILE_POTION_EXPLOSION,
    MISSILE_GAS_CLOUD,
    MISSILE_KIND_COUNT
} MissileKind;

// Everything that flies, and the explosions
typedef struct Missiles Missiles;

Missiles *Missiles_Create(const char *palette_name);
void      Missiles_Destroy(Missiles **missiles);
void      Missiles_Clear(Missiles *missiles);

// Positions and directions are in subtiles. If there are several missiles, they spread by the given angle between two
// of them, and each monster is only hit by one of them. The hit is NULL for missiles that do no harm.
void Missiles_Shoot(Missiles *missiles, MissileKind kind, int count, double spread, const Hit *hit, double x, double y,
                    double direction_x, double direction_y);
void Missiles_Update(Missiles *missiles, uint64_t delta, const LevelMap *map, Monsters *monsters,
                     MonsterKillCallback on_kill, void *context);

// Puts something down that does not fly. The time is in milliseconds, zero for the usual one. A row is one single thing
// for those who are hit by it.
void Missiles_Place(Missiles *missiles, MissileKind kind, const Hit *hit, double x, double y, double time);
void Missiles_PlaceRow(Missiles *missiles, MissileKind kind, int count, const Hit *hit, double x, double y,
                       double step_x, double step_y, double time);

// Slows down everything that flies at the hero for some time
void Missiles_Slow(Missiles *missiles, int percent, int milliseconds);

// Throws a weapon with the given number in the table. The direction leads to the target, where grenades break.
void Missiles_Throw(Missiles *missiles, int number, bool grenade, const Hit *hit, double x, double y,
                    double direction_x, double direction_y);

// Shoots at the hero instead of the monsters
void Missiles_ShootAtHero(Missiles *missiles, const MonsterShot *shot);

// Returns the damage of everything that hits the hero at a position now, fire is separate
int Missiles_HitHero(Missiles *missiles, double x, double y, int *fire);

// What heroes shoot, for the other players. Nothing that monsters shoot or that comes out of other missiles. A copy
// looks the same and does no harm.
typedef struct MissileLaunch {
    uint8_t  kind;
    double   x;
    double   y;
    double   direction_x;
    double   direction_y;
    double   range; // How far it flies, in subtiles
    uint32_t time;  // Milliseconds until it disappears
} MissileLaunch;

bool Missiles_TakeLaunch(Missiles *missiles, MissileLaunch *launch); // Returns false if there are no more
void Missiles_AddCopy(Missiles *missiles, const MissileLaunch *launch);

size_t Missiles_GetCount(const Missiles *missiles);
void   Missiles_GetMapObjects(Missiles *missiles, MapObject *result); // Has room for all of them

#endif // ABYSS_MISSILES_H

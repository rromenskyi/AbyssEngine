#ifndef ABYSS_MISSILES_H
#define ABYSS_MISSILES_H

#include "Monsters.h"

// To add one, describe it in the table in Missiles.c
typedef enum MissileKind {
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
    MISSILE_NOVA, // The rest is only for show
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
    MISSILE_KIND_COUNT,
    NO_MISSILE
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

// Shoots at the hero instead of the monsters
void Missiles_ShootAtHero(Missiles *missiles, const MonsterShot *shot);

// Returns the damage of everything that hits the hero at a position now
int Missiles_HitHero(Missiles *missiles, double x, double y);

size_t Missiles_GetCount(const Missiles *missiles);
void   Missiles_GetMapObjects(Missiles *missiles, MapObject *result); // Has room for all of them

#endif // ABYSS_MISSILES_H

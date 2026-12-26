#ifndef ABYSS_MISSILES_H
#define ABYSS_MISSILES_H

#include "Monsters.h"

typedef enum MissileKind { MISSILE_ARROW, MISSILE_BOLT, MISSILE_KIND_COUNT } MissileKind;

// Everything that flies
typedef struct Missiles Missiles;

// Called when a missile kills a monster
typedef void (*MissileKillCallback)(void *context, int monster);

Missiles *Missiles_Create(const char *palette_name);
void      Missiles_Destroy(Missiles **missiles);
void      Missiles_Clear(Missiles *missiles);

// Positions and directions are in subtiles
void Missiles_Shoot(Missiles *missiles, MissileKind kind, const Fighter *shooter, double x, double y,
                    double direction_x, double direction_y);
void Missiles_Update(Missiles *missiles, uint64_t delta, const LevelMap *map, Monsters *monsters,
                     MissileKillCallback on_kill, void *context);

size_t Missiles_GetCount(const Missiles *missiles);
void   Missiles_GetMapObjects(Missiles *missiles, MapObject *result); // Has room for all of them

#endif // ABYSS_MISSILES_H

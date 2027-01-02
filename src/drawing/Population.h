#ifndef ABYSS_POPULATION_H
#define ABYSS_POPULATION_H

#include "LevelMap.h"

#define NOBODY (-1)

// The people, animals and objects that belong to a level
typedef struct Population Population;

// What can be opened like a chest
typedef enum ContainerKind {
    CONTAINER_CHEST,
    CONTAINER_BODY,  // Somebody who died there
    CONTAINER_STASH, // Something hidden, for example below a rock
    CONTAINER_RACK   // With weapons
} ContainerKind;

// Also blocks the subtiles below solid objects
Population *Population_Create(LevelMap *map, const char *palette_name, uint32_t seed);
// Puts closed chests on a level, the same ones for the same seed. They are out of the way of heroes who come from the
// start.
void   Population_AddChests(Population *population, LevelMap *map, int level_id, PathPoint start,
                            const char *palette_name, uint32_t seed);
void   Population_Destroy(Population **population);
void   Population_Update(Population *population, uint64_t delta);
size_t Population_GetCount(const Population *population);
void   Population_GetMapObjects(Population *population, MapObject *result); // Has room for all of them

// Returns the index of whoever or whatever with a name is at a world position, or NOBODY. Also stores where to put the
// name.
int         Population_FindAt(Population *population, int world_x, int world_y, int *name_x, int *name_y);
const char *Population_GetName(const Population *population, int index);
bool        Population_IsLight(const Population *population, int index); // A torch or a fire
int         Population_FindWaypoint(const Population *population);       // NOBODY if there is none
void        Population_LightWaypoint(Population *population, int index);
bool        Population_IsStash(const Population *population, int index);
bool        Population_IsChest(const Population *population, int index);
void        Population_OpenChest(Population *population, int index); // It has no name anymore, so nobody finds it again
int         Population_GetLevel(const Population *population);       // Of the area with the chests

// Lets somebody stand still for a moment and look at a position, in subtiles
void      Population_Hold(Population *population, int index, double x, double y);
PathPoint Population_GetSubtile(const Population *population, int index);

ContainerKind Population_GetContainer(const Population *population, int index); // Of a chest

// Things of quests. The number tells which stone it is, or the id of the level behind a portal.
typedef enum ThingUse {
    THING_USE_NONE,
    THING_USE_TREE,
    THING_USE_STONE,
    THING_USE_GIBBET,
    THING_USE_PORTAL,
    THING_USE_BOOK,
    THING_USE_MALUS,
    THING_USE_PART,    // Of the Horadric Staff, the number is that of StaffQuest
    THING_USE_ALTAR,   // Where the snakes have put out the sun
    THING_USE_ORIFICE, // Where the staff belongs
    THING_USE_JOURNAL,
    THING_USE_TOME,
    THING_USE_RELIC, // Of Khalim, the number is that of KhalimQuest
    THING_USE_GIDBINN,
    THING_USE_ORB,
    THING_USE_FORGE,
    THING_USE_SEAL, // Of Diablo, one of five
    THING_USE_CAGE, // With soldiers, one of three
    THING_USE_ICE,  // Around Anya
    THING_USE_ALTAR_OF_HEAVENS,
    THING_USE_PAD, // Leads to another one close by
    THING_USE_LEG  // Of Wirt
} ThingUse;

ThingUse Population_GetUse(const Population *population, int index, int *number);
void     Population_Activate(Population *population, int index); // Plays its animation and goes on with the last images
double Population_GetBodyDistance(const Population *population, double x, double y); // To the closest one, in subtiles
int    Population_FindUse(const Population *population, ThingUse use);               // NOBODY if there is none
void   Population_AddPortal(Population *population, PathPoint cell, int level_id, const char *palette_name);

// People who leave together, when something happens
typedef enum PeopleGroup {
    PEOPLE_GROUP_NONE,
    PEOPLE_GROUP_TRAITOR, // Nihlathak in the town
    PEOPLE_GROUP_STATUES, // Of the Ancients
    PEOPLE_GROUP_THRONE,  // Baal, before he leaves through his portal
    PEOPLE_GROUP_CAPTIVES // Those of the first cage, two more follow
} PeopleGroup;

// The token belongs to the images of somebody in the table of monsters. Without a name nobody can talk to them.
void Population_AddPerson(Population *population, PathPoint cell, const char *token, const char *name,
                          PeopleGroup group, const char *palette_name);
void Population_RemoveGroup(Population *population, PeopleGroup group);
void Population_ReturnGroup(Population *population, PeopleGroup group); // Only those who were in the layout
void Population_AddThing(Population *population, PathPoint cell, int table_id, const char *name, ThingUse use,
                         int number, const char *palette_name);
void Population_AddCain(Population *population, PathPoint cell, const char *palette_name);

#endif // ABYSS_POPULATION_H

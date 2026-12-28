#ifndef ABYSS_COMPANIONS_H
#define ABYSS_COMPANIONS_H

#include "../common/Session.h"
#include "Character.h"
#include "LevelMap.h"
#include "MapPanel.h"

// The heroes of the other players
typedef struct Companions Companions;

Companions *Companions_Create(const char *palette_name);
void        Companions_Destroy(Companions **companions);
void        Companions_Update(Companions *companions, const Session *session, uint64_t delta);

// Only those in the given area are counted, shown and found
int  Companions_GetCount(const Companions *companions, int area);
void Companions_GetMapObjects(Companions *companions, int area, MapObject *result); // Has room for all of them
int  Companions_GetMarks(const Companions *companions, int area, MapMark *result);  // Returns how many there are

const Character *Companions_GetCharacter(const Companions *companions, int player); // May be NULL

// Names and life above their heads. The camera is the position of the view in the world.
void Companions_DrawNames(Companions *companions, int area, int camera_x, int camera_y);

#endif // ABYSS_COMPANIONS_H

#ifndef ABYSS_MAP_PANEL_H
#define ABYSS_MAP_PANEL_H

#include "LevelMap.h"

// The automap, which is drawn over the picture of the game with the hero in the middle. It shows the places the hero
// has been close to, and all of the town.
typedef struct MapPanel MapPanel;

// Somebody on the map, in subtiles
typedef struct MapMark {
    double      x;
    double      y;
    const char *name; // NULL for those who fight for the hero
} MapMark;

MapPanel *MapPanel_Create(const char *palette_name);
void      MapPanel_Destroy(MapPanel **panel);
void      MapPanel_Toggle(MapPanel *panel);
bool      MapPanel_IsOpen(const MapPanel *panel);
void      MapPanel_Update(MapPanel *panel, const LevelMap *map, double hero_x, double hero_y); // In subtiles
bool      MapPanel_HasSeen(const MapPanel *panel, const LevelMap *map, PathPoint subtile); // Whether it is on the map
void      MapPanel_Draw(const MapPanel *panel, const LevelMap *map, int center_x, int center_y, const MapMark *marks,
                        int mark_count);

#endif // ABYSS_MAP_PANEL_H

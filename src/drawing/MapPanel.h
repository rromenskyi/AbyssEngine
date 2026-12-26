#ifndef ABYSS_MAP_PANEL_H
#define ABYSS_MAP_PANEL_H

#include "../common/PathFinder.h"
#include "../drawing/LevelMap.h"
#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdint.h>

// The full-screen automap: toggle with Tab, reveals the map around the hero as he explores.
// Unexplored tiles stay black, like in the original game.
typedef struct MapPanel MapPanel;

MapPanel *MapPanel_Create(const char *palette_name);
void      MapPanel_Destroy(MapPanel **panel);

void MapPanel_Toggle(MapPanel *panel);
bool MapPanel_IsOpen(const MapPanel *panel);

// Call once per frame while the map is open: reveals tiles around the hero and tracks the way out.
void MapPanel_Update(MapPanel *panel, const LevelMap *map, double hero_x, double hero_y);

// Draws the full-screen map on top of the game. Returns true while the map is open.
bool MapPanel_Draw(MapPanel *panel, const LevelMap *map);

#endif // ABYSS_MAP_PANEL_H

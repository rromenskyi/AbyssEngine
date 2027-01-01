#ifndef ABYSS_WAYPOINT_PANEL_H
#define ABYSS_WAYPOINT_PANEL_H

#include "../common/World.h"

// The list of the waypoints of each act. They have the numbers that the table of levels gives them.
typedef struct WaypointPanel WaypointPanel;

WaypointPanel *WaypointPanel_Create(int x, int y, const char *palette_name);
void           WaypointPanel_Destroy(WaypointPanel **panel);
void           WaypointPanel_Open(WaypointPanel *panel, int current);          // Shows the act of a waypoint
bool           WaypointPanel_ClickTab(WaypointPanel *panel, int x, int y);     // Returns true if there is one
int            WaypointPanel_FindAt(const WaypointPanel *panel, int x, int y); // Returns NO_WAYPOINT if there is none

// Known waypoints have a bit each, the current one is where the hero stands
void WaypointPanel_Draw(WaypointPanel *panel, uint64_t known, int current, int mouse_x, int mouse_y);

#endif // ABYSS_WAYPOINT_PANEL_H

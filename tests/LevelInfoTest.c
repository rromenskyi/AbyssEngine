#undef NDEBUG
#include "../src/common/World.h"
#include <assert.h>
#include <string.h>

// An invented world: a town with two doors to a cellar, and a second act with a field
static const char levels_text[] =
    "Name\tId\tPal\tAct\tSizeX\tSizeY\tIsInside\tDrlgType\tLevelType\tVis0\tVis1\tVis2\tWarp0\tWarp1\tWarp2\tSoundEnv\t"
    "Waypoint\tLevelName\r\n"
    "None\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\t-1\t-1\t-1\t0\t255\t\r\n"
    "Home\t1\t0\t0\t56\t40\t0\t2\t1\t0\t2\t2\t-1\t5\t6\t1\t0\tHome Name\r\n"
    "Cellar\t2\t3\t0\t200\t200\t1\t1\t3\t1\t1\t3\t7\t8\t9\t4\t255\tCellar Name\r\n"
    "Vault\t3\t0\t0\t20\t20\t1\t2\t3\t2\t0\t0\t7\t-1\t-1\t4\t255\tVault Name\r\n"
    "Expansion\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\r\n"
    "Camp\t4\t1\t1\t-1\t-1\t0\t2\t12\t5\t0\t0\t-1\t-1\t-1\t12\t9\tCamp Name\r\n"
    "Field\t5\t1\t1\t80\t80\t0\t3\t16\t4\t0\t0\t-1\t-1\t-1\t13\t10\tField Name\r\n";
static const char mazes_text[] = "Name\tLevel\tRooms\tSizeX\tSizeY\r\nCellar\t2\t6\t12\t14\r\nVault\t3\t9\t8\t8\r\n";

int main(void) {
    DataTable *levels = DataTable_Parse(levels_text, strlen(levels_text));
    DataTable *mazes  = DataTable_Parse(mazes_text, strlen(mazes_text));
    World     *world  = World_Create(levels, mazes);
    DataTable_Destroy(&mazes);
    DataTable_Destroy(&levels);

    // Rows without an id are no levels
    assert(World_GetCount(world) == 5);
    assert(World_Find(world, WORLD_NO_LEVEL) == NULL && World_Find(world, 6) == NULL);
    const LevelInfo *cellar = World_Find(world, 2);
    assert(cellar->build == LEVEL_BUILD_MAZE && cellar->act == 1 && cellar->type == 3 && cellar->inside);
    assert(cellar->palette == 4 && World_Find(world, 4)->palette == 2); // Not always that of the act
    assert(cellar->rooms == 6 && cellar->room_width == 12 && cellar->room_height == 14);
    assert(cellar->waypoint == NO_WAYPOINT && strcmp(cellar->name, "Cellar Name") == 0);
    assert(World_Find(world, 3)->build == LEVEL_BUILD_PRESET && World_Find(world, 3)->rooms == 0);

    const LevelInfo *camp = World_Find(world, 4);
    assert(camp->act == 2 && camp->width == 0 && camp->height == 0 && !camp->inside);
    assert(World_GetTown(world, 1)->id == 1 && World_GetTown(world, 2) == camp && World_GetTown(world, 3) == NULL);
    assert(World_IsTown(world, 1) && World_IsTown(world, 4) && !World_IsTown(world, 5) && !World_IsTown(world, 9));
    assert(World_FindWaypoint(world, 0)->id == 1 && World_FindWaypoint(world, 10)->id == 5);
    assert(World_FindWaypoint(world, 7) == NULL && World_FindWaypoint(world, NO_WAYPOINT) == NULL);

    // Whoever leaves through the second door comes back through the second door
    assert(World_FindWayBack(world, 1, 1) == 0 && World_FindWayBack(world, 1, 2) == 1);
    assert(World_FindWayBack(world, 2, 0) == 1 && World_FindWayBack(world, 2, 1) == 2);
    assert(World_FindWayBack(world, 2, 2) == 0 && World_FindWayBack(world, 3, 0) == 2);
    assert(World_FindWayBack(world, 1, 0) == -1 && World_FindWayBack(world, 9, 0) == -1);

    World_Destroy(&world);
    assert(world == NULL);
    World_Destroy(&world);
    return 0;
}

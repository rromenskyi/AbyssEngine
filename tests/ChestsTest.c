#undef NDEBUG
#include "../src/common/Chests.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#define SIZE 200

// Made up tables, not those of the game
static const char level_text[]  = "Id\tObjGrp0\tObjPrb0\tObjGrp1\tObjPrb1\n"
                                  "1\t7\t50\t8\t50\n"
                                  "2\t8\t50\t0\t0\n"
                                  "3\t7\t0\t99\t50\n"
                                  "4\t9\t50\t0\t0\n";
static const char group_text[]  = "GroupName\tOffset\tID0\tPROB0\tID1\tPROB1\tID2\tPROB2\n"
                                  "Mixed\t7\t501\t75\t502\t25\t503\t100\n"
                                  "Rocks\t8\t503\t100\t0\t0\t0\t0\n"
                                  "Bodies\t9\t504\t100\t0\t0\t0\t0\n";
static const char object_text[] = "Name\tId\tOperateFn\nchest\t501\t4\nchest\t502\t4\nrock\t503\t0\nbody\t504\t14\n";
static const char class_text[]  = "Treasure Class\tlevel\n"
                                  "Act 1 Chest A\t0\nAct 1 Chest B\t5\nAct 1 Chest C\t9\nAct 2 Chest A\t12\n";

static DataTable *Parse(const char *text) {
    DataTable *result = DataTable_Parse(text, strlen(text));
    assert(result != NULL);
    return result;
}

int main(void) {
    DataTable        *levels  = Parse(level_text);
    DataTable        *groups  = Parse(group_text);
    DataTable        *objects = Parse(object_text);
    DataTable        *classes = Parse(class_text);
    const ChestTables tables  = {levels, groups, objects};
    uint8_t          *blocked = calloc(SIZE * SIZE, 1);
    bool             *allowed = calloc(SIZE * SIZE, sizeof(bool));
    ChestPlace        places[CHESTS_MAX];
    ChestPlace        again[CHESTS_MAX];
    assert(blocked != NULL && allowed != NULL);
    const PathGrid grid = {SIZE, SIZE, blocked};
    for (int i = 0; i < SIZE * SIZE; i++) {
        allowed[i] = i % SIZE >= 50; // The left part belongs to another level
        blocked[i] = i / SIZE >= 150;
    }

    // Bodies are searched like chests
    assert(Chests_Place(&tables, 4, &grid, allowed, 1, places) > 0 && places[0].table_id == 504);

    int kinds[2] = {0, 0};
    for (uint32_t seed = 0; seed < 100; seed++) {
        const int count = Chests_Place(&tables, 1, &grid, allowed, seed, places);
        assert(count > 0 && count <= CHESTS_MAX);
        for (int i = 0; i < count; i++) {
            assert(places[i].table_id == 501 || places[i].table_id == 502); // Never the rock
            kinds[places[i].table_id - 501]++;
            // Nothing around it is blocked or forbidden
            assert(places[i].cell.x >= 53 && places[i].cell.x < SIZE - 3);
            assert(places[i].cell.y >= 3 && places[i].cell.y < 147);
            for (int k = 0; k < i; k++) {
                assert(abs(places[i].cell.x - places[k].cell.x) >= 25 ||
                       abs(places[i].cell.y - places[k].cell.y) >= 25);
            }
        }
        // Everybody who knows the seed gets the same chests
        assert(Chests_Place(&tables, 1, &grid, allowed, seed, again) == count);
        for (int i = 0; i < count; i++) {
            assert(places[i].table_id == again[i].table_id && places[i].cell.x == again[i].cell.x &&
                   places[i].cell.y == again[i].cell.y);
        }
    }
    assert(kinds[0] > kinds[1] * 2 && kinds[1] > 0);

    // Levels without chests, with a chance of zero or an unknown group, and unknown levels
    assert(Chests_Place(&tables, 2, &grid, allowed, 1, places) == 0);
    assert(Chests_Place(&tables, 3, &grid, allowed, 1, places) == 0);
    assert(Chests_Place(&tables, 5, &grid, allowed, 1, places) == 0);
    // No room
    memset(blocked, 1, SIZE * SIZE);
    assert(Chests_Place(&tables, 1, &grid, allowed, 1, places) == 0);

    char name[CHEST_CLASS_MAX_LENGTH + 1];
    assert(Chests_FindTreasure(classes, 1, 1, name) && strcmp(name, "Act 1 Chest A") == 0);
    assert(Chests_FindTreasure(classes, 1, 5, name) && strcmp(name, "Act 1 Chest B") == 0);
    assert(Chests_FindTreasure(classes, 1, 50, name) && strcmp(name, "Act 1 Chest C") == 0);
    assert(!Chests_FindTreasure(classes, 2, 1, name));
    assert(!Chests_FindTreasure(classes, 3, 50, name));

    // Without levels the first class is as good as any
    DataTable *plain = Parse("Treasure Class\nAct 1 Chest A\nAct 1 Chest B\nAct 1 Chest C\n");
    assert(Chests_FindTreasure(plain, 1, 1, name) && strcmp(name, "Act 1 Chest A") == 0);
    DataTable_Destroy(&plain);

    free(allowed);
    free(blocked);
    DataTable_Destroy(&classes);
    DataTable_Destroy(&objects);
    DataTable_Destroy(&groups);
    DataTable_Destroy(&levels);
    return 0;
}

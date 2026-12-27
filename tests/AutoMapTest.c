#undef NDEBUG
#include "../src/common/AutoMap.h"
#include <assert.h>
#include <string.h>

// Made up rules, not those of the game
static const char table_text[] = "LevelName\tTileName\tStyle\tStartSequence\tEndSequence\tCel1\tCel2\tCel3\tCel4\n"
                                 "1 Here\tfl\t0\t1\t5\t10\t11\t-1\t\n"
                                 "1 Here\tfl\t0\t5\t-1\t20\t\t\t\n"
                                 "1 Here\twr\t3\t-1\t-1\t30\t-1\t-1\t-1\n"
                                 "1 There\tfl\t0\t-1\t-1\t0\t\t\t\n"
                                 "1 Here\tco\t1\t0\t0\t-1\t\t\t\n"
                                 "1 Here\twhat\t0\t0\t0\t50\t\t\t\n";

int main(void) {
    DataTable *table = DataTable_Parse(table_text, sizeof(table_text) - 1);
    assert(table != NULL);
    AutoMap *map = AutoMap_Create(table);
    DataTable_Destroy(&table);
    assert(map != NULL);

    // Several images, and the first of two rules that match
    assert(AutoMap_Find(map, "1 Here", 0, 0, 1, 0) == 10 && AutoMap_Find(map, "1 Here", 0, 0, 5, 1) == 11);
    assert(AutoMap_Find(map, "1 Here", 0, 0, 1, 2) == 10);
    // Ranges without an end
    assert(AutoMap_Find(map, "1 Here", 0, 0, 60, 0) == 20);
    assert(AutoMap_Find(map, "1 Here", 2, 3, 7, 5) == 30);
    // The image with the number zero is a real one
    assert(AutoMap_Find(map, "1 There", 0, 0, 0, 7) == 0);
    assert(AutoMap_Find(map, "1 Here", 0, 0, 0, 0) == AUTO_MAP_NOTHING);
    assert(AutoMap_Find(map, "1 Here", 0, 1, 1, 0) == AUTO_MAP_NOTHING);
    assert(AutoMap_Find(map, "1 Here", 12, 1, 0, 0) == AUTO_MAP_NOTHING);
    assert(AutoMap_Find(map, "1 Nowhere", 0, 0, 1, 0) == AUTO_MAP_NOTHING);
    AutoMap_Destroy(&map);
    assert(map == NULL);
    return 0;
}

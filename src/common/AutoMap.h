#ifndef ABYSS_AUTO_MAP_H
#define ABYSS_AUTO_MAP_H

#include "../types/DataTable.h"
#include <stdint.h>

#define AUTO_MAP_NOTHING (-1)

// Tells which small image stands for a tile on the automap
typedef struct AutoMap AutoMap;

AutoMap *AutoMap_Create(const DataTable *table); // Returns NULL if out of memory. Copies what it needs
void     AutoMap_Destroy(AutoMap **map);

// The kind of level is the name in the table, like "1 Town". Some tiles have several images, the random number picks
// one. Returns the number of the image or AUTO_MAP_NOTHING.
int AutoMap_Find(const AutoMap *map, const char *kind, int orientation, int main_index, int sub_index, uint32_t random);

#endif // ABYSS_AUTO_MAP_H

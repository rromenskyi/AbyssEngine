#ifndef ABYSS_DT1_H
#define ABYSS_DT1_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DT1_SUBTILE_COUNT 25

typedef struct DT1Tile {
    int32_t  orientation;
    int32_t  main_index;
    int32_t  sub_index;
    int32_t  rarity; // Frame number for animated tiles
    int32_t  roof_height;
    bool     animated;
    uint8_t  subtile_flags[DT1_SUBTILE_COUNT];
    int32_t  offset_x; // Position of the image relative to the tile origin
    int32_t  offset_y;
    uint32_t width; // Zero if the tile has no image
    uint32_t height;
    uint8_t *pixels; // Palette indices, zero is transparent
} DT1Tile;

typedef struct DT1 {
    uint32_t tile_count;
    DT1Tile *tiles;
} DT1;

// Returns NULL if the data is not a valid tile set. The data is not referenced after the call.
DT1 *DT1_Parse(const uint8_t *data, size_t size);
void DT1_Destroy(DT1 **dt1);

#endif // ABYSS_DT1_H

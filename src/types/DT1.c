#include "DT1.h"
#include <stdlib.h>
#include <string.h>

#define HEADER_SIZE        276
#define TILE_HEADER_SIZE   96
#define BLOCK_HEADER_SIZE  20
#define BLOCK_WIDTH        32
#define BLOCK_HEIGHT       32
#define ISOMETRIC_FORMAT   1
#define ISOMETRIC_ROWS     15
#define ISOMETRIC_SIZE     256
#define MAX_TILE_DIMENSION 4096

static uint32_t DT1__ReadU32(const uint8_t *data) {
    return (uint32_t)data[0] | (uint32_t)data[1] << 8 | (uint32_t)data[2] << 16 | (uint32_t)data[3] << 24;
}

static int32_t DT1__ReadI16(const uint8_t *data) { return (int16_t)(uint16_t)(data[0] | data[1] << 8); }

static bool DT1__InRange(size_t offset, size_t length, size_t size) {
    return offset <= size && length <= size - offset;
}

static void DT1__DecodeIsometric(uint8_t *dest, uint32_t stride, const uint8_t *data) {
    for (int row = 0; row < ISOMETRIC_ROWS; row++) {
        const int distance = abs(row - (ISOMETRIC_ROWS / 2));
        const int start    = distance * 2;
        const int count    = BLOCK_WIDTH - (distance * 4);
        memcpy(dest + ((size_t)row * stride) + start, data, (size_t)count);
        data += count;
    }
}

static bool DT1__DecodeRle(uint8_t *dest, uint32_t stride, const uint8_t *data, size_t length) {
    size_t position = 0;
    int    x        = 0;
    int    y        = 0;

    while (length - position >= 2) {
        const int skip  = data[position++];
        const int count = data[position++];
        if (skip == 0 && count == 0) {
            x = 0;
            y++;
            continue;
        }

        x += skip;
        if (count == 0) {
            continue;
        }
        if (y >= BLOCK_HEIGHT || x + count > BLOCK_WIDTH || (size_t)count > length - position) {
            return false;
        }
        memcpy(dest + ((size_t)y * stride) + x, data + position, (size_t)count);
        position += (size_t)count;
        x        += count;
    }

    return true;
}

static bool DT1__DecodeTile(DT1Tile *tile, const uint8_t *header, const uint8_t *data, size_t size) {
    const size_t   blocks_offset = DT1__ReadU32(header + 72);
    const uint32_t block_count   = DT1__ReadU32(header + 80);

    if (block_count == 0) {
        return true;
    }
    if (blocks_offset > size || block_count > (size - blocks_offset) / BLOCK_HEADER_SIZE) {
        return false;
    }

    const uint8_t *blocks = data + blocks_offset;
    int32_t        min_x  = INT32_MAX;
    int32_t        min_y  = INT32_MAX;
    int32_t        max_x  = INT32_MIN;
    int32_t        max_y  = INT32_MIN;
    for (uint32_t i = 0; i < block_count; i++) {
        const int32_t x = DT1__ReadI16(blocks + ((size_t)i * BLOCK_HEADER_SIZE));
        const int32_t y = DT1__ReadI16(blocks + ((size_t)i * BLOCK_HEADER_SIZE) + 2);
        min_x           = x < min_x ? x : min_x;
        min_y           = y < min_y ? y : min_y;
        max_x           = x > max_x ? x : max_x;
        max_y           = y > max_y ? y : max_y;
    }

    const int32_t width  = max_x - min_x + BLOCK_WIDTH;
    const int32_t height = max_y - min_y + BLOCK_HEIGHT;
    if (width > MAX_TILE_DIMENSION || height > MAX_TILE_DIMENSION) {
        return false;
    }

    tile->pixels = calloc((size_t)width * (size_t)height, 1);
    if (tile->pixels == NULL) {
        return false;
    }
    tile->offset_x = min_x;
    tile->offset_y = min_y;
    tile->width    = (uint32_t)width;
    tile->height   = (uint32_t)height;

    for (uint32_t i = 0; i < block_count; i++) {
        const uint8_t *block  = blocks + ((size_t)i * BLOCK_HEADER_SIZE);
        const int32_t  x      = DT1__ReadI16(block) - min_x;
        const int32_t  y      = DT1__ReadI16(block + 2) - min_y;
        const int32_t  format = DT1__ReadI16(block + 8);
        const size_t   length = DT1__ReadU32(block + 10);
        const size_t   offset = DT1__ReadU32(block + 16);
        uint8_t       *dest   = tile->pixels + ((size_t)y * tile->width) + x;

        if (!DT1__InRange(offset, length, size - blocks_offset)) {
            return false;
        }
        if (format == ISOMETRIC_FORMAT) {
            if (length < ISOMETRIC_SIZE) {
                return false;
            }
            DT1__DecodeIsometric(dest, tile->width, blocks + offset);
        } else if (!DT1__DecodeRle(dest, tile->width, blocks + offset, length)) {
            return false;
        }
    }

    return true;
}

DT1 *DT1_Parse(const uint8_t *data, size_t size) {
    if (size < HEADER_SIZE || DT1__ReadU32(data) != 7 || DT1__ReadU32(data + 4) != 6) {
        return NULL;
    }

    const uint32_t tile_count = DT1__ReadU32(data + 268);
    const size_t   offset     = DT1__ReadU32(data + 272);
    if (offset > size || tile_count > (size - offset) / TILE_HEADER_SIZE) {
        return NULL;
    }

    DT1 *result = calloc(1, sizeof(DT1));
    if (result == NULL) {
        return NULL;
    }
    result->tiles = calloc((size_t)tile_count + 1, sizeof(DT1Tile));
    if (result->tiles == NULL) {
        free(result);
        return NULL;
    }
    result->tile_count = tile_count;

    for (uint32_t i = 0; i < tile_count; i++) {
        const uint8_t *header = data + offset + ((size_t)i * TILE_HEADER_SIZE);
        DT1Tile       *tile   = &result->tiles[i];

        tile->roof_height = DT1__ReadI16(header + 4);
        tile->animated    = header[7] != 0;
        tile->orientation = (int32_t)DT1__ReadU32(header + 20);
        tile->main_index  = (int32_t)DT1__ReadU32(header + 24);
        tile->sub_index   = (int32_t)DT1__ReadU32(header + 28);
        tile->rarity      = (int32_t)DT1__ReadU32(header + 32);
        memcpy(tile->subtile_flags, header + 40, DT1_SUBTILE_COUNT);

        if (!DT1__DecodeTile(tile, header, data, size)) {
            DT1_Destroy(&result);
            return NULL;
        }
    }

    return result;
}

void DT1_Destroy(DT1 **dt1) {
    if (*dt1 == NULL) {
        return;
    }
    for (uint32_t i = 0; i < (*dt1)->tile_count; i++) {
        free((*dt1)->tiles[i].pixels);
    }
    free((*dt1)->tiles);
    free(*dt1);
    *dt1 = NULL;
}

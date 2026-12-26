#ifndef ABYSS_DS1_H
#define ABYSS_DS1_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DS1_MAX_WALLS  4
#define DS1_MAX_FLOORS 2

typedef struct DS1Cell {
    bool    present;
    bool    hidden;
    uint8_t orientation; // Only used by walls
    uint8_t main_index;
    uint8_t sub_index;
} DS1Cell;

typedef enum DS1ObjectType { DS1_OBJECT_CHARACTER = 1, DS1_OBJECT_ITEM = 2 } DS1ObjectType;

typedef struct DS1Point {
    int32_t x; // In subtiles
    int32_t y;
} DS1Point;

// Something placed on the map. The meaning of the id depends on the act and the type.
typedef struct DS1Object {
    uint32_t  type;
    uint32_t  id;
    DS1Point  position;
    uint32_t  path_length;
    DS1Point *path; // Places the character walks to, NULL if there are none
} DS1Object;

// Layers are stored row by row, width * height cells each
typedef struct DS1 {
    int32_t    width;
    int32_t    height;
    int32_t    act; // Starts at 1
    uint32_t   wall_count;
    uint32_t   floor_count;
    DS1Cell   *walls[DS1_MAX_WALLS];
    DS1Cell   *floors[DS1_MAX_FLOORS];
    DS1Cell   *shadows;
    uint32_t   object_count;
    DS1Object *objects;
} DS1;

// Returns NULL if the data is not a valid map. The data is not referenced after the call.
DS1 *DS1_Parse(const uint8_t *data, size_t size);
void DS1_Destroy(DS1 **ds1);
void DS1_DestroyObjects(DS1Object **objects, uint32_t count);

#endif // ABYSS_DS1_H

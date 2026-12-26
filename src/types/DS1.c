#include "DS1.h"
#include <stdlib.h>
#include <string.h>

#define MAX_DIMENSION 1024

typedef struct Reader {
    const uint8_t *data;
    size_t         size;
    size_t         position;
    bool           failed;
} Reader;

static uint32_t DS1__ReadU32(Reader *reader) {
    if (reader->size - reader->position < 4) {
        reader->failed = true;
        return 0;
    }

    const uint8_t *data  = reader->data + reader->position;
    reader->position    += 4;
    return (uint32_t)data[0] | (uint32_t)data[1] << 8 | (uint32_t)data[2] << 16 | (uint32_t)data[3] << 24;
}

static void DS1__SkipString(Reader *reader) {
    const uint8_t *start = reader->data + reader->position;
    const uint8_t *end   = memchr(start, 0, reader->size - reader->position);
    if (end == NULL) {
        reader->failed = true;
        return;
    }
    reader->position += (size_t)(end - start) + 1;
}

static void DS1__ReadCells(Reader *reader, DS1Cell *cells, size_t count) {
    for (size_t i = 0; i < count && !reader->failed; i++) {
        const uint32_t value = DS1__ReadU32(reader);
        cells[i].present     = (value & 0xFF) != 0;
        cells[i].sub_index   = (uint8_t)(value >> 8);
        cells[i].main_index  = (uint8_t)((value >> 20) & 0x3F);
        cells[i].hidden      = (value >> 31) != 0;
    }
}

static void DS1__ReadOrientations(Reader *reader, DS1Cell *cells, size_t count, uint32_t version) {
    // Maps before version 7 number the orientations differently
    static const uint8_t old_orientations[] = {0, 1, 2,  1,  2,  3,  3,  5,  5,  6,  6,  7, 7,
                                               8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 20};

    for (size_t i = 0; i < count && !reader->failed; i++) {
        uint8_t orientation = (uint8_t)DS1__ReadU32(reader);
        if (version < 7 && orientation < sizeof(old_orientations)) {
            orientation = old_orientations[orientation];
        }
        cells[i].orientation = orientation;
    }
}

static bool DS1__AllocateLayers(DS1 *ds1, size_t cell_count) {
    for (uint32_t i = 0; i < ds1->wall_count; i++) {
        if ((ds1->walls[i] = calloc(cell_count, sizeof(DS1Cell))) == NULL) {
            return false;
        }
    }
    for (uint32_t i = 0; i < ds1->floor_count; i++) {
        if ((ds1->floors[i] = calloc(cell_count, sizeof(DS1Cell))) == NULL) {
            return false;
        }
    }
    return (ds1->shadows = calloc(cell_count, sizeof(DS1Cell))) != NULL;
}

// Whether the rest of the file can hold that many entries
static bool DS1__CheckCount(Reader *reader, uint32_t count, size_t entry_size) {
    if (reader->failed || count > (reader->size - reader->position) / entry_size) {
        reader->failed = true;
    }
    return !reader->failed;
}

static DS1Point DS1__ReadPoint(Reader *reader) {
    DS1Point result;
    result.x = (int32_t)DS1__ReadU32(reader);
    result.y = (int32_t)DS1__ReadU32(reader);
    return result;
}

static void DS1__ReadObjects(Reader *reader, DS1 *ds1, uint32_t version) {
    const uint32_t count = DS1__ReadU32(reader);
    if (!DS1__CheckCount(reader, count, version > 5 ? 20 : 16) || count == 0) {
        return;
    }
    ds1->objects = calloc(count, sizeof(DS1Object));
    if (ds1->objects == NULL) {
        reader->failed = true;
        return;
    }
    ds1->object_count = count;
    for (uint32_t i = 0; i < count; i++) {
        ds1->objects[i].type     = DS1__ReadU32(reader);
        ds1->objects[i].id       = DS1__ReadU32(reader);
        ds1->objects[i].position = DS1__ReadPoint(reader);
        if (version > 5) {
            DS1__ReadU32(reader); // Flags
        }
    }
}

static void DS1__SkipGroups(Reader *reader, uint32_t version) {
    if (version >= 18) {
        DS1__ReadU32(reader);
    }
    const uint32_t count = DS1__ReadU32(reader);
    const size_t   size  = version >= 13 ? 20 : 16;
    if (DS1__CheckCount(reader, count, size)) {
        reader->position += count * size;
    }
}

static void DS1__ReadPaths(Reader *reader, DS1 *ds1, uint32_t version) {
    const uint32_t count = DS1__ReadU32(reader);
    for (uint32_t i = 0; i < count && !reader->failed; i++) {
        const uint32_t length = DS1__ReadU32(reader);
        const DS1Point origin = DS1__ReadPoint(reader);
        if (!DS1__CheckCount(reader, length, version >= 15 ? 12 : 8)) {
            return;
        }

        // Paths belong to the object at the same position
        DS1Object *object = NULL;
        for (uint32_t o = 0; o < ds1->object_count && object == NULL; o++) {
            DS1Object *candidate = &ds1->objects[o];
            if (candidate->position.x == origin.x && candidate->position.y == origin.y && candidate->path == NULL) {
                object = candidate;
            }
        }
        if (object != NULL && length > 0) {
            object->path = calloc(length, sizeof(DS1Point));
            if (object->path == NULL) {
                reader->failed = true;
                return;
            }
            object->path_length = length;
        }
        for (uint32_t p = 0; p < length; p++) {
            const DS1Point point = DS1__ReadPoint(reader);
            if (version >= 15) {
                DS1__ReadU32(reader); // Action
            }
            if (object != NULL) {
                object->path[p] = point;
            }
        }
    }
}

DS1 *DS1_Parse(const uint8_t *data, size_t size) {
    Reader         reader       = {data, size, 0, false};
    const uint32_t version      = DS1__ReadU32(&reader);
    const uint32_t width        = DS1__ReadU32(&reader);
    const uint32_t height       = DS1__ReadU32(&reader);
    const uint32_t act          = version >= 8 ? DS1__ReadU32(&reader) : 0;
    const uint32_t substitution = version >= 10 ? DS1__ReadU32(&reader) : 0;
    const bool     has_groups   = version >= 12 && (substitution == 1 || substitution == 2);
    if (reader.failed || width >= MAX_DIMENSION || height >= MAX_DIMENSION || act > 4) {
        return NULL;
    }

    if (version >= 3) {
        const uint32_t file_count = DS1__ReadU32(&reader);
        for (uint32_t i = 0; i < file_count && !reader.failed; i++) {
            DS1__SkipString(&reader);
        }
    }
    if (version >= 9 && version <= 13) {
        DS1__ReadU32(&reader);
        DS1__ReadU32(&reader);
    }

    const uint32_t wall_count  = version >= 4 ? DS1__ReadU32(&reader) : 1;
    const uint32_t floor_count = version >= 16 ? DS1__ReadU32(&reader) : 1;
    if (reader.failed || wall_count > DS1_MAX_WALLS || floor_count > DS1_MAX_FLOORS) {
        return NULL;
    }

    DS1 *result = calloc(1, sizeof(DS1));
    if (result == NULL) {
        return NULL;
    }
    result->width       = (int32_t)width + 1;
    result->height      = (int32_t)height + 1;
    result->act         = (int32_t)act + 1;
    result->wall_count  = wall_count;
    result->floor_count = floor_count;

    const size_t cell_count = (size_t)result->width * (size_t)result->height;
    if (!DS1__AllocateLayers(result, cell_count)) {
        DS1_Destroy(&result);
        return NULL;
    }

    if (version < 4) {
        DS1__ReadCells(&reader, result->walls[0], cell_count);
        DS1__ReadCells(&reader, result->floors[0], cell_count);
        DS1__ReadOrientations(&reader, result->walls[0], cell_count, version);
        for (size_t i = 0; i < cell_count && !reader.failed; i++) {
            DS1__ReadU32(&reader); // Substitution groups
        }
    } else {
        for (uint32_t i = 0; i < wall_count; i++) {
            DS1__ReadCells(&reader, result->walls[i], cell_count);
            DS1__ReadOrientations(&reader, result->walls[i], cell_count, version);
        }
        for (uint32_t i = 0; i < floor_count; i++) {
            DS1__ReadCells(&reader, result->floors[i], cell_count);
        }
    }
    DS1__ReadCells(&reader, result->shadows, cell_count);
    for (size_t i = 0; has_groups && i < cell_count && !reader.failed; i++) {
        DS1__ReadU32(&reader); // Substitution groups
    }

    if (version >= 2) {
        DS1__ReadObjects(&reader, result, version);
    }
    if (has_groups) {
        DS1__SkipGroups(&reader, version);
    }
    if (version >= 14) {
        DS1__ReadPaths(&reader, result, version);
    }

    if (reader.failed) {
        DS1_Destroy(&result);
    }
    return result;
}

void DS1_DestroyObjects(DS1Object **objects, uint32_t count) {
    for (uint32_t i = 0; *objects != NULL && i < count; i++) {
        free((*objects)[i].path);
    }
    free(*objects);
    *objects = NULL;
}

void DS1_Destroy(DS1 **ds1) {
    if (*ds1 == NULL) {
        return;
    }
    for (int i = 0; i < DS1_MAX_WALLS; i++) {
        free((*ds1)->walls[i]);
    }
    for (int i = 0; i < DS1_MAX_FLOORS; i++) {
        free((*ds1)->floors[i]);
    }
    free((*ds1)->shadows);
    DS1_DestroyObjects(&(*ds1)->objects, (*ds1)->object_count);
    free(*ds1);
    *ds1 = NULL;
}

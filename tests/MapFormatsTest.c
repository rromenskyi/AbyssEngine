#undef NDEBUG
#include "../src/types/DS1.h"
#include "../src/types/DT1.h"
#include "../src/types/DataTable.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

static uint8_t buffer[1024];
static size_t  length;

static void put32(size_t offset, uint32_t value) {
    for (int i = 0; i < 4; i++) {
        buffer[offset + (size_t)i] = (uint8_t)(value >> (i * 8));
    }
}

static void add32(uint32_t value) {
    put32(length, value);
    length += 4;
}

// Parses a copy of the exact size, so that the address sanitizer catches reads past the end
static DT1 *parse_dt1(size_t size) {
    uint8_t *copy = malloc(size + (size == 0));
    assert(copy != NULL);
    memcpy(copy, buffer, size);
    DT1 *result = DT1_Parse(copy, size);
    free(copy);
    return result;
}

static DS1 *parse_ds1(size_t size) {
    uint8_t *copy = malloc(size + (size == 0));
    assert(copy != NULL);
    memcpy(copy, buffer, size);
    DS1 *result = DS1_Parse(copy, size);
    free(copy);
    return result;
}

static void test_dt1(void) {
    const size_t tile   = 276;
    const size_t blocks = tile + 96;
    const size_t pixels = blocks + 40;
    const size_t size   = pixels + 256 + 7;

    memset(buffer, 0, sizeof(buffer));
    put32(0, 7);
    put32(4, 6);
    put32(268, 1);
    put32(272, (uint32_t)tile);
    put32(tile + 20, 3);
    put32(tile + 24, 5);
    put32(tile + 28, 9);
    buffer[tile + 40] = 1;
    put32(tile + 72, (uint32_t)blocks);
    put32(tile + 80, 2);

    // An isometric block at 0, -32 and a run length encoded one at 32, -32
    buffer[blocks + 2] = 0xE0;
    buffer[blocks + 3] = 0xFF;
    buffer[blocks + 8] = 1;
    put32(blocks + 10, 256);
    put32(blocks + 16, 40);
    buffer[blocks + 20] = 32;
    buffer[blocks + 22] = 0xE0;
    buffer[blocks + 23] = 0xFF;
    put32(blocks + 30, 7);
    put32(blocks + 36, 40 + 256);
    memset(buffer + pixels, 7, 256);
    const uint8_t rle[] = {0, 0, 2, 2, 8, 9, 0};
    memcpy(buffer + pixels + 256, rle, sizeof(rle));

    DT1 *dt1 = parse_dt1(size);
    assert(dt1 != NULL && dt1->tile_count == 1);
    const DT1Tile *t = &dt1->tiles[0];
    assert(t->orientation == 3 && t->main_index == 5 && t->sub_index == 9 && t->subtile_flags[0] == 1);
    assert(t->width == 64 && t->height == 32 && t->offset_x == 0 && t->offset_y == -32);
    assert(t->pixels[13] == 0 && t->pixels[14] == 7 && t->pixels[17] == 7 && t->pixels[18] == 0);
    assert(t->pixels[7 * 64] == 7 && t->pixels[(7 * 64) + 31] == 7);
    assert(t->pixels[64 + 33] == 0 && t->pixels[64 + 34] == 8 && t->pixels[64 + 35] == 9);
    DT1_Destroy(&dt1);
    assert(dt1 == NULL);

    for (size_t i = 0; i < size; i++) {
        assert(parse_dt1(i) == NULL);
    }
    buffer[pixels + 256 + 2] = 31; // The run leaves the block
    assert(parse_dt1(size) == NULL);
}

static void test_ds1(void) {
    memset(buffer, 0, sizeof(buffer));
    length = 0;
    add32(18);
    add32(1); // Width - 1
    add32(0); // Height - 1
    add32(0);
    add32(0);
    add32(1);
    memcpy(buffer + length, "a.tg1", 6);
    length += 6;
    add32(1);
    add32(1);
    add32(0x80000000U | (0x25U << 20) | (7U << 8) | 1U); // Wall
    add32(0);
    add32(3); // Orientation
    add32(0);
    add32(0); // Floor
    add32((2U << 20) | (4U << 8) | 0xC2U);
    add32(0); // Shadow
    add32(0);
    add32(2); // Objects: type, id, position and flags
    const uint32_t objects[] = {2, 52, 3, 4, 0, 1, 7, 5, 2, 0};
    for (size_t i = 0; i < sizeof(objects) / sizeof(objects[0]); i++) {
        add32(objects[i]);
    }
    const size_t   path_count = length;
    const uint32_t paths[]    = {2, 1, 9, 9, 1, 1, 1, 2, 5, 2, 6, 3, 1, 8, 4, 2}; // The first one has no owner
    for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); i++) {
        add32(paths[i]);
    }

    DS1 *ds1 = parse_ds1(length);
    assert(ds1 != NULL && ds1->width == 2 && ds1->height == 1 && ds1->act == 1);
    const DS1Cell *wall = &ds1->walls[0][0];
    assert(wall->present && wall->hidden && wall->orientation == 3 && wall->main_index == 0x25 && wall->sub_index == 7);
    assert(!ds1->floors[0][0].present);
    assert(ds1->floors[0][1].present && !ds1->floors[0][1].hidden);
    assert(ds1->floors[0][1].main_index == 2 && ds1->floors[0][1].sub_index == 4);
    assert(ds1->object_count == 2);
    assert(ds1->objects[0].type == DS1_OBJECT_ITEM && ds1->objects[0].id == 52 && ds1->objects[0].path == NULL);
    const DS1Object *npc = &ds1->objects[1];
    assert(npc->type == DS1_OBJECT_CHARACTER && npc->id == 7 && npc->position.x == 5 && npc->position.y == 2);
    assert(npc->path_length == 2 && npc->path[0].x == 6 && npc->path[1].x == 8 && npc->path[1].y == 4);
    DS1_Destroy(&ds1);

    for (size_t i = 0; i < length; i++) {
        assert(parse_ds1(i) == NULL);
    }
    put32(path_count + 4, 0xFFFFFFFF);
    assert(parse_ds1(length) == NULL);
    put32(path_count - 44, 0xFFFFFFFF); // Number of objects
    assert(parse_ds1(length) == NULL);
    put32(4, 0xFFFFFFFF);
    assert(parse_ds1(length) == NULL);
}

static void test_data_table(void) {
    const char text[] = "Name\tId\tFile 1\r\nFirst\t1\tone\r\nEmpty\t\t\r\nSecond\t22\r\n";
    DataTable *table  = DataTable_Parse(text, sizeof(text) - 1);
    assert(table != NULL);
    assert(DataTable_FindRow(table, "Id", 0) == DATA_TABLE_NOT_FOUND);
    const int row = DataTable_FindRow(table, "Id", 22);
    assert(row == 2);
    assert(strcmp(DataTable_GetString(table, row, "Name"), "Second") == 0);
    assert(DataTable_FindRowByText(table, "Name", "Second") == 2);
    assert(DataTable_FindRowByText(table, "Name", "Third") == DATA_TABLE_NOT_FOUND);
    assert(strcmp(DataTable_GetString(table, row, "File 1"), "") == 0);
    assert(strcmp(DataTable_GetString(table, 0, "File 1"), "one") == 0);
    assert(strcmp(DataTable_GetString(table, 0, "Missing"), "") == 0);
    assert(strcmp(DataTable_GetString(table, 99, "Name"), "") == 0);
    DataTable_Destroy(&table);
}

int main(void) {
    test_dt1();
    test_ds1();
    test_data_table();
    return 0;
}

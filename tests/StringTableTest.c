#undef NDEBUG
#include "../src/types/StringTable.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#define NODES (21 + (2 * 2))
#define TEXTS (NODES + (3 * 17))

static void write_node(uint8_t *data, int node, int key, int value) {
    uint8_t *start = data + NODES + (node * 17);
    start[0]       = 1;
    start[7]       = (uint8_t)key;
    start[11]      = (uint8_t)value;
}

int main(void) {
    // Two texts in three nodes, the first one is empty
    uint8_t data[TEXTS + 14] = {0};
    data[2]                  = 2;
    data[4]                  = 3;
    data[21]                 = 2;
    data[23]                 = 1;
    memcpy(data + TEXTS, "one\0Uno\0b\0Due", 14);
    write_node(data, 2, TEXTS, TEXTS + 4);
    write_node(data, 1, TEXTS + 8, TEXTS + 10);

    StringTable *table = StringTable_Parse(data, sizeof(data));
    assert(table != NULL);
    assert(strcmp(StringTable_Find(table, "one"), "Uno") == 0);
    assert(strcmp(StringTable_Find(table, "b"), "Due") == 0);
    assert(StringTable_Find(table, "Uno") == NULL);
    StringTable_Destroy(&table);
    assert(table == NULL);

    // Files that end too early are invalid or have fewer texts, but nothing outside of them is read
    for (size_t size = 0; size < sizeof(data); size++) {
        uint8_t *copy = malloc(size + 1);
        assert(copy != NULL);
        memcpy(copy, data, size);
        copy  = realloc(copy, size == 0 ? 1 : size);
        table = StringTable_Parse(copy, size);
        assert((table == NULL) == (size < TEXTS));
        if (table != NULL) {
            StringTable_Find(table, "b");
        }
        StringTable_Destroy(&table);
        free(copy);
    }

    // Broken references are skipped
    data[23] = 200;
    write_node(data, 2, 255, TEXTS);
    table = StringTable_Parse(data, sizeof(data));
    assert(table != NULL && StringTable_Find(table, "one") == NULL && StringTable_Find(table, "b") == NULL);
    StringTable_Destroy(&table);
    return 0;
}

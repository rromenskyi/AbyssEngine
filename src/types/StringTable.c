#include "StringTable.h"
#include <stdlib.h>
#include <string.h>

#define HEADER_SIZE 21
#define INDEX_SIZE  2
#define NODE_SIZE   17

typedef struct StringEntry {
    const char *key;
    const char *value;
} StringEntry;

struct StringTable {
    char        *data; // Followed by a terminator
    StringEntry *entries;
    size_t       count;
};

static uint32_t StringTable__ReadNumber(const uint8_t *data, int bytes) {
    uint32_t result = 0;
    for (int i = 0; i < bytes; i++) {
        result |= (uint32_t)data[i] << (i * 8);
    }
    return result;
}

StringTable *StringTable_Parse(const uint8_t *data, size_t size) {
    if (size < HEADER_SIZE) {
        return NULL;
    }
    const size_t count = StringTable__ReadNumber(data + 2, 2);
    const size_t nodes = StringTable__ReadNumber(data + 4, 4);
    const size_t first = HEADER_SIZE + (count * INDEX_SIZE); // Of the nodes
    if (first > size || nodes > (size - first) / NODE_SIZE) {
        return NULL;
    }

    StringTable *result = calloc(1, sizeof(StringTable));
    if (result == NULL) {
        return NULL;
    }
    result->data    = malloc(size + 1);
    result->entries = calloc(count + 1, sizeof(StringEntry));
    if (result->data == NULL || result->entries == NULL) {
        StringTable_Destroy(&result);
        return NULL;
    }
    memcpy(result->data, data, size);
    result->data[size] = '\0';

    for (size_t i = 0; i < count; i++) {
        const size_t index = StringTable__ReadNumber(data + HEADER_SIZE + (i * INDEX_SIZE), 2);
        if (index >= nodes) {
            continue;
        }
        // The node starts with a flag, its number and the hash of the key
        const uint8_t *node  = data + first + (index * NODE_SIZE);
        const size_t   key   = StringTable__ReadNumber(node + 7, 4);
        const size_t   value = StringTable__ReadNumber(node + 11, 4);
        if (node[0] != 0 && key < size && value < size) {
            result->entries[result->count++] = (StringEntry){result->data + key, result->data + value};
        }
    }
    return result;
}

void StringTable_Destroy(StringTable **table) {
    if (*table == NULL) {
        return;
    }
    free((*table)->entries);
    free((*table)->data);
    free(*table);
    *table = NULL;
}

const char *StringTable_Find(const StringTable *table, const char *key) {
    for (size_t i = 0; i < table->count; i++) {
        if (strcmp(table->entries[i].key, key) == 0) {
            return table->entries[i].value;
        }
    }
    return NULL;
}

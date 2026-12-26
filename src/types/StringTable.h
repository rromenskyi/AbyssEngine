#ifndef ABYSS_STRING_TABLE_H
#define ABYSS_STRING_TABLE_H

#include <stddef.h>
#include <stdint.h>

// Texts of the game by name (TBL files)
typedef struct StringTable StringTable;

StringTable *StringTable_Parse(const uint8_t *data, size_t size); // Returns NULL if the data is invalid
void         StringTable_Destroy(StringTable **table);
const char  *StringTable_Find(const StringTable *table, const char *key); // Returns NULL if there is no such text

#endif // ABYSS_STRING_TABLE_H

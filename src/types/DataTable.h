#ifndef ABYSS_DATA_TABLE_H
#define ABYSS_DATA_TABLE_H

#include <stddef.h>
#include <stdint.h>

#define DATA_TABLE_NOT_FOUND (-1)

// Tab separated text table with column names in the first line
typedef struct DataTable DataTable;

DataTable  *DataTable_Parse(const char *text, size_t size); // Returns NULL if out of memory
void        DataTable_Destroy(DataTable **table);
int         DataTable_GetRowCount(const DataTable *table);
int         DataTable_FindRow(const DataTable *table, const char *column, int32_t value);
int         DataTable_FindRowByText(const DataTable *table, const char *column, const char *value);
const char *DataTable_GetString(const DataTable *table, int row, const char *column); // Empty if there is no such cell
int32_t     DataTable_GetInt(const DataTable *table, int row, const char *column);

#endif // ABYSS_DATA_TABLE_H

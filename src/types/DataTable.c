#include "DataTable.h"
#include <stdlib.h>
#include <string.h>

struct DataTable {
    char  *text;  // Cells are separated by terminators
    char **cells; // Row by row, the first row holds the column names; missing cells are NULL
    int    columns;
    int    rows; // Without the column names
};

DataTable *DataTable_Parse(const char *text, size_t size) {
    DataTable *result = calloc(1, sizeof(DataTable));
    if (result == NULL) {
        return NULL;
    }
    result->text = malloc(size + 1);
    if (result->text == NULL) {
        free(result);
        return NULL;
    }
    memcpy(result->text, text, size);
    result->text[size] = '\0';

    size_t lines    = 1;
    result->columns = 1;
    for (size_t i = 0; i < size; i++) {
        if (text[i] == '\n') {
            lines++;
        } else if (text[i] == '\t' && lines == 1) {
            result->columns++;
        }
    }

    result->cells = calloc(lines * (size_t)result->columns, sizeof(char *));
    if (result->cells == NULL) {
        DataTable_Destroy(&result);
        return NULL;
    }

    size_t line   = 0;
    int    column = 0;
    char  *start  = result->text;
    for (size_t i = 0; i <= size; i++) {
        char *ch = &result->text[i];
        if (*ch == '\r') {
            *ch = '\0';
            continue;
        }
        if (i < size && *ch != '\t' && *ch != '\n') {
            continue;
        }

        const char separator = *ch;
        *ch                  = '\0';
        if (column < result->columns) {
            result->cells[(line * (size_t)result->columns) + (size_t)column] = start;
        }
        start = ch + 1;
        column++;
        if (separator == '\n') {
            line++;
            column = 0;
        }
    }

    result->rows = (int)lines - 1;
    return result;
}

void DataTable_Destroy(DataTable **table) {
    if (*table == NULL) {
        return;
    }
    free((*table)->cells);
    free((*table)->text);
    free(*table);
    *table = NULL;
}

int DataTable_GetRowCount(const DataTable *table) { return table->rows; }

const char *DataTable_GetString(const DataTable *table, int row, const char *column) {
    if (row < 0 || row >= table->rows) {
        return "";
    }
    for (int i = 0; i < table->columns; i++) {
        if (table->cells[i] != NULL && strcmp(table->cells[i], column) == 0) {
            const char *cell = table->cells[(((size_t)row + 1) * (size_t)table->columns) + (size_t)i];
            return cell == NULL ? "" : cell;
        }
    }
    return "";
}

int32_t DataTable_GetInt(const DataTable *table, int row, const char *column) {
    return (int32_t)strtol(DataTable_GetString(table, row, column), NULL, 10);
}

int DataTable_FindRow(const DataTable *table, const char *column, int32_t value) {
    for (int row = 0; row < table->rows; row++) {
        if (*DataTable_GetString(table, row, column) != '\0' && DataTable_GetInt(table, row, column) == value) {
            return row;
        }
    }
    return DATA_TABLE_NOT_FOUND;
}

int DataTable_FindRowByText(const DataTable *table, const char *column, const char *value) {
    for (int row = 0; row < table->rows; row++) {
        if (strcmp(DataTable_GetString(table, row, column), value) == 0) {
            return row;
        }
    }
    return DATA_TABLE_NOT_FOUND;
}

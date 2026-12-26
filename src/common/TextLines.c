#include "TextLines.h"
#include <string.h>

void TextLines_Split(TextLines *result, const char *text, int columns) {
    const size_t limit = columns < 1 ? 1 : (columns >= TEXT_LINE_LENGTH ? TEXT_LINE_LENGTH - 1 : (size_t)columns);
    result->count      = 0;
    while (*text != '\0' && result->count < TEXT_LINES_MAX) {
        const size_t line   = strcspn(text, "\n");
        size_t       length = line;
        if (length > limit) {
            length = limit;
            while (length > 0 && text[length] != ' ') {
                length--;
            }
            length = length == 0 ? limit : length; // A single long word
        }
        const char *next  = text + length;
        next             += length == line ? (*next == '\n') : strspn(next, " ");
        next             += length != line && *next == '\n'; // Only spaces were left of the line
        while (length > 0 && text[length - 1] == ' ') {
            length--;
        }
        memcpy(result->lines[result->count], text, length);
        result->lines[result->count++][length] = '\0';
        text                                   = next;
    }
}

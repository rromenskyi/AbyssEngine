#undef NDEBUG
#include "../src/common/TextLines.h"
#include <assert.h>
#include <string.h>

static TextLines result;

int main(void) {
    TextLines_Split(&result, "", 10);
    assert(result.count == 0);

    // Line breaks are kept, spaces at the end are not
    TextLines_Split(&result, "One \ntwo\n \nthree\n", 10);
    assert(result.count == 4);
    assert(strcmp(result.lines[0], "One") == 0 && strcmp(result.lines[1], "two") == 0);
    assert(strcmp(result.lines[2], "") == 0 && strcmp(result.lines[3], "three") == 0);

    // Long lines are broken between words, or within them if there is no other way
    TextLines_Split(&result, "aaa bbb ccc\nabcdefghij", 7);
    assert(result.count == 4);
    assert(strcmp(result.lines[0], "aaa bbb") == 0 && strcmp(result.lines[1], "ccc") == 0);
    assert(strcmp(result.lines[2], "abcdefg") == 0 && strcmp(result.lines[3], "hij") == 0);
    TextLines_Split(&result, "aaaa   \nb", 4);
    assert(result.count == 2 && strcmp(result.lines[1], "b") == 0);

    // Too much text and too long lines
    char text[5000];
    memset(text, 'x', sizeof(text) - 1);
    text[sizeof(text) - 1] = '\0';
    TextLines_Split(&result, text, 1000);
    assert(result.count == TEXT_LINES_MAX && strlen(result.lines[0]) == TEXT_LINE_LENGTH - 1);
    return 0;
}

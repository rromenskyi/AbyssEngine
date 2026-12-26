#ifndef ABYSS_TEXT_LINES_H
#define ABYSS_TEXT_LINES_H

#define TEXT_LINE_LENGTH 64
#define TEXT_LINES_MAX   64

// A text broken into lines. What does not fit is left out.
typedef struct TextLines {
    char lines[TEXT_LINES_MAX][TEXT_LINE_LENGTH];
    int  count;
} TextLines;

// Keeps the line breaks of the text and adds others between words to get lines of at most so many characters
void TextLines_Split(TextLines *result, const char *text, int columns);

#endif // ABYSS_TEXT_LINES_H

#ifndef ABYSS_TEXTBOX_H
#define ABYSS_TEXTBOX_H

#include <stdbool.h>
#include <stdint.h>

typedef struct TextBox TextBox;

// Decides whether ch may be appended to the (already accepted) text.
typedef bool (*TextBoxFilter)(const char *text, char ch);

// Only one text box can exist at a time, as it owns the text input of the input manager.
TextBox    *TextBox_Create(int x, int y, uint32_t max_length, TextBoxFilter filter);
void        TextBox_Destroy(TextBox **text_box);
void        TextBox_Draw(const TextBox *text_box);
const char *TextBox_GetText(const TextBox *text_box);

// Processes keyboard input; anything typed while the text box is not active is discarded.
void TextBox_Update(TextBox *text_box, uint64_t delta, bool active);

#endif // ABYSS_TEXTBOX_H

#ifndef ABYSS_BUTTON_H
#define ABYSS_BUTTON_H

#include <stdbool.h>

typedef struct Button Button;

typedef enum ButtonStyle { BUTTON_STYLE_WIDE, BUTTON_STYLE_MEDIUM, BUTTON_STYLE_TALL, BUTTON_STYLE_SMALL } ButtonStyle;

// The text may consist of two lines separated by a line break.
Button *Button_Create(ButtonStyle style, const char *text, int x, int y);
void    Button_Destroy(Button **button);
void    Button_SetEnabled(Button *button, bool enabled); // Disabled buttons are darkened and ignore clicks
void    Button_Draw(const Button *button);

// Processes mouse input; returns true once when the button has been clicked (pressed and released over it).
bool Button_Update(Button *button);

#endif // ABYSS_BUTTON_H

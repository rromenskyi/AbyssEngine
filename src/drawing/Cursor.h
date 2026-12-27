#ifndef ABYSS_CURSOR_H
#define ABYSS_CURSOR_H

#include <stdbool.h>

enum CursorType { CURSOR_STANDARD, CURSOR_PRESSED, CURSOR_IDENTIFY };

void Cursor_CreateSingleton(void);
void Cursor_Destroy(void);
void Cursor_Update(void); // Call this once per frame
void Cursor_Draw(void);
void Cursor_SetType(enum CursorType cursor_type);
void Cursor_SetVisible(bool visible);

// The system may bring its cursor back, call this again when the window gets the focus
void Cursor_HideSystemCursor(void);

#endif // ABYSS_CURSOR_H

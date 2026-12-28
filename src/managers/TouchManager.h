#ifndef ABYSS_TOUCH_MANAGER_H
#define ABYSS_TOUCH_MANAGER_H

#include "../common/Touch.h"
#include <SDL3/SDL.h>

// Tells what is at a place of the screen
typedef TouchPlace (*TouchPlaceQuery)(void *context, int x, int y);

// Draws the picture of a button. Returns false if it has none, then its name is written.
typedef bool (*TouchIconDrawer)(void *context, TouchButton button, const SDL_Rect *area);

// Only for computers without a mouse. Without the singleton the other functions do nothing.
void TouchManager_InitializeSingleton(void);
void TouchManager_DestroySingleton(void);
bool TouchManager_IsActive(void);
bool TouchManager_ProcessSdlEvent(const SDL_Event *sdl_event);
void TouchManager_Update(uint64_t delta); // Before the scene
void TouchManager_Draw(void);             // After it

void TouchManager_SetOnline(bool online); // Shows also those for talking to others

// Shows the buttons for a game. Everywhere else the whole screen is a panel, NULL returns to that.
void TouchManager_SetQuery(TouchPlaceQuery query, TouchIconDrawer draw_icon, void *context);

// The buttons for fights. See Touch.h
bool TouchManager_IsHeld(TouchButton button);
bool TouchManager_TakePress(TouchButton button);
bool TouchManager_GetPull(TouchButton button, int *x, int *y);

#endif // ABYSS_TOUCH_MANAGER_H

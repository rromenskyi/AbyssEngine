#ifndef ABYSS_TOUCH_H
#define ABYSS_TOUCH_H

#include <stdbool.h>
#include <stdint.h>

// Turns fingers into what a mouse would do. Knows nothing about the screen and the system.
//
// In the world a finger is the held left button. Buttons and empty places of panels are clicked. A touch of an item is
// a click with the right button, and pulling it carries it to where the finger ends. In the belt a short touch drinks.
#define TOUCH_MAX_FINGERS 10

typedef enum TouchPlace {
    TOUCH_PLACE_WORLD,
    TOUCH_PLACE_HAND, // Something is carried: every touch is a click
    TOUCH_PLACE_BELT,
    TOUCH_PLACE_ITEM, // Touching tells what can be done with it, pulling carries it
    TOUCH_PLACE_WARE, // The same, but nobody carries things out of a shop
    TOUCH_PLACE_MENU  // Everything is a click, except pulling
} TouchPlace;

// Buttons on the screen. They work as long as they are held, except for the names, which stay after a short touch.
typedef enum TouchButton {
    TOUCH_BUTTON_ATTACK,
    TOUCH_BUTTON_SKILL_1, // Those of the first function keys
    TOUCH_BUTTON_SKILL_2,
    TOUCH_BUTTON_SKILL_3,
    TOUCH_BUTTON_POTION,
    TOUCH_BUTTON_NAMES, // Alt
    TOUCH_BUTTON_TALK,
    TOUCH_BUTTON_CHAT, // Works like Return
    TOUCH_BUTTON_COUNT
} TouchButton;

typedef enum TouchActionType {
    TOUCH_ACTION_MOVE,
    TOUCH_ACTION_LEFT_DOWN,
    TOUCH_ACTION_LEFT_UP,
    TOUCH_ACTION_RIGHT_DOWN,
    TOUCH_ACTION_RIGHT_UP
} TouchActionType;

typedef struct TouchAction {
    TouchActionType type;
    int             x;
    int             y;
} TouchAction;

typedef struct Touch Touch;

Touch *Touch_Create(void);
void   Touch_Destroy(Touch **touch);

// The place is where the finger comes down
void Touch_Press(Touch *touch, int64_t finger, int x, int y, TouchPlace place);
void Touch_PressButton(Touch *touch, int64_t finger, int x, int y, TouchButton button);
void Touch_Move(Touch *touch, int64_t finger, int x, int y);
void Touch_Release(Touch *touch, int64_t finger, int x, int y);
void Touch_Reset(Touch *touch); // Forgets the fingers and switches all buttons off
void Touch_Update(Touch *touch, uint64_t delta);
bool Touch_IsBusy(const Touch *touch); // Another finger is the mouse already
bool Touch_IsOn(const Touch *touch, TouchButton button);
bool Touch_TakePress(Touch *touch, TouchButton button); // True once after each touch, even after the shortest one

// How far the finger has moved since it touched the button, to aim with it. Returns false if it is still at its place.
bool Touch_GetPull(const Touch *touch, TouchButton button, int *x, int *y);

// At most one press or release each time, so that the game sees all of them. Returns false if there is nothing to do.
bool Touch_TakeAction(Touch *touch, TouchAction *action);

#endif // ABYSS_TOUCH_H

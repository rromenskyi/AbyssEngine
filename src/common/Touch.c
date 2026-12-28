#include "Touch.h"
#include "Logging.h"
#include <stdlib.h>
#include <string.h>

#define HOLD_TIME   450 // Milliseconds until a touch is a long one
#define PULL_LENGTH 14  // How far a finger has to move to carry something
#define AIM_LENGTH  24  // The same to aim from a button
#define MAX_ACTIONS 32
#define NO_FINGER   (-1)

typedef struct Finger {
    bool       used;
    int64_t    id;
    int        button; // Below it, or TOUCH_BUTTON_COUNT
    TouchPlace place;
    int        start_x;
    int        start_y;
    int        x;
    int        y;
    uint64_t   time;
    bool       pulled; // Something was taken at the start
    bool       done;   // The long touch was used
} Finger;

struct Touch {
    Finger      fingers[TOUCH_MAX_FINGERS];
    int         pointer; // The finger that is the mouse, or NO_FINGER
    bool        buttons[TOUCH_BUTTON_COUNT];
    bool        was_on[TOUCH_BUTTON_COUNT]; // Before the current touch
    bool        pressed[TOUCH_BUTTON_COUNT];
    TouchAction actions[MAX_ACTIONS];
    int         action_count;
    bool        left_down; // What the game has seen
    bool        right_down;
    int         last_x;
    int         last_y;
};

Touch *Touch_Create(void) {
    Touch *result = calloc(1, sizeof(Touch));
    FAIL_IF_NULL(result);
    result->pointer = NO_FINGER;
    return result;
}

void Touch_Destroy(Touch **touch) {
    free(*touch);
    *touch = NULL;
}

static void Touch__Add(Touch *touch, TouchActionType type, int x, int y) {
    TouchAction *last = touch->action_count > 0 ? &touch->actions[touch->action_count - 1] : NULL;
    if (type == TOUCH_ACTION_MOVE && last != NULL && last->type == TOUCH_ACTION_MOVE) {
        *last = (TouchAction){type, x, y}; // Only the last place matters
    } else if (touch->action_count < MAX_ACTIONS) {
        touch->actions[touch->action_count++] = (TouchAction){type, x, y};
    }
}

static void Touch__Click(Touch *touch, bool right, int x, int y) {
    Touch__Add(touch, TOUCH_ACTION_MOVE, x, y);
    Touch__Add(touch, right ? TOUCH_ACTION_RIGHT_DOWN : TOUCH_ACTION_LEFT_DOWN, x, y);
    Touch__Add(touch, right ? TOUCH_ACTION_RIGHT_UP : TOUCH_ACTION_LEFT_UP, x, y);
}

static int Touch__Find(const Touch *touch, int64_t id) {
    for (int i = 0; i < TOUCH_MAX_FINGERS; i++) {
        if (touch->fingers[i].used && touch->fingers[i].id == id) {
            return i;
        }
    }
    return NO_FINGER;
}

static int Touch__AddFinger(Touch *touch, int64_t id, int button) {
    for (int i = 0; i < TOUCH_MAX_FINGERS && Touch__Find(touch, id) == NO_FINGER; i++) {
        if (!touch->fingers[i].used) {
            touch->fingers[i] = (Finger){.used = true, .id = id, .button = button};
            return i;
        }
    }
    return NO_FINGER;
}

void Touch_Press(Touch *touch, int64_t id, int x, int y, TouchPlace place) {
    const int index = touch->pointer == NO_FINGER ? Touch__AddFinger(touch, id, TOUCH_BUTTON_COUNT) : NO_FINGER;
    if (index == NO_FINGER) {
        return; // There is only one mouse
    }
    Finger *finger  = &touch->fingers[index];
    touch->pointer  = index;
    finger->place   = place;
    finger->start_x = finger->x = x;
    finger->start_y = finger->y = y;
    Touch__Add(touch, TOUCH_ACTION_MOVE, x, y);
    if (place == TOUCH_PLACE_WORLD) {
        Touch__Add(touch, TOUCH_ACTION_LEFT_DOWN, x, y);
    }
}

void Touch_PressButton(Touch *touch, int64_t id, int x, int y, TouchButton button) {
    const int index = Touch__AddFinger(touch, id, button);
    if (index != NO_FINGER) {
        touch->fingers[index].start_x = touch->fingers[index].x = x;
        touch->fingers[index].start_y = touch->fingers[index].y = y;
        touch->pressed[button]                                  = true;
        touch->was_on[button]                                   = touch->buttons[button];
        touch->buttons[button]                                  = true;
    }
}

void Touch_Move(Touch *touch, int64_t id, int x, int y) {
    const int index = Touch__Find(touch, id);
    if (index == NO_FINGER) {
        return;
    }
    Finger *finger = &touch->fingers[index];
    finger->x      = x;
    finger->y      = y;
    if (index != touch->pointer) {
        return;
    }
    if (finger->place != TOUCH_PLACE_WORLD && !finger->pulled && !finger->done &&
        abs(x - finger->start_x) + abs(y - finger->start_y) > PULL_LENGTH) {
        finger->pulled = true;
        if (finger->place == TOUCH_PLACE_WARE || finger->place == TOUCH_PLACE_MENU) {
            finger->done = true;
        } else {
            Touch__Click(touch, false, finger->start_x, finger->start_y);
        }
    }
    Touch__Add(touch, TOUCH_ACTION_MOVE, x, y);
}

void Touch_Release(Touch *touch, int64_t id, int x, int y) {
    const int index = Touch__Find(touch, id);
    if (index == NO_FINGER) {
        return;
    }
    Touch_Move(touch, id, x, y);
    const Finger finger        = touch->fingers[index];
    touch->fingers[index].used = false;
    if (finger.button != TOUCH_BUTTON_COUNT) {
        const bool stays              = finger.button == TOUCH_BUTTON_NAMES;
        touch->buttons[finger.button] = stays && finger.time < HOLD_TIME && !touch->was_on[finger.button];
        return;
    }
    touch->pointer = NO_FINGER;
    if (finger.place == TOUCH_PLACE_WORLD) {
        Touch__Add(touch, TOUCH_ACTION_LEFT_UP, x, y);
    } else if (!finger.done) {
        const bool right =
            finger.place == TOUCH_PLACE_BELT || finger.place == TOUCH_PLACE_ITEM || finger.place == TOUCH_PLACE_WARE;
        Touch__Click(touch, right && !finger.pulled, x, y);
    }
}

void Touch_Reset(Touch *touch) {
    touch->action_count = 0; // What has not happened yet is not wanted any more
    if (touch->left_down) {
        Touch__Add(touch, TOUCH_ACTION_LEFT_UP, touch->last_x, touch->last_y);
    }
    if (touch->right_down) {
        Touch__Add(touch, TOUCH_ACTION_RIGHT_UP, touch->last_x, touch->last_y);
    }
    memset(touch->fingers, 0, sizeof(touch->fingers));
    memset(touch->buttons, 0, sizeof(touch->buttons));
    memset(touch->pressed, 0, sizeof(touch->pressed));
    touch->pointer = NO_FINGER;
}

void Touch_Update(Touch *touch, uint64_t delta) {
    for (int i = 0; i < TOUCH_MAX_FINGERS; i++) {
        Finger *finger = &touch->fingers[i];
        if (!finger->used) {
            continue;
        }
        finger->time += delta;
        const bool waits =
            finger->place == TOUCH_PLACE_BELT || finger->place == TOUCH_PLACE_ITEM || finger->place == TOUCH_PLACE_WARE;
        if (i == touch->pointer && waits && !finger->pulled && !finger->done && finger->time >= HOLD_TIME) {
            finger->done = true;
            Touch__Click(touch, finger->place != TOUCH_PLACE_BELT, finger->x, finger->y);
        }
    }
}

bool Touch_IsBusy(const Touch *touch) { return touch->pointer != NO_FINGER; }

bool Touch_IsOn(const Touch *touch, TouchButton button) { return touch->buttons[button]; }

bool Touch_TakePress(Touch *touch, TouchButton button) {
    const bool result      = touch->pressed[button];
    touch->pressed[button] = false;
    return result;
}

bool Touch_GetPull(const Touch *touch, TouchButton button, int *x, int *y) {
    for (int i = 0; i < TOUCH_MAX_FINGERS; i++) {
        const Finger *finger = &touch->fingers[i];
        if (finger->used && finger->button == (int)button) {
            *x = finger->x - finger->start_x;
            *y = finger->y - finger->start_y;
            return abs(*x) + abs(*y) > AIM_LENGTH;
        }
    }
    return false;
}

bool Touch_TakeAction(Touch *touch, TouchAction *action) {
    if (touch->action_count == 0) {
        return false;
    }
    *action       = touch->actions[0];
    touch->last_x = action->x;
    touch->last_y = action->y;
    if (action->type == TOUCH_ACTION_LEFT_DOWN || action->type == TOUCH_ACTION_LEFT_UP) {
        touch->left_down = action->type == TOUCH_ACTION_LEFT_DOWN;
    } else if (action->type != TOUCH_ACTION_MOVE) {
        touch->right_down = action->type == TOUCH_ACTION_RIGHT_DOWN;
    }
    touch->action_count--;
    memmove(&touch->actions[0], &touch->actions[1], (size_t)touch->action_count * sizeof(TouchAction));
    return true;
}

#include "TouchManager.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../drawing/Draw.h"
#include "../drawing/GamePanels.h"
#include "../drawing/Label.h"
#include "../drawing/Screen.h"
#include "InputManager.h"
#include <stdlib.h>

#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600
#define SCROLL_STEP   40 // How far a finger moves a list by one row

// The right thumb fights, the left one has the rest. All of them are above the globes.
static const SDL_Rect button_areas[TOUCH_BUTTON_COUNT] = {
    [TOUCH_BUTTON_ATTACK] = {704, 404, 88, 88},
      [TOUCH_BUTTON_SKILL_1] = {636, 436, 60, 60},
    [TOUCH_BUTTON_SKILL_2] = {644, 368, 60, 60},
      [TOUCH_BUTTON_SKILL_3] = {712, 336, 60, 60},
    [TOUCH_BUTTON_POTION] = {732, 262, 60, 60},
      [TOUCH_BUTTON_NAMES] = {8,   444, 60, 48},
    [TOUCH_BUTTON_TALK] = {8,   388, 60, 48},
      [TOUCH_BUTTON_CHAT] = {8,   332, 60, 48},
};

typedef struct TouchManager {
    Touch          *touch;
    TouchPlaceQuery query;
    TouchIconDrawer draw_icon;
    void           *context;
    bool            online;
    int             drink; // The place in the belt that another finger has touched, or -1
    int64_t         scroller;
    int             scroll_y;
    bool            sent[SDL_SCANCODE_COUNT]; // Keys that are down because of fingers
    Label          *labels[TOUCH_BUTTON_COUNT];
} TouchManager;

static TouchManager *touch_manager = NULL;

void TouchManager_InitializeSingleton(void) {
    static const char *const names[TOUCH_BUTTON_COUNT] = {"Attack", "1", "2", "3", "Drink", "Names", "Talk", "Chat"};
    touch_manager                                      = calloc(1, sizeof(TouchManager));
    FAIL_IF_NULL(touch_manager);
    touch_manager->touch = Touch_Create();
    touch_manager->drink = -1;
    for (int i = 0; i < TOUCH_BUTTON_COUNT; i++) {
        touch_manager->labels[i] = Label_Create(FONTS_FONT16, PALETTE_UNITS);
        Label_SetAlignment(touch_manager->labels[i], LABEL_ALIGN_CENTER, LABEL_ALIGN_CENTER);
        Label_SetText(touch_manager->labels[i], names[i]);
    }
}

void TouchManager_DestroySingleton(void) {
    if (touch_manager == NULL) {
        return;
    }
    for (int i = 0; i < TOUCH_BUTTON_COUNT; i++) {
        Label_Destroy(&touch_manager->labels[i]);
    }
    Touch_Destroy(&touch_manager->touch);
    free(touch_manager);
    touch_manager = NULL;
}

bool TouchManager_IsActive(void) { return touch_manager != NULL; }

void TouchManager_SetOnline(bool online) {
    if (touch_manager != NULL) {
        touch_manager->online = online;
    }
}

void TouchManager_SetQuery(TouchPlaceQuery query, TouchIconDrawer draw_icon, void *context) {
    if (touch_manager != NULL) {
        touch_manager->query     = query;
        touch_manager->draw_icon = draw_icon;
        touch_manager->context   = context;
        Touch_Reset(touch_manager->touch);
    }
}

static TouchPlace TouchManager__GetPlace(int x, int y) {
    return touch_manager->query == NULL ? TOUCH_PLACE_MENU : touch_manager->query(touch_manager->context, x, y);
}

// They make room for panels
static bool TouchManager__IsVisible(TouchButton button) {
    const SDL_Rect area = button_areas[button];
    return (button < TOUCH_BUTTON_TALK || touch_manager->online) &&
           TouchManager__GetPlace(area.x + (area.w / 2), area.y + (area.h / 2)) == TOUCH_PLACE_WORLD;
}

static void TouchManager__Press(int64_t finger, int x, int y) {
    const SDL_Point point = {x, y};
    for (int i = 0; i < TOUCH_BUTTON_COUNT; i++) {
        if (SDL_PointInRect(&point, &button_areas[i]) && TouchManager__IsVisible((TouchButton)i)) {
            Touch_PressButton(touch_manager->touch, finger, x, y, (TouchButton)i);
            return;
        }
    }
    const TouchPlace place = TouchManager__GetPlace(x, y);
    if (place == TOUCH_PLACE_BELT && Touch_IsBusy(touch_manager->touch)) {
        touch_manager->drink = GamePanels_FindBelt(x, y); // While walking
        return;
    }
    if (!Touch_IsBusy(touch_manager->touch)) {
        touch_manager->scroller = finger;
        touch_manager->scroll_y = y;
    }
    Touch_Press(touch_manager->touch, finger, x, y, place);
}

// Lists follow the finger
static void TouchManager__Scroll(int64_t finger, int y) {
    if (touch_manager->query != NULL || finger != touch_manager->scroller) {
        return;
    }
    const int steps          = (y - touch_manager->scroll_y) / SCROLL_STEP;
    touch_manager->scroll_y += steps * SCROLL_STEP;
    if (steps != 0) {
        SDL_Event event       = {.type = SDL_EVENT_MOUSE_WHEEL};
        event.wheel.integer_y = steps;
        InputManager_ProcessSdlEvent(&event);
    }
}

bool TouchManager_ProcessSdlEvent(const SDL_Event *sdl_event) {
    if (touch_manager == NULL) {
        return false;
    }
    int     x      = 0;
    int     y      = 0;
    int64_t finger = 0;
    if (sdl_event->type == SDL_EVENT_FINGER_DOWN || sdl_event->type == SDL_EVENT_FINGER_MOTION ||
        sdl_event->type == SDL_EVENT_FINGER_UP) {
        const int left  = -Screen_GetMargin();
        const int right = SCREEN_WIDTH + Screen_GetMargin() - 1;
        // Fingers may slip off the picture, but not start beside it
        if (sdl_event->type == SDL_EVENT_FINGER_DOWN &&
            (sdl_event->tfinger.x < left || sdl_event->tfinger.x > right || sdl_event->tfinger.y < 0 ||
             sdl_event->tfinger.y >= SCREEN_HEIGHT)) {
            return true;
        }
        x      = SDL_clamp((int)sdl_event->tfinger.x, left, right);
        y      = SDL_clamp((int)sdl_event->tfinger.y, 0, SCREEN_HEIGHT - 1);
        finger = (int64_t)sdl_event->tfinger.fingerID;
    }
    switch (sdl_event->type) {
    case SDL_EVENT_FINGER_DOWN:
        TouchManager__Press(finger, x, y);
        return true;
    case SDL_EVENT_FINGER_MOTION:
        Touch_Move(touch_manager->touch, finger, x, y);
        TouchManager__Scroll(finger, y);
        return true;
    case SDL_EVENT_FINGER_UP:
        Touch_Release(touch_manager->touch, finger, x, y);
        return true;
    case SDL_EVENT_MOUSE_MOTION:
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        return true;                // Made by SDL out of the same fingers
    case SDL_EVENT_FINGER_CANCELED: // The system has taken over, for example with a gesture
        Touch_Reset(touch_manager->touch);
        return true;
    case SDL_EVENT_WILL_ENTER_BACKGROUND:
        Touch_Reset(touch_manager->touch);
        return false;
    default:
        return false;
    }
}

// Leaves the keys of a real keyboard alone
static void TouchManager__SendKey(SDL_Scancode key, bool down) {
    if (touch_manager->sent[key] != down) {
        SDL_Event event          = {.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP};
        event.key.scancode       = key;
        touch_manager->sent[key] = down;
        InputManager_ProcessSdlEvent(&event);
    }
}

void TouchManager_Update(uint64_t delta) {
    TouchAction action;
    if (touch_manager == NULL) {
        return;
    }
    Touch_Update(touch_manager->touch, delta);
    while (Touch_TakeAction(touch_manager->touch, &action)) {
        const bool right = action.type == TOUCH_ACTION_RIGHT_DOWN || action.type == TOUCH_ACTION_RIGHT_UP;
        const bool down  = action.type == TOUCH_ACTION_LEFT_DOWN || action.type == TOUCH_ACTION_RIGHT_DOWN;
        SDL_Event  event = {.type = action.type == TOUCH_ACTION_MOVE ? SDL_EVENT_MOUSE_MOTION
                                    : down                           ? SDL_EVENT_MOUSE_BUTTON_DOWN
                                                                     : SDL_EVENT_MOUSE_BUTTON_UP};
        if (action.type == TOUCH_ACTION_MOVE) {
            event.motion.x = (float)action.x;
            event.motion.y = (float)action.y;
        } else {
            event.button.button = right ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT;
            event.button.x      = (float)action.x;
            event.button.y      = (float)action.y;
        }
        InputManager_ProcessSdlEvent(&event);
        if (action.type != TOUCH_ACTION_MOVE) {
            break; // The scene has to see it before the next one
        }
    }
    TouchManager__SendKey(SDL_SCANCODE_LALT, Touch_IsOn(touch_manager->touch, TOUCH_BUTTON_NAMES));
    TouchManager__SendKey(SDL_SCANCODE_V, Touch_IsOn(touch_manager->touch, TOUCH_BUTTON_TALK));
    for (int i = 0; i < BELT_COLUMNS; i++) {
        TouchManager__SendKey((SDL_Scancode)(SDL_SCANCODE_1 + i), touch_manager->drink == i);
    }
    touch_manager->drink = -1;
    TouchManager__SendKey(SDL_SCANCODE_RETURN, Touch_TakePress(touch_manager->touch, TOUCH_BUTTON_CHAT));
}

bool TouchManager_IsHeld(TouchButton button) {
    return touch_manager != NULL && Touch_IsOn(touch_manager->touch, button);
}

bool TouchManager_TakePress(TouchButton button) {
    return touch_manager != NULL && Touch_TakePress(touch_manager->touch, button);
}

bool TouchManager_GetPull(TouchButton button, int *x, int *y) {
    return touch_manager != NULL && Touch_GetPull(touch_manager->touch, button, x, y);
}

void TouchManager_Draw(void) {
    if (touch_manager == NULL || touch_manager->query == NULL) {
        return;
    }
    SDL_SetRenderDrawBlendMode(sdl_renderer, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < TOUCH_BUTTON_COUNT; i++) {
        if (!TouchManager__IsVisible((TouchButton)i)) {
            continue;
        }
        const SDL_Rect area = button_areas[i];
        const bool     on   = Touch_IsOn(touch_manager->touch, (TouchButton)i);
        SDL_SetRenderDrawColor(sdl_renderer, on ? 0x90 : 0x10, on ? 0x20 : 0x10, 0x10, on ? 0xD0 : 0x90);
        Draw_Fill(&area);
        SDL_SetRenderDrawColor(sdl_renderer, 0xC7, 0xB3, 0x77, 0xC0);
        Draw_Outline(&area);
        if (!touch_manager->draw_icon(touch_manager->context, (TouchButton)i, &area)) {
            Label_Draw(touch_manager->labels[i], area.x + (area.w / 2), area.y + (area.h / 2));
        }
    }
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF); // Used to clear the screen
}

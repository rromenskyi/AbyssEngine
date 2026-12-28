#include "TouchManager.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../drawing/Label.h"
#include "InputManager.h"
#include <stdlib.h>

#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600
#define BUTTON_X      738
#define BUTTON_Y      200
#define BUTTON_WIDTH  56
#define BUTTON_HEIGHT 44
#define BUTTON_PITCH  52

typedef struct TouchManager {
    Touch          *touch;
    TouchPlaceQuery query;
    void           *context;
    bool            online;
    bool            chat;
    Label          *labels[TOUCH_BUTTON_COUNT];
} TouchManager;

static TouchManager *touch_manager = NULL;

void TouchManager_InitializeSingleton(void) {
    static const char *const names[TOUCH_BUTTON_COUNT] = {"Skill", "Stand", "Names", "Talk", "Chat"};
    touch_manager                                      = calloc(1, sizeof(TouchManager));
    FAIL_IF_NULL(touch_manager);
    touch_manager->touch = Touch_Create();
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

void TouchManager_SetQuery(TouchPlaceQuery query, void *context) {
    if (touch_manager != NULL) {
        touch_manager->query   = query;
        touch_manager->context = context;
        Touch_Reset(touch_manager->touch);
    }
}

static TouchPlace TouchManager__GetPlace(int x, int y) {
    return touch_manager->query == NULL ? TOUCH_PLACE_PANEL : touch_manager->query(touch_manager->context, x, y);
}

static SDL_Rect TouchManager__GetArea(TouchButton button) {
    return (SDL_Rect){BUTTON_X, BUTTON_Y + ((int)button * BUTTON_PITCH), BUTTON_WIDTH, BUTTON_HEIGHT};
}

// They make room for panels
static bool TouchManager__IsVisible(TouchButton button) {
    const SDL_Rect area = TouchManager__GetArea(button);
    return (button < TOUCH_BUTTON_TALK || touch_manager->online) &&
           TouchManager__GetPlace(area.x + (area.w / 2), area.y + (area.h / 2)) == TOUCH_PLACE_WORLD;
}

static void TouchManager__Press(int64_t finger, int x, int y) {
    const SDL_Point point = {x, y};
    for (int i = 0; i < TOUCH_BUTTON_COUNT; i++) {
        const SDL_Rect area = TouchManager__GetArea((TouchButton)i);
        if (SDL_PointInRect(&point, &area) && TouchManager__IsVisible((TouchButton)i)) {
            Touch_PressButton(touch_manager->touch, finger, (TouchButton)i);
            return;
        }
    }
    Touch_Press(touch_manager->touch, finger, x, y, TouchManager__GetPlace(x, y));
}

bool TouchManager_ProcessSdlEvent(const SDL_Event *sdl_event) {
    if (touch_manager == NULL) {
        return false;
    }
    // SDL counts from 0 to 1 inside of the picture
    const int     x      = (int)(sdl_event->tfinger.x * SCREEN_WIDTH);
    const int     y      = (int)(sdl_event->tfinger.y * SCREEN_HEIGHT);
    const int64_t finger = (int64_t)sdl_event->tfinger.fingerId;
    switch (sdl_event->type) {
    case SDL_FINGERDOWN:
        TouchManager__Press(finger, x, y);
        return true;
    case SDL_FINGERMOTION:
        Touch_Move(touch_manager->touch, finger, x, y);
        return true;
    case SDL_FINGERUP:
        Touch_Release(touch_manager->touch, finger, x, y);
        return true;
    case SDL_MOUSEMOTION:
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP:
        return true; // Made by SDL out of the same fingers
    case SDL_APP_WILLENTERBACKGROUND:
        Touch_Reset(touch_manager->touch);
        return false;
    default:
        return false;
    }
}

static void TouchManager__SendKey(SDL_Scancode key, bool down) {
    if (InputManager_IsKeyPressed(key) != down) {
        SDL_Event event           = {.type = down ? SDL_KEYDOWN : SDL_KEYUP};
        event.key.keysym.scancode = key;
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
        SDL_Event  event = {.type = action.type == TOUCH_ACTION_MOVE ? SDL_MOUSEMOTION
                                    : down                           ? SDL_MOUSEBUTTONDOWN
                                                                     : SDL_MOUSEBUTTONUP};
        if (action.type == TOUCH_ACTION_MOVE) {
            event.motion.x = action.x;
            event.motion.y = action.y;
        } else {
            event.button.button = right ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT;
            event.button.x      = action.x;
            event.button.y      = action.y;
        }
        InputManager_ProcessSdlEvent(&event);
        if (action.type != TOUCH_ACTION_MOVE) {
            break; // The scene has to see it before the next one
        }
    }
    TouchManager__SendKey(SDL_SCANCODE_LSHIFT, Touch_IsOn(touch_manager->touch, TOUCH_BUTTON_STAND));
    TouchManager__SendKey(SDL_SCANCODE_LALT, Touch_IsOn(touch_manager->touch, TOUCH_BUTTON_NAMES));
    TouchManager__SendKey(SDL_SCANCODE_V, Touch_IsOn(touch_manager->touch, TOUCH_BUTTON_TALK));
    if (touch_manager->chat != Touch_IsOn(touch_manager->touch, TOUCH_BUTTON_CHAT)) { // Keyboards also have this key
        touch_manager->chat = !touch_manager->chat;
        TouchManager__SendKey(SDL_SCANCODE_RETURN, touch_manager->chat);
    }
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
        const SDL_Rect area = TouchManager__GetArea((TouchButton)i);
        const bool     on   = Touch_IsOn(touch_manager->touch, (TouchButton)i);
        SDL_SetRenderDrawColor(sdl_renderer, on ? 0x90 : 0x10, on ? 0x20 : 0x10, 0x10, on ? 0xD0 : 0x90);
        SDL_RenderFillRect(sdl_renderer, &area);
        SDL_SetRenderDrawColor(sdl_renderer, 0xC7, 0xB3, 0x77, 0xC0);
        SDL_RenderDrawRect(sdl_renderer, &area);
        Label_Draw(touch_manager->labels[i], area.x + (area.w / 2), area.y + (area.h / 2));
    }
    SDL_SetRenderDrawColor(sdl_renderer, 0, 0, 0, 0xFF); // Used to clear the screen
}

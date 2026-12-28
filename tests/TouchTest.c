#undef NDEBUG
#include "../src/common/Touch.h"
#include "../src/common/Logging.h"
#include <assert.h>
#include <stddef.h>

// The real one shows a window
void Log_Message(enum LogLevel level, const char *file, int line, const char *format, ...) {
    (void)level;
    (void)file;
    (void)line;
    (void)format;
}

static void expect(Touch *touch, TouchActionType type, int x, int y) {
    TouchAction action;
    assert(Touch_TakeAction(touch, &action) && action.type == type && action.x == x && action.y == y);
}

static void expect_nothing(Touch *touch) {
    TouchAction action;
    assert(!Touch_TakeAction(touch, &action));
}

static void expect_click(Touch *touch, bool right, int x, int y) {
    expect(touch, right ? TOUCH_ACTION_RIGHT_DOWN : TOUCH_ACTION_LEFT_DOWN, x, y);
    expect(touch, right ? TOUCH_ACTION_RIGHT_UP : TOUCH_ACTION_LEFT_UP, x, y);
}

int main(void) {
    Touch *touch = Touch_Create();

    // Walking: the button is held as long as the finger is there
    Touch_Press(touch, 5, 100, 100, TOUCH_PLACE_WORLD);
    expect(touch, TOUCH_ACTION_MOVE, 100, 100);
    expect(touch, TOUCH_ACTION_LEFT_DOWN, 100, 100);
    Touch_Move(touch, 5, 110, 100);
    Touch_Move(touch, 5, 200, 150);
    Touch_Update(touch, 2000);
    expect(touch, TOUCH_ACTION_MOVE, 200, 150);
    expect_nothing(touch);

    // Another finger switches to the skill, which is for the next touch
    Touch_PressButton(touch, 6, TOUCH_BUTTON_SKILL);
    Touch_Release(touch, 6, 0, 0);
    assert(Touch_IsOn(touch, TOUCH_BUTTON_SKILL));
    Touch_Release(touch, 5, 200, 150);
    expect(touch, TOUCH_ACTION_MOVE, 200, 150);
    expect(touch, TOUCH_ACTION_LEFT_UP, 200, 150);
    Touch_Press(touch, 5, 10, 20, TOUCH_PLACE_WORLD);
    Touch_Release(touch, 5, 10, 20);
    expect(touch, TOUCH_ACTION_MOVE, 10, 20);
    expect(touch, TOUCH_ACTION_RIGHT_DOWN, 10, 20);
    expect(touch, TOUCH_ACTION_MOVE, 10, 20);
    expect(touch, TOUCH_ACTION_RIGHT_UP, 10, 20);
    Touch_PressButton(touch, 6, TOUCH_BUTTON_SKILL);
    Touch_Release(touch, 6, 0, 0);
    assert(!Touch_IsOn(touch, TOUCH_BUTTON_SKILL));

    // A button that is held for a while is off afterwards
    Touch_PressButton(touch, 7, TOUCH_BUTTON_STAND);
    Touch_Update(touch, 1000);
    assert(Touch_IsOn(touch, TOUCH_BUTTON_STAND));
    Touch_Release(touch, 7, 0, 0);
    assert(!Touch_IsOn(touch, TOUCH_BUTTON_STAND));

    // Panels: click, use, carry
    Touch_Press(touch, 1, 500, 300, TOUCH_PLACE_PANEL);
    expect(touch, TOUCH_ACTION_MOVE, 500, 300);
    expect_nothing(touch); // The name of the item appears first
    Touch_Release(touch, 1, 503, 301);
    expect(touch, TOUCH_ACTION_MOVE, 503, 301);
    expect_click(touch, false, 503, 301);
    Touch_Press(touch, 1, 500, 300, TOUCH_PLACE_PANEL);
    Touch_Update(touch, 500);
    Touch_Release(touch, 1, 500, 300);
    expect(touch, TOUCH_ACTION_MOVE, 500, 300);
    expect_click(touch, true, 500, 300);
    expect(touch, TOUCH_ACTION_MOVE, 500, 300);
    expect_nothing(touch);
    Touch_Press(touch, 1, 500, 300, TOUCH_PLACE_PANEL);
    Touch_Move(touch, 1, 540, 340);
    Touch_Update(touch, 5000);
    Touch_Release(touch, 1, 600, 100);
    expect(touch, TOUCH_ACTION_MOVE, 500, 300);
    expect_click(touch, false, 500, 300);
    expect(touch, TOUCH_ACTION_MOVE, 600, 100);
    expect_click(touch, false, 600, 100);
    expect_nothing(touch);

    // The belt is for drinking
    Touch_Press(touch, 1, 430, 570, TOUCH_PLACE_BELT);
    Touch_Release(touch, 1, 430, 570);
    expect(touch, TOUCH_ACTION_MOVE, 430, 570);
    expect_click(touch, true, 430, 570);

    // Nothing stays pressed when the app is interrupted
    Touch_Press(touch, 1, 10, 10, TOUCH_PLACE_WORLD);
    expect(touch, TOUCH_ACTION_MOVE, 10, 10);
    expect(touch, TOUCH_ACTION_LEFT_DOWN, 10, 10);
    assert(Touch_IsBusy(touch));
    Touch_Reset(touch);
    assert(!Touch_IsBusy(touch));
    expect(touch, TOUCH_ACTION_LEFT_UP, 10, 10);
    Touch_Release(touch, 1, 10, 10);
    expect_nothing(touch);

    // And nothing that was still waiting happens afterwards
    Touch_Press(touch, 1, 500, 300, TOUCH_PLACE_PANEL);
    Touch_Release(touch, 1, 500, 300);
    Touch_Reset(touch);
    expect_nothing(touch);

    // Shops: neither looking at things nor slipping buys them
    Touch_Press(touch, 1, 100, 200, TOUCH_PLACE_SHOP);
    Touch_Update(touch, 1000);
    Touch_Release(touch, 1, 100, 200);
    expect(touch, TOUCH_ACTION_MOVE, 100, 200);
    expect_nothing(touch);
    Touch_Press(touch, 1, 100, 200, TOUCH_PLACE_SHOP);
    Touch_Move(touch, 1, 160, 200);
    Touch_Release(touch, 1, 160, 200);
    expect(touch, TOUCH_ACTION_MOVE, 160, 200);
    expect_nothing(touch);
    Touch_Press(touch, 1, 100, 200, TOUCH_PLACE_SHOP);
    Touch_Release(touch, 1, 100, 200);
    expect(touch, TOUCH_ACTION_MOVE, 100, 200);
    expect_click(touch, false, 100, 200);

    // Menus: slow children also press buttons
    Touch_Press(touch, 1, 100, 200, TOUCH_PLACE_MENU);
    Touch_Update(touch, 3000);
    Touch_Release(touch, 1, 100, 200);
    expect(touch, TOUCH_ACTION_MOVE, 100, 200);
    expect_click(touch, false, 100, 200);
    expect_nothing(touch);
    Touch_Destroy(&touch);
    assert(touch == NULL);
    return 0;
}

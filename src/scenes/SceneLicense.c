#include "SceneLicense.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../drawing/Cursor.h"
#include "../drawing/Label.h"
#include "../managers/InputManager.h"
#include "SceneMainMenu.h"
#include <stdlib.h>

#define TITLE_Y     50
#define TEXT_Y      105
#define LINE_HEIGHT 19
#define HINT_Y      575

static const char *const text[] = {
    "A free, open source engine for Diablo II and Lord of Destruction",
    "",
    "Diablo II is a wonderful game, and this project exists because we love it.",
    "Please support the people who made it: the engine only works with the files of",
    "your own copy. It contains no graphics, sounds, texts or other files of the game.",
    "",
    "This is an independent work of fans, written anew. It is not made, endorsed or",
    "supported by Blizzard Entertainment, Activision or Microsoft, and has nothing to do",
    "with them. Please do not ask them for help with it. Diablo and Blizzard Entertainment",
    "are trademarks of Blizzard Entertainment, Inc.",
    "",
    "It was developed with a licensed copy of the game and with openly available",
    "sources, like descriptions of the file formats.",
    "",
    "Copyright (c) 2024 Timothy Sarbin and the contributors of Abyss Engine.",
    "Everybody may use, change and share the program under the terms of the MIT License.",
    "It comes without warranty of any kind. The libraries it uses have their own licenses.",
    "",
    "Source code: github.com/rromenskyi/AbyssEngine",
};
#define TEXT_LINE_COUNT ((int)(sizeof(text) / sizeof(text[0])))

typedef struct SceneLicense {
    Label *title;
    Label *lines[TEXT_LINE_COUNT];
    Label *hint;
    bool   released; // Nothing is held down from before
} SceneLicense;

static Scene *following_scene = SCENE_REF(MainMenu);

DEFINE_SCENE_CALLBACKS(License);

void License_SetNext(Scene *scene) { following_scene = scene; }

static Label *License__CreateLabel(const char *font, const char *content) {
    Label *result = Label_Create(font, PALETTE_SKY);
    Label_SetText(result, content);
    Label_SetAlignment(result, LABEL_ALIGN_CENTER, LABEL_ALIGN_CENTER);
    return result;
}

void *License_Create(void) {
    SceneLicense *result = calloc(1, sizeof(SceneLicense));
    FAIL_IF_NULL(result);
    Cursor_SetVisible(true);
    result->title = License__CreateLabel(FONTS_FONT30, "ABYSS ENGINE");
    Label_SetColor(result->title, 0xC7, 0xB3, 0x77, 0xFF);
    for (int i = 0; i < TEXT_LINE_COUNT; i++) {
        if (text[i][0] != '\0') {
            result->lines[i] = License__CreateLabel(FONTS_FONT16, text[i]);
        }
    }
    result->hint = License__CreateLabel(FONTS_FONT16, "Click or press any key to continue");
    Label_SetColor(result->hint, 0xC7, 0xB3, 0x77, 0xFF);
    return result;
}

void License_Render(void *scene_ref) {
    const SceneLicense *scene = (SceneLicense *)scene_ref;
    Label_Draw(scene->title, 400, TITLE_Y);
    for (int i = 0; i < TEXT_LINE_COUNT; i++) {
        if (scene->lines[i] != NULL) {
            Label_Draw(scene->lines[i], 400, TEXT_Y + (i * LINE_HEIGHT));
        }
    }
    Label_Draw(scene->hint, 400, HINT_Y);
}

static bool License__IsAnythingPressed(void) {
    bool left;
    bool right;
    InputManager_GetMouseButtons(&left, NULL, &right);
    bool result = left || right;
    for (int i = 0; i < SDL_SCANCODE_COUNT && !result; i++) {
        result = InputManager_IsKeyPressed((SDL_Scancode)i);
    }
    return result;
}

void License_Update(void *scene_ref, uint64_t delta) {
    SceneLicense *scene = (SceneLicense *)scene_ref;
    (void)delta;
    const bool pressed = License__IsAnythingPressed();
    if (scene->released && pressed) {
        Scene_Set(following_scene);
        return;
    }
    scene->released = !pressed;
}

void License_Free(void **scene_ref) {
    SceneLicense *scene = *((SceneLicense **)scene_ref);
    Label_Destroy(&scene->title);
    for (int i = 0; i < TEXT_LINE_COUNT; i++) {
        if (scene->lines[i] != NULL) {
            Label_Destroy(&scene->lines[i]);
        }
    }
    Label_Destroy(&scene->hint);
    free(*scene_ref);
    *scene_ref = NULL;
}

#include "SceneMainMenu.h"
#include "../common/Globals.h"
#include "../common/HeroSave.h"
#include "../common/Logging.h"
#include "../drawing/Button.h"
#include "../drawing/Cursor.h"
#include "../managers/AudioManager.h"
#include "SceneHeroList.h"
#include "SceneSelectHero.h"
#include <stdlib.h>
#include <string.h>

typedef struct SceneMainMenu {
    Sprite *background_sprite;
    Sprite *d2logo_black_left_sprite;
    Sprite *d2logo_black_right_sprite;
    Sprite *d2logo_fire_left_sprite;
    Sprite *d2logo_fire_right_sprite;
    Label  *copyright_label;
    Label  *build_label;
    Button *single_player_button;
    Button *exit_button;
} SceneMainMenu;

#ifndef ABYSS_VERSION_TEXT
#define ABYSS_VERSION_TEXT "local build"
#endif // ABYSS_VERSION_TEXT

DEFINE_SCENE_CALLBACKS(MainMenu);

void *MainMenu_Create(void) {
    Cursor_SetVisible(true);

    AudioManager_PlayMusic(MUSIC_TITLE, true);

    SceneMainMenu *result = malloc(sizeof(SceneMainMenu));
    FAIL_IF_NULL(result);
    memset(result, 0, sizeof(SceneMainMenu));

    result->background_sprite         = Sprite_Create(GAME_SELECT_SCREEN, PALETTE_SKY);
    result->d2logo_black_left_sprite  = Sprite_Create(D2LOGO_BLACK_LEFT, PALETTE_UNITS);
    result->d2logo_black_right_sprite = Sprite_Create(D2LOGO_BLACK_RIGHT, PALETTE_UNITS);
    result->d2logo_fire_left_sprite   = Sprite_Create(D2LOGO_FIRE_LEFT, PALETTE_UNITS);
    result->d2logo_fire_right_sprite  = Sprite_Create(D2LOGO_FIRE_RIGHT, PALETTE_UNITS);

    Sprite_SetBlendMode(result->d2logo_black_left_sprite, SDL_BLENDMODE_BLEND);
    Sprite_SetBlendMode(result->d2logo_black_right_sprite, SDL_BLENDMODE_BLEND);
    Sprite_SetBlendMode(result->d2logo_fire_left_sprite, SDL_BLENDMODE_ADD);
    Sprite_SetBlendMode(result->d2logo_fire_right_sprite, SDL_BLENDMODE_ADD);

    result->copyright_label = Label_Create(FONTS_FONTFORMAL10, PALETTE_SKY);
    Label_SetText(
        result->copyright_label,
        "Abyss Engine is neither developed by, nor endorsed by Blizzard/Activision or its parent company Microsoft.");
    Label_SetColor(result->copyright_label, 0xFF, 0xFF, 0x8C, 0xFF);
    Label_SetAlignment(result->copyright_label, LABEL_ALIGN_CENTER, LABEL_ALIGN_CENTER);

    result->build_label = Label_Create(FONTS_FONT8, PALETTE_STATIC);
    Label_SetText(result->build_label, ABYSS_VERSION_TEXT);
    Label_SetColor(result->build_label, 0xFF, 0xFF, 0xFF, 0xFF);
    Label_SetAlignment(result->build_label, LABEL_ALIGN_END, LABEL_ALIGN_BEGIN);

    result->single_player_button = Button_Create(BUTTON_STYLE_WIDE, "SINGLE PLAYER", 264, 290);
    result->exit_button          = Button_Create(BUTTON_STYLE_WIDE, "EXIT DIABLO II", 264, 500);
    return result;
}

void MainMenu_Render(void *scene_ref) {
    const SceneMainMenu *mainmenu = (SceneMainMenu *)scene_ref;

    Sprite_DrawMulti(mainmenu->background_sprite, 0, 0, 0, 4, 3);
    Sprite_DrawAnimated(mainmenu->d2logo_black_left_sprite, 400, 120);
    Sprite_DrawAnimated(mainmenu->d2logo_black_right_sprite, 400, 120);
    Sprite_DrawAnimated(mainmenu->d2logo_fire_left_sprite, 400, 120);
    Sprite_DrawAnimated(mainmenu->d2logo_fire_right_sprite, 400, 120);

    Label_Draw(mainmenu->copyright_label, 400, 590);
    Label_Draw(mainmenu->build_label, 797, 1);

    Button_Draw(mainmenu->single_player_button);
    Button_Draw(mainmenu->exit_button);
}

void MainMenu_Update(void *scene_ref, uint64_t delta) {
    SceneMainMenu *mainmenu = (SceneMainMenu *)scene_ref;
    (void)(delta);

    if (Button_Update(mainmenu->single_player_button)) {
        // Without any heroes there is nothing to choose from, so go straight to creating one
        size_t hero_count;
        free(HeroSave_List(&hero_count));
        Scene_Set(hero_count > 0 ? SCENE_REF(HeroList) : SCENE_REF(SelectHero));
    }

    if (Button_Update(mainmenu->exit_button)) {
        running = false;
    }
}

void MainMenu_Free(void **scene_ref) {
    SceneMainMenu *mainmenu = *((SceneMainMenu **)scene_ref);

    Button_Destroy(&mainmenu->single_player_button);
    Button_Destroy(&mainmenu->exit_button);
    Label_Destroy(&mainmenu->build_label);
    Label_Destroy(&mainmenu->copyright_label);
    Sprite_Destroy(&mainmenu->d2logo_black_left_sprite);
    Sprite_Destroy(&mainmenu->d2logo_black_right_sprite);
    Sprite_Destroy(&mainmenu->d2logo_fire_left_sprite);
    Sprite_Destroy(&mainmenu->d2logo_fire_right_sprite);
    Sprite_Destroy(&mainmenu->background_sprite);

    free(*scene_ref);
    *scene_ref = NULL;
}

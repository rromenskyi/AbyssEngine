#include "SceneMultiplayer.h"
#include "../common/Logging.h"
#include "../common/Network.h"
#include "../common/ResourcePaths.h"
#include "../drawing/Button.h"
#include "../drawing/Cursor.h"
#include "../drawing/Draw.h"
#include "../drawing/Label.h"
#include "../drawing/Sprite.h"
#include "../drawing/TextBox.h"
#include "../managers/InputManager.h"
#include "SceneGame.h"
#include "SceneHeroList.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CENTER_X      400
#define LEFT_X        264
#define HOST_Y        100
#define LIST_Y        195
#define ROW_HEIGHT    40
#define ADDRESS_Y     385
#define CONNECT_LIMIT 8000 // Milliseconds

typedef struct SceneMultiplayer {
    Sprite        *background;
    Label         *title;
    Label         *own_address;
    Label         *list_title;
    Label         *address_title;
    Label         *status;
    Button        *host_button;
    Button        *join_button;
    Button        *back_button;
    Button        *game_buttons[NETWORK_MAX_FOUND];
    char           game_texts[NETWORK_MAX_FOUND][64];
    char           addresses[NETWORK_MAX_FOUND][SOCKET_ADDRESS_LENGTH];
    int            game_count;
    TextBox       *address;
    NetworkSearch *search;
    Network       *network; // While connecting
    uint64_t       time;    // Since that began
    bool           escape_was_down;
} SceneMultiplayer;

DEFINE_SCENE_CALLBACKS(Multiplayer);

static bool requested = false;
static char requested_address[SOCKET_ADDRESS_LENGTH]; // Empty for a new game

void Multiplayer_SetRequest(const char *address) {
    requested = true;
    snprintf(requested_address, sizeof(requested_address), "%s", address == NULL ? "" : address);
}

static bool Multiplayer__FilterAddress(const char *text, char ch) {
    (void)text;
    return (ch >= '0' && ch <= '9') || ch == '.';
}

static Label *Multiplayer__CreateLabel(const char *font, const char *text) {
    Label *result = Label_Create(font, PALETTE_UNITS);
    Label_SetAlignment(result, LABEL_ALIGN_CENTER, LABEL_ALIGN_BEGIN);
    Label_SetText(result, text);
    return result;
}

void *Multiplayer_Create(void) {
    char              own[SOCKET_ADDRESS_LENGTH];
    char              text[96] = "This computer is not in a network";
    SceneMultiplayer *result   = calloc(1, sizeof(SceneMultiplayer));
    FAIL_IF_NULL(result);
    Cursor_SetVisible(true);
    if (Socket_GetOwnAddress(own)) {
        snprintf(text, sizeof(text), "The address of this computer is %s", own);
    }
    result->escape_was_down = true;
    result->background      = Sprite_Create(NETWORK_SCREEN, PALETTE_SKY);
    result->title           = Multiplayer__CreateLabel(FONTS_FONT42, "MULTIPLAYER");
    result->own_address     = Multiplayer__CreateLabel(FONTS_FONT16, text);
    result->list_title      = Multiplayer__CreateLabel(FONTS_FONT16, "Looking for games in your network...");
    result->address_title   = Multiplayer__CreateLabel(FONTS_FONT16, "Or type the address of the other computer");
    result->status          = Multiplayer__CreateLabel(FONTS_FONT16, "");
    Label_SetColor(result->status, 0xFF, 0x80, 0x60, 0xFF);
    result->host_button = Button_Create(BUTTON_STYLE_WIDE, "NEW GAME", LEFT_X, HOST_Y);
    result->join_button = Button_Create(BUTTON_STYLE_MEDIUM, "JOIN", 426, ADDRESS_Y + 20);
    result->back_button = Button_Create(BUTTON_STYLE_MEDIUM, "EXIT", 336, 537);
    result->address     = TextBox_Create(246, ADDRESS_Y + 25, SOCKET_ADDRESS_LENGTH - 1, Multiplayer__FilterAddress);
    result->search      = NetworkSearch_Create(NETWORK_PORT);
    return result;
}

void Multiplayer_Render(void *scene_ref) {
    const SceneMultiplayer *scene = (SceneMultiplayer *)scene_ref;
    Sprite_DrawMulti(scene->background, 0, 0, 0, 4, 3);
    Draw_Panel(&(SDL_Rect){120, 82, 560, 400});
    Label_Draw(scene->title, CENTER_X, 30);
    Button_Draw(scene->host_button);
    Label_Draw(scene->own_address, CENTER_X, HOST_Y + 42);
    Label_Draw(scene->list_title, CENTER_X, LIST_Y - 25);
    for (int i = 0; i < scene->game_count; i++) {
        Button_Draw(scene->game_buttons[i]);
    }
    Label_Draw(scene->address_title, CENTER_X, ADDRESS_Y);
    TextBox_Draw(scene->address);
    Button_Draw(scene->join_button);
    Button_Draw(scene->back_button);
    Label_Draw(scene->status, 400, 500);
}

static void Multiplayer__Host(SceneMultiplayer *scene) {
    const SessionHero hero    = Game_GetSessionHero();
    Network          *network = Network_Host(&hero, Game_GetHeroSeed(), (int)Game_GetDifficulty(), NETWORK_PORT);
    if (network == NULL) {
        Label_SetText(scene->status, "Another game is already open on this computer");
        return;
    }
    Game_SetNetwork(network);
    Scene_Set(SCENE_REF(Game));
}

static void Multiplayer__Join(SceneMultiplayer *scene, const char *address) {
    const SessionHero hero = Game_GetSessionHero();
    Network_Destroy(&scene->network);
    scene->network = Network_Join(&hero, address, NETWORK_PORT);
    scene->time    = 0;
    Label_SetText(scene->status, scene->network == NULL ? "This is not an address" : "Connecting...");
}

static void Multiplayer__UpdateList(SceneMultiplayer *scene) {
    const int count = NetworkSearch_GetCount(scene->search);
    for (int i = 0; i < NETWORK_MAX_FOUND; i++) {
        char text[64] = "";
        if (i < count) {
            const FoundGame *game = NetworkSearch_GetGame(scene->search, i);
            snprintf(text, sizeof(text), game->playable ? "%s (%d)" : "%s: OTHER VERSION OR FULL", game->host,
                     game->players);
            snprintf(scene->addresses[i], sizeof(scene->addresses[i]), "%s", game->address);
        }
        if (strcmp(text, scene->game_texts[i]) != 0) {
            snprintf(scene->game_texts[i], sizeof(scene->game_texts[i]), "%s", text);
            if (scene->game_buttons[i] != NULL) {
                Button_Destroy(&scene->game_buttons[i]);
            }
            if (i < count) {
                scene->game_buttons[i] = Button_Create(BUTTON_STYLE_WIDE, text, LEFT_X, LIST_Y + (i * ROW_HEIGHT));
                Button_SetEnabled(scene->game_buttons[i], NetworkSearch_GetGame(scene->search, i)->playable);
            }
        }
    }
    if (count != scene->game_count) {
        Label_SetText(scene->list_title, count > 0 ? "Games in your network" : "Looking for games in your network...");
    }
    scene->game_count = count;
}

// Returns true when the game begins
static bool Multiplayer__Connect(SceneMultiplayer *scene, uint64_t delta) {
    if (scene->network == NULL) {
        return false;
    }
    const char *text = NULL;
    Network_Update(scene->network, delta);
    scene->time += delta;
    switch (Session_GetState(Network_GetSession(scene->network))) {
    case SESSION_STATE_OPEN:
        if (!Game_SetDifficulty((Difficulty)Session_GetDifficulty(Network_GetSession(scene->network)))) {
            text = "This hero has to defeat Baal before playing at that difficulty";
            break;
        }
        Game_SetNetwork(scene->network);
        scene->network = NULL;
        Scene_Set(SCENE_REF(Game));
        return true;
    case SESSION_STATE_CONNECTING:
        text = scene->time > CONNECT_LIMIT ? "Nobody answers there" : NULL;
        break;
    case SESSION_STATE_REFUSED_VERSION:
        text = "The other computer has another version. Update both of them";
        break;
    case SESSION_STATE_REFUSED_FULL:
        text = "The game is full";
        break;
    case SESSION_STATE_LOST:
        text = "There is no game";
        break;
    }
    if (text != NULL) {
        Label_SetText(scene->status, text);
        Network_Destroy(&scene->network);
    }
    return false;
}

void Multiplayer_Update(void *scene_ref, uint64_t delta) {
    SceneMultiplayer *scene       = (SceneMultiplayer *)scene_ref;
    const bool        escape_down = InputManager_IsKeyPressed(SDL_SCANCODE_ESCAPE);
    const bool        escape_hit  = escape_down && !scene->escape_was_down;
    scene->escape_was_down        = escape_down;
    if (requested) {
        requested = false;
        if (requested_address[0] == '\0') {
            Multiplayer__Host(scene);
        } else {
            Multiplayer__Join(scene, requested_address);
        }
        return;
    }
    if (Multiplayer__Connect(scene, delta)) {
        return;
    }
    TextBox_Update(scene->address, delta, true);
    NetworkSearch_Update(scene->search, delta);
    for (int i = 0; i < scene->game_count; i++) {
        if (Button_Update(scene->game_buttons[i])) {
            Multiplayer__Join(scene, scene->addresses[i]);
        }
    }
    Multiplayer__UpdateList(scene);
    if (Button_Update(scene->join_button)) {
        Multiplayer__Join(scene, TextBox_GetText(scene->address));
    }
    if (Button_Update(scene->back_button) || escape_hit) {
        Scene_Set(SCENE_REF(HeroList));
    } else if (Button_Update(scene->host_button)) {
        Multiplayer__Host(scene);
    }
}

void Multiplayer_Free(void **scene_ref) {
    SceneMultiplayer *scene = *((SceneMultiplayer **)scene_ref);
    Network_Destroy(&scene->network);
    NetworkSearch_Destroy(&scene->search);
    TextBox_Destroy(&scene->address);
    for (int i = 0; i < NETWORK_MAX_FOUND; i++) {
        if (scene->game_buttons[i] != NULL) {
            Button_Destroy(&scene->game_buttons[i]);
        }
    }
    Button_Destroy(&scene->host_button);
    Button_Destroy(&scene->join_button);
    Button_Destroy(&scene->back_button);
    Label_Destroy(&scene->title);
    Label_Destroy(&scene->own_address);
    Label_Destroy(&scene->list_title);
    Label_Destroy(&scene->address_title);
    Label_Destroy(&scene->status);
    Sprite_Destroy(&scene->background);
    free(*scene_ref);
    *scene_ref = NULL;
}

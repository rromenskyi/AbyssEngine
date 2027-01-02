#include "common/AbyssConfiguration.h"
#include "common/FileManager.h"
#include "common/FirstStart.h"
#include "common/GameText.h"
#include "common/Globals.h"
#include "common/HeroSave.h"
#include "common/HeroSync.h"
#include "common/Logging.h"
#include "common/Platform.h"
#include "common/Updater.h"
#include "drawing/Cursor.h"
#include "drawing/Label.h"
#include "drawing/Screen.h"
#include "drawing/SharpFont.h"
#include "managers/AudioManager.h"
#include "managers/InputManager.h"
#include "managers/TouchManager.h"
#include "managers/VideoManager.h"
#ifdef ABYSS_IOS
#include "ios/SceneDelegate.h"
#endif
#include "scenes/Scene.h"
#include "scenes/SceneGame.h"
#include "scenes/SceneIntroVideos.h"
#include "scenes/SceneLicense.h"
#include "scenes/SceneMainMenu.h"
#include "scenes/SceneMultiplayer.h"
#include "types/Palette.h"
#include "util/Crypto.h"
#include <SDL3/SDL_main.h>
#include <libavutil/log.h>
#include <stdlib.h>

#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600

#ifdef ABYSS_IOS
#define WINDOW_KIND SDL_WINDOW_FULLSCREEN
#else
#define WINDOW_KIND SDL_WINDOW_RESIZABLE
#endif

// To the places in which everybody counts, see Screen.h
static void Main__MoveEvent(SDL_Event *event) {
    const float margin = (float)Screen_GetMargin();
    switch (event->type) {
    case SDL_EVENT_MOUSE_MOTION:
        event->motion.x -= margin;
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        event->button.x -= margin;
        break;
    case SDL_EVENT_FINGER_DOWN:
    case SDL_EVENT_FINGER_MOTION:
    case SDL_EVENT_FINGER_UP:
        event->tfinger.x -= margin;
        break;
    default:
        break;
    }
}

int main(int argc, char **argv) {
    Log_SetLevel(LOG_LEVEL_EVERYTHING);
    av_log_set_level(AV_LOG_FATAL);
    LOG_INFO("Abyss Engine");

    bool skip_intro = false;
    bool test_mode  = false;
    bool together   = false;
#ifdef ABYSS_IOS
    bool touch = true;
#else
    bool touch = false;
#endif
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--nointro") == 0) {
            skip_intro = true;
        } else if (strcmp(argv[i], "--testmode") == 0) {
            test_mode  = true;
            skip_intro = true;
        } else if (strcmp(argv[i], "--touch") == 0) { // The mouse is a finger
            touch = true;
        } else if (strcmp(argv[i], "--host") == 0) {
            together = true;
            Multiplayer_SetRequest(NULL);
        } else if (strcmp(argv[i], "--join") == 0 && i + 1 < argc) {
            together = true;
            Multiplayer_SetRequest(argv[++i]);
        } else {
            LOG_WARN("Unknown argument '%s'", argv[i]);
        }
    }

    if (touch) {
        SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
        SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "1");
    }
    LOG_DEBUG("Initializing SDL...");
#ifdef ABYSS_IOS
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_IOS_HIDE_HOME_INDICATOR, "2"); // Its first swipe is not meant for the system
#endif
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
        FATAL(SDL_GetError());
    }

    LOG_DEBUG("Initializing crypto...");
    crypto_init();

    LOG_DEBUG("Loading configuration...");
    char config_path[4096];
    memset(config_path, 0, 4096);
#ifdef _WIN32
    snprintf(config_path, 4096, "%s\\abyss\\abyss.ini", getenv("APPDATA"));
#elif __APPLE__
    snprintf(config_path, 4096, "%s/Library/Application Support/abyss/abyss.ini", getenv("HOME"));
#else
    snprintf(config_path, 4096, "%s/.config/abyss/abyss.ini", getenv("HOME"));
#endif
#ifdef ABYSS_IOS
    const bool ask = true; // The place of the files changes with every version
#else
    const bool ask = !test_mode;
#endif
    if (ask && !FirstStart_Run(config_path)) {
        SDL_Quit();
        return 0;
    }
    AbyssConfiguration_LoadSingleton(config_path);

    // Heroes are stored next to the configuration file
    const int directory_length = (int)(strlen(config_path) - strlen("abyss.ini"));
    char      save_path[4096];
    snprintf(save_path, sizeof(save_path), "%.*ssaves", directory_length, config_path);
    HeroSave_SetDirectory(save_path);
    config_path[directory_length] = '\0';
    snprintf(save_path, sizeof(save_path), "%sdevices.txt", config_path);
    HeroSync_CreateSingleton(save_path, HERO_SYNC_PORT);
    if (!test_mode && AbyssConfiguration_GetCheckForUpdates()) {
        Updater_Start(config_path);
    }

    LOG_DEBUG("Initializing file manager...");
    FileManager_CreateSingleton();
    GameText_CreateSingleton();

    LOG_DEBUG("Creating window...");
    sdl_window = SDL_CreateWindow("Abyss Engine", (int)((float)SCREEN_WIDTH * AbyssConfiguration_GetInitialScale()),
                                  (int)((float)SCREEN_HEIGHT * AbyssConfiguration_GetInitialScale()),
                                  WINDOW_KIND | SDL_WINDOW_HIGH_PIXEL_DENSITY);

    if (sdl_window == NULL) {
        FATAL(SDL_GetError());
    }

#ifdef ABYSS_IOS
    SceneDelegate_SetWindow(sdl_window);
#endif
    LOG_DEBUG("Creating renderer...");
    sdl_renderer = SDL_CreateRenderer(sdl_window, NULL);

    if (sdl_renderer == NULL) {
        FATAL(SDL_GetError());
    }

    if (!SDL_SetRenderVSync(sdl_renderer, 1)) {
        LOG_WARN("The game does not wait for the screen: %s", SDL_GetError());
    }
    SDL_SetDefaultTextureScaleMode(sdl_renderer, strcmp(AbyssConfiguration_GetScaleQuality(), "nearest") == 0
                                                     ? SDL_SCALEMODE_NEAREST
                                                     : SDL_SCALEMODE_LINEAR);
    Cursor_HideSystemCursor();
    Screen_CreateSingleton();

    if (AbyssConfiguration_GetFullScreen()) {
        SDL_SetWindowFullscreen(sdl_window, true);
    }

    Palette_Initialize();
    Cursor_CreateSingleton();
    Scene_InitializeManager();
    Cursor_SetType(CURSOR_STANDARD);
    if (test_mode) {
        size_t    count = 0;
        HeroSave *list  = HeroSave_List(&count);
        if (count == 0) {
            free(list);
            HeroSave_Create("Test", HERO_CLASS_SORCERESS);
            list = HeroSave_List(&count);
        }
        if (count == 0) {
            FATAL("There is no hero for the test");
        }
        Game_SetHero(&list[0]); // The same one the hero list would pick
        free(list);
        Scene_Set(together ? SCENE_REF(Multiplayer) : SCENE_REF(Game));
    } else {
        License_SetNext(skip_intro ? SCENE_REF(MainMenu) : SCENE_REF(IntroVideos));
        Scene_Set(SCENE_REF(License));
    }
    Label_InitializeCaches();
    InputManager_InitializeSingleton();
    if (touch) {
        TouchManager_InitializeSingleton();
    }
    VideoManager_InitializeSingleton();
    AudioManager_InitSingleton(); // Last, its thread asks for videos right away

    SDL_Event sdl_event;
    running             = true;
    uint64_t last_ticks = SDL_GetTicks();
#ifdef ABYSS_IOS
    bool suspended = false;
#endif

    while (running) {
        while (SDL_PollEvent(&sdl_event)) {
            SDL_ConvertEventToRenderCoordinates(sdl_renderer, &sdl_event);
            Main__MoveEvent(&sdl_event);
            if (TouchManager_ProcessSdlEvent(&sdl_event) || InputManager_ProcessSdlEvent(&sdl_event)) {
                continue;
            }

            switch (sdl_event.type) {
            case SDL_EVENT_QUIT:
                running = false;
                break;
            case SDL_EVENT_WINDOW_MOUSE_ENTER:
            case SDL_EVENT_WINDOW_FOCUS_GAINED:
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                Cursor_HideSystemCursor();
                break;
            }
        }

        if (!running) {
            break;
        }

#ifdef ABYSS_IOS
        // In the background the game stands still. Only events may go on, they tell when it comes back.
        if (!SceneDelegate_IsActive()) {
            if (!suspended) {
                HeroSync_Flush(); // The game has saved the hero just now
            }
            suspended = true;
            SDL_Delay(10);
            continue;
        }
        if (suspended) {
            suspended = false;
            VideoManager_SkipTime(SDL_GetTicks() - last_ticks);
            last_ticks = SDL_GetTicks();
            HeroSync_Restart();
        }
#endif
        const uint64_t current_ticks = SDL_GetTicks();
        const uint64_t tick_delta    = current_ticks - last_ticks;

        if (tick_delta == 0) {
            SDL_Delay(1);
            continue;
        }

        last_ticks = current_ticks;

        TouchManager_Update(tick_delta);
        VideoManager_IsPlayingVideo() ? VideoManager_Update(tick_delta) : Scene_UpdateCurrentScene(tick_delta);
        HeroSync_Update(tick_delta);
        AudioManager_Update();
        Cursor_Update();

        Screen_Begin();
        if (VideoManager_IsPlayingVideo()) {
            VideoManager_Render();
        } else {
            Scene_RenderCurrentScene();
            TouchManager_Draw();
            Cursor_Draw();
        }
        Screen_End();
        SDL_RenderPresent(sdl_renderer);
    }

    AudioManager_DestroySingleton(); // Destroy this first as it reaches into things via threads
    VideoManager_DestroySingleton();
    Scene_DestroyManager(); // Before what the scenes use
    HeroSync_DestroySingleton();
    TouchManager_DestroySingleton();
    InputManager_DestroySingleton();
    Label_FinalizeCaches();
    Cursor_Destroy();
    Palette_Finalize();
    AbyssConfiguration_DestroySingleton();
    GameText_DestroySingleton();
    FileManager_DestroySingleton();

    SharpFont_DestroyAll();
    Screen_DestroySingleton();
    SDL_DestroyRenderer(sdl_renderer);
    SDL_DestroyWindow(sdl_window);
    SDL_Quit();
    Updater_Finish(argv);
#ifdef ABYSS_IOS
    exit(0); // SDL leaves an empty screen behind when this function returns
#endif
    return 0;
}

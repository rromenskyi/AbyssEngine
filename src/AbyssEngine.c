#include "common/AbyssConfiguration.h"
#include "common/FileManager.h"
#include "common/GameText.h"
#include "common/Globals.h"
#include "common/HeroSave.h"
#include "common/Logging.h"
#include "drawing/Cursor.h"
#include "drawing/Label.h"
#include "managers/AudioManager.h"
#include "managers/InputManager.h"
#include "managers/VideoManager.h"
#include "scenes/Scene.h"
#include "scenes/SceneGame.h"
#include "scenes/SceneIntroVideos.h"
#include "scenes/SceneMainMenu.h"
#include "types/Palette.h"
#include "util/Crypto.h"
#include <libavutil/log.h>

#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600

// Everything is drawn at the original size first. Scaling the finished picture instead of its parts leaves no seams.
static SDL_Texture *CreateFrame(void) {
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, AbyssConfiguration_GetSmoothing() ? "linear" : "nearest");
    SDL_Texture *result = SDL_CreateTexture(sdl_renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET,
                                            SCREEN_WIDTH, SCREEN_HEIGHT);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, AbyssConfiguration_GetScaleQuality());
    if (result == NULL) {
        LOG_WARN("The picture cannot be smoothed: %s", SDL_GetError());
    }
    return result;
}

int main(int argc, char **argv) {
    Log_SetLevel(LOG_LEVEL_EVERYTHING);
    av_log_set_level(AV_LOG_FATAL);
    LOG_INFO("Abyss Engine");

    bool skip_intro = false;
    bool test_mode  = false;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--nointro") == 0) {
            skip_intro = true;
        } else if (strcmp(argv[i], "--testmode") == 0) {
            test_mode  = true;
            skip_intro = true;
        } else {
            LOG_WARN("Unknown argument '%s'", argv[i]);
        }
    }

    LOG_DEBUG("Initializing SDL...");
    if (SDL_Init(SDL_INIT_EVERYTHING) != 0) {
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
    AbyssConfiguration_LoadSingleton(config_path);

    // Heroes are stored next to the configuration file
    char save_path[4096];
    snprintf(save_path, sizeof(save_path), "%.*ssaves", (int)(strlen(config_path) - strlen("abyss.ini")), config_path);
    HeroSave_SetDirectory(save_path);

    LOG_DEBUG("Initializing file manager...");
    FileManager_CreateSingleton();
    GameText_CreateSingleton();

    LOG_DEBUG("Creating window...");
    sdl_window = SDL_CreateWindow("Abyss Engine", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                  (int)((float)SCREEN_WIDTH * AbyssConfiguration_GetInitialScale()),
                                  (int)((float)SCREEN_HEIGHT * AbyssConfiguration_GetInitialScale()),
                                  SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);

    if (sdl_window == NULL) {
        FATAL(SDL_GetError());
    }

    LOG_DEBUG("Creating renderer...");
    sdl_renderer = SDL_CreateRenderer(sdl_window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    if (sdl_renderer == NULL) {
        FATAL(SDL_GetError());
    }

    SDL_RenderSetLogicalSize(sdl_renderer, SCREEN_WIDTH, SCREEN_HEIGHT);
    Cursor_HideSystemCursor();
    SDL_Texture *frame = CreateFrame();

    if (AbyssConfiguration_GetFullScreen()) {
        SDL_SetWindowFullscreen(sdl_window, SDL_WINDOW_FULLSCREEN_DESKTOP);
    }

    Palette_Initialize();
    Cursor_CreateSingleton();
    Scene_InitializeManager();
    Cursor_SetType(CURSOR_STANDARD);
    if (test_mode) {
        size_t    count = 0;
        HeroSave *list  = HeroSave_List(&count);
        if (count == 0) {
            HeroSave_Create("Test", HERO_CLASS_SORCERESS);
        }
        // The first hero of the list, the same one the hero list would pick
        const HeroSave *hero = count > 0 ? &list[0] : &(HeroSave){.name = "Test", .hero_class = HERO_CLASS_SORCERESS};
        Game_SetHero(hero);
        free(list);
        Scene_Set(SCENE_REF(Game));
    } else {
        Scene_Set(skip_intro ? SCENE_REF(MainMenu) : SCENE_REF(IntroVideos));
    }
    Label_InitializeCaches();
    InputManager_InitializeSingleton();
    VideoManager_InitializeSingleton();
    AudioManager_InitSingleton(); // Last, its thread asks for videos right away

    SDL_Event sdl_event;
    running             = true;
    uint64_t last_ticks = SDL_GetTicks64();

    while (running) {
        while (SDL_PollEvent(&sdl_event)) {
            if (InputManager_ProcessSdlEvent(&sdl_event)) {
                continue;
            }

            switch (sdl_event.type) {
            case SDL_QUIT:
                running = false;
                break;
            case SDL_WINDOWEVENT:
                if (sdl_event.window.event == SDL_WINDOWEVENT_ENTER ||
                    sdl_event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED ||
                    sdl_event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                    Cursor_HideSystemCursor();
                }
                break;
            }
        }

        if (!running) {
            break;
        }

        const uint64_t current_ticks = SDL_GetTicks64();
        const uint64_t tick_delta    = current_ticks - last_ticks;

        if (tick_delta == 0) {
            SDL_Delay(1);
            continue;
        }

        last_ticks = current_ticks;

        VideoManager_IsPlayingVideo() ? VideoManager_Update(tick_delta) : Scene_UpdateCurrentScene(tick_delta);
        AudioManager_Update();
        Cursor_Update();

        SDL_SetRenderTarget(sdl_renderer, frame); // The window itself if there is no frame
        SDL_RenderClear(sdl_renderer);
        if (VideoManager_IsPlayingVideo()) {
            VideoManager_Render();
        } else {
            Scene_RenderCurrentScene();
            Cursor_Draw();
        }
        if (frame != NULL) {
            SDL_SetRenderTarget(sdl_renderer, NULL);
            SDL_RenderClear(sdl_renderer);
            SDL_RenderCopy(sdl_renderer, frame, NULL, NULL);
        }
        SDL_RenderPresent(sdl_renderer);
    }

    AudioManager_DestroySingleton(); // Destroy this first as it reaches into things via threads
    VideoManager_DestroySingleton();
    InputManager_DestroySingleton();
    Label_FinalizeCaches();
    Scene_DestroyManager();
    Cursor_Destroy();
    Palette_Finalize();
    AbyssConfiguration_DestroySingleton();
    GameText_DestroySingleton();
    FileManager_DestroySingleton();

    if (frame != NULL) {
        SDL_DestroyTexture(frame);
    }
    SDL_DestroyRenderer(sdl_renderer);
    SDL_DestroyWindow(sdl_window);
    SDL_Quit();
    return 0;
}

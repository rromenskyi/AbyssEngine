// Newer versions of iOS only start apps with a scene, which SDL 2 does not know about. This connects both: every window
// that SDL makes gets the scene of the app, and the game hears when it may draw.
#import "SceneDelegate.h"
#import <SDL2/SDL_syswm.h>
#import <UIKit/UIKit.h>
#import <objc/runtime.h>

@interface AbyssSceneDelegate : UIResponder <UIWindowSceneDelegate>
@end

static UIWindowScene    *current_scene = nil;
static __weak UIWindow *game_window   = nil; // Belongs to SDL
static bool             active        = false;

@implementation UIWindow (AbyssScene)

// Takes the place of initWithFrame, which is called by the other name afterwards
- (instancetype)abyss_initWithFrame:(CGRect)frame {
    UIWindow *result = [self abyss_initWithFrame:frame];
    if (result.windowScene == nil && current_scene != nil) {
        result.windowScene = current_scene;
    }
    return result;
}

+ (void)load {
    method_exchangeImplementations(class_getInstanceMethod(self, @selector(initWithFrame:)),
                                   class_getInstanceMethod(self, @selector(abyss_initWithFrame:)));
}

@end

// The system may replace the scene while the app is in the background, but SDL keeps its window
static void SceneDelegate__AttachWindow(void) {
    if (game_window == nil || current_scene == nil) {
        return;
    }
    if (game_window.windowScene != current_scene) {
        game_window.windowScene = current_scene;
        game_window.frame       = current_scene.coordinateSpace.bounds;
    }
    if (game_window.hidden || !game_window.isKeyWindow) {
        [game_window makeKeyAndVisible];
    }
}

void SceneDelegate_SetWindow(SDL_Window *window) {
    SDL_SysWMinfo info;
    SDL_VERSION(&info.version);
    if (SDL_GetWindowWMInfo(window, &info) == SDL_TRUE && info.subsystem == SDL_SYSWM_UIKIT) {
        game_window = info.info.uikit.window;
        SceneDelegate__AttachWindow();
    }
}

bool SceneDelegate_IsActive(void) { return active; }

@implementation AbyssSceneDelegate

- (void)scene:(UIScene *)scene
    willConnectToSession:(UISceneSession *)session
                 options:(UISceneConnectionOptions *)options {
    current_scene = (UIWindowScene *)scene;
    for (UIWindow *window in UIApplication.sharedApplication.windows) { // Those that were made before
        if (window.windowScene == nil) {
            window.windowScene = current_scene;
        }
    }
    SceneDelegate__AttachWindow();
}

- (void)sceneDidDisconnect:(UIScene *)scene {
    if (scene == current_scene) {
        current_scene = nil;
        active        = false;
    }
}

// SDL hears about all of this by itself, from the notifications of the app
- (void)sceneDidBecomeActive:(UIScene *)scene {
    current_scene = (UIWindowScene *)scene;
    active        = true;
    SceneDelegate__AttachWindow();
}

- (void)sceneWillResignActive:(UIScene *)scene {
    if (scene == current_scene) {
        active = false;
    }
}

@end

// SDL starts the program when the system connects a scene, and takes no notice of later ones. But the system may replace
// the scene while the app is in the background. The game goes on in the new one then, instead of starting again inside
// of itself.
#import "SceneDelegate.h"
#import <UIKit/UIKit.h>
#import <objc/runtime.h>

@interface AbyssScene : NSObject
@end

static UIWindowScene    *current_scene = nil;
static __weak UIWindow *game_window   = nil; // Belongs to SDL
static bool             active        = false;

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
    game_window = (__bridge UIWindow *)SDL_GetPointerProperty(SDL_GetWindowProperties(window),
                                                              SDL_PROP_WINDOW_UIKIT_WINDOW_POINTER, NULL);
    SceneDelegate__AttachWindow();
}

bool SceneDelegate_IsActive(void) { return active; }

@implementation AbyssScene

// Takes the place of the method of SDL, which is called by this name afterwards
- (void)abyss_scene:(UIScene *)scene
    willConnectToSession:(UISceneSession *)session
                 options:(UISceneConnectionOptions *)options {
    static bool started = false;
    if (![scene isKindOfClass:[UIWindowScene class]]) {
        return;
    }
    current_scene = (UIWindowScene *)scene;
    if (!started) {
        started = true;
        [self abyss_scene:scene willConnectToSession:session options:options];
    } else {
        SceneDelegate__AttachWindow();
    }
}

+ (void)didActivate:(NSNotification *)notification {
    if ([notification.object isKindOfClass:[UIWindowScene class]]) {
        current_scene = notification.object;
        active        = true;
        SceneDelegate__AttachWindow();
    }
}

+ (void)willDeactivate:(NSNotification *)notification {
    if (notification.object == current_scene) {
        active = false;
    }
}

+ (void)didDisconnect:(NSNotification *)notification {
    if (notification.object == current_scene) {
        current_scene = nil;
        active        = false;
    }
}

+ (void)load {
    const Class    sdl         = objc_getClass("SDLUIKitSceneDelegate");
    const SEL      name        = @selector(abyss_scene:willConnectToSession:options:);
    const Method   replacement = class_getInstanceMethod(self, name);
    if (sdl == Nil || !class_addMethod(sdl, name, method_getImplementation(replacement),
                                       method_getTypeEncoding(replacement))) {
        abort(); // Another version of SDL, look at its SDL_uikitappdelegate.m
    }
    method_exchangeImplementations(class_getInstanceMethod(sdl, @selector(scene:willConnectToSession:options:)),
                                   class_getInstanceMethod(sdl, name));
    NSNotificationCenter *center = NSNotificationCenter.defaultCenter;
    [center addObserver:self selector:@selector(didActivate:) name:UISceneDidActivateNotification object:nil];
    [center addObserver:self selector:@selector(willDeactivate:) name:UISceneWillDeactivateNotification object:nil];
    [center addObserver:self selector:@selector(didDisconnect:) name:UISceneDidDisconnectNotification object:nil];
}

@end

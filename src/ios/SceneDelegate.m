// Newer versions of iOS only start apps with a scene, which SDL 2 does not know about. This connects both: every window
// that SDL makes gets the scene of the app, and SDL hears when the app comes and goes.
#import <SDL2/SDL_system.h>
#import <UIKit/UIKit.h>
#import <objc/runtime.h>

@interface AbyssSceneDelegate : UIResponder <UIWindowSceneDelegate>
@end

static UIWindowScene *current_scene = nil;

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
}

- (void)sceneDidBecomeActive:(UIScene *)scene {
    SDL_OnApplicationDidBecomeActive();
}

- (void)sceneWillResignActive:(UIScene *)scene {
    SDL_OnApplicationWillResignActive();
}

- (void)sceneWillEnterForeground:(UIScene *)scene {
    SDL_OnApplicationWillEnterForeground();
}

- (void)sceneDidEnterBackground:(UIScene *)scene {
    SDL_OnApplicationDidEnterBackground();
}

@end

#ifndef ABYSS_SCENE_DELEGATE_H
#define ABYSS_SCENE_DELEGATE_H

#include <SDL2/SDL.h>
#include <stdbool.h>

void SceneDelegate_SetWindow(SDL_Window *window); // The window of the game, which moves to every new scene of the app
bool SceneDelegate_IsActive(void);                // Nothing may be drawn otherwise, the system forbids it

#endif // ABYSS_SCENE_DELEGATE_H

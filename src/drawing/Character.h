#ifndef ABYSS_CHARACTER_H
#define ABYSS_CHARACTER_H

#include "../common/HeroLook.h"
#include <SDL2/SDL.h>
#include <stdint.h>

#define CHARACTER_NO_WEAPON "hth" // The weapon class of those with bare hands

typedef enum CharacterMode {
    CHARACTER_MODE_NEUTRAL,
    CHARACTER_MODE_WALK,
    CHARACTER_MODE_RUN,
    CHARACTER_MODE_ATTACK,
    CHARACTER_MODE_GET_HIT,
    CHARACTER_MODE_DEATH,
    CHARACTER_MODE_DEAD,
    CHARACTER_MODE_CAST,
    CHARACTER_MODE_KICK,  // Only assassins have it
    CHARACTER_MODE_THROW, // Depends on the weapon
    CHARACTER_MODE_SPAWN, // Those who are called appear with it. It is something else for other monsters
    CHARACTER_MODE_COUNT
} CharacterMode;

// The animated image of a hero, a monster or an object, put together from separate body parts
typedef struct Character Character;

// What somebody does, for the image on another computer
typedef struct CharacterMotion {
    CharacterMode mode;
    bool          once;
    uint8_t       plays;  // How often Character_Play was called
    uint16_t      facing; // A full circle is 65536
} CharacterMotion;

// These return NULL if the images cannot be loaded. Tokens are the short names used by the files. Objects have a single
// animation; a frame count of zero stands for all frames. The variants of a monster wear different things, the first
// one is zero. Those without a weapon have a class, too.
Character *Character_CreateHero(HeroClass hero_class, const HeroLook *look, const char *palette_name);
HeroLook   Character_PickLook(const char *token, const char *weapon_class, uint32_t variant);
Character *Character_CreateMonster(const char *token, const HeroLook *look, const char *palette_name);
Character *Character_CreateObject(const char *token, const char *mode, uint32_t frame_count, uint32_t speed,
                                  const char *palette_name);
Character *Character_Clone(const Character *character); // Shares the images with the original
void       Character_Destroy(Character **character);
void       Character_CopyState(Character *character, const Character *source); // Goes on with what the source does
void       Character_SetMode(Character *character, CharacterMode mode);
bool       Character_HasMode(const Character *character, CharacterMode mode);
void       Character_Play(Character *character, CharacterMode mode); // Plays it once and stops at the last frame
bool       Character_IsFinished(const Character *character);         // The animation that was played once is over
bool       Character_TakeAction(Character *character);               // True once, when a played attack hits
void       Character_LookAt(Character *character, double move_x, double move_y); // Direction on the map, not the screen
CharacterMotion Character_GetMotion(const Character *character);
void            Character_SetMotion(Character *character, const CharacterMotion *motion);
void            Character_Update(Character *character, uint64_t delta);
void     Character_SetColor(Character *character, uint8_t r, uint8_t g, uint8_t b); // The images are tinted with it
SDL_Rect Character_GetBounds(Character *character);                // Of the current image, relative to the feet
void     Character_Draw(Character *character, int x, int y);       // Position of the feet
void     Character_DrawShadow(Character *character, int x, int y); // On the ground, for the same position

#endif // ABYSS_CHARACTER_H

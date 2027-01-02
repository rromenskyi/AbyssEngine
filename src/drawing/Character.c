#include "Character.h"
#include "../common/AbyssConfiguration.h"
#include "../common/FileManager.h"
#include "../common/Globals.h"
#include "../common/Logging.h"
#include "../common/ResourcePaths.h"
#include "../types/COF.h"
#include "../types/DCC.h"
#include "../types/Palette.h"
#include "Detail.h"
#include "Draw.h"
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define MAX_DIRECTIONS   16
#define TICKS_PER_SECOND 25
#define PI               3.14159265358979323846
#define SHADOW_ALPHA     0x80
#define SHADOW_SLANT     0.5F // Light comes from the lower right, as in the images of the map

#define MONSTER_SPELL_MODE "a2" // The second attack, for monsters without images of a spell

typedef struct Frame {
    SDL_Texture *texture; // NULL if the frame is empty
    SDL_Rect     bounds;  // Relative to the feet
} Frame;

typedef struct Part {
    uint8_t *data; // NULL if there is nothing to show
    size_t   size;
} Part;

typedef struct Animation {
    COF        *cof;         // NULL if there is no such animation
    uint32_t    frame_count; // May be less than in the file
    uint32_t    speed;
    Part        parts[COF_MAX_LAYERS]; // In the order of the layers. Read on first use, most are never needed
    bool        parts_read;
    char        token[8]; // The rest tells where they are
    char        mode[4];
    const char *folder;
    HeroLook    look;
    bool        has_look;
    Frame      *directions[MAX_DIRECTIONS]; // Decoded on first use
} Animation;

// Shared by all characters that look the same
typedef struct ImageSet {
    uint32_t       user_count;
    const Palette *palette;
    Animation      animations[CHARACTER_MODE_COUNT];
} ImageSet;

struct Character {
    ImageSet     *images;
    CharacterMode mode;
    double        facing; // Angle on the map, zero is towards the viewer
    double        frame;
    bool          once;     // Stop at the last frame
    bool          finished; // Got there
    bool          acted;    // The hit of the attack was taken
    uint8_t       plays;    // How often something was played once
    SDL_Color     color;
};

static const char *class_tokens[HERO_CLASS_COUNT]            = {"am", "ai", "ne", "ba", "pa", "so", "dz"};
static const char *hero_mode_tokens[CHARACTER_MODE_COUNT]    = {"tn", "tw", "rn", "a1", "gh", "dt",
                                                                "dd", "sc", "kk", "th", "s1"};
static const char *monster_mode_tokens[CHARACTER_MODE_COUNT] = {"nu", "wl", "rn", "a1", "gh", "dt",
                                                                "dd", "sc", "kk", "th", "s1"};
static const char *part_tokens[COF_MAX_LAYERS]               = {"hd", "tr", "lg", "ra", "la", "rh", "lh", "sh",
                                                                "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s8"};

// What the body parts of monsters look like. They have some of these, the usual ones come first.
static const char *const monster_parts[] = {"lit", "lbw", "axe", "buc", "med", "hvy", "sbw", "spr",
                                            "pik", "tri", "hax", "ssd", "lsd", "flc", "clb", "mac",
                                            "lrg", "kit", "hal", "btx", "lax", "scy", "mau", "whm"};
#define MONSTER_PART_COUNT (sizeof(monster_parts) / sizeof(monster_parts[0]))

static bool Character__IsDirectionCountSupported(uint32_t count) {
    return count == 1 || count == 4 || count == 8 || count == 16;
}

static void Character__GetPartPath(char *path, size_t size, const char *folder, const char *token, const char *mode,
                                   const char *weapon_class, uint8_t part, const char *name) {
    snprintf(path, size, CHARACTER_PART_PATH, folder, token, part_tokens[part], token, part_tokens[part], name, mode,
             weapon_class);
}

// Images are named after the equipment. Objects have no look.
static void Character__LoadPart(Part *result, const char *folder, const char *token, const char *mode,
                                const char *weapon_class, uint8_t part, const HeroLook *look) {
    // Some heroes have no images for some items, they look as if they wore nothing then
    const char *names[2 + MONSTER_PART_COUNT] = {look == NULL ? "" : look->parts[part], "lit"};
    size_t      count                         = 2;
    if (strcmp(folder, CHARACTER_FOLDER_MONSTERS) == 0) {
        memcpy(&names[count], monster_parts, sizeof(monster_parts));
        count += MONSTER_PART_COUNT;
    }
    for (size_t i = names[0][0] == '\0' ? 1 : 0; i < count; i++) {
        char path[256];
        Character__GetPartPath(path, sizeof(path), folder, token, mode, weapon_class, part, names[i]);
        if (FileManager_FileExists(path)) {
            result->data = FileManager_ReadFile(path, &result->size);
            return;
        }
    }
}

// The files with the images are large
static void Character__ReadParts(Animation *animation) {
    if (animation->parts_read) {
        return;
    }
    animation->parts_read = true;
    for (uint32_t i = 0; i < animation->cof->layer_count; i++) {
        const uint8_t part = animation->cof->layers[i].part;
        if (part >= COF_MAX_LAYERS) {
            continue;
        }
        char weapon_class[4];
        for (int ch = 0; ch < 4; ch++) {
            weapon_class[ch] = (char)tolower((unsigned char)animation->cof->layers[i].weapon_class[ch]);
        }
        Character__LoadPart(&animation->parts[i], animation->folder, animation->token, animation->mode, weapon_class,
                            part, animation->has_look ? &animation->look : NULL);
    }
}

static bool Character__LoadAnimation(Animation *animation, const char *folder, const char *token, const char *mode,
                                     const HeroLook *look) {
    char path[256];
    snprintf(path, sizeof(path), CHARACTER_COF_PATH, folder, token, token, mode,
             look == NULL ? CHARACTER_NO_WEAPON : look->weapon_class);
    if (look != NULL && !FileManager_FileExists(path)) {
        // Weapons do not matter to the dead, and some are not made for everybody
        snprintf(path, sizeof(path), CHARACTER_COF_PATH, folder, token, token, mode, CHARACTER_NO_WEAPON);
    }
    if (!FileManager_FileExists(path)) {
        LOG_ERROR("Missing animation '%s'", path);
        return false;
    }
    size_t   size;
    uint8_t *data  = FileManager_ReadFile(path, &size);
    animation->cof = COF_Parse(data, size);
    free(data);
    if (animation->cof == NULL || !Character__IsDirectionCountSupported(animation->cof->direction_count)) {
        LOG_ERROR("Invalid animation '%s'", path);
        COF_Destroy(&animation->cof);
        return false;
    }

    animation->frame_count = animation->cof->frame_count;
    animation->speed       = animation->cof->speed;

    animation->folder   = folder;
    animation->has_look = look != NULL;
    animation->look     = look == NULL ? (HeroLook){0} : *look;
    snprintf(animation->token, sizeof(animation->token), "%s", token);
    snprintf(animation->mode, sizeof(animation->mode), "%s", mode);
    return true;
}

// Picks one of the images for each body part. The parts of the first variant are the usual ones.
static void Character__PickParts(HeroLook *look, const char *token, uint32_t variant) {
    const char *mode = monster_mode_tokens[CHARACTER_MODE_NEUTRAL];
    char        path[256];
    snprintf(path, sizeof(path), CHARACTER_COF_PATH, CHARACTER_FOLDER_MONSTERS, token, token, mode, look->weapon_class);
    size_t   size;
    uint8_t *data = FileManager_FileExists(path) ? FileManager_ReadFile(path, &size) : NULL;
    COF     *cof  = data == NULL ? NULL : COF_Parse(data, size);
    free(data);
    for (uint32_t i = 0; cof != NULL && i < cof->layer_count; i++) {
        const uint8_t part = cof->layers[i].part;
        const char   *found[MONSTER_PART_COUNT];
        uint32_t      count = 0;
        char          weapon_class[4];
        for (int ch = 0; ch < 4; ch++) {
            weapon_class[ch] = (char)tolower((unsigned char)cof->layers[i].weapon_class[ch]);
        }
        for (size_t name = 0; part < COF_MAX_LAYERS && name < MONSTER_PART_COUNT; name++) {
            Character__GetPartPath(path, sizeof(path), CHARACTER_FOLDER_MONSTERS, token, mode, weapon_class, part,
                                   monster_parts[name]);
            if (FileManager_FileExists(path)) {
                found[count++] = monster_parts[name];
            }
        }
        if (count > 0) {
            snprintf(look->parts[part], sizeof(look->parts[part]), "%s", found[variant * (part + 1U) % count]);
        }
    }
    COF_Destroy(&cof);
}

static Character *Character__CreateEmpty(const char *palette_name) {
    Character *result = calloc(1, sizeof(Character));
    FAIL_IF_NULL(result);
    result->images = calloc(1, sizeof(ImageSet));
    FAIL_IF_NULL(result->images);
    result->color              = (SDL_Color){0xFF, 0xFF, 0xFF, 0xFF};
    result->images->user_count = 1;
    result->images->palette    = Palette_Get(palette_name);
    return result;
}

// Not all animations depend on the weapon
static const char *Character__FindWeaponClass(const char *folder, const char *token, const char *mode,
                                              const char *weapon_class) {
    char path[256];
    snprintf(path, sizeof(path), CHARACTER_COF_PATH, folder, token, token, mode, weapon_class);
    if (FileManager_FileExists(path)) {
        return weapon_class;
    }
    snprintf(path, sizeof(path), CHARACTER_COF_PATH, folder, token, token, mode, CHARACTER_NO_WEAPON);
    return FileManager_FileExists(path) ? CHARACTER_NO_WEAPON : NULL;
}

Character *Character_CreateHero(HeroClass hero_class, const HeroLook *look, const char *palette_name) {
    if ((int)hero_class < 0 || hero_class >= HERO_CLASS_COUNT) {
        return NULL;
    }
    Character *result = Character__CreateEmpty(palette_name);
    for (int i = 0; i < CHARACTER_MODE_COUNT; i++) {
        if ((i == CHARACTER_MODE_KICK && hero_class != HERO_CLASS_ASSASSIN) || i == CHARACTER_MODE_SPAWN) {
            continue;
        }
        if (i == CHARACTER_MODE_THROW && Character__FindWeaponClass(CHARACTER_FOLDER_HEROES, class_tokens[hero_class],
                                                                    hero_mode_tokens[i], look->weapon_class) == NULL) {
            continue;
        }
        if (!Character__LoadAnimation(&result->images->animations[i], CHARACTER_FOLDER_HEROES, class_tokens[hero_class],
                                      hero_mode_tokens[i], look)) {
            Character_Destroy(&result);
            return NULL;
        }
    }
    Character_LookAt(result, 1, 1);
    return result;
}

HeroLook Character_PickLook(const char *token, const char *weapon_class, uint32_t variant) {
    HeroLook result = {0};
    snprintf(result.weapon_class, sizeof(result.weapon_class), "%s", weapon_class);
    Character__PickParts(&result, token, variant);
    return result;
}

Character *Character_CreateMonster(const char *token, const HeroLook *look, const char *palette_name) {
    Character  *result       = Character__CreateEmpty(palette_name);
    const char *weapon_class = look->weapon_class;
    for (int i = 0; i < CHARACTER_MODE_COUNT; i++) {
        const char *mode = monster_mode_tokens[i];
        if (i == CHARACTER_MODE_CAST &&
            Character__FindWeaponClass(CHARACTER_FOLDER_MONSTERS, token, mode, weapon_class) == NULL) {
            mode = MONSTER_SPELL_MODE;
        }
        if (i > CHARACTER_MODE_NEUTRAL &&
            Character__FindWeaponClass(CHARACTER_FOLDER_MONSTERS, token, mode, weapon_class) == NULL) {
            continue; // Not every monster can do everything
        }
        Animation *animation = &result->images->animations[i];
        if (!Character__LoadAnimation(animation, CHARACTER_FOLDER_MONSTERS, token, mode, look) &&
            i == CHARACTER_MODE_NEUTRAL) {
            Character_Destroy(&result);
            return NULL;
        }
    }
    Character_LookAt(result, 1, 1);
    return result;
}

Character *Character_CreateObject(const char *token, const char *mode, uint32_t frame_count, uint32_t speed,
                                  const char *palette_name) {
    Character *result    = Character__CreateEmpty(palette_name);
    Animation *animation = &result->images->animations[CHARACTER_MODE_NEUTRAL];
    if (!Character__LoadAnimation(animation, CHARACTER_FOLDER_OBJECTS, token, mode, NULL)) {
        Character_Destroy(&result);
        return NULL;
    }
    if (frame_count > 0 && frame_count < animation->frame_count) {
        animation->frame_count = frame_count;
    }
    animation->speed = speed;
    result->facing   = PI / 4; // The first direction in the file
    return result;
}

Character *Character_Clone(const Character *character) {
    Character *result = malloc(sizeof(Character));
    FAIL_IF_NULL(result);
    *result = *character;
    result->images->user_count++;
    return result;
}

void Character_CopyState(Character *character, const Character *source) {
    const Animation *from = &source->images->animations[source->mode];
    const Animation *to   = &character->images->animations[source->mode];
    if (to->cof == NULL) {
        return;
    }
    ImageSet *images  = character->images;
    *character        = *source;
    character->images = images;
    // The animations may have different lengths
    character->frame = source->frame * to->frame_count / from->frame_count;
    if (character->finished) {
        character->frame = to->frame_count - 1;
    }
}

static void Character__DestroyImages(ImageSet *images) {
    for (int i = 0; i < CHARACTER_MODE_COUNT; i++) {
        Animation *animation = &images->animations[i];
        for (int direction = 0; direction < MAX_DIRECTIONS; direction++) {
            Frame *frames = animation->directions[direction];
            for (uint32_t frame = 0; frames != NULL && frame < animation->cof->frame_count; frame++) {
                if (frames[frame].texture != NULL) {
                    SDL_DestroyTexture(frames[frame].texture);
                }
            }
            free(frames);
        }
        for (int part = 0; part < COF_MAX_LAYERS; part++) {
            free(animation->parts[part].data);
        }
        COF_Destroy(&animation->cof);
    }
    free(images);
}

void Character_Destroy(Character **character) {
    if (*character == NULL) {
        return;
    }
    if (--(*character)->images->user_count == 0) {
        Character__DestroyImages((*character)->images);
    }
    free(*character);
    *character = NULL;
}

// Adds light to a pixel. Where nothing is behind it, bright colors are more opaque than dark ones.
static uint32_t Character__AddGlow(uint32_t base, uint32_t light) {
    const uint32_t opacity = SDL_max(light >> 24, SDL_max((light >> 16) & 0xFF, (light >> 8) & 0xFF));
    const bool     solid   = (base & 0xFF) == 0xFF;
    if (opacity == 0) {
        return base;
    }
    uint32_t result = solid ? 0xFF : opacity;
    for (int shift = 8; shift <= 24; shift += 8) {
        const uint32_t channel  = (light >> shift) & 0xFF;
        const uint32_t sum      = ((base >> shift) & 0xFF) + channel;
        result                 |= (solid ? SDL_min(sum, 0xFFU) : channel * 0xFF / opacity) << shift;
    }
    return result;
}

// Draws the body parts of a frame on top of each other. Entries of parts without an image are NULL.
static void Character__ComposeFrame(Frame *frame, const DCCFrame *const *parts, const bool *glows, uint32_t count,
                                    const Palette *palette) {
    SDL_Rect bounds = {0, 0, 0, 0};
    for (uint32_t i = 0; i < count; i++) {
        if (parts[i] != NULL) {
            const SDL_Rect part = {parts[i]->left, parts[i]->top, parts[i]->width, parts[i]->height};
            SDL_GetRectUnion(&bounds, &part, &bounds);
        }
    }
    if (bounds.w == 0 || bounds.h == 0) {
        return;
    }

    uint32_t *pixels = calloc((size_t)bounds.w * (size_t)bounds.h, sizeof(uint32_t));
    FAIL_IF_NULL(pixels);
    for (uint32_t i = 0; i < count; i++) {
        const DCCFrame *part = parts[i];
        for (int y = 0; part != NULL && y < part->height; y++) {
            uint32_t *row = pixels + ((size_t)(part->top - bounds.y + y) * (size_t)bounds.w) + (part->left - bounds.x);
            for (int x = 0; x < part->width; x++) {
                const uint8_t color = part->pixels[((size_t)y * (size_t)part->width) + (size_t)x];
                if (color != 0) {
                    row[x] = glows[i] ? Character__AddGlow(row[x], palette->entries[color]) : palette->entries[color];
                }
            }
        }
    }

    frame->bounds  = bounds;
    frame->texture = Detail_CreateTexture(pixels, bounds.w, bounds.h, true);
    free(pixels);
}

// The number of the direction, clockwise on the screen and starting with the one that faces the viewer. The number of
// directions differs between the animations of a character.
static uint32_t Character__GetTurn(double facing, int count) {
    return (uint32_t)(((int)lround(facing / (2 * PI / count)) + (count * 2)) % count);
}

// Images have their directions in another order
static uint32_t Character__GetImageDirection(uint32_t turn, uint32_t count) {
    // Files with eight directions use every other one
    static const uint8_t directions[MAX_DIRECTIONS] = {4, 8, 0, 9, 5, 10, 1, 11, 6, 12, 2, 13, 7, 14, 3, 15};
    // The only four directions there are point to the sides of the map
    const uint32_t offset = count == 4 ? 2 : 0;
    return count == 1 ? 0 : directions[(turn * (MAX_DIRECTIONS / count)) + offset];
}

static const Frame *Character__GetFrames(Character *character) {
    Animation     *animation = &character->images->animations[character->mode];
    const uint32_t count     = animation->cof->direction_count;
    const uint32_t turn      = count == 1 ? 0 : Character__GetTurn(character->facing, (int)count);
    const uint32_t direction = Character__GetImageDirection(turn, count);
    Frame        **result    = &animation->directions[direction];
    if (*result != NULL) {
        return *result;
    }

    Character__ReadParts(animation);
    const COF *cof = animation->cof;
    *result        = calloc(cof->frame_count, sizeof(Frame));
    FAIL_IF_NULL(*result);

    DCCDirection *images[COF_MAX_LAYERS]     = {NULL}; // By body part
    bool          part_glows[COF_MAX_LAYERS] = {false};
    for (uint32_t i = 0; i < cof->layer_count; i++) {
        const uint8_t part = cof->layers[i].part;
        if (animation->parts[i].data == NULL || images[part] != NULL) {
            continue;
        }
        part_glows[part] = cof->layers[i].transparent && cof->layers[i].effect == COF_EFFECT_GLOW;
        // The images of some parts have less directions than the animation
        const Part    *data       = &animation->parts[i];
        const uint32_t available  = DCC_GetDirectionCount(data->data, data->size);
        const bool     fewer      = direction >= available && available > 0 && count % available == 0;
        const uint32_t image_turn = fewer ? turn / (count / available) : turn;
        images[part]              = DCC_DecodeDirection(data->data, data->size,
                                           fewer ? Character__GetImageDirection(image_turn, available) : direction);
        if (images[part] == NULL) {
            LOG_ERROR("Invalid animation of body part '%s'", part_tokens[part]);
        }
    }

    for (uint32_t i = 0; i < cof->frame_count; i++) {
        const uint8_t  *order                 = COF_GetOrder(cof, turn, i);
        const DCCFrame *parts[COF_MAX_LAYERS] = {NULL};
        bool            glows[COF_MAX_LAYERS] = {false};
        for (uint32_t layer = 0; layer < cof->layer_count; layer++) {
            const DCCDirection *image = order[layer] < COF_MAX_LAYERS ? images[order[layer]] : NULL;
            if (image != NULL && i < image->frame_count) {
                parts[layer] = &image->frames[i];
                glows[layer] = part_glows[order[layer]];
            }
        }
        Character__ComposeFrame(&(*result)[i], parts, glows, cof->layer_count, character->images->palette);
    }

    for (int i = 0; i < COF_MAX_LAYERS; i++) {
        DCC_DestroyDirection(&images[i]);
    }
    return *result;
}

bool Character_HasMode(const Character *character, CharacterMode mode) {
    return character->images->animations[mode].cof != NULL;
}

void Character_SetMode(Character *character, CharacterMode mode) {
    if ((character->mode != mode || character->once) && Character_HasMode(character, mode)) {
        character->mode  = mode;
        character->frame = 0;
        character->once  = false;
    }
}

void Character_Play(Character *character, CharacterMode mode) {
    if (Character_HasMode(character, mode)) {
        character->mode = mode;
    }
    character->frame    = 0;
    character->once     = true;
    character->finished = false;
    character->acted    = false;
    character->plays++;
}

bool Character_IsFinished(const Character *character) { return character->once && character->finished; }

bool Character_TakeAction(Character *character) {
    const uint32_t frame = character->images->animations[character->mode].cof->action_frame;
    // Some animations have no such frame, they hit at their end
    if (!character->once || character->acted || (character->frame < frame && !character->finished)) {
        return false;
    }
    character->acted = true;
    return true;
}

void Character_LookAt(Character *character, double move_x, double move_y) {
    if (move_x != 0 || move_y != 0) {
        // The viewer is where both map coordinates grow
        character->facing = atan2(move_y, move_x) - (PI / 4);
    }
}

CharacterMotion Character_GetMotion(const Character *character) {
    const double part = character->facing / (2 * PI);
    return (CharacterMotion){character->mode, character->once, character->plays,
                             (uint16_t)((int)((part - floor(part)) * 65536) & 0xFFFF)};
}

void Character_SetMotion(Character *character, const CharacterMotion *motion) {
    character->facing = motion->facing * 2 * PI / 65536;
    if (character->facing > PI) {
        character->facing -= 2 * PI;
    }
    if (!motion->once) {
        Character_SetMode(character, motion->mode);
    } else if (character->plays != motion->plays && Character_HasMode(character, motion->mode)) {
        Character_Play(character, motion->mode);
    }
    character->plays = motion->plays;
}

void Character_Update(Character *character, uint64_t delta) {
    const Animation *animation  = &character->images->animations[character->mode];
    const double     step       = (double)delta * TICKS_PER_SECOND * animation->speed / (1000.0 * COF_FULL_SPEED);
    character->frame           += step;
    if (character->once && character->frame >= animation->frame_count) {
        character->frame    = animation->frame_count - 1;
        character->finished = true;
    }
    character->frame = fmod(character->frame, animation->frame_count);
}

void Character_SetColor(Character *character, uint8_t r, uint8_t g, uint8_t b) {
    character->color = (SDL_Color){r, g, b, 0xFF};
}

SDL_Rect Character_GetBounds(Character *character) {
    return Character__GetFrames(character)[(uint32_t)character->frame].bounds;
}

void Character_Draw(Character *character, int x, int y) {
    const Frame *frame = &Character__GetFrames(character)[(uint32_t)character->frame];
    if (frame->texture != NULL) {
        const SDL_Rect dest = {x + frame->bounds.x, y + frame->bounds.y, frame->bounds.w, frame->bounds.h};
        // The textures are shared with others
        SDL_SetTextureColorMod(frame->texture, character->color.r, character->color.g, character->color.b);
        Draw_Texture(frame->texture, NULL, &dest);
    }
}

void Character_DrawShadow(Character *character, int x, int y) {
    const Frame *frame = &Character__GetFrames(character)[(uint32_t)character->frame];
    if (frame->texture == NULL) {
        return;
    }
    static const int order[] = {0, 1, 2, 2, 1, 3};
    const SDL_FColor color   = {0, 0, 0, (float)SHADOW_ALPHA / 0xFF};
    SDL_Vertex       corners[4];
    for (int i = 0; i < 4; i++) {
        const float right  = (float)(i % 2);
        const float bottom = (float)(i / 2);
        const float from_x = (float)frame->bounds.x + (right * (float)frame->bounds.w);
        const float from_y = (float)frame->bounds.y + (bottom * (float)frame->bounds.h);
        corners[i]         = (SDL_Vertex){
            {(float)(x + Draw_GetOffset()) + from_x + (from_y * SHADOW_SLANT), (float)y + (from_y * SHADOW_SLANT)},
            color,
            {right,                                                            bottom                            }
        };
    }
    SDL_SetTextureColorMod(frame->texture, 0xFF, 0xFF, 0xFF);
    SDL_RenderGeometry(sdl_renderer, frame->texture, corners, 4, order, 6);
}

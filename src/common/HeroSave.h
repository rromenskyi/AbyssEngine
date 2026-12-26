#ifndef ABYSS_HERO_SAVE_H
#define ABYSS_HERO_SAVE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define HERO_NAME_MIN_LENGTH 2
#define HERO_NAME_MAX_LENGTH 15
#define HERO_LEVEL_MAX       99

typedef enum HeroClass {
    HERO_CLASS_AMAZON,
    HERO_CLASS_ASSASSIN,
    HERO_CLASS_NECROMANCER,
    HERO_CLASS_BARBARIAN,
    HERO_CLASS_PALADIN,
    HERO_CLASS_SORCERESS,
    HERO_CLASS_DRUID,
    HERO_CLASS_COUNT
} HeroClass;

typedef struct HeroSave {
    char      name[HERO_NAME_MAX_LENGTH + 1];
    HeroClass hero_class;
    int       level;
    int64_t   modified; // Time of the last save, filled in by HeroSave_List
} HeroSave;

typedef enum HeroSaveResult { HERO_SAVE_OK, HERO_SAVE_INVALID, HERO_SAVE_EXISTS, HERO_SAVE_IO_ERROR } HeroSaveResult;

const char *HeroClass_GetName(HeroClass hero_class);

// Sets the directory the heroes are stored in; it is created along with the first hero.
void HeroSave_SetDirectory(const char *directory);

// Names consist of latin letters and may contain a single dash or underscore, but not at either end.
bool HeroSave_IsNameCharAllowed(const char *text, char ch); // Whether ch may be appended to text
bool HeroSave_IsNameValid(const char *name);

// Stores a new hero. Never overwrites an existing one; names are compared case insensitively.
HeroSaveResult HeroSave_Create(const char *name, HeroClass hero_class);
HeroSaveResult HeroSave_Delete(const char *name);

// Returns the stored heroes, most recently saved first. Unreadable files are skipped. Free the result with free().
HeroSave *HeroSave_List(size_t *count);

#endif // ABYSS_HERO_SAVE_H

#include "HeroSave.h"
#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
// After the one above
#include <direct.h>
#include <io.h>
#else
#include <dirent.h>
#endif

#ifdef NO_LOGGING
#define LOG_WARN(...)
#define FAIL_IF_NULL(ptr)                                                                                              \
    if ((ptr) == NULL) {                                                                                               \
        abort();                                                                                                       \
    }
#else
#include "Logging.h"
#endif // NO_LOGGING

#define HERO_FILE_EXTENSION ".hero"
#define HERO_FILE_HEADER    "abyss-hero 1"
#define MAX_DIRECTORY_LEN   4096
#define MAX_FILE_SIZE       (1024 * 1024)
#define HERO_GOLD_MAX       (HERO_LEVEL_MAX * HERO_GOLD_PER_LEVEL)
#define STASH_GOLD_MAX      (HERO_STASH_GOLD + (HERO_LEVEL_MAX * HERO_STASH_GOLD_GAIN))
#define MAX_PATH_LEN        (MAX_DIRECTORY_LEN + 300)

typedef struct HeroText {
    char  *data;
    size_t size;
    size_t capacity;
} HeroText;

typedef struct HeroList {
    HeroSave *heroes;
    size_t    count;
} HeroList;

static const char *const hero_class_names[HERO_CLASS_COUNT] = {
    [HERO_CLASS_AMAZON] = "Amazon",       [HERO_CLASS_ASSASSIN] = "Assassin", [HERO_CLASS_NECROMANCER] = "Necromancer",
    [HERO_CLASS_BARBARIAN] = "Barbarian", [HERO_CLASS_PALADIN] = "Paladin",   [HERO_CLASS_SORCERESS] = "Sorceress",
    [HERO_CLASS_DRUID] = "Druid",
};

static const char *const item_quality_names[ITEM_QUALITY_COUNT] = {"normal", "magic", "rare", "set", "unique"};

static const char *const item_place_names[ITEM_PLACE_COUNT] = {
    [ITEM_PLACE_HAND] = "hand",         [ITEM_PLACE_BACKPACK] = "backpack",   [ITEM_PLACE_STASH] = "stash",
    [ITEM_PLACE_BELT] = "belt",         [ITEM_PLACE_EQUIPMENT] = "equipment", [ITEM_PLACE_SECOND_SET] = "second",
    [ITEM_PLACE_HIRELING] = "hireling", [ITEM_PLACE_CUBE] = "cube",
};

// Lines of the file, and the word for a quest that is done. The first two quests had their own ones.
static const struct {
    const char *key;
    const char *done;
} quest_names[QUEST_COUNT] = {
    [QUEST_DEN] = {"den",      "cleared"},
      [QUEST_RAVEN] = {"raven",    "killed" },
    [QUEST_CAIN] = {"cain",     NULL     },
      [QUEST_TOWER] = {"tower",    "done"   },
    [QUEST_TOOLS] = {"tools",    "done"   },
      [QUEST_ANDARIEL] = {"andariel", "done"   },
    [QUEST_RADAMENT] = {"radament", "done"   },
      [QUEST_STAFF] = {"staff",    NULL     },
    [QUEST_SUN] = {"sun",      "done"   },
      [QUEST_ARCANE] = {"arcane",   "done"   },
    [QUEST_SUMMONER] = {"summoner", "done"   },
      [QUEST_TOMBS] = {"tombs",    "done"   },
    [QUEST_TOME] = {"tome",     "done"   },
      [QUEST_KHALIM] = {"khalim",   NULL     },
    [QUEST_GIDBINN] = {"gidbinn",  "done"   },
      [QUEST_BIRD] = {"bird",     NULL     },
    [QUEST_COUNCIL] = {"council",  "done"   },
      [QUEST_GUARDIAN] = {"guardian", "done"   },
    [QUEST_IZUAL] = {"izual",    "done"   },
      [QUEST_DIABLO] = {"diablo",   "done"   },
    [QUEST_FORGE] = {"forge",    "done"   },
      [QUEST_SIEGE] = {"siege",    "done"   },
    [QUEST_RESCUE] = {"rescue",   "done"   },
      [QUEST_ICE] = {"ice",      NULL     },
    [QUEST_BETRAYAL] = {"betrayal", "done"   },
      [QUEST_ANCIENTS] = {"ancients", "done"   },
    [QUEST_BAAL] = {"baal",     "done"   },
};

static const char *const quest_stage_names[QUEST_STAGE_COUNT] = {
    [QUEST_STAGE_UNKNOWN] = "unknown", [QUEST_STAGE_GIVEN] = "given",       [QUEST_STAGE_ENTERED] = "entered",
    [QUEST_STAGE_DONE] = "done",       [QUEST_STAGE_REWARDED] = "rewarded",
};

static const char *const hireling_kind_names[HIRELING_KIND_COUNT] = {
    [HIRELING_KIND_FIRE] = "fire",       [HIRELING_KIND_COLD] = "cold",
    [HIRELING_KIND_PRAYER] = "prayer",   [HIRELING_KIND_DEFIANCE] = "guard",
    [HIRELING_KIND_AIM] = "aim",         [HIRELING_KIND_WOLF_FIRE] = "wfire",
    [HIRELING_KIND_WOLF_COLD] = "wcold", [HIRELING_KIND_WOLF_LIGHTNING] = "wbolt",
    [HIRELING_KIND_BARBARIAN] = "barb"};

static const char *const cain_quest_names[CAIN_QUEST_COUNT] = {
    [CAIN_QUEST_UNKNOWN] = "unknown",   [CAIN_QUEST_GIVEN] = "given",   [CAIN_QUEST_SCROLL] = "scroll",
    [CAIN_QUEST_KEY] = "key",           [CAIN_QUEST_OPENED] = "opened", [CAIN_QUEST_RESCUED] = "rescued",
    [CAIN_QUEST_REWARDED] = "rewarded",
};

// Whether the stages are sums of the parts that were found, or only numbers for another reason
static bool HeroSave__IsNumber(int quest) {
    return quest == QUEST_STAFF || quest == QUEST_KHALIM || quest == QUEST_BIRD || quest == QUEST_ICE;
}

static int HeroSave__CountStages(int quest) {
    if (quest == QUEST_STAFF) {
        return STAFF_QUEST_COUNT;
    }
    if (quest == QUEST_KHALIM) {
        return KHALIM_QUEST_COUNT;
    }
    if (quest == QUEST_BIRD) {
        return BIRD_QUEST_COUNT;
    }
    if (quest == QUEST_ICE) {
        return ICE_QUEST_COUNT;
    }
    return quest == QUEST_CAIN ? (int)CAIN_QUEST_COUNT : (int)QUEST_STAGE_COUNT;
}

static const char *HeroSave__GetStageName(int quest, int stage) {
    if (quest == QUEST_CAIN) {
        return cain_quest_names[stage];
    }
    return stage == QUEST_STAGE_DONE ? quest_names[quest].done : quest_stage_names[stage];
}

// Returns false if the line is about something else
static bool HeroSave__ParseQuest(const char *key, const char *value, HeroSave *hero) {
    for (int quest = 0; quest < QUEST_COUNT; quest++) {
        if (strcmp(key, quest_names[quest].key) != 0) {
            continue;
        }
        if (HeroSave__IsNumber(quest)) {
            const long parts    = strtol(value, NULL, 10);
            hero->quests[quest] = parts > 0 && parts < HeroSave__CountStages(quest) ? (int)parts : 0;
            return true;
        }
        for (int stage = 0; stage < HeroSave__CountStages(quest); stage++) {
            if (strcmp(value, HeroSave__GetStageName(quest, stage)) == 0) {
                hero->quests[quest] = stage;
            }
        }
        return true;
    }
    return false;
}

static bool HeroSave__AreQuestsValid(const HeroSave *hero) {
    bool valid = (int)hero->difficulty >= 0 && hero->difficulty < DIFFICULTY_COUNT;
    for (int i = 0; valid && i < QUEST_COUNT * DIFFICULTY_COUNT; i++) {
        const int quest = i % QUEST_COUNT;
        const int stage = HeroSave_GetStage(hero, (Difficulty)(i / QUEST_COUNT), (QuestId)quest);
        valid           = stage >= 0 && stage < HeroSave__CountStages(quest);
    }
    return valid;
}

static char     save_directory[MAX_DIRECTORY_LEN];
static uint32_t own_device;
static uint32_t changes;

const char *Difficulty_GetName(Difficulty difficulty) {
    static const char *const names[DIFFICULTY_COUNT] = {"Normal", "Nightmare", "Hell"};
    return names[difficulty];
}

int HeroSave_GetStage(const HeroSave *hero, Difficulty difficulty, QuestId quest) {
    return difficulty == hero->difficulty ? hero->quests[quest] : hero->others[difficulty].quests[quest];
}

bool HeroSave_IsOpen(const HeroSave *hero, Difficulty difficulty) {
    bool open = true;
    for (int i = 0; i < (int)difficulty; i++) {
        open = open && HeroSave_GetStage(hero, (Difficulty)i, QUEST_BAAL) >= QUEST_STAGE_DONE;
    }
    return open;
}

void HeroSave_SetDifficulty(HeroSave *hero, Difficulty difficulty) {
    if (difficulty == hero->difficulty) {
        return;
    }
    HeroProgress *old  = &hero->others[hero->difficulty];
    HeroProgress *next = &hero->others[difficulty];
    memcpy(old->quests, hero->quests, sizeof(old->quests));
    old->waypoints = hero->waypoints;
    memcpy(hero->quests, next->quests, sizeof(hero->quests));
    hero->waypoints  = next->waypoints;
    hero->difficulty = difficulty;
}

const char *HeroClass_GetName(HeroClass hero_class) { return hero_class_names[hero_class]; }

void HeroSave_SetDirectory(const char *directory) { snprintf(save_directory, sizeof(save_directory), "%s", directory); }

bool HeroSave_IsNameCharAllowed(const char *text, char ch) {
    if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')) {
        return true;
    }
    return (ch == '-' || ch == '_') && text[0] != '\0' && strpbrk(text, "-_") == NULL;
}

bool HeroSave_IsNameValid(const char *name) {
    char   accepted[HERO_NAME_MAX_LENGTH + 1] = {0};
    size_t length                             = 0;

    for (; name[length] != '\0'; length++) {
        if (length >= HERO_NAME_MAX_LENGTH || !HeroSave_IsNameCharAllowed(accepted, name[length])) {
            return false;
        }
        accepted[length] = name[length];
    }

    return length >= HERO_NAME_MIN_LENGTH && name[length - 1] != '-' && name[length - 1] != '_';
}

// File names are lower case, so that names are unique regardless of the case sensitivity of the file system
static void HeroSave__GetFileName(const char *name, char *out, size_t size) {
    snprintf(out, size, "%s" HERO_FILE_EXTENSION, name);
    for (char *ch = out; *ch; ch++) {
        *ch = (char)tolower((unsigned char)*ch);
    }
}

// A folder inside of that of the heroes, or that one itself if it is NULL
static void HeroSave__GetFolder(const char *folder, char *out, size_t size) {
    snprintf(out, size, "%s%s%s", save_directory, folder == NULL ? "" : "/", folder == NULL ? "" : folder);
}

static void HeroSave__GetPath(const char *folder, const char *file_name, char *out, size_t size) {
    snprintf(out, size, "%s%s%s/%s", save_directory, folder == NULL ? "" : "/", folder == NULL ? "" : folder,
             file_name);
}

static bool HeroSave__CreateFolder(const char *path) {
#ifdef _WIN32
    return _mkdir(path) == 0 || errno == EEXIST;
#else  // _WIN32
    return mkdir(path, 0755) == 0 || errno == EEXIST;
#endif // _WIN32
}

static bool HeroSave__CreateDirectory(void) {
#ifdef _WIN32
    return _mkdir(save_directory) == 0 || errno == EEXIST;
#else
    // The saves live inside the configuration folder, which may not exist yet
    char parent[MAX_PATH_LEN];
    snprintf(parent, sizeof(parent), "%s", save_directory);
    char *slash = strrchr(parent, '/');
    if (slash != NULL) {
        *slash = '\0';
        if (*parent != '\0') {
            mkdir(parent, 0755);
        }
    }
    return mkdir(save_directory, 0755) == 0 || errno == EEXIST;
#endif
}

static void HeroSave__Print(HeroText *text, const char *format, ...) {
    va_list arguments;
    va_start(arguments, format);
    const int length = vsnprintf(NULL, 0, format, arguments);
    va_end(arguments);
    if (length <= 0) {
        return;
    }
    if (text->size + (size_t)length + 1 > text->capacity) {
        text->capacity = (text->size + (size_t)length + 1) * 2;
        text->data     = realloc(text->data, text->capacity);
        FAIL_IF_NULL(text->data);
    }
    va_start(arguments, format);
    vsnprintf(text->data + text->size, text->capacity - text->size, format, arguments);
    va_end(arguments);
    text->size += (size_t)length;
}

// Plain items only have the line for the item itself
static void HeroSave__WriteMagic(HeroText *text, const HeroItem *item) {
    if (item->quality != ITEM_QUALITY_NORMAL || item->property_count > 0 || item->title[0] != '\0') {
        HeroSave__Print(text, "magic=%s %d %s\n", item_quality_names[item->quality], !item->unidentified, item->title);
    }
    if (item->origin != 0 || item->required_level != 0 || item->wear != 0) {
        HeroSave__Print(text, "itemstate=%d %d %d\n", item->origin, item->required_level, item->wear);
    }
    if (item->grade != ITEM_GRADE_NORMAL || item->ethereal || item->maker[0] != '\0') {
        HeroSave__Print(text, "itemform=%d %d %s\n", item->grade, item->ethereal, item->maker);
    }
    if (item->socket_count > 0) {
        HeroSave__Print(text, "sockets=%d\n", item->socket_count);
    }
    for (int i = 0; i < item->gem_count; i++) {
        HeroSave__Print(text, "gem=%s\n", item->gems[i]);
    }
    if (item->charge_skill != 0) {
        HeroSave__Print(text, "charges=%d %d %d %d\n", item->charge_skill, item->charge_level, item->charges,
                        item->max_charges);
    }
    for (int i = 0; i < item->property_count; i++) {
        const ItemProperty *property = &item->properties[i];
        HeroSave__Print(text, "property=%s %d %d\n", ItemStat_GetCode(property->stat), property->value,
                        property->param);
    }
}

static void HeroSave__WriteProgress(HeroText *text, Difficulty difficulty, const int *quests, uint64_t waypoints) {
    HeroSave__Print(text, "difficulty=%d\nwaypoints=%llu\n", (int)difficulty, (unsigned long long)waypoints);
    for (int i = 0; i < QUEST_COUNT; i++) {
        if (HeroSave__IsNumber(i) && quests[i] > 0) {
            HeroSave__Print(text, "%s=%d\n", quest_names[i].key, quests[i]);
        } else if (quests[i] > 0) {
            HeroSave__Print(text, "%s=%s\n", quest_names[i].key, HeroSave__GetStageName(i, quests[i]));
        }
    }
}

static void HeroSave__Write(HeroText *text, const HeroSave *hero) {
    HeroSave__Print(text, HERO_FILE_HEADER "\nname=%s\nclass=%s\nlevel=%d\nexperience=%lld\ngold=%d\n", hero->name,
                    HeroClass_GetName(hero->hero_class), hero->level, (long long)hero->experience, hero->gold);
    HeroSave__Print(text, "skillpoints=%d\n", hero->skill_points);
    HeroSave__Print(text, "format=%d\nsaved=%lld\n", HERO_SAVE_FORMAT, (long long)hero->modified);
    if (hero->id != 0) {
        HeroSave__Print(text, "id=%016llx %d\n", (unsigned long long)hero->id, hero->shared);
        for (int i = 0; i < hero->stamp.count; i++) {
            HeroSave__Print(text, "stamp=%08x %u\n", (unsigned)hero->stamp.devices[i], (unsigned)hero->stamp.saves[i]);
        }
    }
    // The current one comes last, then it is the current one again after all of them were read
    for (int i = 1; i <= DIFFICULTY_COUNT; i++) {
        const Difficulty difficulty = (Difficulty)((hero->difficulty + i) % DIFFICULTY_COUNT);
        const bool       current    = difficulty == hero->difficulty;
        if (HeroSave_IsOpen(hero, difficulty) || current) {
            HeroSave__WriteProgress(text, difficulty, current ? hero->quests : hero->others[difficulty].quests,
                                    current ? hero->waypoints : hero->others[difficulty].waypoints);
        }
    }
    if (hero->hireling.name != 0) {
        const HeroHireling *hireling = &hero->hireling;
        HeroSave__Print(text, "hireling=%d %s %d %lld %d\n", hireling->name, hireling_kind_names[hireling->kind],
                        hireling->level, (long long)hireling->experience, hireling->dead);
    }
    HeroSave__Print(text, "attributes=%d %d %d %d %d\n", hero->attribute_points, hero->attributes[0],
                    hero->attributes[1], hero->attributes[2], hero->attributes[3]);
    HeroSave__Print(text, "secondset=%d\nstashgold=%d\n", hero->second_set, hero->stash_gold);
    HeroSave__Print(text, "skills=%d\n", hero->skill_count);
    for (int i = 0; i < hero->skill_count; i++) {
        HeroSave__Print(text, "skill=%d %d\n", hero->skills[i].id, hero->skills[i].level);
    }
    HeroSave__Print(text, "leftskill=%d\nrightskill=%d\n", hero->left_skill, hero->right_skill);
    for (int i = 0; i < HERO_HOTKEY_COUNT; i++) {
        HeroSave__Print(text, "hotkey=%d %d\n", i, hero->hotkeys[i]);
    }
    if (hero->has_items) {
        HeroSave__Print(text, "items=%d\n", hero->item_count);
        for (int i = 0; i < hero->item_count; i++) {
            const HeroItem *item = &hero->items[i];
            HeroSave__Print(text, "item=%s %s %d %d %d\n", item->code, item_place_names[item->place], item->x, item->y,
                            item->quantity);
            HeroSave__WriteMagic(text, item);
        }
    }
}

static bool HeroSave__IsValid(const HeroSave *hero) {
    return HeroSave_IsNameValid(hero->name) && (int)hero->hero_class >= 0 && hero->hero_class < HERO_CLASS_COUNT &&
           HeroSave__AreQuestsValid(hero) && (int)hero->hireling.kind >= 0 &&
           hero->hireling.kind < HIRELING_KIND_COUNT && hero->item_count >= 0 && hero->item_count <= HERO_ITEMS_MAX &&
           hero->skill_count >= 0 && hero->skill_count <= HERO_SKILL_COUNT;
}

char *HeroSave_CreateText(const HeroSave *hero, size_t *size) {
    HeroText text = {0};
    HeroSave__Write(&text, hero);
    *size = text.size;
    return text.data;
}

HeroSaveResult HeroSave_StoreIn(const char *folder, const char *file_name, const HeroSave *hero) {
    char directory[MAX_PATH_LEN];
    char full_name[64];
    char path[MAX_PATH_LEN];
    char new_path[MAX_PATH_LEN + 4];
    if (!HeroSave__IsValid(hero)) {
        return HERO_SAVE_INVALID;
    }
    HeroSave__GetFolder(folder, directory, sizeof(directory));
    if (!HeroSave__CreateDirectory() || (folder != NULL && !HeroSave__CreateFolder(directory))) {
        return HERO_SAVE_IO_ERROR;
    }
    snprintf(full_name, sizeof(full_name), "%s" HERO_FILE_EXTENSION, file_name);
    HeroSave__GetPath(folder, full_name, path, sizeof(path));
    snprintf(new_path, sizeof(new_path), "%s.new", path);

    // Keep the old file until the new one is complete
    FILE *file = fopen(new_path, "wb");
    if (file == NULL) {
        return HERO_SAVE_IO_ERROR;
    }
    size_t     size;
    char      *text    = HeroSave_CreateText(hero, &size);
    const bool written = fwrite(text, 1, size, file) == size;
    free(text);
    if (fclose(file) != 0 || !written) {
        remove(new_path);
        return HERO_SAVE_IO_ERROR;
    }
#ifdef _WIN32
    const bool replaced = MoveFileExA(new_path, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else  // _WIN32
    const bool replaced = rename(new_path, path) == 0;
#endif // _WIN32
    if (!replaced) {
        remove(new_path);
        return HERO_SAVE_IO_ERROR;
    }
    changes++;
    return HERO_SAVE_OK;
}

void HeroSave_GetStem(const char *name, char *out, size_t size) {
    snprintf(out, size, "%s", name);
    for (char *ch = out; *ch != '\0'; ch++) {
        *ch = (char)tolower((unsigned char)*ch);
    }
}

HeroSaveResult HeroSave_Save(HeroSave *hero) {
    char     stem[64];
    HeroSave next = *hero;
    next.modified = (int64_t)time(NULL);
    if (next.id != 0) {
        HeroStamp_Count(&next.stamp, own_device);
    }
    HeroSave_GetStem(hero->name, stem, sizeof(stem));
    const HeroSaveResult result = HeroSave_StoreIn(NULL, stem, &next);
    if (result == HERO_SAVE_OK) {
        hero->modified = next.modified;
        hero->stamp    = next.stamp;
    }
    return result;
}

HeroSaveResult HeroSave_Create(const char *name, HeroClass hero_class) {
    if (!HeroSave_IsNameValid(name) || (int)hero_class < 0 || hero_class >= HERO_CLASS_COUNT) {
        return HERO_SAVE_INVALID;
    }

    if (!HeroSave__CreateDirectory()) {
        return HERO_SAVE_IO_ERROR;
    }

    char file_name[64];
    char path[MAX_PATH_LEN];
    HeroSave__GetFileName(name, file_name, sizeof(file_name));
    HeroSave__GetPath(NULL, file_name, path, sizeof(path));

    FILE *file = fopen(path, "wx"); // Fails if the file exists
    if (file == NULL) {
        return errno == EEXIST ? HERO_SAVE_EXISTS : HERO_SAVE_IO_ERROR;
    }
    fclose(file);

    HeroSave hero = {.hero_class = hero_class, .level = 1};
    snprintf(hero.name, sizeof(hero.name), "%s", name);
    const HeroSaveResult result = HeroSave_Save(&hero);
    if (result != HERO_SAVE_OK) {
        remove(path);
    }
    return result;
}

HeroSaveResult HeroSave_RemoveFrom(const char *folder, const char *file_name) {
    char full_name[64];
    char path[MAX_PATH_LEN];
    snprintf(full_name, sizeof(full_name), "%s" HERO_FILE_EXTENSION, file_name);
    HeroSave__GetPath(folder, full_name, path, sizeof(path));
    if (remove(path) != 0) {
        return HERO_SAVE_IO_ERROR;
    }
    changes++;
    return HERO_SAVE_OK;
}

HeroSaveResult HeroSave_Delete(const char *name) {
    char stem[64];
    if (!HeroSave_IsNameValid(name)) {
        return HERO_SAVE_INVALID;
    }
    HeroSave_GetStem(name, stem, sizeof(stem));
    return HeroSave_RemoveFrom(NULL, stem);
}

bool HeroSave_ExistsIn(const char *folder, const char *file_name) {
    char        full_name[64];
    char        path[MAX_PATH_LEN];
    struct stat info;
    snprintf(full_name, sizeof(full_name), "%s" HERO_FILE_EXTENSION, file_name);
    HeroSave__GetPath(folder, full_name, path, sizeof(path));
    return stat(path, &info) == 0;
}

bool HeroSave_Exists(const char *name) {
    char stem[64];
    HeroSave_GetStem(name, stem, sizeof(stem));
    return HeroSave_ExistsIn(NULL, stem);
}

void HeroSave_SetDevice(uint32_t device) { own_device = device; }

uint32_t HeroSave_GetChanges(void) { return changes; }

static bool HeroSave__ParseItem(const char *text, HeroSave *hero) {
    HeroItem item = {0};
    char     place[16];
    char     rest;
    if (hero->item_count >= HERO_ITEMS_MAX ||
        sscanf(text, "%4s %15s %d %d %d %c", item.code, place, &item.x, &item.y, &item.quantity, &rest) != 5) {
        return false;
    }
    for (int i = 0; i < ITEM_PLACE_COUNT; i++) {
        if (strcmp(place, item_place_names[i]) == 0) {
            item.place                      = (ItemPlace)i;
            hero->items[hero->item_count++] = item;
            return true;
        }
    }
    return false;
}

// Belongs to the item before it
static bool HeroSave__ParseMagic(const char *text, HeroSave *hero) {
    char quality[16];
    int  identified;
    int  length = 0;
    if (hero->item_count == 0 || sscanf(text, "%15s %d %n", quality, &identified, &length) != 2 || length == 0) {
        return false;
    }
    HeroItem *item = &hero->items[hero->item_count - 1];
    for (int i = 0; i < ITEM_QUALITY_COUNT; i++) {
        if (strcmp(quality, item_quality_names[i]) == 0) {
            item->quality      = (ItemQuality)i;
            item->unidentified = identified == 0;
            snprintf(item->title, sizeof(item->title), "%s", text + length);
            return true;
        }
    }
    return false;
}

static bool HeroSave__ParseProperty(const char *text, HeroSave *hero) {
    char      code[16];
    int       value;
    int       param = 0;
    HeroItem *item  = hero->item_count == 0 ? NULL : &hero->items[hero->item_count - 1];
    if (item == NULL || item->property_count >= ITEM_PROPERTIES_MAX ||
        sscanf(text, "%15s %d %d", code, &value, &param) < 2 || value < -ITEM_VALUE_MAX || value > ITEM_VALUE_MAX ||
        param < 0 || param > ITEM_VALUE_MAX || ItemStat_Find(code) == ITEM_STAT_COUNT) {
        return false;
    }
    item->properties[item->property_count++] = (ItemProperty){ItemStat_Find(code), value, param};
    return true;
}

// Everything else about the item before it. Returns false if the line is something else or invalid.
static bool HeroSave__ParseItemDetail(const char *key, const char *text, HeroSave *hero) {
    HeroItem *item = hero->item_count == 0 ? NULL : &hero->items[hero->item_count - 1];
    if (item == NULL) {
        return false;
    }
    if (strcmp(key, "itemstate") == 0) {
        return sscanf(text, "%d %d %d", &item->origin, &item->required_level, &item->wear) == 3 && item->origin >= 0 &&
               item->wear >= 0;
    }
    if (strcmp(key, "itemform") == 0) {
        int grade;
        int ethereal;
        int length = 0;
        if (sscanf(text, "%d %d %n", &grade, &ethereal, &length) != 2 || length == 0 || grade < 0 ||
            grade >= ITEM_GRADE_COUNT || (text[length] != '\0' && !HeroSave_IsNameValid(&text[length]))) {
            return false;
        }
        item->grade    = (ItemGrade)grade;
        item->ethereal = ethereal != 0;
        snprintf(item->maker, sizeof(item->maker), "%s", &text[length]);
        return true;
    }
    if (strcmp(key, "sockets") == 0) {
        item->socket_count = (int)strtol(text, NULL, 10);
        return item->socket_count >= 0 && item->socket_count <= ITEM_SOCKETS_MAX;
    }
    if (strcmp(key, "charges") == 0) {
        return sscanf(text, "%d %d %d %d", &item->charge_skill, &item->charge_level, &item->charges,
                      &item->max_charges) == 4 &&
               item->charge_level > 0 && item->charge_level <= ITEM_CHARGE_LEVEL_MAX && item->charges >= 0;
    }
    if (item->gem_count >= item->socket_count || strlen(text) > HERO_ITEM_CODE_MAX_LENGTH) {
        return false;
    }
    snprintf(item->gems[item->gem_count++], sizeof(item->gems[0]), "%s", text);
    return true;
}

static bool HeroSave__ParseHireling(const char *value, HeroSave *hero) {
    HeroHireling result = {0};
    char         kind[8];
    long long    experience;
    int          dead;
    if (sscanf(value, "%d %7s %d %lld %d", &result.name, kind, &result.level, &experience, &dead) != 5 ||
        result.name < 1 || result.name > HIRELING_NAME_COUNT || result.level < 1 || result.level > HIRELING_MAX_LEVEL ||
        experience < 0) {
        return false;
    }
    while (result.kind < HIRELING_KIND_COUNT && strcmp(kind, hireling_kind_names[result.kind]) != 0) {
        result.kind++;
    }
    result.experience = experience;
    result.dead       = dead != 0;
    hero->hireling    = result;
    return result.kind < HIRELING_KIND_COUNT;
}

static bool HeroSave__ParseSkill(const char *text, HeroSave *hero) {
    HeroSkill skill;
    char      rest;
    if (hero->skill_count >= HERO_SKILL_COUNT || sscanf(text, "%d %d %c", &skill.id, &skill.level, &rest) != 2 ||
        skill.id <= 0 || skill.level < 1 || skill.level > HERO_SKILL_LEVEL_MAX) {
        return false;
    }
    hero->skills[hero->skill_count++] = skill;
    return true;
}

// The points that are left come first
static bool HeroSave__ParseAttributes(const char *value, HeroSave *hero) {
    int numbers[HERO_ATTRIBUTE_COUNT + 1];
    if (sscanf(value, "%d %d %d %d %d", &numbers[0], &numbers[1], &numbers[2], &numbers[3], &numbers[4]) !=
        HERO_ATTRIBUTE_COUNT + 1) {
        return false;
    }
    for (int i = 0; i <= HERO_ATTRIBUTE_COUNT; i++) {
        if (numbers[i] < 0 || numbers[i] > HERO_ATTRIBUTE_MAX) {
            return false;
        }
    }
    hero->attribute_points = numbers[0];
    memcpy(hero->attributes, &numbers[1], sizeof(hero->attributes));
    return true;
}

static void HeroSave__ParseHotkey(const char *text, HeroSave *hero) {
    int key;
    int id;
    if (sscanf(text, "%d %d", &key, &id) == 2 && key >= 0 && key < HERO_HOTKEY_COUNT) {
        hero->hotkeys[key] = id;
    }
}

static void HeroSave__ParseId(const char *text, HeroSave *hero) {
    unsigned long long id;
    int                shared;
    if (sscanf(text, "%16llx %d", &id, &shared) == 2) {
        hero->id     = id;
        hero->shared = id != 0 && shared != 0;
    }
}

static bool HeroSave__ParseStamp(const char *text, HeroSave *hero) {
    unsigned device;
    unsigned saves;
    return sscanf(text, "%8x %u", &device, &saves) == 2 && HeroStamp_Add(&hero->stamp, device, saves);
}

// Takes the next line, without its end. Returns false after the last one. What does not fit is the next line.
static bool HeroSave__ReadLine(const char **text, const char *end, char *line, size_t size) {
    size_t length = 0;
    if (*text == end) {
        return false;
    }
    while (*text != end && length + 1 < size) {
        const char ch = *(*text)++;
        if (ch == '\n') {
            break;
        }
        line[length++] = ch;
    }
    line[length]              = '\0';
    line[strcspn(line, "\r")] = '\0';
    return true;
}

bool HeroSave_Parse(const char *text, size_t size, HeroSave *hero) {
    const char *end = text + size;
    memset(hero, 0, sizeof(HeroSave));
    hero->hero_class = HERO_CLASS_COUNT;

    long saved_items    = 0;
    long saved_skills   = -1; // Older files have none
    bool has_attributes = false;
    char line[256];
    bool valid = HeroSave__ReadLine(&text, end, line, sizeof(line)) && strcmp(line, HERO_FILE_HEADER) == 0;

    while (valid && HeroSave__ReadLine(&text, end, line, sizeof(line))) {
        char *value = strchr(line, '=');
        if (value == NULL) {
            continue;
        }
        *value++ = '\0';

        if (strcmp(line, "name") == 0 && HeroSave_IsNameValid(value)) {
            snprintf(hero->name, sizeof(hero->name), "%s", value);
        } else if (strcmp(line, "class") == 0) {
            for (int i = 0; i < HERO_CLASS_COUNT; i++) {
                if (strcmp(value, hero_class_names[i]) == 0) {
                    hero->hero_class = (HeroClass)i;
                }
            }
        } else if (strcmp(line, "level") == 0) {
            const long level = strtol(value, NULL, 10);
            hero->level      = level >= 1 && level <= HERO_LEVEL_MAX ? (int)level : 0;
        } else if (strcmp(line, "experience") == 0) {
            const long long experience = strtoll(value, NULL, 10);
            hero->experience           = experience > 0 ? experience : 0;
        } else if (strcmp(line, "gold") == 0) {
            const long gold = strtol(value, NULL, 10);
            hero->gold      = gold < 0 ? 0 : (int)(gold > HERO_GOLD_MAX ? HERO_GOLD_MAX : gold);
        } else if (strcmp(line, "stashgold") == 0) {
            const long gold  = strtol(value, NULL, 10);
            hero->stash_gold = gold < 0 ? 0 : (int)(gold > STASH_GOLD_MAX ? STASH_GOLD_MAX : gold);
        } else if (strcmp(line, "skillpoints") == 0) {
            const long points  = strtol(value, NULL, 10);
            hero->skill_points = points < 0 ? 0 : (int)(points > HERO_SKILL_POINT_MAX ? HERO_SKILL_POINT_MAX : points);
        } else if (strcmp(line, "attributes") == 0) {
            valid          = HeroSave__ParseAttributes(value, hero);
            has_attributes = true;
        } else if (strcmp(line, "difficulty") == 0) {
            const long difficulty = strtol(value, NULL, 10);
            valid                 = difficulty >= 0 && difficulty < DIFFICULTY_COUNT;
            if (valid) {
                HeroSave_SetDifficulty(hero, (Difficulty)difficulty);
            }
        } else if (strcmp(line, "waypoints") == 0) {
            hero->waypoints = strtoull(value, NULL, 10);
        } else if (strcmp(line, "format") == 0) {
            valid = strtol(value, NULL, 10) <= HERO_SAVE_FORMAT; // Saving a newer one would lose something
        } else if (strcmp(line, "saved") == 0) {
            hero->modified = strtoll(value, NULL, 10);
        } else if (strcmp(line, "id") == 0) {
            HeroSave__ParseId(value, hero);
        } else if (strcmp(line, "stamp") == 0) {
            valid = HeroSave__ParseStamp(value, hero);
        } else if (strcmp(line, "secondset") == 0) {
            hero->second_set = strcmp(value, "1") == 0;
        } else if (strcmp(line, "skills") == 0) {
            saved_skills = strtol(value, NULL, 10);
        } else if (strcmp(line, "skill") == 0) {
            valid = HeroSave__ParseSkill(value, hero);
        } else if (strcmp(line, "leftskill") == 0) {
            hero->left_skill = (int)strtol(value, NULL, 10);
        } else if (strcmp(line, "rightskill") == 0) {
            hero->right_skill = (int)strtol(value, NULL, 10);
        } else if (strcmp(line, "hotkey") == 0) {
            HeroSave__ParseHotkey(value, hero);
        } else if (HeroSave__ParseQuest(line, value, hero)) {
            continue;
        } else if (strcmp(line, "hireling") == 0) {
            valid = HeroSave__ParseHireling(value, hero);
        } else if (strcmp(line, "items") == 0) {
            hero->has_items = true;
            saved_items     = strtol(value, NULL, 10);
        } else if (strcmp(line, "item") == 0) {
            valid = HeroSave__ParseItem(value, hero);
        } else if (strcmp(line, "magic") == 0) {
            valid = HeroSave__ParseMagic(value, hero);
        } else if (strcmp(line, "itemstate") == 0 || strcmp(line, "itemform") == 0 || strcmp(line, "sockets") == 0 ||
                   strcmp(line, "gem") == 0 || strcmp(line, "charges") == 0) {
            valid = HeroSave__ParseItemDetail(line, value, hero);
        } else if (strcmp(line, "property") == 0) {
            valid = HeroSave__ParseProperty(value, hero);
        }
    }
    valid = valid && saved_items == hero->item_count && (saved_skills < 0 || saved_skills == hero->skill_count);
    if (saved_skills < 0 && hero->level > 1) {
        hero->skill_points += hero->level - 1; // There were no points for new levels before there were skills
    }
    if (!has_attributes && hero->level > 1) {
        hero->attribute_points = (hero->level - 1) * HERO_LEVEL_POINTS;
    }
    return valid && hero->hero_class != HERO_CLASS_COUNT && hero->level != 0 && hero->name[0] != '\0';
}

static bool HeroSave__ReadFile(const char *folder, const char *file_name, HeroSave *hero) {
    char        path[MAX_PATH_LEN];
    struct stat info;
    HeroSave__GetPath(folder, file_name, path, sizeof(path));
    if (stat(path, &info) != 0 || info.st_size <= 0 || info.st_size > MAX_FILE_SIZE) {
        return false;
    }
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return false;
    }
    char *text = malloc((size_t)info.st_size);
    FAIL_IF_NULL(text);
    const size_t size  = fread(text, 1, (size_t)info.st_size, file);
    const bool   valid = HeroSave_Parse(text, size, hero);
    free(text);
    fclose(file);
    hero->modified = hero->modified > 0 ? hero->modified : (int64_t)info.st_mtime; // Older files do not tell
    if (folder != NULL) {
        return valid;
    }
    // Heroes are looked up by name, so a renamed file could not be deleted later on
    char expected_file_name[64];
    HeroSave__GetFileName(hero->name, expected_file_name, sizeof(expected_file_name));
    return valid && strcmp(file_name, expected_file_name) == 0;
}

bool HeroSave_LoadFrom(const char *folder, const char *file_name, HeroSave *hero) {
    char full_name[64];
    snprintf(full_name, sizeof(full_name), "%s" HERO_FILE_EXTENSION, file_name);
    return HeroSave__ReadFile(folder, full_name, hero);
}

bool HeroSave_Load(const char *name, HeroSave *hero) {
    char stem[64];
    if (!HeroSave_IsNameValid(name)) {
        return false;
    }
    HeroSave_GetStem(name, stem, sizeof(stem));
    return HeroSave_LoadFrom(NULL, stem, hero);
}

static void HeroSave__AddToList(HeroList *list, const char *folder, const char *file_name) {
    const size_t extension_length = strlen(HERO_FILE_EXTENSION);
    const size_t length           = strlen(file_name);
    if (length <= extension_length || strcmp(file_name + length - extension_length, HERO_FILE_EXTENSION) != 0) {
        return;
    }

    HeroSave hero;
    if (!HeroSave__ReadFile(folder, file_name, &hero)) {
        LOG_WARN("Skipping invalid hero file '%s/%s'", save_directory, file_name);
        return;
    }

    list->heroes = realloc(list->heroes, (list->count + 1) * sizeof(HeroSave));
    FAIL_IF_NULL(list->heroes);
    list->heroes[list->count++] = hero;
}

static int HeroSave__Compare(const void *left, const void *right) {
    const HeroSave *a = left;
    const HeroSave *b = right;
    if (a->modified != b->modified) {
        return a->modified > b->modified ? -1 : 1;
    }
    return strcmp(a->name, b->name);
}

HeroSave *HeroSave_List(size_t *count) { return HeroSave_ListIn(NULL, count); }

HeroSave *HeroSave_ListIn(const char *folder, size_t *count) {
    HeroList list = {NULL, 0};

#ifdef _WIN32
    char pattern[MAX_PATH_LEN];
    HeroSave__GetPath(folder, "*" HERO_FILE_EXTENSION, pattern, sizeof(pattern));
    struct _finddata_t entry;
    const intptr_t     handle = _findfirst(pattern, &entry);
    if (handle != -1) {
        do {
            HeroSave__AddToList(&list, folder, entry.name);
        } while (_findnext(handle, &entry) == 0);
        _findclose(handle);
    }
#else
    char path[MAX_PATH_LEN];
    HeroSave__GetFolder(folder, path, sizeof(path));
    DIR *directory = opendir(path);
    if (directory != NULL) {
        const struct dirent *entry;
        while ((entry = readdir(directory)) != NULL) {
            HeroSave__AddToList(&list, folder, entry->d_name);
        }
        closedir(directory);
    }
#endif

    if (list.count > 1) {
        qsort(list.heroes, list.count, sizeof(HeroSave), HeroSave__Compare);
    }

    *count = list.count;
    return list.heroes;
}

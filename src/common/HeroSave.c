#include "HeroSave.h"
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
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
#define HERO_GOLD_MAX       (HERO_LEVEL_MAX * HERO_GOLD_PER_LEVEL)
#define STASH_GOLD_MAX      (HERO_STASH_GOLD + (HERO_LEVEL_MAX * HERO_STASH_GOLD_GAIN))
#define MAX_PATH_LEN        (MAX_DIRECTORY_LEN + 300)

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
    [ITEM_PLACE_HIRELING] = "hireling",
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

static int HeroSave__CountStages(int quest) {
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
    for (int i = 0; i < QUEST_COUNT; i++) {
        if (hero->quests[i] < 0 || hero->quests[i] >= HeroSave__CountStages(i)) {
            return false;
        }
    }
    return true;
}

static char save_directory[MAX_DIRECTORY_LEN];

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

static void HeroSave__GetPath(const char *file_name, char *out, size_t size) {
    snprintf(out, size, "%s/%s", save_directory, file_name);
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

// Plain items only have the line for the item itself
static void HeroSave__WriteMagic(FILE *file, const HeroItem *item) {
    if (item->quality != ITEM_QUALITY_NORMAL || item->property_count > 0 || item->title[0] != '\0') {
        fprintf(file, "magic=%s %d %s\n", item_quality_names[item->quality], !item->unidentified, item->title);
    }
    if (item->origin != 0 || item->required_level != 0 || item->wear != 0) {
        fprintf(file, "itemstate=%d %d %d\n", item->origin, item->required_level, item->wear);
    }
    if (item->grade != ITEM_GRADE_NORMAL || item->ethereal || item->maker[0] != '\0') {
        fprintf(file, "itemform=%d %d %s\n", item->grade, item->ethereal, item->maker);
    }
    if (item->socket_count > 0) {
        fprintf(file, "sockets=%d\n", item->socket_count);
    }
    for (int i = 0; i < item->gem_count; i++) {
        fprintf(file, "gem=%s\n", item->gems[i]);
    }
    if (item->charge_skill != 0) {
        fprintf(file, "charges=%d %d %d %d\n", item->charge_skill, item->charge_level, item->charges,
                item->max_charges);
    }
    for (int i = 0; i < item->property_count; i++) {
        const ItemProperty *property = &item->properties[i];
        fprintf(file, "property=%s %d %d\n", ItemStat_GetCode(property->stat), property->value, property->param);
    }
}

static bool HeroSave__Write(FILE *file, const HeroSave *hero) {
    fprintf(file, HERO_FILE_HEADER "\nname=%s\nclass=%s\nlevel=%d\nexperience=%lld\ngold=%d\n", hero->name,
            HeroClass_GetName(hero->hero_class), hero->level, (long long)hero->experience, hero->gold);
    fprintf(file, "skillpoints=%d\nwaypoints=%u\n", hero->skill_points, hero->waypoints);
    for (int i = 0; i < QUEST_COUNT; i++) {
        if (hero->quests[i] > 0) {
            fprintf(file, "%s=%s\n", quest_names[i].key, HeroSave__GetStageName(i, hero->quests[i]));
        }
    }
    if (hero->hireling.name != 0) {
        const HeroHireling *hireling = &hero->hireling;
        fprintf(file, "hireling=%d %s %d %lld %d\n", hireling->name, hireling_kind_names[hireling->kind],
                hireling->level, (long long)hireling->experience, hireling->dead);
    }
    fprintf(file, "attributes=%d %d %d %d %d\n", hero->attribute_points, hero->attributes[0], hero->attributes[1],
            hero->attributes[2], hero->attributes[3]);
    fprintf(file, "secondset=%d\nstashgold=%d\n", hero->second_set, hero->stash_gold);
    fprintf(file, "skills=%d\n", hero->skill_count);
    for (int i = 0; i < hero->skill_count; i++) {
        fprintf(file, "skill=%d %d\n", hero->skills[i].id, hero->skills[i].level);
    }
    fprintf(file, "leftskill=%d\nrightskill=%d\n", hero->left_skill, hero->right_skill);
    for (int i = 0; i < HERO_HOTKEY_COUNT; i++) {
        fprintf(file, "hotkey=%d %d\n", i, hero->hotkeys[i]);
    }
    if (hero->has_items) {
        fprintf(file, "items=%d\n", hero->item_count);
        for (int i = 0; i < hero->item_count; i++) {
            const HeroItem *item = &hero->items[i];
            fprintf(file, "item=%s %s %d %d %d\n", item->code, item_place_names[item->place], item->x, item->y,
                    item->quantity);
            HeroSave__WriteMagic(file, item);
        }
    }
    const bool written = ferror(file) == 0;
    return fclose(file) == 0 && written;
}

HeroSaveResult HeroSave_Save(const HeroSave *hero) {
    if (!HeroSave_IsNameValid(hero->name) || (int)hero->hero_class < 0 || hero->hero_class >= HERO_CLASS_COUNT ||
        !HeroSave__AreQuestsValid(hero) || (int)hero->hireling.kind < 0 || hero->hireling.kind >= HIRELING_KIND_COUNT ||
        hero->item_count < 0 || hero->item_count > HERO_ITEMS_MAX || hero->skill_count < 0 ||
        hero->skill_count > HERO_SKILL_COUNT) {
        return HERO_SAVE_INVALID;
    }
    char file_name[64];
    char path[MAX_PATH_LEN];
    char new_path[MAX_PATH_LEN + 4];
    HeroSave__GetFileName(hero->name, file_name, sizeof(file_name));
    HeroSave__GetPath(file_name, path, sizeof(path));
    snprintf(new_path, sizeof(new_path), "%s.new", path);

    // Keep the old file until the new one is complete
    FILE *file = fopen(new_path, "w");
    if (file == NULL) {
        return HERO_SAVE_IO_ERROR;
    }
    if (!HeroSave__Write(file, hero)) {
        remove(new_path);
        return HERO_SAVE_IO_ERROR;
    }
#ifdef _WIN32
    remove(path); // Files cannot be renamed to an existing name
#endif
    return rename(new_path, path) == 0 ? HERO_SAVE_OK : HERO_SAVE_IO_ERROR;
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
    HeroSave__GetPath(file_name, path, sizeof(path));

    FILE *file = fopen(path, "wx"); // Fails if the file exists
    if (file == NULL) {
        return errno == EEXIST ? HERO_SAVE_EXISTS : HERO_SAVE_IO_ERROR;
    }

    HeroSave hero = {0};
    snprintf(hero.name, sizeof(hero.name), "%s", name);
    hero.hero_class = hero_class;
    hero.level      = 1;
    if (!HeroSave__Write(file, &hero)) {
        remove(path);
        return HERO_SAVE_IO_ERROR;
    }
    return HERO_SAVE_OK;
}

HeroSaveResult HeroSave_Delete(const char *name) {
    if (!HeroSave_IsNameValid(name)) {
        return HERO_SAVE_INVALID;
    }

    char file_name[64];
    char path[MAX_PATH_LEN];
    HeroSave__GetFileName(name, file_name, sizeof(file_name));
    HeroSave__GetPath(file_name, path, sizeof(path));
    return remove(path) == 0 ? HERO_SAVE_OK : HERO_SAVE_IO_ERROR;
}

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

static bool HeroSave__Load(const char *file_name, HeroSave *hero) {
    char        path[MAX_PATH_LEN];
    struct stat info;
    HeroSave__GetPath(file_name, path, sizeof(path));

    FILE *file = fopen(path, "r");
    if (file == NULL) {
        return false;
    }

    memset(hero, 0, sizeof(HeroSave));
    hero->hero_class = HERO_CLASS_COUNT;
    hero->modified   = stat(path, &info) == 0 ? (int64_t)info.st_mtime : 0;

    long saved_items    = 0;
    long saved_skills   = -1; // Older files have none
    bool has_attributes = false;
    char line[256];
    bool valid = fgets(line, sizeof(line), file) != NULL;
    if (valid) {
        line[strcspn(line, "\r\n")] = '\0';
        valid                       = strcmp(line, HERO_FILE_HEADER) == 0;
    }

    while (valid && fgets(line, sizeof(line), file) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';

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
        } else if (strcmp(line, "waypoints") == 0) {
            hero->waypoints = (unsigned)strtoul(value, NULL, 10);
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
    fclose(file);

    // Heroes are looked up by name, so a renamed file could not be deleted later on
    char expected_file_name[64];
    HeroSave__GetFileName(hero->name, expected_file_name, sizeof(expected_file_name));
    return valid && hero->hero_class != HERO_CLASS_COUNT && hero->level != 0 &&
           strcmp(file_name, expected_file_name) == 0;
}

static void HeroSave__AddToList(HeroList *list, const char *file_name) {
    const size_t extension_length = strlen(HERO_FILE_EXTENSION);
    const size_t length           = strlen(file_name);
    if (length <= extension_length || strcmp(file_name + length - extension_length, HERO_FILE_EXTENSION) != 0) {
        return;
    }

    HeroSave hero;
    if (!HeroSave__Load(file_name, &hero)) {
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

HeroSave *HeroSave_List(size_t *count) {
    HeroList list = {NULL, 0};

#ifdef _WIN32
    char pattern[MAX_PATH_LEN];
    HeroSave__GetPath("*" HERO_FILE_EXTENSION, pattern, sizeof(pattern));
    struct _finddata_t entry;
    const intptr_t     handle = _findfirst(pattern, &entry);
    if (handle != -1) {
        do {
            HeroSave__AddToList(&list, entry.name);
        } while (_findnext(handle, &entry) == 0);
        _findclose(handle);
    }
#else
    DIR *directory = opendir(save_directory);
    if (directory != NULL) {
        const struct dirent *entry;
        while ((entry = readdir(directory)) != NULL) {
            HeroSave__AddToList(&list, entry->d_name);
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

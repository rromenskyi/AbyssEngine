#undef NDEBUG
#include "../src/common/HeroSave.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_DIRECTORY "hero_save_test_data"

static void write_file(const char *path, const char *content) {
    FILE *file = fopen(path, "w");
    assert(file != NULL);
    fputs(content, file);
    fclose(file);
}

static size_t count_heroes(void) {
    size_t count;
    free(HeroSave_List(&count));
    return count;
}

// What is in the cube stays there
static void test_cube(void) {
    static HeroSave hero = {.name = "Cub", .hero_class = HERO_CLASS_DRUID, .level = 1, .has_items = true, .item_count = 1};
    static HeroSave again;
    hero.items[0] = (HeroItem){.code = "gcr", .place = ITEM_PLACE_CUBE, .x = 2, .y = 3};
    size_t size;
    char  *text = HeroSave_CreateText(&hero, &size);
    assert(text != NULL && HeroSave_Parse(text, size, &again) && again.item_count == 1);
    free(text);
    assert(again.items[0].place == ITEM_PLACE_CUBE && again.items[0].x == 2 && again.items[0].y == 3);
}

// Every difficulty has its own quests and waypoints, and all of them are saved
static void test_difficulties(void) {
    static HeroSave hero;
    static HeroSave copy;
    hero            = (HeroSave){.name = "Kai", .hero_class = HERO_CLASS_DRUID, .level = 30, .waypoints = 7};
    size_t size;
    hero.quests[QUEST_DEN] = QUEST_STAGE_REWARDED;
    assert(HeroSave_IsOpen(&hero, DIFFICULTY_NORMAL) && !HeroSave_IsOpen(&hero, DIFFICULTY_NIGHTMARE));
    hero.quests[QUEST_BAAL] = QUEST_STAGE_DONE;
    assert(HeroSave_IsOpen(&hero, DIFFICULTY_NIGHTMARE) && !HeroSave_IsOpen(&hero, DIFFICULTY_HELL));
    HeroSave_SetDifficulty(&hero, DIFFICULTY_NIGHTMARE);
    assert(hero.quests[QUEST_DEN] == 0 && hero.waypoints == 0 && !HeroSave_IsOpen(&hero, DIFFICULTY_HELL));
    hero.quests[QUEST_STAFF] = STAFF_QUEST_CUBE;
    hero.waypoints           = 3;
    char *text               = HeroSave_CreateText(&hero, &size);
    assert(HeroSave_Parse(text, size, &copy) && copy.difficulty == DIFFICULTY_NIGHTMARE && copy.waypoints == 3);
    assert(copy.quests[QUEST_STAFF] == STAFF_QUEST_CUBE && copy.quests[QUEST_DEN] == 0);
    assert(HeroSave_GetStage(&copy, DIFFICULTY_NORMAL, QUEST_DEN) == QUEST_STAGE_REWARDED);
    free(text);
    HeroSave_SetDifficulty(&copy, DIFFICULTY_NORMAL);
    assert(copy.waypoints == 7 && copy.quests[QUEST_BAAL] == QUEST_STAGE_DONE && copy.quests[QUEST_STAFF] == 0);
    assert(HeroSave_GetStage(&copy, DIFFICULTY_NIGHTMARE, QUEST_STAFF) == STAFF_QUEST_CUBE);
    // Playing below again loses nothing of what is above
    text = HeroSave_CreateText(&copy, &size);
    assert(HeroSave_Parse(text, size, &hero) && hero.difficulty == DIFFICULTY_NORMAL);
    assert(HeroSave_GetStage(&hero, DIFFICULTY_NIGHTMARE, QUEST_STAFF) == STAFF_QUEST_CUBE);
    free(text);
}

int main(void) {
    test_cube();
    assert(HeroSave_IsNameValid("Bob"));
    assert(HeroSave_IsNameValid("Bo-b"));
    assert(HeroSave_IsNameValid("abcdefghijklmno"));
    assert(!HeroSave_IsNameValid("abcdefghijklmnop"));
    assert(!HeroSave_IsNameValid(""));
    assert(!HeroSave_IsNameValid("B"));
    assert(!HeroSave_IsNameValid("-Bob"));
    assert(!HeroSave_IsNameValid("Bob_"));
    assert(!HeroSave_IsNameValid("B-o_b"));
    assert(!HeroSave_IsNameValid("../Bob"));

    // A missing directory is an empty list
    HeroSave_SetDirectory("hero_save_test_missing");
    assert(count_heroes() == 0);

    // Leftovers of an aborted run
    HeroSave_SetDirectory(TEST_DIRECTORY);
    HeroSave_Delete("Bob");
    HeroSave_Delete("Alice");
    remove(TEST_DIRECTORY "/broken.hero");
    remove(TEST_DIRECTORY "/renamed.hero");
    assert(count_heroes() == 0);

    assert(HeroSave_Create("Bob", HERO_CLASS_DRUID) == HERO_SAVE_OK);
    assert(HeroSave_Create("bOB", HERO_CLASS_AMAZON) == HERO_SAVE_EXISTS);
    assert(HeroSave_Create("../Bob", HERO_CLASS_AMAZON) == HERO_SAVE_INVALID);
    assert(HeroSave_Create("Carl", HERO_CLASS_COUNT) == HERO_SAVE_INVALID);

    size_t    count;
    HeroSave *heroes = HeroSave_List(&count);
    assert(count == 1);
    assert(strcmp(heroes[0].name, "Bob") == 0);
    assert(heroes[0].hero_class == HERO_CLASS_DRUID);
    assert(heroes[0].level == 1);

    // Items survive a round trip
    assert(!heroes[0].has_items);
    HeroSave hero            = heroes[0];
    hero.has_items           = true;
    hero.level               = 2;
    hero.experience          = 3837739017;
    hero.gold                = 1234;
    hero.item_count          = 2;
    hero.quests[QUEST_DEN]   = QUEST_STAGE_DONE;
    hero.waypoints           = 5 | (1ULL << 38);
    hero.quests[QUEST_STAFF] = STAFF_QUEST_CUBE | STAFF_QUEST_READ;
    hero.quests[QUEST_CAIN]  = CAIN_QUEST_OPENED;
    hero.quests[QUEST_RAVEN] = QUEST_STAGE_DONE;
    hero.hireling            = (HeroHireling){7, HIRELING_KIND_COLD, 9, 12345678901, true};
    hero.skill_points        = 3;
    hero.skill_count         = 2;
    hero.skills[0]           = (HeroSkill){225, 4};
    hero.skills[1]           = (HeroSkill){229, 1};
    hero.left_skill          = 225;
    hero.right_skill         = 229;
    hero.hotkeys[7]          = 225;
    hero.items[0]            = (HeroItem){.code = "jav", .place = ITEM_PLACE_EQUIPMENT, .x = 3, .quantity = 60};
    hero.items[1]            = (HeroItem){.code     = "hp1",
                                          .place    = ITEM_PLACE_STASH,
                                          .x        = 5,
                                          .y        = 7,
                                          .grade    = ITEM_GRADE_LOW,
                                          .ethereal = true,
                                          .maker    = "Bob"};
    hero.stash_gold          = 777;
    assert(HeroSave_Save(&hero) == HERO_SAVE_OK);
    free(heroes);
    heroes = HeroSave_List(&count);
    assert(heroes[0].level == 2 && heroes[0].experience == 3837739017);
    assert(heroes[0].gold == 1234);
    assert(heroes[0].waypoints == (5 | (1ULL << 38)) && heroes[0].quests[QUEST_STAFF] == 18 &&
           heroes[0].quests[QUEST_CAIN] == CAIN_QUEST_OPENED);
    const HeroHireling *hireling = &heroes[0].hireling;
    assert(heroes[0].quests[QUEST_RAVEN] == QUEST_STAGE_DONE && hireling->name == 7 && hireling->dead);
    assert(hireling->kind == HIRELING_KIND_COLD && hireling->level == 9 && hireling->experience == 12345678901);
    assert(heroes[0].quests[QUEST_DEN] == QUEST_STAGE_DONE && heroes[0].skill_points == 3);
    assert(heroes[0].skill_count == 2 && heroes[0].skills[0].id == 225 && heroes[0].skills[0].level == 4);
    assert(heroes[0].skills[1].id == 229 && heroes[0].left_skill == 225 && heroes[0].right_skill == 229);
    assert(heroes[0].hotkeys[7] == 225 && heroes[0].hotkeys[0] == 0);
    assert(count == 1 && heroes[0].has_items && heroes[0].item_count == 2);
    for (int i = 0; i < 2; i++) {
        const HeroItem *item = &heroes[0].items[i];
        assert(strcmp(item->code, hero.items[i].code) == 0 && item->place == hero.items[i].place);
        assert(item->grade == hero.items[i].grade && item->ethereal == hero.items[i].ethereal);
        assert(strcmp(item->maker, hero.items[i].maker) == 0 && heroes[0].stash_gold == 777);
        assert(item->x == hero.items[i].x && item->y == hero.items[i].y && item->quantity == hero.items[i].quantity);
    }
    free(heroes);

    // Every kind of hireling comes back
    for (int i = 0; i < HIRELING_KIND_COUNT; i++) {
        hero.hireling = (HeroHireling){1 + i, (HirelingKind)i, 30, 5, false};
        assert(HeroSave_Save(&hero) == HERO_SAVE_OK);
        heroes = HeroSave_List(&count);
        assert(count == 1 && (int)heroes[0].hireling.kind == i && heroes[0].hireling.name == 1 + i);
        free(heroes);
    }

    write_file(TEST_DIRECTORY "/bob.hero", "abyss-hero 1\nname=Bob\nclass=Druid\nlevel=1\nhireling=99 fire 3 0 0\n");
    assert(count_heroes() == 0);

    // Files with missing or broken items are invalid
    write_file(TEST_DIRECTORY "/bob.hero", "abyss-hero 1\nname=Bob\nclass=Druid\nlevel=1\nitems=1\n");
    assert(count_heroes() == 0);
    write_file(TEST_DIRECTORY "/bob.hero",
               "abyss-hero 1\nname=Bob\nclass=Druid\nlevel=1\nitems=1\nitem=hp1 nowhere 0 0 0\n");
    assert(count_heroes() == 0);
    write_file(TEST_DIRECTORY "/bob.hero", "abyss-hero 1\nname=Bob\nclass=Druid\nlevel=1\n");
    assert(count_heroes() == 1);

    // Files without gold or with a nonsensical amount, and those from before there were quests
    heroes = HeroSave_List(&count);
    assert(count == 1 && heroes[0].quests[QUEST_DEN] == QUEST_STAGE_UNKNOWN && heroes[0].skill_points == 0);
    assert(count == 1 && heroes[0].gold == 0);
    free(heroes);
    write_file(TEST_DIRECTORY "/bob.hero", "abyss-hero 1\nname=Bob\nclass=Druid\nlevel=1\ngold=-5\n");
    heroes = HeroSave_List(&count);
    assert(count == 1 && heroes[0].gold == 0);
    free(heroes);

    // Heroes from before there were skills get the points of their levels, others keep what they have
    write_file(TEST_DIRECTORY "/bob.hero", "abyss-hero 1\nname=Bob\nclass=Druid\nlevel=5\nskillpoints=1\n");
    heroes = HeroSave_List(&count);
    assert(count == 1 && heroes[0].skill_points == 5);
    free(heroes);
    write_file(TEST_DIRECTORY "/bob.hero", "abyss-hero 1\nname=Bob\nclass=Druid\nlevel=5\nskillpoints=1\nskills=0\n");
    heroes = HeroSave_List(&count);
    assert(count == 1 && heroes[0].skill_points == 1);
    free(heroes);
    write_file(TEST_DIRECTORY "/bob.hero", "abyss-hero 1\nname=Bob\nclass=Druid\nlevel=5\nskills=1\n");
    assert(count_heroes() == 0);
    write_file(TEST_DIRECTORY "/bob.hero", "abyss-hero 1\nname=Bob\nclass=Druid\nlevel=5\nskills=1\nskill=225 21\n");
    assert(count_heroes() == 0);
    write_file(TEST_DIRECTORY "/bob.hero", "abyss-hero 1\nname=Bob\nclass=Druid\nlevel=1\n");

    // Attributes, and heroes from before there were any
    heroes = HeroSave_List(&count);
    assert(count == 1 && heroes[0].attribute_points == 0 && !heroes[0].second_set);
    free(heroes);
    write_file(TEST_DIRECTORY "/bob.hero", "abyss-hero 1\nname=Bob\nclass=Druid\nlevel=4\n");
    heroes = HeroSave_List(&count);
    assert(count == 1 && heroes[0].attribute_points == 3 * HERO_LEVEL_POINTS);
    HeroSave changed                            = heroes[0];
    changed.attribute_points                    = 2;
    changed.attributes[HERO_ATTRIBUTE_VITALITY] = 13;
    changed.second_set                          = true;
    free(heroes);
    assert(HeroSave_Save(&changed) == HERO_SAVE_OK);
    heroes = HeroSave_List(&count);
    assert(count == 1 && heroes[0].attribute_points == 2 && heroes[0].second_set);
    assert(heroes[0].attributes[HERO_ATTRIBUTE_VITALITY] == 13 && heroes[0].attributes[HERO_ATTRIBUTE_ENERGY] == 0);
    free(heroes);
    write_file(TEST_DIRECTORY "/bob.hero", "abyss-hero 1\nname=Bob\nclass=Druid\nlevel=4\nattributes=1 2 -3 4 5\n");
    assert(count_heroes() == 0);
    write_file(TEST_DIRECTORY "/bob.hero", "abyss-hero 1\nname=Bob\nclass=Druid\nlevel=1\n");

    // Magic items
    HeroSave rich   = changed;
    rich.has_items  = true;
    rich.item_count = 2;
    rich.items[0]   = (HeroItem){
        .code           = "cap",
        .place          = ITEM_PLACE_BACKPACK,
        .quality        = ITEM_QUALITY_RARE,
        .unidentified   = true,
        .title          = "Beast Horn",
        .property_count = 2,
        .properties     = {{ITEM_STAT_DEFENSE_PERCENT, 25, 0}, {ITEM_STAT_SKILL, -3, 36}}
    };
    rich.items[1] = (HeroItem){.code         = "hp1",
                               .place        = ITEM_PLACE_BELT,
                               .socket_count = 2,
                               .gem_count    = 1,
                               .gems         = {"r01"},
                               .wear         = 7,
                               .charge_skill = 36,
                               .charge_level = 2,
                               .charges      = 3,
                               .max_charges  = 9};
    assert(HeroSave_Save(&rich) == HERO_SAVE_OK);
    heroes = HeroSave_List(&count);
    assert(count == 1 && heroes[0].item_count == 2 && heroes[0].items[0].unidentified);
    assert(heroes[0].items[0].quality == ITEM_QUALITY_RARE && strcmp(heroes[0].items[0].title, "Beast Horn") == 0);
    assert(heroes[0].items[0].property_count == 2 &&
           heroes[0].items[0].properties[0].stat == ITEM_STAT_DEFENSE_PERCENT);
    assert(heroes[0].items[0].properties[1].value == -3 && heroes[0].items[0].properties[1].param == 36 &&
           heroes[0].items[1].quality == ITEM_QUALITY_NORMAL);
    assert(heroes[0].items[1].socket_count == 2 && strcmp(heroes[0].items[1].gems[0], "r01") == 0);
    assert(heroes[0].items[1].wear == 7 && heroes[0].items[1].charges == 3 && heroes[0].items[1].charge_skill == 36);
    free(heroes);
    write_file(TEST_DIRECTORY "/bob.hero", "abyss-hero 1\nname=Bob\nclass=Druid\nlevel=1\nproperty=str 5\n");
    assert(count_heroes() == 0);
    write_file(TEST_DIRECTORY "/bob.hero", "abyss-hero 1\nname=Bob\nclass=Druid\nlevel=1\n");

    // Invalid files are skipped
    write_file(TEST_DIRECTORY "/broken.hero", "garbage\n");
    write_file(TEST_DIRECTORY "/renamed.hero", "abyss-hero 1\nname=Other\nclass=Druid\nlevel=1\n");
    assert(HeroSave_Create("Alice", HERO_CLASS_PALADIN) == HERO_SAVE_OK);
    assert(count_heroes() == 2);

    assert(HeroSave_Delete("Bob") == HERO_SAVE_OK);
    assert(HeroSave_Delete("Bob") == HERO_SAVE_IO_ERROR);
    assert(HeroSave_Delete("Alice") == HERO_SAVE_OK);
    assert(count_heroes() == 0);

    remove(TEST_DIRECTORY "/broken.hero");
    remove(TEST_DIRECTORY "/renamed.hero");
    remove(TEST_DIRECTORY);
    test_difficulties();
    return 0;
}

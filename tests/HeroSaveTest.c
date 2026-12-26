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

int main(void) {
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
    free(heroes);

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
    return 0;
}

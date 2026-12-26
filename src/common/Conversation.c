#include "Conversation.h"
#include <stdio.h>
#include <string.h>

// The first gossip is meant for a single class, the second one is about Cain, who is not here yet
#define FIRST_GOSSIP 3

typedef struct PersonInfo {
    const char *name;
    const char *sound_name;
    const char *intro_text; // Followed by the short name of the class, if there is a text for it
    HeroClass   favorite;   // The class that is addressed in another way
    const char *favorite_text;
    const char *favorite_sound;
    int         gossip_count;
} PersonInfo;

static const PersonInfo persons[PERSON_COUNT] = {
    [PERSON_AKARA]  = {"Akara",  "AKARA",  "AkaraIntro",      HERO_CLASS_SORCERESS,   "Sor", "SOR", 11},
    [PERSON_KASHYA] = {"Kashya", "KASHYA", "KashyaIntro",     HERO_CLASS_AMAZON,      "Ama", "AMA", 10},
    [PERSON_CHARSI] = {"Charsi", "CHARSI", "CharsiIntro",     HERO_CLASS_BARBARIAN,   "Bar", "BAR", 7 },
    [PERSON_GHEED]  = {"Gheed",  "GHEED",  "GheedIntro",      HERO_CLASS_NECROMANCER, "Nec", "NEC", 7 },
    [PERSON_WARRIV] = {"Warriv", "WARRIV", "WarrivAct1Intro", HERO_CLASS_PALADIN,     "Pal", "PAL", 9 },
};

Person Conversation_FindPerson(const char *name) {
    for (int i = 0; name != NULL && i < PERSON_COUNT; i++) {
        if (strcmp(name, persons[i].name) == 0) {
            return (Person)i;
        }
    }
    return NO_PERSON;
}

const char *Conversation_GetName(Person person) { return persons[person].name; }

SpokenLine Conversation_GetGreeting(Person person) {
    SpokenLine result = {.text = ""};
    snprintf(result.sound, sizeof(result.sound), "ESOUND_%s_GREETING_TIME_2", persons[person].sound_name);
    return result;
}

SpokenLine Conversation_GetIntroduction(Person person, HeroClass hero_class) {
    const PersonInfo *info     = &persons[person];
    const bool        favorite = info->favorite == hero_class;
    SpokenLine        result;
    snprintf(result.text, sizeof(result.text), "%s%sGossip1", info->intro_text, favorite ? info->favorite_text : "");
    snprintf(result.sound, sizeof(result.sound), "ESOUND_%s_ACT1_INTRO%s%s", info->sound_name, favorite ? "_" : "",
             favorite ? info->favorite_sound : "");
    return result;
}

SpokenLine Conversation_GetGossip(Person person, HeroClass hero_class, unsigned turn) {
    const PersonInfo *info     = &persons[person];
    const bool        favorite = info->favorite == hero_class;
    const unsigned    common   = (unsigned)(info->gossip_count - FIRST_GOSSIP + 1);
    const unsigned    choice   = turn % (common + (favorite ? 1 : 0));
    SpokenLine        result;
    if (favorite && choice == 0) {
        snprintf(result.text, sizeof(result.text), "%sGossip1", info->name);
        snprintf(result.sound, sizeof(result.sound), "ESOUND_%s_ACT1_GOSSIP_%s", info->sound_name,
                 info->favorite_sound);
        return result;
    }
    // The numbers of the sounds do not include the first text
    const unsigned number = FIRST_GOSSIP + choice - (favorite ? 1 : 0);
    snprintf(result.text, sizeof(result.text), "%sGossip%u", info->name, number);
    snprintf(result.sound, sizeof(result.sound), "ESOUND_%s_ACT1_GOSSIP_%u", info->sound_name, number - 1);
    return result;
}

bool Conversation_GetDenLine(Person person, DenQuest quest, SpokenLine *line) {
    static const char *const texts[DEN_QUEST_COUNT]  = {"Init", "AfterInit", "EarlyReturn", "Successful", NULL};
    static const char *const sounds[DEN_QUEST_COUNT] = {"INIT", "AFTER", "EARLY", "SUCCESS", NULL};
    if (texts[quest] == NULL || (quest == DEN_QUEST_UNKNOWN && person != PERSON_AKARA)) {
        return false;
    }
    const char *suffix = person == PERSON_CHARSI && quest == DEN_QUEST_GIVEN ? "Main" : "";
    snprintf(line->text, sizeof(line->text), "A1Q1%s%s%s", texts[quest], persons[person].name, suffix);
    snprintf(line->sound, sizeof(line->sound), "ESOUND_%s_ACT1_Q1_%s", persons[person].sound_name, sounds[quest]);
    return true;
}

DenQuest Conversation_AdvanceDen(Person person, DenQuest quest) {
    if (person == PERSON_AKARA && quest == DEN_QUEST_UNKNOWN) {
        return DEN_QUEST_GIVEN;
    }
    if (person == PERSON_AKARA && quest == DEN_QUEST_CLEARED) {
        return DEN_QUEST_REWARDED;
    }
    return quest;
}

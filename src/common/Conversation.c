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
    [PERSON_AKARA]  = {"Akara",        "AKARA",  "AkaraIntro",      HERO_CLASS_SORCERESS,   "Sor", "SOR", 11},
    [PERSON_KASHYA] = {"Kashya",       "KASHYA", "KashyaIntro",     HERO_CLASS_AMAZON,      "Ama", "AMA", 10},
    [PERSON_CHARSI] = {"Charsi",       "CHARSI", "CharsiIntro",     HERO_CLASS_BARBARIAN,   "Bar", "BAR", 7 },
    [PERSON_GHEED]  = {"Gheed",        "GHEED",  "GheedIntro",      HERO_CLASS_NECROMANCER, "Nec", "NEC", 7 },
    [PERSON_WARRIV] = {"Warriv",       "WARRIV", "WarrivAct1Intro", HERO_CLASS_PALADIN,     "Pal", "PAL", 9 },
    [PERSON_CAIN]   = {"Deckard Cain", "CAIN",   "",                HERO_CLASS_COUNT,       "",    "",    4 },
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
    if (person == PERSON_CAIN) {
        return (SpokenLine){"A1Q4RescuedByHeroCain", "ESOUND_CAIN_ACT1_Q4_RESCUED_HERO"};
    }
    const PersonInfo *info     = &persons[person];
    const bool        favorite = info->favorite == hero_class;
    SpokenLine        result;
    snprintf(result.text, sizeof(result.text), "%s%sGossip1", info->intro_text, favorite ? info->favorite_text : "");
    snprintf(result.sound, sizeof(result.sound), "ESOUND_%s_ACT1_INTRO%s%s", info->sound_name, favorite ? "_" : "",
             favorite ? info->favorite_sound : "");
    return result;
}

SpokenLine Conversation_GetGossip(Person person, HeroClass hero_class, unsigned turn) {
    if (person == PERSON_CAIN) {
        SpokenLine     line;
        const unsigned number = 1 + (turn % (unsigned)persons[person].gossip_count);
        snprintf(line.text, sizeof(line.text), "CainGossip%u", number);
        snprintf(line.sound, sizeof(line.sound), "ESOUND_CAIN_ACT1_GOSSIP_%u", number);
        return line;
    }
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
    if (texts[quest] == NULL || person == PERSON_CAIN || (quest == DEN_QUEST_UNKNOWN && person != PERSON_AKARA)) {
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

static const char *Conversation__GetShortName(Person person) {
    return person == PERSON_CAIN ? "Cain" : persons[person].name;
}

bool Conversation_GetCainLine(Person person, DenQuest den, CainQuest quest, SpokenLine *line) {
    const char *text  = NULL;
    const char *sound = NULL;
    switch (quest) {
    case CAIN_QUEST_UNKNOWN:
        text  = person == PERSON_AKARA && den == DEN_QUEST_REWARDED ? "Init" : NULL;
        sound = "INIT";
        break;
    case CAIN_QUEST_GIVEN:
        text  = "AfterInitScroll";
        sound = person == PERSON_GHEED ? "AFTER" : "AFTER_SCROLL";
        break;
    case CAIN_QUEST_SCROLL:
        text  = person == PERSON_AKARA ? "Instructions" : "SuccessfulScroll";
        sound = person == PERSON_AKARA ? "INSTRUCTIONS" : "SUCCESS_SCROLL";
        break;
    case CAIN_QUEST_KEY:
    case CAIN_QUEST_OPENED:
        text  = "EarlyReturn";
        sound = "EARLY";
        break;
    case CAIN_QUEST_RESCUED:
        text  = "QuestSuccessful";
        sound = "SUCCESS";
        break;
    default:
        break;
    }
    if (text == NULL || (person == PERSON_CAIN && quest != CAIN_QUEST_RESCUED)) {
        return false;
    }
    snprintf(line->text, sizeof(line->text), "A1Q4%s%s", text, Conversation__GetShortName(person));
    snprintf(line->sound, sizeof(line->sound), "ESOUND_%s_ACT1_Q4_%s", persons[person].sound_name, sound);
    return true;
}

CainQuest Conversation_AdvanceCain(Person person, CainQuest quest) {
    const bool goes_on = quest == CAIN_QUEST_UNKNOWN || quest == CAIN_QUEST_SCROLL || quest == CAIN_QUEST_RESCUED;
    return person == PERSON_AKARA && goes_on ? (CainQuest)(quest + 1) : quest;
}

bool Conversation_GetRavenLine(Person person, DenQuest den, RavenQuest quest, SpokenLine *line) {
    static const char *const texts[RAVEN_QUEST_COUNT]  = {"Init", "AfterInit", "EarlyReturn", "Successful", NULL};
    static const char *const sounds[RAVEN_QUEST_COUNT] = {"INIT", "AFTER", "EARLY", "SUCCESS", NULL};
    if (texts[quest] == NULL || person == PERSON_CAIN ||
        (quest == RAVEN_QUEST_UNKNOWN && (person != PERSON_KASHYA || den != DEN_QUEST_REWARDED))) {
        return false;
    }
    snprintf(line->text, sizeof(line->text), "A1Q2%s%s", texts[quest], persons[person].name);
    snprintf(line->sound, sizeof(line->sound), "ESOUND_%s_ACT1_Q2_%s", persons[person].sound_name, sounds[quest]);
    return true;
}

RavenQuest Conversation_AdvanceRaven(Person person, RavenQuest quest) {
    const bool goes_on = quest == RAVEN_QUEST_UNKNOWN || quest == RAVEN_QUEST_KILLED;
    return person == PERSON_KASHYA && goes_on ? (RavenQuest)(quest + 1) : quest;
}

void Conversation_GetCairnOrder(uint32_t seed, int order[CAIRN_STONES]) {
    for (int i = 0; i < CAIRN_STONES; i++) {
        order[i] = i;
    }
    for (int i = CAIRN_STONES - 1; i > 0; i--) {
        seed           = (seed * 1664525U) + 1013904223U;
        const int swap = (int)((seed >> 16) % (uint32_t)(i + 1));
        const int old  = order[i];
        order[i]       = order[swap];
        order[swap]    = old;
    }
}

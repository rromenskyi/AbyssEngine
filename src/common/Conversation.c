#include "Conversation.h"
#include <stdio.h>
#include <string.h>

typedef struct PersonInfo {
    int         act;
    const char *name;
    const char *sound_name;
    const char *intro_text;  // Followed by the short name of the class, if there is a text for it
    const char *gossip_text; // Followed by the number
    HeroClass   favorite;    // The class that is addressed in another way, and that the first gossip is meant for
    const char *favorite_text;
    const char *favorite_sound;
    int         first_gossip; // For everybody
    int         gossip_count;
} PersonInfo;

// The second gossip of the first act is about Cain, who is not there yet
static const PersonInfo persons[PERSON_COUNT] = {
    [PERSON_AKARA]  = {1, "Akara",        "AKARA",    "AkaraIntro",      "AkaraGossip",      HERO_CLASS_SORCERESS,   "Sor", "SOR", 3, 11},
    [PERSON_KASHYA] = {1, "Kashya",       "KASHYA",   "KashyaIntro",     "KashyaGossip",     HERO_CLASS_AMAZON,      "Ama", "AMA", 3, 10},
    [PERSON_CHARSI] = {1, "Charsi",       "CHARSI",   "CharsiIntro",     "CharsiGossip",     HERO_CLASS_BARBARIAN,   "Bar", "BAR", 3, 7 },
    [PERSON_GHEED]  = {1, "Gheed",        "GHEED",    "GheedIntro",      "GheedGossip",      HERO_CLASS_NECROMANCER, "Nec", "NEC", 3, 7 },
    [PERSON_WARRIV] = {1, "Warriv",       "WARRIV",   "WarrivAct1Intro", "WarrivGossip",     HERO_CLASS_PALADIN,     "Pal", "PAL", 3,
                       9                                                                                                                },
    [PERSON_CAIN]   = {1, "Deckard Cain", "CAIN",     "",                "CainGossip",       HERO_CLASS_COUNT,       "",    "",    1, 4 },
    [PERSON_WARRIV_2] = {2, "Warriv",       "WARRIV",   "WarrivAct2Intro", "WarrivAct2Gossip", HERO_CLASS_COUNT,       "",    "",    1, 5 },
    [PERSON_ATMA]     = {2, "Atma",         "ATMA",     "AtmaIntro",       "AtmaGossip",       HERO_CLASS_COUNT,       "",    "",    1, 8 },
    [PERSON_DROGNAN] = {2, "Drognan",      "DROGNAN",  "DrognanIntro",    "DrognanGossip",    HERO_CLASS_SORCERESS,   "Sor", "SOR", 2,
                       10                                                                                                               },
    [PERSON_FARA]    = {2, "Fara",         "FARA",     "FaraIntro",       "FaraGossip",       HERO_CLASS_PALADIN,     "Pal", "PAL", 2, 9 },
    [PERSON_GREIZ]   = {2, "Greiz",        "GREIZ",    "GriezIntro",      "GriezGossip",      HERO_CLASS_COUNT,       "",    "",    1, 12},
    [PERSON_ELZIX]   = {2, "Elzix",        "ELZIX",    "ElzixIntro",      "ElzixGossip",      HERO_CLASS_NECROMANCER, "Nec", "NEC", 2, 10},
    [PERSON_LYSANDER] = {2, "Lysander",     "LYSANDER", "LysanderIntro",   "LysanderGossip",   HERO_CLASS_COUNT,       "",    "",    1, 10},
    [PERSON_MESHIF]   = {2, "Meshif",       "MESHIF",   "MeshifIntro",     "MeshifGossip",     HERO_CLASS_AMAZON,      "Ama", "AMA", 2, 10},
    [PERSON_GEGLASH] = {2, "Geglash",      "GEGLASH",  "GeglashIntro",    "GeglashGossip",    HERO_CLASS_BARBARIAN,   "Bar", "BAR", 2,
                       9                                                                                                                },
    [PERSON_JERHYN]  = {2, "Jerhyn",       "JERHYN",   "JerhynIntro",     "JerhynGossip",     HERO_CLASS_COUNT,       "",    "",    1, 7 },
    [PERSON_CAIN_2]  = {2, "Deckard Cain", "CAIN",     "",                "CainAct2Gossip",   HERO_CLASS_COUNT,       "",    "",    1, 5 },
};

Person Conversation_FindPerson(const char *name, int act) {
    for (int i = 0; name != NULL && i < PERSON_COUNT; i++) {
        if (persons[i].act == act && strcmp(name, persons[i].name) == 0) {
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
    const PersonInfo *info = &persons[person];
    if (info->intro_text[0] == '\0') { // Already known from the act before
        return Conversation_GetGossip(person, hero_class, 0);
    }
    const bool favorite = info->favorite == hero_class;
    SpokenLine result;
    snprintf(result.text, sizeof(result.text), "%s%sGossip1", info->intro_text, favorite ? info->favorite_text : "");
    snprintf(result.sound, sizeof(result.sound), "ESOUND_%s_ACT%d_INTRO%s%s", info->sound_name, info->act,
             favorite ? "_" : "", favorite ? info->favorite_sound : "");
    return result;
}

SpokenLine Conversation_GetGossip(Person person, HeroClass hero_class, unsigned turn) {
    const PersonInfo *info     = &persons[person];
    const bool        favorite = info->favorite == hero_class;
    const unsigned    common   = (unsigned)(info->gossip_count - info->first_gossip + 1);
    const unsigned    choice   = turn % (common + (favorite ? 1 : 0));
    SpokenLine        result;
    if (favorite && choice == 0) {
        snprintf(result.text, sizeof(result.text), "%s1", info->gossip_text);
        snprintf(result.sound, sizeof(result.sound), "ESOUND_%s_ACT%d_GOSSIP_%s", info->sound_name, info->act,
                 info->favorite_sound);
        return result;
    }
    // The numbers of the sounds do not include the text for a single class
    const unsigned number = (unsigned)info->first_gossip + choice - (favorite ? 1 : 0);
    const unsigned sound  = number - (info->favorite == HERO_CLASS_COUNT ? 0 : 1);
    snprintf(result.text, sizeof(result.text), "%s%u", info->gossip_text, number);
    snprintf(result.sound, sizeof(result.sound), "ESOUND_%s_ACT%d_GOSSIP_%u", info->sound_name, info->act, sound);
    return result;
}

bool Conversation_GetDenLine(Person person, DenQuest quest, SpokenLine *line) {
    static const char *const texts[DEN_QUEST_COUNT]  = {"Init", "AfterInit", "EarlyReturn", "Successful", NULL};
    static const char *const sounds[DEN_QUEST_COUNT] = {"INIT", "AFTER", "EARLY", "SUCCESS", NULL};
    if (persons[person].act != 1 || texts[quest] == NULL || person == PERSON_CAIN ||
        (quest == DEN_QUEST_UNKNOWN && person != PERSON_AKARA)) {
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
    if (persons[person].act != 1 || text == NULL || (person == PERSON_CAIN && quest != CAIN_QUEST_RESCUED)) {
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
    if (persons[person].act != 1 || texts[quest] == NULL || person == PERSON_CAIN ||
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

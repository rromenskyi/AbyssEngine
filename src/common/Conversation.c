#include "Conversation.h"
#include <stddef.h>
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
    [PERSON_AKARA]  = {1, "Akara",        "AKARA",         "AkaraIntro",         "AkaraGossip",      HERO_CLASS_SORCERESS,   "Sor", "SOR", 3, 11},
    [PERSON_KASHYA] = {1, "Kashya",       "KASHYA",        "KashyaIntro",        "KashyaGossip",     HERO_CLASS_AMAZON,      "Ama", "AMA", 3, 10},
    [PERSON_CHARSI] = {1, "Charsi",       "CHARSI",        "CharsiIntro",        "CharsiGossip",     HERO_CLASS_BARBARIAN,   "Bar", "BAR", 3, 7 },
    [PERSON_GHEED]  = {1, "Gheed",        "GHEED",         "GheedIntro",         "GheedGossip",      HERO_CLASS_NECROMANCER, "Nec", "NEC", 3, 7 },
    [PERSON_WARRIV] = {1, "Warriv",       "WARRIV",        "WarrivAct1Intro",    "WarrivGossip",     HERO_CLASS_PALADIN,     "Pal", "PAL", 3,
                       9                                                                                                                        },
    [PERSON_CAIN]   = {1, "Deckard Cain", "CAIN",          "",                   "CainGossip",       HERO_CLASS_COUNT,       "",    "",    1, 4 },
    [PERSON_WARRIV_2] = {2, "Warriv",       "WARRIV",        "WarrivAct2Intro",    "WarrivAct2Gossip", HERO_CLASS_COUNT,       "",    "",    1, 5 },
    [PERSON_ATMA]     = {2, "Atma",         "ATMA",          "AtmaIntro",          "AtmaGossip",       HERO_CLASS_COUNT,       "",    "",    1, 8 },
    [PERSON_DROGNAN] = {2, "Drognan",      "DROGNAN",       "DrognanIntro",       "DrognanGossip",    HERO_CLASS_SORCERESS,   "Sor", "SOR", 2,
                       10                                                                                                                       },
    [PERSON_FARA]    = {2, "Fara",         "FARA",          "FaraIntro",          "FaraGossip",       HERO_CLASS_PALADIN,     "Pal", "PAL", 2, 9 },
    [PERSON_GREIZ]   = {2, "Greiz",        "GREIZ",         "GriezIntro",         "GriezGossip",      HERO_CLASS_COUNT,       "",    "",    1, 12},
    [PERSON_ELZIX]   = {2, "Elzix",        "ELZIX",         "ElzixIntro",         "ElzixGossip",      HERO_CLASS_NECROMANCER, "Nec", "NEC", 2, 10},
    [PERSON_LYSANDER] = {2, "Lysander",     "LYSANDER",      "LysanderIntro",      "LysanderGossip",   HERO_CLASS_COUNT,       "",    "",    1, 10},
    [PERSON_MESHIF]   = {2, "Meshif",       "MESHIF",        "MeshifIntro",        "MeshifGossip",     HERO_CLASS_AMAZON,      "Ama", "AMA", 2, 10},
    [PERSON_GEGLASH] = {2, "Geglash",      "GEGLASH",       "GeglashIntro",       "GeglashGossip",    HERO_CLASS_BARBARIAN,   "Bar", "BAR", 2,
                       9                                                                                                                        },
    [PERSON_JERHYN]  = {2, "Jerhyn",       "JERHYN",        "JerhynIntro",        "JerhynGossip",     HERO_CLASS_COUNT,       "",    "",    1, 7 },
    [PERSON_CAIN_2]  = {2, "Deckard Cain", "CAIN",          "",                   "CainAct2Gossip",   HERO_CLASS_COUNT,       "",    "",    1, 5 },
    [PERSON_HRATLI]  = {3, "Hratli",       "HRATLI",        "HratliActIntro",     "HratliGossip",     HERO_CLASS_SORCERESS,   "Sor", "SOR", 2,
                       11                                                                                                                       },
    [PERSON_ORMUS]   = {3, "Ormus",        "ORMUS",         "OrmusIntro",         "OrmusGossip",      HERO_CLASS_PALADIN,     "Pal", "PAL", 2, 11},
    [PERSON_ALKOR]   = {3, "Alkor",        "ALKOR",         "AlkorIntro",         "AlkorGossip",      HERO_CLASS_NECROMANCER, "Nec", "NEC", 2, 11},
    [PERSON_ASHEARA] = {3, "Asheara",      "ASHEARA",       "AshearaIntro",       "AshearaGossip",    HERO_CLASS_AMAZON,      "Ama", "AMA", 2,
                       9                                                                                                                        },
    [PERSON_NATALYA] = {3, "Natalya",      "NATALYA",       "NatalyaIntro",       "NatalyaGossip",    HERO_CLASS_COUNT,       "",    "",    1, 4 },
    [PERSON_MESHIF_3] = {3, "Meshif",       "MESHIF",        "MeshifAct3Intro",    "MeshifAct3Gossip", HERO_CLASS_BARBARIAN,   "Bar",
                       "BAR",                                                                                                              2, 10},
    [PERSON_CAIN_3]   = {3, "Deckard Cain", "CAIN",          "CainAct3Intro",      "CainAct3Gossip",   HERO_CLASS_COUNT,       "",    "",    1, 6 },
    [PERSON_TYRAEL]   = {4, "Tyrael",       "TYRAEL",        "TyraelActIntro",     "TyraelAct4Gossip", HERO_CLASS_COUNT,       "",    "",    1, 1 },
    [PERSON_CAIN_4]   = {4, "Deckard Cain", "CAIN",          "CainAct4Intro",      "CainAct4Gossip",   HERO_CLASS_COUNT,       "",    "",    1, 1 },
    [PERSON_HALBU]    = {4, "Halbu",        "HALBU",         "",                   "",                 HERO_CLASS_COUNT,       "",    "",    1, 0 },
    [PERSON_JAMELLA]  = {4, "Jamella",      "JAMELLA_YOUNG", "",                   "",                 HERO_CLASS_COUNT,       "",    "",    1, 0 },
    [PERSON_LARZUK]   = {5, "Larzuk",       "LARZUK",        "LarzukAct5Intro",    "LarzukGossip",     HERO_CLASS_COUNT,       "",    "",    3, 10},
    [PERSON_MALAH] = {5, "Malah",        "MALAH",         "MalahAct5Intro",     "MalahGossip",      HERO_CLASS_SORCERESS,   "Sor", "SOR", 3, 13},
    [PERSON_QUAL_KEHK] = {5, "Qual-Kehk",    "QUALKEHK",      "QualKehkAct5Intro",  "QualKehkGossip",   HERO_CLASS_PALADIN,     "Pal",
                       "PAL",                                                                                                              3, 9 },
    [PERSON_NIHLATHAK] = {5, "Nihlathak",    "NIHLATHAK",     "NihlathakAct5Intro", "NihlathakGossip",  HERO_CLASS_ASSASSIN,
                       "Ass",                                                                                                       "ASS", 3, 9 },
    [PERSON_ANYA]      = {5, "Anya",         "ANYA",          "AnyaAct5Intro",      "AnyaGossip",       HERO_CLASS_COUNT,       "",    "",    1, 10},
    [PERSON_CAIN_5]   = {5, "Deckard Cain", "CAIN",          "CainAct5Intro",      "CainAct5Gossip",   HERO_CLASS_COUNT,       "",    "",    1, 10},
    [PERSON_TYRAEL_5] = {5, "Tyrael",       "TYRAEL",        "",                   "",                 HERO_CLASS_COUNT,       "",    "",    1, 0 },
};

Person Conversation_FindPerson(const char *name, int act) {
    for (int i = 0; name != NULL && i < PERSON_COUNT; i++) {
        if (persons[i].act == act && strcmp(name, persons[i].name) == 0) {
            return (Person)i;
        }
    }
    return NO_PERSON;
}

bool Conversation_IsSilent(Person person) { return persons[person].gossip_count == 0; }

const char *Conversation_GetName(Person person) { return persons[person].name; }

SpokenLine Conversation_GetGreeting(Person person) {
    SpokenLine result = {.text = ""};
    snprintf(result.sound, sizeof(result.sound), "ESOUND_%s_GREETING_%s", persons[person].sound_name,
             Conversation_IsSilent(person) ? "1" : "TIME_2");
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
    if (Conversation_IsSilent(person)) {
        return (SpokenLine){"", ""};
    }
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
    const int      extra  = info->act == 5 ? info->first_gossip - 1 : (info->favorite == HERO_CLASS_COUNT ? 0 : 1);
    const unsigned sound  = number - (unsigned)extra;
    snprintf(result.text, sizeof(result.text), "%s%u", info->gossip_text, number);
    snprintf(result.sound, sizeof(result.sound), "ESOUND_%s_ACT%d_GOSSIP_%u", info->sound_name, info->act, sound);
    return result;
}

int Conversation_GetAct(Person person) { return persons[person].act; }

static const char *Conversation__GetShortName(Person person) {
    switch (person) {
    case PERSON_CAIN:
    case PERSON_CAIN_2:
    case PERSON_CAIN_4:
    case PERSON_CAIN_5:
        return "Cain";
    case PERSON_QUAL_KEHK:
        return "QualKehk";
    case PERSON_CAIN_3:
        return "CainAct3";
    case PERSON_MESHIF_3:
        return "MeshifAct3";
    default:
        return persons[person].name;
    }
}

bool Conversation_MakeQuestLine(Person person, int quest, const char *text, const char *sound, SpokenLine *line) {
    const PersonInfo *info = &persons[person];
    const char       *name = Conversation__GetShortName(person);
    // One text of the first quest has another name
    const char *suffix = person == PERSON_CHARSI && quest == 1 && strcmp(text, "AfterInit") == 0 ? "Main" : "";
    if (person == PERSON_CAIN && quest <= 2) {
        return false; // He was not there yet
    }
    if (person == PERSON_WARRIV_2) {
        name = "WarrivAct2";
    } else if (person == PERSON_GREIZ && quest == 4 && strcmp(text, "Successful") == 0) {
        name = "Griez"; // Spelled like this in the game files
    }
    snprintf(line->text, sizeof(line->text), "A%dQ%d%s%s%s", info->act, quest, text, name, suffix);
    // One voice has a letter too many in the game files
    const bool typo = person == PERSON_CAIN_5 && quest == 4 && strcmp(sound, "SUCCESS") == 0;
    snprintf(line->sound, sizeof(line->sound), "ESOUND_%s_ACT%d_Q%d_%s%s", info->sound_name, info->act, quest, sound,
             typo ? "L" : "");
    return true;
}

bool Conversation_GetCainLine(Person person, bool offered, CainQuest quest, SpokenLine *line) {
    const char *text  = NULL;
    const char *sound = NULL;
    switch (quest) {
    case CAIN_QUEST_UNKNOWN:
        text  = person == PERSON_AKARA && offered ? "Init" : NULL;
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

bool Conversation_GetBirdLine(Person person, BirdQuest quest, SpokenLine *line) {
    // The numbers of the texts and the sounds follow no rule
    static const struct {
        BirdQuest   quest;
        Person      person;
        const char *text;
        const char *sound;
    } lines[] = {
        {BIRD_QUEST_FIGURINE,  PERSON_CAIN_3,   "Init1",      "EARLY"         },
        {BIRD_QUEST_FIGURINE,  PERSON_ASHEARA,  "Init1",      "EARLY"         },
        {BIRD_QUEST_SHOWN,     PERSON_MESHIF_3, "Init2",      "EARLY"         },
        {BIRD_QUEST_SHOWN,     PERSON_NATALYA,  "Init2",      "EARLY"         },
        {BIRD_QUEST_BIRD,      PERSON_CAIN_3,   "Init3",      "AFTER"         },
        {BIRD_QUEST_BIRD,      PERSON_ASHEARA,  "Init3",      "AFTER"         },
        {BIRD_QUEST_BIRD,      PERSON_HRATLI,   "Init3",      "EARLY"         },
        {BIRD_QUEST_EXPLAINED, PERSON_ALKOR,    "AfterInit",  "SUCCESS"       },
        {BIRD_QUEST_EXPLAINED, PERSON_HRATLI,   "Init3",      "EARLY"         },
        {BIRD_QUEST_GIVEN,     PERSON_ALKOR,    "Successful", "SUCCESS_REWARD"},
        {BIRD_QUEST_GIVEN,     PERSON_HRATLI,   "AfterInit",  "AFTER"         },
        {BIRD_QUEST_GIVEN,     PERSON_NATALYA,  "AfterInit",  "SUCCESS"       },
        {BIRD_QUEST_GIVEN,     PERSON_ORMUS,    "AfterInit",  "AFTER"         },
        {BIRD_QUEST_REWARDED,  PERSON_CAIN_3,   "Successful", "SUCCESS"       },
        {BIRD_QUEST_REWARDED,  PERSON_MESHIF_3, "Successful", "AFTER"         },
        {BIRD_QUEST_REWARDED,  PERSON_NATALYA,  "Successful", "AFTER"         },
        {BIRD_QUEST_REWARDED,  PERSON_ORMUS,    "Successful", "EARLY"         },
    };
    for (size_t i = 0; i < sizeof(lines) / sizeof(lines[0]); i++) {
        if (lines[i].quest == quest && lines[i].person == person) {
            return Conversation_MakeQuestLine(person, 4, lines[i].text, lines[i].sound, line);
        }
    }
    return false;
}

BirdQuest Conversation_AdvanceBird(Person person, BirdQuest quest) {
    static const Person next[BIRD_QUEST_COUNT] = {
        [BIRD_QUEST_UNKNOWN] = NO_PERSON,  [BIRD_QUEST_FIGURINE] = PERSON_CAIN_3, [BIRD_QUEST_SHOWN] = PERSON_MESHIF_3,
        [BIRD_QUEST_BIRD] = PERSON_CAIN_3, [BIRD_QUEST_EXPLAINED] = PERSON_ALKOR, [BIRD_QUEST_GIVEN] = PERSON_ALKOR,
        [BIRD_QUEST_REWARDED] = NO_PERSON};
    return person != NO_PERSON && next[quest] == person ? (BirdQuest)(quest + 1) : quest;
}

CainQuest Conversation_AdvanceCain(Person person, CainQuest quest) {
    const bool goes_on = quest == CAIN_QUEST_UNKNOWN || quest == CAIN_QUEST_SCROLL || quest == CAIN_QUEST_RESCUED;
    return person == PERSON_AKARA && goes_on ? (CainQuest)(quest + 1) : quest;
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

bool Conversation_GetIceLine(Person person, bool offered, IceQuest quest, SpokenLine *line) {
    static const char *const texts[ICE_QUEST_COUNT]  = {"EarlyReturn", "AfterInit",  "FoundAnya", "FoundAnya",
                                                        "Successful",  "Successful", "Successful"};
    static const char *const sounds[ICE_QUEST_COUNT] = {"EARLY",   "AFTER",   "FOUND",  "FOUND",
                                                        "SUCCESS", "SUCCESS", "SUCCESS"};
    if (person == NO_PERSON || persons[person].act != 5 || Conversation_IsSilent(person)) {
        return false;
    }
    if (quest == ICE_QUEST_UNKNOWN) {
        return offered && person == PERSON_MALAH && Conversation_MakeQuestLine(person, 3, "Init", "INIT", line);
    }
    return Conversation_MakeQuestLine(person, 3, texts[quest], sounds[quest], line);
}

IceQuest Conversation_AdvanceIce(Person person, bool offered, IceQuest quest) {
    if (person == PERSON_MALAH && quest == ICE_QUEST_UNKNOWN && offered) {
        return ICE_QUEST_GIVEN;
    }
    if (person == PERSON_MALAH && (quest == ICE_QUEST_FOUND || quest == ICE_QUEST_FREE)) {
        return (IceQuest)(quest + 1);
    }
    return person == PERSON_ANYA && quest == ICE_QUEST_THANKED ? ICE_QUEST_REWARDED : quest;
}

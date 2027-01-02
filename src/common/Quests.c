#include "Quests.h"
#include <stdio.h>

#define FIRST_TOMB 66
#define TOMB_COUNT 7

static const QuestInfo quests[QUEST_COUNT] = {
    [QUEST_DEN] =
        {1, 1, PERSON_AKARA,     NO_PERSON, PERSON_AKARA,     0,   8,   NO_QUEST,      {NULL, "qstsa1q11", "qstsa1q12", "qstsa1q15"}  },
    [QUEST_RAVEN] = {1,
                     2,    PERSON_KASHYA,
                     NO_PERSON,                         PERSON_KASHYA,
                     0,                                                        17,
                     QUEST_DEN,                                                                    {NULL, "qstsa1q21", "qstsa1q22", "qstsa1q23"}  },
    [QUEST_CAIN]  = {1, 4, PERSON_AKARA,     NO_PERSON, PERSON_AKARA,     0,   0,   QUEST_DEN,     {NULL}                                         },
    // A book in the wilderness tells about it, and the treasure is the reward
    [QUEST_TOWER] = {1, 5, NO_PERSON,        NO_PERSON, NO_PERSON,        0,   20,  NO_QUEST,      {NULL, "qstsa1q51", "qstsa1q51a", NULL}        },
    [QUEST_TOOLS] =
        {1, 3, PERSON_CHARSI,    NO_PERSON, NO_PERSON,        0,   28,  QUEST_DEN,     {NULL, "qstsa1q31", "qstsa1q32", "qstsa1q32b"} },
    [QUEST_ANDARIEL] =
        {1, 6, PERSON_CAIN,      NO_PERSON, PERSON_WARRIV,    0,   37,  QUEST_CAIN,    {NULL, "qstsa1q61", "qstsa1q62", "qstsa1q63"}  },
    [QUEST_RADAMENT] =
        {2, 1, PERSON_ATMA,      NO_PERSON, PERSON_ATMA,      0,   49,  NO_QUEST,      {NULL, "qstsa2q11", "qstsa2q12", "qstsa2q13"}  },
    [QUEST_STAFF] = {2, 2, NO_PERSON,        NO_PERSON, NO_PERSON,        0,   0,   NO_QUEST,      {NULL}                                         },
    // The sun goes out when somebody comes to the Lost City
    [QUEST_SUN] = {2,
                     3,    NO_PERSON,
                     PERSON_DROGNAN,                    PERSON_DROGNAN,
                     44,                                                       61,
                     NO_QUEST,                                                                     {NULL, "qstsa2q31a", "qstsa2q32", "qstsa2q33"} },
    [QUEST_ARCANE] =
        {2, 4, PERSON_DROGNAN,   NO_PERSON, NO_PERSON,        0,   74,  QUEST_SUN,     {NULL, "qstsa2q41", "qstsa2q42", NULL}         },
    [QUEST_SUMMONER] =
        {2, 5, NO_PERSON,        NO_PERSON, PERSON_DROGNAN,   74,  0,   NO_QUEST,      {NULL, "qstsa2q52", "qstsa2q52", "qstsa2q53"}  },
    [QUEST_TOMBS] = {2,
                     6,    PERSON_JERHYN,
                     NO_PERSON,                         PERSON_JERHYN,
                     0,                                                        73,
                     QUEST_SUMMONER,                                                               {NULL, "qstsa2q61", "qstsa2q62", "qstsa2q64"}  },
    [QUEST_TOME] =
        {3, 1, PERSON_ALKOR,     NO_PERSON, PERSON_ALKOR,     0,   94,  NO_QUEST,      {NULL, "qstsa3q11", "qstsa3q11", "qstsa3q12"}  },
    [QUEST_KHALIM] = {3, 2, NO_PERSON,        NO_PERSON, NO_PERSON,        0,   0,   NO_QUEST,      {NULL}                                         },
    [QUEST_GIDBINN] =
        {3, 3, PERSON_HRATLI,    NO_PERSON, PERSON_ORMUS,     0,   78,  NO_QUEST,      {NULL, "qstsa3q31", "qstsa3q32", "qstsa3q33"}  },
    [QUEST_BIRD] = {3, 4, NO_PERSON,        NO_PERSON, NO_PERSON,        0,   0,   NO_QUEST,      {NULL}                                         },
    [QUEST_COUNCIL] =
        {3, 5, PERSON_ORMUS,     NO_PERSON, PERSON_CAIN_3,    0,   83,  NO_QUEST,      {NULL, "qstsa3q51", "qstsa3q52", "qstsa3q53"}  },
    [QUEST_GUARDIAN] =
        {3, 6, PERSON_ORMUS,     NO_PERSON, NO_PERSON,        0,   102, QUEST_COUNCIL, {NULL, "qstsa3q62", "qstsa3q63", NULL}         },
    [QUEST_IZUAL] = {4,
                     1,    PERSON_TYRAEL,
                     NO_PERSON,                         PERSON_TYRAEL,
                     0,                                                        105,
                     NO_QUEST,                                                                     {NULL, "qstsa4q11", "qstsa4q12", "qstsa4q13"}  },
    [QUEST_DIABLO] =
        {4, 2, PERSON_TYRAEL,    NO_PERSON, PERSON_TYRAEL,    0,   108, NO_QUEST,      {NULL, "qstsa4q21", "qstsa4q22", NULL}         },
    [QUEST_FORGE] =
        {4, 3, PERSON_CAIN_4,    NO_PERSON, NO_PERSON,        0,   107, NO_QUEST,      {NULL, "qstsa4q31", "qstsa4q32", NULL}         },
    [QUEST_SIEGE]  = {5,
                     1,    PERSON_LARZUK,
                     NO_PERSON,                         NO_PERSON,
                     0,                                                        110,
                     NO_QUEST,                                                                     {NULL, "Kill Shenk the Overseer outside of Harrogath.",
                       "Kill Shenk the Overseer outside of Harrogath.", "Return to Larzuk for a reward."}           },
    [QUEST_RESCUE] = {5,
                     2,    PERSON_QUAL_KEHK,
                     NO_PERSON,                         PERSON_QUAL_KEHK,
                     0,                                                        111,
                     NO_QUEST,                                                                     {NULL, "qstsa5q21", "qstsa5q21a", "qstsa5q23"} },
    [QUEST_ICE]    = {5, 3, PERSON_MALAH,     NO_PERSON, NO_PERSON,        0,   0,   NO_QUEST,      {NULL}                                         },
    [QUEST_BETRAYAL] =
        {5, 4, PERSON_ANYA,      NO_PERSON, NO_PERSON,        0,   121, NO_QUEST,      {NULL, "qstsa5q41", "qstsa5q42a", "qstsa5q43a"}},
    [QUEST_ANCIENTS] =
        {5, 5, PERSON_QUAL_KEHK, NO_PERSON, NO_PERSON,        0,   120, NO_QUEST,      {NULL, "qstsa5q51", "qstsa5q53", NULL}         },
    // The Ancients tell about it, and the keep begins behind them
    [QUEST_BAAL] =
        {5, 6, NO_PERSON,        NO_PERSON, NO_PERSON,        128, 131, NO_QUEST,      {NULL, "qstsa5q61a", "qstsa5q62a", NULL}       },
};

const QuestInfo *Quests_GetInfo(QuestId quest) { return &quests[quest]; }

int Quests_Find(int act, int number) {
    for (int i = 0; i < QUEST_COUNT; i++) {
        if (quests[i].act == act && quests[i].number == number) {
            return i;
        }
    }
    return NO_QUEST;
}

static bool Quests__IsRewarded(int quest, const int stages[QUEST_COUNT]) {
    if (quest == NO_QUEST) {
        return true;
    }
    return stages[quest] >= (quest == QUEST_CAIN ? (int)CAIN_QUEST_REWARDED : (int)QUEST_STAGE_REWARDED);
}

bool Quests_HasStages(QuestId quest) {
    return quest != QUEST_CAIN && quest != QUEST_STAFF && quest != QUEST_KHALIM && quest != QUEST_BIRD &&
           quest != QUEST_ICE;
}

bool Quests_IsOffered(QuestId quest, const int stages[QUEST_COUNT]) {
    return stages[quest] == QUEST_STAGE_UNKNOWN && Quests__IsRewarded(quests[quest].required, stages);
}

// In the fourth act there are fewer texts, and some have other names
static bool Quests__GetLastLine(QuestId quest, Person person, const int stages[QUEST_COUNT], const char *text,
                                const char *sound, SpokenLine *line) {
    const int  stage     = stages[quest];
    const bool has_stone = stages[QUEST_GUARDIAN] >= QUEST_STAGE_DONE;
    if (Conversation_IsSilent(person)) {
        return false;
    }
    if (quest == QUEST_DIABLO && stage == QUEST_STAGE_ENTERED) {
        text  = "AfterInit";
        sound = "AFTER";
    } else if (quest == QUEST_DIABLO && stage == QUEST_STAGE_DONE) {
        text  = "ExpansionSuccess";
        sound = "SUCCESSEXP";
    } else if (quest == QUEST_FORGE) {
        const bool done = stage == QUEST_STAGE_DONE;
        if (person != PERSON_CAIN_4 || (stage != QUEST_STAGE_UNKNOWN && !done)) {
            return false;
        }
        text  = done ? "Successful" : (has_stone ? "InitHasStone" : "InitNoStone");
        sound = done ? "SUCCESS" : (has_stone ? "INIT_HAS_STONE" : "INIT_NO_STONE");
    }
    return Conversation_MakeQuestLine(person, quests[quest].number, text, sound, line);
}

bool Quests_GetLine(QuestId quest, Person person, const int stages[QUEST_COUNT], SpokenLine *line) {
    static const char *const texts[QUEST_STAGE_COUNT]  = {"Init", "AfterInit", "EarlyReturn", "Successful", NULL};
    static const char *const sounds[QUEST_STAGE_COUNT] = {"INIT", "AFTER", "EARLY", "SUCCESS", NULL};
    const QuestInfo         *info                      = &quests[quest];
    const int                stage                     = stages[quest];
    if (!Quests_HasStages(quest) || person == NO_PERSON || Conversation_GetAct(person) != info->act ||
        stage >= QUEST_STAGE_COUNT || texts[stage] == NULL ||
        (stage == QUEST_STAGE_UNKNOWN && (person != info->giver || !Quests_IsOffered(quest, stages)))) {
        return false;
    }
    if (info->act == 4) {
        return Quests__GetLastLine(quest, person, stages, texts[stage], sounds[stage], line);
    }
    return Conversation_MakeQuestLine(person, info->number, texts[stage], sounds[stage], line);
}

QuestStage Quests_Advance(QuestId quest, Person person, const int stages[QUEST_COUNT]) {
    const QuestInfo *info  = &quests[quest];
    const QuestStage stage = (QuestStage)stages[quest];
    if (person == info->giver && person != NO_PERSON && Quests_IsOffered(quest, stages)) {
        return QUEST_STAGE_GIVEN;
    }
    if (stage == QUEST_STAGE_GIVEN && person == info->adviser && person != NO_PERSON) {
        return QUEST_STAGE_ENTERED;
    }
    return stage == QUEST_STAGE_DONE && person == info->rewarder && person != NO_PERSON ? QUEST_STAGE_REWARDED : stage;
}

QuestStage Quests_Enter(QuestId quest, int level, const int stages[QUEST_COUNT]) {
    const QuestInfo *info  = &quests[quest];
    QuestStage       stage = (QuestStage)stages[quest];
    if (!Quests_HasStages(quest) || level == 0) {
        return stage;
    }
    if (stage == QUEST_STAGE_UNKNOWN && level == info->begin && Quests_IsOffered(quest, stages)) {
        stage = QUEST_STAGE_GIVEN;
    }
    return stage == QUEST_STAGE_GIVEN && level == info->level ? QUEST_STAGE_ENTERED : stage;
}

bool Quests_GetStaffLine(Person person, int parts, SpokenLine *line) {
    const char *text  = NULL;
    const char *sound = NULL;
    if (person != PERSON_CAIN_2 || parts == 0) {
        return false;
    }
    if ((parts & STAFF_QUEST_SCROLL) != 0 && (parts & STAFF_QUEST_READ) == 0) {
        text  = "EarlyReturnScroll";
        sound = "EARLY_SCROLL";
    } else if ((parts & STAFF_QUEST_WHOLE) == STAFF_QUEST_WHOLE) {
        text  = "SuccessfulStaff";
        sound = "SUCCESS";
    } else if ((parts & STAFF_QUEST_AMULET) != 0) {
        text  = "EarlyReturnCap";
        sound = "EARLY_CAP";
    } else if ((parts & STAFF_QUEST_SHAFT) != 0) {
        text  = "EarlyReturnStave";
        sound = "EARLY_STAVE";
    } else if ((parts & STAFF_QUEST_CUBE) != 0) {
        text  = "EarlyReturnCube";
        sound = "EARLY_CUBE";
    } else {
        text  = "EarlyReturnScroll";
        sound = "EARLY_SCROLL";
    }
    return Conversation_MakeQuestLine(person, 2, text, sound, line);
}

int Quests_AdvanceStaff(Person person, int parts) {
    return person == PERSON_CAIN_2 && (parts & STAFF_QUEST_SCROLL) != 0 ? parts | STAFF_QUEST_READ : parts;
}

const char *Quests_GetStaffText(int parts) {
    if (parts == 0) {
        return NULL;
    }
    if ((parts & STAFF_QUEST_PLACED) != 0) {
        return "qstsComplete";
    }
    if ((parts & STAFF_QUEST_WHOLE) == STAFF_QUEST_WHOLE) {
        return "qstsa2q24";
    }
    if ((parts & STAFF_QUEST_READ) != 0) {
        return "qstsa2q22";
    }
    return (parts & STAFF_QUEST_SCROLL) != 0 ? "qstsa2q21" : "qstsa2q25";
}

bool Quests_GetKhalimLine(Person person, int parts, SpokenLine *line) {
    static const struct {
        int         part;
        const char *text;
        const char *sound;
    } lines[] = {
        {KHALIM_QUEST_FLAIL, "EarlyReturnFlail", "EARLYFLAIL"},
        {KHALIM_QUEST_HEART, "EarlyReturnHeart", "EARLYHEART"},
        {KHALIM_QUEST_BRAIN, "EarlyReturnBrain", "EARLYBRAIN"},
        {KHALIM_QUEST_EYE,   "EarlyReturnEye",   "EARLYEYE"  },
    };
    const char *text  = "Init";
    const char *sound = "INIT";
    if (person != PERSON_CAIN_3 || (parts & KHALIM_QUEST_SMASHED) != 0) {
        return false;
    }
    if ((parts & KHALIM_QUEST_WHOLE) == KHALIM_QUEST_WHOLE) {
        text  = "Successful";
        sound = "SUCCESSFUL";
    } else if ((parts & KHALIM_QUEST_TOLD) != 0) { // The last one on the way north that was found
        bool found = false;
        for (size_t i = 0; i < sizeof(lines) / sizeof(lines[0]) && !found; i++) {
            found = (parts & lines[i].part) != 0;
            text  = found ? lines[i].text : text;
            sound = found ? lines[i].sound : sound;
        }
    }
    // He speaks about it under his own name, unlike about everything else
    snprintf(line->text, sizeof(line->text), "A3Q2%sCain", text);
    snprintf(line->sound, sizeof(line->sound), "ESOUND_CAIN_ACT3_Q2_%s", sound);
    return true;
}

int Quests_AdvanceKhalim(Person person, int parts) {
    return person == PERSON_CAIN_3 ? parts | KHALIM_QUEST_TOLD : parts;
}

const char *Quests_GetKhalimText(int parts) {
    if (parts == 0) {
        return NULL;
    }
    if ((parts & KHALIM_QUEST_SMASHED) != 0) {
        return "qstsComplete";
    }
    if ((parts & KHALIM_QUEST_WHOLE) == KHALIM_QUEST_WHOLE) {
        return "qstsa3q26";
    }
    if ((parts & KHALIM_QUEST_TOLD) == 0) {
        return "qstsa3q21a";
    }
    if ((parts & KHALIM_QUEST_EYE) == 0) {
        return "qstsa3q21";
    }
    if ((parts & KHALIM_QUEST_BRAIN) == 0) {
        return "qstsa3q22";
    }
    return (parts & KHALIM_QUEST_HEART) == 0 ? "qstsa3q24" : "qstsa3q23";
}

const char *Quests_GetBirdText(BirdQuest quest) {
    static const char *const texts[BIRD_QUEST_COUNT] = {
        [BIRD_QUEST_FIGURINE] = "qstsa3q41",  [BIRD_QUEST_SHOWN] = "qstsa3q42", [BIRD_QUEST_BIRD] = "qstsa3q43",
        [BIRD_QUEST_EXPLAINED] = "qstsa3q44", [BIRD_QUEST_GIVEN] = "qstsa3q45", [BIRD_QUEST_REWARDED] = "qstsComplete"};
    return texts[quest];
}

int Quests_GetTrueTomb(uint32_t seed) {
    seed ^= seed >> 16;
    seed *= 0x45D9F3BU;
    seed ^= seed >> 16;
    return FIRST_TOMB + (int)(seed % TOMB_COUNT);
}

bool Quests_IsFinished(QuestId quest, int stage) {
    if (quest == QUEST_CAIN) {
        return stage >= CAIN_QUEST_REWARDED;
    }
    if (quest == QUEST_STAFF) {
        return (stage & STAFF_QUEST_PLACED) != 0;
    }
    if (quest == QUEST_KHALIM) {
        return (stage & KHALIM_QUEST_SMASHED) != 0;
    }
    if (quest == QUEST_BIRD) {
        return stage >= BIRD_QUEST_REWARDED;
    }
    if (quest == QUEST_ICE) {
        return stage >= ICE_QUEST_REWARDED;
    }
    // Without a text about the reward there is none to wait for
    return stage >= QUEST_STAGE_REWARDED || (stage == QUEST_STAGE_DONE && quests[quest].texts[stage] == NULL);
}

const char *Quests_GetIceText(IceQuest quest) {
    static const char *const texts[ICE_QUEST_COUNT] = {
        [ICE_QUEST_GIVEN] = "qstsa5q31", [ICE_QUEST_FOUND] = "qstsa5q32",   [ICE_QUEST_POTION] = "qstsa5q33",
        [ICE_QUEST_FREE] = "qstsa5q34",  [ICE_QUEST_THANKED] = "qstsa5q35", [ICE_QUEST_REWARDED] = "qstsComplete"};
    return texts[quest];
}

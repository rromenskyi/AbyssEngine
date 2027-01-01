#include "Quests.h"
#include <stdio.h>

static const QuestInfo quests[QUEST_COUNT] = {
    [QUEST_DEN]   = {1, 1, PERSON_AKARA,  PERSON_AKARA,  8,  NO_QUEST,   {NULL, "qstsa1q11", "qstsa1q12", "qstsa1q15"} },
    [QUEST_RAVEN] = {1, 2, PERSON_KASHYA, PERSON_KASHYA, 17, QUEST_DEN,  {NULL, "qstsa1q21", "qstsa1q22", "qstsa1q23"} },
    [QUEST_CAIN]  = {1, 4, PERSON_AKARA,  PERSON_AKARA,  0,  QUEST_DEN,  {NULL}                                        },
    // A book in the wilderness tells about it, and the treasure is the reward
    [QUEST_TOWER] = {1, 5, NO_PERSON,     NO_PERSON,     20, NO_QUEST,   {NULL, "qstsa1q51", "qstsa1q51a", NULL}       },
    [QUEST_TOOLS] = {1, 3, PERSON_CHARSI, NO_PERSON,     28, QUEST_DEN,  {NULL, "qstsa1q31", "qstsa1q32", "qstsa1q32b"}},
    [QUEST_ANDARIEL] =
        {1, 6, PERSON_CAIN,   PERSON_WARRIV, 37, QUEST_CAIN, {NULL, "qstsa1q61", "qstsa1q62", "qstsa1q63"} },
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

bool Quests_IsOffered(QuestId quest, const int stages[QUEST_COUNT]) {
    return stages[quest] == QUEST_STAGE_UNKNOWN && Quests__IsRewarded(quests[quest].required, stages);
}

bool Quests_GetLine(QuestId quest, Person person, const int stages[QUEST_COUNT], SpokenLine *line) {
    static const char *const texts[QUEST_STAGE_COUNT]  = {"Init", "AfterInit", "EarlyReturn", "Successful", NULL};
    static const char *const sounds[QUEST_STAGE_COUNT] = {"INIT", "AFTER", "EARLY", "SUCCESS", NULL};
    const QuestInfo         *info                      = &quests[quest];
    const int                stage                     = stages[quest];
    if (quest == QUEST_CAIN || person == NO_PERSON || Conversation_GetAct(person) != info->act ||
        stage >= QUEST_STAGE_COUNT || texts[stage] == NULL ||
        (stage == QUEST_STAGE_UNKNOWN && (person != info->giver || !Quests_IsOffered(quest, stages)))) {
        return false;
    }
    return Conversation_MakeQuestLine(person, info->number, texts[stage], sounds[stage], line);
}

QuestStage Quests_Advance(QuestId quest, Person person, const int stages[QUEST_COUNT]) {
    const QuestInfo *info  = &quests[quest];
    const QuestStage stage = (QuestStage)stages[quest];
    if (person == info->giver && person != NO_PERSON && Quests_IsOffered(quest, stages)) {
        return QUEST_STAGE_GIVEN;
    }
    return stage == QUEST_STAGE_DONE && person == info->rewarder && person != NO_PERSON ? QUEST_STAGE_REWARDED : stage;
}

bool Quests_IsFinished(QuestId quest, int stage) {
    if (quest == QUEST_CAIN) {
        return stage >= CAIN_QUEST_REWARDED;
    }
    // Without a text about the reward there is none to wait for
    return stage >= QUEST_STAGE_REWARDED || (stage == QUEST_STAGE_DONE && quests[quest].texts[stage] == NULL);
}

#ifndef ABYSS_QUESTS_H
#define ABYSS_QUESTS_H

#include "Conversation.h"
#include <stdbool.h>
#include <stddef.h>

#define QUESTS_PER_ACT 6
#define NO_QUEST       (-1)

typedef struct QuestInfo {
    int         act;
    int         number;   // Of the act, starts at 1. The texts and voices of the game files are named after both
    Person      giver;    // NO_PERSON if a thing tells about it
    Person      rewarder; // NO_PERSON if it needs no reward
    int         level;    // Id of the level where it happens, or zero
    int         required; // The quest that has to be rewarded first, or NO_QUEST
    const char *texts[QUEST_STAGE_COUNT]; // What the list of quests says, NULL without a text of its own
} QuestInfo;

const QuestInfo *Quests_GetInfo(QuestId quest);
int              Quests_Find(int act, int number); // Returns NO_QUEST if there is no such one yet

// Whether somebody can give the quest now. The stages are those of all quests.
bool Quests_IsOffered(QuestId quest, const int stages[QUEST_COUNT]);

// What somebody says about a quest. Returns false if there is nothing to say.
bool Quests_GetLine(QuestId quest, Person person, const int stages[QUEST_COUNT], SpokenLine *line);

// The stage after that was said
QuestStage Quests_Advance(QuestId quest, Person person, const int stages[QUEST_COUNT]);

// Whether nothing is left to do for it
bool Quests_IsFinished(QuestId quest, int stage);

#endif // ABYSS_QUESTS_H

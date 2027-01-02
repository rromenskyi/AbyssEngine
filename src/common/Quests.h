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
    Person      giver;    // NO_PERSON if a thing or a place tells about it
    Person      adviser;  // Who knows where to go, or NO_PERSON
    Person      rewarder; // NO_PERSON if it needs no reward
    int         begin;    // Id of the level that gives the quest to those who enter, or zero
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

// The stage after somebody enters a level
QuestStage Quests_Enter(QuestId quest, int level, const int stages[QUEST_COUNT]);

// The Horadric Staff has no giver. Returns false if Cain has nothing to say about what the hero has found.
bool        Quests_GetStaffLine(Person person, int parts, SpokenLine *line);
int         Quests_AdvanceStaff(Person person, int parts); // After that was said
const char *Quests_GetStaffText(int parts);                // For the list of quests, NULL before anything was found

// The same for what is left of Khalim
bool        Quests_GetKhalimLine(Person person, int parts, SpokenLine *line);
int         Quests_AdvanceKhalim(Person person, int parts);
const char *Quests_GetKhalimText(int parts);
const char *Quests_GetBirdText(BirdQuest quest); // For the list of quests, NULL before anything was found
const char *Quests_GetIceText(IceQuest quest);

bool Quests_HasStages(QuestId quest); // Whether it goes the usual way, without stages of its own

// The level with the real tomb of Tal Rasha, one of seven. It is another one for each seed.
int Quests_GetTrueTomb(uint32_t seed);

// Whether nothing is left to do for it
bool Quests_IsFinished(QuestId quest, int stage);

#endif // ABYSS_QUESTS_H

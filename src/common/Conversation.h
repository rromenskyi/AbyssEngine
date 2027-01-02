#ifndef ABYSS_CONVERSATION_H
#define ABYSS_CONVERSATION_H

#include "HeroSave.h"
#include <stdint.h>

// Those who have something to say
typedef enum Person {
    PERSON_AKARA,
    PERSON_KASHYA,
    PERSON_CHARSI,
    PERSON_GHEED,
    PERSON_WARRIV,
    PERSON_CAIN,     // After he was rescued
    PERSON_WARRIV_2, // Those of the second act
    PERSON_ATMA,
    PERSON_DROGNAN,
    PERSON_FARA,
    PERSON_GREIZ,
    PERSON_ELZIX,
    PERSON_LYSANDER,
    PERSON_MESHIF,
    PERSON_GEGLASH,
    PERSON_JERHYN,
    PERSON_CAIN_2,
    PERSON_HRATLI, // Those of the third act
    PERSON_ORMUS,
    PERSON_ALKOR,
    PERSON_ASHEARA,
    PERSON_NATALYA,
    PERSON_MESHIF_3,
    PERSON_CAIN_3,
    PERSON_TYRAEL, // Those of the fourth act
    PERSON_CAIN_4,
    PERSON_HALBU,
    PERSON_JAMELLA,
    PERSON_LARZUK, // Those of the fifth act
    PERSON_MALAH,
    PERSON_QUAL_KEHK,
    PERSON_NIHLATHAK,
    PERSON_ANYA,
    PERSON_CAIN_5,
    PERSON_TYRAEL_5,
    PERSON_COUNT,
    NO_PERSON
} Person;

// Something that is said: the names of its text and of its sound in the game files
typedef struct SpokenLine {
    char text[48];
    char sound[48];
} SpokenLine;

Person      Conversation_FindPerson(const char *name, int act); // Returns NO_PERSON for everybody else
const char *Conversation_GetName(Person person);
SpokenLine  Conversation_GetGreeting(Person person); // Has no text
SpokenLine  Conversation_GetIntroduction(Person person, HeroClass hero_class);
SpokenLine  Conversation_GetGossip(Person person, HeroClass hero_class, unsigned turn); // Starts over at the end

bool Conversation_IsSilent(Person person); // Only trades
int  Conversation_GetAct(Person person);   // Where somebody lives

// What somebody says about a quest of the own act, with the names that the game files have for its stage. Returns false
// if there is no such text.
bool Conversation_MakeQuestLine(Person person, int quest, const char *text, const char *sound, SpokenLine *line);

// What somebody says about the search for Cain, which begins after the Den of Evil. Returns false if there is nothing
// to say.
bool Conversation_GetCainLine(Person person, bool offered, CainQuest quest, SpokenLine *line);
// What somebody says about the Golden Bird. Returns false if there is nothing to say.
bool      Conversation_GetBirdLine(Person person, BirdQuest quest, SpokenLine *line);
BirdQuest Conversation_AdvanceBird(Person person, BirdQuest quest);

// The same for Anya below the ice. She only waits for help once Shenk is dead.
bool     Conversation_GetIceLine(Person person, bool offered, IceQuest quest, SpokenLine *line);
IceQuest Conversation_AdvanceIce(Person person, bool offered, IceQuest quest);

CainQuest Conversation_AdvanceCain(Person person, CainQuest quest); // The state of the quest after that was said

#define CAIRN_STONES 5

// The order in which the Cairn Stones have to be touched, by the seed of the hero
void Conversation_GetCairnOrder(uint32_t seed, int order[CAIRN_STONES]);

#endif // ABYSS_CONVERSATION_H

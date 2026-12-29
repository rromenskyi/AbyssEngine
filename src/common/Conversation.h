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

// What somebody says about the Den of Evil. Returns false if there is nothing to say.
bool     Conversation_GetDenLine(Person person, DenQuest quest, SpokenLine *line);
DenQuest Conversation_AdvanceDen(Person person, DenQuest quest); // The state of the quest after that was said

// The same for the search for Cain, which begins after the Den of Evil
bool      Conversation_GetCainLine(Person person, DenQuest den, CainQuest quest, SpokenLine *line);
CainQuest Conversation_AdvanceCain(Person person, CainQuest quest);

// The same for Blood Raven. Kashya asks for help after the Den of Evil
bool       Conversation_GetRavenLine(Person person, DenQuest den, RavenQuest quest, SpokenLine *line);
RavenQuest Conversation_AdvanceRaven(Person person, RavenQuest quest);

#define CAIRN_STONES 5

// The order in which the Cairn Stones have to be touched, by the seed of the hero
void Conversation_GetCairnOrder(uint32_t seed, int order[CAIRN_STONES]);

#endif // ABYSS_CONVERSATION_H

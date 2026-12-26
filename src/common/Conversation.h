#ifndef ABYSS_CONVERSATION_H
#define ABYSS_CONVERSATION_H

#include "HeroSave.h"

// Those who have something to say
typedef enum Person {
    PERSON_AKARA,
    PERSON_KASHYA,
    PERSON_CHARSI,
    PERSON_GHEED,
    PERSON_WARRIV,
    PERSON_COUNT,
    NO_PERSON
} Person;

// Something that is said: the names of its text and of its sound in the game files
typedef struct SpokenLine {
    char text[48];
    char sound[48];
} SpokenLine;

Person      Conversation_FindPerson(const char *name); // Returns NO_PERSON for everybody else
const char *Conversation_GetName(Person person);
SpokenLine  Conversation_GetGreeting(Person person); // Has no text
SpokenLine  Conversation_GetIntroduction(Person person, HeroClass hero_class);
SpokenLine  Conversation_GetGossip(Person person, HeroClass hero_class, unsigned turn); // Starts over at the end

// What somebody says about the Den of Evil. Returns false if there is nothing to say.
bool     Conversation_GetDenLine(Person person, DenQuest quest, SpokenLine *line);
DenQuest Conversation_AdvanceDen(Person person, DenQuest quest); // The state of the quest after that was said

#endif // ABYSS_CONVERSATION_H

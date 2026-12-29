#ifndef ABYSS_DIALOG_H
#define ABYSS_DIALOG_H

#include "../common/Conversation.h"
#include <stdint.h>

typedef enum DialogChoice {
    DIALOG_CHOICE_QUEST_1, // Those of the act, they need a text
    DIALOG_CHOICE_QUEST_6 = DIALOG_CHOICE_QUEST_1 + 5,
    DIALOG_CHOICE_TRAVEL, // This one needs a text, too
    DIALOG_CHOICE_INTRODUCTION,
    DIALOG_CHOICE_GOSSIP,
    DIALOG_CHOICE_TRADE,
    DIALOG_CHOICE_GAMBLE,
    DIALOG_CHOICE_IDENTIFY,
    DIALOG_CHOICE_NAME, // This one, too
    DIALOG_CHOICE_HIRE,
    DIALOG_CHOICE_REVIVE, // This one and the offers need a text
    DIALOG_CHOICE_OFFER_1,
    DIALOG_CHOICE_OFFER_2,
    DIALOG_CHOICE_OFFER_3,
    DIALOG_CHOICE_LEAVE,
    DIALOG_CHOICE_COUNT,
    NO_DIALOG_CHOICE
} DialogChoice;

// The menu that opens when the hero talks to somebody, and what they say
typedef struct Dialog Dialog;

Dialog *Dialog_Create(void);
void    Dialog_Destroy(Dialog **dialog);
void    Dialog_Open(Dialog *dialog, const char *name, unsigned choices); // One bit for each choice in the menu
void    Dialog_SetChoiceText(Dialog *dialog, DialogChoice choice, const char *text);
void    Dialog_Say(Dialog *dialog, const SpokenLine *line); // Shows the text on top of the menu until it was spoken
void    Dialog_PlayVoice(const Dialog *dialog, const char *sound); // Without any text, also if nothing is open
bool    Dialog_IsOpen(const Dialog *dialog);
bool    Dialog_GoBack(Dialog *dialog); // From the text to the menu and from there to the game, false if not open
void    Dialog_Close(Dialog *dialog);
DialogChoice Dialog_Update(Dialog *dialog, uint64_t delta); // Returns what was clicked. Clicks elsewhere close the menu
void         Dialog_Draw(const Dialog *dialog);

#endif // ABYSS_DIALOG_H

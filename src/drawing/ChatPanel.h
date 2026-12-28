#ifndef ABYSS_CHAT_PANEL_H
#define ABYSS_CHAT_PANEL_H

#include "../common/Session.h"

#define CHAT_TEXT_LENGTH 70

// What the players write to each other
typedef struct ChatPanel ChatPanel;

ChatPanel *ChatPanel_Create(void);
void       ChatPanel_Destroy(ChatPanel **panel);
void       ChatPanel_Add(ChatPanel *panel, const char *name, const char *text);

// Return opens the line and sends it, Escape closes it. Returns true once if there is something to send.
bool ChatPanel_Update(ChatPanel *panel, uint64_t delta, char text[CHAT_TEXT_LENGTH + 1]);
bool ChatPanel_IsWriting(const ChatPanel *panel);                // All other keys are letters then
void ChatPanel_SetSpeakers(ChatPanel *panel, const char *names); // Who can be heard now, empty for nobody
void ChatPanel_Draw(const ChatPanel *panel);

#endif // ABYSS_CHAT_PANEL_H

#ifndef ABYSS_QUEST_PANEL_H
#define ABYSS_QUEST_PANEL_H

#include "../common/Conversation.h"
#include "../common/HeroSave.h"

#define UNKNOWN_MONSTER_COUNT (-1)

// The list of the quests of the first act
typedef struct QuestPanel QuestPanel;

QuestPanel *QuestPanel_Create(int x, int y, const char *palette_name);
void        QuestPanel_Destroy(QuestPanel **panel);
void        QuestPanel_ShowAct(QuestPanel *panel, int act);
void        QuestPanel_Click(QuestPanel *panel, int x, int y);

// The monsters are those in the Den of Evil. The order is that of the Cairn Stones.
void QuestPanel_Draw(QuestPanel *panel, const HeroSave *hero, int monsters_left, const int cairn_order[CAIRN_STONES]);

// What a Cairn Stone is called
const char *QuestPanel_GetStoneName(int stone);

// Tells how many monsters are left, in the words of the game
void QuestPanel_DescribeMonsters(int monsters_left, char *text, size_t size);

#endif // ABYSS_QUEST_PANEL_H

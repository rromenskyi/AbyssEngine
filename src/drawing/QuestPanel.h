#ifndef ABYSS_QUEST_PANEL_H
#define ABYSS_QUEST_PANEL_H

#include "../common/HeroSave.h"

#define UNKNOWN_MONSTER_COUNT (-1)

// The list of the quests of the first act
typedef struct QuestPanel QuestPanel;

QuestPanel *QuestPanel_Create(int x, int y, const char *palette_name);
void        QuestPanel_Destroy(QuestPanel **panel);
void        QuestPanel_Click(QuestPanel *panel, int x, int y);
void        QuestPanel_Draw(QuestPanel *panel, const HeroSave *hero, int monsters_left); // Of those in the Den of Evil

// Tells how many monsters are left, in the words of the game
void QuestPanel_DescribeMonsters(int monsters_left, char *text, size_t size);

#endif // ABYSS_QUEST_PANEL_H

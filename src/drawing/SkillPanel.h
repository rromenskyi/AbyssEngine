#ifndef ABYSS_SKILL_PANEL_H
#define ABYSS_SKILL_PANEL_H

#include "../common/Skills.h"
#include "Sprite.h"

#define SKILL_ICON_SIZE 48

// The skill tree of a hero, with a page for each kind of skills
typedef struct SkillPanel SkillPanel;

SkillPanel *SkillPanel_Create(int x, int y, HeroClass hero_class, const char *palette_name);
void        SkillPanel_Destroy(SkillPanel **panel);

// Learns the skill or turns to the page below the mouse. Returns true if a point was spent.
bool     SkillPanel_Click(SkillPanel *panel, Skills *skills, int hero_level, int *points, int x, int y);
int      SkillPanel_FindSkill(const SkillPanel *panel, const Skills *skills, int x, int y); // NO_SKILL if there is none
SDL_Rect SkillPanel_GetIconArea(const SkillPanel *panel, const SkillInfo *info);
SDL_Rect SkillPanel_GetCloseArea(const SkillPanel *panel, const Skills *skills); // It depends on the page
void SkillPanel_Draw(const SkillPanel *panel, const Skills *skills, const Sprite *icons, int hero_level, int points);

// The name in the texts of the game, and a short description, which may be empty
const char *SkillPanel_GetName(const SkillInfo *info);
const char *SkillPanel_GetDescription(const SkillInfo *info);

#endif // ABYSS_SKILL_PANEL_H

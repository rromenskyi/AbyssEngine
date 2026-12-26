#ifndef ABYSS_SKILL_PANEL_H
#define ABYSS_SKILL_PANEL_H

#include "../common/HeroSave.h"
#include "../common/Skills.h"

// The skill tree where the hero spends skill points.
typedef struct SkillPanel SkillPanel;

SkillPanel *SkillPanel_Create(int x, int y, const char *palette_name);
void        SkillPanel_Destroy(SkillPanel **panel);

// Opens or closes the panel for the hero's class. The skills must already be loaded.
void SkillPanel_Toggle(SkillPanel *panel, Skills *skills, int hero_level);

// Returns true while the panel is open.
bool SkillPanel_IsOpen(const SkillPanel *panel);

// Call once per frame while the panel is open. Returns true if the hero learned a skill.
bool SkillPanel_Update(SkillPanel *panel, Skills *skills, int hero_level, int *skill_points);

// Draws the panel. Call this last, after the other panels.
void SkillPanel_Draw(SkillPanel *panel, const Skills *skills, int hero_level, int skill_points);

#endif // ABYSS_SKILL_PANEL_H

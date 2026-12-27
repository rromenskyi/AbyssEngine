#ifndef ABYSS_SKILL_TEXT_H
#define ABYSS_SKILL_TEXT_H

#include "Skills.h"

#define SKILL_TEXT_LINES 14
#define SKILL_TEXT_SIZE  64

// What a skill does at a level, in words for the player
typedef struct SkillText {
    char lines[SKILL_TEXT_LINES][SKILL_TEXT_SIZE];
    int  count;
} SkillText;

// The points are those that were spent on the skill, everything that items add comes on top of them. The fighter is the
// hero with the weapon in the hand.
SkillText SkillText_Describe(const Skills *skills, int index, int points, const Fighter *hero,
                             const SkillBonuses *bonuses);

#endif // ABYSS_SKILL_TEXT_H

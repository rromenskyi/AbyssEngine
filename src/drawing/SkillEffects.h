#ifndef ABYSS_SKILL_EFFECTS_H
#define ABYSS_SKILL_EFFECTS_H

#include "../common/Skills.h"
#include "Missiles.h"

// A skill in the moment in which it works. Positions are in subtiles.
typedef struct SkillCast {
    const SkillInfo    *info;
    int                 level;
    Hit                 hit;
    const Summon       *summon; // Only for skills of that kind
    bool                bolt;   // The weapon is a crossbow
    double              x;      // The hero
    double              y;
    double              target_x;
    double              target_y;
    Missiles           *missiles;
    Monsters           *monsters;
    MonsterKillCallback on_kill;
    void               *context;
} SkillCast;

// Does what the skill does to others. Blows and buffs are up to the caller. Returns false if there was nothing to do.
bool SkillEffects_Cast(const SkillCast *cast);

// What auras and buffs do from time to time. Returns how many corpses were used up.
int SkillEffects_Pulse(const SkillCast *cast, const SkillPulse *pulse);

#endif // ABYSS_SKILL_EFFECTS_H

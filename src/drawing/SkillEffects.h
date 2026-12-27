#ifndef ABYSS_SKILL_EFFECTS_H
#define ABYSS_SKILL_EFFECTS_H

#include "../common/Skills.h"
#include "Missiles.h"

// A skill in the moment in which it works. Positions are in subtiles.
typedef struct SkillCast {
    const SkillInfo    *info;
    int                 level;
    Hit                 hit;
    const Character    *hero;   // Only needed to call somebody
    const Summon       *summon; // Only for skills of that kind
    bool                bolt;   // The weapon is a crossbow
    double              x;      // The hero
    double              y;
    double              target_x;
    double              target_y;
    Missiles           *missiles;
    Monsters           *monsters;
    uint32_t           *random;
    MonsterKillCallback on_kill;
    void               *context;
} SkillCast;

// Does what the skill does to others. Blows and buffs are up to the caller. Returns false if there was nothing to do.
bool SkillEffects_Cast(const SkillCast *cast);

void SkillEffects_ShootForAlly(Missiles *missiles, const AllyShot *shot);

// What comes out of a monster after a blow that hit it
void SkillEffects_FollowBlow(const SkillCast *cast, int target);

// Releases what the martial arts have stored
void SkillEffects_Finish(const SkillCast *cast, const Skills *skills, const Fighter *hero, const SkillBonuses *bonuses,
                         int target);

// What auras and buffs do from time to time. Returns how many corpses were used up.
int SkillEffects_Pulse(const SkillCast *cast, const SkillPulse *pulse);

#endif // ABYSS_SKILL_EFFECTS_H

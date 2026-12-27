#undef NDEBUG
#include "../src/common/SkillText.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Invented numbers, the ids are those of the real skills
static const char text[] =
    "skill\tId\tcharclass\tSkillPage\tSkillRow\tSkillColumn\treqlevel\treqskill1\tleftskl\tmanashift\tmana\tlvlmana\t"
    "SrcDam\tToHit\tLevToHit\tHitShift\tEType\tEMin\tEMax\tELev1\tELev2\tELev3\tELen\tParam1\tParam2\tParam3\tParam4\n"
    "Attack\t0\n"
    "Bolt\t36\tsor\t1\t1\t2\t1\t\t0\t7\t5\t1\t0\t0\t0\t7\tfire\t6\t12\t2\t4\t6\t0\n"
    "Ball\t47\tsor\t1\t3\t2\t12\tBolt\t0\t8\t5\t0\t0\t0\t0\t8\tfire\t6\t14\t7\t7\t7\t0\n"
    "Mastery\t61\tsor\t1\t6\t2\t1\t\t1\t8\t0\t0\t0\t0\t0\t8\t\t0\t0\t0\t0\t0\t0\t30\t10\n"
    "Armor\t40\tsor\t3\t1\t3\t1\t\t1\t8\t7\t0\t0\t0\t0\t8\t\t0\t0\t0\t0\t0\t0\t30\t5\t100\t10\n"
    "Unknown\t999\tsor\t1\t6\t3\t1\t\t1\n"
    "Ice\t39\tsor\t3\t1\t2\t1\t\t0\t8\t3\t0\t0\t0\t0\t8\tcold\t3\t5\t1\t1\t1\t50\n"
    "Shield\t68\tnec\t2\t1\t3\t1\t\t1\t8\t11\t1\t0\t0\t0\t8\t\t0\t0\t0\t0\t0\t0\t20\t10\n"
    "Skeletons\t70\tnec\t3\t1\t3\t1\t\t1\t8\t6\t1\n"
    "Bones\t69\tnec\t3\t1\t1\t1\t\t1\t8\t0\t0\t0\t0\t0\t8\t\t0\t0\t0\t0\t0\t0\t6\t3\n"
    "Golem\t75\tnec\t3\t2\t2\t6\t\t1\t8\t15\t3\t0\t0\t0\t8\t\t0\t0\t0\t0\t0\t0\t30\t20\n"
    "Bash\t126\tbar\t1\t1\t2\t1\t\t0\t8\t2\t0\t8\t20\t5\t8\t\t0\t0\t0\t0\t0\t0\t50\t5\t1\t1\n"
    "Swords\t127\tbar\t2\t1\t1\t1\t\t1\n"
    "Wolf\t223\tdru\t2\t1\t1\t1\n"
    "Bear\t228\tdru\t2\t1\t2\t1\n"
    "Rage\t232\tdru\t2\t1\t3\t1\t\t0\t8\t3\t0\t8\t0\t0\t8\t\t0\t0\t0\t0\t0\t0\t100\t4\t0\t0\n"
    "Tiger\t254\tass\t3\t1\t1\t1\t\t0\t8\t3\t0\t8\t0\t0\t8\t\t0\t0\t0\t0\t0\t0\t50\t10\t0\t0\n"
    "Might\t98\tpal\t2\t1\t1\t1\t\t1\t8\t0\t0\t0\t0\t0\t8\t\t0\t0\t0\t0\t0\t0\t11\t2\t40\t10\n";

static bool is_near(double a, double b) { return fabs(a - b) < 0.001; }

int main(void) {
    DataTable *table = DataTable_Parse(text, strlen(text));
    HeroSave   hero  = {.hero_class = HERO_CLASS_SORCERESS, .level = 1, .right_skill = 61, .left_skill = 40};
    Skills     skills;
    Skills_Load(&skills, table, &hero);
    assert(skills.count == 6 && skills.left == NO_SKILL && skills.right == NO_SKILL);
    const int bolt    = Skills_Find(&skills, 36);
    const int ball    = Skills_Find(&skills, 47);
    const int mastery = Skills_Find(&skills, 61);
    const int armor   = Skills_Find(&skills, 40);
    const int hydra   = Skills_Find(&skills, 999);
    assert(Skills_Find(&skills, 126) == NO_SKILL && skills.infos[ball].required[0] == bolt);

    // Learning
    assert(Skills_GetObstacle(&skills, bolt, 1, 0) != NULL);
    assert(Skills_GetObstacle(&skills, bolt, 1, 1) == NULL);
    assert(Skills_GetObstacle(&skills, hydra, 99, 1) != NULL);
    assert(Skills_GetObstacle(&skills, ball, 99, 1) != NULL);
    assert(!Skills_CanSelect(&skills, bolt, false));
    skills.levels[bolt] = 1;
    assert(Skills_GetObstacle(&skills, ball, 11, 1) != NULL && Skills_GetObstacle(&skills, ball, 12, 1) == NULL);
    assert(Skills_GetObstacle(&skills, bolt, 1, 1) != NULL && Skills_GetObstacle(&skills, bolt, 2, 1) == NULL);
    skills.levels[bolt] = HERO_SKILL_LEVEL_MAX;
    assert(Skills_GetObstacle(&skills, bolt, 99, 1) != NULL);
    skills.levels[armor]   = 2;
    skills.levels[mastery] = 2;
    assert(Skills_CanSelect(&skills, bolt, false) && !Skills_CanSelect(&skills, armor, false));
    assert(Skills_CanSelect(&skills, armor, true) && !Skills_CanSelect(&skills, mastery, true));

    // Saving
    skills.left       = bolt;
    skills.right      = armor;
    skills.hotkeys[2] = armor;
    Skills_Store(&skills, &hero);
    assert(hero.skill_count == 3 && hero.left_skill == 36 && hero.right_skill == 40 && hero.hotkeys[2] == 40);
    Skills_Load(&skills, table, &hero);
    assert(skills.levels[bolt] == 20 && skills.levels[armor] == 2 && skills.left == bolt && skills.right == armor);
    assert(skills.hotkeys[2] == armor && skills.hotkeys[0] == NO_SKILL);

    // Damage and mana
    const Fighter fighter = {.level = 1, .attack_rating = 100, .min_damage = 10, .max_damage = 20};
    SkillBonuses  bonuses = {0};
    Hit           hit     = Skills_GetHit(&skills.infos[bolt], 1, &fighter, &bonuses);
    assert(!hit.weapon && is_near(hit.min[ELEMENT_FIRE], 3) && is_near(hit.max[ELEMENT_FIRE], 6));
    hit = Skills_GetHit(&skills.infos[bolt], 17, &fighter, &bonuses); // 7 * 2 + 8 * 4 + 6
    assert(is_near(hit.min[ELEMENT_FIRE], 29));
    bonuses = Skills_GetBonuses(&skills, NULL);
    assert(bonuses.elements[ELEMENT_FIRE] == 40 && bonuses.defense == 0);
    hit = Skills_GetHit(&skills.infos[bolt], 1, &fighter, &bonuses);
    assert(is_near(hit.min[ELEMENT_FIRE], 4.2));
    hit = Skills_GetHit(&skills.infos[Skills_Find(&skills, 39)], 1, &fighter, &bonuses);
    assert(hit.chill == 2000 && hit.stun == 0);
    assert(is_near(Skills_GetMana(&skills.infos[bolt], 1), 2.5) &&
           is_near(Skills_GetMana(&skills.infos[bolt], 3), 3.5));

    // The player sees what one more point is worth
    const SkillText now  = SkillText_Describe(&skills, armor, 2, &fighter, &bonuses);
    const SkillText next = SkillText_Describe(&skills, armor, 3, &fighter, &bonuses);
    assert(now.count == 3 && strcmp(now.lines[1], "Defense: +35%") == 0);
    assert(next.count == 3 && strcmp(next.lines[1], "Defense: +40%") == 0);
    assert(strcmp(now.lines[2], "Lasts: 4.4 seconds") == 0);
    assert(SkillText_Describe(&skills, ball, 0, &fighter, &bonuses).count == 0);
    assert(skills.levels[armor] == 2);

    // Buffs end
    assert(!Skills_IsActive(&skills, armor));
    Skills_StartBuff(&skills, armor);
    assert(Skills_GetBonuses(&skills, NULL).defense == 35);
    Skills_Update(&skills, 4399);
    assert(Skills_IsActive(&skills, armor));
    Skills_Update(&skills, 1);
    assert(!Skills_IsActive(&skills, armor));

    // Absorbing damage
    hero = (HeroSave){.hero_class = HERO_CLASS_NECROMANCER, .skill_count = 1, .skills = {{68, 2}}};
    Skills_Load(&skills, table, &hero);
    Skills_StartBuff(&skills, 0);
    assert(is_near(Skills_Absorb(&skills, 25), 0) && is_near(Skills_Absorb(&skills, 25), 20));
    assert(!Skills_IsActive(&skills, 0));

    // Weapons
    const ItemKind sword = {.type = "swor", .weapon = true};
    const ItemKind bow   = {.type = "bow", .weapon = true, .ammunition = "bowq"};
    hero                 = (HeroSave){
        .hero_class = HERO_CLASS_BARBARIAN, .skill_count = 2, .skills = {{126, 1}, {127, 1}}
    };
    Skills_Load(&skills, table, &hero);
    assert(Skills_GetBonuses(&skills, &sword).damage > 0 && Skills_GetBonuses(&skills, &bow).damage == 0);
    assert(Skills_GetWeaponObstacle(&skills.infos[0], &bow) != NULL);
    assert(Skills_GetWeaponObstacle(&skills.infos[0], &sword) == NULL);
    assert(Skills_GetWeaponObstacle(&skills.infos[0], NULL) == NULL);
    bonuses = (SkillBonuses){0};
    hit     = Skills_GetHit(&skills.infos[0], 1, &fighter, &bonuses);
    assert(hit.weapon && hit.fighter.min_damage == 16 && hit.fighter.max_damage == 31);
    assert(hit.fighter.attack_rating == 120);

    // Shapes last for a while, forbid most other skills and end when they are used again
    hero = (HeroSave){
        .hero_class = HERO_CLASS_DRUID, .skill_count = 3, .skills = {{223, 1}, {228, 1}, {232, 1}}
    };
    Skills_Load(&skills, table, &hero);
    const int wolf = Skills_Find(&skills, 223);
    const int bear = Skills_Find(&skills, 228);
    const int rage = Skills_Find(&skills, 232);
    assert(Skills_GetShape(&skills) == HERO_SHAPE_HUMAN && Skills_GetShapeObstacle(&skills, rage) != NULL);
    Skills_StartBuff(&skills, bear);
    assert(Skills_GetShape(&skills) == HERO_SHAPE_BEAR && Skills_GetShapeObstacle(&skills, rage) != NULL);
    Skills_StartBuff(&skills, wolf);
    assert(Skills_GetShape(&skills) == HERO_SHAPE_WOLF && Skills_GetShapeObstacle(&skills, rage) == NULL);

    // Blows can build up
    const int slow = Skills_GetBonuses(&skills, NULL).life_steal;
    Skills_BuildUp(&skills, rage);
    Skills_BuildUp(&skills, rage);
    assert(skills.powers[rage] == 2 && Skills_GetBonuses(&skills, NULL).life_steal == slow + 8);
    Skills_Update(&skills, 4000);
    assert(skills.powers[rage] == 0);
    Skills_StartBuff(&skills, wolf);
    assert(Skills_GetShape(&skills) == HERO_SHAPE_HUMAN);

    // Martial arts wait for another blow
    hero = (HeroSave){.hero_class = HERO_CLASS_ASSASSIN, .skill_count = 1, .skills = {{254, 1}}};
    Skills_Load(&skills, table, &hero);
    for (int i = 0; i < 5; i++) {
        Skills_BuildUp(&skills, 0);
    }
    assert(skills.powers[0] == 3 && Skills_IsMartialArt(254) && !Skills_IsMartialArt(126));
    hit = (Hit){.fighter = fighter, .weapon = true};
    Skills_AddStored(&skills, &hit);
    assert(hit.fighter.min_damage == 25 && hit.fighter.max_damage == 50);
    Skills_ClearStored(&skills);
    assert(skills.powers[0] == 0);

    // Who can be called, how many, and for how long
    hero = (HeroSave){
        .hero_class = HERO_CLASS_NECROMANCER, .skill_count = 3, .skills = {{70, 6}, {69, 2}, {75, 3}}
    };
    Skills_Load(&skills, table, &hero);
    const Summon skeleton = Skills_GetSummon(&skills, Skills_Find(&skills, 70), 5);
    const Summon stone    = Skills_GetSummon(&skills, Skills_Find(&skills, 75), 5);
    assert(skeleton.needs_corpse && skeleton.limit == 4 && skeleton.life == 12 && skeleton.min_damage == 6);
    assert(stone.limit == 1 && stone.pack == 1 && stone.life_percent == 60 && stone.damage_percent == 40);
    const SkillInfo wall = {
        .id = SKILL_BONE_PRISON, .kind = SKILL_KIND_SUMMON, .parameters = {25, 100}
    };
    skills.infos[0]     = wall;
    skills.levels[0]    = 1;
    const Summon prison = Skills_GetSummon(&skills, 0, 5);
    assert(prison.ring && prison.idle && prison.rooted && prison.pack > 1 && prison.limit >= prison.pack);
    assert(prison.milliseconds == 4000);

    // Blows for several targets, curses, and poison that is given for each tick
    const SkillInfo fend = {.id = SKILL_FEND, .kind = SKILL_KIND_STRIKE, .parameters = {1}};
    assert(Skills_GetTargetCount(&fend, 3) == 4 && Skills_GetTargetCount(&wall, 3) == 1);
    const SkillInfo curse = {
        .id = SKILL_LOWER_RESIST, .kind = SKILL_KIND_CURSE, .parameters = {4, 1, 50, 25, 20, 60}
    };
    const SkillReach reach = Skills_GetReach(&curse, 2);
    assert(reach.radius == 5 && reach.milliseconds == 3000 && reach.percent < -20 && reach.percent > -60);
    const SkillInfo venom = {.kind         = SKILL_KIND_MISSILE,
                             .element      = ELEMENT_POISON,
                             .min_element  = 128,
                             .max_element  = 256,
                             .element_time = 50,
                             .ticks        = 1};
    bonuses               = (SkillBonuses){0};
    hit                   = Skills_GetHit(&venom, 1, &fighter, &bonuses);
    assert(is_near(hit.min[ELEMENT_POISON], 25) && is_near(hit.max[ELEMENT_POISON], 50) && hit.poison_time == 2000);

    // Auras work while they are selected
    hero = (HeroSave){.hero_class = HERO_CLASS_PALADIN, .skill_count = 1, .skills = {{98, 2}}};
    Skills_Load(&skills, table, &hero);
    assert(Skills_GetBonuses(&skills, NULL).damage == 0);
    assert(Skills_GetPulse(&skills, 0, &fighter, &bonuses).radius <= 0);
    skills.right = 0;
    assert(Skills_GetBonuses(&skills, NULL).damage == 50);

    // Resistances
    const int zero[ELEMENT_COUNT]    = {0};
    const int immune[ELEMENT_COUNT]  = {[ELEMENT_FIRE] = 100};
    const int doubled[ELEMENT_COUNT] = {[ELEMENT_FIRE] = -100};
    Hit       fire                   = {.min = {[ELEMENT_FIRE] = 5}, .max = {[ELEMENT_FIRE] = 5}};
    uint32_t  random                 = 1;
    assert(is_near(Combat_Hit(&fire, &fighter, zero, &random), 5));
    assert(is_near(Combat_Hit(&fire, &fighter, immune, &random), 0));
    assert(is_near(Combat_Hit(&fire, &fighter, doubled, &random), 10));

    // Those who are called to help
    HeroSave caller = {.hero_class = HERO_CLASS_NECROMANCER, .level = 5};
    Skills_Load(&skills, table, &caller);
    const int raise = Skills_Find(&skills, SKILL_RAISE_SKELETON);
    const int bones = Skills_Find(&skills, SKILL_SKELETON_MASTERY);
    const int golem = Skills_Find(&skills, SKILL_CLAY_GOLEM);
    int       last  = 0;
    for (int level = 1; level <= HERO_SKILL_LEVEL_MAX; level++) {
        skills.levels[raise] = level;
        const Summon summon  = Skills_GetSummon(&skills, raise, 5);
        assert(summon.needs_corpse && summon.limit >= last && summon.limit <= level &&
               (level > 3 || summon.limit == level));
        last = summon.limit;
    }
    assert(last > 3 && last < HERO_SKILL_LEVEL_MAX);
    skills.levels[bones] = 2;
    assert(Skills_GetSummon(&skills, raise, 5).life == 12 && Skills_GetSummon(&skills, raise, 5).min_damage == 6);
    skills.levels[golem] = 4;
    const Summon clay    = Skills_GetSummon(&skills, golem, 5);
    assert(clay.limit == 1 && !clay.needs_corpse && clay.life_percent == 90 && clay.damage_percent == 60);
    assert(clay.life == 0 && clay.blows == 0 && clay.level == 5);
    DataTable_Destroy(&table);
    return 0;
}

#include "SkillText.h"
#include <stdarg.h>
#include <stdio.h>

static void SkillText__Add(SkillText *text, const char *format, ...) {
    va_list arguments;
    if (text->count == SKILL_TEXT_LINES) {
        return;
    }
    va_start(arguments, format);
    vsnprintf(text->lines[text->count++], SKILL_TEXT_SIZE, format, arguments);
    va_end(arguments);
}

static void SkillText__AddPercent(SkillText *text, const char *name, int percent) {
    if (percent != 0) {
        SkillText__Add(text, "%s: %+d%%", name, percent);
    }
}

static void SkillText__AddRange(SkillText *text, const char *name, double min, double max) {
    if (max <= 0) {
        return;
    }
    if (max < 10) { // Halves matter here
        SkillText__Add(text, "%s: %.1f - %.1f", name, min, max);
    } else {
        SkillText__Add(text, "%s: %d - %d", name, (int)min, (int)max);
    }
}

static void SkillText__AddTime(SkillText *text, const char *name, int milliseconds) {
    if (milliseconds > 0) {
        SkillText__Add(text, "%s: %.1f seconds", name, milliseconds / 1000.0);
    }
}

static const char *const element_names[ELEMENT_COUNT] = {"Damage",           "Fire damage",  "Cold damage",
                                                         "Lightning damage", "Magic damage", "Poison damage"};

static void SkillText__AddHit(SkillText *text, const SkillInfo *info, int level, const Fighter *hero,
                              const SkillBonuses *bonuses) {
    const Hit hit = Skills_GetHit(info, level, hero, bonuses);
    if (hit.weapon) {
        SkillText__AddRange(text, element_names[hit.weapon_element], hit.fighter.min_damage, hit.fighter.max_damage);
        if (hero->attack_rating > 0) {
            SkillText__AddPercent(
                text, "Attack", (int)((hit.fighter.attack_rating - hero->attack_rating) * 100.0 / hero->attack_rating));
        }
    }
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        SkillText__AddRange(text, element_names[i], hit.min[i], hit.max[i]);
    }
    SkillText__AddPercent(text, "Steals life", hit.life_steal);
    SkillText__AddPercent(text, "Steals mana", hit.mana_steal);
    SkillText__AddTime(text, "Stuns for", hit.stun);
    SkillText__AddTime(text, "Slows down for", hit.chill);
}

static void SkillText__AddBonuses(SkillText *text, const SkillInfo *info, int level) {
    static const char *const resistance_names[ELEMENT_COUNT] = {
        "", "Fire resistance", "Cold resistance", "Lightning resistance", "Magic resistance", "Poison resistance"};
    const SkillBonuses bonuses = Skills_GetEffect(info, level);
    const struct {
        const char *name;
        int         percent;
    } values[] = {
        {"Damage",              bonuses.damage       },
        {"Attack",              bonuses.attack       },
        {"Defense",             bonuses.defense      },
        {"Chance to block",     bonuses.block        },
        {"Double damage",       bonuses.critical     },
        {"Life",                bonuses.life         },
        {"Mana",                bonuses.mana         },
        {"Stamina",             bonuses.stamina      },
        {"Mana recovery",       bonuses.mana_recovery},
        {"Faster walking",      bonuses.walk_speed   },
        {"Faster attacks",      bonuses.attack_speed },
        {"Damage returned",     bonuses.thorns       },
        {"Chance to pierce",    bonuses.pierce       },
        {"Avoids blows",        bonuses.dodge        },
        {"Avoids missiles",     bonuses.avoid        },
        {"Damage paid by mana", bonuses.mana_shield  }
    };
    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
        SkillText__AddPercent(text, values[i].name, values[i].percent);
    }
    if (bonuses.life_recovery > 0) {
        SkillText__Add(text, "Heals %.1f life per second", bonuses.life_recovery);
    }
    if (bonuses.retaliation > 0) {
        SkillText__Add(text, "Attackers take %d damage", bonuses.retaliation);
    }
    int common = bonuses.resistances[ELEMENT_FIRE];
    for (int i = ELEMENT_FIRE; i <= ELEMENT_LIGHTNING; i++) {
        common = bonuses.resistances[i] == common ? common : 0;
        SkillText__AddPercent(text, element_names[i], bonuses.elements[i]);
        SkillText__AddRange(text, element_names[i], bonuses.min_extra[i], bonuses.max_extra[i]);
    }
    SkillText__AddRange(text, element_names[ELEMENT_POISON], bonuses.min_extra[ELEMENT_POISON],
                        bonuses.max_extra[ELEMENT_POISON]);
    SkillText__AddPercent(text, "All resistances", common);
    for (int i = ELEMENT_FIRE; i < ELEMENT_COUNT && common == 0; i++) {
        SkillText__AddPercent(text, resistance_names[i], bonuses.resistances[i]);
    }
}

static void SkillText__AddSummon(SkillText *text, const Summon *summon) {
    SkillText__Add(text, "Number: %d", summon->limit);
    for (int i = ELEMENT_FIRE; i < ELEMENT_COUNT; i++) {
        SkillText__AddRange(text, element_names[i], summon->hit.min[i], summon->hit.max[i]);
    }
    SkillText__AddPercent(text, "Life", summon->life_percent);
    SkillText__AddPercent(text, "Damage returned", summon->thorns);
    SkillText__AddPercent(text, "Damage healed", summon->life_part);
    if (summon->life > 0) {
        SkillText__Add(text, "Life: +%d", summon->life);
    }
    SkillText__AddPercent(text, "Damage", summon->damage_percent);
    SkillText__AddRange(text, "Damage", summon->min_damage, summon->max_damage);
    if (summon->blows > 0) {
        SkillText__Add(text, summon->shot == SUMMON_SHOT_NONE ? "Blows: %d" : "Shots: %d", summon->blows);
    }
    SkillText__AddTime(text, "Lasts", summon->milliseconds);
}

SkillText SkillText_Describe(const Skills *skills, int index, int points, const Fighter *hero,
                             const SkillBonuses *bonuses) {
    SkillText        result = {0};
    Skills           copy   = *skills;
    const SkillInfo *info   = &skills->infos[index];
    copy.levels[index]      = points;
    const int level         = Skills_GetLevel(&copy, index);
    if (level <= 0) {
        return result;
    }
    const double mana = Skills_GetMana(info, level);
    if (mana > 0) {
        SkillText__Add(&result, "Mana: %.1f", mana);
    }
    if (info->kind == SKILL_KIND_SUMMON) {
        const Summon summon = Skills_GetSummon(&copy, index, hero->level);
        SkillText__AddSummon(&result, &summon);
        SkillText__AddBonuses(&result, info, level);
        return result;
    }
    if (info->id == SKILL_SKELETON_MASTERY) {
        SkillText__Add(&result, "Life of skeletons: +%d", info->parameters[0] * level);
        SkillText__Add(&result, "Damage of skeletons: +%d", info->parameters[1] * level);
    } else if (info->id == SKILL_GOLEM_MASTERY) {
        SkillText__AddPercent(&result, "Life of golems", info->parameters[0] * level);
    } else if (info->id == SKILL_CLEANSING) {
        SkillText__Add(&result, "Nothing to cleanse yet"); // Nobody poisons or curses the hero
    } else if (info->id == SKILL_SUMMON_RESIST) {
        SkillText__AddPercent(&result, "Resistance of allies", Skills_GetPart(info, 1, level));
    }
    if (info->kind == SKILL_KIND_PASSIVE || info->kind == SKILL_KIND_AURA || info->kind == SKILL_KIND_BUFF) {
        SkillText__AddBonuses(&result, info, level);
    } else {
        const int missiles = Skills_GetMissileCount(info, level);
        const int blows    = Skills_GetStrikeCount(info, level);
        if (missiles > 1) {
            SkillText__Add(&result, "Missiles: %d", missiles);
        }
        if (blows > 1) {
            SkillText__Add(&result, "Blows: %d", blows);
        }
        if (Skills_GetTargetCount(info, level) > 1) {
            SkillText__Add(&result, "Targets: %d", Skills_GetTargetCount(info, level));
        }
        SkillText__AddHit(&result, info, level, hero, bonuses);
    }
    const SkillReach reach = Skills_GetReach(info, level);
    if (reach.absorb > 0) {
        SkillText__Add(&result, "Absorbs %d damage", reach.absorb);
    }
    if (reach.radius > 0) {
        SkillText__Add(&result, "Radius: %d", reach.radius);
    }
    SkillText__AddPercent(&result, reach.effect, reach.percent);
    SkillText__AddTime(&result, "Lasts", reach.milliseconds);
    return result;
}

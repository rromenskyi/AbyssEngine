#include "SkillEffects.h"
#include "Population.h"
#include <math.h>
#include <stdlib.h>

#define PI            3.14159265358979323846
#define MILLISECONDS  40  // Per tick
#define MAX_RADIUS    15  // Nothing works further away than on the screen
#define RING_COUNT    24  // Missiles of a ring that is only for show
#define SINGLE_RADIUS 1.5 // For curses that only one monster gets
#define MIND_RADIUS   4
#define TAUNT_TIME    10000
#define NOVA_RADIUS   10
#define HAMMER_RADIUS 2
#define CORPSE_RADIUS 3 // Around the mouse

// How the missiles of a skill fly. The angles between them are our own choice.
static const struct {
    int         id;
    MissileKind kind;
    double      spread;
} skill_missiles[] = {
    {SKILL_MAGIC_ARROW,     MISSILE_MAGIC_ARROW,     0   },
    {SKILL_FIRE_ARROW,      MISSILE_FIRE_ARROW,      0   },
    {SKILL_COLD_ARROW,      MISSILE_COLD_ARROW,      0   },
    {SKILL_MULTIPLE_SHOT,   MISSILE_ARROW,           0.08},
    {SKILL_EXPLODING_ARROW, MISSILE_EXPLODING_ARROW, 0   },
    {SKILL_ICE_ARROW,       MISSILE_ICE_ARROW,       0   },
    {SKILL_FIRE_BOLT,       MISSILE_FIRE_BOLT,       0   },
    {SKILL_CHARGED_BOLT,    MISSILE_CHARGED_BOLT,    0.2 },
    {SKILL_ICE_BOLT,        MISSILE_ICE_BOLT,        0   },
    {SKILL_ICE_BLAST,       MISSILE_ICE_BLAST,       0   },
    {SKILL_FIRE_BALL,       MISSILE_FIRE_BALL,       0   },
    {SKILL_GLACIAL_SPIKE,   MISSILE_GLACIAL_SPIKE,   0   },
    {SKILL_TEETH,           MISSILE_TEETH,           0.12},
    {SKILL_BONE_SPEAR,      MISSILE_BONE_SPEAR,      0   },
    {SKILL_HOLY_BOLT,       MISSILE_HOLY_BOLT,       0   },
    {SKILL_FIRESTORM,       MISSILE_FIRESTORM,       0.3 },
    {SKILL_MOLTEN_BOULDER,  MISSILE_MOLTEN_BOULDER,  0   },
    {SKILL_ARCTIC_BLAST,    MISSILE_ARCTIC_BLAST,    0.15},
    {SKILL_TWISTER,         MISSILE_TWISTER,         0.4 },
    {SKILL_TORNADO,         MISSILE_TORNADO,         0   },
    {SKILL_FIRE_BLAST,      MISSILE_FIRE_BOMB,       0   }
};

static bool SkillEffects__Shoot(const SkillCast *cast) {
    for (size_t i = 0; i < sizeof(skill_missiles) / sizeof(skill_missiles[0]); i++) {
        if (skill_missiles[i].id != cast->info->id) {
            continue;
        }
        const bool        bolt = cast->bolt && skill_missiles[i].kind == MISSILE_ARROW;
        const MissileKind kind = bolt ? MISSILE_BOLT : skill_missiles[i].kind;
        Missiles_Shoot(cast->missiles, kind, Skills_GetMissileCount(cast->info, cast->level), skill_missiles[i].spread,
                       &cast->hit, cast->x, cast->y, cast->target_x - cast->x, cast->target_y - cast->y);
        return true;
    }
    return false;
}

static Circle SkillEffects__GetCircle(double x, double y, double radius) {
    return (Circle){x, y, radius > MAX_RADIUS ? MAX_RADIUS : radius};
}

static void SkillEffects__ShowRing(const SkillCast *cast, MissileKind kind) {
    Missiles_Shoot(cast->missiles, kind, RING_COUNT, 2 * PI / RING_COUNT, NULL, cast->x, cast->y, 1, 0);
}

static bool SkillEffects__CastAround(const SkillCast *cast) {
    const SkillInfo *info   = cast->info;
    const int        level  = cast->level;
    const int        radius = Skills_GetValue(info, 1, level);
    switch (info->id) {
    case SKILL_STATIC_FIELD:
        SkillEffects__ShowRing(cast, MISSILE_NOVA);
        Monsters_Drain(cast->monsters, SkillEffects__GetCircle(cast->x, cast->y, radius), info->parameters[3]);
        return true;
    case SKILL_NOVA:
    case SKILL_FROST_NOVA:
        SkillEffects__ShowRing(cast, info->id == SKILL_NOVA ? MISSILE_NOVA : MISSILE_FROST_NOVA);
        Monsters_HitAll(cast->monsters, SkillEffects__GetCircle(cast->x, cast->y, NOVA_RADIUS), NOBODY, &cast->hit,
                        cast->on_kill, cast->context);
        return true;
    case SKILL_HOWL:
        Monsters_Scare(cast->monsters, SkillEffects__GetCircle(cast->x, cast->y, NOVA_RADIUS),
                       Skills_GetValue(info, 5, level) * MILLISECONDS);
        return true;
    case SKILL_INNER_SIGHT:
        Monsters_Curse(cast->monsters, SkillEffects__GetCircle(cast->x, cast->y, info->parameters[4]), CURSE_SIGHT,
                       Skills_GetPart(info, 1, level), Skills_GetValue(info, 3, level) * MILLISECONDS);
        return true;
    case SKILL_SLOW_MISSILES:
        Missiles_Slow(cast->missiles, info->parameters[0], Skills_GetValue(info, 3, level) * MILLISECONDS);
        return true;
    case SKILL_BATTLE_CRY:
        Monsters_Curse(cast->monsters, SkillEffects__GetCircle(cast->x, cast->y, NOVA_RADIUS), CURSE_BATTLE_CRY,
                       -Skills_GetValue(info, 5, level), Skills_GetValue(info, 1, level) * MILLISECONDS);
        return true;
    case SKILL_CLOAK_OF_SHADOWS:
        Monsters_Curse(cast->monsters, SkillEffects__GetCircle(cast->x, cast->y, MAX_RADIUS), CURSE_CLOAK,
                       Skills_GetPart(info, 5, level), Skills_GetValue(info, 3, level) * MILLISECONDS);
        return true;
    default:
        return false;
    }
}

static bool SkillEffects__Curse(const SkillCast *cast) {
    const SkillInfo *info = cast->info;
    if (info->id == SKILL_PSYCHIC_HAMMER) {
        const int monster = Monsters_FindNear(cast->monsters, cast->target_x, cast->target_y, HAMMER_RADIUS);
        if (monster == NOBODY) {
            return false;
        }
        Monsters_Hit(cast->monsters, monster, &cast->hit);
        if (!Monsters_IsAlive(cast->monsters, monster)) {
            cast->on_kill(cast->context, monster);
        }
        return true;
    }
    // Most of them have the radius and the time in the same columns
    const int level   = cast->level;
    double    radius  = Skills_GetValue(info, 1, level);
    int       time    = Skills_GetValue(info, 3, level) * MILLISECONDS;
    int       percent = 100;
    Curse     curse   = CURSE_NONE;
    switch (info->id) {
    case SKILL_AMPLIFY_DAMAGE:
    case SKILL_WEAKEN:
        curse   = info->id == SKILL_WEAKEN ? CURSE_WEAKEN : CURSE_AMPLIFY;
        percent = info->parameters[4];
        break;
    case SKILL_DIM_VISION:
        curse = CURSE_BLIND;
        break;
    case SKILL_IRON_MAIDEN:
        curse   = CURSE_MAIDEN;
        percent = Skills_GetValue(info, 5, level);
        break;
    case SKILL_TERROR:
        Monsters_Scare(cast->monsters, SkillEffects__GetCircle(cast->target_x, cast->target_y, radius), time);
        return true;
    case SKILL_CONFUSE:
        curse = CURSE_CONFUSE;
        break;
    case SKILL_LIFE_TAP:
        curse   = CURSE_LIFE_TAP;
        percent = Skills_GetValue(info, 5, level);
        break;
    case SKILL_ATTRACT:
        curse  = CURSE_ATTRACT;
        radius = SINGLE_RADIUS; // Only one of them
        break;
    case SKILL_DECREPIFY:
        curse   = CURSE_DECREPIFY;
        percent = 50;
        break;
    case SKILL_LOWER_RESIST:
        curse   = CURSE_LOWER_RESIST;
        percent = Skills_GetPart(info, 5, level);
        break;
    case SKILL_TAUNT:
        curse   = CURSE_TAUNT;
        percent = -Skills_GetValue(info, 3, level);
        time    = TAUNT_TIME;
        radius  = SINGLE_RADIUS;
        break;
    case SKILL_MIND_BLAST: {
        const Circle circle = SkillEffects__GetCircle(cast->target_x, cast->target_y, MIND_RADIUS);
        Hit          hit    = cast->hit;
        hit.stun            = Skills_GetValue(info, 1, level) * MILLISECONDS;
        Monsters_HitAll(cast->monsters, circle, NOBODY, &hit, cast->on_kill, cast->context);
        if (rand() % 100 < Skills_GetPart(info, 5, level)) {
            Monsters_Curse(cast->monsters, circle, CURSE_CONVERT, 100, info->parameters[2] * MILLISECONDS);
        }
        return true;
    }
    default:
        return false;
    }
    Monsters_Curse(cast->monsters, SkillEffects__GetCircle(cast->target_x, cast->target_y, radius), curse, percent,
                   time);
    return true;
}

// Half of the damage is fire
static bool SkillEffects__ExplodeCorpse(const SkillCast *cast) {
    const SkillInfo *info = cast->info;
    const int corpse = Monsters_TakeCorpse(cast->monsters, (Circle){cast->target_x, cast->target_y, CORPSE_RADIUS});
    if (corpse == NOBODY) {
        return false;
    }
    double       x;
    double       y;
    Hit          hit          = {.fighter = cast->hit.fighter};
    const double half         = Monsters_GetMaxLife(cast->monsters, corpse) / 200.0;
    hit.min[ELEMENT_PHYSICAL] = hit.min[ELEMENT_FIRE] = half * info->parameters[0];
    hit.max[ELEMENT_PHYSICAL] = hit.max[ELEMENT_FIRE] = half * info->parameters[1];
    Monsters_GetPosition(cast->monsters, corpse, &x, &y);
    Missiles_Shoot(cast->missiles, MISSILE_CORPSE_EXPLOSION, 1, 0, NULL, x, y, 1, 0);
    // The radius is in halves
    Monsters_HitAll(cast->monsters, SkillEffects__GetCircle(x, y, Skills_GetValue(info, 3, cast->level) / 2.0), corpse,
                    &hit, cast->on_kill, cast->context);
    return true;
}

bool SkillEffects_Cast(const SkillCast *cast) {
    switch (cast->info->kind) {
    case SKILL_KIND_SHOT:
    case SKILL_KIND_MISSILE:
        return SkillEffects__Shoot(cast);
    case SKILL_KIND_AREA:
        return SkillEffects__CastAround(cast);
    case SKILL_KIND_CURSE:
        return SkillEffects__Curse(cast);
    case SKILL_KIND_CORPSE:
        return SkillEffects__ExplodeCorpse(cast);
    case SKILL_KIND_SUMMON:
        return Monsters_Summon(
            cast->monsters, cast->summon,
            (Circle){cast->target_x, cast->target_y, cast->summon->needs_corpse ? CORPSE_RADIUS : 0});
    default:
        return false;
    }
}

int SkillEffects_Pulse(const SkillCast *cast, const SkillPulse *pulse) {
    const Circle     circle = {cast->x, cast->y, pulse->radius};
    const SkillInfo *info   = cast->info;
    switch (info->id) {
    case SKILL_HOLY_FREEZE:
        Monsters_Touch(cast->monsters, circle, CURSE_FREEZE, Skills_GetPart(info, 3, cast->level), pulse->pause + 500);
        return 0;
    case SKILL_CONVICTION:
        Monsters_Touch(cast->monsters, circle, CURSE_CONVICTION, Skills_GetValue(info, 3, cast->level),
                       pulse->pause + 500);
        return 0;
    case SKILL_REDEMPTION:
        return rand() % 100 < Skills_GetPart(info, 3, cast->level) &&
               Monsters_TakeCorpse(cast->monsters, circle) != NOBODY;
    default:
        break;
    }
    if (!pulse->single) {
        Monsters_HitAll(cast->monsters, circle, NOBODY, &pulse->hit, cast->on_kill, cast->context);
        return 0;
    }
    const int monster = Monsters_FindNear(cast->monsters, cast->x, cast->y, pulse->radius);
    if (monster != NOBODY) {
        Monsters_Hit(cast->monsters, monster, &pulse->hit);
        if (!Monsters_IsAlive(cast->monsters, monster)) {
            cast->on_kill(cast->context, monster);
        }
    }
    return 0;
}

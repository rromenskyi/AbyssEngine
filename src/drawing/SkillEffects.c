#include "SkillEffects.h"
#include "Population.h"
#include <math.h>

#define PI            3.14159265358979323846
#define MILLISECONDS  40 // Per tick
#define MAX_RADIUS    15 // Nothing works further away than on the screen
#define RING_COUNT    24 // Missiles of a ring that is only for show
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
    Monsters_Curse(cast->monsters,
                   SkillEffects__GetCircle(cast->target_x, cast->target_y, Skills_GetValue(info, 1, cast->level)),
                   info->id == SKILL_WEAKEN ? CURSE_WEAKEN : CURSE_AMPLIFY, info->parameters[4],
                   Skills_GetValue(info, 3, cast->level) * MILLISECONDS);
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

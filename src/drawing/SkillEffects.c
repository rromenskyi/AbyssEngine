#include "SkillEffects.h"
#include "Population.h"
#include <math.h>

#define PI               3.14159265358979323846
#define MILLISECONDS     40 // Per tick
#define MAX_RADIUS       15 // Nothing works further away than on the screen
#define RING_COUNT       24 // Missiles of a ring that is only for show
#define WALL_PARTS       7
#define WALL_STEP        1.5 // Subtiles between two of them
#define METEOR_MARK_TIME 1300
#define WEB_ANGLE        2.4
#define BOLT_SPREAD      0.5
#define SWOOSH_COUNT     3
#define SINGLE_RADIUS    1.5 // For curses that only one monster gets
#define WARCRY_RADIUS    7
#define GAS_RADIUS       5
#define FINISH_RADIUS    3
#define PHOENIX_JUMPS    4
#define MIND_RADIUS      4
#define TAUNT_TIME       10000
#define NOVA_RADIUS      10
#define HAMMER_RADIUS    2
#define CORPSE_RADIUS    3 // Around the mouse

// How the missiles of a skill fly. The angles between them are our own choice.
static const struct {
    int         id;
    MissileKind kind;
    double      spread;
} skill_missiles[] = {
    {SKILL_MAGIC_ARROW,      MISSILE_MAGIC_ARROW,       0          },
    {SKILL_FIRE_ARROW,       MISSILE_FIRE_ARROW,        0          },
    {SKILL_COLD_ARROW,       MISSILE_COLD_ARROW,        0          },
    {SKILL_MULTIPLE_SHOT,    MISSILE_ARROW,             0.08       },
    {SKILL_EXPLODING_ARROW,  MISSILE_EXPLODING_ARROW,   0          },
    {SKILL_ICE_ARROW,        MISSILE_ICE_ARROW,         0          },
    {SKILL_FIRE_BOLT,        MISSILE_FIRE_BOLT,         0          },
    {SKILL_CHARGED_BOLT,     MISSILE_CHARGED_BOLT,      0.2        },
    {SKILL_ICE_BOLT,         MISSILE_ICE_BOLT,          0          },
    {SKILL_ICE_BLAST,        MISSILE_ICE_BLAST,         0          },
    {SKILL_FIRE_BALL,        MISSILE_FIRE_BALL,         0          },
    {SKILL_GLACIAL_SPIKE,    MISSILE_GLACIAL_SPIKE,     0          },
    {SKILL_TEETH,            MISSILE_TEETH,             0.12       },
    {SKILL_BONE_SPEAR,       MISSILE_BONE_SPEAR,        0          },
    {SKILL_HOLY_BOLT,        MISSILE_HOLY_BOLT,         0          },
    {SKILL_FIRESTORM,        MISSILE_FIRESTORM,         0.3        },
    {SKILL_MOLTEN_BOULDER,   MISSILE_MOLTEN_BOULDER,    0          },
    {SKILL_ARCTIC_BLAST,     MISSILE_ARCTIC_BLAST,      0.15       },
    {SKILL_TWISTER,          MISSILE_TWISTER,           0.4        },
    {SKILL_TORNADO,          MISSILE_TORNADO,           0          },
    {SKILL_FIRE_BLAST,       MISSILE_FIRE_BOMB,         0          },
    {SKILL_GUIDED_ARROW,     MISSILE_GUIDED_ARROW,      0          },
    {SKILL_IMMOLATION_ARROW, MISSILE_IMMOLATION_ARROW,  0          },
    {SKILL_FREEZING_ARROW,   MISSILE_FREEZING_ARROW,    0          },
    {SKILL_POISON_JAVELIN,   MISSILE_POISON_JAVELIN,    0          },
    {SKILL_LIGHTNING_BOLT,   MISSILE_LIGHTNING_JAVELIN, 0          },
    {SKILL_PLAGUE_JAVELIN,   MISSILE_PLAGUE_JAVELIN,    0          },
    {SKILL_LIGHTNING_FURY,   MISSILE_LIGHTNING_FURY,    0          },
    {SKILL_DOUBLE_THROW,     MISSILE_JAVELIN,           0.1        },
    {SKILL_INFERNO,          MISSILE_INFERNO,           0.12       },
    {SKILL_LIGHTNING,        MISSILE_LIGHTNING,         0          },
    {SKILL_CHAIN_LIGHTNING,  MISSILE_CHAIN_LIGHTNING,   0          },
    {SKILL_FROZEN_ORB,       MISSILE_FROZEN_ORB,        0          },
    {SKILL_POISON_NOVA,      MISSILE_POISON_NOVA,       2 * PI / 24},
    {SKILL_BONE_SPIRIT,      MISSILE_BONE_SPIRIT,       0          },
    {SKILL_BLESSED_HAMMER,   MISSILE_BLESSED_HAMMER,    0          },
    {SKILL_SHOCK_WAVE,       MISSILE_SHOCK_WAVE,        0.2        },
    {SKILL_BLADE_FURY,       MISSILE_BLADE,             0          }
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

// One arrow for each of the closest monsters
static bool SkillEffects__Strafe(const SkillCast *cast) {
    const MissileKind kind  = cast->bolt ? MISSILE_BOLT : MISSILE_ARROW;
    const int         total = Skills_GetMissileCount(cast->info, cast->level);
    int               count = 0;
    for (int i = 0; i < (int)Monsters_GetCount(cast->monsters) && count < total; i++) {
        double x;
        double y;
        Monsters_GetPosition(cast->monsters, i, &x, &y);
        if (Monsters_IsAlive(cast->monsters, i) && hypot(x - cast->x, y - cast->y) <= MAX_RADIUS) {
            Missiles_Shoot(cast->missiles, kind, 1, 0, &cast->hit, cast->x, cast->y, x - cast->x, y - cast->y);
            count++;
        }
    }
    if (count == 0) {
        Missiles_Shoot(cast->missiles, kind, 1, 0, &cast->hit, cast->x, cast->y, cast->target_x - cast->x,
                       cast->target_y - cast->y);
    }
    return true;
}

static bool SkillEffects__Place(const SkillCast *cast) {
    const SkillInfo *info  = cast->info;
    const double     x     = cast->target_x;
    const double     y     = cast->target_y;
    const double     far   = hypot(x - cast->x, y - cast->y);
    const double     ahead = far > 0 ? WALL_STEP / far : 0;
    const Hit       *hit   = &cast->hit;
    switch (info->id) {
    case SKILL_FIRE_WALL: // Across the way to the mouse
        Missiles_PlaceRow(cast->missiles, MISSILE_WALL_FIRE, WALL_PARTS, hit, x, y, -(y - cast->y) * ahead,
                          (x - cast->x) * ahead, 0);
        return true;
    case SKILL_METEOR:
        Missiles_Place(cast->missiles, MISSILE_METEOR, hit, x, y, 0);
        Missiles_Place(cast->missiles, MISSILE_METEOR_MARK, NULL, x, y, METEOR_MARK_TIME);
        return true;
    case SKILL_BLIZZARD:
        Missiles_Place(cast->missiles, MISSILE_BLIZZARD, hit, x, y, 0);
        return true;
    case SKILL_FISSURE:
        Missiles_Place(cast->missiles, MISSILE_FISSURE, hit, x, y, 0);
        return true;
    case SKILL_VOLCANO:
        Missiles_Place(cast->missiles, MISSILE_VOLCANO, hit, x, y, 0);
        return true;
    case SKILL_FIST_OF_THE_HEAVENS:
        Missiles_Place(cast->missiles, MISSILE_HEAVEN_BOLT, hit, x, y, 0);
        return true;
    case SKILL_POISON_CREEPER:
        Missiles_Shoot(cast->missiles, MISSILE_CREEPER, Skills_GetMissileCount(info, cast->level), WEB_ANGLE, hit,
                       cast->x, cast->y, x - cast->x, y - cast->y);
        return true;
    case SKILL_SHOCK_WEB:
        for (int i = 0; i < Skills_GetMissileCount(info, cast->level); i++) {
            const double angle  = i * WEB_ANGLE;
            const double radius = sqrt(i);
            Missiles_Place(cast->missiles, MISSILE_SHOCK_WEB, hit, x + (cos(angle) * radius), y + (sin(angle) * radius),
                           0);
        }
        return true;
    default:
        return false;
    }
}

void SkillEffects_ShootForAlly(Missiles *missiles, const AllyShot *shot) {
    static const struct {
        MissileKind kind;
        double      spread;
    } kinds[] = {
        [SUMMON_SHOT_FIRE]       = {MISSILE_FIRE_BOLT,        0          },
        [SUMMON_SHOT_COLD]       = {MISSILE_ICE_BOLT,         0          },
        [SUMMON_SHOT_LIGHTNING]  = {MISSILE_CHARGED_BOLT,     0          },
        [SUMMON_SHOT_POISON]     = {MISSILE_POISON_NOVA,      0          },
        [SUMMON_SHOT_BOLTS]      = {MISSILE_CHARGED_BOLT,     BOLT_SPREAD},
        [SUMMON_SHOT_BEAM]       = {MISSILE_LIGHTNING,        0          },
        [SUMMON_SHOT_FLAME]      = {MISSILE_INFERNO,          0.2        },
        [SUMMON_SHOT_FIREBALL]   = {MISSILE_FIRE_BALL,        0          },
        [SUMMON_SHOT_EXPLOSION]  = {MISSILE_CORPSE_EXPLOSION, 0          },
        [SUMMON_SHOT_ARROW]      = {MISSILE_ARROW,            0          },
        [SUMMON_SHOT_FIRE_ARROW] = {MISSILE_FIRE_ARROW,       0          },
        [SUMMON_SHOT_COLD_ARROW] = {MISSILE_COLD_ARROW,       0          }
    };
    const bool show = shot->kind == SUMMON_SHOT_EXPLOSION; // The damage was done already
    Missiles_Shoot(missiles, kinds[shot->kind].kind, shot->count, kinds[shot->kind].spread, show ? NULL : &shot->hit,
                   shot->x, shot->y, shot->direction_x, shot->direction_y);
}

void SkillEffects_FollowBlow(const SkillCast *cast, int target) {
    double x;
    double y;
    Hit    hit = cast->hit;
    hit.weapon = false;
    Monsters_GetPosition(cast->monsters, target, &x, &y);
    if (cast->info->id == SKILL_CHARGED_STRIKE) {
        Missiles_Shoot(cast->missiles, MISSILE_CHARGED_BOLT, hit.split, BOLT_SPREAD, &hit, x, y, x - cast->x,
                       y - cast->y);
    } else if (cast->info->id == SKILL_DRAGON_TAIL) {
        const double part      = Skills_GetValue(cast->info, 1, cast->level) / 100.0;
        hit.min[ELEMENT_FIRE] += cast->hit.fighter.min_damage * part;
        hit.max[ELEMENT_FIRE] += cast->hit.fighter.max_damage * part;
        Missiles_Place(cast->missiles, MISSILE_BIG_EXPLOSION, NULL, x, y, 0);
        Monsters_HitAll(cast->monsters, (Circle){x, y, FINISH_RADIUS}, NOBODY, &hit, cast->on_kill, cast->context);
    } else if (cast->info->id == SKILL_LIGHTNING_STRIKE) {
        Missiles_Shoot(cast->missiles, MISSILE_CHAIN_LIGHTNING, 1, 0, &hit, x, y, x - cast->x, y - cast->y);
    }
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
    case SKILL_WAR_CRY:
        SkillEffects__ShowRing(cast, MISSILE_WARCRY);
        Monsters_HitAll(cast->monsters, SkillEffects__GetCircle(cast->x, cast->y, WARCRY_RADIUS), NOBODY, &cast->hit,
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
    if (info->id == SKILL_PSYCHIC_HAMMER || info->id == SKILL_TELEKINESIS) {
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
        Monsters_HitAll(cast->monsters, circle, NOBODY, &cast->hit, cast->on_kill, cast->context);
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
    double x;
    double y;
    if (info->id == SKILL_POISON_EXPLOSION) {
        Monsters_GetPosition(cast->monsters, corpse, &x, &y);
        Missiles_Shoot(cast->missiles, MISSILE_CORPSE_EXPLOSION, 1, 0, NULL, x, y, 1, 0);
        Missiles_Shoot(cast->missiles, MISSILE_GAS_CLOUD, 1, 0, NULL, x, y, 1, 0);
        Monsters_HitAll(cast->monsters, SkillEffects__GetCircle(x, y, GAS_RADIUS), corpse, &cast->hit, cast->on_kill,
                        cast->context);
        return true;
    }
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
    case SKILL_KIND_PLACE:
        return SkillEffects__Place(cast);
    case SKILL_KIND_SHOT:
    case SKILL_KIND_THROW:
    case SKILL_KIND_MISSILE:
        return cast->info->id == SKILL_STRAFE ? SkillEffects__Strafe(cast) : SkillEffects__Shoot(cast);
    case SKILL_KIND_AREA:
        return SkillEffects__CastAround(cast);
    case SKILL_KIND_CURSE:
        return SkillEffects__Curse(cast);
    case SKILL_KIND_CORPSE:
        return SkillEffects__ExplodeCorpse(cast);
    case SKILL_KIND_SUMMON:
        return Monsters_Summon(cast->monsters, cast->summon,
                               (Circle){cast->target_x, cast->target_y, cast->summon->needs_corpse ? CORPSE_RADIUS : 0},
                               cast->hero);
    default:
        return false;
    }
}

void SkillEffects_Finish(const SkillCast *cast, const Skills *skills, const Fighter *hero, const SkillBonuses *bonuses,
                         int target) {
    double x;
    double y;
    Monsters_GetPosition(cast->monsters, target, &x, &y);
    for (int i = 0; i < skills->count; i++) {
        const SkillInfo *info   = &skills->infos[i];
        const int        power  = skills->powers[i];
        MissileKind      effect = NO_MISSILE;
        double           radius = FINISH_RADIUS;
        if (power == 0 || !Skills_IsMartialArt(info->id)) {
            continue;
        }
        Hit hit    = Skills_GetHit(info, Skills_GetLevel(skills, i), hero, bonuses);
        hit.weapon = false;
        switch (info->id) {
        case SKILL_FISTS_OF_FIRE:
            effect = MISSILE_BIG_EXPLOSION;
            if (power == 3) {
                Missiles_Place(cast->missiles, MISSILE_LOW_FIRE, &hit, x, y, 0);
            }
            break;
        case SKILL_CLAWS_OF_THUNDER:
            effect = MISSILE_THUNDER;
            radius = FINISH_RADIUS + power;
            if (power > 1) {
                Missiles_Shoot(cast->missiles, MISSILE_CHARGED_BOLT, power * 3, 2 * PI / (power * 3), &hit, x, y, 1, 0);
            }
            break;
        case SKILL_BLADES_OF_ICE:
            effect = MISSILE_FREEZE_EXPLOSION;
            radius = power == 1 ? SINGLE_RADIUS : info->parameters[power - 2];
            break;
        case SKILL_PHOENIX_STRIKE:
            radius = 0;
            if (power == 1) {
                Missiles_Place(cast->missiles, MISSILE_METEOR, &hit, x, y, 0);
            } else if (power == 2) {
                hit.jumps = PHOENIX_JUMPS;
                Missiles_Shoot(cast->missiles, MISSILE_CHAIN_LIGHTNING, 1, 0, &hit, cast->x, cast->y, x - cast->x,
                               y - cast->y);
            } else {
                const int count = info->parameters[4];
                Missiles_Shoot(cast->missiles, MISSILE_ICE_BOLT, count, 2 * PI / SDL_max(count, 1), &hit, x, y, 1, 0);
            }
            break;
        default: // The others make the blow itself stronger
            radius = 0;
            break;
        }
        if (radius > 0) {
            Missiles_Place(cast->missiles, effect, NULL, x, y, 0);
            Monsters_HitAll(cast->monsters, (Circle){x, y, radius}, NOBODY, &hit, cast->on_kill, cast->context);
        }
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
        return (int)Combat_Random(cast->random, 100) < Skills_GetPart(info, 3, cast->level) &&
               Monsters_TakeCorpse(cast->monsters, circle) != NOBODY;
    case SKILL_CARRION_VINE:
    case SKILL_SOLAR_CREEPER: {
        const int corpse = Monsters_TakeCorpse(cast->monsters, circle);
        double    x;
        double    y;
        if (corpse == NOBODY) {
            return 0;
        }
        Monsters_GetPosition(cast->monsters, corpse, &x, &y);
        Missiles_Place(cast->missiles, MISSILE_VINE, NULL, x, y, 0);
        return 1;
    }
    case SKILL_BLAZE:
        Missiles_Place(cast->missiles, MISSILE_WALL_FIRE, &pulse->hit, cast->x, cast->y, 0);
        return 0;
    case SKILL_ARMAGEDDON: {
        const double angle    = (int)Combat_Random(cast->random, 360) * PI / 180;
        const double distance = pulse->radius * sqrt((int)Combat_Random(cast->random, 100) / 100.0);
        Missiles_Place(cast->missiles, MISSILE_ARMAGEDDON_ROCK, &pulse->hit, cast->x + (cos(angle) * distance),
                       cast->y + (sin(angle) * distance), 0);
        return 0;
    }
    case SKILL_HURRICANE: {
        const double angle = (int)Combat_Random(cast->random, 360) * PI / 180;
        Missiles_Shoot(cast->missiles, MISSILE_HURRICANE, SWOOSH_COUNT, 2 * PI / SWOOSH_COUNT, NULL, cast->x, cast->y,
                       cos(angle), sin(angle));
        break;
    }
    default:
        break;
    }
    if (!pulse->single) {
        Monsters_HitAll(cast->monsters, circle, NOBODY, &pulse->hit, cast->on_kill, cast->context);
        return 0;
    }
    const int monster = Monsters_FindNear(cast->monsters, cast->x, cast->y, pulse->radius);
    if (monster != NOBODY) {
        double x;
        double y;
        Monsters_GetPosition(cast->monsters, monster, &x, &y);
        if (info->id == SKILL_THUNDER_STORM) {
            Missiles_Place(cast->missiles, MISSILE_THUNDER, NULL, x, y, 0);
        }
        Monsters_Hit(cast->monsters, monster, &pulse->hit);
        if (!Monsters_IsAlive(cast->monsters, monster)) {
            cast->on_kill(cast->context, monster);
        }
    }
    return 0;
}

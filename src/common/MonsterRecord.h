#ifndef ABYSS_MONSTER_RECORD_H
#define ABYSS_MONSTER_RECORD_H

#include "HeroLook.h"
#include "Message.h"

#define MONSTER_RECORD_MAX_INDEX 2048
#define MONSTER_RECORDS_A_TIME   120 // Fit into one message

// What the others have to know about a monster. Whoever controls a level sends those that have changed.
typedef struct MonsterRecord {
    uint16_t index; // The same on all computers, because they create the same monsters
    uint32_t x;     // In subtiles, times 256
    uint32_t y;
    uint8_t  state;
    uint8_t  mode; // Of the animation, see SessionPose
    bool     once;
    uint8_t  plays;
    uint16_t facing;
    uint16_t life; // 65535 is all of it
    uint8_t  curse;
    uint16_t curse_percent;
    uint8_t  aura;
    uint16_t aura_percent;
    bool     used;   // There is nothing left of the corpse
    bool     raised; // Nothing to gain from it
    bool     called; // Out of a grave, so it was not there at the beginning
    bool     chilled;
    uint32_t poison;      // The damage it still does, times 256
    uint16_t poison_time; // Milliseconds
} MonsterRecord;

void          MonsterRecord_Write(Message *message, const MonsterRecord *record);
MonsterRecord MonsterRecord_Read(Message *message);
bool          MonsterRecord_IsSame(const MonsterRecord *a, const MonsterRecord *b);

#define ALLY_RECORDS_MAX 24

// Somebody who fights for a hero, as the other players see it
typedef struct AllyRecord {
    uint16_t number; // Of its own as long as it is there
    uint16_t row;    // In the table of monsters
    uint8_t  variant;
    double   x; // In subtiles
    double   y;
    uint8_t  mode; // Of the animation, see SessionPose
    bool     once;
    uint8_t  plays;
    uint16_t facing;
    uint8_t  life;    // In percent
    bool     shadow;  // Looks like its hero
    bool     ignored; // Monsters do not attack it
    bool     dying;
    bool     dressed; // Wears what the look says
    HeroLook look;
    uint8_t  level;
    uint32_t defense;
    uint16_t thorns; // Damage to those who hit it
    uint16_t thorns_percent;
} AllyRecord;

void       AllyRecord_Write(Message *message, const AllyRecord *record);
AllyRecord AllyRecord_Read(Message *message);

typedef enum MonsterOrderType {
    MONSTER_ORDER_BLOW,
    MONSTER_ORDER_CURSE,
    MONSTER_ORDER_AURA,
    MONSTER_ORDER_SCARE,
    MONSTER_ORDER_DRAIN,
    MONSTER_ORDER_USE, // The corpse is gone
    MONSTER_ORDER_COUNT
} MonsterOrderType;

// What somebody does to monsters that another player controls. The damage is already certain.
typedef struct MonsterOrder {
    MonsterOrderType type;
    uint16_t         index; // Only for blows and corpses, the others have a circle
    double           x;     // The center of the circle, or where the blow comes from
    double           y;
    double           radius;
    uint8_t          curse;
    uint16_t         percent;
    uint32_t         time; // Milliseconds
    double           damage;
    double           poison; // All of it
    uint32_t         poison_time;
    uint32_t         chill;
    uint32_t         stun;
    double           push;
    uint32_t         convert_time;
} MonsterOrder;

void         MonsterOrder_Write(Message *message, const MonsterOrder *order);
MonsterOrder MonsterOrder_Read(Message *message); // Unknown types make the message broken

#endif // ABYSS_MONSTER_RECORD_H

#include "MonsterRecord.h"
#include <ctype.h>

enum RecordFlag { FLAG_ONCE = 1, FLAG_USED = 2, FLAG_RAISED = 4, FLAG_CALLED = 8, FLAG_CHILLED = 16 };

static uint32_t MonsterRecord__GetFlags(const MonsterRecord *record) {
    return (record->once ? FLAG_ONCE : 0U) | (record->used ? FLAG_USED : 0U) | (record->raised ? FLAG_RAISED : 0U) |
           (record->called ? FLAG_CALLED : 0U) | (record->chilled ? FLAG_CHILLED : 0U);
}

void MonsterRecord_Write(Message *message, const MonsterRecord *record) {
    Message_WriteU16(message, record->index);
    Message_WriteU32(message, record->x);
    Message_WriteU32(message, record->y);
    Message_WriteU8(message, record->state);
    Message_WriteU8(message, record->mode);
    Message_WriteU8(message, MonsterRecord__GetFlags(record));
    Message_WriteU8(message, record->plays);
    Message_WriteU16(message, record->facing);
    Message_WriteU16(message, record->life);
    Message_WriteU8(message, record->curse);
    Message_WriteU16(message, record->curse_percent);
    Message_WriteU8(message, record->aura);
    Message_WriteU16(message, record->aura_percent);
    Message_WriteU32(message, record->poison);
    Message_WriteU16(message, record->poison_time);
}

MonsterRecord MonsterRecord_Read(Message *message) {
    MonsterRecord result = {0};
    result.index         = Message_ReadU16(message);
    result.x             = Message_ReadU32(message);
    result.y             = Message_ReadU32(message);
    result.state         = Message_ReadU8(message);
    result.mode          = Message_ReadU8(message);
    const uint8_t flags  = Message_ReadU8(message);
    result.plays         = Message_ReadU8(message);
    result.facing        = Message_ReadU16(message);
    result.life          = Message_ReadU16(message);
    result.curse         = Message_ReadU8(message);
    result.curse_percent = Message_ReadU16(message);
    result.aura          = Message_ReadU8(message);
    result.aura_percent  = Message_ReadU16(message);
    result.poison        = Message_ReadU32(message);
    result.poison_time   = Message_ReadU16(message);
    result.once          = (flags & FLAG_ONCE) != 0;
    result.used          = (flags & FLAG_USED) != 0;
    result.raised        = (flags & FLAG_RAISED) != 0;
    result.called        = (flags & FLAG_CALLED) != 0;
    result.chilled       = (flags & FLAG_CHILLED) != 0;
    if (result.index >= MONSTER_RECORD_MAX_INDEX) {
        message->broken = true;
        result.index    = 0;
    }
    return result;
}

bool MonsterRecord_IsSame(const MonsterRecord *a, const MonsterRecord *b) {
    return a->index == b->index && a->x == b->x && a->y == b->y && a->state == b->state && a->mode == b->mode &&
           a->plays == b->plays && a->facing == b->facing && a->life == b->life && a->curse == b->curse &&
           a->curse_percent == b->curse_percent && a->aura == b->aura && a->aura_percent == b->aura_percent &&
           a->poison == b->poison && a->poison_time == b->poison_time &&
           MonsterRecord__GetFlags(a) == MonsterRecord__GetFlags(b);
}

enum AllyFlag { ALLY_ONCE = 1, ALLY_SHADOW = 2, ALLY_IGNORED = 4, ALLY_DYING = 8, ALLY_DRESSED = 16 };

void AllyRecord_Write(Message *message, const AllyRecord *record) {
    Message_WriteU16(message, record->number);
    Message_WriteU16(message, record->row);
    Message_WriteU8(message, record->variant);
    Message_WritePosition(message, record->x);
    Message_WritePosition(message, record->y);
    Message_WriteU8(message, record->mode);
    Message_WriteU8(message, (record->once ? ALLY_ONCE : 0U) | (record->shadow ? ALLY_SHADOW : 0U) |
                                 (record->ignored ? ALLY_IGNORED : 0U) | (record->dying ? ALLY_DYING : 0U) |
                                 (record->dressed ? ALLY_DRESSED : 0U));
    Message_WriteU8(message, record->plays);
    Message_WriteU16(message, record->facing);
    Message_WriteU8(message, record->life);
    Message_WriteU8(message, record->level);
    Message_WriteU32(message, record->defense);
    Message_WriteU16(message, record->thorns);
    Message_WriteU16(message, record->thorns_percent);
    for (int i = 0; i < BODY_PART_COUNT && record->dressed; i++) {
        Message_WriteText(message, record->look.parts[i]);
    }
}

AllyRecord AllyRecord_Read(Message *message) {
    AllyRecord result     = {0};
    result.number         = Message_ReadU16(message);
    result.row            = Message_ReadU16(message);
    result.variant        = Message_ReadU8(message);
    result.x              = Message_ReadPosition(message);
    result.y              = Message_ReadPosition(message);
    result.mode           = Message_ReadU8(message);
    const uint8_t flags   = Message_ReadU8(message);
    result.plays          = Message_ReadU8(message);
    result.facing         = Message_ReadU16(message);
    result.life           = Message_ReadU8(message);
    result.level          = Message_ReadU8(message);
    result.defense        = Message_ReadU32(message) & 0xFFFFFF;
    result.thorns         = Message_ReadU16(message);
    result.thorns_percent = Message_ReadU16(message);
    result.once           = (flags & ALLY_ONCE) != 0;
    result.shadow         = (flags & ALLY_SHADOW) != 0;
    result.ignored        = (flags & ALLY_IGNORED) != 0;
    result.dying          = (flags & ALLY_DYING) != 0;
    result.dressed        = (flags & ALLY_DRESSED) != 0;
    for (int i = 0; i < BODY_PART_COUNT && result.dressed; i++) {
        Message_ReadText(message, result.look.parts[i], sizeof(result.look.parts[i]));
        for (const char *ch = result.look.parts[i]; *ch != '\0'; ch++) { // They become parts of file names
            message->broken = message->broken || !isalnum((unsigned char)*ch);
        }
    }
    return result;
}

void MonsterOrder_Write(Message *message, const MonsterOrder *order) {
    Message_WriteU8(message, order->type);
    Message_WriteU16(message, order->index);
    Message_WritePosition(message, order->x);
    Message_WritePosition(message, order->y);
    Message_WritePosition(message, order->radius);
    Message_WriteU8(message, order->curse);
    Message_WriteU16(message, order->percent);
    Message_WriteU32(message, order->time);
    Message_WritePosition(message, order->damage);
    Message_WritePosition(message, order->poison);
    Message_WriteU32(message, order->poison_time);
    Message_WriteU32(message, order->chill);
    Message_WriteU32(message, order->stun);
    Message_WritePosition(message, order->push);
    Message_WriteU32(message, order->convert_time);
}

MonsterOrder MonsterOrder_Read(Message *message) {
    MonsterOrder  result = {0};
    const uint8_t type   = Message_ReadU8(message);
    result.index         = Message_ReadU16(message);
    result.x             = Message_ReadPosition(message);
    result.y             = Message_ReadPosition(message);
    result.radius        = Message_ReadPosition(message);
    result.curse         = Message_ReadU8(message);
    result.percent       = Message_ReadU16(message);
    result.time          = Message_ReadU32(message);
    result.damage        = Message_ReadPosition(message);
    result.poison        = Message_ReadPosition(message);
    result.poison_time   = Message_ReadU32(message);
    result.chill         = Message_ReadU32(message);
    result.stun          = Message_ReadU32(message);
    result.push          = Message_ReadPosition(message);
    result.convert_time  = Message_ReadU32(message);
    result.type          = type < MONSTER_ORDER_COUNT ? (MonsterOrderType)type : MONSTER_ORDER_BLOW;
    message->broken      = message->broken || type >= MONSTER_ORDER_COUNT;
    return result;
}

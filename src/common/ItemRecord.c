#include "ItemRecord.h"
#include <ctype.h>

#define MAX_QUANTITY 100000000
#define MAX_WEAR     100000
#define MAX_CHARGES  1000

static uint32_t ItemRecord__Clamp(int value, int limit) {
    return value < 0 ? 0 : (uint32_t)(value > limit ? limit : value);
}

void ItemRecord_Write(Message *message, const ItemRecord *record) {
    const HeroItem *item = &record->item;
    Message_WriteU32(message, record->id);
    Message_WriteU16(message, record->x);
    Message_WriteU16(message, record->y);
    Message_WriteText(message, item->code);
    Message_WriteU32(message, ItemRecord__Clamp(item->quantity, MAX_QUANTITY));
    Message_WriteU8(message, item->quality);
    Message_WriteU8(message, item->unidentified);
    Message_WriteU8(message, item->grade);
    Message_WriteU8(message, item->ethereal);
    Message_WriteText(message, item->maker);
    Message_WriteText(message, item->title);
    Message_WriteU32(message, (uint32_t)item->origin);
    Message_WriteU8(message, ItemRecord__Clamp(item->required_level, HERO_LEVEL_MAX));
    Message_WriteU32(message, ItemRecord__Clamp(item->wear, MAX_WEAR));
    Message_WriteU8(message, (uint32_t)item->socket_count);
    Message_WriteU8(message, (uint32_t)item->gem_count);
    for (int i = 0; i < item->gem_count; i++) {
        Message_WriteText(message, item->gems[i]);
    }
    Message_WriteU16(message, ItemRecord__Clamp(item->charge_skill, UINT16_MAX));
    Message_WriteU8(message, ItemRecord__Clamp(item->charge_level, HERO_LEVEL_MAX));
    Message_WriteU16(message, ItemRecord__Clamp(item->charges, MAX_CHARGES));
    Message_WriteU16(message, ItemRecord__Clamp(item->max_charges, MAX_CHARGES));
    Message_WriteU8(message, (uint32_t)item->property_count);
    for (int i = 0; i < item->property_count; i++) {
        Message_WriteU16(message, item->properties[i].stat);
        Message_WriteU32(message, (uint32_t)item->properties[i].value);
        Message_WriteU32(message, (uint32_t)item->properties[i].param);
    }
}

static bool ItemRecord__IsCode(const char *text) {
    const char *ch = text;
    while (isalnum((unsigned char)*ch)) {
        ch++;
    }
    return *ch == '\0' && ch != text;
}

// Items are saved as lines of a file, so there must be no others hidden in the title
static bool ItemRecord__IsTitle(const char *text) {
    while (*text != '\0' && !iscntrl((unsigned char)*text)) {
        text++;
    }
    return *text == '\0';
}

ItemRecord ItemRecord_Read(Message *message) {
    ItemRecord result = {.id = Message_ReadU32(message)};
    HeroItem  *item   = &result.item;
    result.x          = Message_ReadU16(message);
    result.y          = Message_ReadU16(message);
    Message_ReadText(message, item->code, sizeof(item->code));
    const uint32_t quantity = Message_ReadU32(message);
    const uint8_t  quality  = Message_ReadU8(message);
    item->unidentified      = Message_ReadU8(message) != 0;
    const uint8_t grade     = Message_ReadU8(message);
    item->ethereal          = Message_ReadU8(message) != 0;
    Message_ReadText(message, item->maker, sizeof(item->maker));
    Message_ReadText(message, item->title, sizeof(item->title));
    item->origin         = (int)Message_ReadU32(message);
    item->required_level = Message_ReadU8(message);
    const uint32_t wear  = Message_ReadU32(message);
    item->socket_count   = Message_ReadU8(message);
    item->gem_count      = Message_ReadU8(message);
    bool valid = ItemRecord__IsCode(item->code) && ItemRecord__IsTitle(item->title) && quantity <= MAX_QUANTITY &&
                 quality < ITEM_QUALITY_COUNT && grade < ITEM_GRADE_COUNT &&
                 (item->maker[0] == '\0' || HeroSave_IsNameValid(item->maker)) &&
                 item->required_level <= HERO_LEVEL_MAX && wear <= MAX_WEAR && item->socket_count <= ITEM_SOCKETS_MAX &&
                 item->gem_count <= item->socket_count && item->origin >= 0;
    item->quantity = (int)quantity;
    item->quality  = valid ? (ItemQuality)quality : ITEM_QUALITY_NORMAL;
    item->grade    = valid ? (ItemGrade)grade : ITEM_GRADE_NORMAL;
    item->wear     = (int)wear;
    for (int i = 0; valid && i < item->gem_count; i++) {
        Message_ReadText(message, item->gems[i], sizeof(item->gems[i]));
        valid = ItemRecord__IsCode(item->gems[i]);
    }
    item->charge_skill   = Message_ReadU16(message);
    item->charge_level   = Message_ReadU8(message);
    item->charges        = Message_ReadU16(message);
    item->max_charges    = Message_ReadU16(message);
    item->property_count = Message_ReadU8(message);
    valid                = valid && item->property_count <= ITEM_PROPERTIES_MAX &&
            (item->charge_skill == 0 || (item->charge_level > 0 && item->charge_level <= ITEM_CHARGE_LEVEL_MAX)) &&
            item->charges <= item->max_charges && item->max_charges <= MAX_CHARGES;
    for (int i = 0; valid && i < item->property_count; i++) {
        const uint16_t stat       = Message_ReadU16(message);
        item->properties[i].value = (int)Message_ReadU32(message);
        item->properties[i].param = (int)Message_ReadU32(message);
        valid                     = stat < ITEM_STAT_COUNT && item->properties[i].value >= -ITEM_VALUE_MAX &&
                item->properties[i].value <= ITEM_VALUE_MAX && item->properties[i].param >= 0 &&
                item->properties[i].param <= ITEM_VALUE_MAX;
        item->properties[i].stat = valid ? (ItemStat)stat : (ItemStat)0;
    }
    if (!valid || message->broken) {
        message->broken = true;
        return (ItemRecord){0};
    }
    return result;
}

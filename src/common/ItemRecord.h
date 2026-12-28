#ifndef ABYSS_ITEM_RECORD_H
#define ABYSS_ITEM_RECORD_H

#include "HeroSave.h"
#include "Message.h"

// Something that lies on the ground, for all players in the area
typedef struct ItemRecord {
    uint32_t id; // Given by the host
    uint16_t x;  // In subtiles
    uint16_t y;
    HeroItem item;
} ItemRecord;

void ItemRecord_Write(Message *message, const ItemRecord *record);

// Contents that cannot be right, or that a hero could not be loaded with again, make the message broken. The code may
// still be unknown.
ItemRecord ItemRecord_Read(Message *message);

#endif // ABYSS_ITEM_RECORD_H

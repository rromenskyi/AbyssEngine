#ifndef ABYSS_DCC_H
#define ABYSS_DCC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct DCCFrame {
    int32_t  left; // Position of the image relative to the origin of the character
    int32_t  top;
    int32_t  width;
    int32_t  height;
    uint8_t *pixels; // Palette indices, zero is transparent
} DCCFrame;

typedef struct DCCDirection {
    uint32_t  frame_count;
    DCCFrame *frames;
} DCCDirection;

// Decodes a single direction of an animation. Returns NULL if the data is not valid or has no such direction.
// The data is not referenced after the call.
uint32_t      DCC_GetDirectionCount(const uint8_t *data, size_t size); // Zero if the data is invalid
DCCDirection *DCC_DecodeDirection(const uint8_t *data, size_t size, uint32_t direction);
void          DCC_DestroyDirection(DCCDirection **direction);

#endif // ABYSS_DCC_H

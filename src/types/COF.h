#ifndef ABYSS_COF_H
#define ABYSS_COF_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define COF_MAX_LAYERS  16
#define COF_EFFECT_GLOW 3   // The image is added to what is behind it
#define COF_FULL_SPEED  256 // One frame per game tick

// Describes how the animations of the body parts are put together
typedef struct COF {
    uint32_t layer_count;
    uint32_t frame_count;
    uint32_t direction_count;
    uint32_t speed;
    uint32_t action_frame; // When an attack hits
    struct {
        uint8_t part;
        bool    transparent;
        uint8_t effect; // Only used if transparent
        char    weapon_class[4];
    } layers[COF_MAX_LAYERS];
    uint8_t *order; // Body parts from back to front for each frame of each direction. The directions go around in a
                    // circle, unlike those of the images
} COF;

// Returns NULL if the data is not valid. The data is not referenced after the call.
COF           *COF_Parse(const uint8_t *data, size_t size);
void           COF_Destroy(COF **cof);
const uint8_t *COF_GetOrder(const COF *cof, uint32_t direction, uint32_t frame); // Has layer_count entries

#endif // ABYSS_COF_H

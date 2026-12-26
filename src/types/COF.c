#include "COF.h"
#include <stdlib.h>
#include <string.h>

#define HEADER_SIZE 28
#define LAYER_SIZE  9

COF *COF_Parse(const uint8_t *data, size_t size) {
    if (size < HEADER_SIZE) {
        return NULL;
    }
    const size_t layers     = data[0];
    const size_t frames     = data[1];
    const size_t directions = data[2];
    const size_t order      = HEADER_SIZE + (layers * LAYER_SIZE) + frames; // Each frame has an event in between
    const size_t order_size = layers * frames * directions;
    if (layers > COF_MAX_LAYERS || order_size == 0 || size < order || size - order < order_size) {
        return NULL;
    }

    COF *result = calloc(1, sizeof(COF));
    if (result == NULL) {
        return NULL;
    }
    result->order = malloc(order_size);
    if (result->order == NULL) {
        free(result);
        return NULL;
    }
    memcpy(result->order, data + order, order_size);
    result->layer_count     = (uint32_t)layers;
    result->frame_count     = (uint32_t)frames;
    result->direction_count = (uint32_t)directions;
    result->speed           = (uint32_t)data[24] | (uint32_t)data[25] << 8;
    result->action_frame    = (uint32_t)frames / 2;
    for (size_t i = 0; i < frames; i++) {
        if (data[order - frames + i] != 0) {
            result->action_frame = (uint32_t)i;
            break;
        }
    }
    for (size_t i = 0; i < layers; i++) {
        const uint8_t *layer          = data + HEADER_SIZE + (i * LAYER_SIZE);
        result->layers[i].part        = layer[0];
        result->layers[i].transparent = layer[3] != 0;
        result->layers[i].effect      = layer[4];
        memcpy(result->layers[i].weapon_class, layer + 5, 3);
    }
    return result;
}

void COF_Destroy(COF **cof) {
    if (*cof == NULL) {
        return;
    }
    free((*cof)->order);
    free(*cof);
    *cof = NULL;
}

const uint8_t *COF_GetOrder(const COF *cof, uint32_t direction, uint32_t frame) {
    return cof->order + ((((size_t)direction * cof->frame_count) + frame) * cof->layer_count);
}

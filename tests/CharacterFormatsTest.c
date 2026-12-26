#undef NDEBUG
#include "../src/types/COF.h"
#include "../src/types/DCC.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

static uint8_t buffer[512];
static size_t  bit_position;

static void add_bits(uint32_t value, int count) {
    for (int i = 0; i < count; i++, bit_position++) {
        buffer[bit_position / 8] |= (uint8_t)(((value >> i) & 1) << (bit_position % 8));
    }
}

// Parses a copy of the exact size, so that the address sanitizer catches reads past the end
static DCCDirection *decode(size_t size, uint32_t direction) {
    uint8_t *copy = malloc(size + (size == 0));
    assert(copy != NULL);
    memcpy(copy, buffer, size);
    DCCDirection *result = DCC_DecodeDirection(copy, size, direction);
    free(copy);
    return result;
}

static void test_dcc(void) {
    memset(buffer, 0, sizeof(buffer));
    bit_position = 0;
    add_bits(0x74, 8);
    add_bits(6, 8);
    add_bits(1, 8);  // Directions
    add_bits(2, 32); // Frames
    add_bits(1, 32);
    add_bits(0, 32);
    add_bits(19, 32); // Offset of the direction

    add_bits(0, 32);
    add_bits(0, 2); // Neither equal cells nor raw pixels
    const uint32_t field_sizes[] = {0, 4, 4, 4, 4, 0, 0}; // The code 4 stands for 6 bits
    for (int i = 0; i < 7; i++) {
        add_bits(field_sizes[i], 4);
    }
    for (int i = 0; i < 2; i++) {
        add_bits(4, 6);
        add_bits(4, 6);
        add_bits(0x3F, 6); // -1
        add_bits(3, 6);
        add_bits(0, 1);
    }
    add_bits(4, 20); // Length of the pixel masks
    for (int i = 0; i < 256; i++) {
        add_bits(i == 0 || i == 10 || i == 20, 1);
    }
    add_bits(0, 4); // The second frame keeps the colors of the first one
    add_bits(1, 4); // Color 1, color 2 and the end of the list
    add_bits(1, 4);
    add_bits(0, 4);
    for (uint32_t i = 0; i < 16; i++) {
        add_bits(i % 4, 2);
    }
    add_bits(0, 32);

    const size_t  size = (bit_position + 7) / 8;
    DCCDirection *dcc  = decode(size, 0);
    assert(dcc != NULL && dcc->frame_count == 2);
    const DCCFrame *frame = &dcc->frames[0];
    assert(frame->left == -1 && frame->top == 0 && frame->width == 4 && frame->height == 4);
    for (int i = 0; i < 16; i++) {
        const uint8_t expected[] = {20, 10, 0, 0};
        assert(frame->pixels[i] == expected[i % 4]);
        assert(dcc->frames[1].pixels[i] == 20);
    }
    DCC_DestroyDirection(&dcc);
    assert(dcc == NULL);

    assert(decode(size, 1) == NULL);
    for (size_t i = 0; i < size; i++) {
        assert(decode(i, 0) == NULL);
    }

    // Damaged files may decode to anything, but must not crash
    for (size_t i = 0; i < size * 8; i++) {
        buffer[i / 8] ^= (uint8_t)(1 << (i % 8));
        dcc            = decode(size, 0);
        DCC_DestroyDirection(&dcc);
        buffer[i / 8] ^= (uint8_t)(1 << (i % 8));
    }
}

static void test_cof(void) {
    uint8_t      data[28 + 18 + 2 + 4] = {2, 2, 1};
    const size_t size                  = sizeof(data);
    data[24]                           = 0;
    data[25]                           = 1;
    data[28]                           = 5;
    memcpy(data + 33, "HTH", 4);
    data[37] = 1;
    memcpy(data + 42, "1HS", 4);
    data[47]              = 1; // The second frame hits
    const uint8_t order[] = {5, 1, 1, 5};
    memcpy(data + 48, order, sizeof(order));

    COF *cof = COF_Parse(data, size);
    assert(cof != NULL && cof->layer_count == 2 && cof->frame_count == 2 && cof->direction_count == 1);
    assert(cof->action_frame == 1);
    assert(cof->speed == COF_FULL_SPEED && cof->layers[0].part == 5 && cof->layers[1].part == 1);
    assert(strcmp(cof->layers[1].weapon_class, "1HS") == 0);
    assert(memcmp(COF_GetOrder(cof, 0, 1), order + 2, 2) == 0);
    COF_Destroy(&cof);
    assert(cof == NULL);

    for (size_t i = 0; i < size; i++) {
        assert(COF_Parse(data, i) == NULL);
    }
    data[0] = COF_MAX_LAYERS + 1;
    assert(COF_Parse(data, size) == NULL);
}

int main(void) {
    test_dcc();
    test_cof();
    return 0;
}

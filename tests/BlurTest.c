#undef NDEBUG
#include "../src/util/Blur.h"
#include <assert.h>
#include <string.h>

int main(void) {
    // A plain image does not change, not even at the border
    uint32_t plain[9];
    for (int i = 0; i < 9; i++) {
        plain[i] = 0x336699FF;
    }
    Blur_Apply(plain, 3, 3, 1, false);
    for (int i = 0; i < 9; i++) {
        assert(plain[i] == 0x336699FF);
    }

    // Details become softer
    uint32_t dot[9];
    for (int i = 0; i < 9; i++) {
        dot[i] = i == 4 ? 0xFFFFFFFF : 0x000000FF;
    }
    uint32_t half[9];
    memcpy(half, dot, sizeof(dot));
    Blur_Apply(dot, 3, 3, 1, false);
    assert(dot[4] == 0x3F3F3FFF);
    assert((dot[0] >> 24) > 0 && (dot[0] >> 24) < (dot[1] >> 24));
    Blur_Apply(half, 3, 3, 0.5F, false);
    assert(half[4] > dot[4] && half[4] < 0xFFFFFFFF);
    memcpy(half, dot, sizeof(dot));
    Blur_Apply(half, 3, 3, 0, false);
    assert(memcmp(half, dot, sizeof(dot)) == 0);

    // Transparent pixels stay transparent and do not darken others
    uint32_t edge[3] = {0, 0xFF0000FF, 0xFF0000FF};
    Blur_Apply(edge, 3, 1, 1, false);
    assert(edge[0] == 0 && edge[1] == 0xFF0000FF && edge[2] == 0xFF0000FF);
    Blur_Apply(edge, 3, 1, 1, true);
    assert(edge[0] == 0 && edge[1] >> 8 == 0xFF0000 && (edge[1] & 0xFF) > 0 && (edge[1] & 0xFF) < 0xFF);

    Blur_Apply(NULL, 0, 0, 1, true);
    return 0;
}

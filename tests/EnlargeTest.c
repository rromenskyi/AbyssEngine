#undef NDEBUG
#include "../src/util/Enlarge.h"
#include <assert.h>
#include <stdlib.h>

#define SIZE 12

static uint32_t image[SIZE * SIZE];
static uint32_t large[SIZE * SIZE * 4];

static int red(int x, int y) { return (int)(large[(y * SIZE * 2) + x] >> 24); }
static int alpha(int x, int y) { return (int)(large[(y * SIZE * 2) + x] & 0xFF); }

int main(void) {
    // A single color stays what it is, also at the edges
    for (int i = 0; i < SIZE * SIZE; i++) {
        image[i] = 0x204060FFU;
    }
    for (int soft = 0; soft < 2; soft++) {
        assert(Enlarge_Double(image, SIZE, SIZE, soft == 1, large));
        assert(large[(SIZE * SIZE * 2) + SIZE] == 0x204060FFU);
        assert(large[0] == 0x204060FFU || soft == 1);
    }

    // A straight line between dark and bright stays sharp, nothing gets darker or brighter than before
    for (int i = 0; i < SIZE * SIZE; i++) {
        image[i] = i % SIZE < SIZE / 2 ? 0x101010FFU : 0xF0F0F0FFU;
    }
    assert(Enlarge_Double(image, SIZE, SIZE, false, large));
    assert(red(SIZE - 4, SIZE) < 0x18 && red(SIZE + 3, SIZE) > 0xE8);
    for (int x = 1; x < SIZE * 2; x++) {
        assert(red(x, SIZE) >= red(x - 1, SIZE) && red(x, SIZE) >= 0x10 && red(x, SIZE) <= 0xF0);
    }

    // The colors behind transparent pixels do not matter, and two images that fit together still do
    static uint32_t other[SIZE * SIZE * 4];
    for (int half = 0; half < 2; half++) {
        for (int i = 0; i < SIZE * SIZE; i++) {
            const bool inside = (i % SIZE) + (i / SIZE * 2) < SIZE + 3;
            image[i]          = inside == (half == 0) ? 0x804020FFU : 0xFF00FF00U;
        }
        assert(Enlarge_Double(image, SIZE, SIZE, false, half == 0 ? other : large));
    }
    for (int i = 0; i < SIZE * SIZE * 4; i++) {
        assert(((other[i] & 0xFF) == 0xFF) != ((large[i] & 0xFF) == 0xFF)); // Neither gaps nor pixels in both
        assert(large[i] == 0 || large[i] == 0x804020FFU);
    }

    for (int i = 0; i < SIZE * SIZE; i++) {
        image[i] = i % SIZE + (i / SIZE) < SIZE ? 0x804020FFU : 0xFF00FF00U;
    }
    // Soft ones get values in between, but not far away from the outline
    int between = 0;
    assert(Enlarge_Double(image, SIZE, SIZE, true, large));
    for (int i = 0; i < SIZE * SIZE * 4; i++) {
        const int x     = i % (SIZE * 2);
        const int y     = i / (SIZE * 2);
        const int away  = abs(x + y - (SIZE * 2));
        between        += alpha(x, y) > 0 && alpha(x, y) < 0xFF;
        assert(alpha(x, y) == 0 || red(x, y) == 0x80);
        assert(away < 5 || x < 3 || y < 3 || x > (SIZE * 2) - 4 || y > (SIZE * 2) - 4 ||
               alpha(x, y) == (x + y < SIZE * 2 ? 0xFF : 0));
    }
    assert(between > SIZE);
    return 0;
}

#undef NDEBUG
#include "../src/common/Flight.h"
#include <assert.h>
#include <math.h>

static int count_steps(Flight *flight, const PathGrid *grid) {
    int result = 0;
    while (Flight_Move(flight, grid, 0.25)) {
        result++;
        assert(result < 1000);
    }
    return result;
}

int main(void) {
    static uint8_t blocked[20 * 20];
    const PathGrid grid = {20, 20, blocked};
    blocked[(5 * 20) + 10] = 1;

    // Ends at the wall, but not next to it
    Flight flight = Flight_Start(2.5, 5.5, 7, 0, 100);
    count_steps(&flight, &grid);
    assert(flight.x > 9.7 && flight.x < 10 && flight.y == 5.5);
    flight = Flight_Start(2.5, 6.5, 7, 0, 100);
    count_steps(&flight, &grid);
    assert(flight.x > 19.7 && flight.x < 20); // The edge of the grid

    // Ends when the range is used up, in any direction
    flight = Flight_Start(10.5, 10.5, -3, -4, 5);
    assert(count_steps(&flight, &grid) == 20);
    assert(fabs(flight.x - 7.5) < 1e-9 && fabs(flight.y - 6.5) < 1e-9);
    assert(!Flight_Move(&flight, &grid, 1));

    // No direction at all must not break anything
    flight = Flight_Start(1.5, 1.5, 0, 0, 1);
    assert(count_steps(&flight, &grid) == 4 && flight.x == 2.5);
    return 0;
}

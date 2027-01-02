#undef NDEBUG
#include "../src/common/Regions.h"
#include <assert.h>
#include <stddef.h>

int main(void) {
    int passes = 0;
    for (int level = 0; level < 200; level++) {
        const Region *region = Regions_Find(level);
        assert(region != NULL && (region->level == level || region->level == 0));
        for (int i = 0; i < WILDERNESS_MAX_PASSES; i++) {
            if (region->passes[i] != 0) {
                assert(Regions_FindPass(level, region->passes[i]) == i);
                assert(Regions_FindPass(region->passes[i], level) >= 0); // Nobody gets lost behind a pass
                passes++;
            }
        }
        assert(Regions_FindPass(level, 0) == -1 && Regions_FindPass(level, 199) == -1);
    }
    assert(passes == 52);
    assert(Regions_GetEdge(27, 1)->side == WILDERNESS_NORTH && Regions_GetEdge(27, 2) == NULL);
    assert(Regions_GetEdge(2, 0) == NULL && Regions_GetEdge(27, -1) == NULL);
    return 0;
}

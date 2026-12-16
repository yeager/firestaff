#include "theron_v1_source_plane_mask.h"

#include <assert.h>
#include <stdint.h>

int main(void) {
    theron_v1_source_plane_mask(0, 0u, 0u);
    for (unsigned int old = 0u; old < 256u; ++old)
        for (unsigned int mask = 0u; mask < 256u; ++mask)
            for (unsigned int color = 0u; color < 16u; ++color) {
                uint8_t planes[4], original[4];
                for (unsigned int p = 0u; p < 4u; ++p)
                    original[p] = planes[p] = (uint8_t)(old ^ (p * 0x55u));
                theron_v1_source_plane_mask(planes, (uint8_t)mask, (uint8_t)color);
                for (unsigned int p = 0u; p < 4u; ++p)
                    for (unsigned int bit = 0u; bit < 8u; ++bit) {
                        unsigned int expected = (mask & (1u << bit))
                            ? ((color >> p) & 1u) : ((original[p] >> bit) & 1u);
                        assert(((planes[p] >> bit) & 1u) == expected);
                    }
            }
    return 0;
}

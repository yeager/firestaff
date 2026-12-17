#include "dm2_v1_caii_alloc_pc34_compat.h"

#include <stdio.h>

int main(void)
{
    uint8_t map = 0u, x = 0u, y = 0u;
    const uint16_t packed = (uint16_t)((17u << 10) | (19u << 5) | 7u);

    if (!dm2_v1_caii_decode_ax3(packed, &map, &x, &y) ||
        map != 17u || x != 7u || y != 19u) {
        fputs("FAIL: CAII Ax3 target decode\n", stderr);
        return 1;
    }
    if (!dm2_v1_caii_decode_ax3_on_map(packed, 17u, &x, &y) ||
        x != 7u || y != 19u ||
        dm2_v1_caii_decode_ax3_on_map(packed, 18u, &x, &y)) {
        fputs("FAIL: CAII Ax3 active-map admission\n", stderr);
        return 1;
    }
    if (dm2_v1_caii_decode_ax3(0xffffu, &map, &x, &y)) {
        fputs("FAIL: CAII Ax3 Invalid sentinel\n", stderr);
        return 1;
    }
    if (dm2_v1_caii_decode_ax3(packed, NULL, &x, &y)) {
        fputs("FAIL: CAII Ax3 missing output\n", stderr);
        return 1;
    }
    puts("PASS: CAII Ax3 target map/X/Y and invalid sentinel");
    return 0;
}

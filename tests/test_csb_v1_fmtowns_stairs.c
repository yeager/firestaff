#include "csb_v1_fmtowns_stairs.h"

#include <stdio.h>
#include <string.h>

static void put16(uint8_t *p, unsigned value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

static int check_side_origins(void)
{
    /* Two C696 ranges, C003/C004 and C826..C833. The side zones
     * alternate left/right alignment, independently of the bitmap bank. */
    uint8_t layout[92];
    memset(layout, 0, sizeof(layout));
    put16(layout, 0xfc0d); put16(layout + 2, 2);
    put16(layout + 4, 3); put16(layout + 6, 4);
    put16(layout + 8, 826); put16(layout + 10, 833);
    put16(layout + 12, 9); put16(layout + 16, 224); put16(layout + 18, 136);
    put16(layout + 20, 1); put16(layout + 22, 3);
    for (int i = 0; i < 8; ++i) {
        uint8_t *record = layout + 28 + i * 8;
        put16(record, (i & 1) ? 12 : 11); put16(record + 2, 4);
        put16(record + 4, (i & 1) ? (unsigned)-5 : 5);
        put16(record + 6, 20 + i);
    }
    for (int bank = 0; bank < 4; ++bank) {
        for (int i = 0; i < 8; ++i) {
            int x = -1, y = -1, graphic = 108 + bank * 40 + 14 + i / 2;
            if (!csb_v1_fmtowns_stairs_side_origin(layout, sizeof(layout), bank,
                    graphic, 826 + i, 32, 16, &x, &y) ||
                x != ((i & 1) ? 187 : 5) || y != 20 + i ||
                csb_v1_fmtowns_stairs_side_origin(layout, sizeof(layout), bank,
                    graphic + 1, 826 + i, 32, 16, &x, &y)) {
                fprintf(stderr, "FAIL: F31 side stairs bank %d zone %d\n", bank, 826 + i);
                return 0;
            }
        }
    }
    {
        int x, y;
        if (csb_v1_fmtowns_stairs_side_origin(layout, sizeof(layout) - 1, 0,
                122, 826, 32, 16, &x, &y) ||
            csb_v1_fmtowns_stairs_side_origin(layout, sizeof(layout), 0,
                122, 825, 32, 16, &x, &y)) return 0;
    }
    return 1;
}

static int check(int wall_set, int requested, unsigned int expected)
{
    unsigned int actual = 0u;
    if (!csb_v1_fmtowns_stairs_graphic_index(wall_set, requested, &actual) ||
        actual != expected) {
        fprintf(stderr, "FAIL: wallset %d graphic %d -> %u (expected %u)\n",
                wall_set, requested, actual, expected);
        return 0;
    }
    return 1;
}

int main(void)
{
    unsigned int untouched = 99u;
    if (!check(0, 108, 108u) || !check(0, 125, 125u) ||
        !check(1, 108, 148u) || !check(1, 125, 165u) ||
        !check(15, 125, 725u) ||
        csb_v1_fmtowns_stairs_graphic_index(0, 107, &untouched) ||
        untouched != 0u ||
        csb_v1_fmtowns_stairs_graphic_index(0, 126, &untouched) ||
        csb_v1_fmtowns_stairs_graphic_index(16, 108, &untouched) ||
        csb_v1_fmtowns_stairs_graphic_index(0, 108, NULL)) {
        fprintf(stderr, "FAIL: F31 M645/M647 stair mapping\n");
        return 1;
    }
    if (!check_side_origins()) return 1;
    puts("PASS: F31 Towns stairs map into the active M647 wall-set bank");
    return 0;
}

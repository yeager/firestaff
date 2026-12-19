#include "csb_v1_boot.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
    static CSB_V1_BootProfile profile;
    static CSB_V1_DungeonData dungeon;
    static uint8_t raw[] = {0x28};
    static const struct {
        CSB_V1_VariantId variant;
        int expected;
    } cases[] = {
        {CSB_V1_VARIANT_AMIGA31_EN, 5},
        {CSB_V1_VARIANT_AMIGA31_MULTI, 5},
        {CSB_V1_VARIANT_AMIGA35_EN, 5},
        {CSB_V1_VARIANT_AMIGA35_MULTI, 5},
        {CSB_V1_VARIANT_ST20_EN, 5},
        {CSB_V1_VARIANT_ST21_EN, 5},
        {CSB_V1_VARIANT_FMTOWNS_EN, 1},
        {CSB_V1_VARIANT_FMTOWNS_JA, 1}
    };
    memset(&profile, 0, sizeof(profile));
    memset(&dungeon, 0, sizeof(dungeon));
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.square_bytes = 1;
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 1;
    dungeon.map_random_floor_ornament_count[0] = 12;
    dungeon.ornament_random_seed = 58;
    profile.runtime.dungeon_handle = &dungeon;

    /* Independent F0169 arithmetic for a=2000, b=3002, seed=58.
     * The 16-bit result is index 4, the 32-bit result is index 0. */
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        profile.variant_id = cases[i].variant;
        int got = csb_v1_boot_floor_ornament_ordinal_pc34(&profile, 0, 0);
        if (got != cases[i].expected) {
            fprintf(stderr, "variant %d got %d expected %d\n",
                    (int)profile.variant_id, got, cases[i].expected);
            return 1;
        }
    }
    dungeon.map_random_floor_ornament_count[0] = 4;
    profile.variant_id = CSB_V1_VARIANT_AMIGA31_EN;
    if (csb_v1_boot_floor_ornament_ordinal_pc34(&profile, 0, 0) != 0)
        return 1;
    raw[0] = 0x20;
    if (csb_v1_boot_floor_ornament_ordinal_pc34(&profile, 0, 0) != 0)
        return 1;
    puts("CSB boot F0170 Amiga/Atari/F31 arithmetic: ok");
    return 0;
}

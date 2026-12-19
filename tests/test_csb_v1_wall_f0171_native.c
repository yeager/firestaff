#include "csb_v1_inscription_presentation.h"
#include "dm1_v1_viewport_wall_ornament_ordinal_pc34_compat.h"
#include <stdio.h>
#include <string.h>

int main(void)
{
    static CSB_V1_RuntimeProfile runtime;
    static CSB_V1_DungeonData dungeon;
    static uint8_t raw[] = {0x0f, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
    static const CSB_V1_VariantId variants[] = {
        CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
        CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_AMIGA35_MULTI,
        CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN,
        CSB_V1_VARIANT_FMTOWNS_EN, CSB_V1_VARIANT_FMTOWNS_JA
    };
    static const int faces[] = {
        DM1_V1_VIEW_WALL_D1L_RIGHT_PC34,
        DM1_V1_VIEW_WALL_D1C_FRONT_PC34,
        DM1_V1_VIEW_WALL_D1R_LEFT_PC34
    };
    /* Independent F0171 vectors for (x,y)=(0,0), map 0,
     * size 1x1, seed 25680. Entries correspond to absolute wall cells
     * 0..3, with global ornament IDs starting at 4. */
    static const int expected16[] = {15, 12, 7, 5};
    static const int expected32[] = {0, 14, 11, 9};
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.square_bytes = 1;
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 1;
    dungeon.map_wall_ornament_count[0] = 12;
    dungeon.map_random_wall_ornament_count[0] = 12;
    dungeon.ornament_random_seed = 25680;
    runtime.dungeon_handle = &dungeon;
    for (unsigned i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        runtime.variant_id = variants[i];
        for (int direction = 0; direction < 4; ++direction) {
            runtime.party_dir = direction;
            for (unsigned face = 0; face < 3; ++face) {
                int lines = -1;
                int got = csb_v1_wall_aspect_inscription_ordinal_callback(
                    &runtime, 0, 0, faces[face], &lines);
                int cell = (direction + (int)face + 1) & 3;
                int expected = i < 6 ? expected16[cell] : expected32[cell];
                if (got != expected || lines != 0) {
                    fprintf(stderr, "variant %d direction %d face %u got %d expected %d\n",
                            (int)runtime.variant_id, direction, face, got, expected);
                    return 1;
                }
            }
        }
    }
    puts("CSB native F0171 wall faces: ok");
    return 0;
}

#include "csb_v1_atari_st_wall_ornament_data.h"
#include "csb_v1_graphics_atari_st_loader_pc34_compat.h"
#include "firestaff/dm1/v1/G0206_pc34_compat.h"
#include "firestaff/dm1/v1/G0207_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : getenv("FIRESTAFF_CSB_ATARI_GRAPHICS");
    CSB_AtariStLoader loader;
    unsigned char c558[4720];
    size_t matches = 0;
    size_t match_offset = 0;

    if (!path || !path[0]) return 77;
    csb_atari_st_graphics_loader_init(&loader);
    if (!csb_atari_st_graphics_loader_open(&loader, path) ||
        loader.item_count != 563u ||
        loader.items[558u].decompressed_size != sizeof(c558) ||
        csb_atari_st_graphics_loader_read_item(&loader, 558u, c558,
            sizeof(c558)) != sizeof(c558)) {
        fprintf(stderr, "cannot read original Atari C558\n");
        csb_atari_st_graphics_loader_close(&loader);
        return 1;
    }
    csb_atari_st_graphics_loader_close(&loader);

    /* ReDMCSB DUNVIEW.C:1061's MEDIA353 initializer excludes S20/S21.
     * The Atari G0205 data is resident in authentic GRAPHICS.DAT C558.
     * Require the complete 8x13x6 table, including D2R X1=147, to occur
     * exactly once at its observed item offset. */
    for (size_t i = 0; i + sizeof(csb_atari_st_g0205) <= sizeof(c558); ++i) {
        if (memcmp(c558 + i, csb_atari_st_g0205,
                   sizeof(csb_atari_st_g0205)) == 0) {
            ++matches;
            match_offset = i;
        }
    }
    if (matches != 1u || match_offset != 2410u) {
        fprintf(stderr, "Atari C558 G0205 mismatch: matches=%zu offset=%zu\n",
                matches, match_offset);
        return 2;
    }
    /* Atari C558 retains the source G0199/G0198 palette values in units
     * of ten; the native header stores color indices after division by ten.
     * G0194's sixty selectors follow the palette data unchanged. */
    for (size_t i = 0; i < sizeof(csb_atari_st_g0198_d3); ++i)
        if (c558[3106u + i] != csb_atari_st_g0198_d3[i] * 10u ||
            c558[3090u + i] != csb_atari_st_g0199_d2[i] * 10u) {
            fprintf(stderr, "Atari C558 ornament palette mismatch at %zu\n", i);
            return 3;
        }
    if (memcmp(c558 + 3146u, csb_atari_st_g0194,
               sizeof(csb_atari_st_g0194)) != 0) {
        fprintf(stderr, "Atari C558 G0194 selector mismatch\n");
        return 4;
    }
    /* ReDMCSB DUNVIEW.C G0206/G0207 are shared with the existing DM1
     * coordinate readers. Lock both complete tables to the Atari C558
     * source bytes before asserting their visible blit geometry. */
    if (memcmp(c558 + 2248u, dm1_v1_g0206_table_pc34(),
               DM1_V1_G0206_PC34_COMPAT_SIZE) != 0) {
        fprintf(stderr, "Atari C558 G0206 floor coordinate mismatch\n");
        return 5;
    }
    if (memcmp(c558 + 2176u, dm1_v1_g0207_table_pc34(),
               DM1_V1_G0207_PC34_COMPAT_SIZE) != 0) {
        fprintf(stderr, "Atari C558 G0207 door coordinate mismatch\n");
        return 6;
    }
    /* ReDMCSB DUNVIEW.C MEDIA009 G0195/G0196 select the floor and door
     * coordinate sets. They precede the G0198/G0199 palettes in C558. */
    {
        static const unsigned char floor_sets[9] =
            {0, 0, 0, 0, 2, 0, 0, 2, 0};
        static const unsigned char door_sets[12] =
            {0, 1, 1, 1, 0, 2, 3, 1, 2, 2, 1, 1};
        if (memcmp(c558 + 3136u, floor_sets, sizeof(floor_sets)) != 0) {
            fprintf(stderr, "Atari C558 G0195 floor selector mismatch\n");
            return 7;
        }
        if (memcmp(c558 + 3124u, door_sets, sizeof(door_sets)) != 0) {
            fprintf(stderr, "Atari C558 G0196 door selector mismatch\n");
            return 8;
        }
    }
    puts("Atari C558 wall, floor and door ornament tables match original bytes");
    return 0;
}

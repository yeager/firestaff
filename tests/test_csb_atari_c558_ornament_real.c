#include "csb_v1_atari_st_wall_ornament_data.h"
#include "csb_v1_graphics_atari_st_loader_pc34_compat.h"
#include "firestaff/dm1/v1/G0206_pc34_compat.h"
#include "firestaff/dm1/v1/G0207_pc34_compat.h"
#include "firestaff/dm1/v1/G0208_pc34_compat.h"
#include "firestaff/dm1/v1/G0200_pc34_compat.h"
#include "firestaff/dm1/v1/G0201_pc34_compat.h"
#include "csb_v1_atari_st_ornament_selectors.h"
#include "csb_v1_csbwin_viewport_graphics_map.h"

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
    /* ReDMCSB DUNVIEW.C:1210-1216 G0208 gives all four switch blit
     * rectangles used by F0110. The source bytes precede G0207 in C558. */
    if (memcmp(c558 + 2152u, dm1_v1_g0208_table_pc34(),
               DM1_V1_G0208_PC34_COMPAT_SIZE) != 0) {
        fprintf(stderr, "Atari C558 G0208 button coordinate mismatch\n");
        return 9;
    }
    /* ReDMCSB DUNVIEW.C:1032-1045 G0200/G0201 supply the D3/D2 door
     * ornament palette reduction used by F0109. C558 stores G0201
     * before G0200, with each original color index multiplied by ten. */
    for (size_t i = 0; i < 16u; ++i)
        if (c558[3074u + i] != dm1_v1_g0200_get_pc34((int)i) * 10u ||
            c558[3058u + i] != dm1_v1_g0201_get_pc34((int)i) * 10u) {
            fprintf(stderr, "Atari C558 G0200/G0201 palette mismatch at %zu\n", i);
            return 10;
        }
    /* ReDMCSB DUNVIEW.C:793-802 G0191 is the nine-view bitmap increment
     * table consumed by F0108. The production layout decoder copies it
     * from this C558 offset, so lock that offset to the Atari source. */
    {
        static const unsigned char g0191[9] = {0, 1, 0, 2, 3, 2, 4, 5, 4};
        if (memcmp(c558 + CSB_V1_CSBWIN_LAYOUT_022E_RELATIVE_CELL_INCREMENT_OFFSET,
                   g0191, sizeof(g0191)) != 0) {
            fprintf(stderr, "Atari C558 G0191 floor bitmap increment mismatch\n");
            return 11;
        }
    }
    /* ReDMCSB DUNVIEW.C MEDIA009 G0195/G0196 select the floor and door
     * coordinate sets. They precede the G0198/G0199 palettes in C558. */
    {
        if (memcmp(c558 + 3136u, csb_atari_st_g0195_floor_sets,
                   sizeof(csb_atari_st_g0195_floor_sets)) != 0) {
            fprintf(stderr, "Atari C558 G0195 floor selector mismatch\n");
            return 7;
        }
        if (memcmp(c558 + 3124u, csb_atari_st_g0196_door_sets,
                   sizeof(csb_atari_st_g0196_door_sets)) != 0) {
            fprintf(stderr, "Atari C558 G0196 door selector mismatch\n");
            return 8;
        }
    }
    puts("Atari C558 wall, floor and door ornament tables match original bytes");
    return 0;
}

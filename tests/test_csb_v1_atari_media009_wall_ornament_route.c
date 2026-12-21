#include "csb_v1_atari_media009_wall_ornament_route.h"
#include "csb_v1_atari_st_wall_ornament_data.h"
int main(void)
{
    /* Original ST20/ST21 C558 G0205, including native source byte widths.
     * Set 5 D2R starts at 147 in the binary, despite 148 in DUNVIEW.C. */
    {
        static const unsigned char expected[][8] = {
            { 5, 6, 147, 157, 34, 56, 8, 23 },
            { 7, 2, 0, 83, 25, 75, 48, 51 },
            { 7, 3, 74, 149, 25, 75, 48, 51 },
            { 7, 4, 139, 223, 25, 75, 48, 51 }
        };
        for (unsigned i = 0; i < sizeof(expected)/sizeof(expected[0]); ++i)
            for (unsigned j = 0; j < 6; ++j)
                if (csb_atari_st_g0205[expected[i][0]][expected[i][1]][j] !=
                    expected[i][j+2]) return 8;
    }
    /* ST20/ST21 C558 G0198, normalized from native color values / 10. */
    {
        static const unsigned char expected[16] = {
            0, 0, 12, 3, 4, 3, 0, 6, 3, 9, 10, 11, 0, 2, 0, 13
        };
        for (unsigned i = 0; i < 16; ++i)
            if (csb_atari_st_g0198_d3[i] != expected[i]) return 9;
    }
    /* DUNVIEW.C G0199, Atari MEDIA379, including the final implicit zero. */
    {
        static const unsigned char expected[16] = {
            0, 12, 1, 3, 4, 3, 6, 7, 5, 9, 10, 11, 0, 2, 14, 13
        };
        for (unsigned i = 0; i < 16; ++i)
            if (csb_atari_st_g0199_d2[i] != expected[i]) return 10;
    }
    /* F0172: all physical walls and only closed fake walls accept
     * explicit wall ornaments. Other square types must remain excluded. */
    for (int square = 0; square < 256; ++square) {
        int type = square >> 5;
        int expected_wall = type == 0 || (type == 6 && !(square & 4));
        if (csb_v1_atari_media009_wall_ornament_square(square) != expected_wall)
            return 3;
    }
    if (csb_v1_atari_media009_wall_ornament_square(-1) ||
        csb_v1_atari_media009_wall_ornament_square(256)) return 4;
    /* F0172 broadcasts bit 3 on closed fake walls. F0171 removes
     * alcoves there and outside the map, but retains other ornaments. */
    for (int square = 0; square < 256; ++square) {
        for (unsigned mask = 1; mask <= 8; mask <<= 1) {
            int type = square >> 5;
            int expected = type == 0 ? (square & mask) != 0 :
                type == 6 && !(square & 4) && (square & 8);
            if (!!csb_v1_atari_media009_random_wall_allowed(square, mask) !=
                !!expected) return 5;
        }
    }
    if (!csb_v1_atari_media009_random_wall_visible(0xd8, 0, 0) ||
        csb_v1_atari_media009_random_wall_visible(0xd8, 0, 1) ||
        csb_v1_atari_media009_random_wall_visible(0xd8, 1, 1) ||
        csb_v1_atari_media009_random_wall_visible(0, 1, 1) ||
        !csb_v1_atari_media009_random_wall_visible(0, 0, 1) ||
        !csb_v1_atari_media009_random_wall_visible(0, 1, 0)) return 6;
    static const unsigned char expected[13][3] = {
        {10,0,0},{11,0,1},{12,1,0},{12,1,0},{12,1,0},
        {10,0,0},{11,0,1},{12,1,0},{12,1,0},{12,1,0},
        {10,0,0},{12,1,0},{12,1,0}
    };
    for (unsigned i=0; i<13; ++i) {
        CSB_V1_AtariWallOrnamentRoute r =
            csb_v1_atari_media009_wall_ornament_route(i, 0);
        if (r.source_view != expected[i][0] ||
            r.bitmap_increment != expected[i][1] ||
            r.flip_horizontal != expected[i][2]) return 1;
    }
    for (unsigned i=0; i<16; ++i) {
        if (csb_v1_atari_media009_wall_updates_click_zone(i) !=
            (i >= 10 && i <= 12)) return 4;
    }
    for (unsigned i=10; i<=12; ++i) {
        CSB_V1_AtariWallOrnamentRoute r =
            csb_v1_atari_media009_wall_ornament_route(i, 1);
        if (r.source_view != i || r.bitmap_increment != 0 ||
            r.flip_horizontal != (i == 11) ||
            r.presentation != (i == 12 ? 2 : 1)) return 2;
    }
    /* C026 crop, C01 transparency, destination box and stride. */
    {
        unsigned char atlas[260 * 87], view[230 * 136];
        for (unsigned i = 0; i < sizeof(atlas); ++i) atlas[i] = 1;
        for (unsigned i = 0; i < sizeof(view); ++i) view[i] = 7;
        atlas[58 * 260 + 224] = 3;
        atlas[86 * 260 + 255] = 10;
        if (csb_v1_atari_st_f0107_wall_portrait_blit(
                23, atlas, 256, 87, 260, view, 224, 136, 230) != 2 ||
            view[35 * 230 + 96] != 3 || view[63 * 230 + 127] != 10 ||
            view[35 * 230 + 97] != 7 || view[35 * 230 + 224] != 7 ||
            csb_v1_atari_st_f0107_wall_portrait_blit(
                24, atlas, 256, 87, 260, view, 224, 136, 230) != 0)
            return 7;
    }
    return 0;
}

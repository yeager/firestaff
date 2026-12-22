#ifndef CSB_V1_ATARI_MEDIA009_WALL_ORNAMENT_ROUTE_H
#define CSB_V1_ATARI_MEDIA009_WALL_ORNAMENT_ROUTE_H
#include "csb_v1_atari_f0115_creature_plan.h"
typedef struct {
    unsigned char source_view;
    unsigned char bitmap_increment;
    unsigned char flip_horizontal;
    unsigned char presentation; /* 0 shrink, 1 native bitmap, 2 front patch and text */
} CSB_V1_AtariWallOrnamentRoute;

/* DUNGEON.C F0172 treats closed fake walls as walls for ornaments. */
static inline int csb_v1_atari_media009_wall_ornament_square(int square)
{
    if (square < 0 || square > 255) return 0;
    return (square >> 5) == 0 ||
        ((square >> 5) == 6 && !(square & 4));
}

/* MEDIA020 F0172 passes the fake-wall bit 3 to every face.
 * F0171 suppresses only alcoves on fake walls and outside the map. */
static inline int csb_v1_atari_media009_random_wall_allowed(int square,
                                                             unsigned face_mask)
{
    if (!csb_v1_atari_media009_wall_ornament_square(square)) return 0;
    return (square >> 5) == 6 ? (square & 8) != 0 :
                               ((unsigned)square & face_mask) != 0;
}

static inline int csb_v1_atari_media009_random_wall_visible(
    int square, int outside_map, int is_alcove)
{
    return !is_alcove || ((square >> 5) != 6 && !outside_map);
}

/* DUNVIEW.C F0107 MEDIA009: C05 and facing flags are written only
 * within the D1C branch. D1C inscriptions jump to T0107031 first. */
static inline int csb_v1_atari_media009_wall_updates_click_zone(
    unsigned view, int inscription)
{
    return view == 12u && !inscription;
}

/* Atari ST S20/S21 uses F0107 MEDIA009. DUNVIEW.C 3862-3880 replaces
 * C3_Y2 with the absolute G0204 bottom coordinate for 1-3 lines.
 * F0132 draws the resulting inclusive box. */
static inline unsigned csb_v1_atari_f0107_inscription_height(
    unsigned view, unsigned lines, unsigned top, unsigned zone_height)
{
    static const unsigned char group[12] = {0,0,1,1,1,2,2,3,3,3,4,4};
    static const unsigned char bottom[15] = {
        45,48,53, 43,49,56, 42,49,56, 46,53,63, 46,57,68
    };
    unsigned requested;
    if (view >= 12u || lines < 1u || lines > 3u) return zone_height;
    requested = bottom[group[view] * 3u + lines - 1u];
    requested = requested < top ? 0u : requested - top + 1u;
    return requested < zone_height ? requested : zone_height;
}

/* ReDMCSB DUNVIEW.C F0107:3608,3722-3724,3755-3766,3906-3907:
 * MEDIA009 D1 views use native bitmaps; D1R_LEFT flips its side bitmap
 * with F0099. Farther views derive scaled bitmaps with G0198/G0199. */
static inline CSB_V1_AtariWallOrnamentRoute
csb_v1_atari_media009_wall_ornament_route(unsigned view, int inscription)
{
    static const CSB_V1_AtariWallOrnamentRoute routes[13] = {
        {10,0,0,0},{11,0,1,0},{12,1,0,0},{12,1,0,0},{12,1,0,0},
        {10,0,0,0},{11,0,1,0},{12,1,0,0},{12,1,0,0},{12,1,0,0},
        {10,0,0,1},{11,0,1,1},{12,1,0,1}
    };
    CSB_V1_AtariWallOrnamentRoute empty = {0,0,0,0};
    if (inscription && view >= 10 && view <= 12) {
        CSB_V1_AtariWallOrnamentRoute native = {
            (unsigned char)view, 0, (unsigned char)(view == 11),
            (unsigned char)(view == 12 ? 2 : 1)
        };
        return native;
    }
    return view < 13 ? routes[view] : empty;
}
/* F0129 samples the derived bitmap before F0099 flips its output.
 * F0132 can subsequently clip the signed source X. */
static inline int csb_v1_atari_media009_wall_sample(
    unsigned source_size, unsigned destination_size, unsigned pixel, int flip)
{
    if (!destination_size || pixel >= destination_size) return -1;
    return csb_v1_atari_f0115_scaled_pixel(source_size, destination_size,
        flip ? destination_size - 1u - pixel : pixel);
}
/* F0107 MEDIA009: C026 is 8 portraits across, 32x29 each. The native
 * C558 G0109 box is 96..127,35..63; C01 is transparent. */
static inline int csb_v1_atari_st_f0107_wall_portrait_blit(
    int index, const unsigned char *atlas, int aw, int ah, int as,
    unsigned char *view, int vw, int vh, int vs)
{
    int x, y, written = 0;
    if (!atlas || !view || index < 0 || index >= 24 || aw < 256 || ah < 87 ||
        as < aw || vw < 128 || vw > 224 || vh < 64 || vh > 136 || vs < vw)
        return 0;
    for (y = 0; y < 29; ++y) {
        for (x = 0; x < 32; ++x) {
            unsigned char pixel = atlas[((index >> 3) * 29 + y) * as +
                                        (index & 7) * 32 + x];
            if (pixel == 1) continue;
            view[(35 + y) * vs + 96 + x] = pixel;
            ++written;
        }
    }
    return written;
}
#endif

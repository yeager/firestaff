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

/* F0107 updates C05 and the facing flags only for D1 wall views.
 * D1C inscriptions take an earlier return path. */
static inline int csb_v1_atari_media009_wall_updates_click_zone(unsigned view)
{
    return view >= 10u && view <= 12u;
}

/* DUNVIEW.C F0107 MEDIA009 non-inscription branch. D1R_LEFT is
 * routed to the front bitmap even though its destination is a side view. */
static inline CSB_V1_AtariWallOrnamentRoute
csb_v1_atari_media009_wall_ornament_route(unsigned view, int inscription)
{
    static const CSB_V1_AtariWallOrnamentRoute routes[13] = {
        {10,0,0,0},{11,0,1,0},{12,1,0,0},{12,1,0,0},{12,1,0,0},
        {10,0,0,0},{11,0,1,0},{12,1,0,0},{12,1,0,0},{12,1,0,0},
        {10,0,0,0},{12,1,0,0},{12,1,0,0}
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
#endif

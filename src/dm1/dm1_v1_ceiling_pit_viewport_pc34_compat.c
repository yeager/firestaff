#include "dm1_v1_ceiling_pit_viewport_pc34_compat.h"

#include <stddef.h>

#include "firestaff/dm1/v1/G0152_pc34_compat.h"
#include "firestaff/dm1/v1/G0153_pc34_compat.h"
#include "firestaff/dm1/v1/G0154_pc34_compat.h"
#include "firestaff/dm1/v1/G0155_pc34_compat.h"
#include "firestaff/dm1/v1/G0156_pc34_compat.h"
#include "firestaff/dm1/v1/G0157_pc34_compat.h"
#include "firestaff/dm1/v1/G0158_pc34_compat.h"
#include "firestaff/dm1/v1/G0159_pc34_compat.h"
#include "firestaff/dm1/v1/G0160_pc34_compat.h"


/* ReDMCSB DUNVIEW.C:568-570, Graphic558 frame format:
 * { X1, X2, Y1, Y2, ByteWidth, Height, 0, 0 }.  F0112:4341-4470
 * delegates to F0104/F0105, which skip C10 transparent pixels while blitting
 * the selected ceiling-pit bitmap into the frame/zone rectangle. */
static const DM1V1CeilingPitViewportRectPc34 s_d2l = {0, 19, 80, 5};
static const DM1V1CeilingPitViewportRectPc34 s_d2c = {64, 19, 96, 5};
static const DM1V1CeilingPitViewportRectPc34 s_d2r = {144, 19, 80, 5};
static const DM1V1CeilingPitViewportRectPc34 s_d1l = {0, 8, 64, 9};
static const DM1V1CeilingPitViewportRectPc34 s_d1c = {32, 8, 160, 9};
static const DM1V1CeilingPitViewportRectPc34 s_d1r = {160, 8, 64, 9};
static const DM1V1CeilingPitViewportRectPc34 s_d0l = {0, 0, 16, 4};
static const DM1V1CeilingPitViewportRectPc34 s_d0c = {16, 0, 192, 4};
static const DM1V1CeilingPitViewportRectPc34 s_d0r = {208, 0, 16, 4};

int dm1_v1_ceiling_pit_native_pc34_route(
    int relForward, int relSide, DM1V1CeilingPitNativeRoutePc34 *out)
{
    /* ReDMCSB DUNVIEW.C F0112 and its D2/D1/D0 callers select MEDIA720
     * C064..C069 and C864..C872 for I34E. C696 records 864..872
     * anchor left/center/right at y=19/8/0 in the 224x136 viewport.
     * Widths and heights are the native GRAPHICS.DAT bitmap dimensions. */
    static const DM1V1CeilingPitNativeRoutePc34 routes[3][3] = {
        {{64, 864, 0, {0, 19, 70, 5}}, {65, 865, 0, {67, 19, 90, 5}},
         {64, 866, 1, {154, 19, 70, 5}}},
        {{66, 867, 0, {0, 8, 52, 9}}, {67, 868, 0, {42, 8, 140, 9}},
         {66, 869, 1, {172, 8, 52, 9}}},
        {{68, 870, 0, {0, 0, 16, 4}}, {69, 871, 0, {27, 0, 170, 4}},
         {68, 872, 1, {208, 0, 16, 4}}}
    };
    if (!out || relForward < 0 || relForward > 2 || relSide < -1 || relSide > 1)
        return 0;
    *out = routes[2 - relForward][relSide + 1];
    return 1;
}

const int *dm1_v1_ceiling_pit_media009_frame_pc34(int relForward, int relSide)
{
    typedef const int *(*FrameGetter)(void);
    static const FrameGetter frames[3][3] = {
        {dm1_v1_g0152_table_pc34, dm1_v1_g0153_table_pc34, dm1_v1_g0154_table_pc34},
        {dm1_v1_g0155_table_pc34, dm1_v1_g0156_table_pc34, dm1_v1_g0157_table_pc34},
        {dm1_v1_g0158_table_pc34, dm1_v1_g0159_table_pc34, dm1_v1_g0160_table_pc34}
    };
    if (relForward < 0 || relForward > 2 || relSide < -1 || relSide > 1)
        return NULL;
    return frames[2 - relForward][relSide + 1]();
}

static int graphic_is_d2l(int graphic)
{
    return graphic == DM1_V1_GRAPHIC_CEILING_PIT_D2L_PC34 ||
           graphic == DM1_V1_GRAPHIC_CEILING_PIT_D2L_I34E;
}

static int graphic_is_d2c(int graphic)
{
    return graphic == DM1_V1_GRAPHIC_CEILING_PIT_D2C_PC34 ||
           graphic == DM1_V1_GRAPHIC_CEILING_PIT_D2C_I34E;
}

static int graphic_is_d1l(int graphic)
{
    return graphic == DM1_V1_GRAPHIC_CEILING_PIT_D1L_PC34 ||
           graphic == DM1_V1_GRAPHIC_CEILING_PIT_D1L_I34E;
}

static int graphic_is_d1c(int graphic)
{
    return graphic == DM1_V1_GRAPHIC_CEILING_PIT_D1C_PC34 ||
           graphic == DM1_V1_GRAPHIC_CEILING_PIT_D1C_I34E;
}

static int graphic_is_d0l(int graphic)
{
    return graphic == DM1_V1_GRAPHIC_CEILING_PIT_D0L_PC34 ||
           graphic == DM1_V1_GRAPHIC_CEILING_PIT_D0L_I34E;
}

static int graphic_is_d0c(int graphic)
{
    return graphic == DM1_V1_GRAPHIC_CEILING_PIT_D0C_PC34 ||
           graphic == DM1_V1_GRAPHIC_CEILING_PIT_D0C_I34E;
}

const DM1V1CeilingPitViewportRectPc34 *
dm1_v1_ceiling_pit_viewport_rect_for_profile_pc34(int media_profile,
                                                   int ceiling_pit_graphic,
                                                   int zone,
                                                   int parity_flag)
{
    if (media_profile == DM1_V1_CEILING_PIT_PROFILE_PC34) {
        if (zone == DM1_V1_ZONE_CEILING_PIT_D2L_PC34 &&
            ceiling_pit_graphic == DM1_V1_GRAPHIC_CEILING_PIT_D2L_PC34 && !parity_flag)
            return &s_d2l;
        if (zone == DM1_V1_ZONE_CEILING_PIT_D2C_PC34 &&
            ceiling_pit_graphic == DM1_V1_GRAPHIC_CEILING_PIT_D2C_PC34)
            return &s_d2c;
        if (zone == DM1_V1_ZONE_CEILING_PIT_D2R_PC34 &&
            ceiling_pit_graphic == DM1_V1_GRAPHIC_CEILING_PIT_D2L_PC34 && parity_flag)
            return &s_d2r;
        if (zone == DM1_V1_ZONE_CEILING_PIT_D1L_PC34 &&
            ceiling_pit_graphic == DM1_V1_GRAPHIC_CEILING_PIT_D1L_PC34)
            return &s_d1l;
        if (zone == DM1_V1_ZONE_CEILING_PIT_D1C_PC34 &&
            ceiling_pit_graphic == DM1_V1_GRAPHIC_CEILING_PIT_D1C_PC34)
            return &s_d1c;
        if (zone == DM1_V1_ZONE_CEILING_PIT_D1R_PC34 &&
            ceiling_pit_graphic == DM1_V1_GRAPHIC_CEILING_PIT_D1L_PC34 && parity_flag)
            return &s_d1r;
        if (zone == DM1_V1_ZONE_CEILING_PIT_D0L_PC34 &&
            ceiling_pit_graphic == DM1_V1_GRAPHIC_CEILING_PIT_D0L_PC34)
            return &s_d0l;
        if (zone == DM1_V1_ZONE_CEILING_PIT_D0C_PC34 &&
            ceiling_pit_graphic == DM1_V1_GRAPHIC_CEILING_PIT_D0C_PC34)
            return &s_d0c;
        if (zone == DM1_V1_ZONE_CEILING_PIT_D0R_PC34 &&
            ceiling_pit_graphic == DM1_V1_GRAPHIC_CEILING_PIT_D0L_PC34 && parity_flag)
            return &s_d0r;
        return NULL;
    }
    if (media_profile != DM1_V1_CEILING_PIT_PROFILE_I34E) return NULL;
    if (zone == DM1_V1_ZONE_CEILING_PIT_D2L_I34E && graphic_is_d2l(ceiling_pit_graphic) && !parity_flag) {
        return &s_d2l;
    }
    if (zone == DM1_V1_ZONE_CEILING_PIT_D2C_I34E && graphic_is_d2c(ceiling_pit_graphic)) {
        return &s_d2c;
    }
    if (zone == DM1_V1_ZONE_CEILING_PIT_D2R_I34E && graphic_is_d2l(ceiling_pit_graphic) && parity_flag) {
        return &s_d2r;
    }
    if (zone == DM1_V1_ZONE_CEILING_PIT_D1L_I34E && graphic_is_d1l(ceiling_pit_graphic)) {
        return &s_d1l;
    }
    if (zone == DM1_V1_ZONE_CEILING_PIT_D1C_I34E && graphic_is_d1c(ceiling_pit_graphic)) {
        return &s_d1c;
    }
    if (zone == DM1_V1_ZONE_CEILING_PIT_D1R_I34E && graphic_is_d1l(ceiling_pit_graphic) && parity_flag) {
        return &s_d1r;
    }
    if (zone == DM1_V1_ZONE_CEILING_PIT_D0L_I34E && graphic_is_d0l(ceiling_pit_graphic)) {
        return &s_d0l;
    }
    if (zone == DM1_V1_ZONE_CEILING_PIT_D0C_I34E && graphic_is_d0c(ceiling_pit_graphic)) {
        return &s_d0c;
    }
    if (zone == DM1_V1_ZONE_CEILING_PIT_D0R_I34E && graphic_is_d0l(ceiling_pit_graphic) && parity_flag) {
        return &s_d0r;
    }
    return NULL;
}

const DM1V1CeilingPitViewportRectPc34 *
dm1_v1_ceiling_pit_viewport_rect_pc34(int ceiling_pit_graphic,
                                      int zone,
                                      int parity_flag)
{
    /* Preserve the prior D2-only auto-detection contract. D1/D0 requires
     * explicit profile selection because their ids overlap with D2. */
    if ((zone == DM1_V1_ZONE_CEILING_PIT_D2L_PC34 && graphic_is_d2l(ceiling_pit_graphic) && !parity_flag) ||
        (zone == DM1_V1_ZONE_CEILING_PIT_D2L_I34E && graphic_is_d2l(ceiling_pit_graphic) && !parity_flag))
        return &s_d2l;
    if ((zone == DM1_V1_ZONE_CEILING_PIT_D2C_PC34 && graphic_is_d2c(ceiling_pit_graphic)) ||
        (zone == DM1_V1_ZONE_CEILING_PIT_D2C_I34E && graphic_is_d2c(ceiling_pit_graphic)))
        return &s_d2c;
    if ((zone == DM1_V1_ZONE_CEILING_PIT_D2R_PC34 && graphic_is_d2l(ceiling_pit_graphic) && parity_flag) ||
        (zone == DM1_V1_ZONE_CEILING_PIT_D2R_I34E && graphic_is_d2l(ceiling_pit_graphic) && parity_flag))
        return &s_d2r;
    return NULL;
}

int dm1_v1_ceiling_pit_viewport_draw_pc34(int ceiling_pit_graphic,
                                          int zone,
                                          int map_x,
                                          int map_y,
                                          int parity_flag,
                                          unsigned char *dest,
                                          int dest_width,
                                          int dest_height,
                                          int dest_stride,
                                          const unsigned char *source,
                                          int source_width,
                                          int source_height)
{
    const DM1V1CeilingPitViewportRectPc34 *rect;
    int writes = 0;
    int y;

    (void)map_x;
    (void)map_y;

    rect = dm1_v1_ceiling_pit_viewport_rect_pc34(ceiling_pit_graphic, zone, parity_flag);
    if (!rect || !dest || !source || dest_width <= 0 || dest_height <= 0 ||
        dest_stride < dest_width || source_width <= 0 || source_height <= 0) {
        return 0;
    }

    for (y = 0; y < rect->height && y < source_height; ++y) {
        int dest_y = rect->y + y;
        int x;
        if (dest_y < 0 || dest_y >= dest_height) {
            continue;
        }
        for (x = 0; x < rect->width && x < source_width; ++x) {
            int source_x = parity_flag ? (rect->width - 1 - x) : x;
            int dest_x = rect->x + x;
            unsigned char pixel;
            if (source_x < 0 || source_x >= source_width || dest_x < 0 || dest_x >= dest_width) {
                continue;
            }
            pixel = source[y * source_width + source_x];
            if (pixel == DM1_V1_CEILING_PIT_TRANSPARENT_PC34) {
                continue;
            }
            dest[dest_y * dest_stride + dest_x] = pixel;
            ++writes;
        }
    }

    return writes;
}

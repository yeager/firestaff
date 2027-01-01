/*
 * DM1 V1 Viewport 3D Wall Rendering Pipeline — pc34 compat implementation.
 *
 * Source-locked to ReDMCSB WIP20210206, Toolchains/Common/Source/:
 *   VIEWPORT.C  — F0564_VIEWPORT_InitializeBitPlanes (line 16)
 *                 F0565_VIEWPORT_SetPalette (line 33)
 *                 F0566_VIEWPORT_BlitToScreen (line 56)
 *   DUNVIEW.C   — F0096 (line 2225), F0098 (line 2962), F0099 (line 3018),
 *                 F0100 (line 3048), F0101 (line 3065), F0102 (line 3082),
 *                 F0103 (line 3096), F0104 (line 3113), F0128 (line 8318)
 *   DRAWVIEW.C  — F0097 (platform-specific viewport blit)
 */

#include "csb_v1_fmtowns_f0115_scale.h"
#include "dm1_v1_f0115_creature_order_pc34_compat.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include "vga_palette_pc34_compat.h"
#include "dm1_v1_creature_render_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "firestaff/dm1/v1/G0164_pc34_compat.h"
#include "firestaff/dm1/v1/G0165_pc34_compat.h"
#include "firestaff/dm1/v1/G0166_pc34_compat.h"
#include "firestaff/dm1/v1/G0167_pc34_compat.h"
#include "firestaff/dm1/v1/G0168_pc34_compat.h"
#include "firestaff/dm1/v1/G0169_pc34_compat.h"
#include "firestaff/dm1/v1/G0170_pc34_compat.h"
#include "firestaff/dm1/v1/G0171_pc34_compat.h"
#include "firestaff/dm1/v1/G0172_pc34_compat.h"
#include "firestaff/dm1/v1/G0173_pc34_compat.h"
#include "firestaff/dm1/v1/G0174_pc34_compat.h"
#include "firestaff/dm1/v1/G0175_pc34_compat.h"
#include "firestaff/dm1/v1/G0176_pc34_compat.h"
#include "firestaff/dm1/v1/G0177_pc34_compat.h"
#include "firestaff/dm1/v1/G0178_pc34_compat.h"
#include "firestaff/dm1/v1/G0192_pc34_compat.h"
#include "firestaff/dm1/v1/G0204_pc34_compat.h"
#include "dm1_v1_floor_ornament_pc34_compat.h"
#include "dm1_v1_field_teleporter_effect_pc34_compat.h"
#include "dm1_v1_viewport_d3l2_d3r2_f0111_door_front_pair_pc34_compat.h"
#include "dm1_v1_viewport_wall_ornament_ordinal_pc34_compat.h"
#include "dm1_v1_wall_ornament_pc34_compat.h"
#include <string.h>

/* ────────────────────────────────────────────────────────────────────────────
 * Transparency color — ReDMCSB DEFS.H C10_COLOR_FLESH
 * Used by F0100_DUNGEONVIEW_DrawWallSetBitmap as the skip color.
 * ──────────────────────────────────────────────────────────────────────── */
#define COLOR_TRANSPARENT  10

/* ────────────────────────────────────────────────────────────────────────────
 * Wall Frame Table
 *
 * Derived from ReDMCSB DUNVIEW.C G0163_aauc_Graphic558_Frame_Walls[12][8].
 * Each entry encodes the 8-byte frame descriptor for one wall position.
 * The original uses the packed format:
 *   [0]=leftX, [1]=rightX, [2]=topY, [3]=bottomY,
 *   [4]=byteWidth, [5]=height, [6]=blitX, [7]=blitY
 *
 * These values are copied directly from ReDMCSB DUNVIEW.C lines 581-594.
 * The frame array maps view squares D3L..D0R to wall bitmap positions.
 *
 * Index mapping (M600-M611 → array index):
 *   D3C=0, D3L=1, D3R=2, D2C=3, D2L=4, D2R=5,
 *   D1C=6, D1L=7, D1R=8, D0C=9, D0L=10, D0R=11
 *
 * Source: DUNVIEW.C lines 581-594 (G0163_aauc_Graphic558_Frame_Walls)
 * ──────────────────────────────────────────────────────────────────────── */

/* Definition of g_dm1_wall_frame_bitmaps.
 * Legacy nibble-packed bitmap base for the direct viewport_3d draw path.
 * M11's production viewport uses M11_AssetLoader_Load + zone blits instead;
 * CSB's production viewport uses graphic_provider_callback.  This global
 * remains for test and diagnostic paths that exercise the raw draw routines
 * without an M11 or CSB asset pipeline. */
const uint8_t *g_dm1_wall_frame_bitmaps = NULL;

/* CSB back-wall / near-wall frame tables (4 CSB-specific positions).
 * Derived from ReDMCSB DUNVIEW.C G0711/G0712 (D3L2/D3R2, lines 579-580)
 * and DUNGEON.C G0163-equivalent (D2L2/D2R2, derived from D2L/D2R perspective).
 * These are separate from the 12-entry s_wall_frames[] array so that the
 * main DM1 draw path is undisturbed.
 *
 * D3L2 frame: G0711_auc_Graphic558_Frame_Wall_D3L2 { 0, 15, 25, 73, 8, 49, 0, 0 }
 * D3R2 frame: G0712_auc_Graphic558_Frame_Wall_D3R2 { 208, 223, 25, 73, 8, 49, 0, 0 }
 * D2L2 frame: scaled D2L (x/2, viewport-projected to D2L2 position)
 * D2R2 frame: scaled D2R (x/2, viewport-projected to D2R2 position)
 *
 * Source: DUNVIEW.C:579-580 (G0711/G0712) · DUNVIEW.C:584-585 (D2L/D2R reference)
 */
static const DM1_WallFrame s_csb_back_wall_frames[2] = {
    /* D3L2 */ {   0,  15, 25,  73,  8, 49,  0, 0 },   /* G0711, DUNVIEW.C:579 */
    /* D3R2 */ { 208, 223, 25,  73,  8, 49,  0, 0 },   /* G0712, DUNVIEW.C:580 */
};

static const DM1_WallFrame s_csb_near_wall_frames[2] = {
    /* D2L2 */ {   0,  37, 20,  90, 36, 71,  30, 0 },  /* scaled D2L left half, DUNVIEW.C:6954-6964 */
    /* D2R2 */ { 186, 223, 20,  90, 36, 71,   0, 0 },  /* scaled D2R right half, DUNVIEW.C:7105-7115 */
};

/* Standard wall frame table (12 entries, D3C..D0R).
 * Placed before csb_v1_vp_get_wall_frame to avoid forward-reference errors. */
static const DM1_WallFrame s_wall_frames[12] = {
    /* D3C */ {  74, 149, 25,  75,  64,  51,  18, 0 },
    /* D3L */ {   0,  83, 25,  75,  64,  51,  32, 0 },
    /* D3R */ { 139, 223, 25,  75,  64,  51,   0, 0 },
    /* D2C */ {  60, 163, 20,  90,  72,  71,  16, 0 },
    /* D2L */ {   0,  74, 20,  90,  72,  71,  61, 0 },
    /* D2R */ { 149, 223, 20,  90,  72,  71,   0, 0 },
    /* D1C */ {  32, 191,  9, 119, 128, 111,  48, 0 },
    /* D1L */ {   0,  63,  9, 119, 128, 111, 192, 0 },
    /* D1R */ { 160, 223,  9, 119, 128, 111,   0, 0 },
    /* D0C — unused for walls */ { 0, 223, 0, 135, 0, 0, 0, 0 },
    /* D0L */ {   0,  31,  0, 135,  16, 136,   0, 0 },
    /* D0R */ { 192, 223,  0, 135,  16, 136,   0, 0 },
};

/* ReDMCSB DUNVIEW.C:1210-1216 G0208_aaauc_Graphic558_DoorButtonCoordinateSets
 * stores the one DM1 C0_DOOR_BUTTON coordinate set in view-index order:
 * C0 D3R, C1 D3C, C2 D2C, C3 D1C.  F0110 lines 4163 and 4204-4207 select
 * one row, use source X/Y 0/0, and blit with C10 transparency. */
static const DM1_WallFrame s_door_button_frames[DM1_VIEW_DOOR_BUTTON_COUNT] = {
    /* D3R */ { 199, 204, 41, 44, 8, 4, 0, 0 },
    /* D3C */ { 136, 141, 41, 44, 8, 4, 0, 0 },
    /* D2C */ { 144, 155, 42, 47, 8, 6, 0, 0 },
    /* D1C */ { 160, 175, 44, 52, 8, 9, 0, 0 },
};

static const uint8_t s_door_button_d3_palette_remap[16] = {
    0, 0, 12, 3, 4, 3, 0, 6, 3, 9, 10, 11, 0, 1, 0, 2
};

static const uint8_t s_door_button_d2_palette_remap[16] = {
    0, 12, 1, 3, 4, 3, 6, 7, 5, 9, 10, 11, 0, 2, 14, 13
};

static const DM1_WallFrame *wall_frame_for_state(
    const DM1_Viewport3DState *state, DM1_ViewSquareIndex square)
{
    if (state && state->wall_frame_callback)
        return state->wall_frame_callback(square);
    return dm1_viewport_3d_get_wall_frame(square);
}

static void dm1_viewport_3d_draw_d3_side_square(
    DM1_Viewport3DState *state,
    DM1_ViewSquareIndex square,
    int map_x,
    int map_y);
static int dm1_viewport_3d_draw_native_zone_graphic(
    DM1_Viewport3DState *state,
    DM1_ViewSquareIndex square,
    int graphic_index,
    int flipped,
    int zone_index);
static void dm1_viewport_3d_draw_csb_f31_floor_ornament(
    DM1_Viewport3DState *state, DM1_ViewSquareIndex square,
    int slot, int view_index, int flipped);
static int dm1_viewport_3d_draw_floor_pit_zone(
    DM1_Viewport3DState *state, DM1_ViewSquareIndex square,
    int map_x, int map_y, int visible_graphic, int invisible_graphic,
    int flipped, int zone_index);

static void dm1_viewport_3d_notify_door_front_transaction(
    DM1_Viewport3DState *state, int map_x, int map_y, int button_view_index)
{
    if (!state || !state->door_front_transaction_callback ||
        dm1_viewport_3d_get_dungeon_element(state, map_x, map_y) !=
            DM1_VP_ELEMENT_DOOR_FRONT) return;
    state->door_front_transaction_callback(
        state->door_front_transaction_user_data, map_x, map_y,
        button_view_index);
}

static int viewport_wall_aspect_is_alcove(int global_index)
{
    /* ReDMCSB DUNVIEW.C:834,2672-2682 maps G0192 globals to
     * G0267 local indices. The aspect callback has already resolved the
     * local index, so compare against G0192 directly. */
    int i;
    for (i = 0; i < dm1_v1_g0192_size_pc34(); ++i) {
        if (global_index == dm1_v1_g0192_get_pc34(i)) return 1;
    }
    return 0;
}

static void dm1_viewport_3d_draw_wall_ornament_f0107(
    DM1_Viewport3DState *state,
    int view_wall_index,
    int map_x, int map_y);

static void dm1_viewport_3d_draw_csb_f31_stairs_side(
    DM1_Viewport3DState *state, DM1_ViewSquareIndex square,
    int map_x, int map_y, int up_zone, int flipped);
static void dm1_viewport_3d_draw_csb_f31_stairs_front(
    DM1_Viewport3DState *state, DM1_ViewSquareIndex square,
    int map_x, int map_y, int up_zone, int flipped);

static void dm1_viewport_3d_draw_field(DM1_Viewport3DState *state,
                                        int rel_forward, int rel_side,
                                        int field_color);
static int dm1_viewport_3d_draw_center_wall_element(
    DM1_Viewport3DState *state,
    DM1_ViewSquareIndex square,
    int map_x, int map_y);

static int dm1_viewport_3d_draw_side_wall_element(
    DM1_Viewport3DState *state,
    DM1_ViewSquareIndex square,
    int map_x, int map_y);

static int dm1_v1_viewport_3d_blit_wall_ornament_impl(
    uint8_t *destination, int destination_width, int destination_height,
    int destination_stride, int destination_x, int destination_y,
    int zone_width, int zone_height,
    const uint8_t *source, int source_width, int source_height,
    int source_stride, int source_x, int source_y,
    int scale_x32, int scale_y32, int transparent_color,
    int flip_horizontal, const uint8_t *palette_map, int centered)
{
    int scaled_width;
    int scaled_height;
    int clipped_x0;
    int clipped_y0;
    int clipped_x1;
    int clipped_y1;
    int x;
    int y;
    int drawn = 0;

    if (!destination || !source || destination_width <= 0 ||
        destination_width > 32768 || destination_height <= 0 ||
        destination_height > 32768 || destination_stride < destination_width ||
        destination_stride > 32768 || destination_x < -32768 ||
        destination_x > 32768 || destination_y < -32768 ||
        destination_y > 32768 || zone_width <= 0 || zone_width > 32768 ||
        zone_height <= 0 || zone_height > 32768 || source_width <= 0 ||
        source_width > 32768 || source_height <= 0 || source_height > 32768 ||
        source_stride < source_width || source_stride > 32768 ||
        source_x < 0 || source_y < 0 || source_x >= source_width ||
        source_y >= source_height || scale_x32 <= 0 || scale_y32 <= 0 ||
        scale_x32 > 1024 || scale_y32 > 1024 || transparent_color < -1 ||
        transparent_color > 255) {
        return 0;
    }

    /* ReDMCSB DEFS.H M078_SCALED_DIMENSION rounds by half the scale, not
     * by a fixed 16. F0791 clips the derived image against its layout zone. */
    scaled_width = ((source_width - source_x) * scale_x32 +
                    (scale_x32 >> 1)) >> 5;
    scaled_height = ((source_height - source_y) * scale_y32 +
                     (scale_y32 >> 1)) >> 5;
    if (scaled_width <= 0 || scaled_height <= 0) return 0;

    clipped_x0 = destination_x < 0 ? -destination_x : 0;
    clipped_y0 = destination_y < 0 ? -destination_y : 0;
    clipped_x1 = zone_width;
    if (clipped_x1 > scaled_width) clipped_x1 = scaled_width;
    if (destination_x + clipped_x1 > destination_width)
        clipped_x1 = destination_width - destination_x;
    clipped_y1 = zone_height;
    if (clipped_y1 > scaled_height) clipped_y1 = scaled_height;
    if (destination_y + clipped_y1 > destination_height)
        clipped_y1 = destination_height - destination_y;
    if (clipped_x0 < 0) clipped_x0 = 0;
    if (clipped_y0 < 0) clipped_y0 = 0;
    if (clipped_x0 >= clipped_x1 || clipped_y0 >= clipped_y1) return 0;

    for (y = clipped_y0; y < clipped_y1; ++y) {
        /* F0129/0720/0721 use a truncated 6.6 step, initially half
         * a step. F0675 flips the completed bitmap, not the source. */
        int y_step = (int)(((int64_t)(source_height - source_y) << 6) /
                           scaled_height);
        int x_step = (int)(((int64_t)(source_width - source_x) << 6) /
                           scaled_width);
        int source_y_scaled = source_y + (centered
            ? centered == 2
                ? csb_v1_amiga_f0129_sample(source_height - source_y,
                                            scaled_height, y)
                : (int)(((int64_t)(y_step >> 1) + (int64_t)y * y_step) >> 6)
            : (int)(((int64_t)y * (source_height - source_y)) / scaled_height));
        int destination_row = (destination_y + y) * destination_stride;
        for (x = clipped_x0; x < clipped_x1; ++x) {
            int sample_x = flip_horizontal ? scaled_width - 1 - x : x;
            int source_x_scaled = source_x + (centered
                ? centered == 2
                    ? csb_v1_amiga_f0129_sample(source_width - source_x,
                                                scaled_width, sample_x)
                    : (int)(((int64_t)(x_step >> 1) +
                             (int64_t)sample_x * x_step) >> 6)
                : (int)(((int64_t)sample_x * (source_width - source_x)) /
                        scaled_width));
            uint8_t pixel = source[source_y_scaled * source_stride +
                                    source_x_scaled];
            if (transparent_color >= 0 && pixel == (uint8_t)transparent_color)
                continue;
            if (palette_map) pixel = palette_map[pixel & 0x0fu];
            destination[destination_row + destination_x + x] = pixel;
            drawn++;
        }
    }
    return drawn;
}
int dm1_v1_viewport_3d_blit_wall_ornament_pc34(
    uint8_t *destination, int destination_width, int destination_height,
    int destination_stride, int destination_x, int destination_y,
    int zone_width, int zone_height,
    const uint8_t *source, int source_width, int source_height,
    int source_stride, int source_x, int source_y,
    int scale_x32, int scale_y32, int transparent_color,
    int flip_horizontal, const uint8_t *palette_map)
{
    return dm1_v1_viewport_3d_blit_wall_ornament_impl(
        destination, destination_width, destination_height, destination_stride,
        destination_x, destination_y, zone_width, zone_height, source,
        source_width, source_height, source_stride, source_x, source_y,
        scale_x32, scale_y32, transparent_color, flip_horizontal, palette_map, 0);
}

int dm1_v1_viewport_3d_blit_wall_ornament_redmcsb_pc34(
    uint8_t *destination, int destination_width, int destination_height,
    int destination_stride, int destination_x, int destination_y,
    int zone_width, int zone_height,
    const uint8_t *source, int source_width, int source_height,
    int source_stride, int source_x, int source_y,
    int scale_x32, int scale_y32, int transparent_color,
    int flip_horizontal, const uint8_t *palette_map)
{
    return dm1_v1_viewport_3d_blit_wall_ornament_impl(
        destination, destination_width, destination_height, destination_stride,
        destination_x, destination_y, zone_width, zone_height, source,
        source_width, source_height, source_stride, source_x, source_y,
        scale_x32, scale_y32, transparent_color, flip_horizontal, palette_map, 1);
}

static int dm1_v1_viewport_3d_blit_wall_ornament_amiga(
    uint8_t *destination, int destination_width, int destination_height,
    int destination_stride, int destination_x, int destination_y,
    int zone_width, int zone_height,
    const uint8_t *source, int source_width, int source_height,
    int source_stride, int source_x, int source_y,
    int scale_x32, int scale_y32, int transparent_color,
    int flip_horizontal, const uint8_t *palette_map)
{
    return dm1_v1_viewport_3d_blit_wall_ornament_impl(
        destination, destination_width, destination_height, destination_stride,
        destination_x, destination_y, zone_width, zone_height, source,
        source_width, source_height, source_stride, source_x, source_y,
        scale_x32, scale_y32, transparent_color, flip_horizontal, palette_map, 2);
}


/* View square → wall frame table index mapping.
 * Placed before csb_v1_vp_get_wall_frame to avoid forward-reference errors. */
static int view_square_to_frame_index(DM1_ViewSquareIndex sq)
{
    switch (sq) {
        case DM1_VIEW_SQUARE_D3C: return 0;
        case DM1_VIEW_SQUARE_D3L: return 1;
        case DM1_VIEW_SQUARE_D3R: return 2;
        case DM1_VIEW_SQUARE_D2C: return 3;
        case DM1_VIEW_SQUARE_D2L: return 4;
        case DM1_VIEW_SQUARE_D2R: return 5;
        case DM1_VIEW_SQUARE_D1C: return 6;
        case DM1_VIEW_SQUARE_D1L: return 7;
        case DM1_VIEW_SQUARE_D1R: return 8;
        case DM1_VIEW_SQUARE_D0C: return 9;
        case DM1_VIEW_SQUARE_D0L: return 10;
        case DM1_VIEW_SQUARE_D0R: return 11;
        default: return -1;
    }
}

/* View square → back-wall frame table index mapping */
static int csb_back_wall_frame_index(DM1_ViewSquareIndex sq)
{
    switch (sq) {
        case DM1_VIEW_SQUARE_D3L2: return 0;
        case DM1_VIEW_SQUARE_D3R2: return 1;
        default: return -1;
    }
}

/* View square → near-wall frame table index mapping */
static int csb_near_wall_frame_index(DM1_ViewSquareIndex sq)
{
    switch (sq) {
        case DM1_VIEW_SQUARE_D2L2: return 0;
        case DM1_VIEW_SQUARE_D2R2: return 1;
        default: return -1;
    }
}

/* Extended frame lookup — covers all DM1 squares (0-12) PLUS the 4 CSB
 * back/near-wall squares (D3L2=-101, D3R2=-102, D2L2=-103, D2R2=-104).
 * Returns NULL for squares without a wall frame (D4L/D4R/D4C). */
const DM1_WallFrame *csb_v1_vp_get_wall_frame(DM1_ViewSquareIndex square)
{
    int idx = view_square_to_frame_index(square);
    if (idx >= 0 && idx < 12) return &s_wall_frames[idx];
    idx = csb_back_wall_frame_index(square);
    if (idx >= 0) return &s_csb_back_wall_frames[idx];
    idx = csb_near_wall_frame_index(square);
    if (idx >= 0) return &s_csb_near_wall_frames[idx];
    return NULL;
}

/* ReDMCSB DUNVIEW.C F0128 draw sequence, lines 8446-8542.
 * rel_depth/rel_lateral are the F0150_DUNGEON_UpdateMapCoordinatesAfterRelativeMovement
 * arguments immediately before each draw call; D0C is the party square and does not
 * call F0150. */
static const DM1_ViewportDrawStep s_draw_order[] = {
    { DM1_VIEW_SQUARE_D4L, 4, -1, "F0115:D4L objects", "DUNVIEW.C:8466-8469" },
    { DM1_VIEW_SQUARE_D4R, 4,  1, "F0115:D4R objects", "DUNVIEW.C:8470-8473" },
    { DM1_VIEW_SQUARE_D4C, 4,  0, "F0115:D4C objects", "DUNVIEW.C:8474-8477" },
    { DM1_VIEW_SQUARE_D3L2, 3, -2, "F0676_DrawD3L2", "DUNVIEW.C:8478-8482" },
    { DM1_VIEW_SQUARE_D3R2, 3,  2, "F0677_DrawD3R2", "DUNVIEW.C:8483-8486" },
    { DM1_VIEW_SQUARE_D3L, 3, -1, "F0116_DUNGEONVIEW_DrawSquareD3L", "DUNVIEW.C:8488-8491" },
    { DM1_VIEW_SQUARE_D3R, 3,  1, "F0117_DUNGEONVIEW_DrawSquareD3R", "DUNVIEW.C:8492-8495" },
    { DM1_VIEW_SQUARE_D3C, 3,  0, "F0118_DUNGEONVIEW_DrawSquareD3C_CPSF", "DUNVIEW.C:8496-8499" },
    { DM1_VIEW_SQUARE_D2L2, 2, -2, "F0678_DrawD2L2", "DUNVIEW.C:8500-8504" },
    { DM1_VIEW_SQUARE_D2R2, 2,  2, "F0679_DrawD2R2", "DUNVIEW.C:8505-8508" },
    { DM1_VIEW_SQUARE_D2L, 2, -1, "F0119_DUNGEONVIEW_DrawSquareD2L", "DUNVIEW.C:8510-8513" },
    { DM1_VIEW_SQUARE_D2R, 2,  1, "F0120_DUNGEONVIEW_DrawSquareD2R_CPSF", "DUNVIEW.C:8514-8517" },
    { DM1_VIEW_SQUARE_D2C, 2,  0, "F0121_DUNGEONVIEW_DrawSquareD2C", "DUNVIEW.C:8518-8521" },
    { DM1_VIEW_SQUARE_D1L, 1, -1, "F0122_DUNGEONVIEW_DrawSquareD1L", "DUNVIEW.C:8522-8525" },
    { DM1_VIEW_SQUARE_D1R, 1,  1, "F0123_DUNGEONVIEW_DrawSquareD1R", "DUNVIEW.C:8526-8529" },
    { DM1_VIEW_SQUARE_D1C, 1,  0, "F0124_DUNGEONVIEW_DrawSquareD1C", "DUNVIEW.C:8530-8533" },
    { DM1_VIEW_SQUARE_D0L, 0, -1, "F0125_DUNGEONVIEW_DrawSquareD0L", "DUNVIEW.C:8534-8537" },
    { DM1_VIEW_SQUARE_D0R, 0,  1, "F0126_DUNGEONVIEW_DrawSquareD0R", "DUNVIEW.C:8538-8541" },
    { DM1_VIEW_SQUARE_D0C, 0,  0, "F0127_DUNGEONVIEW_DrawSquareD0C", "DUNVIEW.C:8542" },
};

int dm1_viewport_3d_primary_side_wall_max_forward_pc34(
    int center_max_visible_forward)
{
    (void)center_max_visible_forward;
    /* ReDMCSB DUNVIEW.C F0128 lines 8446-8542 draws D3/D2/D1 side
     * squares before the same-depth center square, so the first side-wall
     * pass walks the full three-step envelope. */
    return 3;
}

int dm1_viewport_3d_nearest_blocking_center_depth_index_pc34(
    unsigned int blocking_depth_mask)
{
    int depth;
    /* ReDMCSB DUNVIEW.C F0128 lines 8496-8533 dispatch the center lane as
     * D3C, D2C, then D1C source squares.  Firestaff samples in party-near
     * order, so the first set bit in the D1..D3 mask is the nearest center
     * wall/door that limits same-lane visibility. */
    for (depth = 0; depth < 3; ++depth) {
        if ((blocking_depth_mask & (1u << (unsigned int)depth)) != 0u) {
            return depth;
        }
    }
    return -1;
}

int dm1_viewport_3d_nearest_blocking_center_door_depth_pc34(
    unsigned int blocking_depth_mask,
    unsigned int blocking_door_depth_mask)
{
    int nearest = dm1_viewport_3d_nearest_blocking_center_depth_index_pc34(
        blocking_depth_mask);
    if (nearest < 0) {
        return -1;
    }
    /* ReDMCSB DUNVIEW.C F0124/F0121/F0118 draws the nearest blocking
     * center square as a complete wall/door.  Door ornaments, destroyed
     * masks, and buttons belong only to that same blocking center door;
     * farther center doors behind a nearer wall/door cannot decorate over it. */
    return (blocking_door_depth_mask & (1u << (unsigned int)nearest)) != 0u
        ? nearest
        : -1;
}

int dm1_viewport_3d_max_visible_forward_from_center_pc34(
    unsigned int blocking_depth_mask)
{
    int nearest = dm1_viewport_3d_nearest_blocking_center_depth_index_pc34(
        blocking_depth_mask);
    return nearest >= 0 ? nearest + 1 : 3;
}

int dm1_viewport_3d_use_flipped_walls_pc34(
    int party_map_x,
    int party_map_y,
    int party_direction)
{
    /* ReDMCSB DUNVIEW.C F0128 line 8357 sets
     * G0076_B_UseFlippedWallAndFootprintsBitmaps from the party tuple
     * before dispatching the visible square draw order. */
    return (party_map_x + party_map_y + party_direction) & 1;
}

int dm1_viewport_3d_side_lane_clear_for_rel_pc34(int rel_forward,
                                                 int rel_side,
                                                 unsigned int open_depth_mask)
{
    int d;
    if (rel_side == 0 || rel_forward <= 0) {
        return 1;
    }
    /* Source lock: DUNVIEW.C F0128 draws complete side squares in
     * far-to-near order (D3L/D3R before D3C, then D2L/D2R before D2C,
     * then D1L/D1R before D1C; see ReDMCSB DUNVIEW.C:8488-8533).
     * A nearer non-open side square therefore occludes farther side-lane
     * floor, pit, field, content, projectile, and ornament passes. */
    for (d = 0; d < rel_forward - 1 && d < 3; ++d) {
        if ((open_depth_mask & (1u << (unsigned int)d)) == 0u) {
            return 0;
        }
    }
    return 1;
}

unsigned int dm1_viewport_3d_open_depth_mask_from_cells_pc34(
    const int open_by_depth[3])
{
    int depth;
    unsigned int mask = 0u;
    if (!open_by_depth) {
        return 0u;
    }
    for (depth = 0; depth < 3; ++depth) {
        if (open_by_depth[depth]) {
            mask |= 1u << (unsigned int)depth;
        }
    }
    return mask;
}

DM1_ViewportCenterLaneMasksPc34 dm1_viewport_3d_center_lane_masks_from_cells_pc34(
    const int valid_by_depth[3],
    const int open_by_depth[3],
    const int door_by_depth[3])
{
    int depth;
    DM1_ViewportCenterLaneMasksPc34 masks;
    masks.valid_depth_mask = 0u;
    masks.open_depth_mask = 0u;
    masks.blocking_depth_mask = 0u;
    masks.blocking_door_depth_mask = 0u;
    if (!valid_by_depth || !open_by_depth || !door_by_depth) {
        return masks;
    }
    /* ReDMCSB DUNVIEW.C F0128/F0124/F0121/F0118: center-lane depth
     * visibility is derived from the valid D1..D3 center squares; non-open
     * center squares block farther center content, and only closed center
     * doors enter the door-ornament/button path. */
    for (depth = 0; depth < 3; ++depth) {
        unsigned int bit = 1u << (unsigned int)depth;
        if (!valid_by_depth[depth]) {
            continue;
        }
        masks.valid_depth_mask |= bit;
        if (open_by_depth[depth]) {
            masks.open_depth_mask |= bit;
        } else {
            masks.blocking_depth_mask |= bit;
            if (door_by_depth[depth]) {
                masks.blocking_door_depth_mask |= bit;
            }
        }
    }
    return masks;
}

DM1_ViewportLaneVisibilityReceiptPc34 dm1_viewport_3d_lane_visibility_from_cells_pc34(
    const int center_valid_by_depth[3],
    const int center_open_by_depth[3],
    const int center_door_by_depth[3],
    const int left_open_by_depth[3],
    const int right_open_by_depth[3])
{
    DM1_ViewportLaneVisibilityReceiptPc34 receipt;
    receipt.center =
        dm1_viewport_3d_center_lane_masks_from_cells_pc34(
            center_valid_by_depth,
            center_open_by_depth,
            center_door_by_depth);
    receipt.left_open_depth_mask =
        dm1_viewport_3d_open_depth_mask_from_cells_pc34(left_open_by_depth);
    receipt.right_open_depth_mask =
        dm1_viewport_3d_open_depth_mask_from_cells_pc34(right_open_by_depth);
    receipt.max_visible_forward =
        dm1_viewport_3d_max_visible_forward_from_center_pc34(
            receipt.center.blocking_depth_mask);
    receipt.nearest_blocking_center_depth_index =
        dm1_viewport_3d_nearest_blocking_center_depth_index_pc34(
            receipt.center.blocking_depth_mask);
    receipt.nearest_blocking_center_door_depth =
        dm1_viewport_3d_nearest_blocking_center_door_depth_pc34(
            receipt.center.blocking_depth_mask,
            receipt.center.blocking_door_depth_mask);
    receipt.center_visible_depth_mask =
        dm1_viewport_3d_center_visible_depth_mask_pc34(
            receipt.center.valid_depth_mask,
            receipt.center.open_depth_mask);
    return receipt;
}

int dm1_viewport_3d_side_lane_clear_from_visibility_pc34(
    const DM1_ViewportLaneVisibilityReceiptPc34* visibility,
    int rel_forward,
    int rel_side)
{
    unsigned int mask;
    if (!visibility) {
        return 0;
    }
    if (rel_side == 0) {
        return 1;
    }
    /* ReDMCSB DUNVIEW.C F0128 draws side squares in their depth bucket
     * before the center wall/door for that bucket. A center blocker limits
     * the center corridor, but must not erase source-ordered side walls such
     * as D2L/D2R beside a D1C wall. */
    mask = rel_side < 0
        ? visibility->left_open_depth_mask
        : visibility->right_open_depth_mask;
    return dm1_viewport_3d_side_lane_clear_for_rel_pc34(rel_forward,
                                                        rel_side,
                                                        mask);
}

int dm1_viewport_3d_center_line_clear_from_visibility_pc34(
    const DM1_ViewportLaneVisibilityReceiptPc34* visibility,
    int depth_index)
{
    if (!visibility) {
        return 0;
    }
    return dm1_viewport_3d_center_line_clear_before_depth_pc34(
        depth_index,
        visibility->center.open_depth_mask);
}

int dm1_viewport_3d_center_line_clear_before_depth_pc34(
    int depth_index,
    unsigned int open_depth_mask)
{
    int d;
    if (depth_index <= 0) {
        return 1;
    }
    /* ReDMCSB DUNVIEW.C F0128 draws center squares in depth order D3C,
     * D2C, D1C. A nearer non-open center square blocks farther center
     * content and the late split side-content repair passes. */
    for (d = 0; d < depth_index && d < 3; ++d) {
        if ((open_depth_mask & (1u << (unsigned int)d)) == 0u) {
            return 0;
        }
    }
    return 1;
}

int dm1_viewport_3d_center_visible_depth_mask_pc34(
    unsigned int valid_depth_mask,
    unsigned int open_depth_mask)
{
    int depth;
    unsigned int mask = 0u;
    for (depth = 0; depth < 3; ++depth) {
        unsigned int bit = 1u << (unsigned int)depth;
        if ((valid_depth_mask & bit) == 0u ||
            (open_depth_mask & bit) == 0u) {
            break;
        }
        mask |= bit;
    }
    return (int)mask;
}

static void dm1_viewport_3d_notify_pre_square_draw(
    DM1_Viewport3DState *state,
    DM1_ViewSquareIndex square,
    int relative_forward,
    int relative_side)
{
    if (state && state->pre_square_draw_callback) {
        state->pre_square_draw_callback(state->pre_square_draw_user_data,
                                        square,
                                        relative_forward,
                                        relative_side);
    }
}

static void dm1_viewport_3d_notify_ceiling_pit(
    DM1_Viewport3DState *state, DM1_ViewSquareIndex square,
    int forward, int side)
{
    if (state->ceiling_pit_draw_callback)
        state->ceiling_pit_draw_callback(state->ceiling_pit_draw_user_data,
                                         square, forward, side);
}

/* ReDMCSB DUNVIEW.C F0128 lines 8466-8477 draw D4L, D4R, then D4C by
 * resolving relative map coordinates and calling F0115 with
 * F0162_DUNGEON_GetSquareFirstObject(...), M598/M599/M597 and
 * C0x0001_CELL_ORDER_BACKLEFT.  This happens before the D3 side-wall helpers
 * at lines 8478-8499, so nearer wall panels occlude any far object pixels. */
static const DM1_ViewportFarObjectPassSpec s_far_object_pass_specs[] = {
    { DM1_VIEW_SQUARE_D4L, 4, -1, 0x0001, 17, true, "DUNVIEW.C:8466-8469; DEFS.H:2613 M598_VIEW_SQUARE_D4L" },
    { DM1_VIEW_SQUARE_D4R, 4,  1, 0x0001, 18, true, "DUNVIEW.C:8470-8473; DEFS.H:2614 M599_VIEW_SQUARE_D4R" },
    { DM1_VIEW_SQUARE_D4C, 4,  0, 0x0001, 16, true, "DUNVIEW.C:8474-8477; DEFS.H:2612 M597_VIEW_SQUARE_D4C" },
};

int dm1_viewport_3d_object_source_scale_units(int scale_index)
{
    /* ReDMCSB DUNVIEW.C:1207 G2030_auc_ObjectScales.  F0115 lines
     * 5030-5039 select one of these source units before deriving an object
     * bitmap for the current view depth/cell. */
    static const unsigned char k_object_scales[5] = { 27, 21, 18, 14, 12 };
    if (scale_index < 0) scale_index = 0;
    if (scale_index > 4) scale_index = 4;
    return (int)k_object_scales[scale_index];
}

int dm1_viewport_3d_object_source_scale_index(int depth_index,
                                              int relative_cell)
{
    int front_row = relative_cell >= 2;
    int idx;

    /* ReDMCSB DUNVIEW.C F0115: D1/native objects use the native bucket;
     * deeper view rows derive the bucket from view depth and the
     * front/back half of AL0126_i_ViewCell. */
    if (depth_index <= 0) return 0;
    idx = depth_index * 2 - (front_row ? 1 : 0);
    if (idx < 0) idx = 0;
    if (idx > 4) idx = 4;
    return idx;
}

void dm1_viewport_3d_object_pile_shift_indices(int pile_index,
                                               int *out_x_index,
                                               int *out_y_index)
{
    /* ReDMCSB DUNVIEW.C:1228-1235
     * G0217_aauc_Graphic558_ObjectPileShiftSetIndices. */
    static const unsigned char k_pile_shift_indices[16][2] = {
        { 2, 5 }, { 0, 6 }, { 5, 7 }, { 3, 0 },
        { 7, 1 }, { 1, 2 }, { 6, 3 }, { 3, 3 },
        { 5, 5 }, { 2, 6 }, { 7, 7 }, { 1, 0 },
        { 3, 1 }, { 6, 2 }, { 1, 3 }, { 5, 3 }
    };
    if (pile_index < 0) pile_index = 0;
    pile_index &= 0x0F;
    if (out_x_index) *out_x_index = (int)k_pile_shift_indices[pile_index][0];
    if (out_y_index) *out_y_index = (int)k_pile_shift_indices[pile_index][1];
}

int dm1_viewport_3d_object_source_shift_value(int shift_set,
                                              int shift_index)
{
    /* ReDMCSB DUNVIEW.C:1237-1240 G0223_aac_Graphic558_ShiftSets.
     * COORD.C F0637 applies these when the C2500 zone has
     * MASK0x8000_SHIFT_OBJECTS_AND_CREATURES. */
    static const signed char k_shift_sets[3][8] = {
        { 0, 1, 2, 3, 0, -3, -2, -1 },
        { 0, 1, 1, 2, 0, -2, -1, -1 },
        { 0, 1, 1, 1, 0, -1, -1, -1 }
    };
    if (shift_set < 0) shift_set = 0;
    if (shift_set > 2) shift_set = 2;
    if (shift_index < 0) shift_index = 0;
    if (shift_index > 7) shift_index = 7;
    return (int)k_shift_sets[shift_set][shift_index];
}

int dm1_viewport_3d_f0115_view_square_index(int rel_forward,
                                            int rel_side)
{
    /* ReDMCSB DUNVIEW.C / DEFS.H MEDIA720 visible-square order:
     * D0C = M609 (0), D1C/L/R = 3/4/5, D2C/L/R = 6/7/8,
     * D3C/L/R = 11/12/13.
     * D3L2/D3R2 = 14/15. DUNVIEW.C F0115 uses this square id with
     * G2028_ac_ViewSquareIndexTo for object/projectile source rows. */
    static const signed char k_view_square[3][3] = {
        { 4,  3,  5 },
        { 7,  6,  8 },
        {12, 11, 13 }
    };
    /* F0127 calls F0115 for D0C with C0x0021. D0L/D0R have no G2028
     * object row, so only the party square participates here. */
    if (rel_forward == 0) {
        /* DEFS.H:2596 is the source index, not our host enum ordinal.
         * Passing host D0C (12) into G2028 selects D3L's row instead. */
        return rel_side == 0 ? 0 : -1;
    }
    if (rel_forward < 1 || rel_forward > 3) return -1;
    if (rel_side == -2 && rel_forward == 3) return 14;
    if (rel_side == 2 && rel_forward == 3) return 15;
    if (rel_side < -1 || rel_side > 1) return -1;
    return (int)k_view_square[rel_forward - 1][rel_side + 1];
}

int dm1_viewport_3d_f0115_c2500_c2900_row(int rel_forward,
                                          int rel_side)
{
    /* ReDMCSB DUNVIEW.C F0115 lines 4923/5075/5668-5683:
     * C2500/C2900 rows are selected as G2028[viewSquare] before
     * AL0126_i_ViewCell chooses the per-cell source zone. */
    static const signed char k_g2028_view_square_to_row[23] = {
        11, -1, -1,  8,  9, 10,  5,  6,  7, -1, -1,
         0,  1,  2,  3,  4, -1, -1, -1, -1, -1, -1, -1
    };
    int view_square = dm1_viewport_3d_f0115_view_square_index(rel_forward,
                                                              rel_side);
    if (view_square < 0 || view_square >= 23) return -1;
    return (int)k_g2028_view_square_to_row[view_square];
}

int dm1_viewport_3d_c2500_object_zone_point(int scale_index,
                                            int relative_cell,
                                            int *out_x,
                                            int *out_y)
{
    /* ReDMCSB DUNVIEW.C F0115 line 5075 binds C2500_ZONE_ plus
     * G2028 row and AL0126_i_ViewCell.  These five canonical source rows
     * match the current source-scale buckets used by the Firestaff
     * object-render path. */
    static const short k_c2500[5][4][2] = {
        {{   0,   0 }, {   0,   0 }, { 127,  70 }, {  98,  70 }},
        {{   0,   0 }, {   0,   0 }, {  62,  70 }, {  25,  70 }},
        {{   0,   0 }, {   0,   0 }, { 200,  70 }, { 162,  70 }},
        {{   0,   0 }, {   0,   0 }, {   2,  70 }, { -35,  70 }},
        {{   0,   0 }, {   0,   0 }, { 258,  70 }, { 222,  70 }}
    };
    int zx;
    int zy;
    if (scale_index < 0) scale_index = 0;
    if (scale_index > 4) scale_index = 4;
    if (relative_cell < 0 || relative_cell > 3) return 0;
    zx = (int)k_c2500[scale_index][relative_cell][0];
    zy = (int)k_c2500[scale_index][relative_cell][1];
    if (zx == 0 && zy == 0) return 0;
    if (out_x) *out_x = zx;
    if (out_y) *out_y = zy;
    return 1;
}

int dm1_viewport_3d_c2500_object_raw_zone_point(int row_index,
                                                int relative_cell,
                                                int *out_x,
                                                int *out_y)
{
    /* ReDMCSB DUNVIEW.C F0115 lines 4923 and 5075 select rows through
     * G2028_ac_ViewSquareIndexTo; COORD.C F0637/F0640 resolve layout-696
     * C2500..C2567 and apply MASK0x8000 object/creature pile shifts. */
    static const short k_c2500_raw[17][4][2] = {
        {{   0,   0 }, {   0,   0 }, { 127,  70 }, {  98,  70 }},
        {{   0,   0 }, {   0,   0 }, {  62,  70 }, {  25,  70 }},
        {{   0,   0 }, {   0,   0 }, { 200,  70 }, { 162,  70 }},
        {{   0,   0 }, {   0,   0 }, {   2,  70 }, { -35,  70 }},
        {{   0,   0 }, {   0,   0 }, { 258,  70 }, { 222,  70 }},
        {{  94,  78 }, { 131,  78 }, { 136,  88 }, {  89,  88 }},
        {{  10,  78 }, {  53,  79 }, {  41,  88 }, { -14,  89 }},
        {{ 171,  78 }, { 218,  78 }, { 236,  89 }, { 184,  88 }},
        {{  83,  99 }, { 141,  99 }, { 150, 115 }, {  76, 115 }},
        {{ -40, 101 }, {  24,  99 }, {   5, 114 }, { -79, 117 }},
        {{ 200,  99 }, { 262, 101 }, { 301, 117 }, { 220, 114 }},
        {{  66, 133 }, { 158, 133 }, {   0,   0 }, {   0,   0 }},
        {{ 113,  62 }, {  46,  61 }, { 180,  61 }, { 115,  74 }},
        {{   8,  73 }, { 220,  74 }, { 115,  92 }, { 112,  60 }},
        {{  45,  61 }, { 179,  60 }, { 114,  73 }, {   4,  73 }},
        {{ 219,  73 }, { 114,  88 }, { 113,  63 }, {  45,  62 }},
        {{ 181,  62 }, { 114,  74 }, {  11,  73 }, { 218,  74 }}
    };
    int zx;
    int zy;
    if (row_index < 0 || row_index >= 17) return 0;
    if (relative_cell < 0 || relative_cell > 3) return 0;
    zx = (int)k_c2500_raw[row_index][relative_cell][0];
    zy = (int)k_c2500_raw[row_index][relative_cell][1];
    if (zx == 0 && zy == 0) return 0;
    if (out_x) *out_x = zx;
    if (out_y) *out_y = zy;
    return 1;
}

int dm1_viewport_3d_c2548_alcove_object_zone_point(int coordinate_set,
                                                    int alcove_row,
                                                    int *out_x,
                                                    int *out_y)
{
    /* Graphic 558 / layout-696 C2548..C2568.  F0115 indexes these as
     * coordinateSet * 7 + G2029[viewSquare]; C2548 is an anchor family,
     * so it must never be substituted with C2500's four-cell floor rows. */
    static const short k_c2548[3][7][2] = {
        {{113, 62}, { 46, 61}, {180, 61}, {115, 74},
         {  8, 73}, {220, 74}, {115, 92}},
        {{112, 60}, { 45, 61}, {179, 60}, {114, 73},
         {  4, 73}, {219, 73}, {114, 88}},
        {{113, 63}, { 45, 62}, {181, 62}, {114, 74},
         { 11, 73}, {218, 74}, {114, 88}}
    };

    if (coordinate_set < 0 || coordinate_set >= 3 ||
        alcove_row < 0 || alcove_row >= 7) {
        return 0;
    }
    if (out_x) *out_x = k_c2548[coordinate_set][alcove_row][0];
    if (out_y) *out_y = k_c2548[coordinate_set][alcove_row][1];
    return 1;
}

int dm1_viewport_3d_c2900_projectile_zone_point(int scale_index,
                                                int relative_cell,
                                                int *out_x,
                                                int *out_y)
{
    /* ReDMCSB DUNVIEW.C F0115 lines 5667-5683 binds projectile placement
     * through C2900_ZONE_ plus G2028 row and AL0126_i_ViewCell.  These
     * five rows mirror Firestaff's source-scale buckets for the current
     * projectile renderer path. */
    static const short k_c2900[5][4][2] = {
        {{   0,  0 }, {   0,  0 }, { 129, 47 }, {  95, 47 }},
        {{   0,  0 }, {   0,  0 }, {  62, 47 }, {  25, 47 }},
        {{   0,  0 }, {   0,  0 }, { 200, 47 }, { 162, 47 }},
        {{   0,  0 }, {   0,  0 }, {   2, 47 }, { -35, 47 }},
        {{   0,  0 }, {   0,  0 }, { 258, 47 }, { 202, 47 }}
    };
    int zx;
    int zy;
    if (scale_index < 0) scale_index = 0;
    if (scale_index > 4) scale_index = 4;
    if (relative_cell < 0 || relative_cell > 3) return 0;
    zx = (int)k_c2900[scale_index][relative_cell][0];
    zy = (int)k_c2900[scale_index][relative_cell][1];
    if (zx == 0 && zy == 0) return 0;
    if (out_x) *out_x = zx;
    if (out_y) *out_y = zy;
    return 1;
}

int dm1_viewport_3d_c2900_projectile_raw_zone_point(int row_index,
                                                    int relative_cell,
                                                    int *out_x,
                                                    int *out_y)
{
    /* ReDMCSB DUNVIEW.C F0115 lines 5635-5683 restores the projectile
     * view cell and resolves C2900_ZONE_ through G2028 rows.  Layout-696
     * source rows C2900..C2947 are kept visible here so D1/D2/D3 side and
     * deep projectile placement cannot silently fall back to synthetic panes. */
    static const short k_c2900_raw[12][4][2] = {
        {{   0,  0 }, {   0,  0 }, { 129, 47 }, {  95, 47 }},
        {{   0,  0 }, {   0,  0 }, {  62, 47 }, {  25, 47 }},
        {{   0,  0 }, {   0,  0 }, { 200, 47 }, { 162, 47 }},
        {{   0,  0 }, {   0,  0 }, {   2, 47 }, { -35, 47 }},
        {{   0,  0 }, {   0,  0 }, { 258, 47 }, { 202, 47 }},
        {{  92, 47 }, { 132, 46 }, { 136, 47 }, {  88, 47 }},
        {{  10, 47 }, {  53, 47 }, {  41, 47 }, { -14, 47 }},
        {{ 171, 47 }, { 218, 47 }, { 236, 47 }, { 183, 47 }},
        {{  83, 47 }, { 140, 47 }, { 148, 47 }, {  76, 47 }},
        {{ -40, 47 }, {  26, 47 }, {   5, 47 }, { -79, 47 }},
        {{ 197, 47 }, { 262, 47 }, { 301, 47 }, { 220, 47 }},
        {{  66, 47 }, { 158, 47 }, {   0,  0 }, {   0,  0 }}
    };
    int zx;
    int zy;
    if (row_index < 0 || row_index >= 12) return 0;
    if (relative_cell < 0 || relative_cell > 3) return 0;
    zx = (int)k_c2900_raw[row_index][relative_cell][0];
    zy = (int)k_c2900_raw[row_index][relative_cell][1];
    if (zx == 0 && zy == 0) return 0;
    if (out_x) *out_x = zx;
    if (out_y) *out_y = zy;
    return 1;
}

static int dm1_viewport_3d_creature_front_point_index(int coord_set,
                                                      int visible_count,
                                                      int slot_index)
{
    int point_index = 4;
    if (slot_index < 0) slot_index = 0;
    if (slot_index > 3) slot_index = 3;
    if (coord_set == 1) {
        if (visible_count > 1) {
            point_index = slot_index < 2 ? slot_index : 4;
        }
    } else if (visible_count > 1) {
        point_index = slot_index;
        if (point_index > 3) point_index = 3;
    }
    return point_index;
}

int dm1_viewport_3d_c3200_creature_zone_point(int coord_set,
                                              int depth_index,
                                              int visible_count,
                                              int slot_index,
                                              int *out_x,
                                              int *out_y)
{
    /* ReDMCSB DUNVIEW.C F0115 lines 5201-5214 and 5615-5617 bind
     * creature placement through C3200_ZONE_ plus coordinate set, view
     * depth, and view cell.  These layout-696 points are viewport-local
     * center-X / bottom-Y anchors for the center lane. */
    static const short k_c3200_center[3][3][5][2] = {
        {
            {{ 83, 106 }, { 141, 106 }, { 148, 119 }, {  76, 119 }, { 112, 111 }},
            {{ 92,  83 }, { 131,  83 }, { 132,  90 }, {  91,  90 }, { 112,  85 }},
            {{ 97,  67 }, { 125,  67 }, { 129,  72 }, {  95,  72 }, { 112,  72 }}
        },
        {
            {{ 81, 119 }, { 142, 119 }, { 112, 105 }, { 112, 111 }, { 112, 119 }},
            {{ 91,  90 }, { 132,  90 }, { 112,  83 }, { 112,  85 }, { 112,  89 }},
            {{ 94,  73 }, { 128,  73 }, { 112,  70 }, { 112,  70 }, { 112,  73 }}
        },
        {
            {{ 83,  79 }, { 141,  79 }, { 148,  85 }, {  76,  85 }, { 112,  81 }},
            {{ 92,  65 }, { 131,  65 }, { 132,  67 }, {  91,  67 }, { 112,  66 }},
            {{ 95,  59 }, { 127,  59 }, { 129,  61 }, {  93,  61 }, { 112,  60 }}
        }
    };
    int point_index;
    if (coord_set < 0 || coord_set > 2) return 0;
    if (depth_index < 0) depth_index = 0;
    if (depth_index > 2) depth_index = 2;
    point_index = dm1_viewport_3d_creature_front_point_index(coord_set,
                                                             visible_count,
                                                             slot_index);
    {
        int x = (int)k_c3200_center[coord_set][depth_index][point_index][0];
        int y = (int)k_c3200_center[coord_set][depth_index][point_index][1];
        /* A zero pair is an empty source coordinate. F0115 has no generic
         * replacement placement for it. */
        if (x == 0 && y == 0) return 0;
        if (out_x) *out_x = x;
        if (out_y) *out_y = y;
    }
    return 1;
}

/* PC 3.4 layout item 696, zones C3200 + coordinate set * 65 + row * 5 +
 * view cell. F0115 (DUNVIEW.C:5615-5627) reads the row through G2033:
 * D3C, D3L, D3R, D3L2, D3R2, D2C, D2L, D2R, D1C, D1L, D1R, D0L, D0R.
 * The older releases keep side anchors in centre lane coordinates and add
 * or subtract 100 pixels for the lane. Item 696 holds the final viewport
 * columns, so a side anchor can lie outside 0..223 and F0635 clips the
 * bitmap. A zero pair is a deliberate no-draw. */
static const short k_c3200_rows[3][13][5][2] = {
        {
            {{97, 67}, {125, 67}, {129, 72}, {95, 72}, {112, 72}},
            {{35, 68}, {63, 68}, {58, 72}, {27, 72}, {45, 72}},
            {{157, 68}, {181, 67}, {200, 72}, {166, 72}, {179, 72}},
            {{-29, 70}, {3, 68}, {-2, 72}, {-40, 70}, {-15, 72}},
            {{219, 68}, {251, 70}, {267, 70}, {226, 70}, {239, 72}},
            {{92, 83}, {131, 83}, {132, 90}, {91, 90}, {112, 85}},
            {{4, 83}, {46, 83}, {35, 90}, {-20, 90}, {20, 85}},
            {{177, 83}, {224, 83}, {243, 90}, {189, 90}, {205, 85}},
            {{83, 106}, {141, 106}, {148, 119}, {76, 119}, {112, 111}},
            {{-54, 103}, {18, 108}, {1, 119}, {-99, 119}, {-21, 111}},
            {{207, 109}, {277, 103}, {321, 119}, {223, 119}, {244, 111}},
            {{0, 0}, {-33, 135}, {0, 0}, {0, 0}, {0, 0}},
            {{256, 135}, {0, 0}, {0, 0}, {0, 0}, {0, 0}}
        },
        {
            {{94, 73}, {128, 73}, {112, 70}, {112, 70}, {112, 73}},
            {{28, 73}, {58, 73}, {49, 70}, {45, 70}, {49, 73}},
            {{166, 73}, {198, 73}, {175, 70}, {179, 70}, {178, 73}},
            {{-40, 75}, {-2, 73}, {-11, 70}, {-15, 70}, {-10, 70}},
            {{226, 73}, {264, 75}, {235, 70}, {239, 70}, {233, 73}},
            {{91, 90}, {132, 90}, {112, 83}, {112, 85}, {112, 89}},
            {{-20, 90}, {35, 90}, {25, 83}, {20, 85}, {26, 89}},
            {{189, 90}, {243, 90}, {199, 83}, {205, 85}, {203, 89}},
            {{81, 119}, {142, 119}, {112, 105}, {112, 111}, {112, 119}},
            {{-97, 119}, {1, 119}, {-16, 105}, {-30, 111}, {-21, 119}},
            {{223, 119}, {321, 119}, {239, 105}, {253, 111}, {246, 119}},
            {{-115, 130}, {-17, 130}, {-43, 121}, {-53, 126}, {-44, 130}},
            {{240, 130}, {338, 130}, {266, 121}, {276, 126}, {266, 130}}
        },
        {
            {{95, 59}, {127, 59}, {129, 61}, {93, 61}, {112, 60}},
            {{39, 59}, {63, 59}, {58, 61}, {25, 61}, {45, 60}},
            {{159, 59}, {185, 59}, {201, 61}, {166, 61}, {179, 60}},
            {{-29, 59}, {3, 59}, {-2, 61}, {-40, 61}, {-15, 60}},
            {{219, 59}, {251, 59}, {267, 61}, {226, 61}, {239, 60}},
            {{92, 65}, {131, 65}, {132, 67}, {91, 67}, {112, 66}},
            {{-1, 65}, {46, 65}, {35, 67}, {-20, 67}, {20, 66}},
            {{177, 65}, {224, 65}, {243, 67}, {189, 67}, {205, 66}},
            {{83, 79}, {141, 79}, {148, 85}, {76, 85}, {112, 81}},
            {{-54, 79}, {18, 79}, {1, 85}, {-99, 85}, {-21, 81}},
            {{207, 79}, {277, 79}, {321, 85}, {223, 85}, {244, 81}},
            {{0, 0}, {-33, 96}, {0, 0}, {0, 0}, {0, 0}},
            {{256, 96}, {0, 0}, {0, 0}, {0, 0}, {0, 0}}
        }
};

int dm1_viewport_3d_c3200_creature_cell_zone_point(int coord_set,
                                                   int row_index,
                                                   int view_cell,
                                                   int *out_x,
                                                   int *out_y)
{
    const short *point;
    if (coord_set < 0 || coord_set > 2 || row_index < 0 || row_index > 12 ||
        view_cell < 0 || view_cell > 4) return 0;
    point = k_c3200_rows[coord_set][row_index][view_cell];
    if (point[0] == 0 && point[1] == 0) return 0;
    if (out_x) *out_x = (int)point[0];
    if (out_y) *out_y = (int)point[1];
    return 1;
}

int dm1_viewport_3d_c3200_creature_side_zone_point(int coord_set,
                                                   int depth_index,
                                                   int side_hint,
                                                   int visible_count,
                                                   int slot_index,
                                                   int *out_x,
                                                   int *out_y)
{
    if (coord_set < 0 || coord_set > 2) return 0;
    if (depth_index < 0) depth_index = 0;
    if (depth_index > 2) depth_index = 2;
    return dm1_viewport_3d_c3200_creature_raw_zone_point(
        coord_set, (depth_index == 0 ? 9 : depth_index == 1 ? 6 : 1) +
            (side_hint < 0 ? 0 : 1),
        visible_count, slot_index, out_x, out_y);
}

int dm1_viewport_3d_c3200_creature_raw_zone_point(int coord_set,
                                                  int row_index,
                                                  int visible_count,
                                                  int slot_index,
                                                  int *out_x,
                                                  int *out_y)
{
    return dm1_viewport_3d_c3200_creature_cell_zone_point(
        coord_set, row_index,
        dm1_viewport_3d_creature_front_point_index(coord_set, visible_count,
                                                   slot_index),
        out_x, out_y);
}

/* ReDMCSB DUNVIEW.C F0128 lines 8488-8499 dispatch D3L, D3R, then D3C
 * after resolving their map cells through DUNGEON.C F0150 lines 1371-1421.
 * F0116 lines 6406-6437 prove D3L wall/alcove handling returns before the
 * ordinary F0115 object handoff unless the front ornament is an alcove, so a
 * read-only D3L1 target excludes D3L itself while preserving the rest of the
 * F0128 draw list. */
static const DM1_ViewSquareIndex s_d3l1_no_write_allowed_squares[] = {
    DM1_VIEW_SQUARE_D4L,
    DM1_VIEW_SQUARE_D4R,
    DM1_VIEW_SQUARE_D4C,
    DM1_VIEW_SQUARE_D3L2,
    DM1_VIEW_SQUARE_D3R2,
    DM1_VIEW_SQUARE_D3R,
    DM1_VIEW_SQUARE_D3C,
    DM1_VIEW_SQUARE_D2L2,
    DM1_VIEW_SQUARE_D2R2,
    DM1_VIEW_SQUARE_D2L,
    DM1_VIEW_SQUARE_D2R,
    DM1_VIEW_SQUARE_D2C,
    DM1_VIEW_SQUARE_D1L,
    DM1_VIEW_SQUARE_D1R,
    DM1_VIEW_SQUARE_D1C,
    DM1_VIEW_SQUARE_D0L,
    DM1_VIEW_SQUARE_D0R,
    DM1_VIEW_SQUARE_D0C,
};

static const DM1_ViewportNoWriteSpec s_d3l1_no_write_spec = {
    DM1_VIEW_SQUARE_D3L,
    s_d3l1_no_write_allowed_squares,
    sizeof(s_d3l1_no_write_allowed_squares) / sizeof(s_d3l1_no_write_allowed_squares[0]),
    "F0116_DUNGEONVIEW_DrawSquareD3L",
    "DUNVIEW.C:6361-6495 F0116; DUNVIEW.C:8488-8499 F0128 D3 dispatch; DUNGEON.C:1371-1421 F0150",
    "DUNVIEW.C:6406-6437 wall case returns before F0115 unless front alcove; DUNVIEW.C:6475-6480 open-cell F0108/F0115 path"
};


/* PC34/I34E wall bitmap selection table, source-locked to the MEDIA709/720
 * draw calls in ReDMCSB DUNVIEW.C.  These entries encode the native draw
 * bitmap and the parity draw bitmap used with F0105/F0792. */

/* F0115 per-cell z-order.  ReDMCSB explicitly scans the thing list multiple
 * times for each cell: objects first, then creatures, then projectiles; after
 * all packed cells are processed it restarts once more for explosions/fluxcage. */
static const DM1_ViewportThingLayerSpec s_thing_layers[] = {
    { DM1_VIEWPORT_THING_LAYER_OBJECTS,     "objects",     "DUNVIEW.C:4567-4571,4853-4860", true,  false },
    { DM1_VIEWPORT_THING_LAYER_CREATURES,   "creatures",   "DUNVIEW.C:4573,5195-5202",      true,  false },
    { DM1_VIEWPORT_THING_LAYER_PROJECTILES, "projectiles", "DUNVIEW.C:4575-4577,5681-5883", true,  false },
    { DM1_VIEWPORT_THING_LAYER_EXPLOSIONS,  "explosions",  "DUNVIEW.C:4579-4581,5915-5933", false, true  },
};


static const DM1_ViewportProjectileOcclusionSpec s_projectile_occlusion_specs[] = {
    { DM1_VIEW_SQUARE_D0C,   0, 0, 11, "DEFS.H:2596; DUNVIEW.C:373,5675-5676,5683,5710-5715,5881-5883" },
    { DM1_VIEW_SQUARE_D1C,   3, 1,  8, "DEFS.H:2599; DUNVIEW.C:373,5667-5683,5710-5715,5881-5883" },
    { DM1_VIEW_SQUARE_D1L,   4, 1,  9, "DEFS.H:2600; DUNVIEW.C:373,5667-5683,5710-5715,5881-5883" },
    { DM1_VIEW_SQUARE_D1R,   5, 1, 10, "DEFS.H:2601; DUNVIEW.C:373,5667-5683,5710-5715,5881-5883" },
    { DM1_VIEW_SQUARE_D2C,   6, 2,  5, "DEFS.H:2602; DUNVIEW.C:373,5667-5683,5710-5715,5881-5883" },
    { DM1_VIEW_SQUARE_D2L,   7, 2,  6, "DEFS.H:2603; DUNVIEW.C:373,5667-5683,5710-5715,5881-5883" },
    { DM1_VIEW_SQUARE_D2R,   8, 2,  7, "DEFS.H:2604; DUNVIEW.C:373,5667-5683,5710-5715,5881-5883" },
    { DM1_VIEW_SQUARE_D3C,  11, 3,  0, "DEFS.H:2607; DUNVIEW.C:373,5672-5673,5683,5710-5715,5881-5883" },
    { DM1_VIEW_SQUARE_D3L,  12, 3,  1, "DEFS.H:2608; DUNVIEW.C:373,5672-5673,5683,5710-5715,5881-5883" },
    { DM1_VIEW_SQUARE_D3R,  13, 3,  2, "DEFS.H:2609; DUNVIEW.C:373,5672-5673,5683,5710-5715,5881-5883" },
    { DM1_VIEW_SQUARE_D3L2, 14, 3,  3, "DEFS.H:2610; DUNVIEW.C:373,5672-5673,5683,5710-5715,5881-5883" },
    { DM1_VIEW_SQUARE_D3R2, 15, 3,  4, "DEFS.H:2611; DUNVIEW.C:373,5672-5673,5683,5710-5715,5881-5883" },
};

static const DM1_ViewportExplosionOcclusionSpec s_explosion_occlusion_specs[] = {
    { DM1_VIEW_SQUARE_D0C,   0, 0, 14, 13, 11, true,  "DEFS.H:2596,3749,4232-4235; DUNVIEW.C:373,376-377,5920-5923,5983-6000,6031-6071,6094-6129" },
    { DM1_VIEW_SQUARE_D0L,   1, 0, 15, 14, -1, false, "DEFS.H:2597,4234-4235; DUNVIEW.C:376-377,5920-5923,6106-6129" },
    { DM1_VIEW_SQUARE_D0R,   2, 0, 16, 15, -1, false, "DEFS.H:2598,4234-4235; DUNVIEW.C:376-377,5920-5923,6106-6129" },
    { DM1_VIEW_SQUARE_D1C,   3, 1, 11, 10,  8, false, "DEFS.H:2599,4232-4235; DUNVIEW.C:373,376-377,5920-5923,5983-6000,6094-6129" },
    { DM1_VIEW_SQUARE_D1L,   4, 1, 12, 11,  9, false, "DEFS.H:2600,4232-4235; DUNVIEW.C:373,376-377,5920-5923,5983-6000,6094-6129" },
    { DM1_VIEW_SQUARE_D1R,   5, 1, 13, 12, 10, false, "DEFS.H:2601,4232-4235; DUNVIEW.C:373,376-377,5920-5923,5983-6000,6094-6129" },
    { DM1_VIEW_SQUARE_D2C,   6, 2,  8,  7,  5, false, "DEFS.H:2602,4232-4235; DUNVIEW.C:373,376-377,5920-5923,5983-6000,6094-6129" },
    { DM1_VIEW_SQUARE_D2L,   7, 2,  9,  8,  6, false, "DEFS.H:2603,4232-4235; DUNVIEW.C:373,376-377,5920-5923,5983-6000,6094-6129" },
    { DM1_VIEW_SQUARE_D2R,   8, 2, 10,  9,  7, false, "DEFS.H:2604,4232-4235; DUNVIEW.C:373,376-377,5920-5923,5983-6000,6094-6129" },
    { DM1_VIEW_SQUARE_D3C,  11, 3,  3,  2,  0, false, "DEFS.H:2607,4232-4235; DUNVIEW.C:373,376-377,5920-5923,5983-6000,6094-6129" },
    { DM1_VIEW_SQUARE_D3L,  12, 3,  4,  3,  1, false, "DEFS.H:2608,4232-4235; DUNVIEW.C:373,376-377,5920-5923,5983-6000,6094-6129" },
    { DM1_VIEW_SQUARE_D3R,  13, 3,  5,  4,  2, false, "DEFS.H:2609,4232-4235; DUNVIEW.C:373,376-377,5920-5923,5983-6000,6094-6129" },
    { DM1_VIEW_SQUARE_D3L2, 14, 3,  6,  0,  3, false, "DEFS.H:2610,4232-4235; DUNVIEW.C:373,376-377,5920-5923,5983-6000,6094-6129" },
    { DM1_VIEW_SQUARE_D3R2, 15, 3,  7,  1,  4, false, "DEFS.H:2611,4232-4235; DUNVIEW.C:373,376-377,5920-5923,5983-6000,6094-6129" },
    { DM1_VIEW_SQUARE_D4C,  16, 4,  0, -1, -1, false, "DEFS.H:2612,4234-4235; DUNVIEW.C:376-377,5920-5923,6106-6129" },
    { DM1_VIEW_SQUARE_D4L,  17, 4,  1, -1, -1, false, "DEFS.H:2613,4234-4235; DUNVIEW.C:376-377,5920-5923,6106-6129" },
    { DM1_VIEW_SQUARE_D4R,  18, 4,  2, -1, -1, false, "DEFS.H:2614,4234-4235; DUNVIEW.C:376-377,5920-5923,6106-6129" },
};

static const DM1_ViewportDoorFrontOcclusionSpec s_door_front_occlusion_specs[] = {
    { DM1_VIEW_SQUARE_D3L2, 0x0218, 0x0349, "DUNVIEW.C:6270 floor ornament under far rear pass", "DUNVIEW.C:6271 pass1 rear cells before far door", "DUNVIEW.C:6272 no separate far frame; F0111 draws C3700_ZONE_DOOR_D3L2", NULL, "DUNVIEW.C:6272 F0111 door bitmap/ornament", "DUNVIEW.C:6273-6286 pass2 front cells after door" },
    { DM1_VIEW_SQUARE_D3R2, 0x0128, 0x0439, "DUNVIEW.C:6337 floor ornament under mirrored far rear pass", "DUNVIEW.C:6338 pass1 rear cells before far door", "DUNVIEW.C:6339 no separate far frame; F0111 draws C3710_ZONE_DOOR_D3R2", NULL, "DUNVIEW.C:6339 F0111 door bitmap/ornament", "DUNVIEW.C:6340-6353 pass2 front cells after door" },
    { DM1_VIEW_SQUARE_D3L, 0x0218, 0x0349, "DUNVIEW.C:6443 floor ornament under rear pass", "DUNVIEW.C:6444 pass1 rear cells before left frame", "DUNVIEW.C:6446-6454 left/right frame draw", NULL, "DUNVIEW.C:6457 F0111 door bitmap/ornament", "DUNVIEW.C:6459 pass2 front cells after door" },
    { DM1_VIEW_SQUARE_D3R, 0x0128, 0x0439, "DUNVIEW.C:6579 floor ornament under mirrored rear pass", "DUNVIEW.C:6580 pass1 rear cells before right frame", "DUNVIEW.C:6582-6590 mirrored frame draw", "DUNVIEW.C:6592-6593 optional button before door panel", "DUNVIEW.C:6598-6599 F0111 door bitmap/ornament", "DUNVIEW.C:6601 pass2 front cells after door" },
    { DM1_VIEW_SQUARE_D3C, 0x0218, 0x0349, "DUNVIEW.C:6722 floor ornament under rear pass", "DUNVIEW.C:6723 pass1 rear cells before frame", "DUNVIEW.C:6725-6739 side frame and button draw", "DUNVIEW.C:6737-6739 optional button before door panel", "DUNVIEW.C:6744 F0111 door bitmap/ornament", "DUNVIEW.C:6746 pass2 front cells after door" },
    { DM1_VIEW_SQUARE_D2L, 0x0218, 0x0349, "DUNVIEW.C:6988 floor ornament under rear pass", "DUNVIEW.C:6989 pass1 rear cells before top frame", "DUNVIEW.C:6991-6998 top frame draw", NULL, "DUNVIEW.C:7000-7001 F0111 door bitmap/ornament", "DUNVIEW.C:7003 pass2 front cells after door" },
    { DM1_VIEW_SQUARE_D2R, 0x0128, 0x0439, "DUNVIEW.C:7181 floor ornament under mirrored rear pass", "DUNVIEW.C:7182 pass1 rear cells before top frame", "DUNVIEW.C:7184-7191 mirrored top frame draw", NULL, "DUNVIEW.C:7193-7194 F0111 door bitmap/ornament", "DUNVIEW.C:7196 pass2 front cells after door" },
    { DM1_VIEW_SQUARE_D2C, 0x0218, 0x0349, "DUNVIEW.C:7314 floor ornament under rear pass", "DUNVIEW.C:7315 pass1 rear cells before frame", "DUNVIEW.C:7317-7333 top/side frame and button draw", "DUNVIEW.C:7332-7334 optional button before door panel", "DUNVIEW.C:7339 F0111 door bitmap/ornament", "DUNVIEW.C:7341 pass2 front cells after door" },
    { DM1_VIEW_SQUARE_D1L, 0x0028, 0x0039, "DUNVIEW.C:7493 floor ornament under D1L rear pass", "DUNVIEW.C:7494 pass1 back-right cell before top frame", "DUNVIEW.C:7496-7504 top frame draw", NULL, "DUNVIEW.C:7506 F0111 door bitmap/ornament", "DUNVIEW.C:7508-7536 pass2 front-right cell after door" },
    { DM1_VIEW_SQUARE_D1R, 0x0018, 0x0049, "DUNVIEW.C:7661 floor ornament under mirrored D1R rear pass", "DUNVIEW.C:7662 pass1 back-left cell before top frame", "DUNVIEW.C:7664-7672 mirrored top frame draw", NULL, "DUNVIEW.C:7674 F0111 door bitmap/ornament", "DUNVIEW.C:7676-7704 pass2 front-left cell after door" },
    { DM1_VIEW_SQUARE_D1C, 0x0218, 0x0349, "DUNVIEW.C:7874 floor ornament under rear pass", "DUNVIEW.C:7874-7875 pass1 rear cells before frame", "DUNVIEW.C:7877-7902 top/side frame and button draw", "DUNVIEW.C:7901-7902 optional button before door panel", "DUNVIEW.C:7905-7908 F0111 door bitmap/ornament", "DUNVIEW.C:7910-7937 pass2 front cells after door" },
};

static const DM1_ViewportSideOcclusionSpec s_side_occlusion_specs[] = {
    { DM1_VIEW_SQUARE_D3L, 0x0321, "F0116_DUNGEONVIEW_DrawSquareD3L", "DUNVIEW.C:6438-6441 door-side/stairs-side branch", "DUNVIEW.C:6478-6480 floor ornament then F0115 with C0x0321" },
    { DM1_VIEW_SQUARE_D3R, 0x0412, "F0117_DUNGEONVIEW_DrawSquareD3R", "DUNVIEW.C:6574-6577 door-side/stairs-side branch", "DUNVIEW.C:6619-6621 floor ornament then F0115 with C0x0412" },
    { DM1_VIEW_SQUARE_D2L, 0x0342, "F0119_DUNGEONVIEW_DrawSquareD2L", "DUNVIEW.C:6974-6986 stairs-side falls through to door-side order", "DUNVIEW.C:7017-7027 floor ornament/ceiling pit then F0115 with C0x0342" },
    { DM1_VIEW_SQUARE_D2R, 0x0431, "F0120_DUNGEONVIEW_DrawSquareD2R_CPSF", "DUNVIEW.C:7167-7179 stairs-side falls through to door-side order", "DUNVIEW.C:7209-7219 floor ornament/ceiling pit then F0115 with C0x0431" },
    { DM1_VIEW_SQUARE_D1L, 0x0032, "F0122_DUNGEONVIEW_DrawSquareD1L", "DUNVIEW.C:7461-7491 stairs-side falls through to door-side order", "DUNVIEW.C:7524-7536 floor ornament/ceiling pit then F0115 with C0x0032" },
    { DM1_VIEW_SQUARE_D1R, 0x0041, "F0123_DUNGEONVIEW_DrawSquareD1R", "DUNVIEW.C:7629-7659 stairs-side falls through to door-side order", "DUNVIEW.C:7692-7704 floor ornament/ceiling pit then F0115 with C0x0041" },
    { DM1_VIEW_SQUARE_D0L, 0x0002, "F0125_DUNGEONVIEW_DrawSquareD0L", "DUNVIEW.C:8000-8005 door-side/teleporter branch", "DUNVIEW.C:8005 F0115 with C0x0002" },
    { DM1_VIEW_SQUARE_D0R, 0x0001, "F0126_DUNGEONVIEW_DrawSquareD0R", "DUNVIEW.C:8110-8115 door-side/teleporter branch", "DUNVIEW.C:8115 F0115 with C0x0001" },
};

static const DM1_ViewportThievesEyeDoorFrameOcclusionSpec s_thieves_eye_door_frame_occlusion_specs[] = {
    { DM1_VIEW_SQUARE_D0C, 0x0021, 728, 736,
      "DUNVIEW.C:8185-8188 D0C door-side branch checks Event73Count_ThievesEye",
      "DUNVIEW.C:8199-8201 copies G2116_DoorFrameFrontD0C into temporary bitmap and initializes M711 hole graphic",
      "DUNVIEW.C:8206-8210 resolves C736_ZONE_THIEVES_EYE_HOLE_IN_DOOR_FRAME and blits the hole into the temporary frame",
      "DUNVIEW.C:8215-8216 blits temporary frame to C728_ZONE_DOOR_FRAME_D0C before D0C common F0115",
      "DUNVIEW.C:8240,8294 break then common F0115 with C0x0021" },
};

static const DM1_ViewportPostCommandRedrawSpec s_post_command_redraw = {
    true,
    true,
    true,
    "COMMAND.C:2045-2156/F0380 pops a queued command; lines 2118-2127 pop/unlock, 2150-2156 dispatch turn/move mutations",
    "GAMELOOP.C:55-90 next loop iteration redraws F0128_DUNGEONVIEW_Draw_CPSF(G0308_i_PartyDirection, G0306_i_PartyMapX, G0307_i_PartyMapY)",
    "DRAWVIEW.C:709-722 F0097_DUNGEONVIEW_DrawViewport requests the G0296 viewport blit and waits for vertical blank",
};

static const DM1_ViewportSameViewportCaptureContract s_same_viewport_capture_contract = {
    true,
    true,
    true,
    true,
    "COMMAND.C:106-114 PC34 movement/dungeon-view mouse zones feed the original command queue labels",
    "COMMAND.C:2045-2156 F0380_COMMAND_ProcessQueue_CPSC pops one queued command and dispatches turn/move handlers",
    "CLIKMENU.C:142-174 F0365_COMMAND_ProcessTypes1To2_TurnParty mutates direction and stops waiting",
    "CLIKMENU.C:180-347 F0366_COMMAND_ProcessTypes3To6_MoveParty resolves relative movement/result ticks",
    "DUNVIEW.C:8318-8611 F0128_DUNGEONVIEW_Draw_CPSF composes G0296 from direction/mapX/mapY and calls F0097",
    "DRAWVIEW.C:709-858 F0097_DUNGEONVIEW_DrawViewport blits G0296 through the PC34 viewport-present boundary",
    "_canonical/dm1 README hashes: GRAPHICS.DAT 2c3aa836..., DUNGEON.DAT d90b6b1c..., TITLE adc7f191...",
};

static const DM1_ViewportFloorFieldOrderSpec s_floor_field_order_specs[] = {
    { DM1_VIEW_SQUARE_D3L2, 0x3421, true, true, true, true, true, false, true,
      "F0676_DrawD3L2",
      "DUNVIEW.C:6237-6252 stairs front bitmap before common floor/thing path",
      "DUNVIEW.C:6275-6278 pit bitmap before floor ornament; BUG0_64 floor ornaments can draw over open pits",
      "DUNVIEW.C:6282-6284 order then F0108 floor ornament",
      "DUNVIEW.C:6286 F0115 object/creature/projectile/explosion handoff",
      "DUNVIEW.C:6288-6289 teleporter field after F0115",
      "DUNVIEW.C:6253-6264 wall bitmap/ornament then return before F0115" },
    { DM1_VIEW_SQUARE_D3R2, 0x4312, true, true, true, true, true, false, true,
      "F0677_DrawD3R2",
      "DUNVIEW.C:6304-6319 stairs front bitmap before common floor/thing path",
      "DUNVIEW.C:6342-6345 pit bitmap before floor ornament; BUG0_64 floor ornaments can draw over open pits",
      "DUNVIEW.C:6349-6351 order then F0108 floor ornament",
      "DUNVIEW.C:6353 F0115 object/creature/projectile/explosion handoff",
      "DUNVIEW.C:6355-6356 teleporter field after F0115",
      "DUNVIEW.C:6320-6331 wall bitmap/ornament then return before F0115" },
    { DM1_VIEW_SQUARE_D3L, 0x3421, true, true, true, true, true, false, true,
      "F0116_DUNGEONVIEW_DrawSquareD3L",
      "DUNVIEW.C:6375-6405 stairs front bitmap before common floor/thing path",
      "DUNVIEW.C:6461-6472 pit bitmap before floor ornament; BUG0_64 floor ornaments can draw over open pits",
      "DUNVIEW.C:6475-6478 order then F0108 floor ornament",
      "DUNVIEW.C:6480 F0115 object/creature/projectile/explosion handoff",
      "DUNVIEW.C:6482-6495 teleporter field after F0115",
      "DUNVIEW.C:6406-6437 wall bitmap/ornament then return unless front alcove branches to F0115" },
    { DM1_VIEW_SQUARE_D3R, 0x4312, true, true, true, true, true, false, true,
      "F0117_DUNGEONVIEW_DrawSquareD3R",
      "DUNVIEW.C:6514-6544 stairs front bitmap before common floor/thing path",
      "DUNVIEW.C:6603-6614 pit bitmap before floor ornament; BUG0_64 floor ornaments can draw over open pits",
      "DUNVIEW.C:6617-6620 order then F0108 floor ornament",
      "DUNVIEW.C:6622 F0115 object/creature/projectile/explosion handoff",
      "DUNVIEW.C:6624-6638 teleporter field after F0115",
      "DUNVIEW.C:6545-6573 wall bitmap/ornament then return unless front alcove branches to F0115" },
    { DM1_VIEW_SQUARE_D3C, 0x3421, true, true, true, true, true, false, true,
      "F0118_DUNGEONVIEW_DrawSquareD3C_CPSF",
      "DUNVIEW.C:6666-6696 stairs front bitmap before common floor/thing path",
      "DUNVIEW.C:6748-6762 pit bitmap before floor ornament; BUG0_64 floor ornaments can draw over open pits",
      "DUNVIEW.C:6811-6814 order then F0108 floor ornament",
      "DUNVIEW.C:6816 F0115 object/creature/projectile/explosion handoff",
      "DUNVIEW.C:6818-6831 teleporter field after F0115",
      "DUNVIEW.C:6697-6720 wall bitmap/ornament then return unless front alcove branches to F0115" },
    { DM1_VIEW_SQUARE_D2L, 0x3421, true, true, true, true, true, false, true,
      "F0119_DUNGEONVIEW_DrawSquareD2L",
      "DUNVIEW.C:6914-6944 stairs front bitmap before common floor/thing path",
      "DUNVIEW.C:7005-7015 pit bitmap before floor ornament; BUG0_64 floor ornaments can draw over open pits",
      "DUNVIEW.C:7017-7020 order then F0108 floor ornament; ceiling pit follows before F0115",
      "DUNVIEW.C:7031 F0115 object/creature/projectile/explosion handoff",
      "DUNVIEW.C:7033-7048 teleporter field after F0115",
      "DUNVIEW.C:6945-6973 wall bitmap/ornament then return unless front alcove branches to F0115" },
    { DM1_VIEW_SQUARE_D2R, 0x4312, true, true, true, true, true, false, true,
      "F0120_DUNGEONVIEW_DrawSquareD2R_CPSF",
      "DUNVIEW.C:7065-7095 stairs front bitmap before common floor/thing path",
      "DUNVIEW.C:7198-7208 pit bitmap before floor ornament; BUG0_64 floor ornaments can draw over open pits",
      "DUNVIEW.C:7210-7213 order then F0108 floor ornament; ceiling pit follows before F0115",
      "DUNVIEW.C:7224 F0115 object/creature/projectile/explosion handoff",
      "DUNVIEW.C:7226-7240 teleporter field after F0115",
      "DUNVIEW.C:7097-7166 wall bitmap/ornament then return unless front alcove branches to F0115" },
    { DM1_VIEW_SQUARE_D2C, 0x3421, true, true, true, true, true, false, true,
      "F0121_DUNGEONVIEW_DrawSquareD2C",
      "DUNVIEW.C:7260-7288 stairs front bitmap before common floor/thing path",
      "DUNVIEW.C:7343-7353 pit bitmap before floor ornament; BUG0_64 floor ornaments can draw over open pits",
      "DUNVIEW.C:7355-7357 order then F0108 floor ornament; ceiling pit follows before F0115",
      "DUNVIEW.C:7367-7368 F0115 object/creature/projectile/explosion handoff",
      "DUNVIEW.C:7370-7388 teleporter field after F0115",
      "DUNVIEW.C:7289-7312 wall bitmap/ornament then return unless front alcove branches to F0115" },
    { DM1_VIEW_SQUARE_D2L2, 0x0000, false, false, false, false, false, false, true,
      "F0678_DrawD2L2",
      "DUNVIEW.C:6846-6865 no stairs branch in D2L2 helper",
      "DUNVIEW.C:6846-6865 no pit branch in D2L2 helper",
      "DUNVIEW.C:6846-6865 no floor ornament or F0115 cell pass in D2L2 helper",
      "DUNVIEW.C:6846-6865 no F0115 thing pass in D2L2 helper",
      "DUNVIEW.C:6863-6865 teleporter field draws directly in C707_ZONE_WALL_D2L2",
      "DUNVIEW.C:6848-6862 wall bitmap then return before teleporter field" },
    { DM1_VIEW_SQUARE_D2R2, 0x0000, false, false, false, false, false, false, true,
      "F0679_DrawD2R2",
      "DUNVIEW.C:6877-6896 no stairs branch in D2R2 helper",
      "DUNVIEW.C:6877-6896 no pit branch in D2R2 helper",
      "DUNVIEW.C:6877-6896 no floor ornament or F0115 cell pass in D2R2 helper",
      "DUNVIEW.C:6877-6896 no F0115 thing pass in D2R2 helper",
      "DUNVIEW.C:6894-6896 teleporter field draws directly in C708_ZONE_WALL_D2R2",
      "DUNVIEW.C:6879-6893 wall bitmap then return before teleporter field" },
    { DM1_VIEW_SQUARE_D1L, 0x0032, true, true, true, true, true, false, true,
      "F0122_DUNGEONVIEW_DrawSquareD1L",
      "DUNVIEW.C:7405-7435 stairs front bitmap before common floor/thing path",
      "DUNVIEW.C:7510-7520 pit bitmap before floor ornament; BUG0_64 floor ornaments can draw over open pits",
      "DUNVIEW.C:7522-7533 order then F0108 floor ornament; ceiling pit follows before F0115",
      "DUNVIEW.C:7535-7536 F0115 object/creature/projectile/explosion handoff",
      "DUNVIEW.C:7538-7555 teleporter field after F0115",
      "DUNVIEW.C:7436-7460 wall bitmap/ornament then return" },
    { DM1_VIEW_SQUARE_D1R, 0x0041, true, true, true, true, true, false, true,
      "F0123_DUNGEONVIEW_DrawSquareD1R",
      "DUNVIEW.C:7573-7603 stairs front bitmap before common floor/thing path",
      "DUNVIEW.C:7678-7688 pit bitmap before floor ornament; BUG0_64 floor ornaments can draw over open pits",
      "DUNVIEW.C:7690-7701 order then F0108 floor ornament; ceiling pit follows before F0115",
      "DUNVIEW.C:7703-7704 F0115 object/creature/projectile/explosion handoff",
      "DUNVIEW.C:7706-7722 teleporter field after F0115",
      "DUNVIEW.C:7604-7628 wall bitmap/ornament then return" },
    { DM1_VIEW_SQUARE_D0L, 0x0002, true, true, false, true, true, false, true,
      "F0125_DUNGEONVIEW_DrawSquareD0L",
      "DUNVIEW.C:7978-7988 stairs-side bitmap returns before common F0115",
      "DUNVIEW.C:7989-7998 pit bitmap falls through before F0115",
      "DUNVIEW.C:7999-8005 no floor-ornament call; ceiling pit precedes F0115",
      "DUNVIEW.C:8005 F0115 object/creature/projectile/explosion handoff with C0x0002",
      "DUNVIEW.C:8050-8059 teleporter field after F0115",
      "DUNVIEW.C:8007-8038 wall bitmap then return before F0115/field" },
    { DM1_VIEW_SQUARE_D0R, 0x0001, true, true, false, true, true, false, true,
      "F0126_DUNGEONVIEW_DrawSquareD0R",
      "DUNVIEW.C:8082-8092 stairs-side bitmap returns before common F0115",
      "DUNVIEW.C:8093-8102 pit bitmap falls through before F0115",
      "DUNVIEW.C:8103-8115 no floor-ornament call; ceiling pit precedes F0115",
      "DUNVIEW.C:8115 F0115 object/creature/projectile/explosion handoff with C0x0001",
      "DUNVIEW.C:8150-8159 teleporter field after F0115",
      "DUNVIEW.C:8117-8144 wall bitmap then return before F0115/field" },
    { DM1_VIEW_SQUARE_D0C, 0x0021, true, true, false, true, true, true, false,
      "F0127_DUNGEONVIEW_DrawSquareD0C",
      "DUNVIEW.C:8241-8273 stairs front bitmap draws and breaks before F0115",
      "DUNVIEW.C:8274-8292 pit floor/ceiling bitmap before F0115",
      "DUNVIEW.C:8284-8294 no D0C floor-ornament call in this branch; ceiling pit precedes F0115",
      "DUNVIEW.C:8294 F0115 object/creature/projectile/explosion handoff with C0x0021",
      "DUNVIEW.C:8295-8308 teleporter field after F0115",
      "DUNVIEW.C:8185-8240 door-side case breaks before common F0115; no wall case in D0C" },
};

/* Pass760: D0L2/D0R2 pair composition source lock.
 * ReDMCSB anchors: DUNVIEW.C F0108_DUNGEONVIEW_DrawFloorOrnament:3940-4011
 * (floor-ornament ordinal and MASK0x8000_FOOTPRINTS keepout);
 * DUNVIEW.C F0107:3502-3938 (wall-ornament ordinal/coordinate set);
 * DUNVIEW.C F0098:2962-3002 (floor/ceiling base);
 * DUNVIEW.C F0115:4547-4581,5180-5188,5211-5214,5668-5671
 * (thing-pass cell ordering); DUNVIEW.C:6432-6600
 * M575_VIEW_WALL_D3L_RIGHT; DEFS.H:2088,2596-2611,2668-2677,
 * 2698-2702,4045-4046; DRAWVIEW.C F0097:1-50 wall-side dispatch
 * plus DUNVIEW.C F0104:3113-3156 and F0105:3185-3247 C10 blits. */
static const DM1_ViewportD0L2D0R2F0108CompositionSpec
s_d0l2_d0r2_f0108_composition_specs[] = {
    {
        DM1_VIEW_SQUARE_D0L2, DM1_VIEW_SQUARE_D0L,
        DM1_WALL_D0L, DM1_WALL_D0R,
        DM1_PC34_ZONE_WALL_D0L, DM1_PC34_ZONE_WALL_D3L,
        0, -2, 1, 8, 2, 4,
        0x0002, 0x0000, 0x8000u, 1500, 11,
        true, true, true, true, true, true, true, true,
        true, true, true,
        "DUNVIEW.C:6432-6480 wall ornament/order path; DUNVIEW.C:8016-8038 D0L wall return",
        "DUNVIEW.C:3940-4011 F0108 floor ornament MASK0x8000 keepout",
        "DUNVIEW.C:3502-3938 F0107 wall ornament ordinal/coordinateSet",
        "DUNVIEW.C:2962-3002 F0098 floor+ceiling base",
        "DUNVIEW.C:4547-4581,5180-5188,5211-5214,5668-5671 F0115 thing-pass ordering",
        "DEFS.H:2088 C10; DEFS.H:2596-2611 view-square ordinals; DEFS.H:2668-2677/2698-2702 cell/view-wall ordinals; DEFS.H:4045-4046 C705/C706",
        "DRAWVIEW.C F0097:1-50 wall-side dispatch; DUNVIEW.C F0104:3113-3156; DUNVIEW.C F0105:3185-3247"
    },
    {
        DM1_VIEW_SQUARE_D0R2, DM1_VIEW_SQUARE_D0R,
        DM1_WALL_D0R, DM1_WALL_D0L,
        DM1_PC34_ZONE_WALL_D0R, DM1_PC34_ZONE_WALL_D3R,
        0, 2, 2, 10, 3, 6,
        0x0001, 0x0000, 0x8000u, 1500, 11,
        true, true, true, true, true, true, true, true,
        true, true, true,
        "DUNVIEW.C:6545-6600 wall ornament/order path; DUNVIEW.C:8126-8144 D0R wall return",
        "DUNVIEW.C:3940-4011 F0108 floor ornament MASK0x8000 keepout",
        "DUNVIEW.C:3502-3938 F0107 wall ornament ordinal/coordinateSet",
        "DUNVIEW.C:2962-3002 F0098 floor+ceiling base",
        "DUNVIEW.C:4547-4581,5180-5188,5211-5214,5668-5671 F0115 thing-pass ordering",
        "DEFS.H:2088 C10; DEFS.H:2596-2611 view-square ordinals; DEFS.H:2668-2677/2698-2702 cell/view-wall ordinals; DEFS.H:4045-4046 C705/C706",
        "DRAWVIEW.C F0097:1-50 wall-side dispatch; DUNVIEW.C F0104:3113-3156; DUNVIEW.C F0105:3185-3247"
    },
};

static const DM1_ViewportWallDrawSpec s_wall_draw_specs[] = {
    { DM1_VIEW_SQUARE_D3L2, DM1_WALL_D3L2, DM1_WALL_D3R2, true,  false, DM1_PC34_ZONE_WALL_D3L2, true,  false, 3, -2, 0,   25, 44,  49,  "F0676_DrawD3L2",                  "DUNVIEW.C:6254-6260", "DUNVIEW.C:6263-6264 wall ornament then return" },
    { DM1_VIEW_SQUARE_D3R2, DM1_WALL_D3R2, DM1_WALL_D3L2, true,  false, DM1_PC34_ZONE_WALL_D3R2, true,  false, 3,  2, 180, 25, 44,  49,  "F0677_DrawD3R2",                  "DUNVIEW.C:6321-6327", "DUNVIEW.C:6330-6331 wall ornament then return" },
    { DM1_VIEW_SQUARE_D3L,  DM1_WALL_D3L,  DM1_WALL_D3R,  true,  false, DM1_PC34_ZONE_WALL_D3L,  true,  true,  3, -1, 7,   25, 83,  49,  "F0116_DUNGEONVIEW_DrawSquareD3L", "DUNVIEW.C:6421-6427", "DUNVIEW.C:6432-6437 front alcove branches to F0115, else return" },
    { DM1_VIEW_SQUARE_D3R,  DM1_WALL_D3R,  DM1_WALL_D3L,  true,  false, DM1_PC34_ZONE_WALL_D3R,  true,  true,  3,  1, 134, 25, 83,  49,  "F0117_DUNGEONVIEW_DrawSquareD3R", "DUNVIEW.C:6554-6564", "DUNVIEW.C:6568-6573 front alcove branches to F0115, else return" },
    { DM1_VIEW_SQUARE_D3C,  DM1_WALL_D3C,  DM1_WALL_D3C,  true,  true,  DM1_PC34_ZONE_WALL_D3C,  true,  true,  3,  0, 77,  25, 70,  49,  "F0118_DUNGEONVIEW_DrawSquareD3C_CPSF", "DUNVIEW.C:6707-6714", "DUNVIEW.C:6716-6720 front alcove branches to F0115, else return" },
    { DM1_VIEW_SQUARE_D2L2, DM1_WALL_D2L2, DM1_WALL_D2R2, true,  false, DM1_PC34_ZONE_WALL_D2L2, true,  false, 2, -2, 0,   24, 8,   52,  "F0678_DrawD2L2",                  "DUNVIEW.C:6849-6858", "DUNVIEW.C:6848-6862 wall case returns" },
    { DM1_VIEW_SQUARE_D2R2, DM1_WALL_D2R2, DM1_WALL_D2L2, true,  false, DM1_PC34_ZONE_WALL_D2R2, true,  false, 2,  2, 216, 24, 8,   52,  "F0679_DrawD2R2",                  "DUNVIEW.C:6880-6889", "DUNVIEW.C:6882-6893 wall case returns" },
    { DM1_VIEW_SQUARE_D2L,  DM1_WALL_D2L,  DM1_WALL_D2R,  true,  false, DM1_PC34_ZONE_WALL_D2L,  true,  true,  2, -1, 0,   20, 75,  71,  "F0119_DUNGEONVIEW_DrawSquareD2L", "DUNVIEW.C:6954-6964", "DUNVIEW.C:6968-6973 front alcove branches to F0115, else return" },
    { DM1_VIEW_SQUARE_D2R,  DM1_WALL_D2R,  DM1_WALL_D2L,  true,  false, DM1_PC34_ZONE_WALL_D2R,  true,  true,  2,  1, 149, 20, 75,  71,  "F0120_DUNGEONVIEW_DrawSquareD2R_CPSF", "DUNVIEW.C:7105-7115", "DUNVIEW.C:7119-7123 front alcove branch; DUNVIEW.C:7166 blocker return" },
    { DM1_VIEW_SQUARE_D2C,  DM1_WALL_D2C,  DM1_WALL_D2C,  true,  true,  DM1_PC34_ZONE_WALL_D2C,  true,  true,  2,  0, 59,  19, 106, 74,  "F0121_DUNGEONVIEW_DrawSquareD2C", "DUNVIEW.C:7299-7306", "DUNVIEW.C:7308-7312 front alcove branches to F0115, else return" },
    { DM1_VIEW_SQUARE_D1L,  DM1_WALL_D1L,  DM1_WALL_D1R,  true,  false, DM1_PC34_ZONE_WALL_D1L,  true,  false, 1, -1, 0,   9,  60,  111, "F0122_DUNGEONVIEW_DrawSquareD1L", "DUNVIEW.C:7445-7455", "DUNVIEW.C:7459-7460 side ornament then return" },
    { DM1_VIEW_SQUARE_D1R,  DM1_WALL_D1R,  DM1_WALL_D1L,  true,  false, DM1_PC34_ZONE_WALL_D1R,  true,  false, 1,  1, 164, 9,  60,  111, "F0123_DUNGEONVIEW_DrawSquareD1R", "DUNVIEW.C:7613-7623", "DUNVIEW.C:7627-7628 side ornament then return" },
    { DM1_VIEW_SQUARE_D1C,  DM1_WALL_D1C,  DM1_WALL_D1C,  true,  true,  DM1_PC34_ZONE_WALL_D1C,  false, true,  1,  0, 32,  9,  160, 111, "F0124_DUNGEONVIEW_DrawSquareD1C", "DUNVIEW.C:7833-7840", "DUNVIEW.C:7842-7843 front alcove draws F0115; no side cells behind D1C" },
    { DM1_VIEW_SQUARE_D0L,  DM1_WALL_D0L,  DM1_WALL_D0R,  true,  false, DM1_PC34_ZONE_WALL_D0L,  true,  false, 0, -1, 0,   0,  33,  136, "F0125_DUNGEONVIEW_DrawSquareD0L", "DUNVIEW.C:8016-8033", "DUNVIEW.C:8036-8038 wall case returns" },
    { DM1_VIEW_SQUARE_D0R,  DM1_WALL_D0R,  DM1_WALL_D0L,  true,  false, DM1_PC34_ZONE_WALL_D0R,  true,  false, 0,  1, 191, 0,  33,  136, "F0126_DUNGEONVIEW_DrawSquareD0R", "DUNVIEW.C:8126-8139", "DUNVIEW.C:8142-8144 wall case returns" },
};

static const uint8_t *dm1_viewport_3d_selected_wall_bitmap(const DM1_Viewport3DState *state,
                                                           const uint8_t *bm_base,
                                                           DM1_WallSetIndex selected_wall)
{
    const uint8_t *pixels = NULL;
    int width = 0;
    int height = 0;

    if (!state || selected_wall < 0 || selected_wall >= DM1_WALL_SET_COUNT) return NULL;

    /* CSB stores G2107's 15 cells as individual C093..C107 IMG3 records.
     * The DM1 atlas is only a legacy fallback and is never live-CSB input. */
    if (state->graphic_provider_callback &&
        state->graphic_provider_callback(
            state->graphic_provider_user_data,
            dm1_v1_graphic_wallset0_index_pc34((int)selected_wall),
            &pixels, &width, &height) &&
        pixels && width > 0 && height > 0) {
        return pixels;
    }
    if (!bm_base) return NULL;

    /* ReDMCSB PC34/I34E selects the G2107_WallSet[] entry first, then
     * F0105 flips that selected native bitmap horizontally when parity is
     * active.  Do not index G3048/G3071 here after selecting the opposite
     * wall, or side lanes such as F0676 D3L2 can double-swap back to the
     * original wall.  Source: DUNVIEW.C:6254-6260,6321-6327,6849-6889;
     * F0128 restores G3071 only after the whole draw in lines 8577-8579. */
    return bm_base + (int)state->wall_set_native[selected_wall] * DM1_VIEWPORT_BYTE_WIDTH;
}

/* F31 C696 C718..734, resolved by F0635 with the native bitmap dimensions.
 * The PC Graphic558 tables identify the call sites here. Their rectangles
 * describe a different viewport layout. C728 is centered like D0C. */
int dm1_viewport_3d_f31_door_frame_origin_pc34(
    const int *frame, int *out_x, int *out_y)
{
    static const struct {
        const int *(*table)(void);
        int x, y;
    } origins[] = {
        {dm1_v1_g0164_table_pc34, 16, 27},
        {dm1_v1_g0165_table_pc34, 192, 26},
        {dm1_v1_g0166_table_pc34, 82, 27},
        {dm1_v1_g0167_table_pc34, 132, 27},
        {dm1_v1_g0168_table_pc34, 65, 21},
        {dm1_v1_g0169_table_pc34, 141, 21},
        {dm1_v1_g0170_table_pc34, 44, 13},
        {dm1_v1_g0171_table_pc34, 155, 13},
        {dm1_v1_g0172_table_pc34, 96, 0},
        {dm1_v1_g0173_table_pc34, 6, 22},
        {dm1_v1_g0174_table_pc34, 77, 21},
        {dm1_v1_g0175_table_pc34, 160, 22},
        {dm1_v1_g0176_table_pc34, 0, 14},
        {dm1_v1_g0177_table_pc34, 61, 12},
        {dm1_v1_g0178_table_pc34, 122, 14}
    };
    if (!frame || !out_x || !out_y) return 0;
    for (size_t i = 0; i < sizeof(origins) / sizeof(origins[0]); ++i) {
        if (frame == origins[i].table()) {
            *out_x = origins[i].x;
            *out_y = origins[i].y;
            return 1;
        }
    }
    return 0;
}

/* F0104/F0105 use the Graphic558 door-frame coordinates themselves, not a
 * wall frame with a guessed crop.  Keep this source route callback-owned so
 * CSB can only draw pixels decoded from its active GRAPHICS.DAT package.
 * ReDMCSB DUNVIEW.C:598-599,6734-6735. */
static int dm1_viewport_3d_draw_source_door_frame(
    DM1_Viewport3DState *state, int graphic_index, const int *frame, int flipped)
{
    const uint8_t *pixels = NULL;
    int width = 0, height = 0;
    int draw_width, draw_height;
    int clipped_width, clipped_height;
    int origin_x, origin_y;
    int x, y;

    if (!state || !frame || !state->viewport_pixels ||
        !state->graphic_provider_callback ||
        !state->graphic_provider_callback(state->graphic_provider_user_data,
                                          graphic_index, &pixels,
                                          &width, &height) ||
        !pixels) return 0;
    if (state->door_draw_callback) state->door_draw_callback(state->door_draw_user_data);
    origin_x = frame[0];
    origin_y = frame[2];
    draw_width = frame[1] - frame[0] + 1;
    draw_height = frame[3] - frame[2] + 1;
    if (state->fmtowns_background_parity &&
        dm1_viewport_3d_f31_door_frame_origin_pc34(frame, &origin_x, &origin_y)) {
        draw_width = DM1_VIEWPORT_WIDTH - origin_x;
        draw_height = DM1_VIEWPORT_HEIGHT - origin_y;
    }
    if (draw_width <= 0 || draw_height <= 0 || width <= 0 || height <= 0)
        return 0;
    /* ReDMCSB DUNVIEW.C:3394-3472 F0791 passes native bitmap dimensions to
     * F0132 after F0635 resolves the destination zone. The zone may be wider
     * than a platform's source bitmap (F31 M659 is 102x4 while
     * G0177's D1C top zone is 128x4); F0132 clips to the supplied source
     * extent.  Rejecting that valid pair suppresses the rest of F0111 too. */
    clipped_width = width < draw_width ? width : draw_width;
    clipped_height = height < draw_height ? height : draw_height;
    for (y = 0; y < clipped_height; ++y) {
        uint8_t *dst = state->viewport_pixels +
            (origin_y + y) * state->viewport_stride + origin_x;
        const uint8_t *src = pixels + y * width;
        for (x = 0; x < clipped_width; ++x) {
            uint8_t pixel = src[flipped ? clipped_width - 1 - x : x];
            if (pixel != COLOR_TRANSPARENT) dst[x] = pixel;
        }
    }
    return 1;
}

/* ReDMCSB DUNVIEW.C F0127:8199-8216 copies M654/G2116 into G0074, then
 * F0630 resolves M711/C041 with source offset (32,0), width 32 and native
 * height 95 (COORD.C:158,1939-1995). F0654 applies it at C736's D0C-frame
 * zone with C09 transparency before F0656 writes G0172 with C10
 * transparency. Keep the whole composition local and source-owned: a
 * missing or undersized C041 leaves the destination untouched. */
static int dm1_viewport_3d_draw_source_d0c_thieves_eye_door_frame(
    DM1_Viewport3DState *state)
{
    enum { FRAME_WIDTH = 32, FRAME_HEIGHT = 123, HOLE_SRC_X = 32,
           HOLE_WIDTH = 32, HOLE_HEIGHT = 95, HOLE_DST_Y = 19,
           GOLD_TRANSPARENT = 9 };
    const int *frame = dm1_v1_g0172_table_pc34();
    const uint8_t *door_pixels = NULL;
    const uint8_t *hole_pixels = NULL;
    uint8_t temporary[FRAME_WIDTH * FRAME_HEIGHT];
    int door_width = 0, door_height = 0;
    int hole_width = 0, hole_height = 0;
    int x, y;

    if (!state || !state->viewport_pixels || !state->graphic_provider_callback ||
        state->event73_count_thieves_eye <= 0 ||
        !state->graphic_provider_callback(state->graphic_provider_user_data, 86,
                                          &door_pixels, &door_width, &door_height) ||
        !state->graphic_provider_callback(state->graphic_provider_user_data, 41,
                                          &hole_pixels, &hole_width, &hole_height) ||
        !door_pixels || !hole_pixels || door_width < FRAME_WIDTH ||
        door_height < FRAME_HEIGHT || hole_width < HOLE_SRC_X + HOLE_WIDTH ||
        hole_height < HOLE_HEIGHT) {
        return 0;
    }
    memcpy(temporary, door_pixels, sizeof(temporary));
    for (y = 0; y < HOLE_HEIGHT; ++y) {
        for (x = 0; x < HOLE_WIDTH; ++x) {
            uint8_t pixel = hole_pixels[y * hole_width + HOLE_SRC_X + x];
            if (pixel != GOLD_TRANSPARENT) {
                temporary[(HOLE_DST_Y + y) * FRAME_WIDTH + x] = pixel;
            }
        }
    }
    for (y = 0; y < FRAME_HEIGHT; ++y) {
        uint8_t *dst = state->viewport_pixels +
            (frame[2] + y) * state->viewport_stride + frame[0];
        for (x = 0; x < FRAME_WIDTH; ++x) {
            uint8_t pixel = temporary[y * FRAME_WIDTH + x];
            if (pixel != COLOR_TRANSPARENT) dst[x] = pixel;
        }
    }
    return 1;
}

static int dm1_viewport_3d_has_source_door_frame(
    DM1_Viewport3DState *state, int graphic_index, const int *frame)
{
    const uint8_t *pixels = NULL;
    int width = 0, height = 0;
    int draw_width, draw_height;

    if (!state || !frame || !state->graphic_provider_callback ||
        !state->graphic_provider_callback(state->graphic_provider_user_data,
                                          graphic_index, &pixels,
                                          &width, &height) ||
        !pixels) return 0;
    draw_width = frame[1] - frame[0] + 1;
    draw_height = frame[3] - frame[2] + 1;
    /* F0791 clips the decoded bitmap against the selected zone; the bitmap
     * need not fill the whole viewport rectangle. */
    return draw_width > 0 && draw_height > 0 && width > 0 && height > 0;
}

static int dm1_viewport_3d_classify_grid_cell(int cell)
{
    /* ReDMCSB: DEFS.H M034_SQUARE_TYPE is square >> 5; DUNGEON.C F0172
     * derives closed fakewalls/door-stair orientation from that raw byte.
     * Some legacy Firestaff callers pass normalized element IDs 0..6, so
     * keep those stable while making raw DUNGEON.DAT bytes render correctly.
     * The grid must not pass F0172 extended aspects 16..19; 0x10 is a valid
     * raw wall byte carrying MASK0x0010_THING_LIST_PRESENT. */
    if (cell >= DM1_VP_ELEMENT_WALL && cell <= DM1_VP_ELEMENT_FAKEWALL) {
        return cell;
    }
    return (((unsigned int)cell) & 0xFFu) >> 5;
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_init
 *
 * Source: VIEWPORT.C F0564_VIEWPORT_InitializeBitPlanes (line 16)
 *   Sets up source/destination bitplane pointers for the 224×136 viewport.
 *   Amiga: 4 bitplanes, each M091_BITPLANE_SIZE(224, 136) bytes.
 *   PC34: single chunky 8-bit buffer, stride = width.
 * ──────────────────────────────────────────────────────────────────────── */
void dm1_viewport_3d_init(DM1_Viewport3DState *state,
                          uint8_t *viewport_pixels,
                          int viewport_stride)
{
    memset(state, 0, sizeof(*state));
    state->viewport_pixels = viewport_pixels;
    state->viewport_stride = viewport_stride > 0 ? viewport_stride
                                                  : DM1_VIEWPORT_WIDTH;
    state->floor_area = viewport_pixels +
                        DM1_VIEWPORT_FLOOR_Y * state->viewport_stride;
    state->floor_graphic  = -1;
    state->ceiling_graphic = -2;
    state->floor_ceiling_dirty = true;

    /* Default wall set indices (ReDMCSB DUNVIEW.C G2107, I34E section).
     * Negative values = derived bitmap offset from wall set base. */
    static const int16_t default_wall_set[DM1_WALL_SET_COUNT] = {
        -17, -16, -15, -14, -13,   /* D0R, D0L, D1R, D1L, D1C */
         -9,  -8, -12, -11, -10,   /* D2R2, D2L2, D2R, D2L, D2C */
         -4,  -3,  -7,  -6,  -5    /* D3R2, D3L2, D3R, D3L, D3C */
    };
    memcpy(state->wall_set, default_wall_set, sizeof(default_wall_set));
    memcpy(state->wall_set_native, default_wall_set, sizeof(default_wall_set));

    /* Default door frame indices (DUNVIEW.C G2110-G2120, I34E) */
    static const int16_t default_door_frames[DM1_DOOR_FRAME_COUNT] = {
        -35, -33, -34, -32, -30, -31,  /* Top: D1R,D1L,D1LCR,D2R,D2L,D2LCR */
        -29, -28, -27, -26, -25, -24   /* Front D0C, Right D1C, Left D1C..D3L */
    };
    memcpy(state->door_frames, default_door_frames, sizeof(default_door_frames));
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_load_wall_set
 *
 * Source: DUNVIEW.C F0096_DUNGEONVIEW_LoadCurrentMapGraphics_CPSDF (line 2225)
 *   Loads wall set bitmaps based on map's wall set index.
 *   Creates flipped variants via F0099.
 *   Sets up door frame bitmaps, floor/ceiling from floor set.
 *
 * In the original, this loads actual bitmap data from GRAPHICS.DAT.
 * Our implementation sets the index offsets; actual bitmap loading
 * is deferred to the asset system.
 * ──────────────────────────────────────────────────────────────────────── */
void dm1_viewport_3d_load_wall_set(DM1_Viewport3DState *state,
                                   int wall_set_index,
                                   int floor_set_index)
{
    (void)wall_set_index; /* Index used by asset loader, not stored here */

    /* Floor/ceiling graphic indices.
     * ReDMCSB DUNVIEW.C line 126-127: G2108_Floor = -1, G2109_Ceiling = -2
     * These are derived bitmap indices relative to the floor set base. */
    state->floor_graphic  = -1;
    state->ceiling_graphic = -2;
    (void)floor_set_index;

    /* Copy native wall set as backup for parity restore.
     * ReDMCSB F0128 line 8575: restores G3071_WallSetNotFlipped → G2107 */
    memcpy(state->wall_set_native, state->wall_set, sizeof(state->wall_set));

    /* Build flipped wall set.
     * ReDMCSB DUNVIEW.C G3048_WallSetFlipped[15] (I34E, line ~230):
     * Mirrors L↔R within each depth group. */
    static const int flip_map[DM1_WALL_SET_COUNT] = {
        1,  0,  3,  2,  4,   /* D0R↔D0L, D1R↔D1L, D1C stays */
        6,  5,  8,  7,  9,   /* D2R2↔D2L2, D2R↔D2L, D2C stays */
       11, 10, 13, 12, 14    /* D3R2↔D3L2, D3R↔D3L, D3C stays */
    };
    for (int i = 0; i < DM1_WALL_SET_COUNT; i++) {
        state->wall_set_flipped[i] = state->wall_set_native[flip_map[i]];
    }

    state->floor_ceiling_dirty = true;
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_draw_floor_ceiling
 *
 * Source: DUNVIEW.C F0098_DUNGEONVIEW_DrawFloorAndCeiling (line 2962)
 *   Amiga A20E path:
 *     1. Clear black area (37 lines × 4 bitplanes)
 *     2. Copy ceiling bitmap → viewport top (29 lines)
 *     3. Copy floor bitmap → viewport floor area (70 lines)
 *   PC34 (F20E/I34E) path:
 *     1. STARTUP2.C:621-622 lays out C079 (224×39) followed by C078
 *        (224×97) as the complete 224×136 aperture.
 *     2. F0674_F0128_sub: copies that cached ceiling/floor pair via
 *        GetBitmapPointer; there is no Amiga black inter-band.
 *
 * The legacy 29/70 path retains the source's non-PC geometry.  The PC3.4
 * path consumes the complete cached pair. Do not manufacture floor/ceiling
 * pixels when a GRAPHICS.DAT provider cannot supply the selected source
 * graphics.
 * ──────────────────────────────────────────────────────────────────────── */
static void dm1_viewport_3d_copy_background_row(
    uint8_t *dst, const uint8_t *src, bool flip)
{
    if (!flip) {
        memcpy(dst, src, DM1_VIEWPORT_WIDTH);
        return;
    }
    for (int x = 0; x < DM1_VIEWPORT_WIDTH; ++x)
        dst[x] = src[DM1_VIEWPORT_WIDTH - 1 - x];
}

void dm1_viewport_3d_draw_floor_ceiling(DM1_Viewport3DState *state)
{
    uint8_t *vp = state->viewport_pixels;
    int stride = state->viewport_stride;
    const uint8_t *ceiling_pixels = NULL;
    const uint8_t *floor_pixels = NULL;
    int ceiling_width = 0;
    int ceiling_height = 0;
    int floor_width = 0;
    int floor_height = 0;

    /* F31 DUNVIEW.C F0128:8363,8408-8410 selects both flipped
     * cached bitmaps on odd parity. F0098:2995-2996 copies both. */
    if (state->graphic_provider_callback &&
        state->graphic_provider_callback(
            state->graphic_provider_user_data, state->ceiling_graphic,
            &ceiling_pixels, &ceiling_width, &ceiling_height) &&
        state->graphic_provider_callback(
            state->graphic_provider_user_data, state->floor_graphic,
            &floor_pixels, &floor_width, &floor_height) &&
        ceiling_pixels && floor_pixels &&
        ceiling_width >= DM1_VIEWPORT_WIDTH &&
        floor_width >= DM1_VIEWPORT_WIDTH &&
        ceiling_height >= DM1_PC34_VIEWPORT_CEILING_H &&
        floor_height >= DM1_PC34_VIEWPORT_FLOOR_H) {
        /* PC 3.4: STARTUP2.C:621-622 derives G0086/G0087 from C079/C078's
         * actual byte counts. F0674 therefore copies the complete 39-row
         * ceiling and 97-row floor pair with no Amiga black inter-band. */
        for (int y = 0; y < DM1_PC34_VIEWPORT_CEILING_H; y++) {
            dm1_viewport_3d_copy_background_row(
                vp + y * stride, ceiling_pixels + y * ceiling_width,
                state->fmtowns_background_parity ? state->parity_flip :
                state->native_floor_ceiling_parity && !state->parity_flip);
        }
        for (int y = 0; y < DM1_PC34_VIEWPORT_FLOOR_H; y++) {
            dm1_viewport_3d_copy_background_row(
                vp + (DM1_PC34_VIEWPORT_FLOOR_Y + y) * stride, floor_pixels + y * floor_width,
                state->fmtowns_background_parity ? state->parity_flip :
                state->native_floor_ceiling_parity && state->parity_flip);
        }
        state->floor_ceiling_dirty = false;
        return;
    }

    ceiling_pixels = NULL;
    floor_pixels = NULL;
    ceiling_width = ceiling_height = 0;
    floor_width = floor_height = 0;

    /* ReDMCSB STARTUP2.C:579 points G0086 at row 29. DUNVIEW.C
     * F0098 clears its 37-row band before copying ceiling and floor.
     * Keep the existing origin for other viewport owners. */
    const int black_y = state->csb_native_door_floor_ornaments
        ? DM1_VIEWPORT_CEILING_H : 0;
    for (int y = 0; y < DM1_VIEWPORT_BLACK_AREA_H; y++) {
        memset(vp + (black_y + y) * stride, 0, (size_t)DM1_VIEWPORT_WIDTH);
    }

    if (state->graphic_provider_callback &&
        state->graphic_provider_callback(
            state->graphic_provider_user_data, state->ceiling_graphic,
            &ceiling_pixels, &ceiling_width, &ceiling_height) &&
        ceiling_pixels && ceiling_width >= DM1_VIEWPORT_WIDTH &&
        ceiling_height >= DM1_VIEWPORT_CEILING_H) {
        for (int y = 0; y < DM1_VIEWPORT_CEILING_H; y++) {
            dm1_viewport_3d_copy_background_row(
                vp + y * stride, ceiling_pixels + y * ceiling_width,
                state->fmtowns_background_parity ? state->parity_flip :
                state->native_floor_ceiling_parity && !state->parity_flip);
        }
    }

    if (state->graphic_provider_callback &&
        state->graphic_provider_callback(
            state->graphic_provider_user_data, state->floor_graphic,
            &floor_pixels, &floor_width, &floor_height) &&
        floor_pixels && floor_width >= DM1_VIEWPORT_WIDTH &&
        floor_height >= DM1_VIEWPORT_FLOOR_H) {
        for (int y = 0; y < DM1_VIEWPORT_FLOOR_H; y++) {
            dm1_viewport_3d_copy_background_row(
                vp + (DM1_VIEWPORT_FLOOR_Y + y) * stride, floor_pixels + y * floor_width,
                state->fmtowns_background_parity ? state->parity_flip :
                state->native_floor_ceiling_parity && state->parity_flip);
        }
    }

    state->floor_ceiling_dirty = false;
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_copy_and_flip_h
 *
 * Source: DUNVIEW.C F0099_DUNGEONVIEW_CopyBitmapAndFlipHorizontal (line 3018)
 *   Amiga (A20E) path:
 *     F0007_MAIN_CopyBytes(src, dst, byteWidth * height);
 *     F0130_VIDEO_FlipHorizontal(dst, byteWidth, height);
 *   PC34 (I34E) path:
 *     F0655_CopyBitmapAndFlip(src, dst, MASK0x0001_FLIP_HORIZONTAL);
 *
 * Creates a horizontally mirrored copy. For each row, pixels are
 * reversed left-to-right.
 * ──────────────────────────────────────────────────────────────────────── */
void dm1_viewport_3d_copy_and_flip_h(const uint8_t *src, uint8_t *dst,
                                     int width, int height)
{
    if (width <= 0 || height <= 0 || !src || !dst) return;

    for (int y = 0; y < height; y++) {
        const uint8_t *src_row = src + y * width;
        uint8_t *dst_row = dst + y * width;
        for (int x = 0; x < width; x++) {
            dst_row[x] = src_row[width - 1 - x];
        }
    }
}

/* ReDMCSB DUNVIEW.C F0128:8370-71/8433-34 selects which source floor or
 * ceiling is mirrored; F0099:3018-45 reverses each row independently. */
int dm1_viewport_3d_flip_floor_ceiling_for_parity(
    uint8_t *viewport, uint8_t *scratch, size_t scratch_bytes,
    int floor_y, int floor_height, int ceiling_height, int flip_floor)
{
    int flip_height = flip_floor ? floor_height : ceiling_height;
    int flip_y = flip_floor ? floor_y : 0;
    size_t bytes;

    if (!viewport || !scratch || floor_y < 0 || floor_height <= 0 ||
        floor_height > DM1_VIEWPORT_HEIGHT ||
        floor_y > DM1_VIEWPORT_HEIGHT - floor_height ||
        ceiling_height <= 0 ||
        ceiling_height > DM1_VIEWPORT_HEIGHT || flip_height <= 0 ||
        (size_t)flip_height > scratch_bytes / DM1_VIEWPORT_WIDTH) {
        return 0;
    }

    dm1_viewport_3d_copy_and_flip_h(
        viewport + (size_t)flip_y * DM1_VIEWPORT_WIDTH, scratch,
        DM1_VIEWPORT_WIDTH, flip_height);
    bytes = (size_t)DM1_VIEWPORT_WIDTH * (size_t)flip_height;
    memcpy(viewport + (size_t)flip_y * DM1_VIEWPORT_WIDTH, scratch, bytes);
    return 1;
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_draw_wall
 *
 * Source: DUNVIEW.C F0100_DUNGEONVIEW_DrawWallSetBitmap (line 3048)
 *   Amiga (A20E):
 *     if (frame[C4_BYTE_WIDTH]) {
 *       F0132_VIDEO_Blit(bitmap, viewport, frame, frame[C6_X], frame[C7_Y],
 *                        frame[C4_BYTE_WIDTH], C112_BYTE_WIDTH_VIEWPORT,
 *                        C10_COLOR_FLESH, frame[C5_HEIGHT], C136_HEIGHT_VIEWPORT);
 *     }
 *   Blits with transparency (skips pixels matching color 10).
 * ──────────────────────────────────────────────────────────────────────── */
/* A native GRAPHICS.DAT record has its own decoded dimensions.  The
 * platform's F0132 blit uses those dimensions, not the PC34 frame stride.
 * In particular F31 M646 records can be smaller than the PC34 frame. */
static void dm1_viewport_3d_draw_indexed_wall_material(
    DM1_Viewport3DState *state, const uint8_t *pixels,
    int width, int height, const DM1_WallFrame *frame, bool mirrored,
    bool opaque)
{
    DM1_ViewportBlitClipGate gate;
    int x, y;
    if (!state || !state->viewport_pixels || !pixels || !frame ||
        width <= 0 || height <= 0) return;
    gate = dm1_viewport_3d_resolve_wall_blit_clip_gate(frame, width, height);
    if (!gate.visible) return;
    for (y = 0; y < gate.height; ++y) {
        const uint8_t *src = pixels + (size_t)(gate.src_y + y) * (size_t)width;
        uint8_t *dst = state->viewport_pixels +
            (size_t)(gate.dst_y + y) * (size_t)state->viewport_stride + gate.dst_x;
        for (x = 0; x < gate.width; ++x) {
            uint8_t pixel = src[mirrored ? width - 1 - gate.src_x - x
                                         : gate.src_x + x];
            if (opaque || pixel != COLOR_TRANSPARENT) dst[x] = pixel;
        }
    }
}

void dm1_viewport_3d_draw_indexed_wall(
    DM1_Viewport3DState *state, const uint8_t *pixels,
    int width, int height, const DM1_WallFrame *frame, bool mirrored)
{
    dm1_viewport_3d_draw_indexed_wall_material(
        state, pixels, width, height, frame, mirrored, false);
}

/* Source-backed CSB walls must retain the dimensions returned by the
 * graphic provider. The legacy DM1 atlas still uses the original frame
 * stride and its established blit path. */
static void dm1_viewport_3d_draw_selected_wall(
    DM1_Viewport3DState *state, const uint8_t *atlas,
    DM1_WallSetIndex wall, const DM1_WallFrame *frame, bool mirrored)
{
    const uint8_t *pixels = NULL;
    int width = 0, height = 0;
    if (!state || !frame) return;
    if (state->source_graphics_required) {
        int graphic = dm1_v1_graphic_wallset0_index_pc34((int)wall);
        if (graphic >= 0 && state->graphic_provider_callback &&
            state->graphic_provider_callback(state->graphic_provider_user_data,
                graphic, &pixels, &width, &height)) {
            /* F0765 in F0118/F0121/F0124 uses
             * CM1_COLOR_NO_TRANSPARENCY for the center wall. */
            const bool opaque = state->csb_native_wall_front_ornaments &&
                (wall == DM1_WALL_D3C || wall == DM1_WALL_D2C ||
                 wall == DM1_WALL_D1C);
            dm1_viewport_3d_draw_indexed_wall_material(
                state, pixels, width, height, frame, mirrored, opaque);
        }
        return;
    }
    pixels = dm1_viewport_3d_selected_wall_bitmap(state, atlas, wall);
    if (mirrored) dm1_viewport_3d_draw_wall_parity_mirrored(state, pixels, frame);
    else dm1_viewport_3d_draw_wall(state, pixels, frame);
}

void dm1_viewport_3d_draw_wall(DM1_Viewport3DState *state,
                               const uint8_t *wall_bitmap,
                               const DM1_WallFrame *frame)
{
    if (!state || !frame || frame->byte_width == 0 || frame->height == 0 || !wall_bitmap) return;

    DM1_ViewportBlitClipGate gate = dm1_viewport_3d_resolve_wall_blit_clip_gate(frame, frame->byte_width, frame->height);
    if (!gate.visible) return;

    uint8_t *vp = state->viewport_pixels;
    int vp_stride = state->viewport_stride;
    int bw = frame->byte_width;

    for (int y = 0; y < gate.height; y++) {
        const uint8_t *src_row = wall_bitmap + (gate.src_y + y) * bw + gate.src_x;
        uint8_t *dst_row = vp + (gate.dst_y + y) * vp_stride + gate.dst_x;

        for (int x = 0; x < gate.width; x++) {
            uint8_t pixel = src_row[x];
            if (pixel != COLOR_TRANSPARENT) {
                dst_row[x] = pixel;
            }
        }
    }
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_draw_wall_opaque
 *
 * Source: DUNVIEW.C F0101_DUNGEONVIEW_DrawWallSetBitmapWithoutTransparency (line 3065)
 *   CHANGE7_15_OPTIMIZATION: no transparency check for center walls.
 *   Amiga (A20E):
 *     F0132_VIDEO_Blit(..., CM1_COLOR_NO_TRANSPARENCY, ...);
 * ──────────────────────────────────────────────────────────────────────── */
void dm1_viewport_3d_draw_wall_opaque(DM1_Viewport3DState *state,
                                      const uint8_t *wall_bitmap,
                                      const DM1_WallFrame *frame)
{
    if (!state || !frame || frame->byte_width == 0 || frame->height == 0 || !wall_bitmap) return;

    DM1_ViewportBlitClipGate gate = dm1_viewport_3d_resolve_wall_blit_clip_gate(frame, frame->byte_width, frame->height);
    if (!gate.visible) return;

    uint8_t *vp = state->viewport_pixels;
    int vp_stride = state->viewport_stride;
    int bw = frame->byte_width;

    for (int y = 0; y < gate.height; y++) {
        const uint8_t *src_row = wall_bitmap + (gate.src_y + y) * bw + gate.src_x;
        uint8_t *dst_row = vp + (gate.dst_y + y) * vp_stride + gate.dst_x;
        memcpy(dst_row, src_row, (size_t)gate.width);
    }
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_draw_door
 *
 * Source: DUNVIEW.C F0102_DUNGEONVIEW_DrawDoorBitmap (line 3082)
 *   Draws from G0074_puc_Bitmap_Temporary (our state->temp_bitmap).
 *   Amiga (A20E):
 *     F0132_VIDEO_Blit(G0074_puc_Bitmap_Temporary, viewport, frame, ...
 *                      C10_COLOR_FLESH, ...);
 * ──────────────────────────────────────────────────────────────────────── */
void dm1_viewport_3d_draw_door(DM1_Viewport3DState *state,
                               const DM1_WallFrame *frame)
{
    if (!state || !state->temp_bitmap) return;
    /* F0102 passes F0128's G0074 through the same C10 route as F0104. */
    dm1_viewport_3d_draw_floor_pit_or_stairs_bitmap(
        state, state->temp_bitmap, frame);
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_draw_door_frame_flipped
 *
 * Source: DUNVIEW.C F0103_DUNGEONVIEW_DrawDoorFrameBitmapFlippedHorizontally (line 3096)
 *   1. F0130_VIDEO_FlipHorizontal(bitmap, frame[C4_BYTE_WIDTH], frame[C5_HEIGHT])
 *   2. F0132_VIDEO_Blit(bitmap, viewport, frame, ..., C10_COLOR_FLESH, ...)
 *
 * Flips the source bitmap in-place, then blits with transparency.
 * Note: modifies the source bitmap (same as original).
 * ──────────────────────────────────────────────────────────────────────── */
void dm1_viewport_3d_draw_door_frame_flipped(DM1_Viewport3DState *state,
                                             const uint8_t *frame_bitmap,
                                             const DM1_WallFrame *frame)
{
    /* F0103's post-flip C10 blit has the same source-owned scratch contract
     * as F0105. Source: DUNVIEW.C:3096-3108, 3185-3204. */
    dm1_viewport_3d_draw_floor_pit_or_stairs_bitmap_flipped(
        state, frame_bitmap, frame);
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_draw_wall_parity_mirrored
 *
 * Source: DUNVIEW.C:8016-8038 (F0125 D0L), 8126-8139 (F0126 D0R),
 *         6849-6858 (F0678 D2L2), 6880-6889 (F0679 D2R2),
 *         6240-6264 (F0676 D3L2), 6304-6331 (F0677 D3R2),
 *         3185-3204 (F0105) + 3018-3045 (F0099).
 * The parity side-wall route selects the opposite lane's native bitmap
 * (G2107_WallSet[C00/C01 swap]) and mirrors it horizontally into the
 * caller's own zone.  G0074 is NOT admitted on this route, so the mirror
 * is produced by sampling the source columns in reverse through the same
 * C10-transparent clip route as F0104 — pixel-identical to the
 * F0099 -> G0074 -> F0104 chain (flipped scratch column src_x + x holds
 * source column byteWidth - 1 - (src_x + x)) with no scratch span.
 * ──────────────────────────────────────────────────────────────────────────── */
void dm1_viewport_3d_draw_wall_parity_mirrored(DM1_Viewport3DState *state,
                                               const uint8_t *wall_bitmap,
                                               const DM1_WallFrame *frame)
{
    if (!state || !frame || frame->byte_width == 0 || frame->height == 0 ||
        !wall_bitmap) {
        return;
    }

    {
        int bw = frame->byte_width;
        DM1_ViewportBlitClipGate gate = dm1_viewport_3d_resolve_wall_blit_clip_gate(
            frame, bw, frame->height);
        if (gate.visible) {
            uint8_t *vp = state->viewport_pixels;
            int vp_stride = state->viewport_stride;
            int x, y;
            for (y = 0; y < gate.height; ++y) {
                const uint8_t *src_row = wall_bitmap + (gate.src_y + y) * bw;
                uint8_t *dst_row = vp + (gate.dst_y + y) * vp_stride + gate.dst_x;
                for (x = 0; x < gate.width; ++x) {
                    uint8_t pixel = src_row[bw - 1 - (gate.src_x + x)];
                    if (pixel != COLOR_TRANSPARENT) {
                        dst_row[x] = pixel;
                    }
                }
            }
        }
    }
}

void dm1_viewport_3d_draw_floor_pit_or_stairs_bitmap(
    DM1_Viewport3DState *state,
    const uint8_t *bitmap,
    const DM1_WallFrame *frame)
{
    /* ReDMCSB F0104 is a C10-transparent bitmap-to-viewport blit. Its
     * caller owns graphic selection and G0163 destination geometry. */
    dm1_viewport_3d_draw_wall(state, bitmap, frame);
}

void dm1_viewport_3d_draw_floor_pit_or_stairs_bitmap_flipped(
    DM1_Viewport3DState *state,
    const uint8_t *bitmap,
    const DM1_WallFrame *frame)
{
    if (!state || !frame || frame->byte_width == 0 || frame->height == 0 ||
        !bitmap) {
        return;
    }

    int bw = frame->byte_width;
    int bh = frame->height;
    size_t needed = (size_t)bw * (size_t)bh;

    /* F0128 allocates and owns G0074_puc_Bitmap_Temporary before dispatching
     * F0103/F0105. A host allocation here can make an unadmitted viewport
     * look valid, so a missing or undersized source scratch span is a strict
     * no-draw. The parity side-wall route does not pass through this helper;
     * it mirrors through dm1_viewport_3d_draw_wall_parity_mirrored instead.
     * Source: DUNVIEW.C:8318-8335, 3096-3108, 3185-3204. */
    if (!state->temp_bitmap || state->temp_bitmap_size < (int)needed) return;

    /* DUNVIEW.C:3197-3204 F0105: F0099 -> G0074, then F0104. */
    dm1_viewport_3d_copy_and_flip_h(bitmap, state->temp_bitmap, bw, bh);
    dm1_viewport_3d_draw_floor_pit_or_stairs_bitmap(
        state, state->temp_bitmap, frame);
}

int dm1_v1_viewport_draw_door_button_pc34(uint8_t *dst,
                                          int dst_width,
                                          int dst_height,
                                          int dst_stride,
                                          int door_button_ordinal,
                                          DM1_ViewDoorButtonIndex view_index,
                                          const DM1_DoorButtonBitmapSpan *spans,
                                          size_t span_count)
{
    if (!dst || dst_width <= 0 || dst_height <= 0 || dst_stride < dst_width) return 0;
    if (door_button_ordinal <= 0) return 0;
    if (view_index < 0 || view_index >= DM1_VIEW_DOOR_BUTTON_COUNT) return 0;

    /* ReDMCSB F0110 lines 4159-4163 converts the ordinal to a zero-based
     * door-button index, then selects G0208[coordinateSet][viewIndex]. */
    size_t span_index = (size_t)(door_button_ordinal - 1) *
                        (size_t)DM1_VIEW_DOOR_BUTTON_COUNT +
                        (size_t)view_index;
    if (!spans || span_index >= span_count) return 0;

    const DM1_DoorButtonBitmapSpan *span = &spans[span_index];
    const DM1_WallFrame *frame = &span->frame;
    if (!span->pixels || span->source_width <= 0 || span->source_height <= 0) return 0;

    int src_x = frame->blit_x;
    int src_y = frame->blit_y;
    int dst_x = frame->left_x;
    int dst_y = frame->top_y;
    int width = (int)frame->right_x - (int)frame->left_x + 1;
    int height = (int)frame->bottom_y - (int)frame->top_y + 1;
    if (width <= 0 || height <= 0) return 0;

    if (dst_x < 0) { src_x -= dst_x; width += dst_x; dst_x = 0; }
    if (dst_y < 0) { src_y -= dst_y; height += dst_y; dst_y = 0; }
    if (src_x < 0) { dst_x -= src_x; width += src_x; src_x = 0; }
    if (src_y < 0) { dst_y -= src_y; height += src_y; src_y = 0; }
    if (dst_x + width > dst_width) width = dst_width - dst_x;
    if (dst_y + height > dst_height) height = dst_height - dst_y;
    if (src_x + width > span->source_width) width = span->source_width - src_x;
    if (src_y + height > span->source_height) height = span->source_height - src_y;
    if (width <= 0 || height <= 0) return 0;

    int written = 0;
    for (int y = 0; y < height; ++y) {
        const uint8_t *src_row = span->pixels + (src_y + y) * span->source_width + src_x;
        uint8_t *dst_row = dst + (dst_y + y) * dst_stride + dst_x;
        for (int x = 0; x < width; ++x) {
            uint8_t pixel = src_row[x];
            /* ReDMCSB F0110 lines 4204-4207 delegates to F0132 with
             * C10_COLOR_FLESH, so source pixel 10 is transparent. */
            if (pixel != COLOR_TRANSPARENT) {
                dst_row[x] = pixel;
                ++written;
            }
        }
    }
    return written;
}

/* DUNVIEW.C F0110:4159-4212 selects C1950 + G0197[0] + view.
 * I34E GRAPHICS.DAT C696 records 1950..1953 are centered (type 0)
 * at (199,41), (139,43), (153,45), (171,48), parent 4 -> 3.
 * Native M634 (item 453) is 8x9. F0675 scales by 14/21/32; DEFS.H M078
 * rounds dimensions before COORD.C F0635 centers each bitmap.
 * The older G0208 frames belong to MEDIA009 and are retained below. */
const DM1_WallFrame *dm1_v1_viewport_get_native_pc34_door_button_frame(
    int door_button_ordinal, DM1_ViewDoorButtonIndex view_index)
{
    static const DM1_WallFrame frames[DM1_VIEW_DOOR_BUTTON_COUNT] = {
        {197, 199, 39, 42, 3, 4, 0, 0},
        {137, 139, 41, 44, 3, 4, 0, 0},
        {150, 154, 42, 47, 5, 6, 0, 0},
        {167, 174, 43, 51, 8, 9, 0, 0}
    };
    if (door_button_ordinal != 1 || view_index < 0 ||
        view_index >= DM1_VIEW_DOOR_BUTTON_COUNT) return NULL;
    return &frames[view_index];
}

const DM1_WallFrame *dm1_v1_viewport_get_door_button_frame_pc34(int door_button_ordinal,
                                                                 DM1_ViewDoorButtonIndex view_index)
{
    if (door_button_ordinal != 1) return NULL;
    if (view_index < 0 || view_index >= DM1_VIEW_DOOR_BUTTON_COUNT) return NULL;
    return &s_door_button_frames[view_index];
}

const uint8_t *dm1_v1_viewport_get_door_button_palette_remap_pc34(
    DM1_ViewDoorButtonIndex view_index)
{
    switch (view_index) {
        case DM1_VIEW_DOOR_BUTTON_D3R:
        case DM1_VIEW_DOOR_BUTTON_D3C:
            return s_door_button_d3_palette_remap;
        case DM1_VIEW_DOOR_BUTTON_D2C:
            return s_door_button_d2_palette_remap;
        case DM1_VIEW_DOOR_BUTTON_D1C:
            return NULL;
        default:
            return NULL;
    }
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_draw_frame
 *
 * Source: DUNVIEW.C F0128_DUNGEONVIEW_Draw_CPSF (line 8318)
 *
 * Main rendering entry point. The draw order is:
 *   1. Check if floor/ceiling needs redraw → F0098
 *   2. Allocate temp bitmap (largest = 160×111)
 *   3. Compute parity: G0076 = (mapX + mapY + direction) & 1
 *   4. If parity: flip floor, swap to flipped wall set
 *   5. Draw D4L, D4R, D4C far background objects
 *   6. Draw D3L2, D3R2 far-side PC34/I34E wall lanes
 *   7. Draw D3L → D3R → D3C (depth 3, all lanes)
 *   8. Draw D2L2, D2R2 (if applicable)
 *   9. Draw D2L → D2R → D2C (depth 2)
 *  10. Draw D1L → D1R → D1C (depth 1)
 *  11. Draw D0L → D0R → D0C (depth 0 = party square)
 *  12. Restore native wall set if parity was set
 *  13. Free temp bitmap
 *  14. Call F0097 to blit viewport to screen
 *  15. Anticipate next frame: draw floor/ceiling
 *
 * Each DrawSquare function (F0116-F0127):
 *   1. F0172_DUNGEON_SetSquareAspect → gets element type, ornaments, etc.
 *   2. switch (element):
 *      - WALL: draw wall bitmap, draw wall ornaments, check alcoves
 *      - CORRIDOR/PIT/TELEPORTER: draw floor ornament, items/creatures
 *      - DOOR_FRONT: draw floor ornament, door pass 1, door frame,
 *                    door bitmap, door pass 2
 *      - STAIRS_FRONT: draw stair bitmap
 *      - DOOR_SIDE/STAIRS_SIDE: draw as corridor
 *   3. If teleporter: draw field effect
 *
 * Our implementation provides the structural framework; actual square
 * aspect queries depend on the dungeon data module.
 * ──────────────────────────────────────────────────────────────────────── */
/* MEDIA720 F0128, in the Amiga and FM Towns editions of CSB, interleaves the
 * extra lateral squares with each depth. */
static int csb_interleaves_outer_walls(const DM1_Viewport3DState *state)
{
    return (state->fmtowns_background_parity || state->native_floor_ceiling_parity) &&
        state->csb_native_wall_front_ornaments;
}

/* The ordinary wall pass otherwise precedes the extra-square pass. */
static void draw_f31_extra_wall_pair(DM1_Viewport3DState *state,
                                     int direction, int map_x, int map_y,
                                     int depth)
{
    const DM1_ViewSquareIndex squares[2] = {
        depth == 3 ? DM1_VIEW_SQUARE_D3L2 : DM1_VIEW_SQUARE_D2L2,
        depth == 3 ? DM1_VIEW_SQUARE_D3R2 : DM1_VIEW_SQUARE_D2R2
    };
    if (!csb_interleaves_outer_walls(state)) return;
    for (int side = 0; side < 2; ++side) {
        int16_t x = 0, y = 0;
        int cell, element, lateral = side ? 2 : -2;
        dm1_viewport_3d_resolve_relative_map_xy(direction, depth, lateral,
                                               map_x, map_y, &x, &y);
        cell = dm1_viewport_3d_get_dungeon_element(state, x, y);
        element = state->dungeon_aspect_grid ? cell :
            dm1_viewport_3d_classify_grid_cell(cell);
        /* F0128 calls F0676/F0677 before F0116/F0117 and
         * F0678/F0679 before F0119/F0120. At D2 the outer
         * functions draw only walls and teleporter fields. */
        if (depth != 3 && element != DM1_VP_ELEMENT_WALL &&
            element != DM1_VP_ELEMENT_TELEPORTER) continue;
        dm1_viewport_3d_notify_pre_square_draw(state, squares[side], depth, lateral);
        if (depth == 3)
            dm1_viewport_3d_draw_csb_back_wall(state, squares[side], direction, x, y);
        else
            dm1_viewport_3d_draw_csb_near_wall(state, squares[side], direction, x, y);
    }
}

void dm1_viewport_3d_draw_frame(DM1_Viewport3DState *state,
                                int direction, int map_x, int map_y)
{
    /* Store party state for coordinate transforms */
    state->party_direction = (int16_t)direction;
    state->party_map_x = (int16_t)map_x;
    state->party_map_y = (int16_t)map_y;

    /* Step 1: Draw floor and ceiling if dirty.
     * ReDMCSB F0128 line 8340:
     *   if (G0297_B_DrawFloorAndCeilingRequested)
     *     F0098_DUNGEONVIEW_DrawFloorAndCeiling(); */
    state->parity_flip = ((map_x + map_y + direction) & 1) != 0;
    if (state->floor_ceiling_dirty) {
        dm1_viewport_3d_draw_floor_ceiling(state);
    }

    /* Step 2: The F0128 parity was computed before the background
     * so the native Amiga floor and ceiling could use it as well. */

    /* Step 3: PC34/I34E parity is applied per draw call.
     * ReDMCSB DUNVIEW.C lines 6254-6260, 6321-6327, 6421-6427, etc.:
     *   side walls select the opposite G2107_WallSet[] entry and call F0105
     *   to flip horizontally; center walls pass G0076 to F0792.  Keep the
     *   native G2107 order stable in state->wall_set and use
     *   dm1_viewport_3d_select_wall_bitmap() at integration points. */

    /* Steps 4-11: Draw all visible squares back-to-front.
     *
     * ReDMCSB F0128 lines 8435-8542:
     *   For each square position, compute map coordinates using
     *   F0150_DUNGEON_UpdateMapCoordinatesAfterRelativeMovement,
     *   then call the appropriate DrawSquare function.
     *
     * The draw order ensures correct depth occlusion:
     *   Farthest squares drawn first, nearest last.
     *   Within each depth: left, right, then center.
     *
     * Each DrawSquare function queries the dungeon map for the
     * square type at the computed coordinates, then draws the
     * appropriate wall/door/stairs/floor artwork.
     *
     * Our structural framework calls the wall drawing primitives
     * for each depth position. The actual square type queries
     * require integration with the dungeon data module
     * (dm1_v1_dungeon_square_structs_pc34_compat). */

    /* ------------------------------------------------------------------
     * Door frame draw dispatch -- ReDMCSB DUNVIEW.C per-square F0104/F0105.
     *
     * Pattern (e.g. D3C, DUNVIEW.C:6725-6739 MEDIA720_I34E):
     *   LEFT  frame: F0104(G2119, C722) -> dm1_viewport_3d_draw_wall()
     *   RIGHT frame: F0105(G2119, C723) -> dm1_viewport_3d_draw_door_frame_flipped()
     *
     * F0104 draws the native bitmap; F0105 copies the same bitmap to the
     * temp buffer, flips it horizontally (dm1_viewport_3d_copy_and_flip_h),
     * then blits with transparency -- horizontal mirror for the right side.
     *
     * G21xx values from ReDMCSB DEFS.H:4040-4057 (I34E media set):
     *   G2110 = DoorFrameTopD1R   (D1L/D1R shared top bar)
     *   G2112 = DoorFrameTopD1LCR (D1C top bar)
     *   G2113 = DoorFrameTopD2R   (D2R top bar)
     *   G2114 = DoorFrameTopD2L   (D2L top bar)
     *   G2115 = DoorFrameTopD2LCR (D2C top bar, shared with D2L/D2R)
     *   G2117 = DoorFrameLeftD1C  (D1C left frame)
     *   G2118 = DoorFrameLeftD2C  (D2C left frame)
     *   G2119 = DoorFrameLeftD3C  (D3C frame + D3R right = G2119 mirrored)
     *   G2120 = DoorFrameLeftD3L  (D3L left frame + D3R right = G2120 mirrored)
     *
     * Zone constants (DEFS.H:4076-4093, MEDIA720):
     *   C718=ZONE_DOOR_FRAME_LEFT_D3L  C719=ZONE_DOOR_FRAME_RIGHT_D3L
     *   C722=ZONE_DOOR_FRAME_LEFT_D3C  C723=ZONE_DOOR_FRAME_RIGHT_D3C
     *   C724=ZONE_DOOR_FRAME_LEFT_D2C  C725=ZONE_DOOR_FRAME_RIGHT_D2C
     *   C729=ZONE_DOOR_FRAME_TOP_D2L   C731=ZONE_DOOR_FRAME_TOP_D2R
     *   C726=ZONE_DOOR_FRAME_LEFT_D1C C727=ZONE_DOOR_FRAME_RIGHT_D1C
     *   C733=ZONE_DOOR_FRAME_TOP_D1C   C734=ZONE_DOOR_FRAME_TOP_D1R
     *
     * Bitmap source: g_dm1_wall_frame_bitmaps (legacy nibble-packed path).
     * M11 production draws door frames via M11_AssetLoader_Load zone blits.
     * Guard draw calls with bitmap != NULL for diagnostic/test paths.
     * ------------------------------------------------------------------ */

    /* Wall frame bitmap base pointer (legacy nibble-packed path).
     * NULL means no legacy bitmaps wired; draw calls are no-ops.
     * Each bitmap is DM1_VIEWPORT_BYTE_WIDTH (224) bytes wide.
     * Indexed by G21xx ordinal (absolute value, 14..22 range). */
    extern const uint8_t *g_dm1_wall_frame_bitmaps;
    const uint8_t *bm_base = g_dm1_wall_frame_bitmaps;
    const int BMP_STRIDE = DM1_VIEWPORT_BYTE_WIDTH; /* 224 bytes/row */

    /* -- Depth 3 door frames -- */
    draw_f31_extra_wall_pair(state, direction, map_x, map_y, 3);

    /* F0116/F0117 own the complete D3L/D3R element switch.  In particular,
     * their door frames are only drawn by C17_ELEMENT_DOOR_FRONT, not before
     * F0172 has identified the square. */
    {
        int16_t d3l_x = 0, d3l_y = 0, d3r_x = 0, d3r_y = 0;
        dm1_viewport_3d_resolve_relative_map_xy(direction, 3, -1, map_x, map_y,
                                                 &d3l_x, &d3l_y);
        dm1_viewport_3d_resolve_relative_map_xy(direction, 3, 1, map_x, map_y,
                                                 &d3r_x, &d3r_y);
        dm1_viewport_3d_draw_d3_side_square(state, DM1_VIEW_SQUARE_D3L,
                                             d3l_x, d3l_y);
        dm1_viewport_3d_draw_d3_side_square(state, DM1_VIEW_SQUARE_D3R,
                                             d3r_x, d3r_y);
    }

    /* D3C -- center square at depth 3.
     * DUNVIEW.C:6707-6714 wall case draws wall + F0107 ornament and returns.
     * DUNVIEW.C:6725-6739 door-front case draws left + right pair from G2119. */
    {
        int16_t d3c_x = 0, d3c_y = 0;
        int d3c_cell, d3c_element, center_result;
        dm1_viewport_3d_resolve_relative_map_xy(direction, 3, 0, map_x, map_y,
                                                 &d3c_x, &d3c_y);
        d3c_cell = dm1_viewport_3d_get_dungeon_element(state, d3c_x, d3c_y);
        d3c_element = state->dungeon_aspect_grid ? d3c_cell :
            dm1_viewport_3d_classify_grid_cell(d3c_cell);
        dm1_viewport_3d_notify_pre_square_draw(
            state, DM1_VIEW_SQUARE_D3C, 3, 0);
        center_result = dm1_viewport_3d_draw_center_wall_element(
            state, DM1_VIEW_SQUARE_D3C, (int)d3c_x, (int)d3c_y);
        /* F0118:6668-6693 draws C19 front stairs in C803/C816,
         * then falls through to the floor ornament and things. */
        if (center_result == 2 && d3c_element == DM1_VP_ELEMENT_STAIRS_FRONT &&
            state->media720_stairs_base > 0)
            dm1_viewport_3d_draw_csb_f31_stairs_front(
                state, DM1_VIEW_SQUARE_D3C, d3c_x, d3c_y, 803, 0);
        if (center_result == 2 && d3c_element == DM1_VP_ELEMENT_PIT)
            (void)dm1_viewport_3d_draw_floor_pit_zone(
                state, DM1_VIEW_SQUARE_D3C, d3c_x, d3c_y, 51, 0, 0, 853);
        if (center_result == 2)
            dm1_viewport_3d_draw_csb_f31_floor_ornament(
                state, DM1_VIEW_SQUARE_D3C, 3, 3, 0);
        /* MEDIA720 F0118:6825-6831 draws the D3C teleporter field
         * after the open-square F0108/F0115 route, in C704. */
        if (state->csb_native_door_floor_ornaments &&
            center_result == 2 && d3c_element == DM1_VP_ELEMENT_TELEPORTER)
            dm1_viewport_3d_draw_field(state, 3, 0, 0x1C);
        if (center_result == 0) {
        /* F0118:6722 calls F0108 before the rear thing pass
             * and the D3C door frame. */
            if (state->csb_native_door_floor_ornaments)
                dm1_viewport_3d_draw_csb_f31_floor_ornament(
                    state, DM1_VIEW_SQUARE_D3C, 3, 3, 0);
            /* MEDIA720 F0118 uses C722/C723 with native M657.
             * A33 C696 resolves the 10x42 bitmap at (82,27)/(132,27).
             * The PC frame tables are wider and have different anchors. */
            static const int amiga_left[8] = {82, 91, 27, 68, 5, 42, 0, 0};
            static const int amiga_right[8] = {132, 141, 27, 68, 5, 42, 0, 0};
            const int *left_frame = state->native_floor_ceiling_parity
                ? amiga_left : dm1_v1_g0166_table_pc34();
            const int *right_frame = state->native_floor_ceiling_parity
                ? amiga_right : dm1_v1_g0167_table_pc34();
            /* M657_GRAPHIC_WALLSET_0_DOOR_FRAME_LEFT_D3C is record 89;
             * F0096 advances it by the active wall-set's 40-record span.
             * The provider owns that mapping and rejects missing source. */
            if (!dm1_viewport_3d_draw_source_door_frame(
                    state, 89, left_frame, 0)) {
                const DM1_WallFrame *fr =
                    wall_frame_for_state(state, DM1_VIEW_SQUARE_D3C);
                /* A source-verified CSB session must not revive this legacy
                 * atlas path when the exact G2119 record is absent. */
                if (!state->source_graphics_required && fr && bm_base) {
                    dm1_viewport_3d_draw_wall(state,
                                              bm_base + 19 * BMP_STRIDE, fr);
                    dm1_viewport_3d_draw_door_frame_flipped(
                        state, bm_base + 19 * BMP_STRIDE, fr);
                }
            } else {
                (void)dm1_viewport_3d_draw_source_door_frame(
                    state, 89, right_frame, 1);
                dm1_viewport_3d_notify_door_front_transaction(
                    state, d3c_x, d3c_y, DM1_VIEW_DOOR_BUTTON_D3C);
            }
        }
    }

    /* -- Depth 2 door frames -- */
    draw_f31_extra_wall_pair(state, direction, map_x, map_y, 2);

    /* D2L -- side square at depth 2 left.
     * DUNVIEW.C:6954-6964 wall case draws wall + F0107 ornament and returns.
     * DUNVIEW.C:6991-6998 door-front case draws top frame via G2114. */
    {
        int16_t d2l_x = 0, d2l_y = 0;
        int d2l_cell, d2l_element;
        dm1_viewport_3d_resolve_relative_map_xy(direction, 2, -1, map_x, map_y,
                                                 &d2l_x, &d2l_y);
        d2l_cell = dm1_viewport_3d_get_dungeon_element(state, d2l_x, d2l_y);
        d2l_element = state->dungeon_aspect_grid ? d2l_cell :
            dm1_viewport_3d_classify_grid_cell(d2l_cell);
        dm1_viewport_3d_notify_pre_square_draw(
            state, DM1_VIEW_SQUARE_D2L, 2, -1);
        int side_result = dm1_viewport_3d_draw_side_wall_element(
            state, DM1_VIEW_SQUARE_D2L, (int)d2l_x, (int)d2l_y);
        if (side_result == 2)
            dm1_viewport_3d_draw_csb_f31_stairs_front(
                state, DM1_VIEW_SQUARE_D2L, d2l_x, d2l_y, 805, 0);
        if (side_result == 2)
            dm1_viewport_3d_draw_csb_f31_stairs_side(
                state, DM1_VIEW_SQUARE_D2L, d2l_x, d2l_y, 826, 0);
        if (side_result == 2)
            (void)dm1_viewport_3d_draw_floor_pit_zone(
                state, DM1_VIEW_SQUARE_D2L, d2l_x, d2l_y, 52, 58, 0, 855);
        if (side_result == 2)
            dm1_viewport_3d_draw_csb_f31_floor_ornament(
                state, DM1_VIEW_SQUARE_D2L, 5, 5, 0);
        dm1_viewport_3d_notify_ceiling_pit(state, DM1_VIEW_SQUARE_D2L, 2, -1);
        /* MEDIA720 F0119 draws C710/C711 after F0115. */
        if (!state->csb_defer_d1c_teleporter_field &&
            state->csb_native_door_floor_ornaments &&
            d2l_element == DM1_VP_ELEMENT_TELEPORTER)
            dm1_viewport_3d_draw_field(state, 2, -1, 0x1C);
        if (!side_result && d2l_element == DM1_VP_ELEMENT_DOOR_FRONT) {
            /* F0119 calls F0108 before the rear thing pass
             * and door frame. */
            if (state->csb_native_door_floor_ornaments)
                dm1_viewport_3d_draw_csb_f31_floor_ornament(
                    state, DM1_VIEW_SQUARE_D2L, 5, 5, 0);
            const DM1_WallFrame *fr = wall_frame_for_state(state, DM1_VIEW_SQUARE_D2L);
            /* G2114 is an F0753 alias of M660/G2115.  F0121 writes its
             * source pixels through the G0173 D2L top zone.  Do not revive
             * the legacy atlas in a source-verified CSB session if M660 is
             * absent.  ReDMCSB DUNVIEW.C:604,6991-6998; STARTUP2.C:646-648. */
            /* MEDIA720 C729 places the native M660 bitmap at (6,22).
             * Amiga's bitmap is 70x3; the PC G0173 strip is 60x3. */
            static const int amiga_frame[8] = {6, 75, 22, 24, 35, 3, 0, 0};
            const int *frame = state->native_floor_ceiling_parity
                ? amiga_frame : dm1_v1_g0173_table_pc34();
            if (dm1_viewport_3d_draw_source_door_frame(
                    state, 92, frame, 0)) {
                /* F0119:6991-6998 draws the top frame before F0111.
                 * The left view has no F0110 button. */
                dm1_viewport_3d_notify_door_front_transaction(
                    state, d2l_x, d2l_y, DM1_VIEW_DOOR_TRANSACTION_D2L);
            } else if (!state->source_graphics_required && fr && bm_base) {
                dm1_viewport_3d_draw_wall(state, bm_base + 18 * BMP_STRIDE, fr);
            }
        }
    }

    /* D2R -- side square at depth 2 right.
     * DUNVIEW.C:7105-7115 wall case draws wall + F0107 ornament and returns.
     * DUNVIEW.C:7184-7191 door-front case draws top frame via G2113. */
    {
        int16_t d2r_x = 0, d2r_y = 0;
        int d2r_cell, d2r_element;
        dm1_viewport_3d_resolve_relative_map_xy(direction, 2, 1, map_x, map_y,
                                                 &d2r_x, &d2r_y);
        d2r_cell = dm1_viewport_3d_get_dungeon_element(state, d2r_x, d2r_y);
        d2r_element = state->dungeon_aspect_grid ? d2r_cell :
            dm1_viewport_3d_classify_grid_cell(d2r_cell);
        dm1_viewport_3d_notify_pre_square_draw(
            state, DM1_VIEW_SQUARE_D2R, 2, 1);
        int side_result = dm1_viewport_3d_draw_side_wall_element(
            state, DM1_VIEW_SQUARE_D2R, (int)d2r_x, (int)d2r_y);
        if (side_result == 2)
            dm1_viewport_3d_draw_csb_f31_stairs_front(
                state, DM1_VIEW_SQUARE_D2R, d2r_x, d2r_y, 807, 1);
        if (side_result == 2)
            dm1_viewport_3d_draw_csb_f31_stairs_side(
                state, DM1_VIEW_SQUARE_D2R, d2r_x, d2r_y, 827, 1);
        if (side_result == 2)
            (void)dm1_viewport_3d_draw_floor_pit_zone(
                state, DM1_VIEW_SQUARE_D2R, d2r_x, d2r_y, 52, 58, 1, 857);
        if (side_result == 2)
            dm1_viewport_3d_draw_csb_f31_floor_ornament(
                state, DM1_VIEW_SQUARE_D2R, 7, 7, 1);
        dm1_viewport_3d_notify_ceiling_pit(state, DM1_VIEW_SQUARE_D2R, 2, 1);
        /* MEDIA720 F0120 draws C710/C711 after F0115. */
        if (!state->csb_defer_d1c_teleporter_field &&
            state->csb_native_door_floor_ornaments &&
            d2r_element == DM1_VP_ELEMENT_TELEPORTER)
            dm1_viewport_3d_draw_field(state, 2, 1, 0x1C);
        if (!side_result && d2r_element == DM1_VP_ELEMENT_DOOR_FRONT) {
            /* F0120 calls F0108 before the rear thing pass
             * and door frame. */
            if (state->csb_native_door_floor_ornaments)
                dm1_viewport_3d_draw_csb_f31_floor_ornament(
                    state, DM1_VIEW_SQUARE_D2R, 7, 7, 1);
            const DM1_WallFrame *fr = wall_frame_for_state(state, DM1_VIEW_SQUARE_D2R);
            /* G2113 aliases M660/G2115 and F0120 uses G0175's D2R zone.
             * The decoded source is native in both cases; G0175 owns its
             * horizontal viewport placement.  ReDMCSB DUNVIEW.C:606,
             * 7184-7191; STARTUP2.C:646-648. */
            /* MEDIA720 C731 is right-anchored at 223+6. The native
             * 70x3 M660 bitmap starts at x=160 and clips at x=223. */
            static const int amiga_frame[8] = {160, 223, 22, 24, 32, 3, 0, 0};
            const int *frame = state->native_floor_ceiling_parity
                ? amiga_frame : dm1_v1_g0175_table_pc34();
            if (dm1_viewport_3d_draw_source_door_frame(state, 92, frame, 0)) {
                /* F0120 draws C731 before F0111, with no F0110 button. */
                dm1_viewport_3d_notify_door_front_transaction(
                    state, d2r_x, d2r_y, DM1_VIEW_DOOR_TRANSACTION_D2R);
            } else if (!state->source_graphics_required && fr && bm_base) {
                dm1_viewport_3d_draw_wall(state, bm_base + 17 * BMP_STRIDE, fr);
            }
        }
    }

    /* D2C -- center square at depth 2.
     * DUNVIEW.C:7299-7306 wall case draws wall + F0107 ornament and returns.
     * DUNVIEW.C:7317-7333 door-front case draws top bar (G2115) + left/right (G2118). */
    {
        int16_t d2c_x = 0, d2c_y = 0;
        int center_result;
        dm1_viewport_3d_resolve_relative_map_xy(direction, 2, 0, map_x, map_y,
                                                 &d2c_x, &d2c_y);
        dm1_viewport_3d_notify_pre_square_draw(
            state, DM1_VIEW_SQUARE_D2C, 2, 0);
        center_result = dm1_viewport_3d_draw_center_wall_element(
            state, DM1_VIEW_SQUARE_D2C, (int)d2c_x, (int)d2c_y);
        if (center_result == 2)
            dm1_viewport_3d_draw_csb_f31_stairs_front(
                state, DM1_VIEW_SQUARE_D2C, d2c_x, d2c_y, 806, 0);
        if (center_result == 2)
            (void)dm1_viewport_3d_draw_floor_pit_zone(
                state, DM1_VIEW_SQUARE_D2C, d2c_x, d2c_y, 53, 59, 0, 856);
        /* F0108's F31 native geometry follows G0191's lane 6 selector. */
        if (center_result == 2)
            dm1_viewport_3d_draw_csb_f31_floor_ornament(
                state, DM1_VIEW_SQUARE_D2C, 6, 6, 0);
        dm1_viewport_3d_notify_ceiling_pit(state, DM1_VIEW_SQUARE_D2C, 2, 0);
        /* MEDIA720 F0121:7380-7386 draws the visible D2C teleporter
         * field in C709 after F0108/F0115. */
        if (!state->csb_defer_d1c_teleporter_field &&
            state->csb_native_door_floor_ornaments && center_result == 2 &&
            dm1_viewport_3d_get_dungeon_element(state, d2c_x, d2c_y) ==
                DM1_VP_ELEMENT_TELEPORTER)
            dm1_viewport_3d_draw_field(state, 2, 0, 0x1C);
        if (center_result == 0) {
            /* F0121:7314 calls F0108 before the rear thing pass
             * and the D2C door frame. */
            if (state->csb_native_door_floor_ornaments)
                dm1_viewport_3d_draw_csb_f31_floor_ornament(
                    state, DM1_VIEW_SQUARE_D2C, 6, 6, 0);
            /* MEDIA720 F0121 C730/C724/C725 resolve native A33
             * M660 70x3 and M656 18x65. The PC tables have wider
             * side strips and a differently sized top bar. */
            static const int amiga_top[8] = {77, 146, 21, 23, 35, 3, 0, 0};
            static const int amiga_left[8] = {65, 82, 21, 85, 9, 65, 0, 0};
            static const int amiga_right[8] = {141, 158, 21, 85, 9, 65, 0, 0};
            const int *top_frame = state->native_floor_ceiling_parity
                ? amiga_top : dm1_v1_g0174_table_pc34();
            const int *left_frame = state->native_floor_ceiling_parity
                ? amiga_left : dm1_v1_g0168_table_pc34();
            const int *right_frame = state->native_floor_ceiling_parity
                ? amiga_right : dm1_v1_g0169_table_pc34();
            const DM1_WallFrame *fr_top  = wall_frame_for_state(state, DM1_VIEW_SQUARE_D2C);
            const DM1_WallFrame *fr_side = wall_frame_for_state(state, DM1_VIEW_SQUARE_D2L);

            /* F0121 takes M660/G2115 for the 96x3 top bar, then M656/G2118
             * for the 48x65 side pair.  G2113/G2114 are aliases of G2115
             * (STARTUP2.C:646-648).  Verify both source records before any
             * blit so a verified CSB session never leaves a partial frame.
             * ReDMCSB DUNVIEW.C:599-600,7317-7330. */
            if (dm1_viewport_3d_has_source_door_frame(state, 92, top_frame) &&
                dm1_viewport_3d_has_source_door_frame(state, 88, left_frame) &&
                dm1_viewport_3d_has_source_door_frame(state, 88, right_frame)) {
                (void)dm1_viewport_3d_draw_source_door_frame(
                    state, 92, top_frame, 0);
                (void)dm1_viewport_3d_draw_source_door_frame(
                    state, 88, left_frame, 0);
                (void)dm1_viewport_3d_draw_source_door_frame(
                    state, 88, right_frame, 1);
                dm1_viewport_3d_notify_door_front_transaction(
                    state, d2c_x, d2c_y, DM1_VIEW_DOOR_BUTTON_D2C);
            } else if (!state->source_graphics_required) {
                if (fr_top && bm_base) {
                    dm1_viewport_3d_draw_wall(state, bm_base + 19 * BMP_STRIDE, fr_top);
                }
                if (fr_side && bm_base) {
                    dm1_viewport_3d_draw_wall(state, bm_base + 22 * BMP_STRIDE, fr_side);
                    dm1_viewport_3d_draw_door_frame_flipped(state, bm_base + 22 * BMP_STRIDE, fr_side);
                }
            }
        }
    }

    /* -- Depth 1 door frames -- */

    /* D1L -- side square at depth 1 left.
     * DUNVIEW.C:7445-7455 wall case draws wall + F0107 ornament and returns.
     * DUNVIEW.C:7496-7504 door-front case draws top frame via G2110. */
    {
        int16_t d1l_x = 0, d1l_y = 0;
        int d1l_cell, d1l_element, side_result;
        dm1_viewport_3d_resolve_relative_map_xy(direction, 1, -1, map_x, map_y,
                                                 &d1l_x, &d1l_y);
        d1l_cell = dm1_viewport_3d_get_dungeon_element(state, d1l_x, d1l_y);
        d1l_element = state->dungeon_aspect_grid ? d1l_cell :
            dm1_viewport_3d_classify_grid_cell(d1l_cell);
        dm1_viewport_3d_notify_pre_square_draw(
            state, DM1_VIEW_SQUARE_D1L, 1, -1);
        side_result = dm1_viewport_3d_draw_side_wall_element(
            state, DM1_VIEW_SQUARE_D1L, (int)d1l_x, (int)d1l_y);
        if (side_result == 2)
            dm1_viewport_3d_draw_csb_f31_stairs_front(
                state, DM1_VIEW_SQUARE_D1L, d1l_x, d1l_y, 808, 0);
        if (side_result == 2)
            dm1_viewport_3d_draw_csb_f31_stairs_side(
                state, DM1_VIEW_SQUARE_D1L, d1l_x, d1l_y, 828, 0);
        if (side_result == 2)
            (void)dm1_viewport_3d_draw_floor_pit_zone(
                state, DM1_VIEW_SQUARE_D1L, d1l_x, d1l_y, 54, 60, 0, 858);
        if (side_result == 2)
            dm1_viewport_3d_draw_csb_f31_floor_ornament(
                state, DM1_VIEW_SQUARE_D1L, 8, 8, 0);
        dm1_viewport_3d_notify_ceiling_pit(state, DM1_VIEW_SQUARE_D1L, 1, -1);
        /* MEDIA720 F0122 draws C713/C714 after F0115. */
        if (!state->csb_defer_d1c_teleporter_field &&
            state->csb_native_door_floor_ornaments &&
            d1l_element == DM1_VP_ELEMENT_TELEPORTER)
            dm1_viewport_3d_draw_field(state, 1, -1, 0x1C);
        if (side_result == 0 && d1l_element == DM1_VP_ELEMENT_DOOR_FRONT) {
            /* F0122 calls F0108 before the rear thing pass
             * and door frame, even when the ornament comes from a sensor. */
            if (state->csb_native_door_floor_ornaments)
                dm1_viewport_3d_draw_csb_f31_floor_ornament(
                    state, DM1_VIEW_SQUARE_D1L, 8, 8, 0);
            const DM1_WallFrame *fr = wall_frame_for_state(state, DM1_VIEW_SQUARE_D1L);
            /* G2111 is F0753-aliases M659/G2112 and F0122 places it in
             * G0176's D1L strip.  A verified session must not replace a
             * missing source strip with an atlas crop. ReDMCSB
             * DUNVIEW.C:607-609,7496-7504. */
            /* F0122: C732 places native M659 at (0,14), 102x4.
             * The lateral view has no F0110 button. */
            static const int amiga_frame[8] = {0, 101, 14, 17, 51, 4, 0, 0};
            const int *frame = state->native_floor_ceiling_parity
                ? amiga_frame : dm1_v1_g0176_table_pc34();
            if (dm1_viewport_3d_draw_source_door_frame(state, 91, frame, 0)) {
                dm1_viewport_3d_notify_door_front_transaction(
                    state, d1l_x, d1l_y, DM1_VIEW_DOOR_TRANSACTION_D1L);
            } else if (!state->source_graphics_required && fr && bm_base) {
                dm1_viewport_3d_draw_wall(state, bm_base + 14 * BMP_STRIDE, fr);
            }
        }
    }

    /* D1R -- side square at depth 1 right.
     * DUNVIEW.C:7613-7623 wall case draws wall + F0107 ornament and returns.
     * DUNVIEW.C:7664-7672 door-front case draws top frame via G2110. */
    {
        int16_t d1r_x = 0, d1r_y = 0;
        int d1r_cell, d1r_element, side_result;
        dm1_viewport_3d_resolve_relative_map_xy(direction, 1, 1, map_x, map_y,
                                                 &d1r_x, &d1r_y);
        d1r_cell = dm1_viewport_3d_get_dungeon_element(state, d1r_x, d1r_y);
        d1r_element = state->dungeon_aspect_grid ? d1r_cell :
            dm1_viewport_3d_classify_grid_cell(d1r_cell);
        dm1_viewport_3d_notify_pre_square_draw(
            state, DM1_VIEW_SQUARE_D1R, 1, 1);
        side_result = dm1_viewport_3d_draw_side_wall_element(
            state, DM1_VIEW_SQUARE_D1R, (int)d1r_x, (int)d1r_y);
        if (side_result == 2)
            dm1_viewport_3d_draw_csb_f31_stairs_front(
                state, DM1_VIEW_SQUARE_D1R, d1r_x, d1r_y, 810, 1);
        if (side_result == 2)
            dm1_viewport_3d_draw_csb_f31_stairs_side(
                state, DM1_VIEW_SQUARE_D1R, d1r_x, d1r_y, 829, 1);
        if (side_result == 2)
            (void)dm1_viewport_3d_draw_floor_pit_zone(
                state, DM1_VIEW_SQUARE_D1R, d1r_x, d1r_y, 54, 60, 1, 860);
        if (side_result == 2)
            dm1_viewport_3d_draw_csb_f31_floor_ornament(
                state, DM1_VIEW_SQUARE_D1R, 10, 10, 1);
        dm1_viewport_3d_notify_ceiling_pit(state, DM1_VIEW_SQUARE_D1R, 1, 1);
        /* MEDIA720 F0123 draws C713/C714 after F0115. */
        if (!state->csb_defer_d1c_teleporter_field &&
            state->csb_native_door_floor_ornaments &&
            d1r_element == DM1_VP_ELEMENT_TELEPORTER)
            dm1_viewport_3d_draw_field(state, 1, 1, 0x1C);
        if (side_result == 0 && d1r_element == DM1_VP_ELEMENT_DOOR_FRONT) {
            /* F0123 calls F0108 before the rear thing pass
             * and door frame, even when the ornament comes from a sensor. */
            if (state->csb_native_door_floor_ornaments)
                dm1_viewport_3d_draw_csb_f31_floor_ornament(
                    state, DM1_VIEW_SQUARE_D1R, 10, 10, 1);
            const DM1_WallFrame *fr = wall_frame_for_state(state, DM1_VIEW_SQUARE_D1R);
            /* G2110 is the other F0753 alias of M659/G2112.  G0178 owns
             * its right-side placement, with no extra mirror operation.
             * ReDMCSB DUNVIEW.C:607-609,7664-7672. */
            /* F0123: C734 right-anchors native M659 at (122,14), 102x4. */
            static const int amiga_frame[8] = {122, 223, 14, 17, 51, 4, 0, 0};
            const int *frame = state->native_floor_ceiling_parity
                ? amiga_frame : dm1_v1_g0178_table_pc34();
            if (dm1_viewport_3d_draw_source_door_frame(state, 91, frame, 0)) {
                dm1_viewport_3d_notify_door_front_transaction(
                    state, d1r_x, d1r_y, DM1_VIEW_DOOR_TRANSACTION_D1R);
            } else if (!state->source_graphics_required && fr && bm_base) {
                dm1_viewport_3d_draw_wall(state, bm_base + 14 * BMP_STRIDE, fr);
            }
        }
    }

    /* D1C -- center square at depth 1.
     * DUNVIEW.C:7833-7840 wall case draws wall + F0107 ornament and returns.
     * DUNVIEW.C:7877-7902 door-front case draws top bar (G2112) + left/right (G2117). */
    {
        int16_t d1c_x = 0, d1c_y = 0;
        int center_result;
        dm1_viewport_3d_resolve_relative_map_xy(direction, 1, 0, map_x, map_y,
                                                 &d1c_x, &d1c_y);
        dm1_viewport_3d_notify_pre_square_draw(
            state, DM1_VIEW_SQUARE_D1C, 1, 0);
        center_result = dm1_viewport_3d_draw_center_wall_element(
            state, DM1_VIEW_SQUARE_D1C, (int)d1c_x, (int)d1c_y);
        if (center_result == 2)
            dm1_viewport_3d_draw_csb_f31_stairs_front(
                state, DM1_VIEW_SQUARE_D1C, d1c_x, d1c_y, 809, 0);
        if (center_result == 2)
            (void)dm1_viewport_3d_draw_floor_pit_zone(
                state, DM1_VIEW_SQUARE_D1C, d1c_x, d1c_y, 55, 61, 0, 859);
        /* ReDMCSB F0124 calls F0108 for D1C after pit handling and before
         * F0115. G0191 selects graphic increment 5 and C1509 for F31. */
        if (center_result == 2)
            dm1_viewport_3d_draw_csb_f31_floor_ornament(
                state, DM1_VIEW_SQUARE_D1C, 9, 9, 0);
        dm1_viewport_3d_notify_ceiling_pit(state, DM1_VIEW_SQUARE_D1C, 1, 0);
        /* MEDIA720 F0124:7942-7956 draws the visible D1C teleporter
         * field in C712 after the open-square F0108/F0115 route. */
        if (!state->csb_defer_d1c_teleporter_field &&
            state->csb_native_door_floor_ornaments && center_result == 2 &&
            dm1_viewport_3d_get_dungeon_element(state, d1c_x, d1c_y) ==
                DM1_VP_ELEMENT_TELEPORTER)
            dm1_viewport_3d_draw_field(state, 1, 0, 0x1C);
        if (center_result == 0) {
            /* F0124:7866-7875 calls F0108 before the rear thing pass
             * and door frame, including an explicit sensor ornament. */
            if (state->csb_native_door_floor_ornaments)
                dm1_viewport_3d_draw_csb_f31_floor_ornament(
                    state, DM1_VIEW_SQUARE_D1C, 9, 9, 0);
            /* MEDIA720 F0124 C733/C726/C727 use M659 102x4
             * and M655 25x94. G2196 is the horizontally flipped M655
             * (DUNVIEW.C:2209), so the source callback can mirror it. */
            static const int amiga_top[8] = {61, 162, 12, 15, 51, 4, 0, 0};
            static const int amiga_left[8] = {44, 68, 13, 106, 13, 94, 0, 0};
            static const int amiga_right[8] = {155, 179, 13, 106, 13, 94, 0, 0};
            const int *top_frame = state->native_floor_ceiling_parity
                ? amiga_top : dm1_v1_g0177_table_pc34();
            const int *left_frame = state->native_floor_ceiling_parity
                ? amiga_left : dm1_v1_g0170_table_pc34();
            const int *right_frame = state->native_floor_ceiling_parity
                ? amiga_right : dm1_v1_g0171_table_pc34();
            const DM1_WallFrame *fr_top   = wall_frame_for_state(state, DM1_VIEW_SQUARE_D1C);
            const DM1_WallFrame *fr_side = wall_frame_for_state(state, DM1_VIEW_SQUARE_D1L);

            /* F0124 takes M659/G2112 for the 128x4 top bar, then
             * M655/G2117 for the native/mirrored 32x94 side pair.  Require
             * both source records before drawing, otherwise a verified CSB
             * session must leave the entire frame untouched. ReDMCSB
             * DUNVIEW.C:601-602,7877-7892. */
            if (dm1_viewport_3d_has_source_door_frame(state, 91, top_frame) &&
                dm1_viewport_3d_has_source_door_frame(state, 87, left_frame) &&
                dm1_viewport_3d_has_source_door_frame(state, 87, right_frame)) {
                (void)dm1_viewport_3d_draw_source_door_frame(
                    state, 91, top_frame, 0);
                (void)dm1_viewport_3d_draw_source_door_frame(
                    state, 87, left_frame, 0);
                (void)dm1_viewport_3d_draw_source_door_frame(
                    state, 87, right_frame, 1);
                dm1_viewport_3d_notify_door_front_transaction(
                    state, d1c_x, d1c_y, DM1_VIEW_DOOR_BUTTON_D1C);
            } else if (!state->source_graphics_required) {
                if (fr_top && bm_base) {
                    dm1_viewport_3d_draw_wall(state, bm_base + 16 * BMP_STRIDE, fr_top);
                }
                if (fr_side && bm_base) {
                    dm1_viewport_3d_draw_wall(state, bm_base + 21 * BMP_STRIDE, fr_side);
                    dm1_viewport_3d_draw_door_frame_flipped(state, bm_base + 21 * BMP_STRIDE, fr_side);
                }
            }
        }
    }

    /* D0C is the party square.  Unlike the D1-D3 front-door routes it
     * accepts only F0172's C16_DOOR_SIDE frame path, not F0111. ReDMCSB
     * DUNVIEW.C:8185-8236 either draws M654/G2116 directly or, under Event73,
     * copies it to a temporary buffer and composites C041 before the final
     * G0172 C10-transparent blit. */
    {
        int d0c_cell = dm1_viewport_3d_get_dungeon_element(state, map_x, map_y);
        int d0c_element = state->dungeon_aspect_grid ? d0c_cell :
            dm1_viewport_3d_classify_grid_cell(d0c_cell);

        if (!state->fmtowns_background_parity &&
            !state->native_floor_ceiling_parity &&
            d0c_element == DM1_VP_ELEMENT_DOOR_SIDE) {
            if (state->event73_count_thieves_eye > 0) {
                (void)dm1_viewport_3d_draw_source_d0c_thieves_eye_door_frame(state);
            } else {
                (void)dm1_viewport_3d_draw_source_door_frame(
                    state, 86, dm1_v1_g0172_table_pc34(), 0);
            }
        }
    }


    /*
     * Wall draw loop -- regular (non-door) wall panels
     * ReDMCSB DUNVIEW.C F0128: each DrawSquare function (F0116-F0127)
     * queries the dungeon element at the computed map coordinate and
     * branches on C00_ELEMENT_WALL to call F0100/F0104 (native) or
     * F0105 (flipped).  The parity flag (state->parity_flip) selects
     * which G2107_WallSet[] entry is used.
     *
     * Source citations (DUNVIEW.C):
     *   D3L2: 6254-6260  D3R2: 6321-6327  D3L:  6421-6427
     *   D3R:  6554-6564  D3C:  6707-6714  D2L2: 6849-6858
     *   D2R2: 6880-6889  D2L:  6954-6964  D2R:  7105-7115
     *   D2C:  7299-7306  D1L:  7445-7455  D1R:  7613-7623
     *   D1C:  7833-7840  D0L:  8016-8033  D0R:  8126-8139
     *
     * The door frame section (steps 4-11) already covers D3L/D3R/D3C/
     * D2L/D2R/D2C/D1L/D1R/D1C.  This loop handles the remaining positions
     * that have no door frame: D3L2, D3R2, D2L2, D2R2, D0L, D0R, D0C.
     * Skip D4L/D4R/D4C (object-only) and the door-covered squares.
     */

    for (size_t i = 0; i < dm1_viewport_3d_draw_order_count(); ++i) {
        const DM1_ViewportDrawStep *step = &s_draw_order[i];

        /* The D3 outer squares were dispatched before the D3 side walls. */
        if (csb_interleaves_outer_walls(state) &&
            (step->square == DM1_VIEW_SQUARE_D3L2 ||
             step->square == DM1_VIEW_SQUARE_D3R2)) continue;

        if (csb_interleaves_outer_walls(state) &&
            (step->square == DM1_VIEW_SQUARE_D3L2 || step->square == DM1_VIEW_SQUARE_D3R2 ||
             step->square == DM1_VIEW_SQUARE_D2L2 || step->square == DM1_VIEW_SQUARE_D2R2)) {
            int16_t x = 0, y = 0;
            int cell, element;
            dm1_viewport_3d_resolve_relative_map_xy(state->party_direction,
                step->rel_depth, step->rel_lateral, state->party_map_x,
                state->party_map_y, &x, &y);
            cell = dm1_viewport_3d_get_dungeon_element(state, x, y);
            element = state->dungeon_aspect_grid ? cell :
                dm1_viewport_3d_classify_grid_cell(cell);
            if (element == DM1_VP_ELEMENT_WALL ||
                ((step->square == DM1_VIEW_SQUARE_D2L2 ||
                  step->square == DM1_VIEW_SQUARE_D2R2) &&
                 element == DM1_VP_ELEMENT_TELEPORTER)) continue;
        }

        /* Skip object-only positions */
        if (step->square == DM1_VIEW_SQUARE_D4L ||
            step->square == DM1_VIEW_SQUARE_D4R ||
            step->square == DM1_VIEW_SQUARE_D4C) {
            continue;
        }

        /* Skip squares already handled by the door frame section above.
         * Door frame covers: D3L, D3R, D3C, D2L, D2R, D2C, D1L, D1R, D1C */
        switch (step->square) {
        case DM1_VIEW_SQUARE_D3L:  case DM1_VIEW_SQUARE_D3R:
        case DM1_VIEW_SQUARE_D3C:  case DM1_VIEW_SQUARE_D2L:
        case DM1_VIEW_SQUARE_D2R:  case DM1_VIEW_SQUARE_D2C:
        case DM1_VIEW_SQUARE_D1L:  case DM1_VIEW_SQUARE_D1R:
        case DM1_VIEW_SQUARE_D1C:
            continue;
        default:
            break;
        }

        const DM1_ViewportWallDrawSpec *spec =
            dm1_viewport_3d_get_wall_draw_spec_for_square(step->square);
        if (!spec && step->square != DM1_VIEW_SQUARE_D0C) continue;

        /* F0127's center lane has no wall-frame specification. Resolve its
         * native F31 C862/C863 pit zones before the generic wall fallback. */
        if (step->square == DM1_VIEW_SQUARE_D0C) {
            int16_t d0c_x = 0, d0c_y = 0;
            int d0c_cell, d0c_element;
            dm1_viewport_3d_resolve_relative_map_xy(
                state->party_direction, step->rel_depth, step->rel_lateral,
                state->party_map_x, state->party_map_y, &d0c_x, &d0c_y);
            d0c_cell = dm1_viewport_3d_get_dungeon_element(
                state, d0c_x, d0c_y);
            d0c_element = state->dungeon_aspect_grid ? d0c_cell :
                dm1_viewport_3d_classify_grid_cell(d0c_cell);
            /* MEDIA720 F0128 calls F0127 after both D0 side squares.
             * F0127:8185-8240 draws the door-side frame here, before
             * F0115, so it covers the earlier side-square layers. */
            if ((state->fmtowns_background_parity ||
                 state->native_floor_ceiling_parity) &&
                d0c_element == DM1_VP_ELEMENT_DOOR_SIDE) {
                if (state->event73_count_thieves_eye > 0) {
                    (void)dm1_viewport_3d_draw_source_d0c_thieves_eye_door_frame(state);
                } else {
                    (void)dm1_viewport_3d_draw_source_door_frame(
                        state, 86, dm1_v1_g0172_table_pc34(), 0);
                }
            }
            dm1_viewport_3d_notify_pre_square_draw(
                state, step->square, step->rel_depth, step->rel_lateral);
            /* F0127 DUNVIEW.C:8241-8271 draws the left native stair
             * bitmap twice, flipping the right half. C696 owns placement. */
            if (d0c_element == DM1_VP_ELEMENT_STAIRS_FRONT &&
                state->media720_stairs_base > 0 &&
                state->dungeon_stairs_up_grid &&
                d0c_x >= 0 && d0c_x < state->dungeon_width &&
                d0c_y >= 0 && d0c_y < state->dungeon_height) {
                size_t cell = (size_t)d0c_y * (size_t)state->dungeon_width + d0c_x;
                int left = state->dungeon_stairs_up_grid[cell] ? 811 : 824;
                int graphic = state->media720_stairs_base + (left == 811 ? 6 : 13);
                if (graphic > 0) {
                    (void)dm1_viewport_3d_draw_native_zone_graphic(
                        state, step->square, graphic, 0, left);
                    (void)dm1_viewport_3d_draw_native_zone_graphic(
                        state, step->square, graphic, 1, left + 1);
                }
            }
            if (d0c_element == DM1_VP_ELEMENT_PIT)
                (void)dm1_viewport_3d_draw_floor_pit_zone(
                    state, step->square, d0c_x, d0c_y, 57, 63, 0, 862);
            dm1_viewport_3d_notify_ceiling_pit(state, step->square, 0, 0);
            /* F0127 draws the field after the F0115 thing pass. */
            if (state->csb_native_door_floor_ornaments &&
                d0c_element == DM1_VP_ELEMENT_TELEPORTER)
                dm1_viewport_3d_draw_field(state, 0, 0, 0x1C);
            continue;
        }

        dm1_viewport_3d_notify_pre_square_draw(
            state, step->square, step->rel_depth, step->rel_lateral);
        /* ── CSB-specific squares (D3L2, D3R2, D2L2, D2R2) ──────────────────
         * These squares use element-specific routing via F0676/F0677/F0678/F0679.
         * The dungeon element is looked up at the computed map position, and
         * the appropriate draw function is called for the element type
         * (wall, door, stairs, pit, teleporter, corridor).
         *
         * For D3L2/D3R2: dm1_viewport_3d_draw_csb_back_wall handles all
         * element types (WALL, TELEPORTER, STAIRS_FRONT, PIT, CORRIDOR,
         * DOOR_SIDE, DOOR_FRONT, STAIRS_SIDE).
         *
         * For D2L2/D2R2: dm1_viewport_3d_draw_csb_near_wall handles
         * WALL and TELEPORTER only (no stairs, pits, floor ornaments,
         * creatures, items, or projectiles in these squares).
         *
         * For WALL elements, the CSB functions perform parity-aware bitmap
         * selection matching F0676/F0677/F0678/F0679.
         *
         * Source: ReDMCSB DUNVIEW.C:6226-6353 F0676/F0677 (D3L2/D3R2);
         *   6837-6896 F0678/F0679 (D2L2/D2R2)
         * ─────────────────────────────────────────────────────────────────── */
        if (step->square == DM1_VIEW_SQUARE_D3L2 ||
            step->square == DM1_VIEW_SQUARE_D3R2) {
            /* Resolve map coords for D3L2/D3R2 via F0150 */
            int16_t sq_map_x = 0, sq_map_y = 0;
            dm1_viewport_3d_resolve_relative_map_xy(
                state->party_direction,
                step->rel_depth,
                step->rel_lateral,
                state->party_map_x,
                state->party_map_y,
                &sq_map_x,
                &sq_map_y);
            dm1_viewport_3d_draw_csb_back_wall(
                state, step->square,
                state->party_direction,
                (int)sq_map_x, (int)sq_map_y);
            continue; /* CSB function handles full element routing */
        }
        if (step->square == DM1_VIEW_SQUARE_D2L2 ||
            step->square == DM1_VIEW_SQUARE_D2R2) {
            /* Resolve map coords for D2L2/D2R2 via F0150 */
            int16_t sq_map_x = 0, sq_map_y = 0;
            dm1_viewport_3d_resolve_relative_map_xy(
                state->party_direction,
                step->rel_depth,
                step->rel_lateral,
                state->party_map_x,
                state->party_map_y,
                &sq_map_x,
                &sq_map_y);
            dm1_viewport_3d_draw_csb_near_wall(
                state, step->square,
                state->party_direction,
                (int)sq_map_x, (int)sq_map_y);
            continue; /* CSB function handles full element routing */
        }

        /* F31's final foreground lanes still use native MEDIA720 zones even
         * though the generic D0 wall atlas path below is platform-specific.
         * Preserve F0125/F0126/F0127 pit selection before that atlas guard. */
        if (step->square == DM1_VIEW_SQUARE_D0L ||
            step->square == DM1_VIEW_SQUARE_D0R) {
            int16_t d0_x = 0, d0_y = 0;
            int d0_cell, d0_element;
            dm1_viewport_3d_resolve_relative_map_xy(
                state->party_direction, step->rel_depth, step->rel_lateral,
                state->party_map_x, state->party_map_y, &d0_x, &d0_y);
            d0_cell = dm1_viewport_3d_get_dungeon_element(state, d0_x, d0_y);
            d0_element = state->dungeon_aspect_grid ? d0_cell :
                dm1_viewport_3d_classify_grid_cell(d0_cell);
            /* ReDMCSB F0125:7978-7990 / F0126:8081-8093:
             * C18 uses the single C17 bitmap, flipped on the right, and
             * returns before the corridor F0115 route. */
            if (state->csb_native_wall_front_ornaments &&
                d0_element == DM1_VP_ELEMENT_STAIRS_SIDE) {
                int zone = step->square == DM1_VIEW_SQUARE_D0L ? 832 : 833;
                int graphic = state->media720_stairs_base > 0 ?
                    state->media720_stairs_base + 17 : 0;
                if (graphic > 0)
                    (void)dm1_viewport_3d_draw_native_zone_graphic(
                        state, step->square, graphic, zone == 833, zone);
                continue;
            }
            if (d0_element == DM1_VP_ELEMENT_PIT) {
                if (step->square == DM1_VIEW_SQUARE_D0L)
                    (void)dm1_viewport_3d_draw_floor_pit_zone(
                        state, step->square, d0_x, d0_y, 56, 62, 0, 861);
                else if (step->square == DM1_VIEW_SQUARE_D0R)
                    (void)dm1_viewport_3d_draw_floor_pit_zone(
                        state, step->square, d0_x, d0_y, 56, 62, 1, 863);
                dm1_viewport_3d_notify_ceiling_pit(state, step->square, 0,
                    step->square == DM1_VIEW_SQUARE_D0L ? -1 : 1);
                continue;
            }
            if (d0_element != DM1_VP_ELEMENT_WALL &&
                d0_element != DM1_VP_ELEMENT_STAIRS_SIDE)
                dm1_viewport_3d_notify_ceiling_pit(state, step->square, 0,
                    step->square == DM1_VIEW_SQUARE_D0L ? -1 : 1);
            /* F0125/F0126 draw C716/C717 after the F0115 thing pass.
             * Their pre-square callback has already drawn the things. */
            if (state->csb_native_door_floor_ornaments &&
                d0_element == DM1_VP_ELEMENT_TELEPORTER) {
                dm1_viewport_3d_draw_field(state, 0,
                    step->square == DM1_VIEW_SQUARE_D0L ? -1 : 1, 0x1C);
                continue;
            }
            /* F0125/F0126 draw a foreground wall only in C00. A native
             * source page can contain a farther pit or corridor here;
             * painting a wall for it would cover that already drawn zone. */
            if (state->source_graphics_required &&
                d0_element != DM1_VP_ELEMENT_WALL) continue;
            if (state->csb_native_wall_front_ornaments &&
                d0_element == DM1_VP_ELEMENT_WALL) {
                /* F31 F0125/F0126 draw C01/C00 directly via F0104.
                 * The parity-dependent F0105 branch excludes F31. */
                int left = step->square == DM1_VIEW_SQUARE_D0L;
                if (dm1_viewport_3d_draw_native_zone_graphic(
                        state, step->square, left ? 94 : 93, 0,
                        left ? 716 : 717)) continue;
            }
        }

        /* Amiga/other source-backed sessions provide wall and floor material
         * through graphic_provider_callback; they do not populate the legacy
         * PC wall atlas. Let the CSB-specific D3/D2 routes above run without
         * that atlas, then retain the guard for the generic wall fallback. */
        if (!bm_base) continue;

        /* Parity-driven bitmap selection.
         * DUNVIEW.C:6354-6365, 6492-6503, 6625-6636, 6767-6778,
         * 7360-7371, 7505-7516, 7673-7684, 7900-7911,
         * 8039-8050, 8145-8156 */
        bool flip_h = false;
        DM1_WallSetIndex wall_idx = dm1_viewport_3d_select_wall_bitmap(
            spec, state->parity_flip, &flip_h);

        /* Compute bitmap pointer from wall_idx.
         * G2107_WallSet[wall_idx] is negative (e.g. -3 for D3L2),
         * bm_base is the base of the wall bitmap array in G2107 ordinal order.
         * state->wall_set[] / state->wall_set_flipped[] hold these indices.
         * For D0L/D0R the wall set entry already encodes the correct bitmap
         * offset; for other positions we use the G2107 entry directly.
         *
         * D0L/D0R don't use G2107 door frame bitmaps -- they use the regular
         * wall set, with D0L using C0x0002 order (DUNVIEW.C:8005) and D0R
         * using C0x0001 (DUNVIEW.C:8115).  They use wall_set_flipped/native
         * per the parity flag (DUNVIEW.C:8016-8038 D0L, 8126-8139 D0R).
         *
         * Reference: ReDMCSB DEFS.H G2107 zone (MEDIA720_I34E):
         *   D0R=-17, D0L=-16, D1R=-15, D1L=-14, D1C=-13,
         *   D2R2=-9, D2L2=-8, D2R=-12, D2L=-11, D2C=-10,
         *   D3R2=-4, D3L2=-3, D3R=-7, D3L=-6, D3C=-5
         */
        const DM1_WallFrame *fr = wall_frame_for_state(state, step->square);
        if (!fr) continue;

        /* F0105 (flipped) -> copy+flip to temp then blit
         * F0100/F0104 (native) -> direct blit */
        dm1_viewport_3d_draw_selected_wall(state, bm_base, wall_idx, fr, flip_h);
    }

    /* Step 12: Native wall set remains stable on PC34/I34E.
     * Step 13: Mark floor/ceiling dirty for next frame.
     * ReDMCSB F0128 lines 8607-8609 */
    state->floor_ceiling_dirty = true;
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_present
 *
 * Source: DRAWVIEW.C F0097_DUNGEONVIEW_DrawViewport (platform-specific)
 *         VIEWPORT.C F0565_VIEWPORT_SetPalette (line 33)
 *         VIEWPORT.C F0566_VIEWPORT_BlitToScreen (line 56)
 *
 * Amiga (A20E) path:
 *   1. F0510_AMIGA_WaitBottomOfViewPort — wait for safe blit region
 *   2. Handle palette switching (inventory vs dungeon palette)
 *   3. F0565: WaitBlit, OwnBlitter, Forbid, wait vblank
 *   4. F0508: Build copper list for palette switch at scan line
 *   5. F0566: Blitter copy 4 bitplanes, 224×136 → screen at line 33
 *      custom.bltcon0 = SRCA|DEST|A_TO_D
 *      custom.bltamod = 0 (source is exactly viewport width)
 *      custom.bltdmod = (320-224)/8 = 12 (skip right margin)
 *      custom.bltsize = M092_BLITSIZE(224/16, 136)
 *   6. DisownBlitter, Permit
 *
 * PC34 implementation:
 *   Copy 224×136 viewport buffer into screen buffer at (0, 33),
 *   matching the original's viewport-to-screen placement.
 * ──────────────────────────────────────────────────────────────────────── */
bool dm1_viewport_3d_present_pc34(const uint8_t *viewport_pixels,
                                  int viewport_stride,
                                  uint8_t *screen_pixels,
                                  int screen_width,
                                  int screen_height,
                                  int screen_stride,
                                  int palette_switching,
                                  int dungeon_palette_index,
                                  int party_map_index,
                                  int entrance_map_index,
                                  int mouse_x,
                                  int mouse_y,
                                  int *cached_palette_index,
                                  DM1_ViewportPresentReceiptPc34 *out_receipt)
{
    DM1_ViewportPresentReceiptPc34 receipt;
    int y;

    memset(&receipt, 0, sizeof(receipt));
    receipt.palette_switch_request = (int16_t)palette_switching;
    receipt.dungeon_palette_index = (int16_t)dungeon_palette_index;
    receipt.cached_palette_index = cached_palette_index
        ? (int16_t)*cached_palette_index : -1;
    receipt.source_x = 0;
    receipt.source_y = 0;
    receipt.destination_x = DM1_VIEWPORT_SCREEN_X;
    receipt.destination_y = DM1_VIEWPORT_SCREEN_Y;
    receipt.width = DM1_VIEWPORT_WIDTH;
    receipt.height = DM1_VIEWPORT_HEIGHT;

    if (!viewport_pixels || !screen_pixels || !cached_palette_index ||
        viewport_stride < DM1_VIEWPORT_WIDTH ||
        screen_width < DM1_VIEWPORT_SCREEN_WIDTH ||
        screen_height < DM1_VIEWPORT_SCREEN_HEIGHT ||
        screen_stride < screen_width) {
        if (out_receipt) *out_receipt = receipt;
        return false;
    }

    /* DRAWVIEW.C:827-833. The PC path hides the pointer only when it is
     * outside C007, then restores it after VIDRV_09_BlitViewPort. */
    if (mouse_y > 168 || mouse_x > 223 || mouse_y < 15) {
        receipt.mouse_hidden = true;
    } else {
        receipt.mouse_screen_update_enabled = true;
        receipt.mouse_screen_update_disabled = true;
    }

    /* DRAWVIEW.C:835-848. This records the exact source palette selection;
     * actual RGB6 bytes are owned by the host's verified palette consumer. */
    if (palette_switching == 1) {
        if (dungeon_palette_index != *cached_palette_index) {
            receipt.palette_changed = true;
            receipt.palette_action = DM1_VIEWPORT_PRESENT_PALETTE_DUNGEON_PC34;
            *cached_palette_index = dungeon_palette_index;
        }
    } else if (palette_switching == 0) {
        receipt.palette_changed = true;
        receipt.palette_action = party_map_index != entrance_map_index
            ? DM1_VIEWPORT_PRESENT_PALETTE_INVENTORY_PC34
            : DM1_VIEWPORT_PRESENT_PALETTE_LIGHT0_PC34;
        *cached_palette_index = -1;
    }
    receipt.cached_palette_index = (int16_t)*cached_palette_index;

    /* ReDMCSB VIDEODRV.C F8161 sets G8177_c_ViewportColorIndexOffset to
     * 0x10 around the C007 blit. Its F8151 copy path ORs that value with
     * each 4-bit source pixel (VIDEODRV.C:1270-1274), selecting VGA DAC
     * entries 16..31. The host's high nibble is palette-level metadata and
     * is not part of the original pixel, so retain only its source nibble. */
    for (y = 0; y < DM1_VIEWPORT_HEIGHT; ++y) {
        const uint8_t *source = viewport_pixels + y * viewport_stride;
        uint8_t *destination = screen_pixels +
            (DM1_VIEWPORT_SCREEN_Y + y) * screen_stride +
            DM1_VIEWPORT_SCREEN_X;
        int x;
        for (x = 0; x < DM1_VIEWPORT_WIDTH; ++x) {
            destination[x] = (uint8_t)(0x10u | (source[x] & 0x0fu));
        }
    }
    receipt.valid = true;
    if (out_receipt) *out_receipt = receipt;
    return true;
}

void dm1_viewport_3d_present(DM1_Viewport3DState *state,
                             uint8_t *screen_pixels,
                             int screen_stride,
                             int palette_switching)
{
    int cached_palette_index;
    if (!state) return;
    cached_palette_index = state->palette_index;
    (void)dm1_viewport_3d_present_pc34(state->viewport_pixels,
                                        state->viewport_stride,
                                        screen_pixels,
                                        DM1_VIEWPORT_SCREEN_WIDTH,
                                        DM1_VIEWPORT_SCREEN_HEIGHT,
                                        screen_stride,
                                        palette_switching,
                                        state->palette_index,
                                        0,
                                        255,
                                        -1,
                                        -1,
                                        &cached_palette_index,
                                        NULL);
    state->palette_index = (int16_t)cached_palette_index;
}

bool dm1_viewport_3d_build_pc34_indexed_palette(
    int dungeon_palette_index,
    uint8_t out_rgb6[256][3])
{
    int color;
    if (!out_rgb6 || dungeon_palette_index < 0 ||
        dungeon_palette_index >= VGA_PALETTE_PC34_BRIGHTNESS_LEVELS) {
        return false;
    }
    for (color = 0; color < 256; ++color) {
        const int index = color & 0x0f;
        int level = color >> 4;
        const uint8_t *rgb;
        if (color >= 16 && color < 32) {
            level = dungeon_palette_index;
        }
        if (level >= VGA_PALETTE_PC34_BRIGHTNESS_LEVELS) {
            level = VGA_PALETTE_PC34_BRIGHTNESS_LEVELS - 1;
        }
        rgb = G9010_auc_VgaPaletteAll_Compat[level][index];
        out_rgb6[color][0] = (uint8_t)(rgb[0] >> 2);
        out_rgb6[color][1] = (uint8_t)(rgb[1] >> 2);
        out_rgb6[color][2] = (uint8_t)(rgb[2] >> 2);
    }
    return true;
}

bool dm1_viewport_3d_build_pc34_indexed_palette_for_map(
    int dungeon_palette_index,
    const struct DungeonMapDesc_Compat *map,
    uint8_t out_rgb6[256][3])
{
    /* ReDMCSB VIDEODRV.C G8175_CREAT_PAL[14][7].  The final COLOR_DEF
     * in each set is the sentinel; F8160 copies the first six RGB rows. */
    static const uint8_t creature_palette[14][6][3] = {
        { {0x30,0x28,0x00},{0x28,0x20,0x00},{0x20,0x18,0x00},{0x18,0x10,0x00},{0x10,0x08,0x00},{0x08,0x00,0x00} },
        { {0x00,0x18,0x00},{0x00,0x10,0x00},{0x00,0x08,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00} },
        { {0x20,0x18,0x00},{0x18,0x10,0x00},{0x10,0x08,0x00},{0x08,0x00,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00} },
        { {0x18,0x10,0x00},{0x10,0x08,0x00},{0x08,0x00,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00} },
        { {0x00,0x00,0x28},{0x00,0x00,0x20},{0x00,0x00,0x18},{0x00,0x00,0x10},{0x00,0x00,0x08},{0x00,0x00,0x00} },
        { {0x00,0x00,0x20},{0x00,0x00,0x18},{0x00,0x00,0x10},{0x00,0x00,0x08},{0x00,0x00,0x00},{0x00,0x00,0x00} },
        { {0x20,0x00,0x20},{0x18,0x00,0x18},{0x10,0x00,0x10},{0x08,0x00,0x08},{0x00,0x00,0x00},{0x00,0x00,0x00} },
        { {0x28,0x00,0x28},{0x20,0x00,0x20},{0x18,0x00,0x18},{0x10,0x00,0x10},{0x08,0x00,0x08},{0x00,0x00,0x00} },
        { {0x38,0x28,0x00},{0x30,0x20,0x00},{0x28,0x18,0x00},{0x20,0x10,0x00},{0x18,0x08,0x00},{0x10,0x00,0x00} },
        { {0x38,0x20,0x00},{0x30,0x18,0x00},{0x28,0x10,0x00},{0x20,0x08,0x00},{0x18,0x00,0x00},{0x10,0x00,0x00} },
        { {0x20,0x00,0x00},{0x18,0x00,0x00},{0x10,0x00,0x00},{0x08,0x00,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00} },
        { {0x18,0x00,0x00},{0x10,0x00,0x00},{0x08,0x00,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00} },
        { {0x30,0x20,0x18},{0x28,0x18,0x10},{0x20,0x10,0x08},{0x18,0x08,0x00},{0x10,0x00,0x00},{0x08,0x00,0x00} },
        { {0x00,0x00,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00} }
    };
    uint8_t replacement_set[2] = { 8U, 12U };
    const DM1_CreatureAspect *aspects = dm1_creature_aspects();
    int i;

    if (map != NULL) {
        if (map->creatureTypeCount > sizeof(map->allowedCreatureTypes)) return false;
        for (i = 0; i < (int)map->creatureTypeCount; ++i) {
            if (map->allowedCreatureTypes[i] >= DM1_CREATURE_TYPE_COUNT) {
                return false;
            }
        }
    }
    if (!dm1_viewport_3d_build_pc34_indexed_palette(
            dungeon_palette_index, out_rgb6)) {
        return false;
    }
    for (i = 0; map != NULL && i < (int)map->creatureTypeCount; ++i) {
        const unsigned int type = map->allowedCreatureTypes[i];
        uint8_t packed;
        unsigned int slot;
        packed = aspects[type].replacementColorSetIndices;
        for (slot = 0; slot < 2; ++slot) {
            const uint8_t set = (uint8_t)((packed >> (slot * 4U)) & 0x0fU);
            /* DUNVIEW.C F0093:2810-2814 converts the nonzero ordinal
             * with M001_ORDINAL_TO_INDEX before F8160 indexes G8175. */
            if (set != 0U) replacement_set[slot] = (uint8_t)(set - 1U);
        }
    }
    /* C25/F8160 rewrites colors 9 and 10 in all six light tables. The
     * indexed PC34 viewport reads the selected table through bank 16..31. */
    for (i = 0; i < 2; ++i) {
        const uint8_t *rgb = creature_palette[replacement_set[i]][dungeon_palette_index];
        memcpy(out_rgb6[25 + i], rgb, 3U);
    }
    return true;
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_get_wall_frame
 *
 * Source: DUNVIEW.C G0163_aauc_Graphic558_Frame_Walls[12][8] · G0711 · G0712
 *   Returns the frame descriptor for the given view square position.
 *   Extended to cover CSB D3L2/D3R2/D2L2/D2R2 via csb_v1_vp_get_wall_frame().
 * ──────────────────────────────────────────────────────────────────────── */
const DM1_WallFrame *dm1_viewport_3d_get_wall_frame(DM1_ViewSquareIndex square)
{
    return csb_v1_vp_get_wall_frame(square);
}

DM1_ViewportBlitClipGate dm1_viewport_3d_resolve_wall_blit_clip_gate(const DM1_WallFrame *frame,
                                                                      int source_width,
                                                                      int source_height)
{
    DM1_ViewportBlitClipGate gate;
    memset(&gate, 0, sizeof(gate));
    gate.source_lines = "DUNVIEW.C:3053-3058,3198-3204; COORD.C:2390-2409; IMAGE3.C:866-889";

    if (!frame || source_width <= 0 || source_height <= 0) return gate;

    int dst_x = frame->left_x;
    int dst_y = frame->top_y;
    int src_x = frame->blit_x;
    int src_y = frame->blit_y;
    int width = (int)frame->right_x - (int)frame->left_x + 1;
    int height = (int)frame->bottom_y - (int)frame->top_y + 1;

    if (width <= 0 || height <= 0) return gate;
    if (src_x >= source_width || src_y >= source_height) return gate;

    if (dst_x < 0) { src_x -= dst_x; width += dst_x; dst_x = 0; }
    if (dst_y < 0) { src_y -= dst_y; height += dst_y; dst_y = 0; }
    if (dst_x + width > DM1_VIEWPORT_WIDTH) width = DM1_VIEWPORT_WIDTH - dst_x;
    if (dst_y + height > DM1_VIEWPORT_HEIGHT) height = DM1_VIEWPORT_HEIGHT - dst_y;

    if (src_x < 0) { dst_x -= src_x; width += src_x; src_x = 0; }
    if (src_y < 0) { dst_y -= src_y; height += src_y; src_y = 0; }
    if (src_x + width > source_width) width = source_width - src_x;
    if (src_y + height > source_height) height = source_height - src_y;

    if (width <= 0 || height <= 0) return gate;

    gate.visible = true;
    gate.src_x = (int16_t)src_x;
    gate.src_y = (int16_t)src_y;
    gate.dst_x = (int16_t)dst_x;
    gate.dst_y = (int16_t)dst_y;
    gate.width = (int16_t)width;
    gate.height = (int16_t)height;
    return gate;
}

size_t dm1_viewport_3d_draw_order_count(void)
{
    return sizeof(s_draw_order) / sizeof(s_draw_order[0]);
}

const DM1_ViewportDrawStep *dm1_viewport_3d_get_draw_order_step(size_t index)
{
    if (index >= dm1_viewport_3d_draw_order_count()) return NULL;
    return &s_draw_order[index];
}

int dm1_v1_viewport_base_graphic_pc34(int layer,
                                      int* outGraphic,
                                      int* outX,
                                      int* outY,
                                      int* outW,
                                      int* outH)
{
    switch (layer) {
        case 0:
            /* ReDMCSB DUNVIEW.C F0098: ceiling bitmap C079, 224x39. */
            if (outGraphic) *outGraphic = 79;
            if (outX) *outX = 0;
            if (outY) *outY = 0;
            if (outW) *outW = 224;
            if (outH) *outH = 39;
            return 1;
        case 1:
            /* ReDMCSB DUNVIEW.C F0098: floor bitmap C078 below ceiling. */
            if (outGraphic) *outGraphic = 78;
            if (outX) *outX = 0;
            if (outY) *outY = 39;
            if (outW) *outW = 224;
            if (outH) *outH = 97;
            return 1;
        default:
            return 0;
    }
}

int dm1_v1_viewport_source_composition_order_count_pc34(void)
{
    return 16;
}

int dm1_v1_viewport_source_composition_order_step_pc34(int ordinal)
{
    static const int kCompositionOrder[] = {
        1,  /* floor/ceiling base */
        2,  /* pits */
        3,  /* floor ornaments */
        4,  /* side walls */
        5,  /* front walls */
        6,  /* wall ornaments */
        7,  /* stairs */
        8,  /* teleporter fields */
        9,  /* side doors */
        10, /* side door ornaments */
        11, /* side destroyed-door masks */
        12, /* center doors */
        13, /* center door ornaments */
        14, /* center destroyed-door masks */
        15, /* center door buttons */
        16  /* D3R door button */
    };
    if (ordinal < 0 ||
        ordinal >= (int)(sizeof(kCompositionOrder) / sizeof(kCompositionOrder[0]))) {
        return 0;
    }
    return kCompositionOrder[ordinal];
}

size_t dm1_viewport_3d_far_object_pass_spec_count(void)
{
    return sizeof(s_far_object_pass_specs) / sizeof(s_far_object_pass_specs[0]);
}

const DM1_ViewportFarObjectPassSpec *dm1_viewport_3d_get_far_object_pass_spec(size_t index)
{
    if (index >= dm1_viewport_3d_far_object_pass_spec_count()) return NULL;
    return &s_far_object_pass_specs[index];
}

const DM1_ViewportFarObjectPassSpec *dm1_viewport_3d_get_far_object_pass_spec_for_square(DM1_ViewSquareIndex square)
{
    for (size_t i = 0; i < dm1_viewport_3d_far_object_pass_spec_count(); ++i) {
        if (s_far_object_pass_specs[i].square == square) return &s_far_object_pass_specs[i];
    }
    return NULL;
}

int dm1_viewport_3d_resolve_relative_map_xy(int direction,
                                            int rel_depth,
                                            int rel_lateral,
                                            int origin_x,
                                            int origin_y,
                                            int16_t *out_x,
                                            int16_t *out_y)
{
    int normalized;
    int forward_dx;
    int forward_dy;
    int right_dx;
    int right_dy;
    int x;
    int y;

    if (!out_x || !out_y) return 0;

    /* Source lock: ReDMCSB DUNGEON.C:1371-1421
     * F0150 applies the forward vector for P0254, then simulates a right
     * turn and applies P0255. DUNVIEW.C:8466-8542 calls F0150 for each F0128
     * visible square offset before dispatching the corresponding draw helper.
     */
    normalized = direction & 0x0003;
    switch (normalized) {
    case 0:
        forward_dx = 0;
        forward_dy = -1;
        right_dx = 1;
        right_dy = 0;
        break;
    case 1:
        forward_dx = 1;
        forward_dy = 0;
        right_dx = 0;
        right_dy = 1;
        break;
    case 2:
        forward_dx = 0;
        forward_dy = 1;
        right_dx = -1;
        right_dy = 0;
        break;
    default:
        forward_dx = -1;
        forward_dy = 0;
        right_dx = 0;
        right_dy = -1;
        break;
    }

    x = origin_x + rel_depth * forward_dx + rel_lateral * right_dx;
    y = origin_y + rel_depth * forward_dy + rel_lateral * right_dy;
    *out_x = (int16_t)x;
    *out_y = (int16_t)y;
    return 1;
}

int dm1_viewport_3d_resolve_draw_order_step(size_t index,
                                            int direction,
                                            int origin_x,
                                            int origin_y,
                                            DM1_ViewportResolvedDrawStep *out_step)
{
    const DM1_ViewportDrawStep *step = dm1_viewport_3d_get_draw_order_step(index);
    if (!step || !out_step) return 0;
    memset(out_step, 0, sizeof(*out_step));
    out_step->square = step->square;
    out_step->rel_depth = step->rel_depth;
    out_step->rel_lateral = step->rel_lateral;
    out_step->redmcsb_function = step->redmcsb_function;
    out_step->source_lines = "DUNGEON.C:1371-1421; DUNVIEW.C:8466-8542";
    return dm1_viewport_3d_resolve_relative_map_xy(
        direction, step->rel_depth, step->rel_lateral, origin_x, origin_y,
        &out_step->map_x, &out_step->map_y);
}

const DM1_ViewportNoWriteSpec *dm1_viewport_3d_get_d3l1_no_write_spec(void)
{
    return &s_d3l1_no_write_spec;
}


size_t dm1_viewport_3d_wall_draw_spec_count(void)
{
    return sizeof(s_wall_draw_specs) / sizeof(s_wall_draw_specs[0]);
}

const DM1_ViewportWallDrawSpec *dm1_viewport_3d_get_wall_draw_spec(size_t index)
{
    if (index >= dm1_viewport_3d_wall_draw_spec_count()) return NULL;
    return &s_wall_draw_specs[index];
}

const DM1_ViewportWallDrawSpec *dm1_viewport_3d_get_wall_draw_spec_for_square(DM1_ViewSquareIndex square)
{
    for (size_t i = 0; i < dm1_viewport_3d_wall_draw_spec_count(); ++i) {
        if (s_wall_draw_specs[i].square == square) return &s_wall_draw_specs[i];
    }
    return NULL;
}

const DM1_ViewportWallDrawSpec *dm1_viewport_3d_get_side_wall_draw_spec_for_rel(int rel_forward,
                                                                                int rel_side)
{
    size_t i;
    for (i = 0; i < dm1_viewport_3d_wall_draw_spec_count(); ++i) {
        const DM1_ViewportWallDrawSpec *spec = &s_wall_draw_specs[i];
        if (spec->center_wall) {
            continue;
        }
        if (spec->runtime_rel_forward == rel_forward &&
            spec->runtime_rel_side == rel_side) {
            return spec;
        }
    }
    return NULL;
}

DM1_WallSetIndex dm1_viewport_3d_select_wall_bitmap(const DM1_ViewportWallDrawSpec *spec,
                                                    bool parity_flip,
                                                    bool *flip_horizontally)
{
    if (flip_horizontally) *flip_horizontally = false;
    if (!spec) return DM1_WALL_SET_COUNT;
    if (parity_flip) {
        if (flip_horizontally) *flip_horizontally = spec->parity_flips_horizontally;
        return spec->parity_wall;
    }
    return spec->native_wall;
}

bool dm1_viewport_3d_wall_occludes_floor_items(const DM1_ViewportWallDrawSpec *spec, bool front_alcove)
{
    if (!spec) return true;
    if (!front_alcove) return true;
    return !spec->front_alcove_reveals_contents;
}

uint16_t dm1_viewport_3d_wall_item_cell_order(const DM1_ViewportWallDrawSpec *spec, bool front_alcove)
{
    return dm1_viewport_3d_wall_occludes_floor_items(spec, front_alcove)
        ? 0xffffu
        : 0x0000u;
}

int dm1_v1_graphic_wallset0_index_pc34(int wall_index)
{
    if (wall_index < 0 || wall_index >= DM1_WALL_SET_COUNT) {
        return -1;
    }
    return 93 + wall_index;
}

int dm1_viewport_3d_wall_host_material_receipt_pc34(
    int map_wall_set,
    int graphic_index,
    int transparent_color,
    bool flip_horizontally,
    int expected_width,
    int expected_height,
    DM1_ViewportWallHostMaterialReceiptPc34 *out_receipt)
{
    DM1_ViewportWallHostMaterialReceiptPc34 receipt;
    if (!out_receipt || graphic_index < 0 ||
        expected_width <= 0 || expected_height <= 0) {
        return 0;
    }
    memset(&receipt, 0, sizeof(receipt));
    receipt.valid = true;
    receipt.map_wall_set = map_wall_set;
    receipt.graphic_index = graphic_index;
    receipt.transparent_color = transparent_color;
    receipt.flip_horizontally = flip_horizontally;
    receipt.expected_width = expected_width;
    receipt.expected_height = expected_height;
    *out_receipt = receipt;
    return 1;
}

int dm1_viewport_3d_build_d3_side_wall_host_handoff_pc34(
    DM1_ViewSquareIndex square,
    bool parity_flip,
    bool wall_like,
    bool front_alcove,
    DM1_ViewportD3SideWallHostHandoffPc34 *out_handoff)
{
    const DM1_ViewportWallDrawSpec *spec;
    DM1_ViewportD3SideWallHostHandoffPc34 handoff;

    if (!out_handoff ||
        (square != DM1_VIEW_SQUARE_D3L2 && square != DM1_VIEW_SQUARE_D3R2 &&
         square != DM1_VIEW_SQUARE_D3L && square != DM1_VIEW_SQUARE_D3R)) {
        return 0;
    }
    spec = dm1_viewport_3d_get_wall_draw_spec_for_square(square);
    if (!spec) {
        return 0;
    }
    memset(&handoff, 0, sizeof(handoff));
    handoff.handled = true;
    handoff.draw_wall = wall_like;
    handoff.falls_through_to_f0115 =
        !wall_like || (front_alcove && spec->front_alcove_reveals_contents);
    handoff.selected_wall = dm1_viewport_3d_select_wall_bitmap(
        spec, parity_flip, &handoff.flip_horizontally);
    handoff.pc34_zone = spec->pc34_zone;
    handoff.dst_x = spec->runtime_dst_x;
    handoff.dst_y = spec->runtime_dst_y;
    handoff.width = spec->runtime_width;
    handoff.height = spec->runtime_height;
    handoff.transparent_color = 10;
    handoff.redmcsb_function = spec->redmcsb_function;
    handoff.source_lines = spec->source_lines;
    /* ReDMCSB DUNVIEW.C F0676:6254-6289 / F0677:6321-6356 select
     * C702/C703, and F0116:6421-6437 / F0117:6554-6573 select C705/C706.
     * All four use C10-transparent wall material, return for ordinary
     * walls, and retain their source-defined F0115 fallthrough. */
    *out_handoff = handoff;
    return 1;
}

int dm1_viewport_3d_build_side_wall_host_receipt_pc34(
    DM1_ViewSquareIndex square,
    int map_wall_set,
    bool parity_flip,
    bool wall_like,
    bool front_alcove,
    int max_visible_forward,
    const DM1_ViewportLaneVisibilityReceiptPc34 *visibility,
    DM1_ViewportSideWallHostReceiptPc34 *out_receipt)
{
    const DM1_ViewportWallDrawSpec *spec;
    DM1_ViewportSideWallHostReceiptPc34 receipt;
    DM1_WallSetIndex selected_wall;
    bool flip_horizontally = false;
    int wallset0_graphic_index;

    if (!out_receipt || !visibility) {
        return 0;
    }
    memset(&receipt, 0, sizeof(receipt));
    spec = dm1_viewport_3d_get_wall_draw_spec_for_square(square);
    /* ReDMCSB DUNVIEW.C F0128:8466-8477 has D4 F0115 calls but no D4
     * wall-zone case. F0115 exits on depth > 3 before choosing C702..C717,
     * so an absent wall spec is deliberately a no-receipt/no-draw result. */
    if (!spec || spec->center_wall) {
        *out_receipt = receipt;
        return 0;
    }
    receipt.handled = true;
    receipt.square = square;
    receipt.pc34_zone = spec->pc34_zone;
    receipt.dst_x = spec->runtime_dst_x;
    receipt.dst_y = spec->runtime_dst_y;
    receipt.width = spec->runtime_width;
    receipt.height = spec->runtime_height;
    receipt.redmcsb_function = spec->redmcsb_function;
    receipt.source_lines = spec->source_lines;

    /* ReDMCSB DUNVIEW.C F0128:8478-8533 invokes each side square before
     * its center square. Side-wall material is not pre-culled by nearer
     * same-lane occupancy; the nearer source wall panel overpaints the farther
     * one in the same far-to-near wall pass. Lane masks remain for later
     * floor/content/effect passes, not for F0116/F0117/F0119/F0120 walls. */
    if (!wall_like || spec->runtime_rel_forward > max_visible_forward) {
        receipt.falls_through_to_f0115 =
            !wall_like || (front_alcove && spec->front_alcove_reveals_contents);
        *out_receipt = receipt;
        return 1;
    }

    selected_wall = dm1_viewport_3d_select_wall_bitmap(
        spec, parity_flip, &flip_horizontally);
    if (selected_wall >= DM1_WALL_SET_COUNT) {
        *out_receipt = receipt;
        return 1;
    }
    wallset0_graphic_index =
        dm1_v1_graphic_wallset0_index_pc34((int)selected_wall);
    if (!dm1_viewport_3d_wall_host_material_receipt_pc34(
            map_wall_set, wallset0_graphic_index, 10, flip_horizontally,
            receipt.width, receipt.height, &receipt.material)) {
        *out_receipt = receipt;
        return 1;
    }
    /* ReDMCSB DUNVIEW.C G0163 rows 585-586 describe C710/C711 as
     * 75x71 destination zones, while F0119/F0120 consume the complete
     * 78x74 Graphic558 backing bitmap. The host validates that real backing
     * surface, then crops its copy to receipt.width/height. */
    if (receipt.pc34_zone == DM1_PC34_ZONE_WALL_D2L ||
        receipt.pc34_zone == DM1_PC34_ZONE_WALL_D2R) {
        receipt.material.expected_width = 78;
        receipt.material.expected_height = 74;
    }
    receipt.draw_wall = true;
    *out_receipt = receipt;
    return 1;
}

int dm1_viewport_3d_center_door_button_host_plan_pc34(
    int depth_index,
    DM1_ViewportCenterDoorButtonHostPlanPc34 *out_plan)
{
    DM1_ViewportCenterDoorButtonHostPlanPc34 plan;
    if (!out_plan || depth_index < 0 || depth_index > 2) return 0;
    memset(&plan, 0, sizeof(plan));
    plan.view_index = depth_index == 0 ? DM1_VIEW_DOOR_BUTTON_D1C :
        (depth_index == 1 ? DM1_VIEW_DOOR_BUTTON_D2C : DM1_VIEW_DOOR_BUTTON_D3C);
    plan.frame = dm1_v1_viewport_get_door_button_frame_pc34(1, plan.view_index);
    if (!plan.frame) return 0;
    /* ReDMCSB DUNVIEW.C F0110:4163,4204-4210: G0208 selects the view
     * frame, then F0132/F0791 blit it with C10 and D2/D3 palette changes. */
    plan.palette_remap =
        dm1_v1_viewport_get_door_button_palette_remap_pc34(plan.view_index);
    plan.transparent_color = 10;
    plan.valid = true;
    *out_plan = plan;
    return 1;
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_set_wall_frame_bitmaps
 *
 * Wires wall-frame bitmaps into the V1 viewport drawing pipeline.
 * This is the asset-population step: the M11 engine calls this after
 * loading GRAPHICS.DAT wall-set bitmaps via its own asset system.
 *
 * Source: DUNVIEW.C F0096 (line 2225) · DEFS.H G2107/G2110-G2120 (I34E)
 * ──────────────────────────────────────────────────────────────────────── */
void dm1_viewport_3d_set_wall_frame_bitmaps(const uint8_t *bitmap)
{
    g_dm1_wall_frame_bitmaps = bitmap;
}

DM1_ViewportCellOrder dm1_viewport_3d_decode_cell_order(uint16_t order)
{
    DM1_ViewportCellOrder out;
    memset(&out, 0, sizeof(out));
    out.cell_order = order;

    uint16_t remaining = order;
    uint16_t first = remaining & 0x000f;
    if (first == 0) {
        out.alcove = true;
        return out;
    }
    if (first & 0x0008) {
        out.door_pass = (unsigned char)((first & 0x0007) + 1);
        remaining >>= 4;
    }
    for (int i = 0; i < 4; ++i) {
        uint16_t cell = remaining & 0x000f;
        if (cell == 0) break;
        out.cells[out.cell_count++] = (unsigned char)cell;
        remaining >>= 4;
    }
    return out;
}

size_t dm1_viewport_3d_thing_layer_spec_count(void)
{
    return sizeof(s_thing_layers) / sizeof(s_thing_layers[0]);
}

const DM1_ViewportThingLayerSpec *dm1_viewport_3d_get_thing_layer_spec(size_t index)
{
    if (index >= dm1_viewport_3d_thing_layer_spec_count()) return NULL;
    return &s_thing_layers[index];
}


size_t dm1_viewport_3d_projectile_occlusion_spec_count(void)
{
    return sizeof(s_projectile_occlusion_specs) / sizeof(s_projectile_occlusion_specs[0]);
}

const DM1_ViewportProjectileOcclusionSpec *dm1_viewport_3d_get_projectile_occlusion_spec(size_t index)
{
    if (index >= dm1_viewport_3d_projectile_occlusion_spec_count()) return NULL;
    return &s_projectile_occlusion_specs[index];
}

const DM1_ViewportProjectileOcclusionSpec *dm1_viewport_3d_get_projectile_occlusion_spec_for_square(DM1_ViewSquareIndex square)
{
    for (size_t i = 0; i < dm1_viewport_3d_projectile_occlusion_spec_count(); ++i) {
        if (s_projectile_occlusion_specs[i].square == square) return &s_projectile_occlusion_specs[i];
    }
    return NULL;
}

int dm1_viewport_3d_projectile_zone_for_cell(const DM1_ViewportProjectileOcclusionSpec *spec, unsigned char view_cell)
{
    if (!spec || view_cell > 3 || spec->g2028_row < 0) return -1;
    if ((spec->view_depth == 3) && (view_cell <= 1)) return -1;
    if ((spec->view_depth == 0) && (view_cell >= 2)) return -1;
    return 2900 + ((int)spec->g2028_row * 4) + view_cell;
}

int dm1_viewport_3d_projectile_scale_index_for_cell(const DM1_ViewportProjectileOcclusionSpec *spec, unsigned char view_cell)
{
    if (!spec || view_cell > 3) return -1;
    if (dm1_viewport_3d_projectile_zone_for_cell(spec, view_cell) < 0) return -1;
    return (spec->view_depth << 1) - (view_cell >> 1);
}

bool dm1_viewport_3d_projectile_visible_after_wall_case(const DM1_ViewportWallDrawSpec *wall,
                                                        bool front_alcove)
{
    if (!wall) return true;
    if (!wall->wall_case_returns) return true;
    return front_alcove && wall->front_alcove_reveals_contents;
}

size_t dm1_viewport_3d_explosion_occlusion_spec_count(void)
{
    return sizeof(s_explosion_occlusion_specs) / sizeof(s_explosion_occlusion_specs[0]);
}

const DM1_ViewportExplosionOcclusionSpec *dm1_viewport_3d_get_explosion_occlusion_spec(size_t index)
{
    if (index >= dm1_viewport_3d_explosion_occlusion_spec_count()) return NULL;
    return &s_explosion_occlusion_specs[index];
}

const DM1_ViewportExplosionOcclusionSpec *dm1_viewport_3d_get_explosion_occlusion_spec_for_square(DM1_ViewSquareIndex square)
{
    for (size_t i = 0; i < dm1_viewport_3d_explosion_occlusion_spec_count(); ++i) {
        if (s_explosion_occlusion_specs[i].square == square) return &s_explosion_occlusion_specs[i];
    }
    return NULL;
}

int dm1_viewport_3d_explosion_d0c_pattern_zone(const DM1_ViewportExplosionOcclusionSpec *spec)
{
    if (!spec || !spec->d0c_pattern_zone) return -1;
    return 4;
}

int dm1_viewport_3d_explosion_centered_zone(const DM1_ViewportExplosionOcclusionSpec *spec)
{
    if (!spec || spec->d0c_pattern_zone || spec->g2034_row < 0) return -1;
    return 3014 + spec->g2034_row;
}

int dm1_viewport_3d_explosion_two_cell_zone(const DM1_ViewportExplosionOcclusionSpec *spec, unsigned char front_cell)
{
    if (!spec || spec->d0c_pattern_zone || spec->g2034_row < 0 || front_cell > 1) return -1;
    return 3031 + ((int)spec->g2034_row * 2) + front_cell;
}

int dm1_viewport_3d_explosion_rebirth_step1_zone(const DM1_ViewportExplosionOcclusionSpec *spec)
{
    if (!spec || spec->rebirth_row < 0) return -1;
    return 3000 + spec->rebirth_row;
}

int dm1_viewport_3d_explosion_rebirth_step2_zone(const DM1_ViewportExplosionOcclusionSpec *spec)
{
    if (!spec || spec->d0c_pattern_zone || spec->rebirth_row < 0) return -1;
    return 3007 + spec->rebirth_row;
}

size_t dm1_viewport_3d_door_front_occlusion_spec_count(void)
{
    return sizeof(s_door_front_occlusion_specs) / sizeof(s_door_front_occlusion_specs[0]);
}

const DM1_ViewportDoorFrontOcclusionSpec *dm1_viewport_3d_get_door_front_occlusion_spec(size_t index)
{
    if (index >= dm1_viewport_3d_door_front_occlusion_spec_count()) return NULL;
    return &s_door_front_occlusion_specs[index];
}

const DM1_ViewportDoorFrontOcclusionSpec *dm1_viewport_3d_get_door_front_occlusion_spec_for_square(DM1_ViewSquareIndex square)
{
    for (size_t i = 0; i < dm1_viewport_3d_door_front_occlusion_spec_count(); ++i) {
        if (s_door_front_occlusion_specs[i].square == square) return &s_door_front_occlusion_specs[i];
    }
    return NULL;
}

DM1_ViewportD3BackWallRuntimeReceipt dm1_viewport_3d_build_d3_back_wall_runtime_receipt(
    DM1_ViewSquareIndex square,
    int element)
{
    DM1_ViewportD3BackWallRuntimeReceipt receipt;
    memset(&receipt, 0, sizeof(receipt));
    receipt.square = square;
    receipt.element = element;

    const DM1_ViewportFloorFieldOrderSpec *order =
        dm1_viewport_3d_get_floor_field_order_spec_for_square(square);
    const DM1_ViewportDoorFrontOcclusionSpec *door =
        dm1_viewport_3d_get_door_front_occlusion_spec_for_square(square);

    if (order) {
        receipt.wall_case_returns_before_things =
            order->wall_case_returns_before_things && element == DM1_VP_ELEMENT_WALL;
        receipt.field_after_thing_passes =
            order->field_after_things && element == DM1_VP_ELEMENT_TELEPORTER;
        receipt.field_source_lines = order->field_source_lines;
    }

    if (element == DM1_VP_ELEMENT_DOOR_FRONT && door) {
        receipt.rear_cell_order = door->rear_cell_order;
        receipt.front_cell_order = door->front_cell_order;
        receipt.thing_pass_count = 2;
        receipt.floor_ornament_before_rear_pass = true;
        receipt.door_front_between_passes = true;
        receipt.rear_pass_source_lines = door->rear_pass_source_lines;
        receipt.door_source_lines = door->door_source_lines;
        receipt.front_pass_source_lines = door->front_pass_source_lines;
    } else if (order && !receipt.wall_case_returns_before_things) {
        receipt.rear_cell_order = order->cell_order;
        receipt.thing_pass_count =
            order->objects_creatures_projectiles_before_explosions ? 1 : 0;
        receipt.floor_ornament_before_rear_pass =
            order->floor_ornament_before_things;
        receipt.rear_pass_source_lines = order->things_source_lines;
    }

    return receipt;
}

static int dm1_viewport_3d_d3_back_wall_side_slot(DM1_ViewSquareIndex square)
{
    if (square == DM1_VIEW_SQUARE_D3L2) return 0;
    if (square == DM1_VIEW_SQUARE_D3R2) return 1;
    return -1;
}

static int dm1_viewport_3d_d3_door_front_temp_bytes(
    const DM1_V1_D3L2D3R2F0111DoorFrontMaterialPlanPc34 *plan)
{
    if (!plan || plan->source_stride_bytes <= 0 || plan->height <= 0) {
        return 0;
    }
    return plan->source_stride_bytes * plan->height;
}

static int dm1_viewport_3d_d3_door_front_packed_source_ready(
    const DM1_Viewport3DState *state,
    int slot,
    const DM1_V1_D3L2D3R2F0111DoorFrontMaterialPlanPc34 *plan)
{
    if (!state || !plan || slot < 0 || slot >= 2) return 0;
    return state->door_front_d3_packed_source[slot] &&
           state->door_front_d3_packed_stride_bytes[slot] >= plan->source_stride_bytes &&
           state->door_front_d3_packed_height[slot] >= plan->height;
}

static int dm1_viewport_3d_d3_door_front_temp_ready(
    const DM1_Viewport3DState *state,
    const DM1_V1_D3L2D3R2F0111DoorFrontMaterialPlanPc34 *plan)
{
    int required = dm1_viewport_3d_d3_door_front_temp_bytes(plan);
    return state && state->temp_bitmap && required > 0 &&
           state->temp_bitmap_size >= required;
}

static int dm1_viewport_3d_floor_ornament_side_for_square(
    DM1_ViewSquareIndex square);

DM1_ViewportD3BackWallRuntimeReceipt dm1_viewport_3d_build_d3_back_wall_runtime_asset_receipt(
    const DM1_Viewport3DState *state,
    DM1_ViewSquareIndex square,
    int element)
{
    DM1_ViewportD3BackWallRuntimeReceipt receipt =
        dm1_viewport_3d_build_d3_back_wall_runtime_receipt(square, element);
    int slot = dm1_viewport_3d_d3_back_wall_side_slot(square);

    if (!state || slot < 0) return receipt;

    if (receipt.floor_ornament_before_rear_pass) {
        DM1_FloorOrnamentRenderPlanPc34 plan;
        int rel_side = dm1_viewport_3d_floor_ornament_side_for_square(square);
        receipt.floor_ornament_asset_index = state->floor_ornament_indices[slot];
        receipt.floor_ornament_asset_bound = receipt.floor_ornament_asset_index != 0;
        if (rel_side != 0 &&
            dm1_v1_floor_ornament_source_zone_pc34(3, rel_side, &plan)) {
            const uint8_t *pixels = NULL;
            int width = 0;
            int height = 0;
            receipt.floor_ornament_blit_plan_bound = true;
            receipt.floor_ornament_graphic_index =
                receipt.floor_ornament_asset_index;
            receipt.floor_ornament_dst_x = (int16_t)plan.blit.dstX;
            receipt.floor_ornament_dst_y = (int16_t)plan.blit.dstY;
            receipt.floor_ornament_width = (int16_t)plan.blit.width;
            receipt.floor_ornament_height = (int16_t)plan.blit.height;
            if (receipt.floor_ornament_asset_bound &&
                state->graphic_provider_callback &&
                state->graphic_provider_callback(
                    state->graphic_provider_user_data,
                    receipt.floor_ornament_asset_index,
                    &pixels,
                    &width,
                    &height) &&
                pixels &&
                width >= plan.blit.width &&
                height >= plan.blit.height) {
                receipt.floor_ornament_graphics_dat_bound = true;
                receipt.floor_ornament_graphics_dat_width = (int16_t)width;
                receipt.floor_ornament_graphics_dat_height = (int16_t)height;
            }
            /* F0108 has no host-colored substitute: absent original pixels
             * remain an unmaterialized source receipt and draw nothing. */
            receipt.floor_ornament_used_bounded_fallback = false;
        }
    }

    if (receipt.door_front_between_passes) {
        const DM1_V1_D3L2D3R2F0111DoorFrontSpecPc34 *spec =
            dm1_v1_viewport_d3l2_d3r2_f0111_door_front_pair_for_side_pc34(
                slot == 0 ? DM1_V1_D3L2_D3R2_F0111_SIDE_D3L2_PC34
                          : DM1_V1_D3L2_D3R2_F0111_SIDE_D3R2_PC34);
        DM1_V1_D3L2D3R2F0111DoorFrontMaterialPlanPc34 plan;
        receipt.door_front_asset_index = state->door_front_d3[slot];
        receipt.door_front_asset_bound = receipt.door_front_asset_index != 0;
        if (spec &&
            dm1_v1_viewport_d3l2_d3r2_f0111_door_front_pair_material_plan_pc34(
                spec, &plan)) {
            const uint8_t *pixels = NULL;
            int width = 0;
            int height = 0;
            receipt.door_front_blit_plan_bound = true;
            receipt.door_front_graphic_index = receipt.door_front_asset_index;
            receipt.door_front_zone_index = (int16_t)plan.door_zone;
            receipt.door_front_dst_x = (int16_t)plan.x;
            receipt.door_front_dst_y = (int16_t)plan.y;
            receipt.door_front_width = (int16_t)plan.width;
            receipt.door_front_height = (int16_t)plan.height;
            if (receipt.door_front_asset_bound &&
                state->graphic_provider_callback &&
                state->graphic_provider_callback(
                    state->graphic_provider_user_data,
                    receipt.door_front_asset_index,
                    &pixels,
                    &width,
                    &height) &&
                pixels &&
                width >= plan.width &&
                height >= plan.height) {
                receipt.door_front_graphics_dat_bound = true;
                receipt.door_front_graphics_dat_width = (int16_t)width;
                receipt.door_front_graphics_dat_height = (int16_t)height;
            }
            receipt.door_front_graphics_dat_packed_bound =
                dm1_viewport_3d_d3_door_front_packed_source_ready(
                    state, slot, &plan) ? true : false;
            receipt.door_front_temp_bitmap_bound =
                dm1_viewport_3d_d3_door_front_temp_ready(state, &plan)
                    ? true : false;
            /* F0111 has no indexed-color fallback: G0693 must be supplied
             * by F0489/GRAPHICS.DAT (directly or through G0074). */
            receipt.door_front_used_bounded_fallback = false;
            if (receipt.door_front_graphics_dat_packed_bound) {
                receipt.door_front_packed_stride_bytes =
                    state->door_front_d3_packed_stride_bytes[slot];
            }
        }
    }

    return receipt;
}

size_t dm1_viewport_3d_side_occlusion_spec_count(void)
{
    return sizeof(s_side_occlusion_specs) / sizeof(s_side_occlusion_specs[0]);
}

const DM1_ViewportSideOcclusionSpec *dm1_viewport_3d_get_side_occlusion_spec(size_t index)
{
    if (index >= dm1_viewport_3d_side_occlusion_spec_count()) return NULL;
    return &s_side_occlusion_specs[index];
}

const DM1_ViewportSideOcclusionSpec *dm1_viewport_3d_get_side_occlusion_spec_for_square(DM1_ViewSquareIndex square)
{
    for (size_t i = 0; i < dm1_viewport_3d_side_occlusion_spec_count(); ++i) {
        if (s_side_occlusion_specs[i].square == square) return &s_side_occlusion_specs[i];
    }
    return NULL;
}

size_t dm1_viewport_3d_thieves_eye_door_frame_occlusion_spec_count(void)
{
    return sizeof(s_thieves_eye_door_frame_occlusion_specs) / sizeof(s_thieves_eye_door_frame_occlusion_specs[0]);
}

const DM1_ViewportThievesEyeDoorFrameOcclusionSpec *dm1_viewport_3d_get_thieves_eye_door_frame_occlusion_spec(size_t index)
{
    if (index >= dm1_viewport_3d_thieves_eye_door_frame_occlusion_spec_count()) return NULL;
    return &s_thieves_eye_door_frame_occlusion_specs[index];
}

const DM1_ViewportThievesEyeDoorFrameOcclusionSpec *dm1_viewport_3d_get_thieves_eye_door_frame_occlusion_spec_for_square(DM1_ViewSquareIndex square)
{
    for (size_t i = 0; i < dm1_viewport_3d_thieves_eye_door_frame_occlusion_spec_count(); ++i) {
        if (s_thieves_eye_door_frame_occlusion_specs[i].square == square) return &s_thieves_eye_door_frame_occlusion_specs[i];
    }
    return NULL;
}

size_t dm1_viewport_3d_floor_field_order_spec_count(void)
{
    return sizeof(s_floor_field_order_specs) / sizeof(s_floor_field_order_specs[0]);
}

const DM1_ViewportFloorFieldOrderSpec *dm1_viewport_3d_get_floor_field_order_spec(size_t index)
{
    if (index >= dm1_viewport_3d_floor_field_order_spec_count()) return NULL;
    return &s_floor_field_order_specs[index];
}

const DM1_ViewportFloorFieldOrderSpec *dm1_viewport_3d_get_floor_field_order_spec_for_square(DM1_ViewSquareIndex square)
{
    for (size_t i = 0; i < dm1_viewport_3d_floor_field_order_spec_count(); ++i) {
        if (s_floor_field_order_specs[i].square == square) return &s_floor_field_order_specs[i];
    }
    return NULL;
}

size_t dm1_viewport_3d_d0l2_d0r2_f0108_composition_spec_count(void)
{
    return sizeof(s_d0l2_d0r2_f0108_composition_specs) /
           sizeof(s_d0l2_d0r2_f0108_composition_specs[0]);
}

const DM1_ViewportD0L2D0R2F0108CompositionSpec *
dm1_viewport_3d_get_d0l2_d0r2_f0108_composition_spec(size_t index)
{
    if (index >= dm1_viewport_3d_d0l2_d0r2_f0108_composition_spec_count()) return NULL;
    return &s_d0l2_d0r2_f0108_composition_specs[index];
}

const DM1_ViewportD0L2D0R2F0108CompositionSpec *
dm1_viewport_3d_get_d0l2_d0r2_f0108_composition_spec_for_square(DM1_ViewSquareIndex square)
{
    for (size_t i = 0; i < dm1_viewport_3d_d0l2_d0r2_f0108_composition_spec_count(); ++i) {
        if (s_d0l2_d0r2_f0108_composition_specs[i].square == square) {
            return &s_d0l2_d0r2_f0108_composition_specs[i];
        }
    }
    return NULL;
}

const DM1_ViewportPostCommandRedrawSpec *dm1_viewport_3d_post_command_redraw_spec(void)
{
    return &s_post_command_redraw;
}

const DM1_ViewportSameViewportCaptureContract *dm1_viewport_3d_same_viewport_capture_contract(void)
{
    return &s_same_viewport_capture_contract;
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_get_dungeon_element
 *
 * Returns the raw dungeon.dat cell value at (map_x, map_y).
 * When dungeon_grid is NULL (DM1 mode), returns 0 (WALL).
 *
 * The raw cell is a 16-bit value stored in the dungeon grid as a byte.
 * Low 5 bits = M034_SQUARE_TYPE = element type:
 *   0=WALL, 1=CORRIDOR, 2=PIT, 3=STAIRS, 4=DOOR,
 *   5=TELEPORTER, 6=FAKEWALL
 *
 * Extended aspect types (16-19) are derived by F0172 from raw type
 * plus wall configuration context.  Callers that already resolved those
 * aspects may provide dungeon_aspect_grid; raw bytes still use sq>>5.
 *
 * Source: ReDMCSB DUNGEON.C:1371-1421 F0150; DEFS.H M034_SQUARE_TYPE (sq>>5)
 * ──────────────────────────────────────────────────────────────────────── */
int dm1_viewport_3d_get_dungeon_element(const DM1_Viewport3DState *state,
                                        int map_x, int map_y)
{
    if (!state || !state->dungeon_grid) return 0;
    if (map_x < 0 || map_x >= state->dungeon_width) return 0;
    if (map_y < 0 || map_y >= state->dungeon_height) return 0;
    if (state->dungeon_aspect_grid) {
        return (int)(state->dungeon_aspect_grid[
            (unsigned)map_y * (unsigned)state->dungeon_width + (unsigned)map_x]);
    }
    /* Dungeon grid is row-major: [y * width + x]
     * Note: CSB uses column-major dungeon.dat layout, but the firestaff
     * dungeon loader converts to row-major when populating the grid. */
    return (int)(state->dungeon_grid[(unsigned)map_y * (unsigned)state->dungeon_width + (unsigned)map_x]);
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_draw_field
 *
 * Draw a field effect (teleporter/fluxcage) at the viewport position
 * corresponding to the relative view square.
 *
 * A source-bound caller samples the C076 field bitmap and the required
 * C070--C075 mask through the shared F0113 plan. Data-free geometry probes
 * retain the solid-colour branch below.
 *
 * field_color: VGA palette index for the field effect (default 0x1C=cyan).
 *
 * Source: ReDMCSB DUNVIEW.C F0113_DUNGEONVIEW_DrawField (line 4119)
 * ──────────────────────────────────────────────────────────────────────── */
/* F31 DUNVIEW.C:377,756-774,6495,6634. M601/M602 map
 * through G2035 to G0188 rows 3/4, using C071 with opposite flips.
 * Rows 0/1 belong to the outer D3L2/R2 lanes. */
int dm1_viewport_3d_f31_field_plan_pc34(
    int rel_forward, int rel_side, DM1_FieldRenderPlanPc34 *out)
{
    if (!out || rel_forward != 3 || (rel_side != -1 && rel_side != 1))
        return 0;
    return dm1_v1_field_render_plan_for_relative_pc34(rel_forward, rel_side, out);
}

static void dm1_viewport_3d_draw_field(DM1_Viewport3DState *state,
                                        int rel_forward,
                                        int rel_side,
                                        int field_color)
{
    DM1_FieldRenderPlanPc34 plan;
    DM1_FieldAssetBindingPc34 binding;
    const uint8_t *field_pixels = NULL;
    const uint8_t *mask_pixels = NULL;
    int field_width = 0;
    int field_height = 0;
    int mask_width = 0;
    int mask_height = 0;
    int field_start_unit_delta;
    int field_y_phase;
    if (!state || !state->viewport_pixels) return;

    if (!(state->fmtowns_background_parity &&
          dm1_viewport_3d_f31_field_plan_pc34(rel_forward, rel_side, &plan)) &&
        !dm1_v1_field_render_plan_for_relative_pc34(rel_forward, rel_side, &plan)) {
        return;
    }

    field_start_unit_delta = (int)((state->field_animation_tick >> 1) & 1u);
    field_y_phase = (int)((state->field_animation_tick * 7u) & 31u);
    if (state->field_phase_callback &&
        !state->field_phase_callback(state->field_phase_user_data,
                                     &field_start_unit_delta,
                                     &field_y_phase)) {
        return;
    }
    if (state->source_graphics_required && !state->field_phase_callback) {
        return;
    }

    /* ReDMCSB DUNVIEW.C F0113:4417-4461 obtains C076 plus its C070--C075
     * mask, then blits the source pixels through G0188's aspect geometry.
     * A live source session is all-or-nothing: no field or mask means no
     * draw, never the geometry-only cyan substitute. */
    if (state->graphic_provider_callback &&
        dm1_v1_field_asset_binding_pc34(&plan, &binding) &&
        state->graphic_provider_callback(state->graphic_provider_user_data,
                                         binding.fieldGraphicIndex,
                                         &field_pixels, &field_width,
                                         &field_height) &&
        field_pixels && field_width > 0 && field_height > 0 &&
        (!binding.maskRequired ||
         (state->graphic_provider_callback(state->graphic_provider_user_data,
                                           binding.maskGraphicIndex,
                                           &mask_pixels, &mask_width,
                                           &mask_height) &&
          mask_pixels && mask_width > 0 && mask_height > 0))) {
        int y;
        for (y = 0; y < plan.dstH; ++y) {
            int x;
            int dst_y = plan.dstY + y;
            if (dst_y < 0 || dst_y >= DM1_VIEWPORT_HEIGHT) continue;
            for (x = 0; x < plan.dstW; ++x) {
                int dst_x = plan.dstX + x;
                uint8_t pixel;
                if (dst_x < 0 || dst_x >= DM1_VIEWPORT_WIDTH ||
                    !dm1_v1_field_bitmap_pixel_with_phase_pc34(
                        &plan, field_start_unit_delta, field_y_phase, x, y,
                        field_pixels, field_width, field_height, field_width,
                        mask_pixels, mask_width, mask_height, mask_width,
                        &pixel)) {
                    continue;
                }
                /* BLITMASK.C F0133:1208/1323 uses C00 for the final
                 * F0132 on MEDIA720/713. Source C10 was cleared to C00
                 * in the temporary bitmap, and native C00 also skips. */
                if (state->field_final_black_transparent && pixel == 0u)
                    continue;
                state->viewport_pixels[dst_y * state->viewport_stride + dst_x] =
                    pixel;
            }
        }
        return;
    }

    if (state->source_graphics_required) return;

    int dst_x = plan.dstX;
    int dst_y = plan.dstY;
    int width = plan.dstW;
    int height = plan.dstH;

    if (dst_x < 0) { width += dst_x; dst_x = 0; }
    if (dst_y < 0) { height += dst_y; dst_y = 0; }
    if (dst_x + width > DM1_VIEWPORT_WIDTH) width = DM1_VIEWPORT_WIDTH - dst_x;
    if (dst_y + height > DM1_VIEWPORT_HEIGHT) height = DM1_VIEWPORT_HEIGHT - dst_y;
    if (width <= 0 || height <= 0) return;

    /* Draw solid field color rectangle */
    uint8_t *vp = state->viewport_pixels;
    int stride = state->viewport_stride;
    for (int y = 0; y < height; y++) {
        uint8_t *row = vp + (dst_y + y) * stride + dst_x;
        for (int x = 0; x < width; x++) {
            row[x] = (uint8_t)field_color;
        }
    }
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_draw_floor_ornament_simple
 *
 * Renders a floor ornament at the appropriate viewport position for
 * CSB back-wall squares (D3L2/D3R2) and near-wall squares (D2L2/D2R2).
 *
 * This is a bounded implementation of ReDMCSB F0108_DUNGEONVIEW_DrawFloorOrnament.
 * When a GRAPHICS.DAT provider is available, it blits the expanded source
 * bitmap through the source-locked G0206 zone with C10 transparency. Without
 * provider pixels it falls back to a flat diagnostic fill for tests.
 *
 * View floor index mapping (ReDMCSB DEFS.H C00_VIEW_FLOOR_D3L2/C01_VIEW_FLOOR_D3R2):
 *   D3L2 (square=-101): floor_index=0 (C00_VIEW_FLOOR_D3L2)
 *   D3R2 (square=-102): floor_index=1 (C01_VIEW_FLOOR_D3R2)
 *
 * Source: ReDMCSB DUNVIEW.C:3940-4015 F0108_DrawFloorOrnament;
 *   6270-6271 (D3L2 corridor/teleporter) · 6337-6351 (D3R2 corridor/teleporter);
 *   6849-6865 F0678 (D2L2) · 6877-6896 F0679 (D2R2)
 * ──────────────────────────────────────────────────────────────────────── */
static int dm1_viewport_3d_floor_ornament_side_for_square(
    DM1_ViewSquareIndex square)
{
    if (square == DM1_VIEW_SQUARE_D3L2 || square == DM1_VIEW_SQUARE_D3L) return -1;
    if (square == DM1_VIEW_SQUARE_D3R2 || square == DM1_VIEW_SQUARE_D3R) return 1;
    return 0;
}

int dm1_viewport_3d_draw_floor_ornament(
    DM1_Viewport3DState *state,
    DM1_ViewSquareIndex square,
    int floor_ornament_index)
{
    DM1_FloorOrnamentRenderPlanPc34 plan;
    int rel_side;
    int max_x;
    int max_y;
    uint8_t *vp;
    int stride;
    const uint8_t *provider_pixels = NULL;
    int provider_width = 0;
    int provider_height = 0;

    if (!state || !state->viewport_pixels) return 0;
    if (floor_ornament_index <= 0) return 0;

    rel_side = dm1_viewport_3d_floor_ornament_side_for_square(square);
    if (rel_side == 0 ||
        !dm1_v1_floor_ornament_source_zone_pc34(3, rel_side, &plan)) {
        return 0;
    }

    max_x = plan.blit.dstX + plan.blit.width;
    max_y = plan.blit.dstY + plan.blit.height;
    if (plan.blit.dstX < 0 || plan.blit.dstY < 0 ||
        max_x > DM1_VIEWPORT_WIDTH || max_y > DM1_VIEWPORT_HEIGHT ||
        plan.blit.width <= 0 || plan.blit.height <= 0) {
        return 0;
    }

    vp = state->viewport_pixels;
    stride = state->viewport_stride;

    /*
     * ReDMCSB F0108 DUNVIEW.C:3965-3998 obtains the native floor-ornament
     * bitmap through F0489, resolves the G0206 coordinate set, and blits with
     * C10 transparency. M11 supplies already-expanded GRAPHICS.DAT pixels via
     * the provider callback; DM1 owns the zone and transparency decision here.
     */
    if (state->graphic_provider_callback &&
        state->graphic_provider_callback(
            state->graphic_provider_user_data,
            floor_ornament_index,
            &provider_pixels,
            &provider_width,
            &provider_height) &&
        provider_pixels &&
        provider_width >= plan.blit.width &&
        provider_height >= plan.blit.height) {
        for (int y = 0; y < plan.blit.height; ++y) {
            const uint8_t *src = provider_pixels + y * provider_width;
            uint8_t *row = vp + (plan.blit.dstY + y) * stride + plan.blit.dstX;
            for (int x = 0; x < plan.blit.width; ++x) {
                uint8_t pixel = src[x];
                if (pixel != COLOR_TRANSPARENT) {
                    row[x] = pixel;
                }
            }
        }
        return 1;
    }

    /* F0108 calls F0489 for the original ornament graphic. Without that
     * caller-owned GRAPHICS.DAT span, there is no source pixel to present. */
    return 0;
}

static int dm1_viewport_3d_draw_d3_door_front_plan(
    DM1_Viewport3DState *state,
    DM1_ViewSquareIndex square,
    int door_front_index)
{
    const DM1_V1_D3L2D3R2F0111DoorFrontSpecPc34 *spec;
    DM1_V1_D3L2D3R2F0111DoorFrontMaterialPlanPc34 plan;
    int side;
    int slot;

    if (!state || !state->viewport_pixels) return 0;
    if (door_front_index <= 0) return 0;
    if (state->door_draw_callback) state->door_draw_callback(state->door_draw_user_data);

    if (square == DM1_VIEW_SQUARE_D3L2) {
        side = DM1_V1_D3L2_D3R2_F0111_SIDE_D3L2_PC34;
        slot = 0;
    } else if (square == DM1_VIEW_SQUARE_D3R2) {
        side = DM1_V1_D3L2_D3R2_F0111_SIDE_D3R2_PC34;
        slot = 1;
    } else {
        return 0;
    }

    spec = dm1_v1_viewport_d3l2_d3r2_f0111_door_front_pair_for_side_pc34(side);
    if (!spec ||
        !dm1_v1_viewport_d3l2_d3r2_f0111_door_front_pair_material_plan_pc34(
            spec, &plan)) {
        return 0;
    }
    if (plan.x < 0 || plan.y < 0 ||
        plan.x + plan.width > DM1_VIEWPORT_WIDTH ||
        plan.y + plan.height > DM1_VIEWPORT_HEIGHT ||
        plan.width <= 0 || plan.height <= 0) {
        return 0;
    }

    /* ReDMCSB F0676/F0677 call F0111 between the two F0115 passes
     * (DUNVIEW.C:6272,6339). F0111:4257-4334 copies G0693 to temporary
     * bitmap storage and draws it through C3700/C3710 with C10 transparency.
     * Use the existing material plan so real GRAPHICS.DAT bytes can replace
     * this bounded route without changing the runtime order. */
    {
        const uint8_t *provider_pixels = NULL;
        int provider_width = 0;
        int provider_height = 0;
        if (state->graphic_provider_callback &&
            state->graphic_provider_callback(
                state->graphic_provider_user_data,
                door_front_index,
                &provider_pixels,
                &provider_width,
                &provider_height) &&
            provider_pixels &&
            provider_width >= plan.width &&
            provider_height >= plan.height) {
            for (int y = 0; y < plan.height; ++y) {
                const uint8_t *src = provider_pixels + y * provider_width;
                uint8_t *dst =
                    state->viewport_pixels + (plan.y + y) * state->viewport_stride + plan.x;
                for (int x = 0; x < plan.width; ++x) {
                    uint8_t pixel = src[x];
                    if (pixel != COLOR_TRANSPARENT) {
                        dst[x] = pixel;
                    }
                }
            }
            return 1;
        }
    }

    /* ReDMCSB F0111 obtains G0693 through F0489 and copies native packed
     * rows into G0074_puc_Bitmap_Temporary before the C3700/C3710 blit.
     * Source: DUNVIEW.C:4218-4263, 4333-4334; F0676/F0677:6272,6339. */
    if (dm1_viewport_3d_d3_door_front_packed_source_ready(
            state, slot, &plan) &&
        dm1_viewport_3d_d3_door_front_temp_ready(state, &plan)) {
        const uint8_t *source = state->door_front_d3_packed_source[slot];
        int source_stride = state->door_front_d3_packed_stride_bytes[slot];
        for (int y = 0; y < plan.height; ++y) {
            memcpy(state->temp_bitmap + y * plan.source_stride_bytes,
                   source + y * source_stride,
                   (size_t)plan.source_stride_bytes);
        }
    }

    if (!dm1_viewport_3d_d3_door_front_temp_ready(state, &plan) &&
        !dm1_viewport_3d_d3_door_front_packed_source_ready(state, slot, &plan)) {
        /* F0111's C3700/C3710 blit consumes G0693/G0074 source pixels.
         * Missing PC34 media is unavailable, not a host-colored door. */
        return 0;
    }

    for (int y = 0; y < plan.height; ++y) {
        uint8_t expanded[DM1_V1_D3L2_D3R2_F0111_DOOR_FRONT_VIEWPORT_WIDTH_PC34];
        const uint8_t *src = NULL;
        uint8_t *dst = state->viewport_pixels + (plan.y + y) * state->viewport_stride + plan.x;
        int have_expanded = 0;

        if (dm1_viewport_3d_d3_door_front_temp_ready(state, &plan)) {
            src = state->temp_bitmap + y * plan.source_stride_bytes;
            have_expanded =
                dm1_v1_viewport_d3l2_d3r2_f0111_door_front_pair_materialize_row_pc34(
                    &plan, src, (size_t)plan.source_stride_bytes,
                    expanded, sizeof(expanded)) ? 1 : 0;
        } else if (dm1_viewport_3d_d3_door_front_packed_source_ready(
                       state, slot, &plan)) {
            src = state->door_front_d3_packed_source[slot] +
                  y * state->door_front_d3_packed_stride_bytes[slot];
            have_expanded =
                dm1_v1_viewport_d3l2_d3r2_f0111_door_front_pair_materialize_row_pc34(
                    &plan, src,
                    (size_t)state->door_front_d3_packed_stride_bytes[slot],
                    expanded, sizeof(expanded)) ? 1 : 0;
        }

        if (!have_expanded) {
            return 0;
        }
        for (int x = 0; x < plan.width; ++x) {
            uint8_t pixel = expanded[x];
            if (pixel != COLOR_TRANSPARENT) {
                dst[x] = pixel;
            }
        }
    }
    return 1;
}

/* MEDIA720 F0096 C00..C12, with mirrored lateral views sharing
 * their left bitmap. F0676/F0677 and F0120..F0124 select these zones. */
static int dm1_viewport_3d_media720_stairs_graphic(
    const DM1_Viewport3DState *state, int zone)
{
    static const int offsets[11] = { 0, 0, 0, 1, 0, 2, 3, 2, 4, 5, 4 };
    int down = zone >= 813;
    int ordinal = zone - (down ? 813 : 800);
    /* ReDMCSB DUNVIEW.C F0127 uses C06/C13 for D0C, mirrored
     * across its two halves. These are distinct from C04/C11 at D1L. */
    if (state && state->media720_stairs_base > 0) {
        if (zone == 811 || zone == 812) return state->media720_stairs_base + 6;
        if (zone == 824 || zone == 825) return state->media720_stairs_base + 13;
        /* C832/C833 share the C17 side-stair bitmap. */
        if (zone == 832 || zone == 833) return state->media720_stairs_base + 17;
        /* C826/C827 share the C14 side-stair bitmap. */
        if (zone == 826 || zone == 827) return state->media720_stairs_base + 14;
        /* C828-C831 use the separate C15/C16 side stair bitmaps. */
        if (zone == 828 || zone == 829) return state->media720_stairs_base + 15;
        if (zone == 830 || zone == 831) return state->media720_stairs_base + 16;
    }
    if (!state || state->media720_stairs_base <= 0 ||
        ordinal < 0 || ordinal >= 11) return 0;
    return state->media720_stairs_base + (down ? 7 : 0) + offsets[ordinal];
}

/* MEDIA720 F0128 swaps the opposite native side bitmap into G2107
 * and F0105 mirrors it when the party parity is odd. */
static int dm1_viewport_3d_amiga_opposite_wall(int zone, int graphic)
{
    switch (zone) {
    case 702: return graphic == 104 ? 103 : -1;
    case 703: return graphic == 103 ? 104 : -1;
    case 705: return graphic == 106 ? 105 : -1;
    case 706: return graphic == 105 ? 106 : -1;
    case 707: return graphic == 99 ? 98 : -1;
    case 708: return graphic == 98 ? 99 : -1;
    case 710: return graphic == 101 ? 100 : -1;
    case 711: return graphic == 100 ? 101 : -1;
    case 713: return graphic == 96 ? 95 : -1;
    case 714: return graphic == 95 ? 96 : -1;
    case 716: return graphic == 94 ? 93 : -1;
    case 717: return graphic == 93 ? 94 : -1;
    default: return -1;
    }
}

static int dm1_viewport_3d_draw_native_zone_graphic(
    DM1_Viewport3DState *state,
    DM1_ViewSquareIndex square,
    int graphic_index,
    int flipped,
    int zone_index)
{
    const DM1_WallFrame *frame;
    const uint8_t *pixels = NULL;
    int width = 0;
    int height = 0;

    int material_graphic = graphic_index;
    int amiga_opposite = state && state->native_floor_ceiling_parity
        ? dm1_viewport_3d_amiga_opposite_wall(zone_index, graphic_index) : -1;
    if (amiga_opposite > 0 && state->parity_flip) {
        material_graphic = amiga_opposite;
        flipped = 1;
    }
    /* F31 F0128:8408-8413 installs G3048's flipped opposite
     * wall in G2107. F0119/F0120/F0122/F0123/F0125/F0126
     * then call F0104 with that cached bitmap at the original zone. */
    if (state && state->fmtowns_background_parity && state->parity_flip) {
        switch (zone_index) {
        case 702: case 703: case 705: case 706: case 707: case 708: case 710: case 711:
        case 713: case 714: case 716: case 717:
            switch (graphic_index) {
            case 93: material_graphic = 94; break;
            case 94: material_graphic = 93; break;
            case 95: material_graphic = 96; break;
            case 96: material_graphic = 95; break;
            case 98: material_graphic = 99; break;
            case 99: material_graphic = 98; break;
            case 100: material_graphic = 101; break;
            case 101: material_graphic = 100; break;
            case 105: material_graphic = 106; break;
            case 106: material_graphic = 105; break;
            case 103: material_graphic = 104; break;
            case 104: material_graphic = 103; break;
            default: break;
            }
            if (material_graphic != graphic_index) flipped = 1;
            break;
        default: break;
        }
    }

    if (!state || !state->viewport_pixels || graphic_index <= 0) return 0;
    frame = wall_frame_for_state(state, square);
    if (!frame || !state->graphic_provider_callback ||
        !state->graphic_provider_callback(state->graphic_provider_user_data,
                                          material_graphic, &pixels, &width, &height) ||
        !pixels) {
        return 0;
    }

    /* Atari F0104/F0105 use native frame rectangles and source offsets,
     * rather than MEDIA720's coordinate-set placement. */
    if (state->stairs_blit_callback && graphic_index > 0 &&
        dm1_viewport_3d_media720_stairs_graphic(state, zone_index) ==
            graphic_index)
        return state->stairs_blit_callback(state->stairs_blit_user_data,
            pixels, width, height, zone_index, flipped,
            state->viewport_pixels, state->viewport_stride);

    /* F31 F0104/F0105 uses native F0635 zones for floor-pit overlays.
     * Those source bitmaps must be blitted at their zone coordinates instead
     * of being cropped into the unrelated PC34 wall frame. */
    if ((state->floor_pit_geometry_callback &&
        ((amiga_opposite > 0) ||
         ((zone_index == 716 && graphic_index == 94) ||
          (zone_index == 717 && graphic_index == 93) ||
          (zone_index == 702 && graphic_index == 104) ||
          (zone_index == 703 && graphic_index == 103) ||
          (zone_index == 705 && graphic_index == 106) ||
          (zone_index == 706 && graphic_index == 105) ||
          (zone_index == 707 && graphic_index == 99) ||
          (zone_index == 708 && graphic_index == 98) ||
          (zone_index == 710 && graphic_index == 101) ||
          (zone_index == 711 && graphic_index == 100) ||
          (zone_index == 713 && graphic_index == 96) ||
          (zone_index == 714 && graphic_index == 95)) ||
         (dm1_viewport_3d_media720_stairs_graphic(state, zone_index) ==
              graphic_index && graphic_index > 0) ||
         (graphic_index == 49 && (zone_index == 850 || zone_index == 851)) ||
         ((graphic_index == 52 || graphic_index == 58) &&
          (zone_index == 855 || zone_index == 857)) ||
         ((graphic_index == 53 || graphic_index == 59) && zone_index == 856) ||
         ((graphic_index == 54 || graphic_index == 60) &&
          (zone_index == 858 || zone_index == 860)) ||
         (graphic_index == 50 && (zone_index == 852 || zone_index == 854)) ||
         (graphic_index == 51 && zone_index == 853) ||
         ((graphic_index == 55 || graphic_index == 61) && zone_index == 859) ||
         ((graphic_index == 56 || graphic_index == 62) &&
          (zone_index == 861 || zone_index == 863)) ||
         ((graphic_index == 57 || graphic_index == 63) && zone_index == 862))) ||
        (state->floor_ornament_geometry_callback &&
          zone_index >= 1500 && zone_index <= 1532 &&
          ((graphic_index >= 385 && graphic_index <= 438) ||
           (graphic_index >= 379 && graphic_index <= 384)))) {
        int destination_x = 0, destination_y = 0;
        DM1_ViewportFloorOrnamentGeometryCallback geometry =
            zone_index >= 1500 && zone_index <= 1532
                ? state->floor_ornament_geometry_callback
                : state->floor_pit_geometry_callback;
        void *geometry_user_data =
            zone_index >= 1500 && zone_index <= 1532
                ? state->floor_ornament_geometry_user_data
                : state->floor_pit_geometry_user_data;
        if (!geometry || !geometry(
                geometry_user_data, graphic_index,
                zone_index, width, height,
                &destination_x, &destination_y) ||
            width <= 0 || height <= 0 || width > 224 || height > 136 ||
            destination_x >= 224 || destination_y >= 136 ||
            destination_x + width <= 0 || destination_y + height <= 0) {
            return 0;
        }
        for (int y = 0; y < height; ++y) {
            int viewport_y = destination_y + y;
            if (viewport_y < 0 || viewport_y >= 136) continue;
            const uint8_t *src = pixels + y * width;
            for (int x = 0; x < width; ++x) {
                int source_x = flipped ? width - 1 - x : x;
                int viewport_x = destination_x + x;
                uint8_t pixel;
                if (viewport_x < 0 || viewport_x >= 224) continue;
                pixel = src[source_x];
                if (pixel != COLOR_TRANSPARENT) {
                    state->viewport_pixels[
                        viewport_y * state->viewport_stride + viewport_x] = pixel;
                }
            }
        }
        return 1;
    }
    if (width < frame->byte_width || height < frame->height) return 0;

    /* ReDMCSB DUNVIEW.C F0676/F0677 use F0104 for D3L2 and F0105 for
     * D3R2. F0105 reverses source X while retaining the D3-side frame. */
    for (int y = 0; y < frame->height; ++y) {
        const uint8_t *src = pixels + y * width;
        uint8_t *dst = state->viewport_pixels +
                       (frame->top_y + y) * state->viewport_stride + frame->left_x;
        for (int x = 0; x < frame->byte_width; ++x) {
            uint8_t pixel = src[flipped ? frame->byte_width - 1 - x : x];
            if (pixel != COLOR_TRANSPARENT) dst[x] = pixel;
        }
    }
    return 1;
}

static void dm1_viewport_3d_draw_csb_f31_floor_ornament(
    DM1_Viewport3DState *state, DM1_ViewSquareIndex square,
    int slot, int view_index, int flipped)
{
    static const int footprint_increments[11] = {
        0, 0, 0, 1, 0, 2, 3, 2, 4, 5, 4
    };
    int graphic;
    if (!state || slot < 0 || slot >= 18 || view_index < 0 ||
        view_index >= 11) return;
    graphic = state->floor_ornament_indices[slot];
    if (graphic > 0 && state->floor_ornament_geometry_callback) {
        (void)dm1_viewport_3d_draw_native_zone_graphic(
            state, square, graphic, flipped, 1500 + view_index);
    } else if (graphic > 0 &&
               (view_index == 0 || view_index == 1 || view_index == 2 ||
                view_index == 4)) {
        (void)dm1_viewport_3d_draw_floor_ornament(state, square, graphic);
    }
    /* ReDMCSB DUNVIEW.C F0108:3960-4008 recursively draws the six
     * MEDIA720 C15 bitmaps after the ordinary floor ornament.  G0102[15]
     * has no explicit MEDIA720 initializer, so its native F0635 zone uses
     * the zero-initialized coordinate-set index. */
    if ((state->floor_footprint_flags[slot] & 1u) != 0u &&
        state->floor_ornament_geometry_callback) {
        const int center_flip =
            (state->floor_footprint_flags[slot] & 2u) != 0u;
        const int footprint_graphic = 379 + footprint_increments[view_index];
        const int footprint_flip = flipped ||
            ((view_index == 3 || view_index == 6 || view_index == 9) &&
             center_flip);
        (void)dm1_viewport_3d_draw_native_zone_graphic(
            state, square, footprint_graphic, footprint_flip,
            1500 + view_index);
    }
}

static void dm1_viewport_3d_draw_csb_f31_stairs_front(
    DM1_Viewport3DState *state, DM1_ViewSquareIndex square,
    int map_x, int map_y, int up_zone, int flipped)
{
    size_t cell;
    int zone, graphic;
    if (!state || state->media720_stairs_base <= 0 ||
        !state->dungeon_stairs_up_grid || map_x < 0 ||
        map_x >= state->dungeon_width || map_y < 0 ||
        map_y >= state->dungeon_height ||
        dm1_viewport_3d_get_dungeon_element(state, map_x, map_y) !=
            DM1_VP_ELEMENT_STAIRS_FRONT) return;
    cell = (size_t)map_y * (size_t)state->dungeon_width + (size_t)map_x;
    zone = up_zone + (state->dungeon_stairs_up_grid[cell] ? 0 : 13);
    graphic = dm1_viewport_3d_media720_stairs_graphic(state, zone);
    if (graphic > 0)
        (void)dm1_viewport_3d_draw_native_zone_graphic(
            state, square, graphic, flipped, zone);
}

static void dm1_viewport_3d_draw_csb_f31_stairs_side(
    DM1_Viewport3DState *state, DM1_ViewSquareIndex square,
    int map_x, int map_y, int up_zone, int flipped)
{
    size_t cell;
    int zone, graphic;
    if (!state || state->media720_stairs_base <= 0 || map_x < 0 ||
        map_x >= state->dungeon_width || map_y < 0 ||
        map_y >= state->dungeon_height ||
        dm1_viewport_3d_get_dungeon_element(state, map_x, map_y) !=
            DM1_VP_ELEMENT_STAIRS_SIDE) return;
    cell = (size_t)map_y * (size_t)state->dungeon_width + (size_t)map_x;
    if (up_zone == 826 || up_zone == 827) {
        /* F0119/F0120 use one side bitmap regardless of stair direction. */
        zone = up_zone;
    } else {
        if (!state->dungeon_stairs_up_grid) return;
        zone = up_zone + (state->dungeon_stairs_up_grid[cell] ? 0 : 2);
    }
    graphic = dm1_viewport_3d_media720_stairs_graphic(state, zone);
    if (graphic > 0)
        (void)dm1_viewport_3d_draw_native_zone_graphic(
            state, square, graphic, flipped, zone);
}

static int dm1_viewport_3d_draw_floor_pit_zone(
    DM1_Viewport3DState *state, DM1_ViewSquareIndex square,
    int map_x, int map_y, int visible_graphic, int invisible_graphic,
    int flipped, int zone_index)
{
    size_t cell_index;
    int cell, element, invisible;
    if (!state || !state->floor_pit_geometry_callback || map_x < 0 ||
        map_x >= state->dungeon_width || map_y < 0 ||
        map_y >= state->dungeon_height || visible_graphic <= 0) return 0;
    cell_index = (size_t)map_y * (size_t)state->dungeon_width + (size_t)map_x;
    cell = dm1_viewport_3d_get_dungeon_element(state, map_x, map_y);
    element = state->dungeon_aspect_grid ? cell
                                         : dm1_viewport_3d_classify_grid_cell(cell);
    if (element != DM1_VP_ELEMENT_PIT) return 0;
    invisible = state->dungeon_pit_invisible_grid &&
                state->dungeon_pit_invisible_grid[cell_index];
    if (invisible && invisible_graphic <= 0) return 0;
    return dm1_viewport_3d_draw_native_zone_graphic(
        state, square, invisible ? invisible_graphic : visible_graphic,
        flipped, zone_index);
}

/* ReDMCSB: DUNVIEW.C F0116:6387-6494 and F0117:6500-6634.  These are the
 * ordinary depth-three side lanes, distinct from the MEDIA720-only D3L2/D3R2
 * helpers below.  F0115 material emission remains at the host integration
 * boundary; this DM1 route owns the source-selected structural pixels and
 * their ordering around that boundary. */
static void dm1_viewport_3d_draw_d3_side_square(
    DM1_Viewport3DState *state,
    DM1_ViewSquareIndex square,
    int map_x,
    int map_y)
{
    const DM1_WallFrame *frame;
    const uint8_t *wall_base = g_dm1_wall_frame_bitmaps;
    int cell;
    int element;
    int right;
    size_t map_cell;

    if (!state ||
        (square != DM1_VIEW_SQUARE_D3L && square != DM1_VIEW_SQUARE_D3R)) {
        return;
    }
    frame = wall_frame_for_state(state, square);
    if (!frame) return;
    cell = dm1_viewport_3d_get_dungeon_element(state, map_x, map_y);
    element = state->dungeon_aspect_grid ? cell
                                         : dm1_viewport_3d_classify_grid_cell(cell);
    right = square == DM1_VIEW_SQUARE_D3R;
    map_cell = (size_t)map_y * (size_t)state->dungeon_width + (size_t)map_x;

    if (element == DM1_VP_ELEMENT_WALL) {
        /* F0116/F0117:6417-6427,6553-6564 select the opposite
         * G2107 bitmap before mirroring when G0076 is set. */
        const int swap = state->csb_native_wall_front_ornaments &&
                         state->parity_flip;
        if ((!state->native_floor_ceiling_parity && !state->fmtowns_background_parity) ||
            !dm1_viewport_3d_draw_native_zone_graphic(
                state, square, right ? 105 : 106, 0, right ? 706 : 705)) {
            dm1_viewport_3d_draw_selected_wall(state, wall_base,
                (right != swap) ? DM1_WALL_D3R : DM1_WALL_D3L,
                frame, state->parity_flip);
        }
        dm1_viewport_3d_draw_wall_ornament_f0107(state,
            right ? DM1_V1_VIEW_WALL_D3R_LEFT_PC34
                  : DM1_V1_VIEW_WALL_D3L_RIGHT_PC34,
            map_x, map_y);
        /* F0116:6431-6435 / F0117:6561-6565 draw the front
         * face after the side face. */
        if (state->csb_native_wall_front_ornaments)
            dm1_viewport_3d_draw_wall_ornament_f0107(state,
                right ? DM1_V1_VIEW_WALL_D3R_FRONT_PC34
                      : DM1_V1_VIEW_WALL_D3L_FRONT_PC34,
                map_x, map_y);
        return;
    }

    if (element == DM1_VP_ELEMENT_PIT) {
        (void)dm1_viewport_3d_draw_floor_pit_zone(
            state, square, map_x, map_y, 50, 0, right,
            right ? 854 : 852);
    } else if (element == DM1_VP_ELEMENT_STAIRS_FRONT) {
        /* F0116/F0117:6383-6407,6500-6528 use C802/C804
         * (C815/C817 down), with the D3L source flipped for D3R. */
        if (state->media720_stairs_base > 0) {
            dm1_viewport_3d_draw_csb_f31_stairs_front(
                state, square, map_x, map_y, right ? 804 : 802, right);
        } else {
            int graphic = state->stairs_indices[(state->dungeon_stairs_up_grid &&
                                        state->dungeon_stairs_up_grid[map_cell]) ? 0 : 7];
            (void)dm1_viewport_3d_draw_native_zone_graphic(
                state, square, graphic, right, -1);
        }
    }

    /* F0116/F0117 deliberately fall through from front stairs and pits to
     * F0108 then F0115.  The source-zone plan preserves BUG0_64: a floor
     * ornament is still drawn over a visible pit. */
    if (element == DM1_VP_ELEMENT_CORRIDOR || element == DM1_VP_ELEMENT_PIT ||
        element == DM1_VP_ELEMENT_TELEPORTER ||
        element == DM1_VP_ELEMENT_STAIRS_FRONT ||
        element == DM1_VP_ELEMENT_STAIRS_SIDE ||
        element == DM1_VP_ELEMENT_DOOR_SIDE ||
        element == DM1_VP_ELEMENT_DOOR_FRONT) {
        int ornament_slot = right ? 4 : 2;
        dm1_viewport_3d_draw_csb_f31_floor_ornament(
            state, square, ornament_slot, ornament_slot, right);
    }

    if (element == DM1_VP_ELEMENT_DOOR_FRONT) {
        /* ReDMCSB F0116:6446-6454 and F0117:6582-6590 place these frames
         * between F0115's rear and front thing passes. */
        if (state->fmtowns_background_parity || state->native_floor_ceiling_parity) {
            /* MEDIA720 F0116/F0117 use C718/C719 or C720/C721 with
             * M658. C721 is right-anchored and one pixel above C720.
             * A33 C696 and M658 give the same 16x43 frame geometry. */
            const int left[4] = {
                right ? 147 : 16, right ? 162 : 31, 27, 69
            };
            const int right_frame[4] = {
                right ? 192 : 73, right ? 207 : 88,
                right ? 26 : 27, right ? 68 : 69
            };
            if (dm1_viewport_3d_draw_source_door_frame(state, 90, left, 0) &&
                dm1_viewport_3d_draw_source_door_frame(
                    state, 90, right_frame, 1)) {
                dm1_viewport_3d_notify_door_front_transaction(
                    state, map_x, map_y, right ? DM1_VIEW_DOOR_BUTTON_D3R
                                             : DM1_VIEW_DOOR_TRANSACTION_D3L);
            }
            return;
        }
        /* M658/G2120 is the source frame for both sides.  G0164 consumes
         * it natively at D3L; G0165 mirrors it at D3R.  G2121/G2122 are
         * F0753 aliases of G2120 (STARTUP2.C:646-648), so one decoded
         * source record is sufficient.  The legacy contiguous wall-frame
         * atlas is not populated by a verified CSB session: fail closed
         * rather than using NULL-atlas pointer arithmetic or substituting
         * a host/diagnostic frame.  ReDMCSB DUNVIEW.C:595-596,6453,6590. */
        if (dm1_viewport_3d_draw_source_door_frame(
                state, 90, right ? dm1_v1_g0165_table_pc34()
                                : dm1_v1_g0164_table_pc34(), right)) {
            dm1_viewport_3d_notify_door_front_transaction(
                state, map_x, map_y, right ? DM1_VIEW_DOOR_BUTTON_D3R
                                         : DM1_VIEW_DOOR_TRANSACTION_D3L);
            return;
        }
        if (state->source_graphics_required || !wall_base) return;
        if (right) {
            dm1_viewport_3d_draw_door_frame_flipped(state,
                                                     wall_base + 20 * DM1_VIEWPORT_BYTE_WIDTH,
                                                     frame);
        } else {
            dm1_viewport_3d_draw_wall(state,
                                      wall_base + 20 * DM1_VIEWPORT_BYTE_WIDTH,
                                      frame);
            dm1_viewport_3d_draw_door_frame_flipped(state,
                                                     wall_base + 20 * DM1_VIEWPORT_BYTE_WIDTH,
                                                     frame);
        }
        if (right) {
            dm1_viewport_3d_notify_door_front_transaction(
                state, map_x, map_y, DM1_VIEW_DOOR_BUTTON_D3R);
        }
    }
    if (element == DM1_VP_ELEMENT_TELEPORTER) {
        dm1_viewport_3d_draw_field(state, 3, right ? 1 : -1, 0x1c);
    }
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_draw_center_wall_element
 *
 * Element routing for center squares D3C/D2C/D1C.
 * Returns:
 *   1 = WALL drawn (wall bitmap + F0107 ornament); skip door frame
 *   2 = open cell (corridor/pit/stairs/teleporter); skip door frame
 *   0 = DOOR_FRONT element; caller should draw door frame
 *
 * Source: DUNVIEW.C:6707-6714 (D3C), 7299-7306 (D2C), 7833-7840 (D1C)
 * ──────────────────────────────────────────────────────────────────────── */
/* F0765 draws the F31 center wall at its C696 origin without transparency.
 * F0128 selects the flipped cache on odd parity. */
static int dm1_viewport_3d_draw_csb_center_wall(
    DM1_Viewport3DState *state, DM1_WallSetIndex wall, int zone)
{
    const uint8_t *pixels = NULL;
    int width = 0, height = 0, dx = 0, dy = 0;
    int graphic = dm1_v1_graphic_wallset0_index_pc34((int)wall);
    if (!state->csb_native_wall_front_ornaments || !state->source_graphics_required ||
        !state->floor_pit_geometry_callback || !state->graphic_provider_callback ||
        !state->viewport_pixels || state->viewport_stride < 224 ||
        !state->graphic_provider_callback(state->graphic_provider_user_data,
            graphic, &pixels, &width, &height) || !pixels ||
        width <= 0 || height <= 0 || width > 224 || height > 136 ||
        !state->floor_pit_geometry_callback(state->floor_pit_geometry_user_data,
            graphic, zone, width, height, &dx, &dy) ||
        dx < -width || dx >= 224 || dy < -height || dy >= 136) return 0;
    for (int y = 0; y < height; ++y) {
        int vy = dy + y;
        if (vy < 0 || vy >= 136) continue;
        for (int x = 0; x < width; ++x) {
            int vx = dx + x;
            if (vx >= 0 && vx < 224)
                state->viewport_pixels[vy * state->viewport_stride + vx] =
                    pixels[y * width +
                        (((state->fmtowns_background_parity ||
                            state->native_floor_ceiling_parity) &&
                           state->parity_flip) ? width - 1 - x : x)];
        }
    }
    return 1;
}

static int dm1_viewport_3d_draw_center_wall_element(
    DM1_Viewport3DState *state,
    DM1_ViewSquareIndex square,
    int map_x, int map_y)
{
    const uint8_t *bm_base = g_dm1_wall_frame_bitmaps;
    int cell, element;
    DM1_WallSetIndex native_wall;
    const DM1_WallFrame *fr;
    int vwi;

    if (!state) return 0;
    if (square != DM1_VIEW_SQUARE_D3C &&
        square != DM1_VIEW_SQUARE_D2C &&
        square != DM1_VIEW_SQUARE_D1C) {
        return 0;
    }

    cell = dm1_viewport_3d_get_dungeon_element(state, map_x, map_y);
    element = state->dungeon_aspect_grid ? cell
                                         : dm1_viewport_3d_classify_grid_cell(cell);

    if (element != DM1_VP_ELEMENT_WALL) {
        if (element == DM1_VP_ELEMENT_DOOR_FRONT ||
            element == DM1_VP_ELEMENT_DOOR ||
            element == DM1_VP_ELEMENT_DOOR_SIDE) {
            return 0;
        }
        return 2;
    }

    if (square == DM1_VIEW_SQUARE_D3C) {
        native_wall = DM1_WALL_D3C;
        vwi = DM1_V1_VIEW_WALL_D3C_FRONT_PC34;
    } else if (square == DM1_VIEW_SQUARE_D2C) {
        native_wall = DM1_WALL_D2C;
        vwi = DM1_V1_VIEW_WALL_D2C_FRONT_PC34;
    } else {
        native_wall = DM1_WALL_D1C;
        vwi = DM1_V1_VIEW_WALL_D1C_FRONT_PC34;
    }

    fr = wall_frame_for_state(state, square);
    if (!fr) return 1;

    if (!dm1_viewport_3d_draw_csb_center_wall(state, native_wall,
            square == DM1_VIEW_SQUARE_D3C ? 704 :
            square == DM1_VIEW_SQUARE_D2C ? 709 : 712)) {
        dm1_viewport_3d_draw_selected_wall(
            state, bm_base, native_wall, fr, state->parity_flip);
    }

    dm1_viewport_3d_draw_wall_ornament_f0107(state, vwi, map_x, map_y);
    return 1;
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_draw_side_wall_element
 *
 * Element routing for side squares D2L/D2R/D1L/D1R.
 * Returns:
 *   1 = WALL drawn (wall bitmap + F0107 ornament); skip door frame
 *   2 = open cell (corridor/pit/stairs/teleporter); skip door frame
 *   0 = DOOR_FRONT element; caller should draw door frame
 *
 * Source: DUNVIEW.C:6954-6964 (D2L), 7105-7115 (D2R),
 *         7445-7455 (D1L), 7613-7623 (D1R)
 * ──────────────────────────────────────────────────────────────────────── */
static int dm1_viewport_3d_draw_side_wall_element(
    DM1_Viewport3DState *state,
    DM1_ViewSquareIndex square,
    int map_x, int map_y)
{
    const uint8_t *bm_base = g_dm1_wall_frame_bitmaps;
    int cell, element;
    DM1_WallSetIndex native_wall, parity_wall;
    const DM1_WallFrame *fr;
    int vwi;

    if (!state) return 0;

    cell = dm1_viewport_3d_get_dungeon_element(state, map_x, map_y);
    element = state->dungeon_aspect_grid ? cell
                                         : dm1_viewport_3d_classify_grid_cell(cell);
    if (element != DM1_VP_ELEMENT_WALL) {
        if (element == DM1_VP_ELEMENT_DOOR_FRONT ||
            element == DM1_VP_ELEMENT_DOOR ||
            element == DM1_VP_ELEMENT_DOOR_SIDE) {
            return 0;
        }
        return 2;
    }

    switch (square) {
    case DM1_VIEW_SQUARE_D2L:
        native_wall = DM1_WALL_D2L; parity_wall = DM1_WALL_D2R;
        vwi = DM1_V1_VIEW_WALL_D2L_FRONT_PC34; break;
    case DM1_VIEW_SQUARE_D2R:
        native_wall = DM1_WALL_D2R; parity_wall = DM1_WALL_D2L;
        vwi = DM1_V1_VIEW_WALL_D2R_FRONT_PC34; break;
    case DM1_VIEW_SQUARE_D1L:
        native_wall = DM1_WALL_D1L; parity_wall = DM1_WALL_D1R;
        vwi = DM1_V1_VIEW_WALL_D1L_RIGHT_PC34; break;
    case DM1_VIEW_SQUARE_D1R:
        native_wall = DM1_WALL_D1R; parity_wall = DM1_WALL_D1L;
        vwi = DM1_V1_VIEW_WALL_D1R_LEFT_PC34; break;
    default: return 0;
    }

    fr = wall_frame_for_state(state, square);
    if (!fr) return 1;

    {
        /* F31 F0119/F0120/F0122/F0123 use F0104 with the native
         * bitmap and C710/C711/C713/C714. The flipped bitmap branch
         * belongs to MEDIA463, which excludes F31. */
        int zone = square == DM1_VIEW_SQUARE_D2L ? 710 :
                   square == DM1_VIEW_SQUARE_D2R ? 711 :
                   square == DM1_VIEW_SQUARE_D1L ? 713 : 714;
        int graphic = dm1_v1_graphic_wallset0_index_pc34((int)native_wall);
        if (!state->csb_native_wall_front_ornaments ||
            !dm1_viewport_3d_draw_native_zone_graphic(state, square, graphic, 0, zone)) {
            bool flip_h = state->parity_flip;
            DM1_WallSetIndex wall_idx = flip_h ? parity_wall : native_wall;
            dm1_viewport_3d_draw_selected_wall(state, bm_base, wall_idx, fr, flip_h);
        }
    }

    /* F0119/F0120 draw the inward side face before the front face.
     * The front face is already selected by vwi for D2L/D2R. */
    if (state->csb_native_wall_front_ornaments &&
        (square == DM1_VIEW_SQUARE_D2L || square == DM1_VIEW_SQUARE_D2R))
        dm1_viewport_3d_draw_wall_ornament_f0107(state,
            square == DM1_VIEW_SQUARE_D2L ? DM1_V1_VIEW_WALL_D2L_RIGHT_PC34
                                         : DM1_V1_VIEW_WALL_D2R_LEFT_PC34,
            map_x, map_y);
    dm1_viewport_3d_draw_wall_ornament_f0107(state, vwi, map_x, map_y);
    return 1;
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_draw_csb_back_wall
 *
 * Draw a CSB back-wall square (D3L2 or D3R2) with full element routing.
 *
 * This implements ReDMCSB F0676_DrawD3L2 (line 6226) and F0677_DrawD3R2
 * (line 6293).  These functions are CSB-specific: they render the back
 * wall of a corridor when viewed from a perpendicular direction.
 *
     * Element routing:
     *   WALL        → draw wall bitmap (parity-aware) + wall ornament → return
     *   TELEPORTER  → draw field effect at wall zone → return
     *   STAIRS_FRONT→ draw stairs up/down bitmap → return
     *   PIT         → draw pit bitmap (if not visible) → fall through
     *   CORRIDOR    → draw floor ornament + F0115 receipt → return
     *   DOOR_SIDE   → draw floor ornament + F0115 receipt → return
     *   STAIRS_SIDE → draw floor ornament + F0115 receipt → return
     *   DOOR_FRONT  → floor ornament + F0115 pass1 receipt + door panel receipt +
     *                  F0115 pass2 receipt → return
 *
 * Source: ReDMCSB DUNVIEW.C F0676 (line 6226) · F0677 (line 6293)
 * ──────────────────────────────────────────────────────────────────────── */

/* F0107 wall ornament overlay.  Resolves the ornament ordinal for (map_x,map_y)
 * via the host callback, then uses the F0107 resolver to get the render plan
 * and blits the ornament bitmap via the graphic provider.
 * Source: DUNVIEW.C:3502-3938 F0107_IsDrawnWallOrnamentAnAlcove_CPSF */
static void dm1_viewport_3d_draw_wall_ornament_f0107(
    DM1_Viewport3DState *state,
    int view_wall_index,
    int map_x, int map_y)
{
    int ordinal;
    int inscription_line_count = 0;
    int plan_view_wall_index;
    DM1_V1_WallOrnamentOrdinalInputPc34 input;
    DM1_V1_WallOrnamentOrdinalResultPc34 result;
    int coord_set;
    DM1_WallOrnamentRenderPlanPc34 plan;
    DM1_WallOrnamentHostMaterialReceiptPc34 material;
    int has_plan;

    if (!state || !state->graphic_provider_callback ||
        (!state->wall_aspect_callback &&
         !state->wall_ornament_ordinal_callback)) {
        return;
    }

    ordinal = state->wall_aspect_callback
        ? state->wall_aspect_callback(state->wall_aspect_user_data,
                                      map_x, map_y, view_wall_index,
                                      &inscription_line_count)
        : -1;
    if (view_wall_index == DM1_V1_VIEW_WALL_D1C_FRONT_PC34 &&
        inscription_line_count > 0 && state->front_inscription_callback) {
        state->front_inscription_callback(state->front_inscription_user_data,
            state->viewport_pixels, state->viewport_stride,
            DM1_VIEWPORT_WIDTH, DM1_VIEWPORT_HEIGHT);
    }
    /* An aspect callback owns the face, including readable text (-1) and
     * an empty face (0). The legacy square-wide provider must not override it. */
    if (!state->wall_aspect_callback && state->wall_ornament_ordinal_callback) {
        ordinal = state->wall_ornament_ordinal_callback(
            state->wall_ornament_ordinal_user_data, map_x, map_y);
        inscription_line_count = 0;
    }
    if (ordinal <= 0) return;

    coord_set = dm1_v1_wall_ornament_coord_set_index_pc34(ordinal - 1);

    memset(&input, 0, sizeof(input));
    input.wall_ornament_ordinal = ordinal;
    input.view_wall_index = view_wall_index;
    input.coordinate_set = coord_set;
    input.native_bitmap_index = -1;
    input.is_alcove = state->wall_aspect_callback
        ? viewport_wall_aspect_is_alcove(ordinal - 1)
        : dm1_v1_wall_ornament_is_alcove_local_ordinal_pc34(ordinal) != 0;

    if (!dm1_v1_viewport_wall_ornament_resolve_f0107_pc34(&input, &result)) {
        return;
    }
    if (!result.draws_ornament) return;

    /* The shared viewport's public F0107 enum includes CSB's two C00/C01
     * outer-wall rows before the ordinary G0205 rows.  The legacy material
     * planner stores those outer rows after its 13 G0205 rows. */
    plan_view_wall_index = view_wall_index <= 1
        ? view_wall_index + 13
        : view_wall_index - 2;

    {
        int max_height = 136;
        if (inscription_line_count > 0 && inscription_line_count < 4 &&
            view_wall_index >= 0 && view_wall_index < 15) {
            static const unsigned char increment[15] = {
                0, 0, 0, 0, 1, 1, 1, 2, 2, 3, 3, 3, 4, 4, 4
            };
            max_height = dm1_v1_g0204_get_pc34(
                increment[view_wall_index] * 3 +
                inscription_line_count - 1);
            if (max_height <= 0) return;
        }
    if (state->wall_ornament_geometry_callback) {
        /* Native F31/A31 layouts include coordinate set 8. The PC G0205
         * planner cannot represent it, so defer geometry to the owner. */
        has_plan = dm1_v1_wall_ornament_native_material_pc34(
            result.wall_ornament_index, plan_view_wall_index, &material);
        if (has_plan) plan = material.plan;
    } else {
        has_plan = dm1_v1_wall_ornament_render_plan_pc34(
            result.wall_ornament_index, plan_view_wall_index,
            max_height, &plan);
    }
    if (has_plan && plan.graphicIndex >= 0) {
        /* MEDIA720 F0107 (DUNVIEW.C:3608-3610, 3718-3759):
         * only D1C increments the native bitmap index. D1L/R retain
         * the side bitmap, with a horizontal flip for D1R. The PC34
         * material planner uses its different D1 side convention. */
        if ((state->wall_ornament_redmcsb_sampling ||
             (state->native_floor_ceiling_parity &&
              state->wall_ornament_geometry_callback)) &&
            (view_wall_index == DM1_V1_VIEW_WALL_D1L_RIGHT_PC34 ||
             view_wall_index == DM1_V1_VIEW_WALL_D1R_LEFT_PC34))
            --plan.graphicIndex;
        if (state->wall_ornament_palette_callback) {
            unsigned char palette_map[16];
            if (state->wall_ornament_palette_callback(
                    state->wall_ornament_palette_user_data,
                    view_wall_index, palette_map)) {
                memcpy(plan.paletteMap, palette_map, sizeof(plan.paletteMap));
                plan.paletteMapValid = 1;
            }
        }
        const uint8_t *pixels = NULL;
        int gfx_w = 0, gfx_h = 0;
        if (state->graphic_provider_callback(
                state->graphic_provider_user_data,
                plan.graphicIndex, &pixels, &gfx_w, &gfx_h) && pixels) {
            if (state->wall_ornament_geometry_callback) {
                int source_x = 0, source_y = 0;
                int scale_x32 = 0, scale_y32 = 0;
                int scaled_width, scaled_height;
                int native_x, native_y;
                int64_t scaled_width_64, scaled_height_64;
                if (!state->wall_ornament_geometry_callback(
                        state->wall_ornament_geometry_user_data,
                        coord_set, view_wall_index, gfx_w, gfx_h,
                        max_height,
                        &source_x, &source_y, &scale_x32, &scale_y32,
                        &native_x, &native_y) ||
                    source_x < 0 || source_y < 0 || source_x >= gfx_w ||
                    source_y >= gfx_h || scale_x32 <= 0 || scale_x32 > 1024 ||
                    scale_y32 <= 0 || scale_y32 > 1024) return;
                scaled_width_64 =
                    (((int64_t)(gfx_w - source_x) * scale_x32) +
                     (scale_x32 >> 1)) >> 5;
                scaled_height_64 =
                    (((int64_t)(gfx_h - source_y) * scale_y32) +
                     (scale_y32 >> 1)) >> 5;
                if (scaled_width_64 <= 0 || scaled_width_64 > 32768 ||
                    scaled_height_64 <= 0 || scaled_height_64 > 32768) return;
                scaled_width = (int)scaled_width_64;
                scaled_height = (int)scaled_height_64;
                if (max_height > 0 && max_height < scaled_height)
                    scaled_height = max_height;
                plan.dstX = native_x;
                plan.dstY = native_y;
                plan.srcX = source_x;
                plan.srcY = source_y;
                plan.sourceScaleX32 = scale_x32;
                plan.sourceScaleY32 = scale_y32;
                plan.width = scaled_width;
                plan.height = scaled_height;
            }
            if (plan.width <= 0 || plan.height <= 0 || plan.srcX < 0 ||
                plan.srcY < 0 || plan.srcX >= gfx_w || plan.srcY >= gfx_h ||
                state->viewport_stride < DM1_VIEWPORT_WIDTH) return;
            (void)(state->wall_ornament_amiga_sampling
                ? dm1_v1_viewport_3d_blit_wall_ornament_amiga
                : state->wall_ornament_redmcsb_sampling
                ? dm1_v1_viewport_3d_blit_wall_ornament_redmcsb_pc34
                : dm1_v1_viewport_3d_blit_wall_ornament_pc34)(
                state->viewport_pixels, DM1_VIEWPORT_WIDTH,
                DM1_VIEWPORT_HEIGHT, state->viewport_stride,
                plan.dstX, plan.dstY, plan.width, plan.height,
                pixels, gfx_w, gfx_h, gfx_w, plan.srcX, plan.srcY,
                plan.sourceScaleX32, plan.sourceScaleY32,
                plan.transparentColor, plan.flipHorizontal,
                plan.paletteMapValid ? plan.paletteMap : NULL);
        }
    }
    }
    /* F0107 overlays C026 after the ornament, only on the D1C front.
     * Readable inscriptions return through T0107031 before this step. */
    if (view_wall_index == DM1_V1_VIEW_WALL_D1C_FRONT_PC34 &&
        state->front_wall_portrait_callback)
        state->front_wall_portrait_callback(state->front_wall_portrait_user_data,
            state->viewport_pixels, state->viewport_stride,
            DM1_VIEWPORT_WIDTH, DM1_VIEWPORT_HEIGHT);
    /* F0107 returns true to the front-wall caller, which immediately
     * invokes F0115 with the zero cell order. Side walls never do so. */
    if (input.is_alcove && state->alcove_objects_callback &&
        (view_wall_index == 4 || view_wall_index == 5 ||
         view_wall_index == 6 || view_wall_index == 9 ||
         view_wall_index == 10 || view_wall_index == 11 ||
         view_wall_index == 14)) {
        state->alcove_objects_callback(state->alcove_objects_user_data,
            view_wall_index, map_x, map_y, state->viewport_pixels,
            state->viewport_stride);
    }
}

void dm1_viewport_3d_draw_csb_back_wall(DM1_Viewport3DState *state,
                                         DM1_ViewSquareIndex square,
                                         int direction,
                                         int map_x, int map_y)
{
    if (!state) return;

    int cell = dm1_viewport_3d_get_dungeon_element(state, map_x, map_y);
    int element = state->dungeon_aspect_grid ? cell
                                             : dm1_viewport_3d_classify_grid_cell(cell);
    state->last_d3_back_wall_receipt =
        dm1_viewport_3d_build_d3_back_wall_runtime_asset_receipt(state, square, element);

    const uint8_t *bm_base = g_dm1_wall_frame_bitmaps;

    /* D3L2 uses D3L2 frame; D3R2 uses D3R2 frame */
    const DM1_WallFrame *fr = NULL;
    int wall_zone = 0;
    int rel_forward = 3;
    int rel_side = 0;
    DM1_WallSetIndex native_wall = DM1_WALL_D3L2;
    DM1_WallSetIndex parity_wall = DM1_WALL_D3R2;

    if (square == DM1_VIEW_SQUARE_D3L2) {
        fr = wall_frame_for_state(state, DM1_VIEW_SQUARE_D3L2);
        wall_zone = DM1_PC34_ZONE_WALL_D3L2; /* 702 */
        rel_side = -2;
        native_wall = DM1_WALL_D3L2;
        parity_wall = DM1_WALL_D3R2;
    } else if (square == DM1_VIEW_SQUARE_D3R2) {
        fr = wall_frame_for_state(state, DM1_VIEW_SQUARE_D3R2);
        wall_zone = DM1_PC34_ZONE_WALL_D3R2; /* 703 */
        rel_side = 2;
        native_wall = DM1_WALL_D3R2;
        parity_wall = DM1_WALL_D3L2;
    } else {
        return; /* Not a back-wall square */
    }

    /* ── WALL case: draw wall bitmap + wall ornament, then return ──
     * ReDMCSB F0676 lines 6240-6264 / F0677 lines 6304-6331.
     * Uses G2107_WallSet[parity ? parity_wall : native_wall] bitmap.
     * Then calls F0107_DUNGEONVIEW_IsDrawnWallOrnamentAnAlcove_CPSF
     * for the appropriate wall ornament position. */
    if (element == DM1_VP_ELEMENT_WALL) { /* C00_ELEMENT_WALL */
        int zone = square == DM1_VIEW_SQUARE_D3L2 ? 702 : 703;
        int graphic = dm1_v1_graphic_wallset0_index_pc34((int)native_wall);
        if (!state->csb_native_wall_front_ornaments ||
            !dm1_viewport_3d_draw_native_zone_graphic(state, square, graphic, 0, zone)) {
            bool flip_h = state->parity_flip;
            DM1_WallSetIndex wall_idx = flip_h ? parity_wall : native_wall;
            dm1_viewport_3d_draw_selected_wall(state, bm_base, wall_idx, fr, flip_h);
        }

        /* F0107 wall ornament overlay.
         * Source: DUNVIEW.C:6263-6264 (D3L2) · DUNVIEW.C:6330-6331 (D3R2) */
        {
            int vwi = (square == DM1_VIEW_SQUARE_D3L2)
                ? DM1_V1_VIEW_WALL_D3L2_RIGHT_PC34
                : DM1_V1_VIEW_WALL_D3R2_LEFT_PC34;
            (void)wall_zone;
            dm1_viewport_3d_draw_wall_ornament_f0107(state, vwi, map_x, map_y);
        }
        return;
    }

    /* F0676/F0677 route teleporters through F0108/F0115 before F0113.
     * In particular, F0172 can set the footprint bit on a teleporter. */

    /* ── STAIRS_FRONT case: draw source-selected stairs bitmap, then common tail ──
     * ReDMCSB F0676 lines 6237-6251 / F0677 lines 6304-6319.
     * M555_STAIRS_UP in aspect[2] (M555) determines up vs down.
     * Uses zone C800/C801 (up) or C813/C814 (down) for the stairs bitmap.
     *
     * Stairs bitmap indices (relative to GRAPHICS.DAT base):
     *   M714_NEGGRAPHIC_STAIRS_UP_D3L2   — stairs up, D3L2, index 0
     *   M715_NEGGRAPHIC_STAIRS_UP_D3R2   — stairs up, D3R2, index 1
     *   M716_NEGGRAPHIC_STAIRS_DOWN_D3L2 — stairs down, D3L2, index 2
     *   M717_NEGGRAPHIC_STAIRS_DOWN_D3R2 — stairs down, D3R2, index 3
     *
     * Both side lanes use the D3L source index: C00 for up and C07 for down.
     * Source: DUNVIEW.C:6237-6251 (F0676) · DUNVIEW.C:6304-6319 (F0677) */
    if (element == DM1_VP_ELEMENT_STAIRS_FRONT) {
        size_t cell = (size_t)map_y * (size_t)state->dungeon_width + (size_t)map_x;
        int stairs_up = state->dungeon_stairs_up_grid && state->dungeon_stairs_up_grid[cell];
        int graphic_index = state->media720_stairs_base > 0
            ? state->media720_stairs_base + (stairs_up ? 0 : 7)
            : state->stairs_indices[stairs_up ? 0 : 7];
        int flipped = square == DM1_VIEW_SQUARE_D3R2;
        state->last_d3_back_wall_receipt.stairs_front_drawn = true;
        state->last_d3_back_wall_receipt.stairs_front_up = stairs_up != 0;
        state->last_d3_back_wall_receipt.stairs_front_flipped = flipped != 0;
        state->last_d3_back_wall_receipt.stairs_front_graphic_index = (int16_t)graphic_index;
        state->last_d3_back_wall_receipt.stairs_front_zone_index = (int16_t)(
            stairs_up ? (flipped ? DM1_PC34_ZONE_STAIRS_UP_FRONT_D3R2 : DM1_PC34_ZONE_STAIRS_UP_FRONT_D3L2)
                      : (flipped ? DM1_PC34_ZONE_STAIRS_DOWN_FRONT_D3R2 : DM1_PC34_ZONE_STAIRS_DOWN_FRONT_D3L2));
        state->last_d3_back_wall_receipt.stairs_front_graphics_dat_bound =
                dm1_viewport_3d_draw_native_zone_graphic(
                    state, square, graphic_index, flipped,
                    (int)state->last_d3_back_wall_receipt.stairs_front_zone_index) != 0;
    }

    /* ── PIT case: draw pit bitmap if not visible, then fall through ──
     * ReDMCSB F0676 line 6276 / F0677 line 6342.
     * M554_PIT_OR_TELEPORTER_VISIBLE in aspect[4] (M554) determines if
     * the pit is invisible (masked).  If visible, no pit bitmap is drawn.
     * If invisible (M554==1), the pit graphic is NOT drawn.
     *
     * The F0172 M554 input is supplied by dungeon_pit_invisible_grid; C049
     * is blitted through C850/C851 only when that input is clear.
     * Source: DUNVIEW.C:6275-6278 (F0676) · DUNVIEW.C:6342-6345 (F0677) */
    if (element == DM1_VP_ELEMENT_PIT) { /* C02_ELEMENT_PIT */
        size_t cell = (size_t)map_y * (size_t)state->dungeon_width + (size_t)map_x;
        int invisible = state->dungeon_pit_invisible_grid && state->dungeon_pit_invisible_grid[cell];
        int flipped = square == DM1_VIEW_SQUARE_D3R2;
        state->last_d3_back_wall_receipt.pit_invisible = invisible != 0;
        state->last_d3_back_wall_receipt.pit_flipped = flipped != 0;
        state->last_d3_back_wall_receipt.pit_graphic_index = 49;
        state->last_d3_back_wall_receipt.pit_zone_index = (int16_t)(
            flipped ? DM1_PC34_ZONE_FLOORPIT_D3R2 : DM1_PC34_ZONE_FLOORPIT_D3L2);
        if (!invisible) {
            state->last_d3_back_wall_receipt.pit_drawn = true;
            state->last_d3_back_wall_receipt.pit_graphics_dat_bound =
                dm1_viewport_3d_draw_native_zone_graphic(
                    state, square, 49, flipped,
                    state->last_d3_back_wall_receipt.pit_zone_index) != 0;
        }
        /* ReDMCSB DUNVIEW.C F0676:6275-6278 / F0677:6342-6345 falls through
         * to the F0108/F0115 tail, including the original BUG0_64 order. */
    }

    /* ── CORRIDOR / TELEPORTER: draw floor ornament + F0115 + field ──
     * ReDMCSB F0676 lines 6282-6289 / F0677 lines 6349-6356.
     * T0676016 / T0676018 common path:
     *   1. F0108_DUNGEONVIEW_DrawFloorOrnament (floor ornament)
     *   2. F0115_DUNGEONVIEW_DrawObjectsCreaturesProjectilesExplosions_CPSEF
     *      (things: creatures, items, projectiles, explosions)
     *   3. F0113_DUNGEONVIEW_DrawField (teleporter field, if TELEPORTER)
     *
     * DOOR_SIDE (16) and STAIRS_SIDE (18) also route here.
     * DOOR_FRONT (17) additionally calls F0111 before the second F0115.
     *
     * Firestaff records the F0115 cell-order receipt here; item/creature/
     * projectile bitmap emission remains with the shared F0115 runtime layer.
     *
     * Source: DUNVIEW.C:6282-6289 (F0676 corridor/teleporter) ·
     *         DUNVIEW.C:6349-6356 (F0677 corridor/teleporter) */
    {
        /* Floor ornament drawing via F0108.
         * F0108_DUNGEONVIEW_DrawFloorOrnament composites the floor
         * ornament bitmap at the D3L2/D3R2 position.  Draws nothing when
         * floor_ornament_indices[] is zero (no ornament for this square).
         * Source: DUNVIEW.C:6282-6284 (F0676) · DUNVIEW.C:6349-6351 (F0677) */
        dm1_viewport_3d_draw_csb_f31_floor_ornament(
            state, square, square == DM1_VIEW_SQUARE_D3L2 ? 0 : 1,
            square == DM1_VIEW_SQUARE_D3L2 ? 0 : 1,
            square == DM1_VIEW_SQUARE_D3R2);

        /* F0115 creature/item/projectile/explosion pass.
         * ReDMCSB calls F0115 here with 0x3421/0x4312 for open cells, 0x0321/
         * 0x0412 for side-door/stairs-side cells, or the door-front split below.
         * Firestaff handles this in csb_v1_viewport_draw_runtime_thing_overlays
         * after dm1_viewport_3d_draw_frame completes — not inline here.
         * Source: DUNVIEW.C:6286 (F0676) · DUNVIEW.C:6353 (F0677). */

        /* Teleporter field effect — only for TELEPORTER element.
         * Source: DUNVIEW.C:6288-6289 (F0676) · DUNVIEW.C:6355-6356 (F0677) */
        if (element == DM1_VP_ELEMENT_TELEPORTER) { /* TELEPORTER */
            dm1_viewport_3d_draw_field(state, rel_forward, rel_side, 0x1C);
        }
    }

    /* ── DOOR_FRONT case: also calls F0111 between the two F0115 passes ──
     * ReDMCSB F0676 lines 6271-6286 / F0677 lines 6337-6353.
     * DOOR_FRONT (17) path:
     *   1. F0108_DUNGEONVIEW_DrawFloorOrnament
     *   2. F0115 with order 0x0128 (pass1: rear cells)
     *   3. F0111_DUNGEONVIEW_DrawDoor → C3700_ZONE_DOOR_D3L2 / C3710_ZONE_DOOR_D3R2
     *   4. F0115 with order 0x0349 (pass2: front cells)
     *
     * The receipt records both source cell orders and the F0111 door slot
     * even when the concrete door bitmap asset is not available in this bounded
     * helper. Host/runtime code must consume this route instead of treating the
     * square as a generic open corridor.
     * Source: DUNVIEW.C:6272 (F0676) · DUNVIEW.C:6339 (F0677) */
    if (element == DM1_VP_ELEMENT_DOOR_FRONT) {
        int slot = dm1_viewport_3d_d3_back_wall_side_slot(square);
        if (slot >= 0) {
            (void)dm1_viewport_3d_draw_d3_door_front_plan(
                state, square, state->door_front_d3[slot]);
        }
    }
    (void)direction;
    (void)fr;
}

/* ────────────────────────────────────────────────────────────────────────────
 * dm1_viewport_3d_draw_csb_near_wall
 *
 * Draw a CSB near-wall square (D2L2 or D2R2) with element routing.
 *
 * This implements ReDMCSB F0678_DrawD2L2 (line 6837) and F0679_DrawD2R2
 * (line 6868).  Unlike D3L2/D3R2, D2L2/D2R2 are simpler: they only
 * render the wall bitmap (for WALL) or the teleporter field effect
 * (for TELEPORTER).  They do NOT call F0115 (no thing rendering),
 * do NOT render stairs/pits/floor ornaments, and do NOT handle doors.
 *
 * Element routing:
 *   WALL       → draw wall bitmap (parity-aware) → return
 *   TELEPORTER → draw field effect at wall zone → return
 *   all others → no-op
 *
 * Source: ReDMCSB DUNVIEW.C F0678 (line 6837) · F0679 (line 6868)
 * ──────────────────────────────────────────────────────────────────────── */
void dm1_viewport_3d_draw_csb_near_wall(DM1_Viewport3DState *state,
                                          DM1_ViewSquareIndex square,
                                          int direction,
                                          int map_x, int map_y)
{
    (void)direction; /* unused — parity comes from viewport state */
    if (!state) return;

    int cell = dm1_viewport_3d_get_dungeon_element(state, map_x, map_y);
    int element = state->dungeon_aspect_grid ? cell
                                             : dm1_viewport_3d_classify_grid_cell(cell);

    const uint8_t *bm_base = g_dm1_wall_frame_bitmaps;

    /* D2L2 uses D2L2 frame; D2R2 uses D2R2 frame */
    const DM1_WallFrame *fr = NULL;
    int rel_forward = 2;
    int rel_side = 0;
    DM1_WallSetIndex native_wall = DM1_WALL_D2L2;
    DM1_WallSetIndex parity_wall = DM1_WALL_D2R2;

    if (square == DM1_VIEW_SQUARE_D2L2) {
        fr = wall_frame_for_state(state, DM1_VIEW_SQUARE_D2L2);
        rel_side = -2;
        native_wall = DM1_WALL_D2L2;
        parity_wall = DM1_WALL_D2R2;
    } else if (square == DM1_VIEW_SQUARE_D2R2) {
        fr = wall_frame_for_state(state, DM1_VIEW_SQUARE_D2R2);
        rel_side = 2;
        native_wall = DM1_WALL_D2R2;
        parity_wall = DM1_WALL_D2L2;
    } else {
        return; /* Not a near-wall square */
    }
    /* ReDMCSB DUNVIEW.C F0678:6848-6862 / F0679:6879-6893
     * draw the outer wall bitmap and return. Neither calls F0107. */
    if (element == DM1_VP_ELEMENT_WALL) {
        int zone = square == DM1_VIEW_SQUARE_D2L2 ? 707 : 708;
        int graphic = dm1_v1_graphic_wallset0_index_pc34((int)native_wall);
        if (!state->csb_native_wall_front_ornaments ||
            !dm1_viewport_3d_draw_native_zone_graphic(state, square, graphic, 0, zone)) {
            bool flip_h = state->parity_flip;
            DM1_WallSetIndex wall_idx = flip_h ? parity_wall : native_wall;
            dm1_viewport_3d_draw_selected_wall(state, bm_base, wall_idx, fr, flip_h);
        }
        return;
    }

    /* ── TELEPORTER case: draw field effect, then return ──
     * ReDMCSB F0678 lines 6863-6865 / F0679 lines 6894-6896.
     * F0113_DUNGEONVIEW_DrawField draws the teleporter field at
     * zone C707 (D2L2) or C708 (D2R2). */
    if (element == DM1_VP_ELEMENT_TELEPORTER) { /* C05_ELEMENT_TELEPORTER */
        dm1_viewport_3d_draw_field(state, rel_forward, rel_side, 0x1C);
        return;
    }

    /* ── All other elements: no-op ──
     * D2L2/D2R2 do NOT render stairs, pits, floor ornaments,
     * creatures, items, or projectiles.  Only walls and teleporters.
     * Source: DUNVIEW.C:6846-6865 (F0678) · DUNVIEW.C:6877-6896 (F0679) */
}

/* ────────────────────────────────────────────────────────────────────────────
 * Source Evidence
 * ──────────────────────────────────────────────────────────────────────── */
const char *dm1_viewport_3d_source_evidence(void)
{
    return
        "ReDMCSB WIP20210206 Toolchains/Common/Source/\n"
        "  VIEWPORT.C:16  F0564_VIEWPORT_InitializeBitPlanes\n"
        "  VIEWPORT.C:33  F0565_VIEWPORT_SetPalette\n"
        "  VIEWPORT.C:56  F0566_VIEWPORT_BlitToScreen\n"
        "  DUNVIEW.C:183  G2107_WallSet[15] PC34/I34E wall bitmap order\n"
        "  DUNVIEW.C:2225 F0096_DUNGEONVIEW_LoadCurrentMapGraphics_CPSDF\n"
        "  DUNVIEW.C:2427-2443 G3048_WallSetFlipped pair generation for flipped-capable ports\n"
        "  DUNVIEW.C:581  G0163_aauc_Graphic558_Frame_Walls[12][8]\n  DUNVIEW.C:3053-3058 F0100 uses frame clip + source x/y; C4 zero gates empty walls\n  COORD.C:2390-2409 F0635 clips MEDIA720 zones and source offsets; IMAGE3.C:866-889 F0684 skips empty blits\n"
        "  DEFS.H:4040-4057 PC34 viewport zone constants for ceiling/floor/wall areas\n"
        "  DUNVIEW.C:2962 F0098_DUNGEONVIEW_DrawFloorAndCeiling\n"
        "  DUNVIEW.C:3018 F0099_DUNGEONVIEW_CopyBitmapAndFlipHorizontal\n"
        "  DUNVIEW.C:3048 F0100_DUNGEONVIEW_DrawWallSetBitmap\n"
        "  DUNVIEW.C:3065 F0101_DUNGEONVIEW_DrawWallSetBitmapWithoutTransparency\n"
        "  DUNVIEW.C:3082 F0102_DUNGEONVIEW_DrawDoorBitmap\n"
        "  DUNVIEW.C:3096 F0103_DUNGEONVIEW_DrawDoorFrameBitmapFlippedHorizontally\n"
        "  DUNVIEW.C:3113 F0104_DUNGEONVIEW_DrawFloorPitOrStairsBitmap\n"
        "  DUNVIEW.C:3185 F0105_DUNGEONVIEW_DrawFloorPitOrStairsBitmapFlippedHorizontally\n"
        "  DUNVIEW.C:3502 F0107_DUNGEONVIEW_IsDrawnWallOrnamentAnAlcove_CPSF\n"
        "  DUNVIEW.C:4013-4117 F0109 composes door ornaments into G0074 temporary door bitmap\n"
        "  DUNVIEW.C:4218 F0111_DUNGEONVIEW_DrawDoor\n"
        "  DUNVIEW.C:4218-4335 F0111 copies door panel to G0074, applies ornaments/masks, then blits G0074 into viewport\n"
        "  DUNVIEW.C:4547 F0115_DUNGEONVIEW_DrawObjectsCreaturesProjectilesExplosions_CPSEF\n"
        "  DUNVIEW.C:4561-4581 F0115 packed cell-order and object/creature/projectile/explosion z-order\n"
        "  DUNVIEW.C:8466-8477 F0128 D4 far-object passes: D4L, D4R, D4C use F0162 first-object seed and C0x0001 before D3 walls\n"
        "  DUNVIEW.C:5681-5883 F0115 projectile draw pass and PC34 zone draw\n"
        "  DUNVIEW.C:373,5667-5683 projectile occlusion via G2028 row and C2900 zone mapping; D3 front cells/D0 back cells clipped\n"
        "  DUNVIEW.C:5915-5933 F0115 explosion pass after all ordered cells\n"
        "  DUNVIEW.C:373-377,5920-6129; DEFS.H:3749,4232-4235 PC34 explosion viewport zones: C004 D0C pattern, C3000/C3007 rebirth rows, C3014 centered rows, C3031 two-cell rows\n"
        "  DUNVIEW.C:6237-6289 D3L2 stairs/pit/floor-ornament/F0115/teleporter-field order; wall returns before F0115\n"
        "  DUNVIEW.C:6375-6495 D3L stairs/pit/floor-ornament/F0115/teleporter-field order; wall returns before F0115\n"
        "  DUNVIEW.C:6514-6638 D3R stairs/pit/floor-ornament/F0115/teleporter-field order; wall returns before F0115\n"
        "  DUNVIEW.C:6666-6831 D3C stairs/pit/floor-ornament/F0115/teleporter-field order; wall returns before F0115\n"
        "  DUNVIEW.C:6304-6356 D3R2 mirrored stairs/pit/floor-ornament/F0115/teleporter-field order; wall returns before F0115\n"
        "  DUNVIEW.C:6914-7048 D2L stairs/pit/floor-ornament/ceiling-pit/F0115/teleporter-field order; wall returns before F0115\n"
        "  DUNVIEW.C:7065-7240 D2R stairs/pit/floor-ornament/ceiling-pit/F0115/teleporter-field order; wall returns before F0115\n"
        "  DUNVIEW.C:7260-7388 D2C stairs/pit/floor-ornament/ceiling-pit/F0115/teleporter-field order; wall returns before F0115\n"
        "  DUNVIEW.C:6846-6865 D2L2 wall-return/teleporter-field helper has no F0115 thing pass\n"
        "  DUNVIEW.C:6877-6896 D2R2 mirrored wall-return/teleporter-field helper has no F0115 thing pass\n"
        "  DUNVIEW.C:7391-7557 D1L stairs/pit/floor-ornament/ceiling-pit/F0115/teleporter-field order; wall returns before F0115\n"
        "  DUNVIEW.C:7559-7725 D1R stairs/pit/floor-ornament/ceiling-pit/F0115/teleporter-field order; wall returns before F0115\n"
        "  DUNVIEW.C:7978-8062 D0L stairs/pit/ceiling-pit/F0115/teleporter-field order; wall returns before F0115\n"
        "  DUNVIEW.C:8082-8162 D0R mirrored stairs/pit/ceiling-pit/F0115/teleporter-field order; wall returns before F0115\n"
        "  DUNVIEW.C:8185-8240,8241-8308 D0C door-side/stairs foreground blockers draw before common F0115; pit/ceiling/F0115/teleporter-field order\n"
        "  DUNVIEW.C:6443-6459 D3L door-front occlusion: rear pass, frame/door, front pass\n"
        "  DUNVIEW.C:6270-6286 D3L2 far door-front occlusion: rear pass, far door, front pass\n"
        "  DUNVIEW.C:6337-6353 D3R2 mirrored far door-front occlusion: rear pass, far door, front pass\n"
        "  DUNVIEW.C:6579-6601 D3R mirrored door-front occlusion: rear pass, frame/button/door, front pass\n"
        "  DUNVIEW.C:6722-6746 D3C door-front occlusion: rear pass, frame/door, front pass\n"
        "  DUNVIEW.C:6988-7003 D2L door-front occlusion: rear pass, frame/door, front pass\n"
        "  DUNVIEW.C:7181-7196 D2R mirrored door-front occlusion: rear pass, frame/door, front pass\n"
        "  DUNVIEW.C:7314-7341 D2C door-front occlusion: rear pass, frame/door, front pass\n"
        "  DUNVIEW.C:7493-7536 D1L door-front occlusion: rear side cell, top frame/door, front side cell\n"
        "  DUNVIEW.C:7661-7704 D1R mirrored door-front occlusion: rear side cell, top frame/door, front side cell\n"
        "  DEFS.H:4082-4088 PC34/I34E D2C door-frame zones 724/725/730\n"
        "  DUNVIEW.C:7289-7312 D2C front wall: wall zone, front ornament/alcove exception, else return before open-cell draw\n"
        "  DUNVIEW.C:7353-7387 D2C open/pit/teleporter order: 0x3421 floor/ceiling/F0115, then field overlay\n"
        "  DUNVIEW.C:7874-7937 D1C door-front occlusion: floor underlay, rear pass, frame/button/door, front pass\n"
        "  DUNVIEW.C:8185-8216 D0C Thieves Eye door-side frame occlusion: copy front frame, composite hole, blit temporary frame before common F0115\n"
        "  DUNVIEW.C:6438-6480,6574-6621,D2/D1/D0 side-door/stairs-side F0115 cell-order occlusion\n"
        "  DUNVIEW.C:6254-6327 F0676/F0677 PC34 parity side-wall selection; wall case returns / front alcove occlusion boundaries\n"
        "  DUNVIEW.C:6849-6893 F0678/F0679 PC34 D2L2/D2R2 side-wall zones and wall-case returns\n"
        "  DUNVIEW.C:6361-6495 F0116_DUNGEONVIEW_DrawSquareD3L D3L1 no-write target evidence; DUNVIEW.C:8488-8499 F0128 keeps adjacent D3 draw paths active\n"
        "  DUNVIEW.C:6361 F0116_DUNGEONVIEW_DrawSquareD3L\n"
        "  DUNVIEW.C:6500 F0117_DUNGEONVIEW_DrawSquareD3R\n"
        "  DUNVIEW.C:6642 F0118_DUNGEONVIEW_DrawSquareD3C_CPSF\n"
        "  DUNVIEW.C:6900 F0119_DUNGEONVIEW_DrawSquareD2L\n"
        "  DUNVIEW.C:7051 F0120_DUNGEONVIEW_DrawSquareD2R_CPSF\n"
        "  DUNVIEW.C:7244 F0121_DUNGEONVIEW_DrawSquareD2C\n"
        "  DUNVIEW.C:7391 F0122_DUNGEONVIEW_DrawSquareD1L\n"
        "  DUNVIEW.C:7559 F0123_DUNGEONVIEW_DrawSquareD1R\n"
        "  DUNVIEW.C:7727 F0124_DUNGEONVIEW_DrawSquareD1C\n"
        "  DUNVIEW.C:7960 F0125_DUNGEONVIEW_DrawSquareD0L\n"
        "  DUNVIEW.C:8064 F0126_DUNGEONVIEW_DrawSquareD0R\n"
        "  DUNVIEW.C:8164 F0127_DUNGEONVIEW_DrawSquareD0C\n"
        "  DUNVIEW.C:8318 F0128_DUNGEONVIEW_Draw_CPSF\n"
        "  DUNGEON.C:1371-1421 F0150 resolves F0128 relative depth/lateral offsets to map X/Y\n"
        "  COMMAND.C:2045-2156 F0380 command dispatch before next main-loop redraw\n"
        "  GAMELOOP.C:55-90 next loop iteration redraws F0128 from post-command G0308/G0306/G0307 party tuple\n"
        "  COMMAND.C:106-114 PC34 movement/dungeon-view mouse zones used by same-viewport capture labels\n"
        "  COMMAND.C:2045-2156 F0380 queue pop/count delta required for same-viewport promotion\n"
        "  CLIKMENU.C:142-174 F0365 turn state mutation required for turn-frame promotion\n"
        "  CLIKMENU.C:180-347 F0366 movement result required for movement-frame promotion\n"
        "  DUNVIEW.C:8318-8611 F0128 direction/mapX/mapY tuple composition required for original frame binding\n"
        "  DRAWVIEW.C:709-858 F0097 PC34 viewport-present boundary required before screenshot acceptance\n"
        "  canonical DM1 PC34 assets GRAPHICS.DAT/DUNGEON.DAT/TITLE hashes are required by pass608\n"
        "  DRAWVIEW.C:709-722 F0097 requests viewport blit and waits for vertical blank\n"
        "  DUNVIEW.C:8446-8542 F0128 back-to-front viewport wall/object draw order\n"
        "  DUNVIEW.C:8478-8541 F0128 wall distance buckets replay D3 side/front, D2 side/front, D1 side/front, then D0 side walls\n"
        "  DUNVIEW.C:8577-8579 F0128 restores G3071_WallSetNotFlipped to G2107_WallSet\n"
        "  DUNVIEW.C:8609-8610 F0128 calls F0097_DUNGEONVIEW_DrawViewport after wall order completes\n"
        "  DRAWVIEW.C:721-722 F0097 viewport blit request/vblank wait\n"
        "  DRAWVIEW.C     F0694_SetMultipleColorsInPalette\n"
        "  DRAWVIEW.C     F0695_SetCreatureReplacementColors\n";
}

/* ══════════════════════════════════════════════════════════════════════
 * Pass602 — Remaining DUNVIEW.C function citations for parity
 *
 *   DUNVIEW.C:1996 F0093_DUNGEONVIEW_A
 *   DUNVIEW.C:4269 F0131_VIDEO_F
 *   DUNVIEW.C:6803 F0137_CPSEF_P
 *   DUNVIEW.C:6074 F0277_CPSE_I
 *   DUNVIEW.C:2555 F0707_R
 *   DUNVIEW.C:2936 F0710_W
 *   DUNVIEW.C:2330 F0809_C
 * ══════════════════════════════════════════════════════════════════════ */

/* ══════════════════════════════════════════════════════════════════════
 * Pass602b — DRAWVIEW.C remaining function citations
 *
 *   DRAWVIEW.C:1099 F2164_P
 *   DRAWVIEW.C:556 F2261_P
 *   DRAWVIEW.C:558 F8156_S
 *   DRAWVIEW.C:641 F8157_VIDRV_
 *   DRAWVIEW.C:684 F8232_VIDRV_
 * ══════════════════════════════════════════════════════════════════════ */

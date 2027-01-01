#ifndef FIRESTAFF_DM1_V1_VIEWPORT_3D_PC34_COMPAT_H
#define FIRESTAFF_DM1_V1_VIEWPORT_3D_PC34_COMPAT_H

#include "dm1_v1_field_teleporter_effect_pc34_compat.h"

int dm1_viewport_3d_f31_field_plan_pc34(
    int rel_forward, int rel_side, DM1_FieldRenderPlanPc34 *out);

int dm1_viewport_3d_f31_door_frame_origin_pc34(
    const int *frame, int *out_x, int *out_y);

/*
 * DM1 V1 Viewport 3D Wall Rendering Pipeline — pc34 compat layer.
 *
 * Source-locked to ReDMCSB WIP20210206, Toolchains/Common/Source/:
 *   VIEWPORT.C  (99 lines)  — F0564-F0566: bitplane init, palette, blit-to-screen
 *   DUNVIEW.C   (8619 lines) — F0096-F0128: wall/door/stair drawing, main draw loop
 *   DRAWVIEW.C  (1237 lines) — F0097, F0694, F0695: palette/viewport blit
 *
 * This module implements the core 3D dungeon viewport wall rendering:
 *   1. Viewport geometry (224×136 pixel viewport within 320×200 screen)
 *   2. Wall set bitmap management (native + flipped variants per depth)
 *   3. Depth-ordered square drawing (D3→D2→D1→D0, L→R→C per depth)
 *   4. Wall projection at each depth with correct clipping rectangles
 *   5. Door frame and door bitmap compositing
 *   6. Parity-based wall flip for visual variety
 *   7. PAL vblank timing integration
 *
 * ReDMCSB Function Map (DUNVIEW.C):
 *   F0096_DUNGEONVIEW_LoadCurrentMapGraphics_CPSDF (line 2225):
 *     Loads wall set bitmaps, creates flipped variants, sets up door frames.
 *   F0098_DUNGEONVIEW_DrawFloorAndCeiling (line 2962):
 *     Clears viewport black area, copies floor/ceiling bitmaps.
 *   F0099_DUNGEONVIEW_CopyBitmapAndFlipHorizontal (line 3018):
 *     Creates horizontally flipped copy of a wall bitmap.
 *   F0100_DUNGEONVIEW_DrawWallSetBitmap (line 3048):
 *     Blits a wall set bitmap into viewport with transparency.
 *   F0101_DUNGEONVIEW_DrawWallSetBitmapWithoutTransparency (line 3065):
 *     Blits wall bitmap without transparency (center walls, perf opt).
 *   F0102_DUNGEONVIEW_DrawDoorBitmap (line 3082):
 *     Blits door bitmap from temporary buffer.
 *   F0103_DUNGEONVIEW_DrawDoorFrameBitmapFlippedHorizontally (line 3096):
 *     Flips door frame bitmap, then blits.
 *   F0104_DUNGEONVIEW_DrawFloorPitOrStairsBitmap (line 3113):
 *     Generic depth-positioned bitmap draw.
 *   F0105_DUNGEONVIEW_DrawFloorPitOrStairsBitmapFlippedHorizontally (line 3185):
 *     Flipped variant of F0104.
 *   F0107_DUNGEONVIEW_IsDrawnWallOrnamentAnAlcove_CPSF (line 3502):
 *     Draws wall ornament, returns true if alcove.
 *   F0111_DUNGEONVIEW_DrawDoor (line 4218):
 *     Full door draw: state-dependent bitmap selection, ornament overlay.
 *   F0116_DUNGEONVIEW_DrawSquareD3L (line 6361):
 *     Draw square at depth 3, left lane.
 *   F0117_DUNGEONVIEW_DrawSquareD3R (line 6500):
 *     Draw square at depth 3, right lane.
 *   F0118_DUNGEONVIEW_DrawSquareD3C_CPSF (line 6642):
 *     Draw square at depth 3, center lane.
 *   F0119_DUNGEONVIEW_DrawSquareD2L (line 6900):
 *     Draw square at depth 2, left lane.
 *   F0120_DUNGEONVIEW_DrawSquareD2R_CPSF (line 7051):
 *     Draw square at depth 2, right lane.
 *   F0121_DUNGEONVIEW_DrawSquareD2C (line 7244):
 *     Draw square at depth 2, center lane.
 *   F0122_DUNGEONVIEW_DrawSquareD1L (line 7391):
 *     Draw square at depth 1, left lane.
 *   F0123_DUNGEONVIEW_DrawSquareD1R (line 7559):
 *     Draw square at depth 1, right lane.
 *   F0124_DUNGEONVIEW_DrawSquareD1C (line 7727):
 *     Draw square at depth 1, center lane.
 *   F0125_DUNGEONVIEW_DrawSquareD0L (line 7960):
 *     Draw square at depth 0, left lane.
 *   F0126_DUNGEONVIEW_DrawSquareD0R (line 8064):
 *     Draw square at depth 0, right lane.
 *   F0127_DUNGEONVIEW_DrawSquareD0C (line 8164):
 *     Draw square at depth 0, center lane.
 *   F0128_DUNGEONVIEW_Draw_CPSF (line 8318):
 *     Main entry: allocates temp bitmap, sets parity flip, iterates
 *     all visible squares back-to-front calling F0116-F0127, then
 *     restores wall pointers and triggers F0097 blit.
 *
 * ReDMCSB Function Map (VIEWPORT.C):
 *   F0564_VIEWPORT_InitializeBitPlanes (line 16):
 *     Sets up 4 source/dest bitplane pointers for 224×136 viewport.
 *   F0565_VIEWPORT_SetPalette (line 33):
 *     Waits for vblank, sets copper palette, triggers F0566 blit.
 *   F0566_VIEWPORT_BlitToScreen (line 56):
 *     Amiga blitter copy: 4 bitplanes, 224×136 → screen at line 33.
 *
 * ReDMCSB Function Map (DRAWVIEW.C):
 *   F0097_DUNGEONVIEW_DrawViewport (line varies per platform):
 *     Platform-specific viewport-to-screen transfer with palette switch.
 *   F0694_SetMultipleColorsInPalette (FM Towns, line ~1050):
 *     Sets palette colors from indexed palette table.
 *   F0695_SetCreatureReplacementColors (FM Towns, line ~1070):
 *     Patches creature colors into light-level palettes.
 *
 * Viewport Geometry (from VIEWPORT.C / DUNVIEW.C):
 *   Viewport pixel dimensions: 224 wide × 136 tall
 *   Screen position: starts at line 33 (below status bar)
 *   Byte width (Amiga bitplane): 224/8 = 28 bytes
 *   Viewport byte width (pc34 chunky): 224 bytes
 *   Black area: top 37 lines of viewport (above ceiling line 29)
 *   Floor area: bottom 70 lines (below midpoint at line 66)
 *   Ceiling area: top 29 lines
 *
 * Wall Set Layout (from DUNVIEW.C globals, Amiga A20E section):
 *   Each wall set provides bitmaps for these depth/lane positions:
 *     D3L2, D3R2, D3L, D3C, D3R
 *     D2L, D2C, D2R
 *     D1L, D1C, D1R
 *     D0L, D0R
 *   Door frames: Left/Right at D3L, D3C, D2C, D1C, D0C
 *   Door frame tops: D2L, D2C, D2R, D1L, D1C, D1R
 *
 * Parity Flip (DUNVIEW.C F0128, line 8357):
 *   G0076 = (mapX + mapY + direction) & 1
 *   When set: floor bitmap is flipped, wall pointers swap to
 *   pre-flipped variants (G0090-G0094 for Amiga, G3048 for I34E).
 *
 * PAL Timing (VIEWPORT.C):
 *   Amiga: VBeamPos() >= 200 triggers vblank wait
 *   PAL refresh: 50 Hz, ~20ms per frame
 *   Our implementation uses dm1_v1_vblank_timing for frame pacing.
 */

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

struct DungeonMapDesc_Compat;

#ifdef __cplusplus
extern "C" {
#endif

/* ────────────────────────────────────────────────────────────────────────────
 * Viewport Constants (from ReDMCSB VIEWPORT.C / DUNVIEW.C)
 * ──────────────────────────────────────────────────────────────────────── */

/* Viewport pixel dimensions — VIEWPORT.C M091_BITPLANE_SIZE(224, 136) */
#define DM1_VIEWPORT_WIDTH          224
#define DM1_VIEWPORT_HEIGHT         136

/* Screen geometry — VIEWPORT.C line 27: viewport starts at line 33 */
#define DM1_VIEWPORT_SCREEN_X       0
#define DM1_VIEWPORT_SCREEN_Y       33
#define DM1_VIEWPORT_SCREEN_WIDTH   320
#define DM1_VIEWPORT_SCREEN_HEIGHT  200

/* Raster one source-owned F0107 wall ornament into the viewport. Scaling is
 * ReDMCSB DEFS.H M078_SCALED_DIMENSION; the layout rectangle clips the
 * scaled bitmap, while transparency, palette remap and horizontal flip are
 * applied in the same order as F0791. */
int dm1_v1_viewport_3d_blit_wall_ornament_pc34(
    uint8_t *destination, int destination_width, int destination_height,
    int destination_stride, int destination_x, int destination_y,
    int zone_width, int zone_height,
    const uint8_t *source, int source_width, int source_height,
    int source_stride, int source_x, int source_y,
    int scale_x32, int scale_y32, int transparent_color,
    int flip_horizontal, const uint8_t *palette_map);

/* Same clipping contract, with ReDMCSB F0129's centered 6.6 sampling. */
int dm1_v1_viewport_3d_blit_wall_ornament_redmcsb_pc34(
    uint8_t *destination, int destination_width, int destination_height,
    int destination_stride, int destination_x, int destination_y,
    int zone_width, int zone_height,
    const uint8_t *source, int source_width, int source_height,
    int source_stride, int source_x, int source_y,
    int scale_x32, int scale_y32, int transparent_color,
    int flip_horizontal, const uint8_t *palette_map);

/* Viewport sub-regions — DUNVIEW.C F0098 */
#define DM1_VIEWPORT_BLACK_AREA_H   37   /* Lines 0..36: cleared to black */
#define DM1_VIEWPORT_CEILING_H      29   /* Lines 0..28: ceiling bitmap */
#define DM1_VIEWPORT_FLOOR_H        70   /* Lines 66..135: floor bitmap */
#define DM1_VIEWPORT_FLOOR_Y        66   /* Floor area starts at viewport line 66 */

/* PC 3.4 STARTUP2.C:621-622 derives the two pointers from the actual
 * M651/M650 bitmap byte counts: C079 ceiling is 224x39 and C078 floor is
 * 224x97. This fills the complete 224x136 chunky aperture with no black
 * inter-band. Keep the older 29/70 constants above for the non-PC paths. */
#define DM1_PC34_VIEWPORT_CEILING_H 39
#define DM1_PC34_VIEWPORT_FLOOR_Y   39
#define DM1_PC34_VIEWPORT_FLOOR_H   97

/* Amiga byte widths — VIEWPORT.C */
#define DM1_VIEWPORT_BYTE_WIDTH     (DM1_VIEWPORT_WIDTH)  /* pc34 chunky: 1 bpp */
#define DM1_SCREEN_BYTE_WIDTH       320

/* ────────────────────────────────────────────────────────────────────────────
 * Depth/Lane Position Enumerations
 * (from DUNVIEW.C F0116-F0128 square naming, DEFS.H view square macros)
 * ──────────────────────────────────────────────────────────────────────── */

/* View square indices — correspond to ReDMCSB M597-M611 macros */
typedef enum {
    DM1_VIEW_SQUARE_D4C = 0,   /* M597 */
    DM1_VIEW_SQUARE_D4L,       /* M598 */
    DM1_VIEW_SQUARE_D4R,       /* M599 */
    DM1_VIEW_SQUARE_D3C,       /* M600 */
    DM1_VIEW_SQUARE_D3L,       /* M601 */
    DM1_VIEW_SQUARE_D3R,       /* M602 */
    DM1_VIEW_SQUARE_D2C,       /* M603 */
    DM1_VIEW_SQUARE_D2L,       /* M604 */
    DM1_VIEW_SQUARE_D2R,       /* M605 */
    DM1_VIEW_SQUARE_D1C,       /* M606 */
    DM1_VIEW_SQUARE_D1L,       /* M607 */
    DM1_VIEW_SQUARE_D1R,       /* M608 */
    DM1_VIEW_SQUARE_D0C,       /* M609 */
    DM1_VIEW_SQUARE_D0L,       /* M610 */
    DM1_VIEW_SQUARE_D0R,       /* M611 */
    DM1_VP_VIEW_SQUARE_COUNT
} DM1_ViewSquareIndex;

typedef void (*DM1_ViewportPreSquareDrawCallback)(
    void *user_data,
    DM1_ViewSquareIndex square,
    int relative_forward,
    int relative_side);

typedef int (*DM1_ViewportGraphicProviderCallback)(
    void *user_data,
    int graphic_index,
    const uint8_t **out_pixels,
    int *out_width,
    int *out_height);

/* Optional native F0635 placement for platform-specific F0104 pit bitmaps. */
typedef int (*DM1_ViewportFloorPitGeometryCallback)(
    void *user_data, int graphic_index, int zone_index,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y);

/* Optional platform-owned native stair blit, including source clipping. */
typedef int (*DM1_ViewportStairsBlitCallback)(
    void *user_data, const uint8_t *source, int width, int height,
    int zone_index, int flipped, uint8_t *destination, int stride);

/* Optional native F0635 placement for source-owned F0108 floor ornaments. */
typedef int (*DM1_ViewportFloorOrnamentGeometryCallback)(
    void *user_data, int graphic_index, int zone_index,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y);

/* Optional owner for a front-facing door's F0110/F0111 source transaction.
 * The F0128 core invokes it after drawing that square's frame and passes the
 * exact map cell plus D3R/D3C/D2C/D1C button-view index. */
typedef void (*DM1_ViewportDoorFrontTransactionCallback)(
    void *user_data, int map_x, int map_y, int view_door_button_index);

/* ReDMCSB DUNVIEW.C F0113 obtains two values from the owning game's random
 * stream for each visible field: M005_RANDOM(2) selects the 16-pixel source
 * unit and M003_RANDOM(32) selects the vertical source offset. */
typedef int (*DM1_ViewportFieldPhaseCallback)(
    void *user_data,
    int *out_start_unit_delta,
    int *out_y_phase);

/* F0107 wall ornament ordinal provider.  Returns the wall ornament ordinal
 * (1-based) for the cell at (map_x, map_y), or -1 if no ornament. */
typedef int (*DM1_ViewportWallOrnamentOrdinalCallback)(
    void *user_data,
    int map_x, int map_y);

/* F0172-aware variant used by CSB.  Unlike the legacy cell-only callback,
 * this receives the exact F0107 view wall and can therefore select the
 * right/front/left C02 face.  out_inscription_line_count is zero for an
 * ordinary ornament and 1..4 for the selected unreadable inscription. */
typedef int (*DM1_ViewportWallAspectCallback)(
    void *user_data,
    int map_x, int map_y, int view_wall_index,
    int *out_inscription_line_count);

/* Draw a source-owned readable D1C inscription at the wall layer. */
typedef void (*DM1_ViewportFrontInscriptionCallback)(
    void *user_data, uint8_t *pixels, int stride, int width, int height);

/* Called immediately after a front alcove ornament, before nearer squares. */
typedef void (*DM1_ViewportAlcoveObjectsCallback)(
    void *user_data, int view_wall_index, int map_x, int map_y,
    uint8_t *pixels, int stride);

/* Optional source-owned F0107 geometry for native platform wall ornaments.
 * The callback resolves source scale, crop, and F0635 placement from the
 * original coordinate set/view row and bitmap dimensions. */
typedef int (*DM1_ViewportWallOrnamentGeometryCallback)(
    void *user_data, int coordinate_set, int view_wall_index,
    int source_width, int source_height, int max_height,
    int *out_source_x, int *out_source_y,
    int *out_scale_x32, int *out_scale_y32,
    int *out_x, int *out_y);

/* Optional platform-owned F0107 palette remap for native wall ornaments.
 * Returns nonzero when palette_map should be applied to source pixels. */
typedef int (*DM1_ViewportWallOrnamentPaletteCallback)(
    void *user_data, int view_wall_index, unsigned char palette_map[16]);

/* Wall set bitmap indices — from DUNVIEW.C G2107_WallSet[15] (I34E) */
typedef enum {
    DM1_WALL_D0R = 0,
    DM1_WALL_D0L,
    DM1_WALL_D1R,
    DM1_WALL_D1L,
    DM1_WALL_D1C,
    DM1_WALL_D2R2,
    DM1_WALL_D2L2,
    DM1_WALL_D2R,
    DM1_WALL_D2L,
    DM1_WALL_D2C,
    DM1_WALL_D3R2,
    DM1_WALL_D3L2,
    DM1_WALL_D3R,
    DM1_WALL_D3L,
    DM1_WALL_D3C,
    DM1_WALL_SET_COUNT           /* 15 entries */
} DM1_WallSetIndex;

/* Door frame indices — from DUNVIEW.C G2110-G2122 (I34E) */
typedef enum {
    DM1_DOOR_FRAME_TOP_D1R = 0,
    DM1_DOOR_FRAME_TOP_D1L,
    DM1_DOOR_FRAME_TOP_D1LCR,
    DM1_DOOR_FRAME_TOP_D2R,
    DM1_DOOR_FRAME_TOP_D2L,
    DM1_DOOR_FRAME_TOP_D2LCR,
    DM1_DOOR_FRAME_FRONT_D0C,
    DM1_DOOR_FRAME_RIGHT_D1C,
    DM1_DOOR_FRAME_LEFT_D1C,
    DM1_DOOR_FRAME_LEFT_D2C,
    DM1_DOOR_FRAME_LEFT_D3C,
    DM1_DOOR_FRAME_LEFT_D3L,
    DM1_DOOR_FRAME_COUNT
} DM1_DoorFrameIndex;

/* Square element types — from ReDMCSB DEFS.H M034_SQUARE_TYPE.
 *
 * Raw element types (M034_SQUARE_TYPE, 5 bits):
 *   0=WALL, 1=CORRIDOR, 2=PIT, 3=STAIRS, 4=DOOR, 5=TELEPORTER, 6=FAKEWALL
 *
 * Extended element types (F0172_SetSquareAspect derivation, 5+3 bits):
 *   16=DOOR_SIDE, 17=DOOR_FRONT (front wall of a door cell, has panel + frame)
 *   18=STAIRS_SIDE, 19=STAIRS_FRONT (front wall of a stairs cell, has up/down bitmap)
 *
 * The raw element is used in F0676/F0677/F0678/F0679 switch statements.
 * The extended type is used in the common path (DOOR_FRONT → F0111 door panel).
 *
 * Source: ReDMCSB DEFS.H M034_SQUARE_TYPE (line ~2482);
 *   DUNVIEW.C:6226-6353 F0676/F0677 switch on raw element;
 *   DUNGEON.C: F0172_SetSquareAspect derives extended types.
 */
typedef enum {
    DM1_VP_ELEMENT_WALL         = 0,  /* C00_ELEMENT_WALL */
    DM1_VP_ELEMENT_CORRIDOR     = 1,  /* C01_ELEMENT_CORRIDOR */
    DM1_VP_ELEMENT_PIT          = 2,  /* C02_ELEMENT_PIT */
    DM1_VP_ELEMENT_STAIRS       = 3,  /* C03_ELEMENT_STAIRS (raw, not front/side) */
    DM1_VP_ELEMENT_DOOR         = 4,  /* C04_ELEMENT_DOOR (raw) */
    DM1_VP_ELEMENT_TELEPORTER  = 5,  /* C05_ELEMENT_TELEPORTER */
    DM1_VP_ELEMENT_FAKEWALL    = 6,  /* C06_ELEMENT_FAKEWALL */
    DM1_VP_ELEMENT_DOOR_SIDE   = 16, /* C16_ELEMENT_DOOR_SIDE (extended, F0172) */
    DM1_VP_ELEMENT_DOOR_FRONT  = 17, /* C17_ELEMENT_DOOR_FRONT (extended, F0172) */
    DM1_VP_ELEMENT_STAIRS_SIDE = 18, /* C18_ELEMENT_STAIRS_SIDE (extended, F0172) */
    DM1_VP_ELEMENT_STAIRS_FRONT = 19 /* C19_ELEMENT_STAIRS_FRONT (extended, F0172) */
} DM1_SquareElement;

/* ────────────────────────────────────────────────────────────────────────────
 * Wall Frame Descriptor
 * Encodes the viewport-relative clip rectangle for a wall bitmap at a
 * given depth/lane position. Mirrors the 8-byte frame arrays from
 * ReDMCSB DUNVIEW.C (G0163_aauc_Graphic558_Frame_Walls[12][8]).
 * ──────────────────────────────────────────────────────────────────────── */


/* F0115 thing-layer phases inside each processed view cell.
 * Source: ReDMCSB DUNVIEW.C:4561-4581, 4853-4860, 5195-5202,
 *         5681-5883, 5915-5933.
 */
typedef enum {
    DM1_VIEWPORT_THING_LAYER_OBJECTS = 0,
    DM1_VIEWPORT_THING_LAYER_CREATURES = 1,
    DM1_VIEWPORT_THING_LAYER_PROJECTILES = 2,
    DM1_VIEWPORT_THING_LAYER_EXPLOSIONS = 3
} DM1_ViewportThingLayer;

typedef struct {
    uint16_t cell_order;
    unsigned char cells[4];
    unsigned char cell_count;
    unsigned char door_pass; /* 0=no door pass, 1=behind door/frame, 2=in front */
    bool alcove;
} DM1_ViewportCellOrder;

typedef struct {
    DM1_ViewportThingLayer layer;
    const char *name;
    const char *source_lines;
    /* ReDMCSB F0115 executes object/creature/projectile phases for each
     * packed view cell, then restarts once after all cells for explosions.
     * Source: DUNVIEW.C:4567-4581, 5915-5933. */
    bool repeats_per_cell;
    bool after_all_cells;
} DM1_ViewportThingLayerSpec;

/* PC34/I34E projectile visibility and zone contract for F0115.  ReDMCSB
 * maps MEDIA720 view-square ids through G2028, clips D3 front cells and D0
 * back cells, then draws through C2900_ZONE_ + row*4 + viewCell.
 * Source: DUNVIEW.C:373, 5667-5683, 5710-5715, 5881-5883. */
typedef struct {
    DM1_ViewSquareIndex square;
    int8_t redmcsb_view_square_id;
    int8_t view_depth;
    int8_t g2028_row;
    const char *source_lines;
} DM1_ViewportProjectileOcclusionSpec;

/* PC34/I34E explosion viewport-zone contract for F0115.  ReDMCSB maps
 * MEDIA720 view-square ids through G2034/G2035, uses C004 for the D0C full
 * viewport explosion pattern, C3014/C3031 rows for centered/two-cell normal
 * explosions, and C3000/C3007 rows for rebirth step overlays.
 * Source: DUNVIEW.C:373-377, 5915-6137; DEFS.H:3749,4232-4235. */
typedef struct {
    DM1_ViewSquareIndex square;
    int8_t redmcsb_view_square_id;
    int8_t view_depth;
    int8_t g2034_row;
    int8_t g2035_field_aspect;
    int8_t rebirth_row;
    bool d0c_pattern_zone;
    const char *source_lines;
} DM1_ViewportExplosionOcclusionSpec;

/* Door-front occlusion contract for ReDMCSB F0116/F0118/F0121/F0124
 * front-door branches: rear cells are drawn with F0115 before the frame and
 * door bitmap, then front cells are drawn with a second F0115 pass after the
 * door. */
typedef struct {
    DM1_ViewSquareIndex square;
    uint16_t rear_cell_order;
    uint16_t front_cell_order;
    const char *floor_source_lines;
    const char *rear_pass_source_lines;
    const char *frame_source_lines;
    const char *button_source_lines;
    const char *door_source_lines;
    const char *front_pass_source_lines;
} DM1_ViewportDoorFrontOcclusionSpec;

typedef struct {
    DM1_ViewSquareIndex square;
    int element;
    uint16_t rear_cell_order;
    uint16_t front_cell_order;
    unsigned char thing_pass_count;
    bool floor_ornament_before_rear_pass;
    bool door_front_between_passes;
    bool field_after_thing_passes;
    bool wall_case_returns_before_things;
    bool floor_ornament_asset_bound;
    int16_t floor_ornament_asset_index;
    bool floor_ornament_blit_plan_bound;
    int16_t floor_ornament_graphic_index;
    int16_t floor_ornament_dst_x;
    int16_t floor_ornament_dst_y;
    int16_t floor_ornament_width;
    int16_t floor_ornament_height;
    bool floor_ornament_graphics_dat_bound;
    int16_t floor_ornament_graphics_dat_width;
    int16_t floor_ornament_graphics_dat_height;
    bool floor_ornament_used_bounded_fallback;
    bool door_front_asset_bound;
    int16_t door_front_asset_index;
    bool door_front_blit_plan_bound;
    int16_t door_front_graphic_index;
    int16_t door_front_zone_index;
    int16_t door_front_dst_x;
    int16_t door_front_dst_y;
    int16_t door_front_width;
    int16_t door_front_height;
    bool door_front_graphics_dat_bound;
    int16_t door_front_graphics_dat_width;
    int16_t door_front_graphics_dat_height;
    bool door_front_graphics_dat_packed_bound;
    bool door_front_temp_bitmap_bound;
    bool door_front_used_bounded_fallback;
    int16_t door_front_packed_stride_bytes;
    bool stairs_front_drawn;
    bool stairs_front_up;
    bool stairs_front_flipped;
    int16_t stairs_front_graphic_index;
    int16_t stairs_front_zone_index;
    bool stairs_front_graphics_dat_bound;
    bool pit_drawn;
    bool pit_invisible;
    bool pit_flipped;
    int16_t pit_graphic_index;
    int16_t pit_zone_index;
    bool pit_graphics_dat_bound;
    const char *rear_pass_source_lines;
    const char *door_source_lines;
    const char *front_pass_source_lines;
    const char *field_source_lines;
} DM1_ViewportD3BackWallRuntimeReceipt;

/* Side-door/stairs-side branches do not draw a door bitmap in front of the
 * cell contents.  ReDMCSB still routes them through F0115 with a square-
 * specific packed cell order, which defines which side sub-cells are visible
 * around the side wall/stairs silhouette. */
typedef struct {
    DM1_ViewSquareIndex square;
    uint16_t cell_order;
    const char *function_name;
    const char *branch_source_lines;
    const char *f0115_source_lines;
} DM1_ViewportSideOcclusionSpec;

/* D0C door-side Thieves Eye occlusion contract.  ReDMCSB composes the
 * hole-in-wall graphic into a temporary D0C door-frame bitmap before blitting
 * that temporary frame, then falls through to the common D0C F0115 thing pass.
 */
typedef struct {
    DM1_ViewSquareIndex square;
    uint16_t cell_order;
    uint16_t door_frame_zone;
    uint16_t hole_zone;
    const char *branch_source_lines;
    const char *copy_source_lines;
    const char *hole_source_lines;
    const char *frame_blit_source_lines;
    const char *f0115_source_lines;
} DM1_ViewportThievesEyeDoorFrameOcclusionSpec;

typedef struct {
    bool command_mutates_before_draw;
    bool redraw_uses_party_tuple;
    bool present_waits_for_viewport;
    const char *command_source_lines;
    const char *main_loop_source_lines;
    const char *present_source_lines;
} DM1_ViewportPostCommandRedrawSpec;

typedef struct {
    bool requires_original_command_transcript;
    bool requires_same_firestaff_view_tuple;
    bool duplicate_original_viewport_hashes_block_promotion;
    bool requires_pc34_asset_hashes;
    const char *mouse_zone_source_lines;
    const char *queue_source_lines;
    const char *turn_source_lines;
    const char *move_source_lines;
    const char *draw_source_lines;
    const char *present_source_lines;
    const char *asset_source_lines;
} DM1_ViewportSameViewportCaptureContract;

typedef struct {
    DM1_ViewSquareIndex square;
    uint16_t cell_order;
    bool stairs_draw_before_floor_ornament;
    bool pit_draw_before_floor_ornament;
    bool floor_ornament_before_things;
    bool objects_creatures_projectiles_before_explosions;
    bool field_after_things;
    bool d0c_foreground_before_things;
    bool wall_case_returns_before_things;
    const char *function_name;
    const char *stairs_source_lines;
    const char *pit_source_lines;
    const char *floor_ornament_source_lines;
    const char *things_source_lines;
    const char *field_source_lines;
    const char *wall_return_source_lines;
} DM1_ViewportFloorFieldOrderSpec;

/* Pass760 D0L2/D0R2 combined source-lock composition.  This records the
 * synthetic pair identity separately from the existing D0L/D0R F0108,
 * D0C F0108, and D1L2/D1R2 wall-composition gates while binding the wall,
 * floor, ceiling, floor-ornament, and wall-ornament anchors together.
 *
 * ReDMCSB source anchors:
 *   DUNVIEW.C F0108_DUNGEONVIEW_DrawFloorOrnament:3940-4011
 *   DUNVIEW.C F0107:3502-3938
 *   DUNVIEW.C F0098:2962-3002
 *   DUNVIEW.C F0115:4547-4581,5180-5188,5211-5214,5668-5671
 *   DUNVIEW.C:6432-6600 M575_VIEW_WALL_D3L_RIGHT
 *   DEFS.H:2088,2596-2611,2668-2677,2698-2702,4045-4046
 *   DRAWVIEW.C F0097:1-50 plus DUNVIEW.C F0104:3113-3156 and
 *   F0105:3185-3247 C10 blit dispatch. */
typedef struct {
    DM1_ViewSquareIndex square;
    DM1_ViewSquareIndex paired_wall_square;
    DM1_WallSetIndex native_wall;
    DM1_WallSetIndex parity_wall;
    uint16_t pc34_wall_zone;
    uint16_t companion_d3_wall_zone;
    int rel_depth;
    int rel_lateral;
    int view_square_ordinal;
    int view_floor_ordinal;
    int view_wall_side_ordinal;
    int view_wall_front_ordinal;
    uint16_t open_cell_order;
    uint16_t wall_return_cell_order;
    uint16_t floor_ornament_keepout_mask;
    uint16_t floor_ornament_zone_base;
    uint16_t floor_ornament_zone_stride;
    bool wall_composition_locked;
    bool floor_ceiling_base_locked;
    bool floor_ornament_locked;
    bool ceiling_locked;
    bool wall_ornament_locked;
    bool wall_returns_before_f0115;
    bool open_path_floor_before_f0115;
    bool c10_transparent_blit;
    bool non_duplicate_pass729_d0l_d0r;
    bool non_duplicate_pass733_d0c;
    bool non_duplicate_pass717_d1l2_d1r2_wall;
    const char *redmcsb_wall_source_lines;
    const char *redmcsb_f0108_source_lines;
    const char *redmcsb_f0107_source_lines;
    const char *redmcsb_f0098_source_lines;
    const char *redmcsb_f0115_source_lines;
    const char *redmcsb_defs_source_lines;
    const char *redmcsb_drawview_source_lines;
} DM1_ViewportD0L2D0R2F0108CompositionSpec;

typedef struct {
    DM1_ViewSquareIndex square;
    int8_t rel_depth;
    int8_t rel_lateral;
    const char *redmcsb_function;
    const char *source_lines;
} DM1_ViewportDrawStep;

/* F0128 D4 far-object pass.  ReDMCSB does not call a square helper at D4;
 * it resolves three far map cells directly, seeds F0115 from the first object
 * on that square, and uses the same back-left cell order for each pass before
 * any D3/D2/D1/D0 wall helper can overdraw it. */
typedef struct {
    DM1_ViewSquareIndex square;
    int8_t rel_depth;
    int8_t rel_lateral;
    uint16_t cell_order;
    int8_t redmcsb_view_square_id;
    bool uses_square_first_object;
    const char *source_lines;
} DM1_ViewportFarObjectPassSpec;

typedef struct {
    DM1_ViewSquareIndex square;
    int16_t map_x;
    int16_t map_y;
    int8_t rel_depth;
    int8_t rel_lateral;
    const char *redmcsb_function;
    const char *source_lines;
} DM1_ViewportResolvedDrawStep;

int dm1_viewport_3d_object_source_scale_units(int scale_index);
int dm1_viewport_3d_object_source_scale_index(int depth_index,
                                              int relative_cell);
void dm1_viewport_3d_object_pile_shift_indices(int pile_index,
                                               int *out_x_index,
                                               int *out_y_index);
int dm1_viewport_3d_object_source_shift_value(int shift_set,
                                              int shift_index);
int dm1_viewport_3d_f0115_view_square_index(int rel_forward,
                                            int rel_side);
int dm1_viewport_3d_f0115_c2500_c2900_row(int rel_forward,
                                          int rel_side);
int dm1_viewport_3d_c2500_object_zone_point(int scale_index,
                                            int relative_cell,
                                            int *out_x,
                                            int *out_y);
int dm1_viewport_3d_c2500_object_raw_zone_point(int row_index,
                                                int relative_cell,
                                                int *out_x,
                                                int *out_y);
/* ReDMCSB DUNVIEW.C F0115's PC34 alcove-object route selects
 * C2548 + coordinateSet * 7 + G2029[viewSquare].  These anchors are the
 * Graphic 558 layout-696 records, not C2500 floor-object rows. */
int dm1_viewport_3d_c2548_alcove_object_zone_point(int coordinate_set,
                                                    int alcove_row,
                                                    int *out_x,
                                                    int *out_y);
int dm1_viewport_3d_c2900_projectile_zone_point(int scale_index,
                                                int relative_cell,
                                                int *out_x,
                                                int *out_y);
int dm1_viewport_3d_c2900_projectile_raw_zone_point(int row_index,
                                                    int relative_cell,
                                                    int *out_x,
                                                    int *out_y);
int dm1_viewport_3d_c3200_creature_zone_point(int coord_set,
                                              int depth_index,
                                              int visible_count,
                                              int slot_index,
                                              int *out_x,
                                              int *out_y);
/* F0115 creature anchor for one G2033 row (0 D3C, 1 D3L, 2 D3R, 3 D3L2,
 * 4 D3R2, 5 D2C, 6 D2L, 7 D2R, 8 D1C, 9 D1L, 10 D1R, 11 D0L, 12 D0R) and
 * view cell 0..4. The point can lie outside the viewport. */
int dm1_viewport_3d_c3200_creature_cell_zone_point(int coord_set,
                                                   int row_index,
                                                   int view_cell,
                                                   int *out_x,
                                                   int *out_y);

int dm1_viewport_3d_c3200_creature_side_zone_point(int coord_set,
                                                   int depth_index,
                                                   int side_hint,
                                                   int visible_count,
                                                   int slot_index,
                                                   int *out_x,
                                                   int *out_y);
int dm1_viewport_3d_c3200_creature_raw_zone_point(int coord_set,
                                                  int row_index,
                                                  int visible_count,
                                                  int slot_index,
                                                  int *out_x,
                                                  int *out_y);
int dm1_viewport_3d_primary_side_wall_max_forward_pc34(
    int center_max_visible_forward);
int dm1_viewport_3d_use_flipped_walls_pc34(
    int party_map_x,
    int party_map_y,
    int party_direction);
int dm1_viewport_3d_nearest_blocking_center_depth_index_pc34(
    unsigned int blocking_depth_mask);
int dm1_viewport_3d_nearest_blocking_center_door_depth_pc34(
    unsigned int blocking_depth_mask,
    unsigned int blocking_door_depth_mask);
int dm1_viewport_3d_max_visible_forward_from_center_pc34(
    unsigned int blocking_depth_mask);
int dm1_viewport_3d_side_lane_clear_for_rel_pc34(int rel_forward,
                                                 int rel_side,
                                                 unsigned int open_depth_mask);
unsigned int dm1_viewport_3d_open_depth_mask_from_cells_pc34(
    const int open_by_depth[3]);
typedef struct DM1_ViewportCenterLaneMasksPc34 {
    unsigned int valid_depth_mask;
    unsigned int open_depth_mask;
    unsigned int blocking_depth_mask;
    unsigned int blocking_door_depth_mask;
} DM1_ViewportCenterLaneMasksPc34;

typedef struct DM1_ViewportLaneVisibilityReceiptPc34 {
    DM1_ViewportCenterLaneMasksPc34 center;
    unsigned int left_open_depth_mask;
    unsigned int right_open_depth_mask;
    int max_visible_forward;
    int nearest_blocking_center_depth_index;
    int nearest_blocking_center_door_depth;
    int center_visible_depth_mask;
} DM1_ViewportLaneVisibilityReceiptPc34;

DM1_ViewportCenterLaneMasksPc34 dm1_viewport_3d_center_lane_masks_from_cells_pc34(
    const int valid_by_depth[3],
    const int open_by_depth[3],
    const int door_by_depth[3]);
DM1_ViewportLaneVisibilityReceiptPc34 dm1_viewport_3d_lane_visibility_from_cells_pc34(
    const int center_valid_by_depth[3],
    const int center_open_by_depth[3],
    const int center_door_by_depth[3],
    const int left_open_by_depth[3],
    const int right_open_by_depth[3]);
int dm1_viewport_3d_side_lane_clear_from_visibility_pc34(
    const DM1_ViewportLaneVisibilityReceiptPc34* visibility,
    int rel_forward,
    int rel_side);
int dm1_viewport_3d_center_line_clear_from_visibility_pc34(
    const DM1_ViewportLaneVisibilityReceiptPc34* visibility,
    int depth_index);
int dm1_viewport_3d_center_line_clear_before_depth_pc34(
    int depth_index,
    unsigned int open_depth_mask);
int dm1_viewport_3d_center_visible_depth_mask_pc34(
    unsigned int valid_depth_mask,
    unsigned int open_depth_mask);

/* Source-locked no-write coverage for a read-only view square.  The allowed
 * list records the other F0128 view-square callbacks that remain eligible to
 * draw while the target cell's own F0115/object handoff is locked out.
 * Source: DUNVIEW.C:6361-6495 F0116_DUNGEONVIEW_DrawSquareD3L;
 * DUNVIEW.C:8488-8499 F0128 D3 dispatch; DUNGEON.C:1371-1421 F0150. */
typedef struct {
    DM1_ViewSquareIndex target_square;
    const DM1_ViewSquareIndex *allowed_touch_squares;
    size_t allowed_touch_square_count;
    const char *redmcsb_function;
    const char *source_lines;
    const char *source_evidence;
} DM1_ViewportNoWriteSpec;

/* Source-locked PC34/I34E wall bitmap selection for a wall square.
 *
 * ReDMCSB PC34 selects the opposite left/right bitmap and requests
 * F0105_DUNGEONVIEW_DrawFloorPitOrStairsBitmapFlippedHorizontally when
 * G0076_B_UseFlippedWallAndFootprintsBitmaps is set.  Center walls keep
 * the same index and pass G0076 to F0792_DUNGEONVIEW_DrawBitmapYYY.
 */
typedef struct {
    DM1_ViewSquareIndex square;
    DM1_WallSetIndex native_wall;
    DM1_WallSetIndex parity_wall;
    bool parity_flips_horizontally;
    bool center_wall;
    uint16_t pc34_zone;
    bool wall_case_returns;
    bool front_alcove_reveals_contents;
    int runtime_rel_forward;
    int runtime_rel_side;
    int runtime_dst_x;
    int runtime_dst_y;
    int runtime_width;
    int runtime_height;
    const char *redmcsb_function;
    const char *source_lines;
    const char *occlusion_source_lines;
} DM1_ViewportWallDrawSpec;

typedef struct DM1_ViewportWallHostMaterialReceiptPc34 {
    bool valid;
    int map_wall_set;
    int graphic_index;
    int transparent_color;
    bool flip_horizontally;
    int expected_width;
    int expected_height;
} DM1_ViewportWallHostMaterialReceiptPc34;

typedef struct DM1_ViewportD3SideWallHostHandoffPc34 {
    bool handled;
    bool draw_wall;
    bool falls_through_to_f0115;
    DM1_WallSetIndex selected_wall;
    bool flip_horizontally;
    uint16_t pc34_zone;
    int dst_x;
    int dst_y;
    int width;
    int height;
    int transparent_color;
    const char *redmcsb_function;
    const char *source_lines;
} DM1_ViewportD3SideWallHostHandoffPc34;

typedef struct DM1_ViewportSideWallHostReceiptPc34 {
    bool handled;
    bool draw_wall;
    bool falls_through_to_f0115;
    DM1_ViewSquareIndex square;
    uint16_t pc34_zone;
    int dst_x;
    int dst_y;
    int width;
    int height;
    const char *redmcsb_function;
    const char *source_lines;
    DM1_ViewportWallHostMaterialReceiptPc34 material;
} DM1_ViewportSideWallHostReceiptPc34;

/* MEDIA720-only side-wall squares used by the PC34/I34E ReDMCSB draw path.
 * They are outside the original M597-M611 dense enum, so use stable negative
 * identifiers for metadata/probe reporting only. */
#define DM1_VIEW_SQUARE_D3L2 ((DM1_ViewSquareIndex)-101)
#define DM1_VIEW_SQUARE_D3R2 ((DM1_ViewSquareIndex)-102)
#define DM1_VIEW_SQUARE_D2L2 ((DM1_ViewSquareIndex)-103)
#define DM1_VIEW_SQUARE_D2R2 ((DM1_ViewSquareIndex)-104)
#define DM1_VIEW_SQUARE_D0L2 ((DM1_ViewSquareIndex)-105)
#define DM1_VIEW_SQUARE_D0R2 ((DM1_ViewSquareIndex)-106)

/* PC34/I34E viewport zone ids from ReDMCSB DEFS.H:4040-4057. */
#define DM1_PC34_ZONE_VIEWPORT_CEILING_AREA 700
#define DM1_PC34_ZONE_VIEWPORT_FLOOR_AREA   701
#define DM1_PC34_ZONE_WALL_D3L2             702
#define DM1_PC34_ZONE_WALL_D3R2             703
#define DM1_PC34_ZONE_WALL_D3C              704
#define DM1_PC34_ZONE_WALL_D3L              705
#define DM1_PC34_ZONE_WALL_D3R              706
#define DM1_PC34_ZONE_WALL_D2L2             707
#define DM1_PC34_ZONE_WALL_D2R2             708
#define DM1_PC34_ZONE_WALL_D2C              709
#define DM1_PC34_ZONE_WALL_D2L              710
#define DM1_PC34_ZONE_WALL_D2R              711
#define DM1_PC34_ZONE_WALL_D1C              712
#define DM1_PC34_ZONE_WALL_D1L              713
#define DM1_PC34_ZONE_WALL_D1R              714
#define DM1_PC34_ZONE_WALL_D0C              715
#define DM1_PC34_ZONE_WALL_D0L              716
#define DM1_PC34_ZONE_WALL_D0R              717

/* PC34/I34E D2C front-door frame zones from ReDMCSB DEFS.H:4082-4088. */
#define DM1_PC34_ZONE_DOOR_FRAME_LEFT_D2C   724
#define DM1_PC34_ZONE_DOOR_FRAME_RIGHT_D2C  725
#define DM1_PC34_ZONE_DOOR_FRAME_TOP_D2C    730

/* Stairs zone constants (CSB back-wall, ReDMCSB DEFS.H).
 * Used by F0676/F0677 when D3L2/D3R2 is STAIRS_FRONT element. */
#define DM1_PC34_ZONE_STAIRS_UP_FRONT_D3L2    800
#define DM1_PC34_ZONE_STAIRS_UP_FRONT_D3R2    801
#define DM1_PC34_ZONE_STAIRS_DOWN_FRONT_D3L2  813
#define DM1_PC34_ZONE_STAIRS_DOWN_FRONT_D3R2  814

/* Pit zone constants (CSB back-wall, ReDMCSB DEFS.H).
 * Used by F0676/F0677 when D3L2/D3R2 is PIT element. */
#define DM1_PC34_ZONE_FLOORPIT_D3L2           850
#define DM1_PC34_ZONE_FLOORPIT_D3R2           851

/* Door panel zone constants for D3L2/D3R2 (CSB back-wall).
 * Used by F0111_DUNGEONVIEW_DrawDoor in F0676/F0677 door-front branch.
 * ReDMCSB DEFS.H: C3700, C3710. */
#define DM1_PC34_ZONE_DOOR_D3L2               3700
#define DM1_PC34_ZONE_DOOR_D3R2               3710

typedef struct {
    uint8_t left_x;     /* Viewport-relative clip left X (pixel) */
    uint8_t right_x;    /* Viewport-relative clip right boundary */
    uint8_t top_y;      /* Viewport-relative clip top Y */
    uint8_t bottom_y;   /* Viewport-relative clip bottom Y */
    uint8_t byte_width; /* Source bitmap row width in the active port */
    uint8_t height;     /* Source bitmap height in lines */
    uint8_t blit_x;     /* Source X offset passed to F0132/F0684 */
    uint8_t blit_y;     /* Source Y offset passed to F0132/F0684 */
} DM1_WallFrame;

typedef enum {
    /* Transactions without an F0110 button draw. */
    DM1_VIEW_DOOR_TRANSACTION_D1R = -5,
    DM1_VIEW_DOOR_TRANSACTION_D1L = -4,
    DM1_VIEW_DOOR_TRANSACTION_D2R = -3,
    DM1_VIEW_DOOR_TRANSACTION_D2L = -2,
    DM1_VIEW_DOOR_TRANSACTION_D3L = -1,
    DM1_VIEW_DOOR_BUTTON_D3R = 0, /* C0_VIEW_DOOR_BUTTON_D3R */
    DM1_VIEW_DOOR_BUTTON_D3C = 1, /* C1_VIEW_DOOR_BUTTON_D3C */
    DM1_VIEW_DOOR_BUTTON_D2C = 2, /* C2_VIEW_DOOR_BUTTON_D2C */
    DM1_VIEW_DOOR_BUTTON_D1C = 3, /* C3_VIEW_DOOR_BUTTON_D1C */
    DM1_VIEW_DOOR_BUTTON_COUNT = 4
} DM1_ViewDoorButtonIndex;

typedef struct {
    DM1_WallFrame frame;       /* G0208-style coordinate set plus src offset */
    const uint8_t *pixels;     /* Native or pre-scaled derived bitmap span */
    int16_t source_width;      /* Chunky source row stride in pixels */
    int16_t source_height;     /* Source bitmap height in pixels */
} DM1_DoorButtonBitmapSpan;

typedef struct DM1_ViewportCenterDoorButtonHostPlanPc34 {
    bool valid;
    DM1_ViewDoorButtonIndex view_index;
    const DM1_WallFrame *frame;
    const uint8_t *palette_remap;
    int transparent_color;
} DM1_ViewportCenterDoorButtonHostPlanPc34;

/* Resolved source/destination rectangle for wall blits.  ReDMCSB passes the
 * frame/zone as the destination clip and frame[C6]/frame[C7] (or the bitmap
 * struct X/Y after F0635_) as the first source pixel.  This gate clips both
 * the viewport rectangle and the source rows, and marks fully occluded/empty
 * blits invisible before any pixel copy. */
typedef struct {
    bool visible;
    int16_t src_x;
    int16_t src_y;
    int16_t dst_x;
    int16_t dst_y;
    int16_t width;
    int16_t height;
    const char *source_lines;
} DM1_ViewportBlitClipGate;

/* ────────────────────────────────────────────────────────────────────────────
 * Viewport 3D Wall Rendering State
 * Aggregates all state needed for one frame of 3D dungeon rendering.
 * ──────────────────────────────────────────────────────────────────────── */

typedef struct {
    /* Viewport framebuffer (224×136, 8-bit indexed) */
    uint8_t *viewport_pixels;
    int      viewport_stride;

    /* Floor area sub-buffer pointer (viewport_pixels + FLOOR_Y * stride) */
    uint8_t *floor_area;

    /* Temporary bitmap for flipping operations.
     * Must be at least as large as the largest wall/door bitmap.
     * ReDMCSB F0128: allocates M075_BITMAP_BYTE_COUNT(160, 111). */
    uint8_t *temp_bitmap;
    int      temp_bitmap_size;

    /* Wall set bitmap indices for current map (15 entries).
     * Negative indices = GRAPHICS.DAT derived bitmap offsets.
     * From DUNVIEW.C G2107_WallSet[15]. */
    int16_t  wall_set[DM1_WALL_SET_COUNT];

    /* Flipped wall set (used when parity is set).
     * From DUNVIEW.C G3048_WallSetFlipped[15]. */
    int16_t  wall_set_flipped[DM1_WALL_SET_COUNT];

    /* Wall set not-flipped backup.
     * From DUNVIEW.C G3071_WallSetNotFlipped[15]. */
    int16_t  wall_set_native[DM1_WALL_SET_COUNT];

    /* Door frame bitmap indices (12 entries).
     * From DUNVIEW.C G2110-G2122. */
    int16_t  door_frames[DM1_DOOR_FRAME_COUNT];

    /* Door front bitmap indices per depth (2 entries per depth).
     * D3: G0693[2], D2: G0694[2], D1: G0695[2]. */
    int16_t  door_front_d3[2];
    int16_t  door_front_d2[2];
    int16_t  door_front_d1[2];

    /* Optional packed 4bpp GRAPHICS.DAT source rows for the D3 F0111
     * door-front pass. ReDMCSB F0111 copies G0693 through
     * F0489_MEMORY_GetNativeBitmapOrGraphic into G0074_puc_Bitmap_Temporary
     * before drawing C3700/C3710 (DUNVIEW.C:4257-4263, 4333-4334). */
    const uint8_t *door_front_d3_packed_source[2];
    int16_t door_front_d3_packed_stride_bytes[2];
    int16_t door_front_d3_packed_height[2];

    /* Floor/ceiling graphic indices.
     * From DUNVIEW.C G2108_Floor, G2109_Ceiling. */
    int16_t  floor_graphic;
    int16_t  ceiling_graphic;

    /* Parity flip flag.
     * G0076_B_UseFlippedWallAndFootprintsBitmaps = (mapX+mapY+dir) & 1 */
    bool     parity_flip;

    /* Stairs bitmap indices (18 entries).
     * From DUNGEON.C G0079_ai_StairsNativeBitmapIndices. */
    int16_t  stairs_indices[18];

    /* Floor ornament bitmap indices (18 entries, parallel to stairs).
     * From DUNGEON.C G0079_ai_StairsNativeBitmapIndices (same array,
     * ornament index = stairs index + 12).
     * Used by F0108_DUNGEONVIEW_DrawFloorOrnament at D3L2/D3R2/D2L2/D2R2.
     * When floor_ornament_indices[i] == 0, no floor ornament is drawn. */
    int16_t  floor_ornament_indices[18];
    /* CSB MEDIA720 F0108's recursive C15 layer. Bit 0 marks a visible
     * footprint; bit 1 applies G0076's centre-floor mirror. */
    uint8_t  floor_footprint_flags[18];

    /* Current party position + direction for coordinate transforms */
    int16_t  party_map_x;
    int16_t  party_map_y;
    int16_t  party_direction;   /* 0=N, 1=E, 2=S, 3=W */
    int16_t  party_map_index;

    /* Wall ornament info (16 entries per type).
     * From DUNVIEW.C G0101-G0103. */
    /* (Ornament rendering is handled by separate ornament module) */

    /* Current dungeon view palette index (0-5 = light levels).
     * From DRAWVIEW.C G0304_i_DungeonViewPaletteIndex. */
    int16_t  palette_index;

    /* Whether floor and ceiling need redraw.
     * From DUNVIEW.C G0297_B_DrawFloorAndCeilingRequested. */
    bool     floor_ceiling_dirty;

    /* Dungeon grid for element routing in CSB back-wall rendering.
     * Optional: when NULL, element routing returns WALL for all squares.
     * Grid layout: dungeon_grid[y * dungeon_width + x] = raw square type.
     * ReDMCSB DUNGEON.C F0151 (column-major) is converted to row-major here.
     * The raw byte is the dungeon.dat cell value; M034_SQUARE_TYPE(cell>>5)
     * maps to element type (0=WALL, 1=CORRIDOR, 2=PIT, 3=STAIRS,
     * 4=DOOR, 5=TELEPORTER, 6=FAKEWALL). Extended aspect types
     * (16=DOOR_SIDE, 17=DOOR_FRONT, 18=STAIRS_SIDE, 19=STAIRS_FRONT)
     * are derived by F0172 from the raw type + wall context.
     * Source: ReDMCSB DUNGEON.C:1371-1421 F0150; DUNVIEW.C:6226-6353 F0676/F0677. */
    const uint8_t *dungeon_grid;
    /* Optional F0172-derived aspect type grid for callers that already
     * resolved C16-C19 side/front aspects from raw dungeon bytes. */
    const uint8_t *dungeon_aspect_grid;
    /* Optional F0172 aspect flags, row-major like dungeon_aspect_grid.
     * M555_STAIRS_UP selects the front-stairs bitmap; M554 is the pit
     * invisibility bit used by F0676/F0677 before the F0108/F0115 tail. */
    const uint8_t *dungeon_stairs_up_grid;
    const uint8_t *dungeon_pit_invisible_grid;
    int            dungeon_width;
    int            dungeon_height;

    /* Optional integration hook for source-lineage extensions that must draw
     * immediately before a room pass. CSB CustomBackgrounds uses this to match
     * CSBWin Viewport.cpp:6926-7045 without changing DM1 default behavior. */
    DM1_ViewportPreSquareDrawCallback pre_square_draw_callback;
    void *pre_square_draw_user_data;
    /* Called before each part of a door frame and before the door of D3L2 and
     * D3R2. F0116-F0124 draw the back row of the square's things first. */
    void (*door_draw_callback)(void *user_data);
    void *door_draw_user_data;


    /* Optional expanded GRAPHICS.DAT pixel provider.  The callback returns
     * one byte per pixel, as M11_AssetLoader_Load does after IMG3 expansion. */
    /* Optional platform wall geometry. NULL retains the default frames. */
    const DM1_WallFrame *(*wall_frame_callback)(DM1_ViewSquareIndex square);
    DM1_ViewportGraphicProviderCallback graphic_provider_callback;
    void *graphic_provider_user_data;
    DM1_ViewportFloorPitGeometryCallback floor_pit_geometry_callback;
    void *floor_pit_geometry_user_data;
    DM1_ViewportFloorOrnamentGeometryCallback
        floor_ornament_geometry_callback;
    void *floor_ornament_geometry_user_data;
    DM1_ViewportDoorFrontTransactionCallback door_front_transaction_callback;
    void *door_front_transaction_user_data;
    /* ReDMCSB F0113 offsets the native field bitmap for each presentation
     * tick. The owning game supplies this counter; it is never a host pixel
     * generator. */
    uint32_t field_animation_tick;
    DM1_ViewportFieldPhaseCallback field_phase_callback;
    void *field_phase_user_data;
    /* A source-verified caller may forbid geometry-only visual fallbacks.
     * ReDMCSB F0113 obtains a native field bitmap; a live CSB session without
     * that span must leave the source page untouched. */
    bool source_graphics_required;
    /* Set only by the CSB F0128 adapter for source-owned door floors. */
    bool csb_defer_d1c_teleporter_field;
    bool csb_native_door_floor_ornaments;
    bool csb_native_wall_front_ornaments;
    bool native_floor_ceiling_parity;
    bool fmtowns_background_parity;

    /* ReDMCSB G0407_s_Party.Event73Count_ThievesEye.  The owning game
     * supplies the persisted source counter; the viewport never infers it
     * from a host spell or an ornament. */
    int event73_count_thieves_eye;

    /* F0107 wall ornament ordinal provider and render plan callback.
     * When set, the viewport calls this to obtain the wall ornament ordinal
     * for a given map cell and draws the ornament via the graphic provider. */
    DM1_ViewportWallOrnamentOrdinalCallback wall_ornament_ordinal_callback;
    void *wall_ornament_ordinal_user_data;
    DM1_ViewportWallAspectCallback wall_aspect_callback;
    void *wall_aspect_user_data;
    DM1_ViewportWallOrnamentGeometryCallback
        wall_ornament_geometry_callback;
    void *wall_ornament_geometry_user_data;
    DM1_ViewportWallOrnamentPaletteCallback
        wall_ornament_palette_callback;
    void *wall_ornament_palette_user_data;
    /* CSB MEDIA720 F0129 uses 6.6 half-step source sampling. */
    bool wall_ornament_redmcsb_sampling;
    /* The F0129 of Amiga 3.x: 10.6 steps, half a step and 0x7FFF in. */
    bool wall_ornament_amiga_sampling;

    /* F0096 native stair base; zero leaves source stairs unbound. */
    int media720_stairs_base;

    /* Last D3L2/D3R2 source-ordered F0115/door/field runtime decision.
     * Metadata only: this does not claim original pixel parity or install
     * synthetic replacement art. */
    DM1_ViewportD3BackWallRuntimeReceipt last_d3_back_wall_receipt;

    /* MEDIA720 F0133 ends with F0132 C00 transparency. */
    bool field_final_black_transparent;
    DM1_ViewportFrontInscriptionCallback front_inscription_callback;
    void *front_inscription_user_data;
    DM1_ViewportFrontInscriptionCallback front_wall_portrait_callback;
    void *front_wall_portrait_user_data;
    DM1_ViewportAlcoveObjectsCallback alcove_objects_callback;
    void *alcove_objects_user_data;

    /* Optional F0112 extension, called after the square floor and before
     * its field/thing pass on the D0/D1 corridor and pit routes. */
    DM1_ViewportPreSquareDrawCallback ceiling_pit_draw_callback;
    void *ceiling_pit_draw_user_data;
    DM1_ViewportStairsBlitCallback stairs_blit_callback;
    void *stairs_blit_user_data;
} DM1_Viewport3DState;

/* ────────────────────────────────────────────────────────────────────────────
 * Public API
 * ──────────────────────────────────────────────────────────────────────── */

/*
 * Initialize the 3D viewport state.
 * Must be called once after allocating viewport framebuffer.
 *
 * viewport_pixels: pointer to 224×136 pixel buffer
 * viewport_stride: bytes per row (typically 224)
 *
 * Source: VIEWPORT.C F0564_VIEWPORT_InitializeBitPlanes (line 16)
 */
void dm1_viewport_3d_init(DM1_Viewport3DState *state,
                          uint8_t *viewport_pixels,
                          int viewport_stride);

/*
 * Load wall set graphics for the current map.
 * Populates wall_set[], wall_set_flipped[], door_frames[], etc.
 *
 * wall_set_index: the wall set number for the current dungeon level
 * floor_set_index: the floor set number
 *
 * Source: DUNVIEW.C F0096_DUNGEONVIEW_LoadCurrentMapGraphics_CPSDF (line 2225)
 */
void dm1_viewport_3d_load_wall_set(DM1_Viewport3DState *state,
                                   int wall_set_index,
                                   int floor_set_index);

/*
 * Draw floor and ceiling into viewport framebuffer. Clears the source-defined
 * black band, then copies only provider-supplied GRAPHICS.DAT ceiling (top 29
 * lines) and floor (bottom 70 lines). Missing source graphics are no-draw.
 *
 * Source: DUNVIEW.C F0098_DUNGEONVIEW_DrawFloorAndCeiling (line 2962)
 */
void dm1_viewport_3d_draw_floor_ceiling(DM1_Viewport3DState *state);

/*
 * Draw a wall bitmap at a given depth/lane position.
 * Uses transparency color 10 (C10_COLOR_FLESH).
 *
 * Source: DUNVIEW.C F0100_DUNGEONVIEW_DrawWallSetBitmap (line 3048)
 */
/* Draw a decoded indexed source using its own dimensions and row stride. */
void dm1_viewport_3d_draw_indexed_wall(
    DM1_Viewport3DState *state, const uint8_t *pixels,
    int width, int height, const DM1_WallFrame *frame, bool mirrored);

void dm1_viewport_3d_draw_wall(DM1_Viewport3DState *state,
                               const uint8_t *wall_bitmap,
                               const DM1_WallFrame *frame);

/*
 * Draw a wall bitmap without transparency (optimization for center walls).
 *
 * Source: DUNVIEW.C F0101_DUNGEONVIEW_DrawWallSetBitmapWithoutTransparency (line 3065)
 */
void dm1_viewport_3d_draw_wall_opaque(DM1_Viewport3DState *state,
                                      const uint8_t *wall_bitmap,
                                      const DM1_WallFrame *frame);

/*
 * Draw a door bitmap from temporary buffer.
 *
 * Source: DUNVIEW.C F0102_DUNGEONVIEW_DrawDoorBitmap (line 3082)
 */
void dm1_viewport_3d_draw_door(DM1_Viewport3DState *state,
                               const DM1_WallFrame *frame);

/*
 * Draw a door frame bitmap, flipping it horizontally first.
 *
 * Source: DUNVIEW.C F0103_DUNGEONVIEW_DrawDoorFrameBitmapFlippedHorizontally (line 3096)
 */
void dm1_viewport_3d_draw_door_frame_flipped(DM1_Viewport3DState *state,
                                             const uint8_t *frame_bitmap,
                                             const DM1_WallFrame *frame);

/*
 * Draw the parity side-wall bitmap mirrored horizontally WITHOUT the
 * G0074 scratch span: the parity side-wall route (DUNVIEW.C:8016-8038,
 * 8126-8139, 6849-6858, 6880-6889, 6240-6264, 6304-6331) selects the
 * opposite lane's native bitmap and mirrors it into the caller's own
 * zone; the mirror is produced by reverse source-column sampling through
 * the F0104 C10-transparent clip route.
 */
void dm1_viewport_3d_draw_wall_parity_mirrored(DM1_Viewport3DState *state,
                                               const uint8_t *wall_bitmap,
                                               const DM1_WallFrame *frame);

/*
 * Draw a native floor, pit, or stairs bitmap through the C10-transparent
 * viewport route.
 *
 * Source: DUNVIEW.C F0104_DUNGEONVIEW_DrawFloorPitOrStairsBitmap
 * (lines 3113-3156).
 */
void dm1_viewport_3d_draw_floor_pit_or_stairs_bitmap(
    DM1_Viewport3DState *state,
    const uint8_t *bitmap,
    const DM1_WallFrame *frame);

/*
 * Mirror a floor, pit, or stairs bitmap through F0099 into F0128-owned
 * G0074 temporary storage, then use F0104's C10-transparent route.
 *
 * Source: DUNVIEW.C F0105_DUNGEONVIEW_DrawFloorPitOrStairsBitmapFlipped-
 * Horizontally (lines 3185-3247).
 */
void dm1_viewport_3d_draw_floor_pit_or_stairs_bitmap_flipped(
    DM1_Viewport3DState *state,
    const uint8_t *bitmap,
    const DM1_WallFrame *frame);

/*
 * Draw a source-selected floor ornament through its ReDMCSB F0108 C10
 * viewport zone. The graphic provider must return the original expanded
 * GRAPHICS.DAT pixels; absent or undersized source media is no-draw.
 *
 * Source: DUNVIEW.C F0108_DUNGEONVIEW_DrawFloorOrnament (lines 3940-4011).
 */
int dm1_viewport_3d_draw_floor_ornament(
    DM1_Viewport3DState *state,
    DM1_ViewSquareIndex square,
    int floor_ornament_index);

/*
 * Draw a DM1 V1 door button bitmap span into a chunky destination buffer.
 * door_button_ordinal follows ReDMCSB M000_INDEX_TO_ORDINAL semantics:
 * 0 means no button; 1 selects C0_DOOR_BUTTON.
 *
 * Source: DUNVIEW.C F0110_DUNGEONVIEW_DrawDoorButton lines 4159-4207.
 */
int dm1_v1_viewport_draw_door_button_pc34(uint8_t *dst,
                                          int dst_width,
                                          int dst_height,
                                          int dst_stride,
                                          int door_button_ordinal,
                                          DM1_ViewDoorButtonIndex view_index,
                                          const DM1_DoorButtonBitmapSpan *spans,
                                          size_t span_count);

/*
 * Return the source-locked C0_DOOR_BUTTON coordinate set for D3R/D3C/D2C/D1C.
 * Source: DUNVIEW.C G0208_aaauc_Graphic558_DoorButtonCoordinateSets lines
 * 1210-1216 and F0110 line 4163.
 */
/* I34E C696/F0635 geometry, separate from the MEDIA009 G0208 frames. */
const DM1_WallFrame *dm1_v1_viewport_get_native_pc34_door_button_frame(
    int door_button_ordinal, DM1_ViewDoorButtonIndex view_index);
const DM1_WallFrame *dm1_v1_viewport_get_door_button_frame_pc34(int door_button_ordinal,
                                                                 DM1_ViewDoorButtonIndex view_index);

/*
 * Return the PC34 derived-bitmap palette remap used for scaled door-button
 * views. D1C is native and returns NULL; D2C uses the D2 remap; D3C/D3R use
 * the D3 remap.
 */
const uint8_t *dm1_v1_viewport_get_door_button_palette_remap_pc34(
    DM1_ViewDoorButtonIndex view_index);

/*
 * Execute one full frame of 3D viewport wall rendering.
 * This is the main entry point — calls all DrawSquare functions in
 * depth-order: D3L→D3R→D3C → D2L→D2R→D2C → D1L→D1R→D1C → D0L→D0R→D0C.
 *
 * direction: party facing direction (0-3)
 * map_x, map_y: party position on current map
 *
 * Source: DUNVIEW.C F0128_DUNGEONVIEW_Draw_CPSF (line 8318)
 */
void dm1_viewport_3d_draw_frame(DM1_Viewport3DState *state,
                                int direction, int map_x, int map_y);

typedef enum DM1_ViewportPresentPaletteActionPc34 {
    DM1_VIEWPORT_PRESENT_PALETTE_NONE_PC34 = 0,
    DM1_VIEWPORT_PRESENT_PALETTE_DUNGEON_PC34,
    DM1_VIEWPORT_PRESENT_PALETTE_INVENTORY_PC34,
    DM1_VIEWPORT_PRESENT_PALETTE_LIGHT0_PC34
} DM1_ViewportPresentPaletteActionPc34;

/* Exact PC 3.4 F0097 observable boundary. The host owns actual palette bytes
 * and mouse calls; this receipt reports the source-selected operation without
 * inventing either resource. */
typedef struct DM1_ViewportPresentReceiptPc34 {
    bool valid;
    bool mouse_hidden;
    bool mouse_screen_update_enabled;
    bool mouse_screen_update_disabled;
    bool palette_changed;
    int16_t palette_switch_request;
    int16_t dungeon_palette_index;
    int16_t cached_palette_index;
    DM1_ViewportPresentPaletteActionPc34 palette_action;
    int16_t source_x;
    int16_t source_y;
    int16_t destination_x;
    int16_t destination_y;
    int16_t width;
    int16_t height;
} DM1_ViewportPresentReceiptPc34;

/*
 * Execute the I34E/PC3.4 body of DRAWVIEW.C F0097. It selects the source
 * palette action, observes the original mouse bounds, then transfers the
 * already-composed G0296 224x136 aperture to C007 at (0,33). Palette bytes,
 * mouse operations and video pages remain caller/host-owned real resources.
 *
 * palette_switching: 0=non-dungeon, 1=dungeon, 2=as-before/no PC action.
 * cached_palette_index is G2123 and is updated only by source-defined cases.
 */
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
                                  DM1_ViewportPresentReceiptPc34 *out_receipt);

/* Build the I34E VGA display palette with UI colors at 0..15 and the active
 * dungeon-light colors at 16..31. RGB6 output matches the VGA DAC source. */
bool dm1_viewport_3d_build_pc34_indexed_palette(
    int dungeon_palette_index,
    uint8_t out_rgb6[256][3]);

/* Apply ReDMCSB's map-ordered creature palette replacements to the active
 * dungeon viewport bank. A NULL map keeps the default set 8/set 12 colors. */
bool dm1_viewport_3d_build_pc34_indexed_palette_for_map(
    int dungeon_palette_index,
    const struct DungeonMapDesc_Compat *map,
    uint8_t out_rgb6[256][3]);

/*
 * Legacy wrapper for caller-owned DM1_Viewport3DState storage.
 *
 * Source: DRAWVIEW.C F0097_DUNGEONVIEW_DrawViewport (varies per platform)
 *         VIEWPORT.C F0565_VIEWPORT_SetPalette (line 33)
 *         VIEWPORT.C F0566_VIEWPORT_BlitToScreen (line 56)
 */
void dm1_viewport_3d_present(DM1_Viewport3DState *state,
                             uint8_t *screen_pixels,
                             int screen_stride,
                             int palette_switching);

/*
 * Copy bitmap and flip horizontally into destination buffer.
 * Used for creating mirror-image wall variants.
 *
 * Source: DUNVIEW.C F0099_DUNGEONVIEW_CopyBitmapAndFlipHorizontal (line 3018)
 */
void dm1_viewport_3d_copy_and_flip_h(const uint8_t *src, uint8_t *dst,
                                     int width, int height);

/* F0128/F0099 flip only the active floor or ceiling bitmap for each map
 * parity. scratch_bytes bounds the temporary before any pixels are changed. */
int dm1_viewport_3d_flip_floor_ceiling_for_parity(
    uint8_t *viewport, uint8_t *scratch, size_t scratch_bytes,
    int floor_y, int floor_height, int ceiling_height, int flip_floor);

/*
 * Get viewport wall frame data for a given view square.
 * Returns a pointer to the frame descriptor, or NULL if invalid.
 *
 * Covers standard 12 squares (D3L..D0R) plus CSB back/near-wall squares
 * (D3L2, D3R2, D2L2, D2R2) via csb_v1_vp_get_wall_frame().
 *
 * Source: DUNVIEW.C G0163_aauc_Graphic558_Frame_Walls[12][8] · G0711 · G0712
 */
const DM1_WallFrame *dm1_viewport_3d_get_wall_frame(DM1_ViewSquareIndex square);
DM1_ViewportBlitClipGate dm1_viewport_3d_resolve_wall_blit_clip_gate(const DM1_WallFrame *frame,
                                                                      int source_width,
                                                                      int source_height);
int dm1_v1_viewport_base_graphic_pc34(int layer,
                                      int* outGraphic,
                                      int* outX,
                                      int* outY,
                                      int* outW,
                                      int* outH);
int dm1_v1_viewport_source_composition_order_count_pc34(void);
int dm1_v1_viewport_source_composition_order_step_pc34(int ordinal);

/* Source-locked F0128 visible-square draw order metadata. */
size_t dm1_viewport_3d_draw_order_count(void);
const DM1_ViewportDrawStep *dm1_viewport_3d_get_draw_order_step(size_t index);
size_t dm1_viewport_3d_far_object_pass_spec_count(void);
const DM1_ViewportFarObjectPassSpec *dm1_viewport_3d_get_far_object_pass_spec(size_t index);
const DM1_ViewportFarObjectPassSpec *dm1_viewport_3d_get_far_object_pass_spec_for_square(DM1_ViewSquareIndex square);
int dm1_viewport_3d_resolve_relative_map_xy(int direction,
                                            int rel_depth,
                                            int rel_lateral,
                                            int origin_x,
                                            int origin_y,
                                            int16_t *out_x,
                                            int16_t *out_y);
int dm1_viewport_3d_resolve_draw_order_step(size_t index,
                                            int direction,
                                            int origin_x,
                                            int origin_y,
                                            DM1_ViewportResolvedDrawStep *out_step);
const DM1_ViewportNoWriteSpec *dm1_viewport_3d_get_d3l1_no_write_spec(void);
size_t dm1_viewport_3d_wall_draw_spec_count(void);
const DM1_ViewportWallDrawSpec *dm1_viewport_3d_get_wall_draw_spec(size_t index);
const DM1_ViewportWallDrawSpec *dm1_viewport_3d_get_wall_draw_spec_for_square(DM1_ViewSquareIndex square);
const DM1_ViewportWallDrawSpec *dm1_viewport_3d_get_side_wall_draw_spec_for_rel(int rel_forward,
                                                                                int rel_side);
DM1_WallSetIndex dm1_viewport_3d_select_wall_bitmap(const DM1_ViewportWallDrawSpec *spec, bool parity_flip, bool *flip_horizontally);
bool dm1_viewport_3d_wall_occludes_floor_items(const DM1_ViewportWallDrawSpec *spec, bool front_alcove);
uint16_t dm1_viewport_3d_wall_item_cell_order(const DM1_ViewportWallDrawSpec *spec, bool front_alcove);
int dm1_v1_graphic_wallset0_index_pc34(int wall_index);
int dm1_viewport_3d_wall_host_material_receipt_pc34(
    int map_wall_set,
    int graphic_index,
    int transparent_color,
    bool flip_horizontally,
    int expected_width,
    int expected_height,
    DM1_ViewportWallHostMaterialReceiptPc34 *out_receipt);
int dm1_viewport_3d_build_d3_side_wall_host_handoff_pc34(
    DM1_ViewSquareIndex square,
    bool parity_flip,
    bool wall_like,
    bool front_alcove,
    DM1_ViewportD3SideWallHostHandoffPc34 *out_handoff);
int dm1_viewport_3d_build_side_wall_host_receipt_pc34(
    DM1_ViewSquareIndex square,
    int map_wall_set,
    bool parity_flip,
    bool wall_like,
    bool front_alcove,
    int max_visible_forward,
    const DM1_ViewportLaneVisibilityReceiptPc34 *visibility,
    DM1_ViewportSideWallHostReceiptPc34 *out_receipt);
int dm1_viewport_3d_center_door_button_host_plan_pc34(
    int depth_index,
    DM1_ViewportCenterDoorButtonHostPlanPc34 *out_plan);

/*
 * Wire wall-frame bitmaps into the V1 viewport drawing pipeline.
 *
 * This is the asset-population step: the M11 engine calls this after
 * loading GRAPHICS.DAT wall-set bitmaps via its own asset system.
 * The bitmaps must be in the merged-buffer layout:
 *   23 entries × DM1_VIEWPORT_BYTE_WIDTH (224) bytes/entry = 5,152 bytes
 *   ordinal  0-14: 15 wall strips (D0R..D3C)
 *   ordinal 15:    unused
 *   ordinal 16:   G2112 DoorFrameTop_D1C
 *   ordinal 17:   G2113 DoorFrameTop_D2R
 *   ordinal 18:   G2114 DoorFrameTop_D2L
 *   ordinal 19:   G2119 DoorFrameLeft_D3C
 *   ordinal 20:   G2116/G2120 DoorFrameFront_D0C / DoorFrameLeft_D3L
 *   ordinal 21:   G2117 DoorFrameLeft_D1C
 *   ordinal 22:   G2118 DoorFrameLeft_D2C
 *
 * The caller is responsible for loading the GRAPHICS.DAT wall-set bitmaps
 * (indices 69-83 for walls, 51-57 for door frames at wall-set 0)
 * into merged-buffer format, then passing the pointer here.
 *
 * Call after dm1_viewport_3d_init() and before any dm1_viewport_3d_draw_*().
 * Pass bitmap=NULL to release (e.g. on asset shutdown).
 *
 * Source: DUNVIEW.C F0096 (line 2225) · DEFS.H G2107/G2110-G2120 (I34E)
 */
void dm1_viewport_3d_set_wall_frame_bitmaps(const uint8_t *bitmap);

/* Decode F0115's packed cell-order nibbles (DUNVIEW.C:4561-4564). */
DM1_ViewportCellOrder dm1_viewport_3d_decode_cell_order(uint16_t order);
size_t dm1_viewport_3d_thing_layer_spec_count(void);
const DM1_ViewportThingLayerSpec *dm1_viewport_3d_get_thing_layer_spec(size_t index);
size_t dm1_viewport_3d_projectile_occlusion_spec_count(void);
const DM1_ViewportProjectileOcclusionSpec *dm1_viewport_3d_get_projectile_occlusion_spec(size_t index);
const DM1_ViewportProjectileOcclusionSpec *dm1_viewport_3d_get_projectile_occlusion_spec_for_square(DM1_ViewSquareIndex square);
int dm1_viewport_3d_projectile_zone_for_cell(const DM1_ViewportProjectileOcclusionSpec *spec, unsigned char view_cell);
int dm1_viewport_3d_projectile_scale_index_for_cell(const DM1_ViewportProjectileOcclusionSpec *spec, unsigned char view_cell);
bool dm1_viewport_3d_projectile_visible_after_wall_case(const DM1_ViewportWallDrawSpec *wall,
                                                        bool front_alcove);
size_t dm1_viewport_3d_explosion_occlusion_spec_count(void);
const DM1_ViewportExplosionOcclusionSpec *dm1_viewport_3d_get_explosion_occlusion_spec(size_t index);
const DM1_ViewportExplosionOcclusionSpec *dm1_viewport_3d_get_explosion_occlusion_spec_for_square(DM1_ViewSquareIndex square);
int dm1_viewport_3d_explosion_d0c_pattern_zone(const DM1_ViewportExplosionOcclusionSpec *spec);
int dm1_viewport_3d_explosion_centered_zone(const DM1_ViewportExplosionOcclusionSpec *spec);
int dm1_viewport_3d_explosion_two_cell_zone(const DM1_ViewportExplosionOcclusionSpec *spec, unsigned char front_cell);
int dm1_viewport_3d_explosion_rebirth_step1_zone(const DM1_ViewportExplosionOcclusionSpec *spec);
int dm1_viewport_3d_explosion_rebirth_step2_zone(const DM1_ViewportExplosionOcclusionSpec *spec);
size_t dm1_viewport_3d_door_front_occlusion_spec_count(void);
const DM1_ViewportDoorFrontOcclusionSpec *dm1_viewport_3d_get_door_front_occlusion_spec(size_t index);
const DM1_ViewportDoorFrontOcclusionSpec *dm1_viewport_3d_get_door_front_occlusion_spec_for_square(DM1_ViewSquareIndex square);
DM1_ViewportD3BackWallRuntimeReceipt dm1_viewport_3d_build_d3_back_wall_runtime_receipt(
    DM1_ViewSquareIndex square,
    int element);
DM1_ViewportD3BackWallRuntimeReceipt dm1_viewport_3d_build_d3_back_wall_runtime_asset_receipt(
    const DM1_Viewport3DState *state,
    DM1_ViewSquareIndex square,
    int element);
size_t dm1_viewport_3d_side_occlusion_spec_count(void);
const DM1_ViewportSideOcclusionSpec *dm1_viewport_3d_get_side_occlusion_spec(size_t index);
const DM1_ViewportSideOcclusionSpec *dm1_viewport_3d_get_side_occlusion_spec_for_square(DM1_ViewSquareIndex square);
size_t dm1_viewport_3d_thieves_eye_door_frame_occlusion_spec_count(void);
const DM1_ViewportThievesEyeDoorFrameOcclusionSpec *dm1_viewport_3d_get_thieves_eye_door_frame_occlusion_spec(size_t index);
const DM1_ViewportThievesEyeDoorFrameOcclusionSpec *dm1_viewport_3d_get_thieves_eye_door_frame_occlusion_spec_for_square(DM1_ViewSquareIndex square);
size_t dm1_viewport_3d_floor_field_order_spec_count(void);
const DM1_ViewportFloorFieldOrderSpec *dm1_viewport_3d_get_floor_field_order_spec(size_t index);
const DM1_ViewportFloorFieldOrderSpec *dm1_viewport_3d_get_floor_field_order_spec_for_square(DM1_ViewSquareIndex square);
size_t dm1_viewport_3d_d0l2_d0r2_f0108_composition_spec_count(void);
const DM1_ViewportD0L2D0R2F0108CompositionSpec *
dm1_viewport_3d_get_d0l2_d0r2_f0108_composition_spec(size_t index);
const DM1_ViewportD0L2D0R2F0108CompositionSpec *
dm1_viewport_3d_get_d0l2_d0r2_f0108_composition_spec_for_square(DM1_ViewSquareIndex square);

/* Source-locked post-command redraw contract: a completed command mutates the
 * party/world state first, GAMELOOP.C redraws F0128 from G0308/G0306/G0307,
 * and F0097 waits until the viewport buffer has been presented. */
const DM1_ViewportPostCommandRedrawSpec *dm1_viewport_3d_post_command_redraw_spec(void);

/* Source-locked pass608 promotion contract for original/Firestaff same-viewport
 * capture evidence. This is metadata only; it does not claim pixel parity. */
const DM1_ViewportSameViewportCaptureContract *dm1_viewport_3d_same_viewport_capture_contract(void);

/*
 * Source evidence string for verification.
 */
const char *dm1_viewport_3d_source_evidence(void);

/* ────────────────────────────────────────────────────────────────────────────
 * CSB-Specific Viewport Rendering (Phase 3)
 *
 * These functions implement the CSB-specific back-wall (D3L2/D3R2) and
 * near-wall (D2L2/D2R2) rendering from ReDMCSB DUNVIEW.C F0676-F0679.
 * They are gated by the presence of a dungeon grid in the viewport state;
 * when dungeon_grid is NULL, they are no-ops.
 *
 * Source: ReDMCSB DUNVIEW.C:
 *   F0676_DrawD3L2 (line 6226) — back-wall square at depth 3, left-2
 *   F0677_DrawD3R2 (line 6293) — back-wall square at depth 3, right-2
 *   F0678_DrawD2L2 (line 6837) — near-wall square at depth 2, left-2
 *   F0679_DrawD2R2 (line 6868) — near-wall square at depth 2, right-2
 * ──────────────────────────────────────────────────────────────────────── */

/*
 * Get the raw dungeon element type at a given map position.
 * Returns the raw dungeon.dat cell value (low 5 bits = element type).
 * When dungeon_grid is NULL, returns 0 (WALL).
 *
 * element_type = raw_element & 0x1F
 *   0 = WALL, 1 = CORRIDOR, 2 = PIT, 3 = STAIRS,
 *   4 = DOOR, 5 = TELEPORTER, 6 = FAKEWALL
 *
 * Extended aspect types (derived from raw type + wall context):
 *   16 = DOOR_SIDE, 17 = DOOR_FRONT, 18 = STAIRS_SIDE, 19 = STAIRS_FRONT
 *
 * Source: ReDMCSB DUNGEON.C:1371-1421 F0150; DEFS.H M034_SQUARE_TYPE
 */
int dm1_viewport_3d_get_dungeon_element(const DM1_Viewport3DState *state, int map_x, int map_y);

/*
 * Draw CSB back-wall square (D3L2 or D3R2) with full element routing.
 *
 * ReDMCSB F0676_DrawD3L2 (D3L2) / F0677_DrawD3R2 (D3R2):
 *   - WALL: draw wall bitmap (parity-aware) + wall ornament → return
 *   - STAIRS_FRONT: draw stairs up/down bitmap → return
 *   - PIT: draw pit bitmap if not visible
 *   - TELEPORTER/CORRIDOR: draw floor ornament + F0115 (runtime overlay) + field
 *   - DOOR_SIDE/STAIRS_SIDE: floor ornament + F0115 (runtime overlay)
 *   - DOOR_FRONT: floor ornament + F0115 (runtime overlay, pass1) + door panel + F0115 (runtime overlay, pass2)
 *
 * Source: ReDMCSB DUNVIEW.C F0676 (line 6226) · F0677 (line 6293)
 */
void dm1_viewport_3d_draw_csb_back_wall(DM1_Viewport3DState *state,
                                         DM1_ViewSquareIndex square,
                                         int direction,
                                         int map_x, int map_y);

/*
 * Draw CSB near-wall square (D2L2 or D2R2).
 *
 * ReDMCSB F0678_DrawD2L2 (D2L2) / F0679_DrawD2R2 (D2R2):
 *   - WALL: draw wall bitmap (parity-aware) → return
 *   - TELEPORTER: draw field effect at wall zone → return
 *   - all other elements: no-op
 *
 * Unlike D3L2/D3R2, D2L2/D2R2 do NOT call F0115 (no thing rendering)
 * and do NOT render stairs, pits, or floor ornaments.
 *
 * Source: ReDMCSB DUNVIEW.C F0678 (line 6837) · F0679 (line 6868)
 */
void dm1_viewport_3d_draw_csb_near_wall(DM1_Viewport3DState *state,
                                          DM1_ViewSquareIndex square,
                                          int direction,
                                          int map_x, int map_y);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_DM1_V1_VIEWPORT_3D_PC34_COMPAT_H */

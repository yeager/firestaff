#ifndef FIRESTAFF_DM2_V1_GDAT_SCENE_M11_COMMAND_H
#define FIRESTAFF_DM2_V1_GDAT_SCENE_M11_COMMAND_H

#include "dm2_v1_asset_loader.h"
#include "dm2_v1_dungeon_loader.h"

#include <stddef.h>

typedef struct {
    uint8_t field;
    uint8_t *pixels;
    uint16_t width;
    uint16_t height;
    DM2_ImageFormat format;
    uint8_t palette16[16];
    /* Optional source-owned full-index lighting for opaque PC scene planes. */
    uint8_t lit_palette256[256];
    uint32_t lit_palette256_hash;
    uint16_t material_raw_index;
    const uint8_t *material_source_bytes;
    size_t material_source_byte_count;
    uint32_t raw_hash;
    uint32_t decoded_hash;
    uint32_t palette_hash;
    uint32_t material_receipt_hash;
    uint32_t geometry_hash;
    /* QUERY_TEMP_PICST/_32cb_0804 may replace this IMG3 local palette only
     * with an authenticated c_light transaction.  When GRAPHICSSET dt07 is
     * present, TRANSLATE_PALETTE uses its exact 256-byte direct lookup before
     * the normal _0b36_037e light remap. */
    uint8_t palette_darkness;
    uint8_t palette_translation_field;
    uint32_t palette_translation_hash;
    uint32_t palette_light_receipt_hash;
    uint32_t palette_transform_hash;
    /* Towns U4 pixels address the active physical 16-colour palette. */
    uint8_t physical_palette_indices;
} DM2_V1_GdatSceneM11Command;

typedef struct {
    uint16_t rect_number;
    int16_t x;
    int16_t y;
    uint16_t width;
    uint16_t height;
} DM2_V1_GdatSceneBlitRect;

typedef struct {
    int valid;
    uint16_t floor_rect_number;
    uint16_t ceiling_rect_number;
    uint32_t table_hash;
    uint32_t floor_row_hash;
    uint32_t ceiling_row_hash;
} DM2_V1_GdatSceneQueryBlitRectReceipt;

typedef struct {
    int valid;
    uint8_t graphicsset;
    uint16_t scene_colorkey;
    uint16_t scene_flags;
    uint16_t ambient_light;
    uint16_t highest_light_level;
    uint16_t ambient_darkness;
    uint16_t trim_wall_d1;
    uint16_t trim_wall_d2;
    uint8_t trim_wall_d1_present;
    uint8_t trim_wall_d2_present;
    uint32_t command_hash;
    DM2_V1_GdatSceneM11Command commands[2];
    /* QUERY_BLIT_RECT's source-backed destinations, indexed like commands:
     * floor first, ceiling second. The viewport consumes ceiling then floor. */
    DM2_V1_GdatSceneBlitRect rects[2];
    /* Exact INTERFACE_GENERAL/0/dt04 program that resolved rects. M11 must
     * reject a plan that cannot retain this source receipt. */
    DM2_V1_GdatSceneQueryBlitRectReceipt query_blit_rect;
    uint32_t query_blit_rect_hash;
    /* c_gui_vp.cpp::DM2_DISPLAY_VIEWPORT submits ceiling (0x2bc) before
     * floor (0x2bd). Each IMG3 binds its own local palette immediately
     * before its source draw, so this order is part of the transaction. */
    uint8_t draw_order[2];
    uint32_t draw_order_hash;
} DM2_V1_GdatSceneM11CommandPlan;

/* skproject CHECK_RECOMPUTE_LIGHT consumes these GRAPHICSSET control words
 * with the selected scene transaction.  This receipt retains their exact
 * source identity for the M11 frame boundary; it never manufactures a light
 * level, palette, or weather state. */
typedef struct {
    int valid;
    uint8_t graphicsset;
    uint16_t ambient_light;
    uint16_t highest_light_level;
    uint16_t ambient_darkness;
    uint32_t scene_control_hash;
    uint32_t receipt_hash;
} DM2_V1_GdatSceneLightM11Receipt;

/* Exact terminal inputs to SKProject c_light.cpp::DM2_RECALC_LIGHT_LEVEL.
 * `base_light` is either the observed v1e0974 accumulator for a map whose
 * descriptor admitted dynamic light, or the source's fixed non-dynamic base
 * level. Callers must retain an authenticated raw-state hash; this API never
 * substitutes GRAPHICSSET fields for dynamic c_light state. */
typedef struct {
    int valid;
    uint8_t dynamic_map;
    uint8_t base_light;
    uint8_t darkness_offset;
    uint32_t source_state_hash;
} DM2_V1_CLightSourceState;

typedef struct {
    int valid;
    uint8_t graphicsset;
    uint8_t light_level;
    uint8_t dynamic_map;
    uint32_t scene_control_hash;
    uint32_t map_descriptor_hash;
    uint32_t source_state_hash;
    uint32_t receipt_hash;
} DM2_V1_CLightM11Receipt;

/* SKProject QUERY_BLIT_RECT obtains the ceiling and floor destinations from
 * INTERFACE_GENERAL/0/dt04/0 in that order. */
#define DM2_V1_GDAT_SCENE_FLOOR_RECT_NUMBER   701u
#define DM2_V1_GDAT_SCENE_CEILING_RECT_NUMBER 700u

/* skproject c_gui_vp: the active MapGraphicsStyle's control words and floor/
 * ceiling IMG3s form one transaction. Missing any source record emits no M11
 * scene command and never borrows another graphics set. */
int dm2_v1_gdat_scene_m11_command_plan_build(
    const DM2_V1_AssetLoader *loader, uint8_t graphicsset,
    DM2_V1_GdatSceneM11CommandPlan *out_plan);
int dm2_v1_gdat_scene_light_m11_receipt(
    const DM2_V1_GdatSceneM11CommandPlan *plan,
    DM2_V1_GdatSceneLightM11Receipt *out_receipt);
int dm2_v1_c_light_m11_receipt_build(
    const DM2_V1_GdatSceneLightM11Receipt *scene,
    const DM2_V1_CLightSourceState *source,
    DM2_V1_CLightM11Receipt *out_receipt);
/* A raw live c_light state is admissible only when its fixed/dynamic branch
 * agrees with the active G1 Map_definitions::Difficulty() receipt. */
int dm2_v1_c_light_m11_receipt_build_for_map(
    const DM2_V1_GdatSceneLightM11Receipt *scene,
    const DM2_V1_CLightMapDescriptorReceipt *map,
    const DM2_V1_CLightSourceState *source,
    DM2_V1_CLightM11Receipt *out_receipt);
/* SKProject c_gui_vp.cpp::DM2_DISPLAY_VIEWPORT stores
 * `glbLightLevel * 10` before local palette processing.  This exposes that
 * exact parameter only for a c_light result authenticated to this scene; it
 * neither translates nor darkens a palette itself. */
int dm2_v1_c_light_m11_palette_darkness(
    const DM2_V1_GdatSceneLightM11Receipt *scene,
    const DM2_V1_CLightM11Receipt *receipt,
    uint8_t *out_darkness);
/* SKProject _32cb_0804's stationary floor/ceiling branches use
 * _4976_4226[0/1] == 0, so their palette parameter is the authenticated
 * DISPLAY_VIEWPORT `glbLightLevel * 10` value unchanged. */
int dm2_v1_gdat_scene_m11_plane_palette_darkness(
    uint8_t field, uint8_t c_light_parameter, uint8_t *out_darkness);
/* _32cb_0804 changes floor/ceiling class 0/1 to 9/10 while the player is
 * moving. The original may therefore select a different GRAPHICSSET dt07
 * lookup even though the IMG3 field remains floor/ceiling. */
int dm2_v1_gdat_scene_m11_plane_translation_field(
    uint8_t field, int movement_active, uint8_t *out_field);
/* SKProject TRANSLATE_PALETTE: dt07 is a direct 256-entry byte lookup, not a
 * palette program.  The exact consumed 256-byte window is hash-bound. */
int dm2_v1_gdat_scene_m11_translate_palette(
    uint8_t *palette, uint32_t palette_count,
    const uint8_t *translation, size_t translation_size,
    uint32_t *out_translation_hash);
/* Refreshes only the presentation receipt after an authenticated palette
 * transform. command_hash remains the immutable G1/GDAT scene owner. */
int dm2_v1_gdat_scene_m11_command_plan_refresh_draw_order(
    DM2_V1_GdatSceneM11CommandPlan *plan);

/* The receipt hashes records 700/701 only. Plan construction retains this
 * receipt and admits their exact x=11/14 -> x=1 -> x=9 grammar slice. */
int dm2_v1_gdat_scene_query_blit_rect_receipt(
    const DM2_V1_AssetLoader *loader,
    DM2_V1_GdatSceneQueryBlitRectReceipt *out_receipt);
uint32_t dm2_v1_gdat_scene_query_blit_rect_hash(
    const DM2_V1_GdatSceneQueryBlitRectReceipt *receipt);
uint32_t dm2_v1_gdat_scene_m11_command_pixel_hash(
    const DM2_V1_GdatSceneM11Command *command);
uint32_t dm2_v1_gdat_scene_m11_command_geometry_hash(
    const DM2_V1_GdatSceneM11Command *command,
    const DM2_V1_GdatSceneBlitRect *rect);
int dm2_v1_gdat_scene_m11_command_plan_draw_order_valid(
    const DM2_V1_GdatSceneM11CommandPlan *plan);
void dm2_v1_gdat_scene_m11_command_plan_free(
    DM2_V1_GdatSceneM11CommandPlan *plan);

#endif

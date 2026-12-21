#ifndef FIRESTAFF_DM2_V1_GDAT_HUD_M11_COMMAND_H
#define FIRESTAFF_DM2_V1_GDAT_HUD_M11_COMMAND_H

/* Fail-closed original GDAT HUD command bridge for the M11 host. */

#include "dm2_v1_asset_loader.h"
#include "dm2_v1_viewport_renderer.h"

#include <stddef.h>
#include <stdint.h>

enum {
    DM2_V1_GDAT_HUD_M11_COMMAND_TOP_BAR = 1,
    DM2_V1_GDAT_HUD_M11_COMMAND_ACTION_STRIP,
    DM2_V1_GDAT_HUD_M11_COMMAND_GOLD_BOX,
    DM2_V1_GDAT_HUD_M11_COMMAND_ACTION_ICON,
    DM2_V1_GDAT_HUD_M11_COMMAND_PORTRAIT_PANEL,
    DM2_V1_GDAT_HUD_M11_COMMAND_CHAMPION_PORTRAIT,
    DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW,
    DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SQUAD_FILL,
    DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SQUAD_ICON,
    DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SQUAD_STATUS_ICON,
    DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SQUAD_FIGURE,
    DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_SELECTED_HERO_ICON,
    DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_ENCHANTMENT_AURA,
    DM2_V1_GDAT_HUD_M11_COMMAND_FMTOWNS_STATUS_PANE,
    DM2_V1_GDAT_HUD_M11_COMMAND_MAC_STATUS_PANE,
    DM2_V1_GDAT_HUD_M11_COMMAND_AMIGA_SQUAD_FIGURE
};

enum {
    DM2_V1_GDAT_HUD_M11_TOWNS_GRAY_OVERLAY = 0x01,
    DM2_V1_GDAT_HUD_M11_TOWNS_LEADER_ICON = 0x02,
    DM2_V1_GDAT_HUD_M11_TOWNS_MIRROR = 0x04,
    DM2_V1_GDAT_HUD_M11_TOWNS_FORMATION_FILL = 0x08,
    DM2_V1_GDAT_HUD_M11_TOWNS_COLOR_KEY_4 = 0x10,
    /* Kind-specific flag for the Towns squad figure's alternate four frames.
     * SKWINSPX QUERY_GDAT_SQUAD_ICON adds four when global invisibility is on. */
    DM2_V1_GDAT_HUD_M11_TOWNS_INVISIBLE_FIGURE = 0x01,
    DM2_V1_GDAT_HUD_M11_TOWNS_DIRECTION_MASK = 0x60,
    DM2_V1_GDAT_HUD_M11_TOWNS_DIRECTION_SHIFT = 5,
    /* Kind-specific flag for the selected-hero aura's source key. */
    DM2_V1_GDAT_HUD_M11_TOWNS_AURA_COLOR_KEY_12 = 0x80,
    DM2_V1_GDAT_HUD_M11_TOWNS_SELECTED_ICON_VARIANT = 0x80
};

/* Four Towns heroes can each contribute a formation fill, two icons,
 * figure and status pane, followed by the selected icon, aura and six arrows. */
#define DM2_V1_GDAT_HUD_M11_COMMAND_MAX 28
/* The static source family contains only the four surfaces whose exact
 * address is independently retained here. Hand/action backdrops are dynamic:
 * DRAW_HAND_ACTION_ICONS selects INTERFACE_GENERAL/4 fields 2..5 and
 * RECT_46..RECT_4d from live party placement, so they must never be folded
 * into this static plan. */
#define DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT 4
#define DM2_V1_GDAT_HUD_M11_STATIC_OUTDOOR_COMMAND_COUNT 3

typedef struct DM2_V1_GdatHudM11Command {
    int kind;
    int gdat_category;
    int gdat_index;
    int gdat_field;
    int viewport_gdat_index;
    DM2_V1_ViewportRect destination;
    uint16_t destination_rect_id;
    uint32_t destination_table_hash;
    uint8_t *pixels;
    int width;
    int height;
    DM2_ImageFormat format;
    uint8_t palette16[16];
    uint32_t raw_hash;
    uint32_t decoded_hash;
    uint32_t raw_byte_count;
    uint32_t palette_hash;
    uint16_t material_raw_index;
    const uint8_t *material_source_bytes;
    size_t material_source_byte_count;
    uint32_t material_receipt_hash;
    uint8_t source_state_flags;
    uint8_t source_transparency_key;
    uint8_t animation_direction;
    uint8_t animation_frame;
} DM2_V1_GdatHudM11Command;

typedef struct DM2_V1_GdatHudM11CommandPlan {
    int valid;
    int source_native_layout;
    int mac_native_layout;
    /* Amiga keeps the shared champion presentation, but draws movement
     * arrows from the native RECT_040..RECT_045 panel. */
    int amiga_native_move_arrows;
    /* DM2 source arrow panel state: base field range 14..24 while a
     * push/pull target is armed, with the selected arrow using field +1. */
    int source_push_pull_active;
    int source_push_pull_selected_arrow;
    int command_count;
    uint32_t command_hash;
    DM2_V1_GdatHudM11Command commands[DM2_V1_GDAT_HUD_M11_COMMAND_MAX];
} DM2_V1_GdatHudM11CommandPlan;

typedef struct {
    int valid;
    int hero_index;
    int relative_position;
    int draw_spell_icon;
    int spell_icon_field;
    int draw_status_icon;
    int status_icon_field;
    int draw_squad_figure;
    uint8_t squad_figure_direction;
    uint32_t squad_figure_rect_raw4_hash;
    DM2_V1_ViewportRect squad_figure_rect;
    uint16_t squad_figure_rect_id;
    int mirror_flip;
    uint32_t raw4_hash;
    DM2_V1_ViewportRect formation_rect;
    uint16_t formation_rect_id;
    DM2_V1_ViewportRect spell_icon_rect;
    uint16_t spell_icon_rect_id;
    DM2_V1_ViewportRect status_icon_rect;
    uint16_t status_icon_rect_id;
    int draw_selected_hero_icon;
    uint8_t selected_hero_direction;
    uint8_t selected_hero_variant;
    uint32_t selected_hero_rect_raw4_hash;
    DM2_V1_ViewportRect selected_hero_rect;
    uint16_t selected_hero_rect_id;
    int draw_enchantment_aura;
    uint8_t enchantment_aura_id;
    uint8_t enchantment_aura_direction;
    uint8_t enchantment_aura_tick_frame;
    DM2_V1_ViewportRect enchantment_aura_rect;
    uint16_t enchantment_aura_rect_id;
    uint32_t enchantment_aura_rect_raw4_hash;
    int status_pane_field;
    uint32_t status_pane_rect_raw4_hash;
    DM2_V1_ViewportRect status_pane_rect;
    uint16_t status_pane_rect_id;
} DM2_V1_GdatHudTownsSquadSlot;

typedef struct {
    int valid;
    int no_draw;
    uint8_t category;
    uint8_t index;
    uint8_t field;
    uint32_t decoded_hash;
    uint32_t palette_hash;
    uint16_t destination_rect_id;
    uint32_t destination_hash;
    uint32_t identity_hash;
} DM2_V1_GdatHudSummaryM11Receipt;

typedef struct {
    int valid;
    int no_draw;
    uint16_t scale_x;
    uint16_t scale_y;
    uint16_t destination_rect_id;
    uint32_t summary_identity_hash;
    uint32_t destination_hash;
    uint32_t identity_hash;
} DM2_V1_GdatHudPicstTransformReceipt;

typedef struct {
    int valid;
    int drawn;
    uint16_t destination_rect_id;
    uint16_t width;
    uint16_t height;
    uint32_t decoded_hash;
    uint32_t palette_hash;
    uint32_t summary_identity_hash;
    uint32_t transform_identity_hash;
    uint32_t destination_hash;
    uint32_t identity_hash;
} DM2_V1_GdatHudPicstDrawReceipt;

/* Builds the HUD image family from a verified original GRAPHICS.DAT. Every
 * command carries decoded source pixels, its local palette, exact GDAT address,
 * and M11 destination. A missing, malformed, or non-local-palette material
 * rejects the entire plan. When is_outdoor is non-zero the right-side portrait
 * panel is omitted because DM2 outdoor mode does not draw it. */
int dm2_v1_gdat_hud_m11_command_plan_build(
    const DM2_V1_AssetLoader *loader,
    int is_outdoor,
    DM2_V1_GdatHudM11CommandPlan *out_plan);

/* Extends the same verified HUD family with 0..4 occupied party portraits.
 * A missing CHAMPIONS/HeroType/0 image follows SKProject's exact
 * MISCELLANEOUS/254/IMG/254 source-default image; every other absent or malformed
 * material rejects the plan rather than replacing it with a coloured slot. */
int dm2_v1_gdat_hud_m11_command_plan_build_for_party(
    const DM2_V1_AssetLoader *loader,
    const DM2_V1_HudPartyState *party,
    DM2_V1_GdatHudM11CommandPlan *out_plan);
int dm2_v1_gdat_hud_m11_command_plan_replace_asset(
    const DM2_V1_AssetLoader *loader,
    DM2_V1_GdatHudM11CommandPlan *plan,
    int kind,
    int category,
    int index,
    int field,
    const DM2_V1_ViewportRect *destination,
    uint16_t destination_rect_id,
    uint32_t destination_table_hash);
int dm2_v1_gdat_hud_m11_command_plan_build_fmtowns_squad(
    const DM2_V1_AssetLoader *loader,
    const DM2_V1_HudPartyState *party,
    const DM2_V1_GdatHudTownsSquadSlot slots[DM2_V1_HUD_CHAMPION_SLOT_COUNT],
    DM2_V1_GdatHudM11CommandPlan *out_plan);
int dm2_v1_gdat_hud_m11_command_plan_build_mac_move_arrows(
    const DM2_V1_AssetLoader *loader,
    const DM2_V1_ViewportRect destinations[6],
    DM2_V1_GdatHudM11CommandPlan *out_plan);
int dm2_v1_gdat_hud_m11_command_plan_build_source_move_arrows(
    const DM2_V1_AssetLoader *loader,
    const DM2_V1_ViewportRect destinations[6],
    DM2_V1_GdatHudM11CommandPlan *out_plan);
int dm2_v1_gdat_hud_m11_command_plan_set_push_pull_state(
    const DM2_V1_AssetLoader *loader,
    DM2_V1_GdatHudM11CommandPlan *plan,
    int active,
    int selected_arrow);
int dm2_v1_gdat_hud_m11_command_plan_append_amiga_squad_figure(
    const DM2_V1_AssetLoader *loader,
    DM2_V1_GdatHudM11CommandPlan *plan,
    int hero_index,
    int relative_position,
    int figure_direction,
    int invisible,
    const DM2_V1_ViewportRect *destination,
    uint32_t destination_table_hash);

int dm2_v1_gdat_hud_m11_command_plan_append_amiga_status_panes(
    const DM2_V1_AssetLoader *loader,
    DM2_V1_GdatHudM11CommandPlan *plan,
    const DM2_V1_HudPartyState *party,
    const DM2_V1_ViewportRect status_pane_destinations[4],
    uint32_t status_pane_table_hash);
int dm2_v1_gdat_hud_m11_command_plan_build_mac_native(
    const DM2_V1_AssetLoader *loader,
    const DM2_V1_ViewportRect arrow_destinations[6],
    const DM2_V1_HudPartyState *party,
    const DM2_V1_ViewportRect portrait_destinations[4],
    uint32_t portrait_table_hash,
    const DM2_V1_ViewportRect status_pane_destinations[4],
    uint32_t status_pane_table_hash,
    DM2_V1_GdatHudM11CommandPlan *out_plan);
int dm2_v1_gdat_hud_m11_command_plan_build_source_native(
    const DM2_V1_AssetLoader *loader,
    const DM2_V1_ViewportRect arrow_destinations[6],
    const DM2_V1_HudPartyState *party,
    int selected_inventory_portrait_only,
    const DM2_V1_ViewportRect portrait_destinations[4],
    uint32_t portrait_table_hash,
    const DM2_V1_ViewportRect status_pane_destinations[4],
    uint32_t status_pane_table_hash,
    DM2_V1_GdatHudM11CommandPlan *out_plan);

/* Binds original INTERFACE_GENERAL/0/dt04 portrait rectangles
 * (RECT_173..RECT_176) to occupied portraits in squad order. */
int dm2_v1_gdat_hud_m11_command_plan_bind_portrait_destinations(
    DM2_V1_GdatHudM11CommandPlan *plan,
    const DM2_V1_HudPartyState *party,
    const DM2_V1_ViewportRect portrait_destinations[4],
    uint32_t source_table_hash);
uint32_t dm2_v1_gdat_hud_m11_command_pixel_hash(
    const DM2_V1_GdatHudM11Command *command);
uint32_t dm2_v1_gdat_hud_m11_command_plan_hash(
    const DM2_V1_GdatHudM11CommandPlan *plan);

void dm2_v1_gdat_hud_m11_command_plan_free(
    DM2_V1_GdatHudM11CommandPlan *plan);
int dm2_v1_gdat_hud_summary_m11_receipt(
    const DM2_V1_GdatHudM11CommandPlan *plan, int vb_144, int field,
    DM2_V1_GdatHudSummaryM11Receipt *out_receipt);
int dm2_v1_gdat_hud_picst_transform_receipt(
    const DM2_V1_GdatHudSummaryM11Receipt *summary, int source_value,
    DM2_V1_GdatHudPicstTransformReceipt *out_receipt);

/* Draws only the c_gui_draw.cpp:926-942 SUMMARY_IMAGE branch after its
 * authenticated QUERY_PICST_IT receipt. The caller owns the indexed target;
 * partial/unknown clipping and every other transform branch are rejected. */
int dm2_v1_gdat_hud_picst_draw_indexed(
    const DM2_V1_GdatHudM11CommandPlan *plan,
    const DM2_V1_GdatHudSummaryM11Receipt *summary,
    const DM2_V1_GdatHudPicstTransformReceipt *transform,
    int vb_144,
    int field,
    uint8_t *target_pixels,
    int target_width,
    int target_height,
    uint8_t out_palette16[16],
    DM2_V1_GdatHudPicstDrawReceipt *out_receipt);

#endif

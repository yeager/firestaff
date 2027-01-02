#ifndef FIRESTAFF_M11_GAME_VIEW_H
#define FIRESTAFF_M11_GAME_VIEW_H

#include "dm1_modern_effects.h"
#include "csb_v1_inscription_presentation.h"
#include "dm1_pc34_c71_native_timeline.h"
#include "dm1_pc34_c72_native_timeline.h"
#include "dm1_pc34_c73_c74_native_timeline.h"

#include "dm1_v1_champion_needs_pc34_compat.h"
#include "dm1_v22_real_art_runtime_gate_pc34.h"
#include "dm1_v1_action_list_pc34_compat.h"
#include "dm1_v1_hoc_presented_frame_consumer_pc34_compat.h"
#include "dm1_v1_center_door_render_pc34_compat.h"
#include "dm1_v1_fmtowns_entrance_viewport.h"
#include "src/dm1/dm1_v1_fmtowns_f0115_d0c_items.h"
#include "dm1_v1_inscription_host_material_pc34_compat.h"
#include "dm1_v1_projectile_explosion_render_pc34_compat.h"
#include "dm1_v1_wall_ornament_pc34_compat.h"
#include "dm1_v1_current_map_f0173_f0174_pc34_compat.h"
#include "dm1_v1_spell_casting_pc34_compat.h"

#include "m11_dm1_raw_keyboard.h"
#include "dm1_v1_source_input_runtime_pc34_compat.h"

#include <stddef.h>
#include <stdint.h>
#include "menu_startup_m12.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#include "dm1_v1_giggler_inventory_runtime_pc34_compat.h"
#include "session_timer_runtime.h"
#include "memory_magic_pc34_compat.h"
#include "asset_loader_m11.h"
#include "audio_sdl_m11.h"
#include "font_m11.h"
#include "dm1_v1_iigs_installation.h"
#include "dm1_v1_iigs_audio.h"
#include "dm2_v1_message_line.h"
#include "nexus_v1_dungeon.h"
#include "nexus_v1_retail_title_menu.h"
#include "nexus_v1_hud_hit_rects.h"
#include "nexus_v1_light_runtime.h"
#include "dm1_v1_vblank_timing.h"
#include "dm1_v1_text_message_pc34_compat.h"
#include "dm1_v1_save_load.h"
#include "dm1_v1_movement_pipeline_pc34_compat.h"
#include "dm1_v1_live_action_effects_pc34_compat.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include "dm1_v1_champion_status_layout_pc34_compat.h"
#include "dm1_v1_graphic_ids_pc34_compat.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include "dm1_v1_inventory_slot_placement_pc34_compat.h"
#include "dm1_v1_layout_zones_pc34_compat.h"
#include "dm1_v1_dialog_layout_pc34_compat.h"
#include "dm1_v1_endgame_layout_pc34_compat.h"
#include "dm1_v1_endgame_presentation_pc34_compat.h"
#include "dialog_frontend_pc34_compat.h"
#include "firestaff/dm1/v1/box_action_area_pc34_compat.h"
#include "firestaff/dm1/v1/box_spell_area_pc34_compat.h"
#include "dm1_v2_camera_controller_pc34.h"
#include "firestaff_retroachievements.h"
#include "firestaff/dm1/v1/resurrection_rename_ui_gate_pc34_compat.h"
#include "firestaff/dm1/v1/startup_sequence_pc34_compat.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_live_irq_source.h"
#include "theron_v1_host_irq_queue.h"
#include "theron_v1_runtime_admission.h"
#include "theron_v1_track02_campaign_media_discovery.h"
#include "theron_v1_track02_loader_trace_replay_consistency.h"
#include "theron_v1_track02_sector_record_admission.h"
#include "theron_v1_track02_sector_record_corpus_discovery.h"
#include "theron_v1_track02_level_object_descriptor_capture_intake.h"
#include "theron_v1_track02_descriptor_bitmap_palette_capture_intake.h"
#include "theron_v1_track02_dungeon_handoff_capture_plan_admission.h"
#include "theron_v1_track02_live_loader_route_admission.h"
#include "theron_v1_track02_g8_fifo_capture_binding.h"
#include "csb_v1_boot.h"
#include "csb_v1_fmtowns_anm.h"
#include "csb_v1_fmtowns_swoosh.h"
#include "csb_v1_fmtowns_game.h"
#include "csb_v1_fmtowns_switch.h"
#include "csb_v1_fmtowns_utility_render.h"
#include "dm2_v1_fmtowns_anim_stream.h"
#include "csb_v1_atari_st_animation_assets.h"
#include "csb_v1_atari_st_vblank.h"
#include "csb_v1_amiga_enda_runtime.h"
#include "csb_v1_f0128_entrance_runtime_consumer_pc34_compat.h"
#include "csb_v1_startup_entrance_f0128_m11_handoff_pc34_compat.h"
#include "csb_v1_csbwin_dsa_runtime_admission_pc34_compat.h"
#include "csb_v1_startup_runtime_coupling_adapter_pc34_compat.h"
#include "dm1_v1_f0740_f0743_music_source_pc34_compat.h"
#include "dm1_v1_fmtowns_startup.h"
#include "m11_dm2_mve_presenter.h"
#include "dm2_v1_mac_movie_decoder.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef FIRESTAFF_M11_GAME_VIEW_PROBE_PRIVATE_HELPERS
/*
 * Legacy M11 probe spellings.  The production input and layout paths use
 * the DM1_V1_* names directly; retaining these aliases keeps the independent
 * source-lock probes tied to those same values instead of duplicating them.
 */
#define M11_DM1_MOUSE_MASK_LEFT DM1_V1_MOUSE_MASK_LEFT_PC34
#define M11_DM1_MOUSE_MASK_RIGHT DM1_V1_MOUSE_MASK_RIGHT_PC34
#define M11_DM1_MOUSE_LIST_INVENTORY DM1_V1_MOUSE_LIST_INVENTORY_PC34
#define M11_DM1_MOUSE_LIST_INTERFACE DM1_V1_MOUSE_LIST_INTERFACE_PC34
#define M11_DM1_MOUSE_LIST_MOVEMENT DM1_V1_MOUSE_LIST_MOVEMENT_PC34
#define M11_DM1_MOUSE_LIST_PANEL_CHEST DM1_V1_MOUSE_LIST_PANEL_CHEST_PC34
#define M11_DM1_MOUSE_SPACE_VIEWPORT DM1_V1_MOUSE_SPACE_VIEWPORT_PC34
#define M11_DM1_MOUSE_SPACE_SCREEN DM1_V1_MOUSE_SPACE_SCREEN_PC34
#define M11_DM1_MOUSE_SPACE_NONE DM1_V1_MOUSE_SPACE_NONE_PC34
#define M11_GameView_SetV1LeaderHandObject \
    DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat
#define M11_GameView_ClearV1LeaderHandObject \
    DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat
#define M11_GameView_GetV1LeaderHandThing \
    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat
#define M11_GameView_GetV1LeaderHandObjectIconIndex \
    DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat
#define M11_GameView_GetV1LeaderHandObjectName \
    DM1_V1_M11Runtime_GetLeaderHandObjectNamePc34Compat
#define M11_GameView_GetV1InventorySlotIconIndex \
    DM1_V1_M11Runtime_GetInventorySlotIconIndexPc34Compat
#define M11_GameView_DecodeV1InventoryActionHandScrollText \
    DM1_V1_M11Runtime_DecodeInventoryActionHandScrollTextPc34Compat
#define M11_GameView_OpenV1ActionHandChest \
    DM1_V1_M11Runtime_OpenActionHandChestPc34Compat
#define M11_GameView_GetV1OpenChestThing \
    DM1_V1_M11Runtime_GetOpenChestThingPc34Compat
#define M11_GameView_CloseV1OpenChest \
    DM1_V1_M11Runtime_CloseOpenChestPc34Compat

static inline int M11_GameView_GetV1ChampionSmallDamageGraphicId(void) {
    return dm1_v1_graphic_champion_damage_small_pc34();
}

/* Geometry probes consume the same source-owned physical rectangles that
 * F0387/F0394 blit.  Click zones remain separate C011/C013 facts. */
static inline int M11_GameView_GetV1ActionAreaZone(
    int *outX, int *outY, int *outW, int *outH) {
    DM1_V1_ActionAreaRectPc34 rect = dm1_v1_action_area_rect_pc34();
    if (outX) *outX = rect.x;
    if (outY) *outY = rect.y;
    if (outW) *outW = rect.w;
    if (outH) *outH = rect.h;
    return rect.w > 0 && rect.h > 0;
}

static inline int M11_GameView_GetV1ActionMenuGraphicZone(
    int rows, int *outX, int *outY, int *outW, int *outH) {
    DM1_V1_ActionAreaRectPc34 rect = dm1_v1_action_menu_graphic_rect_pc34(rows);
    if (outX) *outX = rect.x;
    if (outY) *outY = rect.y;
    if (outW) *outW = rect.w;
    if (outH) *outH = rect.h;
    return rect.w > 0 && rect.h > 0;
}

static inline int M11_GameView_GetV1ActionResultZoneId(void) {
    return dm1_v1_action_result_zone_id_pc34();
}

static inline int M11_GameView_GetV1ActionResultZone(
    int *outX, int *outY, int *outW, int *outH) {
    DM1_V1_ActionAreaRectPc34 rect = dm1_v1_action_result_rect_pc34();
    if (outX) *outX = rect.x;
    if (outY) *outY = rect.y;
    if (outW) *outW = rect.w;
    if (outH) *outH = rect.h;
    return rect.w > 0 && rect.h > 0;
}

static inline int M11_GameView_GetV1ActionPassZoneId(void) {
    return dm1_v1_action_pass_zone_id_pc34();
}

static inline int M11_GameView_GetV1ActionPassZone(
    int *outX, int *outY, int *outW, int *outH) {
    DM1_V1_ActionAreaRectPc34 rect = dm1_v1_action_pass_rect_pc34();
    if (outX) *outX = rect.x;
    if (outY) *outY = rect.y;
    if (outW) *outW = rect.w;
    if (outH) *outH = rect.h;
    return rect.w > 0 && rect.h > 0;
}

static inline int M11_GameView_GetV1SpellAreaZoneId(void) {
    return DM1_V1_SPELL_AREA_ZONE_ID_PC34;
}

static inline int M11_GameView_GetV1SpellAreaZone(
    int *outX, int *outY, int *outW, int *outH) {
    DM1_V1_SpellAreaRectPc34 rect = dm1_v1_spell_area_graphic_rect_pc34();
    if (outX) *outX = rect.x;
    if (outY) *outY = rect.y;
    if (outW) *outW = rect.w;
    if (outH) *outH = rect.h;
    return rect.w > 0 && rect.h > 0;
}

static inline int M11_GameView_GetV1SpellAreaBackgroundGraphicId(void) {
    return DM1_V1_SPELL_AREA_BACKGROUND_GRAPHIC_ID_PC34;
}

static inline int M11_GameView_GetV1SpellAreaLinesGraphicId(void) {
    return DM1_V1_SPELL_AREA_LINES_GRAPHIC_ID_PC34;
}

static inline int M11_GameView_GetV1SpellCasterPanelZoneId(void) {
    return DM1_V1_SPELL_CASTER_PANEL_ZONE_ID_PC34;
}

static inline int M11_GameView_GetV1SpellCasterPanelZone(
    int *outX, int *outY, int *outW, int *outH) {
    DM1_V1_SpellAreaRectPc34 rect = dm1_v1_spell_caster_panel_rect_pc34();
    if (outX) *outX = rect.x;
    if (outY) *outY = rect.y;
    if (outW) *outW = rect.w;
    if (outH) *outH = rect.h;
    return rect.w > 0 && rect.h > 0;
}

static inline int M11_GameView_GetV1SpellCasterTabZoneId(void) {
    return DM1_V1_SPELL_CASTER_TAB_ZONE_ID_PC34;
}

static inline int M11_GameView_GetV1SpellCasterTabZone(
    int *outX, int *outY, int *outW, int *outH) {
    DM1_V1_SpellAreaRectPc34 rect = dm1_v1_spell_caster_tab_rect_pc34();
    if (outX) *outX = rect.x;
    if (outY) *outY = rect.y;
    if (outW) *outW = rect.w;
    if (outH) *outH = rect.h;
    return rect.w > 0 && rect.h > 0;
}

static inline int M11_GameView_GetV1SpellAvailableSymbolParentZoneId(int index) {
    return dm1_v1_spell_available_symbol_parent_zone_id_pc34(index);
}

static inline int M11_GameView_GetV1SpellAvailableSymbolZoneId(int index) {
    return dm1_v1_spell_available_symbol_zone_id_pc34(index);
}

static inline int M11_GameView_GetV1SpellChampionSymbolZoneId(int index) {
    return dm1_v1_spell_champion_symbol_zone_id_pc34(index);
}

static inline int M11_GameView_GetV1SpellCastZoneId(void) {
    return DM1_V1_SPELL_AREA_CAST_ZONE_ID_PC34;
}

static inline int M11_GameView_GetV1SpellRecantZoneId(void) {
    return DM1_V1_SPELL_AREA_RECANT_ZONE_ID_PC34;
}

static inline int M11_GameView_GetV1ChampionBigDamageGraphicId(void) {
    return dm1_v1_graphic_champion_damage_big_pc34();
}

static inline int M11_GameView_GetV1ChampionPortraitGraphicId(void) {
    return dm1_v1_graphic_champion_portraits_pc34();
}

static inline int M11_GameView_GetV1ObjectIconSourceZone(
    int iconIndex, int* outGraphic, int* outX, int* outY, int* outW,
    int* outH) {
    DM1_V1_ObjectIconSourceZonePc34 zone;
    if (!outGraphic || !outX || !outY || !outW || !outH ||
        !dm1_v1_object_icon_source_zone_pc34(iconIndex, &zone)) return 0;
    *outGraphic = zone.graphic_index;
    *outX = zone.x; *outY = zone.y; *outW = zone.w; *outH = zone.h;
    return 1;
}

static inline int M11_GameView_GetF0115C2500C2900Row(
    int relForward, int relSide) {
    return dm1_viewport_3d_f0115_c2500_c2900_row(relForward, relSide);
}

static inline int M11_GameView_GetC2500ObjectRawZonePoint(
    int rowIndex, int relativeCell, int* outX, int* outY) {
    return dm1_viewport_3d_c2500_object_raw_zone_point(
        rowIndex, relativeCell, outX, outY);
}

int M11_GameView_GetV1StatusHandSlotBoxZone(
    int championSlot, int handIndex, int* outX, int* outY, int* outW,
    int* outH);

static inline int M11_GameView_GetV1StatusHandIconZone(
    int championSlot, int handIndex, int* outX, int* outY, int* outW,
    int* outH) {
    DM1_V1_ChampionStatusRectPc34 rect;
    if (!outX || !outY || !outW || !outH ||
        !dm1_v1_champion_status_hand_icon_rect_pc34(
            championSlot, handIndex, &rect)) return 0;
    *outX = rect.x; *outY = rect.y; *outW = rect.w; *outH = rect.h;
    return 1;
}

static inline int M11_GameView_GetV1InventorySourceSlotBoxZone(
    int sourceSlotBoxIndex, int* outX, int* outY, int* outW, int* outH) {
    DM1_V1_InventorySlotBoxZonePc34 zone;
    if (!outX || !outY || !outW || !outH ||
        !dm1_v1_inventory_source_slot_box_zone_pc34(
            sourceSlotBoxIndex, &zone)) {
        return 0;
    }
    *outX = zone.x; *outY = zone.y; *outW = zone.w; *outH = zone.h;
    return 1;
}

static inline int M11_GameView_GetV1InventorySourceSlotBoxZoneCount(void) {
    return dm1_v1_inventory_source_slot_box_zone_count_pc34();
}

static inline int M11_GameView_GetV1InventoryBackpackSlotZone(
    int backpackOrdinal, int* outX, int* outY, int* outW, int* outH) {
    DM1_V1_InventorySlotBoxZonePc34 zone;
    if (!outX || !outY || !outW || !outH ||
        !dm1_v1_inventory_backpack_slot_zone_pc34(backpackOrdinal, &zone)) {
        return 0;
    }
    *outX = zone.x;
    *outY = zone.y;
    *outW = zone.w;
    *outH = zone.h;
    return 1;
}

static inline int M11_GameView_GetV1InventoryPanelZone(
    int* outX, int* outY, int* outW, int* outH) {
    DM1_V1_LayoutZoneRectPc34 rect;
    if (!outX || !outY || !outW || !outH) return 0;
    rect = dm1_v1_inventory_panel_rect_pc34();
    if (rect.w <= 0 || rect.h <= 0) return 0;
    *outX = rect.x; *outY = rect.y; *outW = rect.w; *outH = rect.h;
    return 1;
}

/* Test-facing adapters retained over the source-owned DM1 helpers.  These
 * expose no M11-local geometry: ReDMCSB PANEL.C uses C023/C025, C503 and
 * C537..C544 through the PC34 compatibility tables. */
static inline int M11_GameView_GetV1OpenScrollPanelGraphicId(void) {
    return dm1_v1_graphic_panel_open_scroll_pc34();
}

static inline int M11_GameView_GetV1ChestSlotBoxZoneCount(void) {
    return dm1_v1_inventory_chest_slot_box_zone_count_pc34();
}

static inline int M11_GameView_GetV1ChestSlotBoxZoneId(int chestOrdinal) {
    return dm1_v1_inventory_chest_slot_box_zone_id_pc34(chestOrdinal);
}

static inline int M11_GameView_GetV1ChestSlotBoxZone(
    int chestOrdinal, int* outX, int* outY, int* outW, int* outH) {
    DM1_V1_InventorySlotBoxZonePc34 zone;
    if (!outX || !outY || !outW || !outH ||
        !dm1_v1_inventory_chest_slot_box_zone_pc34(chestOrdinal, &zone)) {
        return 0;
    }
    *outX = zone.x; *outY = zone.y; *outW = zone.w; *outH = zone.h;
    return 1;
}

static inline int M11_GameView_GetV1ArrowOrEyeZone(
    int* outX, int* outY, int* outW, int* outH) {
    DM1_V1_LayoutZoneRectPc34 rect;
    if (!outX || !outY || !outW || !outH) return 0;
    rect = dm1_v1_arrow_or_eye_rect_pc34();
    if (rect.w <= 0 || rect.h <= 0) return 0;
    *outX = rect.x; *outY = rect.y; *outW = rect.w; *outH = rect.h;
    return 1;
}

/* ReDMCSB: DUNVIEW.C inventory-view backdrop is the viewport rectangle.
 * Keep the legacy probe export source-owned by the DM1 layout helper. */
static inline int M11_GameView_GetV1InventoryBackdropZone(
    int* outX, int* outY, int* outW, int* outH) {
    DM1_V1_LayoutZoneRectPc34 rect;
    if (!outX || !outY || !outW || !outH) return 0;
    rect = dm1_v1_inventory_backdrop_rect_pc34();
    if (rect.w <= 0 || rect.h <= 0) return 0;
    *outX = rect.x; *outY = rect.y; *outW = rect.w; *outH = rect.h;
    return 1;
}

static inline int M11_GameView_GetV1MouseCommandForPoint(
    int mouseInputList, int screenX, int screenY, int buttonMask,
    int* outCoordinateSpace, int* outZoneId) {
    return DM1_V1_MouseRoutes_CommandForScreenPointPc34Compat(
        mouseInputList, screenX, screenY, buttonMask, outCoordinateSpace,
        outZoneId);
}

int M11_GameView_GetV1EndgameTheEndZone(
    int* outX, int* outY, int* outW, int* outH);
int M11_GameView_GetV1EndgameRestartBox(
    int inner, int* outX, int* outY, int* outW, int* outH);
int M11_GameView_GetV1EndgameQuitBox(
    int inner, int* outX, int* outY, int* outW, int* outH);

static inline int M11_GameView_GetV1EndgameChampionMirrorZone(
    int slot, int* outX, int* outY, int* outW, int* outH) {
    DM1_V1_EndgameRectPc34 rect;
    if (!outX || !outY || !outW || !outH ||
        !dm1_v1_endgame_champion_mirror_rect_pc34(slot, &rect)) return 0;
    *outX = rect.x; *outY = rect.y; *outW = rect.w; *outH = rect.h;
    return 1;
}

static inline int M11_GameView_GetV1EndgameChampionPortraitZone(
    int slot, int* outX, int* outY, int* outW, int* outH) {
    DM1_V1_EndgameRectPc34 rect;
    if (!outX || !outY || !outW || !outH ||
        !dm1_v1_endgame_champion_portrait_rect_pc34(slot, &rect)) return 0;
    *outX = rect.x; *outY = rect.y; *outW = rect.w; *outH = rect.h;
    return 1;
}

static inline int M11_GameView_GetV1DamageIndicatorZoneId(int championSlot) {
    return dm1_v1_champion_damage_indicator_zone_id_pc34(championSlot);
}

static inline int M11_GameView_GetV1InventoryDamageIndicatorZoneId(
    int championSlot) {
    return dm1_v1_champion_inventory_damage_indicator_zone_id_pc34(
        championSlot);
}

static inline int M11_GameView_GetV1DamageIndicatorZone(
    int championSlot, int indicatorW, int indicatorH, int* outX, int* outY,
    int* outW, int* outH) {
    DM1_V1_ChampionStatusRectPc34 rect;
    if (!outX || !outY || !outW || !outH ||
        !dm1_v1_champion_damage_indicator_rect_pc34(
            championSlot, indicatorW, indicatorH, &rect)) return 0;
    *outX = rect.x; *outY = rect.y; *outW = rect.w; *outH = rect.h;
    return 1;
}

static inline int M11_GameView_GetV1InventoryDamageIndicatorZone(
    int championSlot, int indicatorW, int indicatorH, int* outX, int* outY,
    int* outW, int* outH) {
    DM1_V1_ChampionStatusRectPc34 rect;
    if (!outX || !outY || !outW || !outH ||
        !dm1_v1_champion_inventory_damage_indicator_rect_pc34(
            championSlot, indicatorW, indicatorH, &rect)) return 0;
    *outX = rect.x; *outY = rect.y; *outW = rect.w; *outH = rect.h;
    return 1;
}

static inline int M11_GameView_GetV1MessageAreaZone(
    int* outX, int* outY, int* outW, int* outH) {
    if (!outX || !outY || !outW || !outH) return 0;
    *outX = 0; *outY = 173; *outW = 320; *outH = 27;
    return 1;
}

static inline int M11_GameView_GetV1DialogChoiceTextZone(
    int choiceCount, int choiceIndex, int* outX, int* outY, int* outW,
    int* outH) {
    DM1_V1_DialogRectPc34 rect;
    if (!outX || !outY || !outW || !outH || choiceIndex < 0 ||
        !dm1_v1_dialog_choice_text_rect_pc34(choiceCount, choiceIndex,
                                              &rect)) return 0;
    *outX = rect.x; *outY = rect.y; *outW = rect.w; *outH = rect.h;
    return 1;
}

static inline int M11_GameView_GetV1DialogChoiceHitZone(
    int choiceCount, int choiceIndex, int* outX, int* outY, int* outW,
    int* outH) {
    DM1_V1_DialogRectPc34 rect;
    if (!outX || !outY || !outW || !outH || choiceIndex < 0 ||
        !dm1_v1_dialog_choice_hit_rect_pc34(choiceCount, choiceIndex,
                                             &rect)) return 0;
    *outX = rect.x; *outY = rect.y; *outW = rect.w; *outH = rect.h;
    return 1;
}
#endif

enum {
    M11_GAME_VIEW_PATH_CAPACITY = 512,
    M11_ENDGAME_F0445_REPLAY_CAPACITY = 64,
    M11_THERON_STARTUP_RENDER_ROW_CAPACITY = 80,
    M11_THERON_STARTUP_LAYOUT_LABEL_CAPACITY = 48
};

#define M11_DM1_SOURCE_HOLD_PROVIDER_PC34_COMPAT 1
#define M11_DM1_SOURCE_HOLD_CLOCK_PROVIDER_PC34_COMPAT 1

/* IO.C F0706 reads current driver state at command consumption. This
 * borrowed provider must outlive the View binding; it never mutates the View.
 * buttons uses the original RIGHT=1, LEFT=2 convention. */
struct M11_Dm1CurrentMouseState { int x, y, buttons; };
struct M11_Dm1CurrentMouseProvider {
    int (*readCurrent)(void *user, struct M11_Dm1CurrentMouseState *out);
    void *user;
};
/* Borrowed monotonic host clock, separate from mouse/inventory/sound.
 * Bound per View lifetime; readNowMs is const with respect to game state. */
struct M11_Dm1SourceHoldClockProvider {
    int (*readNowMs)(void *user, uint64_t *out);
    void *user;
};
enum M11_Dm1PanelOwner {
    M11_DM1_PANEL_NONE = 0, M11_DM1_PANEL_FOOD = 1,
    M11_DM1_PANEL_CHEST = 2, M11_DM1_PANEL_SCROLL = 3,
    M11_DM1_PANEL_CANDIDATE = 4, M11_DM1_PANEL_OBJECT = 5,
    M11_DM1_PANEL_STATISTICS = 6
};

typedef enum {
    M11_THERON_STARTUP_ELEMENT_TITLE = 1,
    M11_THERON_STARTUP_ELEMENT_CHAPTER,
    M11_THERON_STARTUP_ELEMENT_CONTINUE,
    M11_THERON_STARTUP_ELEMENT_STAGE,
    M11_THERON_STARTUP_ELEMENT_MIRROR,
    M11_THERON_STARTUP_ELEMENT_FORCEFIELD
} M11_TheronStartupElementKind;

typedef struct {
    M11_TheronStartupElementKind kind;
    int phase;
    int cursor;
    int enabled;
    int selected;
    int dungeonId;
    int mirrorIndex;
    int selectedOrder;
    int portraitIndex; /* Theron startup mirror/champion portrait ordinal, -1 when absent. */
    int primaryClass;  /* Theron_ChampionClass for mirror rows, -1 when absent. */
    int saveKind; /* 0=none, 1=TQSV, 2=SRM */
    int saveSlot;
    int x;
    int y;
    int w;
    int h;
    char label[M11_THERON_STARTUP_LAYOUT_LABEL_CAPACITY];
    char decodedName[16];
    char decodedTitle[32];
} M11_TheronStartupElement;

typedef enum {
    M11_GAME_INPUT_IGNORED = 0,
    M11_GAME_INPUT_REDRAW = 1,
    M11_GAME_INPUT_RETURN_TO_MENU = 2,
    M11_GAME_INPUT_RESTART_GAME = 3
} M11_GameInputResult;

typedef enum {
    M11_CSB_FMTOWNS_UTILITY_TEXT_KEY_BACKSPACE = 1,
    M11_CSB_FMTOWNS_UTILITY_TEXT_KEY_CLEAR,
    M11_CSB_FMTOWNS_UTILITY_TEXT_KEY_LEFT,
    M11_CSB_FMTOWNS_UTILITY_TEXT_KEY_RIGHT,
    M11_CSB_FMTOWNS_UTILITY_TEXT_KEY_HOME,
    M11_CSB_FMTOWNS_UTILITY_TEXT_KEY_END,
    M11_CSB_FMTOWNS_UTILITY_TEXT_KEY_UP,
    M11_CSB_FMTOWNS_UTILITY_TEXT_KEY_DOWN,
    M11_CSB_FMTOWNS_UTILITY_TEXT_KEY_PAGE_UP,
    M11_CSB_FMTOWNS_UTILITY_TEXT_KEY_PAGE_DOWN
} M11_CsbFmtownsUtilityTextKey;

typedef enum {
    M11_ENDGAME_F0445_EVENT_NONE = 0,
    M11_ENDGAME_F0445_EVENT_SETUP = 1,
    M11_ENDGAME_F0445_EVENT_FIREBALL_BURST = 2,
    M11_ENDGAME_F0445_EVENT_LORD_ORDER = 3,
    M11_ENDGAME_F0445_EVENT_HARM_BURST = 4,
    M11_ENDGAME_F0445_EVENT_CHAOS_ORDER_SWITCH = 5,
    M11_ENDGAME_F0445_EVENT_FINAL_EXPLOSIONS = 6,
    M11_ENDGAME_F0445_EVENT_GREY_LORD = 7,
    M11_ENDGAME_F0445_EVENT_FLUXCAGE_HIDE = 8,
    M11_ENDGAME_F0445_EVENT_GROUP_CLEANUP = 9,
    M11_ENDGAME_F0445_EVENT_TEXT_MESSAGE = 10
} M11_EndgameF0445ReplayEventType;

typedef enum {
    M11_GAME_SOURCE_BUILTIN_CATALOG = 0,
    M11_GAME_SOURCE_CUSTOM_DUNGEON,
    M11_GAME_SOURCE_DIRECT_DUNGEON,
    M11_GAME_SOURCE_NEXUS_DGN,
    M11_GAME_SOURCE_THERON_TRACK02,
    M11_GAME_SOURCE_CSB_BOOT, /* CSB V1 hand-off: M11 owns the verified
                               * CSB boot profile and runtime save/resume
                               * boundary. The CSB viewport/gameplay bridge
                               * is still narrower than DM1, so M11 dispatch
                               * paths must not fall through to the DM1 world
                               * tick or loader when this source is active. */
    M11_GAME_SOURCE_CSB_HINT_ORACLE,
    M11_GAME_SOURCE_DM2_BOOT /* DM2 V1 hand-off: M11 owns the launch but the
                              * actual game state + tick + rendering go
                              * through dm2_v1_boot_enter_game() and the
                              * DM2 V1/V2 runtime libraries. The sourceKind
                              * tag tells M11 to skip the DM1 dungeon loader
                              * and the DM1 m11_apply_tick path for this
                              * game (added 2026-06-17). */
} M11_GameSourceKind;

typedef enum {
    M11_DM1_F0444_INPUT_BEFORE_WAIT = 0,
    M11_DM1_F0444_INPUT_CHAMPION_WAIT = 1,
    M11_DM1_F0444_INPUT_RESTART_LIST = 2,
    M11_DM1_F0444_INPUT_CREDITS_WAIT = 3
} M11_Dm1SourceF0444InputStage;

typedef struct {
    const char* title;
    const char* gameId;
    const char* dataDir;
    /* Original-data root remains separate when M12 materializes a CSB
     * package into its private runtime cache. */
    const char* csbUtilitySearchDir;
    const char* sourceId;
    const char* dungeonPath;
    const char* verifiedAssetPath; /* Optional: hash-verified single-file launch path. */
    const char* verifiedAssetMd5;  /* Optional: expected MD5 for verifiedAssetPath. */
    /* Explicit English PC GDAT companion for a selected FM Towns Japanese
     * session.  This is a user-supplied, separately hash-verified corpus;
     * it is never inferred from a sibling install by M11 or the runtime. */
    const char* dm2EnglishCompanionPath;
    const Theron_Track02StartupLoaderReceipt* theronTrack02LoaderReceipt;
    const Theron_V1Track02CampaignMediaDiscoveryReceipt* theronCampaignMedia;
    const Theron_V1Track02CaptureTargetPlan* theronCampaignMediaPlan;
    uint32_t theronCampaignMediaScanEpoch;
    const Theron_V1SrmCampaignReplayReceipt* theronSrmCampaignReplay;
    const Theron_V1SrmLaunchDiscoveryReceipt* theronSrmLaunchDiscovery;
    const Theron_V1Track02LaunchTraceIdentityReceipt* theronLaunchTraceIdentity;
    const Theron_V1Track02TraceBundleReceipt* theronTraceBundle;
    const Theron_V1Track02SectorRecordCorpusDiscoveryReceipt* theronSectorRecordCorpus;
    const Theron_V1Track02DungeonCapturePlanAdmissionReceipt* theronDungeonCapturePlan;
    const Theron_V1Track02HandoffArtifactCorpusReceipt* theronHandoffArtifactCorpus;
    /* Optional authenticated Track 02 capture manifest. The Theron launch
     * consumes it before publishing its detached runtime receipt. */
    const char* theronTrack02CaptureManifestPath;
    const char* savePath; /* Optional quick-resume save to restore after dungeon init. */
    const char* entranceResumeSavePath; /* Optional validated save for in-entrance Resume buttons. */
    const char* csbImportDm1SavePath; /* Optional CSB utility startup import candidate. */
    const char* artpackPath; /* Optional M12-selected .fsart package. */
    int dm1Fmtowns;         /* Selected DM1 FM Towns edition. */
    int dm1FmtownsJapanese; /* Selected DM1 FM Towns language family. */
    int csbFmtownsJapanese; /* Selected CSB FM Towns language family. */
    uint32_t csbSaveCandidateIdentity; /* M12-selected CSB save discovery identity. */
    int languageIndex;
    int rendererBackend;
    int presentationMode;
    int presentationWidth;
    int presentationHeight;
    int fontScale;        /* Accessibility: font size scale (1..3), 0 = use default */
    /* Jobb F2: bounded launcher-options runtime handoff snapshot from
     * M12_LaunchIntent.launcherOptions.  Consumed by M11_GameView_Start
     * into M11_GameViewState.launcherOptions when launcherOptionsBound
     * is 1; direct (non-launcher) starts leave it unbound and the game
     * view keeps its zero/default options. */
    M12_LauncherRuntimeOptions launcherOptions;
    int launcherOptionsBound;
    /* CLI --debug bit preserved across the M12 to M11 launch handoff. */
    int debugStartup;
    int hudLaunchMode;    /* Theron V2 HUD launch-mode selector (M11-side).
                           * Maps onto Theron_V2_HudLaunchMode via
                           * theron_v2_hud_launch_mode_from_m11().
                           * 0=OFF (V1 chrome), 1=OVERLAY, 2=TOUCH,
                           * 3=CONTROLLER. Only consulted when gameId
                           * is "theron"; ignored for DM1/CSB/DM2/Nexus.
                           * Source-lock: see
                           * include/theron_v2_hud_launch_mode_pc34.h
                           * resolution table; presentation-only
                           * contract, never mutates V1 state. */
    M11_GameSourceKind sourceKind;
} M11_GameLaunchSpec;

enum {
    M11_RUNTIME_CATALOG_MAX_ENTRIES = 1024,
    M11_RUNTIME_CATALOG_MSGID_CAPACITY = 96,
    M11_RUNTIME_CATALOG_MSGSTR_CAPACITY = 128
};

typedef struct {
    char msgid[M11_RUNTIME_CATALOG_MSGID_CAPACITY];
    char msgstr[M11_RUNTIME_CATALOG_MSGSTR_CAPACITY];
} M11_RuntimeCatalogEntry;

typedef struct {
    M11_RuntimeCatalogEntry entries[M11_RUNTIME_CATALOG_MAX_ENTRIES];
    int entryCount;
    int loaded;
} M11_RuntimeCatalog;

enum {
    M11_MESSAGE_LOG_CAPACITY = 6,
    M11_MESSAGE_MAX_LENGTH = 80
};

typedef struct {
    char text[M11_MESSAGE_MAX_LENGTH];
    unsigned char color;
} M11_LogEntry;

typedef struct {
    M11_LogEntry entries[M11_MESSAGE_LOG_CAPACITY];
    int writeIndex;
    int count;
} M11_MessageLog;

enum {
    M11_BOOT_RECEIPT_SOURCE_ID_CAPACITY = 32,
    M11_BOOT_RECEIPT_PHASE_CAPACITY = 48,
    M11_BOOT_RECEIPT_ANIMATION_CAPACITY = 48,
    M11_BOOT_RECEIPT_MD5_CAPACITY = 33
};

typedef struct {
    int active;
    M11_GameSourceKind sourceKind;
    char sourceId[M11_BOOT_RECEIPT_SOURCE_ID_CAPACITY];
    char bootAssetMd5[M11_BOOT_RECEIPT_MD5_CAPACITY];
    int presentationMode;
    int presentationWidth;
    int presentationHeight;
    int startedFromLauncher;
    int dm1StartupIntroBypassed;
    int dm1StartupHandoffExecuted;
    int startupActive;
    char startupPhase[M11_BOOT_RECEIPT_PHASE_CAPACITY];
    int startupFrame;
    char startupAnimation[M11_BOOT_RECEIPT_ANIMATION_CAPACITY];
    int startupAnimationActive;
    int startupTitleFrame;
    int startupTitleFrameMax;
    int startupTitleReady;
    /* Source-owned phases consumed by the normal DM1 M12-to-M11 handoff. */
    int dm1StartupSwshConsumed;
    int dm1StartupTitleConsumed;
    int dm1StartupEntranceConsumed;
    int dm1StartupFullGraphicsConsumed;
    int startupInputReady;
    int startupHudMenuReady;
    int startupHudMenuKind;
    int startupHudMenuOptionCount;
    int startupSelectedCommandId;
    int startupUtilitySelectedActionIndex;
    int csbStartupFullVisualSequenceReady;
    int csbStartupNoFallbackRoutes;
    int csbStartupSequenceCaptureHash;
    int dm1HoCFullGraphicsReady;
    int dm1HoCHostRenderPlanReady;
    int dm1HoCCaptureProofPassed;
    int dm1HoCRuntimeApplyReady;
    int dm1HoCProductionConsumerReady;
    int dm1HoCNoHostFallbackVisuals;
    int dm1HoCRealAssetCapture;
    int dm1HoCMacWindowCapture;
    int dm1HoCReleaseAppCapture;
    int dm1HoCHostCaptureRouteMatches;
    int dm1HoCReleaseCaptureOwnershipReady;
    int dm1HoCHostRenderConsumerReady;
    int dm1HoCM11BootProbeConsumerReady;
    int dm1HoCLaunchPathReady;
    int dm1HoCRequiredAssetCapture;
    int dm1HoCReceiptOnlyConsumerReady;
    int dm1HoCLowerLevelHelpersReady;
    int dm1HoCHostDrawUsesOwnedReceipt;
    int dm1HoCHostDrawConsumesBackingAsset;
    int dm1HoCHostDrawRejectsBackingFallback;
    int dm1HoCHoCAssetCapture;
    int dm1HoCHostWindowCapture;
    int dm1HoCPresentedCapture;
    int dm1HoCPresentedCaptureWidth;
    int dm1HoCPresentedCaptureHeight;
    int dm1HoCPresentedCaptureGeometry;
    int dm1HoCPresentedCapturePixels;
    int dm1HoCPresentedCaptureBytes;
    unsigned int dm1HoCPresentedCaptureHash;
    int dm1HoCPresentedCaptureChainReady;
    unsigned int dm1HoCPresentedCaptureConsumerMask;
    unsigned int dm1HoCPresentedCaptureChainHash;
    int dm1HoCHostCaptureRoutePackaged;
    unsigned int dm1HoCHostCaptureRouteMask;
    unsigned int dm1HoCHostCaptureRouteHash;
    int dm1HoCPresentedCaptureRoutePackaged;
    int dm1HoCOpenedEntranceFrame;
    int dm1HoCHallMirrorOverlay;
    int dm1HoCBlockedEnterUntilChampion;
    /* Live M11 evidence only: static HoC asset receipts must not open a
     * release/app capture route before the active front cell requests C127
     * or F0115 material. */
    int dm1HoCLiveC127MaterialRequest;
    int dm1HoCLiveF0115MaterialRequest;
    int dm1HoCMapWidth;
    int dm1HoCMapHeight;
    int dm1HoCRenderCommandCount;
    int dm1CompleteSupportReady;
    int dm1CompleteSourceVisibleStartup;
    int dm1CompleteEntranceToHoC;
    int dm1CompleteHoCRenderRoute;
    int dm1CompleteHostAppCaptureRoute;
    int dm1CompleteSaveCorpusRoute;
    int dm1CompleteOriginalSaveRoundtripRoute;
    DM1_V1_StartupHoCBootProbeSummary_PC34 dm1HoCBootSummary;
    int startupInitializeV2Runtime;
    int startupInitializeHudRuntime;
    int startupInitializeTouchRuntime;
    int startupHudRuntimeReady;
    int dm2ExtendedSpellGdatReady;
    unsigned int dm2ExtendedSpellGdatDefinedCount;
    unsigned int dm2ExtendedSpellGdatWordHash;
    /* The most recently evaluated live DM2 viewport frame.  These values are
     * evidence from the renderer's source-material gate, not inferences from
     * a mounted archive; dm2RuntimeFrameAccepted says whether M11 presented
     * that exact frame. */
    int dm2RuntimeFrameAccepted;
    int dm2RuntimeRealAssetsReady;
    int dm2RuntimeNoCoreFallbacks;
    int dm2RuntimeFallbackDrawCount;
    int csbPresentedFrameCaptureReady;
    int csbPresentedFrameRunningFromMacOSApp;
    int csbPresentedFrameMacWindowReady;
    int csbPresentedFrameWidth;
    int csbPresentedFrameHeight;
    unsigned int csbPresentedFrameHash;
    int levelLoaded;
    int mapIndex;
    int partyX;
    int partyY;
    int partyDir;
    int championCount;
    int runtimeTick;
    int theronTrack01CddaReady;
    uint32_t dm1WorldTick;
} M11_BootProbeReceipt;

#define M11_CSB_RENDERED_FLOOR_TARGET_MAX 80
typedef struct M11_CSBRenderedFloorTarget {
    int valid;
    int viewCell;
    int x;
    int y;
    int w;
    int h;
} M11_CSBRenderedFloorTarget;

/* Presentation only. F0325 marks statistics dirty before F0292 draws them. */
typedef struct {
    int pending, portrait, leader;
    int16_t displayed, current, maximum, health, mana;
    unsigned short load;
} M11_Pc34MovementBar;

typedef struct M11_GameViewState {
    int active;
    int startedFromLauncher;
    /* A --game session ends at the game boundary without reopening a launcher. */
    int directCliLaunch;
    int dm1StartupIntroBypassed;
    int dm1StartupHandoffExecuted;
    /* The live PC34/Atari DM1 title loop records the admitted C001 source
     * and completed ReDMCSB F0437 steps for authentic startup regressions. */
    int dm1StartupTitleRuntimeSource;
    unsigned int dm1StartupTitleCompletedSteps;
    /* Retained only for the source-visible selected-launch boundary. This
     * is the ENTRANCE.C VIEWING/Hall receipt consumed before the first
     * runtime draw; direct GameView starts intentionally leave it empty. */
    DM1_V1_StartupFullGraphicsRuntimeHandoffReceipt_PC34
        dm1StartupRuntimeHandoffReceipt;
    int dm1StartupRuntimeHandoffValid;
    int dm1StartupPartyPlacementExecuted;
    int dm1StartupPartyPlacementDestinationGroupDeleted;
    int dm1StartupPartyPlacementSensorEffectCount;
    int dm1StartupPartyPlacementMapIndex;
    int dm1StartupPartyPlacementMapX;
    int dm1StartupPartyPlacementMapY;
    char title[64];
    char sourceId[32];
    char bootAssetMd5[M11_BOOT_RECEIPT_MD5_CAPACITY];
    M11_GameSourceKind sourceKind;
    int presentationMode;
    /* Modern was chosen, but this edition has no Modern scene renderer and
     * presents its original frame enlarged (V2.1). DM2 and most CSB sets. */
    int modernPresentationFallback;
    DM1_V22_RealArtRuntimeGate_PC34 dm1ModernRealArtGate;
    int presentationWidth;
    int presentationHeight;
    /* F10 runtime presentation panel. It changes only M11 presentation
     * state; dungeon, save and source-asset ownership remain untouched. */
    int graphicsPopupActive;
    int graphicsPopupPage;
    int graphicsPopupSelectedRow;
    int fpsOverlayEnabled;
    unsigned int fpsOverlayValue;
    unsigned int fpsOverlayFrameCount;
    uint64_t fpsOverlaySampleStartedMs;
    int hudLaunchMode;    /* Theron V2 HUD launch-mode selector (M11-side,
                           * 0=OFF / 1=OVERLAY / 2=TOUCH / 3=CONTROLLER).
                           * Stored from spec->hudLaunchMode on launch;
                           * consulted by m11_theron_render_v2_hud() so
                           * the HUD overlay obeys the launcher's
                           * launch-mode intent. Presentation-only
                           * contract; never mutates V1 input / champion
                           * / world / save state. See
                           * include/theron_v2_hud_launch_mode_pc34.h. */
    char dungeonPath[M11_GAME_VIEW_PATH_CAPACITY];
    int dm1IigsActive;
    int dm1IigsFrozen;
    /* C147/C148 on Atari ST and Amiga DM1. */
    int dm1ClassicFrozen;
    unsigned int dm1IigsDrawCount;
    DM1_V1_IigsInstallation dm1IigsInstallation;
    DM1_V1_IigsAudioMetadata dm1IigsAudioMetadata;
    DM1_V1_IigsPendingSounds dm1IigsPendingSounds;
    int dm1IigsCandidateSensorIndex;
    int dm1IigsCandidateMap, dm1IigsCandidateX, dm1IigsCandidateY;
    int dm1IigsCandidateDirection;
    char lastAction[32];
    char lastOutcome[64];
    char inspectTitle[64];
    char inspectDetail[512];
    int v1ObjectDescriptionPanelActive;
    unsigned short v1ObjectDescriptionThing;
    int v1ObjectDescriptionIconIndex;
    /* PANEL.C F0332/F0335/F0336 source-material receipt.  The panel may
     * draw only while its raw Thing record and GRAPHICS.DAT icon source
     * still agree with this receipt. */
    int v1ObjectDescriptionSourceMaterialValid;
    int v1ObjectDescriptionSourceGraphicIndex;
    char v1ObjectDescriptionName[64];
    char v1ObjectDescriptionBody[256];
    int v1ScrollPanelActive;
    unsigned short v1ScrollPanelThing;
    int v1ChampionStatsPanelActive;
    int v1FoodWaterPanelActive;
    /* Source-owned CSBWin CHARDESC::poisonCount from the runtime mirror. */
    unsigned char csbwinPoisonCount[CHAMPION_MAX_PARTY];
    /* Pass 42: V1-chrome-mode reroute bookkeeping.  Last payload
     * pushed into the message log from m11_set_status /
     * m11_set_inspect_readout, used to suppress back-to-back
     * duplicate pushes (the renderer may call the setters with
     * identical strings across frames).  Not part of the save
     * format; zero-initialised by memset in M11_GameView_Init. */
    char chromeRerouteLastStatus[96];
    char chromeRerouteLastInspect[128];
    uint32_t lastWorldHash;
    struct TickResult_Compat lastTickResult;
    struct GameWorld_Compat world;
    /* Pass345: live route tokens feed the source-locked DM1 V1
     * COMMAND.C F0380 -> CLIKMENU.C F0365/F0366 movement pipeline before
     * the viewport redraw result is returned to main_loop_m11.c. */
    struct Dm1V1MovementPipelinePc34Compat dm1V1MovementPipeline;
    /* Frontend-owned old host FIFO count: mode-change barrier only, never
     * a reason to route its entries into the source consumer. */
    unsigned int dm1LegacyPendingMotionCount;
    /* PC IODRV11/G3102-G3104: one actual box/event, not a deduplicated
     * command latch. C32 may rearm C33 while an earlier C129 is queued. */
    struct { int active, event; int box[4]; } dm1SourceMouseBound;
    struct Dm1V1MovementPipelineResultPc34Compat lastDm1V1MovementPipelineResult;
    /* Diagnostic publication identity for COMMAND.C F0380 pipeline outcomes.
     * Starts at zero on each launch; increments once after every actual
     * ProcessOneTick result, including rejection. It does not mean a move
     * was accepted: inspect the freshly published result's movement flags. */
    uint64_t dm1V1MovementOutcomeSerial;
    /* SDL performance-counter domain, captured at completed publication
     * only when enabled by the host. Zero means timing was not captured. */
    int debugMovementTraceEnabled;
    uint64_t dm1V1MovementOutcomeCounter;
    struct ChampionMirrorCatalog_Compat mirrorCatalog;
    int mirrorCatalogAvailable;
    /* Source-backed champion mirror candidate panel.  Mirrors the
     * G0299_ui_CandidateChampionOrdinal + M568_PANEL_RESURRECT_REINCARNATE
     * flow at M11 state level: selecting a front-cell mirror appends the
     * candidate champion to the party immediately (F0280), records its
     * DUNGEON.DAT mirror ordinal/party index, then confirm/cancel consumes
     * or removes the candidate (F0282). */
    int candidateMirrorOrdinal;
    int candidateMirrorPartyIndex;
    int candidateMirrorPanelActive;
    int candidateMirrorRenameActive;
    DM1_V1_ResurrectionRenameUiGatePc34Compat candidateMirrorRename;
    uint32_t lastPartyMovementTick;
    /* ReDMCSB CHAMPION.C F0316/F0317/F0331 source state for Thieves Eye. */
    DM1_V1_NeedsScentListPc34Compat championScents;
    M11_MessageLog messageLog;
    /* TEXT.C F0042-F0054 state for source-owned C015 text. This remains
     * separate from the host-side diagnostic message log. */
    DM1_V1_TextMessageState dm1V1TextMessage;
    int resting;
    int partyDead;
    unsigned char championDeathHandledMask;
    uint32_t exploredBits[32]; /* 32 * 32 = 1024 cells tracked per level */

    /* FM Towns disc image (loaded from ZIP, kept for CDDA + game data) */
    uint8_t *fmtownsDiscImage;
    size_t   fmtownsDiscImageSize;
    uint8_t *fmtownsGraphicsDat;
    size_t   fmtownsGraphicsDatSize;
    uint8_t *fmtownsDungeonDat;
    size_t   fmtownsDungeonDatSize;
    uint32_t fmtownsCddaTrackStarts[24];
    int      fmtownsCddaTrackCount;
    DM1_V1_FmtownsStartupReceipt dm1FmtownsStartupReceipt;
    int      dm1FmtownsStartupReceiptValid;
    int      dm1FmtownsCddaPlaying;
    int      dm1FmtownsCddaCurrentTrack;
    /* FM Towns DM1 menu font raster loaded from DATA/GRAPHICS.DAT
     * asset 557 via the DIRECT+NO_HDR path (INIT_TEXT / GET_MY_DECODED).
     * See dm1_v1_fmtowns_font_asset.h and dm1_v1_fmtowns_pic_library_loader.h. */
    unsigned char dm1FmtownsMenuFont[768];
    int      dm1FmtownsMenuFontLoaded;

    /* Asset loader for GRAPHICS.DAT-backed rendering */
    M11_AssetLoader assetLoader;
    int assetsAvailable; /* 1 if assetLoader is ready */
    /* Host-owned F0461 capability, not an emulated original heap-size fact.
     * 0=unattempted, 1=all five buffers owned, -1=allocation failed/native. */
    void* dm1LegacyWallCache;
    int dm1LegacyWallCacheCapability;
    /* Reused by the single-threaded DM1 renderer while F0111 composes a
     * complete door bitmap before clipping it into the viewport. */
    unsigned char* dm1DoorCompositeScratch;
    size_t dm1DoorCompositeScratchCapacity;
    /* ReDMCSB OBJECT.C F0031: raw M564 stream, indexed by F0033 icon. */
    int dm1ObjectNameTableValid;
    int theronJpObjectNamesValid;
    uint8_t theronJpObjectNames[199][64];
    char dm1ObjectNames[199][96]; /* UTF-8 presentation keys; CP932 may expand 3x. */
    M11_FontState originalFont; /* DM1 font from GRAPHICS.DAT */
    int originalFontAvailable;
    /* MEDIA009 F0108/F0115 metadata from this asset owner's original M558. */
    const void* dm1NativeObjectMetadataSource;
    long dm1NativeObjectMetadataSourceSize;
    int dm1NativeObjectMetadataValid;
    /* Atari MEDIA007 loads G0193 from its selected C558, not PC constants. */
    int dm1NativeFountainMetadataValid;
    unsigned short dm1NativeFountainOrnamentIndex;
    /* Selected PC C696 ornament records; reset at every launch. */
    int dm1PcWallOrnamentLayoutStatus;
    int16_t dm1PcWallOrnamentLayout[135][4];
    unsigned char dm1NativeObjectCoordinates[300];
    unsigned char dm1NativeObjectAspects[510];
    unsigned char dm1NativeObjectPalettes[32];
    /* Atari ST CSB F0115 tables from the selected original C558:
     * G0224[3][11][5][2] and the 27 G0219 creature aspects (12 bytes each). */
    /* Selected original Atari CSB C558 record, needed by the live F0115
     * creature pass for both G0219 poses and G0224 coordinates. */
    unsigned char csbAtariStCreatureC558[4720];
    /* Original Atari CSB C559/G0237 graphic classes, indexed by F0141
     * ObjectInfo, and G0238 M066 weapon projectile ordinals. */
    unsigned char csbAtariStObjectAspects[180];
    int csbAtariStObjectAspectsValid;
    unsigned char csbAtariStWeaponAspects[46];
    int csbAtariStWeaponAspectsValid;
    unsigned char dm1NativeFloorCoordinateSets[9];
    unsigned char dm1NativeFloorBitmapIncrements[9];
    unsigned char dm1NativeWallCoordinateSets[60];
    unsigned char dm1NativeWallFrames[8][13][6];
    unsigned char dm1NativeWallPalettes[2][16];
    unsigned char csbAtariStWallOrnamentViewIncrements[12];
    unsigned char dm1NativeUnreadableInscriptionY2[15];
    M11_AudioState audioState;
    int audioEventCount;
    /* CSB's SOUND.C runtime owns delayed/immediate arbitration. M11 keeps
     * only consumption cursors so completed source plays are forwarded once. */
    uint32_t csbRuntimeAudioImmediatePlaysConsumed;
    uint32_t csbRuntimeAudioPendingFlushesConsumed;
    uint32_t csbRuntimeAudioCompletedPlaysConsumed;

    /* ── Per-map ornament index cache ──
     * In DM1, each map has a per-map wall/floor/door ornament index
     * table stored in the DUNGEON.DAT metadata area.  The ordinal
     * from the sensor thing is looked up in this table to get the
     * actual ornament graphic index.  We cache these per-map tables
     * here, loaded lazily from DUNGEON.DAT the first time a map is
     * visited.  Ref: ReDMCSB G0261_auc_CurrentMapWallOrnamentIndices. */
    int wallOrnamentIndices[32][16];   /* [mapIndex][ordinal] -> graphic index */
    int floorOrnamentIndices[32][16];  /* [mapIndex][ordinal] -> graphic index */
    int doorOrnamentIndices[32][16];
    int ornamentCacheLoaded[32];       /* 1 if loaded for this map */
    int ornamentCacheSourceValid[32];  /* metadata bytes read and bounded */
    /* ReDMCSB DUNGEON.C F0173/F0174 current-map owner used by the live DM1
     * renderer. Byte tables below back the source-shaped pointer cache. */
    DM1_V1_CurrentMapRuntimeF0173F0174Pc34 dm1CurrentMapF0173F0174;
    const struct DungeonDatState_Compat* dm1CurrentMapDungeonOwner;
    uint8_t dm1CurrentMapWallOrnamentBytes[16];
    uint8_t dm1CurrentMapFloorOrnamentBytes[16];
    uint8_t dm1CurrentMapDoorOrnamentBytes[16];
    uint16_t dm1CurrentMapDoorInfo[4];

    /* Spell casting UI state */
    int spellPanelOpen;          /* 1 when rune entry panel is visible */
    int spellRuneRow;            /* current rune row (0..3) = power/element/form/class */
    struct RuneSequence_Compat spellBuffer; /* runes entered so far */
    /* ReDMCSB DEFS.H Champion.Symbols[5]/SymbolStep plus
     * G0514_i_MagicCasterChampionIndex.  spellBuffer/spellRuneRow remain
     * the active-caster presentation view for existing M11 consumers; this
     * record is the source-owned per-caster storage behind C109/F0394. */
    DM1_SpellCastingState dm1SpellCasting;

    /* ── Creature animation state ── */
    /* Global animation tick — incremented each game tick, drives all
     * creature frame cycling and attack flash timers. */
    uint32_t animTick;

    /* Damage-flash timer.  Set to M11_DAMAGE_FLASH_DURATION when the
     * party takes creature melee damage.  Decremented each tick.
     * While > 0, the viewport border flashes red. */
    int damageFlashTimer;

    /* Per-champion damage indicator state.
     * When a champion takes damage, the corresponding timer is set to
     * M11_DAMAGE_FLASH_DURATION and the amount is recorded.  While > 0,
     * the GRAPHICS.DAT damage-to-champion overlay (graphic 15, 45×7)
     * is drawn on top of the champion's status box with the damage
     * number.  Ref: ReDMCSB CHAMPION.C F0291. */
    int championDamageTimer[4];  /* per-slot countdown */
    int championDamageAmount[4]; /* last damage dealt */

    /* Front-cell attack indicator timer.  Set to M11_ATTACK_CUE_DURATION
     * when a creature in the front cell (depth 0) attacks.  Decremented
     * each tick.  While > 0, draw slash-mark overlay on the viewport. */
    int attackCueTimer;

    /* Creature type that last attacked (for attack-cue sprite). */
    int attackCueCreatureType;

    /* Creature-hit overlay state (GRAPHICS.DAT graphic 14).
     * When the party deals melee damage to a creature, this timer is set
     * and the damage amount recorded.  While > 0, graphic 14 is drawn
     * centered on the viewport with the damage number overlaid.
     * Ref: ReDMCSB MELEE.C — C014_GRAPHIC_DAMAGE_TO_CREATURE. */
    int creatureHitOverlayTimer;
    int creatureHitDamageAmount;
    /* MENU.C G0513_i_ActionDamage: damage, -1 can't reach, -2 no ammunition.
     * dm1ActionIconsTick is the tick on which F0390 shows the icons again. */
    int dm1ActionResultG0513;
    uint32_t dm1ActionIconsTick;
    /* Transient visual echo for the source movement-arrow panel.  Keyboard
     * movement keys (arrows, WASD, Home/End, Q/E) enter M11 as the same
     * M12_MENU_INPUT_* tokens as mouse/touch arrow clicks, so this stores
     * the C068..C073 arrow zone mask that should be highlighted on the next
     * V1 chrome redraw.  Presentation-only; not part of any save format. */
    int v1MovementArrowVisualMask;
    int v1MovementArrowVisualTicks;

    /* ── Full-screen overlay state ── */
    int mapOverlayActive;        /* 1 when full-screen map is displayed */
    int inventoryPanelActive;    /* 1 when full inventory grid is displayed */
    /* PANEL.C G0423: one-based DM1 inventory owner, independent of leader.
     * Zero supports legacy/direct fixtures without explicit selection. */
    int dm1InventoryChampionOrdinal;
    int inventorySelectedSlot;   /* currently highlighted slot index (-1 = none) */
    /* ReDMCSB OBJECT.C F0038/F0039 G0030 runtime IconIndex fields. */
    int16_t dm1SlotBoxIconIndexes[46];
    int csbGameFrozen;           /* CSB C147/C148 freeze/unfreeze keyboard state */
    int dm2GameFrozen;           /* Macintosh C147-style freeze/unfreeze state */
    /* ReDMCSB COMMAND.C C140 / LOADSAVE.C F0433-F0435 save-disk modal.
     * Choice is one-based so it matches the source dialog hit rectangles. */
    int csbDiskMenuActive;
    int csbDiskMenuSelectedChoice;
    int csbDiskMenuStage; /* source-owned load/save menu state */
    /* ReDMCSB PANEL.C F0349 food mouth animation.  The source draws four
     * icon frames into C545_ZONE_MOUTH with an 8-delay gate after a
     * leader-hand food object is removed.  These fields preserve that
     * transient visual across M11 full-frame redraws. */
    int v1MouthVisualIconIndex;  /* current C205/C206 icon to blit; 0 = none */
    int v1MouthAnimationFrameCount;
    int v1MouthAnimationFrameIndex;
    int v1MouthAnimationDelayRemaining;
    int v1MouthAnimationIcons[4];
    int v1MouthAnimationDelays[4];
    /* Explicit I34E VGA clock binding; zero means unverified/unbound.
     * No launch path may infer this cadence from the PC34/PAL idle timer. */
    uint32_t v1FoodVblankHzNumerator;
    uint32_t v1FoodVblankHzDenominator;
    uint64_t v1FoodVblankPhase;
    int v1FoodCommandPending;
    int v1FoodPaletteWaitPending;
    int v1FoodAwaitingPresentation;
    /* CSB F0349 food path: C545 frame has been presented and each frame is
     * followed by eight platform-native F0022 waits (no VGA palette edge). */
    int v1FoodCsbSourceMode;
    uint64_t v1FoodPresentationSerial;
    unsigned int v1FoodCompletionCount;
    /* PANEL.C:1944-1949 redraws food statistics only after swallow, although
     * the simulation value has already changed before the mouth animation. */
    int v1FoodDisplayChampionIndex;
    int v1FoodDisplayBeforeConsumption;

    /* ── Endgame / dialog flow state ── */
    /* Set to 1 when ORCH_GAME_WON / EMIT_GAME_WON fires.  Blocks all
     * gameplay input; only ESC (return to menu) is accepted. */
    int gameWon;
    uint32_t gameWonTick;  /* tick when victory was detected */
    int endgameDoNotDrawFluxcages;
    /* PC 3.4 VGA: the light row whose green the DAC register 23 still holds.
     * LIGHT3 does not set that register (m11_dm1_pc34_light3_green). */
    int dm1Pc34GreenLevel;
    int endgameFinalDelayTicks;
    int endgameRestartAllowed;
    int endgameRestartRequested;
    int creatureBehaviorBootstrapped;
    int endgameCalledWithTrue;
    int endgameChaosOrderSwitchCount;
    int endgameFuseSequenceUpdateTicks;
    int endgameFuseSequenceTotalUpdateTicks;
    int endgameFuseSequenceFrameReplayTicks;
    int endgameFuseSequenceFrameReplayRemainingTicks;
    int endgameFuseSequenceReplayCursor;
    int endgameFuseSequenceReplayEventCount;
    int endgameFuseSequenceReplayTypes[M11_ENDGAME_F0445_REPLAY_CAPACITY];
    int endgameFuseSequenceReplayAttacks[M11_ENDGAME_F0445_REPLAY_CAPACITY];
    int endgameFuseSequenceReplayCreatureTypes[M11_ENDGAME_F0445_REPLAY_CAPACITY];
    /* F0446 waits 780 ticks immediately after each source text-message
     * F0445 redraw, rather than batching all message delays at the end. */
    int endgameFuseSequenceReplayDelayTicks[M11_ENDGAME_F0445_REPLAY_CAPACITY];
    int endgameFuseSequenceCurrentReplayType;
    int endgameFuseSequenceCurrentReplayAttack;
    int endgameFuseSequenceCurrentReplayCreatureType;
    int endgameTextMessageDelayTicks;
    int endgameFuseSequenceDelayTicks;
    int endgameFuseSequenceDelayRemainingTicks;
    int endgameFinalDelayPendingTicks;
    int endgameFinalHandoffReady;
    /* I34E ENDGAME.C F0444 post-F0446 presentation lifecycle:
     * 0 = waiting for F0446, 1 = champion screen/wait input,
     * 2 = C3 THE END/300-tick hold, 3 = credits/wait input. */
    int endgameF0444PresentationPhase;
    /* Actual F0444 rendered-input owner: 0 before authenticated wait,
     * 1 raw champion-screen wait, 2 restart list, 3 credits raw wait. */
    M11_Dm1SourceF0444InputStage dm1SourceF0444InputStage;
    int endgameTheEndDelayRemainingTicks;
    /* ReDMCSB ENDGAME.C F0444 pre-decrements a 900-count loop before each
     * queue/delay pass, so restart/quit owns 899 source ticks after THE END. */
    int endgameRestartWaitRemainingTicks;
    /* PC34 ENDGAME Delay() is a BIOS/VGA VBlank wait (70 Hz), not a
     * 200 ms gameplay idle tick. Keep a rational millisecond phase here. */
    uint64_t endgameVblankPhase;
    int endgameBuzzRequestCount;

    /* Dialog box overlay for text-plaque inspection.
     * When dialogOverlayActive is 1, a styled dialog panel is rendered
     * on top of the viewport showing dialogOverlayText.  The user
     * dismisses it with any key or click. */
    int dialogOverlayActive;
    int returnToMenuConfirmActive; /* Esc confirmation modal before leaving gameplay */
    /* G2018_ul_LastSaveTime quit-guard (source: ReDMCSB LOADSAVE.C:267,1371,1714).
     * lastSaveTick mirrors G2018; updated by M11_GameView_QuickSave and the
     * Ctrl-S save command.  loadGameTick mirrors G0319_ul_LoadGameTime.
     * The ESC quit handler (m11_game_view.c, M12_MENU_INPUT_BACK case) consults
     * these to decide whether to show the "GAME NOT SAVED" prompt instead of
     * the plain "RETURN TO START MENU?" dialog. */
    uint32_t lastSaveTick;
    uint32_t loadGameTick;
    /* DM1 F0172/F0115 consumes live projectile/effect lists after every
     * handoff. This records provenance only and never selects fallback art. */
    int dm1ViewportRuntimeOrigin;
    /* DRAWVIEW.C F0097 G2123 palette cache. Kept per game view, never as a
     * global host default, so a recreated/reloaded session starts at -1. */
    int dm1ViewportPresentedPaletteIndex;
    DM1_PC34_C71RedrawReceipt dm1C71Redraw;
    DM1_PC34_C72StatusRedrawReceipt dm1C72StatusRedraw;
    DM1_PC34_C74StatusRedrawReceipt dm1C74StatusRedraw;
    /* F0292 ICON material state, per champion identity, not formation cell. */
    uint8_t dm1C71IconBoundMask;
    uint8_t dm1C71IconInvisibleMask;
    uint8_t dm1C71HeldIconInvisible;
    /* quitGuardActive: 1 while the GAME-NOT-SAVED prompt is on screen.  When
     * the user picks SAVE&QUIT the dialog handler honors this flag and runs
     * a save before returning to the launcher. */
    int quitGuardActive;
    /* ReDMCSB LOADSAVE.C F0433 owns a four-choice save-disk dialog before
     * writing.  Firestaff maps the selected original save disk to its local
     * save namespace; zero means no such dialog is active. */
    int dm1SaveDiskMenuStage;
    char dialogOverlayText[128];
    int dialogChoiceCount;
    int dialogSelectedChoice;
    char dialogChoices[4][32];
    char localeCode[8];
    M11_RuntimeCatalog localizedCatalog;
    M11_RuntimeCatalog englishCatalog;

    /* V1 presentation mode: when showDebugHUD is 0 (default), the
     * in-game screen omits developer-facing metadata, keybinding
     * helpers, tick counters, and diagnostic square summaries.
     * Set to 1 via FIRESTAFF_DEBUG_HUD=1 environment variable. */
    int showDebugHUD;

    /* Session timer runtime handoff.  Populated by
     * M11_GameView_OpenSelectedMenuEntry() from the launcher's
     * sessionTimerIndex setting (see include/session_timer_runtime.h
     * + src/shared/session_timer_runtime.c).  The M11 main loop ticks
     * this once per second of active gameplay, then consults
     * SessionTimerRuntime_Poll() to decide whether to surface a
     * reminder overlay (REMINDER_DUE) or a forced-pause confirm
     * dialog (FORCED_PAUSE).  This is the in-game side of the
     * M12-owned Session Timer setting; the launcher side persists the
     * setting and exposes the limit/remaining-time helpers. */
    SessionTimerRuntime sessionTimerRuntime;
    uint32_t sessionTimerRemainderMs;
    uint64_t hostPauseStartedUs;
    unsigned int pauseReasons;
    /* Latched while the M11 main loop has surfaced a forced-pause
     * confirm dialog and is awaiting user input.  Cleared once the
     * user picks a confirm-dialog choice (Continue / Return to menu)
     * via M11_GameView_ClearSessionTimerForcedPause(). */
    int sessionTimerForcedPauseDialogActive;
    /* Latched while a reminder overlay is on screen.  Cleared when
     * the user dismisses the reminder or the forced-pause dialog
     * takes precedence. */
    int sessionTimerReminderOverlayActive;

    /* Source transient leader-hand object.  Mirrors DM1
     * G4055_s_LeaderHandObject at V1 presentation/runtime level: this
     * is the mouse-held object, distinct from any champion inventory
     * ready/action-hand slot.  `leaderHandObjectPresent == 0` means
     * G4055_s_LeaderHandObject.Thing is C0xFFFF_THING_NONE. */
    int leaderHandObjectPresent;
    unsigned short leaderHandThing;
    int leaderHandIconIndex;
    char leaderHandObjectName[32];
    int pointerPositionKnown;
    int pointerX;
    int pointerY;
    /* Host-side Button II modifier state for Theron's simplified movement. */
    int theronButtonIIHeld;
    /* Host observation only. This is not a source IRQ latch. */
    uint8_t theronHostMotionPad;
    int theronHostMotionSampleValid;
    /* IO.C F0070/G0599: transient formation icon, never a G4055 item. */
    unsigned int dm1HeldChampionIconOrdinal;
    /* COMMAND.C G0449 selects the source slot on button-down; a later
     * button-up may place the carried raw Thing through another G0449 slot. */
    int v1InventoryDragActive;
    int v1InventoryDragSourceSlotBox;

    /* Source inventory open-chest state.  Mirrors ReDMCSB
     * G0426_T_OpenChest at the V1 presentation bridge: THING_NONE means
     * no chest panel is currently open; otherwise the value is the
     * container thing whose action-hand icon must render as C145 while
     * the inventory panel is open.  v1OpenChestOpenedByEye preserves the
     * CHEST.C F0333 lines 43-46 P0694_B_PressingEye branch: the eye route
     * opens the C025 chest panel without drawing C145 into C09. */
    unsigned short v1OpenChestThing;
    int v1OpenChestOpenedByEye;
    /* CHEST.C F0333/F0334: G0425 preserves holes until close-time relinking. */
    unsigned short v1OpenChestSlots[8];
    unsigned short v1OpenChestSlotsOwner;
    int v1OpenChestSlotsValid;
    /* ReDMCSB PANEL.C F0352/F0353 distinguishes the short-lived pressed-eye
     * presentation from the durable chest-panel state.  This is deliberately
     * transient: a mouse release redraws F0347's normal action-hand panel and
     * must never leak a held-eye visual into a save or a later click. */
    int v1EyePressActive;
    /* I34E PANEL.C F0349/F0350 and CLIKVIEW.C F0664: source hold
     * ownership, independent of the paid food animation. View-only ABI. */
    /* F0352's inline F0022(8) owns its own VGA phase/continuation;
     * neither FOODpending nor G0301/GameTick is reused as this wait. */
    int dm1EyeDelayPending;
    int dm1EyeLookingIcon;
    unsigned int dm1EyeDelayRemaining;
    uint64_t dm1SourceHoldVblankPhase;
    int dm1PressingMouth;
    int dm1PressingClosedWall;
    int dm1IgnoreMouseMovements;
    int dm1SourcePointerHidden;
    /* G0424 is visible; G2008 owns C081 while FOOD temporarily covers it. */
    int dm1VisiblePanel;
    int dm1NormalPanel;
    /* G0425 remains a source slot array after F0334 clears G0426.
     * Nonzero ordinal owns this closed-cache lifetime, never a container. */
    int dm1ClosedChestSlotsChampionOrdinal;
    struct M11_Dm1CurrentMouseProvider dm1CurrentMouse;
    struct M11_Dm1SourceHoldClockProvider dm1SourceHoldClock;
    uint64_t dm1SourceHoldLastMs;
    int dm1SourceHoldClockValid;


    /* Acting-champion ordinal.  Mirrors DM1
     * G0506_ui_ActingChampionOrdinal exactly: 0 = no champion is
     * acting (idle action area with four action-hand icon cells,
     * F0387 icon-mode branch).  1..N = champion at index N-1 has
     * been activated by a click on their action-hand cell and the
     * action area is in menu mode (F0387 menu-mode branch,
     * rendering graphic 10 + champion name + up to three action
     * names from the item's ActionSet).
     *
     * Toggled by M11_GameView_HandlePointer when a click falls
     * inside an action-hand icon cell.  Cleared automatically
     * when the acting champion dies, is replaced, or the party
     * enters rest — matches F0388_MENUS_ClearActingChampion
     * semantics (the subset we currently model).
     *
     * Ref: ReDMCSB MENU.C F0389_MENUS_SetActingChampion,
     *      F0388_MENUS_ClearActingChampion,
     *      ACTIDRAW.C F0387_MENUS_DrawActionArea menu-mode branch. */
    unsigned int actingChampionOrdinal;
    /* MENU.C F0389 builds G0713 once; F0387 and F0391 share that list. */
    DM1_V1_ActionListPc34 dm1ActingActionList;
    unsigned int dm1ActingActionListOwnerOrdinal;
    int dm1ActingActionCount;
    int dm1ActingNativeMenuBox[4]; /* selected C560 x,y,width,height */
    /* DM1 keeps the menu that was open when the party fell asleep on the
     * screen until it wakes (GAMELOOP.C:84-87, F0390:751-760). */
    unsigned int dm1RestingMenuOrdinal;
    unsigned char dm1RestingMenuActions[3];
    int dm1RestingNativeMenuBox[4];
    /* ReDMCSB MENU.C G0491 + F0407 / TIMELINE.C F0253 bounded
     * action-lock mirror.  DM1 disables a champion's action icon
     * after most F0407 actions and re-enables it when the action
     * timer expires.  M11 keeps the visible lockout as transient state;
     * the paired ChampionState_Compat actionDefense/actionIndex fields carry
     * the ReDMCSB F0391/F0253 defense modifier across runtime/save paths. */
    unsigned char actionDisabledTicks[CHAMPION_MAX_PARTY];
    unsigned char actionDisabledIndex[CHAMPION_MAX_PARTY];
    unsigned char actionEnableSlotOrdinal[CHAMPION_MAX_PARTY];
    unsigned char pendingShootReadyHandRefill[CHAMPION_MAX_PARTY];
    DM1_V1_LiveActionEffectsPc34 dm1LiveActionEffects;

    /* DM1 V1 VBlank-based timing state.
     * Simulates the PAL 50Hz VBlank interrupt handler (VBLANK.C:F0577)
     * and the game loop tick gate (GAMELOOP.C:F0002).
     * Authentic interval: 10 VBlanks * 20ms = 200ms per game tick. */
    DM1_V1_VBlankTimingState vblankTiming;

    /* DM1 V1 Save/Load menu state.
     * Tracks ESC-triggered save dialog matching ReDMCSB
     * C140_COMMAND (LOADSAVE.C F0433). */
    struct DM1SaveMenuContext saveMenu;
    uint32_t dm1GameID;  /* Persistent game ID for save file matching */
    int dm1MusicOn;      /* ReDMCSB G2024_B_PendingMusicOn runtime state */

    DM1_V1_F0740F0743MusicSourcePc34 dm1MusicSource;
    DM1_V1_F0740F0743MusicStatePc34  dm1MusicState;
    DM1_V1_F0740F0743MusicDriverPc34 dm1MusicDriver;
    int dm1MusicSourceBound;

    /* DM1 V2 Phase 5 smooth movement camera state.
     * These fields carry the presentation-layer interpolation offsets
     * produced by dm1_v2_camera_controller_pc34 between V1 movement
     * ticks.  The game state (party.mapX/Y, direction, cooldowns,
     * sensors, creature AI, redraw cadence) is untouched.
     *
     * camera_offset_x/y: pixel-space sub-grid camera nudge (0 when idle).
     *   Source-lock: DUNGEON.C:1371-1391 applies direction-step tables
     *   to produce discrete map coordinates; DUNVIEW.C:8606-8612 renders
     *   from those coordinates without any presentation offset.
     *   camera_offset is V2-only presentation smoothing.
     *
     * camera_interpolated_facing: 8-way facing (0..7) sampled during
     *   a turn animation.  Source-lock: GAMELOOP.C:90 redraws from
     *   G0308_i_PartyDirection (discrete).  V2 turns interpolate the
     *   visual facing without changing creature/sensor timing.
     *
     * camera_duration_ms: configured camera animation duration.
     *   Default 96ms (~2 V1 ticks) from dm1_v2_movement_command_adapter.
     *
     * Source anchors: COMMAND.C:2096-2106 cooldown gate, CLIKMENU.C:278-329
     * collision, MOVESENS.C:752-818 sensor/scent, GAMELOOP.C:69-155
     * timeline/redraw cadence.
     *
     * p5_camera: private camera controller for V2 presentation interpolation.
     *   Initialized in M11_GameView_Init, ticked in m11_apply_dm1_v1_pipeline_tick
     *   after each accepted movement command.  When smoothing is disabled the
     *   camera stays inactive and camera_offset_x/y remain zero (V1 path unchanged).
     *   This must embed the full DM1_V2_CameraController, including completion
     *   callback fields read by dm1_v2_camera_tick(). */
    int camera_offset_x;
    int camera_offset_y;
    int16_t camera_interpolated_facing;
    int camera_duration_ms;
    DM1_V2_CameraController p5_camera;

    /* Nexus V1 engine — active when sourceKind == M11_GAME_SOURCE_NEXUS_DGN.
     * Owned by nexus_v1_launcher.c (singleton). */
    struct Nexus_V1_Engine *nexusEngine;
    void *nexusTitleScreen; /* Nexus_TitleScreen*, owned by M11 startup. */
    void *nexusBkrMenu; /* Owned source-bound Saturn backup selection. */
    Nexus_V1_LightRuntime nexusLightRuntime;
    int nexusLightRuntimeReady;
    struct {
        int level_loaded;
        int party_x, party_y, party_dir;
        int tick_count;
        int title_active;
        int title_loaded;
        int title_frame;
        /* Evidence-bounded Japanese retail title choice, independent of the
         * generic Firestaff startup/save menu. */
        Nexus_V1_RetailTitleMenuState retail_title_menu;
        int champion_select_active;
        int champion_cursor;
        int champion_select_frame;
        /* Retail Z toggles the hand pointer. Click/action routing remains
         * gated until the Saturn callback owners are traced. */
        int hand_pointer_active;
        /* Desktop mouse visibility is independent of keyboard pointer mode. */
        int desktop_pointer_active;
        int hand_pointer_x;
        int hand_pointer_y;
        int hand_pointer_fixed_x;
        int hand_pointer_fixed_y;
        int hand_pointer_fixed_valid;
        int hand_pointer_position_known;
        int hand_pointer_repeat_ticks;
        int startup_save_select_active;
        int startup_save_selected_row;
        int startup_save_row_count;
        unsigned int startup_save_slot_mask;
        char startup_save_dir[512];
        int startup_runtime_handoff_ready;
        int startup_dgn_render_ready;
        int startup_hud_ready;
        /* Source geometry is observable separately from Saturn HUD readiness. */
        int startup_hud_geometry_source_bound;
        int startup_hud_layout_count;
        int startup_hud_hit_rect_count;
        int startup_dgn_render_command_count;
        int startup_dgn_render_blocked;
        int startup_host_caller_ready;
        int startup_host_capture_ready;
        int startup_menu_capture_uses_real_assets;
        int startup_host_dgn_ready;
        int startup_host_execute_startup_draws;
        int startup_host_execute_dgn_draws;
        int startup_bpk_handoff_consumed;
        int startup_prs3_blocker_consumed;
        int startup_dgn_handoff_consumed;
        int startup_no_fallback_visuals_enforced;
        int startup_suppress_fallback_visuals;
        int startup_suppress_legacy_placeholder_visuals;
        int startup_full_start_package_consumed;
        int startup_bundle_consumed;
        int startup_display_callers_use_package_receipt;
        int startup_saturn_timing_exact;
        int startup_saturn_capture_frames_exact;
        int startup_saturn_warning_frame;
        int startup_saturn_title_capture_frame;
        int startup_saturn_save_capture_frame;
        int startup_saturn_champion_capture_frame;
        int startup_saturn_dungeon_capture_frame;
        int startup_saturn_title_ready_frame;
        int startup_saturn_gameover_capture_frame;
        int startup_host_active_capture_frame;
        int startup_host_saturn_active_capture_frame;
        int startup_host_route_consumes_active_capture_frame;
        int startup_host_route_consumes_dungeon_capture_frame;
        int startup_host_route_capture_matrix_ready;
        int startup_host_route_capture_matrix_exact;
        int startup_host_saturn_non_title_capture_count;
        unsigned int startup_host_saturn_non_title_capture_mask;
        unsigned int startup_host_saturn_expected_capture_mask;
        int startup_title_timing_frame;
        int startup_title_timing_frame_max;
        int startup_title_timing_ready;
        int startup_package_capture_consumed;
        int startup_package_route_matches_capture_route;
        int startup_host_route_consumes_package_route;
        int startup_host_route_consumes_capture_matrix;
        int startup_dgn_route_consumes_startup_package;
        int startup_dgn_route_saturn_capture_exact;
        int startup_host_ownership_route_matches_capture_route;
        int startup_package_route_consumes_host_ownership;
        int startup_dgn_route_consumes_host_ownership;
        int startup_route_consumption_complete;
        int startup_non_title_saturn_capture_route_complete;
        int startup_dungeon_route_consumption_complete;
        int startup_save_route_consumes_package_capture;
        int startup_champion_route_consumes_package_capture;
        int startup_dungeon_route_consumes_package_capture;
        int startup_save_route_saturn_capture_exact;
        int startup_champion_route_saturn_capture_exact;
        int startup_dungeon_route_saturn_capture_exact;
        int startup_save_host_package_route_complete;
        int startup_champion_host_package_route_complete;
        int startup_dungeon_host_package_route_complete;
        unsigned int startup_host_package_route_complete_mask;
        unsigned int startup_host_package_route_expected_mask;
        int startup_host_package_route_matrix_complete;
        int startup_single_saturn_owner_ready;
        int startup_title_menu_capture_route_joined;
        int startup_runtime_dgn_route_joined;
        int startup_blocked_route_suppresses_all_draws;
        int startup_copied_draw_command_count;
        int startup_copied_dgn_render_command_count;
        int startup_copied_dgn_material_plan_complete;
        int startup_dgn_viewport_host_route_ready;
        int startup_dgn_viewport_host_route_status;
        int startup_dgn_viewport_host_package_consumed;
        int startup_dgn_viewport_host_route_consumed;
        int startup_dgn_viewport_host_blocks_runtime;
        int startup_dgn_viewport_host_written_pixels;
        int startup_dgn_viewport_host_rasterized_commands;
        int startup_dgn_viewport_host_material_surfaces;
        /* M11 only presents the DGN plan supplied by the Nexus startup
         * host route. Keeping the accepted plan here lets a champion start
         * or save-resume enter the dungeon without falling back to the
         * generic Nexus viewport. */
        Nexus_V1_DgnRenderCommand
            startup_dgn_render_commands[NEXUS_V1_DGN_VIEW_RENDER_MAX_COMMANDS];
        int startup_dgn_render_cached_count;
    } nexusState;

    /* Theron's Quest V1 runtime — active when sourceKind ==
     * M11_GAME_SOURCE_THERON_TRACK02. Opaque here so the public M11 state
     * does not expose Theron-private implementation headers. */
    void *theronCampaign; /* Theron's Quest on the DM1 engine (M11-owned) */
    void *theronNativeFrontend; /* M11-owned native session and host resources */
    void *theronBootProfile;  /* Theron_V1_BootProfile* */
    void *theronWorld;        /* Theron_V1_World* */
    void *theronViewport;     /* Theron_V1_Viewport* */
    void *theronAssets;       /* TrAssetBundle* */
    /* Scanner-issued CUE -> verified Track 02 -> IPL/stage-two provenance.
     * Present only for strict raw CUE launches; plain media has a zero receipt. */
    Theron_Track02StartupLoaderReceipt theronTrack02LoaderReceipt;
    Theron_Track01CddaHandoff theronTrack01CddaHandoff;
    Theron_Track01CddaStream theronTrack01CddaStream;
    /* Bounded Track 01 bytes loaded from the selected virtual archive member.
     * M11 owns this buffer for the lifetime of the CDDA handoff. */
    uint8_t *theronTrack01CddaAudioBytes;
    size_t theronTrack01CddaAudioSize;
    struct {
        int level_loaded;
        int party_x, party_y, party_dir;
        int tick_count;
        int selected_dungeon;
        int companion_count;
        int startup_phase;
        int startup_cursor;
        int selected_mirrors_mask;
        int selected_mirror_order[3];
        int save_resume_verdict;
        int save_resume_claim;
        int save_resume_active_slot;
        int save_resume_srm_active_slot;
        int save_resume_srm_import_status;
        int save_resume_srm_current_dungeon;
        int save_resume_srm_current_level;
        int save_resume_srm_quest_mask;
        int save_resume_continue_focus;
        int save_resume_tqsv_slots;
        int save_resume_srm_slots;
        char save_resume_srm_root[512];
        int startup_roster_name_count;
        int startup_roster_name_status;
        int startup_media_ready;
        int startup_media_track02_variant;
        char startup_media_track02_md5[33];
        size_t startup_media_track02_size;
        int startup_bitmap_decode_status;
        int startup_bitmap_sample_count;
        unsigned int startup_bitmap_route_mask;
        size_t startup_bitmap_nonzero_pixel_count;
        uint32_t startup_bitmap_checksum;
        int startup_bitmap_title_route_ready;
        int startup_bitmap_stage_route_ready;
        int startup_bitmap_soul_room_route_ready;
        int startup_bitmap_forcefield_route_ready;
        int startup_bitmap_atlas_ready;
        int startup_bitmap_atlas_route_count;
        unsigned int startup_bitmap_atlas_route_mask;
        size_t startup_bitmap_atlas_tile_count;
        size_t startup_bitmap_atlas_nonzero_pixel_count;
        uint32_t startup_bitmap_atlas_checksum;
        Theron_Track02StartupBitmapAtlas startup_bitmap_atlas;
        int startup_bitmap_title_sample_count;
        int startup_bitmap_stage_sample_count;
        int startup_bitmap_soul_room_sample_count;
        int startup_bitmap_forcefield_sample_count;
        size_t startup_bitmap_title_nonzero_pixel_count;
        size_t startup_bitmap_stage_nonzero_pixel_count;
        size_t startup_bitmap_soul_room_nonzero_pixel_count;
        size_t startup_bitmap_forcefield_nonzero_pixel_count;
        uint32_t startup_bitmap_title_checksum;
        uint32_t startup_bitmap_stage_checksum;
        uint32_t startup_bitmap_soul_room_checksum;
        uint32_t startup_bitmap_forcefield_checksum;
        int startup_font_tiles_ready;
        Theron_Track02FontTileReceipt startup_font_tile_receipt;
        char startup_roster_names[8][16];
        char startup_roster_titles[8][32];
        int startup_text_prompt_count;
        int startup_text_prompt_status;
        char startup_text_prompt[40];
        /* External capture evidence may only publish route readiness. These
         * flags never authorize a decoder, renderer, or fallback surface. */
        int capture_campaign_admission_valid;
        int capture_campaign_startup_ready;
        int capture_campaign_soul_room_ready;
        int capture_campaign_dungeon_ready;
        int capture_campaign_track02_variant;
        char capture_campaign_track02_md5[33];
        char capture_campaign_trace_md5[33];
        char capture_campaign_bundle_md5[THERON_V1_TRACK02_CAPTURE_TARGET_COUNT][33];
        uint32_t capture_campaign_dungeon_window_checksum;
        /* Descriptor-selected later CD records are opaque provenance only.
         * These fields cannot authorize a level/object decoder or draw. */
        int sector_record_admission_valid;
        int sector_record_dungeon_ready;
        int sector_record_track02_variant;
        char sector_record_track02_md5[33];
        uint32_t sector_record_track02_record;
        uint32_t sector_record_user_data_hash;
        uint32_t sector_record_raw_sector_checksum;
        uint32_t sector_record_campaign_layout_epoch;
        uint32_t sector_record_media_scan_epoch;
        Theron_V1Track02SectorRecordCorpusDiscoveryReceipt sector_record_corpus;
        int sector_record_corpus_bound;
        /* The first dungeon handoff may retain only descriptor-proven record
         * provenance. This is not a decoded level/object world or draw gate. */
        int first_dungeon_record_world_admission_valid;
        int first_dungeon_level_object_opaque_ready;
        int first_dungeon_record_track02_variant;
        char first_dungeon_record_track02_md5[33];
        uint32_t first_dungeon_stage3_record;
        size_t first_dungeon_descriptor_ordinal;
        uint16_t first_dungeon_descriptor_selector;
        uint32_t first_dungeon_descriptor_source_hash;
        uint32_t first_dungeon_resolved_record;
        uint32_t first_dungeon_record_user_data_hash;
        uint32_t first_dungeon_raw_sector_checksum;
        uint16_t first_dungeon_loader_caller_pc;
        uint16_t first_dungeon_loader_return_pc;
        uint8_t first_dungeon_loader_caller_opcode;
        uint16_t first_dungeon_loader_caller_target;
        uint16_t first_dungeon_loader_post_return_pc;
        uint16_t first_dungeon_loader_post_return_next_pc;
        uint8_t first_dungeon_loader_record_cl;
        uint8_t first_dungeon_loader_record_dl;
        uint8_t first_dungeon_loader_record_ch;
        uint8_t first_dungeon_loader_sector_count;
        uint32_t first_dungeon_campaign_layout_epoch;
        uint32_t first_dungeon_media_scan_epoch;
        /* Capture output identities may reach presentation only as a strict
         * no-draw witness. They do not retain palette values or bitmap bytes. */
        int first_dungeon_bitmap_palette_capture_bound;
        int first_dungeon_bitmap_palette_presentation_no_draw;
        uint32_t first_dungeon_bitmap_palette_plan_identity;
        uint32_t first_dungeon_cd_read_record;
        uint32_t first_dungeon_bitmap_palette_descriptor_record;
        size_t first_dungeon_loader_output_raw_offset;
        size_t first_dungeon_loader_output_bytes;
        uint32_t first_dungeon_loader_output_identity;
        uint32_t first_dungeon_palette_output_identity;
        uint32_t first_dungeon_bitmap_transfer_identity;
        size_t first_dungeon_destination_offset;
        size_t first_dungeon_destination_bytes;
        uint32_t first_dungeon_bitmap_destination_identity;
        uint32_t first_dungeon_bitmap_palette_layout_epoch;
        uint32_t first_dungeon_bitmap_palette_scan_epoch;
        int dungeon_capture_plan_bound;
        int dungeon_capture_required;
        int dungeon_capture_resume_ready;
        uint32_t dungeon_capture_plan_identity;
        /* Canonical direct-media receipt retained only while startup is
         * capture-required/no-draw, so an unchanged rescan may advance epoch. */
        Theron_V1Track02RawMediaIntakeReceipt startup_capture_media;
        int startup_capture_media_bound;
        Theron_V1Track02HandoffArtifactCorpusReceipt handoff_artifact_corpus;
        int handoff_artifact_corpus_bound;
        uint32_t handoff_artifact_corpus_scan_epoch;
        /* Immutable G8 FIFO provenance. This is capture-required/no-draw
         * metadata and is intentionally not a loader-output consumer input. */
        Theron_V1Track02G8FifoCaptureBindingReceipt g8_fifo_capture_binding;
        int g8_fifo_capture_binding_bound;
        uint32_t g8_fifo_capture_binding_scan_epoch;
        /* Original later $e009 output bound at launch. This remains opaque
         * CD_READ/loader provenance and can never enable drawing. */
        int handoff_loader_capture_bound;
        uint32_t handoff_loader_capture_record;
        uint16_t handoff_loader_capture_destination;
        uint16_t handoff_loader_capture_caller_pc;
        uint16_t handoff_loader_capture_return_pc;
        uint16_t handoff_loader_capture_post_return_pc;
        uint16_t handoff_loader_capture_post_return_next_pc;
        uint8_t handoff_loader_capture_record_cl;
        uint8_t handoff_loader_capture_record_dl;
        uint8_t handoff_loader_capture_record_ch;
        uint8_t handoff_loader_capture_sector_count;
        size_t handoff_loader_capture_span_bytes;
        uint32_t handoff_loader_capture_span_checksum;
        uint32_t handoff_loader_capture_plan_identity;
        int live_loader_route_admission_valid;
        int live_loader_soul_room_ready;
        int live_loader_dungeon_ready;
        uint32_t live_loader_route_epoch;
        uint32_t live_loader_campaign_layout_epoch;
        uint32_t campaign_media_scan_epoch;
        uint32_t live_loader_media_scan_epoch;
        uint32_t live_loader_capture_plan_identity;
        uint32_t live_loader_final_track02_record;
        size_t live_loader_final_raw_sector;
        char live_loader_source_trace_md5[33];
        char live_loader_event_log_md5[33];
        Theron_V1SrmCampaignReplayReceipt srm_campaign_replay;
        int srm_campaign_replay_bound;
        size_t srm_campaign_replay_size_bound;
        uint32_t srm_campaign_replay_fnv_bound;
        Theron_V1SrmLaunchDiscoveryReceipt srm_launch_discovery;
        int srm_launch_discovery_bound;
        Theron_V1Track02LaunchTraceIdentityReceipt launch_trace_identity;
        int launch_trace_identity_bound;
        Theron_V1Track02TraceBundleReceipt trace_bundle;
        int trace_bundle_bound;
    } theronState;

    /* CSB (Chaos Strikes Back) V1 runtime — active when sourceKind ==
     * M11_GAME_SOURCE_CSB_BOOT. Opaque here so the public M11 state
     * does not expose CSB-private implementation headers. Populated by
     * M11_GameView_Start() after csb_v1_boot_enter_game() succeeds;
     * csbBootProfile owns the live CSB_V1_RuntimeProfile and any loaded
     * DUNGEON.DAT handle. */
    void *csbBootProfile;     /* CSB_V1_BootProfile* */
    /* Session-owned, allocated on the first native F31 magic-map draw. */
    void *csbMagicMapPresentation;
    /* Separate HINTLOAD/HINTMAIN Atari R1 program state. */
    void *csbHintOracleRuntime;
    void *csbHintOracleSaveInfo;
    /* Fresh CSB starts retain the source-owned C001--C040 session until
     * ENTRANCE.C F0807 has published the terminal live-HUD receipt. A
     * direct PC34 save restore is the documented LOADSAVE.C route and does
     * not replay title/entrance media. */
    void *csbStartupRuntimeSession; /* CSB_V1_StartupRuntimeAssetSession_PC34* */
    void *csbStartupRuntimeAssetSession; /* legacy M11 spelling */
    /* CSB's GRAPHICS.DAT IMG3 floor/ceiling records use a different decoder
     * from the generic DM1 asset cache. These two decoded source rasters are
     * owned by the live M11 session and released on shutdown. */
    unsigned char *csbViewportFloorPixels;
    unsigned char *csbViewportCeilingPixels;
    int csbViewportFloorWidth;
    int csbViewportFloorHeight;
    int csbViewportCeilingWidth;
    int csbViewportCeilingHeight;
    int csbViewportFloorSet;
    /* PC3.4 GRAPHICS.DAT C093..C107: active F0128 wall-set cells. Their
     * dimensions vary by view square, so they cannot use the DM1 test atlas. */
    unsigned char *csbViewportWallPixels[15];
    int csbViewportWallWidths[15];
    int csbViewportWallHeights[15];
    int csbViewportWallSet;
    /* ENTRANCE.C F0797 renders its transient C255 aperture from the
     * startup wall cache, before a campaign map owns F0128's materials. */
    int csbFmtownsStartupWallSetActive;
    uint32_t csbStartupExpectedPackageIdentity;
    /* Source identity whose IMG2/LZW C009..C013 HUD rasters currently own
     * the shared asset cache.  Dimensions alone cannot distinguish a stale
     * generic DM1 decode from CSB's verified PC3.4 pixels. */
    uint32_t csbRuntimeHudMaterialPackageIdentity;
    /* Dynamic F0114/F0115 surfaces use the CSB PC3.4 decoder too.  Keep a
     * compact package-scoped ownership map so presentation never repeatedly
     * re-decodes the same source graphic on every frame. */
    uint32_t csbRuntimeSourceGraphicsPackageIdentity;
    uint64_t csbRuntimeSourceGraphicsBound[
        (M11_ASSET_CACHE_SLOTS + 63u) / 64u];
    uint64_t csbRuntimeSourceGraphicsRejected[
        (M11_ASSET_CACHE_SLOTS + 63u) / 64u];
    int csbStartupF0128EntranceBound;
    uint32_t csbStartupF0128EntranceSourceTick;
    uint32_t csbStartupF0128EntranceSessionGeneration;
    CSB_V1_ViewportFirstFrameMaterializationReceipt
        csbStartupF0128EntranceMaterialReceipt;
    CSB_V1_ViewportFirstFrameRasterReceiptPc34
        csbStartupF0128EntranceRasterReceipt;
    uint8_t csbStartupF0128EntrancePixels[224 * 136];
    /* Boot-owned release evidence is retained with the source session. M11
     * may present title, entrance, or HUD material only while this receipt
     * and its advancing capture lifecycle still name that same session. */
    CSB_V1_StartupReleaseAppCaptureReceipt_PC34
        csbStartupReleaseAppCaptureReceipt;
    CSB_V1_StartupReleaseLifecycleReceipt_PC34
        csbStartupReleaseLifecycleReceipt;
    /* Ordinary CSB startup has no DSA requirement. A CSBWin DSA-save route
     * opts in here and remains fail-closed unless this receipt stays current. */
    CSB_V1_CSBWinDSASaveRuntimeHandoffReceipt_PC34
        csbDsaSaveRuntimeReceipt;
    int csbDsaSaveRuntimeRouteRequired;
    CSB_V1_CSBWinDSARestoredTimerExecutionReceipt_PC34
        csbDsaRestoredTimerTransactionReceipt;
    int csbDsaRestoredTimerTransactionRequired;
    /* Direct native F0435 reloads retain this separate source receipt. */
    CSB_V1_BootOriginalSaveRuntimeReceipt_PC34
        csbOriginalSaveRuntimeReceipt;
    int csbOriginalSaveRuntimeReceiptRequired;
    int csbStartupTimelineRequired;
    int csbStartupLiveHudAuthorized;
    uint32_t csbStartupTerminalSourceTick;
    uint32_t csbStartupTerminalGeneration;
    /* F0908 owns this exact raw PC34 SWSH sample.  It is copied from the
     * selected CSB package so the draw loop never consults a generic sound
     * bank or an invented cue. */
    unsigned char csbStartupSwooshBytes[9078];
    int csbStartupSwooshBytesBound;
    uint32_t csbStartupSwooshHash;
    int csbStartupSwooshPlayConsumed;
    int csbStartupSwooshReleaseConsumed;
    int csbStartupEntranceMusicTransitionConsumed;
    /* FM Towns F2275 title owner. TITLE.ANM is retained only after the
     * selected profile's real asset root has admitted it; no PC34 startup
     * session or generated title surface may substitute for these pixels. */
    uint8_t *csbFmtownsTitleBytes;
    size_t csbFmtownsTitleByteCount;
    /* F2275's TD/TR request playing through the authenticated FM Towns
     * CUE/IMG pair materialized with this launch. */
    int csbFmtownsCddaPlaying;
    int csbFmtownsCddaPaused;
    uint32_t csbFmtownsCddaSourceMsRemaining;
    /* F2262 is an interrupt owner independent of the current ANM. */
    CSB_V1_FmtownsCddaFade csbFmtownsCddaFade;
    uint32_t csbFmtownsCddaFadeAccumulatorUs;
    int csbFmtownsCddaFadeInitialized;
    CSB_V1_FmtownsAnmPlayback csbFmtownsTitlePlayback;
    CSB_V1_FmtownsAnmFrameReceipt csbFmtownsTitleFrameReceipt;
    uint8_t csbFmtownsTitlePixels[CSB_FMTOWNS_ANM_FRAME_PIXELS];
    CSB_V1_FmtownsSwoosh csbFmtownsSwoosh;
    const uint8_t *csbFmtownsSwooshPcm;
    int csbFmtownsSwooshActive;
    uint32_t csbFmtownsSwooshAccumulatorUs;
    uint32_t csbFmtownsTimerAAccumulatorUs;
    /* F0442 credits waits on video VBlank, independently of Timer A. */
    uint32_t csbFmtownsCreditsVblankPhase;
    int csbFmtownsCreditsInputPending;
    uint16_t csbFmtownsFrameTimerARemaining;
    int csbFmtownsTitleBound;
    int csbFmtownsTitleFinished;
    int csbFmtownsStoryActive;
    /* STARTUP2.C F0750 runs ENDING.ANM synchronously after a winning F31
     * game and terminates afterwards.  Keep that return mode distinct from
     * the standalone TITLE/STORY owner's SWITCHTW return. */
    int csbFmtownsEndingActive;
    int csbFmtownsEndingFinished;
    /* The standalone FM Towns title returns to SWITCHTW.EXP. Its two pages
     * and buttons remain executable-owned IMG2 streams, never host text. */
    uint8_t *csbFmtownsSwitchBytes;
    size_t csbFmtownsSwitchByteCount;
    CSB_V1_FmtownsSwitchReceipt csbFmtownsSwitchReceipt;
    uint8_t csbFmtownsSwitchPixels[CSB_FMTOWNS_SWITCH_PIXELS];
    /* SWITCHTW owns the last hardware palette before CHTWE/CHTWJ enters
     * ENTRANCE.C.  Retain the source six-bit values across release of the
     * switch executable; the F31 entrance/runtime must never fall back to a
     * PC VGA special palette. */
    uint8_t csbFmtownsEntrancePaletteRgb6[16][3];
    int csbFmtownsEntrancePaletteValid;
    /* 0 closed, 1 Load/Cancel, 2 Japanese preliminary OK, 3 damaged-save OK. */
    int csbFmtownsResumeDialogActive;
    /* F31 F0441: C436 waits 20 VBlanks before F0435, without F0438. */
    int csbFmtownsResumePending;
    /* Atari ST/Amiga F0441: VBlanks left of F0022_MAIN_Delay(20) after
     * the entrance's Resume button, before F0435 loads the saved game. */
    int csbEntranceResumeDelay;
    uint8_t csbFmtownsDungeonPaletteRgb6[6][16][3];
    /* F31 G8183 dungeon registers belong to the game session. LIGHT3
     * omits register 0x17, so its value survives source palette changes. */
    uint8_t csbFmtownsDungeonRegistersRgb6[16][3];
    int csbFmtownsDungeonPalettesValid;
    CSB_V1_FmtownsSwitchLanguage csbFmtownsSwitchLanguage;
    CSB_V1_FmtownsSwitchLanguage csbFmtownsSwitchReturnLanguage;
    uint16_t csbFmtownsSwitchVblanksRemaining;
    uint32_t csbFmtownsSwitchVblankPhase;
    int csbFmtownsSwitchBound;
    /* C06_CEDT's first editor page stays separate from SWITCHTW and uses
     * the verified C09_ICON palette from the selected retail utility image. */
    uint8_t csbFmtownsUtilityPixels[CSB_V1_FMTOWNS_UTILITY_SCREEN_PIXELS];
    /* F31J C06's native TBIOS chooser is a distinct 640x400 surface.  Keep
     * it heap-owned so the normal M11 320x200 game state is unchanged. */
    uint8_t *csbFmtownsUtilityJapanesePixels;
    int csbFmtownsUtilityJapaneseActive;
    uint8_t csbFmtownsUtilityPaletteRgb6
        [CSB_V1_FMTOWNS_UTILITY_ICON_PALETTE_COLOR_COUNT][3];
    CSB_V1_FmtownsUtilityHandoffReceipt csbFmtownsUtilityHandoffReceipt;
    CSB_V1_FmtownsUtilitySaveMappingReceipt csbFmtownsUtilitySaveMappingReceipt;
    CSB_V1_FmtownsUtilityMenuReceipt csbFmtownsUtilityMenuReceipt;
    CSB_V1_FmtownsUtilityGameSourceReceipt csbFmtownsUtilityGameSourceReceipt;
    CSB_V1_FmtownsUtilityFontReceipt csbFmtownsUtilityFontReceipt;
    CSB_V1_PartyState csbFmtownsUtilityParty;
    CSB_V1_FmtownsStartupPortraitReceipt csbFmtownsUtilityPortraitReceipt;
    CSB_V1_FmtownsUtilityCmpHeader csbFmtownsUtilityCmpHeader;
    CSB_V1_FmtownsUtilityPortraitCatalog csbFmtownsUtilityPortraitCatalog;
    uint8_t csbFmtownsUtilityOriginalPortraits
        [CSB_V1_FMTOWNS_STARTUP_PORTRAIT_COUNT]
        [CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES];
    uint8_t csbFmtownsUtilityUndoPortrait
        [CSB_V1_FMTOWNS_STARTUP_PORTRAIT_BYTES];
    uint8_t csbFmtownsUtilityPortraitModified[CSB_V1_FMTOWNS_STARTUP_PORTRAIT_COUNT];
    int csbFmtownsUtilityUndoModified;
    int csbFmtownsUtilityUndoAvailable;
    int csbFmtownsUtilityStrokeActive;
    int csbFmtownsUtilityPaletteDragActive;
    int csbFmtownsUtilityStrokeX;
    int csbFmtownsUtilityStrokeY;
    uint16_t csbFmtownsUtilitySelectedChampion;
    uint8_t csbFmtownsUtilitySelectedColor;
    CSB_V1_FmtownsUtilityFilePicker csbFmtownsUtilityFilePicker;
    int csbFmtownsUtilityFilePickerActive;
    /* C06 starts by selecting C0_GAME_SOURCE.  It cannot expose the editor
     * before an independently admitted original game-save medium is read. */
    int csbFmtownsUtilityGameSourceDialogActive;
    int csbFmtownsUtilityGameSaveMediumDialogActive;
    /* Japanese C06 source selection: 0 chooser, 1 missing, 2 loading,
     * 3 damaged, 4 acknowledged, 5 ready to restore the chooser. */
    int csbFmtownsUtilityCsbDialogStage;
    /* F7004 calls F7051 and returns to the editor on cancellation. */
    int csbFmtownsUtilitySourceFromEditor;
    int csbFmtownsUtilityJapaneseEditorActive;
    uint16_t csbFmtownsUtilityAckVblanksRemaining;
    uint32_t csbFmtownsUtilityAckVblankPhase;
    /* Text of save dialog stages 2..4 (error) and 11 (please wait). */
    CSB_V1_FmtownsUtilityMessage csbFmtownsUtilityMessage;
    /* CEDT001.C F7001's GAME / PORTRAIT / CANCEL dialog. */
    int csbFmtownsUtilitySaveDialogActive;
    /* CEDT001.C F7004's distinct GAME / PORTRAIT / CANCEL dialog. */
    int csbFmtownsUtilityLoadDialogActive;
    /* CEDT006.C F7027/F7041 text cursor state. -1 means no C06 field owns
     * host keyboard text. */
    int csbFmtownsUtilityEditField;
    uint8_t csbFmtownsUtilityEditCharacterIndex;
    int csbFmtownsUtilityTextCursorVisible;
    uint8_t csbFmtownsUtilityTextCursorVblanksRemaining;
    int csbFmtownsUtilityBound;
    /* The selected SWITCHTW Game exit is a separate F31 C03_GAME program.
     * Retain its verified identity alongside the launch gate so M11 can open
     * the source-owned entrance session only after CHTWE/CHTWJ admission. */
    CSB_V1_BootStartupRuntimeAssetGateReceipt_PC34
        csbStartupAssetGateReceipt;
    CSB_V1_FmtownsGameHandoffReceipt csbFmtownsGameHandoffReceipt;
    /* ReDMCSB MUSIC.C F0743 owns this selector/countdown state for the
     * separate F31 Game program. It is deliberately distinct from ANIM.C's
     * TD/TR playback owner above. */
    /* F0435's loaded save-header DungeonID, distinct from GameID. */
    uint16_t csbFmtownsGameDungeonId;
    int csbFmtownsGameMusicSelectedTrack;
    int csbFmtownsGameMusicPlayingTrack;
    int csbFmtownsGameMusicCountdown;
    int csbFmtownsGameMusicPending;
    /* Atari ST ANIMATE.SCR runs at 50 VBlanks/sec while its startup scheduler
     * advances in 20 ms source steps. Keep the
     * fractional conversion and last source framebuffer here, not in a
     * PC34 title wrapper or generic host animation. */
    uint32_t csbAtariStAnimationVbl;
    uint32_t csbAtariStAnimationEndVbl;
    uint16_t csbAtariStAnimationVblRemainder;
    /* CSB 2.x Atari ST BASE.C CHANGE7_01_FIX scheduling state. The palette
     * callback invalidates only the source-backed ANIMATE frame; it never
     * installs a generated palette. */
    CSB_V1_AtariStVBlank csbAtariStVBlank;
    /* The selected runtime cache has GRAPHICS.DAT/DUNGEON.DAT, while an
     * authentic STX may retain ANIMATE.SCR/DAT only in its original media
     * container.  Keep that hash-verified source root separate. */
    char csbAtariStAnimationSourceRoot[512];
    CSB_V1_AtariStAnimationSession *csbAtariStAnimationSession;
    int csbAtariStAnimationClockStarted;
    int csbAtariStAnimationFrameBound;
    int csbAtariStRuntimeHandoffComplete;
    int csbAtariStViewportRejectionLogged;
    int csbAtariStLargeHeapMemory;
    int csbAtariStPartyOnlyChainLogged;
    uint32_t csbAtariStAnimationFrameVbl;
    uint16_t csbAtariStAnimationSoundCount;
    int csbAtariStAnimationSoundPlayed[
        CSB_V1_ATARI_ST_ANIMATION_MAX_PLAYED_SOUNDS];
    uint16_t csbAtariStAnimationSoundPeriods[
        CSB_V1_ATARI_ST_ANIMATION_MAX_PLAYED_SOUNDS];
    uint32_t csbAtariStAnimationSoundVbls[
        CSB_V1_ATARI_ST_ANIMATION_MAX_PLAYED_SOUNDS];
    size_t csbAtariStAnimationSoundBytes[
        CSB_V1_ATARI_ST_ANIMATION_MAX_PLAYED_SOUNDS];
    uint8_t csbAtariStAnimationSoundData[
        CSB_V1_ATARI_ST_ANIMATION_MAX_PLAYED_SOUNDS][4096];
    uint8_t csbAtariStAnimationPixels[320 * 200];
    uint8_t csbAtariStAnimationPalette[16][3];
    /* Atari ST 2.x G0447 also exposes C125..C128.  F0070 keeps the
     * picked-up formation icon outside GAMEBLOCK while the GEM cursor owns
     * its transient raster, so retain only its ordinal here. */
    unsigned int csbAtariStHeldChampionIconOrdinal;
    /* Amiga A31 owns its title through APPA.C -> ANIM.C and TITL.DAT.
     * Keep the selected, verified source member alive while GRF1 applies its
     * real delta records; this is deliberately independent of PC TITLE.C. */
    uint8_t *csbAmigaTitlBytes;
    size_t csbAmigaTitlByteCount;
    uint32_t csbAmigaTitlVbl;
    uint16_t csbAmigaTitlVblRemainder;
    uint16_t csbAmigaTitlAppliedDeltaCount;
    int csbAmigaTitlClockStarted;
    int csbAmigaTitlFrameBound;
    /* IO.C F0070 keeps the picked-up formation icon outside GAMEBLOCK while
     * the original Amiga cursor owns its transient raster.  Retain only the
     * ordinal here; the next native C125..C128 click consumes it. */
    unsigned int csbAmigaHeldChampionIconOrdinal;
    /* F31E/F31J take the same durable F0070 GAMEBLOCK path, but their
     * IODRV 32x32 cursor bitmap is a distinct source owner.  Do not share
     * its transient pointer state with the Amiga sprite route. */
    unsigned int csbFmtownsHeldChampionIconOrdinal;
    int csbFmtownsChampionBoundArmed;
    /* APPB.FTL follows A31M's 606-VBL TITL sequence. This flag has a
     * separate owner because SWITCH.C F1288 waits for mouse-button release
     * before APPA.C chooses the KAOS program. */
    int csbAmigaAppbSelectionActive;
    /* Present the source-selected APPB rectangle once before the entrance. */
    int csbAmigaAppbChoicePending;
    uint8_t csbAmigaTitlPixels[320 * 200];
    uint8_t csbAmigaTitlPalette[16][3];
    /* ReDMCSB ENDGAME.C F0446 hands an Amiga victory to FTL_ENDA, then
     * STARTUP2.C's animation program owns the final source raster. */
    uint8_t *csbAmigaEndaBytes;
    size_t csbAmigaEndaByteCount;
    CSB_V1_AmigaEndaRuntime csbAmigaEndaRuntime;
    int csbAmigaEndaActive;
    int csbAmigaEndaFinished;
    int csbAmigaEndaRejected;
    struct {
        int level_loaded;
        int current_level;
        int current_map_difficulty;
        int party_x, party_y, party_dir;
        int tick_count;
        int runtime_object_sprite_drawn_count;
        int runtime_object_icon_drawn_count;
        int runtime_object_marker_drawn_count;
        int runtime_group_sprite_drawn_count;
        int runtime_group_marker_drawn_count;
        int runtime_projectile_sprite_drawn_count;
        int runtime_projectile_material_resolved_count;
        int runtime_projectile_marker_drawn_count;
        int runtime_post_teleport_projectile_handoff_drawn_count;
        int runtime_post_teleport_projectile_handoff_blocked_count;
        int runtime_explosion_sprite_drawn_count;
        int runtime_explosion_marker_drawn_count;
        int runtime_viewport_source_session_ready;
        uint32_t runtime_viewport_source_session_generation;
        uint32_t runtime_viewport_source_tick;
        uint32_t runtime_viewport_pixel_hash;
        uint32_t runtime_viewport_draw_counts_hash;
        /* Amiga F0104 floor-pit geometry route receipt for the latest
         * F0128 frame. Bit index is (graphic - 49) * 14 + (zone - 850),
         * covering MEDIA720 graphics 49..63 and C850..C863. */
        uint32_t runtime_amiga_floor_pit_requested[7];
        uint32_t runtime_amiga_floor_pit_accepted[7];
        /* V2.2 source-derived artpack cells actually painted during the
         * current CSB F0128 runtime frame. Zero means the V1 source page
         * remains intact (for example, when no route has real material). */
        int runtime_v22_cells_painted;
        int startup_title_active;
        int startup_title_frame;
        int startup_title_source_step;
        int startup_entrance_active;
        int startup_entrance_frame;
        int startup_entrance_source_step;
        int startup_entrance_dismissed;
        int startup_entrance_last_command;
        int startup_entrance_bonus_requested;
        int startup_entrance_credits_active;
        int startup_entrance_credits_remaining_ticks;
        int startup_entrance_opening_active;
        int c040_panel_session_active;
        uint32_t c040_panel_session_generation;
        uint32_t c040_panel_source_tick;
        int presented_frame_capture_ready;
        int presented_frame_running_from_macos_app;
        int presented_frame_mac_window_ready;
        int presented_frame_width;
        int presented_frame_height;
        uint32_t presented_frame_hash;
        int c040_clear_live_hud_ready;
        uint32_t c040_clear_source_tick;
        uint32_t c040_clear_session_generation;
        int startup_entrance_opening_delay_ticks;
        int startup_entrance_opening_step;
        int startup_entrance_pending_command;
        int startup_entrance_resume_available;
        char startup_entrance_resume_path[512];
        int startup_import_available;
        int startup_import_champion_count;
        int startup_import_utility_state;
        int startup_import_selected_action_index;
        int startup_import_preview_active;
        char startup_import_dm1_save_path[512];
        char startup_import_utility_prompt[192];
    } csbState;

    /* DM2 (Skullkeep) V1 runtime — active when sourceKind ==
     * M11_GAME_SOURCE_DM2_BOOT. Opaque here so the public M11 state
     * does not expose DM2-private implementation headers. Populated by
     * M11_GameView_StartDm2() after dm2_v1_boot_enter_game() succeeds
     * (added 2026-06-17). dm2World carries the live DM2_V1_GameState
     * pointer (or NULL when not initialised); dm2BootProfile is a
     * back-reference for shutdown + future V2 runtime init. The M11
     * render loop and tick paths dispatch on sourceKind and read
     * dm2World when present. */
    void *dm2World;           /* DM2_V1_GameState* — owned by
                               * the static DM2_V1_BootProfile in
                               * M11_GameView_StartDm2(). */
    void *dm2BootProfile;     /* DM2_V1_BootProfile* */
    void *dm2AmigaMusic;      /* DM2_V1_AmigaMusic, owned by this session. */
    int dm2AmigaMusicAttempt; /* Track + 1. */
    uint64_t dm2AmigaMusicRetryAfterMs;
    /* Snapshot of the last viewport frame evaluated by the atomic source
     * ownership gate.  Kept as scalar evidence so M11's public state stays
     * independent from DM2's private receipt layout. */
    int dm2LastRuntimeFrameAccepted;
    int dm2LastRuntimeRealAssetsReady;
    int dm2LastRuntimeNoCoreFallbacks;
    int dm2LastRuntimeFallbackDrawCount;
    /* HME-242's AUTOEXEC runs the separate TWANIM TITLE stream before
     * SKULL's menu.  Retain only the selected in-memory CD member and its
     * decoded source frame; no member is materialised on the host disk. */
    uint8_t *dm2FmtownsTitleBytes;
    size_t dm2FmtownsTitleByteCount;
    DM2_V1_FmtownsAnimPaletteReceipt dm2FmtownsTitlePalette;
    DM2_V1_FmtownsAnimFrameReceipt dm2FmtownsTitleFrameReceipt;
    DM2_V1_FmtownsAnimSoundReceipt dm2FmtownsTitleSound;
    uint8_t dm2FmtownsTitlePixels[320u * 200u / 2u];
    uint32_t dm2FmtownsTimerAAccumulatorUs;
    uint16_t dm2FmtownsFrameTimerARemaining;
    uint32_t dm2FmtownsTitleFrameIndex;
    uint32_t dm2FmtownsTitleSoundEventIndex;
    /* Bound from the selected authenticated TWANIM stream's EN+DL receipt.
     * This is intentionally retained with the RAM-only member instead of
     * assuming a retail frame total in M11. */
    uint32_t dm2FmtownsFrameCount;
    int dm2FmtownsSwooshActive;
    /* HME-242 AUTOEXEC continues from SKULL.EXP to the separate END stream.
     * This is set only after the source-owned 0xE0 Quit rectangle binds that
     * authenticated in-memory member; it is not a generic host fade. */
    int dm2FmtownsEndActive;
    int dm2FmtownsEndComplete;
    int dm2FmtownsTitleBound;
    int dm2FmtownsTitleFinished;
    int dm2FmtownsTitleRejected;
    /* PC DOS starts in IBMIOP's verified INTRO MVE before SKULL.EXE draws
     * its GDAT menu.  M11 retains the decoded PAL8 page only for the one
     * source presentation that is currently on the host display; movie
     * bytes remain owned by DM2_V1_BootProfile. */
    M11_Dm2MvePresenter dm2DosMvePresenter;
    uint8_t dm2DosMvePixels[320u * 200u];
    uint8_t dm2DosMvePaletteRgb6[256u][3u];
    uint32_t dm2DosMvePresentationIndex;
    uint64_t dm2DosMvePresentationTimeUs;
    uint32_t dm2DosMveCopiedPresentationIndex;
    int dm2DosMveFrameDecoded;
    int dm2DosMveCopiedFrameValid;
    int dm2DosMveIntroActive;
    int dm2DosMveIntroRejected;
    int dm2DosMveIntroComplete;
    /* The closing movie: 0 not tried, 1 playing, 2 over or not there. */
    int dm2DosMveEndState;
    uint8_t *dm2DosMveEndBytes;
    /* Retained after a rejected presenter is closed so diagnostics identify
     * the native source seam that failed without retaining movie bytes. */
    int dm2DosMveFailureCode;
    /* Test-only timing control. It never changes source bytes or runtime
     * playback; --boot-probe may drain one authenticated MVE page per draw. */
    int bootProbeFastForward;
    DM2_V1_MacMovieDecoder dm2MacMovieDecoder;
    int dm2MacMovieIndex;
    int dm2MacMovieActive;
    int dm2MacMovieRejected;
    int dm2MacMovieComplete;
    uint64_t dm2MacMovieStartUs;
    int dm2MacMovieFrameShown;
    int dm2SaveDialoguePanelActive;
    /* DM2 title RESUME opens the source's numbered save-slot picker. Keep
     * only its page and corpus identity; every display/selection rebuilds
     * the admitted retail SKSave list before acting on a slot. */
    int dm2StartupSaveSelectActive;
    /* DOS end-game menu and the last selected numbered save, plus one. */
    int dm2DosFatalMenuActive;
    uint64_t dm2DosFatalUntilMs; /* the dead party's last view, held 4 s */
    int dm2DosSoundDialogActive;
    int dm2DosLastSaveSlotPlusOne;
    /* The save the game was started with, while no numbered one is known. */
    char dm2DosStartSavePath[512];
    int dm2StartupSaveSelectSelectedRow;
    uint8_t dm2StartupSaveSelectVisibleCount;
    uint8_t dm2StartupSaveSelectVisibleSlots[10];
    char dm2StartupSaveSelectNames[10][35];
    /* The DOS save panel uses the list above and one name field. */
    int dm2SaveMenuActive;
    int dm2SaveMenuEditing;
    /* 0 the list of games, 0x1b (FM Towns 0x12) save or leave, 0x0c the
     * question before a game that is not saved is left. */
    int dm2SaveMenuPage;
    int dm2SaveMenuRestart;
    int dm2SaveMenuFromPage; /* CANCEL in the list goes back */
    char dm2SaveMenuName[32];
    /* A click on the sheet's name lets the player type a new one. */
    int dm2NameEditActive; /* 1 the first name, 2 the last name */
    char dm2NameEdit[2][20];
    /* Macintosh File/Open Game is a source-save chooser, rather than a
     * quickload alias.  It retains only navigation state; each confirmation
     * rescans and imports the exact original candidate in memory. */
    int dm2MacOpenGameActive;
    int dm2MacOpenGamePage;
    struct {
        int level_loaded;
        int party_x, party_y, party_dir;
        int tick_count;
        int startup_menu_active;
        int startup_menu_selected_row;
        int startup_menu_row_count;
        int startup_title_animation_tick;
        int startup_credits_active;
        int startup_credits_remaining_ticks;
        uint32_t music_elapsed_us;
        uint32_t music_loop_duration_us;
        uint32_t music_loop_count;
        uint32_t music_events_due;
        int music_schedule_ready;
        int startup_resume_available;
        unsigned int startup_slot_mask;
        char startup_save_root[512];
        /* Source c_events.cpp:1846 v1e0976 selection.  -1 means that no
         * authenticated Towns eye event has selected a champion. */
        int inventoryEyeChampionIndex;
        int inventoryEyeHeld;
        int inventoryMouthHeld;
        uint32_t leader_hand_object;
        uint32_t champion_inventory_objects[4][30];
    } dm2State;
    /* DM2 message lines; the single text below is for Japanese. */
    DM2_V1_MessageLog dm2MessageLog;
    char dm2HintText[512];
    int dm2HintColor;
    int dm2HintUntilTick;
    int dm2SpellFailureImageActive;
    int dm2SpellFailureImageExpiresTick;
    int dm2ShopSelectedStockIndex;
    int dm2ShopSelectedInventoryIndex;

    /* Accessibility: in-game font size scale (1..3).
     * Set from M12 launcher's fontScale setting via M11_GameLaunchSpec.fontScale.
     * Used by m11_draw_glyph and m11_draw_text_original to scale text rendering.
     * 0 means "use built-in font's default scale from M11_TextStyle" (backward compat). */
    int fontScale;

    /* Jobb F2: launcher-options runtime handoff snapshot.  Stored by
     * M11_GameView_Start from M11_GameLaunchSpec.launcherOptions when
     * the spec carries a bound launcher handoff; unbound for direct
     * (non-launcher) starts.  Read via
     * M11_GameView_GetLauncherRuntimeOptions(). */
    M12_LauncherRuntimeOptions launcherOptions;
    int launcherOptionsBound;

    /* RetroAchievements in-game notification overlay. */
    Firestaff_RA_Overlay retroAchievementsOverlay;
    /* English PC34 source audio belongs to the live frontend session,
     * never to World/save data or a copied movement transaction. */
    DM1_PendingSound dm1Pc34PendingSound;
    DM1_AmigaPendingSounds dm1AmigaPendingSounds;
    int dm1Pc34SourceSoundBound;
    DM1SourceSoundRuntime_Compat dm1Pc34SourceSoundRuntime;
    /* I34 ENDGAME.C F0446 coroutine: 0 inactive, 1 needs F0128 draw,
     * 2 waiting on F0445 PIT, 3 F0666/END pending, 4 END complete,
     * 5 source keyboard interruption, -1 source failure. */
    int dm1Pc34F0446Phase;
    int dm1Pc34F0446Step;
    int dm1Pc34F0446Map, dm1Pc34F0446X, dm1Pc34F0446Y;
    unsigned int dm1Pc34F0445DrawCount, dm1Pc34F0445SoundFlushCount;
    unsigned char dm1Pc34F0445Frame[320 * 200];
    int dm1Pc34F0445FrameValid;
    /* Borrowed synchronous source service; rebind user after any View copy. */
    DM1GigglerInventoryRuntimePc34_Compat dm1Pc34GigglerInventoryRuntime;
    /* Frontend-owned, nonserialized; appended to preserve existing offsets. */
    M11_Dm1RawKeyboardProvider dm1RawKeyboard;
    DM1SourceInputRuntimePc34_Compat dm1SourceInputRuntime;
    unsigned char csbFmtownsFrozenFrame[320 * 200];
    int csbFmtownsFrozenFrameValid;
    /* F0002 owns the Atari F0128 frame. Host repaint only copies this page. */
    int csbAtariStSourceViewportValid;
    /* Places the party fell through (F0267), still to be shown. */
    struct { int level, x, y, direction; } csbFallViews[16]; /* DM1 too. */
    int csbFallViewCount;
    /* Clicks that wait behind a step the party may not take yet (F0380). */
    struct { int x, y, buttons, released;
             int stepsAhead; /* DM1: waiting steps that go first. */ } csbWaitingClicks[4];
    int csbWaitingClickCount;
    uint32_t csbAtariStSourceViewportTime;
    int csbAtariStSourceViewportLevel;
    int csbAtariStSourceViewportX;
    int csbAtariStSourceViewportY;
    int csbAtariStSourceViewportDirection;
    uint8_t csbAtariStSourceViewport[224 * 136];
    /* Native CSB Amiga F0351 source layout, resolved once at boot. */
    int csbAmigaF0351TextOriginsValid;
    int csbAmigaF0351TextOrigins[4];
    /* Borrowed from the authenticated Amiga graphics bank for this view. */
    const uint8_t *csbAmigaLayout696;
    size_t csbAmigaLayout696Size;
    int csbAmigaInventorySlotValid;
    int16_t csbAmigaInventorySlotXY[30][2];
    /* F31 entrance F0710 waits for the source PCM channel to finish. */
    uint32_t csbFmtownsEntranceSoundRemainingUs;
    unsigned int csbFmtownsEntranceRattleTicks;
    int csbFmtownsEntranceFinalFrame;
    /* Atari ST F0436 credits/entrance palette transition, nonserialized. */
    int csbEntranceCreditsFadePhase;
    unsigned int csbEntranceCreditsFadeStep;
    /* F0439 fades the ANIM title to black before drawing C004. */
    int csbAtariStTitleEntranceFadePhase;
    unsigned int csbAtariStTitleEntranceFadeStep;
    /* The ST built its title pictures while "Presents" stood on the screen,
     * and read its data while the finished title did. The main loop sets
     * this so that both can be seen; a key or click goes on at once. */
    int csbAtariStTitleHoldEnabled;
    unsigned int csbAtariStTitleHoldVbl;
    int csbFmtownsSwitchPageVisible;
    /* F31 source-frame receipt, retained alongside the mutually exclusive
     * Atari/F31 viewport page. Appended to preserve existing field offsets. */
    CSB_V1_FmtownsFountainReceipt csbFmtownsSourceFountain;
    int csbFmtownsSourceFloorTargetCount;
    M11_CSBRenderedFloorTarget
        csbFmtownsSourceFloorTargets[M11_CSB_RENDERED_FLOOR_TARGET_MAX];
    /* Atari F0442 retains keyboard input through its palette transition. */
    int csbAtariStCreditsKeyPending;
    int theronNativeMouseRequested; /* Host option, never serialized. */
    /* F31 F0115 C04 and F0107 C05 belong to the completed source page. */
    M11_CSBRenderedFloorTarget csbFmtownsSourceAlcoveClick;
    M11_CSBRenderedFloorTarget csbFmtownsSourceAlcoveWall;
    int csbAtariCandidatePointerReenabled; /* F0457 resets F0456 candidate arrow */
    unsigned short dm1Pc34F0446ChaosThing; /* F0446 retains the GROUP handle. */
    M11_Pc34MovementBar dm1Pc34MovementBar[CHAMPION_MAX_PARTY];
    int dm1Pc34ShieldsDrawn[2]; /* spell and fire shield at the last F0293 */
    /* ENDGAME.C F0444 after the whole CSB party dies, nonserialized. */
    int csbLossPhase;             /* M11_CsbLossPhase, 0 when inactive */
    unsigned int csbLossTicks;    /* VBlanks spent in that phase */
    int csbLossSkipDelay;         /* no Delay(300) after the credits */
    int dm1WinIndex;              /* text or burst after a won DM1 game */
    char csbRestartSavePath[M11_GAME_VIEW_PATH_CAPACITY]; /* G0524, G0520 */
    unsigned int csbStVictoryStep; /* VBlanks of F0444's two palette fades */
} M11_GameViewState;

/* Modern is the player's chosen mode, also when it runs as the fallback. */
int M11_GameView_ModernChosen(const M11_GameViewState *state);

/* Raw F0712 admission; no semantic token or host shortcut substitutes for
 * a fresh source driver character. Both queries are source-state read only. */
int M11_GameView_Dm1RawKeyboardIdentity(const M11_GameViewState *state);
int M11_GameView_Dm1RawKeyboardOwnsInput(const M11_GameViewState *state);
int M11_GameView_Dm1RawKeyboardSourceMode(const M11_GameViewState *state);
int M11_GameView_Dm1RawKeyboardPending(const M11_GameViewState *state);
int M11_GameView_ServiceDm1RawKeyboard(M11_GameViewState *state);
M11_GameInputResult M11_GameView_HandleDm1RawKeyboard(M11_GameViewState *state);

#ifdef __cplusplus
static_assert(sizeof(((M11_GameViewState*)0)->p5_camera) ==
                  sizeof(DM1_V2_CameraController),
              "M11 p5_camera must embed the full V2 camera controller");
#else
_Static_assert(sizeof(((M11_GameViewState*)0)->p5_camera) ==
                   sizeof(DM1_V2_CameraController),
               "M11 p5_camera must embed the full V2 camera controller");
#endif

/* Spell casting API */
int M11_GameView_OpenSpellPanel(M11_GameViewState* state);
int M11_GameView_SetCsbEntranceF0128Raster(
    M11_GameViewState *state,
    const CSB_V1_ViewportFirstFrameMaterializationReceipt *material_receipt,
    const CSB_V1_ViewportFirstFrameRasterReceiptPc34 *raster_receipt,
    const uint8_t *viewport_pixels,
    size_t viewport_pixel_count,
    uint32_t source_tick,
    uint32_t session_generation);
int M11_GameView_CloseSpellPanel(M11_GameViewState* state);
int M11_GameView_EnterRune(M11_GameViewState* state, int symbolIndex);
int M11_GameView_CastSpell(M11_GameViewState* state);
int M11_GameView_ClearSpell(M11_GameViewState* state);

/* DM1 V2 Phase 5 smooth movement camera accessors.
 *
 * M11_GameView_SetCameraOffset — called by the V2 presentation lane
 * after each V1 game tick to propagate the camera controller's
 * interpolation state.  Does NOT mutate game state, collision,
 * sensors, creature timing, or redraw cadence.
 *
 * M11_GameView_GetCameraOffset — called by m11_draw_viewport during
 * the render pass to retrieve the interpolated offset/facing for the
 * viewport's view-cone sampling.  When offsets are zero (V1 paths),
 * this is a no-op.
 *
 * Source-lock: see M11_GameViewState.camera_offset_x documentation.
 * These functions are safe for V1 callers (V1 sets offsets to 0). */
void M11_GameView_SetCameraOffset(M11_GameViewState* state,
                                   int offsetX, int offsetY, int16_t facingDir);
void M11_GameView_GetCameraOffset(const M11_GameViewState* state,
                                   int* outOffsetX, int* outOffsetY, int16_t* outFacingDir);

void M11_GameView_Init(M11_GameViewState* state);
/* No synthetic mouse state is supplied when provider is NULL. */
void M11_GameView_BindDm1CurrentMouse(M11_GameViewState *state,
    const struct M11_Dm1CurrentMouseProvider *provider);
int M11_GameView_Dm1SourcePointerHidden(const M11_GameViewState *state);
int M11_GameView_Dm1SourceEyeDelayPending(const M11_GameViewState *state);
/* Read an absolute monotonic host clock, with an independent free VGA phase.
 * Acquisition samples this SAME clock at actual F0352 consumption. */
int M11_GameView_BindDm1SourceHoldClock(M11_GameViewState *state,
    const struct M11_Dm1SourceHoldClockProvider *provider);
M11_GameInputResult M11_GameView_PollDm1SourceHoldClock(M11_GameViewState *state);

void M11_GameView_SetBootProbeMode(M11_GameViewState* state, int enabled);
void M11_GameView_Shutdown(M11_GameViewState* state);
int M11_GameView_Start(M11_GameViewState* state, const M11_GameLaunchSpec* spec);
/* Normalize an authenticated Motorola-order DM1 dungeon buffer into the
 * shared little-endian parser form and append its parser-only checksum. */
int M11_GameView_NormalizeDm1BigEndianDungeon(uint8_t** bytes, size_t* size);
int M11_GameView_ResolveNexusRuntimeDataDir(const M11_GameLaunchSpec* spec,
                                            char* outPath,
                                            int outPathSize);
/* The last SWOOSH.IMG picture and its 16 colours (ST 0RGB, 3 bits each), for
 * TITLE.C F0437's first fade, which starts from that picture. NULL forgets it. */
void M11_GameView_SetCsbAtariStSwooshPage(const uint8_t *pixels320x200,
                                          const uint16_t palette[16]);

int M11_GameView_OpenSelectedMenuEntry(M11_GameViewState* state,
                                       const M12_StartupMenuState* menuState);
int M11_GameView_ApplyDm1StartupRuntimeHandoff(
    M11_GameViewState* state,
    const DM1_V1_StartupFullGraphicsRuntimeHandoffReceipt_PC34* receipt);
int M11_GameView_ApplyDm1StartupF0267PartyPlacement(
    M11_GameViewState* state,
    const DM1_V1_StartupFullGraphicsRuntimeHandoffReceipt_PC34* receipt);
int M11_GameView_StartDm1(M11_GameViewState* state, const char* dataDir);
/* Explicit native GS first-world entry. Revalidates the complete selected
 * owner; no catalog inference, PC/Towns intro, save import or audio fallback.
 * expectedVersion is 0,20,21. Native title/entrance and full presentation
 * parity remain separate from this direct first-world lifecycle. */
int M11_GameView_StartIigs(M11_GameViewState* state,
    const char* selectedRoot, int expectedVersion);
int M11_GameView_StartCsbHintOracle(M11_GameViewState* state,
                                    const char *dataDir,
                                    /* NULL scans the selected data root for
                                     * the hash-verified Atari R1 MINI.DAT;
                                     * a non-NULL path is an explicit native
                                     * save medium. */
                                    const char *savePath);
/* Open C06_CEDT only after the selected FM Towns CSB package completed its
 * normal verified boot admission.  This is deliberately distinct from the
 * Atari R1 Hint Oracle utility. */
int M11_GameView_EnterCsbFmtownsUtility(M11_GameViewState *state);
int M11_GameView_Dm1StartupIntroBypassed(const M11_GameViewState* state);
/* Startup/pose metadata only. DM1 presented-capture proof fields remain
 * zero; explicit capture consumers must use GetBootProbeReceipt instead. */
int M11_GameView_GetStartupTraceReceipt(const M11_GameViewState* state,
                                        M11_BootProbeReceipt* out);
int M11_GameView_GetBootProbeReceipt(const M11_GameViewState* state,
                                     M11_BootProbeReceipt* out);
/* Record the already-rendered CSB source framebuffer after M11 presents it.
 * The CSB package layer verifies C001-C005/C017/C040 before retaining facts. */
void M11_GameView_RecordCSBPresentedIndexedFrame(
    M11_GameViewState* state,
    const unsigned char* indexedPixels,
    int width,
    int height,
    int runningFromMacOSAppBundle,
    int macWindowCaptureReady);
/* Source-owned C001-C005/C017/C040 gate for the already drawn M11 page.
 * The caller must present only when this exact current-plan comparison holds. */
int M11_GameView_CSBPresentedFrameMatchesCurrentSource(
    const M11_GameViewState* state,
    const unsigned char* indexedPixels,
    int width,
    int height,
    int specialPalette);

/* Validates a normal-palette CSB runtime page without rebuilding startup
 * receipts. The F0128 base must come from the current verified package
 * session; later source-owned object passes may change its final pixels. */
int M11_GameView_CSBNormalRuntimeFrameHasCurrentSourceReceipt(
    const M11_GameViewState* state,
    const unsigned char* indexedPixels,
    int width,
    int height);
int M11_GameView_BindCSBDSASaveRuntimeHandoff(
    M11_GameViewState *state,
    const CSB_V1_CSBWinDSASaveRuntimeHandoffReceipt_PC34 *receipt);
int M11_GameView_CommitCSBDSARestoredTimerOutcome(
    M11_GameViewState *state,
    const CSB_V1_CSBWinDSARestoredTimerExecutionReceipt_PC34 *receipt);
/* Executes one already-restored CSBWin TimerQueue slot through the source
 * runtime. The caller supplies the source timer location and queue slot; M11
 * neither selects a timer nor interprets a DSA program. */
int M11_GameView_ExecuteCSBDSARestoredTimer(
    M11_GameViewState *state,
    const CSB_V1_DSAFilterLocation *location,
    uint16_t queue_slot);
int M11_GameView_GetQuickSavePath(const M11_GameViewState* state,
                                  char* out,
                                  size_t outSize);
int M11_GameView_LoadDm1SavePath(M11_GameViewState* state,
                                 const char* path,
                                 int* outUsedBackup);
/* Adopt an already authenticated, immutable original PC34 F0435 snapshot.
 * `sourcePath` is retained only for the resume receipt; M11 never reopens it.
 */
int M11_GameView_LoadDm1OriginalPc34SaveBytes(M11_GameViewState* state,
                                              const uint8_t* bytes,
                                              size_t size,
                                              const char* sourcePath);
/* Adopt an already authenticated original Amiga A20 F0435 snapshot directly
 * from memory. `sourcePath` is diagnostic-only and is never reopened. */
int M11_GameView_LoadDm1OriginalAmigaSaveBytes(M11_GameViewState* state,
                                               const uint8_t* bytes,
                                               size_t size,
                                               const char* sourcePath);
/* Adopt an authenticated Atari ST v1.0 F0435/F0434 save from retained bytes.
 * Source path is diagnostic-only; the save is never reopened. */
int M11_GameView_LoadDm1OriginalAtariSaveBytes(M11_GameViewState* state,
                                               const uint8_t* bytes,
                                               size_t size,
                                               const char* sourcePath);
int M11_GameView_ExportQuickSaveAsDM1PC34(const char* quickSavePath,
                                          const char* exportPath);
int M11_GameView_QuickSave(M11_GameViewState* state);
int M11_GameView_QuickLoad(M11_GameViewState* state);
/* Session timer runtime handoff boundary (see session_timer_runtime.h).
 * M11_GameView_InitFromMenuSessionTimer seeds the in-game runtime from
 * the launcher's M12_StartupMenu_SessionTimerLimitMinutes() value;
 * M11_GameView_TickSessionTimer advances the runtime and reports the
 * latest event; M11_GameView_AcknowledgeSessionTimerReminder clears a
 * pending reminder overlay; M11_GameView_ClearSessionTimerForcedPause
 * releases the forced-pause latch so the user can resume gameplay. */
void M11_GameView_InitFromMenuSessionTimer(M11_GameViewState* state,
                                           const M12_StartupMenuState* menu);
/* Jobb F2: launcher-options runtime handoff accessor.  Copies the
 * launcher-options snapshot stored by M11_GameView_Start into `out` and
 * returns 1 when a launcher handoff was bound for this session;
 * returns 0 (and zeroes `out`) for direct starts or NULL input. */
int M11_GameView_GetLauncherRuntimeOptions(
    const M11_GameViewState* state,
    M12_LauncherRuntimeOptions* out);
enum {
    M11_GAME_PAUSE_REASON_TIMER = 1u,
    M11_GAME_PAUSE_REASON_FOCUS = 2u,
    M11_GAME_PAUSE_REASON_INPUT = 4u
};
/* Independent host reasons share one audio/movie-clock suspension. */
void M11_GameView_SetPauseReason(M11_GameViewState* state,
                                  unsigned int reason, int enabled);
int M11_GameView_IsPaused(const M11_GameViewState* state);
/* Ambient context (M11_AMBIENT_CONTEXT_*) for the current scene. NONE in
 * Original presentation and outside dungeon play. */
int M11_GameView_GetAmbientContext(const M11_GameViewState* state);
/* COMMAND.C C147/C148 source input-page owner; no World/View fields added. */
int M11_GameView_Dm1OriginalFreezeAvailable(const M11_GameViewState* state);
int M11_GameView_Dm1OriginalFrozen(const M11_GameViewState* state);
M11_GameInputResult M11_GameView_ApplyDm1OriginalFreezeCommand(
    M11_GameViewState* state, int sourceCommand);
void M11_GameView_Dm1OriginalCancelDesktopDrag(M11_GameViewState* state);
/* Implemented by the separately reviewed typed-source queue composition. */
void M11_GameView_DiscardDm1SourceInput(M11_GameViewState* state);

SessionTimerRuntimeEvent M11_GameView_TickSessionTimer(
    M11_GameViewState* state, int seconds);
/* Accumulate active host-frame time without dropping fractional seconds. */
SessionTimerRuntimeEvent M11_GameView_TickSessionTimerMs(
    M11_GameViewState* state, uint32_t elapsedMs);
void M11_GameView_AcknowledgeSessionTimerReminder(M11_GameViewState* state);
void M11_GameView_ClearSessionTimerForcedPause(M11_GameViewState* state);
int M11_GameView_GetSessionTimerForcedPauseDialogActive(
    const M11_GameViewState* state);
int M11_GameView_GetSessionTimerReminderOverlayActive(
    const M11_GameViewState* state);
int M11_GameView_SetMusicEnabled(M11_GameViewState* state, int enabled);
/* Start an authenticated FM Towns DM1 CDDA track.  The selected runtime
 * cache must provide the original CUE/BIN pair; there is no synthesized
 * title audio fallback. Returns non-zero only when the host accepted the
 * original PCM track. */
int M11_GameView_PlayDm1FmtownsCddaTrack(M11_GameViewState* state,
                                         int track_number);
/* Binds the authenticated raw PC34 SWSH sample for the active CSB package.
 * Invalid/missing source data stays silent; no synthetic audio substitute is
 * used for title or Entrance. */
int M11_GameView_SetCsbStartupSwooshSource(M11_GameViewState* state,
                                           const unsigned char* bytes,
                                           int byteCount,
                                           uint32_t expectedHash);
int M11_GameView_ToggleMusic(M11_GameViewState* state);
int M11_GameView_GetMusicEnabled(const M11_GameViewState* state);
void M11_GameView_PlayFmtownsCdda(M11_GameViewState* state, int track_number);
void M11_GameView_StopFmtownsCdda(M11_GameViewState* state);
/* Load the FM Towns DM1 menu font from the authenticated
 * assetLoader.graphicsDatPath (picture-library index 557,
 * DIRECT+NO_HDR path). No-op if the font is already loaded or the
 * receipt is not admitted. Returns 1 on success or already-loaded,
 * 0 if the load could not be performed. Idempotent. */
int M11_GameView_LoadDm1FmtownsMenuFontIfAvailable(M11_GameViewState* state);
/* Render the source-owned transient C255 viewport behind DM1 FM Towns'
 * opening Entrance doors. Requires a live, admitted FM Towns DM1 session;
 * only its authenticated IMG2 GRAPHICS.DAT records are used. */
int M11_GameView_RenderDm1FmtownsEntranceC255(
    M11_GameViewState *state, uint8_t *viewport_pixels,
    size_t viewport_pixel_count, int viewport_stride,
    DM1_V1_FmtownsEntranceViewportReceipt *out_receipt);

/* End-to-end DM1 FM Towns menu render: composes region + panel
 * colour + label walk + font rasteriser and paints the DYNAMENU
 * into the supplied framebuffer. Uses the state's loaded menu
 * font (M11_GameView_LoadDm1FmtownsMenuFontIfAvailable must have
 * run at least once). English labels rasterise to real glyphs;
 * Japanese labels skip drawing (font asset covers ASCII only).
 * `language` selects the label pool (0 = English, 1 = Japanese).
 * Returns 1 if the panel was filled, 0 if any precondition failed. */
int M11_GameView_RenderDm1FmtownsMenu(
    M11_GameViewState *state,
    const uint8_t     *dynamenu_record,
    int                language,
    uint8_t           *fb,
    int                fb_width,
    int                fb_height,
    int                fb_stride,
    uint8_t            label_fg,
    uint8_t            label_bg);
M11_GameInputResult M11_GameView_AdvanceIdleTick(M11_GameViewState* state);

/* The host's safety net for a DM1 game started from the menu. That game
 * refuses to go on once an event cannot be carried out exactly
 * (pc34NativeTimelineFault). The host keeps two recent copies of the whole
 * game in memory and steps back to one of them instead of freezing. */
enum { M11_DM1_RECOVERY_POINT_COUNT = 2 };
typedef struct M11_Dm1RecoveryStore {
    unsigned char* bytes[M11_DM1_RECOVERY_POINT_COUNT]; /* newest first */
    size_t size[M11_DM1_RECOVERY_POINT_COUNT];
    uint32_t tick[M11_DM1_RECOVERY_POINT_COUNT];
    uint32_t gameId;
    uint32_t resumedTick;   /* newest tick a recovery has gone back to */
    unsigned recoveries;
} M11_Dm1RecoveryStore;
/* Call after every tick. Returns 1 if the game was stepped back. */
/* ReDMCSB MOVESENS.C F0267 draws the dungeon view over each open pit while
 * the party falls. Begin puts the DM1 or CSB party at the next such place, for one
 * draw, and returns 0 when none is left. End puts it back. */
typedef struct { int level, x, y, direction; uint32_t seed; } M11_CsbFallViewRestore;
/* Measured in the Atari ST 2.1 program: 32 to 42 vertical blanks a level. */
#define M11_CSB_FALL_VIEW_MS 740
/* Chosen, not measured: DM1 shows each level on a PC a little shorter. */
#define M11_DM1_FALL_VIEW_MS 400
int M11_GameView_BeginCsbFallView(M11_GameViewState *state, M11_CsbFallViewRestore *saved);
void M11_GameView_EndCsbFallView(M11_GameViewState *state, const M11_CsbFallViewRestore *saved);

int M11_GameView_ServiceDm1Recovery(M11_GameViewState* state,
                                    M11_Dm1RecoveryStore* store);
void M11_Dm1RecoveryStore_Clear(M11_Dm1RecoveryStore* store);
/* Resume the selected CSB Amiga session at its native APPB boundary after
 * a full host session restart. Returns zero if the edition/media is invalid. */
int M11_GameView_ResumeCsbAmigaAppb(M11_GameViewState *state);
/* Advance the CSB native PAL interrupt clock from host elapsed time.
 * Returns whether the message raster needs presentation. */
int M11_GameView_AdvanceCsbNativeGameplayVBlankMs(
    M11_GameViewState* state, uint32_t elapsed_ms);
/* Actual current-frame host acknowledgement for authentic C006 or native
 * Restart/Quit Draw. Call only after successful present; starts that frame's
 * Delay300 or899/list owner. Does not advance World/GameTime. */
int M11_GameView_AcknowledgeDm1LossPresentation(M11_GameViewState* state);

M11_GameInputResult M11_GameView_AdvanceDm1Pc34EndgameClockMs(
    M11_GameViewState* state, uint32_t elapsedMs);
/* Original English source parents are owned by the embedded F0359/F0380
 * queue; the frontend must not add another motion-only queue in front. */
/* F0357 plus source F0360 resolution against the actual active M11 list. */
void M11_GameView_DiscardDm1SourceInput(M11_GameViewState* state);
/* F0380 input-wait polling; never ages a source tick just for host polling. */
int M11_GameView_Dm1EditionQueueReady(const M11_GameViewState* state);
M11_GameInputResult M11_GameView_PollDm1SourceCommands(M11_GameViewState* state);
int M11_GameView_UsesDm1SourceCommandQueue(const M11_GameViewState* state);
/* Terminal UI owns raw input and holds old queued gameplay until F0444's
 * actual discard/handoff. This is not a dungeon command consumer. */
int M11_GameView_Dm1SourceTerminalInputOwned(const M11_GameViewState* state);
/* Atari ST and Amiga: clicks made while a step waited, once it is taken. */
M11_GameInputResult M11_GameView_RunDm1WaitingClicks(M11_GameViewState* state);
/* The steps and turns that the host keeps waiting share the order of the
 * source queue (COMMAND.C F0361, F0380). Ready: the first one may run now.
 * Fits: one more has room. Discard: F0357 forgets the waiting clicks. */
int M11_GameView_Dm1WaitingStepReady(const M11_GameViewState* state, M12_MenuInput first);
int M11_GameView_Dm1WaitingStepFits(const M11_GameViewState* state);
int M11_GameView_Dm1StepCoolsDown(const M11_GameViewState* state, M12_MenuInput input);
void M11_GameView_DiscardDm1WaitingClicks(M11_GameViewState* state);
void M11_GameView_SetLegacyDm1PendingMotionCount(M11_GameViewState* state,
    unsigned int count);
M11_GameInputResult M11_GameView_HandleInput(M11_GameViewState* state,
                                             M12_MenuInput input);
int M11_GameView_InputConsumesDm1V1SourceTick(const M11_GameViewState* state,
                                              M12_MenuInput input);
int M11_GameView_Dm1V1SourceTickReadyForInput(const M11_GameViewState* state);
/* Read-only command-core preview; rejects queued, cooldown or blocked steps. */
int M11_GameView_Dm1V1FreshMotionClosesInputWait(
    const M11_GameViewState* state, M12_MenuInput input);

/* Resolve the host idle cadence for the active source state. CSB startup
 * advances one source VBlank per M11 idle tick using its authenticated
 * package profile cadence (55 ms for the PC34 route). */
/* Theron's Quest scenes between the dungeons: a 256x224 RGBA page.  Returns 0
 * while a dungeon is played or when no campaign is open. */
int M11_GameView_GetTheronCampaignFrame(const M11_GameViewState* state,
                                        const unsigned char** outRgba,
                                        int* outWidth, int* outHeight);
/* The host calls AdvanceIdleTick this often while the scenes play. */
#define M11_THERON_CAMPAIGN_SHELL_INTERVAL_MS 16u
/* 1 while a Theron's Quest campaign is open, dungeons included. */
/* The first row of the dungeon view on the campaign's page. */
int M11_GameView_TheronViewTop(const M11_GameViewState* state);
/* Turn a place on the campaign's dungeon screen into the place the engine's
 * own controls use.  Leaves other games alone. */
void M11_GameView_TheronPointer(const M11_GameViewState* state, int* x, int* y);
int M11_GameView_TheronCampaignActive(const M11_GameViewState* state);

uint32_t M11_GameView_IdleTickIntervalMs(const M11_GameViewState* state,
                                         int speedMultiplier);

/* Only an authenticated I34E VGA source-clock owner may bind this rational
 * frequency. The CALLER must establish executable/driver revision, normal
 * palette curtain, and raster cadence; this API cannot authenticate them
 * from the dungeon/graphics loader and binding itself is not proof.
 * No launch path currently binds it. No default cadence is assumed.
 * Binding is rejected mid-command. Other editions retain their existing,
 * separately audited timing path. The elapsed adapter drops elapsed edges
 * while a frame awaits presentation, retaining the free-running rational
 * phase. A successful host present must acknowledge that frame's serial
 * after servicing elapsed time through the present timestamp. */
int M11_GameView_BindI34EVgaFoodClock(M11_GameViewState* state,
                                    uint32_t hzNumerator, uint32_t hzDenominator);
M11_GameInputResult M11_GameView_AdvanceFoodSourceVblank(M11_GameViewState* state);
M11_GameInputResult M11_GameView_AdvanceFoodClockMs(M11_GameViewState* state,
                                                  uint32_t elapsedMs);
int M11_GameView_AcknowledgeFoodPresentation(M11_GameViewState* state,
                                            uint64_t presentationSerial);

/* TITLE.C and ENTRANCE.C present one source-owned page per VBlank.  Do not
 * replay an accumulated host stall as a burst of invisible startup frames;
 * normal dungeon simulation still uses its ordinary catch-up loop. */
int M11_GameView_DropsIdleCatchupForStartup(const M11_GameViewState* state);

M11_GameInputResult M11_GameView_HandlePointer(M11_GameViewState* state,
                                               int x,
                                               int y,
                                               int primaryButton);
M11_GameInputResult M11_GameView_HandlePointerMove(M11_GameViewState* state,
                                                   int x,
                                                   int y);
/* Dungeon Master II: draws a button just clicked as pressed into the 320x200
 * frame, for the time of the original. Returns 1 if the frame was changed; put
 * it back with Hide. Done tells when it is time to show the frame again. */
int M11_GameView_ShowDm2PressedControl(const M11_GameViewState *state,
                                       unsigned char *frame, uint64_t now_ms);
void M11_GameView_HideDm2PressedControl(unsigned char *frame);
int M11_GameView_Dm2PressedControlDone(uint64_t now_ms);

M11_GameInputResult M11_GameView_HandlePointerButton(M11_GameViewState* state,
                                                     int x,
                                                     int y,
                                                     int buttonMask);
M11_GameInputResult M11_GameView_HandlePointerButtonRelease(
    M11_GameViewState* state,
    int x,
    int y,
    int buttonMask);
/* Resolve the existing Theron control panel in source coordinates. */
/* Host-only native pad panel. Zero denotes an empty cell or outside. */
const uint8_t *M11_GameView_TheronNativeRaster(const M11_GameViewState *state,
    const unsigned char *canvas, int *width, int *height);
uint8_t M11_GameView_TheronNativePanelBitsAt(int x,int y);
M12_MenuInput M11_GameView_TheronMouseControlInputAt(
    const M11_GameViewState *state,int x,int y);
/* Publish a host-loop observation of held directional controls. Mouse
 * primary selects the current visible host panel cell. A false focus flag
 * or an inactive gameplay view clears the observation. This does not
 * dispatch input or advance either clock. */
void M11_GameView_TheronObserveHostMotion(M11_GameViewState *state,
    uint8_t keyboard_pad, int mouse_primary, int focused);
/* Call only at an accepted native IRQ's POLL_PAD continuation. An invalid
 * observation or inactive view leaves the IRQ untouched. The caller owns
 * IRQ timing, recovery and subsequent source continuations. */
TheronV1SceneLiveIrqResult M11_GameView_TheronPollHostPad(
    const M11_GameViewState *state,TheronV1SceneLiveIrq *irq);
/* Sample the current observation and advance the supported source queue
 * at POLL_PAD. The caller owns the source, live queue shadows and subsequent
 * continuations. An unavailable observation leaves all state unchanged. */
TheronV1HostIrqQueueRoute M11_GameView_TheronPollHostQueue(
    const M11_GameViewState *state,const TheronV1HostIrqQueueSource *source,
    TheronV1SceneLiveIrq *irq,TheronV1ScenePendingInput *pending,
    TheronV1SceneCc88Queue *queue,uint8_t value_2911,bool binary_mode,
    TheronV1SceneCcbeEntry *entry);
int M11_GameView_MapTheronPresentedControlPointToSource(
    const M11_GameViewState* state,
    int presentedX,
    int presentedY,
    int* outX,
    int* outY);
int M11_GameView_CsbFmtownsUtilityFunctionKey(
    M11_GameViewState* state, int number, M11_GameInputResult* result);
/* Typing a champion's name on the DM2 character sheet. */
typedef enum {
    M11_DM2_NAME_KEY_BACKSPACE,
    M11_DM2_NAME_KEY_TAB,
    M11_DM2_NAME_KEY_ENTER
} M11_Dm2NameKey;
int M11_GameView_Dm2NameEditActive(const M11_GameViewState *state);
M11_GameInputResult M11_GameView_Dm2NameEditText(M11_GameViewState *state,
                                                 const char *text);
M11_GameInputResult M11_GameView_Dm2NameEditKey(M11_GameViewState *state,
                                                M11_Dm2NameKey key);
/* The DM2 save panel and its name field. */
int M11_GameView_Dm2SaveMenuActive(const M11_GameViewState *state);
M11_GameInputResult M11_GameView_Dm2SaveMenuText(M11_GameViewState *state,
                                                 const char *text);
M11_GameInputResult M11_GameView_Dm2SaveMenuBackspace(
    M11_GameViewState *state);

int M11_GameView_CsbFmtownsUtilityTextInputActive(
    const M11_GameViewState* state);
int M11_GameView_CsbFmtownsAnimationKeydown(M11_GameViewState* state);
M11_GameInputResult M11_GameView_ConsumeCsbFmtownsUtilityTextInput(
    M11_GameViewState* state, const char* text);
M11_GameInputResult M11_GameView_HandleCsbFmtownsUtilityTextKey(
    M11_GameViewState* state, M11_CsbFmtownsUtilityTextKey key);

/* One SDL finger contact after main_loop_m11 has mapped it into the native
 * source framebuffer.  Gesture commands deliberately re-enter the normal
 * M11 input / pointer routes: ReDMCSB COMMAND.C F0358/F0359/F0380 owns the
 * final C001..C006 dispatch, regardless of whether the host event began as
 * a mouse click, keyboard key, controller action, or touch gesture. */
typedef enum M11_TouchEventKind {
    M11_TOUCH_EVENT_DOWN = 1,
    M11_TOUCH_EVENT_MOVE = 2,
    M11_TOUCH_EVENT_UP = 3,
    M11_TOUCH_EVENT_CANCEL = 4
} M11_TouchEventKind;

M11_GameInputResult M11_GameView_HandleTouchEvent(M11_GameViewState* state,
                                                  M11_TouchEventKind kind,
                                                  int x,
                                                  int y,
                                                  uint32_t nowMs);
void M11_GameView_Draw(M11_GameViewState* state,
                       unsigned char* framebuffer,
                       int framebufferWidth,
                       int framebufferHeight);
/* The desktop cursor may be hidden only while the native overlay is drawable. */
int M11_GameView_NexusPointerOverlayReady(const M11_GameViewState* state,
                                             int framebufferWidth,
                                             int framebufferHeight);
void M11_GameView_DrawNexusPointerOverlay(const M11_GameViewState* state,
                                          unsigned char* framebuffer,
                                          int framebufferWidth,
                                          int framebufferHeight);
/* Render ReDMCSB ENTRANCE.C F0439's transient south-facing C255 map into a
 * 224x136 viewport buffer without mutating the loaded campaign map. */
int M11_GameView_RenderDm1Pc34EntranceC255(
    const M11_GameViewState* state, uint8_t* viewport_pixels,
    size_t viewport_pixel_count, int viewport_stride);
int M11_GameView_RenderDm1IigsEntranceC255(
    M11_GameViewState* state, uint8_t* viewport_pixels,
    size_t viewport_pixel_count, int viewport_stride);
/* Returns F31J C06's independently verified native selector surface. */
int M11_GameView_GetCsbFmtownsUtilityJapaneseFrame(
    const M11_GameViewState *state, const uint8_t **out_pixels,
    int *out_width, int *out_height);
/* Draw the F10 runtime graphics panel after the source-owned game frame.
 * It deliberately contains controls only, never substitute game artwork. */
void M11_GameView_DrawGraphicsPopup(const M11_GameViewState* state,
                                    unsigned char* framebuffer,
                                    int framebufferWidth,
                                    int framebufferHeight);
/* Whether the page shows a dialog with the picture of the original (F0427). */
int M11_GameView_Dm1SourceDialogShown(const M11_GameViewState *state);
/* The DM1 Modern page as it was before the F10 panel, the question about the
 * start menu or the timer's pause was drawn, with the place of that box. NULL
 * when none of them is up, or when a page that replaces the dungeon is. */
const unsigned char *M11_GameView_PageBehindBox(
    const M11_GameViewState *state, int box[4], int *dimmed);
/* FPS is sampled at actual SDL presentation time, independently of source
 * ticks, so the overlay never alters V1 game cadence. */
void M11_GameView_RecordPresentedFrame(M11_GameViewState* state,
                                       uint64_t nowMs);
/* Text scale (1..3) of host-owned dialogs: the larger of FONT SCALE and,
 * outside Original mode, UI SCALE. */
int M11_GameView_GetHostDialogTextScale(const M11_GameViewState* state);
void M11_GameView_DrawFpsOverlay(const M11_GameViewState* state,
                                 unsigned char* framebuffer,
                                 int framebufferWidth,
                                 int framebufferHeight);
int M11_GameView_GetPresentationSpecialPalette(const M11_GameViewState* state);
int M11_GameView_PickupItem(M11_GameViewState* state);
int M11_GameView_DropItem(M11_GameViewState* state);
int M11_GameView_CountChampionItems(const M11_GameViewState* state, int championIndex);
void M11_MessageLog_Push(M11_MessageLog* log, const char* text, unsigned char color);
int M11_GameView_GetMessageLogCount(const M11_GameViewState* state);
const char* M11_GameView_GetMessageLogEntry(const M11_GameViewState* state, int reverseIndex);

/* Post-move environmental transition check (pits, teleporters).
 * Returns 1 if a transition occurred. */
int M11_GameView_CheckPostMoveTransitions(M11_GameViewState* state);

/* Query the computed skill level for a champion via the lifecycle layer.
 * Returns the effective level (>= 0), or -1 on error. */
int M11_GameView_GetSkillLevel(const M11_GameViewState* state,
                               int championIndex,
                               int skillIndex);

int M11_GameView_ProbeF0230ParryAdjustedAttack(
    const M11_GameViewState* state,
    int championIndex,
    int random16,
    int creatureBaseAttack,
    int doubledMapDifficulty);
int M11_GameView_ProbeF0407ShootAttack(
    const M11_GameViewState* state,
    int championIndex,
    int weaponShootAttack);
int M11_GameView_ProbeF0328ThrowAttack(
    const M11_GameViewState* state,
    int championIndex,
    int baseAttack);
int M11_GameView_ProbeF0352PotionEyeDescription(
    const M11_GameViewState* state,
    int championIndex,
    unsigned int thingType,
    unsigned int iconIndex,
    unsigned int potionPower,
    const char* objectName,
    char* outText,
    unsigned int outCapacity);

/* Use the item in the active champion's hand slot (potions, flasks).
 * Returns 1 if an item was consumed/used. */
int M11_GameView_UseItem(M11_GameViewState* state);

/* Process tick emissions: log events, award XP, apply level-ups.
 * Normally called internally after each tick advance; exposed for
 * probe-level verification of emission-driven XP integration. */
void M11_GameView_ProcessTickEmissions(M11_GameViewState* state);

/* Return the source-owned F0337 total dungeon-view light amount.
 * The value is intentionally not clamped: darkness can leave a negative
 * intermediate amount before F0337 selects the darkest palette. */
int M11_GameView_GetLightLevel(const M11_GameViewState* state);

/* Compute the source dungeon-view palette index (0=brightest, 5=darkest).
 * This is the same F0337-backed value the V1 viewport renderer applies. */
int M11_GameView_GetNativeC71RedrawReceipt(const M11_GameViewState* state,
    DM1_PC34_C71RedrawReceipt* receipt);
int M11_GameView_GetDungeonPaletteIndex(const M11_GameViewState* state);
/* Copy the current map's authenticated F0173 door ornament ordinal table.
 * Returns zero when source metadata is unavailable; never exposes cache
 * pointers with a shorter lifetime than the game view. */
int M11_GameView_CopyCurrentMapDoorOrnamentTable(M11_GameViewState* state,
    int outLocalToGlobal[16]);

/* ── Creature animation API ── */

/* Durations in game ticks. */
#define M11_DAMAGE_FLASH_DURATION   4
/* ReDMCSB schedules C12_EVENT_HIDE_DAMAGE_RECEIVED for gameTime+5.
 * Keep champion HUD damage overlays source-locked separately from
 * the red viewport damage flash duration. */
#define M11_CHAMPION_DAMAGE_OVERLAY_DURATION 5
#define M11_ATTACK_CUE_DURATION     3
#define M11_CREATURE_HIT_OVERLAY_DURATION 5  /* ticks to show graphic-14 overlay */
#define M11_CREATURE_ANIM_PERIOD    6  /* ticks per idle-frame cycle */

/* Advance the animation frame counter and decrement timers.
 * Called once per game tick (from AdvanceIdleTick). */
void M11_GameView_TickAnimation(M11_GameViewState* state);

/* Signal that the party just took creature melee damage.
 * Starts the damage-flash and attack-cue timers.
 * creatureType: type index of the attacking creature (for cue sprite). */
void M11_GameView_NotifyDamageFlash(M11_GameViewState* state,
                                    int creatureType);

/* Query animation state (for probes). */
int M11_GameView_GetDamageFlashTimer(const M11_GameViewState* state);
int M11_GameView_GetAttackCueTimer(const M11_GameViewState* state);

/* Trigger a per-champion damage indicator overlay (GRAPHICS.DAT graphic 15).
 * The indicator displays for M11_CHAMPION_DAMAGE_OVERLAY_DURATION ticks. */
void M11_GameView_NotifyChampionDamage(M11_GameViewState* state,
                                       int championSlot,
                                       int damageAmount);
uint32_t M11_GameView_GetAnimTick(const M11_GameViewState* state);

/* Signal that the party just dealt melee damage to a creature.
 * Starts the graphic-14 viewport overlay timer. */
void M11_GameView_NotifyCreatureHit(M11_GameViewState* state,
                                    int damageAmount);
int M11_GameView_GetCreatureHitOverlayTimer(const M11_GameViewState* state);

/* Return the idle-animation frame index (0 or 1) for a given
 * creature type based on the current animTick. */
int M11_GameView_CreatureAnimFrame(const M11_GameViewState* state,
                                   int creatureType);

/* Return the attack-cue creature type (-1 if no active attack). */
int M11_GameView_GetAttackCueCreatureType(const M11_GameViewState* state);

/* ── Dialog / endgame query API ── */

/* Return 1 if the game has been won (Firestaff placed correctly). */
int M11_GameView_IsGameWon(const M11_GameViewState* state);

/* Return the tick at which the game was won (0 if not won). */
uint32_t M11_GameView_GetGameWonTick(const M11_GameViewState* state);

/* Return 1 when F0446 has reached the source endgame fluxcage-hide gate. */
int M11_GameView_GetEndgameDoNotDrawFluxcages(const M11_GameViewState* state);

/* Return 1 when F0446 delay playback has reached the final Endgame(TRUE) gate. */
int M11_GameView_GetEndgameFinalHandoffReady(const M11_GameViewState* state);

/* Return 1 when the final endgame screen should be visible. */
int M11_GameView_GetEndgameFinalPresentationReady(const M11_GameViewState* state);

/* Return 1 when the source endgame restart button has requested a restart. */
int M11_GameView_GetEndgameRestartRequested(const M11_GameViewState* state);

int M11_GameView_GetEndgameFuseReplayCursor(const M11_GameViewState* state);
int M11_GameView_GetEndgameFuseReplayEventCount(const M11_GameViewState* state);
int M11_GameView_GetEndgameFuseReplayCurrentEvent(const M11_GameViewState* state,
                                                  int* outType,
                                                  int* outAttack,
                                                  int* outCreatureType);

int M11_GameView_BuildEndgameFinalPresentationReceipt(
    const M11_GameViewState* state,
    DM1_V1_EndgameFinalPresentationReceiptPc34* outReceipt);

/* Return 1 if a dialog overlay is currently displayed. */
int M11_GameView_IsDialogOverlayActive(const M11_GameViewState* state);

/* Dismiss the dialog overlay if active.  Returns 1 if dismissed. */
int M11_GameView_DismissDialogOverlay(M11_GameViewState* state);

/* Show a dialog overlay with the given text.  Returns 1 on success. */
int M11_GameView_ShowDialogOverlay(M11_GameViewState* state,
                                   const char* text);

/* Show a dialog overlay with up to four source-style choice labels. */
int M11_GameView_ShowDialogOverlayChoices(M11_GameViewState* state,
                                          const char* text,
                                          const char* choice1,
                                          const char* choice2,
                                          const char* choice3,
                                          const char* choice4);

/* Return 1..4 after a choice is selected, or 0 if none was selected. */
int M11_GameView_GetDialogSelectedChoice(const M11_GameViewState* state);

/* ── Full-screen map overlay API ── */

/* Toggle the full-screen map overlay.  Returns 1 if now visible. */
int M11_GameView_ToggleMapOverlay(M11_GameViewState* state);

/* Return 1 if the map overlay is currently displayed. */
int M11_GameView_IsMapOverlayActive(const M11_GameViewState* state);

/* ── Full inventory panel API ── */

/* Toggle the full inventory panel.  Returns 1 if now visible. */
int M11_GameView_ToggleInventoryPanel(M11_GameViewState* state);

/* Return 1 if the inventory panel is currently displayed. */
int M11_GameView_IsInventoryPanelActive(const M11_GameViewState* state);

/* Return the currently selected inventory slot index (-1 = none). */
int M11_GameView_GetInventorySelectedSlot(const M11_GameViewState* state);

/* Return human-readable label for an inventory slot index. */
const char* M11_GameView_SlotName(int slotIndex);

/* ── Action-menu API (DM1 F0387 menu-mode) ── */

/* Return the currently acting champion ordinal (DM1 G0506).
 * 0 = no champion is acting (idle icon-cell mode).
 * 1..N = champion at index N-1 has been activated and the action
 * area is in menu mode. */
unsigned int M11_GameView_GetActingChampionOrdinal(const M11_GameViewState* state);

/* Set the acting champion by index (0..CHAMPION_MAX_PARTY-1).
 * Returns 1 on success, 0 if the champion slot is empty/dead/out
 * of range.  Mirrors F0389_MENUS_SetActingChampion for the bounded
 * subset we currently model (action-area state only; does not yet
 * emit the full champion-draw refresh or icon flag). */
int M11_GameView_SetActingChampion(M11_GameViewState* state, int championIndex);

/* Clear the acting champion, returning the action area to idle
 * icon-cell mode.  Mirrors F0388_MENUS_ClearActingChampion for
 * the bounded action-area subset. */
void M11_GameView_ClearActingChampion(M11_GameViewState* state);

/* Resolve the DM1 ActionSet indices for the currently acting
 * champion.  Returns the 3 action-name indices (0..43, or 255 =
 * C0xFF_ACTION_NONE) into outIndices[0..2].  Returns 1 when the
 * action area is in menu mode and the indices were filled,
 * 0 when idle (outIndices left untouched).
 *
 * Ref: ReDMCSB MENU.C G0489_as_Graphic560_ActionSets,
 *      F0389_MENUS_SetActingChampion action-set lookup. */
int M11_GameView_GetActingActionIndices(const M11_GameViewState* state,
                                        unsigned char outIndices[3]);

/* Look up the compiled DM1 action name for an action index (0..43, or 255).
 * Returns an empty string for C0xFF_ACTION_NONE and a pointer to a static
 * string otherwise. CSB M11 paths use their session-owned C699 source bytes
 * instead; see ReDMCSB MENU.C F0620 and G0490. */
const char* M11_GameView_GetActionName(unsigned char actionIndex);

/* Trigger the DM1 action-row click pathway for the currently acting
 * champion.  Mirrors F0391_MENUS_DidClickTriggerAction for the
 * bounded V1 slice we currently model:
 *
 *   - Returns 0 immediately when no champion is acting or when the
 *     chosen row resolves to C0xFF_ACTION_NONE (DM1 aborts without
 *     clearing the menu so the player can pick a valid row).
 *   - Emits a player-facing "CHAMPION: ACTION" log line in cyan.
 *   - For melee-contact actions (CHOP, PUNCH, KICK, STAB, SWING,
 *     HIT, THRUST, SLASH, BASH, JAB, STUN, HACK, BERZERK, CLEAVE,
 *     MELEE) advances one CMD_ATTACK tick through the existing M10
 *     orchestrator, which resolves damage, creature hit overlays
 *     and combat emissions exactly as the keyboard strike path.
 *   - ALWAYS clears the acting champion at the end (F0391 /
 *     F0388_MENUS_ClearActingChampion semantics), closing the
 *     action menu and restoring idle icon-cell presentation.
 *
 * actionListIndex must be 0..2.  Returns 1 when a tick-level
 * action was committed, 0 otherwise (including the NONE-row early
 * exit).  Ref: ReDMCSB MENU.C F0391, F0407; ACTIDRAW.C F0387. */
int M11_GameView_TriggerActionRow(M11_GameViewState* state,
                                  int actionListIndex);

/* Theron's Quest: the click box of a near pile in the last picture, as left,
 * right, top and bottom in the view, and its top thing. Cells 0 and 1 are the
 * front left and right of the party's square, 2 and 3 the back right and left
 * of the next, 4 an alcove ahead. Returns 0 when nothing lies there. */
int M11_GameView_TheronPileBox(const M11_GameViewState* state, int cell,
                               int box[4], unsigned short* thing);

/* Probe-visibility helpers for DM1 projectile / spell action
 * downstream effects.  These let probes observe that action-menu
 * projectile rows (FIREBALL / LIGHTNING / DISPELL / INVOKE /
 * SHOOT / THROW) actually spawn a projectile into world.projectiles
 * without needing to wire a full ObjectInfo action-hand harness.
 *
 * GetProjectileCount returns the count of live entries in
 * GameWorld.projectiles (wraps world.projectiles.count).
 *
 * TriggerNonMeleeActionByIndex invokes the F0407-style handler
 * for a chosen action-name index (0..43) against the acting
 * champion, bypassing the ActionSet-from-hand resolution.  This
 * is a test helper that mirrors exactly the same dispatch path
 * M11_GameView_TriggerActionRow uses when F0391 selects a
 * non-melee action from the champion's action list: it emits
 * the "CHAMPION: ACTION" log line, runs the bounded V1 handler
 * (which may spawn a projectile, adjust MagicState, etc.),
 * advances a CMD_NONE tick, and clears the acting champion.
 * Melee-contact actions are not routed here (they require the
 * CMD_ATTACK orchestrator path, which already has coverage via
 * the row-click probe invariants).
 *
 * Returns 1 when the handler reported AL1245_B_ActionPerformed=
 * TRUE (i.e. the projectile was spawned, mana was deducted, or
 * a deterministic effect was applied), 0 otherwise.
 *
 * Ref: ReDMCSB MENU.C F0407_MENUS_IsActionPerformed. */
int M11_GameView_GetProjectileCount(const M11_GameViewState* state);
/* Runs CLIKVIEW.C F0373 for one floor object treated as the painted pile top. */
int M11_GameView_ProbeDm1RenderedPileGrab(M11_GameViewState* state,
    unsigned short thing, int mapX, int mapY);
int M11_GameView_TriggerNonMeleeActionByIndex(M11_GameViewState* state,
                                              int championIndex,
                                              int actionIndex);
int M11_GameView_ProbeF0407FuseImmediate(M11_GameViewState* state,
                                         int championIndex);

/* V1 projectile cycle probe hook: drive one tick of the V1
 * projectile advance over all live projectiles.  Normally invoked
 * from M11_GameView_ProcessTickEmissions each orchestrator tick;
 * exposed here so probes can deterministically step projectiles
 * without replaying the full orchestrator pipeline.  Calls
 * F0811_PROJECTILE_Advance_Compat per live slot, applies the new
 * state or despawns on impact (with explosion spawn + damage +
 * log cue as the bounded V1 slice).  Safe on empty lists. */
void M11_GameView_AdvanceProjectilesOnce(M11_GameViewState* state);

/* Probe-visible creature projectile insertion hook.  Drives the same
 * M11 runtime creature-AI launch branch used by AdvanceIdleTick after
 * a group has been located on the current map; returns 1 when a live
 * projectile slot was inserted and first-move scheduled. */
int M11_GameView_ProbeCreatureProjectileRuntimeLaunch(M11_GameViewState* state,
                                                      unsigned short groupThing,
                                                      int groupIndex,
                                                      int groupMapX,
                                                      int groupMapY);

/* Probe-visible creature wander hook (ReDMCSB GROUP.C F0209 WANDER branch,
 * reached through F0810_DM1_GROUP_DispatchBehavior_Compat).  Drives the same
 * route the tick loop takes when a group can neither see nor smell the
 * party: F0810 rolls the 50% move chance, picks a direction and validates it
 * with F0811, and this applies the returned DM1_ACTION_MOVE.  Returns 1 when
 * the group relocated, writing the new square to outNewX/outNewY (which
 * receive the unchanged origin when the group stayed put). */
int M11_GameView_ProbeCreatureWanderStep(M11_GameViewState* state,
                                         unsigned short groupThing,
                                         int groupIndex,
                                         int groupMapX,
                                         int groupMapY,
                                         int* outNewX,
                                         int* outNewY);

/* Probe-visible Giggler steal hook (ReDMCSB GROUP.C F0193
 * GROUP_StealFromChampion).  Drives the same F0822-owned route the tick loop
 * takes when a C02 Giggler shares the party square: it resolves the steal
 * receipt, moves each stolen thing from the champion's inventory into the
 * group's GROUP.Slot possession chain, and adopts the returned flee
 * behaviour.  Returns 1 when the receipt resolved (even if nothing was
 * taken), 0 when the group is not a Giggler or the inputs are invalid. */
int M11_GameView_ProbeGigglerStealFromChampion(M11_GameViewState* state,
                                               int groupIndex,
                                               int championIndex);

/* Probe-visible creature flee hook (ReDMCSB GROUP.C F0209
 * T0209094_FleeFromTarget).  Drives the same F0820-owned retreat branch the
 * tick loop takes for a DM1_BEHAVIOR_FLEE group: it inverts the toward-party
 * primary/secondary direction pair and attempts one move.  Returns 1 when the
 * group actually relocated, writing the new square to outNewX/outNewY (which
 * receive the unchanged origin when no retreat square was walkable). */
int M11_GameView_ProbeCreatureFleeStep(M11_GameViewState* state,
                                       unsigned short groupThing,
                                       int groupMapX,
                                       int groupMapY,
                                       int* outNewX,
                                       int* outNewY);

/* Probe the DM1 V1 creature fixed-possession materialization bridge.
 * Mirrors GROUP.C F0186 allocation through F0166-style unused object slots
 * and F0267-style placement from CM1_MAPX_NOT_ON_A_SQUARE onto the target
 * square. Returns the number of object things materialized, or -1 on error. */
int M11_GameView_ProbeMaterializeCreatureFixedPossessionDrops(
    M11_GameViewState* state,
    int creatureType,
    int sourceCell,
    int mapIndex,
    int mapX,
    int mapY);
int M11_GameView_ProbeCheckCreatureGroupDeathAndDrop(
    M11_GameViewState* state,
    unsigned short groupThing,
    int mapIndex,
    int mapX,
    int mapY);

/* Drives the production CHAMPION.C F0319 death check without advancing an
 * unrelated timeline tick.  Probe-only: callers must provide the live M11
 * world state that the normal tick route owns. */
void M11_GameView_ProbeCheckPartyDeath(M11_GameViewState* state);

/* V1 explosion cycle probe hook: drive one tick of the V1 explosion
 * advance over all live explosion slots.  Normally invoked from
 * M11_GameView_ProcessTickEmissions each orchestrator tick right after
 * the projectile advance; exposed here so probes can deterministically
 * step explosion aftermath without replaying the orchestrator pipeline.
 * Calls F0822_EXPLOSION_Advance_Compat per live slot, applies its
 * champion/group damage actions, and either despawns (one-shot: fire-
 * ball, lightning) or commits the advanced state with the new
 * currentFrame / decayed attack (persistent: poison cloud, smoke).
 * Safe on empty lists. */
void M11_GameView_AdvanceExplosionsOnce(M11_GameViewState* state);

/* Probe shim for the internal m11_summarize_square_things helper so
 * probes can verify that runtime-only projectiles / explosions show
 * up in the viewport cell summary (this is what drives the sprite
 * being drawn as the projectile travels across cells). */
int M11_GameView_CountCellProjectiles(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY);
int M11_GameView_CountCellExplosions(
    const struct GameWorld_Compat* world,
    int mapIndex,
    int mapX,
    int mapY);

int M11_GameView_GetWallSetGraphicIndex(int wallSet, int wallSet0GraphicIndex);
int M11_GameView_GetViewportRect(int* outX, int* outY, int* outW, int* outH);
int M11_GameView_GetObjectIconIndexForThing(const M11_GameViewState* state,
                                            unsigned short thingId);
int M11_GameView_GetC3200CreatureZonePoint(int coordSet,
                                           int depthIndex,
                                           int visibleCount,
                                           int slotIndex,
                                           int* outX,
                                           int* outY);
int M11_GameView_GetC3200CreatureSideZonePoint(int coordSet,
                                               int depthIndex,
                                               int sideHint,
                                               int visibleCount,
                                               int slotIndex,
                                               int* outX,
                                               int* outY);
void M11_GameView_GetObjectPileShiftIndices(int pileIndex,
                                            int* outXIndex,
                                            int* outYIndex);
int M11_GameView_GetObjectShiftValue(int shiftSet, int shiftIndex);
unsigned int M11_GameView_GetObjectAspectGraphicInfo(int aspectIndex);
int M11_GameView_GetObjectAspectCoordinateSet(int aspectIndex);
int M11_GameView_ObjectUsesFlipOnRight(int thingType, int subtype,
                                       int relativeCell);
int M11_GameView_GetCreaturePaletteChange(int depthPaletteIndex,
                                          int paletteIndex);

/* ── Creature aspect query API (for probes) ── */

/* Return the coordinate set index (0-10) for a creature type. */
int M11_GameView_GetCreatureCoordinateSet(int creatureType);

/* Return the transparent color index for a creature type. */
int M11_GameView_GetCreatureTransparentColor(int creatureType);

/* Return front-cell viewport placement for a creature duplicate using
 * original Graphic558 center/bottom coordinates.  Exposed for probe
 * verification of original-data-backed coordinate extraction. */
void M11_GameView_GetCreatureFrontSlotPoint(int coordSet,
                                            int depthIndex,
                                            int visibleCount,
                                            int slotIndex,
                                            int* outCenterX,
                                            int* outBottomY);

/* Return the front-pose GRAPHICS.DAT sprite index for a creature at a
 * given depth. Returns 0 for invalid inputs. */
unsigned int M11_GameView_GetCreatureSpriteForDepth(int creatureType, int depthIndex);

/* Return the GRAPHICS.DAT sprite index selected for an actual view using
 * creature direction vs party direction and optional attack state.
 * outMirror receives whether the side pose should be mirrored. */
unsigned int M11_GameView_GetCreatureSpriteForView(int creatureType,
                                                   int depthIndex,
                                                   int creatureDir,
                                                   int partyDir,
                                                   int attacking,
                                                   int* outMirror);

/* Query replacement color palette indices for a creature type.
 * Returns 1 if the creature uses replacement colors, 0 if not.
 * outReplDst9/outReplDst10 receive the target palette indices. */
int M11_GameView_GetCreatureReplacementColors(int creatureType,
                                               int* outReplDst9,
                                               int* outReplDst10);

/* Return the CREATURE_INFO GraphicInfo bitfield for a creature type.
 * Values are extracted verbatim from ReDMCSB
 * G0243_as_Graphic559_CreatureInfo[].GraphicInfo (DM1 PC v3.4).
 * Returns 0 for invalid creature types.
 * See m11_game_view.c for M11_CREATURE_GI_MASK_* bit definitions. */
unsigned int M11_GameView_GetCreatureGraphicInfo(int creatureType);

/* Boolean queries on the source-backed GraphicInfo table.  These mirror
 * the DEFS.H flags that control whether dedicated side/back/attack
 * bitmaps exist and whether the FRONT bitmap should be mirrored when
 * falling back. */
int M11_GameView_CreatureHasSideBitmap(int creatureType);
int M11_GameView_CreatureHasBackBitmap(int creatureType);
int M11_GameView_CreatureHasAttackBitmap(int creatureType);
int M11_GameView_CreatureHasFlipNonAttack(int creatureType);
int M11_GameView_CreatureHasFlipAttack(int creatureType);

/* Source-backed queries for MASK0x0003_ADDITIONAL,
 * MASK0x0080_SPECIAL_D2_FRONT, MASK0x0100_SPECIAL_D2_FRONT_IS_FLIPPED_FRONT,
 * MASK0x0400_FLIP_DURING_ATTACK, and the M052/M053 offset amplitude
 * fields of CREATURE_INFO.GraphicInfo.  Reference:
 * ReDMCSB DUNVIEW.C F097 (_LoadGraphics) native-bitmap allocation loop
 * and F1512-render offset computation, plus F0179_GROUP_GetCreature-
 * AspectUpdateTime (GROUP2.C) for runtime flip behaviour. */
int M11_GameView_GetCreatureAdditional(int creatureType);
int M11_GameView_CreatureHasSpecialD2Front(int creatureType);
int M11_GameView_CreatureHasD2FrontIsFlippedFront(int creatureType);
int M11_GameView_CreatureHasFlipDuringAttack(int creatureType);
int M11_GameView_GetCreatureMaxHorizontalOffset(int creatureType);
int M11_GameView_GetCreatureMaxVerticalOffset(int creatureType);

/* Total GRAPHICS.DAT native-bitmap slots F097_xxxx_DUNGEONVIEW_LoadGraphics
 * allocates for this creature in order:
 *   [Front] [Side?] [Back?] [SpecialD2?] [Attack?] [AdditionalFront x N?]
 * The SpecialD2 slot is present when MASK0x0080_SPECIAL_D2_FRONT is set
 * and MASK0x0100_SPECIAL_D2_FRONT_IS_FLIPPED_FRONT is clear (guarded by
 * the C06_COMPILE_DM10aEN..DM13bFR block in DUNVIEW.C; BUG0_00 notes
 * this slot is allocated but never read by the renderer).
 * Additional-front slots are only allocated when MASK0x0004_FLIP_NON_ATTACK
 * is clear. */
int M11_GameView_GetCreatureNativeBitmapCount(int creatureType);

/* Return the text rows currently exposed by the Theron V1 startup renderer.
 * This is a render-facing test hook: it intentionally mirrors M11 startup
 * screen labels and cursor/status state without depending on framebuffer OCR. */
int M11_GameView_GetTheronStartupRenderRows(
    const M11_GameViewState* state,
    char rows[][M11_THERON_STARTUP_RENDER_ROW_CAPACITY],
    int maxRows);

/* Machine-readable Theron startup layout.  This is the render-facing
 * contract used before decoded Track 02 menu/mirror art replaces the bounded
 * text screen; callers should use element fields instead of parsing row text. */
int M11_GameView_GetTheronStartupLayout(
    const M11_GameViewState* state,
    M11_TheronStartupElement* elements,
    int maxElements);

/* Binds externally authenticated Track 02 campaign evidence to the active
 * M11 Theron host state. A failed bind clears all capture-ready flags. */
int M11_GameView_TheronBindTrack02CaptureCampaignAdmission(
    M11_GameViewState* state,
    const Theron_V1Track02CaptureCampaignReceipt* campaign,
    const Theron_V1Track02CaptureTraceRuntimeAdmissionReceipt* dungeonWindow);
/* Starts the no-draw capture-required lifecycle from one current direct
 * ISO/BIN/CUE receipt and the existing opaque capture plan. */
int M11_GameView_TheronBindTrack02StartupCaptureRequired(
    M11_GameViewState* state,
    const Theron_V1Track02CampaignMediaDiscoveryReceipt* campaignMedia,
    const Theron_V1Track02CaptureTargetPlan* campaignPlan,
    uint32_t campaignMediaScanEpoch);
/* Rechecks the exact external campaign receipt that published capture
 * readiness. Any changed trace, route bundle, or opaque dungeon window clears
 * readiness; this remains a no-draw provenance gate. */
int M11_GameView_TheronTrack02CaptureCampaignAdmissionCurrent(
    M11_GameViewState* state,
    const Theron_V1Track02CaptureCampaignReceipt* campaign,
    const Theron_V1Track02CaptureTraceRuntimeAdmissionReceipt* dungeonWindow);
/* Extends capture-currentness to the live direct CUE/BIN/ISO receipt. The
 * capture campaign stays opaque and is cleared on re-scan epoch, layout, plan,
 * or launch-trace drift. */
int M11_GameView_TheronTrack02CaptureCampaignAdmissionCurrentForDirectMedia(
    M11_GameViewState* state,
    const Theron_V1Track02CaptureCampaignReceipt* campaign,
    const Theron_V1Track02CaptureTraceRuntimeAdmissionReceipt* dungeonWindow,
    const Theron_V1Track02CampaignMediaDiscoveryReceipt* campaignMedia,
    const Theron_V1Track02RawMediaIntakeReceipt* refreshedMedia,
    const Theron_V1Track02CaptureTargetPlan* campaignPlan,
    uint32_t campaignMediaScanEpoch);

/* Publishes a verified non-startup CD record as opaque no-draw readiness.
 * A failed bind clears this independent receipt and leaves every draw path
 * unchanged. */
int M11_GameView_TheronBindTrack02SectorRecordAdmission(
    M11_GameViewState* state,
    const Theron_V1Track02SectorRecordAdmissionReceipt* receipt);
/* Accepts only a complete hash-first direct corpus discovery and delegates its
 * opaque record receipt to the existing no-draw sector admission. */
int M11_GameView_TheronBindTrack02SectorRecordCorpusDiscovery(
    M11_GameViewState* state,
    const Theron_V1Track02SectorRecordCorpusDiscoveryReceipt* discovery);
/* Consumes only a READY direct CUE/BIN + coalesced-trace descriptor intake;
 * delegates its opaque descriptor to the existing corpus admission. */
int M11_GameView_TheronBindTrack02LevelObjectDescriptorCaptureIntake(
    M11_GameViewState* state,
    const Theron_V1Track02LevelObjectDescriptorCaptureIntakeReceipt* receipt);
/* Binds only a READY descriptor-chain bitmap/palette capture identity to the
 * M11 presentation boundary. The resulting state is explicitly no-draw and
 * cannot provide palette entries, bitmap bytes, or render permission. */
int M11_GameView_TheronBindTrack02DescriptorBitmapPaletteCaptureIntake(
    M11_GameViewState* state,
    const Theron_V1Track02DescriptorBitmapPaletteCaptureIntakeReceipt* receipt);
/* Returns current opaque presentation provenance only. A true result still
 * means no-draw; it is not a renderer or decoder admission. */
int M11_GameView_TheronTrack02DescriptorBitmapPalettePresentationNoDrawCurrent(
    const M11_GameViewState* state);
int M11_GameView_TheronBindTrack02DungeonCapturePlan(
    M11_GameViewState* state,
    const Theron_V1Track02DungeonCapturePlanAdmissionReceipt* receipt);
/* Joins the imported opaque artifact's dungeon row to the original
 * descriptor-selected $e009 capture retained by the direct sector corpus.
 * It is a live no-draw handoff gate, not a payload or rendering admission. */
int M11_GameView_TheronBindTrack02HandoffLoaderCapture(
    M11_GameViewState* state,
    const Theron_V1Track02HandoffArtifactCorpusReceipt* artifact_corpus,
    const Theron_V1Track02SectorRecordCorpusDiscoveryReceipt* sector_corpus,
    const Theron_V1Track02CaptureTargetPlan* plan,
    const Theron_V1Track02LaunchTraceIdentityReceipt* trace_identity,
    uint32_t campaign_media_scan_epoch);
/* Binds an immutable G8 FIFO sidecar only as current capture-required/no-draw
 * lifecycle provenance. It cannot promote a route or provide payload bytes. */
int M11_GameView_TheronBindTrack02G8FifoSidecarCaptureRequired(
    M11_GameViewState* state,
    const Theron_V1Track02G8FifoSidecarReceipt* sidecar,
    const Theron_V1Track02HandoffArtifactCorpusReceipt* artifact_corpus,
    uint32_t campaign_media_scan_epoch);
/* Rechecks an opaque later descriptor-selected CD record against the current
 * direct layout and replay tail. It never exposes record bytes or semantics. */
int M11_GameView_TheronTrack02SectorRecordAdmissionCurrentForDirectMedia(
    M11_GameViewState* state,
    const Theron_V1Track02SectorRecordAdmissionReceipt* receipt,
    const Theron_V1Track02CampaignMediaDiscoveryReceipt* campaignMedia,
    const Theron_V1Track02RawMediaIntakeReceipt* refreshedMedia,
    const Theron_V1Track02CaptureTargetPlan* campaignPlan,
    const Theron_V1Track02LoaderTraceReplayConsistencyReceipt* replay,
    uint32_t campaignLayoutEpoch,
    uint32_t campaignMediaScanEpoch);
/* Binds one already observed descriptor-selected later record to the first
 * live dungeon handoff. It is an opaque M11 world/level-object boundary only:
 * missing corpus, media/trace/replay drift, or any semantic/draw flag clears
 * it rather than constructing a level, object, or visual fallback. */
int M11_GameView_TheronBindTrack02FirstDungeonWorldAdmission(
    M11_GameViewState* state,
    const Theron_V1Track02SectorRecordAdmissionReceipt* receipt,
    const Theron_V1Track02CampaignMediaDiscoveryReceipt* campaignMedia,
    const Theron_V1Track02RawMediaIntakeReceipt* refreshedMedia,
    const Theron_V1Track02CaptureTargetPlan* campaignPlan,
    const Theron_V1Track02LoaderTraceReplayConsistencyReceipt* replay,
    uint32_t campaignLayoutEpoch,
    uint32_t campaignMediaScanEpoch);

/* Requires a current direct-only campaign layout and replay receipt plus Soul
 * Room epoch 1 followed by dungeon-handoff epoch 2 from one source-trace and
 * converted HuC6280 event-log identity. This is route readiness only and
 * never enables draw. */
int M11_GameView_TheronBindTrack02LiveLoaderRouteAdmission(
    M11_GameViewState* state,
    const Theron_V1Track02LiveLoaderRouteAdmissionReceipt* receipt,
    const Theron_V1Track02CampaignMediaDiscoveryReceipt* campaignMedia,
    const Theron_V1Track02RawMediaIntakeReceipt* refreshedMedia,
    const Theron_V1Track02CaptureTargetPlan* campaignPlan,
    const Theron_V1Track02LoaderTraceReplayConsistencyReceipt* replay,
    uint32_t campaignLayoutEpoch,
    uint32_t campaignMediaScanEpoch,
    Theron_V1Track02LiveRouteKind route,
    uint32_t epoch);
int M11_GameView_TheronBindSrmCampaignReplayReceipt(
    M11_GameViewState* state, const Theron_V1SrmCampaignReplayReceipt* receipt);
int M11_GameView_TheronBindSrmLaunchDiscoveryReceipt(
    M11_GameViewState* state, const Theron_V1SrmLaunchDiscoveryReceipt* receipt);

/* Total derived-bitmap cache slots F460_xxxx_START_CalculateDerivedBitmap-
 * CacheSizes reserves for this creature (Front D3 + Front D2 always,
 * +2 for each pose with a dedicated bitmap, +3 per additional front). */
int M11_GameView_GetCreatureDerivedBitmapCount(int creatureType);

/* Return the floor ornament ordinal for a viewport cell position.
 * relForward/relSide are relative to party position/facing. */
int M11_GameView_GetFloorOrnamentOrdinal(const M11_GameViewState* state,
                                         int relForward, int relSide);

/* Source endgame title placement helper for probes.  Mirrors
 * ENDGAME.C:F0444_STARTEND_Endgame spacing: title starts after
 * Champion.Name, with an extra character gap unless the title begins
 * with ',', ';', or '-'. */
int M11_GameView_EndgameTitleXForSourceText(const char* name, const char* title);

int M11_GameView_GetMirrorCatalogCount(const M11_GameViewState* state);
int M11_GameView_GetMirrorNameByOrdinal(const M11_GameViewState* state,
                                        int mirrorOrdinal,
                                        char* outName,
                                        int outSize);
int M11_GameView_GetMirrorTitleByOrdinal(const M11_GameViewState* state,
                                         int mirrorOrdinal,
                                         char* outTitle,
                                         int outSize);
int M11_GameView_RecruitChampionByMirrorOrdinal(M11_GameViewState* state,
                                                int mirrorOrdinal);
int M11_GameView_RecruitChampionByMirrorName(M11_GameViewState* state,
                                             const char* name);
int M11_GameView_GetFrontMirrorOrdinal(const M11_GameViewState* state);
int M11_GameView_CsbF0282ChampionPanelGateActive(
    const M11_GameViewState* state, int* out_front_ordinal,
    int* out_candidate_ordinal, int* out_party_index);
/* Probe compatibility adapter for the source-owned D1C champion-mirror
 * C346 wall-ornament destination.  Coordinates remain viewport-relative. */
int M11_GameView_GetDm1WallOrnamentZone(int* outX,
                                        int* outY,
                                        int* outW,
                                        int* outH);
int M11_GameView_GetD1CWallOrnamentZone(const M11_GameViewState* state,
                                         int* outX,
                                         int* outY,
                                         int* outW,
                                         int* outH);
/* Compatibility-only geometry and material adapters for legacy M11 probes.
 * They delegate to DM1 PC34 layout helpers and never alter runtime drawing. */
int M11_GameView_GetV1StatusHandSlotBoxZone(int slot, int hand,
                                            int* outX, int* outY,
                                            int* outW, int* outH);
int M11_GameView_GetV1DamageNumberOriginPc34(int slot, int amount,
                                             int inventoryChampion,
                                             int* outX, int* outY);
int M11_GameView_GetV1ChampionIconZone(int slot,
                                       int* outX, int* outY,
                                       int* outW, int* outH);
/* Which thing a click at this place of the 320x200 picture would reach, as a
 * number that differs between neighbours, or 0. For a gamepad's pointer, which
 * jumps between them; the click itself is still resolved by the mouse routes. */
/* 1 on a page before the game where nothing but the pointer chooses: the
 * language page and the FM Towns menu of Chaos Strikes Back. */
int M11_GameView_PointerPage(const M11_GameViewState* state);
/* 1 in a dungeon whose picture has Dungeon Master's places to click. */
int M11_GameView_UsesDm1Pointer(const M11_GameViewState* state);
int M11_GameView_PointerTarget(const M11_GameViewState* state, int x, int y);
int M11_GameView_GetV1ActionIconCellZone(
    int champion_slot, int* out_x, int* out_y, int* out_w, int* out_h);
/* ReDMCSB ACTIDRAW.C F0386's final action-cell hatch decision.  This
 * consumes the live C11/F0407 disabled-action receipt; it does not create a
 * second cooldown or infer a state from host timing. */
int M11_GameView_ShouldHatchV1ActionIconCell(
    const M11_GameViewState* state, int champion_slot);
int M11_GameView_GetV1ActionMenuRowZone(
    int row, int* out_x, int* out_y, int* out_w, int* out_h);
int M11_GameView_GetV1SlotBoxNormalGraphicId(void);
int M11_GameView_GetV1SlotBoxActingHandGraphicId(void);
int M11_GameView_GetV1StatusHandSlotGraphic(
    const M11_GameViewState* state, int slot, int hand);
int M11_GameView_GetV1StatusNameColor(
    const M11_GameViewState* state, int champion_slot);
int M11_GameView_GetV1StatusNameClearColor(void);
int M11_GameView_GetV1StatusBoxFillColor(void);
int M11_GameView_GetV1StatusBoxZoneId(int champion_slot);
int M11_GameView_GetV1StatusBoxZone(
    int champion_slot, int* out_x, int* out_y, int* out_w, int* out_h);
int M11_GameView_GetV1StatusNameClearZoneId(int champion_slot);
int M11_GameView_GetV1StatusNameTextZoneId(int champion_slot);
int M11_GameView_GetV1StatusNameZone(
    int champion_slot, int* out_x, int* out_y, int* out_w, int* out_h);
int M11_GameView_GetV1StatusNameTextZone(
    int champion_slot, int* out_x, int* out_y, int* out_w, int* out_h);
int M11_GameView_GetV1StatusHandParentZoneId(int champion_slot);
int M11_GameView_GetV1StatusHandZoneId(int champion_slot, int hand_index);
int M11_GameView_GetV1StatusHandZone(
    int champion_slot, int hand_index,
    int* out_x, int* out_y, int* out_w, int* out_h);
int M11_GameView_GetV1StatusBarGraphZoneId(int champion_slot);
int M11_GameView_GetV1StatusBarZoneId(int stat_index);
int M11_GameView_GetV1StatusBarValueZoneId(
    int champion_slot, int stat_index);
int M11_GameView_GetV1StatusBarZone(
    int champion_slot, int stat_index,
    int* out_x, int* out_y, int* out_w, int* out_h);
int M11_GameView_GetV1ChampionBarColor(int champion_slot);
int M11_GameView_GetV1StatusBarBlankColor(void);
int M11_GameView_GetV1StatusBoxBaseGraphic(
    const M11_GameViewState* state, int champion_slot);
int M11_GameView_GetV1DeadStatusBoxGraphicId(void);
int M11_GameView_ProbeCsbRuntimeOverlayDrawStats(
    const M11_GameViewState *state,
    int *out_object_sprite_count,
    int *out_object_icon_count,
    int *out_object_marker_count,
    int *out_group_sprite_count,
    int *out_group_marker_count,
    int *out_projectile_sprite_count,
    int *out_projectile_material_count,
    int *out_projectile_marker_count,
    int *out_explosion_sprite_count,
    int *out_explosion_marker_count);
/* Admit an exact source-owned C14 into the active CSB boot profile.  The
 * ordinary M11 F0128 frame consumes the profile queue with no marker path. */
int M11_GameView_AdmitCsbPostTeleportProjectileImpact(
    M11_GameViewState *state,
    int map_index, int map_x, int map_y, uint16_t projectile_thing,
    int projectile_aspect_ordinal, int side, int coordinate_set);
/* Read-only M11 viewport inspection for HoC false-item regression probes. */
int M11_GameView_ProbeViewportFloorItemCounts(
    const M11_GameViewState* state, int relForward, int relSide,
    int* outMapX, int* outMapY, int* outElementType,
    int* outFloorItemCount, int* outSummaryItemCount);
int M11_GameView_GetDm1HocMenuRouteReceipt(
    const M11_GameViewState* state,
    DM1_V1_EntranceMenuRouteReceiptPc34* outReceipt);
int M11_GameView_SelectFrontMirrorCandidate(M11_GameViewState* state);
int M11_GameView_ConfirmMirrorCandidate(M11_GameViewState* state,
                                        int reincarnate);
int M11_GameView_BeginMirrorCandidateReincarnateRename(M11_GameViewState* state);
int M11_GameView_ApplyMirrorCandidateRenameAscii(M11_GameViewState* state,
                                                 int ch);
int M11_GameView_ApplyMirrorCandidateRenameCommand(M11_GameViewState* state,
                                                   int command);
int M11_GameView_HandleMirrorCandidateRenameClick(M11_GameViewState* state,
                                                  int x,
                                                  int y);
int M11_GameView_CancelMirrorCandidate(M11_GameViewState* state);
/* Returns 1 only when a source-owned DM2 leader-hand icon rectangle is
 * available. The current GDAT route has no proven rectangle, so it fails
 * closed and clears every output. */
int M11_GameView_GetDm2LeaderHandObjectIconZone(int* outX,
                                                int* outY,
                                                int* outW,
                                                int* outH);
int M11_GameView_GetDm2LeaderHandObjectCursorIconZone(
    const M11_GameViewState* state,
    int* outX,
    int* outY,
    int* outW,
    int* outH);
uint32_t M11_GameView_GetDm2LeaderHandObject(const M11_GameViewState* state);
uint32_t M11_GameView_GetDm2InventoryObject(const M11_GameViewState* state,
                                            int championIndex,
                                            int championSlot);
/* Return the authenticated DM2 startup-menu New Game hit rectangle after the
 * platform title hands off to its source-owned menu. Test automation uses its
 * center instead of guessing coordinates; normal input uses the same route. */
int M11_GameView_GetDm2StartupMenuNewGameHitRect(
    const M11_GameViewState* state,
    int* outX, int* outY, int* outW, int* outH);
/* Return the authentic DM2 startup-menu Quit hit rectangle for deterministic
 * input tests. The rectangle comes from the mounted source RAW4 event table. */
int M11_GameView_GetDm2StartupMenuQuitHitRect(
    const M11_GameViewState* state,
    int* outX, int* outY, int* outW, int* outH);
/* True once the source GAME_LOAD New Game world is prepared for the
 * authenticated mirror-selection input. Intended for deterministic
 * automation; ordinary input remains driven by the game. */
int M11_GameView_Dm2PreselectionReady(const M11_GameViewState* state);
int M11_GameView_Dm2LeaderHandObjectIconAvailable(
    const M11_GameViewState* state);
/* A champion lifted in the formation panel of DM2 takes the pointer's place. */
int M11_GameView_Dm2LiftedChampion(const M11_GameViewState* state,
                                   int* hero, int* frame);
/* The object that DrawLeaderHandCursor laid over a DM2 page: the page without
 * it, its 18x18 pixels with a mask, its picture number (see
 * m11_modern_item_pictures.h) and its place. Zero when the page shows none. */
int M11_GameView_Dm2HeldItem(const M11_GameViewState *state,
    const uint8_t indexed[320 * 200], uint8_t restored[320 * 200],
    uint8_t pixels[18 * 18], uint8_t drawn[18 * 18], int *number, int *left, int *top);
int DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(M11_GameViewState* state,
                                        unsigned short thing);
void DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(M11_GameViewState* state);
unsigned short DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(const M11_GameViewState* state);
int DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(const M11_GameViewState* state);
/* PC34 F0070 owns the native cursor independently of the object hand. */
int M11_GameView_HasFormationCursor(const M11_GameViewState* state);
int M11_GameView_CsbAtariCursorReady(const M11_GameViewState* state);
int M11_GameView_CsbFmtownsCursorReady(const M11_GameViewState* state);
void M11_GameView_DrawLeaderHandCursor(const M11_GameViewState* state,
                                       unsigned char* framebuffer,
                                       int framebufferWidth,
                                       int framebufferHeight);
int DM1_V1_M11Runtime_GetInventorySlotIconIndexPc34Compat(const M11_GameViewState* state,
                                             int championSlot);
int DM1_V1_M11Runtime_GetLeaderHandObjectNamePc34Compat(const M11_GameViewState* state,
                                           char* out,
                                           int outSize);
int DM1_V1_M11Runtime_DecodeInventoryActionHandScrollTextPc34Compat(
    const M11_GameViewState* state,
    char* out,
    int outSize);
int DM1_V1_M11Runtime_OpenActionHandChestPc34Compat(M11_GameViewState* state);
void DM1_V1_M11Runtime_CloseOpenChestPc34Compat(M11_GameViewState* state);
unsigned short DM1_V1_M11Runtime_GetOpenChestThingPc34Compat(const M11_GameViewState* state);

/* M11_DM1 V1 sub-cell hit mask (BUG-111).  Source-locked per
 * ReDMCSB DEFS.H M550 (DUNGEON.C:1085).  Full-square creatures
 * use 0x0F (all 4 sub-cells); quarter-square / giant / 2x2
 * creatures use 0xF0 (high nibble).  v1 always uses 0x0F
 * because per-sub-cell positioning is deferred to post-M10. */
#define M11_DM1_CELL_OCCUPIED_MASK 0x0Fu
#define M11_DM1_CELL_OCCUPIED_QUARTER 0xF0u

/* ── Forced-pause dialog fit/layout (Firestaff session timer) ───────
 * Not driven by ReDMCSB; this surface is the session-timer escalation
 * overlay that pops when the limit hits zero.  The layout shrinks or
 * widens its box and rewrites its text per state->fontScale (1..3) so
 * the title and prompt lines never overflow the 320x200 framebuffer.
 * Source-locked contract documented in
 * firestaff_dm1_v1_forced_pause_font_scale_fit_probe.c. */
typedef struct M11_ForcedPauseDialogLayout {
    int scale;             /* 1..3 (clamped) */
    int boxX;
    int boxY;
    int boxW;
    int boxH;
    int titleX;
    int titleY;
    int line1X;
    int line1Y;
    int line2X;
    int line2Y;
    char title[64];
    char line1[32];
    char line2[32];
} M11_ForcedPauseDialogLayout;

void M11_GameView_GetForcedPauseDialogLayout(
    const M11_GameViewState* state,
    int framebufferWidth,
    int framebufferHeight,
    M11_ForcedPauseDialogLayout* outLayout);

int M11_GameView_ForcedPauseDialogLayoutMaxTextPixelWidth(
    const M11_ForcedPauseDialogLayout* layout);

/* ── Session-timer reminder banner fit/layout ────────────────────
 * Sibling to M11_ForcedPauseDialogLayout.  Same contract: the
 * reminder banner is a Firestaff-specific, non-ReDMCSB overlay
 * surface whose box dimensions, insets, and text wording shrink or
 * widen so they fit the 320x200 framebuffer at every supported
 * fontScale (1..3).  Unlike the forced-pause dialog (which is a
 * centred modal), the reminder banner is a top-strip overlay that
 * must never paint into the source-owned DM1 dungeon viewport at
 * y=33..168; the fit gate pins bannerY+boxH <= the viewport top
 * (33) so the banner stays in its own bottom-padded rectangle
 * (y=4..31 by default) regardless of fontScale.
 *
 * Source-locked contract documented in
 * firestaff_dm1_v1_reminder_banner_font_scale_fit_probe.c. */
typedef struct M11_ReminderBannerLayout {
    int scale;             /* 1..3 (clamped) */
    int boxX;
    int boxY;
    int boxW;
    int boxH;
    int textX;             /* draw origin for m11_draw_text_centered_in_rect */
    int textY;
    int innerX;            /* text-drawing rect.left */
    int innerY;
    int innerW;            /* text-drawing rect width */
    char line[64];         /* wording that m11_format_session_timer_reminder_line computes */
} M11_ReminderBannerLayout;

void M11_GameView_GetReminderBannerLayout(
    const M11_GameViewState* state,
    int framebufferWidth,
    int framebufferHeight,
    M11_ReminderBannerLayout* outLayout);

int M11_GameView_ReminderBannerLayoutMaxTextPixelWidth(
    const M11_ReminderBannerLayout* layout);

/* Plain ESC return-to-menu confirmation fit/layout.  The source-owned
 * unsaved-game guard continues through the DM dialog-choice path; this
 * helper covers only the Firestaff-owned "RETURN TO START MENU?" modal. */
typedef struct M11_ReturnConfirmDialogLayout {
    int scale;             /* 1..3 (clamped) */
    int boxX;
    int boxY;
    int boxW;
    int boxH;
    int promptX;
    int promptY;
    int choiceY;
    int choiceW;
    char prompt[64];
    char choice0[32];
    char choice1[32];
} M11_ReturnConfirmDialogLayout;

void M11_GameView_GetReturnConfirmDialogLayout(
    const M11_GameViewState* state,
    int framebufferWidth,
    int framebufferHeight,
    M11_ReturnConfirmDialogLayout* outLayout);

int M11_GameView_ReturnConfirmDialogLayoutMaxTextPixelWidth(
    const M11_ReturnConfirmDialogLayout* layout);

/* ── Click hit-test (replaces ReDMCSB F0376_COMMAND_IsPointInBox) ────
 * Returns 1 if (px,py) is inside the closed box {left,right,top,bottom}
 * (inclusive), 0 otherwise.  Mirrors the contract of CLIKVIEW.C:290
 * in ReDMCSB so the modern M11 door-button / wall-ornament /
 * object-pile click pipeline stays source-equivalent.
 */
int m11_point_in_source_box(int px, int py, const int box[4]);

/* Probe-only C708 ownership trace. Hashes cover the exact F0679 destination
 * rectangle (x=216..223, y=57..108) after successive V1 viewport passes. */
typedef struct M11_D2R2WriteTrace {
    unsigned int count;
    unsigned int hashes[16];
    int c707_graphic;
    int c708_graphic;
    int c707_flipped;
    int c708_flipped;
    int c708_materialized_graphic;
    int c708_source_width;
    int c708_source_height;
    int c708_transparent_color;
    unsigned int c708_source_index_writes[16];
    unsigned char c708_source_raw_sample[16];
    unsigned int c708_source_non_nibble_writes;
    unsigned int c708_flipped_immediate_expected;
    unsigned int c708_flipped_immediate_matched;
    unsigned int side_blit_count;
    int side_blit_rel_forward[16];
    int side_blit_rel_side[16];
    int side_blit_graphic[16];
    unsigned int side_blit_hashes[16];
    unsigned int checkpoint_c708_matches[16];
} M11_D2R2WriteTrace;

void M11_GameView_ProbeGetD2R2WriteTrace(M11_D2R2WriteTrace* outTrace);

/* Read-only observation from the last actual DM1 F0115 floor-item blit.
 * It remains invalid until the real M11 asset/material path reaches its
 * final destination geometry. */
typedef struct M11_Dm1FloorItemHostPresentationReceipt {
    int valid;
    int floorItemLane;
    unsigned int drawSequence; /* Same-frame F0115 order across sprite lanes. */
    unsigned short sourceThing;
    int sourceMapIndex, sourceMapX, sourceMapY, sourceCell;
    int graphicsId;
    int transparentColor;
    int usesF0791Blit;
    int sourceZone;
    int sourceZoneRow;
    /* PC34 F0115 material decisions used for F0129 derived item bitmaps. */
    int sourceScaleIndex;
    int sourcePaletteIndex;
    int sourceScaleUnits;
    int sourceMirrored;
    int destinationX;
    int destinationY;
    int destinationW;
    int destinationH;
    int assetWidth;
    int assetHeight;
    /* The final F0132/F0791 blit must visibly alter its destination region. */
    unsigned int destinationBeforeFNV1a;
    unsigned int destinationAfterFNV1a;
    int destinationPixelsChanged;
    /* Atari ST and Amiga 2.x in Modern: 1 + the page with the drawn pixels. */
    int modernPage;
} M11_Dm1FloorItemHostPresentationReceipt;

/* Isolated F0108 material from the selected MEDIA009 original graphics. */
int M11_GameView_ProbeDrawDm1Media009FloorOrnament(
    M11_GameViewState* state, unsigned char* framebuffer, int width, int height,
    int globalIndex, int viewFloorIndex, int useFlippedFootprints);

/* Positive F0142 aspect through the native F0115 projectile material route. */
int M11_GameView_ProbeDrawDm1Media009Projectile(
    M11_GameViewState* state, unsigned char* framebuffer, int width, int height,
    int aspectIndex, int relativeCell, int forward, int side);

/* Isolated original MEDIA009 F0115 material parameters, not a world edit. */
int M11_GameView_ProbeDrawDm1Media009Object(
    M11_GameViewState* state, unsigned char* framebuffer, int width, int height,
    int thingType, int subtype, int relativeCell, int pileIndex,
    int forward, int side, int alcove);

void M11_GameView_GetDm1FloorItemHostPresentationReceipt(
    M11_Dm1FloorItemHostPresentationReceipt* outReceipt);

/* Copy the decoded GRAPHICS.DAT source bitmap selected by the latest real
 * F0115 floor-item draw. Caller owns pixels; no asset pointer escapes. The
 * bitmap remains indexed and requires the source palette/scale/blit plan. */
int M11_GameView_CopyDm1FloorItemSourceIndexed(
    M11_GameViewState* state, unsigned char* pixels, unsigned int capacity,
    unsigned int* outWidth, unsigned int* outHeight,
    int* outTransparentColor);

/* Copy the source-selected projected item rectangle: PC34 F0129/F0791 or
 * MEDIA009 G0218/F0132. Pixels equal to the returned key were skipped.
 * The matching presentation receipt owns its 320x200 destination coordinates.
 * This does not claim that later viewport layers preserve these pixels. */
int M11_GameView_CopyDm1FloorItemProjectedIndexed(
    M11_GameViewState* state, unsigned char* pixels, unsigned int capacity,
    unsigned int* outWidth, unsigned int* outHeight,
    int* outTransparentColor);

/* Copy the last source-owned F0115 floor-item rectangle with the active
 * VIDEODRV viewport palette. Caller owns RGBA pixels; no Modern admission. */
int M11_GameView_CopyDm1FloorItemProjectedRgba(
    M11_GameViewState* state, unsigned char* rgba, unsigned int capacity,
    unsigned int* outWidth, unsigned int* outHeight);

/* Frame-local PC34 F0115 draws in source order. The copied bitmap is
 * projected RGBA before later compositor passes; the caller owns it. */
unsigned int M11_GameView_GetDm1FloorItemDrawCount(void);

/* Without the empty columns that Atari ST and Amiga 2.x store beside it. */
int M11_GameView_GetDm1ObjectPictureSize(const M11_GameViewState *state,
    unsigned graphic,unsigned short *width,unsigned short *height);

/* Test-gated same-frame PC34 F0098/F0128 ownership at authenticated poses.
 * Values are 0 source object, 1 wall, 2 floor, 3 ceiling. */
int M11_GameView_CopyDm1ModernStaticOwnership(
    const M11_GameViewState *state, uint8_t *pixels, size_t capacity);
/* Replace the wall portion of a packed 224x136 working luminance
 * page with the current G93..107 material levels. */
int M11_GameView_ApplyDm1ModernWallLight(
    const M11_GameViewState *state,uint8_t *luma,const uint8_t *owner,
    size_t capacity,const uint8_t palette[256][3]);
/* Number of F0115 creature draws preceding each final opaque
 * G93..G107 wall write. Zero also denotes no later wall. */
int M11_GameView_CopyDm1ModernWallCreatureOrder(
    const M11_GameViewState *state,uint8_t *order,size_t capacity);
/* Same-frame PC34 G78/G79 underlay and F0108 marks, packed 224x136.
 * Indices include the dungeon palette bank. */
int M11_GameView_CopyDm1ModernPlanes(
    const M11_GameViewState *state,uint8_t *indices,uint8_t *marks,size_t capacity);
/* For a current native D1–D3 side sensor draw, copy the banked indices of
 * final opaque F0108 writes. Zero denotes another writer. This mask
 * restricts mesh coverage without changing static surface ownership. */
int M11_GameView_CopyDm1ModernProgressiveFloorOrnaments(
    const M11_GameViewState *state,int forward,int side,uint8_t *pixels,size_t capacity);
/* Final opaque F0111 panel writes in the current source viewport. */
int M11_GameView_CopyDm1ModernProgressiveDoorOwners(
    const M11_GameViewState *state,uint8_t *pixels,size_t capacity);
/* Return the raw square for a same-frame D1C G248 panel, or zero. */
int M11_GameView_GetDm1ModernFrontGrate(
    const M11_GameViewState *state,int *x,int *y);
/* F0113 opaque writes over verified room surfaces. Each of the 224x136
 * entries packs (owner << 4) | original colour, or zero with no underlay.
 * The high two bits record the covered F0115 writer, 1 through 3.
 * A zero writer denotes a field directly over the room. */
enum { M11_DM1_FIELD_CREATURE_UNDERLAY = 0xc0 };
int M11_GameView_CopyDm1ModernFieldBackground(
    const M11_GameViewState *state,uint8_t *pixels,size_t capacity);
/* Open D1C final writers. High nibble 1 denotes F0104/F0105 G091/G087,
 * 2 denotes F0110 G315. Low nibble is the native color. Zero excludes
 * transparent holes and later unrelated draws. */
int M11_GameView_CopyDm1ModernProgressiveOpenDoorFrame(
    const M11_GameViewState *state,uint8_t *pixels,size_t capacity);
/* Nonzero for floor items, thrown items and F0113 field sparks. Their
 * colors identify them or give off light, so no torch tone applies. */
int M11_GameView_CopyDm1ModernNativeColors(
    const M11_GameViewState *state,uint8_t *pixels,size_t capacity);
/* Spells in flight and explosions of the last frame. Owners holds the number
 * of the effect at each view pixel, from 1, or 0. Colors holds its color. */
typedef struct {
    int count;
    uint8_t kinds[DM1_MODERN_EFFECT_MAX+1]; /* Dm1ModernEffectKind. */
    uint8_t draws[DM1_MODERN_EFFECT_MAX+1]; /* Projectile draw of a thing. */
    uint8_t owners[224*136],colors[224*136];
    uint8_t behind[224*136]; /* The effect behind the bitmap of a creature. */
    Dm1ModernCage cages[DM1_MODERN_EFFECT_MAX+1];
} M11_Dm1ModernEffects;
/* Take the effects out of a 320 x 200 frame and out of the records of the
 * view, so the scene behind them can be drawn. Clean gets the frame without
 * them. Thrown things come along if things is set. Returns their number. After a result above 0, call Return with the
 * same effects before the next frame. */
int M11_GameView_LiftDm1ModernEffects(const M11_GameViewState *state,
    const uint8_t *frame,uint8_t *clean,int things,M11_Dm1ModernEffects *out);
void M11_GameView_ReturnDm1ModernEffects(const M11_Dm1ModernEffects *effects);
/* Draw the fitting or text of a wall face into a 224 x 136 page, at its place
 * on the wall ahead. Face -1, 0 or 1 is seen while looking left, ahead or
 * right. A pixel holds its color, with bit 7 for text, or 255. Returns a
 * number that identifies the drawing, or 0. Page may be NULL. The low 12 bits
 * hold the global ornament index plus 1, unless the number is a text or a
 * flight of stairs, where bit 0 is set for stairs up. */
#define DM1_MODERN_FACE_TEXT 0x40000000u
#define DM1_MODERN_FACE_STAIRS 0x80000000u
unsigned M11_GameView_DrawDm1ModernWallFace(const M11_GameViewState *state,
    int forward,int side,int face,uint8_t *page);
/* Draw only the things in the alcove of a wall face, for a niche with depth.
 * Returns 0, and an empty page, if there are none. */
unsigned M11_GameView_DrawDm1ModernAlcoveItems(const M11_GameViewState *state,
    int forward,int side,int face,uint8_t *page);
/* Draw the floor ornament of a square into a page, as it lies on the square
 * straight ahead. The numbers and the result are as above. */
unsigned M11_GameView_DrawDm1ModernFloorMark(const M11_GameViewState *state,
    int forward,int side,uint8_t *page);
/* Draw the panel of a door with its ornament or its hole as 88 rows of 96
 * pixels at the top left of a page. SeeThrough tells of a grate or a hole. */
unsigned M11_GameView_DrawDm1ModernDoorPanel(const M11_GameViewState *state,
    int forward,int side,uint8_t *page,int *seeThrough);
/* Add the button of a door to the same page, right of its panel. Returns 1
 * if the door has one. The rest of the page stays. */
int M11_GameView_DrawDm1ModernDoorButton(const M11_GameViewState *state,
    int forward,int side,uint8_t *page);
/* The camera of the wide side views. It stands back squares behind the
 * party. Center is its middle column and left the first column of a page. */
typedef struct { float back,focal,center,horizon,left; } M11_Dm1ModernSideView;
/* A thing in the air, with the graphic, flips and size that F0115 gives it at
 * D1. Lane is the side of the view it is on, and course its direction seen
 * from the party. Returns zero for spells and empty slots. */
typedef struct {
    unsigned short thing;
    int mapX,mapY,cell,course,graphic,width,height,flips,scaleUnits,object;
} M11_Dm1ModernThrown;
int M11_GameView_CopyDm1ModernThrown(const M11_GameViewState *state,int slot,
    M11_Dm1ModernThrown *out);
/* Spells, explosions and thrown things in a 224 x 136 page beside the view.
 * Depth holds the distance of the wall in each column. Things holds the
 * distance of the creature or item at each pixel, or 0. It may be NULL.
 * Modelled marks the projectile slots that have a 3D model and may be NULL.
 * Returns their number. */
int M11_GameView_CopyDm1ModernSideEffects(const M11_GameViewState *state,
    const M11_Dm1ModernSideView *side,const float *depth,const float *things,
    const uint8_t *modelled,M11_Dm1ModernEffects *out);
/* Final lintel and jamb writers of the door ahead in any door state. Zero
 * where the panel, an item or a creature covers them. */
int M11_GameView_CopyDm1ModernProgressiveDoorSurround(
    const M11_GameViewState *state,uint8_t *pixels,size_t capacity);
/* PC34 graphic number of each visible stair, pit or door frame pixel in the
 * 224x136 viewport, or zero. A door button rectangle reads 255. */
/* Final F0107 text and F0108 floor mark pixels of the current view, coded
 * for dm1_modern_marks.h. Indexed points at the first viewport pixel.
 * Returns zero when there are none. */
int M11_GameView_CopyDm1ModernMarks(const M11_GameViewState *state,
    const unsigned char *indexed,int stride,uint8_t *page,size_t capacity);
/* Sets the pixels of the scribble that F0107 shows for a text that is not on
 * the wall ahead. Returns zero when there are none. */
int M11_GameView_CopyDm1ModernFarText(
    const M11_GameViewState *state,uint8_t *pixels,size_t capacity);
/* Sets the pixels of fittings that Modern draws from their whole front
 * graphic instead. Returns zero when there are none. */
int M11_GameView_CopyDm1ModernSideFittings(
    const M11_GameViewState *state,uint8_t *mask,size_t capacity);

int M11_GameView_CopyDm1ModernProgressiveFixtures(
    const M11_GameViewState *state,uint8_t *pixels,size_t capacity);
/* The same frame tags for a quarter-closed G248 grate over an
 * authenticated D1C Mummy. The panel retains its own F0111 writers. */
int M11_GameView_CopyDm1ModernProgressiveOccupiedGrateFrame(
    const M11_GameViewState *state,uint8_t *pixels,size_t capacity);
/* Current intact F0038 inventory draw in PC34 source box order.
 * Status hands occupy 0..7, inventory slots 8..37 and chest contents 38..45. */
int M11_GameView_Dm1ModernSlotBoxIcon(const M11_GameViewState *state,
    const uint8_t *indexed,int box,int *x,int *y,unsigned *type,unsigned *subtype);
/* Restore the intact native object cursor's underlay and report its icon box. */
int M11_GameView_Dm1ModernLeaderCursorFrame(const M11_GameViewState *state,
    const uint8_t *indexed,uint8_t *restored,int *left,int *top,int *width,int *height,
    unsigned *type,unsigned *subtype);
/* The 16x16 icon of that cursor, with color 12 for empty pixels. */
const uint8_t *M11_GameView_Dm1ModernLeaderCursorIcon(const M11_GameViewState *state);
/* The numbers of those icons, the second for the box of the last successful
 * M11_GameView_Dm1ModernSlotBoxIcon call. */
int M11_GameView_Dm1ModernLeaderCursorObject(const M11_GameViewState *state);
int M11_GameView_Dm1ModernSlotBoxObject(int box);
/* The opening of CSB's entrance doors on the page last drawn: the corridor of
 * ENTRANCE.C F0797 from column left up to right. Its 224 x 136 view starts at
 * row view_y, and the doorway ends at row bottom. Closed doors leave no
 * columns. The palette is that of the dungeon in full light. Fails on every
 * other page. */
typedef struct M11_CsbEntranceGap { int left, right, view_y, bottom; } M11_CsbEntranceGap;
int M11_GameView_CsbEntranceGap(const M11_GameViewState *state,
                                M11_CsbEntranceGap *gap, uint8_t palette[16][3]);
/* Lift the cursor off a CSB Modern page: the carried object, or the Atari ST
 * arrow or hand. Reports its 18x18 icon, with M11_CSB_CURSOR_CLEAR for empty
 * pixels, and its corner. Fails without a cursor or when an overlay hid it. */
int M11_GameView_CsbModernCursor(const M11_GameViewState *state,
    const uint8_t indexed[320*200],uint8_t restored[320*200],uint8_t icon[18*18],
    int *left,int *top);
/* Current PC34 champion inventory slot with an intact 16x16 icon in the
 * supplied 320x200 indexed frame. Coordinates are absolute source pixels. */
int M11_GameView_Dm1ModernInventoryIcon(const M11_GameViewState *state,
    const uint8_t *indexed,int slot,int *x,int *y,unsigned *type,unsigned *subtype);
/* Final G523 opaque writes of a single PC34 throw over static surfaces.
 * The high nibble is the original surface owner, the low nibble its
 * pre-blit PC34 palette index. A later wall clears the entry. */
int M11_GameView_CopyDm1ModernProgressiveProjectileOwners(
    const M11_GameViewState *state,uint8_t *pixels,size_t capacity);
/* One-based F0115 item draw ordinal at each final opaque write. */
int M11_GameView_CopyDm1ModernProgressiveItemOwners(
    const M11_GameViewState *state,uint8_t *pixels,size_t capacity);
/* Single-item writer page with the final banked G076 index in place
 * of G498 samples overwritten by the D2C teleporter. */
int M11_GameView_CopyDm1ModernItemFieldOwners(
    const M11_GameViewState *state,uint8_t *pixels,size_t capacity);
/* One-based source creature draw ordinal at each final opaque write.
 * Other writers clear the entry. Requires the same current source frame. */
int M11_GameView_CopyDm1ModernProgressiveCreatureOwners(
    const M11_GameViewState *state,uint8_t *pixels,size_t capacity);
/* When every floor draw is admitted and no creature is present, restore
 * the original static pixels under the stack on packed 224x136 copies. */
int M11_GameView_RestoreDm1ModernItemBackground(
    const M11_GameViewState *state,uint64_t admittedItems,
    uint8_t *owners,uint8_t *indices,size_t capacity);
/* Restore captured surfaces under admitted creature writers and under
 * an admitted item's own surviving single writes. A covered item must
 * also be admitted. Both arrays are packed 224x136 working copies. */
int M11_GameView_RestoreDm1ModernCreatureBackground(
    const M11_GameViewState *state,uint64_t admitted,uint64_t admittedItems,
    uint8_t *owners,uint8_t *indices,size_t capacity);
/* Presentation-only partial fallback. Copies the frame-bound raw static
 * writer page without authorizing full scene admission. Zero pixels must be
 * retained from the final source framebuffer, including unsupported draws. */
int M11_GameView_CopyDm1ModernProgressiveOwnership(
    const M11_GameViewState *state, uint8_t *pixels, size_t capacity);
/* Visible PC34 F0107/F0791 ornament pixels, in native viewport coordinates.
 * Transparent pixels have zero alpha. Requires general static capture. */
int M11_GameView_CopyDm1ModernWallOrnamentsRgba(
    const M11_GameViewState *state, uint8_t *rgba, size_t capacity,
    unsigned int *outOpaqueCount);
/* Shared post-tonemap pass. Owner is 224x136. Material and RGBA are
 * contiguous at the supplied integer scale, after full mask validation. */
void M11_GameView_ResolveDm1ModernWallFittingEdges(
    const M11_GameViewState *state, const uint8_t *owner,
    const uint16_t *material, uint8_t *rgba, int scale);
/* Returns true only for a current source page with visible wall fitting relief. */
/* Whether Modern can rebuild the dungeon view of the running DM1 edition. */
int M11_GameView_Dm1ModernEdition(const M11_GameViewState *state);
/* 1 on the pixels of the wall fittings that Modern replaces with models. */
int M11_GameView_CopyDm1ModernFittings(
    const M11_GameViewState *state, uint8_t *mask, size_t capacity);
/* 1 on the pixels of the amalgam that holds the Power Gem, G371 to G376,
 * and 2 on the slime outlet and the slime, G283, G284, G325 and G326. */
int M11_GameView_CopyDm1ModernAmalgam(
    const M11_GameViewState *state, uint8_t *mask, size_t capacity);
int M11_GameView_CopyDm1ModernWallBevel(
    const M11_GameViewState *state, uint8_t *bevel, size_t capacity);
int M11_GameView_CopyDm1FloorItemDrawProjectedRgba(
    M11_GameViewState* state, unsigned int ordinal,
    M11_Dm1FloorItemHostPresentationReceipt* outReceipt,
    unsigned char* rgba, unsigned int capacity,
    unsigned int* outWidth, unsigned int* outHeight);

/* Indexed same-value counts for the last MEDIA009 F0132 floor-item rectangle.
 * The final count compares VIDEODRV's banked 0x10|source-index values.
 * Matching values alone do not prove last-writer ownership. */
typedef struct M11_Dm1Media009ItemTransportReceipt {
    int valid;
    int graphicsId;
    unsigned short sourceThing;
    int sourceMapIndex, sourceMapX, sourceMapY, sourceCell;
    int destinationX, destinationY, width, height;
    unsigned int opaqueCount;
    unsigned int afterF0132SameCount;
    unsigned int afterF0128SameCount;
    unsigned int afterComposeSameCount;
    int afterF0128Valid;
    int afterComposeValid;
} M11_Dm1Media009ItemTransportReceipt;
void M11_GameView_GetDm1Media009ItemTransportReceipt(
    const M11_GameViewState* state,
    M11_Dm1Media009ItemTransportReceipt* outReceipt);

/* Copy the last source-owned MEDIA009 floor-item rectangle as RGBA after
 * VIDEODRV's 0x10 viewport bank and the active original RGB palette.
 * Caller owns the pixels; this is presentation art, not a Modern permit. */
int M11_GameView_CopyDm1Media009ItemProjectedRgba(
    M11_GameViewState* state, unsigned char* rgba, unsigned int capacity,
    unsigned int* outWidth, unsigned int* outHeight);

/* F0115's F0121/F0124 alcove invocation is a separate wall lane.  It uses
 * the same original C10/F0791 object material but must never impersonate a
 * floor-object capture. */
void M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(
    M11_Dm1FloorItemHostPresentationReceipt* outReceipt);

/* Final M11 capture consumption for a real, non-HoC F0115 floor item.
 * The receipt is frame-local and stays invalid when the current source item
 * cannot reach its GRAPHICS.DAT material blit. */
typedef struct M11_Dm1F0115FloorItemRuntimeCaptureReceipt {
    int valid;
    unsigned int runtimeTick;
    unsigned int sourceTick;
    unsigned int serial;
    unsigned int materialFNV1a;
    M11_Dm1FloorItemHostPresentationReceipt presentation;
} M11_Dm1F0115FloorItemRuntimeCaptureReceipt;

void M11_GameView_GetDm1F0115FloorItemRuntimeCaptureReceipt(
    M11_Dm1F0115FloorItemRuntimeCaptureReceipt* outReceipt);

/* Final M11 capture consumption for F0115's separate, deferred C15 pass.
 * The receipt aggregates only current-frame F0114/M636 GRAPHICS.DAT blits
 * outside HoC; a missing source surface leaves it clear. */
typedef struct M11_Dm1F0115C15RuntimeCaptureReceipt {
    int valid;
    unsigned int runtimeTick;
    unsigned int sourceTick;
    unsigned int serial;
    unsigned int materialFNV1a;
    int requestedMaterialCount;
    int completedMaterialCount;
} M11_Dm1F0115C15RuntimeCaptureReceipt;

void M11_GameView_GetDm1F0115C15RuntimeCaptureReceipt(
    M11_Dm1F0115C15RuntimeCaptureReceipt* outReceipt);

/* Final M11 capture consumption for F0115's C2900 live-projectile lane.
 * It accepts only current-frame M613 or F0142/G0209/M612 GRAPHICS.DAT blits
 * outside HoC; missing or stale material leaves the receipt clear. */
typedef struct M11_Dm1F0115C2900RuntimeCaptureReceipt {
    int valid;
    unsigned int runtimeTick;
    unsigned int sourceTick;
    unsigned int serial;
    unsigned int materialFNV1a;
    int requestedMaterialCount;
    int completedMaterialCount;
} M11_Dm1F0115C2900RuntimeCaptureReceipt;

void M11_GameView_GetDm1F0115C2900RuntimeCaptureReceipt(
    M11_Dm1F0115C2900RuntimeCaptureReceipt* outReceipt);

/* Probe the exact receipt predicate consumed by the HoC capture facts.
 * itemPresent must come from the current F0115 floor-item pass. */
int M11_GameView_ProbeDm1HoCFloorItemCaptureObserved(int itemPresent);

/* Read-only view of the production F0115 viewport cell.  HoC probes use
 * this to verify that compact square lists and mirror filtering do not
 * surface candidate payloads as ordinary floor items. */
int M11_GameView_ProbeViewportFloorItemCounts(
    const M11_GameViewState* state,
    int relativeForward,
    int relativeSide,
    int* outMapX,
    int* outMapY,
    int* outElementType,
    int* outFloorItems,
    int* outSummaryItems);

/* F31J F0644 ASCII path, also used by the live object description. */
int M11_GameView_ProbeDrawCsbFmtownsJapaneseAsciiText(
    const M11_FontState *font, unsigned char *fb, int width, int height,
    int x, int source_y, const char *text, unsigned char foreground,
    unsigned char background);

/* Test probes for the actual F0115 item and projectile blitters. They do not
 * synthesize a receipt; callers must provide an M11 asset-loader cache slot. */
int M11_GameView_ProbeDrawDm1FloorItemHostReceipt(
    M11_GameViewState* state,
    unsigned char* framebuffer,
    int framebufferWidth,
    int framebufferHeight,
    int thingType,
    int subtype);

int M11_GameView_ProbeDrawDm1FmtownsF0115D0cItem(
    M11_AssetLoader *loader,
    unsigned char *framebuffer,
    int framebufferWidth,
    int framebufferHeight,
    unsigned int objectInfoIndex,
    int relativeCell,
    unsigned int objectShiftIndex,
    DM1_V1_FmtownsF0115D0cItemPlan *outPlan);
int M11_GameView_ProbeDrawDm1FmtownsF0115D3cAppleItem(
    M11_AssetLoader *loader,
    unsigned char *framebuffer,
    int framebufferWidth,
    int framebufferHeight,
    int relativeCell,
    unsigned int objectShiftIndex,
    DM1_V1_FmtownsF0115D0cItemPlan *outPlan);
int M11_GameView_ProbeDrawDm1FmtownsF0115D3cItem(
    M11_AssetLoader *loader,
    unsigned char *framebuffer,
    int framebufferWidth,
    int framebufferHeight,
    unsigned int objectInfoIndex,
    int relativeCell,
    unsigned int objectShiftIndex,
    DM1_V1_FmtownsF0115D0cItemPlan *outPlan);
int M11_GameView_ProbeDrawDm1FmtownsF0115CenterItem(
    M11_AssetLoader *loader,
    unsigned char *framebuffer,
    int framebufferWidth,
    int framebufferHeight,
    unsigned int objectInfoIndex,
    int relativeForward,
    int relativeCell,
    unsigned int objectShiftIndex,
    DM1_V1_FmtownsF0115D0cItemPlan *outPlan);
int M11_GameView_ProbeDrawDm1AlcoveItemForFloorItemReceipt(
    M11_GameViewState* state,
    unsigned char* framebuffer,
    int framebufferWidth,
    int framebufferHeight);
int M11_GameView_ProbeDrawDm1ProjectileForFloorItemReceipt(
    M11_GameViewState* state,
    unsigned char* framebuffer,
    int framebufferWidth,
    int framebufferHeight);

/* Read-only evidence from a completed DM1 F0115 creature material blit.
 * It records the original GRAPHICS.DAT bitmap and the G0221/G0222 palette
 * selected by the DM1 route; it is invalid until that host blit succeeds. */
typedef struct M11_Dm1CreatureHostPresentationReceipt {
    int valid;
    int creatureLane;
    unsigned int drawSequence;
    int creatureType;
    unsigned short groupThing; /* Source F0115 C04 owner; zero for probe draws. */
    int sourceMapIndex;
    int sourceMapX;
    int sourceMapY;
    int depthIndex;
    int graphicsId;
    int transparentColor;
    int mirrored;
    int destinationX;
    int destinationY;
    int destinationW;
    int destinationH;
    int assetWidth;
    int assetHeight;
    unsigned int paletteChecksum;
    int creatureOrdinal; /* F0115 draw-plan duplicate index within group. */
} M11_Dm1CreatureHostPresentationReceipt;

#define M11_DM1_CREATURE_DRAW_MAX 64u
#define M11_DM1_CREATURE_PROJECTED_MAX_W 224u
#define M11_DM1_CREATURE_PROJECTED_MAX_H 136u

/* F0115 source draw order for the most recent PC34 viewport. On overflow,
 * callers must reject the whole list; no partial scene is authoritative. */
unsigned int M11_GameView_GetDm1CreatureDrawCount(void);
int M11_GameView_GetDm1CreatureDrawOverflow(void);
/* The number of effects that F0115 drew before this creature. */
int M11_GameView_GetDm1CreatureEffectsBehind(unsigned int ordinal);
int M11_GameView_CopyDm1CreatureDrawProjectedRgba(
    M11_GameViewState* state, unsigned int ordinal,
    M11_Dm1CreatureHostPresentationReceipt* outReceipt,
    unsigned char* rgba, unsigned int capacity,
    unsigned int* outWidth, unsigned int* outHeight);

/* Opt-in diagnostic final-index comparison for one F0115 cutout. Enable the
 * viewport snapshot with FIRESTAFF_DM1_CREATURE_FINAL_INDEX_DIAGNOSTIC=1.
 * Values are:
 * 0 transparent, 1 same final index (candidate visibility), 2 changed final
 * index, 3 covered by a later opaque creature draw. A same index does not
 * prove ownership: another source pass may write that same palette value.
 * Renderers must not use this as an ownership mask. */
int M11_GameView_CopyDm1CreatureDrawFinalIndexStatus(
    const M11_GameViewState* state, unsigned int ordinal,
    unsigned char* status, unsigned int capacity,
    unsigned int* outWidth, unsigned int* outHeight);
/* Diagnostic final F0115 creature (2) or later F0104 wall (1) writer. */
int M11_GameView_CopyDm1CreatureWallWriters(
    const M11_GameViewState* state, unsigned char* writers,
    unsigned int capacity);

void M11_GameView_GetDm1CreatureHostPresentationReceipt(
    M11_Dm1CreatureHostPresentationReceipt* outReceipt);
/* Copy the last completed F0115 creature blit's projected pixels. The alpha
 * channel marks the source transparent index; later scene overdraw is not
 * included. Capacity is in bytes. */
typedef struct M11_Dm1CreatureOverdrawStage {
    int phase;
    int square;
    unsigned int changedOpaquePixels;
} M11_Dm1CreatureOverdrawStage;

unsigned int M11_GameView_CopyDm1CreatureOverdrawStages(
    M11_GameViewState* state, M11_Dm1CreatureOverdrawStage* stages,
    unsigned int capacity);

/* Diagnostic snapshot of the last F0115 creature rectangle immediately
 * after its indexed blit, before later scene draws can replace pixels. */
int M11_GameView_CopyDm1CreaturePostBlitIndexed(
    M11_GameViewState* state, unsigned char* indexed, unsigned int capacity,
    unsigned int* outWidth, unsigned int* outHeight);

int M11_GameView_CopyDm1CreatureProjectedRgba(
    M11_GameViewState* state, unsigned char* rgba, unsigned int capacity,
    unsigned int* outWidth, unsigned int* outHeight);

/* Test-only entry to the production F0115 creature material route.  The
 * caller must provide a real initialized GRAPHICS.DAT asset loader. */
int M11_GameView_ProbeDrawDm1CreatureHostReceipt(
    M11_GameViewState* state,
    unsigned char* framebuffer,
    int framebufferWidth,
    int framebufferHeight);

/* Read one real C04 group candidate through the same F0115 receipt that the
 * M11 creature tick consumes.  This is a read-only corpus probe: it does not
 * construct a dungeon candidate or mutate the runtime. */
int M11_GameView_ProbeDm1F0115CreatureTickCandidate(
    const M11_GameViewState* state,
    int mapIndex,
    int mapX,
    int mapY,
    DM1_F0115WorldGroupCandidatePc34* outCandidate);

/* Read-only evidence from a completed DM1 F0115 C2900 projectile blit.
 * `objectMaterial` distinguishes the F0142 -> G0209 thrown-object branch
 * from the native M613 projectile bitmap branch. */
typedef struct M11_Dm1ProjectileHostPresentationReceipt {
    int valid;
    int projectileLane;
    unsigned int drawSequence;
    int objectMaterial;
    int sourceMapIndex;
    int sourceMapX;
    int sourceMapY;
    int sourceProjectileSlot; /* Original F0115 C14 pool slot. */
    int graphicsId;
    int objectAspectIndex;
    int transparentColor;
    int flipFlags;
    int sourceZoneRow;
    int destinationX;
    int destinationY;
    int destinationW;
    int destinationH;
    int assetWidth;
    int assetHeight;
    int projectileAspectIndex;
    int kineticEnergy;
    int scaleUnits;
} M11_Dm1ProjectileHostPresentationReceipt;

#define M11_DM1_PROJECTILE_DRAW_MAX 64u
#define M11_DM1_PROJECTILE_PROJECTED_MAX_W 224u
#define M11_DM1_PROJECTILE_PROJECTED_MAX_H 136u

/* Most recent PC34 F0115 C2900 viewport draw order. Overflow or an
 * incomplete source material makes every per-draw copy unavailable. */
unsigned int M11_GameView_GetDm1ProjectileDrawCount(void);
int M11_GameView_GetDm1ProjectileDrawOverflow(void);
int M11_GameView_CopyDm1ProjectileDrawProjectedRgba(
    M11_GameViewState* state, unsigned int ordinal,
    M11_Dm1ProjectileHostPresentationReceipt* outReceipt,
    unsigned char* rgba, unsigned int capacity,
    unsigned int* outWidth, unsigned int* outHeight);

void M11_GameView_GetDm1ProjectileHostPresentationReceipt(
    M11_Dm1ProjectileHostPresentationReceipt* outReceipt);
int M11_GameView_CopyDm1ProjectileProjectedRgba(
    M11_GameViewState* state, unsigned char* rgba, unsigned int capacity,
    unsigned int* outWidth, unsigned int* outHeight);

/* Test-only entry to the production F0115 thrown-object projectile route.
 * The caller must provide a real initialized GRAPHICS.DAT asset loader. */
int M11_GameView_ProbeDrawDm1ThrownObjectProjectileHostReceipt(
    M11_GameViewState* state,
    unsigned char* framebuffer,
    int framebufferWidth,
    int framebufferHeight);

typedef struct M11_Dm1DoorHostPresentationReceipt {
    int valid;
    int depthIndex;
    int doorState;
    int panelVisible;
    int frameCount;
    int blitCount;
    int graphicsId[DM1_CENTER_DOOR_HOST_MATERIAL_MAX_BLITS];
    int destinationX[DM1_CENTER_DOOR_HOST_MATERIAL_MAX_BLITS];
    int destinationY[DM1_CENTER_DOOR_HOST_MATERIAL_MAX_BLITS];
    int width[DM1_CENTER_DOOR_HOST_MATERIAL_MAX_BLITS];
    int height[DM1_CENTER_DOOR_HOST_MATERIAL_MAX_BLITS];
} M11_Dm1DoorHostPresentationReceipt;

void M11_GameView_GetDm1DoorHostPresentationReceipt(
    M11_Dm1DoorHostPresentationReceipt* outReceipt);

/* Test-only entry to the production F0111 center-door material route.
 * It consumes a DM1 receipt and requires real GRAPHICS.DAT assets. */
int M11_GameView_ProbeDrawDm1CenterDoorHostReceipt(
    M11_GameViewState* state,
    unsigned char* framebuffer,
    int framebufferWidth,
    int framebufferHeight);

typedef struct M11_Dm1WallOrnamentHostPresentationReceipt {
    int valid;
    int globalOrnamentIndex;
    int viewWallIndex;
    int graphicIndex;
    int destinationX;
    int destinationY;
    int width;
    int height;
    int transparentColor;
    int flipHorizontal;
    int paletteMapValid;
    unsigned char paletteMap[16];
    int sourceScaleX32;
    int sourceScaleY32;
    int sampledSourceX;
    int sampledSourceY;
    unsigned int sourcePixelFNV1a;
    unsigned int destinationBeforeFNV1a;
    unsigned int destinationAfterFNV1a;
    unsigned int destinationChangedPixelCount;
} M11_Dm1WallOrnamentHostPresentationReceipt;

void M11_GameView_GetDm1WallOrnamentHostPresentationReceipt(
    M11_Dm1WallOrnamentHostPresentationReceipt* outReceipt);

/* ReDMCSB DUNVIEW.C F0107:3913-3928 consumes a C127 champion mirror as
 * one C346 backing plus one C026 atlas-cell operation. Published only after
 * both source-backed M11 blits succeed in the current frame. */
typedef struct M11_Dm1HoCMirrorHostPresentationReceipt {
    int valid;
    int renderIndex;
    int backingGraphicIndex;
    int backingSourceWidth;
    int backingSourceHeight;
    int backingDestinationX;
    int backingDestinationY;
    int backingWidth;
    int backingHeight;
    int backingTransparentColor;
    int backingPaletteMapValid;
    unsigned char backingPaletteMap[16];
    int portraitGraphicIndex;
    int portraitSourceX;
    int portraitSourceY;
    int portraitDestinationX;
    int portraitDestinationY;
    int portraitWidth;
    int portraitHeight;
    int portraitTransparentColor;
} M11_Dm1HoCMirrorHostPresentationReceipt;

void M11_GameView_GetDm1HoCMirrorHostPresentationReceipt(
    M11_Dm1HoCMirrorHostPresentationReceipt* outReceipt);

#define M11_DM1_HOC_MIRROR_VIEWPORT_MATERIAL_MAX 16

/* Frame-local F0107/F0115 consumption of live C127 wall facts. D1C records
 * the admitted C346/C026 pair; D1L/D1R records C346 only; D2+ records the
 * source-required no-draw rather than an invented distant mirror. */
typedef struct M11_Dm1HoCMirrorViewportMaterialReceipt {
    int valid;
    int renderIndex;
    int relativeForward;
    int relativeSide;
    int viewWallIndex;
    int globalOrnamentIndex;
    int materialized;
    int backingGraphicIndex;
    int portraitGraphicIndex;
    int suppressChampionPortrait;
    int suppressHostFallbackVisuals;
} M11_Dm1HoCMirrorViewportMaterialReceipt;

typedef struct M11_Dm1HoCMirrorViewportMaterialFrameReceipt {
    int count;
    M11_Dm1HoCMirrorViewportMaterialReceipt
        entries[M11_DM1_HOC_MIRROR_VIEWPORT_MATERIAL_MAX];
} M11_Dm1HoCMirrorViewportMaterialFrameReceipt;

void M11_GameView_GetDm1HoCMirrorViewportMaterialFrameReceipt(
    M11_Dm1HoCMirrorViewportMaterialFrameReceipt* outReceipt);

typedef struct M11_Dm1UnreadableInscriptionHostPresentationReceipt {
    int valid;
    int textStringIndex;
    int viewWallIndex;
    int relativeForward;
    int relativeSide;
    int lineCount;
    int boxHeight;
    int graphicIndex;
    int destinationX;
    int destinationY;
    int width;
    int height;
    int transparentColor;
    int paletteMapValid;
    unsigned char paletteMap[16];
    int textDataWordOffset;
    int textDataWordCount;
    unsigned int textDataFNV1a;
    unsigned int glyphBytesFNV1a;
} M11_Dm1UnreadableInscriptionHostPresentationReceipt;

void M11_GameView_GetDm1UnreadableInscriptionHostPresentationReceipt(
    M11_Dm1UnreadableInscriptionHostPresentationReceipt* outReceipt);

/* F0107 inscription draws from the latest source viewport frame. This
 * records actual draw calls in source order, not nearby TextString things. */
#define M11_DM1_VIEWPORT_INSCRIPTION_DRAW_MAX 19
#define M11_DM1_VIEWPORT_INSCRIPTION_PIXEL_SIDE 64
typedef struct M11_Dm1ViewportInscriptionDrawReceipt {
    int mapX;
    int mapY;
    int textStringIndex;
    int viewWallIndex;
    int materialAvailable;
} M11_Dm1ViewportInscriptionDrawReceipt;

/* F0791's post-depth-map indexed samples and C10 alpha mask. The source
 * framebuffer palette is applied later; this buffer owns its pixels. */
typedef struct M11_Dm1ViewportInscriptionIndexedMaterial {
    int valid;
    int graphicIndex;
    int destinationX;
    int destinationY;
    int width;
    int height;
    int transparentColor;
    int paletteMapValid;
    unsigned char paletteMap[16];
    unsigned char indexed[M11_DM1_VIEWPORT_INSCRIPTION_PIXEL_SIDE *
                          M11_DM1_VIEWPORT_INSCRIPTION_PIXEL_SIDE];
    unsigned char alpha[M11_DM1_VIEWPORT_INSCRIPTION_PIXEL_SIDE *
                        M11_DM1_VIEWPORT_INSCRIPTION_PIXEL_SIDE];
} M11_Dm1ViewportInscriptionIndexedMaterial;

typedef struct M11_Dm1ViewportInscriptionDrawFrameReceipt {
    int valid;
    int mapIndex;
    int partyX;
    int partyY;
    int direction;
    int count;
    int overflow;
    M11_Dm1ViewportInscriptionDrawReceipt
        entries[M11_DM1_VIEWPORT_INSCRIPTION_DRAW_MAX];
} M11_Dm1ViewportInscriptionDrawFrameReceipt;

void M11_GameView_GetDm1ViewportInscriptionDrawFrameReceipt(
    M11_Dm1ViewportInscriptionDrawFrameReceipt* outReceipt);
int M11_GameView_CopyDm1ViewportInscriptionIndexedMaterial(
    int drawIndex, M11_Dm1ViewportInscriptionIndexedMaterial* outMaterial);

/* F0172-selected sensor ornament F0107 blits in the latest F0128 source
 * frame. changedPixelCount is populated by the source debug capture or
 * the optional final comparison probe; otherwise it is zero. It measures
 * this blit before later source overpaint;
 * it does not prove a pixel survives in the final viewport. Absence is
 * meaningful only with a matching tuple, no overflow, and a fully
 * dispatched source plan. No Modern guard consumes this receipt. */
#define M11_DM1_WALL_SENSOR_DRAW_MAX 32
typedef struct M11_Dm1WallSensorDrawEntry {
    int mapX;
    int mapY;
    unsigned short sensorThing;
    int viewWallIndex;
    unsigned int changedPixelCount;
    /* Opaque F0107 raster stores, including same-index writes. */
    unsigned int opaqueWritePixelCount;
    /* Optional final F0128 comparison of pixels changed by this blit.
     * Same-valued final pixels are candidates, not proven ownership: a
     * later source draw may write the same index. */
    int finalCompareValid;
    unsigned int finalSameValueCount;
    unsigned int finalDifferentValueCount;
} M11_Dm1WallSensorDrawEntry;
typedef struct M11_Dm1WallSensorDrawFrameReceipt {
    int valid;
    int mapIndex;
    int partyX;
    int partyY;
    int direction;
    int count;
    int overflow;
    M11_Dm1WallSensorDrawEntry entries[M11_DM1_WALL_SENSOR_DRAW_MAX];
} M11_Dm1WallSensorDrawFrameReceipt;
void M11_GameView_GetDm1WallSensorDrawFrameReceipt(
    M11_Dm1WallSensorDrawFrameReceipt* outReceipt);

/* DM1 V1 F0128 complete per-square source scheduler, live M11 bridge
 * receipt (ReDMCSB DUNVIEW.C F0128:8318-8561 visit order; per-square
 * functions F0676/F0677:6226-6360, F0678/F0679:6837-6899,
 * F0116-F0127:6361-8317).  Published once per DM1 dungeon-view frame:
 * the live sampled 19-square view is merged into the contract plan, the
 * plan invariants are re-verified, and the F0115 content loop consumes
 * the plan's per-square spans in source visit order.  A frame that
 * cannot build a verified plan keeps the legacy hand-rolled loop and
 * publishes planReady/planDrivenContentLoop = 0; no host substitute
 * plan is ever invented. */
typedef struct M11_Dm1F0128PerSquareSchedulerReceipt {
    int valid;                    /* a DM1 frame evaluated the bridge */
    int planReady;                /* build + verify both succeeded */
    int sourcePlanDispatched;     /* every plan step passed source admission */
    int sourcePlanExecutedStepCount; /* admitted callback steps in this frame */
    int planDrivenContentLoop;    /* F0115 content loop consumed plan spans */
    int stepCount;                /* merged plan step count */
    unsigned long scheduleHash;   /* plan FNV-1a receipt hash */
    int f0115ContentSquareCount;  /* of D3L..D1C, squares with an F0115 step */
    int d0WallMaterialCallbackStepCount; /* F0125/F0126 terminal wall material */
    int d0PrimitiveCallbackStepCount; /* F0125-F0127 primitives rasterized by the scheduler callback */
    int d0SideThingFieldCallbackStepCount; /* F0125/F0126 F0115 creature and F0113 field steps */
    int d0ThingCallbackStepCount; /* F0127 D0C F0115 item/projectile/explosion transaction */
    int wallMaterialCallbackStepCount; /* D3-D1 F0104 wall material rasterized by the scheduler callback */
    int wallOrnamentCallbackStepCount; /* supported D3-D1 F0107 projections rasterized by the scheduler callback */
    int frontMirrorCallbackStepCount; /* D1C C346/C026 mirror route invoked by its F0107 callback step */
    int thievesEyeRestoreCallbackStepCount; /* D1C F0124 post-F0115 wall restore owned by callback */
    int preDoorFloorOrnamentCallbackStepCount; /* door-front F0108 steps consumed before DOORPASS1 */
    int doorPass1CallbackStepCount; /* pre-F0111 F0115 partitions rasterized by the scheduler callback */
    int doorFrameCallbackStepCount; /* F0104 door-frame transactions rasterized before F0110/F0111 */
    int doorButtonCallbackStepCount; /* source-routed F0110 calls consumed before F0111 */
    int doorMaterialCallbackStepCount; /* D3-D1 F0111 door transactions rasterized by the scheduler callback */
    int foregroundCallbackStepCount; /* per-square F0104/F0108/F0112/F0113/F0115 foreground tail rasterized by the scheduler callback */
} M11_Dm1F0128PerSquareSchedulerReceipt;

void M11_GameView_GetDm1F0128PerSquareSchedulerReceipt(
    M11_Dm1F0128PerSquareSchedulerReceipt* outReceipt);

/* Test-only source palette/copper producer; dungeonLevel is G0304 (0..5). */
int M11_GameView_ProbeApplyDm1AmigaRuntimePalette(
    unsigned char* framebuffer, int width, int height,
    int dungeonLevel, int nonDungeonView);

/* Test-only entry to the production F0098 floor/ceiling material blit. */
void M11_GameView_ProbeDrawDm1ViewportBackground(
    const M11_GameViewState* state, unsigned char* framebuffer,
    int framebufferWidth, int framebufferHeight);

/* Test-only original-media entry to the production MEDIA009 material routes.
 * kind: 0 stairs, 1 door frame, 2 door panel. Values select source frames;
 * the initialized loader and active map retain authenticated ownership. */
typedef struct M11_Dm1LegacyMaterialProbe {
    int kind;
    int forward;
    int side;
    int square;
    int doorType;
    int doorState;
    int doorVertical;
    int doorOrnamentOrdinal;
} M11_Dm1LegacyMaterialProbe;
int M11_GameView_ProbeDrawDm1LegacyMaterial(
    M11_GameViewState* state, const M11_Dm1LegacyMaterialProbe* input,
    unsigned char* framebuffer, int framebufferWidth, int framebufferHeight);

/* Test-only route through the production MEDIA009 front/side endpoints. */
int M11_GameView_ProbeDrawDm1LegacyWall(
    M11_GameViewState* state, DM1_ViewSquareIndex square,
    unsigned char* framebuffer, int framebufferWidth, int framebufferHeight);

/* Test-only entry to the production F0104/F0105 wall-material endpoint.
 * The caller must initialize an original PC34 GRAPHICS.DAT loader. */
int M11_GameView_ProbeDrawDm1SideWallHostReceipt(
    M11_GameViewState* state,
    const DM1_ViewportSideWallHostReceiptPc34* receipt,
    unsigned char* framebuffer,
    int framebufferWidth,
    int framebufferHeight);

/* Test-only entry to the production F0107 side-wall ornament route. */
int M11_GameView_ProbeDrawDm1WallOrnamentAt(
    M11_GameViewState* state, unsigned char* framebuffer, int width, int height,
    int globalIndex, int viewWallIndex);
int M11_GameView_ProbeDrawDm1SideWallOrnamentHostReceipt(
    M11_GameViewState* state,
    unsigned char* framebuffer,
    int framebufferWidth,
    int framebufferHeight);

/* Test-only F0107 consumer for a C127 mirror frame in a source-defined
 * side/depth slot. It admits C346 only and never draws the D1C C026 portrait. */
int M11_GameView_ProbeDrawDm1ChampionMirrorBackingHostReceipt(
    M11_GameViewState* state,
    int relForward,
    int relSide,
    unsigned char* framebuffer,
    int framebufferWidth,
    int framebufferHeight);

/* Compatibility wrapper for the D1L/D1R test route. */
int M11_GameView_ProbeDrawDm1ChampionMirrorSideBackingHostReceipt(
    M11_GameViewState* state,
    int relSide,
    unsigned char* framebuffer,
    int framebufferWidth,
    int framebufferHeight);

/* Test-only read-only count for the production V2 effect seed scan. */
int M11_GameView_ProbeDm1V2LiveEffectSeedCount(
    const M11_GameViewState* state);

typedef struct M11_Dm1InscriptionHostPresentationReceipt {
    int valid;
    int textStringIndex;
    int fontGraphicIndex;
    int transparentColor;
    int glyphByteCount;
    int lineCount;
    unsigned char glyphBytes[DM1_V1_INSCRIPTION_HOST_MATERIAL_MAX_GLYPHS_PC34];
    int textDataWordOffset;
    int textDataWordCount;
    unsigned int textDataFNV1a;
    unsigned int glyphBytesFNV1a;
    unsigned int fontPixelsFNV1a;
    unsigned int sourceCellsFNV1a;
    int glyphSourceWidth;
    int glyphSourceHeight;
    int glyphCellCount;
    int opaqueGlyphPixelCount;
    int transparentGlyphPixelCount;
    int glyphScaleNumerator;
    int glyphScaleDenominator;
    int paletteMapValid;
    /* Final M11 viewport destinations after consuming the M10 F0168/F0107
     * material receipt.  Entries with glyphCount == 0 are unused. */
    int lineDestinationX[DM1_V1_INSCRIPTION_MAX_LINES];
    int lineDestinationY[DM1_V1_INSCRIPTION_MAX_LINES];
    int lineGlyphCount[DM1_V1_INSCRIPTION_MAX_LINES];
} M11_Dm1InscriptionHostPresentationReceipt;

void M11_GameView_GetDm1InscriptionHostPresentationReceipt(
    M11_Dm1InscriptionHostPresentationReceipt* outReceipt);

void M11_GameView_GetDm1HocPresentedFrameConsumerReceipt(
    DM1_V1_HocPresentedFrameConsumerReceiptPc34* outReceipt);

/* Restored diagnostic probe exports (lost to the worktree merge drift;
 * tests/test_m11_overlay_command_queue_block.c consumes them). */
int M11_GameView_ProbeViewportArtifactCounts(const M11_GameViewState* state,
                                             int relForward,
                                             int relSide,
                                             int* outMapX,
                                             int* outMapY,
                                             int* outElementType,
                                             int* outProjectileCount,
                                             int* outExplosionCount,
                                             int* outFirstProjectileGfx,
                                             int* outFirstExplosionType);
int M11_GameView_ProbeViewportRenderMetadata(const M11_GameViewState* state,
                                             int relForward,
                                             int relSide,
                                             int* outMapX,
                                             int* outMapY,
                                             int* outElementType,
                                             int* outWallOrnamentOrdinal,
                                             int* outChampionPortraitOrdinal,
                                             int* outInscriptionTextIndex,
                                             int* outFloorOrnamentOrdinal);
/* F0112 on the party map. 1 = ceiling opening, 0 = none,
 * -1 = missing map or unreadable upper square. */
int M11_GameView_Dm1CeilingPitAt(const M11_GameViewState* state,
                                  int mapX, int mapY);
int M11_GameView_ProbeViewportCellClass(const M11_GameViewState* state,
                                        int relForward,
                                        int relSide,
                                        int* outMapX,
                                        int* outMapY,
                                        unsigned char* outRawSquare,
                                        int* outElementType,
                                        int* outEffectiveElementType,
                                        int* outIsWallLike,
                                        int* outIsOpen);
int M11_GameView_ProbeSideWallDrawEligibility(const M11_GameViewState* state,
                                              int relForward,
                                              int relSide,
                                              int* outLegacyLaneClear,
                                              int* outDrawsWithSourceOrder);
int M11_GameView_ProbeDm1NearestBlockingCenterDepth(const M11_GameViewState* state,
                                                    int* outDepthIndex,
                                                    int* outRelForward,
                                                    int* outMapX,
                                                    int* outMapY,
                                                    int* outElementType);
int M11_GameView_ProbeDm1CenterContentVisibleDepthMask(const M11_GameViewState* state,
                                                       int* outDepthMask);
int M11_GameView_GetF0115ViewSquareIndex(int relForward, int relSide);
int M11_GameView_GetObjectSourceScaleIndex(int depthIndex, int relativeCell);
int M11_GameView_GetC2900ProjectileZonePoint(int scaleIndex,
                                             int relativeCell,
                                             int* outX,
                                             int* outY);
int M11_GameView_GetProjectileRawZonePointForRel(int relForward,
                                                 int relSide,
                                                 int relativeCell,
                                                 int* outX,
                                                 int* outY);
int M11_GameView_GetV1MovementArrowZone(int arrowIndex,
                                         int* outX,
                                         int* outY,
                                         int* outW,
                                         int* outH);
/* Restored inventory panel / object description wrapper exports
 * (newest author test state e2f5068c0 consumes them). */
int M11_GameView_GetV1InventoryPanelGraphicId(void);
int M11_GameView_GetV1InventoryBackdropGraphicId(void);
int M11_GameView_GetV1ObjectDescriptionPanelGraphicId(void);
int M11_GameView_GetV1ObjectDescriptionCircleGraphicId(void);
int M11_GameView_GetV1ObjectDescriptionCircleZoneId(void);
int M11_GameView_GetV1ObjectDescriptionCircleZone(int* outX,
                                                   int* outY,
                                                   int* outW,
                                                   int* outH);
int M11_GameView_GetV1ObjectDescriptionIconZoneId(void);
int M11_GameView_GetV1ObjectDescriptionIconZone(int* outX,
                                                 int* outY,
                                                 int* outW,
                                                 int* outH);
int M11_GameView_GetV1ObjectDescriptionNameZoneId(void);
int M11_GameView_GetV1ObjectDescriptionNameZoneForText(int textPixelWidth,
                                                        int textPixelHeight,
                                                        int* outX,
                                                        int* outY,
                                                        int* outW,
                                                        int* outH);
int M11_GameView_GetV1ObjectDescriptionContinuationOrigin(int* outX,
                                                           int* outY);
const char* M11_GameView_GetV1ObjectDescriptionLayoutEvidence(void);
int M11_GameView_GetV1FoodLabelGraphicId(void);
int M11_GameView_GetV1WaterLabelGraphicId(void);
int M11_GameView_GetV1PoisonLabelGraphicId(void);
int M11_GameView_GetV1InventorySourceSlotBoxForChampionSlot(int championSlot);
int M11_GameView_GetV1ChampionSlotForInventorySourceSlotBox(int sourceSlotBoxIndex);
/* Restored V1 graphic-id wrapper exports (probes/sck and panel tests). */
int M11_GameView_GetV1ActionAreaGraphicId(void);
int M11_GameView_GetV1ArrowOrEyeGraphicId(int pressingEye);
int M11_GameView_GetV1ChampionIconGraphicId(void);
int M11_GameView_GetV1CreatureDamageGraphicId(void);
int M11_GameView_GetV1DialogBackdropGraphicId(void);
int M11_GameView_GetV1EndgameChampionMirrorGraphicId(void);
int M11_GameView_GetV1EndgameTheEndGraphicId(void);
int M11_GameView_GetV1FireShieldBorderGraphicId(void);
int M11_GameView_GetV1MovementArrowsGraphicId(void);
int M11_GameView_GetV1PartyShieldBorderGraphicId(void);
int M11_GameView_GetV1SlotBoxWoundedGraphicId(void);
int M11_GameView_GetV1SpellShieldBorderGraphicId(void);
int M11_GameView_GetV1StatusBoxGraphicId(void);
int M11_GameView_GetV1ViewportBaseGraphic(int layer,
                                          int* outGraphic,
                                          int* outX,
                                          int* outY,
                                          int* outW,
                                          int* outH);

/* Screen-space bounds published by the last Atari CSB viewport draw. */
int M11_GameView_GetCsbAtariFloorClickBounds(
    const M11_GameViewState *state, int view_cell,
    int *x, int *y, int *width, int *height);
int M11_GameView_GetCsbAtariViAltarClickBounds(
    const M11_GameViewState *state, int *x, int *y, int *width, int *height);

#ifdef __cplusplus
}
#endif





#endif /* FIRESTAFF_M11_GAME_VIEW_H */

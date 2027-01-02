#ifndef FIRESTAFF_DM2_V1_RUNTIME_H
#define FIRESTAFF_DM2_V1_RUNTIME_H

#include "dm2_v1_surface_snapshot.h"
#include "dm2_v1_timeline.h"
#include "dm2_v1_event_handlers_pc34_compat.h"
/*
 * dm2_v1_runtime.h — DM2 V1 Runtime Mechanics Parity API
 *
 * Phase 4: Movement, interactions, shops/NPCs, doors, pressure plates, triggers.
 *
 * Source-locks:
 *   SKULL.ASM T520  — party movement tick, collision, step behavior
 *   SKULL.ASM T560  — dungeon tick, door state machine, actuator processing
 *   SKULL.ASM T048  — input dispatch
 *   SKULL.ASM T800  — outdoor/shop/NPC entry points
 *   docs/dm2/dm2_triggers.md      — actuator taxonomy (40+ types)
 *   docs/dm2/dm2_actuators.md      — door step-behavior, actuator data
 *   docs/dm2/dm2_special_squares.md — teleporter, ladder, door behavior
 *   docs/dm2/dm2_sensors.md        — floor/wall sensor types
 *
 * DM2 key differences from DM1:
 *   - Actuator system: generic sensor/actuator separation (DM1: hardwired)
 *   - 40+ actuator types vs ~5 DM1 trigger types
 *   - Cross-map triggers via ACTUATOR_TYPE_CROSS_MAP (0x16)
 *   - Shop interface via ACTUATOR_TYPE_SHOP_PANEL (0x3F)
 *   - Door step-behavior (C00..C06_ACTEFFECT_STEP_*) independent of actuator
 *   - Per-square type in lower 5 bits (same as DM1)
 *   - Companion AI (4 allies, modes: follow/guard/aggressive)
 */

#include <stdint.h>
#include <stddef.h>

#define DM2_V1_RUNTIME_MAGIC_MAP_MAX_CELLS 64

/* Source-ordered dungeon cells selected by guidraw_29ee_1946. These are
 * map-data inputs for the later GDAT chip renderer, not drawn pixels.
 * tile_summary_words are populated only for bounded class-1/no-record,
 * class-2/no-record, and class-3/class-4 summary paths;
 * missing_summary_count reports all other unhandled cases. */
typedef struct DM2_V1_RuntimeMagicMapCell {
    int16_t x;
    int16_t y;
    int16_t map;
    int16_t forward;
    int16_t side;
    uint8_t tile_value;
    uint8_t tile_type;
    uint8_t map_graphic_selector;
    uint8_t map_graphic_selector_valid;
    uint8_t tile_summary_valid;
    uint16_t tile_summary_words[8];
    uint8_t valid;
} DM2_V1_RuntimeMagicMapCell;

typedef struct DM2_V1_RuntimeMagicMapGridReceipt {
    int valid;
    int16_t source_map;
    int16_t heading;
    int16_t party_x;
    int16_t party_y;
    int16_t pixel_offset_x;
    int16_t pixel_offset_y;
    uint8_t row_count;
    uint8_t column_count;
    uint8_t cell_count;
    uint8_t missing_cell_count;
    uint8_t missing_selector_count;
    uint8_t missing_summary_count;
    DM2_V1_RuntimeMagicMapCell cells[DM2_V1_RUNTIME_MAGIC_MAP_MAX_CELLS];
} DM2_V1_RuntimeMagicMapGridReceipt;
#include "dm2_v1_boot.h"
#include "dm2_v1_proceed_timers_pc34_compat.h"
#include "dm2_v1_spell_cast_player.h"
#include "dm2_v1_think_creature_pc34_compat.h"
#include "dm2_v1_creature_schedule_pc34_compat.h"
#include "dm2_v1_caii_alloc_pc34_compat.h"
#include "dm2_v1_ccm_loop_pc34_compat.h"
#include "dm2_v1_dbitem_alloc_pc34_compat.h"
#include "dm2_v1_dbitem_alloc_pc34_compat.h"
#include "dm2_v1_drops.h"
#include "dm2_v1_new_game.h"
#include "dm2_v1_perform_move.h"
#include "dm2_v1_startup_menu.h"
#include "dm2_v1_viewport_renderer.h"
#include "dm2_v1_g1_scene_runtime_bridge.h"
#include "dm2_v1_gdat_door_overlay_m11_command.h"
#include "dm2_v1_gdat_wall_m11_command.h"
#include "dm2_v1_weather_gdat.h"
#include "dm2_v1_weather.h"
#include "dm2_v1_engage_command_pc34_compat.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_light_source_identity.h"

/* Ownership receipt for the private GAME_LOAD candidate handoff.  A valid
 * receipt proves that the candidate is now owned by runtime, not that it is
 * yet a playable session. */
typedef struct {
    int valid;
    int source_game_load_session_ready;
    uint32_t candidate_hash;
    uint32_t source_transaction_hash;
} DM2_V1_RuntimeGameLoadCandidateHandoffReceipt;

/* Read-only runtime view of the transferred candidate.  The counts and
 * hashes describe source-owned state; they do not grant input, ticking or
 * publication rights. */
typedef struct {
    int valid;
    int source_game_load_session_ready;
    uint32_t candidate_hash;
    uint32_t source_transaction_hash;
    int current_map;
    int party_count;
    int active_hero;
    int record_graph_complete;
    int caii_capacity;
    int caii_alloc_count;
    uint16_t timer_capacity;
    uint16_t timer_count;
    int first_timer_valid;
    uint8_t first_timer_type;
    uint8_t first_timer_actor;
    int16_t first_timer_value_a;
    int16_t first_timer_value_b;
    int16_t first_timer_reserved;
    uint16_t sound_queue_entry_count;
    uint16_t sound_sample_binding_count;
} DM2_V1_RuntimeGameLoadCandidateViewReceipt;

typedef struct {
    int16_t max_hp;
    int16_t cur_hp;
    char name1[8];
    char name2[20];
    int8_t party_position;
    int8_t absolute_direction;
    int8_t hero_type;
    /* Read-only c_hero spell-admission inputs.  These expose the original
     * SKSAVE state to presentation/tests without giving callers a way to
     * fabricate a castable champion. */
    int16_t cur_mp;
    int16_t cur_stamina;
    uint8_t ability_current[DM2_NUM_ABILITIES];
    int8_t wizardry_skill;
    int8_t rune_count;
    int16_t weight;
    int16_t ench_power;
    int8_t ench_aura;
    int16_t food;
    int16_t water;
    int16_t poisoned;
    int16_t poison;
    int16_t first_item;
    uint16_t heroflag;
    uint8_t hand_cooldown[3];
    int16_t damage_suffered;
    /* Source v1e0bb0 is separate from the displayed wound. */
    int16_t pending_damage;
} DM2_V1_RuntimeSourceHeroStateReceipt;

/* Most recent committed SKW_PLAYER_DEFEATED transaction. Empty inventory
 * slots are omitted while drop_slots preserves table1d69b0 order. */
typedef struct {
    int valid;
    uint8_t hero_index;
    uint8_t drop_count;
    uint8_t drop_slots[30];
    uint16_t drop_records[30];
    uint16_t death_record;
    int16_t map;
    int16_t x;
    int16_t y;
    int16_t leader_before;
    int16_t leader_after;
    uint8_t all_dead;
} DM2_V1_RuntimeDefeatReceipt;

/* Read-only result of the most recent type-0x32 ornate sound request.
 * Queue admission and audio playback are distinct from source timer entry. */
typedef struct {
    int valid;
    int16_t requested_delay;
    uint8_t category;
    uint8_t decoration;
    uint8_t gfx_index;
    int gdat_delay_found;
    uint16_t gdat_delay_value;
    uint8_t priority;
    uint8_t volume;
    int queue_valid;
    int rejected_query_miss;
    int rejected_sample_unresolved;
    int rejected_map_gate;
    int queued_positional;
    int timer_pending;
    int timer_enqueued;
    int play_requested;
    int play_processed;
} DM2_V1_RuntimeOrnateSoundReceipt;

/* Read-only active map and delayed-sound admission maps. */
typedef struct {
    int16_t current_map;
    int16_t audible_map;
    int16_t alternate_map;
} DM2_V1_RuntimeSoundMapReceipt;

/* Read-only inputs to SKW_24a5_1532's inventory-eye skill panel. */
typedef struct {
    int16_t current[DM2_NUM_ABILITIES];
    int16_t maximum[DM2_NUM_ABILITIES];
    int16_t major_skill_level[4];
    uint8_t major_skill_new[4]; /* reached since the sheet was last read */
} DM2_V1_RuntimeInventorySkillPanel;

int dm2_v1_runtime_get_inventory_skill_panel(
    DM2_V1_RuntimeInventorySkillPanel *out_panel);

/* Source DB4 movement committed by the timer's MOVE_RECORD_TO owner. This
 * receipt is published only after the full relocation transaction commits. */
typedef struct DM2_V1_RuntimeCreatureMovementReceipt {
    uint64_t sequence;
    uint32_t game_tick;
    int16_t record_handle;
    uint8_t creature_type;
    int16_t from_map;
    int16_t from_x;
    int16_t from_y;
    int16_t to_map;
    int16_t to_x;
    int16_t to_y;
} DM2_V1_RuntimeCreatureMovementReceipt;

/* Runtime-visible proof that the M11-owned frame consumed DM2 GDAT pixels.
 * This is deliberately aggregate: it proves ownership and real consumption
 * without exposing a renderer buffer beyond its frame lifetime. */
typedef struct {
    unsigned int generation;
    int runtime_frame_owned;
    int is_outdoor;
    int gdat_provider_bound;
    int startup_title_gdat_blits;
    int startup_menu_gdat_blits;
    int hud_gdat_blits;
    int hud_core_gdat_blits;
    int door_gdat_blits;
    int creature_gdat_blits;
    int creature_gdat_material_evidence_count;
    uint32_t creature_gdat_material_evidence_hash;
    int floor_ceiling_gdat_blits;
    int outdoor_sky_gdat_blits;
    int outdoor_ground_gdat_blits;
    int wall_gdat_blits;
    int wall_gdat_material_evidence_count;
    uint32_t wall_gdat_material_evidence_hash;
    int gdat_wall_material_plan_consumed;
    uint32_t wall_source_cell_required_mask;
    uint32_t wall_source_cell_consumed_mask;
    int item_gdat_blits;
    int item_gdat_material_evidence_count;
    uint32_t item_gdat_material_evidence_hash;
    int projectile_gdat_blits;
    int projectile_gdat_material_evidence_count;
    uint32_t projectile_gdat_material_evidence_hash;
    int live_missile_picst_gdat_blits;
    uint32_t live_missile_picst_material_hash;
    int source_teleporter_effect_gdat_blits;
    uint32_t source_teleporter_effect_material_hash;
    int total_runtime_gdat_blits;
    int total_runtime_fallback_draws;
    int full_gdat_frame_valid;
    int outdoor_gdat_frame_valid;
    int real_gdat_evidence_valid;
    int gdat_scene_control_ready;
    int gdat_scene_control_consumed;
    uint32_t gdat_scene_control_hash;
    uint32_t gdat_scene_control_present_mask;
    uint32_t gdat_scene_colorkey;
    uint32_t gdat_scene_flags;
    int gdat_scene_material_index;
    int gdat_scene_material_consumed;
    uint32_t gdat_scene_ambient_light;
    uint32_t gdat_scene_highest_light_level;
    uint32_t gdat_scene_void_random_fall;
    uint32_t gdat_scene_animated_floor;
    uint32_t gdat_scene_rain;
    uint32_t gdat_misty_map;
    uint32_t gdat_thunder_position;
    uint32_t gdat_ambient_darkness;
    int gdat_c_light_receipt_ready;
    uint8_t gdat_c_light_level;
    uint32_t gdat_c_light_receipt_hash;
    uint32_t gdat_c_light_source_state_hash;
    int gdat_c_light_consumed;
    int gdat_weather_receipt_ready;
    uint32_t gdat_weather_receipt_hash;
    uint32_t gdat_weather_material_mask;
    int gdat_weather_destination_ready;
    uint32_t gdat_weather_destination_hash;
    uint32_t gdat_weather_destination_mask;
    int gdat_weather_renderer_ready;
    uint32_t gdat_weather_renderer_hash;
    uint32_t gdat_weather_renderer_command_count;
    int gdat_dialogue_shell_receipt_ready;
    uint32_t gdat_dialogue_shell_receipt_hash;
    int gdat_scene_light_consumed;
    int gdat_scene_weather_consumed;
    int gdat_sprite_palette_consumed;
    int gdat_interface_palette_ready;
    int gdat_interface_palette_consumed;
    uint32_t gdat_interface_action_palette_hash;
    int gdat_interface_action_palette_consumed;
    int gdat_interface_font_consumed;
    /* INTERFACE_GENERAL dt07/0x0A Rect14 placement table consumed by the
     * runtime viewport. skproject/SKWIN/SkWinCore.cpp LOAD_GDAT_INTERFACE_00_0A
     * supplies the 14-byte rows used by QUERY_CREATURE_BLIT_RECTI and
     * DM2_DRAW_ITEM placement. */
    int gdat_interface_rect14_ready;
    uint32_t gdat_interface_rect14_table_hash;
    uint32_t gdat_interface_rect14_placement_hash;
    uint32_t gdat_interface_rect14_row_count;
    int gdat_material_palette_floor_ceiling_consumed;
    int gdat_material_palette_wall_consumed;
    int gdat_material_palette_door_frame_consumed;
    uint8_t floor_ceiling_material_required_mask;
    uint8_t floor_ceiling_material_consumed_mask;
    int floor_ceiling_materials_complete;
    int blocked_material_draws;
    uint32_t blocked_material_mask;
    uint32_t wall_ornament_material_required_mask;
    uint32_t wall_ornament_material_consumed_mask;
    uint8_t wall_ornament_plan_status_code;
    int8_t wall_ornament_plan_status_square;
    uint8_t wall_ornament_plan_status_gdat_index;
    uint8_t wall_ornament_plan_status_image_field;
    int wall_ornament_plan_failure_stage;
    uint32_t gdat_interface_palette_hash;
    uint8_t gdat_interface_palette16[16];
    int viewport_raw_gdat_asset_count;
    int viewport_decoded_gdat_asset_count;
    uint32_t viewport_raw_gdat_hash;
    uint32_t viewport_raw_gdat_byte_count;
    uint32_t viewport_decoded_gdat_hash;
    uint32_t viewport_decoded_gdat_pixel_count;
    int valid;
} DM2_V1_RuntimeFrameOwnershipReceipt;

typedef struct {
    int ready;
    int map_graphics_style;
    int scene_material_index;
    uint32_t hash;
    uint32_t present_mask;
    uint32_t query_count;
    uint32_t scene_colorkey;
    uint32_t scene_flags;
    uint32_t ambient_light;
    uint32_t highest_light_level;
    uint32_t void_random_fall;
    uint32_t animated_floor;
    uint32_t scene_rain;
    uint32_t misty_map;
    uint32_t thunder_position;
    uint32_t ambient_darkness;
    int interface_palette_ready;
    uint32_t interface_palette_hash;
    uint8_t interface_palette16[16];
} DM2_V1_RuntimeGraphicsSetSceneReceipt;

/* Exact post-load ownership facts reconstructed from the original ten-byte
 * timer table.  skproject/SKWIN/SkWinCore.cpp::_3a15_020f only reconnects
 * tty0C to Champion::timerIndex directly; tty1D/tty1E instead require a
 * RecordE DB address.  Keep that latter dependency explicit until the saved
 * DB graph has a source-owned runtime representation. */
typedef struct {
    int valid;
    uint8_t timer_count;
    /* skproject/SKULLWIN/c_timer.cpp::DM2_SORT_TIMERS reconstructs a
     * min-heap of timer-table indices after SKSave load.  Keep the exact
     * source ordering as a receipt; this is not permission to dispatch an
     * otherwise unimplemented timer type. */
    uint8_t timer_heap_count;
    uint8_t timer_heap_index[DM2_MAX_TIMERS];
    uint8_t next_timer_index;
    uint32_t next_timer_tick;
    uint32_t timer_heap_hash;
    uint8_t champion_timer_bound_mask;
    uint8_t champion_timer_index[4];
    uint8_t unresolved_record_timer_count;
    uint8_t other_timer_count;
} DM2_V1_RuntimeTimerPostLoadReceipt;

/* Source-owned DM2_CAST_SPELL_PLAYER light/shield transaction. This receipt
 * uses committed c_hero, c_light/enchantment owners and the source timer
 * queue; it is not the older DM2_ChampionRecord compatibility adapter. */
typedef struct {
    int valid;
    int applied;
    int source_owner_available;
    int timer_enqueued;
    uint32_t timer_ticket;
    int light_before;
    int light_after;
    int mana_before;
    int mana_after;
    uint8_t aura_of_speed_before;
    uint8_t aura_of_speed_after;
    /* Source DM2_SHOOT_ITEM admission for missile spells. */
    int missile_record;
    uint16_t missile_object;
    uint8_t missile_damage;
    uint8_t missile_energy;
    /* Non-zero only when a missile owner rejects before commit; this keeps
     * source-pool/tile/timer admission failures observable without exposing
     * mutable runtime state. */
    int missile_failure_stage;
    int hand_index;
    DM2_V1_SpellCastPlayerReceipt cast;
} DM2_V1_RuntimeSpellCastReceipt;
#include "dm2_v1_weather.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ── Core movement ──────────────────────────────────────────────── */

void dm2_v1_runtime_init(DM2_V1_BootProfile *boot_profile);
/* Release the singleton only when it still borrows this exact boot profile.
 * Boot-profile cleanup calls this before releasing original-media buffers, so
 * a rejected or closed FM Towns session cannot leave a dangling GDAT owner. */
void dm2_v1_runtime_unbind_boot_profile(DM2_V1_BootProfile *boot_profile);
int  dm2_v1_runtime_bind_boot_profile(DM2_V1_BootProfile *boot_profile);
/* Atomically publish the already materialised source GAME_LOAD candidate.
 * This consumes the candidate's authenticated record/CAII/sound owners and
 * exact c_hero bytes; it never constructs a party from defaults.  Callers
 * must first complete the source mirror/input transition. */
int  dm2_v1_runtime_commit_source_game_load(
    DM2_V1_BootProfile *boot_profile);
/* Execute source-owned Long Light/Darkness/Light, fixed shields and the
 * four attribute-aura branches of DM2_CAST_SPELL_PLAYER for the selected
 * c_hero. The existing rune tail is the input; rune-entry mana has already
 * been charged by c_events. Hand 0/1 identifies a physical action hand;
 * -1 is admitted only for the selected hero in source spell mode, where
 * curactmode 2 intentionally has no physical hand. Other successful branches
 * remain fail-closed. */
int dm2_v1_runtime_cast_spell_player(
    int hero_index, int hand_index,
    DM2_V1_RuntimeSpellCastReceipt *out_receipt);
/* Read the active runtime DB14 and resolve its linked GDAT selector through
 * the current record-pool owner. This does not mutate the dungeon or render. */
int dm2_v1_runtime_live_missile_selector_receipt(
    int missile_record_handle,
    DM2_V1_G1DirectMissileReceipt *out_missile,
    DM2_V1_G1FlyingItemSelectorReceipt *out_selector);
/* Resolve a live DB14's timer index against the active runtime timer queue.
 * The returned action_word is the source wvalueB used by DRAW_FLYING_ITEM;
 * missing, expired, ambiguous, or mismatched timer owners fail closed. */
int dm2_v1_runtime_live_missile_timer_receipt(
    int missile_record_handle,
    DM2_V1_G1MissileTimerReceipt *out_timer);
/* Snapshot DB14 chains from caller-ordered visible source cells in the active
 * runtime and join each record to its live timer when one is present. */
int dm2_v1_runtime_snapshot_visible_missile_chains(
    int map, const DM2_V1_G1VisibleMapCell *visible_cells,
    size_t visible_cell_count, uint8_t view_direction,
    DM2_V1_RuntimeVisibleMissileSnapshot *out_snapshots,
    size_t snapshot_capacity, size_t *out_count);
/* Internal context bridge kept in the runtime object so source-only runtime
 * tests do not acquire a new dependency on the projectile selector module. */
struct DM2_V1_RecordPoolSet;
int dm2_v1_runtime_live_missile_selector_context(
    const DM2_V1_DungeonData **out_dungeon,
    const struct DM2_V1_RecordPoolSet **out_pools,
    const DM2_V1_AssetLoader **out_loader);
/* Copy the currently visible source rune line into the live c_hero owner.
 * M11 owns the panel buffer; DM2 owns the cast transaction. */
int dm2_v1_runtime_set_spell_runes(int hero_index,
                                   const uint8_t *runes, int rune_count);
/* DM2 charges each symbol when it is entered, and recanting removes only the
 * last symbol without refunding that mana. */
int dm2_v1_runtime_add_spell_rune(int hero_index, int symbol_index);
int dm2_v1_runtime_remove_spell_rune(int hero_index);
int dm2_v1_runtime_clear_spell_runes(int hero_index);
/* Source events 0x97..0x9a toggle the four magical-map rune bits, charging
 * active-hero mana on selection and updating the composed-spell cost. */
int dm2_v1_runtime_click_magical_map_rune(int rune_index);
int dm2_v1_runtime_click_magic_map(int screen_x, int screen_y);

/* Execute the SPX-v5 `DM2_PROCEED_COMMAND_SLOT(-1)` hand-rune exit.
 * The source writes the active champion selection into v1e0b62 and clears
 * the command-map bit before refreshing the right panel. DOS/SPX-v4 variants
 * use different flag semantics and must select their own owner. */
int dm2_v1_runtime_cancel_hand_rune_v5(void);

/* Execute the DOS/SPX-v4 `PROCEED_COMMAND_SLOT(-1)` flag reset. */
int dm2_v1_runtime_cancel_hand_rune_legacy(void);
int dm2_v1_runtime_close_action_panel(void);
int dm2_v1_runtime_get_spell_runes(int hero_index, uint8_t *out_runes,
                                   int capacity, int *out_rune_count);

/* Transfer an already retained, source-complete private candidate from the
 * boot profile to the bound runtime. On failure the profile keeps ownership.
 * This never publishes party, timers or gameplay and never sets readiness. */
int dm2_v1_runtime_handoff_game_load_candidate(
    DM2_V1_BootProfile *boot_profile,
    DM2_V1_RuntimeGameLoadCandidateHandoffReceipt *out_receipt);
int dm2_v1_runtime_game_load_candidate_view(
    DM2_V1_RuntimeGameLoadCandidateViewReceipt *out_receipt);
int dm2_v1_runtime_game_load_candidate_query_nearest_creature(
    int16_t *io_x, int16_t *io_y, uint16_t direction,
    uint32_t *out_handle, DM2_V1_GameLoadSpatialQueryReceipt *out_receipt);
/* Source DRAW_STATIC_OBJECT floor-item gate over the committed live world.
 * Returns 0 when a required world/AI owner is unavailable; a completed
 * empty search returns 1 with out_blocked set to zero. */
int dm2_v1_runtime_floor_item_creature_blocks_click(
    int map, int x, int y, uint16_t direction, int *out_blocked);
int dm2_v1_runtime_game_load_candidate_classify_move(
    uint8_t move_command, int16_t source_x, int16_t source_y,
    int16_t target_x, int16_t target_y,
    DM2_V1_GameLoadMoveClassificationReceipt *out_receipt);
int dm2_v1_runtime_game_load_candidate_census_moverec_square(
    int16_t x, int16_t y, DM2_V1_GameLoadMoverecSquareReceipt *out_receipt);
int dm2_v1_runtime_game_load_candidate_move_record_to(
    int16_t record, int16_t source_x, int16_t source_y,
    int16_t destination_x, int16_t destination_y,
    DM2_V1_GameLoadRecordMoveReceipt *out_receipt);
int dm2_v1_runtime_game_load_candidate_dispatch_moverec(
    int16_t record, int16_t x, int16_t y, int32_t kind, int32_t flags,
    DM2_V1_GameLoadMoverecDispatchReceipt *out_receipt);
int dm2_v1_runtime_game_load_candidate_activate_moverec_caii(
    int16_t record, int16_t x, int16_t y,
    DM2_V1_GameLoadMoverecCaiiReceipt *out_receipt);
int dm2_v1_runtime_game_load_candidate_proceed_think_timer(
    uint32_t game_tick, DM2_V1_GameLoadThinkTimerReceipt *out_receipt);
int dm2_v1_runtime_game_load_candidate_proceed_actuate_timer(
    uint32_t game_tick,
    DM2_V1_GameLoadCandidateActuateReceipt *out_receipt);
int dm2_v1_runtime_game_load_candidate_proceed_door_step_timer(
    uint32_t game_tick,
    DM2_V1_GameLoadCandidateDoorStepReceipt *out_receipt);
int dm2_v1_runtime_game_load_candidate_proceed_tick_generator_timer(
    uint32_t game_tick,
    DM2_V1_GameLoadCandidateTickGeneratorReceipt *out_receipt);
int dm2_v1_runtime_game_load_candidate_process_next_due_timer(
    uint32_t game_tick,
    DM2_V1_GameLoadCandidateTimerProcessReceipt *out_receipt);
int dm2_v1_runtime_game_load_candidate_proceed_record_flag_timer(
    uint32_t game_tick,
    DM2_V1_GameLoadRecordFlagTimerReceipt *out_receipt);
int dm2_v1_runtime_game_load_candidate_change_current_map(int new_map);
/* Returns the map-0 bounded receipt when a canonical G1 partial world was
 * consumed. Only source-defined direct DB1 teleporter fields are available;
 * no generic object or link traversal is exposed through this API. */
int dm2_v1_runtime_g1_first_map_receipt(
    DM2_V1_G1FirstMapRuntimeReceipt *out_receipt);
/* Returns the DB1 teleporter receipt for the current map-0 party pose. It
 * applies a transition only when the source and complete-world gates pass;
 * otherwise the receipt is a strict no-transition result. GenericRecord::w0
 * and blocked roots remain unavailable. */
int dm2_v1_runtime_g1_map0_teleporter_transition_receipt(
    DM2_V1_G1TeleporterTransitionReceipt *out_receipt);
/* Returns the map-5 direct DB2 Text::w2 field receipt consumed at boot.
 * It exposes no text bytes, GenericRecord::w0 links, or non-DB2 records. */
int dm2_v1_runtime_g1_map5_text_receipt(
    DM2_V1_G1Map5TextRuntimeReceipt *out_receipt);
/* Visible DB2 TextMode==0 strings decoded from the original G1 text table.
 * Mode-one GDAT messages and unknown phrase-bank escapes are not fabricated. */
int dm2_v1_runtime_g1_map5_text_message_receipt(
    DM2_V1_G1TextMessageRuntimeReceipt *out_receipt);
int dm2_v1_runtime_g1_map5_gdat_text_message_receipt(
    DM2_V1_G1GdatTextMessageRuntimeReceipt *out_receipt);
int dm2_v1_runtime_g1_map5_text_wall_gfx_receipt(
    DM2_V1_G1TextWallGfxRuntimeReceipt *out_receipt);
int dm2_v1_runtime_g1_actuator_wall_gfx_receipt(
    DM2_V1_G1ActuatorWallGfxRuntimeReceipt *out_receipt);
int dm2_v1_runtime_g1_creature_map_chip_receipt(
    DM2_V1_G1CreatureMapChipRuntimeReceipt *out_receipt);
int dm2_v1_runtime_g1_weapon_map_chip_receipt(
    DM2_V1_G1WeaponMapChipRuntimeReceipt *out_receipt);
/* Source-classified G1 tile/root handoff used by the live dungeon frame.
 * A direct class without a source material is reported blocked, never drawn
 * through a generic material. */
int dm2_v1_runtime_g1_scene_handoff_receipt(
    DM2_V1_G1SceneRuntimeHandoffReceipt *out_receipt);
int  dm2_v1_runtime_bind_boot_profile_with_receipt(
    DM2_V1_BootProfile *boot_profile,
    DM2_V1_StartupHostReceipt *out_receipt);
void dm2_v1_runtime_tick(void);
int  dm2_v1_runtime_get_tick_count(void);
/* Copies the exact c_move globals retained by a completed GAME_LOAD session.
 * This is provenance state; it does not imply that every delayed-pose input
 * consumer has been bound. */
int dm2_v1_runtime_source_movement_snapshot(
    DM2_V1_GameLoadMovementState *out);
/* Returns non-zero only when the completed original GAME_LOAD owner has
 * published gameplay input and the source movement cooldown permits it.
 * A mounted dungeon alone is never a movable party. */
int  dm2_v1_runtime_can_move(void);
int  dm2_v1_runtime_move(int direction);        /* 0=N 1=E 2=S 3=W, returns 0=ok -1=blocked */
int  dm2_v1_runtime_step(int direction);        /* the same, but the party keeps facing the same way */
int  dm2_v1_runtime_last_perform_move_receipt(
    DM2_V1_PerformMoveReceipt *out_receipt);
/* A press of a movement key or arrow: side 0-3 is a step relative to the
 * party's facing, -1 a left turn, 4 a right turn. One that comes too early is
 * kept, four at most, and tried again after each tick. A step forward or back
 * waits half the walk delay before the party moves. Returns 0 when it was taken
 * or kept, -1 when it was refused. */
int  dm2_v1_runtime_press_step(int side);
/* A left click in the view while a step waits, or behind a step that came too
 * early, is kept in the same row (c_input.cpp:292-300, HANDLE_UI_EVENT 80).
 * hold returns 1 when the click was kept.  After a tick the caller takes every
 * click that is due and handles it then; a step that is stopped drops them. */
int  dm2_v1_runtime_hold_view_click(int screen_x, int screen_y);
int  dm2_v1_runtime_take_held_click(int *screen_x, int *screen_y);
int  dm2_v1_runtime_turn(int delta);            /* -1=left, +1=right, returns 0=ok -1=unbooted */
void dm2_v1_runtime_set_outdoor(int is_outdoor);/* 1=outdoor 0=dungeon */
void dm2_v1_runtime_set_position(int level, int x, int y, int dir);

/* Collect source-ordered DM2 magic-map cells and bounded tile-summary words.
 * For a committed SKSAVE owner, only source-backed empty-chain classes 0, 1,
 * 2, 5, 6, and 7 are eligible, and only when its saved tile matches the
 * mounted tile and its own c_map root is OBJECT_END_MARKER. The caller
 * supplies the pose and map-pan offsets consumed by guidraw_29ee_1946. This
 * does not claim that every cell has a full summary or that chip pixels were
 * drawn. */
int dm2_v1_runtime_collect_magic_map_grid(
    int16_t party_x, int16_t party_y, int16_t party_map, int16_t heading,
    int16_t pixel_offset_x, int16_t pixel_offset_y,
    DM2_V1_RuntimeMagicMapGridReceipt *out_receipt);

typedef struct DM2_V1_RuntimeMusicMapReceipt {
    int valid;
    int map_index;
    int selected_track;
    int source_songlist_verified;
    /* A mounted File_header map is not a restored gameplay session.  Keep
     * this explicit so a map-default cue cannot be mistaken for a permitted
     * startup/menu cue before DM2_GAME_LOAD has installed party ownership. */
    int blocked_no_session;
    int queue_result;
    int source_stream_resolved;
    int playback_started;
} DM2_V1_RuntimeMusicMapReceipt;

/* Source: SKULLWIN/c_sound.cpp DM2_GET_MUSIC_INDEX_FROM_MODLIST and
 * dm2data.cpp tblMusicsMap. A selected track is not audible playback. */
int dm2_v1_runtime_last_music_map_receipt(
    DM2_V1_RuntimeMusicMapReceipt *out_receipt);

/* ── Projectile drain (Phase 5) ──────────────────────────────────────
 * dm2_v1_runtime_get_projectile_drain — returns the per-tick drain cache
 * populated by dm2_v1_runtime_tick().  M11 game view calls this each
 * render frame to draw DM2 projectiles (fireballs / lightning / arrows)
 * in the V1 viewport.
 *
 * Source: skproject/SKULLWIN/c_render.cpp — projectile draw dispatch */
#include "dm2_v1_projectile_pc34_compat.h"  /* DM2_V1_DrainedProjectile */
int  dm2_v1_runtime_get_projectile_drain(DM2_V1_DrainedProjectile **out_list);

/* ── Viewport rendering ─────────────────────────────────────────────── */

/* dm2_v1_runtime_render_frame — render DM2 V1 viewport frame.
 * This is the base V1 discrete renderer (no smooth interpolation).
 * Used by dm2_v2_runtime_render_frame as the base render target.
 *
 * Source: SKULL.ASM T560 — viewport frame rendering
 *         SKULL.ASM T600 — outdoor rendering
 */
int dm2_v1_runtime_render_frame(int party_dir, int party_x, int party_y,
                                  uint8_t *framebuffer, int fb_stride,
                                  int view_w, int view_h);

void dm2_v1_runtime_note_startup_frame_consumption(
    int title_gdat_blits, int menu_gdat_blits);
int dm2_v1_runtime_last_frame_ownership(
    DM2_V1_RuntimeFrameOwnershipReceipt *out_receipt);

/* Owned copy of the successful creature blits for one accepted frame. */
typedef struct {
    uint64_t generation;
    int count;
    int map, x, y, direction;
    DM2_V1_CreatureAssetBlit blits[DM2_MAX_CREATURES_PER_SQ];
} DM2_V1_RuntimeCreatureBlits;

int dm2_v1_runtime_last_creature_blits(DM2_V1_RuntimeCreatureBlits *out);
int dm2_v1_runtime_last_m11_frame_receipt(
    DM2_V1_ViewportM11FrameReceipt *out_receipt);
/* Copy one panel command from the last consumed M11 door plan. The caller
 * owns the returned allocation. Only command.pixels points into this copy;
 * raw GDAT material_source_bytes is cleared, so this is not a V1 draw plan.
 * Call in the same render transaction, before the next runtime frame. */
typedef struct DM2_V1_RuntimeDoorPanelCopy {
    uint32_t frame_door_plan_hash;
    uint32_t frame_map_load_token;
    size_t pixel_count;
    DM2_V1_GdatDoorOverlayM11Command command;
    uint8_t pixels[];
} DM2_V1_RuntimeDoorPanelCopy;
DM2_V1_RuntimeDoorPanelCopy *
dm2_v1_runtime_copy_last_door_panel_command(
    const DM2_V1_ViewportM11FrameReceipt *expected_frame,
    unsigned command_index);
/* Copy any consumed door overlay command in the same accepted frame. */
DM2_V1_RuntimeDoorPanelCopy *
dm2_v1_runtime_copy_last_door_overlay_command(
    const DM2_V1_ViewportM11FrameReceipt *expected_frame,
    unsigned command_index);
void dm2_v1_runtime_free_door_panel_copy(
    DM2_V1_RuntimeDoorPanelCopy *copy);
/* Copy a wall panel only when its cell was consumed by the expected accepted
 * M11 frame. The copy owns its decoded pixels; source GDAT bytes are cleared.
 * Source crop, destination rectangle and mirror state remain frame evidence,
 * not a proven 3D UV mapping. */
typedef struct DM2_V1_RuntimeWallPanelCopy {
    uint32_t frame_wall_plan_hash;
    uint32_t frame_map_load_token;
    size_t pixel_count;
    DM2_V1_GdatWallM11Command command;
    uint8_t pixels[];
} DM2_V1_RuntimeWallPanelCopy;
DM2_V1_RuntimeWallPanelCopy *
dm2_v1_runtime_copy_last_wall_panel_command(
    const DM2_V1_ViewportM11FrameReceipt *expected_frame,
    unsigned skproject_cell);
void dm2_v1_runtime_free_wall_panel_copy(
    DM2_V1_RuntimeWallPanelCopy *copy);
/* Validate the selected panel against the current accepted frame without
 * allocating or returning borrowed source pixels. The command keeps its
 * source metadata and local palette, with both data pointers cleared. */
typedef struct DM2_V1_RuntimeWallPanelIdentity {
    uint64_t frame_generation;
    uint32_t frame_wall_plan_hash, frame_map_load_token, frame_palette_hash;
    size_t pixel_count;
    DM2_V1_GdatWallM11Command command;
} DM2_V1_RuntimeWallPanelIdentity;
int dm2_v1_runtime_last_wall_panel_identity(
    const DM2_V1_ViewportM11FrameReceipt *expected_frame,
    unsigned skproject_cell, DM2_V1_RuntimeWallPanelIdentity *out);
/* Read the current source-derived c_light receipt before the next frame
 * refresh. Intended for transaction checks and debug evidence. */
int dm2_v1_runtime_current_c_light_receipt(
    DM2_V1_CLightM11Receipt *out_receipt);

/* Resolve a dungeon viewport click through the renderer-owned c_rwbb list.
 * This is the DM2 CLICK_VWPT boundary from c_events.cpp:1404.  It never
 * treats the host viewport rectangle as a hit target; a click is accepted
 * only when the last source-owned frame published a matching target. */
typedef struct DM2_V1_RuntimeViewportClickReceipt {
    int valid;
    int accepted;
    int target_index;
    int target_kind;
    int object_id;
    int view_slot;
    int orientation;
    int map_x;
    int map_y;
    DM2_V1_ViewportRect rect;
} DM2_V1_RuntimeViewportClickReceipt;

int dm2_v1_runtime_route_viewport_click(
    int screen_x, int screen_y,
    DM2_V1_RuntimeViewportClickReceipt *out_receipt);

/* Source center-hit push/pull mode.  The preview accepts only the live
 * front-creature target from the last authenticated M11 frame. */
int dm2_v1_runtime_arm_push_pull_target(int target_index);
int dm2_v1_runtime_update_push_pull_pointer(int screen_x, int screen_y);
/* Whether a pointer position lies in the dungeon view. */
int dm2_v1_runtime_push_pull_in_view(int screen_x, int screen_y);
int dm2_v1_runtime_push_pull_active(void);
int dm2_v1_runtime_push_pull_has_selected_arrow(void);
int dm2_v1_runtime_push_pull_selected_arrow(void);
/* Commit the currently armed DM2 PC push/pull arrow as a source-ordered
 * lift, party move, creature relocation and squad turn transaction. */
int dm2_v1_runtime_commit_push_pull(void);
void dm2_v1_runtime_cancel_push_pull(void);

int dm2_v1_runtime_press_door_button(int target_index);

typedef struct DM2_V1_RuntimeMacFloorPickupReceipt {
    int valid;
    int accepted;
    int target_index;
    int object_id;
    int map;
    int x;
    int y;
} DM2_V1_RuntimeMacFloorPickupReceipt;

int dm2_v1_runtime_pickup_mac_floor_target(
    int target_index, DM2_V1_RuntimeMacFloorPickupReceipt *out_receipt);

int dm2_v1_runtime_pickup_floor_target(
    int target_index, DM2_V1_RuntimeMacFloorPickupReceipt *out_receipt);

/* CODE(8) held-hand event 0x50: place into one of the four source floor
 * cells selected by the retail Mac RAW4 0x2f8..0x2fb rectangles. */
int dm2_v1_runtime_place_hand_on_floor(int screen_x, int screen_y);
/* A held item must not take the rectangle fallback over a source DB9 chest
 * hit; SKWINSPX v4 skcore.cpp::_32cb_03a6 owns that interaction. */
int dm2_v1_runtime_floor_object_is_chest(uint16_t object);
/* SPX v4 _32cb_03a6 floor chest: 1 handled, 0 not a chest owner,
 * -1 rejected, -2 held item falls through to a floor cell. */
int dm2_v1_runtime_click_floor_chest(int target_index);
/* Whether the floor click routed last lies on the part of a chest that opens
 * it (the lid of a closed one) or reaches into it (the inside of an open one). */
int dm2_v1_runtime_floor_click_hits_chest_opening(void);

typedef struct DM2_V1_RuntimeMacWallButtonReceipt {
    int valid;
    int accepted;
    int column;
    int source_target_index;
    int view_slot;
    int map;
    int x;
    int y;
    int actuators_seen;
    int doors_mutated;
    int blocked_incomplete_chain;
    int source_actuator_type;
    int source_local_action;
    int blocked_unsupported_source_type;
    int local_actuator_list_rotated;
    int shop_stock_direction;
    uint32_t source_receipt_hash;
} DM2_V1_RuntimeMacWallButtonReceipt;

/* Consume a native Mac left/centre/right wall-button action only when the
 * last authenticated viewport frame supplied the matching c_rwbb target and
 * the source-owned wall chain admits the corresponding Mac action. */
int dm2_v1_runtime_activate_mac_wall_button(
    int column, DM2_V1_RuntimeMacWallButtonReceipt *out_receipt);
int dm2_v1_runtime_activate_mac_wall_target(
    int target_index, int pointer_y,
    DM2_V1_RuntimeMacWallButtonReceipt *out_receipt);
int dm2_v1_runtime_mac_shop_click_direction(int target_index, int pointer_y);
uint32_t dm2_v1_runtime_frame_presentation_state_hash(
    uint32_t scene_light_hash, uint16_t ambient_light,
    uint32_t c_light_receipt_hash, uint32_t c_light_source_state_hash,
    uint8_t c_light_level, int c_light_consumed,
    int weather_graphicsset_bound, uint8_t weather_graphicsset,
    uint32_t weather_source_receipt_hash,
    uint32_t weather_destination_receipt_hash,
    uint32_t weather_material_hash);
uint32_t dm2_v1_runtime_g1_scene_map_token(int level, int graphicsset,
                                            int outdoor);
int dm2_v1_runtime_graphicsset_scene_receipt(
    DM2_V1_RuntimeGraphicsSetSceneReceipt *out_receipt);
void dm2_v1_runtime_set_viewport_asset_provider(
    DM2_V1_ViewportAssetFetch fetch,
    void *user);
int dm2_v1_runtime_set_map_wall_gfx_list(const uint8_t *wall_gfx_list,
                                         int wall_gfx_count);
int dm2_v1_runtime_last_asset_floor_ceiling_count(void);
int dm2_v1_runtime_last_fallback_floor_ceiling_count(void);
int dm2_v1_runtime_last_asset_wall_count(void);
int dm2_v1_runtime_last_fallback_wall_count(void);
int dm2_v1_runtime_last_asset_door_panel_count(void);
int dm2_v1_runtime_last_asset_door_overlay_count(void);
int dm2_v1_runtime_last_asset_door_frame_count(void);
int dm2_v1_runtime_last_asset_door_button_count(void);
int dm2_v1_runtime_last_fallback_door_count(void);
typedef struct DM2_V1_RuntimeDoorRenderReceipt {
    int valid;
    int view_square;
    int skproject_cell;
    int door_record_type;
    int door_gfx_index;
    int door_gfx_admitted;
    int door_opening_dir;
    int ornament_index;
    int door_ornate_gfx_index;
    int door_button;
    int door_button_state;
    int door_state;
    int door_open_pct;
    int panel_gdat_index;
    int ornate_gdat_index;
    int destroyed_mask_gdat_index;
    int frame_gdat_index;
    int side_frame_gdat_index[2];
    int side_frame_graphicsset_field[2];
    int side_frame_rect_number[2];
    int side_frame_mirror_flip[2];
    int side_frame_offset_x[2];
    int side_frame_offset_y[2];
    int button_gdat_index;
    int button_source_kind; /* 1=default door button, 2=wall-gfx button */
    int wall_button_index;
    int wall_button_field;
    int panel_blit_ready;
    int ornate_blit_ready;
    int destroyed_mask_blit_ready;
    int frame_blit_ready;
    int button_blit_ready;
    int skproject_material_expected_count;
    int skproject_material_ready_count;
    int skproject_material_drawn_count;
    int skproject_material_chain_ready;
    int skproject_material_chain_drawn;
    uint32_t skproject_material_chain_hash;
    int panel_asset_drawn;
    int ornate_asset_drawn;
    int destroyed_mask_asset_drawn;
    int frame_asset_drawn;
    int button_asset_drawn;
    int panel_asset_src_w;
    int panel_asset_src_h;
    int panel_asset_src_stride;
    int ornate_asset_src_w;
    int ornate_asset_src_h;
    int ornate_asset_src_stride;
    int destroyed_mask_asset_src_w;
    int destroyed_mask_asset_src_h;
    int destroyed_mask_asset_src_stride;
    int frame_asset_src_w;
    int frame_asset_src_h;
    int frame_asset_src_stride;
    int button_asset_src_w;
    int button_asset_src_h;
    int button_asset_src_stride;
    DM2_V1_ViewportRect panel_rect;
    DM2_V1_ViewportRect panel_visible_rect;
    DM2_V1_ViewportRect overlay_rect;
    DM2_V1_ViewportRect frame_rect;
    DM2_V1_ViewportRect button_rect;
    DM2_V1_ViewportRect panel_asset_dst_rect;
    DM2_V1_ViewportRect ornate_asset_dst_rect;
    DM2_V1_ViewportRect destroyed_mask_asset_dst_rect;
    DM2_V1_ViewportRect frame_asset_dst_rect;
    DM2_V1_ViewportRect button_asset_dst_rect;
} DM2_V1_RuntimeDoorRenderReceipt;

typedef enum { DM2_V1_RUNTIME_CORPUS_IMPORT_NONE = 0,
               DM2_V1_RUNTIME_CORPUS_IMPORT_OK,
               DM2_V1_RUNTIME_CORPUS_IMPORT_UNAVAILABLE,
               DM2_V1_RUNTIME_CORPUS_IMPORT_REJECTED } DM2_V1_RuntimeCorpusImportResult;
typedef struct {
    DM2_V1_RuntimeCorpusImportResult result;
    int restored;
    int candidate_kind;
    size_t selected_payload_size;
    uint32_t selected_payload_hash;
    /* Complete SKSave-file identity from the scanner receipt. Runtime restore
     * rechecks this before it reads any payload bytes. */
    uint32_t selected_source_file_hash;
    int rejected_original_candidate;
    char selected_path[256];
} DM2_V1_RuntimeCorpusImportReceipt;

/* Original-save-only GAME_LOAD handoff.  The caller must select a row from
 * dm2_v1_original_save_state_corpus_probe(); this receipt rescans the corpus
 * and admits that exact decoded row only.  It deliberately has no
 * first-importable or Firestaff-session fallback. */
typedef struct {
    DM2_V1_RuntimeCorpusImportReceipt runtime_import;
    int corpus_complete;
    int selected_state_admitted;
    uint16_t original_candidate_count;
    uint16_t parsed_candidate_count;
    uint32_t corpus_hash;
    uint32_t selected_state_hash;
    int selected_raw_dungeon_layout_valid;
    uint8_t selected_raw_dungeon_map_count;
    uint16_t selected_raw_db_record_counts[DM2_ORIGINAL_SAVE_RAW_DB_POOL_COUNT];
    uint32_t selected_raw_dungeon_prefix_hash;
    uint32_t selected_raw_map_data_hash;
} DM2_V1_RuntimeOriginalCorpusImportReceipt;

/* Source-owned raw-SKSave dungeon handoff carried from GAME_LOAD into the
 * first runtime frame. Its map receipt proves the resumed map's c_map to
 * c_record address ownership without inventing a PC G1 extension or exposing
 * mutable record fields. */
typedef struct {
    int valid;
    int first_frame_consumed;
    uint8_t map_count;
    uint16_t db_record_counts[DM2_RAW_SKSAVE_DB_POOL_COUNT];
    size_t dungeon_byte_count;
    uint32_t prefix_hash;
    uint32_t map_data_hash;
    uint16_t party_level;
    uint16_t party_x;
    uint16_t party_y;
    uint8_t party_dir;
    int map_scene_valid;
    uint16_t map_scene_thing_bearing_tile_count;
    uint16_t map_scene_addressable_root_count;
    uint16_t map_scene_root_count_by_type[16];
    uint32_t map_scene_map_data_hash;
    uint32_t map_scene_terrain_hash;
    uint32_t map_scene_object_record_hash;
} DM2_V1_RuntimeRawSaveHandoffReceipt;
int dm2_v1_runtime_last_raw_sksave_handoff_receipt(
    DM2_V1_RuntimeRawSaveHandoffReceipt *out_receipt);
int dm2_v1_runtime_last_door_render_receipt(
    DM2_V1_RuntimeDoorRenderReceipt *out_receipt);
int dm2_v1_runtime_last_asset_item_count(void);
int dm2_v1_runtime_last_fallback_item_count(void);
int dm2_v1_runtime_last_asset_carried_item_count(void);
int dm2_v1_runtime_last_fallback_carried_item_count(void);
typedef struct DM2_V1_RuntimeItemRenderReceipt {
    int valid;
    int source_kind;       /* 1=floor item, 2=creature possession, 3=carried */
    int item_index;
    uint16_t object_id;
    int source_static_object_draw_slot;
    int source_static_object_record_ordinal;
    int item_category;
    int item_type;
    int frame_index;
    int render_frame;
    int direction;
    int depth;
    int center_x;
    int center_y;
    int gdat_index;
    int draw_order;
    int flip_mirror;
    int asset_blit_ready;
    /* Source-required DM2 paths fail closed, so this is zero when the map
     * chip is missing as well as when an original GDAT chip was drawn. */
    int fallback_drawn;
    int asset_src_w;
    int asset_src_h;
    int asset_src_stride;
    int asset_frame_count;
    int atlas_frame_x;
    int atlas_frame_y;
    int atlas_frame_w;
    int atlas_frame_h;
    DM2_V1_ViewportRect asset_dst_rect;
} DM2_V1_RuntimeItemRenderReceipt;
int dm2_v1_runtime_last_item_render_receipt(
    DM2_V1_RuntimeItemRenderReceipt *out_receipt);
int dm2_v1_runtime_last_item_material_trace_count(void);
int dm2_v1_runtime_last_item_material_trace(
    int index, DM2_V1_ViewportItemMaterialTrace *out_trace);
/* Metadata-only copy of the last frame's source HUD plan for --debug.
 * Pixel buffers and source archive pointers are deliberately not retained. */
typedef struct {
    int consumed;
    int kind;
    int gdat_category;
    int gdat_index;
    int gdat_field;
    int viewport_gdat_index;
    int width;
    int height;
    uint16_t destination_rect_id;
    uint8_t source_state_flags;
    uint8_t source_transparency_key;
    uint8_t animation_direction;
    uint8_t animation_frame;
    DM2_V1_ViewportRect destination;
    uint32_t destination_table_hash;
    uint32_t raw_hash;
    uint32_t decoded_hash;
    uint32_t palette_hash;
} DM2_V1_RuntimeHudMaterialTrace;
int dm2_v1_runtime_last_hud_material_trace_count(void);
int dm2_v1_runtime_last_hud_material_trace(
    int index, DM2_V1_RuntimeHudMaterialTrace *out_trace);
/* Snapshot of the party data bound to the most recently rendered HUD frame. */
int dm2_v1_runtime_last_hud_party_state(
    DM2_V1_HudPartyState *out_party);
typedef struct DM2_V1_RuntimeCreatureRenderReceipt {
    int valid;
    int instance_id;
    int thing_handle;
    int source_kind;       /* 1=live CCM instance, 2=DB4 dungeon record */
    int creature_type;
    int frame_index;
    /* DB4 Creature::b5/w8/w10 copied from the source record.  These fields
     * document the cursor owner; they are not a claim that the unbound live
     * CAII animation loop has been published. */
    int source_info_slot;
    int source_animation_sequence;
    int source_animation_info;
    int source_animation_0958_valid;
    int source_animation_0958_frame_bit14;
    int source_animation_0958_blocked_caii;
    int source_animation_0958_query_index;
    uint32_t source_animation_0958_blended_value;
    int direction;
    int hp_pct;
    int ccm_primary_state;
    int ccm_secondary_state;
    int attack_cooldown;
    int frame_source;      /* 0=walk/tick, 1=cooldown, 2=attack state */
    uint32_t animation_tick;
    uint32_t render_revision;
    int map_x;
    int map_y;
    int screen_x;
    int screen_y;
    int depth;
    int gdat_index;
    int draw_order;
    int asset_blit_ready;
    int fallback_drawn;
    int asset_src_w;
    int asset_src_h;
    int asset_src_stride;
    int asset_frame_count;
    int requested_frame_index;
    int party_direction;
    int relative_direction;
    int atlas_frame_index;
    int atlas_frame_x;
    int atlas_frame_y;
    int atlas_frame_w;
    int atlas_frame_h;
    int render_frame;
    DM2_V1_ViewportRect asset_dst_rect;
} DM2_V1_RuntimeCreatureRenderReceipt;
int dm2_v1_runtime_last_creature_render_receipt(
    DM2_V1_RuntimeCreatureRenderReceipt *out_receipt);
int dm2_v1_runtime_last_asset_creature_count(void);
int dm2_v1_runtime_last_fallback_creature_count(void);
int dm2_v1_runtime_last_asset_creature_possession_item_count(void);
int dm2_v1_runtime_last_fallback_creature_possession_item_count(void);
/* Source-owned WIELD death/drop receipt for the last live attack route. */
int dm2_v1_runtime_last_wield_death_drop_count(void);
int dm2_v1_runtime_last_wield_death_drop_iterations(void);
int dm2_v1_runtime_last_wield_death_drop_alloc_failures(void);
int dm2_v1_runtime_last_wield_death_drop_first_itemspec(void);
int dm2_v1_runtime_last_wield_death_drop_first_db(void);
int dm2_v1_runtime_last_wield_death_drop_alloc_free_records(void);
int dm2_v1_runtime_last_wield_death_deallocated(void);
int dm2_v1_runtime_last_asset_projectile_count(void);
int dm2_v1_runtime_last_fallback_projectile_count(void);
typedef struct DM2_V1_RuntimeProjectileRenderReceipt {
    int valid;
    int projectile_index;
    int projectile_category;
    int projectile_type;
    int frame_index;
    int render_frame;
    int direction;
    int object_direction;
    int frame_class;
    int render_kind;
    int depth;
    int center_x;
    int center_y;
    int gdat_index;
    int draw_order;
    int flip_mirror;
    int cloud_flip_from_seed;
    int asset_blit_ready;
    /* Source-required DM2 paths fail closed, so this is zero when the map
     * chip is missing as well as when an original GDAT chip was drawn. */
    int fallback_drawn;
    int asset_src_w;
    int asset_src_h;
    int asset_src_stride;
    int asset_frame_count;
    int atlas_frame_x;
    int atlas_frame_y;
    int atlas_frame_w;
    int atlas_frame_h;
    DM2_V1_ViewportRect asset_dst_rect;
    uint32_t random_seed_before;
    uint32_t random_seed_after;
} DM2_V1_RuntimeProjectileRenderReceipt;
int dm2_v1_runtime_last_projectile_render_receipt(
    DM2_V1_RuntimeProjectileRenderReceipt *out_receipt);

/* Source-owned DB14 -> DB4 impact receipt.  This is gameplay evidence, not
 * renderer state: it is set only after the authenticated STEP_MISSILE owner
 * resolves a destination creature and runs ATTACK_CREATURE. */
typedef struct DM2_V1_RuntimeMissileImpactReceipt {
    uint64_t sequence;
    int valid;
    int destination_hit;
    int attack_completed;
    int hp_applied;
    int hp_after;
    int16_t missile_record;
    int16_t creature_record;
    int creature_type;
    int missile_consumed;
    int damage_amount;
    int damage_attack_completed;
    int damage_hp_word_after;
    int damage_rescheduled;
} DM2_V1_RuntimeMissileImpactReceipt;
int dm2_v1_runtime_last_missile_impact_receipt(
    DM2_V1_RuntimeMissileImpactReceipt *out_receipt);

typedef struct {
    int valid;
    int no_draw;
    DM2_V1_G1FlyingItemSourceReceipt source;
    uint32_t raw_gfx256_hash;
    uint32_t raw_gfx256_receipt_hash;
    uint32_t palette_hash;
    uint32_t raw4_hash;
    uint32_t raw4_receipt_hash;
    uint32_t timer_receipt_hash;
    uint32_t identity_hash;
} DM2_V1_RuntimeFlyingItemReceipt;

/* Source-owned DB14 viewport admission. This enriches an already complete
 * timer/GDAT receipt with the SKWIN selector and table geometry, but remains
 * explicitly incapable of supplying an image field or pixels. */
typedef struct {
    int valid;
    int no_draw;
    uint32_t session_identity;
    uint32_t map_load_token;
    uint32_t timer_receipt_hash;
    uint32_t gdat_identity_hash;
    uint32_t selector_identity_hash;
    uint32_t geometry_identity_hash;
    uint32_t identity_hash;
} DM2_V1_RuntimeFlyingItemViewportEvidence;

/* The decoded DB14 material cannot become a frame by itself. This plan joins
 * it to the live timer/session/map and selector/table identities, while
 * remaining explicitly no-draw until an original frame consumer is proven. */
typedef struct {
    int valid;
    int no_draw;
    uint32_t session_identity;
    uint32_t map_load_token;
    uint32_t timer_receipt_hash;
    uint32_t selector_identity_hash;
    uint32_t vb30_identity_hash;
    uint32_t geometry_identity_hash;
    uint32_t material_identity_hash;
    uint32_t raw_gfx256_hash;
    uint32_t raw_gfx256_receipt_hash;
    uint32_t decoded_pixels_hash;
    uint32_t palette_hash;
    uint32_t identity_hash;
} DM2_V1_RuntimeFlyingItemDecodedMaterialPlan;

/* c_gui_vp.cpp:4320-4417 orders PUT_DOWN_ITEM, creature summary, then
 * DRAW_FLYING_ITEM. This DM2-owned M11-boundary receipt rechecks the actual
 * indexed IMG3 bytes and local palette, but never exposes a framebuffer or
 * invents the still-unproven destination transform. */
typedef struct {
    int valid;
    int no_draw;
    uint8_t source_order;
    uint8_t follows_static_and_creature;
    uint8_t indexed_bytes_consumed;
    uint8_t orientation_unapplied;
    uint16_t clip_rect_id;
    uint8_t flip_flags;
    uint16_t width;
    uint16_t height;
    DM2_ImageFormat format;
    int16_t source_offset_x;
    int16_t source_offset_y;
    uint32_t offset_receipt_hash;
    uint32_t delivery_identity_hash;
    uint32_t decoded_material_identity_hash;
    uint32_t indexed_pixels_hash;
    uint32_t palette_hash;
    uint32_t identity_hash;
} DM2_V1_Dm2FlyingItemM11MaterialConsumerReceipt;

typedef struct {
    int valid;
    int no_draw;
    uint16_t clip_rect_id;
    DM2_V1_InterfaceRect clip_rect;
    int16_t source_offset_x;
    int16_t source_offset_y;
    uint8_t flip_flags;
    uint8_t orientation_unapplied;
    uint32_t raw4_hash;
    uint32_t raw4_receipt_hash;
    uint32_t offset_receipt_hash;
    uint32_t consumer_identity_hash;
    uint32_t identity_hash;
} DM2_V1_Dm2FlyingItemDestinationReceipt;

typedef struct {
    int valid;
    int no_draw;
    uint16_t scale_x;
    uint16_t scale_y;
    uint8_t blitmode;
    DM2_V1_InterfaceRect clip_rect;
    int16_t source_offset_x;
    int16_t source_offset_y;
    uint32_t destination_identity_hash;
    uint32_t material_identity_hash;
    uint32_t identity_hash;
} DM2_V1_Dm2FlyingItemPicstTransformReceipt;

/* Separate M11 delivery plan for SKWIN DRAW_FLYING_ITEM. It transports source
 * identities only; a later original pixel decoder must explicitly unlock any
 * raster work. It never aliases the older projectile/map-chip plan. */
typedef struct {
    int valid;
    int no_draw;
    int pixel_decoder_ready;
    int m11_delivery_ready;
    uint16_t missile_object_id;
    uint8_t category;
    uint8_t item_type;
    uint8_t image_field;
    uint8_t flip_flags;
    uint8_t cell_pos;
    uint8_t position_5x5;
    uint16_t clip_rect_id;
    uint16_t stretch_factor64;
    uint32_t raw_gfx256_hash;
    uint32_t raw_gfx256_receipt_hash;
    uint32_t palette_hash;
    uint32_t raw4_hash;
    uint32_t raw4_receipt_hash;
    uint32_t timer_receipt_hash;
    uint32_t viewport_evidence_hash;
    uint32_t viewport_session_identity;
    uint32_t viewport_map_load_token;
    uint32_t identity_hash;
} DM2_V1_FlyingItemM11DeliveryPlan;

/* Separate DB5/DB9 DRAW_STATIC_OBJECT delivery plan. It is intentionally a
 * source receipt, not a decoded sprite or a map-chip/F9 compatibility path. */
typedef struct {
    int valid;
    int no_draw;
    int pixel_decoder_ready;
    int m11_delivery_ready;
    uint32_t session_identity;
    uint16_t object_id;
    uint8_t category;
    uint8_t item_type;
    uint8_t image_field;
    uint8_t direction;
    uint8_t container_open;
    uint16_t image_offset;
    int source_cell;
    int source_pass;
    int position_5x5;
    uint16_t clip_rect_id;
    int stretch_factor64;
    int flip_mirror;
    /* Source-owned 5x5 visibility mask and record-list ordinal carried into M11.
     * A zero mask or ordinal keeps the delivery plan no-draw/fail-closed. */
    uint32_t visibility_mask_5x5;
    uint16_t record_list_ordinal;
    uint32_t selector_identity_hash;
    uint32_t raw_gfx256_hash;
    uint32_t raw_gfx256_receipt_hash;
    uint32_t palette_hash;
    uint32_t raw4_hash;
    uint32_t raw4_receipt_hash;
    uint32_t rect14_row_hash;
    uint32_t rect14_placement_hash;
    uint32_t identity_hash;
} DM2_V1_StaticObjectM11DeliveryPlan;

/* DM2-owned M11 composition gate.  This binds already-admitted GDAT plans
 * into one source order, but deliberately cannot authorize pixel decoding or
 * a framebuffer blit.  The caller supplies the active session/data epoch;
 * every member receipt is folded into the immutable composition identity. */
typedef struct {
    int valid;
    int no_draw;
    int pixel_decoder_ready;
    int m11_delivery_ready;
    uint32_t session_identity;
    uint32_t data_epoch;
    uint32_t scene_command_hash;
    uint32_t scene_light_receipt_hash;
    uint32_t c_light_receipt_hash;
    uint32_t wall_command_hash;
    uint32_t door_command_hash;
    uint32_t weather_receipt_hash;
    uint32_t static_object_identity_hash;
    uint32_t flying_item_identity_hash;
    uint32_t ordered_member_hash;
    uint32_t identity_hash;
    DM2_V1_ViewportSurfaceSnapshot surface_before;
    DM2_V1_ViewportSurfaceSnapshot surface_after;
    uint32_t surface_generation_hash;
} DM2_V1_Dm2ViewportM11CompositionReceipt;

typedef struct {
    int valid;
    int no_draw;
    DM2_V1_Dm2ViewportM11CompositionReceipt composition;
    DM2_V1_Dm2FlyingItemM11MaterialConsumerReceipt flying_item_material;
    uint32_t identity_hash;
} DM2_V1_Dm2ViewportM11MaterialCompositionReceipt;

/* Live-session owner for the source plans admitted by the DM2 composition
 * gate.  These pointers borrow runtime-owned G1/GDAT receipts only for the
 * call; no copy becomes a drawable surface. */
typedef struct {
    const DM2_V1_GdatSceneM11CommandPlan *scene;
    const DM2_V1_GdatSceneLightM11Receipt *scene_light;
    const DM2_V1_CLightM11Receipt *c_light;
    const DM2_V1_GdatWallM11CommandPlan *wall;
    const DM2_V1_GdatDoorOverlayM11CommandPlan *door;
    const DM2_V1_OutdoorWeatherM11Receipt *weather;
    const DM2_V1_StaticObjectM11DeliveryPlan *static_object;
    const DM2_V1_FlyingItemM11DeliveryPlan *flying_item;
} DM2_V1_Dm2ViewportM11LivePlanSet;

typedef struct {
    int valid;
    int no_draw;
    uint8_t graphicsset;
    uint8_t outdoor;
    uint16_t level;
    uint32_t session_identity;
    uint32_t map_load_token;
    DM2_V1_Dm2ViewportM11CompositionReceipt composition;
} DM2_V1_Dm2ViewportM11LiveCompositionReceipt;

uint32_t dm2_v1_runtime_dm2_viewport_session_identity(
    const DM2_V1_SessionState *session);
int dm2_v1_runtime_enumerate_dm2_viewport_m11_live_plans(
    const DM2_V1_SessionState *session, uint8_t graphicsset,
    const DM2_V1_Dm2ViewportM11LivePlanSet *plans,
    DM2_V1_Dm2ViewportM11LiveCompositionReceipt *out_receipt,
    const DM2_V1_ViewportState *owner);
int dm2_v1_runtime_dm2_viewport_m11_live_composition_matches(
    const DM2_V1_Dm2ViewportM11LiveCompositionReceipt *receipt,
    const DM2_V1_SessionState *session, uint8_t graphicsset,
    const DM2_V1_Dm2ViewportM11LivePlanSet *plans,
    const DM2_V1_ViewportState *owner);

int dm2_v1_runtime_build_dm2_viewport_m11_composition(
    const DM2_V1_GdatSceneM11CommandPlan *scene,
    const DM2_V1_GdatSceneLightM11Receipt *scene_light,
    const DM2_V1_CLightM11Receipt *c_light,
    const DM2_V1_GdatWallM11CommandPlan *wall,
    const DM2_V1_GdatDoorOverlayM11CommandPlan *door,
    const DM2_V1_OutdoorWeatherM11Receipt *weather,
    const DM2_V1_StaticObjectM11DeliveryPlan *static_object,
    const DM2_V1_FlyingItemM11DeliveryPlan *flying_item,
    uint32_t session_identity, uint32_t data_epoch,
    DM2_V1_Dm2ViewportM11CompositionReceipt *out_receipt);
int dm2_v1_runtime_dm2_viewport_m11_composition_matches(
    const DM2_V1_Dm2ViewportM11CompositionReceipt *receipt,
    const DM2_V1_GdatSceneM11CommandPlan *scene,
    const DM2_V1_GdatSceneLightM11Receipt *scene_light,
    const DM2_V1_CLightM11Receipt *c_light,
    const DM2_V1_GdatWallM11CommandPlan *wall,
    const DM2_V1_GdatDoorOverlayM11CommandPlan *door,
    const DM2_V1_OutdoorWeatherM11Receipt *weather,
    const DM2_V1_StaticObjectM11DeliveryPlan *static_object,
    const DM2_V1_FlyingItemM11DeliveryPlan *flying_item,
    uint32_t session_identity, uint32_t data_epoch);

int dm2_v1_runtime_last_flying_item_receipt(
    DM2_V1_RuntimeFlyingItemReceipt *out_receipt);
int dm2_v1_runtime_flying_item_viewport_evidence(
    const DM2_V1_RuntimeFlyingItemReceipt *material,
    const DM2_V1_G1FlyingItemSelectorReceipt *selector,
    const DM2_V1_G1FlyingItemGeometryReceipt *geometry,
    uint32_t session_identity, uint32_t map_load_token,
    DM2_V1_RuntimeFlyingItemViewportEvidence *out_evidence);
int dm2_v1_runtime_flying_item_decoded_material_plan(
    const DM2_V1_RuntimeFlyingItemReceipt *timer_receipt,
    const DM2_V1_G1FlyingItemSelectorReceipt *selector,
    const DM2_V1_G1FlyingItemVb30Receipt *vb30,
    const DM2_V1_G1FlyingItemGeometryReceipt *geometry,
    const DM2_V1_G1FlyingItemDecodedMaterialReceipt *material,
    uint32_t session_identity, uint32_t map_load_token,
    DM2_V1_RuntimeFlyingItemDecodedMaterialPlan *out_plan);
int dm2_v1_runtime_flying_item_decoded_material_plan_matches(
    const DM2_V1_RuntimeFlyingItemDecodedMaterialPlan *plan,
    const DM2_V1_RuntimeFlyingItemReceipt *timer_receipt,
    const DM2_V1_G1FlyingItemSelectorReceipt *selector,
    const DM2_V1_G1FlyingItemVb30Receipt *vb30,
    const DM2_V1_G1FlyingItemGeometryReceipt *geometry,
    const DM2_V1_G1FlyingItemDecodedMaterialReceipt *material,
    uint32_t session_identity, uint32_t map_load_token);
int dm2_v1_runtime_consume_flying_item_decoded_material_for_m11(
    const DM2_V1_AssetLoader *loader,
    const DM2_V1_FlyingItemM11DeliveryPlan *delivery,
    const DM2_V1_RuntimeFlyingItemDecodedMaterialPlan *plan,
    const DM2_V1_G1FlyingItemDecodedMaterialReceipt *material,
    const DM2_V1_G1FlyingItemSourceReceipt *source,
    DM2_V1_Dm2FlyingItemM11MaterialConsumerReceipt *out_receipt);
int dm2_v1_runtime_flying_item_destination_receipt(
    const DM2_V1_Dm2FlyingItemM11MaterialConsumerReceipt *consumer,
    const DM2_V1_G1FlyingItemSourceReceipt *source,
    const DM2_V1_BootExpandedRectReceipt *clip,
    DM2_V1_Dm2FlyingItemDestinationReceipt *out_receipt);
int dm2_v1_runtime_flying_item_picst_transform_receipt(
    const DM2_V1_Dm2FlyingItemDestinationReceipt *destination,
    const DM2_V1_G1FlyingItemDecodedMaterialReceipt *material,
    const DM2_V1_G1FlyingItemSourceReceipt *source,
    DM2_V1_Dm2FlyingItemPicstTransformReceipt *out_receipt);
int dm2_v1_runtime_blit_flying_item_normal_scale_indexed(
    const DM2_V1_AssetLoader *loader,
    const DM2_V1_Dm2FlyingItemM11MaterialConsumerReceipt *consumer,
    const DM2_V1_Dm2FlyingItemDestinationReceipt *destination,
    const DM2_V1_Dm2FlyingItemPicstTransformReceipt *transform,
    const DM2_V1_G1FlyingItemDecodedMaterialReceipt *material,
    uint8_t *framebuffer, int framebuffer_width, int framebuffer_height,
    int framebuffer_stride);
int dm2_v1_runtime_build_dm2_viewport_m11_material_composition(
    const DM2_V1_Dm2ViewportM11CompositionReceipt *composition,
    const DM2_V1_Dm2FlyingItemM11MaterialConsumerReceipt *flying_item,
    DM2_V1_Dm2ViewportM11MaterialCompositionReceipt *out_receipt);
int dm2_v1_runtime_dm2_viewport_m11_material_composition_matches(
    const DM2_V1_Dm2ViewportM11MaterialCompositionReceipt *receipt,
    const DM2_V1_Dm2ViewportM11CompositionReceipt *composition,
    const DM2_V1_Dm2FlyingItemM11MaterialConsumerReceipt *flying_item);
int dm2_v1_runtime_last_static_object_m11_delivery_plans(
    DM2_V1_StaticObjectM11DeliveryPlan *out_plans, int max_plans,
    int *out_count);
int dm2_v1_viewport_build_flying_item_m11_delivery_plan(
    const DM2_V1_RuntimeFlyingItemReceipt *receipt,
    DM2_V1_FlyingItemM11DeliveryPlan *out_plan);
int dm2_v1_viewport_build_flying_item_m11_delivery_plan_from_viewport_evidence(
    const DM2_V1_RuntimeFlyingItemReceipt *receipt,
    const DM2_V1_RuntimeFlyingItemViewportEvidence *evidence,
    DM2_V1_FlyingItemM11DeliveryPlan *out_plan);
int dm2_v1_viewport_build_static_object_m11_delivery_plan(
    const DM2_V1_G1StaticObjectMaterialReceipt *material,
    const DM2_V1_StaticObjectSourcePlan *source_plan,
    uint32_t session_identity,
    DM2_V1_StaticObjectM11DeliveryPlan *out_plan);
int dm2_v1_viewport_static_object_m11_delivery_plan_matches(
    const DM2_V1_StaticObjectM11DeliveryPlan *plan,
    const DM2_V1_G1StaticObjectMaterialReceipt *material,
    const DM2_V1_StaticObjectSourcePlan *source_plan,
    uint32_t session_identity);
int dm2_v1_runtime_flying_item_timer_receipt(
    const DM2_V1_G1DirectMissileReceipt *missile,
    const DM2_V1_G1FlyingItemSourceReceipt *source,
    const DM2_V1_G1MissileTimerReceipt *timer,
    DM2_V1_RuntimeFlyingItemReceipt *out_receipt);
int dm2_v1_runtime_flying_item_timer_from_session(
    const DM2_V1_SessionState *session,
    const DM2_V1_G1DirectMissileReceipt *missile,
    const DM2_V1_G1FlyingItemSourceReceipt *source,
    DM2_V1_RuntimeFlyingItemReceipt *out_receipt);
int dm2_v1_runtime_admit_flying_item_material(
    const DM2_V1_SessionState *session,
    const DM2_V1_G1DirectMissileReceipt *missile,
    const DM2_V1_G1FlyingItemSourceReceipt *source,
    const DM2_V1_G1FlyingItemMaterialReceipt *material);
int dm2_v1_runtime_flying_item_material_receipt(
    const DM2_V1_RuntimeFlyingItemReceipt *timer_receipt,
    const DM2_V1_G1FlyingItemMaterialReceipt *material,
    DM2_V1_RuntimeFlyingItemReceipt *out_receipt);
int dm2_v1_runtime_last_asset_hud_portrait_count(void);
int dm2_v1_runtime_last_fallback_hud_portrait_count(void);

/* ── Party position accessors ─────────────────────────────────────── */

/* dm2_v1_runtime_get_party_x / _y / _dir — read V1-snapped party state.
 * These return the instant V1 game state (no interpolation).
 * For interpolated V2 state, use dm2_v2_runtime_smooth_query().
 *
 * Source: SKULL.ASM T520 — party position fields
 */
int dm2_v1_runtime_get_party_x(void);
int dm2_v1_runtime_get_party_y(void);
int dm2_v1_runtime_get_party_dir(void);
/* Coherent live pose for read-only V2 scene capture. Returns zero before
 * GAME_LOAD or if the runtime and game-state map owners disagree. */
int dm2_v1_runtime_get_party_pose(int *map, int *x, int *y, int *dir);
int dm2_v1_runtime_get_weather(void);
int dm2_v1_runtime_get_weather_intensity(void);
int dm2_v1_runtime_last_timer_post_load_receipt(
    DM2_V1_RuntimeTimerPostLoadReceipt *out_receipt);
/* DM2-003: DM2-owned source-order timer route.  Every DM2 timer enters
 * the runtime queue here and is dispatched by dm2_v1_proceed_timers
 * (skproject/SKULLWIN/c_tim_proc.cpp DM2_PROCEED_TIMERS) during
 * dm2_v1_runtime_tick; no host-side behavioural substitution. */
DM2_V1_SourceTimerResult dm2_v1_runtime_enqueue_source_timer(
    const DM2_V1_SourceTimer *timer, uint16_t source_index);
DM2_V1_SourceTimerResult dm2_v1_runtime_allocate_source_timer(
    const DM2_V1_SourceTimer *timer, uint16_t *out_source_index);
/* Copy pending timers and their source slots in dispatch order. Returns the
 * number copied, bounded by capacity. Both output arrays must be supplied. */
size_t dm2_v1_runtime_copy_source_timers(DM2_V1_SourceTimer *timers,
                                         uint16_t *indices, size_t capacity);
int dm2_v1_runtime_last_proceed_timers_receipt(
    DM2_V1_ProceedTimersReceipt *out_receipt);
/* DM2-003 follow-up: 1 while a producer-bound type-0x54 weather timer
 * (skproject/SKULLWIN/c_weather.cpp:20-30 DM2_SET_TIMER_WEATHER) is
 * pending in the runtime source queue. */
int dm2_v1_runtime_weather_source_timer_pending(void);
/* True while an active source timer enables skproject ttySeeThruWalls. */
int dm2_v1_runtime_see_thru_walls_active_for_queue(
    const DM2_V1_SourceTimerQueue *queue);
/* DM2-003 follow-up: the source 0x54 weather chain
 * (skproject/SKULLWIN/c_weather.cpp DM2_weather_3df7_0037 +
 * DM2_UPDATE_WEATHER(1)) is session-owned; 1 while the chain runs. */
int dm2_v1_runtime_weather_chain_started(void);
/* Copies the session-owned v1e14xx weather chain state into `out`;
 * returns 0 when the chain is not running or `out` is NULL. */
struct DM2_V1_UpdateWeatherState;
int dm2_v1_runtime_weather_chain_snapshot(
    struct DM2_V1_UpdateWeatherState *out);
/* Source-bound GDAT evidence for DM2_PROCEED_SPELL_FAILURE class 0x30.
 * The image is real GRAPHICS.DAT material, but remains no_draw until the
 * M11 transparent-static-pic consumer owns the destination surface. */
typedef struct {
    int valid;
    int no_draw;
    int source_bound;
    uint8_t category;
    uint8_t entry_index;
    uint8_t image_field;
    uint8_t destination_rect;
    uint16_t width;
    uint16_t height;
    int16_t destination_x;
    int16_t destination_y;
    uint16_t destination_width;
    uint16_t destination_height;
    DM2_ImageFormat format;
    uint32_t decoded_pixels_hash;
    uint32_t palette_hash;
    uint32_t destination_table_hash;
    uint32_t identity_hash;
} DM2_V1_RuntimeSpellFailureGdatReceipt;

/* Records the source spell-failure class from a cast receipt. The original
 * route updates panel globals and a GDAT image, not a host status string;
 * scope/message therefore remain NULL. */
void dm2_v1_runtime_note_spell_cast_apply_receipt(
    const DM2_V1_SpellCastApplyReceipt *a);
int dm2_v1_runtime_last_spell_failure_gdat_receipt(
    DM2_V1_RuntimeSpellFailureGdatReceipt *out_receipt);
const char *dm2_v1_runtime_status_scope(void);
const char *dm2_v1_runtime_status_message(void);
int dm2_v1_runtime_last_spell_failure_class(void);
int dm2_v1_runtime_spell_failure_panel_window(void);
/* DM2_UPDATE_WEATHER(0): advance the weather by one game tick. `out_slots`
 * may be NULL or point to 3 entries that receive the clouds, wet ground and
 * lightning to draw. Returns 0 when no weather is running.
 *
 * Source: SKULLWIN/c_weather.cpp:91-506. */
int dm2_v1_runtime_update_weather_frame(
    DM2_V1_DistantEnvironmentReceipt *out_slots,
    unsigned int *out_slot_count);
/* Test-only helper: replace the session-owned weather chain state so tests
 * can drive deterministic DM2_UPDATE_WEATHER(0) outputs. This declaration is
 * intentionally absent from production builds; the fixture runtime variant is
 * linked only by test_dm2_v1_runtime_weather_frame_slot. */
#if defined(FIRESTAFF_DM2_RUNTIME_TESTING)
typedef struct {
    int resolved, pending, injury, hp_before, hp_after, body_before, body_after;
    int sleeping_after, timer_after, pending_after, injury_after, armor_word;
} DM2_V1_WoundRuntimeTestReceipt;
/* Destructive fixture: seeds pending wounds and clears the current session. */
int dm2_v1_runtime_test_new_game_pending_reset(void);
int dm2_v1_runtime_test_live_wound(int hero_index, int16_t damage,
    uint16_t body_mask, int16_t damage_type, DM2_V1_WoundRuntimeTestReceipt *out);
int dm2_v1_runtime_test_wound(int16_t damage, uint16_t body_mask,
    int16_t damage_type, int sleeping, DM2_V1_WoundRuntimeTestReceipt *out);
struct DM2_V1_UpdateWeatherState;
int dm2_v1_runtime_set_weather_chain_state_for_test(
    const struct DM2_V1_UpdateWeatherState *state);
#endif
/* DM2-003/005 follow-up: 1 once the session-owned DM2-002 record pools
 * validated from the boot dungeon data (lazy, on the first tick). */
int dm2_v1_runtime_record_pools_valid(void);
/* Copies the per-cell DM2_THINK_CREATURE binding receipt into `out`;
 * returns 0 when the binding is not ready or `out` is NULL. */
int dm2_v1_runtime_think_creature_receipt(
    DM2_V1_ThinkCreatureReceipt *out);
/* Source-owned DM2_THINK_CREATURE damage handoff: CAII word@0x14 is
 * transferred to the DB4 HP word before WOUND_CREATURE/death handling. */
typedef struct DM2_V1_RuntimeCreatureDamageReceipt {
    int valid;
    int16_t creature_record;
    int creature_type;
    int pending_damage;
    int hp_before;
    int hp_after;
    int wound_applied;
    int lethal;
    int deallocated;
    int drops_placed;
} DM2_V1_RuntimeCreatureDamageReceipt;
/* Read-only evidence for the most recent source-bound WIELD calculation.
 * A valid receipt is published even for a source miss, so real-media
 * diagnostics can distinguish a target/command rejection from a damage
 * calculation that correctly failed to enter ATTACK_CREATURE. */
typedef struct DM2_V1_RuntimeWieldAttackReceipt {
    int valid;
    int command_admitted;
    int creature_resolved;
    int16_t item_handle;
    int16_t creature_record;
    int16_t command_power;
    int16_t hero_dexterity;
    int16_t hero_strength;
    int16_t hero_skill_level;
    int16_t creature_defense;
    int16_t creature_armor;
    int16_t map_difficulty;
    int16_t party_power_level;
    int calculation_valid;
    int calculation_hit;
    int calculation_miss;
    int calculation_fail_closed;
    int16_t raw_damage;
    int16_t poison_adjustment;
    int16_t final_damage;
    int16_t skill_exp_awarded;
    int skill_exp_applied;
    int hp_applied;
} DM2_V1_RuntimeWieldAttackReceipt;
/* Read-only DB4 provenance used by real-media combat fixtures and the live
 * inspector.  It exposes source words without granting mutation rights. */
typedef struct DM2_V1_RuntimeCreatureRecordReceipt {
    int valid;
    int16_t record_handle;
    int creature_type;
    uint16_t record_word;
    uint16_t possession_head;
    uint16_t hp;
    uint16_t base_hp;
    uint8_t caii_slot;
    uint16_t pending_damage;
    int kill_flag;
    int drop_slots_loaded;
} DM2_V1_RuntimeCreatureRecordReceipt;
int dm2_v1_runtime_creature_record_receipt(
    int16_t record_handle, DM2_V1_RuntimeCreatureRecordReceipt *out);
/* Read the live DB4 creature chain at a source map cell after GAME_LOAD.
 * Returns 1 when the query could be performed (including an empty cell) and
 * writes DM2_V1_RECORD_HANDLE_NULL for an empty cell; returns 0 if the live
 * dungeon/pools or coordinates are unavailable. */
int dm2_v1_runtime_query_creature_at(
    int map, int x, int y, int16_t *out_record_handle);
/* Check that every link in a live tile chain agrees between the decoded
 * record pool and the original dungeon mirror. The optional result reports
 * whether the complete chain contains the requested record handle. */
int dm2_v1_runtime_tile_chain_mirrors_complete(
    int map, int x, int y, int16_t record_handle, int *out_contains);
/* SKProject CLICK_VWPT turns the front creature when an opaque creature
 * picture hit selects a non-centre lateral orientation. */
int dm2_v1_runtime_turn_front_creature(
    uint16_t record_handle, int map_x, int map_y, int relative_direction);
int dm2_v1_runtime_last_creature_damage_receipt(
    DM2_V1_RuntimeCreatureDamageReceipt *out);
int dm2_v1_runtime_last_wield_attack_receipt(
    DM2_V1_RuntimeWieldAttackReceipt *out);
/* Copies the most recent source CCM loop receipt for the active creature. */
int dm2_v1_runtime_last_ccm_receipt(DM2_V1_CcmLoopReceipt *out);
/* Source-observable dynamic path boundary counters.  These are diagnostics:
 * they count only calls that reached the authenticated dynamic strategy
 * callback and successful path admissions, never host-side movement. */
int dm2_v1_runtime_dynamic_path_attempts(void);
int dm2_v1_runtime_dynamic_path_admissions(void);
/* Number of source WALK_NOW callbacks that successfully queued the normal
 * 0x3c MOVE_RECORD_TO transaction. */
int dm2_v1_runtime_dynamic_move_queue_admissions(void);
/* Number of dispatched dynamic 0x3c/0x3d timers and successful MOVE_RECORD_TO
 * transactions observed by the production runtime. */
int dm2_v1_runtime_dynamic_move_timer_consumptions(void);
int dm2_v1_runtime_dynamic_move_successes(void);
/* Failure stage of the last dispatched moverec transaction; 0 means the
 * last transaction committed. */
int dm2_v1_runtime_dynamic_move_last_failure(void);
/* 0 = last path admitted; 1 = missing owner; 2 = invalid map/party state;
 * 3 = no traversable path; 4 = path exceeded the bounded buffer. */
int dm2_v1_runtime_dynamic_path_last_failure(void);
/* DM2-003 follow-up: DM2-owned creature-scheduling producer boundary
 * (skproject/SKULLWIN/c_1c9a.cpp:5695-5728 DM2_1c9a_0cf7).  Schedules one
 * 0x21/0x22 source timer for the creature record at cell (x, y) into the
 * runtime source queue; the timer is then dispatched by
 * dm2_v1_proceed_timers to the per-cell DM2_THINK_CREATURE binding on the
 * next tick — the end-to-end producer/consumer chain.  `map_id` stands in
 * for ddat.v1d3248 (caller-owned until DM2_CHANGE_CURRENT_MAP_TO is
 * proven); the due tick is the session tick + 1 exactly like the source's
 * setmticks(gametick + 1).  Returns 1 when a timer was enqueued;
 * fail-closed 0 otherwise.  When `out` is non-NULL it always receives the
 * audit receipt. */
int dm2_v1_runtime_schedule_creature_at(
    int map_id, int x, int y,
    DM2_V1_CreatureScheduleReceipt *out);
/* Test-only CAII fixture setup.  Production always returns 0: DM2_INIT must
 * derive ddat.v1e08a0 from the original save/session owner rather than
 * accepting a caller-authored capacity. */
int dm2_v1_runtime_caii_init(int capacity);
/* DM2-003/005 follow-up: DM2-owned lazy creature-activation boundary —
 * the bounded slice of DM2_ALLOC_CAII_TO_CREATURE
 * (skproject/SKULLWIN/c_1c9a.cpp:5772-5894) reached the way
 * DM2_ATTACK_CREATURE reaches it (record resolved via DM2_GET_CREATURE_AT
 * at the activation cell, c_creature.cpp:347-352).  Allocates one CAII
 * slot for the creature at (x, y) and queues its first 0x21/0x22 timer
 * through the bound scheduling producer.  Returns 1 when a slot was
 * allocated; 0 (fail-closed) when the cell holds no creature, the record
 * already owns a slot, no slot is free, or the session is not ready.
 * When `out` is non-NULL it always receives the audit receipt. */
int dm2_v1_runtime_alloc_caii_at(
    int x, int y,
    DM2_V1_CaiiAllocReceipt *out);
/* DM2-003/005 follow-up: the COMPLETE DM2_1c9a_0cf7 replacement slice
 * over the session CAII array (c_1c9a.cpp:5695-5728) — the way the
 * source's direct callers reach the producer (c_creature.cpp:648,
 * c_move.cpp:700).  Deletes the creature's previously queued timer
 * through the bound DM2_1c9a_0db0 path (receipt.replaced_existing == 1)
 * before queueing the new 0x21/0x22 timer and storing the issued ticket
 * in the CAII slot timer word.  Returns 1 when a timer was enqueued;
 * 0 (fail-closed) when the cell holds no creature, the record owns no
 * CAII slot (receipt.no_caii_slot == 1), or the session is not ready. */
int dm2_v1_runtime_reschedule_creature_at(
    int x, int y,
    DM2_V1_CreatureScheduleReceipt *out);
/* DM2-003/005 follow-up: free one session CAII slot — the bounded
 * DM2_1c9a_0fcb slice (c_1c9a.cpp:5896-5944), exposed for the source's
 * despawn/cleanup callers (c_ai.cpp:5775, c_moverec.cpp:684 + 997,
 * c_savegame.cpp:2049).  Deletes the slot's pending timer through the
 * bound DM2_1c9a_0db0 path, clears record byte@5 and marks the slot
 * free; the DM2_DELETE_CREATURE_RECORD branch stays unbound (receipted
 * record_delete_unbound).  Returns 1 when the slot was freed;
 * 0 (fail-closed) otherwise. */
int dm2_v1_runtime_free_caii_slot(
    int slot_index,
    DM2_V1_CaiiFreeReceipt *out);
/* 1 once dm2_v1_runtime_caii_init succeeded; the alloc counter stands
 * in for ddat.v1d4020. */
int dm2_v1_runtime_caii_ready(void);
int dm2_v1_runtime_caii_alloc_count(void);
/* Compatibility boundary for the retired arbitrary CAII byte@1a setter.
 * Source ownership requires the live CCM/record path in c_1c9a.cpp;
 * arbitrary caller input is always rejected and this function returns 0. */
int dm2_v1_runtime_caii_set_slot_mode_byte(int slot_index, int value);
/* 2026-07-21 (round 23): session receipt for the floor-mecha CAII
 * activation wiring (0x04 timer, square class 1 ->
 * DM2_ACTUATE_FLOOR_MECHA chain walk -> DB3 record type 0x3a ->
 * DM2_ANIMATE_CREATURE, c_tim_proc.cpp:3009-3532 + 4297-4299). */
typedef struct {
    int valid;
    int timers;         /* class-1 0x04 timers consumed */
    int records_0x3a;   /* DB3 type-0x3a records visited */
    int activations;    /* animate activation slices evaluated valid */
    int allocs;         /* bound CAII allocations performed */
    int db_break;       /* DB > 3 chain link: source return */
    int walk_failed;    /* chain walk failed closed */
} DM2_V1_RuntimeFloorMechaReceipt;
/* Copies the session floor-mecha receipt.  Returns 1 when the think
 * binding is ready (the handler is registered); 0 otherwise. */
int dm2_v1_runtime_floor_mecha_receipt(DM2_V1_RuntimeFloorMechaReceipt *out);

/* 2026-07-22 (round 24): session receipt for the door-step timer wiring
 * (0x01 timer -> DM2_STEP_DOOR -> one source-ordered door state mutation
 * per tick, re-queued until OPEN/CLOSED). */
typedef struct {
    int valid;
    int timers;     /* type-0x01 timers consumed */
    int mutations;  /* successful square state writes */
    int requeues;   /* next-step timers queued */
} DM2_V1_RuntimeDoorStepReceipt;
/* Copies the session door-step receipt.  Always returns 1; the counters
 * are zero until the first tick runs. */
int dm2_v1_runtime_door_step_receipt(DM2_V1_RuntimeDoorStepReceipt *out);

/* 2026-07-23 (Lane B, cycle 8): session receipt for the 0x04 actuator tile
 * subdispatch expansion.  The source DM2_PROCEED_TIMERS dispatches type 0x04
 * to DM2_ACTUATE_TILE, which reads the square class (mapdat.map[x][y] >> 5)
 * and subdispatches 0..6.  This receipt aggregates the bounded handlers:
 *   class 0 wall mecha  — consumed, CCM tail unbound (fail-closed counter)
 *   class 1 floor mecha — CAII animate activation (round 23)
 *   class 2 pitfall     — close path dispatches FLOOR_MECHA; open remains
 *                         fail-closed until ADVANCE_TILES_TIME is owned
 *   class 3             — source no-op
 *   class 4 door        — bounded one-step door toggle
 *   class 5 teleporter  — DB1-disabled and close paths dispatch FLOOR_MECHA;
 *                         enabled opening remains fail-closed
 *   class 6 trickwall   — opens/closes bit 2 and defers blocked closes;
 *                         sound/light-check presentation remains partial
 *
 * Source: skproject/SKULLWIN/c_tim_proc.cpp:4214-4230 (0x04 class dispatch)
 *         skproject/SKULLWIN/c_tim_proc.cpp:1923   (DM2_ACTUATE_WALL_MECHA)
 *         skproject/SKULLWIN/c_tim_proc.cpp:3009   (DM2_ACTUATE_FLOOR_MECHA)
 *         skproject/SKULLWIN/c_tim_proc.cpp:3707   (DM2_ACTUATE_PITFALL)
 *         skproject/SKULLWIN/c_tim_proc.cpp:3744   (DM2_ACTUATE_DOOR)
 *         skproject/SKULLWIN/c_tim_proc.cpp:3832   (DM2_ACTUATE_TELEPORTER)
 *         skproject/SKULLWIN/c_tim_proc.cpp:3875   (DM2_ACTUATE_TRICKWALL)
 */
typedef struct {
    int valid;
    int timers;               /* total 0x04 timers consumed */
    int wall_mecha;           /* class 0 consumed */
    int floor_mecha;          /* class 1 consumed / CAII activations */
    int pitfall;              /* class 2 close path dispatched to FLOOR_MECHA */
    int door;                 /* class 4 consumed / door mutations */
    int teleporter;           /* class 5 close/disabled path dispatched */
    int trickwall;            /* class 6 consumed */
    int trickwall_mutations;  /* class 6 tile bit writes */
    int trickwall_requeues;   /* class 6 blocked-close retries */
    int trickwall_rejected;   /* class 6 invalid/unowned state */
    int unbound_fail_closed;  /* unbound actuator classes */
    int pitfall_rejected;     /* class 2 toggle rejected */
    int door_rejected;        /* class 4 toggle rejected */
    int teleporter_rejected;  /* class 5 path rejected */
} DM2_V1_RuntimeActuatorTileReceipt;
/* Copies the session actuator-tile receipt.  Always returns 1 when `out`
 * is non-NULL; counters are zero until the first 0x04 timer is dispatched.
 * The floor_mecha counter is populated only when the record-pool/CAII think
 * binding is ready; all other class counters are independent of it. */
int dm2_v1_runtime_actuator_tile_receipt(
    DM2_V1_RuntimeActuatorTileReceipt *out);

int dm2_v1_runtime_import_sksave_corpus(
    const char *save_root, DM2_V1_RuntimeCorpusImportReceipt *out);
/* Source: skproject/SKULLWIN/c_savegame.cpp::DM2_SELECT_LOAD_GAME and
 * DM2_GAME_LOAD. The caller selects one scanner-issued SKSave receipt; this
 * function revalidates its complete original file before any runtime state
 * can change. It never substitutes another corpus candidate. */
int dm2_v1_runtime_import_sksave_receipted_candidate(
    const DM2_SKSaveCandidateReceipt *candidate_receipt,
    DM2_V1_RuntimeCorpusImportReceipt *out);
/* Source: skproject/SKULLWIN/c_savegame.cpp::DM2_SELECT_LOAD_GAME followed
 * by DM2_GAME_LOAD. Revalidate a selected original-save census row against a
 * fresh full corpus probe, then restore only that same original candidate.
 * A missing, stale, non-original, or incompletely parsed row is rejected;
 * this path never selects another candidate as a substitute. */
int dm2_v1_runtime_import_original_sksave_state_entry(
    const char *save_root,
    const DM2_OriginalSaveStateCorpusEntry *selected_entry,
    DM2_V1_RuntimeOriginalCorpusImportReceipt *out);
/* Source-session inventory/leader-hand accessors.  Non-empty ObjectIDs are
 * accepted only when they resolve through the admitted source DB record
 * pool; no host-side object cache is used. */
uint32_t dm2_v1_runtime_get_leader_hand_object(void);
int dm2_v1_runtime_set_leader_hand_object(uint32_t object);
/* DM2_GAME_LOOP (startend.cpp) raises the game tick at the end of a tick, so
 * a command given between two ticks is dated with the tick to come.  Here the
 * tick starts by raising the count; these two put the count ahead while a
 * command runs.  begin returns 1 when the caller has to call end. */
int dm2_v1_runtime_begin_player_turn(void);
void dm2_v1_runtime_end_player_turn(void);
int dm2_v1_runtime_set_cursor_hand_object(uint32_t object);
/* M11 event 70: consume a source-authenticated food item from the leader's
 * cursor hand. Returns 1 only when the food transaction commits. */
int dm2_v1_runtime_consume_food_from_leader_hand(void);
/* DOS event 70: drink one charged source water item, retaining its owner. */
int dm2_v1_runtime_drink_water_from_leader_hand(void);
/* PC DOS event 70: consume a source DB8 antidote and retain its empty flask. */
int dm2_v1_runtime_consume_potion_from_leader_hand(void);
/* Number of successful mouth transactions that requested the source sound.
 * This diagnostic does not claim that a sample reached the audio backend. */
uint32_t dm2_v1_runtime_mouth_sound_request_count(void);
int dm2_v1_runtime_last_ornate_sound_receipt(
    DM2_V1_RuntimeOrnateSoundReceipt *out_receipt);
int dm2_v1_runtime_sound_map_receipt(
    DM2_V1_RuntimeSoundMapReceipt *out_receipt);
/* Source UI event 142/143 (SLEEP/WAKE). This state is owned by the DM2
 * runtime input boundary and is consumed only by source HUD overlay logic. */
int dm2_v1_runtime_is_sleeping(void);
void dm2_v1_runtime_set_sleeping(int sleeping);
/* Source-bound champion-panel selection bridge. Cycle only through occupied
 * heroes retained by GAME_LOAD; an incomplete or empty source formation is a
 * no-op rather than a host-created champion selection. */
int dm2_v1_runtime_cycle_action_champion(void);
/* Source UI event 116..123 selects a live champion's action hand.  The
 * caller supplies the already-resolved source hero index and hand; no
 * champion or item is created when the source session is incomplete. */
int dm2_v1_runtime_activate_action_hand(int hero_index, int hand);
/* Source-selected HUD hand; spell selection leaves both hands unselected. */
int dm2_v1_runtime_is_squad_hand_selected(int player, int hand);
/* Read-only IS_ITEM_HAND_ACTIVABLE query. It does not activate the hand or
 * mutate an item's charge state. */
int dm2_v1_runtime_is_item_hand_activable(uint8_t champion, uint8_t hand);
/* Activate the source hand event for a party-relative screen slot (0..3).
 * The runtime resolves it through party direction and current formation,
 * matching SKProject's GET_PLAYER_AT_POSITION remap. */
int dm2_v1_runtime_activate_action_hand_at_position(int position, int hand);
/* Source UI events 125..128 start/commit a formation drag; event 129
 * recomputes at the pending source slot without updating facing. Both use
 * the source CHANGE_PLAYER_POS owner and authenticated GAME_LOAD party. */
int dm2_v1_runtime_change_player_pos(int slot);
int dm2_v1_runtime_recompute_player_pos(void);
/* Nonzero while a squad figure is held at the pointer. */
int dm2_v1_runtime_player_pos_drag_active(void);
/* Select the living DM2 champion that owns an M11 rune-cast request without
 * routing the operation through ACTIVATE_ACTION_HAND's item-action gate. */
int dm2_v1_runtime_select_spell_champion(int hero_index);
/* The living champion whose rune panel is on the right, or -1. */
int dm2_v1_runtime_spelling_champion(void);
/* SPX/DOS SET_SPELLING_CHAMPION publishes curactmode 2. In that mode the
 * active-hand query returns -1 because there is no physical hand selection. */
/* `spell_hand` is a physical hand 0/1 when entering from action mode; -1 is
 * accepted only when reopening for the already selected curactmode-2 caster. */
int dm2_v1_runtime_enter_spell_mode(int hero_index, int spell_hand);
/* Read the source party.curacthero owner as a zero-based champion index.
 * Returns -1 until an authenticated GAME_LOAD party is live. */
int dm2_v1_runtime_get_active_champion_index(void);
int dm2_v1_runtime_active_hand_panel_visible(void);
/* The open hand panel is a magic map: 2 with commands and squares to click
 * on, 1 without, 0 when it is no map (v1e0b62 bits 0x8000 and 0x0800). */
int dm2_v1_runtime_active_hand_panel_map(void);
/* SKProject v5 uiinput.cpp:350-359 rotates the active hero's facing
 * independently of the party direction. delta must be -1 or +1. */
int dm2_v1_runtime_turn_active_champion(int delta);
int dm2_v1_runtime_get_active_hand(void);
/* DISPLAY_RIGHT_PANEL_SQUAD_HANDS source query: return the ObjectID in the
 * active champion's selected action hand only when it is a source-classified
 * moneybox. Outputs are cleared on a missing or non-moneybox hand. */
int dm2_v1_runtime_get_active_moneybox(uint16_t *out_object_id,
                                      uint8_t *out_container_cls2);
/* Read the eye-held chest's first eight linked objects without mutation. */
int dm2_v1_runtime_get_eye_held_chest(uint16_t *out_object_id,
                                      uint16_t out_items[8]);
/* Read the chest equipped in the selected action hand, independently of
 * the cursor-hand preview. No record links are detached. */
int dm2_v1_runtime_get_active_hand_chest(uint16_t *out_object_id,
                                         uint16_t out_items[8]);
/* Source CHECK_ROOM_FOR_CONTAINER / PUT_OBJECT_INTO_CONTAINER boundary.
 * Open detaches at most eight children into slots; close appends occupied
 * slots in order. Both operations roll back the session record pool on error. */
int dm2_v1_runtime_open_active_hand_chest(void);
int dm2_v1_runtime_get_open_chest(uint16_t *out_object_id,
                                  uint16_t out_items[8]);
int dm2_v1_runtime_close_open_chest(void);
/* Resolve SKProject LOAD_MISCITEM, GET_ITEM_ORDER_IN_CONTAINER, and
 * COUNT_BY_COIN_TYPES for that active moneybox. Arrays contain ten source
 * denomination rows; coin_order uses -1 for source slots with no currency. */
int dm2_v1_runtime_get_active_moneybox_coins(
    int16_t coin_order[10], int16_t coin_counts[10],
    uint16_t coin_values[10], uint16_t money_item_ids[10]);
/* The same for the moneybox held by the pointer. */
int dm2_v1_runtime_get_leader_hand_moneybox_coins(
    int16_t coin_order[10], int16_t coin_counts[10],
    uint16_t coin_values[10], uint16_t money_item_ids[10]);
/* DOS PC-English UI events 228..233 deposit the active hand item into the
 * selected moneybox or withdraw the clicked denomination. Record pools,
 * DungeonData mirrors, party/session hand state, and carried weight commit
 * together; unsupported platforms and incomplete source state fail closed. */
int dm2_v1_runtime_click_moneybox_slot(int slot_index);
/* Copy the authenticated GAME_LOAD party snapshot for presentation owners;
 * this never creates heroes or fills missing inventory records. */
int dm2_v1_runtime_get_session_snapshot(DM2_V1_SessionState *out_session);

/* Index of a champion taken from a cell but not yet woken, or -1. */
int dm2_v1_runtime_pending_champion(void);
/* Pull the lever (1) or leave the champion in the cell (0). */
int dm2_v1_runtime_finish_champion(int revive);
/* Text for the message line since the last call: a leading newline starts a
 * new line, the colour is an index in the 16 colour interface palette. */
/* Frame (INTERFACE_GENERAL/2/4..6) and empty-slot picture (CHARSHEET) of the
 * first six inventory slots; 0 for a dead or absent champion. */
int dm2_v1_runtime_get_item_slab(int champion, int slot, uint8_t *out_frame,
                                 uint8_t *out_empty_icon);
/* Health, stamina and mana, each as current then maximum. */
int dm2_v1_runtime_get_hero_vitals(int champion, int out_values[6]);
/* Carried weight and limit in tenths of a kilogram. The color of the line goes
 * by a limit of its own, which differs under a strength enchantment. */
int dm2_v1_runtime_get_hero_load(int champion, int *out_load, int *out_max,
                                 int *out_color_max);
/* The mouse button is down on the eye of the open sheet. */
void dm2_v1_runtime_set_inventory_eye_held(int held);
/* The sound of a party that has just died. */
void dm2_v1_runtime_cry_of_dead_party(void);
int dm2_v1_runtime_take_hint_text(char *out_text, size_t capacity,
                                  int *out_color);
/* Read-only count from the authenticated GAME_LOAD party snapshot. */
int dm2_v1_runtime_get_champion_count(void);
/* Source c_events.cpp:1846 (DM2_CLICK_INVENTORY_EYE).  The eye selects
 * v1e0976 for the authenticated eventqueue.event_heroidx without changing
 * party.curacthero. No host champion index is accepted. */
int dm2_v1_runtime_click_inventory_eye(void);
int dm2_v1_runtime_get_inventory_eye_champion_index(void);
/* Source eventqueue leader, or -1 when no living champion owns that role. */
int dm2_v1_runtime_get_source_leader_champion_index(void);
/* Read the event-queue hero and pending-recruit number used by the source
 * inventory name. The event index is independent of dirty hero flags. */
/* New names typed on the character sheet; at most 7 and 15 letters. */
int dm2_v1_runtime_rename_hero(int champion, const char *first,
                               const char *last);
int dm2_v1_runtime_get_inventory_name_source_state(
    int *out_event_hero, int *out_next_champion);
/* Opcode 13 ORs the source CHARSHEET mask for the selected hero and
 * returns its index, or -1 when no sheet owns the update. */
int dm2_v1_runtime_add_charsheet_option_bits(uint8_t mask);
/* Return the event bits plus the sound-mode-derived bit 0x10. */
int dm2_v1_runtime_get_charsheet_option_mode_mask(uint16_t *out_mask);
/* SKWINDOS R_5BFB: the two sound-dialog selections are independent. */
int dm2_v1_runtime_get_sound_modes(uint8_t *a, uint8_t *b);
int dm2_v1_runtime_set_sound_mode(unsigned int bank, unsigned int value);
/* FM Towns: the note on the champion's page turns the CD music on and off.
 * Returns 0 for the editions that open the sound settings instead. */
int dm2_v1_runtime_toggle_music_button(int *out_on);
/* Diagnostic for the most recent effects-level confirmation request.
 * queued is -1 when the source queue rejected the request, 0 when no
 * queue was available, and 1 when accepted. played reports backend acceptance. */
int dm2_v1_runtime_get_sound_option_feedback(int *queued, int *played);
/* Select the living champion at a source-relative formation position as leader. */
int dm2_v1_runtime_select_leader_at_position(int relative_position);
/* SKProject DRAW_PLAYER status selection. A negative index closes the
 * selected pane, and selecting the same living champion toggles it closed. */
int dm2_v1_runtime_select_status_champion(int champion_index);
/* SKWINSPX DRAW_EYE_MOUTH_COLORED_RECTANGLE selects GDAT fields 4/5
 * from the live selected hero's food, water, poison and abilities. */
int dm2_v1_runtime_get_status_indicator_fields(uint8_t *food_water_field,
                                               uint8_t *ability_field);
int dm2_v1_runtime_select_mac_charsheet_champion(int champion_index);
/* DM2_LOAD_NEW_DUNGEON clears the old party before it admits the new G1
 * structure. This clears only Firestaff's cached representation of that
 * source-owned party/hand state; it does not construct a replacement party. */
void dm2_v1_runtime_clear_new_game_party_state(void);
/* Read-only postcondition for the clear above.  It covers only Firestaff's
 * retained source-save cache, never substitutes for the original party
 * record owner. */
int dm2_v1_runtime_new_game_party_state_is_clear(void);
uint32_t dm2_v1_runtime_get_champion_inventory_object(uint8_t champion,
                                                      uint8_t slot);
/* Source DRAW_ITEM_ICON material tuple for a non-empty hero item slot (0..29).
 * Category, item type, and animated image field come from the live record and
 * GDAT DBSPEC; this does not return or synthesize image pixels. */
typedef struct {
    uint16_t source_record;
    uint8_t category;
    uint8_t item_type;
    uint8_t image_field;
} DM2_V1_RuntimeInventoryIconSource;
int dm2_v1_runtime_get_inventory_icon_source(
    uint8_t champion, uint8_t slot,
    DM2_V1_RuntimeInventoryIconSource *out_source);
/* The same for the object in the leader's hand, which the pointer carries. */
int dm2_v1_runtime_get_leader_hand_icon_source(
    DM2_V1_RuntimeInventoryIconSource *out_source);
/* The champion lifted in the formation panel, who follows the pointer until put
 * down, and the picture of the sheet that faces the right way. */
int dm2_v1_runtime_get_lifted_champion(int *out_hero, int *out_frame);
int dm2_v1_runtime_get_eye_held_chest_icon_source(
    uint8_t slot, DM2_V1_RuntimeInventoryIconSource *out_source);
/* SKW_DRAW_ITEM_SURVEY source identity for a live leader-hand record. Names
 * and graphics are resolved through the admitted DB record pool and GDAT.
 * image_field is 0xff when source animation state is not safely available. */
typedef struct {
    uint16_t rect_id;
    int16_t value;
    int16_t max_value;
    uint8_t rune;
    uint8_t color;
} DM2_V1_RuntimeItemSurveyBar;
typedef struct {
    uint8_t valid;
    uint8_t text_source; /* 0=dunTextData phrase codes, 1=GDAT category 3 */
    uint16_t source_record;
    uint16_t text_index;
    char text[DM2_V1_CMDSTR_TEXT_CAP];
} DM2_V1_RuntimeScrollSurveySource;
typedef struct {
    uint8_t valid;
    uint8_t db_type;
    uint8_t category;
    uint8_t item_type;
    uint8_t image_field;
    uint8_t name_valid;
    uint8_t weight_valid;
    uint8_t stat_bar_count;
    uint8_t champion_bones_owner_valid;
    uint8_t champion_bones_owner;
    uint16_t source_record;
    int32_t weight_tenths;
    DM2_V1_RuntimeItemSurveyBar stat_bars[2];
    char name[64];
} DM2_V1_RuntimeItemSurveySource;
int dm2_v1_runtime_get_leader_hand_item_survey_source(
    DM2_V1_RuntimeItemSurveySource *out_source);
/* Resolve a live DB7 leader-hand scroll to its DOS QUERY_MESSAGE_TEXT bytes.
 * Unsupported FORMAT_SKSTR control tokens fail closed. */
int dm2_v1_runtime_get_leader_hand_scroll_survey_source(
    DM2_V1_RuntimeScrollSurveySource *out_source);
/* The same for a scroll in the right hand (place 1) of a champion. */
int dm2_v1_runtime_get_hero_hand_scroll_survey_source(
    int hero, DM2_V1_RuntimeScrollSurveySource *out_source);
/* Dispatch SKProject c_events.cpp::DM2_CLICK_ITEM_SLOT for source table
 * entries 0..37. Entries 0..7 address the other champions' hands; entries
 * 8..37 address the selected hero's 30 CHARSHEET slots. */
/* Store the item in hand in the first free backpack place of a champion. */
int dm2_v1_runtime_put_item_to_player(int hero);
int dm2_v1_runtime_click_item_slot(
    int16_t source_slot_index,
    DM2_V1_ClickItemSlotReceipt *out_receipt);
/* Read-only receipt for the source-owned c_hero timer fields.  This exposes
 * no host surrogate and is used to verify narrow source timer consumers. */
int dm2_v1_runtime_get_source_hero_timer_state(uint8_t champion,
                                               int16_t *out_timeridx,
                                               uint16_t *out_heroflag,
                                               int16_t *out_cur_hp);
/* Read the unique live 0x0C timer owned by c_hero::timeridx. */
int dm2_v1_runtime_get_damage_timer(uint8_t champion,
                                    uint16_t *out_source_slot,
                                    DM2_V1_SourceTimer *out_timer);
/* Live source type-0x4b timer receipt for potion-cure postconditions. */
int dm2_v1_runtime_get_poison_timer_summary(uint8_t champion,
                                            uint16_t *out_count,
                                            int32_t *out_amount);
/* Identifies the sole live poison timer and its original source slot. */
int dm2_v1_runtime_get_poison_timer_slot(uint8_t champion,
                                         uint16_t *out_source_slot,
                                         int16_t *out_amount);
/* Read-only live c_random seed for source RNG postconditions. The session
 * snapshot's rng_seed is not the committed gameplay stream. */
int dm2_v1_runtime_get_source_rng_seed(uint32_t *out_seed);
/* Read an active type-0x48 enchantment timer by queue order, for source
 * postconditions. Returns 0 when the requested ordinal is absent. */
int dm2_v1_runtime_get_enchant_timer(uint16_t ordinal,
                                     DM2_V1_SourceTimer *out_timer);
#ifdef FIRESTAFF_DM2_RUNTIME_TESTING
uint16_t dm2_v1_runtime_test_get_savegame_light(void);
int16_t dm2_v1_runtime_test_get_light(void);
void dm2_v1_runtime_test_set_hero_ench(uint8_t countdown, int16_t target);
#endif
/* Read the global source hero enchantment countdown. */
int dm2_v1_runtime_get_hero_ench_countdown(uint8_t *out_countdown);
int dm2_v1_runtime_get_source_hero_state(
    uint8_t champion, DM2_V1_RuntimeSourceHeroStateReceipt *out_state);
int dm2_v1_runtime_last_defeat_receipt(DM2_V1_RuntimeDefeatReceipt *out_receipt);
int dm2_v1_runtime_all_heroes_defeated(void);
/* Actuator 0x12 ("The End") fired: END_GAME(0) shows the closing picture. */
int dm2_v1_runtime_game_ended(void);
/* Read one live c_hero::skill entry for combat XP postconditions. Skill IDs
 * 0..19 map to source skill[5][4] without rounding to display levels. */
int dm2_v1_runtime_get_source_hero_skill_exp(
    uint8_t champion, uint8_t skill_id, int32_t *out_exp);
/* Read the most recent committed DB4 movement, or 0 when no creature has
 * moved in this session. Sequence increases once per committed movement. */
int dm2_v1_runtime_last_creature_movement_receipt(
    DM2_V1_RuntimeCreatureMovementReceipt *out_receipt);
/* Drain committed movement receipts after *inout_sequence, oldest first.
 * Returns count copied; advances cursor to each returned event. */
size_t dm2_v1_runtime_creature_movement_receipts_since(
    uint64_t *inout_sequence, DM2_V1_RuntimeCreatureMovementReceipt *out,
    size_t capacity, uint64_t *out_dropped);
/* Read-only owner receipt for savegames1.b_03 (Mana Gain). */
int dm2_v1_runtime_get_source_mana_gain(uint8_t *out_value);
/* Read-only owner receipt for savegames1.b_04 (Aura of Speed). */
int dm2_v1_runtime_get_source_aura_of_speed(uint8_t *out_value);
/* Read the Towns source savegames1.b_02 count used by live 0x47 timers. */
int dm2_v1_runtime_get_source_47_count(uint8_t *out_count);
/* Returns -1 without mutation: c_hero item links require the original DB
 * record-chain allocator and may not be supplied as 32-bit host handles. */
int dm2_v1_runtime_set_champion_inventory_object(uint8_t champion,
                                                 uint8_t slot,
                                                 uint32_t object);

/* Original SKSave resume is deliberately unavailable until the complete
 * SKProject GAME_LOAD record/hero/actuator/timer ownership chain is present.
 * This entry point always returns -1 and leaves the live runtime untouched;
 * callers may use the separate decoder receipts for diagnostics only. */
int dm2_v1_runtime_restore_save_candidate(const uint8_t *data,
                                          size_t data_size);
int dm2_v1_runtime_load_save_slot(const char *save_base, uint8_t slot);
int dm2_v1_runtime_load_last_session(const char *save_base);

typedef enum DM2_V1_QuicksaveResult {
    DM2_V1_QUICKSAVE_OK = 0,
    DM2_V1_QUICKSAVE_PROFILE_MISSING,
    /* SKProject DM2_GAME_SAVE / DM2_SUPPRESS_WRITER has not yet been
     * recovered.  Do not write a Firestaff-private session under an original
     * SKSave filename. */
    DM2_V1_QUICKSAVE_ORIGINAL_WRITER_REQUIRED,
    DM2_V1_QUICKSAVE_SAVE_DIR_FAILED,
    DM2_V1_QUICKSAVE_EXPORT_FAILED,
    DM2_V1_QUICKSAVE_WRITE_FAILED
} DM2_V1_QuicksaveResult;

typedef struct DM2_V1_QuicksaveReceipt {
    DM2_V1_QuicksaveResult result;
    const char *status_scope;
    const char *status;
    char save_root[1024];
    char save_path[1024];
    DM2_V1_SessionState session;
    DM2_V1_RuntimeGraphicsSetSceneReceipt graphicsset_scene;
    int session_valid;
} DM2_V1_QuicksaveReceipt;

/* 1 when a DOS game runs and at least one champion is alive. */
int dm2_v1_runtime_sksave_ready(void);
/* The running DOS game as the bytes of an original SKSAVE<n>.DAT file, with
 * `name` as its title. The caller frees *out_bytes. */
int dm2_v1_runtime_encode_sksave(const char *name, uint8_t **out_bytes,
                                 size_t *out_size);
int dm2_v1_runtime_quicksave_boot_profile_with_receipt(
    DM2_V1_BootProfile *profile,
    DM2_V1_QuicksaveReceipt *out_receipt);

uint8_t dm2_v1_runtime_get_minion_count(void);
int dm2_v1_runtime_get_minion_assoc(uint8_t index, DM2_MinionAssoc *out_assoc);
uint32_t dm2_v1_runtime_get_weather_seed(void);
/* Compatibility symbol only. Production ignores caller-provided seeds until
 * GAME_LOAD/SKSAVE/ENVIRONMENT supplies the original weather-state owner. */
void dm2_v1_runtime_set_weather_seed(uint32_t seed);
int dm2_v1_runtime_last_set_timer_weather_receipt(
    DM2_V1_SetTimerWeatherReceipt *out_receipt);
int dm2_v1_runtime_last_weather_3df7_0037_receipt(
    DM2_V1_Weather3df70037Receipt *out_receipt);
int dm2_v1_runtime_last_weather_timer_receipt(
    DM2_V1_WeatherTimerReceipt *out_receipt);
/* dm2_v1_runtime_has_dungeon_data — returns 1 if dungeon state is available.
 * Used by dm2_v2_runtime_render_frame to detect headless mode.
 * Source: Phase 5 runtime binding */
int dm2_v1_runtime_has_dungeon_data(void);
/* Last source-render rejection stage (0 means no rejected render). Intended
 * for --debug so a blocked live frame identifies its failed admission gate. */
int dm2_v1_runtime_last_render_failure_stage(void);

/* ── V2 Smooth Movement Callbacks ───────────────────────────────── */

/* DM2_V2_MoveCallback — called when party successfully moves.
 * Called from dm2_v1_runtime_move() on a successful move.
 * Parameters: from_x, from_y, to_x, to_y (V1 grid positions).
 * Context: called during V1 tick, before movement cooldown is set.
 *
 * Source: SKULL.ASM T520 — party/movement tick
 */
typedef void (*DM2_V2_MoveCallback)(int from_x, int from_y, int to_x, int to_y);

/* DM2_V2_TurnCallback — called when party turns.
 * Parameters: from_dir, to_dir (0=N 1=E 2=S 3=W).
 *
 * Source: SKULL.ASM T520 — party/movement tick
 */
typedef void (*DM2_V2_TurnCallback)(int from_dir, int to_dir);

/* DM2_V2_StairsCallback — called when party uses stairs.
 * Parameters: from_x, from_y, to_x, to_y (grid positions)
 *             vert_offset (camera vertical displacement).
 *
 * Source: SKULL.ASM T520 — stairs movement
 */
typedef void (*DM2_V2_StairsCallback)(int from_x, int from_y,
                                      int to_x, int to_y,
                                      float vert_offset);

/* dm2_v1_runtime_set_move_callback — register V2 smooth move callback.
 * Only one callback can be registered at a time (replaces previous).
 * Pass NULL to deregister.
 *
 * Source: Phase 5 runtime binding
 */
void dm2_v1_runtime_set_move_callback(DM2_V2_MoveCallback cb);

/* dm2_v1_runtime_set_turn_callback — register V2 smooth turn callback. */
void dm2_v1_runtime_set_turn_callback(DM2_V2_TurnCallback cb);

/* dm2_v1_runtime_set_stairs_callback — register V2 stairs callback. */
void dm2_v1_runtime_set_stairs_callback(DM2_V2_StairsCallback cb);

void dm2_v1_runtime_set_cdda_callback(
    void (*play)(void *ctx, const uint8_t *pcm, size_t size, int loop),
    void (*stop)(void *ctx),
    void *ctx);

/* ── Doors ─────────────────────────────────────────────────────────── */

/*
 * Door step-behavior (C00..C06_ACTEFFECT_STEP_*).
 * These are per-door record fields, not actuator types.
 * Source: docs/dm2/dm2_actuators.md "Step-behavior modes"
 *         docs/dm2/dm2_special_squares.md "DM2 has a second clan door type (0x0A)" */
typedef enum {
    DM2_DOOR_STEP_NONE          = 0,  /* nothing on step */
    DM2_DOOR_STEP_OPEN          = 1,  /* open on step */
    DM2_DOOR_STEP_CLOSE         = 2,  /* close on step away */
    DM2_DOOR_STEP_TOGGLE        = 3,  /* toggle on step */
    DM2_DOOR_STEP_OPEN_AUTOCLOSE = 4, /* open on step, auto-close */
    DM2_DOOR_STEP_FORCE_OPEN    = 5,  /* force open (from actuator) */
    DM2_DOOR_STEP_FORCE_CLOSE   = 6,  /* force close */
} DM2_DoorStepBehavior;

/* Door state machine (DoorBit09, DoorBit10).
 * Source: docs/dm2/dm2_actuators.md "Door Actuator Control"
 *         SKULL.ASM T560 door state transitions */
typedef enum {
    DM2_RUNTIME_DOOR_CLOSED  = 0,
    DM2_RUNTIME_DOOR_OPENING = 1,   /* DoorBit09=1, animates open */
    DM2_RUNTIME_DOOR_OPEN    = 2,
    DM2_RUNTIME_DOOR_CLOSING = 3,   /* DoorBit09=0, animates closed */
} DM2_RuntimeDoorMotionState;

/* Door actuation is unavailable until the original DB0 door record, actuator
 * transaction and follow-up timer owner are bound. This returns -1 and makes
 * no mutation; callers may use dm2_v1_runtime_get_door_state() for a
 * read-only source receipt. */
int dm2_v1_runtime_door_action(int level, int x, int y, int facing_dir, int action);
/*  action: 0=open, 1=close, 2=toggle (reserved for the source-owned path) */

/* Get door state at a position. Returns -1 if no door. */
int dm2_v1_runtime_get_door_state(int level, int x, int y);

/* ── Teleporters ──────────────────────────────────────────────────── */

/* Teleport party to (target_level, tx, ty).
 * Source: docs/dm2/dm2_special_squares.md "SDFSM_CMD_X_TELEPORTER (4), SDFSM_CMD_X_ANCHOR (5)" */
int dm2_v1_runtime_teleport(int target_level, int tx, int ty);

/* Teleport scope — controls what can use the teleporter.
 * Source: DME.h:384 "Teleporter scope enum" */
typedef enum {
    DM2_TELEPORT_SCOPE_PARTY    = 0,  /* party only */
    DM2_TELEPORT_SCOPE_CREATURE = 1,  /* creatures only */
    DM2_TELEPORT_SCOPE_ALL      = 2,  /* everything */
    DM2_TELEPORT_SCOPE_OBJECT   = 3,  /* objects/items */
} DM2_TeleportScope;

/* ── Pressure plates / floor triggers ─────────────────────────────── */

/* Floor trigger types (sensor side).
 * Source: docs/dm2/dm2_sensors.md "Floor Sensors" table
 *         ACTUATOR_FLOOR_TYPE__* in defines.h */
typedef enum {
    DM2_FLOOR_EVERYTHING       = 0x01,  /* any entity steps */
    DM2_FLOOR_PARTY             = 0x03,  /* party member steps */
    DM2_FLOOR_ITEM              = 0x04,  /* item placed/dropped */
    DM2_FLOOR_CREATURE          = 0x07,  /* creature steps */
    DM2_FLOOR_ITEM_POSSESSION   = 0x08,  /* party member carrying item steps */
    DM2_FLOOR_TELEPORTER        = 0x2E,  /* party teleporter */
    DM2_FLOOR_SHOP              = 0x30,  /* party enters shop */
} DM2_FloorTriggerType;

/* Activate the floor trigger at (level, x, y). Returns 0 on success. */
int dm2_v1_runtime_floor_trigger(int level, int x, int y);

/* ── Actuators / triggers ──────────────────────────────────────────── */

/* Actuator type taxonomy (effect side).
 * Source: docs/dm2/dm2_triggers.md "Actuator Type Taxonomy"
 *         ACTUATOR_TYPE_* in defines.h */
typedef enum {
    DM2_ACTUATOR_DM1_WALL_SWITCH       = 0x01,
    DM2_ACTUATOR_ITEM_WATCHER          = 0x03,
    DM2_ACTUATOR_MISSILE_SHOOTER       = 0x08,
    DM2_ACTUATOR_WEAPON_SHOOTER        = 0x09,
    DM2_ACTUATOR_ITEM_SHOOTER           = 0x0E,
    DM2_ACTUATOR_CROSS_MAP             = 0x16,
    DM2_ACTUATOR_2_STATE_WALL_SWITCH   = 0x17,
    DM2_ACTUATOR_WALL_SWITCH           = 0x18,
    DM2_ACTUATOR_KEY_HOLE              = 0x1A,
    DM2_ACTUATOR_COUNTER               = 0x1D,
    DM2_ACTUATOR_TICK_GENERATOR        = 0x1E,
    DM2_ACTUATOR_RELAY_1               = 0x20,
    DM2_ACTUATOR_ARRIVAL_DEPARTURE     = 0x21,
    DM2_ACTUATOR_FLYING_ITEM_CATCHER   = 0x22,
    DM2_ACTUATOR_FLYING_ITEM_TELEPORTER = 0x23,
    DM2_ACTUATOR_SWITCH_SIGN_FOR_CREATURE = 0x26,
    DM2_ACTUATOR_CREATURE_GENERATOR    = 0x2E,
    DM2_ACTUATOR_WORK_TIMER            = 0x31,
    DM2_ACTUATOR_ITEM_GENERATOR        = 0x3C,
    DM2_ACTUATOR_RELAY_2               = 0x3D,
    DM2_ACTUATOR_SHOP_PANEL            = 0x3F,
    DM2_ACTUATOR_ITEM_RECYCLER         = 0x40,
    DM2_ACTUATOR_PUSH_BUTTON_WALL_SWITCH = 0x46,
    DM2_ACTUATOR_ITEM_CAPTURE          = 0x47,
    DM2_ACTUATOR_RESURECTOR            = 0x7E,
} DM2_ActuatorType;

/* Generic actuator calls reject until a live DB3/DB14 record owner exists. */
int dm2_v1_runtime_invoke_actuator(int level, int x, int y,
                                     DM2_ActuatorType type, uint16_t flag);
/* Square-local DB3 traversal is inactive until the record owner is ported;
 * returns -1 and makes no mutation. */
int dm2_v1_runtime_invoke_square_actuators(int level, int x, int y);

/* ── Shops / NPCs ──────────────────────────────────────────────────── */

/* Enter shop mode. DM2 shops are accessed via ACTUATOR_TYPE_SHOP_PANEL (0x3F).
 * Source: SKULL.ASM T800 outdoor/shop entry
 *         docs/dm2/dm2_interaction.md "SHOP_PANEL opens shop interface" */
int dm2_v1_runtime_enter_shop(int level, int x, int y);

/* Leave the active shop and write the final shop gold back to the game state.
 * Returns 0 on success, -1 if no shop is active or the runtime is unbound. */
int dm2_v1_runtime_leave_shop(void);

/* Buy the stock item at `stock_idx` from the active shop.  On success the
 * purchase is applied and the updated gold is committed to the game state.
 * Returns 1 on success, or a DM2_ShopResult error code otherwise. */
int dm2_v1_runtime_buy_from_shop(int stock_idx);

/* Sell the inventory item at `inv_idx` to the active shop.  On success the
 * sale is applied and the updated gold is committed to the game state.
 * Returns 1 on success, or a DM2_ShopResult error code otherwise. */
int dm2_v1_runtime_sell_to_shop(int inv_idx);

/* Interact with merchant NPC (AI index 33).
 * The source merchant CCM states (0x17 PLACE_MERCHANDISE /
 * 0x18 TAKE_MERCHANDISE) handle the shop interaction flow.
 * Source: dm2_v1_creature.h DM2_AI_MERCHANT=33
 *         skproject/SKULLWIN/c_creature.cpp:2930-3212 (b_1a 0x17/0x18) */
int dm2_v1_runtime_npc_interact(int level, int x, int y);
int dm2_v1_runtime_get_last_npc_id(void);
int dm2_v1_runtime_get_last_npc_dialog_line(void);
int dm2_v1_runtime_signal_item_used(int item_id);
int dm2_v1_runtime_signal_combat_ended(int victory);
const char *dm2_v1_runtime_get_last_target_message(void);
int dm2_v1_runtime_get_last_spawn_instance_id(void);
int dm2_v1_runtime_get_last_spawn_ai(void);
int dm2_v1_runtime_get_last_spawn_x(void);
int dm2_v1_runtime_get_last_spawn_y(void);
int dm2_v1_runtime_get_last_spawn_level(void);
int dm2_v1_runtime_get_spawn_count(void);
int dm2_v1_runtime_get_last_actuator_type(void);
int dm2_v1_runtime_get_last_actuator_x(void);
int dm2_v1_runtime_get_last_actuator_y(void);
int dm2_v1_runtime_get_last_actuator_level(void);
int dm2_v1_runtime_get_actuator_count(void);
uint32_t dm2_v1_runtime_get_last_generated_object(void);
int dm2_v1_runtime_get_last_projectile_slot(void);
int dm2_v1_runtime_get_projectile_actuator_count(void);

/* ── Hand actions (engage command) ────────────────────────────────── */
/* Dispatch a hand action from the champion panel.
 * Wires to dm2_v1_engage_command with runtime-bound callbacks for
 * CONFUSE_CREATURE and PROCEED_LIGHT.
 * Source: skengage.cpp:23-869 DM2_ENGAGE_COMMAND */
int dm2_v1_runtime_engage_command(
    const DM2_V1_EngageCommandRequest *request,
    DM2_V1_EngageCommandReceipt *receipt);

typedef enum {
    DM2_V1_COMMAND_SLOT_DOS_SPX_V5 = 0,
    DM2_V1_COMMAND_SLOT_SPX_V4 = 1
} DM2_V1_CommandSlotVariant;

/* Execute one source command-menu slot for the currently selected hand.
 * The command is resolved from the mounted item's authentic CMDSTR entry;
 * the only currently admitted mutation is ATTACK (action id 2), which queues
 * the original type-0x47 timer in the GAME_LOAD-owned source queue. Other
 * authenticated command types remain fail-closed until their source owners
 * are wired. `slot_index` is the original 0..2 command-menu index. */
int dm2_v1_runtime_proceed_hand_command(
    int slot_index, DM2_V1_EngageCommandReceipt *receipt);
/* SPX v4 PROCEED_COMMAND_SLOT has no DOS/SPX-v5 field-14/RAND16 gate; it
 * consumes the source CMDSTR field-8 charge after every non-cancel command. */
int dm2_v1_runtime_proceed_hand_command_spx_v4(
    int slot_index, DM2_V1_EngageCommandReceipt *receipt);

/* ── Special squares ──────────────────────────────────────────────── */

/* Check if a square is passable (wall, pit, lava block movement).
 * Uses dm2_world_is_walkable internally. */
int dm2_v1_runtime_is_passable(int level, int x, int y);

/* Get the square type at a position (0..15, or -1 on error).
 * Lower 5 bits of tile word — same encoding as DM1. */
int dm2_v1_runtime_get_square_type(int level, int x, int y);

/* ── i18n text overlay ────────────────────────────────────────────── */
/* Query the i18n text overlay for a GDAT text key.
 * Returns decoded English text when running FM Towns in non-JA locale.
 * Returns NULL when no overlay is loaded or locale is JA. */
const uint8_t *dm2_v1_runtime_i18n_text(int category, int index, int field,
                                        size_t *out_size);
int dm2_v1_runtime_i18n_ready(void);

/* Callback-shaped bridge for the source DM2_QUERY_GDAT_TEXT consumers.
 * Returns only decoded text copied from the authenticated FM Towns
 * companion; it never manufactures a string or substitutes a host label. */
const uint8_t *dm2_v1_runtime_query_gdat_text_override(
    void *context, int32_t category, int32_t index, int32_t field,
    size_t *out_size);

/* Adopt decoded text from the separately verified PC-English companion of a
 * selected FM Towns Japanese session. The caller retains file ownership; the
 * i18n context copies bounded decoded entries. Returns zero unless the live
 * runtime is FM Towns and the companion parses as original PC GDAT. */
int dm2_v1_runtime_bind_fmtowns_english_text_companion(
    const uint8_t *graphics_data, size_t graphics_size);

/* Bind the built-in GDAT-keyed l10n bridge. The FM Towns disc stays the only
 * runtime game-data owner; no PC-English GRAPHICS.DAT is required. */
int dm2_v1_runtime_bind_fmtowns_builtin_l10n_overlay(void);

/* ── Source evidence ──────────────────────────────────────────────── */
/* Recompute live mutable input identities. This does not certify either
 * FIND_WALK_PATH traversal or publish a c_light frame receipt. */
int dm2_v1_runtime_light_source_identity(
    DM2_V1_LightSourceIdentity *out);
const char *dm2_v1_runtime_source_evidence(void);

/* The parts of CLICK_VWPT that come before (stage 0: take from a table) and
 * after (stage 1: put on a table, throw) the floor and wall targets. */
int dm2_v1_runtime_viewport_click_stage(int screen_x, int screen_y, int stage);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_DM2_V1_RUNTIME_H */

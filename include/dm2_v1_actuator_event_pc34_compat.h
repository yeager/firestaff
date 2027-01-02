#ifndef FIRESTAFF_DM2_V1_ACTUATOR_EVENT_PC34_COMPAT_H
#define FIRESTAFF_DM2_V1_ACTUATOR_EVENT_PC34_COMPAT_H

/*
 * dm2_v1_actuator_event_pc34_compat.h — DM2 actuator event dispatch.
 *
 * Ports the skevent.cpp actuator sub-functions that ACTUATE_WALL_MECHA
 * and ACTUATE_FLOOR_MECHA dispatch to.  Record field accessors decode
 * the 8-byte actuator record layout from skproject dme.h.
 *
 * Source: skproject/SKWINSPX/src/v4/skevent.cpp
 *         skproject/SKWINSPX/src/v0/dme.h (Actuator class)
 */

#include <stdint.h>

#include "dm2_v1_caii_alloc_pc34_compat.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_glob_var_state_pc34_compat.h"
#include "dm2_v1_timeline.h"
#include "dm2_v1_drops.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ── Actuator record field accessors (dme.h Actuator class) ────────── */

/* w2 (record bytes 2-3, little-endian) */
static inline uint16_t dm2_actu_w2(const uint8_t *r) {
    return (uint16_t)r[2] | ((uint16_t)r[3] << 8);
}
static inline uint8_t dm2_actu_type(const uint8_t *r) {
    return (uint8_t)(dm2_actu_w2(r) & 0x7Fu);
}
static inline uint16_t dm2_actu_data(const uint8_t *r) {
    return (uint16_t)((dm2_actu_w2(r) >> 7) & 0x01FFu);
}
static inline void dm2_actu_set_data(uint8_t *r, uint16_t val) {
    uint16_t w2 = dm2_actu_w2(r);
    w2 = (w2 & 0x007Fu) | ((val & 0x01FFu) << 7);
    r[2] = (uint8_t)(w2 & 0xFFu);
    r[3] = (uint8_t)(w2 >> 8);
}

/* w4 (record bytes 4-5, little-endian) */
static inline uint16_t dm2_actu_w4(const uint8_t *r) {
    return (uint16_t)r[4] | ((uint16_t)r[5] << 8);
}
static inline void dm2_actu_set_w4(uint8_t *r, uint16_t v) {
    r[4] = (uint8_t)(v & 0xFFu);
    r[5] = (uint8_t)(v >> 8);
}
static inline uint8_t dm2_actu_active_status(const uint8_t *r) {
    return (uint8_t)(dm2_actu_w4(r) & 1u);
}
static inline void dm2_actu_set_active_status(uint8_t *r, uint8_t v) {
    uint16_t w4 = dm2_actu_w4(r);
    w4 = (w4 & ~1u) | (v & 1u);
    dm2_actu_set_w4(r, w4);
}
static inline uint8_t dm2_actu_once_only(const uint8_t *r) {
    return (uint8_t)((dm2_actu_w4(r) >> 2) & 1u);
}
static inline void dm2_actu_set_once_only(uint8_t *r, uint8_t v) {
    uint16_t w4 = dm2_actu_w4(r);
    w4 = (w4 & ~(1u << 2)) | ((v & 1u) << 2);
    dm2_actu_set_w4(r, w4);
}
static inline uint8_t dm2_actu_action_type(const uint8_t *r) {
    return (uint8_t)((dm2_actu_w4(r) >> 3) & 3u);
}
static inline uint8_t dm2_actu_revert_effect(const uint8_t *r) {
    return (uint8_t)((dm2_actu_w4(r) >> 5) & 1u);
}
static inline uint8_t dm2_actu_sound_effect(const uint8_t *r) {
    return (uint8_t)((dm2_actu_w4(r) >> 6) & 1u);
}
static inline uint8_t dm2_actu_delay(const uint8_t *r) {
    return (uint8_t)((dm2_actu_w4(r) >> 7) & 0xFu);
}

/* w6 (record bytes 6-7, little-endian) */
static inline uint16_t dm2_actu_w6(const uint8_t *r) {
    return (uint16_t)r[6] | ((uint16_t)r[7] << 8);
}
static inline uint8_t dm2_actu_direction(const uint8_t *r) {
    return (uint8_t)((dm2_actu_w6(r) >> 4) & 3u);
}
static inline uint8_t dm2_actu_xcoord(const uint8_t *r) {
    return (uint8_t)((dm2_actu_w6(r) >> 6) & 0x1Fu);
}
static inline uint8_t dm2_actu_ycoord(const uint8_t *r) {
    return (uint8_t)((dm2_actu_w6(r) >> 11) & 0x1Fu);
}

/* w0 (record bytes 0-1, little-endian) — next record link */
static inline int16_t dm2_actu_next_link(const uint8_t *r) {
    return (int16_t)((uint16_t)r[0] | ((uint16_t)r[1] << 8));
}

/* SKProject's SKWINSPX/src/v4/skevent.cpp::ACTUATE_WALL_MECHA (1643-2063)
 * and ACTUATE_FLOOR_MECHA (2080-2145) read and mutate the same actuator
 * words through the source Actuator record. Firestaff's record-pool
 * initializer keeps the source bytes unchanged; Mac/Amiga words therefore
 * need the pool-aware order here instead of the little-endian compatibility
 * helpers above. */
static inline uint16_t dm2_actu_read_word(const uint8_t *r, unsigned offset,
                                           int big_endian) {
    return big_endian
        ? (uint16_t)(((uint16_t)r[offset] << 8) | r[offset + 1u])
        : (uint16_t)(r[offset] | ((uint16_t)r[offset + 1u] << 8));
}
static inline void dm2_actu_write_word(uint8_t *r, unsigned offset,
                                        uint16_t value, int big_endian) {
    if (big_endian) {
        r[offset] = (uint8_t)(value >> 8);
        r[offset + 1u] = (uint8_t)value;
    } else {
        r[offset] = (uint8_t)value;
        r[offset + 1u] = (uint8_t)(value >> 8);
    }
}
static inline uint16_t dm2_actu_w2_for_pool(const uint8_t *r,
                                             const DM2_V1_RecordPoolSet *p) {
    return dm2_actu_read_word(r, 2u, p && p->source_words_big_endian);
}
static inline uint8_t dm2_actu_type_for_pool(
    const uint8_t *r, const DM2_V1_RecordPoolSet *p) {
    return (uint8_t)(dm2_actu_w2_for_pool(r, p) & 0x7Fu);
}
static inline uint16_t dm2_actu_data_for_pool(
    const uint8_t *r, const DM2_V1_RecordPoolSet *p) {
    return (uint16_t)((dm2_actu_w2_for_pool(r, p) >> 7) & 0x01FFu);
}
static inline void dm2_actu_set_data_for_pool(
    uint8_t *r, uint16_t val, const DM2_V1_RecordPoolSet *p) {
    uint16_t w2 = dm2_actu_w2_for_pool(r, p);
    w2 = (uint16_t)((w2 & 0x007Fu) | ((val & 0x01FFu) << 7));
    dm2_actu_write_word(r, 2u, w2, p && p->source_words_big_endian);
}
static inline uint16_t dm2_actu_w4_for_pool(
    const uint8_t *r, const DM2_V1_RecordPoolSet *p) {
    return dm2_actu_read_word(r, 4u, p && p->source_words_big_endian);
}
static inline void dm2_actu_set_w4_for_pool(
    uint8_t *r, uint16_t val, const DM2_V1_RecordPoolSet *p) {
    dm2_actu_write_word(r, 4u, val, p && p->source_words_big_endian);
}
static inline uint8_t dm2_actu_active_status_for_pool(
    const uint8_t *r, const DM2_V1_RecordPoolSet *p) {
    return (uint8_t)(dm2_actu_w4_for_pool(r, p) & 1u);
}
static inline void dm2_actu_set_active_status_for_pool(
    uint8_t *r, uint8_t v, const DM2_V1_RecordPoolSet *p) {
    uint16_t w4 = dm2_actu_w4_for_pool(r, p);
    dm2_actu_set_w4_for_pool(r, (uint16_t)((w4 & ~1u) | (v & 1u)), p);
}
static inline uint8_t dm2_actu_once_only_for_pool(
    const uint8_t *r, const DM2_V1_RecordPoolSet *p) {
    return (uint8_t)((dm2_actu_w4_for_pool(r, p) >> 2) & 1u);
}
static inline void dm2_actu_set_once_only_for_pool(
    uint8_t *r, uint8_t v, const DM2_V1_RecordPoolSet *p) {
    uint16_t w4 = dm2_actu_w4_for_pool(r, p);
    dm2_actu_set_w4_for_pool(r,
        (uint16_t)((w4 & ~(1u << 2)) | ((v & 1u) << 2)), p);
}
static inline uint8_t dm2_actu_action_type_for_pool(
    const uint8_t *r, const DM2_V1_RecordPoolSet *p) {
    return (uint8_t)((dm2_actu_w4_for_pool(r, p) >> 3) & 3u);
}
static inline uint8_t dm2_actu_revert_effect_for_pool(
    const uint8_t *r, const DM2_V1_RecordPoolSet *p) {
    return (uint8_t)((dm2_actu_w4_for_pool(r, p) >> 5) & 1u);
}
static inline uint8_t dm2_actu_sound_effect_for_pool(
    const uint8_t *r, const DM2_V1_RecordPoolSet *p) {
    return (uint8_t)((dm2_actu_w4_for_pool(r, p) >> 6) & 1u);
}
static inline uint8_t dm2_actu_delay_for_pool(
    const uint8_t *r, const DM2_V1_RecordPoolSet *p) {
    return (uint8_t)((dm2_actu_w4_for_pool(r, p) >> 7) & 0xFu);
}
static inline uint16_t dm2_actu_w6_for_pool(
    const uint8_t *r, const DM2_V1_RecordPoolSet *p) {
    return dm2_actu_read_word(r, 6u, p && p->source_words_big_endian);
}
static inline uint8_t dm2_actu_direction_for_pool(
    const uint8_t *r, const DM2_V1_RecordPoolSet *p) {
    return (uint8_t)((dm2_actu_w6_for_pool(r, p) >> 4) & 3u);
}
static inline uint8_t dm2_actu_xcoord_for_pool(
    const uint8_t *r, const DM2_V1_RecordPoolSet *p) {
    return (uint8_t)((dm2_actu_w6_for_pool(r, p) >> 6) & 0x1Fu);
}
static inline uint8_t dm2_actu_ycoord_for_pool(
    const uint8_t *r, const DM2_V1_RecordPoolSet *p) {
    return (uint8_t)((dm2_actu_w6_for_pool(r, p) >> 11) & 0x1Fu);
}
static inline int16_t dm2_actu_next_link_for_pool(
    const uint8_t *r, const DM2_V1_RecordPoolSet *p) {
    return (int16_t)dm2_actu_read_word(r, 0u,
                                       p && p->source_words_big_endian);
}

/* DB type from a record handle (ObjectID): bits 10-13 */
static inline int dm2_handle_db_type(int16_t handle) {
    return (int)((handle >> 10) & 0xFu);
}
/* Direction from an ObjectID: bits 14-15 (skproject c_record.cpp). */
static inline int dm2_handle_dir(int16_t handle) {
    return (int)(((uint16_t)handle >> 14) & 3u);
}

/* DB type constants (skproject dme.h) */
/* SKProject v0/dme.h:1063-1068 and c_record.cpp:28-31: DB1 is a
 * teleporter, DB2 is the four-byte text record, DB3 is an actuator. */
#define DM2_DB_TEXT     2
#define DM2_DB_ACTUATOR 3
#define DM2_DB_CREATURE 4

/* Action message types (skevent.cpp C00/C01/C02) */
#define DM2_ACTMSG_OPEN_SET    0
#define DM2_ACTMSG_CLOSE_CLEAR 1
#define DM2_ACTMSG_TOGGLE      2

/* TOGGLE_ACTUATOR_MESSAGE (skevent.cpp) — toggle once-only status. */
static inline uint8_t dm2_toggle_actuator_message(int action_type,
                                                   uint8_t current) {
    switch (action_type) {
        case DM2_ACTMSG_OPEN_SET:    return 1;
        case DM2_ACTMSG_CLOSE_CLEAR: return 0;
        case DM2_ACTMSG_TOGGLE:      return (uint8_t)(current ^ 1u);
        default:                     return current;
    }
}

/* ── Actuator type constants (dme.h ACTUATOR_TYPE_*) ───────────────── */

#define DM2_ACTU_SOME_SHOOTER        0x07
#define DM2_ACTU_MISSILE_SHOOTER     0x08
#define DM2_ACTU_WEAPON_SHOOTER      0x09
#define DM2_ACTU_MISSILE_SHOOTER_2   0x0A
#define DM2_ACTU_TRAP_SHOOTER_2      DM2_ACTU_MISSILE_SHOOTER_2
#define DM2_ACTU_CREATURE_KILLER     0x0B
#define DM2_ACTU_ITEM_SHOOTER        0x0E
#define DM2_ACTU_ITEM_SHOOTER_X2     0x0F
#define DM2_ACTU_THE_END             0x12
#define DM2_ACTU_CROSS_MAP           0x16
#define DM2_ACTU_2_STATE_SWITCH      0x17
#define DM2_ACTU_WALL_SWITCH         0x18
#define DM2_ACTU_KEY_HOLE            0x1A
#define DM2_ACTU_COUNTER             0x1D
#define DM2_ACTU_TICK_GENERATOR      0x1E
#define DM2_ACTU_RELAY_1             0x20
#define DM2_ACTU_ARRIVAL_DEPARTURE   0x21
#define DM2_ACTU_SWITCH_SIGN_CREATURE 0x26
#define DM2_ACTU_CROSS_SCENE         0x27
#define DM2_ACTU_CREATURE_AI_STATE   0x28
#define DM2_ACTU_ORNATE_ANIMATOR     0x2C
#define DM2_ACTU_FINITE_RELAY        0x2D
#define DM2_ACTU_CREATURE_GENERATOR  0x2E
#define DM2_ACTU_WORK_TIMER          0x31
#define DM2_ACTU_ORNATE_ANIMATOR_2   0x32
#define DM2_ACTU_TICK_GEN_V008       0x33
#define DM2_ACTU_TICK_GEN_V016       0x34
#define DM2_ACTU_TICK_GEN_V032       0x35
#define DM2_ACTU_TICK_GEN_V064       0x36
#define DM2_ACTU_TICK_GEN_V128       0x37
#define DM2_ACTU_PLACED_ITEM_TELEPORTER 0x3B
#define DM2_ACTU_ITEM_GENERATOR      0x3C
#define DM2_ACTU_RELAY_2             0x3D
#define DM2_ACTU_SHOP_PANEL          0x3F
#define DM2_ACTU_ITEM_RECYCLER       0x40
#define DM2_ACTU_CREATURE_ANIMATOR   0x3A
#define DM2_ACTU_ORNATE_STEP_ANIMATOR 0x41
#define DM2_ACTU_CREATURE_DIRECTION  0x42
#define DM2_ACTU_INVERSE_FLAG        0x43
#define DM2_ACTU_TEST_FLAG           0x44
#define DM2_ACTU_RELAY_3             0x45
#define DM2_ACTU_DM1_CREATURE_GENERATOR 0x06
#define DM2_ACTU_PUSH_BUTTON_SWITCH  0x46
#define DM2_ACTU_ITEM_CAPTURE        0x47
#define DM2_ACTU_ITEM_TELEPORT_UNK   0x48
#define DM2_ACTU_ITEM_CAPTURE_CREATURE 0x49
#define DM2_ACTU_RESURECTOR          0x7E

/* Door record w2 bit 13 accessor (dme.h DoorBit13/DoorBit13B).
 * Used by PUSH_BUTTON_SWITCH (0x46) to seal/unseal doors. */
static inline uint8_t dm2_door_bit13(const uint8_t *r) {
    uint16_t w2 = (uint16_t)r[2] | ((uint16_t)r[3] << 8);
    return (uint8_t)((w2 >> 13) & 1u);
}
static inline void dm2_door_set_bit13(uint8_t *r, uint8_t v) {
    uint16_t w2 = (uint16_t)r[2] | ((uint16_t)r[3] << 8);
    w2 = (w2 & ~(1u << 13)) | ((v & 1u) << 13);
    r[2] = (uint8_t)(w2 & 0xFFu);
    r[3] = (uint8_t)(w2 >> 8);
}

/* DB type constants for item/creature filtering */
#define DM2_DB_DOOR      0
#define DM2_DB_WEAPON    5
#define DM2_DB_MISC_ITEM 10

/* Shooter sub-types: single (bp0a=1) vs dual projectile. Source marks 0x07,
 * 0x08, 0x0A, and 0x0E single; 0x09 and 0x0F are dual. */
#define DM2_SHOOTER_SINGLE_TYPES(t) \
    ((t) == 0x07 || (t) == 0x08 || (t) == 0x0A || (t) == 0x0E)

/* Direction deltas (skproject glbXAxisDelta / glbYAxisDelta) */
static inline int dm2_x_delta(int dir) {
    static const int dx[4] = { 0, 1, 0, -1 };
    return dx[dir & 3];
}
static inline int dm2_y_delta(int dir) {
    static const int dy[4] = { -1, 0, 1, 0 };
    return dy[dir & 3];
}

/* ── Receipt for wall/floor mecha dispatch ─────────────────────────── */

#define DM2_V1_ACTUATOR_DEFERRED_MAX 8

typedef struct {
    int valid;
    int records_visited;
    int actuators_dispatched;
    int text_records_toggled;
    int relay1_invoked;
    int relay2_invoked;
    int shooter_invoked;
    int shooter_fireball;     /* one of the shots was a fireball (0xff80) */
    int tick_generator_invoked;
    int ornate_animator_invoked;
    /* SKProject skevent.cpp::ACTIVATE_CONTINUOUS_ORNATE_ANIMATOR requests
     * CHECK_RECOMPUTE_LIGHT when the active state changes on the player map. */
    int ornate_light_check_requested;
    int item_teleport_invoked;
    int counter_invoked;
    int cross_map_invoked;
    int creature_generator_invoked;
    /* DOS floor 0x2e requests R_3BF83. The caller owns the party move and
     * resolves the current map and party facing; this is only its decoded
     * destination and facing operand. */
    int floor_party_move_invoked;
    int floor_party_move_x;
    int floor_party_move_y;
    int floor_party_move_direction;
    int floor_party_move_relative;
    int work_timer_invoked;
    int item_generator_invoked;
    int inverse_flag_invoked;
    int test_flag_invoked;
    int push_button_invoked;
    int creature_killer_invoked;
    int cross_scene_invoked;
    int creature_animator_invoked;
    int creature_direction_invoked;
    /* Work the runtime owner finishes after the record walk: usage-7 wall
     * texts have a twin on the neighbouring level, and type 0x42 turns the
     * creature at the actuator's target. */
    int ladder_text_count;
    struct { uint8_t ornate, visible, direction; }
        ladder_text[DM2_V1_ACTUATOR_DEFERRED_MAX];
    int creature_turn_count;
    struct { uint8_t x, y, direction; }
        creature_turn[DM2_V1_ACTUATOR_DEFERRED_MAX];
    /* Floor 0x3a runs (1) or stops (0) the fixture on the plate's tile. */
    int fixture_animation_count;
    uint8_t fixture_animation_run[DM2_V1_ACTUATOR_DEFERRED_MAX];
    /* Floor text use 0x17: sound numbers of map entry N+1 to play here. */
    int text_noise_count;
    uint8_t text_noise[DM2_V1_ACTUATOR_DEFERRED_MAX];
    int text_creature_timers;
    int door_bit13_toggled;
    int the_end_triggered;
    int unknown_type_skipped;
    int fail_closed;
} DM2_V1_ActuatorEventReceipt;

/* Decode the DOS floor 0x2e operands without moving the party. */
int dm2_v1_decode_dos_floor_party_move(const DM2_V1_RecordPoolSet *pool_set,
                                      const uint8_t *record,
                                      int tile_x, int tile_y,
                                      DM2_V1_ActuatorEventReceipt *receipt);

/* ── Creature-killer callback interface ──────────────────────────── */

typedef struct {
    void *ctx;
    int16_t map_width;
    int16_t map_height;
    uint16_t (*get_creature_at)(void *ctx, int16_t x, int16_t y);
    int (*creature_type_matches)(void *ctx, uint16_t rec, uint16_t filter);
    void (*set_creature_ai_state)(void *ctx, uint16_t rec,
                                  int16_t x, int16_t y,
                                  int16_t state, int16_t val);
    void (*attack_creature)(void *ctx, uint16_t rec,
                            int16_t x, int16_t y,
                            int32_t damage, int16_t hp, int16_t flags);
} DM2_V1_CreatureKillerCallbacks;

typedef struct {
    int valid;
    int cells_scanned;
    int creatures_found;
    int ai_stops;
    int attacks;
} DM2_V1_CreatureKillerReceipt;

int dm2_v1_activate_creature_killer(
    const DM2_V1_CreatureKillerCallbacks *cb,
    int16_t actu_data_lo, int16_t actu_data_hi,
    int16_t actu_x, int16_t actu_y,
    int16_t timer_x, int16_t timer_y,
    int16_t actu_type, int16_t action_type,
    DM2_V1_CreatureKillerReceipt *receipt);

/* ── Shooter receipt ──────────────────────────────────────────────── */

typedef struct {
    int valid;
    int single_projectile;    /* 1 = single, 0 = dual */
    int items_cut;            /* items cut from source tile (item shooter) */
    int items_allocated;      /* items allocated (weapon/missile shooter) */
    int projectiles_queued;   /* SHOOT_ITEM timer(s) enqueued */
    int fail_closed;
    /* Source-owned launch facts decoded before the DB14 transaction gate.
     * These are observations, not ownership: no item or timer is implied
     * until DM2_ALLOC_NEW_DBITEM/DM2_SHOOT_ITEM is bound to live state. */
    int source_fields_decoded;
    int actuator_type;
    int actuator_data;
    int timer_x;
    int timer_y;
    int timer_direction;
    int launch_x;
    int launch_y;
    int launch_direction;
    int second_launch_direction;
    int payload_low;
    int payload_high;
    int projectile_energy;
    int launch_direction_randomized;
    int projectiles_created;
    int source_items_cut;
    int continuation_timers_queued;
    int sound_queued;
    int allocation_fallback_items_moved;
} DM2_V1_ShooterReceipt;

/* ── Item teleport receipt ────────────────────────────────────────── */

typedef struct {
    int valid;
    int items_counted;    /* source items passing direction and type filters */
    int items_moved;      /* items successfully moved to destination */
    int creatures_checked;/* creature possession chains walked */
    int champions_revived;/* matching champion tokens consumed and revived */
    int16_t last_champion_index;
    int recycler_mask_missing; /* 1 = GDAT mask unavailable; source zero-mask no-op */
    int item_type_lookup_failed;
    int charged_items;    /* source MOVE_ITEM_TO charge update applied */
    int fail_closed;
} DM2_V1_ItemTeleportReceipt;

typedef int (*DM2_V1_ReviveChampionFn)(void *ctx, int16_t champion_index);

/* ── Creature generator receipt ───────────────────────────────────── */

typedef struct {
    int valid;
    int creature_allocated;   /* record allocated from pool */
    int creature_placed;      /* placed on destination tile */
    int anim_seq_set;         /* iAnimSeq overridden by actuator delay */
    int sound_queued;         /* teleport sound queued */
    int fail_closed;
} DM2_V1_CreatureGeneratorReceipt;

typedef struct {
    void *context;
    int16_t (*allocate)(void *context, uint16_t creature_type,
                        uint16_t health_multiplier, uint16_t direction,
                        uint16_t x, uint16_t y);
    int (*queue_teleport_noise)(void *context, int map, int x, int y,
                                uint32_t game_tick);
} DM2_V1_CreatureGeneratorCallbacks;

/* ── Ornate animation length callback ─────────────────────────────── */

typedef int16_t (*DM2_V1_GetOrnateAnimLenFn)(void *ctx,
                                              const uint8_t *record,
                                              int is_wall);
typedef void (*DM2_V1_QueueOrnateActivationSoundFn)(
    void *ctx, int16_t actuator_handle, uint8_t *record,
    int map, int x, int y, uint32_t game_tick, int is_wall);
typedef int (*DM2_V1_QueueShooterNoiseFn)(
    void *ctx, uint16_t item, int map, int x, int y, uint32_t game_tick);

/* ── Wall/floor mecha dispatch ─────────────────────────────────────── */

/* Full ACTUATE_WALL_MECHA dispatch: walks the actuator record chain
 * at (map, x, y) and dispatches each actuator by type.  Requires
 * record_pools and dungeon to be valid.
 *
 * `action_type` is the timer's ActionType (0=open/set, 1=close/clear, 2=toggle).
 * `direction` is the timer's Value2 (facing direction 0..3).
 *
 * Source: skevent.cpp:1633-2068 ACTUATE_WALL_MECHA */
int dm2_v1_actuate_wall_mecha(DM2_V1_RecordPoolSet *pool_set,
                              DM2_V1_DungeonData *dungeon,
                              DM2_V1_CaiiArray *caii,
                              const DM2_V1_AssetLoader *asset_loader,
                              DM2_V1_SourceTimerQueue *queue,
                              int map, int x, int y,
                              int action_type, int direction,
                              uint32_t game_tick,
                              DM2_V1_GlobVarState *global_state,
                              const DM2_V1_CreatureKillerCallbacks *creature_killer_cb,
                              DM2_V1_GetOrnateAnimLenFn get_ornate_anim_len,
                              void *ornate_ctx,
                              DM2_V1_QueueOrnateActivationSoundFn queue_ornate_sound,
                              void *ornate_sound_ctx,
                              DM2_V1_ActuatorEventReceipt *receipt);

/* Runtime-owned variant. `rng` is the live session RNG used by source RAND01.
 * The legacy adapter above remains fail-closed for callers without runtime
 * ownership context. */
int dm2_v1_actuate_wall_mecha_with_rng(
                              DM2_V1_RecordPoolSet *pool_set,
                              DM2_V1_DungeonData *dungeon,
                              DM2_V1_CaiiArray *caii,
                              const DM2_V1_AssetLoader *asset_loader,
                              DM2_V1_SourceTimerQueue *queue,
                              int map, int x, int y,
                              int action_type, int direction,
                              uint32_t game_tick,
                              DM2_V1_GlobVarState *global_state,
                              const DM2_V1_CreatureKillerCallbacks *creature_killer_cb,
                              DM2_V1_GetOrnateAnimLenFn get_ornate_anim_len,
                              void *ornate_ctx,
                              DM2_V1_QueueOrnateActivationSoundFn queue_ornate_sound,
                              void *ornate_sound_ctx,
                              DM2_V1_QueueShooterNoiseFn queue_shooter_noise,
                              void *shooter_sound_ctx,
                              DM2_V1_DropRng *rng,
                              DM2_V1_ActuatorEventReceipt *receipt);

/* Runtime-owned wall-mecha variant that binds champion resurrection to the
 * live party owner for the source item-teleporter champion-token branch. */
int dm2_v1_actuate_wall_mecha_with_rng_and_revive(
                              DM2_V1_RecordPoolSet *pool_set,
                              DM2_V1_DungeonData *dungeon,
                              DM2_V1_CaiiArray *caii,
                              const DM2_V1_AssetLoader *asset_loader,
                              DM2_V1_SourceTimerQueue *queue,
                              int map, int x, int y,
                              int action_type, int direction,
                              uint32_t game_tick,
                              DM2_V1_GlobVarState *global_state,
                              const DM2_V1_CreatureKillerCallbacks *creature_killer_cb,
                              DM2_V1_GetOrnateAnimLenFn get_ornate_anim_len,
                              void *ornate_ctx,
                              DM2_V1_QueueOrnateActivationSoundFn queue_ornate_sound,
                              void *ornate_sound_ctx,
                              DM2_V1_QueueShooterNoiseFn queue_shooter_noise,
                              void *shooter_sound_ctx,
                              DM2_V1_DropRng *rng,
                              DM2_V1_ReviveChampionFn revive_champion,
                              void *revive_ctx,
                              DM2_V1_ActuatorEventReceipt *receipt);

/* DOS wall 0x2e allocates through the live DB4/CAII owner. A NULL generator
 * retains the fail-closed adapter used by source-only callers. */
int dm2_v1_actuate_wall_mecha_with_generator(
    DM2_V1_RecordPoolSet *pool_set, DM2_V1_DungeonData *dungeon,
    DM2_V1_CaiiArray *caii, const DM2_V1_AssetLoader *asset_loader,
    DM2_V1_SourceTimerQueue *queue, int map, int x, int y,
    int action_type, int direction, uint32_t game_tick,
    DM2_V1_GlobVarState *global_state,
    const DM2_V1_CreatureKillerCallbacks *creature_killer_cb,
    DM2_V1_GetOrnateAnimLenFn get_ornate_anim_len, void *ornate_ctx,
    DM2_V1_QueueOrnateActivationSoundFn queue_ornate_sound,
    void *ornate_sound_ctx, DM2_V1_QueueShooterNoiseFn queue_shooter_noise,
    void *shooter_sound_ctx, DM2_V1_DropRng *rng,
    DM2_V1_ReviveChampionFn revive_champion, void *revive_ctx,
    const DM2_V1_CreatureGeneratorCallbacks *creature_generator_cb,
    DM2_V1_ActuatorEventReceipt *receipt);

/* Full ACTUATE_FLOOR_MECHA dispatch.
 * Source: skevent.cpp:2072-2232 ACTUATE_FLOOR_MECHA */
int dm2_v1_actuate_floor_mecha(DM2_V1_RecordPoolSet *pool_set,
                               DM2_V1_DungeonData *dungeon,
                               DM2_V1_CaiiArray *caii,
                               const DM2_V1_AssetLoader *asset_loader,
                               DM2_V1_SourceTimerQueue *queue,
                               int map, int x, int y,
                               int action_type, int direction,
                               uint32_t game_tick,
                               DM2_V1_GlobVarState *global_state,
                               const DM2_V1_CreatureKillerCallbacks *creature_killer_cb,
                               DM2_V1_GetOrnateAnimLenFn get_ornate_anim_len,
                               void *ornate_ctx,
                               DM2_V1_QueueOrnateActivationSoundFn queue_ornate_sound,
                               void *ornate_sound_ctx,
                               DM2_V1_DropRng *rng,
                               DM2_V1_ActuatorEventReceipt *receipt);

int dm2_v1_actuate_floor_mecha_with_revive(
                               DM2_V1_RecordPoolSet *pool_set,
                               DM2_V1_DungeonData *dungeon,
                               DM2_V1_CaiiArray *caii,
                               const DM2_V1_AssetLoader *asset_loader,
                               DM2_V1_SourceTimerQueue *queue,
                               int map, int x, int y,
                               int action_type, int direction,
                               uint32_t game_tick,
                               DM2_V1_GlobVarState *global_state,
                               const DM2_V1_CreatureKillerCallbacks *creature_killer_cb,
                               DM2_V1_GetOrnateAnimLenFn get_ornate_anim_len,
                               void *ornate_ctx,
                               DM2_V1_QueueOrnateActivationSoundFn queue_ornate_sound,
                               void *ornate_sound_ctx,
                               DM2_V1_DropRng *rng,
                               DM2_V1_ReviveChampionFn revive_champion,
                               void *revive_ctx,
                               const DM2_V1_CreatureGeneratorCallbacks *creature_generator_cb,
                               DM2_V1_ActuatorEventReceipt *receipt);

/* ACTIVATE_TICK_GENERATOR — queue a tick generator timer.
 * Source: skevent.cpp:357-400 */
int dm2_v1_activate_tick_generator(DM2_V1_RecordPoolSet *pool_set,
                                   DM2_V1_SourceTimerQueue *queue,
                                   const uint8_t *actu_record,
                                   int16_t record_link,
                                   int map, uint32_t game_tick);

/* ACTIVATE_RELAY1 — relay with delay.
 * Source: skevent.cpp:1154-1183 */
int dm2_v1_activate_relay1(DM2_V1_RecordPoolSet *pool_set,
                           DM2_V1_DungeonData *dungeon,
                           DM2_V1_SourceTimerQueue *queue,
                           const uint8_t *actu_record,
                           int timer_action_type,
                           int delay_as_mult,
                           int map, uint32_t game_tick);

/* ACTIVATE_RELAY2 — relay dispatch chain.
 * Source: skevent.cpp:1185-1232 */
int dm2_v1_activate_relay2(DM2_V1_RecordPoolSet *pool_set,
                           DM2_V1_DungeonData *dungeon,
                           DM2_V1_SourceTimerQueue *queue,
                           const uint8_t *actu_record,
                           int timer_action_type,
                           int actu_data_param,
                           int map, uint32_t game_tick);

/* INVOKE_ACTUATOR — decode actuator target and queue a timer message.
 * Source: c_tim_proc.cpp:4367-4392 */
int dm2_v1_invoke_actuator(DM2_V1_SourceTimerQueue *queue,
                           DM2_V1_RecordPoolSet *pool_set,
                           const uint8_t *actu_record,
                           int action_type, int delay_add,
                           int map, uint32_t game_tick);

/* ACTIVATE_SHOOTER fact adapter for callers without runtime ownership.
 * The live wall-mecha transaction is bound by the with_rng owner below.
 * Source: skevent.cpp:1536-1631 */
int dm2_v1_activate_shooter(DM2_V1_RecordPoolSet *pool_set,
                            DM2_V1_DungeonData *dungeon,
                            DM2_V1_SourceTimerQueue *queue,
                            const uint8_t *actu_record,
                            int timer_x, int timer_y,
                            int timer_direction,
                            int map, uint32_t game_tick,
                            DM2_V1_ShooterReceipt *receipt);

/* ACTIVATE_ITEM_TELEPORT — move items between tiles.
 * Source: skevent.cpp:1346-1500 */
/* Where a thing that is put on a tile comes to lie: a pit, stair or teleporter
 * there takes it on (MOVE_RECORD_TO, c_moverec.cpp:480-640).  The session
 * supplies it; without one the thing stays on the tile. */
typedef void (*DM2_V1_ItemDestinationFn)(int16_t item, int *map, int *x,
                                         int *y, int *direction);
void dm2_v1_item_teleport_set_destination(DM2_V1_ItemDestinationFn destination);

int dm2_v1_activate_item_teleport(DM2_V1_RecordPoolSet *pool_set,
                                  DM2_V1_DungeonData *dungeon,
                                  const DM2_V1_AssetLoader *asset_loader,
                                  DM2_V1_SourceTimerQueue *queue,
                                  const uint8_t *actu_record,
                                  int timer_x, int timer_y,
                                  int timer_direction,
                                  int timer_action_type,
                                  int is_floor, int recycler,
                                  int capture, int only_first_item,
                                  int map, uint32_t game_tick,
                                  DM2_V1_DropRng *rng,
                                  DM2_V1_ItemTeleportReceipt *receipt);

/* PUSH_BUTTON_SWITCH — set/clear/toggle the directly addressed Door bit 13.
 * `map` is the active source map of the actuator message.  The original uses
 * GET_ADDRESS_OF_TILE_RECORD(Xcoord, Ycoord), which resolves the first record
 * on that map; it does not search a later DB0 record in the chain.
 * Source: skevent.cpp:2010-2028 */
int dm2_v1_push_button_switch(DM2_V1_RecordPoolSet *pool_set,
                              DM2_V1_DungeonData *dungeon,
                              const uint8_t *actu_record,
                              int map,
                              int action_type,
                              DM2_V1_ActuatorEventReceipt *receipt);

/* Source-order WALL/FLOOR_MECHA arm for a complete 0x46 chain.  The
 * originating tile chain must contain only PUSH_BUTTON_SWITCH records, and
 * every actuator must address the first record of a real DB0 door tile.  All
 * targets are validated before the first bit-13 write. */
int dm2_v1_push_button_switch_chain(
    DM2_V1_RecordPoolSet *pool_set,
    DM2_V1_DungeonData *dungeon,
    int map, int x, int y, int action_type,
    DM2_V1_ActuatorEventReceipt *receipt);

/* CREATURE_GENERATOR — allocate and place a new creature.
 * Source: skevent.cpp:1740-1759, skcrture.cpp:6311-6362 */
int dm2_v1_creature_generator(DM2_V1_RecordPoolSet *pool_set,
                              DM2_V1_DungeonData *dungeon,
                              DM2_V1_SourceTimerQueue *queue,
                              const uint8_t *actu_record,
                              int map, uint32_t game_tick,
                              DM2_V1_CreatureGeneratorReceipt *receipt);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_DM2_V1_ACTUATOR_EVENT_PC34_COMPAT_H */

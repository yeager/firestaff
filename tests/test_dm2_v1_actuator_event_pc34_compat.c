/*
 * test_dm2_v1_actuator_event_pc34_compat.c — unit tests for the DM2
 * actuator event dispatch (ACTUATE_WALL_MECHA / ACTUATE_FLOOR_MECHA).
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dm2_v1_actuator_event_pc34_compat.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_timeline.h"
#include "dm2_v1_tile_record_walk_pc34_compat.h"
#include "dm2_v1_dungeon_loader.h"

/* ── Accessor tests ────────────────────────────────────────────────── */

static void test_actu_accessors(void)
{
    uint8_t r[8];
    memset(r, 0, sizeof(r));

    /* w2: type = 0x20 (relay_1), data = 0x1FF */
    r[2] = 0x20 | ((0x1FF & 0x01) << 7);
    r[3] = (uint8_t)((0x1FF >> 1) & 0xFF);
    assert(dm2_actu_type(r) == 0x20);
    assert(dm2_actu_data(r) == 0x1FF);

    /* set_data round-trip */
    dm2_actu_set_data(r, 42);
    assert(dm2_actu_data(r) == 42);
    assert(dm2_actu_type(r) == 0x20);

    /* w4 fields */
    memset(r, 0, sizeof(r));
    dm2_actu_set_active_status(r, 1);
    assert(dm2_actu_active_status(r) == 1);
    dm2_actu_set_once_only(r, 1);
    assert(dm2_actu_once_only(r) == 1);
    assert(dm2_actu_active_status(r) == 1);

    /* action_type bits 3-4 */
    r[4] = (r[4] & ~(3 << 3)) | (2 << 3);
    assert(dm2_actu_action_type(r) == 2);

    /* delay bits 7-10 of w4 (spans bytes 4 and 5) */
    {
        uint16_t w4 = dm2_actu_w4(r);
        w4 = (w4 & ~(0xFu << 7)) | (5u << 7);
        dm2_actu_set_w4(r, w4);
    }
    assert(dm2_actu_delay(r) == 5);

    /* w6: direction, xcoord, ycoord */
    memset(r, 0, sizeof(r));
    r[6] = (uint8_t)((3u << 4) | (0x1Fu << 6));
    r[7] = (0x1F << 6) >> 8 | (0x1F << 3);
    assert(dm2_actu_direction(r) == 3);

    printf("  PASS: actu_accessors\n");
}

static void test_toggle_message(void)
{
    assert(dm2_toggle_actuator_message(DM2_ACTMSG_OPEN_SET, 0) == 1);
    assert(dm2_toggle_actuator_message(DM2_ACTMSG_CLOSE_CLEAR, 1) == 0);
    assert(dm2_toggle_actuator_message(DM2_ACTMSG_TOGGLE, 0) == 1);
    assert(dm2_toggle_actuator_message(DM2_ACTMSG_TOGGLE, 1) == 0);
    printf("  PASS: toggle_message\n");
}

/* ── INVOKE_ACTUATOR test ──────────────────────────────────────────── */

static void test_invoke_actuator(void)
{
    DM2_V1_SourceTimerQueue queue;
    uint8_t actu[8];

    dm2_v1_source_timer_queue_init(&queue);
    memset(actu, 0, sizeof(actu));

    /* Set target: x=10, y=15, direction=2 */
    uint16_t w6 = (2 << 4) | (10 << 6) | (15 << 11);
    actu[6] = (uint8_t)(w6 & 0xFF);
    actu[7] = (uint8_t)(w6 >> 8);

    assert(dm2_v1_invoke_actuator(&queue, NULL, actu, DM2_ACTMSG_TOGGLE, 5, 0, 100) == 1);
    assert(queue.count == 1);
    assert(queue.timers[0].type == 0x04);
    assert(dm2_v1_invoke_actuator(&queue, NULL, actu, DM2_ACTMSG_TOGGLE,
                                  5, 0, 100) == 1);
    assert(queue.count == 2);
    assert(queue.source_indices[0] != queue.source_indices[1]);

    printf("  PASS: invoke_actuator\n");
}

/* ── ACTIVATE_TICK_GENERATOR test ──────────────────────────────────── */

static void test_activate_tick_generator(void)
{
    DM2_V1_SourceTimerQueue queue;
    uint8_t actu[8];

    dm2_v1_source_timer_queue_init(&queue);
    memset(actu, 0, sizeof(actu));

    /* type = TICK_GENERATOR (0x1e), data = 10 */
    actu[2] = 0x1E;
    dm2_actu_set_data(actu, 10);

    int16_t handle = 0x0C05; /* db3, index 5 */
    assert(dm2_v1_activate_tick_generator(NULL, &queue, actu, handle, 0, 1000) == 1);
    assert(queue.count == 1);
    assert(queue.timers[0].type == DM2_V1_TIMER_TICK_GENERATOR);
    assert(queue.timers[0].value_a == handle);

    /* data = 0 should NOT queue */
    dm2_v1_source_timer_queue_init(&queue);
    dm2_actu_set_data(actu, 0);
    assert(dm2_v1_activate_tick_generator(NULL, &queue, actu, handle, 0, 1000) == 1);
    assert(queue.count == 0);

    printf("  PASS: activate_tick_generator\n");
}

/* ── ACTIVATE_RELAY1 test ──────────────────────────────────────────── */

static void test_activate_relay1(void)
{
    DM2_V1_SourceTimerQueue queue;
    uint8_t actu[8];

    dm2_v1_source_timer_queue_init(&queue);
    memset(actu, 0, sizeof(actu));

    /* Set data=50, delay=3, target x=5,y=8,dir=1 */
    actu[2] = DM2_ACTU_RELAY_1;
    dm2_actu_set_data(actu, 50);
    /* delay bits 7-10 of w4 */
    {
        uint16_t w4 = dm2_actu_w4(actu);
        w4 = (w4 & ~(0xFu << 7)) | (3u << 7);
        dm2_actu_set_w4(actu, w4);
    }
    /* target coords in w6 */
    uint16_t w6 = (1 << 4) | (5 << 6) | (8 << 11);
    actu[6] = (uint8_t)(w6 & 0xFF);
    actu[7] = (uint8_t)(w6 >> 8);

    assert(dm2_v1_activate_relay1(NULL, NULL, &queue, actu,
                                   DM2_ACTMSG_OPEN_SET, 0,
                                   0, 1000) == 1);
    assert(queue.count == 1);
    assert(queue.timers[0].type == 0x04);

    /* Once-only guard: set once_only=1, revert=0, action=1 -> should block */
    dm2_v1_source_timer_queue_init(&queue);
    dm2_actu_set_once_only(actu, 1);
    assert(dm2_v1_activate_relay1(NULL, NULL, &queue, actu,
                                   1, 0, 0, 1000) == 1);
    assert(queue.count == 0);

    printf("  PASS: activate_relay1\n");
}

/* ── NULL safety tests ─────────────────────────────────────────────── */

static void test_null_safety(void)
{
    DM2_V1_ActuatorEventReceipt receipt;

    assert(dm2_v1_actuate_wall_mecha(NULL, NULL, NULL, NULL, NULL,
                                      0, 0, 0, 0, 0, 0, NULL,
                                      NULL, NULL, NULL, NULL, NULL,
                                      &receipt) == 0);
    assert(receipt.fail_closed == 1);

    assert(dm2_v1_actuate_floor_mecha(NULL, NULL, NULL, NULL, NULL,
                                       0, 0, 0, 0, 0, 0, NULL,
                                       NULL, NULL, NULL, NULL, NULL,
                                       NULL, &receipt) == 0);
    assert(receipt.fail_closed == 1);

    assert(dm2_v1_invoke_actuator(NULL, NULL, NULL, 0, 0, 0, 0) == 0);
    assert(dm2_v1_activate_tick_generator(NULL, NULL, NULL, 0, 0, 0) == 0);

    printf("  PASS: null_safety\n");
}

static void test_dos_floor_party_move_decode(void)
{
    uint8_t record[8] = {0};
    DM2_V1_ActuatorEventReceipt receipt;
    uint16_t w6 = (uint16_t)((19u << 6) | (23u << 11));
    record[2] = DM2_ACTU_CREATURE_GENERATOR;
    record[6] = (uint8_t)w6;
    record[7] = (uint8_t)(w6 >> 8);
    memset(&receipt, 0, sizeof(receipt));
    dm2_actu_set_w4(record, (uint16_t)(2u << 11));
    assert(dm2_v1_decode_dos_floor_party_move(NULL, record, 4, 5, &receipt));
    assert(receipt.floor_party_move_invoked == 1);
    assert(receipt.floor_party_move_x == 4 && receipt.floor_party_move_y == 5);
    assert(receipt.floor_party_move_direction == 2);
    assert(receipt.floor_party_move_relative == 1);
    dm2_actu_set_w4(record, (uint16_t)(0x24u | (3u << 11)));
    assert(dm2_v1_decode_dos_floor_party_move(NULL, record, 4, 5, &receipt));
    assert(receipt.floor_party_move_invoked == 2);
    assert(receipt.floor_party_move_x == 19 && receipt.floor_party_move_y == 23);
    assert(receipt.floor_party_move_direction == 3);
    assert(receipt.floor_party_move_relative == 0);
}

/* The generic generator used to manufacture a DB4 record with a fixed
 * health multiplier/base HP and a tick-derived direction.  A real actuator
 * record does not own those values; until the complete ALLOC_NEW_CREATURE
 * handoff is bound, even structurally present inputs must leave every pool
 * and timer unchanged. */
static void test_creature_generator_fails_closed(void)
{
    DM2_V1_RecordPoolSet pools;
    DM2_V1_DungeonData dungeon;
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_CreatureGeneratorReceipt receipt;
    uint8_t actu[8];

    memset(&pools, 0, sizeof(pools));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(&receipt, 0, sizeof(receipt));
    memset(actu, 0, sizeof(actu));
    actu[2] = DM2_ACTU_CREATURE_GENERATOR;
    dm2_actu_set_data(actu, 7u);
    dm2_v1_source_timer_queue_init(&queue);

    assert(dm2_v1_creature_generator(&pools, &dungeon, &queue, actu,
                                      0, 123u, &receipt) == 0);
    assert(receipt.fail_closed == 1);
    assert(receipt.creature_allocated == 0);
    assert(receipt.creature_placed == 0);
    assert(queue.count == 0);

    printf("  PASS: creature_generator_fails_closed\n");
}

/* A structurally valid shooter actuator is not enough to authorize the
 * source DB14/DB-item + DM2_STEP_MISSILE transaction.  The runtime must leave
 * ownership untouched, while retaining the source launch facts for the
 * eventual owner handoff. */
static void test_shooter_fails_closed_without_db14_owner(void)
{
    DM2_V1_RecordPoolSet pools;
    DM2_V1_DungeonData dungeon;
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_ShooterReceipt receipt;
    uint8_t actu[8];

    memset(&pools, 0, sizeof(pools));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(&receipt, 0, sizeof(receipt));
    memset(actu, 0, sizeof(actu));
    actu[2] = DM2_ACTU_WEAPON_SHOOTER;
    dm2_actu_set_data(actu, 0x12u);
    actu[6] = 0x32u;
    actu[7] = 0xA5u;
    dm2_v1_source_timer_queue_init(&queue);

    assert(dm2_v1_activate_shooter(&pools, &dungeon, &queue, actu,
                                    6, 14, 1, 5, 100u, &receipt) == 0);
    assert(receipt.valid == 1);
    assert(receipt.fail_closed == 1);
    assert(receipt.items_allocated == 0);
    assert(receipt.projectiles_queued == 0);
    assert(receipt.source_fields_decoded == 1);
    assert(receipt.actuator_type == DM2_ACTU_WEAPON_SHOOTER);
    assert(receipt.actuator_data == 0x12);
    assert(receipt.timer_x == 6 && receipt.timer_y == 14);
    assert(receipt.timer_direction == 1);
    assert(receipt.launch_x == 7 && receipt.launch_y == 14);
    assert(receipt.launch_direction == 3);
    assert(receipt.second_launch_direction == 0);
    assert(receipt.payload_low == 0x53 && receipt.payload_high == 0x0A);
    assert(receipt.projectile_energy == 100);
    assert(receipt.single_projectile == 0);
    assert(receipt.launch_direction_randomized == 0);
    assert(queue.count == 0);

    /* The source dispatch has six shooter classes. Exercise every one at
     * the production boundary: source launch facts may be receipted, but
     * none may allocate DB14 or enqueue SHOOT_ITEM before the shared
     * record/timer owner is imported. */
    {
        static const uint8_t shooter_types[] = {
            DM2_ACTU_SOME_SHOOTER, DM2_ACTU_MISSILE_SHOOTER,
            DM2_ACTU_WEAPON_SHOOTER, DM2_ACTU_MISSILE_SHOOTER_2,
            DM2_ACTU_ITEM_SHOOTER, DM2_ACTU_ITEM_SHOOTER_X2
        };
        for (size_t i = 0u; i < sizeof(shooter_types); ++i) {
            memset(&receipt, 0, sizeof(receipt));
            memset(&queue, 0, sizeof(queue));
            dm2_v1_source_timer_queue_init(&queue);
            memset(actu, 0, sizeof(actu));
            actu[2] = shooter_types[i];
            dm2_actu_set_data(actu, 0x12u);
            actu[6] = 0x32u;
            actu[7] = 0xA5u;
            assert(dm2_v1_activate_shooter(
                       &pools, &dungeon, &queue, actu,
                       6, 14, 1, 5, 100u, &receipt) == 0);
            assert(receipt.valid == 1 && receipt.fail_closed == 1 &&
                   receipt.source_fields_decoded == 1 &&
                   receipt.actuator_type == shooter_types[i] &&
                   receipt.projectile_energy == 100 &&
                   receipt.items_allocated == 0 &&
                   receipt.projectiles_queued == 0 && queue.count == 0);
        }
    }

    printf("  PASS: shooter_fails_closed_without_db14_owner\n");
}

/* ── Handle helpers ────────────────────────────────────────────────── */

static void test_handle_helpers(void)
{
    /* ObjectID packs DB type in bits 10-13 and direction in bits 14-15;
     * source record index bits must not leak into direction. */
    for (int direction = 0; direction < 4; ++direction) {
        int16_t h = (int16_t)((direction << 14) | (3 << 10) | 42);
        if (dm2_handle_db_type(h) != 3 || dm2_handle_dir(h) != direction) {
            fprintf(stderr, "FAIL: ObjectID direction %d was decoded incorrectly\n",
                    direction);
            exit(EXIT_FAILURE);
        }
    }

    printf("  PASS: handle_helpers\n");
}

/* ── New actuator type constants ──────────────────────────────────── */

static void test_new_actuator_types(void)
{
    assert(DM2_ACTU_CROSS_SCENE == 0x27);
    assert(DM2_ACTU_CREATURE_AI_STATE == 0x28);
    assert(DM2_ACTU_CREATURE_ANIMATOR == 0x3A);
    assert(DM2_ACTU_CREATURE_DIRECTION == 0x42);

    /* TOGGLE_ACTUATOR_MESSAGE on an actuator record's once_only field:
     * this is what CROSS_SCENE does via dm2_toggle_actuator_message */
    uint8_t rec[8];
    memset(rec, 0, sizeof(rec));
    rec[2] = DM2_ACTU_CROSS_SCENE;

    dm2_actu_set_once_only(rec, 0);
    assert(dm2_actu_once_only(rec) == 0);
    dm2_actu_set_once_only(rec,
        dm2_toggle_actuator_message(0, dm2_actu_once_only(rec)));
    assert(dm2_actu_once_only(rec) == 1);

    dm2_actu_set_once_only(rec,
        dm2_toggle_actuator_message(2, dm2_actu_once_only(rec)));
    assert(dm2_actu_once_only(rec) == 0);

    dm2_actu_set_once_only(rec, 1);
    dm2_actu_set_once_only(rec,
        dm2_toggle_actuator_message(1, dm2_actu_once_only(rec)));
    assert(dm2_actu_once_only(rec) == 0);

    printf("  PASS: new_actuator_types\n");
}

/* ── Main ──────────────────────────────────────────────────────────── */

/* ── Creature killer mock callbacks ───────────────────────────────── */

typedef struct {
    int get_creature_calls;
    int type_match_calls;
    int set_ai_calls;
    int attack_calls;
    uint16_t last_creature_rec;
    int32_t last_damage;
} CKMockCtx;

static uint16_t ck_mock_get_creature(void *ctx, int16_t x, int16_t y) {
    CKMockCtx *m = (CKMockCtx *)ctx;
    m->get_creature_calls++;
    if (x == 3 && y == 3) return 42;
    return 0xFFFFu;
}

static int ck_mock_type_matches(void *ctx, uint16_t rec, uint16_t type) {
    CKMockCtx *m = (CKMockCtx *)ctx;
    m->type_match_calls++;
    (void)type;
    return (rec == 42) ? 1 : 0;
}

static void ck_mock_set_ai(void *ctx, uint16_t rec,
                            int16_t x, int16_t y, int16_t state, int16_t val) {
    CKMockCtx *m = (CKMockCtx *)ctx;
    m->set_ai_calls++;
    m->last_creature_rec = rec;
    (void)x; (void)y; (void)state; (void)val;
}

static void ck_mock_attack(void *ctx, uint16_t rec,
                            int16_t x, int16_t y, int32_t damage,
                            int16_t hp, int16_t flags) {
    CKMockCtx *m = (CKMockCtx *)ctx;
    m->attack_calls++;
    m->last_creature_rec = rec;
    m->last_damage = damage;
    (void)x; (void)y; (void)hp; (void)flags;
}

static void test_creature_killer(void)
{
    DM2_V1_CreatureKillerReceipt receipt;
    CKMockCtx mock;
    DM2_V1_CreatureKillerCallbacks cb;
    int ret;

    printf("  creature_killer: ");

    /* NULL safety */
    ret = dm2_v1_activate_creature_killer(NULL, 0, 0, 0, 0, 0, 0, 0, 0, NULL);
    assert(ret == 0);

    memset(&receipt, 0, sizeof(receipt));
    ret = dm2_v1_activate_creature_killer(NULL, 0, 0, 0, 0, 0, 0, 0, 0, &receipt);
    assert(ret == 0);
    assert(receipt.valid == 0);

    /* Set up callbacks */
    memset(&mock, 0, sizeof(mock));
    memset(&cb, 0, sizeof(cb));
    cb.ctx = &mock;
    cb.map_width = 10;
    cb.map_height = 10;
    cb.get_creature_at = ck_mock_get_creature;
    cb.creature_type_matches = ck_mock_type_matches;
    cb.set_creature_ai_state = ck_mock_set_ai;
    cb.attack_creature = ck_mock_attack;

    /* Type 0x0b (CREATURE_KILLER) with actu_data_lo=2: set AI state */
    memset(&mock, 0, sizeof(mock));
    /* actu at (3,3), timer at (3,3) -> 1x1 area scanning just (3,3) */
    ret = dm2_v1_activate_creature_killer(&cb, 2, 0, 3, 3, 3, 3, 0x0b, 0, &receipt);
    assert(ret == 1);
    assert(receipt.valid == 1);
    assert(receipt.cells_scanned == 1);
    assert(receipt.creatures_found == 1);
    assert(mock.set_ai_calls == 1);
    assert(mock.last_creature_rec == 42);

    /* Type 0x28 (CREATURE_AI_STATE): attack creature */
    memset(&mock, 0, sizeof(mock));
    ret = dm2_v1_activate_creature_killer(&cb, 5, 0, 3, 3, 3, 3, 0x28, 1, &receipt);
    assert(ret == 1);
    assert(receipt.valid == 1);
    assert(mock.attack_calls == 1);
    assert(mock.last_damage == (5 | 0x8000)); /* action_type != 0 -> OR 0x8000 */

    /* Type 0x0b with actu_data_lo=0: skip (continue, no AI state set) */
    memset(&mock, 0, sizeof(mock));
    ret = dm2_v1_activate_creature_killer(&cb, 0, 0, 3, 3, 3, 3, 0x0b, 0, &receipt);
    assert(ret == 1);
    assert(mock.set_ai_calls == 0);

    /* Type 0x0b with actu_data_lo=1: skip (continue, no AI state set) */
    memset(&mock, 0, sizeof(mock));
    ret = dm2_v1_activate_creature_killer(&cb, 1, 0, 3, 3, 3, 3, 0x0b, 0, &receipt);
    assert(ret == 1);
    assert(mock.set_ai_calls == 0);

    /* Type 0x0b with actu_data_lo=3: early return (unknown value) */
    memset(&mock, 0, sizeof(mock));
    ret = dm2_v1_activate_creature_killer(&cb, 3, 0, 3, 3, 3, 3, 0x0b, 0, &receipt);
    assert(ret == 1);
    assert(mock.set_ai_calls == 0);

    printf("PASS\n");
}

/* ── Wall and floor dispatch through a one-tile synthetic map ─────── */

/* One 1x1 map whose only tile carries one actuator record (DB3).  This is
 * mechanics only; it says nothing about any edition's dungeon. */
typedef struct {
    uint8_t raw[64];
    uint8_t record[8];
    DM2_V1_DungeonData dungeon;
    DM2_V1_RecordPoolSet pools;
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_DropRng rng;
} DispatchFixture;

static void dispatch_fixture(DispatchFixture *f, uint8_t tile, int type,
                             int data)
{
    const uint16_t handle = 3u << 10;
    memset(f, 0, sizeof(*f));
    f->dungeon.level_count = 1;
    f->dungeon.level_widths[0] = 1;
    f->dungeon.level_heights[0] = 1;
    f->dungeon.square_bytes = 1;
    f->dungeon.column_index_base = 16;
    f->dungeon.square_first_thing_base = 32;
    f->dungeon.square_first_thing_count = 1;
    f->dungeon.raw_data = f->raw;
    f->dungeon.raw_size = (int)sizeof(f->raw);
    f->raw[0] = (uint8_t)(tile | 0x10u);
    f->raw[32] = (uint8_t)handle;
    f->raw[33] = (uint8_t)(handle >> 8);
    f->record[0] = 0xfeu; /* OBJECT_END_MARKER */
    f->record[1] = 0xffu;
    f->record[2] = (uint8_t)type;
    dm2_actu_set_data(f->record, (uint16_t)data);
    f->pools.pools[3].record_size = 8;
    f->pools.pools[3].record_count = 1;
    f->pools.pools[3].bytes = f->record;
    f->pools.valid = 1;
    dm2_v1_source_timer_queue_init(&f->queue);
    dm2_v1_drops_rng_init(&f->rng);
}

static int dispatch_wall(DispatchFixture *f, int action,
                         DM2_V1_ActuatorEventReceipt *receipt)
{
    memset(receipt, 0, sizeof(*receipt));
    return dm2_v1_actuate_wall_mecha_with_rng(
        &f->pools, &f->dungeon, NULL, NULL, &f->queue, 0, 0, 0, action, 0,
        100u, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, &f->rng,
        receipt);
}

static void test_tick_generator_starts_once(void)
{
    DispatchFixture f;
    DM2_V1_ActuatorEventReceipt receipt;
    dispatch_fixture(&f, 0, DM2_ACTU_TICK_GENERATOR, 10);
    assert(dispatch_wall(&f, DM2_ACTMSG_OPEN_SET, &receipt));
    assert(f.queue.count == 1);
    assert(dm2_actu_active_status(f.record) == 1);
    assert(dispatch_wall(&f, DM2_ACTMSG_OPEN_SET, &receipt));
    assert(f.queue.count == 1);
    printf("  PASS: tick_generator_starts_once\n");
}

static void test_finite_relay_chance(void)
{
    DispatchFixture f;
    DM2_V1_ActuatorEventReceipt receipt;
    int relayed = 0;
    /* 450 relays half of the messages. */
    dispatch_fixture(&f, 0, DM2_ACTU_FINITE_RELAY, 450);
    for (int i = 0; i < 400; ++i) {
        dm2_v1_source_timer_queue_init(&f.queue);
        assert(dispatch_wall(&f, DM2_ACTMSG_OPEN_SET, &receipt));
        relayed += (int)f.queue.count;
    }
    assert(relayed > 140 && relayed < 260);
    printf("  PASS: finite_relay_chance\n");
}

static void test_creature_direction_reports_target(void)
{
    DispatchFixture f;
    DM2_V1_ActuatorEventReceipt receipt;
    const uint16_t w6 = (uint16_t)((5u << 6) | (9u << 11));
    dispatch_fixture(&f, 1u << 5, DM2_ACTU_CREATURE_DIRECTION, 7);
    f.record[6] = (uint8_t)w6;
    f.record[7] = (uint8_t)(w6 >> 8);
    memset(&receipt, 0, sizeof(receipt));
    assert(dm2_v1_actuate_floor_mecha(
        &f.pools, &f.dungeon, NULL, NULL, &f.queue, 0, 0, 0,
        DM2_ACTMSG_OPEN_SET, 0, 100u, NULL, NULL, NULL, NULL, NULL, NULL,
        &f.rng, &receipt));
    assert(receipt.creature_turn_count == 1);
    assert(receipt.creature_turn[0].x == 5 && receipt.creature_turn[0].y == 9);
    assert(receipt.creature_turn[0].direction == 3);
    printf("  PASS: creature_direction_reports_target\n");
}

/* Floor texts 0x13/0x16 bring a creature back, 0x17 makes a noise
 * (SKULLWIN/c_tim_proc.cpp:3400-3470); none of them changes visibility. */
static void test_floor_text_effects(void)
{
    static const struct { unsigned use, visible; uint32_t base; } wait[] = {
        {0x13, 0, 0x200}, {0x13, 1, 0x800}, {0x16, 0, 0x2000},
        {0x16, 1, 0x4000}};
    DispatchFixture f;
    DM2_V1_ActuatorEventReceipt receipt;
    for (size_t i = 0; i < sizeof(wait) / sizeof(wait[0]); ++i) {
        const uint16_t w2 = (uint16_t)((wait[i].use << 11) | (0x41u << 3) |
                                       2u | wait[i].visible);
        dispatch_fixture(&f, 1u << 5, 0, 0);
        f.pools.pools[2] = f.pools.pools[3];
        f.pools.pools[2].record_size = 4;
        f.raw[33] = 2u << 2; /* the tile's thing is text 0 */
        f.record[2] = (uint8_t)w2;
        f.record[3] = (uint8_t)(w2 >> 8);
        for (int action = 1; action >= 0; --action) {
            memset(&receipt, 0, sizeof(receipt));
            assert(dm2_v1_actuate_floor_mecha(
                &f.pools, &f.dungeon, NULL, NULL, &f.queue, 0, 0, 0,
                action, 0, 100u, NULL, NULL, NULL, NULL, NULL, NULL,
                &f.rng, &receipt));
            assert(f.queue.count == (action == 0 ? 1u : 0u));
        }
        {
            const DM2_V1_SourceTimer *timer = &f.queue.timers[0];
            const uint32_t due = timer->ticks_and_map & 0xffffffu;
            assert(timer->type == 0x5e);
            assert((uint16_t)timer->value_b == 0x4100u);
            assert(due >= 100u + wait[i].base &&
                   due < 100u + 3u * wait[i].base);
        }
        assert((f.record[2] & 1u) == wait[i].visible);
    }
    f.record[2] = (uint8_t)((0x21u << 3) | 2u);
    f.record[3] = (uint8_t)(((0x17u << 11) | (0x21u << 3)) >> 8);
    memset(&receipt, 0, sizeof(receipt));
    assert(dm2_v1_actuate_floor_mecha(
        &f.pools, &f.dungeon, NULL, NULL, &f.queue, 0, 0, 0,
        DM2_ACTMSG_OPEN_SET, 0, 100u, NULL, NULL, NULL, NULL, NULL, NULL,
        &f.rng, &receipt));
    assert(receipt.text_noise_count == 1 && receipt.text_noise[0] == 0x21);
    printf("  PASS: floor_text_effects\n");
}

int main(void)
{
    printf("test_dm2_v1_actuator_event_pc34_compat:\n");
    test_actu_accessors();
    test_toggle_message();
    test_invoke_actuator();
    test_activate_tick_generator();
    test_activate_relay1();
    test_null_safety();
    test_dos_floor_party_move_decode();
    test_creature_generator_fails_closed();
    test_shooter_fails_closed_without_db14_owner();
    test_handle_helpers();
    test_new_actuator_types();
    test_creature_killer();
    test_tick_generator_starts_once();
    test_finite_relay_chance();
    test_creature_direction_reports_target();
    test_floor_text_effects();
    printf("All actuator event tests passed.\n");
    return 0;
}

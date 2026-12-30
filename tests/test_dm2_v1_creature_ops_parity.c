/* Tests for DM2 V1 creature ops parity with skproject c_creature.cpp.
 * Covers: CAN_HANDLE_ITEM_IN, CREATURE_ATTACKS_PARTY, KILL_ON_TIMER_POSITION,
 *         CREATURE_SHOOT_ITEM, DM2_1B7D5 (CREATE_CLOUD). */

#include "dm2_v1_creature_ops_pc34_compat.h"
#include "dm2_v1_creature_attacks_player_pc34_compat.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- Shared mock state ---- */
static int16_t g_rand16_val;
static int16_t mock_rand16(void *ctx, int16_t max)
{
    (void)ctx; (void)max;
    return g_rand16_val;
}

/* ==== CAN_HANDLE_ITEM_IN tests ==== */

/* Chain: record 0x1400 (type 5, dir 0) -> 0x2400 (type 9, dir 0) -> 0xFFFE */
static int16_t chi_next(void *ctx, uint16_t rw)
{
    (void)ctx;
    if (rw == 0x1400) return (int16_t)0x2400u; /* type 5 -> type 9 */
    return (int16_t)0xFFFEu;
}

static int chi_handle_all(void *ctx, uint16_t rw, int16_t ctype)
{
    (void)ctx; (void)rw; (void)ctype;
    return 1;
}

static int chi_handle_none(void *ctx, uint16_t rw, int16_t ctype)
{
    (void)ctx; (void)rw; (void)ctype;
    return 0;
}

static void test_chi_finds_first_matching(void)
{
    DM2_V1_CreatureHandleCallbacks cb = { chi_next, chi_handle_all };
    int16_t r = dm2_v1_creature_can_handle_item_in(0, 0x1400, 0xFF, &cb, NULL);
    assert((uint16_t)r == 0x1400u);
    printf("  PASS: chi_finds_first_matching\n");
}

static void test_chi_skips_non_item_types(void)
{
    /* Type 2 (db_type=2, not in 5..13 or ==9): record 0x0800 */
    DM2_V1_CreatureHandleCallbacks cb = { chi_next, chi_handle_all };
    /* Chain starts with type 2, which should be skipped */
    int16_t r = dm2_v1_creature_can_handle_item_in(0, (int16_t)0x0800u, 0xFF, &cb, NULL);
    /* Should return 0xFFFE since next after 0x0800 is not in our mock chain */
    assert((uint16_t)r == 0xFFFEu);
    printf("  PASS: chi_skips_non_item_types\n");
}

static void test_chi_direction_filter(void)
{
    DM2_V1_CreatureHandleCallbacks cb = { chi_next, chi_handle_all };
    /* 0x1400 has direction (bits 14-15) = 0. Filter for direction 1 should skip it. */
    int16_t r = dm2_v1_creature_can_handle_item_in(0, 0x1400, 1, &cb, NULL);
    /* Second item 0x2400 also has dir 0, should skip too, end chain */
    assert((uint16_t)r == 0xFFFEu);

    /* Filter for direction 0 should find 0x1400 */
    r = dm2_v1_creature_can_handle_item_in(0, 0x1400, 0, &cb, NULL);
    assert((uint16_t)r == 0x1400u);
    printf("  PASS: chi_direction_filter\n");
}

static void test_chi_empty_chain(void)
{
    DM2_V1_CreatureHandleCallbacks cb = { chi_next, chi_handle_all };
    int16_t r = dm2_v1_creature_can_handle_item_in(0, (int16_t)0xFFFEu, 0xFF, &cb, NULL);
    assert((uint16_t)r == 0xFFFEu);
    printf("  PASS: chi_empty_chain\n");
}

static void test_chi_handle_rejected(void)
{
    DM2_V1_CreatureHandleCallbacks cb = { chi_next, chi_handle_none };
    int16_t r = dm2_v1_creature_can_handle_item_in(0, 0x1400, 0xFF, &cb, NULL);
    assert((uint16_t)r == 0xFFFEu);
    printf("  PASS: chi_handle_rejected\n");
}

/* ==== KILL_ON_TIMER_POSITION tests ==== */
static int g_kill_deleted;
static int g_kill_flag;
static void kill_mock_delete(void *ctx, uint16_t x, uint16_t y, int p1, int p2)
{
    (void)ctx;
    g_kill_deleted = (int)((x << 8) | y);
    assert(p1 == 0);
    assert(p2 == 1);
}

static void test_kill_on_timer_basic(void)
{
    g_kill_deleted = 0;
    g_kill_flag = 0;
    DM2_V1_CreatureKillCallbacks cb = { kill_mock_delete, &g_kill_flag };
    dm2_v1_creature_kill_on_timer_position(10, 15, &cb, NULL);
    assert(g_kill_deleted == ((10 << 8) | 15));
    assert(g_kill_flag == 1);
    printf("  PASS: kill_on_timer_basic\n");
}

static void test_kill_on_timer_null_flag(void)
{
    g_kill_deleted = 0;
    DM2_V1_CreatureKillCallbacks cb = { kill_mock_delete, NULL };
    dm2_v1_creature_kill_on_timer_position(3, 7, &cb, NULL);
    assert(g_kill_deleted == ((3 << 8) | 7));
    printf("  PASS: kill_on_timer_null_flag\n");
}

/* ==== CREATE_CLOUD (DM2_1B7D5) tests ==== */
static int g_cloud_spell_id;
static uint16_t g_cloud_strength;
static uint16_t g_cloud_x, g_cloud_y;
static int g_cloud_param;
static int cloud_create(void *ctx, int spell_id, uint16_t strength,
                        uint16_t x, uint16_t y, int param)
{
    (void)ctx;
    g_cloud_spell_id = spell_id;
    g_cloud_strength = strength;
    g_cloud_x = x;
    g_cloud_y = y;
    g_cloud_param = param;
    return 1;
}

static void test_create_cloud_params(void)
{
    g_rand16_val = 10; /* RAND16(40) returns 10 -> strength = 30 */
    DM2_V1_CreateCloudCallbacks cb = { mock_rand16, cloud_create };
    int r = dm2_v1_creature_create_cloud(5, 8, &cb, NULL);
    assert(r == 1);
    assert(g_cloud_spell_id == (int)0xFF8E);
    assert(g_cloud_strength == 30); /* 10 + 20 */
    assert(g_cloud_x == 5);
    assert(g_cloud_y == 8);
    assert(g_cloud_param == 0xFF);
    printf("  PASS: create_cloud_params\n");
}

static void test_create_cloud_max(void)
{
    g_rand16_val = 39; /* max from RAND16(40) -> strength = 59 */
    DM2_V1_CreateCloudCallbacks cb = { mock_rand16, cloud_create };
    dm2_v1_creature_create_cloud(0, 0, &cb, NULL);
    assert(g_cloud_strength == 59);
    printf("  PASS: create_cloud_max\n");
}

static void test_create_cloud_min(void)
{
    g_rand16_val = 0; /* min -> strength = 20 */
    DM2_V1_CreateCloudCallbacks cb = { mock_rand16, cloud_create };
    dm2_v1_creature_create_cloud(0, 0, &cb, NULL);
    assert(g_cloud_strength == 20);
    printf("  PASS: create_cloud_min\n");
}

/* ==== CREATURE_SHOOT_ITEM tests ==== */
static int16_t g_shoot_find_result;
static int16_t shoot_find(void *ctx, int8_t cap, uint16_t inv, int filter)
{
    (void)ctx; (void)cap; (void)inv; (void)filter;
    return g_shoot_find_result;
}

static uint16_t g_shoot_cut_record;
static void shoot_cut(void *ctx, uint16_t rec, uint16_t *from, int x, int y)
{
    (void)ctx; (void)from; (void)x; (void)y;
    g_shoot_cut_record = rec;
}

static int16_t shoot_between(int16_t lo, int16_t hi, int16_t val)
{
    if (val < lo) return lo;
    if (val > hi) return hi;
    return val;
}

static uint16_t g_shot_item;
static uint8_t g_shot_damage;
static int g_shot_type;
static void shoot_item(void *ctx, uint16_t item, uint16_t x, uint16_t y,
                       int dir, int face, uint8_t dmg, uint8_t spd, int type)
{
    (void)ctx; (void)x; (void)y; (void)dir; (void)face; (void)spd;
    g_shot_item = item;
    g_shot_damage = dmg;
    g_shot_type = type;
}

static void test_shoot_item_no_ammo(void)
{
    g_shoot_find_result = (int16_t)0xFFFEu;
    DM2_V1_CreatureShootCallbacks cb = { shoot_find, shoot_cut, mock_rand16,
                                          shoot_between, shoot_item };
    DM2_V1_CreatureShootState st = { 0, 0x1000, 5, 8, 0, 1, 20, 4 };
    int r = dm2_v1_creature_shoot_item(&st, &cb, NULL);
    assert(r == 1); /* No ammo -> fail */
    printf("  PASS: shoot_item_no_ammo\n");
}

static void test_shoot_item_success(void)
{
    g_shoot_find_result = 0x1800; /* found item */
    g_rand16_val = 3;
    DM2_V1_CreatureShootCallbacks cb = { shoot_find, shoot_cut, mock_rand16,
                                          shoot_between, shoot_item };
    DM2_V1_CreatureShootState st = { 0, 0x1000, 5, 8, 2, 1, 40, 4 };
    int r = dm2_v1_creature_shoot_item(&st, &cb, NULL);
    assert(r == 0);
    assert(g_shoot_cut_record == 0x1800u);
    assert(g_shot_item == 0x1800u);
    assert(g_shot_type == 0x08);
    /* Damage: base = 40/4+1=11, +rand(11)=3 -> 14, +rand(14)=3 -> 17
     * between(20,255,17) = 20 */
    assert(g_shot_damage == 20);
    printf("  PASS: shoot_item_success\n");
}

/* ==== CREATURE_ATTACKS_PARTY tests (receipt-based API) ==== */
#include "dm2_v1_creature_attacks_party_pc34_compat.h"

static int16_t cap_abs(int16_t v) { return v < 0 ? (int16_t)-v : v; }
static int16_t g_vector_dir;
static int16_t cap_vector_dir(void *ctx, int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    (void)ctx; (void)x1; (void)y1; (void)x2; (void)y2;
    return g_vector_dir;
}
static int16_t cap_randdir_val;
static int16_t cap_randdir(void *ctx) { (void)ctx; return cap_randdir_val; }
static int g_randbit_val;
static int cap_randbit(void *ctx) { (void)ctx; return g_randbit_val; }
static int16_t cap_rand_full_val;
static int16_t cap_rand_full(void *ctx) { (void)ctx; return cap_rand_full_val; }
static int16_t cap_min(int16_t a, int16_t b) { return a < b ? a : b; }
static int16_t g_player_at_pos;
static int16_t cap_get_player(void *ctx, uint8_t pos)
{
    (void)ctx; (void)pos;
    return g_player_at_pos;
}
static int16_t g_find_hero_result;
static int16_t cap_find_hero(void *ctx, uint16_t x, uint16_t y, int16_t f)
{
    (void)ctx; (void)x; (void)y; (void)f;
    return g_find_hero_result;
}
static int16_t g_attack_player_result;
static int g_attack_player_hero;
static int16_t cap_attacks_player(void *ctx, uint16_t inv, int16_t hero)
{
    (void)ctx; (void)inv;
    g_attack_player_hero = hero;
    return g_attack_player_result;
}
static uint8_t g_tile_type;
static uint8_t cap_get_tile(void *ctx, int16_t x, int16_t y)
{
    (void)ctx; (void)x; (void)y;
    return g_tile_type;
}
static int g_door_attacked;
static int cap_attack_door(void *ctx, int16_t x, int16_t y, int16_t d, int p1, int p2)
{
    (void)ctx; (void)x; (void)y; (void)d; (void)p1; (void)p2;
    g_door_attacked = 1;
    return 0;
}
static int16_t cap_cac(void *ctx, int16_t x, int16_t y)
{
    (void)ctx; (void)x; (void)y;
    return 0;
}
static int16_t g_creature_weight;
static int16_t cap_weight(void *ctx, uint16_t r)
{
    (void)ctx; (void)r;
    return g_creature_weight;
}
static int g_pushed;
static void cap_push(void *ctx, int16_t x, int16_t y, int16_t d, int f)
{
    (void)ctx; (void)x; (void)y; (void)d; (void)f;
    g_pushed = 1;
}

static DM2_V1_CreatureAttacksPartyCallbacks make_cap_cb(void)
{
    DM2_V1_CreatureAttacksPartyCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.abs_fn = cap_abs;
    cb.calc_vector_dir = cap_vector_dir;
    cb.rand16 = mock_rand16;
    cb.randdir = cap_randdir;
    cb.randbit = cap_randbit;
    cb.rand_full = cap_rand_full;
    cb.min_fn = cap_min;
    cb.get_player_at_position = cap_get_player;
    cb.find_hero_at = cap_find_hero;
    cb.creature_attacks_player = cap_attacks_player;
    cb.get_tile_type = cap_get_tile;
    cb.attack_door = cap_attack_door;
    cb.creature_attacks_creature = cap_cac;
    cb.get_creature_weight = cap_weight;
    cb.push_party = cap_push;
    return cb;
}

static DM2_V1_CreatureAttacksPartyState make_cap_state(void)
{
    DM2_V1_CreatureAttacksPartyState st;
    memset(&st, 0, sizeof(st));
    st.spx_word_0e = 0x0100;
    st.creature_x = 5;
    st.creature_y = 5;
    st.current_map = 1;
    st.party_map = 1;
    st.party_x = 5;
    st.party_y = 5;
    st.gametick = 100;
    st.heros_in_party = 2;
    st.hero_hp[0] = 50;
    st.hero_hp[1] = 30;
    st.creature_b_1c = 0;
    return st;
}

static void test_cap_null_safety(void)
{
    DM2_V1_CreatureAttacksPartyReceipt r;
    int ret = dm2_v1_creature_attacks_party_full(NULL, NULL, NULL, &r);
    assert(ret == 0);
    assert(r.fail_closed == 1);
    printf("  PASS: cap_null_safety\n");
}

static void test_cap_too_far(void)
{
    DM2_V1_CreatureAttacksPartyCallbacks cb = make_cap_cb();
    DM2_V1_CreatureAttacksPartyState st = make_cap_state();
    st.creature_x = 5;
    st.creature_y = 5;
    st.party_x = 5;
    st.party_y = 8;
    DM2_V1_CreatureAttacksPartyReceipt r;
    int ret = dm2_v1_creature_attacks_party_full(&st, &cb, NULL, &r);
    assert(ret == 1);
    assert(r.result == 1);
    printf("  PASS: cap_too_far\n");
}

static void test_cap_same_tile_attacks_hero(void)
{
    DM2_V1_CreatureAttacksPartyCallbacks cb = make_cap_cb();
    DM2_V1_CreatureAttacksPartyState st = make_cap_state();
    g_player_at_pos = 0;
    g_find_hero_result = 0;
    g_attack_player_result = 5;
    g_vector_dir = 0;
    g_rand16_val = 0;
    DM2_V1_CreatureAttacksPartyReceipt r;
    dm2_v1_creature_attacks_party_full(&st, &cb, NULL, &r);
    assert(r.attacked == 1);
    assert(r.last_attack_tick == 100);
    printf("  PASS: cap_same_tile_attacks_hero\n");
}

static void test_cap_no_alive_heroes(void)
{
    DM2_V1_CreatureAttacksPartyCallbacks cb = make_cap_cb();
    DM2_V1_CreatureAttacksPartyState st = make_cap_state();
    st.hero_hp[0] = 0;
    st.hero_hp[1] = 0;
    DM2_V1_CreatureAttacksPartyReceipt r;
    int ret = dm2_v1_creature_attacks_party_full(&st, &cb, NULL, &r);
    assert(ret == 1);
    assert(r.result == 1);
    printf("  PASS: cap_no_alive_heroes\n");
}

static void test_cap_not_at_party_door(void)
{
    DM2_V1_CreatureAttacksPartyCallbacks cb = make_cap_cb();
    DM2_V1_CreatureAttacksPartyState st = make_cap_state();
    st.party_map = 2;
    g_tile_type = 4;
    g_door_attacked = 0;
    g_rand16_val = 5;
    static uint8_t ai[32] = {0};
    ai[6] = 10;
    st.ai_spec = ai;
    DM2_V1_CreatureAttacksPartyReceipt r;
    dm2_v1_creature_attacks_party_full(&st, &cb, NULL, &r);
    assert(g_door_attacked == 1);
    printf("  PASS: cap_not_at_party_door\n");
}

/* skcrture.cpp:4272-4277: one champion, two with byte@9 bit 5, and only
 * flag 0x08 creatures reach the whole party. The callback gets the thinking
 * creature's record handle. */
static int g_attack_calls;
static uint16_t g_attack_record;
static int16_t cap_count_attacks(void *ctx, uint16_t record, int16_t hero)
{
    (void)ctx; (void)hero;
    ++g_attack_calls;
    g_attack_record = record;
    return 1;
}

static void test_cap_attack_count(void)
{
    static const struct { uint8_t flags, b9; int calls; } rows[] = {
        {0x00, 0x00, 1}, {0x00, 0x20, 2}, {0x08, 0x00, 2}, {0x18, 0x00, 1}
    };
    g_player_at_pos = 0;
    g_find_hero_result = 0;
    g_vector_dir = 0;
    g_rand16_val = 0;
    for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
        DM2_V1_CreatureAttacksPartyCallbacks cb = make_cap_cb();
        DM2_V1_CreatureAttacksPartyState st = make_cap_state();
        DM2_V1_CreatureAttacksPartyReceipt r;
        uint8_t ai[36] = {0};
        ai[0] = rows[i].flags;
        ai[9] = rows[i].b9;
        st.ai_spec = ai;
        st.creature_record = 0x1007;
        cb.creature_attacks_player = cap_count_attacks;
        g_attack_calls = 0;
        dm2_v1_creature_attacks_party_full(&st, &cb, NULL, &r);
        assert(g_attack_calls == rows[i].calls);
        assert(g_attack_record == 0x1007);
    }
    printf("  PASS: cap_attack_count\n");
}

static void test_cap_push_heavy(void)
{
    DM2_V1_CreatureAttacksPartyCallbacks cb = make_cap_cb();
    DM2_V1_CreatureAttacksPartyState st = make_cap_state();
    st.creature_b_1a = 0x26;
    st.creature_x = 5;
    st.creature_y = 5;
    static uint8_t ai_h[32] = {0};
    st.ai_spec = ai_h;
    g_vector_dir = 1;
    g_player_at_pos = 0;
    g_find_hero_result = 0;
    g_attack_player_result = 5;
    g_rand16_val = 0;
    g_creature_weight = 200;
    cap_rand_full_val = 0x10;
    cap_randdir_val = 1;
    g_pushed = 0;
    DM2_V1_CreatureAttacksPartyReceipt r;
    dm2_v1_creature_attacks_party_full(&st, &cb, NULL, &r);
    assert(r.pushed == 1);
    printf("  PASS: cap_push_heavy\n");
}

static void test_cap_push_light_randdir_zero(void)
{
    DM2_V1_CreatureAttacksPartyCallbacks cb = make_cap_cb();
    DM2_V1_CreatureAttacksPartyState st = make_cap_state();
    st.creature_b_1a = 0x26;
    st.creature_x = 5;
    st.creature_y = 5;
    static uint8_t ai_light[32] = {0};
    st.ai_spec = ai_light;
    g_vector_dir = 1;
    g_player_at_pos = 0;
    g_find_hero_result = 0;
    g_attack_player_result = 5;
    g_rand16_val = 0;
    g_creature_weight = 50;
    cap_randdir_val = 0;
    g_pushed = 0;
    DM2_V1_CreatureAttacksPartyReceipt r;
    dm2_v1_creature_attacks_party_full(&st, &cb, NULL, &r);
    assert(r.result == 0);
    assert(r.pushed == 0);
    printf("  PASS: cap_push_light_randdir_zero\n");
}

static void test_cap_direction_mismatch_with_flag(void)
{
    DM2_V1_CreatureAttacksPartyCallbacks cb = make_cap_cb();
    DM2_V1_CreatureAttacksPartyState st = make_cap_state();
    st.creature_x = 5;
    st.creature_y = 4;
    static uint8_t ai[32] = {0};
    st.ai_spec = ai;
    g_vector_dir = 2;
    st.spx_word_0e = 0x0000;
    DM2_V1_CreatureAttacksPartyReceipt r;
    int ret = dm2_v1_creature_attacks_party_full(&st, &cb, NULL, &r);
    assert(ret == 1);
    assert(r.result == 1);
    printf("  PASS: cap_direction_mismatch_with_flag\n");
}

static void test_cap_type6_direction_wrap(void)
{
    DM2_V1_CreatureAttacksPartyCallbacks cb = make_cap_cb();
    DM2_V1_CreatureAttacksPartyState st = make_cap_state();
    st.creature_x = 5;
    st.creature_y = 4;
    st.creature_b_20 = 6;
    static uint8_t ai[32] = {0x04};
    st.ai_spec = ai;
    st.spx_word_0e = 0x0000;
    g_vector_dir = 2;
    g_player_at_pos = 0;
    g_find_hero_result = 0;
    g_attack_player_result = 5;
    g_rand16_val = 0;
    DM2_V1_CreatureAttacksPartyReceipt r;
    int ret = dm2_v1_creature_attacks_party_full(&st, &cb, NULL, &r);
    assert(r.attacked == 1);
    printf("  PASS: cap_type6_direction_wrap\n");
}

#define ATTACK_CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "Attack callback check failed at line %d\n", __LINE__); \
    abort(); } } while (0)

typedef struct {
    uint8_t ai[36];
    int dex_calls, luck_calls, skill_calls, wound_calls, wake_calls;
    int luck_result;
} AttackPlayerFixture;

static int16_t attack_rand(void *ctx) { (void)ctx; return 10; }
static int16_t attack_rand16(void *ctx, int16_t max)
{ (void)ctx; return max > 0 ? 1 : 0; }
static int16_t attack_dir(void *ctx) { (void)ctx; return 0; }
static int attack_bit(void *ctx) { (void)ctx; return 0; }
static const uint8_t *attack_ai(void *ctx, uint8_t type)
{ (void)type; return ((AttackPlayerFixture *)ctx)->ai; }
static int16_t attack_dex(void *ctx, int16_t hero)
{ (void)hero; ((AttackPlayerFixture *)ctx)->dex_calls++; return 100; }
static int attack_luck(void *ctx, int16_t hero, int16_t threshold)
{
    AttackPlayerFixture *f = ctx;
    ATTACK_CHECK(hero == 0 && threshold == 60);
    f->luck_calls++;
    return f->luck_result;
}
static int16_t attack_skill(void *ctx, int16_t hero, int16_t skill, int16_t mode)
{
    (void)hero;
    ATTACK_CHECK(skill == 7 && mode == 1);
    ((AttackPlayerFixture *)ctx)->skill_calls++;
    return 2;
}
static int16_t attack_wound(void *ctx, int16_t hero, int16_t damage,
                            int16_t type, int16_t attack_type)
{
    (void)hero; (void)type; (void)attack_type;
    ((AttackPlayerFixture *)ctx)->wound_calls++;
    return damage;
}
static void attack_wake(void *ctx) { ((AttackPlayerFixture *)ctx)->wake_calls++; }

static void test_attack_player_callbacks(void)
{
    AttackPlayerFixture f = {0};
    DM2_V1_CreatureAttacksPlayerState state = {0};
    DM2_V1_CreatureAttacksPlayerReceiptCallbacks cb = {0};
    DM2_V1_CreatureAttacksPlayerReceipt receipt;
    uint8_t record[14] = {0};
    f.ai[6] = 40;
    f.ai[8] = 20;
    f.ai[0x1c] = 1;
    state.heros_in_party = 1;
    state.hero_cur_hp = 100;
    state.creature_record = record;
    state.creature_data = record;
    cb.rand_fn = attack_rand;
    cb.rand16 = attack_rand16;
    cb.randdir = attack_dir;
    cb.randbit = attack_bit;
    cb.query_ai_spec = attack_ai;
    cb.use_dexterity_attribute = attack_dex;
    cb.use_luck = attack_luck;
    cb.query_player_skill_lv = attack_skill;
    cb.wound_player = attack_wound;
    cb.resume_from_wake = attack_wake;
    f.luck_result = 1;
    ATTACK_CHECK(dm2_v1_creature_attacks_player_receipt(&state, &cb, &f, &receipt) == 0);
    ATTACK_CHECK(receipt.dodged && !receipt.fail_closed && f.dex_calls == 1 &&
           f.luck_calls == 1 && f.wound_calls == 0);
    f.luck_result = 0;
    ATTACK_CHECK(dm2_v1_creature_attacks_player_receipt(&state, &cb, &f, &receipt) > 0);
    ATTACK_CHECK(receipt.hit && f.skill_calls == 1 && f.wound_calls == 1);
    state.v1e0238 = 1;
    ATTACK_CHECK(dm2_v1_creature_attacks_player_receipt(&state, &cb, &f, &receipt) > 0);
    ATTACK_CHECK(receipt.woke_up && f.wake_calls == 1 && f.dex_calls == 2);
}

#undef ATTACK_CHECK

int main(void)
{
    printf("test_dm2_v1_creature_ops_parity:\n");

    /* CAN_HANDLE_ITEM_IN */
    test_chi_finds_first_matching();
    test_chi_skips_non_item_types();
    test_chi_direction_filter();
    test_chi_empty_chain();
    test_chi_handle_rejected();

    /* KILL_ON_TIMER_POSITION */
    test_kill_on_timer_basic();
    test_kill_on_timer_null_flag();

    /* CREATE_CLOUD (DM2_1B7D5) */
    test_create_cloud_params();
    test_create_cloud_max();
    test_create_cloud_min();

    /* CREATURE_SHOOT_ITEM */
    test_shoot_item_no_ammo();
    test_shoot_item_success();

    /* CREATURE_ATTACKS_PARTY */
    test_cap_null_safety();
    test_cap_too_far();
    test_cap_same_tile_attacks_hero();
    test_cap_no_alive_heroes();
    test_cap_not_at_party_door();
    test_cap_attack_count();
    test_cap_push_heavy();
    test_cap_push_light_randdir_zero();
    test_cap_direction_mismatch_with_flag();
    test_cap_type6_direction_wrap();
    test_attack_player_callbacks();

    printf("All creature_ops_parity tests passed.\n");
    return 0;
}

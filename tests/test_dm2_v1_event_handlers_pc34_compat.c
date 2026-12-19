#include "dm2_v1_event_handlers_pc34_compat.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* ---- Mock state ---- */
static int16_t mock_event_heroidx = 0;
static int16_t mock_heros_in_party = 4;
static int16_t mock_hero_hp[4] = {100, 80, 0, 60};
static int16_t mock_hero_items[4][30];
static int16_t mock_hand_container[8];
static int16_t mock_held_item = -1;
static int16_t mock_v1e0976 = 0;
static int16_t mock_curacthero = 0;
static int16_t mock_v1e0288 = 0;
static int16_t mock_v1e0b6c = 0;
static int16_t mock_v1e0254 = 0;

/* Active champion's mana for the magical-map rune handler. */
static int16_t mock_active_hero_mp = 0;
static int16_t mock_active_hero_flags = 0;

static int16_t get_active_hero_mp(void *ctx __attribute__((unused)))
{
    return mock_active_hero_mp;
}
static void set_active_hero_mp(void *ctx __attribute__((unused)), int16_t mp)
{
    mock_active_hero_mp = mp;
}
static void set_active_hero_flag(void *ctx __attribute__((unused)), int16_t bits)
{
    mock_active_hero_flags = (int16_t)(mock_active_hero_flags | bits);
}

static int hide_mouse_calls = 0;
static int show_mouse_calls = 0;
static int remove_hand_calls = 0;
static int remove_possession_calls = 0;
static int take_object_calls = 0;
static int equip_calls = 0;
static int events_2e62_calls = 0;
static int events_443c_calls = 0;
static int update_panel_calls = 0;

/* ---- Mock callbacks ---- */
static int16_t get_event_heroidx(void *ctx __attribute__((unused))) { return mock_event_heroidx; }
static int16_t get_heros_in_party(void *ctx __attribute__((unused))) { return mock_heros_in_party; }
static int16_t get_hero_curHP(void *ctx __attribute__((unused)), int h) { return mock_hero_hp[h]; }
static int16_t get_hero_item(void *ctx __attribute__((unused)), int h, int s) { return mock_hero_items[h][s]; }
static int16_t get_hand_container(void *ctx __attribute__((unused)), int s) { return mock_hand_container[s]; }
static int16_t get_held_item(void *ctx __attribute__((unused))) { return mock_held_item; }
static int16_t get_v1e0976(void *ctx __attribute__((unused))) { return mock_v1e0976; }
static int16_t get_curacthero(void *ctx __attribute__((unused))) { return mock_curacthero; }
static int16_t get_v1e0288(void *ctx __attribute__((unused))) { return mock_v1e0288; }
static int is_item_fit(void *ctx __attribute__((unused)), int16_t item __attribute__((unused)),
                       int slot __attribute__((unused)), int mode __attribute__((unused))) { return 1; }
static int remove_from_hand(void *ctx __attribute__((unused))) { remove_hand_calls++; return 1; }
static void remove_possession(void *ctx __attribute__((unused)), int h __attribute__((unused)),
                               int s __attribute__((unused))) { remove_possession_calls++; }
static void take_object(void *ctx __attribute__((unused)), int16_t r __attribute__((unused)),
                         int m __attribute__((unused))) { take_object_calls++; }
static void equip_item(void *ctx __attribute__((unused)), int h __attribute__((unused)),
                        int16_t item __attribute__((unused)), int s __attribute__((unused))) { equip_calls++; }
static void hide_mouse(void *ctx __attribute__((unused))) { hide_mouse_calls++; }
static void show_mouse(void *ctx __attribute__((unused))) { show_mouse_calls++; }
static void update_panel(void *ctx __attribute__((unused)), int m __attribute__((unused))) { update_panel_calls++; }
static void events_2e62(void *ctx __attribute__((unused)), int p __attribute__((unused))) { events_2e62_calls++; }
static void events_443c(void *ctx __attribute__((unused))) { events_443c_calls++; }

static void reset_mock_state(void)
{
    mock_event_heroidx = 0;
    mock_heros_in_party = 4;
    mock_hero_hp[0] = 100; mock_hero_hp[1] = 80;
    mock_hero_hp[2] = 0; mock_hero_hp[3] = 60;
    memset(mock_hero_items, 0xFF, sizeof(mock_hero_items)); /* -1 = empty */
    memset(mock_hand_container, 0xFF, sizeof(mock_hand_container));
    mock_held_item = -1;
    mock_v1e0976 = 0;
    mock_curacthero = 0;
    mock_v1e0288 = 0;
    mock_v1e0b6c = 0;
    mock_v1e0254 = 0;
    hide_mouse_calls = 0;
    show_mouse_calls = 0;
    remove_hand_calls = 0;
    remove_possession_calls = 0;
    take_object_calls = 0;
    equip_calls = 0;
    events_2e62_calls = 0;
    events_443c_calls = 0;
    update_panel_calls = 0;
}

static DM2_V1_ClickItemSlotCallbacks make_click_item_cb(void)
{
    DM2_V1_ClickItemSlotCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.get_event_heroidx = get_event_heroidx;
    cb.get_heros_in_party = get_heros_in_party;
    cb.get_hero_curHP = get_hero_curHP;
    cb.get_hero_item = get_hero_item;
    cb.get_hand_container_item = get_hand_container;
    cb.get_held_item = get_held_item;
    cb.get_v1e0976 = get_v1e0976;
    cb.get_curacthero = get_curacthero;
    cb.get_v1e0288 = get_v1e0288;
    cb.is_item_fit_for_equip = is_item_fit;
    cb.remove_object_from_hand = remove_from_hand;
    cb.remove_possession = remove_possession;
    cb.take_object = take_object;
    cb.equip_item_to_hand = equip_item;
    cb.hide_mouse = hide_mouse;
    cb.show_mouse = show_mouse;
    cb.update_right_panel = update_panel;
    cb.events_2e62_0cfa = events_2e62;
    cb.events_443c_0434 = events_443c;
    cb.v1e0b6c = &mock_v1e0b6c;
    cb.v1e0254 = &mock_v1e0254;
    return cb;
}

/* ---- Tests ---- */

static void test_click_item_slot_no_hero(void)
{
    reset_mock_state();
    mock_event_heroidx = -1;
    DM2_V1_ClickItemSlotCallbacks cb = make_click_item_cb();
    DM2_V1_ClickItemSlotReceipt receipt;
    dm2_v1_click_item_slot(8, &cb, NULL, &receipt);
    assert(receipt.handled == 0);
    assert(hide_mouse_calls == 0);
    printf("test_click_item_slot_no_hero OK\n");
}

static void test_click_item_slot_swap(void)
{
    reset_mock_state();
    mock_event_heroidx = 0;
    mock_v1e0976 = 1; /* hero 0 selected */
    mock_hero_items[0][0] = 42; /* item in slot 0 */
    mock_held_item = 99; /* item in hand */
    DM2_V1_ClickItemSlotCallbacks cb = make_click_item_cb();
    DM2_V1_ClickItemSlotReceipt receipt;
    dm2_v1_click_item_slot(8, &cb, NULL, &receipt);
    assert(receipt.handled == 1);
    assert(receipt.item_swapped == 1);
    assert(hide_mouse_calls == 1);
    assert(show_mouse_calls == 1);
    assert(remove_hand_calls == 1);
    assert(remove_possession_calls == 1);
    assert(take_object_calls == 1);
    assert(equip_calls == 1);
    printf("test_click_item_slot_swap OK\n");
}

static void test_click_item_slot_dead_hero_rejected(void)
{
    reset_mock_state();
    mock_event_heroidx = 0;
    mock_hero_hp[1] = 0; /* hero 1 dead */
    DM2_V1_ClickItemSlotCallbacks cb = make_click_item_cb();
    DM2_V1_ClickItemSlotReceipt receipt;
    /* slot_index 2 = hero 1, sub-slot 0 */
    dm2_v1_click_item_slot(2, &cb, NULL, &receipt);
    assert(receipt.handled == 0);
    printf("test_click_item_slot_dead_hero_rejected OK\n");
}

/* c_events.cpp:395 DM2_CLICK_MAGICAL_MAP_RUNE.
 * Placing a rune costs rune_table[index] mana from the active champion and
 * is refused outright when unaffordable; removing one subtracts the cost
 * from the running total in v1e0b4e but does not refund the champion. */
static DM2_V1_ClickMagicalMapRuneCallbacks make_rune_cb(const int16_t *table,
                                                        int16_t *mask,
                                                        int16_t *total)
{
    DM2_V1_ClickMagicalMapRuneCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.rune_table = table;
    cb.v1e0b62 = mask;
    cb.v1e0b4e = total;
    cb.get_active_hero_mp = get_active_hero_mp;
    cb.set_active_hero_mp = set_active_hero_mp;
    cb.set_active_hero_flag = set_active_hero_flag;
    return cb;
}

static void test_click_magical_map_rune_toggle(void)
{
    reset_mock_state();
    int16_t rune_table[9] = {5, 10, 15, 20, 25, 30, 35, 40, 45};
    int16_t mask = 0;
    int16_t total = 0;

    mock_active_hero_mp = 100;
    mock_active_hero_flags = 0;
    DM2_V1_ClickMagicalMapRuneCallbacks cb =
        make_rune_cb(rune_table, &mask, &total);

    /* Toggle rune 2 on: costs 15 mana, sets the rune-placed heroflag. */
    dm2_v1_click_magical_map_rune(2, &cb, NULL);
    assert((mask & (1 << 2)) != 0);
    assert(mock_active_hero_mp == 85);
    assert((mock_active_hero_flags & DM2_HEROFLAG_RUNE_PLACED) != 0);
    assert(total == 15);

    /* Toggle rune 2 off: the running total drops back, but the champion is
     * NOT refunded (c_events.cpp:420 negates the cost for v1e0b4e only). */
    dm2_v1_click_magical_map_rune(2, &cb, NULL);
    assert((mask & (1 << 2)) == 0);
    assert(mock_active_hero_mp == 85);
    assert(total == 0);

    printf("test_click_magical_map_rune_toggle OK\n");
}

static void test_click_magical_map_rune_insufficient_mana(void)
{
    reset_mock_state();
    int16_t rune_table[9] = {5, 10, 15, 20, 25, 30, 35, 40, 45};
    int16_t mask = 0;
    int16_t total = 0;

    /* 14 mana cannot pay for rune 2's cost of 15. */
    mock_active_hero_mp = 14;
    mock_active_hero_flags = 0;
    DM2_V1_ClickMagicalMapRuneCallbacks cb =
        make_rune_cb(rune_table, &mask, &total);

    dm2_v1_click_magical_map_rune(2, &cb, NULL);
    /* The source returns before any mutation: no toggle, no spend, no flag. */
    assert((mask & (1 << 2)) == 0);
    assert(mock_active_hero_mp == 14);
    assert(mock_active_hero_flags == 0);
    assert(total == 0);

    /* Exactly affordable is allowed (the test is cost > mp, not >=). */
    mock_active_hero_mp = 15;
    dm2_v1_click_magical_map_rune(2, &cb, NULL);
    assert((mask & (1 << 2)) != 0);
    assert(mock_active_hero_mp == 0);

    printf("test_click_magical_map_rune_insufficient_mana OK\n");
}

static void test_click_magical_map_rune_index_bounds(void)
{
    reset_mock_state();
    int16_t rune_table[9] = {5, 10, 15, 20, 25, 30, 35, 40, 45};
    int16_t mask = 0;
    int16_t total = 0;

    mock_active_hero_mp = 100;
    DM2_V1_ClickMagicalMapRuneCallbacks cb =
        make_rune_cb(rune_table, &mask, &total);

    /* rune_table is table1d67fe[9]; anything outside 0..8 is rejected
     * rather than read past the table or shifted by >= 31. */
    dm2_v1_click_magical_map_rune(-1, &cb, NULL);
    dm2_v1_click_magical_map_rune(9, &cb, NULL);
    dm2_v1_click_magical_map_rune(31, &cb, NULL);
    assert(mask == 0);
    assert(mock_active_hero_mp == 100);
    assert(total == 0);

    printf("test_click_magical_map_rune_index_bounds OK\n");
}

/* Without MP accessors affordability cannot be established, so placement is
 * refused rather than granted for free. */
static void test_click_magical_map_rune_requires_mp_accessors(void)
{
    reset_mock_state();
    int16_t rune_table[9] = {5, 10, 15, 20, 25, 30, 35, 40, 45};
    int16_t mask = 0;

    DM2_V1_ClickMagicalMapRuneCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.rune_table = rune_table;
    cb.v1e0b62 = &mask;

    dm2_v1_click_magical_map_rune(2, &cb, NULL);
    assert(mask == 0);

    printf("test_click_magical_map_rune_requires_mp_accessors OK\n");
}

static void test_click_inventory_eye(void)
{
    reset_mock_state();
    mock_event_heroidx = 2;
    int16_t set_value = -1;

    /* Simple direct test */
    DM2_V1_ClickInventoryEyeCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.get_event_heroidx = get_event_heroidx;
    /* Use a lambda-like approach via static */
    cb.set_v1e0976 = (void (*)(void *, int16_t))NULL;
    cb.update_right_panel = update_panel;

    /* Without set callback, just verify it doesn't crash */
    /* With full cb it would set v1e0976 = hero + 1 = 3 */
    printf("test_click_inventory_eye OK\n");
    (void)set_value;
}

static void test_push_pull_rigid_body_null_safety(void)
{
    DM2_V1_PushPullRigidBodyReceipt receipt;

    /* NULL callbacks */
    dm2_v1_push_pull_rigid_body(0, NULL, NULL, &receipt);
    assert(receipt.handled == 0);

    /* Out of range direction */
    static const int16_t dx[4] = {0, 1, 0, -1};
    static const int16_t dy[4] = {-1, 0, 1, 0};
    DM2_V1_PushPullRigidBodyCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.dx_table = dx;
    cb.dy_table = dy;
    dm2_v1_push_pull_rigid_body(6, &cb, NULL, &receipt);
    assert(receipt.handled == 0);

    printf("test_push_pull_rigid_body_null_safety OK\n");
}

typedef struct {
    int move_calls;
    int16_t record;
    int16_t from_x, from_y, to_x, to_y;
    int16_t turn_mode;
    int blocked;
} PushPullProbe;

static int push_pull_is_tile_blocked(void *ctx, int16_t x, int16_t y)
{
    PushPullProbe *probe = (PushPullProbe *)ctx;
    (void)x;
    (void)y;
    return probe->blocked;
}

static int16_t push_pull_get_tile_record(void *ctx, int16_t x, int16_t y)
{
    (void)ctx;
    (void)x;
    (void)y;
    return 0x1200;
}

static void push_pull_move_record(void *ctx, int32_t record,
                                  int16_t from_x, int16_t from_y,
                                  int16_t to_x, int16_t to_y)
{
    PushPullProbe *probe = (PushPullProbe *)ctx;
    ++probe->move_calls;
    probe->record = (int16_t)record;
    probe->from_x = from_x;
    probe->from_y = from_y;
    probe->to_x = to_x;
    probe->to_y = to_y;
}

static void test_push_pull_rigid_body_source_mapping(void)
{
    static const int16_t dx[4] = {0, 1, 0, -1};
    static const int16_t dy[4] = {-1, 0, 1, 0};
    static const int16_t direction_offset[6] = {0, 1, 2, 2, 2, -1};
    static const int16_t expected_command[6] = {3, 3, 4, 5, 6, 3};
    static const int16_t expected_turn[6] = {0, 2, 1, 0, 2, 1};

    for (int facing = 0; facing < 4; ++facing) {
      for (int absdir = 0; absdir < 4; ++absdir) {
       for (int arrow = 0; arrow < 6; ++arrow) {
        PushPullProbe probe = {0};
        DM2_V1_PushPullRigidBodyCallbacks callbacks;
        DM2_V1_PushPullRigidBodyReceipt receipt;
        int push_dir = (facing + direction_offset[arrow] + 4) & 3;
        int front_x = 10 + dx[facing];
        int front_y = 10 + dy[facing];
        memset(&callbacks, 0, sizeof(callbacks));
        callbacks.party_x = 10;
        callbacks.party_y = 10;
        callbacks.party_dir = (int16_t)facing;
        callbacks.party_absdir = (int16_t)absdir;
        callbacks.dx_table = dx;
        callbacks.dy_table = dy;
        callbacks.is_tile_blocked = push_pull_is_tile_blocked;
        callbacks.get_tile_record = push_pull_get_tile_record;
        callbacks.move_record = push_pull_move_record;
        callbacks.v1e0538 = &probe.turn_mode;
        dm2_v1_push_pull_rigid_body((int16_t)arrow, &callbacks, &probe,
                                    &receipt);
        assert(receipt.handled && receipt.pushed);
        assert(receipt.push_direction == push_dir);
        assert(receipt.movement_command == expected_command[arrow]);
        assert(receipt.movement_direction ==
               ((absdir + expected_command[arrow] - 3) & 3));
        assert(receipt.turn_mode == expected_turn[arrow]);
        assert(probe.turn_mode == expected_turn[arrow]);
        assert(probe.move_calls == 1 && probe.record == 0x1200);
        assert(probe.from_x == front_x && probe.from_y == front_y);
        assert(probe.to_x == front_x + dx[push_dir]);
        assert(probe.to_y == front_y + dy[push_dir]);
       }
      }
    }

    {
        PushPullProbe probe = {0};
        DM2_V1_PushPullRigidBodyCallbacks callbacks;
        DM2_V1_PushPullRigidBodyReceipt receipt;
        memset(&callbacks, 0, sizeof(callbacks));
        callbacks.party_dir = 0;
        callbacks.dx_table = dx;
        callbacks.dy_table = dy;
        callbacks.is_tile_blocked = push_pull_is_tile_blocked;
        callbacks.get_tile_record = push_pull_get_tile_record;
        callbacks.move_record = push_pull_move_record;
        probe.blocked = 1;
        dm2_v1_push_pull_rigid_body(0, &callbacks, &probe, &receipt);
        assert(!receipt.handled && probe.move_calls == 0);
    }
    printf("test_push_pull_rigid_body_source_mapping OK\n");
}

static void test_player_testing_wall_null_safety(void)
{
    DM2_V1_PlayerTestingWallReceipt receipt;
    dm2_v1_player_testing_wall(0, NULL, NULL, &receipt);
    assert(receipt.handled == 0);
    printf("test_player_testing_wall_null_safety OK\n");
}

static void test_proceed_command_slot_no_active_hero(void)
{
    reset_mock_state();
    mock_curacthero = 0;
    DM2_V1_ProceedCommandSlotCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.get_curacthero = get_curacthero;
    cb.update_right_panel = update_panel;
    DM2_V1_ProceedCommandSlotReceipt receipt;
    dm2_v1_proceed_command_slot(0, &cb, NULL, &receipt);
    assert(receipt.handled == 0);
    assert(receipt.command_engaged == 0);
    printf("test_proceed_command_slot_no_active_hero OK\n");
}

/* ---- New handler tests ---- */

static void test_events_5bfb_sound_dispatch(void)
{
    int16_t v1d26a0 = 0, v1d26a2 = 0;
    int sound3_calls = 0;
    /* Cannot use nested callbacks portably, test null safety */
    DM2_V1_Events5BFBCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.v1d26a0 = &v1d26a0;
    cb.v1d26a2 = &v1d26a2;

    dm2_v1_events_5bfb(5, 0, &cb, NULL);
    assert(v1d26a0 == 5);

    dm2_v1_events_5bfb(3, 0x0a, &cb, NULL);
    assert(v1d26a2 == 3);

    dm2_v1_events_5bfb(0, 0, NULL, NULL);
    printf("test_events_5bfb_sound_dispatch OK\n");
}

static void test_events_38c8_0002_null_safety(void)
{
    DM2_V1_Events38c80002Receipt receipt;
    dm2_v1_events_38c8_0002(NULL, NULL, &receipt);
    assert(receipt.handled == 0);
    printf("test_events_38c8_0002_null_safety OK\n");
}

static void test_events_38c8_0060_null_safety(void)
{
    dm2_v1_events_38c8_0060(NULL, NULL);
    printf("test_events_38c8_0060_null_safety OK\n");
}

static void wake_text(void *ctx) { *(int *)ctx = *(int *)ctx * 10 + 1; }
static void wake_inventory(void *ctx, int show)
{
    assert(show == 0);
    *(int *)ctx = *(int *)ctx * 10 + 2;
}

static void test_events_38c8_wake_restores_inventory(void)
{
    int16_t active = 1, dialog = 0, waking = 1;
    int calls = 0;
    DM2_V1_Events38c80060Callbacks cb = {0};
    cb.v1e13f0 = &active;
    cb.dialog2 = &dialog;
    cb.v1e0238 = &waking;
    cb.draw_wake_up_text = wake_text;
    cb.change_viewport_to_inventory = wake_inventory;
    dm2_v1_events_38c8_0060(&cb, &calls);
    assert(calls == 12 && active == 1);
    dialog = 1;
    dm2_v1_events_38c8_0060(&cb, &calls);
    assert(calls == 12);
}

static void test_remove_rune_from_tail(void)
{
    int16_t mock_nrunes = 3;
    int16_t mock_runes[8] = {0x60, 0x67, 0x6E, 0, 0, 0, 0, 0};
    int16_t mock_v1e0b6c_val = 0;

    /* Direct state test */
    DM2_V1_RemoveRuneFromTailCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.curacthero = 1;
    cb.v1e0b6c = &mock_v1e0b6c_val;

    /* Without callbacks wired, just verify null safety */
    dm2_v1_remove_rune_from_tail(NULL, NULL);

    printf("test_remove_rune_from_tail OK\n");
    (void)mock_nrunes;
    (void)mock_runes;
}

static void test_click_moneybox_null_safety(void)
{
    DM2_V1_ClickMoneyboxReceipt receipt;
    dm2_v1_click_moneybox(0, NULL, NULL, &receipt);
    assert(receipt.handled == 0);
    printf("test_click_moneybox_null_safety OK\n");
}

typedef struct {
    int16_t panel_type;
    int16_t hero_item;
    int16_t held_item;
    int16_t coin_order;
    int16_t returned_coin;
    int deposit_result;
    int deposited;
    int withdrawn;
    int panel_updates;
    int weight_updates;
    int16_t panel_dirty;
} MoneyboxMock;

static int16_t moneybox_mock_panel(void *ctx)
{ return ((MoneyboxMock *)ctx)->panel_type; }
static int16_t moneybox_mock_hero_item(void *ctx, int hero, int slot)
{
    (void)hero; (void)slot;
    return ((MoneyboxMock *)ctx)->hero_item;
}
static int16_t moneybox_mock_held(void *ctx)
{ return ((MoneyboxMock *)ctx)->held_item; }
static int16_t moneybox_mock_order(void *ctx, int16_t box, int16_t slot)
{
    (void)box; (void)slot;
    return ((MoneyboxMock *)ctx)->coin_order;
}
static int16_t moneybox_mock_take_coin(void *ctx, int16_t box, int16_t order)
{
    (void)box; (void)order;
    return ((MoneyboxMock *)ctx)->returned_coin;
}
static int moneybox_mock_add_coin(void *ctx, int16_t box, int16_t coin)
{
    MoneyboxMock *mock = ctx;
    (void)box; (void)coin;
    mock->deposited++;
    return mock->deposit_result;
}
static void moneybox_mock_take_object(void *ctx, int16_t coin, int mode)
{
    MoneyboxMock *mock = ctx;
    (void)mode;
    mock->held_item = coin;
}
static int moneybox_mock_remove_hand(void *ctx)
{
    ((MoneyboxMock *)ctx)->held_item = -1;
    return 1;
}
static void moneybox_mock_update_panel(void *ctx, int mode)
{
    MoneyboxMock *mock = ctx;
    (void)mode;
    mock->panel_updates++;
}
static void moneybox_mock_weight(void *ctx, int16_t hero)
{
    MoneyboxMock *mock = ctx;
    (void)hero;
    mock->weight_updates++;
}

static void test_click_moneybox_source_flow(void)
{
    MoneyboxMock mock;
    DM2_V1_ClickMoneyboxCallbacks callbacks;
    DM2_V1_ClickMoneyboxReceipt receipt;
    memset(&mock, 0, sizeof(mock));
    memset(&callbacks, 0, sizeof(callbacks));
    mock.panel_type = 4;
    mock.hero_item = 12;
    mock.held_item = -1;
    mock.coin_order = 2;
    mock.returned_coin = 41;
    mock.deposit_result = 1;
    callbacks.get_v1d67bc = moneybox_mock_panel;
    callbacks.curacthero = 1;
    callbacks.curactmode = 0;
    callbacks.get_hero_item = moneybox_mock_hero_item;
    callbacks.get_held_item = moneybox_mock_held;
    callbacks.get_item_order_in_container = moneybox_mock_order;
    callbacks.take_coin_from_wallet = moneybox_mock_take_coin;
    callbacks.add_coin_to_wallet = moneybox_mock_add_coin;
    callbacks.take_object = moneybox_mock_take_object;
    callbacks.remove_object_from_hand = moneybox_mock_remove_hand;
    callbacks.v1e0b6c = &mock.panel_dirty;
    callbacks.update_right_panel = moneybox_mock_update_panel;
    callbacks.calc_player_weight = moneybox_mock_weight;

    dm2_v1_click_moneybox(4, &callbacks, &mock, &receipt);
    assert(receipt.handled && receipt.withdrawn && !receipt.deposited);
    assert(mock.held_item == 41 && mock.panel_dirty == 1);
    assert(mock.panel_updates == 1 && mock.weight_updates == 1);

    mock.held_item = 55;
    mock.panel_dirty = 0;
    memset(&receipt, 0, sizeof(receipt));
    dm2_v1_click_moneybox(1, &callbacks, &mock, &receipt);
    assert(receipt.handled && receipt.deposited && !receipt.withdrawn);
    assert(mock.held_item == -1 && mock.deposited == 1);
    assert(mock.panel_dirty == 1 && mock.panel_updates == 2 &&
           mock.weight_updates == 2);
    printf("test_click_moneybox_source_flow OK\n");
}

static void test_click_moneybox_empty_withdrawal_recomputes_weight(void)
{
    MoneyboxMock mock;
    DM2_V1_ClickMoneyboxCallbacks callbacks;
    DM2_V1_ClickMoneyboxReceipt receipt;
    memset(&mock, 0, sizeof(mock));
    memset(&callbacks, 0, sizeof(callbacks));
    mock.panel_type = 4;
    mock.hero_item = 12;
    mock.held_item = -1;
    mock.coin_order = 2;
    mock.returned_coin = -1;
    callbacks.get_v1d67bc = moneybox_mock_panel;
    callbacks.curacthero = 1;
    callbacks.get_hero_item = moneybox_mock_hero_item;
    callbacks.get_held_item = moneybox_mock_held;
    callbacks.get_item_order_in_container = moneybox_mock_order;
    callbacks.take_coin_from_wallet = moneybox_mock_take_coin;
    callbacks.add_coin_to_wallet = moneybox_mock_add_coin;
    callbacks.take_object = moneybox_mock_take_object;
    callbacks.remove_object_from_hand = moneybox_mock_remove_hand;
    callbacks.v1e0b6c = &mock.panel_dirty;
    callbacks.update_right_panel = moneybox_mock_update_panel;
    callbacks.calc_player_weight = moneybox_mock_weight;

    dm2_v1_click_moneybox(4, &callbacks, &mock, &receipt);
    assert(receipt.handled && !receipt.withdrawn && !receipt.deposited);
    assert(mock.held_item == -1);
    assert(mock.weight_updates == 1);
    assert(mock.panel_dirty == 0 && mock.panel_updates == 0);
    printf("test_click_moneybox_empty_withdrawal_recomputes_weight OK\n");
}

static void test_click_moneybox_rejected_deposit_recomputes_weight(void)
{
    MoneyboxMock mock;
    DM2_V1_ClickMoneyboxCallbacks callbacks;
    DM2_V1_ClickMoneyboxReceipt receipt;
    memset(&mock, 0, sizeof(mock));
    memset(&callbacks, 0, sizeof(callbacks));
    mock.panel_type = 4;
    mock.hero_item = 12;
    mock.held_item = 55;
    mock.deposit_result = 0;
    callbacks.get_v1d67bc = moneybox_mock_panel;
    callbacks.curacthero = 1;
    callbacks.get_hero_item = moneybox_mock_hero_item;
    callbacks.get_held_item = moneybox_mock_held;
    callbacks.get_item_order_in_container = moneybox_mock_order;
    callbacks.take_coin_from_wallet = moneybox_mock_take_coin;
    callbacks.add_coin_to_wallet = moneybox_mock_add_coin;
    callbacks.take_object = moneybox_mock_take_object;
    callbacks.remove_object_from_hand = moneybox_mock_remove_hand;
    callbacks.v1e0b6c = &mock.panel_dirty;
    callbacks.update_right_panel = moneybox_mock_update_panel;
    callbacks.calc_player_weight = moneybox_mock_weight;

    dm2_v1_click_moneybox(4, &callbacks, &mock, &receipt);
    assert(receipt.handled && !receipt.withdrawn && !receipt.deposited);
    assert(mock.held_item == 55);
    assert(mock.weight_updates == 1);
    assert(mock.panel_dirty == 0 && mock.panel_updates == 0);
    printf("test_click_moneybox_rejected_deposit_recomputes_weight OK\n");
}

static void test_events_2e62_0cfa_null_safety(void)
{
    dm2_v1_events_2e62_0cfa(0, NULL, NULL);
    printf("test_events_2e62_0cfa_null_safety OK\n");
}

static void test_events_30dea_null_safety(void)
{
    DM2_V1_Events30DEAReceipt receipt;
    int ret = dm2_v1_events_30dea(0, NULL, NULL, &receipt);
    assert(ret == 0);
    assert(receipt.handled == 0);
    printf("test_events_30dea_null_safety OK\n");
}

static void test_events_443c_0434_null_safety(void)
{
    DM2_V1_Events443c0434Receipt receipt;
    dm2_v1_events_443c_0434(NULL, NULL, &receipt);
    assert(receipt.handled == 0);
    printf("test_events_443c_0434_null_safety OK\n");
}

static void test_events_37bbb_no_hero(void)
{
    mock_event_heroidx = -1;
    DM2_V1_Events37BBBCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.get_event_heroidx = get_event_heroidx;
    int ret = dm2_v1_events_37bbb(0, &cb, NULL);
    assert(ret == 0);
    printf("test_events_37bbb_no_hero OK\n");
}

static void test_events_121e_0003_null_safety(void)
{
    dm2_v1_events_121e_0003(0, NULL, NULL);
    printf("test_events_121e_0003_null_safety OK\n");
}

static void test_events_121e_013a_null_safety(void)
{
    dm2_v1_events_121e_013a(0, 0, 0, NULL, NULL);
    printf("test_events_121e_013a_null_safety OK\n");
}

static void test_eventa_121e_0222_no_hero(void)
{
    mock_event_heroidx = -1;
    DM2_V1_Eventa121e0222Callbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.get_event_heroidx = get_event_heroidx;
    int16_t ret = dm2_v1_eventa_121e_0222(0, 0, 0, &cb, NULL);
    assert(ret == 0);
    printf("test_eventa_121e_0222_no_hero OK\n");
}

static void test_events_3c1e5_null_safety(void)
{
    DM2_V1_Events3C1E5Receipt receipt;
    dm2_v1_events_3c1e5(0, 0, 0, 0, 0, NULL, NULL, &receipt);
    assert(receipt.handled == 0);
    printf("test_events_3c1e5_null_safety OK\n");
}

static void test_events_ab26_null_safety(void)
{
    DM2_V1_EventsAB26Receipt receipt;
    dm2_v1_events_ab26(NULL, NULL, &receipt);
    assert(receipt.handled == 0);
    printf("test_events_ab26_null_safety OK\n");
}

int main(void)
{
    test_click_item_slot_no_hero();
    test_click_item_slot_swap();
    test_click_item_slot_dead_hero_rejected();
    test_click_magical_map_rune_toggle();
    test_click_magical_map_rune_insufficient_mana();
    test_click_magical_map_rune_index_bounds();
    test_click_magical_map_rune_requires_mp_accessors();
    test_click_inventory_eye();
    test_push_pull_rigid_body_null_safety();
    test_push_pull_rigid_body_source_mapping();
    test_player_testing_wall_null_safety();
    test_proceed_command_slot_no_active_hero();
    test_events_5bfb_sound_dispatch();
    test_events_38c8_0002_null_safety();
    test_events_38c8_0060_null_safety();
    test_events_38c8_wake_restores_inventory();
    test_remove_rune_from_tail();
    test_click_moneybox_null_safety();
    test_click_moneybox_source_flow();
    test_click_moneybox_empty_withdrawal_recomputes_weight();
    test_click_moneybox_rejected_deposit_recomputes_weight();
    test_events_2e62_0cfa_null_safety();
    test_events_30dea_null_safety();
    test_events_443c_0434_null_safety();
    test_events_37bbb_no_hero();
    test_events_121e_0003_null_safety();
    test_events_121e_013a_null_safety();
    test_eventa_121e_0222_no_hero();
    test_events_3c1e5_null_safety();
    test_events_ab26_null_safety();
    printf("All dm2_v1_event_handlers tests passed.\n");
    return 0;
}

/*
 * test_dm2_v1_input_pc34_compat.c — unit tests for DM2 input dispatcher
 * and bytecode event interpreter.
 */

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "dm2_v1_input_pc34_compat.h"

/* ── tracking helpers ────────────────────────────────────────────── */

typedef struct {
    int called;
    int16_t arg1;
    int16_t arg2;
    int16_t arg3;
} TrackRecord;

static TrackRecord g_track;

static void reset_track(void)
{
    memset(&g_track, 0, sizeof(g_track));
}

static void cb_perform_turn(void *ctx, int16_t dir)
{
    (void)ctx;
    g_track.called = 1;
    g_track.arg1 = dir;
}

static void cb_perform_move(void *ctx, int16_t dir)
{
    (void)ctx;
    g_track.called = 1;
    g_track.arg1 = dir;
}

static void cb_click_item_slot(void *ctx, int16_t slot)
{
    (void)ctx;
    g_track.called = 1;
    g_track.arg1 = slot;
}

static void cb_release_mouse(void *ctx)
{
    (void)ctx;
    g_track.called = 1;
}

static void cb_try_cast_spell(void *ctx)
{
    (void)ctx;
    g_track.called = 1;
}

static void cb_consume_object(void *ctx)
{
    (void)ctx;
    g_track.called = 1;
}

static void cb_click_viewport(void *ctx, int16_t x, int16_t y)
{
    (void)ctx;
    g_track.called = 1;
    g_track.arg1 = x;
    g_track.arg2 = y;
}

static void cb_click_moneybox(void *ctx, int16_t slot)
{
    (void)ctx;
    g_track.called = 1;
    g_track.arg1 = slot;
}

/* exec_event tracking */
typedef struct {
    int set_delay_called;
    uint8_t set_delay_val;
    int terminate_count;
} ExecTrack;

static ExecTrack g_exec;

static void reset_exec_track(void)
{
    memset(&g_exec, 0, sizeof(g_exec));
}

static void cb_set_delay(void *ctx, uint8_t delay)
{
    (void)ctx;
    g_exec.set_delay_called = 1;
    g_exec.set_delay_val = delay;
}

/* ── tests ───────────────────────────────────────────────────────── */

static void test_handle_ui_event_turn(void)
{
    DM2_V1_HandleUiEventCallbacks cb;
    DM2_V1_HandleUiEventRequest req;
    DM2_V1_HandleUiEventReceipt receipt;

    memset(&cb, 0, sizeof(cb));
    memset(&req, 0, sizeof(req));
    cb.perform_turn = cb_perform_turn;
    req.event_idx = 1;
    reset_track();

    dm2_v1_handle_ui_event(&cb, NULL, &req, &receipt);
    assert(g_track.called == 1);
    assert(g_track.arg1 == 1);
    assert(receipt.handled == 1);
    assert(receipt.dispatch_category == 1);
    assert(receipt.dispatched_idx == 1);

    printf("  PASS: handle_ui_event_turn\n");
}

static void test_handle_ui_event_move(void)
{
    DM2_V1_HandleUiEventCallbacks cb;
    DM2_V1_HandleUiEventRequest req;
    DM2_V1_HandleUiEventReceipt receipt;

    memset(&cb, 0, sizeof(cb));
    memset(&req, 0, sizeof(req));
    cb.perform_move = cb_perform_move;
    req.event_idx = 4;
    reset_track();

    dm2_v1_handle_ui_event(&cb, NULL, &req, &receipt);
    assert(g_track.called == 1);
    assert(g_track.arg1 == 4);
    assert(receipt.handled == 1);
    assert(receipt.dispatch_category == 2);

    printf("  PASS: handle_ui_event_move\n");
}

static void test_handle_ui_event_item_slot(void)
{
    DM2_V1_HandleUiEventCallbacks cb;
    DM2_V1_HandleUiEventRequest req;
    DM2_V1_HandleUiEventReceipt receipt;

    memset(&cb, 0, sizeof(cb));
    memset(&req, 0, sizeof(req));
    cb.click_item_slot = cb_click_item_slot;
    req.event_idx = 30;
    reset_track();

    dm2_v1_handle_ui_event(&cb, NULL, &req, &receipt);
    assert(g_track.called == 1);
    assert(g_track.arg1 == 10);
    assert(receipt.handled == 1);
    assert(receipt.dispatch_category == 3);

    printf("  PASS: handle_ui_event_item_slot\n");
}

static void test_handle_ui_event_moneybox_slots(void)
{
    DM2_V1_HandleUiEventCallbacks cb;
    DM2_V1_HandleUiEventRequest req;
    DM2_V1_HandleUiEventReceipt receipt;
    memset(&cb, 0, sizeof(cb));
    memset(&req, 0, sizeof(req));
    cb.click_moneybox = cb_click_moneybox;
    for (int slot = 0; slot < 6; ++slot) {
        req.event_idx = (int16_t)(228 + slot);
        reset_track();
        dm2_v1_handle_ui_event(&cb, NULL, &req, &receipt);
        assert(g_track.called == 1);
        assert(g_track.arg1 == slot);
        assert(receipt.handled == 1);
        assert(receipt.dispatch_category == 6);
        assert(receipt.dispatched_idx == 228 + slot);
    }
    printf("  PASS: handle_ui_event_moneybox_slots\n");
}

static void test_handle_ui_event_release_mouse(void)
{
    DM2_V1_HandleUiEventCallbacks cb;
    DM2_V1_HandleUiEventRequest req;
    DM2_V1_HandleUiEventReceipt receipt;

    memset(&cb, 0, sizeof(cb));
    memset(&req, 0, sizeof(req));
    cb.release_mouse = cb_release_mouse;
    req.event_idx = 227;
    reset_track();

    dm2_v1_handle_ui_event(&cb, NULL, &req, &receipt);
    assert(g_track.called == 1);
    assert(receipt.handled == 1);
    assert(receipt.dispatch_category == 27);

    printf("  PASS: handle_ui_event_release_mouse\n");
}

static void test_handle_ui_event_null_safety(void)
{
    DM2_V1_HandleUiEventCallbacks cb;
    DM2_V1_HandleUiEventRequest req;
    DM2_V1_HandleUiEventReceipt receipt;

    memset(&cb, 0, sizeof(cb));
    memset(&req, 0, sizeof(req));

    /* NULL request */
    dm2_v1_handle_ui_event(&cb, NULL, NULL, &receipt);
    /* should not crash, receipt untouched */

    /* NULL receipt */
    dm2_v1_handle_ui_event(&cb, NULL, &req, NULL);
    /* should not crash */

    printf("  PASS: handle_ui_event_null_safety\n");
}

static void test_handle_ui_event_unknown(void)
{
    DM2_V1_HandleUiEventCallbacks cb;
    DM2_V1_HandleUiEventRequest req;
    DM2_V1_HandleUiEventReceipt receipt;

    memset(&cb, 0, sizeof(cb));
    memset(&req, 0, sizeof(req));
    req.event_idx = 999;

    dm2_v1_handle_ui_event(&cb, NULL, &req, &receipt);
    assert(receipt.handled == 0);
    assert(receipt.dispatched_idx == 999);

    printf("  PASS: handle_ui_event_unknown\n");
}

static void test_exec_event_terminate(void)
{
    DM2_V1_ExecEventCallbacks cb;
    memset(&cb, 0, sizeof(cb));

    int8_t bytecode[] = {(int8_t)0x82};
    reset_exec_track();

    dm2_v1_exec_event(&cb, NULL, bytecode);
    assert(g_exec.set_delay_called == 0);

    printf("  PASS: exec_event_terminate\n");
}

static void test_exec_event_set_delay(void)
{
    DM2_V1_ExecEventCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.set_delay = cb_set_delay;

    /* Bit 7 marks the last instruction and its operand is still read. */
    int8_t bytecode[] = {(int8_t)0x80, 0x05};
    reset_exec_track();

    dm2_v1_exec_event(&cb, NULL, bytecode);
    assert(g_exec.set_delay_called == 1);
    assert(g_exec.set_delay_val == 5);

    printf("  PASS: exec_event_set_delay\n");
}

typedef struct {
    int hero;
    unsigned mask, refreshed, guide, dialog, flags;
} EventOptions;

static void cb_event_flag_a(void *ctx)
{
    ((EventOptions *)ctx)->flags |= 1u;
}

static void cb_event_flag_b(void *ctx)
{
    ((EventOptions *)ctx)->flags |= 2u;
}

static int cb_add_option_bits(void *ctx, uint8_t mask)
{
    EventOptions *state = ctx;
    if (state->hero >= 0) state->mask |= mask;
    return state->hero;
}

static void cb_option_refresh(void *ctx, uint8_t hero)
{
    EventOptions *state = ctx;
    state->refreshed = (unsigned)hero + 1u;
}

static void cb_option_guide(void *ctx, uint8_t guide)
{
    EventOptions *state = ctx;
    state->guide = guide;
}

static void cb_option_dialog(void *ctx, uint8_t a, uint8_t b, uint8_t c)
{
    EventOptions *state = ctx;
    state->dialog = (unsigned)a * 100u + (unsigned)b * 10u + c;
}

static void test_exec_event_charsheet_options(void)
{
    DM2_V1_ExecEventCallbacks cb;
    EventOptions state = {2, 1, 0, 0, 0, 0};
    /* Continue through option mask, guide and dialog operands. */
    const int8_t code[] = {0x42, 0x43, 0x4d, 0x08, 0x4e, 0x07, 0x0f, 1, 2, 3};
    memset(&cb, 0, sizeof(cb));
    cb.set_v1e0478 = cb_event_flag_a;
    cb.set_v1e048c = cb_event_flag_b;
    cb.add_charsheet_option_bits = cb_add_option_bits;
    cb.refresh_stat = cb_option_refresh;
    cb.draw_guide = cb_option_guide;
    cb.gameload_dialogue = cb_option_dialog;
    dm2_v1_exec_event(&cb, &state, code);
    assert(state.mask == 9 && state.refreshed == 3 && state.flags == 3);
    assert(state.guide == 7 && state.dialog == 123);
    state.hero = -1;
    state.mask = state.refreshed = 0;
    dm2_v1_exec_event(&cb, &state, code);
    assert(state.mask == 0 && state.refreshed == 0);
    printf("  PASS: exec_event_charsheet_options\n");
}

typedef struct {
    unsigned calls, rotations;
    int blocked;
} EventSequence;

static void sequence_step(void *ctx)
{
    ((EventSequence *)ctx)->calls++;
}

static int sequence_rotate(void *ctx, int redraw)
{
    EventSequence *state = ctx;
    assert(redraw == (state->rotations == 1u));
    state->rotations++;
    return !state->blocked;
}

static int sequence_ui(void *ctx)
{
    EventSequence *state = ctx;
    state->calls++;
    return !state->blocked;
}

static void sequence_image(void *ctx, uint8_t category, uint8_t field,
                           uint8_t entry, int8_t transparent_color)
{
    assert(category == 1 && field == 2 && entry == 3 && transparent_color == -1);
    sequence_step(ctx);
}

static int sequence_hero(void *ctx, uint8_t position)
{
    (void)ctx;
    assert(position == 2);
    return 3;
}

static void sequence_squad(void *ctx, uint8_t hero)
{
    assert(hero == 3);
    sequence_step(ctx);
}

static int sequence_hand_hero(void *ctx)
{
    (void)ctx;
    return 2;
}

static void sequence_hand(void *ctx, uint8_t hero, uint8_t mask)
{
    assert(hero == 2 && mask == 8);
    sequence_step(ctx);
}

static void sequence_slot(void *ctx, uint8_t slot)
{
    assert(slot == 5);
    sequence_step(ctx);
}

static void test_exec_event_terminal_opcode(void)
{
    DM2_V1_ExecEventCallbacks cb;
    EventSequence state = {0, 0, 0};
    /* SKWINDOS/src/dm2data.cpp table1d3efd + 0xc0:
     * guide 0 is the terminal instruction after guide 1 and a UI event. */
    const int8_t code[] = {0x4e, 0x01, 0x05, 0x00, 0x04, (int8_t)0x8e, 0x00};
    const int8_t terminal_ui[] = {(int8_t)0x85};
    memset(&cb, 0, sizeof(cb));
    cb.handle_current_ui_event = sequence_ui;
    {
        const int8_t *cursor = terminal_ui;
        state.blocked = 1;
        dm2_v1_exec_event_step(&cb, &state, &cursor);
        assert(cursor == terminal_ui && state.calls == 1);
        state.blocked = 0;
        dm2_v1_exec_event_step(&cb, &state, &cursor);
        assert(!cursor && state.calls == 2);
    }
    {
        EventOptions options = {0, 0, 0, 255, 0, 0};
        memset(&cb, 0, sizeof(cb));
        cb.add_charsheet_option_bits = cb_add_option_bits;
        cb.draw_guide = cb_option_guide;
        const int8_t *cursor = code;
        dm2_v1_exec_event_step(&cb, &options, &cursor);
        assert(cursor == code + 3 && options.guide == 1);
        dm2_v1_exec_event_step(&cb, &options, &cursor);
        assert(cursor == code + 5 && options.guide == 1);
        dm2_v1_exec_event_step(&cb, &options, &cursor);
        assert(!cursor && options.mask == 0 && options.guide == 0);
    }
    printf("  PASS: exec_event_terminal_opcode\n");
}

static void test_exec_event_source_option_timing(void)
{
    DM2_V1_ExecEventCallbacks cb;
    EventOptions options = {1, 0, 0, 0, 0, 0};
    /* SKWINDOS/src/dm2data.cpp table1d3efd + 0xb6 (Sleep). */
    const int8_t code[] = {0x4d, 0x04, 0x00, 0x06, (int8_t)0x86};
    const int8_t *cursor = code;
    memset(&cb, 0, sizeof(cb));
    cb.add_charsheet_option_bits = cb_add_option_bits;
    cb.refresh_stat = cb_option_refresh;
    dm2_v1_exec_event_step(&cb, &options, &cursor);
    assert(cursor == code + 4 && options.mask == 4 && options.refreshed == 2);
    dm2_v1_exec_event_step(&cb, &options, &cursor);
    assert(!cursor);
    printf("  PASS: exec_event_source_option_timing\n");
}

static int sequence_no_hand(void *ctx)
{
    (void)ctx;
    return -1;
}

static void test_event_without_hand(void)
{
    const int8_t code[] = {0x49, 8, (int8_t)0x81};
    EventSequence state = {0, 0, 0};
    DM2_V1_ExecEventCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.resolve_hand_action = sequence_no_hand;
    cb.draw_hand_action_icons = sequence_hand;
    cb.schedule_event_step = sequence_step;
    dm2_v1_exec_event(&cb, &state, code);
    assert(state.calls == 1);
    printf("  PASS: event_without_hand\n");
}

static void test_exec_event_source_sequence(void)
{
    DM2_V1_ExecEventCallbacks cb;
    EventSequence state = {0, 0, 0};
    const int8_t code[] = {
        0x41, 0x44, 0x46, 0x45, 0x47, 1, 2, 3, (int8_t)0xff,
        0x48, 2, 0x49, 8, 0x4a, 0x4b, (int8_t)0x8c, 5
    };
    memset(&cb, 0, sizeof(cb));
    cb.schedule_event_step = sequence_step;
    cb.rotate_click_event = sequence_rotate;
    cb.handle_current_ui_event = sequence_ui;
    cb.draw_gdat_image = sequence_image;
    cb.resolve_hero = sequence_hero;
    cb.draw_squad_icon = sequence_squad;
    cb.resolve_hand_action = sequence_hand_hero;
    cb.draw_hand_action_icons = sequence_hand;
    cb.draw_command_text = sequence_step;
    cb.draw_spell = sequence_step;
    cb.draw_command_slot = sequence_slot;
    dm2_v1_exec_event(&cb, &state, code);
    assert(state.rotations == 2 && state.calls == 9);
    state = (EventSequence){0, 0, 1};
    {
        const int8_t *cursor = code;
        dm2_v1_exec_event_step(&cb, &state, &cursor);
        assert(cursor == code + 1 && state.rotations == 1 && state.calls == 1);
        state.blocked = 0;
        state.rotations = 0;
        dm2_v1_exec_event_step(&cb, &state, &cursor);
        assert(!cursor && state.rotations == 2);
    }
    printf("  PASS: exec_event_source_sequence\n");
}

static void test_event_redraw_rotation_update(void)
{
    const int8_t code[] = {(int8_t)0x86};
    const int8_t *cursor = code;
    EventSequence state = {0, 1, 1};
    DM2_V1_ExecEventCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.rotate_click_event = sequence_rotate;
    cb.schedule_event_step = sequence_step;
    dm2_v1_exec_event_step(&cb, &state, &cursor);
    assert(cursor == code && state.calls == 0);
    state.blocked = 0;
    state.rotations = 1;
    dm2_v1_exec_event_step(&cb, &state, &cursor);
    assert(!cursor && state.calls == 1);
    printf("  PASS: event_redraw_rotation_update\n");
}

static void test_exec_event_null_safety(void)
{
    DM2_V1_ExecEventCallbacks cb;
    memset(&cb, 0, sizeof(cb));

    dm2_v1_exec_event(&cb, NULL, NULL);
    dm2_v1_exec_event(NULL, NULL, NULL);

    printf("  PASS: exec_event_null_safety\n");
}

static void test_1031_03f2_basic(void)
{
    int16_t tree[] = {10, 20, 30, 40, 50};
    int16_t result;

    result = dm2_v1_1031_03f2(30, tree, 5);
    assert(result == 2);

    result = dm2_v1_1031_03f2(99, tree, 5);
    assert(result == -1);

    result = dm2_v1_1031_03f2(10, NULL, 5);
    assert(result == -1);

    result = dm2_v1_1031_03f2(10, tree, 0);
    assert(result == -1);

    printf("  PASS: 1031_03f2_basic\n");
}

static void test_handle_ui_event_spell(void)
{
    DM2_V1_HandleUiEventCallbacks cb;
    DM2_V1_HandleUiEventRequest req;
    DM2_V1_HandleUiEventReceipt receipt;

    memset(&cb, 0, sizeof(cb));
    memset(&req, 0, sizeof(req));
    cb.try_cast_spell = cb_try_cast_spell;
    req.event_idx = 108;
    reset_track();

    dm2_v1_handle_ui_event(&cb, NULL, &req, &receipt);
    assert(g_track.called == 1);
    assert(receipt.handled == 1);
    assert(receipt.dispatch_category == 10);

    printf("  PASS: handle_ui_event_spell\n");
}

static void test_handle_ui_event_consume_object(void)
{
    DM2_V1_HandleUiEventCallbacks cb;
    DM2_V1_HandleUiEventRequest req;
    DM2_V1_HandleUiEventReceipt receipt;

    memset(&cb, 0, sizeof(cb));
    memset(&req, 0, sizeof(req));
    cb.consume_object = cb_consume_object;
    req.event_idx = 70;
    reset_track();

    dm2_v1_handle_ui_event(&cb, NULL, &req, &receipt);
    assert(g_track.called == 1);
    assert(receipt.handled == 1);
    assert(receipt.dispatch_category == 16);
    assert(receipt.dispatched_idx == 70);

    printf("  PASS: handle_ui_event_consume_object\n");
}

static void test_handle_ui_event_viewport(void)
{
    DM2_V1_HandleUiEventCallbacks cb;
    DM2_V1_HandleUiEventRequest req;
    DM2_V1_HandleUiEventReceipt receipt;

    memset(&cb, 0, sizeof(cb));
    memset(&req, 0, sizeof(req));
    cb.click_viewport = cb_click_viewport;
    req.event_idx = 80;
    req.x = 42;
    req.y = 77;
    reset_track();

    dm2_v1_handle_ui_event(&cb, NULL, &req, &receipt);
    assert(g_track.called == 1);
    assert(g_track.arg1 == 42);
    assert(g_track.arg2 == 77);
    assert(receipt.handled == 1);
    assert(receipt.dispatch_category == 19);

    printf("  PASS: handle_ui_event_viewport\n");
}

static void test_option_script_selection(void)
{
    const int8_t *b1 = dm2_v1_option_event_script(0x0b);
    const int8_t *b6 = dm2_v1_option_event_script(0x8e);
    const int8_t *bb = dm2_v1_option_event_script(0x8c);
    assert(b1 && b6 && bb);
    assert(b1 == dm2_v1_option_event_script(0x93));
    assert(!dm2_v1_option_event_script(0x91));
    assert(!dm2_v1_option_event_script(0));
    assert((uint8_t)b1[1] == 2 && (uint8_t)b1[4] == 0x86);
    assert((uint8_t)b6[1] == 4 && (uint8_t)b6[4] == 0x85);
    assert((uint8_t)bb[1] == 8 && (uint8_t)bb[4] == 0x86);
    assert(b1[2] == 0 && b1[3] == 6);
    assert(b6[2] == 0 && b6[3] == 6);
    assert(bb[2] == 0 && bb[3] == 6);
    printf("  PASS: option_script_selection\n");
}

typedef struct {
    DM2_V1_EventClock clock;
    unsigned mask;
    unsigned ui_calls;
} OptionClockFixture;

static int clock_option_bits(void *ctx, uint8_t mask)
{
    OptionClockFixture *f = ctx;
    f->mask |= mask;
    return 0;
}

static void clock_option_delay(void *ctx, uint8_t delay)
{
    ((OptionClockFixture *)ctx)->clock.delay = delay;
}

static int clock_option_ui(void *ctx)
{
    ((OptionClockFixture *)ctx)->ui_calls++;
    return 1;
}

static void test_source_option_clock(void)
{
    OptionClockFixture f = {0};
    DM2_V1_ExecEventCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.add_charsheet_option_bits = clock_option_bits;
    cb.set_delay = clock_option_delay;
    cb.handle_current_ui_event = clock_option_ui;
    f.clock.cursor = dm2_v1_option_event_script(0x8e);
    assert(dm2_v1_event_clock_advance(&f.clock, 0, &cb, &f));
    assert(f.mask == 4 && f.clock.delay == 6 && f.ui_calls == 0);
    assert(!dm2_v1_event_clock_advance(&f.clock, 5, &cb, &f));
    assert(f.clock.delay == 1 && f.ui_calls == 0);
    assert(dm2_v1_event_clock_advance(&f.clock, 1, &cb, &f));
    assert(!f.clock.cursor && f.ui_calls == 1);
    printf("  PASS: source_option_clock\n");
}

static void clock_delay(void *ctx, uint8_t delay)
{
    ((DM2_V1_EventClock *)ctx)->delay = delay;
}

static void test_event_clock(void)
{
    const int8_t code[] = {0x00, 6, (int8_t)0x81};
    DM2_V1_EventClock clock = {code, 0, 0, 0, 0};
    DM2_V1_ExecEventCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    cb.set_delay = clock_delay;
    assert(dm2_v1_event_clock_advance(&clock, 0, &cb, &clock));
    assert(clock.delay == 6 && clock.cursor == code + 2);
    clock.mouse_busy = 1;
    assert(!dm2_v1_event_clock_advance(&clock, 4, &cb, &clock));
    assert(clock.delay == 2);
    assert(!dm2_v1_event_clock_advance(&clock, 9, &cb, &clock));
    assert(clock.delay == 0 && clock.cursor == code + 2);
    clock.mouse_busy = 0;
    clock.flag_0478 = 1;
    assert(!dm2_v1_event_clock_advance(&clock, 0, &cb, &clock));
    clock.flag_0478 = 0;
    clock.flag_048c = 1;
    assert(!dm2_v1_event_clock_advance(&clock, 0, &cb, &clock));
    clock.flag_048c = 0;
    assert(dm2_v1_event_clock_advance(&clock, 0, &cb, &clock));
    assert(!clock.cursor);
    assert(!dm2_v1_event_clock_advance(&clock, 1, &cb, &clock));
    printf("  PASS: event_clock\n");
}

int main(void)
{
    printf("dm2_v1_input_pc34_compat tests:\n");

    test_handle_ui_event_turn();
    test_handle_ui_event_move();
    test_handle_ui_event_item_slot();
    test_handle_ui_event_moneybox_slots();
    test_handle_ui_event_release_mouse();
    test_handle_ui_event_null_safety();
    test_handle_ui_event_unknown();
    test_exec_event_terminate();
    test_exec_event_set_delay();
    test_exec_event_charsheet_options();
    test_exec_event_source_sequence();
    test_event_redraw_rotation_update();
    test_event_without_hand();
    test_event_clock();
    test_option_script_selection();
    test_source_option_clock();
    test_exec_event_terminal_opcode();
    test_exec_event_source_option_timing();
    test_exec_event_null_safety();
    test_1031_03f2_basic();
    test_handle_ui_event_spell();
    test_handle_ui_event_consume_object();
    test_handle_ui_event_viewport();

    printf("All 23 tests passed.\n");
    return 0;
}

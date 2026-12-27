#ifndef FIRESTAFF_DM2_V1_INPUT_PC34_COMPAT_H
#define FIRESTAFF_DM2_V1_INPUT_PC34_COMPAT_H

/*
 * dm2_v1_input_pc34_compat.h — DM2 input dispatcher and event interpreter.
 *
 * Ports the input handling from skproject/SKWINSPX/src/v5/c_input.cpp.
 * Covers UI event dispatch (handle_ui_event), bytecode event execution
 * (exec_event), input polling (input_check), and the outer event loop.
 *
 * Source: skproject/SKWINSPX/src/v5/c_input.cpp
 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ── handle_ui_event ─────────────────────────────────────────────── */

typedef struct {
    int16_t event_idx;
    int16_t x;
    int16_t y;
} DM2_V1_HandleUiEventRequest;

typedef struct {
    void (*release_mouse)(void *ctx);
    void (*clear_1031)(void *ctx);
    void (*perform_turn)(void *ctx, int16_t direction);
    void (*perform_move)(void *ctx, int16_t direction);
    void (*click_item_slot)(void *ctx, int16_t slot);
    void (*put_item_to_player)(void *ctx, int16_t player);
    void (*change_player_pos)(void *ctx, int16_t pos);
    void (*click_moneybox)(void *ctx, int16_t box);
    void (*rotate_direction)(void *ctx, int16_t dir);
    void (*select_leader)(void *ctx, int16_t leader);
    void (*panel_button)(void *ctx, int16_t button);
    void (*try_cast_spell)(void *ctx);
    void (*remove_rune)(void *ctx);
    void (*add_rune)(void *ctx, int16_t rune);
    void (*proceed_command_slot)(void *ctx, int16_t slot);
    void (*activate_action_hand)(void *ctx, int16_t hand);
    void (*set_spelling_champion)(void *ctx, int16_t champ);
    void (*consume_object)(void *ctx);
    void (*click_eye)(void *ctx);
    void (*click_hero_stat)(void *ctx);
    void (*click_viewport)(void *ctx, int16_t x, int16_t y);
    void (*event_13262)(void *ctx, int16_t param);
    void (*click_map_at)(void *ctx);
    void (*click_map_rune)(void *ctx, int16_t rune);
    void (*game_save_menu)(void *ctx);
    void (*sleep_wake)(void *ctx, int16_t param);
    void (*show_credits)(void *ctx);
    void (*prepare_exit)(void *ctx);
    void (*set_savegame_flag)(void *ctx, int16_t flag, int16_t value);
} DM2_V1_HandleUiEventCallbacks;

typedef struct {
    int16_t handled;
    int16_t dispatched_idx;
    int16_t dispatch_category;
} DM2_V1_HandleUiEventReceipt;

/* ── exec_event ──────────────────────────────────────────────────── */

typedef struct {
    void (*set_delay)(void *ctx, uint8_t delay);
    void (*schedule_event_step)(void *ctx);
    void (*set_v1e0478)(void *ctx);
    void (*set_v1e048c)(void *ctx);
    /* Return zero when the source queue is full and execution must yield. */
    int (*rotate_click_event)(void *ctx, int redraw);
    /* Return zero when the current UI event must be retried. */
    int (*handle_current_ui_event)(void *ctx);
    /* Source query order is category, field, entry. The final operand
     * is a signed transparent color, with -1 meaning no color key. */
    void (*draw_gdat_image)(void *ctx, uint8_t category, uint8_t field,
                            uint8_t entry, int8_t transparent_color);
    void (*draw_squad_icon)(void *ctx, uint8_t hero);
    int (*resolve_hero)(void *ctx, uint8_t relative_position);
    /* Resolve v1e0b74-1 or the current 0x74..0x7B hand event.
     * Return -1 when neither source owns the hand panel. */
    int (*resolve_hand_action)(void *ctx);
    void (*draw_hand_action_icons)(void *ctx, uint8_t hero, uint8_t mask);
    void (*draw_command_text)(void *ctx);
    void (*draw_spell)(void *ctx);
    void (*draw_command_slot)(void *ctx, uint8_t slot);
    /* Return the active source hero index, or -1 when no hero owns the
     * option update. The callback ORs the mask into source state. */
    int (*add_charsheet_option_bits)(void *ctx, uint8_t mask);
    void (*refresh_stat)(void *ctx, uint8_t stat);
    void (*draw_guide)(void *ctx, uint8_t guide);
    void (*gameload_dialogue)(void *ctx, uint8_t a, uint8_t b, uint8_t c);
} DM2_V1_ExecEventCallbacks;

/* ── input_check ─────────────────────────────────────────────────── */

typedef struct {
    int (*has_key)(void *ctx);
    int16_t (*get_key)(void *ctx);
    int (*has_event)(void *ctx);
    int16_t (*get_event)(void *ctx, int16_t *out_x, int16_t *out_y);
    const int8_t *(*event_table)(void *ctx, int16_t event_idx);
    void (*set_ui_event)(void *ctx, int16_t event_idx, int16_t x, int16_t y);
    void (*transmit_ui_event)(void *ctx, int16_t event_idx, int16_t x,
                              int16_t y);
    void (*exec_event)(void *ctx, const int8_t *bytecode);
} DM2_V1_InputCheckCallbacks;

typedef struct {
    int16_t keys_processed;
    int16_t events_processed;
} DM2_V1_InputCheckReceipt;

/* ── function declarations ───────────────────────────────────────── */

void dm2_v1_handle_ui_event(
    const DM2_V1_HandleUiEventCallbacks *cb,
    void *ctx,
    const DM2_V1_HandleUiEventRequest *req,
    DM2_V1_HandleUiEventReceipt *receipt);

/* Resolve the DOS option scripts selected by SKW_TRANSMIT_UI_EVENT.
 * Returns NULL for events outside this source-backed subset. */
const int8_t *dm2_v1_option_event_script(uint8_t event_index);

/* Source SKW_1031_111e delay and input gates. The caller owns the
 * cursor and clears the blocking flags at their source lifecycle points. */
typedef struct {
    const int8_t *cursor;
    uint16_t delay;
    uint8_t mouse_busy;
    uint8_t flag_0478;
    uint8_t flag_048c;
} DM2_V1_EventClock;

/* Decrement delay even while blocked. Return nonzero when a slice ran.
 * Callbacks may update the clock through their context. */
int dm2_v1_event_clock_advance(DM2_V1_EventClock *clock, uint16_t elapsed,
                              const DM2_V1_ExecEventCallbacks *cb, void *ctx);

/* Advance one source execution slice. The caller retains the cursor between
 * slices and supplies source-owned delay/queue state. NULL means finished.
 * Bytecode must point to a complete trusted source script. */
void dm2_v1_exec_event_step(
    const DM2_V1_ExecEventCallbacks *cb, void *ctx, const int8_t **cursor);

void dm2_v1_exec_event(
    const DM2_V1_ExecEventCallbacks *cb,
    void *ctx,
    const int8_t *bytecode);

void dm2_v1_input_check(
    const DM2_V1_InputCheckCallbacks *cb,
    void *ctx,
    DM2_V1_InputCheckReceipt *receipt);

void dm2_v1_event_loop(
    const DM2_V1_InputCheckCallbacks *cb,
    void *ctx);

int16_t dm2_v1_1031_03f2(
    int16_t key,
    const int16_t *tree,
    int16_t tree_size);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_DM2_V1_INPUT_PC34_COMPAT_H */

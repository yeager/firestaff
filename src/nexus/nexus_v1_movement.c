#include "nexus_v1_movement.h"
#include <string.h>
#include <stdio.h>
#include <limits.h>
#include <stdint.h>

/* ═══════════════════════════════════════════════════════════════════
 * DM1-compatible party movement system for Nexus V1.
 * Source: DM1 CLIKMENU.C F0366 COMMAND_ProcessTypes3To6_MoveParty
 *         CLIKMENU.C:264-276 stairs special cases
 *         CLIKMENU.C:237-255 living-champion stamina decrement
 *         CLIKMENU.C:224-233 arrow deltas / blocked movement
 *         MOVESENS.C F0267_MOVE_GetMoveResult_CPSCE:316-328, 752-783
 *         CHAMPION.C F0325_CHAMPION_DecrementStamina:2025-2048
 * ═══════════════════════════════════════════════════════════════════ */

/* Direction delta lookup */
static const int g_dir_dx[4] = {0, 1, 0, -1};
static const int g_dir_dy[4] = {-1, 0, 1, 0};

/* ═══════════════════════════════════════════════════════════════════
 * Input queue
 * ═══════════════════════════════════════════════════════════════════ */

void nexus_input_queue_init(Nexus_InputQueue *q) {
    if (!q) return;
    memset(q, 0, sizeof(*q));
}

int nexus_input_queue_push(Nexus_InputQueue *q, int command) {
    if (!q || command <= 0) return -1;
    if (q->count >= NEXUS_INPUT_QUEUE_SIZE) return -1;
    q->commands[q->tail].command = command;
    q->commands[q->tail].dequeued = 0;
    q->tail = (q->tail + 1) % NEXUS_INPUT_QUEUE_SIZE;
    q->count++;
    return 1;
}

int nexus_input_queue_pop(Nexus_InputQueue *q, int *out_cmd) {
    if (!q || q->count <= 0) return 0;
    if (out_cmd) *out_cmd = q->commands[q->head].command;
    q->commands[q->head].dequeued = 1;
    q->head = (q->head + 1) % NEXUS_INPUT_QUEUE_SIZE;
    q->count--;
    return 1;
}

int nexus_input_queue_count(const Nexus_InputQueue *q) {
    return q ? q->count : 0;
}

void nexus_input_queue_discard(Nexus_InputQueue *q) {
    if (!q) return;
    q->head = 0;
    q->tail = 0;
    q->count = 0;
}

/* ═══════════════════════════════════════════════════════════════════
 * Direction helpers
 * ═══════════════════════════════════════════════════════════════════ */

void nexus_dir_deltas(int dir, int *dx, int *dy) {
    int d = ((dir % 4) + 4) % 4;
    if (dx) *dx = g_dir_dx[d];
    if (dy) *dy = g_dir_dy[d];
}

int nexus_normalize_dir(int d) {
    return ((d % 4) + 4) % 4;
}

int nexus_dir_diff(int from, int to) {
    int diff = nexus_normalize_dir(to) - nexus_normalize_dir(from);
    if (diff > 2) diff -= 4;
    if (diff < -2) diff += 4;
    return diff;
}

/* ═══════════════════════════════════════════════════════════════════
 * Square query helpers
 * DM1 square type interpretation (DM1 SQUARE_ELEMENT_TYPE):
 *   0  = solid wall (no passage)
 *   1  = corridor / normal floor
 *   2  = stairs down
 *   3  = stairs up
 *   4  = door (passable when open)
 *   5  = teleporter
 *   6  = alarm trap (set all creatures alerted)
 *   7  = chute/trapdoor (force party to next level)
 *   8-14 = various floor types, water, fire, etc.
 * Source: DM1 DUNGEON.C SQUARE_TYPE() macro, DUNGEON_SQUARE_MASK_TYPE.
 * Nexus uses same lower-5-bits encoding (nexus_v1_dungeon.c:rb16 & 0x1F).
 * ═══════════════════════════════════════════════════════════════════ */

int nexus_square_is_stairs(int sq) {
    /* DM1: type 2 = stairs down, type 3 = stairs up */
    return sq == 2 || sq == 3;
}

int nexus_square_is_pit(int sq) {
    /* DM1: type 13 (NEXUS_SQUARE_CHUTE) is the chute/trapdoor square.
     * Pit and chute are the same effect (force party to next level).
     * Source: DM1 DUNGEON.C SQUARE_TYPE(), nexus_squares.h NEXUS_SQUARE_CHUTE. */
    return sq == 13;
}

int nexus_square_is_teleporter(int sq) {
    /* DM1: type 9 = teleporter, type 10 = teleporter 2, type 11 = teleporter 3.
     * Nexus adds type 11 (NEXUS_SQUARE_TELEPORT3 — intra-level teleporter).
     * Source: DM1 DUNGEON.C F0267/F0268, nexus_squares.h NEXUS_SQUARE_TELEPORT3. */
    return sq == 9 || sq == 10 || sq == 11;
}

int nexus_square_is_door(int sq) {
    /* Nexus door square is type 8 (3D door geometry, scripted via SDDRVS.TSK).
     * Source: nexus_v1_movement.h NEXUS_SQUARE_DOOR, nexus_squares.h. */
    return sq == 8;
}

int nexus_square_is_water(int sq) {
    /* Type 21 = water square; DM.BIN movement code leaves it passable.
     * Source: DM.BIN movement-path disassembly, pass 216. */
    return sq == 21;
}

int nexus_square_is_fire(int sq) {
    /* Type 22 = fire square; passability is gated by the source fire-shield
     * state in the mechanics owner. Source: DM.BIN 0x0603C386. */
    return sq == 22;
}

int nexus_square_is_passable(int sq) {
    /* Wall (type 0) is the only unconditionally impassable type.
     * Water (21) is always passable (no crossing gate in DM.BIN movement path;
     * all CMP/EQ #21 sites are rendering/dispatch, not passability).
     * Fire (22) passability is conditional — gated by fire_shield_ticks in
     * the mechanics state (DM.BIN 0x0603C386: bit 0 of attribute word).
     * This function reports the base type passability; fire gating is
     * applied in nexus_mechanics_tick where state is available. */
    if (sq == 0) return 0;
    return 1;
}

/* Get square type from dungeon grid */
int nexus_get_square(const uint8_t squares[NEXUS_MAX_MAP_SIZE][NEXUS_MAX_MAP_SIZE], int x, int y) {
    if (x < 0 || x >= NEXUS_MAX_MAP_SIZE ||
        y < 0 || y >= NEXUS_MAX_MAP_SIZE) return 0; /* wall = out of bounds */
    return squares[y][x] & 0x1F;
}

/* ═══════════════════════════════════════════════════════════════════
 * Target square computation
 * CLIKMENU.C:224-233 arrow deltas: command-to-step mapping
 * ═══════════════════════════════════════════════════════════════════ */

int nexus_target_square(int map_x, int map_y, int dir,
                         int forward, int strafe,
                         int strafe_left,
                         int *out_x, int *out_y) {
    int dx, dy, d;

    d = ((dir % 4) + 4) % 4;

    if (strafe) {
        /* Strafe: perpendicular to facing direction */
        /* strafe_left = 1: to the left of facing direction */
        /* strafe_left = 0: to the right of facing direction */
        int left = (d + 3) & 3;
        int right = (d + 1) & 3;
        int side_dir = strafe_left ? left : right;
        dx = g_dir_dx[side_dir];
        dy = g_dir_dy[side_dir];
    } else if (forward) {
        /* Forward step in facing direction */
        dx = g_dir_dx[d];
        dy = g_dir_dy[d];
    } else {
        /* Backward step in opposite direction */
        dx = -g_dir_dx[d];
        dy = -g_dir_dy[d];
    }

    if (out_x) *out_x = map_x + dx;
    if (out_y) *out_y = map_y + dy;
    return 0;
}

/* Apply turn */
void nexus_turn(int *in_out_dir, int turn_right) {
    int d;
    if (!in_out_dir) return;
    d = *in_out_dir;
    d = turn_right ? (d + 1) : (d + 3);
    *in_out_dir = d & 3;
}

/* ═══════════════════════════════════════════════════════════════════
 * Core movement resolution — mirrors DM1 F0267/F0268
 * Source: MOVESENS.C F0267 lines 316-328, 752-783:
 *   party-square/scent/last-movement update,
 *   walk-off/walk-on sensor processing,
 *   cross-map new-party-map deferral.
 * ═══════════════════════════════════════════════════════════════════ */

static int nexus_try_move_target(int target_x, int target_y,
                   const uint8_t squares[NEXUS_MAX_MAP_SIZE][NEXUS_MAX_MAP_SIZE],
                   int *in_out_map_x, int *in_out_map_y,
                   int *out_result,
                   int *out_new_map_x, int *out_new_map_y) {
    int sq;

    if (!squares || !in_out_map_x || !in_out_map_y) return 0;

    sq = nexus_get_square(squares, target_x, target_y);

    /* Check if target is solid wall */
    if (sq == 0) {
        if (out_result) *out_result = NEXUS_MOVE_BLOCKED_WALL;
        if (out_new_map_x) *out_new_map_x = *in_out_map_x;
        if (out_new_map_y) *out_new_map_y = *in_out_map_y;
        return 0;
    }

    /* Check door.  This standalone movement API has no authenticated Nexus
     * door-state input, so do not assume an open door.  The higher-level
     * scripted door route must explicitly admit the transition. */
    if (sq == 8) {
        if (out_result) *out_result = NEXUS_MOVE_BLOCKED_DOOR;
        if (out_new_map_x) *out_new_map_x = *in_out_map_x;
        if (out_new_map_y) *out_new_map_y = *in_out_map_y;
        return 0;
    }

    /* Check special squares */
    if (sq == 2) {
        /* Stairs down */
        *in_out_map_x = target_x;
        *in_out_map_y = target_y;
        if (out_new_map_x) *out_new_map_x = target_x;
        if (out_new_map_y) *out_new_map_y = target_y;
        if (out_result) *out_result = NEXUS_MOVE_STAIRS_DOWN;
        return 1;
    }
    if (sq == 3) {
        /* Stairs up */
        *in_out_map_x = target_x;
        *in_out_map_y = target_y;
        if (out_new_map_x) *out_new_map_x = target_x;
        if (out_new_map_y) *out_new_map_y = target_y;
        if (out_result) *out_result = NEXUS_MOVE_STAIRS_UP;
        return 1;
    }
    /* The standalone movement helper cannot own the mechanics fire-shield
     * state. Water is handled by the DM.BIN passable path; fire is resolved
     * by the mechanics owner before this helper is called. */
    if (sq == 22) {
        if (out_result) *out_result = NEXUS_MOVE_BLOCKED_FIRE;
        if (out_new_map_x) *out_new_map_x = *in_out_map_x;
        if (out_new_map_y) *out_new_map_y = *in_out_map_y;
        return 0;
    }

    /* Check chute/pit (type 13) — party forced to next level.
     * Movement succeeds — chute is a level-change trigger.
     * Source: nexus_squares.h NEXUS_SQUARE_CHUTE (13). */
    if (sq == 13) {
        *in_out_map_x = target_x;
        *in_out_map_y = target_y;
        if (out_new_map_x) *out_new_map_x = target_x;
        if (out_new_map_y) *out_new_map_y = target_y;
        if (out_result) *out_result = NEXUS_MOVE_FELL_IN_PIT;
        return 1;
    }
    if (sq == 9 || sq == 10 || sq == 11) {
        /* Teleporter (types 9/10/11).
         * Source: nexus_squares.h NEXUS_SQUARE_TELEPORT/TELEPORT2/TELEPORT3. */
        *in_out_map_x = target_x;
        *in_out_map_y = target_y;
        if (out_new_map_x) *out_new_map_x = target_x;
        if (out_new_map_y) *out_new_map_y = target_y;
        if (out_result) *out_result = NEXUS_MOVE_TELEPORTED;
        return 1;
    }

    /* Normal floor/corridor — move succeeds */
    *in_out_map_x = target_x;
    *in_out_map_y = target_y;
    if (out_new_map_x) *out_new_map_x = target_x;
    if (out_new_map_y) *out_new_map_y = target_y;
    if (out_result) *out_result = NEXUS_MOVE_OK;
    return 1;
}

int nexus_try_move(int dir, int forward,
                   const uint8_t squares[NEXUS_MAX_MAP_SIZE][NEXUS_MAX_MAP_SIZE],
                   int *in_out_map_x, int *in_out_map_y,
                   int *out_result, int *out_new_map_x, int *out_new_map_y) {
    int x, y;
    if (!in_out_map_x || !in_out_map_y) return 0;
    nexus_target_square(*in_out_map_x, *in_out_map_y, dir, forward, 0, 0, &x, &y);
    return nexus_try_move_target(x, y, squares, in_out_map_x, in_out_map_y,
                                 out_result, out_new_map_x, out_new_map_y);
}

/* DM.BIN 0x02A93A: tiered stamina cost per movement step.
 * Light (<62.5%): 2, Medium (>=62.5%): 3, Overloaded: (excess*4)/max+4. */
int nexus_movement_stamina_cost(int load, int max_load) {
    int max_l = max_load > 0 ? max_load : 1;
    if (load > max_l) {
        int64_t excess = (int64_t)load - max_l;
        int64_t cost = (excess * 4) / max_l + 4;
        return cost > INT_MAX ? INT_MAX : (int)cost;
    }
    if ((int64_t)load * 8 > (int64_t)max_l * 5) return 3;
    return 2;
}

/* ═══════════════════════════════════════════════════════════════════
 * Movement state — per-game-tick processing
 * Source: CLIKMENU.C F0366 lines 264-276 stairs special,
 *         269-323 move-result + cooldown assignment.
 * ═══════════════════════════════════════════════════════════════════ */

void nexus_movement_init(Nexus_MovementState *ms, int start_x, int start_y, int start_dir) {
    if (!ms) return;
    memset(ms, 0, sizeof(*ms));
    nexus_input_queue_init(&ms->queue);
    ms->party_x = start_x;
    ms->party_y = start_y;
    ms->party_dir = start_dir;
    ms->level_index = 0;
    ms->move_cooldown_ticks = 0;
    ms->last_move_time = 0;
}

void nexus_movement_tick(Nexus_MovementState *ms,
                          const uint8_t squares[NEXUS_MAX_MAP_SIZE][NEXUS_MAX_MAP_SIZE],
                          int *out_cmd,
                          Nexus_MoveResultData *out_result) {
    int cmd = 0;

    if (!ms) return;

    /* Decrement movement cooldown */
    if (ms->move_cooldown_ticks > 0) {
        ms->move_cooldown_ticks--;
    }

    /* Try to dequeue a command */
    if (ms->move_cooldown_ticks == 0) {
        if (!nexus_input_queue_pop(&ms->queue, &cmd)) {
            cmd = NEXUS_CMD_NONE;
        }
    } else {
        cmd = NEXUS_CMD_NONE;
    }

    if (out_cmd) *out_cmd = cmd;

    if (cmd == NEXUS_CMD_NONE) {
        if (out_result) memset(out_result, 0, sizeof(*out_result));
        return;
    }

    /* Dispatch command */
    if (cmd == NEXUS_CMD_TURN_LEFT) {
        nexus_movement_turn(ms, 0, out_result);
    } else if (cmd == NEXUS_CMD_TURN_RIGHT) {
        nexus_movement_turn(ms, 1, out_result);
    } else {
        int r = nexus_movement_step(ms, squares, cmd, out_result);
        (void)r;
    }
}

int nexus_movement_step(Nexus_MovementState *ms,
                        const uint8_t squares[NEXUS_MAX_MAP_SIZE][NEXUS_MAX_MAP_SIZE],
                        int cmd,
                        Nexus_MoveResultData *out_result) {
    int x, y, success;

    if (!ms || !out_result) return 0;
    memset(out_result, 0, sizeof(*out_result));

    out_result->result = NEXUS_MOVE_BLOCKED_WALL;
    out_result->new_map_x = ms->party_x;
    out_result->new_map_y = ms->party_y;
    out_result->new_dir = ms->party_dir;
    out_result->new_map_index = ms->level_index;

    if (cmd != NEXUS_CMD_FORWARD && cmd != NEXUS_CMD_BACKWARD &&
        cmd != NEXUS_CMD_STRAFE_LEFT && cmd != NEXUS_CMD_STRAFE_RIGHT)
        return 0;
    nexus_target_square(ms->party_x, ms->party_y, ms->party_dir,
                        cmd == NEXUS_CMD_FORWARD,
                        cmd == NEXUS_CMD_STRAFE_LEFT || cmd == NEXUS_CMD_STRAFE_RIGHT,
                        cmd == NEXUS_CMD_STRAFE_LEFT, &x, &y);
    success = nexus_try_move_target(x, y, squares,
                              &ms->party_x, &ms->party_y,
                              &out_result->result,
                              &out_result->new_map_x, &out_result->new_map_y);

    if (success && out_result->result == NEXUS_MOVE_OK) {
        /* Movement succeeded — set cooldown
         * DM1: ~330ms between steps (6 VBlanks at 55ms each = 330ms)
         * Source: CLIKMENU.C:325-328 G0310 cooldown assignment */
        ms->move_cooldown_ticks = 6;
        return 1;
    } else if (success && out_result->result != NEXUS_MOVE_BLOCKED_WALL) {
        /* Special: stairs/teleport/pit — no cooldown (immediate transition) */
        return 1;
    }

    /* Blocked — no cooldown advance, command discarded
     * Source: CLIKMENU.C:269-323 input discard + blocked-movement VBlank */
    return 0;
}

void nexus_movement_turn(Nexus_MovementState *ms, int turn_right,
                          Nexus_MoveResultData *out_result) {
    if (!ms || !out_result) return;
    memset(out_result, 0, sizeof(*out_result));

    nexus_turn(&ms->party_dir, turn_right);

    out_result->result = NEXUS_MOVE_TURN_ONLY;
    out_result->new_map_x = ms->party_x;
    out_result->new_map_y = ms->party_y;
    out_result->new_dir = ms->party_dir;
    out_result->new_map_index = ms->level_index;
}

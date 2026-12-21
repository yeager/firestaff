#ifndef NEXUS_V1_SATURN_POSITION_H
#define NEXUS_V1_SATURN_POSITION_H

#include <stdint.h>
#include <stddef.h>

typedef struct {
    int16_t x1, z1, x2, z2;
} Nexus_V1_SaturnCellBounds;

/* Decode the bounds selected by SH-2 0x0601b1d2 from an eight-byte
 * Structure1B cell and the bounded Structure1C table. Return 0 for bounds,
 * 1 for the source's no-bounds path, or -1 for invalid input. The output
 * remains unchanged unless bounds are returned. This does not test motion
 * against the bounds. */
int nexus_v1_saturn_cell_bounds(const uint8_t *cell, size_t cell_size,
    const uint8_t *table, size_t table_size, Nexus_V1_SaturnCellBounds *bounds);

/* SH-2 0x06017724 compares signed words and includes all four edges.
 * The point and bounds must use the same coordinate system.
 * Return 1 inside, 0 outside, or -1 for a null bounds pointer. */
int nexus_v1_saturn_point_in_bounds(int16_t x, int16_t z,
    const Nexus_V1_SaturnCellBounds *bounds);

typedef struct {
    int16_t x, z;
} Nexus_V1_SaturnPoint;

/* SH-2 0x060178b6 tests overlapping axis projections and opposite
 * signed cross products against the first segment's line. Differences
 * are stored as words. The test is asymmetric at touching endpoints.
 * Return 1 or 0 as in the source, or -1 for null inputs. */
int nexus_v1_saturn_segments_cross(const Nexus_V1_SaturnPoint first[2],
    const Nexus_V1_SaturnPoint second[2]);

/* SH-2 0x06017802 checks a segment whose final point is in bounds.
 * Return the first intersected edge's angle (0, 0x4000, 0x8000 or
 * 0xc000), or -1 when the endpoint is outside or no edge is crossed.
 * Coordinates must share the same space. Null inputs return -1. */
int32_t nexus_v1_saturn_bounds_entry(const Nexus_V1_SaturnPoint path[2],
    const Nexus_V1_SaturnCellBounds *bounds);

/* The initial SH-2 0601947c..0601949e / 0601950a..06019518
 * rejection. The destination cell is its original eight bytes and the
 * placements are 16-byte Saturn records. Return 1 for an early no-hit,
 * 0 when further source processing is needed, or -1 for invalid inputs. */
int nexus_v1_saturn_collision_cell_rejected(const uint8_t *cell, size_t cell_size,
    const uint8_t *destination, size_t destination_size,
    const uint8_t *origin, size_t origin_size);

/* The bounded-cell branch at SH-2 0x06019686..0x0601973c.
 * The two 16-byte placements use Saturn byte order. The first is the
 * normalized destination. The second is the origin, rebased to the
 * destination cell before the reverse path is tested.
 * Return the edge angle, 1 for the source's circular-bound hit, or -1
 * for no hit or invalid input. Cell lookup and other branches are separate. */
int32_t nexus_v1_saturn_cell_motion_collision(const uint8_t *previous,
    size_t previous_size, const uint8_t *proposed, size_t proposed_size,
    const Nexus_V1_SaturnCellBounds *bounds);

/* Collect the five source probe results into the SH-2 0601922c hit mask.
 * A result of -1 means no hit. Zero is a valid hit angle. */
int nexus_v1_saturn_collision_probe_mask(const int32_t *results, size_t count);

/* Resolve the five SH-2 06019100 probe angles and scales in source order.
 * The outer probes use a 0x11999 fixed multiplier. Scale must be nonnegative.
 * Return zero without changing outputs for invalid inputs. */
int nexus_v1_saturn_collision_probe_parameters(uint16_t angle, int32_t scale,
    unsigned index, uint16_t *angle_out, int32_t *scale_out);

/* Resolve the fixed response at 06019400 for masks outside the special
 * angle branches. The three source scratch words correspond to probes
 * 1, 2 and 3. They may retain values from earlier calls.
 * Return zero without changing response when the branch is unavailable. */
int nexus_v1_saturn_collision_fixed_response(unsigned mask,
    const uint16_t *secondary, size_t count, uint32_t *response);

/* Resolve the 060192b2..06019300 response for a hit on probe 4 alone.
 * The hit and secondary values are source words. A secondary value of
 * 0xffff means absent. Return zero without changing response for other
 * masks, an absent hit, or a null output. */
int nexus_v1_saturn_collision_last_probe_response(unsigned mask,
    uint16_t requested, uint16_t hit, uint16_t secondary, uint32_t *response);

/* Resolve the source's angle response for masks 1, 2, 3, 8, 16 or 24.
 * hits and secondary contain the five source words in probe order.
 * 0xffff denotes an absent angle. scratch is the source word at stack
 * offset 34, which the mask-8 branch reads. Return zero without changing
 * response if the inputs or mask are unsupported. */
int nexus_v1_saturn_collision_angle_response(unsigned mask, uint16_t requested,
    const uint16_t *hits, const uint16_t *secondary, size_t count,
    uint16_t scratch, uint32_t *response);

/* Compose the five source collision results into the response returned by
 * 06019100. Each result is -1 or a source angle word. secondary contains
 * the five source scratch words, which may retain earlier values. scratch
 * is the source word at stack offset 34. normalization_status is the
 * initial placement's status (-1, 0 or 1). Return zero without changing
 * response when the source inputs cannot be represented. */
int nexus_v1_saturn_collision_response(const int32_t *results, size_t count,
    const uint16_t *secondary, uint16_t requested, uint16_t scratch,
    int normalization_status, uint32_t *response);

/* Whether the source movement caller retries along a collision angle.
 * actor_mode is byte 1 of the source actor record. Other response handling
 * remains owned by the caller. */
int nexus_v1_saturn_collision_retry_required(uint32_t response, uint8_t actor_mode);

/* Resolve the source's retry angle and 0xd999-scaled movement step.
 * heading and heading_offset are source actor words 16 and 18.
 * Return zero without changing outputs when the retry is unavailable. */
int nexus_v1_saturn_collision_retry_parameters(uint32_t response,
    uint8_t actor_mode, uint16_t heading, uint16_t heading_offset, int32_t scale,
    uint16_t *angle_out, int32_t *scale_out);

typedef struct {
    uint16_t angle;
    int32_t scale;
    int32_t probe_scale;
} Nexus_V1_SaturnCollisionRetryCall;

/* Prepare the source's second 06019100 call at 06018dd6. The actor
 * contains the source bytes through offset 19, in Saturn byte order.
 * Both calls use the actor's original placement at offset 40. Return
 * zero without changing output when the retry is unavailable. */
int nexus_v1_saturn_collision_retry_call(uint32_t response,
    const uint8_t *actor, size_t actor_size, int32_t scale,
    Nexus_V1_SaturnCollisionRetryCall *output);

/*
 * Convert the signed grid words and signed offset longs consumed by the
 * Japanese retail SH-2 routine at 0x0601abc0 into world X/Z words.
 * Offset inputs are the longs at source offsets 8 and 12. Arithmetic
 * follows the SH-2's 32-bit wrapping and signed fixed multiply.
 * Return zero for a null output pointer. Height is handled separately.
 */
int nexus_v1_saturn_position(int16_t grid_x, int16_t grid_z,
                              int32_t offset_x, int32_t offset_z,
                              int32_t output_xz[2]);

/* Decode the source placement record consumed by 0x0601abc0.
 * The record contains signed grid words at 0/2 and signed offset longs
 * at 8/12 in Saturn byte order. Height is supplied by its separate owner.
 * Output is unchanged on failure. */
int nexus_v1_saturn_placement_position(const uint8_t *record, size_t size,
                                      int32_t height, int32_t position[3]);

/* SH-2 06021076..06021090 copies a live control into a 20-byte
 * stack argument. Bytes 5..7 remain caller-owned. The vertical literal is
 * supplied from the authenticated DM.BIN instruction literal. */
int nexus_v1_saturn_position_argument(const uint8_t *control, size_t control_size,
    int32_t vertical_literal, uint8_t *argument, size_t argument_size);

/* Reproduce the high-word offset rebasing at SH-2 0x060194b8..0x060194f0.
 * The old placement supplies grid and offset fields. The next placement
 * supplies its grid words. Results are the old offsets expressed relative
 * to the new grid, before the next movement step. Only the high words are
 * returned, with SH-2 word-store wrapping. Outputs are unchanged on failure. */
int nexus_v1_saturn_rebase_offset_high(const uint8_t *previous, size_t previous_size,
                                       const uint8_t *next, size_t next_size,
                                       int16_t offsets[2]);

/* Normalize one source placement across at most one cell per axis as
 * SH-2 0x060197d6..0x06019872 does. Return 1 when a cell changes, 0
 * when already normalized, or -1 for invalid input or a map boundary.
 * The 16-byte output is unchanged on failure and may alias the input. */
int nexus_v1_saturn_normalize_placement(const uint8_t *record, size_t size,
    uint8_t map_width, uint8_t map_height, uint8_t *output, size_t capacity);

/* Apply the source horizontal vector and normalize the placement.
 * The 16-byte record uses Saturn bus byte order. The middle long is
 * preserved. Return the normalizer's crossing status, or -1 on failure.
 * Output changes only on success and may alias the input. Collision
 * and input timing remain with the caller. */
int nexus_v1_saturn_move_placement(const uint8_t *record, size_t size,
    uint8_t map_width, uint8_t map_height, const uint8_t *dm, size_t dm_size,
    uint16_t angle, int32_t scale, uint8_t *output, size_t capacity);

/* Apply the 0601974e vector with its original scale and intermediate
 * rounding, then normalize. The output and failure rules above apply. */
int nexus_v1_saturn_move_scaled_placement(const uint8_t *record, size_t size,
    uint8_t map_width, uint8_t map_height, const uint8_t *dm, size_t dm_size,
    uint16_t angle, int32_t scale, uint8_t *output, size_t capacity);

/* Build one normalized source collision probe from the same origin.
 * The angle and scale are the inputs to 06019100. Return the placement
 * normalizer status, or -1 without changing output on failure. */
int nexus_v1_saturn_collision_probe_placement(const uint8_t *record, size_t size,
    uint8_t map_width, uint8_t map_height, const uint8_t *dm, size_t dm_size,
    uint16_t angle, int32_t scale, unsigned index, uint8_t *output, size_t capacity);

typedef struct {
    int32_t remaining;
    int32_t scale;
    int complete;
} Nexus_V1_SaturnTravelStep;

/* Execute the travel scale consumption at 0x06018c4c..0x06018c64.
 * The low long of rate * ticks is compared with signed remaining.
 * complete indicates the source clears the active travel flag.
 * Return 1 on success, 0 for a null output. */
int nexus_v1_saturn_travel_step(int32_t remaining, int32_t rate,
    int32_t ticks, Nexus_V1_SaturnTravelStep *output);

/* Consume the travel scale and apply it to a placement. Both outputs
 * remain unchanged on failure. The placement may alias the input.
 * The travel result must occupy separate storage. */
int nexus_v1_saturn_travel_placement(const uint8_t *record, size_t size,
    uint8_t map_width, uint8_t map_height, const uint8_t *dm, size_t dm_size,
    uint16_t angle, int32_t remaining, int32_t rate, int32_t ticks,
    uint8_t *output, size_t capacity, Nexus_V1_SaturnTravelStep *travel);

typedef struct {
    uint16_t angle;
    int16_t remaining;
} Nexus_V1_SaturnTurnState;

/* Execute the speed accumulator routine at SH-2 0x06010074.
 * The signed 16.16 accumulator is squared and its high word becomes
 * speed, limited by the source comparison to 288. The accumulator is
 * advanced by increment only on the source store path. Return 1 for
 * that store, 0 for the limit path, and -1 for invalid pointers. */
int nexus_v1_saturn_turn_speed(int32_t *accumulator, int32_t increment,
                               int16_t *speed);

/* Initialize the turn branch at SH-2 0x06019058..0x060190c0.
 * direction_bit is the low input-selector byte (0 or 1 for the
 * observed left and right branches). Speed and scale are the signed
 * low words of the source r12 and r11. The source stores the same
 * product word as remaining and rate. The angle is preserved. */
int nexus_v1_saturn_turn_begin(Nexus_V1_SaturnTurnState *state,
    int16_t speed, int16_t scale, unsigned direction_bit, int16_t *rate);

/* Apply the active turn branch at SH-2 0x06018bfc..0x06018c36.
 * The signed low-word product of rate and ticks is limited by the
 * magnitude of remaining. The caller owns the active flag and tick count.
 * Angle and remaining wrap as source word stores do. */
int nexus_v1_saturn_turn_step(Nexus_V1_SaturnTurnState *state,
                              int16_t rate, int16_t ticks);

typedef struct {
    Nexus_V1_SaturnTurnState turn;
    int32_t speed_accumulator;
} Nexus_V1_SaturnTurnMotion;

/* Run the observed turn-only input path. selector is 0 for the
 * positive branch, 1 for the negative branch, or -1 for no turn.
 * The idle path resets the speed accumulator to the source value.
 * The caller owns input selection, increment, scale and tick timing.
 * Return 1 for a turn, 0 for idle, and -1 for invalid arguments. */
int nexus_v1_saturn_turn_input(Nexus_V1_SaturnTurnMotion *motion,
    int selector, int32_t increment, int16_t scale, int16_t ticks);

/* Advance the retail camera pitch by one video frame. Selector -1 looks
 * up, 1 looks down, and 0 returns the pitch toward its resting position.
 * The pitch is a wrapping Saturn angle word. Invalid selectors leave it
 * unchanged. Return 1 when the pitch changes, 0 when stationary, -1 on error. */
int nexus_v1_saturn_view_step(uint16_t *pitch, int selector);

/* Begin a retail quarter turn in the selected direction. Left increases the
 * heading and right decreases it. Advance with turn_step at signed rate
 * 0x200 per video frame until remaining reaches zero. */
int nexus_v1_saturn_quarter_turn(Nexus_V1_SaturnTurnState *turn,
                                 uint16_t heading, int right, int16_t *rate);

/* Convert between the four source heading words and Firestaff's
 * N/E/S/W grid directions. Non-cardinal headings remain continuous
 * source angles and cannot be represented by a grid direction.
 * Outputs are unchanged on failure. */
int nexus_v1_saturn_heading_direction(uint16_t heading, int *direction);
int nexus_v1_saturn_direction_heading(int direction, uint16_t *heading);

#endif

#ifndef THERON_V1_SCENE_POST_GROUND_H
#define THERON_V1_SCENE_POST_GROUND_H

#include "theron_v1_scene_initial_draw.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { uint32_t tag; } TheronV1ScenePostGroundSource;
typedef struct {
    uint8_t count_da, selected_2df3, previous_2e39;
    uint16_t stage0_bounds;
    uint8_t old_292b[3], new_292e[3];
} TheronV1ScenePostGroundState;

/* Authenticate the JP post-ground, $CF02 and $C7C6 source paths. */
bool theron_v1_scene_post_ground_read_jp(const uint8_t *, size_t, const char *,
    TheronV1ScenePostGroundSource *);
/* Bounded cold display path at $CDF4: DA=1, selected $2DF3=0,
 * previous $2E39=$FF, and nonzero stage-0 bounds. Copy $292B..$292D
 * into $292E..$2930. $CF02 returns immediately with X=0, then
 * $C7C6 enters the stage-0 initial canvas. The caller owns that draw
 * and the $C807 stage commit. Stop before executing $C7DE.
 * Unsupported inputs leave state unchanged. */
bool theron_v1_scene_post_ground_initial_jp(const TheronV1ScenePostGroundSource *,
    TheronV1ScenePostGroundState *);
/* US uses $2DF4 and $2E3A for the corresponding service shadows. */
typedef struct {
    uint8_t count_da, selected_2df4, previous_2e3a;
    uint16_t stage0_bounds;
    uint8_t old_292b[3], new_292e[3];
} TheronV1ScenePostGroundStateUS;

bool theron_v1_scene_post_ground_read_us(const uint8_t *, size_t, const char *,
    TheronV1ScenePostGroundSource *);
/* Bounded US $CE07 path through $CF02 and $C7D4. Stops before $C7EC.
 * The caller owns the initial canvas and subsequent stage commit. */
bool theron_v1_scene_post_ground_initial_us(const TheronV1ScenePostGroundSource *,
    TheronV1ScenePostGroundStateUS *);
/* Live counters incremented by the JP $C710 and US $C71E entries. */
typedef struct { uint8_t count_2923, count_2925; } TheronV1ScenePostGroundCountersJP;
typedef struct { uint8_t count_2923, count_2925; } TheronV1ScenePostGroundCountersUS;

/* Bounded $C7EC initial branch after $CE07: previous=$FF, selected
 * stage zero and one active slot. Draw the initial canvas, commit the
 * previous-stage shadow, and execute $C71E/$C81E/$C86B using the existing
 * source-ordered VDC owners. The caller supplies live text, flags and rows.
 * Increment the two $C71E counters on success. Other branches, CPU scratch
 * and frame publication remain caller-owned. Invalid input leaves all
 * outputs unchanged and emits no VWR writes. */
bool theron_v1_scene_post_ground_draw_us(const TheronV1ScenePostGroundSource *,
    TheronV1ScenePostGroundStateUS *, TheronV1ScenePostGroundCountersUS *,
    Theron_V1_VdcDevice *, const TheronV1SceneAssets *,
    const TheronV1CompactFont *, const TheronV1SceneStageTextSource *,
    const TheronV1SceneStageTextRamUS *, const TheronV1SceneStageSlot slots[4],
    uint8_t active_count, uint8_t flags[6], uint8_t direction,
    const uint8_t rows[16]);
/* Bounded JP $C7DE initial branch after $CDF4: previous=$FF, selected
 * stage zero and one active slot. Draw the initial canvas, commit the
 * previous-stage shadow, and execute $C710/$C81E/$C85D with live text,
 * flags and rows. Increment the $C710 counters on success. Other branches,
 * CPU scratch and frame publication remain caller-owned. Invalid input
 * leaves outputs unchanged and emits no VWR writes. */
bool theron_v1_scene_post_ground_draw_jp(const TheronV1ScenePostGroundSource *,
    TheronV1ScenePostGroundState *, TheronV1ScenePostGroundCountersJP *,
    Theron_V1_VdcDevice *, const TheronV1SceneAssets *,
    const TheronV1CompactFont *, const TheronV1SceneStageTextSource *,
    const TheronV1SceneStageTextRamJP *, const TheronV1SceneStageSlot slots[4],
    uint8_t active_count, uint8_t flags[6], uint8_t direction,
    const uint8_t rows[16]);
/* Revisit stage zero with one active slot. $C7DE/$C7EC skips the initial
 * canvas when the previous stage is nonnegative, then commits stage zero
 * and executes the same band, text, neighbor and intervening draws.
 * The live state and counters have the same meaning as in the cold draw.
 * These bounded calls leave outputs unchanged on failure. */
bool theron_v1_scene_post_ground_redraw_jp(const TheronV1ScenePostGroundSource *,
    TheronV1ScenePostGroundState *, TheronV1ScenePostGroundCountersJP *,
    Theron_V1_VdcDevice *, const TheronV1SceneAssets *,
    const TheronV1CompactFont *, const TheronV1SceneStageTextSource *,
    const TheronV1SceneStageTextRamJP *, const TheronV1SceneStageSlot slots[4],
    uint8_t active_count, uint8_t flags[6], uint8_t direction,
    const uint8_t rows[16]);
bool theron_v1_scene_post_ground_redraw_us(const TheronV1ScenePostGroundSource *,
    TheronV1ScenePostGroundStateUS *, TheronV1ScenePostGroundCountersUS *,
    Theron_V1_VdcDevice *, const TheronV1SceneAssets *,
    const TheronV1CompactFont *, const TheronV1SceneStageTextSource *,
    const TheronV1SceneStageTextRamUS *, const TheronV1SceneStageSlot slots[4],
    uint8_t active_count, uint8_t flags[6], uint8_t direction,
    const uint8_t rows[16]);
#endif

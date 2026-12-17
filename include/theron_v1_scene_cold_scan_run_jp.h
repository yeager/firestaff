#ifndef THERON_V1_SCENE_COLD_SCAN_RUN_JP_H
#define THERON_V1_SCENE_COLD_SCAN_RUN_JP_H

#include "theron_v1_scene_cold_scan_jp.h"

/* A live square lookup supplied by the caller. The column and reference
 * table must describe the current mapped state, including prior writes.
 * Views must stay valid through the current step. */
typedef struct {
    const uint8_t *column;
    size_t column_size;
    uint16_t prefix;
    const uint16_t *refs;
    size_t ref_count;
} TheronV1SceneColdSquare;
typedef bool (*TheronV1SceneColdSquareView)(void *,uint8_t x,uint8_t y,
    TheronV1SceneColdSquare *);

typedef struct {
    TheronV1SceneColdScanSource scan;
    char track02_md5[33];
    uint32_t tag;
} TheronV1SceneColdRunSource;

bool theron_v1_scene_cold_run_read_jp(const uint8_t *,size_t,const char *,
    TheronV1SceneColdRunSource *);

/* Run the supported JP cold slot scan and type-6 detach paths through
 * $C807. The caller supplies live slot RAM, $32, bank views and square
 * lookups, and the post-ground shadows. No drawing or IRQ timing occurs.
 * Only the bounded paths supported by cold_scan are accepted. Failure can
 * follow bank writes from earlier handlers; the caller must recover or
 * discard that state. Output is written only on success. */
bool theron_v1_scene_cold_run_jp(const TheronV1SceneColdRunSource *,
    const Theron_V1_World *,uint8_t mode,uint8_t count,uint8_t x,uint8_t y,
    uint8_t direction,uint8_t x_32,const uint8_t *slots,size_t slots_size,
    TheronV1SceneColdSquareView,void *square_context,
    TheronV1SceneGroundBankView,void *bank_context,uint8_t *mpr3,
    TheronV1ScenePostGroundState *,TheronV1SceneColdScan *out);
#endif

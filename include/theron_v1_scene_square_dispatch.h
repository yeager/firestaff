#ifndef THERON_V1_SCENE_SQUARE_DISPATCH_H
#define THERON_V1_SCENE_SQUARE_DISPATCH_H
#include "theron_v1_scene_square_scan.h"

typedef struct { bool jp; uint32_t tag; } TheronV1SceneSquareDispatchSource;

/* Authenticate the regional $5553..$5705 source through the existing
 * tile-setup source reader. */
bool theron_v1_scene_square_dispatch_read(const uint8_t *,size_t,const char *,
    TheronV1SceneSquareDispatchSource *);

/* Execute $5553 and its source-owned dispatch through the first continuation.
 * scan is the result of square_scan_finish. Work RAM aliases MPR1.
 * Writes only the source-selected $47/$B6..$B8/$BA/$BB and $27AB.
 * next_pc is $55B1, $5678, $568D, $56D1, $56ED or $5705 (US +2).
 * The caller owns all subsequent routines, CPU flags, registers and timing.
 * Invalid input leaves RAM and next_pc unchanged. */
bool theron_v1_scene_square_dispatch(const TheronV1SceneSquareDispatchSource *,
    const TheronV1SceneSquareScanResult *scan,uint8_t *ram,size_t,
    bool decimal,uint16_t *next_pc);
#endif

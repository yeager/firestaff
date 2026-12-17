#ifndef THERON_V1_SCENE_SQUARE_SCAN_H
#define THERON_V1_SCENE_SQUARE_SCAN_H
#include "theron_v1_scene_descriptor.h"

typedef struct { bool jp; uint32_t tag; } TheronV1SceneSquareScanSource;

typedef struct {
    uint8_t x,y;
    uint16_t next_pc;
} TheronV1SceneSquareScanResult;

bool theron_v1_scene_square_scan_read(const uint8_t *,size_t,const char *,
    TheronV1SceneSquareScanSource *);

/* After the caller executes the selected gate's $5527 scratch-save
 * trampoline, clear $4D/$4E/$4F/$50 at $552B..$5531. The pending gate's raw return must still
 * be in $01/$02. The caller executes $5034 and the $4FC2 scratch-save and bounds
 * prologue before entering square_scan. */
bool theron_v1_scene_square_scan_begin(const TheronV1SceneSquareScanSource *,
    uint8_t *ram,size_t,uint16_t gate_raw_return,bool decimal,uint16_t *next_pc);

/* Execute $4FCE..$5025 (JP, US +5), after the caller has executed the
 * $4FC2 far prologue and bounds checks. X/Y are the live square coordinates.
 * Work RAM aliases MPR1. Decimal mode must be clear. map_mpr owns TAM.
 * The caller owns the scratch restore to $503E and CPU flags/stack/timing. */
bool theron_v1_scene_square_scan(const TheronV1SceneSquareScanSource *,
    uint8_t *ram,size_t,const TheronV1BitmapBlockBus *,TheronV1SceneMapMpr,
    uint8_t x,uint8_t y,bool decimal,TheronV1SceneSquareScanResult *);

/* Execute $503E..$503A return and $5536..$5553 after the caller has
 * completed the $4FC2 scratch restore. The supplied X/Y are its actual result.
 * This stops before the branch at $5555; the caller owns the $5527 scratch
 * frame, stack, flags and subsequent draw route. */
bool theron_v1_scene_square_scan_finish(const TheronV1SceneSquareScanSource *,
    uint8_t *ram,size_t,const TheronV1BitmapBlockBus *,TheronV1SceneMapMpr,
    uint8_t ref_x,uint8_t ref_y,bool decimal,TheronV1SceneSquareScanResult *);
#endif

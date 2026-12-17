#ifndef THERON_V1_SCENE_ROW_STAGING_H
#define THERON_V1_SCENE_ROW_STAGING_H
#include "theron_v1_scene_descriptor.h"
#include "theron_v1_vdc_device.h"

typedef struct { uint32_t tag; bool jp; } TheronV1SceneRowStagingSource;
typedef enum {
    THERON_ROW_STAGING_INVALID=-1,
    THERON_ROW_STAGING_ADVANCE, /* $C721, with $92 and possible $CA98 call */
    THERON_ROW_STAGING_VDC      /* $C6C3, common bitmap transfer entry */
} TheronV1SceneRowStagingAction;
bool theron_v1_scene_row_staging_read(const uint8_t *,size_t,const char *,
    TheronV1SceneRowStagingSource *);
/* Project $CD0A..$CDF3 and $CC5F with binary arithmetic and live MPR6=$69.
 * Publishes the stream cursor, staged planes and mask on the live bus.
 * map changes MPR3/4; bus->map_mpr5 changes MPR5. The caller owns CPU
 * registers/stack, IRQ timing, $C721 or $C6C3 continuation, and VDC state.
 * Source streams must not alias scratch, writable code operands or staged
 * buffers. TII transfers are performed in byte order. Invalid arguments or
 * unexpected code return INVALID before any bus writes or mapping changes. */
TheronV1SceneRowStagingAction theron_v1_scene_row_staging_begin(
    const TheronV1SceneRowStagingSource *,const TheronV1BitmapBlockBus *,
    TheronV1SceneMapMpr,uint8_t mpr6,bool decimal);
/* Continue at $C6C3 through the existing bitmap transfer/advance path.
 * $24 and $92 must be 0..7, and the $C4xx clipping patches must be installed.
 * The bus and device must satisfy the bitmap flow contracts. The caller owns
 * IRQ timing and subsequent CPU state. Invalid initial bounds or code
 * are rejected before writes. A downstream device failure can be partial. */
bool theron_v1_scene_row_staging_transfer(const TheronV1SceneRowStagingSource *,
    const TheronV1BitmapBlockBus *,Theron_V1_VdcDevice *,uint8_t mpr6,bool decimal);
#endif

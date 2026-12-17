#ifndef THERON_V1_SCENE_BITMAP_H
#define THERON_V1_SCENE_BITMAP_H

#include "theron_v1_bitmap_blocks.h"
#include "theron_v1_vdc_device.h"
#include <stddef.h>

typedef struct {
    char track02_md5[33];
    bool jp;
    uint32_t tag;
} TheronV1SceneBitmapSource;

typedef struct {
    uint16_t row_destination;
    bool active, row_pending;
} TheronV1SceneBitmapState;

typedef void (*TheronV1SceneBitmapMapMpr)(void *context, unsigned mpr, uint8_t bank);

typedef enum {
    THERON_SCENE_BITMAP_NEXT_TILE,
    THERON_SCENE_BITMAP_ROW_CALL_C45DD,
    THERON_SCENE_BITMAP_DONE
} TheronV1SceneBitmapAction;

bool theron_v1_scene_bitmap_source_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneBitmapSource *out);

/* Execute only $C4AB, leaving subsequent caller-specific drawing to
 * the caller. The source operand patches must be writable. */
bool theron_v1_scene_bitmap_prepare(const TheronV1SceneBitmapSource *,
    const TheronV1BitmapBlockBus *,bool decimal_mode);

/* Enter $C515: execute $C4AB and save the first row destination.
 * Source code and tables must be mapped and the $C4AB operand patches writable.
 * Bus accesses must be ordinary and non-failing, and source data must not
 * alias scratch. Binary arithmetic is required. */
bool theron_v1_scene_bitmap_begin(const TheronV1SceneBitmapSource *source,
    const TheronV1BitmapBlockBus *bus, bool decimal_mode,
    TheronV1SceneBitmapState *state);

/* Execute one $C618 tile, its VDC transfer and the $C515 column countdown.
 * map_mpr immediately changes MPR3 when the source selects a shared stream.
 * The bus's map_mpr5 must immediately change MPR5. VDC addresses must be
 * below $7FF8 and $92/$24 must be at most seven. Unsupported inputs are
 * rejected before writes. The caller owns CPU flags, IRQ timing and MPRs. */
bool theron_v1_scene_bitmap_tile(const TheronV1SceneBitmapSource *source,
    Theron_V1_VdcDevice *device, const TheronV1BitmapBlockBus *bus,
    TheronV1SceneBitmapMapMpr map_mpr, bool decimal_mode,
    TheronV1SceneBitmapState *state, TheronV1SceneBitmapAction *action);

/* After the caller executes the source $C529 trampoline and its live
 * callback, resume at $C52E. This restores the row destination, skips the
 * source records and either starts the next row or finishes $C515. */
bool theron_v1_scene_bitmap_row_resume(const TheronV1SceneBitmapSource *source,
    const TheronV1BitmapBlockBus *bus, bool decimal_mode,
    TheronV1SceneBitmapState *state, TheronV1SceneBitmapAction *action);
#endif

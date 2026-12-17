#ifndef THERON_V1_SCENE_ROW_CALLBACK_H
#define THERON_V1_SCENE_ROW_CALLBACK_H
#include "theron_v1_scene_bitmap.h"

typedef struct {
    char track02_md5[33];
    bool jp;
    uint32_t tag;
} TheronV1SceneRowCallbackSource;

typedef struct {
    uint8_t a, x, y;
} TheronV1SceneRowCallbackResult;

bool theron_v1_scene_row_callback_source_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneRowCallbackSource *out);

/* Execute the bounded $C529 inline trampoline and its observed $6D:D657
 * callback. caller_a/y are the registers at $C529, mpr6 the current mapping.
 * The bus must expose writable trampoline operands and normal RAM. Mapping
 * callbacks take effect immediately. The caller owns stack, flags, IRQ timing
 * and continuation at $C52E. Binary mode is required. Unsupported targets
 * reject before writes. The VDC must be the live device for these port writes.
 */
bool theron_v1_scene_row_callback(const TheronV1SceneRowCallbackSource *source,
    Theron_V1_VdcDevice *device, const TheronV1BitmapBlockBus *bus,
    TheronV1SceneBitmapMapMpr map_mpr, uint8_t mpr6, uint8_t caller_a,
    uint8_t caller_y, bool decimal_mode, TheronV1SceneRowCallbackResult *result);
#endif

#ifndef THERON_V1_SCENE_SCAN_RESUME_H
#define THERON_V1_SCENE_SCAN_RESUME_H

#include "theron_v1_scene_handler_return.h"
#include "theron_v1_scene_render_slot_scan.h"

typedef struct {
    TheronV1SceneHandlerReturnSource handler;
    TheronV1SceneRenderSlotScanSource scan;
    uint32_t tag;
} TheronV1SceneScanResumeSource;

typedef enum {
    THERON_SCAN_RESUME_INVALID,
    THERON_SCAN_RESUME_ITEM,
    THERON_SCAN_RESUME_GROUND
} TheronV1SceneScanResumeKind;

typedef struct {
    TheronV1SceneScanResumeKind kind;
    uint16_t handle; /* $36/$37 at the next handler or before $5034 */
    uint8_t x, y, cursor, index; /* index is $FF at the $5034 boundary */
} TheronV1SceneScanResume;

/* Authenticate the region's handler-return and scan code. */
bool theron_v1_scene_scan_resume_read_us(const uint8_t *, size_t, const char *,
    TheronV1SceneScanResumeSource *);
bool theron_v1_scene_scan_resume_read_jp(const uint8_t *, size_t, const char *,
    TheronV1SceneScanResumeSource *);
/* Resume after the supported type-6 handler. Supply the saved pre-handler
 * cursor and stacked Y, current $32 and restored $BA, and current $2C0B
 * slot RAM. Scan until the next nonempty item or stop before $5034.
 * No handler, ground lookup or other game routine is executed. Failure
 * leaves out unchanged. Inputs and output must not overlap. */
bool theron_v1_scene_scan_resume_jp(const TheronV1SceneScanResumeSource *,
    uint16_t saved_handle, uint8_t saved_y, uint8_t saved_cursor,
    uint8_t x, uint8_t direction, const uint8_t *ram, size_t ram_size,
    TheronV1SceneScanResume *out);
bool theron_v1_scene_scan_resume_us(const TheronV1SceneScanResumeSource *,
    uint16_t saved_handle, uint8_t saved_y, uint8_t saved_cursor,
    uint8_t x, uint8_t direction, const uint8_t *ram, size_t ram_size,
    TheronV1SceneScanResume *out);
#endif

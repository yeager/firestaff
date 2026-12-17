#ifndef THERON_V1_SCENE_RENDER_SLOT_SCAN_H
#define THERON_V1_SCENE_RENDER_SLOT_SCAN_H

#include "theron_v1_scene_camera.h"

#define THERON_SCENE_RENDER_SLOT_RAM_SIZE 0xf0u

typedef struct {
    TheronV1SceneCameraSource camera;
    uint32_t tag;
} TheronV1SceneRenderSlotScanSource;

typedef struct {
    uint8_t x, y, direction, cursor, busy;
} TheronV1SceneRenderSlotScanStart;

typedef struct {
    uint16_t handle;
    uint8_t stage, index, next_cursor;
} TheronV1SceneRenderSlotScanItem;

typedef enum {
    THERON_RENDER_SCAN_INVALID,
    THERON_RENDER_SCAN_ITEM,
    THERON_RENDER_SCAN_END
} TheronV1SceneRenderSlotScanResult;

bool theron_v1_scene_render_slot_scan_read_us(const uint8_t *track,
    size_t size, const char *md5, TheronV1SceneRenderSlotScanSource *out);
bool theron_v1_scene_render_slot_scan_read_jp(const uint8_t *track,
    size_t size, const char *md5, TheronV1SceneRenderSlotScanSource *out);

/* $CC9A alternate branch and $CD3F/$CD8C setup. gate is $2EFB,
 * count is $DA, pose is $40/$41/$3F. */
bool theron_v1_scene_render_slot_scan_begin_jp(
    const TheronV1SceneRenderSlotScanSource *source,
    uint8_t gate, uint8_t count, uint8_t x, uint8_t y, uint8_t facing,
    TheronV1SceneRenderSlotScanStart *out);

/* $CD9A skips empty slots in ascending stage order, stopping immediately
 * before $5D8B. Supply current contiguous RAM at $2C0B. After handling
 * an item, resume with next_cursor and the current RAM. END reaches
 * the $5034 boundary. The helper does not execute $5D8B or change RAM.
 * Output is unchanged on INVALID or END. */
TheronV1SceneRenderSlotScanResult theron_v1_scene_render_slot_scan_next_jp(
    const TheronV1SceneRenderSlotScanSource *source, uint8_t direction,
    uint8_t cursor, const uint8_t *ram, size_t ram_size,
    TheronV1SceneRenderSlotScanItem *out);
/* The US source has relocated calls and scratch addresses. Its scan
 * follows the same slot ordering and uses the same live RAM contract. */
bool theron_v1_scene_render_slot_scan_begin_us(
    const TheronV1SceneRenderSlotScanSource *source,
    uint8_t gate, uint8_t count, uint8_t x, uint8_t y, uint8_t facing,
    TheronV1SceneRenderSlotScanStart *out);
TheronV1SceneRenderSlotScanResult theron_v1_scene_render_slot_scan_next_us(
    const TheronV1SceneRenderSlotScanSource *source, uint8_t direction,
    uint8_t cursor, const uint8_t *ram, size_t ram_size,
    TheronV1SceneRenderSlotScanItem *out);
#endif

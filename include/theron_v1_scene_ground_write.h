#ifndef THERON_V1_SCENE_GROUND_WRITE_H
#define THERON_V1_SCENE_GROUND_WRITE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { uint32_t tag; } TheronV1SceneGroundWriteSource;

bool theron_v1_scene_ground_write_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneGroundWriteSource *out);

/* Physical live views. The table window is MPR3=$00+$0C. It may alias
 * the target window. The caller owns all memory and the source path. */
typedef struct { uint8_t bank; const uint8_t *bytes; size_t size; } TheronV1SceneGroundTables;
typedef struct { uint8_t bank; uint8_t *bytes; size_t size; } TheronV1SceneGroundBank;

typedef struct {
    uint16_t address;
    uint8_t bank, before, after;
} TheronV1SceneGroundWrite;

/* $6E:CC56/CC5B. The caller supplies the predecessor handle resolved by
 * the preceding list walk and the successor word already read by $5179.
 * Type 3 only. The two bytes are stored low first. */
bool theron_v1_scene_ground_link_write_jp(const TheronV1SceneGroundWriteSource *source,
    uint8_t base, uint16_t predecessor, uint16_t successor,
    const TheronV1SceneGroundTables *tables, TheronV1SceneGroundBank *target,
    uint8_t *mpr3, TheronV1SceneGroundWrite *result);

/* $6A:CDEB. For a type 3 handle, resolve $5142 then AND byte 2 with
 * $80. This is separate from the link write and has its own source path. */
bool theron_v1_scene_ground_attribute_write_jp(const TheronV1SceneGroundWriteSource *source,
    uint8_t base, uint16_t handle, const TheronV1SceneGroundTables *tables,
    TheronV1SceneGroundBank *target, uint8_t *mpr3, TheronV1SceneGroundWrite *result);

/* US source-bound variants use the US type-table offsets. */
bool theron_v1_scene_ground_write_read_us(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneGroundWriteSource *out);
bool theron_v1_scene_ground_link_write_us(const TheronV1SceneGroundWriteSource *source,
    uint8_t base, uint16_t predecessor, uint16_t successor,
    const TheronV1SceneGroundTables *tables, TheronV1SceneGroundBank *target,
    uint8_t *mpr3, TheronV1SceneGroundWrite *result);
bool theron_v1_scene_ground_attribute_write_us(const TheronV1SceneGroundWriteSource *source,
    uint8_t base, uint16_t handle, const TheronV1SceneGroundTables *tables,
    TheronV1SceneGroundBank *target, uint8_t *mpr3, TheronV1SceneGroundWrite *result);
#endif

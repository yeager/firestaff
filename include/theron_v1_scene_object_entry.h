#ifndef THERON_V1_SCENE_OBJECT_ENTRY_H
#define THERON_V1_SCENE_OBJECT_ENTRY_H
#include "theron_v1_scene_object_call.h"
#include "theron_v1_scene_object_render.h"

typedef struct {
    TheronV1SceneObjectCallSource call;
    TheronV1SceneObjectRenderSource render;
    uint32_t tag;
} TheronV1SceneObjectEntrySource;

typedef struct {
    TheronV1SceneObjectCall call;
    TheronV1SceneObjectRender render;
} TheronV1SceneObjectEntry;

typedef enum {
    THERON_OBJECT_ENTRY_INVALID=-1,
    THERON_OBJECT_ENTRY_SKIP,
    THERON_OBJECT_ENTRY_RETURN,
    THERON_OBJECT_ENTRY_TILE
} TheronV1SceneObjectEntryAction;

bool theron_v1_scene_object_entry_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneObjectEntrySource *out);

/* Enter one of the source-selected $B29F/$B368/$B431 (JP) or
 * $B322/$B3EB/$B4B4 (US) drawing entries. setup must be the live
 * selected gate. work_ram is $2000..$3FFF and must alias the bus's
 * MPR1 RAM. MPR5=$70 and MPR6=$69 are the source mappings at entry.
 * The caller supplies the live $47, coordinates, mappings and binary
 * arithmetic mode. A TILE result has already executed $C515 setup and
 * supplies $C522 as next_pc; continue with object_render_tile. RETURN supplies the caller PC after
 * clipping, SKIP supplies the branch target. CPU stack/flags/IRQ timing
 * remain caller-owned. Bus accesses and mapping changes must succeed.
 * Invalid live code or arguments can leave scratch/mappings changed after
 * execution begins; discard that execution state on failure.
 */
TheronV1SceneObjectEntryAction theron_v1_scene_object_entry_begin(
    const TheronV1SceneObjectEntrySource *source,const TheronV1SceneTileSetup *setup,
    const Theron_V1_World *world,uint8_t *work_ram,size_t ram_size,
    const TheronV1BitmapBlockBus *bus,TheronV1SceneMapMpr map_mpr,
    uint8_t mpr5,uint8_t mpr6,bool decimal_mode,
    TheronV1SceneObjectEntry *out,uint16_t *next_pc);
#endif

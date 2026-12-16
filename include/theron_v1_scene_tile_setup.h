#ifndef THERON_V1_SCENE_TILE_SETUP_H
#define THERON_V1_SCENE_TILE_SETUP_H

#include "theron_v1_scene_draw_gates.h"

typedef struct {
    TheronV1SceneDrawGateSource gates;
    bool jp;
    uint32_t tag;
} TheronV1SceneTileSetupSource;

typedef enum {
    THERON_TILE_SETUP_OPEN_SCAN,
    THERON_TILE_SETUP_GROUND_SCAN,
    THERON_TILE_SETUP_OBJECT_SCAN,
    THERON_TILE_SETUP_FINISH,
    THERON_TILE_SETUP_EXTERNAL_5678,
    THERON_TILE_SETUP_EXTERNAL_56D1
} TheronV1SceneTileSetupRoute;

enum {
    THERON_TILE_SETUP_WRITE_B6_B8=1u,
    THERON_TILE_SETUP_WRITE_BA=2u,
    THERON_TILE_SETUP_WRITE_BB=4u,
    THERON_TILE_SETUP_CLEAR_27AB=8u
};

typedef struct {
    TheronV1SceneDrawGate gate;
    TheronV1SceneTileSetupRoute route;
    uint16_t next_pc;
    uint8_t low, family, b9, value_47, b6, b7, b8, ba, bb;
    unsigned writes;
} TheronV1SceneTileSetup;

bool theron_v1_scene_tile_setup_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneTileSetupSource *out);

/* Project the next enabled scene command through $5527/$5529.
 * The result identifies the next source boundary and the selected scratch
 * fields written after $50F1/$50F6. The caller owns bank and ground lookup
 * effects, all object scans, and the drawing entry. END/INVALID leave out
 * unchanged. The live world must retain the matching source receipt. */
TheronV1SceneDrawGateResult theron_v1_scene_tile_setup_next(
    const TheronV1SceneTileSetupSource *source,unsigned cursor,
    const uint8_t *ram_2702,size_t ram_size,const Theron_V1_World *world,
    TheronV1SceneTileSetup *out);

#endif

#ifndef THERON_V1_SCENE_DIRECT_H
#define THERON_V1_SCENE_DIRECT_H
#include "theron_v1_scene_bitmap.h"
#include "theron_v1_scene_descriptor.h"
#include "theron_v1_scene_plane.h"

typedef struct {
    TheronV1SceneBitmapSource bitmap;
    uint32_t tag;
    bool jp;
} TheronV1SceneDirectSource;
typedef struct {
    uint16_t saved_pointer;
    uint8_t saved_mpr5,remaining;
    unsigned phase;
} TheronV1SceneDirect;
typedef struct {
    uint16_t pc,return_pc;
    uint8_t a,x;
} TheronV1SceneDirectCall;
typedef enum {
    THERON_DIRECT_INVALID=-1,
    THERON_DIRECT_PLANE,
    THERON_DIRECT_ROWS,
    THERON_DIRECT_RETURN
} TheronV1SceneDirectAction;
bool theron_v1_scene_direct_read(const uint8_t *,size_t,const char *,
    TheronV1SceneDirectSource *);
/* Enter $C19C after the $C188 clip accepts. saved_pointer is the original
 * $01/$02 captured by post_commands_display_begin. Execute source bank
 * mappings, descriptor setup and $C4AB. PLANE yields $CBF9 with A=4.
 * ROWS yields $CC9B. Caller owns the actual VDC routines, CPU stack,
 * timing and flags. MPR5=$70 and MPR6=$69 are required. */
TheronV1SceneDirectAction theron_v1_scene_direct_begin(
    const TheronV1SceneDirectSource *,const TheronV1BitmapBlockBus *,
    TheronV1SceneMapMpr,uint8_t mpr5,uint8_t mpr6,bool decimal,
    uint16_t saved_pointer,TheronV1SceneDirect *,TheronV1SceneDirectCall *);
/* After each source $CBF9 returns to $CB81, advance the plane loop.
 * The caller executes $CC9B and the remaining $CB5A code at ROWS. */
TheronV1SceneDirectAction theron_v1_scene_direct_plane_return(
    const TheronV1SceneDirectSource *,const TheronV1BitmapBlockBus *,
    uint16_t returned_pc,TheronV1SceneDirect *,TheronV1SceneDirectCall *);
/* Execute direct_begin and every $CBF9 plane call on the same live bus.
 * Returns ROWS at $CC9B. Both sources must describe the same region.
 * Failure after begin can leave mappings and RAM advanced. The caller
 * owns CPU timing, the row renderer and recovery after failure. */
TheronV1SceneDirectAction theron_v1_scene_direct_run_planes(
    const TheronV1SceneDirectSource *,const TheronV1ScenePlaneSource *,
    const TheronV1BitmapBlockBus *,TheronV1SceneMapMpr,uint8_t mpr5,
    uint8_t mpr6,bool decimal,uint16_t saved_pointer,
    TheronV1SceneDirect *,TheronV1SceneDirectCall *);
/* After the complete $CB5A returns to $C1D3, restore MPR5 and execute
 * $C1D6 cleanup and $59A3. The result is the source continuation PC. */
TheronV1SceneDirectAction theron_v1_scene_direct_finish(
    const TheronV1SceneDirectSource *,const TheronV1BitmapBlockBus *,
    uint8_t *ram,size_t size,uint16_t returned_pc,bool decimal,
    TheronV1SceneDirect *,TheronV1SceneDirectCall *);
#endif

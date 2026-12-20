#ifndef NEXUS_V1_GAME_SCENE_H
#define NEXUS_V1_GAME_SCENE_H

#include "nexus_v1_game.h"
#include "nexus_v1_title_scene_transforms.h"
#include "nexus_v1_title_scene_render.h"

/* Convert the native game pose to the source scene transform route.
 * The caller supplies the DGN and its level index, camera configuration,
 * and independently owned vertical and tilt offsets. A bound retail New Game
 * uses the source vertical offset on its first tick. The grid pose is
 * cell-centered until continuous movement state is available. */
int nexus_v1_game_scene_transforms(const Nexus_V1_GameState *game,
    int dgn_level, const uint8_t *dgn, size_t dgn_size, uint32_t radius,
    int32_t vertical_offset, const uint16_t tilt[3],
    const Nexus_V1_SceneCamera *previous, int32_t height_offset,
    int16_t vertical_step, const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_SceneCamera *camera, Nexus_V1_SceneWindow *window,
    Nexus_V1_TitleSceneTransform *output, size_t capacity, size_t *count);

/* Render from the native party cell and direction. The template supplies
 * source and hardware state. Its nodes and window are replaced. Frame,
 * camera, window and receipt change only on success. Scratch may change
 * on failure. The template's DGN must match the supplied game level. */
int nexus_v1_game_scene_render(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *scene_template,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    const Nexus_V1_GameState *game, int dgn_level, uint32_t radius,
    int32_t vertical_offset, const uint16_t tilt[3],
    const Nexus_V1_SceneCamera *previous, int32_t height_offset,
    int16_t vertical_step, const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_TitleSceneTransform *transforms, size_t capacity,
    Nexus_V1_SceneCamera *camera, Nexus_V1_SceneWindow *window,
    Nexus_V1_GameplaySceneRenderReceipt *receipt);
/* Compose source HUD state with the party-cell scene. Output receipts and
 * camera state are published only on success. */
int nexus_v1_game_scene_render_hud(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *scene_template,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    const Nexus_V1_GameState *game, int dgn_level, uint32_t radius,
    int32_t vertical_offset, const uint16_t tilt[3],
    const Nexus_V1_SceneCamera *previous, int32_t height_offset,
    int16_t vertical_step, const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_TitleSceneTransform *transforms, size_t capacity,
    Nexus_V1_SceneCamera *camera, Nexus_V1_SceneWindow *window,
    const Nexus_V1_HudSceneInput *hud,
    Nexus_V1_GameplaySceneRenderReceipt *receipt,
    Nexus_V1_HudSceneReceipt *hud_receipt);

/* The Saturn bucket origin is derived from the preceding grid projection.
 * Repeated renders of the same camera and window reuse the same origin. */
typedef struct {
    Nexus_V1_SceneCamera camera;
    Nexus_V1_SceneWindow window;
    const Nexus_V1_Level *level;
    int32_t current, next;
    int32_t current_shift, next_shift;
    int valid;
} Nexus_V1_SceneDepthHistory;

int nexus_v1_game_scene_render_hud_depth(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *scene_template,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    const Nexus_V1_GameState *game, int dgn_level, uint32_t radius,
    int32_t vertical_offset, const uint16_t tilt[3],
    const Nexus_V1_SceneCamera *previous, int32_t height_offset,
    int16_t vertical_step, const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_TitleSceneTransform *transforms, size_t capacity,
    Nexus_V1_SceneCamera *camera, Nexus_V1_SceneWindow *window,
    const Nexus_V1_HudSceneInput *hud,
    Nexus_V1_GameplaySceneRenderReceipt *receipt,
    Nexus_V1_HudSceneReceipt *hud_receipt, Nexus_V1_SceneDepthHistory *history);

/* Render the current level from a continuous entity pose. The pose may
 * cross a cell boundary during movement. The caller owns its timing and
 * the verified display state. Frame, camera, window and receipt change
 * only on success. Scratch storage may change on failure. */
int nexus_v1_game_scene_render_pose(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *scene_template,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    const Nexus_V1_GameState *game, int dgn_level, uint32_t radius,
    const Nexus_V1_SceneCamera *previous, const int32_t position[3],
    const uint16_t angles[3], int32_t height_offset, int16_t vertical_step,
    const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_TitleSceneTransform *transforms, size_t capacity,
    Nexus_V1_SceneCamera *camera, Nexus_V1_SceneWindow *window,
    Nexus_V1_GameplaySceneRenderReceipt *receipt);
/* Continuous-pose rendering with the same source HUD composition. */
int nexus_v1_game_scene_render_pose_hud(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *scene_template,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    const Nexus_V1_GameState *game, int dgn_level, uint32_t radius,
    const Nexus_V1_SceneCamera *previous, const int32_t position[3],
    const uint16_t angles[3], int32_t height_offset, int16_t vertical_step,
    const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_TitleSceneTransform *transforms, size_t capacity,
    Nexus_V1_SceneCamera *camera, Nexus_V1_SceneWindow *window,
    const Nexus_V1_HudSceneInput *hud,
    Nexus_V1_GameplaySceneRenderReceipt *receipt,
    Nexus_V1_HudSceneReceipt *hud_receipt);
/* Render from the 16-byte Saturn placement record. The record's grid
 * coordinates must agree with the game state. Height and angles retain their
 * separate source owners. Outputs follow render_pose failure rules. */
int nexus_v1_game_scene_render_placement(Nexus_V1_Vdp2SceneFrame *frame,
    const Nexus_V1_TitleSceneRenderInput *scene_template,
    Nexus_V1_TitleSceneRenderWorkspace *workspace,
    const Nexus_V1_GameState *game, int dgn_level, uint32_t radius,
    const Nexus_V1_SceneCamera *previous, const uint8_t *placement,
    size_t placement_size, int32_t height, const uint16_t angles[3],
    int32_t height_offset, int16_t vertical_step,
    const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_TitleSceneTransform *transforms, size_t capacity,
    Nexus_V1_SceneCamera *camera, Nexus_V1_SceneWindow *window,
    Nexus_V1_GameplaySceneRenderReceipt *receipt);
#endif

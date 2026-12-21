#include "nexus_v1_game_scene.h"
#include "nexus_v1_saturn_position.h"
#include "nexus_v1_flat_grid_geometry.h"
#include "nexus_v1_scene_depth_bucket.h"

static uint32_t game_long(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
        ((uint32_t)p[2] << 8) | p[3];
}

static int game_center_position(const Nexus_V1_TitleSceneRenderInput *scene,
    const uint8_t *dgn, size_t size, uint32_t x, uint32_t z, int32_t offset,
    int32_t position[3])
{
    uint32_t level, grid, length;
    const uint8_t *ram;
    if (!scene || !scene->live_grid_required)
        return nexus_v1_grid_center_position(dgn, size, x, z, offset, position);
    ram = scene->work_ram_high;
    if (!ram || scene->work_ram_size != 0x100000u ||
        !scene->work_ram_scene_verified || !dgn || size < 20) return 0;
    level = game_long(ram + 0x6457c);
    length = game_long(dgn + 0x10);
    if (level < 0x06000000u || level > 0x060fffc8u || (level & 3u) ||
        length < 32768u || length > 0x06100000u - level) return 0;
    grid = game_long(ram + (level - 0x06000000u) + 0x14);
    if (grid < level || grid - level > length - 32768u || (grid & 3u)) return 0;
    return nexus_v1_grid_center_position_live(ram + (grid - 0x06000000u),
        32768u, x, z, offset, position);
}

static int game_live_transforms(const Nexus_V1_TitleSceneRenderInput *scene,
    const uint8_t *dgn, size_t size, uint32_t radius,
    const Nexus_V1_SceneCamera *previous, const int32_t position[3],
    const uint16_t angles[3], int32_t height, int16_t step,
    const uint8_t *dm, size_t dm_size, const int32_t camera_parent[12],
    const int32_t scene_parent[12], Nexus_V1_SceneCamera *camera,
    Nexus_V1_SceneWindow *window, Nexus_V1_TitleSceneTransform *output,
    size_t capacity, size_t *count)
{
    if (scene && scene->live_grid_required)
        return nexus_v1_scene_live_transforms_from_work_ram(dgn, size,
            scene->work_ram_high, scene->work_ram_size, scene->work_ram_scene_verified,
            radius, previous, position, angles, height, step, dm, dm_size,
            camera_parent, scene_parent, camera, window, output, capacity, count);
    return nexus_v1_scene_live_transforms(dgn, size, radius, previous, position,
        angles, height, step, dm, dm_size, camera_parent, scene_parent,
        camera, window, output, capacity, count);
}

static int game_scene_transforms(const Nexus_V1_TitleSceneRenderInput *scene,
    const Nexus_V1_GameState *game,
    int dgn_level, const uint8_t *dgn, size_t size, uint32_t radius,
    int32_t vertical_offset, const uint16_t tilt[3],
    const Nexus_V1_SceneCamera *previous, int32_t height_offset,
    int16_t vertical_step, const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_SceneCamera *camera, Nexus_V1_SceneWindow *window,
    Nexus_V1_TitleSceneTransform *output, size_t capacity, size_t *count)
{
    uint16_t angles[3];
    if (!game || !tilt || dgn_level < NEXUS_V1_FIRST_PLAYABLE_LEVEL ||
        dgn_level >= 16 || game->current_level != dgn_level ||
        game->party_x < 0 || game->party_x >= 64 ||
        game->party_y < 0 || game->party_y >= 64)
        return 0;
    angles[0] = tilt[0];
    angles[2] = tilt[2];
    if (game->saturn_live_pose_bound) {
        const uint8_t *placement = game->saturn_live_placement;
        int32_t position[3];
        if (game->saturn_live_level != dgn_level ||
            game->saturn_live_direction != game->party_dir ||
            ((unsigned)placement[0] << 8 | placement[1]) != (unsigned)game->party_x ||
            ((unsigned)placement[2] << 8 | placement[3]) != (unsigned)game->party_y ||
            !nexus_v1_saturn_placement_position(placement, 16,
                game->saturn_live_height, position))
            return 0;
        angles[1] = game->saturn_live_heading;
        return game_live_transforms(scene, dgn, size, radius, previous, position,
            angles, height_offset, vertical_step, dm, dm_size, camera_parent,
            scene_parent, camera, window, output, capacity, count);
    }
    /* A cardinal grid center cannot recover a lost continuous source pose. */
    if (game->saturn_live_pose_required) return 0;
    if (!nexus_v1_saturn_direction_heading(game->party_dir, &angles[1])) return 0;
    if (!game->saturn_start_cell_departed &&
        game->dungeon_start.saturn_initial_placement_bound &&
        game->dungeon_start.status == NEXUS_V1_DUNGEON_START_READY &&
        game->dungeon_start.level == dgn_level &&
        game->dungeon_start.party_x == game->party_x &&
        game->dungeon_start.party_y == game->party_y) {
        const uint8_t *placement = game->dungeon_start.saturn_initial_placement;
        int32_t center[3], position[3];
        if (((unsigned)placement[0] << 8 | placement[1]) != (unsigned)game->party_x ||
            ((unsigned)placement[2] << 8 | placement[3]) != (unsigned)game->party_y ||
            !game_center_position(scene, dgn, size, (uint32_t)game->party_x,
                (uint32_t)game->party_y, NEXUS_V1_RETAIL_NEW_GAME_VERTICAL_OFFSET, center) ||
            !nexus_v1_saturn_placement_position(placement, 16, center[1], position))
            return 0;
        return game_live_transforms(scene, dgn, size, radius, previous, position,
            angles, height_offset, vertical_step, dm, dm_size, camera_parent,
            scene_parent, camera, window, output, capacity, count);
    }
    if (scene && scene->live_grid_required) {
        int32_t position[3];
        if (!game_center_position(scene, dgn, size, (uint32_t)game->party_x,
                (uint32_t)game->party_y, vertical_offset, position)) return 0;
        return game_live_transforms(scene, dgn, size, radius, previous, position,
            angles, height_offset, vertical_step, dm, dm_size, camera_parent,
            scene_parent, camera, window, output, capacity, count);
    }
    return nexus_v1_scene_grid_transforms(dgn, size, (uint32_t)game->party_x,
        (uint32_t)game->party_y, radius, vertical_offset, angles, previous,
        height_offset, vertical_step, dm, dm_size, camera_parent, scene_parent,
        camera, window, output, capacity, count);
}

int nexus_v1_game_scene_transforms(const Nexus_V1_GameState *game,
    int dgn_level, const uint8_t *dgn, size_t size, uint32_t radius,
    int32_t vertical_offset, const uint16_t tilt[3],
    const Nexus_V1_SceneCamera *previous, int32_t height_offset,
    int16_t vertical_step, const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_SceneCamera *camera, Nexus_V1_SceneWindow *window,
    Nexus_V1_TitleSceneTransform *output, size_t capacity, size_t *count)
{
    return game_scene_transforms(NULL, game, dgn_level, dgn, size, radius,
        vertical_offset, tilt, previous, height_offset, vertical_step, dm, dm_size,
        camera_parent, scene_parent, camera, window, output, capacity, count);
}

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
    Nexus_V1_GameplaySceneRenderReceipt *receipt)
{
    Nexus_V1_SceneCamera next_camera;
    Nexus_V1_SceneWindow next_window;
    Nexus_V1_TitleSceneRenderInput scene;
    Nexus_V1_FloorTextureBinding floor_binding;
    Nexus_V1_FloorTextureOrder floor_order[NEXUS_V1_FLOOR_TEXTURE_ORDER_CAPACITY];
    size_t count = 0;
    if (!frame || !scene_template || !scene_template->dgn ||
        scene_template->dgn_size <= 0 || !workspace || !workspace->queue ||
        workspace->queue->count || !camera || !window || !receipt)
        return 0;
    scene = *scene_template;
    if (!game_scene_transforms(&scene, game, dgn_level, scene.dgn,
            (size_t)scene.dgn_size, radius, vertical_offset, tilt, previous,
            height_offset, vertical_step, dm, dm_size, camera_parent,
            scene_parent, &next_camera, &next_window, transforms, capacity, &count))
        return 0;
    scene.nodes = transforms;
    scene.node_count = count;
    scene.window = &next_window;
    nexus_v1_scene_resolve_render_binding(&scene, dm, dm_size);
    if (!nexus_v1_title_scene_bind_floor_textures(&scene, dm, dm_size, &next_camera,
            camera_parent, scene_parent, floor_order, NEXUS_V1_FLOOR_TEXTURE_ORDER_CAPACITY,
            &floor_binding)) return 0;
    if (!nexus_v1_gameplay_scene_render(frame, &scene, workspace, receipt)) return 0;
    *camera = next_camera;
    *window = next_window;
    return 1;
}

static int same_depth_pose(const Nexus_V1_SceneDepthHistory *history,
    const Nexus_V1_SceneCamera *camera, const Nexus_V1_SceneWindow *window,
    const Nexus_V1_Level *level)
{
    size_t i;
    if (!history->valid || history->level != level || history->camera.order != camera->order ||
        history->window.x != window->x || history->window.z != window->z ||
        history->window.width != window->width || history->window.height != window->height)
        return 0;
    for (i = 0; i < 3; ++i)
        if (history->camera.first_translation[i] != camera->first_translation[i] ||
            history->camera.origin_translation[i] != camera->origin_translation[i] ||
            history->camera.angles[i] != camera->angles[i]) return 0;
    return 1;
}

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
    Nexus_V1_HudSceneReceipt *hud_receipt, Nexus_V1_SceneDepthHistory *history)
{
    Nexus_V1_SceneCamera next_camera;
    Nexus_V1_SceneWindow next_window;
    Nexus_V1_TitleSceneRenderInput scene;
    Nexus_V1_FloorTextureBinding floor_binding;
    Nexus_V1_FloorTextureOrder floor_order[NEXUS_V1_FLOOR_TEXTURE_ORDER_CAPACITY];
    size_t count = 0;
    if (!frame || !scene_template || !scene_template->dgn ||
        scene_template->dgn_size <= 0 || !workspace || !workspace->queue ||
        workspace->queue->count || !camera || !window || !receipt)
        return 0;
    scene = *scene_template;
    if (!game_scene_transforms(&scene, game, dgn_level, scene.dgn,
            (size_t)scene.dgn_size, radius, vertical_offset, tilt, previous,
            height_offset, vertical_step, dm, dm_size, camera_parent,
            scene_parent, &next_camera, &next_window, transforms, capacity, &count))
        return 0;
    scene.nodes = transforms;
    scene.node_count = count;
    scene.window = &next_window;
    nexus_v1_scene_resolve_render_binding(&scene, dm, dm_size);
    if (!nexus_v1_title_scene_bind_floor_textures(&scene, dm, dm_size, &next_camera,
            camera_parent, scene_parent, floor_order, NEXUS_V1_FLOOR_TEXTURE_ORDER_CAPACITY,
            &floor_binding)) return 0;
    if (history && history->valid && history->level == scene.level) {
        int same = same_depth_pose(history, &next_camera, &next_window, scene.level);
        scene.near_depth = same ? history->current : history->next;
        scene.depth_shift = same ? history->current_shift : history->next_shift;
    }
    if (!nexus_v1_gameplay_scene_render_hud(frame, &scene, workspace, hud, receipt, hud_receipt)) return 0;
    if (history) {
        history->camera = next_camera;
        history->window = next_window;
        history->level = scene.level;
        history->current = scene.near_depth;
        history->next = receipt->grid_near_depth;
        history->current_shift = scene.depth_shift;
        history->next_shift = scene.depth_shift;
        history->valid = receipt->grid_near_valid;
        if (history->valid && !nexus_v1_scene_depth_shift(receipt->grid_near_depth,
                receipt->grid_far_depth, scene.depth_shift_base, &history->next_shift))
            history->valid = 0;
    }
    *camera = next_camera;
    *window = next_window;
    return 1;
}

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
    Nexus_V1_HudSceneReceipt *hud_receipt)
{
    return nexus_v1_game_scene_render_hud_depth(frame, scene_template, workspace,
        game, dgn_level, radius, vertical_offset, tilt, previous, height_offset,
        vertical_step, dm, dm_size, camera_parent, scene_parent, transforms, capacity,
        camera, window, hud, receipt, hud_receipt, NULL);
}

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
    Nexus_V1_GameplaySceneRenderReceipt *receipt)
{
    if (!game || dgn_level < NEXUS_V1_FIRST_PLAYABLE_LEVEL || dgn_level >= 16 ||
        game->current_level != dgn_level || game->party_x < 0 || game->party_x >= 64 ||
        game->party_y < 0 || game->party_y >= 64)
        return 0;
    return nexus_v1_live_gameplay_scene_render(frame, scene_template, workspace,
        radius, previous, position, angles, height_offset, vertical_step, dm,
        dm_size, camera_parent, scene_parent, transforms, capacity, camera,
        window, receipt);
}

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
    Nexus_V1_HudSceneReceipt *hud_receipt)
{
    Nexus_V1_SceneCamera next_camera;
    Nexus_V1_SceneWindow next_window;
    Nexus_V1_TitleSceneRenderInput scene;
    Nexus_V1_FloorTextureBinding floor_binding;
    Nexus_V1_FloorTextureOrder floor_order[NEXUS_V1_FLOOR_TEXTURE_ORDER_CAPACITY];
    size_t count = 0;
    if (!game || dgn_level < NEXUS_V1_FIRST_PLAYABLE_LEVEL || dgn_level >= 16 ||
        game->current_level != dgn_level || game->party_x < 0 || game->party_x >= 64 ||
        game->party_y < 0 || game->party_y >= 64)
        return 0;
    if (!frame || !scene_template || !scene_template->dgn ||
        scene_template->dgn_size <= 0 || !workspace || !workspace->queue ||
        workspace->queue->count || !transforms || !camera || !window ||
        !receipt || !hud || !hud_receipt)
        return 0;
    scene = *scene_template;
    if (scene.live_grid_required ?
        !nexus_v1_scene_live_transforms_from_work_ram(scene.dgn, (size_t)scene.dgn_size,
            scene.work_ram_high, scene.work_ram_size, scene.work_ram_scene_verified,
            radius, previous, position, angles, height_offset, vertical_step,
            dm, dm_size, camera_parent, scene_parent, &next_camera, &next_window,
            transforms, capacity, &count) :
        !nexus_v1_scene_live_transforms(scene.dgn, (size_t)scene.dgn_size,
            radius, previous, position, angles, height_offset, vertical_step,
            dm, dm_size, camera_parent, scene_parent, &next_camera, &next_window,
            transforms, capacity, &count))
        return 0;
    scene.nodes = transforms;
    scene.node_count = count;
    scene.window = &next_window;
    nexus_v1_scene_resolve_render_binding(&scene, dm, dm_size);
    if (!nexus_v1_title_scene_bind_floor_textures(&scene, dm, dm_size, &next_camera,
            camera_parent, scene_parent, floor_order, NEXUS_V1_FLOOR_TEXTURE_ORDER_CAPACITY,
            &floor_binding)) return 0;
    if (!nexus_v1_gameplay_scene_render_hud(frame, &scene, workspace, hud,
            receipt, hud_receipt)) return 0;
    *camera = next_camera;
    *window = next_window;
    return 1;
}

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
    Nexus_V1_GameplaySceneRenderReceipt *receipt)
{
    int32_t position[3];
    if (!game || !placement || placement_size < 16 || !angles ||
        game->party_x != (int)((unsigned)placement[0] << 8 | placement[1]) ||
        game->party_y != (int)((unsigned)placement[2] << 8 | placement[3]) ||
        !nexus_v1_saturn_placement_position(placement, placement_size,
                                           height, position))
        return 0;
    return nexus_v1_game_scene_render_pose(frame, scene_template, workspace,
        game, dgn_level, radius, previous, position, angles, height_offset,
        vertical_step, dm, dm_size, camera_parent, scene_parent, transforms,
        capacity, camera, window, receipt);
}

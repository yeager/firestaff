#include "nexus_v1_game_scene.h"
#include "nexus_v1_saturn_position.h"

int nexus_v1_game_scene_transforms(const Nexus_V1_GameState *game,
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
        game->party_y < 0 || game->party_y >= 64 ||
        !nexus_v1_saturn_direction_heading(game->party_dir, &angles[1]))
        return 0;
    angles[0] = tilt[0];
    angles[2] = tilt[2];
    return nexus_v1_scene_grid_transforms(dgn, size, (uint32_t)game->party_x,
        (uint32_t)game->party_y, radius, vertical_offset, angles, previous,
        height_offset, vertical_step, dm, dm_size, camera_parent, scene_parent,
        camera, window, output, capacity, count);
}

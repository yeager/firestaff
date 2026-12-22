#include "dm2_v2_live_scene.h"
#include "dm2_v1_game.h"
#include "dm2_v1_runtime.h"

static int dm2_v2_live_door_query(void *context, int map, int x, int y)
{
    (void)context;
    return dm2_v1_runtime_get_door_state(map, x, y);
}

int dm2_v2_live_scene_capture(const DM2_V1_BootProfile *profile,
                              DM2_V2_LiveScene *out)
{
    const DM2_V1_GameState *game;
    const DM2_V1_DungeonData *dungeon;
    DM2_V2_LiveScene candidate;
    int map, x, y, dir;
    if (!profile || !out || !profile->dm2_state || !profile->dungeon_data ||
        !dm2_v1_runtime_get_party_pose(&map, &x, &y, &dir))
        return 0;
    game = (const DM2_V1_GameState *)profile->dm2_state;
    dungeon = (const DM2_V1_DungeonData *)profile->dungeon_data;
    if (game->current_level != map || game->party_x != x ||
        game->party_y != y || game->party_dir != dir ||
        !dm2_v2_scene_capture_cells(dungeon, map, x, y, dir,
                                    &candidate.cells) ||
        !dm2_v2_scene_build_mesh(&candidate.cells, &candidate.mesh) ||
        !dm2_v2_scene_capture_doors(&candidate.cells,
                                    dm2_v2_live_door_query, NULL,
                                    &candidate.doors))
        return 0;
    *out = candidate;
    return 1;
}

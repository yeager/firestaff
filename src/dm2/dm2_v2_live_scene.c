#include "dm2_v2_live_scene.h"
#include "dm2_v1_game.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_asset_loader.h"
#include <string.h>

/* SKWIN/DME.h Door::DoorType/OpeningDir/Button/ButtonState and
 * SKWINSPX/skguidr5.cpp:5040-5108 select the door panel through DB0, then
 * the map's door graphics. Retain the mounted record before building any
 * 3D panel; the raw type-4 tile alone does not identify its geometry. */
static void dm2_v2_live_scene_bind_door_records(
    const DM2_V1_BootProfile *profile, const DM2_V1_DungeonData *dungeon,
    int map, DM2_V2_SceneDoors *doors)
{
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(profile);
    if (!dungeon || !doors) return;
    for (int i = 0; i < doors->count; ++i) {
        DM2_V2_SceneDoor *door = &doors->doors[i];
        int first = dm2_v1_dungeon_get_first_thing(dungeon, map,
            door->source_x, door->source_y);
        int handle = first < 0 ? -1 :
            dm2_v1_dungeon_find_thing_of_type(dungeon,
                (uint16_t)first, 0, 8);
        int type = -1, index = -1, size = 0;
        const uint8_t *record = handle < 0 ? NULL :
            dm2_v1_dungeon_get_thing_record(dungeon,
                (uint16_t)handle, &type, &index, &size);
        uint16_t word2;
        (void)index;
        if (!record || type != 0 || size < 4) {
            doors->record_unresolved_mask |=
                (uint16_t)(1u << door->cell_index);
            continue;
        }
        /* DB0 remains in the mounted edition's source word order. */
        word2 = dm2_v1_dungeon_read_record_u16(dungeon, record + 2);
        door->source_record_handle = (uint16_t)handle;
        door->source_record_word2 = word2;
        door->record_type = (uint8_t)(word2 & 1u);
        door->ornament_index = (uint8_t)((word2 >> 1) & 0x0fu);
        door->opening_dir = (uint8_t)((word2 >> 5) & 1u);
        door->button = (uint8_t)((word2 >> 6) & 1u);
        door->button_state = (uint8_t)((word2 >> 11) & 1u);
        door->record_source_bound = 1u;
        /* SKWINSPX/src/v4/skguidrw.cpp:5040-5068 selects
         * glbMapDoorType[DoorType()] for the panel image. The mounted map
         * header owns these two slots (as in dm2_runtime_refresh_map_wall_gfx_list). */
        if (map >= 0 && map < dungeon->level_count &&
            ((door->record_type == 0u && dungeon->map_use_door0[map]) ||
             (door->record_type == 1u && dungeon->map_use_door1[map]))) {
            door->door_gfx_index = door->record_type == 0u
                ? (uint16_t)(dungeon->map_door_set0[map] & 0xffu)
                : (uint16_t)(dungeon->map_door_set1[map] & 0xffu);
            door->gfx_source_bound = 1u;
        } else {
            doors->gfx_unresolved_mask |=
                (uint16_t)(1u << door->cell_index);
        }
        /* SKWINSPX/src/v4/skguidrw.cpp:5054-5096 uses image distance-1
         * for doors 1..3 tiles ahead, image 0 at distance 0, and falls back
         * to image 0 when a distance image is absent. Open panels are not
         * drawn. Keep this as an image identity, not decoded pixel data. */
        if (door->state != 0u && door->forward >= 0) {
            int preferred = door->forward > 0 ? door->forward - 1 : 0;
            DM2_V1_GdatEntryQueryReceipt image;
            if (!door->gfx_source_bound || !loader || preferred > 2) {
                doors->panel_image_unresolved_mask |=
                    (uint16_t)(1u << door->cell_index);
                continue;
            }
            if (!dm2_v1_query_gdat_entry_if_loadable(loader,
                    DM2_GDAT_CATEGORY_DOORS, door->door_gfx_index,
                    DM2_GDAT_ENTRY_TYPE_IMAGE, preferred, &image)) {
                if (preferred == 0 || !dm2_v1_query_gdat_entry_if_loadable(
                        loader, DM2_GDAT_CATEGORY_DOORS,
                        door->door_gfx_index, DM2_GDAT_ENTRY_TYPE_IMAGE,
                        0, &image)) {
                    doors->panel_image_unresolved_mask |=
                        (uint16_t)(1u << door->cell_index);
                    continue;
                }
                door->panel_image_fallback = 1u;
                preferred = 0;
            }
            door->panel_image_field = (uint8_t)preferred;
            door->panel_image_receipt_hash = image.receipt_hash;
            door->panel_image_source_bound = 1u;
        }
    }
}

static int dm2_v2_live_door_query(void *context, int map, int x, int y)
{
    (void)context;
    return dm2_v1_runtime_get_door_state(map, x, y);
}

int dm2_v2_live_scene_has_no_creatures(const DM2_V2_LiveScene *scene,
    const DM2_V1_ViewportM11FrameReceipt *frame)
{
    return scene && frame && frame->valid && frame->frame_generation &&
        scene->creature_blits.generation == frame->frame_generation &&
        scene->creature_blits.count == 0 &&
        !frame->creature_material_plan_required;
}

int dm2_v2_live_scene_capture(const DM2_V1_BootProfile *profile,
                              DM2_V2_LiveScene *out)
{
    const DM2_V1_GameState *game;
    const DM2_V1_DungeonData *dungeon;
    DM2_V2_LiveScene candidate;
    DM2_V1_BootExpandedRectReceipt viewport;
    int map, x, y, dir;
    memset(&candidate, 0, sizeof(candidate));
    if (!profile || !out || !profile->dm2_state || !profile->dungeon_data ||
        !dm2_v1_runtime_get_party_pose(&map, &x, &y, &dir))
        return 0;
    game = (const DM2_V1_GameState *)profile->dm2_state;
    dungeon = (const DM2_V1_DungeonData *)profile->dungeon_data;
    if (game->current_level != map || game->party_x != x ||
        game->party_y != y || game->party_dir != dir ||
        !dm2_v1_boot_query_expanded_rect_receipt(profile, 7u, &viewport) ||
        !viewport.valid || viewport.rect_id != 7u ||
        !viewport.raw4_hash || !viewport.receipt_hash ||
        viewport.rect.w != 224 || viewport.rect.h != 136 ||
        viewport.rect.x < 0 || viewport.rect.y < 0 ||
        viewport.rect.x + viewport.rect.w > 320 ||
        viewport.rect.y + viewport.rect.h > 200 ||
        !dm2_v2_scene_capture_cells(dungeon, map, x, y, dir,
                                    &candidate.cells) ||
        !dm2_v2_scene_build_mesh(&candidate.cells, &candidate.mesh) ||
        !dm2_v2_scene_capture_doors(&candidate.cells,
                                    dm2_v2_live_door_query, NULL,
                                    &candidate.doors))
        return 0;
    dm2_v2_live_scene_bind_door_records(profile, dungeon, map,
                                        &candidate.doors);
    candidate.viewport_rect = viewport.rect;
    candidate.viewport_raw4_hash = viewport.raw4_hash;
    candidate.viewport_receipt_hash = viewport.receipt_hash;
    if (dm2_v1_runtime_last_creature_blits(&candidate.creature_blits) &&
        (candidate.creature_blits.map != map ||
         candidate.creature_blits.x != x || candidate.creature_blits.y != y ||
         candidate.creature_blits.direction != dir))
        memset(&candidate.creature_blits, 0, sizeof(candidate.creature_blits));
    *out = candidate;
    return 1;
}

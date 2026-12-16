#include "theron_v1_scene_assets.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

bool theron_v1_scene_assets_read(const uint8_t *track, size_t size,
    const char *md5_hex, TheronV1SceneAssets *out)
{
    TheronV1SceneAssets result = {0};
    Theron_Track02Variant variant;
    if (!track || !md5_hex || !out || !size ||
        size > 128u * 1024u * 1024u ||
        (scene_media_iso(md5_hex) ? size % 2048u : size % 2352u) != 0u)
        return false;
    variant = theron_v1_track02_variant_for_md5(md5_hex);
    if ((!scene_media_iso(md5_hex) &&
         variant != THERON_TRACK02_VARIANT_JP_BIN &&
         variant != THERON_TRACK02_VARIANT_US_BIN) ||
        !theron_v1_track02_raw_bytes_match_md5(track, size, md5_hex) ||
        !theron_v1_scene_initial_read(track, size, md5_hex, &result.initial) ||
        !theron_v1_scene_stage_bands_read(track, size, md5_hex, &result.stage_bands) ||
        !theron_v1_scene_draw_dispatch_read(track, size, md5_hex, &result.draw_dispatch) ||
        !theron_v1_scene_neighbors_read(track, size, md5_hex, &result.neighbors) ||
        !theron_v1_scene_read_surfaces(track, size, md5_hex, &result.surfaces) ||
        !theron_v1_scene_bat_init_read(track, size, md5_hex, &result.bat_init))
        return false;
    if (scene_media_jp(md5_hex)) {
        if (!theron_v1_scene_object_selector_read(track, size, md5_hex,
                                                  &result.object_selector) ||
            !theron_v1_scene_camera_read(track, size, md5_hex, &result.camera))
            return false;
        result.object_selector_ready = true;
    }
    memcpy(result.track02_md5, md5_hex, sizeof result.track02_md5);
    result.ready = 1;
    *out = result;
    return true;
}

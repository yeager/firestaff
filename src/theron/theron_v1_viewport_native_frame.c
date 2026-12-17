#include "theron_v1_viewport_native_frame.h"

#include <stdlib.h>

bool theron_vp_publish_native_frame(Theron_V1_Viewport *vp,
    const Theron_V1_VdcDevice *vdc, const TheronV1VcePalettePorts *vce,
    uint16_t scroll_x, uint16_t scroll_y, unsigned width, unsigned height)
{
    if (!vp || !vp->initialized || !vp->fb.data || vp->vram_trace_loaded ||
        !vdc || !vce || !width || width > 1024u || !height || height > 1024u)
        return false;
    size_t count = (size_t)width * height;
    uint16_t *source = malloc(count * sizeof(*source));
    uint8_t *indexed = malloc(count);
    TheronV1HostPalette palette;
    if (!source || !indexed ||
        !theron_v1_vdc_device_render_frame(vdc, scroll_x, scroll_y,
                                            width, height, source, width, count) ||
        !theron_v1_vce_compact_frame(vce, source, count, indexed, &palette)) {
        free(source);
        free(indexed);
        return false;
    }
    free(source);
    /* Commit only after the complete frame and palette have been validated. */
    free(vp->fb.data);
    vp->fb.data = indexed;
    vp->fb.w = (int)width;
    vp->fb.h = (int)height;
    vp->fb.stride = (int)width;
    vp->host_palette_source_count = (uint16_t)palette.count;
    for (size_t i = 0; i < THERON_V1_VCE_COLORS; ++i) {
        vp->palette.entries[i].bgr333 = vce->colors[i] & 0x1ffu;
        vp->palette.entries[i].rgba = tqr_bgr333_to_rgba(vce->colors[i]);
    }
    for (size_t i = 0; i < palette.count; ++i)
        vp->host_palette_source_indices[i] = palette.source_indices[i];
    /* Generic publication supersedes any previous cold-scene binding. */
    vp->native_cold_pose_bound = 0;
    vp->native_cold_world = NULL;
    vp->native_vdc_frame_ready = 1;
    return true;
}

void theron_vp_bind_native_cold_pose(Theron_V1_Viewport *vp,
    const Theron_V1_World *world)
{
    if (!vp || !vp->native_vdc_frame_ready || !world) return;
    vp->native_cold_world=world;
    vp->native_cold_dungeon=world->current_dungeon;
    vp->native_cold_level=world->current_level;
    vp->native_cold_x=world->party.leader_x;
    vp->native_cold_y=world->party.leader_y;
    vp->native_cold_direction=world->party.leader_dir;
    vp->native_cold_pose_bound=1;
}

bool theron_vp_native_cold_pose_current(const Theron_V1_Viewport *vp,
    const Theron_V1_World *world)
{
    if (!vp) return false;
    if (!vp->native_cold_pose_bound) return true;
    return vp->native_vdc_frame_ready && world && vp->native_cold_world==world &&
        vp->native_cold_dungeon==world->current_dungeon &&
        vp->native_cold_level==world->current_level &&
        vp->native_cold_x==world->party.leader_x &&
        vp->native_cold_y==world->party.leader_y &&
        vp->native_cold_direction==world->party.leader_dir;
}

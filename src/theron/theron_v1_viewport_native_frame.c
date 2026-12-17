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

/* Invert the exact HuC6260 expansion. Reject host colors that cannot have
 * come from that expansion instead of rounding them. */
static bool scanout_color(uint32_t rgba, uint16_t *color)
{
    unsigned r=(rgba>>16u)&255u, g=(rgba>>8u)&255u, b=rgba&255u;
    if ((rgba>>24u)!=255u || r>252u || g>252u || b>252u ||
        r%36u || g%36u || b%36u) return false;
    *color=(uint16_t)(((g/36u)<<6u)|((r/36u)<<3u)|(b/36u));
    return true;
}

bool theron_vp_publish_native_scanout(Theron_V1_Viewport *vp,
    const uint32_t *rgba, size_t stride, size_t capacity,
    unsigned width, unsigned height)
{
    uint16_t slots[THERON_V1_VCE_COLORS], colors[THERON_V1_HOST_PALETTE_COLORS];
    unsigned used=0;
    if (!vp || !vp->initialized || !vp->fb.data || vp->vram_trace_loaded ||
        !rgba || !width || width>1024u || !height || height>1024u ||
        stride<width || capacity<width || capacity>SIZE_MAX/sizeof(*rgba) ||
        (size_t)(height-1u)>(capacity-width)/stride) return false;
    size_t count=(size_t)width*height;
    uint8_t *indexed=malloc(count);
    if (!indexed) return false;
    for (unsigned i=0;i<THERON_V1_VCE_COLORS;++i) slots[i]=UINT16_MAX;
    for (unsigned y=0;y<height;++y) for (unsigned x=0;x<width;++x) {
        uint16_t color;
        if (!scanout_color(rgba[(size_t)y*stride+x],&color)) {
            free(indexed); return false;
        }
        if (slots[color]==UINT16_MAX) {
            if (used==THERON_V1_HOST_PALETTE_COLORS) { free(indexed); return false; }
            slots[color]=(uint16_t)used; colors[used++]=color;
        }
        indexed[(size_t)y*width+x]=(uint8_t)slots[color];
    }
    /* No viewport state changes until all pixels and the palette are valid. */
    free(vp->fb.data);
    vp->fb.data=indexed; vp->fb.w=(int)width; vp->fb.h=(int)height;
    vp->fb.stride=(int)width; vp->host_palette_source_count=(uint16_t)used;
    for (unsigned i=0;i<used;++i) {
        uint16_t color=colors[i];
        vp->host_palette_source_indices[i]=color;
        vp->palette.entries[color].bgr333=color;
        vp->palette.entries[color].rgba=tqr_bgr333_to_rgba(color);
    }
    vp->native_cold_pose_bound=0; vp->native_cold_world=NULL;
    vp->native_vdc_frame_ready=1;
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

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
    vp->native_projection.width=0;
    vp->native_cold_pose_bound = 0;
    vp->native_cold_world = NULL;
    vp->native_vdc_frame_ready = 1;
    vp->native_vdc_frame_current = 1;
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
    /* Native colors have keys 0..511. Colorburst removal can produce
     * intermediate gray levels, keyed by 512 + level. Preserve the exact
     * RGBA values in the host palette without rounding to GRB333. */
    uint16_t slots[THERON_V1_VCE_COLORS+256u], keys[THERON_V1_HOST_PALETTE_COLORS];
    uint16_t sources[THERON_V1_HOST_PALETTE_COLORS];
    bool reserved[THERON_V1_VCE_COLORS]={false}, gray_allowed[256]={false};
    unsigned used=0;
    if (!vp || !vp->initialized || !vp->fb.data || vp->vram_trace_loaded ||
        !rgba || !width || width>1024u || !height || height>1024u ||
        stride<width || capacity<width || capacity>SIZE_MAX/sizeof(*rgba) ||
        (size_t)(height-1u)>(capacity-width)/stride) return false;
    for (unsigned i=0;i<THERON_V1_VCE_COLORS;++i) {
        uint32_t gray=theron_v1_vce_color_rgba((uint16_t)i,0x80);
        gray_allowed[gray&255u]=true;
    }
    size_t count=(size_t)width*height;
    uint8_t *indexed=malloc(count);
    if (!indexed) return false;
    for (unsigned i=0;i<THERON_V1_VCE_COLORS+256u;++i) slots[i]=UINT16_MAX;
    for (unsigned y=0;y<height;++y) for (unsigned x=0;x<width;++x) {
        uint32_t value=rgba[(size_t)y*stride+x];
        uint16_t color;
        unsigned key;
        if (scanout_color(value,&color)) {
            key=color;
            reserved[color]=true;
        } else {
            unsigned r=(value>>16u)&255u, g=(value>>8u)&255u, b=value&255u;
            if ((value>>24u)!=255u || r!=g || g!=b || !gray_allowed[r]) {
                free(indexed); return false;
            }
            key=THERON_V1_VCE_COLORS+r;
        }
        if (slots[key]==UINT16_MAX) {
            if (used==THERON_V1_HOST_PALETTE_COLORS) { free(indexed); return false; }
            slots[key]=(uint16_t)used; keys[used++]=(uint16_t)key;
        }
        indexed[(size_t)y*width+x]=(uint8_t)slots[key];
    }
    unsigned free_source=0;
    for (unsigned i=0;i<used;++i) {
        if (keys[i]<THERON_V1_VCE_COLORS) sources[i]=keys[i];
        else {
            while (free_source<THERON_V1_VCE_COLORS && reserved[free_source])
                ++free_source;
            if (free_source==THERON_V1_VCE_COLORS) { free(indexed); return false; }
            sources[i]=(uint16_t)free_source++;
        }
    }
    /* No viewport state changes until all pixels and the palette are valid. */
    free(vp->fb.data);
    vp->fb.data=indexed; vp->fb.w=(int)width; vp->fb.h=(int)height;
    vp->fb.stride=(int)width; vp->host_palette_source_count=(uint16_t)used;
    for (unsigned i=0;i<used;++i) {
        uint16_t color=sources[i];
        vp->host_palette_source_indices[i]=color;
        if (keys[i]<THERON_V1_VCE_COLORS) {
            vp->palette.entries[color].bgr333=color;
            vp->palette.entries[color].rgba=tqr_bgr333_to_rgba(color);
        } else {
            unsigned level=keys[i]-THERON_V1_VCE_COLORS;
            vp->palette.entries[color].bgr333=UINT16_MAX;
            vp->palette.entries[color].rgba=0xff000000u|(level<<16u)|(level<<8u)|level;
        }
    }
    vp->native_projection.width=0;
    vp->native_cold_pose_bound=0; vp->native_cold_world=NULL;
    vp->native_vdc_frame_ready=1;
    vp->native_vdc_frame_current=1;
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

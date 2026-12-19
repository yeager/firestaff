#include "nexus_v1_vdp1_raster_state.h"

#include <string.h>

static uint16_t raster_le16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint16_t raster_be16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static int raster_signed13(uint16_t word)
{
    int value = word & 0x1fff;
    return value & 0x1000 ? value - 0x2000 : value;
}

static int raster_same_geometry(const Nexus_V1_SceneVdp1RasterState *a,
    const Nexus_V1_SceneVdp1RasterState *b)
{
    return a->local_x == b->local_x && a->local_y == b->local_y &&
        a->sys_clip_h == b->sys_clip_h && a->sys_clip_v == b->sys_clip_v &&
        a->user_clip_verified == b->user_clip_verified &&
        (!a->user_clip_verified || (a->user_clip_x0 == b->user_clip_x0 &&
        a->user_clip_y0 == b->user_clip_y0 && a->user_clip_x1 == b->user_clip_x1 &&
        a->user_clip_y1 == b->user_clip_y1));
}

int nexus_v1_vdp1_raster_state_from_commands(
    const uint8_t *commands, const uint32_t *offsets, size_t count,
    int verified, const Nexus_V1_Vdp1CommandClipState *initial_clip,
    const uint8_t *vdp1, size_t vdp1_size, const uint8_t *vdp2, size_t vdp2_size,
    size_t first, size_t draws, Nexus_V1_SceneVdp1RasterState *output)
{
    Nexus_V1_Vdp1CommandClipState clip;
    Nexus_V1_SceneVdp1RasterState result = {0};
    uint32_t return_address = 0;
    int has_return = 0, have_origin = 0, x = 0, y = 0;
    size_t i;
    if (!verified || !commands || !offsets || !initial_clip || !vdp1 || !vdp2 ||
        !output || vdp1_size < 4 || vdp2_size < 2 || !count ||
        count > NEXUS_V1_VDP1_SEQUENCE_MAX_COMMANDS || !draws ||
        first >= count || draws > count - first ||
        (raster_be16(vdp1) & 7u) != 0 || (raster_be16(vdp1 + 2) & 8u) ||
        (raster_be16(vdp2) & 0x80f7u) != 0x8000u) return 0;
    clip = *initial_clip;
    for (i = 0; i < first + draws; ++i) {
        const uint8_t *p = commands + i * 32u;
        uint16_t control = raster_le16(p);
        unsigned type = control & 15u, jump = (control >> 12) & 3u;
        uint32_t next;
        if (offsets[i] >= 0x80000u || (offsets[i] & 31u) || (control & 0x8000u))
            return 0;
        if (!(control & 0x4000u)) {
            if (type == 8u) {
                clip.user_x0 = raster_le16(p + 12) & 0x1fffu;
                clip.user_y0 = raster_le16(p + 14) & 0x1fffu;
                clip.user_x1 = raster_le16(p + 20) & 0x1fffu;
                clip.user_y1 = raster_le16(p + 22) & 0x1fffu;
                clip.user_verified = 1;
            } else if (type == 9u) {
                clip.system_x = raster_le16(p + 20) & 0x1fffu;
                clip.system_y = raster_le16(p + 22) & 0x1fffu;
                clip.system_verified = 1;
            } else if (type == 10u) {
                x = raster_signed13(raster_le16(p + 12));
                y = raster_signed13(raster_le16(p + 14));
                have_origin = 1;
            }
        }
        if (i >= first) {
            Nexus_V1_SceneVdp1RasterState current = {0};
            if ((control & 0x4000u) || type > 7u || !have_origin ||
                !clip.system_verified || clip.system_x > 511u || clip.system_y > 511u)
                return 0;
            current.state_verified = current.single_density = current.even_odd_verified = 1;
            current.even_odd_coord_select = (raster_be16(vdp1 + 2) >> 4) & 1u;
            current.local_x = x; current.local_y = y;
            current.sys_clip_h = clip.system_x; current.sys_clip_v = clip.system_y;
            current.user_clip_verified = clip.user_verified != 0;
            current.user_clip_x0 = clip.user_x0; current.user_clip_y0 = clip.user_y0;
            current.user_clip_x1 = clip.user_x1; current.user_clip_y1 = clip.user_y1;
            current.command_index = (uint16_t)first;
            if (i == first) result = current;
            else if (!raster_same_geometry(&result, &current)) return 0;
        }
        if (jump == 0u) next = (offsets[i] + 32u) & 0x7ffffu;
        else if (jump == 1u || jump == 2u) {
            if (jump == 2u && !has_return) {
                return_address = (offsets[i] + 32u) & 0x7ffffu;
                has_return = 1;
            }
            next = ((uint32_t)raster_le16(p + 2) << 3) & 0x7ffe0u;
        } else {
            next = has_return ? return_address : (offsets[i] + 32u) & 0x7ffffu;
            has_return = 0;
        }
        if (i + 1 < first + draws && offsets[i + 1] != next) return 0;
    }
    *output = result;
    return 1;
}

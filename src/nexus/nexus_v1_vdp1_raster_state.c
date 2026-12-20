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

int nexus_v1_vdp1_raster_apply_control(const uint8_t *packet, size_t size,
    Nexus_V1_SceneVdp1RasterState *state)
{
    uint16_t control;
    Nexus_V1_SceneVdp1RasterState next;
    if (!packet || size < 32u || !state) return 0;
    control = raster_be16(packet);
    if (control & 0xc000u) return 0;
    next = *state;
    switch (control & 15u) {
    case NEXUS_V1_VDP1_USER_CLIP:
        next.user_clip_x0 = raster_be16(packet + 12) & 0x1fffu;
        next.user_clip_y0 = raster_be16(packet + 14) & 0x1fffu;
        next.user_clip_x1 = raster_be16(packet + 20) & 0x1fffu;
        next.user_clip_y1 = raster_be16(packet + 22) & 0x1fffu;
        next.user_clip_verified = 1;
        break;
    case NEXUS_V1_VDP1_SYSTEM_CLIP:
        next.sys_clip_h = raster_be16(packet + 20) & 0x1fffu;
        next.sys_clip_v = raster_be16(packet + 22) & 0x1fffu;
        break;
    case NEXUS_V1_VDP1_LOCAL_COORDINATE:
        next.local_x = raster_signed13(raster_be16(packet + 12));
        next.local_y = raster_signed13(raster_be16(packet + 14));
        break;
    default: return 0;
    }
    *state = next;
    return 1;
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
    Nexus_V1_SceneVdp1RasterState controls = {0};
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
    controls.local_x = controls.local_y = 0;
    controls.sys_clip_h = clip.system_x; controls.sys_clip_v = clip.system_y;
    controls.user_clip_verified = clip.user_verified;
    controls.user_clip_x0 = clip.user_x0; controls.user_clip_y0 = clip.user_y0;
    controls.user_clip_x1 = clip.user_x1; controls.user_clip_y1 = clip.user_y1;
    for (i = 0; i < first + draws; ++i) {
        const uint8_t *p = commands + i * 32u;
        uint16_t control = raster_le16(p);
        unsigned type = control & 15u, jump = (control >> 12) & 3u;
        uint32_t next;
        if (offsets[i] >= 0x80000u || (offsets[i] & 31u) || (control & 0x8000u))
            return 0;
        if (!(control & 0x4000u) && type >= 8u && type <= 10u) {
            uint8_t bus[32];
            size_t word;
            for (word = 0; word < sizeof(bus); word += 2) {
                bus[word] = p[word + 1]; bus[word + 1] = p[word];
            }
            if (!nexus_v1_vdp1_raster_apply_control(bus, sizeof(bus), &controls)) return 0;
            if (type == 8u) {
                clip.user_x0 = (uint16_t)controls.user_clip_x0;
                clip.user_y0 = (uint16_t)controls.user_clip_y0;
                clip.user_x1 = (uint16_t)controls.user_clip_x1;
                clip.user_y1 = (uint16_t)controls.user_clip_y1;
                clip.user_verified = 1;
            } else if (type == 9u) {
                clip.system_x = (uint16_t)controls.sys_clip_h;
                clip.system_y = (uint16_t)controls.sys_clip_v;
                clip.system_verified = 1;
            } else {
                x = controls.local_x; y = controls.local_y;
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

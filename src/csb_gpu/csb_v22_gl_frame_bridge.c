#include "csb_v22_gl_frame_bridge.h"
#include "csb_v22_viewport_composite.h"

#include <stdlib.h>
#include <string.h>

void csb_v22_gl_frame_bridge_close(CSB_V22_GLFrameBridge *bridge)
{
    if (!bridge) return;
    csb_v22_gl_session_close(&bridge->session);
    free(bridge->viewport_rgba);
    memset(bridge, 0, sizeof(*bridge));
}

int csb_v22_gl_frame_bridge_open(
    CSB_V22_GLFrameBridge *bridge, int scale,
    const CSB_V1_BootProfile *profile,
    const uint8_t active_palette_rgb6[16][3])
{
    int width, height;
    if (!bridge || bridge->session.state || bridge->viewport_rgba ||
        scale < 1 || scale > 4 || !profile || !active_palette_rgb6)
        return 0;
    width = 224 * scale;
    height = 136 * scale;
    bridge->viewport_size = (size_t)width * height * 4u;
    bridge->viewport_rgba = (uint8_t *)malloc(bridge->viewport_size);
    if (!bridge->viewport_rgba ||
        !csb_v22_gl_session_open(&bridge->session, width, height,
                                 profile, active_palette_rgb6)) {
        csb_v22_gl_frame_bridge_close(bridge);
        return 0;
    }
    bridge->scale = scale;
    return 1;
}

int csb_v22_gl_frame_bridge_draw(
    CSB_V22_GLFrameBridge *bridge,
    const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime,
    const uint8_t active_palette_rgb6[16][3],
    const float view_projection[16],
    uint8_t *frame_rgba, size_t frame_size, int frame_stride,
    int *out_quads)
{
    int width, height, quads;
    if (!bridge || !bridge->session.state || !bridge->viewport_rgba ||
        !profile || !runtime || !active_palette_rgb6 || !view_projection ||
        !frame_rgba || bridge->scale < 1 || bridge->scale > 4)
        return 0;
    width = 224 * bridge->scale;
    height = 136 * bridge->scale;
    if (!csb_v22_gl_session_draw(
            &bridge->session, profile, runtime, active_palette_rgb6,
            view_projection, bridge->viewport_rgba, bridge->viewport_size,
            width * 4, &quads) ||
        !csb_v22_viewport_composite_rgba(
            profile, bridge->viewport_rgba, bridge->viewport_size,
            width, height, width * 4, frame_rgba, frame_size,
            320 * bridge->scale, 200 * bridge->scale, frame_stride))
        return 0;
    if (out_quads) *out_quads = quads;
    return 1;
}

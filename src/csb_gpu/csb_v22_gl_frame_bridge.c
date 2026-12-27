#include "csb_v22_gl_frame_bridge.h"
#include "csb_v22_viewport_composite.h"

#include <stdlib.h>
#include <string.h>

/* Check the final row without overflowing size_t on 32-bit hosts. */
static int buffer_has_rows(size_t size, int stride, int rows, size_t row_bytes)
{
    return rows > 0 && stride > 0 && (size_t)stride >= row_bytes &&
        size >= row_bytes &&
        (rows == 1 || (size - row_bytes) / (size_t)(rows - 1) >= (size_t)stride);
}

int csb_v22_gl_frame_bridge_projection(int width, int height,
                                       float out_projection[16])
{
    const float near_plane = 0.05f, far_plane = 10.0f;
    if (!out_projection || width < 1 || height < 1) return 0;
    /* V2.2 uses a 90 degree vertical field of view. The mesh is already
     * rotated into party space by the source view-square mapping. */
    memset(out_projection, 0, 16u * sizeof(*out_projection));
    out_projection[0] = (float)height / (float)width;
    out_projection[5] = 1.0f;
    out_projection[10] = (far_plane + near_plane) / (near_plane - far_plane);
    out_projection[11] = -1.0f;
    out_projection[13] = -0.5f;
    out_projection[14] = 2.0f * far_plane * near_plane /
                         (near_plane - far_plane);
    return 1;
}

void csb_v22_gl_frame_bridge_close(CSB_V22_GLFrameBridge *bridge)
{
    if (!bridge) return;
    csb_v22_gl_session_close(&bridge->session);
    free(bridge->viewport_rgba);
    free(bridge->page_rgba);
    free(bridge->source_indices);
    memset(bridge, 0, sizeof(*bridge));
}

int csb_v22_gl_frame_bridge_open(
    CSB_V22_GLFrameBridge *bridge, int scale,
    const CSB_V1_BootProfile *profile,
    const uint8_t active_palette_rgb6[16][3])
{
    int width, height;
    if (!bridge || bridge->session.state || bridge->viewport_rgba ||
        bridge->page_rgba || bridge->source_indices ||
        scale < 1 || scale > CSB_V22_MAX_PAGE_SCALE || !profile || !active_palette_rgb6 ||
        (profile->variant_id != CSB_V1_VARIANT_FMTOWNS_EN &&
         profile->variant_id != CSB_V1_VARIANT_FMTOWNS_JA))
        return 0;
    width = 224 * scale;
    height = 136 * scale;
    bridge->viewport_size = (size_t)width * height * 4u;
    bridge->viewport_rgba = (uint8_t *)malloc(bridge->viewport_size);
    bridge->page_rgba = (uint8_t *)malloc((size_t)320 * 200 * scale * scale * 4u);
    bridge->source_indices = (uint8_t *)malloc(320u * 200u);
    if (!bridge->viewport_rgba || !bridge->page_rgba || !bridge->source_indices ||
        !csb_v22_gl_session_open(&bridge->session, width, height,
                                 profile, active_palette_rgb6)) {
        csb_v22_gl_frame_bridge_close(bridge);
        return 0;
    }
    bridge->scale = scale;
    return 1;
}

int csb_v22_gl_frame_bridge_draw_indexed(
    CSB_V22_GLFrameBridge *bridge, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime, const uint8_t page_palette_rgb6[256][3],
    const uint8_t viewport_palette_rgb6[16][3], const uint8_t *source_page,
    size_t source_size, int source_stride, uint8_t *output_rgba,
    size_t output_size, int output_stride, int *out_quads)
{
    int palette_changed, origin_x, origin_y;
    float projection[16];
    int scale, width, height, quads;
    if (!bridge || !bridge->page_rgba || !bridge->source_indices ||
        !page_palette_rgb6 ||
        !viewport_palette_rgb6 || !source_page || !output_rgba ||
        !buffer_has_rows(source_size, source_stride, 200, 320u) ||
        bridge->scale < 1 || bridge->scale > CSB_V22_MAX_PAGE_SCALE) return 0;
    scale = bridge->scale;
    width = 320 * scale;
    height = 200 * scale;
    if (!profile || !runtime ||
        (profile->variant_id != CSB_V1_VARIANT_FMTOWNS_EN &&
         profile->variant_id != CSB_V1_VARIANT_FMTOWNS_JA) ||
        !buffer_has_rows(output_size, output_stride, height,
                         (size_t)width * 4u)) return 0;
    csb_v1_boot_viewport_origin_pc34(profile, &origin_x, &origin_y);
    if (origin_x < 0 || origin_y < 0 ||
        origin_x + 224 > 320 || origin_y + 136 > 200) return 0;
    palette_changed = !bridge->page_cache_valid ||
        bridge->page_origin_x != origin_x || bridge->page_origin_y != origin_y ||
        memcmp(bridge->page_palette_rgb6, page_palette_rgb6,
               sizeof(bridge->page_palette_rgb6)) != 0;
    if (palette_changed) {
        /* Validate the complete DAC before publishing a new cache. */
        for (int color = 0; color < 256; ++color)
            for (int channel = 0; channel < 3; ++channel)
                if (page_palette_rgb6[color][channel] > 63u) return 0;
        for (int color = 0; color < 256; ++color) {
            for (int channel = 0; channel < 3; ++channel) {
                uint8_t value = page_palette_rgb6[color][channel];
                bridge->page_colors_rgba[color][channel] =
                    (uint8_t)((value << 2) | (value >> 4));
            }
            bridge->page_colors_rgba[color][3] = 255u;
        }
        memcpy(bridge->page_palette_rgb6, page_palette_rgb6,
               sizeof(bridge->page_palette_rgb6));
    }
    for (int y = 0; y < 200; ++y) {
        uint8_t *row = bridge->page_rgba + (size_t)y * scale * width * 4u;
        const uint8_t *source = source_page + (size_t)y * source_stride;
        uint8_t *cached = bridge->source_indices + (size_t)y * 320u;
        /* The 3D composite replaces the entire aperture. Only expand and
         * compare the source-owned HUD spans, even while the source
         * viewport changes during movement. */
        int in_aperture = y >= origin_y && y < origin_y + 136;
        int starts[2] = {0, in_aperture ? origin_x + 224 : 320};
        int ends[2] = {in_aperture ? origin_x : 320, 320};
        for (int span = 0; span < 2; ++span) {
            int start = starts[span], end = ends[span];
            size_t length = (size_t)(end - start);
            if (!length || (!palette_changed &&
                memcmp(source + start, cached + start, length) == 0)) continue;
            for (int x = start; x < end; ++x)
                for (int dx = 0; dx < scale; ++dx)
                    memcpy(row + (size_t)(x * scale + dx) * 4u,
                           bridge->page_colors_rgba[source[x]], 4u);
            for (int dy = 1; dy < scale; ++dy)
                memcpy(row + (size_t)dy * width * 4u + (size_t)start * scale * 4u,
                       row + (size_t)start * scale * 4u, length * scale * 4u);
            memcpy(cached + start, source + start, length);
        }
    }
    bridge->page_origin_x = origin_x;
    bridge->page_origin_y = origin_y;
    bridge->page_cache_valid = 1;
    /* The camera fills the dungeon aperture, excluding the source HUD. */
    if (!csb_v22_gl_frame_bridge_projection(224 * scale, 136 * scale,
                                             projection) ||
        !csb_v22_gl_frame_bridge_draw(bridge, profile, runtime,
            viewport_palette_rgb6, projection, bridge->page_rgba,
            (size_t)width * height * 4u, width * 4, &quads)) return 0;
    if (output_rgba != bridge->page_rgba || output_stride != width * 4) {
        for (int y = 0; y < height; ++y)
            memcpy(output_rgba + (size_t)y * output_stride,
                   bridge->page_rgba + (size_t)y * width * 4u, (size_t)width * 4u);
    }
    if (out_quads) *out_quads = quads;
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
    int width, height, frame_width, frame_height, origin_x, origin_y, quads;
    if (!bridge || !bridge->session.state || !bridge->viewport_rgba ||
        !profile || !runtime || !active_palette_rgb6 || !view_projection ||
        !frame_rgba || bridge->scale < 1 || bridge->scale > CSB_V22_MAX_PAGE_SCALE)
        return 0;
    width = 224 * bridge->scale;
    height = 136 * bridge->scale;
    frame_width = 320 * bridge->scale;
    frame_height = 200 * bridge->scale;
    /* ReDMCSB COORD.C F0635 C696 C007 is 224x136; F31E/F31J
     * place it on the scaled 320x200 source page. Reject an invalid
     * destination before drawing, so no temporal GPU frame is consumed. */
    if ((profile->variant_id != CSB_V1_VARIANT_FMTOWNS_EN &&
         profile->variant_id != CSB_V1_VARIANT_FMTOWNS_JA) ||
        !buffer_has_rows(frame_size, frame_stride, frame_height,
                         (size_t)frame_width * 4u))
        return 0;
    csb_v1_boot_viewport_origin_pc34(profile, &origin_x, &origin_y);
    if (origin_x < 0 || origin_y < 0 ||
        origin_x + 224 > 320 || origin_y + 136 > 200)
        return 0;
    if (!csb_v22_gl_session_draw_transient(
            &bridge->session, profile, runtime, active_palette_rgb6,
            view_projection, bridge->viewport_rgba, bridge->viewport_size,
            width * 4, &quads) ||
        !csb_v22_viewport_composite_rgba(
            profile, bridge->viewport_rgba, bridge->viewport_size,
            width, height, width * 4, frame_rgba, frame_size,
            frame_width, frame_height, frame_stride))
        return 0;
    if (out_quads) *out_quads = quads;
    return 1;
}

int csb_v22_gl_frame_bridge_set_temporal_aa(
    CSB_V22_GLFrameBridge *bridge, int enabled)
{
    return bridge && csb_v22_gl_session_set_temporal_aa(
        &bridge->session, enabled);
}

int csb_v22_gl_frame_bridge_reset_temporal_aa(
    CSB_V22_GLFrameBridge *bridge)
{
    return bridge && csb_v22_gl_session_reset_temporal_aa(
        &bridge->session);
}

int csb_v22_gl_frame_bridge_set_motion_blur(
    CSB_V22_GLFrameBridge *bridge, float strength)
{
    return bridge && csb_v22_gl_session_set_motion_blur(
        &bridge->session, strength);
}

void csb_v22_gl_presenter_close(CSB_V22_GLPresenter *presenter)
{
    if (!presenter) return;
    csb_v22_gl_frame_bridge_close(&presenter->bridge);
    memset(presenter, 0, sizeof(*presenter));
}

int csb_v22_gl_presenter_draw_with_endgame_flag(
    CSB_V22_GLPresenter *presenter, int modern_enabled, int scale,
    int discontinuity, int suppress_fluxcages, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime,
    const uint8_t page_palette_rgb6[256][3],
    const uint8_t viewport_palette_rgb6[16][3], const uint8_t *source_page,
    size_t source_size, int source_stride, uint8_t *output_rgba,
    size_t output_size, int output_stride, int *out_quads)
{
    if (!presenter) return 0;
    /* The F31 source page remains the caller's fallback for Original mode,
     * unsupported editions and rejected source scenes. */
    if (!modern_enabled || !profile || !runtime || scale < 1 || scale > CSB_V22_MAX_PAGE_SCALE ||
        runtime->variant_id != profile->variant_id ||
        (profile->variant_id != CSB_V1_VARIANT_FMTOWNS_EN &&
         profile->variant_id != CSB_V1_VARIANT_FMTOWNS_JA)) {
        csb_v22_gl_presenter_close(presenter);
        return 0;
    }
    if (presenter->bridge.session.state &&
        (presenter->profile != profile || presenter->runtime != runtime ||
         presenter->variant != profile->variant_id ||
         presenter->graphics != profile->fmtowns_graphics_bytes ||
         presenter->executable != profile->fmtowns_executable_bytes ||
         presenter->bridge.scale != scale))
        csb_v22_gl_presenter_close(presenter);
    if (!presenter->bridge.session.state) {
        if (!csb_v22_gl_frame_bridge_open(&presenter->bridge, scale, profile,
                                          viewport_palette_rgb6)) return 0;
        /* Modern uses temporal antialiasing and a restrained velocity
         * blur. Original mode never enters this presenter. */
        if (!csb_v22_gl_frame_bridge_set_temporal_aa(&presenter->bridge, 1) ||
            !csb_v22_gl_frame_bridge_set_motion_blur(&presenter->bridge, 0.15f)) {
            csb_v22_gl_presenter_close(presenter);
            return 0;
        }
        presenter->profile = profile;
        presenter->runtime = runtime;
        presenter->variant = profile->variant_id;
        presenter->graphics = profile->fmtowns_graphics_bytes;
        presenter->executable = profile->fmtowns_executable_bytes;
    }
    if (discontinuity &&
        !csb_v22_gl_frame_bridge_reset_temporal_aa(&presenter->bridge)) {
        csb_v22_gl_presenter_close(presenter);
        return 0;
    }
    if (!csb_v22_gl_session_set_fluxcages_suppressed(
            &presenter->bridge.session, suppress_fluxcages)) {
        csb_v22_gl_presenter_close(presenter);
        return 0;
    }
    /* A null destination with zero bounds requests the owned page.
     * This avoids a full-page copy at high output resolutions. */
    if (!output_rgba && output_size == 0 && output_stride == 0) {
        output_rgba = presenter->bridge.page_rgba;
        output_stride = 320 * scale * 4;
        output_size = (size_t)output_stride * 200 * scale;
    }
    if (!csb_v22_gl_frame_bridge_draw_indexed(
            &presenter->bridge, profile, runtime, page_palette_rgb6,
            viewport_palette_rgb6, source_page, source_size, source_stride,
            output_rgba, output_size, output_stride, out_quads)) {
        /* Do not reuse temporal samples across a rejected source frame. */
        if (!csb_v22_gl_frame_bridge_reset_temporal_aa(&presenter->bridge))
            csb_v22_gl_presenter_close(presenter);
        return 0;
    }
    return 1;
}

int csb_v22_gl_presenter_draw(
    CSB_V22_GLPresenter *presenter, int modern_enabled, int scale,
    int discontinuity, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime,
    const uint8_t page_palette_rgb6[256][3],
    const uint8_t viewport_palette_rgb6[16][3], const uint8_t *source_page,
    size_t source_size, int source_stride, uint8_t *output_rgba,
    size_t output_size, int output_stride, int *out_quads)
{
    return csb_v22_gl_presenter_draw_with_endgame_flag(
        presenter, modern_enabled, scale, discontinuity, 0, profile, runtime,
        page_palette_rgb6, viewport_palette_rgb6, source_page, source_size,
        source_stride, output_rgba, output_size, output_stride, out_quads);
}

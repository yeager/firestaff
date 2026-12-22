/* CSB-only read-only adapter for the source scene and the isolated GL view. */
#include "csb_v22_gl_viewport.h"

#include "csb_v22_draw_packet.h"
#include "csb_v22_gl_renderer.h"
#include "csb_v22_live_material_f31.h"
#include "csb_v22_live_scene_pc34.h"
#include "csb_v22_source_environment.h"
#include "csb_v22_scene_things_pc34.h"
#include "csb_v22_mummy_aspect_pc34.h"
#include "csb_v22_fmtowns_mummy_material.h"
#include "csb_v22_mummy_mesh.h"

#include <stdlib.h>
#include <string.h>

typedef struct CSB_V22_GLViewportState {
    CSB_V22_GLRenderer renderer;
    CSB_V22_LiveMaterialF31 *material;
    uint8_t palette_rgb6[16][3];
    CSB_V22_MummyMesh *mummy_mesh;
    CSB_V22_ActorPacket *actor_packets;
    uint8_t (*actor_rgba)[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    int healthy;
} CSB_V22_GLViewportState;

void csb_v22_gl_viewport_close(CSB_V22_GLViewport *viewport)
{
    CSB_V22_GLViewportState *state;
    if (!viewport || !(state = (CSB_V22_GLViewportState *)viewport->state))
        return;
    csb_v22_gl_renderer_destroy(&state->renderer);
    csb_v22_live_material_free_f31(state->material);
    free(state->mummy_mesh);
    free(state->actor_packets);
    free(state->actor_rgba);
    free(state);
    viewport->state = NULL;
}

int csb_v22_gl_viewport_open(
    CSB_V22_GLViewport *viewport, int width, int height,
    const CSB_V1_BootProfile *profile,
    const uint8_t active_palette_rgb6[16][3])
{
    CSB_V22_GLViewportState *state;
    float environment[CSB_V22_ENV_FLOATS];
    if (!viewport || viewport->state || !profile || !active_palette_rgb6)
        return 0;
    state = (CSB_V22_GLViewportState *)calloc(1, sizeof(*state));
    if (!state) return 0;
    viewport->state = state;
    state->mummy_mesh = (CSB_V22_MummyMesh *)malloc(
        sizeof(*state->mummy_mesh));
    state->actor_packets = (CSB_V22_ActorPacket *)calloc(
        CSB_V22_GL_MAX_ACTORS, sizeof(*state->actor_packets));
    state->actor_rgba = (uint8_t (*)[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES])calloc(
        CSB_V22_GL_MAX_ACTORS, CSB_V22_F31_MUMMY_MAX_RGBA_BYTES);
    if (!state->mummy_mesh || !state->actor_packets || !state->actor_rgba ||
        !csb_v22_live_material_build_f31(profile, active_palette_rgb6,
                                          &state->material) ||
        !csb_v22_source_environment_build(
            state->material->albedo_rgba,
            sizeof(state->material->albedo_rgba), state->material->rects,
            environment, CSB_V22_ENV_FLOATS) ||
        !csb_v22_gl_renderer_create(
            &state->renderer, width, height,
            state->material->albedo_rgba,
            sizeof(state->material->albedo_rgba),
            state->material->detail_rgba,
            sizeof(state->material->detail_rgba),
            environment, CSB_V22_ENV_FLOATS)) {
        csb_v22_gl_viewport_close(viewport);
        return 0;
    }
    memcpy(state->palette_rgb6, active_palette_rgb6,
           sizeof(state->palette_rgb6));
    state->healthy = 1;
    return 1;
}

static int prepare_mummy_actors(
    CSB_V22_GLViewportState *state, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime,
    const uint8_t active_palette_rgb6[16][3],
    const CSB_V22_SceneThings *things,
    CSB_V22_GLActorDraw draws[CSB_V22_GL_MAX_ACTORS])
{
    CSB_V22_SceneThings resolved;
    uint8_t palette[256][3] = {{0}};
    const uint8_t *graphics;
    size_t graphics_size;
    int item, count = 0;
    if (!state || !profile || !runtime || !things || !draws ||
        !csb_v22_scene_things_resolve_active_groups_pc34(
            runtime, things, &resolved)) return -1;
    graphics = profile->fmtowns_graphics_bytes
        ? profile->fmtowns_graphics_bytes : profile->media_graphics_bytes;
    graphics_size = profile->fmtowns_graphics_bytes
        ? profile->fmtowns_graphics_size : profile->media_graphics_size;
    if (!graphics) return -1;
    memcpy(palette, active_palette_rgb6, sizeof(palette[0]) * 16u);
    for (item = 0; item < resolved.count; ++item) {
        const CSB_V22_SceneThing *group = &resolved.items[item];
        int member;
        /* F0115 draws many Thing classes. Until each class has source
         * geometry, refuse the complete frame instead of omitting it. */
        if (group->type != 4 || group->creature_type != 10 ||
            !group->active_group_resolved) return -1;
        for (member = 0; member < group->creature_count; ++member) {
            CSB_V22_F31_MummyAspect aspect;
            int mirror, width, height, x, y;
            float actor_x, actor_z;
            uint8_t *rgba;
            if (count >= CSB_V22_GL_MAX_ACTORS) return -1;
            rgba = state->actor_rgba[count];
            /* ReDMCSB DUNVIEW.C F0115:5220-5242 reads live C04 cells,
             * directions and aspect; 5319-5394 chooses the source image. */
            if (!csb_v22_mummy_aspect_for_group_pc34(
                    group, runtime->party_dir, member, &aspect, &mirror) ||
                !csb_v22_fmtowns_mummy_aspect_build(
                    graphics, graphics_size, palette, aspect, rgba,
                    CSB_V22_F31_MUMMY_MAX_RGBA_BYTES, &width, &height))
                return -1;
            if (mirror)
                for (y = 0; y < height; ++y)
                    for (x = 0; x < width / 2; ++x) {
                        int component;
                        for (component = 0; component < 4; ++component) {
                            size_t left = ((size_t)y * width + x) * 4u +
                                          component;
                            size_t right = ((size_t)y * width +
                                            width - 1 - x) * 4u + component;
                            uint8_t hold = rgba[left];
                            rgba[left] = rgba[right];
                            rgba[right] = hold;
                        }
                    }
            if (!csb_v22_mummy_mesh_build(
                    rgba, (size_t)width * height * 4u, width, height,
                    state->mummy_mesh) ||
                !csb_v22_scene_creature_position_pc34(
                    group, runtime->party_dir, member, &actor_x, &actor_z) ||
                !csb_v22_actor_packet_from_mummy(
                    state->mummy_mesh, actor_x, actor_z,
                    &state->actor_packets[count])) return -1;
            draws[count].packet = &state->actor_packets[count];
            draws[count].rgba = rgba;
            draws[count].rgba_size = (size_t)width * height * 4u;
            draws[count].width = width;
            draws[count].height = height;
            ++count;
        }
    }
    return count;
}

int csb_v22_gl_viewport_draw(
    CSB_V22_GLViewport *viewport,
    const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime,
    const uint8_t active_palette_rgb6[16][3],
    const float view_projection[16],
    uint8_t *output_rgba, size_t output_size, int output_stride,
    int *out_quads)
{
    CSB_V22_GLViewportState *state;
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_SceneMesh mesh;
    CSB_V22_DrawPacket packet;
    CSB_V22_SceneThings things;
    CSB_V22_GLActorDraw actor_draws[CSB_V22_GL_MAX_ACTORS];
    CSB_V22_LiveMaterialF31 *next = NULL;
    const CSB_V22_LiveMaterialF31 *material;
    float environment[CSB_V22_ENV_FLOATS];
    int palette_changed;
    int actor_count;
    if (!viewport || !(state = (CSB_V22_GLViewportState *)viewport->state) ||
        !state->healthy || !profile || !runtime || !active_palette_rgb6 ||
        !view_projection || !output_rgba || !out_quads ||
        !csb_v22_live_scene_build_pc34(runtime, &snapshot, &mesh) ||
        !csb_v22_scene_things_collect_pc34(runtime->dungeon_handle,
                                            &snapshot, &things)) return 0;
    actor_count = things.count ? prepare_mummy_actors(
        state, profile, runtime, active_palette_rgb6, &things,
        actor_draws) : 0;
    if (actor_count < 0) return 0;
    /* ReDMCSB DUNVIEW.C F0093:1996-2020 changes active color registers;
     * F0128:2750-2814 draws the current source square view. Do not retain
     * a previous packet across either palette or party-pose changes. */
    palette_changed = memcmp(state->palette_rgb6, active_palette_rgb6,
                             sizeof(state->palette_rgb6)) != 0;
    if (palette_changed &&
        !csb_v22_live_material_build_f31(profile, active_palette_rgb6,
                                          &next)) return 0;
    material = next ? next : state->material;
    if (!csb_v22_draw_packet_build(&mesh, material->rects, &packet)) {
        csb_v22_live_material_free_f31(next);
        return 0;
    }
    if (next) {
        if (!csb_v22_source_environment_build(
                next->albedo_rgba, sizeof(next->albedo_rgba), next->rects,
                environment, CSB_V22_ENV_FLOATS) ||
            !csb_v22_gl_renderer_update_materials(
                &state->renderer, next->albedo_rgba,
                sizeof(next->albedo_rgba), next->detail_rgba,
                sizeof(next->detail_rgba), environment,
                CSB_V22_ENV_FLOATS)) {
            csb_v22_live_material_free_f31(next);
            state->healthy = 0;
            return 0;
        }
        csb_v22_live_material_free_f31(state->material);
        state->material = next;
        memcpy(state->palette_rgb6, active_palette_rgb6,
               sizeof(state->palette_rgb6));
    }
    if (!(actor_count ? csb_v22_gl_renderer_draw_with_actors(
              &state->renderer, &packet, actor_draws, actor_count,
              view_projection, output_rgba, output_size, output_stride)
          : csb_v22_gl_renderer_draw(
              &state->renderer, &packet, view_projection, output_rgba,
              output_size, output_stride))) {
        state->healthy = 0;
        return 0;
    }
    *out_quads = mesh.quad_count;
    return 1;
}

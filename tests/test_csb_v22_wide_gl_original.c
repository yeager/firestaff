/* Compare the two submission APIs on an identical original-media scene,
 * then submit independently extracted wide geometry. No gameplay is enabled. */
#include "csb_v22_gl_renderer.h"
#include "csb_v22_gl_frame_bridge.h"
#include "csb_v22_door_source.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_scene_snapshot.h"
#include "csb_v22_wide_cells.h"
#include "csb_v22_wide_visible_packet.h"
#include "csb_v22_wide_creature.h"
#include "csb_v22_fmtowns_mummy_material.h"
#include "csb_v22_actor_packet.h"
#include "csb_v22_shared_creature.h"
#include "dm1_modern_creature_mesh.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* Only the projection helper is used here. The bridge's boot-profile
 * dependency is outside this standalone GPU probe. */
void csb_v1_boot_viewport_origin_pc34(const CSB_V1_BootProfile *profile,
                                      int *x, int *y)
{
    (void)profile;
    if (x) *x = 0;
    if (y) *y = 0;
}

static uint8_t *read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    long n;
    uint8_t *p;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) || (n = ftell(f)) <= 0 ||
        n > 32 * 1024 * 1024 || fseek(f, 0, SEEK_SET) ||
        !(p = malloc((size_t)n))) { fclose(f); return NULL; }
    if (fread(p, 1, (size_t)n, f) != (size_t)n) {
        free(p); fclose(f); return NULL;
    }
    fclose(f); *size = (size_t)n; return p;
}

static int read_square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(context, level, x, y);
}

static int read_set(void *context, int level, int x, int y)
{
    return csb_v22_door_set_from_dungeon(context, level, x, y);
}

/* Compare the same original corridor floor and actor at controlled heights.
 * Disable key and flame shadows to isolate floor contact shading. */
static int check_actor_vertical_motion(CSB_V22_GLRenderer *renderer,
    const CSB_V22_WideDrawPacket *scene, CSB_V22_GLActorDraw draw,
    const float projection[16], uint8_t *plain, uint8_t *blurred, int w, int h);

static int check_actor_contact_height(CSB_V22_GLRenderer *renderer,
    const CSB_V22_WideDrawPacket *scene, CSB_V22_GLActorDraw draw,
    const float projection[16], uint8_t *plain, uint8_t *shaded, int w, int h)
{
    static CSB_V22_WideDrawPacket floor_packet;
    static CSB_V22_ActorPacket actor;
    size_t size = (size_t)w*h*4u;
    double darkness[3] = {0};
    float bottom;
    if (draw.packet->vertex_count > CSB_V22_ACTOR_PACKET_MAX_VERTICES) return 0;
    floor_packet.vertex_count = 0;
    for (int v = 0; v + 2 < scene->vertex_count; v += 3) {
        const float *p = scene->vertices + v * CSB_V22_DRAW_VERTEX_FLOATS;
        if (p[1] != 0.0f || p[6] != 1.0f) continue;
        memcpy(floor_packet.vertices + floor_packet.vertex_count * CSB_V22_DRAW_VERTEX_FLOATS,
               p, 3 * CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float));
        floor_packet.vertex_count += 3;
    }
    if (!floor_packet.vertex_count) return 0;
    actor = *draw.packet;
    bottom = actor.vertices[1];
    for (int v = 1; v < actor.vertex_count; ++v)
        bottom = fminf(bottom, actor.vertices[v*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS+1]);
    draw.packet = &actor;
    draw.torch_light_intensity = 0;
    if (!csb_v22_gl_renderer_set_key_actor_shadows(renderer, 0)) return 0;
    const float heights[3] = {0.0f, 0.04f, 0.07f};
    float prior = bottom;
    for (int k = 0; k < 3; ++k) {
        for (int v = 0; v < actor.vertex_count; ++v)
            actor.vertices[v*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS+1] += heights[k]-prior;
        prior = heights[k];
        if (!csb_v22_gl_renderer_set_actor_contact_strength(renderer, 0) ||
            !csb_v22_gl_renderer_draw_wide_with_actors(renderer, &floor_packet,
                &draw, 1, projection, plain, size, w*4) ||
            !csb_v22_gl_renderer_set_actor_contact_strength(renderer, 0.34f) ||
            !csb_v22_gl_renderer_draw_wide_with_actors(renderer, &floor_packet,
                &draw, 1, projection, shaded, size, w*4)) return 0;
        for (size_t i = 0; i < size; i += 4) {
            if (plain[i] > shaded[i]) darkness[k] += plain[i]-shaded[i];
            if (shaded[i] > plain[i]+2) return 0;
        }
    }
    printf("F31 contact height darkness: %.0f %.0f %.0f\n",
           darkness[0], darkness[1], darkness[2]);
    return csb_v22_gl_renderer_set_key_actor_shadows(renderer, 1) &&
        darkness[0] > 100 && darkness[1] < darkness[0]*0.75 &&
        darkness[2] < darkness[1]*0.4;
}

/* ReDMCSB DEFS.H M651 and DUNVIEW.C F0094:2053-2054 select G079.
 * Isolate the ceiling triangles of the original wide corridor. The
 * G613 blocker and torch positions are controlled Modern lighting. */
static int check_actor_ceiling_shadow(CSB_V22_GLRenderer *renderer,
    const CSB_V22_WideDrawPacket *scene, CSB_V22_GLActorDraw draw,
    const float projection[16], uint8_t *lit, uint8_t *shadow, int w, int h)
{
    static CSB_V22_WideDrawPacket ceiling;
    size_t size = (size_t)w*h*4u;
    float bounds[5];
    if (!csb_v22_actor_shadow_bounds(draw.packet, bounds)) return 0;
    ceiling.vertex_count = 0;
    for (int v = 0; v + 2 < scene->vertex_count; v += 3) {
        const float *p = scene->vertices + v * CSB_V22_DRAW_VERTEX_FLOATS;
        if (p[1] != 1.0f || p[6] != -1.0f) continue;
        memcpy(ceiling.vertices + ceiling.vertex_count * CSB_V22_DRAW_VERTEX_FLOATS,
               p, 3 * CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float));
        ceiling.vertex_count += 3;
    }
    if (!ceiling.vertex_count || !csb_v22_gl_renderer_set_bloom(renderer, 0.0f)) return 0;
    float center = 0.5f*w*(1.0f + projection[0]*bounds[0] /
                          (projection[11]*bounds[1] + projection[15]));
    draw.torch_light_intensity = 0.65f;
    draw.torch_light_position[2] = bounds[1];
    for (int side = -1; side <= 1; ++side) {
        size_t dark = 0, same_side = 0, bright = 0;
        draw.torch_light_position[0] = bounds[0] + side * 0.38f;
        draw.torch_light_position[1] = side ? 0.25f : bounds[4] + bounds[3]*0.5f;
        if (!csb_v22_gl_renderer_set_torch_actor_shadows(renderer, 0) ||
            !csb_v22_gl_renderer_draw_wide_with_actors(renderer, &ceiling,
                &draw, 1, projection, lit, size, w*4) ||
            !csb_v22_gl_renderer_set_torch_actor_shadows(renderer, 1) ||
            !csb_v22_gl_renderer_draw_wide_with_actors(renderer, &ceiling,
                &draw, 1, projection, shadow, size, w*4)) return 0;
        for (size_t i = 0; i < size; i += 4) {
            int x = (int)(i/4 % w);
            if (lit[i] > shadow[i]+2) {
                ++dark;
                if ((x + 0.5f - center)*side > 0) ++same_side;
            }
            if (shadow[i] > lit[i]+2) ++bright;
        }
        printf("F31 actor ceiling shadow side=%d dark=%zu same_side=%zu bright=%zu\n",
               side, dark, same_side, bright);
        if (side && (dark < 100 || same_side > dark/8 || bright)) return 0;
        if (!side && memcmp(lit, shadow, size)) return 0;
    }
    /* Move the only visible shadow to bit 31 of light 15. All earlier
     * bodies are distinct so the coincident-proxy filter keeps them.
     * Their distant lights must not alter any pixel of the last view. */
    CSB_V22_GLActorDraw crowded[CSB_V22_GL_MAX_ACTORS];
    int last = CSB_V22_GL_MAX_ACTORS - 1;
    CSB_V22_ActorPacket *outside = calloc((size_t)last, sizeof(*outside));
    if (!outside || draw.packet->vertex_count > CSB_V22_ACTOR_PACKET_MAX_VERTICES) {
        free(outside);
        return 0;
    }
    for (int i = 0; i < last; ++i) {
        outside[i] = *draw.packet;
        for (int v = 0; v < outside[i].vertex_count; ++v)
            outside[i].vertices[v * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS] += 24.0f + i;
        crowded[i] = draw;
        crowded[i].packet = &outside[i];
        crowded[i].torch_light_position[0] += 24.0f + i;
        if (i >= 15) crowded[i].torch_light_intensity = 0.0f;
    }
    crowded[last] = draw;
    int exact = csb_v22_gl_renderer_draw_wide_with_actors(renderer, &ceiling,
        crowded, CSB_V22_GL_MAX_ACTORS, projection, lit, size, w*4) &&
        !memcmp(lit, shadow, size);
    free(outside);
    if (!exact) return 0;
    puts("F31 actor ceiling shadow at light 15, body 31: exact");
    /* The camera key remains when the local flame is extinguished.
     * Its shadow must still be present on the source ceiling. */
    draw.torch_light_intensity = 0.0f;
    if (!csb_v22_gl_renderer_set_key_actor_shadows(renderer, 0) ||
        !csb_v22_gl_renderer_draw_wide_with_actors(renderer, &ceiling,
            &draw, 1, projection, lit, size, w*4) ||
        !csb_v22_gl_renderer_set_key_actor_shadows(renderer, 1) ||
        !csb_v22_gl_renderer_draw_wide_with_actors(renderer, &ceiling,
            &draw, 1, projection, shadow, size, w*4)) return 0;
    size_t key_dark = 0, key_bright = 0;
    for (size_t i = 0; i < size; i += 4) {
        key_dark += lit[i] > shadow[i]+2;
        key_bright += shadow[i] > lit[i]+2;
    }
    printf("F31 camera key ceiling shadow: dark=%zu bright=%zu\n",
           key_dark, key_bright);
    if (key_dark < 100 || key_bright) return 0;
    /* The original ceiling receives warm floor bounce from a controlled
     * local flame. Compare identical geometry and direct light. */
    draw.torch_light_intensity = 0.65f;
    draw.torch_light_position[0] = bounds[0] + 0.38f;
    draw.torch_light_position[1] = 0.25f;
    if (!csb_v22_gl_renderer_set_torch_floor_bounce(renderer, 0) ||
        !csb_v22_gl_renderer_draw_wide_with_actors(renderer, &ceiling,
            &draw, 1, projection, lit, size, w*4) ||
        !csb_v22_gl_renderer_set_torch_floor_bounce(renderer, 0.18f) ||
        !csb_v22_gl_renderer_draw_wide_with_actors(renderer, &ceiling,
            &draw, 1, projection, shadow, size, w*4)) return 0;
    size_t bounce_bright = 0, bounce_dark = 0;
    for (size_t i = 0; i < size; i += 4) {
        bounce_bright += shadow[i] > lit[i]+2;
        bounce_dark += lit[i] > shadow[i]+2;
    }
    printf("F31 torch floor bounce ceiling: bright=%zu dark=%zu\n",
           bounce_bright, bounce_dark);
    if (bounce_bright < 100 || bounce_dark) return 0;
    /* Give the original actor texture a controlled glossy metal response
     * to isolate the finite-source specular lobe from diffuse lighting. */
    CSB_V22_GLActorDraw original_draw = draw;
    static uint8_t gloss[CSB_V22_F31_MUMMY_FRONT_RGBA_BYTES];
    if (draw.width * draw.height * 4 > (int)sizeof(gloss)) return 0;
    for (int i = 0; i < draw.width * draw.height * 4; i += 4) {
        gloss[i] = 128; gloss[i+1] = 128; gloss[i+2] = 255; gloss[i+3] = 28;
    }
    draw.detail_rgba = gloss;
    draw.detail_size = (size_t)draw.width * draw.height * 4u;
    draw.metallic = 1.0f;
    draw.torch_light_position[0] = bounds[0];
    draw.torch_light_position[1] = bounds[4] + bounds[3]*0.5f;
    draw.torch_light_position[2] = bounds[1] + 0.18f;
    if (!csb_v22_gl_renderer_set_torch_specular_radius(renderer, 0) ||
        !csb_v22_gl_renderer_draw_wide_with_actors(renderer, &ceiling,
            &draw, 1, projection, lit, size, w*4) ||
        !csb_v22_gl_renderer_set_torch_specular_radius(renderer, 0.1f) ||
        !csb_v22_gl_renderer_draw_wide_with_actors(renderer, &ceiling,
            &draw, 1, projection, shadow, size, w*4)) return 0;
    size_t spec_changed = 0;
    for (size_t i = 0; i < size; i += 4)
        spec_changed += abs((int)lit[i] - (int)shadow[i]) > 2;
    printf("F31 finite torch specular: %zu changed pixels\n", spec_changed);
    if (!csb_v22_gl_renderer_set_torch_specular_radius(renderer, 0.04f) ||
        spec_changed < 20) return 0;
    draw = original_draw;
    draw.torch_light_intensity = 0.65f;
    if (!check_actor_contact_height(renderer, scene, draw, projection,
                                    lit, shadow, w, h)) return 0;
    if (!check_actor_vertical_motion(renderer,scene,draw,projection,lit,shadow,w,h))
        return 0;
    /* Compare direct rough diffuse against Lambert on the original
     * source ceiling, without actor or flame contributions. */
    if (!csb_v22_gl_renderer_set_rough_diffuse(renderer, 0) ||
        !csb_v22_gl_renderer_draw_wide(renderer, &ceiling, projection, lit, size, w*4) ||
        !csb_v22_gl_renderer_set_rough_diffuse(renderer, 0.65f) ||
        !csb_v22_gl_renderer_draw_wide(renderer, &ceiling, projection, shadow, size, w*4))
        return 0;
    size_t rough_changed = 0;
    for (size_t i = 0; i < size; i += 4)
        rough_changed += abs((int)lit[i] - (int)shadow[i]) > 2;
    printf("F31 rough diffuse ceiling: %zu changed pixels\n", rough_changed);
    if (rough_changed < 100) return 0;
    /* Isolate environment specular occlusion on the original corridor.
     * With source specular disabled, the same switch must be inert. */
    size_t spec_pixels = 0;
    for (int spec = 1; spec >= 0; --spec) {
        if (!csb_v22_gl_renderer_set_source_specular_light(renderer, (float)spec) ||
            !csb_v22_gl_renderer_set_specular_occlusion(renderer, 0) ||
            !csb_v22_gl_renderer_draw_wide(renderer, scene, projection, lit, size, w*4) ||
            !csb_v22_gl_renderer_set_specular_occlusion(renderer, 1) ||
            !csb_v22_gl_renderer_draw_wide(renderer, scene, projection, shadow, size, w*4))
            return 0;
        size_t changed = 0;
        for (size_t i = 0; i < size; i += 4)
            changed += abs((int)lit[i] - (int)shadow[i]) > 1;
        if (spec) spec_pixels = changed;
        else if (memcmp(lit, shadow, size)) return 0;
    }
    printf("F31 environment specular occlusion: %zu changed pixels\n", spec_pixels);
    if (!spec_pixels || !csb_v22_gl_renderer_set_source_specular_light(renderer, 1))
        return 0;
    /* Source wall faces receive the same ambient contact at their
     * floor and ceiling joins. Direct light remains unchanged. */
    if (!csb_v22_gl_renderer_set_wall_vertical_contact(renderer, 0) ||
        !csb_v22_gl_renderer_draw_wide(renderer, scene, projection, lit, size, w*4) ||
        !csb_v22_gl_renderer_set_wall_vertical_contact(renderer, 1) ||
        !csb_v22_gl_renderer_draw_wide(renderer, scene, projection, shadow, size, w*4))
        return 0;
    size_t wall_dark = 0, wall_bright = 0;
    for (size_t i = 0; i < size; i += 4) {
        wall_dark += lit[i] > shadow[i]+1;
        wall_bright += shadow[i] > lit[i]+1;
    }
    printf("F31 wall vertical contact: dark=%zu bright=%zu\n", wall_dark, wall_bright);
    if (wall_dark < 100 || wall_bright) return 0;
    /* Focus on the original actor in its corridor. The filtered
     * aperture path must affect the background while preserving focus. */
    static CSB_V22_ActorPacket focus_actor;
    if (draw.packet->vertex_count > CSB_V22_ACTOR_PACKET_MAX_VERTICES) return 0;
    focus_actor = *draw.packet;
    for (int v = 0; v < focus_actor.vertex_count; ++v) {
        float *p = focus_actor.vertices + v*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
        p[0] -= bounds[0];
        p[2] += -0.65f-bounds[1];
    }
    draw.packet = &focus_actor;
    draw.dof_subject = 1;
    draw.torch_light_intensity = 0;
    if (!csb_v22_gl_renderer_set_temporal_aa(renderer, 1) ||
        !csb_v22_gl_renderer_set_depth_of_field(renderer, 0) ||
        !csb_v22_gl_renderer_reset_temporal_aa(renderer) ||
        !csb_v22_gl_renderer_draw_wide_with_actors(renderer, &ceiling, &draw, 1,
            projection, lit, size, w*4) ||
        !csb_v22_gl_renderer_set_depth_of_field(renderer, 1) ||
        !csb_v22_gl_renderer_reset_temporal_aa(renderer) ||
        !csb_v22_gl_renderer_draw_wide_with_actors(renderer, &ceiling, &draw, 1,
            projection, shadow, size, w*4)) return 0;
    size_t focus_changed = 0;
    for (size_t i = 0; i < size; i += 4)
        focus_changed += abs((int)lit[i] - (int)shadow[i]) > 2;
    printf("F31 filtered aperture: %zu changed pixels\n", focus_changed);
    if (!csb_v22_gl_renderer_set_depth_of_field(renderer, 0) ||
        !csb_v22_gl_renderer_set_temporal_aa(renderer, 0) ||
        focus_changed < 100) return 0;
    return csb_v22_gl_renderer_set_bloom(renderer, 0.04f);
}

/* A controlled live-style group in a real F31 wide cell exercises the
 * placement adapter and shared GPU depth pass outside the native aperture. */
static int check_off_center_actor(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_WideCells *cells, int dir, const float projection[16],
    const uint8_t *graphics, size_t graphics_size, const uint8_t palette[256][3],
    uint8_t *base, uint8_t *rendered, int width, int height)
{
    static CSB_V22_MummyMesh mesh;
    static CSB_V22_ActorPacket actor;
    static uint8_t rgba[CSB_V22_F31_MUMMY_FRONT_RGBA_BYTES];
    CSB_V22_WideThings things = {0};
    CSB_V22_WideVisibility visibility;
    CSB_V22_GLActorDraw draw = {0};
    size_t bytes = (size_t)width * height * 4u;
    if (!csb_v22_fmtowns_mummy_front_build(graphics, graphics_size,
            palette, rgba, sizeof(rgba)) ||
        !csb_v22_creature_volume_mesh_build(rgba, sizeof(rgba),
            CSB_V22_F31_MUMMY_FRONT_WIDTH, CSB_V22_F31_MUMMY_FRONT_HEIGHT, &mesh) ||
        !csb_v22_wide_visibility_build(cells, &visibility) ||
        !csb_v22_gl_renderer_draw_wide(renderer, packet, projection, base,
            bytes, width*4)) return 0;
    things.count = 1;
    for (int i = 0; i < cells->count; ++i) {
        const CSB_V22_WideCell *cell = &cells->cells[i];
        CSB_V22_SceneThing *group = &things.items[0];
        CSB_V22_WideCreaturePlacement placement;
        int changed = 0;
        float ndc = fabsf(projection[0] * cell->lateral /
            (projection[15] - projection[11] * cell->depth));
        if (visibility.blocker[i] >= 0 || (cell->raw_square >> 5) != 1 ||
            abs(cell->lateral) < 3 || ndc < 0.5f || ndc > 0.9f) continue;
        memset(group, 0, sizeof(*group));
        group->type = 4;
        group->creature_type = 10;
        group->creature_count = 1;
        group->active_group_resolved = 1;
        group->active_cells = 0xffu;
        group->view_square = CSB_V22_NO_SOURCE_VIEW_SQUARE;
        group->depth = cell->depth;
        group->lateral = cell->lateral;
        group->map_x = cell->map_x;
        group->map_y = cell->map_y;
        things.cell_indices[0] = i;
        if (!csb_v22_wide_creature_placement(&things, 0, cells, dir, 0, &placement) ||
            !placement.visible ||
            !csb_v22_actor_packet_from_mummy(&mesh, placement.x, placement.z, &actor))
            continue;
        draw.packet = &actor;
        draw.rgba = rgba;
        draw.rgba_size = sizeof(rgba);
        draw.width = CSB_V22_F31_MUMMY_FRONT_WIDTH;
        draw.height = CSB_V22_F31_MUMMY_FRONT_HEIGHT;
        if (!csb_v22_gl_renderer_draw_wide_with_actors(renderer, packet, &draw,
                1, projection, rendered, bytes, width*4)) return 0;
        /* The native aperture is centered at its 224:136 aspect. */
        for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
            size_t p = ((size_t)y * width + x) * 4u;
            if (abs(2*x - width) > height*224/136 + 4 &&
                memcmp(base+p, rendered+p, 3u)) ++changed;
        }
        if (changed >= 20) {
            printf("F31 wide controlled mummy: %d off-aperture pixels at cell (%d,%d)\n",
                   changed, cell->depth, cell->lateral);
            /* The same corridor has a ceiling above D1R. Place the
             * controlled blocker there for two opposing light angles. */
            return csb_v22_actor_packet_from_mummy(&mesh, 1.0f, -1.0f, &actor) &&
                check_actor_ceiling_shadow(renderer, packet, draw, projection,
                                           base, rendered, width, height);
        }
    }
    return 0;
}

/* Isolate the vertical quad and G261 plaque used by the planar test.
 * A torch to either side of the original G613 Mummy should move its
 * shadow across the wall without changing the actor's own lighting. */
static int check_creature_intershadow(CSB_V22_GLRenderer *renderer,
    const CSB_V22_WideDrawPacket *scene, CSB_V22_GLActorDraw original,
    const float projection[16], uint8_t *lit, uint8_t *caster_only,
    uint8_t *shadow, uint8_t *control, int w, int h)
{
    static CSB_V22_ActorPacket packets[2];
    CSB_V22_GLActorDraw pair[2]={original,original};
    float bounds[5];
    size_t size=(size_t)w*h*4, changed=0, bright=0;
    if (original.packet->vertex_count>CSB_V22_ACTOR_PACKET_MAX_VERTICES ||
        !csb_v22_actor_shadow_bounds(original.packet,bounds)) return 0;
    for (int a=0;a<2;++a) {
        packets[a]=*original.packet;
        float x=a ? 0.32f : 0.0f, z=a ? -0.65f : -0.95f;
        for (int v=0;v<packets[a].vertex_count;++v) {
            float *p=packets[a].vertices+v*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
            p[0]+=x-bounds[0]; p[2]+=z-bounds[1];
        }
        pair[a].packet=&packets[a];
        pair[a].body_shadow_subject=1;
        pair[a].torch_light_intensity=0;
    }
    pair[0].torch_light_position[0]=0.64f;
    pair[0].torch_light_position[1]=0.55f;
    pair[0].torch_light_position[2]=-0.35f;
    pair[0].torch_light_intensity=0.65f;
    if (!csb_v22_gl_renderer_set_key_actor_shadows(renderer,0) ||
        !csb_v22_gl_renderer_set_torch_actor_shadows(renderer,0) ||
        !csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,pair,2,
            projection,lit,size,w*4)) return 0;
    CSB_V22_GLActorDraw caster=pair[1];
    caster.torch_light_intensity=pair[0].torch_light_intensity;
    memcpy(caster.torch_light_position,pair[0].torch_light_position,
           sizeof(caster.torch_light_position));
    if (!csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,&caster,1,
            projection,caster_only,size,w*4) ||
        !csb_v22_gl_renderer_set_torch_actor_shadows(renderer,1) ||
        !csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,pair,2,
            projection,shadow,size,w*4)) return 0;
    /* Removing caster ownership leaves the geometry and world shadows
     * unchanged while disabling the new creature-to-creature path. */
    pair[1].body_shadow_subject=0;
    if (!csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,pair,2,
            projection,control,size,w*4)) return 0;
    for (size_t p=0;p<size;p+=4) {
        if (!memcmp(lit+p,caster_only+p,3)) continue;
        int delta=(int)control[p]+control[p+1]+control[p+2]-
                  (int)shadow[p]-shadow[p+1]-shadow[p+2];
        changed+=delta>3; bright+=delta< -3;
    }
    printf("F31 creature torch intershadow: dark=%zu bright=%zu\n",changed,bright);
    /* A lone creature must never shadow its own surface. */
    if (!csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,pair,1,
            projection,lit,size,w*4)) return 0;
    pair[0].body_shadow_subject=0;
    if (!csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,pair,1,
            projection,control,size,w*4) || memcmp(lit,control,size)) return 0;
    pair[0].body_shadow_subject=1;
    pair[1].body_shadow_subject=1;
    pair[0].torch_light_intensity=0;
    /* Put the blocker on the camera-key ray to the other creature. */
    for (int v=0;v<packets[1].vertex_count;++v)
        packets[1].vertices[v*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS] -= 0.22f;
    if (!csb_v22_gl_renderer_set_key_actor_shadows(renderer,0) ||
        !csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,pair,2,
            projection,lit,size,w*4) ||
        !csb_v22_gl_renderer_set_key_actor_shadows(renderer,1) ||
        !csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,pair,2,
            projection,shadow,size,w*4)) return 0;
    pair[1].body_shadow_subject=0;
    if (!csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,pair,2,
            projection,control,size,w*4)) return 0;
    size_t key_dark=0;
    for (size_t p=0;p<size;p+=4) {
        int delta=(int)control[p]+control[p+1]+control[p+2]-
                  (int)shadow[p]-shadow[p+1]-shadow[p+2];
        key_dark+=delta>3;
    }
    printf("F31 creature key intershadow: dark=%zu\n",key_dark);
    /* A crowded original-mesh formation exercises receiver masks across
     * several lights. The checksum permits comparison with the uncullled
     * shader on the same GL implementation. */
    {
        static CSB_V22_ActorPacket formation_packets[32];
        CSB_V22_GLActorDraw formation[32];
        for (int a=0;a<32;++a) {
            formation_packets[a]=*original.packet;
            float x=(a%8-3.5f)*0.27f,z=-0.55f-(a/8)*0.38f;
            for (int v=0;v<formation_packets[a].vertex_count;++v) {
                float *p=formation_packets[a].vertices+v*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
                p[0]+=x-bounds[0]; p[2]+=z-bounds[1];
            }
            formation[a]=original;
            formation[a].packet=&formation_packets[a];
            formation[a].body_shadow_subject=1;
            formation[a].torch_light_intensity=a<16 ? 0.18f : 0;
            formation[a].torch_light_position[0]=x+0.12f;
            formation[a].torch_light_position[1]=0.55f;
            formation[a].torch_light_position[2]=z+0.18f;
        }
        if (!csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,formation,32,
                projection,control,size,w*4)) return 0;
        uint32_t hash=2166136261u;
        for (size_t p=0;p<size;++p) hash=(hash^control[p])*16777619u;
        printf("F31 creature shadow formation checksum: %08x\n",hash);
    }
    if (!csb_v22_gl_renderer_set_key_actor_shadows(renderer,1)) return 0;
    return changed>=20 && bright==0 && key_dark>=20;
}

static int check_actor_wall_shadow(CSB_V22_GLRenderer *renderer,
    const CSB_V22_WideDrawPacket *scene, const CSB_V22_GLWallDecal *decal,
    const uint8_t *graphics, size_t graphics_size, const uint8_t palette[256][3],
    const float projection[16], int w, int h, uint8_t *wall_lit,
    uint8_t *plaque_lit, uint8_t *plaque_shadow, uint8_t *wall_shadow)
{
    static CSB_V22_WideDrawPacket wall;
    static CSB_V22_MummyMesh mesh;
    static CSB_V22_ActorPacket actor;
    static uint8_t rgba[CSB_V22_F31_MUMMY_FRONT_RGBA_BYTES];
    CSB_V22_GLActorDraw draw = {0};
    float bounds[5];
    size_t size = (size_t)w*h*4;
    wall.vertex_count = 6;
    memcpy(wall.vertices, scene->vertices + 6*CSB_V22_DRAW_VERTEX_FLOATS,
           6*CSB_V22_DRAW_VERTEX_FLOATS*sizeof(float));
    if (!csb_v22_fmtowns_mummy_front_build(graphics, graphics_size,
            palette, rgba, sizeof(rgba)) ||
        !csb_v22_creature_volume_mesh_build(rgba, sizeof(rgba),
            CSB_V22_F31_MUMMY_FRONT_WIDTH, CSB_V22_F31_MUMMY_FRONT_HEIGHT, &mesh) ||
        !csb_v22_actor_packet_from_mummy(&mesh, 0, -2.57f, &actor) ||
        !csb_v22_actor_shadow_bounds(&actor, bounds)) return 0;
    draw.packet = &actor;
    draw.rgba = rgba;
    draw.rgba_size = sizeof(rgba);
    draw.width = CSB_V22_F31_MUMMY_FRONT_WIDTH;
    draw.height = CSB_V22_F31_MUMMY_FRONT_HEIGHT;
    /* The synthetic camera fill must not project the coarse body
     * proxy onto walls or their decals. The local flame below still
     * projects a moving shadow onto both receivers. */
    draw.torch_light_intensity = 0.0f;
    if (!csb_v22_gl_renderer_set_key_actor_shadows(renderer, 0) ||
        !csb_v22_gl_renderer_draw_wide_with_decals(renderer, &wall, &draw,
            1, NULL, 0, decal, 1, projection, plaque_lit, size, w*4) ||
        !csb_v22_gl_renderer_set_key_actor_shadows(renderer, 1) ||
        !csb_v22_gl_renderer_draw_wide_with_decals(renderer, &wall, &draw,
            1, NULL, 0, decal, 1, projection, plaque_shadow, size, w*4) ||
        memcmp(plaque_lit, plaque_shadow, size)) return 0;
    puts("F31 camera key wall and decal shadow: absent");
    draw.torch_light_intensity = 0.65f;
    draw.torch_light_position[1] = bounds[4] + bounds[3]*0.5f;
    for (int side = -1; side <= 1; ++side) {
        size_t wall_pixels = 0, plaque_pixels = 0, wrong_side = 0;
        draw.torch_light_position[0] = bounds[0] + side*0.38f;
        draw.torch_light_position[2] = bounds[1] + (side ? 0.45f : 0);
        if (!csb_v22_gl_renderer_set_torch_actor_shadows(renderer, 0) ||
            !csb_v22_gl_renderer_draw_wide_with_actors(renderer, &wall, &draw,
                1, projection, wall_lit, size, w*4) ||
            !csb_v22_gl_renderer_draw_wide_with_decals(renderer, &wall, &draw, 1,
                NULL, 0, decal, 1, projection, plaque_lit, size, w*4) ||
            !csb_v22_gl_renderer_set_torch_actor_shadows(renderer, 1) ||
            !csb_v22_gl_renderer_draw_wide_with_decals(renderer, &wall, &draw, 1,
                NULL, 0, decal, 1, projection, plaque_shadow, size, w*4) ||
            !csb_v22_gl_renderer_draw_wide_with_actors(renderer, &wall, &draw,
                1, projection, wall_shadow, size, w*4)) return 0;
        for (size_t i = 0; i < size; i += 4) {
            int x = (int)(i/4 % w);
            if (wall_lit[i] > wall_shadow[i] + 2) {
                ++wall_pixels;
                if ((2*x-w)*side > 0) ++wrong_side;
            }
            if (memcmp(wall_lit+i, plaque_lit+i, 3) &&
                plaque_lit[i] > plaque_shadow[i] + 2) ++plaque_pixels;
        }
        printf("F31 actor wall shadow side=%d wall=%zu plaque=%zu wrong_side=%zu\n",
               side, wall_pixels, plaque_pixels, wrong_side);
        if (side && (wall_pixels < 100 || plaque_pixels < 20 ||
                     wrong_side > wall_pixels/8)) return 0;
        if (!side && (memcmp(wall_lit, wall_shadow, size) ||
                      memcmp(plaque_lit, plaque_shadow, size))) return 0;
        if (side == 1) {
            /* The same silhouette submitted twice must give the same penumbra. */
            CSB_V22_GLActorDraw pair[2] = { draw, draw };
            pair[1].torch_light_intensity = 0;
            if (!csb_v22_gl_renderer_draw_wide_with_decals(renderer, &wall, pair, 2,
                    NULL, 0, decal, 1, projection, wall_shadow, size, w*4) ||
                memcmp(plaque_shadow, wall_shadow, size)) return 0;
        }
    }
    return check_creature_intershadow(renderer,&wall,draw,projection,
        wall_lit,plaque_lit,plaque_shadow,wall_shadow,w,h);
}

/* A controlled horizontal reflecting floor and vertical source-art plaque.
 * Only pixels unaffected by the direct plaque are counted, so a change
 * there requires its reflection rather than the primary decal draw. */
static int check_reflected_ceiling_filter(CSB_V22_GLRenderer *renderer,
    const CSB_V22_AtlasRect *rects, const float projection[16], int w, int h)
{
    static CSB_V22_WideDrawPacket packet;
    static const float pos[3][4][3]={
        {{-2,0,0.5f},{2,0,0.5f},{2,0,-4},{-2,0,-4}},
        {{-2,1,-4},{2,1,-4},{2,1,0.5f},{-2,1,0.5f}},
        {{-2,0,-4},{2,0,-4},{2,1,-4},{-2,1,-4}}};
    static const int order[6]={0,1,2,0,2,3};
    size_t size=(size_t)w*h*4, changed=0;
    uint8_t *direct0=malloc(size), *direct1=malloc(size);
    uint8_t *mirror0=malloc(size), *mirror1=malloc(size);
    int ok=0;
    if (!direct0||!direct1||!mirror0||!mirror1 ||
        csb_v22_gl_renderer_set_ceiling_normal_filter(NULL,1) ||
        csb_v22_gl_renderer_set_ceiling_normal_filter(renderer,-1) ||
        csb_v22_gl_renderer_set_ceiling_normal_filter(renderer,2)) goto done;
    memset(&packet,0,sizeof(packet));
    for (int face=0;face<3;++face) for (int k=0;k<6;++k) {
        int c=order[k];
        const CSB_V22_AtlasRect *r=&rects[face==0 ? 0 : face==1 ? 1 : 2];
        float *p=packet.vertices+packet.vertex_count++*CSB_V22_DRAW_VERTEX_FLOATS;
        memcpy(p,pos[face][c],3*sizeof(float));
        p[3]=c==1||c==2 ? r->u1 : r->u0;
        p[4]=c>=2 ? r->v0 : r->v1;
        p[5]=0; p[6]=face==0 ? 1 : face==1 ? -1 : 0;
        p[7]=face==2 ? 1 : 0;
    }
    if (!csb_v22_gl_renderer_set_planar_reflection(renderer,0,0) ||
        !csb_v22_gl_renderer_set_ceiling_normal_filter(renderer,0) ||
        !csb_v22_gl_renderer_draw_wide(renderer,&packet,projection,direct0,size,w*4) ||
        !csb_v22_gl_renderer_set_ceiling_normal_filter(renderer,1) ||
        !csb_v22_gl_renderer_draw_wide(renderer,&packet,projection,direct1,size,w*4) ||
        !csb_v22_gl_renderer_set_planar_reflection(renderer,0,1) ||
        !csb_v22_gl_renderer_draw_wide(renderer,&packet,projection,mirror1,size,w*4) ||
        !csb_v22_gl_renderer_set_ceiling_normal_filter(renderer,0) ||
        !csb_v22_gl_renderer_draw_wide(renderer,&packet,projection,mirror0,size,w*4))
        goto done;
    for (size_t p=0;p<size;p+=4)
        if (!memcmp(direct0+p,direct1+p,3) && memcmp(mirror0+p,mirror1+p,3))
            ++changed;
    printf("F31 reflected ceiling normal filter: %zu reflection-only pixels\n",changed);
    ok=changed>=20;
done:
    if (!csb_v22_gl_renderer_set_ceiling_normal_filter(renderer,1) ||
        !csb_v22_gl_renderer_set_planar_reflection(renderer,0,0)) ok=0;
    free(direct0); free(direct1); free(mirror0); free(mirror1);
    return ok;
}

/* Translate an original F31 mummy vertically while keeping the camera
 * fixed. Both ordinary source packets and authored shape IDs must retain
 * the correct motion vector. */
static int check_actor_vertical_motion(CSB_V22_GLRenderer *renderer,
    const CSB_V22_WideDrawPacket *scene, CSB_V22_GLActorDraw draw,
    const float projection[16], uint8_t *plain, uint8_t *blurred, int w, int h)
{
    static CSB_V22_ActorPacket packet, placed;
    size_t size=(size_t)w*h*4;
    if (!draw.packet || draw.packet->vertex_count>CSB_V22_ACTOR_PACKET_MAX_VERTICES)
        return 0;
    packet=*draw.packet;
    float bounds[5];
    if (!csb_v22_actor_shadow_bounds(&packet,bounds)) return 0;
    for (int v=0;v<packet.vertex_count;++v) {
        float *p=packet.vertices+v*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
        p[0]-=bounds[0]; p[2]+=-0.65f-bounds[1];
    }
    placed=packet;
    draw.packet=&packet; draw.torch_light_intensity=0; draw.actor_key=123;
    /* The first corner stays fixed while the rest of the source packet
     * bends. A rigid translation vector cannot describe this motion.
     * Changing the topology identity must instead seed fresh history. */
    for (int topology_change=0; topology_change<2; ++topology_change) {
        for (int blur=0;blur<2;++blur) {
            packet=placed;
            draw.deformation_id=456;
            if (!csb_v22_gl_renderer_set_temporal_aa(renderer,1) ||
                !csb_v22_gl_renderer_reset_temporal_aa(renderer) ||
                !csb_v22_gl_renderer_set_motion_blur(renderer,(float)blur) ||
                !csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,&draw,1,
                    projection,blur ? blurred : plain,size,w*4)) return 0;
            for (int v=1;v<packet.vertex_count;++v) {
                float *p=packet.vertices+v*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
                p[1]+=0.12f;
            }
            if (topology_change) draw.deformation_id=457;
            if (!csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,&draw,1,
                    projection,blur ? blurred : plain,size,w*4)) return 0;
        }
        size_t changed=0;
        for (size_t p=0;p<size;p+=4)
            changed+=abs((int)plain[p]-(int)blurred[p])>2;
        printf("F31 deformation motion topology_change=%d changed=%zu\n",
               topology_change,changed);
        if ((!topology_change && changed<20) ||
            (topology_change && memcmp(plain,blurred,size))) return 0;
    }
    draw.deformation_id=0;
    packet=placed;
    for (int shape=0;shape<2;++shape) {
        placed.extended_shape_id=shape ? 123u : 0u;
        for (int blur=0;blur<2;++blur) {
            packet=placed;
            for (int v=0;v<packet.vertex_count;++v)
                packet.vertices[v*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS+1]-=0.12f;
            if (!csb_v22_gl_renderer_set_temporal_aa(renderer,1) ||
                !csb_v22_gl_renderer_reset_temporal_aa(renderer) ||
                !csb_v22_gl_renderer_set_motion_blur(renderer,(float)blur) ||
                !csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,&draw,1,
                    projection,blur ? blurred : plain,size,w*4)) return 0;
            packet=placed;
            if (!csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,&draw,1,
                    projection,blur ? blurred : plain,size,w*4)) return 0;
        }
        size_t changed=0;
        for (size_t p=0;p<size;p+=4)
            changed+=abs((int)plain[p]-(int)blurred[p])>2;
        printf("F31 vertical actor motion shape=%d changed=%zu\n",shape,changed);
        if (changed<20) return 0;
        /* A jump beyond the existing motion bound must reset history,
         * including when the jump is purely vertical. */
        for (int blur=0;blur<2;++blur) {
            packet=placed;
            for (int v=0;v<packet.vertex_count;++v)
                packet.vertices[v*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS+1]-=1.2f;
            if (!csb_v22_gl_renderer_reset_temporal_aa(renderer) ||
                !csb_v22_gl_renderer_set_motion_blur(renderer,(float)blur) ||
                !csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,&draw,1,
                    projection,blur ? blurred : plain,size,w*4)) return 0;
            packet=placed;
            if (!csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,&draw,1,
                    projection,blur ? blurred : plain,size,w*4)) return 0;
        }
        if (memcmp(plain,blurred,size)) return 0;
        /* An ordinary packet with a changed pose still invalidates history. */
        if (!shape) {
            for (int blur=0;blur<2;++blur) {
                packet=placed;
                if (!csb_v22_gl_renderer_reset_temporal_aa(renderer) ||
                    !csb_v22_gl_renderer_set_motion_blur(renderer,(float)blur) ||
                    !csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,&draw,1,
                        projection,blur ? blurred : plain,size,w*4)) return 0;
                packet.vertices[1]+=0.05f;
                if (!csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,&draw,1,
                        projection,blur ? blurred : plain,size,w*4)) return 0;
            }
            if (memcmp(plain,blurred,size)) return 0;
        }
    }
    return csb_v22_gl_renderer_set_motion_blur(renderer,0) &&
           csb_v22_gl_renderer_set_temporal_aa(renderer,0);
}

static int check_creature_eye_focus(CSB_V22_GLRenderer *renderer,
    const CSB_V22_WideDrawPacket *scene, const uint8_t palette[256][3],
    const float projection[16], uint8_t *a, uint8_t *b, int w, int h,
    int type, int attack, int near_front)
{
    static CSB_V22_ActorPacket packet;
    static float vertices_data[CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES *
                               CSB_V22_ACTOR_PACKET_VERTEX_FLOATS];
    static uint8_t texture[CSB_V22_SHARED_TEXTURE_BYTES];
    CSB_V22_GLActorDraw draw={0};
    int vertices=0;
    size_t size=(size_t)w*h*4, changed=0;
    if (type==24) {
        static DM1ModernCreatureMesh source;
        if (!dm1_modern_creature_mesh_build_pose(24,0,attack,&source) ||
            source.indexCount!=22764) return 0;
        int eye_faces=0;
        for (unsigned i=0;i<source.indexCount;i+=3) {
            unsigned index=source.indices[i];
            int eye=source.vertices[index].material==3;
            if (eye) {
                ++eye_faces;
                for (int k=0;k<3;++k)
                    if (source.indices[i+k]<1991 || source.indices[i+k]>2056 ||
                        source.vertices[source.indices[i+k]].material!=3) return 0;
            }
        }
        /* 24-red-dragon.pipe's light_eye is the only fourth-column part. */
        if (eye_faces!=124) return 0;
    }
    if (!csb_v22_shared_creature_texture(type,(const uint8_t (*)[3])palette,
            texture,sizeof(texture)) ||
        !csb_v22_shared_creature_build(type,2,attack,vertices_data,
            sizeof(vertices_data)/sizeof(float),&vertices)) return 0;
    packet.vertex_count=vertices;
    packet.extended_vertices=vertices_data;
    packet.extended_shape_id=0;
    float left=1e9f,right=-1e9f,back=1e9f,front=-1e9f;
    for (int i=0;i<vertices;++i) {
        float *p=vertices_data+i*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
        left=fminf(left,p[0]); right=fmaxf(right,p[0]);
        back=fminf(back,p[2]); front=fmaxf(front,p[2]);
    }
    for (int i=0;i<vertices;++i) {
        float *p=vertices_data+i*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
        p[0]-=(left+right)*0.5f;
        if (type==3) p[1]+=0.26f;
        /* The fitted D2C stair now fills the background close behind
         * this source corridor. Bring the controlled Flying Eye forward
         * so its iris focus produces a measurable circle of confusion
         * at 448x272. The dragon keeps its separate near/far poses. */
        p[2]+=(type==24 ? (near_front ? -0.15f : -0.38f) : -0.25f)-(back+front)*0.5f;
    }
    draw.packet=&packet; draw.rgba=texture; draw.rgba_size=sizeof(texture);
    draw.width=CSB_V22_SHARED_TEXTURE_WIDTH;
    draw.height=CSB_V22_SHARED_TEXTURE_HEIGHT;
    draw.dof_subject=1;
    if (!csb_v22_gl_renderer_set_temporal_aa(renderer,1) ||
        !csb_v22_gl_renderer_set_depth_of_field(renderer,1) ||
        !csb_v22_gl_renderer_reset_temporal_aa(renderer) ||
        !csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,&draw,1,
            projection,a,size,w*4)) return 0;
    draw.dof_eye_slot=type==3 ? 8 : -4;
    if (!csb_v22_gl_renderer_reset_temporal_aa(renderer) ||
        !csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,&draw,1,
            projection,b,size,w*4)) return 0;
    for (size_t i=0;i<size;i+=4)
        changed+=abs((int)a[i]-(int)b[i])>2;
    printf("F31 C%02d pose %d near=%d eye focus: %zu changed pixels\n",
           type,attack,near_front,changed);
    /* The far front pose can cover only a few output pixels. Retain
     * its focus/fallback check and separately require a clear effect in
     * the nearer front pose, using the same authored eye geometry. */
    size_t minimum=type==24 ? (near_front ? 20u : attack ? 3u : 1u) : 20u;
    if (changed<minimum) return 0;
    /* Remove the iris atlas assignment from this controlled packet.
     * A missing anchor must produce exactly the ordinary body focus. */
    for (int i=0;i<vertices;++i) {
        float *p=vertices_data+i*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
        if ((int)(p[3]*4)==3 && (type==24 || (int)(p[4]*3)==1))
            p[3]-=0.25f;
    }
    if (!csb_v22_gl_renderer_reset_temporal_aa(renderer) ||
        !csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,&draw,1,
            projection,a,size,w*4)) return 0;
    draw.dof_eye_slot=0;
    if (!csb_v22_gl_renderer_reset_temporal_aa(renderer) ||
        !csb_v22_gl_renderer_draw_wide_with_actors(renderer,scene,&draw,1,
            projection,b,size,w*4) || memcmp(a,b,size)) return 0;
    return csb_v22_gl_renderer_set_depth_of_field(renderer,0) &&
           csb_v22_gl_renderer_set_temporal_aa(renderer,0);
}

static int check_planar_source_decal(CSB_V22_GLRenderer *renderer,
    const CSB_V22_AtlasRect *rects, const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette[256][3], const float projection[16], int w, int h)
{
    static CSB_V22_WideDrawPacket packet;
    static uint8_t indices[65536], rgba[65536*4];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    CSB_V22_WallOrnamentWorld world={0};
    CSB_V22_GLWallDecal decal={0};
    size_t size=(size_t)w*h*4, changed=0;
    uint8_t *direct=malloc(size), *plain=malloc(size), *mirror=malloc(size), *both=malloc(size);
    int ok=0;
    if (!direct || !plain || !mirror || !both ||
        !csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,261,
            indices,sizeof(indices),&receipt) || !receipt.width || !receipt.height ||
        receipt.pixel_count > sizeof(indices)) goto done;
    for (size_t i=0;i<receipt.pixel_count;++i) {
        unsigned index=indices[i];
        if (index>=16) goto done;
        for (int c=0;c<3;++c) rgba[4*i+c]=(uint8_t)((palette[index][c]*255u+31u)/63u);
        rgba[4*i+3]=index==10 ? 0 : 255;
    }
    memset(&packet,0,sizeof(packet));
    {
        static const float pos[2][4][3]={
            {{-2,0,0.5f},{2,0,0.5f},{2,0,-3},{-2,0,-3}},
            {{-2,0,-3},{2,0,-3},{2,1,-3},{-2,1,-3}}};
        static const int order[6]={0,1,2,0,2,3};
        static const float uv[4][2]={{0,1},{1,1},{1,0},{0,0}};
        for (int face=0;face<2;++face) for (int v=0;v<6;++v) {
            int corner=order[v];
            float *out=packet.vertices+packet.vertex_count++*CSB_V22_DRAW_VERTEX_FLOATS;
            const CSB_V22_AtlasRect *r=&rects[face ? 2 : 0];
            memcpy(out,pos[face][corner],3*sizeof(float));
            out[3]=r->u0+(r->u1-r->u0)*uv[corner][0];
            out[4]=r->v0+(r->v1-r->v0)*uv[corner][1];
            out[5]=0; out[6]=face ? 0 : 1; out[7]=face ? 1 : 0;
        }
    }
    /* A reflected masonry face must retain its floor/ceiling contact
     * shading. Exclude pixels affected directly by the wall setting. */
    {
        uint8_t *direct_mask=malloc(size/4);
        size_t reflected_contact=0;
        if (!direct_mask ||
            !csb_v22_gl_renderer_set_planar_reflection(renderer,0,0) ||
            !csb_v22_gl_renderer_set_wall_vertical_contact(renderer,0) ||
            !csb_v22_gl_renderer_draw_wide_with_decals(renderer,&packet,NULL,0,NULL,0,
                NULL,0,projection,plain,size,w*4) ||
            !csb_v22_gl_renderer_set_wall_vertical_contact(renderer,1) ||
            !csb_v22_gl_renderer_draw_wide_with_decals(renderer,&packet,NULL,0,NULL,0,
                NULL,0,projection,direct,size,w*4)) {
            free(direct_mask); goto done;
        }
        for (size_t p=0;p<size;p+=4)
            direct_mask[p/4]=memcmp(plain+p,direct+p,3)==0;
        if (!csb_v22_gl_renderer_set_planar_reflection(renderer,0,1) ||
            !csb_v22_gl_renderer_draw_wide_with_decals(renderer,&packet,NULL,0,NULL,0,
                NULL,0,projection,both,size,w*4) ||
            !csb_v22_gl_renderer_set_wall_vertical_contact(renderer,0) ||
            !csb_v22_gl_renderer_draw_wide_with_decals(renderer,&packet,NULL,0,NULL,0,
                NULL,0,projection,mirror,size,w*4)) {
            free(direct_mask); goto done;
        }
        for (size_t p=0;p<size;p+=4)
            if (direct_mask[p/4] && memcmp(mirror+p,both+p,3)) ++reflected_contact;
        free(direct_mask);
        printf("F31 reflected wall contact: %zu reflection-only pixels\n",reflected_contact);
        if (!csb_v22_gl_renderer_set_wall_vertical_contact(renderer,1) ||
            reflected_contact<1000) goto done;
    }
    for (int v=0;v<4;++v) {
        int right=v==1 || v==2, bottom=v>=2;
        world.position[v][0]=right ? 0.6f : -0.6f;
        world.position[v][1]=bottom ? 0.05f : 0.95f;
        world.position[v][2]=-2.999f;
        world.uv[v][0]=(float)right; world.uv[v][1]=(float)bottom;
        world.q[v]=1;
    }
    world.normal[2]=1;
    decal.world=&world; decal.rgba=rgba; decal.rgba_size=receipt.pixel_count*4;
    decal.width=receipt.width; decal.height=receipt.height;
    if (!csb_v22_gl_renderer_set_planar_reflection(renderer,0,0) ||
        !check_actor_wall_shadow(renderer, &packet, &decal, graphics, graphics_size,
            palette, projection, w, h, plain, direct, mirror, both) ||
        !csb_v22_gl_renderer_draw_wide_with_decals(renderer,&packet,NULL,0,NULL,0,
            NULL,0,projection,plain,size,w*4) ||
        !csb_v22_gl_renderer_draw_wide_with_decals(renderer,&packet,NULL,0,NULL,0,
            &decal,1,projection,direct,size,w*4) ||
        !csb_v22_gl_renderer_set_planar_reflection(renderer,0,1) ||
        !csb_v22_gl_renderer_draw_wide_with_decals(renderer,&packet,NULL,0,NULL,0,
            NULL,0,projection,mirror,size,w*4) ||
        !csb_v22_gl_renderer_draw_wide_with_decals(renderer,&packet,NULL,0,NULL,0,
            &decal,1,projection,both,size,w*4)) goto done;
    for (size_t p=0;p<size;p+=4)
        if (!memcmp(plain+p,direct+p,3) && memcmp(mirror+p,both+p,3)) ++changed;
    printf("F31 planar source decal: %zu reflection-only pixels\n",changed);
    ok=changed>=20;
    if (ok) {
        /* A source floor ornament is a separate painted surface. It lies
         * just above the structural floor and must keep its own shading
         * when the floor receives a planar reflection. */
        CSB_V22_FloorOrnamentWorld floor={0};
        CSB_V22_GLFloorDecal floor_decal={0};
        size_t visible=0, changed_decal=0;
        if (!csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,390,
                indices,sizeof(indices),&receipt) || !receipt.width ||
            !receipt.height || receipt.pixel_count > sizeof(indices)) {
            ok=0; goto done;
        }
        for (size_t i=0;i<receipt.pixel_count;++i) {
            unsigned index=indices[i];
            if (index>=16) { ok=0; goto done; }
            for (int c=0;c<3;++c) rgba[4*i+c]=(uint8_t)((palette[index][c]*255u+31u)/63u);
            rgba[4*i+3]=index==10 ? 0 : 255;
        }
        static const float pos[4][3]={{-0.7f,0.0005f,-2.8f},{0.7f,0.0005f,-2.8f},
            {0.7f,0.0005f,-1.2f},{-0.7f,0.0005f,-1.2f}};
        for (int i=0;i<4;++i) {
            memcpy(floor.position[i],pos[i],sizeof(pos[i]));
            floor.uv[i][0]=(float)(i==1 || i==2);
            floor.uv[i][1]=(float)(i>=2);
            floor.q[i]=1;
        }
        floor_decal.world=&floor; floor_decal.rgba=rgba;
        floor_decal.rgba_size=receipt.pixel_count*4;
        floor_decal.width=receipt.width; floor_decal.height=receipt.height;
        if (!csb_v22_gl_renderer_set_planar_reflection(renderer,0,0) ||
            !csb_v22_gl_renderer_draw_wide_with_decals(renderer,&packet,NULL,0,NULL,0,
                NULL,0,projection,plain,size,w*4) ||
            !csb_v22_gl_renderer_draw_wide_with_decals(renderer,&packet,NULL,0,
                &floor_decal,1,NULL,0,projection,direct,size,w*4) ||
            !csb_v22_gl_renderer_set_planar_reflection(renderer,0,1) ||
            !csb_v22_gl_renderer_draw_wide_with_decals(renderer,&packet,NULL,0,
                NULL,0,NULL,0,projection,mirror,size,w*4) ||
            !csb_v22_gl_renderer_draw_wide_with_decals(renderer,&packet,NULL,0,
                &floor_decal,1,NULL,0,projection,both,size,w*4)) {
            ok=0; goto done;
        }
        for (size_t p=0;p<size;p+=4) {
            int direct_difference=0, reflected_difference=0;
            for (int c=0;c<3;++c) {
                direct_difference+=abs((int)plain[p+c]-(int)direct[p+c]);
                reflected_difference+=abs((int)mirror[p+c]-(int)both[p+c]);
            }
            if (direct_difference<12 || reflected_difference<12) continue;
            ++visible;
            if (memcmp(direct+p,both+p,3)) ++changed_decal;
        }
        printf("F31 planar floor decal: %zu visible, %zu altered\n",visible,changed_decal);
        /* A handful of edge samples may differ with rasterization. */
        ok=visible>=20 && changed_decal<=8;
    }
done:
    if (!csb_v22_gl_renderer_set_planar_reflection(renderer,0,0)) ok=0;
    free(direct); free(plain); free(mirror); free(both);
    return ok;
}

/* A high-resolution-width, short render exercises 4K horizontal motion
 * precision without allocating a full 4K frame. Static blur must be inert;
 * a translated projection must still produce a measurable blur. */
static int check_temporal_precision(const CSB_V22_WideDrawPacket *packet,
    const uint8_t *atlas, const uint8_t *detail, const float *env)
{
    enum { W=3840,H=272 };
    const size_t size=(size_t)W*H*4u;
    CSB_V22_GLRenderer renderer={0};
    uint8_t *reference=malloc(size), *result=malloc(size);
    float p[16], moved[16];
    int ok=0;
    size_t moving=0;
    if (!reference || !result ||
        !csb_v22_gl_renderer_create(&renderer,W,H,atlas,CSB_V22_F31_ATLAS_RGBA_BYTES,
            detail,CSB_V22_F31_ATLAS_RGBA_BYTES,env,CSB_V22_ENV_FLOATS) ||
        !csb_v22_gl_frame_bridge_projection(W,H,p) ||
        !csb_v22_gl_renderer_set_temporal_aa(&renderer,1)) goto done;
    memcpy(moved,p,sizeof(moved));
    moved[12]+=p[0]*0.08f;
    for (int scale=0;scale<2;++scale) {
        if (!csb_v22_gl_renderer_set_scene_scale(&renderer,scale ? 0.7f : 1.0f))
            goto done;
        for (int move=0;move<2;++move) {
            if (!csb_v22_gl_renderer_reset_temporal_aa(&renderer) ||
                !csb_v22_gl_renderer_set_motion_blur(&renderer,0) ||
                !csb_v22_gl_renderer_draw_wide(&renderer,packet,p,result,size,W*4) ||
                !csb_v22_gl_renderer_draw_wide(&renderer,packet,move ? moved : p,
                                                reference,size,W*4) ||
                !csb_v22_gl_renderer_reset_temporal_aa(&renderer) ||
                !csb_v22_gl_renderer_set_motion_blur(&renderer,1) ||
                !csb_v22_gl_renderer_draw_wide(&renderer,packet,p,result,size,W*4) ||
                !csb_v22_gl_renderer_draw_wide(&renderer,packet,move ? moved : p,
                                                result,size,W*4)) goto done;
            size_t changed=0;
            for (size_t i=0;i<size;i+=4) if (memcmp(reference+i,result+i,3)) ++changed;
            if (!move && changed) {
                fprintf(stderr,"Static 4K-width blur changed %zu pixels\n",changed);
                goto done;
            }
            if (move) {
                moving=changed;
            if (moving<20) goto done;
            }
        }
    }
    printf("F31 temporal precision: stationary unchanged, moving blur %zu pixels\n",moving);
    ok=1;
done:
    csb_v22_gl_renderer_destroy(&renderer);
    free(reference); free(result);
    return ok;
}

/* F0113/G076 and F0115/G077 use source field coverage. Modern
 * extinction must affect the emissive color at the field's own distance,
 * while leaving the source mask and the unlit background unchanged. */
static int check_field_extinction(CSB_V22_GLRenderer *renderer,
    const CSB_V22_WideDrawPacket *scene, const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette[256][3], const float projection[16],
    uint8_t *plain, uint8_t *fogged, int w, int h)
{
    static CSB_V22_WideDrawPacket offscreen;
    static uint8_t tele[CSB_V22_TELEPORTER_RGBA_BYTES], flux[sizeof(tele)];
    CSB_V22_WideTeleporters fields={0};
    size_t size=(size_t)w*h*4;
    double ratio[2][2]={{0}};
    int ok=0;
    if (!csb_v22_teleporter_texture(graphics,graphics_size,palette,tele) ||
        !csb_v22_fluxcage_texture(graphics,graphics_size,palette,flux)) goto done;
    offscreen=*scene;
    /* Retain a valid source packet but isolate the field over black. */
    for (int v=0;v<offscreen.vertex_count;++v)
        offscreen.vertices[v*CSB_V22_DRAW_VERTEX_FLOATS]+=1000.0f;
    fields.count=1;
    if (!csb_v22_gl_renderer_set_background(renderer,0,0,0) ||
        !csb_v22_gl_renderer_set_source_fog_light(renderer,0) ||
        !csb_v22_gl_renderer_set_bloom(renderer,0)) goto done;
    for (int kind=0;kind<2;++kind) for (int distance=0;distance<2;++distance) {
        float z=distance ? -2.5f : -1.25f;
        fields.fields[0].fluxcage=kind;
        const float corners[4][3]={{-0.35f,0,z},{0.35f,0,z},
                                  {0.35f,1,z},{-0.35f,1,z}};
        memcpy(fields.fields[0].position,corners,sizeof(corners));
        if (!csb_v22_gl_renderer_set_atmosphere(renderer,0) ||
            !csb_v22_gl_renderer_draw_wide_with_field_layers(renderer,&offscreen,
                NULL,0,NULL,0,NULL,NULL,0,&fields,tele,flux,0,projection,plain,size,w*4) ||
            !csb_v22_gl_renderer_set_atmosphere(renderer,1) ||
            !csb_v22_gl_renderer_draw_wide_with_field_layers(renderer,&offscreen,
                NULL,0,NULL,0,NULL,NULL,0,&fields,tele,flux,0,projection,fogged,size,w*4))
            goto done;
        double before=0,after=0;
        size_t lit=0, added=0;
        for (size_t p=0;p<size;p+=4) {
            int a=plain[p]+plain[p+1]+plain[p+2];
            int b=fogged[p]+fogged[p+1]+fogged[p+2];
            before+=a; after+=b;
            lit+=a>0;
            added+=a==0 && b>0;
        }
        if (lit<20 || added!=0 || before<=0 || after>=before) goto done;
        ratio[kind][distance]=after/before;
    }
    printf("F31 field extinction RGB ratios: tele %.3f/%.3f, flux %.3f/%.3f (near/far)\n",
           ratio[0][0],ratio[0][1],ratio[1][0],ratio[1][1]);
    ok=ratio[0][1]<ratio[0][0] && ratio[1][1]<ratio[1][0];
done:
    if (!csb_v22_gl_renderer_set_atmosphere(renderer,0) ||
        !csb_v22_gl_renderer_set_source_fog_light(renderer,1) ||
        !csb_v22_gl_renderer_set_background(renderer,0.02f,0.03f,0.05f) ||
        !csb_v22_gl_renderer_set_bloom(renderer,0.04f)) ok=0;
    return ok;
}

/* Compare the repeated G076/G077 field against a 4x supersampled
 * reference. The source mask repeats four times across each axis. */
static int check_field_minification(const CSB_V22_WideDrawPacket *scene,
    const uint8_t *atlas, const uint8_t *detail, const float *env,
    const uint8_t *graphics, size_t graphics_size, const uint8_t palette[256][3])
{
    enum { W=128,H=96,S=4 };
    static uint8_t low[W*H*4], high[W*H*S*S*4];
    static uint8_t tele[CSB_V22_TELEPORTER_RGBA_BYTES], flux[sizeof(tele)];
    static CSB_V22_WideDrawPacket offscreen;
    CSB_V22_GLRenderer renderers[2]={{0},{0}};
    CSB_V22_WideTeleporters fields={0};
    float projection[16];
    int ok=0;
    if (!csb_v22_teleporter_texture(graphics,graphics_size,palette,tele) ||
        !csb_v22_fluxcage_texture(graphics,graphics_size,palette,flux) ||
        !csb_v22_gl_frame_bridge_projection(W,H,projection)) goto done;
    offscreen=*scene;
    for (int v=0;v<offscreen.vertex_count;++v)
        offscreen.vertices[v*CSB_V22_DRAW_VERTEX_FLOATS]+=1000.0f;
    for (int i=0;i<2;++i) {
        int scale=i ? S : 1;
        if (!csb_v22_gl_renderer_create(&renderers[i],W*scale,H*scale,atlas,
                CSB_V22_F31_ATLAS_RGBA_BYTES,detail,CSB_V22_F31_ATLAS_RGBA_BYTES,
                env,CSB_V22_ENV_FLOATS) ||
            !csb_v22_gl_renderer_set_background(&renderers[i],0,0,0) ||
            !csb_v22_gl_renderer_set_bloom(&renderers[i],0)) goto done;
    }
    fields.count=1;
    const float corners[4][3]={{-0.5f,0,-3},{0.5f,0,-3},
                              {0.5f,1,-3},{-0.5f,1,-3}};
    memcpy(fields.fields[0].position,corners,sizeof(corners));
    float xmin=W, xmax=0, ymin=H, ymax=0;
    for (int k=0;k<4;++k) {
        float x=corners[k][0], y=corners[k][1], z=corners[k][2];
        float w=projection[3]*x+projection[7]*y+projection[11]*z+projection[15];
        float sx=(0.5f+0.5f*(projection[0]*x+projection[4]*y+
            projection[8]*z+projection[12])/w)*W;
        float sy=(0.5f-0.5f*(projection[1]*x+projection[5]*y+
            projection[9]*z+projection[13])/w)*H;
        xmin=fminf(xmin,sx); xmax=fmaxf(xmax,sx);
        ymin=fminf(ymin,sy); ymax=fmaxf(ymax,sy);
    }
    for (int kind=0;kind<2;++kind) for (unsigned tick=0;tick<=7;tick+=7) {
        fields.fields[0].fluxcage=kind;
        for (int i=0;i<2;++i) {
            uint8_t *pixels=i ? high : low;
            int scale=i ? S : 1, width=W*scale, height=H*scale;
            if (!csb_v22_gl_renderer_draw_wide_with_field_layers(&renderers[i],
                    &offscreen,NULL,0,NULL,0,NULL,NULL,0,&fields,tele,flux,tick,
                    projection,pixels,(size_t)width*height*4,width*4)) goto done;
        }
        double error=0;
        size_t samples=0;
        for (int y=0;y<H;++y) for (int x=0;x<W;++x) for (int c=0;c<3;++c) {
            /* The repeating sampler must never paint outside the field quad. */
            if ((x+0.5f<xmin-1 || x+0.5f>xmax+1 ||
                 y+0.5f<ymin-1 || y+0.5f>ymax+1) && low[(y*W+x)*4+c])
                goto done;
            double reference=0;
            for (int dy=0;dy<S;++dy) for (int dx=0;dx<S;++dx)
                reference+=high[(((y*S+dy)*W*S+x*S+dx)*4)+c];
            reference/=S*S;
            if (reference>0) {
                error+=fabs((double)low[(y*W+x)*4+c]-reference);
                ++samples;
            }
        }
        if (!samples || error/samples>=16.0) goto done;
        printf("F31 field minification kind=%d tick=%u MAE=%.3f samples=%zu\n",
               kind,tick,error/samples,samples);
    }
    ok=1;
done:
    for (int i=0;i<2;++i) csb_v22_gl_renderer_destroy(&renderers[i]);
    return ok;
}

/* A translated view should sample the same G078/G079 source tint at
 * the same world point. Compare against a reprojected canonical frame,
 * with specular and rough diffuse disabled to isolate the painted tint. */
static int check_horizontal_camera_translation(CSB_V22_GLRenderer *renderer,
    const CSB_V22_AtlasRect *rects, const float projection[16],
    uint8_t *base, uint8_t *moved, int w, int h)
{
    static CSB_V22_WideDrawPacket packet;
    float translated[16];
    int ok=0;
    if (!csb_v22_gl_renderer_set_bloom(renderer,0) ||
        !csb_v22_gl_renderer_set_source_specular_light(renderer,0) ||
        !csb_v22_gl_renderer_set_rough_diffuse(renderer,0)) goto done;
    for (int face=0;face<2;++face) for (int motion=0;motion<2;++motion) {
        float dx=motion ? 0.0f : 0.15f, dz=motion ? -0.15f : 0.0f;
        memcpy(translated,projection,sizeof(translated));
        for (int row=0;row<4;++row)
            translated[12+row]-=projection[row]*dx+projection[8+row]*dz;
        memset(&packet,0,sizeof(packet));
        const float y=(float)face;
        const float corners[4][3]={{-5,y,-0.05f},{5,y,-0.05f},
                                   {5,y,-4.5f},{-5,y,-4.5f}};
        const int order[6]={0,1,2,0,2,3};
        const CSB_V22_AtlasRect *r=&rects[face];
        for (int v=0;v<6;++v) {
            /* Reverse the ceiling winding for its downward normal. */
            int k=order[face ? 5-v : v];
            float *out=packet.vertices+packet.vertex_count++*CSB_V22_DRAW_VERTEX_FLOATS;
            memcpy(out,corners[k],3*sizeof(float));
            out[3]=(k==1||k==2)?r->u1:r->u0;
            out[4]=(k>=2)?r->v0:r->v1;
            out[5]=0; out[6]=face?-1:1; out[7]=0;
        }
        size_t size=(size_t)w*h*4;
        if (!csb_v22_gl_renderer_draw_wide(renderer,&packet,projection,base,size,w*4) ||
            !csb_v22_gl_renderer_draw_wide(renderer,&packet,translated,moved,size,w*4))
            goto done;
        double error=0; size_t samples=0;
        for (int py=0;py<h;++py) for (int px=w/4;px<3*w/4;++px) {
            /* Display readback is top-down. Intersect the translated ray
             * with the plane, then project its world point into the
             * canonical image for an independent bilinear comparison. */
            float nx=2.0f*(px+0.5f)/w-1.0f, ny=1.0f-2.0f*(py+0.5f)/h;
            float den=ny*projection[11]-projection[9];
            if (fabsf(den)<1e-5f) continue;
            float local_z=(projection[5]*y+projection[13]-ny*projection[15])/den;
            float local_w=projection[11]*local_z+projection[15];
            float world_z=local_z+dz, cw=projection[11]*world_z+projection[15];
            if (world_z> -0.3f || world_z< -3.8f || cw<=0.05f) continue;
            float rx=(0.5f+0.5f*(nx*local_w+projection[0]*dx)/cw)*w-0.5f;
            float ry=(0.5f-0.5f*(projection[5]*y+projection[9]*world_z+
                                  projection[13])/cw)*h-0.5f;
            int ix=(int)floorf(rx), iy=(int)floorf(ry);
            float tx=rx-ix, ty=ry-iy;
            if (ix<1 || ix>=w-2 || iy<1 || iy>=h-2) continue;
            for (int c=0;c<3;++c) {
                float a=base[(iy*w+ix)*4+c]*(1-tx)+base[(iy*w+ix+1)*4+c]*tx;
                float b=base[((iy+1)*w+ix)*4+c]*(1-tx)+base[((iy+1)*w+ix+1)*4+c]*tx;
                float expected=a*(1-ty)+b*ty;
                error+=fabsf(moved[(py*w+px)*4+c]-expected); ++samples;
            }
        }
        if (samples<100) goto done;
        printf("F31 horizontal camera face=%d motion=%d translated MAE=%.3f samples=%zu\n",
               face,motion,error/samples,samples);
        if (error/samples>5.0) goto done;
    }
    ok=1;
done:
    if (!csb_v22_gl_renderer_set_bloom(renderer,0.04f) ||
        !csb_v22_gl_renderer_set_source_specular_light(renderer,1) ||
        !csb_v22_gl_renderer_set_rough_diffuse(renderer,0.65f)) ok=0;
    return ok;
}

/* Original F31 geometry and atlas. Reusing the same CPU pointer with changed
 * bytes must update the GPU, and returning to the original material must
 * reproduce the initial frame. Compare against a separately created renderer
 * so both the changed detail and changed environment are covered. */
static int check_material_reuse(CSB_V22_GLRenderer *renderer,
    const CSB_V22_DrawPacket *scene, const uint8_t *albedo, const uint8_t *detail,
    const float *environment, const float projection[16], int w, int h,
    uint8_t *original, uint8_t *updated)
{
    CSB_V22_GLRenderer fresh={0};
    size_t bytes=(size_t)w*h*4u;
    uint8_t *changed=malloc(CSB_V22_F31_ATLAS_RGBA_BYTES), *reference=malloc(bytes);
    float alternate[CSB_V22_ENV_FLOATS];
    int ok=0;
    if (!changed || !reference) goto done;
    memcpy(changed,detail,CSB_V22_F31_ATLAS_RGBA_BYTES);
    for (size_t i=0;i<CSB_V22_F31_ATLAS_RGBA_BYTES;i+=4) {
        changed[i]=255u-changed[i];
        changed[i+1]=255u-changed[i+1];
    }
    for (size_t i=0;i<CSB_V22_ENV_FLOATS;++i) alternate[i]=environment[i]*1.7f;
    if (!csb_v22_gl_renderer_draw(renderer,scene,projection,original,bytes,w*4) ||
        !csb_v22_gl_renderer_update_materials(renderer,albedo,CSB_V22_F31_ATLAS_RGBA_BYTES,
            changed,CSB_V22_F31_ATLAS_RGBA_BYTES,environment,CSB_V22_ENV_FLOATS) ||
        !csb_v22_gl_renderer_draw(renderer,scene,projection,updated,bytes,w*4) ||
        !memcmp(original,updated,bytes) ||
        !csb_v22_gl_renderer_create(&fresh,w,h,albedo,CSB_V22_F31_ATLAS_RGBA_BYTES,
            changed,CSB_V22_F31_ATLAS_RGBA_BYTES,environment,CSB_V22_ENV_FLOATS) ||
        !csb_v22_gl_renderer_draw(&fresh,scene,projection,reference,bytes,w*4) ||
        memcmp(updated,reference,bytes)) goto done;
    csb_v22_gl_renderer_destroy(&fresh);
    /* Change the contents behind the same pointer before updating again. */
    memcpy(changed,detail,CSB_V22_F31_ATLAS_RGBA_BYTES);
    if (!csb_v22_gl_renderer_update_materials(renderer,albedo,CSB_V22_F31_ATLAS_RGBA_BYTES,
            changed,CSB_V22_F31_ATLAS_RGBA_BYTES,alternate,CSB_V22_ENV_FLOATS) ||
        !csb_v22_gl_renderer_draw(renderer,scene,projection,updated,bytes,w*4) ||
        !csb_v22_gl_renderer_create(&fresh,w,h,albedo,CSB_V22_F31_ATLAS_RGBA_BYTES,
            changed,CSB_V22_F31_ATLAS_RGBA_BYTES,alternate,CSB_V22_ENV_FLOATS) ||
        !csb_v22_gl_renderer_draw(&fresh,scene,projection,reference,bytes,w*4) ||
        memcmp(updated,reference,bytes)) goto done;
    csb_v22_gl_renderer_destroy(&fresh);
    if (!csb_v22_gl_renderer_update_materials(renderer,albedo,CSB_V22_F31_ATLAS_RGBA_BYTES,
            detail,CSB_V22_F31_ATLAS_RGBA_BYTES,environment,CSB_V22_ENV_FLOATS) ||
        !csb_v22_gl_renderer_draw(renderer,scene,projection,updated,bytes,w*4) ||
        memcmp(original,updated,bytes)) goto done;
    puts("F31 material reuse: changed detail/environment match fresh; original exact");
    ok=1;
done:
    csb_v22_gl_renderer_destroy(&fresh);
    free(changed); free(reference);
    return ok;
}

int main(int argc, char **argv)
{
    enum { W = 448, H = 272, WW = 768, WH = 216 };
    static CSB_V1_DungeonData dungeon;
    static CSB_V22_SceneMesh mesh;
    static CSB_V22_DrawPacket source;
    static CSB_V22_WideCells cells;
    static CSB_V22_WideMesh wide_mesh;
    static CSB_V22_WideDrawPacket wide;
    static CSB_V22_WideDrawPacket visible;
    static uint8_t atlas[CSB_V22_F31_ATLAS_RGBA_BYTES], detail[sizeof(atlas)];
    static uint8_t a[W*H*4], b[W*H*4], panoramic[WW*WH*4], culled[WW*WH*4];
    CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT];
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_GLRenderer renderer = {0};
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    uint8_t palette[256][3], *graphics = NULL, *exe = NULL;
    float env[CSB_V22_ENV_FLOATS], projection[16];
    size_t gs = 0, es = 0;
    int level = 0, x = 8, y = 15, dir = 3, result = 1, changed = 0;
    int omitted_vertices = 0;
    if (argc != 4) return 1;
    graphics = read_file(argv[2], &gs);
    exe = read_file(argv[3], &es);
    if (!graphics || !exe) { result = 77; goto done; }
    {
        FILE *f = fopen(argv[1], "rb");
        if (!f) { result = 77; goto done; }
        fclose(f);
    }
    if (csb_v1_dungeon_load_from_file(&dungeon, argv[1]) ||
        !csb_v22_fmtowns_base_palette_rgb6(exe, es, 0, palette) ||
        !csb_v22_fmtowns_build_albedo_atlas(graphics, gs, palette,
            atlas, sizeof(atlas), rects) ||
        !csb_v22_fmtowns_estimate_detail_atlas(atlas, sizeof(atlas), rects,
            detail, sizeof(detail)) ||
        !csb_v22_scene_snapshot_build_with_doors(read_square,
            csb_v22_door_vertical_from_dungeon, &dungeon, level, x, y, dir,
            &snapshot) ||
        !csb_v22_scene_mesh_build(&snapshot, &mesh)) goto done;
    for (int q = 0; q < mesh.quad_count; ++q) {
        CSB_V22_MeshQuad *quad = &mesh.quads[q];
        const CSB_V22_SnapshotCell *cell = &snapshot.cells[quad->source_square];
        quad->door_set = read_set(&dungeon, level, cell->map_x, cell->map_y);
    }
    if (!csb_v22_draw_packet_build(&mesh, rects, &source) ||
        !csb_v22_wide_cells_build(read_square, &dungeon, level, x, y, dir, 32, 9,
            &cells) ||
        !csb_v22_wide_mesh_build(&cells, level, dir, csb_v22_door_vertical_from_dungeon,
            read_set, &dungeon, &wide_mesh) ||
        !csb_v22_wide_draw_packet_build(&wide_mesh, rects, &wide)) goto done;
    if (!SDL_Init(SDL_INIT_VIDEO)) { result = 77; goto done; }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    window = SDL_CreateWindow("CSB wide packet", W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(context = SDL_GL_CreateContext(window))) { result = 77; goto done; }
    for (size_t i = 0; i < CSB_V22_ENV_FLOATS; ++i) env[i] = 0.5f;
    if (!csb_v22_gl_renderer_create(&renderer, W, H, atlas, sizeof(atlas),
            detail, sizeof(detail), env, CSB_V22_ENV_FLOATS) ||
        !csb_v22_gl_frame_bridge_projection(W, H, projection) ||
        !csb_v22_gl_renderer_draw(&renderer, &source, projection, a, sizeof(a), W*4))
        goto done;
    if (!check_material_reuse(&renderer,&source,atlas,detail,env,projection,
            W,H,a,b)) goto done;
    if (!check_horizontal_camera_translation(&renderer,rects,projection,a,b,W,H))
        goto done;
    if (!check_field_minification(&wide,atlas,detail,env,graphics,gs,
            (const uint8_t (*)[3])palette)) goto done;
    if (!check_field_extinction(&renderer,&wide,graphics,gs,
            (const uint8_t (*)[3])palette,projection,a,b,W,H)) goto done;
    if (!check_planar_source_decal(&renderer,rects,graphics,gs,
            (const uint8_t (*)[3])palette,projection,W,H)) goto done;
    if (!check_reflected_ceiling_filter(&renderer,rects,projection,W,H)) goto done;
    if (!check_creature_eye_focus(&renderer,&wide,(const uint8_t (*)[3])palette,
            projection,a,b,W,H,3,0,0) ||
        !check_creature_eye_focus(&renderer,&wide,(const uint8_t (*)[3])palette,
            projection,a,b,W,H,3,1,0) ||
        !check_creature_eye_focus(&renderer,&wide,(const uint8_t (*)[3])palette,
            projection,a,b,W,H,24,0,0) ||
        !check_creature_eye_focus(&renderer,&wide,(const uint8_t (*)[3])palette,
            projection,a,b,W,H,24,0,1) ||
        !check_creature_eye_focus(&renderer,&wide,(const uint8_t (*)[3])palette,
            projection,a,b,W,H,24,1,0)) goto done;
    /* The source RGB6 row is unchanged here. Isolate the Modern
     * specular response, then restore the default for the equivalence test. */
    if (!csb_v22_gl_renderer_set_source_specular_light(&renderer, 0.0f) ||
        !csb_v22_gl_renderer_draw(&renderer, &source, projection, b, sizeof(b), W*4))
        goto done;
    changed = 0;
    for (size_t i = 0; i < sizeof(a); ++i) changed |= a[i] != b[i];
    if (!changed ||
        csb_v22_gl_renderer_set_source_specular_light(&renderer, -0.1f) ||
        csb_v22_gl_renderer_set_source_specular_light(&renderer, 1.1f) ||
        !csb_v22_gl_renderer_set_source_specular_light(&renderer, 1.0f))
        goto done;
    /* Ambient scattering follows source illumination independently of
     * specular and local torch scattering. */
    if (!csb_v22_gl_renderer_set_atmosphere(&renderer,0.045f) ||
        !csb_v22_gl_renderer_set_source_fog_light(&renderer,1.0f) ||
        !csb_v22_gl_renderer_draw(&renderer,&source,projection,a,sizeof(a),W*4) ||
        !csb_v22_gl_renderer_set_source_fog_light(&renderer,0.0f) ||
        !csb_v22_gl_renderer_draw(&renderer,&source,projection,b,sizeof(b),W*4))
        goto done;
    changed=0;
    for (size_t i=0;i<sizeof(a);++i) changed |= a[i]!=b[i];
    if (!changed || csb_v22_gl_renderer_set_source_fog_light(&renderer,-0.1f) ||
        csb_v22_gl_renderer_set_source_fog_light(&renderer,1.1f) ||
        !csb_v22_gl_renderer_set_source_fog_light(&renderer,1.0f) ||
        !csb_v22_gl_renderer_set_atmosphere(&renderer,0.0f) ||
        !csb_v22_gl_renderer_draw(&renderer,&source,projection,a,sizeof(a),W*4)) goto done;
    changed = 0;
    /* Identical source geometry through the wide API must be byte-exact. */
    memcpy(wide.vertices, source.vertices, (size_t)source.vertex_count *
        CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float));
    memcpy(wide.walls, source.walls, (size_t)source.wall_count * sizeof(source.walls[0]));
    wide.vertex_count = source.vertex_count;
    wide.wall_count = source.wall_count;
    if (!csb_v22_gl_renderer_draw_wide(&renderer, &wide, projection, b, sizeof(b), W*4) ||
        memcmp(a, b, sizeof(a)) != 0) goto done;
    csb_v22_gl_renderer_destroy(&renderer);
    if (!csb_v22_wide_draw_packet_build(&wide_mesh, rects, &wide) ||
        !csb_v22_gl_renderer_create(&renderer, WW, WH, atlas, sizeof(atlas),
            detail, sizeof(detail), env, CSB_V22_ENV_FLOATS) ||
        !csb_v22_gl_frame_bridge_projection(WW, WH, projection) ||
        !csb_v22_gl_renderer_draw_wide(&renderer, &wide, projection,
            panoramic, sizeof(panoramic), WW*4)) goto done;
    for (size_t i = 4; i < sizeof(panoramic); i += 4)
        changed |= memcmp(panoramic, panoramic+i, 4) != 0;
    if (!changed) goto done;
    /* Camera occlusion may remove only geometry that is actually hidden.
     * Compare complete GPU output, including shadows and post processing,
     * against the unculled source-derived packet at all four headings. */
    for (dir = 0; dir < 4; ++dir) {
        int level_index = dir & 1;
        int px = level_index ? 2 : 8, py = level_index ? 10 : 15;
        level = level_index ? 1 : 0;
        if (!csb_v22_wide_cells_build(read_square, &dungeon, level, px, py,
                dir, WW, WH, &cells) ||
            !csb_v22_wide_mesh_build(&cells, level, dir,
                csb_v22_door_vertical_from_dungeon, read_set, &dungeon, &wide_mesh) ||
            !csb_v22_wide_draw_packet_build(&wide_mesh, rects, &wide) ||
            !csb_v22_wide_visible_packet_build(&cells, &wide_mesh, rects, &visible) ||
            !csb_v22_gl_renderer_draw_wide(&renderer, &wide, projection,
                panoramic, sizeof(panoramic), WW*4) ||
            !csb_v22_gl_renderer_draw_wide(&renderer, &visible, projection,
                culled, sizeof(culled), WW*4) ||
            memcmp(panoramic, culled, sizeof(culled)) != 0) {
            fprintf(stderr, "Wide GPU visibility mismatch at heading %d\n", dir);
            goto done;
        }
        omitted_vertices += wide.vertex_count - visible.vertex_count;
    }
    if (omitted_vertices <= 0) goto done;
    printf("F31 wide visibility: four GPU frames exact; omitted=%d vertices\n",
           omitted_vertices);
    /* A corridor pose with a visible extra lateral cell in F31. */
    if (!csb_v22_wide_cells_build(read_square, &dungeon, 0, 11, 5, 1, WW, WH,
            &cells) ||
        !csb_v22_wide_mesh_build(&cells, 0, 1,
            csb_v22_door_vertical_from_dungeon, read_set, &dungeon, &wide_mesh) ||
        !csb_v22_wide_visible_packet_build(&cells, &wide_mesh, rects, &visible) ||
        !check_off_center_actor(&renderer, &visible, &cells, 1, projection,
            graphics, gs, (const uint8_t (*)[3])palette, panoramic, culled,
            WW, WH)) goto done;
    if (!check_temporal_precision(&wide,atlas,detail,env)) goto done;
    printf("F31 wide GPU: source-exact %d vertices; panoramic %d vertices, %d walls\n",
           source.vertex_count, wide.vertex_count, wide.wall_count);
    result = 0;
done:
    csb_v22_gl_renderer_destroy(&renderer);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    free(graphics); free(exe);
    return result;
}

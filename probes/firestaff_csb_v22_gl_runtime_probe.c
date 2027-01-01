/* Focused original-media smoke test for the reusable CSB V2.2 GL renderer.
 * This is a separate GPU viewport, not an M11 gameplay integration. */
#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>

#include "csb_v1_boot.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v22_draw_packet.h"
#include "csb_v22_actor_packet.h"
#include "csb_v22_sword.h"
#include "csb_v22_corbum.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_fmtowns_f0093_viewport_palette.h"
#include "csb_v1_inscription_presentation.h"
#include "csb_v22_fmtowns_mummy_material.h"
#include "csb_v22_gl_renderer.h"
#include "csb_v22_gl_viewport.h"
#include "csb_v22_source_horizontal.h"
#include "csb_v22_gl_session.h"
#include "csb_v22_gl_frame_bridge.h"
#include "csb_v22_source_projection.h"
#include "csb_v22_viewport_composite.h"
#include "csb_v22_live_material_f31.h"
#include "csb_v22_live_scene_pc34.h"
#include "csb_v22_source_environment.h"
#include "csb_v22_mummy_mesh.h"
#include "csb_v22_shared_creature.h"
#include "csb_v22_tripo_golem.h"
#include "csb_v22_bob_creature.h"
#include "csb_v22_creature_motion.h"
#include "csb_v22_mummy_aspect_pc34.h"
#include "csb_v22_scene_things_pc34.h"
#include "csb_v22_scene_cell.h"

#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The source pose includes the centered D1 down stair. Its fitted bands
 * and flanks add seven source-facing quads to the former 79-quad scene. */
enum { WIDTH = 640, HEIGHT = 400, PROBE_SCENE_QUADS = 86 };

/* Count actual submitted primitives so a visible raster quad cannot satisfy
 * the fixed-item flight mesh regression. */
static int viewport_primitive_count(CSB_V22_GLViewport *viewport,
    const CSB_V1_BootProfile *profile, const CSB_V1_RuntimeProfile *runtime,
    const uint8_t palette[16][3], const float projection[16],
    uint8_t *frame, size_t bytes, int *quads, GLuint *count)
{
    GLuint query = 0;
    glGenQueries(1, &query);
    if (!query) return 0;
    glBeginQuery(GL_PRIMITIVES_GENERATED, query);
    int ok = csb_v22_gl_viewport_draw(viewport, profile, runtime, palette,
                                     projection, frame, bytes, WIDTH * 4, quads);
    glEndQuery(GL_PRIMITIVES_GENERATED);
    glGetQueryObjectuiv(query, GL_QUERY_RESULT, count);
    glDeleteQueries(1, &query);
    return ok;
}

/* Compare the real source viewport rendered through the shared session
 * with the existing CPU readback and SDL's OpenGL texture consumer. */
static int check_shared_output(CSB_V1_BootProfile *profile,
    CSB_V1_RuntimeProfile *runtime, const uint8_t palette[16][3], int W, int H)
{
    CSB_V22_GLSession session = {0};
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    SDL_Texture *texture = NULL;
    SDL_Surface *surface = NULL, *converted = NULL;
    SDL_PropertiesID props = 0;
    uint8_t *cpu = malloc(W * H * 4u), *gpu = malloc(W * H * 4u);
    float projection[16];
    unsigned int name;
    GLuint sentinel = 0;
    GLint active = 0, binding = 0, after = 0;
    SDL_GLContext host_context = NULL;
    int quads = 0, ok = 0, differences = 0;
    if (!cpu || !gpu) goto done;
    if (!(window = SDL_CreateWindow("CSB shared output test", W, H, SDL_WINDOW_HIDDEN)) ||
        !(renderer = SDL_CreateRenderer(window, "opengl"))) {
        ok = 77;
        goto done;
    }
    if (!SDL_RenderClear(renderer) || !SDL_FlushRenderer(renderer) ||
        SDL_GL_GetCurrentWindow() != window || !SDL_GL_GetCurrentContext()) goto done;
    host_context = SDL_GL_GetCurrentContext();
    glGetIntegerv(GL_ACTIVE_TEXTURE, &active);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &binding);
    glGenTextures(1, &sentinel);
    glBindTexture(GL_TEXTURE_2D, sentinel);
    int opened = csb_v22_gl_session_open_shared(&session, W, H, profile, palette);
    if (!opened || !csb_v22_gl_session_shared_supported(&session) ||
        !csb_v22_gl_frame_bridge_projection(W, H, projection) ||
        !csb_v22_gl_session_draw_transient(&session, profile, runtime, palette,
                                           projection, cpu, W * H * 4u, W * 4, &quads) ||
        !(name = csb_v22_gl_session_draw_shared(&session, profile, runtime, palette,
                                               projection, &quads)) ||
        !csb_v22_gl_session_read_shared(&session, gpu, W * H * 4u) ||
        memcmp(cpu, gpu, W * H * 4u)) goto done;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &after);
    if (SDL_GL_GetCurrentContext() != host_context || after != (GLint)sentinel) goto done;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &after);
    if (after != active) goto done;
    /* Force the original D0C open teleporter. Shared output must reject
     * the CPU-only post overlay and the CPU session must still draw it. */
    {
        CSB_V1_DungeonData *dungeon = runtime->dungeon_handle;
        int level = runtime->current_level;
        int offset = dungeon->level_offsets[level] +
            runtime->party_x * dungeon->level_heights[level] + runtime->party_y;
        if (offset < 0 || offset >= dungeon->raw_size) goto done;
        uint8_t original = dungeon->raw_data[offset];
        dungeon->raw_data[offset] = 0xacu;
        unsigned int rejected = csb_v22_gl_session_draw_shared(
            &session, profile, runtime, palette, projection, &quads);
        int fallback = csb_v22_gl_session_draw_transient(&session, profile, runtime,
            palette, projection, gpu, W * H * 4u, W * 4, &quads);
        dungeon->raw_data[offset] = original;
        if (rejected || !fallback || !memcmp(cpu, gpu, W * H * 4u)) goto done;
        name = csb_v22_gl_session_draw_shared(&session, profile, runtime,
                                               palette, projection, &quads);
        if (!name) goto done;
    }
    props = SDL_CreateProperties();
    if (!props ||
        !SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER, SDL_PIXELFORMAT_RGBA32) ||
        !SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_ACCESS_NUMBER, SDL_TEXTUREACCESS_STATIC) ||
        !SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER, W) ||
        !SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER, H) ||
        !SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_OPENGL_TEXTURE_NUMBER, name) ||
        !(texture = SDL_CreateTextureWithProperties(renderer, props)) ||
        !SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_NONE) ||
        !SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST) ||
        !SDL_RenderClear(renderer) || !SDL_RenderTexture(renderer, texture, NULL, NULL) ||
        !SDL_FlushRenderer(renderer) || !(surface = SDL_RenderReadPixels(renderer, NULL)) ||
        !(converted = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32)) ||
        converted->w != W || converted->h != H) goto done;
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W * 4; ++x)
            differences += ((uint8_t *)converted->pixels)[y * converted->pitch + x] != cpu[y * W * 4 + x];
    printf("CSB shared output: source viewport and SDL texture differing bytes=%d/%d\n",
           differences, W * H * 4);
    ok = differences == 0;
done:
    if (converted) SDL_DestroySurface(converted);
    if (surface) SDL_DestroySurface(surface);
    if (texture) SDL_DestroyTexture(texture);
    if (props) SDL_DestroyProperties(props);
    csb_v22_gl_session_close(&session);
    if (sentinel) {
        glBindTexture(GL_TEXTURE_2D, (GLuint)binding);
        glDeleteTextures(1, &sentinel);
    }
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    free(cpu); free(gpu);
    return ok;
}

static int square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(
        (const CSB_V1_DungeonData *)context, level, x, y);
}

static uint8_t *read_bounded(const char *path, size_t *size)
{
    FILE *file;
    long length;
    uint8_t *bytes;
    if (!path || !size || !(file = fopen(path, "rb"))) return NULL;
    if (fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) <= 0 || length > 16 * 1024 * 1024 ||
        fseek(file, 0, SEEK_SET) != 0 ||
        !(bytes = (uint8_t *)malloc((size_t)length))) {
        fclose(file);
        return NULL;
    }
    if (fread(bytes, 1, (size_t)length, file) != (size_t)length) {
        free(bytes); fclose(file); return NULL;
    }
    fclose(file);
    *size = (size_t)length;
    return bytes;
}

static int build_packet(const CSB_V1_RuntimeProfile *runtime,
                        const CSB_V22_LiveMaterialF31 *material,
                        CSB_V22_DrawPacket *packet, int *quads)
{
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_SceneMesh mesh;
    if (!csb_v22_live_scene_build_pc34(runtime, &snapshot, &mesh) ||
        !csb_v22_draw_packet_build(&mesh, material->rects, packet)) return 0;
    *quads = csb_v22_scene_mesh_source_quad_count(&mesh);
    return 1;
}

/* Move from a point source to a finite flame while holding the F31
 * receiver and original masks fixed. Disable body shadows so only the
 * door mask can change the illumination. */
static int check_door_penumbra(CSB_V22_GLRenderer *renderer,
    CSB_V22_DrawPacket *packet, const CSB_V22_LiveMaterialF31 *material,
    const CSB_V22_GLActorDraw *light, const float projection[16],
    uint8_t *hard, uint8_t *soft, size_t size)
{
    int ok = 0;
    uint8_t *clear = malloc(size), *solid = malloc(size);
    packet->wall_count = 0;
    if (!clear || !solid ||
        !csb_v22_gl_renderer_set_torch_actor_shadows(renderer, 0) ||
        !csb_v22_gl_renderer_set_torch_shadow_radius(renderer, 0) ||
        !csb_v22_gl_renderer_draw_with_actors(renderer, packet, light,
            1, projection, clear, size, WIDTH*4)) goto done;
    packet->wall_count = 1;
    packet->walls[0] = (CSB_V22_DrawWall){
        .x0 = -100, .x1 = 100, .z0 = -1.25f, .z1 = -1.25f,
        .bottom = -100, .top = 100};
    if (!csb_v22_gl_renderer_draw_with_actors(renderer, packet, light,
            1, projection, solid, size, WIDTH*4)) goto done;
    for (int damaged = 0; damaged <= 1; ++damaged) {
        const CSB_V22_AtlasRect *rect = &material->rects[damaged ?
            CSB_V22_F31_DOOR_DESTROYED_D1C_SET0 : CSB_V22_F31_DOOR_D1C_SET0];
        size_t lighter = 0, darker = 0;
        packet->walls[0] = (CSB_V22_DrawWall){
            -0.5f, -1.25f, 0.5f, -1.25f, 0, 1, 1,
            rect->u0, rect->v0, rect->u1, rect->v1};
        if (!csb_v22_gl_renderer_set_torch_shadow_radius(renderer, 0) ||
            !csb_v22_gl_renderer_draw_with_actors(renderer, packet, light,
                1, projection, hard, size, WIDTH*4) ||
            !csb_v22_gl_renderer_set_torch_shadow_radius(renderer, 0.04f) ||
            !csb_v22_gl_renderer_draw_with_actors(renderer, packet, light,
                1, projection, soft, size, WIDTH*4)) goto done;
        for (size_t i = 0; i < size; i += 4) {
            /* A genuine penumbra is between the solid and unobstructed
             * references. A shifted binary edge cannot pass this check. */
            if (soft[i] > solid[i] + 2 && soft[i] + 2 < clear[i]) {
                lighter += hard[i] == solid[i];
                darker += hard[i] == clear[i];
            }
        }
        printf("CSB G248 door penumbra damaged=%d lighter=%zu darker=%zu\n",
               damaged, lighter, darker);
        if (lighter < 20 || darker < 20) goto done;
    }
    ok = 1;
done:
    free(clear);
    free(solid);
    return csb_v22_gl_renderer_set_torch_actor_shadows(renderer, 1) && ok;
}

/* Rotate one real source panel into an oblique close-up. The only
 * difference between the two draws is the Modern edge geometry. */
static int check_door_section(
    CSB_V22_GLRenderer *renderer, const CSB_V1_RuntimeProfile *runtime,
    const CSB_V22_LiveMaterialF31 *material, const float projection[16],
    uint8_t *first, uint8_t *second, size_t output_size)
{
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_SceneMesh source, section = {0};
    CSB_V22_DrawPacket *packet = malloc(sizeof(*packet));
    float center[3] = {0}, normal[3] = {0};
    int square = -1, q, v, ok = 0;
    size_t changed = 0;
    if (!packet || !csb_v22_live_scene_build_pc34(runtime, &snapshot, &source))
        goto done;
    for (q = 0; q < source.quad_count; ++q) {
        const CSB_V22_MeshQuad *face = &source.quads[q];
        if ((face->surface == CSB_V22_MESH_DOOR ||
             face->surface == CSB_V22_MESH_DOOR_DESTROYED) &&
            face->door_shadow_skip == 0) {
            square = face->source_square;
            memcpy(normal, face->normal, sizeof(normal));
            for (v = 0; v < 4; ++v) {
                center[0] += face->vertices[v].x * 0.25f;
                center[1] += face->vertices[v].y * 0.25f;
                center[2] += face->vertices[v].z * 0.25f;
            }
            break;
        }
    }
    if (square < 0) goto done;
    for (q = 0; q < source.quad_count; ++q) {
        const CSB_V22_MeshQuad *face = &source.quads[q];
        CSB_V22_MeshQuad *out;
        float nx, nz;
        if (face->source_square != square ||
            (face->surface != CSB_V22_MESH_DOOR &&
             face->surface != CSB_V22_MESH_DOOR_DESTROYED)) continue;
        out = &section.quads[section.quad_count++];
        *out = *face;
        nx = face->normal[0] * normal[2] - face->normal[2] * normal[0];
        nz = face->normal[0] * normal[0] + face->normal[2] * normal[2];
        out->normal[0] = 0.5f * nx + 0.8660254f * nz;
        out->normal[2] = -0.8660254f * nx + 0.5f * nz;
        for (v = 0; v < 4; ++v) {
            CSB_V22_MeshVertex *p = &out->vertices[v];
            float dx = p->x - center[0], dz = p->z - center[2];
            float x = dx * normal[2] - dz * normal[0];
            float z = dx * normal[0] + dz * normal[2];
            p->x = 0.5f * x + 0.8660254f * z;
            p->z = -2.0f - 0.8660254f * x + 0.5f * z;
            p->y += 0.5f - center[1];
        }
    }
    if (!csb_v22_draw_packet_build(&section, material->rects, packet) ||
        !csb_v22_gl_renderer_draw(renderer, packet, projection, first,
                                   output_size, WIDTH * 4)) goto done;
    {
        int kept = 0;
        for (q = 0; q < section.quad_count; ++q)
            if (section.quads[q].door_shadow_skip != 2)
                section.quads[kept++] = section.quads[q];
        section.quad_count = kept;
    }
    if (!csb_v22_draw_packet_build(&section, material->rects, packet) ||
        !csb_v22_gl_renderer_draw(renderer, packet, projection, second,
                                   output_size, WIDTH * 4)) goto done;
    for (size_t p = 0; p < output_size; p += 4)
        changed += memcmp(first + p, second + p, 3) != 0;
    if (changed < 20) goto done;
    printf("CSB oblique source door section: edge_pixels=%zu\n", changed);
    ok = 1;
done:
    free(packet);
    return ok;
}

/* Measure the 11x source aperture used on a 2160-line display.
 * Includes synchronous readback. The HUD and desktop compositor are outside
 * this measurement. */
static int bench_scene_scale(
    const CSB_V22_DrawPacket *packet, const CSB_V22_LiveMaterialF31 *material,
    const float *environment)
{
    const int width = 224 * 11, height = 136 * 11;
    const size_t bytes = (size_t)width * height * 4u;
    CSB_V22_GLRenderer renderer = {0};
    uint8_t *pixels = malloc(bytes);
    float projection[16];
    int ok = 0;
    if (!pixels ||
        !csb_v22_gl_frame_bridge_projection(width, height, projection) ||
        !csb_v22_gl_renderer_create(&renderer, width, height,
            material->albedo_rgba, sizeof(material->albedo_rgba),
            material->detail_rgba, sizeof(material->detail_rgba),
            environment, CSB_V22_ENV_FLOATS)) goto done;
    printf("CSB aperture benchmark renderer=%s\n", glGetString(GL_RENDERER));
    for (int level = 0; level < 2; ++level) {
        size_t varied = 0;
        float scale = level ? 0.70f : 1.0f;
        Uint64 start;
        if (!csb_v22_gl_renderer_set_scene_scale(&renderer, scale) ||
            !csb_v22_gl_renderer_draw(&renderer, packet, projection,
                                       pixels, bytes, width * 4)) goto done;
        start = SDL_GetTicksNS();
        for (int frame = 0; frame < 3; ++frame)
            if (!csb_v22_gl_renderer_draw(&renderer, packet, projection,
                                         pixels, bytes, width * 4)) goto done;
        double mean_ms = (double)(SDL_GetTicksNS() - start) / 3000000.0;
        for (size_t p = 4; p < bytes; p += 4)
            varied += memcmp(pixels, pixels + p, 3) != 0;
        if (varied < 1000) goto done;
        printf("CSB aperture benchmark: %dx%d scale=%.2f mean_ms=%.2f frames=3 varied=%zu\n",
               width, height, scale, mean_ms, varied);
    }
    ok = 1;
done:
    csb_v22_gl_renderer_destroy(&renderer);
    free(pixels);
    return ok;
}

static int write_capture_extent(const char *path, const uint8_t *rgba,
                                int width, int height)
{
    FILE *file;
    int y, x;
    if (!path) return 1;
    file = fopen(path, "wb");
    if (!file) return 0;
    fprintf(file, "P6\n%d %d\n255\n", width, height);
    for (y = 0; y < height; ++y) {
        for (x = 0; x < width; ++x) {
            if (fwrite(rgba + ((size_t)y * width + x) * 4u,
                       1, 3u, file) != 3u) {
                fclose(file);
                return 0;
            }
        }
    }
    return fclose(file) == 0;
}

static int write_capture(const char *path, const uint8_t *rgba)
{
    return write_capture_extent(path, rgba, WIDTH, HEIGHT);
}

/* Optional diagnostic capture of the same controlled scene at native 4K.
 * The viewport uses the currently selected materials. The caller owns
 * the OpenGL context. */
static int capture_4k(const char *path, const CSB_V1_BootProfile *profile,
                           CSB_V1_RuntimeProfile *runtime,
                           const uint8_t palette[16][3])
{
    const int width = 3840, height = 2160;
    const size_t size = (size_t)width * height * 4u;
    CSB_V22_GLViewport viewport = {0};
    uint8_t *pixels = malloc(size);
    float projection[16];
    int quads = 0, ok = 0;
    if (pixels && csb_v22_gl_frame_bridge_projection(width, height, projection) &&
        csb_v22_gl_viewport_open(&viewport, width, height, profile, palette) &&
        csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            palette, projection, pixels, size, width * 4, &quads))
        ok = write_capture_extent(path, pixels, width, height);
    csb_v22_gl_viewport_close(&viewport);
    free(pixels);
    return ok;
}

/* A mirrored U coordinate and mirrored tangent-space X describe the
 * same world-space normal. Exercise the actual scene shader in both cases. */
static int check_mirrored_normal(
    CSB_V22_GLRenderer *renderer, const CSB_V22_LiveMaterialF31 *material,
    const float projection[16], const float *environment,
    uint8_t *first, uint8_t *second, size_t output_size)
{
    /* Keep both UV orientations in the unused bottom atlas rows. The
     * source door rectangles override the test normals with their materials. */
    static const float corners[6][5] = {
        {-0.6f, 0.0f, -2.0f, 0.42f, 0.98f},
        { 0.6f, 0.0f, -2.0f, 0.58f, 0.98f},
        { 0.6f, 1.0f, -2.0f, 0.58f, 0.93f},
        {-0.6f, 0.0f, -2.0f, 0.42f, 0.98f},
        { 0.6f, 1.0f, -2.0f, 0.58f, 0.93f},
        {-0.6f, 1.0f, -2.0f, 0.42f, 0.93f}
    };
    CSB_V22_DrawPacket *packet = calloc(1, sizeof(*packet));
    uint8_t *albedo = malloc(CSB_V22_F31_ATLAS_RGBA_BYTES);
    uint8_t *detail = malloc(CSB_V22_F31_ATLAS_RGBA_BYTES);
    size_t i;
    int pass, vertex, ok = 0, max_error = 0;
    if (!packet || !albedo || !detail) goto done;
    packet->vertex_count = 6;
    for (vertex = 0; vertex < 6; ++vertex) {
        float *out = packet->vertices + vertex * CSB_V22_DRAW_VERTEX_FLOATS;
        memcpy(out, corners[vertex], 5 * sizeof(float));
        out[7] = 1.0f;
    }
    memset(albedo, 160, CSB_V22_F31_ATLAS_RGBA_BYTES);
    for (i = 3; i < CSB_V22_F31_ATLAS_RGBA_BYTES; i += 4) albedo[i] = 255;
    for (pass = 0; pass < 2; ++pass) {
        for (i = 0; i < CSB_V22_F31_ATLAS_RGBA_BYTES; i += 4) {
            detail[i] = pass ? 35 : 220;
            detail[i + 1] = 128;
            detail[i + 2] = 220;
            detail[i + 3] = 128;
        }
        if (pass)
            for (vertex = 0; vertex < 6; ++vertex) {
                float *out = packet->vertices +
                    vertex * CSB_V22_DRAW_VERTEX_FLOATS;
                out[3] = 1.0f - out[3];
            }
        if (!csb_v22_gl_renderer_update_materials(
                renderer, albedo, CSB_V22_F31_ATLAS_RGBA_BYTES,
                detail, CSB_V22_F31_ATLAS_RGBA_BYTES,
                environment, CSB_V22_ENV_FLOATS) ||
            !csb_v22_gl_renderer_draw(renderer, packet, projection,
                pass ? second : first, output_size, WIDTH * 4)) goto restore;
    }
    for (i = 0; i < output_size; ++i) {
        int error = abs((int)first[i] - (int)second[i]);
        if (error > max_error) max_error = error;
    }
    ok = max_error <= 2;
    printf("CSB mirrored tangent normal: max channel error=%d\n", max_error);
restore:
    if (!csb_v22_gl_renderer_update_materials(
            renderer, material->albedo_rgba, sizeof(material->albedo_rgba),
            material->detail_rgba, sizeof(material->detail_rgba),
            environment, CSB_V22_ENV_FLOATS)) ok = 0;
done:
    free(detail);
    free(albedo);
    free(packet);
    return ok;
}

static int compare_milliseconds(const void *left, const void *right)
{
    double a = *(const double *)left;
    double b = *(const double *)right;
    return (a > b) - (a < b);
}

/* Optional large-output test using the same original-media scene. Render
 * at half scene resolution to bound the cost while retaining 7680 x 2160
 * display output. This is separate from the small default smoke test. */
/* Opt-in output benchmark. The synchronous readback makes each sample
 * include GPU completion and, in readback mode, CPU transfer. HUD and
 * window presentation are outside this measurement. Large allocations are
 * deliberately not in CI. */
/* Exercise the actual Modern viewport, including bundled PBR/HDR assets
 * when available. This excludes SDL HUD composition and window presentation. */
static int bench_live_extent(const CSB_V1_BootProfile *profile,
    CSB_V1_RuntimeProfile *runtime, const uint8_t palette[16][3],
    int width, int height)
{
    CSB_V22_GLViewport viewport = {0};
    float projection[16];
    static const float scales[] = {1.0f, 0.85f, 0.70f, 0.55f};
    int ok = 0, quads = 0, found = 0;
    if (!csb_v22_gl_frame_bridge_projection(width, height, projection) ||
        !csb_v22_gl_viewport_open_scaled(&viewport, width, height, 0.70f,
                                          profile, palette) ||
        !csb_v22_gl_viewport_set_temporal_aa(&viewport, 1) ||
        !csb_v22_gl_viewport_set_motion_blur(&viewport, 0.15f)) goto done;
    /* The original map-0 square is valid for both aspect ratios and has
     * no unresolved groups. Use the same pose for comparable samples. */
    runtime->current_level = 0;
    runtime->party_x = 5; runtime->party_y = 4; runtime->party_dir = 1;
    found = !!csb_v22_gl_viewport_draw_wide_contents_shared(
        &viewport, profile, runtime, palette, projection, &quads);
    if (!found) goto done;
    printf("CSB live viewport benchmark renderer=%s pose=0:(%d,%d) dir=%d\n",
           glGetString(GL_RENDERER), runtime->party_x, runtime->party_y,
           runtime->party_dir);
    for (unsigned level = 0; level < sizeof(scales)/sizeof(scales[0]); ++level) {
        double samples[5];
        if (!csb_v22_gl_viewport_set_scene_scale(&viewport, scales[level]))
            goto done;
        for (int warm = 0; warm < 2; ++warm)
            if (!csb_v22_gl_viewport_draw_wide_contents_shared(&viewport,
                    profile, runtime, palette, projection, &quads)) goto done;
        glFinish();
        for (int frame = 0; frame < 5; ++frame) {
            Uint64 start = SDL_GetTicksNS();
            if (!csb_v22_gl_viewport_draw_wide_contents_shared(&viewport,
                    profile, runtime, palette, projection, &quads)) goto done;
            glFinish();
            samples[frame] = (double)(SDL_GetTicksNS() - start) / 1000000.0;
        }
        for (int i = 1; i < 5; ++i) {
            double value = samples[i];
            int j = i;
            while (j > 0 && samples[j - 1] > value) {
                samples[j] = samples[j - 1];
                --j;
            }
            samples[j] = value;
        }
        printf("CSB live viewport: %dx%d scale=%.2f median_ms=%.2f "
               "max_ms=%.2f frames=5 quads=%d\n",
               width, height, scales[level], samples[2], samples[4], quads);
    }
    ok = 1;
done:
    csb_v22_gl_viewport_close(&viewport);
    return ok;
}

static int bench_output_extent(const CSB_V22_DrawPacket *packet,
    const CSB_V22_LiveMaterialF31 *material, const float *environment,
    int width, int height, int shared)
{
    CSB_V22_GLRenderer renderer = {0};
    size_t bytes = (size_t)width * height * 4u;
    uint8_t *pixels = shared ? NULL : malloc(bytes);
    float projection[16];
    int ok = 0;
    if ((!shared && !pixels) ||
        !csb_v22_gl_frame_bridge_projection(width, height, projection) ||
        !csb_v22_gl_renderer_create_scaled(&renderer, width, height, 0.70f,
            material->albedo_rgba, sizeof(material->albedo_rgba),
            material->detail_rgba, sizeof(material->detail_rgba),
            environment, CSB_V22_ENV_FLOATS) ||
        !csb_v22_gl_renderer_set_temporal_aa(&renderer, 1) ||
        !csb_v22_gl_renderer_set_motion_blur(&renderer, 0.15f) ||
        !csb_v22_gl_renderer_set_depth_of_field(&renderer, 0.65f)) goto done;
    if (shared && !csb_v22_gl_renderer_shared_output(&renderer, 1)) goto done;
    printf("CSB output benchmark renderer=%s\n", glGetString(GL_RENDERER));
    for (int level = 0; level < 2; ++level) {
        float scale = level ? 0.70f : 1.0f;
        double samples[5];
        if (!csb_v22_gl_renderer_set_scene_scale(&renderer, scale) ||
            !csb_v22_gl_renderer_draw(&renderer, packet, projection,
                                       pixels, shared ? 0 : bytes, width * 4)) goto done;
        /* Prime temporal history before timing steady-state frames. */
        if (!csb_v22_gl_renderer_draw(&renderer, packet, projection,
                                       pixels, shared ? 0 : bytes, width * 4)) goto done;
        glFinish();
        for (int frame = 0; frame < 5; ++frame) {
            Uint64 start = SDL_GetTicksNS();
            if (!csb_v22_gl_renderer_draw(&renderer, packet, projection,
                                           pixels, shared ? 0 : bytes, width * 4)) goto done;
            glFinish();
            samples[frame] = (double)(SDL_GetTicksNS() - start) / 1000000.0;
        }
        for (int i = 1; i < 5; ++i) {
            double value = samples[i];
            int j = i;
            while (j > 0 && samples[j - 1] > value) {
                samples[j] = samples[j - 1];
                --j;
            }
            samples[j] = value;
        }
        printf("CSB output benchmark: %dx%d scale=%.2f median_ms=%.2f "
               "max_ms=%.2f frames=5 readback=%s temporal=on\n",
               width, height, scale, samples[2], samples[4], shared ? "no" : "yes");
    }
    ok = 1;
done:
    csb_v22_gl_renderer_destroy(&renderer);
    free(pixels);
    return ok;
}

/* Time complete shared-output frames with motion. A stationary camera
 * isolates actor movement. The pan moves the whole view, including the
 * actors, 112 pixels per frame so 0.15 blur reaches its 2160p cap. */
static int bench_motion_extent(const CSB_V22_DrawPacket *packet,
    const CSB_V22_LiveMaterialF31 *material, const float *environment,
    int width, const CSB_V22_MummyMesh *mesh, CSB_V22_GLActorDraw subject,
    CSB_V22_ActorPacket *poses)
{
    enum { HEIGHT_PX = 2160, ACTORS = 3, FRAMES = 9 };
    CSB_V22_GLRenderer renderer = {0};
    CSB_V22_GLActorDraw actors[2][ACTORS];
    float projection[16], pan[2][16];
    int ok = 0;
    if (!csb_v22_gl_frame_bridge_projection(width, HEIGHT_PX, projection)) return 0;
    for (int side = 0; side < 2; ++side) {
        float sign = side ? 1.0f : -1.0f;
        memcpy(pan[side], projection, sizeof(projection));
        for (int k = 0; k < 16; k += 4)
            pan[side][k] += sign * (112.0f / width) * projection[k+3];
        for (int i = 0; i < ACTORS; ++i) {
            CSB_V22_ActorPacket *pose = poses + side * ACTORS + i;
            if (!csb_v22_actor_packet_from_mummy(mesh,
                    (i-1)*0.625f + sign/32.0f, -0.5f, pose)) return 0;
            actors[side][i] = subject;
            actors[side][i].packet = pose;
            actors[side][i].actor_key = i + 1u;
        }
    }
    if (!csb_v22_gl_renderer_create(&renderer, width, HEIGHT_PX,
            material->albedo_rgba, sizeof(material->albedo_rgba),
            material->detail_rgba, sizeof(material->detail_rgba),
            environment, CSB_V22_ENV_FLOATS) ||
        !csb_v22_gl_renderer_set_temporal_aa(&renderer, 1) ||
        !csb_v22_gl_renderer_set_motion_blur(&renderer, 0.15f) ||
        !csb_v22_gl_renderer_shared_output(&renderer, 1)) goto done;
    printf("CSB G624 shared motion renderer=%s\n", glGetString(GL_RENDERER));
    for (int level = 0; level < 2; ++level) {
        float scale = level ? 0.70f : 1.0f;
        if (!csb_v22_gl_renderer_set_scene_scale(&renderer, scale)) goto done;
        for (int camera = 0; camera < 2; ++camera) {
            double samples[FRAMES];
            if (!csb_v22_gl_renderer_reset_temporal_aa(&renderer)) goto done;
            for (int frame = 0; frame < FRAMES + 3; ++frame) {
                int side = frame & 1;
                Uint64 start = SDL_GetTicksNS();
                if (!csb_v22_gl_renderer_draw_with_actors(&renderer, packet,
                        actors[camera ? 0 : side], ACTORS,
                        camera ? pan[side] : projection, NULL, 0, 0)) goto done;
                glFinish();
                if (frame >= 3)
                    samples[frame-3] = (double)(SDL_GetTicksNS()-start) / 1000000.0;
            }
            qsort(samples, FRAMES, sizeof(*samples), compare_milliseconds);
            printf("CSB G624 shared motion %dx%d scale=%.2f mode=%s "
                   "median_ms=%.3f max_ms=%.3f frames=%d readback=no\n",
                   width, HEIGHT_PX, scale, camera ? "pan" : "actors",
                   samples[FRAMES/2], samples[FRAMES-1], FRAMES);
        }
    }
    ok = 1;
done:
    csb_v22_gl_renderer_destroy(&renderer);
    return ok;
}

static int check_wide_extent(const CSB_V22_DrawPacket *packet,
    const CSB_V22_LiveMaterialF31 *material, const float *environment)
{
    const int width = 7680, height = 2160, stride = width * 4;
    const size_t size = (size_t)stride * height;
    CSB_V22_GLRenderer renderer = {0};
    uint8_t *pixels = (uint8_t *)malloc(size + 16);
    float projection[16];
    int ok = pixels && csb_v22_gl_frame_bridge_projection(width, height, projection) &&
        csb_v22_gl_renderer_create_scaled(&renderer, width, height, 0.5f,
            material->albedo_rgba, sizeof(material->albedo_rgba),
            material->detail_rgba, sizeof(material->detail_rgba),
            environment, CSB_V22_ENV_FLOATS);
    if (ok) {
        size_t distinct = 0;
        memset(pixels, 0x5a, size + 16);
        ok = csb_v22_gl_renderer_draw(&renderer, packet, projection, pixels, size, stride);
        for (size_t i = 4; i < size; i += 4)
            distinct += memcmp(pixels, pixels + i, 3) != 0;
        for (size_t i = size; i < size + 16; ++i) ok &= pixels[i] == 0x5a;
        ok &= distinct > 100;
    }
    csb_v22_gl_renderer_destroy(&renderer);
    free(pixels);
    if (ok) puts("CSB original scene: 7680x2160 output at 0.5 scene scale, readback bounded");
    return ok;
}

/* Use the original-media scene as a controlled reflector. Removing its
 * vertical quads isolates reflected scene geometry on otherwise identical
 * visible floor pixels. No water is added to the live scene. */
static int check_planar_reflection(CSB_V22_GLRenderer *renderer,
    const CSB_V22_DrawPacket *packet, const float projection[16],
    uint8_t *full_off, uint8_t *full_on, uint8_t *floor_off, size_t size)
{
    CSB_V22_DrawPacket *floor = calloc(1, sizeof(*floor));
    uint8_t *floor_on = malloc(size);
    GLint active, binding, after_active, after_binding;
    GLuint sentinel = 0;
    size_t floor_pixels = 0, reflected_pixels = 0;
    int ok = 0;
    if (!floor || !floor_on) goto done;
    for (int v = 0; v + 5 < packet->vertex_count; v += 6) {
        const float *p = packet->vertices + v * CSB_V22_DRAW_VERTEX_FLOATS;
        if (fabsf(p[1]) < 0.002f && p[6] > 0.95f) {
            memcpy(floor->vertices + floor->vertex_count * CSB_V22_DRAW_VERTEX_FLOATS,
                   p, 6 * CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float));
            floor->vertex_count += 6;
        }
    }
    if (!floor->vertex_count) goto done;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &active);
    glActiveTexture(GL_TEXTURE9);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &binding);
    glGenTextures(1, &sentinel);
    glBindTexture(GL_TEXTURE_2D, sentinel);
    if (!csb_v22_gl_renderer_set_planar_reflection(renderer, 0.0f, 0.0f) ||
        csb_v22_gl_renderer_set_planar_reflection(renderer, NAN, 1.0f) ||
        csb_v22_gl_renderer_set_planar_reflection(renderer, 0.0f, 1.01f) ||
        !csb_v22_gl_renderer_draw(renderer, packet, projection, full_off, size, WIDTH*4) ||
        !csb_v22_gl_renderer_draw(renderer, floor, projection, floor_off, size, WIDTH*4) ||
        !csb_v22_gl_renderer_set_planar_reflection(renderer, 0.0f, 1.0f) ||
        !csb_v22_gl_renderer_draw(renderer, packet, projection, full_on, size, WIDTH*4) ||
        !csb_v22_gl_renderer_draw(renderer, floor, projection, floor_on, size, WIDTH*4))
        goto restore;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &after_active);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &after_binding);
    if (after_active != GL_TEXTURE9 || (GLuint)after_binding != sentinel ||
        glGetError() != GL_NO_ERROR) goto restore;
    for (size_t p = 0; p < size; p += 4) {
        if (memcmp(full_off+p, floor_off+p, 3) == 0 &&
            memcmp(floor_off+p, "\x00\x00\x00", 3) != 0) {
            ++floor_pixels;
            if (memcmp(full_on+p, floor_on+p, 3) != 0 &&
                memcmp(full_on+p, full_off+p, 3) != 0) ++reflected_pixels;
        }
    }
    /* The owner supplies phase. Zero amplitude must preserve the flat
     * reflection, and a repeated phase must produce identical output. */
    if (csb_v22_gl_renderer_set_planar_ripples(renderer, NAN, 0.0f) ||
        csb_v22_gl_renderer_set_planar_ripples(renderer, 0.011f, 0.0f) ||
        csb_v22_gl_renderer_set_planar_ripples(renderer, 0.0f, NAN) ||
        !csb_v22_gl_renderer_set_planar_ripples(renderer, 0.0f, 1.0f) ||
        !csb_v22_gl_renderer_draw(renderer, packet, projection, floor_on, size, WIDTH*4) ||
        memcmp(full_on, floor_on, size) != 0 ||
        !csb_v22_gl_renderer_set_planar_ripples(renderer, 0.008f, 0.0f) ||
        !csb_v22_gl_renderer_draw(renderer, packet, projection, floor_on, size, WIDTH*4) ||
        memcmp(full_on, floor_on, size) == 0 ||
        !csb_v22_gl_renderer_set_planar_ripples(renderer, 0.008f, 1.0f) ||
        !csb_v22_gl_renderer_draw(renderer, packet, projection, floor_off, size, WIDTH*4) ||
        memcmp(floor_on, floor_off, size) == 0 ||
        !csb_v22_gl_renderer_draw(renderer, packet, projection, floor_on, size, WIDTH*4) ||
        memcmp(floor_on, floor_off, size) != 0) goto restore;
    if (!csb_v22_gl_renderer_set_planar_reflection(renderer, 0.0f, 0.0f) ||
        !csb_v22_gl_renderer_draw(renderer, packet, projection, floor_on, size, WIDTH*4) ||
        memcmp(full_off, floor_on, size) != 0) goto restore;
    csb_v22_gl_renderer_set_planar_ripples(renderer, 0.0f, 0.0f);
    printf("CSB planar reflection: floor_quads=%d comparable=%zu reflected=%zu ripple=deterministic restored=exact\n",
           floor->vertex_count/6, floor_pixels, reflected_pixels);
    ok = reflected_pixels > 100;
restore:
    csb_v22_gl_renderer_set_planar_ripples(renderer, 0.0f, 0.0f);
    csb_v22_gl_renderer_set_planar_reflection(renderer, 0.0f, 0.0f);
    glActiveTexture(GL_TEXTURE9);
    glBindTexture(GL_TEXTURE_2D, (GLuint)binding);
    glDeleteTextures(1, &sentinel);
    glActiveTexture((GLenum)active);
done:
    free(floor_on);
    free(floor);
    return ok;
}

/* G0243:682,685 and DEFS.H:1597,1612 give C03 and C06 a quarter
 * square. Keep the Flying Eye's G0224:1866 flight height and depth.
 * Fit the Screamer's roots in both dimensions. */
static int check_quarter_placement(int type, float *vertices, int count)
{
    CSB_V22_SceneThing group = {0};
    float depth = 0, fitted_depth = 0, height = 0, fitted_height = 0;
    group.creature_type = type;
    group.active_cells = 0xff;
    if (csb_v22_scene_needs_quarter_fit(&group)) return 0;
    group.active_cells = 1;
    if (!csb_v22_scene_needs_quarter_fit(&group)) return 0;
    for (int i = 0; i < count; ++i) {
        height = fmaxf(height, vertices[8*i+1]);
        depth = fmaxf(depth, fabsf(vertices[8*i+2]));
    }
    if (!csb_v22_scene_fit_quarter_copy(vertices, count)) return 0;
    for (int i = 0; i < count; ++i) {
        const float *v = vertices + 8*i;
        if (fabsf(v[0]) > 0.24001f || fabsf(v[2]) > 0.24001f ||
            v[1] < 0 || v[1] + (type == 3 ? 0.26f : 0) >= 1 ||
            fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) > 0.0001f) return 0;
        fitted_height = fmaxf(fitted_height, v[1]);
        fitted_depth = fmaxf(fitted_depth, fabsf(v[2]));
    }
    return fitted_height == height &&
           fabsf(fitted_depth - fminf(depth, 0.24f)) < 0.00001f;
}

/* G647 and G648 are stippled versions of the denser G650 shroud.
 * Test the native mask and active palette at source pixel centres.
 * The G649 placeholder has no opaque pixels to project. */
static int check_zytaz_projection(const uint8_t *graphics, size_t graphics_size,
                                  const uint8_t active[16][3])
{
    const int widths[] = {64, 61, 3, 64}, deltas[] = {2, 3, 0, 2};
    const int opaque[] = {1379, 624, 0, 3314};
    const float unit = 0.9f/82;
    uint8_t palette[256][3] = {{0}}, source[64*83*4];
    uint8_t atlas[CSB_V22_BOB_TEXTURE_BYTES];
    CSB_V22_MummyMesh *mesh = malloc(sizeof(*mesh));
    CSB_V22_ActorPacket *packet = malloc(sizeof(*packet));
    int ok = 0;
    memcpy(palette, active, 16*3);
    if (!mesh || !packet) goto done;
    for (int pose = 0; pose < 4; ++pose) {
        int w, h, filled = 0, covered = 0;
        if (!csb_v22_fmtowns_zytaz_aspect_build(graphics, graphics_size,
                palette, pose, source, sizeof(source), &w, &h) ||
            w != widths[pose] || h != (pose == 2 ? 3 : 83)) goto done;
        for (int i = 0; i < w*h; ++i) filled += source[i*4+3] != 0;
        if (filled != opaque[pose]) goto done;
        if (!filled) continue;
        if (!csb_v22_bob_creature_build(19, deltas[pose], pose == 3,
                active, atlas, sizeof(atlas), source, w, h, 0, mesh) ||
            !mesh->smooth_normals ||
            !csb_v22_actor_packet_from_mummy(mesh, 0, 0, packet)) goto done;
        for (int i = 0; i < packet->vertex_count; ++i) {
            const float *v = packet->vertices + i*8;
            if (fabsf(v[3]*144 - (72 + 2*v[0]/unit)) > 0.001f ||
                fabsf(v[4]*96 - (89 - v[1]/unit)) > 0.001f) goto done;
        }
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
            const uint8_t *src = source + (y*w+x)*4;
            const uint8_t *tex = atlas + ((y+6)*144 + 72-w + x*2)*4;
            if (src[3] != tex[3] || memcmp(tex, tex+4, 4)) goto done;
            if (!src[3]) continue;
            if (memcmp(src, tex, 4)) goto done;
            float sx = (x + 0.5f - w*0.5f)*unit, sy = (h-y-0.5f)*unit;
            for (int i = 0; i < packet->vertex_count; i += 3) {
                const float *a = packet->vertices + i*8, *b = a+8, *c = b+8;
                float bx = b[0]-a[0], by = b[1]-a[1];
                float cx = c[0]-a[0], cy = c[1]-a[1];
                float dx = sx-a[0], dy = sy-a[1], det = bx*cy-by*cx;
                if (det <= 0) continue;
                float u = (dx*cy-dy*cx)/det, v = (bx*dy-by*dx)/det;
                if (u >= 0 && v >= 0 && u+v <= 1) {
                    ++covered;
                    break;
                }
            }
        }
        printf("CSB Zytaz G%d: coverage=%d/%d\n", 647+pose, covered, filled);
        if (100*covered < 95*filled ||
            !csb_v22_scene_fit_quarter_copy(packet->vertices, packet->vertex_count))
            goto done;
        for (int i = 0; i < packet->vertex_count; ++i) {
            const float *v = packet->vertices + i*8;
            if (fabsf(v[0]) > 0.24001f || fabsf(v[2]) > 0.24001f) goto done;
        }
    }
    ok = 1;
done:
    free(mesh);
    free(packet);
    return ok;
}

/* Compare the visible atlas slots at native pixel centres, before lighting.
 * Compare every ink for the G607 lights and the G608 attack, including
 * the gaps in the red veil. Compare C13's shared Bob poses
 * with their native frames, including the painted shadows in the original.
 * C14 checks the cast silhouette and hand and arc positions before
 * the robe texture adds the tie. Check all colors on the other actors. */
static int check_slot_projection(const uint8_t *graphics, size_t graphics_size, int type)
{
    static const uint8_t slime[] = {7, 6, 10, 0, 9, 5, 12, 3};
    static const uint8_t eye[] = {9, 10, 0, 8, 11, 15, 7, 6, 13, 12, 5, 3};
    static const uint8_t hound[] = {0, 12, 8, 11, 1, 15, 3, 15};
    static const uint8_t rive[] = {13, 15, 0, 8, 11, 12};
    static const uint8_t vexirk[] = {1, 8, 0, 11};
    static const uint8_t ant[] = {9, 10, 0, 14, 8, 15, 3, 5, 12, 13};
    static const uint8_t muncher[] = {3, 5, 0, 8, 15, 11, 12, 13};
    static const uint8_t viper[] = {5, 3, 12, 0, 9, 10, 8, 11, 15, 13, 1, 2};
    static const uint8_t chaos[] = {12, 1, 0, 9, 8, 11, 13, 10, 2, 3};
    const uint8_t *slots = type == 1 ? slime : type == 3 ? eye :
                           type == 4 ? hound : type == 8 ? rive :
                           type == 14 ? vexirk :
                           type == 16 ? ant : type == 22 ? viper :
                           type == 23 ? chaos : muncher;
    const size_t slot_count = type == 1 ? sizeof(slime) : type == 3 ? sizeof(eye) :
                              type == 4 ? sizeof(hound) : type == 8 ? sizeof(rive) :
                              type == 14 ? sizeof(vexirk) :
                              type == 16 ? sizeof(ant) : type == 22 ? sizeof(viper) :
                              type == 23 ? sizeof(chaos) : sizeof(muncher);
    const int rows = type == 14 ? 1 :
                     type == 3 || type == 16 || type == 22 || type == 23 ? 3 : 2;
    /* G0219:1627..1629,1633,1640 pack clear indices D, B, B, D and D. */
    const uint8_t clear = type == 1 || type == 2 ? 11 :
                          type == 0 || type == 6 || type == 13 ? 13 : 4;
    static const struct {
        int type, item, width, height, delta, attack, min_overlap;
    } poses[] = {
        {0, 584, 100, 84, 2, 0, 78}, {0, 585, 105, 84, 3, 0, 83},
        {0, 586, 104, 70, 0, 0, 79}, {0, 587, 110, 83, 2, 1, 83},
        {1, 588, 53, 64, 2, 0, 90}, {1, 589, 64, 67, 2, 1, 84},
        {2, 590, 47, 48, 2, 0, 59}, {2, 591, 48, 48, 3, 0, 59},
        {2, 592, 48, 48, 0, 0, 65},
        {3, 594, 64, 61, 2, 0, 87}, {3, 595, 63, 61, 2, 1, 84},
        {4, 596, 62, 64, 2, 0, 77}, {4, 597, 109, 64, 3, 0, 88},
        {4, 598, 64, 64, 0, 0, 100}, {4, 599, 64, 64, 2, 1, 76},
        {6, 603, 61, 60, 2, 0, 73}, {6, 604, 60, 60, 2, 1, 71},
        {8, 607, 64, 13, 2, 0, 100}, {8, 608, 64, 93, 2, 1, 100},
        {11, 617, 53, 80, 2, 0, 77}, {11, 618, 64, 99, 2, 1, 74},
        {13, 623, 64, 96, 2, 0, 75}, {13, 624, 111, 93, 3, 0, 70},
        {13, 625, 64, 96, 0, 0, 75}, {13, 626, 64, 90, 2, 1, 83},
        {14, 630, 64, 56, 2, 1, 84},
        {16, 635, 63, 80, 2, 0, 71}, {16, 636, 56, 74, 3, 0, 79},
        {16, 637, 62, 80, 0, 0, 71}, {16, 638, 49, 74, 2, 1, 70},
        {17, 639, 46, 34, 2, 0, 81}, {17, 640, 42, 35, 3, 0, 90},
        {17, 641, 41, 35, 0, 0, 100}, {17, 642, 48, 48, 2, 1, 90},
        {20, 651, 95, 26, 2, 0, 81}, {20, 652, 85, 80, 2, 1, 78},
        {22, 657, 64, 87, 2, 0, 94}, {22, 658, 62, 90, 3, 0, 78},
        {22, 659, 64, 87, 0, 0, 81}, {22, 660, 64, 88, 2, 1, 78},
        {23, 661, 54, 97, 2, 0, 86}, {23, 662, 64, 94, 3, 0, 92},
        {23, 663, 64, 96, 0, 0, 92}, {23, 664, 59, 95, 2, 1, 87},
        {26, 670, 64, 90, 2, 0, 89}
    };
    uint8_t indexed[111 * 93];
    size_t capacity = CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES * 8u;
    float *vertices = malloc(capacity * sizeof(float));
    const float unit = 0.9f / 82.0f;
    int ok = 0, checked = 0;
    uint8_t *atlas = NULL;
    if (type == 0 || type == 2 || type == 6 || type == 11 || type == 13 ||
        type == 20 || type == 23 || type == 26) {
        /* Continuous UVs or subdivided tiles. Recover DAC indices
         * from the generated atlas with a distinct red level per ink. */
        uint8_t palette[16][3] = {{0}};
        for (int i = 0; i < 16; ++i) palette[i][0] = 4*i;
        if (type == 13) {
            /* Separate the G623 lip and G625 fin accents at half coverage. */
            palette[6][1] = palette[14][2] = 63;
        }
        atlas = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
        if (!atlas || !csb_v22_shared_creature_texture(type, palette, atlas,
                CSB_V22_SHARED_TEXTURE_BYTES)) goto done;
    }
    for (size_t pose = 0; pose < sizeof(poses)/sizeof(poses[0]); ++pose) {
        if (poses[pose].type != type) continue;
        CSB_V1_FmtownsItemDecodeReceipt receipt;
        int attack = poses[pose].attack, item = poses[pose].item;
        int width = poses[pose].width, height = poses[pose].height;
        int delta = poses[pose].delta, count;
        /* G584..587, G624 and G651 span one square. G623 and G625 clear the ceiling. */
        float dy_unit = type == 23 ? 0.99f/97 : type == 13 ? 0.99f/96 :
                        type == 11 ? 0.99f/92 : item == 608 ? 0.99f/height : unit;
        float dx_unit = type == 0 || item == 624 || item == 651 ? 0.98f/width :
                        type == 11 || type == 13 || type == 23 ? dy_unit : unit;
        int raw_hits = 0, raw_union = 0, yellow = 0, white = 0;
        int arch = 0, bulb = 0, upper_finger = 0, lower_claw = 0;
        int body_hits = 0, body_union = 0, heel_hits = 0, wrist_hits = 0;
        int shin_hits = 0, hand_hits = 0;
        int glints = 0, flame_tips = 0;
        int enamel = 0, barbs = 0;
        int near_wing = 0, far_wing = 0, wing_ink = 0;
        int pupil = 0, vessels = 0, sting = 0;
        int eye_hits = 0, nose_hits = 0, mouth_hits = 0, face_dark = 0;
        int silver_area = 0, glove = 0;
        int wing_tips = 0, wing_gap = 0, fin = 0, cyan = 0, lip = 0;
        int feelers = 0, feet = 0, red_area = 0, grain = 0;
        int nape = 0, back_seam = 0;
        unsigned source_colors = 0, mesh_colors = 0;
        int bark = 0, leaves = 0, arms = 0, navy = 0;
        int red = 0, sclera = 0, silver = 0, blue = 0, ash = 0;
        int gold = 0, different = 0, intersection = 0, combined = 0, yellow_hits = 0, dark = 0;
        int fold_samples = 0;
        double fold_error = 0, flat_error = 0;
        if (!vertices ||
            !csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
                item, indexed, sizeof(indexed), &receipt) ||
            receipt.width != width || receipt.height != height ||
            !csb_v22_shared_creature_build(type, delta, attack, vertices, capacity, &count))
            goto done;
        for (int y = 0; y < height; ++y) {
            /* G617 and G618 leave seven clear rows below the coals. */
            float sy = (height - y - 0.5f - (type == 11 ? 7 : 0)) * dy_unit;
            for (int x = 0; x < width; ++x) {
                float sx = (x + 0.5f - width*0.5f) * dx_unit, nearest = -INFINITY;
                uint8_t source = indexed[y*width + x], projected = clear;
                int fold_ink = -1, flat_ink = 0;
                if (source > 15) goto done;
                for (int i = 0; i < count; i += 3) {
                    const float *a = vertices + i*8, *b = a+8, *c = b+8;
                    float bx = b[0]-a[0], by = b[1]-a[1];
                    float cx = c[0]-a[0], cy = c[1]-a[1];
                    float dx = sx-a[0], dy = sy-a[1], det = bx*cy-by*cx;
                    if (det <= 0) continue;
                    float u = (dx*cy-dy*cx)/det, v = (bx*dy-by*dx)/det;
                    if (u < 0 || v < 0 || u+v > 1) continue;
                    float z = a[2] + u*(b[2]-a[2]) + v*(c[2]-a[2]);
                    if (z <= nearest) continue;
                    fold_ink = -1;
                    if (atlas || item == 657) {
                        int tx = (int)(576*(a[3] + u*(b[3]-a[3]) + v*(c[3]-a[3])));
                        int ty = (int)(384*(a[4] + u*(b[4]-a[4]) + v*(c[4]-a[4])));
                        if (tx < 0 || tx >= 576 || ty < 0 || ty >= 384) goto done;
                        if (type == 23) {
                            if (item == 662 && tx >= 288 && ty >= 256) {
                                /* Quantize the reconstructed continuous fold
                                 * to the closest native black/grey ink. */
                                int ink = atlas[(ty*576+tx)*4];
                                fold_ink = ink;
                                flat_ink = (int)((tx >= 432 ? 12 : 1)*4*255.0f/63.0f);
                                projected = ink < 8 ? 0 : ink < 100 ? 1 : 12;
                            } else {
                                int slot = (int)(4*a[3]) + 4*(int)(rows*a[4]);
                                if (slot < 0 || (size_t)slot >= slot_count) goto done;
                                projected = slots[slot];
                            }
                        } else projected = item == 657 ? csb_v22_viper_front_ink(tx, ty)
                                               : atlas[(ty*576+tx)*4]/16;
                        if (item == 623 && tx < 144 && ty >= 76 && ty < 120)
                            projected = atlas[(ty*576+tx)*4+1] >= 128 ? 6 : 3;
                        if (item == 625 && tx >= 432 && ty < 58) {
                            const uint8_t *rgb = atlas + (ty*576+tx)*4;
                            projected = rgb[1] >= 128 ? 6 : rgb[2] >= 128 ? 14 : 4;
                        }
                    } else {
                        int slot = (int)(4*a[3]) + 4*(int)(rows*a[4]);
                        if (slot < 0 || (size_t)slot >= slot_count) goto done;
                        projected = slots[slot];
                    }
                    nearest = z;
                }
                if (item == 662 && fold_ink >= 0 && (source == 0 || source == 1 || source == 12)) {
                    /* Compare continuous crease shading with the former flat
                     * panel in the probe's linear ink-index palette. */
                    float expected = source*4*255.0f/63.0f;
                    fold_error += (fold_ink-expected)*(fold_ink-expected);
                    flat_error += (flat_ink-expected)*(flat_ink-expected);
                    ++fold_samples;
                }
                source_colors |= 1u << source;
                mesh_colors |= 1u << projected;
                raw_hits += projected != clear && source != clear;
                raw_union += projected != clear || source != clear;
                if (item == 584 && projected != clear && source != clear) {
                    /* On G584 the two raised knees flank the tail.
                     * The palms extend to opposite sides of the frame. */
                    arch += (x < 35 || x > 62) && y <= 34;
                    lower_claw += x < 10 && y >= 41 && y <= 56;
                    upper_finger += x > 89 && y >= 51 && y <= 63;
                }
                if (item == 585 && projected != clear && source != clear) {
                    /* Both F31 editions show the venom bulb behind the
                     * raised claw and two distinct pairs of fingers. */
                    arch += y < 18;
                    bulb += x >= 73 && x <= 83 && y >= 22 && y <= 31;
                    upper_finger += x > 88 && y >= 28 && y < 40;
                    lower_claw += x > 92 && y >= 46 && y < 54;
                }
                if (item == 586 && projected != clear && source != clear) {
                    /* In G586 the tail bends left above the back.
                     * The pincers reach both edges above the knees. */
                    arch += x < 46 && y <= 30;
                    upper_finger += x < 16 && y < 33;
                    lower_claw += x >= 85 && y < 33;
                }
                if (item == 587 && projected != clear && source != clear) {
                    /* G587 leans the bulb right, leaving the raised
                     * tips clear of the two lowered fingers. */
                    bulb += x > 65 && y <= 24;
                    upper_finger += x >= 20 && x < 35 && y > 30 && y < 41;
                    lower_claw += (x < 35 || x > 78) && y >= 62 && y < 73;
                }
                if (item == 588 && projected == 0 && x >= 16 && x < 32 &&
                    y >= 12 && y <= 25) {
                    /* G588 separates two eye slits, two nostrils and a
                     * wider mouth. Cap their combined area as well. */
                    ++face_dark;
                    eye_hits += source == 0 && y == 12;
                    nose_hits += source == 0 && (y == 14 || y == 15);
                    mouth_hits += source == 0 && y >= 18;
                }
                if (item == 599 && projected == source) {
                    /* The two glints sit above the mouth. The last nine
                     * rows contain 75 red samples in three flame tips. */
                    eye_hits += y < 18 && source == 8;
                    glints += y < 18 && source == 11;
                    flame_tips += y >= 55 && source == 8;
                }
                if (item == 594 && projected == source && source != clear) {
                    /* The three brown membranes have separate dark spars.
                     * The red vessels and tail barbs are well below the wing. */
                    if (x >= 32 && y < 24) {
                        ++far_wing;
                        wing_ink += source == 0;
                    }
                    if (x >= 21 && x < 36 && y >= 27 && y < 38) {
                        pupil += source == 0;
                        vessels += source == 8;
                    }
                    sting += x < 12 && y >= 45 && y < 53 && source == 8;
                }
                if (item == 595 && projected == source) {
                    /* The attack drops the eye below the loop. Check
                     * the red membranes separately from the vessels. */
                    if (y < 41 && source == 8) {
                        near_wing += x < 17;
                        far_wing += x >= 46;
                    }
                    if (x >= 24 && x < 38 && y >= 45 && y < 57) {
                        pupil += source == 0;
                        vessels += source == 8;
                    }
                }
                if (item >= 590 && item <= 592) {
                    /* Keep black facial marks. G591's painted shadow
                     * reaches the right edge as high as row 21. */
                    int face = (item == 590 && y < 23) ||
                               (item == 591 && x >= 27 && x <= 33 && y <= 25);
                    int body = source != clear && (source != 0 || face);
                    body_hits += body && projected != clear;
                    body_union += body || projected != clear;
                    if (item == 591 && body && projected != clear) {
                        heel_hits += x < 8 && y >= 24;
                        wrist_hits += x >= 38 && y < 19;
                    }
                    if (item == 592 && body && projected != clear) {
                        /* The planted shin and foot occupy 74 samples.
                         * The far fingertips occupy 33 above the ear. */
                        shin_hits += x <= 20 && y >= 30;
                        hand_hits += x < 12 && y < 9;
                    }
                }
                if (item == 623) {
                    /* Only the high wing reaches the first 23 rows.
                     * G623 has two brown lip marks and a red fork. */
                    wing_tips += y < 23 && source != clear && projected != clear;
                    cyan += projected == 4 && source == 4;
                    lip += projected == 3 && source == 3;
                    mouth_hits += projected == 3;
                }
                if (item == 626) {
                    /* The two grey cheeks flank the open mouth in G626. */
                    cyan += projected == 4 && source == 4;
                    lip += projected == 2 && source == 2;
                }
                if (item == 625) {
                    /* The head clears the 21-row gap between the wings. */
                    wing_gap += y < 21 && x >= 26 && x < 38 && projected != clear;
                    /* Below the coil G625 shows 15 green and 26 blue samples. */
                    fin += y >= 82 && source == 6 && projected == 6;
                    wing_tips += y >= 82 && source == 14 && projected == 14;
                    cyan += projected == 4 && source == 4;
                }
                if (item == 624) {
                    /* The blue and cyan primaries meet below row five.
                     * The forked tail reaches up to row 52. */
                    wing_tips += y < 7 && projected != clear && source != clear;
                    wing_gap += y < 4 && x >= 47 && x <= 51 && projected != clear;
                    fin += y >= 52 && y <= 67 && x <= 28 && projected == 4 && source == 4;
                    /* The two gold arcs end before the green jaw. */
                    lip += source == 3 && projected == 3;
                    mouth_hits += x >= 90 && projected == 11;
                }
                /* F31 paints a long floor shadow under G635-638.
                 * Estimate body coverage independently of that shadow
                 * by excluding indices 0/C in the lower two fifths. */
                if (type == 16 && 5*y > 3*height && (source == 0 || source == 12))
                    source = clear;
                if (item == 640) {
                    enamel += projected == 13;
                    barbs += y >= 26 && source == 8 && projected == 8;
                }
                if (item == 596 || item == 597 || item == 635 || item == 638 || item == 662)
                    red_area += projected == 8;
                if (item == 635 || item == 638) {
                    /* The resting and striking faces share the same crown
                     * and four-pixel red mouth. Neither club enters this area. */
                    feelers += y < 7 && x >= 10 && x < 49 &&
                               source != clear && projected != clear;
                    lip += y == 22 && source == 8 && projected == 8;
                    grain += source == 5 && projected == 5;
                }
                if (item == 637 && source != clear && projected != clear) {
                    /* The two dark seams on the rear shell are each one
                     * pixel wide. The club stands to the left of the crown. */
                    feelers += y < 7 && x >= 14 && x < 53;
                    if (source == 0 && projected == 0) {
                        nape += x == 32 && y >= 4 && y < 16;
                        back_seam += y == 30 && x >= 21 && x < 42;
                    }
                }
                if (item == 636 && source != clear && projected != clear) {
                    /* G636 has 48 samples at the crown before the club,
                     * 104 at the raised foot and 66 at the planted foot. */
                    feelers += y < 5 && x < 42;
                    feet += (y >= 63 && x < 17) || (y >= 68 && x > 27);
                }
                different += projected != source;
                intersection += projected != clear && source != clear;
                combined += projected != clear || source != clear;
                yellow_hits += projected == 11 && source == 11 &&
                               (type != 14 || y < height/2);
                dark += projected == 0 && source == 0;
                gold += projected == 9 && source == 9;
                red += projected == 8 && source == 8;
                sclera += projected == 15 && source == 15;
                if (item == 664) {
                    silver_area += projected == 13;
                    glove += x >= 23 && x <= 38 && y >= 34 && y <= 44 &&
                             projected == 12 && source == 12;
                }
                silver += projected == 13 && source == 13;
                ash += projected == 12 && source == 12;
                blue += projected == 14 && source == 14;
                navy += projected == 10 && source == 10;
                bark += projected == source && (source == 3 || source == 5);
                leaves += projected == source && (source == 6 || source == 7);
                arms += projected == source && (source == 4 || source == 14);
                yellow += projected == 11;
                white += projected == 15;
            }
        }
        if (type == 13) {
            /* All four poses use their complete original palettes. */
            printf("CSB Couatl G%d: overlap=%d/%d colors=%04x/%04x white=%d\n",
                   item, intersection, combined, mesh_colors, source_colors, white);
            if (mesh_colors != source_colors || (mesh_colors & 0x4010) != 0x4010 ||
                (attack && white < 40)) goto done;
            if (item == 623) {
                printf("CSB G623 high wing=%d cyan=%d blue=%d lip=%d/%d tongue=%d eyes=%d\n",
                       wing_tips, cyan, blue, lip, mouth_hits, red, sclera);
                if (wing_tips < 225 || white != 2 || sclera != 2 || mouth_hits != 2 ||
                    cyan < 220 || blue < 175 || lip != 2 || red < 4) goto done;
            }
            if (item == 625) {
                printf("CSB G625 gap=%d cyan=%d blue=%d black=%d yellow=%d fin_green=%d fin_blue=%d\n",
                       wing_gap, cyan, blue, dark, yellow_hits, fin, wing_tips);
                if (wing_gap || fin < 13 || wing_tips < 18 || cyan < 470 ||
                    blue < 100 || dark < 240 || yellow_hits < 20) goto done;
            }
            if (item == 626) {
                printf("CSB G626 cheeks=%d teeth=%d tongue=%d cyan=%d blue=%d\n",
                       lip, sclera, red, cyan, blue);
                if (lip < 25 || sclera < 19 ||
                    red < 30 || cyan < 245 || blue < 16) goto done;
            }
            if (item == 624) {
                printf("CSB G624 tips=%d gap=%d cyan_fin=%d blue=%d\n",
                       wing_tips, wing_gap, fin, blue);
                printf("CSB G624 glints=%d lip=%d grey=%d black=%d gold=%d jaw=%d\n",
                       sclera, lip, ash, dark, yellow_hits, mouth_hits);
                if (wing_tips < 140 || wing_gap || fin < 70 || blue < 340 ||
                    sclera != 4 || lip != 1 || ash < 6 || dark < 180 ||
                    yellow_hits < 50 || mouth_hits) goto done;
            }
        } else if (type == 14) {
            /* F31E/J G630 has 401 yellow samples above the waist,
             * including (12,20). The sash uses the robe atlas. */
            printf("CSB Vexirk G630: overlap=%d/%d red=%d arc_hits=%d yellow=%d\n",
                   intersection, combined, red, yellow_hits, yellow);
            if (red < 70 || yellow_hits != 401 || yellow != 401) goto done;
        } else if (type == 0) {
            /* The union excludes the clear background. Require more
             * matching inks as well as a correctly placed gold ramp. */
            int matches = combined - different;
            printf("CSB Giant Scorpion G%d: overlap=%d/%d colors=%04x/%04x gold=%d yellow=%d fangs=%d matches=%d\n",
                   item, intersection, combined, mesh_colors, source_colors,
                   gold, yellow_hits, sclera, matches);
            if (item == 584 && (arch < 130 || lower_claw < 110 || upper_finger < 95 ||
                                matches < 875 || gold < 425 || yellow_hits < 110 || sclera < 10)) goto done;
            if (item == 585 && (arch < 585 || bulb < 95 || matches < 1000 || gold < 450 ||
                                upper_finger < 30 || lower_claw < 28)) goto done;
            if (item == 586 && (arch < 440 || upper_finger < 180 || lower_claw < 190 ||
                                matches < 960 || gold < 425 || yellow_hits < 85)) goto done;
            if (item == 587 && (bulb < 245 || upper_finger < 75 || lower_claw < 420 ||
                                matches < 1090 || gold < 505 || yellow_hits < 120 || sclera < 12)) goto done;
            if (mesh_colors != source_colors || gold < 300 || yellow_hits < 40 ||
                (delta == 2 && sclera < 4)) goto done;
        } else if (type == 2) {
            /* The rear's black pixels belong to the painted shadow.
             * G590 and G591 show the pupils, grey rims and tongue. */
            printf("CSB Giggler G%d: overlap=%d/%d colors=%04x/%04x hide=%d arms=%d legs=%d\n",
                   item, intersection, combined, mesh_colors, source_colors, bark, arms, leaves);
            if (item == 590) {
                printf("CSB G590 body=%d/%d white=%d grey=%d black=%d tongue=%d\n",
                       body_hits, body_union, sclera, silver, dark, red);
                if (body_hits*100 < body_union*72 || arms < 88 || leaves < 40 ||
                    sclera < 6 || silver < 6 || dark < 18 || red != 6 || bark < 109) goto done;
            }
            if (item == 591) {
                printf("CSB G591 body=%d/%d heel=%d wrist=%d\n",
                       body_hits, body_union, heel_hits, wrist_hits);
                if (body_hits*100 < body_union*70 || heel_hits < 24 || wrist_hits < 38 ||
                    bark < 62 || arms < 125 || leaves < 115) goto done;
            }
            if (item == 592) {
                printf("CSB G592 body=%d/%d shin=%d hand=%d\n",
                       body_hits, body_union, shin_hits, hand_hits);
                if (body_hits*100 < body_union*78 || shin_hits < 62 || hand_hits < 20 ||
                    bark < 170 || arms < 115 || leaves < 65) goto done;
            }
            if (mesh_colors != (delta ? source_colors : source_colors & ~1u) ||
                bark < 40 || arms < 44 || leaves < 21 ||
                (delta && (dark < 2 || silver < 2)) ||
                (delta == 2 && (red < 2 || sclera < 4))) goto done;
        } else if (type == 6) {
            printf("CSB Screamer G%d: overlap=%d/%d bark=%d leaves=%d collar=%d dark=%d\n",
                   item, intersection, combined, bark, leaves, yellow_hits, dark);
            if (mesh_colors != source_colors || bark < 320 || leaves < 260 ||
                yellow_hits < 28 || dark < (attack ? 55 : 15) || (!attack && dark > 30))
                goto done;
        } else if (type == 23) {
            printf("CSB Lord Chaos G%d: overlap=%d/%d colors=%04x/%04x red=%d yellow=%d claws=%d\n",
                   item, intersection, combined, mesh_colors, source_colors, red, yellow_hits, silver);
            if (mesh_colors != source_colors ||
                (item == 661 && red != 4) || (item == 662 && red != 1) ||
                (item == 663 && (mesh_colors != 0x11 || dark != intersection)) ||
                (item == 664 && (yellow_hits != 6 || red < 35)))
                goto done;
            if (item == 661) {
                /* Map 0 maps inks 9 and 10 to the two darker mantle reds. */
                printf("CSB G661 folds=%d/%d black=%d matching=%d\n",
                       gold, navy, dark, combined - different);
                if (gold + navy < 45 || dark < 1250 || combined - different < 1600)
                    goto done;
            }
            if (item == 662) {
                /* A single red eye, brown nose guard and the two map inks
                 * in the cloak folds are visible in the source profile. */
                printf("CSB G662 eye=%d nose=%d folds=%d/%d black=%d matching=%d\n",
                       red_area, bark, gold, navy, dark, combined - different);
                printf("CSB G662 panel samples=%d crease error=%.0f flat=%.0f\n",
                       fold_samples, fold_error, flat_error);
                if (red_area != 1 || bark != 1 || gold < 7 || navy < 25 ||
                    dark < 1100 || combined - different < 1970 || fold_samples < 900 ||
                    fold_error > 0.94*flat_error) goto done;
            }
            if (item == 664) {
                /* In G664 each of the four claws ends in two silver
                 * samples above the grey glove. */
                printf("CSB G664 silver=%d/%d glove=%d\n", silver, silver_area, glove);
                if (silver != 8 || silver_area != 8 || glove < 42) goto done;
            }
        } else if (type == 11) {
            /* The source coals stay red. G618 adds red and brown
             * above the coal bed. Neither aspect contains yellow. */
            printf("CSB Black Flame G%d: overlap=%d/%d colors=%04x/%04x black=%d red=%d brown=%d\n",
                   item, intersection, combined, mesh_colors, source_colors, dark, red, bark);
            if (mesh_colors != source_colors || dark < (attack ? 1500 : 980) ||
                red < (attack ? 40 : 9) || bark < (attack ? 50 : 8)) goto done;
        } else if (type == 20) {
            /* The same 9 slot as the Scorpion's gold is blue here.
             * Check the positions of both map colors and bright E.
             * Only the attack has black and grey thrown droplets. */
            printf("CSB Water Elemental G%d: overlap=%d/%d colors=%04x/%04x currents=%d/%d blue=%d white=%d\n",
                   item, intersection, combined, mesh_colors, source_colors, gold, navy, blue, white);
            if (mesh_colors != source_colors || gold < (attack ? 350 : 120) ||
                navy < (attack ? 420 : 150) || blue < (attack ? 250 : 95) ||
                white < 45 || white > 140 || (attack && dark < 7)) goto done;
        } else if (type == 26) {
            /* G670 has exactly two blue pixels. Check the positions
             * of both pupils, the white beard and the gold binding. */
            printf("CSB Grey Lord G670: overlap=%d/%d colors=%04x/%04x eyes=%d white=%d gold=%d\n",
                   intersection, combined, mesh_colors, source_colors, blue, sclera, yellow_hits);
            if (mesh_colors != source_colors || blue != 2 || sclera < 215 ||
                yellow_hits < 80 || silver < 700 || bark < 60) goto done;
        } else if (item == 598) {
            /* F31E/J exposes one red eye with a yellow glint and
             * nine white samples along the open muzzle. */
            printf("CSB Hellhound G598: overlap=%d/%d differences=%d red=%d glint=%d teeth=%d ash=%d\n",
                   intersection, combined, different, red, yellow_hits, sclera, ash);
            if (mesh_colors != source_colors || different > 160 || red != 4 ||
                yellow_hits != 1 || yellow != 1 || sclera != 9 || white != 9 ||
                ash < 340) goto done;
        } else if (item == 641) {
            /* Both F31 editions have 558 occupied samples including
             * 177 red ridges and 69 black seams on the rear lobes. */
            printf("CSB Muncher G641: overlap=%d/%d differences=%d red=%d black=%d\n",
                   intersection, combined, different, red, dark);
            if (mesh_colors != source_colors || different > 80 || red < 160 || dark < 62)
                goto done;
        } else if (type == 8) {
            printf("CSB Rive G%d: differences=%d overlap=%d/%d yellow=%d black=%d\n",
                   item, different, intersection, combined, yellow_hits, dark);
            if (different) goto done;
        } else {
            printf("CSB %s G%d: overlap=%d/%d colors=%04x/%04x raw=%d/%d\n",
                   type == 1 ? "Slime Devil" : type == 3 ? "Flying Eye" :
                   type == 4 ? "Hellhound" :
                   type == 16 ? "Ant Man" : type == 22 ? "Viper Demon" : "Muncher",
                   item, intersection, combined,
                   mesh_colors, source_colors, raw_hits, raw_union);
            if (mesh_colors != source_colors) goto done;
            /* G589 raises both hands and opens a larger black mouth.
             * Check black and gold at original pixel positions. */
            if (type == 1 && (dark < (attack ? 120 : 50) ||
                              gold < (attack ? 38 : 58))) goto done;
            if (item == 588) {
                printf("CSB G588 eyes=%d nose=%d mouth=%d face=%d dark=%d gold=%d\n",
                       eye_hits, nose_hits, mouth_hits, face_dark, dark, gold);
                if (eye_hits != 10 || nose_hits != 10 || mouth_hits < 50 ||
                    face_dark > 96 || dark < 90 || gold < 95) goto done;
            }
            if (item == 594) {
                printf("CSB G594 wing=%d spars=%d pupil=%d vessels=%d sting=%d\n",
                       far_wing, wing_ink, pupil, vessels, sting);
                if (far_wing < 300 || wing_ink < 105 || pupil != 5 ||
                    vessels != 5 || sting < 15 || sclera < 45 || red < 140) goto done;
            }
            if (item == 595) {
                printf("CSB G595 wings=%d/%d pupil=%d vessels=%d white=%d red=%d\n",
                       near_wing, far_wing, pupil, vessels, sclera, red);
                if (near_wing < 110 || far_wing < 120 || pupil != 5 || vessels != 5 ||
                    sclera < 52 || red < 265 || yellow_hits < 35) goto done;
            }
            if (item == 635 || item == 638) {
                printf("CSB G%d crown=%d eyes=%d mouth=%d red=%d roots=%d teeth=%d wood=%d grain=%d\n",
                       item, feelers, red-lip, lip, red_area, silver, sclera, bark, grain);
                if (feelers < 60 || red-lip < 23 || lip != 4 || red_area > 40 ||
                    silver < 5 || sclera < 8) goto done;
                if (item == 635 && 100*raw_hits < 66*raw_union) goto done;
                /* The lowered club shows both wood tones across its cut face. */
                if (item == 638 && (100*raw_hits < 75*raw_union || sclera < 9 ||
                                    bark < 120 || grain < 15))
                    goto done;
            }
            if (item == 636) {
                printf("CSB G636 crown=%d feet=%d eye=%d club=%d highlights=%d\n",
                       feelers, feet, red, bark, blue);
                if (100*raw_hits < 72*raw_union || feelers < 30 || feet < 145 ||
                    red < 25 || bark < 90 || blue < 16) goto done;
            }
            if (item == 637) {
                printf("CSB G637 crown=%d nape=%d back=%d wood=%d\n",
                       feelers, nape, back_seam, bark);
                if (100*raw_hits < 76*raw_union || feelers < 60 || nape < 11 ||
                    back_seam < 20 || bark < 78) goto done;
            }
            /* G639 has three rows of ivory pixels in the middle, two on
             * each flank and four yellow samples on the two horns. */
            if (item == 639) {
                printf("CSB G639 ivory=%d/%d enamel=%d horns=%d/%d red=%d\n",
                       sclera, white, ash, yellow_hits, yellow, red);
                if (sclera != 25 || white > 27 || ash != 5 || yellow_hits != 4 ||
                    yellow != 4 || red < 96 || 100*raw_hits < 84*raw_union) goto done;
            }
            /* G640 uses F on the near teeth, D on the far teeth
             * and both on the turned central jaw. Three red barbs
             * rise above the three clear rows under the tail. */
            if (item == 640) {
                printf("CSB G640 teeth=%d/%d enamel=%d/%d horns=%d/%d barbs=%d red=%d\n",
                       sclera, white, silver, enamel, yellow_hits, yellow, barbs, red);
                if (sclera != 24 || white != 24 || silver != 15 || enamel != 15 ||
                    yellow_hits != 4 || yellow != 4 || barbs != 15 || red < 80) goto done;
            }
            /* G642 lifts the side mouths above the central bite.
             * Their teeth occupy 28, 28 and 44 samples respectively. */
            if (item == 642) {
                printf("CSB G642 teeth=%d/%d horns=%d/%d red=%d\n",
                       sclera, white, yellow_hits, yellow, red);
                if (sclera != 100 || white != 100 || yellow_hits != 4 ||
                    yellow != 4 || red < 85) goto done;
            }
            /* Compare the dominant ink before blending and lighting.
             * Include the gap left by removing the painted shadow. */
            if (item == 657) {
                int matches = combined - different;
                printf("CSB G657 dominant ink matches=%d\n", matches);
                if (matches < 3000 || red < 240 || yellow_hits < 40) goto done;
            }
            /* G657 and G658 expose a red belly. In G659 the dark
             * dorsal bands face the party. G660 uses index 9, which
             * the MINI map 0 palette replaces with dark red. */
            if (type == 22 && (delta == 0 ? dark < 220 :
                              attack ? gold < 170 : red < 90)) goto done;
            /* G596 has fourteen red samples, with a yellow glint in
             * each eye. Bound the total area as well as exact hits. */
            if (item == 596) {
                printf("CSB G596 eyes=%d/%d glints=%d/%d teeth=%d/%d\n",
                       red, red_area, yellow_hits, yellow, sclera, white);
                if (red != 14 || red_area > 19 || yellow_hits != 2 || yellow != 2 ||
                    sclera < 28 || white > 48 || 100*raw_hits < 81*raw_union) goto done;
            }
            /* G597 has one eye in rows 13-15 and 54 ivory samples
             * along the open jaws. Check the grey coat markings too. */
            if (item == 597) {
                printf("CSB G597 eye=%d/%d glint=%d/%d teeth=%d/%d ash=%d\n",
                       red, red_area, yellow_hits, yellow, sclera, white, ash);
                if (red != 11 || red_area != 11 || yellow_hits != 1 || yellow != 1 ||
                    sclera < 45 || white > 70 || ash < 160) goto done;
            }
            if (item == 599) {
                printf("CSB G599 eyes=%d glints=%d tips=%d red=%d yellow=%d/%d white=%d/%d\n",
                       eye_hits, glints, flame_tips, red, yellow_hits, yellow, sclera, white);
                if (eye_hits < 15 || glints != 2 || flame_tips < 60 || red < 225 ||
                    yellow_hits < 135 || yellow > 210 || sclera < 195 || white > 260)
                    goto done;
            }
        }
        if (100*intersection < poses[pose].min_overlap*combined) goto done;
        if ((type == 2 || type == 3 || type == 6 || type == 16) &&
            !check_quarter_placement(type, vertices, count))
            goto done;
        ++checked;
    }
    ok = checked == (type == 14 || type == 26 ? 1 : type == 2 ? 3 :
                     type == 1 || type == 3 || type == 6 || type == 8 ||
                     type == 11 || type == 20 ? 2 : 4);
done:
    free(atlas);
    free(vertices);
    return ok;
}

static int check_rockpile_attack(CSB_V22_GLRenderer *renderer,
    const CSB_V22_DrawPacket *scene, const float projection[16],
    const uint8_t palette[16][3], const uint8_t *graphics, size_t graphics_size,
    uint8_t *front_frame, uint8_t *attack_frame, size_t size)
{
    uint8_t indexed[160*112], *front = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
    uint8_t *attack = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
    uint8_t *detail = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
    size_t capacity = CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES * 8u;
    float *vertices = malloc(capacity * sizeof(float));
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    CSB_V22_ActorPacket packet = {0};
    CSB_V22_GLActorDraw actor = {0};
    unsigned colors[16] = {0};
    int count, ok = 0, stage = 0;
    if (!front || !attack || !detail || !vertices ||
        !csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size, 606,
            indexed, sizeof(indexed), &receipt)) goto done;
    stage = 1;
    for (size_t i = 0; i < receipt.pixel_count; ++i) {
        if (indexed[i] >= 16) goto done;
        ++colors[indexed[i]];
    }
    if (!colors[8] || !colors[15] ||
        !csb_v22_shared_creature_texture(7, palette, front,
                                         CSB_V22_SHARED_TEXTURE_BYTES) ||
        !csb_v22_rockpile_attack_texture(palette, attack,
                                          CSB_V22_SHARED_TEXTURE_BYTES) ||
        !csb_v22_rockpile_detail(detail, CSB_V22_SHARED_TEXTURE_BYTES) ||
        !csb_v22_shared_creature_build(7, 0, 1, vertices, capacity, &count))
        goto done;
    stage = 2;
    for (int i = 0; i < count; ++i) vertices[i*8+2] -= 0.9f;
    packet.vertex_count = count;
    packet.extended_vertices = vertices;
    actor.packet = &packet;
    actor.rgba = front;
    actor.rgba_size = CSB_V22_SHARED_TEXTURE_BYTES;
    actor.width = CSB_V22_SHARED_TEXTURE_WIDTH;
    actor.height = CSB_V22_SHARED_TEXTURE_HEIGHT;
    if (!csb_v22_gl_renderer_draw_with_actors(renderer, scene, &actor, 1,
            projection, front_frame, size, WIDTH*4)) goto done;
    actor.rgba = attack;
    actor.emissive_bands = 1u << 3;
    actor.emissive_strength = 0.6f;
    if (!csb_v22_gl_renderer_draw_with_actors(renderer, scene, &actor, 1,
            projection, attack_frame, size, WIDTH*4)) goto done;
    stage = 3;
    size_t changed = 0;
    for (size_t i = 0; i < size; i += 4)
        changed += memcmp(front_frame+i, attack_frame+i, 3) != 0;
    if (changed < 100) goto done;
    actor.detail_rgba = detail;
    actor.detail_size = CSB_V22_SHARED_TEXTURE_BYTES;
    if (!csb_v22_gl_renderer_draw_with_actors(renderer, scene, &actor, 1,
            projection, front_frame, size, WIDTH*4)) goto done;
    size_t detail_changed = 0;
    for (size_t i = 0; i < size; i += 4)
        detail_changed += memcmp(front_frame+i, attack_frame+i, 3) != 0;
    if (detail_changed < 100) goto done;
    printf("CSB Rockpile G606: red=%u white=%u attack_material_pixels=%zu detail_pixels=%zu\n",
           colors[8], colors[15], changed, detail_changed);
    ok = 1;
done:
    if (!ok) fprintf(stderr, "Rockpile check failed at %d colors=%u/%u\n",
                     stage, colors[8], colors[15]);
    free(vertices); free(detail); free(attack); free(front);
    return ok;
}

/* For silhouette checks any hit suffices. For material checks resolve
 * the visible atlas column at the nearest front-facing triangle. */
static int projected_hit(const float *vertices, int count, float sx, float sy, int *column)
{
    float nearest = -INFINITY;
    for (int i = 0; i < count; i += 3) {
        const float *a = vertices + i*8, *b = a+8, *c = b+8;
        float bx = b[0]-a[0], by = b[1]-a[1];
        float cx = c[0]-a[0], cy = c[1]-a[1];
        float dx = sx-a[0], dy = sy-a[1], det = bx*cy-by*cx;
        if (det <= 0) continue;
        float u = (dx*cy-dy*cx)/det, v = (bx*dy-by*dx)/det;
        if (u >= 0 && v >= 0 && u+v <= 1) {
            if (!column) return 1;
            float z = a[2] + u*(b[2]-a[2]) + v*(c[2]-a[2]);
            if (z > nearest) {
                nearest = z;
                *column = (int)(4*a[3]);
            }
        }
    }
    return nearest > -INFINITY;
}

static int projected_at(const float *vertices, int count, float sx, float sy)
{
    return projected_hit(vertices, count, sx, sy, NULL);
}

/* F0115:5321-5346,5529. The rest images use the same height
 * scale. Both side views hide the dark face, eyes and hands. */
static int check_vexirk_rest(const uint8_t *graphics, size_t graphics_size)
{
    size_t capacity = CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES * 8u;
    float *vertices = malloc(capacity * sizeof(float));
    uint8_t indexed[30*49];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    int ok = 0;
    for (int delta = 0; delta < 4; ++delta) {
        const int side = delta & 1;
        const int graphic = side ? 628 : delta == 2 ? 627 : 629;
        const int width = side ? 29 : 30;
        int hits = 0, combined = 0, exposed = 0, count;
        int eyes = 0, stray = 0;
        if (!vertices || !csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
                graphic, indexed, sizeof(indexed), &receipt) ||
            receipt.width != width || receipt.height != 49 ||
            !csb_v22_shared_creature_build(14, delta, 0, vertices, capacity, &count)) goto done;
        /* Count the margin too so a wide hood or hand cannot be
         * hidden by clipping the projected mesh to the source box. */
        for (int y = 0; y < 49; ++y) for (int x = -1; x <= width; ++x) {
            float sx = (x + 0.5f - 0.5f*width)*(0.9f/82);
            float sy = (48.5f-y)*(0.9f/82);
            int column = -1, solid = x >= 0 && x < width && indexed[y*width+x] != 4;
            int projected = projected_hit(vertices, count, delta == 1 ? -sx : sx, sy, &column);
            combined += solid || projected;
            hits += solid && projected;
            exposed += column == 1 || column == 2;
            if (column == 1) {
                if (solid && indexed[y*width+x] == 8) ++eyes;
                else ++stray;
            }
        }
        printf("CSB Vexirk G%d delta=%d overlap=%d/%d exposed=%d eyes=%d stray=%d\n",
               graphic, delta, hits, combined, exposed, eyes, stray);
        if (eyes != (graphic == 627 ? 6 : 0) || stray) goto done;
        if (100*hits < (side ? 93 : 90)*combined || (side && exposed)) goto done;
    }
    ok = 1;
done:
    free(vertices);
    return ok;
}

/* F0115:5321-5324,5529 selects G632 at either side. Measure the
 * native right-facing half-square before the viewport reflects it. */
static int check_worm_profile(const uint8_t *graphics, size_t graphics_size)
{
    enum { width = 112, height = 43 };
    size_t capacity = CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES * 8u;
    float *vertices = malloc(capacity * sizeof(float));
    uint8_t indexed[width*height];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    int hits = 0, combined = 0, tail = 0, jaw = 0, count, ok = 0;
    if (!vertices || !csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
            632, indexed, sizeof(indexed), &receipt) ||
        receipt.width != width || receipt.height != height ||
        !csb_v22_shared_creature_build(15, 3, 0, vertices, capacity, &count) ||
        !csb_v22_scene_fit_worm_template(vertices, count, 3)) goto done;
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        float sx = (x+0.5f - width*0.5f)*(0.98f/width);
        float sy = (height-y-0.5f)*(0.9f/82);
        int color = indexed[y*width+x];
        int projected = projected_at(vertices, count, sx, sy);
        combined += color != 4 || projected;
        if (color == 4 || !projected) continue;
        ++hits;
        /* Only credit a red source pixel if the red stem material
         * itself projects there. A brown ring may overlap the fork. */
        if (color == 8) {
            for (int j = 0; j < count; j += 3) {
                const float *v = vertices + j*8;
                if ((int)(4*v[3]) == 1 && v[4] < 0.5f && projected_at(v, 3, sx, sy)) {
                    ++tail;
                    break;
                }
            }
        }
        jaw += color == 15;
    }
    printf("CSB Worm G632 overlap=%d/%d tail=%d jaw=%d\n",
           hits, combined, tail, jaw);
    ok = 100*hits >= 80*combined && tail >= 40 && jaw >= 30;
done:
    free(vertices);
    return ok;
}

/* F0115:5321-5346,5356-5359. G631 shows the radial teeth and the
 * raised far fork. G633 hides the teeth behind the near loop.
 * G634 lifts the tooth ring as the tail swings to the center. */
static int check_worm_coil(const uint8_t *graphics, size_t graphics_size, int graphic)
{
    const int rear = graphic == 633, attack = graphic == 634;
    const int width = rear ? 57 : attack ? 64 : 62;
    const int height = rear ? 58 : attack ? 67 : 59;
    const int delta = rear ? 0 : 2;
    size_t capacity = CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES * 8u;
    float *vertices = malloc(capacity * sizeof(float));
    uint8_t indexed[64*67];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    int hits = 0, combined = 0, shell = 0, tips = 0, tail = 0, teeth = 0, white = 0, count, ok = 0;
    if (!vertices || !csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
            graphic, indexed, sizeof(indexed), &receipt) ||
        receipt.width != width || receipt.height != height ||
        !csb_v22_shared_creature_build(15, delta, attack, vertices, capacity, &count) ||
        !csb_v22_scene_fit_worm_template(vertices, count, delta)) goto done;
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        float sx = (x+0.5f - width*0.5f)*(0.48f/width);
        float sy = (height-y-0.5f)*(0.9f/82);
        int color = indexed[y*width+x], column = -1;
        int projected = projected_hit(vertices, count, sx, sy, &column);
        combined += color != 4 || projected;
        teeth += column == 3;
        if (color == 4 || !projected) continue;
        ++hits;
        shell += y < 14;
        tips += y == 0 && column == 2;
        tail += color == 8 && column == 1;
        white += color == 15 && column == 3;
    }
    printf("CSB Worm G%d overlap=%d/%d shell=%d tips=%d tail=%d teeth=%d white=%d\n",
           graphic, hits, combined, shell, tips, tail, teeth, white);
    if (rear)
        ok = 100*hits >= 94*combined && shell >= 207 && tips == 2 && tail >= 42 && teeth == 0;
    else if (attack)
        ok = 100*hits >= 87*combined && shell >= 68 && tail >= 42 && white >= 44;
    else
        ok = 100*hits >= 92*combined && shell >= 65 && tail >= 40 && white >= 58;
done:
    free(vertices);
    return ok;
}

/* G0219:1648 and F0115:5321-5346,5529. Both Oitu profiles use
 * the same G654 geometry. Compare its native direction before the
 * viewport reflects it. Test all four poses in the same full
 * square and include the painted ground shadow. */
static int check_oitu_pose(const uint8_t *graphics, size_t graphics_size, int pose)
{
    static const int widths[] = {103, 94, 105, 106};
    static const int deltas[] = {2, 3, 0, 2};
    static const int overlap_min[] = {73, 68, 76, 65};
    static const int knee_min[] = {505, 420, 470, 940};
    static const int lower_min[] = {155, 225, 125, 140};
    const int width = widths[pose], height = pose == 1 ? 81 : 77;
    const int graphic = 653 + pose, clear = 4;
    size_t capacity = CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES * 8u;
    float *vertices = malloc(capacity * sizeof(float));
    uint8_t indexed[106*77];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    int hits = 0, combined = 0, knees = 0, lower = 0, count, ok = 0;
    if (!vertices || !csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
            graphic, indexed, sizeof(indexed), &receipt) ||
        receipt.width != width || receipt.height != height ||
        !csb_v22_shared_creature_build(21, deltas[pose], pose == 3,
                                        vertices, capacity, &count)) goto done;
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        float sx = (x + 0.5f - width*0.5f)*(0.98f/width);
        float sy = (height-y-0.5f)*(0.9f/82);
        int source = indexed[y*width+x] != clear;
        int projected = projected_at(vertices, count, sx, sy);
        combined += source || projected;
        if (!source || !projected) continue;
        ++hits;
        knees += y < 26;
        lower += y >= 56;
    }
    printf("CSB Oitu G%d overlap=%d/%d knees=%d lower=%d\n",
           graphic, hits, combined, knees, lower);
    ok = 100*hits >= overlap_min[pose]*combined &&
         knees >= knee_min[pose] && lower >= lower_min[pose];
done:
    free(vertices);
    return ok;
}

/* ReDMCSB G0219:1651 and M618+81..84. Sample at the fitted
 * frontal scale, compressing the longer G666 profile along X only.
 * Count the painted ground shadow as part of the source silhouette. */
static int check_dragon_projection(const uint8_t *graphics, size_t graphics_size)
{
    static const int widths[] = {118, 144, 115, 120};
    static const int deltas[] = {2, 3, 0, 2};
    static const int minimum[] = {81, 84, 81, 72};
    static const int feet[] = {780, 940, 480, 640};
    size_t capacity = CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES * 8u;
    float *vertices = malloc(capacity * sizeof(float));
    uint8_t indexed[144*94];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    int count, ok = 0;
    for (int pose = 0; pose < 4; ++pose) {
        const int width = widths[pose], height = pose == 2 ? 93 : 94;
        const float dx = 0.98f/(pose == 1 ? 144 : 120), dy = 0.98f/120;
        int hits = 0, combined = 0, lower = 0, eye = 0, teeth = 0;
        int nostril = 0, excess = 0, ridge = 0, tail = 0, spill = 0;
        int snout = 0, overhang = 0;
        int claws[2] = {0, 0};
        if (!vertices || !csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
                665+pose, indexed, sizeof(indexed), &receipt) ||
            receipt.width != width || receipt.height != height ||
            !csb_v22_shared_creature_build(24, deltas[pose], pose == 3,
                                           vertices, capacity, &count)) goto done;
        for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
            float sx = (x+0.5f - width*0.5f)*dx;
            float sy = (height-y-0.5f)*dy;
            int ink = indexed[y*width+x], source = ink != 4, column = -1;
            /* G665 has one yellow eye. Restrict the tooth check to the
             * slanted jaw so pale claws cannot satisfy it. */
            int iris = pose != 2 && ink == 11;
            int tooth = !pose && x >= 44 && x < 82 && y >= 58 && y < 79 &&
                        (ink == 1 || ink == 12 || ink == 13 || ink == 15);
            /* G665 has eight black snout samples. Check the surrounding
             * red hide too, so a second exposed arch cannot pass. */
            int muzzle = !pose && x >= 58 && x < 77 && y >= 53 && y < 68;
            /* G665/G668 each have three pale talons per forefoot.
             * Check each side separately, outside the lower jaw. */
            int claw = (!pose || pose == 3) && y >= 78 && (x < 48 || x >= width-48) &&
                       (ink == 12 || ink == 13 || ink == 15);
            int projected = projected_hit(vertices, count, sx, sy,
                                          iris || tooth || muzzle || claw ? &column : NULL);
            if (claw && column == 1) ++claws[x >= width-48];
            /* G666 upper snout, clear of the eye and lower jaw. */
            if (pose == 1 && x >= 116 && y < 16) {
                snout += source && projected;
                overhang += !source && projected;
            }
            /* G667. The taper crosses the gap above the left haunch
             * and reaches the far edge. Avoid counting the brow. */
            if (pose == 2 && x < 20 && y < 24) {
                tail += source && projected;
                spill += !source && projected;
            }
            if (pose == 3 && x > 95 && y < 25) {
                tail += source && projected;
                spill += !source && projected;
            }
            nostril += muzzle && column == 2 && ink == 0;
            excess += muzzle && column == 2 && ink != 0;
            eye += iris && column == 3;
            teeth += tooth && column == 1;
            combined += source || projected;
            if (!source || !projected) continue;
            ++hits;
            /* The G665 spine rises above the shoulders at row six.
             * Keep the curled tail out of this upper torso region. */
            ridge += !pose && x >= 30 && x < 91 && y >= 5 && y < 23;
            lower += y >= height-18;
        }
        printf("CSB Red Dragon G%d overlap=%d/%d lower=%d\n",
               665+pose, hits, combined, lower);
        if (pose == 1) {
            /* The side eye has twenty yellow samples near the brow. */
            printf("CSB G666 eye=%d snout=%d overhang=%d\n", eye, snout, overhang);
            if (eye < 11 || snout < 115 || overhang > 3) goto done;
        }
        if (!pose || pose == 3) {
            printf("CSB G%d claws=%d/%d\n", 665+pose, claws[0], claws[1]);
            if (claws[0] < 75 || claws[1] < (pose ? 75 : 50)) goto done;
        }
        if (!pose) {
            printf("CSB G665 eye=%d teeth=%d nostril=%d excess=%d ridge=%d\n",
                   eye, teeth, nostril, excess, ridge);
            if (eye < 15 || teeth < 55 || nostril < 7 || excess > 1 ||
                ridge < 580) goto done;
        }
        if (pose == 2) {
            printf("CSB G667 tail=%d spill=%d\n", tail, spill);
            if (tail < 75 || spill > 4) goto done;
        }
        if (pose == 3) {
            /* The G668 tail sweeps up on the right, clear of the brow.
             * The two eyes occupy 42 samples between rows 26 and 31. */
            printf("CSB G668 eye=%d tail=%d spill=%d\n", eye, tail, spill);
            if (eye < 18 || tail < 105 || spill > 35 || 100*hits < 79*combined) goto done;
        }
        if (100*hits < minimum[pose]*combined || lower < feet[pose]) goto done;
    }
    ok = 1;
done:
    free(vertices);
    return ok;
}

/* ReDMCSB DUNVIEW.C G0219:1639, F0115:5321-5352,5529. Compare
 * G619, both G620 profiles, G621 and the shorter G622 at G619 scale. */
static int check_skeleton_projection(const uint8_t *graphics, size_t graphics_size,
                                     int delta, int attack)
{
    enum { clear = 4 };
    const int front = delta == 2 && !attack;
    const int rear = delta == 0;
    const int width = attack ? 38 : front ? 61 : rear ? 56 : 60;
    const int height = attack ? 76 : 80;
    const int graphic = attack ? 622 : front ? 619 : rear ? 621 : 620;
    const float unit = 0.9f/80;
    size_t capacity = CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES * 8u;
    float *vertices = malloc(capacity * sizeof(float));
    uint8_t indexed[61*80];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    int hits = 0, combined = 0, blade = 0, shield = 0, skull = 0, count, ok = 0;
    if (!vertices || !csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
            graphic, indexed, sizeof(indexed), &receipt) ||
        receipt.width != width || receipt.height != height ||
        !csb_v22_shared_skeleton_build(delta, attack, vertices, capacity, &count)) goto done;
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        float sx = (x + 0.5f - width*0.5f)*unit, sy = (height-y-0.5f)*unit;
        int column = delta == 1 ? width-1-x : x;
        int source = indexed[y*width+column] != clear;
        int projected = projected_at(vertices, count, sx, sy);
        combined += source || projected;
        if (!source || !projected) continue;
        ++hits;
        if (attack) {
            skull += y < 10 && column >= 16;
            blade += indexed[y*width+column] == 12;
            shield += y >= 12 && y < 39 && column >= 16;
        } else if (front) {
            skull += y < 12 && column >= 24 && column < 49;
            blade += indexed[y*width+column] == 12;
            shield += y >= 21 && y < 50 && column >= 45;
        } else if (rear) {
            skull += y < 12 && column >= 12 && column < 32;
            blade += indexed[y*width+column] == 12;
            shield += y >= 21 && y < 50 && column < 17;
        } else {
            blade += y < 23 && column >= 40;
            shield += y >= 23 && y < 43 && column >= 33;
        }
    }
    printf("CSB Skeleton G%d delta=%d overlap=%d/%d blade=%d shield=%d\n",
           graphic, delta, hits, combined, blade, shield);
    if (attack) {
        printf("CSB G622 skull=%d\n", skull);
        if (100*hits < 62*combined || skull < 90 || blade < 82 || shield < 465) goto done;
    } else if (front) {
        printf("CSB G619 skull=%d\n", skull);
        if (100*hits < 55*combined || skull < 90 || blade < 60 || shield < 225) goto done;
    } else if (rear) {
        printf("CSB G621 skull=%d\n", skull);
        if (100*hits < 50*combined || skull < 90 || blade < 58 || shield < 150) goto done;
    } else if (100*hits < 55*combined || blade < 38 || shield < 360) goto done;
    if (!attack && !csb_v22_scene_fit_quarter_copy(vertices, count)) goto done;
    for (int i = 0; i < count; ++i) {
        const float *v = vertices + i*8;
        if (fabsf(v[0]) > 0.24001f || fabsf(v[2]) > 0.24001f ||
            fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) > 0.0001f) goto done;
    }
    ok = 1;
done:
    free(vertices);
    return ok;
}

/* ReDMCSB DUNVIEW.C G0219:1636, F0115:5321-5360,5529. Compare the
 * front, profiles (G610 mirrored for delta 1), rear and attack at G609 scale
 * before lighting. Align the 100-row G612 at the feet. */
static int check_golem_projection(const uint8_t *graphics, size_t graphics_size,
                                  int delta, int attack)
{
    enum { clear = 4 };
    const int side = delta & 1, front = delta == 2 && !attack;
    const int graphic = front ? 609 : side ? 610 : 611 + attack;
    const int width = front ? 61 : side ? 51 : attack ? 57 : 63;
    const int height = attack ? 100 : 101;
    const float unit = 0.9f/101;
    int count = csb_v22_tripo_golem_vertex_count();
    size_t capacity = (size_t)count * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
    float *vertices = malloc(capacity * sizeof(float));
    uint8_t indexed[63*101];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    int hits = 0, combined = 0, crown = 0, covered = 0, stray = 0, ok = 0;
    int club = 0, club_hits = 0, rear_shin = 0, rear_extra = 0;
    if (!vertices || !csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
            graphic, indexed, sizeof(indexed), &receipt) ||
        receipt.width != width || receipt.height != height ||
        !csb_v22_tripo_golem_build(delta, attack, vertices, capacity)) goto done;
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        float sx = (x + 0.5f - width*0.5f)*unit, sy = (height-y-0.5f)*unit;
        int column = delta == 1 ? width-1-x : x;
        int source = indexed[y*width+column] != clear;
        int projected = projected_at(vertices, count, sx, sy);
        hits += source && projected;
        combined += source || projected;
        if (graphic == 611 && y >= 60 && y < 80) {
            rear_shin += x >= 53 && projected && source;
            rear_extra += x < 13 && projected && !source;
        }
        if (side && y < 50 && column >= 35) {
            club += source;
            club_hits += source && projected;
        }
        if (y < 12) {
            crown += source;
            covered += source && projected;
            stray += projected && (delta ? !source : (x < 21 || x > 42));
        }
    }
    printf("CSB Stone Golem G%d: overlap=%d/%d crown=%d/%d stray=%d\n",
           graphic, hits, combined, covered, crown, stray);
    if (front)
        ok = 100*hits >= 87*combined && crown == 400 && covered >= 360 && stray <= 8;
    else if (side) {
        printf("CSB G610 delta=%d club region=%d/%d\n", delta, club_hits, club);
        ok = 100*hits >= 85*combined && crown == 251 && covered >= 235 &&
             stray <= 12 && club == 418 && club_hits >= 340;
    } else if (attack)
        ok = 100*hits >= 84*combined && crown == 210 && covered >= 200 && stray <= 15;
    else
        ok = 100*hits >= 87*combined && crown == 212 && covered >= 200 && !stray &&
             rear_shin >= 75 && rear_extra <= 60;
done:
    free(vertices);
    return ok;
}

static int check_golem_index(CSB_V22_GLRenderer *renderer,
    const CSB_V22_DrawPacket *scene, const float projection[16],
    const uint8_t palette[16][3], uint8_t *plain, uint8_t *indexed,
    uint8_t *fallback, size_t size)
{
    int count = csb_v22_tripo_golem_vertex_count(), unique, ok = 0;
    size_t floats = (size_t)count * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
    float *local = malloc(floats * sizeof(float)), *world = malloc(floats * sizeof(float));
    uint16_t *indices = malloc((size_t)count * sizeof(*indices));
    uint16_t *reps = malloc((size_t)count * sizeof(*reps));
    uint8_t *color = malloc(CSB_V22_TRIPO_GOLEM_TEXTURE_BYTES);
    CSB_V22_ActorPacket packet = {0};
    CSB_V22_GLActorDraw actor = {0};
    if (!local || !world || !indices || !reps || !color) goto done;
    unique = csb_v22_tripo_golem_index_map(indices, reps, (size_t)count);
    if (!unique || !csb_v22_tripo_golem_build(0, 0, local, floats) ||
        !csb_v22_tripo_golem_place(local, count, 0.0f, -1.5f, world, floats) ||
        !csb_v22_tripo_golem_texture(palette, color, CSB_V22_TRIPO_GOLEM_TEXTURE_BYTES))
        goto done;
    packet.vertex_count = count;
    packet.extended_vertices = world;
    actor.packet = &packet;
    actor.rgba = color;
    actor.rgba_size = CSB_V22_TRIPO_GOLEM_TEXTURE_BYTES;
    actor.width = CSB_V22_TRIPO_GOLEM_TEXTURE_WIDTH;
    actor.height = CSB_V22_TRIPO_GOLEM_TEXTURE_HEIGHT;
    actor.detail_rgba = csb_v22_tripo_golem_pbr();
    actor.detail_size = CSB_V22_TRIPO_GOLEM_TEXTURE_BYTES;
    if (!csb_v22_gl_renderer_draw_with_actors(renderer, scene, &actor, 1,
                                             projection, plain, size, WIDTH*4)) goto done;
    actor.indices = indices;
    actor.representatives = reps;
    actor.indexed_vertex_count = unique;
    if (!csb_v22_gl_renderer_draw_with_actors(renderer, scene, &actor, 1,
                                             projection, indexed, size, WIDTH*4) ||
        memcmp(plain, indexed, size)) goto done;
    indices[0] = (uint16_t)unique;
    if (!csb_v22_gl_renderer_draw_with_actors(renderer, scene, &actor, 1,
                                             projection, fallback, size, WIDTH*4) ||
        memcmp(plain, fallback, size)) goto done;
    printf("CSB Golem indexed GL: %d -> %d vertices, exact=1 invalid_map=fallback\n",
           count, unique);
    ok = 1;
done:
    free(color); free(reps); free(indices); free(world); free(local);
    return ok;
}

static int check_scene_scale(const CSB_V22_DrawPacket *packet,
    const CSB_V22_LiveMaterialF31 *material, const float *environment,
    const float projection[16], const uint8_t *native, uint8_t *scaled,
    uint8_t *repeat, size_t size)
{
    CSB_V22_GLRenderer renderer = {0};
    const uint8_t *albedo = material->albedo_rgba, *detail = material->detail_rgba;
    size_t albedo_size = sizeof(material->albedo_rgba);
    size_t detail_size = sizeof(material->detail_rgba);
    int ok = !csb_v22_gl_renderer_create_scaled(&renderer, WIDTH, HEIGHT, NAN,
                 albedo, albedo_size, detail, detail_size, environment, CSB_V22_ENV_FLOATS) &&
             !csb_v22_gl_renderer_create_scaled(&renderer, WIDTH, HEIGHT, 0.49f,
                 albedo, albedo_size, detail, detail_size, environment, CSB_V22_ENV_FLOATS) &&
             !csb_v22_gl_renderer_create_scaled(&renderer, WIDTH, HEIGHT, 1.01f,
                 albedo, albedo_size, detail, detail_size, environment, CSB_V22_ENV_FLOATS) &&
             csb_v22_gl_renderer_create_scaled(&renderer, WIDTH, HEIGHT, 1.0f,
                 albedo, albedo_size, detail, detail_size, environment, CSB_V22_ENV_FLOATS) &&
             csb_v22_gl_renderer_set_exposure(&renderer, 1.0f) &&
             csb_v22_gl_renderer_draw(&renderer, packet, projection, scaled, size, WIDTH*4) &&
             memcmp(native, scaled, size) == 0;
    csb_v22_gl_renderer_destroy(&renderer);
    if (!ok) return 0;
    ok = csb_v22_gl_renderer_create_scaled(&renderer, WIDTH, HEIGHT, 0.75f,
             albedo, albedo_size, detail, detail_size, environment, CSB_V22_ENV_FLOATS) &&
         csb_v22_gl_renderer_set_exposure(&renderer, 1.0f) &&
         csb_v22_gl_renderer_draw(&renderer, packet, projection, scaled, size, WIDTH*4) &&
         csb_v22_gl_renderer_draw(&renderer, packet, projection, repeat, size, WIDTH*4) &&
         memcmp(scaled, repeat, size) == 0 && memcmp(native, scaled, size) != 0 &&
         csb_v22_gl_renderer_set_temporal_aa(&renderer, 1) &&
         csb_v22_gl_renderer_draw(&renderer, packet, projection, scaled, size, WIDTH*4) &&
         csb_v22_gl_renderer_draw(&renderer, packet, projection, repeat, size, WIDTH*4);
    csb_v22_gl_renderer_destroy(&renderer);
    if (ok) puts("CSB scene scale: native=exact scaled=stable temporal=valid invalid=rejected");
    return ok;
}

/* Compare directly packed and byte-stride output on the same source scene.
 * The timings include synchronous GPU readback and any staging copy. */
static int bench_readback(const CSB_V22_DrawPacket *packet,
    const CSB_V22_LiveMaterialF31 *material, const float *environment)
{
    static const int sizes[][2] = {{3840, 2160}, {3840, 1080}};
    uint64_t frequency = SDL_GetPerformanceFrequency();
    const char *scale_text = getenv("FIRESTAFF_CSB_BENCH_SCENE_SCALE");
    float scene_scale = scale_text ? strtof(scale_text, NULL) : 1.0f;
    for (size_t size_index = 0; size_index < 2; ++size_index) {
        int width = sizes[size_index][0], height = sizes[size_index][1];
        int tight_stride = width * 4, padded_stride = tight_stride + 1;
        size_t tight_size = (size_t)tight_stride * height;
        size_t padded_size = (size_t)padded_stride * height;
        uint8_t *tight = malloc(tight_size), *padded = malloc(padded_size);
        CSB_V22_GLRenderer renderer = {0};
        float projection[16];
        double times[2][20];
        int ok = tight && padded &&
            csb_v22_gl_frame_bridge_projection(width, height, projection) &&
            csb_v22_gl_renderer_create_scaled(&renderer, width, height, scene_scale,
                material->albedo_rgba, sizeof(material->albedo_rgba),
                material->detail_rgba, sizeof(material->detail_rgba),
                environment, CSB_V22_ENV_FLOATS);
        if (ok) {
            for (int frame = -3; frame < 20 && ok; ++frame) {
                for (int path = 0; path < 2 && ok; ++path) {
                    uint64_t start = SDL_GetPerformanceCounter();
                    ok = csb_v22_gl_renderer_draw(&renderer, packet, projection,
                        path ? padded : tight, path ? padded_size : tight_size,
                        path ? padded_stride : tight_stride);
                    if (frame >= 0)
                        times[path][frame] = (double)(SDL_GetPerformanceCounter()-start)
                            * 1000.0 / (double)frequency;
                }
            }
        }
        for (int row = 0; row < height && ok; ++row)
            if (memcmp(tight + (size_t)row*tight_stride,
                       padded + (size_t)row*padded_stride, (size_t)tight_stride) != 0)
                ok = 0;
        if (ok) {
            for (int path = 0; path < 2; ++path) {
                qsort(times[path], 20, sizeof(double), compare_milliseconds);
                printf("CSB readback %dx%d scale=%.2f %s: p50=%.3fms p95=%.3fms renderer=%s\n",
                    width, height, scene_scale, path ? "staged" : "direct", times[path][10],
                    times[path][18], (const char *)glGetString(GL_RENDERER));
            }
        }
        csb_v22_gl_renderer_destroy(&renderer);
        free(tight); free(padded);
        if (!ok) return 0;
    }
    return 1;
}

/* Compare the topmost material at each source pixel centre before lighting.
 * Index 10 is transparent. G536 uses black leather. On G546 interpret
 * exterior black as a cast shadow and the notch at (2,4) as dark stone. */
static int check_fixed_item_projection(const uint8_t *graphics, size_t graphics_size,
                                       int graphic, CSB_V22_ActorPacket *scratch)
{
    static const struct {
        int graphic, width, height, bands;
        int palette[8];
        int (*build[2])(float *, size_t, int *);
    } models[] = {
        {481, 14, 13, 4, {15,1,0,13},
         {csb_v22_throwing_star_build, csb_v22_distant_throwing_star_build}},
        {520, 64, 14, 8, {5,3,0,15,1,12,12,12}, {csb_v22_mace_build, NULL}},
        {529, 73, 9, 4, {11,8,14,4}, {csb_v22_sceptre_build, csb_v22_distant_sceptre_build}},
        {531, 49, 4, 4, {12,12,8,5}, {csb_v22_dragon_spit_build, csb_v22_distant_dragon_spit_build}},
        {536, 24, 8, 4, {8,0,12,1}, {csb_v22_flamitt_build, csb_v22_distant_flamitt_build}},
        {541, 80, 15, 8, {5,3,0,12,0,1,13,2},
         {csb_v22_vorpal_blade_build, csb_v22_distant_vorpal_blade_build}},
        {542, 64, 10, 4, {5,3,12,0},
         {csb_v22_wood_club_build, csb_v22_distant_wood_club_build}},
        {543, 63, 19, 4, {13,12,2,1},
         {csb_v22_stone_club_build, csb_v22_distant_stone_club_build}},
        {546, 13, 7, 4, {13,12,2,1}, {csb_v22_rock_build, csb_v22_distant_rock_build}},
        {550, 62, 14, 8, {7,6,13,1,2,2,8,8},
         {csb_v22_serpent_staff_build, csb_v22_distant_serpent_staff_build}},
        {564, 32, 14, 4, {3,5,3,0}, {csb_v22_horn_build, csb_v22_distant_horn_build}},
        {573, 16, 15, 8, {8,11,5,0,4,4,4,4}, {csb_v22_corbum_build, csb_v22_distant_corbum_build}},
    };
    const size_t count = sizeof(models)/sizeof(models[0]);
    size_t model = 0;
    while (model < count && models[model].graphic != graphic) ++model;
    if (model == count) return 0;
    const int w = models[model].width, h = models[model].height;
    uint8_t source[80*15];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    if (!csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size, graphic,
            source, sizeof(source), &receipt) ||
        receipt.width != w || receipt.height != h) return 0;
    if (graphic == 541) {
        /* G541 uses black for both steel and shadow. Keep the established
         * lower contour by excluding just these shadow runs (row, x1, x2). */
        static const uint8_t shadow[][3] = {
            {5,24,24}, {8,21,21}, {8,35,37}, {8,56,60},
            {9,3,8}, {9,10,14}, {9,20,23}, {9,31,40}, {9,54,56}, {9,62,62},
            {10,4,14}, {10,20,24}, {10,29,32}, {10,39,41}, {10,51,52},
            {11,23,28}, {11,42,49}
        };
        for (size_t i = 0; i < sizeof(shadow)/sizeof(shadow[0]); ++i) {
            for (int x = shadow[i][1]; x <= shadow[i][2]; ++x) {
                int offset = shadow[i][0]*w+x;
                if (source[offset] != 0) return 0;
                source[offset] = 10;
            }
        }
    }
    if (graphic == 564) {
        /* Only the black runs beyond the horn are cast shadow. Preserve
         * every black sample enclosed by the rolled lip. */
        for (int y = 0; y < h; ++y) {
            for (int x = w-1; x >= 0; --x) {
                if (source[y*w+x] != 10 && source[y*w+x] != 0) break;
                source[y*w+x] = 10;
            }
        }
    }
    for (int distant = 0; distant <= 1; ++distant) {
        int n, samples = 0, shade_differences = 0;
        if (!models[model].build[distant]) break;
        if (!models[model].build[distant](scratch->vertices,
                sizeof(scratch->vertices)/sizeof(float), &n)) return 0;
        if (graphic == 481) {
            /* F0115:5741-5777 selects the unflipped G481 when flying
             * left. Put the visible X/Y broadside into the sample plane. */
            if (!csb_v22_throwing_star_flight_transform(scratch->vertices, n, 3, 0, 0))
                return 0;
            for (int i = 0; i < n; ++i) {
                float *v = scratch->vertices + 8*i;
                float z = v[2];
                v[2] = 0.5f-v[1];
                v[1] = z;
            }
        }
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
            int expected = source[y*w+x], actual = 10;
            /* G520 casts a shadow below the shaft and to the right of
             * the bevel. The other black pixels belong to the iron head. */
            if (graphic == 520 && expected == 0 &&
                ((y >= 11 && x < 54) || x+y >= 70)) expected = 10;
            /* G542 has a black knot and an enclosed split at (40,8).
             * The black pixels beyond the lower rim are cast shadow. */
            if (graphic == 542 && expected == 0 && y > 3 && !(x == 40 && y == 8))
                expected = 10;
            /* These weapons use black only for the cast shadow. */
            if ((graphic == 529 || graphic == 531 || graphic == 543 || graphic == 550) &&
                expected == 0)
                expected = 10;
            if (graphic == 546 && expected == 0) expected = (x == 2 && y == 4) ? 1 : 10;
            float top = -INFINITY;
            for (int i = 0; i < n; i += 3) {
                const float *a = scratch->vertices + 8*i, *b = a+8, *c = b+8;
                float bx = b[0]-a[0], bz = b[2]-a[2];
                float cx = c[0]-a[0], cz = c[2]-a[2];
                float dx = (x-(w-1)*0.5f)*0.9f/82-a[0];
                float dz = (y-(h-1)*0.5f)*0.9f/82-a[2];
                float det = bz*cx-bx*cz, u = dz*cx-dx*cz, v = bz*dx-bx*dz;
                if (det <= 0 || u < 0 || v < 0 || u+v > det) continue;
                float height = a[1]+(u*(b[1]-a[1])+v*(c[1]-a[1]))/det;
                if (height <= top) continue;
                if (!(a[3] >= 0 && a[3] < 1)) return 0;
                actual = models[model].palette[(int)(models[model].bands*a[3])];
                top = height;
            }
            /* The stone club's broad facets approximate the mottled
             * surface. Its contour must still match at every sample. */
            if (graphic == 543 && actual != 10 && expected != 10) {
                shade_differences += actual != expected;
            } else if (actual != expected) {
                fprintf(stderr, "G%d distant=%d (%d,%d) got=%d expected=%d\n",
                        graphic, distant, x, y, actual, expected);
                return 0;
            }
            samples += actual != 10;
        }
        if (graphic == 543) {
            printf("CSB G543 distant=%d: %d/%d shade differences\n",
                   distant, shade_differences, samples);
            if (shade_differences > 99) return 0;
        }
        printf("CSB G%d distant=%d: %d occupied samples, %d triangles\n",
               graphic, distant, samples, n/3);
    }
    return 1;
}

/* Cell 0 faces west as view cell 1. Compare D2 with an empty tile
 * and require pixel-exact D1 restoration after the return step. */
static int check_floor_distance(CSB_V22_GLViewport *viewport,
    const CSB_V1_BootProfile *profile, CSB_V1_RuntimeProfile *runtime,
    const uint8_t palette[16][3], const float projection[16],
    uint8_t *frame, const uint8_t *near_frame, uint8_t *empty,
    uint8_t *group, const uint8_t old_next[2], int graphic)
{
    size_t bytes = WIDTH*HEIGHT*4u, changed = 0;
    int near_x = runtime->party_x, quads;
    uint8_t handle[2] = {group[0], group[1]};
    runtime->party_x = runtime->party_state.PartyMapX = near_x + 1;
    int ok = csb_v22_gl_viewport_draw(viewport, profile, runtime, palette,
        projection, frame, bytes, WIDTH*4, &quads);
    memcpy(group, old_next, 2);
    if (ok && csb_v22_gl_viewport_draw(viewport, profile, runtime, palette,
            projection, empty, bytes, WIDTH*4, &quads)) {
        for (size_t i = 0; i < bytes; i += 4u)
            changed += memcmp(empty+i, frame+i, 3u) != 0;
    }
    runtime->party_x = runtime->party_state.PartyMapX = near_x;
    ok = changed >= 10 && csb_v22_gl_viewport_draw(viewport, profile, runtime,
        palette, projection, empty, bytes, WIDTH*4, &quads);
    memcpy(group, handle, 2);
    if (!ok || !csb_v22_gl_viewport_draw(viewport, profile, runtime, palette,
            projection, frame, bytes, WIDTH*4, &quads) ||
        memcmp(frame, near_frame, bytes)) return 0;
    printf("CSB Modern G%d D2: changed=%zu near restored=yes\n", graphic, changed);
    return 1;
}

/* ReDMCSB DUNVIEW.C G0219:1640 and F0115:5321-5324 select G624
 * for the side Couatl. Move a copy half a percent toward the eye
 * along each projection ray. Both copies have the same silhouette.
 * The hidden original must not pull focus through the nearer copy. */
static int check_hidden_couatl_focus(CSB_V22_GLRenderer *renderer,
    const CSB_V22_DrawPacket *scene, const CSB_V22_GLActorDraw *subject,
    const float projection[16], uint8_t *first, uint8_t *second, size_t pixels)
{
    CSB_V22_GLActorDraw pair[2] = {*subject, *subject};
    CSB_V22_ActorPacket *front;
    float eye[3];
    if (subject->packet->vertex_count > CSB_V22_ACTOR_PACKET_MAX_VERTICES ||
        !csb_v22_projection_eye(projection, eye)) {
        fprintf(stderr, "CSB Couatl focus: unsupported packet or projection\n");
        return 0;
    }
    front = malloc(sizeof(*front));
    if (!front) return 0;
    *front = *subject->packet;
    for (int i = 0; i < front->vertex_count; ++i) {
        float *v = front->vertices + i * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
        for (int c = 0; c < 3; ++c) v[c] = eye[c] + 0.995f * (v[c] - eye[c]);
    }
    pair[0].actor_key = 2;
    pair[0].packet = front;
    pair[0].dof_subject = pair[1].dof_subject = 0;
    int ok = csb_v22_gl_renderer_set_depth_of_field(renderer, 0.65f) &&
        csb_v22_gl_renderer_draw_with_actors(renderer, scene, pair, 2,
            projection, first, pixels, WIDTH * 4);
    pair[1].dof_subject = 1;
    ok = ok && csb_v22_gl_renderer_draw_with_actors(renderer, scene, pair, 2,
            projection, second, pixels, WIDTH * 4) && !memcmp(first, second, pixels);
    free(front);
    if (!ok) fputs("CSB hidden Couatl affected focus\n", stderr);
    return ok;
}

/* ReDMCSB DUNVIEW.C G0219:1640 and F0115:5321-5324 select G624.
 * Move a copy in front of the stationary side view at nearly the same
 * depth. Zero history weight leaves velocity active but isolates the
 * display gather. Vary only the stationary copy's emission between
 * trials and compare its influence with and without motion blur. */
static int check_couatl_motion(CSB_V22_GLRenderer *renderer,
    const CSB_V22_DrawPacket *scene, const CSB_V22_GLActorDraw *subject,
    const float projection[16], uint8_t *first, uint8_t *second, size_t bytes)
{
    CSB_V22_GLActorDraw pair[2] = {*subject, *subject};
    float eye[3];
    if (subject->packet->vertex_count > CSB_V22_ACTOR_PACKET_MAX_VERTICES ||
        !csb_v22_projection_eye(projection, eye)) return 0;
    CSB_V22_ActorPacket *front = malloc(sizeof(*front));
    uint8_t *plain = malloc(bytes), *lit = malloc(bytes);
    int ok = front && plain && lit &&
        csb_v22_gl_renderer_set_temporal_aa(renderer, 1) &&
        csb_v22_gl_renderer_set_temporal_weight(renderer, 0.0f) &&
        csb_v22_gl_renderer_set_bloom(renderer, 0.0f) &&
        csb_v22_gl_renderer_set_depth_of_field(renderer, 0.0f);
    pair[0].actor_key = 2;
    pair[0].packet = front;
    pair[1].emissive_bands = 15u;
    for (int scaled = 0; ok && scaled < 2; ++scaled) {
        size_t visible = 0, blurred = 0, leaks = 0;
        float scale = scaled ? 0.70f : 1.0f;
        uint8_t *frames[] = {plain, lit, first, second};
        ok = csb_v22_gl_renderer_set_scene_scale(renderer, scale);
        for (int trial = 0; ok && trial < 4; ++trial) {
            *front = *subject->packet;
            for (int i = 0; i < front->vertex_count; ++i) {
                float *v = front->vertices + i * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
                for (int c = 0; c < 3; ++c) v[c] = eye[c] + 0.995f * (v[c] - eye[c]);
                v[0] -= 0.09375f;
            }
            pair[1].emissive_strength = (trial & 1) ? 4.0f : 0.0f;
            ok = csb_v22_gl_renderer_reset_temporal_aa(renderer) &&
                 csb_v22_gl_renderer_set_motion_blur(renderer, trial >= 2 ? 1.0f : 0.0f) &&
                 csb_v22_gl_renderer_draw_with_actors(renderer, scene, pair, 2,
                     projection, frames[trial], bytes, WIDTH * 4);
            for (int i = 0; i < front->vertex_count; ++i)
                front->vertices[i * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS] += 0.125f;
            ok = ok && csb_v22_gl_renderer_draw_with_actors(renderer, scene, pair, 2,
                projection, frames[trial], bytes, WIDTH * 4);
        }
        if (ok) for (size_t p = 0; p < bytes; p += 4) {
            blurred += memcmp(plain+p, first+p, 3) != 0;
            if (memcmp(plain+p, lit+p, 3)) {
                ++visible;
                continue;
            }
            /* The unblurred SDR control can hide sub-code differences
             * in linear color. Allow one step after tone mapping. */
            for (int c = 0; c < 3; ++c)
                if (abs(first[p+c] - second[p+c]) > 1) { ++leaks; break; }
        }
        printf("CSB G624 motion at %.2f: exposed=%zu blurred=%zu leaks=%zu\n",
               scale, visible, blurred, leaks);
        ok = ok && visible > 100 && blurred > 100 && !leaks;
    }
    free(plain);
    free(lit);
    free(front);
    return ok && csb_v22_gl_renderer_set_motion_blur(renderer, 0.0f) &&
           csb_v22_gl_renderer_set_bloom(renderer, 0.04f) &&
           csb_v22_gl_renderer_set_temporal_weight(renderer, 0.85f);
}

/* G624 uses the same side silhouette as the hidden focus check above.
 * Move the nearer copy to the right by a tile. Only its emission changes
 * between trials. Its old shading must not follow the newly exposed copy
 * on the left, even inside the depth tolerance. */
static int check_temporal_reveal(CSB_V22_GLRenderer *renderer,
    const CSB_V22_DrawPacket *scene, const CSB_V22_GLActorDraw *subject,
    const float projection[16], uint8_t *first, uint8_t *second, size_t bytes)
{
    CSB_V22_GLActorDraw pair[2] = {*subject, *subject};
    float eye[3];
    if (subject->packet->vertex_count > CSB_V22_ACTOR_PACKET_MAX_VERTICES ||
        !csb_v22_projection_eye(projection, eye)) return 0;
    CSB_V22_ActorPacket *front = malloc(sizeof(*front));
    uint8_t *covered = malloc(bytes);
    int ok = front && covered &&
        csb_v22_gl_renderer_set_temporal_aa(renderer, 1) &&
        csb_v22_gl_renderer_set_depth_of_field(renderer, 0.0f);
    pair[0].actor_key = 2;
    pair[0].packet = front;
    pair[0].emissive_bands = 15u;
    for (int scaled = 0; ok && scaled < 2; ++scaled) {
        size_t visible = 0, leaked = 0, moved = 0;
        float scale = scaled ? 0.70f : 1.0f;
        ok = csb_v22_gl_renderer_set_scene_scale(renderer, scale);
        for (int lit = 0; ok && lit < 2; ++lit) {
            *front = *subject->packet;
            for (int i = 0; i < front->vertex_count; ++i) {
                float *v = front->vertices + i * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
                for (int c = 0; c < 3; ++c) v[c] = eye[c] + 0.995f * (v[c] - eye[c]);
            }
            pair[0].emissive_strength = lit ? 4.0f : 0.0f;
            ok = csb_v22_gl_renderer_reset_temporal_aa(renderer) &&
                 csb_v22_gl_renderer_draw_with_actors(renderer, scene, pair, 2,
                     projection, lit ? second : covered, bytes, WIDTH * 4);
            if (ok && lit) for (size_t p = 0; p < bytes; p += 4)
                if ((p/4) % WIDTH < WIDTH/2)
                    visible += memcmp(covered+p, second+p, 3) != 0;
            for (int i = 0; i < front->vertex_count; ++i)
                front->vertices[i * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS] += 1.0f;
            ok = ok && csb_v22_gl_renderer_draw_with_actors(renderer, scene, pair, 2,
                projection, lit ? second : first, bytes, WIDTH * 4);
        }
        if (ok) for (size_t p = 0; p < bytes; p += 4) {
            int diff = memcmp(first+p, second+p, 3) != 0;
            if ((p/4) % WIDTH < WIDTH/2) leaked += diff;
            else moved += diff;
        }
        printf("CSB G624 reveal at %.2f: covered=%zu moved=%zu leaked=%zu\n",
               scale, visible, moved, leaked);
        ok = ok && visible > 100 && moved > 100 && !leaked;
        for (size_t p = 3; ok && p < bytes; p += 4)
            ok = first[p] == 255 && second[p] == 255;
    }
    /* The shared HDR compositor must receive opaque pixels too. */
    if (ok) {
        float *linear = malloc(bytes * sizeof(*linear));
        ok = linear && csb_v22_gl_renderer_set_hdr_output(renderer, 4.0f) &&
             csb_v22_gl_renderer_shared_output(renderer, 1) &&
             csb_v22_gl_renderer_draw_with_actors(renderer, scene, pair, 2,
                 projection, NULL, 0, 0) &&
             csb_v22_gl_renderer_read_hdr(renderer, linear, bytes);
        for (size_t p = 3; ok && p < bytes; p += 4) ok = linear[p] == 1.0f;
        free(linear);
    }
    free(covered);
    free(front);
    return ok;
}

/* Pan the G624 scene one output pixel per frame. Offsetting clip x by
 * a multiple of clip w gives a known translation at every depth. Ignore
 * the newly exposed borders and measure a full eight-frame jitter cycle. */
static int check_temporal_pan(CSB_V22_GLRenderer *renderer,
    const CSB_V22_DrawPacket *scene, const CSB_V22_GLActorDraw *actor,
    const float projection[16], uint8_t *previous, uint8_t *current, size_t bytes)
{
    if (!csb_v22_gl_renderer_set_depth_of_field(renderer, 0.0f) ||
        !csb_v22_gl_renderer_set_temporal_aa(renderer, 1)) return 0;
    for (int scaled = 0; scaled < 2; ++scaled) {
        uint64_t aligned = 0, unaligned = 0;
        float scale = scaled ? 0.70f : 1.0f;
        if (!csb_v22_gl_renderer_set_scene_scale(renderer, scale) ||
            !csb_v22_gl_renderer_reset_temporal_aa(renderer)) return 0;
        for (int frame = -8; frame < 8; ++frame) {
            float pan[16];
            memcpy(pan, projection, sizeof(pan));
            for (int k = 0; k < 16; k += 4)
                pan[k] += (2.0f * frame / WIDTH) * projection[k+3];
            if (!csb_v22_gl_renderer_draw_with_actors(renderer, scene, actor, 1,
                    pan, current, bytes, WIDTH * 4)) return 0;
            if (frame >= 0) {
                for (int y = 16; y < HEIGHT-16; ++y) for (int x = 16; x < WIDTH-16; ++x) {
                    int p = (y*WIDTH+x)*4;
                    for (int c = 0; c < 3; ++c) {
                        aligned += abs(current[p+c]-previous[p+c-4]);
                        unaligned += abs(current[p+c]-previous[p+c]);
                    }
                }
            }
            uint8_t *tmp = previous;
            previous = current;
            current = tmp;
        }
        double samples = 8.0 * (WIDTH-32) * (HEIGHT-32) * 3;
        printf("CSB G624 temporal pan at %.2f: aligned=%.4f unaligned=%.4f\n",
               scale, aligned/samples, unaligned/samples);
        /* Matching the known pan should remove at least a third of the
         * inter-frame difference while preserving a visible moving image. */
        if (unaligned < samples || 3 * aligned >= 2 * unaligned) return 0;
    }
    return 1;
}

int main(int argc, char **argv)
{
    /* Baseline comparisons use source materials even in a bundled build. */
    SDL_setenv_unsafe("FIRESTAFF_CSB_PBR_DIR", "", 1);
    SDL_setenv_unsafe("FIRESTAFF_CSB_HDRI", "", 1);
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile *runtime = NULL;
    CSB_V1_BootProfile *profile = NULL;
    CSB_V22_LiveMaterialF31 *material = NULL;
    CSB_V22_LiveMaterialF31 *recolored = NULL;
    CSB_V22_GLRenderer renderer = {0};
    CSB_V22_GLViewport viewport = {0};
    CSB_V22_GLSession session = {0};
    CSB_V22_DrawPacket packet;
    CSB_V22_MummyMesh *mummy_mesh = NULL;
    CSB_V22_ActorPacket *actor_packet = NULL;
    CSB_V22_ActorPacket *group_packets = NULL;
    CSB_V22_GLActorDraw group_draws[CSB_V22_GL_MAX_ACTORS] = {0};
    CSB_V22_SceneSnapshot active_snapshot;
    CSB_V22_SceneThings active_things, active_resolved;
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    uint8_t *graphics = NULL, *executable = NULL;
    uint8_t *first = NULL, *second = NULL, *saved = NULL;
    uint8_t palette[256][3];
    uint8_t initial_palette[16][3];
    uint8_t changed_palette[16][3];
    uint8_t mummy_rgba[CSB_V22_F31_MUMMY_FRONT_RGBA_BYTES];
    uint8_t mummy_detail[CSB_V22_GL_MAX_ACTORS][CSB_V22_BOB_TEXTURE_BYTES];
    uint8_t active_rgba[CSB_V22_GL_MAX_ACTORS]
                       [CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    float environment[CSB_V22_ENV_FLOATS];
    float recolored_environment[CSB_V22_ENV_FLOATS];
    float view_projection[16] = {0};
    size_t graphics_size = 0, executable_size = 0;
    size_t pixels, i, changed = 0, transitions = 0, palette_changed = 0;
    size_t atmosphere_changed = 0;
    size_t bloom_changed = 0;
    size_t contact_changed = 0;
    size_t reflection_changed = 0;
    size_t diffuse_ibl_changed = 0;
    size_t integrated_reflection_changed = 0;
    size_t temporal_changed = 0;
    size_t temporal_blend_changed = 0;
    size_t camera_reprojection_changed = 0;
    size_t motion_blur_changed = 0;
    size_t actor_motion_blur_changed = 0;
    size_t viewport_motion_changed = 0;
    size_t viewport_contact_changed = 0;
    size_t viewport_temporal_changed = 0;
    size_t exposure_changed = 0;
    size_t actor_changed = 0;
    size_t group_changed = 0;
    size_t crowded_changed = 0;
    size_t active_changed = 0;
    size_t turn_changed = 0;
    size_t rock_changed = 0;
    size_t rock_attack_changed = 0;
    size_t screamer_changed = 0;
    size_t screamer_attack_changed = 0;
    size_t ghost_changed = 0;
    size_t ghost_attack_changed = 0;
    size_t ghost_mirror_changed = 0, ghost_attack_mirror_changed = 0;
    size_t skeleton_changed = 0;
    size_t skeleton_side_changed = 0;
    size_t skeleton_back_changed = 0;
    size_t skeleton_attack_changed = 0;
    size_t golem_changed = 0;
    size_t golem_side_changed = 0;
    size_t golem_back_changed = 0;
    size_t golem_attack_changed = 0;
    size_t flame_changed = 0;
    size_t flame_attack_changed = 0;
    size_t flame_mirror_changed = 0;
    size_t couatl_changed = 0;
    size_t couatl_side_changed = 0;
    size_t couatl_back_changed = 0;
    size_t couatl_attack_changed = 0;
    size_t vexirk_changed = 0;
    size_t vexirk_side_changed = 0;
    size_t vexirk_back_changed = 0;
    size_t vexirk_attack_changed = 0;
    size_t worm_changed = 0;
    size_t worm_side_changed = 0;
    size_t worm_back_changed = 0;
    size_t worm_attack_changed = 0;
    size_t trolin_changed = 0;
    size_t trolin_side_changed = 0;
    size_t trolin_back_changed = 0;
    size_t trolin_attack_changed = 0;
    size_t wasp_changed = 0;
    size_t wasp_side_changed = 0;
    size_t wasp_back_changed = 0;
    size_t wasp_attack_changed = 0;
    size_t armour_changed = 0;
    size_t armour_side_changed = 0;
    size_t armour_back_changed = 0;
    size_t armour_attack_changed = 0;
    size_t water_changed = 0;
    size_t water_attack_changed = 0;
    size_t water_mirror_changed = 0;
    size_t scroll_changed = 0;
    size_t scroll_viewport_changed = 0;
    size_t potion_viewport_changed = 0;
    size_t chest_viewport_changed = 0;
    size_t explosion_viewport_changed = 0;
    size_t fireball_viewport_changed = 0;
    uint64_t cached_uploads = 0;
    int quads, entrance_quads;
    int viewport_quads = -1;
    int active_quads = 0;
    int rock_quads = 0;
    int active_actor_count = 0;
    int runtime_initialized = 0;
    int bench = argc == 5 && strcmp(argv[4], "--bench") == 0;
    int bench_actors = argc == 5 &&
                       strcmp(argv[4], "--bench-actors") == 0;
    int bench_crowded = argc == 5 &&
                        strcmp(argv[4], "--bench-crowded") == 0;
    int bench_ghost = argc == 5 &&
                      strcmp(argv[4], "--bench-ghost") == 0;
    int bench_skeleton = argc == 5 &&
                         strcmp(argv[4], "--bench-skeleton") == 0;
    int bench_couatl = argc == 5 &&
                       strcmp(argv[4], "--bench-couatl") == 0;
    int all_floor = argc == 5 &&
                    strcmp(argv[4], "--all-floor") == 0;
    int bench_rock = argc == 5 &&
                     strcmp(argv[4], "--bench-rock") == 0;
    int bench_temporal = argc == 5 &&
                         strcmp(argv[4], "--bench-temporal") == 0;
    int bench_motion = argc == 5 &&
                       strcmp(argv[4], "--bench-motion") == 0;
    int bench_bridge = argc == 5 &&
                       strcmp(argv[4], "--bench-bridge") == 0;
    int bench_palette = argc == 5 &&
                        strcmp(argv[4], "--bench-palette") == 0;
    int ok = 0, skipped = 0;
    if (argc < 4 || argc > 13) {
        fputs("usage: probe original-DUNGEON.DAT original-GRAPHICS.DAT original-CHTW.EXP [reference.ppm [low-exposure.ppm [actor.ppm [active.ppm [turned.ppm [temporal.ppm [motion.ppm [actor-motion.ppm]]]]]]] | --bench | --bench-actors | --bench-crowded | --bench-ghost | --bench-skeleton | --all-floor | --bench-temporal | --bench-motion | --bench-bridge | --bench-palette | --bench-readback | --bench-live-4k | --bench-live-32-9 | --bench-4k | --bench-32-9 | --bench-4k-shared | --bench-32-9-shared | --bench-motion-4k-shared | --bench-motion-32-9-shared | --check-live-scale]\n",
              stderr);
        return 2;
    }
    /* Missing local media is a CTest skip, never a parity pass. */
    for (int i = 1; i <= 3; ++i) {
        FILE *media = fopen(argv[i], "rb");
        if (!media) return 77;
        fclose(media);
    }
    memset(&dungeon, 0, sizeof(dungeon));
    graphics = read_bounded(argv[2], &graphics_size);
    executable = read_bounded(argv[3], &executable_size);
    runtime = (CSB_V1_RuntimeProfile *)calloc(1, sizeof(*runtime));
    profile = (CSB_V1_BootProfile *)calloc(1, sizeof(*profile));
    pixels = (size_t)WIDTH * HEIGHT * 4u;
    first = (uint8_t *)malloc(pixels);
    second = (uint8_t *)malloc(pixels);
    saved = (uint8_t *)malloc(pixels);
    mummy_mesh = (CSB_V22_MummyMesh *)malloc(sizeof(*mummy_mesh));
    actor_packet = (CSB_V22_ActorPacket *)malloc(sizeof(*actor_packet));
    group_packets = (CSB_V22_ActorPacket *)calloc(
        CSB_V22_GL_MAX_ACTORS, sizeof(*group_packets));
    if (!graphics || !executable || !runtime || !profile || !first || !second ||
        !saved || !mummy_mesh || !actor_packet || !group_packets ||
        csb_v1_dungeon_load_from_file(&dungeon, argv[1]) != 0 ||
        !csb_v22_fmtowns_base_palette_rgb6(
            executable, executable_size, 0, palette)) goto cleanup;
    profile->fmtowns_graphics_bytes = graphics;
    profile->fmtowns_graphics_size = graphics_size;
    profile->fmtowns_executable_bytes = executable;
    profile->fmtowns_executable_size = executable_size;
    memcpy(initial_palette, palette, sizeof(initial_palette));
    csb_v1_runtime_init(runtime, NULL);
    runtime_initialized = 1;
    if (!csb_v22_live_material_build_f31(
            profile, (const uint8_t (*)[3])palette, &material) ||
        !csb_v22_source_environment_build(
            material->albedo_rgba, sizeof(material->albedo_rgba),
            material->rects, environment, CSB_V22_ENV_FLOATS)) goto cleanup;
    runtime->dungeon_handle = &dungeon;
    runtime->current_level = 0;
    runtime->party_x = 8;
    runtime->party_y = 15;
    runtime->party_dir = 3;
    if (!build_packet(runtime, material, &packet, &quads) || quads != PROBE_SCENE_QUADS)
        goto cleanup;
    if (!SDL_Init(SDL_INIT_VIDEO)) { skipped = 1; goto cleanup; }
    if (argc == 5 && strcmp(argv[4], "--check-shared-output") == 0) {
        profile->variant_id = strstr(argv[3], "CHTWJ") ? CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
        SDL_unsetenv_unsafe("FIRESTAFF_CSB_RENDER_SCALE");
        SDL_setenv_unsafe("FIRESTAFF_CSB_DYNAMIC_SCALE", "1", 1);
        if (!csb_v22_gl_session_shared_extent_supported(1280, 720) ||
            !csb_v22_gl_session_shared_extent_supported(448, 272) ||
            csb_v22_gl_session_shared_extent_supported(0, 0)) goto cleanup;
        ok = check_shared_output(profile, runtime, initial_palette, 1280, 720);
        if (ok != 1) {
            if (ok == 77) { skipped = 1; ok = 0; }
            goto cleanup;
        }
        ok = 0;
        SDL_setenv_unsafe("FIRESTAFF_CSB_DYNAMIC_SCALE", "0", 1);
        if (!csb_v22_gl_session_shared_extent_supported(1280, 720)) goto cleanup;
        ok = check_shared_output(profile, runtime, initial_palette, 448, 272);
        if (ok == 77) { skipped = 1; ok = 0; }
        goto cleanup;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                        SDL_GL_CONTEXT_PROFILE_CORE);
    window = SDL_CreateWindow("CSB V2.2 runtime GL probe", WIDTH, HEIGHT,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(context = SDL_GL_CreateContext(window))) {
        skipped = 1; goto cleanup;
    }
    if (!csb_v22_gl_renderer_create(
            &renderer, WIDTH, HEIGHT, material->albedo_rgba,
            sizeof(material->albedo_rgba), material->detail_rgba,
            sizeof(material->detail_rgba), environment,
            CSB_V22_ENV_FLOATS) ||
        !csb_v22_gl_renderer_set_exposure(&renderer, 1.0f)) goto cleanup;
    {
        float eye[3];
        if (!csb_v22_gl_frame_bridge_projection(WIDTH, HEIGHT, view_projection) ||
        !csb_v22_projection_eye(view_projection, eye) ||
        fabsf(eye[0]) > 0.0001f ||
        fabsf(eye[1] - CSB_V22_PROJECTION_EYE_Y) > 0.0001f ||
        fabsf(eye[2] - (float)CSB_V22_PROJECTION_EYE_Z_NUM /
                            CSB_V22_PROJECTION_EYE_Z_DEN) > 0.0001f ||
        view_projection[10] >= 0.0f || view_projection[14] <= 0.0f ||
        csb_v22_gl_frame_bridge_projection(0, HEIGHT, view_projection) ||
        csb_v22_gl_frame_bridge_projection(WIDTH, 0, view_projection) ||
        csb_v22_gl_frame_bridge_projection(WIDTH, HEIGHT, NULL)) goto cleanup;
    }
    if (argc == 5 && strcmp(argv[4], "--check-shared-source-luma") == 0) {
        const char *maps = getenv("FIRESTAFF_CSB_PBR_TEST_DIR");
        uint8_t dark_palette[256][3];
        int tx = -1, ty = -1;
        size_t bright_sum = 0, dark_sum = 0;
        if (!maps || !maps[0]) { skipped = 1; goto cleanup; }
        if (!csb_v22_fmtowns_base_palette_rgb6(executable, executable_size, 5,
                                                dark_palette) ||
            !csb_v22_live_material_build_f31(profile,
                (const uint8_t (*)[3])dark_palette, &recolored)) goto cleanup;
        /* Select a source white wall texel which becomes gray in row five.
         * Constant UV and vertical normals isolate the palette response. */
        for (int r = 0; r < 3 && tx < 0; ++r) {
            const CSB_V22_AtlasRect *a = &material->rects[r];
            int x0 = (int)lroundf(a->u0 * 512 - 0.5f);
            int y0 = (int)lroundf(a->v0 * 512 - 0.5f);
            for (int y = y0; y < y0 + a->height && tx < 0; ++y)
                for (int x = x0; x < x0 + a->width; ++x) {
                    size_t k = ((size_t)y * 512 + x) * 4;
                    const uint8_t *b = material->albedo_rgba + k;
                    const uint8_t *d = recolored->albedo_rgba + k;
                    if (b[0] == 255 && b[1] == 255 && b[2] == 255 &&
                        b[3] == 255 && d[0] == d[1] && d[1] == d[2] &&
                        d[0] > 0 && d[0] < 128) {
                        tx = x; ty = y; break;
                    }
                }
        }
        if (tx < 0) goto cleanup;
        for (int v = 0; v < packet.vertex_count; ++v) {
            packet.vertices[v*8+3] = (tx + 0.5f) / 512.0f;
            packet.vertices[v*8+4] = (ty + 0.5f) / 512.0f;
            packet.vertices[v*8+5] = 0.0f;
            packet.vertices[v*8+6] = 0.0f;
            packet.vertices[v*8+7] = 1.0f;
        }
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                saved, pixels, WIDTH*4) ||
            !csb_v22_gl_renderer_load_shared_dungeon(&renderer, maps, material->rects) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                first, pixels, WIDTH*4) ||
            !csb_v22_gl_renderer_update_materials(&renderer, recolored->albedo_rgba,
                sizeof(recolored->albedo_rgba), recolored->detail_rgba,
                sizeof(recolored->detail_rgba), environment, CSB_V22_ENV_FLOATS) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                second, pixels, WIDTH*4)) goto cleanup;
        for (size_t k = 0; k < pixels; k += 4) {
            bright_sum += first[k] + first[k+1] + first[k+2];
            dark_sum += second[k] + second[k+1] + second[k+2];
        }
        if (dark_sum >= bright_sum ||
            !csb_v22_gl_renderer_update_materials(&renderer, material->albedo_rgba,
                sizeof(material->albedo_rgba), material->detail_rgba,
                sizeof(material->detail_rgba), environment, CSB_V22_ENV_FLOATS))
            goto cleanup;
        csb_v22_gl_renderer_unload_shared_dungeon(&renderer);
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                second, pixels, WIDTH*4) || memcmp(saved, second, pixels)) goto cleanup;
        printf("CSB shared source luminance: bright=%zu dark=%zu fallback=exact\n",
               bright_sum, dark_sum);
        ok = 1;
        goto cleanup;
    }
    if (argc == 5 && strcmp(argv[4], "--check-dungeon-background") == 0) {
        /* Project the original-media scene outside the viewport so the
         * clear color can be checked independently of scene materials. */
        const float outside[16] = {
            0, 0, 0, 0, 0, 0, 0, 0,
            0, 0, 0, 0, 4, 0, 0, 1
        };
        size_t dark = 0, changed = 0;
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, outside,
                                      first, pixels, WIDTH*4) ||
            !csb_v22_gl_renderer_set_background(&renderer, 0, 0, 0) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet, outside,
                                      second, pixels, WIDTH*4) ||
            csb_v22_gl_renderer_set_background(&renderer, -1, 0, 0) ||
            csb_v22_gl_renderer_set_background(&renderer, NAN, 0, 0))
            goto cleanup;
        for (size_t p = 0; p < pixels; p += 4) {
            dark += second[p] == 0 && second[p+1] == 0 && second[p+2] == 0;
            changed += memcmp(first+p, second+p, 3) != 0;
        }
        if (dark != pixels/4 || changed != pixels/4 ||
            !csb_v22_gl_renderer_set_background(&renderer, 0.02f, 0.03f, 0.05f) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet, outside,
                                      second, pixels, WIDTH*4) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB dungeon background: black=%zu changed=%zu restored=yes\n",
               dark, changed);
        ok = 1;
        goto cleanup;
    }
    if (argc == 5 && strcmp(argv[4], "--check-rockpile-attack") == 0) {
        ok = check_rockpile_attack(&renderer, &packet, view_projection, palette,
            graphics, graphics_size, first, second, pixels);
        goto cleanup;
    }
    if (argc == 5 && strcmp(argv[4], "--check-golem-index") == 0) {
        ok = check_golem_index(&renderer, &packet, view_projection, palette,
                               first, second, saved, pixels);
        goto cleanup;
    }
    if (argc == 5 && strcmp(argv[4], "--check-planar-reflection") == 0) {
        ok = check_planar_reflection(&renderer, &packet, view_projection,
                                     first, second, saved, pixels);
        goto cleanup;
    }
    if (argc == 5 && (!strcmp(argv[4], "--bench-live-4k") ||
                      !strcmp(argv[4], "--bench-live-32-9"))) {
        int wide = !strcmp(argv[4], "--bench-live-32-9");
        profile->variant_id = strstr(argv[3], "CHTWJ")
            ? CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
        runtime->variant_id = profile->variant_id;
        if (csb_v1_dungeon_initialize_new_game_sft_pc34(&dungeon) ||
            csb_v1_dungeon_initialize_new_game_things_pc34(&dungeon) ||
            !csb_v1_dungeon_initial_party_pose_pc34(&dungeon,
                &runtime->current_level, &runtime->party_x, &runtime->party_y,
                &runtime->party_dir)) goto cleanup;
        ok = bench_live_extent(profile, runtime, initial_palette,
                               wide ? 7680 : 3840, 2160);
        goto cleanup;
    }
    if (argc == 5 && (!strcmp(argv[4], "--bench-motion-4k-shared") ||
                      !strcmp(argv[4], "--bench-motion-32-9-shared"))) {
        int wide = !strcmp(argv[4], "--bench-motion-32-9-shared");
        CSB_V22_GLActorDraw subject = {0};
        if (!csb_v22_fmtowns_couatl_aspect_build(graphics, graphics_size,
                palette, CSB_V22_F31_COUATL_SIDE, active_rgba[0], sizeof(active_rgba[0]),
                &subject.width, &subject.height)) goto cleanup;
        subject.rgba = active_rgba[0];
        subject.rgba_size = (size_t)subject.width * subject.height * 4u;
        if (!csb_v22_mummy_mesh_build(subject.rgba, subject.rgba_size,
                subject.width, subject.height, mummy_mesh)) goto cleanup;
        ok = bench_motion_extent(&packet, material, environment, wide ? 7680 : 3840,
                                 mummy_mesh, subject, group_packets);
        goto cleanup;
    }
    if (argc == 5 && (!strcmp(argv[4], "--bench-4k") ||
                      !strcmp(argv[4], "--bench-32-9") ||
                      !strcmp(argv[4], "--bench-4k-shared") ||
                      !strcmp(argv[4], "--bench-32-9-shared"))) {
        int wide = !strncmp(argv[4], "--bench-32-9", 12);
        int shared = strstr(argv[4], "-shared") != NULL;
        ok = bench_output_extent(&packet, material, environment,
                                  wide ? 7680 : 3840, 2160, shared);
        goto cleanup;
    }
    if (argc == 5 && strcmp(argv[4], "--check-wide-extent") == 0) {
        ok = check_wide_extent(&packet, material, environment);
        goto cleanup;
    }
    if (argc == 5 && strcmp(argv[4], "--bench-scene-scale") == 0) {
        ok = bench_scene_scale(&packet, material, environment);
        goto cleanup;
    }
    if (argc == 5 && strcmp(argv[4], "--bench-readback") == 0) {
        ok = bench_readback(&packet, material, environment);
        goto cleanup;
    }
    if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                   first, pixels, WIDTH*4) ||
        !check_scene_scale(&packet, material, environment, view_projection,
                           first, second, saved, pixels)) goto cleanup;
    if (argc == 5 && strcmp(argv[4], "--check-source-light") == 0) {
        uint8_t old_row = runtime->dungeon_view_palette_index;
        size_t changed = 0;
        /* Hold the RGB6 palette constant to isolate the Modern specular
         * modulation driven by the source-owned F0337 row. */
        if (!csb_v22_gl_viewport_open(&viewport, WIDTH, HEIGHT, profile, initial_palette))
            goto cleanup;
        runtime->dungeon_view_palette_index = 0;
        if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH*4, &viewport_quads)) {
            runtime->dungeon_view_palette_index = old_row;
            goto cleanup;
        }
        runtime->dungeon_view_palette_index = 5;
        if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH*4, &viewport_quads)) {
            runtime->dungeon_view_palette_index = old_row;
            goto cleanup;
        }
        for (size_t p = 0; p < pixels; p += 4)
            changed += memcmp(first+p, second+p, 3) != 0;
        runtime->dungeon_view_palette_index = 0;
        if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH*4, &viewport_quads)) {
            runtime->dungeon_view_palette_index = old_row;
            goto cleanup;
        }
        runtime->dungeon_view_palette_index = old_row;
        if (!changed || memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB source light: changed=%zu restored=yes\n", changed);
        ok = 1;
        goto cleanup;
    }
    if (argc == 5 && strcmp(argv[4], "--check-live-scale") == 0) {
        SDL_setenv_unsafe("FIRESTAFF_CSB_RENDER_SCALE", "1", 1);
        if (!csb_v22_gl_viewport_open(&viewport, WIDTH, HEIGHT, profile, initial_palette) ||
            !csb_v22_gl_viewport_draw(&viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH*4, &viewport_quads)) goto cleanup;
        csb_v22_gl_viewport_close(&viewport);
        SDL_setenv_unsafe("FIRESTAFF_CSB_RENDER_SCALE", "0.75", 1);
        if (!csb_v22_gl_viewport_open(&viewport, WIDTH, HEIGHT, profile, initial_palette) ||
            !csb_v22_gl_viewport_draw(&viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH*4, &viewport_quads) ||
            viewport_quads != PROBE_SCENE_QUADS || memcmp(first, second, pixels) == 0) goto cleanup;
        csb_v22_gl_viewport_close(&viewport);
        SDL_setenv_unsafe("FIRESTAFF_CSB_RENDER_SCALE", "invalid", 1);
        if (!csb_v22_gl_viewport_open(&viewport, WIDTH, HEIGHT, profile, initial_palette) ||
            !csb_v22_gl_viewport_draw(&viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH*4, &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        puts("CSB live scene scale: scaled=changed invalid=native");
        ok = 1;
        goto cleanup;
    }
    {
        /* Reallocate scene targets at reduced resolution, then restore
         * native output. Invalid scales must leave the renderer usable. */
        size_t scaled_pixels = 0;
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                       first, pixels, WIDTH * 4) ||
            csb_v22_gl_renderer_set_scene_scale(&renderer, 0.49f) ||
            !csb_v22_gl_renderer_set_scene_scale(&renderer, 0.70f) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                       second, pixels, WIDTH * 4)) goto cleanup;
        for (size_t p = 0; p < pixels; p += 4)
            scaled_pixels += memcmp(first + p, second + p, 3) != 0;
        {
            size_t contact_pixels = 0;
            if (!csb_v22_gl_renderer_set_contact_occlusion(&renderer, 0.0f) ||
                !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                           saved, pixels, WIDTH * 4)) goto cleanup;
            for (size_t p = 0; p < pixels; p += 4)
                contact_pixels += memcmp(second + p, saved + p, 3) != 0;
            if (contact_pixels < 100 ||
                !csb_v22_gl_renderer_set_contact_occlusion(&renderer, 0.3f) ||
                !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                           saved, pixels, WIDTH * 4) ||
                memcmp(second, saved, pixels) != 0) goto cleanup;
        }
        if (scaled_pixels < 100 ||
            !csb_v22_gl_renderer_set_scene_scale(&renderer, 1.0f) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                       second, pixels, WIDTH * 4) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB scene target resize: changed=%zu native_restored=yes\n",
               scaled_pixels);
    }
    {
        /* A resize must start a fresh temporal sequence, even when returning
         * to the original dimensions. */
        if (!csb_v22_gl_renderer_set_temporal_aa(&renderer, 1) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                       first, pixels, WIDTH * 4) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                       second, pixels, WIDTH * 4) ||
            !csb_v22_gl_renderer_set_scene_scale(&renderer, 0.70f) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                       second, pixels, WIDTH * 4) ||
            !csb_v22_gl_renderer_set_scene_scale(&renderer, 1.0f) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                       second, pixels, WIDTH * 4) ||
            memcmp(first, second, pixels) != 0 ||
            !csb_v22_gl_renderer_set_temporal_aa(&renderer, 0)) goto cleanup;
        puts("CSB scene target resize: temporal_history_reset=yes");
    }
    if (!check_door_section(&renderer, runtime, material, view_projection,
                            first, second, pixels)) goto cleanup;
    if (!check_mirrored_normal(&renderer, material, view_projection,
                               environment, first, second, pixels))
        goto cleanup;
    if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  first, pixels, WIDTH * 4) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4) ||
        memcmp(first, second, pixels) != 0 ||
        !write_capture(argc >= 5 && strncmp(argv[4], "--", 2) != 0
                           ? argv[4] : NULL, first))
        goto cleanup;
    {
        /* Keep the same original pose and change only MAP.D's door sets.
         * The rendered source panels must differ and restoration must be exact. */
        int old0 = dungeon.map_door_set0[0], old1 = dungeon.map_door_set1[0];
        size_t differences[4] = {0};
        for (int set = 0; set < 4; ++set) {
            dungeon.map_door_set0[0] = dungeon.map_door_set1[0] = set;
            if (!build_packet(runtime, material, &packet, &quads) ||
                quads != PROBE_SCENE_QUADS ||
                !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                           second, pixels, WIDTH * 4)) goto cleanup;
            if (set == 0) memcpy(saved, second, pixels);
            for (i = 0; i < pixels; i += 4)
                differences[set] += memcmp(saved + i, second + i, 3u) != 0;
            if (set && differences[set] < 100u) goto cleanup;
        }
        dungeon.map_door_set0[0] = old0;
        dungeon.map_door_set1[0] = old1;
        if (!build_packet(runtime, material, &packet, &quads) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                       second, pixels, WIDTH * 4) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB source door sets: changed=%zu/%zu/%zu restored=yes\n",
               differences[1], differences[2], differences[3]);
    }
    {
        const char *hdr_path = getenv("FIRESTAFF_CSB_HDRI_TEST");
        if (hdr_path && hdr_path[0]) {
            float hdr[CSB_V22_ENV_FLOATS], invalid[CSB_V22_ENV_FLOATS];
            int bright = 0;
            if (!csb_v22_source_environment_load_pfm(
                    hdr_path, hdr, CSB_V22_ENV_FLOATS)) goto cleanup;
            for (int i = 0; i < CSB_V22_ENV_FLOATS; ++i)
                if (hdr[i] > 1.0f) bright = 1;
            memcpy(invalid, hdr, sizeof(hdr));
            invalid[0] = CSB_V22_ENV_MAX_RADIANCE + 1.0f;
            if (!bright ||
                csb_v22_source_environment_load_pfm(
                    "missing-dungeon-light.pfm", invalid, CSB_V22_ENV_FLOATS) ||
                csb_v22_gl_renderer_update_materials(
                    &renderer, material->albedo_rgba, sizeof(material->albedo_rgba),
                    material->detail_rgba, sizeof(material->detail_rgba),
                    invalid, CSB_V22_ENV_FLOATS) ||
                !csb_v22_gl_renderer_update_materials(
                    &renderer, material->albedo_rgba, sizeof(material->albedo_rgba),
                    material->detail_rgba, sizeof(material->detail_rgba),
                    hdr, CSB_V22_ENV_FLOATS) ||
                !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                    second, pixels, WIDTH * 4) ||
                memcmp(first, second, pixels) == 0) goto cleanup;
            memcpy(saved, second, pixels);
            if (csb_v22_gl_renderer_set_environment_quarter_turn(&renderer, 4) ||
                !csb_v22_gl_renderer_set_environment_quarter_turn(&renderer, 1) ||
                !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                    second, pixels, WIDTH * 4) ||
                memcmp(saved, second, pixels) == 0 ||
                !csb_v22_gl_renderer_set_environment_quarter_turn(&renderer, 0) ||
                !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                    second, pixels, WIDTH * 4) ||
                memcmp(saved, second, pixels) != 0 ||
                !csb_v22_gl_renderer_update_materials(
                    &renderer, material->albedo_rgba, sizeof(material->albedo_rgba),
                    material->detail_rgba, sizeof(material->detail_rgba),
                    environment, CSB_V22_ENV_FLOATS) ||
                !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                    second, pixels, WIDTH * 4) ||
                memcmp(first, second, pixels) != 0) goto cleanup;
            puts("CSB HDRI: radiance, rotation, rejection and restoration verified.");
        }
    }
    {
        const char *shared_dir = getenv("FIRESTAFF_CSB_PBR_TEST_DIR");
        if (shared_dir && shared_dir[0]) {
            if (!csb_v22_gl_renderer_load_shared_dungeon(
                    &renderer, shared_dir, material->rects)) {
                fprintf(stderr, "Shared PBR load failed\n"); goto cleanup;
            }
            if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                    second, pixels, WIDTH * 4) ||
                memcmp(first, second, pixels) == 0 ||
                !write_capture(getenv("FIRESTAFF_CSB_PBR_CAPTURE"), second)) {
                fprintf(stderr, "Shared PBR render failed\n"); goto cleanup;
            }
            memcpy(saved, second, pixels);
            if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                    second, pixels, WIDTH * 4)) goto cleanup;
            if (memcmp(saved, second, pixels) != 0) {
                size_t changed = 0;
                for (size_t k = 0; k < pixels; k += 4) changed += memcmp(saved+k, second+k, 3) != 0;
                fprintf(stderr, "Shared consecutive frames changed %zu pixels\n", changed);
                goto cleanup;
            }
            if (csb_v22_gl_renderer_load_shared_dungeon(
                    &renderer, "missing-shared-pbr-directory", material->rects) ||
                !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                    second, pixels, WIDTH * 4) ||
                memcmp(saved, second, pixels) != 0) {
                fprintf(stderr, "Shared PBR failed-load retention mismatch\n"); goto cleanup;
            }
            /* Exercise every door material rectangle, including destroyed
             * variants, with a source-covered texel on the scene geometry. */
            {
                static const int doors[] = {
                    CSB_V22_F31_DOOR_D1C_SET0,
                    CSB_V22_F31_DOOR_DESTROYED_D1C_SET0,
                    CSB_V22_F31_DOOR_D1C_SET1,
                    CSB_V22_F31_DOOR_D1C_SET2,
                    CSB_V22_F31_DOOR_D1C_SET3,
                    CSB_V22_F31_DOOR_DESTROYED_D1C_SET1,
                    CSB_V22_F31_DOOR_DESTROYED_D1C_SET2,
                    CSB_V22_F31_DOOR_DESTROYED_D1C_SET3
                };
                enum { door_count = sizeof(doors) / sizeof(doors[0]) };
                CSB_V22_DrawPacket *remapped = malloc(sizeof(*remapped));
                uint8_t *frames = malloc(pixels * door_count);
                float uv[door_count][2];
                int ok = remapped && frames;
                if (!ok) fprintf(stderr, "Door probe allocation failed\n");
                if (ok) {
                    memcpy(remapped, &packet, sizeof(*remapped));
                    for (int d = 0; d < door_count && ok; ++d) {
                        const CSB_V22_AtlasRect *r = &material->rects[doors[d]];
                        int x0 = (int)lroundf(r->u0*512 - 0.5f);
                        int y0 = (int)lroundf(r->v0*512 - 0.5f);
                        int found = 0, brightest = -1;
                        for (int y = y0; y < y0+r->height; ++y)
                            for (int x = x0; x < x0+r->width; ++x)
                                if (material->albedo_rgba[(y*512+x)*4+3]) {
                                    const uint8_t *color = material->albedo_rgba + (y*512+x)*4;
                                    int brightness = color[0]+color[1]+color[2];
                                    if (brightness > brightest) {
                                        brightest = brightness;
                                        uv[d][0] = (x+0.5f)/512;
                                        uv[d][1] = (y+0.5f)/512;
                                        found = 1;
                                    }
                                }
                        if (!found) { fprintf(stderr, "Door %d has no covered texel\n", d); ok = 0; break; }
                        for (int v = 0; v < remapped->vertex_count; ++v) {
                            remapped->vertices[v*8+3] = uv[d][0];
                            remapped->vertices[v*8+4] = uv[d][1];
                        }
                        ok = csb_v22_gl_renderer_draw(&renderer, remapped,
                            view_projection, frames+pixels*d, pixels, WIDTH*4);
                        if (!ok) fprintf(stderr, "Door %d shared draw rejected\n", d);
                    }
                }
                csb_v22_gl_renderer_unload_shared_dungeon(&renderer);
                for (int d = 0; d < door_count && ok; ++d) {
                    size_t changed = 0;
                    for (int v = 0; v < remapped->vertex_count; ++v) {
                        remapped->vertices[v*8+3] = uv[d][0];
                        remapped->vertices[v*8+4] = uv[d][1];
                    }
                    ok = csb_v22_gl_renderer_draw(&renderer, remapped,
                        view_projection, second, pixels, WIDTH*4);
                    if (!ok) fprintf(stderr, "Door %d source draw rejected\n", d);
                    if (ok) for (size_t k = 0; k < pixels; k += 4)
                        changed += memcmp(frames+pixels*d+k, second+k, 3) != 0;
                    /* Intact and damaged timber, riveted and Ra panels use
                     * authored functions after the damaged coverage test.
                     * Only the two set-zero grates use shared iron grain. */
                    if ((d < 2 && changed < 100) || (d >= 2 && changed != 0)) {
                        fprintf(stderr, "Door %d shared PBR changed %zu pixels\n", d, changed);
                        ok = 0;
                    }
                }
                free(frames);
                free(remapped);
                if (!ok) goto cleanup;
                puts("CSB shared PBR: all eight door rectangles mapped.");
            }
            if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                    second, pixels, WIDTH * 4) ||
                memcmp(first, second, pixels) != 0) goto cleanup;
            puts("CSB shared PBR: changed, failed-load retained, source restored.");
        }
    }
    {
        GLboolean prior_framebuffer_srgb = glIsEnabled(GL_FRAMEBUFFER_SRGB);
        glDisable(GL_FRAMEBUFFER_SRGB);
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      first, pixels, WIDTH * 4) ||
            glIsEnabled(GL_FRAMEBUFFER_SRGB)) goto cleanup;
        glEnable(GL_FRAMEBUFFER_SRGB);
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      second, pixels, WIDTH * 4) ||
            memcmp(first, second, pixels) != 0 ||
            !glIsEnabled(GL_FRAMEBUFFER_SRGB)) goto cleanup;
        if (!prior_framebuffer_srgb) glDisable(GL_FRAMEBUFFER_SRGB);
        printf("CSB V2.2 display framebuffer sRGB: frame=exact state=restored\n");
    }
    {
        GLboolean prior_scissor = glIsEnabled(GL_SCISSOR_TEST);
        GLboolean prior_blend = glIsEnabled(GL_BLEND);
        GLint box[4], src_rgb, dst_rgb;
        glGetIntegerv(GL_SCISSOR_BOX, box);
        glGetIntegerv(GL_BLEND_SRC_RGB, &src_rgb);
        glGetIntegerv(GL_BLEND_DST_RGB, &dst_rgb);
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_BLEND);
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      first, pixels, WIDTH * 4) ||
            glIsEnabled(GL_SCISSOR_TEST) || glIsEnabled(GL_BLEND))
            goto cleanup;
        glScissor(0, 0, 1, 1);
        glEnable(GL_SCISSOR_TEST);
        glBlendFunc(GL_ONE, GL_ONE);
        glEnable(GL_BLEND);
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      second, pixels, WIDTH * 4) ||
            memcmp(first, second, pixels) != 0 ||
            !glIsEnabled(GL_SCISSOR_TEST) || !glIsEnabled(GL_BLEND))
            goto cleanup;
        glScissor(box[0], box[1], box[2], box[3]);
        glBlendFunc(src_rgb, dst_rgb);
        if (!prior_scissor) glDisable(GL_SCISSOR_TEST);
        if (!prior_blend) glDisable(GL_BLEND);
        printf("CSB V2.2 host scissor/blend: frame=exact state=restored\n");
    }
    {
        GLboolean prior_depth = glIsEnabled(GL_DEPTH_TEST);
        GLboolean prior_cull = glIsEnabled(GL_CULL_FACE);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      first, pixels, WIDTH * 4) ||
            glIsEnabled(GL_DEPTH_TEST) || glIsEnabled(GL_CULL_FACE))
            goto cleanup;
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      second, pixels, WIDTH * 4) ||
            memcmp(first, second, pixels) != 0 ||
            !glIsEnabled(GL_DEPTH_TEST) || !glIsEnabled(GL_CULL_FACE))
            goto cleanup;
        if (!prior_depth) glDisable(GL_DEPTH_TEST);
        if (!prior_cull) glDisable(GL_CULL_FACE);
        printf("CSB V2.2 host depth/cull: frame=exact state=restored\n");
    }
    {
        GLboolean prior_color[4], prior_depth, after_color[4], after_depth;
        glGetBooleanv(GL_COLOR_WRITEMASK, prior_color);
        glGetBooleanv(GL_DEPTH_WRITEMASK, &prior_depth);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_TRUE);
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      first, pixels, WIDTH * 4)) goto cleanup;
        glColorMask(GL_FALSE, GL_TRUE, GL_FALSE, GL_FALSE);
        glDepthMask(GL_FALSE);
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      second, pixels, WIDTH * 4) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        glGetBooleanv(GL_COLOR_WRITEMASK, after_color);
        glGetBooleanv(GL_DEPTH_WRITEMASK, &after_depth);
        if (after_color[0] || !after_color[1] || after_color[2] ||
            after_color[3] || after_depth) goto cleanup;
        glColorMask(prior_color[0], prior_color[1], prior_color[2],
                    prior_color[3]);
        glDepthMask(prior_depth);
        printf("CSB V2.2 host color/depth masks: frame=exact state=restored\n");
    }
    {
        GLint prior_depth, prior_cull, prior_front;
        GLint after_depth, after_cull, after_front;
        glGetIntegerv(GL_DEPTH_FUNC, &prior_depth);
        glGetIntegerv(GL_CULL_FACE_MODE, &prior_cull);
        glGetIntegerv(GL_FRONT_FACE, &prior_front);
        glDepthFunc(GL_LESS);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW);
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      first, pixels, WIDTH * 4)) goto cleanup;
        glDepthFunc(GL_GREATER);
        glCullFace(GL_FRONT);
        glFrontFace(GL_CW);
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      second, pixels, WIDTH * 4) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        glGetIntegerv(GL_DEPTH_FUNC, &after_depth);
        glGetIntegerv(GL_CULL_FACE_MODE, &after_cull);
        glGetIntegerv(GL_FRONT_FACE, &after_front);
        if (after_depth != GL_GREATER || after_cull != GL_FRONT ||
            after_front != GL_CW) goto cleanup;
        glDepthFunc((GLenum)prior_depth);
        glCullFace((GLenum)prior_cull);
        glFrontFace((GLenum)prior_front);
        printf("CSB V2.2 host depth/cull functions: frame=exact state=restored\n");
    }
    {
        GLdouble prior[2], after[2];
        glGetDoublev(GL_DEPTH_RANGE, prior);
        glDepthRange(0.0, 1.0);
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      first, pixels, WIDTH * 4)) goto cleanup;
        glDepthRange(1.0, 0.0);
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      second, pixels, WIDTH * 4) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        glGetDoublev(GL_DEPTH_RANGE, after);
        if (after[0] != 1.0 || after[1] != 0.0) goto cleanup;
        glDepthRange(prior[0], prior[1]);
        printf("CSB V2.2 host depth range: frame=exact state=restored\n");
    }
    {
        GLboolean prior = glIsEnabled(GL_POLYGON_OFFSET_FILL);
        GLfloat prior_factor, prior_units, after_factor, after_units;
        glGetFloatv(GL_POLYGON_OFFSET_FACTOR, &prior_factor);
        glGetFloatv(GL_POLYGON_OFFSET_UNITS, &prior_units);
        glDisable(GL_POLYGON_OFFSET_FILL);
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      first, pixels, WIDTH * 4)) goto cleanup;
        glPolygonOffset(100.0f, 100.0f);
        glEnable(GL_POLYGON_OFFSET_FILL);
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      second, pixels, WIDTH * 4) ||
            memcmp(first, second, pixels) != 0 ||
            !glIsEnabled(GL_POLYGON_OFFSET_FILL)) goto cleanup;
        glGetFloatv(GL_POLYGON_OFFSET_FACTOR, &after_factor);
        glGetFloatv(GL_POLYGON_OFFSET_UNITS, &after_units);
        if (after_factor != 100.0f || after_units != 100.0f) goto cleanup;
        glPolygonOffset(prior_factor, prior_units);
        if (!prior) glDisable(GL_POLYGON_OFFSET_FILL);
        printf("CSB V2.2 host polygon offset: frame=exact state=restored\n");
    }
    {
        GLboolean prior = glIsEnabled(GL_RASTERIZER_DISCARD);
        glDisable(GL_RASTERIZER_DISCARD);
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      first, pixels, WIDTH * 4)) goto cleanup;
        glEnable(GL_RASTERIZER_DISCARD);
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      second, pixels, WIDTH * 4) ||
            memcmp(first, second, pixels) != 0 ||
            !glIsEnabled(GL_RASTERIZER_DISCARD)) goto cleanup;
        if (!prior) glDisable(GL_RASTERIZER_DISCARD);
        printf("CSB V2.2 host rasterizer discard: frame=exact state=restored\n");
    }
    {
        GLuint host_fbo[2];
        GLint prior_viewport[4], prior_draw, prior_read;
        GLint viewport_after[4], draw_after, read_after;
        GLfloat prior_clear[4], clear_after[4];
        glGetIntegerv(GL_VIEWPORT, prior_viewport);
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &prior_draw);
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &prior_read);
        glGetFloatv(GL_COLOR_CLEAR_VALUE, prior_clear);
        glGenFramebuffers(2, host_fbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, host_fbo[0]);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, host_fbo[1]);
        glViewport(7, 11, 101, 83);
        glClearColor(0.2f, 0.3f, 0.4f, 0.5f);
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      second, pixels, WIDTH * 4) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        glGetIntegerv(GL_VIEWPORT, viewport_after);
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw_after);
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read_after);
        glGetFloatv(GL_COLOR_CLEAR_VALUE, clear_after);
        if (draw_after != (GLint)host_fbo[0] ||
            read_after != (GLint)host_fbo[1] ||
            viewport_after[0] != 7 || viewport_after[1] != 11 ||
            viewport_after[2] != 101 || viewport_after[3] != 83 ||
            fabsf(clear_after[0] - 0.2f) > 0.00001f ||
            fabsf(clear_after[1] - 0.3f) > 0.00001f ||
            fabsf(clear_after[2] - 0.4f) > 0.00001f ||
            fabsf(clear_after[3] - 0.5f) > 0.00001f) goto cleanup;
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)prior_draw);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)prior_read);
        glViewport(prior_viewport[0], prior_viewport[1],
                   prior_viewport[2], prior_viewport[3]);
        glClearColor(prior_clear[0], prior_clear[1],
                     prior_clear[2], prior_clear[3]);
        glDeleteFramebuffers(2, host_fbo);
        printf("CSB V2.2 host viewport/FBO/clear: frame=exact state=restored\n");
    }
    {
        GLuint host_textures[5], host_vao, host_buffer;
        GLint prior_textures[5], prior_active, prior_program;
        GLint prior_vao, prior_buffer, observed;
        int unit;
        glGetIntegerv(GL_ACTIVE_TEXTURE, &prior_active);
        glGetIntegerv(GL_CURRENT_PROGRAM, &prior_program);
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prior_vao);
        glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &prior_buffer);
        for (unit = 0; unit < 5; ++unit) {
            glActiveTexture(GL_TEXTURE0 + unit);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &prior_textures[unit]);
        }
        glGenTextures(5, host_textures);
        for (unit = 0; unit < 5; ++unit) {
            glActiveTexture(GL_TEXTURE0 + unit);
            glBindTexture(GL_TEXTURE_2D, host_textures[unit]);
        }
        glGenVertexArrays(1, &host_vao);
        glGenBuffers(1, &host_buffer);
        glBindVertexArray(host_vao);
        glBindBuffer(GL_ARRAY_BUFFER, host_buffer);
        glUseProgram(0);
        glActiveTexture(GL_TEXTURE7);
        if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      second, pixels, WIDTH * 4) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        glGetIntegerv(GL_ACTIVE_TEXTURE, &observed);
        if (observed != GL_TEXTURE7) goto cleanup;
        glGetIntegerv(GL_CURRENT_PROGRAM, &observed);
        if (observed != 0) goto cleanup;
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &observed);
        if (observed != (GLint)host_vao) goto cleanup;
        glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &observed);
        if (observed != (GLint)host_buffer) goto cleanup;
        for (unit = 0; unit < 5; ++unit) {
            glActiveTexture(GL_TEXTURE0 + unit);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &observed);
            if (observed != (GLint)host_textures[unit]) goto cleanup;
            glBindTexture(GL_TEXTURE_2D, (GLuint)prior_textures[unit]);
        }
        glActiveTexture(prior_active);
        glUseProgram((GLuint)prior_program);
        glBindVertexArray((GLuint)prior_vao);
        glBindBuffer(GL_ARRAY_BUFFER, (GLuint)prior_buffer);
        glDeleteTextures(5, host_textures);
        glDeleteVertexArrays(1, &host_vao);
        glDeleteBuffers(1, &host_buffer);
        printf("CSB V2.2 host program/VAO/VBO/textures: frame=exact state=restored\n");
    }
    {
        CSB_V22_GLRenderer opened = {0};
        GLuint host_fbo[2], host_pbo, host_texture;
        GLint prior_draw, prior_read, prior_unpack, prior_pbo;
        GLint prior_row_length, prior_skip_rows, prior_skip_pixels;
        GLint prior_active, prior_texture, observed;
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &prior_draw);
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &prior_read);
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &prior_unpack);
        glGetIntegerv(GL_UNPACK_ROW_LENGTH, &prior_row_length);
        glGetIntegerv(GL_UNPACK_SKIP_ROWS, &prior_skip_rows);
        glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &prior_skip_pixels);
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &prior_pbo);
        glGetIntegerv(GL_ACTIVE_TEXTURE, &prior_active);
        glActiveTexture(GL_TEXTURE0);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &prior_texture);
        glGenFramebuffers(2, host_fbo);
        glGenBuffers(1, &host_pbo);
        glGenTextures(1, &host_texture);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, host_fbo[0]);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, host_fbo[1]);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, host_pbo);
        glBufferData(GL_PIXEL_UNPACK_BUFFER, 4, NULL, GL_STATIC_DRAW);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 8);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, WIDTH + 7);
        glPixelStorei(GL_UNPACK_SKIP_ROWS, 1);
        glPixelStorei(GL_UNPACK_SKIP_PIXELS, 2);
        glBindTexture(GL_TEXTURE_2D, host_texture);
        GLint prior_shadow_texture;
        glActiveTexture(GL_TEXTURE8);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &prior_shadow_texture);
        glBindTexture(GL_TEXTURE_2D, host_texture);
        glActiveTexture(GL_TEXTURE7);
        if (!csb_v22_gl_renderer_create(
                &opened, WIDTH, HEIGHT, material->albedo_rgba,
                sizeof(material->albedo_rgba), material->detail_rgba,
                sizeof(material->detail_rgba), environment,
                CSB_V22_ENV_FLOATS)) goto cleanup;
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &observed);
        if (observed != (GLint)host_fbo[0]) goto cleanup;
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &observed);
        if (observed != (GLint)host_fbo[1]) goto cleanup;
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &observed);
        if (observed != 8) goto cleanup;
        glGetIntegerv(GL_UNPACK_ROW_LENGTH, &observed);
        if (observed != WIDTH + 7) goto cleanup;
        glGetIntegerv(GL_UNPACK_SKIP_ROWS, &observed);
        if (observed != 1) goto cleanup;
        glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &observed);
        if (observed != 2) goto cleanup;
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &observed);
        if (observed != (GLint)host_pbo) goto cleanup;
        glGetIntegerv(GL_ACTIVE_TEXTURE, &observed);
        if (observed != GL_TEXTURE7) goto cleanup;
        glActiveTexture(GL_TEXTURE0);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &observed);
        if (observed != (GLint)host_texture) goto cleanup;
        glActiveTexture(GL_TEXTURE7);
        if (!csb_v22_gl_renderer_set_exposure(&opened, 1.0f) ||
            !csb_v22_gl_renderer_draw(&opened, &packet, view_projection,
                                      second, pixels, WIDTH * 4) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        glActiveTexture(GL_TEXTURE8);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &observed);
        if (observed != (GLint)host_texture) goto cleanup;
        glBindTexture(GL_TEXTURE_2D, (GLuint)prior_shadow_texture);
        csb_v22_gl_renderer_destroy(&opened);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)prior_draw);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)prior_read);
        glPixelStorei(GL_UNPACK_ALIGNMENT, prior_unpack);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, prior_row_length);
        glPixelStorei(GL_UNPACK_SKIP_ROWS, prior_skip_rows);
        glPixelStorei(GL_UNPACK_SKIP_PIXELS, prior_skip_pixels);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint)prior_pbo);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, (GLuint)prior_texture);
        glActiveTexture(prior_active);
        glDeleteFramebuffers(2, host_fbo);
        glDeleteBuffers(1, &host_pbo);
        glDeleteTextures(1, &host_texture);
        printf("CSB V2.2 host constructor state: frame=exact state=restored\n");
    }
    {
        enum { ODD_WIDTH = 641, ODD_HEIGHT = 401 };
        const size_t odd_size = (size_t)ODD_WIDTH * ODD_HEIGHT * 4u;
        CSB_V22_GLRenderer odd_renderer = {0};
        uint8_t *odd_first = (uint8_t *)malloc(odd_size);
        uint8_t *odd_second = (uint8_t *)malloc(odd_size);
        GLint prior_pack, prior_unpack, observed_pack, observed_unpack;
        GLint prior_pack_row, prior_pack_skip_row, prior_pack_skip_pixel;
        GLint prior_unpack_row, prior_unpack_skip_row, prior_unpack_skip_pixel;
        GLint observed_row, observed_skip_row, observed_skip_pixel;
        GLint prior_pack_buffer, prior_unpack_buffer, observed_buffer;
        GLuint host_pixel_buffers[2] = {0, 0};
        int odd_ok = 0;
        glGetIntegerv(GL_PACK_ALIGNMENT, &prior_pack);
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &prior_unpack);
        glGetIntegerv(GL_PACK_ROW_LENGTH, &prior_pack_row);
        glGetIntegerv(GL_PACK_SKIP_ROWS, &prior_pack_skip_row);
        glGetIntegerv(GL_PACK_SKIP_PIXELS, &prior_pack_skip_pixel);
        glGetIntegerv(GL_UNPACK_ROW_LENGTH, &prior_unpack_row);
        glGetIntegerv(GL_UNPACK_SKIP_ROWS, &prior_unpack_skip_row);
        glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &prior_unpack_skip_pixel);
        glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &prior_pack_buffer);
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &prior_unpack_buffer);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        if (odd_first && odd_second &&
            csb_v22_gl_renderer_create(
                &odd_renderer, ODD_WIDTH, ODD_HEIGHT,
                material->albedo_rgba, sizeof(material->albedo_rgba),
                material->detail_rgba, sizeof(material->detail_rgba),
                environment, CSB_V22_ENV_FLOATS) &&
            csb_v22_gl_renderer_draw(&odd_renderer, &packet,
                                     view_projection, odd_first, odd_size,
                                     ODD_WIDTH * 4)) {
            glPixelStorei(GL_PACK_ALIGNMENT, 8);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 8);
            glPixelStorei(GL_PACK_ROW_LENGTH, ODD_WIDTH + 7);
            glPixelStorei(GL_PACK_SKIP_ROWS, 1);
            glPixelStorei(GL_PACK_SKIP_PIXELS, 2);
            glPixelStorei(GL_UNPACK_ROW_LENGTH, ODD_WIDTH + 7);
            glPixelStorei(GL_UNPACK_SKIP_ROWS, 1);
            glPixelStorei(GL_UNPACK_SKIP_PIXELS, 2);
            glGenBuffers(2, host_pixel_buffers);
            glBindBuffer(GL_PIXEL_PACK_BUFFER, host_pixel_buffers[0]);
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, host_pixel_buffers[1]);
            odd_ok = csb_v22_gl_renderer_draw(
                &odd_renderer, &packet, view_projection, odd_second,
                odd_size, ODD_WIDTH * 4);
            glGetIntegerv(GL_PACK_ALIGNMENT, &observed_pack);
            glGetIntegerv(GL_UNPACK_ALIGNMENT, &observed_unpack);
            glGetIntegerv(GL_PACK_ROW_LENGTH, &observed_row);
            glGetIntegerv(GL_PACK_SKIP_ROWS, &observed_skip_row);
            glGetIntegerv(GL_PACK_SKIP_PIXELS, &observed_skip_pixel);
            odd_ok = odd_ok && observed_pack == 8 &&
                observed_unpack == 8 && observed_row == ODD_WIDTH + 7 &&
                observed_skip_row == 1 && observed_skip_pixel == 2 &&
                memcmp(odd_first, odd_second, odd_size) == 0;
            glGetIntegerv(GL_UNPACK_ROW_LENGTH, &observed_row);
            glGetIntegerv(GL_UNPACK_SKIP_ROWS, &observed_skip_row);
            glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &observed_skip_pixel);
            odd_ok = odd_ok && observed_row == ODD_WIDTH + 7 &&
                observed_skip_row == 1 && observed_skip_pixel == 2;
            glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &observed_buffer);
            odd_ok = odd_ok && observed_buffer ==
                (GLint)host_pixel_buffers[0];
            glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &observed_buffer);
            odd_ok = odd_ok && observed_buffer ==
                (GLint)host_pixel_buffers[1];
            /* Exercise both direct pixel packing and the byte-stride
             * staging path while the host owns nondefault pack state. */
            for (int pad = 1; pad <= 12 && odd_ok; pad += 11) {
                int stride = ODD_WIDTH * 4 + pad;
                size_t size = (size_t)stride * ODD_HEIGHT;
                uint8_t *padded = (uint8_t *)malloc(size);
                if (!padded) { odd_ok = 0; break; }
                memset(padded, 0xa5, size);
                odd_ok = csb_v22_gl_renderer_draw(
                    &odd_renderer, &packet, view_projection, padded, size, stride);
                for (int y = 0; y < ODD_HEIGHT && odd_ok; ++y) {
                    const uint8_t *row = padded + (size_t)y * stride;
                    if (memcmp(row, odd_first + (size_t)y * ODD_WIDTH * 4u,
                               ODD_WIDTH * 4u) != 0) odd_ok = 0;
                    for (int x = ODD_WIDTH * 4; x < stride; ++x)
                        if (row[x] != 0xa5) odd_ok = 0;
                }
                free(padded);
            }
        }
        csb_v22_gl_renderer_destroy(&odd_renderer);
        glPixelStorei(GL_PACK_ALIGNMENT, prior_pack);
        glPixelStorei(GL_UNPACK_ALIGNMENT, prior_unpack);
        glPixelStorei(GL_PACK_ROW_LENGTH, prior_pack_row);
        glPixelStorei(GL_PACK_SKIP_ROWS, prior_pack_skip_row);
        glPixelStorei(GL_PACK_SKIP_PIXELS, prior_pack_skip_pixel);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, prior_unpack_row);
        glPixelStorei(GL_UNPACK_SKIP_ROWS, prior_unpack_skip_row);
        glPixelStorei(GL_UNPACK_SKIP_PIXELS, prior_unpack_skip_pixel);
        glBindBuffer(GL_PIXEL_PACK_BUFFER, (GLuint)prior_pack_buffer);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint)prior_unpack_buffer);
        if (host_pixel_buffers[0] || host_pixel_buffers[1])
            glDeleteBuffers(2, host_pixel_buffers);
        free(odd_first);
        free(odd_second);
        if (!odd_ok) goto cleanup;
        printf("CSB V2.2 odd viewport pixel rows: frame=exact pixel-store=restored\n");
    }
    {
        uint8_t *couatl_rgba = (uint8_t *)malloc(
            CSB_V22_F31_MUMMY_MAX_RGBA_BYTES);
        uint8_t *actor_first = (uint8_t *)malloc(pixels);
        uint8_t *actor_second = (uint8_t *)malloc(pixels);
        CSB_V22_MummyMesh *couatl_mesh =
            (CSB_V22_MummyMesh *)malloc(sizeof(*couatl_mesh));
        CSB_V22_ActorPacket *couatl_packet =
            (CSB_V22_ActorPacket *)malloc(sizeof(*couatl_packet));
        CSB_V22_GLActorDraw couatl_draw = {0};
        GLint prior_unpack, observed;
        int width = 0, height = 0, step = 0, actor_ok = 0;
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &prior_unpack);
        if (couatl_rgba && actor_first && actor_second &&
            couatl_mesh && couatl_packet &&
            csb_v22_fmtowns_couatl_aspect_build(
                graphics, graphics_size, palette,
                CSB_V22_F31_COUATL_SIDE, couatl_rgba,
                CSB_V22_F31_MUMMY_MAX_RGBA_BYTES, &width, &height) &&
            (width & 1) != 0 &&
            csb_v22_mummy_mesh_build(
                couatl_rgba, (size_t)width * height * 4u,
                width, height, couatl_mesh) &&
            csb_v22_actor_packet_from_mummy(
                couatl_mesh, 0.0f, -1.5f, couatl_packet)) {
            couatl_draw.packet = couatl_packet;
            couatl_draw.rgba = couatl_rgba;
            couatl_draw.rgba_size = (size_t)width * height * 4u;
            couatl_draw.width = width;
            couatl_draw.height = height;
            couatl_draw.actor_key = 1u;
            for (step = 0; step < 2; ++step) {
                CSB_V22_GLRenderer fresh = {0};
                int alignment = step ? 8 : 1;
                int drawn;
                glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);
                drawn = csb_v22_gl_renderer_create(
                    &fresh, WIDTH, HEIGHT,
                    material->albedo_rgba, sizeof(material->albedo_rgba),
                    material->detail_rgba, sizeof(material->detail_rgba),
                    environment, CSB_V22_ENV_FLOATS) &&
                    csb_v22_gl_renderer_draw_with_actors(
                        &fresh, &packet, &couatl_draw, 1,
                        view_projection, step ? actor_second : actor_first,
                        pixels, WIDTH * 4);
                glGetIntegerv(GL_UNPACK_ALIGNMENT, &observed);
                csb_v22_gl_renderer_destroy(&fresh);
                if (!drawn || observed != alignment) break;
            }
            actor_ok = step == 2 &&
                memcmp(actor_first, actor_second, pixels) == 0;
        }
        if (actor_ok) {
            CSB_V22_GLRenderer fresh = {0};
            size_t changed = 0;
            int drawn = csb_v22_gl_renderer_create(
                &fresh, WIDTH, HEIGHT, material->albedo_rgba,
                sizeof(material->albedo_rgba), material->detail_rgba,
                sizeof(material->detail_rgba), environment, CSB_V22_ENV_FLOATS);
            if (drawn) {
                drawn = !csb_v22_gl_renderer_set_depth_of_field(&fresh, NAN) &&
                    !csb_v22_gl_renderer_set_depth_of_field(&fresh, -0.01f) &&
                    !csb_v22_gl_renderer_set_depth_of_field(&fresh, 1.01f) &&
                    csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                        &couatl_draw, 1, view_projection, actor_first, pixels,
                        WIDTH * 4) &&
                    csb_v22_gl_renderer_set_depth_of_field(&fresh, 0.65f) &&
                    csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                        &couatl_draw, 1, view_projection, actor_second, pixels,
                        WIDTH * 4) && memcmp(actor_first, actor_second, pixels) == 0;
                couatl_draw.dof_subject = 1;
                if (drawn) drawn = csb_v22_gl_renderer_draw_with_actors(
                    &fresh, &packet, &couatl_draw, 1, view_projection,
                    actor_second, pixels, WIDTH * 4);
                if (drawn) {
                    for (size_t p = 0; p < pixels; p += 4)
                        changed += memcmp(actor_first + p, actor_second + p, 3) != 0;
                    drawn = changed > 0 &&
                        csb_v22_gl_renderer_set_depth_of_field(&fresh, 0.0f) &&
                        csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                            &couatl_draw, 1, view_projection, actor_second, pixels,
                            WIDTH * 4) && memcmp(actor_first, actor_second, pixels) == 0;
                }
                if (drawn) drawn = check_hidden_couatl_focus(&fresh, &packet,
                    &couatl_draw, view_projection, actor_first, actor_second, pixels);
                couatl_draw.dof_subject = 0;
                if (drawn) drawn = check_temporal_pan(&fresh, &packet,
                    &couatl_draw, view_projection, actor_first, actor_second, pixels);
                if (drawn) drawn = check_couatl_motion(&fresh, &packet,
                    &couatl_draw, view_projection, actor_first, actor_second, pixels);
                if (drawn) drawn = check_temporal_reveal(&fresh, &packet,
                    &couatl_draw, view_projection, actor_first, actor_second, pixels);
            }
            csb_v22_gl_renderer_destroy(&fresh);
            if (!drawn) actor_ok = 0;
            else printf("CSB creature depth of field: changed=%zu no_subject=exact disabled=exact\n",
                        changed);
        }
        if (!actor_ok)
            fprintf(stderr, "CSB Couatl renderer checks failed (step=%d, size=%dx%d)\n",
                    step, width, height);
        if (actor_ok) {
            uint8_t detail[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
            size_t texels = (size_t)width * height, changed = 0;
            for (step = 0; step < 4; ++step) {
                CSB_V22_GLRenderer fresh = {0};
                for (size_t k = 0; k < texels; ++k) {
                    detail[k*4] = step == 3 ? 230 : 128;
                    detail[k*4+1] = 128;
                    detail[k*4+2] = step == 3 ? 204 : 255;
                    detail[k*4+3] = step < 2 ? (step ? 245 : 24) : 128;
                }
                couatl_draw.detail_rgba = detail;
                couatl_draw.detail_size = texels * 4u;
                int drawn = csb_v22_gl_renderer_create(
                    &fresh, WIDTH, HEIGHT,
                    material->albedo_rgba, sizeof(material->albedo_rgba),
                    material->detail_rgba, sizeof(material->detail_rgba),
                    environment, CSB_V22_ENV_FLOATS) &&
                    csb_v22_gl_renderer_draw_with_actors(
                        &fresh, &packet, &couatl_draw, 1, view_projection,
                        step % 2 ? actor_second : actor_first, pixels, WIDTH * 4);
                csb_v22_gl_renderer_destroy(&fresh);
                if (!drawn) actor_ok = 0;
                if (step % 2 && actor_ok) {
                    changed = 0;
                    for (size_t k = 0; k < pixels; k += 4)
                        changed += memcmp(actor_first+k, actor_second+k, 3) != 0;
                    if (changed < 100) actor_ok = 0;
                    if (actor_ok) printf("CSB V2.2 actor %s override: changed=%zu\n",
                                         step == 1 ? "roughness" : "normal", changed);
                }
            }
        }
        if (actor_ok) {
            /* Exercise timber projection independently of the source mesh.
             * The chest viewport test below covers its actual dispatch. */
            size_t changed = 0;
            for (step = 0; step < 2; ++step) {
                CSB_V22_GLRenderer fresh = {0};
                couatl_draw.chest_wood = step;
                int drawn = csb_v22_gl_renderer_create(
                    &fresh, WIDTH, HEIGHT, material->albedo_rgba,
                    sizeof(material->albedo_rgba), material->detail_rgba,
                    sizeof(material->detail_rgba), environment, CSB_V22_ENV_FLOATS) &&
                    csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                        &couatl_draw, 1, view_projection,
                        step ? actor_second : actor_first, pixels, WIDTH * 4);
                couatl_draw.chest_wood = 2;
                if (drawn && csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                        &couatl_draw, 1, view_projection, actor_second, pixels,
                        WIDTH * 4)) drawn = 0;
                csb_v22_gl_renderer_destroy(&fresh);
                if (!drawn) actor_ok = 0;
            }
            couatl_draw.chest_wood = 0;
            for (size_t k = 0; k < pixels; k += 4)
                changed += memcmp(actor_first+k, actor_second+k, 3) != 0;
            if (changed < 100) actor_ok = 0;
            if (actor_ok) printf("CSB timber projection: changed=%zu invalid=rejected\n",
                                 changed);
        }
        if (actor_ok) {
            couatl_draw.detail_rgba = NULL;
            couatl_draw.detail_size = 0;
            for (step = 0; step < 2; ++step) {
                CSB_V22_GLRenderer fresh = {0};
                couatl_draw.metallic_bands = step ? 10u : 5u;
                int drawn = csb_v22_gl_renderer_create(
                    &fresh, WIDTH, HEIGHT,
                    material->albedo_rgba, sizeof(material->albedo_rgba),
                    material->detail_rgba, sizeof(material->detail_rgba),
                    environment, CSB_V22_ENV_FLOATS) &&
                    csb_v22_gl_renderer_draw_with_actors(
                        &fresh, &packet, &couatl_draw, 1, view_projection,
                        step ? actor_second : actor_first, pixels, WIDTH * 4);
                couatl_draw.metallic_bands = 16u;
                if (drawn && csb_v22_gl_renderer_draw_with_actors(
                        &fresh, &packet, &couatl_draw, 1, view_projection,
                        actor_second, pixels, WIDTH * 4)) drawn = 0;
                csb_v22_gl_renderer_destroy(&fresh);
                if (!drawn) actor_ok = 0;
            }
            size_t changed_bands = 0;
            for (size_t k = 0; k < pixels; k += 4)
                changed_bands += memcmp(actor_first+k, actor_second+k, 3) != 0;
            if (changed_bands < 100) actor_ok = 0;
            if (actor_ok) printf("CSB V2.2 metallic material bands: changed=%zu invalid=rejected\n",
                                 changed_bands);
        }
        if (actor_ok) {
            CSB_V22_GLRenderer fresh = {0};
            size_t lit_scene_pixels = 0;
            couatl_draw.metallic_bands = 0;
            couatl_draw.emissive_bands = 0;
            int drawn = csb_v22_gl_renderer_create(
                &fresh, WIDTH, HEIGHT,
                material->albedo_rgba, sizeof(material->albedo_rgba),
                material->detail_rgba, sizeof(material->detail_rgba),
                environment, CSB_V22_ENV_FLOATS) &&
                csb_v22_gl_renderer_draw(&fresh, &packet, view_projection,
                                         second, pixels, WIDTH * 4) &&
                csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                    &couatl_draw, 1, view_projection, actor_first, pixels, WIDTH * 4);
            if (drawn) {
                couatl_draw.torch_light_position[1] = 0.45f;
                couatl_draw.torch_light_position[2] = -0.8f;
                couatl_draw.torch_light_intensity = 0.65f;
                drawn = csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                    &couatl_draw, 1, view_projection, actor_second, pixels, WIDTH * 4);
                for (size_t k = 0; drawn && k < pixels; k += 4)
                    if (!memcmp(actor_first+k, second+k, 3) &&
                        memcmp(actor_first+k, actor_second+k, 3)) ++lit_scene_pixels;
                if (drawn) {
                    /* Hold surface lighting and haze constant while toggling
                     * only the wall-shadowed volume integration. */
                    size_t scatter_pixels = 0;
                    drawn = !csb_v22_gl_renderer_set_volumetric_scattering(&fresh, NAN) &&
                        !csb_v22_gl_renderer_set_volumetric_scattering(&fresh, -1.0f) &&
                        csb_v22_gl_renderer_set_atmosphere(&fresh, 0.18f) &&
                        csb_v22_gl_renderer_set_volumetric_scattering(&fresh, 0.0f) &&
                        csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                            &couatl_draw, 1, view_projection, actor_first, pixels, WIDTH * 4) &&
                        csb_v22_gl_renderer_set_volumetric_scattering(&fresh, 1.0f) &&
                        csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                            &couatl_draw, 1, view_projection, actor_second, pixels, WIDTH * 4);
                    for (size_t k = 0; drawn && k < pixels; k += 4u)
                        scatter_pixels += memcmp(actor_first + k, actor_second + k, 3u) != 0;
                    if (scatter_pixels < 20u) drawn = 0;
                    if (drawn) printf("CSB V2.2 torch volume scattering: changed=%zu\n",
                                      scatter_pixels);
                    drawn = drawn && csb_v22_gl_renderer_set_atmosphere(&fresh, 0.0f) &&
                        csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                            &couatl_draw, 1, view_projection, actor_first, pixels, WIDTH * 4);
                }
                if (drawn) {
                    size_t actor_shadow_pixels = 0;
                    float bounds[5] = {0};
                    CSB_V22_DrawPacket *floor = calloc(1, sizeof(*floor));
                    if (floor) {
                        for (int v = 0; v + 2 < packet.vertex_count; v += 3) {
                            const float *p = packet.vertices + v * CSB_V22_DRAW_VERTEX_FLOATS;
                            if (fabsf(p[1]) < 0.015f && p[6] > 0.85f) {
                                memcpy(floor->vertices + floor->vertex_count * CSB_V22_DRAW_VERTEX_FLOATS,
                                       p, 3 * CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float));
                                floor->vertex_count += 3;
                            }
                        }
                    }
                    couatl_draw.torch_light_position[0] = 0.55f;
                    drawn = floor && floor->vertex_count > 0 &&
                        csb_v22_actor_shadow_bounds(couatl_packet, bounds) &&
                        csb_v22_gl_renderer_draw_with_actors(&fresh, floor,
                            &couatl_draw, 1, view_projection, actor_second, pixels, WIDTH * 4) &&
                        !csb_v22_gl_renderer_set_torch_actor_shadows(&fresh, 2) &&
                        csb_v22_gl_renderer_set_torch_actor_shadows(&fresh, 0) &&
                        csb_v22_gl_renderer_draw_with_actors(&fresh, floor,
                            &couatl_draw, 1, view_projection, actor_first, pixels, WIDTH * 4);
                    for (size_t k = 0; drawn && k < pixels; k += 4)
                        actor_shadow_pixels += memcmp(actor_first+k, actor_second+k, 3) != 0;
                    drawn = drawn && actor_shadow_pixels >= 20 &&
                        csb_v22_gl_renderer_set_torch_actor_shadows(&fresh, 1) &&
                        csb_v22_gl_renderer_draw_with_actors(&fresh, floor,
                            &couatl_draw, 1, view_projection, actor_first, pixels, WIDTH * 4) &&
                        !memcmp(actor_first, actor_second, pixels);
                    if (drawn && getenv("FIRESTAFF_CSB_BENCH_ACTOR_SHADOW")) {
                        double times[2][20];
                        uint64_t frequency = SDL_GetPerformanceFrequency();
                        for (int frame = -3; frame < 20 && drawn; ++frame) {
                            for (int enabled = 0; enabled < 2 && drawn; ++enabled) {
                                drawn = csb_v22_gl_renderer_set_torch_actor_shadows(&fresh, enabled);
                                uint64_t start = SDL_GetPerformanceCounter();
                                if (drawn) drawn = csb_v22_gl_renderer_draw_with_actors(&fresh,
                                    floor, &couatl_draw, 1, view_projection, actor_first,
                                    pixels, WIDTH * 4);
                                if (frame >= 0) times[enabled][frame] =
                                    (double)(SDL_GetPerformanceCounter()-start)*1000.0/frequency;
                            }
                        }
                        if (drawn) for (int enabled = 0; enabled < 2; ++enabled) {
                            qsort(times[enabled], 20, sizeof(double), compare_milliseconds);
                            printf("CSB actor floor shadow %s: p50=%.3fms p95=%.3fms renderer=%s\n",
                                enabled ? "on" : "off", times[enabled][10], times[enabled][18],
                                (const char *)glGetString(GL_RENDERER));
                        }
                    }
                    if (drawn) {
                        CSB_V22_ActorPacket *lifted = malloc(sizeof(*lifted));
                        size_t lifted_pixels = 0;
                        if (!lifted || couatl_packet->vertex_count >
                                CSB_V22_ACTOR_PACKET_MAX_VERTICES) drawn = 0;
                        if (drawn) {
                            *lifted = *couatl_packet;
                            for (int v = 0; v < lifted->vertex_count; ++v)
                                lifted->vertices[v * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS + 1] += 0.22f;
                            couatl_draw.packet = lifted;
                            couatl_draw.torch_light_position[1] = 0.9f;
                            couatl_draw.torch_light_position[2] = -1.3f;
                            drawn = csb_v22_actor_shadow_bounds(lifted, bounds) &&
                                bounds[4] > 0.2f &&
                                csb_v22_gl_renderer_set_torch_actor_shadows(&fresh, 1) &&
                                csb_v22_gl_renderer_draw_with_actors(&fresh, floor,
                                    &couatl_draw, 1, view_projection, actor_second, pixels, WIDTH * 4) &&
                                csb_v22_gl_renderer_set_torch_actor_shadows(&fresh, 0) &&
                                csb_v22_gl_renderer_draw_with_actors(&fresh, floor,
                                    &couatl_draw, 1, view_projection, actor_first, pixels, WIDTH * 4);
                            for (size_t k = 0; drawn && k < pixels; k += 4)
                                lifted_pixels += memcmp(actor_first+k, actor_second+k, 3) != 0;
                            drawn = drawn && lifted_pixels >= 20 &&
                                csb_v22_gl_renderer_set_torch_actor_shadows(&fresh, 1) &&
                                csb_v22_gl_renderer_draw_with_actors(&fresh, floor,
                                    &couatl_draw, 1, view_projection, actor_first, pixels, WIDTH * 4) &&
                                !memcmp(actor_first, actor_second, pixels);
                            couatl_draw.packet = couatl_packet;
                            couatl_draw.torch_light_position[1] = 0.45f;
                            couatl_draw.torch_light_position[2] = -0.8f;
                        }
                        free(lifted);
                        if (!drawn) fprintf(stderr, "CSB elevated shadow failed: changed=%zu\n",
                                            lifted_pixels);
                        if (drawn) printf("CSB elevated actor torch shadow: changed=%zu restored=yes\n",
                                          lifted_pixels);
                    }
                    free(floor);
                    if (!drawn) fprintf(stderr,
                        "CSB actor shadow probe: bounds=%d changed=%zu restored=%d\n",
                        csb_v22_actor_shadow_bounds(couatl_packet, bounds),
                        actor_shadow_pixels, !memcmp(actor_first, actor_second, pixels));
                    if (!drawn) fprintf(stderr, "bounds=%g,%g,%g,%g\n",
                        bounds[0], bounds[1], bounds[2], bounds[3]);
                    if (drawn) printf("CSB grounded actor torch shadow: changed=%zu restored=yes\n",
                                      actor_shadow_pixels);
                    couatl_draw.torch_light_position[0] = 0.0f;
                    if (drawn) drawn = csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                        &couatl_draw, 1, view_projection, actor_second, pixels, WIDTH * 4);
                }
                if (drawn) {
                    CSB_V22_DrawPacket *blocked = malloc(sizeof(*blocked));
                    size_t shadow_pixels = 0;
                    if (!blocked) drawn = 0;
                    else {
                        *blocked = packet;
                        blocked->wall_count = 1;
                        blocked->walls[0] = (CSB_V22_DrawWall){
                            -100.0f, -1.0f, 100.0f, -1.0f, -100.0f, 100.0f};
                        drawn = csb_v22_gl_renderer_draw_with_actors(&fresh,
                            blocked, &couatl_draw, 1, view_projection,
                            actor_first, pixels, WIDTH * 4);
                        for (size_t k = 0; drawn && k < pixels; k += 4)
                            shadow_pixels += memcmp(actor_first+k, actor_second+k, 3) != 0;
                        /* Compare incremental scattering with and without
                         * a shadow wall at fixed surface lighting and haze. */
                        if (drawn) {
                            long blocked_scatter = 0, clear_scatter = 0;
                            drawn = csb_v22_gl_renderer_set_atmosphere(&fresh, 0.18f);
                            for (int clear = 0; drawn && clear < 2; ++clear) {
                                blocked->wall_count = clear ? 0 : 1;
                                drawn = csb_v22_gl_renderer_set_volumetric_scattering(&fresh, 0.0f) &&
                                    csb_v22_gl_renderer_draw_with_actors(&fresh, blocked,
                                        &couatl_draw, 1, view_projection, actor_first, pixels, WIDTH * 4) &&
                                    csb_v22_gl_renderer_set_volumetric_scattering(&fresh, 1.0f) &&
                                    csb_v22_gl_renderer_draw_with_actors(&fresh, blocked,
                                        &couatl_draw, 1, view_projection, actor_second, pixels, WIDTH * 4);
                                if (drawn) for (size_t k = 0; k < pixels; k += 4)
                                    for (int c = 0; c < 3; ++c)
                                        *(clear ? &clear_scatter : &blocked_scatter) +=
                                            (int)actor_second[k+c] - (int)actor_first[k+c];
                            }
                            blocked->wall_count = 1;
                            if (blocked_scatter < 1 || clear_scatter <= blocked_scatter)
                                drawn = 0;
                            if (drawn) printf("CSB torch volume wall shadow: blocked=%ld clear=%ld\n",
                                              blocked_scatter, clear_scatter);
                            drawn = drawn && csb_v22_gl_renderer_set_atmosphere(&fresh, 0.0f) &&
                                csb_v22_gl_renderer_draw_with_actors(&fresh, blocked,
                                    &couatl_draw, 1, view_projection, actor_first, pixels, WIDTH * 4);
                            drawn = drawn && csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                                &couatl_draw, 1, view_projection, actor_second, pixels, WIDTH * 4);
                        }
                        /* Sample real transparent and opaque door texels.
                         * A constant UV isolates the shadow-mask branch. */
                        {
                            const CSB_V22_AtlasRect *r =
                                &material->rects[CSB_V22_F31_DOOR_D1C_SET0];
                            float uv[2][2] = {{0}};
                            int found[2] = {0, 0};
                            uint8_t *solid = malloc(pixels), *clear = malloc(pixels);
                            if (!solid || !clear) drawn = 0;
                            if (solid && drawn) memcpy(solid, actor_first, pixels);
                            if (clear && drawn) {
                                blocked->wall_count = 0;
                                drawn = csb_v22_gl_renderer_draw_with_actors(&fresh,
                                    blocked, &couatl_draw, 1, view_projection,
                                    clear, pixels, WIDTH * 4);
                                blocked->wall_count = 1;
                            }
                            for (int y = 0; y < CSB_V22_F31_ATLAS_HEIGHT; ++y)
                                for (int x = 0; x < CSB_V22_F31_ATLAS_WIDTH; ++x) {
                                    float u = (x + 0.5f) / CSB_V22_F31_ATLAS_WIDTH;
                                    float v = (y + 0.5f) / CSB_V22_F31_ATLAS_HEIGHT;
                                    if (u < r->u0 || u > r->u1 || v < r->v0 || v > r->v1)
                                        continue;
                                    int opaque = material->albedo_rgba[
                                        ((size_t)y * CSB_V22_F31_ATLAS_WIDTH + x)*4u+3u] >= 128;
                                    if (x < 2 || y < 2 || x+2 >= CSB_V22_F31_ATLAS_WIDTH ||
                                        y+2 >= CSB_V22_F31_ATLAS_HEIGHT) continue;
                                    int uniform = 1;
                                    for (int dy=-2; dy<=2; ++dy)
                                        for (int dx=-2; dx<=2; ++dx)
                                            if ((material->albedo_rgba[
                                                ((size_t)(y+dy)*CSB_V22_F31_ATLAS_WIDTH+x+dx)*4u+3u] >= 128)
                                                != opaque) uniform = 0;
                                    if (uniform && !found[opaque]) {
                                        uv[opaque][0] = u; uv[opaque][1] = v; found[opaque] = 1;
                                    }
                                }
                            for (int opaque = 0; drawn && opaque < 2; ++opaque) {
                                if (!found[opaque]) { drawn = 0; break; }
                                blocked->walls[0].masked = 1;
                                blocked->walls[0].u0 = blocked->walls[0].u1 = uv[opaque][0];
                                blocked->walls[0].v0 = blocked->walls[0].v1 = uv[opaque][1];
                                int rendered_mask = csb_v22_gl_renderer_draw_with_actors(&fresh,
                                    blocked, &couatl_draw, 1, view_projection,
                                    actor_first, pixels, WIDTH * 4);
                                int matched_mask = rendered_mask &&
                                    !memcmp(actor_first, opaque ? solid : clear, pixels);
                                if (!matched_mask) {
                                    size_t ds=0, dc=0;
                                    for (size_t k=0;k<pixels;k+=4) {
                                        ds += memcmp(actor_first+k,solid+k,3)!=0;
                                        dc += memcmp(actor_first+k,clear+k,3)!=0;
                                    }
                                    fprintf(stderr,
                                      "CSB torch mask mismatch opaque=%d found=%d/%d rendered=%d solid=%zu clear=%zu uv=%f,%f\n",
                                      opaque, found[0], found[1], rendered_mask, ds, dc,
                                      uv[opaque][0], uv[opaque][1]);
                                }
                                drawn = matched_mask;
                            }
                            free(solid); free(clear);
                            blocked->walls[0].masked = 0;
                            if (drawn) puts("CSB V2.2 torch door mask: transparent/opaque verified");
                        }
                        {
                            uint8_t *soft = malloc(pixels);
                            size_t penumbra = 0;
                            if (!soft ||
                                !csb_v22_gl_renderer_set_torch_shadow_radius(&fresh, 0.0f) ||
                                !csb_v22_gl_renderer_draw_with_actors(&fresh, blocked,
                                    &couatl_draw, 1, view_projection, soft,
                                    pixels, WIDTH * 4) ||
                                memcmp(actor_first, soft, pixels)) drawn = 0;
                            blocked->walls[0] = (CSB_V22_DrawWall){
                                0.0f, -1.0f, 100.0f, -1.0f, -100.0f, 100.0f};
                            if (!soft ||
                                csb_v22_gl_renderer_set_torch_shadow_radius(&fresh, NAN) ||
                                !csb_v22_gl_renderer_set_torch_shadow_radius(&fresh, 0.0f) ||
                                !csb_v22_gl_renderer_draw_with_actors(&fresh, blocked,
                                    &couatl_draw, 1, view_projection, actor_first,
                                    pixels, WIDTH * 4) ||
                                !csb_v22_gl_renderer_set_torch_shadow_radius(&fresh, 0.04f) ||
                                !csb_v22_gl_renderer_draw_with_actors(&fresh, blocked,
                                    &couatl_draw, 1, view_projection, soft,
                                    pixels, WIDTH * 4)) drawn = 0;
                            for (size_t k = 0; drawn && k < pixels; k += 4)
                                penumbra += memcmp(actor_first+k, soft+k, 3) != 0;
                            if (penumbra < 20) drawn = 0;
                            if (drawn) printf("CSB solid wall penumbra: changed=%zu\n", penumbra);
                            free(soft);
                        }
                        blocked->walls[0].top = NAN;
                        if (csb_v22_gl_renderer_draw_with_actors(&fresh, blocked,
                                &couatl_draw, 1, view_projection, actor_first,
                                pixels, WIDTH * 4)) drawn = 0;
                        *blocked = packet;
                        if (drawn && (!csb_v22_gl_renderer_draw_with_actors(&fresh,
                                blocked, &couatl_draw, 1, view_projection,
                                actor_first, pixels, WIDTH * 4) ||
                                memcmp(actor_first, actor_second, pixels))) drawn = 0;
                        if (drawn) drawn = check_door_penumbra(&fresh, blocked, material,
                            &couatl_draw, view_projection, actor_first, actor_second, pixels);
                        free(blocked);
                    }
                    if (shadow_pixels < 100u) drawn = 0;
                    if (drawn) printf("CSB V2.2 torch wall visibility: shadow_pixels=%zu restored=yes\n",
                                      shadow_pixels);
                }
                if (drawn) {
                    /* The same source light can have a different linear
                     * spectrum without changing its visibility geometry. */
                    size_t colored = 0;
                    drawn = csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                        &couatl_draw, 1, view_projection, actor_first, pixels, WIDTH*4);
                    if (drawn) memcpy(saved, actor_first, pixels);
                    couatl_draw.torch_light_color[0] = 1.0f;
                    couatl_draw.torch_light_color[1] = 0.85f;
                    couatl_draw.torch_light_color[2] = 0.05f;
                    if (drawn) drawn = csb_v22_gl_renderer_draw_with_actors(&fresh,
                        &packet, &couatl_draw, 1, view_projection,
                        actor_second, pixels, WIDTH*4);
                    for (size_t k = 0; drawn && k < pixels; k += 4)
                        colored += memcmp(actor_first+k, actor_second+k, 3) != 0;
                    memset(couatl_draw.torch_light_color, 0,
                           sizeof(couatl_draw.torch_light_color));
                    if (drawn) drawn = csb_v22_gl_renderer_draw_with_actors(&fresh,
                        &packet, &couatl_draw, 1, view_projection,
                        actor_first, pixels, WIDTH*4) && !memcmp(saved, actor_first, pixels);
                    couatl_draw.torch_light_color[1] = NAN;
                    if (drawn && csb_v22_gl_renderer_draw_with_actors(&fresh,
                            &packet, &couatl_draw, 1, view_projection,
                            actor_second, pixels, WIDTH*4)) drawn = 0;
                    couatl_draw.torch_light_color[1] = 0.0f;
                    if (colored < 100u) drawn = 0;
                    if (drawn) printf("CSB point light spectrum: changed=%zu restored=yes\n", colored);
                }
                if (drawn) {
                    size_t retained = 0;
                    couatl_draw.torch_light_intensity = 0.60f;
                    drawn = csb_v22_gl_renderer_set_temporal_aa(&fresh, 1) &&
                        csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                            &couatl_draw, 1, view_projection, actor_first, pixels, WIDTH*4);
                    couatl_draw.torch_light_intensity = 0.61f;
                    if (drawn) drawn = csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                        &couatl_draw, 1, view_projection, actor_second, pixels, WIDTH*4) &&
                        csb_v22_gl_renderer_reset_temporal_aa(&fresh) &&
                        csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                            &couatl_draw, 1, view_projection, actor_first, pixels, WIDTH*4);
                    for (size_t k = 0; drawn && k < pixels; k += 4)
                        retained += memcmp(actor_first+k, actor_second+k, 3) != 0;
                    if (retained < 100u) {
                        fprintf(stderr, "Torch temporal history was reset: changed=%zu\n", retained);
                        drawn = 0;
                    }
                    if (drawn) printf("CSB V2.2 torch temporal history: changed=%zu\n", retained);
                    couatl_draw.torch_light_intensity = 2.0f;
                    if (drawn) drawn = csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                        &couatl_draw, 1, view_projection, actor_second, pixels, WIDTH*4) &&
                        csb_v22_gl_renderer_reset_temporal_aa(&fresh) &&
                        csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                            &couatl_draw, 1, view_projection, actor_first, pixels, WIDTH*4) &&
                        memcmp(actor_first, actor_second, pixels) == 0;
                    if (drawn) printf("CSB V2.2 torch abrupt change: history=reset\n");
                }
                if (drawn) {
                    /* A spectrum change invalidates history even when
                     * intensity and position remain identical. */
                    couatl_draw.torch_light_intensity = 0.65f;
                    drawn = csb_v22_gl_renderer_reset_temporal_aa(&fresh) &&
                        csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                            &couatl_draw, 1, view_projection, actor_first, pixels, WIDTH*4);
                    couatl_draw.torch_light_color[0] = 0.1f;
                    couatl_draw.torch_light_color[1] = 1.0f;
                    couatl_draw.torch_light_color[2] = 0.2f;
                    if (drawn) drawn = csb_v22_gl_renderer_draw_with_actors(&fresh,
                        &packet, &couatl_draw, 1, view_projection, actor_second, pixels, WIDTH*4) &&
                        csb_v22_gl_renderer_reset_temporal_aa(&fresh) &&
                        csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                            &couatl_draw, 1, view_projection, actor_first, pixels, WIDTH*4) &&
                        !memcmp(actor_first, actor_second, pixels);
                    memset(couatl_draw.torch_light_color, 0,
                           sizeof(couatl_draw.torch_light_color));
                    if (drawn) puts("CSB point light spectrum: temporal history reset=yes");
                }
                couatl_draw.torch_light_intensity = NAN;
                if (csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                        &couatl_draw, 1, view_projection, actor_second, pixels, WIDTH * 4))
                    drawn = 0;
                if (drawn) {
                    CSB_V22_DrawPacket *many = malloc(sizeof(*many));
                    CSB_V22_GLActorDraw lights[CSB_V22_GL_MAX_ACTORS];
                    size_t changed = 0;
                    if (!many) drawn = 0;
                    if (drawn) {
                        *many = packet;
                        many->wall_count = CSB_V22_DRAW_MAX_WALLS;
                        for (int w = 0; w < many->wall_count; ++w) {
                            float x = (float)(w / 4 - 8) * 2.5f;
                            float z = -0.5f - (w % 4) * 0.45f;
                            many->walls[w] = (CSB_V22_DrawWall){x,z,x+0.9f,z,0,1.5f};
                        }
                        for (int j = 0; j < CSB_V22_GL_MAX_ACTORS; ++j) {
                            lights[j] = couatl_draw;
                            lights[j].actor_key = 0;
                            lights[j].torch_light_position[0] = (float)(j-8) * 2.5f;
                            lights[j].torch_light_position[1] = 0.65f;
                            lights[j].torch_light_position[2] = -1.3f;
                            lights[j].torch_light_intensity = 0.65f;
                        }
                        drawn = csb_v22_gl_renderer_set_temporal_aa(&fresh, 0) &&
                            csb_v22_gl_renderer_draw_with_actors(&fresh, many, lights,
                                CSB_V22_GL_MAX_ACTORS, view_projection, actor_first, pixels, WIDTH*4);
                        int count = many->wall_count;
                        many->wall_count = 0;
                        if (drawn) drawn = csb_v22_gl_renderer_draw_with_actors(&fresh,
                            many, lights, CSB_V22_GL_MAX_ACTORS, view_projection,
                            actor_second, pixels, WIDTH*4);
                        many->wall_count = count;
                        for (size_t k = 0; drawn && k < pixels; k += 4)
                            changed += memcmp(actor_first+k, actor_second+k, 3) != 0;
                        if (changed < 100) drawn = 0;
                        if (drawn) printf("CSB multi-torch wall visibility: lights=%d walls=%d changed=%zu\n",
                            CSB_V22_GL_MAX_ACTORS, count, changed);
                    }
                    free(many);
                }
                if (drawn && getenv("FIRESTAFF_CSB_BENCH_TORCH")) {
                    double times[2][20];
                    uint64_t frequency = SDL_GetPerformanceFrequency();
                    for (int frame = -3; frame < 20 && drawn; ++frame) {
                        for (int lit = 0; lit < 2 && drawn; ++lit) {
                            couatl_draw.torch_light_intensity = lit ? 0.65f : 0.0f;
                            uint64_t start = SDL_GetPerformanceCounter();
                            drawn = csb_v22_gl_renderer_draw_with_actors(
                                &fresh, &packet, &couatl_draw, 1, view_projection,
                                actor_second, pixels, WIDTH * 4);
                            if (frame >= 0)
                                times[lit][frame] = (double)(SDL_GetPerformanceCounter()-start)
                                    * 1000.0 / (double)frequency;
                        }
                    }
                    if (drawn) for (int lit = 0; lit < 2; ++lit) {
                        qsort(times[lit], 20, sizeof(double), compare_milliseconds);
                        printf("CSB torch visibility %s: p50=%.3fms p95=%.3fms renderer=%s\n",
                               lit ? "lit" : "unlit", times[lit][10], times[lit][18],
                               (const char *)glGetString(GL_RENDERER));
                    }
                }
            }
            csb_v22_gl_renderer_destroy(&fresh);
            couatl_draw.torch_light_intensity = 0;
            memset(couatl_draw.torch_light_position, 0,
                   sizeof(couatl_draw.torch_light_position));
            if (!drawn || lit_scene_pixels < 100u) {
                fprintf(stderr, "local torch light test drawn=%d scene_pixels=%zu\n",
                        drawn, lit_scene_pixels);
                actor_ok = 0;
            }
            if (actor_ok) printf("CSB V2.2 local torch light: scene_pixels=%zu invalid=rejected\n",
                                 lit_scene_pixels);
        }
        if (actor_ok) {
            couatl_draw.metallic_bands = 0;
            for (step = 0; step < 2; ++step) {
                CSB_V22_GLRenderer fresh = {0};
                couatl_draw.emissive_bands = step ? 4u : 0u;
                couatl_draw.emissive_strength = 2.5f;
                int drawn = csb_v22_gl_renderer_create(
                    &fresh, WIDTH, HEIGHT,
                    material->albedo_rgba, sizeof(material->albedo_rgba),
                    material->detail_rgba, sizeof(material->detail_rgba),
                    environment, CSB_V22_ENV_FLOATS) &&
                    csb_v22_gl_renderer_draw_with_actors(
                        &fresh, &packet, &couatl_draw, 1, view_projection,
                        step ? actor_second : actor_first, pixels, WIDTH * 4);
                if (drawn) {
                    couatl_draw.emissive_bands = 16u;
                    if (csb_v22_gl_renderer_draw_with_actors(
                            &fresh, &packet, &couatl_draw, 1, view_projection,
                            actor_second, pixels, WIDTH * 4)) drawn = 0;
                    couatl_draw.emissive_bands = 4u;
                    couatl_draw.emissive_strength = NAN;
                    if (csb_v22_gl_renderer_draw_with_actors(
                            &fresh, &packet, &couatl_draw, 1, view_projection,
                            actor_second, pixels, WIDTH * 4)) drawn = 0;
                }
                csb_v22_gl_renderer_destroy(&fresh);
                if (!drawn) actor_ok = 0;
            }
            size_t changed_emission = 0;
            for (size_t k = 0; k < pixels; k += 4)
                changed_emission += memcmp(actor_first+k, actor_second+k, 3) != 0;
            if (actor_ok) {
                CSB_V22_GLRenderer fresh = {0};
                size_t changed_core = 0;
                couatl_draw.emissive_bands = 4u;
                couatl_draw.emissive_strength = 2.5f;
                couatl_draw.emissive_core = 0.55f;
                int drawn = csb_v22_gl_renderer_create(&fresh, WIDTH, HEIGHT,
                    material->albedo_rgba, sizeof(material->albedo_rgba),
                    material->detail_rgba, sizeof(material->detail_rgba),
                    environment, CSB_V22_ENV_FLOATS) &&
                    csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                        &couatl_draw, 1, view_projection, saved, pixels, WIDTH*4);
                for (size_t k = 0; drawn && k < pixels; k += 4)
                    changed_core += memcmp(saved+k, actor_second+k, 3) != 0;
                couatl_draw.emissive_core = NAN;
                if (drawn && csb_v22_gl_renderer_draw_with_actors(&fresh, &packet,
                        &couatl_draw, 1, view_projection, saved, pixels, WIDTH*4)) drawn = 0;
                couatl_draw.emissive_core = 0;
                csb_v22_gl_renderer_destroy(&fresh);
                if (!drawn || changed_core < 20u) actor_ok = 0;
                if (actor_ok) printf("CSB emissive core: changed=%zu invalid=rejected\n", changed_core);
            }
            if (changed_emission < 20u) actor_ok = 0;
            if (actor_ok) printf("CSB V2.2 emissive material band: changed=%zu invalid=rejected\n",
                                 changed_emission);
        }
        glPixelStorei(GL_UNPACK_ALIGNMENT, prior_unpack);
        free(couatl_rgba);
        free(actor_first);
        free(actor_second);
        free(couatl_mesh);
        free(couatl_packet);
        if (!actor_ok) goto cleanup;
        printf("CSB V2.2 odd source actor upload: width=%d frame=exact alignment=restored\n",
               width);
    }
    if (!csb_v22_gl_renderer_set_bloom(&renderer, 0.0f) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4)) goto cleanup;
    for (i = 0; i < pixels; i += 4)
        bloom_changed += memcmp(first + i, second + i, 3u) != 0;
    if (bloom_changed < 100u ||
        !csb_v22_gl_renderer_set_bloom(&renderer, 0.04f) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4) ||
        memcmp(first, second, pixels) != 0 ||
        csb_v22_gl_renderer_set_bloom(&renderer, -0.01f) ||
        csb_v22_gl_renderer_set_bloom(&renderer, 0.26f)) goto cleanup;
    if (!csb_v22_gl_renderer_set_contact_occlusion(&renderer, 0.0f) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4)) goto cleanup;
    for (i = 0; i < pixels; i += 4)
        contact_changed += memcmp(first + i, second + i, 3u) != 0;
    if (contact_changed < 100u ||
        !csb_v22_gl_renderer_set_contact_occlusion(&renderer, 0.3f) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4) ||
        memcmp(first, second, pixels) != 0 ||
        csb_v22_gl_renderer_set_contact_occlusion(&renderer, -0.01f) ||
        csb_v22_gl_renderer_set_contact_occlusion(&renderer, 1.01f))
        goto cleanup;
    if (!csb_v22_gl_renderer_set_reflection_blur(&renderer, 0.0f) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4)) goto cleanup;
    for (i = 0; i < pixels; i += 4)
        reflection_changed += memcmp(first + i, second + i, 3u) != 0;
    if (reflection_changed < 100u ||
        !csb_v22_gl_renderer_set_reflection_blur(&renderer, 1.0f) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4) ||
        memcmp(first, second, pixels) != 0 ||
        csb_v22_gl_renderer_set_reflection_blur(&renderer, -0.01f) ||
        csb_v22_gl_renderer_set_reflection_blur(&renderer, 1.01f))
        goto cleanup;
    if (!csb_v22_gl_renderer_set_diffuse_ibl(&renderer, 0.0f) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4)) goto cleanup;
    for (i = 0; i < pixels; i += 4)
        diffuse_ibl_changed += memcmp(first + i, second + i, 3u) != 0;
    if (diffuse_ibl_changed < 100u ||
        !csb_v22_gl_renderer_set_diffuse_ibl(&renderer, 1.0f) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4) ||
        memcmp(first, second, pixels) != 0 ||
        csb_v22_gl_renderer_set_diffuse_ibl(&renderer, -0.01f) ||
        csb_v22_gl_renderer_set_diffuse_ibl(&renderer, 1.01f))
        goto cleanup;
    if (!csb_v22_gl_renderer_set_integrated_reflection(&renderer, 0.0f) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4)) goto cleanup;
    for (i = 0; i < pixels; i += 4)
        integrated_reflection_changed +=
            memcmp(first + i, second + i, 3u) != 0;
    if (integrated_reflection_changed < 100u ||
        !csb_v22_gl_renderer_set_integrated_reflection(&renderer, 1.0f) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4) ||
        memcmp(first, second, pixels) != 0 ||
        csb_v22_gl_renderer_set_integrated_reflection(&renderer, -0.01f) ||
        csb_v22_gl_renderer_set_integrated_reflection(&renderer, 1.01f))
        goto cleanup;
    runtime->party_x = 9;
    runtime->party_y = 0;
    runtime->party_dir = 2;
    if (!build_packet(runtime, material, &packet, &entrance_quads) ||
        entrance_quads != 60 ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4)) goto cleanup;
    for (i = 0; i < pixels; i += 4) {
        changed += memcmp(first + i, second + i, 3u) != 0;
        if (i >= 4u && (i / 4u) % WIDTH != 0u)
            transitions += memcmp(first + i, first + i - 4u, 3u) != 0;
    }
    if (changed < 1000u || transitions < 10000u) goto cleanup;
    runtime->party_x = 8;
    runtime->party_y = 15;
    runtime->party_dir = 3;
    for (i = 0; i < 16u * 3u; ++i)
        ((uint8_t *)palette)[i] = 63u - ((uint8_t *)palette)[i];
    if (!csb_v22_live_material_build_f31(
            profile, (const uint8_t (*)[3])palette, &recolored) ||
        !csb_v22_source_environment_build(
            recolored->albedo_rgba, sizeof(recolored->albedo_rgba),
            recolored->rects, recolored_environment, CSB_V22_ENV_FLOATS) ||
        !build_packet(runtime, recolored, &packet, &quads) ||
        csb_v22_gl_renderer_update_materials(
            &renderer, recolored->albedo_rgba,
            sizeof(recolored->albedo_rgba), recolored->detail_rgba,
            sizeof(recolored->detail_rgba), recolored_environment,
            CSB_V22_ENV_FLOATS - 1u) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4) ||
        memcmp(first, second, pixels) != 0 ||
        !csb_v22_gl_renderer_update_materials(
            &renderer, recolored->albedo_rgba,
            sizeof(recolored->albedo_rgba), recolored->detail_rgba,
            sizeof(recolored->detail_rgba), recolored_environment,
            CSB_V22_ENV_FLOATS) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4)) goto cleanup;
    for (i = 0; i < pixels; i += 4)
        palette_changed += memcmp(first + i, second + i, 3u) != 0;
    {
        GLuint host_textures[4];
        GLint prior_textures[4], prior_active, prior_unpack, observed;
        GLint prior_row, prior_skip_row, prior_skip_pixel;
        GLint prior_unpack_buffer;
        GLuint host_unpack_buffer;
        int unit;
        glGetIntegerv(GL_ACTIVE_TEXTURE, &prior_active);
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &prior_unpack);
        glGetIntegerv(GL_UNPACK_ROW_LENGTH, &prior_row);
        glGetIntegerv(GL_UNPACK_SKIP_ROWS, &prior_skip_row);
        glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &prior_skip_pixel);
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,
                      &prior_unpack_buffer);
        for (unit = 0; unit < 4; ++unit) {
            glActiveTexture(GL_TEXTURE0 + unit);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &prior_textures[unit]);
        }
        glGenTextures(4, host_textures);
        for (unit = 0; unit < 4; ++unit) {
            glActiveTexture(GL_TEXTURE0 + unit);
            glBindTexture(GL_TEXTURE_2D, host_textures[unit]);
        }
        glActiveTexture(GL_TEXTURE7);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 8);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 97);
        glPixelStorei(GL_UNPACK_SKIP_ROWS, 1);
        glPixelStorei(GL_UNPACK_SKIP_PIXELS, 2);
        glGenBuffers(1, &host_unpack_buffer);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, host_unpack_buffer);
        if (!csb_v22_gl_renderer_update_materials(
                &renderer, material->albedo_rgba,
                sizeof(material->albedo_rgba), material->detail_rgba,
                sizeof(material->detail_rgba), environment,
                CSB_V22_ENV_FLOATS)) goto cleanup;
        glGetIntegerv(GL_ACTIVE_TEXTURE, &observed);
        if (observed != GL_TEXTURE7) goto cleanup;
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &observed);
        if (observed != 8) goto cleanup;
        glGetIntegerv(GL_UNPACK_ROW_LENGTH, &observed);
        if (observed != 97) goto cleanup;
        glGetIntegerv(GL_UNPACK_SKIP_ROWS, &observed);
        if (observed != 1) goto cleanup;
        glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &observed);
        if (observed != 2) goto cleanup;
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &observed);
        if (observed != (GLint)host_unpack_buffer) goto cleanup;
        for (unit = 0; unit < 4; ++unit) {
            glActiveTexture(GL_TEXTURE0 + unit);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &observed);
            if (observed != (GLint)host_textures[unit]) goto cleanup;
            glBindTexture(GL_TEXTURE_2D, (GLuint)prior_textures[unit]);
        }
        glActiveTexture(prior_active);
        glPixelStorei(GL_UNPACK_ALIGNMENT, prior_unpack);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, prior_row);
        glPixelStorei(GL_UNPACK_SKIP_ROWS, prior_skip_row);
        glPixelStorei(GL_UNPACK_SKIP_PIXELS, prior_skip_pixel);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint)prior_unpack_buffer);
        glDeleteBuffers(1, &host_unpack_buffer);
        glDeleteTextures(4, host_textures);
        printf("CSB V2.2 palette upload host textures: state=restored\n");
    }
    if (palette_changed < 1000u ||
        !csb_v22_gl_renderer_update_materials(
            &renderer, material->albedo_rgba,
            sizeof(material->albedo_rgba), material->detail_rgba,
            sizeof(material->detail_rgba), environment,
            CSB_V22_ENV_FLOATS) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4) ||
        memcmp(first, second, pixels) != 0) goto cleanup;
    if (csb_v22_gl_renderer_set_atmosphere(&renderer, -0.1f) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4) ||
        memcmp(first, second, pixels) != 0 ||
        !csb_v22_gl_renderer_set_atmosphere(&renderer, 0.2f) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4)) goto cleanup;
    for (i = 0; i < pixels; i += 4)
        atmosphere_changed += memcmp(first + i, second + i, 3u) != 0;
    if (atmosphere_changed < 1000u ||
        !csb_v22_gl_renderer_set_atmosphere(&renderer, 0.0f) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4) ||
        memcmp(first, second, pixels) != 0) goto cleanup;
    if (csb_v22_gl_renderer_set_exposure(&renderer, 0.0f) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4) ||
        memcmp(first, second, pixels) != 0 ||
        !csb_v22_gl_renderer_set_exposure(&renderer, 0.45f) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4) ||
        !write_capture(argc >= 6 ? argv[5] : NULL, second)) goto cleanup;
    for (i = 0; i < pixels; i += 4)
        exposure_changed += memcmp(first + i, second + i, 3u) != 0;
    if (exposure_changed < 1000u ||
        !csb_v22_gl_renderer_set_exposure(&renderer, 1.0f) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4) ||
        memcmp(first, second, pixels) != 0) goto cleanup;
    if (!csb_v22_gl_renderer_set_background(&renderer, 0, 0, 0) ||
        !csb_v22_gl_renderer_set_exposure(&renderer, 0.45f) ||
        !csb_v22_gl_renderer_set_atmosphere(&renderer, 0.045f) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  first, pixels, WIDTH * 4) ||
        !csb_v22_gl_viewport_open(&viewport, WIDTH, HEIGHT, profile,
                                  initial_palette) ||
        !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                  initial_palette, view_projection,
                                  second, pixels, WIDTH * 4,
                                  &viewport_quads) ||
        viewport_quads != PROBE_SCENE_QUADS || memcmp(first, second, pixels) != 0)
        goto cleanup;
    if (!csb_v22_gl_renderer_set_atmosphere(&renderer, 0.0f)) goto cleanup;
    if (getenv("FIRESTAFF_CSB_BUNDLED_TEST")) {
        CSB_V22_GLViewport bundle = {0};
        SDL_unsetenv_unsafe("FIRESTAFF_CSB_HDRI");
        SDL_unsetenv_unsafe("FIRESTAFF_CSB_PBR_DIR");
        int opened = csb_v22_gl_viewport_open(&bundle, WIDTH, HEIGHT,
                                              profile, initial_palette);
        int drawn = opened && csb_v22_gl_viewport_draw(
            &bundle, profile, runtime, initial_palette, view_projection,
            saved, pixels, WIDTH * 4, &viewport_quads);
        if (drawn && getenv("FIRESTAFF_CSB_BUNDLED_BENCH")) {
            uint64_t start = SDL_GetPerformanceCounter();
            for (int frame = 0; frame < 60; ++frame)
                if (!csb_v22_gl_viewport_draw(&bundle, profile, runtime,
                        initial_palette, view_projection, saved, pixels,
                        WIDTH * 4, &viewport_quads)) {
                    drawn = 0;
                    break;
                }
            printf("CSB bundled viewport: 60 frames %.3f ms/frame\n",
                   1000.0 * (SDL_GetPerformanceCounter() - start) /
                   SDL_GetPerformanceFrequency() / 60.0);
        }
        csb_v22_gl_viewport_close(&bundle);
        if (!drawn || memcmp(second, saved, pixels) == 0 ||
            !write_capture(getenv("FIRESTAFF_CSB_BUNDLED_CAPTURE"), saved))
            goto cleanup;
        SDL_setenv_unsafe("FIRESTAFF_CSB_HDRI", "", 1);
        opened = csb_v22_gl_viewport_open(&bundle, WIDTH, HEIGHT,
                                         profile, initial_palette);
        drawn = opened && csb_v22_gl_viewport_draw(
            &bundle, profile, runtime, initial_palette, view_projection,
            saved, pixels, WIDTH * 4, &viewport_quads);
        csb_v22_gl_viewport_close(&bundle);
        if (!drawn || memcmp(second, saved, pixels) == 0) goto cleanup;
        SDL_unsetenv_unsafe("FIRESTAFF_CSB_HDRI");
        SDL_setenv_unsafe("FIRESTAFF_CSB_PBR_DIR", "", 1);
        opened = csb_v22_gl_viewport_open(&bundle, WIDTH, HEIGHT,
                                         profile, initial_palette);
        drawn = opened && csb_v22_gl_viewport_draw(
            &bundle, profile, runtime, initial_palette, view_projection,
            saved, pixels, WIDTH * 4, &viewport_quads);
        csb_v22_gl_viewport_close(&bundle);
        if (!drawn || memcmp(second, saved, pixels) == 0) goto cleanup;
        SDL_setenv_unsafe("FIRESTAFF_CSB_HDRI", "", 1);
        puts("CSB bundled materials and HDR lighting: automatic loading verified.");
    }
    {
        const char *hdr_path = getenv("FIRESTAFF_CSB_HDRI_TEST");
        if (hdr_path && hdr_path[0]) {
            CSB_V22_GLViewport hdr_viewport = {0};
            int opened = SDL_setenv_unsafe("FIRESTAFF_CSB_HDRI", hdr_path, 1) == 0 &&
                csb_v22_gl_viewport_open(&hdr_viewport, WIDTH, HEIGHT,
                                         profile, initial_palette);
            SDL_setenv_unsafe("FIRESTAFF_CSB_HDRI", "", 1);
            int drawn = opened && csb_v22_gl_viewport_draw(
                &hdr_viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4, &viewport_quads);
            csb_v22_gl_viewport_close(&hdr_viewport);
            if (!drawn || memcmp(second, saved, pixels) == 0) goto cleanup;
            puts("CSB HDRI viewport: opt-in lighting differs from source.");
        }
    }
    if (!csb_v22_gl_session_open(&session, WIDTH, HEIGHT, profile,
                                  initial_palette) ||
        SDL_GL_GetCurrentContext() != context ||
        SDL_GL_GetCurrentWindow() != window ||
        !csb_v22_gl_session_draw(
            &session, profile, runtime, initial_palette, view_projection,
            saved, pixels, WIDTH * 4, &viewport_quads) ||
        viewport_quads != PROBE_SCENE_QUADS || memcmp(saved, second, pixels) != 0 ||
        SDL_GL_GetCurrentContext() != context ||
        SDL_GL_GetCurrentWindow() != window)
        goto cleanup;
    memcpy(changed_palette, initial_palette, sizeof(changed_palette));
    changed_palette[0][0] = 64;
    if (csb_v22_gl_session_draw(
            &session, profile, runtime, changed_palette, view_projection,
            first, pixels, WIDTH * 4, &viewport_quads) ||
        memcmp(first, second, pixels) != 0 ||
        SDL_GL_GetCurrentContext() != context ||
        SDL_GL_GetCurrentWindow() != window)
        goto cleanup;
    csb_v22_gl_session_close(&session);
    if (SDL_GL_GetCurrentContext() != context ||
        SDL_GL_GetCurrentWindow() != window) goto cleanup;
    if (!SDL_GL_MakeCurrent(window, NULL)) goto cleanup;
    {
        int detached_ok =
            csb_v22_gl_session_open(&session, WIDTH, HEIGHT, profile,
                                    initial_palette) &&
            SDL_GL_GetCurrentContext() == NULL &&
            csb_v22_gl_session_draw(
                &session, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads) &&
            memcmp(saved, second, pixels) == 0 &&
            SDL_GL_GetCurrentContext() == NULL;
        csb_v22_gl_session_close(&session);
        if (!SDL_GL_MakeCurrent(window, context) || !detached_ok)
            goto cleanup;
    }
    runtime->party_x = 9;
    runtime->party_y = 0;
    runtime->party_dir = 2;
    if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                  initial_palette, view_projection,
                                  second, pixels, WIDTH * 4,
                                  &viewport_quads) ||
        viewport_quads != 60 || memcmp(first, second, pixels) == 0)
        goto cleanup;
    if (getenv("FIRESTAFF_CSB_PBR_TEST_DIR")) {
        CSB_V22_GLViewport bundle = {0};
        unsigned long before = 0, after = 0;
        uint8_t *filtered = malloc(pixels), *restored = malloc(pixels);
        SDL_unsetenv_unsafe("FIRESTAFF_CSB_HDRI");
        SDL_unsetenv_unsafe("FIRESTAFF_CSB_PBR_DIR");
        int drawn = filtered && restored && csb_v22_gl_viewport_open(&bundle, WIDTH, HEIGHT,
                profile, initial_palette) &&
            !csb_v22_gl_viewport_set_floor_normal_filter(&bundle, 2) &&
            csb_v22_gl_viewport_set_floor_normal_filter(&bundle, 0) &&
            csb_v22_gl_viewport_draw(&bundle, profile, runtime,
                initial_palette, view_projection, saved, pixels,
                WIDTH * 4, &viewport_quads) &&
            csb_v22_gl_viewport_set_floor_normal_filter(&bundle, 1) &&
            csb_v22_gl_viewport_draw(&bundle, profile, runtime,
                initial_palette, view_projection, filtered, pixels,
                WIDTH * 4, &viewport_quads) &&
            csb_v22_gl_viewport_set_floor_normal_filter(&bundle, 0) &&
            csb_v22_gl_viewport_draw(&bundle, profile, runtime,
                initial_palette, view_projection, restored, pixels,
                WIDTH * 4, &viewport_quads) &&
            memcmp(saved, restored, pixels) == 0;
        /* Central original F31 corridor floor, away from wall edges.
         * Measure second differences to catch unresolved grazing slopes. */
        for (int y = 250; drawn && y < 300; ++y)
            for (int x = 260; x < 380; ++x)
                for (int c = 0; c < 3; ++c) {
                    size_t p = ((size_t)y * WIDTH + x) * 4u + c;
                    before += abs((int)saved[p-4*WIDTH] - 2*(int)saved[p] +
                                  (int)saved[p+4*WIDTH]);
                    after += abs((int)filtered[p-4*WIDTH] -
                                 2*(int)filtered[p] + (int)filtered[p+4*WIDTH]);
                }
        /* F31's ceiling is stippled, while the grazing projection can
         * stretch color grain into horizontal bands. Check the original
         * corridor pose before releasing the bundled viewport. */
        if (drawn) {
            unsigned long ceiling_curvature = 0, samples = 0;
            int saved_quads = viewport_quads;
            runtime->party_x = 9;
            runtime->party_y = 2;
            runtime->party_dir = 1;
            drawn = csb_v22_gl_viewport_draw(&bundle, profile, runtime,
                initial_palette, view_projection, filtered, pixels,
                WIDTH * 4, &viewport_quads);
            for (int y = 3; drawn && y < 25; ++y)
                for (int x = 30; x < 610; ++x)
                    for (int c = 0; c < 3; ++c) {
                        size_t p = ((size_t)y * WIDTH + x) * 4u + c;
                        ceiling_curvature += abs((int)filtered[p-4*WIDTH] -
                            2*(int)filtered[p] + (int)filtered[p+4*WIDTH]);
                        ++samples;
                    }
            /* Source wall relief must remain smooth between native texels
             * while the shared grain continues to supply fine detail. */
            unsigned long wall_curvature = 0, wall_samples = 0;
            for (int y = 40; drawn && y < 340; ++y)
                for (int x = 20; x < 620; ++x)
                    for (int c = 0; c < 3; ++c) {
                        size_t p = ((size_t)y * WIDTH + x) * 4u + c;
                        wall_curvature += abs((int)filtered[p-4] -
                            2*(int)filtered[p] + (int)filtered[p+4]);
                        wall_curvature += abs((int)filtered[p-4*WIDTH] -
                            2*(int)filtered[p] + (int)filtered[p+4*WIDTH]);
                        wall_samples += 2;
                    }
            if (!samples || ceiling_curvature * 10u >= samples * 55u ||
                !wall_samples || wall_curvature * 10u >= wall_samples * 75u)
                drawn = 0;
            /* Compare the linear HDR attachment at SDR white with the
             * ordinary sRGB output. The HDR frame stays in linear light
             * and readback preserves the top-down image orientation. */
            if (drawn) {
                float *linear = malloc(pixels * sizeof(float));
                size_t different = 0;
                float peak = 0.0f;
                memcpy(restored, filtered, pixels);
                drawn = linear &&
                    !csb_v22_gl_viewport_set_hdr_output(&bundle, 0.5f) &&
                    !csb_v22_gl_viewport_set_hdr_output(&bundle, 17.0f) &&
                    csb_v22_gl_viewport_set_hdr_output(&bundle, 1.0f) &&
                    !csb_v22_gl_viewport_read_hdr(&bundle, linear, pixels) &&
                    csb_v22_gl_viewport_shared_output(&bundle, 1) &&
                    csb_v22_gl_viewport_draw(&bundle, profile, runtime,
                        initial_palette, view_projection, NULL, 0, 0, &viewport_quads) &&
                    !csb_v22_gl_viewport_read_hdr(&bundle, linear, pixels - 1) &&
                    csb_v22_gl_viewport_read_hdr(&bundle, linear, pixels);
                for (size_t p = 0; drawn && p < pixels; p += 4u) {
                    for (int c = 0; c < 3; ++c) {
                        float v = linear[p+c];
                        float srgb = v <= 0.0031308f ? 12.92f*v :
                            1.055f*powf(v, 1.0f/2.4f)-0.055f;
                        int error = abs((int)(srgb*255.0f+0.5f) - restored[p+c]);
                        if (error > 2) ++different;
                    }
                }
                drawn = drawn && different < pixels / 100u &&
                    csb_v22_gl_viewport_set_hdr_output(&bundle, 4.0f) &&
                    csb_v22_gl_viewport_draw(&bundle, profile, runtime,
                        initial_palette, view_projection, NULL, 0, 0, &viewport_quads) &&
                    csb_v22_gl_viewport_read_hdr(&bundle, linear, pixels);
                for (size_t p = 0; drawn && p < pixels; ++p) {
                    if (!isfinite(linear[p]) || linear[p] < 0.0f || linear[p] > 4.01f)
                        drawn = 0;
                    if (linear[p] > peak) peak = linear[p];
                }
                if (peak <= 1.01f) drawn = 0;
                printf("CSB linear HDR: SDR mismatches=%zu peak=%.3f\n", different, peak);
                if (!csb_v22_gl_viewport_set_hdr_output(&bundle, 0.0f) ||
                    csb_v22_gl_viewport_read_hdr(&bundle, linear, pixels) ||
                    !csb_v22_gl_viewport_shared_output(&bundle, 0)) drawn = 0;
                free(linear);
            }
            printf("CSB shared wall relief: curvature %.3f\n",
                   wall_samples ? (double)wall_curvature / wall_samples : 0.0);
            printf("CSB shared ceiling grazing: vertical curvature %.3f\n",
                   samples ? (double)ceiling_curvature / samples : 0.0);
            runtime->party_x = 9;
            runtime->party_y = 0;
            runtime->party_dir = 2;
            viewport_quads = saved_quads;
        }
        csb_v22_gl_viewport_close(&bundle);
        free(filtered);
        free(restored);
        SDL_setenv_unsafe("FIRESTAFF_CSB_HDRI", "", 1);
        SDL_setenv_unsafe("FIRESTAFF_CSB_PBR_DIR", "", 1);
        /* The floor was 334,873 unfiltered and 194,490 filtered when the
         * filter came. Other changes have since smoothed it, so the filter
         * must still help and the sum must not climb back. */
        if (!drawn || !before || after >= before || after > 204000u) goto cleanup;
        printf("CSB shared floor grazing: second difference %lu -> %lu, restored=exact\n",
               before, after);
    }
    runtime->party_x = 8;
    runtime->party_y = 15;
    runtime->party_dir = 3;
    memcpy(changed_palette, initial_palette, sizeof(changed_palette));
    changed_palette[0][0] = 64;
    memcpy(saved, second, pixels);
    if (csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                 changed_palette, view_projection,
                                 second, pixels, WIDTH * 4,
                                 &viewport_quads) || viewport_quads != 60 ||
        memcmp(saved, second, pixels) != 0)
        goto cleanup;
    for (i = 0; i < sizeof(changed_palette); ++i)
        ((uint8_t *)changed_palette)[i] = 63u -
            ((uint8_t *)initial_palette)[i];
    if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                  changed_palette, view_projection,
                                  second, pixels, WIDTH * 4,
                                  &viewport_quads) ||
        viewport_quads != PROBE_SCENE_QUADS || memcmp(first, second, pixels) == 0)
        goto cleanup;
    {
        CSB_V22_GLViewport dynamic_viewport = {0};
        int dynamic_ok = csb_v22_gl_viewport_open(
                &dynamic_viewport, WIDTH, HEIGHT, profile,
                changed_palette) &&
            csb_v22_gl_viewport_draw(
                &dynamic_viewport, profile, runtime, changed_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads) &&
            viewport_quads == PROBE_SCENE_QUADS && memcmp(saved, second, pixels) == 0;
        csb_v22_gl_viewport_close(&dynamic_viewport);
        if (!dynamic_ok) goto cleanup;
    }
    if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                  initial_palette, view_projection,
                                  second, pixels, WIDTH * 4,
                                  &viewport_quads) ||
        memcmp(first, second, pixels) != 0) goto cleanup;
    memcpy(saved, second, pixels);
    runtime->current_level = 1;
    runtime->party_x = 0;
    runtime->party_y = 9;
    runtime->party_dir = 1;
    if (csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                 initial_palette, view_projection,
                                 second, pixels, WIDTH * 4,
                                 &viewport_quads) || viewport_quads != PROBE_SCENE_QUADS ||
        memcmp(saved, second, pixels) != 0) goto cleanup;
    runtime->current_level = 0;
    if (bench) {
        double milliseconds[120];
        uint64_t frequency = SDL_GetPerformanceFrequency();
        int frame;
        for (frame = -20; frame < 120; ++frame) {
            uint64_t start = SDL_GetPerformanceCounter();
            if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                           initial_palette, view_projection,
                                           second, pixels, WIDTH * 4,
                                           &viewport_quads)) goto cleanup;
            if (frame >= 0)
                milliseconds[frame] =
                    (double)(SDL_GetPerformanceCounter() - start) *
                    1000.0 / (double)frequency;
        }
        qsort(milliseconds, 120, sizeof(milliseconds[0]),
              compare_milliseconds);
        printf("CSB V2.2 viewport bench: frames=120 p50=%.3fms p95=%.3fms renderer=%s\n",
               milliseconds[60], milliseconds[114],
               (const char *)glGetString(GL_RENDERER));
    }
    if (!csb_v22_fmtowns_base_palette_rgb6(
            executable, executable_size, 0, palette) ||
        !csb_v22_fmtowns_mummy_front_build(
            graphics, graphics_size, palette, mummy_rgba,
            sizeof(mummy_rgba)) ||
        !csb_v22_mummy_mesh_build(
            mummy_rgba, sizeof(mummy_rgba),
            CSB_V22_F31_MUMMY_FRONT_WIDTH,
            CSB_V22_F31_MUMMY_FRONT_HEIGHT, mummy_mesh) ||
        !csb_v22_actor_packet_from_mummy(
            mummy_mesh, 0.0f, -0.75f, actor_packet) ||
        !csb_v22_gl_renderer_draw_with_actor(
            &renderer, &packet, actor_packet, mummy_rgba,
            sizeof(mummy_rgba), CSB_V22_F31_MUMMY_FRONT_WIDTH,
            CSB_V22_F31_MUMMY_FRONT_HEIGHT, view_projection,
            second, pixels, WIDTH * 4) ||
        !write_capture(argc >= 7 ? argv[6] : NULL, second)) goto cleanup;
    for (i = 0; i < pixels; i += 4)
        actor_changed += memcmp(first + i, second + i, 3u) != 0;
    if (actor_changed < 1000u) goto cleanup;
    memcpy(saved, second, pixels);
    if (csb_v22_gl_renderer_draw_with_actor(
            &renderer, &packet, actor_packet, mummy_rgba, 1u,
            CSB_V22_F31_MUMMY_FRONT_WIDTH,
            CSB_V22_F31_MUMMY_FRONT_HEIGHT, view_projection,
            second, pixels, WIDTH * 4) ||
        memcmp(saved, second, pixels) != 0) goto cleanup;
    {
        static const float positions[3][2] = {
            {-0.42f, -0.75f}, {0.0f, -0.9f}, {0.42f, -0.75f}
        };
        int member;
        for (member = 0; member < 3; ++member) {
            if (!csb_v22_actor_packet_from_mummy(
                    mummy_mesh, positions[member][0], positions[member][1],
                    &group_packets[member])) goto cleanup;
            group_draws[member].packet = &group_packets[member];
            group_draws[member].rgba = mummy_rgba;
            group_draws[member].rgba_size = sizeof(mummy_rgba);
            group_draws[member].width = CSB_V22_F31_MUMMY_FRONT_WIDTH;
            group_draws[member].height = CSB_V22_F31_MUMMY_FRONT_HEIGHT;
            group_draws[member].actor_key = 0;
        }
    }
    if (!csb_v22_gl_renderer_draw_with_actors(
            &renderer, &packet, group_draws, 3, view_projection,
            second, pixels, WIDTH * 4)) goto cleanup;
    for (i = 0; i < pixels; i += 4)
        group_changed += memcmp(saved + i, second + i, 3u) != 0;
    if (group_changed < 1000u) goto cleanup;
    memcpy(saved, second, pixels);
    group_draws[2].rgba_size = 1u;
    if (csb_v22_gl_renderer_draw_with_actors(
            &renderer, &packet, group_draws, 3, view_projection,
            second, pixels, WIDTH * 4) ||
        memcmp(saved, second, pixels) != 0 ||
        csb_v22_gl_renderer_draw_with_actors(
            &renderer, &packet, group_draws, CSB_V22_GL_MAX_ACTORS + 1,
            view_projection,
            second, pixels, WIDTH * 4) ||
        memcmp(saved, second, pixels) != 0) goto cleanup;
    {
        int actor;
        group_draws[2].rgba_size = sizeof(mummy_rgba);
        for (actor = 0; actor < CSB_V22_GL_MAX_ACTORS; ++actor) {
            float x = actor == CSB_V22_GL_MAX_ACTORS - 1
                ? 0.0f : ((float)(actor % 4) - 1.5f) * 0.6f;
            float z = actor == CSB_V22_GL_MAX_ACTORS - 1
                ? -0.7f : -1.2f - (float)(actor / 4) * 0.6f;
            if (!csb_v22_actor_packet_from_mummy(
                    mummy_mesh, x, z, &group_packets[actor])) goto cleanup;
            group_draws[actor].packet = &group_packets[actor];
            group_draws[actor].rgba = mummy_rgba;
            group_draws[actor].rgba_size = sizeof(mummy_rgba);
            group_draws[actor].width = CSB_V22_F31_MUMMY_FRONT_WIDTH;
            group_draws[actor].height = CSB_V22_F31_MUMMY_FRONT_HEIGHT;
            group_draws[actor].actor_key = 0;
        }
        if (!csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, group_draws,
                CSB_V22_GL_MAX_ACTORS - 1, view_projection,
                first, pixels, WIDTH * 4) ||
            !csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, group_draws,
                CSB_V22_GL_MAX_ACTORS, view_projection,
                second, pixels, WIDTH * 4)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            crowded_changed +=
                memcmp(first + i, second + i, 3u) != 0;
        if (crowded_changed < 100u) goto cleanup;
        printf("CSB V2.2 crowded original actors: count=%d added_changed=%zu\n",
               CSB_V22_GL_MAX_ACTORS, crowded_changed);
        if (bench_crowded) {
            double milliseconds[120];
            uint64_t frequency = SDL_GetPerformanceFrequency();
            int frame;
            memcpy(saved, second, pixels);
            for (frame = -20; frame < 120; ++frame) {
                uint64_t start = SDL_GetPerformanceCounter();
                if (!csb_v22_gl_renderer_draw_with_actors(
                        &renderer, &packet, group_draws,
                        CSB_V22_GL_MAX_ACTORS, view_projection,
                        second, pixels, WIDTH * 4)) goto cleanup;
                if (frame >= 0)
                    milliseconds[frame] =
                        (double)(SDL_GetPerformanceCounter() - start) *
                        1000.0 / (double)frequency;
            }
            if (memcmp(saved, second, pixels) != 0) goto cleanup;
            qsort(milliseconds, 120, sizeof(milliseconds[0]),
                  compare_milliseconds);
            printf("CSB V2.2 crowded actor bench: frames=120 p50=%.3fms p95=%.3fms renderer=%s\n",
                   milliseconds[60], milliseconds[114],
                   (const char *)glGetString(GL_RENDERER));
        }
    }
    runtime->current_level = 1;
    runtime->party_x = 2;
    runtime->party_y = 10;
    runtime->party_dir = 3;
    runtime->variant_id = strstr(argv[3], "CHTWJ.EXP")
        ? CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
    profile->variant_id = runtime->variant_id;
    runtime->party_state.PartyMapX = 2;
    runtime->party_state.PartyMapY = 10;
    runtime->party_state.PartyDirection = 3;
    if (csb_v1_runtime_f0195_group_add_all_active_groups(runtime) != 12 ||
        !csb_v22_scene_snapshot_build(square, &dungeon, 1, 2, 10, 3,
                                       &active_snapshot) ||
        !csb_v22_scene_things_collect_pc34(
            &dungeon, &active_snapshot, &active_things) ||
        active_things.count != 2 ||
        !csb_v22_scene_things_resolve_active_groups_pc34(
            runtime, &active_things, &active_resolved) ||
        !build_packet(runtime, material, &packet, &active_quads) ||
        !csb_v22_gl_renderer_draw(
            &renderer, &packet, view_projection, first, pixels,
            WIDTH * 4)) goto cleanup;
    {
        enum { VIEW_W = 448, VIEW_H = 272, FRAME_W = 640, FRAME_H = 400 };
        const size_t view_bytes = (size_t)VIEW_W * VIEW_H * 4u;
        const size_t frame_bytes = (size_t)FRAME_W * FRAME_H * 4u;
        uint8_t *view = (uint8_t *)malloc(view_bytes);
        uint8_t *frame = (uint8_t *)malloc(frame_bytes);
        uint8_t *bridged = (uint8_t *)malloc(frame_bytes);
        CSB_V22_GLFrameBridge bridge = {0};
        float aperture_projection[16];
        if (!csb_v22_gl_frame_bridge_projection(
                VIEW_W, VIEW_H, aperture_projection)) goto cleanup;
        int origin_y = runtime->variant_id == CSB_V1_VARIANT_FMTOWNS_JA
            ? 62 : 66;
        int x, y, composed = 0;
        if (view && frame &&
            csb_v22_gl_session_open(&session, VIEW_W, VIEW_H, profile,
                                    initial_palette) &&
            csb_v22_gl_session_draw(
                &session, profile, runtime, initial_palette,
                aperture_projection, view, view_bytes, VIEW_W * 4,
                &viewport_quads)) {
            memset(frame, 0x5a, frame_bytes);
            composed = csb_v22_viewport_composite_rgba(
                profile, view, view_bytes, VIEW_W, VIEW_H, VIEW_W * 4,
                frame, frame_bytes, FRAME_W, FRAME_H, FRAME_W * 4);
            for (y = 0; composed && y < FRAME_H; ++y)
                for (x = 0; x < FRAME_W; ++x) {
                    const uint8_t *pixel = frame +
                        ((size_t)y * FRAME_W + x) * 4u;
                    if (x < VIEW_W && y >= origin_y &&
                        y < origin_y + VIEW_H) {
                        const uint8_t *source = view +
                            ((size_t)(y - origin_y) * VIEW_W + x) * 4u;
                        if (memcmp(pixel, source, 4u) != 0) composed = 0;
                    } else if (pixel[0] != 0x5a || pixel[1] != 0x5a ||
                               pixel[2] != 0x5a || pixel[3] != 0x5a)
                        composed = 0;
                }
        }
        csb_v22_gl_session_close(&session);
        if (composed && bridged) {
            uint64_t bridge_open_start = SDL_GetPerformanceCounter();
            int saved_variant = profile->variant_id;
            /* Every known edition has a scene now, so refuse an unknown one. */
            profile->variant_id = CSB_V1_VARIANT_UNKNOWN;
            composed = !csb_v22_gl_frame_bridge_open(
                &bridge, 2, profile, initial_palette) &&
                !bridge.session.state && !bridge.viewport_rgba &&
                !bridge.page_rgba && SDL_GL_GetCurrentContext() == context;
            profile->variant_id = saved_variant;
            memset(bridged, 0x5a, frame_bytes);
            composed = composed && csb_v22_gl_frame_bridge_open(
                &bridge, 2, profile, initial_palette);
            if (composed && bench_palette)
                printf("CSB V2.2 original F31 bridge open: %.3fms\n",
                       (double)(SDL_GetPerformanceCounter() -
                           bridge_open_start) * 1000.0 /
                           (double)SDL_GetPerformanceFrequency());
            composed = composed && csb_v22_gl_frame_bridge_draw(
                    &bridge, profile, runtime, initial_palette,
                    aperture_projection, bridged, frame_bytes, FRAME_W * 4,
                    &viewport_quads) &&
                memcmp(bridged, frame, frame_bytes) == 0 &&
                SDL_GL_GetCurrentContext() == context;
            if (composed) {
                memcpy(bridged, frame, frame_bytes);
                composed = !csb_v22_gl_frame_bridge_draw(
                    &bridge, profile, runtime, initial_palette,
                    aperture_projection, bridged, frame_bytes - 1u,
                    FRAME_W * 4, &viewport_quads) &&
                    memcmp(bridged, frame, frame_bytes) == 0;
                if (composed)
                    composed = !csb_v22_gl_frame_bridge_draw(
                        &bridge, profile, runtime, initial_palette,
                        aperture_projection, bridged, frame_bytes,
                        FRAME_W * 4 - 1, &viewport_quads) &&
                        memcmp(bridged, frame, frame_bytes) == 0 &&
                        SDL_GL_GetCurrentContext() == context;
            }
            if (composed) {
                uint8_t page[320 * 200], palette[256][3];
                for (int color = 0; color < 256; ++color)
                    for (int channel = 0; channel < 3; ++channel)
                        palette[color][channel] = color < 16
                            ? initial_palette[color][channel]
                            : (uint8_t)(63u - initial_palette[color & 15][channel]);
                for (int y = 0; y < 200; ++y)
                    for (int x = 0; x < 320; ++x) {
                        unsigned index = (unsigned)(x + y) & 255u;
                        page[y * 320 + x] = (uint8_t)index;
                        for (int dy = 0; dy < 2; ++dy)
                            for (int dx = 0; dx < 2; ++dx) {
                                uint8_t *pixel = frame +
                                    ((y * 2 + dy) * FRAME_W + x * 2 + dx) * 4;
                                for (int c = 0; c < 3; ++c)
                                    pixel[c] = (uint8_t)((palette[index][c] << 2) |
                                                         (palette[index][c] >> 4));
                                pixel[3] = 255u;
                            }
                    }
                composed = fabsf(aperture_projection[0] -
                    160.0f * VIEW_H / (136.0f * VIEW_W)) < 0.0001f &&
                    csb_v22_gl_frame_bridge_draw(
                        &bridge, profile, runtime, initial_palette,
                        aperture_projection, frame, frame_bytes, FRAME_W * 4,
                        &viewport_quads) &&
                    csb_v22_gl_frame_bridge_draw_indexed(
                        &bridge, profile, runtime, palette, initial_palette,
                        page, sizeof(page), 320, bridged, frame_bytes,
                        FRAME_W * 4, &viewport_quads) &&
                    memcmp(frame, bridged, frame_bytes) == 0;
                if (composed) {
                    /* A changed HUD row and a changed DAC must invalidate the
                     * indexed-page cache. The aperture remains GPU-owned. */
                    const int x = 300, y = 5, index = 200;
                    int origin_x, origin_y;
                    csb_v1_boot_viewport_origin_pc34(profile, &origin_x, &origin_y);
                    uint8_t old_index = page[y * 320 + x];
                    uint8_t old_color[3];
                    memcpy(old_color, palette[index], sizeof(old_color));
                    page[y * 320 + x] = index;
                    page[80 * 320 + 50] ^= 0x7fu;
                    palette[index][0] = 63u;
                    palette[index][1] = 0u;
                    palette[index][2] = 31u;
                    for (int dy = 0; dy < 2; ++dy)
                        for (int dx = 0; dx < 2; ++dx) {
                            uint8_t *pixel = frame +
                                ((y * 2 + dy) * FRAME_W + x * 2 + dx) * 4;
                            pixel[0] = 255u;
                            pixel[1] = 0u;
                            pixel[2] = (uint8_t)((31u << 2) | (31u >> 4));
                        }
                    /* Other HUD pixels using this DAC entry also change. */
                    for (int py = 0; py < 200; ++py)
                        for (int px = 0; px < 320; ++px) {
                            if (py >= origin_y && py < origin_y + 136 &&
                                px >= origin_x && px < origin_x + 224) continue;
                            if (page[py * 320 + px] != index) continue;
                            for (int dy = 0; dy < 2; ++dy)
                                for (int dx = 0; dx < 2; ++dx) {
                                    uint8_t *pixel = frame +
                                        ((py * 2 + dy) * FRAME_W + px * 2 + dx) * 4;
                                    pixel[0] = 255u; pixel[1] = 0u;
                                    pixel[2] = (uint8_t)((31u << 2) | (31u >> 4));
                                }
                        }
                    composed = csb_v22_gl_frame_bridge_draw_indexed(
                        &bridge, profile, runtime, palette, initial_palette,
                        page, sizeof(page), 320, bridged, frame_bytes,
                        FRAME_W * 4, &viewport_quads) &&
                        memcmp(frame, bridged, frame_bytes) == 0;
                    page[y * 320 + x] = old_index;
                    page[80 * 320 + 50] ^= 0x7fu;
                    memcpy(palette[index], old_color, sizeof(old_color));
                    for (int py = 0; py < 200; ++py)
                        for (int px = 0; px < 320; ++px) {
                            if (py >= origin_y && py < origin_y + 136 &&
                                px >= origin_x && px < origin_x + 224) continue;
                            unsigned original_index = page[py * 320 + px];
                            if (original_index != (unsigned)index && !(px == x && py == y)) continue;
                            for (int dy = 0; dy < 2; ++dy)
                                for (int dx = 0; dx < 2; ++dx) {
                                    uint8_t *pixel = frame +
                                        ((py * 2 + dy) * FRAME_W + px * 2 + dx) * 4;
                                    for (int c = 0; c < 3; ++c) {
                                        uint8_t v = palette[original_index][c];
                                        pixel[c] = (uint8_t)((v << 2) | (v >> 4));
                                    }
                                }
                        }
                    composed = composed && csb_v22_gl_frame_bridge_draw_indexed(
                        &bridge, profile, runtime, palette, initial_palette,
                        page, sizeof(page), 320, bridged, frame_bytes,
                        FRAME_W * 4, &viewport_quads) &&
                        memcmp(frame, bridged, frame_bytes) == 0;
                }
                if (composed) {
                    composed = !csb_v22_gl_frame_bridge_draw_indexed(
                        &bridge, profile, runtime, palette, initial_palette,
                        page, sizeof(page) - 1u, 320, bridged, frame_bytes,
                        FRAME_W * 4, &viewport_quads) &&
                        !csb_v22_gl_frame_bridge_draw_indexed(
                            &bridge, profile, runtime, palette, initial_palette,
                            page, sizeof(page), INT_MAX, bridged, frame_bytes,
                            FRAME_W * 4, &viewport_quads) &&
                        memcmp(frame, bridged, frame_bytes) == 0;
                }
                if (composed) {
                    palette[0][0] = 64u;
                    composed = !csb_v22_gl_frame_bridge_draw_indexed(
                        &bridge, profile, runtime, palette, initial_palette,
                        page, sizeof(page), 320, bridged, frame_bytes,
                        FRAME_W * 4, &viewport_quads) &&
                        memcmp(frame, bridged, frame_bytes) == 0;
                }
            }
            if (composed && bench_bridge) {
                double milliseconds[120];
                uint64_t frequency = SDL_GetPerformanceFrequency();
                int sample;
                for (sample = -20; sample < 120; ++sample) {
                    uint64_t start = SDL_GetPerformanceCounter();
                    if (!csb_v22_gl_frame_bridge_draw(
                            &bridge, profile, runtime, initial_palette,
                            aperture_projection, bridged, frame_bytes,
                            FRAME_W * 4, &viewport_quads)) {
                        composed = 0;
                        break;
                    }
                    if (sample >= 0)
                        milliseconds[sample] =
                            (double)(SDL_GetPerformanceCounter() - start) *
                            1000.0 / (double)frequency;
                }
                if (composed) {
                    qsort(milliseconds, 120, sizeof(milliseconds[0]),
                          compare_milliseconds);
                    printf("CSB V2.2 original F31 bridge bench: frames=120 p50=%.3fms p95=%.3fms renderer=%s\n",
                           milliseconds[60], milliseconds[114],
                           (const char *)glGetString(GL_RENDERER));
                }
            }
            if (composed && bench_palette) {
                double milliseconds[120];
                double cold_milliseconds[4] = {0};
                uint8_t light_palettes[4][256][3];
                uint64_t frequency = SDL_GetPerformanceFrequency();
                int sample, light;
                /* ReDMCSB VIDEODRV.C G8151..G8156: cycle all four
                 * original F31 executable light rows on every draw. */
                for (light = 0; light < 4; ++light)
                    if (!csb_v22_fmtowns_base_palette_rgb6(
                            executable, executable_size, light,
                            light_palettes[light])) composed = 0;
                composed = composed &&
                    memcmp(light_palettes[0], initial_palette,
                           sizeof(initial_palette)) == 0 &&
                    memcmp(light_palettes[1], initial_palette,
                           sizeof(initial_palette)) != 0;
                for (sample = -20; composed && sample < 120; ++sample) {
                    const uint8_t (*draw_palette)[3] =
                        (const uint8_t (*)[3])light_palettes[(sample + 20) % 4];
                    uint64_t start = SDL_GetPerformanceCounter();
                    if (!csb_v22_gl_frame_bridge_draw(
                            &bridge, profile, runtime, draw_palette,
                            aperture_projection, bridged, frame_bytes,
                            FRAME_W * 4, &viewport_quads)) {
                        composed = 0;
                        break;
                    }
                    if (sample >= 0)
                        milliseconds[sample] =
                            (double)(SDL_GetPerformanceCounter() - start) *
                            1000.0 / (double)frequency;
                    else if (sample >= -20 && sample < -16)
                        cold_milliseconds[sample + 20] =
                            (double)(SDL_GetPerformanceCounter() - start) *
                            1000.0 / (double)frequency;
                }
                if (composed) {
                    qsort(milliseconds, 120, sizeof(milliseconds[0]),
                          compare_milliseconds);
                    printf("CSB V2.2 original F31 four-light-row palette bench: frames=120 p50=%.3fms p95=%.3fms cold=%.3f/%.3f/%.3f/%.3fms renderer=%s\n",
                           milliseconds[60], milliseconds[114],
                           cold_milliseconds[0], cold_milliseconds[1],
                           cold_milliseconds[2], cold_milliseconds[3],
                           (const char *)glGetString(GL_RENDERER));
                    composed = memcmp(bridged, frame, frame_bytes) != 0 &&
                        csb_v22_gl_frame_bridge_draw(
                            &bridge, profile, runtime, initial_palette,
                            aperture_projection, bridged, frame_bytes,
                            FRAME_W * 4, &viewport_quads) &&
                        memcmp(bridged, frame, frame_bytes) == 0;
                }
                if (composed) {
                    uint8_t evicted_palette[16][3];
                    uint8_t *row1_frame = (uint8_t *)malloc(frame_bytes);
                    if (!row1_frame) composed = 0;
                    else {
                        /* Non-indexed draws replace only the aperture. Keep
                         * the same HUD bytes on both sides of the comparison. */
                        memcpy(row1_frame, frame, frame_bytes);
                        memcpy(evicted_palette, initial_palette,
                               sizeof(evicted_palette));
                        evicted_palette[0][0] ^= 1u;
                        /* F0093 can change a register beyond the four
                         * executable light rows. Evict one cache slot,
                         * rebuild row 1 and compare complete frames. */
                        composed = csb_v22_gl_frame_bridge_draw(
                                &bridge, profile, runtime,
                                (const uint8_t (*)[3])light_palettes[1],
                                aperture_projection, row1_frame, frame_bytes,
                                FRAME_W * 4, &viewport_quads) &&
                            csb_v22_gl_frame_bridge_draw(
                                &bridge, profile, runtime, initial_palette,
                                aperture_projection, bridged, frame_bytes,
                                FRAME_W * 4, &viewport_quads) &&
                            csb_v22_gl_frame_bridge_draw(
                                &bridge, profile, runtime, evicted_palette,
                                aperture_projection, bridged, frame_bytes,
                                FRAME_W * 4, &viewport_quads) &&
                            csb_v22_gl_frame_bridge_draw(
                                &bridge, profile, runtime,
                                (const uint8_t (*)[3])light_palettes[1],
                                aperture_projection, bridged, frame_bytes,
                                FRAME_W * 4, &viewport_quads) &&
                            memcmp(bridged, row1_frame, frame_bytes) == 0 &&
                            csb_v22_gl_frame_bridge_draw(
                                &bridge, profile, runtime, initial_palette,
                                aperture_projection, bridged, frame_bytes,
                                FRAME_W * 4, &viewport_quads) &&
                            memcmp(bridged, frame, frame_bytes) == 0;
                        free(row1_frame);
                        if (composed)
                            puts("CSB V2.2 F31 palette eviction: row1/row0 restored=yes");
                    }
                }
            }
            if (composed) {
                /* ReDMCSB DUNVIEW.C F0128 owns the source frame. Verify
                 * V2.2-only history controls through the frame bridge,
                 * including return to the exact source-composed frame. */
                composed = !csb_v22_gl_frame_bridge_set_temporal_aa(
                        &bridge, 2) &&
                    !csb_v22_gl_frame_bridge_set_motion_blur(
                        &bridge, -0.1f) &&
                    csb_v22_gl_frame_bridge_set_temporal_aa(&bridge, 1) &&
                    csb_v22_gl_frame_bridge_set_motion_blur(&bridge, 0.25f) &&
                    csb_v22_gl_frame_bridge_draw(
                        &bridge, profile, runtime, initial_palette,
                        aperture_projection, bridged, frame_bytes, FRAME_W * 4,
                        &viewport_quads) &&
                    csb_v22_gl_frame_bridge_reset_temporal_aa(&bridge) &&
                    csb_v22_gl_frame_bridge_set_motion_blur(&bridge, 0.0f) &&
                    csb_v22_gl_frame_bridge_set_temporal_aa(&bridge, 0) &&
                    csb_v22_gl_frame_bridge_draw(
                        &bridge, profile, runtime, initial_palette,
                        aperture_projection, bridged, frame_bytes, FRAME_W * 4,
                        &viewport_quads) &&
                    memcmp(bridged, frame, frame_bytes) == 0 &&
                    SDL_GL_GetCurrentContext() == context;
            }
        }
        if (composed) {
            CSB_V22_GLPresenter presenter = {0};
            uint8_t page[320 * 200], palette[256][3] = {{0}};
            memset(page, 0, sizeof(page));
            memcpy(palette, initial_palette, sizeof(initial_palette));
            memset(frame, 0x5a, frame_bytes);
            memset(bridged, 0x5a, frame_bytes);
            composed = !csb_v22_gl_presenter_draw(
                    &presenter, 0, 2, 0, profile, runtime, palette,
                    initial_palette, page, sizeof(page), 320, bridged,
                    frame_bytes, FRAME_W * 4, &viewport_quads) &&
                !presenter.bridge.session.state &&
                memcmp(frame, bridged, frame_bytes) == 0 &&
                csb_v22_gl_frame_bridge_set_temporal_aa(&bridge, 1) &&
                csb_v22_gl_frame_bridge_set_motion_blur(&bridge, 0.15f) &&
                csb_v22_gl_frame_bridge_reset_temporal_aa(&bridge) &&
                csb_v22_gl_frame_bridge_draw_indexed(
                    &bridge, profile, runtime, palette, initial_palette,
                    page, sizeof(page), 320, frame, frame_bytes,
                    FRAME_W * 4, &viewport_quads) &&
                csb_v22_gl_presenter_draw(
                    &presenter, 1, 2, 1, profile, runtime, palette,
                    initial_palette, page, sizeof(page), 320, bridged,
                    frame_bytes, FRAME_W * 4, &viewport_quads) &&
                memcmp(frame, bridged, frame_bytes) == 0;
            if (composed) {
                void *session = presenter.bridge.session.state;
                composed = csb_v22_gl_frame_bridge_draw_indexed(
                    &bridge, profile, runtime, palette, initial_palette,
                    page, sizeof(page), 320, frame, frame_bytes,
                    FRAME_W * 4, &viewport_quads) &&
                    csb_v22_gl_presenter_draw(
                    &presenter, 1, 2, 0, profile, runtime, palette,
                    initial_palette, page, sizeof(page), 320, bridged,
                    frame_bytes, FRAME_W * 4, &viewport_quads) &&
                    presenter.bridge.session.state == session &&
                    memcmp(frame, bridged, frame_bytes) == 0;
                if (composed && bench_bridge) {
                    double milliseconds[120];
                    uint64_t frequency = SDL_GetPerformanceFrequency();
                    for (int sample = -20; sample < 120; ++sample) {
                        uint64_t start = SDL_GetPerformanceCounter();
                        if (!csb_v22_gl_presenter_draw(
                                &presenter, 1, 2, 0, profile, runtime,
                                palette, initial_palette, page, sizeof(page),
                                320, bridged, frame_bytes, FRAME_W * 4,
                                &viewport_quads)) {
                            composed = 0;
                            break;
                        }
                        if (sample >= 0)
                            milliseconds[sample] =
                                (double)(SDL_GetPerformanceCounter() - start) *
                                1000.0 / (double)frequency;
                    }
                    if (composed) {
                        qsort(milliseconds, 120, sizeof(milliseconds[0]),
                              compare_milliseconds);
                        printf("CSB V2.2 F31 indexed presenter: frames=120 "
                               "p50=%.3fms p95=%.3fms renderer=%s\n",
                               milliseconds[60], milliseconds[114],
                               (const char *)glGetString(GL_RENDERER));
                    }
                }
                /* Benchmark draws advance temporal history. The rejected
                 * palette must preserve the most recent output frame. */
                if (composed && bench_bridge) memcpy(frame, bridged, frame_bytes);
                palette[0][0] = 64;
                composed = composed && !csb_v22_gl_presenter_draw(
                    &presenter, 1, 2, 0, profile, runtime, palette,
                    initial_palette, page, sizeof(page), 320, bridged,
                    frame_bytes, FRAME_W * 4, &viewport_quads) &&
                    memcmp(frame, bridged, frame_bytes) == 0;
                palette[0][0] = initial_palette[0][0];
                composed = composed && csb_v22_gl_presenter_draw(
                    &presenter, 1, 1, 1, profile, runtime, palette,
                    initial_palette, page, sizeof(page), 320, bridged,
                    frame_bytes, FRAME_W * 4, &viewport_quads) &&
                    presenter.bridge.scale == 1;
                composed = composed && !csb_v22_gl_presenter_draw(
                    &presenter, 0, 1, 0, profile, runtime, palette,
                    initial_palette, page, sizeof(page), 320, bridged,
                    frame_bytes, FRAME_W * 4, &viewport_quads) &&
                    !presenter.bridge.session.state;
            }
            csb_v22_gl_presenter_close(&presenter);
            if (composed) {
                CSB_V1_VariantId saved_variant = runtime->variant_id;
                memcpy(frame, bridged, frame_bytes);
                runtime->variant_id = profile->variant_id ==
                    CSB_V1_VARIANT_FMTOWNS_EN ? CSB_V1_VARIANT_FMTOWNS_JA :
                                               CSB_V1_VARIANT_FMTOWNS_EN;
                composed = !csb_v22_gl_presenter_draw(
                    &presenter, 1, 2, 0, profile, runtime, palette,
                    initial_palette, page, sizeof(page), 320, bridged,
                    frame_bytes, FRAME_W * 4, &viewport_quads) &&
                    !presenter.bridge.session.state &&
                    memcmp(frame, bridged, frame_bytes) == 0;
                runtime->variant_id = saved_variant;
            }
            if (composed) {
                uint8_t padded_page[327 * 200];
                uint8_t *scaled = (uint8_t *)malloc((320 * 4 * 4 + 12) * 800u);
                int origin_x, origin_y;
                csb_v1_boot_viewport_origin_pc34(profile, &origin_x, &origin_y);
                if (!scaled) composed = 0;
                for (int color = 0; color < 256; ++color)
                    for (int c = 0; c < 3; ++c)
                        palette[color][c] = (uint8_t)((color + c * 13) & 63);
                memcpy(palette, initial_palette, sizeof(initial_palette));
                memset(padded_page, 0xee, sizeof(padded_page));
                for (int y = 0; y < 200; ++y)
                    for (int x = 0; x < 320; ++x)
                        padded_page[y * 327 + x] = (uint8_t)(x + y);
                for (int scale = 1; composed && scale <= 4; ++scale) {
                    int stride = 320 * scale * 4 + 12;
                    size_t size = (size_t)stride * 200 * scale;
                    memset(scaled, 0x5a, size);
                    composed = csb_v22_gl_presenter_draw(
                        &presenter, 1, scale, 1, profile, runtime, palette,
                        initial_palette, padded_page, sizeof(padded_page), 327,
                        scaled, size, stride, &viewport_quads);
                    for (int y = 0; composed && y < 200 * scale; ++y) {
                        for (int x = 0; x < 320 * scale; ++x) {
                            if (x >= origin_x * scale &&
                                x < (origin_x + 224) * scale &&
                                y >= origin_y * scale &&
                                y < (origin_y + 136) * scale) continue;
                            unsigned index = padded_page[
                                (y / scale) * 327 + x / scale];
                            const uint8_t *pixel = scaled + (size_t)y * stride + x * 4;
                            for (int c = 0; c < 3; ++c) {
                                unsigned v = palette[index][c];
                                if (pixel[c] != ((v << 2) | (v >> 4)))
                                    composed = 0;
                            }
                            if (pixel[3] != 255u) composed = 0;
                        }
                        for (int pad = 0; pad < 12; ++pad)
                            if (scaled[(size_t)y * stride + 320 * scale * 4 + pad]
                                != 0x5a) composed = 0;
                    }
                }
                free(scaled);
                csb_v22_gl_presenter_close(&presenter);
            }
        }
        csb_v22_gl_frame_bridge_close(&bridge);
        free(view);
        free(frame);
        free(bridged);
        if (!composed || SDL_GL_GetCurrentContext() != context)
            goto cleanup;
    }
    for (i = 0; i < (size_t)active_resolved.count; ++i) {
        const CSB_V22_SceneThing *group = &active_resolved.items[i];
        int member;
        if (group->type != 4 || group->creature_type != 10 ||
            !group->active_group_resolved) goto cleanup;
        for (member = 0; member < group->creature_count; ++member) {
            CSB_V22_F31_MummyAspect aspect;
            int mirror, width, height, visible;
            float actor_x, actor_z;
            uint8_t source[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
            uint8_t *rgba;
            int direction, delta;
            if (!csb_v22_scene_creature_in_f0115_order_pc34(
                    group, runtime->party_dir, member, &visible))
                goto cleanup;
            if (!visible) continue;
            if (active_actor_count >= CSB_V22_GL_MAX_ACTORS) goto cleanup;
            rgba = active_rgba[active_actor_count];
            direction = (group->active_directions >> (member*2)) & 3;
            delta = (runtime->party_dir - direction + 4) & 3;
            if (!csb_v22_mummy_aspect_for_group_pc34(
                    group, runtime->party_dir, member, &aspect, &mirror) ||
                !csb_v22_fmtowns_mummy_aspect_build(
                    graphics, graphics_size, palette, aspect, source,
                    sizeof(source), &width, &height) ||
                !csb_v22_bob_creature_build(10, delta,
                    aspect == CSB_V22_F31_MUMMY_ATTACK, palette, rgba,
                    sizeof(active_rgba[0]), source, width, height, !!mirror,
                    mummy_mesh)) goto cleanup;
            width = CSB_V22_BOB_TEXTURE_WIDTH;
            height = CSB_V22_BOB_TEXTURE_HEIGHT;
            if (
                !csb_v22_scene_creature_position_pc34(
                    group, runtime->party_dir, member, &actor_x, &actor_z) ||
                !csb_v22_actor_packet_from_mummy(
                    mummy_mesh, actor_x, actor_z,
                    &group_packets[active_actor_count])) goto cleanup;
            /* Independently apply the idle rig used by the viewport.
             * The original group has not moved at this checkpoint. */
            uint32_t motion_key = csb_v22_scene_creature_key(group->handle, member);
            float motion_origin[3] = {actor_x, 0.0f, actor_z};
            int motion_state = group->active_aspects[member] & 0x80u ? 2 : 0;
            if (csb_v22_creature_motion(group_packets[active_actor_count].vertices,
                    group_packets[active_actor_count].vertex_count, motion_origin,
                    10, delta, motion_state, 0.0f,
                    runtime->tick_count + (motion_key & 15u)) != 1) goto cleanup;
            group_draws[active_actor_count].packet =
                &group_packets[active_actor_count];
            group_draws[active_actor_count].rgba = rgba;
            group_draws[active_actor_count].rgba_size =
                (size_t)width * height * 4u;
            group_draws[active_actor_count].width = width;
            group_draws[active_actor_count].height = height;
            /* Match prepare_scene_actors for these placed C10 bodies
             * before comparing the direct draw with the viewport. */
            group_draws[active_actor_count].body_shadow_subject = 1;
            if (!csb_v22_bob_mummy_surface_detail(rgba, (size_t)width * height * 4u,
                    mummy_detail[active_actor_count],
                    sizeof(mummy_detail[active_actor_count]))) goto cleanup;
            group_draws[active_actor_count].detail_rgba = mummy_detail[active_actor_count];
            group_draws[active_actor_count].detail_size = sizeof(mummy_detail[active_actor_count]);
            group_draws[active_actor_count].dof_subject = 1;
            group_draws[active_actor_count].actor_key =
                (((uint32_t)group->handle & 0x3fffu) << 2) |
                (uint32_t)(member + 1);
            ++active_actor_count;
        }
    }
    if (active_actor_count != 3) goto cleanup;
    if (!csb_v22_gl_renderer_set_depth_of_field(&renderer, 0.65f) ||
        !csb_v22_gl_renderer_draw_with_actors(
            &renderer, &packet, group_draws, active_actor_count,
            view_projection,
            second, pixels, WIDTH * 4) ||
        !write_capture(argc >= 8 ? argv[7] : NULL, second)) goto cleanup;
    for (i = 0; i < pixels; i += 4)
        active_changed += memcmp(first + i, second + i, 3u) != 0;
    if (active_changed < 100u) goto cleanup;
    cached_uploads = csb_v22_gl_renderer_actor_upload_count(&renderer);
    memcpy(saved, second, pixels);
    if (!csb_v22_gl_renderer_draw_with_actors(
            &renderer, &packet, group_draws, active_actor_count,
            view_projection, second, pixels, WIDTH * 4) ||
        memcmp(saved, second, pixels) != 0 ||
        csb_v22_gl_renderer_actor_upload_count(&renderer) != cached_uploads)
        goto cleanup;
    {
        uint64_t uploads = csb_v22_gl_renderer_scene_upload_count(&renderer);
        float original = packet.vertices[0];
        if (!csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, group_draws, active_actor_count,
                view_projection, second, pixels, WIDTH * 4) ||
            csb_v22_gl_renderer_scene_upload_count(&renderer) != uploads)
            goto cleanup;
        packet.vertices[0] = original + 0.125f;
        if (!csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, group_draws, active_actor_count,
                view_projection, second, pixels, WIDTH * 4) ||
            csb_v22_gl_renderer_scene_upload_count(&renderer) != uploads + 1)
            goto cleanup;
        packet.vertices[0] = original;
        if (!csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, group_draws, active_actor_count,
                view_projection, second, pixels, WIDTH * 4) ||
            csb_v22_gl_renderer_scene_upload_count(&renderer) != uploads + 2 ||
            memcmp(saved, second, pixels) != 0) goto cleanup;
        puts("CSB static scene uploads: exact reuse and in-place edits verified.");
    }
    active_rgba[0][0] ^= 1u;
    if (!csb_v22_gl_renderer_draw_with_actors(
            &renderer, &packet, group_draws, active_actor_count,
            view_projection, second, pixels, WIDTH * 4) ||
        csb_v22_gl_renderer_actor_upload_count(&renderer) !=
            cached_uploads + 1u) goto cleanup;
    active_rgba[0][0] ^= 1u;
    if (!csb_v22_gl_renderer_draw_with_actors(
            &renderer, &packet, group_draws, active_actor_count,
            view_projection, second, pixels, WIDTH * 4) ||
        memcmp(saved, second, pixels) != 0) goto cleanup;
    {
        uint64_t uploads = csb_v22_gl_renderer_actor_upload_count(&renderer);
        group_draws[0].texture_id = 1001;
        if (!csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, group_draws, active_actor_count,
                view_projection, second, pixels, WIDTH * 4) ||
            csb_v22_gl_renderer_actor_upload_count(&renderer) != uploads + 1 ||
            !csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, group_draws, active_actor_count,
                view_projection, second, pixels, WIDTH * 4) ||
            csb_v22_gl_renderer_actor_upload_count(&renderer) != uploads + 1)
            goto cleanup;
        active_rgba[0][0] ^= 1u;
        group_draws[0].texture_id = 1002;
        if (!csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, group_draws, active_actor_count,
                view_projection, second, pixels, WIDTH * 4) ||
            csb_v22_gl_renderer_actor_upload_count(&renderer) != uploads + 2)
            goto cleanup;
        active_rgba[0][0] ^= 1u;
        group_draws[0].texture_id = 0;
        if (!csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, group_draws, active_actor_count,
                view_projection, second, pixels, WIDTH * 4) ||
            memcmp(saved, second, pixels) != 0) goto cleanup;
        puts("CSB actor texture identities: reuse and revision verified.");
    }
    /* Match the viewport's source-selected horizontal orientation when
     * comparing its output with the independently driven renderer. */
    if (!csb_v22_gl_renderer_set_horizontal_source_flip(&renderer,
            csb_v22_source_horizontal_flip(runtime->party_x, runtime->party_y,
                                           runtime->party_dir)) ||
        !csb_v22_gl_renderer_set_atmosphere(&renderer, 0.045f) ||
        !csb_v22_gl_renderer_draw_with_actors(&renderer, &packet, group_draws,
            active_actor_count, view_projection, second, pixels, WIDTH * 4))
        goto cleanup;
    if (!csb_v22_gl_viewport_draw(
            &viewport, profile, runtime, initial_palette,
            view_projection, first, pixels, WIDTH * 4,
            &viewport_quads) || viewport_quads != active_quads ||
        memcmp(first, second, pixels) != 0 ||
        !write_capture(getenv("FIRESTAFF_CSB_MUMMY_CAPTURE"), first))
        goto cleanup;
    /* A fixed original-media group must deform as simulation time advances,
     * and return exactly to the same image when the tick is restored. */
    {
        uint32_t tick = runtime->tick_count;
        size_t animated = 0;
        runtime->tick_count = tick + 8u;
        int drawn = csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, first, pixels, WIDTH * 4,
            &viewport_quads);
        runtime->tick_count = tick;
        if (!drawn) goto cleanup;
        for (i = 0; i < pixels; i += 4)
            animated += memcmp(first + i, second + i, 3u) != 0;
        if (animated < 20u || !csb_v22_gl_viewport_draw(&viewport, profile,
                runtime, initial_palette, view_projection, first, pixels,
                WIDTH * 4, &viewport_quads) || memcmp(first, second, pixels))
            goto cleanup;
        printf("CSB original Mummy idle motion: changed=%zu restored=yes\n", animated);
    }
    if (!csb_v22_gl_renderer_set_depth_of_field(&renderer, 0.0f) ||
        !csb_v22_gl_renderer_set_atmosphere(&renderer, 0.0f)) goto cleanup;
    if (getenv("FIRESTAFF_CSB_V22_MUMMY_BUNDLED_CAPTURE")) {
        CSB_V22_GLViewport bundle = {0};
        SDL_unsetenv_unsafe("FIRESTAFF_CSB_PBR_DIR");
        SDL_unsetenv_unsafe("FIRESTAFF_CSB_HDRI");
        int drawn = csb_v22_gl_viewport_open(&bundle, WIDTH, HEIGHT,
                profile, initial_palette) &&
            csb_v22_gl_viewport_draw(&bundle, profile, runtime,
                initial_palette, view_projection, first, pixels,
                WIDTH * 4, &viewport_quads);
        csb_v22_gl_viewport_close(&bundle);
        SDL_setenv_unsafe("FIRESTAFF_CSB_PBR_DIR", "", 1);
        SDL_setenv_unsafe("FIRESTAFF_CSB_HDRI", "", 1);
        if (!drawn || !write_capture(
                getenv("FIRESTAFF_CSB_V22_MUMMY_BUNDLED_CAPTURE"), first))
            goto cleanup;
    }
    if (!csb_v22_gl_viewport_draw(
            &viewport, profile, runtime, changed_palette,
            view_projection, first, pixels, WIDTH * 4,
            &viewport_quads) || memcmp(first, second, pixels) == 0 ||
        !csb_v22_gl_viewport_draw(
            &viewport, profile, runtime, initial_palette,
            view_projection, first, pixels, WIDTH * 4,
            &viewport_quads) || memcmp(first, second, pixels) != 0)
        goto cleanup;
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x1003u, NULL, NULL, NULL);
        int rejected;
        if (!record || record[4] != 10u) goto cleanup;
        record[4] = 27u; /* Reject a creature type outside the source table. */
        rejected = !csb_v22_gl_viewport_draw(
            &viewport, profile, runtime, initial_palette,
            view_projection, first, pixels, WIDTH * 4,
            &viewport_quads) && viewport_quads == active_quads &&
            memcmp(first, second, pixels) == 0;
        record[4] = 10u;
        if (!rejected) goto cleanup;
    }
    /* ReDMCSB GROUP1.C F0195 schedules C37 at GameTime + 1; F0002
     * processes the heap before incrementing GameTime. */
    if (csb_v1_runtime_tick_v1(runtime) != 1 ||
        csb_v1_runtime_tick_v1(runtime) != 1 ||
        runtime->active_group_state[0].group_thing != 0x1003u ||
        runtime->active_group_state[0].directions != 0x0005u ||
        !csb_v22_gl_viewport_draw(
            &viewport, profile, runtime, initial_palette,
            view_projection, first, pixels, WIDTH * 4,
            &viewport_quads) ||
        !write_capture(argc >= 9 ? argv[8] : NULL, first)) goto cleanup;
    for (i = 0; i < pixels; i += 4)
        turn_changed += memcmp(first + i, second + i, 3u) != 0;
    if (turn_changed < 100u) goto cleanup;
    /* Original map 1 places Rockpile group 0x100a at (15,5). */
    runtime->party_x = runtime->party_state.PartyMapX = 15;
    runtime->party_y = runtime->party_state.PartyMapY = 6;
    runtime->party_dir = runtime->party_state.PartyDirection = 0;
    if (!build_packet(runtime, material, &packet, &rock_quads) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  first, pixels, WIDTH * 4) ||
        !csb_v22_gl_viewport_draw(
            &viewport, profile, runtime, initial_palette,
            view_projection, second, pixels, WIDTH * 4,
            &viewport_quads) ||
        viewport_quads != rock_quads ||
        !write_capture(argc >= 13 ? argv[12] : NULL, second)) goto cleanup;
    for (i = 0; i < pixels; i += 4)
        rock_changed += memcmp(first + i, second + i, 3u) != 0;
    if (rock_changed < 100u) goto cleanup;
    {
        CSB_V1_RuntimeActiveGroupState *rock = NULL;
        int slot;
        for (slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) rock = &runtime->active_group_state[slot];
        if (!rock || rock->aspect[0] & 0x80u) goto cleanup;
        rock->aspect[0] |= 0x80u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4)
            rock_attack_changed +=
                memcmp(first + i, second + i, 3u) != 0;
        rock->aspect[0] &= 0x7fu;
        if (rock_attack_changed < 100u) {
            fprintf(stderr, "Rockpile attack changed only %zu pixels\n", rock_attack_changed);
            goto cleanup;
        }
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *group = NULL;
        uint16_t old_directions;
        uint8_t old_aspects[4];
        const int types[] = {5, 19, 25, 10};
        if (!record || record[4] != 7u ||
            !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (int slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) group = &runtime->active_group_state[slot];
        if (!group) goto cleanup;
        old_directions = group->directions;
        memcpy(old_aspects, group->aspect, sizeof(old_aspects));
        /* Optional private review captures from the live viewport. The fixture
         * controls direction and attack for every type without changing the
         * original dungeon. C20 uses the F0093 row 0 owner for map 6 and
         * C24 uses the owner for maps 3/9. Other types use the fixture palette. */
        if (getenv("FIRESTAFF_CSB_PRIVATE_ALL_CAPTURE")) {
            for (int type = 0; type < 27; ++type) {
                for (int pose = 0; pose < 5; ++pose) {
                    int delta = pose == 4 ? 2 : pose;
                    char path[512];
                    uint8_t owner_palette[256][3] = {{0}};
                    const uint8_t (*capture_palette)[3] = initial_palette;
                    record[4] = (uint8_t)type;
                    group->directions = (uint16_t)(((runtime->party_dir + delta) & 3) * 0x55u);
                    memset(group->aspect, pose == 4 ? 0x80 : 0, sizeof(group->aspect));
                    if (type == 20 || type == 24) {
                        memcpy(owner_palette, initial_palette, sizeof(initial_palette));
                        csb_v1_fmtowns_f0093_viewport_palette(owner_palette, 0,
                            type == 20 ? 4 : 10, type == 20 ? 5 : 11);
                        capture_palette = (const uint8_t (*)[3])owner_palette;
                    }
                    if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                            capture_palette, view_projection, first, pixels, WIDTH*4,
                            &viewport_quads)) goto cleanup;
                    int n = snprintf(path, sizeof(path), "%s/C%02d-p%d.ppm",
                                     getenv("FIRESTAFF_CSB_PRIVATE_ALL_CAPTURE"), type, pose);
                    if (n < 0 || (size_t)n >= sizeof(path) ||
                        !write_capture(path, first)) goto cleanup;
                }
            }
            record[4] = 7;
            group->directions = old_directions;
            memcpy(group->aspect, old_aspects, sizeof(old_aspects));
        }
        for (int t = 0; t < 4; ++t) {
            size_t visible_delta = 0, rotation_delta = 0;
            record[4] = (uint8_t)types[t];
            group->directions = (uint16_t)(((runtime->party_dir + 2) & 3) * 0x55u);
            memset(group->aspect, 0, sizeof(group->aspect));
            if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, first, pixels, WIDTH * 4,
                    &viewport_quads)) goto cleanup;
            group->directions = (uint16_t)(((runtime->party_dir + 1) & 3) * 0x55u);
            if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, second, pixels, WIDTH * 4,
                    &viewport_quads)) goto cleanup;
            for (i = 0; i < pixels; i += 4) {
                visible_delta += memcmp(saved + i, first + i, 3u) != 0;
                rotation_delta += memcmp(first + i, second + i, 3u) != 0;
            }
            if (visible_delta < 100u || rotation_delta < 100u) goto cleanup;
            if (getenv("FIRESTAFF_CSB_BOB_CAPTURE_DIR")) {
                char path[512];
                int n = snprintf(path, sizeof(path), "%s/creature-%d.ppm",
                    getenv("FIRESTAFF_CSB_BOB_CAPTURE_DIR"), types[t]);
                if (n < 0 || (size_t)n >= sizeof(path) ||
                    !write_capture(path, first)) goto cleanup;
            }
            if (types[t] == 19) {
                /* All members face the same direction. Compare each
                 * unflipped pose to its mirror and a cached repeat. */
                static const int deltas[] = {2, 3, 0, 2};
                static const char *const captures[] = {
                    "FIRESTAFF_CSB_V22_ZYTAZ_CAPTURE", "FIRESTAFF_CSB_V22_ZYTAZ_SIDE_CAPTURE",
                    "FIRESTAFF_CSB_V22_ZYTAZ_REAR_CAPTURE", "FIRESTAFF_CSB_V22_ZYTAZ_ATTACK_CAPTURE"
                };
                size_t changed[4] = {0};
                GLuint primitives[4] = {0};
                if (!check_zytaz_projection(graphics, graphics_size, initial_palette))
                    goto cleanup;
                for (int pose = 0; pose < 4; ++pose) {
                    for (int step = 0; step < 3; ++step) {
                        int delta = step == 1 && pose == 1 ? 1 : deltas[pose];
                        int aspect = pose == 3 ? 0x80 : 0;
                        if (step == 1) aspect |= pose == 2 ? 0xc0 : 0x40;
                        if (step == 2 && pose == 1) aspect = 0xc0;
                        group->directions = ((runtime->party_dir + 4 - delta) & 3)*0x55u;
                        memset(group->aspect, aspect, sizeof(group->aspect));
                        if (!step) {
                            if (!viewport_primitive_count(&viewport, profile, runtime,
                                    initial_palette, view_projection, first, pixels,
                                    &viewport_quads, &primitives[pose])) goto cleanup;
                        } else if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                initial_palette, view_projection, second,
                                pixels, WIDTH * 4, &viewport_quads)) goto cleanup;
                        if (!step && !write_capture(getenv(captures[pose]), first))
                            goto cleanup;
                        if (step == 1)
                            for (i = 0; i < pixels; i += 4)
                                changed[pose] += memcmp(first + i, second + i, 3) != 0;
                        if (step == 2 && memcmp(first, second, pixels)) goto cleanup;
                    }
                    if (pose == 2 ? changed[pose] != 0 : changed[pose] < 100)
                        goto cleanup;
                }
                /* G649 must submit fewer primitives than every visible pose. */
                if (primitives[2]+1000 >= primitives[0] ||
                    primitives[2]+1000 >= primitives[1] ||
                    primitives[2]+1000 >= primitives[3]) goto cleanup;
                printf("CSB Zytaz front/side/rear/attack primitives=%u/%u/%u/%u\n",
                       primitives[0], primitives[1], primitives[2], primitives[3]);
                printf("CSB Zytaz front/side/rear/attack flips=%zu/%zu/%zu/%zu restored=yes\n",
                       changed[0], changed[1], changed[2], changed[3]);
            }
            if (types[t] == 10) {
                /* G614 takes precedence over attack in F0115:5321-5334.
                 * Turn back towards the party before testing G616. */
                static const int deltas[] = {1, 0, 2, 2, 2};
                static const uint8_t aspects[] = {0, 0, 0x80u, 0xc0u, 0x80u};
                static const char *captures[] = {
                    "FIRESTAFF_CSB_MUMMY_SIDE_CAPTURE", "FIRESTAFF_CSB_MUMMY_BACK_CAPTURE",
                    "FIRESTAFF_CSB_MUMMY_ATTACK_CAPTURE", NULL, NULL
                };
                size_t changed[5] = {0};
                for (int step = 0; step < 5; ++step) {
                    int direction = (runtime->party_dir - deltas[step] + 4) & 3;
                    group->directions = (uint16_t)(direction * 0x55u);
                    group->aspect[0] = aspects[step];
                    if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                            initial_palette, view_projection, second, pixels,
                            WIDTH * 4, &viewport_quads)) goto cleanup;
                    for (i = 0; i < pixels; i += 4)
                        changed[step] += memcmp(first + i, second + i, 3u) != 0;
                    /* Compare the flipped strike with the unflipped
                     * strike and require the cached pose to return. */
                    if (step == 2) memcpy(first, second, pixels);
                    if (captures[step] && !write_capture(getenv(captures[step]), second))
                        goto cleanup;
                }
                if (changed[0] < 100 || changed[1] < 100 || changed[2] < 100 ||
                    changed[3] < 100 || changed[4] != 0 ||
                    memcmp(first, second, pixels)) goto cleanup;
                printf("CSB Mummy side=%zu back=%zu attack=%zu flipped=%zu restored=yes\n",
                       changed[0], changed[1], changed[2], changed[3]);
            }
            printf("CSB Modern authored creature %d: visible=%zu rotated=%zu\n",
                   types[t], visible_delta, rotation_delta);
        }
        record[4] = 7u;
        group->directions = old_directions;
        memcpy(group->aspect, old_aspects, sizeof(old_aspects));
        if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, second, pixels, WIDTH * 4,
                &viewport_quads) || memcmp(saved, second, pixels) != 0)
            goto cleanup;
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *screamer = NULL;
        int slot;
        if (!record || record[4] != 7u) goto cleanup;
        for (slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) screamer = &runtime->active_group_state[slot];
        if (!screamer || screamer->aspect[0] & 0x80u ||
            !check_slot_projection(graphics, graphics_size, 6)) goto cleanup;
        record[4] = 6u; /* Source C06 art on the original C07 group pose. */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_SCREAMER_CAPTURE"),
                           first)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            screamer_changed +=
                memcmp(first + i, second + i, 3u) != 0;
        screamer->aspect[0] |= 0x80u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_SCREAMER_ATTACK_CAPTURE"),
                           saved)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            screamer_attack_changed +=
                memcmp(saved + i, first + i, 3u) != 0;
        screamer->aspect[0] &= 0x7fu;
        record[4] = 7u;
        if (screamer_changed < 100u || screamer_attack_changed < 100u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 original Screamer: front_delta=%zu attack_delta=%zu restored=yes\n",
               screamer_changed, screamer_attack_changed);
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *ghost = NULL;
        int slot;
        if (!record || record[4] != 7u) goto cleanup;
        for (slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) ghost = &runtime->active_group_state[slot];
        if (!ghost || ghost->aspect[0] & 0xc0u ||
            !check_slot_projection(graphics, graphics_size, 8)) goto cleanup;
        record[4] = 8u; /* Source C08 art on the original C07 group pose. */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_GHOST_CAPTURE"), first))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            ghost_changed += memcmp(first + i, second + i, 3u) != 0;
        ghost->aspect[0] |= 0x80u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        if (!write_capture(getenv("FIRESTAFF_CSB_V22_GHOST_ATTACK_CAPTURE"), saved))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            ghost_attack_changed += memcmp(saved + i, first + i, 3u) != 0;
        if (bench_ghost) {
            double milliseconds[120];
            uint64_t frequency = SDL_GetPerformanceFrequency();
            int frame;
            for (frame = -20; frame < 120; ++frame) {
                uint64_t start = SDL_GetPerformanceCounter();
                if (!csb_v22_gl_viewport_draw(
                        &viewport, profile, runtime, initial_palette,
                        view_projection, saved, pixels, WIDTH * 4,
                        &viewport_quads)) goto cleanup;
                if (frame >= 0)
                    milliseconds[frame] =
                        (double)(SDL_GetPerformanceCounter() - start) *
                        1000.0 / (double)frequency;
            }
            qsort(milliseconds, 120, sizeof(milliseconds[0]),
                  compare_milliseconds);
            printf("CSB V2.2 Ghost attack bench: frames=120 p50=%.3fms p95=%.3fms renderer=%s\n",
                   milliseconds[60], milliseconds[114],
                   (const char *)glGetString(GL_RENDERER));
        }
        ghost->aspect[0] &= 0x7fu;
        ghost->aspect[0] |= 0x40u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            ghost_mirror_changed += memcmp(saved + i, first + i, 3u) != 0;
        ghost->aspect[0] |= 0x80u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        ghost->aspect[0] &= 0xbfu;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            ghost_attack_mirror_changed += memcmp(saved + i, first + i, 3u) != 0;
        ghost->aspect[0] &= 0x7fu;
        record[4] = 7u;
        if (ghost_changed < 100u || ghost_attack_changed < 100u ||
            ghost_mirror_changed < 100u || ghost_attack_mirror_changed < 100u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 Modern Ghost: front_delta=%zu attack_delta=%zu mirror_delta=%zu attack_mirror_delta=%zu restored=yes\n",
               ghost_changed, ghost_attack_changed, ghost_mirror_changed, ghost_attack_mirror_changed);
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *skeleton = NULL;
        uint16_t old_directions;
        int slot;
        if (!record || record[4] != 7u) goto cleanup;
        for (slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) skeleton = &runtime->active_group_state[slot];
        if (!skeleton || skeleton->aspect[0] & 0x80u ||
            !check_skeleton_projection(graphics, graphics_size, 0, 0) ||
            !check_skeleton_projection(graphics, graphics_size, 1, 0) ||
            !check_skeleton_projection(graphics, graphics_size, 2, 0) ||
            !check_skeleton_projection(graphics, graphics_size, 2, 1) ||
            !check_skeleton_projection(graphics, graphics_size, 3, 0)) goto cleanup;
        old_directions = skeleton->directions;
        skeleton->directions = (old_directions & ~3u) | ((runtime->party_dir + 2) & 3);
        record[4] = 12u; /* Source C12 art on the original C07 group pose. */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_SKELETON_CAPTURE"),
                           first)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            skeleton_changed += memcmp(first + i, second + i, 3u) != 0;
        if (bench_skeleton) {
            double milliseconds[120];
            uint64_t frequency = SDL_GetPerformanceFrequency();
            int frame;
            for (frame = -20; frame < 120; ++frame) {
                uint64_t start = SDL_GetPerformanceCounter();
                if (!csb_v22_gl_viewport_draw(
                        &viewport, profile, runtime, initial_palette,
                        view_projection, first, pixels, WIDTH * 4,
                        &viewport_quads)) goto cleanup;
                if (frame >= 0)
                    milliseconds[frame] =
                        (double)(SDL_GetPerformanceCounter() - start) *
                        1000.0 / (double)frequency;
            }
            qsort(milliseconds, 120, sizeof(milliseconds[0]),
                  compare_milliseconds);
            printf("CSB V2.2 Skeleton front bench: frames=120 p50=%.3fms p95=%.3fms renderer=%s\n",
                   milliseconds[60], milliseconds[114],
                   (const char *)glGetString(GL_RENDERER));
        }
        skeleton->directions = (old_directions & ~3u) | ((runtime->party_dir + 3) & 3);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        if (!write_capture(getenv("FIRESTAFF_CSB_V22_SKELETON_SIDE_CAPTURE"),
                           saved)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            skeleton_side_changed += memcmp(saved + i, first + i, 3u) != 0;
        skeleton->directions = (old_directions & ~3u) | ((runtime->party_dir + 1) & 3);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_SKELETON_PROFILE_CAPTURE"),
                           first) || memcmp(first, saved, pixels) == 0) goto cleanup;
        skeleton->directions = (old_directions & ~3u) | ((runtime->party_dir + 2) & 3);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        skeleton->directions = (old_directions & ~3u) | (runtime->party_dir & 3);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        if (!write_capture(getenv("FIRESTAFF_CSB_V22_SKELETON_BACK_CAPTURE"),
                           saved)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            skeleton_back_changed += memcmp(saved + i, first + i, 3u) != 0;
        skeleton->directions = (old_directions & ~3u) | ((runtime->party_dir + 2) & 3);
        skeleton->aspect[0] |= 0x80u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        if (!write_capture(getenv("FIRESTAFF_CSB_V22_SKELETON_ATTACK_CAPTURE"),
                           saved)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            skeleton_attack_changed += memcmp(saved + i, first + i, 3u) != 0;
        skeleton->aspect[0] &= 0x7fu;
        skeleton->directions = old_directions;
        record[4] = 7u;
        if (skeleton_changed < 100u || skeleton_side_changed < 100u ||
            skeleton_back_changed < 100u ||
            skeleton_attack_changed < 100u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 Bob Skeleton on original F31 scene: front_delta=%zu side_delta=%zu back_delta=%zu attack_delta=%zu restored=yes\n",
               skeleton_changed, skeleton_side_changed,
               skeleton_back_changed, skeleton_attack_changed);
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *golem = NULL;
        uint16_t old_directions;
        int slot;
        if (!record || record[4] != 7u) goto cleanup;
        for (slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) golem = &runtime->active_group_state[slot];
        if (!golem || golem->aspect[0] & 0x80u ||
            !check_golem_projection(graphics, graphics_size, 0, 0) ||
            !check_golem_projection(graphics, graphics_size, 1, 0) ||
            !check_golem_projection(graphics, graphics_size, 2, 0) ||
            !check_golem_projection(graphics, graphics_size, 2, 1) ||
            !check_golem_projection(graphics, graphics_size, 3, 0)) goto cleanup;
        old_directions = golem->directions;
        golem->directions = (old_directions & ~3u) | ((runtime->party_dir + 2) & 3);
        record[4] = 9u; /* Source creature #09 on original C07 group. */
        if (argc == 5 && strcmp(argv[4], "--check-indexed-golem-viewport") == 0) {
            CSB_V22_GLViewport test_viewport = {0};
            const char *settings[] = {"0", "1", "invalid"};
            uint8_t *outputs[] = {first, second, saved};
            int passed = 1;
            for (int setting = 0; setting < 3 && passed; ++setting) {
                SDL_setenv_unsafe("CSB_MODERN_INDEXED_GOLEM", settings[setting], 1);
                passed = csb_v22_gl_viewport_open(&test_viewport, WIDTH, HEIGHT,
                                                  profile, initial_palette);
                /* A live viewport retains its creation-time setting. */
                SDL_setenv_unsafe("CSB_MODERN_INDEXED_GOLEM", "0", 1);
                if (passed)
                    passed = csb_v22_gl_viewport_draw(&test_viewport, profile,
                        runtime, initial_palette, view_projection, outputs[setting],
                        pixels, WIDTH*4, &viewport_quads);
                csb_v22_gl_viewport_close(&test_viewport);
            }
            if (passed && memcmp(first, second, pixels) == 0 &&
                memcmp(first, saved, pixels) == 0) {
                puts("CSB Golem viewport: expanded/indexed/invalid setting frames exact");
                ok = 1;
            }
            goto cleanup;
        }
        if (getenv("FIRESTAFF_CSB_V22_GOLEM_BUNDLED_CAPTURE") ||
            getenv("FIRESTAFF_CSB_V22_GOLEM_4K_CAPTURE")) {
            CSB_V22_GLViewport bundle = {0};
            SDL_unsetenv_unsafe("FIRESTAFF_CSB_HDRI");
            SDL_unsetenv_unsafe("FIRESTAFF_CSB_PBR_DIR");
            golem->directions = (old_directions & ~3u) |
                ((runtime->party_dir + 2) & 3);
            int drawn = csb_v22_gl_viewport_open(&bundle, WIDTH, HEIGHT,
                                                  profile, initial_palette) &&
                csb_v22_gl_viewport_draw(&bundle, profile, runtime,
                    initial_palette, view_projection, saved, pixels,
                    WIDTH * 4, &viewport_quads);
            csb_v22_gl_viewport_close(&bundle);
            if (drawn && getenv("FIRESTAFF_CSB_V22_GOLEM_4K_CAPTURE"))
                drawn = capture_4k(getenv("FIRESTAFF_CSB_V22_GOLEM_4K_CAPTURE"),
                    profile, runtime, initial_palette);
            SDL_setenv_unsafe("FIRESTAFF_CSB_HDRI", "", 1);
            SDL_setenv_unsafe("FIRESTAFF_CSB_PBR_DIR", "", 1);
            golem->directions = (old_directions & ~3u) | ((runtime->party_dir + 2) & 3);
            if (!drawn || !write_capture(
                    getenv("FIRESTAFF_CSB_V22_GOLEM_BUNDLED_CAPTURE"), saved))
                goto cleanup;
        }
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_GOLEM_CAPTURE"), first))
            goto cleanup;
        /* The authored C09 skin must affect the live viewport, including
         * its borrowed extended packet, and restore the exact bind scene. */
        {
            uint32_t tick = runtime->tick_count;
            size_t moved = 0;
            memcpy(saved, first, pixels);
            runtime->tick_count = tick + 8u;
            int drawn = csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, first, pixels, WIDTH*4, &viewport_quads);
            runtime->tick_count = tick;
            if (!drawn) goto cleanup;
            for (i = 0; i < pixels; i += 4u)
                moved += memcmp(first + i, saved + i, 3u) != 0;
            if (moved < 20u || !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, first, pixels, WIDTH*4,
                    &viewport_quads) || memcmp(first, saved, pixels)) goto cleanup;
            printf("CSB original Stone Golem rig motion: changed=%zu restored=yes\n", moved);
        }
        if (getenv("FIRESTAFF_CSB_V22_GOLEM_FRONT_CAPTURE")) {
            golem->directions = (old_directions & ~3u) |
                ((runtime->party_dir + 2) & 3);
            if (!csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, initial_palette,
                    view_projection, saved, pixels, WIDTH * 4,
                    &viewport_quads) ||
                !write_capture(getenv("FIRESTAFF_CSB_V22_GOLEM_FRONT_CAPTURE"),
                               saved)) goto cleanup;
            golem->directions = (old_directions & ~3u) | ((runtime->party_dir + 2) & 3);
        }
        for (i = 0; i < pixels; i += 4u)
            golem_changed += memcmp(first + i, second + i, 3u) != 0;
        golem->directions = (old_directions & ~3u) | ((runtime->party_dir + 3) & 3);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        if (!write_capture(getenv("FIRESTAFF_CSB_V22_GOLEM_SIDE_CAPTURE"), saved))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            golem_side_changed += memcmp(saved + i, first + i, 3u) != 0;
        golem->directions = (old_directions & ~3u) | ((runtime->party_dir + 1) & 3);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads) || memcmp(first, saved, pixels) == 0 ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_GOLEM_PROFILE_CAPTURE"), saved))
            goto cleanup;
        golem->directions = (old_directions & ~3u) | (runtime->party_dir & 3);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            golem_back_changed += memcmp(saved + i, first + i, 3u) != 0;
        golem->directions = (old_directions & ~3u) | ((runtime->party_dir + 2) & 3);
        golem->aspect[0] |= 0x80u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            golem_attack_changed += memcmp(saved + i, first + i, 3u) != 0;
        if (!write_capture(getenv("FIRESTAFF_CSB_V22_GOLEM_ATTACK_CAPTURE"), saved))
            goto cleanup;
        golem->aspect[0] &= 0x7fu;
        golem->directions = old_directions;
        record[4] = 7u;
        if (golem_changed < 100u || golem_side_changed < 100u ||
            golem_back_changed < 100u || golem_attack_changed < 100u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 Tripo Stone Golem on original F31 scene: front_delta=%zu side_delta=%zu back_delta=%zu attack_delta=%zu restored=yes\n",
               golem_changed, golem_side_changed,
               golem_back_changed, golem_attack_changed);
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *armour = NULL;
        uint16_t old_directions;
        uint8_t old_aspect;
        size_t changes[4] = {0}, pose_changes[4] = {0};
        if (!record || record[4] != 7u) goto cleanup;
        for (int slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) armour = &runtime->active_group_state[slot];
        if (!armour || armour->cells == 0xffu) goto cleanup;
        const uint8_t old_cells = armour->cells, old_count = record[14];
        old_directions = armour->directions;
        old_aspect = armour->aspect[0];
        record[4] = 18u;
        for (int pose = 0; pose < 4; ++pose) {
            int direction = (runtime->party_dir + 2 + (pose == 3 ? 0 : pose)) & 3;
            armour->directions = (old_directions & ~3u) | direction;
            armour->aspect[0] = (old_aspect & 0x7fu) | (pose == 3 ? 0x80u : 0);
            if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, first, pixels,
                    WIDTH * 4, &viewport_quads)) goto cleanup;
            for (i = 0; i < pixels; i += 4u)
                changes[pose] += memcmp(first + i, second + i, 3u) != 0;
            if (pose == 0) memcpy(saved, first, pixels);
            else for (i = 0; i < pixels; i += 4u)
                pose_changes[pose] += memcmp(first + i, saved + i, 3u) != 0;
            if (pose == 2) {
                /* Visit the same G645 template as a single centred
                 * actor and then restore its paired placement. */
                if (!write_capture(getenv("FIRESTAFF_CSB_V22_ARMOUR_BACK_CAPTURE"), first))
                    goto cleanup;
                memcpy(saved, first, pixels);
                armour->cells = 0xffu;
                record[14] &= 0x9fu;
                if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                        initial_palette, view_projection, first, pixels,
                        WIDTH * 4, &viewport_quads) || !memcmp(first, saved, pixels) ||
                    !write_capture(getenv("FIRESTAFF_CSB_V22_ARMOUR_SINGLE_CAPTURE"), first))
                    goto cleanup;
                armour->cells = old_cells;
                record[14] = old_count;
                armour->aspect[0] |= 0xc0u;
                if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                        initial_palette, view_projection, first, pixels,
                        WIDTH * 4, &viewport_quads) || memcmp(first, saved, pixels))
                    goto cleanup;
            }
            if (pose == 3 && !write_capture(
                    getenv("FIRESTAFF_CSB_V22_ARMOUR_ATTACK_CAPTURE"), first))
                goto cleanup;
        }
        /* F0115:5465-5468 flips the side by direction and the front
         * and attack independently by aspect bit 6. Revisit each slot. */
        for (int pose = 0; pose < 3; ++pose) {
            uint8_t aspect = (old_aspect & 0x3fu) | (pose == 2 ? 0x80u : 0);
            for (int pass = 0; pass < 3; ++pass) {
                int flip = pass == 1;
                int delta = pose == 1 ? (flip ? 1 : 3) : 2;
                int direction = (runtime->party_dir - delta + 4) & 3;
                armour->directions = (old_directions & ~3u) | direction;
                armour->aspect[0] = aspect | (flip && pose != 1 ? 0x40u : 0);
                if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                        initial_palette, view_projection, pass ? saved : first,
                        pixels, WIDTH * 4, &viewport_quads)) goto cleanup;
                if (pass == 1) {
                    size_t changed = 0;
                    for (i = 0; i < pixels; i += 4u)
                        changed += memcmp(first + i, saved + i, 3u) != 0;
                    if (changed < 100) goto cleanup;
                }
                if (pass == 2 && memcmp(first, saved, pixels)) goto cleanup;
            }
        }
        armour->directions = old_directions;
        armour->aspect[0] = old_aspect;
        record[4] = 7u;
        if (changes[0] < 100 || changes[1] < 100 || changes[2] < 100 ||
            changes[3] < 100 || pose_changes[1] < 100 ||
            pose_changes[2] < 100 || pose_changes[3] < 100 ||
            !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) || memcmp(first, second, pixels) != 0)
            goto cleanup;
        printf("CSB V2.2 Bob Animated Armour on original F31 scene: front/side/back/attack=%zu/%zu/%zu/%zu restored=yes mirrors=yes paired/centred=yes\n",
               changes[0], changes[1], changes[2], changes[3]);
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *dragon = NULL;
        uint16_t old_directions;
        uint8_t old_aspect;
        size_t changes[7] = {0}, pose_changes[7] = {0};
        if (!record || record[4] != 7u) goto cleanup;
        for (int slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) dragon = &runtime->active_group_state[slot];
        if (!dragon || !check_dragon_projection(graphics, graphics_size)) goto cleanup;
        /* This substituted group uses the palette of MINI map 9.
         * DUNVIEW.C G0219:1651 (0xCB), F0093:2805-2815 and DRAWVIEW.C
         * F0695:682-697 replace base gold/tan with two reds. The live
         * viewport receives these registers from M11. */
        uint8_t dragon_palette[256][3] = {0};
        memcpy(dragon_palette, initial_palette, sizeof(initial_palette));
        csb_v1_fmtowns_f0093_viewport_palette(dragon_palette, 0, 10, 11);
        size_t red = 0, yellow = 0;
        /* G0243:731 and F0115:5242-5244 centre one full-square C24. */
        static const char *const captures[] = {
            "FIRESTAFF_CSB_V22_DRAGON_CAPTURE", "FIRESTAFF_CSB_V22_DRAGON_FLIP_CAPTURE",
            "FIRESTAFF_CSB_V22_DRAGON_PROFILE_CAPTURE", "FIRESTAFF_CSB_V22_DRAGON_SIDE_CAPTURE",
            "FIRESTAFF_CSB_V22_DRAGON_BACK_CAPTURE", "FIRESTAFF_CSB_V22_DRAGON_ATTACK_CAPTURE",
            "FIRESTAFF_CSB_V22_DRAGON_ATTACK_FLIP_CAPTURE"
        };
        static const int deltas[] = {2, 2, 3, 1, 0, 2, 2};
        const uint8_t old_cells = dragon->cells, old_count = record[14];
        old_directions = dragon->directions;
        old_aspect = dragon->aspect[0];
        record[4] = 24u;
        record[14] &= 0x9fu;
        dragon->cells = 0xffu;
        for (int pose = 0; pose < 7; ++pose) {
            dragon->directions = (old_directions & ~3u) |
                ((runtime->party_dir + 4 - deltas[pose]) & 3);
            dragon->aspect[0] = (old_aspect & 0x3fu) |
                (pose >= 5 ? 0x80u : 0u) | (pose == 1 || pose == 6 ? 0x40u : 0u);
            if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    dragon_palette, view_projection, first, pixels,
                    WIDTH * 4, &viewport_quads) ||
                !write_capture(getenv(captures[pose]), first)) goto cleanup;
            for (i = 0; i < pixels; i += 4u)
                changes[pose] += memcmp(first + i, second + i, 3u) != 0;
            if (pose == 0) {
                for (i = 0; i < pixels; i += 4u) {
                    const uint8_t *rgb = first + i;
                    red += rgb[0] > 80 && rgb[0] > 2*rgb[1] && rgb[0] > 2*rgb[2];
                    yellow += rgb[0] > 80 && 2*rgb[1] > rgb[0] && rgb[1] > 2*rgb[2];
                }
                printf("CSB G665 MINI map 9 palette red=%zu yellow=%zu\n", red, yellow);
                if (red < 20000 || yellow > 1000) goto cleanup;
            }
            /* Compare each reflection with its own unflipped capture. */
            if (pose)
                for (i = 0; i < pixels; i += 4u)
                    pose_changes[pose] += memcmp(first + i, saved + i, 3u) != 0;
            if (pose == 0 || pose == 2 || pose == 5) memcpy(saved, first, pixels);
        }
        memcpy(saved, first, pixels);
        /* Exercise the live C24 rig on the same F31 group and palette.
         * The changed image must be reversible without rebuilding the scene. */
        {
            uint32_t tick = runtime->tick_count;
            size_t moved = 0;
            runtime->tick_count = tick + 4u;
            int drawn = csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                dragon_palette, view_projection, first, pixels, WIDTH*4, &viewport_quads);
            runtime->tick_count = tick;
            if (!drawn) goto cleanup;
            for (i = 0; i < pixels; i += 4u)
                moved += memcmp(first + i, saved + i, 3u) != 0;
            if (moved < 20u || !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    dragon_palette, view_projection, first, pixels, WIDTH*4,
                    &viewport_quads) || memcmp(first, saved, pixels)) goto cleanup;
            printf("CSB original Red Dragon rig motion: changed=%zu restored=yes\n", moved);
        }
        /* Revisit both exact palettes in the same viewport. The restored
         * attack must match even when its material is reused from cache. */
        memcpy(saved, first, pixels);
        if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, first, pixels, WIDTH*4, &viewport_quads) ||
            memcmp(first,saved,pixels)==0) goto cleanup;
        uint64_t dragon_builds=csb_v22_gl_viewport_dragon_material_builds(&viewport);
        if (!dragon_builds || !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                dragon_palette, view_projection, first, pixels, WIDTH*4, &viewport_quads) ||
            memcmp(first,saved,pixels)!=0 ||
            csb_v22_gl_viewport_dragon_material_builds(&viewport)!=dragon_builds)
            goto cleanup;
        /* Optional native 4K inspection of the canonical G665-facing pose.
         * Keep the same original map, palette and source mirror selection. */
        if (getenv("FIRESTAFF_CSB_V22_DRAGON_4K_CAPTURE")) {
            dragon->directions = (old_directions & ~3u) |
                ((runtime->party_dir + 4 - 2) & 3);
            dragon->aspect[0] = (old_aspect & 0x3fu) | 0x40u;
            if (!capture_4k(getenv("FIRESTAFF_CSB_V22_DRAGON_4K_CAPTURE"),
                            profile, runtime, dragon_palette)) goto cleanup;
        }
        dragon->directions = old_directions;
        dragon->aspect[0] = old_aspect;
        dragon->cells = old_cells;
        record[14] = old_count;
        record[4] = 7u;
        for (int pose = 0; pose < 7; ++pose)
            if (changes[pose] < 100 || (pose && pose_changes[pose] < 100)) goto cleanup;
        if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) || memcmp(first, second, pixels) != 0)
            goto cleanup;
        printf("CSB V2.2 shared Red Dragon on original F31 scene: front/side/back/attack=%zu/%zu/%zu/%zu mirrors=yes restored=yes\n",
               changes[0], changes[3], changes[4], changes[5]);
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *scorpion = NULL;
        uint16_t old_directions;
        uint8_t old_aspect;
        size_t changes[4] = {0}, pose_changes[4] = {0};
        if (!record || record[4] != 7u) goto cleanup;
        for (int slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) scorpion = &runtime->active_group_state[slot];
        if (!scorpion || !check_slot_projection(graphics, graphics_size, 0)) goto cleanup;
        static const char *const captures[] = {
            "FIRESTAFF_CSB_V22_SCORPION_CAPTURE", "FIRESTAFF_CSB_V22_SCORPION_SIDE_CAPTURE",
            "FIRESTAFF_CSB_V22_SCORPION_REAR_CAPTURE", "FIRESTAFF_CSB_V22_SCORPION_ATTACK_CAPTURE"
        };
        /* G0243:673 specifies a single full-square actor. Restore the
         * two Rockpiles and their cells after checking the four poses. */
        const uint8_t old_cells = scorpion->cells, old_count = record[14];
        old_directions = scorpion->directions;
        old_aspect = scorpion->aspect[0];
        record[4] = 0u;
        scorpion->cells = 0xffu;
        record[14] &= 0x9fu;
        for (int pose = 0; pose < 4; ++pose) {
            int delta = pose == 1 ? 3 : pose == 2 ? 0 : 2;
            scorpion->directions = (old_directions & ~3u) | ((runtime->party_dir + 4 - delta) & 3);
            scorpion->aspect[0] = (old_aspect & 0x3fu) | (pose == 3 ? 0x80u : 0);
            if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, first, pixels,
                    WIDTH * 4, &viewport_quads) ||
                !write_capture(getenv(captures[pose]), first)) goto cleanup;
            for (i = 0; i < pixels; i += 4u)
                changes[pose] += memcmp(first + i, second + i, 3u) != 0;
            if (pose == 0) memcpy(saved, first, pixels);
            else for (i = 0; i < pixels; i += 4u)
                pose_changes[pose] += memcmp(first + i, saved + i, 3u) != 0;
        }
        scorpion->directions = old_directions;
        scorpion->aspect[0] = old_aspect;
        scorpion->cells = old_cells;
        record[14] = old_count;
        record[4] = 7u;
        if (changes[0] < 100 || changes[1] < 100 || changes[2] < 100 ||
            changes[3] < 100 || pose_changes[1] < 100 ||
            pose_changes[2] < 100 || pose_changes[3] < 100 ||
            !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) || memcmp(first, second, pixels) != 0)
            goto cleanup;
        printf("CSB V2.2 shared Giant Scorpion on original F31 scene: front/side/back/attack=%zu/%zu/%zu/%zu restored=yes\n",
               changes[0], changes[1], changes[2], changes[3]);
    }
    {
        static const uint8_t types[] = {0, 1, 2, 3, 4, 6, 7, 8, 11, 13, 14, 15, 16, 17, 20, 21, 22, 23, 26};
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *group = NULL;
        if (!record || record[4] != 7u) goto cleanup;
        for (int slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) group = &runtime->active_group_state[slot];
        if (!group) goto cleanup;
        uint16_t old_directions = group->directions;
        uint8_t old_aspect = group->aspect[0];
        for (size_t type = 0; type < sizeof(types); ++type) {
            size_t changes[4] = {0};
            record[4] = types[type];
            for (int pose = 0; pose < 4; ++pose) {
                int direction = (runtime->party_dir + 2 + (pose == 3 ? 0 : pose)) & 3;
                group->directions = (old_directions & ~3u) | direction;
                group->aspect[0] = (old_aspect & 0x7fu) | (pose == 3 ? 0x80u : 0);
                if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                        initial_palette, view_projection, first, pixels,
                        WIDTH * 4, &viewport_quads)) goto cleanup;
                if (pose == 0) memcpy(saved, first, pixels);
                for (i = 0; i < pixels; i += 4u)
                    changes[pose] += memcmp(first + i,
                        pose == 0 ? second + i : saved + i, 3u) != 0;
            }
            /* DUNGEON.C G0243:675,682,685,691,699,719,733 and DUNVIEW.C F0115:5321-5331.
             * C01, C03, C06, C08, C11, C20 and C26 have no side or rear graphics.
             * Direction alone must leave every rendered pixel unchanged. */
            int direction_failed = types[type] == 1 || types[type] == 3 ||
                                   types[type] == 6 || types[type] == 8 ||
                                   types[type] == 11 || types[type] == 20 || types[type] == 26
                ? (changes[1] != 0 || changes[2] != 0)
                : (changes[1] < 100u || changes[2] < 100);
            if (changes[0] < 100 || direction_failed ||
                ((types[type] == 2 || types[type] == 26)
                    ? changes[3] != 0 : changes[3] < 100)) {
                fprintf(stderr, "Shared creature %u pose deltas: %zu/%zu/%zu/%zu\n",
                        types[type], changes[0], changes[1], changes[2], changes[3]);
                goto cleanup;
            }
            /* F0115 reflects the side for delta 1. The front and
             * attack bits have different rules for these groups. */
            if (types[type] == 0 || types[type] == 2 || types[type] == 4 || types[type] == 6 ||
                types[type] == 13 || types[type] == 16 ||
                types[type] == 17 || types[type] == 22 || types[type] == 23) {
                size_t flipped[3] = {0};
                for (int pose = 0; pose < 3; ++pose) {
                    for (int flip = 0; flip < 2; ++flip) {
                        int facing = pose == 1 ? (flip ? 3 : 1) : 2;
                        group->directions = (old_directions & ~3u) |
                            ((runtime->party_dir + facing) & 3);
                        group->aspect[0] = (old_aspect & 0x3fu) |
                            (pose == 2 ? 0x80u : 0) | (pose != 1 && flip ? 0x40u : 0);
                        if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                initial_palette, view_projection, flip ? saved : first,
                                pixels, WIDTH * 4, &viewport_quads)) goto cleanup;
                    }
                    for (i = 0; i < pixels; i += 4u)
                        flipped[pose] += memcmp(saved + i, first + i, 3u) != 0;
                    /* G0243:680,683,685,710,730 ignore 0x40 on the front.
                     * C02 has no attack aspect.
                     * C06 has no separate side image to reflect. */
                    int unchanged = types[type] == 2 ? pose != 1 :
                        types[type] == 6 ? pose != 2 :
                        (types[type] == 4 || types[type] == 16 || types[type] == 23) && pose == 0;
                    if (unchanged ? flipped[pose] != 0 : flipped[pose] < 100)
                        goto cleanup;
                }
                printf("CSB %s front/side/attack flips=%zu/%zu/%zu\n",
                       types[type] == 0 ? "Giant Scorpion" : types[type] == 2 ? "Giggler" :
                       types[type] == 4 ? "Hellhound" : types[type] == 6 ? "Screamer" :
                       types[type] == 13 ? "Couatl" :
                       types[type] == 16 ? "Ant Man" : types[type] == 22 ? "Viper Demon" :
                       types[type] == 23 ? "Lord Chaos" : "Muncher",
                       flipped[0], flipped[1], flipped[2]);
            }
            printf("CSB shared creature %u front/side/back/attack=%zu/%zu/%zu/%zu\n",
                   types[type], changes[0], changes[1], changes[2], changes[3]);
        }
        group->directions = old_directions;
        group->aspect[0] = old_aspect;
        record[4] = 7u;
        if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) || memcmp(first, second, pixels) != 0) {
            fprintf(stderr, "Shared creature source restoration failed\n");
            goto cleanup;
        }
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *flame = NULL;
        int slot;
        if (!record || record[4] != 7u) goto cleanup;
        for (slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) flame = &runtime->active_group_state[slot];
        if (!flame || flame->aspect[0] & 0xc0u) {
            fprintf(stderr, "Black Flame source group unavailable\n");
            goto cleanup;
        }
        if (!check_slot_projection(graphics, graphics_size, 11)) goto cleanup;
        /* G0243:699 specifies one full-square Black Flame. */
        const uint8_t old_cells = flame->cells, old_count = record[14];
        const uint8_t old_aspect = flame->aspect[0];
        flame->cells = 0xffu;
        record[14] &= 0x9fu;
        record[4] = 11u; /* Source creature #11 on original C07 pose. */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_FLAME_CAPTURE"), first))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            flame_changed += memcmp(first + i, second + i, 3u) != 0;
        flame->aspect[0] |= 0x80u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_FLAME_ATTACK_CAPTURE"), saved))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            flame_attack_changed += memcmp(saved + i, first + i, 3u) != 0;
        flame->aspect[0] = old_aspect | 0x40u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            flame_mirror_changed += memcmp(saved + i, first + i, 3u) != 0;
        /* G618 has no facing variants. Compare each mirror separately
         * at a fixed tick, including the motion applied after binding. */
        const uint16_t old_directions = flame->directions;
        for (int flip = 0; flip < 2; ++flip) {
            flame->aspect[0] = old_aspect | 0x80u | (flip << 6);
            for (int dir = 0; dir < 4; ++dir) {
                flame->directions = (old_directions & ~3u) | dir;
                if (!csb_v22_gl_viewport_draw(
                        &viewport, profile, runtime, initial_palette,
                        view_projection, dir ? saved : first, pixels, WIDTH * 4,
                        &viewport_quads)) goto cleanup;
                if (dir && memcmp(first, saved, pixels)) {
                    fprintf(stderr, "Black Flame attack changed with direction %d (flip %d)\n",
                            dir, flip);
                    goto cleanup;
                }
            }
        }
        flame->directions = old_directions;
        flame->aspect[0] = old_aspect;
        flame->cells = old_cells;
        record[14] = old_count;
        record[4] = 7u;
        if (flame_changed < 100u || flame_attack_changed < 100u ||
            flame_mirror_changed < 100u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) {
            fprintf(stderr, "Black Flame deltas: %zu/%zu/%zu\n",
                    flame_changed, flame_attack_changed, flame_mirror_changed);
            goto cleanup;
        }
        printf("CSB V2.2 Modern Black Flame: front_delta=%zu attack_delta=%zu mirror_delta=%zu restored=yes\n",
               flame_changed, flame_attack_changed, flame_mirror_changed);
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *couatl = NULL;
        uint16_t old_directions;
        int slot;
        if (!record || record[4] != 7u) goto cleanup;
        for (slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) couatl = &runtime->active_group_state[slot];
        if (!couatl || couatl->aspect[0] & 0x80u ||
            !check_slot_projection(profile->fmtowns_graphics_bytes,
                                   profile->fmtowns_graphics_size, 13)) goto cleanup;
        old_directions = couatl->directions;
        couatl->directions = (old_directions & ~3u) | ((runtime->party_dir + 2) & 3);
        record[4] = 13u; /* Source creature #13 on original C07 pose. */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_COUATL_CAPTURE"), first))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            couatl_changed += memcmp(first + i, second + i, 3u) != 0;
        if (bench_couatl) {
            double milliseconds[120];
            uint64_t frequency = SDL_GetPerformanceFrequency();
            int frame;
            for (frame = -20; frame < 120; ++frame) {
                uint64_t start = SDL_GetPerformanceCounter();
                if (!csb_v22_gl_viewport_draw(
                        &viewport, profile, runtime, initial_palette,
                        view_projection, first, pixels, WIDTH * 4,
                        &viewport_quads)) goto cleanup;
                if (frame >= 0)
                    milliseconds[frame] =
                        (double)(SDL_GetPerformanceCounter() - start) *
                        1000.0 / (double)frequency;
            }
            qsort(milliseconds, 120, sizeof(milliseconds[0]),
                  compare_milliseconds);
            printf("CSB V2.2 Couatl front bench: frames=120 p50=%.3fms p95=%.3fms renderer=%s\n",
                   milliseconds[60], milliseconds[114],
                   (const char *)glGetString(GL_RENDERER));
        }
        couatl->directions = (old_directions & ~3u) | ((runtime->party_dir + 1) & 3);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_COUATL_SIDE_CAPTURE"), saved))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            couatl_side_changed += memcmp(saved + i, first + i, 3u) != 0;
        couatl->directions = (old_directions & ~3u) | (runtime->party_dir & 3);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_COUATL_REAR_CAPTURE"), saved))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            couatl_back_changed += memcmp(saved + i, first + i, 3u) != 0;
        couatl->directions = (old_directions & ~3u) | ((runtime->party_dir + 2) & 3);
        couatl->aspect[0] |= 0x80u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_COUATL_ATTACK_CAPTURE"), saved))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            couatl_attack_changed += memcmp(saved + i, first + i, 3u) != 0;
        couatl->aspect[0] &= 0x7fu;
        couatl->directions = old_directions;
        record[4] = 7u;
        if (couatl_changed < 100u || couatl_side_changed < 100u ||
            couatl_back_changed < 100u || couatl_attack_changed < 100u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 original Couatl: front_delta=%zu side_delta=%zu back_delta=%zu attack_delta=%zu restored=yes\n",
               couatl_changed, couatl_side_changed,
               couatl_back_changed, couatl_attack_changed);
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *vexirk = NULL;
        uint16_t old_directions;
        int slot;
        if (!record || record[4] != 7u) goto cleanup;
        for (slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) vexirk = &runtime->active_group_state[slot];
        if (!vexirk || vexirk->aspect[0] & 0x80u ||
            !check_vexirk_rest(graphics, graphics_size) ||
            !check_slot_projection(profile->fmtowns_graphics_bytes,
                                   profile->fmtowns_graphics_size, 14)) goto cleanup;
        old_directions = vexirk->directions;
        vexirk->directions = (old_directions & ~3u) | ((runtime->party_dir + 2) & 3);
        record[4] = 14u; /* Source creature #14 on original C07 pose. */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_VEXIRK_CAPTURE"), first))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            vexirk_changed += memcmp(first + i, second + i, 3u) != 0;
        vexirk->directions = (old_directions & ~3u) | ((runtime->party_dir + 3) & 3);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            vexirk_side_changed += memcmp(saved + i, first + i, 3u) != 0;
        vexirk->directions = (old_directions & ~3u) | (runtime->party_dir & 3);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            vexirk_back_changed += memcmp(saved + i, first + i, 3u) != 0;
        vexirk->directions = (old_directions & ~3u) | ((runtime->party_dir + 2) & 3);
        vexirk->aspect[0] |= 0x80u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_VEXIRK_ATTACK_CAPTURE"), saved))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            vexirk_attack_changed += memcmp(saved + i, first + i, 3u) != 0;
        /* ReDMCSB DUNVIEW.C F0115:5466 reflects the attacking image. */
        vexirk->aspect[0] ^= 0x40u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        size_t flipped = 0;
        for (i = 0; i < pixels; i += 4u)
            flipped += memcmp(saved + i, first + i, 3u) != 0;
        if (flipped < 100u) goto cleanup;
        printf("CSB Vexirk G630 cast flip=%zu\n", flipped);
        vexirk->aspect[0] ^= 0xc0u;
        vexirk->directions = old_directions;
        record[4] = 7u;
        if (vexirk_changed < 100u || vexirk_side_changed < 100u ||
            vexirk_back_changed < 100u || vexirk_attack_changed < 100u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 original Vexirk: front_delta=%zu side_delta=%zu back_delta=%zu attack_delta=%zu restored=yes\n",
               vexirk_changed, vexirk_side_changed,
               vexirk_back_changed, vexirk_attack_changed);
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *worm = NULL;
        uint16_t old_directions;
        int slot;
        if (!record || record[4] != 7u) goto cleanup;
        for (slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) worm = &runtime->active_group_state[slot];
        if (!worm || worm->aspect[0] & 0x80u ||
            !check_worm_profile(graphics, graphics_size) ||
            !check_worm_coil(graphics, graphics_size, 631) ||
            !check_worm_coil(graphics, graphics_size, 633) ||
            !check_worm_coil(graphics, graphics_size, 634)) goto cleanup;
        /* DUNVIEW.C:1747. On MINI map 4 Scorpion and Flying Eye own
         * registers 9 and 10, overriding the old Magenta Worm sets. */
        uint8_t worm_palette[256][3] = {0};
        memcpy(worm_palette, initial_palette, sizeof(initial_palette));
        csb_v1_fmtowns_f0093_viewport_palette(worm_palette, 0, 0, 2);
        old_directions = worm->directions;
        worm->directions = (old_directions & ~3u) | ((runtime->party_dir + 2) & 3);
        record[4] = 15u; /* Source creature #15 on original C07 pose. */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, worm_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_WORM_CAPTURE"), first))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            worm_changed += memcmp(first + i, second + i, 3u) != 0;
        worm->directions = (old_directions & ~3u) | ((runtime->party_dir + 3) & 3);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, worm_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_WORM_SIDE_CAPTURE"), saved))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            worm_side_changed += memcmp(saved + i, first + i, 3u) != 0;
        worm->directions = (old_directions & ~3u) | (runtime->party_dir & 3);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, worm_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            worm_back_changed += memcmp(saved + i, first + i, 3u) != 0;
        worm->directions = (old_directions & ~3u) | ((runtime->party_dir + 2) & 3);
        worm->aspect[0] |= 0x80u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, worm_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            worm_attack_changed += memcmp(saved + i, first + i, 3u) != 0;
        /* F0115:5466 mirrors G634 when bit 0x40 is set. */
        worm->aspect[0] ^= 0x40u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, worm_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        size_t flipped = 0;
        for (i = 0; i < pixels; i += 4u)
            flipped += memcmp(saved + i, first + i, 3u) != 0;
        if (flipped < 100u) goto cleanup;
        printf("CSB Worm G634 strike flip=%zu\n", flipped);
        worm->aspect[0] ^= 0xc0u;
        worm->directions = old_directions;
        record[4] = 7u;
        if (worm_changed < 100u || worm_side_changed < 100u ||
            worm_back_changed < 100u || worm_attack_changed < 100u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 original Magenta Worm: front_delta=%zu side_delta=%zu back_delta=%zu attack_delta=%zu restored=yes\n",
               worm_changed, worm_side_changed,
               worm_back_changed, worm_attack_changed);
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *trolin = NULL;
        uint16_t old_directions;
        int slot;
        if (!record || record[4] != 7u) goto cleanup;
        for (slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) trolin = &runtime->active_group_state[slot];
        if (!trolin || trolin->aspect[0] & 0xc0u ||
            !check_slot_projection(graphics, graphics_size, 16)) goto cleanup;
        old_directions = trolin->directions;
        trolin->directions = (old_directions & ~3u) | ((runtime->party_dir + 2) & 3);
        record[4] = 16u; /* Source creature #16 on original C07 pose. */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_TROLIN_CAPTURE"), first))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            trolin_changed += memcmp(first + i, second + i, 3u) != 0;
        trolin->directions = (old_directions & ~3u) | ((runtime->party_dir + 3) & 3);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        if (!write_capture(getenv("FIRESTAFF_CSB_V22_TROLIN_SIDE_CAPTURE"), saved))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            trolin_side_changed += memcmp(saved + i, first + i, 3u) != 0;
        trolin->directions = (old_directions & ~3u) | (runtime->party_dir & 3);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        if (!write_capture(getenv("FIRESTAFF_CSB_V22_TROLIN_REAR_CAPTURE"), saved))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            trolin_back_changed += memcmp(saved + i, first + i, 3u) != 0;
        trolin->directions = (old_directions & ~3u) | ((runtime->party_dir + 2) & 3);
        trolin->aspect[0] |= 0x80u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        if (!write_capture(getenv("FIRESTAFF_CSB_V22_TROLIN_ATTACK_CAPTURE"), saved))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            trolin_attack_changed += memcmp(saved + i, first + i, 3u) != 0;
        trolin->aspect[0] &= 0x3fu;
        trolin->directions = old_directions;
        record[4] = 7u;
        if (trolin_changed < 100u || trolin_side_changed < 100u ||
            trolin_back_changed < 100u || trolin_attack_changed < 100u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 original Trolin: front_delta=%zu side_delta=%zu back_delta=%zu attack_delta=%zu restored=yes\n",
               trolin_changed, trolin_side_changed,
               trolin_back_changed, trolin_attack_changed);
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *wasp = NULL;
        uint16_t old_directions;
        int slot;
        if (!record || record[4] != 7u) goto cleanup;
        for (slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) wasp = &runtime->active_group_state[slot];
        if (!wasp || wasp->aspect[0] & 0xc0u ||
            !check_slot_projection(graphics, graphics_size, 17)) goto cleanup;
        old_directions = wasp->directions;
        wasp->directions = (old_directions & ~3u) | ((runtime->party_dir + 2) & 3);
        record[4] = 17u; /* Source creature #17 on original C07 pose. */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_WASP_CAPTURE"), first))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            wasp_changed += memcmp(first + i, second + i, 3u) != 0;
        wasp->directions = (old_directions & ~3u) | ((runtime->party_dir + 3) & 3);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        if (!write_capture(getenv("FIRESTAFF_CSB_V22_WASP_SIDE_CAPTURE"), saved))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            wasp_side_changed += memcmp(saved + i, first + i, 3u) != 0;
        wasp->directions = (old_directions & ~3u) | (runtime->party_dir & 3);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        if (!write_capture(getenv("FIRESTAFF_CSB_V22_WASP_REAR_CAPTURE"), saved))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            wasp_back_changed += memcmp(saved + i, first + i, 3u) != 0;
        wasp->directions = (old_directions & ~3u) | ((runtime->party_dir + 2) & 3);
        wasp->aspect[0] |= 0x80u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        if (!write_capture(getenv("FIRESTAFF_CSB_V22_WASP_ATTACK_CAPTURE"), saved))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            wasp_attack_changed += memcmp(saved + i, first + i, 3u) != 0;
        wasp->aspect[0] &= 0x3fu;
        wasp->directions = old_directions;
        record[4] = 7u;
        if (wasp_changed < 100u || wasp_side_changed < 100u ||
            wasp_back_changed < 100u || wasp_attack_changed < 100u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 original Giant Wasp: front_delta=%zu side_delta=%zu back_delta=%zu attack_delta=%zu restored=yes\n",
               wasp_changed, wasp_side_changed,
               wasp_back_changed, wasp_attack_changed);
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *armour = NULL;
        uint16_t old_directions;
        int slot;
        if (!record || record[4] != 7u) goto cleanup;
        for (slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) armour = &runtime->active_group_state[slot];
        if (!armour || armour->aspect[0] & 0x80u) goto cleanup;
        old_directions = armour->directions;
        armour->directions = (old_directions & ~3u) | ((runtime->party_dir + 2) & 3);
        record[4] = 18u; /* Source creature #18 on original C07 pose. */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_ARMOUR_CAPTURE"), first))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            armour_changed += memcmp(first + i, second + i, 3u) != 0;
        armour->directions = (old_directions & ~3u) | ((runtime->party_dir + 3) & 3);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            armour_side_changed += memcmp(saved + i, first + i, 3u) != 0;
        armour->directions = (old_directions & ~3u) | (runtime->party_dir & 3);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            armour_back_changed += memcmp(saved + i, first + i, 3u) != 0;
        armour->directions = (old_directions & ~3u) | ((runtime->party_dir + 2) & 3);
        armour->aspect[0] |= 0x80u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            armour_attack_changed += memcmp(saved + i, first + i, 3u) != 0;
        armour->aspect[0] &= 0x7fu;
        armour->directions = old_directions;
        record[4] = 7u;
        if (armour_changed < 100u || armour_side_changed < 100u ||
            armour_back_changed < 100u || armour_attack_changed < 100u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 original Animated Armour: front_delta=%zu side_delta=%zu back_delta=%zu attack_delta=%zu restored=yes\n",
               armour_changed, armour_side_changed,
               armour_back_changed, armour_attack_changed);
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *water = NULL;
        int slot;
        if (!record || record[4] != 7u) goto cleanup;
        for (slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) water = &runtime->active_group_state[slot];
        if (!water || water->aspect[0] & 0xc0u ||
            !check_slot_projection(graphics, graphics_size, 20)) goto cleanup;
        /* G0243:719 specifies one full-square C20. Keep both
         * G651 and G652 centered, including their reflections. */
        const uint8_t old_cells = water->cells, old_count = record[14];
        const uint8_t old_aspect = water->aspect[0];
        record[14] &= 0x9fu;
        water->cells = 0xffu;
        record[4] = 20u; /* Source creature #20 on original C07 pose. */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_WATER_CAPTURE"), first))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            water_changed += memcmp(first + i, second + i, 3u) != 0;
        water->aspect[0] |= 0x80u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_WATER_ATTACK_CAPTURE"), saved))
            goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            water_attack_changed += memcmp(saved + i, first + i, 3u) != 0;
        water->aspect[0] = old_aspect | 0x40u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            water_mirror_changed += memcmp(saved + i, first + i, 3u) != 0;
        water->aspect[0] = old_aspect;
        water->cells = old_cells;
        record[14] = old_count;
        record[4] = 7u;
        if (water_changed < 100u || water_attack_changed < 100u ||
            water_mirror_changed < 100u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 Modern Water Elemental: front_delta=%zu attack_delta=%zu mirror_delta=%zu restored=yes\n",
               water_changed, water_attack_changed, water_mirror_changed);
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *oitu = NULL;
        static const char *captures[] = {
            "FIRESTAFF_CSB_V22_OITU_CAPTURE", "FIRESTAFF_CSB_V22_OITU_SIDE_CAPTURE",
            "FIRESTAFF_CSB_V22_OITU_BACK_CAPTURE", "FIRESTAFF_CSB_V22_OITU_ATTACK_CAPTURE",
            "FIRESTAFF_CSB_V22_OITU_PROFILE_CAPTURE"
        };
        static const int deltas[] = {2, 1, 0, 2, 3};
        size_t changed[5] = {0};
        unsigned old_directions;
        int slot, pose;
        if (!record || record[4] != 7u) goto cleanup;
        for (slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) oitu = &runtime->active_group_state[slot];
        if (!oitu || oitu->aspect[0] & 0xc0u) goto cleanup;
        for (pose = 0; pose < 4; ++pose)
            if (!check_oitu_pose(graphics, graphics_size, pose)) goto cleanup;
        /* MINI map 7 allows 21,17,18,7,2,6 in that order. C21 owns
         * both F0093 replacements (G0219:1648, 0xA9). */
        uint8_t oitu_palette[256][3] = {0};
        memcpy(oitu_palette, initial_palette, sizeof(initial_palette));
        csb_v1_fmtowns_f0093_viewport_palette(oitu_palette, 0, 8, 9);
        /* DUNGEON.C G0243:721, DEFS.H:1597,1614 assign one full
         * square to C21. Replace the paired Rockpiles for this probe. */
        const uint8_t old_cells = oitu->cells, old_count = record[14];
        const uint8_t old_aspect = oitu->aspect[0];
        old_directions = oitu->directions;
        oitu->cells = 0xffu;
        record[14] &= 0x9fu;
        record[4] = 21u; /* ReDMCSB DUNVIEW.C G0219:1648 Oitu. */
        for (pose = 0; pose < 5; ++pose) {
            oitu->directions = (old_directions & ~3u) |
                               (unsigned)((runtime->party_dir + 4 - deltas[pose]) & 3);
            oitu->aspect[0] = pose == 3 ? 0x80u : 0u;
            if (!csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, oitu_palette,
                    view_projection, first, pixels, WIDTH * 4,
                    &viewport_quads)) goto cleanup;
            if (!write_capture(getenv(captures[pose]), first)) goto cleanup;
            if (pose == 1) memcpy(saved, first, pixels);
            if (pose == 4 && !memcmp(saved, first, pixels)) goto cleanup;
            for (i = 0; i < pixels; i += 4u)
                changed[pose] += memcmp(first + i, second + i, 3u) != 0;
        }
        oitu->aspect[0] = old_aspect;
        oitu->directions = old_directions;
        oitu->cells = old_cells;
        record[14] = old_count;
        record[4] = 7u;
        if (changed[0] < 100u || changed[1] < 100u ||
            changed[2] < 100u || changed[3] < 100u || changed[4] < 100u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 original Oitu: front=%zu left=%zu right=%zu back=%zu attack=%zu restored=yes\n",
               changed[0], changed[1], changed[4], changed[2], changed[3]);
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *demon = NULL;
        size_t changed[4] = {0};
        unsigned old_directions;
        int slot, pose;
        if (!record || record[4] != 7u) goto cleanup;
        for (slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) demon = &runtime->active_group_state[slot];
        static const char *const captures[] = {
            "FIRESTAFF_CSB_V22_DEMON_CAPTURE", "FIRESTAFF_CSB_V22_DEMON_SIDE_CAPTURE",
            "FIRESTAFF_CSB_V22_DEMON_REAR_CAPTURE", "FIRESTAFF_CSB_V22_DEMON_ATTACK_CAPTURE"
        };
        if (!demon || demon->aspect[0] & 0xc0u ||
            !check_slot_projection(graphics, graphics_size, 22)) goto cleanup;
        /* MINI map 0 lists 19, 15, 23, 26, 22, 11. C22 owns registers
         * 9 and 10 (DUNVIEW.C G0219:1649, F0093:2805-2815, DRAWVIEW.C
         * F0695:682-697). Compare the Rockpile under the same palette. */
        uint8_t demon_palette[256][3] = {0};
        memcpy(demon_palette, initial_palette, sizeof(initial_palette));
        csb_v1_fmtowns_f0093_viewport_palette(demon_palette, 0, 10, 11);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, demon_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        uint8_t old_aspect = demon->aspect[0];
        old_directions = demon->directions;
        record[4] = 22u; /* ReDMCSB DUNVIEW.C G0219:1649 Demon. */
        for (pose = 0; pose < 4; ++pose) {
            int delta = pose == 1 ? 3 : pose == 2 ? 0 : 2;
            demon->directions = (old_directions & ~3u) |
                                ((runtime->party_dir + 4 - delta) & 3);
            demon->aspect[0] = old_aspect | (pose == 3 ? 0x80u : 0u);
            if (!csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, demon_palette,
                    view_projection, first, pixels, WIDTH * 4,
                    &viewport_quads)) goto cleanup;
            if (!write_capture(getenv(captures[pose]), first)) goto cleanup;
            for (i = 0; i < pixels; i += 4u)
                changed[pose] += memcmp(first + i, saved + i, 3u) != 0;
            if (pose == 3) {
                /* In the 640x400 substitution, member zero attacks on
                 * the right. Sample G660's belly below the breastplate,
                 * away from the pendant and the other demon's G658. */
                int red = 0, yellow = 0;
                for (int y = 180; y < 232; ++y) for (int x = 380; x < 420; ++x) {
                    const uint8_t *rgb = first + 4*(y*WIDTH + x);
                    red += rgb[0] > 75 && rgb[0] > 2*rgb[1] && rgb[0] > 2*rgb[2];
                    yellow += rgb[0] > 75 && 2*rgb[1] > rgb[0] && rgb[1] > 2*rgb[2];
                }
                printf("CSB G660 MINI map 0 belly red=%d yellow=%d\n", red, yellow);
                if (red < 1000 || yellow > 100) goto cleanup;
            }
        }
        demon->aspect[0] = old_aspect;
        demon->directions = old_directions;
        record[4] = 7u;
        if (changed[0] < 100u || changed[1] < 100u ||
            changed[2] < 100u || changed[3] < 100u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 Modern Viper Demon: front=%zu side=%zu back=%zu attack=%zu restored=yes\n",
               changed[0], changed[1], changed[2], changed[3]);
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *chaos = NULL;
        size_t changed[4] = {0};
        unsigned old_directions;
        int slot, pose;
        if (!record || record[4] != 7u) goto cleanup;
        for (slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) chaos = &runtime->active_group_state[slot];
        if (!chaos || chaos->aspect[0] & 0xc0u ||
            !check_slot_projection(graphics, graphics_size, 23)) goto cleanup;
        static const char *const captures[] = {
            "FIRESTAFF_CSB_V22_CHAOS_CAPTURE", "FIRESTAFF_CSB_V22_CHAOS_SIDE_CAPTURE",
            "FIRESTAFF_CSB_V22_CHAOS_REAR_CAPTURE", "FIRESTAFF_CSB_V22_CHAOS_ATTACK_CAPTURE"
        };
        /* Lord Chaos shares the Demon's map 0 replacement inks above. */
        uint8_t chaos_palette[256][3] = {0};
        memcpy(chaos_palette, initial_palette, sizeof(initial_palette));
        csb_v1_fmtowns_f0093_viewport_palette(chaos_palette, 0, 10, 11);
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, chaos_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        /* G0243:730 gives Lord Chaos a full square. Replace both
         * Rockpiles with a single centred actor for this capture. */
        uint8_t old_aspect = chaos->aspect[0], old_cells = chaos->cells, old_count = record[14];
        old_directions = chaos->directions;
        record[4] = 23u;
        record[14] &= 0x9fu;
        chaos->cells = 0xffu;
        for (pose = 0; pose < 4; ++pose) {
            int delta = pose == 1 ? 3 : pose == 2 ? 0 : 2;
            chaos->directions = (old_directions & ~3u) | ((runtime->party_dir + 4 - delta) & 3);
            chaos->aspect[0] = old_aspect | (pose == 3 ? 0x80u : 0u);
            if (!csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, chaos_palette,
                    view_projection, first, pixels, WIDTH * 4,
                    &viewport_quads) || !write_capture(getenv(captures[pose]), first))
                goto cleanup;
            for (i = 0; i < pixels; i += 4u)
                changed[pose] += memcmp(first + i, saved + i, 3u) != 0;
        }
        chaos->aspect[0] = old_aspect;
        chaos->directions = old_directions;
        chaos->cells = old_cells;
        record[14] = old_count;
        record[4] = 7u;
        if (changed[0] < 100u || changed[1] < 100u ||
            changed[2] < 100u || changed[3] < 100u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 original Lord Chaos: front=%zu side=%zu back=%zu attack=%zu restored=yes\n",
               changed[0], changed[1], changed[2], changed[3]);
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *grey = NULL;
        size_t changed = 0;
        if (!record || record[4] != 7u ||
            !check_slot_projection(graphics, graphics_size, 26)) goto cleanup;
        for (int slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) grey = &runtime->active_group_state[slot];
        if (!grey) goto cleanup;
        /* G0243:733 specifies one full-square actor. G0219:1653
         * and F0115 select G670 with no mirror or attack variant. */
        const uint8_t old_cells = grey->cells, old_count = record[14];
        const uint8_t old_aspect = grey->aspect[0];
        const uint16_t old_directions = grey->directions;
        record[4] = 26u;
        record[14] &= 0x9fu;
        grey->cells = 0xffu;
        for (int direction = 0; direction < 4; ++direction) {
            grey->directions = (old_directions & ~3u) | direction;
            grey->aspect[0] = (old_aspect & 0x3fu) | (direction << 6);
            if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime, initial_palette,
                    view_projection, first, pixels, WIDTH * 4, &viewport_quads)) goto cleanup;
            if (!direction) {
                memcpy(saved, first, pixels);
                if (!write_capture(getenv("FIRESTAFF_CSB_V22_GREY_CAPTURE"), first))
                    goto cleanup;
            } else if (memcmp(first, saved, pixels)) goto cleanup;
        }
        for (i = 0; i < pixels; i += 4u)
            changed += memcmp(first + i, second + i, 3u) != 0;
        grey->directions = old_directions;
        grey->aspect[0] = old_aspect;
        grey->cells = old_cells;
        record[14] = old_count;
        record[4] = 7u;
        if (changed < 100u || !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 original Grey Lord: front=%zu restored=yes\n",
               changed);
    }
    for (int which = 0; which < 2; ++which) {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *actor = NULL;
        /* ReDMCSB DUNVIEW.C G0219:1628,1630. Both creatures have
         * a front and an attack with optional explicit reflection. */
        static const char *const captures[][4] = {
            {"FIRESTAFF_CSB_V22_SLIME_CAPTURE", "FIRESTAFF_CSB_V22_SLIME_MIRROR_CAPTURE",
             "FIRESTAFF_CSB_V22_SLIME_ATTACK_CAPTURE",
             "FIRESTAFF_CSB_V22_SLIME_ATTACK_MIRROR_CAPTURE"},
            {"FIRESTAFF_CSB_V22_EYE_CAPTURE", "FIRESTAFF_CSB_V22_EYE_MIRROR_CAPTURE",
             "FIRESTAFF_CSB_V22_EYE_ATTACK_CAPTURE",
             "FIRESTAFF_CSB_V22_EYE_ATTACK_MIRROR_CAPTURE"}
        };
        int type = which ? 3 : 1;
        size_t changed[4] = {0};
        int slot, pose;
        if (!record || record[4] != 7u) goto cleanup;
        for (slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) actor = &runtime->active_group_state[slot];
        if (!actor || actor->aspect[0] & 0xc0u ||
            !check_slot_projection(graphics, graphics_size, type)) goto cleanup;
        uint8_t old_aspect = actor->aspect[0];
        record[4] = (uint8_t)type;
        for (pose = 0; pose < 4; ++pose) {
            actor->aspect[0] = old_aspect | (pose << 6);
            if (!csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, initial_palette,
                    view_projection, first, pixels, WIDTH * 4,
                    &viewport_quads)) goto cleanup;
            if (!write_capture(getenv(captures[which][pose]), first)) goto cleanup;
            /* F0115:5466-5468 applies aspect bit 0x40 to both poses.
             * Compare each reflection against its unflipped partner. */
            if (!(pose & 1)) memcpy(saved, first, pixels);
            for (i = 0; i < pixels; i += 4u)
                changed[pose] += memcmp(first + i, (pose & 1 ? saved : second) + i, 3u) != 0;
        }
        actor->aspect[0] = old_aspect;
        record[4] = 7u;
        if (changed[0] < 100u || changed[1] < 100u ||
            changed[2] < 100u || changed[3] < 100u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 Modern %s: front=%zu attack=%zu flips=%zu/%zu restored=yes\n",
               which ? "Flying Eye" : "Slime Devil",
               changed[0], changed[2], changed[1], changed[3]);
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *giggler = NULL;
        size_t changed[3] = {0};
        unsigned old_directions;
        int slot, pose;
        if (!record || record[4] != 7u) goto cleanup;
        for (slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) giggler = &runtime->active_group_state[slot];
        if (!giggler || giggler->aspect[0] & 0xc0u ||
            !check_slot_projection(graphics, graphics_size, 2)) goto cleanup;
        /* C02 uses fixed inks. MINI map 6 supplies the surrounding
         * palette from C20, the last owner of registers 9 and 10. */
        uint8_t giggler_palette[256][3] = {0};
        memcpy(giggler_palette, initial_palette, sizeof(initial_palette));
        csb_v1_fmtowns_f0093_viewport_palette(giggler_palette, 0, 4, 5);
        old_directions = giggler->directions;
        record[4] = 2u; /* ReDMCSB DUNVIEW.C G0219:1629 Giggler. */
        for (pose = 0; pose < 3; ++pose) {
            const int delta = pose == 0 ? 2 : pose == 1 ? 3 : 0;
            giggler->directions = (old_directions & ~3u) |
                                  ((runtime->party_dir + 4 - delta) & 3);
            if (!csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, giggler_palette,
                    view_projection, first, pixels, WIDTH * 4,
                    &viewport_quads)) goto cleanup;
            if (pose == 0 && !write_capture(
                    getenv("FIRESTAFF_CSB_V22_GIGGLER_CAPTURE"), first))
                goto cleanup;
            if (pose == 1 && !write_capture(
                    getenv("FIRESTAFF_CSB_V22_GIGGLER_SIDE_CAPTURE"), first))
                goto cleanup;
            if (pose == 2 && !write_capture(
                    getenv("FIRESTAFF_CSB_V22_GIGGLER_REAR_CAPTURE"), first))
                goto cleanup;
            for (i = 0; i < pixels; i += 4u)
                changed[pose] += memcmp(first + i, second + i, 3u) != 0;
        }
        giggler->directions = old_directions;
        record[4] = 7u;
        if (changed[0] < 100u || changed[1] < 100u ||
            changed[2] < 100u || !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 original Giggler: front=%zu side=%zu back=%zu restored=yes\n",
               changed[0], changed[1], changed[2]);
    }
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x100au, NULL, NULL, NULL);
        CSB_V1_RuntimeActiveGroupState *rat = NULL;
        size_t changed[4] = {0};
        unsigned old_directions;
        int slot, pose;
        if (!record || record[4] != 7u) goto cleanup;
        for (slot = 0; slot < runtime->active_group_state_count; ++slot)
            if (runtime->active_group_state[slot].valid &&
                (runtime->active_group_state[slot].group_thing & 0x3fffu) ==
                    0x100au) rat = &runtime->active_group_state[slot];
        if (!rat || rat->aspect[0] & 0xc0u ||
            !check_slot_projection(graphics, graphics_size, 4)) goto cleanup;
        old_directions = rat->directions;
        uint8_t old_aspect = rat->aspect[0];
        record[4] = 4u; /* ReDMCSB DUNVIEW.C G0219:1631 Hellhound. */
        for (pose = 0; pose < 4; ++pose) {
            static const char *const captures[] = {
                "FIRESTAFF_CSB_V22_RAT_CAPTURE", "FIRESTAFF_CSB_V22_RAT_SIDE_CAPTURE",
                "FIRESTAFF_CSB_V22_RAT_REAR_CAPTURE", "FIRESTAFF_CSB_V22_RAT_ATTACK_CAPTURE"
            };
            int delta = pose == 1 ? 3 : pose == 2 ? 0 : 2;
            rat->directions = (old_directions & ~3u) |
                              ((runtime->party_dir + 4 - delta) & 3);
            rat->aspect[0] = old_aspect | (pose == 3 ? 0x80u : 0u);
            if (!csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, initial_palette,
                    view_projection, first, pixels, WIDTH * 4,
                    &viewport_quads)) goto cleanup;
            if (!write_capture(getenv(captures[pose]), first))
                goto cleanup;
            for (i = 0; i < pixels; i += 4u)
                changed[pose] += memcmp(first + i, second + i, 3u) != 0;
        }
        rat->aspect[0] = old_aspect;
        rat->directions = old_directions;
        record[4] = 7u;
        if (changed[0] < 100u || changed[1] < 100u ||
            changed[2] < 100u || changed[3] < 100u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 original Hellhound: front=%zu side=%zu back=%zu attack=%zu restored=yes\n",
               changed[0], changed[1], changed[2], changed[3]);
    }
    if (bench_rock) {
        double milliseconds[120];
        uint64_t frequency = SDL_GetPerformanceFrequency();
        int frame;
        memcpy(saved, second, pixels);
        for (frame = -20; frame < 120; ++frame) {
            uint64_t start = SDL_GetPerformanceCounter();
            if (!csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, initial_palette,
                    view_projection, second, pixels, WIDTH * 4,
                    &viewport_quads)) goto cleanup;
            if (frame >= 0)
                milliseconds[frame] =
                    (double)(SDL_GetPerformanceCounter() - start) *
                    1000.0 / (double)frequency;
        }
        if (memcmp(saved, second, pixels) != 0) goto cleanup;
        qsort(milliseconds, 120, sizeof(milliseconds[0]),
              compare_milliseconds);
        printf("CSB V2.2 original Rockpile viewport bench: frames=120 p50=%.3fms p95=%.3fms renderer=%s\n",
               milliseconds[60], milliseconds[114],
               (const char *)glGetString(GL_RENDERER));
    }
    runtime->party_x = runtime->party_state.PartyMapX = 2;
    runtime->party_y = runtime->party_state.PartyMapY = 10;
    runtime->party_dir = runtime->party_state.PartyDirection = 3;
    if (bench_actors) {
        double milliseconds[120];
        uint64_t frequency = SDL_GetPerformanceFrequency();
        int frame;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        memcpy(saved, first, pixels);
        for (frame = -20; frame < 120; ++frame) {
            uint64_t start = SDL_GetPerformanceCounter();
            if (!csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, initial_palette,
                    view_projection, first, pixels, WIDTH * 4,
                    &viewport_quads)) goto cleanup;
            if (frame >= 0)
                milliseconds[frame] =
                    (double)(SDL_GetPerformanceCounter() - start) *
                    1000.0 / (double)frequency;
        }
        if (memcmp(first, saved, pixels) != 0) goto cleanup;
        qsort(milliseconds, 120, sizeof(milliseconds[0]),
              compare_milliseconds);
        printf("CSB V2.2 source-actor viewport bench: frames=120 p50=%.3fms p95=%.3fms renderer=%s\n",
               milliseconds[60], milliseconds[114],
               (const char *)glGetString(GL_RENDERER));
    }
    if (!csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  saved, pixels, WIDTH * 4) ||
        !csb_v22_gl_renderer_set_temporal_aa(&renderer, 1) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  first, pixels, WIDTH * 4) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4)) goto cleanup;
    for (i = 0; i < pixels; i += 4)
        temporal_changed += memcmp(first + i, second + i, 3u) != 0;
    if (temporal_changed < 100u ||
        !csb_v22_gl_renderer_reset_temporal_aa(&renderer) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4) ||
        memcmp(first, second, pixels) != 0 ||
        !csb_v22_gl_renderer_set_temporal_aa(&renderer, 0) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4) ||
        memcmp(saved, second, pixels) != 0 ||
        csb_v22_gl_renderer_set_temporal_aa(&renderer, 2)) goto cleanup;
    if (!csb_v22_gl_renderer_set_temporal_aa(&renderer, 1) ||
        !csb_v22_gl_renderer_set_temporal_weight(&renderer, 0.0f) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  first, pixels, WIDTH * 4) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  saved, pixels, WIDTH * 4) ||
        !csb_v22_gl_renderer_set_temporal_weight(&renderer, 0.85f) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  first, pixels, WIDTH * 4) ||
        !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                  second, pixels, WIDTH * 4)) goto cleanup;
    for (i = 0; i < pixels; i += 4)
        temporal_blend_changed +=
            memcmp(saved + i, second + i, 3u) != 0;
    if (temporal_blend_changed < 100u ||
        csb_v22_gl_renderer_set_temporal_weight(&renderer, -0.01f) ||
        csb_v22_gl_renderer_set_temporal_weight(&renderer, 0.96f))
        goto cleanup;
    {
        float moved_view_projection[16];
        memcpy(moved_view_projection, view_projection,
               sizeof(moved_view_projection));
        moved_view_projection[12] += 0.01f;
        if (!csb_v22_gl_renderer_set_temporal_weight(&renderer, 0.0f) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      first, pixels, WIDTH * 4) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet,
                                      moved_view_projection,
                                      saved, pixels, WIDTH * 4) ||
            !csb_v22_gl_renderer_set_temporal_weight(&renderer, 0.85f) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      first, pixels, WIDTH * 4) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet,
                                      moved_view_projection,
                                      second, pixels, WIDTH * 4))
            goto cleanup;
        for (i = 0; i < pixels; i += 4)
            camera_reprojection_changed +=
                memcmp(saved + i, second + i, 3u) != 0;
        /* Reset after a single depth swap. Replaying the same camera
         * movement must give identical history blending with the two
         * depth attachments now exchanging roles. Keep the zero-weight
         * control in saved for the motion blur test below. */
        if (camera_reprojection_changed < 100u ||
            !csb_v22_gl_renderer_reset_temporal_aa(&renderer) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      first, pixels, WIDTH * 4) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet,
                                      moved_view_projection,
                                      first, pixels, WIDTH * 4) ||
            memcmp(first, second, pixels) != 0) goto cleanup;
        puts("CSB temporal depth: camera replay on alternate attachments exact");
        if (!csb_v22_gl_renderer_set_temporal_weight(&renderer, 0.0f) ||
            !csb_v22_gl_renderer_set_motion_blur(&renderer, 1.0f) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      first, pixels, WIDTH * 4) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet,
                                      moved_view_projection,
                                      second, pixels, WIDTH * 4))
            goto cleanup;
        for (i = 0; i < pixels; i += 4)
            motion_blur_changed +=
                memcmp(saved + i, second + i, 3u) != 0;
        if (!write_capture(argc == 11 ? argv[10] : NULL, second))
            goto cleanup;
        if (motion_blur_changed < 100u ||
            csb_v22_gl_renderer_set_motion_blur(&renderer, -0.01f) ||
            csb_v22_gl_renderer_set_motion_blur(&renderer, 1.01f) ||
            !csb_v22_gl_renderer_set_motion_blur(&renderer, 0.0f) ||
            !csb_v22_gl_renderer_reset_temporal_aa(&renderer) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection,
                                      first, pixels, WIDTH * 4) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet,
                                      moved_view_projection,
                                      second, pixels, WIDTH * 4) ||
            memcmp(saved, second, pixels) != 0 ||
            !csb_v22_gl_renderer_set_temporal_weight(&renderer, 0.85f) ||
            !csb_v22_gl_renderer_set_temporal_aa(&renderer, 0))
            goto cleanup;
    }
    {
        int vertex;
        memcpy(actor_packet, group_packets, sizeof(*actor_packet));
        group_draws[0].packet = actor_packet;
        if (!csb_v22_gl_renderer_set_temporal_aa(&renderer, 1) ||
            !csb_v22_gl_renderer_set_temporal_weight(&renderer, 0.0f) ||
            !csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, group_draws, active_actor_count,
                view_projection, first, pixels, WIDTH * 4)) goto cleanup;
        for (vertex = 0; vertex < actor_packet->vertex_count; ++vertex)
            actor_packet->vertices[
                vertex * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS] += 0.10f;
        if (!csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, group_draws, active_actor_count,
                view_projection, saved, pixels, WIDTH * 4)) goto cleanup;
        for (vertex = 0; vertex < actor_packet->vertex_count; ++vertex)
            actor_packet->vertices[
                vertex * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS] -= 0.10f;
        if (!csb_v22_gl_renderer_reset_temporal_aa(&renderer) ||
            !csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, group_draws, active_actor_count,
                view_projection, first, pixels, WIDTH * 4)) goto cleanup;
        for (vertex = 0; vertex < actor_packet->vertex_count; ++vertex)
            actor_packet->vertices[
                vertex * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS] += 0.10f;
        if (!csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, group_draws, active_actor_count,
                view_projection, second, pixels, WIDTH * 4) ||
            memcmp(saved, second, pixels) != 0) goto cleanup;
        for (vertex = 0; vertex < actor_packet->vertex_count; ++vertex)
            actor_packet->vertices[
                vertex * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS] -= 0.10f;
        if (!csb_v22_gl_renderer_set_motion_blur(&renderer, 1.0f) ||
            !csb_v22_gl_renderer_reset_temporal_aa(&renderer) ||
            !csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, group_draws, active_actor_count,
                view_projection, first, pixels, WIDTH * 4)) goto cleanup;
        for (vertex = 0; vertex < actor_packet->vertex_count; ++vertex)
            actor_packet->vertices[
                vertex * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS] += 0.10f;
        if (!csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, group_draws, active_actor_count,
                view_projection, second, pixels, WIDTH * 4)) goto cleanup;
        if (!write_capture(getenv("FIRESTAFF_CSB_V22_ACTOR_MOTION_BASE"), saved) ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_ACTOR_MOTION_BLUR"), second))
            goto cleanup;
        for (i = 0; i < pixels; i += 4)
            actor_motion_blur_changed +=
                memcmp(saved + i, second + i, 3u) != 0;
        group_draws[0].packet = &group_packets[0];
        if (actor_motion_blur_changed < 100u ||
            !csb_v22_gl_renderer_set_motion_blur(&renderer, 0.0f) ||
            !csb_v22_gl_renderer_set_temporal_aa(&renderer, 0))
            goto cleanup;
    }
    {
        CSB_V22_GLActorDraw reordered[CSB_V22_GL_MAX_ACTORS];
        CSB_V22_GLActorDraw hold;
        memcpy(reordered, group_draws,
               (size_t)active_actor_count * sizeof(reordered[0]));
        hold = reordered[0];
        reordered[0] = reordered[1];
        reordered[1] = hold;
        if (!csb_v22_gl_renderer_set_temporal_aa(&renderer, 1) ||
            !csb_v22_gl_renderer_set_temporal_weight(&renderer, 0.0f) ||
            !csb_v22_gl_renderer_set_motion_blur(&renderer, 1.0f) ||
            !csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, group_draws, active_actor_count,
                view_projection, first, pixels, WIDTH * 4) ||
            !csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, reordered, active_actor_count,
                view_projection, saved, pixels, WIDTH * 4) ||
            !csb_v22_gl_renderer_reset_temporal_aa(&renderer) ||
            !csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, group_draws, active_actor_count,
                view_projection, first, pixels, WIDTH * 4) ||
            !csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, group_draws, active_actor_count,
                view_projection, second, pixels, WIDTH * 4) ||
            memcmp(saved, second, pixels) != 0)
            goto cleanup;
        reordered[1].actor_key = reordered[0].actor_key;
        if (csb_v22_gl_renderer_draw_with_actors(
                &renderer, &packet, reordered, active_actor_count,
                view_projection, second, pixels, WIDTH * 4) ||
            memcmp(saved, second, pixels) != 0 ||
            !csb_v22_gl_renderer_set_motion_blur(&renderer, 0.0f) ||
            !csb_v22_gl_renderer_set_temporal_aa(&renderer, 0))
            goto cleanup;
    }
    if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                   initial_palette, view_projection,
                                   saved, pixels, WIDTH * 4,
                                   &viewport_quads) ||
        !csb_v22_gl_viewport_set_contact_occlusion(&viewport, 0.0f) ||
        !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                   initial_palette, view_projection,
                                   first, pixels, WIDTH * 4,
                                   &viewport_quads)) goto cleanup;
    for (i = 0; i < pixels; i += 4)
        viewport_contact_changed +=
            memcmp(saved + i, first + i, 3u) != 0;
    if (viewport_contact_changed < 100u ||
        !csb_v22_gl_viewport_set_contact_occlusion(&viewport, 0.3f) ||
        !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                   initial_palette, view_projection,
                                   first, pixels, WIDTH * 4,
                                   &viewport_quads) ||
        memcmp(saved, first, pixels) != 0)
        goto cleanup;
    if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                   initial_palette, view_projection,
                                   saved, pixels, WIDTH * 4,
                                   &viewport_quads) ||
        !csb_v22_gl_viewport_set_temporal_aa(&viewport, 1) ||
        !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                   initial_palette, view_projection,
                                   first, pixels, WIDTH * 4,
                                   &viewport_quads) ||
        !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                   initial_palette, view_projection,
                                   second, pixels, WIDTH * 4,
                                   &viewport_quads)) goto cleanup;
    for (i = 0; i < pixels; i += 4)
        viewport_temporal_changed +=
            memcmp(first + i, second + i, 3u) != 0;
    if (!write_capture(argc == 10 ? argv[9] : NULL, second)) goto cleanup;
    {
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x1003u, NULL, NULL, NULL);
        int rejected;
        if (!record || record[4] != 10u) goto cleanup;
        record[4] = 27u;
        rejected = !csb_v22_gl_viewport_draw(
            &viewport, profile, runtime, initial_palette,
            view_projection, second, pixels, WIDTH * 4,
            &viewport_quads);
        record[4] = 10u;
        if (!rejected) goto cleanup;
    }
    if (viewport_temporal_changed < 100u ||
        !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                   initial_palette, view_projection,
                                   second, pixels, WIDTH * 4,
                                   &viewport_quads) ||
        memcmp(first, second, pixels) != 0 ||
        !csb_v22_gl_viewport_set_temporal_aa(&viewport, 0) ||
        !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                   initial_palette, view_projection,
                                   second, pixels, WIDTH * 4,
                                   &viewport_quads) ||
        memcmp(saved, second, pixels) != 0)
        goto cleanup;
    {
        float moved_view_projection[16];
        memcpy(moved_view_projection, view_projection,
               sizeof(moved_view_projection));
        moved_view_projection[12] += 0.01f;
        if (!csb_v22_gl_viewport_set_temporal_aa(&viewport, 1) ||
            !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                       initial_palette, view_projection,
                                       first, pixels, WIDTH * 4,
                                       &viewport_quads) ||
            !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                       initial_palette,
                                       moved_view_projection,
                                       saved, pixels, WIDTH * 4,
                                       &viewport_quads) ||
            !csb_v22_gl_viewport_set_motion_blur(&viewport, 1.0f) ||
            !csb_v22_gl_viewport_reset_temporal_aa(&viewport) ||
            !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                       initial_palette, view_projection,
                                       first, pixels, WIDTH * 4,
                                       &viewport_quads) ||
            !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                       initial_palette,
                                       moved_view_projection,
                                       second, pixels, WIDTH * 4,
                                       &viewport_quads) ||
            !write_capture(argc == 12 ? argv[11] : NULL, second))
            goto cleanup;
        for (i = 0; i < pixels; i += 4)
            viewport_motion_changed +=
                memcmp(saved + i, second + i, 3u) != 0;
        if (viewport_motion_changed < 100u ||
            !csb_v22_gl_viewport_set_motion_blur(&viewport, 0.0f) ||
            !csb_v22_gl_viewport_reset_temporal_aa(&viewport) ||
            !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                       initial_palette, view_projection,
                                       first, pixels, WIDTH * 4,
                                       &viewport_quads) ||
            !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                       initial_palette,
                                       moved_view_projection,
                                       second, pixels, WIDTH * 4,
                                       &viewport_quads) ||
            memcmp(saved, second, pixels) != 0 ||
            !csb_v22_gl_viewport_set_temporal_aa(&viewport, 0))
            goto cleanup;
    }
    if (bench_temporal || bench_motion) {
        double milliseconds[120];
        uint64_t frequency = SDL_GetPerformanceFrequency();
        int frame;
        if (!csb_v22_gl_viewport_set_temporal_aa(&viewport, 1) ||
            (bench_motion &&
             !csb_v22_gl_viewport_set_motion_blur(&viewport, 1.0f)))
            goto cleanup;
        for (frame = -20; frame < 120; ++frame) {
            float sampled_view_projection[16];
            uint64_t start = SDL_GetPerformanceCounter();
            memcpy(sampled_view_projection, view_projection,
                   sizeof(sampled_view_projection));
            if (bench_motion)
                sampled_view_projection[12] +=
                    0.01f * sinf((float)frame * 0.1f);
            if (!csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, initial_palette,
                    sampled_view_projection, first, pixels, WIDTH * 4,
                    &viewport_quads)) goto cleanup;
            if (frame >= 0)
                milliseconds[frame] =
                    (double)(SDL_GetPerformanceCounter() - start) *
                    1000.0 / (double)frequency;
        }
        qsort(milliseconds, 120, sizeof(milliseconds[0]),
              compare_milliseconds);
        printf("CSB V2.2 %s actor viewport bench: frames=120 p50=%.3fms p95=%.3fms renderer=%s\n",
               bench_motion ? "moving-camera blur" : "temporal",
               milliseconds[60], milliseconds[114],
               (const char *)glGetString(GL_RENDERER));
        if ((bench_motion &&
             !csb_v22_gl_viewport_set_motion_blur(&viewport, 0.0f)) ||
            !csb_v22_gl_viewport_set_temporal_aa(&viewport, 0))
            goto cleanup;
    }
    {
        size_t d4_delta_pixels = 0;
        int d4_quads;
        runtime->current_level = 1;
        runtime->party_x = 5;
        runtime->party_y = 10;
        runtime->party_dir = 3;
        runtime->party_state.PartyMapX = 5;
        runtime->party_state.PartyMapY = 10;
        runtime->party_state.PartyDirection = 3;
        if (!build_packet(runtime, material, &packet, &d4_quads) ||
            !csb_v22_gl_renderer_draw(
                &renderer, &packet, view_projection, first, pixels,
                WIDTH * 4) ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            d4_delta_pixels += memcmp(first + i, second + i, 3u) != 0;
        if (d4_delta_pixels < 100u ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_D4_CAPTURE"), second))
            goto cleanup;
        printf("CSB V2.2 original F31 D4C GPU viewport delta=%zu\n",
               d4_delta_pixels);
    }
    {
        int saved_x = runtime->party_x, saved_y = runtime->party_y;
        int saved_dir = runtime->party_dir;
        runtime->party_x = runtime->party_state.PartyMapX = 15;
        runtime->party_y = runtime->party_state.PartyMapY = 6;
        runtime->party_dir = runtime->party_state.PartyDirection = 0;
        if (!build_packet(runtime, material, &packet, &viewport_quads) ||
            !csb_v22_gl_renderer_draw(&renderer, &packet, view_projection, first,
                                      pixels, WIDTH * 4)) goto cleanup;
    {
        uint8_t scroll_rgba[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
        CSB_V22_SceneThing scroll = {0};
        int width, height, visible, quad, vertex;
        float scroll_x, scroll_z;
        scroll.type = 7;
        scroll.cell = 3;
        scroll.view_square = 3;
        scroll.depth = 1;
        if (!csb_v22_fmtowns_scroll_build(
                graphics, graphics_size, palette, scroll_rgba,
                sizeof(scroll_rgba), &width, &height) ||
            width != 39 || height != 8 ||
            !csb_v22_scene_scroll_position_pc34(
                &scroll, 3, &visible, &scroll_x, &scroll_z) ||
            !visible ||
            !csb_v22_mummy_mesh_build(
                scroll_rgba, (size_t)width * height * 4u,
                width, height, mummy_mesh)) goto cleanup;
        for (quad = 0; quad < mummy_mesh->quad_count; ++quad)
            for (vertex = 0; vertex < 4; ++vertex) {
                CSB_V22_MummyMeshVertex *point =
                    &mummy_mesh->quads[quad].vertices[vertex];
                float scale = (float)height / 82.0f;
                point->x *= scale;
                point->y *= scale;
                point->z *= scale;
            }
        if (!csb_v22_actor_packet_from_mummy(
                mummy_mesh, scroll_x, scroll_z, actor_packet) ||
            !csb_v22_gl_renderer_draw_with_actor(
                &renderer, &packet, actor_packet,
                scroll_rgba, (size_t)width * height * 4u,
                width, height, view_projection, second,
                pixels, WIDTH * 4)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            scroll_changed += memcmp(first + i, second + i, 3u) != 0;
        if (scroll_changed < 50u ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_SCROLL_CAPTURE"),
                           second)) goto cleanup;
    }
        runtime->party_x = runtime->party_state.PartyMapX = saved_x;
        runtime->party_y = runtime->party_state.PartyMapY = saved_y;
        runtime->party_dir = runtime->party_state.PartyDirection = saved_dir;
        if (!build_packet(runtime, material, &packet, &viewport_quads))
            goto cleanup;
    }
    {
        uint8_t *expanded, *group_record;
        int old_size = dungeon.raw_size;
        int old_base = dungeon.thing_data_bases[7];
        int old_count = dungeon.thing_type_counts[7];
        uint8_t old_next[2];
        runtime->party_x = runtime->party_state.PartyMapX = 2;
        runtime->party_y = runtime->party_state.PartyMapY = 10;
        runtime->party_dir = runtime->party_state.PartyDirection = 3;
        if (old_count != 0 || old_size < 1 || old_size > 16000000 ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads) ||
            !(expanded = (uint8_t *)realloc(
                  dungeon.raw_data, (size_t)old_size + 8u))) goto cleanup;
        dungeon.raw_data = expanded;
        dungeon.raw_size = old_size + 8;
        dungeon.thing_data_bases[7] = old_size;
        dungeon.thing_type_counts[7] = 1;
        group_record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x1003u, NULL, NULL, NULL);
        if (!group_record || group_record[0] != 0xfeu ||
            group_record[1] != 0xffu) goto cleanup;
        old_next[0] = group_record[0];
        old_next[1] = group_record[1];
        expanded[old_size] = 0xfeu;
        expanded[old_size + 1] = 0xffu;
        memset(expanded + old_size + 2, 0, 6u);
        group_record[0] = 0x00u;
        group_record[1] = 0xdcu; /* C07 scroll, cell 3, record index 0 */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) {
            fputs("scroll viewport draw rejected\n", stderr);
            goto cleanup;
        }
        for (i = 0; i < pixels; i += 4u)
            scroll_viewport_changed +=
                memcmp(saved + i, second + i, 3u) != 0;
        group_record[0] = old_next[0];
        group_record[1] = old_next[1];
        dungeon.thing_type_counts[7] = old_count;
        dungeon.thing_data_bases[7] = old_base;
        if (scroll_viewport_changed < 50u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(saved, second, pixels) != 0) goto cleanup;
    }
    {
        uint8_t *expanded, *group_record;
        int old_size = dungeon.raw_size;
        int old_base = dungeon.thing_data_bases[8];
        int old_count = dungeon.thing_type_counts[8];
        uint8_t old_next[2];
        if (old_count != 0 || old_size < 1 || old_size > 16000000 ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads) ||
            !(expanded = (uint8_t *)realloc(
                  dungeon.raw_data, (size_t)old_size + 8u))) goto cleanup;
        dungeon.raw_data = expanded;
        dungeon.raw_size = old_size + 8;
        dungeon.thing_data_bases[8] = old_size;
        dungeon.thing_type_counts[8] = 1;
        group_record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x1003u, NULL, NULL, NULL);
        if (!group_record || group_record[0] != 0xfeu ||
            group_record[1] != 0xffu) goto cleanup;
        old_next[0] = group_record[0];
        old_next[1] = group_record[1];
        expanded[old_size] = 0xfeu;
        expanded[old_size + 1] = 0xffu;
        memset(expanded + old_size + 2, 0, 6u);
        expanded[old_size + 3] = 0u; /* C08 potion subtype 0 */
        group_record[0] = 0x00u;
        group_record[1] = 0x20u; /* C08 potion, cell 0, record index 0 */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) {
            fputs("potion viewport draw rejected\n", stderr);
            goto cleanup;
        }
        for (i = 0; i < pixels; i += 4u)
            potion_viewport_changed +=
                memcmp(saved + i, second + i, 3u) != 0;
        {
            const int subtypes[] = {0, 1, 2, 3, 4, 5, 6, 15, 16, 17, 18, 19, 20};
            for (unsigned test = 0; test < sizeof(subtypes)/sizeof(subtypes[0]); ++test) {
                size_t changed = 0;
                expanded[old_size + 3] = (uint8_t)subtypes[test];
                if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                        initial_palette, view_projection, second, pixels,
                        WIDTH * 4, &viewport_quads)) goto cleanup;
                for (i = 0; i < pixels; i += 4u)
                    changed += memcmp(saved+i, second+i, 3u) != 0;
                if (changed < 50u) goto cleanup;
                if (subtypes[test] <= 5 || (subtypes[test] >= 16 && subtypes[test] <= 19)) {
                    if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            subtypes[test] <= 5 ? 566 : 567)) goto cleanup;
                }
                printf("CSB Modern flask %d: changed=%zu\n", subtypes[test], changed);
            }
            expanded[old_size + 3] = 0;
            if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, second, pixels,
                    WIDTH * 4, &viewport_quads)) goto cleanup;
        }
        group_record[0] = old_next[0];
        group_record[1] = old_next[1];
        dungeon.thing_type_counts[8] = old_count;
        dungeon.thing_data_bases[8] = old_base;
        if (!write_capture(getenv("FIRESTAFF_CSB_V22_POTION_CAPTURE"),
                           second)) goto cleanup;
        if (potion_viewport_changed < 50u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(saved, second, pixels) != 0) goto cleanup;
    }
    {
        uint8_t *expanded, *group_record, *item_record;
        int old_size = dungeon.raw_size;
        int old_base = dungeon.thing_data_bases[10];
        int old_count = dungeon.thing_type_counts[10];
        uint8_t old_next[2];
        size_t bytes = ((size_t)old_count + 1u) * 4u;
        if (old_count < 0 || old_count >= 1023 || old_size < 1 ||
            old_size > 16000000 || old_base < 0 ||
            old_base + (size_t)old_count * 4u > (size_t)old_size ||
            !csb_v22_gl_viewport_draw(&viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4, &viewport_quads) ||
            !(expanded = realloc(dungeon.raw_data, (size_t)old_size + bytes)))
            goto cleanup;
        dungeon.raw_data = expanded;
        dungeon.raw_size = old_size + (int)bytes;
        memcpy(expanded + old_size, expanded + old_base, (size_t)old_count * 4u);
        dungeon.thing_data_bases[10] = old_size;
        dungeon.thing_type_counts[10] = old_count + 1;
        item_record = expanded + old_size + (size_t)old_count * 4u;
        item_record[0] = 0xfeu; item_record[1] = 0xffu;
        item_record[3] = 0;
        group_record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x1003u, NULL, NULL, NULL);
        if (!group_record || group_record[0] != 0xfeu || group_record[1] != 0xffu)
            goto cleanup;
        old_next[0] = group_record[0]; old_next[1] = group_record[1];
        group_record[0] = (uint8_t)old_count;
        group_record[1] = 0x28u | ((unsigned)old_count >> 8);
        const int subtypes[] = {1, 5, 52, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36};
        for (size_t test = 0; test < sizeof(subtypes)/sizeof(subtypes[0]); ++test) {
            int subtype = subtypes[test]; /* Waterskin, bones, gems and food. */
            size_t changed = 0;
            item_record[2] = (uint8_t)subtype;
            if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime, initial_palette,
                    view_projection, second, pixels, WIDTH * 4, &viewport_quads))
                goto cleanup;
            for (i = 0; i < pixels; i += 4u)
                changed += memcmp(saved+i, second+i, 3u) != 0;
            if (changed < 10u) {
                fprintf(stderr, "Floor item probe %d changed only %zu pixels\n", subtype, changed);
                goto cleanup;
            }
            if (subtype == 1 || subtype == 5 || subtype >= 29) {
                if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                    view_projection, first, second, saved, group_record, old_next,
                    csb_v1_viewport_f0115_first_object_native_graphic_pc34(10, subtype)))
                    goto cleanup;
            }
            printf("CSB Modern floor item %d: changed=%zu\n", subtype, changed);
        }
        {
            size_t changed=0;
            item_record[2]=47; /* ReDMCSB C174 Corbamite / Corbum. */
            if (!csb_v22_gl_viewport_draw(&viewport,profile,runtime,initial_palette,
                    view_projection,second,pixels,WIDTH*4,&viewport_quads)) goto cleanup;
            for (i=0;i<pixels;i+=4u) changed+=memcmp(saved+i,second+i,3u)!=0;
            if (changed<10u) goto cleanup;
            printf("CSB Modern Corbum: changed=%zu\n",changed);
        }
        group_record[0] = old_next[0]; group_record[1] = old_next[1];
        dungeon.thing_data_bases[10] = old_base;
        dungeon.thing_type_counts[10] = old_count;
        if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4, &viewport_quads) ||
            memcmp(saved, second, pixels) != 0) goto cleanup;
    }
    {
        uint8_t *expanded, *group_record;
        int old_size = dungeon.raw_size;
        int old_base = dungeon.thing_data_bases[9];
        int old_count = dungeon.thing_type_counts[9];
        uint8_t old_next[2];
        if (old_count != 0 || old_size < 1 || old_size > 16000000 ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads) ||
            !(expanded = (uint8_t *)realloc(
                  dungeon.raw_data, (size_t)old_size + 8u))) goto cleanup;
        dungeon.raw_data = expanded;
        dungeon.raw_size = old_size + 8;
        dungeon.thing_data_bases[9] = old_size;
        dungeon.thing_type_counts[9] = 1;
        group_record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x1003u, NULL, NULL, NULL);
        if (!group_record || group_record[0] != 0xfeu ||
            group_record[1] != 0xffu) goto cleanup;
        old_next[0] = group_record[0];
        old_next[1] = group_record[1];
        expanded[old_size] = 0xfeu;
        expanded[old_size + 1] = 0xffu;
        memset(expanded + old_size + 2, 0, 6u);
        group_record[0] = 0x00u;
        group_record[1] = 0x24u; /* C09 chest, cell 0, record index 0 */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            chest_viewport_changed +=
                memcmp(saved + i, second + i, 3u) != 0;
        if (!write_capture(getenv("FIRESTAFF_CSB_V22_CHEST_CAPTURE"),
                           second)) goto cleanup;
        if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                view_projection, first, second, saved, group_record, old_next,
                498)) goto cleanup;
        group_record[0] = old_next[0];
        group_record[1] = old_next[1];
        dungeon.thing_type_counts[9] = old_count;
        dungeon.thing_data_bases[9] = old_base;
        if (chest_viewport_changed < 50u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(saved, second, pixels) != 0) goto cleanup;
    }
    {
        uint8_t *expanded, *group_record;
        int old_size = dungeon.raw_size;
        int old_base = dungeon.thing_data_bases[15];
        int old_count = dungeon.thing_type_counts[15];
        uint8_t old_next[2];
        size_t spell_changed = 0, poison_changed = 0, smoke_changed = 0;
        if (old_count != 0 || old_size < 1 || old_size > 16000000 ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads) ||
            !(expanded = (uint8_t *)realloc(
                  dungeon.raw_data, (size_t)old_size + 4u))) goto cleanup;
        dungeon.raw_data = expanded;
        dungeon.raw_size = old_size + 4;
        dungeon.thing_data_bases[15] = old_size;
        dungeon.thing_type_counts[15] = 1;
        group_record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x1003u, NULL, NULL, NULL);
        if (!group_record || group_record[0] != 0xfeu ||
            group_record[1] != 0xffu) goto cleanup;
        old_next[0] = group_record[0];
        old_next[1] = group_record[1];
        expanded[old_size] = 0xfeu;
        expanded[old_size + 1] = 0xffu;
        expanded[old_size + 2] = 0x80u; /* centered C15 fire aspect */
        expanded[old_size + 3] = 80u;
        group_record[0] = 0x00u;
        group_record[1] = 0x3cu; /* C15, cell 0, index 0 */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            explosion_viewport_changed +=
                memcmp(saved + i, second + i, 3u) != 0;
        if (!write_capture(getenv("FIRESTAFF_CSB_V22_EXPLOSION_CAPTURE"),
                           second)) goto cleanup;
        {
            size_t low = 0, high = 0;
            expanded[old_size + 3] = 0u;
            if (!csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, initial_palette,
                    view_projection, first, pixels, WIDTH * 4,
                    &viewport_quads)) goto cleanup;
            expanded[old_size + 3] = 255u;
            if (!csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, initial_palette,
                    view_projection, second, pixels, WIDTH * 4,
                    &viewport_quads)) goto cleanup;
            for (i = 0; i < pixels; i += 4u) {
                low += memcmp(saved + i, first + i, 3u) != 0;
                high += memcmp(saved + i, second + i, 3u) != 0;
            }
            if (!low || high <= low) goto cleanup;
            expanded[old_size + 3] = 80u;
            printf("CSB V2.2 F31 C15 attack scale: low=%zu high=%zu\n",
                   low, high);
        }
        expanded[old_size + 2] = 0x81u; /* centered slime -> spell */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            spell_changed += memcmp(saved + i, second + i, 3u) != 0;
        memcpy(first, second, pixels);
        for (int type = 3; type <= 4; ++type) {
            /* F31 harm-non-material and open-door use the spell aspect. */
            expanded[old_size + 2] = (uint8_t)(0x80u | type);
            if (!csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, initial_palette,
                    view_projection, second, pixels, WIDTH * 4,
                    &viewport_quads) || memcmp(first, second, pixels))
                goto cleanup;
        }
        expanded[old_size + 2] = 0x87u; /* centered poison cloud */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            poison_changed += memcmp(saved + i, second + i, 3u) != 0;
        expanded[old_size + 2] = 0xa8u; /* centered smoke */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            smoke_changed += memcmp(saved + i, second + i, 3u) != 0;
        expanded[old_size + 2] = 0xb2u; /* test unimplemented D0L field below */
        {
            CSB_V22_SceneSnapshot snapshot;
            CSB_V22_SceneThings things;
            int found = 0;
            runtime->party_x = runtime->party_state.PartyMapX = 1;
            runtime->party_y = runtime->party_state.PartyMapY = 9;
            if (!csb_v22_scene_snapshot_build(
                    square, &dungeon, runtime->current_level, 1, 9,
                    runtime->party_dir, &snapshot) ||
                !csb_v22_scene_things_collect_pc34(&dungeon, &snapshot, &things))
                goto cleanup;
            for (int item = 0; item < things.count; ++item)
                found |= things.items[item].type == 15 &&
                    things.items[item].view_square == 1;
            if (!found || csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, initial_palette,
                    view_projection, second, pixels, WIDTH * 4,
                    &viewport_quads)) goto cleanup;
            runtime->party_x = runtime->party_state.PartyMapX = 2;
            runtime->party_y = runtime->party_state.PartyMapY = 10;
        }
        group_record[0] = old_next[0];
        group_record[1] = old_next[1];
        dungeon.thing_type_counts[15] = old_count;
        dungeon.thing_data_bases[15] = old_base;
        if (explosion_viewport_changed < 50u ||
            spell_changed < 50u || poison_changed < 50u ||
            smoke_changed < 50u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(saved, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 F31 source explosion viewport: fire=%zu spell=%zu poison=%zu smoke=%zu restored=yes\n",
               explosion_viewport_changed, spell_changed, poison_changed,
               smoke_changed);
    }
    {
        uint8_t *expanded, *group_record;
        int old_size = dungeon.raw_size;
        int old_base = dungeon.thing_data_bases[15];
        int old_count = dungeon.thing_type_counts[15];
        uint8_t old_next[2];
        size_t d0c_changed = 0, d0c_other[3] = {0, 0, 0};
        runtime->party_x = runtime->party_state.PartyMapX = 1;
        if (old_count != 0 || old_size < 1 || old_size > 16000000 ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads) ||
            !(expanded = (uint8_t *)realloc(
                  dungeon.raw_data, (size_t)old_size + 8u))) goto cleanup;
        dungeon.raw_data = expanded;
        dungeon.raw_size = old_size + 8;
        dungeon.thing_data_bases[15] = old_size;
        dungeon.thing_type_counts[15] = 1;
        group_record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x1003u, NULL, NULL, NULL);
        if (!group_record || group_record[0] != 0xfeu ||
            group_record[1] != 0xffu) goto cleanup;
        old_next[0] = group_record[0];
        old_next[1] = group_record[1];
        expanded[old_size] = 0xfeu;
        expanded[old_size + 1] = 0xffu;
        expanded[old_size + 2] = 0x80u; /* centered fire at D0C */
        expanded[old_size + 3] = 80u;
        group_record[0] = 0x00u;
        group_record[1] = 0x3cu;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            d0c_changed += memcmp(saved + i, second + i, 3u) != 0;
        if (d0c_changed < 50u ||
            !write_capture(getenv("FIRESTAFF_CSB_V22_D0C_PATTERN_CAPTURE"),
                           second)) goto cleanup;
        {
            static const uint8_t types[3] = {0x81u, 0x87u, 0xa8u};
            for (int effect = 0; effect < 3; ++effect) {
                expanded[old_size + 2] = types[effect];
                if (!csb_v22_gl_viewport_draw(
                        &viewport, profile, runtime, initial_palette,
                        view_projection, second, pixels, WIDTH * 4,
                        &viewport_quads)) goto cleanup;
                if (effect == 0) {
                    memcpy(first, second, pixels);
                    for (int type = 3; type <= 4; ++type) {
                        expanded[old_size + 2] =
                            (uint8_t)(0x80u | type);
                        if (!csb_v22_gl_viewport_draw(
                                &viewport, profile, runtime, initial_palette,
                                view_projection, second, pixels, WIDTH * 4,
                                &viewport_quads) ||
                            memcmp(first, second, pixels)) goto cleanup;
                    }
                    memcpy(second, first, pixels);
                }
                for (i = 0; i < pixels; i += 4u)
                    d0c_other[effect] +=
                        memcmp(saved + i, second + i, 3u) != 0;
                if (d0c_other[effect] < 50u) goto cleanup;
            }
        }
        expanded[old_size + 2] = 0xb2u; /* D0C source fluxcage */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        {
            size_t changed = 0;
            for (i = 0; i < pixels; i += 4u)
                changed += memcmp(saved + i, second + i, 3u) != 0;
            if (changed < 50u) goto cleanup;
        }
        expanded[old_size + 2] = 0xb3u; /* unsupported source type */
        if (csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        {
            enum { PATTERN_BYTES = 224 * 136 * 4 };
            uint8_t palette[256][3] = {{0}};
            uint8_t *patterns = (uint8_t *)malloc(PATTERN_BYTES * 2u);
            const uint8_t *graphics = profile->fmtowns_graphics_bytes
                ? profile->fmtowns_graphics_bytes : profile->media_graphics_bytes;
            size_t graphics_size = profile->fmtowns_graphics_bytes
                ? profile->fmtowns_graphics_size : profile->media_graphics_size;
            int pw, ph, valid = 1;
            size_t overlap = 0;
            if (!patterns) goto cleanup;
            memcpy(palette, initial_palette, 16u * 3u);
            for (int effect = 0; effect < 2; ++effect)
                if (!csb_v22_fmtowns_explosion_pattern_fill(
                        graphics, graphics_size, palette, effect ? 2 : 0, 80,
                        87 + (int)(((runtime->tick_count >> 6) + effect) & 3u),
                        (int)((runtime->tick_count + effect * 17u) & 63u),
                        patterns + effect * PATTERN_BYTES, PATTERN_BYTES,
                        &pw, &ph) || pw != 224 || ph != 136) valid = 0;
            expanded[old_size] = 0x01u; /* second C15 in source list */
            expanded[old_size + 1] = 0x3cu;
            expanded[old_size + 2] = 0x80u;
            expanded[old_size + 4] = 0xfeu;
            expanded[old_size + 5] = 0xffu;
            expanded[old_size + 6] = 0x87u;
            expanded[old_size + 7] = 80u;
            dungeon.thing_type_counts[15] = 2;
            if (!valid || !csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, initial_palette,
                    view_projection, second, pixels, WIDTH * 4,
                    &viewport_quads)) valid = 0;
            if (valid) for (int y = 0; y < HEIGHT; ++y) {
                for (int x = 0; x < WIDTH; ++x) {
                    size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                (size_t)(x * 224 / WIDTH)) * 4u;
                    const uint8_t *a = patterns + p;
                    const uint8_t *b = patterns + PATTERN_BYTES + p;
                    size_t dest = ((size_t)y * WIDTH + (size_t)x) * 4u;
                    const uint8_t *expected = b[3] ? b : a[3] ? a : saved + dest;
                    overlap += a[3] && b[3] && memcmp(a, b, 3u) != 0;
                    if (memcmp(second + dest, expected, 3u)) valid = 0;
                }
            }
            if (!valid || !overlap) { free(patterns); goto cleanup; }
            /* The fluxcage field is drawn after the ordinary explosion,
             * regardless of its position in the Thing list. */
            expanded[old_size + 2] = 0xb2u;
            expanded[old_size + 6] = 0x80u;
            if (!csb_v22_fmtowns_explosion_pattern_fill(
                    graphics, graphics_size, palette, 0, 80,
                    87 + (int)(((runtime->tick_count >> 6) + 1u) & 3u),
                    (int)((runtime->tick_count + 17u) & 63u),
                    patterns, PATTERN_BYTES, &pw, &ph) ||
                !csb_v22_fmtowns_fluxcage_fill(
                    graphics, graphics_size, palette,
                    (int)((runtime->tick_count >> 1) & 1u),
                    (int)(runtime->tick_count & 31u),
                    patterns + PATTERN_BYTES, PATTERN_BYTES) ||
                !csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, initial_palette,
                    view_projection, second, pixels, WIDTH * 4,
                    &viewport_quads)) valid = 0;
            if (valid) for (int y = 0; y < HEIGHT; ++y)
                for (int x = 0; x < WIDTH; ++x) {
                    size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                (size_t)(x * 224 / WIDTH)) * 4u;
                    size_t dest = ((size_t)y * WIDTH + (size_t)x) * 4u;
                    const uint8_t *field = patterns + PATTERN_BYTES + p;
                    const uint8_t *fire = patterns + p;
                    const uint8_t *expected = field[3] ? field :
                        fire[3] ? fire : saved + dest;
                    if (memcmp(second + dest, expected, 3u)) valid = 0;
                }
            free(patterns);
            if (!valid) goto cleanup;
            expanded[old_size + 2] = 0x80u;
            expanded[old_size + 6] = 0xb3u;
            if (csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, initial_palette,
                    view_projection, second, pixels, WIDTH * 4,
                    &viewport_quads)) goto cleanup;
            printf("CSB V2.2 F31 D0C ordered overlapping patterns: overlap=%zu later-unsupported=rejected\n",
                   overlap);
        }
        group_record[0] = old_next[0];
        group_record[1] = old_next[1];
        dungeon.thing_type_counts[15] = old_count;
        dungeon.thing_data_bases[15] = old_base;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads) || memcmp(saved, second, pixels)) goto cleanup;
        runtime->party_x = runtime->party_state.PartyMapX = 2;
        printf("CSB V2.2 F31 D0C pattern overlay: fire=%zu spell=%zu poison=%zu smoke=%zu fluxcage=drawn restored=yes\n",
               d0c_changed, d0c_other[0], d0c_other[1], d0c_other[2]);
    }
    {
        int level = runtime->current_level;
        int offset = dungeon.level_offsets[level] +
            runtime->party_x * dungeon.level_heights[level] + runtime->party_y;
        uint8_t original;
        uint8_t palette[256][3] = {{0}};
        uint8_t *field = NULL;
        const uint8_t *graphics = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_bytes : profile->media_graphics_bytes;
        size_t graphics_size = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_size : profile->media_graphics_size;
        if (offset < 0 || offset >= dungeon.raw_size ||
            !(field = (uint8_t *)malloc(224u * 136u * 4u))) goto cleanup;
        original = dungeon.raw_data[offset];
        memcpy(palette, initial_palette, 16u * 3u);
        dungeon.raw_data[offset] = 0x20u;
        if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, first, pixels, WIDTH * 4,
                &viewport_quads)) {
            dungeon.raw_data[offset] = original; free(field); goto cleanup;
        }
        for (int flags = 0; flags < 4; ++flags) {
            dungeon.raw_data[offset] = (uint8_t)(0xa0u | (unsigned)flags << 2);
            if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, second, pixels, WIDTH * 4,
                    &viewport_quads)) {
                dungeon.raw_data[offset] = original; free(field); goto cleanup;
            }
            if (flags != 3) {
                if (memcmp(first, second, pixels)) {
                    dungeon.raw_data[offset] = original; free(field); goto cleanup;
                }
            } else {
                if (!csb_v22_fmtowns_teleporter_fill(graphics, graphics_size,
                        (const uint8_t (*)[3])palette,
                        (int)((runtime->tick_count >> 1) & 1u),
                        (int)((runtime->tick_count + 1u) & 31u),
                        field, 224u * 136u * 4u)) {
                    dungeon.raw_data[offset] = original; free(field); goto cleanup;
                }
                for (int y = 0; y < HEIGHT; ++y)
                    for (int x = 0; x < WIDTH; ++x) {
                        size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                    (size_t)(x * 224 / WIDTH)) * 4u;
                        size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                        const uint8_t *expected = field[p + 3u] ?
                            field + p : first + d;
                        if (memcmp(second + d, expected, 3u)) {
                            dungeon.raw_data[offset] = original;
                            free(field); goto cleanup;
                        }
                    }
            }
        }
        dungeon.raw_data[offset] = original;
        free(field);
        puts("CSB V2.2 D0C teleporter: open-visible=field other-flags=corridor");
    }
    {
        int level = runtime->current_level;
        int height = dungeon.level_heights[level];
        int base = dungeon.level_offsets[level];
        int offsets[4] = {base + 2 * height + 10, base + 2 * height + 11,
                          base + 2 * height + 9, base + height + 10};
        uint8_t original[4], palette[256][3] = {{0}};
        uint8_t *field = (uint8_t *)malloc(224u * 136u * 4u);
        const uint8_t *graphics = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_bytes : profile->media_graphics_bytes;
        size_t graphics_size = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_size : profile->media_graphics_size;
        int valid = field != NULL;
        if (!valid) goto cleanup;
        for (int p = 0; p < 4; ++p) {
            if (offsets[p] < 0 || offsets[p] >= dungeon.raw_size) {
                free(field); goto cleanup;
            }
            original[p] = dungeon.raw_data[offsets[p]];
        }
        memcpy(palette, initial_palette, 16u * 3u);
        for (int p = 0; p < 4; ++p)
            dungeon.raw_data[offsets[p]] = (uint8_t)(0x20u | (original[p] & 16u));
        valid = csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, first, pixels, WIDTH * 4,
            &viewport_quads);
        dungeon.raw_data[offsets[3]] = (uint8_t)(0xacu | (original[3] & 16u));
        valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, second, pixels, WIDTH * 4,
            &viewport_quads) && csb_v22_fmtowns_teleporter_d1c_fill(
                graphics, graphics_size, (const uint8_t (*)[3])palette,
                (int)((runtime->tick_count >> 1) & 1u),
                (int)(runtime->tick_count & 31u), field, 224u * 136u * 4u);
        size_t mismatches = 0;
        if (valid) for (int y = 0; y < HEIGHT; ++y)
            for (int x = 0; x < WIDTH; ++x) {
                size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                            (size_t)(x * 224 / WIDTH)) * 4u;
                size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                const uint8_t *expected = field[p + 3u] ? field + p : first + d;
                if (memcmp(second + d, expected, 3u)) ++mismatches;
            }
        if (mismatches) valid = 0;

        if (valid) {
            int old_size = dungeon.raw_size;
            int old_base = dungeon.thing_data_bases[15];
            int old_count = dungeon.thing_type_counts[15];
            uint8_t *expanded = NULL, *group = NULL;
            dungeon.raw_data[offsets[3]] =
                (uint8_t)(0x20u | (original[3] & 16u));
            if (old_count != 0 || !(expanded = (uint8_t *)realloc(
                    dungeon.raw_data, (size_t)old_size + 4u))) valid = 0;
            if (expanded) {
                dungeon.raw_data = expanded;
                dungeon.raw_size = old_size + 4;
                dungeon.thing_data_bases[15] = old_size;
                dungeon.thing_type_counts[15] = 1;
                group = (uint8_t *)csb_v1_dungeon_get_thing_record(
                    &dungeon, 0x1003u, NULL, NULL, NULL);
                if (!group || group[0] != 0xfeu || group[1] != 0xffu)
                    valid = 0;
                if (valid) {
                    expanded[old_size] = 0xfeu;
                    expanded[old_size + 1] = 0xffu;
                    expanded[old_size + 2] = 50u;
                    expanded[old_size + 3] = 80u;
                    group[0] = 0;
                    group[1] = 0x3cu;
                    valid = csb_v22_fmtowns_fluxcage_d1c_fill(
                        graphics, graphics_size, (const uint8_t (*)[3])palette,
                        (int)((runtime->tick_count >> 1) & 1u),
                        (int)(runtime->tick_count & 31u), field, 224u * 136u * 4u) &&
                        csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                            initial_palette, view_projection, second, pixels,
                            WIDTH * 4, &viewport_quads);
                    if (valid) for (int y = 0; y < HEIGHT; ++y)
                        for (int x = 0; x < WIDTH; ++x) {
                            size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                        (size_t)(x * 224 / WIDTH)) * 4u;
                            size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                            const uint8_t *expected = field[p + 3u] ?
                                field + p : first + d;
                            if (memcmp(second + d, expected, 3u)) valid = 0;
                        }
                    if (valid) {
                        uint8_t *tele = (uint8_t *)malloc(224u * 136u * 4u);
                        dungeon.raw_data[offsets[3]] =
                            (uint8_t)(0xacu | (original[3] & 16u));
                        valid = tele && csb_v22_fmtowns_teleporter_d1c_fill(
                            graphics, graphics_size, (const uint8_t (*)[3])palette,
                            (int)((runtime->tick_count >> 1) & 1u),
                            (int)((runtime->tick_count + 1u) & 31u),
                            tele, 224u * 136u * 4u) &&
                            csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                initial_palette, view_projection, second, pixels,
                                WIDTH * 4, &viewport_quads);
                        if (valid) for (int y = 0; y < HEIGHT; ++y)
                            for (int x = 0; x < WIDTH; ++x) {
                                size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                            (size_t)(x * 224 / WIDTH)) * 4u;
                                size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                                const uint8_t *expected = tele[p + 3u] ? tele + p :
                                    field[p + 3u] ? field + p : first + d;
                                if (memcmp(second + d, expected, 3u)) valid = 0;
                            }

                        free(tele);
                    }
                    group[0] = 0xfeu;
                    group[1] = 0xffu;
                }
                dungeon.thing_data_bases[15] = old_base;
                dungeon.thing_type_counts[15] = old_count;
            }
        }
        dungeon.raw_data[offsets[3]] = (uint8_t)(0xacu | (original[3] & 16u));
        dungeon.raw_data[offsets[1]] = 0u; /* foreground wall */
        if (valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) valid = 0;
        for (int p = 0; p < 4; ++p) dungeon.raw_data[offsets[p]] = original[p];
        free(field);
        if (!valid) goto cleanup;
        puts("CSB V2.2 D1C teleporter/fluxcage: source zone and order exact foreground-wall=rejected");
    }
    {
        int level = runtime->current_level;
        int height = dungeon.level_heights[level];
        int base = dungeon.level_offsets[level];
        int offsets[7] = {base + 3 * height + 10, base + 3 * height + 11,
            base + 3 * height + 9, base + 2 * height + 10,
            base + 2 * height + 11, base + 2 * height + 9, base + height + 10};
        uint8_t original[7], palette[256][3] = {{0}};
        uint8_t *field = (uint8_t *)malloc(224u * 136u * 4u);
        const uint8_t *graphics = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_bytes : profile->media_graphics_bytes;
        size_t graphics_size = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_size : profile->media_graphics_size;
        int saved_x = runtime->party_x;
        int valid = field != NULL;
        runtime->party_x = 3;
        if (!valid) { runtime->party_x = saved_x; goto cleanup; }
        for (int p = 0; p < 7; ++p) {
            if (offsets[p] < 0 || offsets[p] >= dungeon.raw_size) {
                free(field); runtime->party_x = saved_x; goto cleanup;
            }
            original[p] = dungeon.raw_data[offsets[p]];
        }
        memcpy(palette, initial_palette, 16u * 3u);
        for (int p = 0; p < 7; ++p)
            dungeon.raw_data[offsets[p]] = (uint8_t)(0x20u | (original[p] & 16u));
        valid = csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, first, pixels, WIDTH * 4,
            &viewport_quads);
        dungeon.raw_data[offsets[6]] = (uint8_t)(0xacu | (original[6] & 16u));
        valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, second, pixels, WIDTH * 4,
            &viewport_quads) && csb_v22_fmtowns_d2c_field_fill(
                graphics, graphics_size, (const uint8_t (*)[3])palette, 0,
                (int)((runtime->tick_count >> 1) & 1u),
                (int)(runtime->tick_count & 31u), field, 224u * 136u * 4u);
        size_t mismatches = 0;
        if (valid) for (int y = 0; y < HEIGHT; ++y)
            for (int x = 0; x < WIDTH; ++x) {
                size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                            (size_t)(x * 224 / WIDTH)) * 4u;
                size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                const uint8_t *expected = field[p + 3u] ? field + p : first + d;
                if (memcmp(second + d, expected, 3u)) ++mismatches;
            }
        if (mismatches) valid = 0;
        if (valid) {
            int old_size = dungeon.raw_size;
            int old_base = dungeon.thing_data_bases[15];
            int old_count = dungeon.thing_type_counts[15];
            uint8_t *expanded = NULL, *group = NULL;
            dungeon.raw_data[offsets[6]] =
                (uint8_t)(0x20u | (original[6] & 16u));
            if (old_count != 0 || !(expanded = (uint8_t *)realloc(
                    dungeon.raw_data, (size_t)old_size + 4u))) valid = 0;
            if (expanded) {
                dungeon.raw_data = expanded;
                dungeon.raw_size = old_size + 4;
                dungeon.thing_data_bases[15] = old_size;
                dungeon.thing_type_counts[15] = 1;
                group = (uint8_t *)csb_v1_dungeon_get_thing_record(
                    &dungeon, 0x1003u, NULL, NULL, NULL);
                if (!group || group[0] != 0xfeu || group[1] != 0xffu)
                    valid = 0;
                if (valid) {
                    expanded[old_size] = 0xfeu;
                    expanded[old_size + 1] = 0xffu;
                    expanded[old_size + 2] = 50u;
                    expanded[old_size + 3] = 80u;
                    group[0] = 0;
                    group[1] = 0x3cu;
                    valid = csb_v22_fmtowns_d2c_field_fill(
                        graphics, graphics_size, (const uint8_t (*)[3])palette, 1,
                        (int)((runtime->tick_count >> 1) & 1u),
                        (int)(runtime->tick_count & 31u), field, 224u * 136u * 4u) &&
                        csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                            initial_palette, view_projection, second, pixels,
                            WIDTH * 4, &viewport_quads);
                    if (valid) for (int y = 0; y < HEIGHT; ++y)
                        for (int x = 0; x < WIDTH; ++x) {
                            size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                        (size_t)(x * 224 / WIDTH)) * 4u;
                            size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                            const uint8_t *expected = field[p + 3u] ?
                                field + p : first + d;
                            if (memcmp(second + d, expected, 3u)) valid = 0;
                        }
                    if (valid) {
                        uint8_t *tele = (uint8_t *)malloc(224u * 136u * 4u);
                        dungeon.raw_data[offsets[6]] =
                            (uint8_t)(0xacu | (original[6] & 16u));
                        valid = tele && csb_v22_fmtowns_d2c_field_fill(
                            graphics, graphics_size, (const uint8_t (*)[3])palette, 0,
                            (int)((runtime->tick_count >> 1) & 1u),
                            (int)((runtime->tick_count + 1u) & 31u),
                            tele, 224u * 136u * 4u) &&
                            csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                initial_palette, view_projection, second, pixels,
                                WIDTH * 4, &viewport_quads);
                        if (valid) for (int y = 0; y < HEIGHT; ++y)
                            for (int x = 0; x < WIDTH; ++x) {
                                size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                            (size_t)(x * 224 / WIDTH)) * 4u;
                                size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                                const uint8_t *expected = tele[p + 3u] ? tele + p :
                                    field[p + 3u] ? field + p : first + d;
                                if (memcmp(second + d, expected, 3u)) valid = 0;
                            }
                        free(tele);
                    }
                    group[0] = 0xfeu;
                    group[1] = 0xffu;
                }
                dungeon.thing_data_bases[15] = old_base;
                dungeon.thing_type_counts[15] = old_count;
            }
        }
        dungeon.raw_data[offsets[6]] = (uint8_t)(0xacu | (original[6] & 16u));
        dungeon.raw_data[offsets[1]] = 0u; /* foreground wall */
        if (valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) valid = 0;
        for (int p = 0; p < 7; ++p) dungeon.raw_data[offsets[p]] = original[p];
        free(field);
        runtime->party_x = saved_x;
        if (!valid) { runtime->party_x = saved_x; goto cleanup; }
        puts("CSB V2.2 D2C teleporter/fluxcage: source zone and order exact foreground-wall=rejected");
    }
    {
        int level = runtime->current_level;
        int height = dungeon.level_heights[level];
        int base = dungeon.level_offsets[level];
        int offsets[9] = {base + 3 * height + 9, base + 3 * height + 10,
            base + 3 * height + 8, base + 2 * height + 9, base + 2 * height + 10,
            base + 2 * height + 8, base + height + 9, base + height + 10,
            base + height + 8};
        uint8_t original[9], palette[256][3] = {{0}};
        uint8_t *field = (uint8_t *)malloc(224u * 136u * 4u);
        const uint8_t *graphics = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_bytes : profile->media_graphics_bytes;
        size_t graphics_size = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_size : profile->media_graphics_size;
        int saved_x = runtime->party_x;
        int valid = field != NULL;
        runtime->party_x = 3;
        int saved_y = runtime->party_y;
        runtime->party_y = 9;
        if (!valid) { runtime->party_x = saved_x; runtime->party_y = saved_y; goto cleanup; }
        for (int p = 0; p < 9; ++p) {
            if (offsets[p] < 0 || offsets[p] >= dungeon.raw_size) {
                free(field); runtime->party_x = saved_x; runtime->party_y = saved_y; goto cleanup;
            }
            original[p] = dungeon.raw_data[offsets[p]];
        }
        memcpy(palette, initial_palette, 16u * 3u);
        for (int p = 0; p < 9; ++p)
            dungeon.raw_data[offsets[p]] = (uint8_t)(0x20u | (original[p] & 16u));
        valid = csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, first, pixels, WIDTH * 4,
            &viewport_quads);
        dungeon.raw_data[offsets[7]] = (uint8_t)(0xacu | (original[7] & 16u));
        valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, second, pixels, WIDTH * 4,
            &viewport_quads) && csb_v22_fmtowns_d2_side_field_fill(
                graphics, graphics_size, (const uint8_t (*)[3])palette, 0, -1,
                (int)((runtime->tick_count >> 1) & 1u),
                (int)(runtime->tick_count & 31u), field, 224u * 136u * 4u);
        size_t mismatches = 0;
        if (valid) for (int y = 0; y < HEIGHT; ++y)
            for (int x = 0; x < WIDTH; ++x) {
                size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                            (size_t)(x * 224 / WIDTH)) * 4u;
                size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                const uint8_t *expected = field[p + 3u] ? field + p : first + d;
                if (memcmp(second + d, expected, 3u)) ++mismatches;
            }
        if (mismatches) valid = 0;
        if (valid) {
            uint8_t *right = (uint8_t *)malloc(224u * 136u * 4u);
            dungeon.raw_data[offsets[8]] = (uint8_t)(0xacu | (original[8] & 16u));
            valid = right && csb_v22_fmtowns_d2_side_field_fill(
                graphics, graphics_size, (const uint8_t (*)[3])palette, 0, 1,
                (int)((runtime->tick_count >> 1) & 1u),
                (int)((runtime->tick_count + 1u) & 31u), right, 224u * 136u * 4u) &&
                csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, second, pixels, WIDTH * 4,
                    &viewport_quads);
            if (valid) for (int y = 0; y < HEIGHT; ++y)
                for (int x = 0; x < WIDTH; ++x) {
                    size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                (size_t)(x * 224 / WIDTH)) * 4u;
                    size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                    const uint8_t *expected = right[p + 3u] ? right + p :
                        field[p + 3u] ? field + p : first + d;
                    if (memcmp(second + d, expected, 3u)) valid = 0;
                }
            if (valid) {
                uint8_t *center = (uint8_t *)malloc(224u * 136u * 4u);
                dungeon.raw_data[offsets[6]] =
                    (uint8_t)(0xacu | (original[6] & 16u));
                valid = center && csb_v22_fmtowns_d2c_field_fill(
                    graphics, graphics_size, (const uint8_t (*)[3])palette, 0,
                    (int)((runtime->tick_count >> 1) & 1u),
                    (int)(runtime->tick_count & 31u), center, 224u * 136u * 4u) &&
                    csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                        initial_palette, view_projection, second, pixels, WIDTH * 4,
                        &viewport_quads);
                if (valid) for (int y = 0; y < HEIGHT; ++y)
                    for (int x = 0; x < WIDTH; ++x) {
                        size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                    (size_t)(x * 224 / WIDTH)) * 4u;
                        size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                        const uint8_t *expected = center[p + 3u] ? center + p :
                            right[p + 3u] ? right + p :
                            field[p + 3u] ? field + p : first + d;
                        if (memcmp(second + d, expected, 3u)) valid = 0;
                    }
                free(center);
                dungeon.raw_data[offsets[6]] =
                    (uint8_t)(0x20u | (original[6] & 16u));
            }
            free(right);
            dungeon.raw_data[offsets[8]] = (uint8_t)(0x20u | (original[8] & 16u));
        }
        if (valid) {
            int old_size = dungeon.raw_size;
            int old_base = dungeon.thing_data_bases[15];
            int old_count = dungeon.thing_type_counts[15];
            uint8_t *expanded = NULL, *group = NULL;
            dungeon.raw_data[offsets[7]] =
                (uint8_t)(0x20u | (original[7] & 16u));
            if (old_count != 0 || !(expanded = (uint8_t *)realloc(
                    dungeon.raw_data, (size_t)old_size + 4u))) valid = 0;
            if (expanded) {
                dungeon.raw_data = expanded;
                dungeon.raw_size = old_size + 4;
                dungeon.thing_data_bases[15] = old_size;
                dungeon.thing_type_counts[15] = 1;
                group = (uint8_t *)csb_v1_dungeon_get_thing_record(
                    &dungeon, 0x1003u, NULL, NULL, NULL);
                if (!group || group[0] != 0xfeu || group[1] != 0xffu)
                    valid = 0;
                if (valid) {
                    expanded[old_size] = 0xfeu;
                    expanded[old_size + 1] = 0xffu;
                    expanded[old_size + 2] = 50u;
                    expanded[old_size + 3] = 80u;
                    group[0] = 0;
                    group[1] = 0x3cu;
                    valid = csb_v22_fmtowns_d2_side_field_fill(
                        graphics, graphics_size, (const uint8_t (*)[3])palette, 1, -1,
                        (int)((runtime->tick_count >> 1) & 1u),
                        (int)(runtime->tick_count & 31u), field, 224u * 136u * 4u) &&
                        csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                            initial_palette, view_projection, second, pixels,
                            WIDTH * 4, &viewport_quads);
                    if (valid) for (int y = 0; y < HEIGHT; ++y)
                        for (int x = 0; x < WIDTH; ++x) {
                            size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                        (size_t)(x * 224 / WIDTH)) * 4u;
                            size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                            const uint8_t *expected = field[p + 3u] ?
                                field + p : first + d;
                            if (memcmp(second + d, expected, 3u)) valid = 0;
                        }
                    if (valid) {
                        uint8_t *tele = (uint8_t *)malloc(224u * 136u * 4u);
                        dungeon.raw_data[offsets[7]] =
                            (uint8_t)(0xacu | (original[7] & 16u));
                        valid = tele && csb_v22_fmtowns_d2_side_field_fill(
                            graphics, graphics_size, (const uint8_t (*)[3])palette, 0, -1,
                            (int)((runtime->tick_count >> 1) & 1u),
                            (int)((runtime->tick_count + 1u) & 31u),
                            tele, 224u * 136u * 4u);
                        valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                initial_palette, view_projection, second, pixels,
                                WIDTH * 4, &viewport_quads);
                        if (valid) for (int y = 0; y < HEIGHT; ++y)
                            for (int x = 0; x < WIDTH; ++x) {
                                size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                            (size_t)(x * 224 / WIDTH)) * 4u;
                                size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                                const uint8_t *expected = tele[p + 3u] ? tele + p :
                                    field[p + 3u] ? field + p : first + d;
                                if (memcmp(second + d, expected, 3u)) valid = 0;
                            }
                        if (valid) {
                            uint8_t *right = (uint8_t *)malloc(224u * 136u * 4u);
                            dungeon.raw_data[offsets[8]] =
                                (uint8_t)(0xacu | (original[8] & 16u));
                            valid = right && csb_v22_fmtowns_d2_side_field_fill(
                                graphics, graphics_size, (const uint8_t (*)[3])palette,
                                0, 1, (int)((runtime->tick_count >> 1) & 1u),
                                (int)((runtime->tick_count + 2u) & 31u),
                                right, 224u * 136u * 4u) &&
                                csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                    initial_palette, view_projection, second, pixels,
                                    WIDTH * 4, &viewport_quads);
                            if (valid) for (int y = 0; y < HEIGHT; ++y)
                                for (int x = 0; x < WIDTH; ++x) {
                                    size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                                (size_t)(x * 224 / WIDTH)) * 4u;
                                    size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                                    const uint8_t *expected = right[p + 3u] ? right + p :
                                        tele[p + 3u] ? tele + p :
                                        field[p + 3u] ? field + p : first + d;
                                    if (memcmp(second + d, expected, 3u)) valid = 0;
                                }
                            free(right);
                            dungeon.raw_data[offsets[8]] =
                                (uint8_t)(0x20u | (original[8] & 16u));
                        }
                        free(tele);
                    }
                    group[0] = 0xfeu;
                    group[1] = 0xffu;
                }
                dungeon.thing_data_bases[15] = old_base;
                dungeon.thing_type_counts[15] = old_count;
            }
        }
        dungeon.raw_data[offsets[7]] = (uint8_t)(0xacu | (original[7] & 16u));
        dungeon.raw_data[offsets[1]] = 0u; /* foreground wall */
        if (valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) valid = 0;
        for (int p = 0; p < 9; ++p) dungeon.raw_data[offsets[p]] = original[p];
        free(field);
        runtime->party_x = saved_x; runtime->party_y = saved_y;
        if (!valid) { runtime->party_x = saved_x; runtime->party_y = saved_y; goto cleanup; }
        puts("CSB V2.2 D2 side teleporter/fluxcage: source zone and order exact foreground-wall=rejected");
    }
    {
        int level = runtime->current_level;
        int height = dungeon.level_heights[level];
        int base = dungeon.level_offsets[level];
        int offsets[14];
        uint8_t original[14], palette[256][3] = {{0}};
        for (int i = 0; i < 14; ++i) {
            int x, y;
            if (!csb_v22_scene_cell_map_position(i, 4, 9, 3, &x, &y)) goto cleanup;
            offsets[i] = base + x * height + y;
        }
        uint8_t *field = (uint8_t *)malloc(224u * 136u * 4u);
        const uint8_t *graphics = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_bytes : profile->media_graphics_bytes;
        size_t graphics_size = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_size : profile->media_graphics_size;
        int saved_x = runtime->party_x;
        int valid = field != NULL;
        runtime->party_x = 4;
        int saved_y = runtime->party_y;
        runtime->party_y = 9;
        if (!valid) { runtime->party_x = saved_x; runtime->party_y = saved_y; goto cleanup; }
        for (int p = 0; p < 14; ++p) {
            if (offsets[p] < 0 || offsets[p] >= dungeon.raw_size) {
                free(field); runtime->party_x = saved_x; runtime->party_y = saved_y; goto cleanup;
            }
            original[p] = dungeon.raw_data[offsets[p]];
        }
        memcpy(palette, initial_palette, 16u * 3u);
        for (int p = 0; p < 14; ++p) dungeon.raw_data[offsets[p]] = 0x20u;
        valid = csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, first, pixels, WIDTH * 4, &viewport_quads);
        for (int square = 11; valid && square <= 13; square += 2) {
            int side = square == 11 ? 0 : 1;
            dungeon.raw_data[offsets[square]] = 0xacu;
            valid = csb_v22_fmtowns_d3_field_fill(graphics, graphics_size,
                (const uint8_t (*)[3])palette, 0, side,
                (int)((runtime->tick_count >> 1) & 1u),
                (int)(runtime->tick_count & 31u), field, 224u * 136u * 4u) &&
                csb_v22_gl_viewport_draw(&viewport, profile, runtime, initial_palette,
                    view_projection, second, pixels, WIDTH * 4, &viewport_quads);
            if (valid) for (int y = 0; y < HEIGHT; ++y)
                for (int x = 0; x < WIDTH; ++x) {
                    size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                (size_t)(x * 224 / WIDTH)) * 4u;
                    size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                    const uint8_t *expected = field[p + 3u] ? field + p : first + d;
                    if (memcmp(second + d, expected, 3u)) valid = 0;
                }
            dungeon.raw_data[offsets[square]] = 0x20u;
        }
        for (int p = 0; p < 14; ++p)
            dungeon.raw_data[offsets[p]] = (uint8_t)(0x20u | (p == 12 ? original[p] & 16u : 0));
        valid = csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, first, pixels, WIDTH * 4,
            &viewport_quads);
        dungeon.raw_data[offsets[12]] = (uint8_t)(0xacu | (original[12] & 16u));
        valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, second, pixels, WIDTH * 4,
            &viewport_quads) && csb_v22_fmtowns_d3_field_fill(
                graphics, graphics_size, (const uint8_t (*)[3])palette, 0, -1,
                (int)((runtime->tick_count >> 1) & 1u),
                (int)(runtime->tick_count & 31u), field, 224u * 136u * 4u);
        size_t mismatches = 0;
        if (valid) for (int y = 0; y < HEIGHT; ++y)
            for (int x = 0; x < WIDTH; ++x) {
                size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                            (size_t)(x * 224 / WIDTH)) * 4u;
                size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                const uint8_t *expected = field[p + 3u] ? field + p : first + d;
                if (memcmp(second + d, expected, 3u)) ++mismatches;
            }
        if (mismatches) valid = 0;
        if (valid) {
            int old_size = dungeon.raw_size;
            int old_base = dungeon.thing_data_bases[15];
            int old_count = dungeon.thing_type_counts[15];
            uint8_t *expanded = NULL, *group = NULL;
            dungeon.raw_data[offsets[12]] =
                (uint8_t)(0x20u | (original[12] & 16u));
            if (old_count != 0 || !(expanded = (uint8_t *)realloc(
                    dungeon.raw_data, (size_t)old_size + 4u))) valid = 0;
            if (expanded) {
                dungeon.raw_data = expanded;
                dungeon.raw_size = old_size + 4;
                dungeon.thing_data_bases[15] = old_size;
                dungeon.thing_type_counts[15] = 1;
                group = (uint8_t *)csb_v1_dungeon_get_thing_record(
                    &dungeon, 0x1003u, NULL, NULL, NULL);
                if (!group || group[0] != 0xfeu || group[1] != 0xffu)
                    valid = 0;
                if (valid) {
                    expanded[old_size] = 0xfeu;
                    expanded[old_size + 1] = 0xffu;
                    expanded[old_size + 2] = 50u;
                    expanded[old_size + 3] = 80u;
                    group[0] = 0;
                    group[1] = 0x3cu;
                    valid = csb_v22_fmtowns_d3_field_fill(
                        graphics, graphics_size, (const uint8_t (*)[3])palette, 1, -1,
                        (int)((runtime->tick_count >> 1) & 1u),
                        (int)(runtime->tick_count & 31u), field, 224u * 136u * 4u) &&
                        csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                            initial_palette, view_projection, second, pixels,
                            WIDTH * 4, &viewport_quads);
                    if (valid) for (int y = 0; y < HEIGHT; ++y)
                        for (int x = 0; x < WIDTH; ++x) {
                            size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                        (size_t)(x * 224 / WIDTH)) * 4u;
                            size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                            const uint8_t *expected = field[p + 3u] ?
                                field + p : first + d;
                            if (memcmp(second + d, expected, 3u)) valid = 0;
                        }
                    if (valid) {
                        uint8_t *tele = (uint8_t *)malloc(224u * 136u * 4u);
                        dungeon.raw_data[offsets[12]] =
                            (uint8_t)(0xacu | (original[12] & 16u));
                        valid = tele && csb_v22_fmtowns_d3_field_fill(
                            graphics, graphics_size, (const uint8_t (*)[3])palette, 0, -1,
                            (int)((runtime->tick_count >> 1) & 1u),
                            (int)((runtime->tick_count + 1u) & 31u),
                            tele, 224u * 136u * 4u);
                        valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                initial_palette, view_projection, second, pixels,
                                WIDTH * 4, &viewport_quads);
                        if (valid) for (int y = 0; y < HEIGHT; ++y)
                            for (int x = 0; x < WIDTH; ++x) {
                                size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                            (size_t)(x * 224 / WIDTH)) * 4u;
                                size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                                const uint8_t *expected = tele[p + 3u] ? tele + p :
                                    field[p + 3u] ? field + p : first + d;
                                if (memcmp(second + d, expected, 3u)) valid = 0;
                            }
                        if (valid) {
                            /* F0116 draws the left fluxcage before F0117
                             * draws the right teleporter. */
                            dungeon.raw_data[offsets[12]] =
                                (uint8_t)(0x20u | (original[12] & 16u));
                            dungeon.raw_data[offsets[13]] = 0xacu;
                            valid = csb_v22_fmtowns_d3_field_fill(
                                graphics, graphics_size, (const uint8_t (*)[3])palette,
                                0, 1, (int)((runtime->tick_count >> 1) & 1u),
                                (int)((runtime->tick_count + 1u) & 31u),
                                tele, 224u * 136u * 4u) &&
                                csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                    initial_palette, view_projection, second,
                                    pixels, WIDTH * 4, &viewport_quads);
                            if (valid) for (int y = 0; y < HEIGHT; ++y)
                                for (int x = 0; x < WIDTH; ++x) {
                                    size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                        (size_t)(x * 224 / WIDTH)) * 4u;
                                    size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                                    const uint8_t *expected = tele[p + 3u] ? tele + p :
                                        field[p + 3u] ? field + p : first + d;
                                    if (memcmp(second + d, expected, 3u)) valid = 0;
                                }
                            dungeon.raw_data[offsets[13]] = 0x20u;
                            dungeon.raw_data[offsets[12]] =
                                (uint8_t)(0xa0u | (original[12] & 16u));
                            valid = valid && csb_v22_gl_viewport_draw(
                                &viewport, profile, runtime, initial_palette,
                                view_projection, second, pixels, WIDTH * 4,
                                &viewport_quads);
                            if (valid) for (int y = 0; y < HEIGHT; ++y)
                                for (int x = 0; x < WIDTH; ++x) {
                                    size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                        (size_t)(x * 224 / WIDTH)) * 4u;
                                    size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                                    const uint8_t *expected = field[p + 3u]
                                        ? field + p : first + d;
                                    if (memcmp(second + d, expected, 3u)) valid = 0;
                                }
                        }
                        if (valid) {
                            int x = 0, y = 0, outer_offset, other_offset;
                            int ox = 0, oy = 0;
                            int level = runtime->current_level;
                            valid = csb_v22_scene_cell_map_position(
                                14, runtime->party_x, runtime->party_y,
                                runtime->party_dir, &x, &y);
                            outer_offset = dungeon.level_offsets[level] +
                                x * dungeon.level_heights[level] + y;
                            valid = valid && csb_v22_scene_cell_map_position(
                                15, runtime->party_x, runtime->party_y,
                                runtime->party_dir, &ox, &oy);
                            other_offset = dungeon.level_offsets[level] +
                                ox * dungeon.level_heights[level] + oy;
                            if (!valid || x < 0 || y < 0 ||
                                x >= dungeon.level_widths[level] ||
                                y >= dungeon.level_heights[level] || ox < 0 || oy < 0 ||
                                ox >= dungeon.level_widths[level] ||
                                oy >= dungeon.level_heights[level]) valid = 0;
                            if (valid) {
                                uint8_t saved_outer = dungeon.raw_data[outer_offset];
                                uint8_t saved_other = dungeon.raw_data[other_offset];
                                group[0] = 0xfeu; group[1] = 0xffu;
                                dungeon.raw_data[offsets[12]] =
                                    (uint8_t)(0x20u | (original[12] & 16u));
                                dungeon.raw_data[outer_offset] = 0x20u;
                                dungeon.raw_data[other_offset] = 0x20u;
                                valid = csb_v22_gl_viewport_draw(&viewport, profile,
                                    runtime, initial_palette, view_projection, first,
                                    pixels, WIDTH * 4, &viewport_quads);
                                group[0] = 0; group[1] = 0x3cu;
                                dungeon.raw_data[offsets[12]] =
                                    (uint8_t)(0xa0u | (original[12] & 16u));
                                dungeon.raw_data[outer_offset] = 0xacu;
                                valid = valid && csb_v22_fmtowns_outer_field_fill(
                                    graphics, graphics_size, (const uint8_t (*)[3])palette,
                                    3, 0, -1, (int)((runtime->tick_count >> 1) & 1u),
                                    (int)(runtime->tick_count & 31u), tele,
                                    224u * 136u * 4u) &&
                                    csb_v22_fmtowns_d3_field_fill(
                                        graphics, graphics_size, (const uint8_t (*)[3])palette,
                                        1, -1, (int)((runtime->tick_count >> 1) & 1u),
                                        (int)((runtime->tick_count + 1u) & 31u),
                                        field, 224u * 136u * 4u) &&
                                    csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                        initial_palette, view_projection, second,
                                        pixels, WIDTH * 4, &viewport_quads);
                                if (valid) for (int sy = 0; sy < HEIGHT; ++sy)
                                    for (int sx = 0; sx < WIDTH; ++sx) {
                                        size_t p = ((size_t)(sy * 136 / HEIGHT) * 224u +
                                            (size_t)(sx * 224 / WIDTH)) * 4u;
                                        size_t d = ((size_t)sy * WIDTH + (size_t)sx) * 4u;
                                        const uint8_t *expected = field[p + 3u] ? field + p :
                                            tele[p + 3u] ? tele + p : first + d;
                                        if (memcmp(second + d, expected, 3u)) valid = 0;
                                    }
                                dungeon.raw_data[outer_offset] = saved_outer;
                                dungeon.raw_data[other_offset] = saved_other;
                            }
                        }
                        free(tele);
                    }
                    group[0] = 0xfeu;
                    group[1] = 0xffu;
                }
                dungeon.thing_data_bases[15] = old_base;
                dungeon.thing_type_counts[15] = old_count;
            }
        }
        dungeon.raw_data[offsets[12]] = (uint8_t)(0xacu | (original[12] & 16u));
        dungeon.raw_data[offsets[1]] = 0u; /* foreground wall */
        if (valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) valid = 0;
        for (int p = 0; p < 14; ++p) dungeon.raw_data[offsets[p]] = original[p];
        free(field);
        runtime->party_x = saved_x; runtime->party_y = saved_y;
        if (!valid) { runtime->party_x = saved_x; runtime->party_y = saved_y; goto cleanup; }
        puts("CSB V2.2 D3 left teleporter/fluxcage: source zone and order exact foreground-wall=rejected");
    }
    {
        int level = runtime->current_level;
        int height = dungeon.level_heights[level];
        int base = dungeon.level_offsets[level];
        int offsets[16];
        uint8_t original[16], palette[256][3] = {{0}};
        for (int i = 0; i < 16; ++i) {
            int x, y;
            if (!csb_v22_scene_cell_map_position(i, 4, 8, 3, &x, &y)) goto cleanup;
            offsets[i] = base + x * height + y;
        }
        uint8_t *field = (uint8_t *)malloc(224u * 136u * 4u);
        const uint8_t *graphics = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_bytes : profile->media_graphics_bytes;
        size_t graphics_size = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_size : profile->media_graphics_size;
        int saved_x = runtime->party_x;
        int valid = field != NULL;
        runtime->party_x = 4;
        int saved_y = runtime->party_y;
        runtime->party_y = 8;
        if (!valid) { runtime->party_x = saved_x; runtime->party_y = saved_y; goto cleanup; }
        for (int p = 0; p < 16; ++p) {
            if (offsets[p] < 0 || offsets[p] >= dungeon.raw_size) {
                free(field); runtime->party_x = saved_x; runtime->party_y = saved_y; goto cleanup;
            }
            original[p] = dungeon.raw_data[offsets[p]];
        }
        memcpy(palette, initial_palette, 16u * 3u);
        for (int p = 0; p < 16; ++p)
            dungeon.raw_data[offsets[p]] = (uint8_t)(0x20u | (p == 14 ? original[p] & 16u : 0));
        valid = csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, first, pixels, WIDTH * 4,
            &viewport_quads);
        dungeon.raw_data[offsets[14]] = (uint8_t)(0xacu | (original[14] & 16u));
        valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, second, pixels, WIDTH * 4,
            &viewport_quads) && csb_v22_fmtowns_outer_field_fill(
                graphics, graphics_size, (const uint8_t (*)[3])palette, 3, 0, -1,
                (int)((runtime->tick_count >> 1) & 1u),
                (int)(runtime->tick_count & 31u), field, 224u * 136u * 4u);
        size_t mismatches = 0;
        if (valid) for (int y = 0; y < HEIGHT; ++y)
            for (int x = 0; x < WIDTH; ++x) {
                size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                            (size_t)(x * 224 / WIDTH)) * 4u;
                size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                const uint8_t *expected = field[p + 3u] ? field + p : first + d;
                if (memcmp(second + d, expected, 3u)) ++mismatches;
            }
        if (mismatches) valid = 0;
        if (valid) {
            int old_size = dungeon.raw_size;
            int old_base = dungeon.thing_data_bases[15];
            int old_count = dungeon.thing_type_counts[15];
            uint8_t *expanded = NULL, *group = NULL;
            dungeon.raw_data[offsets[14]] =
                (uint8_t)(0x20u | (original[14] & 16u));
            if (old_count != 0 || !(expanded = (uint8_t *)realloc(
                    dungeon.raw_data, (size_t)old_size + 4u))) valid = 0;
            if (expanded) {
                dungeon.raw_data = expanded;
                dungeon.raw_size = old_size + 4;
                dungeon.thing_data_bases[15] = old_size;
                dungeon.thing_type_counts[15] = 1;
                group = (uint8_t *)csb_v1_dungeon_get_thing_record(
                    &dungeon, 0x1003u, NULL, NULL, NULL);
                if (!group || group[0] != 0xfeu || group[1] != 0xffu)
                    valid = 0;
                if (valid) {
                    expanded[old_size] = 0xfeu;
                    expanded[old_size + 1] = 0xffu;
                    expanded[old_size + 2] = 50u;
                    expanded[old_size + 3] = 80u;
                    group[0] = 0;
                    group[1] = 0x3cu;
                    valid = csb_v22_fmtowns_outer_field_fill(
                        graphics, graphics_size, (const uint8_t (*)[3])palette, 3, 1, -1,
                        (int)((runtime->tick_count >> 1) & 1u),
                        (int)(runtime->tick_count & 31u), field, 224u * 136u * 4u) &&
                        csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                            initial_palette, view_projection, second, pixels,
                            WIDTH * 4, &viewport_quads);
                    if (valid) for (int y = 0; y < HEIGHT; ++y)
                        for (int x = 0; x < WIDTH; ++x) {
                            size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                        (size_t)(x * 224 / WIDTH)) * 4u;
                            size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                            const uint8_t *expected = field[p + 3u] ?
                                field + p : first + d;
                            if (memcmp(second + d, expected, 3u)) valid = 0;
                        }
                    if (valid) {
                        uint8_t *tele = (uint8_t *)malloc(224u * 136u * 4u);
                        dungeon.raw_data[offsets[14]] =
                            (uint8_t)(0xacu | (original[14] & 16u));
                        valid = tele && csb_v22_fmtowns_outer_field_fill(
                            graphics, graphics_size, (const uint8_t (*)[3])palette, 3, 0, -1,
                            (int)((runtime->tick_count >> 1) & 1u),
                            (int)((runtime->tick_count + 1u) & 31u),
                            tele, 224u * 136u * 4u);
                        valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                initial_palette, view_projection, second, pixels,
                                WIDTH * 4, &viewport_quads);
                        if (valid) for (int y = 0; y < HEIGHT; ++y)
                            for (int x = 0; x < WIDTH; ++x) {
                                size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                            (size_t)(x * 224 / WIDTH)) * 4u;
                                size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                                const uint8_t *expected = tele[p + 3u] ? tele + p :
                                    field[p + 3u] ? field + p : first + d;
                                if (memcmp(second + d, expected, 3u)) valid = 0;
                            }
                        /* ENDGAME.C F0446 sets G0077. The teleporter
                         * remains visible and the fluxcage draws no field. */
                        valid = valid && csb_v22_gl_viewport_set_fluxcages_suppressed(
                            &viewport, 1) && csb_v22_fmtowns_outer_field_fill(
                            graphics, graphics_size, (const uint8_t (*)[3])palette, 3, 0, -1,
                            (int)((runtime->tick_count >> 1) & 1u),
                            (int)(runtime->tick_count & 31u), tele, 224u * 136u * 4u) &&
                            csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                initial_palette, view_projection, second, pixels,
                                WIDTH * 4, &viewport_quads);
                        if (valid) for (int y = 0; y < HEIGHT; ++y)
                            for (int x = 0; x < WIDTH; ++x) {
                                size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                            (size_t)(x * 224 / WIDTH)) * 4u;
                                size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                                const uint8_t *expected = tele[p + 3u] ? tele + p : first + d;
                                if (memcmp(second + d, expected, 3u)) valid = 0;
                            }
                        valid = csb_v22_gl_viewport_set_fluxcages_suppressed(
                            &viewport, 0) && valid;
                        free(tele);
                    }
                    group[0] = 0xfeu;
                    group[1] = 0xffu;
                }
                dungeon.thing_data_bases[15] = old_base;
                dungeon.thing_type_counts[15] = old_count;
            }
        }
        dungeon.raw_data[offsets[14]] = (uint8_t)(0xacu | (original[14] & 16u));
        dungeon.raw_data[offsets[1]] = 0u; /* foreground wall */
        if (valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) valid = 0;
        for (int p = 0; p < 16; ++p) dungeon.raw_data[offsets[p]] = original[p];
        free(field);
        runtime->party_x = saved_x; runtime->party_y = saved_y;
        if (!valid) { runtime->party_x = saved_x; runtime->party_y = saved_y; goto cleanup; }
        puts("CSB V2.2 D3 outer left teleporter/fluxcage: source zone and order exact foreground-wall=rejected");
    }
    {
        int level = runtime->current_level, height = dungeon.level_heights[level];
        int base = dungeon.level_offsets[level], offsets[16];
        int saved_x = runtime->party_x, saved_y = runtime->party_y;
        uint8_t original[16], palette[256][3] = {{0}};
        uint8_t *field = (uint8_t *)malloc(224u * 136u * 4u);
        const uint8_t *graphics = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_bytes : profile->media_graphics_bytes;
        size_t graphics_size = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_size : profile->media_graphics_size;
        int valid = field != NULL;
        if (!valid) goto cleanup;
        for (int i = 0; i < 16; ++i) {
            int x, y;
            if (!csb_v22_scene_cell_map_position(i, 4, 9, 3, &x, &y) ||
                x < 0 || y < 0 || x >= dungeon.level_widths[level] || y >= height) {
                free(field); goto cleanup;
            }
            offsets[i] = base + x * height + y;
            original[i] = dungeon.raw_data[offsets[i]];
        }
        runtime->party_x = 4;
        runtime->party_y = 9;
        memcpy(palette, initial_palette, 16u * 3u);
        for (int i = 0; i < 16; ++i) dungeon.raw_data[offsets[i]] = 0x20u;
        valid = csb_v22_gl_viewport_draw(&viewport, profile, runtime, initial_palette,
            view_projection, first, pixels, WIDTH * 4, &viewport_quads);
        const int targets[] = {9, 10, 14, 15};
        for (int i = 0; valid && i < 4; ++i) {
            int square = targets[i], depth = square < 14 ? 2 : 3;
            int side = square == 9 || square == 14 ? -1 : 1;
            dungeon.raw_data[offsets[square]] = 0xacu;
            valid = csb_v22_fmtowns_outer_field_fill(graphics, graphics_size,
                (const uint8_t (*)[3])palette, depth, 0, side,
                (int)((runtime->tick_count >> 1) & 1u),
                (int)(runtime->tick_count & 31u), field, 224u * 136u * 4u) &&
                csb_v22_gl_viewport_draw(&viewport, profile, runtime, initial_palette,
                    view_projection, second, pixels, WIDTH * 4, &viewport_quads);
            if (valid) for (int y = 0; y < HEIGHT; ++y)
                for (int x = 0; x < WIDTH; ++x) {
                    size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                (size_t)(x * 224 / WIDTH)) * 4u;
                    size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                    const uint8_t *expected = field[p + 3u] ? field + p : first + d;
                    if (memcmp(second + d, expected, 3u)) valid = 0;
                }
            dungeon.raw_data[offsets[square]] = 0x20u;
        }
        /* F0678/F0679 draw disjoint outer D2 zones in source order. */
        for (int side = 0; valid && side < 2; ++side) {
            dungeon.raw_data[offsets[9 + side]] = 0xacu;
            valid = csb_v22_fmtowns_outer_field_fill(graphics, graphics_size,
                (const uint8_t (*)[3])palette, 2, 0, side ? 1 : -1,
                (int)((runtime->tick_count >> 1) & 1u),
                (int)(runtime->tick_count & 31u), field, 224u * 136u * 4u);
            if (valid) for (int y = 0; y < HEIGHT; ++y)
                for (int x = 0; x < WIDTH; ++x) {
                    size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                (size_t)(x * 224 / WIDTH)) * 4u;
                    size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                    if (field[p + 3u]) memcpy(first + d, field + p, 3u);
                }
        }
        valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, second, pixels, WIDTH * 4,
            &viewport_quads);
        if (valid) for (int y = 0; y < HEIGHT; ++y)
            for (int x = 0; x < WIDTH; ++x) {
                size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                if (memcmp(second + d, first + d, 3u)) valid = 0;
            }
        /* F0676/F0677 compose the two outer D3 masks before nearer squares. */
        for (int i = 0; i < 16; ++i) dungeon.raw_data[offsets[i]] = 0x20u;
        valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, first, pixels, WIDTH * 4, &viewport_quads);
        for (int side = 0; valid && side < 2; ++side) {
            dungeon.raw_data[offsets[14 + side]] = 0xacu;
            valid = csb_v22_fmtowns_outer_field_fill(graphics, graphics_size,
                (const uint8_t (*)[3])palette, 3, 0, side ? 1 : -1,
                (int)((runtime->tick_count >> 1) & 1u),
                (int)((runtime->tick_count + (unsigned)side) & 31u), field, 224u * 136u * 4u);
            if (valid) for (int y = 0; y < HEIGHT; ++y)
                for (int x = 0; x < WIDTH; ++x) {
                    size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                (size_t)(x * 224 / WIDTH)) * 4u;
                    size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                    if (field[p + 3u]) memcpy(first + d, field + p, 3u);
                }
        }
        valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads);
        if (valid) for (int y = 0; y < HEIGHT; ++y)
            for (int x = 0; x < WIDTH; ++x) {
                size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                if (memcmp(second + d, first + d, 3u)) valid = 0;
            }
        dungeon.raw_data[offsets[1]] = 0u; /* nearer wall must reject */
        if (valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads))
            valid = 0;
        /* F0116/F0117/F0118 compose the three inner D3 masks before nearer squares. */
        for (int i = 0; i < 16; ++i) dungeon.raw_data[offsets[i]] = 0x20u;
        valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, first, pixels, WIDTH * 4, &viewport_quads);
        const int order[] = {12, 13, 11};
        for (int part = 0; valid && part < 3; ++part) {
            int square = order[part];
            int side = square == 11 ? 0 : square == 12 ? -1 : 1;
            dungeon.raw_data[offsets[square]] = 0xacu;
            valid = csb_v22_fmtowns_d3_field_fill(graphics, graphics_size,
                (const uint8_t (*)[3])palette, 0, side,
                (int)((runtime->tick_count >> 1) & 1u),
                (int)((runtime->tick_count + (unsigned)part) & 31u), field, 224u * 136u * 4u);
            if (valid) for (int y = 0; y < HEIGHT; ++y)
                for (int x = 0; x < WIDTH; ++x) {
                    size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                (size_t)(x * 224 / WIDTH)) * 4u;
                    size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                    if (field[p + 3u]) memcpy(first + d, field + p, 3u);
                }
        }
        valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads);
        if (valid) for (int y = 0; y < HEIGHT; ++y)
            for (int x = 0; x < WIDTH; ++x) {
                size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                if (memcmp(second + d, first + d, 3u)) valid = 0;
            }
        dungeon.raw_data[offsets[1]] = 0u; /* nearer wall must reject */
        if (valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads))
            valid = 0;
        /* F0128 draws F0676/F0677 before F0116/F0117/F0118.
         * Exercise both outer masks together with all three inner masks. */
        for (int i = 0; i < 16; ++i) dungeon.raw_data[offsets[i]] = 0x20u;
        valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, first, pixels, WIDTH * 4, &viewport_quads);
        for (int part = 0; valid && part < 5; ++part) {
            const int squares[] = {14, 15, 12, 13, 11};
            int square = squares[part];
            int side = square == 11 ? 0 : square == 12 || square == 14 ? -1 : 1;
            dungeon.raw_data[offsets[square]] = 0xacu;
            valid = part < 2
                ? csb_v22_fmtowns_outer_field_fill(graphics, graphics_size,
                    (const uint8_t (*)[3])palette, 3, 0, side,
                    (int)((runtime->tick_count >> 1) & 1u),
                    (int)((runtime->tick_count + (unsigned)part) & 31u), field, 224u * 136u * 4u)
                : csb_v22_fmtowns_d3_field_fill(graphics, graphics_size,
                    (const uint8_t (*)[3])palette, 0, side,
                    (int)((runtime->tick_count >> 1) & 1u),
                    (int)((runtime->tick_count + (unsigned)part) & 31u), field, 224u * 136u * 4u);
            if (valid) for (int y = 0; y < HEIGHT; ++y)
                for (int x = 0; x < WIDTH; ++x) {
                    size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                (size_t)(x * 224 / WIDTH)) * 4u;
                    size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                    if (field[p + 3u]) memcpy(first + d, field + p, 3u);
                }
        }
        valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads);
        if (valid) for (int y = 0; y < HEIGHT; ++y)
            for (int x = 0; x < WIDTH; ++x) {
                size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                if (memcmp(second + d, first + d, 3u)) valid = 0;
            }
        dungeon.raw_data[offsets[1]] = 0u;
        if (valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads))
            valid = 0;
        for (int i = 0; i < 16; ++i) dungeon.raw_data[offsets[i]] = original[i];
        runtime->party_x = saved_x;
        runtime->party_y = saved_y;
        free(field);
        if (!valid) goto cleanup;
        puts("CSB V2.2 D2/D3 teleporters: source masks, paired outer and mixed D3 fields exact; nearer wall rejected");
    }
    {
        /* F0124 draws D1C after F0676. Compare the field visibility to
         * the original F31 wall bitmap's C10 transparency, over the GL wall. */
        int level = runtime->current_level, height = dungeon.level_heights[level];
        int base = dungeon.level_offsets[level], offsets[16];
        int saved_x = runtime->party_x, saved_y = runtime->party_y;
        int saved_set = dungeon.map_wall_set[level], valid = 1, left, top;
        int saved_random = dungeon.map_random_wall_ornament_count[level];
        int heads[2] = {-1, -1}, old_size = dungeon.raw_size;
        int old_base = dungeon.thing_data_bases[15], old_count = dungeon.thing_type_counts[15];
        uint8_t saved_heads[2][2] = {{0}};
        uint8_t original[16], wall[160u * 111u], palette[256][3] = {{0}};
        uint8_t *field = (uint8_t *)malloc(224u * 136u * 4u);
        CSB_V1_FmtownsItemDecodeReceipt receipt;
        const uint8_t *graphics = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_bytes : profile->media_graphics_bytes;
        size_t graphics_size = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_size : profile->media_graphics_size;
        if (!field) goto cleanup;
        for (int i = 0; i < 16; ++i) {
            int x, y;
            if (!csb_v22_scene_cell_map_position(i, 4, 9, 3, &x, &y) ||
                x < 0 || y < 0 || x >= dungeon.level_widths[level] || y >= height) {
                free(field); goto cleanup;
            }
            offsets[i] = base + x * height + y;
            original[i] = dungeon.raw_data[offsets[i]];
            dungeon.raw_data[offsets[i]] = 0x20u;
        }
        runtime->party_x = 4; runtime->party_y = 9;
        dungeon.map_wall_set[level] = 0;
        dungeon.map_random_wall_ornament_count[level] = 0;
        dungeon.raw_data[offsets[3]] = 0u;
        memcpy(palette, initial_palette, 16u * 3u);
        valid = csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
            97u, wall, sizeof(wall), &receipt) &&
            receipt.width == 160 && receipt.height == 111 &&
            csb_v1_fmtowns_media720_floorpit_origin(graphics, graphics_size,
                97, 712, 160, 111, &left, &top) && left == 32 && top == 9;
        /* C15 records are installed only in the original dungeon's RAM. */
        for (int side = 0; valid && side < 2; ++side)
            dungeon.raw_data[offsets[14 + side]] = 0x30u;
        for (int side = 0; valid && side < 2; ++side) {
            int x, y, column = 0, index, col_offset;
            valid = csb_v22_scene_cell_map_position(14 + side, 4, 9, 3, &x, &y);
            if (!valid) break;
            for (int l = 0; l < level; ++l) column += dungeon.level_widths[l];
            col_offset = 44 + dungeon.level_count * 16 + (column + x) * 2;
            if (col_offset < 0 || col_offset + 2 > old_size) { valid = 0; break; }
            index = dungeon.raw_data[col_offset] | (dungeon.raw_data[col_offset + 1] << 8);
            for (int row = 0; row < y; ++row)
                if (dungeon.raw_data[base + x * height + row] & 0x10u) ++index;
            if (index < 0 || index >= dungeon.square_first_thing_count) { valid = 0; break; }
            heads[side] = dungeon.square_first_thing_base + index * 2;
            saved_heads[side][0] = dungeon.raw_data[heads[side]];
            saved_heads[side][1] = dungeon.raw_data[heads[side] + 1];
            dungeon.raw_data[heads[side]] = 0xfeu;
            dungeon.raw_data[heads[side] + 1] = 0xffu;
        }
        if (valid && old_count == 0) {
            uint8_t *expanded = (uint8_t *)realloc(dungeon.raw_data, (size_t)old_size + 4u);
            if (!expanded) valid = 0;
            else {
                dungeon.raw_data = expanded;
                dungeon.raw_size = old_size + 4;
                dungeon.thing_data_bases[15] = old_size;
                dungeon.thing_type_counts[15] = 1;
                expanded[old_size] = 0xfeu; expanded[old_size + 1] = 0xffu;
                expanded[old_size + 2] = 50u; expanded[old_size + 3] = 80u;
            }
        } else valid = 0;
        size_t hidden = 0, visible = 0;
        /* D2C is drawn between the outer field and D1C. Its source
         * rectangle is disjoint from the outer masks. */
        for (int both_walls = 0; valid && both_walls < 2; ++both_walls)
        for (int field_kind = 0; valid && field_kind < 2; ++field_kind)
        for (int side = 0; valid && side < 2; ++side) {
            size_t side_hidden = 0, side_visible = 0;
            dungeon.raw_data[offsets[6]] = both_walls ? 0u : 0x20u;
            dungeon.raw_data[offsets[14]] = field_kind ? 0x30u : 0x20u;
            dungeon.raw_data[offsets[15]] = field_kind ? 0x30u : 0x20u;
            for (int s = 0; s < 2; ++s) {
                dungeon.raw_data[heads[s]] = 0xfeu;
                dungeon.raw_data[heads[s] + 1] = 0xffu;
            }
            dungeon.raw_data[offsets[13]] = 0x20u;
            valid = csb_v22_gl_viewport_draw(&viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4, &viewport_quads);
            if (field_kind) {
                dungeon.raw_data[heads[side]] = 0u;
                dungeon.raw_data[heads[side] + 1] = 0x3cu;
            } else dungeon.raw_data[offsets[14 + side]] = 0xacu;
            valid = valid && csb_v22_fmtowns_outer_field_fill(
                graphics, graphics_size, (const uint8_t (*)[3])palette, 3, field_kind,
                side ? 1 : -1, (int)((runtime->tick_count >> 1) & 1u),
                (int)(runtime->tick_count & 31u), field, 224u * 136u * 4u);
            if (valid) for (int y = 0; y < 136; ++y)
                for (int x = 0; x < 224; ++x) {
                    size_t p = ((size_t)y * 224u + (size_t)x) * 4u;
                    if (!field[p + 3u]) continue;
                    if (x >= left && x < left + 160 && y >= top && y < top + 111 &&
                        wall[(y - top) * 160 + x - left] != 10u) {
                        ++side_hidden;
                        field[p + 3u] = 0;
                    } else ++side_visible;
                }
            if (valid) for (int y = 0; y < HEIGHT; ++y)
                for (int x = 0; x < WIDTH; ++x) {
                    size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                (size_t)(x * 224 / WIDTH)) * 4u;
                    size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                    if (field[p + 3u]) memcpy(first + d, field + p, 3u);
                }
            valid = valid && side_hidden > 0 && side_visible > 0 &&
                csb_v22_gl_viewport_draw(&viewport, profile, runtime, initial_palette,
                    view_projection, second, pixels, WIDTH * 4, &viewport_quads);
            if (valid) for (size_t p = 0; p < pixels; p += 4u)
                if (memcmp(first + p, second + p, 3u)) valid = 0;
            dungeon.raw_data[offsets[13]] = 0u; /* second wall unsupported */
            if (valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads))
                valid = 0;
            dungeon.raw_data[offsets[13]] = 0x20u;
            dungeon.map_random_wall_ornament_count[level] = 1;
            if (valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads))
                valid = 0;
            dungeon.map_random_wall_ornament_count[level] = 0;
            hidden += side_hidden;
            visible += side_visible;
        }
        for (int side = 0; side < 2; ++side) if (heads[side] >= 0) {
            dungeon.raw_data[heads[side]] = saved_heads[side][0];
            dungeon.raw_data[heads[side] + 1] = saved_heads[side][1];
        }
        dungeon.thing_data_bases[15] = old_base;
        dungeon.thing_type_counts[15] = old_count;
        for (int i = 0; i < 16; ++i) dungeon.raw_data[offsets[i]] = original[i];
        dungeon.map_wall_set[level] = saved_set;
        dungeon.map_random_wall_ornament_count[level] = saved_random;
        runtime->party_x = saved_x; runtime->party_y = saved_y;
        free(field);
        if (!valid) { fprintf(stderr, "D3 wall mask hidden=%zu visible=%zu\n", hidden, visible); goto cleanup; }
        printf("CSB V2.2 D3 outer teleporter/fluxcage behind D1C with/without D2C: source mask hidden=%zu visible=%zu extra-wall=rejected\n",
               hidden, visible);
    }
    {
        /* F0121 draws D2C after F0676/F0677. The source wall rectangle
         * is disjoint from both outer field masks. Verify the original
         * raster and compare the GL output to the unobstructed field. */
        int level = runtime->current_level, height = dungeon.level_heights[level];
        int base = dungeon.level_offsets[level], offsets[16];
        int saved_x = runtime->party_x, saved_y = runtime->party_y;
        int saved_set = dungeon.map_wall_set[level], valid = 1, left, top;
        int saved_random = dungeon.map_random_wall_ornament_count[level];
        int heads[2] = {-1, -1}, old_size = dungeon.raw_size;
        int old_base = dungeon.thing_data_bases[15], old_count = dungeon.thing_type_counts[15];
        uint8_t saved_heads[2][2] = {{0}};
        uint8_t original[16], wall[106u * 74u], palette[256][3] = {{0}};
        uint8_t *field = (uint8_t *)malloc(224u * 136u * 4u);
        CSB_V1_FmtownsItemDecodeReceipt receipt;
        const uint8_t *graphics = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_bytes : profile->media_graphics_bytes;
        size_t graphics_size = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_size : profile->media_graphics_size;
        if (!field) goto cleanup;
        for (int i = 0; i < 16; ++i) {
            int x, y;
            if (!csb_v22_scene_cell_map_position(i, 4, 9, 3, &x, &y) ||
                x < 0 || y < 0 || x >= dungeon.level_widths[level] || y >= height) {
                free(field); goto cleanup;
            }
            offsets[i] = base + x * height + y;
            original[i] = dungeon.raw_data[offsets[i]];
            dungeon.raw_data[offsets[i]] = 0x20u;
        }
        runtime->party_x = 4; runtime->party_y = 9;
        dungeon.map_wall_set[level] = 0;
        dungeon.map_random_wall_ornament_count[level] = 0;
        dungeon.raw_data[offsets[6]] = 0u;
        memcpy(palette, initial_palette, 16u * 3u);
        valid = csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
            102u, wall, sizeof(wall), &receipt) &&
            receipt.width == 106 && receipt.height == 74 &&
            csb_v1_fmtowns_media720_floorpit_origin(graphics, graphics_size,
                102, 709, 106, 74, &left, &top) && left == 59 && top == 19;
        /* C15 records are installed only in the original dungeon's RAM. */
        for (int side = 0; valid && side < 2; ++side)
            dungeon.raw_data[offsets[14 + side]] = 0x30u;
        for (int side = 0; valid && side < 2; ++side) {
            int x, y, column = 0, index, col_offset;
            valid = csb_v22_scene_cell_map_position(14 + side, 4, 9, 3, &x, &y);
            if (!valid) break;
            for (int l = 0; l < level; ++l) column += dungeon.level_widths[l];
            col_offset = 44 + dungeon.level_count * 16 + (column + x) * 2;
            if (col_offset < 0 || col_offset + 2 > old_size) { valid = 0; break; }
            index = dungeon.raw_data[col_offset] | (dungeon.raw_data[col_offset + 1] << 8);
            for (int row = 0; row < y; ++row)
                if (dungeon.raw_data[base + x * height + row] & 0x10u) ++index;
            if (index < 0 || index >= dungeon.square_first_thing_count) { valid = 0; break; }
            heads[side] = dungeon.square_first_thing_base + index * 2;
            saved_heads[side][0] = dungeon.raw_data[heads[side]];
            saved_heads[side][1] = dungeon.raw_data[heads[side] + 1];
            dungeon.raw_data[heads[side]] = 0xfeu;
            dungeon.raw_data[heads[side] + 1] = 0xffu;
        }
        if (valid && old_count == 0) {
            uint8_t *expanded = (uint8_t *)realloc(dungeon.raw_data, (size_t)old_size + 4u);
            if (!expanded) valid = 0;
            else {
                dungeon.raw_data = expanded;
                dungeon.raw_size = old_size + 4;
                dungeon.thing_data_bases[15] = old_size;
                dungeon.thing_type_counts[15] = 1;
                expanded[old_size] = 0xfeu; expanded[old_size + 1] = 0xffu;
                expanded[old_size + 2] = 50u; expanded[old_size + 3] = 80u;
            }
        } else valid = 0;
        size_t hidden = 0, visible = 0;
        for (int field_kind = 0; valid && field_kind < 2; ++field_kind)
        for (int side = 0; valid && side < 2; ++side) {
            size_t side_hidden = 0, side_visible = 0;
            dungeon.raw_data[offsets[14]] = field_kind ? 0x30u : 0x20u;
            dungeon.raw_data[offsets[15]] = field_kind ? 0x30u : 0x20u;
            for (int s = 0; s < 2; ++s) {
                dungeon.raw_data[heads[s]] = 0xfeu;
                dungeon.raw_data[heads[s] + 1] = 0xffu;
            }
            dungeon.raw_data[offsets[13]] = 0x20u;
            valid = csb_v22_gl_viewport_draw(&viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4, &viewport_quads);
            if (field_kind) {
                dungeon.raw_data[heads[side]] = 0u;
                dungeon.raw_data[heads[side] + 1] = 0x3cu;
            } else dungeon.raw_data[offsets[14 + side]] = 0xacu;
            valid = valid && csb_v22_fmtowns_outer_field_fill(
                graphics, graphics_size, (const uint8_t (*)[3])palette, 3, field_kind,
                side ? 1 : -1, (int)((runtime->tick_count >> 1) & 1u),
                (int)(runtime->tick_count & 31u), field, 224u * 136u * 4u);
            if (valid) for (int y = 0; y < 136; ++y)
                for (int x = 0; x < 224; ++x) {
                    size_t p = ((size_t)y * 224u + (size_t)x) * 4u;
                    if (!field[p + 3u]) continue;
                    if (x >= left && x < left + 106 && y >= top && y < top + 74 &&
                        wall[(y - top) * 106 + x - left] != 10u) {
                        ++side_hidden;
                        field[p + 3u] = 0;
                    } else ++side_visible;
                }
            if (valid) for (int y = 0; y < HEIGHT; ++y)
                for (int x = 0; x < WIDTH; ++x) {
                    size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                (size_t)(x * 224 / WIDTH)) * 4u;
                    size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                    if (field[p + 3u]) memcpy(first + d, field + p, 3u);
                }
            valid = valid && side_hidden == 0 && side_visible > 0 &&
                csb_v22_gl_viewport_draw(&viewport, profile, runtime, initial_palette,
                    view_projection, second, pixels, WIDTH * 4, &viewport_quads);
            if (valid) for (size_t p = 0; p < pixels; p += 4u)
                if (memcmp(first + p, second + p, 3u)) valid = 0;
            dungeon.raw_data[offsets[13]] = 0u; /* third wall unsupported */
            if (valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads))
                valid = 0;
            dungeon.raw_data[offsets[13]] = 0x20u;
            dungeon.map_random_wall_ornament_count[level] = 1;
            if (valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads))
                valid = 0;
            dungeon.map_random_wall_ornament_count[level] = 0;
            hidden += side_hidden;
            visible += side_visible;
        }
        /* F0121's opaque C709 wall also covers the center F0118 field.
         * Exercise both a solid wall and F0172's closed fake wall. */
        for (int fake = 0; valid && fake < 2; ++fake) {
            size_t covered = 0, uncovered = 0;
            dungeon.raw_data[offsets[14]] = 0x20u;
            dungeon.raw_data[offsets[15]] = 0x20u;
            dungeon.raw_data[offsets[6]] = fake ? 0xc8u : 0u;
            dungeon.raw_data[offsets[7]] = 0u;
            dungeon.raw_data[offsets[8]] = 0u;
            dungeon.raw_data[offsets[13]] = 0u;
            dungeon.raw_data[offsets[11]] = 0x20u;
            dungeon.map_random_wall_ornament_count[level] = 1;
            valid = csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, first, pixels, WIDTH * 4, &viewport_quads);
            dungeon.raw_data[offsets[11]] = 0xacu;
            valid = valid && csb_v22_fmtowns_d3_field_fill(
                graphics, graphics_size, (const uint8_t (*)[3])palette, 0, 0,
                (int)((runtime->tick_count >> 1) & 1u),
                (int)(runtime->tick_count & 31u), field, 224u * 136u * 4u);
            if (valid) for (int y = 0; y < 136; ++y)
                for (int x = 0; x < 224; ++x) {
                    size_t p = ((size_t)y * 224u + (size_t)x) * 4u;
                    if (!field[p + 3u]) continue;
                    if (x >= left && x < left + 106 && y >= top && y < top + 74)
                        ++covered;
                    else ++uncovered;
                }
            valid = valid && covered > 0 && uncovered == 0 &&
                csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads);
            if (valid) for (size_t p = 0; p < pixels; p += 4u)
                if (memcmp(first + p, second + p, 3u)) valid = 0;
            if (valid) {
                valid = csb_v22_gl_viewport_shared_output(&viewport, 1) &&
                    csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                        initial_palette, view_projection, NULL, 0, 0, &viewport_quads);
                if (!csb_v22_gl_viewport_shared_output(&viewport, 0)) valid = 0;
            }
            dungeon.raw_data[offsets[4]] = 0u;
            if (valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads))
                valid = 0;
            dungeon.raw_data[offsets[4]] = 0x20u;
            dungeon.raw_data[offsets[7]] = 0x20u;
            dungeon.raw_data[offsets[8]] = 0x20u;
            dungeon.raw_data[offsets[13]] = 0x20u;
        }
        for (int side = 0; side < 2; ++side) if (heads[side] >= 0) {
            dungeon.raw_data[heads[side]] = saved_heads[side][0];
            dungeon.raw_data[heads[side] + 1] = saved_heads[side][1];
        }
        dungeon.thing_data_bases[15] = old_base;
        dungeon.thing_type_counts[15] = old_count;
        for (int i = 0; i < 16; ++i) dungeon.raw_data[offsets[i]] = original[i];
        dungeon.map_wall_set[level] = saved_set;
        dungeon.map_random_wall_ornament_count[level] = saved_random;
        runtime->party_x = saved_x; runtime->party_y = saved_y;
        free(field);
        if (!valid) { fprintf(stderr, "D3 D2C wall mask hidden=%zu visible=%zu\n", hidden, visible); goto cleanup; }
        printf("CSB V2.2 D3 outer teleporter/fluxcage behind D2C: source wall overlap=%zu field pixels=%zu extra-wall=rejected\n",
               hidden, visible);
    }
    {
        /* DUNVIEW.C F0128 calls F0676 then F0677 for D3L2/R2.
         * Install two C15 fluxcages in original dungeon squares in memory.
         * Compare the GPU result to the original graphics masks in that order. */
        int level = runtime->current_level, height = dungeon.level_heights[level];
        int base = dungeon.level_offsets[level], offsets[16], heads[2] = {-1, -1};
        int saved_x = runtime->party_x, saved_y = runtime->party_y;
        int old_size = dungeon.raw_size, old_base = dungeon.thing_data_bases[15];
        int old_count = dungeon.thing_type_counts[15], valid = old_count == 0;
        uint8_t original[16], saved_heads[2][2] = {{0}};
        uint8_t palette[256][3] = {{0}};
        uint8_t *field = (uint8_t *)malloc(224u * 136u * 4u);
        const uint8_t *graphics = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_bytes : profile->media_graphics_bytes;
        size_t graphics_size = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_size : profile->media_graphics_size;
        if (!field || !valid) { free(field); goto cleanup; }
        for (int i = 0; i < 16; ++i) {
            int x, y;
            if (!csb_v22_scene_cell_map_position(i, 4, 9, 3, &x, &y) ||
                x < 0 || y < 0 || x >= dungeon.level_widths[level] || y >= height) {
                free(field); goto cleanup;
            }
            offsets[i] = base + x * height + y;
            original[i] = dungeon.raw_data[offsets[i]];
        }
        runtime->party_x = 4;
        runtime->party_y = 9;
        memcpy(palette, initial_palette, 16u * 3u);
        for (int i = 0; i < 16; ++i) dungeon.raw_data[offsets[i]] = 0x20u;
        valid = csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, first, pixels, WIDTH * 4, &viewport_quads);
        /* F0160/F0161: set both list bits before resolving either head,
         * since the two outer squares can share a map column. */
        dungeon.raw_data[offsets[14]] |= 0x10u;
        dungeon.raw_data[offsets[15]] |= 0x10u;
        for (int side = 0; valid && side < 2; ++side) {
            int x, y, column = 0, index, col_offset;
            valid = csb_v22_scene_cell_map_position(14 + side, 4, 9, 3, &x, &y);
            if (!valid) break;
            for (int l = 0; l < level; ++l) column += dungeon.level_widths[l];
            col_offset = 44 + dungeon.level_count * 16 + (column + x) * 2;
            if (col_offset < 0 || col_offset + 2 > old_size) { valid = 0; break; }
            index = dungeon.raw_data[col_offset] | (dungeon.raw_data[col_offset + 1] << 8);
            for (int row = 0; row < y; ++row)
                if (dungeon.raw_data[base + x * height + row] & 0x10u) ++index;
            if (index < 0 || index >= dungeon.square_first_thing_count) { valid = 0; break; }
            heads[side] = dungeon.square_first_thing_base + index * 2;
            saved_heads[side][0] = dungeon.raw_data[heads[side]];
            saved_heads[side][1] = dungeon.raw_data[heads[side] + 1];
            dungeon.raw_data[heads[side]] = (uint8_t)side;
            dungeon.raw_data[heads[side] + 1] = 0x3cu;
        }
        if (!valid) fprintf(stderr, "paired flux setup failed\n");
        if (valid) {
            uint8_t *expanded = (uint8_t *)realloc(dungeon.raw_data, (size_t)old_size + 8u);
            if (!expanded) valid = 0;
            else {
                dungeon.raw_data = expanded;
                dungeon.raw_size = old_size + 8;
                dungeon.thing_data_bases[15] = old_size;
                dungeon.thing_type_counts[15] = 2;
                for (int side = 0; side < 2; ++side) {
                    expanded[old_size + side * 4] = 0xfeu;
                    expanded[old_size + side * 4 + 1] = 0xffu;
                    expanded[old_size + side * 4 + 2] = 50u;
                    expanded[old_size + side * 4 + 3] = 80u;
                    valid = valid && csb_v22_fmtowns_outer_field_fill(
                        graphics, graphics_size, (const uint8_t (*)[3])palette,
                        3, 1, side ? 1 : -1,
                        (int)((runtime->tick_count >> 1) & 1u),
                        (int)((runtime->tick_count + (unsigned)side) & 31u),
                        field, 224u * 136u * 4u);
                    if (valid) for (int y = 0; y < HEIGHT; ++y)
                        for (int x = 0; x < WIDTH; ++x) {
                            size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                        (size_t)(x * 224 / WIDTH)) * 4u;
                            size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                            if (field[p + 3u]) memcpy(first + d, field + p, 3u);
                        }
                }
                if (!valid) fprintf(stderr, "paired flux fill failed\n");
                valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads);
                size_t mismatches = 0;
                if (valid) for (int y = 0; y < HEIGHT; ++y)
                    for (int x = 0; x < WIDTH; ++x) {
                        size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                        if (memcmp(second + d, first + d, 3u)) ++mismatches;
                    }
                if (mismatches) { fprintf(stderr, "paired flux mismatches=%zu\n", mismatches); valid = 0; }
                if (!valid) fprintf(stderr, "paired flux draw failed\n");
                dungeon.raw_data[offsets[1]] = 0u; /* nearer wall */
                if (valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads))
                    valid = 0;
            }
        }
        for (int side = 0; side < 2; ++side) if (heads[side] >= 0) {
            dungeon.raw_data[heads[side]] = saved_heads[side][0];
            dungeon.raw_data[heads[side] + 1] = saved_heads[side][1];
        }
        dungeon.thing_data_bases[15] = old_base;
        dungeon.thing_type_counts[15] = old_count;
        for (int i = 0; i < 16; ++i) dungeon.raw_data[offsets[i]] = original[i];
        runtime->party_x = saved_x;
        runtime->party_y = saved_y;
        free(field);
        if (!valid) goto cleanup;
        puts("CSB V2.2 D3 outer paired fluxcages: F0676/F0677 source order exact foreground-wall=rejected");
    }
    {
        /* DUNVIEW.C F0128 calls F0676 then F0677 for D3L2/R2
         * before F0116/F0117/F0118 for the three inner squares.
         * Install five C15 fluxcages in original dungeon squares in memory. */
        int level = runtime->current_level, height = dungeon.level_heights[level];
        int base = dungeon.level_offsets[level], offsets[16], heads[5] = {-1, -1, -1, -1, -1};
        const int squares[5] = {14, 15, 12, 13, 11};
        int saved_x = runtime->party_x, saved_y = runtime->party_y;
        int old_size = dungeon.raw_size, old_base = dungeon.thing_data_bases[15];
        int old_count = dungeon.thing_type_counts[15], valid = old_count == 0;
        uint8_t original[16], saved_heads[5][2] = {{0}};
        uint8_t palette[256][3] = {{0}};
        uint8_t *field = (uint8_t *)malloc(224u * 136u * 4u);
        const uint8_t *graphics = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_bytes : profile->media_graphics_bytes;
        size_t graphics_size = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_size : profile->media_graphics_size;
        if (!field || !valid) { free(field); goto cleanup; }
        for (int i = 0; i < 16; ++i) {
            int x, y;
            if (!csb_v22_scene_cell_map_position(i, 4, 9, 3, &x, &y) ||
                x < 0 || y < 0 || x >= dungeon.level_widths[level] || y >= height) {
                free(field); goto cleanup;
            }
            offsets[i] = base + x * height + y;
            original[i] = dungeon.raw_data[offsets[i]];
        }
        runtime->party_x = 4;
        runtime->party_y = 9;
        memcpy(palette, initial_palette, 16u * 3u);
        for (int i = 0; i < 16; ++i) dungeon.raw_data[offsets[i]] = 0x20u;
        valid = csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, first, pixels, WIDTH * 4, &viewport_quads);
        /* F0160/F0161: set all list bits before resolving any head,
         * since the two outer squares can share a map column. */
        for (int i = 0; i < 5; ++i) dungeon.raw_data[offsets[squares[i]]] |= 0x10u;
        for (int side = 0; valid && side < 5; ++side) {
            int x, y, column = 0, index, col_offset;
            valid = csb_v22_scene_cell_map_position(squares[side], 4, 9, 3, &x, &y);
            if (!valid) break;
            for (int l = 0; l < level; ++l) column += dungeon.level_widths[l];
            col_offset = 44 + dungeon.level_count * 16 + (column + x) * 2;
            if (col_offset < 0 || col_offset + 2 > old_size) { valid = 0; break; }
            index = dungeon.raw_data[col_offset] | (dungeon.raw_data[col_offset + 1] << 8);
            for (int row = 0; row < y; ++row)
                if (dungeon.raw_data[base + x * height + row] & 0x10u) ++index;
            if (index < 0 || index >= dungeon.square_first_thing_count) { valid = 0; break; }
            heads[side] = dungeon.square_first_thing_base + index * 2;
            saved_heads[side][0] = dungeon.raw_data[heads[side]];
            saved_heads[side][1] = dungeon.raw_data[heads[side] + 1];
            dungeon.raw_data[heads[side]] = (uint8_t)side;
            dungeon.raw_data[heads[side] + 1] = 0x3cu;
        }
        if (!valid) fprintf(stderr, "mixed flux setup failed\n");
        if (valid) {
            uint8_t *expanded = (uint8_t *)realloc(dungeon.raw_data, (size_t)old_size + 20u);
            if (!expanded) valid = 0;
            else {
                dungeon.raw_data = expanded;
                dungeon.raw_size = old_size + 20;
                dungeon.thing_data_bases[15] = old_size;
                dungeon.thing_type_counts[15] = 5;
                for (int side = 0; side < 5; ++side) {
                    expanded[old_size + side * 4] = 0xfeu;
                    expanded[old_size + side * 4 + 1] = 0xffu;
                    expanded[old_size + side * 4 + 2] = 50u;
                    expanded[old_size + side * 4 + 3] = 80u;
                    valid = valid && (side < 2
                        ? csb_v22_fmtowns_outer_field_fill(
                            graphics, graphics_size, (const uint8_t (*)[3])palette,
                            3, 1, side ? 1 : -1,
                            (int)((runtime->tick_count >> 1) & 1u),
                            (int)((runtime->tick_count + (unsigned)side) & 31u),
                            field, 224u * 136u * 4u)
                        : csb_v22_fmtowns_d3_field_fill(
                            graphics, graphics_size, (const uint8_t (*)[3])palette,
                            1, side == 2 ? -1 : side == 3 ? 1 : 0,
                            (int)((runtime->tick_count >> 1) & 1u),
                            (int)((runtime->tick_count + (unsigned)side) & 31u),
                            field, 224u * 136u * 4u));
                    if (valid) for (int y = 0; y < HEIGHT; ++y)
                        for (int x = 0; x < WIDTH; ++x) {
                            size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                        (size_t)(x * 224 / WIDTH)) * 4u;
                            size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                            if (field[p + 3u]) memcpy(first + d, field + p, 3u);
                        }
                }
                if (!valid) fprintf(stderr, "mixed flux fill failed\n");
                valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads);
                size_t mismatches = 0;
                if (valid) for (int y = 0; y < HEIGHT; ++y)
                    for (int x = 0; x < WIDTH; ++x) {
                        size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                        if (memcmp(second + d, first + d, 3u)) ++mismatches;
                    }
                if (mismatches) { fprintf(stderr, "mixed flux mismatches=%zu\n", mismatches); valid = 0; }
                if (!valid) fprintf(stderr, "mixed flux draw failed\n");
                dungeon.raw_data[offsets[1]] = 0u; /* nearer wall */
                if (valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads))
                    valid = 0;
                /* F0676 draws its C15 fluxcage before its teleporter;
                 * F0677 then draws the second teleporter. */
                for (int i = 0; i < 16; ++i) dungeon.raw_data[offsets[i]] = 0x20u;
                valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, first, pixels, WIDTH * 4, &viewport_quads);
                for (int side = 0; side < 5; ++side)
                    dungeon.raw_data[offsets[squares[side]]] |= 0x10u;
                dungeon.raw_data[offsets[14]] = 0xbcu;
                dungeon.raw_data[offsets[15]] = 0xbcu;
                for (int side = 1; side < 5; ++side) {
                    dungeon.raw_data[heads[side]] = 0xfeu;
                    dungeon.raw_data[heads[side] + 1] = 0xffu;
                }
                for (int part = 0; valid && part < 3; ++part) {
                    valid = csb_v22_fmtowns_outer_field_fill(
                        graphics, graphics_size, (const uint8_t (*)[3])palette,
                        3, part == 0, part == 2 ? 1 : -1,
                        (int)((runtime->tick_count >> 1) & 1u),
                        (int)((runtime->tick_count + (unsigned)part) & 31u),
                        field, 224u * 136u * 4u);
                    if (valid) for (int y = 0; y < HEIGHT; ++y)
                        for (int x = 0; x < WIDTH; ++x) {
                            size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                        (size_t)(x * 224 / WIDTH)) * 4u;
                            size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                            if (field[p + 3u]) memcpy(first + d, field + p, 3u);
                        }
                }
                valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads);
                if (valid) for (int y = 0; y < HEIGHT; ++y)
                    for (int x = 0; x < WIDTH; ++x) {
                        size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                        if (memcmp(second + d, first + d, 3u)) valid = 0;
                    }
                dungeon.raw_data[offsets[13]] = 0x10u; /* intervening wall */
                if (valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads))
                    valid = 0;
                /* An outer fluxcage precedes the inner left/right/center
                 * teleporters in F0128. Restore the corridor baseline first. */
                for (int i = 0; i < 16; ++i) dungeon.raw_data[offsets[i]] = 0x20u;
                valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, first, pixels, WIDTH * 4, &viewport_quads);
                for (int side = 0; side < 5; ++side)
                    dungeon.raw_data[offsets[squares[side]]] |= 0x10u;
                dungeon.raw_data[offsets[12]] = 0xbcu;
                dungeon.raw_data[offsets[13]] = 0xbcu;
                dungeon.raw_data[offsets[11]] = 0xbcu;
                for (int part = 0; valid && part < 4; ++part) {
                    valid = part == 0
                        ? csb_v22_fmtowns_outer_field_fill(
                            graphics, graphics_size, (const uint8_t (*)[3])palette,
                            3, 1, -1, (int)((runtime->tick_count >> 1) & 1u),
                            (int)(runtime->tick_count & 31u), field, 224u * 136u * 4u)
                        : csb_v22_fmtowns_d3_field_fill(
                            graphics, graphics_size, (const uint8_t (*)[3])palette,
                            0, part == 1 ? -1 : part == 2 ? 1 : 0,
                            (int)((runtime->tick_count >> 1) & 1u),
                            (int)((runtime->tick_count + (unsigned)part) & 31u),
                            field, 224u * 136u * 4u);
                    if (valid) for (int y = 0; y < HEIGHT; ++y)
                        for (int x = 0; x < WIDTH; ++x) {
                            size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                        (size_t)(x * 224 / WIDTH)) * 4u;
                            size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                            if (field[p + 3u]) memcpy(first + d, field + p, 3u);
                        }
                }
                valid = valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads);
                if (valid) for (int y = 0; y < HEIGHT; ++y)
                    for (int x = 0; x < WIDTH; ++x) {
                        size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                        if (memcmp(second + d, first + d, 3u)) valid = 0;
                    }
                dungeon.raw_data[offsets[10]] = 0u; /* intervening wall */
                if (valid && csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, second, pixels, WIDTH * 4, &viewport_quads))
                    valid = 0;
            }
        }
        for (int side = 0; side < 5; ++side) if (heads[side] >= 0) {
            dungeon.raw_data[heads[side]] = saved_heads[side][0];
            dungeon.raw_data[heads[side] + 1] = saved_heads[side][1];
        }
        dungeon.thing_data_bases[15] = old_base;
        dungeon.thing_type_counts[15] = old_count;
        for (int i = 0; i < 16; ++i) dungeon.raw_data[offsets[i]] = original[i];
        runtime->party_x = saved_x;
        runtime->party_y = saved_y;
        free(field);
        if (!valid) goto cleanup;
        puts("CSB V2.2 D3 outer/inner fluxcages: F0676/F0677/F0116-F0118 source order exact foreground-wall=rejected");
        puts("CSB V2.2 D3 mixed outer fields: flux then left/right teleporters exact intervening-wall=rejected");
        puts("CSB V2.2 D3 outer flux/inner teleporters: source order exact intervening-wall=rejected");
    }
    {
        int level = runtime->current_level;
        int height = dungeon.level_heights[level], base = dungeon.level_offsets[level];
        int offsets[6] = {base + 2 * height + 10, base + 2 * height + 11,
            base + 2 * height + 9, base + height + 10, base + height + 11,
            base + height + 9};
        uint8_t original[6], palette[256][3] = {{0}};
        uint8_t *field = (uint8_t *)malloc(224u * 136u * 4u * 3u);
        const uint8_t *graphics = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_bytes : profile->media_graphics_bytes;
        size_t graphics_size = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_size : profile->media_graphics_size;
        int valid = field != NULL;
        if (!valid) goto cleanup;
        for (int p = 0; p < 6; ++p) {
            if (offsets[p] < 0 || offsets[p] >= dungeon.raw_size) {
                free(field); goto cleanup;
            }
            original[p] = dungeon.raw_data[offsets[p]];
        }
        memcpy(palette, initial_palette, 16u * 3u);
        for (int p = 0; p < 6; ++p) dungeon.raw_data[offsets[p]] = 0x20u;
        valid = csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, first, pixels, WIDTH * 4,
            &viewport_quads);
        for (int side = -1; valid && side <= 1; side += 2) {
            int square = side < 0 ? 4 : 5;
            dungeon.raw_data[offsets[square]] = 0xacu;
            valid = csb_v22_fmtowns_teleporter_d1_side_fill(
                graphics, graphics_size, (const uint8_t (*)[3])palette, side,
                (int)((runtime->tick_count >> 1) & 1u),
                (int)(runtime->tick_count & 31u), field, 224u * 136u * 4u) &&
                csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, second, pixels, WIDTH * 4,
                    &viewport_quads);
            if (valid) for (int y = 0; y < HEIGHT; ++y)
                for (int x = 0; x < WIDTH; ++x) {
                    size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                (size_t)(x * 224 / WIDTH)) * 4u;
                    size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                    const uint8_t *expected = field[p + 3u] ? field + p : first + d;
                    if (memcmp(second + d, expected, 3u)) valid = 0;
                }
            dungeon.raw_data[offsets[square]] = 0x20u;
        }
        if (valid) {
            const size_t layer = 224u * 136u * 4u;
            dungeon.raw_data[offsets[3]] = 0xacu;
            dungeon.raw_data[offsets[4]] = 0xacu;
            dungeon.raw_data[offsets[5]] = 0xacu;
            valid = csb_v22_fmtowns_teleporter_d1_side_fill(
                graphics, graphics_size, (const uint8_t (*)[3])palette, -1,
                (int)((runtime->tick_count >> 1) & 1u),
                (int)(runtime->tick_count & 31u), field, layer) &&
                csb_v22_fmtowns_teleporter_d1_side_fill(
                graphics, graphics_size, (const uint8_t (*)[3])palette, 1,
                (int)((runtime->tick_count >> 1) & 1u),
                (int)((runtime->tick_count + 1u) & 31u), field + layer, layer) &&
                csb_v22_fmtowns_teleporter_d1c_fill(
                graphics, graphics_size, (const uint8_t (*)[3])palette,
                (int)((runtime->tick_count >> 1) & 1u),
                (int)(runtime->tick_count & 31u), field + 2u * layer, layer) &&
                csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, second, pixels, WIDTH * 4,
                    &viewport_quads);
            if (valid) for (int y = 0; y < HEIGHT; ++y)
                for (int x = 0; x < WIDTH; ++x) {
                    size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                (size_t)(x * 224 / WIDTH)) * 4u;
                    size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                    const uint8_t *expected = field[2u * layer + p + 3u] ?
                        field + 2u * layer + p : field[layer + p + 3u] ?
                        field + layer + p : field[p + 3u] ? field + p : first + d;
                    if (memcmp(second + d, expected, 3u)) valid = 0;
                }
        }
        for (int p = 0; p < 6; ++p) dungeon.raw_data[offsets[p]] = original[p];
        free(field);
        if (!valid) goto cleanup;
        puts("CSB V2.2 D1 side teleporter: source masks and mirror exact");
    }
    {
        int level = runtime->current_level;
        int height = dungeon.level_heights[level], base = dungeon.level_offsets[level];
        int offsets[6] = {base + 2 * height + 9, base + 2 * height + 10,
            base + 2 * height + 8, base + height + 9, base + height + 10,
            base + height + 8};
        uint8_t original[6], palette[256][3] = {{0}};
        uint8_t *field = (uint8_t *)malloc(224u * 136u * 4u * 4u);
        const uint8_t *graphics = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_bytes : profile->media_graphics_bytes;
        size_t graphics_size = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_size : profile->media_graphics_size;
        int valid = field != NULL, old_size = dungeon.raw_size;
        int old_base = dungeon.thing_data_bases[15], old_count = dungeon.thing_type_counts[15];
        uint8_t *group = NULL, *expanded = NULL;
        if (!valid) goto cleanup;
        for (int p = 0; p < 6; ++p) {
            if (offsets[p] < 0 || offsets[p] >= dungeon.raw_size) {
                free(field); goto cleanup;
            }
            original[p] = dungeon.raw_data[offsets[p]];
        }
        memcpy(palette, initial_palette, 16u * 3u);
        runtime->party_y = runtime->party_state.PartyMapY = 9;
        for (int p = 0; p < 6; ++p)
            dungeon.raw_data[offsets[p]] = (uint8_t)(0x20u | (p == 4 ? original[p] & 16u : 0));
        valid = csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, first, pixels, WIDTH * 4,
            &viewport_quads) && old_count == 0 &&
            (expanded = (uint8_t *)realloc(dungeon.raw_data, (size_t)old_size + 4u));
        if (expanded) {
            dungeon.raw_data = expanded;
            dungeon.raw_size = old_size + 4;
            dungeon.thing_data_bases[15] = old_size;
            dungeon.thing_type_counts[15] = 1;
            group = (uint8_t *)csb_v1_dungeon_get_thing_record(
                &dungeon, 0x1003u, NULL, NULL, NULL);
            valid = group && group[0] == 0xfeu && group[1] == 0xffu;
            if (valid) {
                expanded[old_size] = 0xfeu;
                expanded[old_size + 1] = 0xffu;
                expanded[old_size + 2] = 50u;
                expanded[old_size + 3] = 80u;
                group[0] = 0;
                group[1] = 0x3cu;
                dungeon.raw_data[offsets[4]] |= 0x80u | 0x0cu;
                valid = csb_v22_fmtowns_fluxcage_d1_side_fill(
                    graphics, graphics_size, (const uint8_t (*)[3])palette, -1,
                    (int)((runtime->tick_count >> 1) & 1u),
                    (int)(runtime->tick_count & 31u), field, 224u * 136u * 4u) &&
                    csb_v22_fmtowns_teleporter_d1_side_fill(
                        graphics, graphics_size, (const uint8_t (*)[3])palette, -1,
                        (int)((runtime->tick_count >> 1) & 1u),
                        (int)((runtime->tick_count + 1u) & 31u),
                        field + 224u * 136u * 4u, 224u * 136u * 4u) &&
                    csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                        initial_palette, view_projection, second, pixels, WIDTH * 4,
                        &viewport_quads);
                if (valid) for (int y = 0; y < HEIGHT; ++y)
                    for (int x = 0; x < WIDTH; ++x) {
                        size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                    (size_t)(x * 224 / WIDTH)) * 4u;
                        size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                        const uint8_t *tele = field + 224u * 136u * 4u;
                        const uint8_t *expected = tele[p + 3u] ? tele + p :
                            field[p + 3u] ? field + p : first + d;
                        if (memcmp(second + d, expected, 3u)) valid = 0;
                    }
                if (valid) {
                    const size_t layer = 224u * 136u * 4u;
                    dungeon.raw_data[offsets[5]] = 0xacu;
                    dungeon.raw_data[offsets[3]] = 0xacu;
                    valid = csb_v22_fmtowns_teleporter_d1_side_fill(
                        graphics, graphics_size, (const uint8_t (*)[3])palette, 1,
                        (int)((runtime->tick_count >> 1) & 1u),
                        (int)((runtime->tick_count + 2u) & 31u), field + 2u * layer, layer) &&
                        csb_v22_fmtowns_teleporter_d1c_fill(
                        graphics, graphics_size, (const uint8_t (*)[3])palette,
                        (int)((runtime->tick_count >> 1) & 1u),
                        (int)(runtime->tick_count & 31u), field + 3u * layer, layer) &&
                        csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                            initial_palette, view_projection, second, pixels, WIDTH * 4,
                            &viewport_quads);
                    if (valid) for (int y = 0; y < HEIGHT; ++y)
                        for (int x = 0; x < WIDTH; ++x) {
                            size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                        (size_t)(x * 224 / WIDTH)) * 4u;
                            size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                            const uint8_t *expected = field[3u * layer + p + 3u] ?
                                field + 3u * layer + p : field[2u * layer + p + 3u] ?
                                field + 2u * layer + p : field[layer + p + 3u] ?
                                field + layer + p : field[p + 3u] ? field + p : first + d;
                            if (memcmp(second + d, expected, 3u)) valid = 0;
                        }
                }
                group[0] = 0xfeu;
                group[1] = 0xffu;
            }
            dungeon.thing_data_bases[15] = old_base;
            dungeon.thing_type_counts[15] = old_count;
        }
        for (int p = 0; p < 6; ++p) dungeon.raw_data[offsets[p]] = original[p];
        runtime->party_y = runtime->party_state.PartyMapY = 10;
        free(field);
        if (!valid) goto cleanup;
        puts("CSB V2.2 D1 side fluxcage/teleporter: masked source order exact");
    }
    {
        int level = runtime->current_level;
        int height = dungeon.level_heights[level], base = dungeon.level_offsets[level];
        int offsets[3] = {base + height + 9, base + height + 10, base + height + 8};
        uint8_t original[3], palette[256][3] = {{0}};
        uint8_t *fields = (uint8_t *)malloc(224u * 136u * 8u);
        const uint8_t *graphics = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_bytes : profile->media_graphics_bytes;
        size_t graphics_size = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_size : profile->media_graphics_size;
        int valid = fields != NULL, old_size = dungeon.raw_size;
        int old_base = dungeon.thing_data_bases[15], old_count = dungeon.thing_type_counts[15];
        uint8_t *group = NULL, *expanded = NULL;
        if (!valid) goto cleanup;
        for (int p = 0; p < 3; ++p) {
            if (offsets[p] < 0 || offsets[p] >= dungeon.raw_size) {
                free(fields); goto cleanup;
            }
            original[p] = dungeon.raw_data[offsets[p]];
        }
        memcpy(palette, initial_palette, 16u * 3u);
        runtime->party_x = runtime->party_state.PartyMapX = 1;
        runtime->party_y = runtime->party_state.PartyMapY = 9;
        for (int p = 0; p < 3; ++p)
            dungeon.raw_data[offsets[p]] = (uint8_t)(0x20u | (p == 1 ? original[p] & 16u : 0));
        valid = csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, first, pixels, WIDTH * 4,
            &viewport_quads) && old_count == 0 &&
            (expanded = (uint8_t *)realloc(dungeon.raw_data, (size_t)old_size + 4u));
        if (expanded) {
            dungeon.raw_data = expanded;
            dungeon.raw_size = old_size + 4;
            dungeon.thing_data_bases[15] = old_size;
            dungeon.thing_type_counts[15] = 1;
            group = (uint8_t *)csb_v1_dungeon_get_thing_record(
                &dungeon, 0x1003u, NULL, NULL, NULL);
            valid = group && group[0] == 0xfeu && group[1] == 0xffu;
            if (valid) {
                expanded[old_size] = 0xfeu;
                expanded[old_size + 1] = 0xffu;
                expanded[old_size + 2] = 50u;
                expanded[old_size + 3] = 80u;
                group[0] = 0;
                group[1] = 0x3cu;
                dungeon.raw_data[offsets[1]] |= 0x80u | 0x0cu;
                valid = csb_v22_fmtowns_fluxcage_d0_side_fill(
                    graphics, graphics_size, (const uint8_t (*)[3])palette, -1,
                    (int)((runtime->tick_count >> 1) & 1u),
                    (int)(runtime->tick_count & 31u), fields, 224u * 136u * 4u) &&
                    csb_v22_fmtowns_teleporter_d0_side_fill(
                        graphics, graphics_size, (const uint8_t (*)[3])palette, -1,
                        (int)((runtime->tick_count >> 1) & 1u),
                        (int)((runtime->tick_count + 1u) & 31u),
                        fields + 224u * 136u * 4u, 224u * 136u * 4u) &&
                    csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                        initial_palette, view_projection, second, pixels, WIDTH * 4,
                        &viewport_quads);
                if (valid) for (int y = 0; y < HEIGHT; ++y)
                    for (int x = 0; x < WIDTH; ++x) {
                        size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                    (size_t)(x * 224 / WIDTH)) * 4u;
                        size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                        const uint8_t *tele = fields + 224u * 136u * 4u;
                        const uint8_t *expected = tele[p + 3u] ? tele + p :
                            fields[p + 3u] ? fields + p : first + d;
                        if (memcmp(second + d, expected, 3u)) valid = 0;
                    }
                group[0] = 0xfeu;
                group[1] = 0xffu;
            }
            dungeon.thing_data_bases[15] = old_base;
            dungeon.thing_type_counts[15] = old_count;
        }
        for (int p = 0; p < 3; ++p) dungeon.raw_data[offsets[p]] = original[p];
        runtime->party_x = runtime->party_state.PartyMapX = 2;
        runtime->party_y = runtime->party_state.PartyMapY = 10;
        free(fields);
        if (!valid) goto cleanup;
        puts("CSB V2.2 D0 side fluxcage/teleporter: masked source order exact");
    }
    {
        CSB_V22_SceneSnapshot snapshot;
        int offsets[3];
        uint8_t original[3], palette[256][3] = {{0}};
        const size_t layer = 224u * 136u * 4u;
        uint8_t *fields = (uint8_t *)malloc(layer * 3u);
        const uint8_t *graphics = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_bytes : profile->media_graphics_bytes;
        size_t graphics_size = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_size : profile->media_graphics_size;
        int level = runtime->current_level, valid = fields != NULL;
        if (!valid || !csb_v22_scene_snapshot_build(square, &dungeon, level,
                runtime->party_x, runtime->party_y, runtime->party_dir, &snapshot)) {
            free(fields); goto cleanup;
        }
        for (int i = 0; i < 3; ++i) {
            offsets[i] = dungeon.level_offsets[level] +
                snapshot.cells[i].map_x * dungeon.level_heights[level] +
                snapshot.cells[i].map_y;
            if (offsets[i] < 0 || offsets[i] >= dungeon.raw_size) {
                free(fields); goto cleanup;
            }
            original[i] = dungeon.raw_data[offsets[i]];
        }
        memcpy(palette, initial_palette, 16u * 3u);
        for (int i = 0; i < 3; ++i) dungeon.raw_data[offsets[i]] = 0x20u;
        valid = csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, first, pixels, WIDTH * 4,
            &viewport_quads);
        for (int i = 0; i < 3; ++i) dungeon.raw_data[offsets[i]] = 0xacu;
        valid = valid && csb_v22_fmtowns_teleporter_d0_side_fill(
            graphics, graphics_size, (const uint8_t (*)[3])palette, -1,
            (int)((runtime->tick_count >> 1) & 1u),
            (int)(runtime->tick_count & 31u), fields, layer) &&
            csb_v22_fmtowns_teleporter_d0_side_fill(
            graphics, graphics_size, (const uint8_t (*)[3])palette, 1,
            (int)((runtime->tick_count >> 1) & 1u),
            (int)((runtime->tick_count + 1u) & 31u), fields + layer, layer) &&
            csb_v22_fmtowns_teleporter_fill(
            graphics, graphics_size, (const uint8_t (*)[3])palette,
            (int)((runtime->tick_count >> 1) & 1u),
            (int)((runtime->tick_count + 1u) & 31u), fields + 2u * layer, layer) &&
            csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, second, pixels, WIDTH * 4,
                &viewport_quads);
        if (valid) for (int y = 0; y < HEIGHT; ++y)
            for (int x = 0; x < WIDTH; ++x) {
                size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                            (size_t)(x * 224 / WIDTH)) * 4u;
                size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                const uint8_t *expected = fields[2u * layer + p + 3u] ?
                    fields + 2u * layer + p : fields[layer + p + 3u] ?
                    fields + layer + p : fields[p + 3u] ? fields + p : first + d;
                if (memcmp(second + d, expected, 3u)) valid = 0;
            }
        for (int i = 0; i < 3; ++i) dungeon.raw_data[offsets[i]] = original[i];
        free(fields);
        if (!valid) goto cleanup;
        puts("CSB V2.2 D0 paired side and center fields: source masks exact");
    }
    {
        int level = runtime->current_level;
        int height = dungeon.level_heights[level], base = dungeon.level_offsets[level];
        int offsets[3] = {base + height + 11, base + height + 12, base + height + 10};
        uint8_t original[3], palette[256][3] = {{0}};
        uint8_t *fields = (uint8_t *)malloc(224u * 136u * 8u);
        const uint8_t *graphics = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_bytes : profile->media_graphics_bytes;
        size_t graphics_size = profile->fmtowns_graphics_bytes
            ? profile->fmtowns_graphics_size : profile->media_graphics_size;
        int valid = fields != NULL, old_size = dungeon.raw_size;
        int old_base = dungeon.thing_data_bases[15], old_count = dungeon.thing_type_counts[15];
        uint8_t *group = NULL, *expanded = NULL;
        if (!valid) goto cleanup;
        for (int p = 0; p < 3; ++p) {
            if (offsets[p] < 0 || offsets[p] >= dungeon.raw_size) {
                free(fields); goto cleanup;
            }
            original[p] = dungeon.raw_data[offsets[p]];
        }
        memcpy(palette, initial_palette, 16u * 3u);
        runtime->party_x = runtime->party_state.PartyMapX = 1;
        runtime->party_y = runtime->party_state.PartyMapY = 11;
        for (int p = 0; p < 3; ++p)
            dungeon.raw_data[offsets[p]] = (uint8_t)(0x20u | (p == 2 ? original[p] & 16u : 0));
        valid = csb_v22_gl_viewport_draw(&viewport, profile, runtime,
            initial_palette, view_projection, first, pixels, WIDTH * 4,
            &viewport_quads) && old_count == 0 &&
            (expanded = (uint8_t *)realloc(dungeon.raw_data, (size_t)old_size + 4u));
        if (expanded) {
            dungeon.raw_data = expanded;
            dungeon.raw_size = old_size + 4;
            dungeon.thing_data_bases[15] = old_size;
            dungeon.thing_type_counts[15] = 1;
            group = (uint8_t *)csb_v1_dungeon_get_thing_record(
                &dungeon, 0x1003u, NULL, NULL, NULL);
            valid = group && group[0] == 0xfeu && group[1] == 0xffu;
            if (valid) {
                expanded[old_size] = 0xfeu;
                expanded[old_size + 1] = 0xffu;
                expanded[old_size + 2] = 50u;
                expanded[old_size + 3] = 80u;
                group[0] = 0;
                group[1] = 0x3cu;
                dungeon.raw_data[offsets[2]] |= 0x80u | 0x0cu;
                valid = csb_v22_fmtowns_fluxcage_d0_side_fill(
                    graphics, graphics_size, (const uint8_t (*)[3])palette, 1,
                    (int)((runtime->tick_count >> 1) & 1u),
                    (int)(runtime->tick_count & 31u), fields, 224u * 136u * 4u) &&
                    csb_v22_fmtowns_teleporter_d0_side_fill(
                        graphics, graphics_size, (const uint8_t (*)[3])palette, 1,
                        (int)((runtime->tick_count >> 1) & 1u),
                        (int)((runtime->tick_count + 1u) & 31u),
                        fields + 224u * 136u * 4u, 224u * 136u * 4u) &&
                    csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                        initial_palette, view_projection, second, pixels, WIDTH * 4,
                        &viewport_quads);
                if (valid) for (int y = 0; y < HEIGHT; ++y)
                    for (int x = 0; x < WIDTH; ++x) {
                        size_t p = ((size_t)(y * 136 / HEIGHT) * 224u +
                                    (size_t)(x * 224 / WIDTH)) * 4u;
                        size_t d = ((size_t)y * WIDTH + (size_t)x) * 4u;
                        const uint8_t *tele = fields + 224u * 136u * 4u;
                        const uint8_t *expected = tele[p + 3u] ? tele + p :
                            fields[p + 3u] ? fields + p : first + d;
                        if (memcmp(second + d, expected, 3u)) valid = 0;
                    }
                group[0] = 0xfeu;
                group[1] = 0xffu;
            }
            dungeon.thing_data_bases[15] = old_base;
            dungeon.thing_type_counts[15] = old_count;
        }
        for (int p = 0; p < 3; ++p) dungeon.raw_data[offsets[p]] = original[p];
        runtime->party_x = runtime->party_state.PartyMapX = 2;
        runtime->party_y = runtime->party_state.PartyMapY = 10;
        free(fields);
        if (!valid) goto cleanup;
        puts("CSB V2.2 D0 right fluxcage/teleporter: masked source order exact");
    }
    {
        uint8_t *expanded, *group_record;
        int old_size = dungeon.raw_size;
        int old_base = dungeon.thing_data_bases[14];
        int old_count = dungeon.thing_type_counts[14];
        uint8_t old_next[2];
        size_t low_energy_changed = 0;
        size_t lightning_changed[3] = {0, 0, 0};
        size_t other_changed[5] = {0, 0, 0, 0, 0};
        static const uint8_t other_slots[5] = {
            0x81u, 0x83u, 0x84u, 0x86u, 0x87u
        };
        int sample;
        if (old_count != 0 || old_size < 1 || old_size > 16000000 ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads) ||
            !(expanded = (uint8_t *)realloc(
                  dungeon.raw_data, (size_t)old_size + 8u))) goto cleanup;
        dungeon.raw_data = expanded;
        dungeon.raw_size = old_size + 8;
        dungeon.thing_data_bases[14] = old_size;
        dungeon.thing_type_counts[14] = 1;
        group_record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x1003u, NULL, NULL, NULL);
        if (!group_record || group_record[0] != 0xfeu ||
            group_record[1] != 0xffu) goto cleanup;
        old_next[0] = group_record[0];
        old_next[1] = group_record[1];
        expanded[old_size] = 0xfeu;
        expanded[old_size + 1] = 0xffu;
        expanded[old_size + 2] = 0x80u;
        expanded[old_size + 3] = 0xffu;
        expanded[old_size + 4] = 0xffu;
        expanded[old_size + 5] = 80u;
        expanded[old_size + 6] = 0x34u;
        expanded[old_size + 7] = 0x12u;
        group_record[0] = 0x00u;
        group_record[1] = 0x78u; /* C14 at cell 1, clear of the group */
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            fireball_viewport_changed +=
                memcmp(saved + i, second + i, 3u) != 0;
        if (!write_capture(
                getenv("FIRESTAFF_CSB_V22_FIREBALL_CAPTURE"),
                second)) goto cleanup;
        expanded[old_size + 4] = 42u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            low_energy_changed +=
                memcmp(saved + i, second + i, 3u) != 0;
        for (sample = 0; sample < 5; ++sample) {
            expanded[old_size + 2] = other_slots[sample];
            expanded[old_size + 4] = 0xffu;
            if (!csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, initial_palette,
                    view_projection, second, pixels, WIDTH * 4,
                    &viewport_quads)) goto cleanup;
            for (i = 0; i < pixels; i += 4u)
                other_changed[sample] +=
                    memcmp(saved + i, second + i, 3u) != 0;
        }
        expanded[old_size + 2] = 0x82u; /* rotating lightning needs direction */
        expanded[old_size + 4] = 0xffu;
        if (csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        {
            struct DM1_EventQueue_V1 *queue = &runtime->timeline_queue;
            struct DM1_Event_V1 old_event, *event;
            uint16_t old_timeline;
            int old_event_count = queue->eventCount;
            int old_first_unused = queue->firstUnusedIndex;
            int event_index = old_first_unused;
            int projectile_index = -1;
            int variant;
            if (old_event_count < 0 ||
                old_event_count >= DM1_EVENT_MAX_COUNT ||
                event_index < 0 || event_index >= DM1_EVENT_MAX_COUNT ||
                !csb_v22_scene_snapshot_build(
                    square, &dungeon, runtime->current_level,
                    runtime->party_x, runtime->party_y,
                    runtime->party_dir, &active_snapshot) ||
                !csb_v22_scene_things_collect_pc34(
                    &dungeon, &active_snapshot, &active_things))
                goto cleanup;
            for (i = 0; i < (size_t)active_things.count; ++i)
                if (active_things.items[i].handle == 0x7800u) {
                    projectile_index = (int)i;
                    break;
                }
            if (projectile_index < 0) goto cleanup;
            old_event = queue->events[event_index];
            old_timeline = queue->timeline[old_event_count];
            event = &queue->events[event_index];
            memset(event, 0, sizeof(*event));
            event->type = DM1_EVENT_MOVE_PROJECTILE;
            event->map_time = (uint32_t)runtime->current_level << 24;
            event->b_mapX = 0x00u;
            event->b_mapY = 0x78u;
            event->c_cell = (uint8_t)(
                (active_things.items[projectile_index].map_x & 31) |
                ((active_things.items[projectile_index].map_y & 7) << 5));
            queue->timeline[old_event_count] = (uint16_t)event_index;
            queue->eventCount = old_event_count + 1;
            queue->firstUnusedIndex = event_index + 1;
            expanded[old_size + 6] = (uint8_t)event_index;
            expanded[old_size + 7] = (uint8_t)(event_index >> 8);
            for (variant = 0; variant < 3; ++variant) {
                int direction = variant == 0 ? runtime->party_dir :
                    (runtime->party_dir + (variant == 1 ? 1 : 3)) & 3;
                event->c_effect = (uint8_t)(
                    ((active_things.items[projectile_index].map_y >> 3) & 3) |
                    (direction << 2));
                if (!csb_v22_gl_viewport_draw(
                        &viewport, profile, runtime, initial_palette,
                        view_projection, second, pixels, WIDTH * 4,
                        &viewport_quads)) goto cleanup;
                if (variant == 1 && !write_capture(
                        getenv("FIRESTAFF_CSB_V22_LIGHTNING_CAPTURE"),
                        second)) goto cleanup;
                for (i = 0; i < pixels; i += 4u)
                    lightning_changed[variant] +=
                        memcmp(saved + i, second + i, 3u) != 0;
            }
            queue->events[event_index] = old_event;
            queue->timeline[old_event_count] = old_timeline;
            queue->eventCount = old_event_count;
            queue->firstUnusedIndex = old_first_unused;
            expanded[old_size + 6] = 0x34u;
            expanded[old_size + 7] = 0x12u;
        }
        group_record[0] = old_next[0];
        group_record[1] = old_next[1];
        dungeon.thing_type_counts[14] = old_count;
        dungeon.thing_data_bases[14] = old_base;
        if (fireball_viewport_changed < 50u ||
            low_energy_changed >= fireball_viewport_changed ||
            other_changed[0] < 20u || other_changed[1] < 20u ||
            other_changed[2] < 20u || other_changed[3] < 20u ||
            other_changed[4] < 20u ||
            other_changed[1] != other_changed[2] ||
            other_changed[3] != other_changed[4] ||
            lightning_changed[0] < 20u ||
            lightning_changed[1] < 20u ||
            lightning_changed[2] < 20u ||
            lightning_changed[0] == lightning_changed[1] ||
            lightning_changed[1] == lightning_changed[2] ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(saved, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 F31 source projectile viewport: fireball=%zu low=%zu slime=%zu default=%zu poison=%zu lightning=%zu/%zu/%zu missing-event=rejected restored=yes\n",
               fireball_viewport_changed, low_energy_changed,
               other_changed[0], other_changed[1], other_changed[3],
               lightning_changed[0], lightning_changed[1],
               lightning_changed[2]);
    }
    {
        int old_size = dungeon.raw_size;
        int old_base14 = dungeon.thing_data_bases[14];
        int old_base8 = dungeon.thing_data_bases[8];
        int old_count14 = dungeon.thing_type_counts[14];
        int old_count8 = dungeon.thing_type_counts[8];
        uint8_t *expanded, *group;
        uint8_t next[2];
        size_t changed = 0;
        /* The G614 stride occludes a potion in cell zero. Place both
         * Mummies on the left of the west-facing staged flight lane
         * (absolute cells 3 and 2, F0115:4830) and refresh its baseline. */
        CSB_V1_RuntimeActiveGroupState *mummies = &runtime->active_group_state[0];
        if (mummies->group_thing != 0x1003u || runtime->party_dir != 3) goto cleanup;
        uint8_t old_cells = mummies->cells;
        mummies->cells = 3u | (2u << 2);
        if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, saved, pixels,
                WIDTH * 4, &viewport_quads)) goto cleanup;
        if (!(expanded = realloc(dungeon.raw_data, (size_t)old_size + 12u)))
            goto cleanup;
        dungeon.raw_data = expanded;
        dungeon.raw_size = old_size + 12;
        dungeon.thing_data_bases[14] = old_size;
        dungeon.thing_type_counts[14] = 1;
        dungeon.thing_data_bases[8] = old_size + 8;
        dungeon.thing_type_counts[8] = 1;
        group = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x1003u, NULL, NULL, NULL);
        if (!group || group[0] != 0xfeu || group[1] != 0xffu) goto cleanup;
        next[0] = group[0]; next[1] = group[1];
        memset(expanded + old_size, 0, 12u);
        expanded[old_size] = 0xfeu;
        expanded[old_size + 1] = 0xffu;
        expanded[old_size + 2] = 0x00u;
        expanded[old_size + 3] = 0x20u; /* C08 potion, index zero */
        expanded[old_size + 8] = 0xfeu;
        expanded[old_size + 9] = 0xffu;
        expanded[old_size + 11] = 6u;
        {
            CSB_V22_SceneThing projectile = {0};
            CSB_V1_RuntimeObjectOverlayInfo object, unchanged;
            projectile.type = 14;
            projectile.projectile_slot = 0x2000u;
            if (!csb_v22_scene_projectile_object_pc34(
                    &projectile, runtime, &object) ||
                object.thing_type != 8 || object.subtype_index != 6)
                goto cleanup;
            memset(&object, 0x5a, sizeof(object));
            unchanged = object;
            projectile.projectile_slot = 0xff80u;
            if (csb_v22_scene_projectile_object_pc34(
                    &projectile, runtime, &object) ||
                memcmp(&object, &unchanged, sizeof(object))) goto cleanup;
            projectile.projectile_slot = 0x2001u; /* absent record */
            if (csb_v22_scene_projectile_object_pc34(
                    &projectile, runtime, &object)) goto cleanup;
        }
        group[0] = 0; group[1] = 0x38u; /* C14 */
        if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                initial_palette, view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            changed += memcmp(saved + i, second + i, 3u) != 0;
        /* Both round variants share a profile but have distinct pigments. */
        for (int subtype = 0; subtype <= 16; subtype += 16) {
            uint8_t *frame = subtype ? second : first;
            expanded[old_size + 11] = (uint8_t)subtype;
            if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, frame, pixels, WIDTH * 4,
                    &viewport_quads)) goto cleanup;
            size_t visible = 0, distinct = 0;
            for (i = 0; i < pixels; i += 4u) {
                visible += memcmp(saved+i, frame+i, 3u) != 0;
                distinct += memcmp(first+i, second+i, 3u) != 0;
            }
            if (visible < 20u || distinct < 20u) goto cleanup;
            printf("CSB Modern flying round bottle %d: visible=%zu distinct=%zu\n",
                   subtype, visible, distinct);
        }
        expanded[old_size + 11] = 6u;
        {
            int old_base5 = dungeon.thing_data_bases[5];
            int old_count5 = dungeon.thing_type_counts[5];
            CSB_V22_SceneThing projectile = {0};
            CSB_V1_RuntimeObjectOverlayInfo object;
            dungeon.thing_data_bases[5] = old_size + 8;
            dungeon.thing_type_counts[5] = 1;
            expanded[old_size + 10] = 2u; /* M066 ordinal zero */
            expanded[old_size + 2] = 0;
            expanded[old_size + 3] = 0x14u; /* C05 */
            projectile.type = 14;
            projectile.projectile_slot = 0x1400u;
            if (!csb_v22_scene_projectile_object_pc34(
                    &projectile, runtime, &object) ||
                object.thing_type != 5 || object.subtype_index != 2 ||
                !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                    initial_palette, view_projection, second, pixels, WIDTH * 4,
                    &viewport_quads)) goto cleanup;
            size_t weapon_changed = 0;
            for (i = 0; i < pixels; i += 4u)
                weapon_changed += memcmp(saved + i, second + i, 3u) != 0;
            {
                const int subtypes[] = {4, 22, 25, 26, 30, 33, 3, 20, 21, 16, 40, 42, 41, 43, 35, 36, 0, 1, 45};
                const int graphics[] = {510, 532, 513, 544, 546, 549, 536, 520, 520, 541, 550, 529, 531, 564, 530, 530, 537, 537, 581};
                for (size_t fixed = 0; fixed < sizeof(subtypes)/sizeof(subtypes[0]); ++fixed) {
                    size_t visible = 0;
                    expanded[old_size + 10] = (uint8_t)subtypes[fixed];
                    /* The tiny G537 ring is hidden in cell zero of this scene. */
                    group[1] = (graphics[fixed] == 537 || graphics[fixed] == 546 ||
                                graphics[fixed] == 536) ? 0x78u : 0x38u;
                    if (!csb_v22_scene_projectile_object_pc34(
                            &projectile, runtime, &object) ||
                        csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            object.thing_type, object.subtype_index) != graphics[fixed] ||
                        !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                            initial_palette, view_projection, first, pixels,
                            WIDTH * 4, &viewport_quads)) goto cleanup;
                    for (i = 0; i < pixels; i += 4u)
                        visible += memcmp(saved + i, first + i, 3u) != 0;
                    if (visible < (subtypes[fixed] == 30 ? 1u : 20u)) {
                        fprintf(stderr, "Fixed flying weapon %d visible=%zu\n", subtypes[fixed], visible);
                        goto cleanup;
                    }
                    if (subtypes[fixed] == 30 || subtypes[fixed] == 3) {
                        GLuint empty_count = 0, flight_count = 0;
                        group[0] = next[0]; group[1] = next[1];
                        int empty_ok = viewport_primitive_count(&viewport, profile,
                            runtime, initial_palette, view_projection, first,
                            pixels, &viewport_quads, &empty_count);
                        group[0] = 0;
                        group[1] = 0x78u;
                        if (!empty_ok || !viewport_primitive_count(&viewport, profile,
                                runtime, initial_palette, view_projection, first,
                                pixels, &viewport_quads, &flight_count) ||
                            flight_count < empty_count + 100u) {
                            fprintf(stderr, "Fixed flight %d primitives=%u/%u\n",
                                    subtypes[fixed], empty_count, flight_count);
                            goto cleanup;
                        }
                        printf("CSB fixed flight %d primitives=%u\n",
                               subtypes[fixed], flight_count - empty_count);
                    }
                    if (graphics[fixed] == 546 || graphics[fixed] == 536) {
                        /* Cell 1 above remains at C21 in D2. Switch to cell
                         * zero for the C14 flight and D1 restoration. */
                        group[1] = 0x38u;
                        if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                initial_palette, view_projection, first, pixels,
                                WIDTH * 4, &viewport_quads)) goto cleanup;
                    }
                    if ((graphics[fixed] == 546 || graphics[fixed] == 536 ||
                         graphics[fixed] == 549 || graphics[fixed] == 541 ||
                         graphics[fixed] == 529 || graphics[fixed] == 531 ||
                         graphics[fixed] == 564 || graphics[fixed] == 520 ||
                         graphics[fixed] == 550) &&
                        !check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, second, first, saved, group, next, graphics[fixed])) goto cleanup;
                    printf("CSB Modern fixed flying weapon %d: visible=%zu\n",
                           subtypes[fixed], visible);
                }
            }
            group[1] = 0x38u;
            expanded[old_size + 10] = 5u; /* M066 selects M613 */
            if (weapon_changed < 20u || csb_v22_scene_projectile_object_pc34(
                    &projectile, runtime, &object)) goto cleanup;
            {
                CSB_V22_SceneSnapshot snapshot;
                CSB_V22_SceneThings things;
                struct DM1_EventQueue_V1 *queue = &runtime->timeline_queue;
                int index = queue->firstUnusedIndex;
                int old_events = queue->eventCount;
                uint16_t old_timeline;
                struct DM1_Event_V1 old_event;
                int graphic = -1, flags = -1;
                if (index < 0 || index >= DM1_EVENT_MAX_COUNT ||
                    old_events < 0 || old_events >= DM1_EVENT_MAX_COUNT ||
                    !csb_v22_scene_snapshot_build(square, &dungeon,
                        runtime->current_level, runtime->party_x, runtime->party_y,
                        runtime->party_dir, &snapshot) ||
                    !csb_v22_scene_things_collect_pc34(&dungeon, &snapshot, &things))
                    goto cleanup;
                int found = -1;
                for (int n = 0; n < things.count; ++n)
                    if (things.items[n].handle == 0x3800u) found = n;
                if (found < 0) goto cleanup;
                old_event = queue->events[index];
                old_timeline = queue->timeline[old_events];
                struct DM1_Event_V1 *event = &queue->events[index];
                memset(event, 0, sizeof(*event));
                event->type = DM1_EVENT_MOVE_PROJECTILE;
                event->map_time = (uint32_t)runtime->current_level << 24;
                event->b_mapX = 0; event->b_mapY = 0x38u;
                event->c_cell = (uint8_t)((things.items[found].map_x & 31) |
                    ((things.items[found].map_y & 7) << 5));
                event->c_effect = (uint8_t)(((things.items[found].map_y >> 3) & 3) |
                    (((runtime->party_dir + 1) & 3) << 2));
                queue->timeline[old_events] = (uint16_t)index;
                queue->eventCount = old_events + 1;
                queue->firstUnusedIndex = index + 1;
                expanded[old_size + 6] = (uint8_t)index;
                expanded[old_size + 7] = (uint8_t)(index >> 8);
                things.items[found].projectile_event_index = (uint16_t)index;
                if (!csb_v22_scene_weapon_projectile_image_pc34(
                        &things.items[found], runtime, runtime->party_dir,
                        &graphic, &flags) || graphic != 479 || flags != 1 ||
                    !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                        initial_palette, view_projection, second, pixels, WIDTH * 4,
                        &viewport_quads)) goto cleanup;
                size_t directional_changed = 0;
                for (i = 0; i < pixels; i += 4u)
                    directional_changed += memcmp(saved + i, second + i, 3u) != 0;
                if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                        view_projection, first, second, saved, group, next, 479)) goto cleanup;
                for (int subtype = 27; subtype <= 28; ++subtype) {
                    expanded[old_size + 10] = (uint8_t)subtype;
                    if (!csb_v22_scene_weapon_projectile_image_pc34(
                            &things.items[found], runtime, runtime->party_dir,
                            &graphic, &flags) ||
                        (subtype == 27 ? graphic < 454 || graphic > 456
                                       : graphic < 465 || graphic > 467) ||
                        !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                            initial_palette, view_projection, second, pixels, WIDTH * 4,
                            &viewport_quads)) goto cleanup;
                    memcpy(first, second, pixels);
                    event->c_effect ^= 8u; /* Reverse the event direction. */
                    if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                            initial_palette, view_projection, second, pixels, WIDTH * 4,
                            &viewport_quads)) goto cleanup;
                    size_t turn = 0;
                    for (i = 0; i < pixels; i += 4u)
                        turn += memcmp(first + i, second + i, 3u) != 0;
                    if (turn < 20u) goto cleanup;
                    event->c_effect ^= 8u;
                    printf("CSB V2.2 F31 flying projectile %d direction: changed=%zu\n",
                           subtype, turn);
                }
                {
                    const int subtypes[] = {6, 8, 18, 23, 24, 31, 32};
                    const int first_graphics[] = {477, 457, 460, 471, 468, 474, 480};
                    for (int blade = 0; blade < 7; ++blade) {
                        size_t visible = 0, turned = 0;
                        expanded[old_size + 10] = (uint8_t)subtypes[blade];
                        if (!csb_v22_scene_weapon_projectile_image_pc34(
                                &things.items[found], runtime, runtime->party_dir,
                                &graphic, &flags) ||
                            graphic < first_graphics[blade] ||
                            graphic > first_graphics[blade] + 2) {
                            fprintf(stderr, "Directional weapon %d source graphic=%d flags=%d\n",
                                    subtypes[blade], graphic, flags);
                            goto cleanup;
                        }
                        if (blade == 6) event->c_effect = (event->c_effect & ~0x0cu) |
                            (((runtime->party_dir + 2) & 3) << 2);
                        if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                initial_palette, view_projection, first, pixels,
                                WIDTH * 4, &viewport_quads)) {
                            fprintf(stderr, "Directional weapon %d draw failed\n", subtypes[blade]);
                            goto cleanup;
                        }
                        for (i = 0; i < pixels; i += 4u)
                            visible += memcmp(saved + i, first + i, 3u) != 0;
                        if (subtypes[blade] == 23 &&
                            !check_floor_distance(&viewport, profile, runtime, initial_palette,
                                view_projection, second, first, saved, group, next,
                                graphic)) goto cleanup;
                        uint8_t original_effect = event->c_effect;
                        if (blade < 3) event->c_effect ^= 8u;
                        else event->c_effect = (event->c_effect & ~0x0cu) |
                                               ((runtime->party_dir & 3) << 2);
                        if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                initial_palette, view_projection, second, pixels,
                                WIDTH * 4, &viewport_quads)) goto cleanup;
                        for (i = 0; i < pixels; i += 4u)
                            turned += memcmp(first + i, second + i, 3u) != 0;
                        event->c_effect = original_effect;
                        if (visible < (subtypes[blade] == 32 ? 5u : 20u) ||
                            turned < (subtypes[blade] == 32 ? 5u : 20u)) {
                            fprintf(stderr, "Directional weapon %d visible=%zu turned=%zu\n",
                                    subtypes[blade], visible, turned);
                            goto cleanup;
                        }
                        printf("CSB Modern directional weapon %d: visible=%zu turned=%zu\n",
                               subtypes[blade], visible, turned);
                    }
                }
                queue->events[index] = old_event;
                queue->timeline[old_events] = old_timeline;
                queue->eventCount = old_events;
                queue->firstUnusedIndex = index;
                if (directional_changed < 20u) goto cleanup;
                printf("CSB V2.2 F31 directional weapon: graphic=%d flags=%d changed=%zu\n",
                       graphic, flags, directional_changed);
            }
            {
                int old_base10 = dungeon.thing_data_bases[10];
                int old_count10 = dungeon.thing_type_counts[10];
                dungeon.thing_data_bases[10] = old_size + 8;
                dungeon.thing_type_counts[10] = 1;
                expanded[old_size + 2] = 0;
                expanded[old_size + 3] = 0x28u; /* C10 junk */
                projectile.projectile_slot = 0x2800u;
                static const int subtypes[] = {
                    6, 7, 8, 9, 17, 0, 26, 27, 28, 1, 2, 3,
                    29, 30, 31, 32, 33, 34, 35, 36, 50, 49, 48, 46, 45, 44, 39, 40, 41, 42, 43, 4, 5, 52, 47, 51, 37, 38, 16, 24, 30, 28, 25, 4, 18, 32
                };
                for (int variant = 0; variant < (int)(sizeof(subtypes)/sizeof(subtypes[0])); ++variant) {
                    int subtype = subtypes[variant];
                    int scroll = variant == 5;
                    int shield = variant >= 40;
                    int old_base7 = dungeon.thing_data_bases[7];
                    int old_count7 = dungeon.thing_type_counts[7];
                    int old_base6 = dungeon.thing_data_bases[6];
                    int old_count6 = dungeon.thing_type_counts[6];
                    expanded[old_size + 3] = 0x28u;
                    projectile.projectile_slot = 0x2800u;
                    if (scroll) {
                        dungeon.thing_data_bases[7] = old_size + 8;
                        dungeon.thing_type_counts[7] = 1;
                        expanded[old_size + 3] = 0x1cu; /* C07 */
                        projectile.projectile_slot = 0x1c00u;
                    }
                    if (shield) {
                        dungeon.thing_data_bases[6] = old_size + 8;
                        dungeon.thing_type_counts[6] = 1;
                        expanded[old_size + 3] = 0x18u; /* C06 */
                        projectile.projectile_slot = 0x1800u;
                    }
                    size_t visible = 0;
                    expanded[old_size + 10] = (uint8_t)subtype;
                    if (!csb_v22_scene_projectile_object_pc34(
                            &projectile, runtime, &object) ||
                        object.thing_type != (scroll ? 7 : shield ? 6 : 10) ||
                        object.subtype_index != (scroll ? 0 : subtype)) {
                        fprintf(stderr, "Flying small object %d source rejected\n", variant);
                        goto cleanup;
                    }
                    for (int cell = 0; cell < 4 && visible < 20u; ++cell) {
                        group[1] = (uint8_t)(0x38u | (unsigned)cell << 6);
                        if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                initial_palette, view_projection, first, pixels,
                                WIDTH * 4, &viewport_quads)) {
                            fprintf(stderr, "Flying small object %d draw rejected\n", variant);
                            goto cleanup;
                        }
                        visible = 0;
                        for (i = 0; i < pixels; i += 4u)
                            visible += memcmp(saved + i, first + i, 3u) != 0;
                    }
                    if (visible < 20u) {
                        fprintf(stderr, "Flying small object %d visible=%zu\n", variant, visible);
                        goto cleanup;
                    }
                    if (object.thing_type == 10 &&
                        (subtype == 4 || (subtype >= 39 && subtype <= 41) || subtype == 44 ||
                         (subtype >= 47 && subtype <= 49) || subtype == 51)) {
                        int graphic = csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            object.thing_type, subtype);
                        if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                                view_projection, second, first, saved, group, next,
                                graphic)) goto cleanup;
                    }
                    if (shield && subtype == 30 && !write_capture(
                            getenv("FIRESTAFF_CSB_V22_WOODEN_SHIELD_CAPTURE"), first))
                        goto cleanup;
                    printf("CSB Modern flying small object %d: visible=%zu\n", variant, visible);
                    dungeon.thing_data_bases[7] = old_base7;
                    dungeon.thing_type_counts[7] = old_count7;
                    dungeon.thing_data_bases[6] = old_base6;
                    dungeon.thing_type_counts[6] = old_count6;
                }
                group[1] = 0x38u;
                dungeon.thing_data_bases[10] = old_base10;
                dungeon.thing_type_counts[10] = old_count10;
            }
            dungeon.thing_data_bases[5] = old_base5;
            dungeon.thing_type_counts[5] = old_count5;
            printf("CSB V2.2 F31 carried weapon object aspect: changed=%zu directional=rejected\n",
                   weapon_changed);
        }
        group[0] = next[0]; group[1] = next[1];
        dungeon.thing_data_bases[14] = old_base14;
        dungeon.thing_data_bases[8] = old_base8;
        dungeon.thing_type_counts[14] = old_count14;
        dungeon.thing_type_counts[8] = old_count8;
        if (changed < 20u || !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette, view_projection,
                second, pixels, WIDTH * 4, &viewport_quads) ||
            memcmp(saved, second, pixels) != 0) goto cleanup;
        mummies->cells = old_cells;
        printf("CSB V2.2 F31 carried potion projectile: changed=%zu restored=yes\n",
               changed);
    }
    {
        static const int types[4] = {5, 6, 10, 5};
        static const int subtypes[4] = {23, 3, 25, 16};
        size_t changed_by_type[4] = {0, 0, 0, 0};
        int sample;
        for (sample = 0; sample < 4; ++sample) {
            uint8_t *expanded, *group_record;
            int type = types[sample];
            int old_size = dungeon.raw_size;
            int old_base = dungeon.thing_data_bases[type];
            int old_count = dungeon.thing_type_counts[type];
            uint8_t old_next[2];
            if (old_count != 0 || old_size < 1 || old_size > 16000000 ||
                !csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, initial_palette,
                    view_projection, saved, pixels, WIDTH * 4,
                    &viewport_quads) ||
                !(expanded = (uint8_t *)realloc(
                      dungeon.raw_data, (size_t)old_size + 8u))) goto cleanup;
            dungeon.raw_data = expanded;
            dungeon.raw_size = old_size + 8;
            dungeon.thing_data_bases[type] = old_size;
            dungeon.thing_type_counts[type] = 1;
            group_record = (uint8_t *)csb_v1_dungeon_get_thing_record(
                &dungeon, 0x1003u, NULL, NULL, NULL);
            if (!group_record || group_record[0] != 0xfeu ||
                group_record[1] != 0xffu) goto cleanup;
            old_next[0] = group_record[0];
            old_next[1] = group_record[1];
            expanded[old_size] = 0xfeu;
            expanded[old_size + 1] = 0xffu;
            memset(expanded + old_size + 2, 0, 6u);
            expanded[old_size + 2] = (uint8_t)subtypes[sample];
            group_record[0] = 0x00u;
            group_record[1] = (uint8_t)(type << 2);
            if (!csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, initial_palette,
                    view_projection, second, pixels, WIDTH * 4,
                    &viewport_quads)) goto cleanup;
            for (i = 0; i < pixels; i += 4u)
                changed_by_type[sample] +=
                    memcmp(saved + i, second + i, 3u) != 0;
            if (sample == 2 &&
                !write_capture(getenv("FIRESTAFF_CSB_V22_JUNK_CAPTURE"),
                               second)) goto cleanup;
            group_record[0] = old_next[0];
            group_record[1] = old_next[1];
            dungeon.thing_type_counts[type] = old_count;
            dungeon.thing_data_bases[type] = old_base;
            if (changed_by_type[sample] < 20u ||
                !csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, initial_palette,
                    view_projection, second, pixels, WIDTH * 4,
                    &viewport_quads) ||
                memcmp(saved, second, pixels) != 0) goto cleanup;
        }
        printf("CSB V2.2 floor object viewport: weapon=%zu armour=%zu junk=%zu wide_weapon=%zu restored=yes\n",
               changed_by_type[0], changed_by_type[1],
               changed_by_type[2], changed_by_type[3]);
    }
    if (all_floor) {
        static const int family_count[11] = {
            0, 0, 0, 0, 0, 46, 58, 1, 21, 1, 53
        };
        size_t minimum_changed = SIZE_MAX;
        int decoded = 0, invisible = 0;
        for (int type = 5; type <= 10; ++type) {
            uint8_t *expanded, *group_record;
            int old_size = dungeon.raw_size;
            int old_base = dungeon.thing_data_bases[type];
            int old_count = dungeon.thing_type_counts[type];
            uint8_t old_next[2];
            if (old_size < 1 || old_size > 16000000 ||
                !csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, initial_palette,
                    view_projection, saved, pixels, WIDTH * 4,
                    &viewport_quads) ||
                !(expanded = (uint8_t *)realloc(
                    dungeon.raw_data, (size_t)old_size + 8u))) goto cleanup;
            dungeon.raw_data = expanded;
            dungeon.raw_size = old_size + 8;
            dungeon.thing_data_bases[type] = old_size;
            dungeon.thing_type_counts[type] = 1;
            group_record = (uint8_t *)csb_v1_dungeon_get_thing_record(
                &dungeon, 0x1003u, NULL, NULL, NULL);
            if (!group_record || group_record[0] != 0xfeu ||
                group_record[1] != 0xffu) goto cleanup;
            old_next[0] = group_record[0];
            old_next[1] = group_record[1];
            expanded[old_size] = 0xfeu;
            expanded[old_size + 1] = 0xffu;
            memset(expanded + old_size + 2, 0, 6u);
            group_record[0] = 0x00u;
            group_record[1] = (uint8_t)(type << 2);
            uint64_t plate_hash = 0, gauntlet_hash = 0, greave_hash = 0, jerkin_hash = 0, closed_hash = 0, robe_hash = 0, elf_hash = 0, blue_hash = 0, crown_hash = 0, upright_hash[2] = {0, 0};
            for (int subtype = 0; subtype < family_count[type]; ++subtype) {
                size_t changed = 0;
                if (type == 8)
                    expanded[old_size + 3] = (uint8_t)subtype;
                else
                    expanded[old_size + 2] = (uint8_t)subtype;
                if (!csb_v22_gl_viewport_draw(
                        &viewport, profile, runtime, initial_palette,
                        view_projection, second, pixels, WIDTH * 4,
                        &viewport_quads)) {
                    fprintf(stderr, "floor GPU failed type=%d subtype=%d\n",
                            type, subtype);
                    goto cleanup;
                }
                if (type == 5 && subtype == 2) {
                    size_t lit_changed = 0;
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 534) goto cleanup;
                    memcpy(first, second, pixels);
                    expanded[old_size + 3] |= 0x80u;
                    if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                            initial_palette, view_projection, second, pixels,
                            WIDTH*4, &viewport_quads)) goto cleanup;
                    for (i = 0; i < pixels; i += 4u)
                        lit_changed += memcmp(first+i, second+i, 3u) != 0;
                    expanded[old_size + 3] &= 0x7fu;
                    if (lit_changed < 20u ||
                        !write_capture(getenv("FIRESTAFF_CSB_TORCH_LIT_CAPTURE"), second) ||
                        !write_capture(getenv("FIRESTAFF_CSB_TORCH_UNLIT_CAPTURE"), first) ||
                        !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                            initial_palette, view_projection, second, pixels,
                            WIDTH*4, &viewport_quads) ||
                        memcmp(first, second, pixels) != 0) goto cleanup;
                    printf("CSB F31 torch lit flag: changed=%zu restored=yes\n", lit_changed);
                    {
                        uint32_t tick = runtime->game_time;
                        size_t flicker_changed = 0;
                        expanded[old_size + 3] |= 0x80u;
                        if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                initial_palette, view_projection, first, pixels,
                                WIDTH*4, &viewport_quads)) goto cleanup;
                        runtime->game_time = tick + 37u;
                        if (!csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                initial_palette, view_projection, second, pixels,
                                WIDTH*4, &viewport_quads)) goto cleanup;
                        for (i = 0; i < pixels; i += 4u)
                            flicker_changed += memcmp(first+i, second+i, 3u) != 0;
                        runtime->game_time = tick;
                        if (flicker_changed == 0 ||
                            !csb_v22_gl_viewport_draw(&viewport, profile, runtime,
                                initial_palette, view_projection, second, pixels,
                                WIDTH*4, &viewport_quads) ||
                            memcmp(first, second, pixels) != 0) goto cleanup;
                        expanded[old_size + 3] &= 0x7fu;
                        printf("CSB F31 torch flicker: changed=%zu restored=yes\n",
                               flicker_changed);
                    }
                }
                if (type == 5 && subtype == 7) {
                    size_t firestaff_changed = 0;
                    for (i = 0; i < pixels; i += 4u)
                        firestaff_changed += memcmp(saved+i, second+i, 3u) != 0;
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 538 || firestaff_changed < 20u ||
                        !write_capture(getenv("FIRESTAFF_CSB_V22_FIRESTAFF_CAPTURE"), second))
                        goto cleanup;
                    printf("CSB V2.2 F31 Firestaff viewport: changed=%zu\n", firestaff_changed);
                }
                if (type == 10 && subtype == 0) {
                    size_t compass_changed = 0;
                    for (i = 0; i < pixels; i += 4u)
                        compass_changed += memcmp(saved+i, second+i, 3u) != 0;
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 533 || compass_changed < 20u ||
                        !write_capture(getenv("FIRESTAFF_CSB_V22_COMPASS_CAPTURE"), second))
                        goto cleanup;
                    printf("CSB V2.2 F31 compass viewport: changed=%zu\n", compass_changed);
                }
                if (type == 10 && subtype == 25) {
                    size_t boulder_changed = 0;
                    for (i = 0; i < pixels; i += 4u)
                        boulder_changed += memcmp(saved+i, second+i, 3u) != 0;
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 575 || boulder_changed < 20u ||
                        !write_capture(getenv("FIRESTAFF_CSB_V22_BOULDER_CAPTURE"), second))
                        goto cleanup;
                    printf("CSB V2.2 F31 boulder viewport: changed=%zu\n", boulder_changed);
                }
                if (type == 6 && (subtype == 15 || subtype == 56)) {
                    int white = subtype == 56;
                    uint64_t hash = UINT64_C(14695981039346656037);
                    size_t boot_changed = 0;
                    for (i = 0; i < pixels; ++i) {
                        hash = (hash ^ second[i]) * UINT64_C(1099511628211);
                        if (i % 4u == 0)
                            boot_changed += memcmp(saved+i, second+i, 3u) != 0;
                    }
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != (white ? 580 : 556) || boot_changed < 20u ||
                        (white && hash == upright_hash[0])) goto cleanup;
                    upright_hash[white] = hash;
                    printf("CSB V2.2 F31 upright boots %d: changed=%zu\n", subtype, boot_changed);
                }
                if (type == 6 && subtype == 57) {
                    size_t halter_changed = 0;
                    for (i = 0; i < pixels; i += 4u)
                        halter_changed += memcmp(saved+i, second+i, 3u) != 0;
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 583 || halter_changed < 20u ||
                        !write_capture(getenv("FIRESTAFF_CSB_V22_HALTER_CAPTURE"), second))
                        goto cleanup;
                    printf("CSB V2.2 F31 golden halter viewport: changed=%zu\n", halter_changed);
                }
                if (type == 6 && subtype == 3) {
                    size_t sandals_changed = 0;
                    for (i = 0; i < pixels; i += 4u)
                        sandals_changed += memcmp(saved+i, second+i, 3u) != 0;
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 554 || sandals_changed < 20u ||
                        !write_capture(getenv("FIRESTAFF_CSB_V22_SANDALS_CAPTURE"), second))
                        goto cleanup;
                    printf("CSB V2.2 F31 sandals viewport: changed=%zu\n", sandals_changed);
                }
                if (type == 6 && (subtype == 23 || subtype == 24)) {
                    uint64_t hash = UINT64_C(14695981039346656037);
                    size_t crown_changed = 0;
                    for (i = 0; i < pixels; ++i) {
                        hash = (hash ^ second[i]) * UINT64_C(1099511628211);
                        if (i % 4u == 0)
                            crown_changed += memcmp(saved+i, second+i, 3u) != 0;
                    }
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 552 || crown_changed < 20u ||
                        (subtype == 24 && hash != crown_hash)) goto cleanup;
                    crown_hash = hash;
                    if (subtype == 24)
                        printf("CSB V2.2 F31 jeweled crown viewport: changed=%zu\n", crown_changed);
                }
                if (type == 6 && (subtype == 38 || subtype == 43 || subtype == 48 || subtype == 53)) {
                    uint64_t hash = UINT64_C(14695981039346656037);
                    size_t closed_changed = 0;
                    for (i = 0; i < pixels; ++i) {
                        hash = (hash ^ second[i]) * UINT64_C(1099511628211);
                        if (i % 4u == 0)
                            closed_changed += memcmp(saved+i, second+i, 3u) != 0;
                    }
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 551 || closed_changed < 20u ||
                        (subtype != 38 && hash != closed_hash)) goto cleanup;
                    closed_hash = hash;
                    if (subtype == 53) {
                        if (!write_capture(getenv("FIRESTAFF_CSB_V22_CLOSED_HELMET_CAPTURE"), second))
                            goto cleanup;
                        printf("CSB V2.2 F31 closed helmet viewport: changed=%zu\n", closed_changed);
                    }
                }
                if (type == 6 && (subtype == 9 || subtype == 12 ||
                                  subtype == 19 || subtype == 20)) {
                    uint64_t hash = UINT64_C(14695981039346656037);
                    size_t blue_changed = 0;
                    for (i = 0; i < pixels; ++i) {
                        hash = (hash ^ second[i]) * UINT64_C(1099511628211);
                        if (i % 4u == 0)
                            blue_changed += memcmp(saved+i, second+i, 3u) != 0;
                    }
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 568 || blue_changed < 20u ||
                        (subtype != 9 && hash != blue_hash)) goto cleanup;
                    blue_hash = hash;
                    if (subtype == 20)
                        printf("CSB V2.2 F31 blue robe viewport: changed=%zu\n", blue_changed);
                }
                if (type == 6 && (subtype == 5 || subtype == 6 || subtype == 7 || subtype == 8 ||
                                  subtype == 10 || subtype == 11 || subtype == 21 || subtype == 22)) {
                    uint64_t hash = UINT64_C(14695981039346656037);
                    size_t robe_changed = 0;
                    for (i = 0; i < pixels; ++i) {
                        hash = (hash ^ second[i]) * UINT64_C(1099511628211);
                        if (i % 4u == 0)
                            robe_changed += memcmp(saved+i, second+i, 3u) != 0;
                    }
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 523 || robe_changed < 20u ||
                        (subtype != 5 && hash != robe_hash)) goto cleanup;
                    robe_hash = hash;
                    if (subtype == 22) {
                        if (!write_capture(getenv("FIRESTAFF_CSB_V22_WOVEN_ROBE_CAPTURE"), second))
                            goto cleanup;
                        printf("CSB V2.2 F31 woven robe viewport: changed=%zu\n", robe_changed);
                    }
                }
                if (type == 6 && (subtype == 13 || subtype == 14)) {
                    uint64_t hash = UINT64_C(14695981039346656037);
                    size_t elf_changed = 0;
                    for (i = 0; i < pixels; ++i) {
                        hash = (hash ^ second[i]) * UINT64_C(1099511628211);
                        if (i % 4u == 0)
                            elf_changed += memcmp(saved+i, second+i, 3u) != 0;
                    }
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 506 || elf_changed < 20u ||
                        (subtype == 14 && hash != elf_hash)) goto cleanup;
                    elf_hash = hash;
                    if (subtype == 14)
                        printf("CSB V2.2 F31 elven doublet viewport: changed=%zu\n", elf_changed);
                }
                if (type == 6 && (subtype == 0 || subtype == 1 || subtype == 2 ||
                                  subtype == 16 || subtype == 17)) {
                    uint64_t hash = UINT64_C(14695981039346656037);
                    size_t jerkin_changed = 0;
                    for (i = 0; i < pixels; ++i) {
                        hash = (hash ^ second[i]) * UINT64_C(1099511628211);
                        if (i % 4u == 0)
                            jerkin_changed += memcmp(saved+i, second+i, 3u) != 0;
                    }
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 522 || jerkin_changed < 20u ||
                        (subtype != 0 && hash != jerkin_hash)) goto cleanup;
                    jerkin_hash = hash;
                    if (subtype == 17) {
                        if (!write_capture(getenv("FIRESTAFF_CSB_V22_JERKIN_CAPTURE"), second))
                            goto cleanup;
                        printf("CSB V2.2 F31 jerkins viewport: changed=%zu\n", jerkin_changed);
                    }
                }
                if (type == 6 && (subtype == 41 || subtype == 46 || subtype == 51)) {
                    uint64_t hash = UINT64_C(14695981039346656037);
                    size_t greave_changed = 0;
                    for (i = 0; i < pixels; ++i) {
                        hash = (hash ^ second[i]) * UINT64_C(1099511628211);
                        if (i % 4u == 0)
                            greave_changed += memcmp(saved+i, second+i, 3u) != 0;
                    }
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 555 || greave_changed < 20u ||
                        (subtype != 41 && hash != greave_hash)) goto cleanup;
                    greave_hash = hash;
                    if (subtype == 51) {
                        if (!write_capture(getenv("FIRESTAFF_CSB_V22_GREAVES_CAPTURE"), second))
                            goto cleanup;
                        printf("CSB V2.2 F31 greaves viewport: changed=%zu\n", greave_changed);
                    }
                }
                if (type == 6 && (subtype == 40 || subtype == 45 ||
                                  subtype == 50 || subtype == 55)) {
                    uint64_t hash = UINT64_C(14695981039346656037);
                    size_t gauntlet_changed = 0;
                    for (i = 0; i < pixels; ++i) {
                        hash = (hash ^ second[i]) * UINT64_C(1099511628211);
                        if (i % 4u == 0)
                            gauntlet_changed += memcmp(saved+i, second+i, 3u) != 0;
                    }
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 521 || gauntlet_changed < 20u ||
                        (subtype != 40 && hash != gauntlet_hash)) goto cleanup;
                    gauntlet_hash = hash;
                    if (subtype == 55) {
                        if (!write_capture(getenv("FIRESTAFF_CSB_V22_GAUNTLETS_CAPTURE"), second))
                            goto cleanup;
                        printf("CSB V2.2 F31 gauntlets viewport: changed=%zu\n", gauntlet_changed);
                    }
                }
                if (type == 6 && (subtype == 39 || subtype == 44 || subtype == 49)) {
                    uint64_t hash = UINT64_C(14695981039346656037);
                    size_t plate_changed = 0;
                    for (i = 0; i < pixels; ++i) {
                        hash = (hash ^ second[i]) * UINT64_C(1099511628211);
                        if (i % 4u == 0)
                            plate_changed += memcmp(saved+i, second+i, 3u) != 0;
                    }
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 519 || plate_changed < 20u ||
                        (subtype != 39 && hash != plate_hash)) goto cleanup;
                    plate_hash = hash;
                    if (subtype == 49) {
                        if (!write_capture(getenv("FIRESTAFF_CSB_V22_PLATE_CAPTURE"), second))
                            goto cleanup;
                        printf("CSB V2.2 F31 plate viewport: changed=%zu\n", plate_changed);
                    }
                }
                if (type == 6 && subtype == 32) memcpy(first, second, pixels);
                if (type == 6 && (subtype == 32 || subtype == 33 ||
                    subtype == 34 || subtype == 35 || subtype == 37 || subtype == 54)) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 518 || memcmp(first, second, pixels) != 0)
                        goto cleanup;
                }
                if (type == 6 && subtype == 4) memcpy(first, second, pixels);
                if (type == 6 && subtype == 18 &&
                    (csb_v1_viewport_f0115_first_object_native_graphic_pc34(type, 4) != 507 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(type, 18) != 528 ||
                     memcmp(first, second, pixels) == 0)) goto cleanup;
                if (type == 6 && subtype == 28) memcpy(first, second, pixels);
                if (type == 6 && (subtype == 28 || subtype == 29 || subtype == 31)) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 553 ||
                        memcmp(first, second, pixels) != 0) {
                        fprintf(stderr, "Round shield subtype %d graphic=%d differs=%d\n",
                            subtype, csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                                type, subtype), memcmp(first, second, pixels) != 0);
                        goto cleanup;
                    }
                }
                if (type == 6 && subtype == 25) memcpy(first, second, pixels);
                if (type == 6 && (subtype == 25 || subtype == 26 ||
                                  subtype == 27)) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 508 ||
                        memcmp(first, second, pixels) != 0) goto cleanup;
                }
                /* F31 sword and falchion share bitmap 511 and the
                 * volumetric model. Their controlled draws must match. */
                if (type == 5 && subtype == 9) memcpy(first, second, pixels);
                if (type == 5 && subtype == 18) memcpy(first, second, pixels);
                if (type == 5 && subtype == 19) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 512 || memcmp(first, second, pixels) != 0)
                        goto cleanup;
                    printf("CSB V2.2 F31 shared axe volume: difference=0\n");
                }
                if (type == 5 && subtype == 10) {
                    size_t model_changed = 0;
                    for (i = 0; i < pixels; i += 4u)
                        model_changed += memcmp(first + i, second + i, 3u) != 0;
                    if (model_changed != 0 ||
                        !write_capture(getenv("FIRESTAFF_CSB_V22_SWORD_CAPTURE"),
                                       second)) goto cleanup;
                    if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            511)) goto cleanup;
                    printf("CSB V2.2 F31 shared sword volume: difference=%zu\n",
                           model_changed);
                }
                for (i = 0; i < pixels; i += 4u)
                    changed += memcmp(saved + i, second + i, 3u) != 0;
                if (type == 6 && subtype == 32) {
                    if (changed < 20u || !write_capture(
                            getenv("FIRESTAFF_CSB_V22_MAIL_CAPTURE"), second)) goto cleanup;
                    printf("CSB V2.2 F31 mail viewport: changed=%zu\n", changed);
                }
                if (type == 6 && (subtype == 4 || subtype == 18)) {
                    if (changed < 20u || !write_capture(
                            subtype == 4 ? getenv("FIRESTAFF_CSB_V22_BOOTS_CAPTURE") : NULL,
                            second)) goto cleanup;
                    printf("CSB V2.2 F31 boots %d viewport: changed=%zu\n",
                           subtype, changed);
                }
                if (type == 6 && subtype == 36 &&
                    (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                        type, subtype) != 508 || changed < 20u)) goto cleanup;
                if (type == 6 && subtype == 25) {
                    if (changed < 20u ||
                        !write_capture(getenv("FIRESTAFF_CSB_V22_HELMET_CAPTURE"),
                                       second)) goto cleanup;
                    printf("CSB V2.2 F31 iron helmet viewport: changed=%zu\n", changed);
                }
                if (type == 5 && subtype == 8) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 516 || changed < 20u) goto cleanup;
                    printf("CSB V2.2 F31 dagger viewport: changed=%zu\n", changed);
                }
                if (type == 5 && subtype == 18 && changed < 20u) goto cleanup;
                if (type == 5 && subtype == 24) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 543 || changed < 20u ||
                        !check_fixed_item_projection(graphics, graphics_size, 543, actor_packet) ||
                        !check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            543) ||
                        !write_capture(getenv("FIRESTAFF_CSB_V22_STONE_CLUB_CAPTURE"),
                                       second)) goto cleanup;
                    printf("CSB V2.2 F31 stone club viewport: changed=%zu\n", changed);
                }
                if (type == 5 && subtype == 23) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 542 || changed < 20u ||
                        !check_fixed_item_projection(graphics, graphics_size, 542, actor_packet))
                        goto cleanup;
                    if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            542)) goto cleanup;
                    printf("CSB V2.2 F31 wooden club viewport: changed=%zu\n", changed);
                }
                if (type == 5 && subtype == 25) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 513 || changed < 20u) goto cleanup;
                    printf("CSB V2.2 F31 bow viewport: changed=%zu\n", changed);
                }
                if (type == 5 && (subtype == 26 || subtype == 44)) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 544 || changed < 20u) goto cleanup;
                    printf("CSB V2.2 F31 crossbow viewport: changed=%zu\n", changed);
                }
                if (type == 5 && subtype == 27) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 515 || changed < 20u) goto cleanup;
                    printf("CSB V2.2 F31 arrow viewport: changed=%zu\n", changed);
                }
                if (type == 5 && subtype == 28) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 545 || changed < 20u) goto cleanup;
                    printf("CSB V2.2 F31 Slayer viewport: changed=%zu\n", changed);
                }
                if (type == 5 && subtype == 3) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 536 || changed < 20u ||
                        !check_fixed_item_projection(graphics, graphics_size, 536, actor_packet) ||
                        !check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            536)) goto cleanup;
                    /* DEFS.H:1383-1389, OBJECT.C F0033:200-206. A charge
                     * changes the icon from C014 to C015, not the G0209
                     * floor aspect selected by DUNVIEW.C F0115:4927-4933. */
                    if (csb_v1_runtime_object_icon_index(runtime, 0x1400u) != 14) goto cleanup;
                    expanded[old_size + 3] |= 0x04u;
                    if (csb_v1_runtime_object_icon_index(runtime, 0x1400u) != 15 ||
                        !csb_v22_gl_viewport_draw(&viewport, profile, runtime, initial_palette,
                            view_projection, first, pixels, WIDTH*4, &viewport_quads) ||
                        memcmp(first, second, pixels)) goto cleanup;
                    expanded[old_size + 3] &= 0xfbu;
                    printf("CSB V2.2 F31 Flamitt viewport: changed=%zu\n", changed);
                }
                if (type == 5 && subtype == 33) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 549 || changed < 20u) goto cleanup;
                    if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            549)) goto cleanup;
                    printf("CSB V2.2 F31 stick viewport: changed=%zu\n", changed);
                }
                if (type == 5 && subtype == 30) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 546 || changed < 5u ||
                        !check_fixed_item_projection(graphics, graphics_size, 546, actor_packet)) goto cleanup;
                    if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            546)) goto cleanup;
                    printf("CSB V2.2 F31 Rock viewport: changed=%zu\n", changed);
                }
                if (type == 5 && subtype == 32) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 548 || changed < 5u ||
                        !check_fixed_item_projection(graphics, graphics_size, 481, actor_packet) ||
                        !check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            548)) goto cleanup;
                    printf("CSB V2.2 F31 throwing star viewport: changed=%zu\n", changed);
                }
                if (type == 5 && subtype == 31) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 547 || changed < 20u ||
                        !write_capture(getenv("FIRESTAFF_CSB_DART_CAPTURE"), second))
                        goto cleanup;
                    printf("CSB V2.2 F31 poison dart viewport: changed=%zu\n", changed);
                }
                if (type == 5 && (subtype == 4 || subtype == 29 ||
                    subtype == 34 || (subtype >= 37 && subtype <= 39))) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 510 || changed < 20u) goto cleanup;
                    printf("CSB V2.2 F31 staff %d viewport: changed=%zu\n",
                           subtype, changed);
                }
                if (type == 5 && subtype == 40) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 550 || changed < 20u ||
                        !check_fixed_item_projection(graphics, graphics_size, 550, actor_packet))
                        goto cleanup;
                    if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            550)) goto cleanup;
                    printf("CSB V2.2 F31 Serpent Staff viewport: changed=%zu\n", changed);
                }
                if (type == 5 && subtype == 42) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 529 || changed < 20u ||
                        !check_fixed_item_projection(graphics, graphics_size, 529, actor_packet))
                        goto cleanup;
                    if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            529)) goto cleanup;
                    printf("CSB V2.2 F31 Sceptre of Lyf viewport: changed=%zu\n", changed);
                }
                if (type == 5 && subtype == 41) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 531 || changed < 20u ||
                        !check_fixed_item_projection(graphics, graphics_size, 531, actor_packet))
                        goto cleanup;
                    if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            531)) goto cleanup;
                    printf("CSB V2.2 F31 Dragon Spit viewport: changed=%zu\n", changed);
                }
                if (type == 5 && subtype == 43) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 564 || changed < 20u ||
                        !check_fixed_item_projection(graphics, graphics_size, 564, actor_packet))
                        goto cleanup;
                    if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            564)) goto cleanup;
                    printf("CSB V2.2 F31 Horn of Fear viewport: changed=%zu\n", changed);
                }
                if (type == 5 && (subtype == 35 || subtype == 36)) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 530 || changed < 20u) goto cleanup;
                    printf("CSB V2.2 F31 wand %d viewport: changed=%zu\n", subtype, changed);
                }
                if (type == 5 && (subtype == 0 || subtype == 1)) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 537 || changed < 20u) goto cleanup;
                    printf("CSB V2.2 F31 ring %d viewport: changed=%zu\n", subtype, changed);
                }
                if (type == 5 && subtype == 45) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 581 || changed < 20u) goto cleanup;
                    printf("CSB V2.2 F31 complete Firestaff viewport: changed=%zu\n", changed);
                }
                if (type == 10 && subtype == 50) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 577 || changed < 20u) goto cleanup;
                    printf("CSB V2.2 F31 Magnifier viewport: changed=%zu\n", changed);
                }
                if (type == 10 && subtype == 49) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 576 || changed < 20u) goto cleanup;
                    if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            576)) goto cleanup;
                    printf("CSB V2.2 F31 Lock Picks viewport: changed=%zu\n", changed);
                }
                if (type == 10 && subtype == 48) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 574 || changed < 20u) goto cleanup;
                    if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            574)) goto cleanup;
                    printf("CSB V2.2 F31 Choker viewport: changed=%zu\n", changed);
                }
                if (type == 10 && subtype == 46) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 572 || changed < 20u) goto cleanup;
                    printf("CSB V2.2 F31 Rabbit foot viewport: changed=%zu\n", changed);
                }
                if (type == 10 && subtype == 45) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 571 || changed < 20u) goto cleanup;
                    printf("CSB V2.2 F31 Rope viewport: changed=%zu\n", changed);
                }
                if (type == 10 && subtype == 44) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 563 || changed < 20u) goto cleanup;
                    if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            563)) goto cleanup;
                    printf("CSB V2.2 F31 Mirror of Dawn viewport: changed=%zu\n", changed);
                }
                if (type == 10 && subtype == 39) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 557 || changed < 20u) goto cleanup;
                    if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            557)) goto cleanup;
                    printf("CSB V2.2 F31 Moonstone viewport: changed=%zu\n", changed);
                }
                if (type == 10 && (subtype == 40 || subtype == 41)) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 558 || changed < 20u) goto cleanup;
                    /* The two G045 inventory icons share G558. The preceding
                     * subtype 40 distance check left its D1 frame in first. */
                    if (subtype == 41 && memcmp(first, second, pixels)) goto cleanup;
                    if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            558)) goto cleanup;
                    printf("CSB V2.2 F31 Pendant viewport %d: changed=%zu\n", subtype, changed);
                }
                if (type == 10 && (subtype == 42 || subtype == 43)) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != (subtype == 42 ? 578 : 562) || changed < 20u) goto cleanup;
                    printf("CSB V2.2 F31 Magical Box viewport %d: changed=%zu\n", subtype, changed);
                }
                if (type == 10 && subtype == 4) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 539 || changed < 20u) goto cleanup;
                    if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            539)) goto cleanup;
                    printf("CSB V2.2 F31 Ashes viewport: changed=%zu\n", changed);
                }
                if (type == 10 && (subtype == 5 || subtype == 52)) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 540 || changed < 20u) goto cleanup;
                    printf("CSB V2.2 F31 Bones viewport %d: changed=%zu\n", subtype, changed);
                }
                if (type == 10 && (subtype == 2 || subtype == 3 || subtype == 37 || subtype == 38)) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 514 || changed < 20u) goto cleanup;
                    printf("CSB V2.2 F31 Amulet viewport %d: changed=%zu\n", subtype, changed);
                }
                if (type == 10 && subtype >= 9 && subtype <= 24) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != (subtype <= 16 ? 517 : 561) || changed < 20u)
                        goto cleanup;
                    printf("CSB V2.2 F31 Key viewport %d: changed=%zu\n", subtype, changed);
                }
                if (type == 10 && subtype == 1) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 505 || changed < 20u) goto cleanup;
                    printf("CSB V2.2 F31 Waterskin viewport: changed=%zu\n", changed);
                }
                if (type == 10 && subtype >= 6 && subtype <= 8) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != (subtype == 7 ? 582 : 503) || changed < 20u)
                        goto cleanup;
                    printf("CSB V2.2 F31 Coin viewport %d: changed=%zu\n", subtype, changed);
                }
                if (type == 10 && (subtype == 47 || subtype == 51)) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 573 || changed < 20u ||
                        !check_fixed_item_projection(graphics, graphics_size, 573, actor_packet))
                        goto cleanup;
                    if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            573)) goto cleanup;
                    printf("CSB V2.2 F31 G573 viewport %d: changed=%zu\n", subtype, changed);
                }
                if (type == 5 && subtype == 16) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 541 || changed < 20u ||
                        !check_fixed_item_projection(graphics, graphics_size, 541, actor_packet))
                        goto cleanup;
                    if (!check_floor_distance(&viewport, profile, runtime, initial_palette,
                            view_projection, first, second, saved, group_record, old_next,
                            541)) goto cleanup;
                    printf("CSB V2.2 F31 Vorpal Blade viewport: changed=%zu\n", changed);
                }
                if (type == 5 && (subtype == 20 || subtype == 21)) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 520 || changed < 20u) goto cleanup;
                    if (subtype == 20) memcpy(first, second, pixels);
                    else {
                        if (memcmp(first, second, pixels) ||
                            !check_fixed_item_projection(graphics, graphics_size, 520, actor_packet) ||
                            !check_floor_distance(&viewport, profile, runtime, initial_palette,
                                view_projection, first, second, saved, group_record, old_next,
                                520)) goto cleanup;
                        printf("CSB V2.2 F31 shared mace volume: difference=0 changed=%zu\n", changed);
                    }
                }
                if (type == 5 && subtype == 22) {
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != 532 || changed < 20u) goto cleanup;
                    const char *capture = getenv("FIRESTAFF_CSB_V22_MORNINGSTAR_CAPTURE");
                    if (capture) {
                        CSB_V22_GLViewport bundle = {0};
                        SDL_unsetenv_unsafe("FIRESTAFF_CSB_PBR_DIR");
                        SDL_unsetenv_unsafe("FIRESTAFF_CSB_HDRI");
                        int drawn = csb_v22_gl_viewport_open(&bundle, WIDTH, HEIGHT,
                                profile, initial_palette) &&
                            csb_v22_gl_viewport_draw(&bundle, profile, runtime,
                                initial_palette, view_projection, first, pixels,
                                WIDTH * 4, &viewport_quads);
                        csb_v22_gl_viewport_close(&bundle);
                        SDL_setenv_unsafe("FIRESTAFF_CSB_PBR_DIR", "", 1);
                        SDL_setenv_unsafe("FIRESTAFF_CSB_HDRI", "", 1);
                        if (!drawn || !write_capture(capture, first)) goto cleanup;
                    }
                    printf("CSB V2.2 F31 Morningstar viewport: changed=%zu\n", changed);
                }
                if (changed < minimum_changed) minimum_changed = changed;
                invisible += changed == 0;
                ++decoded;
            }
            group_record[0] = old_next[0];
            group_record[1] = old_next[1];
            dungeon.thing_type_counts[type] = old_count;
            dungeon.thing_data_bases[type] = old_base;
            if (!csb_v22_gl_viewport_draw(
                    &viewport, profile, runtime, initial_palette,
                    view_projection, second, pixels, WIDTH * 4,
                    &viewport_quads) ||
                memcmp(saved, second, pixels) != 0) {
                fprintf(stderr, "Floor sweep restore failed after type %d\n", type);
                goto cleanup;
            }
        }
        if (decoded != 180 || invisible != 0) {
            fprintf(stderr, "Floor sweep decoded=%d invisible=%d\n", decoded, invisible);
            goto cleanup;
        }
        printf("CSB V2.2 all original floor objects: drawn=%d min_changed=%zu restored=yes\n",
               decoded, minimum_changed);
    }
    {
        uint8_t *expanded, *group_record;
        size_t crowded_viewport_changed = 0;
        size_t pile_difference = 0;
        int old_size = dungeon.raw_size;
        int old_base = dungeon.thing_data_bases[8];
        int old_count = dungeon.thing_type_counts[8];
        uint8_t old_next[2];
        int object;
        if (old_count != 0 || old_size < 1 || old_size > 16000000 ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, saved, pixels, WIDTH * 4,
                &viewport_quads) ||
            !(expanded = (uint8_t *)realloc(
                  dungeon.raw_data, (size_t)old_size + 36u))) goto cleanup;
        dungeon.raw_data = expanded;
        dungeon.raw_size = old_size + 36;
        dungeon.thing_data_bases[8] = old_size;
        dungeon.thing_type_counts[8] = 9;
        group_record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            &dungeon, 0x1003u, NULL, NULL, NULL);
        if (!group_record || group_record[0] != 0xfeu ||
            group_record[1] != 0xffu) goto cleanup;
        old_next[0] = group_record[0];
        old_next[1] = group_record[1];
        for (object = 0; object < 9; ++object) {
            uint16_t next = object == 8 ? 0xfffeu :
                (uint16_t)(0x2000u | (unsigned)(object + 1));
            uint8_t *record = expanded + old_size + object * 4;
            record[0] = (uint8_t)next;
            record[1] = (uint8_t)(next >> 8);
            record[2] = 0;
            record[3] = 0; /* nine C08 subtype-0 floor potions */
        }
        group_record[0] = 0x00u;
        group_record[1] = 0x20u;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            crowded_viewport_changed +=
                memcmp(saved + i, second + i, 3u) != 0;
        if (!write_capture(getenv("FIRESTAFF_CSB_V22_PILE_CAPTURE"),
                           second)) goto cleanup;
        expanded[old_size] = 0xfeu;
        expanded[old_size + 1] = 0xffu;
        if (!csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, first, pixels, WIDTH * 4,
                &viewport_quads)) goto cleanup;
        for (i = 0; i < pixels; i += 4u)
            pile_difference +=
                memcmp(first + i, second + i, 3u) != 0;
        group_record[0] = old_next[0];
        group_record[1] = old_next[1];
        dungeon.thing_type_counts[8] = old_count;
        dungeon.thing_data_bases[8] = old_base;
        if (crowded_viewport_changed < 20u || pile_difference < 20u ||
            !csb_v22_gl_viewport_draw(
                &viewport, profile, runtime, initial_palette,
                view_projection, second, pixels, WIDTH * 4,
                &viewport_quads) ||
            memcmp(saved, second, pixels) != 0) goto cleanup;
        printf("CSB V2.2 crowded original viewport: nine potions changed=%zu pile_delta=%zu restored=yes\n",
               crowded_viewport_changed, pile_difference);
    }
    printf("CSB V2.2 reusable GL: door=%d entrance=%d active=%d actors=%d uploads=%llu changed=%zu transitions=%zu palette_changed=%zu atmosphere_changed=%zu bloom_changed=%zu contact_changed=%zu viewport_contact_changed=%zu reflection_changed=%zu diffuse_ibl_changed=%zu integrated_reflection_changed=%zu temporal_changed=%zu temporal_blend_changed=%zu camera_reprojection_changed=%zu motion_blur_changed=%zu actor_motion_blur_changed=%zu actor_reorder=exact/duplicate-rejected viewport_temporal_changed=%zu viewport_motion_changed=%zu exposure_changed=%zu actor_changed=%zu group_changed=%zu active_changed=%zu turn_changed=%zu rock_changed=%zu rock_attack_changed=%zu scroll_changed=%zu scroll_viewport_changed=%zu potion_viewport_changed=%zu chest_viewport_changed=%zu viewport=door/entrance/palette/invalid/unresolved-gate/active-mummy/rockpile restored=yes\n",
           quads, entrance_quads, active_quads, active_actor_count,
           (unsigned long long)cached_uploads,
           changed, transitions, palette_changed,
           atmosphere_changed, bloom_changed, contact_changed,
           viewport_contact_changed,
           reflection_changed,
           diffuse_ibl_changed, integrated_reflection_changed,
           temporal_changed, temporal_blend_changed,
           camera_reprojection_changed, motion_blur_changed,
           actor_motion_blur_changed,
           viewport_temporal_changed, viewport_motion_changed,
           exposure_changed, actor_changed,
           group_changed, active_changed, turn_changed, rock_changed,
           rock_attack_changed, scroll_changed, scroll_viewport_changed,
           potion_viewport_changed, chest_viewport_changed);
    ok = 1;
cleanup:
    if (!ok) fprintf(stderr, "FAIL: reusable CSB V2.2 GL original-media probe: %s\n",
                     SDL_GetError());
    csb_v22_gl_renderer_destroy(&renderer);
    csb_v22_gl_session_close(&session);
    csb_v22_gl_viewport_close(&viewport);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    csb_v22_live_material_free_f31(material);
    csb_v22_live_material_free_f31(recolored);
    if (runtime_initialized) {
        runtime->dungeon_handle = NULL;
        csb_v1_runtime_cleanup(runtime);
    }
    csb_v1_dungeon_free(&dungeon);
    free(first); free(second); free(saved); free(profile); free(runtime);
    free(mummy_mesh); free(actor_packet); free(group_packets);
    free(graphics); free(executable);
    return skipped ? 77 : ok ? 0 : 1;
}

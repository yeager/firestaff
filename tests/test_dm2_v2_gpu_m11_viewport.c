#include "dm2_v2_gpu_frame_owner.h"
#include "dm2_v2_gpu_rgba_material.h"
#include "dm2_v2_live_scene.h"
#include "render_sdl_m11.h"

#include <SDL3/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_shader(const char *path, size_t *size)
{
    FILE *file;
    long length;
    uint8_t *bytes;
    if (!path || !size || !(file = fopen(path, "rb"))) return NULL;
    if (fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) <= 0 || length > 1024 * 1024 ||
        fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    bytes = malloc((size_t)length);
    if (!bytes || fread(bytes, 1u, (size_t)length, file) != (size_t)length) {
        free(bytes);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *size = (size_t)length;
    return bytes;
}

static int pixel_is(SDL_Renderer *renderer, int x, int y,
                    uint8_t red, uint8_t green, uint8_t blue)
{
    SDL_Surface *surface = SDL_RenderReadPixels(renderer, NULL);
    uint8_t r = 0u, g = 0u, b = 0u, a = 0u;
    int ok = surface && SDL_ReadSurfacePixel(surface, x, y, &r, &g, &b, &a) &&
        r == red && g == green && b == blue && a == 255u;
    if (surface) SDL_DestroySurface(surface);
    return ok;
}

static int read_rgb(SDL_Renderer *renderer, int x, int y, uint8_t rgb[3])
{
    SDL_Surface *surface = SDL_RenderReadPixels(renderer, NULL);
    uint8_t alpha = 0u;
    int ok = surface && SDL_ReadSurfacePixel(surface, x, y,
        &rgb[0], &rgb[1], &rgb[2], &alpha) && alpha == 255u;
    if (surface) SDL_DestroySurface(surface);
    return ok;
}

static int draw_face_material(DM2_V2_GPUFrameOwner *owner,
    const DM2_V2_GPUSceneFrame *frame, const DM2_V2_SceneMesh *mesh,
    const DM2_V2_GPUSceneFaceMaterial *material, SDL_Texture *wrapped,
    SDL_Renderer *renderer, const uint8_t *framebuffer, uint8_t rgb[3])
{
    DM2_V2_GPUSceneFaceMaterials materials = {0};
    SDL_GPUCommandBuffer *commands;
    if (!owner || !frame || !mesh || !material || !wrapped || !renderer ||
        !framebuffer || !rgb) return 0;
    materials.faces[0][5] = *material;
    commands = SDL_AcquireGPUCommandBuffer(owner->device);
    if (!commands) return 0;
    if (!dm2_v2_gpu_scene_draw_mesh_materials(&owner->scene, commands,
            owner->color, frame, mesh, &materials)) {
        SDL_CancelGPUCommandBuffer(commands);
        return 0;
    }
    return SDL_SubmitGPUCommandBuffer(commands) &&
        M11_Render_SetNextViewportTexture(wrapped, 0, 40, 224, 136) ==
            M11_RENDER_OK &&
        M11_Render_PresentIndexed(framebuffer, 320, 200) == M11_RENDER_OK &&
        read_rgb(renderer, 112, 108, rgb);
}

int main(int argc, char **argv)
{
    static const float projection[16] = {
        1, 0, 0, 0, 0, 1, 0, 0,
        0, 0, 0.25f, 0, 0, 0, 0.25f, 1
    };
    uint8_t framebuffer[M11_FB_BYTES];
    uint8_t palette[256][3] = {{0}};
    uint8_t *vertex_code = NULL, *fragment_code = NULL;
    uint8_t *wall_vertex = NULL, *wall_fragment = NULL;
    size_t vertex_size = 0u, fragment_size = 0u;
    size_t wall_vertex_size = 0u, wall_fragment_size = 0u;
    SDL_Renderer *renderer = NULL;
    SDL_GPUDevice *device;
    SDL_Texture *wrapped;
    DM2_V2_GPUFrameOwner owner = {0};
    DM2_V2_GPUSceneShaders shaders = {0};
    DM2_V2_GPUSceneFrame frame = {0};
    DM2_V2_LiveScene live_scene = {0};
    DM2_V2_LiveWallBatch walls = {0};
    DM2_V2_SceneCells wall_cells = {0};
    DM2_V2_WallMaterialSnapshot wall = {0};
    SDL_GPUTexture *pbr_albedo = NULL, *pbr_normal = NULL;
    SDL_GPUTexture *pbr_roughness = NULL, *pbr_filter = NULL;
    DM2_V2_GPUSceneFaceMaterial pbr_face = {0};
    DM2_V2_GPUSceneFaceMaterials empty_faces = {0};
    static const uint8_t tilted_normal[4] = {255u, 128u, 128u, 255u};
    static const uint8_t matte_roughness[4] = {64u, 64u, 64u, 255u};
    static const uint8_t filter_rgba[16] = {
        255u, 0u, 0u, 255u, 0u, 0u, 0u, 255u,
        0u, 0u, 0u, 255u, 0u, 0u, 0u, 255u
    };
    uint8_t wall_rgba[16] = {
        128, 64, 32, 255, 128, 64, 32, 255,
        128, 64, 32, 255, 128, 64, 32, 255
    };
    uint8_t unfogged[3], fogged[3];
    uint8_t flat_face[3], textured_face[3];
    uint8_t pbr_flat[3], pbr_bumped[3], pbr_mapped[3];
    uint8_t pbr_nearest[3], pbr_linear[3];
    uint64_t cache_epoch_before = 0u;
    int result = 1;

    vertex_code = read_shader(getenv("FIRESTAFF_DM2_SCENE_VERT_SPV"),
                              &vertex_size);
    fragment_code = read_shader(getenv("FIRESTAFF_DM2_SCENE_FRAG_SPV"),
                                &fragment_size);
    wall_vertex = read_shader(getenv("FIRESTAFF_DM2_WALL_PANEL_VERT_SPV"),
                              &wall_vertex_size);
    wall_fragment = read_shader(getenv("FIRESTAFF_DM2_WALL_PANEL_FRAG_SPV"),
                                &wall_fragment_size);
    if (!vertex_code || !fragment_code || !wall_vertex ||
        !wall_fragment) goto done;
    memset(framebuffer, 1, sizeof(framebuffer));
    palette[1][0] = palette[1][1] = palette[1][2] = 255u;
    if (M11_Render_InitWithWindowMode(320, 200, M11_SCALE_STRETCH,
            M11_WINDOW_MODE_WINDOWED) != M11_RENDER_OK) {
        result = 77;
        goto done;
    }
    renderer = M11_Render_GetRenderer();
    if (argc > 1 && strcmp(argv[1], "--software-fallback") == 0) {
        live_scene.viewport_rect = (DM2_V1_InterfaceRect){0, 40, 224, 136};
        live_scene.viewport_raw4_hash = 1u;
        live_scene.viewport_receipt_hash = 1u;
        live_scene.mesh.source_hash = 1u;
        live_scene.mesh.count = 1u;
        if (!renderer || !SDL_GetRendererName(renderer) ||
            strcmp(SDL_GetRendererName(renderer), "software") != 0 ||
            M11_Render_QueueDm2V2GpuScene(&live_scene) ||
            M11_Render_SetIndexedPaletteRgb8(palette) != M11_RENDER_OK ||
            M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
            !pixel_is(renderer, 112, 108, 255, 255, 255)) goto done;
        puts("PASS: software renderer retains indexed DM2 viewport");
        result = 0;
        goto done;
    }
    if (!renderer || !SDL_GetRendererName(renderer) ||
        strcmp(SDL_GetRendererName(renderer), SDL_GPU_RENDERER) != 0) {
        result = 77;
        goto done;
    }
    device = SDL_GetPointerProperty(SDL_GetRendererProperties(renderer),
                                    SDL_PROP_RENDERER_GPU_DEVICE_POINTER, NULL);
    if (!device || !(SDL_GetGPUShaderFormats(device) &
                     SDL_GPU_SHADERFORMAT_SPIRV)) {
        result = 77;
        goto done;
    }
    shaders.vertex_code = vertex_code;
    shaders.vertex_size = vertex_size;
    shaders.fragment_code = fragment_code;
    shaders.fragment_size = fragment_size;
    shaders.format = SDL_GPU_SHADERFORMAT_SPIRV;
    if (!dm2_v2_gpu_frame_owner_init(&owner, renderer, 224u, 136u,
            &shaders)) goto done;
    wrapped = dm2_v2_gpu_frame_owner_texture(&owner, renderer);
    if (!wrapped) goto done;
    memcpy(frame.view_projection, projection, sizeof(projection));
    frame.albedo_metallic[0] = frame.albedo_metallic[1] =
        frame.albedo_metallic[2] = 0.7f;
    frame.roughness_exposure[0] = 0.5f;
    frame.roughness_exposure[1] = 1.0f;
    frame.camera_position[2] = 2.0f;
    frame.light_position_intensity[2] = 2.0f;
    frame.light_position_intensity[3] = 10.0f;
    frame.light_color[0] = frame.light_color[1] = frame.light_color[2] = 1.0f;
    if (!dm2_v2_gpu_frame_owner_draw(&owner, &frame, NULL)) goto done;
    if (M11_Render_SetIndexedPaletteRgb8(palette) != M11_RENDER_OK ||
        M11_Render_SetScaleFilter(M11_SCALE_FILTER_NEAREST) != M11_RENDER_OK ||
        M11_Render_SetNextViewportTexture(wrapped, 0, 40, 224, 136) !=
            M11_RENDER_OK ||
        M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
        !pixel_is(renderer, 0, 39, 255, 255, 255) ||
        pixel_is(renderer, 112, 108, 255, 255, 255) ||
        !pixel_is(renderer, 2, 42, 255, 255, 255) ||
        !pixel_is(renderer, 224, 108, 255, 255, 255)) goto done;
    if (M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
        !pixel_is(renderer, 112, 108, 255, 255, 255)) goto done;
    live_scene.viewport_rect = (DM2_V1_InterfaceRect){0, 40, 224, 136};
    live_scene.viewport_raw4_hash = 1u;
    live_scene.viewport_receipt_hash = 1u;
    live_scene.mesh.source_hash = 1u;
    live_scene.mesh.count = 1u;
    live_scene.mesh.instances[0].kind = DM2_V2_SCENE_MESH_WALL;
    live_scene.mesh.instances[0].face_mask = DM2_V2_SCENE_FACE_NEG_Z;
    live_scene.mesh.instances[0].center[2] = 0.0f;
    live_scene.mesh.instances[0].size[0] = 1.0f;
    live_scene.mesh.instances[0].size[1] = 1.0f;
    live_scene.mesh.instances[0].size[2] = 1.0f;
    if (!M11_Render_QueueDm2V2GpuScene(&live_scene) ||
        M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
        !pixel_is(renderer, 112, 108, 255, 255, 255)) goto done;
    live_scene.mesh.instances[0].center[2] = 1.0f;
    live_scene.mesh.instances[0].size[0] = 0.5f;
    live_scene.mesh.instances[0].size[1] = 0.5f;
    live_scene.mesh.instances[0].size[2] = 0.5f;
    if (!M11_Render_QueueDm2V2GpuScene(&live_scene) ||
        M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
        pixel_is(renderer, 112, 108, 255, 255, 255) ||
        !pixel_is(renderer, 2, 42, 255, 255, 255) ||
        !pixel_is(renderer, 224, 108, 255, 255, 255) ||
        M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
        !pixel_is(renderer, 112, 108, 255, 255, 255)) goto done;
    if (!dm2_v2_gpu_frame_owner_draw(&owner, &frame, NULL) ||
        M11_Render_SetNextViewportTexture(wrapped, 0, 40, 224, 136) !=
            M11_RENDER_OK ||
        M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
        !read_rgb(renderer, 112, 108, unfogged)) goto done;
    frame.fog_color_density[0] = 0.1f;
    frame.fog_color_density[1] = 0.08f;
    frame.fog_color_density[2] = 0.06f;
    frame.fog_color_density[3] = 0.5f;
    if (!dm2_v2_gpu_frame_owner_draw(&owner, &frame, NULL) ||
        M11_Render_SetNextViewportTexture(wrapped, 0, 40, 224, 136) !=
            M11_RENDER_OK ||
        M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
        !read_rgb(renderer, 112, 108, fogged) ||
        memcmp(unfogged, fogged, sizeof(fogged)) == 0) goto done;
    wall.rgba = wall_rgba;
    wall.rgba_size = sizeof(wall_rgba);
    wall.width = wall.height = 2u;
    wall.source_width = wall.source_height = 2u;
    wall.destination_x = wall.destination_y = 8u;
    wall.destination_width = wall.destination_height = 2u;
    wall.rgb8_hash = 1u;
    walls.panels[0] = &wall;
    walls.count = 1u;
    walls.mask = 1u;
    walls.frame_generation = 1u;
    walls.map_load_token = 1u;
    walls.palette_hash = 1u;
    walls.wall_plan_hash = 1u;
    walls.rgb8_hash = 1u;
    live_scene.mesh.count = 0u;
    if (!dm2_v2_gpu_frame_owner_draw_with_walls(&owner, &frame,
            &live_scene.mesh, &walls, NULL, wall_vertex, wall_vertex_size,
            wall_fragment, wall_fragment_size) ||
        M11_Render_SetNextViewportTexture(wrapped, 0, 40, 224, 136) !=
            M11_RENDER_OK ||
        M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
        !pixel_is(renderer, 8, 48, 128, 64, 32) ||
        !pixel_is(renderer, 12, 48, 255, 255, 255) ||
        !pixel_is(renderer, 8, 39, 255, 255, 255) ||
        owner.wall_cache.uploads != 1u) goto done;
    if (!dm2_v2_gpu_frame_owner_draw_with_walls(&owner, &frame,
            &live_scene.mesh, &walls, NULL, wall_vertex, wall_vertex_size,
            wall_fragment, wall_fragment_size) ||
        owner.wall_cache.uploads != 1u ||
        M11_Render_SetNextViewportTexture(wrapped, 0, 40, 224, 136) !=
            M11_RENDER_OK ||
        M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
        !pixel_is(renderer, 8, 48, 128, 64, 32)) goto done;
    cache_epoch_before = owner.wall_cache.entries[0].last_epoch;
    wall_rgba[0] = 64u;
    walls.count = 2u;
    if (dm2_v2_gpu_frame_owner_draw_with_walls(&owner, &frame,
            &live_scene.mesh, &walls, NULL, wall_vertex, wall_vertex_size,
            wall_fragment, wall_fragment_size) ||
        owner.wall_cache.uploads != 1u || owner.wall_cache.count != 1u)
        goto done;
    walls.count = 1u;
    live_scene.mesh.source_hash = 0u;
    if (dm2_v2_gpu_frame_owner_draw_with_walls(&owner, &frame,
            &live_scene.mesh, &walls, NULL, wall_vertex, wall_vertex_size,
            wall_fragment, wall_fragment_size) ||
        owner.wall_cache.uploads != 1u || owner.wall_cache.count != 1u ||
        owner.wall_cache.entries[0].last_epoch != cache_epoch_before)
        goto done;
    wall_rgba[0] = 128u;
    if (dm2_v2_gpu_frame_owner_draw_with_walls(&owner, &frame,
            &live_scene.mesh, &walls, NULL, wall_vertex, wall_vertex_size,
            wall_fragment, wall_fragment_size) ||
        owner.wall_cache.uploads != 1u || owner.wall_cache.count != 1u ||
        owner.wall_cache.entries[0].last_epoch != cache_epoch_before)
        goto done;
    live_scene.mesh.source_hash = 1u;
    live_scene.mesh.count = 1u;
    live_scene.mesh.instances[0].center[2] = 1.0f;
    live_scene.mesh.instances[0].size[0] = 0.5f;
    live_scene.mesh.instances[0].size[1] = 0.5f;
    live_scene.mesh.instances[0].size[2] = 0.5f;
    live_scene.mesh.instances[0].face_mask = DM2_V2_SCENE_FACE_NEG_Z;
    frame.camera_position[2] = -0.5f;
    frame.light_position_intensity[2] = -0.5f;
    frame.fog_color_density[3] = 0.0f;
    {
        SDL_GPUCommandBuffer *commands = SDL_AcquireGPUCommandBuffer(owner.device);
        if (!commands) goto done;
        if (!dm2_v2_gpu_scene_draw_mesh_materials(&owner.scene, commands,
                owner.color, &frame, &live_scene.mesh, &empty_faces)) {
            SDL_CancelGPUCommandBuffer(commands);
            goto done;
        }
        if (!SDL_SubmitGPUCommandBuffer(commands) ||
            M11_Render_SetNextViewportTexture(wrapped, 0, 40, 224, 136) !=
                M11_RENDER_OK ||
            M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
            !pixel_is(renderer, 112, 108, 255, 255, 255)) goto done;
    }
    if (!dm2_v2_gpu_frame_owner_draw_with_walls(&owner, &frame,
            &live_scene.mesh, &walls, NULL, wall_vertex, wall_vertex_size,
            wall_fragment, wall_fragment_size) ||
        M11_Render_SetNextViewportTexture(wrapped, 0, 40, 224, 136) !=
            M11_RENDER_OK ||
        M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
        !read_rgb(renderer, 112, 108, flat_face)) goto done;
    wall.skproject_cell = 19u;
    walls.mask = UINT32_C(1) << 19;
    walls.pose_valid = 1u;
    wall_cells.source_hash = live_scene.mesh.source_hash;
    if (!dm2_v2_gpu_frame_owner_draw_with_walls(&owner, &frame,
            &live_scene.mesh, &walls, &wall_cells,
            wall_vertex, wall_vertex_size,
            wall_fragment, wall_fragment_size) ||
        M11_Render_SetNextViewportTexture(wrapped, 0, 40, 224, 136) !=
            M11_RENDER_OK ||
        M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
        !pixel_is(renderer, 112, 108, 255, 255, 255) ||
        !pixel_is(renderer, 8, 48, 128, 64, 32)) goto done;
    wall.skproject_cell = 3u;
    wall_rgba[4] = 128u;
    wall_rgba[5] = 64u;
    wall_rgba[6] = 32u;
    wall.source_x = 1u;
    wall.source_width = wall.source_height = 1u;
    walls.mask = UINT32_C(1) << 3;
    wall_cells.valid_count = 1u;
    wall_cells.cells[7].valid = 1u;
    wall_cells.cells[7].square_type = 0;
    wall_cells.cells[7].map_y = -1;
    live_scene.mesh.instances[0].source_y = -1;
    if (!dm2_v2_gpu_frame_owner_draw_with_walls(&owner, &frame,
            &live_scene.mesh, &walls, &wall_cells,
            wall_vertex, wall_vertex_size,
            wall_fragment, wall_fragment_size) ||
        M11_Render_SetNextViewportTexture(wrapped, 0, 40, 224, 136) !=
            M11_RENDER_OK ||
        M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
        !read_rgb(renderer, 112, 108, textured_face) ||
        memcmp(flat_face, textured_face, sizeof(flat_face)) == 0 ||
        abs((int)textured_face[0] - 128) > 1 ||
        abs((int)textured_face[1] - 64) > 1 ||
        abs((int)textured_face[2] - 32) > 1)
        goto done;
    frame.light_position_intensity[3] = 0.0f;
    frame.roughness_exposure[1] = 0.0f;
    frame.fog_color_density[3] = 1.0f;
    if (!dm2_v2_gpu_frame_owner_draw_with_walls(&owner, &frame,
            &live_scene.mesh, &walls, &wall_cells,
            wall_vertex, wall_vertex_size,
            wall_fragment, wall_fragment_size) ||
        M11_Render_SetNextViewportTexture(wrapped, 0, 40, 224, 136) !=
            M11_RENDER_OK ||
        M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
        !read_rgb(renderer, 112, 108, textured_face) ||
        abs((int)textured_face[0] - 128) > 1 ||
        abs((int)textured_face[1] - 64) > 1 ||
        abs((int)textured_face[2] - 32) > 1)
        goto done;
    frame.light_position_intensity[3] = 10.0f;
    frame.roughness_exposure[1] = 1.0f;
    frame.fog_color_density[3] = 0.0f;
    pbr_albedo = dm2_v2_gpu_rgba_material_upload(owner.device,
        wall_rgba, 2u, 2u, sizeof(wall_rgba));
    pbr_normal = dm2_v2_gpu_rgba_material_upload_format(owner.device,
        tilted_normal, 1u, 1u, sizeof(tilted_normal),
        SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM);
    pbr_roughness = dm2_v2_gpu_rgba_material_upload_format(owner.device,
        matte_roughness, 1u, 1u, sizeof(matte_roughness),
        SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM);
    if (!pbr_albedo || !pbr_normal || !pbr_roughness) goto done;
    pbr_face.texture = pbr_albedo;
    pbr_face.mode = DM2_V2_GPU_SCENE_MATERIAL_PBR;
    pbr_face.uv_rect[2] = pbr_face.uv_rect[3] = 1.0f;
    frame.albedo_metallic[3] = 1.0f;
    if (!draw_face_material(&owner, &frame, &live_scene.mesh, &pbr_face,
            wrapped, renderer, framebuffer, pbr_flat)) goto done;
    pbr_face.normal_texture = pbr_normal;
    if (!draw_face_material(&owner, &frame, &live_scene.mesh, &pbr_face,
            wrapped, renderer, framebuffer, pbr_bumped) ||
        memcmp(pbr_flat, pbr_bumped, sizeof(pbr_flat)) == 0) goto done;
    pbr_face.normal_texture = NULL;
    pbr_face.roughness_texture = pbr_roughness;
    if (!draw_face_material(&owner, &frame, &live_scene.mesh, &pbr_face,
            wrapped, renderer, framebuffer, pbr_mapped) ||
        memcmp(pbr_flat, pbr_mapped, sizeof(pbr_flat)) == 0) goto done;
    pbr_filter = dm2_v2_gpu_rgba_material_upload(owner.device,
        filter_rgba, 2u, 2u, sizeof(filter_rgba));
    if (!pbr_filter) goto done;
    pbr_face.roughness_texture = NULL;
    pbr_face.texture = pbr_filter;
    {
        SDL_GPUSampler *linear = owner.scene.pbr_sampler;
        owner.scene.pbr_sampler = owner.scene.material_sampler;
        int nearest_ok = draw_face_material(&owner, &frame, &live_scene.mesh,
            &pbr_face, wrapped, renderer, framebuffer, pbr_nearest);
        owner.scene.pbr_sampler = linear;
        if (!nearest_ok ||
            !draw_face_material(&owner, &frame, &live_scene.mesh, &pbr_face,
                wrapped, renderer, framebuffer, pbr_linear) ||
            abs((int)pbr_linear[0] - (int)pbr_nearest[0]) < 3) {
            fprintf(stderr, "PBR filtering: nearest=%u linear=%u\n",
                pbr_nearest[0], pbr_linear[0]);
            goto done;
        }
    }
    frame.albedo_metallic[3] = 0.0f;
    /* A live accepted V1 plane is already under the alpha-composited scene.
     * Until it has a source-backed 3D projection, its flat slab must not
     * cover those pixels. Standalone mesh drawing retains its floor. */
    live_scene.mesh.instances[0].kind = DM2_V2_SCENE_MESH_FLOOR;
    live_scene.mesh.instances[0].face_mask = DM2_V2_SCENE_FACE_POS_Y;
    live_scene.mesh.instances[0].center[1] = -0.525f;
    live_scene.mesh.instances[0].size[0] = 1.0f;
    live_scene.mesh.instances[0].size[1] = 0.05f;
    live_scene.mesh.instances[0].size[2] = 1.0f;
    memset(frame.view_projection, 0, sizeof(frame.view_projection));
    frame.view_projection[0] = 136.0f / 224.0f;
    frame.view_projection[5] = 1.0f;
    frame.view_projection[10] = 6.0f / 5.9f;
    frame.view_projection[11] = 1.0f;
    frame.view_projection[14] = (6.0f / 5.9f) * 0.5f - 0.6f / 5.9f;
    frame.view_projection[15] = 0.5f;
    if (!dm2_v2_gpu_frame_owner_draw(&owner, &frame, &live_scene.mesh) ||
        M11_Render_SetNextViewportTexture(wrapped, 0, 40, 224, 136) !=
            M11_RENDER_OK ||
        M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
        pixel_is(renderer, 112, 132, 255, 255, 255)) goto done;
    wall.skproject_cell = 19u;
    walls.mask = UINT32_C(1) << 19;
    if (!dm2_v2_gpu_frame_owner_draw_with_walls(&owner, &frame,
            &live_scene.mesh, &walls, &wall_cells,
            wall_vertex, wall_vertex_size,
            wall_fragment, wall_fragment_size) ||
        M11_Render_SetNextViewportTexture(wrapped, 0, 40, 224, 136) !=
            M11_RENDER_OK ||
        M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
        !pixel_is(renderer, 112, 132, 255, 255, 255)) goto done;
    /* A higher-resolution target must accept the same logical wall batch. */
    if (!SDL_WaitForGPUIdle(owner.device)) {
        fputs("FAIL: GPU idle before scaled target test\n", stderr);
        goto done;
    }
    dm2_v2_gpu_frame_owner_destroy(&owner);
    if (!dm2_v2_gpu_frame_owner_init_scaled(&owner, renderer, 224u, 136u,
            3u, &shaders)) {
        fprintf(stderr, "FAIL: scaled target initialization: %s\n", SDL_GetError());
        goto done;
    }
    {
        float width = 0.0f, height = 0.0f;
        wrapped = dm2_v2_gpu_frame_owner_texture(&owner, renderer);
        if (!wrapped || !SDL_GetTextureSize(wrapped, &width, &height) ||
            width != 672.0f || height != 408.0f ||
            !dm2_v2_gpu_frame_owner_draw_with_walls(&owner, &frame,
                &live_scene.mesh, &walls, &wall_cells,
                wall_vertex, wall_vertex_size,
                wall_fragment, wall_fragment_size) ||
            M11_Render_SetNextViewportTexture(wrapped, 0, 40, 224, 136) !=
                M11_RENDER_OK ||
            M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
            !pixel_is(renderer, 8, 48, 128, 64, 32) ||
            !pixel_is(renderer, 8, 39, 255, 255, 255)) {
            fputs("FAIL: scaled target dimensions or wall draw\n", stderr);
            goto done;
        }
    }
    result = 0;
done:
    M11_Render_ClearNextViewportTexture();
    if (owner.device) SDL_WaitForGPUIdle(owner.device);
    if (pbr_albedo) SDL_ReleaseGPUTexture(device, pbr_albedo);
    if (pbr_normal) SDL_ReleaseGPUTexture(device, pbr_normal);
    if (pbr_roughness) SDL_ReleaseGPUTexture(device, pbr_roughness);
    if (pbr_filter) SDL_ReleaseGPUTexture(device, pbr_filter);
    dm2_v2_gpu_frame_owner_destroy(&owner);
    M11_Render_Shutdown();
    if (result == 0 && !(argc > 1 &&
            strcmp(argv[1], "--software-fallback") == 0)) {
        /* Recreate the SDL renderer after the preview owner has been used.
         * The next queue must create a new same-device owner rather than
         * retaining a wrapped texture from the destroyed renderer. */
        live_scene.mesh.instances[0].kind = DM2_V2_SCENE_MESH_WALL;
        live_scene.mesh.instances[0].face_mask = DM2_V2_SCENE_FACE_NEG_Z;
        live_scene.mesh.instances[0].center[1] = 0.0f;
        live_scene.mesh.instances[0].center[2] = 1.0f;
        live_scene.mesh.instances[0].size[0] = 0.5f;
        live_scene.mesh.instances[0].size[1] = 0.5f;
        live_scene.mesh.instances[0].size[2] = 0.5f;
        if (M11_Render_InitWithWindowMode(320, 200, M11_SCALE_STRETCH,
                M11_WINDOW_MODE_WINDOWED) != M11_RENDER_OK) {
            fputs("FAIL: DM2 GPU renderer reinitialization\n", stderr);
            result = 1;
        } else if (M11_Render_SetIndexedPaletteRgb8(palette) != M11_RENDER_OK ||
                   !M11_Render_QueueDm2V2GpuScene(&live_scene) ||
                   M11_Render_PresentIndexed(framebuffer, 320, 200) !=
                       M11_RENDER_OK) {
            fputs("FAIL: DM2 GPU preview queue after renderer recreation\n",
                  stderr);
            result = 1;
        } else if (!pixel_is(M11_Render_GetRenderer(), 2, 42,
                             255, 255, 255) ||
                   pixel_is(M11_Render_GetRenderer(), 112, 108,
                            255, 255, 255)) {
            fputs("FAIL: DM2 GPU preview pixels after renderer recreation\n",
                  stderr);
            result = 1;
        }
        M11_Render_Shutdown();
    }
    if (result == 0 && !(argc > 1 &&
            strcmp(argv[1], "--software-fallback") == 0))
        puts("PASS: same-device GPU scene survives renderer recreation");
    free(vertex_code);
    free(fragment_code);
    free(wall_vertex);
    free(wall_fragment);
    return result;
}

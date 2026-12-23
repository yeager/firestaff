#include "dm2_v2_gpu_scene.h"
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

int main(void)
{
    static const float projection[16] = {
        1, 0, 0, 0, 0, 1, 0, 0,
        0, 0, 0.25f, 0, 0, 0, 0.25f, 1
    };
    uint8_t framebuffer[M11_FB_BYTES];
    uint8_t palette[256][3] = {{0}};
    uint8_t *vertex_code = NULL, *fragment_code = NULL;
    size_t vertex_size = 0u, fragment_size = 0u;
    SDL_Renderer *renderer = NULL;
    SDL_GPUDevice *device = NULL;
    SDL_GPUTexture *color = NULL;
    SDL_Texture *wrapped = NULL;
    SDL_GPUCommandBuffer *commands = NULL;
    SDL_GPUTextureCreateInfo color_info = {0};
    DM2_V2_GPUScene scene = {0};
    DM2_V2_GPUSceneShaders shaders = {0};
    DM2_V2_GPUSceneFrame frame = {0};
    int result = 1;

    vertex_code = read_shader(getenv("FIRESTAFF_DM2_SCENE_VERT_SPV"),
                              &vertex_size);
    fragment_code = read_shader(getenv("FIRESTAFF_DM2_SCENE_FRAG_SPV"),
                                &fragment_size);
    if (!vertex_code || !fragment_code) goto done;
    memset(framebuffer, 1, sizeof(framebuffer));
    palette[1][0] = palette[1][1] = palette[1][2] = 255u;
    if (M11_Render_InitWithWindowMode(320, 200, M11_SCALE_STRETCH,
            M11_WINDOW_MODE_WINDOWED) != M11_RENDER_OK) {
        result = 77;
        goto done;
    }
    renderer = M11_Render_GetRenderer();
    if (!renderer || !SDL_GetRendererName(renderer) ||
        strcmp(SDL_GetRendererName(renderer), SDL_GPU_RENDERER) != 0) {
        result = 77;
        goto done;
    }
    device = SDL_GetPointerProperty(SDL_GetRendererProperties(renderer),
                                    SDL_PROP_RENDERER_GPU_DEVICE_POINTER, NULL);
    if (!device) goto done;
    shaders.vertex_code = vertex_code;
    shaders.vertex_size = vertex_size;
    shaders.fragment_code = fragment_code;
    shaders.fragment_size = fragment_size;
    shaders.format = SDL_GPU_SHADERFORMAT_SPIRV;
    if (!dm2_v2_gpu_scene_init(&scene, device, 224u, 136u,
            SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, &shaders)) goto done;
    color_info.type = SDL_GPU_TEXTURETYPE_2D;
    color_info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    color_info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET |
                       SDL_GPU_TEXTUREUSAGE_SAMPLER;
    color_info.width = 224u;
    color_info.height = 136u;
    color_info.layer_count_or_depth = 1u;
    color_info.num_levels = 1u;
    color_info.sample_count = SDL_GPU_SAMPLECOUNT_1;
    color = SDL_CreateGPUTexture(device, &color_info);
    if (!color) goto done;
    wrapped = dm2_v2_gpu_scene_wrap_for_renderer(&scene, renderer, color);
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
    commands = SDL_AcquireGPUCommandBuffer(device);
    if (!commands || !dm2_v2_gpu_scene_draw(&scene, commands, color, &frame) ||
        !SDL_SubmitGPUCommandBuffer(commands)) goto done;
    commands = NULL;
    if (M11_Render_SetIndexedPaletteRgb8(palette) != M11_RENDER_OK ||
        M11_Render_SetScaleFilter(M11_SCALE_FILTER_NEAREST) != M11_RENDER_OK ||
        M11_Render_SetNextViewportTexture(wrapped, 0, 40, 224, 136) !=
            M11_RENDER_OK ||
        M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
        !pixel_is(renderer, 0, 39, 255, 255, 255) ||
        pixel_is(renderer, 112, 108, 255, 255, 255) ||
        !pixel_is(renderer, 224, 108, 255, 255, 255)) goto done;
    if (M11_Render_PresentIndexed(framebuffer, 320, 200) != M11_RENDER_OK ||
        !pixel_is(renderer, 112, 108, 255, 255, 255)) goto done;
    puts("PASS: same-device GPU scene is presented once inside DM2 RECT_7");
    result = 0;
done:
    M11_Render_ClearNextViewportTexture();
    if (commands) SDL_CancelGPUCommandBuffer(commands);
    if (wrapped) SDL_DestroyTexture(wrapped);
    if (color) SDL_ReleaseGPUTexture(device, color);
    dm2_v2_gpu_scene_destroy(&scene);
    M11_Render_Shutdown();
    free(vertex_code);
    free(fragment_code);
    return result;
}

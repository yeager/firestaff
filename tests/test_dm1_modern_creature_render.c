/* Exercise the actual CPU rasterizer for every PC34 creature volume. */
#include "dm1_modern_creature_mesh.h"
#include "dm1_modern_scene.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#ifdef DM1_CREATURE_RENDER_GL
#include "dm1_modern_gl.h"
#include <SDL3/SDL.h>
static Dm1ModernGl gl;
static uint16_t gpuMaterial[448 * 272];
static float gpuHdr[448 * 272 * 3], gpuDepth[448 * 272];
static int checkEmission;
#endif

enum { W = 448, H = 272, N = W * H };
static Dm1ModernScene scene;
static float hdr[N * 3], depth[N], normal[N * 3], velocity[N * 2];
static float previousNormal[N * 3];
static uint16_t material[N];
static uint8_t mask[224 * 136 * 4];

static unsigned render(int type, unsigned facing, float attack)
{
    Dm1ModernCamera camera = {0};
    Dm1ModernPrimitive p = {0};
    Dm1ModernFrame frame = {W, H, hdr, depth, normal, velocity, material};
    unsigned count = 0;
    float nearest = 1000, farthest = 0;
    camera.x = camera.previousX = 5.5f;
    camera.z = camera.previousZ = 6.5f;
    camera.fieldOfViewRadians = 1.10f;
    p.kind = DM1_MODERN_CREATURE;
    p.materialId = 6;
    p.sourceCreatureType = (uint8_t)type;
    p.sourceCreatureMesh = 1;
    p.sourceCreatureFacing = (uint8_t)facing;
    p.creaturePhase = 0.7f;
    p.creatureAttack = attack;
    p.x = p.previousX = 7.0f;
    p.z = p.previousZ = 6.5f;
    p.width = 0.85f;
    p.height = 1.1f;
    p.sourceMaskX = 0;
    p.sourceMaskY = 33;
    p.sprite = (Dm1ModernTexture){mask, 224, 136, 224 * 4};
    scene.primitiveCount = 0;
    if (!dm1_modern_scene_add_primitive(&scene, &p) ||
        !dm1_modern_scene_render(&scene, &camera, &frame)) return 0;
    for (int i = 0; i < N; ++i) {
        if (material[i] != 6) continue;
        float length = normal[i*3]*normal[i*3] +
            normal[i*3+1]*normal[i*3+1] + normal[i*3+2]*normal[i*3+2];
        if (!isfinite(depth[i]) || !isfinite(hdr[i*3]) ||
            fabsf(length - 1.0f) > 0.01f) return 0;
        nearest = fminf(nearest, depth[i]);
        farthest = fmaxf(farthest, depth[i]);
        ++count;
    }
#ifdef DM1_CREATURE_RENDER_GL
    {
        Dm1ModernFrame gpu = {W, H, checkEmission ? gpuHdr : NULL,
            checkEmission ? gpuDepth : NULL, NULL, NULL, gpuMaterial};
        unsigned difference = 0;
        if (!dm1_modern_gl_render(&gl, &scene, &camera, &gpu)) return 0;
        for (int i = 0; i < N; ++i)
            difference += (material[i] == 6) != (gpuMaterial[i] == 6);
        if (difference > count / 10 + 16) {
            fprintf(stderr, "CPU/GPU coverage differs for %d by %u pixels\n",
                    type, difference);
            return 0;
        }
        if (checkEmission) {
            float brightest = 0;
            for (int i = 0; i < N; ++i)
                if (gpuMaterial[i] == 6) brightest = fmaxf(brightest, gpuHdr[i*3]);
            if (brightest < 0.001f) return 0;
        }
    }
#endif
    return farthest - nearest > 0.01f ? count : 0;
}

int main(void)
{
#ifdef DM1_CREATURE_RENDER_GL
    SDL_Window *window;
    SDL_GLContext context;
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Quit();
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
        if (!SDL_Init(SDL_INIT_VIDEO)) return 77;
    }
    if (!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                            SDL_GL_CONTEXT_PROFILE_CORE)) return 77;
    window = SDL_CreateWindow("Creature volume test", W, H,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(context = SDL_GL_CreateContext(window)) ||
        !dm1_modern_gl_create(&gl, W, H)) return 77;
#endif
    memset(mask, 255, sizeof(mask));
    dm1_modern_scene_init(&scene);
    for (int type = 0; type < DM1_MODERN_CREATURE_TYPES; ++type) {
        unsigned count = render(type, (unsigned)type & 3u, 0);
        if (count < 20) {
            fprintf(stderr, "Creature %d has invalid volume coverage (%u)\n",
                    type, count);
            return 1;
        }
    }
    if (!render(10, 3, 0)) return 1;
    memcpy(previousNormal, normal, sizeof(normal));
    scene.creatureMeshDetailStrength = 0.8f;
    if (!render(10, 3, 0)) return 1;
    {
        unsigned changed = 0;
        for (int i = 0; i < N; ++i)
            if (material[i] == 6 &&
                fabsf(previousNormal[i*3] - normal[i*3]) > 0.0001f) ++changed;
        if (!changed) {
            fputs("Creature normal map was not applied\n", stderr);
            return 1;
        }
    }
    /* Emissive creature details remain visible without incident lighting. */
    scene.lightIntensity = 0;
    memset(scene.environmentColor, 0, sizeof(scene.environmentColor));
#ifdef DM1_CREATURE_RENDER_GL
    dm1_modern_gl_upload_materials(&gl, &scene);
    checkEmission = 1;
#endif
    if (!render(3, 3, 0)) return 1;
    {
        float brightest = 0;
        for (int i = 0; i < N; ++i)
            if (material[i] == 6) brightest = fmaxf(brightest, hdr[i*3]);
        if (brightest < 0.001f) {
            fputs("Creature emission was lost\n", stderr);
            return 1;
        }
    }
#ifdef DM1_CREATURE_RENDER_GL
    checkEmission = 0;
#endif
    scene.lightIntensity = 3.0f;
    unsigned full = render(10, 0, 0);
    for (int y = 0; y < 136; ++y)
        for (int x = 0; x < 112; ++x) mask[(y * 224 + x) * 4 + 3] = 0;
    unsigned half = render(10, 0, 0);
    if (!half || half >= full) {
        fprintf(stderr, "Source occlusion failed (%u -> %u)\n", full, half);
        return 1;
    }
    puts("PASS all 27 creature volumes rasterize with depth, normals and occlusion");
#ifdef DM1_CREATURE_RENDER_GL
    dm1_modern_gl_destroy(&gl);
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
#endif
    return 0;
}

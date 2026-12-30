/* Every creature with a jointed body must load it with its maps and show it in
 * the GL renderer instead of the shared mesh. The others must stay as they
 * are. The reference pass turns the bodies off with an empty
 * FIRESTAFF_CREATURE_SKINS. */
#define DM1_CREATURE_RENDER_GL 1
#define main creature_render_main
#include "test_dm1_modern_creature_render.c"
#undef main
#include "dm1_modern_creature_skin.h"
#include "dm1_modern_creature_sculpt.h"

static float plainHdr[DM1_MODERN_CREATURE_TYPES][N * 3];
static float plainDepth[DM1_MODERN_CREATURE_TYPES][N];

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "creature %d line %d: %s\n", type, __LINE__, #x); return 1; } } while (0)

/* The Black Flame and the Materializer are drawn as volumes in stone rooms. */
static int sculpted(int type)
{
    return type != 11 && type != 19;
}

static int check_files(int type)
{
    double roughness = 0, occlusion = 0;
    DM1ModernCreatureSculpt own = {0};
    uint8_t *maps = dm1_modern_creature_skin_load(type);
    CHECK(dm1_modern_creature_sculpt_load(type, &own) == sculpted(type));
    CHECK((maps != NULL) == sculpted(type));
    if (!maps) return 0;
    /* Judge the maps where the body uses them. An atlas has empty parts. */
    for (unsigned i = 0; i < own.vertexCount; ++i) {
        int x = (int)(own.vertices[i].uv[0] * DM1_MODERN_SKIN_SIZE);
        int y = (int)(own.vertices[i].uv[1] * DM1_MODERN_SKIN_SIZE);
        x = x < 0 ? 0 : x >= DM1_MODERN_SKIN_SIZE ? DM1_MODERN_SKIN_SIZE - 1 : x;
        y = y < 0 ? 0 : y >= DM1_MODERN_SKIN_SIZE ? DM1_MODERN_SKIN_SIZE - 1 : y;
        const uint8_t *texel = maps + 4 * ((size_t)y * DM1_MODERN_SKIN_SIZE + (unsigned)x);
        roughness += texel[3] / 255.0;
        occlusion += texel[DM1_MODERN_SKIN_BYTES + 2] / 255.0;
    }
    roughness /= own.vertexCount;
    occlusion /= own.vertexCount;
    free(maps);
    dm1_modern_creature_sculpt_free(&own);
    printf("%02d roughness %.3f occlusion %.3f\n", type, roughness, occlusion);
    CHECK(roughness > 0.03f && roughness < 0.99f && occlusion > 0.3f);
    return 0;
}

int main(void)
{
    SDL_Window *window;
    SDL_GLContext context;
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
    if (!SDL_Init(SDL_INIT_VIDEO)) return 77;
    if (!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE)) return 77;
    window = SDL_CreateWindow("Creature skins", W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(context = SDL_GL_CreateContext(window))) return 77;
    memset(mask, 255, sizeof(mask));
    dm1_modern_scene_init(&scene);
    scene.atmosphere.density = 0.0f;
    checkEmission = 1;
    for (int pass = 0; pass < 2; ++pass) {
        if (pass) SDL_unsetenv_unsafe("FIRESTAFF_CREATURE_SKINS");
        else SDL_setenv_unsafe("FIRESTAFF_CREATURE_SKINS", "", 1);
        if (!dm1_modern_gl_create(&gl, W, H)) return 77;
        for (int type = 0; type < DM1_MODERN_CREATURE_TYPES; ++type) {
            unsigned body = 0, changed = 0, moved = 0;
            if (pass && check_files(type)) return 1;
            ownBody = pass && sculpted(type);
            CHECK(render(type, 3, 1));
            if (!pass) {
                memcpy(plainHdr[type], gpuHdr, sizeof(gpuHdr));
                memcpy(plainDepth[type], gpuDepth, sizeof(gpuDepth));
                continue;
            }
            for (int i = 0; i < N; ++i) {
                float before = 0, difference = 0;
                if (gpuMaterial[i] != 6 && fabsf(gpuDepth[i] - plainDepth[type][i]) <= 0.001f) continue;
                ++body;
                if (fabsf(gpuDepth[i] - plainDepth[type][i]) > 0.001f) { ++moved; continue; }
                for (int k = 0; k < 3; ++k) {
                    CHECK(isfinite(gpuHdr[3*i+k]));
                    before += plainHdr[type][3*i+k];
                    difference += fabsf(gpuHdr[3*i+k] - plainHdr[type][3*i+k]);
                }
                if (difference > 0.1f * before) ++changed;
            }
            printf("%02d changed %u of %u, moved %u\n", type, changed, body, moved);
            CHECK(body > 300);
            CHECK(sculpted(type) ? moved > body/4 : !moved && !changed);
        }
        dm1_modern_gl_destroy(&gl);
    }
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    puts("PASS jointed creatures load and replace the shared GL meshes");
    return 0;
}

/* Standalone panoramic GPU submission using original F31 geometry and art.
 * Live group owners are controlled here; this is not a natural-play capture. */
#include "csb_v22_gl_viewport.h"
#include "csb_v22_gl_frame_bridge.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_wide_scene.h"
#include "csb_v22_wide_visibility.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Projection-only bridge dependency for this standalone probe. */
void csb_v1_boot_viewport_origin_pc34(const CSB_V1_BootProfile *profile,
                                      int *x, int *y)
{
    (void)profile;
    if (x) *x = 0;
    if (y) *y = 0;
}

enum { W = 768, H = 216 };
static CSB_V22_WideScene scene;
static CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT];
static uint8_t first[W*H*4], second[W*H*4];
static uint8_t *read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    long length;
    uint8_t *bytes;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) || (length = ftell(f)) <= 0 ||
        length > 32*1024*1024 || fseek(f, 0, SEEK_SET) ||
        !(bytes = malloc((size_t)length))) { fclose(f); return NULL; }
    if (fread(bytes, 1, (size_t)length, f) != (size_t)length) {
        free(bytes); fclose(f); return NULL;
    }
    fclose(f); *size = (size_t)length; return bytes;
}
int main(int argc, char **argv)
{
    CSB_V1_DungeonData dungeon = {0};
    CSB_V1_BootProfile profile = {0};
    CSB_V1_RuntimeProfile *runtime = NULL;
    CSB_V22_GLViewport viewport = {0};
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    uint8_t palette[256][3] = {{0}};
    uint8_t *graphics = NULL, *exe = NULL;
    size_t graphics_size = 0, exe_size = 0, changed = 0;
    float projection[16];
    int result = 1, quads = 0, found = 0;
    if (argc != 5) return 1;
    graphics = read_file(argv[2], &graphics_size);
    exe = read_file(argv[3], &exe_size);
    if (!graphics || !exe) { result = 77; goto done; }
    {
        FILE *f = fopen(argv[1], "rb");
        if (!f) { result = 77; goto done; }
        fclose(f);
    }
    if (csb_v1_dungeon_load_from_file(&dungeon, argv[1]) ||
        csb_v1_dungeon_initialize_new_game_sft_pc34(&dungeon) ||
        csb_v1_dungeon_initialize_new_game_things_pc34(&dungeon) ||
        !csb_v22_fmtowns_base_palette_rgb6(exe, exe_size, 0, palette) ||
        !(runtime = calloc(1, sizeof(*runtime)))) goto done;
    csb_v1_runtime_init(runtime, NULL);
    runtime->variant_id = strcmp(argv[4], "J") == 0
        ? CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
    runtime->dungeon_handle = &dungeon;
    runtime->current_level = 1;
    runtime->dungeon_view_palette_index = 0;
    profile.fmtowns_graphics_bytes = graphics;
    profile.fmtowns_graphics_size = graphics_size;
    profile.fmtowns_executable_bytes = exe;
    profile.fmtowns_executable_size = exe_size;
    for (int i = 0; i < CSB_V22_F31_SURFACE_COUNT; ++i) {
        rects[i].width = rects[i].height = 16;
        rects[i].u0 = rects[i].v0 = 0.1f;
        rects[i].u1 = rects[i].v1 = 0.9f;
    }
    if (!SDL_Init(SDL_INIT_VIDEO)) { result = 77; goto done; }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    window = SDL_CreateWindow("CSB wide creatures", W, H,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(context = SDL_GL_CreateContext(window))) {
        result = 77; goto done;
    }
    if (!csb_v22_gl_viewport_open(&viewport, W, H, &profile, palette) ||
        !csb_v22_gl_frame_bridge_projection(W, H, projection)) goto done;
    /* Search a small area around the original F31 map 1 group. Populate
     * only the live owner table; never alter the source dungeon records. */
    for (int y = 10; y <= 11 && !found; ++y)
        for (int x = 0; x <= 4 && !found; ++x) {
            int extra = -1;
            CSB_V22_WideVisibility visibility;
            runtime->party_x = x; runtime->party_y = y; runtime->party_dir = 0;
            runtime->active_group_state_count = 0;
            if (!csb_v22_wide_scene_prepare(runtime, W, H, rects, &scene) ||
                !csb_v22_wide_visibility_build(&scene.cells, &visibility)) continue;
            for (int i = 0; i < scene.things.count; ++i) {
                const CSB_V22_SceneThing *g = &scene.things.items[i];
                CSB_V1_RuntimeActiveGroupState *a;
                if (g->type != 4 ||
                    runtime->active_group_state_count >= CSB_V1_RUNTIME_ACTIVE_GROUP_CAP)
                    break;
                a = &runtime->active_group_state[runtime->active_group_state_count++];
                memset(a, 0, sizeof(*a));
                a->valid = 1; a->group_thing = g->handle;
                a->map_index = runtime->current_level;
                a->map_x = g->map_x; a->map_y = g->map_y;
                a->cells = g->group_cells; a->directions = 0xaau;
                if (g->view_square == CSB_V22_NO_SOURCE_VIEW_SQUARE &&
                    visibility.blocker[scene.things.cell_indices[i]] < 0)
                    extra = runtime->active_group_state_count - 1;
            }
            if (extra < 0 || !csb_v22_gl_viewport_draw_wide_creatures(&viewport,
                    &profile, runtime, palette, projection, first, sizeof(first),
                    W*4, &quads)) continue;
            memset(runtime->active_group_state[extra].aspect, 0x80,
                   sizeof(runtime->active_group_state[extra].aspect));
            if (!csb_v22_gl_viewport_draw_wide_creatures(&viewport, &profile,
                    runtime, palette, projection, second, sizeof(second),
                    W*4, &quads)) goto done;
            for (size_t i = 0; i < sizeof(first); i += 4)
                changed += memcmp(first+i, second+i, 3) != 0;
            if (changed >= 20) found = 1;
        }
    if (!found) goto done;
    /* Unresolved owners must reject without touching the output. */
    memset(first, 0x53, sizeof(first));
    runtime->active_group_state_count = 0;
    if (csb_v22_gl_viewport_draw_wide_creatures(&viewport, &profile, runtime,
            palette, projection, first, sizeof(first), W*4, &quads)) goto done;
    for (size_t i = 0; i < sizeof(first); ++i) if (first[i] != 0x53) goto done;
    printf("F31%s wide GPU: off-source creature changed=%zu quads=%d unresolved=rejected\n",
           argv[4], changed, quads);
    result = 0;
done:
    csb_v22_gl_viewport_close(&viewport);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    if (runtime) {
        runtime->dungeon_handle = NULL;
        csb_v1_runtime_cleanup(runtime); free(runtime);
    }
    csb_v1_dungeon_free(&dungeon);
    free(graphics); free(exe);
    return result;
}

/* Compare the two submission APIs on an identical original-media scene,
 * then submit independently extracted wide geometry. No gameplay is enabled. */
#include "csb_v22_gl_renderer.h"
#include "csb_v22_gl_frame_bridge.h"
#include "csb_v22_door_source.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_scene_snapshot.h"
#include "csb_v22_wide_cells.h"
#include <SDL3/SDL.h>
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

int main(int argc, char **argv)
{
    enum { W = 448, H = 272, WW = 768, WH = 216 };
    static CSB_V1_DungeonData dungeon;
    static CSB_V22_SceneMesh mesh;
    static CSB_V22_DrawPacket source;
    static CSB_V22_WideCells cells;
    static CSB_V22_WideMesh wide_mesh;
    static CSB_V22_WideDrawPacket wide;
    static uint8_t atlas[CSB_V22_F31_ATLAS_RGBA_BYTES], detail[sizeof(atlas)];
    static uint8_t a[W*H*4], b[W*H*4], panoramic[WW*WH*4];
    CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT];
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_GLRenderer renderer = {0};
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    uint8_t palette[256][3], *graphics = NULL, *exe = NULL;
    float env[CSB_V22_ENV_FLOATS], projection[16];
    size_t gs = 0, es = 0;
    int level = 0, x = 8, y = 15, dir = 3, result = 1, changed = 0;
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

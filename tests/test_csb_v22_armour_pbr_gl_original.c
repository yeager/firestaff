/* Original F31 palette and armour aspects exercise the Modern GL material
 * path. The authored volume is independent of the original bitmap geometry. */
#include "csb_v22_bob_creature.h"
#include "csb_v22_coin.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_fmtowns_mummy_material.h"
#include "csb_v22_shared_creature.h"
#include "csb_v22_scene_things_pc34.h"
#include "csb_v22_gl_renderer.h"
#include <SDL3/SDL.h>
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char *read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    long n;
    unsigned char *p;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) || (n = ftell(f)) <= 0 ||
        n > 16 * 1024 * 1024 || fseek(f, 0, SEEK_SET) ||
        !(p = malloc((size_t)n))) { fclose(f); return NULL; }
    if (fread(p, 1, (size_t)n, f) != (size_t)n) {
        free(p); fclose(f); return NULL;
    }
    fclose(f); *size = (size_t)n; return p;
}

static int check_rockpile_surface(const uint8_t *graphics, size_t size,
                                  const uint8_t palette[256][3])
{
    uint8_t source[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t *texture = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
    int width, height, stone = 0, timber = 0, low = 255, high = 0, ok = 0;
    if (!texture || !csb_v22_fmtowns_rockpile_aspect_build(
            graphics, size, palette, CSB_V22_F31_ROCKPILE_FRONT,
            source, sizeof(source), &width, &height) ||
        width != 64 || height != 43 ||
        !csb_v22_shared_creature_texture(7, palette, texture,
                                         CSB_V22_SHARED_TEXTURE_BYTES)) goto done;
    for (int i = 0; i < width*height; ++i) {
        const uint8_t *p = source + i*4;
        if (p[3]) {
            int matches_stone = 1, matches_timber = 1;
            for (int c = 0; c < 3; ++c) {
                matches_stone &= abs((int)p[c] -
                    (int)(palette[1][c]*(255.0f/63.0f))) <= 1;
                matches_timber &= abs((int)p[c] -
                    (int)(palette[12][c]*(255.0f/63.0f))) <= 1;
            }
            stone += matches_stone; timber += matches_timber;
        }
    }
    for (int y = 0; y < CSB_V22_SHARED_TEXTURE_HEIGHT; ++y) {
        for (int x = 0; x < 144; ++x) {
            int value = texture[(y*CSB_V22_SHARED_TEXTURE_WIDTH+x)*4];
            if (value < low) low = value;
            if (value > high) high = value;
        }
        for (int c = 0; c < 3; ++c)
            if (abs((int)texture[(y*CSB_V22_SHARED_TEXTURE_WIDTH)*4+c] -
                    (int)texture[(y*CSB_V22_SHARED_TEXTURE_WIDTH+143)*4+c]) > 1)
                goto done;
    }
    printf("F31 C07 source stone=%d timber=%d; relief color range=%d..%d\n",
           stone, timber, low, high);
    ok = stone > 0 && timber > 0 && high-low >= 8;
done:
    free(texture);
    return ok;
}

/* Compare an orthographic projection of the 0.9-unit figure against
 * G613-616 and G643-646 alpha. Include overhang outside the original source width. */
static int bob_silhouette(const CSB_V22_MummyMesh *mesh,
                             const unsigned char *source, int w, int h, int graphic)
{
    enum { W = 128, H = 96 };
    unsigned char mask[H][W] = {{0}};
    int overlap = 0, combined = 0;
    if (w > W || h > H) return 0;
    float scale = h / 0.9f;
    for (int i = 0; i < mesh->quad_count; ++i) {
        const CSB_V22_MummyMeshVertex *v = mesh->quads[i].vertices;
        for (int k = 1; k <= 2; ++k) {
            float ax = scale*(v[k].x-v[0].x), ay = scale*(v[0].y-v[k].y);
            float bx = scale*(v[k+1].x-v[0].x), by = scale*(v[0].y-v[k+1].y);
            float det = ax*by-ay*bx;
            if (det == 0) continue;
            for (int y = 0; y < h; ++y) {
                float dy = y+0.5f-h+scale*v[0].y;
                for (int x = 0; x < W; ++x) {
                    float dx = x+0.5f-W/2-scale*v[0].x;
                    float a = (dx*by-dy*bx)/det, b = (dy*ax-dx*ay)/det;
                    if (a >= 0 && b >= 0 && a+b <= 1) mask[y][x] = 1;
                }
            }
        }
    }
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < W; ++x) {
            int sx = x-(W-w)/2;
            int solid = sx >= 0 && sx < w && source[(y*w+sx)*4+3];
            /* G613-616 use black for the trailing shadows below the
             * shoulders and for facial details above them. Match the
             * cloth projection, keeping the dark eyes and mouth. */
            if (solid && graphic < 617 && y > h/4) {
                const unsigned char *color = source+(y*w+sx)*4;
                if (color[0]+color[1]+color[2] < 90) solid = 0;
            }
            overlap += solid && mask[y][x];
            combined += solid || mask[y][x];
        }
    }
    printf("CSB G%d silhouette overlap=%d union=%d\n", graphic, overlap, combined);
    /* G645 has its own rear pose, including the curled helmet trim
     * and raised right blade. A reversed G643 guard reaches only 69.8%. */
    int minimum = graphic == 645 ? 87 : graphic < 617 ? 80 : 65;
    return combined > 0 && overlap*100 >= combined*minimum;
}

int main(int argc, char **argv)
{
    enum { W = 160, H = 160 };
    size_t gs = 0, es = 0;
    unsigned char *graphics = NULL, *exe = NULL;
    unsigned char palette[256][3], source[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    unsigned char albedo[CSB_V22_BOB_TEXTURE_BYTES], detail[sizeof(albedo)];
    unsigned char image[W*H*4], prior[W*H*4], hostile[W*H*4];
    unsigned char atlas[CSB_V22_F31_ATLAS_RGBA_BYTES];
    unsigned char atlas_detail[sizeof(atlas)];
    float env[CSB_V22_ENV_FLOATS], projection[16] = {
        1,0,0,0, 0,1,0,0, 0,0,1,0, 0,-0.6f,0,1
    };
    CSB_V22_GLRenderer renderer = {0};
    CSB_V22_GLActorDraw draw = {0};
    CSB_V22_DrawPacket *scene = calloc(1, sizeof(*scene));
    CSB_V22_WideDrawPacket *wide = calloc(1, sizeof(*wide));
    CSB_V22_ActorPacket *packet = calloc(1, sizeof(*packet));
    CSB_V22_ActorPacket *side = calloc(1, sizeof(*side));
    CSB_V22_MummyMesh *mesh = malloc(sizeof(*mesh));
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    int result = 1, width = 0, height = 0, changed = 0;
    if (argc == 3) {
        FILE *g = fopen(argv[1], "rb"), *e = fopen(argv[2], "rb");
        if (!g || !e) {
            if (g) fclose(g);
            if (e) fclose(e);
            result = 77;
            goto done;
        }
        fclose(g); fclose(e);
    }
    if (argc != 3 || !scene || !wide || !packet || !side || !mesh ||
        !(graphics = read_file(argv[1], &gs)) ||
        !(exe = read_file(argv[2], &es)) ||
        !csb_v22_fmtowns_base_palette_rgb6(exe, es, 0, palette) ||
        !check_rockpile_surface(graphics, gs, palette)) goto done;
    for (int a = 0; a < 4; ++a) {
        static const int direction[] = {2, 3, 0, 2};
        if (!csb_v22_fmtowns_animated_armour_aspect_build(
                graphics, gs, palette, (CSB_V22_F31_AnimatedArmourAspect)a,
                source, sizeof(source), &width, &height) ||
            width < 1 || height < 1 ||
            !csb_v22_bob_creature_build(18, direction[a], a == 3, palette,
                albedo, sizeof(albedo), NULL, 0, 0, 0, mesh) ||
            !bob_silhouette(mesh, source, width, height, 643+a)) goto done;
        /* G0243:712. In a pair the blades and boot tips must fit
         * around their own quarter-square pivot in every direction. */
        if (!csb_v22_actor_packet_from_mummy(mesh, 0, 0, packet) ||
            !csb_v22_scene_fit_quarter_copy(packet->vertices, packet->vertex_count))
            goto done;
        for (int i = 0; i < packet->vertex_count; ++i) {
            const float *v = packet->vertices + 8*i;
            float norm = v[5]*v[5]+v[6]*v[6]+v[7]*v[7];
            if (!(v[0] >= -0.241f && v[0] <= 0.241f &&
                  v[2] >= -0.241f && v[2] <= 0.241f &&
                  norm > 0.999f && norm < 1.001f)) goto done;
        }
        if (a == 1) {
            /* G644 row 83 separates the rear and leading boots. */
            float feet[8];
            if (width != 63 || height != 88 || !source[(83*width+17)*4+3] ||
                !source[(83*width+29)*4+3]) goto done;
            for (int x = 18; x < 29; ++x)
                if (source[(83*width+x)*4+3]) goto done;
            if (!csb_v22_actor_packet_from_mummy(mesh, 0, 0, side) ||
                csb_v22_actor_contact_patches(side, feet) != 2 ||
                feet[0]+feet[2] >= -0.15f || feet[4]-feet[6] <= -0.05f) goto done;
        }
        if (!csb_v22_fmtowns_mummy_aspect_build(
                graphics, gs, palette, (CSB_V22_F31_MummyAspect)a,
                source, sizeof(source), &width, &height) ||
            width < 1 || height < 1 ||
            !csb_v22_bob_creature_build(10, direction[a], a == 3, palette,
                albedo, sizeof(albedo), source, width, height, 0, mesh) ||
            !bob_silhouette(mesh, source, width, height, 613+a)) goto done;
        if (a == 1) {
            float feet[8];
            if (!csb_v22_actor_packet_from_mummy(mesh, 0, 0, packet) ||
                csb_v22_actor_contact_patches(packet, feet) != 2 ||
                feet[0]+feet[2] >= feet[4]-feet[6]) goto done;
        }
    }
    if (!csb_v22_bob_creature_build(18, 2, 0, (const uint8_t (*)[3])palette,
            albedo, sizeof(albedo), NULL, 0, 0, 0, mesh) ||
        !csb_v22_bob_armour_detail(detail, sizeof(detail)) ||
        !csb_v22_actor_packet_from_mummy(mesh, 0, 0, packet)) goto done;
    if (!SDL_Init(SDL_INIT_VIDEO)) { result = 77; goto done; }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    window = SDL_CreateWindow("CSB armour PBR test", W, H,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(context = SDL_GL_CreateContext(window))) {
        result = 77; goto done;
    }
    memset(atlas, 100, sizeof(atlas));
    for (size_t i = 0; i < sizeof(atlas); i += 4) {
        atlas[i+3] = 255;
        atlas_detail[i] = atlas_detail[i+1] = 128;
        atlas_detail[i+2] = 255; atlas_detail[i+3] = 230;
    }
    /* A transparent corner exercises the wall shadow mask lookup without
     * changing the background triangle's fixed center UV. */
    for (int y = 0; y < 128; ++y) for (int x = 0; x < 128; ++x)
        atlas[((size_t)y * CSB_V22_F31_ATLAS_WIDTH + x) * 4 + 3] = 0;
    for (size_t i = 0; i < CSB_V22_ENV_FLOATS; ++i) env[i] = 0.5f;
    if (!csb_v22_gl_renderer_create(&renderer, W, H, atlas, sizeof(atlas),
            atlas_detail, sizeof(atlas_detail), env, CSB_V22_ENV_FLOATS)) goto done;
    /* Background triangle behind the authored actor. */
    const float triangle[24] = {
        -1,-1,0.9f,0.5f,0.5f,0,0,1,
         1,-1,0.9f,0.5f,0.5f,0,0,1,
         0, 1,0.9f,0.5f,0.5f,0,0,1
    };
    memcpy(scene->vertices, triangle, sizeof(triangle)); scene->vertex_count = 3;
    draw.packet = packet; draw.rgba = albedo; draw.rgba_size = sizeof(albedo);
    draw.width = CSB_V22_BOB_TEXTURE_WIDTH; draw.height = CSB_V22_BOB_TEXTURE_HEIGHT;
    draw.metallic = 0.65f;
    if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &draw, 1,
            projection, prior, sizeof(prior), W*4)) goto done;
    draw.detail_rgba = detail; draw.detail_size = sizeof(detail);
    if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &draw, 1,
            projection, image, sizeof(image), W*4)) goto done;
    /* A crowded scene must retain actors beyond the lighting budget.
     * Place the first 31 outside the view and compare the last actor with
     * the same scene without it. All use the original F31-derived armour. */
    {
        CSB_V22_GLActorDraw crowded[CSB_V22_GL_MAX_ACTORS];
        CSB_V22_ActorPacket *outside = calloc(1, sizeof(*outside));
        int visible = 0;
        if (!outside || !csb_v22_actor_packet_from_mummy(mesh, 10.0f, 0, outside)) {
            free(outside); goto done;
        }
        for (int i = 0; i < CSB_V22_GL_MAX_ACTORS; ++i) {
            crowded[i] = draw;
            crowded[i].packet = outside;
            crowded[i].torch_light_intensity = 0.1f;
        }
        if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, crowded,
                CSB_V22_GL_MAX_ACTORS, projection, prior, sizeof(prior), W*4)) {
            free(outside); goto done;
        }
        crowded[CSB_V22_GL_MAX_ACTORS - 1].packet = packet;
        if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, crowded,
                CSB_V22_GL_MAX_ACTORS, projection, hostile, sizeof(hostile), W*4)) {
            free(outside); goto done;
        }
        free(outside);
        for (size_t i = 0; i < sizeof(prior); i += 4)
            visible += memcmp(prior+i, hostile+i, 3) != 0;
        if (visible < 20) {
            fprintf(stderr, "Crowded scene lost its final actor: %d pixels\n", visible);
            goto done;
        }
    }
    /* A floor below an open pit must not receive the party-level actor's
     * contact ellipse. A transparent actor isolates the contact pass. */
    {
        const float floor_projection[16] = {
            1,0,0,0, 0,0,-0.5f,0, 0,1,0,0, 0,0,0,1
        };
        const float floor_vertices[24] = {
            -2,0,-2,0.5f,0.5f,0,1,0,
             2,0,-2,0.5f,0.5f,0,1,0,
             0,0, 2,0.5f,0.5f,0,1,0
        };
        unsigned char transparent[CSB_V22_BOB_TEXTURE_BYTES] = {0};
        CSB_V22_GLActorDraw invisible = draw;
        invisible.rgba = transparent;
        memcpy(scene->vertices, floor_vertices, sizeof(floor_vertices));
        for (int level = 0; level >= -1; --level) {
            for (int v = 0; v < 3; ++v) scene->vertices[v*8+1] = (float)level;
            if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, NULL, 0,
                    floor_projection, prior, sizeof(prior), W*4) ||
                !csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &invisible, 1,
                    floor_projection, hostile, sizeof(hostile), W*4)) goto done;
            int changed_floor = 0;
            for (size_t i = 0; i < sizeof(prior); i += 4)
                changed_floor += memcmp(prior+i, hostile+i, 3) != 0;
            if ((level == 0 && changed_floor < 20) ||
                (level == -1 && changed_floor != 0)) {
                fprintf(stderr, "Floor level %d: %d contact pixels\n", level, changed_floor);
                goto done;
            }
        }
        /* G644 viewed from above. Repeating the same transparent actor
         * exhausts the contact budget, forcing the original single ellipse.
         * The shader takes the maximum, so duplicates cannot darken it. */
        memcpy(scene->vertices, floor_vertices, sizeof(floor_vertices));
        invisible.packet = side;
        invisible.dof_subject = 1;
        CSB_V22_GLActorDraw full[CSB_V22_GL_MAX_ACTORS];
        for (int i = 0; i < CSB_V22_GL_MAX_ACTORS; ++i) full[i] = invisible;
        if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, NULL, 0,
                floor_projection, prior, sizeof(prior), W*4)) goto done;
        for (int crowded = 0; crowded <= 1; ++crowded) {
            if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, full,
                    crowded ? CSB_V22_GL_MAX_ACTORS : 1,
                    floor_projection, hostile, sizeof(hostile), W*4)) goto done;
            int left = 0, gap = 0, right = 0;
            for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
                size_t k = (y*W+x)*4;
                if (!memcmp(prior+k,hostile+k,3)) continue;
                float px = (2*x+1)/(float)W-1;
                if (px < -0.15f) ++left;
                else if (px > -0.05f) ++right;
                else ++gap;
            }
            printf("F31 G644 contact pixels, crowded=%d: %d/%d/%d\n",
                   crowded, left, gap, right);
            if (left < 10 || right < 10 || (crowded ? gap < 20 : gap != 0)) goto done;
        }
        /* The G503/G582 face is below the 0.015-tile contact cutoff.
         * Move only its contact ellipse offscreen with an extra copy
         * of one triangle outside the view. The coin must stay identical
         * while the party-level floor around the rim loses the shadow. */
        const float coin_projection[16] = {
            12,0,0,0, 0,0,-0.5f,0, 0,-12,0,0, 0,0,0,1
        };
        /* Look down along -Y. Reverse the floor winding to match -Z up. */
        memcpy(scene->vertices, floor_vertices+8, 8*sizeof(float));
        memcpy(scene->vertices+8, floor_vertices, 8*sizeof(float));
        if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, NULL, 0,
                coin_projection, image, sizeof(image), W*4)) goto done;
        uint8_t metal[CSB_V22_CHEST_TEXTURE_BYTES], normals[sizeof(metal)];
        CSB_V22_GLActorDraw coin = {0};
        coin.packet = side;
        coin.rgba = metal; coin.rgba_size = sizeof(metal);
        coin.detail_rgba = normals; coin.detail_size = sizeof(normals);
        coin.width = CSB_V22_CHEST_TEXTURE_WIDTH;
        coin.height = CSB_V22_CHEST_TEXTURE_HEIGHT;
        coin.metallic = 0.8f;
        for (int subtype = 6; subtype <= 8; ++subtype) {
            CSB_V1_FmtownsItemDecodeReceipt receipt;
            int silver = subtype == 7;
            if (!csb_v1_fmtowns_graphics_decode_item(graphics, gs, silver ? 582 : 503,
                    source, sizeof(source), &receipt) ||
                receipt.width != (silver ? 9 : 10) || receipt.height != 4 ||
                !csb_v22_f31_coin_build(subtype, side->vertices,
                    (CSB_V22_ACTOR_PACKET_MAX_VERTICES-3)*8, &side->vertex_count) ||
                !csb_v22_coin_textures(silver, palette, metal, normals, sizeof(metal)) ||
                !csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &coin, 1,
                    coin_projection, prior, sizeof(prior), W*4)) goto done;
            float *extra = side->vertices + side->vertex_count*8;
            memcpy(extra, side->vertices, 24*sizeof(float));
            for (int i = 0; i < 3; ++i) extra[i*8] += 3;
            side->vertex_count += 3;
            if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &coin, 1,
                    coin_projection, hostile, sizeof(hostile), W*4)) goto done;
            int visible = 0, face = 0, floor = 0;
            for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
                int k = (y*W+x)*4;
                int dx = x-W/2, dy = y-H/2, r2 = dx*dx+dy*dy;
                int delta = (int)hostile[k]-prior[k];
                if (r2 < 28*28) {
                    visible += memcmp(hostile+k, image+k, 3) != 0;
                    face += memcmp(hostile+k, prior+k, 3) != 0;
                }
                if (r2 > 48*48 && delta > 1) ++floor;
            }
            printf("F31 coin %d visible=%d contact changes: face=%d floor=%d\n",
                   subtype, visible, face, floor);
            if (visible < 2000 || face || floor < 1000) goto done;
        }
        memcpy(scene->vertices, triangle, sizeof(triangle));
    }
    /* A fully metallic authored surface still has independently authored
     * roughness. Hold F31-derived color, geometry and normal detail fixed
     * while changing only the linear roughness channel. */
    {
        unsigned char glossy[sizeof(detail)], matte[sizeof(detail)];
        int changed_pixels = 0;
        memcpy(glossy, detail, sizeof(detail));
        memcpy(matte, detail, sizeof(detail));
        for (size_t i = 3; i < sizeof(detail); i += 4) {
            glossy[i] = 32;
            matte[i] = 224;
        }
        draw.metallic = 1.0f;
        draw.detail_rgba = glossy;
        if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &draw, 1,
                projection, prior, sizeof(prior), W*4)) goto done;
        draw.detail_rgba = matte;
        if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &draw, 1,
                projection, hostile, sizeof(hostile), W*4)) goto done;
        for (size_t i = 0; i < sizeof(prior); i += 4)
            if (abs((int)prior[i] - (int)hostile[i]) +
                abs((int)prior[i+1] - (int)hostile[i+1]) +
                abs((int)prior[i+2] - (int)hostile[i+2]) >= 3)
                ++changed_pixels;
        printf("CSB metallic roughness: %d changed pixels\n", changed_pixels);
        if (changed_pixels < 20) {
            fputs("Metalness suppressed authored roughness\n", stderr);
            goto done;
        }
        draw.metallic = 0.65f;
        draw.detail_rgba = detail;
    }
    /* The source-derived actor proxy must shadow illuminated air as well
     * as surfaces. The backdrop has a vertical normal, so its direct
     * surface shading is independent of the floor-only actor shadow. */
    {
        int changed_with_scatter = 0, changed_without_scatter = 0;
        draw.torch_light_position[0] = 0.3f;
        draw.torch_light_position[1] = 0.5f;
        draw.torch_light_position[2] = -0.5f;
        draw.torch_light_intensity = 0.8f;
        if (!csb_v22_gl_renderer_set_atmosphere(&renderer, 0.45f)) goto done;
        for (int scatter = 0; scatter < 2; ++scatter) {
            if (!csb_v22_gl_renderer_set_volumetric_scattering(&renderer,
                    scatter ? 2.0f : 0.0f) ||
                !csb_v22_gl_renderer_set_torch_actor_shadows(&renderer, 0) ||
                !csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &draw, 1,
                    projection, prior, sizeof(prior), W*4) ||
                !csb_v22_gl_renderer_set_torch_actor_shadows(&renderer, 1) ||
                !csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &draw, 1,
                    projection, hostile, sizeof(hostile), W*4)) goto done;
            for (size_t i = 0; i < sizeof(prior); i += 4) {
                int lit = prior[i] + prior[i+1] + prior[i+2];
                int shadowed = hostile[i] + hostile[i+1] + hostile[i+2];
                if (shadowed < lit) {
                    if (scatter) ++changed_with_scatter;
                    else ++changed_without_scatter;
                }
            }
        }
        printf("CSB actor volume shadows: %d with, %d without scattering\n",
               changed_with_scatter, changed_without_scatter);
        if (changed_with_scatter <= changed_without_scatter + 20) {
            fputs("Actor did not shadow volumetric torch light\n", stderr);
            goto done;
        }
        /* A body after the former 16-proxy limit must also cast a shadow. */
        {
            CSB_V22_GLActorDraw crowded[17];
            CSB_V22_ActorPacket *outside = calloc(1, sizeof(*outside));
            int changed = 0;
            if (!outside || !csb_v22_actor_packet_from_mummy(mesh, 10.0f, 0, outside)) {
                free(outside); goto done;
            }
            for (int i = 0; i < 17; ++i) {
                crowded[i] = draw;
                crowded[i].packet = i == 16 ? packet : outside;
                if (i) crowded[i].torch_light_intensity = 0;
            }
            if (!csb_v22_gl_renderer_set_torch_actor_shadows(&renderer, 0) ||
                !csb_v22_gl_renderer_draw_with_actors(&renderer, scene, crowded, 17,
                    projection, prior, sizeof(prior), W*4) ||
                !csb_v22_gl_renderer_set_torch_actor_shadows(&renderer, 1) ||
                !csb_v22_gl_renderer_draw_with_actors(&renderer, scene, crowded, 17,
                    projection, hostile, sizeof(hostile), W*4)) {
                free(outside); goto done;
            }
            free(outside);
            for (size_t i = 0; i < sizeof(prior); i += 4)
                changed += hostile[i]+hostile[i+1]+hostile[i+2] <
                           prior[i]+prior[i+1]+prior[i+2];
            if (changed < 20) {
                fprintf(stderr, "Crowded actor shadow changed only %d pixels\n", changed);
                goto done;
            }
        }
        draw.torch_light_intensity = 0;
        if (!csb_v22_gl_renderer_set_atmosphere(&renderer, 0.0f) ||
            !csb_v22_gl_renderer_set_volumetric_scattering(&renderer, 1.0f) ||
            !csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &draw, 1,
                projection, image, sizeof(image), W*4)) goto done;
    }
    /* A caller using a zero depth clear must not affect our GL_LESS pass,
     * and its clear value must survive the draw. */
    {
        GLdouble clear_depth = -1.0;
        glClearDepth(0.0);
        if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &draw, 1,
                projection, hostile, sizeof(hostile), W*4)) goto done;
        glGetDoublev(GL_DEPTH_CLEAR_VALUE, &clear_depth);
        if (clear_depth != 0.0 || memcmp(image, hostile, sizeof(image)) != 0) {
            fputs("Host depth clear state affected the CSB draw\n", stderr);
            goto done;
        }
    }
    /* Host samplers override texture filtering, including depth sampling.
     * Our scene and display passes must use their own texture parameters. */
    {
        GLuint sampler;
        GLint active, bound;
        glGenSamplers(1, &sampler);
        glSamplerParameteri(sampler, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glSamplerParameteri(sampler, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glSamplerParameteri(sampler, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glGetIntegerv(GL_ACTIVE_TEXTURE, &active);
        for (int unit = 0; unit < 10; ++unit) glBindSampler((GLuint)unit, sampler);
        if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &draw, 1,
                projection, hostile, sizeof(hostile), W*4)) goto done;
        if (memcmp(image, hostile, sizeof(image)) != 0) {
            fputs("Host sampler changed the CSB draw\n", stderr);
            goto done;
        }
        for (int unit = 0; unit < 10; ++unit) {
            glActiveTexture(GL_TEXTURE0 + unit);
            glGetIntegerv(GL_SAMPLER_BINDING, &bound);
            if (bound != (GLint)sampler) {
                fputs("Host sampler binding was not restored\n", stderr);
                goto done;
            }
        }
        glActiveTexture((GLenum)active);
        glDeleteSamplers(1, &sampler);
    }
    /* Indexed UBO binding 0 may be a range in a different buffer from
     * the generic binding. Both must survive a draw using wall shadows. */
    {
        GLuint buffers[2];
        GLint alignment = 0, generic = 0, indexed = 0;
        GLint64 start = -1, size = -1;
        glGetIntegerv(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT, &alignment);
        if (alignment < 1) goto done;
        glGenBuffers(2, buffers);
        glBindBuffer(GL_UNIFORM_BUFFER, buffers[0]);
        glBufferData(GL_UNIFORM_BUFFER, alignment + 256, NULL, GL_STATIC_DRAW);
        glBindBufferRange(GL_UNIFORM_BUFFER, 0, buffers[0], alignment, 256);
        glBindBuffer(GL_UNIFORM_BUFFER, buffers[1]);
        glBufferData(GL_UNIFORM_BUFFER, 256, NULL, GL_STATIC_DRAW);
        draw.torch_light_intensity = 0.5f;
        draw.torch_light_position[1] = 0.5f;
        draw.torch_light_position[2] = -0.5f;
        scene->wall_count = 1;
        scene->walls[0] = (CSB_V22_DrawWall){-0.5f, -0.25f, 0.5f, -0.25f,
                                             0.0f, 1.0f, 0, 0, 0, 0, 0};
        if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &draw, 1,
                projection, hostile, sizeof(hostile), W*4)) goto done;
        glGetIntegerv(GL_UNIFORM_BUFFER_BINDING, &generic);
        glGetIntegeri_v(GL_UNIFORM_BUFFER_BINDING, 0, &indexed);
        glGetInteger64i_v(GL_UNIFORM_BUFFER_START, 0, &start);
        glGetInteger64i_v(GL_UNIFORM_BUFFER_SIZE, 0, &size);
        if (generic != (GLint)buffers[1] || indexed != (GLint)buffers[0] ||
            start != alignment || size != 256 || glGetError() != GL_NO_ERROR) {
            fputs("Host uniform buffer bindings changed\n", stderr);
            goto done;
        }
        /* The wall affects illumination with the same torch and geometry. */
        scene->wall_count = 0;
        if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &draw, 1,
                projection, image, sizeof(image), W*4)) goto done;
        if (memcmp(image, hostile, sizeof(image)) == 0) {
            fputs("Wall shadow did not affect the draw\n", stderr);
            goto done;
        }
        /* Hard shadows isolate the source mask lookup. An opaque mask
         * matches the solid wall; a transparent mask matches no wall. */
        if (!csb_v22_gl_renderer_set_torch_shadow_radius(&renderer, 0.0f))
            goto done;
        scene->wall_count = 1;
        if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &draw, 1,
                projection, hostile, sizeof(hostile), W*4)) goto done;
        scene->walls[0].masked = 1;
        scene->walls[0].u0 = 0.8f; scene->walls[0].v0 = 0.8f;
        scene->walls[0].u1 = 0.7f; scene->walls[0].v1 = 0.7f;
        if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &draw, 1,
                projection, prior, sizeof(prior), W*4) ||
            memcmp(prior, hostile, sizeof(prior))) {
            fputs("Opaque wall mask differs from solid shadow\n", stderr);
            goto done;
        }
        scene->walls[0].u0 = 0.1f; scene->walls[0].v0 = 0.1f;
        scene->walls[0].u1 = 0.05f; scene->walls[0].v1 = 0.05f;
        if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &draw, 1,
                projection, prior, sizeof(prior), W*4)) goto done;
        scene->wall_count = 0;
        if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &draw, 1,
                projection, hostile, sizeof(hostile), W*4) ||
            memcmp(prior, hostile, sizeof(prior))) {
            fputs("Transparent wall mask casts a shadow\n", stderr);
            goto done;
        }
        /* A source-equivalent wide packet must produce identical pixels.
         * The 77th nearby wall must affect shadows beyond source capacity. */
        scene->wall_count = 1;
        scene->walls[0].masked = 0;
        wide->vertex_count = scene->vertex_count;
        memcpy(wide->vertices, scene->vertices,
               (size_t)scene->vertex_count * CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float));
        wide->walls[0] = scene->walls[0];
        wide->wall_count = 1;
        if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &draw, 1,
                projection, prior, sizeof(prior), W*4) ||
            !csb_v22_gl_renderer_draw_wide_with_actors(&renderer, wide, &draw, 1,
                projection, hostile, sizeof(hostile), W*4) ||
            memcmp(prior, hostile, sizeof(prior))) {
            fputs("Source-equivalent wide draw differs\n", stderr);
            goto done;
        }
        for (int j = 0; j < CSB_V22_DRAW_MAX_WALLS; ++j) {
            float x = 0.8f + j * 0.001f;
            wide->walls[j] = (CSB_V22_DrawWall){x, -0.5f, x + 0.0004f, -0.5f,
                                                0.95f, 1.0f, 0, 0, 0, 0, 0};
        }
        wide->walls[CSB_V22_DRAW_MAX_WALLS] = scene->walls[0];
        wide->wall_count = CSB_V22_DRAW_MAX_WALLS + 1;
        if (!csb_v22_gl_renderer_draw_wide_with_actors(&renderer, wide, &draw, 1,
                projection, prior, sizeof(prior), W*4)) goto done;
        --wide->wall_count;
        if (!csb_v22_gl_renderer_draw_wide_with_actors(&renderer, wide, &draw, 1,
                projection, hostile, sizeof(hostile), W*4) ||
            !memcmp(prior, hostile, sizeof(prior))) {
            fputs("Wide wall beyond source capacity did not cast a shadow\n", stderr);
            goto done;
        }
        ++wide->wall_count;
        wide->walls[CSB_V22_DRAW_MAX_WALLS].masked = 1;
        wide->walls[CSB_V22_DRAW_MAX_WALLS].u0 = 0.8f;
        wide->walls[CSB_V22_DRAW_MAX_WALLS].v0 = 0.8f;
        wide->walls[CSB_V22_DRAW_MAX_WALLS].u1 = 0.7f;
        wide->walls[CSB_V22_DRAW_MAX_WALLS].v1 = 0.7f;
        if (!csb_v22_gl_renderer_draw_wide_with_actors(&renderer, wide, &draw, 1,
                projection, image, sizeof(image), W*4) ||
            memcmp(image, prior, sizeof(image))) {
            fputs("Wide opaque mask differs from solid shadow\n", stderr);
            goto done;
        }
        wide->walls[CSB_V22_DRAW_MAX_WALLS].u0 = 0.1f;
        wide->walls[CSB_V22_DRAW_MAX_WALLS].v0 = 0.1f;
        wide->walls[CSB_V22_DRAW_MAX_WALLS].u1 = 0.05f;
        wide->walls[CSB_V22_DRAW_MAX_WALLS].v1 = 0.05f;
        if (!csb_v22_gl_renderer_draw_wide_with_actors(&renderer, wide, &draw, 1,
                projection, image, sizeof(image), W*4) ||
            memcmp(image, hostile, sizeof(image))) {
            fputs("Wide transparent mask casts a shadow\n", stderr);
            goto done;
        }
        wide->wall_count = CSB_V22_WIDE_MAX_WALLS + 1;
        if (csb_v22_gl_renderer_draw_wide_with_actors(&renderer, wide, &draw, 1,
                projection, hostile, sizeof(hostile), W*4)) goto done;
        scene->wall_count = 0;
        if (!csb_v22_gl_renderer_set_torch_shadow_radius(&renderer, 0.04f))
            goto done;
        glBindBufferBase(GL_UNIFORM_BUFFER, 0, 0);
        glBindBuffer(GL_UNIFORM_BUFFER, 0);
        glDeleteBuffers(2, buffers);
        /* Restore the image used by the earlier detail comparison. */
        draw.torch_light_intensity = 0;
        draw.detail_rgba = NULL; draw.detail_size = 0;
        if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &draw, 1,
                projection, prior, sizeof(prior), W*4)) goto done;
        draw.detail_rgba = detail; draw.detail_size = sizeof(detail);
        draw.torch_light_intensity = 0;
        if (!csb_v22_gl_renderer_draw_with_actors(&renderer, scene, &draw, 1,
                projection, image, sizeof(image), W*4)) goto done;
    }
    for (size_t i = 0; i < sizeof(image); i += 4)
        changed += memcmp(image+i, prior+i, 3) != 0;
    if (changed < 20) { fprintf(stderr, "Only %d pixels changed\n", changed); goto done; }
    printf("F31 armour aspects 4, Modern GL material changed %d pixels\n", changed);
    result = 0;
done:
    if (renderer.state) csb_v22_gl_renderer_destroy(&renderer);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    free(mesh); free(side); free(packet); free(wide); free(scene); free(graphics); free(exe);
    return result;
}

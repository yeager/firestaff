/* Compare borrowed GPU output with the established CPU readback path.
 * Run without arguments for a synthetic quad, or with DUNGEON, GRAPHICS
 * and executable paths for an original-media scene. */
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include "csb_v22_gl_renderer.h"
#include "csb_v22_source_projection.h"
#include "csb_v22_wide_cells.h"
#include "csb_v22_door_source.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_horizontal_source_mean.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 640, H = 180 };
static uint8_t atlas[CSB_V22_F31_ATLAS_RGBA_BYTES], detail[sizeof(atlas)];
static uint8_t dark_atlas[sizeof(atlas)], dark_detail[sizeof(atlas)];
static uint8_t cpu[W*H*4], gpu[sizeof(cpu)];
static CSB_V22_WideDrawPacket packet;
static CSB_V22_WideMesh mesh;
static CSB_V22_WideCells cells;
static CSB_V1_DungeonData dungeon;

static uint8_t *read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    long n;
    uint8_t *p;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) || (n=ftell(f)) <= 0 ||
        n > 32*1024*1024 || fseek(f,0,SEEK_SET) ||
        !(p=malloc((size_t)n))) { fclose(f); return NULL; }
    if (fread(p,1,(size_t)n,f) != (size_t)n) { free(p); fclose(f); return NULL; }
    fclose(f); *size=(size_t)n; return p;
}

static int read_square(void *p, int l, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(p,l,x,y);
}

static int read_set(void *p, int l, int x, int y)
{
    return csb_v22_door_set_from_dungeon(p,l,x,y);
}

static int original_scene(char **argv)
{
    size_t gs=0, es=0;
    uint8_t *graphics=read_file(argv[2],&gs), *exe=read_file(argv[3],&es);
    uint8_t palette[256][3];
    CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT];
    FILE *f=fopen(argv[1],"rb");
    int ok;
    if (!graphics || !exe || !f) {
        if (f) fclose(f);
        free(graphics); free(exe); return 77;
    }
    fclose(f);
    ok=!csb_v1_dungeon_load_from_file(&dungeon,argv[1]) &&
        csb_v22_fmtowns_base_palette_rgb6(exe,es,0,palette) &&
        csb_v22_fmtowns_build_albedo_atlas(graphics,gs,palette,atlas,sizeof(atlas),rects) &&
        csb_v22_fmtowns_estimate_detail_atlas(atlas,sizeof(atlas),rects,detail,sizeof(detail)) &&
        csb_v22_wide_cells_build(read_square,&dungeon,0,8,15,3,W,H,&cells) &&
        csb_v22_wide_mesh_build(&cells,0,3,csb_v22_door_vertical_from_dungeon,
                               read_set,&dungeon,&mesh) &&
        csb_v22_wide_draw_packet_build(&mesh,rects,&packet);
    if (ok) {
        /* Rebuild from the actual darkest source palette for a live update. */
        ok=csb_v22_fmtowns_base_palette_rgb6(exe,es,5,palette) &&
            csb_v22_fmtowns_build_albedo_atlas(graphics,gs,palette,
                dark_atlas,sizeof(dark_atlas),rects) &&
            csb_v22_fmtowns_estimate_detail_atlas(dark_atlas,sizeof(dark_atlas),
                rects,dark_detail,sizeof(dark_detail));
    }
    free(graphics); free(exe);
    return ok ? 1 : 0;
}

static void synthetic_scene(void)
{
    static const float vertices[6][8] = {
        {-1,0,-2, .5f,.5f, 0,0,1}, {1,0,-2, .5f,.5f, 0,0,1},
        {1,1,-2, .5f,.5f, 0,0,1}, {-1,0,-2, .5f,.5f, 0,0,1},
        {1,1,-2, .5f,.5f, 0,0,1}, {-1,1,-2, .5f,.5f, 0,0,1}
    };
    for (size_t i=0;i<sizeof(atlas);i+=4) {
        atlas[i]=180; atlas[i+1]=130; atlas[i+2]=90; atlas[i+3]=255;
        detail[i]=128; detail[i+1]=128; detail[i+2]=255; detail[i+3]=230;
    }
    memcpy(packet.vertices,vertices,sizeof(vertices));
    packet.vertex_count=6;
}

int main(int argc, char **argv)
{
    CSB_V22_GLRenderer renderer={0};
    SDL_Window *window=NULL;
    SDL_GLContext context=NULL;
    float env[CSB_V22_ENV_FLOATS], projection[16], invalid[16];
    unsigned texture, persistent;
    int result=1;
    if (argc != 1 && argc != 4) return 1;
    if (argc == 4) {
        int loaded=original_scene(argv);
        if (loaded == 77) return 77;
        if (!loaded) goto done;
    } else synthetic_scene();
    if (!SDL_Init(SDL_INIT_VIDEO)) { result=77; goto done; }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    window=SDL_CreateWindow("CSB wide shared test",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if (!window || !(context=SDL_GL_CreateContext(window))) { result=77; goto done; }
    for (size_t i=0;i<CSB_V22_ENV_FLOATS;++i) env[i]=.5f;
    if (!csb_v22_source_projection(W,H,projection) ||
        !csb_v22_gl_renderer_create(&renderer,W,H,atlas,sizeof(atlas),
            detail,sizeof(detail),env,CSB_V22_ENV_FLOATS)) goto done;
    texture=csb_v22_gl_renderer_draw_wide_shared(&renderer,&packet,NULL,0,projection);
    if (!texture || !glIsTexture(texture)) goto done;
    glBindTexture(GL_TEXTURE_2D,texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,gpu);
    if (glGetError()!=GL_NO_ERROR ||
        !csb_v22_gl_renderer_draw_wide(&renderer,&packet,projection,cpu,sizeof(cpu),W*4) ||
        memcmp(cpu,gpu,sizeof(cpu))) goto done;
    {
        int varied=0;
        for (size_t i=4; i<sizeof(gpu); i+=4)
            if (memcmp(gpu,gpu+i,3)) { varied=1; break; }
        if (!varied) goto done;
    }
    memcpy(invalid,projection,sizeof(invalid)); invalid[0]=NAN;
    if (csb_v22_gl_renderer_draw_wide_shared(&renderer,&packet,NULL,0,invalid) ||
        csb_v22_gl_renderer_draw_wide_shared(&renderer,NULL,NULL,0,projection) ||
        csb_v22_gl_renderer_draw_wide_shared(&renderer,&packet,NULL,1,projection)) goto done;
    persistent=csb_v22_gl_renderer_shared_output(&renderer,1);
    memset(cpu,0x5a,sizeof(cpu));
    if (persistent != texture ||
        !csb_v22_gl_renderer_draw_wide_shared(&renderer,&packet,NULL,0,projection) ||
        !csb_v22_gl_renderer_draw_wide(&renderer,&packet,projection,cpu,sizeof(cpu),W*4))
        goto done;
    for (size_t i=0;i<sizeof(cpu);++i) if (cpu[i]!=0x5a) goto done;
    csb_v22_gl_renderer_shared_output(&renderer,0);
    if (argc==4) {
        unsigned long bright=0, dark=0;
        float bright_floor[3], dark_floor[3];
        csb_v22_floor_source_mean(atlas,bright_floor);
        csb_v22_floor_source_mean(dark_atlas,dark_floor);
        printf("Original floor linear mean 0/5 %.6f/%.6f\n",bright_floor[0],dark_floor[0]);
        if (!(dark_floor[0]>0 && dark_floor[0]<bright_floor[0])) goto done;
        if (!csb_v22_gl_renderer_draw_wide(&renderer,&packet,projection,
                cpu,sizeof(cpu),W*4)) goto done;
        memcpy(gpu,cpu,sizeof(cpu));
        for (size_t i=0;i<sizeof(cpu);i+=4)
            bright+=cpu[i]+cpu[i+1]+cpu[i+2];
        if (!csb_v22_gl_renderer_update_materials(&renderer,dark_atlas,
                sizeof(dark_atlas),dark_detail,sizeof(dark_detail),
                env,CSB_V22_ENV_FLOATS) ||
            !csb_v22_gl_renderer_draw_wide(&renderer,&packet,projection,
                cpu,sizeof(cpu),W*4)) goto done;
        for (size_t i=0;i<sizeof(cpu);i+=4)
            dark+=cpu[i]+cpu[i+1]+cpu[i+2];
        printf("Original palette 0/5 RGB sums %lu/%lu\n",bright,dark);
        if (dark>=bright/2 ||
            !csb_v22_gl_renderer_update_materials(&renderer,atlas,sizeof(atlas),
                detail,sizeof(detail),env,CSB_V22_ENV_FLOATS) ||
            !csb_v22_gl_renderer_draw_wide(&renderer,&packet,projection,
                cpu,sizeof(cpu),W*4) || memcmp(cpu,gpu,sizeof(cpu))) goto done;
    }
    puts("Wide shared texture matches CPU output; output policy and rejection verified.");
    result=0;
done:
    if (renderer.state) csb_v22_gl_renderer_destroy(&renderer);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    csb_v1_dungeon_free(&dungeon);
    return result;
}

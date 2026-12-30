/* Exercise the real viewport texture through the standalone SDL compositor.
 * Original art and a controlled in-memory corridor; no live presenter. */
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include "csb_v22_gl_viewport.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_source_projection.h"
#include "csb_v22_wide_present.h"
#include "csb_v1_fmtowns_graphics_dat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(CSB_TEST_DUAL_QHD)
enum { W=5120, H=1440, BYTES=W*H*4 };
#elif defined(CSB_TEST_UHD)
enum { W=3840, H=2160, BYTES=W*H*4 };
#elif defined(CSB_TEST_WIDE_4K)
enum { W=3840, H=1080, BYTES=W*H*4 };
#else
enum { W=768, H=216, BYTES=W*H*4 };
#endif
static uint8_t cpu[BYTES], expected[BYTES], gpu[BYTES];
static uint8_t indices[320*200], hud_rgba[320*200*4];

typedef struct Capture {
    SDL_Renderer *renderer;
    CSB_V22_GLViewport *viewport;
    CSB_V1_BootProfile *profile;
    CSB_V1_RuntimeProfile *runtime;
    uint8_t (*palette)[3];
    float *projection;
    int calls;
} Capture;

static unsigned int produce_world(void *context, const CSB_V22_WideFrame *frame)
{
    Capture *c=context;
    int quads=0;
    memcpy(c->projection,frame->projection,sizeof(frame->projection));
    return csb_v22_gl_viewport_draw_wide_contents_shared(c->viewport,c->profile,
        c->runtime,c->palette,frame->projection,&quads);
}

static int capture_world(void *context, uint8_t *pixels, size_t size, int stride)
{
    Capture *c=context;
    int quads=0;
    ++c->calls;
    return SDL_FlushRenderer(c->renderer) &&
        csb_v22_gl_viewport_draw_wide_contents(c->viewport,c->profile,c->runtime,
            c->palette,c->projection,pixels,size,stride,&quads) && quads>0;
}

static uint8_t *read_file(const char *path, size_t *size)
{
    FILE *f=fopen(path,"rb");
    long n;
    uint8_t *p;
    if (!f) return NULL;
    if (fseek(f,0,SEEK_END) || (n=ftell(f))<=0 || n>32*1024*1024 ||
        fseek(f,0,SEEK_SET) || !(p=malloc((size_t)n))) { fclose(f); return NULL; }
    if (fread(p,1,(size_t)n,f)!=(size_t)n) { free(p); fclose(f); return NULL; }
    fclose(f); *size=(size_t)n; return p;
}

#define FAIL() do { fprintf(stderr, "wide viewport failure at line %d: %s\n", __LINE__, SDL_GetError()); goto done; } while (0)

int main(int argc, char **argv)
{
    CSB_V1_DungeonData dungeon={0};
    CSB_V1_BootProfile profile={0};
    CSB_V1_RuntimeProfile *runtime=NULL;
    CSB_V22_GLViewport viewport={0};
    SDL_Window *window=NULL;
    SDL_Renderer *renderer=NULL;
    SDL_Surface *surface=NULL,*converted=NULL;
    CSB_V22_WidePresenter *compositor=NULL;
    CSB_V22_WideFrame frame;
    CSB_V22_PointerHit hit;
    CSB_V22_WideHud hud;
    Capture capture={0};
    uint8_t *graphics=NULL,*exe=NULL,palette[256][3];
    size_t graphics_size=0,exe_size=0;
    float projection[16];
    unsigned texture=0;
    int result=1, level=-1, x, y, quads=-1, shared_quads=-2, mismatches=0;
    FILE *f;
    if (argc!=5) return 1;
    const int japanese=strcmp(argv[4],"J")==0;
    const int viewport_y=japanese ? 31 : 33;
    graphics=read_file(argv[2],&graphics_size);
    exe=read_file(argv[3],&exe_size);
    f=fopen(argv[1],"rb");
    if (!graphics || !exe || !f) { if (f) fclose(f); result=77; FAIL(); }
    fclose(f);
    if (csb_v1_dungeon_load_from_file(&dungeon,argv[1]) ||
        csb_v1_dungeon_initialize_new_game_sft_pc34(&dungeon) ||
        csb_v1_dungeon_initialize_new_game_things_pc34(&dungeon) ||
        dungeon.square_bytes!=1 ||
        !csb_v22_fmtowns_base_palette_rgb6(exe,exe_size,0,palette) ||
        !(runtime=calloc(1,sizeof(*runtime)))) FAIL();
    for (int l=0;l<dungeon.level_count;++l)
        if (dungeon.level_widths[l]>=16 && dungeon.level_heights[l]>=12) {
            level=l; break;
        }
    if (level<0) FAIL();
    x=dungeon.level_widths[level]/2; y=dungeon.level_heights[level]/2;
    /* Replace only the in-memory square bytes with a controlled corridor.
     * Retain original F31 atlas and the actual map dimensions/metadata. */
    for (int xx=0;xx<dungeon.level_widths[level];++xx)
        for (int yy=0;yy<dungeon.level_heights[level];++yy) {
            int offset=dungeon.level_offsets[level]+xx*dungeon.level_heights[level]+yy;
            int wall=xx==0 || yy==0 || xx==dungeon.level_widths[level]-1 ||
                     yy==dungeon.level_heights[level]-1 || (yy==y-4 && abs(xx-x)<=2) ||
                     ((xx==x-2 || xx==x+2) && yy<=y && yy>=y-4);
            dungeon.raw_data[offset]=wall ? 0 : 0x20;
        }
    dungeon.map_random_wall_ornament_count[level]=0;
    dungeon.map_random_floor_ornament_count[level]=0;
    csb_v1_runtime_init(runtime,NULL);
    runtime->variant_id=strcmp(argv[4],"J")==0 ?
        CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
    runtime->dungeon_handle=&dungeon;
    runtime->current_level=level; runtime->party_x=x; runtime->party_y=y;
    runtime->party_dir=0; runtime->dungeon_view_palette_index=0;
    profile.fmtowns_graphics_bytes=graphics; profile.fmtowns_graphics_size=graphics_size;
    profile.fmtowns_executable_bytes=exe; profile.fmtowns_executable_size=exe_size;
    if (!SDL_Init(SDL_INIT_VIDEO)) { result=77; FAIL(); }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    window=SDL_CreateWindow("CSB wide viewport SDL integration",W,H,
                            SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if (!window || !(renderer=SDL_CreateRenderer(window,"opengl"))) { result=77; FAIL(); }
    compositor=calloc(1,sizeof(*compositor));
    if (!compositor || !SDL_GL_GetCurrentContext() ||
        !csb_v22_wide_frame_build(W,H,0,viewport_y,100,&frame) ||
        !csb_v22_wide_hud_layout(W,H,viewport_y,&hud) ||
        !csb_v22_source_projection(W,H,projection) ||
        !SDL_RenderClear(renderer) || !SDL_FlushRenderer(renderer) ||
        !csb_v22_gl_viewport_open(&viewport,W,H,&profile,palette) ||
        !csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,cpu,sizeof(cpu),W*4,&quads) || quads<=0) FAIL();
    memcpy(expected,cpu,sizeof(cpu));
    {
        /* Use the original F31 C013 movement panel. The live M11 presenter
         * places it at (233,124) in English or (233,159) in Japanese,
         * clipping the Japanese 96px source by nine pixels on the left.
         * This is a partial HUD page, with the remaining lanes cleared. */
        static uint8_t movement[96*45];
        CSB_V1_FmtownsItemDecodeReceipt receipt={0};
        int source_width=japanese ? 96 : 87;
        int height=japanese ? 41 : 45;
        int top=japanese ? 159 : 124;
        int varied=0;
        if (!csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,13,
                movement,sizeof(movement),&receipt) ||
            !receipt.valid || receipt.width!=source_width ||
            receipt.height!=height) FAIL();
        for (int y=0;y<height;++y) {
            const uint8_t *row=movement+y*source_width+(japanese ? 9 : 0);
            memcpy(indices+(top+y)*320+233,row,87);
            for (int x=0;x<87;++x) if (row[x]!=row[0]) varied=1;
        }
        if (!varied) FAIL();
        for (int i=0;i<320*200;++i) {
            if (indices[i]>=16) FAIL();
            for (int c=0;c<3;++c) {
                uint8_t v=palette[indices[i]][c];
                hud_rgba[i*4+c]=(uint8_t)((v<<2)|(v>>4));
            }
            hud_rgba[i*4+3]=255;
        }
    }
    {
        uint8_t hud_palette[256][3];
        for (int i=0;i<256;++i) memcpy(hud_palette[i],palette[i%16],3);
        if (!csb_v22_wide_hud_composite(&hud,hud_rgba,sizeof(hud_rgba),320*4,
                                         expected,sizeof(expected),W*4)) FAIL();
        capture=(Capture){renderer,&viewport,&profile,runtime,palette,projection,0};
        if (!csb_v22_wide_present(compositor,renderer,&frame,indices,hud_palette,
                                  produce_world,capture_world,&capture) || capture.calls ||
            csb_v22_wide_present_route_window(compositor,W,H,W/2,H/2,&hit)!=
                CSB_V22_POINTER_WORLD ||
            hud.destination[0].x<=0 ||
            csb_v22_wide_present_route_window(compositor,W,H,hud.destination[0].x,0,&hit)!=
                CSB_V22_POINTER_HUD ||
            csb_v22_wide_present_route_window(compositor,W,H,0,0,&hit)==
                CSB_V22_POINTER_HUD) FAIL();
        texture=compositor->compositor.world_name;
        if (!texture || !glIsTexture(texture)) FAIL();
    }
    surface=SDL_RenderReadPixels(renderer,NULL);
    if (!surface || !(converted=SDL_ConvertSurface(surface,SDL_PIXELFORMAT_RGBA32)) ||
        converted->w!=W || converted->h!=H) FAIL();
    for (int yy=0;yy<H;++yy) for (int xx=0;xx<W;++xx) {
        const uint8_t *p=(const uint8_t *)converted->pixels+(size_t)yy*converted->pitch+xx*4;
        const uint8_t *q=expected+((size_t)yy*W+xx)*4;
        if (memcmp(p,q,4)) {
            if (++mismatches<4)
                fprintf(stderr,"pixel %d,%d SDL %u,%u,%u,%u expected %u,%u,%u,%u\n",
                  xx,yy,p[0],p[1],p[2],p[3],q[0],q[1],q[2],q[3]);
        }
    }
    if (mismatches || capture.calls ||
        !csb_v22_wide_present_capture(compositor,gpu,sizeof(gpu),W*4) ||
        capture.calls!=1 || memcmp(gpu,expected,sizeof(gpu)) ||
        csb_v22_wide_present_capture(compositor,gpu,sizeof(gpu)-1,W*4) ||
        capture.calls!=1) FAIL();
    {
        CSB_V22_WideFrame invalid=frame;
        invalid.projection[0]=0;
        if (csb_v22_wide_present(compositor,renderer,&invalid,indices,
                (const uint8_t (*)[3])palette,produce_world,capture_world,&capture) ||
            csb_v22_wide_present_route_window(compositor,W,H,0,0,&hit)!=
                CSB_V22_POINTER_INVALID) FAIL();
    }
    csb_v22_wide_present_reset(compositor);
    if (!glIsTexture(texture) || csb_v22_wide_present_capture(compositor,gpu,sizeof(gpu),W*4)) FAIL();
    if (csb_v22_wide_present_route_window(compositor,W,H,0,0,&hit)!=
        CSB_V22_POINTER_INVALID) FAIL();
    /* The CPU policy must remain usable after the shared draw and SDL reset. */
    if (!SDL_FlushRenderer(renderer) ||
        !csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,gpu,sizeof(gpu),W*4,&shared_quads) ||
        shared_quads!=quads || memcmp(cpu,gpu,sizeof(cpu))) FAIL();
    printf("F31%s %dx%d viewport/SDL: exact %d pixels, quads=%d, lazy capture/reset OK\n",
           argv[4],W,H,W*H,quads);
    result=0;
done:
    if (compositor) csb_v22_wide_present_reset(compositor);
    free(compositor);
    if (converted) SDL_DestroySurface(converted);
    if (surface) SDL_DestroySurface(surface);
    csb_v22_gl_viewport_close(&viewport);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    if (runtime) { runtime->dungeon_handle=NULL; csb_v1_runtime_cleanup(runtime); }
    free(runtime); csb_v1_dungeon_free(&dungeon); free(graphics); free(exe);
    return result;
}

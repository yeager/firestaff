/* Opt-in benchmark for the real wide viewport. Each sample includes a GL
 * completion wait. Original assets remain in memory; the corridor is controlled.
 * Run with DUNGEON.DAT GRAPHICS.DAT CHTWE/J.EXP E/J WIDTH HEIGHT FRAMES
 * and optionally SCENE_SCALE in the range 0.5 to 1.0. Set
 * FIRESTAFF_CSB_WIDE_BENCH_TEMPORAL=1 for the live presenter's temporal
 * AA and motion blur settings. Use "reset" to restart temporal history
 * before each draw and measure first frames separately. */
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include "csb_v22_gl_viewport.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_source_projection.h"
#include "csb_v22_render_extent.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

enum { MAX_SAMPLES=10 };

static int compare_double(const void *a, const void *b)
{
    double x=*(const double *)a, y=*(const double *)b;
    return (x>y)-(x<y);
}

static double milliseconds(Uint64 start, Uint64 end)
{
    return (double)(end-start)*1000.0/(double)SDL_GetPerformanceFrequency();
}

static int benchmark(CSB_V22_GLViewport *viewport, CSB_V1_BootProfile *profile,
    CSB_V1_RuntimeProfile *runtime, uint8_t palette[256][3], float projection[16],
    int width, int height, int frames, uint8_t *pixels, size_t bytes, int shared,
    int reset_history)
{
    double submit[MAX_SAMPLES], total[MAX_SAMPLES];
    int quads=0;
    for (int i=-1;i<frames;++i) {
        Uint64 start, submitted, finished;
        unsigned texture=0;
        int ok;
        if (reset_history && !csb_v22_gl_viewport_reset_temporal_aa(viewport)) return 0;
        glFinish();
        start=SDL_GetPerformanceCounter();
        if (shared) {
            texture=csb_v22_gl_viewport_draw_wide_contents_shared(
                viewport,profile,runtime,palette,projection,&quads);
            ok=texture!=0;
        } else {
            ok=csb_v22_gl_viewport_draw_wide_contents(viewport,profile,runtime,palette,
                projection,pixels,bytes,width*4,&quads);
        }
        submitted=SDL_GetPerformanceCounter();
        glFinish();
        finished=SDL_GetPerformanceCounter();
        if (!ok || quads<=0 || glGetError()!=GL_NO_ERROR) return 0;
        if (i>=0) {
            submit[i]=milliseconds(start,submitted);
            total[i]=milliseconds(start,finished);
        }
    }
    qsort(submit,frames,sizeof(*submit),compare_double);
    qsort(total,frames,sizeof(*total),compare_double);
    printf("%s %dx%d frames=%d quads=%d submit_ms[min/median/max]=%.2f/%.2f/%.2f "
           "complete_ms[min/median/max]=%.2f/%.2f/%.2f\n",
           shared ? "shared" : "readback",width,height,frames,quads,
           submit[0],(submit[(frames-1)/2]+submit[frames/2])*0.5,submit[frames-1],
           total[0],(total[(frames-1)/2]+total[frames/2])*0.5,total[frames-1]);
    return 1;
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
    SDL_GLContext context=NULL;
    uint8_t *graphics=NULL,*exe=NULL,*pixels=NULL,palette[256][3];
    size_t graphics_size=0,exe_size=0;
    float projection[16];
    int result=1, level=-1, x, y, width, height, frames;
    const char *temporal_env=getenv("FIRESTAFF_CSB_WIDE_BENCH_TEMPORAL");
    int reset_history=temporal_env && !strcmp(temporal_env,"reset");
    int temporal=reset_history || (temporal_env && !strcmp(temporal_env,"1"));
    float scene_scale=1.0f;
    size_t bytes;
    FILE *f;
    if ((argc!=8 && argc!=9) || (strcmp(argv[4],"E") && strcmp(argv[4],"J"))) return 1;
    if (argc==9) {
        char *end=NULL;
        scene_scale=strtof(argv[8],&end);
        if (!end || *end || !isfinite(scene_scale) ||
            scene_scale<0.5f || scene_scale>1.0f) return 1;
    }
    width=atoi(argv[5]); height=atoi(argv[6]); frames=atoi(argv[7]);
    if (width<320 || height<200 || height>2160 ||
        !csb_v22_render_extent_valid(width,height) ||
        (long)width*5 < (long)height*8 ||
        (long)width*9 > (long)height*32 ||
        frames<1 || frames>MAX_SAMPLES) return 1;
    bytes=(size_t)width*height*4;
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
    window=SDL_CreateWindow("CSB wide viewport benchmark",32,32,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if (!window || !(context=SDL_GL_CreateContext(window))) { result=77; FAIL(); }
    if (reset_history) puts("Resetting temporal history before each frame");
    printf("scene_scale=%.3f temporal=%d GL vendor=%s renderer=%s version=%s\n",scene_scale,temporal,
        (const char *)glGetString(GL_VENDOR),(const char *)glGetString(GL_RENDERER),
        (const char *)glGetString(GL_VERSION));
    pixels=malloc(bytes);
    if (!pixels || !csb_v22_source_projection(width,height,projection) ||
        !csb_v22_gl_viewport_open_scaled(&viewport,width,height,scene_scale,
                                         &profile,palette) ||
        (temporal && (!csb_v22_gl_viewport_set_temporal_aa(&viewport,1) ||
                      !csb_v22_gl_viewport_set_motion_blur(&viewport,0.15f))) ||
        !benchmark(&viewport,&profile,runtime,palette,projection,width,height,frames,
                   pixels,bytes,1,reset_history) ||
        !benchmark(&viewport,&profile,runtime,palette,projection,width,height,frames,
                   pixels,bytes,0,reset_history)) FAIL();
    /* Optional raw RGBA capture of the last readback for local A/B review.
     * The caller chooses the destination outside the repository. */
    {
        const char *capture=getenv("FIRESTAFF_CSB_WIDE_BENCH_CAPTURE");
        if (capture && *capture) {
            FILE *out=fopen(capture,"wb");
            if (!out) FAIL();
            if (fwrite(pixels,1,bytes,out)!=bytes) { fclose(out); FAIL(); }
            if (fclose(out)) FAIL();
        }
    }
    result=0;
done:
    csb_v22_gl_viewport_close(&viewport);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    if (runtime) { runtime->dungeon_handle=NULL; csb_v1_runtime_cleanup(runtime); }
    free(pixels); free(runtime); csb_v1_dungeon_free(&dungeon); free(graphics); free(exe);
    return result;
}

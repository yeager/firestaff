/* Opt-in original-media benchmark for a fixed CSB Viper Demon view.
 * The archive remains local. Run with ARCHIVE.zip E|J WIDTH HEIGHT FRAMES
 * SCALE shared|readback. GPU completion is included in each sample. */
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v1_fmtowns_cd.h"
#include "csb_v1_f0093_replacement_palette_pc34_compat.h"
#include "csb_v1_fmtowns_f0093_viewport_palette.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_source_projection.h"
#include "csb_v22_gl_viewport.h"
#include "csb_v22_render_extent.h"
#include "firestaff_zip_extract.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MINI_DUNGEON_OFFSET = 10092, MAX_SAMPLES = 10 };

/* CJDATA/MINI.DAT ends at 1579. PORTRAIT is the last directory at 1580.
 * Read just this prefix and validate the individual members in memory. */
static const size_t prefix = 1581u * CSB_FMTOWNS_CD_RAW_SECTOR_SIZE;

static int member(const uint8_t *image, const CSB_V1_FmtownsCdLayout *cd,
                  const char *dir, const char *name, uint8_t *out, size_t size,
                  uint32_t expected)
{
    const CSB_V1_FmtownsCdFile *entry = csb_v1_fmtowns_cd_find(cd, dir, name);
    uint32_t hash = 2166136261u;
    if (!entry || entry->size != size ||
        csb_v1_fmtowns_cd_extract(image, prefix, entry, out, size)) return 0;
    for (size_t i = 0; i < size; ++i) hash = (hash ^ out[i]) * 16777619u;
    return hash == expected;
}

/* Read the ordered owners as M11 does in m11_csb_runtime_f0093_map.
 * DUNVIEW.C G0219:1651, F0093:2805-2815 and DRAWVIEW.C F0695:682-697.
 * On map 0 the Viper Demon owns both replacement registers. */
static int viper_palette(const CSB_V1_DungeonData *d, uint8_t rgb[256][3])
{
    struct DungeonMapDesc_Compat map = {0};
    CSB_V1_F0093Graphics558ReceiptPc34 graphics;
    CSB_V1_F0093ReplacementPaletteReceiptPc34 owners;
    const uint8_t order[] = {19, 15, 23, 26, 22, 11};
    if (d->level_count <= 0 || d->map_creature_type_count[0] != 6 ||
        d->level_offsets[0] < 0 || d->raw_size < 3) return 0;
    size_t offset = (size_t)d->level_offsets[0] +
                    (size_t)d->level_widths[0]*d->level_heights[0];
    if (offset > (size_t)d->raw_size - sizeof(order) ||
        memcmp(d->raw_data + offset, order, sizeof(order))) return 0;
    map.creatureTypeCount = sizeof(order);
    memcpy(map.allowedCreatureTypes, d->raw_data + offset, sizeof(order));
    if (!csb_v1_f0093_pc34_graphics558_receipt(&graphics) ||
        !csb_v1_f0093_build_replacement_palette_receipt_pc34(&map, &graphics, &owners) ||
        owners.palette_9.source_creature_type != 22 ||
        owners.palette_10.source_creature_type != 22) return 0;
    csb_v1_fmtowns_f0093_viewport_palette(rgb, 0,
        owners.palette_9.replacement_set_index, owners.palette_10.replacement_set_index);
    static const uint8_t reds[2][3] = {{32,0,0}, {24,0,0}};
    return !memcmp(rgb+9, reds, sizeof(reds));
}


static int compare_double(const void *a, const void *b)
{
    double x=*(const double *)a, y=*(const double *)b;
    return (x>y)-(x<y);
}

static int argument_int(const char *text, int low, int high)
{
    char *end=NULL;
    long n=strtol(text,&end,10);
    return end && *text && !*end && n>=low && n<=high ? (int)n : 0;
}

int main(int argc, char **argv)
{
    const char *image_name="Dungeon Master Chaos Strikes Back (1990)(Victor)(Jp-En).img";
    CSB_V1_FmtownsCdLayout cd;
    CSB_V1_FmtownsItemDecodeReceipt receipt={0};
    CSB_V1_DungeonData dungeon={0};
    CSB_V22_GLViewport viewport={0};
    CSB_V1_BootProfile *profile=NULL;
    SDL_GLContext context=NULL;
    SDL_Window *window=NULL;
    uint8_t mini[43208], graphics[402676], exe[284416], layout[10000];
    uint8_t palette[256][3], *image=NULL, *pixels=NULL;
    size_t image_size=0, bytes, mini_size, graphics_size, exe_size;
    float projection[16], scale;
    double samples[MAX_SAMPLES];
    int width, height, frames, ja, shared, quads=0, result=1, initialized=0;
    const char *temporal_env=getenv("FIRESTAFF_CSB_SCENE_BENCH_TEMPORAL");
    const char *motion_env=getenv("FIRESTAFF_CSB_SCENE_BENCH_MOTION");
    int temporal=temporal_env && !strcmp(temporal_env,"1");
    int motion=motion_env && !strcmp(motion_env,"1");
    char *end=NULL;
    if (argc!=8 || (strcmp(argv[2],"E") && strcmp(argv[2],"J")) ||
        (strcmp(argv[7],"shared") && strcmp(argv[7],"readback"))) return 1;
    ja=!strcmp(argv[2],"J"); shared=!strcmp(argv[7],"shared");
    width=argument_int(argv[3],320,8192);
    height=argument_int(argv[4],200,2160);
    frames=argument_int(argv[5],1,MAX_SAMPLES);
    scale=strtof(argv[6],&end);
    if (!width || !height || !frames || !end || *end || !isfinite(scale) ||
        scale<0.5f || scale>1.0f || !csb_v22_render_extent_valid(width,height) ||
        (long)width*5<(long)height*8 || (long)width*9>(long)height*32) return 1;
    bytes=(size_t)width*height*4;
    mini_size=ja?43208u:42776u;
    graphics_size=ja?402676u:402274u;
    exe_size=ja?284416u:283936u;
    if (firestaff_zip_extract_range_by_name(argv[1],image_name,0,prefix,
                                              &image,&image_size) ||
        image_size!=prefix || csb_v1_fmtowns_cd_parse(image,image_size,&cd) ||
        !member(image,&cd,ja?"CJDATA":"CDATA","MINI.DAT",mini,mini_size,
                ja?0x284799d1u:0x494999c9u) ||
        !member(image,&cd,ja?"CJDATA":"CDATA","GRAPHICS.DAT",graphics,graphics_size,
                ja?0x41dbd726u:0x7d5a5e41u) ||
        !member(image,&cd,NULL,ja?"CHTWJ.EXP":"CHTWE.EXP",exe,exe_size,
                ja?0xf937db45u:0x3da136f6u) ||
        !csb_v1_fmtowns_graphics_copy_raw_item(graphics,graphics_size,696,
            layout,sizeof(layout),&receipt) || !receipt.valid ||
        !csb_v22_fmtowns_base_palette_rgb6(exe,exe_size,0,palette) ||
        csb_v1_dungeon_load_source_bytes(&dungeon,mini+MINI_DUNGEON_OFFSET,
                                        (int)mini_size-MINI_DUNGEON_OFFSET-2) ||
        !viper_palette(&dungeon,palette) ||
        !(profile=calloc(1,sizeof(*profile)))) goto done;
    profile->fmtowns_graphics_bytes=graphics;
    profile->fmtowns_graphics_size=graphics_size;
    profile->fmtowns_executable_bytes=exe;
    profile->fmtowns_executable_size=exe_size;
    profile->fmtowns_layout696_bytes=layout;
    profile->fmtowns_layout696_size=receipt.stream_byte_count;
    profile->variant_id=ja?CSB_V1_VARIANT_FMTOWNS_JA:CSB_V1_VARIANT_FMTOWNS_EN;
    CSB_V1_RuntimeProfile *runtime=&profile->runtime;
    csb_v1_runtime_init(runtime,NULL); initialized=1;
    runtime->variant_id=profile->variant_id;
    runtime->dungeon_handle=&dungeon;
    runtime->current_level=0;
    runtime->party_x=runtime->party_state.PartyMapX=19;
    runtime->party_y=runtime->party_state.PartyMapY=4;
    runtime->party_dir=runtime->party_state.PartyDirection=3;
    if (csb_v1_runtime_f0195_group_add_all_active_groups(runtime)<=0) goto done;
    int found=0;
    for (int i=0;i<runtime->active_group_state_count;++i) {
        const CSB_V1_RuntimeActiveGroupState *group=&runtime->active_group_state[i];
        if (group->valid && (group->group_thing&0x3fff)==0x1027) ++found;
    }
    if (!found || !SDL_Init(SDL_INIT_VIDEO)) goto done;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    window=SDL_CreateWindow("CSB original scene benchmark",32,32,
                             SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if (!window || !(context=SDL_GL_CreateContext(window))) goto done;
    printf("GL renderer=%s version=%s edition=%s scale=%.2f mode=%s\n",
           (const char *)glGetString(GL_RENDERER),(const char *)glGetString(GL_VERSION),
           argv[2],scale,argv[7]);
    printf("temporal=%d motion=%d\n",temporal,motion);
    if ((!shared && !(pixels=malloc(bytes))) ||
        !csb_v22_source_projection(width,height,projection) ||
        !csb_v22_gl_viewport_open_scaled(&viewport,width,height,scale,profile,palette) ||
        (temporal && (!csb_v22_gl_viewport_set_temporal_aa(&viewport,1) ||
                      !csb_v22_gl_viewport_set_motion_blur(&viewport,0.15f))) ||
        (shared && !csb_v22_gl_viewport_shared_output(&viewport,1))) goto done;
    const float base_clip_x=projection[12];
    for (int i=-1;i<frames;++i) {
        /* Translate the camera laterally by 0.0125 square per frame.
         * The dungeon and actor state stay fixed. */
        if (motion) projection[12]=base_clip_x+projection[0]*0.0125f*(i+1);
        glFinish();
        Uint64 start=SDL_GetPerformanceCounter();
        int ok=csb_v22_gl_viewport_draw(&viewport,profile,runtime,palette,projection,
                                         pixels,shared?0:bytes,shared?0:width*4,&quads);
        glFinish();
        Uint64 finish=SDL_GetPerformanceCounter();
        if (!ok || quads<=0 || glGetError()!=GL_NO_ERROR) goto done;
        if (i>=0) samples[i]=(double)(finish-start)*1000.0/SDL_GetPerformanceFrequency();
    }
    qsort(samples,frames,sizeof(*samples),compare_double);
    printf("F31%s C22 %dx%d frames=%d quads=%d complete_ms[min/median/max]=%.2f/%.2f/%.2f\n",
           argv[2],width,height,frames,quads,samples[0],
           0.5*(samples[(frames-1)/2]+samples[frames/2]),samples[frames-1]);
    result=0;
done:
    csb_v22_gl_viewport_close(&viewport);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    if (initialized) {
        profile->runtime.dungeon_handle=NULL;
        csb_v1_runtime_cleanup(&profile->runtime);
    }
    csb_v1_dungeon_free(&dungeon);
    free(profile); free(pixels); free(image);
    return result;
}

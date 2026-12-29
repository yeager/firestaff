/* F0172 floor types with controlled F31 scenery and original graphics. */
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include "csb_v22_gl_viewport.h"
#include "csb_v22_gl_session.h"
#include "csb_v22_gl_renderer.h"
#include "csb_v22_half.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_source_projection.h"
#include "csb_v1_fmtowns_graphics_dat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

enum { W=704, H=216 };
static uint8_t plain[W*H*4], decorated[sizeof(plain)], shared[sizeof(plain)];
static float hdr[W*H*4];
static uint16_t hdr_half[W*H*4];
static uint16_t hdr_spans[W*H*4];
static uint8_t layout[65536];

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

#define FAIL() do { fprintf(stderr,"Floor viewport failed at line %d: %s\n", \
    __LINE__,SDL_GetError()); goto done; } while (0)

/* A controlled linear background and exposure exercise the HDR transfer
 * independently of incidental highlights in the source-scene fixture. */
static int check_hdr_headroom(void)
{
    enum { S=32 };
    static uint8_t albedo[CSB_V22_F31_ATLAS_RGBA_BYTES];
    static uint8_t detail[sizeof(albedo)];
    static float environment[CSB_V22_ENV_FLOATS];
    static CSB_V22_DrawPacket packet;
    float projection[16], low[S*S*4], high[S*S*4];
    CSB_V22_GLRenderer renderer={0};
    int ok=0;
    for (size_t i=0;i<sizeof(albedo);i+=4) {
        albedo[i+3]=255;
        detail[i]=128; detail[i+1]=128; detail[i+2]=255; detail[i+3]=255;
    }
    /* A valid triangle outside the view leaves the controlled background
     * unobstructed. The ordinary scene path still runs. */
    packet.vertex_count=3;
    for (int i=0;i<3;++i) {
        float *v=packet.vertices+i*CSB_V22_DRAW_VERTEX_FLOATS;
        v[0]=1000.0f+(float)(i==1); v[1]=(float)(i==2); v[2]=-1.0f;
        v[3]=v[4]=0.5f; v[5]=0; v[6]=1; v[7]=0;
    }
    if (!csb_v22_source_projection(S,S,projection) ||
        !csb_v22_gl_renderer_create(&renderer,S,S,albedo,sizeof(albedo),
            detail,sizeof(detail),environment,CSB_V22_ENV_FLOATS) ||
        !csb_v22_gl_renderer_set_background(&renderer,0.8f,0.6f,0.4f) ||
        !csb_v22_gl_renderer_set_bloom(&renderer,0) ||
        !csb_v22_gl_renderer_set_atmosphere(&renderer,0) ||
        !csb_v22_gl_renderer_shared_output(&renderer,1) ||
        !csb_v22_gl_renderer_set_hdr_output(&renderer,4.0f) ||
        !csb_v22_gl_renderer_set_exposure(&renderer,0.5f) ||
        !csb_v22_gl_renderer_draw(&renderer,&packet,projection,NULL,0,0) ||
        !csb_v22_gl_renderer_read_hdr(&renderer,low,S*S*4) ||
        !csb_v22_gl_renderer_set_exposure(&renderer,2.0f) ||
        !csb_v22_gl_renderer_draw(&renderer,&packet,projection,NULL,0,0) ||
        !csb_v22_gl_renderer_read_hdr(&renderer,high,S*S*4)) goto done;
    for (int i=0;i<S*S;++i) {
        const float *a=low+4*i, *b=high+4*i;
        if (!isfinite(a[0]) || !isfinite(b[0]) ||
            a[0]<=0 || a[0]>=1.0f || b[0]<=1.1f || b[0]>4.01f ||
            a[3]!=1.0f || b[3]!=1.0f) goto done;
    }
    ok=1;
done:
    csb_v22_gl_renderer_destroy(&renderer);
    return ok;
}

static int hdr_has_rgb(const float *pixels, size_t count)
{
    for (size_t i=0;i<count;i+=4)
        if (pixels[i]>0.01f || pixels[i+1]>0.01f || pixels[i+2]>0.01f) return 1;
    return 0;
}

int main(int argc, char **argv)
{
    static CSB_V1_BootProfile profile;
    CSB_V1_DungeonData dungeon={0};
    CSB_V22_GLViewport viewport={0};
    CSB_V1_RuntimeProfile *runtime, *other=NULL;
    SDL_Window *window=NULL;
    SDL_GLContext context=NULL;
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t *graphics=NULL,*exe=NULL,palette[256][3];
    size_t graphics_size=0,exe_size=0,changed=0;
    float projection[16];
    int result=1,level=-1,x,y,target=-1,quads=-1,shared_quads=-1;
    unsigned texture;
    if (argc!=5) return 1;
    graphics=read_file(argv[2],&graphics_size);
    exe=read_file(argv[3],&exe_size);
    FILE *f=fopen(argv[1],"rb");
    if (!graphics || !exe || !f) { if (f) fclose(f); result=77; FAIL(); }
    fclose(f);
    if (csb_v1_dungeon_load_from_file(&dungeon,argv[1]) ||
        csb_v1_dungeon_initialize_new_game_sft_pc34(&dungeon) ||
        csb_v1_dungeon_initialize_new_game_things_pc34(&dungeon) ||
        !csb_v22_fmtowns_base_palette_rgb6(exe,exe_size,0,palette) ||
        !csb_v1_fmtowns_graphics_copy_raw_item(graphics,graphics_size,696,
            layout,sizeof(layout),&receipt) || !receipt.valid) FAIL();
    size_t layout_size=receipt.stream_byte_count;
    for (int l=0;l<dungeon.level_count;++l)
        if (dungeon.level_widths[l]>=16 && dungeon.level_heights[l]>=12) {
            level=l; break;
        }
    if (level<0) FAIL();
    x=dungeon.level_widths[level]/2; y=dungeon.level_heights[level]/2;
    for (int xx=0;xx<dungeon.level_widths[level];++xx)
        for (int yy=0;yy<dungeon.level_heights[level];++yy) {
            int offset=dungeon.level_offsets[level]+xx*dungeon.level_heights[level]+yy;
            int wall=xx==0 || yy==0 || xx==dungeon.level_widths[level]-1 ||
                yy==dungeon.level_heights[level]-1 || yy==y-4;
            dungeon.raw_data[offset]=wall ? 0 : 0x20;
        }
    dungeon.map_random_wall_ornament_count[level]=0;
    dungeon.map_floor_ornament_count[level]=0;
    dungeon.map_random_floor_ornament_count[level]=0;
    profile.variant_id=!strcmp(argv[4],"J") ?
        CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
    profile.fmtowns_graphics_bytes=graphics;
    profile.fmtowns_graphics_size=graphics_size;
    profile.fmtowns_executable_bytes=exe;
    profile.fmtowns_executable_size=exe_size;
    profile.fmtowns_layout696_bytes=layout;
    profile.fmtowns_layout696_size=layout_size;
    runtime=&profile.runtime;
    csb_v1_runtime_init(runtime,NULL);
    runtime->variant_id=profile.variant_id;
    runtime->dungeon_handle=&dungeon;
    runtime->current_level=level; runtime->party_x=x; runtime->party_y=y;
    runtime->party_dir=0; runtime->dungeon_view_palette_index=0;
    /* Add a single source scent to the near centre corridor. The square
     * itself stays unchanged, and no ordinary floor ornament is present. */
    {
        int tx,ty;
        if (csb_v1_dungeon_f0150_get_relative_location_pc34(
                0,1,0,x,y,&tx,&ty) || tx<0 || ty<0 ||
            tx>=dungeon.level_widths[level] || ty>=dungeon.level_heights[level]) FAIL();
        target=dungeon.level_offsets[level]+tx*dungeon.level_heights[level]+ty;
        if (dungeon.raw_data[target]!=0x20) FAIL();
        runtime->pc34_party_scents.count=1;
        runtime->pc34_party_scents.firstScentIndex=0;
        runtime->pc34_party_scents.lastScentIndex=1;
        runtime->pc34_party_scents.entries[0].mapIndex=(uint16_t)level;
        runtime->pc34_party_scents.entries[0].mapX=(uint16_t)tx;
        runtime->pc34_party_scents.entries[0].mapY=(uint16_t)ty;
        if (!csb_v1_boot_floor_footprints_visible_pc34(&profile,1,0)) FAIL();
    }
    if (!SDL_Init(SDL_INIT_VIDEO)) { result=77; FAIL(); }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    window=SDL_CreateWindow("CSB wide floor viewport",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if (!window || !(context=SDL_GL_CreateContext(window))) { result=77; FAIL(); }
    if (!csb_v22_source_projection(W,H,projection) ||
        !csb_v22_gl_viewport_open(&viewport,W,H,&profile,palette)) FAIL();
    /* F0172: closed/open pits, teleporters and open fake walls share
     * the floor-sensor scan. Footprints require a closed or imaginary
     * pit, while teleporters and open fake walls allow the scent pass. */
    static const struct { int raw, visible; } cases[] = {
        {0x40,1}, {0x48,0}, {0x49,1}, {0x4c,0}, {0x4d,1},
        {0xa0,1}, {0xa8,1}, {0xac,1}, {0xc4,1}, {0xcc,1}
    };
    for (size_t c=0;c<sizeof(cases)/sizeof(cases[0]);++c) {
        dungeon.raw_data[target]=(uint8_t)cases[c].raw;
        runtime->pc34_party_scents.lastScentIndex=0;
        if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                projection,plain,sizeof(plain),W*4,&quads)) {
            fprintf(stderr,"Plain square %02x rejected\n",cases[c].raw); FAIL();
        }
        runtime->pc34_party_scents.lastScentIndex=1;
        if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
        changed=0;
        for (size_t i=0;i<sizeof(plain);i+=4)
            changed+=memcmp(plain+i,decorated+i,3)!=0;
        if ((changed>=20)!=cases[c].visible || (!cases[c].visible && changed)) {
            fprintf(stderr,"Square %02x changed %zu pixels\n",cases[c].raw,changed); FAIL();
        }
        printf("Square %02x footprint %zu pixels\n",cases[c].raw,changed);
    }
    /* F0172 skips the ornament scan for stairs and doors. Stairs
     * disallow footprints; doors permit them. A door requires a source
     * door thing for geometry, so the natural pose probe covers it. */
    dungeon.raw_data[target]=0x68;
    runtime->pc34_party_scents.lastScentIndex=0;
    if (csb_v1_boot_floor_ornament_ordinal_pc34(&profile,1,0) ||
        csb_v1_boot_floor_footprints_visible_pc34(&profile,1,0) ||
        !csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,
            palette,projection,plain,sizeof(plain),W*4,&quads)) FAIL();
    runtime->pc34_party_scents.lastScentIndex=1;
    if (csb_v1_boot_floor_footprints_visible_pc34(&profile,1,0) ||
        !csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,
            palette,projection,decorated,sizeof(decorated),W*4,&quads) ||
        memcmp(plain,decorated,sizeof(plain))) FAIL();
    dungeon.raw_data[target]=0x94;
    if (csb_v1_boot_floor_ornament_ordinal_pc34(&profile,1,0) ||
        !csb_v1_boot_floor_footprints_visible_pc34(&profile,1,0)) FAIL();
    dungeon.raw_data[target]=0xcc;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
    /* D4 is an object-only pass in F31 F0128. A visible scent on a
     * door there must not trigger the floor-decal fallback or draw a panel. */
    {
        int far=dungeon.level_offsets[level]+x*dungeon.level_heights[level]+y-4;
        dungeon.raw_data[far]=0x20;
        runtime->pc34_party_scents.entries[0].mapY=(uint16_t)(y-4);
        if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,
                palette,projection,plain,sizeof(plain),W*4,&quads)) FAIL();
        dungeon.raw_data[far]=0x94;
        if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,
                palette,projection,decorated,sizeof(decorated),W*4,&quads) ||
            memcmp(plain,decorated,sizeof(plain))) FAIL();
        dungeon.raw_data[far]=0x48;
        if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,
                palette,projection,decorated,sizeof(decorated),W*4,&quads) ||
            memcmp(plain,decorated,sizeof(plain))) FAIL();
        dungeon.raw_data[far]=0x20;
        runtime->pc34_party_scents.entries[0].mapY=(uint16_t)(y-1);
        if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,
                palette,projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
        puts("D4 door and pit equal the corridor extension, including scent");
    }
    texture=csb_v22_gl_viewport_draw_wide_contents_shared(
        &viewport,&profile,runtime,palette,projection,&shared_quads);
    if (!texture || shared_quads!=quads) FAIL();
    glBindTexture(GL_TEXTURE_2D,texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,shared);
    if (glGetError()!=GL_NO_ERROR || memcmp(decorated,shared,sizeof(shared))) FAIL();
    /* The panoramic target must retain extended highlights and reject short
     * reads. Returning to SDR must invalidate the HDR attachment. */
    if (!csb_v22_gl_viewport_set_hdr_output(&viewport,4.0f) ||
        !csb_v22_gl_viewport_draw_wide_contents_shared(&viewport,&profile,runtime,
            palette,projection,&shared_quads) ||
        csb_v22_gl_viewport_read_hdr(&viewport,hdr,W*H*4-1) ||
        !csb_v22_gl_viewport_read_hdr(&viewport,hdr,W*H*4)) FAIL();
    {
        float peak=0.0f;
        for (size_t i=0;i<W*H*4u;++i) {
            if (!isfinite(hdr[i]) || hdr[i]<0.0f || hdr[i]>4.01f) FAIL();
            if (i%4!=3 && hdr[i]>peak) peak=hdr[i];
        }
        if (!hdr_has_rgb(hdr,W*H*4)) FAIL();
        printf("F31%s panoramic linear HDR peak %.3f\n",argv[4],peak);
    }
    if (!csb_v22_gl_viewport_set_hdr_output(&viewport,0.0f) ||
        csb_v22_gl_viewport_read_hdr(&viewport,hdr,W*H*4)) FAIL();
    {
        CSB_V22_GLSession session={0};
        int session_ok=csb_v22_gl_session_open_scaled(&session,W,H,1.0f,&profile,palette) &&
            csb_v22_gl_session_set_hdr_output(&session,4.0f);
        int timer_enabled=session_ok && csb_v22_gl_session_enable_wide_gpu_timer(&session);
        session_ok=session_ok &&
            csb_v22_gl_session_draw_wide(&session,&profile,runtime,palette,projection,&shared_quads) &&
            csb_v22_gl_session_read_hdr(&session,hdr,W*H*4) &&
            SDL_GL_GetCurrentContext()==context;
        float peak=0.0f;
        for (size_t i=0;session_ok && i<W*H*4u;++i) {
            if (!isfinite(hdr[i]) || hdr[i]<0.0f || hdr[i]>4.01f) session_ok=0;
            if (i%4!=3 && hdr[i]>peak) peak=hdr[i];
        }
        int scene_has_rgb=session_ok && hdr_has_rgb(hdr,W*H*4);
        if (session_ok) {
            session_ok=!csb_v22_gl_session_read_hdr_half(&session,hdr_half,W*H*4-1) &&
                csb_v22_gl_session_read_hdr_half(&session,hdr_half,W*H*4);
            for (size_t i=0;session_ok && i<W*H*4u;++i)
                if (csb_v22_half_to_float(hdr_half[i])!=hdr[i]) session_ok=0;
        }
        if (session_ok) {
            CSB_V22_WideHud hud;
            CSB_V22_HudRect rects[CSB_V22_HUD_MAX_WORLD_RECTS];
            uint8_t indices[320*200];
            int n=0;
            for (size_t i=0;i<sizeof(indices);++i) indices[i]=(uint8_t)(i*13u+i/320u*7u);
            for (size_t i=0;i<W*H*4u;++i) hdr_spans[i]=0x7bffu;
            session_ok=csb_v22_wide_hud_layout(W,H,33,&hud) &&
                csb_v22_wide_hud_world_rects(&hud,rects,CSB_V22_HUD_MAX_WORLD_RECTS,&n) &&
                !csb_v22_gl_session_read_hdr_half_spans(&session,hdr_spans,W*H*4-1,rects,n) &&
                csb_v22_gl_session_read_hdr_half_spans(&session,hdr_spans,W*H*4,rects,n) &&
                csb_v22_wide_hud_composite_hdr_half(&hud,indices,palette,hdr_half,W*H*4) &&
                csb_v22_wide_hud_composite_hdr_half(&hud,indices,palette,hdr_spans,W*H*4) &&
                !memcmp(hdr_half,hdr_spans,sizeof(hdr_half)) &&
                SDL_GL_GetCurrentContext()==context;
            printf("HDR world spans %d match full readback=%d\n",n,session_ok);
        }
        /* Adaptive HDR resizes only the scene. The full-size linear output
         * remains readable after both a reduction and a restoration. */
        for (int level=0;session_ok && level<2;++level) {
            session_ok=csb_v22_gl_session_set_scene_scale(&session,level ? 1.0f : 0.70f) &&
                csb_v22_gl_session_draw_wide(&session,&profile,runtime,palette,projection,&shared_quads) &&
                csb_v22_gl_session_read_hdr(&session,hdr,W*H*4) &&
                SDL_GL_GetCurrentContext()==context;
            float resized_peak=0.0f;
            for (size_t i=0;session_ok && i<W*H*4u;++i) {
                if (!isfinite(hdr[i]) || hdr[i]<0.0f || hdr[i]>4.01f) session_ok=0;
                if (i%4!=3 && hdr[i]>resized_peak) resized_peak=hdr[i];
            }
            /* A subpixel highlight can disappear at reduced resolution.
             * Check the RGB image rather than requiring the same peak. */
            int has_rgb=0;
            for (size_t i=0;session_ok && i<W*H*4u;i+=4)
                if (hdr[i]>0.01f || hdr[i+1]>0.01f || hdr[i+2]>0.01f) {
                    has_rgb=1; break;
                }
            if (!has_rgb) session_ok=0;
            printf("HDR resize level %d ok=%d peak=%.3f\n",level,session_ok,resized_peak);
        }
        if (session_ok && timer_enabled) {
            double ms=0.0;
            /* The readbacks complete earlier draws. A later draw polls the
             * private query ring without waiting on the host context. */
            int sample=csb_v22_gl_session_take_wide_gpu_ms(&session,&ms);
            session_ok=(sample<0 || (sample==1 && isfinite(ms) && ms>0.0 && ms<1000.0)) &&
                !csb_v22_gl_session_take_wide_gpu_ms(&session,&ms) &&
                SDL_GL_GetCurrentContext()==context;
            printf("HDR panoramic GPU timer status=%d ok=%d ms=%.3f\n",sample,session_ok,ms);
        }
        csb_v22_gl_session_close(&session);
        if (!session_ok || !scene_has_rgb ||
            SDL_GL_GetCurrentContext()!=context) FAIL();
        printf("F31%s private panoramic HDR session peak %.3f\n",argv[4],peak);
    }
    /* Open fake walls fall through F0170's random floor selection.
     * Pits and teleporters only consult floor sensors, even with bit 3 set. */
    dungeon.map_floor_ornament_count[level]=1;
    dungeon.map_random_floor_ornament_count[level]=1;
    dungeon.map_floor_ornament_indices[level][0]=0;
    runtime->pc34_party_scents.lastScentIndex=0;
    dungeon.raw_data[target]=0xcc;
    int seed;
    for (seed=0;seed<120;++seed) {
        dungeon.ornament_random_seed=(uint16_t)seed;
        if (csb_v1_boot_floor_ornament_ordinal_pc34(&profile,1,0)==1) break;
    }
    if (seed==120) FAIL();
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
    dungeon.map_random_floor_ornament_count[level]=0;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,plain,sizeof(plain),W*4,&quads)) FAIL();
    changed=0;
    for (size_t i=0;i<sizeof(plain);i+=4)
        changed+=memcmp(plain+i,decorated+i,3)!=0;
    if (changed<20) FAIL();
    dungeon.map_random_floor_ornament_count[level]=1;
    for (int i=0;i<3;++i) {
        static const int no_random[] = {0x48,0x4c,0xa8};
        dungeon.raw_data[target]=(uint8_t)no_random[i];
        if (csb_v1_boot_floor_ornament_ordinal_pc34(&profile,1,0)!=0) FAIL();
    }
    dungeon.raw_data[target]=0xc0;
    /* A closed fake wall belongs to the wall pass, not the floor pass. */
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,plain,sizeof(plain),W*4,&quads)) FAIL();
    printf("F31%s open fake-wall random ornament: %zu changed pixels\n",argv[4],changed);
    dungeon.raw_data[target]=0xcc;
    other=malloc(sizeof(*other));
    if (!other) FAIL();
    memcpy(other,runtime,sizeof(*other));
    memset(shared,0x5a,sizeof(shared));
    if (csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,other,palette,
            projection,shared,sizeof(shared),W*4,&quads) ||
        csb_v22_gl_viewport_draw_wide_contents_shared(
            &viewport,&profile,other,palette,projection,&shared_quads)) FAIL();
    for (size_t i=0;i<sizeof(shared);++i) if (shared[i]!=0x5a) FAIL();
    printf("F31%s controlled footprint decal: %zu changed pixels, CPU/shared equal\n",
           argv[4],changed);
    if (!check_hdr_headroom()) FAIL();
    result=0;
done:
    csb_v22_gl_viewport_close(&viewport);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    if (profile.runtime.dungeon_handle) {
        profile.runtime.dungeon_handle=NULL;
        csb_v1_runtime_cleanup(&profile.runtime);
    }
    free(other); csb_v1_dungeon_free(&dungeon); free(graphics); free(exe);
    return result;
}

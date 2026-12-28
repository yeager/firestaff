/* Controlled F31 scent window with original C696/GRAPHICS.DAT. */
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include "csb_v22_gl_viewport.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_source_projection.h"
#include "csb_v1_fmtowns_graphics_dat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W=704, H=216 };
static uint8_t plain[W*H*4], decorated[sizeof(plain)], shared[sizeof(plain)];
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

/* Install an isolated C00 door record into the controlled map. The SFT
 * column offsets and preceding list flags determine the table slot. */
static int install_door(CSB_V1_DungeonData *d,int level,int x,int y,int square)
{
    int column=x, offset, index, record;
    for (int l=0;l<level;++l) column+=d->level_widths[l];
    offset=44+d->level_count*16+column*2;
    if (offset<0 || offset+2>d->raw_size || d->thing_type_counts[0]<1) return 0;
    index=d->raw_data[offset]|(d->raw_data[offset+1]<<8);
    for (int yy=0;yy<y;++yy)
        if (d->raw_data[d->level_offsets[level]+x*d->level_heights[level]+yy]&0x10)
            ++index;
    offset=d->square_first_thing_base+index*2;
    record=d->thing_data_bases[0];
    if (index<0 || index>=d->square_first_thing_count || offset<0 ||
        offset+2>d->raw_size || record<0 || record+4>d->raw_size) return 0;
    d->raw_data[offset]=0; d->raw_data[offset+1]=0;
    d->raw_data[record]=0xfe; d->raw_data[record+1]=0xff;
    d->raw_data[record+2]=0; d->raw_data[record+3]=0;
    d->raw_data[d->level_offsets[level]+x*d->level_heights[level]+y]=(uint8_t)(square|0x10);
    return csb_v1_dungeon_get_first_thing(d,level,x,y)==0;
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
    runtime->pc34_party_scents.lastScentIndex=0;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,plain,sizeof(plain),W*4,&quads)) FAIL();
    runtime->pc34_party_scents.lastScentIndex=1;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
    for (size_t i=0;i<sizeof(plain);i+=4)
        changed+=memcmp(plain+i,decorated+i,3)!=0;
    if (changed<20) FAIL();
    texture=csb_v22_gl_viewport_draw_wide_contents_shared(
        &viewport,&profile,runtime,palette,projection,&shared_quads);
    if (!texture || shared_quads!=quads) FAIL();
    glBindTexture(GL_TEXTURE_2D,texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,shared);
    if (glGetError()!=GL_NO_ERROR || memcmp(decorated,shared,sizeof(shared))) FAIL();
    /* F0172 permits footprints on door squares for every door state.
     * F0124 draws a front door floor before the door; the 3D depth test
     * must hide the footprint behind the panel. Side-facing center doors
     * have no F0124 floor pass. Exercise vertical and split doors. */
    {
        static uint8_t masks[6][W*H];
        int tx,ty,record=dungeon.thing_data_bases[0];
        if (csb_v1_dungeon_f0150_get_relative_location_pc34(
                0,1,0,x,y,&tx,&ty) || !install_door(&dungeon,level,tx,ty,0x88)) FAIL();
        for (int vertical=0;vertical<2;++vertical) for (int state=0;state<=5;++state) {
            dungeon.raw_data[record+2]=(uint8_t)(vertical ? 0x20 : 0);
            dungeon.raw_data[target]=(uint8_t)(0x98|state);
            runtime->pc34_party_scents.lastScentIndex=0;
            if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                    projection,plain,sizeof(plain),W*4,&quads)) FAIL();
            runtime->pc34_party_scents.lastScentIndex=1;
            if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                    projection,decorated,sizeof(decorated),W*4,&quads) ||
                !memcmp(plain,decorated,sizeof(plain))) FAIL();
            for (int p=0;p<W*H;++p)
                masks[state][p]=memcmp(plain+4*p,decorated+4*p,3)!=0;
            if (state==5) {
                int open_count=0, closed_count=0, hidden=0;
                for (int p=0;p<W*H;++p) {
                    open_count+=masks[0][p]; closed_count+=masks[4][p];
                    hidden+=masks[0][p] && !masks[4][p];
                }
                /* The closed panel hides part of the open-door footprint. */
                if (!open_count || !closed_count || !hidden) FAIL();
                printf("F31%s door %s: open %d, unobstructed %d, panel-hidden %d\n",
                    argv[4],vertical ? "vertical" : "split",open_count,closed_count,hidden);
            }
            texture=csb_v22_gl_viewport_draw_wide_contents_shared(
                &viewport,&profile,runtime,palette,projection,&shared_quads);
            if (!texture || shared_quads!=quads) FAIL();
            glBindTexture(GL_TEXTURE_2D,texture);
            glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,shared);
            if (glGetError()!=GL_NO_ERROR || memcmp(decorated,shared,sizeof(shared))) FAIL();
            dungeon.raw_data[target]=(uint8_t)(0x90|state);
            if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                    projection,shared,sizeof(shared),W*4,&quads)) FAIL();
            runtime->pc34_party_scents.lastScentIndex=0;
            if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                    projection,plain,sizeof(plain),W*4,&quads) ||
                memcmp(plain,shared,sizeof(plain))) FAIL();
        }
        dungeon.raw_data[target]=0x20;
        runtime->pc34_party_scents.lastScentIndex=1;
    }
    /* The F0108 ordinary ornament and its C15 recursion may coexist.
     * Exercise both entries in the same scene without changing the source
     * graphics or the dungeon file. */
    dungeon.raw_data[target]=0x28;
    dungeon.map_floor_ornament_count[level]=1;
    dungeon.map_random_floor_ornament_count[level]=1;
    dungeon.map_floor_ornament_indices[level][0]=0;
    int seed;
    for (seed=0;seed<120;++seed) {
        dungeon.ornament_random_seed=(uint16_t)seed;
        if (csb_v1_boot_floor_ornament_ordinal_pc34(&profile,1,0)==1) break;
    }
    if (seed==120) FAIL();
    runtime->pc34_party_scents.lastScentIndex=0;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,plain,sizeof(plain),W*4,&quads)) FAIL();
    runtime->pc34_party_scents.lastScentIndex=1;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,shared,sizeof(shared),W*4,&quads) ||
        !memcmp(plain,shared,sizeof(plain)) ||
        !memcmp(decorated,shared,sizeof(decorated))) FAIL();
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

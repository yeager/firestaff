/* Controlled F31 square selection with original C696/GRAPHICS.DAT. */
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include "csb_v22_gl_viewport.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_source_projection.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_inscription_presentation.h"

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

#define FAIL() do { fprintf(stderr,"Wall viewport failed at line %d: %s\n", \
    __LINE__,SDL_GetError()); goto done; } while (0)

/* A light behind a wall may still round one channel the other way. */
static int same_picture(const uint8_t *a,const uint8_t *b)
{
    for (size_t i=0;i<sizeof(plain);++i) if (abs((int)a[i]-(int)b[i])>1) return 0;
    return 1;
}

static unsigned read16(const uint8_t *p) { return p[0]|((unsigned)p[1]<<8); }
static void write16(uint8_t *p,unsigned v) { p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); }

/* Insert a single C15 into the controlled map's F0161 square list.
 * The record is a source-format explosion with Type 50. */
static int install_effect(CSB_V1_DungeonData *d,int level,int x,int y)
{
    int column=x;
    for (int l=0;l<level;++l) column+=d->level_widths[l];
    int offset=44+d->level_count*16+column*2;
    if (offset<0 || offset+2>d->raw_size || d->thing_type_counts[15]<1) return 0;
    int index=(int)read16(d->raw_data+offset);
    for (int yy=0;yy<y;++yy)
        if (d->raw_data[d->level_offsets[level]+x*d->level_heights[level]+yy]&0x10)
            ++index;
    offset=d->square_first_thing_base+index*2;
    int record=d->thing_data_bases[15];
    if (index<0 || index>=d->square_first_thing_count || offset<0 ||
        offset+2>d->raw_size || record<0 || record+4>d->raw_size) return 0;
    write16(d->raw_data+offset,15u<<10);
    write16(d->raw_data+record,0xfffeu);
    write16(d->raw_data+record+2,0xff80u);
    d->raw_data[d->level_offsets[level]+x*d->level_heights[level]+y]=0x30u;
    return csb_v1_dungeon_get_first_thing(d,level,x,y)==(15u<<10);
}

/* By the effect itself. Its light also reaches the far walls, and changes them
 * a little at any strength. */
static int changed(const unsigned char *plain,const unsigned char *decorated)
{
    for (int c=0;c<3;++c) if (abs(plain[c]-decorated[c])>40) return 1;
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
    size_t graphics_size=0,exe_size=0;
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
        if (dungeon.level_widths[l]>=16 && dungeon.level_heights[l]>=12 && dungeon.map_wall_ornament_count[l]>=1) {
            level=l; break;
        }
    if (level<0) FAIL();
    x=dungeon.level_widths[level]/2; y=dungeon.level_heights[level]/2;
    for (int xx=0;xx<dungeon.level_widths[level];++xx)
        for (int yy=0;yy<dungeon.level_heights[level];++yy) {
            int offset=dungeon.level_offsets[level]+xx*dungeon.level_heights[level]+yy;
            int wall=xx==0 || yy==0 || xx==dungeon.level_widths[level]-1 ||
                yy==dungeon.level_heights[level]-1 || yy==y-2;
            dungeon.raw_data[offset]=wall ? 0 : 0x20;
        }
    dungeon.map_random_wall_ornament_count[level]=1;
    dungeon.map_random_floor_ornament_count[level]=0;
    int ornament_offset=dungeon.level_offsets[level]+
        dungeon.level_widths[level]*dungeon.level_heights[level]+
        dungeon.map_creature_type_count[level];
    if (ornament_offset<0 || ornament_offset>=dungeon.raw_size) FAIL();
    dungeon.raw_data[ornament_offset]=4;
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
    target=dungeon.level_offsets[level]+x*dungeon.level_heights[level]+y-2;
    if (!SDL_Init(SDL_INIT_VIDEO)) { result=77; FAIL(); }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    window=SDL_CreateWindow("CSB wide explosion",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if (!window || !(context=SDL_GL_CreateContext(window))) { result=77; FAIL(); }
    if (!csb_v22_source_projection(W,H,projection) ||
        !csb_v22_gl_viewport_open(&viewport,W,H,&profile,palette)) FAIL();
    dungeon.raw_data[target]=0x20u;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,plain,sizeof(plain),W*4,&quads) ||
        !install_effect(&dungeon,level,x,y-2)) FAIL();
    int record=dungeon.thing_data_bases[15];
    const int types[]={0,1,6,40};
    for (size_t t=0;t<sizeof(types)/sizeof(types[0]);++t) {
        write16(dungeon.raw_data+record+2,(unsigned)types[t]|0x8000u);
        if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
        size_t pixels=0;
        for (size_t i=0;i<sizeof(plain);i+=4)
            pixels+=memcmp(plain+i,decorated+i,3)!=0;
        if (pixels<5) FAIL();
        texture=csb_v22_gl_viewport_draw_wide_contents_shared(
            &viewport,&profile,runtime,palette,projection,&shared_quads);
        if (!texture || shared_quads!=quads) FAIL();
        glBindTexture(GL_TEXTURE_2D,texture);
        glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,shared);
        if (glGetError()!=GL_NO_ERROR || memcmp(decorated,shared,sizeof(shared))) FAIL();
        printf("F31%s C15 type %d: %zu changed pixels, CPU/shared equal\n",
            argv[4],types[t],pixels);
    }
    /* F0115/F0114 scale C15 by attack before the world projection. */
    write16(dungeon.raw_data+record+2,0x3080u);
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
    size_t small=0,large=0;
    for (size_t i=0;i<sizeof(plain);i+=4)
        small+=changed(plain+i,decorated+i);
    write16(dungeon.raw_data+record+2,0xff80u);
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
    for (size_t i=0;i<sizeof(plain);i+=4)
        large+=changed(plain+i,decorated+i);
    if (small<5 || large<=small) FAIL();
    printf("F31%s C15 attack scaling: %zu to %zu pixels\n",argv[4],small,large);
    write16(dungeon.raw_data+record+2,0x80b2u); /* flux is a separate pass */
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
    write16(dungeon.raw_data+record+2,0x80e5u); /* A rebirth shows only in an alcove. */
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
    /* An additional panoramic D3 lane uses the same source C15 aspect.
     * Open its approach through the controlled wall row. */
    dungeon.raw_data[target]=0x20u;
    int side_x=x+3, side_y=y-3;
    dungeon.raw_data[dungeon.level_offsets[level]+(x+2)*dungeon.level_heights[level]+y-2]=0x20u;
    dungeon.raw_data[dungeon.level_offsets[level]+side_x*dungeon.level_heights[level]+y-2]=0x20u;
    dungeon.raw_data[dungeon.level_offsets[level]+side_x*dungeon.level_heights[level]+side_y]=0x20u;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,plain,sizeof(plain),W*4,&quads) ||
        !install_effect(&dungeon,level,side_x,side_y)) FAIL();
    write16(dungeon.raw_data+record+2,0xff80u); /* fire, attack 255, centered */
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
    size_t extra=0;
    for (size_t i=0;i<sizeof(plain);i+=4) extra+=memcmp(plain+i,decorated+i,3)!=0;
    if (extra<2) FAIL();
    printf("F31%s off-center D3 C15: %zu changed pixels\n",argv[4],extra);
    /* Depth testing hides the source effect behind an intervening wall. */
    dungeon.raw_data[dungeon.level_offsets[level]+side_x*dungeon.level_heights[level]+side_y]=0x20u;
    int obstruction=dungeon.level_offsets[level]+x*dungeon.level_heights[level]+y-1;
    dungeon.raw_data[obstruction]=0;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,plain,sizeof(plain),W*4,&quads) ||
        !install_effect(&dungeon,level,x,y-2)) FAIL();
    write16(dungeon.raw_data+record+2,0xff80u);
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads) ||
        !same_picture(plain,decorated)) FAIL();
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

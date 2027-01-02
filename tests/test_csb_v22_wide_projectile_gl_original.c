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

/* Insert a controlled F31 C14 with a fixed pseudo-Thing slot. */
static int install_projectile(CSB_V1_DungeonData *d,int level,int x,int y)
{
    int column=x;
    for (int l=0;l<level;++l) column+=d->level_widths[l];
    int offset=44+d->level_count*16+column*2;
    if (offset<0 || offset+2>d->raw_size) return 0;
    int index=(int)read16(d->raw_data+offset);
    for (int yy=0;yy<y;++yy)
        if (d->raw_data[d->level_offsets[level]+x*d->level_heights[level]+yy]&0x10)
            ++index;
    offset=d->square_first_thing_base+index*2;
    int record=d->thing_data_bases[14];
    if (index<0 || index>=d->square_first_thing_count || offset<0 ||
        offset+2>d->raw_size || record<0 || record+8>d->raw_size) return 0;
    write16(d->raw_data+offset,14u<<10);
    write16(d->raw_data+record,0xfffeu);
    write16(d->raw_data+record+2,0xff80u);
    write16(d->raw_data+record+4,0x8060u);
    write16(d->raw_data+record+6,0xffffu);
    d->raw_data[d->level_offsets[level]+x*d->level_heights[level]+y]=0x30u;
    return csb_v1_dungeon_get_first_thing(d,level,x,y)==(14u<<10);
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
    /* The startup dungeon has no stored C14. Append a source-format
     * record without changing the original map or graphics files on disk. */
    int record=dungeon.raw_size;
    uint8_t *extended=realloc(dungeon.raw_data,(size_t)record+12u);
    if (!extended) FAIL();
    dungeon.raw_data=extended; dungeon.raw_size=record+12;
    dungeon.thing_data_bases[14]=record; dungeon.thing_type_counts[14]=1;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,plain,sizeof(plain),W*4,&quads) ||
        !install_projectile(&dungeon,level,x,y-2)) FAIL();
    const unsigned slots[]={0xff80u,0xff83u,0xff84u,0xff81u,0xff86u,0xff87u};
    for (size_t t=0;t<sizeof(slots)/sizeof(slots[0]);++t) {
        write16(dungeon.raw_data+record+2,slots[t]);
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
        printf("F31%s C14 slot %04x: %zu changed pixels, CPU/shared equal\n",
            argv[4],slots[t],pixels);
    }
    /* F0115 reads a carried weapon from C14's Slot and the direction
     * from the matching queued C49 event. Supply both in memory. */
    dungeon.thing_data_bases[5]=record+8;
    dungeon.thing_type_counts[5]=1;
    write16(dungeon.raw_data+record+8,0xfffeu);
    write16(dungeon.raw_data+record+2,5u<<10);
    write16(dungeon.raw_data+record+6,3u);
    runtime->timeline_queue.eventCount=1;
    runtime->timeline_queue.firstUnusedIndex=4;
    runtime->timeline_queue.timeline[0]=3;
    struct DM1_Event_V1 *event=&runtime->timeline_queue.events[3];
    event->map_time=(uint32_t)level<<24;
    event->type=DM1_EVENT_MOVE_PROJECTILE;
    event->b_mapX=0; event->b_mapY=(uint8_t)(14u<<2);
    event->c_cell=(uint8_t)((x&31)|(((y-2)&7)<<5));
    /* The Inquisitor shares the sword aspect, the axe and Hardcleave
     * share the axe aspect and the throwing star uses G480 and G481.
     * DUNGEON.C G0238:286-287, F0142:1219-1226 and DUNVIEW.C
     * G0210:1517-1518 select G471-473 for wood, G468-470 for stone.
     * Exercise both transverse directions and both edge-on poses. */
    static const int blades[]={17,18,19,23,24,32};
    for (size_t blade=0;blade<sizeof(blades)/sizeof(blades[0]);++blade) {
        int subtype=blades[blade];
        write16(dungeon.raw_data+record+10,(unsigned)subtype);
        for (int dir=0;dir<4;++dir) {
            event->c_effect=(uint8_t)((((y-2)>>3)&3)|(dir<<2));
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
            printf("F31%s blade subtype %d direction %d: %zu pixels, CPU/shared equal\n",
                argv[4],subtype,dir,pixels);
        }
    }
    /* F0142/G0238 gives these weapons no projectile aspect.
     * F0115 draws their G0209 object aspects instead, without a
     * direction lookup. The event index is deliberately invalid. */
    write16(dungeon.raw_data+record+6,0xffffu);
    const int weapons[]={3,30,33,20,21,16,40,42,41,43,35,36,0,1,45,25,26,44,4,29,34,37,38,39,22};
    /* These C10 objects use the same fixed flight rules. */
    const int junk[]={50,49,48,46,45,44,39,40,41,42,43,4,5,52,47,51,2,3,37,38,9,16,17,24,6,7,8,1};
    dungeon.thing_data_bases[10]=record+8;
    dungeon.thing_type_counts[10]=1;
    const size_t weapon_count=sizeof(weapons)/sizeof(weapons[0]);
    for (size_t item=0;item<weapon_count+sizeof(junk)/sizeof(junk[0]);++item) {
        int subtype=item<weapon_count ? weapons[item] : junk[item-weapon_count];
        write16(dungeon.raw_data+record+2,(item<weapon_count ? 5u : 10u)<<10);
        write16(dungeon.raw_data+record+10,(unsigned)subtype);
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
        printf("F31%s carried object aspect type %d: %zu pixels, CPU/shared equal\n",
            argv[4],subtype,pixels);
    }
    write16(dungeon.raw_data+record+2,0xff82u); /* lightning, unlike a blade, needs no direction */
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
    /* F0115 energy scaling affects the fixed pseudo-Thing aspect. */
    write16(dungeon.raw_data+record+2,0xff80u);
    write16(dungeon.raw_data+record+4,0x805fu);
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
    size_t small=0,large=0;
    for (size_t i=0;i<sizeof(plain);i+=4)
        small+=changed(plain+i,decorated+i);
    write16(dungeon.raw_data+record+4,0x80ffu);
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
    for (size_t i=0;i<sizeof(plain);i+=4)
        large+=changed(plain+i,decorated+i);
    if (small<5 || large<=small) FAIL();
    /* F31 G2028 has no D4 object/projectile zone. The F0128
     * object-only pass still admits groups through G2034. Test both a
     * source D4C and a panoramic D4 lane with a controlled C14. */
    dungeon.raw_data[target]=0x20u;
    for (int lane=0;lane<=4;lane+=4) {
        int fx=x+lane, fy=y-4;
        dungeon.raw_data[dungeon.level_offsets[level]+fx*dungeon.level_heights[level]+fy]=0x20u;
        if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                projection,plain,sizeof(plain),W*4,&quads) ||
            !install_projectile(&dungeon,level,fx,fy) ||
            !csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                projection,decorated,sizeof(decorated),W*4,&quads) ||
            memcmp(plain,decorated,sizeof(plain))) FAIL();
        dungeon.raw_data[dungeon.level_offsets[level]+fx*dungeon.level_heights[level]+fy]=0x20u;
    }
    puts("D4 source and wide-lane C14 omitted without changing the frame");
    /* An extra panoramic lane is projected through the same depth buffer. */
    dungeon.raw_data[target]=0x20u;
    int side_x=x+3, side_y=y-3;
    dungeon.raw_data[dungeon.level_offsets[level]+(x+2)*dungeon.level_heights[level]+y-2]=0x20u;
    dungeon.raw_data[dungeon.level_offsets[level]+side_x*dungeon.level_heights[level]+y-2]=0x20u;
    dungeon.raw_data[dungeon.level_offsets[level]+side_x*dungeon.level_heights[level]+side_y]=0x20u;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,plain,sizeof(plain),W*4,&quads) ||
        !install_projectile(&dungeon,level,side_x,side_y) ||
        !csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
    size_t extra=0;
    for (size_t i=0;i<sizeof(plain);i+=4) extra+=memcmp(plain+i,decorated+i,3)!=0;
    if (extra<2) FAIL();
    printf("F31%s off-center D3 C14: %zu changed pixels; energy %zu to %zu\n",
        argv[4],extra,small,large);
    write16(dungeon.raw_data+record+2,5u<<10);
    write16(dungeon.raw_data+record+6,3u);
    write16(dungeon.raw_data+record+10,18u);
    event->c_cell=(uint8_t)((side_x&31)|((side_y&7)<<5));
    event->c_effect=(uint8_t)(((side_y>>3)&3)|(1u<<2));
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,decorated,sizeof(decorated),W*4,&quads)) FAIL();
    extra=0;
    for (size_t i=0;i<sizeof(plain);i+=4) extra+=memcmp(plain+i,decorated+i,3)!=0;
    if (extra<2) FAIL();
    printf("F31%s off-center D3 axe: %zu changed pixels\n",argv[4],extra);
    dungeon.raw_data[dungeon.level_offsets[level]+side_x*dungeon.level_heights[level]+side_y]=0x20u;
    int obstruction=dungeon.level_offsets[level]+x*dungeon.level_heights[level]+y-1;
    dungeon.raw_data[obstruction]=0;
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,plain,sizeof(plain),W*4,&quads) ||
        !install_projectile(&dungeon,level,x,y-2) ||
        !csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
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

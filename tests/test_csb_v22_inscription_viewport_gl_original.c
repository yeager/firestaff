/* Controlled F31 text on an original loaded dungeon, with native font assets. */
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include "csb_v22_gl_viewport.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v22_source_projection.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W=704,H=216 };
static uint8_t plain[W*H*4],text[sizeof(plain)],shared[sizeof(plain)],layout[65536];
static void put16(uint8_t *p,unsigned v) { p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); }
static uint8_t *readall(const char *path,size_t *size) {
    FILE *f=fopen(path,"rb"); long n; uint8_t *p;
    if (!f) return NULL;
    if (fseek(f,0,SEEK_END) || (n=ftell(f))<=0 || n>1048576 ||
        fseek(f,0,SEEK_SET) || !(p=malloc((size_t)n))) { fclose(f); return NULL; }
    if (fread(p,1,(size_t)n,f)!=(size_t)n) { free(p); fclose(f); return NULL; }
    fclose(f); *size=(size_t)n; return p;
}
#define FAIL() do { fprintf(stderr,"Inscription viewport failed at %d: %s\n", \
    __LINE__,SDL_GetError()); goto done; } while(0)
int main(int argc,char **argv) {
    static CSB_V1_BootProfile profile;
    CSB_V1_DungeonData dungeon={0};
    CSB_V22_GLViewport viewport={0};
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    CSB_V1_RuntimeProfile *runtime,*other=NULL;
    SDL_Window *window=NULL; SDL_GLContext context=NULL;
    uint8_t *graphics=NULL,*exe=NULL,palette[256][3];
    size_t gs=0,es=0,changed=0;
    float projection[16]; int level=0,x,y,quads,shared_quads,result=1;
    unsigned texture;
    if (argc!=5) return 1;
    graphics=readall(argv[2],&gs); exe=readall(argv[3],&es);
    if (!graphics || !exe) { result=77; FAIL(); }
    if (csb_v1_dungeon_load_from_file(&dungeon,argv[1]) ||
        csb_v1_dungeon_initialize_new_game_sft_pc34(&dungeon) ||
        csb_v1_dungeon_initialize_new_game_things_pc34(&dungeon) ||
        !csb_v22_fmtowns_base_palette_rgb6(exe,es,0,palette) ||
        !csb_v1_fmtowns_graphics_copy_raw_item(graphics,gs,696,layout,sizeof(layout),
                                              &receipt) || !receipt.valid) FAIL();
    if (dungeon.level_widths[level]<12 || dungeon.level_heights[level]<12 ||
        dungeon.thing_type_counts[2]<1 || dungeon.square_first_thing_count<1 ||
        dungeon.text_word_count<2) FAIL();
    x=dungeon.level_widths[level]/2; y=dungeon.level_heights[level]/2;
    /* Only the private loaded copy is changed. Preserve a single F0172 C02
     * on the front wall, with real F31 font and C696 layout data. */
    for (int xx=0;xx<dungeon.level_widths[level];++xx)
        for (int yy=0;yy<dungeon.level_heights[level];++yy) {
            int pos=dungeon.level_offsets[level]+xx*dungeon.level_heights[level]+yy;
            int edge=xx==0 || yy==0 || xx==dungeon.level_widths[level]-1 ||
                yy==dungeon.level_heights[level]-1;
            dungeon.raw_data[pos]=edge ? 0 : 0x20;
        }
    dungeon.map_random_wall_ornament_count[level]=0;
    dungeon.map_random_floor_ornament_count[level]=0;
    dungeon.map_wall_ornament_count[level]=0;
    dungeon.map_floor_ornament_count[level]=0;
    dungeon.raw_data[dungeon.level_offsets[level]+x*dungeon.level_heights[level]+y-1]=0x10;
    put16(dungeon.raw_data+44+dungeon.level_count*16+x*2,0);
    put16(dungeon.raw_data+dungeon.square_first_thing_base,(2u<<14)|(2u<<10));
    put16(dungeon.raw_data+dungeon.thing_data_bases[2],0xfffe);
    put16(dungeon.raw_data+dungeon.thing_data_bases[2]+2,1);
    if (!strcmp(argv[4],"J")) {
        put16(dungeon.raw_data+dungeon.text_data_base,(29u<<10)|(0u<<5)|28u);
        put16(dungeon.raw_data+dungeon.text_data_base+2,(29u<<10)|(1u<<5)|31u);
    } else {
        put16(dungeon.raw_data+dungeon.text_data_base,(0u<<10)|(28u<<5)|1u);
        put16(dungeon.raw_data+dungeon.text_data_base+2,(31u<<10)|(31u<<5)|31u);
    }
    profile.variant_id=!strcmp(argv[4],"J") ?
        CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
    profile.fmtowns_graphics_bytes=graphics; profile.fmtowns_graphics_size=gs;
    profile.fmtowns_executable_bytes=exe; profile.fmtowns_executable_size=es;
    profile.fmtowns_layout696_bytes=layout;
    /* The copy receipt was overwritten above only by the palette helper. */
    profile.fmtowns_layout696_size=receipt.stream_byte_count;
    runtime=&profile.runtime; csb_v1_runtime_init(runtime,NULL);
    runtime->variant_id=profile.variant_id; runtime->dungeon_handle=&dungeon;
    runtime->current_level=level; runtime->party_x=x; runtime->party_y=y;
    runtime->party_dir=0; runtime->dungeon_view_palette_index=0;
    if (!SDL_Init(SDL_INIT_VIDEO)) { result=77; FAIL(); }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    window=SDL_CreateWindow("CSB inscription viewport",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if (!window || !(context=SDL_GL_CreateContext(window))) { result=77; FAIL(); }
    if (!csb_v22_source_projection(W,H,projection) ||
        !csb_v22_gl_viewport_open(&viewport,W,H,&profile,palette)) FAIL();
    put16(dungeon.raw_data+dungeon.thing_data_bases[2]+2,0);
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,plain,sizeof(plain),W*4,&quads)) FAIL();
    put16(dungeon.raw_data+dungeon.thing_data_bases[2]+2,1);
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,text,sizeof(text),W*4,&quads)) FAIL();
    for (size_t i=0;i<sizeof(plain);i+=4) changed+=memcmp(plain+i,text+i,3)!=0;
    if (changed<2) FAIL();
    texture=csb_v22_gl_viewport_draw_wide_contents_shared(
        &viewport,&profile,runtime,palette,projection,&shared_quads);
    if (!texture || shared_quads!=quads) FAIL();
    glBindTexture(GL_TEXTURE_2D,texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,shared);
    if (glGetError()!=GL_NO_ERROR || memcmp(text,shared,sizeof(text))) FAIL();
    other=malloc(sizeof(*other)); if (!other) FAIL();
    memcpy(other,runtime,sizeof(*other));
    if (csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,other,palette,
            projection,shared,sizeof(shared),W*4,&shared_quads)) FAIL();
    if (!strcmp(argv[4],"J")) {
        /* Shift-JIS 82A0 and 82A2, packed as F0168 reads them: one letter A to
         * P for each half byte. The view must show the letters, not only the
         * plate behind them, and must not be given up. */
        static uint8_t letter[2][W*H*4];
        for (unsigned i=0;i<2;++i) {
            put16(dungeon.raw_data+dungeon.text_data_base,(8u<<10)|(2u<<5)|10u);
            put16(dungeon.raw_data+dungeon.text_data_base+2,((i*2u)<<10)|(31u<<5)|31u);
            if (!csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
                    projection,letter[i],sizeof(letter[i]),W*4,&quads)) FAIL();
        }
        changed=0;
        for (size_t i=0;i<sizeof(plain);i+=4) changed+=memcmp(letter[0]+i,letter[1]+i,3)!=0;
        if (changed<2) FAIL();
    }
    printf("F31%s controlled inscription: %zu changed pixels, CPU/shared equal\n",
           argv[4],changed); result=0;
done:
    csb_v22_gl_viewport_close(&viewport);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    if (profile.runtime.dungeon_handle) {
        profile.runtime.dungeon_handle=NULL; csb_v1_runtime_cleanup(&profile.runtime);
    }
    free(other); csb_v1_dungeon_free(&dungeon); free(graphics); free(exe);
    return result;
}

/* Controlled original F31 scene and art, comparing the viewport's CPU
 * readback with its borrowed texture. No source files are modified. */
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include "csb_v22_gl_viewport.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_source_projection.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W=704, H=216 };
static uint8_t cpu[W*H*4], gpu[sizeof(cpu)];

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
    uint8_t *graphics=NULL,*exe=NULL,palette[256][3],dim_palette[256][3];
    size_t graphics_size=0,exe_size=0;
    float projection[16];
    unsigned texture, original_texture;
    int result=1, level=-1, x, y, quads=-1, shared_quads=-2, varied=0;
    FILE *f;
    if (argc!=5) return 1;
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
    window=SDL_CreateWindow("CSB wide viewport shared",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if (!window || !(context=SDL_GL_CreateContext(window))) { result=77; FAIL(); }
    if (!csb_v22_source_projection(W,H,projection) ||
        !csb_v22_gl_viewport_open(&viewport,W,H,&profile,palette) ||
        !csb_v22_gl_viewport_draw_wide_contents(&viewport,&profile,runtime,palette,
            projection,cpu,sizeof(cpu),W*4,&quads) || quads<=0) FAIL();
    texture=csb_v22_gl_viewport_draw_wide_contents_shared(
        &viewport,&profile,runtime,palette,projection,&shared_quads);
    if (!texture || shared_quads!=quads || !glIsTexture(texture)) FAIL();
    original_texture=texture;
    glBindTexture(GL_TEXTURE_2D,texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,gpu);
    if (glGetError()!=GL_NO_ERROR || memcmp(cpu,gpu,sizeof(cpu))) FAIL();
    for (size_t i=4;i<sizeof(cpu);i+=4) if (memcmp(cpu,cpu+i,3)) { varied=1; break; }
    if (!varied) FAIL();
    /* A source light-row change must retain shared output and restore
     * the original frame when the first palette is selected again. */
    if (!csb_v22_fmtowns_base_palette_rgb6(exe,exe_size,1,dim_palette)) FAIL();
    texture=csb_v22_gl_viewport_draw_wide_contents_shared(
        &viewport,&profile,runtime,dim_palette,projection,&shared_quads);
    if (texture!=original_texture || shared_quads!=quads) FAIL();
    glBindTexture(GL_TEXTURE_2D,texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,gpu);
    if (glGetError()!=GL_NO_ERROR || !memcmp(cpu,gpu,sizeof(cpu))) FAIL();
    dim_palette[0][0]=64; /* Invalid RGB6 must leave the session usable. */
    shared_quads=-2;
    if (csb_v22_gl_viewport_draw_wide_contents_shared(&viewport,&profile,runtime,
            dim_palette,projection,&shared_quads) || shared_quads!=-2 ||
        csb_v22_gl_viewport_draw_wide_contents_shared(&viewport,&profile,runtime,
            palette,projection,NULL)) FAIL();
    texture=csb_v22_gl_viewport_draw_wide_contents_shared(
        &viewport,&profile,runtime,palette,projection,&shared_quads);
    if (texture!=original_texture || shared_quads!=quads) FAIL();
    glBindTexture(GL_TEXTURE_2D,texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,gpu);
    if (glGetError()!=GL_NO_ERROR || memcmp(cpu,gpu,sizeof(cpu))) FAIL();
    /* The English campaign lives in MINI.DAT, separate from the prison's
     * DUNGEON.DAT. The Japanese local MINI.DAT is not a campaign save. */
    if (strcmp(argv[4],"E")==0) {
        char path[2048];
        const char *slash=strrchr(argv[1],'/');
        size_t mini_size=0;
        uint8_t *mini;
        unsigned sum=0;
        if (!slash || (size_t)(slash-argv[1])+sizeof("/MINI.DAT")>sizeof(path)) FAIL();
        snprintf(path,sizeof(path),"%.*s/MINI.DAT",(int)(slash-argv[1]),argv[1]);
        mini=read_file(path,&mini_size);
        if (!mini) { result=77; FAIL(); }
        if (mini_size<=10094 || mini[10096]!=11) { free(mini); FAIL(); }
        for (size_t i=10092;i<mini_size-2;++i) sum=(sum+mini[i])&65535u;
        if (sum!=(unsigned)(mini[mini_size-2]|mini[mini_size-1]<<8)) {
            free(mini); FAIL();
        }
        runtime->dungeon_handle=NULL;
        csb_v1_runtime_cleanup(runtime);
        csb_v1_dungeon_free(&dungeon);
        if (csb_v1_dungeon_load_source_bytes(&dungeon,mini+10092,mini_size-10094)) {
            free(mini); FAIL();
        }
        free(mini);
        if (dungeon.level_count<=6 ||
            dungeon.level_widths[6]<=11 || dungeon.level_heights[6]<=17) FAIL();
        csb_v1_runtime_init(runtime,NULL);
        runtime->variant_id=strcmp(argv[4],"J")==0 ?
            CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
        runtime->dungeon_handle=&dungeon;
        runtime->current_level=6;
        runtime->party_x=runtime->party_state.PartyMapX=11;
        runtime->party_y=runtime->party_state.PartyMapY=17;
        runtime->party_dir=runtime->party_state.PartyDirection=1;
        runtime->dungeon_view_palette_index=0;
        int groups=csb_v1_runtime_f0195_group_add_all_active_groups(runtime);
        if (groups<=0 ||
            !csb_v22_gl_viewport_draw(&viewport,&profile,runtime,palette,
                projection,cpu,sizeof(cpu),W*4,&quads) || quads<=0) {
            fprintf(stderr,"Campaign groups=%d quads=%d\n",groups,quads);
            FAIL();
        }
    }
    printf("F31%s controlled wide viewport: CPU and shared texture match, quads=%d\n",
           argv[4],quads);
    result=0;
done:
    csb_v22_gl_viewport_close(&viewport);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    if (runtime) { runtime->dungeon_handle=NULL; csb_v1_runtime_cleanup(runtime); }
    free(runtime); csb_v1_dungeon_free(&dungeon); free(graphics); free(exe);
    return result;
}

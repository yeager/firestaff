/* Capture CSB Modern views of the original FM Towns dungeon->
 * The output holds original graphics. Keep it out of Git. */
#include <SDL3/SDL.h>
#include "csb_v1_boot.h"
#include "csb_v1_fmtowns_game.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_gl_viewport.h"
#include "csb_v22_source_projection.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc,char **argv)
{
    CSB_V1_BootStartupLaunch_PC34 launch={0};
    CSB_V1_FmtownsGameHandoffReceipt *receipt=calloc(1,sizeof(*receipt));
    CSB_V1_FmtownsStartupState *startup=calloc(1,sizeof(*startup));
    CSB_V22_GLViewport viewport={0};
    uint8_t palette[256][3];
    float projection[16];
    int failed=0;
    if(argc<6 || !receipt || !startup){
        fprintf(stderr,"Usage: %s FMTOWNS_ISO_DIR OUTPUT_DIR WIDTH HEIGHT "
                "NAME:LEVEL:X:Y:DIR:PALETTE...\n"
                "Add 'map' as a case to print the open squares.\n",argv[0]);
        return 2;
    }
    const int width=atoi(argv[3]),height=atoi(argv[4]);
    /* MINI.DAT holds the campaign as a saved game. DUNGEON.DAT is only
     * the prison, so load the campaign as the game does for "resume". */
    if(!csb_v1_boot_startup_launch_alloc_with_variant_pc34(argv[1],NULL,NULL,NULL,NULL,
           CSB_V1_VARIANT_FMTOWNS_EN,&launch) || !launch.profile ||
       !csb_v1_fmtowns_game_handoff_open(launch.profile,CSB_FMTOWNS_SWITCH_ENGLISH,receipt) ||
       !csb_v1_fmtowns_game_load_startup_state(receipt,startup) ||
       !csb_v1_fmtowns_game_apply_startup_state(startup,&launch.profile->runtime)){
        fprintf(stderr,"Original media rejected\n");
        return 1;
    }
    CSB_V1_RuntimeProfile *runtime=&launch.profile->runtime;
    const CSB_V1_DungeonData *dungeon=runtime->dungeon_handle;
    const uint8_t *executable=launch.profile->fmtowns_executable_bytes;
    const size_t executableSize=launch.profile->fmtowns_executable_size;
    if(!SDL_Init(SDL_INIT_VIDEO))return 1;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    setvbuf(stdout,NULL,_IOLBF,0);
    SDL_Window *window=SDL_CreateWindow("CSB capture",32,32,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    SDL_GLContext context=window?SDL_GL_CreateContext(window):NULL;
    const size_t bytes=(size_t)width*height*4u;
    uint8_t *pixels=malloc(bytes);
    if(!context || !pixels || !csb_v22_source_projection(width,height,projection))return 1;
    for(int i=5;i<argc;i++){
        char name[64],path[1024];
        int level,x,y,direction,light,quads=0;
        if(!strcmp(argv[i],"map")){
            for(int l=0;l<dungeon->level_count;l++){
                printf("level %d\n",l);
                for(int row=0;row<dungeon->level_heights[l];row++){
                    for(int col=0;col<dungeon->level_widths[l];col++)
                        putchar("# ofs%t."[dungeon->raw_data[dungeon->level_offsets[l]+
                            col*dungeon->level_heights[l]+row]>>5]);
                    putchar('\n');
                }
            }
            continue;
        }
        if(sscanf(argv[i],"%63[^:]:%d:%d:%d:%d:%d",name,&level,&x,&y,&direction,&light)!=6 ||
           level<0 || level>=dungeon->level_count || x<0 || y<0 ||
           x>=dungeon->level_widths[level] || y>=dungeon->level_heights[level]){
            fprintf(stderr,"Bad case %s\n",argv[i]);failed=1;continue;
        }
        /* A new level puts the old creatures to sleep and wakes its own
         * (GROUP1.C F0194 and F0195). */
        if(level!=runtime->current_level){
            if(!csb_v1_runtime_f0194_remove_all_active_groups_pc34(runtime))
                fprintf(stderr,"%s: creatures of the old level stay\n",name);
            runtime->current_level=level;
            csb_v1_runtime_f0195_group_add_all_active_groups(runtime);
        }
        runtime->party_x=x;runtime->party_y=y;
        runtime->party_dir=direction&3;runtime->dungeon_view_palette_index=light;
        csb_v22_gl_viewport_close(&viewport);
        const Uint64 start=SDL_GetTicksNS();
        if(!csb_v22_fmtowns_base_palette_rgb6(executable,executableSize,light,palette) ||
           !csb_v22_gl_viewport_open_scaled(&viewport,width,height,1.0f,launch.profile,palette) ||
           !csb_v22_gl_viewport_draw_wide_contents(&viewport,launch.profile,runtime,palette,
               projection,pixels,bytes,width*4,&quads)){
            fflush(stdout);fprintf(stderr,"%s: not drawn\n",name);failed=1;continue;
        }
        SDL_Surface *shot=SDL_CreateSurfaceFrom(width,height,SDL_PIXELFORMAT_RGBA32,pixels,width*4);
        snprintf(path,sizeof(path),"%s/%s.png",argv[2],name);
        if(!shot || !SDL_SavePNG(shot,path))failed=1;
        else printf("%s: %d quads, %.0f ms\n",name,quads,(SDL_GetTicksNS()-start)/1e6);
        SDL_DestroySurface(shot);
    }
    csb_v22_gl_viewport_close(&viewport);
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    free(pixels);free(receipt);free(startup);
    csb_v1_boot_startup_launch_cleanup_pc34(&launch);
    return failed;
}

/* Exercise the live M11 opt-in with original F31 media and SDL OpenGL. */
#include "m11_csb_v22_present.h"
#include "m11_csb_v22_wide.h"
#include "render_sdl_m11.h"
#include "csb_v22_fmtowns_material.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"wide M11 failed at %d: %s (%s)\n", \
    __LINE__,#x,SDL_GetError()); goto done; } } while (0)

int main(int argc, char **argv)
{
    CSB_V1_BootStartupLaunch_PC34 launch={0};
    M11_GameViewState *view=calloc(1,sizeof(*view));
    uint8_t page[320*200], palette[256][3];
    int result=1,w=0,h=0,x,y;
    if (argc!=3 || !view) return 1;
    {
        char path[4096];
        int n=snprintf(path,sizeof(path),"%s/%s/DUNGEON.DAT",argv[1],
                       !strcmp(argv[2],"ja") ? "CJDATA" : "CDATA");
        FILE *media=n>0 && (size_t)n<sizeof(path) ? fopen(path,"rb") : NULL;
        if (!media) { free(view); return 77; }
        fclose(media);
    }
    int variant=!strcmp(argv[2],"ja") ?
        CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
    if (!SDL_SetHint(SDL_HINT_RENDER_DRIVER,"opengl") ||
        M11_Render_InitWithWindowMode(1280,360,1,M11_WINDOW_MODE_WINDOWED)!=M11_RENDER_OK) {
        result=77; goto done;
    }
    CHECK(csb_v1_boot_startup_launch_alloc_with_variant_pc34(
        argv[1],NULL,NULL,NULL,NULL,variant,&launch));
    CHECK(launch.profile && csb_v22_fmtowns_base_palette_rgb6(
        launch.profile->fmtowns_executable_bytes,launch.profile->fmtowns_executable_size,0,palette));
    CHECK(M11_Render_SetIndexedPaletteRgb6((const uint8_t (*)[3])palette)==M11_RENDER_OK);
    memset(page,17,sizeof(page));
    view->active=1;
    view->sourceKind=M11_GAME_SOURCE_CSB_BOOT;
    view->presentationMode=M12_PRESENTATION_V22_MODERN;
    view->csbBootProfile=launch.profile;
    view->csbFmtownsDungeonPalettesValid=1;
    memcpy(view->csbFmtownsDungeonRegistersRgb6,palette,16u*3u);
    launch.profile->runtime.current_level=0;
    launch.profile->runtime.party_x=8;
    launch.profile->runtime.party_y=15;
    launch.profile->runtime.party_dir=3;
    /* Keep the original F31 media and map metadata, but use a bounded
     * corridor so this tests presentation independently of unsupported
     * wide scene contents in an arbitrary saved pose. */
    {
        CSB_V1_DungeonData *d=launch.profile->runtime.dungeon_handle;
        int level=0, x0, y0;
        CHECK(d);
        x0=d->level_widths[level]/2; y0=d->level_heights[level]/2;
        CHECK(x0>=3 && y0>=5);
        launch.profile->runtime.party_x=x0;
        launch.profile->runtime.party_y=y0;
        launch.profile->runtime.party_dir=0;
        for (int xx=0;xx<d->level_widths[level];++xx)
            for (int yy=0;yy<d->level_heights[level];++yy) {
                int wall=xx==0 || yy==0 || xx==d->level_widths[level]-1 ||
                    yy==d->level_heights[level]-1 || (yy==y0-4 && abs(xx-x0)<=2);
                d->raw_data[d->level_offsets[level]+xx*d->level_heights[level]+yy]=
                    wall ? 0 : 0x20;
            }
        d->map_random_wall_ornament_count[level]=0;
        d->map_random_floor_ornament_count[level]=0;
    }
    CHECK(M11_CsbV22Present_Draw(view,page));
    CHECK(M11_CsbV22Wide_MapPointer(0,0,&x,&y)==1);
    CHECK(M11_CsbV22Wide_MapPointer(640,180,&x,&y)==1);
    CHECK(M11_CsbV22Wide_MapPointer(300,180,&x,&y)==0);
    CHECK(M11_Render_GetPresentedRGBA(&w,&h) && w==1280 && h==360);
    {
        CSB_V1_DungeonData *d=launch.profile->runtime.dungeon_handle;
        int pos=d->level_offsets[0]+launch.profile->runtime.party_x*d->level_heights[0]+
                launch.profile->runtime.party_y-1;
        uint8_t saved=d->raw_data[pos];
        d->raw_data[pos]=0xac; /* visible open teleporter */
        CHECK(M11_CsbV22Present_Draw(view,page));
        CHECK(M11_CsbV22Wide_MapPointer(640,180,&x,&y)==1);
        d->raw_data[pos]=saved;
        CHECK(M11_CsbV22Present_Draw(view,page));
        CHECK(M11_CsbV22Wide_MapPointer(640,180,&x,&y)==1);
    }
    view->graphicsPopupActive=1;
    CHECK(!M11_CsbV22Present_Draw(view,page));
    CHECK(M11_CsbV22Wide_MapPointer(0,0,&x,&y)==-1);
    view->graphicsPopupActive=0;
    CHECK(M11_CsbV22Present_Draw(view,page));
    CHECK(M11_CsbV22Wide_MapPointer(640,180,&x,&y)==1);
    printf("F31%s live wide SDL: 1280x360, capture, input and fallback OK\n",argv[2]);
    result=0;
done:
    M11_CsbV22Present_Close();
    csb_v1_boot_startup_launch_cleanup_pc34(&launch);
    M11_Render_Shutdown();
    free(view);
    return result;
}

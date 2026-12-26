/* PC34 source-owned partial presentation. This checks source pixels and
 * frame binding, including poses rejected by the full Modern presenter. */
#include "m11_dm1_modern_progressive.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include "menu_startup_m12.h"
#include "render_sdl_m11.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

int main(void)
{
    const char *archive=getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    struct stat st;
    static M11_GameViewState view;
    static uint8_t indexed[320*200],rgba[640*400*4],owner[224*136];
    uint8_t palette[256][3],palette6[256][3];
    unsigned frames=0,sourcePixels=0,modernPixels=0;
    int result=1;
    if(!archive || stat(archive,&st)) return 77;
    M11_GameView_Init(&view);
    if(!M11_GameView_StartDm1(&view,archive) ||
       strcmp(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e")) goto done;
    if(M11_Render_Init(640,400,M11_SCALE_2X)!=M11_RENDER_OK ||
       !dm1_viewport_3d_build_pc34_indexed_palette_for_map(
            M11_GameView_GetDungeonPaletteIndex(&view),
            &view.world.dungeon->maps[view.world.party.mapIndex],palette6) ||
       M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK) goto done;
    view.presentationMode=M12_PRESENTATION_V22_MODERN;
    for(int map=0;map<2;map++){
        const struct DungeonMapDesc_Compat *m=&view.world.dungeon->maps[map];
        for(int x=0;x<m->width;x+=4)for(int y=0;y<m->height;y+=4){
            if((view.world.dungeon->tiles[map].squareData[x*m->height+y]>>5)
                !=DUNGEON_ELEMENT_CORRIDOR) continue;
            for(int dir=0;dir<4;dir++){
                view.world.party.mapIndex=map;view.world.newPartyMapIndex=map;
                view.world.party.mapX=x;view.world.party.mapY=y;
                view.world.party.direction=dir;
                M11_GameView_Draw(&view,indexed,320,200);
                if(!M11_Render_CopyIndexedPaletteRgb8(palette) ||
                   !M11_GameView_CopyDm1ModernProgressiveOwnership(
                        &view,owner,sizeof(owner)) ||
                   !M11_Dm1ModernProgressiveCompose(
                        &view,indexed,rgba,sizeof(rgba))) goto done;
                for(int sy=0;sy<136;sy++)for(int sx=0;sx<224;sx++){
                    const uint8_t *pixel=rgba+((sy+33)*2*640+sx*2)*4;
                    unsigned ix=indexed[(sy+33)*320+sx];
                    int diff=memcmp(pixel,palette[ix],3)!=0;
                    if(!owner[sy*224+sx]){
                        sourcePixels++;
                        if(diff || memcmp(pixel+4,palette[ix],3) ||
                           memcmp(pixel+640*4,palette[ix],3) ||
                           memcmp(pixel+640*4+4,palette[ix],3)) goto done;
                    }else modernPixels+=diff!=0;
                }
                /* A changed pose cannot reuse the previous writer page. */
                view.world.party.direction=(dir+1)&3;
                if(M11_GameView_CopyDm1ModernProgressiveOwnership(
                    &view,owner,sizeof(owner)) ||
                   M11_Dm1ModernProgressiveCompose(
                    &view,indexed,rgba,sizeof(rgba))) goto done;
                view.world.party.direction=dir;
                view.presentationMode=M12_PRESENTATION_V1_ORIGINAL;
                if(M11_Dm1ModernProgressiveCompose(
                    &view,indexed,rgba,sizeof(rgba))) goto done;
                view.presentationMode=M12_PRESENTATION_V22_MODERN;
                frames++;
            }
        }
    }
    if(frames && sourcePixels && modernPixels){
        printf("PASS PC34 partial Modern frames=%u source=%u relit=%u\n",
               frames,sourcePixels,modernPixels);
        result=0;
    }
done:
    M11_Render_Shutdown();
    return result;
}

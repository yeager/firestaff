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

#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
#include "dm1_modern_backend_registry.h"
#include "dm1_modern_gl_adapter.h"

static Dm1ModernGlAdapter adapter;
static int renderCalls, presentCalls, presentSuccess, failPresent;
static int render_gpu(void *user,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint64_t revision,Dm1ModernFrame *frame)
{
    ++renderCalls;
    return dm1_modern_gl_adapter_render(user,scene,camera,revision,frame);
}
static int present_gpu(void *user,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint8_t *rgba,int stride,float exposure,
    const Dm1ModernPostFx *post,float weight,int cut)
{
    ++presentCalls;
    if(failPresent)return 0;
    int ok=dm1_modern_gl_adapter_present(user,scene,camera,rgba,stride,
                                          exposure,post,weight,cut);
    presentSuccess+=ok!=0;
    return ok;
}
#endif

/* Independent quadrant form of constrained EPX. Non-source neighbors
 * contribute the center index and cannot introduce another owner. */
static uint8_t expected_source(const uint8_t *indexed,const uint8_t *owner,
                               int x,int y,int qx,int qy)
{
    uint8_t e=indexed[(y+33)*320+x],n[4]={e,e,e,e};
    int nx[4]={x-1,x+1,x,x},ny[4]={y,y,y-1,y+1};
    for(int k=0;k<4;k++)
        if(nx[k]>=0 && nx[k]<224 && ny[k]>=0 && ny[k]<136 &&
           !owner[ny[k]*224+nx[k]])
            n[k]=indexed[(ny[k]+33)*320+nx[k]];
    int horizontal=qx?1:0,vertical=qy?3:2;
    if(n[horizontal]==n[vertical] &&
       n[horizontal]!=n[vertical^1] && n[vertical]!=n[horizontal^1])
        return n[horizontal];
    return e;
}

int main(void)
{
    const char *archive=getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    struct stat st;
    static M11_GameViewState view;
    static uint8_t indexed[320*200],rgba[M11_DM1_PROGRESSIVE_WIDTH*M11_DM1_PROGRESSIVE_HEIGHT*4],owner[224*136],writers[224*136];
    uint8_t palette[256][3],palette6[256][3];
    unsigned frames=0,sourcePixels=0,modernPixels=0,substitutions=0,meshFrames=0,meshPixels=0,multiFrames=0;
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
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    int gpuTest=getenv("FIRESTAFF_PROGRESSIVE_TEST_GPU")!=NULL;
    if(gpuTest){
        dm1_modern_backend_register_materials(render_gpu,&adapter);
        dm1_modern_backend_register_present(present_gpu,&adapter);
    }
#endif
    for(int map=0;map<2;map++){
        const struct DungeonMapDesc_Compat *m=&view.world.dungeon->maps[map];
        for(int x=0;x<m->width;x+=4)for(int y=0;y<m->height;y+=4){
            if((view.world.dungeon->tiles[map].squareData[x*m->height+y]>>5)
                !=DUNGEON_ELEMENT_CORRIDOR) continue;
            for(int dir=0;dir<4;dir++){
                uint64_t drawMask=0;
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
                int priorRenderCalls=renderCalls,priorPresentCalls=presentCalls;
                int priorPresentSuccess=presentSuccess;
#endif
                view.world.party.mapIndex=map;view.world.newPartyMapIndex=map;
                view.world.party.mapX=x;view.world.party.mapY=y;
                view.world.party.direction=dir;
                M11_GameView_Draw(&view,indexed,320,200);
                if(!M11_Render_CopyIndexedPaletteRgb8(palette) ||
                   !M11_GameView_CopyDm1ModernProgressiveOwnership(
                        &view,owner,sizeof(owner)) ||
                   !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(
                        &view,writers,sizeof(writers)) ||
                   !M11_Dm1ModernProgressiveComposeWithCreatures(
                        &view,indexed,rgba,sizeof(rgba),&drawMask)) goto done;
                meshFrames+=drawMask!=0;
                for(int sy=0;sy<136;sy++)for(int sx=0;sx<224;sx++){
                    const uint8_t *pixel=rgba+((sy+33)*4*M11_DM1_PROGRESSIVE_WIDTH+sx*4)*4;
                    unsigned ix=indexed[(sy+33)*320+sx];
                    int diff=memcmp(pixel,palette[ix],3)!=0;
                    if(!owner[sy*224+sx]){
                        unsigned writer=writers[sy*224+sx];
                        if(writer && writer<=64 && (drawMask & (UINT64_C(1)<<(writer-1)))){
                            meshPixels++; continue;
                        }
                        sourcePixels++;
                        for(int yy=0;yy<4;yy++)for(int xx=0;xx<4;xx++){
                            unsigned expected=expected_source(indexed,owner,
                                sx,sy,xx/2,yy/2);
                            substitutions+=expected!=ix;
                            if(memcmp(pixel+(yy*M11_DM1_PROGRESSIVE_WIDTH+xx)*4,
                                      palette[expected],3)) goto done;
                        }
                    }else modernPixels+=diff!=0;
                }
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
                if(gpuTest && drawMask){
                    if(renderCalls!=priorRenderCalls+1 ||
                       presentCalls!=priorPresentCalls+1 ||
                       presentSuccess!=priorPresentSuccess+1) goto done;
                    /* A failed GPU present must rebuild the full CPU frame. */
                    failPresent=1;
                    if(!M11_Dm1ModernProgressiveCompose(
                        &view,indexed,rgba,sizeof(rgba)) ||
                       renderCalls!=priorRenderCalls+2 ||
                       presentCalls!=priorPresentCalls+2 ||
                       presentSuccess!=priorPresentSuccess+1)
                        goto done;
                    for(int sy=0;sy<136;sy++)for(int sx=0;sx<224;sx++)
                        if(!owner[sy*224+sx] && !(writers[sy*224+sx] &&
                            (drawMask & (UINT64_C(1)<<(writers[sy*224+sx]-1))))){
                            const uint8_t *pixel=rgba+((sy+33)*4*
                                M11_DM1_PROGRESSIVE_WIDTH+sx*4)*4;
                            if(memcmp(pixel,palette[expected_source(indexed,owner,sx,sy,0,0)],3))
                                goto done;
                        }
                    dm1_modern_backend_register_materials(NULL,NULL);
                    dm1_modern_backend_register_present(NULL,NULL);
                    dm1_modern_gl_adapter_destroy(&adapter);
                    gpuTest=0;
                }
#endif
                if(drawMask){
                    uint64_t rejected=UINT64_MAX;
                    /* An unsupported overlay must retain every original
                     * creature pixel even when the previous page was valid. */
                    unsigned savedEye=view.world.lifecycle.status.thievesEyeCount;
                    view.world.lifecycle.status.thievesEyeCount=1;
                    if(!M11_Dm1ModernProgressiveComposeWithCreatures(
                        &view,indexed,rgba,sizeof(rgba),&rejected) || rejected)
                        goto done;
                    for(int sy=0;sy<136;sy++)for(int sx=0;sx<224;sx++)
                        if(!owner[sy*224+sx]){
                            const uint8_t *pixel=rgba+((sy+33)*4*
                                M11_DM1_PROGRESSIVE_WIDTH+sx*4)*4;
                            for(int yy=0;yy<4;yy++)for(int xx=0;xx<4;xx++)
                                if(memcmp(pixel+(yy*M11_DM1_PROGRESSIVE_WIDTH+xx)*4,
                                    palette[expected_source(indexed,owner,sx,sy,xx/2,yy/2)],3))
                                    goto done;
                        }
                    view.world.lifecycle.status.thievesEyeCount=savedEye;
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
    /* Map 1 contains a four-member group visible from this corridor.
     * Each final writer must remain distinct, including overlapping draws. */
    view.world.party.mapIndex=1;view.world.newPartyMapIndex=1;
    view.world.party.mapX=20;view.world.party.mapY=28;
    view.world.party.direction=2;
    M11_GameView_Draw(&view,indexed,320,200);
    {
        uint64_t mask=0;
        if(!M11_GameView_CopyDm1ModernProgressiveOwnership(&view,owner,sizeof(owner)) ||
           !M11_GameView_CopyDm1ModernProgressiveCreatureOwners(&view,writers,sizeof(writers)) ||
           !M11_Dm1ModernProgressiveComposeWithCreatures(&view,indexed,rgba,sizeof(rgba),&mask) ||
           (mask & 15u)!=15u) goto done;
        uint64_t seen=0;
        for(int sy=0;sy<136;sy++)for(int sx=0;sx<224;sx++){
            unsigned writer=writers[sy*224+sx];
            if(writer && writer<=64 && (mask & (UINT64_C(1)<<(writer-1))))
                seen|=1u<<(writer-1);
            else if(!owner[sy*224+sx]){
                const uint8_t *pixel=rgba+((sy+33)*4*M11_DM1_PROGRESSIVE_WIDTH+sx*4)*4;
                for(int yy=0;yy<4;yy++)for(int xx=0;xx<4;xx++)
                    if(memcmp(pixel+(yy*M11_DM1_PROGRESSIVE_WIDTH+xx)*4,
                        palette[expected_source(indexed,owner,sx,sy,xx/2,yy/2)],3))
                        goto done;
            }
        }
        if((seen & 15u)!=15u)goto done;
        multiFrames++;
    }
    if(frames && sourcePixels && modernPixels && substitutions && meshFrames && meshPixels && multiFrames){
        printf("PASS PC34 partial Modern frames=%u source=%u relit=%u EPX=%u meshFrames=%u meshPixels=%u multi=%u\n",
               frames,sourcePixels,modernPixels,substitutions,meshFrames,meshPixels,multiFrames);
        result=0;
    }
done:
#ifdef FIRESTAFF_PROGRESSIVE_GL_TEST
    if(gpuTest)result=1;
    dm1_modern_backend_register_materials(NULL,NULL);
    dm1_modern_backend_register_present(NULL,NULL);
    dm1_modern_gl_adapter_destroy(&adapter);
#endif
    M11_Render_Shutdown();
    return result;
}

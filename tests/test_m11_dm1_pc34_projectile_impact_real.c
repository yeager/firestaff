/* Original PC34 controlled-approach projectile proof, not a natural route.
 * Actual HoC recruitment/pile pickup/throw UI; no stat, RNG, AI, item or
 * ownership injection. PROJEXPL.C F0212/F0219/F0217 owns C14/C48/C49. */
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include "dm1_v1_group_targeting_f0175_f0178_pc34_compat.h"
#include "main_loop_m11.h"
#include "dm1_modern_scene.h"
#include "render_sdl_m11.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#ifdef FIRESTAFF_ARROW_GL
#include "dm1_modern_gl.h"
#include "dm1_modern_backend_registry.h"
#include <SDL3/SDL.h>
#endif
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
static unsigned char frame[320 * 200];
static int modernRendererInitialized;
static int ensure_modern_renderer(M11_GameViewState *s)
{
    uint8_t palette6[256][3];
    if(modernRendererInitialized)return 1;
    if(!s||M11_Render_Init(640,400,M11_SCALE_2X)!=M11_RENDER_OK||
       !dm1_viewport_3d_build_pc34_indexed_palette_for_map(
            M11_GameView_GetDungeonPaletteIndex(s),
            &s->world.dungeon->maps[s->world.party.mapIndex],palette6)||
       M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK)return 0;
    modernRendererInitialized=1;
    return 1;
}
static double floor_rgb_mae(const uint8_t owner[224u*136u],
    const uint8_t *classic,const uint8_t *modern,const uint16_t *ids)
{
    unsigned long long error=0;
    unsigned channels=0;
    unsigned floorMaterial=0,otherMaterial=0;
    unsigned materialCounts[16]={0};
    if(!owner||!classic||!modern)return -1.0;
    for(int y=66;y<338;y++)for(int x=0;x<448;x++) {
        if(owner[(size_t)((y-66)/2)*224u+(size_t)x/2u]!=2u)continue;
        if(ids&&ids[(size_t)(y-66)*448u+(size_t)x]==1u)++floorMaterial;
        else ++otherMaterial;
        if(ids&&ids[(size_t)(y-66)*448u+(size_t)x]<16u)
            ++materialCounts[ids[(size_t)(y-66)*448u+(size_t)x]];
        size_t at=((size_t)y*640u+(size_t)x)*4u;
        for(int c=0;c<3;c++) {
            error+=(unsigned)abs((int)classic[at+c]-(int)modern[at+c]);
            ++channels;
        }
    }
    if(ids&&getenv("FIRESTAFF_DM1_FLOOR_COLOR_PROBE"))
        fprintf(stderr,"FLOOR_OWNER_MATERIAL floor=%u other=%u\n",
            floorMaterial,otherMaterial);
    if(ids&&getenv("FIRESTAFF_DM1_FLOOR_COLOR_PROBE"))
        for(unsigned i=0;i<16u;i++)if(materialCounts[i])
            fprintf(stderr,"FLOOR_OWNER_MATERIAL_ID id=%u count=%u\n",i,materialCounts[i]);
    return channels?(double)error/channels:-1.0;
}
#ifdef FIRESTAFF_ARROW_GL
static Dm1ModernGl arrowGl;
static int arrowGpuCalls;
static unsigned expectedReliefSamples;
static int arrowGpuSuccess;
static int arrowGpuCorruptWall;
static int arrowGpuCorruptions;
static int arrowGpuFail;
static int arrowGpuMaterialOnlyCalls;
static int arrowPresentCalls, arrowPresentCuts, arrowPresentFail, arrowPresentContacts;
static int arrowPresentSuccess, arrowPresentTemporals;
static int check_fitting_normals(const Dm1ModernScene *scene,const Dm1ModernFrame *out)
{
    if(!scene->sourceWallBevel||!out->normalXyz||out->width!=896||
       out->height!=544)return 0;
    unsigned checked=0;
    for(int i=0;i<896*544;++i){
        unsigned b=scene->sourceWallBevel[(i/896/4)*224+(i%896)/4];
        if(b==255u)continue;
        float right=0,up=0;
        if(b<144u){
            right=((int)(b&15u)-4)*0.06f;
            up=((int)(b>>4)-4)*0.06f;
        }else if(b<=224u){
            right=((int)((b-144u)%9u)-4)*0.06f;
            up=((int)((b-144u)/9u)-4)*0.06f;
        }else if(b<253u)return 0;
        /* Facing east, the wall faces -X and screen right is +Z. */
        float length=sqrtf(1+right*right+up*up);
        float expected[3]={-1/length,up/length,right/length};
        if(b==253u){expected[0]=0;expected[1]=1;expected[2]=0;}
        if(out->materialId[i]!=12u)return 0;
        for(int c=0;c<3;c++)
            if(!isfinite(out->normalXyz[3*i+c])||
               fabsf(out->normalXyz[3*i+c]-expected[c])>0.002f)return 0;
        checked+=b<254u;
    }
    return checked==expectedReliefSamples*16u;
}
static int arrow_gpu_render(void *user,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint64_t revision,Dm1ModernFrame *out)
{
    (void)user;(void)revision;
    ++arrowGpuCalls;
    if(!out->hdrRgb&&!out->depth)++arrowGpuMaterialOnlyCalls;
    if(arrowGpuFail)return 0;
    if(expectedReliefSamples&&(!dm1_modern_scene_render(scene,camera,out)||
        !check_fitting_normals(scene,out)))return 0;
    int ok=dm1_modern_gl_render(&arrowGl,scene,camera,out);
    if(ok&&expectedReliefSamples&&!check_fitting_normals(scene,out))return 0;
    if(ok && arrowGpuCorruptWall) {
        for(size_t i=0;i<(size_t)out->width*out->height;i++)
            if(out->materialId[i]==12u) {
                out->materialId[i]=0u;
                ++arrowGpuCorruptions;
                break;
            }
    }
    arrowGpuSuccess+=ok;
    return ok;
}
static int arrow_gpu_present(void *user,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint8_t *rgba,int stride,float exposure,
    const Dm1ModernPostFx *post,float weight,int cut)
{
    (void)user;
    ++arrowPresentCalls;
    arrowPresentCuts+=cut!=0;
    arrowPresentContacts+=scene->primitiveContactShadowStrength>0.0f&&scene->primitiveCount>0;
    if(weight>0.0f&&(post->motionBlurStrength<=0.0f||
       fabsf(post->motionJitterX-(camera->jitterX-camera->previousJitterX))>0.0001f||
       fabsf(post->motionJitterY-(camera->jitterY-camera->previousJitterY))>0.0001f))return 0;
    dm1_modern_gl_set_motion_blur_quality(&arrowGl,post->motionBlurQuality);
    if(arrowPresentFail)return 0;
    if(!dm1_modern_gl_apply_contacts_hdr(&arrowGl,scene,camera))return 0;
    if(weight>0.0f) {
        if(!dm1_modern_gl_temporal_resolve(&arrowGl,weight,cut))return 0;
        ++arrowPresentTemporals;
    } else dm1_modern_gl_temporal_reset(&arrowGl);
    int ok=dm1_modern_gl_present_bloom_rgba8(&arrowGl,rgba,stride,exposure,
        post->bloomStrength,post->bloomThreshold,post->motionBlurStrength,
        post->contactAoStrength,post->gaussianBloom);
    arrowPresentSuccess+=ok;
    return ok;
}
/* Measures host scene presentation only, with a fixed original-media pose.
 * The first four frames warm shader and texture caches. */
static int probe_default_gpu_benchmark(M11_GameViewState *state,
    SDL_Window *window, SDL_GLContext context)
{
    int valid=1;
    for(int mode=0;mode<3;mode++) {
        uint64_t start=0,end,frequency=SDL_GetPerformanceFrequency();
        int calls=arrowGpuCalls,partial=arrowGpuMaterialOnlyCalls;
        if(mode==0)dm1_modern_backend_register_materials(arrow_gpu_render,NULL);
        else dm1_modern_backend_register_materials(NULL,NULL);
        if(mode==2) {
            if(setenv("FIRESTAFF_DM1_MODERN_GPU","0",1))return 0;
        } else if(unsetenv("FIRESTAFF_DM1_MODERN_GPU"))return 0;
        for(int n=0;n<16;n++) {
            if(!SDL_GL_MakeCurrent(window,context))return 0;
            if(n==4)start=SDL_GetPerformanceCounter();
            if(!M11_MainLoop_TestPresentDm1ModernScene(state,frame))valid=0;
        }
        end=SDL_GetPerformanceCounter();
        valid&=arrowGpuCalls-calls==(mode==2?0:16);
        valid&=arrowGpuMaterialOnlyCalls-partial==(mode==0?16:0);
        fprintf(stderr,"DEFAULT_BENCH mode=%d mean_ms=%.3f\n",mode,
            1000.0*(double)(end-start)/(double)frequency/12.0);
    }
    if(unsetenv("FIRESTAFF_DM1_MODERN_GPU"))return 0;
    dm1_modern_backend_register_materials(arrow_gpu_render,NULL);
    return valid;
}
#endif
#define REQUIRE(c,m) do { if (!(c)) { fprintf(stderr,"FAIL %s\n",m); goto done; } } while (0)
static unsigned short word(const unsigned char *p) { return p[0] | ((unsigned short)p[1] << 8); }
static int click(M11_GameViewState *s,int x,int y)
{
    M11_GameView_Draw(s,frame,320,200);
    int r=M11_GameView_HandlePointerButton(s,x,y,M11_DM1_MOUSE_MASK_LEFT);
    (void)M11_GameView_HandlePointerButtonRelease(s,x,y,M11_DM1_MOUSE_MASK_LEFT);
    return r!=M11_GAME_INPUT_IGNORED;
}
static int chain(M11_GameViewState *s,int x,int y,unsigned short wanted)
{
    unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,1,x,y);
    for(int n=0;n<512&&t!=THING_NONE&&t!=THING_ENDOFLIST;n++) {
        if((t&0x3fff)==(wanted&0x3fff))return 1;
        t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t);
    }
    return 0;
}
static int locate(M11_GameViewState *s,unsigned short thing,int *x,int *y)
{
    for(int X=0;X<s->world.dungeon->maps[1].width;X++)
        for(int Y=0;Y<s->world.dungeon->maps[1].height;Y++)
            if(chain(s,X,Y,thing)){*x=X;*y=Y;return 1;}
    return 0;
}
static int floor_owners(M11_GameViewState *s,unsigned short thing)
{
    int n=0;
    for(int x=0;x<s->world.dungeon->maps[1].width;x++)
        for(int y=0;y<s->world.dungeon->maps[1].height;y++)n+=chain(s,x,y,thing);
    return n;
}
static int inventory_owners(M11_GameViewState *s,unsigned short thing)
{
    int n=0;unsigned short h=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
    if(h!=THING_NONE&&(h&0x3fff)==(thing&0x3fff))n++;
    for(int c=0;c<s->world.party.championCount;c++)for(int k=0;k<CHAMPION_SLOT_COUNT;k++){
        h=s->world.party.champions[c].inventory[k];
        if(h!=THING_NONE&&(h&0x3fff)==(thing&0x3fff))n++;
    }
    return n;
}
static int group_owners(M11_GameViewState *s,unsigned short thing)
{
    int owners=0;
    if(!s||!s->world.things)return 0;
    for(int i=0;i<s->world.things->groupCount;i++) {
        unsigned short t=s->world.things->groups[i].slot;
        for(int n=0;n<512&&t!=THING_NONE&&t!=THING_ENDOFLIST;n++) {
            if((t&0x3fff)==(thing&0x3fff)){owners++;break;}
            t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t);
        }
    }
    return owners;
}
static int store_hand(M11_GameViewState *s)
{
    unsigned short h=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
    /* A floor pickup can leave C254 and its parent queued until the next
     * native clock boundary. Let the source drain them before C007. */
    for(int n=0;n<8&&s->dm1V1MovementPipeline.commandQueue.count;n++)
        (void)M11_GameView_AdvanceIdleTick(s);
    if(s->dm1V1MovementPipeline.commandQueue.count||
       DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=h||
       inventory_owners(s,h)!=1)return 0;
    int opened=click(s,54,14);
    fprintf(stderr,"store hand=%04x opened=%d inventory=%d owner=%d\n",h,opened,s->inventoryPanelActive,s->dm1InventoryChampionOrdinal);
    if(!opened||!s->inventoryPanelActive)return 0;
    for(int k=CHAMPION_SLOT_BACKPACK_1;k<=CHAMPION_SLOT_BACKPACK_17;k++) {
        int x,y,w,height;
        if(k==CHAMPION_SLOT_HAND_LEFT||k==CHAMPION_SLOT_HAND_RIGHT||
           s->world.party.champions[0].inventory[k]!=THING_NONE)continue;
        int box=M11_GameView_GetV1InventorySourceSlotBoxForChampionSlot(k);
        if(box>=0&&M11_GameView_GetV1InventorySourceSlotBoxZone(box,&x,&y,&w,&height)&&
           click(s,x+w/2,33+y+height/2)&&s->world.party.champions[0].inventory[k]==h&&
           DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE)
            return click(s,54,14)&&!s->inventoryPanelActive;
    }
    return 0;
}
static int pick_arrow(M11_GameViewState *s)
{
    for(int attempt=0;attempt<8;attempt++) {
        M11_Dm1FloorItemHostPresentationReceipt r;
        M11_GameView_Draw(s,frame,320,200);
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
        if(M11_GameView_GetDm1FloorItemDrawCount()==2u&&
           getenv("FIRESTAFF_DM1_FLOOR_WEAPONS_HOST_PROBE")) {
            static uint16_t ids[448u*272u];
            static uint8_t classicExpanded[640u*400u*4u];
            unsigned char sprites[2][64u*16u*4u];
            unsigned int widths[2]={0},heights[2]={0};
            uint8_t owner[224u*136u];
            unsigned int opaque=0,mismatch=0,outsideChanged=0;
            for(unsigned ordinal=0;ordinal<2u;ordinal++) {
                M11_Dm1FloorItemHostPresentationReceipt item={0};
                unsigned int hash=2166136261u;
                if(!M11_GameView_CopyDm1FloorItemDrawProjectedRgba(s,ordinal,
                        &item,sprites[ordinal],sizeof(sprites[ordinal]),
                        &widths[ordinal],&heights[ordinal]))return 0;
                for(unsigned int i=0;i<widths[ordinal]*heights[ordinal]*4u;i++)
                    hash=(hash^sprites[ordinal][i])*16777619u;
                if(item.sourceThing!=(ordinal?0x9416u:0x9415u)||
                   item.graphicsId!=(ordinal?516:515)||
                   item.destinationX!=(ordinal?128:120)||
                   item.destinationY!=(ordinal?121:124)||
                   widths[ordinal]!=(unsigned)(ordinal?26:46)||
                   heights[ordinal]!=(unsigned)(ordinal?9:5)||
                   hash!=(ordinal?0xdab1f17fu:0xced5598cu))return 0;
            }
            int ownerOk=M11_GameView_CopyDm1ModernStaticOwnership(s,owner,sizeof(owner));
            int rendererOk=ensure_modern_renderer(s);
            if(!ownerOk||!rendererOk)return 0;
            if(!M11_Render_ExpandEpxIndexedRGBA(frame,320,200,
                    classicExpanded,640*4))return 0;
            int oldMode=s->presentationMode;
            s->presentationMode=M12_PRESENTATION_V22_MODERN;
            int admitted=M11_MainLoop_TestPresentDm1ModernScene(s,frame)&&
                M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u);
            s->presentationMode=oldMode;
            if(!admitted)return 0;
            for(int yy=0;yy<272;yy++)for(int xx=0;xx<448;xx++) {
                int want=0;
                for(int ordinal=0;ordinal<2;ordinal++) {
                    int sx=xx/2-(ordinal?128:120);
                    int sy=yy/2+33-(ordinal?121:124);
                    if(sx>=0&&sy>=0&&sx<(int)widths[ordinal]&&
                       sy<(int)heights[ordinal]&&
                       sprites[ordinal][((size_t)sy*widths[ordinal]+sx)*4u+3u])
                        want=1;
                }
                int have=ids[(size_t)yy*448u+xx]==13u;
                opaque+=have;mismatch+=want!=have;
            }
            int presentedW=0,presentedH=0;
            const uint8_t *presented=M11_Render_GetPresentedRGBA(
                &presentedW,&presentedH);
            if(!presented||presentedW!=640||presentedH!=400)return 0;
            if(getenv("FIRESTAFF_DM1_FLOOR_COLOR_PROBE")) {
                double floorError=floor_rgb_mae(owner,classicExpanded,presented,ids);
                fprintf(stderr,"FLOOR_COLOR pose=weapons floor_MAE=%.3f\n",
                    floorError);
                if(getenv("FIRESTAFF_DM1_MODERN_MAP1_FLOOR_CALIBRATION")&&
                   strcmp(getenv("FIRESTAFF_DM1_MODERN_MAP1_FLOOR_CALIBRATION"),"1")==0&&
                   getenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE")&&
                   strcmp(getenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE"),"1")==0&&
                   floorError>=55.0)return 0;
            }
            for(int yy=0;yy<400;yy++)for(int xx=0;xx<640;xx++)
                if(xx>=448||yy<66||yy>=338) {
                    size_t at=((size_t)yy*640u+xx)*4u;
                    outsideChanged+=memcmp(presented+at,
                        classicExpanded+at,4u)!=0;
                }
            fprintf(stderr,"FLOOR_WEAPONS_HOST opaque=%u mismatch=%u outside=%u\n",
                opaque,mismatch,outsideChanged);
            if(opaque!=728u||mismatch||outsideChanged)return 0;
            if(getenv("FIRESTAFF_DM1_FLOOR_RECEIPTS_HOST_PROBE")) {
                static uint16_t genericIds[448u*272u];
                unsigned int genericMismatch=0;
                if(unsetenv("FIRESTAFF_DM1_MODERN_FLOOR_WEAPONS")!=0||
                   setenv("FIRESTAFF_DM1_MODERN_FLOOR_RECEIPTS","1",1)!=0)
                    return 0;
                s->presentationMode=M12_PRESENTATION_V22_MODERN;
                int generic=M11_MainLoop_TestPresentDm1ModernScene(s,frame)&&
                    M11_MainLoop_TestCopyDm1ModernMaterialIds(genericIds,448u*272u);
                s->presentationMode=oldMode;
                if(!generic)return 0;
                for(size_t at=0;at<448u*272u;at++)
                    genericMismatch+=(ids[at]==13u)!=(genericIds[at]==13u);
                fprintf(stderr,"FLOOR_RECEIPTS_HOST_OWNER_MISMATCH=%u\n",
                        genericMismatch);
                if(genericMismatch)return 0;
                /* The same receipts must work with the general static page,
                 * which also supports maps outside the original pile pose. */
                if(setenv("FIRESTAFF_DM1_MODERN_GENERAL_STATIC_OWNERSHIP","1",1)!=0)
                    return 0;
                M11_GameView_Draw(s,frame,320,200);
                s->presentationMode=M12_PRESENTATION_V22_MODERN;
                int general=M11_MainLoop_TestPresentDm1ModernScene(s,frame)&&
                    M11_MainLoop_TestCopyDm1ModernMaterialIds(genericIds,448u*272u);
                s->presentationMode=oldMode;
                if(!general)return 0;
                genericMismatch=0;
                for(size_t at=0;at<448u*272u;at++)
                    genericMismatch+=(ids[at]==13u)!=(genericIds[at]==13u);
                fprintf(stderr,"FLOOR_RECEIPTS_GENERAL_OWNER_MISMATCH=%u\n",
                        genericMismatch);
                if(genericMismatch||
                   unsetenv("FIRESTAFF_DM1_MODERN_GENERAL_STATIC_OWNERSHIP")!=0)
                    return 0;
                M11_GameView_Draw(s,frame,320,200);
                if(unsetenv("FIRESTAFF_DM1_MODERN_FLOOR_RECEIPTS")!=0||
                   setenv("FIRESTAFF_DM1_MODERN_FLOOR_WEAPONS","1",1)!=0)
                    return 0;
            }
#ifdef FIRESTAFF_ARROW_GL
            if(getenv("FIRESTAFF_DM1_FLOOR_WEAPONS_GPU_PROBE")) {
                static uint16_t gpuIds[448u*272u];
                static uint8_t cpuPresented[640u*400u*4u];
                unsigned int ownerMismatch=0;
                int callsBefore=arrowGpuCalls,successBefore=arrowGpuSuccess;
                memcpy(cpuPresented,presented,sizeof(cpuPresented));
                if(!SDL_Init(SDL_INIT_VIDEO)||
                   !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
                   !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
                   !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                        SDL_GL_CONTEXT_PROFILE_CORE))return 0;
                SDL_Window *window=SDL_CreateWindow("Floor weapons source",448,272,
                    SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
                if(!window)return 0;
                SDL_GLContext context=SDL_GL_CreateContext(window);
                if(!context||!dm1_modern_gl_create(&arrowGl,448,272))return 0;
                dm1_modern_backend_register(arrow_gpu_render,NULL);
                if(setenv("FIRESTAFF_DM1_MODERN_GPU","1",1)!=0)return 0;
                s->presentationMode=M12_PRESENTATION_V22_MODERN;
                admitted=M11_MainLoop_TestPresentDm1ModernScene(s,frame)&&
                    M11_MainLoop_TestCopyDm1ModernMaterialIds(gpuIds,448u*272u);
                s->presentationMode=oldMode;
                if(!admitted||arrowGpuCalls!=callsBefore+1||
                   arrowGpuSuccess!=successBefore+1)return 0;
                for(size_t at=0;at<448u*272u;at++)
                    if((ids[at]==6u||ids[at]==13u||ids[at]==14u||
                        ids[at]==15u||gpuIds[at]==6u||gpuIds[at]==13u||
                        gpuIds[at]==14u||gpuIds[at]==15u)&&
                        ids[at]!=gpuIds[at])++ownerMismatch;
                fprintf(stderr,"FLOOR_WEAPONS_GPU_OWNER_MISMATCH=%u\n",ownerMismatch);
                if(ownerMismatch)return 0;
                const uint8_t *gpuPresented=M11_Render_GetPresentedRGBA(
                    &presentedW,&presentedH);
                double floorPairError=floor_rgb_mae(owner,cpuPresented,
                    gpuPresented,NULL);
                fprintf(stderr,"FLOOR_WEAPONS_GPU_FLOOR_MAE=%.3f\n",floorPairError);
                if(floorPairError<0.0||floorPairError>=8.0)return 0;
                if(getenv("FIRESTAFF_DM1_FLOOR_RECEIPTS_HOST_PROBE")) {
                    int calls=arrowGpuCalls,success=arrowGpuSuccess;
                    /* Host presentation may switch SDL's current context. */
                    if(!SDL_GL_MakeCurrent(window,context)||
                       unsetenv("FIRESTAFF_DM1_MODERN_FLOOR_WEAPONS")!=0||
                       setenv("FIRESTAFF_DM1_MODERN_FLOOR_RECEIPTS","1",1)!=0)
                        return 0;
                    s->presentationMode=M12_PRESENTATION_V22_MODERN;
                    int generic=M11_MainLoop_TestPresentDm1ModernScene(s,frame)&&
                        M11_MainLoop_TestCopyDm1ModernMaterialIds(gpuIds,448u*272u);
                    s->presentationMode=oldMode;
                    fprintf(stderr,"FLOOR_RECEIPTS_GPU admitted=%d calls=%d->%d success=%d->%d\n",
                            generic,calls,arrowGpuCalls,success,arrowGpuSuccess);
                    if(!generic||arrowGpuCalls!=calls+1||
                       arrowGpuSuccess!=success+1)return 0;
                    ownerMismatch=0;
                    for(size_t at=0;at<448u*272u;at++)
                        ownerMismatch+=(ids[at]==13u)!=(gpuIds[at]==13u);
                    fprintf(stderr,"FLOOR_RECEIPTS_GPU_OWNER_MISMATCH=%u\n",
                            ownerMismatch);
                    if(ownerMismatch||
                       unsetenv("FIRESTAFF_DM1_MODERN_FLOOR_RECEIPTS")!=0||
                       setenv("FIRESTAFF_DM1_MODERN_FLOOR_WEAPONS","1",1)!=0)
                        return 0;
                }
                dm1_modern_backend_register(NULL,NULL);
                dm1_modern_gl_destroy(&arrowGl);
                SDL_GL_DestroyContext(context);
                SDL_DestroyWindow(window);
            }
#endif
            if(unsetenv("FIRESTAFF_DM1_MODERN_FLOOR_WEAPONS")!=0)return 0;
            s->presentationMode=M12_PRESENTATION_V22_MODERN;
            int fallback=M11_MainLoop_TestPresentDm1ModernScene(s,frame);
            s->presentationMode=oldMode;
            if(fallback) {
                if(!M11_MainLoop_TestCopyDm1ModernMaterialIds(
                        ids,448u*272u))return 0;
                for(size_t at=0;at<448u*272u;at++)
                    if(ids[at]==13u)return 0;
            }
            if(setenv("FIRESTAFF_DM1_MODERN_FLOOR_WEAPONS","1",1)!=0||
               unsetenv("FIRESTAFF_DM1_FLOOR_WEAPONS_SOURCE_PAGE")!=0)
                return 0;
            int arrowPageEnabled=getenv("FIRESTAFF_DM1_FLOOR_ARROW_SOURCE_PAGE")!=NULL;
            if(unsetenv("FIRESTAFF_DM1_FLOOR_ARROW_SOURCE_PAGE")!=0)return 0;
            M11_GameView_Draw(s,frame,320,200);
            if(M11_GameView_CopyDm1ModernStaticOwnership(
                    s,owner,sizeof(owner)))return 0;
            s->presentationMode=M12_PRESENTATION_V22_MODERN;
            fallback=M11_MainLoop_TestPresentDm1ModernScene(s,frame);
            s->presentationMode=oldMode;
            if(fallback) {
                if(!M11_MainLoop_TestCopyDm1ModernMaterialIds(
                        ids,448u*272u))return 0;
                for(size_t at=0;at<448u*272u;at++)
                    if(ids[at]==13u)return 0;
            }
            if(setenv("FIRESTAFF_DM1_FLOOR_WEAPONS_SOURCE_PAGE","1",1)!=0)
                return 0;
            if(arrowPageEnabled&&
               setenv("FIRESTAFF_DM1_FLOOR_ARROW_SOURCE_PAGE","1",1)!=0)
                return 0;
        }
        if((r.sourceThing&0x3fffu)==0x1415u) {
            unsigned char rgba[64u*64u*4u]; unsigned int w=0,h=0,hash=2166136261u;
            int copied=M11_GameView_CopyDm1FloorItemProjectedRgba(s,rgba,sizeof(rgba),&w,&h);
            if(copied)for(unsigned int ii=0;ii<w*h*4u;ii++)hash=(hash^rgba[ii])*16777619u;
            fprintf(stderr,"FLOOR_ARROW tick=%u party=%d:%d,%d,%d thing=%04x gfx=%d rect=%d,%d,%d,%d source=%d:%d,%d cell=%d transparent=%d mirror=%d count=%u copy=%d size=%u,%u hash=%08x\n",(unsigned)s->world.gameTick,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,r.sourceThing,r.graphicsId,r.destinationX,r.destinationY,r.destinationW,r.destinationH,r.sourceMapIndex,r.sourceMapX,r.sourceMapY,r.sourceCell,r.transparentColor,r.sourceMirrored,M11_GameView_GetDm1FloorItemDrawCount(),copied,w,h,hash);
            if(getenv("FIRESTAFF_DM1_FLOOR_ARROW_HOST_PROBE")) {
                static uint16_t ids[448u*272u];
                static uint8_t classicExpanded[640u*400u*4u];
                uint8_t owner[224u*136u];
                unsigned int opaque=0,mismatch=0,outsideChanged=0;
                if(!r.valid||!r.floorItemLane||r.sourceThing!=0x9415u||
                   r.graphicsId!=515||r.destinationX!=120||r.destinationY!=124||
                   r.destinationW!=46||r.destinationH!=5||
                   r.sourceMapIndex!=1||r.sourceMapX!=8||r.sourceMapY!=5||
                   r.sourceCell!=2||r.transparentColor!=10||r.sourceMirrored||
                   M11_GameView_GetDm1FloorItemDrawCount()!=1u||
                   !copied||w!=46u||h!=5u||hash!=0xced5598cu||
                   !M11_GameView_CopyDm1ModernStaticOwnership(s,owner,sizeof(owner)))
                    return 0;
                if(!ensure_modern_renderer(s)||
                   !M11_Render_ExpandEpxIndexedRGBA(frame,320,200,
                        classicExpanded,640*4))return 0;
                int oldMode=s->presentationMode;
                s->presentationMode=M12_PRESENTATION_V22_MODERN;
                int admitted=M11_MainLoop_TestPresentDm1ModernScene(s,frame)&&
                    M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u);
                s->presentationMode=oldMode;
                if(!admitted)return 0;
                for(int yy=0;yy<272;yy++)for(int xx=0;xx<448;xx++) {
                    int sx=xx/2-120,sy=yy/2+33-124;
                    int want=sx>=0&&sx<46&&sy>=0&&sy<5&&
                        rgba[((size_t)sy*46u+sx)*4u+3u]!=0;
                    int have=ids[(size_t)yy*448u+xx]==13u;
                    opaque+=have;mismatch+=want!=have;
                }
                int presentedW=0,presentedH=0;
                const uint8_t *presented=M11_Render_GetPresentedRGBA(
                    &presentedW,&presentedH);
                if(!presented||presentedW!=640||presentedH!=400)return 0;
                for(int yy=0;yy<400;yy++)for(int xx=0;xx<640;xx++)
                    if(xx>=448||yy<66||yy>=338) {
                        size_t at=((size_t)yy*640u+xx)*4u;
                        outsideChanged+=memcmp(presented+at,
                            classicExpanded+at,4u)!=0;
                    }
                fprintf(stderr,"FLOOR_ARROW_HOST opaque=%u mismatch=%u outside=%u\n",
                    opaque,mismatch,outsideChanged);
                if(opaque!=476u||mismatch||outsideChanged)return 0;
#ifdef FIRESTAFF_ARROW_GL
                if(getenv("FIRESTAFF_DM1_FLOOR_ARROW_GPU_PROBE")) {
                    static uint16_t gpuIds[448u*272u];
                    unsigned int ownerMismatch=0;
                    int callsBefore=arrowGpuCalls,successBefore=arrowGpuSuccess;
                    if(!SDL_Init(SDL_INIT_VIDEO)||
                       !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
                       !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
                       !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                            SDL_GL_CONTEXT_PROFILE_CORE))return 0;
                    SDL_Window *window=SDL_CreateWindow("Floor Arrow source",448,272,
                        SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
                    if(!window)return 0;
                    SDL_GLContext context=SDL_GL_CreateContext(window);
                    if(!context||!dm1_modern_gl_create(&arrowGl,448,272))return 0;
                    dm1_modern_backend_register(arrow_gpu_render,NULL);
                    if(setenv("FIRESTAFF_DM1_MODERN_GPU","1",1)!=0)return 0;
                    s->presentationMode=M12_PRESENTATION_V22_MODERN;
                    admitted=M11_MainLoop_TestPresentDm1ModernScene(s,frame)&&
                        M11_MainLoop_TestCopyDm1ModernMaterialIds(gpuIds,448u*272u);
                    s->presentationMode=oldMode;
                    if(!admitted||arrowGpuCalls!=callsBefore+1||
                       arrowGpuSuccess!=successBefore+1)return 0;
                    for(size_t at=0;at<448u*272u;at++)
                        if((ids[at]==6u||ids[at]==13u||ids[at]==14u||
                            ids[at]==15u||gpuIds[at]==6u||gpuIds[at]==13u||
                            gpuIds[at]==14u||gpuIds[at]==15u)&&
                            ids[at]!=gpuIds[at])++ownerMismatch;
                    fprintf(stderr,"FLOOR_ARROW_GPU_OWNER_MISMATCH=%u\n",ownerMismatch);
                    if(ownerMismatch)return 0;
                    dm1_modern_backend_register(NULL,NULL);
                    dm1_modern_gl_destroy(&arrowGl);
                    SDL_GL_DestroyContext(context);
                    SDL_DestroyWindow(window);
                }
#endif
                if(unsetenv("FIRESTAFF_DM1_MODERN_FLOOR_ARROW")!=0)return 0;
                s->presentationMode=M12_PRESENTATION_V22_MODERN;
                int fallback=M11_MainLoop_TestPresentDm1ModernScene(s,frame);
                s->presentationMode=oldMode;
                if(fallback) {
                    if(!M11_MainLoop_TestCopyDm1ModernMaterialIds(
                            ids,448u*272u))return 0;
                    for(size_t at=0;at<448u*272u;at++)
                        if(ids[at]==13u)return 0;
                }
                if(setenv("FIRESTAFF_DM1_MODERN_FLOOR_ARROW","1",1)!=0)return 0;
                if(unsetenv("FIRESTAFF_DM1_FLOOR_ARROW_SOURCE_PAGE")!=0)return 0;
                int weaponsPageEnabled=getenv("FIRESTAFF_DM1_FLOOR_WEAPONS_SOURCE_PAGE")!=NULL;
                if(unsetenv("FIRESTAFF_DM1_FLOOR_WEAPONS_SOURCE_PAGE")!=0)
                    return 0;
                M11_GameView_Draw(s,frame,320,200);
                if(M11_GameView_CopyDm1ModernStaticOwnership(
                        s,owner,sizeof(owner)))return 0;
                s->presentationMode=M12_PRESENTATION_V22_MODERN;
                fallback=M11_MainLoop_TestPresentDm1ModernScene(s,frame);
                s->presentationMode=oldMode;
                if(fallback) {
                    if(!M11_MainLoop_TestCopyDm1ModernMaterialIds(
                            ids,448u*272u))return 0;
                    for(size_t at=0;at<448u*272u;at++)
                        if(ids[at]==13u)return 0;
                }
                if(setenv("FIRESTAFF_DM1_FLOOR_ARROW_SOURCE_PAGE","1",1)!=0)
                    return 0;
                if(weaponsPageEnabled&&
                   setenv("FIRESTAFF_DM1_FLOOR_WEAPONS_SOURCE_PAGE","1",1)!=0)
                    return 0;
            }
        }
        if(!r.valid||!r.floorItemLane||!click(s,r.destinationX+r.destinationW/2,
                                             r.destinationY+r.destinationH/2))return 0;
        unsigned short h=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
        fprintf(stderr,"original pile pickup Thing=%04x canonical=%d\n",h,
                dm1_v1_dungeon_get_object_type_pc34(s->world.things,h));
        fprintf(stderr,"pickup owners inventory=%d floor=%d targetChain=%d\n",inventory_owners(s,h),floor_owners(s,h),chain(s,8,5,h));
        if(h==THING_NONE||chain(s,8,5,h)||inventory_owners(s,h)!=1)return 0;
        if((h&0x3fff)==0x1415) {
            if(getenv("FIRESTAFF_DM1_FLOOR_ARROW_HOST_PROBE")) {
                static uint16_t ids[448u*272u];
                M11_GameView_Draw(s,frame,320,200);
                int oldMode=s->presentationMode;
                s->presentationMode=M12_PRESENTATION_V22_MODERN;
                int admitted=M11_MainLoop_TestPresentDm1ModernScene(s,frame);
                s->presentationMode=oldMode;
                if(admitted) {
                    if(!M11_MainLoop_TestCopyDm1ModernMaterialIds(
                            ids,448u*272u))return 0;
                    for(size_t at=0;at<448u*272u;at++)
                        if(ids[at]==13u)return 0;
                }
            }
            return 1;
        }
        if(!store_hand(s))return 0;
    }
    return 0;
}
static int probe_wall_inscriptions(M11_GameViewState *s)
{
    static const int poses[2][5]={{3,30,30,0,51},{6,26,23,3,88}};
    static uint8_t rgba[224u*136u*4u],owner[224u*136u];
    static uint16_t ids[448u*272u];
    uint8_t palette[256][3];
#ifdef FIRESTAFF_ARROW_GL
    SDL_Window *window=NULL;
    SDL_GLContext context=NULL;
    int gpuVerified=0;
#endif
    if(M11_Render_Init(640,400,M11_SCALE_2X)!=M11_RENDER_OK||
       setenv("FIRESTAFF_DM1_MODERN_3D","1",1)||
       setenv("FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP","1",1)||
       setenv("FIRESTAFF_DM1_MODERN_GENERAL_STATIC_OWNERSHIP","1",1)||
       setenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE","1",1)||
       setenv("FIRESTAFF_DM1_MODERN_WALL_ORNAMENTS","1",1)||
       setenv("FIRESTAFF_DM1_MODERN_WALL_INSCRIPTIONS","1",1))return 0;
#ifdef FIRESTAFF_ARROW_GL
    if(getenv("FIRESTAFF_DM1_WALL_INSCRIPTION_GPU_PROBE")) {
        if(!SDL_Init(SDL_INIT_VIDEO)||
           !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
           !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
           !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                                SDL_GL_CONTEXT_PROFILE_CORE))return 0;
        window=SDL_CreateWindow("Wall inscription source",448,272,
                                SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
        if(!window||!(context=SDL_GL_CreateContext(window))||
           !dm1_modern_gl_create(&arrowGl,896,544))return 0;
        dm1_modern_backend_register(arrow_gpu_render,NULL);
    }
#endif
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    for(int p=0;p<2;p++) {
        M11_Dm1ViewportInscriptionDrawFrameReceipt inscription={0};
        unsigned opaque=0,mismatch=0;
        s->world.party.mapIndex=poses[p][0];s->world.party.mapX=poses[p][1];
        s->world.party.mapY=poses[p][2];s->world.party.direction=poses[p][3];
        M11_GameView_Draw(s,frame,320,200);
        M11_GameView_GetDm1ViewportInscriptionDrawFrameReceipt(&inscription);
        if(!inscription.valid||inscription.overflow||inscription.count!=1||
           !inscription.entries[0].materialAvailable||
           inscription.entries[0].textStringIndex!=poses[p][4]||
           !M11_GameView_CopyDm1ModernStaticOwnership(s,owner,sizeof(owner))||
           !M11_GameView_CopyDm1ModernWallOrnamentsRgba(s,rgba,sizeof(rgba),&opaque)||
           !opaque||!M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
        for(int y=0;y<136;y++)for(int x=0;x<224;x++) {
            size_t at=(size_t)y*224u+(size_t)x;
            if(rgba[at*4u+3u]&&memcmp(rgba+at*4u,
                palette[0x10u|(frame[(y+33)*320+x]&15u)],3u))return 0;
        }
        if(!M11_MainLoop_TestPresentDm1ModernScene(s,frame)||
           !M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u))return 0;
        for(int y=0;y<272;y++)for(int x=0;x<448;x++) {
            size_t at=(size_t)(y/2)*224u+(size_t)(x/2);
            mismatch+=(ids[(size_t)y*448u+x]==12u)!=(rgba[at*4u+3u]!=0);
        }
        fprintf(stderr,"WALL_INSCRIPTION map=%d text=%d opaque=%u mismatch=%u\n",
                poses[p][0],poses[p][4],opaque,mismatch);
        if(mismatch)return 0;
#ifdef FIRESTAFF_ARROW_GL
        if(context) {
            int calls=arrowGpuCalls,success=arrowGpuSuccess;
            if(!SDL_GL_MakeCurrent(window,context)||
               setenv("FIRESTAFF_DM1_MODERN_GPU","1",1)||
               !M11_MainLoop_TestPresentDm1ModernScene(s,frame)||
               !M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u)||
               unsetenv("FIRESTAFF_DM1_MODERN_GPU"))return 0;
            if(arrowGpuCalls!=calls) {
                if(arrowGpuCalls!=calls+1||arrowGpuSuccess!=success+1)return 0;
                mismatch=0;
                for(int y=0;y<272;y++)for(int x=0;x<448;x++) {
                    size_t at=(size_t)(y/2)*224u+(size_t)(x/2);
                    mismatch+=(ids[(size_t)y*448u+x]==12u)!=(rgba[at*4u+3u]!=0);
                }
                if(mismatch)return 0;
                gpuVerified++;
            }
        }
#endif
        /* Disabling native inscription capture must restore fail-closed
         * ownership for a newly drawn frame. */
        if(unsetenv("FIRESTAFF_DM1_MODERN_WALL_INSCRIPTIONS"))return 0;
        M11_GameView_Draw(s,frame,320,200);
        if(M11_GameView_CopyDm1ModernStaticOwnership(s,owner,sizeof(owner))||
           setenv("FIRESTAFF_DM1_MODERN_WALL_INSCRIPTIONS","1",1))return 0;
    }
#ifdef FIRESTAFF_ARROW_GL
    if(context) {
        dm1_modern_backend_register(NULL,NULL);
        dm1_modern_gl_destroy(&arrowGl);
        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow(window);
        fprintf(stderr,"WALL_INSCRIPTION_GPU verified=%d\n",gpuVerified);
        if(!gpuVerified)return 0;
    }
#endif
    return 1;
}

static int probe_wall_temporal_samples(const uint8_t *rgba)
{
    enum { W=448,H=272,N=W*H,P=224*136 };
    static uint8_t changed[P*4],base[P],current[P],prior[P];
    static float hdr[N*3],depth[N],normal[N*3],velocity[N*2],scratch[N*3];
    static float oldHdr[N*3],oldDepth[N],oldNormal[N*3];
    static uint16_t ids[N],oldIds[N];
    size_t dark=P,bright=P;
    unsigned low=256,high=0;
    for(size_t i=0;i<P;i++)if(rgba[i*4+3]){
        unsigned l=(54u*rgba[i*4]+183u*rgba[i*4+1]+19u*rgba[i*4+2]+128u)>>8;
        if(l<low&&i%224u>0&&i%224u<223){low=l;dark=i;}
        if(l>high){high=l;bright=i;}
    }
    if(dark==P||bright==P||high-low<=12u)return 0;
    memcpy(changed,rgba,sizeof(changed));
    memcpy(changed+dark*4u,rgba+bright*4u,3u);
    memset(base,128,sizeof(base));
    if(!dm1_modern_wall_temporal_detail(current,base,rgba)||
       !dm1_modern_wall_temporal_detail(prior,base,changed)||
       current[dark]!=low||prior[dark]!=high)return 0;
    Dm1ModernFrame f={W,H,hdr,depth,normal,velocity,ids};
    Dm1ModernTemporalHistory h={W,H,oldHdr,oldDepth,oldNormal,1,oldIds};
    size_t at=(dark/224u)*2u*W+(dark%224u)*2u;
    float result[2];
    for(int pass=0;pass<2;pass++){
        for(size_t i=0;i<N;i++){
            depth[i]=oldDepth[i]=1.0f;
            ids[i]=oldIds[i]=12u;
            normal[i*3]=oldNormal[i*3]=1.0f;
            normal[i*3+1]=normal[i*3+2]=0.0f;
            oldNormal[i*3+1]=oldNormal[i*3+2]=0.0f;
            velocity[i*2]=velocity[i*2+1]=0.0f;
            for(int c=0;c<3;c++){
                hdr[i*3+c]=(float)low/255.0f;
                oldHdr[i*3+c]=(float)high/255.0f;
            }
        }
        for(int c=0;c<3;c++){
            hdr[(at-1)*3u+c]=0.0f;
            hdr[(at+1)*3u+c]=1.0f;
        }
        h.valid=1;
        if(pass){
            if(!dm1_modern_temporal_resolve_source_ornaments(&f,&h,scratch,
                    0.8f,current,prior))return 0;
        }else if(!dm1_modern_temporal_resolve_source_detail(&f,&h,scratch,
                    0.8f,current,prior))return 0;
        result[pass]=fabsf(hdr[at*3u]-(float)low/255.0f);
        /* Restore the preceding source page for the second comparison. */
        if(!dm1_modern_wall_temporal_detail(prior,base,changed))return 0;
    }
    fprintf(stderr,"WALL_TEMPORAL_SOURCE luma=%u->%u history_error=%.6f->%.6f\n",
            high,low,result[0],result[1]);
    return result[0]>0.01f&&result[1]<0.0001f;
}

/* Use contrasting color sentinels on the authentic F0107 ownership
 * page. No viewport writes are permitted outside the ornament. */
static int probe_fitting_edges(M11_GameViewState *s,const uint8_t *owner,
                               const uint8_t *ornament,unsigned expected)
{
    enum { width=896, height=544, count=width*height };
    static uint16_t ids[count];
    static uint8_t pixels[count*4];
    static const uint8_t unknown[224*136]={0};
    int oldMode=s->presentationMode;
    for(int pass=0;pass<6;++pass){
        for(int i=0;i<count;++i){
            int at=(i/width/4)*224+(i%width)/4;
            int on=ornament[4*at+3]!=0;
            ids[i]=on?(pass==1?6u:12u):(pass==2?2u:0u);
            memset(pixels+4*i,on?80:0,3);
            pixels[4*i+3]=219;
        }
        s->presentationMode=pass==3?M12_PRESENTATION_V1_ORIGINAL:
            M12_PRESENTATION_V22_MODERN;
        if(pass==4)++s->world.gameTick;
        M11_GameView_ResolveDm1ModernWallFittingEdges(s,pass==5?unknown:owner,
                                                 ids,pixels,4);
        if(pass==4)--s->world.gameTick;
        s->presentationMode=oldMode;
        unsigned changed=0;
        for(int i=0;i<count;++i){
            int x=i%width,y=i/width,at=(y/4)*224+x/4;
            int on=ornament[4*at+3]!=0;
            int value=pixels[4*i];
            if(pixels[4*i+3]!=219||pixels[4*i+1]!=value||
               pixels[4*i+2]!=value)return 0;
            if(value==(on?80:0))continue;
            int dx=x%4<2?-1:1,dy=y%4<2?-224:224;
            if(pass||!on||x<4||x>=width-4||y<4||y>=height-4||
               owner[at+dx]!=1||owner[at+dy]!=1||owner[at+dx+dy]!=1||
               (x%4!=0&&x%4!=3&&y%4!=0&&y%4!=3)||
               (value!=10&&value!=40))return 0;
            ++changed;
        }
        if(changed!=(pass?0u:expected))return 0;
    }
    return 1;
}

static int probe_wall_ornaments(M11_GameViewState *s)
{
    static uint8_t rgba[224u*136u*4u], owner[224u*136u];
    static uint16_t ids[448u*272u];
    uint8_t palette[256][3];
    unsigned total=0;
    if(M11_Render_Init(640,400,M11_SCALE_2X)!=M11_RENDER_OK||
       setenv("FIRESTAFF_DM1_MODERN_3D","1",1)||
       setenv("FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP","1",1)||
       setenv("FIRESTAFF_DM1_MODERN_GENERAL_STATIC_OWNERSHIP","1",1)||
       setenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE","1",1)||
       setenv("FIRESTAFF_DM1_MODERN_WALL_ORNAMENTS","1",1))return 0;
    static const struct Fitting {
        int map,x,y;
        unsigned graphic,width,height;
        int left,top;
        unsigned opaque,relief,timber,edges;
    } fittings[]={
        {4,28,10,332,92,52,66,38,1618,414,721,444},
        {0,11, 6,268,28,28,98,36, 490,152,285, 24},
        {0, 9,12,272,28,26,98,37, 522,178,263, 39},
        {5,28,22,280,20,28,102,36,280,196,  0, 90},
        {1, 1,22,330,96,56,64,36,2323,2289,0,258},
        {3,24,29,334,88,55,68,36,2861,2861,0,342},
        {4,28,18,262,90,56,67,36,4984,4984,0,0}
    };
    int poses=4;
    if(!getenv("FIRESTAFF_DM1_WALL_LUMINANCE_PROBE")&&
       !getenv("FIRESTAFF_DM1_WALL_TEMPORAL_PROBE"))
        poses+=(int)(sizeof(fittings)/sizeof(fittings[0]));
    for(int pose=0;pose<poses;pose++) {
        unsigned opaque=0,mismatch=0;
        /* This controlled source pose has no closed door in the GPU view. */
        if(pose==3) {
            s->world.party.mapX=1;s->world.party.mapY=13;
            s->world.party.direction=3;
        }
        const struct Fitting *fit=pose>=4?&fittings[pose-4]:NULL;
        if(fit) {
            s->world.party.mapIndex=s->world.newPartyMapIndex=fit->map;
            s->world.party.mapX=fit->x;
            s->world.party.mapY=fit->y;
            s->world.party.direction=1;
        }
        M11_GameView_Draw(s,frame,320,200);
        if(fit) {
            /* Use the original fully lit map palette for the material check. */
            uint8_t palette6[256][3];
            if(!dm1_viewport_3d_build_pc34_indexed_palette_for_map(0,
                &s->world.dungeon->maps[s->world.party.mapIndex],palette6)||
                M11_Render_SetIndexedPaletteRgb6(palette6)!=M11_RENDER_OK)return 0;
        }
        if(!M11_GameView_CopyDm1ModernStaticOwnership(s,owner,sizeof(owner))||
           !M11_GameView_CopyDm1ModernWallOrnamentsRgba(s,rgba,sizeof(rgba),
                &opaque))return 0;
        if(fit) {
            static uint8_t bevel[224u*136u];
            unsigned graphic=fit->graphic;
            const M11_AssetSlot *slot=M11_AssetLoader_Load(&s->assetLoader,graphic);
            if(!slot||slot->width!=fit->width||slot->height!=fit->height||
               opaque!=fit->opaque||
               !M11_GameView_CopyDm1ModernWallBevel(s,bevel,sizeof(bevel)))return 0;
            unsigned raised=0,sloped=0,timber=0,water=0;
            for(int y=0;y<136;++y)for(int x=0;x<224;++x){
                int at=y*224+x;
                int sx=x-fit->left,sy=y-fit->top;
                int c=sx>=0&&sy>=0&&sx<slot->width&&sy<slot->height?
                    slot->pixels[sy*slot->width+sx]:10;
                int metal=c==1||c==2||c==13||c==15;
                int wood=sy>=6&&sy<=16&&(c==3||c==5||c==12);
                if(graphic==268u){
                    wood=c==3||c==5;
                    metal=(metal||c==12)&&sx<27&&(sy!=19||(sx>=12&&sx<=16));
                }else if(graphic==272u){
                    int screw=(sx==3||sx==4||sx==24||sx==25)&&
                        (sy==5||sy==6||sy==15||sy==16);
                    wood=c==3||c==5||c==8;
                    metal=c==0||(c==12&&screw)||(metal&&(c!=2||(sy!=3&&sy!=18)));
                }else if(graphic==280u){
                    wood=0;
                    /* Verify black iron against the original C10 holes,
                     * including the opening through the middle of the ring. */
                    if(c==0&&sx>0&&sx<19&&sy>0&&sy<27)
                        metal=rgba[4*(at-1)+3]&&rgba[4*(at+1)+3]&&
                              rgba[4*(at-224)+3]&&rgba[4*(at+224)+3];
                }
                if((rgba[4*at+3]!=0)!=(c!=10))return 0;
                unsigned b=bevel[at];
                if(graphic==262u||graphic==330u||graphic==334u){
                    if(graphic==262u&&c!=10){
                        unsigned right=(b-144u)%9u,up=(b-144u)/9u;
                        if((sy==16&&sx==7&&right<=4u)||
                           (sy==16&&sx==82&&right>=4u)||
                           (sx==45&&sy==3&&up>=4u)||
                           (sx==45&&sy==51&&up<=4u))return 0;
                    }
                    int basin=graphic==330u&&(c==4||c==14);
                    int strip=graphic==330u&&sx>=90;
                    if((b==255u)!=(c==10||strip)||(b==253u)!=basin||
                       (b!=255u&&!basin&&(b<144u||b>224u)))return 0;
                    water+=basin;
                    sloped+=b>=144u&&b<=224u&&b!=184u;
                }else{
                    if((b<144u)!=metal||(b==254u)!=wood)return 0;
                    sloped+=b<144u&&b!=0x44u;
                }
                timber+=b==254u;
                raised+=b<254u;
            }
            ++s->world.gameTick;
            int stale=M11_GameView_CopyDm1ModernWallBevel(s,bevel,sizeof(bevel));
            --s->world.gameTick;
            if(stale||raised!=fit->relief||!sloped||timber!=fit->timber||
               (graphic==330u&&water!=75u)||
               !probe_fitting_edges(s,owner,rgba,fit->edges))return 0;
            fprintf(stderr,"G%u relief=%u sloped=%u timber=%u water=%u\n",
                    graphic,raised,sloped,timber,water);
        }
        if(pose==3) {
            /* The source page must expire before another draw at a new pose. */
            s->world.party.direction=(s->world.party.direction+1)&3;
            int staleOwner=M11_GameView_CopyDm1ModernStaticOwnership(s,owner,sizeof(owner));
            int staleWall=M11_GameView_CopyDm1ModernWallOrnamentsRgba(
                s,rgba,sizeof(rgba),&opaque);
            s->world.party.direction=(s->world.party.direction+3)&3;
            ++s->world.gameTick;
            int staleTick=M11_GameView_CopyDm1ModernStaticOwnership(s,owner,sizeof(owner));
            --s->world.gameTick;
            if(staleOwner||staleWall||staleTick)return 0;
        }
        if(opaque) {
            if(getenv("FIRESTAFF_DM1_WALL_TEMPORAL_PROBE")&&
               !probe_wall_temporal_samples(rgba))return 0;
            if(!M11_Render_CopyIndexedPaletteRgb8(palette))return 0;
            for(int y=0;y<136;y++)for(int x=0;x<224;x++) {
                size_t at=(size_t)y*224u+x;
                if(rgba[at*4u+3u]) {
                    unsigned index=0x10u|(frame[(y+33)*320+x]&15u);
                    if(memcmp(rgba+at*4u,palette[index],3u)) {
                        fprintf(stderr,"WALL_SOURCE_COLOR mismatch=%d,%d source=%u frame=%u\n",
                                x,y,rgba[at*4u],index);
                        return 0;
                    }
                }
            }
            int mode=s->presentationMode;
            s->presentationMode=M12_PRESENTATION_V22_MODERN;
            int admitted=M11_MainLoop_TestPresentDm1ModernScene(s,frame)&&
                M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u);
            s->presentationMode=mode;
            if(!admitted)return 0;
            for(int y=0;y<272;y++)for(int x=0;x<448;x++) {
                size_t at=(size_t)(y/2)*224u+(size_t)(x/2);
                mismatch+=(ids[(size_t)y*448u+x]==12u)!=(rgba[at*4u+3u]!=0);
            }
            if(mismatch)return 0;
            if(getenv("FIRESTAFF_DM1_WALL_LUMINANCE_PROBE")){
                static uint8_t classic[640u*400u*4u];
                static uint16_t calibratedIds[448u*272u];
                unsigned long long error[2]={0};
                unsigned channels=0,changed=0;
                int width=0,height=0;
                if(unsetenv("FIRESTAFF_DM1_MODERN_WALL_SOURCE_LUMINANCE")||
                   setenv("FIRESTAFF_DM1_MODERN_TAA","0",1)||
                   setenv("FIRESTAFF_DM1_MODERN_EXPOSURE","0",1)||
                   !M11_Render_ExpandEpxIndexedRGBA(frame,320,200,classic,640*4))return 0;
                for(int pass=0;pass<2;pass++){
                    const uint8_t *presented;
                    if(pass){
                        if(setenv("FIRESTAFF_DM1_MODERN_WALL_SOURCE_LUMINANCE","1",1))return 0;
                        s->presentationMode=M12_PRESENTATION_V22_MODERN;
                        int rendered=M11_MainLoop_TestPresentDm1ModernScene(s,frame)&&
                            M11_MainLoop_TestCopyDm1ModernMaterialIds(calibratedIds,448u*272u);
                        s->presentationMode=mode;
                        if(!rendered)return 0;
                    }
                    presented=M11_Render_GetPresentedRGBA(&width,&height);
                    if(!presented||width!=1280||height!=800)return 0;
                    for(int y=0;y<272;y++)for(int x=0;x<448;x++){
                        size_t at=(size_t)y*448u+x;
                        if(pass)changed+=(calibratedIds[at]==12u)!=(ids[at]==12u);
                        if(ids[at]!=12u)continue;
                        size_t pixel=((size_t)(2*y+133)*1280u+(size_t)(2*x+1))*4u;
                        size_t original=((size_t)(y+66)*640u+(size_t)x)*4u;
                        for(int c=0;c<3;c++)
                            error[pass]+=(unsigned)abs((int)presented[pixel+c]-classic[original+c]);
                        if(!pass)channels+=3;
                    }
                }
                fprintf(stderr,"WALL_LUMINANCE_HOST pose=%d baseline=%.3f calibrated=%.3f "
                        "channels=%u mask_changes=%u\n",pose,
                    channels?(double)error[0]/channels:0,
                    channels?(double)error[1]/channels:0,channels,changed);
                unsetenv("FIRESTAFF_DM1_MODERN_WALL_SOURCE_LUMINANCE");
                if(!channels||changed||error[1]>=error[0])return 0;
                s->presentationMode=M12_PRESENTATION_V22_MODERN;
                int restored=M11_MainLoop_TestPresentDm1ModernScene(s,frame)&&
                    M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u);
                s->presentationMode=mode;
                if(!restored)return 0;
            }
#ifdef FIRESTAFF_ARROW_GL
            if(pose>=3&&getenv("FIRESTAFF_DM1_WALL_ORNAMENT_GPU_PROBE")) {
                static uint8_t cpuPresented[1280u*800u*4u];
                SDL_Window *window;
                SDL_GLContext context;
                int presentedW=0,presentedH=0;
                const uint8_t *presented=M11_Render_GetPresentedRGBA(
                    &presentedW,&presentedH);
                if(!presented||presentedW!=1280||presentedH!=800)return 0;
                memcpy(cpuPresented,presented,sizeof(cpuPresented));
                int calls=arrowGpuCalls,success=arrowGpuSuccess;
                if(!SDL_Init(SDL_INIT_VIDEO)||
                   !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
                   !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
                   !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                        SDL_GL_CONTEXT_PROFILE_CORE))return 0;
                window=SDL_CreateWindow("Wall ornament source",448,272,
                    SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
                if(!window||!(context=SDL_GL_CreateContext(window))||
                   !dm1_modern_gl_create(&arrowGl,896,544)||
                   !SDL_GL_MakeCurrent(window,context)||
                   setenv("FIRESTAFF_DM1_MODERN_GPU","1",1))return 0;
                dm1_modern_backend_register(arrow_gpu_render,NULL);
                s->presentationMode=M12_PRESENTATION_V22_MODERN;
                expectedReliefSamples=fit?fit->relief:0u;
                int gpu=M11_MainLoop_TestPresentDm1ModernScene(s,frame)&&
                    M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u);
                expectedReliefSamples=0;
                s->presentationMode=mode;
                fprintf(stderr,"WALL_GPU admitted=%d calls=%d->%d success=%d->%d\n",
                        gpu,calls,arrowGpuCalls,success,arrowGpuSuccess);
                if(!gpu||arrowGpuCalls!=calls+1||arrowGpuSuccess!=success+1)
                    return 0;
                presented=M11_Render_GetPresentedRGBA(&presentedW,&presentedH);
                if(!presented||presentedW!=1280||presentedH!=800)return 0;
                unsigned error=0,channels=0;
                for(int y=0;y<272;y++)for(int x=0;x<448;x++) {
                    size_t at=(size_t)(y/2)*224u+(size_t)(x/2);
                    mismatch+=(ids[(size_t)y*448u+x]==12u)!=(rgba[at*4u+3u]!=0);
                    if(rgba[at*4u+3u]) {
                        size_t screen=((size_t)(2*y+133)*1280u+(size_t)(2*x+1))*4u;
                        for(int c=0;c<3;c++) {
                            int delta=(int)presented[screen+c]-cpuPresented[screen+c];
                            error+=(unsigned)abs(delta);channels++;
                        }
                    }
                }
                fprintf(stderr,"WALL_GPU color_mae=%.3f mismatch=%u\n",
                        channels?(double)error/channels:0.0,mismatch);
                if(getenv("FIRESTAFF_DM1_WALL_LUMINANCE_PROBE")){
                    static uint8_t classic[640u*400u*4u];
                    unsigned long long gpuError[2]={0};
                    unsigned gpuChannels=0,gpuChanged=0;
                    if(!M11_Render_ExpandEpxIndexedRGBA(frame,320,200,classic,640*4))return 0;
                    dm1_modern_backend_register_materials(arrow_gpu_render,NULL);
                    dm1_modern_backend_register_present(arrow_gpu_present,NULL);
                    if(setenv("FIRESTAFF_DM1_MODERN_GPU_PRESENT","1",1))return 0;
                    for(int pass=0;pass<2;pass++){
                        if(pass&&setenv("FIRESTAFF_DM1_MODERN_WALL_SOURCE_LUMINANCE","1",1))return 0;
                        if(!SDL_GL_MakeCurrent(window,context))return 0;
                        int successes=arrowGpuSuccess;
                        s->presentationMode=M12_PRESENTATION_V22_MODERN;
                        int rendered=M11_MainLoop_TestPresentDm1ModernScene(s,frame)&&
                            M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u);
                        s->presentationMode=mode;
                        if(!rendered||arrowGpuSuccess!=successes+1)return 0;
                        presented=M11_Render_GetPresentedRGBA(&presentedW,&presentedH);
                        if(!presented||presentedW!=1280||presentedH!=800)return 0;
                        for(int y=0;y<272;y++)for(int x=0;x<448;x++){
                            size_t at=(size_t)(y/2)*224u+(size_t)(x/2);
                            size_t pixel=((size_t)(2*y+133)*1280u+(size_t)(2*x+1))*4u;
                            size_t original=((size_t)(y+66)*640u+(size_t)x)*4u;
                            gpuChanged+=(ids[(size_t)y*448u+x]==12u)!=(rgba[at*4u+3u]!=0);
                            if(!rgba[at*4u+3u])continue;
                            for(int c=0;c<3;c++)
                                gpuError[pass]+=(unsigned)abs((int)presented[pixel+c]-classic[original+c]);
                            if(!pass)gpuChannels+=3;
                        }
                    }
                    fprintf(stderr,"WALL_LUMINANCE_GPU baseline=%.3f calibrated=%.3f "
                            "channels=%u mask_changes=%u\n",
                        gpuChannels?(double)gpuError[0]/gpuChannels:0,
                        gpuChannels?(double)gpuError[1]/gpuChannels:0,gpuChannels,gpuChanged);
                    unsetenv("FIRESTAFF_DM1_MODERN_WALL_SOURCE_LUMINANCE");
                    unsetenv("FIRESTAFF_DM1_MODERN_GPU_PRESENT");
                    dm1_modern_backend_register_present(NULL,NULL);
                    dm1_modern_backend_register_materials(NULL,NULL);
                    if(!gpuChannels||gpuChanged||gpuError[1]>=gpuError[0])return 0;
                }
                dm1_modern_backend_register(NULL,NULL);
                dm1_modern_gl_destroy(&arrowGl);
                SDL_GL_DestroyContext(context);
                SDL_DestroyWindow(window);
                if(mismatch||!channels||error>=channels*8u||
                   unsetenv("FIRESTAFF_DM1_MODERN_GPU"))return 0;
            }
#endif
            total+=opaque;
        }
        fprintf(stderr,"WALL_ORNAMENT pose=%d opaque=%u mismatch=%u\n",
                pose,opaque,mismatch);
        if(pose<2) {
            if(M11_GameView_HandleInput(s,M12_MENU_INPUT_TURN_RIGHT)==
                    M11_GAME_INPUT_IGNORED)return 0;
            for(int tick=0;tick<5;tick++)(void)M11_GameView_AdvanceIdleTick(s);
        }
    }
    if(poses>4){
        /* Check G582 inside G262 against the separate F0115 alcove receipt. */
        static uint8_t bevel[224u*136u];
        unsigned opaque=0,covered=0;
        s->world.party.mapIndex=s->world.newPartyMapIndex=2;
        s->world.party.mapX=4;s->world.party.mapY=17;
        s->world.party.direction=1;
        M11_GameView_Draw(s,frame,320,200);
        if(!M11_GameView_CopyDm1ModernWallOrnamentsRgba(s,rgba,sizeof(rgba),&opaque)||
           !M11_GameView_CopyDm1ModernWallBevel(s,bevel,sizeof(bevel))||
           opaque!=4956u)return 0;
        M11_Dm1FloorItemHostPresentationReceipt r;
        M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&r);
        if(!r.valid||r.graphicsId!=582||r.transparentColor!=10||
           r.sourceMirrored||r.destinationX!=111||r.destinationY!=89||
           r.destinationW!=9||r.destinationH!=4)return 0;
        const M11_AssetSlot *item=M11_AssetLoader_Load(&s->assetLoader,582);
        if(!item||item->width!=9||item->height!=4)return 0;
        for(int y=36;y<92;++y)for(int x=68;x<157;++x){
            int at=y*224+x;
            int ix=x-r.destinationX,iy=y+33-r.destinationY;
            int on=ix>=0&&ix<9&&iy>=0&&iy<4&&item->pixels[9*iy+ix]!=10;
            if((rgba[4*at+3]==0)!=on||(bevel[at]==255u)!=on)return 0;
            covered+=on;
        }
        if(covered!=28u)return 0;
    }
    return total!=0;
}

static int probe_floor_receipt_occlusion(M11_GameViewState *s)
{
    static const int poses[3][3]={{1,16,3},{1,17,3},{2,17,3}};
    static uint16_t ids[448u*272u];
    int oldX=s->world.party.mapX,oldY=s->world.party.mapY;
    int oldD=s->world.party.direction,oldMode=s->presentationMode;
    if(s->world.party.mapIndex!=0)return 0;
    if(!modernRendererInitialized&&
       M11_Render_Init(640,400,M11_SCALE_2X)!=M11_RENDER_OK)return 0;
    modernRendererInitialized=1;
    if(setenv("FIRESTAFF_DM1_MODERN_3D","1",1)||
       setenv("FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP","1",1)||
       setenv("FIRESTAFF_DM1_MODERN_GENERAL_STATIC_OWNERSHIP","1",1)||
       setenv("FIRESTAFF_DM1_MODERN_FLOOR_RECEIPTS","1",1))return 0;
    for(int p=0;p<3;p++) {
        M11_Dm1FloorItemHostPresentationReceipt r;
        s->world.party.mapX=poses[p][0];s->world.party.mapY=poses[p][1];
        s->world.party.direction=poses[p][2];
        M11_GameView_Draw(s,frame,320,200);
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
        if(M11_GameView_GetDm1FloorItemDrawCount()!=1u||!r.valid||
           r.sourceThing!=0xe8f2u||r.graphicsId!=527)return 0;
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        int admitted=M11_MainLoop_TestPresentDm1ModernScene(s,frame);
        s->presentationMode=oldMode;
        fprintf(stderr,"FLOOR_RECEIPTS_OCCLUSION %d,%d,%d admitted=%d\n",
                poses[p][0],poses[p][1],poses[p][2],admitted);
        if(admitted!=(p==0))return 0;
        if(admitted) {
            unsigned pixels=0;
            if(!M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u))
                return 0;
            for(size_t at=0;at<448u*272u;at++)pixels+=ids[at]==13u;
            if(pixels!=516u)return 0;
        }
    }
    s->world.party.mapX=oldX;s->world.party.mapY=oldY;
    s->world.party.direction=oldD;s->presentationMode=oldMode;
    return !unsetenv("FIRESTAFF_DM1_MODERN_GENERAL_STATIC_OWNERSHIP")&&
           !unsetenv("FIRESTAFF_DM1_MODERN_FLOOR_RECEIPTS");
}

static int probe_general_floor_receipts(M11_GameViewState *s)
{
    /* Controlled camera poses only. All item identities, source blits and
     * dungeon records remain those of the running original PC34 world. */
    static const struct {
        int x,y,d;
        unsigned short thing;
        int graphic,rx,ry,w,h,pixels;
    } poses[] = {
        {1,10,0,0x280f,561,77,124,16,5,160},
        {1,11,0,0x280f,561,90,106,10,3,52},
        {2,9,3,0x280f,561,135,124,16,5,160},
        {2,30,2,0x2400,498,129,118,47,27,4568}
    };
    static uint16_t ids[448u*272u];
    static uint8_t expected[448u*272u], rgba[224u*136u*4u];
    int oldX=s->world.party.mapX,oldY=s->world.party.mapY;
    int oldD=s->world.party.direction,oldMode=s->presentationMode;
    if(!modernRendererInitialized&&
       M11_Render_Init(640,400,M11_SCALE_2X)!=M11_RENDER_OK)return 0;
    modernRendererInitialized=1;
    if(setenv("FIRESTAFF_DM1_MODERN_3D","1",1)||
       setenv("FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP","1",1)||
       setenv("FIRESTAFF_DM1_MODERN_GENERAL_STATIC_OWNERSHIP","1",1)||
       setenv("FIRESTAFF_DM1_MODERN_FLOOR_RECEIPTS","1",1))return 0;
    for(size_t p=0;p<sizeof(poses)/sizeof(poses[0]);p++) {
        M11_Dm1FloorItemHostPresentationReceipt r;
        unsigned w=0,h=0, mismatch=0,pixels=0;
        s->world.party.mapX=poses[p].x;s->world.party.mapY=poses[p].y;
        s->world.party.direction=poses[p].d;
        M11_GameView_Draw(s,frame,320,200);
        if(M11_GameView_GetDm1FloorItemDrawCount()!=1u||
           !M11_GameView_CopyDm1FloorItemDrawProjectedRgba(s,0,&r,rgba,
                sizeof(rgba),&w,&h)||r.sourceThing!=poses[p].thing||
           r.graphicsId!=poses[p].graphic||r.destinationX!=poses[p].rx||
           r.destinationY!=poses[p].ry||w!=(unsigned)poses[p].w||
           h!=(unsigned)poses[p].h)return 0;
        memset(expected,0,sizeof(expected));
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++) {
            if(!rgba[(y*w+x)*4u+3u])continue;
            for(int sy=0;sy<2;sy++)for(int sx=0;sx<2;sx++) {
                int px=(r.destinationX+(int)x)*2+sx;
                int py=(r.destinationY-33+(int)y)*2+sy;
                if(px<0||px>=448||py<0||py>=272)return 0;
                expected[py*448+px]=1;
            }
        }
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        int rendered=M11_MainLoop_TestPresentDm1ModernScene(s,frame)&&
            M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u);
        s->presentationMode=oldMode;
        if(!rendered)return 0;
        for(size_t at=0;at<448u*272u;at++) {
            pixels+=ids[at]==13u;
            mismatch+=expected[at]!=(ids[at]==13u);
        }
        fprintf(stderr,"FLOOR_RECEIPTS_POSE %d,%d,%d pixels=%u mismatch=%u\n",
                poses[p].x,poses[p].y,poses[p].d,pixels,mismatch);
        if(pixels!=(unsigned)poses[p].pixels||mismatch)return 0;
        if(getenv("FIRESTAFF_DM1_FLOOR_LUMINANCE_PROBE")){
            static uint8_t classic[640u*400u*4u];
            static uint16_t calibratedIds[448u*272u];
            unsigned long long error[2]={0};
            unsigned channels=0,changed=0;
            int width=0,height=0;
            if(unsetenv("FIRESTAFF_DM1_MODERN_SOURCE_SPRITE_LUMINANCE")||
               setenv("FIRESTAFF_DM1_MODERN_TAA","0",1)||
               setenv("FIRESTAFF_DM1_MODERN_EXPOSURE","0",1)||
               !M11_Render_ExpandEpxIndexedRGBA(frame,320,200,classic,640*4))return 0;
            for(int pass=0;pass<2;pass++){
                const uint8_t *presented;
                if(pass){
                    if(setenv("FIRESTAFF_DM1_MODERN_SOURCE_SPRITE_LUMINANCE","1",1))return 0;
                    s->presentationMode=M12_PRESENTATION_V22_MODERN;
                    rendered=M11_MainLoop_TestPresentDm1ModernScene(s,frame)&&
                        M11_MainLoop_TestCopyDm1ModernMaterialIds(calibratedIds,448u*272u);
                    s->presentationMode=oldMode;
                    if(!rendered)return 0;
                }
                presented=M11_Render_GetPresentedRGBA(&width,&height);
                if(!presented||width!=640||height!=400)return 0;
                for(int y=0;y<272;y++)for(int x=0;x<448;x++){
                    size_t at=(size_t)y*448u+x;
                    if(pass)changed+=(calibratedIds[at]==13u)!=(ids[at]==13u);
                    if(ids[at]!=13u)continue;
                    size_t pixel=((size_t)(y+66)*640u+x)*4u;
                    for(int c=0;c<3;c++)
                        error[pass]+=(unsigned)abs((int)presented[pixel+c]-classic[pixel+c]);
                    if(!pass)channels+=3;
                }
            }
            fprintf(stderr,"FLOOR_LUMINANCE_HOST pose=%zu baseline=%.3f calibrated=%.3f "
                    "channels=%u mask_changes=%u\n",p,
                channels?(double)error[0]/channels:0,
                channels?(double)error[1]/channels:0,channels,changed);
            unsetenv("FIRESTAFF_DM1_MODERN_SOURCE_SPRITE_LUMINANCE");
            if(!channels||changed||error[1]>=error[0])return 0;
        }
    }
    s->world.party.mapX=oldX;s->world.party.mapY=oldY;
    s->world.party.direction=oldD;s->presentationMode=oldMode;
    if(unsetenv("FIRESTAFF_DM1_MODERN_GENERAL_STATIC_OWNERSHIP")||
       unsetenv("FIRESTAFF_DM1_MODERN_FLOOR_RECEIPTS"))return 0;
    M11_GameView_Draw(s,frame,320,200);
    return 1;
}

static int approach(M11_GameViewState *s,int gx,int gy)
{
    static const int dx[4]={1,0,-1,0},dy[4]={0,1,0,-1};
    const struct DungeonMapDesc_Compat *map=&s->world.dungeon->maps[1];
    for(int d=0;d<4;d++) {
        int x=gx-dx[d],y=gy-dy[d];
        if(x<0||y<0||x>=map->width||y>=map->height)continue;
        unsigned char square=s->world.dungeon->tiles[1].squareData[x*map->height+y];
        if((square>>5)!=DUNGEON_ELEMENT_CORRIDOR)continue;
        unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,1,x,y);
        int blocked=0;
        for(int n=0;n<512&&t!=THING_NONE&&t!=THING_ENDOFLIST;n++) {
            blocked|=THING_GET_TYPE(t)==THING_TYPE_GROUP;
            t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t);
        }
        if(blocked)continue;
        /* Only the party approach pose is controlled. Source group, event,
         * item, champion and RNG state remain the actual running world. */
        s->world.party.mapX=x;s->world.party.mapY=y;s->world.party.direction=(d+1)&3;
        return 1;
    }
    return 0;
}
static int probe_floor_route_multi_projectile(M11_GameViewState *s)
{
    int daggerSlot=-1;
    for(int k=0;k<CHAMPION_SLOT_COUNT;k++)
        if((s->world.party.champions[0].inventory[k]&0x3fffu)==0x1416u)
            daggerSlot=k;
    fprintf(stderr,"FLOOR_MULTI_PRE tick=%u party=%d:%d,%d,%d hand=%04x daggerSlot=%d\n",
        (unsigned)s->world.gameTick,s->world.party.mapIndex,s->world.party.mapX,
        s->world.party.mapY,s->world.party.direction,
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),daggerSlot);
    /* Time stands still in the inventory (GAMELOOP.C); slot 13 is the first
     * backpack slot of CHAMPION.C's own order. */
    if(s->world.gameTick!=7u||s->world.party.mapIndex!=1||
       s->world.party.mapX!=7||s->world.party.mapY!=5||
       s->world.party.direction!=1||daggerSlot!=13||
       DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)!=0x9415u||
       !click(s,80,60))return 0;
    fprintf(stderr,"FLOOR_MULTI_FIRST tick=%u hand=%04x count=%d\n",
        (unsigned)s->world.gameTick,
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),
        s->world.projectiles.count);
    int box=M11_GameView_GetV1InventorySourceSlotBoxForChampionSlot(daggerSlot);
    int x=0,y=0,w=0,h=0;
    if(box<0||!M11_GameView_GetV1InventorySourceSlotBoxZone(box,&x,&y,&w,&h)||
       !click(s,54,14)||!click(s,x+w/2,33+y+h/2)||!click(s,54,14))
        return 0;
    fprintf(stderr,"FLOOR_MULTI_DAGGER tick=%u hand=%04x count=%d\n",
        (unsigned)s->world.gameTick,
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),
        s->world.projectiles.count);
    (void)M11_GameView_AdvanceIdleTick(s);
    int threw=click(s,80,60);
    fprintf(stderr,"FLOOR_MULTI_SECOND tick=%u threw=%d hand=%04x count=%d\n",
        (unsigned)s->world.gameTick,threw,
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s),
        s->world.projectiles.count);
    for(int slot=0;slot<PROJECTILE_LIST_CAPACITY;slot++)
        if(s->world.projectiles.entries[slot].reserved3)
            fprintf(stderr,"FLOOR_MULTI_LIVE slot=%d pos=%d:%d,%d cell=%d thing=%04x\n",
                slot,s->world.projectiles.entries[slot].mapIndex,
                s->world.projectiles.entries[slot].mapX,
                s->world.projectiles.entries[slot].mapY,
                s->world.projectiles.entries[slot].cell,
                (unsigned short)s->world.projectiles.entries[slot].reserved1);
    M11_GameView_Draw(s,frame,320,200);
    unsigned count=M11_GameView_GetDm1ProjectileDrawCount();
    unsigned lastDrawSequence=0;
    fprintf(stderr,"FLOOR_MULTI_SOURCE count=%u overflow=%d\n",count,
        M11_GameView_GetDm1ProjectileDrawOverflow());
    static uint8_t sourceMask[224u*136u];
    memset(sourceMask,0,sizeof(sourceMask));
    for(unsigned ordinal=0;ordinal<count;ordinal++) {
        static uint8_t rgba[224u*136u*4u];
        M11_Dm1ProjectileHostPresentationReceipt r={0};
        unsigned width=0,height=0,hash=2166136261u,opaque=0;
        int copied=M11_GameView_CopyDm1ProjectileDrawProjectedRgba(s,
            ordinal,&r,rgba,sizeof(rgba),&width,&height);
        if(copied)for(unsigned i=0;i<width*height*4u;i++)
            hash=(hash^rgba[i])*16777619u;
        if(copied)for(unsigned i=0;i<width*height;i++)
            opaque+=rgba[i*4u+3u]!=0;
        if(copied)for(unsigned yy=0;yy<height;yy++)for(unsigned xx=0;xx<width;xx++)
            if(rgba[((size_t)yy*width+xx)*4u+3u]) {
                int dx=r.destinationX+(int)xx;
                int dy=r.destinationY-33+(int)yy;
                if(dx>=0&&dx<224&&dy>=0&&dy<136)
                    sourceMask[(size_t)dy*224u+(size_t)dx]=1u;
            }
        fprintf(stderr,"FLOOR_MULTI_DRAW ordinal=%u copied=%d slot=%d gfx=%d rect=%d,%d %dx%d source=%d:%d,%d opaque=%u hash=%08x\n",
            ordinal,copied,r.sourceProjectileSlot,r.graphicsId,
            r.destinationX,r.destinationY,r.destinationW,r.destinationH,
            r.sourceMapIndex,r.sourceMapX,r.sourceMapY,opaque,hash);
        if(!copied||r.sourceProjectileSlot!=(int)ordinal||
           !r.drawSequence||r.drawSequence<=lastDrawSequence||
           r.sourceMapIndex!=1||r.sourceMapY!=5||
           r.sourceMapX!=(ordinal==0u?8:7)||
           r.graphicsId!=(ordinal==0u?455:458)||
           /* G0215[2] shrinks the farther Arrow; both end on row 47. */
           r.destinationX!=(ordinal==0u?76:56)||
           r.destinationY!=(ordinal==0u?74:70)||
           width!=(ordinal==0u?14u:20u)||height!=(ordinal==0u?7u:11u)||
           opaque!=(ordinal==0u?34u:85u)||
           hash!=(ordinal==0u?0xc1753a69u:0x14346414u))return 0;
        lastDrawSequence=r.drawSequence;
    }
    if(count!=2u||M11_GameView_GetDm1ProjectileDrawOverflow()||
       s->world.gameTick!=10u||s->world.projectiles.count!=2||
       s->world.projectiles.entries[0].reserved1!=0x9415u||
       s->world.projectiles.entries[1].reserved1!=0x9416u)return 0;
    if(!getenv("FIRESTAFF_DM1_MULTIPROJECTILE_HOST_PROBE"))return 1;
    static uint16_t ids[448u*272u];
    static uint8_t classicExpanded[640u*400u*4u];
    if(!ensure_modern_renderer(s)||
       !M11_Render_ExpandEpxIndexedRGBA(frame,320,200,
           classicExpanded,640*4))return 0;
    int oldMode=s->presentationMode;
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    int admitted=M11_MainLoop_TestPresentDm1ModernScene(s,frame);
    s->presentationMode=oldMode;
    fprintf(stderr,"FLOOR_MULTI_HOST admitted=%d\n",admitted);
    if(!admitted||!M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u))
        return 0;
    unsigned int sourceOpaque=0,modernOpaque=0,mismatch=0;
    for(int yy=0;yy<272;yy++)for(int xx=0;xx<448;xx++) {
        int want=sourceMask[(size_t)(yy/2)*224u+(size_t)(xx/2)]!=0;
        int have=ids[(size_t)yy*448u+(size_t)xx]==15u;
        sourceOpaque+=want;modernOpaque+=have;mismatch+=want!=have;
    }
    int width=0,height=0;
    const uint8_t *presented=M11_Render_GetPresentedRGBA(&width,&height);
    unsigned outside=0;
    if(!presented||width!=640||height!=400)return 0;
    for(int yy=0;yy<400;yy++)for(int xx=0;xx<640;xx++)
        if(xx>=448||yy<66||yy>=338) {
            size_t at=((size_t)yy*640u+xx)*4u;
            outside+=memcmp(presented+at,classicExpanded+at,4u)!=0;
        }
    fprintf(stderr,"FLOOR_MULTI_MASK source=%u modern=%u mismatch=%u outside=%u\n",
        sourceOpaque,modernOpaque,mismatch,outside);
    if(sourceOpaque!=modernOpaque||mismatch||outside)return 0;
#ifdef FIRESTAFF_ARROW_GL
    if(getenv("FIRESTAFF_DM1_MULTIPROJECTILE_GPU_PROBE")) {
        static uint16_t gpuIds[448u*272u];
        unsigned int ownerMismatch=0,gpuOpaque=0,gpuMismatch=0,gpuOutside=0;
        int callsBefore=arrowGpuCalls,successBefore=arrowGpuSuccess;
        if(!SDL_Init(SDL_INIT_VIDEO)||
           !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
           !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
           !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                SDL_GL_CONTEXT_PROFILE_CORE))return 0;
        SDL_Window *window=SDL_CreateWindow("Two projectiles",448,272,
            SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
        if(!window)return 0;
        SDL_GLContext context=SDL_GL_CreateContext(window);
        if(!context||!dm1_modern_gl_create(&arrowGl,448,272))return 0;
        dm1_modern_backend_register(arrow_gpu_render,NULL);
        if(setenv("FIRESTAFF_DM1_MODERN_GPU","1",1)!=0)return 0;
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        int gpuAdmitted=M11_MainLoop_TestPresentDm1ModernScene(s,frame)&&
            M11_MainLoop_TestCopyDm1ModernMaterialIds(gpuIds,448u*272u);
        s->presentationMode=oldMode;
        int gpuW=0,gpuH=0;
        const uint8_t *gpuPresented=M11_Render_GetPresentedRGBA(&gpuW,&gpuH);
        if(gpuAdmitted)for(int yy=0;yy<272;yy++)for(int xx=0;xx<448;xx++) {
            size_t at=(size_t)yy*448u+(size_t)xx;
            int want=sourceMask[(size_t)(yy/2)*224u+(size_t)(xx/2)]!=0;
            int have=gpuIds[at]==15u;
            gpuOpaque+=have;gpuMismatch+=want!=have;
            if((ids[at]==15u||ids[at]==6u||ids[at]==13u||
                gpuIds[at]==15u||gpuIds[at]==6u||gpuIds[at]==13u)&&
                ids[at]!=gpuIds[at])++ownerMismatch;
        }
        if(gpuPresented&&gpuW==640&&gpuH==400)
            for(int yy=0;yy<400;yy++)for(int xx=0;xx<640;xx++)
                if(xx>=448||yy<66||yy>=338) {
                    size_t at=((size_t)yy*640u+xx)*4u;
                    gpuOutside+=memcmp(gpuPresented+at,
                        classicExpanded+at,4u)!=0;
                }
        fprintf(stderr,"FLOOR_MULTI_GPU admitted=%d calls=%d success=%d source=%u modern=%u mismatch=%u owner_mismatch=%u outside=%u\n",
            gpuAdmitted,arrowGpuCalls-callsBefore,arrowGpuSuccess-successBefore,
            sourceOpaque,gpuOpaque,gpuMismatch,ownerMismatch,gpuOutside);
        dm1_modern_backend_register(NULL,NULL);
        dm1_modern_gl_destroy(&arrowGl);
        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow(window);
        if(unsetenv("FIRESTAFF_DM1_MODERN_GPU")!=0||!gpuAdmitted||
           arrowGpuCalls!=callsBefore+1||arrowGpuSuccess!=successBefore+1||
           gpuOpaque!=sourceOpaque||gpuMismatch||ownerMismatch||gpuOutside)
            return 0;
    }
#endif
    return 1;
}
static int move_events(M11_GameViewState *s,int index)
{
    int n=0;
    for(int i=0;i<s->world.timeline.count;i++) {
        const struct TimelineEvent_Compat *e=&s->world.timeline.events[i];
        n+=e->kind==TIMELINE_EVENT_PROJECTILE_MOVE&&e->aux0==index;
    }
    return n;
}
static int probe_multicreature_modern(M11_GameViewState *s)
{
    static unsigned char rgba[224u*136u*4u], mask[224u*136u];
    static uint16_t ids[448u*272u],cpuIds[448u*272u];
    const int meshMode=getenv("FIRESTAFF_DM1_MONSTER_MESH_PROBE")!=NULL;
    unsigned int expected=0,actual=0,mismatch=0;
    if(meshMode && (setenv("FIRESTAFF_DM1_MODERN_CREATURE_MESH","1",1) ||
       setenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE","1",1) ||
       setenv("FIRESTAFF_DM1_MODERN_WALL_ORNAMENTS","1",1)))return 0;
    if(!s||setenv("FIRESTAFF_DM1_MODERN_3D","1",1)||
       setenv("FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP","1",1)||
       setenv("FIRESTAFF_DM1_MODERN_GENERAL_STATIC_OWNERSHIP","1",1)||
       setenv("FIRESTAFF_DM1_MODERN_CREATURE_DRAWS","1",1))return 0;
    /* F0003 admits the original map1 groups. Only the diagnostic camera is
     * moved; F0115 still chooses every bitmap from live C04 state. */
    s->world.party.mapIndex=1;s->world.party.mapX=7;
    s->world.party.mapY=5;s->world.party.direction=1;
    s->world.newPartyMapIndex=1;
    if(M11_GameView_AdvanceIdleTick(s)==M11_GAME_INPUT_IGNORED||
       s->world.partyMapIndex!=1||!ensure_modern_renderer(s))return 0;
    s->world.party.mapX=2;s->world.party.mapY=19;
    s->world.party.direction=3;
    M11_GameView_Draw(s,frame,320,200);
    if(M11_GameView_GetDm1CreatureDrawOverflow()||
       M11_GameView_GetDm1CreatureDrawCount()!=2u)return 0;
    memset(mask,0,sizeof(mask));
    for(unsigned int ordinal=0;ordinal<2u;ordinal++) {
        M11_Dm1CreatureHostPresentationReceipt draw={0};
        unsigned int width=0,height=0;
        if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba(
               s,ordinal,&draw,rgba,sizeof(rgba),&width,&height)||
           !draw.valid||draw.groupThing!=0x1009u||
           draw.creatureOrdinal!=(int)ordinal||draw.sourceMapIndex!=1||
           draw.sourceMapX!=1||draw.sourceMapY!=19||
           draw.destinationX!=(ordinal?109:51)||draw.destinationY!=57||
           width!=64u||height!=82u)return 0;
        for(unsigned int y=0;y<height;y++)for(unsigned int x=0;x<width;x++)
            if(rgba[((size_t)y*width+x)*4u+3u])
                mask[(size_t)(draw.destinationY-33+(int)y)*224u+
                     (size_t)(draw.destinationX+(int)x)]=1u;
    }
    s->presentationMode=M12_PRESENTATION_V22_MODERN;
    if(!M11_MainLoop_TestPresentDm1ModernScene(s,frame)||
       !M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u))return 0;
    for(int y=0;y<272;y++)for(int x=0;x<448;x++) {
        int want=mask[(size_t)(y/2)*224u+(size_t)(x/2)]!=0;
        int have=ids[(size_t)y*448u+(size_t)x]==6u;
        expected+=want;actual+=have;mismatch+=want!=have;
    }
    fprintf(stderr,"MULTICREATURE_CPU expected=%u actual=%u mismatch=%u\n",
            expected,actual,mismatch);
    if(meshMode) {
        memcpy(cpuIds,ids,sizeof(ids));
        if(expected!=13080u||actual<100u||mismatch==0u)return 0;
    } else if(expected!=13080u||actual!=expected||mismatch)return 0;
#ifdef FIRESTAFF_ARROW_GL
    if(!SDL_Init(SDL_INIT_VIDEO)||
       !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
       !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
       !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                            SDL_GL_CONTEXT_PROFILE_CORE))return 0;
    SDL_Window *window=SDL_CreateWindow("Multi-creature source",448,272,
        SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if(!window)return 0;
    SDL_GLContext context=SDL_GL_CreateContext(window);
    if(!context||!dm1_modern_gl_create(&arrowGl,448,272))return 0;
    dm1_modern_backend_register(arrow_gpu_render,NULL);
    if(setenv("FIRESTAFF_DM1_MODERN_GPU","1",1)||
       !SDL_GL_MakeCurrent(window,context))return 0;
    int calls=arrowGpuCalls,success=arrowGpuSuccess;
    int admitted=M11_MainLoop_TestPresentDm1ModernScene(s,frame)&&
        M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u);
    unsigned int gpuMismatch=0;
    unsigned int gpuCoverage=0,cpuCoverage=0;
    if(admitted)for(int y=0;y<272;y++)for(int x=0;x<448;x++) {
        size_t at=(size_t)y*448u+(size_t)x;
        if(meshMode) {
            gpuCoverage+=ids[at]==6u;cpuCoverage+=cpuIds[at]==6u;
            gpuMismatch+=(ids[at]==6u)!=(cpuIds[at]==6u);
        } else gpuMismatch+=(ids[at]==6u)!=
            (mask[(size_t)(y/2)*224u+(size_t)(x/2)]!=0);
    }
    if(meshMode)fprintf(stderr,"MONSTER_MESH_CPU_GPU cpu=%u gpu=%u edge_difference=%u\n",
                        cpuCoverage,gpuCoverage,gpuMismatch);
    fprintf(stderr,"MULTICREATURE_GPU admitted=%d calls=%d->%d success=%d->%d mismatch=%u\n",
            admitted,calls,arrowGpuCalls,success,arrowGpuSuccess,gpuMismatch);
    dm1_modern_backend_register(NULL,NULL);
    dm1_modern_gl_destroy(&arrowGl);
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    if(!admitted||arrowGpuCalls!=calls+1||
       arrowGpuSuccess!=success+1||
       (meshMode ? (!gpuCoverage||gpuMismatch>cpuCoverage/5u) : gpuMismatch!=0u))return 0;
    (void)unsetenv("FIRESTAFF_DM1_MODERN_GPU");
#endif
    if(meshMode) {
        static float motion[448u*272u*2u];
        float totalMotion=0.0f;
        /* Two ticks cross at least one quantized gait phase boundary. The
         * same C04 members remain visible at the unchanged camera pose. */
        for(int tick=0;tick<2;tick++) {
            ++s->world.gameTick;
            M11_GameView_Draw(s,frame,320,200);
            if(!M11_MainLoop_TestPresentDm1ModernScene(s,frame)||
               !M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u)||
               !M11_MainLoop_TestCopyDm1ModernVelocity(motion,448u*272u*2u))
                return 0;
            for(size_t i=0;i<448u*272u;i++)
                if(ids[i]==6u) {
                    if(!isfinite(motion[i*2u])||!isfinite(motion[i*2u+1u]))
                        return 0;
                    totalMotion+=hypotf(motion[i*2u],motion[i*2u+1u]);
                }
        }
        fprintf(stderr,"MONSTER_MESH_SOURCE_MOTION total=%f\n",totalMotion);
        if(totalMotion<20.0f)return 0;
    }
    /* A farther five-creature view also sees a corridor sensor. Its missing
     * source ornament stays an explicit Classic fallback. */
    s->world.party.mapX=0;s->world.party.mapY=19;
    s->world.party.direction=1;
    M11_GameView_Draw(s,frame,320,200);
    M11_Dm1WallSensorDrawFrameReceipt sensors={0};
    M11_GameView_GetDm1WallSensorDrawFrameReceipt(&sensors);
    if(!sensors.valid||sensors.overflow||sensors.mapIndex!=1||
       sensors.partyX!=0||sensors.partyY!=19||sensors.direction!=1)
        return 0;
    for(int i=0;i<sensors.count;i++)
        if(sensors.entries[i].sensorThing==0x0c20u)return 0;
    fprintf(stderr,"FIVE_CREATURE_SENSOR source_draws=%d guarded_thing_writes=0\n",
            sensors.count);
    if(meshMode) {
        int ok=M11_MainLoop_TestPresentDm1ModernScene(s,frame) &&
            M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u);
        unsigned coverage=0;
        if(ok)for(size_t i=0;i<448u*272u;i++) {
            coverage+=ids[i]==6u;
            cpuIds[i]=ids[i];
        }
        fprintf(stderr,"FIVE_MONSTER_MESH CPU admitted=%d coverage=%u\n",ok,coverage);
        if(M11_GameView_GetDm1CreatureDrawCount()!=5u||!ok||coverage<100u)return 0;
#ifdef FIRESTAFF_ARROW_GL
        SDL_Window *window=SDL_CreateWindow("Five creature mesh",448,272,
            SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
        if(!window)return 0;
        SDL_GLContext context=SDL_GL_CreateContext(window);
        if(!context||!dm1_modern_gl_create(&arrowGl,448,272))return 0;
        dm1_modern_backend_register(arrow_gpu_render,NULL);
        if(setenv("FIRESTAFF_DM1_MODERN_GPU","1",1))return 0;
        int calls=arrowGpuCalls,success=arrowGpuSuccess;
        ok=M11_MainLoop_TestPresentDm1ModernScene(s,frame)&&
            M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u);
        unsigned gpu=0,difference=0;
        if(ok)for(size_t i=0;i<448u*272u;i++){
            gpu+=ids[i]==6u;difference+=(ids[i]==6u)!=(cpuIds[i]==6u);
        }
        fprintf(stderr,"FIVE_MONSTER_MESH GPU admitted=%d coverage=%u difference=%u calls=%d success=%d\n",
            ok,gpu,difference,arrowGpuCalls-calls,arrowGpuSuccess-success);
        dm1_modern_backend_register(NULL,NULL);
        dm1_modern_gl_destroy(&arrowGl);
        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow(window);
        /* The closed door at (5,15) still requires the guarded CPU
         * presenter. If GPU admission becomes available, verify it too. */
        if(!ok||!gpu||difference>coverage/5u||
           !((arrowGpuCalls==calls&&arrowGpuSuccess==success)||
             (arrowGpuCalls==calls+1&&arrowGpuSuccess==success+1)))return 0;
#endif
        return 1;
    }
    return M11_GameView_GetDm1CreatureDrawCount()==5u&&
        !M11_MainLoop_TestPresentDm1ModernScene(s,frame);
}

/* Co-visible source cutouts can share a frame with ornaments when their
 * opaque source pixels are disjoint. Both rendered masks remain authoritative. */
static int probe_wall_dynamic(M11_GameViewState *s)
{
    static const int poses[3][3]={{1,2,3},{1,3,0},{11,2,2}};
    static uint8_t wall[224u*136u*4u], sprite[224u*136u*4u];
    static uint8_t dynamicMask[224u*136u];
    static uint16_t ids[448u*272u];
    const int gpuFloor=getenv("FIRESTAFF_DM1_WALL_DYNAMIC_GPU_PROBE") &&
        strcmp(getenv("FIRESTAFF_DM1_WALL_DYNAMIC_GPU_PROBE"),"floor")==0;
    if(!ensure_modern_renderer(s))return 0;
    for(int pose=0;pose<3;pose++) {
        const int index=gpuFloor?(pose==0?2:pose==2?0:1):pose;
        const int creature=index==2;
        unsigned wallCount=0, dynamicCount=0;
        s->world.party.mapX=poses[index][0];s->world.party.mapY=poses[index][1];
        s->world.party.direction=poses[index][2];
        s->presentationMode=getenv("FIRESTAFF_DM1_WALL_DYNAMIC_DEFAULT_PROBE") ?
            M12_PRESENTATION_V22_MODERN : M12_PRESENTATION_V1_ORIGINAL;
        M11_GameView_Draw(s,frame,320,200);
        if(!M11_GameView_CopyDm1ModernWallOrnamentsRgba(s,wall,sizeof(wall),&wallCount)||
           !wallCount)return 0;
        memset(dynamicMask,0,sizeof(dynamicMask));
        unsigned count=creature?M11_GameView_GetDm1CreatureDrawCount():
            M11_GameView_GetDm1FloorItemDrawCount();
        if(!count)return 0;
        for(unsigned i=0;i<count;i++) {
            unsigned w=0,h=0;int x=0,y=0;
            if(creature) {
                M11_Dm1CreatureHostPresentationReceipt r={0};
                if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba(
                    s,i,&r,sprite,sizeof(sprite),&w,&h))return 0;
                x=r.destinationX;y=r.destinationY;
            } else {
                M11_Dm1FloorItemHostPresentationReceipt r={0};
                if(!M11_GameView_CopyDm1FloorItemDrawProjectedRgba(
                    s,i,&r,sprite,sizeof(sprite),&w,&h))return 0;
                x=r.destinationX;y=r.destinationY;
            }
            if(x<0||x>=224||y<33||y>=169||w>224u-(unsigned)x||h>169u-(unsigned)y)return 0;
            for(unsigned row=0;row<h;row++)for(unsigned col=0;col<w;col++) {
                if(!sprite[((size_t)row*w+col)*4u+3u])continue;
                size_t at=(size_t)(y-33+(int)row)*224u+(unsigned)x+col;
                if(wall[at*4u+3u])return 0;
                if(!dynamicMask[at])++dynamicCount;
                dynamicMask[at]=1;
            }
        }
        if(!dynamicCount)return 0;
        s->presentationMode=M12_PRESENTATION_V22_MODERN;
        int admitted=M11_MainLoop_TestPresentDm1ModernScene(s,frame)&&
            M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u);
        s->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
        if(!admitted)return 0;
        unsigned mismatch=0;
        for(int y=0;y<272;y++)for(int x=0;x<448;x++) {
            size_t at=(size_t)(y/2)*224u+(unsigned)x/2u;
            uint16_t id=ids[(size_t)y*448u+(unsigned)x];
            mismatch+=(id==12u)!=(wall[at*4u+3u]!=0);
            mismatch+=(id==(creature?6u:13u))!=(dynamicMask[at]!=0);
        }
        fprintf(stderr,"WALL_DYNAMIC pose=%d wall=%u dynamic=%u mismatch=%u\n",
            pose,wallCount,dynamicCount,mismatch);
        if(mismatch)return 0;
#ifdef FIRESTAFF_ARROW_GL
        const char *gpuProbe=getenv("FIRESTAFF_DM1_WALL_DYNAMIC_GPU_PROBE");
        if(gpuProbe&&(pose==2||strcmp(gpuProbe,"all")==0)) {
            SDL_Window *window;SDL_GLContext context;
            if(!SDL_Init(SDL_INIT_VIDEO)||
               !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
               !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
               !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))return 0;
            window=SDL_CreateWindow("Wall dynamic source",448,272,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
            if(!window||!(context=SDL_GL_CreateContext(window))||
               !dm1_modern_gl_create(&arrowGl,448,272)||!SDL_GL_MakeCurrent(window,context)||
               setenv("FIRESTAFF_DM1_MODERN_GPU","1",1))return 0;
            dm1_modern_backend_register(arrow_gpu_render,NULL);
            int calls=arrowGpuCalls,success=arrowGpuSuccess;
            s->presentationMode=M12_PRESENTATION_V22_MODERN;
            int gpu=M11_MainLoop_TestPresentDm1ModernScene(s,frame);
            if(!M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u))return 0;
            s->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
            mismatch=0;
            for(int y=0;y<272;y++)for(int x=0;x<448;x++) {
                size_t at=(size_t)(y/2)*224u+(unsigned)x/2u;
                uint16_t id=ids[(size_t)y*448u+(unsigned)x];
                if((id==12u)!=(wall[at*4u+3u]!=0)) {
                    if(mismatch<12)fprintf(stderr,"WALL_GPU_DIFF %d,%d id=%u want=%u\n",
                        x,y,id,wall[at*4u+3u]!=0);
                    ++mismatch;
                }
                mismatch+=(id==(creature?6u:13u))!=(dynamicMask[at]!=0);
            }
            fprintf(stderr,"WALL_DYNAMIC_GPU admitted=%d calls=%d->%d success=%d->%d mismatch=%u\n",
                gpu,calls,arrowGpuCalls,success,arrowGpuSuccess,mismatch);
            if(!gpu||arrowGpuCalls!=calls+1||arrowGpuSuccess!=success+1||mismatch)
                return 0;
            if(strcmp(gpuProbe,"retry")==0) {
                calls=arrowGpuCalls;
                success=arrowGpuSuccess;
                arrowGpuCorruptWall=1;
                if(!SDL_GL_MakeCurrent(window,context))return 0;
                s->presentationMode=M12_PRESENTATION_V22_MODERN;
                int retried=M11_MainLoop_TestPresentDm1ModernScene(s,frame);
                s->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
                arrowGpuCorruptWall=0;
                fprintf(stderr,"WALL_DYNAMIC_GPU_RETRY admitted=%d corruptions=%d calls=%d->%d success=%d->%d\n",
                    retried,arrowGpuCorruptions,calls,arrowGpuCalls,success,arrowGpuSuccess);
                if(!retried||arrowGpuCorruptions!=1||arrowGpuCalls!=calls+1||
                   arrowGpuSuccess!=success+1||
                   !M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u))
                    return 0;
                for(int y=0;y<272;y++)for(int x=0;x<448;x++) {
                    size_t at=(size_t)(y/2)*224u+(unsigned)x/2u;
                    uint16_t id=ids[(size_t)y*448u+(unsigned)x];
                    if((id==12u)!=(wall[at*4u+3u]!=0)||
                       (id==(creature?6u:13u))!=(dynamicMask[at]!=0))
                        return 0;
                }
                fprintf(stderr,"WALL_DYNAMIC_GPU_RETRY verified=1\n");
            }
            if(strcmp(gpuProbe,"temporal")==0) {
                int presents=arrowPresentCalls,cuts=arrowPresentCuts;
                int contacts=arrowPresentContacts;
                dm1_modern_backend_register_present(arrow_gpu_present,NULL);
                if(setenv("FIRESTAFF_DM1_MODERN_GPU_PRESENT","1",1))return 0;
                s->presentationMode=M12_PRESENTATION_V22_MODERN;
                if(!SDL_GL_MakeCurrent(window,context))return 0;
                int noTaa=M11_MainLoop_TestPresentDm1ModernScene(s,frame);
                if(!noTaa||arrowPresentCalls!=presents+1||
                   arrowPresentContacts!=contacts+1)return 0;
                presents=arrowPresentCalls;cuts=arrowPresentCuts;
                contacts=arrowPresentContacts;
                if(setenv("FIRESTAFF_DM1_MODERN_TAA","1",1))return 0;
                if(!SDL_GL_MakeCurrent(window,context))return 0;
                int first=M11_MainLoop_TestPresentDm1ModernScene(s,frame);
                if(!SDL_GL_MakeCurrent(window,context))return 0;
                int second=M11_MainLoop_TestPresentDm1ModernScene(s,frame);
                arrowPresentFail=1;
                if(!SDL_GL_MakeCurrent(window,context))return 0;
                int fallback=M11_MainLoop_TestPresentDm1ModernScene(s,frame);
                arrowPresentFail=0;
                if(!SDL_GL_MakeCurrent(window,context))return 0;
                int resumed=M11_MainLoop_TestPresentDm1ModernScene(s,frame);
                s->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
                dm1_modern_backend_register_present(NULL,NULL);
                fprintf(stderr,"WALL_TEMPORAL first=%d second=%d fallback=%d resumed=%d presents=%d cuts=%d\n",
                    first,second,fallback,resumed,arrowPresentCalls-presents,arrowPresentCuts-cuts);
                if(unsetenv("FIRESTAFF_DM1_MODERN_GPU_PRESENT")||
                   unsetenv("FIRESTAFF_DM1_MODERN_TAA")||
                   !first||!second||!fallback||!resumed||
                   arrowPresentCalls!=presents+4||arrowPresentCuts!=cuts+2||
                   arrowPresentContacts!=contacts+4)return 0;
            }
            dm1_modern_backend_register(NULL,NULL);dm1_modern_gl_destroy(&arrowGl);
            SDL_GL_DestroyContext(context);SDL_DestroyWindow(window);
            if(unsetenv("FIRESTAFF_DM1_MODERN_GPU"))return 0;
        }
#endif
    }
    return 1;
}

int main(void)
{
    /* These checks compare HUD bytes with the EPX expansion.
     * test_m11_dm1_modern_hud_real covers the smoothed HUD. */
    if (setenv("FIRESTAFF_MODERN_HUD_SMOOTH", "0", 1) != 0) return 1;
    const char *archive=getenv("FIRESTAFF_DM1_PC34_ARCHIVE");struct stat st;
    if(!archive||stat(archive,&st)){puts("SKIP authentic PC34 archive missing");return 77;}
    static M11_GameViewState s;int result=1,index=-1,gx,gy;
    M11_GameView_Init(&s);
    REQUIRE(M11_GameView_StartDm1(&s,archive)&&!strcmp(s.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e"),
            "hash-pinned original PC34 installation");
    REQUIRE(!strcmp(s.sourceId,"dm1")&&s.sourceKind==M11_GAME_SOURCE_BUILTIN_CATALOG&&
            s.world.dungeon->loaded&&s.world.dungeon->tilesLoaded&&s.world.things->loaded,
            "registered DM1 source kind and genuinely admitted original dungeon banks");
#ifdef FIRESTAFF_ARROW_GL
    if(getenv("FIRESTAFF_DM1_FAR_DOOR_PROBE")) {
        static unsigned char baseline[320u*200u],without[320u*200u],restored[320u*200u];
        static uint16_t cpuIds[448u*272u],gpuIds[448u*272u];
        struct DungeonDatState_Compat *d=s.world.dungeon;
        struct DungeonThings_Compat *t=s.world.things;
        static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
        unsigned tested=0,presented=0,fallback=0,nearChecked=0,gpuMaps=0;
        int hallDoorPresented=0;
        int lastNearMap=-1,lastNearX=-1,lastNearY=-1;
        REQUIRE(ensure_modern_renderer(&s)&&SDL_Init(SDL_INIT_VIDEO)&&
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)&&
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)&&
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE),
            "far door GPU setup");
        SDL_Window *window=SDL_CreateWindow("Far door source",448,272,
            SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
        REQUIRE(window,"far door window");
        SDL_GLContext context=SDL_GL_CreateContext(window);
        REQUIRE(context&&dm1_modern_gl_create(&arrowGl,448,272),"far door GL context");
        dm1_modern_backend_register(arrow_gpu_render,NULL);
        dm1_modern_backend_register_materials(arrow_gpu_render,NULL);
        dm1_modern_backend_register_present(arrow_gpu_present,NULL);
        REQUIRE(setenv("FIRESTAFF_DM1_MODERN_3D","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_GENERAL_STATIC_OWNERSHIP","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_WALL_ORNAMENTS","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_WALL_INSCRIPTIONS","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_FLOOR_RECEIPTS","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_CREATURE_DRAWS","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_PROJECTILE_DRAWS","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_GPU_PRESENT","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_TAA","0",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_EXPOSURE","0",1)==0,
            "far door source settings");
        for(int map=0;map<2;map++) {
            const struct DungeonMapDesc_Compat *m=&d->maps[map];
            for(int x=0;x<m->width;x++)for(int y=0;y<m->height;y++){
                unsigned char *square=&d->tiles[map].squareData[x*m->height+y];
                if((*square>>5)!=DUNGEON_ELEMENT_DOOR||(*square&7u)!=4u)continue;
                unsigned short door=F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,map,x,y);
                if(THING_GET_TYPE(door)!=THING_TYPE_DOOR||
                    F0512_DUNGEON_GetThingNext_Compat(t,door)!=THING_ENDOFLIST)continue;
                for(int dir=0;dir<4;dir++)for(int distance=4;distance<=5;distance++)
                    for(int side=-1;side<=1;side++){
                        int px=x-distance*dx[dir]+side*dy[dir];
                        int py=y-distance*dy[dir]-side*dx[dir];
                        if(px<0||py<0||px>=m->width||py>=m->height||
                           (d->tiles[map].squareData[px*m->height+py]>>5)!=DUNGEON_ELEMENT_CORRIDOR)
                            continue;
                        s.world.party.mapIndex=map;s.world.newPartyMapIndex=map;
                        s.world.party.mapX=px;s.world.party.mapY=py;s.world.party.direction=dir;
                        M11_GameView_Draw(&s,baseline,320,200);
                        unsigned char saved=*square;*square=0x30u;
                        M11_GameView_Draw(&s,without,320,200);*square=saved;
                        M11_GameView_Draw(&s,restored,320,200);
                        REQUIRE(!memcmp(baseline,without,sizeof(baseline))&&
                            !memcmp(baseline,restored,sizeof(baseline)),
                            "far source door has no viewport pixels");
                        int oldMode=s.presentationMode;
                        s.presentationMode=M12_PRESENTATION_V22_MODERN;
                        int cpu=M11_MainLoop_TestPresentDm1ModernScene(&s,restored);
                        if(cpu) {
                            REQUIRE(M11_MainLoop_TestCopyDm1ModernMaterialIds(cpuIds,448u*272u)&&
                                SDL_GL_MakeCurrent(window,context)&&
                                setenv("FIRESTAFF_DM1_MODERN_GPU","1",1)==0,
                                "far door CPU baseline");
                            int pc=arrowPresentSuccess;
                            int gpu=M11_MainLoop_TestPresentDm1ModernScene(&s,restored)&&
                                M11_MainLoop_TestCopyDm1ModernMaterialIds(gpuIds,448u*272u);
                            REQUIRE(gpu,"far door GPU or fallback");
                            unsigned mismatch=0;
                            for(size_t at=0;at<448u*272u;at++)mismatch+=cpuIds[at]!=gpuIds[at];
                            REQUIRE(!mismatch,"far door CPU/GPU material IDs");
                            if(arrowPresentSuccess>pc) {
                                ++presented;gpuMaps|=1u<<map;
                                if(map==0&&x==5&&y==9&&px==6&&py==14&&dir==0)
                                    hallDoorPresented=1;
                                if(presented==1) {
                                    int priorCalls=arrowGpuCalls;
                                    REQUIRE(unsetenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE")==0,
                                        "far door disable source surface");
                                    (void)M11_MainLoop_TestPresentDm1ModernScene(&s,restored);
                                    REQUIRE(arrowGpuCalls==priorCalls&&
                                        setenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE","1",1)==0,
                                        "far door without source ownership fails closed");
                                    unsigned di=THING_GET_INDEX(door);
                                    REQUIRE(t->rawThingData[THING_TYPE_DOOR]&&di<(unsigned)t->doorCount,
                                        "far door raw record");
                                    unsigned char *raw=t->rawThingData[THING_TYPE_DOOR]+
                                        di*s_thingDataByteCount[THING_TYPE_DOOR];
                                    unsigned char a=raw[0],b=raw[1];
                                    raw[0]=0x1f;raw[1]=0x08; /* Existing PC34 text Thing. */
                                    M11_GameView_Draw(&s,restored,320,200);
                                    REQUIRE(SDL_GL_MakeCurrent(window,context),"far door control context");
                                    (void)M11_MainLoop_TestPresentDm1ModernScene(&s,restored);
                                    raw[0]=a;raw[1]=b;
                                    REQUIRE(arrowGpuCalls==priorCalls,
                                        "far door with co-located Thing fails closed");
                                    M11_GameView_Draw(&s,restored,320,200);
                                }
                            } else ++fallback;
                            REQUIRE(unsetenv("FIRESTAFF_DM1_MODERN_GPU")==0,
                                "far door GPU restore");
                        }
                        s.presentationMode=oldMode;
                        if(cpu&&nearChecked<5&&(((*square&8u)!=0)!=((dir&1)!=0))&&
                            (map!=lastNearMap||x!=lastNearX||y!=lastNearY)) {
                            for(int near=1;near<=3;near++) {
                                int nx=x-near*dx[dir],ny=y-near*dy[dir];
                                if(nx<0||ny<0||nx>=m->width||ny>=m->height||
                                   (d->tiles[map].squareData[nx*m->height+ny]>>5)!=
                                       DUNGEON_ELEMENT_CORRIDOR)continue;
                                s.world.party.mapX=nx;s.world.party.mapY=ny;s.world.party.direction=dir;
                                M11_GameView_Draw(&s,restored,320,200);
                                REQUIRE(SDL_GL_MakeCurrent(window,context)&&
                                    setenv("FIRESTAFF_DM1_MODERN_GPU","1",1)==0,
                                    "near door control setup");
                                int priorCalls=arrowGpuCalls;
                                s.presentationMode=M12_PRESENTATION_V22_MODERN;
                                (void)M11_MainLoop_TestPresentDm1ModernScene(&s,restored);
                                s.presentationMode=oldMode;
                                fprintf(stderr,"NEAR_CONTROL map=%d door=%d,%d pose=%d,%d,%d raw=%02x calls=%d\n",
                                    map,x,y,nx,ny,dir,*square,arrowGpuCalls-priorCalls);
                                REQUIRE(arrowGpuCalls==priorCalls&&
                                    unsetenv("FIRESTAFF_DM1_MODERN_GPU")==0,
                                    "near door remains GPU guarded");
                                ++nearChecked;
                                lastNearMap=map;lastNearX=x;lastNearY=y;
                                break;
                            }
                        }
                        ++tested;
                        fprintf(stderr,"FAR_DOOR map=%d door=%d,%d pose=%d,%d,%d depth=%d side=%d admitted=%d\n",
                            map,x,y,px,py,dir,distance,side,cpu);
                        if(tested>=60)goto far_done;
                    }
            }
        }
far_done:
        fprintf(stderr,"FAR_DOOR_SUMMARY tested=%u gpu=%u fallback=%u near=%u maps=%u hall=%d\n",
            tested,presented,fallback,nearChecked,gpuMaps,hallDoorPresented);
        REQUIRE(tested>=6&&presented>=3&&nearChecked>=3&&gpuMaps==3u&&hallDoorPresented,
            "far door multi-pose coverage");
        dm1_modern_backend_register_present(NULL,NULL);
        dm1_modern_backend_register_materials(NULL,NULL);
        dm1_modern_backend_register(NULL,NULL);
        dm1_modern_gl_destroy(&arrowGl);
        SDL_GL_DestroyContext(context);SDL_DestroyWindow(window);
        result=0;goto done;
    }
#endif
    if(getenv("FIRESTAFF_DM1_STATIC_VISIBILITY_PROBE")){
        static unsigned char baseline[320u*200u],without[320u*200u],restored[320u*200u];
        struct DungeonDatState_Compat *d=s.world.dungeon;
        struct DungeonThings_Compat *t=s.world.things;
        unsigned tested=0,admitted=0,visible=0,wallItems=0,wallFrames=0;
#ifdef FIRESTAFF_ARROW_GL
        int gpuProbe=getenv("FIRESTAFF_DM1_STATIC_VISIBILITY_GPU_PROBE")!=NULL;
        int gpuFrames=0,gpuFallbacks=0,failureChecked=0;
        SDL_Window *window=NULL;
        SDL_GLContext context=NULL;
        static uint16_t cpuIds[448u*272u],gpuIds[448u*272u];
        static uint8_t cpuRgba[640u*400u*4u];
#endif
        static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
        REQUIRE(ensure_modern_renderer(&s)&&
            setenv("FIRESTAFF_DM1_MODERN_3D","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_GENERAL_STATIC_OWNERSHIP","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_WALL_ORNAMENTS","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_WALL_INSCRIPTIONS","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_SOURCE_LUMINANCE","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_FLOOR_RECEIPTS","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_CREATURE_DRAWS","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_PROJECTILE_DRAWS","1",1)==0,
            "corridor text probe setup");
#ifdef FIRESTAFF_ARROW_GL
        if(gpuProbe) {
            REQUIRE(SDL_Init(SDL_INIT_VIDEO)&&
                SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)&&
                SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)&&
                SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE),
                "visibility GPU attributes");
            window=SDL_CreateWindow("Source visibility",448,272,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
            REQUIRE(window&&(context=SDL_GL_CreateContext(window))&&
                dm1_modern_gl_create(&arrowGl,448,272),"visibility GPU context");
            dm1_modern_backend_register(arrow_gpu_render,NULL);
            dm1_modern_backend_register_materials(arrow_gpu_render,NULL);
            dm1_modern_backend_register_present(arrow_gpu_present,NULL);
            REQUIRE(setenv("FIRESTAFF_DM1_MODERN_TAA","0",1)==0&&
                setenv("FIRESTAFF_DM1_MODERN_EXPOSURE","0",1)==0&&
                setenv("FIRESTAFF_DM1_MODERN_GPU_PRESENT","1",1)==0,
                "visibility GPU settings");
        }
#endif
        for(int map=0;map<2;map++){
            const struct DungeonMapDesc_Compat *m=&d->maps[map];
            for(int x=0;x<m->width;x++)for(int y=0;y<m->height;y++){
                if((d->tiles[map].squareData[x*m->height+y]>>5)!=
                    DUNGEON_ELEMENT_CORRIDOR)continue;
                unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,map,x,y);
                unsigned short prev=THING_NONE;
                for(int guard=0;guard<64&&thing!=THING_NONE&&thing!=THING_ENDOFLIST;guard++){
                    unsigned short next=F0512_DUNGEON_GetThingNext_Compat(t,thing);
                    if(THING_GET_TYPE(thing)==THING_TYPE_TEXTSTRING&&next==THING_ENDOFLIST){
                        int dir=-1,px=0,py=0;
                        for(int k=0;k<4;k++){
                            int a=x-dx[k],b=y-dy[k];
                            if(a>=0&&b>=0&&a<m->width&&b<m->height&&
                               (d->tiles[map].squareData[a*m->height+b]>>5)==
                                   DUNGEON_ELEMENT_CORRIDOR){dir=k;px=a;py=b;break;}
                        }
                        if(dir<0)break;
                        s.world.party.mapIndex=map;s.world.newPartyMapIndex=map;
                        s.world.party.mapX=px;s.world.party.mapY=py;
                        s.world.party.direction=dir;
                        M11_GameView_Draw(&s,baseline,320,200);
                        unsigned char *ptr=NULL,save[2]={0};
                        int listIndex=-1;
                        if(prev==THING_NONE){
                            listIndex=F0510_DUNGEON_GetSquareFirstThingIndex_Compat(d,map,x,y);
                            REQUIRE(listIndex>=0&&listIndex<t->squareFirstThingCount,
                                "corridor text list index");
                            t->squareFirstThings[listIndex]=next;
                        }else{
                            int type=THING_GET_TYPE(prev),idx=THING_GET_INDEX(prev);
                            REQUIRE(t->rawThingData[type]&&idx<t->thingCounts[type],
                                "corridor text predecessor");
                            ptr=t->rawThingData[type]+idx*s_thingDataByteCount[type];
                            save[0]=ptr[0];save[1]=ptr[1];
                            ptr[0]=(unsigned char)next;ptr[1]=(unsigned char)(next>>8);
                        }
                        M11_GameView_Draw(&s,without,320,200);
                        if(ptr){ptr[0]=save[0];ptr[1]=save[1];}
                        else t->squareFirstThings[listIndex]=thing;
                        M11_GameView_Draw(&s,restored,320,200);
                        unsigned diff=0,restoreDiff=0;
                        for(size_t n=0;n<sizeof(baseline);n++){
                            diff+=baseline[n]!=without[n];restoreDiff+=baseline[n]!=restored[n];
                        }
                        REQUIRE(!diff&&!restoreDiff,"corridor text has no final viewport pixels");
                        visible+=t->textStrings[THING_GET_INDEX(thing)].visible!=0;
                        int oldMode=s.presentationMode;
                        s.presentationMode=M12_PRESENTATION_V22_MODERN;
                        int ok=M11_MainLoop_TestPresentDm1ModernScene(&s,restored);
                        s.presentationMode=oldMode;
                        admitted+=ok!=0;++tested;
#ifdef FIRESTAFF_ARROW_GL
                        if(gpuProbe&&ok) {
                            int w=0,h=0;
                            const uint8_t *rgba=M11_Render_GetPresentedRGBA(&w,&h);
                            REQUIRE(rgba&&w==640&&h==400&&
                                M11_MainLoop_TestCopyDm1ModernMaterialIds(cpuIds,448u*272u),
                                "visibility CPU baseline");
                            memcpy(cpuRgba,rgba,sizeof(cpuRgba));
                            REQUIRE(SDL_GL_MakeCurrent(window,context)&&
                                setenv("FIRESTAFF_DM1_MODERN_GPU","1",1)==0,
                                "visibility GPU current");
                            int calls=arrowGpuCalls,presents=arrowPresentSuccess;
                            s.presentationMode=M12_PRESENTATION_V22_MODERN;
                            int gpuOk=M11_MainLoop_TestPresentDm1ModernScene(&s,restored)&&
                                M11_MainLoop_TestCopyDm1ModernMaterialIds(gpuIds,448u*272u);
                            s.presentationMode=oldMode;
                            REQUIRE(gpuOk,"visibility GPU or CPU fallback admission");
                            unsigned mismatches=0;
                            for(size_t at=0;at<448u*272u;at++) {
                                unsigned a=cpuIds[at],b=gpuIds[at];
                                if(a==6u||a==12u||a==13u||a==15u||
                                   b==6u||b==12u||b==13u||b==15u)
                                    mismatches+=a!=b;
                            }
                            REQUIRE(!mismatches,"visibility dynamic and ornament ownership");
                            int presented=arrowPresentSuccess>presents;
                            gpuFrames+=presented;
                            gpuFallbacks+=!presented;
                            rgba=M11_Render_GetPresentedRGBA(&w,&h);
                            REQUIRE(rgba&&w==640&&h==400,"visibility GPU output");
                            unsigned hudDiff=0,allIds=0;
                            unsigned long long rgbError=0;
                            for(size_t at=0;at<448u*272u;at++)allIds+=cpuIds[at]!=gpuIds[at];
                            for(int yy=0;yy<400;yy++)for(int xx=0;xx<640;xx++){
                                size_t at=((size_t)yy*640u+xx)*4u;
                                if(xx>=448||yy<66||yy>=338)
                                    hudDiff+=memcmp(rgba+at,cpuRgba+at,4u)!=0;
                                else for(int c=0;c<3;c++)
                                    rgbError+=(unsigned)abs((int)rgba[at+c]-(int)cpuRgba[at+c]);
                            }
                            REQUIRE(!hudDiff&&!allIds,"visibility GPU preserves HUD and material IDs");
                            if(!presented)
                                REQUIRE(!memcmp(rgba,cpuRgba,sizeof(cpuRgba)),
                                    "visibility automatic fallback matches CPU");
                            fprintf(stderr,"STATIC_GPU pose=%d,%d,%d calls=%d presented=%d owners_diff=%u all_ids_diff=%u hud_diff=%u rgb_mae=%.3f\n",
                                px,py,dir,arrowGpuCalls-calls,presented,mismatches,allIds,hudDiff,
                                (double)rgbError/(448u*272u*3u));
                            if(presented&&!failureChecked) {
                                for(int failure=0;failure<2;failure++) {
                                    REQUIRE(SDL_GL_MakeCurrent(window,context),"visibility retry context");
                                    arrowGpuFail=failure==0;arrowPresentFail=failure==1;
                                    int prior=arrowPresentSuccess,priorCalls=arrowGpuCalls;
                                    int priorPresentCalls=arrowPresentCalls;
                                    s.presentationMode=M12_PRESENTATION_V22_MODERN;
                                    int fallback=M11_MainLoop_TestPresentDm1ModernScene(&s,restored);
                                    s.presentationMode=oldMode;
                                    arrowGpuFail=arrowPresentFail=0;
                                    rgba=M11_Render_GetPresentedRGBA(&w,&h);
                                    REQUIRE(fallback&&arrowPresentSuccess==prior&&
                                        arrowGpuCalls==priorCalls+1&&
                                        arrowPresentCalls==priorPresentCalls+(failure==1)&&rgba&&
                                        w==640&&h==400&&!memcmp(rgba,cpuRgba,sizeof(cpuRgba)),
                                        "visibility failed GPU returns exact CPU frame");
                                }
                                REQUIRE(setenv("FIRESTAFF_DM1_MODERN_TAA","1",1)==0,
                                    "visibility temporal settings");
                                for(int step=0;step<2;step++) {
                                    REQUIRE(SDL_GL_MakeCurrent(window,context),"visibility temporal context");
                                    int prior=arrowPresentTemporals,priorCuts=arrowPresentCuts;
                                    s.presentationMode=M12_PRESENTATION_V22_MODERN;
                                    int temporal=M11_MainLoop_TestPresentDm1ModernScene(&s,restored);
                                    s.presentationMode=oldMode;
                                    REQUIRE(temporal&&arrowPresentTemporals==prior+1&&
                                        arrowPresentCuts==priorCuts+(step==0),
                                        "visibility temporal resolve and history reset");
                                }
                                REQUIRE(setenv("FIRESTAFF_DM1_MODERN_TAA","0",1)==0,
                                    "visibility temporal restore");
                                failureChecked=1;
                            }
                            REQUIRE(unsetenv("FIRESTAFF_DM1_MODERN_GPU")==0,
                                "visibility CPU restore");
                        }
#endif
                        if(ok) {
                            if(admitted==1) {
                                REQUIRE(unsetenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE")==0,
                                    "disable source surface for visibility rejection");
                                s.presentationMode=M12_PRESENTATION_V22_MODERN;
                                int rejected=!M11_MainLoop_TestPresentDm1ModernScene(&s,restored);
                                s.presentationMode=oldMode;
                                REQUIRE(setenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE","1",1)==0&&rejected,
                                    "visibility exemptions require source surface");
                            }
                            unsigned frameItems=0;
                            for(int wx=0;wx<m->width;wx++)for(int wy=0;wy<m->height;wy++){
                                int dxp=wx-px,dyp=wy-py;
                                int forward=dxp*dx[dir]+dyp*dy[dir];
                                int side=dxp*-dy[dir]+dyp*dx[dir];
                                if(forward<=0||forward>5||abs(side)>forward+1||
                                   (d->tiles[map].squareData[wx*m->height+wy]>>5)!=
                                       DUNGEON_ELEMENT_WALL)continue;
                                unsigned short current=F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,map,wx,wy);
                                unsigned short prior=THING_NONE;
                                for(int guard=0;guard<64&&current!=THING_NONE&&current!=THING_ENDOFLIST;guard++){
                                    unsigned short after=F0512_DUNGEON_GetThingNext_Compat(t,current);
                                    int type=THING_GET_TYPE(current);
                                    if(type>=THING_TYPE_WEAPON&&type<=THING_TYPE_JUNK){
                                        unsigned char *link=NULL, savedLink[2]={0};
                                        int wi=-1;
                                        if(prior==THING_NONE){
                                            wi=F0510_DUNGEON_GetSquareFirstThingIndex_Compat(d,map,wx,wy);
                                            REQUIRE(wi>=0&&wi<t->squareFirstThingCount,
                                                "wall item list index");
                                            t->squareFirstThings[wi]=after;
                                        }else{
                                            int pt=THING_GET_TYPE(prior),pi=THING_GET_INDEX(prior);
                                            REQUIRE(t->rawThingData[pt]&&pi<t->thingCounts[pt],
                                                "wall item predecessor");
                                            link=t->rawThingData[pt]+pi*s_thingDataByteCount[pt];
                                            savedLink[0]=link[0];savedLink[1]=link[1];
                                            link[0]=(unsigned char)after;link[1]=(unsigned char)(after>>8);
                                        }
                                        M11_GameView_Draw(&s,without,320,200);
                                        if(link){link[0]=savedLink[0];link[1]=savedLink[1];}
                                        else t->squareFirstThings[wi]=current;
                                        M11_GameView_Draw(&s,baseline,320,200);
                                        REQUIRE(!memcmp(restored,without,sizeof(restored))&&
                                            !memcmp(restored,baseline,sizeof(restored)),
                                            "admitted wall item has no source pixels");
                                        ++wallItems;++frameItems;
                                    }
                                    prior=current;current=after;
                                }
                            }
                            wallFrames+=frameItems!=0;
                        }
                        fprintf(stderr,"STATIC_VISIBILITY map=%d cell=%d,%d pose=%d,%d,%d visible=%u admitted=%d\n",
                            map,x,y,px,py,dir,t->textStrings[THING_GET_INDEX(thing)].visible,ok);
                    }
                    prev=thing;thing=next;
                }
            }
        }
#ifdef FIRESTAFF_ARROW_GL
        if(gpuProbe) {
            fprintf(stderr,"STATIC_GPU_SUMMARY presented=%d fallback=%d failure_checked=%d\n",
                gpuFrames,gpuFallbacks,failureChecked);
            REQUIRE(gpuFrames>=3&&failureChecked,"visibility GPU coverage");
            dm1_modern_backend_register_present(NULL,NULL);
            dm1_modern_backend_register_materials(NULL,NULL);
            dm1_modern_backend_register(NULL,NULL);
            dm1_modern_gl_destroy(&arrowGl);
            SDL_GL_DestroyContext(context);SDL_DestroyWindow(window);
        }
#endif
        fprintf(stderr,"STATIC_VISIBILITY_SUMMARY tested=%u visible=%u admitted=%u wall_items=%u wall_frames=%u\n",
            tested,visible,admitted,wallItems,wallFrames);
        REQUIRE(tested>=3&&admitted>=3&&wallItems>=3&&wallFrames>=2,"corridor text multi-pose coverage");
        result=0;goto done;
    }
    if(getenv("FIRESTAFF_DM1_D1_SENSOR_VISIBILITY_PROBE")){
        static unsigned char baseline[320u*200u],without[320u*200u],restored[320u*200u];
        struct DungeonDatState_Compat *d=s.world.dungeon;
        struct DungeonThings_Compat *t=s.world.things;
        s.world.party.mapIndex=0;s.world.party.mapX=6;s.world.party.mapY=9;
        s.world.party.direction=3;s.world.newPartyMapIndex=0;
        (void)M11_GameView_AdvanceIdleTick(&s);
        /* F0110 D1 state 3 is the reviewed partially open panel. */
        s.world.dungeon->tiles[0].squareData[5*s.world.dungeon->maps[0].height+9]=0x93u;
        M11_GameView_Draw(&s,baseline,320,200);
        M11_Dm1WallSensorDrawFrameReceipt r={0};
        M11_GameView_GetDm1WallSensorDrawFrameReceipt(&r);
        REQUIRE(r.valid&&!r.overflow,"D1 sensor receipt complete");
        const struct DungeonMapDesc_Compat *m=&d->maps[0];
        unsigned tested=0;
        for(int x=1;x<6;x++)for(int z=2;z<17&&z<m->height;z++){
            int forward=6-x,side=z-9;
            if(abs(side)>forward+1)continue;
            unsigned char square=d->tiles[0].squareData[x*m->height+z];
            unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,0,x,z);
            unsigned short previous=THING_NONE;
            for(int link=0;link<64&&thing!=THING_NONE&&thing!=THING_ENDOFLIST;link++){
                unsigned short next=F0512_DUNGEON_GetThingNext_Compat(t,thing);
                int owned=0;
                for(int k=0;k<r.count;k++)owned|=r.entries[k].mapX==x&&
                    r.entries[k].mapY==z&&r.entries[k].sensorThing==thing;
                if(THING_GET_TYPE(thing)==THING_TYPE_SENSOR&&!owned){
                    unsigned char *ptr;
                    if(previous==THING_NONE){
                        int idx=F0510_DUNGEON_GetSquareFirstThingIndex_Compat(d,0,x,z);
                        REQUIRE(idx>=0&&idx<t->squareFirstThingCount,"D1 square list index");
                        t->squareFirstThings[idx]=next;
                        M11_GameView_Draw(&s,without,320,200);
                        t->squareFirstThings[idx]=thing;
                    }else{
                        int type=THING_GET_TYPE(previous),index=THING_GET_INDEX(previous);
                        REQUIRE(type>=0&&type<DUNGEON_THING_TYPE_COUNT&&
                            index<t->thingCounts[type]&&t->rawThingData[type],
                            "D1 previous source record");
                        ptr=t->rawThingData[type]+index*s_thingDataByteCount[type];
                        unsigned char a=ptr[0],b=ptr[1];
                        ptr[0]=(unsigned char)next;ptr[1]=(unsigned char)(next>>8);
                        M11_GameView_Draw(&s,without,320,200);
                        ptr[0]=a;ptr[1]=b;
                    }
                    M11_GameView_Draw(&s,restored,320,200);
                    unsigned diff=0,restoreDiff=0;
                    for(unsigned i=0;i<sizeof(baseline);i++){
                        diff+=baseline[i]!=without[i];restoreDiff+=baseline[i]!=restored[i];
                    }
                    fprintf(stderr,"D1_SENSOR x=%d z=%d thing=%04x prev=%04x next=%04x removed_diff=%u restored_diff=%u\n",
                        x,z,thing,previous,next,diff,restoreDiff);
                    REQUIRE(!diff&&!restoreDiff,"D1 source sensor has no final pixels");
                    ++tested;
                }
                previous=thing;thing=next;
            }
        }
        /* Remove the three unowned sensors together, preserving the
         * original source chain and restoring it before checking results. */
        int idx=F0510_DUNGEON_GetSquareFirstThingIndex_Compat(d,0,1,4);
        unsigned short head=F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,0,1,3);
        unsigned short a=F0512_DUNGEON_GetThingNext_Compat(t,head);
        unsigned short b=F0512_DUNGEON_GetThingNext_Compat(t,a);
        unsigned short tail=F0512_DUNGEON_GetThingNext_Compat(t,b);
        for(int k=0;k<3;k++){unsigned short thing=(unsigned short[]){0x0e14u,0x0e12u,0x0c40u}[k]; int type=THING_GET_TYPE(thing); const unsigned char *p=t->rawThingData[type]+THING_GET_INDEX(thing)*s_thingDataByteCount[type]; fprintf(stderr,"D1_RAW %04x",thing);for(int j=0;j<s_thingDataByteCount[type];j++)fprintf(stderr," %02x",p[j]);fprintf(stderr,"\n");}
        REQUIRE(head==0x0441u&&a==0x0e14u&&b==0x0e12u&&
            idx>=0&&idx<t->squareFirstThingCount&&t->squareFirstThings[idx]==0x0c40u,
            "D1 combined source chain matches");
        unsigned char *raw=t->rawThingData[THING_GET_TYPE(head)]+
            THING_GET_INDEX(head)*s_thingDataByteCount[THING_GET_TYPE(head)];
        unsigned char saved[2]={raw[0],raw[1]};
        raw[0]=(unsigned char)tail;raw[1]=(unsigned char)(tail>>8);
        unsigned short other=t->squareFirstThings[idx];
        unsigned short text=F0512_DUNGEON_GetThingNext_Compat(t,other);
        REQUIRE(text==0x081fu,"D1 source corridor text identity");
        unsigned char *textRaw=t->rawThingData[THING_GET_TYPE(text)]+
            THING_GET_INDEX(text)*s_thingDataByteCount[THING_GET_TYPE(text)];
        fprintf(stderr,"D1_TEXT raw=%02x,%02x,%02x,%02x next=%04x\n",
            textRaw[0],textRaw[1],textRaw[2],textRaw[3],
            F0512_DUNGEON_GetThingNext_Compat(t,text));
        t->squareFirstThings[idx]=F0512_DUNGEON_GetThingNext_Compat(t,text);
        unsigned char *jointDoor=&d->tiles[0].squareData[1*m->height+14];
        unsigned char jointSquare=*jointDoor;
        *jointDoor=0x30u;
        M11_GameView_Draw(&s,without,320,200);
        *jointDoor=jointSquare;
        raw[0]=saved[0];raw[1]=saved[1];t->squareFirstThings[idx]=other;
        M11_GameView_Draw(&s,restored,320,200);
        unsigned combined=0,restoredDiff=0;
        for(unsigned i=0;i<sizeof(baseline);i++){
            combined+=baseline[i]!=without[i];restoredDiff+=baseline[i]!=restored[i];
        }
        fprintf(stderr,"D1_SENSOR combined=%u restored=%u squares=%02x,%02x,%02x\n",
            combined,restoredDiff,d->tiles[0].squareData[1*m->height+3],
            d->tiles[0].squareData[1*m->height+4],d->tiles[0].squareData[1*m->height+3]);
        REQUIRE(!combined&&!restoredDiff,"D1 combined sensor removal leaves source unchanged");
        REQUIRE(tested==3,"D1 three unowned source sensors tested");
        unsigned short door=F0511_DUNGEON_GetSquareFirstThing_Compat(d,t,0,1,14);
        REQUIRE(door==0x00a6u&&THING_GET_INDEX(door)<t->doorCount,
            "D1 distant door identity");
        const unsigned char *doorRaw=t->rawThingData[THING_TYPE_DOOR]+THING_GET_INDEX(door)*s_thingDataByteCount[THING_TYPE_DOOR];fprintf(stderr,"D1_DOOR_RAW %02x %02x %02x %02x\n",doorRaw[0],doorRaw[1],doorRaw[2],doorRaw[3]);
        struct DungeonDoor_Compat *entry=&t->doors[THING_GET_INDEX(door)];
        unsigned char button=entry->button;
        entry->button=0;
        M11_GameView_Draw(&s,without,320,200);
        entry->button=button;
        M11_GameView_Draw(&s,restored,320,200);
        unsigned buttonDiff=0,buttonRestore=0;
        for(unsigned i=0;i<sizeof(baseline);i++){
            buttonDiff+=baseline[i]!=without[i];
            buttonRestore+=baseline[i]!=restored[i];
        }
        fprintf(stderr,"D1_DOOR button=%u removed=%u restored=%u\n",
            button,buttonDiff,buttonRestore);
        REQUIRE(button&&!buttonDiff&&!buttonRestore,"D1 distant door button has no source pixels");
        unsigned char *doorSquare=&d->tiles[0].squareData[1*m->height+14];
        unsigned char savedSquare=*doorSquare;
        *doorSquare=0x30u;
        M11_GameView_Draw(&s,without,320,200);
        *doorSquare=savedSquare;
        M11_GameView_Draw(&s,restored,320,200);
        unsigned doorDiff=0,doorRestore=0;
        for(unsigned k=0;k<sizeof(baseline);k++){
            doorDiff+=baseline[k]!=without[k];
            doorRestore+=baseline[k]!=restored[k];
        }
        fprintf(stderr,"D1_DOOR square_removed=%u restored=%u\n",doorDiff,doorRestore);
        REQUIRE(!doorDiff&&!doorRestore,"D1 far door has no source pixels");
        result=0;goto done;
    }
#ifdef FIRESTAFF_ARROW_GL
    if(getenv("FIRESTAFF_DM1_D1_PROJECTILE_OWNERSHIP_PROBE")){
        REQUIRE(ensure_modern_renderer(&s)&&SDL_Init(SDL_INIT_VIDEO)&&
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)&&
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)&&
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE),
            "D1 ownership probe initializes");
        SDL_Window *window=SDL_CreateWindow("D1 ownership",448,272,
            SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
        REQUIRE(window,"D1 ownership window");
        SDL_GLContext context=SDL_GL_CreateContext(window);
        REQUIRE(context&&dm1_modern_gl_create(&arrowGl,448,272)&&
            SDL_GL_MakeCurrent(window,context),"D1 ownership GL context");
        dm1_modern_backend_register(arrow_gpu_render,NULL);
        dm1_modern_backend_register_materials(arrow_gpu_render,NULL);
        dm1_modern_backend_register_present(arrow_gpu_present,NULL);
        REQUIRE(setenv("FIRESTAFF_DM1_MODERN_3D","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_GPU","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_GPU_PRESENT","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_GENERAL_STATIC_OWNERSHIP","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_PROJECTILE_DRAWS","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_WALL_ORNAMENTS","1",1)==0&&
            setenv("FIRESTAFF_DM1_MODERN_GPU_D1_PANEL","1",1)==0,
            "D1 ownership probe enables source lanes");
        s.world.party.mapIndex=0;s.world.party.mapX=6;s.world.party.mapY=9;
        s.world.party.direction=3;s.world.newPartyMapIndex=0;
        (void)M11_GameView_AdvanceIdleTick(&s);
        s.world.dungeon->tiles[0].squareData[5*s.world.dungeon->maps[0].height+9]=0x93u;
        s.presentationMode=M12_PRESENTATION_V22_MODERN;
        M11_GameView_Draw(&s,frame,320,200);
        REQUIRE(SDL_GL_MakeCurrent(window,context),"D1 ownership context current");
        int calls=arrowGpuCalls,success=arrowGpuSuccess,presents=arrowPresentSuccess;
        int admitted=M11_MainLoop_TestPresentDm1ModernScene(&s,frame);
        static uint16_t ids[448u*272u];
        unsigned panel=0;
        if(admitted&&M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u))
            for(size_t i=0;i<448u*272u;i++)panel+=ids[i]==15u;
        fprintf(stderr,"D1_PROJECTILE_OWNERSHIP admitted=%d gpu=%d presents=%d panel=%u\n",
            admitted,arrowGpuSuccess-success,arrowPresentSuccess-presents,panel);
        REQUIRE(admitted&&arrowGpuCalls==calls+1&&arrowGpuSuccess==success+1&&
            arrowPresentSuccess==presents+1&&panel==13356u,
            "D1 panel remains distinct from projectile ownership");
        /* A changed source sensor must close the narrow admission gate. */
        unsigned char *sensorRaw=s.world.things->rawThingData[THING_TYPE_SENSOR]+
            THING_GET_INDEX(0x0e14u)*s_thingDataByteCount[THING_TYPE_SENSOR];
        unsigned char savedSensor=sensorRaw[4];
        sensorRaw[4]^=1u;
        M11_GameView_Draw(&s,frame,320,200);
        REQUIRE(SDL_GL_MakeCurrent(window,context),"D1 rejection context current");
        int rejected=M11_MainLoop_TestPresentDm1ModernScene(&s,frame);
        sensorRaw[4]=savedSensor;
        REQUIRE(!rejected&&arrowGpuCalls==calls+1,
            "D1 changed sensor fails closed before GPU");
        struct DungeonSensor_Compat *sensor=&s.world.things->sensors[
            THING_GET_INDEX(0x0e14u)];
        unsigned char savedOrdinal=sensor->ornamentOrdinal;
        sensor->ornamentOrdinal=1u;
        M11_GameView_Draw(&s,frame,320,200);
        REQUIRE(SDL_GL_MakeCurrent(window,context),"D1 decoded rejection context current");
        rejected=M11_MainLoop_TestPresentDm1ModernScene(&s,frame);
        sensor->ornamentOrdinal=savedOrdinal;
        REQUIRE(!rejected&&arrowGpuCalls==calls+1,
            "D1 changed decoded sensor fails closed before GPU");
        if(getenv("FIRESTAFF_DM1_D1_TRANSITION_PROBE")) {
            /* Controlled source square sequence through the full host and
             * presenter. This does not claim a gameplay-triggered route. */
            static const unsigned char states[]={4,3,3,2,1,0,1,2,3,4,3};
            static unsigned char classic[640u*400u*4u],presented[640u*400u*4u];
            unsigned char *square=&s.world.dungeon->tiles[0].squareData[
                5*s.world.dungeon->maps[0].height+9];
            unsigned char savedSquare=*square;
            REQUIRE(setenv("FIRESTAFF_DM1_MODERN_TAA","1",1)==0,
                "D1 transition enables temporal resolve");
            for(size_t n=0;n<sizeof(states);n++) {
                *square=(unsigned char)(0x90u|states[n]);
                M11_GameView_Draw(&s,frame,320,200);
                REQUIRE(M11_Render_ExpandEpxIndexedRGBA(frame,320,200,classic,640*4)&&
                    SDL_GL_MakeCurrent(window,context),"D1 transition source frame");
                int gc=arrowGpuCalls,pc=arrowPresentSuccess,cc=arrowPresentCuts;
                int tc=arrowPresentTemporals;
                int ok=M11_MainLoop_TestPresentDm1ModernScene(&s,frame);
                int pw=0,ph=0;
                const uint8_t *rgba=M11_Render_GetPresentedRGBA(&pw,&ph);
                unsigned hudDiff=0;
                if(states[n]==3) {
                    REQUIRE(ok&&arrowGpuCalls==gc+1&&arrowPresentSuccess==pc+1&&arrowPresentTemporals==tc+1&&
                        rgba&&pw==640&&ph==400,"D1 transition GPU frame");
                    memcpy(presented,rgba,sizeof(presented));
                    for(int y=0;y<400;y++)for(int x=0;x<640;x++)
                        if(x>=448||y<66||y>=338) {
                            size_t at=((size_t)y*640u+x)*4u;
                            hudDiff+=memcmp(classic+at,presented+at,4u)!=0;
                        }
                    REQUIRE(!hudDiff,"D1 transition preserves source HUD");
                    REQUIRE(arrowPresentCuts-cc==(n==2?0:1),
                        "D1 transition resets history after fallback");
                } else {
                    REQUIRE(!ok&&arrowGpuCalls==gc&&arrowPresentSuccess==pc,
                        "D1 transition unsupported state falls back");
                    REQUIRE(M11_Render_PresentIndexed(frame,320,200)==M11_RENDER_OK,
                        "D1 transition presents source fallback");
                    rgba=M11_Render_GetPresentedRGBA(&pw,&ph);
                    REQUIRE(rgba&&pw==640&&ph==400,
                        "D1 transition fallback dimensions");
                    uint8_t palette[256][3];
                    REQUIRE(M11_Render_CopyIndexedPaletteRgb8(palette),
                        "D1 transition source palette");
                    for(int y=0;y<400;y++)for(int x=0;x<640;x++) {
                        size_t at=((size_t)y*640u+x)*4u;
                        unsigned index=frame[(y/2)*320+x/2];
                        hudDiff+=memcmp(rgba+at,palette[index],3u)!=0;
                    }
                    REQUIRE(!hudDiff,"D1 transition fallback preserves source colors");
                }
                fprintf(stderr,"D1_TRANSITION frame=%zu state=%u admitted=%d gpu=%d present=%d cut=%d hud_diff=%u\n",
                    n,states[n],ok,arrowGpuCalls-gc,arrowPresentSuccess-pc,
                    arrowPresentCuts-cc,hudDiff);
            }
            *square=savedSquare;
            unsetenv("FIRESTAFF_DM1_MODERN_TAA");
        }
        dm1_modern_backend_register_present(NULL,NULL);
        dm1_modern_backend_register_materials(NULL,NULL);
        dm1_modern_backend_register(NULL,NULL);
        dm1_modern_gl_destroy(&arrowGl);
        SDL_GL_DestroyContext(context);SDL_DestroyWindow(window);
        result=0;goto done;
    }
#endif
    if(getenv("FIRESTAFF_TEST_DM1_DEFAULT_GPU_PROBE")) {
#ifdef FIRESTAFF_ARROW_GL
        REQUIRE(!getenv("FIRESTAFF_DM1_MODERN_3D")&&
                !getenv("FIRESTAFF_DM1_MODERN_GPU")&&
                !getenv("FIRESTAFF_DM1_MODERN_GPU_PRESENT")&&
                !getenv("FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP")&&
                !getenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE")&&
                !getenv("FIRESTAFF_DM1_MODERN_GENERAL_STATIC_OWNERSHIP")&&
                !getenv("FIRESTAFF_DM1_MODERN_WALL_ORNAMENTS")&&
                !getenv("FIRESTAFF_DM1_MODERN_FLOOR_RECEIPTS")&&
                !getenv("FIRESTAFF_DM1_MODERN_CREATURE_DRAWS")&&
                !getenv("FIRESTAFF_DM1_MODERN_PROJECTILE_DRAWS"),
                "default GPU probe starts with unset scene and source flags");
        REQUIRE(ensure_modern_renderer(&s)&&SDL_Init(SDL_INIT_VIDEO)&&
                SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)&&
                SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)&&
                SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE),
                "default GPU probe creates renderer context");
        SDL_Window *window=SDL_CreateWindow("Default Modern",448,272,
            SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
        REQUIRE(window,"default GPU window");
        SDL_GLContext context=SDL_GL_CreateContext(window);
        REQUIRE(context&&dm1_modern_gl_create(&arrowGl,448,272)&&
                SDL_GL_MakeCurrent(window,context),"default GPU context");
        dm1_modern_backend_register(arrow_gpu_render,NULL);
        dm1_modern_backend_register_materials(arrow_gpu_render,NULL);
        dm1_modern_backend_register_present(arrow_gpu_present,NULL);
        s.world.party.mapIndex=1;s.world.party.mapX=1;s.world.party.mapY=2;
        s.world.party.direction=3;s.world.newPartyMapIndex=1;
        (void)M11_GameView_AdvanceIdleTick(&s);
        s.presentationMode=M12_PRESENTATION_V22_MODERN;
        M11_GameView_Draw(&s,frame,320,200);
        int calls=arrowGpuCalls,success=arrowGpuSuccess;
        int materialCalls=arrowGpuMaterialOnlyCalls;
        int presents=arrowPresentCalls,presentSuccess=arrowPresentSuccess;
        int failPresent=!strcmp(getenv("FIRESTAFF_TEST_DM1_DEFAULT_GPU_PROBE"),
                                 "present-fail");
        arrowPresentFail=failPresent;
        int admitted=M11_MainLoop_TestPresentDm1ModernScene(&s,frame);
        arrowPresentFail=0;
        M11_GameView_Draw(&s,frame,320,200);
        arrowGpuFail=1;
        int fallback=M11_MainLoop_TestPresentDm1ModernScene(&s,frame);
        arrowGpuFail=0;
        fprintf(stderr,"DEFAULT_GPU admitted=%d fallback=%d failedPresent=%d calls=%d->%d presents=%d->%d presentSuccess=%d->%d\n",
            admitted,fallback,failPresent,calls,arrowGpuCalls,
            presents,arrowPresentCalls,presentSuccess,arrowPresentSuccess);
        int gpuVerified=admitted&&fallback&&
            arrowGpuCalls==calls+2&&arrowGpuSuccess==success+1&&
            arrowGpuMaterialOnlyCalls==materialCalls+2&&
            arrowPresentCalls==presents+1&&
            arrowPresentSuccess==presentSuccess+(failPresent?0:1);
        int benchmarkVerified=1;
        if(getenv("FIRESTAFF_TEST_DM1_DEFAULT_GPU_BENCH"))
            benchmarkVerified=probe_default_gpu_benchmark(&s,window,context);
        dm1_modern_backend_register_present(NULL,NULL);
        dm1_modern_backend_register_materials(NULL,NULL);
        dm1_modern_backend_register(NULL,NULL);
        dm1_modern_gl_destroy(&arrowGl);
        SDL_GL_DestroyContext(context);SDL_DestroyWindow(window);
        REQUIRE(gpuVerified&&benchmarkVerified,
                "default GPU render and present callbacks retain both CPU fallbacks");
        result=0;
        goto done;
#else
        puts("SKIP GPU backend unavailable");result=77;goto done;
#endif
    }
    if(getenv("FIRESTAFF_DM1_WALL_DYNAMIC_PROBE")) {
        s.world.party.mapIndex=1;s.world.party.mapX=7;s.world.party.mapY=5;
        s.world.party.direction=1;s.world.newPartyMapIndex=1;
        (void)M11_GameView_AdvanceIdleTick(&s);
        REQUIRE(s.world.partyMapIndex==1&&probe_wall_dynamic(&s),
            "original PC34 disjoint wall and dynamic source masks");
        puts("PASS original PC34 wall and dynamic Modern ownership");
        result=0;
        goto done;
    }
    if(getenv("FIRESTAFF_DM1_MONSTER_MESH_PROBE")) {
        REQUIRE(probe_multicreature_modern(&s),
                "original PC34 volumetric multi-creature CPU/GPU rendering");
        puts("PASS original PC34 volumetric multi-creature CPU/GPU rendering");
        result=0;
        goto done;
    }
    if(getenv("FIRESTAFF_DM1_MULTICREATURE_MODERN_PROBE")) {
        REQUIRE(probe_multicreature_modern(&s),
                "original PC34 two-creature Modern CPU/GPU source ownership");
        puts("PASS original PC34 two-creature Modern source ownership");
        result=0;
        goto done;
    }
    if(getenv("FIRESTAFF_DM1_WALL_INSCRIPTION_HOST_PROBE")) {
        REQUIRE(probe_wall_inscriptions(&s),"original PC34 Modern wall inscriptions");
        puts("PASS original PC34 Modern wall inscription poses");
        result=0;
        goto done;
    }
    if(getenv("FIRESTAFF_DM1_WALL_ORNAMENT_HOST_PROBE")) {
        REQUIRE(probe_wall_ornaments(&s),"original PC34 wall ornament ownership");
        puts("PASS original PC34 Modern wall ornament poses");
        result=0;
        goto done;
    }
    REQUIRE(s.world.things->projectileCount>0&&s.world.things->projectiles&&
            s.world.things->rawThingData[THING_TYPE_PROJECTILE]&&
            s.world.things->rawThingData[THING_TYPE_GROUP],
            "authentic loaded raw/decoded C14 and C04 pools are available");
    REQUIRE(chain(&s,8,5,0x9415)&&chain(&s,8,5,0x9416)&&
            dm1_v1_dungeon_get_object_type_pc34(s.world.things,0x9415)==51&&
            dm1_v1_dungeon_get_object_type_pc34(s.world.things,0x9416)==32&&
            F0512_DUNGEON_GetThingNext_Compat(s.world.things,0x9415)==0x9416,
            "original Arrow/Dagger pile identities and source F0032 types");
    REQUIRE(chain(&s,11,5,0x1002)&&s.world.things->groups[2].creatureType==6&&
            s.world.things->groups[2].count==0&&s.world.things->groups[2].health[0]==56,
            "original single Screamer2 begins at its real source square");
    s.world.party.mapX=10;s.world.party.mapY=4;s.world.party.direction=0;
    REQUIRE(M11_GameView_GetFrontMirrorOrdinal(&s)==14&&click(&s,112,83)&&
            s.candidateMirrorOrdinal==14&&click(&s,130,115)&&s.world.party.championCount==1&&
            !memcmp(s.world.party.champions[0].name,"IAIDO",5),"actual IAIDO C127/C040 recruitment");
    if(getenv("FIRESTAFF_DM1_FLOOR_RECEIPTS_HOST_PROBE"))
        REQUIRE(probe_floor_receipt_occlusion(&s),
                "original PC34 floor cutouts reject geometric occlusion");
    /* Controlled map approach uses the real F0003 handoff on an ordinary
     * idle, rather than installing fake active-group/AI state. */
    s.world.party.mapIndex=1;s.world.party.mapX=7;s.world.party.mapY=5;s.world.party.direction=1;
    s.world.newPartyMapIndex=1;
    REQUIRE(M11_GameView_AdvanceIdleTick(&s)!=M11_GAME_INPUT_IGNORED&&s.world.partyMapIndex==1,
            "ordinary source map handoff activates genuine map1 groups");
    int activeScreamer=0;
    for(int i=0;i<s.world.creatureAICount;i++) {
        const struct CreatureAIState_Compat *a=&s.world.creatureAI[i];
        activeScreamer+=a->reserved0==2&&a->groupMapIndex==1&&a->groupMapX==11&&
                         a->groupMapY==5&&a->creatureType==6&&a->groupCells==0xff;
    }
    fprintf(stderr,"admission source=%s kind=%d currentMap=%d pendingMap=%d activeGroups=%d Screamer2owners=%d rawC14=%d/%d\n",
            s.sourceId,s.sourceKind,s.world.partyMapIndex,s.world.newPartyMapIndex,
            s.world.creatureAICount,activeScreamer,s.world.things->projectileCount,
            s.world.things->thingCounts[THING_TYPE_PROJECTILE]);
    REQUIRE(s.world.newPartyMapIndex==-1&&activeScreamer==1&&
            s.world.things->projectileCount==s.world.things->thingCounts[THING_TYPE_PROJECTILE],
            "real F0003 admitted map1 and precisely one actual Screamer2 active-group owner");
    if(getenv("FIRESTAFF_DM1_FLOOR_RECEIPTS_HOST_PROBE"))
        REQUIRE(probe_general_floor_receipts(&s),
                "general Modern floor ownership across four original PC34 poses");
    REQUIRE(pick_arrow(&s)&&inventory_owners(&s,0x1415)==1&&floor_owners(&s,0x1415)==0,
            "actual rendered original Arrow pickup and ordinary inventory handling");
    if(getenv("FIRESTAFF_DM1_MULTIPROJECTILE_FLOOR_ROUTE")) {
        result=probe_floor_route_multi_projectile(&s)?0:1;
        goto done;
    }
    REQUIRE(locate(&s,0x1002,&gx,&gy)&&approach(&s,gx,gy),"controlled free corridor approach to actual Screamer");
    struct DungeonGroup_Compat *g=&s.world.things->groups[2];
    unsigned short hp=g->health[0],actionHand=s.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND];
    REQUIRE(hp>0&&g->count==0&&g->cells==0xff,"genuine live centered Screamer positive-hit precondition");
    fprintf(stderr,"controlled throw pose1:%d,%d,%d Screamer2=%d,%d cells=%02x HP=%u tick=%u\n",
            s.world.party.mapX,s.world.party.mapY,s.world.party.direction,gx,gy,g->cells,hp,(unsigned)s.world.gameTick);
    if(getenv("FIRESTAFF_DM1_ARROW_DELAY_BEFORE_THROW")) {
        (void)M11_GameView_AdvanceIdleTick(&s);
        fprintf(stderr,"ARROW_DELAY tick=%u groupHP=%u groupPos=%d,%d\n",
            (unsigned)s.world.gameTick,g->health[0],gx,gy);
    }
    unsigned int rawC14Before=2166136261u;
    for(int k=0;k<s.world.things->projectileCount*8;k++)
        rawC14Before=(rawC14Before^s.world.things->rawThingData[THING_TYPE_PROJECTILE][k])*16777619u;
    unsigned int throwTick=s.world.gameTick;
    REQUIRE(click(&s,80,60)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&s)==THING_NONE&&
            s.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]==actionHand,
            "ordinary F0375/F0329 throw consumes cursor and restores original action hand");
    for(int i=0;i<PROJECTILE_LIST_CAPACITY;i++)if(s.world.projectiles.entries[i].reserved3&&
        (s.world.projectiles.entries[i].reserved1&0x3fff)==0x1415){index=i;break;}
    unsigned int rawC14After=2166136261u;
    for(int k=0;k<s.world.things->projectileCount*8;k++)
        rawC14After=(rawC14After^s.world.things->rawThingData[THING_TYPE_PROJECTILE][k])*16777619u;
    fprintf(stderr,"after throw tick=%u->%u runtimeIndex=%d targetHP=%u->%u rawHP=%u rawC14Count=%d rawC14Hash=%08x->%08x M10mask=%llu floorArrow=%d\n",
            throwTick,(unsigned)s.world.gameTick,index,hp,g->health[0],
            word(s.world.things->rawThingData[THING_TYPE_GROUP]+2*16+6),s.world.things->projectileCount,
            rawC14Before,rawC14After,(unsigned long long)s.world.pc34M10ProjectileDispatchMask,floor_owners(&s,0x1415));
    /* F0212 schedules the first C48 at +1. F0219:687-697/721-739
     * skips its initial occupant check and relinks; destination occupants
     * are checked on the following C49, not on this single throw tick. */
    REQUIRE(index>=0,"source first-move grace leaves the genuine Arrow alive before its next C49 occupant check");
    struct ProjectileInstance_Compat *p=&s.world.projectiles.entries[index];
    {
        M11_Dm1ProjectileHostPresentationReceipt r={0}; unsigned char rgba[224u*136u*4u]; unsigned int w=0,h=0,hash=2166136261u;
        M11_GameView_Draw(&s,frame,320,200); M11_GameView_GetDm1ProjectileHostPresentationReceipt(&r);
        int copied=M11_GameView_CopyDm1ProjectileProjectedRgba(&s,rgba,sizeof(rgba),&w,&h);
        if(copied)for(unsigned int i=0;i<w*h*4u;i++)hash=(hash^rgba[i])*16777619u;
        fprintf(stderr,"Arrow in flight G%d %d,%d %dx%d asset %dx%d scale=%d flips=%d row=%d hash=%08x\n",
                r.graphicsId,r.destinationX,r.destinationY,r.destinationW,r.destinationH,
                r.assetWidth,r.assetHeight,r.scaleUnits,r.flipFlags,r.sourceZoneRow,hash);
        REQUIRE(r.valid&&r.projectileLane&&r.sourceMapIndex==1&&r.sourceMapX==11&&
                r.sourceMapY==5&&r.sourceProjectileSlot==index&&r.graphicsId==455&&
                r.destinationX==55&&r.destinationY==70&&r.destinationW==22&&
                r.destinationH==11&&copied&&w==22&&h==11&&hash==0x53944ed6u,
                "original Arrow G455 projected presentation identity and pixels");
        {
            M11_Dm1ProjectileHostPresentationReceipt listed={0};
            unsigned int lw=0,lh=0,listedHash=2166136261u;
            REQUIRE(!M11_GameView_GetDm1ProjectileDrawOverflow()&&
                    M11_GameView_GetDm1ProjectileDrawCount()==1u&&
                    M11_GameView_CopyDm1ProjectileDrawProjectedRgba(
                        &s,0,&listed,rgba,sizeof(rgba),&lw,&lh)&&
                    listed.sourceProjectileSlot==index&&listed.sourceMapX==11&&
                    listed.sourceMapY==5&&lw==w&&lh==h,
                    "Arrow source draw list keeps its live C14 owner and rectangle");
            for(unsigned int i=0;i<lw*lh*4u;i++)
                listedHash=(listedHash^rgba[i])*16777619u;
            REQUIRE(listedHash==hash&&
                    !M11_GameView_CopyDm1ProjectileDrawProjectedRgba(
                        &s,0,&listed,rgba,1u,&lw,&lh),
                    "Arrow draw-list pixels and bounded copy match the last receipt");
            s.world.party.direction=(s.world.party.direction+1)&3;
            REQUIRE(!M11_GameView_CopyDm1ProjectileDrawProjectedRgba(
                        &s,0,&listed,rgba,sizeof(rgba),&lw,&lh),
                    "Arrow draw list rejects a stale party pose");
            s.world.party.direction=(s.world.party.direction+3)&3;
        }
        if(getenv("FIRESTAFF_DM1_ARROW_PROJECTILE_HOST_PROBE")) {
            static uint8_t creatureRgba[64u*60u*4u];
            unsigned int creatureW=0,creatureH=0;
            if(getenv("FIRESTAFF_DM1_ARROW_SCREAMER_HOST_PROBE")) {
                M11_Dm1CreatureHostPresentationReceipt creature={0};
                unsigned int checksum=2166136261u,opaque=0;
                M11_GameView_GetDm1CreatureHostPresentationReceipt(&creature);
                int copiedCreature=M11_GameView_CopyDm1CreatureProjectedRgba(
                    &s,creatureRgba,sizeof(creatureRgba),&creatureW,&creatureH);
                if(copiedCreature)for(unsigned int i=0;i<creatureW*creatureH*4u;i++)
                    checksum=(checksum^creatureRgba[i])*16777619u;
                if(copiedCreature)for(unsigned int i=0;i<creatureW*creatureH;i++)
                    opaque+=creatureRgba[i*4u+3u]!=0;
                REQUIRE(creature.valid&&creature.groupThing==0x1002u&&
                    creature.graphicsId==603&&creature.destinationX==80&&
                    creature.destinationY==85&&creature.destinationW==64&&
                    creature.destinationH==60&&copiedCreature&&
                    creatureW==64u&&creatureH==60u&&opaque==2014u&&
                    checksum==0xdfcc51e3u,
                    "Arrow Screamer original projected receipt");
            }
            uint8_t owner[224u*136u];
            static uint16_t ids[448u*272u];
            static uint8_t classicExpanded[640u*400u*4u];
            unsigned int expected=0,actual=0,mismatch=0,outsideChanged=0;
            int renderOk=ensure_modern_renderer(&s);
            REQUIRE(renderOk,"Arrow host renderer initialization");
            REQUIRE(M11_Render_ExpandEpxIndexedRGBA(frame,320,200,
                    classicExpanded,640*4),"Arrow Classic HUD baseline");
            int oldMode=s.presentationMode;
            s.presentationMode=M12_PRESENTATION_V22_MODERN;
#ifdef FIRESTAFF_ARROW_GL
            static uint16_t cpuIds[448u*272u];
            static uint8_t cpuPresented[640u*400u*4u];
            SDL_Window *glWindow=NULL;
            SDL_GLContext glContext=NULL;
            int gpuProbe=getenv("FIRESTAFF_DM1_ARROW_PROJECTILE_GPU_PROBE")!=NULL;
            int callsBefore=arrowGpuCalls,successBefore=arrowGpuSuccess;
            if(gpuProbe) {
                REQUIRE(unsetenv("FIRESTAFF_DM1_MODERN_GPU")==0&&
                    M11_MainLoop_TestPresentDm1ModernScene(&s,frame)&&
                    M11_MainLoop_TestCopyDm1ModernMaterialIds(cpuIds,448u*272u),
                    "Arrow CPU owner baseline before GPU");
                int cpuW=0,cpuH=0;
                const uint8_t *cpuRGBA=M11_Render_GetPresentedRGBA(&cpuW,&cpuH);
                REQUIRE(cpuRGBA&&cpuW==640&&cpuH==400,
                    "Arrow CPU presentation dimensions");
                memcpy(cpuPresented,cpuRGBA,sizeof(cpuPresented));
                REQUIRE(setenv("FIRESTAFF_DM1_MODERN_GPU","1",1)==0,
                    "Arrow GPU opt-in");
                REQUIRE(SDL_Init(SDL_INIT_VIDEO)&&
                    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)&&
                    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)&&
                    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE),
                    "Arrow GPU context attributes");
                glWindow=SDL_CreateWindow("Arrow source fixture",448,272,
                    SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
                REQUIRE(glWindow&&(glContext=SDL_GL_CreateContext(glWindow))&&
                    dm1_modern_gl_create(&arrowGl,448,272),"Arrow GPU context");
                dm1_modern_backend_register(arrow_gpu_render,NULL);
            }
#endif
            REQUIRE(M11_GameView_CopyDm1ModernStaticOwnership(&s,owner,sizeof(owner)),
                    "Arrow source static owner page");
            int hostOk=M11_MainLoop_TestPresentDm1ModernScene(&s,frame);
            int idsOk=hostOk&&M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u);
            int admitted=renderOk&&hostOk&&idsOk;
            s.presentationMode=oldMode;
            REQUIRE(admitted,"opt-in live Arrow host admission");
            for(int y=0;y<272;y++)for(int x=0;x<448;x++) {
                int sx=x/2-55,sy=y/2+33-75;
                int want=sx>=0&&sx<22&&sy>=0&&sy<11&&
                    rgba[((size_t)sy*22u+sx)*4u+3u]!=0;
                int have=ids[(size_t)y*448u+x]==15u;
                expected+=want;actual+=have;mismatch+=want!=have;
            }
            int presentedW=0,presentedH=0;
            const uint8_t *presented=M11_Render_GetPresentedRGBA(&presentedW,&presentedH);
            REQUIRE(presented&&presentedW==640&&presentedH==400,
                    "Arrow host presentation dimensions");
            if(getenv("FIRESTAFF_DM1_FLOOR_COLOR_PROBE")) {
                double floorError=floor_rgb_mae(owner,classicExpanded,presented,ids);
                fprintf(stderr,"FLOOR_COLOR pose=projectile floor_MAE=%.3f\n",
                    floorError);
                if(getenv("FIRESTAFF_DM1_MODERN_MAP1_FLOOR_CALIBRATION")&&
                   strcmp(getenv("FIRESTAFF_DM1_MODERN_MAP1_FLOOR_CALIBRATION"),"1")==0&&
                   getenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE")&&
                   strcmp(getenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE"),"1")==0)
                    REQUIRE(floorError<100.0,"Arrow flight source floor color");
                if(getenv("FIRESTAFF_DM1_ARROW_SCREAMER_HOST_PROBE")&&
                   getenv("FIRESTAFF_DM1_MODERN_MAP1_FLOOR_CALIBRATION")&&
                   getenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE"))
                    REQUIRE(floorError<60.0,
                        "Arrow source Screamer restores calibrated floor color");
            }
            for(int y=0;y<400;y++)for(int x=0;x<640;x++)
                if(x>=448||y<66||y>=338) {
                    size_t at=((size_t)y*640u+x)*4u;
                    outsideChanged+=memcmp(presented+at,classicExpanded+at,4u)!=0;
                }
            fprintf(stderr,"ARROW_HOST expected=%u actual=%u mismatch=%u outside=%u\n",
                    expected,actual,mismatch,outsideChanged);
            REQUIRE(expected==348u&&expected==actual&&!mismatch&&!outsideChanged,
                    "Arrow host object mask and Classic HUD boundary");
            if(getenv("FIRESTAFF_DM1_ARROW_SCREAMER_HOST_PROBE")) {
                unsigned int spriteExpected=0,spriteActual=0,spriteMismatch=0;
                for(int y=0;y<272;y++)for(int x=0;x<448;x++) {
                    int sx=x/2-80,sy=y/2+33-84;
                    int want=sx>=0&&sx<64&&sy>=0&&sy<60&&
                        creatureRgba[((size_t)sy*64u+sx)*4u+3u]!=0;
                    int have=ids[(size_t)y*448u+x]==6u;
                    int arrow=ids[(size_t)y*448u+x]==15u;
                    spriteExpected+=want&&!arrow;
                    spriteActual+=have;
                    spriteMismatch+=(want&&!arrow)!=have;
                }
                fprintf(stderr,"ARROW_SCREAMER expected=%u actual=%u mismatch=%u\n",
                    spriteExpected,spriteActual,spriteMismatch);
                REQUIRE(spriteExpected==spriteActual&&!spriteMismatch,
                    "Arrow Screamer source cutout mask");
                unsigned int floorExpected=0,floorActual=0;
                for(int y=0;y<272;y++)for(int x=0;x<448;x++) {
                    int sourceFloor=owner[(size_t)(y/2)*224u+(size_t)x/2u]==2u;
                    floorExpected+=sourceFloor;
                    floorActual+=sourceFloor&&ids[(size_t)y*448u+x]==1u;
                }
                fprintf(stderr,"ARROW_SOURCE_FLOOR expected=%u actual=%u\n",
                    floorExpected,floorActual);
                REQUIRE(floorExpected==26532u&&floorActual==floorExpected,
                    "Arrow source floor material coverage");
            }
#ifdef FIRESTAFF_ARROW_GL
            if(gpuProbe) {
                REQUIRE(arrowGpuCalls==callsBefore+1&&
                        arrowGpuSuccess==successBefore+1,
                        "Arrow host used GPU backend");
                unsigned int ownerMismatch=0;
                for(size_t at=0;at<448u*272u;at++)
                    if((cpuIds[at]==1u||cpuIds[at]==6u||cpuIds[at]==13u||
                        cpuIds[at]==14u||cpuIds[at]==15u||
                        ids[at]==1u||ids[at]==6u||ids[at]==13u||
                        ids[at]==14u||ids[at]==15u)&&cpuIds[at]!=ids[at])
                        ++ownerMismatch;
                fprintf(stderr,"ARROW_GPU_OWNER_MISMATCH=%u\n",ownerMismatch);
                REQUIRE(!ownerMismatch,"Arrow CPU and GPU object owners");
                double floorPairError=floor_rgb_mae(owner,cpuPresented,
                    presented,NULL);
                fprintf(stderr,"ARROW_GPU_FLOOR_MAE=%.3f\n",floorPairError);
                REQUIRE(floorPairError<8.0,"Arrow CPU and GPU floor color");
                dm1_modern_backend_register(NULL,NULL);
                dm1_modern_gl_destroy(&arrowGl);
                SDL_GL_DestroyContext(glContext);
                SDL_DestroyWindow(glWindow);
            }
#endif
            REQUIRE(unsetenv("FIRESTAFF_DM1_MODERN_ARROW_PROJECTILE")==0,
                    "Arrow opt-in removal");
            s.presentationMode=M12_PRESENTATION_V22_MODERN;
            int defaultAdmitted=M11_MainLoop_TestPresentDm1ModernScene(&s,frame);
            s.presentationMode=oldMode;
            if(defaultAdmitted) {
                REQUIRE(M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u),
                        "Arrow default owner readback");
                for(size_t at=0;at<448u*272u;at++)
                    REQUIRE(ids[at]!=15u,"Arrow default path excludes opt-in projectile");
            }
            REQUIRE(setenv("FIRESTAFF_DM1_MODERN_ARROW_PROJECTILE","1",1)==0,
                    "Arrow opt-in restore");
            REQUIRE(unsetenv("FIRESTAFF_DM1_ARROW_PROJECTILE_SOURCE_PAGE")==0,
                    "Arrow source page removal");
            M11_GameView_Draw(&s,frame,320,200);
            REQUIRE(!M11_GameView_CopyDm1ModernStaticOwnership(
                    &s,owner,sizeof(owner)),"Arrow source page absent by default");
            s.presentationMode=M12_PRESENTATION_V22_MODERN;
            int noPageAdmitted=M11_MainLoop_TestPresentDm1ModernScene(&s,frame);
            s.presentationMode=oldMode;
            if(noPageAdmitted) {
                REQUIRE(M11_MainLoop_TestCopyDm1ModernMaterialIds(ids,448u*272u),
                        "Arrow missing-page owner readback");
                for(size_t at=0;at<448u*272u;at++)
                    REQUIRE(ids[at]!=15u,"Arrow missing-page excludes projectile");
            }
            REQUIRE(setenv("FIRESTAFF_DM1_ARROW_PROJECTILE_SOURCE_PAGE","1",1)==0,
                    "Arrow source page restore");
        }
    }
    fprintf(stderr,"projectile index=%d pose=%d:%d,%d cell=%d attack=%d KE=%d grace=%d C49=%d rawCount=%d rawNext=%04x decodedNext=%04x\n",
            index,p->mapIndex,p->mapX,p->mapY,p->cell,p->attack,p->kineticEnergy,p->firstMoveGraceFlag,
            move_events(&s,index),s.world.things->projectileCount,
            index<s.world.things->projectileCount&&s.world.things->rawThingData[THING_TYPE_PROJECTILE]?word(s.world.things->rawThingData[THING_TYPE_PROJECTILE]+index*8):0,
            index<s.world.things->projectileCount&&s.world.things->projectiles?s.world.things->projectiles[index].next:0);
    REQUIRE(index<s.world.things->projectileCount&&s.world.things->projectiles&&s.world.things->rawThingData[THING_TYPE_PROJECTILE]&&
            s.world.things->projectiles[index].next!=THING_NONE&&
            word(s.world.things->rawThingData[THING_TYPE_PROJECTILE]+index*8)==s.world.things->projectiles[index].next&&
            (s.world.things->projectiles[index].slot&0x3fff)==0x1415&&move_events(&s,index)==1,
            "fresh authentic throw owns an actual raw/decoded C14 and exactly one C48/C49");
    for(int tick=0;tick<8&&g->health[0]==hp;tick++) {
        int dispatched=0;
        for(int retry=0;retry<8&&!dispatched;retry++) {
            dispatched=M11_GameView_AdvanceIdleTick(&s)!=M11_GAME_INPUT_IGNORED;
            M11_Dm1ProjectileHostPresentationReceipt follow={0};
            unsigned char followRgba[224u*136u*4u]; unsigned int fw=0,fh=0,fhsh=2166136261u;
            M11_GameView_Draw(&s,frame,320,200);
            M11_GameView_GetDm1ProjectileHostPresentationReceipt(&follow);
            int copied=M11_GameView_CopyDm1ProjectileProjectedRgba(&s,followRgba,sizeof(followRgba),&fw,&fh);
            if(copied)for(unsigned int ii=0;ii<fw*fh*4u;ii++)fhsh=(fhsh^followRgba[ii])*16777619u;
            fprintf(stderr,"ARROW_FOLLOW tick=%u retry=%d dispatched=%d active=%d pose=%d:%d,%d cell=%d thing=%04x receipt=%d gfx=%d rect=%d,%d,%d,%d src=%d:%d,%d material=%d transparent=%d flip=%d hash=%08x\n",(unsigned)s.world.gameTick,retry,dispatched,s.world.projectiles.entries[index].reserved3,s.world.projectiles.entries[index].mapIndex,s.world.projectiles.entries[index].mapX,s.world.projectiles.entries[index].mapY,s.world.projectiles.entries[index].cell,(unsigned short)s.world.projectiles.entries[index].reserved1,follow.valid,follow.graphicsId,follow.destinationX,follow.destinationY,follow.destinationW,follow.destinationH,follow.sourceMapIndex,follow.sourceMapX,follow.sourceMapY,follow.objectMaterial,follow.transparentColor,follow.flipFlags,fhsh);
            if(s.world.projectiles.entries[index].reserved3&&
               s.world.projectiles.entries[index].mapX==10&&
               s.world.projectiles.entries[index].cell==2&&
               getenv("FIRESTAFF_DM1_ARROW_PROJECTILE_HOST_PROBE")) {
                static uint16_t followIds[448u*272u];
                unsigned int opaque=0,mismatch=0;
                REQUIRE(follow.valid&&follow.projectileLane&&follow.sourceMapIndex==1&&
                    follow.sourceMapX==10&&follow.sourceMapY==5&&
                    follow.sourceProjectileSlot==index&&follow.graphicsId==455&&
                    follow.destinationX==65&&follow.destinationY==70&&
                    follow.destinationW==22&&follow.destinationH==11&&
                    follow.objectMaterial==0&&follow.transparentColor==10&&
                    follow.flipFlags==1&&copied&&fw==22&&fh==11&&
                    fhsh==0x53944ed6u,"original Arrow second flight frame");
                int gpuWanted=getenv("FIRESTAFF_DM1_MODERN_GPU")!=NULL;
                if(gpuWanted)REQUIRE(unsetenv("FIRESTAFF_DM1_MODERN_GPU")==0,
                    "Arrow followup CPU selection");
                int oldMode=s.presentationMode;
                s.presentationMode=M12_PRESENTATION_V22_MODERN;
                int admitted=M11_MainLoop_TestPresentDm1ModernScene(&s,frame)&&
                    M11_MainLoop_TestCopyDm1ModernMaterialIds(followIds,448u*272u);
                s.presentationMode=oldMode;
                if(gpuWanted)REQUIRE(setenv("FIRESTAFF_DM1_MODERN_GPU","1",1)==0,
                    "Arrow followup GPU restore");
                REQUIRE(admitted,"Arrow second flight Modern host admission");
                for(int yy=0;yy<272;yy++)for(int xx=0;xx<448;xx++) {
                    int sx=xx/2-65,sy=yy/2+33-75;
                    int want=sx>=0&&sx<22&&sy>=0&&sy<11&&
                        followRgba[((size_t)sy*22u+sx)*4u+3u]!=0;
                    int have=followIds[(size_t)yy*448u+xx]==15u;
                    opaque+=have;mismatch+=want!=have;
                }
                fprintf(stderr,"ARROW_FOLLOW_HOST opaque=%u mismatch=%u\n",opaque,mismatch);
                REQUIRE(opaque==348u&&!mismatch,"Arrow second flight CPU object mask");
                if(getenv("FIRESTAFF_DM1_MODERN_CREATURE_DRAWS")) {
                    M11_Dm1CreatureHostPresentationReceipt creature={0};
                    static uint8_t creatureRgba[64u*60u*4u];
                    unsigned int cw=0,ch=0,expectedCreature=0,actualCreature=0;
                    unsigned int creatureMismatch=0;
                    M11_GameView_GetDm1CreatureHostPresentationReceipt(&creature);
                    REQUIRE(creature.valid&&creature.groupThing==0x1002u&&
                        creature.graphicsId==603&&creature.destinationX==80&&
                        creature.destinationY==85&&creature.destinationW==64&&
                        creature.destinationH==60&&
                        M11_GameView_CopyDm1CreatureProjectedRgba(&s,
                            creatureRgba,sizeof(creatureRgba),&cw,&ch)&&
                        cw==64u&&ch==60u,
                        "Arrow second flight source Screamer identity");
                    for(int yy=0;yy<272;yy++)for(int xx=0;xx<448;xx++) {
                        int sx=xx/2-80,sy=yy/2+33-84;
                        int want=sx>=0&&sx<64&&sy>=0&&sy<60&&
                            creatureRgba[((size_t)sy*64u+sx)*4u+3u]!=0;
                        int have=followIds[(size_t)yy*448u+xx]==6u;
                        expectedCreature+=want;
                        actualCreature+=have;
                        creatureMismatch+=want!=have;
                    }
                    fprintf(stderr,"ARROW_FOLLOW_SCREAMER expected=%u actual=%u mismatch=%u\n",
                        expectedCreature,actualCreature,creatureMismatch);
                    REQUIRE(expectedCreature==8056u&&
                        actualCreature==expectedCreature&&!creatureMismatch,
                        "Arrow second flight source Screamer mask");
                }
#ifdef FIRESTAFF_ARROW_GL
                if(gpuWanted&&getenv("FIRESTAFF_DM1_ARROW_PROJECTILE_GPU_PROBE")) {
                    static uint16_t gpuIds[448u*272u];
                    unsigned int ownerMismatch=0;
                    int callsBefore=arrowGpuCalls,successBefore=arrowGpuSuccess;
                    SDL_Window *window=SDL_CreateWindow("Arrow flight frame",448,272,
                        SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
                    REQUIRE(window,"Arrow followup GPU window");
                    SDL_GLContext context=SDL_GL_CreateContext(window);
                    REQUIRE(context&&dm1_modern_gl_create(&arrowGl,448,272),
                        "Arrow followup GPU context");
                    dm1_modern_backend_register(arrow_gpu_render,NULL);
                    s.presentationMode=M12_PRESENTATION_V22_MODERN;
                    int gpuAdmitted=M11_MainLoop_TestPresentDm1ModernScene(&s,frame)&&
                        M11_MainLoop_TestCopyDm1ModernMaterialIds(gpuIds,448u*272u);
                    s.presentationMode=oldMode;
                    REQUIRE(gpuAdmitted&&arrowGpuCalls==callsBefore+1&&
                        arrowGpuSuccess==successBefore+1,
                        "Arrow second flight GPU host render");
                    for(size_t at=0;at<448u*272u;at++)
                        if((followIds[at]==6u||followIds[at]==13u||
                            followIds[at]==14u||followIds[at]==15u||
                            gpuIds[at]==6u||gpuIds[at]==13u||
                            gpuIds[at]==14u||gpuIds[at]==15u)&&
                            followIds[at]!=gpuIds[at])++ownerMismatch;
                    fprintf(stderr,"ARROW_FOLLOW_GPU_OWNER_MISMATCH=%u\n",ownerMismatch);
                    REQUIRE(!ownerMismatch,"Arrow second flight CPU/GPU object owners");
                    dm1_modern_backend_register(NULL,NULL);
                    dm1_modern_gl_destroy(&arrowGl);
                    SDL_GL_DestroyContext(context);
                    SDL_DestroyWindow(window);
                }
#endif
            }
        }
        REQUIRE(dispatched,"ordinary source projectile idle dispatch");
        fprintf(stderr,"projectile idle tick=%u targetHP=%u active=%d C49=%d\n",(unsigned)s.world.gameTick,
                g->health[0],s.world.projectiles.entries[index].reserved3,move_events(&s,index));
    }
    if(getenv("FIRESTAFF_DM1_ARROW_PROJECTILE_HOST_PROBE")) {
        static uint16_t retiredIds[448u*272u];
        int oldMode=s.presentationMode;
        s.presentationMode=M12_PRESENTATION_V22_MODERN;
        int admitted=M11_MainLoop_TestPresentDm1ModernScene(&s,frame);
        s.presentationMode=oldMode;
        if(admitted) {
            REQUIRE(M11_MainLoop_TestCopyDm1ModernMaterialIds(
                retiredIds,448u*272u),"retired Arrow owner readback");
            for(size_t at=0;at<448u*272u;at++)
                REQUIRE(retiredIds[at]!=15u,"retired Arrow excludes projectile");
        }
    }
    REQUIRE(g->health[0]<hp&&word(s.world.things->rawThingData[THING_TYPE_GROUP]+2*16+6)==g->health[0],
            "actual original projectile damage agrees in raw and decoded Screamer health");
    int liveGroup=locate(&s,0x1002,&gx,&gy);
    int floorArrowOwners=floor_owners(&s,0x1415);
    int groupArrowOwners=group_owners(&s,0x1415);
    fprintf(stderr,"post-impact hp=%u liveGroup=%d floorArrow=%d groupArrow=%d championArrow=%d projectileActive=%d C49=%d\n",
            g->health[0],liveGroup,floorArrowOwners,groupArrowOwners,
            inventory_owners(&s,0x1415),s.world.projectiles.entries[index].reserved3,
            move_events(&s,index));
    REQUIRE(g->health[0]>0&&liveGroup&&move_events(&s,index)==0&&
            s.world.things->projectiles[index].next==THING_NONE&&floorArrowOwners==0&&
            groupArrowOwners==1&&inventory_owners(&s,0x1415)==0,
            "source nonlethal impact retires C14/C49 and attaches the original Arrow to one Screamer group owner");
    puts("PASS original PC34 UI Arrow -> raw C14/C49 -> actual nonlethal Screamer damage and ownership");result=0;
done:
    M11_Audio_Shutdown(&s.audioState);return result;
}

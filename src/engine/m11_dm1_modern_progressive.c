#include "m11_dm1_modern_progressive.h"
#include "dm1_modern_scene.h"
#include "dm1_modern_hdri.h"
#include "dm1_modern_backend_registry.h"
#include "dm1_modern_scene_default.h"
#include "menu_startup_m12.h"
#include "render_sdl_m11.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { SOURCE_W = 224, SOURCE_H = 136, SCALE = 4,
       W = SOURCE_W * SCALE, H = SOURCE_H * SCALE,
       OUT_W = 320 * SCALE, OUT_H = 200 * SCALE, VIEW_Y = 33,
       BASE_W = 640, BASE_H = 400 };

/* Scale only the unsupported source lane. Treat a neighbor owned by a
 * relit surface as the center pixel, so EPX cannot import its color or
 * expand source ownership across the boundary. */
static void progressive_source_epx(uint8_t *out,const uint8_t *owner,
                                  const uint8_t *indexed)
{
    for(int y=0;y<SOURCE_H;y++)for(int x=0;x<SOURCE_W;x++){
        size_t at=(size_t)y*SOURCE_W+(unsigned)x;
        uint8_t e=indexed[(y+VIEW_Y)*320+x],b=e,d=e,f=e,h=e;
        uint8_t q[4]={e,e,e,e};
        if(owner[at]==0){
            if(y>0 && !owner[at-SOURCE_W]) b=indexed[(y+VIEW_Y-1)*320+x];
            if(x>0 && !owner[at-1]) d=indexed[(y+VIEW_Y)*320+x-1];
            if(x+1<SOURCE_W && !owner[at+1]) f=indexed[(y+VIEW_Y)*320+x+1];
            if(y+1<SOURCE_H && !owner[at+SOURCE_W]) h=indexed[(y+VIEW_Y+1)*320+x];
            if(d==b && d!=h && b!=f) q[0]=d;
            if(b==f && b!=d && f!=h) q[1]=f;
            if(d==h && d!=b && h!=f) q[2]=d;
            if(h==f && d!=h && b!=f) q[3]=f;
        }
        size_t dst=(size_t)y*2u*(SOURCE_W*2u)+(unsigned)x*2u;
        out[dst]=q[0];out[dst+1]=q[1];
        out[dst+SOURCE_W*2]=q[2];out[dst+SOURCE_W*2+1]=q[3];
    }
}

/* This is deliberately separate from full scene admission. The source writer
 * page determines which pixels can be relit. All other pixels are copied
 * from the final source frame after postprocessing, in source draw order. */
int M11_Dm1ModernProgressiveCompose(const M11_GameViewState *view,
    const uint8_t *indexed, uint8_t *rgba, size_t capacity)
{
    static float hdr[W*H*3], depth[W*H], normals[W*H*3], velocity[W*H*2];
    static float scratch[W*H*3];
    static uint16_t ids[W*H];
    static uint8_t owner[SOURCE_W*SOURCE_H], luminance[SOURCE_W*SOURCE_H];
    static uint8_t viewport[W*H*4], base[BASE_W*BASE_H*4];
    static uint8_t sourceEpx[SOURCE_W*SOURCE_H*4];
    Dm1ModernFrame frame = {W,H,hdr,depth,normals,velocity,ids};
    Dm1ModernPostFx fx = {0.12f,1.0f,0.20f,0.15f,0,0.0f,0.0f,1};
    static Dm1ModernScene scene;
    static float atriumPixels[DM1_MODERN_ATRIUM_FLOATS];
    static Dm1ModernEnvironment atrium;
    static Dm1ModernSpecularEnvironment specular;
    static int environmentAttempted, environmentReady, specularReady;
    Dm1ModernCamera camera = {0};
    uint8_t palette[256][3];
    const struct DungeonDatState_Compat *dungeon;
    const struct DungeonMapDesc_Compat *map;
    const struct DungeonMapTiles_Compat *tiles;
    int mapIndex, direction, gpuPresented=0;
    if (!view || !indexed || !rgba || capacity < OUT_W*OUT_H*4u ||
        view->presentationMode != M12_PRESENTATION_V22_MODERN ||
        strcmp(view->sourceId,"dm1") || !(dungeon=view->world.dungeon) ||
        !dungeon->loaded || !dungeon->maps || !dungeon->tiles ||
        !M11_GameView_CopyDm1ModernProgressiveOwnership(view,owner,sizeof(owner)) ||
        !M11_Render_CopyIndexedPaletteRgb8(palette))
        return 0;
    mapIndex=view->world.party.mapIndex;
    if(mapIndex<0 || mapIndex>=dungeon->header.mapCount) return 0;
    map=&dungeon->maps[mapIndex]; tiles=&dungeon->tiles[mapIndex];
    if(!tiles->squareData || map->width<1 || map->height<1 ||
       map->width>DM1_MODERN_GRID_SIZE || map->height>DM1_MODERN_GRID_SIZE ||
       view->world.party.mapX<0 || view->world.party.mapX>=map->width ||
       view->world.party.mapY<0 || view->world.party.mapY>=map->height) return 0;
    dm1_modern_scene_init(&scene);
    scene.sourceSmoothSurfaces=1;
    scene.primitiveContactShadowStrength=0.6f;
    scene.creatureMeshDetailStrength=0.8f;
    if(!environmentAttempted){
        environmentAttempted=1;
        environmentReady=dm1_modern_hdri_make_atrium(atriumPixels,
            DM1_MODERN_ATRIUM_FLOATS,&atrium);
        if(environmentReady)
            specularReady=dm1_modern_specular_environment_build(
                &specular,&atrium,scene.environmentColor);
    }
    if(environmentReady){
        scene.environment=atrium;
        if(specularReady)scene.specularEnvironment=&specular;
    }
    for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++){
        int solid=1; unsigned kind=0;
        if(x<map->width && z<map->height){
            unsigned square=tiles->squareData[x*map->height+z];
            unsigned element=(square&DUNGEON_SQUARE_MASK_TYPE)>>5;
            kind=element==DUNGEON_ELEMENT_PIT?((square&8u)?2u:1u):
                 element==DUNGEON_ELEMENT_STAIRS?3u:
                 element==DUNGEON_ELEMENT_DOOR?(((square&7u)==0u||(square&7u)==5u)?1u:4u):
                 (element==DUNGEON_ELEMENT_CORRIDOR||element==DUNGEON_ELEMENT_TELEPORTER)?1u:0u;
            solid=kind==0u || kind==4u;
        }
        if(!dm1_modern_scene_set_cell(&scene,x,z,solid,kind==4u?3u:0u)) return 0;
        scene.sourceClass[z][x]=(uint8_t)kind;
    }
    direction=view->world.party.direction&3;
    camera.x=view->world.party.mapX+0.5f;
    camera.z=view->world.party.mapY+0.5f;
    camera.yawRadians=(direction-1)*1.570796327f;
    camera.fieldOfViewRadians=1.10f;
    camera.previousX=camera.x; camera.previousZ=camera.z;
    camera.previousYawRadians=camera.yawRadians;
    if(dm1_modern_source_feature_requested(view->presentationMode,
            getenv("FIRESTAFF_DM1_MODERN_SOURCE_LOCAL_LIGHT"),
            getenv("FIRESTAFF_DM1_MODERN_3D"))){
        /* ReDMCSB PANEL.C F0337 combines torch and magical light.
         * Use the same bounded presentation emitter as the full scene. */
        int light=M11_GameView_GetLightLevel(view);
        if(light>0){
            float strength=fminf((float)light/100.0f,1.0f);
            float fxDir=cosf(camera.yawRadians),fzDir=sinf(camera.yawRadians);
            scene.pointLightPosition[0]=camera.x+0.12f*fxDir-0.10f*fzDir;
            scene.pointLightPosition[1]=0.15f;
            scene.pointLightPosition[2]=camera.z+0.12f*fzDir+0.10f*fxDir;
            scene.pointLightColor[0]=1.0f;
            scene.pointLightColor[1]=0.72f;
            scene.pointLightColor[2]=0.42f;
            scene.pointLightIntensity=0.15f*strength;
            scene.pointLightRadius=3.0f+2.0f*strength;
            scene.pointLightPhysical=1;
            scene.pointShadowSoftnessRadians=0.035f;
        }
    }
    scene.sourceSurfaceOwner=owner; scene.sourceSurfaceOwnerStride=SOURCE_W;
    if(!dm1_modern_source_luminance_build(luminance,SOURCE_W,owner,SOURCE_W,
            indexed+VIEW_Y*320,320,palette)) return 0;
    scene.sourceSurfaceLuminance=luminance;
    /* Use the registered GPU presenter when available. It shares the strict
     * presenter's adapter, so reset temporal history for this partial scene.
     * A failed render or present always rebuilds a complete CPU frame. */
    if(dm1_modern_gpu_requested(view->presentationMode,
            getenv("FIRESTAFF_DM1_MODERN_3D"),getenv("FIRESTAFF_DM1_MODERN_GPU")) &&
       dm1_modern_backend_can_render_materials() && dm1_modern_backend_can_present() &&
       dm1_modern_backend_render_materials(&scene,&camera,1u,&frame))
        gpuPresented=dm1_modern_backend_present(&scene,&camera,viewport,W*4,
                                                1.0f,&fx,0.0f,1);
    if(!gpuPresented &&
       (!dm1_modern_scene_render(&scene,&camera,&frame) ||
        !dm1_modern_postprocess(&frame,scratch,&fx) ||
        !dm1_modern_tonemap_rgba8(&frame,viewport,W*4,1.0f))) return 0;
    /* Preserve the source HUD's established EPX treatment at the same
     * native output scale as the full Modern presenter. */
    if(!M11_Render_ExpandEpxIndexedRGBA(indexed,320,200,base,BASE_W*4))
        return 0;
    for(int y=0;y<OUT_H;y++)for(int x=0;x<OUT_W;x++)
        memcpy(rgba+((size_t)y*OUT_W+(unsigned)x)*4u,
               base+((size_t)(y/2)*BASE_W+(unsigned)(x/2))*4u,4u);
    progressive_source_epx(sourceEpx,owner,indexed);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        size_t src=(size_t)(y/SCALE)*SOURCE_W+(unsigned)(x/SCALE);
        size_t dst=((size_t)(y+VIEW_Y*SCALE)*OUT_W+(unsigned)x)*4u;
        if(owner[src]) memcpy(rgba+dst,viewport+((size_t)y*W+(unsigned)x)*4u,4u);
        else {
            unsigned index=sourceEpx[(size_t)(y/2)*(SOURCE_W*2)+(unsigned)(x/2)];
            memcpy(rgba+dst,palette[index],3u);
            rgba[dst+3u]=255u;
        }
    }
    return 1;
}

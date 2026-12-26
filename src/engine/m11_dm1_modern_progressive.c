#include "m11_dm1_modern_progressive.h"
#include "dm1_modern_scene.h"
#include "menu_startup_m12.h"
#include "render_sdl_m11.h"

#include <math.h>
#include <string.h>

enum { SOURCE_W = 224, SOURCE_H = 136, SCALE = 2,
       W = SOURCE_W * SCALE, H = SOURCE_H * SCALE,
       OUT_W = 320 * SCALE, OUT_H = 200 * SCALE, VIEW_Y = 33 };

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
    static uint8_t viewport[W*H*4];
    Dm1ModernFrame frame = {W,H,hdr,depth,normals,velocity,ids};
    Dm1ModernPostFx fx = {0.12f,1.0f,0.20f,0.15f,0,0.0f,0.0f,1};
    Dm1ModernScene scene;
    Dm1ModernCamera camera = {0};
    uint8_t palette[256][3];
    const struct DungeonDatState_Compat *dungeon;
    const struct DungeonMapDesc_Compat *map;
    const struct DungeonMapTiles_Compat *tiles;
    int mapIndex, direction;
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
    scene.sourceSurfaceOwner=owner; scene.sourceSurfaceOwnerStride=SOURCE_W;
    if(!dm1_modern_source_luminance_build(luminance,SOURCE_W,owner,SOURCE_W,
            indexed+VIEW_Y*320,320,palette)) return 0;
    scene.sourceSurfaceLuminance=luminance;
    if(!dm1_modern_scene_render(&scene,&camera,&frame) ||
       !dm1_modern_postprocess(&frame,scratch,&fx) ||
       !dm1_modern_tonemap_rgba8(&frame,viewport,W*4,1.0f) ||
       !M11_Render_ExpandEpxIndexedRGBA(indexed,320,200,rgba,OUT_W*4))
        return 0;
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        size_t src=(size_t)(y/SCALE)*SOURCE_W+(unsigned)(x/SCALE);
        size_t dst=((size_t)(y+VIEW_Y*SCALE)*OUT_W+(unsigned)x)*4u;
        if(owner[src]) memcpy(rgba+dst,viewport+((size_t)y*W+(unsigned)x)*4u,4u);
        else {
            unsigned index=indexed[(VIEW_Y+y/SCALE)*320+x/SCALE];
            memcpy(rgba+dst,palette[index],3u);
            rgba[dst+3u]=255u;
        }
    }
    return 1;
}

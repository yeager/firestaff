#include "dm1_modern_reviewed_assets.h"
#include "dm1_v22_finished_art_material_gate_pc34.h"
#include "dm1_v22_shapes.h"
#include "dm1/v2/modern/dm1_v22_asset_pipeline.h"

#include <stdlib.h>
#include <string.h>

int dm1_modern_reviewed_assets_load(Dm1ModernReviewedAssets *assets,
                                    const DM1_V22_RealArtRuntimeGate_PC34 *gate){
    static const DM1_V22_FamgSlot slots[3]={
        DM1_V22_FAMG_WALL_D3_CARVED,
        DM1_V22_FAMG_FLOOR_PLAIN,
        DM1_V22_FAMG_DOOR_FRONT
    };
    int id,loaded=0;
    if(!assets)return 0;
    memset(assets,0,sizeof(*assets));
    if(!gate||!gate->admitted||!gate->manifest_path[0]||
       strcmp(gate->manifest_path,dm1_v22_famg_get_manifest_path())!=0)return 0;
    for(id=0;id<3;id++){
        DM1_V22_FamgSlotInfo info;
        const M11_V22_Material *material=m11_v22_material_get(id);
        void *decoded=NULL;
        size_t bytes=0;
        int width=0,height=0,x,y,c;
        if(!material||material->diffuse_texture_id<0||
           !dm1_v22_famg_get_slot_info(slots[id],&info)||
           info.classification!=DM1_V22_FAMG_CLASS_REAL||
           !info.png_header_valid||info.width<1||info.height<1||
           info.width>2048||info.height>2048)continue;
        if(!dm1_v22_decode_png_rgba(info.resolved_path,&width,&height,
                                    &decoded,&bytes))continue;
        if(width!=info.width||height!=info.height||
           bytes!=(size_t)width*height*4){free(decoded);continue;}
        for(y=0;y<DM1_MODERN_REVIEWED_TILE_SIZE;y++)
            for(x=0;x<DM1_MODERN_REVIEWED_TILE_SIZE;x++){
                const uint8_t *source=(const uint8_t *)decoded+
                    ((size_t)(y*height/DM1_MODERN_REVIEWED_TILE_SIZE)*width+
                     x*width/DM1_MODERN_REVIEWED_TILE_SIZE)*4;
                uint8_t *target=assets->rgba[id]+
                    ((size_t)y*DM1_MODERN_REVIEWED_TILE_SIZE+x)*4;
                for(c=0;c<4;c++)target[c]=source[c];
            }
        free(decoded);
        assets->texture[id]=(Dm1ModernTexture){assets->rgba[id],
            DM1_MODERN_REVIEWED_TILE_SIZE,DM1_MODERN_REVIEWED_TILE_SIZE,
            DM1_MODERN_REVIEWED_TILE_SIZE*4};
        assets->sourceId[id]=material->diffuse_texture_id;
        assets->loaded[id]=1;
        loaded++;
    }
    return loaded;
}

int dm1_modern_reviewed_texture(void *context,int sourceId,
                                 Dm1ModernTexture *output){
    Dm1ModernReviewedAssets *assets=(Dm1ModernReviewedAssets *)context;
    int id;
    if(!assets||!output)return 0;
    for(id=0;id<3;id++)if(assets->loaded[id]&&assets->sourceId[id]==sourceId){
        *output=assets->texture[id];
        return 1;
    }
    return 0;
}

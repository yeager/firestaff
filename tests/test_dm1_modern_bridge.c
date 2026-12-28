#include "dm1_modern_scene_bridge.h"
#include "dm1_v22_shapes.h"
#include "dm1_v2_viewport_renderer_pc34.h"

#include <assert.h>
#include <math.h>
#include <stddef.h>

/* The shape library needs this view index helper. The test only uses the D0
 * center square, so the production viewport module is not otherwise needed. */
DM1_V2_ViewSquare dm1_v2_vp_square_id(int depth,int lateral){
    (void)depth;(void)lateral;
    return DM1_V2_VIEW_SQUARE_D0C;
}

static int reviewed_texture(void *context,int sourceId,Dm1ModernTexture *output){
    static const uint8_t pixel[4]={180,170,160,255};
    (void)context;
    if(sourceId<0)return 0;
    *output=(Dm1ModernTexture){pixel,1,1,4};
    return 1;
}

int main(void){
    Dm1ModernScene scene;
    static const uint8_t pixel[4]={180,170,160,255};
    int wall, floor, door;
    dm1_modern_scene_init(&scene);
    scene.materials[0].metallicMap=(Dm1ModernTexture){pixel,1,1,4};
    assert(dm1_modern_scene_bind_v22_materials(&scene,NULL,NULL));
    assert(!scene.materials[0].metallicMap.rgba8);
    for(int id=0;id<3;id++){
        const Dm1ModernMaterial *m=&scene.materials[id];
        const Dm1ModernTexture *maps[]={&m->albedo,&m->normal,&m->roughnessMap};
        for(int channel=0;channel<3;channel++){
            assert(maps[channel]->rgba8);
            assert(maps[channel]->width==DM1_MODERN_SURFACE_TILE_SIZE);
            assert(maps[channel]->height==DM1_MODERN_SURFACE_TILE_SIZE);
            assert(maps[channel]->strideBytes==DM1_MODERN_SURFACE_TILE_SIZE*4);
        }
    }
    assert(fabsf(scene.materials[0].roughness-m11_v22_material_get(0)->roughness)<0.0001f);
    assert(fabsf(scene.materials[1].roughness-m11_v22_material_get(1)->roughness)<0.0001f);
    assert(fabsf(scene.materials[2].metallic-m11_v22_material_get(2)->metallic)<0.0001f);
    wall=m11_v22_shape_for_cell(0x00,0,0,0).material_id;
    floor=m11_v22_shape_for_cell(0x20,0,0,0).material_id;
    door=m11_v22_shape_for_cell(0x80,0,0,0).material_id;
    assert(wall>=0&&floor>=0&&door>=0);
    assert(dm1_modern_scene_set_source_cell(&scene,4,4,0x00,1));
    assert(dm1_modern_scene_set_source_cell(&scene,5,4,0x20,0));
    assert(dm1_modern_scene_set_source_cell(&scene,6,4,0x80,1));
    assert(scene.solid[4][4]&&scene.materialId[4][4]==wall);
    assert(!scene.solid[4][5]&&scene.materialId[4][5]==floor);
    assert(scene.solid[4][6]&&scene.materialId[4][6]==door);
    assert(scene.sourceClass[4][4]==0&&scene.sourceClass[4][5]==1&&
           scene.sourceClass[4][6]==4);
    assert(dm1_modern_scene_set_source_cell(&scene,6,4,0x80,0));
    assert(!scene.solid[4][6]);
    assert(dm1_modern_scene_set_source_cell(&scene,7,4,0x40,0));
    assert(dm1_modern_scene_set_source_cell(&scene,8,4,0x60,0));
    assert(scene.sourceClass[4][7]==2&&scene.sourceClass[4][8]==3);
    assert(dm1_modern_scene_bind_v22_materials(&scene,reviewed_texture,NULL));
    assert(scene.materials[0].albedo.width==1);
    assert(scene.materials[0].normal.width==DM1_MODERN_SURFACE_TILE_SIZE);
    assert(scene.materials[0].roughnessMap.width==DM1_MODERN_SURFACE_TILE_SIZE);
    return 0;
}

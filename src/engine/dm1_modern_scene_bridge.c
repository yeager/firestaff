#include "dm1_modern_scene_bridge.h"
#include "dm1_v22_shapes.h"

#include <stddef.h>

/* Small deterministic procedural detail is used only where no reviewed
 * source normal or roughness surface exists. These are not source artwork. */
static const uint8_t fallbackNormal[16] = {
    128,128,255,255, 131,125,255,255,
    125,131,255,255, 128,128,255,255
};
static const float fallbackColor[6][3] = {
    {0.46f,0.43f,0.38f}, /* existing V2.2 stone wall ID 0 */
    {0.28f,0.25f,0.22f}, /* stone floor ID 1 */
    {0.41f,0.28f,0.18f}, /* door ID 2 */
    {0.55f,0.56f,0.58f}, /* metal ID 3 */
    {0.32f,0.30f,0.58f}, /* magical ID 4 */
    {0.48f,0.69f,0.75f}  /* crystal ID 5 */
};

static int resolve(Dm1ModernTextureResolver resolver,void *context,
                   int sourceId,Dm1ModernTexture *output){
    Dm1ModernTexture candidate={0};
    if(sourceId<0||!resolver||!resolver(context,sourceId,&candidate)||
       !candidate.rgba8||candidate.width<1||candidate.height<1||
       candidate.strideBytes<candidate.width*4)return 0;
    *output=candidate;
    return 1;
}

int dm1_modern_scene_bind_v22_materials(Dm1ModernScene *scene,
                                         Dm1ModernTextureResolver resolver,
                                         void *context){
    int count,id,channel;
    if(!scene)return 0;
    count=m11_v22_material_count();
    if(count<3||count>DM1_MODERN_MATERIAL_CAPACITY)return 0;
    for(id=0;id<count;id++){
        const M11_V22_Material *source=m11_v22_material_get(id);
        Dm1ModernMaterial *target=&scene->materials[id];
        if(!source)return 0;
        for(channel=0;channel<3;channel++)
            target->baseColor[channel]=id<6?fallbackColor[id][channel]:0.5f;
        target->roughness=source->roughness;
        target->metallic=source->metallic;
        /* Rebinding source materials discards any earlier preview pack. */
        target->metallicMap=(Dm1ModernTexture){0};
        if(id<3){
            target->albedo=(Dm1ModernTexture){scene->proceduralAlbedo[id],
                DM1_MODERN_SURFACE_TILE_SIZE,DM1_MODERN_SURFACE_TILE_SIZE,
                DM1_MODERN_SURFACE_TILE_SIZE*4};
            target->normal=(Dm1ModernTexture){scene->proceduralNormal[id],
                DM1_MODERN_SURFACE_TILE_SIZE,DM1_MODERN_SURFACE_TILE_SIZE,
                DM1_MODERN_SURFACE_TILE_SIZE*4};
            target->roughnessMap=(Dm1ModernTexture){scene->proceduralSurfaceRoughness[id],
                DM1_MODERN_SURFACE_TILE_SIZE,DM1_MODERN_SURFACE_TILE_SIZE,
                DM1_MODERN_SURFACE_TILE_SIZE*4};
        }else{
            target->albedo=(Dm1ModernTexture){0};
            target->normal=(Dm1ModernTexture){0};
            target->roughnessMap=(Dm1ModernTexture){0};
        }
        (void)resolve(resolver,context,source->diffuse_texture_id,&target->albedo);
        if(!resolve(resolver,context,source->normal_texture_id,&target->normal)&&id>=3)
            target->normal=(Dm1ModernTexture){fallbackNormal,2,2,8};
        if(!resolve(resolver,context,source->specular_texture_id,&target->roughnessMap)&&id>=3){
            static const int variation[4]={-3,3,2,-2};
            int texelIndex,base=(int)(source->roughness*255.0f+0.5f);
            for(texelIndex=0;texelIndex<4;texelIndex++){
                int value=base+variation[texelIndex];
                if(value<0)value=0;
                if(value>255)value=255;
                scene->proceduralRoughness[id][texelIndex*4]=(uint8_t)value;
                scene->proceduralRoughness[id][texelIndex*4+1]=(uint8_t)value;
                scene->proceduralRoughness[id][texelIndex*4+2]=(uint8_t)value;
                scene->proceduralRoughness[id][texelIndex*4+3]=255;
            }
            target->roughnessMap=(Dm1ModernTexture){scene->proceduralRoughness[id],2,2,8};
        }
    }
    scene->floorMaterialId=1;
    scene->ceilingMaterialId=0;
    return 1;
}

int dm1_modern_scene_set_source_cell(Dm1ModernScene *scene,int x,int z,
                                      unsigned char sourceSquare,int isBlocking){
    int sourceType=(sourceSquare>>5)&7;
    M11_V22_ShapeParams shape;
    int solid;
    if(!scene)return 0;
    shape=m11_v22_shape_for_cell(sourceSquare,0,0,0);
    if(shape.material_id<0||shape.material_id>=DM1_MODERN_MATERIAL_CAPACITY)return 0;
    /* Only the game runtime may decide whether a door/fake wall blocks. */
    solid=sourceType==0?1:(sourceType==4||sourceType==6?isBlocking:0);
    if(!dm1_modern_scene_set_cell(scene,x,z,solid,(unsigned)shape.material_id))return 0;
    scene->sourceClass[z][x]=(uint8_t)sourceType;
    return 1;
}

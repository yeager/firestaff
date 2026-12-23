#include "dm1_modern_scene.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { W=448,H=272,N=W*H };

static int allocate(Dm1ModernFrame *frame){
 frame->width=W;frame->height=H;
 frame->hdrRgb=calloc(N*3,sizeof(float));
 frame->depth=calloc(N,sizeof(float));
 frame->normalXyz=calloc(N*3,sizeof(float));
 frame->velocityXy=calloc(N*2,sizeof(float));
 frame->materialId=calloc(N,sizeof(uint16_t));
 return frame->hdrRgb&&frame->depth&&frame->normalXyz&&
        frame->velocityXy&&frame->materialId;
}

static void release(Dm1ModernFrame *frame){
 free(frame->hdrRgb);free(frame->depth);free(frame->normalXyz);
 free(frame->velocityXy);free(frame->materialId);
}

static double render_milliseconds(Dm1ModernScene *scene,
                                   const Dm1ModernCamera *camera,
                                   Dm1ModernFrame *frame){
 clock_t start=clock();int run;
 for(run=0;run<16;run++)assert(dm1_modern_scene_render(scene,camera,frame));
 return (double)(clock()-start)*1000.0/(CLOCKS_PER_SEC*16.0);
}

int main(void){
 static const uint8_t sourceSprite[16]={
   240,170,75,255, 75,110,220,255,
   85,180,90,255, 175,125,65,255};
 Dm1ModernScene *scene=malloc(sizeof(*scene));
 Dm1ModernCamera camera={0};
 Dm1ModernFrame flat={0},mapped={0};
 Dm1ModernPrimitive primitive={0};
 Dm1ModernTexture normal,roughness;
 double flatMs,mappedMs,error=0.0;
 uint8_t *flatLdr=malloc(N*4),*mappedLdr=malloc(N*4);
 int material,pixel,changed=0,ldrChanged=0;
 assert(scene&&flatLdr&&mappedLdr&&allocate(&flat)&&allocate(&mapped));
 dm1_modern_scene_init(scene);
 camera.x=5.5f;camera.z=5.5f;
 camera.previousX=camera.x;camera.previousZ=camera.z;
 camera.fieldOfViewRadians=1.1f;
 assert(dm1_modern_scene_set_cell(scene,8,5,1,0));
 for(material=3;material<=5;material++){
  Dm1ModernMaterial *m=&scene->materials[material];
  int visible=0;double radiance=0.0;
  assert(m->baseColor[0]==0.56f&&m->baseColor[1]==0.45f&&
         m->baseColor[2]==0.30f);
  assert(m->albedo.rgba8&&m->normal.rgba8&&m->roughnessMap.rgba8);
  scene->primitiveCount=0;
  primitive=(Dm1ModernPrimitive){0};
  primitive.kind=material==3?DM1_MODERN_PROJECTILE:
      material==4?DM1_MODERN_CREATURE:DM1_MODERN_ITEM;
  primitive.x=6.5f;primitive.z=5.5f;
  primitive.previousX=primitive.x;primitive.previousZ=primitive.z;
  primitive.width=0.5f;primitive.height=0.8f;
  primitive.materialId=(uint8_t)material;
  assert(dm1_modern_scene_add_primitive(scene,&primitive));
  assert(dm1_modern_scene_render(scene,&camera,&flat));
  for(pixel=0;pixel<N;pixel++)if(flat.materialId[pixel]==material){
   visible++;
   radiance+=flat.hdrRgb[pixel*3]+flat.hdrRgb[pixel*3+1]+
             flat.hdrRgb[pixel*3+2];
  }
  assert(visible>0&&radiance>0.0);
 }
 assert(scene->materials[6].baseColor[0]==1.0f&&
        scene->materials[6].roughness==0.85f&&
        scene->materials[6].albedo.rgba8==NULL);
 normal=scene->materials[6].normal;
 roughness=scene->materials[6].roughnessMap;
 assert(normal.rgba8==scene->sourceItemNormal&&normal.width==1&&
        normal.height==1&&normal.rgba8[2]==255);
 assert(roughness.rgba8==scene->sourceItemRoughness&&
        roughness.width==1&&roughness.height==1&&
        roughness.rgba8[0]==217);
 scene->primitiveCount=0;
 primitive=(Dm1ModernPrimitive){0};
 primitive.kind=DM1_MODERN_ITEM;
 primitive.x=6.5f;primitive.z=5.5f;
 primitive.previousX=primitive.x;primitive.previousZ=primitive.z;
 primitive.width=0.5f;primitive.height=0.8f;
 primitive.materialId=6;
 primitive.sprite=(Dm1ModernTexture){sourceSprite,2,2,8};
 assert(dm1_modern_scene_add_primitive(scene,&primitive));
 scene->materials[6].normal=(Dm1ModernTexture){0};
 scene->materials[6].roughnessMap=(Dm1ModernTexture){0};
 flatMs=render_milliseconds(scene,&camera,&flat);
 scene->materials[6].normal=normal;
 scene->materials[6].roughnessMap=roughness;
 mappedMs=render_milliseconds(scene,&camera,&mapped);
 for(pixel=0;pixel<N;pixel++){
  int channel;
  assert(flat.materialId[pixel]==mapped.materialId[pixel]);
  assert(flat.depth[pixel]==mapped.depth[pixel]);
  if(mapped.materialId[pixel]==6)changed++;
  for(channel=0;channel<3;channel++)
   error+=fabs((double)flat.hdrRgb[pixel*3+channel]-
               mapped.hdrRgb[pixel*3+channel]);
 }
 assert(changed>0&&error/(N*3)<0.005);
 assert(dm1_modern_tonemap_rgba8(&flat,flatLdr,W*4,1.0f));
 assert(dm1_modern_tonemap_rgba8(&mapped,mappedLdr,W*4,1.0f));
 for(pixel=0;pixel<N*4;pixel++)ldrChanged+=flatLdr[pixel]!=mappedLdr[pixel];
 assert(ldrChanged<100);
 printf("Object PBR source item flat-vs-neutral HDR MAE %.7f; pixels %d; LDR channels changed %d; scalar %.3f ms; mapped %.3f ms\n",
     error/(N*3),changed,ldrChanged,flatMs,mappedMs);
 free(flatLdr);free(mappedLdr);
 release(&flat);release(&mapped);free(scene);
 return 0;
}

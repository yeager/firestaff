#include "dm1_modern_scene.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
int main(void) {
 enum { W=64,H=48,N=W*H };
 Dm1ModernScene scene,second; Dm1ModernCamera camera={0}; Dm1ModernFrame frame={0};
 Dm1ModernPostFx post={0}; float *scratch,*baseline;
 Dm1ModernTemporalHistory history={0};
 unsigned char rgba[N*4]; int i, sawWall=0, sawFloor=0, sawVelocity=0, sawPrimitive=0;
 Dm1ModernPrimitive primitive={0};
 float plainDepth,pitDepth,stairDepth;
 dm1_modern_scene_init(&scene);
 dm1_modern_scene_init(&second);
 for(i=0;i<3;i++){
  int pixel,albedoDiff=0,normalDiff=0,roughnessDiff=0;
  assert(scene.materials[i].albedo.width==DM1_MODERN_PROCEDURAL_TILE_SIZE);
  assert(memcmp(scene.proceduralAlbedo[i],second.proceduralAlbedo[i],
                sizeof(scene.proceduralAlbedo[i]))==0);
  assert(memcmp(scene.proceduralNormal[i],second.proceduralNormal[i],
                sizeof(scene.proceduralNormal[i]))==0);
  assert(memcmp(scene.proceduralSurfaceRoughness[i],second.proceduralSurfaceRoughness[i],
                sizeof(scene.proceduralSurfaceRoughness[i]))==0);
  for(pixel=1;pixel<DM1_MODERN_PROCEDURAL_TILE_SIZE*DM1_MODERN_PROCEDURAL_TILE_SIZE;pixel++){
   albedoDiff|=scene.proceduralAlbedo[i][pixel*4]!=scene.proceduralAlbedo[i][0];
   normalDiff|=scene.proceduralNormal[i][pixel*4]!=scene.proceduralNormal[i][0];
   roughnessDiff|=scene.proceduralSurfaceRoughness[i][pixel*4]!=
       scene.proceduralSurfaceRoughness[i][0];
  }
  assert(albedoDiff&&normalDiff&&roughnessDiff);
 }
 for(i=0;i<3;i++){
  int pixel,normalDiff=0,roughnessDiff=0;
  assert(scene.materials[i+3].albedo.width==DM1_MODERN_PROCEDURAL_TILE_SIZE);
  assert(scene.materials[i+3].normal.width==DM1_MODERN_PROCEDURAL_TILE_SIZE);
  assert(scene.materials[i+3].roughnessMap.width==DM1_MODERN_PROCEDURAL_TILE_SIZE);
  assert(memcmp(scene.proceduralObjectNormal[i],second.proceduralObjectNormal[i],
                sizeof(scene.proceduralObjectNormal[i]))==0);
  assert(memcmp(scene.proceduralObjectRoughness[i],second.proceduralObjectRoughness[i],
                sizeof(scene.proceduralObjectRoughness[i]))==0);
  for(pixel=1;pixel<DM1_MODERN_PROCEDURAL_TILE_SIZE*DM1_MODERN_PROCEDURAL_TILE_SIZE;pixel++){
   normalDiff|=scene.proceduralObjectNormal[i][pixel*4]!=
       scene.proceduralObjectNormal[i][0];
   roughnessDiff|=scene.proceduralObjectRoughness[i][pixel*4]!=
       scene.proceduralObjectRoughness[i][0];
  }
  assert(normalDiff&&roughnessDiff);
 }
 assert(scene.materials[3].roughness<scene.materials[5].roughness);
 assert(scene.materials[5].roughness<scene.materials[4].roughness);
 for(i=3;i<7;i++) assert(dm1_modern_scene_set_cell(&scene,8,i,1,0));
 camera.x=5.5f;camera.z=5.5f;camera.previousX=5.3f;camera.previousZ=5.5f;
 camera.fieldOfViewRadians=1.1f;
 frame.width=W;frame.height=H;
 frame.hdrRgb=calloc(N*3,sizeof(float));frame.depth=calloc(N,sizeof(float));
 frame.normalXyz=calloc(N*3,sizeof(float));frame.velocityXy=calloc(N*2,sizeof(float));
 frame.materialId=calloc(N,sizeof(unsigned short));
 assert(frame.hdrRgb&&frame.depth&&frame.normalXyz&&frame.velocityXy&&frame.materialId);
 assert(dm1_modern_scene_render(&scene,&camera,&frame));
 assert(dm1_modern_tonemap_rgba8(&frame,rgba,W*4,1.0f));
 for(i=0;i<N;i++){
  assert(isfinite(frame.depth[i])&&frame.depth[i]>0.0f);
  assert(isfinite(frame.hdrRgb[i*3])&&isfinite(frame.normalXyz[i*3]));
  assert(isfinite(frame.velocityXy[i*2]));
  sawWall|=frame.materialId[i]==0;sawFloor|=frame.materialId[i]==1;
  sawVelocity|=fabsf(frame.velocityXy[i*2])>0.01f;
  assert(rgba[i*4+3]==255);
 }
 assert(sawWall&&sawFloor&&sawVelocity);
 {
  float stoneCenter=frame.hdrRgb[((H/2)*W+W/2)*3];
  int left=W,right=-1,x;
  assert(dm1_modern_scene_set_cell(&scene,8,5,1,2));
  scene.sourceClass[5][8]=4;
  assert(dm1_modern_scene_render(&scene,&camera,&frame));
  assert(frame.materialId[(H/2)*W+W/2]==2);
  assert(frame.hdrRgb[((H/2)*W+W/2)*3]<stoneCenter*0.5f);
  for(x=0;x<W;x++)if(frame.materialId[(H/2)*W+x]==2){
   if(x<left)left=x;
   if(x>right)right=x;
  }
  assert(left>0&&right<W-1&&right-left>4);
  assert(frame.materialId[(H/2)*W+left-1]==0);
  assert(frame.materialId[(H/2)*W+right+1]==0);
  scene.sourceClass[5][8]=0;
  assert(dm1_modern_scene_set_cell(&scene,8,5,1,0));
 }
 plainDepth=frame.depth[(H-1)*W+W/2];
 scene.sourceClass[5][6]=2;
 assert(dm1_modern_scene_render(&scene,&camera,&frame));
 pitDepth=frame.depth[(H-1)*W+W/2];
 scene.sourceClass[5][6]=3;
 assert(dm1_modern_scene_render(&scene,&camera,&frame));
 stairDepth=frame.depth[(H-1)*W+W/2];
 assert(pitDepth>plainDepth&&stairDepth<plainDepth);
 scene.sourceClass[5][6]=1;
 primitive.kind=DM1_MODERN_CREATURE;
 primitive.x=6.5f;primitive.z=5.5f;primitive.previousX=6.4f;
 primitive.width=0.5f;primitive.height=0.8f;primitive.materialId=3;
 scene.materials[3].baseColor[0]=0.5f;
 scene.materials[3].roughness=0.6f;
 assert(dm1_modern_scene_add_primitive(&scene,&primitive));
 assert(dm1_modern_scene_render(&scene,&camera,&frame));
 for(i=0;i<N;i++)sawPrimitive|=frame.materialId[i]==3;
 assert(sawPrimitive);
 {
  Dm1ModernMaterial textured=scene.materials[3];
  float texturedColor[3];
  for(i=0;i<N&&frame.materialId[i]!=3;i++);
  assert(i<N);
  memcpy(texturedColor,&frame.hdrRgb[i*3],sizeof(texturedColor));
  memset(&scene.materials[3].albedo,0,sizeof(Dm1ModernTexture));
  memset(&scene.materials[3].normal,0,sizeof(Dm1ModernTexture));
  memset(&scene.materials[3].roughnessMap,0,sizeof(Dm1ModernTexture));
  assert(dm1_modern_scene_render(&scene,&camera,&frame));
  assert(memcmp(texturedColor,&frame.hdrRgb[i*3],sizeof(texturedColor))!=0);
  scene.materials[3]=textured;
  assert(dm1_modern_scene_render(&scene,&camera,&frame));
 }
 scratch=calloc(N*3,sizeof(float));baseline=calloc(N*3,sizeof(float));
 assert(scratch&&baseline);
 memcpy(baseline,frame.hdrRgb,N*3*sizeof(float));
 assert(dm1_modern_postprocess(&frame,scratch,&post));
 assert(memcmp(baseline,frame.hdrRgb,N*3*sizeof(float))==0);
 post.bloomStrength=0.3f;post.bloomThreshold=0.02f;
 post.motionBlurStrength=0.4f;post.contactAoStrength=0.5f;
 assert(dm1_modern_postprocess(&frame,scratch,&post));
 assert(memcmp(baseline,frame.hdrRgb,N*3*sizeof(float))!=0);
 for(i=0;i<N*3;i++)assert(isfinite(frame.hdrRgb[i])&&frame.hdrRgb[i]>=0.0f);
 history.width=W;history.height=H;
 history.hdrRgb=calloc(N*3,sizeof(float));history.depth=calloc(N,sizeof(float));
 history.normalXyz=calloc(N*3,sizeof(float));
 assert(history.hdrRgb&&history.depth&&history.normalXyz);
 for(i=0;i<N*3;i++)frame.hdrRgb[i]=0.5f;
 for(i=0;i<N*2;i++)frame.velocityXy[i]=0.0f;
 assert(dm1_modern_temporal_resolve(&frame,&history,scratch,0.8f));
 assert(history.valid);
 frame.hdrRgb[(H/2*W+W/2)*3]=0.0f;
 assert(dm1_modern_temporal_resolve(&frame,&history,scratch,0.8f));
 assert(frame.hdrRgb[(H/2*W+W/2)*3]>0.0f);
 dm1_modern_temporal_reset(&history);
 frame.hdrRgb[(H/2*W+W/2)*3]=0.0f;
 assert(dm1_modern_temporal_resolve(&frame,&history,scratch,0.8f));
 assert(frame.hdrRgb[(H/2*W+W/2)*3]==0.0f);
 free(history.hdrRgb);free(history.depth);free(history.normalXyz);
 free(scratch);free(baseline);
 free(frame.hdrRgb);free(frame.depth);free(frame.normalXyz);
 free(frame.velocityXy);free(frame.materialId);return 0;
}

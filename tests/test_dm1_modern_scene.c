#include "dm1_modern_scene.h"
#include "dm1_modern_environment_sample.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#define REQUIRE(expr) do { if (!(expr)) { \
    fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); \
    abort(); \
} } while (0)
static void check_source_detail(void)
{
 static uint8_t owner[224u*136u],indexed[224u*136u],detail[224u*136u];
 uint8_t palette[256][3];
 for(unsigned i=0;i<256u;i++)
  palette[i][0]=palette[i][1]=palette[i][2]=(uint8_t)i;
 memset(owner,0,sizeof(owner));
 owner[1]=owner[2]=1;owner[3]=2;owner[4]=3;
 indexed[1]=10;indexed[2]=200;indexed[3]=40;indexed[4]=0;
 REQUIRE(dm1_modern_source_detail_build(detail,224,owner,224,indexed,224,palette));
 REQUIRE(detail[0]==128&&detail[1]==90&&detail[2]==166);
 REQUIRE(detail[3]==128&&detail[4]==128);
 owner[5]=4;
 REQUIRE(!dm1_modern_source_detail_build(detail,224,owner,224,indexed,224,palette));
 REQUIRE(!dm1_modern_source_detail_build(detail,223,owner,224,indexed,224,palette));
 owner[5]=0;
 REQUIRE(dm1_modern_source_luminance_build(detail,224,owner,224,indexed,224,palette));
 REQUIRE(detail[0]==0&&detail[1]==10&&detail[2]==200&&detail[3]==40&&detail[4]==0);
 owner[5]=4;
 REQUIRE(!dm1_modern_source_luminance_build(detail,224,owner,224,indexed,224,palette));
 REQUIRE(!dm1_modern_source_luminance_build(detail,223,owner,224,indexed,224,palette));
}
static void check_water_elemental_projection(void){
 static unsigned char pixels[112*80*4];
 Dm1ModernCamera camera={0};
 camera.fieldOfViewRadians=1.10f;
 for(int attack=0;attack<=1;attack++){
  int height=attack?80:27;
  Dm1ModernTexture sprite={pixels,112,height,112*4};
  Dm1ModernPrimitive shape;
  REQUIRE(dm1_modern_source_creature_from_pc34_rect(
      &camera,1.0f,56,152-height,112,height,20,&sprite,&shape));
  Dm1ModernPrimitive original=shape;
  dm1_modern_fit_water_elemental(&shape,1.0f);
  REQUIRE(shape.height==original.height&&shape.width==original.width);
  shape.sourceCreatureMesh=1;
  dm1_modern_fit_water_elemental(&shape,1.0f);
  float focal=112.0f/tanf(camera.fieldOfViewRadians*0.5f);
  float top=101.0f-(shape.y+shape.height*0.5f)*focal;
  float rim=0.5f*shape.width*(attack?1.0f:0.42f);
  float bottom=101.0f-(shape.y-shape.height*0.5f)*focal/(1.0f-rim);
  REQUIRE(fabsf(top-(152-height))<0.001f&&fabsf(bottom-152.0f)<0.001f);
  REQUIRE(fabsf(shape.width*focal-(attack?85.0f:95.0f))<0.001f);
  REQUIRE(shape.previousY==shape.y);
 }
}
static void check_pc34_mummy_projection(void){
 enum { W=448,H=272,SW=64,SH=82 };
 static unsigned char pixels[SW*SH*4];
 const Dm1ModernTexture sprite={pixels,SW,SH,SW*4};
 Dm1ModernCamera camera={0};
 Dm1ModernPrimitive creature={0};
 float focal,forward,right,screenX,screenY;
 camera.x=6.5f;camera.z=0.5f;
 camera.yawRadians=1.570796327f;
 camera.fieldOfViewRadians=1.10f;
 REQUIRE(dm1_modern_source_creature_from_pc34_rect(
     &camera,1.0f,80,62,SW,SH,10,&sprite,&creature));
 REQUIRE(creature.kind==DM1_MODERN_CREATURE&&creature.materialId==6);
 REQUIRE(fabsf(creature.x-6.5f)<0.001f&&fabsf(creature.z-1.5f)<0.001f);
 focal=W/(2.0f*tanf(camera.fieldOfViewRadians*0.5f));
 forward=(creature.x-camera.x)*cosf(camera.yawRadians)+
         (creature.z-camera.z)*sinf(camera.yawRadians);
 right=-(creature.x-camera.x)*sinf(camera.yawRadians)+
          (creature.z-camera.z)*cosf(camera.yawRadians);
 screenX=W*0.5f+right*focal/forward;
 screenY=H*0.5f-creature.y*focal/forward;
 REQUIRE(fabsf(screenX-224.0f)<0.01f);
 REQUIRE(fabsf(screenY-140.0f)<0.01f);
 REQUIRE(fabsf(creature.width*focal/forward-128.0f)<0.01f);
 REQUIRE(fabsf(creature.height*focal/forward-164.0f)<0.01f);
 REQUIRE(!dm1_modern_source_creature_from_pc34_rect(
     &camera,1.0f,80,62,SW,SH+1,10,&sprite,&creature));
 {
  Dm1ModernScene scene;
  Dm1ModernFrame frame={0};
  int x,y,left=W,right=-1,top=H,bottom=-1,count=0;
  clock_t start;
  memset(pixels,255,sizeof(pixels));
  dm1_modern_scene_init(&scene);
  REQUIRE(dm1_modern_scene_add_primitive(&scene,&creature));
  frame.width=W;frame.height=H;
  frame.hdrRgb=calloc(W*H*3,sizeof(float));
  frame.depth=calloc(W*H,sizeof(float));
  frame.normalXyz=calloc(W*H*3,sizeof(float));
  frame.velocityXy=calloc(W*H*2,sizeof(float));
  frame.materialId=calloc(W*H,sizeof(unsigned short));
  REQUIRE(frame.hdrRgb&&frame.depth&&frame.normalXyz&&
         frame.velocityXy&&frame.materialId);
  REQUIRE(dm1_modern_scene_render(&scene,&camera,&frame));
  for(y=0;y<H;y++)for(x=0;x<W;x++)if(frame.materialId[y*W+x]==6){
   if(x<left)left=x;if(x>right)right=x;
   if(y<top)top=y;if(y>bottom)bottom=y;
   ++count;
  }
  REQUIRE(left==160&&right==287&&top==58&&bottom==221);
  REQUIRE(count==128*164);
  start=clock();
  for(x=0;x<20;x++)REQUIRE(dm1_modern_scene_render(&scene,&camera,&frame));
  printf("PC34_MUMMY_PROJECTION warm_cpu_ms=%.3f mask=%d bbox=(%d,%d)..(%d,%d)\n",
         1000.0*(double)(clock()-start)/(CLOCKS_PER_SEC*20.0),
         count,left,top,right,bottom);
  free(frame.hdrRgb);free(frame.depth);free(frame.normalXyz);
  free(frame.velocityXy);free(frame.materialId);
 }
}
static void check_stone_maps(const Dm1ModernScene *scene,int id)
{
 const uint8_t *albedo=scene->proceduralAlbedo[id];
 const uint8_t *roughness=scene->proceduralSurfaceRoughness[id];
 enum { COUNT=DM1_MODERN_SURFACE_TILE_SIZE*DM1_MODERN_SURFACE_TILE_SIZE };
 unsigned faceCount=0,jointCount=0;
 double faceRoughness=0,jointRoughness=0,brightness=0;
 for(int i=0;i<COUNT;i++,albedo+=4,roughness+=4){
  /* The stone should modulate the source swatch without recoloring it. */
  REQUIRE(abs(albedo[0]-albedo[1])<=10&&abs(albedo[2]-albedo[1])<=11);
  brightness+=albedo[1];
  if(albedo[3]<115){jointRoughness+=roughness[0];jointCount++;}
  if(albedo[3]>140){faceRoughness+=roughness[0];faceCount++;}
 }
 REQUIRE(brightness/COUNT>210&&brightness/COUNT<230);
 REQUIRE(jointCount>COUNT/40&&faceCount>COUNT/5);
 REQUIRE(jointRoughness/jointCount>faceRoughness/faceCount+15);
 /* Both stone surfaces share the scan's microdetail, while retaining
  * their independent masonry relief and base roughness. */
 const uint8_t *grain=scene->proceduralSurfaceRoughness[id];
 const uint8_t *normal=scene->proceduralNormal[id];
 unsigned minPigment=255,maxPigment=0,minFinish=255,maxFinish=0;
 unsigned normalVariation=0;
 for(int i=0;i<COUNT;i++,grain+=4,normal+=4){
  if(grain[3]<minPigment)minPigment=grain[3];
  if(grain[3]>maxPigment)maxPigment=grain[3];
  if(normal[3]<minFinish)minFinish=normal[3];
  if(normal[3]>maxFinish)maxFinish=normal[3];
  normalVariation+=abs((int)grain[1]-128)+abs((int)grain[2]-128);
  REQUIRE(grain[1]==scene->proceduralSurfaceRoughness[1-id][i*4+1]);
 }
 REQUIRE(maxPigment-minPigment>80&&maxFinish-minFinish>20);
 REQUIRE(normalVariation>COUNT*4);
}

static void check_environment_radiance_filter(void){
 /* Four columns, two rows and padding exercise seam and pole addressing. */
 const float rgb[]={0,0,0, 2,2,2, 4,4,4, 6,6,6, 99,99,
                    8,8,8, 10,10,10, 12,12,12, 14,14,14, 99,99};
 const float fallback[]={0.2f,0.3f,0.4f};
 const float seamA[]={-1,0,0.000001f},seamB[]={-1,0,-0.000001f};
 const float center[]={1,0,0},north[]={0,1,0},south[]={0,-1,0};
 Dm1ModernEnvironment env={rgb,4,2,14};
 float out[3],other[3];
 dm1_modern_environment_sample(&env,fallback,center,out);
 REQUIRE(fabsf(out[0]-7.0f)<0.0001f);
 dm1_modern_environment_sample(&env,fallback,seamA,out);
 dm1_modern_environment_sample(&env,fallback,seamB,other);
 REQUIRE(fabsf(out[0]-7.0f)<0.0001f&&fabsf(out[0]-other[0])<0.0001f);
 dm1_modern_environment_sample(&env,fallback,north,out);
 REQUIRE(fabsf(out[0]-3.0f)<0.0001f);
 dm1_modern_environment_sample(&env,fallback,south,out);
 REQUIRE(fabsf(out[0]-11.0f)<0.0001f);
 env.strideFloats=11;
 dm1_modern_environment_sample(&env,fallback,center,out);
 REQUIRE(out[0]==fallback[0]&&out[1]==fallback[1]&&out[2]==fallback[2]);
}

int main(void) {
 check_environment_radiance_filter();
 enum { W=64,H=48,N=W*H };
 Dm1ModernScene scene,second; Dm1ModernCamera camera={0}; Dm1ModernFrame frame={0};
 Dm1ModernPostFx post={0}; float *scratch,*baseline;
 Dm1ModernTemporalHistory history={0};
 unsigned char rgba[N*4]; int i, sawWall=0, sawFloor=0, sawVelocity=0, sawPrimitive=0;
 Dm1ModernPrimitive primitive={0};
 check_source_detail();
 check_water_elemental_projection();
 check_pc34_mummy_projection();
 float plainDepth,pitDepth,stairDepth;
 dm1_modern_scene_init(&scene);
 dm1_modern_scene_init(&second);
 for(i=0;i<3;i++){
  int pixel,albedoDiff=0,normalDiff=0,roughnessDiff=0;
  assert(scene.materials[i].albedo.width==DM1_MODERN_SURFACE_TILE_SIZE);
  assert(scene.proceduralAlbedo[i]==second.proceduralAlbedo[i]);
  assert(scene.proceduralNormal[i]==second.proceduralNormal[i]);
  assert(scene.proceduralSurfaceRoughness[i]==second.proceduralSurfaceRoughness[i]);
  for(pixel=1;pixel<DM1_MODERN_SURFACE_TILE_SIZE*DM1_MODERN_SURFACE_TILE_SIZE;pixel++){
   albedoDiff|=scene.proceduralAlbedo[i][pixel*4]!=scene.proceduralAlbedo[i][0];
   normalDiff|=scene.proceduralNormal[i][pixel*4]!=scene.proceduralNormal[i][0];
   roughnessDiff|=scene.proceduralSurfaceRoughness[i][pixel*4]!=
       scene.proceduralSurfaceRoughness[i][0];
  }
  assert(albedoDiff&&normalDiff&&roughnessDiff);
  if(i<2)check_stone_maps(&scene,i);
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
  {
   /* A linear metallic map replaces the scalar, including a zero value. */
   static const uint8_t dielectric[4]={0,0,0,255};
   static const uint8_t metal[4]={255,0,0,255};
   float dielectricColor[3];
   scene.materials[3].metallic=0.0f;
   assert(dm1_modern_scene_render(&scene,&camera,&frame));
   memcpy(dielectricColor,&frame.hdrRgb[i*3],sizeof(dielectricColor));
   scene.materials[3].metallic=1.0f;
   scene.materials[3].metallicMap=(Dm1ModernTexture){dielectric,1,1,4};
   assert(dm1_modern_scene_render(&scene,&camera,&frame));
   assert(memcmp(dielectricColor,&frame.hdrRgb[i*3],sizeof(dielectricColor))==0);
   scene.materials[3].metallicMap=(Dm1ModernTexture){metal,1,1,4};
   assert(dm1_modern_scene_render(&scene,&camera,&frame));
   assert(memcmp(dielectricColor,&frame.hdrRgb[i*3],sizeof(dielectricColor))!=0);
   scene.materials[3]=textured;
   assert(dm1_modern_scene_render(&scene,&camera,&frame));
  }
 }
 {
  /* Canopy ownership is explicit. Closed cells block the sun, open cells
   * transmit it, and disabling the canopy restores the original scene. */
  float closed=0.0f,opened=0.0f,disabled=0.0f;
  Dm1ModernCanopy saved=scene.canopy;
  assert(!scene.canopy.enabled);
  scene.canopy.enabled=1;scene.canopy.originX=-32.0f;scene.canopy.originZ=-32.0f;
  scene.canopy.cellSize=4.0f;scene.canopy.height=2.0f;
  assert(dm1_modern_scene_render(&scene,&camera,&frame));
  for(i=0;i<N*3;i++)closed+=frame.hdrRgb[i];
  memset(scene.canopy.transmission,255,sizeof(scene.canopy.transmission));
  assert(dm1_modern_scene_render(&scene,&camera,&frame));
  for(i=0;i<N*3;i++)opened+=frame.hdrRgb[i];
  scene.canopy.enabled=0;
  assert(dm1_modern_scene_render(&scene,&camera,&frame));
  for(i=0;i<N*3;i++)disabled+=frame.hdrRgb[i];
  assert(opened>closed+1.0f&&opened>disabled);
  scene.canopy=saved;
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

/* Native output samples share the PC34 source ownership page at even scales. */
#include "dm1_modern_scene.h"
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;} } while(0)
static Dm1ModernScene scene;
static uint8_t owner[224*136],detail[224*136],historyDetail[224*136];
static uint8_t ornament[224*136*4],visibility[224*136*4];

static int run(int w,int h,int scale)
{
 size_t n=(size_t)w*h;
 Dm1ModernFrame f={w,h,NULL,NULL,NULL,NULL,NULL};
 Dm1ModernTemporalHistory history={w,h,NULL,NULL,NULL,0,NULL};
 Dm1ModernCamera camera={0};
 float *scratch=NULL;
 int result=1;
 f.hdrRgb=calloc(n*3,sizeof(float));f.depth=calloc(n,sizeof(float));
 f.normalXyz=calloc(n*3,sizeof(float));f.velocityXy=calloc(n*2,sizeof(float));
 f.materialId=calloc(n,sizeof(uint16_t));
 history.hdrRgb=calloc(n*3,sizeof(float));history.depth=calloc(n,sizeof(float));
 history.normalXyz=calloc(n*3,sizeof(float));history.materialId=calloc(n,sizeof(uint16_t));
 scratch=calloc(n*3,sizeof(float));
 if(!f.hdrRgb||!f.depth||!f.normalXyz||!f.velocityXy||!f.materialId||
    !history.hdrRgb||!history.depth||!history.normalXyz||!history.materialId||!scratch)goto done;
 camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=6.5f;
 camera.fieldOfViewRadians=1.1f;
 dm1_modern_scene_init(&scene);
 if(!dm1_modern_scene_set_cell(&scene,6,6,1,0))goto done;
 memset(owner,1,sizeof(owner));memset(detail,128,sizeof(detail));
 memset(ornament,0,sizeof(ornament));
 /* One source ornament pixel must own exactly scale squared output samples. */
 size_t source=(size_t)70*224+100;
 ornament[source*4]=200;ornament[source*4+1]=60;
 ornament[source*4+2]=20;ornament[source*4+3]=255;
 scene.sourceSurfaceOwner=owner;scene.sourceSurfaceOwnerStride=224;
 scene.sourceSurfaceDetail=detail;scene.sourceWallOrnamentsRgba=ornament;
 scene.sourceSmoothSurfaces=1;
 if(!dm1_modern_scene_render(&scene,&camera,&f))goto done;
 for(int y=70*scale;y<71*scale;y++)for(int x=100*scale;x<101*scale;x++)
  if(f.materialId[(size_t)y*w+x]!=12u)goto done;
 /* The adjacent source pixel remains owned by the wall. */
 if(f.materialId[(size_t)70*scale*w+101*scale]==12u)goto done;
 memset(f.materialId,0,n*sizeof(uint16_t));
 for(size_t i=0;i<n;i++)f.normalXyz[i*3+2]=1.0f;
 owner[source]=2;
 f.materialId[(size_t)(70*scale)*w+100*scale]=13u;
 if(!dm1_modern_scene_apply_source_static_ownership(&f,owner,224))goto done;
 for(int y=70*scale;y<71*scale;y++)for(int x=100*scale;x<101*scale;x++){
  size_t i=(size_t)y*w+x;
  if(f.materialId[i]==13u){if(f.normalXyz[i*3+2]!=1.0f)goto done;}
  else if(f.normalXyz[i*3+1]!=1.0f||f.normalXyz[i*3+2]!=0.0f)goto done;
 }
 /* Source-detail history uses the same fixed page at every resolution. */
 memset(detail,128,sizeof(detail));memset(historyDetail,128,sizeof(historyDetail));
 for(size_t i=0;i<n;i++){
  f.materialId[i]=history.materialId[i]=1;
  f.depth[i]=history.depth[i]=2.0f;
  f.normalXyz[i*3]=history.normalXyz[i*3]=1.0f;
  f.normalXyz[i*3+1]=history.normalXyz[i*3+1]=0.0f;
  f.normalXyz[i*3+2]=history.normalXyz[i*3+2]=0.0f;
  for(int c=0;c<3;c++){
   f.hdrRgb[i*3+c]=0.5f;history.hdrRgb[i*3+c]=0.7f;
  }
 }
 int x=175*scale,y=100*scale;
 size_t center=(size_t)y*w+x;
 for(int c=0;c<3;c++){f.hdrRgb[(center-1)*3+c]=0;f.hdrRgb[(center+1)*3+c]=1;}
 historyDetail[100*224+175]=160;history.valid=1;
 if(!dm1_modern_temporal_resolve_source_detail(&f,&history,scratch,0.8f,
                                              detail,historyDetail))goto done;
 if(fabsf(f.hdrRgb[center*3]-0.5f)>0.0001f||historyDetail[100*224+175]!=128)goto done;
 for(size_t i=0;i<n;i++)for(int c=0;c<3;c++)history.hdrRgb[i*3+c]=0.7f;
 f.hdrRgb[center*3]=0.5f;f.hdrRgb[(center-1)*3]=0;f.hdrRgb[(center+1)*3]=1;
 if(!dm1_modern_temporal_resolve_source_detail(&f,&history,scratch,0.8f,
                                              detail,historyDetail))goto done;
 if(fabsf(f.hdrRgb[center*3]-0.66f)>0.0001f)goto done;
 /* Door preview slices are in source coordinates, not output pixels. */
 dm1_modern_scene_init(&scene);
 Dm1ModernSourceDoor door={0};
 door.present=1;door.rawSquare=0x80;door.panelPreviewMaterialId=15;
 if(!dm1_modern_scene_set_source_door(&scene,6,6,&door))goto done;
 const uint8_t art[4]={110,80,40,255},normal[4]={128,128,255,255};
 scene.materials[15].albedo=(Dm1ModernTexture){art,1,1,4};
 scene.materials[15].normal=(Dm1ModernTexture){normal,1,1,4};
 scene.materials[15].roughnessMap=(Dm1ModernTexture){normal,1,1,4};
 Dm1ModernPanelSlice slice={100,50,1,1,0,0};
 memset(f.materialId,0,n*sizeof(uint16_t));
 if(!dm1_modern_scene_overlay_panel_preview(&scene,&camera,&slice,1,&f))goto done;
 for(int yy=50*scale;yy<51*scale;yy++)for(int xx=100*scale;xx<101*scale;xx++)
  if(f.materialId[(size_t)yy*w+xx]!=15u)goto done;
 /* A later source writer masks the right half of a volumetric mesh.
  * The mask is a source page, independent of output resolution. */
 dm1_modern_scene_init(&scene);
 memset(visibility,255,sizeof(visibility));
 for(int yy=0;yy<136;yy++)for(int xx=112;xx<224;xx++)
  visibility[((size_t)yy*224+xx)*4+3]=0;
 Dm1ModernPrimitive primitive={0};
 primitive.kind=DM1_MODERN_CREATURE;primitive.materialId=6;
 primitive.sourceCreatureType=10;primitive.sourceCreatureMesh=1;
 primitive.sourceCreatureFacing=3;primitive.x=primitive.previousX=7;
 primitive.z=primitive.previousZ=6.5f;primitive.width=.8f;primitive.height=1;
 primitive.sourceMaskY=33;
 primitive.sprite=(Dm1ModernTexture){visibility,224,136,224*4};
 primitive.sourceVisibility=primitive.sprite;
 if(!dm1_modern_scene_add_primitive(&scene,&primitive)||
    !dm1_modern_scene_render(&scene,&camera,&f))goto done;
 unsigned visible=0;
 for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++)
  if(f.materialId[(size_t)yy*w+xx]==6u){
   if(xx>=w/2)goto done;
   ++visible;
  }
 if(visible<20)goto done;
 result=0;
done:
 free(f.hdrRgb);free(f.depth);free(f.normalXyz);free(f.velocityXy);free(f.materialId);
 free(history.hdrRgb);free(history.depth);free(history.normalXyz);free(history.materialId);
 free(scratch);return result;
}
static Dm1ModernScene lateralScene,lateralWorkspace;
static uint8_t invalidSourcePage[224*136];
static float lateralHdr[160*45*3],lateralDepth[160*45],lateralNormal[160*45*3],
             lateralVelocity[160*45*2];
static uint16_t lateralId[160*45];
static float referenceHdr[160*45*3],referenceDepth[160*45],referenceNormal[160*45*3],
             referenceVelocity[160*45*2];
static uint16_t referenceId[160*45];
static float centerHdr[72*45*3],centerDepth[72*45],centerNormal[72*45*3],
             centerVelocity[72*45*2];
static uint16_t centerId[72*45];

static int check_lateral_world(void)
{
 Dm1ModernCamera camera={5.5f,5.5f,0.0f,5.4f,5.5f,0.0f,1.1f,0.25f,0.0f,0.0f,0.0f};
 Dm1ModernCamera wide=camera;
 Dm1ModernFrame lateral={160,45,lateralHdr,lateralDepth,lateralNormal,lateralVelocity,lateralId};
 Dm1ModernFrame reference={160,45,referenceHdr,referenceDepth,referenceNormal,referenceVelocity,referenceId};
 Dm1ModernFrame center={72,45,centerHdr,centerDepth,centerNormal,centerVelocity,centerId};
 dm1_modern_scene_init(&lateralScene);
 for(int x=1;x<=10;x++){
  CHECK(dm1_modern_scene_set_cell(&lateralScene,x,3,1,0));
  CHECK(dm1_modern_scene_set_cell(&lateralScene,x,8,1,0));
 }
 for(int z=3;z<=8;z++)CHECK(dm1_modern_scene_set_cell(&lateralScene,7,z,1,0));
 /* A bogus screen-space page and primitive must never be sampled in the
  * lateral view. The center is prefilled to detect any accidental writes. */
 memset(invalidSourcePage,255,sizeof(invalidSourcePage));
 lateralScene.sourceSurfaceOwner=invalidSourcePage;
 lateralScene.sourceSurfaceOwnerStride=224;
 lateralScene.primitiveCount=1;
 for(int i=0;i<160*45;i++){lateralDepth[i]=-123.0f;lateralId[i]=65535u;}
 CHECK(dm1_modern_scene_render_lateral(&lateralScene,&camera,&lateral,72,&lateralWorkspace));
 CHECK(lateralScene.sourceSurfaceOwner==invalidSourcePage && lateralScene.primitiveCount==1);
 CHECK(!lateralWorkspace.sourceSurfaceOwner && !lateralWorkspace.primitiveCount);
 wide.fieldOfViewRadians=2.0f*atanf(tanf(camera.fieldOfViewRadians*0.5f)*160.0f/72.0f);
 CHECK(dm1_modern_scene_render(&lateralWorkspace,&wide,&reference));
 CHECK(dm1_modern_scene_render(&lateralWorkspace,&camera,&center));
 int sideSamples=0,nearSide=0;
 for(int y=0;y<45;y++)for(int x=0;x<160;x++){
  int i=y*160+x;
  if(x>=44 && x<116){
   int j=y*72+x-44;
   CHECK(lateralDepth[i]==-123.0f && lateralId[i]==65535u);
   CHECK(fabsf(referenceDepth[i]-centerDepth[j])<0.0002f);
  }else{
   CHECK(lateralId[i]==referenceId[i]);
   CHECK(fabsf(lateralDepth[i]-referenceDepth[i])<0.0002f);
   CHECK(lateralDepth[i]>0.0f && isfinite(lateralDepth[i]));
   for(int c=0;c<3;c++)
    CHECK(fabsf(lateralHdr[i*3+c]-referenceHdr[i*3+c])<0.0002f);
   sideSamples++;
   if(lateralDepth[i]<1.5f)nearSide++;
  }
 }
 CHECK(sideSamples && nearSide);
 /* The DM1 viewport sits left of the HUD in the central canvas. The
  * shifted optical center must retain exactly the same source projection. */
 for(int i=0;i<160*45;i++){lateralDepth[i]=-123.0f;lateralId[i]=65535u;}
 CHECK(dm1_modern_scene_render_lateral_at(&lateralScene,&camera,&lateral,
                                         21,72,&lateralWorkspace));
 wide=camera;
 wide.fieldOfViewRadians=2.0f*atanf(tanf(camera.fieldOfViewRadians*0.5f)*160.0f/72.0f);
 wide.jitterX+=21.0f+36.0f-80.0f;
 wide.previousJitterX+=21.0f+36.0f-80.0f;
 CHECK(dm1_modern_scene_render(&lateralWorkspace,&wide,&reference));
 for(int y=0;y<45;y++)for(int x=0;x<160;x++){
  int i=y*160+x;
  if(x>=21 && x<93){
   CHECK(lateralDepth[i]==-123.0f && lateralId[i]==65535u);
   CHECK(fabsf(referenceDepth[i]-centerDepth[y*72+x-21])<0.0002f);
  }else CHECK(fabsf(lateralDepth[i]-referenceDepth[i])<0.0002f);
 }
 /* An open grid edge still has a finite virtual wall in the side pass. */
 for(int z=1;z<DM1_MODERN_GRID_SIZE-1;z++)
  CHECK(dm1_modern_scene_set_cell(&lateralScene,DM1_MODERN_GRID_SIZE-1,z,0,0));
 camera.x=(float)DM1_MODERN_GRID_SIZE-1.5f;camera.z=5.5f;
 camera.previousX=camera.x;camera.previousZ=camera.z;
 CHECK(dm1_modern_scene_render_lateral(&lateralScene,&camera,&lateral,72,&lateralWorkspace));
 CHECK(fabsf(lateralDepth[22*160+43]-1.5f)<0.0002f);
 CHECK(!dm1_modern_scene_render_lateral(&lateralScene,&camera,&lateral,71,&lateralWorkspace));
 CHECK(!dm1_modern_scene_render_lateral(&lateralScene,&camera,&lateral,72,&lateralScene));
 return 0;
}

static int check_lateral_parallel(void)
{
 const int w=896,h=544,center=400;
 size_t count=(size_t)w*h;
 Dm1ModernCamera camera={5.5f,5.5f,0.0f,5.5f,5.5f,0.0f,1.1f,0,0,0,0};
 Dm1ModernFrame frame={w,h,NULL,NULL,NULL,NULL,NULL};
 int ok=0;
 frame.hdrRgb=calloc(count*3,sizeof(float));frame.depth=calloc(count,sizeof(float));
 frame.normalXyz=calloc(count*3,sizeof(float));frame.velocityXy=calloc(count*2,sizeof(float));
 frame.materialId=calloc(count,sizeof(uint16_t));
 if(!frame.hdrRgb||!frame.depth||!frame.normalXyz||!frame.velocityXy||!frame.materialId)goto done;
 dm1_modern_scene_init(&lateralScene);
 for(size_t i=0;i<count;i++)frame.depth[i]=-1.0f;
 if(!dm1_modern_scene_render_lateral(&lateralScene,&camera,&frame,center,&lateralWorkspace))goto done;
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  float d=frame.depth[(size_t)y*w+x];
  if(x>=(w-center)/2 && x<(w+center)/2){if(d!=-1.0f)goto done;}
  else if(!isfinite(d)||d<=0.0f)goto done;
 }
 ok=1;
done:
 free(frame.hdrRgb);free(frame.depth);free(frame.normalXyz);
 free(frame.velocityXy);free(frame.materialId);
 return ok?0:1;
}

int main(void)
{
 /* Check the largest targets without allocating their history buffers. */
 for(int scale=0;scale<=14;scale++){
  int expected=scale>=2&&scale<=12&&scale%2==0?scale:0;
  CHECK(dm1_modern_source_pixel_scale(scale*224,scale*136)==expected);
  CHECK(!dm1_modern_source_pixel_scale(scale*224+1,scale*136));
  CHECK(!dm1_modern_source_pixel_scale(scale*224,scale*136-1));
 }
 CHECK(!dm1_modern_source_pixel_scale(INT_MIN,INT_MIN));
 CHECK(!dm1_modern_source_pixel_scale(INT_MAX,INT_MAX));
 CHECK(!dm1_modern_source_pixel_scale(2688,1360));
 CHECK(dm1_modern_source_pixel_scale(2688,1632)==12);
 CHECK(!check_lateral_world());
 CHECK(!check_lateral_parallel());
 CHECK(!run(448,272,2));CHECK(!run(896,544,4));CHECK(!run(1344,816,6));
 puts("PASS native 448, 896 and 1344 ownership, visibility, temporal detail and panel slices");
 return 0;
}

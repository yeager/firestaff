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
 CHECK(!run(448,272,2));CHECK(!run(896,544,4));CHECK(!run(1344,816,6));
 puts("PASS native 448, 896 and 1344 ownership, visibility, temporal detail and panel slices");
 return 0;
}

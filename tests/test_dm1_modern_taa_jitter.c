#include "dm1_modern_scene.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

int main(void){
 enum { W=64,H=48,N=W*H };
 Dm1ModernScene scene;
 Dm1ModernCamera camera={0};
 Dm1ModernFrame frame={0};
 Dm1ModernTemporalHistory history={0};
 float *scratch,*previousRaw,*previousResolved;
 float rawChange=0.0f,resolvedChange=0.0f,jx,jy;
 uint8_t checker[4*4*4];
 int i,x,y,step;
 dm1_modern_scene_init(&scene);
 for(i=0;i<16;i++){
  int on=((i%4)+(i/4))&1;
  checker[i*4]=checker[i*4+1]=checker[i*4+2]=on?255:24;
  checker[i*4+3]=255;
 }
 scene.materials[0].albedo=(Dm1ModernTexture){checker,4,4,16};
 for(i=2;i<12;i++)assert(dm1_modern_scene_set_cell(&scene,8,i,1,0));
 camera.x=5.5f;camera.z=5.5f;camera.fieldOfViewRadians=1.1f;
 frame.width=W;frame.height=H;
 frame.hdrRgb=(float *)calloc(N*3,sizeof(float));
 frame.depth=(float *)calloc(N,sizeof(float));
 frame.normalXyz=(float *)calloc(N*3,sizeof(float));
 frame.velocityXy=(float *)calloc(N*2,sizeof(float));
 frame.materialId=(uint16_t *)calloc(N,sizeof(uint16_t));
 history.width=W;history.height=H;
 history.hdrRgb=(float *)calloc(N*3,sizeof(float));
 history.depth=(float *)calloc(N,sizeof(float));
 history.normalXyz=(float *)calloc(N*3,sizeof(float));
 scratch=(float *)calloc(N*3,sizeof(float));
 previousRaw=(float *)calloc(N*3,sizeof(float));
 previousResolved=(float *)calloc(N*3,sizeof(float));
 assert(frame.hdrRgb&&frame.depth&&frame.normalXyz&&frame.velocityXy&&frame.materialId&&
        history.hdrRgb&&history.depth&&history.normalXyz&&scratch&&previousRaw&&previousResolved);
 dm1_modern_halton_jitter(0,&jx,&jy);
 assert(fabsf(jx)<0.5f&&fabsf(jy)<0.5f);
 for(step=0;step<12;step++){
  camera.previousX=camera.x;camera.previousZ=camera.z;
  camera.previousYawRadians=camera.yawRadians;
  camera.z+=0.003f;
  dm1_modern_camera_advance_jitter(&camera,(uint32_t)step);
  assert(dm1_modern_scene_render(&scene,&camera,&frame));
  if(step>0)for(y=10;y<H-10;y++)for(x=10;x<W-10;x++){
   size_t pixel=(size_t)y*W+x;
   rawChange+=fabsf(frame.hdrRgb[pixel*3]-previousRaw[pixel*3]);
  }
  memcpy(previousRaw,frame.hdrRgb,N*3*sizeof(float));
  assert(dm1_modern_temporal_resolve(&frame,&history,scratch,0.85f));
  if(step>0)for(y=10;y<H-10;y++)for(x=10;x<W-10;x++){
   size_t pixel=(size_t)y*W+x;
   resolvedChange+=fabsf(frame.hdrRgb[pixel*3]-previousResolved[pixel*3]);
  }
  memcpy(previousResolved,frame.hdrRgb,N*3*sizeof(float));
 }
 assert(rawChange>0.1f);
 assert(resolvedChange<rawChange*0.92f);
 dm1_modern_temporal_reset(&history);
 assert(!history.valid);
 camera.previousX=camera.x;camera.previousZ=camera.z;
 camera.x+=1.0f;
 dm1_modern_camera_advance_jitter(&camera,12);
 assert(dm1_modern_scene_render(&scene,&camera,&frame));
 memcpy(previousRaw,frame.hdrRgb,N*3*sizeof(float));
 assert(dm1_modern_temporal_resolve(&frame,&history,scratch,0.85f));
 assert(memcmp(previousRaw,frame.hdrRgb,N*3*sizeof(float))==0);
 free(frame.hdrRgb);free(frame.depth);free(frame.normalXyz);
 free(frame.velocityXy);free(frame.materialId);
 free(history.hdrRgb);free(history.depth);free(history.normalXyz);
 free(scratch);free(previousRaw);free(previousResolved);
 return 0;
}

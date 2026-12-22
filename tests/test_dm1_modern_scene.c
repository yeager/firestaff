#include "dm1_modern_scene.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
int main(void) {
 enum { W=64,H=48,N=W*H };
 Dm1ModernScene scene; Dm1ModernCamera camera={0}; Dm1ModernFrame frame={0};
 Dm1ModernPostFx post={0}; float *scratch,*baseline;
 Dm1ModernTemporalHistory history={0};
 unsigned char rgba[N*4]; int i, sawWall=0, sawFloor=0, sawVelocity=0;
 dm1_modern_scene_init(&scene);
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

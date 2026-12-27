#include "dm1_modern_scene.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr,"FAIL %s:%d: %s\n",\
 __FILE__,__LINE__,#expr);return 1; } } while(0)

int main(void){
 enum { W=64,H=48,N=W*H };
 Dm1ModernScene scene;
 Dm1ModernCamera camera={0};
 Dm1ModernFrame frame={0};
 float base,changed,opacity;
 size_t center=(H/2)*W+W/2;
 dm1_modern_scene_init(&scene);
 scene.atmosphere.density=0.0f;
 CHECK(dm1_modern_scene_set_cell(&scene,8,5,1,2));
 camera.x=5.5f;camera.z=5.5f;camera.fieldOfViewRadians=1.1f;
 frame.width=W;frame.height=H;
 frame.hdrRgb=(float *)calloc(N*3,sizeof(float));
 frame.depth=(float *)calloc(N,sizeof(float));
 frame.normalXyz=(float *)calloc(N*3,sizeof(float));
 frame.velocityXy=(float *)calloc(N*2,sizeof(float));
 frame.materialId=(uint16_t *)calloc(N,sizeof(uint16_t));
 CHECK(frame.hdrRgb&&frame.depth&&frame.normalXyz&&frame.velocityXy&&frame.materialId);
 CHECK(dm1_modern_scene_render(&scene,&camera,&frame));
 CHECK(frame.materialId[center]==2);
 base=frame.hdrRgb[center*3];
 scene.atmosphere.density=0.25f;
 scene.atmosphere.heightFalloff=0.0f;
 scene.atmosphere.maxOpacity=1.0f;
 scene.atmosphere.color[0]=1.0f;
 CHECK(dm1_modern_scene_render(&scene,&camera,&frame));
 changed=frame.hdrRgb[center*3];
 opacity=(changed-base)/(1.0f-base);
 CHECK(opacity>0.0f&&opacity<=0.1501f);
 scene.atmosphere.density=0.0f;
 CHECK(dm1_modern_scene_render(&scene,&camera,&frame));
 CHECK(frame.hdrRgb[center*3]==base);
 CHECK(dm1_modern_scene_set_cell(&scene,8,5,1,0));
 CHECK(dm1_modern_scene_render(&scene,&camera,&frame));
 base=frame.hdrRgb[center*3];
 scene.atmosphere.density=0.25f;
 CHECK(dm1_modern_scene_render(&scene,&camera,&frame));
 opacity=(frame.hdrRgb[center*3]-base)/(1.0f-base);
 CHECK(opacity>0.15f&&opacity<=0.3501f);
 free(frame.hdrRgb);free(frame.depth);free(frame.normalXyz);
 free(frame.velocityXy);free(frame.materialId);
 return 0;
}

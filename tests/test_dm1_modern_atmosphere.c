#include "dm1_modern_scene.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
 /* Compare the exact line integral with independent quadrature on
  * two oblique rays to the same wall, above and below eye level. */
 float plain[2],air[2],focal=W/(2.0f*tanf(0.55f));
 scene.atmosphere.density=0.0f;
 CHECK(dm1_modern_scene_render(&scene,&camera,&frame));
 for(int j=0;j<2;j++){
  int pixel=(H/2+(j?6:-7))*W+W/2+7;
  CHECK(fabsf(frame.depth[pixel]-2.5f)<0.001f);
  plain[j]=frame.hdrRgb[3*pixel];
 }
 scene.atmosphere.density=0.09f;
 scene.atmosphere.heightFalloff=2.1f;
 CHECK(dm1_modern_scene_render(&scene,&camera,&frame));
 for(int j=0;j<2;j++){
  int pixel=(H/2+(j?6:-7))*W+W/2+7;
  float dy=(j?-6.5f:6.5f)/focal,dx=7.5f/focal;
  float path=2.5f*sqrtf(1.0f+dx*dx+dy*dy),tau=0.0f;
  for(int n=0;n<128;n++)
   tau+=0.09f*path/128.0f*expf(-2.1f*(0.5f+2.5f*dy*(n+0.5f)/128.0f));
  air[j]=(frame.hdrRgb[3*pixel]-plain[j])/(1.0f-plain[j]);
  CHECK(fabsf(air[j]-(1.0f-expf(-tau)))<0.00001f);
 }
 CHECK(air[1]>air[0]);
 /* Light behind the first surface cannot illuminate the air ahead of it. */
 base=frame.hdrRgb[3*center];
 scene.pointLightPosition[0]=9.5f;
 scene.pointLightPosition[2]=5.5f;
 scene.pointLightIntensity=4.0f;
 scene.pointLightRadius=1.0f;
 scene.pointLightPhysical=1;
 scene.pointLightColor[0]=1.0f;
 CHECK(dm1_modern_scene_render(&scene,&camera,&frame));
 CHECK(base==frame.hdrRgb[3*center]);
 /* A one-cell aperture on the negative Z side admits exactly one
  * cell's share of the 2.5-cell ray. A wall at the opening seals it.
  * With a horizontal directional light there is no sky path. */
 scene.pointLightIntensity=0.0f;
 scene.lightDirection[0]=0.0f;scene.lightDirection[1]=1.0f;scene.lightDirection[2]=-3.0f;
 scene.lightIntensity=6.0f;
 scene.atmosphere.heightFalloff=0.0f;
 CHECK(dm1_modern_scene_render(&scene,&camera,&frame));
 base=frame.hdrRgb[center*3];
 Dm1ModernSkyAperture *sky=&scene.skyAperture;
 sky->minX=6.0f;sky->maxX=7.0f;sky->minZ=3.5f;sky->maxZ=4.5f;
 memset(sky->transmission,128,sizeof(sky->transmission));
 CHECK(dm1_modern_scene_render(&scene,&camera,&frame));
 float path=2.5f*sqrtf(1.0f+0.5f/(focal*focal));
 float expected=(1.0f-expf(-0.09f*path))*(128.0f/255.0f)*(1.0f/2.5f)*(6.0f/12.5663706f);
 CHECK(fabsf(frame.hdrRgb[center*3]-base-expected)<0.00001f);
 CHECK(dm1_modern_scene_set_cell(&scene,6,4,1,0));
 CHECK(dm1_modern_scene_render(&scene,&camera,&frame));
 CHECK(frame.hdrRgb[center*3]==base);
 CHECK(dm1_modern_scene_set_cell(&scene,6,4,0,0));
 sky->minZ=5.0f;sky->maxZ=6.0f;
 scene.lightDirection[1]=0.0f;
 CHECK(dm1_modern_scene_render(&scene,&camera,&frame));
 base=frame.hdrRgb[center*3];
 memset(sky->transmission,0,sizeof(sky->transmission));
 CHECK(dm1_modern_scene_render(&scene,&camera,&frame));
 CHECK(frame.hdrRgb[center*3]==base);
 /* A closed canopy still blocks the direct term in clear air.
  * The centre ray reaches a positive-X wall at an exact cell edge. */
 scene.atmosphere.density=0.0f;
 scene.lightDirection[0]=-1.0f;scene.lightDirection[1]=1.0f;scene.lightDirection[2]=0.0f;
 sky->minX=7.0f;sky->maxX=8.0f;
 CHECK(dm1_modern_scene_render(&scene,&camera,&frame));
 base=frame.hdrRgb[center*3];
 scene.lightIntensity=0.0f;
 CHECK(dm1_modern_scene_render(&scene,&camera,&frame));
 CHECK(base==frame.hdrRgb[center*3]);
 scene.lightIntensity=6.0f;
 memset(sky->transmission,255,sizeof(sky->transmission));
 CHECK(dm1_modern_scene_render(&scene,&camera,&frame));
 changed=frame.hdrRgb[center*3];
 CHECK(changed>base+0.02f);
 scene.lightDirection[1]=0.0f;
 CHECK(dm1_modern_scene_render(&scene,&camera,&frame));
 base=frame.hdrRgb[center*3];
 scene.lightIntensity=0.0f;
 CHECK(dm1_modern_scene_render(&scene,&camera,&frame));
 CHECK(frame.hdrRgb[center*3]==base);
 scene.lightIntensity=6.0f;
 scene.lightDirection[1]=1.0f;
 *sky=(Dm1ModernSkyAperture){0};
 CHECK(dm1_modern_scene_render(&scene,&camera,&frame));
 CHECK(frame.hdrRgb[center*3]==changed);
 free(frame.hdrRgb);free(frame.depth);free(frame.normalXyz);
 free(frame.velocityXy);free(frame.materialId);
 return 0;
}

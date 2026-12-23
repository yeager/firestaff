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

enum { W=448,H=272,N=W*H,ENV_W=128,ENV_H=64 };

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

static double frame_difference(const Dm1ModernFrame *a,const Dm1ModernFrame *b){
 double difference=0.0;int samples=0,pixel,channel;
 for(pixel=0;pixel<N;pixel++)if(a->materialId[pixel]==1){
  assert(b->materialId[pixel]==1);
  for(channel=0;channel<3;channel++)
   difference+=fabs((double)a->hdrRgb[pixel*3+channel]-
                    b->hdrRgb[pixel*3+channel]);
  samples+=3;
 }
 assert(samples>N/3);
 return difference/samples;
}

static double floor_variance(const Dm1ModernFrame *frame){
 double sum=0.0,squared=0.0;int count=0,pixel;
 for(pixel=0;pixel<N;pixel++)if(frame->materialId[pixel]==1){
  double red=frame->hdrRgb[pixel*3];
  sum+=red;squared+=red*red;count++;
 }
 assert(count>N/9);
 return squared/count-(sum/count)*(sum/count);
}

int main(void){
 Dm1ModernScene *scene=malloc(sizeof(*scene));
 Dm1ModernCamera camera={0};
 Dm1ModernSpecularEnvironment cache={0};
 Dm1ModernFrame legacy={0},filtered={0},normalMapped={0};
 float *environmentRgb=malloc((size_t)ENV_W*ENV_H*3*sizeof(float));
 Dm1ModernTexture normalMap;
 clock_t start;double buildMs,legacyMs,filteredMs;
 double metalLow,metalHigh,dielectricHigh,legacyVariance,filteredVariance;
 int x,y,metal,roughStep,normalStep;
 uint64_t hash=UINT64_C(14695981039346656037);
 assert(scene&&environmentRgb&&allocate(&legacy)&&allocate(&filtered)&&
        allocate(&normalMapped));
 for(y=0;y<ENV_H;y++)for(x=0;x<ENV_W;x++){
  size_t i=((size_t)y*ENV_W+x)*3;
  environmentRgb[i]=0.05f+((x%16)<4?4.0f:0.0f);
  environmentRgb[i+1]=0.08f;
  environmentRgb[i+2]=0.05f+((x%16)>=8&&(x%16)<12?2.0f:0.0f);
 }
 dm1_modern_scene_init(scene);
 scene->environment=(Dm1ModernEnvironment){environmentRgb,ENV_W,ENV_H,ENV_W*3};
 scene->lightIntensity=0.0f;
 camera.x=5.5f;camera.z=5.5f;
 camera.previousX=camera.x;camera.previousZ=camera.z;
 camera.fieldOfViewRadians=1.1f;
 start=clock();
 assert(dm1_modern_specular_environment_build(&cache,&scene->environment,
                                               scene->environmentColor));
 buildMs=(double)(clock()-start)*1000.0/CLOCKS_PER_SEC;
 assert(cache.rgb&&cache.diffuse&&cache.sourceRgb==environmentRgb);
 {
  Dm1ModernEnvironment invalid=scene->environment;
  float *original=cache.rgb;
  invalid.strideFloats=ENV_W*3-1;
  assert(!dm1_modern_specular_environment_build(&cache,&invalid,
                                                scene->environmentColor));
  assert(cache.rgb==original);
 }
 scene->materials[1].roughnessMap=(Dm1ModernTexture){0};
 normalMap=scene->materials[1].normal;
 scene->materials[1].normal=(Dm1ModernTexture){0};
 scene->specularEnvironment=NULL;
 assert(dm1_modern_scene_render(scene,&camera,&legacy));
 cache.sourceWidth=ENV_W-1;
 scene->specularEnvironment=&cache;
 assert(dm1_modern_scene_render(scene,&camera,&filtered));
 assert(memcmp(legacy.hdrRgb,filtered.hdrRgb,N*3*sizeof(float))==0);
 cache.sourceWidth=ENV_W;
 for(metal=0;metal<=1;metal++)for(roughStep=0;roughStep<2;roughStep++){
  double response;
  scene->materials[1].metallic=(float)metal;
  scene->materials[1].roughness=roughStep?0.9f:0.08f;
  scene->specularEnvironment=NULL;
  assert(dm1_modern_scene_render(scene,&camera,&legacy));
  scene->specularEnvironment=&cache;
  assert(dm1_modern_scene_render(scene,&camera,&filtered));
  response=frame_difference(&legacy,&filtered);
  assert(response>0.00001);
  if(metal&&roughStep){
   metalHigh=response;
   legacyVariance=floor_variance(&legacy);
   filteredVariance=floor_variance(&filtered);
  }else if(metal)metalLow=response;
  else if(roughStep)dielectricHigh=response;
 }
 assert(metalHigh>0.00001);
 assert(filteredVariance<legacyVariance);
 assert(dielectricHigh>0.00001);
 scene->materials[1].metallic=1.0f;
 scene->materials[1].roughness=0.5f;
 scene->materials[1].normal=normalMap;
 scene->specularEnvironment=&cache;
 assert(dm1_modern_scene_render(scene,&camera,&normalMapped));
 scene->materials[1].normal=(Dm1ModernTexture){0};
 assert(dm1_modern_scene_render(scene,&camera,&filtered));
 assert(frame_difference(&normalMapped,&filtered)>0.00001);
 scene->materials[1].normal=normalMap;
 for(normalStep=0;normalStep<2;normalStep++){
  int pass;start=clock();
  scene->specularEnvironment=normalStep?&cache:NULL;
  for(pass=0;pass<8;pass++)
   assert(dm1_modern_scene_render(scene,&camera,&filtered));
  if(normalStep)filteredMs=(double)(clock()-start)*1000.0/
      (CLOCKS_PER_SEC*8.0);
  else legacyMs=(double)(clock()-start)*1000.0/
      (CLOCKS_PER_SEC*8.0);
 }
 {
  const uint8_t *bytes=(const uint8_t *)filtered.hdrRgb;
  size_t i;
  for(i=0;i<(size_t)N*3*sizeof(float);i++){
   hash^=bytes[i];hash*=UINT64_C(1099511628211);
  }
 }
 printf("Specular mip build %.3f ms; metal low/high rough response %.5f/%.5f; dielectric high response %.5f; metal rough variance %.5f->%.5f; 448x272 render %.3f->%.3f ms; HDR hash %016llx\n",
     buildMs,metalLow,metalHigh,dielectricHigh,
     legacyVariance,filteredVariance,legacyMs,filteredMs,
     (unsigned long long)hash);
 dm1_modern_specular_environment_destroy(&cache);
 release(&legacy);release(&filtered);release(&normalMapped);
 free(environmentRgb);free(scene);
 return 0;
}

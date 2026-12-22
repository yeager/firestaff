#include "dm1_modern_gl.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int frame_alloc(Dm1ModernFrame *f,int w,int h){
 size_t n=(size_t)w*h;f->width=w;f->height=h;
 f->hdrRgb=calloc(n*3,sizeof(float));f->depth=calloc(n,sizeof(float));
 f->normalXyz=calloc(n*3,sizeof(float));f->velocityXy=calloc(n*2,sizeof(float));
 f->materialId=calloc(n,sizeof(uint16_t));
 return f->hdrRgb&&f->depth&&f->normalXyz&&f->velocityXy&&f->materialId;
}
static void frame_free(Dm1ModernFrame *f){
 free(f->hdrRgb);free(f->depth);free(f->normalXyz);
 free(f->velocityXy);free(f->materialId);
}
int main(void){
 enum {W=448,H=272,N=W*H};
 SDL_Window *window;SDL_GLContext context;Dm1ModernGl gl={0};
 Dm1ModernScene scene;Dm1ModernCamera camera={0};Dm1ModernPrimitive object={0};
 Dm1ModernFrame cpu={0},gpu={0};float *cpuBase,*gpuBase;
 int i,cpuHits=0,gpuHits=0,overlap=0;uint64_t start,cpuNs=0,gpuNs=0,cpuBaseNs=0,gpuBaseNs=0;
 if(!SDL_Init(SDL_INIT_VIDEO)){
  SDL_Quit();SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"offscreen");
  if(!SDL_Init(SDL_INIT_VIDEO))return 77;
 }
 if(!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))return 77;
 window=SDL_CreateWindow("Modern floor contacts",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
 if(!window)return 77;
 context=SDL_GL_CreateContext(window);if(!context)return 77;
 dm1_modern_scene_init(&scene);
 camera.x=5.5f;camera.z=5.5f;camera.previousX=camera.x;
 camera.previousZ=camera.z;camera.fieldOfViewRadians=1.1f;
 scene.lightDirection[0]=-0.4f;scene.lightDirection[1]=0.7f;
 scene.lightDirection[2]=0.4f;
 object.kind=DM1_MODERN_ITEM;object.x=7.0f;object.z=5.5f;object.y=-0.22f;
 object.previousX=object.x;object.previousZ=object.z;object.previousY=object.y;
 object.width=0.45f;object.height=0.45f;object.materialId=3;
 if(!dm1_modern_scene_add_primitive(&scene,&object)||
    !frame_alloc(&cpu,W,H)||!frame_alloc(&gpu,W,H)||
    !dm1_modern_gl_create(&gl,W,H))return 2;
 cpuBase=malloc(N*3*sizeof(float));gpuBase=malloc(N*3*sizeof(float));
 if(!cpuBase||!gpuBase)return 3;
 start=SDL_GetTicksNS();
 if(!dm1_modern_scene_render(&scene,&camera,&cpu))return 4;
 cpuBaseNs=SDL_GetTicksNS()-start;
 start=SDL_GetTicksNS();
 if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 4;
 gpuBaseNs=SDL_GetTicksNS()-start;
 memcpy(cpuBase,cpu.hdrRgb,N*3*sizeof(float));
 memcpy(gpuBase,gpu.hdrRgb,N*3*sizeof(float));
 scene.primitiveContactShadowStrength=1.0f;
 start=SDL_GetTicksNS();
 if(!dm1_modern_scene_render(&scene,&camera,&cpu))return 5;
 cpuNs=SDL_GetTicksNS()-start;
 start=SDL_GetTicksNS();
 if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 6;
 gpuNs=SDL_GetTicksNS()-start;
 for(i=0;i<N;i++){
  int a=cpuBase[i*3]-cpu.hdrRgb[i*3]>0.0001f;
  int b=gpuBase[i*3]-gpu.hdrRgb[i*3]>0.0001f;
  if(a){if(cpu.materialId[i]!=scene.floorMaterialId||cpu.normalXyz[i*3+1]<0.9f)return 7;cpuHits++;}
  if(b){if(gpu.materialId[i]!=scene.floorMaterialId||gpu.normalXyz[i*3+1]<0.9f)return 8;gpuHits++;}
  if(a&&b)overlap++;
 }
 if(cpuHits<10||gpuHits<10||overlap<5)return 9;
 /* Warm-frame comparison excludes one-time GL scene/material setup. */
 for(i=0;i<12;i++){
  scene.primitiveContactShadowStrength=0.0f;
  start=SDL_GetTicksNS();if(!dm1_modern_scene_render(&scene,&camera,&cpu))return 13;
  cpuBaseNs+=SDL_GetTicksNS()-start;
  start=SDL_GetTicksNS();if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 14;
  gpuBaseNs+=SDL_GetTicksNS()-start;
  scene.primitiveContactShadowStrength=1.0f;
  start=SDL_GetTicksNS();if(!dm1_modern_scene_render(&scene,&camera,&cpu))return 15;
  cpuNs+=SDL_GetTicksNS()-start;
  start=SDL_GetTicksNS();if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 16;
  gpuNs+=SDL_GetTicksNS()-start;
 }
 printf("contact floor pixels CPU=%d GPU=%d overlap=%d; CPU %.3f->%.3f ms GPU+readback %.3f->%.3f ms\n",
   cpuHits,gpuHits,overlap,cpuBaseNs/13000000.0,cpuNs/13000000.0,
   gpuBaseNs/13000000.0,gpuNs/13000000.0);
 {
  uint64_t disabled,enabled;int run;
  scene.primitiveContactShadowStrength=0.0f;
  start=SDL_GetTicksNS();
  for(run=0;run<100;run++)dm1_modern_contact_shadows(&scene,&camera,&gpu);
  disabled=SDL_GetTicksNS()-start;
  scene.primitiveContactShadowStrength=1.0f;
  start=SDL_GetTicksNS();
  for(run=0;run<100;run++)dm1_modern_contact_shadows(&scene,&camera,&gpu);
  enabled=SDL_GetTicksNS()-start;
  printf("contact pass only %.4f ms disabled, %.4f ms enabled\n",
   disabled/100000000.0,enabled/100000000.0);
 }
 for(i=DM1_MODERN_CREATURE;i<=DM1_MODERN_PROJECTILE;i++){
  int pixel,changed=0;
  scene.primitives[0].kind=(Dm1ModernPrimitiveKind)i;
  scene.primitiveContactShadowStrength=0.0f;
  if(!dm1_modern_scene_render(&scene,&camera,&cpu))return 10;
  memcpy(cpuBase,cpu.hdrRgb,N*3*sizeof(float));
  scene.primitiveContactShadowStrength=1.0f;
  if(!dm1_modern_scene_render(&scene,&camera,&cpu))return 11;
  for(pixel=0;pixel<N;pixel++)
   changed+=cpuBase[pixel*3]-cpu.hdrRgb[pixel*3]>0.0001f;
  if(changed<10)return 12;
 }
 free(cpuBase);free(gpuBase);frame_free(&cpu);frame_free(&gpu);
 dm1_modern_gl_destroy(&gl);SDL_GL_DestroyContext(context);
 SDL_DestroyWindow(window);SDL_Quit();return 0;
}

#include "dm1_modern_gl.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr,"FAIL %s:%d: %s\n",\
 __FILE__,__LINE__,#expr);return 1; } } while(0)

static int init_frame(Dm1ModernFrame *frame,int width,int height,int cpu){
 size_t pixels=(size_t)width*height;
 frame->width=width;frame->height=height;
 frame->hdrRgb=(float *)calloc(pixels*3,sizeof(float));
 frame->depth=(float *)calloc(pixels,sizeof(float));
 frame->materialId=(uint16_t *)calloc(pixels,sizeof(uint16_t));
 if(cpu){
  frame->normalXyz=(float *)calloc(pixels*3,sizeof(float));
  frame->velocityXy=(float *)calloc(pixels*2,sizeof(float));
 }
 return frame->hdrRgb&&frame->depth&&frame->materialId&&
        (!cpu||(frame->normalXyz&&frame->velocityXy));
}

int main(void){
 enum { W=96,H=64,N=W*H };
 SDL_Window *window;
 SDL_GLContext context;
 Dm1ModernGl gl={0};
 Dm1ModernScene scene;
 Dm1ModernCamera camera={0};
 Dm1ModernFrame cpu={0},gpu={0};
 float *cpuHard,*gpuHard,cpuDelta=0.0f,gpuDelta=0.0f,deltaError=0.0f;
 int i,compared=0;
 if(!SDL_Init(SDL_INIT_VIDEO)){
  SDL_Quit();SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"offscreen");
  if(!SDL_Init(SDL_INIT_VIDEO))return 77;
 }
 if(!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))return 77;
 window=SDL_CreateWindow("Modern shadow softness",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
 if(!window)return 77;
 context=SDL_GL_CreateContext(window);if(!context)return 77;
 dm1_modern_scene_init(&scene);
 CHECK(dm1_modern_scene_set_cell(&scene,6,5,1,0));
 scene.pointLightPosition[0]=7.5f;scene.pointLightPosition[2]=5.5f;
 scene.pointLightColor[0]=1.0f;scene.pointLightColor[1]=0.8f;
 scene.pointLightColor[2]=0.6f;scene.pointLightIntensity=20.0f;
 scene.pointLightRadius=6.0f;
 camera.x=5.5f;camera.z=4.5f;camera.fieldOfViewRadians=1.1f;
 CHECK(init_frame(&cpu,W,H,1)&&init_frame(&gpu,W,H,0));
 cpuHard=(float *)malloc(N*3*sizeof(float));gpuHard=(float *)malloc(N*3*sizeof(float));
 CHECK(cpuHard&&gpuHard&&dm1_modern_gl_create(&gl,W,H));
 CHECK(dm1_modern_scene_render(&scene,&camera,&cpu));
 CHECK(dm1_modern_gl_render(&gl,&scene,&camera,&gpu));
 for(i=0;i<N*3;i++){cpuHard[i]=cpu.hdrRgb[i];gpuHard[i]=gpu.hdrRgb[i];}
 scene.pointShadowSoftnessRadians=0.08f;
 CHECK(dm1_modern_scene_render(&scene,&camera,&cpu));
 CHECK(dm1_modern_gl_render(&gl,&scene,&camera,&gpu));
 for(i=0;i<N;i++)if(cpu.materialId[i]==gpu.materialId[i]&&cpu.depth[i]<30.0f){
  float a=cpu.hdrRgb[i*3]-cpuHard[i*3];
  float b=gpu.hdrRgb[i*3]-gpuHard[i*3];
  cpuDelta+=fabsf(a);gpuDelta+=fabsf(b);deltaError+=fabsf(a-b);compared++;
 }
 CHECK(compared>N/2&&cpuDelta>0.1f&&gpuDelta>0.1f);
 CHECK(deltaError<cpuDelta*0.5f);
 {
  float *shadowed=(float *)malloc(N*sizeof(float));
  float *gpuShadowed=(float *)malloc(N*sizeof(float));
  float *shadowDepth=(float *)malloc(N*sizeof(float));
  uint16_t *shadowId=(uint16_t *)malloc(N*sizeof(uint16_t));
  float cpuGain=0.0f,gpuGain=0.0f;
  CHECK(shadowed&&gpuShadowed&&shadowDepth&&shadowId);
  for(i=0;i<N;i++){
   shadowed[i]=cpu.hdrRgb[i*3];gpuShadowed[i]=gpu.hdrRgb[i*3];
   shadowDepth[i]=cpu.depth[i];
   shadowId[i]=cpu.materialId[i];
  }
  CHECK(dm1_modern_scene_set_cell(&scene,6,5,0,0));
  CHECK(dm1_modern_scene_render(&scene,&camera,&cpu));
  for(i=0;i<N;i++)if(shadowId[i]==1&&cpu.materialId[i]==1&&
                         fabsf(shadowDepth[i]-cpu.depth[i])<0.001f)
   cpuGain+=fmaxf(0.0f,cpu.hdrRgb[i*3]-shadowed[i]);
  CHECK(cpuGain>0.1f);
  CHECK(dm1_modern_gl_render(&gl,&scene,&camera,&gpu));
  for(i=0;i<N;i++)if(shadowId[i]==1&&gpu.materialId[i]==1&&
                         fabsf(shadowDepth[i]-gpu.depth[i])<0.001f)
   gpuGain+=fmaxf(0.0f,gpu.hdrRgb[i*3]-gpuShadowed[i]);
  CHECK(gpuGain>0.1f);
  free(shadowed);free(gpuShadowed);free(shadowDepth);free(shadowId);
 }
 /* Compare the physical attenuation contribution independently of the
  * existing environment and directional lighting. */
 scene.pointLightIntensity=0.0f;
 CHECK(dm1_modern_scene_render(&scene,&camera,&cpu));
 CHECK(dm1_modern_gl_render(&gl,&scene,&camera,&gpu));
 for(i=0;i<N;i++){cpuHard[i]=cpu.hdrRgb[i*3];gpuHard[i]=gpu.hdrRgb[i*3];}
 scene.pointLightPosition[0]=6.5f;scene.pointLightPosition[1]=0.2f;
 scene.pointLightPosition[2]=5.5f;scene.pointLightRadius=4.0f;
 scene.pointLightIntensity=0.7f;scene.pointLightPhysical=1;
 CHECK(dm1_modern_scene_render(&scene,&camera,&cpu));
 CHECK(dm1_modern_gl_render(&gl,&scene,&camera,&gpu));
 {
  float gain=0.0f,error=0.0f;
  for(i=0;i<N;i++)if(cpu.materialId[i]==gpu.materialId[i]&&cpu.depth[i]<10.0f){
   float a=cpu.hdrRgb[i*3]-cpuHard[i],b=gpu.hdrRgb[i*3]-gpuHard[i];
   gain+=fabsf(a);error+=fabsf(a-b);
  }
  CHECK(gain>1.0f&&error<gain*0.15f);
 }
 dm1_modern_gl_destroy(&gl);
 SDL_GL_DestroyContext(context);SDL_DestroyWindow(window);SDL_Quit();
 free(cpu.hdrRgb);free(cpu.depth);free(cpu.materialId);
 free(cpu.normalXyz);free(cpu.velocityXy);
 free(gpu.hdrRgb);free(gpu.depth);free(gpu.materialId);
 free(cpuHard);free(gpuHard);
 return 0;
}

#include "dm1_modern_gl.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static int alloc_frame(Dm1ModernFrame *f,int w,int h){
 size_t n=(size_t)w*h;
 f->width=w;f->height=h;
 f->hdrRgb=calloc(n*3,sizeof(float));f->depth=calloc(n,sizeof(float));
 f->normalXyz=calloc(n*3,sizeof(float));f->velocityXy=calloc(n*2,sizeof(float));
 f->materialId=calloc(n,sizeof(uint16_t));
 return f->hdrRgb&&f->depth&&f->normalXyz&&f->velocityXy&&f->materialId;
}
int main(void){
 enum {W=448,H=272};
 SDL_Window *window;SDL_GLContext context;Dm1ModernGl gl={0};
 Dm1ModernScene scene;Dm1ModernCamera camera={0};
 Dm1ModernFrame cpu={0},gpu={0};int y,cpuFloor=0,gpuFloor=0;
 if(!SDL_Init(SDL_INIT_VIDEO)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))return 77;
 window=SDL_CreateWindow("boundary probe",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
 if(!window)return 77;
 context=SDL_GL_CreateContext(window);if(!context)return 77;
 dm1_modern_scene_init(&scene);
 dm1_modern_scene_set_cell(&scene,0,16,0,0);
 scene.sourceClass[16][0]=1;
 dm1_modern_scene_set_cell(&scene,1,16,0,0);
 scene.sourceClass[16][1]=1;
 camera.x=camera.previousX=1.5f;camera.z=camera.previousZ=16.5f;
 camera.yawRadians=camera.previousYawRadians=3.141592654f;
 camera.fieldOfViewRadians=1.1f;
 if(!alloc_frame(&cpu,W,H)||!alloc_frame(&gpu,W,H)||
    !dm1_modern_scene_render(&scene,&camera,&cpu)||
    !dm1_modern_gl_create(&gl,W,H)||
    !dm1_modern_gl_upload_materials(&gl,&scene)||
    !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 2;
 for(y=0;y<H;y++){
  size_t pixel=(size_t)y*W+W/2;
  cpuFloor+=cpu.materialId[pixel]==scene.floorMaterialId;
  gpuFloor+=gpu.materialId[pixel]==scene.floorMaterialId;
  if(y==150||y==200||y==250||y==265)
   printf("y=%d cpu=%u depth=%.2f gpu=%u depth=%.2f\n",y,
          cpu.materialId[pixel],cpu.depth[pixel],
          gpu.materialId[pixel],gpu.depth[pixel]);
 }
 printf("center-column floor pixels CPU=%d GPU=%d\n",cpuFloor,gpuFloor);
 return cpuFloor>gpuFloor+50?0:3;
}

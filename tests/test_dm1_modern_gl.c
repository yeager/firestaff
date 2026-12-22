#include "dm1_modern_gl.h"

#include <SDL3/SDL.h>
#include <assert.h>
#include <math.h>
#include <stdlib.h>

int main(void){
 enum { W=96,H=64,N=W*H };
 SDL_Window *window;
 SDL_GLContext context;
 Dm1ModernGl backend={0};
 Dm1ModernScene scene;
 Dm1ModernCamera camera={0};
 Dm1ModernFrame frame={0};
 int i,sawFloor=0,sawWall=0;
 float before,withAlbedo;
 static const uint8_t albedo[4]={70,40,30,255};
 static const uint8_t normal[4]={130,127,255,255};
 static const uint8_t roughness[4]={80,80,80,255};
 static const float environment[3]={4.0f,0.2f,0.2f};
 if(!SDL_Init(SDL_INIT_VIDEO)){
  SDL_Quit();
  SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"offscreen");
  if(!SDL_Init(SDL_INIT_VIDEO))return 77;
 }
 if(!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))return 77;
 window=SDL_CreateWindow("DM1 modern GPU smoke",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
 if(!window)return 77;
 context=SDL_GL_CreateContext(window);
 if(!context)return 77;
 dm1_modern_scene_init(&scene);
 for(i=3;i<8;i++)assert(dm1_modern_scene_set_cell(&scene,8,i,1,0));
 camera.x=5.5f;camera.z=5.5f;camera.fieldOfViewRadians=1.1f;
 frame.width=W;frame.height=H;
 frame.hdrRgb=calloc(N*3,sizeof(float));frame.depth=calloc(N,sizeof(float));
 frame.materialId=calloc(N,sizeof(unsigned short));
 assert(frame.hdrRgb&&frame.depth&&frame.materialId);
 assert(dm1_modern_gl_create(&backend,W,H));
 assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
 for(i=0;i<N;i++){
  assert(isfinite(frame.hdrRgb[i*3])&&isfinite(frame.depth[i]));
  sawWall|=frame.materialId[i]==0&&frame.depth[i]<30.0f;
  sawFloor|=frame.materialId[i]==1&&frame.depth[i]<30.0f;
 }
 assert(sawWall&&sawFloor);
 assert(frame.materialId[(H/2)*W+W/2]==0);
 before=frame.hdrRgb[((H/2)*W+W/2)*3];
 scene.materials[0].albedo=(Dm1ModernTexture){albedo,1,1,4};
 scene.materials[0].normal=(Dm1ModernTexture){normal,1,1,4};
 scene.materials[0].roughnessMap=(Dm1ModernTexture){roughness,1,1,4};
 assert(dm1_modern_gl_upload_materials(&backend,&scene));
 assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
 withAlbedo=frame.hdrRgb[((H/2)*W+W/2)*3];
 assert(fabsf(withAlbedo-before)>0.001f);
 scene.environment=(Dm1ModernEnvironment){environment,1,1,3};
 assert(dm1_modern_gl_upload_materials(&backend,&scene));
 assert(dm1_modern_gl_render(&backend,&scene,&camera,&frame));
 assert(fabsf(frame.hdrRgb[((H/2)*W+W/2)*3]-withAlbedo)>0.001f);
 dm1_modern_gl_destroy(&backend);
 free(frame.hdrRgb);free(frame.depth);free(frame.materialId);
 SDL_GL_DestroyContext(context);SDL_DestroyWindow(window);SDL_Quit();
 return 0;
}

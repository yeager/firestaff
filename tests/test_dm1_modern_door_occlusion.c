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
 enum { W=448,H=272,N=W*H };
 SDL_Window *window;SDL_GLContext context;Dm1ModernGl gl={0};
 Dm1ModernScene scene;Dm1ModernCamera camera={0};
 Dm1ModernFrame cpu={0},gpu={0};
 int x,z,i,shared=0,mismatch=0,side=0;double depthError=0,colorError=0;
 uint64_t cpuNs=0,gpuNs=0,start;
 if(!SDL_Init(SDL_INIT_VIDEO)){
  SDL_Quit();SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"offscreen");
  if(!SDL_Init(SDL_INIT_VIDEO))return 77;
 }
 if(!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))return 77;
 window=SDL_CreateWindow("DM1 door occlusion",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
 if(!window)return 77;
 context=SDL_GL_CreateContext(window);if(!context)return 77;
 dm1_modern_scene_init(&scene);
 {
  Dm1ModernSourceDoor northSouth={1,0x9c,1,1,7,1,0};
  Dm1ModernSourceDoor eastWest={1,0x94,1,0,2,0,1};
  Dm1ModernSourceDoor invalid={1,0x00,1,0,0,0,0};
  if(!dm1_modern_scene_set_source_door(&scene,1,2,&northSouth)||
     !dm1_modern_scene_set_source_door(&scene,5,9,&eastWest)||
     scene.sourceDoor[2][1].rawSquare!=0x9c||
     scene.sourceDoor[9][5].rawSquare!=0x94||
     scene.sourceDoor[2][1].artType!=1||
     scene.sourceDoor[9][5].button!=1)return 11;
  if(dm1_modern_scene_set_source_door(&scene,1,2,&invalid)||
     scene.sourceDoor[2][1].rawSquare!=0x9c)return 12;
 }
 dm1_modern_scene_init(&scene);
 /* Source PC34 map0 grid around party (1,3,N). The party square is an
  * inactive teleporter; (1,2) is a closed source door, x=0/2 are walls. */
 for(z=1;z<=4;z++)for(x=0;x<=3;x++){
  int open=x==1&&z>=3;
  if(!dm1_modern_scene_set_cell(&scene,x,z,!open,x==1&&z==2?3:0))return 2;
  scene.sourceClass[z][x]=(uint8_t)(x==1&&z==2?4:open?1:0);
 }
 camera.x=1.5f;camera.z=3.5f;camera.yawRadians=-1.57079633f;
 camera.previousX=camera.x;camera.previousZ=camera.z;
 camera.previousYawRadians=camera.yawRadians;camera.fieldOfViewRadians=1.1f;
 if(!alloc_frame(&cpu,W,H)||!alloc_frame(&gpu,W,H)||
    !dm1_modern_gl_create(&gl,W,H))return 3;
 for(i=0;i<13;i++){
  start=SDL_GetTicksNS();if(!dm1_modern_scene_render(&scene,&camera,&cpu))return 4;
  if(i)cpuNs+=SDL_GetTicksNS()-start;
  start=SDL_GetTicksNS();if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 5;
  if(i)gpuNs+=SDL_GetTicksNS()-start;
 }
 for(i=0;i<N;i++){
  mismatch+=cpu.materialId[i]!=gpu.materialId[i];
  if(cpu.materialId[i]==gpu.materialId[i]&&cpu.depth[i]<30&&gpu.depth[i]<30){
   int c;shared++;depthError+=fabsf(cpu.depth[i]-gpu.depth[i]);
   for(c=0;c<3;c++)colorError+=fabsf(cpu.hdrRgb[i*3+c]-gpu.hdrRgb[i*3+c]);
  }
 }
 for(i=W*H/2+W*9/10;i<W*H/2+W;i++)
  side+=cpu.materialId[i]==0&&gpu.materialId[i]==0&&cpu.depth[i]<1.5f;
 printf("PC34 door 448x272: shared %d, depth MAE %.4f tile, HDR RGB MAE %.4f, material mismatches %d/%d, side wall %d px; CPU %.3f ms GPU+readback %.3f ms\n",
        shared,shared?depthError/shared:0.0,shared?colorError/(shared*3):0.0,
        mismatch,N,side,cpuNs/12000000.0,gpuNs/12000000.0);
 if(shared<N*9/10||depthError/shared>0.04||mismatch>N/50||side<10)return 6;
 /* The right door jamb gives way to the nearer side wall at x=407. */
 if(fabsf(cpu.depth[136*W+407]-gpu.depth[136*W+407])>0.005f)return 7;
 /* The PC34 map census contains both closed orientations. These four
  * source-reachable approach geometries cover the door from either side;
  * artwork/orientation bits are not represented in Dm1ModernScene yet. */
 for(int pose=0;pose<4;pose++){
  int ns=pose<2,doorX=8,doorZ=8,sharedPose=0,mismatchPose=0;
  int materialPair[4][4]={{0}};
  double depthPose=0.0;
  dm1_modern_scene_init(&scene);
  if(!dm1_modern_scene_set_cell(&scene,doorX,doorZ,1,3))return 8;
  scene.sourceClass[doorZ][doorX]=4;
  if(ns){
   if(!dm1_modern_scene_set_cell(&scene,doorX-1,doorZ,1,0)||
      !dm1_modern_scene_set_cell(&scene,doorX+1,doorZ,1,0))return 8;
   camera.x=8.5f;camera.z=pose==0?10.5f:6.5f;
   camera.yawRadians=pose==0?-1.57079633f:1.57079633f;
  }else{
   if(!dm1_modern_scene_set_cell(&scene,doorX,doorZ-1,1,0)||
      !dm1_modern_scene_set_cell(&scene,doorX,doorZ+1,1,0))return 8;
   camera.x=pose==2?6.5f:10.5f;camera.z=8.5f;
   camera.yawRadians=pose==2?0.0f:3.14159265f;
  }
  camera.previousX=camera.x;camera.previousZ=camera.z;
  camera.previousYawRadians=camera.yawRadians;
  if(!dm1_modern_scene_render(&scene,&camera,&cpu)||
     !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 9;
  for(i=0;i<N;i++){
   mismatchPose+=cpu.materialId[i]!=gpu.materialId[i];
   if(cpu.materialId[i]<4&&gpu.materialId[i]<4)
    materialPair[cpu.materialId[i]][gpu.materialId[i]]++;
   if(cpu.materialId[i]==gpu.materialId[i]&&cpu.depth[i]<30&&gpu.depth[i]<30){
    sharedPose++;depthPose+=fabsf(cpu.depth[i]-gpu.depth[i]);
   }
  }
  printf("door approach pose%d depth MAE %.4f, material mismatches %d/%d\n",
         pose,sharedPose?depthPose/sharedPose:0.0,mismatchPose,N);
  if(pose==0)for(int a=0;a<4;a++)for(int b=0;b<4;b++)
   if(a!=b&&materialPair[a][b])
    printf("material pair CPU%d GPU%d count%d\n",a,b,materialPair[a][b]);
  if(sharedPose<N*8/10||depthPose/sharedPose>0.04||mismatchPose>N/10)return 10;
 }
 dm1_modern_gl_destroy(&gl);SDL_GL_DestroyContext(context);
 SDL_DestroyWindow(window);SDL_Quit();return 0;
}

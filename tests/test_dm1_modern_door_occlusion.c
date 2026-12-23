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
  Dm1ModernSourceDoor northSouth={1,0x9c,1,1,7,1,0,1,{251,250,249}};
  Dm1ModernSourceDoor eastWest={1,0x94,1,0,2,0,1,0,{248,247,246}};
  Dm1ModernSourceDoor hallFront={1,0x9c,1,0,1,0,0,0,{248,247,246}};
  Dm1ModernSourceDoor invalid={1,0x00,1,0,0,0,0};
  if(!dm1_modern_scene_set_source_door(&scene,1,2,&northSouth)||
     !dm1_modern_scene_set_source_door(&scene,5,9,&eastWest)||
     !dm1_modern_scene_set_source_door(&scene,1,3,&hallFront)||
     scene.sourceDoor[2][1].rawSquare!=0x9c||
     scene.sourceDoor[9][5].rawSquare!=0x94||
     scene.sourceDoor[2][1].artType!=1||
     scene.sourceDoor[9][5].button!=1||
     scene.sourceDoor[2][1].frontGraphic[0]!=251||
     scene.sourceDoor[9][5].frontGraphic[2]!=246||
     scene.sourceDoor[3][1].ornamentOrdinal!=1)return 11;
  if(dm1_modern_scene_set_source_door(&scene,1,2,&invalid)||
     scene.sourceDoor[2][1].rawSquare!=0x9c)return 12;
  invalid=hallFront;invalid.frontGraphic[0]=0;
  if(dm1_modern_scene_set_source_door(&scene,1,3,&invalid)||
     scene.sourceDoor[3][1].frontGraphic[0]!=248)return 12;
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
  * these synthetic cases omit door thing artwork. */
 for(int pose=0;pose<4;pose++){
  int ns=pose<2,doorX=8,doorZ=8,sharedPose=0,mismatchPose=0;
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
   if(cpu.materialId[i]==gpu.materialId[i]&&cpu.depth[i]<30&&gpu.depth[i]<30){
    sharedPose++;depthPose+=fabsf(cpu.depth[i]-gpu.depth[i]);
   }
  }
  printf("door approach pose%d depth MAE %.4f, material mismatches %d/%d\n",
         pose,sharedPose?depthPose/sharedPose:0.0,mismatchPose,N);
  if(pose==0&&
     (cpu.materialId[230*W+W/2]!=scene.floorMaterialId||
      gpu.materialId[230*W+W/2]!=scene.floorMaterialId||
      gpu.depth[230*W+W/2]>3.0f))return 11;
  if(sharedPose<N*9/10||depthPose/sharedPose>0.04||mismatchPose>100)return 10;
 }
 /* Source F0172 uses square bit 3 and view parity to select DOOR_SIDE.
  * A side aspect is corridor geometry, while the perpendicular view sees
  * the recessed front slab. Test both raw orientations explicitly. */
 for(int orientation=0;orientation<2;orientation++)for(int side=0;side<2;side++){
  Dm1ModernSourceDoor source={1,(uint8_t)(orientation?0x9c:0x94),0,0,0,0,0};
  size_t center=(size_t)(H/2)*W+W/2;
  dm1_modern_scene_init(&scene);
  if(!dm1_modern_scene_set_cell(&scene,8,8,1,3)||
     !dm1_modern_scene_set_source_door(&scene,8,8,&source))return 13;
  scene.sourceClass[8][8]=4;
  if((orientation==1)==side){
   camera.x=6.5f;camera.z=8.5f;camera.yawRadians=0.0f;
  }else{
   camera.x=8.5f;camera.z=10.5f;camera.yawRadians=-1.57079633f;
  }
  camera.previousX=camera.x;camera.previousZ=camera.z;
  camera.previousYawRadians=camera.yawRadians;
  if(!dm1_modern_scene_render(&scene,&camera,&cpu)||
     !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 14;
  printf("orientation%d side%d center depth CPU%.3f GPU%.3f material CPU%u GPU%u\n",
         orientation,side,cpu.depth[center],gpu.depth[center],
         cpu.materialId[center],gpu.materialId[center]);
  if(side){
   if(cpu.depth[center]<5.0f||gpu.depth[center]<5.0f)return 15;
  }else if(cpu.depth[center]>3.0f||gpu.depth[center]>3.0f||
           cpu.materialId[center]!=2||gpu.materialId[center]!=2)return 16;
 }
 dm1_modern_gl_destroy(&gl);SDL_GL_DestroyContext(context);
 SDL_DestroyWindow(window);SDL_Quit();return 0;
}

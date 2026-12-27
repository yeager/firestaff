#include "dm1_modern_gl.h"
#include <SDL3/SDL.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { W=448, H=272, N=W*H };
static float hdr[2][3*N],depth[2][N],normal[2][3*N],velocity[2][2*N];
static uint16_t ids[2][N],highId[4*N];
static float highHdr[12*N],highDepth[4*N];
static uint8_t owner[N/4],ornament[N],mask[N],ldr[2][4*N];
static Dm1ModernScene scene;

static void compare_metadata(void){
 assert(!memcmp(ids[0],ids[1],sizeof(ids[0])));
 assert(!memcmp(depth[0],depth[1],sizeof(depth[0])));
 assert(!memcmp(normal[0],normal[1],sizeof(normal[0])));
 assert(!memcmp(velocity[0],velocity[1],sizeof(velocity[0])));
}

int main(void){
 SDL_Window *window;
 SDL_GLContext context;
 Dm1ModernGl gl={0},high={0};
 Dm1ModernCamera camera={0};
 Dm1ModernPrimitive creature={0};
 Dm1ModernFrame single={W,H,hdr[0],depth[0],normal[0],velocity[0],ids[0]};
 Dm1ModernFrame sampled={W,H,hdr[1],depth[1],normal[1],velocity[1],ids[1]};
 Dm1ModernFrame direct={W*2,H*2,highHdr,highDepth,NULL,NULL,highId};
 Dm1ModernFrame partial={W,H,NULL,NULL,NULL,NULL,ids[1]};
 int changed=0,edges=0,ornaments=0,body=0;
 if(!SDL_Init(SDL_INIT_VIDEO)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))return 77;
 window=SDL_CreateWindow("DM1 geometry supersampling",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
 if(!window||!(context=SDL_GL_CreateContext(window)))return 77;
 assert(dm1_modern_gl_create(&gl,W,H));
 assert(!dm1_modern_gl_set_supersampling(&gl,3));
 dm1_modern_scene_init(&scene);
 for(int i=3;i<9;i++)assert(dm1_modern_scene_set_cell(&scene,8,i,1,0));
 camera.x=camera.previousX=5.5f;
 camera.z=camera.previousZ=5.5f;
 camera.yawRadians=0.07f;
 camera.fieldOfViewRadians=1.1f;
 assert(dm1_modern_gl_render(&gl,&scene,&camera,&single));
 assert(dm1_modern_gl_set_supersampling(&gl,2));
 assert(dm1_modern_gl_render(&gl,&scene,&camera,&sampled));
 compare_metadata();
 /* Compare the resolve against an independent, full-resolution raster.
  * Mixing across a wall/floor edge must never change its owner. */
 assert(dm1_modern_gl_create(&high,2*W,2*H));
 assert(dm1_modern_gl_render(&high,&scene,&camera,&direct));
 for(int i=0;i<N;i++){
  int count=0;
  float sum[3]={0};
  if(depth[0][i]>63)continue;
  for(int j=0;j<4;j++){
   int tap=((i/W)*2+j/2)*2*W+2*(i%W)+j%2;
   if(highId[tap]!=ids[0][i]||highDepth[tap]>63)continue;
   for(int c=0;c<3;c++)sum[c]+=highHdr[3*tap+c];
   count++;
  }
  if(count>0&&count<4)edges++;
  for(int c=0;c<3;c++){
   float ref=count?sum[c]/count:hdr[0][3*i+c];
   float value=hdr[1][3*i+c];
   assert(fabsf(value-ref)<=0.001f*fmaxf(ref,0.001f));
   changed+=fabsf(value-hdr[0][3*i+c])>0.00001f;
  }
 }
 assert(changed>100&&edges>0);


 /* Per-source-pixel owners, ornaments and an asymmetric creature cutout
  * exercise the 224x136 mapping and top-left vs GL origin at both scales. */
 for(int i=0;i<N/4;i++){
  int x=i%224,y=i/224;
  owner[i]=y<35?3:y>104?2:1;
  ornament[4*i]=ornament[4*i+1]=255;
  ornament[4*i+3]=x<32&&y>35&&y<50?255:0;
  mask[4*i+3]=x>100?255:0;
 }
 scene.sourceSurfaceOwner=owner;scene.sourceSurfaceOwnerStride=224;
 scene.sourceWallOrnamentsRgba=ornament;
 creature.kind=DM1_MODERN_CREATURE;creature.materialId=6;
 creature.sourceCreatureType=10;creature.sourceCreatureMesh=1;
 creature.sourceCreatureFacing=3;creature.sourceMaskY=33;
 creature.sprite=(Dm1ModernTexture){mask,224,136,224*4};
 creature.sourceVisibility=(Dm1ModernTexture){mask,224,136,224*4};
 creature.x=creature.previousX=7.0f;
 creature.z=creature.previousZ=5.5f;
 creature.width=0.85f;creature.height=1.1f;
 assert(dm1_modern_scene_add_primitive(&scene,&creature));
 camera.jitterX=0.25f;camera.jitterY=-0.125f;
 assert(dm1_modern_gl_set_supersampling(&gl,1));
 assert(dm1_modern_gl_render(&gl,&scene,&camera,&single));
 assert(dm1_modern_gl_set_supersampling(&gl,2));
 assert(dm1_modern_gl_render(&gl,&scene,&camera,&sampled));
 compare_metadata();
 for(int i=0;i<N;i++){
  if(ids[1][i]==12){assert(ornament[((i/W)/2*224+(i%W)/2)*4+3]);ornaments++;}
  if(ids[1][i]==6){assert((i%W)/2>100);body++;}
 }
 assert(ornaments>0&&body>0);
 assert(dm1_modern_gl_present_rgba8(&gl,ldr[0],W*4,1,0,1));
 assert(dm1_modern_gl_render(&gl,&scene,&camera,&partial));
 assert(dm1_modern_gl_present_rgba8(&gl,ldr[1],W*4,1,0,1));
 assert(!memcmp(ids[0],ids[1],sizeof(ids[0])));
 assert(!memcmp(ldr[0],ldr[1],sizeof(ldr[0])));
 /* A native 896x544 consumer can retain the complete HD image, including
  * temporal history and presentation, with the same source assets. */
 camera.jitterX*=2.0f;camera.jitterY*=2.0f;
 assert(dm1_modern_gl_upload_materials(&high,&scene));
 assert(dm1_modern_gl_render(&high,&scene,&camera,&direct));
 int highBody=0,highOrnaments=0;
 for(int i=0;i<4*N;i++){
  int x=i%(W*2)/4,y=i/(W*2)/4;
  if(highId[i]==12){assert(ornament[(y*224+x)*4+3]);highOrnaments++;}
  if(highId[i]==6){assert(x>100);highBody++;}
 }
 assert(highOrnaments==4*ornaments&&highBody>body*3&&highBody<body*5);
 assert(dm1_modern_gl_temporal_resolve(&high,0.8f,1));
 assert(dm1_modern_gl_render(&high,&scene,&camera,&direct));
 assert(dm1_modern_gl_temporal_resolve(&high,0.8f,0));
 static uint8_t highLdr[16*N];
 assert(dm1_modern_gl_present_rgba8(&high,highLdr,W*8,1,0,1));
 for(int i=0;i<4*N;i++)assert(highLdr[i*4+3]==255);
 dm1_modern_gl_destroy(&high);
 printf("896x544 resolve: %d changed channels, %d mixed edges, %d ornament and %d creature pixels\n",
        changed,edges,ornaments,body);
 dm1_modern_gl_destroy(&gl);
 /* At 6x verify the fixed source pages using only the material readback. */
 {
  enum { SCALE=6, WIDTH=224*SCALE, HEIGHT=136*SCALE };
  static uint16_t nativeId[WIDTH*HEIGHT];
  Dm1ModernFrame native={WIDTH,HEIGHT,NULL,NULL,NULL,NULL,nativeId};
  int nativeBody=0,nativeOrnaments=0;
  camera.jitterX*=1.5f;camera.jitterY*=1.5f;
  assert(dm1_modern_gl_create(&high,WIDTH,HEIGHT));
  assert(dm1_modern_gl_upload_materials(&high,&scene));
  assert(dm1_modern_gl_render(&high,&scene,&camera,&native));
  for(int i=0;i<WIDTH*HEIGHT;i++){
   int x=i%WIDTH/SCALE,y=i/WIDTH/SCALE;
   if(nativeId[i]==12){assert(ornament[(y*224+x)*4+3]);nativeOrnaments++;}
   if(nativeId[i]==6){assert(x>100);nativeBody++;}
  }
  assert(nativeOrnaments==9*ornaments&&nativeBody>8*body&&nativeBody<10*body);
  dm1_modern_gl_destroy(&high);
 }
 SDL_GL_DestroyContext(context);SDL_DestroyWindow(window);SDL_Quit();
 return 0;
}

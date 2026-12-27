#include "dm1_modern_contact_footprint.h"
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
static int check_projected_contact_bounds(void){
 enum { W=96,H=64,N=W*H };
 Dm1ModernScene scene;Dm1ModernCamera camera={0};Dm1ModernFrame frame={0};
 if(!frame_alloc(&frame,W,H))return 0;
 dm1_modern_scene_init(&scene);
 scene.lightDirection[1]=0.0f;
 scene.primitiveContactShadowStrength=0.6f;
 scene.primitiveCount=5;
 camera.x=camera.z=8.5f;camera.fieldOfViewRadians=1.1f;
 for(int pose=0;pose<4;pose++){
  float fx,fz,focal,plane;
  camera.yawRadians=pose*1.570796327f;
  camera.jitterX=(pose-1.5f)*0.25f;camera.jitterY=0.2f;
  fx=cosf(camera.yawRadians);fz=sinf(camera.yawRadians);
  plane=tanf(camera.fieldOfViewRadians*0.5f);focal=W/(2.0f*plane);
  for(int p=0;p<scene.primitiveCount;p++){
   float forward=(float[]){0.08f,0.6f,1.5f,3.0f,5.0f}[p];
   float side=(float[]){0.05f,-0.5f,1.3f,-1.0f,4.0f}[p];
   scene.primitives[p].x=camera.x+forward*fx-side*fz;
   scene.primitives[p].z=camera.z+forward*fz+side*fx;
   scene.primitives[p].width=0.2f+0.12f*p;
  }
  for(int i=0;i<N;i++){
   frame.depth[i]=0.2f+(float)((i*17)%121)*0.05f;
   frame.normalXyz[i*3+1]=1.0f;frame.materialId[i]=scene.floorMaterialId;
   frame.hdrRgb[i*3]=frame.hdrRgb[i*3+1]=frame.hdrRgb[i*3+2]=1.0f;
  }
  if(!dm1_modern_contact_shadows(&scene,&camera,&frame)){frame_free(&frame);return 0;}
  for(int y=H/2;y<H;y++)for(int x=0;x<W;x++){
   size_t i=(size_t)y*W+x;
   float sx=(2.0f*(x+0.5f-camera.jitterX)/W-1.0f)*plane;
   float wx=camera.x+(fx-fz*sx)*frame.depth[i];
   float wz=camera.z+(fz+fx*sx)*frame.depth[i];
   float expected=1.0f;
   if((H*0.5f-(y+0.5f-camera.jitterY))/focal>=0.0f)continue;
   for(int p=0;p<scene.primitiveCount;p++){
    float radius=fmaxf(0.10f,fminf(0.75f,scene.primitives[p].width*0.65f));
    float dx=wx-scene.primitives[p].x,dz=wz-scene.primitives[p].z;
    float dist2=(dx*dx+dz*dz)/(radius*radius);
    if(dist2<1.0f)expected*=1.0f-0.6f*0.38f*(1.0f-dist2)*(1.0f-dist2);
   }
   if(fabsf(frame.hdrRgb[i*3]-expected)>0.000001f){frame_free(&frame);return 0;}
  }
 }
 frame_free(&frame);return 1;
}
int main(void){
 enum {W=448,H=272,N=W*H};
 SDL_Window *window;SDL_GLContext context;Dm1ModernGl gl={0};
 Dm1ModernScene scene;Dm1ModernCamera camera={0};Dm1ModernPrimitive object={0};
 Dm1ModernFrame cpu={0},gpu={0};float *cpuBase,*gpuBase;
 int i,cpuHits=0,gpuHits=0,overlap=0;uint64_t start,cpuNs=0,gpuNs=0,cpuBaseNs=0,gpuBaseNs=0;
 if(!check_projected_contact_bounds())return 43;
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
 {
  uint8_t *cpuLdr=malloc((size_t)N*4),*gpuLdr=malloc((size_t)N*4);
  uint8_t *cpuPlain=malloc((size_t)N*4),*gpuPlain=malloc((size_t)N*4);
  double error=0;int pixel,cpuChanged=0,gpuChanged=0,both=0;
  if(!cpuLdr||!gpuLdr||!cpuPlain||!gpuPlain)return 17;
  scene.primitiveContactShadowStrength=0.0f;
  if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu)||
     !dm1_modern_tonemap_rgba8(&gpu,cpuPlain,W*4,1.0f)||
     !dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,gpuPlain,W*4,1.0f,0.0f))return 18;
  scene.primitiveContactShadowStrength=1.0f;
  if(!dm1_modern_contact_shadows(&scene,&camera,&gpu)||
     !dm1_modern_tonemap_rgba8(&gpu,cpuLdr,W*4,1.0f)||
     !dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,gpuLdr,W*4,1.0f,0.0f))return 19;
  for(pixel=0;pixel<N;pixel++){
   int channel,a=0,b=0;
   for(channel=0;channel<3;channel++){
    error+=abs((int)cpuLdr[pixel*4+channel]-(int)gpuLdr[pixel*4+channel]);
    a|=cpuLdr[pixel*4+channel]!=cpuPlain[pixel*4+channel];
    b|=gpuLdr[pixel*4+channel]!=gpuPlain[pixel*4+channel];
   }
   if(b&&(gpu.materialId[pixel]!=scene.floorMaterialId||
          gpu.normalXyz[pixel*3+1]<0.9f))return 21;
   cpuChanged+=a;gpuChanged+=b;both+=a&&b;
  }
  printf("GPU native primitive contacts LDR MAE %.3f/255; mask CPU=%d GPU=%d overlap=%d\n",
   error/(N*3),cpuChanged,gpuChanged,both);
  if(error/(N*3)>2.0||cpuChanged<10||gpuChanged<10||both<cpuChanged*9/10)return 20;
  {
   uint64_t plainNs=0,contactNs=0;int run,kind;
   for(run=0;run<30;run++){
    scene.primitiveContactShadowStrength=0.0f;
    start=SDL_GetTicksNS();
    if(!dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,gpuPlain,W*4,1.0f,0.0f))return 22;
    plainNs+=SDL_GetTicksNS()-start;
    scene.primitiveContactShadowStrength=1.0f;
    start=SDL_GetTicksNS();
    if(!dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,gpuLdr,W*4,1.0f,0.0f))return 23;
    contactNs+=SDL_GetTicksNS()-start;
   }
   printf("GPU native contact present+readback %.3f->%.3f ms\n",
       plainNs/30000000.0,contactNs/30000000.0);
   for(kind=DM1_MODERN_CREATURE;kind<=DM1_MODERN_PROJECTILE;kind++){
    int changed=0;
    scene.primitives[0].kind=(Dm1ModernPrimitiveKind)kind;
    scene.primitiveContactShadowStrength=0.0f;
    if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu)||
       !dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,gpuPlain,W*4,1.0f,0.0f))return 24;
    scene.primitiveContactShadowStrength=1.0f;
    if(!dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,gpuLdr,W*4,1.0f,0.0f))return 25;
    for(pixel=0;pixel<N;pixel++)changed+=gpuPlain[pixel*4]!=gpuLdr[pixel*4];
    if(changed<10)return 26;
   }
   scene.primitives[0].x=9.0f;scene.primitives[0].previousX=9.0f;
   dm1_modern_scene_set_cell(&scene,8,5,1,0);
   scene.primitiveContactShadowStrength=0.0f;
   if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu)||
      !dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,gpuPlain,W*4,1.0f,0.0f))return 27;
   scene.primitiveContactShadowStrength=1.0f;
   if(!dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,gpuLdr,W*4,1.0f,0.0f))return 28;
   if(memcmp(gpuPlain,gpuLdr,(size_t)N*4))return 29;
   scene.primitives[0].x=7.0f;scene.primitives[0].previousX=7.0f;
   if(!dm1_modern_scene_set_cell(&scene,7,5,1,0))return 35;
   scene.primitiveContactShadowStrength=0.0f;
   if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu)||
      !dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,gpuPlain,W*4,1.0f,0.0f))return 36;
   scene.primitiveContactShadowStrength=1.0f;
   if(!dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,gpuLdr,W*4,1.0f,0.0f))return 37;
   if(memcmp(gpuPlain,gpuLdr,(size_t)N*4))return 38;
   if(!dm1_modern_scene_render(&scene,&camera,&cpu))return 39;
   memcpy(cpuBase,cpu.hdrRgb,N*3*sizeof(float));
   if(!dm1_modern_contact_shadows(&scene,&camera,&cpu))return 40;
   if(memcmp(cpuBase,cpu.hdrRgb,N*3*sizeof(float)))return 41;
   if(!dm1_modern_scene_set_cell(&scene,7,5,0,0))return 42;
   scene.primitives[0].x=9.0f;scene.primitives[0].previousX=9.0f;
   if(!dm1_modern_gl_temporal_resolve(&gl,0.8f,1)||
      dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,gpuLdr,W*4,1.0f,0.0f))return 30;
   dm1_modern_gl_temporal_reset(&gl);
   scene.primitiveContactShadowStrength=1.0f;
   scene.primitiveCount=DM1_MODERN_PRIMITIVE_CAPACITY;
   for(run=0;run<scene.primitiveCount;run++){
    scene.primitives[run]=scene.primitives[0];
    scene.primitives[run].x=7.0f;
    scene.primitives[run].previousX=7.0f;
   }
   if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 31;
   start=SDL_GetTicksNS();
   if(!dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,gpuLdr,W*4,1.0f,0.0f))return 32;
   printf("GPU 128 primitive contacts present+readback %.3f ms\n",
      (SDL_GetTicksNS()-start)/1000000.0);
  }
  free(cpuLdr);free(gpuLdr);free(cpuPlain);free(gpuPlain);
 }
 /* A grounded imported creature uses its posed sole bounds. A lifted
  * creature must retain only the existing broad cast approximation. */
 {
  static const uint8_t sprite[4]={255,255,255,255};
  Dm1ModernPrimitive *p=&scene.primitives[0];
  const DM1ModernCreatureMesh *mesh=dm1_creature_cached_mesh(10,0.0f,0.0f);
  float g[4],rotated[4],minY=1.0e30f;
  if(!mesh)return 44;
  for(unsigned k=0;k<mesh->vertexCount;k++)minY=fminf(minY,mesh->vertices[k].y);
  dm1_modern_scene_set_cell(&scene,7,5,0,0);
  dm1_modern_scene_set_cell(&scene,8,5,0,0);
  memset(p,0,sizeof(*p));scene.primitiveCount=1;
  p->kind=DM1_MODERN_CREATURE;p->x=7.0f;p->z=5.5f;
  p->width=0.65f;p->height=0.9f;
  p->y=-0.5f+(0.5f-minY/1.8f)*p->height;
  p->previousX=p->x;p->previousY=p->y;p->previousZ=p->z;
  p->sourceCreatureMesh=1;p->sourceCreatureType=10;
  p->sprite.rgba8=sprite;p->sprite.width=1;p->sprite.height=1;
  p->sprite.strideBytes=4;p->sourceMaskY=33;
  if(!dm1_contact_ground_footprint(p,&camera,g) || g[2]<=0 || g[3]<=0)return 45;
  p->sourceCreatureFacing=1;
  if(!dm1_contact_ground_footprint(p,&camera,rotated) ||
     fabsf(g[2]-rotated[3])>0.0001f || fabsf(g[3]-rotated[2])>0.0001f)return 46;
  p->y+=0.4f;
  if(dm1_contact_ground_footprint(p,&camera,rotated))return 47;
  p->y-=0.4f;
  /* Source-fitted rectangles commonly place the sole above the floor.
   * Projection preserves the sole's camera ray when grounding it. */
  if(!dm1_contact_ground_footprint(p,&camera,g))return 62;
  p->y+=0.10f;
  if(!dm1_contact_ground_footprint(p,&camera,rotated) ||
     fabsf((rotated[0]-camera.x)/(g[0]-camera.x) - 1.25f)>0.01f ||
     fabsf(rotated[1]-(camera.z+1.25f*(g[1]-camera.z)))>0.01f)return 58;
  {
   Dm1ModernPrimitive item=*p;
   const DM1ModernItemImport *asset=dm1_modern_item_import_checked(THING_TYPE_POTION,0);
   if(!asset)return 59;
   float lowest=1.0e30f;
   for(unsigned k=0;k<asset->rest->vertexCount;k++)
    lowest=fminf(lowest,asset->rest->vertices[k].y);
   item.kind=DM1_MODERN_ITEM;item.sourceCreatureMesh=0;item.sourceItemMesh=1;
   item.sourceItemType=THING_TYPE_POTION;item.sourceItemSubtype=0;
   item.sourceItemFacing=0;
   item.y=-0.5f+(0.5f-lowest/1.8f)*item.height;
   if(!dm1_contact_ground_footprint(&item,&camera,rotated))return 60;
   /* The source mirror also reflects the footprint's lateral center. */
   item.sourceItemType=THING_TYPE_ARMOUR;item.sourceItemSubtype=4;
   asset=dm1_modern_item_import_checked(THING_TYPE_ARMOUR,4);
   if(!asset)return 63;
   item.y=-0.5f+0.5f*item.height;
   if(!dm1_contact_ground_footprint(&item,&camera,g))return 64;
   item.sourceItemMirror=1;
   if(!dm1_contact_ground_footprint(&item,&camera,rotated))return 65;
   float projection=-0.5f/(item.y-0.5f*item.height);
   float center=camera.x+(item.x-camera.x)*projection;
   if(fabsf(g[0]+rotated[0]-2.0f*center)>0.0001f ||
      fabsf(g[1]-rotated[1])>0.0001f)return 66;
   item.sourceItemSubtype=255;
   if(dm1_contact_ground_footprint(&item,&camera,rotated))return 61;
  }
  scene.primitiveContactShadowStrength=0.0f;
  if(!dm1_modern_scene_render(&scene,&camera,&cpu) ||
     !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 48;
  uint8_t *full=malloc((size_t)N*4),*broad=malloc((size_t)N*4);
  if(!full||!broad)return 49;
  scene.primitiveContactShadowStrength=1.0f;
  if(!dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,full,W*4,1.0f,0.0f))return 50;
  memcpy(cpuBase,cpu.hdrRgb,N*3*sizeof(float));
  /* The same floor material on a lower pit floor cannot receive this
   * source-grounded contact. */
  for(int pixel=0;pixel<N;pixel++)
   if(cpu.materialId[pixel]==scene.floorMaterialId)cpu.depth[pixel]*=2.5f;
  if(!dm1_modern_contact_shadows(&scene,&camera,&cpu) ||
     memcmp(cpuBase,cpu.hdrRgb,N*3*sizeof(float)))return 63;
  for(int pixel=0;pixel<N;pixel++)
   if(cpu.materialId[pixel]==scene.floorMaterialId)cpu.depth[pixel]/=2.5f;
  if(!dm1_modern_contact_shadows(&scene,&camera,&cpu))return 51;
  memcpy(gpuBase,cpu.hdrRgb,N*3*sizeof(float));
  p->sourceCreatureMesh=0;
  memcpy(cpu.hdrRgb,cpuBase,N*3*sizeof(float));
  if(!dm1_modern_contact_shadows(&scene,&camera,&cpu))return 55;
  int cpuExtra=0;
  for(int pixel=0;pixel<N;pixel++){
   if(gpuBase[pixel*3]+0.0001f<cpu.hdrRgb[pixel*3]){
    if(cpu.materialId[pixel]!=scene.floorMaterialId||cpu.normalXyz[pixel*3+1]<0.9f)
     return 56;
    cpuExtra++;
   }
  }
  if(cpuExtra<10)return 57;
  if(!dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,broad,W*4,1.0f,0.0f))return 52;
  int extra=0;
  for(int pixel=0;pixel<N;pixel++){
   if(full[pixel*4]<broad[pixel*4])extra++;
   if(full[pixel*4]<broad[pixel*4] &&
      (gpu.materialId[pixel]!=scene.floorMaterialId||gpu.normalXyz[pixel*3+1]<0.9f))return 53;
  }
  printf("Grounded Mummy extra floor pixels CPU=%d GL=%d\n",cpuExtra,extra);
  if(extra<10)return 54;
  free(full);free(broad);
 }
 free(cpuBase);free(gpuBase);frame_free(&cpu);frame_free(&gpu);
 dm1_modern_gl_destroy(&gl);SDL_GL_DestroyContext(context);
 SDL_DestroyWindow(window);SDL_Quit();return 0;
}

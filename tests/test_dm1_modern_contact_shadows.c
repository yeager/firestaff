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
/* Recover each sole center independently from the renderer's posed
 * vertices. Rotating the creature must rotate both contacts as well. */
static int check_biped_contacts(void){
 const int types[]={10,12,16,22};
 Dm1ModernCamera camera={0};
 Dm1ModernPrimitive p={0};
 p.kind=DM1_MODERN_CREATURE;p.sourceCreatureMesh=1;
 p.x=p.z=5.5f;p.width=0.75f;p.height=1.0f;
 for(int t=0;t<4;t++)for(int attack=0;attack<2;attack++)for(int phase=0;phase<16;phase++){
  p.sourceCreatureType=types[t];p.creatureAttack=(float)attack;
  p.creaturePhase=(phase+0.5f)*(6.28318530718f/16.0f);
  const DM1ModernCreatureMesh *m=dm1_creature_cached_mesh(types[t],p.creaturePhase,p.creatureAttack);
  if(!m)return 0;
  float minY=1.0e30f;
  for(unsigned i=0;i<m->vertexCount;i++)minY=fminf(minY,m->vertices[i].y);
  p.y=-0.5f+(0.5f-minY/1.8f)*p.height;
  float scale=dm1_creature_pose_horizontal_scale(m,p.width,p.height,types[t]);
  for(int facing=0;facing<4;facing++){
   float ground[4],feet[8],lo[4]={100,100,100,100},hi[4]={0};
   p.sourceCreatureFacing=facing;
   if(!dm1_contact_ground_footprints(&p,&camera,ground,feet))return 0;
   for(unsigned i=0;i<m->vertexCount;i++){
    const DM1ModernCreatureVertex *v=m->vertices+i;
    if(v->y>minY+0.18f)continue;
    int side=v->x>=0.0f;
    float xyz[3],normal[3];
    dm1_creature_transform(&p,v,scale,xyz,normal);
    for(int axis=0;axis<2;axis++){
     int k=2*side+axis;
     lo[k]=fminf(lo[k],xyz[2*axis]);hi[k]=fmaxf(hi[k],xyz[2*axis]);
    }
   }
   for(int k=0;k<4;k++){
    int j=4*(k/2)+k%2;
    if(lo[k]>=hi[k] || feet[j+2]<=0.0f ||
       fabsf(feet[j]-0.5f*(lo[k]+hi[k]))>0.0001f)return 0;
   }
  }
 }
 return 1;
}
/* Synthetic G78 underlay with the G819, G822 and G823 source rectangles.
 * Lose the entire contact pair on any unverified receiver texel. */
static int check_mummy_floor(void){
 static uint8_t owner[224*136],visible[224*136*4],slopes[224*136*4];
 Dm1ModernScene scene;Dm1ModernCamera camera={0};float feet[8];
 dm1_modern_scene_init(&scene);
 camera.x=6.5f;camera.z=0.5f;camera.yawRadians=1.570796327f;
 camera.fieldOfViewRadians=1.1f;
 memset(owner,2,sizeof(owner));memset(visible,255,sizeof(visible));
 scene.sourceSurfaceOwner=owner;scene.sourceSurfaceOwnerStride=224;
 scene.sourceSurfaceLuminance=owner;scene.sourceFloorRelief=slopes;
 scene.sourceSmoothSurfaces=1;
 scene.primitiveCount=1;
 for(int pose=0;pose<3;pose++){
  int far=pose==1,threshold=pose==2;
  int w=far?28:42,h=far?36:54;
  camera.z=threshold?1.5f:0.5f;
  Dm1ModernTexture sprite={visible,w,h,w*4};
  Dm1ModernPrimitive *p=scene.primitives;
  if(!dm1_modern_source_creature_from_pc34_rect(&camera,far?3:2,far?98:91,
       far?69:64,w,h,10,&sprite,p))return 0;
  p->sourceCreatureMesh=1;p->sourceCreatureFacing=pose?2:0;
  p->sourceVisibility=(Dm1ModernTexture){visible,224,136,224*4};
  for(int scale=2;scale<=12;scale+=2){
   int width=224*scale,height=136*scale;
   camera.jitterX=0.375f;camera.jitterY=-0.25f;
   scene.sourceMummyFloor=threshold?DM1_MUMMY_BEYOND_THRESHOLD:DM1_MUMMY_BEHIND_GRATE;
   scene.sourceFramePaint=!threshold;
   if(!dm1_contact_mummy_floor(&scene,&camera,width,height,feet))return 0;
   for(int f=0;f<8;f+=4){
    if(fabsf((feet[f+1]-camera.jitterY)/scale-(far?72.0f:85.0f))>1.0f)return 0;
    int k=(int)(feet[f+1]/scale)*224+(int)(feet[f]/scale);
    owner[k]=1;
    if(dm1_contact_mummy_floor(&scene,&camera,width,height,feet))return 0;
    owner[k]=2;visible[k*4+3]=0;
    if(dm1_contact_mummy_floor(&scene,&camera,width,height,feet))return 0;
    visible[k*4+3]=255;
    if(!dm1_contact_mummy_floor(&scene,&camera,width,height,feet))return 0;
   }
   scene.sourceMummyFloor=0;
   if(dm1_contact_mummy_floor(&scene,&camera,width,height,feet))return 0;
   scene.sourceMummyFloor=DM1_MUMMY_BEHIND_GRATE;scene.sourceFramePaint=0;
   if(dm1_contact_mummy_floor(&scene,&camera,width,height,feet))return 0;
  }
 }
 return 1;
}

int main(void){
 enum {W=448,H=272,N=W*H};
 SDL_Window *window;SDL_GLContext context;Dm1ModernGl gl={0};
 Dm1ModernScene scene;Dm1ModernCamera camera={0};Dm1ModernPrimitive object={0};
 Dm1ModernFrame cpu={0},gpu={0};float *cpuBase,*gpuBase;
 int i,cpuHits=0,gpuHits=0,overlap=0;uint64_t start,cpuNs=0,gpuNs=0,cpuBaseNs=0,gpuBaseNs=0;
 if(!check_projected_contact_bounds())return 43;
 if(!check_biped_contacts())return 67;
 if(!check_mummy_floor())return 91;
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
 /* Only grounded creatures can cast a contact on the floor plane. */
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
   /* Reusing a two-foot slot for an item must clear the second ellipse. */
   float contacts[8];
   if(!dm1_contact_ground_footprints(p,&camera,rotated,contacts) || contacts[6]<=0.0f ||
      !dm1_contact_ground_footprints(&item,&camera,rotated,contacts) ||
      memcmp(contacts,rotated,sizeof(rotated)) || contacts[6]!=0.0f)return 60;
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
  /* Isolate the floor by adding the caster after rasterization. Compare
   * the native shader with CPU shading of the exact same GL attachments.
   * Each foot should cast a deeper contact than the center of the stance. */
  {
   float stance[4],feet[8];
   if(!dm1_contact_ground_footprints(p,&camera,stance,feet))return 68;
   scene.primitiveCount=0;
   if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 69;
   scene.primitiveCount=1;
   memcpy(gpuBase,gpu.hdrRgb,N*3*sizeof(float));
   uint8_t *actual=malloc(N*4u),*expected=malloc(N*4u);
   if(!actual || !expected || !dm1_modern_contact_shadows(&scene,&camera,&gpu) ||
      !dm1_modern_tonemap_rgba8(&gpu,expected,W*4,1.0f) ||
      !dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,actual,W*4,1.0f,0.0f))return 70;
   for(int i=0;i<3;i++){
    const float *center=i==2?stance:feet+i*4;
    float focal=W/(2.0f*tanf(camera.fieldOfViewRadians*0.5f));
    float size=focal/(center[0]-camera.x);
    int x=(int)(W*0.5f+(center[1]-camera.z)*size),y=(int)(H*0.5f+0.5f*size);
    /* Select the nearest eligible floor receiver. A groove in the
     * procedural stone can fail the normal guard at the exact center. */
    if(x<2 || x>=W-2 || y<2 || y>=H-2)return 71;
    int at=-1,best=9;
    for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){
     int q=(y+dy)*W+x+dx,d2=dx*dx+dy*dy;
     if(d2<best && gpu.materialId[q]==scene.floorMaterialId && gpu.normalXyz[q*3+1]>=0.92f){
      at=q;best=d2;
     }
    }
    if(at<0)return 71;
    float ratio=gpu.hdrRgb[at*3]/gpuBase[at*3];
    printf("Mummy floor sample %d attenuation %.3f CPU=%u GL=%u\n",
           i,ratio,expected[at*4],actual[at*4]);
    if(gpu.materialId[at]!=scene.floorMaterialId || !isfinite(ratio) ||
       (i==2 ? ratio<0.60f || ratio>0.65f : ratio>0.35f))return 72;
    for(int c=0;c<3;c++)
     if(abs((int)expected[at*4+c]-actual[at*4+c])>2)return 73;
   }
   /* G654 reverses the lateral center of the asymmetric low vertices.
    * On this empty receiver a mirrored south-facing pose must cast the
    * same shadow as translating the plain pose by twice that offset. */
   Dm1ModernPrimitive saved=*p;
   p->sourceCreatureType=21;p->sourceCreatureFacing=2;
   const DM1ModernCreatureMesh *oitu=dm1_creature_cached_mesh(21,0.0f,0.0f);
   if(!oitu)return 74;
   float lo=1e6f,hi=-1e6f,bottom=1e6f;
   for(unsigned k=0;k<oitu->vertexCount;k++)bottom=fminf(bottom,oitu->vertices[k].y);
   for(unsigned k=0;k<oitu->vertexCount;k++){
    const DM1ModernCreatureVertex *v=oitu->vertices+k;
    if(v->y>bottom+0.18f)continue;
    lo=fminf(lo,v->x);hi=fmaxf(hi,v->x);
   }
   float shift=-(lo+hi)*dm1_creature_pose_horizontal_scale(oitu,p->width,p->height,21);
   if(fabsf(shift)<0.001f)return 75;
   const float rightX[4]={-1,0,1,0},rightZ[4]={0,-1,0,1};
   float projection=-0.5f/(p->y+(bottom/1.8f-0.5f)*p->height);
   for(int f=0;f<4;f++){
    float a[4],b[4];
    p->sourceCreatureFacing=f;p->sourceOituProfileMirror=0;
    if(!dm1_contact_ground_footprint(p,&camera,a))return 82;
    p->sourceOituProfileMirror=1;
    if(!dm1_contact_ground_footprint(p,&camera,b) ||
       fabsf(b[0]-a[0]-rightX[f]*shift*projection)>0.0001f ||
       fabsf(b[1]-a[1]-rightZ[f]*shift*projection)>0.0001f ||
       a[2]!=b[2] || a[3]!=b[3])return 83;
   }
   p->sourceCreatureFacing=2;p->sourceOituProfileMirror=0;
   uint8_t *plain=malloc(N*4u);
   if(!plain || !dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,plain,W*4,1.0f,0.0f))return 76;
   p->sourceOituProfileMirror=1;
   memcpy(gpu.hdrRgb,gpuBase,N*3*sizeof(float));
   if(!dm1_modern_contact_shadows(&scene,&camera,&gpu) ||
      !dm1_modern_tonemap_rgba8(&gpu,expected,W*4,1.0f) ||
      !dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,actual,W*4,1.0f,0.0f))return 77;
   int changed=0;
   double error=0;
   for(int at=0;at<N;at++){
    if(!memcmp(actual+at*4,plain+at*4,3))continue;
    if(gpu.materialId[at]!=scene.floorMaterialId || gpu.normalXyz[at*3+1]<0.9f)return 78;
    for(int c=0;c<3;c++)error+=abs((int)expected[at*4+c]-actual[at*4+c]);
    changed++;
   }
   if(changed<100 || error>changed*3.0)return 79;
   printf("G654 mirrored contact pixels=%d CPU/GL MAE=%.3f\n",changed,error/(3*changed));
   p->sourceOituProfileMirror=0;p->x+=shift;
   if(!dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,plain,W*4,1.0f,0.0f))return 80;
   for(int i=0;i<N*4;i++)if(abs((int)plain[i]-actual[i])>1)return 81;
   /* The same G654 stance over a procedural mortar joint. Compare
    * CPU contact shading against both GL paths using the same depth
    * and normals. Unsupported normal maps keep the 0.9 guard. */
   p->sourceOituProfileMirror=1;p->x=saved.x;
   scene.sourceSmoothSurfaces=1;
   Dm1ModernTexture normal=scene.materials[1].normal;
   scene.materials[1].normal=(Dm1ModernTexture){0};
   if(!dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,plain,W*4,1.0f,0.0f) ||
      memcmp(plain,actual,N*4u))return 84;
   scene.materials[1].normal=normal;
   memcpy(gpu.hdrRgb,gpuBase,N*3*sizeof(float));
   if(!dm1_modern_contact_shadows(&scene,&camera,&gpu) ||
      !dm1_modern_tonemap_rgba8(&gpu,expected,W*4,1.0f) ||
      !dm1_modern_gl_present_scene_rgba8(&gl,&scene,&camera,actual,W*4,1.0f,0.0f))return 85;
   int joint=-1,filled=0;
   for(int at=0;at<N;at++){
    if(plain[at*4]<=actual[at*4]+2)continue;
    if(gpu.materialId[at]!=1 || gpu.normalXyz[at*3+1]>=0.9f ||
       gpu.normalXyz[at*3+1]<=0.0f)return 86;
    for(int c=0;c<3;c++)
     if(abs((int)expected[at*4+c]-actual[at*4+c])>2)return 87;
    joint=at;filled++;
   }
   printf("G654 procedural joint receivers=%d\n",filled);
   if(filled<5 || !dm1_modern_gl_apply_contacts_hdr(&gl,&scene,&camera) ||
      !dm1_modern_gl_present_rgba8(&gl,plain,W*4,1.0f,0.0f,1.0f))return 88;
   for(int i=0;i<N*4;i++)if(abs((int)plain[i]-actual[i])>1)return 89;
   /* The joint still cannot receive through a wall, above the floor,
    * or on a downward-facing surface. */
   float depth=gpu.depth[joint],ny=gpu.normalXyz[3*joint+1];
   for(int reject=0;reject<5;reject++){
    gpu.depth[joint]=reject==0?0.7f*depth:depth;
    gpu.materialId[joint]=reject==1?0:1;
    gpu.normalXyz[3*joint+1]=reject==2?-ny:ny;
    scene.materials[1].normal=reject==3?(Dm1ModernTexture){0}:normal;
    if(reject==4)p->sourceCreatureMesh=0;
    gpu.hdrRgb[3*joint]=1.0f;
    if(!dm1_modern_contact_shadows(&scene,&camera,&gpu) ||
       gpu.hdrRgb[3*joint]!=1.0f)return 90;
   }
   scene.materials[1].normal=normal;scene.sourceSmoothSurfaces=0;
   *p=saved;
   free(plain);
   free(actual);free(expected);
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

/* Source ownership stays exact while Modern reconstructs surface pigment. */
#include "dm1_modern_scene.h"
#include "dm1_modern_source_edges.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#ifdef DM1_SMOOTH_SURFACES_GL
#include "dm1_modern_gl.h"
#include <SDL3/SDL.h>
static Dm1ModernGl gl;
static float gpuHdr[448*272*3],gpuDepth[448*272],gpuNormal[448*272*3];
static float gpuBaseline[448*272*3],gpuVelocity[448*272*2];
static uint16_t gpuMaterial[448*272];
#endif
enum { W=448,H=272,N=W*H };
static Dm1ModernScene scene;
static uint8_t owner[224*136],detail[224*136],ornament[224*136*4],luminance[224*136];
static float hdr[N*3],depth[N],normal[N*3],velocity[N*2],baseline[N*3];
static uint16_t material[N],baselineMaterial[N];
/* Compare the variation of the vertical normal in both directions
 * at normal incidence. The untextured control varies mostly at beds. */
static int stone_grain_visible(const float *n){
 float dx=0.0f,dy=0.0f;
 for(int y=1;y<H;y++)for(int x=1;x<W;x++){
  int k=3*(y*W+x)+1;
  dx+=fabsf(n[k]-n[k-3]);dy+=fabsf(n[k]-n[k-3*W]);
 }
 return dx>0.015f*N&&dy>0.015f*N&&dx<1.5f*dy&&dy<1.5f*dx;
}

/* Exercise both native sides and both buffer layouts. A nearer
 * material at either end of a color tap must stop coverage. */
static int wall_edge_check(void){
 enum { width=4*224,height=4*136,pixels=width*height };
 static uint8_t packed[224*136*4],rgba[pixels*4],tags[pixels*4];
 static uint16_t ids[pixels];
 for(int y=0;y<136;y++)for(int x=0;x<224;x++){
  int k=x<112?x:223-x;
  unsigned id=0;
  if(k>=20&&k<=26)id=y<15+k-20?3:y>=110-(k-20)?2:1;
  if(k>=80&&k<90)id=y<80?1:2;
  owner[y*224+x]=(uint8_t)id;
  packed[(y*224+x)*4]=(uint8_t)(id==2?0xfe:id);
 }
 int src=(108*4-1)*width+22*4,dst=106*4*width+24*4;
 for(int y=0;y<height;y++)for(int x=0;x<width;x++){
  int i=y*width+x,j=(height-1-y)*width+x;
  unsigned id=owner[(y/4)*224+x/4];
  ids[i]=i==src?13:i==dst?12:id==3?7:id==2?1:0;
  memset(rgba+4*i,id==3?120:id==2?200:40,3);
  rgba[4*i+3]=255;
  memcpy(tags+4*j,rgba+4*i,3);
  tags[4*j+3]=(uint8_t)ids[i];
 }
 dm1_modern_resolve_source_edges(owner,ids,rgba,width,height);
 dm1_modern_resolve_source_edges(packed,NULL,tags,width,height);
 for(int y=0;y<height;y++)for(int x=0;x<width;x++){
  int i=y*width+x,j=(height-1-y)*width+x;
  if(memcmp(rgba+4*i,tags+4*j,3)||rgba[4*i+3]!=255||tags[4*j+3]!=ids[i])return 0;
  if(!owner[(y/4)*224+x/4]&&rgba[4*i]!=40)return 0;
 }
 for(int side=0;side<2;side++){
  int x=side?width-1-23*4:23*4;
  int floor=107*4*width+x,ceiling=(18*4-1)*width+x;
  if(rgba[4*floor]!=60||rgba[4*(floor+width)]!=120||
     rgba[4*(floor+2*width)]!=200||rgba[4*ceiling]!=50)return 0;
 }
 return rgba[4*(src+width)]==200 && rgba[4*dst]==200 &&
        rgba[4*(dst+width)]==200 && rgba[4*(80*4*width+84*4)]==200;
}

int main(void){
 if(!wall_edge_check())return 110;
 Dm1ModernCamera camera={0};
 Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,material};
#ifdef DM1_SMOOTH_SURFACES_GL
 SDL_Window *window;SDL_GLContext context;
 if(!SDL_Init(SDL_INIT_VIDEO)){
  SDL_Quit();SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"offscreen");
  if(!SDL_Init(SDL_INIT_VIDEO))return 77;
 }
 if(!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))
  return 77;
 window=SDL_CreateWindow("Surface reconstruction",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
 if(!window||!(context=SDL_GL_CreateContext(window))||
    !dm1_modern_gl_create(&gl,W,H))return 77;
 Dm1ModernFrame gpu={W,H,gpuHdr,gpuDepth,gpuNormal,gpuVelocity,gpuMaterial};
#endif
 /* Distant F0098 dither, a wall, an F0108 mark, and a foreground
  * checker. No tap may cross either boundary or reach the foreground. */
 {
  static uint8_t marks[224*136];
  memset(owner,2,sizeof(owner));
  for(int y=0;y<136;y++)for(int x=0;x<224;x++){
   int at=y*224+x;
   if(x==100)owner[at]=1;
   if(x==120)marks[at]=17;
   luminance[at]=x<100?0:x>120?255:((x+y)&1)?40:160;
  }
  dm1_modern_filter_distant_floor(luminance,owner,marks,1.10f);
  for(int y=0;y<136;y++)for(int x=0;x<224;x++){
   int value=luminance[y*224+x];
   if((x<100&&value!=0)||(x>120&&value!=255))return 61;
   if(x>=100&&x<=120&&(x==100||x==120||y>=91)&&
      value!=(((x+y)&1)?40:160))return 62;
   if(x>104&&x<116&&y>=48&&y<68&&abs(value-100)>1)return 63;
  }
 }
 camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=6.5f;
 camera.fieldOfViewRadians=1.1f;
 dm1_modern_scene_init(&scene);
 if(!dm1_modern_scene_set_cell(&scene,6,6,1,0))return 1;
 memset(owner,1,sizeof(owner));
 for(int y=0;y<136;y++)for(int x=0;x<224;x++){
  size_t i=(size_t)y*224+x;
  detail[i]=(uint8_t)(x<112?100:160);
  if(x>=100&&x<124&&y>=50&&y<86){
   ornament[i*4]=(uint8_t)(x<112?240:30);
   ornament[i*4+1]=40;
   ornament[i*4+2]=(uint8_t)(x<112?30:240);
   ornament[i*4+3]=255;
  }
 }
 scene.sourceSurfaceOwner=owner;scene.sourceSurfaceOwnerStride=224;
 /* View the four sides of the same block from half a cell away. The
  * mirrored screen columns sample the same masonry UV. A raised lip
  * must tilt up on every side, regardless of the order of N and T. */
 scene.sourceSmoothSurfaces=1;
 for(int face=0;face<4;face++){
  Dm1ModernCamera wall=camera;
  wall.yawRadians=wall.previousYawRadians=face*1.57079633f;
  wall.x=wall.previousX=6.5f-cosf(wall.yawRadians);
  wall.z=wall.previousZ=6.5f-sinf(wall.yawRadians);
  if(!dm1_modern_scene_render(&scene,&wall,&frame))return 94;
#ifdef DM1_SMOOTH_SURFACES_GL
  if(!dm1_modern_gl_render(&gl,&scene,&wall,&gpu))return 95;
#endif
  if(!stone_grain_visible(normal))return 99;
#ifdef DM1_SMOOTH_SURFACES_GL
  if(!stone_grain_visible(gpuNormal))return 100;
#endif
  float slope=0.0f,error=0.0f;
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   int i=y*W+(face==1||face==2?W-1-x:x);
   if(material[i]!=0||fabsf(depth[i]-0.5f)>0.001f)return 96;
   float up=normal[3*i+1];
   if(!face)baseline[y*W+x]=up;
   slope+=fabsf(up);
   error+=fabsf(up-baseline[y*W+x]);
#ifdef DM1_SMOOTH_SURFACES_GL
   if(gpuMaterial[i]!=0||fabsf(gpuDepth[i]-depth[i])>0.001f)return 97;
   error+=fabsf(up-gpuNormal[3*i+1]);
#endif
  }
  /* Allow two signed-normal quantization steps for sampling and
   * normalization. A flat or nearly flat wall cannot test the sign. */
  const float step=2.0f/255.0f;
  if(!isfinite(error)||slope<N*4*step||error>N*2*step)return 98;
 }
 scene.sourceSmoothSurfaces=0;
 scene.sourceSurfaceDetail=detail;scene.sourceWallOrnamentsRgba=ornament;
 if(!dm1_modern_scene_render(&scene,&camera,&frame))return 2;
 memcpy(baseline,hdr,sizeof(hdr));memcpy(baselineMaterial,material,sizeof(material));
#ifdef DM1_SMOOTH_SURFACES_GL
 if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 3;
 memcpy(gpuBaseline,gpuHdr,sizeof(gpuHdr));
#endif
 scene.sourceSmoothSurfaces=1;
 if(!dm1_modern_scene_render(&scene,&camera,&frame))return 4;
#ifdef DM1_SMOOTH_SURFACES_GL
 if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 5;
#endif
 unsigned changed=0,ornamentPixels=0;
#ifdef DM1_SMOOTH_SURFACES_GL
 unsigned gpuChanged=0;
#endif
 for(int i=0;i<N;i++){
  if(material[i]!=baselineMaterial[i]||!isfinite(hdr[i*3]))return 6;
  if(material[i]==12){
   ++ornamentPixels;
   if(fabsf(hdr[i*3]-baseline[i*3])+fabsf(hdr[i*3+2]-baseline[i*3+2])>0.001f)
    ++changed;
  }
#ifdef DM1_SMOOTH_SURFACES_GL
  if(gpuMaterial[i]!=material[i])return 7;
  if(gpuMaterial[i]==12&&
     fabsf(gpuHdr[i*3]-gpuBaseline[i*3])+
     fabsf(gpuHdr[i*3+2]-gpuBaseline[i*3+2])>0.001f)++gpuChanged;
#endif
 }
 if(!ornamentPixels||!changed)return 8;
 /* Interpolate authored luminance within the same source surface only. */
 {
  unsigned cpuChanged=0;
#ifdef DM1_SMOOTH_SURFACES_GL
  unsigned glChanged=0;
#endif
  for(int y=0;y<136;y++)for(int x=0;x<224;x++)
   luminance[y*224+x]=(uint8_t)(x<112?80:150);
  scene.sourceSurfaceLuminance=luminance;scene.sourceSmoothSurfaces=0;
  if(!dm1_modern_scene_render(&scene,&camera,&frame))return 29;
  memcpy(baseline,hdr,sizeof(hdr));
#ifdef DM1_SMOOTH_SURFACES_GL
  if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 30;
  memcpy(gpuBaseline,gpuHdr,sizeof(gpuHdr));
#endif
  scene.sourceSmoothSurfaces=1;
  if(!dm1_modern_scene_render(&scene,&camera,&frame))return 31;
#ifdef DM1_SMOOTH_SURFACES_GL
  if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 32;
#endif
  for(int i=0;i<N;i++){
   if(material[i]!=baselineMaterial[i])return 33;
   if(fabsf(hdr[i*3]-baseline[i*3])>0.0001f)++cpuChanged;
#ifdef DM1_SMOOTH_SURFACES_GL
   if(gpuMaterial[i]!=material[i])return 34;
   if(fabsf(gpuHdr[i*3]-gpuBaseline[i*3])>0.0001f)++glChanged;
#endif
  }
  if(!cpuChanged)return 35;
#ifdef DM1_SMOOTH_SURFACES_GL
  if(!glChanged)return 36;
#endif
  scene.sourceSurfaceLuminance=NULL;
 }
 /* Only built-in roughness maps pack stone grain in their spare channels.
  * Rebind an identical, externally owned texture. The close wall changes,
  * but none of the overlaid source ornament or ownership should change. */
 {
  static uint8_t external[DM1_MODERN_SURFACE_TILE_SIZE*DM1_MODERN_SURFACE_TILE_SIZE*4];
  unsigned cpuGrain=0;
  memcpy(external,scene.proceduralSurfaceRoughness[0],sizeof(external));
  scene.materials[0].roughnessMap.rgba8=external;
  memcpy(baseline,hdr,sizeof(hdr));
  if(!dm1_modern_scene_render(&scene,&camera,&frame))return 16;
#ifdef DM1_SMOOTH_SURFACES_GL
  unsigned gpuGrain=0;
  memcpy(gpuBaseline,gpuHdr,sizeof(gpuHdr));
  if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 17;
#endif
  for(int i=0;i<N;i++){
   if(material[i]!=baselineMaterial[i])return 18;
   if(fabsf(hdr[i*3]-baseline[i*3])>0.0001f){
    if(material[i]!=0)return 19;
    ++cpuGrain;
   }
#ifdef DM1_SMOOTH_SURFACES_GL
   if(gpuMaterial[i]!=material[i])return 20;
   if(fabsf(gpuHdr[i*3]-gpuBaseline[i*3])>0.0001f){
    if(gpuMaterial[i]!=0)return 21;
    ++gpuGrain;
   }
#endif
  }
  if(cpuGrain<N/10)return 22;
#ifdef DM1_SMOOTH_SURFACES_GL
  if(gpuGrain<N/10)return 23;
#endif
 }
 /* The same colors with an independent texture are not a height field.
  * Relief must change stone shading without changing any source ownership. */
 {
  static uint8_t flatStone[DM1_MODERN_SURFACE_TILE_SIZE*DM1_MODERN_SURFACE_TILE_SIZE*4];
  unsigned reliefChanged=0;
  memcpy(baseline,hdr,sizeof(hdr));
  memcpy(flatStone,scene.proceduralAlbedo[0],sizeof(flatStone));
  scene.materials[0].albedo.rgba8=flatStone;
  if(!dm1_modern_scene_render(&scene,&camera,&frame))return 10;
  for(int i=0;i<N;i++){
   if(material[i]!=baselineMaterial[i])return 11;
   if(material[i]==0&&fabsf(hdr[i*3]-baseline[i*3])>0.0001f)reliefChanged++;
  }
  if(!reliefChanged)return 12;
#ifdef DM1_SMOOTH_SURFACES_GL
  memcpy(gpuBaseline,gpuHdr,sizeof(gpuHdr));
  if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 13;
  unsigned gpuReliefChanged=0;
  for(int i=0;i<N;i++){
   if(gpuMaterial[i]!=material[i])return 14;
   if(gpuMaterial[i]==0&&fabsf(gpuHdr[i*3]-gpuBaseline[i*3])>0.0001f)
    gpuReliefChanged++;
  }
  if(!gpuReliefChanged)return 15;
#endif
 }
#ifdef DM1_SMOOTH_SURFACES_GL
 if(!gpuChanged)return 9;
#endif
 /* A two-pixel G78 joint on a neutral face. Two more dark strips
  * belong to an F0108 mark and a wall, so neither may carve an edge.
  * Keep the active palette black to isolate undimmed relief. */
 {
  static uint8_t marks[224*136],indices[320*136],relief[224*136*3],rgb6[256][3];
  static const int expected[4][2]={{29,0},{0,-29},{-29,0},{0,29}};
  memset(rgb6[29],45,3);memset(rgb6[17],27,3);
  memset(indices,29,sizeof(indices));memset(owner,2,sizeof(owner));
  for(int y=0;y<136;y++){
   indices[y*320+111]=indices[y*320+112]=17;
   indices[y*320+100]=indices[y*320+120]=17;
   marks[y*224+100]=17;owner[y*224+120]=1;
  }
  for(int d=0;d<4;d++){
   memset(luminance,0,sizeof(luminance));
   for(int y=0;y<136;y++)luminance[y*224+100]=luminance[y*224+120]=255;
   dm1_modern_source_floor_relief(relief,luminance,owner,marks,indices,320,rgb6,d,1.10f);
   for(int x=0;x<224;x++){
    int p=110*224+x;
    const uint8_t *s=relief+3*p;
    int sign=x<110||x>113?0:x<112?1:-1;
    if(s[0]!=128+sign*expected[d][0] || s[1]!=128+sign*expected[d][1] ||
       (!!s[2])!=(sign!=0) || luminance[p]!=(x==100||x==120?255:0))return 64;
    if(relief[(60*224+x)*3]!=128 || relief[(60*224+x)*3+1]!=128 ||
       relief[(60*224+x)*3+2])return 65;
   }
  }
  scene.sourceFloorRelief=relief;scene.sourceSurfaceLuminance=luminance;
  if(dm1_modern_source_floor_active(&scene))return 66;
  scene.sourceWallOrnamentsRgba=NULL;scene.sourceSurfaceDetail=NULL;
  const uint8_t *map=scene.materials[1].albedo.rgba8;
  scene.materials[1].albedo.rgba8=scene.materials[0].albedo.rgba8;
  if(dm1_modern_source_floor_active(&scene))return 67;
  scene.materials[1].albedo.rgba8=map;
  if(dm1_modern_source_stone_active(&scene))return 92;
  scene.materials[0].albedo.rgba8=scene.proceduralAlbedo[0];
  if(dm1_modern_source_stone_active(&scene))return 93;
  scene.materials[0].roughnessMap.rgba8=scene.proceduralSurfaceRoughness[0];
  /* Face east. The two sides of the crack must tilt toward each
   * other (+Z, -Z) without moving the physical wall beneath them. */
  dm1_modern_source_floor_relief(relief,luminance,owner,marks,indices,320,rgb6,1,1.10f);
  if(!dm1_modern_source_floor_active(&scene)||
     !dm1_modern_scene_render(&scene,&camera,&frame))return 68;
#ifdef DM1_SMOOTH_SURFACES_GL
  if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 69;
#endif
  for(int side=0;side<2;side++){
   float z=0.0f;
#ifdef DM1_SMOOTH_SURFACES_GL
   float glZ=0.0f;
#endif
   for(int y=208;y<256;y++){
    int at=y*W+(side?226:221);
    if(material[at]!=1 || fabsf(depth[at]-0.5f)>0.001f || !isfinite(hdr[3*at]))return 70;
    z+=normal[at*3+2];
#ifdef DM1_SMOOTH_SURFACES_GL
    if(gpuMaterial[at]!=1 || fabsf(gpuDepth[at]-depth[at])>0.001f ||
       !isfinite(gpuHdr[3*at]))return 71;
    glZ+=gpuNormal[at*3+2];
#endif
   }
   if(!isfinite(z)||(side?-z:z)<4.8f)return 72;
#ifdef DM1_SMOOTH_SURFACES_GL
   if(!isfinite(glZ)||fabsf(z-glZ)>2.4f)return 73;
#endif
  }
  /* F0098 covers the half-cell wall with G78 here. The projected
   * footprint of the scan becomes resolvable near the bottom, even
   * though the physical depth stays fixed. Exclude all source marks. */
  for(int foreground=0;foreground<2;foreground++){
   float grain=0.0f;
#ifdef DM1_SMOOTH_SURFACES_GL
   float glGrain=0.0f;
#endif
   int count=0;
   for(int y=foreground?258:202;y<(foreground?H:210);y++)for(int x=20;x<425;x++){
    if(x>180&&x<268)continue;
    int k=y*W+x;
    if(material[k]!=1||fabsf(depth[k]-0.5f)>0.001f)return 101;
    grain+=fabsf(hdr[3*k]-hdr[3*k-3]);
#ifdef DM1_SMOOTH_SURFACES_GL
    if(gpuMaterial[k]!=1||fabsf(gpuDepth[k]-depth[k])>0.001f)return 102;
    glGrain+=fabsf(gpuHdr[3*k]-gpuHdr[3*k-3]);
#endif
    count++;
   }
   float lo=foreground?0.005f:0.0005f,hi=foreground?0.017f:0.005f;
   if(!(grain>=lo*count&&grain<=hi*count))return 103;
#ifdef DM1_SMOOTH_SURFACES_GL
   if(!(glGrain>=lo*count&&glGrain<=hi*count))return 104;
#endif
  }
#ifdef DM1_SMOOTH_SURFACES_GL
  /* The supersampled colour pass resolves to the same viewport.
   * Using the temporary width tripled horizontal contrast here. */
  memcpy(gpuBaseline,gpuHdr,sizeof(gpuHdr));
  if(!dm1_modern_gl_set_supersampling(&gl,2)||
     !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 105;
  float single=0.0f,resolved=0.0f;
  for(int y=220;y<244;y++)for(int x=20;x<425;x++){
   if(x>180&&x<268)continue;
   int k=3*(y*W+x);
   single+=fabsf(gpuBaseline[k]-gpuBaseline[k-3]);
   resolved+=fabsf(gpuHdr[k]-gpuHdr[k-3]);
  }
  if(!(single>0.0f&&resolved>single*0.5f&&resolved<single*2.0f))return 106;
  if(!dm1_modern_gl_set_supersampling(&gl,1)||
     !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 107;
#endif
  /* The full presenter calibrates only G78. The floor must keep its
   * luminance while the wall loses the bright full-page override. */
  memcpy(baseline,hdr,sizeof(hdr));
#ifdef DM1_SMOOTH_SURFACES_GL
  memcpy(gpuBaseline,gpuHdr,sizeof(gpuHdr));
#endif
  scene.sourceSurfaceLuminance=NULL;scene.sourcePlaneLuminance=luminance;
  if(!dm1_modern_scene_render(&scene,&camera,&frame))return 74;
#ifdef DM1_SMOOTH_SURFACES_GL
  if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 75;
#endif
  for(int x=210;x<=241;x++){
   int at=220*W+x,wall=x>=240;
   if(material[at]!=(wall?0:1) ||
      (fabsf(hdr[at*3]-baseline[at*3])>0.0001f)!=wall)return 76;
#ifdef DM1_SMOOTH_SURFACES_GL
   if(gpuMaterial[at]!=material[at] ||
      (fabsf(gpuHdr[at*3]-gpuBaseline[at*3])>0.0001f)!=wall)return 78;
#endif
  }
  /* A custom wall map must keep its own light. Restoring the built-in
   * stone lets the full presenter light the same wall as progressive,
   * without changing the adjacent G78 samples. */
  const uint8_t *wallMap=scene.materials[0].normal.rgba8;
  scene.materials[0].normal.rgba8=scene.proceduralNormal[1];
  if(dm1_modern_source_stone_active(&scene))return 86;
  scene.materials[0].normal.rgba8=wallMap;
  if(!dm1_modern_source_stone_active(&scene))return 87;
  scene.sourceStoneLight=1;
  if(!dm1_modern_scene_render(&scene,&camera,&frame))return 88;
#ifdef DM1_SMOOTH_SURFACES_GL
  if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 89;
#endif
  for(int x=210;x<=241;x++){
   int at=220*W+x;
   if(material[at]!=(x>=240?0:1)||fabsf(hdr[at*3]-baseline[at*3])>0.0001f)return 90;
#ifdef DM1_SMOOTH_SURFACES_GL
   if(gpuMaterial[at]!=material[at] ||
      fabsf(gpuHdr[at*3]-gpuBaseline[at*3])>0.0001f)return 91;
#endif
  }
  scene.sourceStoneLight=0;
  /* A bright dithered G79 strip borders a one-column wall and a
   * black opening. Both filters must stop at the wall. */
  for(int y=0;y<39;y++)for(int x=0;x<224;x++){
   int at=y*224+x;
   owner[at]=x==112?1:3;
   luminance[at]=x==112?255:x>112?0:((x+y)&1)?120:200;
  }
  const uint8_t *ceilingMap=scene.materials[7].normal.rgba8;
  scene.materials[7].normal.rgba8=scene.proceduralNormal[1];
  dm1_modern_source_ceiling_light(&scene,luminance);
  if(scene.sourceCeilingLight || luminance[0]!=200)return 79;
  scene.materials[7].normal.rgba8=ceilingMap;
  dm1_modern_source_ceiling_light(&scene,luminance);
  if(!scene.sourceCeilingLight || luminance[39*224+100]!=255)return 80;
  for(int y=0;y<39;y++)for(int x=0;x<224;x++){
   int v=luminance[y*224+x];
   if(x==112?v!=255:x>112?v!=0:abs(v-160)>6)return 81;
  }
  if(!dm1_modern_scene_render(&scene,&camera,&frame))return 82;
#ifdef DM1_SMOOTH_SURFACES_GL
  if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 83;
#endif
  for(int x=212;x<238;x++){
   int at=40*W+x,wall=x/2==112;
   if(material[at]!=(wall?0:7)||!isfinite(hdr[at*3])||
      (x<224?hdr[at*3]<0.05f:x>=226&&hdr[at*3]!=0))return 84;
#ifdef DM1_SMOOTH_SURFACES_GL
   if(gpuMaterial[at]!=material[at]||!isfinite(gpuHdr[at*3])||
      (x<224?gpuHdr[at*3]<0.05f:x>=226&&gpuHdr[at*3]!=0))return 85;
#endif
  }
  /* F0337 white scales the room, never the already calibrated G79.
   * Neither partial material binding nor a colored entry is valid. */
  uint8_t palette[256][3]={{0}};
  memset(palette[31],73,3);
  dm1_modern_source_room_light(&scene,palette);
  if(scene.sourceRoomWhite!=255)return 92;
  scene.sourceStoneLight=1;
  palette[31][2]=72;
  dm1_modern_source_room_light(&scene,palette);
  if(scene.sourceRoomWhite!=255)return 93;
  palette[31][2]=73;
  dm1_modern_source_room_light(&scene,palette);
  if(scene.sourceRoomWhite!=73)return 94;
  memcpy(baseline,hdr,sizeof(hdr));
  if(!dm1_modern_scene_render(&scene,&camera,&frame))return 95;
#ifdef DM1_SMOOTH_SURFACES_GL
  memcpy(gpuBaseline,gpuHdr,sizeof(gpuHdr));
  if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 96;
#endif
  for(int x=210;x<238;x++){
   int c=(40*W+x)*3,f=(220*W+x)*3;
   if(material[f/3]!=1 || hdr[f]<=0 || hdr[f]>baseline[f]*0.25f ||
      (x/2!=112 && hdr[c]!=baseline[c]))return 97;
#ifdef DM1_SMOOTH_SURFACES_GL
   if(gpuMaterial[f/3]!=1 || gpuHdr[f]<=0 || gpuHdr[f]>gpuBaseline[f]*0.25f ||
      (x/2!=112 && gpuHdr[c]!=gpuBaseline[c]))return 98;
#endif
  }
  scene.sourceRoomWhite=255;scene.sourceStoneLight=0;
  scene.sourceCeilingLight=0;
  scene.sourcePlaneLuminance=NULL;scene.sourceFloorRelief=NULL;
 }
 /* A PC34 floor/ceiling mask can extend over a nearer vertical face.
  * At the two sampled rows the camera ray reaches the horizontal plane
  * at x=7.25 (red) and x=6.90 (green), despite hitting the wall at x=6. */
 {
  enum { S=DM1_MODERN_SURFACE_TILE_SIZE };
  static uint8_t bands[S*S*4];
  for(int i=0;i<S*S;i++){
   bands[4*i+(i%S>=S/2)]=255;
   bands[4*i+3]=255;
  }
  scene.sourceWallOrnamentsRgba=NULL;
  scene.sourceSurfaceDetail=NULL;
  scene.materials[0].albedo.rgba8=scene.materials[1].albedo.rgba8=bands;
  scene.materials[7]=scene.materials[0];
  memset(owner,3,sizeof(owner)/2);
  memset(owner+sizeof(owner)/2,2,sizeof(owner)/2);
  if(!dm1_modern_scene_render(&scene,&camera,&frame))return 24;
#ifdef DM1_SMOOTH_SURFACES_GL
  if(!dm1_modern_gl_upload_materials(&gl,&scene))return 28;
  if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 25;
#endif
  for(int side=0;side<2;side++)for(int band=0;band<2;band++){
   int offset=band?130:104;
   int i=(side?H/2+offset:H/2-1-offset)*W+W/2;
   if(material[i]!=(side?1:7)||fabsf(depth[i]-0.5f)>0.001f||
      hdr[i*3+band]<=hdr[i*3+1-band])return 26;
#ifdef DM1_SMOOTH_SURFACES_GL
   if(gpuMaterial[i]!=material[i]||fabsf(gpuDepth[i]-0.5f)>0.001f||
      gpuHdr[i*3+band]<=gpuHdr[i*3+1-band])return 27;
#endif
  }
 }
 /* The converse F0104 case. At a wall 2.5 cells away the ray has
  * already hit floor or ceiling, but the PC34 side wall continues.
  * Projecting its plane gives V fractions 0.19/0.81 and 0.36/0.64.
  * Keep the depth of the nearer horizontal plane for occlusion. */
 {
  enum { S=DM1_MODERN_SURFACE_TILE_SIZE };
  static uint8_t rows[S*S*4];
  for(int y=0;y<S;y++)for(int x=0;x<S;x++){
   rows[(y*S+x)*4+(y>=S/4&&y<3*S/4)]=255;
   rows[(y*S+x)*4+3]=255;
  }
  scene.materials[0].albedo.rgba8=rows;
  if(!dm1_modern_scene_set_cell(&scene,6,6,0,0)||
     !dm1_modern_scene_set_cell(&scene,8,6,1,0))return 37;
  memset(owner,1,sizeof(owner));
  if(!dm1_modern_scene_render(&scene,&camera,&frame))return 38;
#ifdef DM1_SMOOTH_SURFACES_GL
  if(!dm1_modern_gl_upload_materials(&gl,&scene)||
     !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 39;
#endif
  for(int side=0;side<2;side++)for(int band=0;band<2;band++){
   int offset=band?125:100;
   int i=(side?H/2+offset:H/2-1-offset)*W+W/2;
   float t=W/(4.0f*tanf(camera.fieldOfViewRadians*0.5f)*(offset+0.5f));
   if(material[i]!=0||fabsf(depth[i]-t)>0.001f||
      hdr[i*3+band]<=hdr[i*3+1-band])return 40;
#ifdef DM1_SMOOTH_SURFACES_GL
   if(gpuMaterial[i]!=0||fabsf(gpuDepth[i]-t)>0.001f||
      gpuHdr[i*3+band]<=gpuHdr[i*3+1-band])return 41;
#endif
  }
  /* Above the physical horizon the PC34 floor retains its captured
   * luminance. Two levels distinguish the mapping from a black fill. */
  memset(owner+39*224,2,(136-39)*224);
  memset(luminance,0,sizeof(luminance));
  memset(luminance+50*224,128,10*224);
  scene.sourceSurfaceLuminance=luminance;
  if(!dm1_modern_scene_render(&scene,&camera,&frame))return 42;
#ifdef DM1_SMOOTH_SURFACES_GL
  if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 43;
#endif
  for(int band=0;band<2;band++){
   int i=(band?110:90)*W+W/2;
   if(material[i]!=1||fabsf(depth[i]-2.5f)>0.001f)return 44;
   for(int c=0;c<3;c++){
    float value=hdr[i*3+c];
    if(!isfinite(value)||(band?value<0.1f:value>0.001f))return 45;
#ifdef DM1_SMOOTH_SURFACES_GL
    if(gpuMaterial[i]!=1||fabsf(gpuDepth[i]-2.5f)>0.001f||
       fabsf(gpuHdr[i*3+c]-value)>0.001f)return 46;
#endif
   }
  }
  /* Camera jitter is the only expected motion. The projected floor
   * covers a wall here, so using the forced floor Y would smear it. */
  for(int pass=0;pass<2;pass++){
   if(pass){
    camera.jitterY=0.25f;camera.previousJitterY=-0.25f;
    if(!dm1_modern_scene_render(&scene,&camera,&frame))return 64;
#ifdef DM1_SMOOTH_SURFACES_GL
    if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 65;
#endif
   }
   for(int y=82;y<180;y++){
    int i=y*W+W/2;
    if(material[i]!=1||fabsf(velocity[2*i+1]-pass*0.5f)>0.001f)return 66;
#ifdef DM1_SMOOTH_SURFACES_GL
    if(gpuMaterial[i]!=1||fabsf(gpuVelocity[2*i+1]-pass*0.5f)>0.001f)return 67;
#endif
   }
  }
  camera.jitterY=camera.previousJitterY=0.0f;
 }
 /* A ray grazing (8,7) hits either the red x=8 wall or the green
  * x=9 wall. Adding the adjacent cell switches the latter hit to a
  * perpendicular z=7 face. The corner moves within a PC34 column. */
 {
  scene.sourceSurfaceLuminance=NULL;
  memset(owner,1,sizeof(owner));
  camera.z=camera.previousZ=6.498f;
  float focal=W/(2.0f*tanf(camera.fieldOfViewRadians*0.5f));
  if(!dm1_modern_scene_set_cell(&scene,9,7,1,0))return 47;
  for(int side=0;side<2;side++){
   if(!dm1_modern_scene_set_cell(&scene,7,7,side,0))return 48;
   for(unsigned phase=0;phase<8;phase++){
    dm1_modern_camera_advance_jitter(&camera,phase);
    float corner=W*0.5f+(7.0f-camera.z)*focal/2.5f+camera.jitterX;
    if(!dm1_modern_scene_render(&scene,&camera,&frame))return 49;
    /* Exercise the largest source scale without allocating its full
     * render targets. A single missing output byte must fail closed. */
    enum { wide=DM1_MODERN_SOURCE_MAX_SCALE*224 };
    static uint8_t columns[wide*4];
    if(dm1_modern_source_wall_columns(&scene,&camera,wide,1,columns,sizeof(columns)-1)||
       !dm1_modern_source_wall_columns(&scene,&camera,wide,1,columns,sizeof(columns)))return 59;
    float edge=wide*0.5f+(7.0f-camera.z)*(focal*wide/W)/2.5f+camera.jitterX;
    for(int col=(int)edge-1;col<=(int)edge+1;col++)for(int tap=0;tap<3;tap++){
     float u=col+(tap==0?0.5f:tap==1?0.25f:0.75f);
     unsigned expected=u<edge?1+8:side?65+7:1+9;
     if(columns[col*4+tap]!=expected)return 60;
    }
    int factors=1;
#ifdef DM1_SMOOTH_SURFACES_GL
    factors=2;
#endif
    for(int factor=1;factor<=factors;factor++){
#ifdef DM1_SMOOTH_SURFACES_GL
     if(!dm1_modern_gl_set_supersampling(&gl,factor)||
        !dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 50;
#endif
     for(int half=0;half<2;half++)for(int x=294;x<301;x++){
      int at=(half?H/2+100:H/2-101)*W+x;
      int front=x+0.5f<corner;
      if(material[at]!=0||!isfinite(depth[at]))return 51;
      if(side){
       if(normal[at*3+(front?0:2)]> -0.8f)return 52;
      }else{
       float r=hdr[at*3],g=hdr[at*3+1];
       if(!isfinite(r)||!isfinite(g)||(front?r<=g:g<=r))return 53;
      }
#ifdef DM1_SMOOTH_SURFACES_GL
      if(gpuMaterial[at]!=0||!isfinite(gpuDepth[at])||
         fabsf(gpuDepth[at]-depth[at])>0.001f)return 54;
      if(side){
       if(gpuNormal[at*3+(front?0:2)]> -0.8f)return 55;
      }else{
       float r=gpuHdr[at*3],g=gpuHdr[at*3+1];
       if(!isfinite(r)||!isfinite(g))return 56;
       /* At 2x, the quarter-pixel taps can fall on opposite faces.
        * Only HDR color is averaged. Center depth and normal persist. */
       if(factor==2&&fabsf(x+0.5f-corner)<0.25f){
        if(fminf(r,g)<0.5f*fmaxf(r,g))return 57;
       }else if(front?r<=g:g<=r)return 58;
      }
#endif
     }
    }
   }
  }
 }
#ifdef DM1_SMOOTH_SURFACES_GL
 dm1_modern_gl_destroy(&gl);SDL_GL_DestroyContext(context);
 SDL_DestroyWindow(window);SDL_Quit();
#endif
 printf("PASS source surface ownership preserved, %u ornament pixels reconstructed\n",changed);
 return 0;
}

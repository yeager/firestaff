/* Exercise the eight reviewed PC34 food identities on both rasterizers. */
#include "dm1_modern_item_mesh.h"
#include "dm1_modern_scene.h"
#include "dm1_modern_source_occlusion.h"
#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#ifdef DM1_FOOD_RENDER_GL
#include "dm1_modern_gl.h"
#include <SDL3/SDL.h>
static Dm1ModernGl gl;
static uint16_t gpuMaterial[448*272];
#endif
enum { W=448,H=272,N=W*H };
static Dm1ModernScene scene;
static float hdr[N*3],depth[N],normal[N*3],velocity[N*2];
static uint16_t material[N];
static uint8_t source[224*136*4],visibility[224*136*4],other[112*136*4];
static unsigned render(unsigned type,int occlude)
{
 Dm1ModernCamera camera={0};Dm1ModernPrimitive p={0};
 Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,material};
 camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=6.5f;
 camera.fieldOfViewRadians=1.1f;
 p.kind=DM1_MODERN_ITEM;p.materialId=13;
 p.sourceItemMesh=1;p.sourceItemType=THING_TYPE_JUNK;p.sourceItemSubtype=type;
 p.sourceItemFacing=3;p.x=p.previousX=7.0f;p.z=p.previousZ=6.5f;
 p.width=0.8f;p.height=0.75f;p.sourceMaskX=0;p.sourceMaskY=33;
 /* Deliberately transparent source alpha. Authored geometry owns coverage. */
 p.sprite=(Dm1ModernTexture){source,224,136,224*4};
 memset(visibility,255,sizeof(visibility));memset(other,255,sizeof(other));
 if(occlude)dm1_modern_source_occlude(visibility,10,11,112,33,112,136,other);
 dm1_modern_source_occlude(visibility,10,9,0,33,112,136,other);
 p.sourceVisibility=(Dm1ModernTexture){visibility,224,136,224*4};
 dm1_modern_scene_init(&scene);
 if(!dm1_modern_scene_add_primitive(&scene,&p)||
    !dm1_modern_scene_render(&scene,&camera,&frame))return 0;
#ifdef DM1_FOOD_RENDER_GL
 Dm1ModernFrame gpu={W,H,NULL,NULL,NULL,NULL,gpuMaterial};
 if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 0;
#endif
 unsigned count=0,diff=0;
 for(int i=0;i<N;i++){
  if(material[i]==13){
   if((occlude&&i%W>=W/2)||!isfinite(depth[i])||!isfinite(hdr[3*i]))return 0;
   ++count;
  }
#ifdef DM1_FOOD_RENDER_GL
  if(occlude&&i%W>=W/2&&gpuMaterial[i]==13)return 0;
  diff+=(material[i]==13)!=(gpuMaterial[i]==13);
#endif
 }
 if(diff>count/10+16)return 0;
 return count;
}
/* ReDMCSB DUNGEON.C G0237:241,242,244. G570 has a white cut
 * with a blue seam and green skin. G569 has a red outer ring and
 * green cut face. G565 has white fat along the red steak. */
static int cut_colors(unsigned type)
{
 const DM1ModernItemImport *asset=dm1_modern_item_import_checked(THING_TYPE_JUNK,type);
 if(!asset)return 0;
 unsigned red=0,green=0,blue=0,pale=0;
 for(unsigned i=0;i<asset->rest->indexCount;i++){
  const float *c=asset->surfaces[asset->corners[i]].baseColor;
  red+=c[0]>0.2f&&c[0]>4*c[1]&&c[0]>4*c[2];
  green+=c[1]>0.2f&&c[1]>4*c[0]&&c[1]>4*c[2];
  blue+=c[2]>0.2f&&c[2]>4*c[0]&&c[2]>4*c[1];
  pale+=c[0]>0.6f&&c[1]>0.6f&&c[2]>0.6f;
 }
 unsigned band=asset->rest->indexCount/20;
 if(type==33)return pale>band&&blue>band&&green>band&&!red;
 if(type==34)return red>band&&green>band&&!blue;
 return red>band&&pale>band&&!green&&!blue;
}
int main(void)
{
 if(!cut_colors(33)||!cut_colors(34)||!cut_colors(36))return 5;
 static const unsigned graphics[]={526,527,524,525,570,569,504,565};
#ifdef DM1_FOOD_RENDER_GL
 SDL_Window *window;SDL_GLContext context;
 if(!SDL_Init(SDL_INIT_VIDEO)){
  SDL_Quit();SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"offscreen");
  if(!SDL_Init(SDL_INIT_VIDEO))return 77;
 }
 if(!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))
  return 77;
 window=SDL_CreateWindow("Food mesh test",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
 if(!window||!(context=SDL_GL_CreateContext(window))||
    !dm1_modern_gl_create(&gl,W,H))return 77;
#endif
 struct DungeonThings_Compat things={0};
 struct DungeonJunk_Compat junk[1]={{0}};
 things.junks=junk;things.junkCount=1;
 for(unsigned i=0;i<8;i++){
  unsigned type=29+i,actualType=0,actualSubtype=0;
  unsigned short thing=(unsigned short)(THING_TYPE_JUNK<<10);
  junk[0].type=(unsigned char)type;
  if(!dm1_modern_item_identity(&things,thing,(int)graphics[i],&actualType,&actualSubtype)||
     actualType!=THING_TYPE_JUNK||actualSubtype!=type||
     dm1_modern_item_identity(&things,thing,(int)graphics[(i+1)%8],&actualType,&actualSubtype)||
     dm1_modern_item_identity(&things,(unsigned short)(thing|1u),(int)graphics[i],
                             &actualType,&actualSubtype))return 4;
  if(dm1_item_sprite_index(THING_TYPE_JUNK,(int)type)!=graphics[i]||
     !dm1_modern_item_import_checked(THING_TYPE_JUNK,type))return 1;
  unsigned full=render(type,0),clipped=render(type,1);
  if(full<20||!clipped||clipped>=full)return 2;
 }
 if(dm1_modern_item_import(THING_TYPE_JUNK,24)||
    dm1_modern_item_import(THING_TYPE_JUNK,37)||
    dm1_modern_item_import(THING_TYPE_JUNK,52)||
    dm1_modern_item_import(THING_TYPE_CONTAINER,29))return 3;
#ifdef DM1_FOOD_RENDER_GL
 /* Repeated detailed items must reserve their expanded triangle streams. */
 {
  Dm1ModernCamera camera={0};Dm1ModernPrimitive p={0};
  Dm1ModernFrame gpu={W,H,NULL,NULL,NULL,NULL,gpuMaterial};
  camera.x=5.5f;camera.z=6.5f;camera.fieldOfViewRadians=1.1f;
  p.kind=DM1_MODERN_ITEM;p.materialId=13;p.sourceItemMesh=1;
  p.sourceItemType=THING_TYPE_JUNK;p.sourceItemSubtype=30;p.sourceItemFacing=3;
  p.x=7.0f;p.z=6.5f;p.width=.8f;p.height=.75f;p.sourceMaskY=33;
  p.sprite=(Dm1ModernTexture){source,224,136,224*4};
  dm1_modern_scene_init(&scene);
  for(int i=0;i<8;i++){
   p.z=6.5f+(i-4)*.03f;
   if(!dm1_modern_scene_add_primitive(&scene,&p))return 5;
  }
  if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 6;
 }
 dm1_modern_gl_destroy(&gl);SDL_GL_DestroyContext(context);
 SDL_DestroyWindow(window);SDL_Quit();
#endif
 puts("PASS PC34 food identities, volumetric coverage and later-writer occlusion");
 return 0;
}

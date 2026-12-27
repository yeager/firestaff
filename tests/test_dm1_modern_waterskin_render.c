/* G505 volume, source ownership and later-writer clipping on CPU and GL. */
#include "dm1_modern_item_mesh.h"
#include "dm1_modern_scene.h"
#include "dm1_modern_source_occlusion.h"
#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#ifdef DM1_WATERSKIN_RENDER_GL
#include "dm1_modern_gl.h"
#include <SDL3/SDL.h>
static Dm1ModernGl gl;
static uint16_t gpuMaterial[448*272];
#endif
enum { W=448,H=272,N=W*H };
static Dm1ModernScene scene;
static float hdr[N*3],depth[N],normal[N*3],velocity[N*2];
static uint16_t material[N];
static uint8_t source[40*13*4],visibility[224*136*4],other[112*136*4];

static unsigned render(int occlude){
 Dm1ModernCamera camera={0};Dm1ModernPrimitive p={0};
 Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,material};
 camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=6.5f;
 camera.fieldOfViewRadians=1.1f;
 p.kind=DM1_MODERN_ITEM;p.materialId=13;
 p.sourceItemMesh=1;p.sourceItemType=THING_TYPE_JUNK;p.sourceItemSubtype=1;p.sourceItemFacing=3;
 p.x=p.previousX=7.0f;p.z=p.previousZ=6.5f;p.y=p.previousY=-0.35f;
 p.width=0.8f;p.height=0.18f;p.sourceMaskX=0;p.sourceMaskY=33;
 /* Geometry owns its silhouette even when source alpha is empty. */
 p.sprite=(Dm1ModernTexture){source,40,13,40*4};
 memset(visibility,255,sizeof(visibility));memset(other,255,sizeof(other));
 if(occlude)dm1_modern_source_occlude(visibility,10,11,112,33,112,136,other);
 dm1_modern_source_occlude(visibility,10,9,0,33,112,136,other);
 p.sourceVisibility=(Dm1ModernTexture){visibility,224,136,224*4};
 dm1_modern_scene_init(&scene);
 if(!dm1_modern_scene_add_primitive(&scene,&p)||
    !dm1_modern_scene_render(&scene,&camera,&frame))return 0;
#ifdef DM1_WATERSKIN_RENDER_GL
 Dm1ModernFrame gpu={W,H,NULL,NULL,NULL,NULL,gpuMaterial};
 if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 0;
#endif
 unsigned count=0,diff=0;
 for(int i=0;i<N;i++){
  if(material[i]==13){
   if((occlude&&i%W>=W/2)||!isfinite(depth[i])||!isfinite(hdr[3*i]))return 0;
   ++count;
  }
#ifdef DM1_WATERSKIN_RENDER_GL
  if(occlude&&i%W>=W/2&&gpuMaterial[i]==13)return 0;
  diff+=(material[i]==13)!=(gpuMaterial[i]==13);
#endif
 }
 if(diff>count/10+16)return 0;
 return count;
}

int main(void){
 const DM1ModernItemImport *asset=dm1_modern_item_import_checked(THING_TYPE_JUNK,1);
 if(!asset||dm1_modern_item_import(THING_TYPE_JUNK,255)||
    dm1_item_sprite_index(THING_TYPE_JUNK,1)!=505||asset->materialCount!=4)return 1;
 unsigned slots=0;
 for(unsigned i=0;i<asset->rest->vertexCount;i++){
  const DM1ModernCreatureVertex *v=&asset->rest->vertices[i];
  float len=v->nx*v->nx+v->ny*v->ny+v->nz*v->nz;
  if(fabsf(len-1.0f)>0.001f)return 2;
  slots|=1u<<v->material;
 }
 if(slots!=15)return 3;
#ifdef DM1_WATERSKIN_RENDER_GL
 SDL_Window *window;SDL_GLContext context;
 if(!SDL_Init(SDL_INIT_VIDEO)){
  SDL_Quit();SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"offscreen");
  if(!SDL_Init(SDL_INIT_VIDEO))return 77;
 }
 if(!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))
  return 77;
 window=SDL_CreateWindow("Waterskin mesh test",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
 if(!window||!(context=SDL_GL_CreateContext(window))||
    !dm1_modern_gl_create(&gl,W,H))return 77;
#endif
 unsigned full=render(0),clipped=render(1);
 if(full<20||!clipped||clipped>=full)return 4;
#ifdef DM1_WATERSKIN_RENDER_GL
 dm1_modern_gl_destroy(&gl);SDL_GL_DestroyContext(context);
 SDL_DestroyWindow(window);SDL_Quit();
#endif
 printf("PASS DM1 G505 waterskin: %u visible, %u clipped pixels\n",full,clipped);
 return 0;
}

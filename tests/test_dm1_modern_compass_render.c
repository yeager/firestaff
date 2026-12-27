/* G533 case, dial and needle, including source mirroring and clipping. */
#include "dm1_modern_item_mesh.h"
#include "dm1_modern_scene.h"
#include "dm1_modern_creature_transform.h"
#include "dm1_modern_source_occlusion.h"
#include "m11_game_view.h"
#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#ifdef DM1_COMPASS_RENDER_GL
#include "dm1_modern_gl.h"
#include <SDL3/SDL.h>
static Dm1ModernGl gl;
static uint16_t gpuMaterial[448*272];
#endif
enum { W=448,H=272,N=W*H };
static Dm1ModernScene scene;
static float hdr[N*3],depth[N],normal[N*3],velocity[N*2];
static uint16_t material[N];
static uint16_t unmirrored[N];
static uint8_t source[16*7*4],visibility[224*136*4],other[112*136*4];

static unsigned render(int mirror,int clipped)
{
 Dm1ModernCamera camera={0};Dm1ModernPrimitive p={0};
 Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,material};
 M11_Dm1FloorItemHostPresentationReceipt r={0};
 camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=6.5f;
 camera.fieldOfViewRadians=1.1f;
 p.kind=DM1_MODERN_ITEM;p.materialId=13;
 p.x=p.previousX=7.0f;p.z=p.previousZ=6.5f;p.y=p.previousY=-0.35f;
 p.width=0.8f;p.height=0.35f;
 p.sprite=(Dm1ModernTexture){source,16,7,64};
 r.graphicsId=533;r.assetWidth=16;r.assetHeight=7;r.sourceMirrored=mirror;
 r.destinationX=0;r.destinationY=33;
 dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,0,1);
 memset(visibility,255,sizeof(visibility));memset(other,255,sizeof(other));
 if(clipped)dm1_modern_source_occlude(visibility,10,11,112,33,112,136,other);
 p.sourceVisibility=(Dm1ModernTexture){visibility,224,136,224*4};
 dm1_modern_scene_init(&scene);
 if(!dm1_modern_scene_add_primitive(&scene,&p)||
    !dm1_modern_scene_render(&scene,&camera,&frame))return 0;
#ifdef DM1_COMPASS_RENDER_GL
 Dm1ModernFrame gpu={W,H,NULL,NULL,NULL,NULL,gpuMaterial};
 if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 0;
#endif
 unsigned count=0,diff=0;
 for(int i=0;i<N;i++){
  if(material[i]==13){
   if((clipped&&i%W>=W/2)||!isfinite(depth[i])||!isfinite(hdr[3*i]))return 0;
   count++;
  }
#ifdef DM1_COMPASS_RENDER_GL
  if(clipped&&i%W>=W/2&&gpuMaterial[i]==13)return 0;
  diff+=(material[i]==13)!=(gpuMaterial[i]==13);
#endif
 }
 return diff>count/10+16?0:count;
}

int main(void)
{
 const DM1ModernItemImport *a=dm1_modern_item_import_checked(THING_TYPE_JUNK,0);
 if(!a||a->materialCount!=3||dm1_item_sprite_index(THING_TYPE_JUNK,0)!=533)return 1;
 unsigned slots=0;
 for(unsigned i=0;i<a->rest->vertexCount;i++){
  const DM1ModernCreatureVertex *v=&a->rest->vertices[i];
  if(fabsf(v->nx*v->nx+v->ny*v->ny+v->nz*v->nz-1)>0.001f)return 2;
  slots|=1u<<v->material;
 }
 if(slots!=7)return 3;
 /* Inventory tilt exposes the dial toward the viewer and reflects
  * positions and normals consistently for asymmetric geometry. */
 {
  Dm1ModernPrimitive p={0};
  DM1ModernCreatureVertex v={0};
  float pos[3],normal[3],mirrored[3],mn[3];
  p.sourceItemMesh=1;p.sourceCreatureFacing=3;p.height=0.15f;
  p.sourceItemDisplayTilt=1;v.x=0.4f;v.y=0.9f;v.ny=1.0f;
  dm1_creature_transform(&p,&v,0.5f,pos,normal);
  p.sourceItemMirror=1;
  dm1_creature_transform(&p,&v,0.5f,mirrored,mn);
  if(normal[0]>-0.8f||fabsf(pos[2]+mirrored[2])>0.0001f||
     fabsf(normal[0]-mn[0])>0.0001f)return 7;
  p.sourceItemType=THING_TYPE_JUNK;p.sourceItemSubtype=0;
  p.sourceItemMirror=0;v.material=2;v.nx=1;v.ny=0;
  for(unsigned d=0;d<4;d++){
   p.sourceItemCompassDirection=(uint8_t)d;
   dm1_creature_transform(&p,&v,0.5f,pos,normal);
   if(!isfinite(pos[0])||fabsf(normal[0]*normal[0]+normal[1]*normal[1]+
                             normal[2]*normal[2]-1)>0.001f)return 8;
   if(d==1){memcpy(mirrored,pos,sizeof(pos));}
   if(d==3&&fabsf(pos[2]+mirrored[2])>0.0001f)return 8;
  }
 }
#ifdef DM1_COMPASS_RENDER_GL
 SDL_Window *window;SDL_GLContext context;
 if(!SDL_Init(SDL_INIT_VIDEO)){
  SDL_Quit();SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"offscreen");
  if(!SDL_Init(SDL_INIT_VIDEO))return 77;
 }
 if(!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))
  return 77;
 window=SDL_CreateWindow("Compass mesh test",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
 if(!window||!(context=SDL_GL_CreateContext(window))||
    !dm1_modern_gl_create(&gl,W,H))return 77;
#endif
 for(int mirror=0;mirror<2;mirror++){
  unsigned full=render(mirror,0),clip=render(mirror,1);
  if(full<20||!clip||clip>=full)return 4;
  if(!mirror){
   if(!render(0,0))return 5;
   memcpy(unmirrored,material,sizeof(material));
  }else{
   if(!render(1,0))return 5;
   unsigned changed=0;
   for(int i=0;i<N;i++)changed+=(unmirrored[i]==13)!=(material[i]==13);
   if(!changed)return 6;
  }
 }
#ifdef DM1_COMPASS_RENDER_GL
 dm1_modern_gl_destroy(&gl);SDL_GL_DestroyContext(context);
 SDL_DestroyWindow(window);SDL_Quit();
#endif
 puts("PASS DM1 G533 compass, mirrored and clipped");
 return 0;
}

/* G514 chain and faceted gem, including source mirroring and clipping. */
#include "dm1_modern_item_mesh.h"
#include "dm1_modern_scene.h"
#include "dm1_modern_creature_transform.h"
#include "dm1_modern_source_occlusion.h"
#include "m11_game_view.h"
#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#ifdef DM1_AMULET_RENDER_GL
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
static uint8_t source[32*9*4],visibility[224*136*4],other[112*136*4];

static int projected_footprint(void)
{
 Dm1ModernCamera camera={0};Dm1ModernPrimitive p;
 Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,material};
 Dm1ModernTexture texture={source,32,9,128};
 M11_Dm1FloorItemHostPresentationReceipt r={0};
 camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=6.5f;
 camera.fieldOfViewRadians=1.1f;
 r.sourceZone=2500;r.graphicsId=514;r.assetWidth=32;r.assetHeight=9;
 r.destinationX=96;r.destinationY=132;
 float focal=W/(2.0f*tanf(camera.fieldOfViewRadians*0.5f));
 float floorDepth=0.5f*focal/71.0f;
 if(!dm1_modern_source_creature_from_pc34_rect(&camera,floorDepth,
       96,132,32,9,0,&texture,&p))return 0;
 p.kind=DM1_MODERN_ITEM;p.materialId=13;
 dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,2,1);
 dm1_modern_scene_init(&scene);
 if(!dm1_modern_scene_add_primitive(&scene,&p)||
    !dm1_modern_scene_render(&scene,&camera,&frame))return 0;
#ifdef DM1_AMULET_RENDER_GL
 Dm1ModernFrame gpu={W,H,NULL,NULL,NULL,NULL,gpuMaterial};
 if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 0;
#endif
 int l=W,right=-1,top=H,b=-1;
 for(int i=0;i<N;i++)if(material[i]==13){
  int x=i%W,y=i/W;
  if(x<l)l=x;if(x>right)right=x;if(y<top)top=y;if(y>b)b=y;
 }
 /* The chain lies on the floor, so its physical depth projects into
  * fewer rows than the preprojected source bitmap. */
 return l>=190&&l<=203&&right>=245&&right<=258&&
        top>=194&&top<=207&&b>=205&&b<=218;
}

static unsigned render(int mirror,int clipped,int tilt,unsigned subtype)
{
 Dm1ModernCamera camera={0};Dm1ModernPrimitive p={0};
 Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,material};
 M11_Dm1FloorItemHostPresentationReceipt r={0};
 camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=6.5f;
 camera.fieldOfViewRadians=1.1f;
 p.kind=DM1_MODERN_ITEM;p.materialId=13;
 p.x=p.previousX=7.0f;p.z=p.previousZ=6.5f;p.y=p.previousY=-0.35f;
 p.width=0.8f;p.height=0.35f;
 p.sprite=(Dm1ModernTexture){source,32,9,128};
 r.sourceZone=2500;r.graphicsId=514;r.assetWidth=32;r.assetHeight=9;r.sourceMirrored=mirror;
 r.destinationX=0;r.destinationY=33;
 dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,subtype,1);
 p.sourceItemDisplayTilt=(uint8_t)tilt;
 memset(visibility,255,sizeof(visibility));memset(other,255,sizeof(other));
 if(clipped)dm1_modern_source_occlude(visibility,10,11,112,33,112,136,other);
 p.sourceVisibility=(Dm1ModernTexture){visibility,224,136,224*4};
 dm1_modern_scene_init(&scene);
 if(!dm1_modern_scene_add_primitive(&scene,&p)||
    !dm1_modern_scene_render(&scene,&camera,&frame))return 0;
#ifdef DM1_AMULET_RENDER_GL
 Dm1ModernFrame gpu={W,H,NULL,NULL,NULL,NULL,gpuMaterial};
 if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 0;
#endif
 unsigned count=0,diff=0;
 for(int i=0;i<N;i++){
  if(material[i]==13){
   if((clipped&&i%W>=W/2)||!isfinite(depth[i])||!isfinite(hdr[3*i]))return 0;
   count++;
  }
#ifdef DM1_AMULET_RENDER_GL
  if(clipped&&i%W>=W/2&&gpuMaterial[i]==13)return 0;
  diff+=(material[i]==13)!=(gpuMaterial[i]==13);
#endif
 }
 return diff>count/10+16?0:count;
}

int main(void)
{
 const DM1ModernItemImport *a=dm1_modern_item_import_checked(THING_TYPE_JUNK,2);
 if(!a||a->materialCount!=2||dm1_item_sprite_index(THING_TYPE_JUNK,2)!=514)return 1;
 unsigned slots=0;
 for(unsigned i=0;i<a->rest->vertexCount;i++){
  const DM1ModernCreatureVertex *v=&a->rest->vertices[i];
  if(fabsf(v->nx*v->nx+v->ny*v->ny+v->nz*v->nz-1)>0.001f)return 2;
  slots|=1u<<v->material;
 }
 if(slots!=3)return 3;
#ifdef DM1_AMULET_RENDER_GL
 SDL_Window *window;SDL_GLContext context;
 if(!SDL_Init(SDL_INIT_VIDEO)){
  SDL_Quit();SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"offscreen");
  if(!SDL_Init(SDL_INIT_VIDEO))return 77;
 }
 if(!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))
  return 77;
 window=SDL_CreateWindow("Amulet mesh test",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
 if(!window||!(context=SDL_GL_CreateContext(window))||
    !dm1_modern_gl_create(&gl,W,H))return 77;
#endif
 for(int mirror=0;mirror<2;mirror++){
  unsigned full=render(mirror,0,0,2),clip=render(mirror,1,0,2);
  if(full<20||!clip||clip>=full)return 4;
  for(unsigned sub=37;sub<=38;sub++){
   if(render(mirror,0,0,sub)!=full||render(mirror,1,0,sub)!=clip)return 12;
  }
  if(!mirror){
   if(!render(0,0,0,2))return 5;
   memcpy(unmirrored,material,sizeof(material));
  }else{
   if(!render(1,0,0,2))return 5;
   unsigned changed=0;
   for(int i=0;i<N;i++)changed+=(unmirrored[i]==13)!=(material[i]==13);
   if(!changed)return 6;
  }
 }
 if(render(0,0,0,3)!=render(0,0,0,2))return 11;
 if(!projected_footprint())return 9;
 if(render(0,0,1,2)<20)return 10;
#ifdef DM1_AMULET_RENDER_GL
 dm1_modern_gl_destroy(&gl);SDL_GL_DestroyContext(context);
 SDL_DestroyWindow(window);SDL_Quit();
#endif
 puts("PASS DM1 G514 amulet, mirrored and clipped");
 return 0;
}

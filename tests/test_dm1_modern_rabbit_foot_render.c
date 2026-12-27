/* G572 map 2 D1C at 21/32 scale. Verify coverage and source ownership. */
#include "dm1_modern_item_mesh.h"
#include "dm1_modern_scene.h"
#include "dm1_modern_contact_footprint.h"
#include "m11_game_view.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#ifdef DM1_FOOT_RENDER_GL
#include "dm1_modern_gl.h"
#include <SDL3/SDL.h>
static Dm1ModernGl gl;
static uint16_t gpuMaterial[896*544];
#endif
enum { W=896,H=544,N=W*H };
static Dm1ModernScene scene;
static float hdr[N*3],depth[N],normal[N*3],velocity[N*2];
static uint16_t material[N];
static uint8_t source[10*4*4],visibility[224*136*4];

static unsigned render(int mirror,int clipped)
{
 Dm1ModernCamera camera={0};Dm1ModernPrimitive p;
 Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,material};
 Dm1ModernTexture texture={source,10,4,40};
 M11_Dm1FloorItemHostPresentationReceipt r={0};
 camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=6.5f;
 camera.fieldOfViewRadians=1.1f;
 r.sourceZone=2500;r.sourceZoneRow=8;r.graphicsId=572;r.assetWidth=16;r.assetHeight=7;
 r.destinationX=79;r.destinationY=127;r.sourceMirrored=mirror;
 if(!dm1_modern_source_creature_from_pc34_rect(&camera,1.0f,
       79,127,10,4,0,&texture,&p))return 0;
 p.kind=DM1_MODERN_ITEM;p.materialId=13;
 dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,46,1);
 float ground[4];
 if(!p.sourceItemMesh||!dm1_contact_ground_footprint(&p,&camera,ground)||
    ground[2]<=0||ground[3]<=0)return 0;
 memset(visibility,255,sizeof(visibility));
 if(clipped)for(int y=0;y<136;y++)memset(visibility+(224*y+84)*4,0,(224-84)*4);
 p.sourceVisibility=(Dm1ModernTexture){visibility,224,136,224*4};
 dm1_modern_scene_init(&scene);
 if(!dm1_modern_scene_add_primitive(&scene,&p)||
    !dm1_modern_scene_render(&scene,&camera,&frame))return 0;
#ifdef DM1_FOOT_RENDER_GL
 Dm1ModernFrame gpu={W,H,NULL,NULL,NULL,NULL,gpuMaterial};
 if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 0;
#endif
 unsigned count=0,diff=0;
 int fur=0,cord=0,fx=0,cx=0;
 for(int i=0;i<N;i++){
  int x=i%W,y=i/W;
  if(material[i]==13){
   if((clipped&&x>=336)||x<312||x>360||y<368||y>400||
      !isfinite(depth[i])||!isfinite(hdr[3*i]))return 0;
   if(hdr[3*i]>2*hdr[3*i+2]){cord++;cx+=x;}
   else {fur++;fx+=x;}
   count++;
  }
#ifdef DM1_FOOT_RENDER_GL
  if(clipped&&x>=336&&gpuMaterial[i]==13)return 0;
  diff+=(material[i]==13)!=(gpuMaterial[i]==13);
#endif
 }
 if(!clipped&&(!cord||!fur||((cx*fur<fx*cord)!=mirror)))return 0;
 return diff>count/10+8?0:count;
}

int main(void)
{
#ifdef DM1_FOOT_RENDER_GL
 if(!SDL_Init(SDL_INIT_VIDEO)){
  SDL_Quit();SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"offscreen");
  if(!SDL_Init(SDL_INIT_VIDEO))return 77;
 }
 if(!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))return 77;
 SDL_Window *window=SDL_CreateWindow("Rabbit Foot",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
 SDL_GLContext context=window?SDL_GL_CreateContext(window):NULL;
 if(!context||!dm1_modern_gl_create(&gl,W,H))return 77;
#endif
 for(int mirror=0;mirror<=1;mirror++){
  unsigned full=render(mirror,0),clip=render(mirror,1);
  printf("G572 mirrored=%d full=%u clipped=%u\n",mirror,full,clip);
  if(full<40||!clip||clip>=full)return 1;
 }
#ifdef DM1_FOOT_RENDER_GL
 dm1_modern_gl_destroy(&gl);SDL_GL_DestroyContext(context);
 SDL_DestroyWindow(window);SDL_Quit();
#endif
 return 0;
}

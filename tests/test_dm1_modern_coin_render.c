/* G503/G582 volume, source ownership and later-writer clipping on CPU and GL. */
#include "dm1_modern_item_mesh.h"
#include "m11_game_view.h"
#include "dm1_modern_scene.h"
#include "dm1_modern_source_occlusion.h"
#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#ifdef DM1_COIN_RENDER_GL
#include "dm1_modern_gl.h"
#include <SDL3/SDL.h>
static Dm1ModernGl gl;
static uint16_t gpuMaterial[448*272];
/* Hosted macOS spends minutes here. Separate the set-up from each frame. */
static int timed_render(const Dm1ModernScene *drawn,const Dm1ModernCamera *camera,
                        Dm1ModernFrame *frame)
{
 static unsigned number;
 Uint64 start=SDL_GetTicks();
 int ok=dm1_modern_gl_render(&gl,drawn,camera,frame);
 printf("GL timing coin frame %u: %llu ms\n",++number,
        (unsigned long long)(SDL_GetTicks()-start));
 return ok;
}
#endif
enum { W=448,H=272,N=W*H };
static Dm1ModernScene scene;
static float hdr[N*3],depth[N],normal[N*3],velocity[N*2];
static uint16_t material[N];
static uint8_t source[10*4*4],visibility[224*136*4],other[112*136*4];

static int projected_footprint(unsigned subtype)
{
 Dm1ModernCamera camera={0};Dm1ModernPrimitive p;
 Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,material};
 int width=subtype==7?9:10;
 Dm1ModernTexture texture={source,width,4,width*4};
 struct M11_Dm1FloorItemHostPresentationReceipt receipt={0};
 camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=6.5f;
 camera.fieldOfViewRadians=1.1f;
 receipt.graphicsId=subtype==7?582:503;receipt.assetWidth=width;receipt.assetHeight=4;
 receipt.destinationX=107;receipt.destinationY=136;
 float floorDepth=0.5f*(W/(2.0f*tanf(camera.fieldOfViewRadians*0.5f)))/74.0f;
 if(!dm1_modern_source_creature_from_pc34_rect(&camera,floorDepth,107,136,
                                               width,4,0,&texture,&p))return 0;
 p.kind=DM1_MODERN_ITEM;p.materialId=13;
 dm1_modern_bind_floor_mesh(&p,&receipt,THING_TYPE_JUNK,subtype,0);
 dm1_modern_scene_init(&scene);
 if(!dm1_modern_scene_add_primitive(&scene,&p)||
    !dm1_modern_scene_render(&scene,&camera,&frame))return 0;
#ifdef DM1_COIN_RENDER_GL
 Dm1ModernFrame gpu={W,H,NULL,NULL,NULL,NULL,gpuMaterial};
 if(!timed_render(&scene,&camera,&gpu))return 0;
#endif
 int left=W,right=-1,top=H,bottom=-1;
 for(int i=0;i<N;i++)if(material[i]==13){
  int x=i%W,y=i/W;
  if(x<left)left=x;
  if(x>right)right=x;
  if(y<top)top=y;
  if(y>bottom)bottom=y;
 }
 /* The horizontal solid should remain near the source's 20x8 raster
  * rectangle, excluding the transparent and shadow columns. */
 return left>=214&&left<=218&&right>=229&&right<=233&&
        top>=203&&top<=210&&bottom>=209&&bottom<=216;
}

static unsigned render(int occlude,unsigned subtype){
 Dm1ModernCamera camera={0};Dm1ModernPrimitive p={0};
 Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,material};
 camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=6.5f;
 camera.fieldOfViewRadians=1.1f;
 p.kind=DM1_MODERN_ITEM;p.materialId=13;
 p.sourceItemMesh=1;p.sourceItemType=THING_TYPE_JUNK;p.sourceItemSubtype=subtype;p.sourceItemFacing=3;
 p.x=p.previousX=7.0f;p.z=p.previousZ=6.5f;p.y=p.previousY=-0.35f;
 p.width=0.8f;p.height=0.18f;p.sourceMaskX=0;p.sourceMaskY=33;
 /* Geometry owns its silhouette even when source alpha is empty. */
 p.sprite=(Dm1ModernTexture){source,10,4,10*4};
 memset(visibility,255,sizeof(visibility));memset(other,255,sizeof(other));
 if(occlude)dm1_modern_source_occlude(visibility,10,11,112,33,112,136,other);
 dm1_modern_source_occlude(visibility,10,9,0,33,112,136,other);
 p.sourceVisibility=(Dm1ModernTexture){visibility,224,136,224*4};
 dm1_modern_scene_init(&scene);
 if(!dm1_modern_scene_add_primitive(&scene,&p)||
    !dm1_modern_scene_render(&scene,&camera,&frame))return 0;
#ifdef DM1_COIN_RENDER_GL
 Dm1ModernFrame gpu={W,H,NULL,NULL,NULL,NULL,gpuMaterial};
 if(!timed_render(&scene,&camera,&gpu))return 0;
#endif
 unsigned count=0,diff=0;
 for(int i=0;i<N;i++){
  if(material[i]==13){
   if((occlude&&i%W>=W/2)||!isfinite(depth[i])||!isfinite(hdr[3*i]))return 0;
   ++count;
  }
#ifdef DM1_COIN_RENDER_GL
  if(occlude&&i%W>=W/2&&gpuMaterial[i]==13)return 0;
  diff+=(material[i]==13)!=(gpuMaterial[i]==13);
#endif
 }
 if(diff>count/10+16)return 0;
 return count;
}

int main(void){
 const DM1ModernItemImport *asset=dm1_modern_item_import_checked(THING_TYPE_JUNK,6);
 if(!asset||dm1_modern_item_import(THING_TYPE_JUNK,255)||
    dm1_item_sprite_index(THING_TYPE_JUNK,6)!=503||asset->materialCount!=3)return 1;
 unsigned slots=0;
 for(unsigned i=0;i<asset->rest->vertexCount;i++){
  const DM1ModernCreatureVertex *v=&asset->rest->vertices[i];
  float len=v->nx*v->nx+v->ny*v->ny+v->nz*v->nz;
  if(fabsf(len-1.0f)>0.001f)return 2;
  slots|=1u<<v->material;
 }
 if(slots!=7)return 3;
#ifdef DM1_COIN_RENDER_GL
 SDL_Window *window;SDL_GLContext context;
 if(!SDL_Init(SDL_INIT_VIDEO)){
  SDL_Quit();SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"offscreen");
  if(!SDL_Init(SDL_INIT_VIDEO))return 77;
 }
 if(!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))
  return 77;
 window=SDL_CreateWindow("Coin mesh test",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
 Uint64 start=SDL_GetTicks();
 if(!window||!(context=SDL_GL_CreateContext(window))||
    !dm1_modern_gl_create(&gl,W,H))return 77;
 printf("GL timing coin set-up: %llu ms\n",(unsigned long long)(SDL_GetTicks()-start));
#endif
 unsigned full=render(0,6),clipped=render(1,6);
 if(render(0,8)!=full||render(1,8)!=clipped||
    render(0,7)!=full||render(1,7)!=clipped)return 5;
 if(full<20||!clipped||clipped>=full)return 4;
 if(!projected_footprint(6)||!projected_footprint(7))return 6;
#ifdef DM1_COIN_RENDER_GL
 dm1_modern_gl_destroy(&gl);SDL_GL_DestroyContext(context);
 SDL_DestroyWindow(window);SDL_Quit();
#endif
 printf("PASS DM1 G503/G582 coins: %u visible, %u clipped pixels\n",full,clipped);
 return 0;
}

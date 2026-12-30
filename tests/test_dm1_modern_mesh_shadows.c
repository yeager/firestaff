#include "dm1_modern_gl.h"
#include "dm1_modern_item_mesh.h"

#include <SDL3/SDL.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { W=448,H=272,N=W*H };
static float hdr[2][3*N],depth[2][N],normal[2][3*N],velocity[2][2*N];
static uint16_t ids[2][N];
static uint8_t mask[N];
static Dm1ModernGl gl;
static Dm1ModernScene scene;
static Dm1ModernCamera camera;

static void draw(int enabled){
 Dm1ModernFrame frame={W,H,hdr[enabled],depth[enabled],normal[enabled],
                       velocity[enabled],ids[enabled]};
 dm1_modern_gl_set_mesh_shadows(&gl,enabled);
 assert(dm1_modern_gl_render(&gl,&scene,&camera,&frame));
}

static int shadow_pixels(double *center){
 double sumX=0,total=0;
 int changed=0;
 draw(0);draw(1);
 assert(!memcmp(depth[0],depth[1],sizeof(depth[0])));
 assert(!memcmp(ids[0],ids[1],sizeof(ids[0])));
 assert(!memcmp(normal[0],normal[1],sizeof(normal[0])));
 assert(!memcmp(velocity[0],velocity[1],sizeof(velocity[0])));
 for(int i=0;i<N;i++){
  float delta=hdr[0][i*3]-hdr[1][i*3];
  assert(isfinite(delta)&&delta>=0);
  if(ids[0][i]==6||ids[0][i]==13)assert(delta==0);
  if(delta>0.00001f){
   changed++;
   sumX+=(i%W)*delta;
   total+=delta;
  }
 }
 if(center)*center=total>0?sumX/total:0;
 return changed;
}

int main(void){
 SDL_Window *window;
 SDL_GLContext context;
 Dm1ModernPrimitive creature={0};
 double left,right;
 if(!SDL_Init(SDL_INIT_VIDEO)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
    !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE))return 77;
 window=SDL_CreateWindow("DM1 mesh shadow test",W,H,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
 if(!window||!(context=SDL_GL_CreateContext(window)))return 77;
 assert(dm1_modern_gl_create(&gl,W,H));
 dm1_modern_scene_init(&scene);
 for(int z=3;z<9;z++)assert(dm1_modern_scene_set_cell(&scene,8,z,1,0));
 camera.x=camera.previousX=5.5f;
 camera.z=camera.previousZ=5.5f;
 camera.fieldOfViewRadians=1.1f;
 scene.pointLightPosition[0]=5.7f;
 scene.pointLightPosition[1]=0.22f;
 scene.pointLightPosition[2]=5.0f;
 scene.pointLightColor[0]=1.0f;
 scene.pointLightColor[1]=0.75f;
 scene.pointLightColor[2]=0.4f;
 scene.pointLightIntensity=6.0f;
 scene.pointLightRadius=5.0f;
 scene.pointLightPhysical=1;
 scene.pointShadowSoftnessRadians=0.035f;
 memset(mask,255,sizeof(mask));
 creature.kind=DM1_MODERN_CREATURE;creature.materialId=6;
 creature.sourceCreatureType=10;creature.sourceCreatureMesh=1;
 creature.sourceCreatureFacing=3;creature.sourceMaskY=33;
 creature.sprite=(Dm1ModernTexture){mask,224,136,224*4};
 creature.sourceVisibility=(Dm1ModernTexture){mask,224,136,224*4};
 creature.x=creature.previousX=7.0f;
 creature.z=creature.previousZ=5.5f;
 creature.width=0.75f;creature.height=0.9f;
 assert(dm1_modern_scene_add_primitive(&scene,&creature));
 int count=shadow_pixels(&right);
 assert(count>100);
 scene.pointLightPosition[2]=6.0f;
 assert(shadow_pixels(&left)>100&&right>left+10.0);
 printf("Mesh shadows: %d changed pixels, projected centers %.1f and %.1f\n",count,left,right);
 /* Test a downward-facing cube lookup and a moving caster. */
 scene.pointLightPosition[0]=7.0f;scene.pointLightPosition[1]=0.48f;
 scene.pointLightPosition[2]=5.5f;
 scene.primitives[0].height=0.4f;
 scene.primitives[0].z=5.35f;
 assert(shadow_pixels(&left)>10);
 scene.primitives[0].z=5.65f;
 assert(shadow_pixels(&right)>10&&right>left+10.0);
 /* A low light casts upward. A mesh floor item uses its own posed stream. */
 scene.pointLightPosition[1]=-0.48f;
 assert(shadow_pixels(NULL)>10);
 scene.pointLightPosition[1]=0.22f;
 scene.pointLightPosition[0]=5.7f;
 scene.pointLightPosition[2]=5.0f;
 scene.primitives[0].kind=DM1_MODERN_ITEM;
 scene.primitives[0].materialId=13;
 scene.primitives[0].sourceCreatureMesh=0;
 scene.primitives[0].sourceItemMesh=1;
 scene.primitives[0].sourceItemType=THING_TYPE_CONTAINER;
 scene.primitives[0].sourceItemFacing=3;
 scene.primitives[0].y=-0.3f;
 assert(dm1_modern_gl_set_supersampling(&gl,2));
 assert(shadow_pixels(NULL)>10);
 /* An item drawn above the floor must still darken the floor along its
  * lower edge, not a detached patch closer to the viewer. */
 scene.pointLightPosition[0]=5.6f;scene.pointLightPosition[1]=0.15f;
 scene.pointLightPosition[2]=5.5f;
 scene.primitives[0].width=0.3f;scene.primitives[0].height=0.2f;
 scene.primitives[0].y=-0.2f;
 assert(shadow_pixels(NULL)>10);
 {
  int itemLow=0,shadowLow=0;
  for(int i=0;i<N;i++){
   if(ids[0][i]==13&&i/W>itemLow)itemLow=i/W;
   if(hdr[0][i*3]-hdr[1][i*3]>0.00001f&&i/W>shadowLow)shadowLow=i/W;
  }
  printf("Raised item: lower edge %d, shadow edge %d\n",itemLow,shadowLow);
  assert(itemLow>0&&shadowLow<=itemLow+4);
 }
 scene.pointLightIntensity=0;
 assert(shadow_pixels(NULL)==0);
 scene.pointLightIntensity=6.0f;
 scene.primitiveCount=0;
 assert(shadow_pixels(NULL)==0);
 /* Billboard rectangles cannot cast an opaque rectangular shadow. */
 creature.sourceCreatureMesh=0;
 assert(dm1_modern_scene_add_primitive(&scene,&creature));
 assert(shadow_pixels(NULL)==0);
 dm1_modern_gl_destroy(&gl);
 SDL_GL_DestroyContext(context);SDL_DestroyWindow(window);SDL_Quit();
 return 0;
}

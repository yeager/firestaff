/* G572 map 2 and G577 map 9 D1C at 21/32 scale. Verify coverage and source ownership. */
#include "dm1_modern_item_mesh.h"
#include "dm1_modern_scene.h"
#include "dm1_modern_contact_footprint.h"
#include "m11_game_view.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#ifdef DM1_FOOT_RENDER_GL
#include "dm1_modern_gl_test_host.h"
static Dm1ModernGl gl;
static uint16_t gpuMaterial[896*544];
static float gpuHdr[896*544*3],gpuDepth[896*544];
#endif
enum { W=896,H=544,N=W*H };
static Dm1ModernScene scene;
static float hdr[N*3],depth[N],normal[N*3],velocity[N*2];
static uint16_t material[N];
static uint8_t source[11*6*4],visibility[224*136*4];

/* G577 has a pale blue glass in a grey rim and an ivory handle. */
static int lens_colors(const float *rgb,const uint16_t *ids)
{
 unsigned cold=0,warm=0;
 for(int i=0;i<N;i++)if(ids[i]==13){
  const float *c=rgb+3*i;
  if(c[2]>1.15f*c[0])cold++;
  if(c[0]>1.15f*c[2])warm++;
 }
 if(cold>=50&&warm>=12)return 1;
 fprintf(stderr,"G577 cold=%u warm=%u\n",cold,warm);
 return 0;
}

/* PC34 G572 has yellow metal at the upper end of a white paw. */
static int foot_colors(const float *rgb,const uint16_t *ids)
{
 unsigned gold=0,fur=0;
 for(int i=0;i<N;i++)if(ids[i]==13){
  const float *c=rgb+3*i;
  if(c[0]>0.03f&&c[1]>0.6f*c[0]&&c[1]>2.0f*c[2])gold++;
  if(c[0]>0.035f&&c[1]>0.75f*c[0]&&c[2]>0.7f*c[0])fur++;
 }
 if(gold>=12&&fur>=40)return 1;
 fprintf(stderr,"G572 gold=%u fur=%u\n",gold,fur);
 return 0;
}

static unsigned render(int mirror,int clipped,int lens)
{
 Dm1ModernCamera camera={0};Dm1ModernPrimitive p;
 Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,material};
 int width=lens?11:10,height=lens?6:4,cut=lens?142:84;
 Dm1ModernTexture texture={source,width,height,width*4};
 M11_Dm1FloorItemHostPresentationReceipt r={0};
 camera.x=camera.previousX=5.5f;camera.z=camera.previousZ=6.5f;
 camera.fieldOfViewRadians=1.1f;
 r.sourceZone=2500;r.sourceZoneRow=8;r.graphicsId=lens?577:572;
 r.assetWidth=lens?17:16;r.assetHeight=lens?9:7;
 r.destinationW=width;r.destinationH=height;
 r.destinationX=lens?136:79;r.destinationY=lens?125:127;r.sourceMirrored=mirror;
 if(!dm1_modern_source_creature_from_pc34_rect(&camera,1.0f,
       r.destinationX,r.destinationY,width,height,0,&texture,&p))return 0;
 p.kind=DM1_MODERN_ITEM;p.materialId=13;
 dm1_modern_bind_floor_mesh(&p,&r,THING_TYPE_JUNK,lens?50:46,1);
 float ground[4];
 if(!p.sourceItemMesh||!dm1_contact_ground_footprint(&p,&camera,ground)||
    ground[2]<=0||ground[3]<=0)return 0;
 memset(visibility,255,sizeof(visibility));
 if(clipped)for(int y=0;y<136;y++)memset(visibility+(224*y+cut)*4,0,(224-cut)*4);
 p.sourceVisibility=(Dm1ModernTexture){visibility,224,136,224*4};
 dm1_modern_scene_init(&scene);
 if(!dm1_modern_scene_add_primitive(&scene,&p)||
    !dm1_modern_scene_render(&scene,&camera,&frame))return 0;
#ifdef DM1_FOOT_RENDER_GL
 Dm1ModernFrame gpu={W,H,gpuHdr,gpuDepth,NULL,NULL,gpuMaterial};
 if(!dm1_modern_gl_render(&gl,&scene,&camera,&gpu))return 0;
 if(!clipped&&!(lens?lens_colors(gpuHdr,gpuMaterial):foot_colors(gpuHdr,gpuMaterial)))return 0;
#endif
 if(!clipped&&!(lens?lens_colors(hdr,material):foot_colors(hdr,material)))return 0;
 unsigned count=0,diff=0;
 int base=0,accent=0,baseX=0,accentX=0;
 for(int i=0;i<N;i++){
  int x=i%W,y=i/W;
  if(material[i]==13){
   if((clipped&&x>=cut*4)||x<cut*4-32||x>cut*4+32||y<356||y>400||
      !isfinite(depth[i])||!isfinite(hdr[3*i])){
    fprintf(stderr,"G%d at %d,%d\n",lens?577:572,x,y);return 0;}
   if(lens?hdr[3*i+2]>1.15f*hdr[3*i]:hdr[3*i]>2*hdr[3*i+2]){accent++;accentX+=x;}
   else {base++;baseX+=x;}
   count++;
  }
#ifdef DM1_FOOT_RENDER_GL
  if(clipped&&x>=cut*4&&gpuMaterial[i]==13)return 0;
  diff+=(material[i]==13)!=(gpuMaterial[i]==13);
#endif
 }
 if(!clipped&&(!accent||!base||((accentX*base<baseX*accent)!=mirror)))return 0;
 return diff>count/10+8?0:count;
}

int main(void)
{
#ifdef DM1_FOOT_RENDER_GL
 if(!dm1_modern_gl_test_open(&gl,"Rabbit Foot and Magnifier",W,H))return 77;
#endif
 for(int lens=0;lens<=1;lens++)for(int mirror=0;mirror<=1;mirror++){
  unsigned full=render(mirror,0,lens),clip=render(mirror,1,lens);
  printf("G%d mirrored=%d full=%u clipped=%u\n",lens?577:572,mirror,full,clip);
  if(full<40||!clip||clip>=full)return 1;
 }
#ifdef DM1_FOOT_RENDER_GL
 dm1_modern_gl_test_close(&gl);
#endif
 return 0;
}

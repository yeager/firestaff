#include "dm1_modern_scene.h"
#include "dm1_modern_dof.h"
#include "dm1_modern_skin_detail.h"
#include "dm1_modern_caban.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if(!(x)) { fprintf(stderr,"FAIL %s:%d: %s\n", \
    __FILE__,__LINE__,#x);return 1; } } while(0)

int main(void){
 enum { W=7,H=7,N=W*H };
 float hdr[N*3]={0},depth[N]={0},normal[N*3]={0};
 float velocity[N*2]={0},scratch[N*3];
 uint16_t ids[N]={0};
 Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,ids};
 Dm1ModernPostFx post={0};
 int x,y;
 post.bloomStrength=0.12f;post.bloomThreshold=1.0f;
 for(y=0;y<H;y++)for(x=0;x<W;x++)depth[y*W+x]=1.0f;
 for(x=0;x<3;x++)hdr[(3*W+3)*3+x]=4.0f;
 CHECK(dm1_modern_postprocess(&frame,scratch,&post));
 CHECK(hdr[(3*W+3)*3]==4.0f);
 CHECK(fabsf(hdr[(3*W+2)*3]-0.12f)<0.00001f);
 CHECK(hdr[(2*W+2)*3]==0.0f);
 memset(hdr,0,sizeof(hdr));
 for(x=0;x<3;x++)hdr[(3*W+3)*3+x]=4.0f;
 post.gaussianBloom=1;
 CHECK(dm1_modern_postprocess(&frame,scratch,&post));
 CHECK(fabsf(hdr[(3*W+3)*3]-4.12f)<0.00001f);
 CHECK(fabsf(hdr[(3*W+2)*3]-0.06f)<0.00001f);
 CHECK(fabsf(hdr[(2*W+2)*3]-0.03f)<0.00001f);
 {
  float added=0.0f;
  for(x=0;x<N;x++)added+=hdr[x*3];
  CHECK(fabsf(added-4.48f)<0.0001f);
 }
 /* The focus plane and nearer objects stay sharp. Far highlights spread,
  * and a foreground sample cannot bleed into a background pixel. */
 memset(hdr,0,sizeof(hdr));memset(&post,0,sizeof(post));
 for(x=0;x<N;x++)depth[x]=4.0f;
 depth[3*W+3]=1.0f;
 for(x=0;x<3;x++)hdr[(3*W+3)*3+x]=4.0f;
 post.dofFocusDistance=1.0f;post.dofAperture=128.0f;
 CHECK(dm1_modern_postprocess(&frame,scratch,&post));
 CHECK(hdr[(3*W+3)*3]==4.0f);
 CHECK(hdr[(3*W+2)*3]==0.0f);
 depth[3*W+3]=4.0f;
 CHECK(dm1_modern_postprocess(&frame,scratch,&post));
 CHECK(hdr[(3*W+3)*3]<4.0f&&hdr[(2*W+2)*3]>0.0f);
 /* Defocus cannot mix separately composed material owners at equal depth. */
 memset(hdr,0,sizeof(hdr));
 for(x=0;x<3;x++)hdr[(3*W+3)*3+x]=4.0f;
 ids[3*W+3]=1;
 CHECK(dm1_modern_postprocess(&frame,scratch,&post));
 CHECK(hdr[(3*W+3)*3]==4.0f&&hdr[(2*W+2)*3]==0.0f);
 ids[3*W+3]=0;
 CHECK(dm1_modern_dof_radius(0.5f,1.0f,3.0f,448)==0.0f);
 CHECK(dm1_modern_dof_radius(100.0f,1.0f,100.0f,448)==12.0f);
 {
  float pigment,rough,dx,dy,p2,r2,x2,y2;
  dm1_caban_sample(0.137f,0.293f,&pigment,&rough,&dx,&dy);
  dm1_caban_sample(0.262f,0.543f,&p2,&r2,&x2,&y2);
  CHECK(pigment>0.0f&&pigment<1.0f&&rough>0.60f&&rough<1.0f);
  CHECK(fabsf(pigment-p2)<0.0001f&&fabsf(rough-r2)<0.0001f);
  CHECK(fabsf(dx-x2)<0.0001f&&fabsf(dy-y2)<0.0001f);
  for(unsigned i=0;i<DM1_CABAN_SIDE*DM1_CABAN_SIDE;i++){
   uint32_t sample=dm1_caban_tile[i];
   CHECK((sample>>24)>150u && (sample&255u)>80u && (sample&255u)<175u);
   CHECK(((sample>>8)&255u)>80u && ((sample>>8)&255u)<175u);
  }
  CHECK(dm1_wool_elbow_folds(0.0f,1.38f,&dx,&dy)<0.0001f);
  float center=1.38f+0.07f*cosf(4.71238898f+0.6f)+0.05f;
  float fold=dm1_wool_elbow_folds(0.25f,center,&dx,&dy);
  CHECK(fold>0.1f&&isfinite(dx)&&isfinite(dy));
  CHECK(fabsf(fold-dm1_wool_elbow_folds(1.25f,center,&x2,&y2))<0.0001f);
 }
 {
  float dx,dy,variation=dm1_modern_skin_detail(0.35f,0.61f,&dx,&dy);
  CHECK(isfinite(variation)&&fabsf(variation)<=0.81f&&fabsf(dx)<=0.101f&&fabsf(dy)<=0.101f);
  CHECK(dm1_modern_vexirk_skin(14,4055,84,2));
  CHECK(dm1_modern_vexirk_skin(14,4055,1175,2));
  CHECK(dm1_modern_vexirk_skin(14,4055,2779,1));
  CHECK(dm1_modern_vexirk_skin(14,4055,3464,1));
  CHECK(!dm1_modern_vexirk_skin(14,4055,3465,0));
  CHECK(!dm1_modern_vexirk_skin(14,4055,83,3));
  CHECK(!dm1_modern_vexirk_skin(14,4055,3545,2));
  CHECK(!dm1_modern_vexirk_skin(14,3143,84,2));
  CHECK(!dm1_modern_vexirk_skin(16,4055,84,2));
 }
 {
  static Dm1ModernScene scene;
  Dm1ModernCamera camera={.x=0.5f,.z=0.5f,.fieldOfViewRadians=1.10f};
  Dm1ModernPostFx fx={0};
  scene.primitiveCount=3;
  scene.primitives[0]=(Dm1ModernPrimitive){.kind=DM1_MODERN_CREATURE,.x=4,.z=3};
  scene.primitives[1]=(Dm1ModernPrimitive){.kind=DM1_MODERN_CREATURE,.x=5.5f,.z=0.5f};
  scene.primitives[2]=(Dm1ModernPrimitive){.kind=DM1_MODERN_ITEM,.x=1,.z=0};
  dm1_modern_dof_configure(&fx,&scene,&camera,NULL);
  CHECK(fx.dofFocusDistance==5.0f&&fx.dofAperture>0.0f);
  scene.solid[0][3]=1;
  dm1_modern_dof_configure(&fx,&scene,&camera,NULL);
  CHECK(fx.dofFocusDistance==0.0f&&fx.dofAperture==0.0f);
  /* A side-on source door exposes the corridor, a front door blocks it. */
  scene.sourceClass[0][3]=4;scene.sourceDoor[0][3].present=1;
  scene.sourceDoor[0][3].rawSquare=0x08;
  dm1_modern_dof_configure(&fx,&scene,&camera,NULL);
  CHECK(fx.dofFocusDistance==5.0f);
  scene.sourceDoor[0][3].rawSquare=0;
  dm1_modern_dof_configure(&fx,&scene,&camera,NULL);
  CHECK(fx.dofFocusDistance==0.0f);
  dm1_modern_dof_configure(&fx,&scene,&camera,"0");
  CHECK(fx.dofAperture==0.0f);
  scene.primitiveCount=1;
  scene.solid[0][3]=0;
  scene.primitives[0]=(Dm1ModernPrimitive){.kind=DM1_MODERN_CREATURE,
      .x=5,.z=0,.width=2,.height=2,.sourceCreatureType=17,.sourceCreatureMesh=1,
      .sourceCreatureFacing=3};
  camera.fieldOfViewRadians=1.1f;
  {
   float eye=0.0f;
   int verified=0;
   CHECK(dm1_modern_creature_focus(&scene,&camera,&eye,&verified)&&verified);
   dm1_modern_dof_configure(&fx,&scene,&camera,NULL);
   CHECK(fx.dofFocusDistance==eye&&eye>0.1f);
   scene.primitives[0].sourceCreatureFacing=1;
   CHECK(dm1_modern_creature_focus(&scene,&camera,&eye,&verified)&&!verified);
   CHECK(eye==4.5f);
   scene.primitives[0].sourceCreatureFacing=3;
  }
  /* Vexirk's paired eyes use their posed geometry, excluding spell arcs. */
  scene.primitives[0].sourceCreatureType=14;
  {
   float eye=0.0f;
   int verified=0;
   CHECK(dm1_modern_creature_focus(&scene,&camera,&eye,&verified)&&verified);
   CHECK(eye>0.1f&&eye!=4.5f&&dm1_modern_dof_focus(&scene,&camera)==eye);
   scene.solid[0][3]=1;scene.sourceClass[0][3]=0;
   CHECK(!dm1_modern_creature_focus(&scene,&camera,&eye,&verified)&&!verified);
   CHECK(dm1_modern_dof_focus(&scene,&camera)==0.0f);
   scene.solid[0][3]=0;
   scene.primitiveCount=2;
   scene.primitives[1]=(Dm1ModernPrimitive){.kind=DM1_MODERN_CREATURE,
       .x=6,.z=0.5f,.width=1,.height=1};
   scene.primitives[0].z=2.5f;
   CHECK(dm1_modern_creature_focus(&scene,&camera,&eye,&verified)&&!verified);
   CHECK(eye==5.5f&&dm1_modern_dof_focus(&scene,&camera)==5.5f);
  }
  scene.primitiveCount=1;
  for(int type=16;type<=26;type++){
   if(type==17||type==22||type==23||type==25||type==26){
    scene.primitives[0].sourceCreatureType=type;
    float eye=0.0f;int verified=0;
    CHECK(dm1_modern_creature_focus(&scene,&camera,&eye,&verified)&&verified);
    CHECK(eye>0.1f&&dm1_modern_dof_focus(&scene,&camera)==eye);
   }
  }
  scene.primitives[0].sourceCreatureType=16;
  {
   float eye=0.0f;int verified=0;
   CHECK(dm1_modern_creature_focus(&scene,&camera,&eye,&verified)&&verified);
  }

  /* A source-projected creature may place its visible feet on a
   * more distant floor plane than its mesh depth. */
  static const uint8_t sprite[4]={255,255,255,255};
  scene.solid[0][3]=0;scene.primitiveCount=1;
  scene.primitives[0]=(Dm1ModernPrimitive){.kind=DM1_MODERN_CREATURE,
      .x=1.5f,.z=0.5f,.y=-0.01f,.height=0.45f,.sourceCreatureMesh=1,
      .sprite={.rgba8=sprite}};
  CHECK(fabsf(dm1_modern_dof_focus(&scene,&camera)-2.0f)<0.0001f);
  scene.primitives[0].y=-0.5f;
  CHECK(dm1_modern_dof_focus(&scene,&camera)==1.0f);
  scene.primitives[0].y=0.224f;
  CHECK(dm1_modern_dof_focus(&scene,&camera)==2.0f);
  scene.primitives[0].sourceCreatureMesh=0;
  CHECK(dm1_modern_dof_focus(&scene,&camera)==1.0f);
  Dm1ModernFocusHistory history={0};
  fx.dofAperture=3.0f;fx.dofFocusDistance=2.0f;
  dm1_modern_dof_smooth_focus(&fx,&history,100,1);
  CHECK(fx.dofFocusDistance==2.0f);
  fx.dofFocusDistance=5.0f;
  dm1_modern_dof_smooth_focus(&fx,&history,200,0);
  CHECK(fx.dofFocusDistance>2.0f&&fx.dofFocusDistance<5.0f);
  fx.dofFocusDistance=8.0f;
  dm1_modern_dof_smooth_focus(&fx,&history,201,1);
  CHECK(fx.dofFocusDistance==8.0f);
 }
 return 0;
}

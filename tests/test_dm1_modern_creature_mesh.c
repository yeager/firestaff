#include "dm1_modern_creature_mesh.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
static DM1ModernCreatureMesh a,b;
/* Compare directions instead of absolute coordinates. Height normalization
 * and the forward lunge can vary with the body pose. */
static float pitch_change(unsigned from,unsigned to){
 const DM1ModernCreatureVertex *p=a.vertices+from,*q=a.vertices+to;
 const DM1ModernCreatureVertex *r=b.vertices+from,*s=b.vertices+to;
 float y=q->y-p->y,z=q->z-p->z,v=s->y-r->y,w=s->z-r->z;
 return atan2f(y*w-z*v,y*v+z*w)*57.2957795f;
}

int main(void){
 CHECK(!dm1_modern_creature_name(-1)&&!dm1_modern_creature_name(27));
 CHECK(!dm1_modern_creature_mesh_build(-1,0,&a)&&!a.vertexCount&&!a.indexCount);
 CHECK(!dm1_modern_creature_mesh_build(27,0,&a));
 CHECK(!dm1_modern_creature_mesh_build(0,NAN,&a));
 CHECK(!dm1_modern_creature_mesh_build_pose(0,0,NAN,&a));
 CHECK(!a.vertexCount&&!a.indexCount);
 /* G585, G601, G610, G614, G620, G624, G632, G636, G644, G654, G658 and G662 look right before mirroring.
  * Each derived depth must agree with the source profile and mirror. */
 for(int camera=0;camera<4;camera++)for(int dir=0;dir<4;dir++){
  int relative=(dir+4-camera)&3;
  for(int t=0;t<25;t++)if(t!=0&&t!=2&&t!=3&&t!=5&&t!=9&&t!=10&&t!=12&&t!=13&&t!=15&&t!=16&&t!=18&&t!=21&&t!=22&&t!=23)
   CHECK(dm1_modern_creature_draw_facing(t,dir,camera,0,658,0)==dir);
  /* The selected Giggler image can lag ACTIVE during a turn. */
  static const int giggler[3][3]={{590,775,774},{591,777,776},{592,779,778}};
  for(int pose=0;pose<3;pose++)for(int depth=0;depth<3;depth++){
   int id=giggler[pose][depth];
   CHECK(dm1_modern_creature_draw_facing(2,dir,camera,depth,id,0)==((camera+2-pose)&3));
   CHECK(dm1_modern_creature_draw_facing(2,dir,camera,depth,id,1)==(pose==1?((camera+3)&3):-1));
   CHECK(dm1_modern_creature_draw_facing(2,dir,camera,(depth+1)%3,id,0)<0);
  }
  /* G594/G595 show the iris even as a group moves away. */
  static const int eyes[2][3]={{594,781,780},{595,783,782}};
  for(int hit=0;hit<2;hit++)for(int depth=0;depth<3;depth++){
   int graphic=eyes[hit][depth];
   CHECK(dm1_modern_wizard_eye_pose(depth,graphic)==hit);
   CHECK(dm1_modern_creature_draw_facing(3,dir,camera,depth,graphic,0)==((camera+2)&3));
   CHECK(dm1_modern_creature_draw_facing(3,dir,camera,depth,graphic,1)==((camera+2)&3));
   CHECK(dm1_modern_creature_draw_facing(3,dir,camera,(depth+1)%3,graphic,0)<0);
  }
  CHECK(dm1_modern_creature_draw_facing(3,dir,camera,0,592,0)<0);
  static const struct {int type,ids[3];} profiles[]={
   {0,{585,765,764}},{5,{601,795,794}},{9,{610,813,812}},{10,{614,821,820}},{12,{620,833,832}},{13,{624,841,840}},{15,{632,857,856}},
   {16,{636,865,864}},{18,{644,881,880}},{21,{654,901,900}},{22,{658,909,908}},{23,{662,917,916}}
  };
  for(unsigned i=0;i<sizeof(profiles)/sizeof(profiles[0]);i++){
   int type=profiles[i].type;
   const int *ids=profiles[i].ids;
   if(relative&1){
    int mirror=relative==3;
    for(int depth=0;depth<3;depth++){
     CHECK(dm1_modern_creature_draw_facing(type,dir,camera,depth,ids[depth],mirror)==dir);
     CHECK(dm1_modern_creature_draw_facing(type,dir,camera,depth,ids[depth],!mirror)<0);
     CHECK(dm1_modern_creature_draw_facing(type,dir,camera,depth,ids[(depth+1)%3],mirror)<0);
    }
   }else{
    CHECK(dm1_modern_creature_draw_facing(type,dir,camera,0,ids[0]+(relative?-1:1),0)==dir);
    CHECK(dm1_modern_creature_draw_facing(type,dir,camera,0,ids[0],0)<0);
   }
  }
 }
 for(int dir=0;dir<4;dir++)for(int camera=0;camera<4;camera++){
  CHECK(dm1_modern_creature_draw_facing(25,dir,camera,0,669,0)==((camera+2)&3));
  CHECK(dm1_modern_creature_draw_facing(26,dir,camera,0,670,0)==((camera+2)&3));
 }
 CHECK(dm1_modern_creature_draw_facing(0,3,1,0,587,0)==3);
 CHECK(dm1_modern_creature_draw_facing(10,3,2,2,822,0)==3);
 CHECK(dm1_modern_creature_draw_facing(13,3,1,0,626,0)==3);
 CHECK(dm1_modern_creature_draw_facing(15,3,1,0,634,0)==3);
 CHECK(dm1_modern_creature_draw_facing(16,3,1,0,638,0)==3);
 CHECK(dm1_modern_creature_draw_facing(18,3,1,0,646,0)==3);
 CHECK(dm1_modern_creature_draw_facing(21,3,1,0,656,0)==3);
 CHECK(dm1_modern_creature_draw_facing(22,3,1,0,660,0)==3);
 for(int t=0;t<27;t++){
  CHECK(dm1_modern_creature_name(t));
  CHECK(dm1_modern_creature_index_limit(t)==(t==5||t==9||t==12||t==13||t==14||t==16||t==18||t==24||t==25||t==26?24000u:16384u));
  CHECK(dm1_modern_creature_mesh_build(t,0.4f,&a));
  CHECK(a.vertexCount>30&&a.vertexCount<=DM1_MODERN_CREATURE_MAX_VERTICES);
  CHECK(a.indexCount>0&&a.indexCount<=dm1_modern_creature_index_limit(t)&&a.indexCount%3==0);
  const DM1ModernCreatureImport *asset=dm1_modern_creature_import(t);
  if(t==25||t==26){
   DM1ModernCreatureMaterial eyes;
   CHECK(!asset&&a.vertexCount==(t==25?4045:3931));
   CHECK(dm1_modern_creature_material(t,3,&eyes));
   for(int c=0;c<3;c++)CHECK(eyes.emissive[c]==0);
   CHECK(eyes.baseColor[0]<0.01f&&eyes.baseColor[1]<0.01f);
   CHECK((eyes.baseColor[2]>0.9f)==(t==26));
  }
  if(t==1){
   CHECK(asset&&asset->materialCount==4&&asset->surfaceCount>a.vertexCount);
   CHECK(a.vertexCount==2793&&a.indexCount==16338);
   CHECK(asset->materials[0].baseColor[1]>asset->materials[0].baseColor[0]*2);
   CHECK(asset->materials[1].baseColor[2]>0.4f);
   CHECK(asset->materials[2].emissive[0]>0.1f);
  }
  if(t==2){
   CHECK(asset&&asset->materialCount==1&&asset->surfaceCount>a.vertexCount);
   CHECK(a.vertexCount==2667&&a.indexCount==16038);
  }
  if(t==3){
   CHECK(asset&&asset->materialCount==4&&asset->surfaceCount>a.vertexCount);
   CHECK(a.vertexCount==2786&&a.indexCount==16320);
   CHECK(asset->materials[2].emissive[0]>0.1f);
  }
  if(t==5){
   CHECK(asset&&asset->materialCount==4&&asset->surfaceCount==a.vertexCount);
   CHECK(a.vertexCount==3814&&a.indexCount==20916);
   /* 05-ruster.pipe starts with three closed body parts, then
    * ninety pale-edged ochre plates with two eight-point rings. */
   for(unsigned i=246;i<1866;i+=18){
    const DM1ModernCreatureSurface *lip=asset->surfaces+i+1,*crown=asset->surfaces+i+17;
    CHECK(lip->baseColor[2]>0.19f&&lip->baseColor[0]<lip->baseColor[2]*1.2f);
    CHECK(crown->baseColor[0]>1.8f*crown->baseColor[1]&&crown->baseColor[2]<0.01f);
    CHECK(crown->roughness>=0.49f);
   }
   CHECK(asset->corners==asset->rest->indices);
   CHECK(asset->materials[2].baseColor[1]>0.5f);
   CHECK(asset->materials[3].baseColor[0]>0.7f);
  }
  if(t==7){
   CHECK(asset&&asset->materialCount==4&&asset->surfaceCount==a.vertexCount);
   CHECK(a.vertexCount==2704&&a.indexCount==15600);
   CHECK(asset->corners==asset->rest->indices);
   CHECK(asset->materials[2].emissive[1]>0.4f);
   CHECK(asset->materials[3].emissive[0]>1.0f);
  }
  if(t==8){
   CHECK(asset&&asset->materialCount==4&&asset->surfaceCount==a.vertexCount);
   CHECK(a.vertexCount==1509&&a.indexCount==8778);
   CHECK(asset->corners==asset->rest->indices);
   CHECK(asset->materials[1].emissive[0]>1.0f);
   CHECK(asset->materials[3].emissive[1]>0.5f);
  }
  if(t==9){
   const DM1ModernCreatureFinish *finish=dm1_modern_creature_finish(t,a.vertexCount);
   CHECK(!asset&&finish&&a.vertexCount==3583&&a.indexCount==20238);
   CHECK(!dm1_modern_creature_finish(t,a.vertexCount-1));
   unsigned pale=0,dark=0,rough=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    if(a.vertices[i].material>=2){CHECK(finish[i].value==0);continue;}
    CHECK(finish[i].value&&finish[i].roughness>=142);
    pale+=finish[i].value>143;dark+=finish[i].value<100;rough+=finish[i].roughness>180;
   }
   CHECK(pale>100&&dark>100&&rough>100);
   /* The eight new torso plates span both exposed and occluded stone.
    * Unshadowed Tripo samples are clamped to at least 67. */
   unsigned recess=0,ledge=0;
   for(unsigned i=3383;i<a.vertexCount;i++){
    CHECK(a.vertices[i].material==0);
    recess+=finish[i].value<67;
    ledge+=finish[i].value>100;
   }
   CHECK(recess>20&&ledge>20);
  }else CHECK(!dm1_modern_creature_finish(t,a.vertexCount));
  if(t==11){
   CHECK(asset&&asset->materialCount==4&&asset->surfaceCount==a.vertexCount);
   CHECK(a.vertexCount==2804&&a.indexCount==16368);
   CHECK(asset->corners==asset->rest->indices);
   CHECK(asset->materials[1].emissive[0]>1.5f);
   CHECK(asset->materials[2].emissive[0]>0.1f&&asset->materials[2].emissive[1]>0.03f);
  }
  if(t==10){
   CHECK(asset&&asset->materialCount==1&&asset->surfaceCount>a.vertexCount);
   CHECK(a.vertexCount==2738&&a.indexCount==16380);
  }
  if(t==4){
   CHECK(asset&&asset->materialCount==4&&asset->surfaceCount>a.vertexCount);
   CHECK(a.vertexCount==2776&&a.indexCount==16362);
   float minZ=100,maxZ=-100,minX=100,maxX=-100;
   for(unsigned i=0;i<a.vertexCount;i++){
    minZ=fminf(minZ,a.vertices[i].z);maxZ=fmaxf(maxZ,a.vertices[i].z);
    minX=fminf(minX,a.vertices[i].x);maxX=fmaxf(maxX,a.vertices[i].x);
   }
   CHECK(maxZ-minZ>1.8f*(maxX-minX));
  }
  float low=100,high=-100;unsigned used=0;
  for(unsigned i=0;i<a.vertexCount;i++){
   const DM1ModernCreatureVertex *p=a.vertices+i;
   CHECK(isfinite(p->x)&&isfinite(p->y)&&isfinite(p->z));
   CHECK(fabsf(p->nx*p->nx+p->ny*p->ny+p->nz*p->nz-1)<0.001f);
   CHECK(p->material<4);used|=1u<<p->material;
   DM1ModernCreatureMaterial material;
   CHECK(dm1_modern_creature_material(t,p->material,&material));
   if(asset)CHECK(p->roughness>=0&&p->roughness<=1);
   else CHECK(fabsf(p->roughness-material.roughness)<0.00001f);
   low=fminf(low,p->y);high=fmaxf(high,p->y);
  }
  CHECK(fabsf(low)<0.001f&&fabsf(high-1.8f)<0.001f);
  CHECK(used&1u);
  for(unsigned i=0;i<a.indexCount;i++)CHECK(a.indices[i]<a.vertexCount);
  if(asset){
   unsigned blueArm=0,greenLeg=0,redBody=0;
   unsigned whiteEyes[2]={0},brownRear=0;
   float redMin=1,redMax=0,roughMin=1,roughMax=0,metalMax=0;
   CHECK(asset->rest->vertexCount==a.vertexCount&&asset->rest->indexCount==a.indexCount);
   for(unsigned i=0;i<a.indexCount;i++){
    CHECK(asset->corners[i]<asset->surfaceCount);
    const DM1ModernCreatureSurface *sample=asset->surfaces+asset->corners[i];
    CHECK(isfinite(sample->u)&&isfinite(sample->v));
    const float *n=sample->normal;
    CHECK(fabsf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]-1)<0.001f);
    redMin=fminf(redMin,sample->baseColor[0]);
    redMax=fmaxf(redMax,sample->baseColor[0]);
    roughMin=fminf(roughMin,sample->roughness);
    roughMax=fmaxf(roughMax,sample->roughness);
    metalMax=fmaxf(metalMax,sample->metallic);
    if(t==2){
     const DM1ModernCreatureVertex *p=asset->rest->vertices+a.indices[i];
     const float *c=sample->baseColor;
     /* Both G590 eyes sit below the raised wrist and reflect light
      * more sharply than the surrounding brown skin. */
     if(p->z>0.5f&&fabsf(p->y-1.23f)<0.064f&&c[0]>0.65f&&c[1]>0.6f){
      CHECK(sample->roughness>0.18f&&sample->roughness<0.35f);
      whiteEyes[p->x>0]++;
     }
     if(p->z<-0.35f&&fabsf(p->x)<0.2f&&c[0]>c[2]*2)brownRear++;
     if(fabsf(p->x)>0.55f&&c[2]>0.15f&&c[2]>c[0]*2)blueArm++;
     if(p->y<0.5f&&c[1]>0.15f&&c[1]>c[0]*2)greenLeg++;
     if(fabsf(p->x)<0.25f&&p->y>0.8f&&c[0]>0.25f&&c[0]>c[2]*2)redBody++;
    }
    CHECK(sample->metallic>=0&&sample->metallic<=1);
    CHECK(sample->roughness>=0&&sample->roughness<=1);
    for(int k=0;k<3;k++)CHECK(sample->baseColor[k]>=0&&sample->baseColor[k]<=1);
   }
   if(t==2){
    CHECK(blueArm>100&&greenLeg>100&&redBody>100&&roughMax-roughMin>0.05f);
    CHECK(whiteEyes[0]>5&&whiteEyes[1]>5&&brownRear>100);
   }
   if(t==10){
    CHECK(redMax-redMin>0.5f&&roughMax-roughMin>0.25f);
    CHECK(roughMin>0.70f&&metalMax==0.0f);
   }
  }
  for(int m=0;m<4;m++){
   DM1ModernCreatureMaterial mat;
   CHECK(dm1_modern_creature_material(t,m,&mat));
   for(int c=0;c<3;c++)CHECK(mat.baseColor[c]>=0&&mat.baseColor[c]<=1);
   CHECK(mat.roughness>0&&mat.roughness<=1&&mat.metallic>=0&&mat.metallic<=1);
  }
  CHECK(dm1_modern_creature_mesh_build_pose(t,0.4f,0,&b));
  CHECK(a.vertexCount==b.vertexCount&&a.indexCount==b.indexCount&&
        !memcmp(a.vertices,b.vertices,a.vertexCount*sizeof(a.vertices[0])));
  CHECK(dm1_modern_creature_mesh_build_pose(t,0.4f,1,&b));
  if(t==6){
   /* G604 sweeps the root fan forward. The green cap and
    * its yellow stalks move much less and retain their surface UVs. */
   CHECK(!asset&&a.vertexCount==2987&&a.indexCount==16242);
   DM1ModernCreatureMaterial gold;
   CHECK(dm1_modern_creature_material(t,3,&gold));
   CHECK(gold.baseColor[1]>0.6f&&gold.baseColor[2]<0.04f&&!gold.emissive[0]);
   /* The Tripo transfer stays on the Bob rig and preserves the gold
    * collar. Only foliage may carry a saturated cyan sample. */
   CHECK(!dm1_modern_screamer_material(a.vertexCount,&gold));
   CHECK(!dm1_modern_screamer_material(0,NULL));
   unsigned cyan=0,roughBark=0,lightLeaves=0;
   unsigned crown=0,stalks=0,rake[2]={0};
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    DM1ModernCreatureMaterial sample;
    CHECK(dm1_modern_screamer_material(i,&sample));
    CHECK(sample.roughness>0.45f&&sample.roughness<0.97f&&sample.metallic<0.31f);
    CHECK(!sample.emissive[0]&&!sample.emissive[1]&&!sample.emissive[2]);
    if(p->material==0){
     roughBark+=sample.roughness>0.77f;
     CHECK(sample.baseColor[0]>sample.baseColor[1]);
    }else if(p->material==3){
     CHECK(sample.baseColor[0]>0.60f&&sample.baseColor[1]>0.38f&&sample.baseColor[2]<0.07f);
    }else{
     cyan+=sample.baseColor[2]>0.12f&&sample.baseColor[1]>0.23f;
     lightLeaves+=sample.baseColor[1]>0.39f;
    }
    CHECK(p->u==q->u&&p->v==q->v);
    if(p->material==0){
     if(p->y<0.15f&&fabsf(q->x-p->x)>0.09f)rake[q->x>p->x]++;
    }else{
     CHECK(fabsf(q->x-p->x)<0.02f&&fabsf(q->z-p->z)<0.05f);
     if(p->material==3&&p->y>0.88f&&p->y<1.23f)stalks++;
     if(p->material!=3&&p->y>1.12f)crown++;
    }
   }
   CHECK(cyan>=25&&roughBark>450&&lightLeaves>50);
   CHECK(crown>1100&&stalks>450&&rake[0]>25&&rake[1]>25);
   /* Fourth root of the second fan, seven vertices per ring.
    * The G603 hook ends left of its bend. In G604 the tip
    * crosses the centre while remaining near the floor. */
   unsigned tip=352+3*49+6*7;
   float hook=0;
   for(unsigned k=tip;k<tip+7;k++){
    const DM1ModernCreatureVertex *p=a.vertices+k,*q=b.vertices+k;
    hook+=a.vertices[k-7].x-p->x;
    CHECK(p->x < -0.10f);
    CHECK(q->x>0.02f&&q->x<0.11f&&p->z>0.75f&&q->z>0.75f);
    CHECK(p->y<0.025f&&q->y<0.045f);
   }
   CHECK(hook/7>0.02f);
  }
  if(t==4){
   /* G599 turns and lifts the upper incisors further than the lower
    * pair. The foreclaws stay on the ground during the bite. */
   unsigned raised=0,lower=0,claws=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    if(p->material!=2)continue;
    if(p->y<0.1f){
     CHECK(p->y==q->y);
     ++claws;
    }else if(p->z>1.55f&&p->y<0.65f){
     CHECK(q->x<p->x-0.58f);
     if(q->y-p->y>0.45f)++raised;
     if(q->y-p->y<0.3f)++lower;
    }
   }
   CHECK(raised>=24&&lower>=16&&claws>=60);
   unsigned shadow=0,highlight=0;
   for(unsigned i=0;i<sizeof(dm1_modern_pain_rat_detail);i++){
    unsigned value=dm1_modern_pain_rat_detail[i];
    CHECK(value>=35&&value<=216);
    shadow+=value<95;
    highlight+=value>160;
   }
   CHECK(shadow>5000&&highlight>5000);
  }
  if(t==10){
   /* G614's forearms reach past the chest. Both fists rise beside the
    * head in G616 while the trailing sole advances along the floor. */
   unsigned raised[2]={0},hands[2]={0},knees[2]={0};
   float height[2]={0},reach[2]={0};
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    int side=p->x>0;
    if(p->y<0.7f)CHECK(p->y==q->y);
    /* The thicker lead knee also crosses the depth of the wrists. */
    if(p->y>0.8f&&p->z>0.31f&&fabsf(p->x)>0.20f){height[side]+=p->y;hands[side]++;}
    if(fabsf(p->y-0.50f)<0.055f){reach[side]+=p->z;knees[side]++;}
    if(p->z>0.31f&&p->y>0.9f&&p->y<1.17f&&q->y>1.59f&&fabsf(q->x)>0.18f)
     ++raised[q->x>0];
   }
   CHECK(raised[0]>25&&raised[1]>25);
   /* G614 separates the hands vertically and the knees in depth. */
   CHECK(hands[0]>40&&hands[1]>40&&knees[0]>30&&knees[1]>30);
   CHECK(height[0]/hands[0]-height[1]/hands[1]>0.13f);
   CHECK(reach[0]/knees[0]-reach[1]/knees[1]>0.35f);
   unsigned shadow=0,highlight=0;
   for(unsigned i=0;i<sizeof(dm1_modern_mummy_cloth);i++){
    unsigned value=dm1_modern_mummy_cloth[i];
    CHECK(value>=35&&value<=216);
    shadow+=value<95;
    highlight+=value>160;
   }
   CHECK(shadow>5000&&highlight>5000);
  }
  if(t==3){
   /* The attack opens the central slit. The smaller pupils track left
    * and right during gait, independently of the forward attack motion. */
   float before=0,after=0;
   unsigned pupils=0,folded=0,crown=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=&a.vertices[i];
    if(p->material==2&&p->y>0.9f){
     ++crown;
     if(p->x>0.35f&&p->y>1.55f&&b.vertices[i].x<p->x-0.31f&&
        b.vertices[i].y<p->y-0.13f)++folded;
    }
    if(p->material!=1)continue;
    if(p->z>0.45f&&p->y<0.92f){
     before=fmaxf(before,fabsf(p->x));
     after=fmaxf(after,fabsf(b.vertices[i].x));
    }else if(fabsf(p->x-asset->rest->vertices[i].x)>0.005f)pupils++;
   }
   CHECK(before>0&&after>before*4&&pupils==10*12);
   CHECK(crown>=410&&folded==42);
   unsigned shadow=0,highlight=0;
   for(unsigned i=0;i<sizeof(dm1_modern_wizard_iris);i++){
    unsigned value=dm1_modern_wizard_iris[i];
    CHECK(value>=35&&value<=216);
    shadow+=value<110;
    highlight+=value>150;
   }
   CHECK(shadow>8000&&highlight>3000);
  }
  if(t==1){
   /* G589 lashes both sides upward and the middle strand forward.
    * Only the raised right tip reaches above G588's original hood. */
   unsigned siphons=0,raised[2]={0},forward=0,highTip=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    if(p->material!=1){
     CHECK(fabsf(q->y-p->y*(66.0f/69.0f))<0.00001f);
     continue;
    }
    if(fabsf(q->x)>0.53f&&q->y>p->y+0.38f)++raised[q->x>0];
    if(q->z>p->z+0.4f&&q->z>0.95f)++forward;
    if(q->y>1.76f&&q->x>0.54f)++highTip;
    ++siphons;
   }
   CHECK(siphons==5*133&&raised[0]>=7&&raised[1]>=7&&forward>=7&&highTip>=7);
  }else if(t==7){
   float eyeRest=0,eyeStrike=0,arcRest=0,arcStrike=0;
   unsigned upper=0,lower=0,parting=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    if(p->material==0){
     /* The Bob strike samples are quantized in 1/8192 units. */
     CHECK(fabsf(q->y-p->y*(43.0f/64.0f))<1.0f/8192.0f);
     if(fabsf(q->x-p->x)>0.12f)parting++;
    }else if(p->material==1){
     if(p->x<-.65f&&p->y>1.42f&&q->y<.47f)upper++;
     if(p->x>.38f&&p->y<.4f&&q->y>.78f)lower++;
    }
    if(p->material==2){
     eyeRest=fmaxf(eyeRest,p->z);eyeStrike=fmaxf(eyeStrike,q->z);
    }
    if(p->material==3){
     arcRest=fmaxf(arcRest,p->y);arcStrike=fmaxf(arcStrike,q->y);
    }
   }
   CHECK(upper>=10&&lower>=10&&parting>=90);
   CHECK(eyeRest<0.4f&&eyeStrike>1.3f);
   CHECK(arcRest<0.7f&&arcStrike>1.78f);
  }else if(t==8){
   unsigned left=0,right=0,mouth=0,eyes=0,tail=0,advance[2]={0};
   float front=0,back=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    front=fmaxf(front,p->z);back=fminf(back,p->z);
    if(p->material==1){
     CHECK(fabsf(q->y-p->y+0.19f)<0.001f);
     eyes++;
    }
    if(p->material==3&&p->y>1.7f&&q->y<1.39f)mouth++;
    if(p->y<0.05f&&q->x-p->x>0.28f)tail++;
    if(p->y<1.0f&&q->y>1.55f){
     if(fabsf(q->x)>0.35f&&q->z>p->z+0.05f)advance[q->x>0]++;
     if(q->x>0.35f)right++;
     if(q->x<-0.35f)left++;
    }
   }
   /* Two three-ring wisps trace a broken curl inside G607. Leave a
    * gap in the shroud and sweep the terminal ring right for G608. */
   for(unsigned j=0;j<8;j++){
    CHECK(a.vertices[1477+j].y>a.vertices[1485+j].y+0.04f);
    CHECK(a.vertices[1501+j].y<0.08f&&a.vertices[1501+j].x<0.0f);
    CHECK(b.vertices[1501+j].x>a.vertices[1501+j].x+0.095f);
   }
   /* G608 raises four hooked fingers per hand and sweeps the tail right. */
   CHECK(eyes==173&&mouth>100&&left>105&&right>105&&tail>=12);
   CHECK(advance[0]>=35&&advance[1]>=35);
   CHECK(front-back>0.6f);
  }else if(t==11){
   float front=0,back=0;
   unsigned sparks=0,coals=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    front=fmaxf(front,p->z);back=fminf(back,p->z);
    if(p->material==2&&q->y>p->y+0.4f)sparks++;
    if(p->material==1){
     CHECK(fabsf(q->y-p->y)<0.001f&&p->y<0.35f);
     coals++;
    }
   }
   CHECK(sparks==6*12&&coals>220&&front-back>1.0f);
  }else if(t==9){
   /* G611 has paired hips and a broad back above a tapered waist.
    * The central groove continues through the turn into G612. */
   for(int pose=0;pose<2;pose++){
    const DM1ModernCreatureVertex *hip=(pose?b.vertices:a.vertices)+4*20;
    const DM1ModernCreatureVertex *waist=hip+2*20,*chest=hip+7*20;
    CHECK(hip[5].x-hip[15].x>waist[5].x-waist[15].x+0.12f);
    CHECK(chest[5].x-chest[15].x>hip[5].x-hip[15].x+0.12f);
    CHECK(hip[1].z<hip[0].z-0.03f&&hip[19].z<hip[0].z-0.03f);
    CHECK(chest[1].z<chest[0].z-0.01f&&chest[19].z<chest[0].z-0.01f);
   }
   /* G609 holds the club across the chest. In G612 the clasp drops
    * toward the waist as the club advances and the right knee bends. */
   unsigned dropped=0,advanced=0,knee=0,rear=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    if(p->material==0&&p->y>1.15f&&fabsf(p->x)<0.2f&&p->z>0.36f&&q->y<p->y-0.18f)
     dropped++;
    CHECK(p->u==q->u&&p->v==q->v);
    if(p->material==1&&q->z>p->z+0.17f)advanced++;
    if(p->material==0&&p->x>0.13f&&p->y>0.36f&&p->y<0.6f&&q->z>p->z+0.1f)knee++;
    if(p->x< -0.1f&&p->y<0.18f&&p->z>q->z+0.07f)rear++;
   }
   CHECK(dropped>200&&advanced>120);
   CHECK(knee>=20&&rear>=20);
   /* G612 projects the club above and to the left of the clasp.
    * Both feet brace under the hips during the downswing. */
   const DM1ModernCreatureVertex *tip=b.vertices+3099;
   CHECK(tip->material==1&&tip->x< -0.27f&&tip->y>1.12f&&tip->z>1.2f);
   float footX[2]={0};
   unsigned footCount[2]={0};
   for(unsigned i=1417;i<1625;i++){
    float x=b.vertices[i].x;
    footX[x>0]+=fabsf(x);
    footCount[x>0]++;
   }
   for(int side=0;side<2;side++){
    CHECK(footCount[side]>90);
    CHECK(footX[side]>0.25f*footCount[side]&&footX[side]<0.35f*footCount[side]);
   }
  }else if(t==12){
   /* G619 has a rounded skull, empty orbits, and vertebrae joining
    * the ribs to the pelvis. G622 raises the oak over the chest. */
   CHECK(!asset&&a.vertexCount==4018&&a.indexCount==22428);
   /* Six paired arches reach around the flanks, with space between
    * successive pairs in the G619 guard and the G622 strike. */
   for(int pose=0;pose<2;pose++){
    const DM1ModernCreatureVertex *ribs=(pose?b.vertices:a.vertices)+1097;
    for(int pair=0;pair<6;pair++){
     float left=0,right=0,front=-1,back=1;
     for(int i=0;i<56;i++){
      const DM1ModernCreatureVertex *p=ribs+56*pair+i;
      left=fminf(left,p->x);right=fmaxf(right,p->x);
      front=fmaxf(front,p->z);back=fminf(back,p->z);
      if(pair)CHECK(p[-56].y>p->y+0.02f);
     }
     CHECK(right-left>0.26f&&front-back>0.19f);
    }
   }
   DM1ModernCreatureMaterial oak,iron;
   CHECK(dm1_modern_creature_material(t,1,&iron));
   CHECK(iron.metallic>0.65f&&iron.roughness<0.44f);
   CHECK(iron.baseColor[2]>=iron.baseColor[0]);
   CHECK(dm1_modern_creature_material(t,3,&oak));
   CHECK(oak.baseColor[0]>oak.baseColor[1]*3&&oak.roughness>0.6f);
   for(int c=0;c<3;c++)CHECK(oak.emissive[c]==0);
   unsigned spine=0,dome=0,shield=0,raised=0,heel=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    if(p->material==0){
     CHECK(p->u==q->u&&p->v==q->v);
     if(p->y>0.99f&&p->y<1.07f&&fabsf(p->x-0.134f)<0.06f)spine++;
     if(p->y>1.74f&&fabsf(p->x)>0.05f)dome++;
     if(p->x<0&&p->y<0.15f&&q->z<p->z-0.10f)heel++;
    }
    if(i>=3470&&i<3590){
     CHECK(p->material==3&&q->material==3);
     shield++;
     if(q->x<p->x-0.1f&&q->y>p->y+0.07f)raised++;
    }
   }
   CHECK(spine>=12&&dome>=8&&shield==120&&raised>=40&&heel>=10);
  }else if(t==13){
   /* G623 banks left. G624 carries both wings astern and G625
    * raises both wing tips above the spine. G626 drops both tips. */
   CHECK(!asset&&a.vertexCount==3258&&a.indexCount==18876);
   static DM1ModernCreatureMesh profile,rear;
   CHECK(dm1_modern_couatl_mesh(DM1_COUATL_PROFILE,0.4f,&profile));
   CHECK(dm1_modern_couatl_mesh(DM1_COUATL_REAR,0.4f,&rear));
   CHECK(profile.vertexCount==a.vertexCount&&rear.vertexCount==a.vertexCount);
   CHECK(profile.indexCount==a.indexCount&&rear.indexCount==a.indexCount);
   CHECK(!memcmp(a.indices,profile.indices,a.indexCount*sizeof(a.indices[0])));
   CHECK(!memcmp(a.indices,rear.indices,a.indexCount*sizeof(a.indices[0])));
   unsigned raised=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    CHECK(p->material==profile.vertices[i].material&&p->material==rear.vertices[i].material);
    if(i<DM1_MODERN_COUATL_COIL){
     CHECK(p->material==0&&p->roughness>0.45f);
     CHECK(p->u==(i%16u)/16.0f&&p->u==q->u&&p->v==q->v);
     CHECK(p->u==rear.vertices[i].u&&p->v==profile.vertices[i].v);
    }
    else if(i<1127)CHECK(p->material==2);
    else if(i<1339){
     CHECK(p->material==3);
     if(i>=1211&&q->y>p->y+0.22f)raised++;
    }
    if(i>=2674&&i<2722)CHECK(p->material==3);
    if(i>=2782)CHECK(p->material==1&&p->roughness>0.55f&&q->material==1);
    if((i>=2231&&i<2243)||(i>=2291&&i<2303)){
     CHECK(p->material==1&&(i<2243?p->y<0.8f:p->y>1.65f));
     CHECK(q->y<0.75f&&rear.vertices[i].y>1.7f&&profile.vertices[i].z<0);
    }
   }
   CHECK(raised>=40);
  }else if(t==14){
   /* G627 has two blue eyes and concealed sparks. In G630 both
    * hands rise from the waist and the arcs clear the hood. */
   CHECK(!asset&&a.vertexCount==4055&&a.indexCount==23994);
   CHECK(a.indexCount>DM1_MODERN_CREATURE_MAX_INDICES);
   /* G628 leans the fitted waist forward of the lower hem. The
    * first two 50-point rings stay planted while the train flares
    * behind the third one. Bob's mirrored mantle ends at 1692. */
   float hemDepth=0,waist=0;
   for(unsigned j=0;j<50;j++){
    hemDepth+=a.vertices[1694+j].z/50;
    waist+=a.vertices[1994+j].z/50;
   }
   CHECK(fabsf(hemDepth)<0.02f&&waist>hemDepth+0.035f);
   CHECK(a.vertices[1807].z< -0.5f);
   /* Both irises sit between the lids at rest. Each retreats behind
    * its luminous eye as the caster raises the hands in G630. */
   for(int side=0;side<2;side++){
    unsigned pupil=3545+side*26,eye=side*42;
    float open=0,flash=0;
    for(unsigned j=0;j<26;j++){
     CHECK(a.vertices[pupil+j].material==2);
     open+=a.vertices[pupil+j].z;
     flash+=b.vertices[pupil+j].z;
    }
    for(unsigned j=0;j<42;j++){
     open-=a.vertices[eye+j].z*(26.0f/42.0f);
     flash-=b.vertices[eye+j].z*(26.0f/42.0f);
    }
    CHECK(open>0.1f&&flash< -0.08f);
   }
   /* G628 exposes the nose in profile. The tip must project beyond
    * both eye slits and the shoulders must overlap a deep hood. */
   float nose=0,hood=0,eye=0;
   for(unsigned i=0;i<1412;i++){
    float z=a.vertices[i].z;
    if(i<84)eye=fmaxf(eye,z);
    if(i>=84&&i<1176)nose=fmaxf(nose,z);
    if(i>=1176)hood=fminf(hood,z);
   }
   CHECK(nose>eye+0.07f&&hood< -0.37f);
   /* The rolled edge overlaps the crown at both temples and above
    * the brow, including the forward shear during the G630 cast. */
   for(int cast=0;cast<2;cast++){
    const DM1ModernCreatureVertex *v=cast?b.vertices:a.vertices;
    for(unsigned j=0;j<3;j++){
     static const unsigned arc[]={19,0,7};
     const DM1ModernCreatureVertex *rim=v+1447+(6+j*6)*7;
     const DM1ModernCreatureVertex *crown=v+1177+arc[j];
     CHECK(rim[4].z>crown->z+0.07f&&rim[1].z<crown->z-0.09f);
     CHECK(rim[4].z>rim[5].z&&rim[5].z>rim[6].z);
     if(j==1)CHECK(rim[3].y>crown->y&&rim[1].y<crown->y);
     else CHECK(fabsf(rim[3].x)>fabsf(crown->x)&&fabsf(rim[0].x)<fabsf(crown->x));
    }
   }
   /* Each draped ring wraps all the way around the torso, with
    * deep troughs at the flared hem and an unbroken closing edge. */
   for(unsigned ring=0;ring<12;ring++){
    const DM1ModernCreatureVertex *v=a.vertices+1694+ring*50;
    float low=1,high=0;
    for(unsigned j=0;j<50;j++){
     unsigned k=(j+1)%50;
     float r=hypotf(v[j].x,v[j].z/0.92f);
     CHECK(v[j].material==0&&hypotf(v[j].x-v[k].x,v[j].z-v[k].z)<0.19f);
     low=fminf(low,r);high=fmaxf(high,r);
    }
    CHECK(high-low>(ring<4?0.10f:0.034f));
   }
   /* G627 leaves a small notch between the two front panels. In
    * G630 the hem lifts farther, while the sides keep their footing. */
   const DM1ModernCreatureVertex *hem=a.vertices+1694+36;
   const DM1ModernCreatureVertex *cast=b.vertices+1694+36;
   for(unsigned side=0;side<2;side++){
    unsigned inner=1+side,outer=3*side;
    float lift=hem[inner].y-hem[outer].y;
    CHECK(lift>0.015f&&lift<0.04f);
    CHECK(cast[inner].y-cast[outer].y>lift+0.015f);
    CHECK(hem[outer].z>hem[inner].z+0.025f&&cast[outer].z>cast[inner].z+0.025f);
   }
   /* Both connected hands emerge from the gathered cuffs. The
    * fingertips curl towards the palm at rest and extend in G630. */
   for(unsigned side=0;side<2;side++){
    unsigned first=2779+343*side;
    float low=2,high=0,raisedLow=2,raisedHigh=0;
    unsigned bent=0,open=0;
    for(unsigned j=first;j<first+343;j++){
     const DM1ModernCreatureVertex *p=a.vertices+j,*q=b.vertices+j;
     CHECK(p->material==1&&q->material==1);
     CHECK(p->u==q->u&&p->v==q->v);
     CHECK(p->u>0&&p->u<1&&p->v>0&&p->v<1);
     low=fminf(low,p->y);high=fmaxf(high,p->y);
     raisedLow=fminf(raisedLow,q->y);raisedHigh=fmaxf(raisedHigh,q->y);
     bent+=dm1_modern_vexirk_visibility[0][j];
     open+=dm1_modern_vexirk_visibility[1][j];
    }
    CHECK(raisedLow>low+0.5f&&raisedHigh>high+0.5f);
    CHECK(raisedHigh-raisedLow>high-low);
    CHECK(open>bent);
   }
   /* G630 emits from the forward ridge on every four-point section,
    * including the mirrored trail. The other three points shade the rim. */
   for(unsigned start=3863;start<4007;start+=4){
    const DM1ModernCreatureVertex *ring=b.vertices+start;
    for(unsigned j=0;j<3;j++){
     CHECK(ring[j].material==3&&ring[3].material==3);
     CHECK(ring[3].z>ring[j].z+0.001f);
    }
   }
   unsigned hands[2]={0},arcs[2]={0};
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    if(i<84)CHECK(p->material==3&&p->y>1.4f&&p->z>0.34f);
    if(p->material==1&&p->y<0.9f&&q->y>1.2f&&fabsf(q->x)>0.42f)
     hands[q->x>0]++;
    if(p->material==3&&i>=84){
     CHECK(fabsf(p->x)<0.12f&&fabsf(p->z)<0.05f&&p->y<0.9f);
     if(q->y>1.55f&&fabsf(q->x)>0.55f)arcs[q->x>0]++;
    }
   }
   CHECK(hands[0]>130&&hands[1]>130&&arcs[0]>30&&arcs[1]>30);
  }else if(t==15){
   /* G631 coils low, G634 lifts the throat and curls the tip inward.
    * The annulated hide must stay first for the per-ring shading. */
   CHECK(!asset&&a.vertexCount==2814&&a.indexCount==16296);
   DM1ModernCreatureMaterial enamel;
   CHECK(dm1_modern_creature_material(t,3,&enamel));
   for(int c=0;c<3;c++)CHECK(enamel.emissive[c]==0&&enamel.baseColor[c]>0.7f);
   unsigned coil=0,raised=0,teeth=0,tip=0;
   float toothMin=100,toothMax=-100,openMin=100,openMax=-100;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    if(i<73*16){
     CHECK(p->material==0);
     CHECK(p->u==(i%16)/16.0f&&p->v==(i/16)*0.25f);
     CHECK(p->u==q->u&&p->v==q->v);
     if(fabsf(p->x)>0.84f&&p->y<0.92f)coil++;
     if(p->x>0.85f&&p->y>1.3f&&q->x<p->x-0.31f)tip++;
    }
    if(p->material==2&&q->y>p->y+0.12f)raised++;
    if(p->material==3){
     teeth++;
     toothMin=fminf(toothMin,p->z);toothMax=fmaxf(toothMax,p->z);
     openMin=fminf(openMin,q->z);openMax=fmaxf(openMax,q->z);
    }
   }
   /* Both rows are oblique in G632. They straighten on the G634
    * strike, reducing their combined depth by more than half. */
   CHECK(toothMax-toothMin>2*(openMax-openMin));
   CHECK(a.vertices[73*16].material==1);
   CHECK(coil>120&&tip>100&&raised>160&&teeth==810);
  }else if(t==0){
   /* G587 drives the tail forward over the head as the claws drop.
    * Both pincers, the dark sting and the two pale fangs must survive. */
   CHECK(!asset&&a.vertexCount==2860&&a.indexCount==16332);
   DM1ModernCreatureMaterial fang;
   CHECK(dm1_modern_creature_material(t,3,&fang));
   for(int c=0;c<3;c++)CHECK(fang.emissive[c]==0&&fang.baseColor[c]>0.6f);
   unsigned sting=0,left=0,right=0,teeth=0,arch=0;
   float palm[2]={2,2},hook[2]={0,0};
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    if(i<611||(i>=947&&i<2813)){
     CHECK(p->material<2&&p->u==q->u&&p->v==q->v);
    }
    if(i>=1873&&i<2179){
     unsigned side=i>=2026;
     palm[side]=fminf(palm[side],q->y);
     hook[side]=fmaxf(hook[side],q->y);
    }
    if(p->material==2&&p->y>0.92f&&q->z>p->z+0.4f)sting++;
    if(p->material==1&&fabsf(p->x)>0.54f&&q->y<p->y-0.09f){
     if(p->x<0)left++;else right++;
    }
    if(p->material==3&&p->y<0.38f)teeth++;
    if(p->material==1&&p->y>1.3f&&q->z>p->z+0.3f)arch++;
   }
   /* G587 still shows both hooks above the lowered palms. Keep
    * at least a third of the 1.8-unit height on each fixed claw. */
   for(int side=0;side<2;side++)CHECK(hook[side]-palm[side]>0.6f);
   CHECK(sting>=40&&left>160&&right>160&&teeth>32&&arch>200);
  }else if(t==16){
   /* G635 to G638. Lower the raised club, lift the free fist and
    * exchange the leading foot without sliding the skin pattern. */
   CHECK(!asset&&a.vertexCount==3811&&a.indexCount==22374);
   /* Twenty sections of the continuous face follow the 42 mouth
    * vertices and the chin pole. Both sockets sit behind the brow.
    * The central groove separates the two crests even in G638. */
   for(int strike=0;strike<2;strike++){
    const DM1ModernCreatureVertex *head=(strike?b.vertices:a.vertices)+43;
    const DM1ModernCreatureVertex *eyes=head+10*25,*brow=head+12*25,*crown=head+18*25;
    for(int side=0;side<2;side++){
     int i=side?22:3;
     CHECK(brow[i].z>eyes[i].z+0.06f);
     CHECK(crown[i].z>crown[0].z+0.01f);
    }
   }
   unsigned club=0,eyes=0,fist=0,left=0,right=0;
   float high=0,low=0,reach=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    if(i<42)CHECK(p->material==2&&fabsf(p->x+0.027f)<0.05f);
    if(p->material==0){
     CHECK(p->u==q->u&&p->v==q->v);
     if(p->x<-0.53f&&q->y>p->y+0.32f)fist++;
     if(p->y<0.15f&&p->x>0&&q->z>p->z+0.18f)left++;
     if(p->y<0.15f&&p->x<0&&q->z<p->z-0.18f)right++;
    }else if(p->material==1){
     CHECK(p->x>0&&q->y<p->y-0.14f);
     high=fmaxf(high,p->y);low=fmaxf(low,q->y);
     reach=fmaxf(reach,q->z-p->z);
     club++;
    }else if(p->material==3)eyes++;
   }
   CHECK(high>1.79f&&low<1.6f&&reach>0.23f);
   CHECK(club==78&&eyes==84&&fist>35&&left>60&&right>60);
  }else if(t==17){
   /* G642 moves the sting under the head, raising the forelegs as
    * the banded abdomen turns from the G640 profile. */
   CHECK(!asset&&a.vertexCount==2872&&a.indexCount==16320);
   DM1ModernCreatureMaterial veins;
   CHECK(dm1_modern_creature_material(t,3,&veins));
   for(int c=0;c<3;c++)CHECK(veins.emissive[c]==0&&veins.baseColor[c]>0.75f);
   unsigned sting=0,raised=0,rim=0,forward=0;
   float wings=0,legs=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    if(i<464){
     CHECK(p->material==1);
     if(q->z>p->z+0.4f)forward++;
    }else if(i<718){
     CHECK(p->material==2);
     if(i<504&&q->z>p->z+1.0f)sting++;
     if(i>=504&&i<624)CHECK(p->y<0.82f);
     if(i>=624)CHECK(p->y>0.82f);
    }else if(i>=1464&&i<2176){
     CHECK(p->material==0&&q->v==p->v);
    }
    if(i>=1061&&i<1229){
     CHECK(p->material==2&&p->u==q->u&&p->v==q->v);
     CHECK(p->u>=0&&p->u<=1&&fabsf(p->v)<0.24f);
    }
    if(p->material==0&&fabsf(q->x)>0.54f&&q->y>p->y+0.2f)raised++;
    if(p->material==3&&p->y>1.3f)rim++;
    if(i>=2248)wings=fmaxf(wings,fabsf(p->x));
    else if(i>=1464)legs=fmaxf(legs,fabsf(p->x));
   }
   CHECK(a.vertices[718].material==1&&sting==40&&forward>280);
   CHECK(raised>190&&rim>320);
   /* Each pale tarsus has three four-point rings. Check the bend
    * relative to the endpoints even when G642 lifts the forelegs. */
   for(int pose=0;pose<2;pose++)for(unsigned base=2176;base<2248;base+=12){
    const DM1ModernCreatureVertex *toe=(pose?b.vertices:a.vertices)+base;
    float dx=0,dy=0,dz=0;
    for(int j=0;j<4;j++){
     CHECK(toe[j].material==3&&toe[j+4].material==3&&toe[j+8].material==3);
     dx+=(2*toe[j+4].x-toe[j].x-toe[j+8].x)/8;
     dy+=(2*toe[j+4].y-toe[j].y-toe[j+8].y)/8;
     dz+=(2*toe[j+4].z-toe[j].z-toe[j+8].z)/8;
    }
    CHECK(dx*dx+dy*dy+dz*dz>0.02f*0.02f);
   }
   /* G639's swept-back wingtips need room for foreshortening. */
   CHECK(wings>1.10f*legs&&wings<1.25f*legs);
  }else if(t==18){
   /* The pale G643 plate surrounds a dark visor. In G646 the armet
    * tilts right as the gauntlet follows its forward grip. */
   CHECK(!asset&&a.vertexCount==3935&&a.indexCount==22122);
   /* Each rolled plate edge projects past and down over the shell below. */
   for(int lip=2;lip<=11;lip+=3){
    const DM1ModernCreatureVertex *edge=a.vertices+16*lip+4;
    CHECK(edge->x>edge[-16].x+0.017f&&edge->y<edge[-16].y);
   }
   DM1ModernCreatureMaterial plate,blade;
   CHECK(dm1_modern_creature_material(t,0,&plate)&&dm1_modern_creature_material(t,1,&blade));
   CHECK(plate.baseColor[0]>0.6f&&plate.metallic>0.5f&&plate.roughness>0.33f);
   CHECK(blade.metallic==0.8f&&blade.roughness==0.32f);
   CHECK(blade.baseColor[2]>0.85f&&blade.baseColor[0]>0.75f);
   DM1ModernCreatureMaterial gold;
   CHECK(dm1_modern_creature_material(t,3,&gold)&&gold.metallic>0.7f);
   CHECK(gold.baseColor[0]>gold.baseColor[1]&&gold.baseColor[1]>gold.baseColor[2]*8);
   CHECK(gold.emissive[0]==0&&gold.emissive[1]==0&&gold.emissive[2]==0);
   unsigned lean=0,visor=0,swords=0,grip=0,guards=0;
   float front=0,back=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    guards+=p->material==3;
    CHECK(dm1_modern_fluted_plate(t,i)==(i<855));
    CHECK(dm1_modern_armour_leg(t,i)==(i>=3028));
    if(i>=3028)CHECK(p->material==0&&p->u==q->u&&p->v==q->v);
    if(i<855){
     CHECK(p->material==0&&p->u==q->u&&p->v==q->v);
     CHECK(p->u>=0&&p->u<=1&&p->v>1.0f);
    }
    if(p->material==2&&i<1243){
     visor++;
     if(q->x>p->x+0.07f)lean++;
    }
    if(p->material==1)swords++;
    if(i>=2526&&i<2636&&p->x< -0.4f&&q->y>p->y+0.42f)grip++;
    if(p->material==0&&p->y<0.16f){
     front=fmaxf(p->z,front);back=fminf(p->z,back);
    }
   }
   CHECK(swords==146&&guards==126&&visor==248&&lean>=220&&grip>=90&&front-back>0.72f);
   /* The blade over the right gauntlet turns from vertical in
    * G643 to horizontal beside the armet in G646. The other tip
    * moves away from the head as the left hand drops. */
   const DM1ModernCreatureVertex *upright=a.vertices+2709,*cross=b.vertices+2709;
   CHECK(upright[72].y>upright->y+0.58f&&fabsf(upright[72].x-upright->x)<0.065f);
   CHECK(cross[72].x>cross->x+0.65f&&fabsf(cross[72].y-cross->y)<0.06f);
   CHECK(b.vertices[2708].x>a.vertices[2708].x+0.15f);
   CHECK(b.vertices[2416].y<a.vertices[2416].y-0.32f);
  }else if(t==19){
   /* G650 thickens the five main coils. The core stays above them
    * and the dark branches unfold from the lower two arcs. */
   CHECK(!asset&&a.vertexCount==2972&&a.indexCount==16356);
   unsigned branches=0,core=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    if(p->material==3&&p->y>1.4f&&q->y>1.4f)core++;
    if(p->material==2&&fabsf(p->x-q->x)>0.12f)branches++;
   }
   CHECK(core==DM1_MATERIALIZER_CORE_VERTICES&&branches>64);
   for(unsigned ring=162;ring<1058;ring+=8){
    float diameter[2];
    for(int strike=0;strike<2;strike++){
     const DM1ModernCreatureVertex *v=(strike?b.vertices:a.vertices)+ring;
     float x=v[4].x-v->x,y=v[4].y-v->y,z=v[4].z-v->z;
     diameter[strike]=x*x+y*y+z*z;
    }
    CHECK(diameter[1]>2.0f*diameter[0]);
   }
  }else if(t==20){
   /* G651 spreads close to the floor. G652 has a narrower base,
    * with a broad fan of raised streams on both sides of the crest. */
   CHECK(!asset&&a.vertexCount==2809&&a.indexCount==16110);
   DM1ModernCreatureMaterial pool,blue,foam;
   CHECK(dm1_modern_creature_material(t,0,&pool)&&dm1_modern_creature_material(t,1,&blue)&&
         dm1_modern_creature_material(t,3,&foam));
   DM1ModernCreatureMaterial current;
   CHECK(dm1_modern_creature_material(t,2,&current));
   /* G651 has 465 and 431 samples of map 10 blue at 162 and 130. */
   CHECK(!pool.baseColor[0]&&!pool.baseColor[1]&&!current.baseColor[0]&&!current.baseColor[1]);
   CHECK(pool.baseColor[2]>0.36f&&pool.baseColor[2]<0.37f&&
         current.baseColor[2]>0.22f&&current.baseColor[2]<0.23f);
   CHECK(blue.baseColor[2]>blue.baseColor[0]*10&&blue.roughness<pool.roughness);
   CHECK(foam.baseColor[0]>0.8f&&foam.baseColor[2]>0.9f&&!foam.emissive[0]);
   float rest=0,strike=0,rimDepth=0;
   unsigned jets[2]={0};
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    rest=fmaxf(rest,fabsf(p->x));
    rimDepth=fmaxf(rimDepth,fabsf(p->z));
    strike=fmaxf(strike,fabsf(q->x));
    if(q->y>1.28f&&fabsf(q->x)>0.18f)jets[q->x>0]++;
   }
   CHECK(rest>3.0f&&strike<1.0f&&jets[0]>150&&jets[1]>150);
   CHECK(rimDepth>0.48f*rest&&rimDepth<0.58f*rest);
   /* At half a turn the Bob geometry returns to its starting pose.
    * The first current has moved half a wave and the second a full
    * wave. Both coordinates reset after one complete turn. */
   for(int hit=0;hit<=1;hit++){
    CHECK(dm1_modern_creature_mesh_build_pose(t,0,hit,&a));
    for(int half=1;half<=2;half++){
     CHECK(dm1_modern_creature_mesh_build_pose(t,half*3.14159265f,hit,&b));
     for(unsigned i=0;i<a.vertexCount;i++){
      const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
      if(p->material==3)continue;
      CHECK(fabsf(q->u-p->u+(half==1?0.5f:0.0f))<1e-5f);
      CHECK(fabsf(q->v-p->v+(half==1?1.0f:0.0f))<1e-5f);
     }
    }
   }
  }else if(t==21){
   /* G656 raises the eyes, throws the claws apart and extends
    * the central needle beneath the carapace. */
   CHECK(!asset&&a.vertexCount==2710&&a.indexCount==15600);
   /* The 26 rings of the shell share a central groove. Both sockets
    * project forward and their brows rise above the bridge. */
   for(int pose=0;pose<2;pose++){
    const DM1ModernCreatureVertex *shell=pose?b.vertices:a.vertices;
    const DM1ModernCreatureVertex *sockets=shell+1+12*28,*brow=shell+1+20*28;
    for(int side=0;side<2;side++){
     CHECK(sockets[side?26:2].z>sockets[0].z+0.03f);
     CHECK(brow[side?25:3].y>brow[0].y+0.04f);
    }
   }
   unsigned feet=0,eyes=0,claws[2]={0};
   float rest=1.8f,strike=1.8f;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    if(p->material==0)CHECK(p->u==q->u&&p->v==q->v);
    if(p->material==1&&fabsf(p->x)>0.7f&&p->y<0.39f)feet++;
    if(p->material==3&&p->y>0.85f&&q->y>p->y+0.12f)eyes++;
    if(p->material==2&&fabsf(p->x)<0.06f){
     rest=fminf(rest,p->y);
     strike=fminf(strike,q->y);
    }
    if(p->material==2&&p->z>0.44f&&fabsf(q->x)>fabsf(p->x)+0.25f)claws[p->x>0]++;
   }
   CHECK(eyes==84&&feet>=120&&claws[0]>50&&claws[1]>50);
   CHECK(rest>0.58f&&strike<0.33f);
  }else if(t==22){
   /* G660 uncurls the G657 cobalt forearms and lunges. */
   CHECK(!asset&&a.vertexCount==2787&&a.indexCount==16230);
   /* The chest widens from the waist to the shoulders. Both
    * pectorals stand proud of the sternum through the lunge. */
   for(int pose=0;pose<2;pose++){
    const DM1ModernCreatureVertex *torso=(pose?b.vertices:a.vertices)+317;
    const DM1ModernCreatureVertex *waist=torso+3*20,*chest=torso+13*20;
    const DM1ModernCreatureVertex *shoulders=torso+19*20;
    for(int side=0;side<2;side++){
     int edge=side?15:5;
     CHECK(fabsf(chest[edge].x)>1.9f*fabsf(waist[edge].x));
     CHECK(chest[side?19:1].z>chest[0].z+0.05f);
     CHECK(shoulders[edge].y>shoulders[0].y+0.06f);
    }
   }
   /* G657 raises one narrow hook. G658 keeps both knees well
    * ahead of the waist in the offset stance. Bob emits ten points
    * on each tip ring and 42 points per kneecap. */
   float tip[2]={0},knee[2]={0};
   for(unsigned side=0;side<2;side++){
    for(unsigned j=0;j<10;j++)
     tip[side]+=a.vertices[1845+80*side+j].y/10;
    for(unsigned j=0;j<42;j++)
     knee[side]+=a.vertices[2211+42*side+j].z/42;
   }
   CHECK(tip[1]>1.59f&&tip[1]>tip[0]+0.45f);
   CHECK(knee[0]>0.13f&&knee[1]>0.22f&&knee[0]+knee[1]>0.38f);
   DM1ModernCreatureMaterial coils,gold;
   CHECK(dm1_modern_creature_material(t,1,&coils)&&dm1_modern_creature_material(t,3,&gold));
   CHECK(coils.baseColor[2]>coils.baseColor[0]*5&&gold.emissive[1]>0.4f);
   unsigned wrists=0,extended=0,eyes=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    if(p->material==0)CHECK(p->u==q->u&&p->v==q->v);
    /* Both Bob arm tubes keep their ring order and wrap once. */
    if(i>=1433&&i<1433+2*19*9){
     unsigned j=(i-1433)%(19*9);
     CHECK(p->material==0&&fabsf(p->u*9-(j%9))<1e-5f);
     CHECK(fabsf(p->v-0.075f*(j/9))<1e-5f);
    }
    if(p->material==1&&p->y>0.85f&&p->z>0.45f){
     wrists++;
     if(q->z>p->z+0.25f)extended++;
    }
    if(p->material==3&&p->y>1.3f)eyes++;
   }
   CHECK(wrists>60&&extended>30&&eyes>24);
  }else if(t==23){
   /* G664 brings the four claws out of the hanging sleeve and
    * up to the chest. The two eyes stay above the casting hand. */
   CHECK(!asset&&a.vertexCount==2782&&a.indexCount==15900);
   unsigned claws=0,eyes=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    if(p->material==3&&p->y>1.4f&&q->y>1.4f)eyes++;
    if(p->material==1&&p->y<0.8f&&p->x<-0.19f&&q->y>1.0f&&
       fabsf(q->x)<0.12f&&q->z>p->z+0.15f)claws++;
   }
   CHECK(eyes==84&&claws==96);
  }else if(t==25){
   /* G669 encloses the fingers between the folded cuffs and sets
    * three rings of gold on each blue shoulder. */
   CHECK(a.indexCount==23886);
   unsigned eyes[2]={0},rings[2]={0},fingers=0,weave=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    if(p->material==3&&p->y>1.45f&&p->z>0.2f)eyes[p->x>0]++;
    if(p->material==2&&p->y<1.1f&&p->y>0.8f&&p->z>0.25f&&fabsf(p->x)<0.2f)fingers++;
    if(i>=1931&&i<2123&&p->material==1&&p->y>1.23f&&fabsf(p->x)>0.18f)rings[p->x>0]++;
    if(p->material==0){
     CHECK(p->u==q->u&&p->v==q->v);
     if(p->u>0&&p->u<1&&p->v>0.1f)weave++;
    }
   }
   CHECK(eyes[0]==42&&eyes[1]==42&&rings[0]==96&&rings[1]==96&&fingers==343&&weave>850);
  }else if(t==26){
   /* G670 keeps the open hands on opposite sides of the gold
    * cuffs and the irises in the hood. Weave follows the garment. */
   CHECK(a.indexCount==23274);
   unsigned fingers[2]={0},eyes[2]={0},weave=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    if(p->material==3&&p->y>1.45f&&p->z>0.2f)eyes[p->x>0]++;
    if(p->material==2&&fabsf(p->x)>0.46f&&p->z>0.23f)fingers[p->x>0]++;
    if(p->material==0){
     CHECK(p->u==q->u&&p->v==q->v);
     if(p->u>0&&p->u<1&&p->v>0.1f)weave++;
    }
   }
   CHECK(eyes[0]==42&&eyes[1]==42&&fingers[0]>100&&fingers[1]>100&&weave>500);
  }else if(t==24){
   /* G665 braces on spread talons. G668 lifts the muzzle as the
    * lower tooth row drops and the tail sweeps out to the right. */
   CHECK(!asset&&a.vertexCount==4038&&a.indexCount==22764);
   unsigned upper=0,lower=0,claws=0,eyes=0,tail=0,advance=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    if(i<90){
     CHECK(p->material==2);
     CHECK(p->u==q->u&&p->v==q->v);
    }
    if(p->material==0){
     CHECK(p->u==q->u&&p->v==q->v);
     if(p->z<0&&q->x>p->x+0.8f)tail++;
    }
    if(p->material==1&&p->y>0.4f&&q->z>p->z+0.1f)advance++;
    if(p->material==1&&fabsf(p->x)<0.66f&&p->y>0.4f){
     if(q->y>p->y+0.28f)upper++;
     if(q->y<p->y-0.06f)lower++;
    }
    if(p->material==1&&p->y<0.2f&&fabsf(p->x)>1.35f)claws++;
    if(p->material==3&&q->y>p->y+0.1f)eyes++;
   }
   CHECK(a.vertices[90].material==0&&upper>80&&lower>75);
   CHECK(claws>=60&&eyes>=60&&tail>=16&&advance>110);
   unsigned seams=0,scales=0;
   for(unsigned i=0;i<sizeof(dm1_modern_dragon_scales);i++){
    unsigned value=dm1_modern_dragon_scales[i];
    CHECK(value>=80&&value<=155);
    seams+=value<110;
    scales+=value>135;
   }
   CHECK(seams>600&&scales>1600);
  }else CHECK(b.vertices[b.vertexCount/2].y==a.vertices[a.vertexCount/2].y);
  /* Check both Ghost hands, the Golem club, Couatl fangs, rising Water
   * Elemental and Dragon above. Their middle vertices can recede during
   * the strike. The Ghost midpoint is now on a hooked fingertip. */
  if(t!=8&&t!=9&&t!=13&&t!=20&&t!=24){
   /* Follow the Skeleton blade tip, Vexirk waist fold and Trolin
    * club tip. A midpoint on a trailing leg may move backwards. */
   unsigned landmark=t==12?3237:t==14?1694+7*50+9:t==16?3403+5*13:a.vertexCount/2;
   CHECK(b.vertices[landmark].z>a.vertices[landmark].z);
  }
  /* G665/G668. Eyes and upper teeth turn with the neck. Tongue,
   * jaw and lower teeth inherit that turn plus their own opening. */
  if(t==24)for(int hit=0;hit<=1;hit++){
   CHECK(dm1_modern_creature_mesh_build_pose(t,0,hit,&a));
   for(int step=0;step<16;step++){
    float phase=step*6.28318530718f/16,breath=sinf(phase);
    float neck=breath*(hit?1.2f:2.4f);
    float jaw=neck+breath*breath*(hit?2.8f:5.6f);
    CHECK(dm1_modern_creature_mesh_build_pose(t,phase,hit,&b));
    CHECK(fabsf(pitch_change(1210,1991)-neck)<0.01f);
    CHECK(fabsf(pitch_change(1528,2097)-neck)<0.01f);
    CHECK(fabsf(pitch_change(2276,2406)-jaw)<0.01f);
    CHECK(fabsf(pitch_change(0,2276)-jaw)<0.01f);
   }
  }
  /* Baked contact deltas must preserve the indexed mesh and material slots
   * across gait extrema, including clamped and intermediate attacks. */
  for(int phase=-1;phase<=1;phase++){
   float rad=1.57079633f*phase;
   CHECK(dm1_modern_creature_mesh_build_pose(t,rad,1,&a));
   CHECK(dm1_modern_creature_mesh_build_pose(t,rad,2,&b));
   CHECK(a.vertexCount==b.vertexCount&&a.indexCount==b.indexCount);
   CHECK(!memcmp(a.vertices,b.vertices,a.vertexCount*sizeof(a.vertices[0])));
   for(int strike=-1;strike<=1;strike++){
    CHECK(dm1_modern_creature_mesh_build_pose(t,rad,strike*0.5f,&b));
    CHECK(a.vertexCount==b.vertexCount&&a.indexCount==b.indexCount);
    CHECK(!memcmp(a.indices,b.indices,a.indexCount*sizeof(a.indices[0])));
    for(unsigned i=0;i<b.vertexCount;i++){
     const DM1ModernCreatureVertex *p=b.vertices+i;
     CHECK(a.vertices[i].material==p->material);
     CHECK(isfinite(p->x)&&isfinite(p->y)&&isfinite(p->z));
     CHECK(fabsf(p->nx*p->nx+p->ny*p->ny+p->nz*p->nz-1)<0.001f);
     CHECK(p->y>=0&&p->y<=1.801f);
    }
   }
  }
  if(t==9){
   CHECK(!dm1_modern_golem_mesh(-1,0,&a));
   CHECK(!dm1_modern_golem_mesh(DM1_GOLEM_FRONT,0,&a));
   for(int phase=-1;phase<=1;phase++){
    CHECK(dm1_modern_golem_mesh(DM1_GOLEM_PROFILE,phase*1.57079633f,&a));
    CHECK(dm1_modern_golem_mesh(DM1_GOLEM_REAR,phase*1.57079633f,&b));
    CHECK(a.vertexCount==b.vertexCount&&a.indexCount==b.indexCount);
    CHECK(!memcmp(a.indices,b.indices,a.indexCount*sizeof(a.indices[0])));
    /* G610 braces the shaft upright over the low clasp. G611
     * carries the head of the club beyond the shoulder. */
    const DM1ModernCreatureVertex *tip=a.vertices+3099;
    CHECK(tip->material==1&&fabsf(tip->x)<0.12f&&tip->z>0.45f);
    CHECK(tip->y>a.vertices[2827].y+0.74f);
    CHECK(b.vertices[3099].x< -0.5f);
    float heel=1.8f;
    for(unsigned i=0;i<a.vertexCount;i++){
     if(i>=1417&&i<1520)heel=fminf(heel,b.vertices[i].y);
     CHECK(a.vertices[i].u==b.vertices[i].u&&a.vertices[i].v==b.vertices[i].v);
    }
    CHECK(heel>0.07f);
   }
  }
  if(t==12){
   CHECK(!dm1_modern_skeleton_mesh(-1,0,&a));
   CHECK(!dm1_modern_skeleton_mesh(DM1_SKELETON_FRONT,0,&a));
   for(int phase=-1;phase<=1;phase++){
    CHECK(dm1_modern_skeleton_mesh(DM1_SKELETON_PROFILE,phase*1.57079633f,&a));
    CHECK(dm1_modern_skeleton_mesh(DM1_SKELETON_REAR,phase*1.57079633f,&b));
    CHECK(a.vertexCount==b.vertexCount&&a.indexCount==b.indexCount);
    CHECK(!memcmp(a.indices,b.indices,a.indexCount*sizeof(a.indices[0])));
    /* The G620 blade reaches past the rim while the rear foot
     * trails the hips. G621 shows the blade outside the elbow. */
    CHECK(a.vertices[3237].z>a.vertices[3590].z+0.18f);
    CHECK(b.vertices[3237].x< -0.5f);
    float heel=0,toe=0;
    for(unsigned i=0;i<a.vertexCount;i++){
     if(a.vertices[i].y>0.25f)continue;
     heel=fminf(heel,a.vertices[i].z);
     toe=fmaxf(toe,a.vertices[i].z);
    }
    CHECK(heel< -0.37f&&toe>0.3f);
   }
  }
  if(t==18){
   CHECK(!dm1_modern_armour_mesh(-1,0,&a));
   CHECK(!dm1_modern_armour_mesh(DM1_ARMOUR_FRONT,0,&a));
   for(int phase=-1;phase<=1;phase++){
    CHECK(dm1_modern_armour_mesh(DM1_ARMOUR_PROFILE,phase*1.57079633f,&a));
    CHECK(dm1_modern_armour_mesh(DM1_ARMOUR_REAR,phase*1.57079633f,&b));
    CHECK(a.vertexCount==b.vertexCount&&a.indexCount==b.indexCount);
    CHECK(!memcmp(a.indices,b.indices,a.indexCount*sizeof(a.indices[0])));
    /* In G644 both blades reach forward. The lower one dips below
     * the knee, while the right blade in G645 points straight up. */
    CHECK(a.vertices[2708].z>0.83f&&a.vertices[2781].z>0.75f);
    CHECK(a.vertices[2708].y>a.vertices[2781].y+0.7f);
    CHECK(b.vertices[2781].y>b.vertices[2709].y+0.55f);
    CHECK(fabsf(b.vertices[2781].x-b.vertices[2709].x)<0.07f);
   }
  }
  if(t==16){
   /* G636 bends the elbow behind the body. G637 lifts the foot
    * opposite the club. Both poses keep the same rest-pose UVs. */
   CHECK(!dm1_modern_trolin_mesh(-1,0,&a));
   CHECK(!dm1_modern_trolin_mesh(DM1_TROLIN_FRONT,0,&a));
   for(int phase=-1;phase<=1;phase++){
    CHECK(dm1_modern_trolin_mesh(DM1_TROLIN_PROFILE,phase*1.57079633f,&a));
    CHECK(dm1_modern_trolin_mesh(DM1_TROLIN_REAR,phase*1.57079633f,&b));
    CHECK(a.vertexCount==b.vertexCount&&a.indexCount==b.indexCount);
    CHECK(!memcmp(a.indices,b.indices,a.indexCount*sizeof(a.indices[0])));
    float sideHand=-1,rearHand=-1;
    unsigned raised=0;
    for(unsigned i=0;i<a.vertexCount;i++){
     const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
     CHECK(p->material==q->material);
     if(!p->material)CHECK(p->u==q->u&&p->v==q->v);
     if(p->material==1){
      sideHand=fmaxf(sideHand,p->z);
      rearHand=fmaxf(rearHand,q->z);
     }
     if(p->x<0&&p->y<0.15f&&q->y>p->y+0.18f)raised++;
    }
    CHECK(raised>150&&sideHand>rearHand+0.25f);
   }
  }
  if(t==10)for(int phase=-1;phase<=1;phase++){
   /* G613 and G616 share the planted sole on row 81. Remove body sway
    * before comparing the trailing foot and its two separate Bob wraps. */
   for(int strike=0;strike<=2;strike++){
    float hit=strike*0.5f;
    CHECK(dm1_modern_creature_mesh_build_pose(t,phase*1.57079633f,hit,&b));
    unsigned soles[2]={0},calf=0,thigh=0;
    float toe[2]={-1,-1};
    for(unsigned i=0;i<b.vertexCount;i++){
     const DM1ModernCreatureVertex *p=asset->rest->vertices+i,*q=b.vertices+i;
     if(p->y>=0.78f)continue;
     int lead=p->x<0;
     float z=q->z-b.shearZ*q->y;
     if(p->y<0.15f){
      CHECK(q->y==p->y);
      CHECK(fabsf(z-p->z-(lead?0.0f:0.167f*hit))<0.0002f);
      toe[lead]=fmaxf(toe[lead],z);
      soles[lead]++;
     }
     /* Two 40-vertex thigh turns and two 32-vertex calf turns
      * precede the 32 vertices of the fitted cheek wrap. */
     if(i>=b.vertexCount-176&&!lead){
      float u=fminf(1.0f,(p->y-0.15f)/0.60f);
      CHECK(fabsf(z-p->z-0.167f*hit*(1-u*u*(3-2*u)))<0.0002f);
      if(p->y<0.5f)calf++;else thigh++;
     }
    }
    /* The outer lower edge rises over the bridge below the sockets.
     * Its sides slope down toward +X even when the mouth opens. */
    const DM1ModernCreatureVertex *edge=b.vertices+b.vertexCount-24;
    CHECK(edge[5].y>edge[6].y+0.01f&&edge[6].y>edge[7].y+0.01f);
    CHECK(edge[6].z-b.shearZ*edge[6].y>0.23f);
    CHECK(calf==32&&thigh==40&&soles[0]>90&&soles[1]>90);
    CHECK(fabsf(toe[1]-toe[0]-0.167f*(1-hit))<0.001f);
   }
  }
  if(t==14)for(int phase=-1;phase<=1;phase++){
   for(int strike=0;strike<=2;strike++){
    CHECK(dm1_modern_creature_mesh_build_pose(t,phase*1.57079633f,strike*0.5f,&b));
    /* Both sleeves tuck into the rolled cuff. Check the raised and
     * lowered wrists and the interpolated opening halfway through G630. */
    for(unsigned side=0;side<2;side++){
     const DM1ModernCreatureVertex *rim=b.vertices+2335+120*side+108;
     const DM1ModernCreatureVertex *cuff=b.vertices+2575+60*side;
     for(unsigned j=0;j<12;j++){
      float nearest=1;
      for(unsigned k=0;k<60;k++){
       float x=rim[j].x-cuff[k].x,y=rim[j].y-cuff[k].y,z=rim[j].z-cuff[k].z;
       nearest=fminf(nearest,x*x+y*y+z*z);
      }
      CHECK(nearest>0.010f*0.010f&&nearest<0.03f*0.03f);
     }
    }
   }
  }
  if(t==2){
   /* G590's elevated hand and opposite elbow stay above the eye line
    * as G591's feet alternate. Keep the planted foot on the floor. */
   unsigned hand=0,elbow=0,feet[2]={0};
   CHECK(dm1_modern_creature_mesh_build(t,-1.57079633f,&a));
   CHECK(dm1_modern_creature_mesh_build(t,1.57079633f,&b));
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    if(p->x<-.65f&&p->y>1.5f&&p->z>.78f)++hand;
    if(p->x>.68f&&p->y>1.46f&&p->z<-.36f)++elbow;
    if(p->y<.08f&&q->y>p->y+.24f&&p->z>q->z+.61f)++feet[0];
    if(q->y<.08f&&p->y>q->y+.24f&&q->z>p->z+.61f)++feet[1];
   }
   CHECK(hand>12&&elbow>4&&feet[0]>25&&feet[1]>25);
  }
  if(t==8){
   CHECK(dm1_modern_creature_mesh_build(t,-1.57079633f,&a));
   CHECK(dm1_modern_creature_mesh_build(t,1.57079633f,&b));
   unsigned drift=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    if(p->y<0.05f&&q->x-p->x>0.14f)drift++;
   }
   CHECK(drift>=12);
  }
  if(t==5){
   CHECK(dm1_modern_creature_mesh_build(t,-1.57079633f,&a));
   CHECK(dm1_modern_creature_mesh_build(t,1.57079633f,&b));
   unsigned left=0,right=0,feelers=0,fork=0;
   float front=0,back=0;
   for(unsigned i=0;i<a.vertexCount;i++){
    const DM1ModernCreatureVertex *p=a.vertices+i,*q=b.vertices+i;
    front=fmaxf(front,p->z);back=fminf(back,p->z);
    /* Each foot carries two hooked gold claws. The raised tips and
     * upper segment stay within the bottom .21 of the frame. */
    if(p->material==3&&p->y<0.21f){
     if(p->y>q->y+0.07f)left++;
     if(q->y>p->y+0.07f)right++;
    }
    if(p->material==2&&fabsf(q->x-p->x)>0.08f)feelers++;
    if(p->y>1.55f&&q->x-p->x>0.15f)fork++;
   }
   CHECK(left==3*2*18&&right==3*2*18&&feelers>=12&&fork>15);
   CHECK(front-back>2.8f);
  }
  CHECK(dm1_modern_creature_mesh_build(t,0.4f,&a));
  CHECK(dm1_modern_creature_mesh_build(t,2.2f,&b));
  if(t!=7)CHECK(a.vertexCount!=b.vertexCount||
     memcmp(a.vertices,b.vertices,a.vertexCount*sizeof(a.vertices[0]))!=0);
 }
 CHECK(!dm1_modern_creature_material(0,4,NULL));
 puts("PASS all 27 DM1 creature meshes, materials and animation phases");
 return 0;
}

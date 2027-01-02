/* Modern art interpretation of the PC34 C000..C026 roster in
 * ReDMCSB DUNVIEW.C G0219:1625 and DEFS.H M618:2392, as documented
 * in dm1_v1_creature_render_pc34_compat.h.
 * Geometry and colors are authored interpretations of the indexed sprites.
 * They do not replace the source gameplay or visibility owners. */
#include "dm1_modern_creature_mesh.h"
#include "dm1_modern_skinning.h"
#include "dm1_modern_vexirk_skin.inc"
#include <math.h>
#include <string.h>

#define PI 3.14159265358979323846f
typedef struct V {float x,y,z;} V;
static V v(float x,float y,float z){return (V){x,y,z};}
static V sub(V a,V b){return v(a.x-b.x,a.y-b.y,a.z-b.z);}
static V scale(V a,float s){return v(a.x*s,a.y*s,a.z*s);}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V cross(V a,V b){return v(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static V norm(V a){float n=sqrtf(dot(a,a));return n>1e-8f?scale(a,1/n):v(0,1,0);}

/* Only reviewed, generated mesh tables belong in this catalog. */
#include "dm1_modern_tripo_swamp_slime.inc"
#include "dm1_modern_tripo_rockpile.inc"
#include "dm1_modern_tripo_ghost.inc"
#include "dm1_modern_tripo_ruster.inc"
#include "dm1_modern_tripo_black_flame.inc"
#include "dm1_modern_tripo_giggler.inc"
#include "dm1_modern_tripo_mummy.inc"
#include "dm1_modern_tripo_pain_rat.inc"
#include "dm1_modern_tripo_wizard_eye.inc"
static const DM1ModernCreatureImport *const imports[DM1_MODERN_CREATURE_TYPES]={
 [1]=&dm1_tripo_01_import,
 [2]=&dm1_tripo_02_import,
 [3]=&dm1_tripo_03_import,
 [4]=&dm1_tripo_04_import,
 [5]=&dm1_tripo_05_import,
 [7]=&dm1_tripo_07_import,
 [8]=&dm1_tripo_08_import,
 [10]=&dm1_tripo_10_import,
 [11]=&dm1_tripo_11_import
};

const DM1ModernCreatureImport *dm1_modern_creature_import(int type){
 return type>=0&&type<DM1_MODERN_CREATURE_TYPES?imports[type]:NULL;
}

/* The G603 study supplies per-vertex linear colour, PBR response and
 * small XZ offsets for the crown. The Bob root rig still drives G604. */
typedef struct ScreamerSample {
 uint16_t red,green,blue;
 uint8_t roughness,metallic;
 int8_t dx,dz;
} ScreamerSample;
#include "dm1_modern_tripo_screamer.inc"
#define SCREAMER_POINTS (sizeof(dm1_screamer_samples)/sizeof(dm1_screamer_samples[0]))
int dm1_modern_screamer_material(unsigned index,DM1ModernCreatureMaterial *out){
 if(!out||index>=SCREAMER_POINTS)return 0;
 const ScreamerSample *s=dm1_screamer_samples+index;
 memset(out->emissive,0,sizeof(out->emissive));
 out->baseColor[0]=s->red/65535.0f;
 out->baseColor[1]=s->green/65535.0f;
 out->baseColor[2]=s->blue/65535.0f;
 out->roughness=s->roughness/255.0f;
 out->metallic=s->metallic/255.0f;
 return 1;
}

#include "dm1_modern_tripo_stone_golem.inc"
const DM1ModernCreatureFinish *dm1_modern_creature_finish(int t,unsigned count){
 if(t!=9||count!=sizeof(dm1_stone_golem_finish)/sizeof(*dm1_stone_golem_finish))return NULL;
 return dm1_stone_golem_finish;
}

static const char *const names[27]={
 "Giant Scorpion","Swamp Slime","Giggler","Wizard Eye","Pain Rat","Ruster",
 "Screamer","Rockpile","Ghost","Stone Golem","Mummy","Black Flame","Skeleton",
 "Couatl","Vexirk","Magenta Worm","Trolin","Giant Wasp","Animated Armour",
 "Materializer","Water Elemental","Oitu","Demon","Lord Chaos","Red Dragon",
 "Lord Order","Grey Lord"
};
const char *dm1_modern_creature_name(int t){return t>=0&&t<27?names[t]:0;}

/* ReDMCSB DUNVIEW.C G0219:1630 and F0115:5321-5350. The Wizard
 * Eye has only front and attack images. STARTUP2.C F0460:907-926
 * allocates the D3 and D2 pair for each, in that order. */
int dm1_modern_wizard_eye_pose(int depthIndex,int graphicsId)
{
 static const int front[3]={594,781,780},attack[3]={595,783,782};
 if((unsigned)depthIndex>=3u)return -1;
 return graphicsId==front[depthIndex]?0:graphicsId==attack[depthIndex]?1:-1;
}

int dm1_modern_creature_draw_facing(int type,int facing,int partyFacing,
 int depthIndex,int graphicsId,int mirrored){
 /* ReDMCSB DUNVIEW.C G0219:1627,1642,1645,1650, F0115:5314-5379,5529-5533
  * and STARTUP2.C F0460:907-926.
  * G585 Scorpion, G601 Ruster, G610 Stone Golem, G614 Mummy, G620 Skeleton, G624 Couatl, G632 Worm, G636 Trolin,
  * G644 Animated Armour, G654 Oitu, G658 Demon and G662 Lord Chaos look right.
  * Their derived views retain that orientation. Require the bitmap and F0115 mirror flag before
  * mapping a profile to screen space. */
 static const int scorpion[3]={585,765,764};
 static const int mummy[3]={614,821,820},couatl[3]={624,841,840},worm[3]={632,857,856};
 static const int demon[3]={658,909,908},trolin[3]={636,865,864},oitu[3]={654,901,900};
 static const int ruster[3]={601,795,794};
 static const int golem[3]={610,813,812};
 static const int skeleton[3]={620,833,832};
 static const int armour[3]={644,881,880},chaos[3]={662,917,916};
 const int *profile;
 if(facing<0||facing>3||partyFacing<0||partyFacing>3)return -1;
 switch(type){
  case 0:profile=scorpion;break;
  case 2:{
   /* G0219:1629, F0115:5314-5350. The white eye in G591 looks
    * right. During the map 9 turn F0147 already reports south while
    * the GROUP image still shows the east-facing profile. Follow
    * the selected image through that turn, including its mirror. */
   static const int front[3]={590,775,774},side[3]={591,777,776},back[3]={592,779,778};
   if((unsigned)depthIndex>=3u)return -1;
   if(graphicsId==side[depthIndex])return (partyFacing+(mirrored?3:1))&3;
   if(mirrored)return -1;
   if(graphicsId==front[depthIndex])return (partyFacing+2)&3;
   return graphicsId==back[depthIndex]?partyFacing:-1;
  }
  case 3:
   /* Keep the pupil in view regardless of the GROUP travel direction. */
   return dm1_modern_wizard_eye_pose(depthIndex,graphicsId)<0?-1:((partyFacing+2)&3);
  case 5:profile=ruster;break;
  case 10:
   /* The active direction can lead the indexed GROUP image during a
    * turn. Keep the existing front and rear admission rules. */
   if(graphicsId!=mummy[0]&&graphicsId!=mummy[1]&&graphicsId!=mummy[2])return facing;
   profile=mummy;break;
  case 9:profile=golem;break;
  case 12:profile=skeleton;break;
  case 13:profile=couatl;break;
  case 15:profile=worm;break;
  case 16:profile=trolin;break;
  case 18:profile=armour;break;
  case 21:profile=oitu;break;
  case 22:profile=demon;break;
  case 23:profile=chaos;break;
  /* G0219 holds no side or back picture of Lord Order and the Grey Lord. In
   * the final fusion F0446 only changes the type, so they keep the direction
   * of Lord Chaos and still face the party. */
  case 25:case 26:return (partyFacing+2)&3;
  default:return facing;
 }
 /* F0115:5242,5529 subtracts the member from the camera direction.
  * A northbound creature is on its left-facing profile viewed east. */
 int relative=(partyFacing+4-facing)&3;
 if(!(relative&1))
  return graphicsId==profile[0]||graphicsId==profile[1]||graphicsId==profile[2]?-1:facing;
 if(depthIndex<0||depthIndex>2||graphicsId!=profile[depthIndex]||
    mirrored!=(relative==1))return -1;
 return (partyFacing+(mirrored?3:1))&3;
}

/* sRGB body and accent swatches follow each original sprite's dominant hues.
 * Dark and luminous detail are shared physical materials. */
static const unsigned char colors[27][6]={
 {167,103,34,217,161,42},{54,130,43,69,166,154},{143,70,37,77,145,42},
 {75,139,145,139,137,123},{92,63,51,177,116,94},{101,134,131,144,83,39},
 {111,65,21,32,158,51},{102,99,93,163,155,145},{25,37,29,39,95,41},
 {133,141,156,102,107,116},{196,187,166,231,226,204},{29,25,26,148,55,26},
 {234,232,224,154,158,162},{20,157,31,18,216,231},{141,65,21,139,92,32},
 {158,43,123,136,59,32},{42,55,207,140,68,22},{215,148,33,255,223,46},
 {207,211,217,233,237,247},{227,134,6,255,213,25},{0,0,162,0,0,255},
 {225,118,12,23,188,11},{146,69,32,48,62,151},{73,73,73,146,146,146},
 {190,56,28,246,236,218},{224,224,224,182,182,182},{164,164,164,255,255,255}
};
static float linear(unsigned char c){float x=(float)c/255;return x<=0.04045f?x/12.92f:powf((x+0.055f)/1.055f,2.4f);}
int dm1_modern_creature_material(int t,int m,DM1ModernCreatureMaterial *out){
 if(!out||t<0||t>=27||m<0||m>=4)return 0;
 const DM1ModernCreatureImport *asset=dm1_modern_creature_import(t);
 if(asset&&(unsigned)m<asset->materialCount){*out=asset->materials[m];return 1;}
 memset(out,0,sizeof(*out));
 if(m<2)for(int c=0;c<3;c++)out->baseColor[c]=linear(colors[t][3*m+c]);
 else if(m==2){out->baseColor[0]=0.025f;out->baseColor[1]=0.016f;out->baseColor[2]=0.012f;}
 else {out->baseColor[0]=0.9f;out->baseColor[1]=0.44f;out->baseColor[2]=0.08f;
       out->emissive[0]=0.24f;out->emissive[1]=0.09f;out->emissive[2]=0.01f;}
 if(m==3&&t==0){
  /* G584 and G587 expose the pale cutting teeth below the eyes. */
  out->baseColor[0]=0.79f;out->baseColor[1]=0.763f;out->baseColor[2]=0.654f;
  memset(out->emissive,0,sizeof(out->emissive));
 }
 if(m==2&&t==2){
  out->baseColor[0]=linear(37);out->baseColor[1]=linear(137);out->baseColor[2]=linear(202);
 }
 if(m==2&&t==6){
  out->baseColor[0]=linear(13);out->baseColor[1]=linear(116);out->baseColor[2]=linear(31);
 }
 if(m==3&&t==6){
  /* G603 shows yellow stalks beneath the green crown. */
  out->baseColor[0]=linear(255);out->baseColor[1]=linear(214);out->baseColor[2]=linear(52);
  memset(out->emissive,0,sizeof(out->emissive));
 }
 if(m==3&&t==12){
  /* The Skeleton has empty orbits. Reserve this slot for G619 oak. */
  out->baseColor[0]=linear(137);out->baseColor[1]=linear(58);out->baseColor[2]=linear(20);
  memset(out->emissive,0,sizeof(out->emissive));
 }
 if(m==2&&t==13){
  out->baseColor[0]=0.005f;out->baseColor[1]=0.008f;out->baseColor[2]=0.004f;
 }
 if(m==3&&t==13){
  /* G623 and G626 have gold belly plates below the green scales. */
  out->baseColor[0]=1.0f;out->baseColor[1]=0.71f;out->baseColor[2]=0.018f;
  memset(out->emissive,0,sizeof(out->emissive));
 }
 if(m==2&&t==14){
  out->baseColor[0]=0.005f;out->baseColor[1]=0.003f;out->baseColor[2]=0.004f;
 }
 if(m==3&&t==14){
  /* G627 has two blue slits in the black hood. */
  out->baseColor[0]=0.01f;out->baseColor[1]=0.044f;out->baseColor[2]=1.0f;
  out->emissive[0]=0.008f;out->emissive[1]=0.09f;out->emissive[2]=0.93f;
 }
 if(m==2&&t==15){
  out->baseColor[0]=linear(53);out->baseColor[1]=linear(7);out->baseColor[2]=linear(19);
 }
 if(m==3&&t==15){
  /* The study uses pale enamel for the teeth framing G631 and G634. */
  out->baseColor[0]=linear(240);out->baseColor[1]=linear(236);out->baseColor[2]=linear(221);
  memset(out->emissive,0,sizeof(out->emissive));
 }
 if(m==2&&(t==16||t==21)){
  out->baseColor[0]=0.005f;out->baseColor[1]=0.003f;out->baseColor[2]=0.004f;
 }
 if(m==3&&(t==16||t==21)){
  out->baseColor[0]=0.91f;out->baseColor[1]=0.94f;out->baseColor[2]=1.0f;
  memset(out->emissive,0,sizeof(out->emissive));
 }
 if(m==2&&t==17){
  out->baseColor[0]=0.011f;out->baseColor[1]=0.009f;out->baseColor[2]=0.008f;
 }
 if(m==3&&t==17){
  /* G639-G642 show pale wing veins over the dungeon background. */
  out->baseColor[0]=0.79f;out->baseColor[1]=0.87f;out->baseColor[2]=0.91f;
  memset(out->emissive,0,sizeof(out->emissive));
 }
 if(t==20&&m==2){
  /* ReDMCSB VIDEODRV.C G8175:783, F8160:3543-3560.
   * PC34 G651/G652 use two deep blue replacement colors 9/10
   * on map 10, with saturated blue (14) and white (15) highlights. */
  out->baseColor[0]=linear(0);out->baseColor[1]=linear(0);out->baseColor[2]=linear(130);
 }
 if(t==20&&m==3){
  out->baseColor[0]=0.89f;out->baseColor[1]=0.94f;out->baseColor[2]=1.0f;
  memset(out->emissive,0,sizeof(out->emissive));
 }
 if(m==2&&t==22){
  out->baseColor[0]=linear(38);out->baseColor[1]=linear(33);out->baseColor[2]=linear(52);
 }
 if(m==3&&t==22){
  out->baseColor[0]=1.0f;out->baseColor[1]=0.79f;out->baseColor[2]=0.03f;
  out->emissive[0]=0.68f;out->emissive[1]=0.47f;out->emissive[2]=0.005f;
 }
 if(m==3&&t==24){
  out->baseColor[0]=1.0f;out->baseColor[1]=0.79f;out->baseColor[2]=0.04f;
  out->emissive[0]=0.66f;out->emissive[1]=0.45f;out->emissive[2]=0.01f;
 }
 if(m==3&&t==19){
  out->baseColor[0]=0.017f;out->baseColor[1]=0.37f;out->baseColor[2]=0.76f;
  out->emissive[0]=0.01f;out->emissive[1]=0.13f;out->emissive[2]=0.32f;
 }
 /* PC34 G661/G664. The mask encloses two red eyes.
  * G662 exposes only one eye. */
 if(t==23&&m==2)for(int c=0;c<3;c++)out->baseColor[c]=0.002f;
 if(t==23&&m==3){
  out->baseColor[0]=1.0f;out->baseColor[1]=out->baseColor[2]=0.0f;
  out->emissive[0]=0.32f;out->emissive[1]=out->emissive[2]=0.0f;
 }
 /* G669 has black eyes and G670 has blue eyes. Neither glows. */
 if(m==3&&(t==25||t==26)){
  out->baseColor[0]=out->baseColor[1]=0.002f;
  out->baseColor[2]=t==26?1.0f:0.002f;
  memset(out->emissive,0,sizeof(out->emissive));
 }
 if(m==3&&t==9)for(int c=0;c<3;c++){
  out->baseColor[c]=0.91f;out->emissive[c]=0.65f;
 }
 if(m==3&&t==8){out->baseColor[1]=0.02f;out->emissive[1]=0.005f;}
 out->roughness=m==3?0.23f:m==2?0.62f:0.78f;
 out->metallic=(t==18&&m<2)?0.8f:(t==7||t==9)&&m<2?0.18f:0.0f;
 if(t==0)out->roughness=m<2?0.41f:m==2?0.28f:0.35f;
 if(t==6)out->roughness=m==0?0.86f:m==3?0.67f:0.64f;
 if(t==12&&m==1){out->metallic=0.71f;out->roughness=0.39f;}
 if(t==12&&m==3)out->roughness=0.75f;
 if(t==13)out->roughness=m==0?0.52f:m==1?0.62f:m==2?0.36f:0.51f;
 if(t==14)out->roughness=m==0?0.89f:m==1?0.57f:m==2?0.96f:0.21f;
 if(t==16)out->roughness=m==0?0.71f:m==1?0.81f:0.23f;
 if(t==17)out->roughness=m==2?0.235f:m==3?0.35f:0.46f;
 if(t==19)out->roughness=m==0?0.34f:m==1?0.24f:m==2?0.62f:0.23f;
 if(t==21)out->roughness=m==0?0.36f:m==1?0.51f:m==2?0.21f:0.19f;
 if(t==22)out->roughness=m==0?0.57f:m==1?0.43f:m==2?0.34f:0.23f;
 if(t==23)out->roughness=m==0?0.94f:m==1?0.47f:m==2?0.98f:0.31f;
 if(t==25||t==26)out->roughness=m==0?0.93f:m==1?0.84f:m==2?0.63f:0.23f;
 if(t==24&&m<2)out->roughness=m?0.34f:0.54f;
 if(t==15)out->roughness=m==0?0.46f:m==1?0.68f:m==2?0.92f:0.33f;
 if(t==18&&m<2){
  /* G643-G646 show pale plate and bright blades. */
  if(!m)out->metallic=0.58f;
  out->roughness=m?0.32f:0.36f;
 }
 if(t==18&&m==2)out->roughness=0.74f;
 if(t==18&&m==3){
  /* G643–646 reserve yellow (11) for the hilts. */
  out->baseColor[0]=1;out->baseColor[1]=linear(218);out->baseColor[2]=linear(52);
  memset(out->emissive,0,sizeof(out->emissive));
  out->roughness=0.33f;out->metallic=0.78f;
 }
 if((t==7||t==9||t==10)&&m<2)out->roughness=0.88f;
 if((t==1||t==3)&&m<2)out->roughness=0.28f;
 if(t==20)out->roughness=m==3?0.21f:m==1?0.17f:0.26f;
 return 1;
}

/* Each model owns a contiguous range of parts and rest points. Parts share
 * local index lists. Points with the same displacement share one motion. */
typedef struct { uint32_t point; uint16_t part, count; } BobModel;
typedef struct { uint16_t material, vertices; uint32_t element; uint16_t indices; } BobPart;
typedef struct { int16_t x, y, z; uint16_t motion; } BobPoint;
typedef struct { int16_t lx, ly, lz, hx, hy, hz, ax, ay, az; } BobMotion;
typedef struct { uint8_t parent; float y,z,hitY,hitZ,degrees,hitDegrees; } BobPitch;
#include "dm1_modern_creature_bob.inc"

/* Evaluate the neck and its child jaw once per pose. Each Bob part is
 * rigidly bound to one joint. Apply the child's rotation in the parent's
 * rest space before carrying the whole assembly with the neck. */
typedef struct {float y,z,c,s;} PitchPose;
static void dragon_breath(PitchPose pose[2],float breath,float attack){
 for(unsigned i=0;i<2;i++){
  const BobPitch *joint=dragonJoints+i;
  float weight=i==0?breath:breath*breath;
  float angle=(joint->degrees+attack*(joint->hitDegrees-joint->degrees))*weight*(PI/180.0f);
  pose[i]=(PitchPose){joint->y+attack*(joint->hitY-joint->y),
                     joint->z+attack*(joint->hitZ-joint->z),cosf(angle),sinf(angle)};
 }
}


_Static_assert(sizeof(bobModels) / sizeof(*bobModels) == DM1_MODERN_CREATURE_TYPES,
               "Bob scenes must cover every source creature");

static V position(const DM1ModernCreatureVertex *p){
 return v(p->x,p->y,p->z);
}

static void accumulate(DM1ModernCreatureVertex *p,V n){
 p->nx+=n.x;p->ny+=n.y;p->nz+=n.z;
}

/* Sum the posed face normals after non-rigid displacement. Each caller
 * supplies vertices with cleared normals. */
static void posed_normals(DM1ModernCreatureMesh *m){
 for(unsigned i=0;i<m->indexCount;i+=3){
  DM1ModernCreatureVertex *a=m->vertices+m->indices[i];
  DM1ModernCreatureVertex *b=m->vertices+m->indices[i+1];
  DM1ModernCreatureVertex *c=m->vertices+m->indices[i+2];
  V n=cross(sub(position(b),position(a)),sub(position(c),position(a)));
  accumulate(a,n);accumulate(b,n);accumulate(c,n);
 }
 for(unsigned i=0;i<m->vertexCount;i++){
  DM1ModernCreatureVertex *p=m->vertices+i;
  V n=norm(v(p->nx,p->ny,p->nz));
  p->nx=n.x;p->ny=n.y;p->nz=n.z;
 }
}

/* Fit Bob's horizontal displacements to a ground-anchored affine motion.
 * Imported rest meshes have different topology and no source-compatible rig.
 * The least-squares fit transfers sway and lunge without remapping joints. */
static int pose_import(int type,const DM1ModernCreatureImport *asset,const BobModel *model,
                       float s,float attack,DM1ModernCreatureMesh *m){
 const DM1ModernCreatureMesh *rest=asset->rest;
 unsigned count=0;
 float low=INFINITY,xx=0.0f,xz=0.0f,yy=0.0f;
 if(!rest->vertexCount||!rest->indexCount||
    rest->vertexCount>DM1_MODERN_CREATURE_MAX_VERTICES||
    rest->indexCount>dm1_modern_creature_index_limit(type))return 0;
 for(unsigned i=0;i<model->count;i++)count+=bobParts[model->part+i].vertices;
 for(unsigned i=0;i<count;i++)low=fminf(low,(float)bobPoints[model->point+i].y);
 for(unsigned i=0;i<count;i++){
  const BobPoint *p=bobPoints+model->point+i;
  const BobMotion *motion=bobMotions+p->motion;
  float y=p->y-low;
  xx+=y*(fabsf(s)*(s<0?motion->lx:motion->hx)+attack*motion->ax);
  xz+=y*(fabsf(s)*(s<0?motion->lz:motion->hz)+attack*motion->az);
  yy+=y*y;
 }
 if(!(yy>0))return 0;
 float dx=xx/yy,dz=xz/yy;
 m->shearX=dx;m->shearZ=dz;
 m->vertexCount=rest->vertexCount;m->indexCount=rest->indexCount;
 memcpy(m->indices,rest->indices,m->indexCount*sizeof(*m->indices));
 memcpy(m->vertices,rest->vertices,m->vertexCount*sizeof(*m->vertices));
 for(unsigned i=0;i<m->vertexCount;i++){
  DM1ModernCreatureVertex *p=m->vertices+i;
  p->x+=dx*p->y;p->z+=dz*p->y;
  /* The inverse transpose of the shear preserves the authored normals. */
  V n=norm(v(p->nx,p->ny-dx*p->nx-dz*p->nz,p->nz));
  p->nx=n.x;p->ny=n.y;p->nz=n.z;
 }
 return 1;
}

/* Blend position and normal in bind coordinates, then apply body sway. */
static void apply_pose_delta(DM1ModernCreatureMesh *m,const DM1ModernCreatureImport *asset,
                             unsigned i,const int16_t *d,float k){
 DM1ModernCreatureVertex *p=m->vertices+i;
 p->x+=k*(d[0]+m->shearX*d[1]);
 p->y+=k*d[1];
 p->z+=k*(d[2]+m->shearZ*d[1]);
 const DM1ModernCreatureVertex *rest=asset->rest->vertices+i;
 float x=rest->nx+k*d[3],z=rest->nz+k*d[5];
 V normal=norm(v(x,rest->ny+k*d[4]-m->shearX*x-m->shearZ*z,z));
 p->nx=normal.x;p->ny=normal.y;p->nz=normal.z;
}

/* C012 Bob parts 25–46 contain the paired legs and feet. Assign
 * each complete part to its source side, including condyles that cross
 * the centreline. The left parts use the positive-Z stride control.
 * Outside the paired parts retain the original coordinate convention. */
static unsigned skeleton_hip_control(unsigned sourceVertex,float x)
{
 static const unsigned left[][2]={{1713,1768},{1825,1910},{1997,2038},
     {2081,2122},{2165,2188},{2213,2254},{2297,2446}};
 if(sourceVertex>=1713 && sourceVertex<=2596){
  for(unsigned i=0;i<sizeof(left)/sizeof(*left);i++)
   if(sourceVertex>=left[i][0] && sourceVertex<=left[i][1])return 1;
  return 2;
 }
 return x<0 ? 1u : 2u;
}

static int build_pose(int t,float phase,float attack,int form,
    DM1ModernCreatureMesh *m){
 if(!m)return 0;
 m->vertexCount=m->indexCount=0;
 m->shearX=m->shearZ=0.0f;
 if(t<0||t>=DM1_MODERN_CREATURE_TYPES||!isfinite(phase)||!isfinite(attack))return 0;
 attack=fminf(1.0f,fmaxf(0.0f,attack));
 const BobModel *model=bobModels+t;
 float s=sinf(phase),amount=fabsf(s),lo=INFINITY,hi=-INFINITY;
 const DM1ModernCreatureImport *asset=dm1_modern_creature_import(t);
 if(asset){
  /* These authored attacks already reach forward. Keep only a quarter
   * of the old whole-body lunge. */
  float lunge=(t==1||t==2||t==3||t==4||t==8||t==10||t==11)?0.25f*attack:attack;
  if(!pose_import(t,asset,model,t==5?0.0f:s,lunge,m))return 0;
  if(((t==4||t==10)&&attack>0.0f)||(t==2&&amount>0.0f)){
   /* Bob-authored position and normal offsets share the existing
    * ground-anchored gait. Apply the inverse transpose after blending. */
   unsigned n=t==2?sizeof(dm1_tripo_02_motion)/sizeof(*dm1_tripo_02_motion):
              t==4?sizeof(dm1_tripo_04_motion)/sizeof(*dm1_tripo_04_motion):
                   sizeof(dm1_tripo_10_motion)/sizeof(*dm1_tripo_10_motion);
   float k=(t==2?amount:attack)/BOB_SCALE;
   for(unsigned j=0;j<n;j++){
    unsigned i=t==2?dm1_tripo_02_motion[j].vertex:
               t==4?dm1_tripo_04_motion[j].vertex:dm1_tripo_10_motion[j].vertex;
    if(i>=m->vertexCount)goto fail;
    const int16_t *d=t==2?dm1_tripo_02_motion[j].gait+(s<0?0:6):
                     t==4?dm1_tripo_04_motion[j].delta:dm1_tripo_10_motion[j].delta;
    apply_pose_delta(m,asset,i,d,k);
   }
  }
  if(t==5&&s!=0.0f){
   /* G600 repeats on attack. Keep the shared lunge and apply the two
    * authored tripods independently of it, including claws and feelers. */
   unsigned n=sizeof(dm1_tripo_05_motion)/sizeof(*dm1_tripo_05_motion);
   float k=amount/BOB_SCALE;
   for(unsigned j=0;j<n;j++){
    unsigned i=dm1_tripo_05_motion[j].vertex;
    if(i>=m->vertexCount)goto fail;
    DM1ModernCreatureVertex *p=m->vertices+i;
    const int16_t *d=dm1_tripo_05_motion[j].gait+(s<0?0:3);
    p->x+=k*(d[0]+m->shearX*d[1]);
    p->y+=k*d[1];
    p->z+=k*(d[2]+m->shearZ*d[1]);
   }
   for(unsigned i=0;i<m->vertexCount;i++){
    DM1ModernCreatureVertex *p=m->vertices+i;
    p->nx=p->ny=p->nz=0.0f;
   }
   posed_normals(m);
  }
  if((t==8||t==11)&&attack>0.0f){
   const int16_t (*motion)[3]=t==8?dm1_tripo_08_motion:dm1_tripo_11_motion;
   unsigned n=(t==8?sizeof(dm1_tripo_08_motion):sizeof(dm1_tripo_11_motion))/sizeof(*motion);
   if(n!=m->vertexCount)goto fail;
   const float k=attack/BOB_SCALE;
   for(unsigned j=0;j<n;j++){
    DM1ModernCreatureVertex *p=m->vertices+j;
    const int16_t *d=motion[j];
    p->x+=k*(d[0]+m->shearX*d[1]);
    p->y+=k*d[1];
    p->z+=k*(d[2]+m->shearZ*d[1]);
    if(t==11){
     /* Spread the raised G618 forks from the 53-pixel coal bed
      * to the full 64-pixel frame. Leave the base anchored. */
     float rise=fminf(1.0f,fmaxf(0.0f,(p->y-0.35f)/0.55f));
     float spread=1.0f+attack*rise*(64.0f/53.0f-1.0f);
     p->x*=spread;p->z*=spread;
    }
    p->nx=p->ny=p->nz=0.0f;
   }
   posed_normals(m);
  }
  if(t==8){
   /* G607/G608 taper into a floating tail. Let the lower wisps drift
    * behind the hood, with zero displacement and slope at the waist.
    * Transform normals by the inverse transpose of the local shear. */
   float c=cosf(phase);
   const float waist=0.93f;
   for(unsigned j=0;j<m->vertexCount;j++){
    DM1ModernCreatureVertex *p=m->vertices+j;
    if(p->y>=waist)continue;
    float u=1.0f-p->y/waist;
    float dx=0.084f*s+0.18f*c*(1.0f-u);
    float dz=0.051f*c-0.124f*s*(1.0f-u);
    p->x+=u*u*dx;p->z+=u*u*dz;
    float tx=u*(2.0f*dx-0.18f*c*u)/waist;
    float tz=u*(2.0f*dz+0.124f*s*u)/waist;
    V normal=norm(v(p->nx,p->ny+tx*p->nx+tz*p->nz,p->nz));
    p->nx=normal.x;p->ny=normal.y;p->nz=normal.z;
   }
  }
  if(t==11){
   /* Twist opposing tongues with height, keeping the coals anchored.
    * Apply the inverse transpose after each axis displacement so the
    * baked normals follow the flame throughout its cycle. */
   float u=s*(0.092f/1.8f),w=cosf(phase)*(0.114f/1.8f);
   for(unsigned j=0;j<m->vertexCount;j++){
    DM1ModernCreatureVertex *p=m->vertices+j;
    float offset=u*(3.0f*p->z+p->x);
    p->x+=p->y*offset;
    p->nx/=1.0f+u*p->y;
    p->ny-=offset*p->nx;
    p->nz-=3.0f*u*p->y*p->nx;
    p->z+=w*p->x*p->y;
    p->nx-=w*p->y*p->nz;
    p->ny-=w*p->x*p->nz;
    /* A rising ripple bends the forked tips independently of the
     * lower coal bed. Its first derivative drives the posed normal. */
    if(p->y>0.35f){
     float t=(p->y-0.35f)/1.45f;
     float angle=9.5f*p->y-2.0f*phase;
     float a=sinf(angle),b=cosf(angle);
     p->x+=0.066f*t*t*a;
     p->z+=0.046f*t*t*b;
     p->ny-=0.066f*t*(2.0f*a/1.45f+9.5f*t*b)*p->nx+
            0.046f*t*(2.0f*b/1.45f-9.5f*t*a)*p->nz;
    }
    V normal=norm(v(p->nx,p->ny,p->nz));
    p->nx=normal.x;p->ny=normal.y;p->nz=normal.z;
   }
  }
  /* G606 adds 21 rows above G605. Hold down the Tripo core. Bob
   * parts already account for this as the front courses swing apart. */
  if(t==7&&attack>0.0f){
   unsigned n=sizeof(dm1_tripo_07_motion)/sizeof(*dm1_tripo_07_motion);
   if(n>m->vertexCount)goto fail;
   float rise=1.0f-attack*(21.0f/64.0f);
   for(unsigned j=0;j<m->vertexCount-n;j++){
    DM1ModernCreatureVertex *p=m->vertices+j;
    p->y*=rise;
    V normal=norm(v(p->nx,p->ny/rise,p->nz));
    p->nx=normal.x;p->ny=normal.y;p->nz=normal.z;
   }
   for(unsigned j=0;j<n;j++)
    apply_pose_delta(m,asset,m->vertexCount-n+j,dm1_tripo_07_motion[j],attack/BOB_SCALE);
  }
  /* G589 lashes the siphons upward. G595 swings the crown and opens
   * the slit. Both retain their independent lateral motion on attack. */
  if(t==1||t==3){
   unsigned n=t==1?sizeof(dm1_tripo_01_motion)/sizeof(*dm1_tripo_01_motion):
                   sizeof(dm1_tripo_03_motion)/sizeof(*dm1_tripo_03_motion);
   for(unsigned j=0;j<n;j++){
    unsigned i=t==1?dm1_tripo_01_motion[j].vertex:dm1_tripo_03_motion[j].vertex;
    const int16_t *d=t==1?dm1_tripo_01_motion[j].delta:dm1_tripo_03_motion[j].delta;
    if(i>=m->vertexCount)goto fail;
    m->vertices[i].x+=s*d[0]/BOB_SCALE;
    if(attack>0.0f)apply_pose_delta(m,asset,i,d+1,attack/BOB_SCALE);
   }
  }
  if(t==1&&attack>0.0f){
   /* G589 adds three rows above G588. Keep the mantle grounded at
    * its original height as the uppermost siphon reaches into them. */
   float height=66.0f/(66.0f+3.0f*attack);
   for(unsigned i=0;i<m->vertexCount;i++){
    DM1ModernCreatureVertex *p=m->vertices+i;
    p->y*=height;
    V normal=norm(v(p->nx,p->ny/height,p->nz));
    p->nx=normal.x;p->ny=normal.y;p->nz=normal.z;
   }
  }
  if(t==7 && attack<1.0f){
   /* G607 has no walking frames. Add a small artistic weight shift around
    * the base, keeping the lowest stones fixed and the attack silhouette
    * untouched at full strike. */
   float angle=0.018f*sinf(phase)*(1.0f-attack);
   float c=cosf(angle),sn=sinf(angle);
   /* Twist around the vertical axis to preserve the source height. */
   const float rotation[3][3]={{c,0,sn},{0,1,0},{-sn,0,c}};
   const float origin[3]={0,0,0};
   DM1SkinJoint joints[2]={dm1_skin_joint_identity(),
       dm1_skin_joint_at_pivot(rotation,origin,origin)};
   for(unsigned i=0;i<m->vertexCount;i++){
    DM1ModernCreatureVertex *p=m->vertices+i;
    float w=fminf(1.0f,fmaxf(0.0f,(p->y-0.10f)/0.80f));
    w=w*w*(3.0f-2.0f*w);
    DM1SkinWeights weights={{0,1,0,0},{1.0f-w,w,0,0},2};
    float pos[3]={p->x,p->y,p->z},normal[3]={p->nx,p->ny,p->nz};
    if(!dm1_skin_vertex(joints,2,&weights,pos,normal,pos,normal))goto fail;
    p->x=pos[0];p->y=pos[1];p->z=pos[2];
    p->nx=normal[0];p->ny=normal[1];p->nz=normal[2];
   }
  }
  return 1;
 }
 /* G623–626 each have a separate bank and coil on a common skeleton.
  * The Bob low/high samples carry the profile/rear joints, leaving
  * the regular phase free for a small continuous wingbeat. */
 float wingBeat=0.041f*s;
 if(t==13){
  s=form==DM1_COUATL_PROFILE?-1.0f:form==DM1_COUATL_REAR?1.0f:0.0f;
  amount=fabsf(s);
 }
 /* G610 lowers the hands and G611 reveals a trailing heel.
  * G620 and G621 change the shield, blade and leg stance.
  * G636 and G637 show two different positions of both arms.
  * G644 and G645 also have distinct grips and foot placement.
  * Use Bob's two side samples for the joints and carry the step
  * through all four poses. The upper body follows the lead foot. */
 float stride=0.052f*s;
 /* C012/C016/C018 source gait separates the pelvis and two hip controls.
  * The Bob pose remains the bind shape; these joint translations reproduce
  * the existing ground-weighted stride without changing the source forms. */
 DM1SkinJoint skeletonJoints[3];
 if(t==12||t==16||t==18){
  for(unsigned j=0;j<3;j++)skeletonJoints[j]=dm1_skin_joint_identity();
  skeletonJoints[1].translation[2]=stride;
  skeletonJoints[2].translation[2]=-stride;
 }
 if(t==9){
  s=form==DM1_GOLEM_PROFILE?-1.0f:form==DM1_GOLEM_REAR?1.0f:0.0f;
  amount=fabsf(s);
 }
 if(t==12){
  s=form==DM1_SKELETON_PROFILE?-1.0f:form==DM1_SKELETON_REAR?1.0f:0.0f;
  amount=fabsf(s);
 }
 if(t==16){
  s=form==DM1_TROLIN_PROFILE?-1.0f:form==DM1_TROLIN_REAR?1.0f:0.0f;
  amount=fabsf(s);
 }
 if(t==18){
  s=form==DM1_ARMOUR_PROFILE?-1.0f:form==DM1_ARMOUR_REAR?1.0f:0.0f;
  amount=fabsf(s);
 }
 PitchPose breath[2];
 if(t==24){
  if(model->count!=sizeof(dragonBones)/sizeof(*dragonBones))goto fail;
  dragon_breath(breath,s,attack);
 }
 unsigned sourceBase=0;
 for(unsigned i=0;i<model->count;i++){
  const BobPart *part=bobParts+model->part+i;
  unsigned first=sourceBase;
  sourceBase+=part->vertices;
  if(t==19&&form==DM1_MATERIALIZER_CORE&&part->material!=3)continue;
  if(t==19&&form==DM1_MATERIALIZER_SPARKS&&part->material!=3&&part->material!=1)continue;
  DM1ModernCreatureMaterial material;
  if(!dm1_modern_creature_material(t,part->material,&material))goto fail;
  unsigned base=m->vertexCount;
  if(base+part->vertices>DM1_MODERN_CREATURE_MAX_VERTICES||
     m->indexCount+part->indices>dm1_modern_creature_index_limit(t))goto fail;
  for(unsigned j=0;j<part->vertices;j++){
   const BobPoint *point=bobPoints+model->point+first+j;
   const BobMotion *motion=bobMotions+point->motion;
   DM1ModernCreatureVertex *p=m->vertices+m->vertexCount++;
   memset(p,0,sizeof(*p));
   p->x=(point->x+amount*(s<0?motion->lx:motion->hx)+attack*motion->ax)/BOB_SCALE;
   p->y=(point->y+amount*(s<0?motion->ly:motion->hy)+attack*motion->ay)/BOB_SCALE;
   p->z=(point->z+amount*(s<0?motion->lz:motion->hz)+attack*motion->az)/BOB_SCALE;
   if(t==24 && s!=0.0f){
    for(unsigned bone=dragonBones[i];bone;bone=dragonJoints[bone-1].parent){
     const PitchPose *joint=breath+bone-1;
     float y=p->y-joint->y,z=p->z-joint->z;
     p->y=joint->y+joint->c*y-joint->s*z;
     p->z=joint->z+joint->s*y+joint->c*z;
    }
   }
   if(t==9||t==12||t==16||t==18){
    float leg=fminf(1.0f,fmaxf(0.0f,(0.76f-p->y)*1.8f));
    if(t==12||t==16||t==18){
     DM1SkinWeights weights;
     unsigned hip=t==12?skeleton_hip_control(first+j,p->x):(p->x<0?1u:2u);
     if(!dm1_skin_bind_blend(0,hip,leg,&weights))goto fail;
     float position[3]={p->x,p->y,p->z};
     if(!dm1_skin_vertex(skeletonJoints,3,&weights,position,NULL,position,NULL))goto fail;
     p->x=position[0];p->y=position[1];p->z=position[2];
     /* Retain the source's upper-body twist. Normals are rebuilt below. */
     p->z+=stride*0.4f*(p->y-0.76f)*p->x;
    }else{
     p->z+=stride*(leg*(p->x<0?1.0f:-1.0f)+0.4f*(p->y-0.76f)*p->x);
    }
   }
   if(t==13&&((first>=2183&&first<2623)||first==2782)){
    float hinge=form==DM1_COUATL_FRONT ? -0.042f+0.05f*attack : 0.0f;
    p->y+=wingBeat*fabsf(p->x-hinge);
   }
   if(t==19&&form==DM1_MATERIALIZER_SPARKS&&part->material==1){
    /* G648 shows the front coil paths as sparks. A quarter turn
     * places those paths in the side plane. F0115:5242,5529 mirrors
     * a westward profile seen from north. Keep the orb centred. */
    float x=p->x;p->x=-p->z;p->z=x;
   }
   if(t==6){
    if(first+j>=SCREAMER_POINTS)goto fail;
    const ScreamerSample *sample=dm1_screamer_samples+first+j;
    p->x+=sample->dx/4096.0f;
    p->z+=sample->dz/4096.0f;
   }
   p->material=(uint8_t)part->material;
   p->roughness=material.roughness;
   lo=fminf(lo,p->y);hi=fmaxf(hi,p->y);
  }
  for(unsigned j=0;j<part->indices;j++)
   m->indices[m->indexCount++]=(uint16_t)(base+bobElements[part->element+j]);
 }
 if(hi-lo<0.0001f)goto fail;
 /* Both the articulated strike and whole-body lunge are baked by Bob.
  * Normals follow the resulting gait/strike blend, including non-rigid poses. */
 posed_normals(m);
 float factor=1.8f/(hi-lo);
 for(unsigned i=0;i<m->vertexCount;i++){
  DM1ModernCreatureVertex *p=m->vertices+i;
  p->x*=factor;p->z*=factor;p->y=(p->y-lo)*factor;
  if(dm1_modern_scorpion_shell(t,i)){
   /* Follow the fluted pincer shields and segmented tail in the
    * G584 rest frame. The two claws point in opposite directions. */
   const BobPoint *rest=bobPoints+model->point+i;
   float x=rest->x/BOB_SCALE,y=rest->y/BOB_SCALE,z=rest->z/BOB_SCALE;
   if(i>=1873&&i<2329){
    p->u=9.0f*fabsf(x)-6.0f*z;
    p->v=0.31f*y-0.25f*z;
   }else{
    p->u=7.0f*x+4.0f*z;
    p->v=0.51f*y-0.23f*z;
   }
  }else if(t==6){
   /* Lock the grain to the G603 pose. Wrap the fibres around the trunk
    * and project the crown obliquely to avoid pinching the top. */
   const BobPoint *rest=bobPoints+model->point+i;
   if(p->material==0){
    p->u=0.5f+atan2f(rest->x,rest->z)/(2.0f*PI);
    p->v=rest->y/BOB_SCALE;
   }else{
    p->u=0.5f+(0.35f*rest->x+0.21f*rest->z)/BOB_SCALE;
    p->v=0.12f+(0.42f*rest->y-0.18f*rest->z)/BOB_SCALE;
   }
  }else if(t==9){
   /* Project stone grain once in the Golem's rest frame so the surface
    * stays attached to the club, feet and hands throughout the strike. */
   const BobPoint *rest=bobPoints+model->point+i;
   /* The lower legs have long, nearly planar lateral facets. Turn
    * the projection across the shin so these do not sample one line. */
   float depth=i>=1139&&i<1417?-1.31f:0.698f;
   p->u=0.5f+(1.37f*rest->x+depth*rest->z)/BOB_SCALE;
   p->v=0.11f+(1.24f*rest->y-0.439f*rest->z)/BOB_SCALE;
  }else if(t==12&&p->material==0){
   /* G619–622. Bone grain follows the undeformed skull, ribs and
    * limbs. Oblique axes keep it visible on the sides of the skull. */
   const BobPoint *rest=bobPoints+model->point+i;
   p->u=(rest->x+0.73f*rest->z)/BOB_SCALE;
   p->v=(rest->y-0.37f*rest->z)/BOB_SCALE;
  }else if(t==13&&i<DM1_MODERN_COUATL_COIL){
   /* The 65 sections of the coil each have 16 corners. Keep scales
    * tied to that topology as the neck rises or turns sideways. */
   p->u=(i%16u)/16.0f;
   p->v=0.058f*(i/16u);
  }else if(t==14&&((i>=84&&i<1176)||(i>=2779&&i<3465))){
   /* The face retains the rest UVs. Both hands sample the open palm
    * pose even during flexion. Strike shear affects only model Z. */
   const BobPoint *rest=bobPoints+model->point+i;
   if(i>=2779){
    const BobMotion *open=bobMotions+rest->motion;
    p->u=0.5f+3.0f*(fabsf((rest->x+open->ax)/BOB_SCALE)-0.62f);
    p->v=0.38f+2.7f*((rest->y+open->ay)/BOB_SCALE-1.513f);
   }else{
    p->u=0.5f+2.0f*rest->x/BOB_SCALE;
    p->v=2.0f*(rest->y/BOB_SCALE-1.10f);
   }
  }else if((t==14||t==25||t==26)&&p->material==0){
   /* G627–630 and G669–670. Wrap the weave around the hood and flared robe in
    * the resting Bob pose so the sleeves retain it during casting. */
   const BobPoint *rest=bobPoints+model->point+i;
   p->u=0.5f+atan2f(rest->x,rest->z)/(2.0f*PI);
   p->v=1.5f*rest->y/BOB_SCALE;
  }else if(t==15&&i<DM1_MODERN_WORM_HIDE_VERTICES){
   /* Wrap once per ring. Each whole V unit starts a new fold. */
   p->u=(i%DM1_MODERN_WORM_RING)/(float)DM1_MODERN_WORM_RING;
   p->v=0.25f*(i/DM1_MODERN_WORM_RING);
  }else if(t==16&&p->material==0){
   /* Lock the mottled skin to the rest mesh as the limbs move.
    * The second coordinate follows height above the toes. */
   const BobPoint *rest=bobPoints+model->point+i;
   p->u=(17.0f*rest->x+11.0f*rest->z)/BOB_SCALE;
   p->v=rest->y/BOB_SCALE;
  }else if(dm1_modern_wasp_leg(t,i)){
   /* Measure from foot to knee on each pair of resting Bob legs.
    * The front pair swings up to the wings during G642. */
   float foot=i<1706?1.01f:i<1934?0.74f:0.76f;
   float knee=i<1706?1.72f:i<1934?1.48f:1.65f;
   p->v=(bobPoints[model->point+i].y/BOB_SCALE-foot)/(knee-foot);
  }else if(dm1_modern_wasp_eye(t,i)){
   /* Wrap each compound eye around its own centre in the Bob rest
    * pose. The seam faces the back of the head. */
   const BobPoint *rest=bobPoints+model->point+i;
   float x=fabsf(rest->x/BOB_SCALE)-0.278f,z=rest->z/BOB_SCALE-0.766f;
   p->u=0.5f+atan2f(x,1.14f*z)/(2.0f*PI);
   p->v=rest->y/BOB_SCALE-1.661f;
  }else if(dm1_modern_fluted_plate(t,i)){
   /* Follow the elliptical sections of the original forged plate.
    * The armet is narrower and sits forward of the torso axis. */
   const BobPoint *rest=bobPoints+model->point+i;
   float x=rest->x/BOB_SCALE,z=rest->z/BOB_SCALE;
   z=i>=DM1_MODERN_ARMET_START?z-0.045f:1.55f*z;
   p->u=0.5f+atan2f(x,z)/(2.0f*PI);
   p->v=rest->y/BOB_SCALE;
  }else if(dm1_modern_armour_leg(t,i)){
   /* G645. Undo the resting stride shear and measure depth from
    * the study's hip, knee and ankle line on each leg. */
   const BobPoint *rest=bobPoints+model->point+i;
   float d=rest->x>0?1.0f:-1.0f,y=rest->y/BOB_SCALE;
   float knee=0.064f+d*0.106f,ankle=0.019f+d*0.166f;
   float axis=y>0.658f?knee*(1.16f-y)/0.502f:
                         knee+(ankle-knee)*(0.658f-y)/0.504f;
   p->u=rest->z/BOB_SCALE+d*0.206f*(y-1.16f)-axis;
   p->v=y;
  }else if(t==20&&p->material<3){
   /* G651–652. Sweep two currents across the posed water in Bob units.
    * Each travels a whole number of wavelengths per animation loop. */
   float turn=fmodf(phase,2.0f*PI)/(2.0f*PI);
   p->u=(4.5f*p->x+2.6f*p->z+1.6f*p->y)/factor-turn;
   p->v=(3.1f*p->x-3.8f*p->z+3.0f*p->y)/factor-2.0f*turn;
  }else if(t==21&&p->material==0){
   const BobPoint *rest=bobPoints+model->point+i;
   p->u=(12.0f*rest->x-16.0f*rest->z)/BOB_SCALE;
   p->v=rest->y/BOB_SCALE;
  }else if(t==22&&p->material==0){
   /* G657–660. Bob exports each coiled arm as 19 rings of 9 vertices.
    * Unroll them so the fibres follow the bend through the strike. */
   const BobPoint *rest=bobPoints+model->point+i;
   float x=fabsf(rest->x/BOB_SCALE),y=rest->y/BOB_SCALE,z=rest->z/BOB_SCALE;
   enum { BICEPS=1349, ARMS=BICEPS+2*42, RING=9, ARM=19*RING };
   if(i>=ARMS&&i<ARMS+2*ARM){
    unsigned ringPoint=(i-ARMS)%ARM;
    p->u=(ringPoint%RING)/(float)RING;
    p->v=(ringPoint/RING)*0.075f;
   }else if(i>=BICEPS){
    /* The biceps and haunches slope outwards below their joints. */
    p->u=0.5f+0.65f*(x+0.65f*y+0.47f*z-0.97f);
    p->v=y;
   }else{
    p->u=0.5f+0.55f*(y+0.21f*z-0.6f*x*x-1.32f);
    p->v=x-0.58f*z;
   }
  }else if(t==24&&i<90){
   /* Author the tongue folds in the open G668 jaw. Keep these
    * coordinates on the same vertices as the lower jaw closes. */
   const BobPoint *rest=bobPoints+model->point+i;
   const BobMotion *strike=bobMotions+rest->motion;
   p->u=(rest->x+strike->ax)/BOB_SCALE;
   p->v=(rest->y+strike->ay)/BOB_SCALE;
  }else if(t==24&&p->material==0){
   /* Oblique rest projection keeps the scales fixed on the jaw and
    * tail throughout the roar, including the side of the muzzle. */
   const BobPoint *rest=bobPoints+model->point+i;
   p->u=0.5f+(0.21f*rest->x+0.157f*rest->z)/BOB_SCALE;
   p->v=0.19f+(0.23f*rest->y-0.128f*rest->z)/BOB_SCALE;
  }else{
   p->u=0.5f+atan2f(p->x,p->z)/(2.0f*PI);
   p->v=p->y/1.8f;
  }
 }
 return 1;
fail:
 m->vertexCount=m->indexCount=0;
 return 0;
}

int dm1_modern_couatl_mesh(int form,float phase,DM1ModernCreatureMesh *out){
 if(form!=DM1_COUATL_PROFILE&&form!=DM1_COUATL_REAR)return 0;
 return build_pose(13,phase,0.0f,form,out);
}

int dm1_modern_golem_mesh(int form,float phase,DM1ModernCreatureMesh *out){
 if(form!=DM1_GOLEM_PROFILE&&form!=DM1_GOLEM_REAR)return 0;
 return build_pose(9,phase,0.0f,form,out);
}

int dm1_modern_skeleton_mesh(int form,float phase,DM1ModernCreatureMesh *out){
 if(form!=DM1_SKELETON_PROFILE&&form!=DM1_SKELETON_REAR)return 0;
 return build_pose(12,phase,0.0f,form,out);
}

int dm1_modern_trolin_mesh(int form,float phase,DM1ModernCreatureMesh *out){
 if(form!=DM1_TROLIN_PROFILE&&form!=DM1_TROLIN_REAR)return 0;
 return build_pose(16,phase,0.0f,form,out);
}

int dm1_modern_armour_mesh(int form,float phase,DM1ModernCreatureMesh *out){
 if(form!=DM1_ARMOUR_PROFILE&&form!=DM1_ARMOUR_REAR)return 0;
 return build_pose(18,phase,0.0f,form,out);
}

int dm1_modern_materializer_mesh(int form,float phase,DM1ModernCreatureMesh *out){
 if(form!=DM1_MATERIALIZER_CORE&&form!=DM1_MATERIALIZER_SPARKS)return 0;
 return build_pose(19,phase,0.0f,form,out);
}

int dm1_modern_creature_mesh_build_pose(int t,float phase,float attack,
    DM1ModernCreatureMesh *m){
 return build_pose(t,phase,attack,0,m);
}

int dm1_modern_creature_mesh_build(int type,float phase,DM1ModernCreatureMesh *out){
 return dm1_modern_creature_mesh_build_pose(type,phase,0.0f,out);
}

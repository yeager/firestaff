/* Modern art interpretation of the PC34 C000..C026 roster in
 * ReDMCSB DUNVIEW.C G0219 (also dm1_v1_creature_render_pc34_compat.h).
 * Geometry and colors are authored interpretations of the indexed sprites.
 * They do not replace the source gameplay or visibility owners. */
#include "dm1_modern_creature_mesh.h"
#include <math.h>
#include <string.h>

#define PI 3.14159265358979323846f
typedef struct V {float x,y,z;} V;
static V v(float x,float y,float z){return (V){x,y,z};}
static V add(V a,V b){return v(a.x+b.x,a.y+b.y,a.z+b.z);}
static V sub(V a,V b){return v(a.x-b.x,a.y-b.y,a.z-b.z);}
static V scale(V a,float s){return v(a.x*s,a.y*s,a.z*s);}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V cross(V a,V b){return v(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static V norm(V a){float n=sqrtf(dot(a,a));return n>1e-8f?scale(a,1/n):v(0,1,0);}

static const char *const names[27]={
 "Giant Scorpion","Swamp Slime","Giggler","Wizard Eye","Pain Rat","Ruster",
 "Screamer","Rockpile","Ghost","Stone Golem","Mummy","Black Flame","Skeleton",
 "Couatl","Vexirk","Magenta Worm","Trolin","Giant Wasp","Animated Armour",
 "Materializer","Water Elemental","Oitu","Demon","Lord Chaos","Red Dragon",
 "Lord Order","Grey Lord"
};
const char *dm1_modern_creature_name(int t){return t>=0&&t<27?names[t]:0;}

/* sRGB body and accent swatches follow each original sprite's dominant hues.
 * Dark and luminous detail are shared physical materials. */
static const unsigned char colors[27][6]={
 {128,83,47,193,139,72},{71,112,37,137,165,65},{114,153,51,188,195,94},
 {160,123,83,182,57,38},{129,78,56,183,120,87},{140,83,42,194,125,52},
 {117,79,43,179,128,65},{105,102,92,155,146,127},{126,159,165,180,201,193},
 {100,104,101,156,151,134},{156,136,92,211,190,135},{49,42,58,139,68,82},
 {162,151,116,209,196,151},{64,128,94,186,149,66},{122,92,131,177,142,171},
 {151,48,105,205,83,143},{98,113,51,158,143,72},{157,115,39,216,171,56},
 {111,112,107,171,144,82},{103,106,146,168,155,194},{65,117,144,115,172,184},
 {76,108,62,132,147,73},{139,48,36,195,83,43},{118,33,26,195,128,56},
 {150,46,27,203,86,35},{185,174,128,222,204,131},{125,131,111,186,179,137}
};
static float linear(unsigned char c){float x=(float)c/255;return x<=0.04045f?x/12.92f:powf((x+0.055f)/1.055f,2.4f);}
int dm1_modern_creature_material(int t,int m,DM1ModernCreatureMaterial *out){
 if(!out||t<0||t>=27||m<0||m>=4)return 0;
 memset(out,0,sizeof(*out));
 if(m<2)for(int c=0;c<3;c++)out->baseColor[c]=linear(colors[t][3*m+c]);
 else if(m==2){out->baseColor[0]=0.025f;out->baseColor[1]=0.016f;out->baseColor[2]=0.012f;}
 else {out->baseColor[0]=0.9f;out->baseColor[1]=0.44f;out->baseColor[2]=0.08f;
       out->emissive[0]=0.24f;out->emissive[1]=0.09f;out->emissive[2]=0.01f;}
 out->roughness=m==3?0.23f:m==2?0.62f:0.78f;
 out->metallic=(t==18&&m<2)?0.8f:(t==7||t==9)&&m<2?0.18f:0.0f;
 if(t==1||t==3||t==20)out->roughness=m<2?0.28f:out->roughness;
 return 1;
}

static int tri(DM1ModernCreatureMesh *m,unsigned a,unsigned b,unsigned c){
 if(m->indexCount+3>DM1_MODERN_CREATURE_MAX_INDICES)return 0;
 DM1ModernCreatureVertex *p=m->vertices;
 V pa=v(p[a].x,p[a].y,p[a].z),pb=v(p[b].x,p[b].y,p[b].z),pc=v(p[c].x,p[c].y,p[c].z);
 V n=v(p[a].nx+p[b].nx+p[c].nx,p[a].ny+p[b].ny+p[c].ny,p[a].nz+p[b].nz+p[c].nz);
 if(dot(cross(sub(pb,pa),sub(pc,pa)),n)<0){unsigned tmp=b;b=c;c=tmp;}
 m->indices[m->indexCount++]=(uint16_t)a;m->indices[m->indexCount++]=(uint16_t)b;
 m->indices[m->indexCount++]=(uint16_t)c;return 1;
}
static int vert(DM1ModernCreatureMesh *m,V p,V n,float u,float w,int mat){
 if(m->vertexCount>=DM1_MODERN_CREATURE_MAX_VERTICES)return 0;
 DM1ModernCreatureVertex *o=&m->vertices[m->vertexCount++];n=norm(n);
 *o=(DM1ModernCreatureVertex){p.x,p.y,p.z,n.x,n.y,n.z,u,w,mat==3?0.23f:0.78f,(uint8_t)mat};
 return 1;
}
/* Rounded tapered volume between endpoints. Width and depth lie in the
 * plane perpendicular to the axis. End radii control the taper. */
static int form(DM1ModernCreatureMesh *m,V a,V b,float width,float depth,
                float taper,int mat){
 enum {S=12,R=8};
 V delta=sub(b,a),axis=norm(delta),u=norm(cross(fabsf(axis.z)<0.85f?v(0,0,1):v(1,0,0),axis)),w=cross(axis,u);
 float length=sqrtf(dot(delta,delta));
 if(length<0.00001f||width<=0||depth<=0)return 0;
 unsigned first=m->vertexCount;
 if(!vert(m,a,scale(axis,-1),0.5f,0,mat))return 0;
 for(int r=1;r<R;r++){
  float t=(float)r/R, radius=sinf(PI*t)*(1+(taper-1)*t);
  for(int s=0;s<S;s++){
   float q=2*PI*s/S,cs=cosf(q),sn=sinf(q);
   V p=add(add(a,scale(sub(b,a),t)),add(scale(u,width*radius*cs),scale(w,depth*radius*sn)));
   float derivative=PI*cosf(PI*t)*(1+(taper-1)*t)+sinf(PI*t)*(taper-1);
   V n=add(add(scale(u,cs/width),scale(w,sn/depth)),scale(axis,-derivative/length));
   if(!vert(m,p,n,(float)s/S,t,mat))return 0;
  }
 }
 if(!vert(m,b,axis,0.5f,1,mat))return 0;
 unsigned top=m->vertexCount-1;
 for(unsigned s=0;s<S;s++){
  if(!tri(m,first,first+1+s,first+1+(s+1)%S))return 0;
  for(unsigned r=0;r<R-2;r++){
   unsigned x=first+1+r*S+s,y=first+1+r*S+(s+1)%S;
   if(!tri(m,x,y,x+S)||!tri(m,y,y+S,x+S))return 0;
  }
  unsigned x=first+1+(R-2)*S+s,y=first+1+(R-2)*S+(s+1)%S;
  if(!tri(m,x,y,top))return 0;
 }
 return 1;
}
static int oval(DM1ModernCreatureMesh *m,V c,float x,float y,float z,int mat){
 /* Vertical axis yields local width along X and depth along Z. */
 return form(m,add(c,v(0,-y,0)),add(c,v(0,y,0)),x,z,1,mat);
}
/* Rounded, overlapping joint volumes. Capsule ends extend beyond the
 * joint centers so adjacent bones meet throughout the gait cycle. */
static int limb(DM1ModernCreatureMesh *m,V a,V b,float r,int mat){
 enum {S=12,R=4};
 V delta=sub(b,a),axis=norm(delta);
 float length=sqrtf(dot(delta,delta));
 if(length<0.00001f||r<=0)return 0;
 V u=norm(cross(fabsf(axis.z)<0.85f?v(0,0,1):v(1,0,0),axis)),w=cross(axis,u);
 float along[R]={0.0f,0.27f,0.73f,1.0f};
 float radii[R]={0.86f,1.0f,0.82f,0.66f};
 unsigned first=m->vertexCount;
 if(!vert(m,sub(a,scale(axis,r*0.70f)),scale(axis,-1),0.5f,0,mat))return 0;
 for(int row=0;row<R;row++)for(int side=0;side<S;side++){
  float q=2*PI*side/S,cs=cosf(q),sn=sinf(q);
  V radial=add(scale(u,cs),scale(w,sn));
  V p=add(add(a,scale(delta,along[row])),scale(radial,r*radii[row]));
  V n=add(radial,scale(axis,row==0?-0.42f:row==R-1?0.46f:0.03f));
  if(!vert(m,p,n,(float)side/S,along[row],mat))return 0;
 }
 if(!vert(m,add(b,scale(axis,r*0.55f)),axis,0.5f,1,mat))return 0;
 unsigned top=m->vertexCount-1;
 for(unsigned side=0;side<S;side++){
  unsigned x=first+1+side,y=first+1+(side+1)%S;
  if(!tri(m,first,y,x))return 0;
  for(unsigned row=0;row<R-1;row++){
   unsigned i=x+row*S,j=y+row*S;
   if(!tri(m,i,j,i+S)||!tri(m,j,j+S,i+S))return 0;
  }
  if(!tri(m,x+(R-1)*S,y+(R-1)*S,top))return 0;
 }
 return 1;
}
static int eyes(DM1ModernCreatureMesh *m,float y,float z,float spread,float r){
 return oval(m,v(-spread,y,z),r,r,r,3)&&oval(m,v(spread,y,z),r,r,r,3);
}

static int humanoid(DM1ModernCreatureMesh *m,int t,float s){
 float broad=t==9?1.65f:t==16?1.42f:t==22?1.32f:t==12?0.68f:
             t==2?0.83f:t==14?0.78f:t==25?1.12f:t==26?0.92f:1.0f;
 float lean=t==16?0.18f:t==2?0.12f:t==9?-0.04f:0.0f;
 float stride=t==9?0.09f:t==12?0.28f:t==2?0.30f:0.22f;
 if(t==12){
  if(!limb(m,v(0,0.86f,lean),v(0,1.43f,lean),0.065f,0))return 0;
 } else {
  /* Overlapping pelvis, rib cage and shoulder girdle join the limbs. */
  if(!oval(m,v(0,0.88f,lean),0.23f*broad,0.18f,0.17f,0)||
     !form(m,v(0,0.87f,lean),v(0,1.45f,lean),0.31f*broad,0.21f,1.25f,0)||
     !limb(m,v(-0.25f*broad,1.31f,lean),v(0.25f*broad,1.31f,lean),0.13f,0))return 0;
 }
 if(!limb(m,v(0,1.37f,lean),v(0,1.51f,lean),0.09f,0)||
    !oval(m,v(0,1.59f,lean+0.03f),0.19f,0.22f,0.18f,0)||
    !oval(m,v(0,1.47f,lean+0.07f),0.13f,0.11f,0.13f,0)||
    !eyes(m,1.61f,lean+0.17f,0.085f,0.039f))return 0;
 for(int side=-1;side<=1;side+=2){
  float swing=s*side*stride;
  V hip=v(side*0.14f,0.89f,0),knee=v(side*0.17f,0.48f,swing),
    foot=v(side*0.18f,0.08f,-swing);
  V shoulder=v(side*0.29f*broad,1.33f,lean),
    elbow=v(side*0.43f*broad,1.01f,-swing+lean),
    hand=v(side*0.46f*broad,0.76f,-swing*1.5f+lean);
  float r=t==12?0.066f:t==9?0.19f:t==18?0.15f:0.12f;
  if(!limb(m,v(side*0.10f,0.88f,lean),hip,r*0.95f,0)||
     !limb(m,v(side*0.18f*broad,1.31f,lean),shoulder,r*0.95f,0)||
     !oval(m,knee,r*0.76f,r*0.79f,r*0.76f,0)||
     !oval(m,elbow,r*0.77f,r*0.80f,r*0.77f,0))return 0;
  if(!limb(m,hip,knee,r,0)||!limb(m,knee,foot,r*0.8f,0)||
     !oval(m,add(foot,v(0,0,0.06f)),r,0.08f,0.17f,0)||
     !limb(m,shoulder,elbow,r,0)||!limb(m,elbow,hand,r*0.85f,0)||
     !oval(m,hand,r,r,r,1))return 0;
  if(t==18||t==9||t==23||t==25||t==26){
   if(!oval(m,shoulder,0.18f*broad,0.14f,0.22f,1))return 0;
  }
  if(t==22||t==23){
   if(!limb(m,v(side*0.12f,1.7f,lean),v(side*0.26f,1.92f,lean-0.05f),0.075f,1))return 0;
  }
 }
 if(t==12){
  for(int i=0;i<4;i++)for(int d=-1;d<=1;d+=2){
   float y=1.36f-i*0.105f, w=0.21f-i*0.018f;
   if(!limb(m,v(0,y,-0.05f),v(d*w,y-0.045f,0.04f),0.035f,0)||
      !limb(m,v(d*w,y-0.045f,0.04f),v(0,y-0.07f,0.13f),0.025f,0))return 0;
  }
 }
 if(t==2){
  /* Broad grin and ears distinguish the Giggler from armed humanoids. */
  if(!oval(m,v(0,1.49f,lean+0.17f),0.14f,0.057f,0.045f,2))return 0;
  for(int d=-1;d<=1;d+=2)
   if(!limb(m,v(d*0.15f,1.59f,lean),v(d*0.30f,1.72f,lean-0.05f),0.075f,1))return 0;
 }
 if(t==14){
  if(!oval(m,v(0,1.75f,lean),0.26f,0.065f,0.24f,1)||
     !form(m,v(0,1.75f,lean),v(-0.06f,2.01f,lean-0.06f),0.17f,0.17f,0.35f,0))return 0;
 }
 if(t==18){
  if(!oval(m,v(0,1.23f,0.12f),0.29f,0.20f,0.12f,1)||
     !oval(m,v(0,1.70f,lean),0.21f,0.13f,0.20f,1))return 0;
 }
 if(t==16){
  V grip=v(0.55f*broad,0.73f,lean-s*0.2f);
  if(!limb(m,add(grip,v(0,-0.19f,0)),add(grip,v(0,0.42f,0.13f)),0.047f,1)||
     !oval(m,add(grip,v(0,0.43f,0.13f)),0.12f,0.18f,0.12f,0))return 0;
 }
 if(t==22)for(int d=-1;d<=1;d+=2)
  if(!form(m,v(d*0.16f,1.25f,-0.10f),v(d*0.87f,1.58f+s*0.12f,-0.52f),
           0.21f,0.06f,0.7f,1))return 0;
 if(t==9){
  /* Broad cut-stone blocks on shoulders and brow. */
  for(int d=-1;d<=1;d+=2){
   if(!oval(m,v(d*0.23f,1.35f,0.02f),0.18f,0.15f,0.23f,1)||
      !oval(m,v(d*0.43f,0.98f,-s*d*0.16f),0.17f,0.20f,0.16f,1))return 0;
  }
  if(!oval(m,v(0,1.70f,0.10f),0.19f,0.07f,0.16f,1))return 0;
 }
 if(t==18){
  for(int i=0;i<3;i++)
   if(!oval(m,v(0,0.92f+i*0.13f,0.13f),0.25f,0.04f,0.08f,1))return 0;
  if(!oval(m,v(0,1.52f,0.17f),0.17f,0.06f,0.06f,2))return 0;
 }
 if(t==23||t==25||t==26){
  /* Chaos horns, Order's pointed crown and Grey Lord's ring of rays. */
  if(t==23){
   if(!form(m,v(0,1.48f,0.16f),v(0,1.77f,0.15f),0.11f,0.07f,0.6f,2))return 0;
  } else if(t==25){
   for(int i=-1;i<=1;i++)
    if(!limb(m,v(i*0.11f,1.72f,0.03f),v(i*0.16f,1.95f,0.01f),0.045f,1))return 0;
  } else {
   for(int i=0;i<8;i++){
    float q=2*PI*i/8;
    if(!limb(m,v(0.19f*cosf(q),1.60f+0.19f*sinf(q),-0.09f),
               v(0.34f*cosf(q),1.60f+0.34f*sinf(q),-0.09f),0.035f,1))return 0;
   }
  }
  if(!oval(m,v(0,1.25f,0.19f),0.075f,0.11f,0.045f,3))return 0;
 }
 if(t==10){
  for(int i=0;i<5;i++)
   if(!oval(m,v(0,0.88f+i*0.115f,lean+0.005f),0.30f*broad,0.032f,0.20f,1))return 0;
 }
 if(t==14||t==23||t==25||t==26||t==8||t==19){
  if(!form(m,v(0,1.37f,lean-0.12f),v(0,0.25f,lean-0.27f),0.38f*broad,0.08f,1.3f,1))return 0;
 }
 return 1;
}
static int quadruped(DM1ModernCreatureMesh *m,int t,float s){
 /* Rat has a long muzzle and tail, Ruster plated jaws, Oitu a
  * low multi-legged body and feelers. Each has its own gait. */
 if(t==21){
  if(!form(m,v(0,0.51f,-0.77f),v(0,0.61f,0.58f),0.36f,0.31f,1,0)||
     !oval(m,v(0,0.66f,0.58f),0.30f,0.25f,0.27f,0)||
     !eyes(m,0.72f,0.77f,0.16f,0.07f))return 0;
  for(int d=-1;d<=1;d+=2)for(int j=0;j<3;j++){
   float z=0.36f-j*0.44f, k=s*d*((j&1)?-1:1);
   V a=v(d*0.23f,0.53f,z),b=v(d*0.57f,0.64f+0.13f*k,z-0.13f),
     c=v(d*0.69f,0.08f,z+0.10f*k);
   if(!limb(m,a,b,0.12f,0)||!limb(m,b,c,0.075f,1))return 0;
  }
  for(int d=-1;d<=1;d+=2)
   if(!limb(m,v(d*0.18f,0.73f,0.69f),v(d*0.42f,0.91f+0.12f*s,0.94f),0.07f,1))return 0;
  return 1;
 }
 if(t==5){
  if(!form(m,v(0,0.55f,-0.76f),v(0,0.69f,0.56f),0.28f,0.27f,1,0)||
     !oval(m,v(0,0.68f,0.59f),0.27f,0.19f,0.31f,0)||
     !eyes(m,0.77f,0.71f,0.17f,0.057f))return 0;
  for(int j=0;j<4;j++)
   if(!oval(m,v(0,0.71f,-0.56f+j*0.24f),0.29f,0.13f,0.18f,1))return 0;
  for(int d=-1;d<=1;d+=2)for(int j=0;j<3;j++){
   float z=0.39f-j*0.48f,k=s*d*((j&1)?-1:1);
   if(!limb(m,v(d*0.19f,0.52f,z),v(d*0.48f,0.10f,z+0.12f*k),0.075f,0))return 0;
  }
  for(int d=-1;d<=1;d+=2)
   if(!limb(m,v(d*0.16f,0.65f,0.77f),v(d*0.32f,0.62f,1.02f+0.05f*s),0.085f,1))return 0;
  return 1;
 }
 if(!form(m,v(0,0.53f,-0.62f),v(0,0.61f,0.43f),0.21f,0.22f,1,0)||
    !form(m,v(0,0.63f,0.28f),v(0,0.58f,0.86f),0.17f,0.16f,0.65f,0)||
    !eyes(m,0.68f,0.62f,0.13f,0.048f))return 0;
 for(int d=-1;d<=1;d+=2){
  if(!oval(m,v(d*0.13f,0.80f,0.36f),0.095f,0.16f,0.07f,1))return 0;
  for(int j=0;j<2;j++){
   float z=j?0.29f:-0.39f,k=s*d*(j?1:-1)*0.23f;
   V a=v(d*0.14f,0.56f,z),b=v(d*0.19f,0.29f,z+k),c=v(d*0.20f,0.08f,z-k*0.6f);
   if(!limb(m,a,b,j?0.075f:0.12f,0)||!limb(m,b,c,0.06f,0)||
      !oval(m,add(c,v(0,0,0.05f)),0.07f,0.07f,0.13f,1))return 0;
  }
  if(!limb(m,v(d*0.05f,0.54f,0.72f),v(d*0.05f,0.41f,0.75f),0.035f,1))return 0;
 }
 V tail=v(0,0.51f,-0.54f);
 for(int i=1;i<=4;i++){
  float q=(float)i/4;V b=v(s*q*0.20f,0.49f-0.32f*q,-0.54f-0.67f*q);
  if(!limb(m,tail,b,0.055f-0.025f*q,1))return 0;
  tail=b;
 }
 return 1;
}
static int arthropod(DM1ModernCreatureMesh *m,int t,float s){
 int wasp=t==17;
 if(!form(m,v(0,0.55f,-0.84f),v(0,0.62f,0.40f),0.28f,0.27f,0.85f,0)||
    !oval(m,v(0,0.69f,0.48f),0.29f,0.24f,0.25f,0)||
    !eyes(m,0.75f,0.67f,0.16f,0.085f))return 0;
 for(int side=-1;side<=1;side+=2){
  for(int j=0;j<(wasp?3:4);j++){
   float z=0.36f-j*(wasp?0.32f:0.29f),d=s*side*((j&1)?1:-1)*0.10f;
   V a=v(side*0.15f,0.53f,z),b=v(side*0.51f,0.46f+d,z-0.1f),
     c=v(side*0.70f,0.08f,z+0.07f+d);
   if(!limb(m,a,b,0.065f,1)||!limb(m,b,c,0.046f,0))return 0;
  }
  if(wasp){
   float flap=s*0.20f;
   if(!form(m,v(side*0.10f,0.78f,0.12f),v(side*0.80f,1.26f+flap,-0.47f),
            0.18f,0.035f,0.8f,1)||
      !limb(m,v(side*0.13f,0.82f,0.55f),v(side*0.27f,1.09f,0.70f),0.04f,1))return 0;
  } else {
   V a=v(side*0.17f,0.55f,0.52f),b=v(side*0.50f,0.55f,0.80f),
     c=v(side*0.62f,0.59f,1.0f);
   if(!limb(m,a,b,0.11f,0)||!limb(m,b,c,0.09f,1)||
      !limb(m,c,v(side*0.48f,0.59f,1.12f),0.07f,1))return 0;
  }
 }
 if(!wasp){
  V a=v(0,0.57f,-0.66f);
  for(int i=1;i<=5;i++){
   float q=(float)i/5;
   V b=v(s*0.11f*q,0.60f+0.76f*sinf(q*PI*0.68f),-0.66f-0.55f*sinf(q*PI*0.70f));
   if(!limb(m,a,b,0.13f-q*0.055f,0))return 0;
   a=b;
  }
  if(!limb(m,a,add(a,v(0,-0.20f,0.14f)),0.07f,1))return 0;
 }
 return 1;
}
static int serpent(DM1ModernCreatureMesh *m,int t,float s){
 V a=v(0,0.20f,-0.90f);
 for(int i=1;i<=7;i++){
  float q=(float)i/7;
  V b=v(0.25f*s*sinf(q*PI*2),0.20f+0.85f*q*q,-0.90f+1.50f*q);
  if(!limb(m,a,b,0.10f+0.15f*q,0))return 0;
  a=b;
 }
 if(!oval(m,a,0.25f,0.22f,0.28f,0)||!eyes(m,a.y+0.04f,a.z+0.19f,0.13f,0.06f))return 0;
 if(t==13)for(int d=-1;d<=1;d+=2){
  float flap=0.14f*s;
  if(!form(m,v(d*0.1f,0.65f,0),v(d*0.94f,1.18f+flap,-0.47f),
           0.21f,0.06f,0.9f,1))return 0;
 }
 return 1;
}
static int elemental(DM1ModernCreatureMesh *m,int t,float s){
 if(t==3){
  if(!oval(m,v(0,0.95f,0),0.52f,0.55f,0.44f,0)||
     !oval(m,v(0,0.97f,0.37f),0.32f,0.34f,0.13f,1)||
     !oval(m,v(0,0.97f,0.49f),0.14f,0.18f,0.09f+0.012f*s,3))return 0;
  return 1;
 }
 if(t==1){
  /* Low, spreading slime with uneven lobes and moving surface blisters. */
  if(!oval(m,v(0,0.22f,0),0.72f,0.22f,0.65f,0))return 0;
  for(int i=0;i<7;i++){
   float q=2*PI*i/7;
   if(!oval(m,v(0.52f*cosf(q),0.20f+0.035f*s*sinf(q),0.46f*sinf(q)),
            0.22f,0.17f+0.07f*(i%3),0.24f,0))return 0;
  }
  for(int i=0;i<4;i++){
   float q=2*PI*i/4;
   if(!oval(m,v(0.28f*cosf(q),0.39f+0.06f*s,0.28f*sinf(q)),
            0.14f,0.18f+0.06f*(i%2),0.14f,1))return 0;
  }
  return eyes(m,0.35f,0.50f,0.14f,0.045f);
 }
 if(t==20){
  /* Upright wave crest and curling spray, with a narrow swirling base. */
  if(!form(m,v(0,0.05f,0),v(-0.15f+0.13f*s,1.56f,0),0.49f,0.32f,0.65f,0))return 0;
  for(int d=-1;d<=1;d+=2){
   V a=v(d*0.22f,0.55f,0),b=v(d*0.62f,0.93f+0.12f*s*d,0.10f),
     c=v(d*0.47f,1.17f+0.12f*s*d,0.23f);
   if(!form(m,a,b,0.15f,0.14f,1,0)||!form(m,b,c,0.12f,0.11f,0.5f,1)||
      !oval(m,add(c,v(0,0.12f,0)),0.055f,0.09f,0.055f,1))return 0;
  }
  return eyes(m,1.08f,0.25f,0.14f,0.05f);
 }
 if(t==11){
  /* Black Flame is an upward licking, branching flame without limbs. */
  if(!form(m,v(0,0.10f,0),v(0.22f*s,1.85f,0),0.40f,0.30f,0.45f,0))return 0;
  for(int d=-1;d<=1;d+=2)for(int j=0;j<2;j++){
   float z=j?0.12f:-0.12f;
   V a=v(d*(0.10f+j*0.06f),0.44f,z),b=v(d*(0.42f+j*0.10f)+s*0.11f,
       1.06f+j*0.30f,z);
   if(!form(m,a,b,0.15f,0.13f,0.35f,0)||
      !form(m,b,add(b,v(-d*0.10f+0.08f*s,0.26f,0)),0.07f,0.07f,0.2f,1))return 0;
  }
  return oval(m,v(0,0.70f,0.22f),0.11f,0.24f,0.065f,1);
 }
 if(t==8){
  /* A hooded apparition trails into a wispy hem. Arms drift independently. */
  if(!form(m,v(0.18f*s,0.06f,-0.10f),v(0,1.40f,0),0.36f,0.24f,1.4f,0)||
     !oval(m,v(0,1.53f,0),0.23f,0.27f,0.22f,0)||
     !oval(m,v(0,1.54f,0.17f),0.15f,0.19f,0.06f,2)||
     !eyes(m,1.56f,0.22f,0.067f,0.035f))return 0;
  for(int d=-1;d<=1;d+=2){
   V a=v(d*0.24f,1.24f,0),b=v(d*0.46f,1.04f+0.13f*s*d,0.10f),
     c=v(d*0.55f,1.14f+0.17f*s*d,0.28f);
   if(!form(m,a,b,0.12f,0.12f,1,0)||!limb(m,b,c,0.09f,0)||
      !oval(m,c,0.09f,0.10f,0.09f,1)||
      !form(m,v(d*0.19f,0.54f,0),v(d*0.28f+0.12f*s,0.12f,0),0.09f,0.09f,0.3f,1))return 0;
  }
  return 1;
 }
 if(t==19){
  /* Materializer has detached mask, chest and hovering claw segments. */
  if(!oval(m,v(0,1.55f+0.06f*s,0),0.22f,0.23f,0.20f,1)||
     !eyes(m,1.59f+0.06f*s,0.18f,0.09f,0.055f)||
     !form(m,v(0,0.72f,0),v(0,1.28f,0),0.27f,0.19f,1.2f,0))return 0;
  for(int d=-1;d<=1;d+=2){
   V hand=v(d*0.49f,0.96f+0.15f*s*d,0.18f);
   if(!oval(m,v(d*0.36f,1.24f,0),0.15f,0.12f,0.16f,1)||
      !oval(m,hand,0.10f,0.12f,0.09f,0))return 0;
   for(int j=-1;j<=1;j++)
    if(!limb(m,add(hand,v(j*0.04f,-0.05f,0)),
               add(hand,v(j*0.07f,-0.21f,0.08f)),0.035f,1))return 0;
  }
  for(int j=0;j<3;j++)
   if(!oval(m,v(0,0.23f+j*0.16f,0),0.06f+j*0.035f,0.045f,0.06f+j*0.035f,1))return 0;
  return 1;
 }
 return 0;
}
static int mineral_plant(DM1ModernCreatureMesh *m,int t,float s){
 if(t==7){
  for(int i=0;i<8;i++){
   float a=2*PI*i/5,rad=i<5?0.33f:0.13f;
   V c=v(rad*cosf(a),i<5?0.22f:0.48f,rad*sinf(a));
   if(!oval(m,c,0.25f,0.20f+(i%2)*0.06f,0.24f,i%2))return 0;
  }
  return 1;
 }
 /* Screamer trunk and branching crown. */
 if(!form(m,v(0,0.03f,0),v(0,1.25f,0),0.29f,0.29f,1.1f,0))return 0;
 for(int i=0;i<7;i++){
  float a=2*PI*i/7;
  V end=v(0.46f*cosf(a),1.48f+0.12f*s*sinf(a),0.46f*sinf(a));
  if(!limb(m,v(0,0.90f,0),end,0.13f,0)||
     !oval(m,end,0.21f,0.17f,0.21f,1))return 0;
 }
 return eyes(m,0.82f,0.23f,0.12f,0.055f);
}
static int dragon(DM1ModernCreatureMesh *m,float s){
 if(!form(m,v(0,0.63f,-0.75f),v(0,0.84f,0.43f),0.36f,0.37f,1,0)||
    !limb(m,v(0,0.81f,0.26f),v(0,1.18f,0.60f),0.23f,0)||
    !oval(m,v(0,1.21f,0.71f),0.24f,0.23f,0.32f,0)||
    !oval(m,v(0,1.12f,0.93f),0.19f,0.13f,0.25f,1)||
    !eyes(m,1.26f,0.88f,0.17f,0.063f))return 0;
 for(int d=-1;d<=1;d+=2){
  if(!limb(m,v(d*0.14f,1.38f,0.65f),v(d*0.30f,1.63f,0.52f),0.07f,1)||
     !form(m,v(d*0.15f,0.95f,0.05f),v(d*1.08f,1.50f+0.22f*s,-0.55f),
           0.29f,0.06f,0.8f,1))return 0;
  for(int j=0;j<2;j++){
   float z=j?0.35f:-0.42f;
   if(!limb(m,v(d*0.23f,0.65f,z),v(d*0.45f,0.13f,z+s*d*0.08f),0.15f,0)||
      !oval(m,v(d*0.45f,0.10f,z+0.09f),0.14f,0.09f,0.20f,1))return 0;
  }
 }
 V a=v(0,0.66f,-0.60f);
 for(int i=1;i<=4;i++){
  float q=(float)i/4;V b=v(s*0.22f*q,0.65f-0.32f*q,-0.60f-0.78f*q);
  if(!limb(m,a,b,0.16f*(1-q)+0.04f,0))return 0;
  a=b;
 }
 for(int i=0;i<4;i++)
  if(!limb(m,v(0,0.95f,-0.53f+i*0.22f),v(0,1.16f,-0.53f+i*0.22f),0.07f,1))return 0;
 return 1;
}
int dm1_modern_creature_mesh_build(int t,float phase,DM1ModernCreatureMesh *m){
 int ok=0;float s;
 if(!m)return 0;
 m->vertexCount=m->indexCount=0;
 if(t<0||t>=27||!isfinite(phase))return 0;
 s=sinf(phase);
 switch(t){
 case 0:case 17:ok=arthropod(m,t,s);break;
 case 1:case 3:case 8:case 11:case 19:case 20:ok=elemental(m,t,s);break;
 case 4:case 5:case 21:ok=quadruped(m,t,s);break;
 case 6:case 7:ok=mineral_plant(m,t,s);break;
 case 13:case 15:ok=serpent(m,t,s);break;
 case 24:ok=dragon(m,s);break;
 default:ok=humanoid(m,t,s);break;
 }
 if(!ok||!m->vertexCount){m->vertexCount=m->indexCount=0;return 0;}
 float lo=m->vertices[0].y,hi=lo;
 for(unsigned i=1;i<m->vertexCount;i++){
  lo=fminf(lo,m->vertices[i].y);hi=fmaxf(hi,m->vertices[i].y);
 }
 if(hi-lo<0.0001f){m->vertexCount=m->indexCount=0;return 0;}
 float factor=1.8f/(hi-lo);
 for(unsigned i=0;i<m->vertexCount;i++){
  m->vertices[i].x*=factor;m->vertices[i].z*=factor;
  m->vertices[i].y=(m->vertices[i].y-lo)*factor;
 }
 return 1;
}

int dm1_modern_creature_mesh_build_pose(int type,float phase,float attack,
    DM1ModernCreatureMesh *out){
 if(!isfinite(attack)){
  if(out)out->vertexCount=out->indexCount=0;
  return 0;
 }
 if(!dm1_modern_creature_mesh_build(type,phase,out))return 0;
 if(attack<=0)return 1;
 /* Lean the upper body into the strike while keeping ground contact fixed.
  * The inverse transpose of the shear also transforms the surface normals. */
 float shear=fminf(attack,1.0f)*((type==0||type==17||type==4||type==5||
                                  type==21||type==24)?0.18f:0.29f);
 for(unsigned i=0;i<out->vertexCount;i++){
  DM1ModernCreatureVertex *p=out->vertices+i;
  p->z+=shear*p->y;
  V n=norm(v(p->nx,p->ny-shear*p->nz,p->nz));
  p->nx=n.x;p->ny=n.y;p->nz=n.z;
 }
 return 1;
}

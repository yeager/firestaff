#include "dm1_modern_item_mesh.h"
#include "dm1_modern_scene.h"
#include "dm1_modern_focus.h"
#include "dm1_modern_creature_transform.h"
#include "dm1_modern_longitude.h"
#include "dm1_modern_environment_sample.h"
#include "dm1_modern_contact_footprint.h"
#include "dm1_modern_mail_detail.h"
#include "dm1_modern_cloth_detail.h"
#include "dm1_modern_dof.h"
#include "dm1_modern_atmosphere.h"
#include "dm1_modern_skin_detail.h"
#include "dm1_modern_caban.h"
#include "dm1_modern_stage.h"
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdatomic.h>
#include <string.h>
#include <time.h>
#ifdef FIRESTAFF_DM1_PARALLEL_SCENE
#include <SDL3/SDL.h>
#endif

int dm1_modern_stage_enabled;
static struct {const char *name;double ms;int marks;} stageRows[48];
static double stageLast;

static double stage_now(void)
{
 struct timespec now;
 timespec_get(&now,TIME_UTC);
 return now.tv_sec*1e3+now.tv_nsec*1e-6;
}

void dm1_modern_stage_reset(int enabled)
{
 memset(stageRows,0,sizeof(stageRows));
 dm1_modern_stage_enabled=enabled;
 stageLast=stage_now();
}

void dm1_modern_stage_add(const char *name)
{
 double now=stage_now();
 for(unsigned i=0;i<sizeof(stageRows)/sizeof(stageRows[0]);i++)
  if(!stageRows[i].name||!strcmp(stageRows[i].name,name)){
   stageRows[i].name=name;stageRows[i].ms+=now-stageLast;stageRows[i].marks++;
   break;
  }
 stageLast=now;
}

const char *dm1_modern_stage_get(int index,double *milliseconds,int *marks)
{
 if(index<0||index>=(int)(sizeof(stageRows)/sizeof(stageRows[0]))||!stageRows[index].name)return NULL;
 *milliseconds=stageRows[index].ms;*marks=stageRows[index].marks;
 return stageRows[index].name;
}

int dm1_modern_creature_focus(const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,float *distance,int *verifiedEye)
{
 const Dm1ModernPrimitive *target;
 float nearest,fx,fz;
 if(distance)*distance=0.0f;
 if(verifiedEye)*verifiedEye=0;
 if(!distance)return 0;
 target=dm1_modern_dof_target(scene,camera,&nearest);
 if(!target)return 0;
 fx=cosf(camera->yawRadians);fz=sinf(camera->yawRadians);
 *distance=nearest;
 /* Only explicitly modelled eye vertices define an eye plane. */
 /* Eyes on a rear view are hidden by the head. Use the source center
  * when the camera is behind the posed creature. */
 static const float facingX[4]={0,1,0,-1},facingZ[4]={-1,0,1,0};
 unsigned facing=target->sourceCreatureFacing&3u;
 float toX=camera->x-target->x,toZ=camera->z-target->z;
 float front=toX*facingX[facing]+toZ*facingZ[facing];
 if(target->sourceCreatureMesh&&dm1_modern_has_creature_eyes(target->sourceCreatureType)&&
    front>=-0.15f*sqrtf(toX*toX+toZ*toZ)){
  const DM1ModernCreatureMesh *mesh=dm1_creature_draw_mesh(target,
       target->creaturePhase,target->creatureAttack);
  if(mesh){
   float scale=dm1_creature_pose_horizontal_scale(mesh,target->width,
                              target->height,target->sourceCreatureType);
   float sum=0.0f;unsigned count=0;
   for(unsigned i=0;i<mesh->vertexCount;i++)
    if(dm1_modern_creature_eye(target->sourceCreatureType,i)){
    float pos[3],normal[3];
    dm1_creature_transform(target,&mesh->vertices[i],scale,pos,normal);
    sum+=(pos[0]-camera->x)*fx+(pos[2]-camera->z)*fz;count++;
   }
   if(count&&sum/count>0.1f){
    *distance=sum/count;if(verifiedEye)*verifiedEye=1;
   }
  }
 }
 return 1;
}

static float limit(float x,float a,float b){return x<a?a:(x>b?b:x);}
static float dot(const float a[3],const float b[3]){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
static void unit(float a[3]){float d=sqrtf(dot(a,a));if(d>0.00001f){a[0]/=d;a[1]/=d;a[2]/=d;}}

int dm1_modern_source_detail_build(uint8_t *detail,unsigned detailStride,
    const uint8_t *owner,unsigned ownerStride,const uint8_t *indexed,
    unsigned indexedStride,const uint8_t palette[256][3]){
 unsigned luma[256],sum[4]={0},count[4]={0};
 if(!detail||!owner||!indexed||!palette||detailStride<224u||
    ownerStride<224u||indexedStride<224u)return 0;
 for(unsigned i=0;i<256u;i++)
  luma[i]=(54u*palette[i][0]+183u*palette[i][1]+19u*palette[i][2]+128u)>>8;
 for(unsigned y=0;y<136u;y++)for(unsigned x=0;x<224u;x++){
  unsigned id=owner[(size_t)y*ownerStride+x];
  if(id>3u)return 0;
  if(id){sum[id]+=luma[indexed[(size_t)y*indexedStride+x]];count[id]++;}
 }
 for(unsigned y=0;y<136u;y++)for(unsigned x=0;x<224u;x++){
  unsigned id=owner[(size_t)y*ownerStride+x],value=128u;
  if(id&&sum[id]&&count[id]){
   float ratio=(float)(luma[indexed[(size_t)y*indexedStride+x]]*count[id])/
               (float)sum[id];
   float scale=fminf(1.30f,fmaxf(0.70f,1.0f+0.35f*(ratio-1.0f)));
   value=(unsigned)(scale*128.0f+0.5f);
  }
  detail[(size_t)y*detailStride+x]=(uint8_t)value;
 }
 return 1;
}

int dm1_modern_source_luminance_build(uint8_t *luminance,unsigned stride,
    const uint8_t *owner,unsigned ownerStride,const uint8_t *indexed,
    unsigned indexedStride,const uint8_t palette[256][3]){
 uint8_t values[256];
 if(!luminance||!owner||!indexed||!palette||stride<224u||
    ownerStride<224u||indexedStride<224u)return 0;
 for(unsigned i=0;i<256u;i++)
  values[i]=(uint8_t)((54u*palette[i][0]+183u*palette[i][1]+
                       19u*palette[i][2]+128u)>>8);
 for(unsigned y=0;y<136u;y++)for(unsigned x=0;x<224u;x++){
  unsigned id=owner[(size_t)y*ownerStride+x];
  if(id>3u)return 0;
  luminance[(size_t)y*stride+x]=id?values[indexed[(size_t)y*indexedStride+x]]:0u;
 }
 return 1;
}

/* Invert the presenter's ACES curve for a neutral display luminance. */
static float source_luminance_hdr(unsigned value){
 float y=powf((float)value/255.0f,2.2f);
 float a=2.51f-2.43f*y,b=0.03f-0.59f*y;
 return (-b+sqrtf(b*b+4.0f*a*0.14f*y))/(2.0f*a);
}

static void calibrate_source_luminance(float rgb[3],float target){
 float luma=0.2126f*rgb[0]+0.7152f*rgb[1]+0.0722f*rgb[2];
 float gain=limit(0.5f+0.5f*target/fmaxf(luma,0.00001f),0.6f,1.6f);
 for(int c=0;c<3;c++)rgb[c]*=gain;
}

static int source_pixel_scale(const Dm1ModernFrame *frame){
 return frame?dm1_modern_source_pixel_scale(frame->width,frame->height):0;
}

static const uint8_t *texel(const Dm1ModernTexture *t,float u,float v){
 int x,y;
 if(!t->rgba8||t->width<1||t->height<1||t->strideBytes<t->width*4)return NULL;
 u-=floorf(u);v-=floorf(v);x=(int)(u*t->width);y=(int)(v*t->height);
 if(x>=t->width)x=t->width-1;
 if(y>=t->height)y=t->height-1;
 return t->rgba8+(size_t)y*t->strideBytes+x*4;
}

/* Match the GPU's repeating linear material sampler for static surfaces. */
static const uint8_t *texel_linear(const Dm1ModernTexture *t,float u,float v,
                                   uint8_t sample[4]){
 if(!t->rgba8||t->width<1||t->height<1||t->strideBytes<t->width*4)return NULL;
 float x=(u-floorf(u))*t->width-0.5f,y=(v-floorf(v))*t->height-0.5f;
 int x0=(int)floorf(x),y0=(int)floorf(y);
 float tx=x-x0,ty=y-y0,values[4]={0};
 for(int j=0;j<2;j++)for(int i=0;i<2;i++){
  int xx=(x0+i+t->width)%t->width,yy=(y0+j+t->height)%t->height;
  float weight=(i?tx:1.0f-tx)*(j?ty:1.0f-ty);
  const uint8_t *p=t->rgba8+(size_t)yy*t->strideBytes+xx*4;
  for(int c=0;c<4;c++)values[c]+=weight*p[c];
 }
 for(int c=0;c<4;c++)sample[c]=(uint8_t)limit(values[c]+0.5f,0.0f,255.0f);
 return sample;
}

static float point_shadow_ray(const Dm1ModernScene *s,float dx,float dz){
 float px=s->pointLightPosition[0],pz=s->pointLightPosition[2];
 float radius=s->pointLightRadius;
 int x=(int)floorf(px),z=(int)floorf(pz),stepX=dx>=0.0f?1:-1,stepZ=dz>=0.0f?1:-1;
 float nextX=fabsf(dx)>0.00001f?((stepX>0?x+1.0f:(float)x)-px)/dx:1.0e30f;
 float nextZ=fabsf(dz)>0.00001f?((stepZ>0?z+1.0f:(float)z)-pz)/dz:1.0e30f;
 float deltaX=fabsf(dx)>0.00001f?fabsf(1.0f/dx):1.0e30f;
 float deltaZ=fabsf(dz)>0.00001f?fabsf(1.0f/dz):1.0e30f;
 float distance=0.0f;
 int step;
 for(step=0;step<DM1_MODERN_GRID_SIZE*2+2;step++){
  if(x<0||z<0||x>=DM1_MODERN_GRID_SIZE||z>=DM1_MODERN_GRID_SIZE)return radius;
  if(s->solid[z][x])return distance;
  if(nextX<nextZ){distance=nextX;x+=stepX;nextX+=deltaX;}
  else{distance=nextZ;z+=stepZ;nextZ+=deltaZ;}
  if(distance>=radius)return radius;
 }
 return radius;
}

static void point_shadow_build(const Dm1ModernScene *s,
                               float depth[DM1_MODERN_POINT_SHADOW_BINS]){
 int i;
 for(i=0;i<DM1_MODERN_POINT_SHADOW_BINS;i++){
  float angle=((i+0.5f)/DM1_MODERN_POINT_SHADOW_BINS-0.5f)*6.2831853f;
  depth[i]=point_shadow_ray(s,cosf(angle),sinf(angle));
 }
}

static float point_shadow_visibility(const Dm1ModernScene *s,const float *depth,
                                      const float position[3]){
 float dx=position[0]-s->pointLightPosition[0];
 float dz=position[2]-s->pointLightPosition[2];
 float distance=sqrtf(dx*dx+dz*dz);
 float angle=dm1_modern_longitude(dx,dz);
 float offset=fmaxf(0.0f,fminf(s->pointShadowSoftnessRadians,0.12f))/6.2831853f;
 int taps=offset>0.0f?3:1,k;
 float visibility=0.0f;
 for(k=0;k<taps;k++){
  float u=angle+(k-1)*offset;
  int index;
  if(taps==1)u=angle;
  u-=floorf(u);
  index=(int)(u*DM1_MODERN_POINT_SHADOW_BINS);
  if(index>=DM1_MODERN_POINT_SHADOW_BINS)index=0;
  visibility+=distance<=depth[index]+0.035f?1.0f:0.0f;
 }
 return visibility/taps;
}

static void environment(const Dm1ModernScene *s,const float direction[3],float out[3]){
 dm1_modern_environment_sample(&s->environment,s->environmentColor,direction,out);
}

static float specular_radical_inverse(unsigned bits){
 float result=0.0f,scale=0.5f;
 while(bits){result+=(bits&1u)*scale;bits>>=1;scale*=0.5f;}
 return result;
}

static void specular_ggx_half(float u,float v,float rough,float half[3]){
 float alpha=rough*rough,alpha2=alpha*alpha;
 float angle=6.2831853f*u;
 float cosTheta=sqrtf((1.0f-v)/(1.0f+(alpha2-1.0f)*v));
 float sinTheta=sqrtf(fmaxf(0.0f,1.0f-cosTheta*cosTheta));
 half[0]=cosf(angle)*sinTheta;
 half[1]=sinf(angle)*sinTheta;
 half[2]=cosTheta;
}

/* Match the optional GPU environment prefilter's 64-sample GGX contract.
 * This work is done only when the caller explicitly builds a cache. */
static void specular_prefilter(const Dm1ModernEnvironment *environmentImage,
 const float fallback[3],float u,float v,float rough,float out[3]){
 float normal[3],tangent[3],bitangent[3],weight=0.0f;
 float phi=(u-0.5f)*6.2831853f,theta=v*3.14159265f;
 int i,c;
 normal[0]=cosf(phi)*sinf(theta);
 normal[1]=cosf(theta);
 normal[2]=sinf(phi)*sinf(theta);
 tangent[0]=-sinf(phi);tangent[1]=0.0f;tangent[2]=cosf(phi);
 bitangent[0]=normal[1]*tangent[2];
 bitangent[1]=-sinf(theta);
 bitangent[2]=-normal[1]*tangent[0];
 out[0]=out[1]=out[2]=0.0f;
 for(i=0;i<64;i++){
  float half[3],worldHalf[3],direction[3],radiance[3];
  float dotNH,dotNL;
  specular_ggx_half((i+0.5f)/64.0f,
      specular_radical_inverse((unsigned)i),rough,half);
  for(c=0;c<3;c++)worldHalf[c]=tangent[c]*half[0]+
      bitangent[c]*half[1]+normal[c]*half[2];
  dotNH=dot(normal,worldHalf);
  for(c=0;c<3;c++)direction[c]=2.0f*dotNH*worldHalf[c]-normal[c];
  dotNL=dot(direction,normal);
  if(dotNL<=0.0f)continue;
  dm1_modern_environment_sample(environmentImage,fallback,direction,radiance);
  for(c=0;c<3;c++)out[c]+=radiance[c]*dotNL;
  weight+=dotNL;
 }
 if(weight>0.0f)for(c=0;c<3;c++)out[c]/=weight;
}

static void diffuse_irradiance_texel(const Dm1ModernEnvironment *env,
 float u,float v,float out[3]){
 float normal[3],tangent[3],bitangent[3],theta=v*3.14159265f;
 int i,c;
 normal[0]=cosf((u-0.5f)*6.2831853f)*sinf(theta);
 normal[1]=cosf(theta);
 normal[2]=sinf((u-0.5f)*6.2831853f)*sinf(theta);
 tangent[0]=-normal[2];tangent[1]=0.0f;tangent[2]=normal[0];
 {float length=sqrtf(tangent[0]*tangent[0]+tangent[2]*tangent[2]);
  if(length<0.0001f){tangent[0]=1.0f;tangent[2]=0.0f;}
  else{tangent[0]/=length;tangent[2]/=length;}}
 bitangent[0]=normal[1]*tangent[2];
 bitangent[1]=normal[2]*tangent[0]-normal[0]*tangent[2];
 bitangent[2]=-normal[1]*tangent[0];
 out[0]=out[1]=out[2]=0.0f;
 for(i=0;i<32;i++){
  float radius=sqrtf((i+0.5f)/32.0f);
  float height=sqrtf(fmaxf(0.0f,1.0f-radius*radius));
  float angle=6.2831853f*specular_radical_inverse((unsigned)i);
  float direction[3],radiance[3];
  for(c=0;c<3;c++)direction[c]=normal[c]*height+
      radius*(tangent[c]*cosf(angle)+bitangent[c]*sinf(angle));
  { const float black[3]={0,0,0};
    dm1_modern_environment_sample(env,black,direction,radiance); }
  for(c=0;c<3;c++)out[c]+=radiance[c]/32.0f;
 }
}

/* Split-sum BRDF integration matches the optional GPU's 64x64 lookup. */
static void specular_integrate_brdf(float ndotv,float rough,float out[2]){
 float view[3]={sqrtf(fmaxf(0.0f,1.0f-ndotv*ndotv)),0.0f,ndotv};
 int i;out[0]=out[1]=0.0f;
 for(i=0;i<128;i++){
  float half[3],light[3],vl,nl,nh,g,visibility,fresnel;
  float k=rough*rough*0.5f;
  specular_ggx_half((i+0.5f)/128.0f,
      specular_radical_inverse((unsigned)i),rough,half);
  vl=fmaxf(view[0]*half[0]+view[2]*half[2],0.0f);
  light[0]=2.0f*vl*half[0]-view[0];
  light[1]=2.0f*vl*half[1];light[2]=2.0f*vl*half[2]-view[2];
  nl=light[2];nh=fmaxf(half[2],0.001f);
  if(nl<=0.0f)continue;
  g=(ndotv/(ndotv*(1.0f-k)+k))*(nl/(nl*(1.0f-k)+k));
  visibility=g*vl/(nh*ndotv+0.0001f);
  fresnel=powf(1.0f-vl,5.0f);
  out[0]+=(1.0f-fresnel)*visibility/128.0f;
  out[1]+=fresnel*visibility/128.0f;
 }
}

int dm1_modern_specular_environment_build(Dm1ModernSpecularEnvironment *owned,
 const Dm1ModernEnvironment *environmentImage,const float fallbackRgb[3]){
 Dm1ModernSpecularEnvironment replacement={0};
 int level,x,y,c,total=0;
 if(!owned||!environmentImage||!fallbackRgb||
    !environmentImage->linearRgb||environmentImage->width<1||
    environmentImage->width>4096||environmentImage->height<1||
    environmentImage->height>2048||
    environmentImage->strideFloats<environmentImage->width*3)return 0;
 for(level=0;level<DM1_MODERN_SPECULAR_LEVELS;level++){
  int width=128>>level,height=64>>level;
  replacement.levelOffset[level]=total;
  total+=width*height*3;
 }
 replacement.rgb=(float *)malloc((size_t)total*sizeof(float));
 if(!replacement.rgb)return 0;
 replacement.brdf=(float *)malloc(64u*64u*2u*sizeof(float));
 if(!replacement.brdf){free(replacement.rgb);return 0;}
 replacement.diffuse=(float *)malloc(16u*8u*3u*sizeof(float));
 if(!replacement.diffuse){free(replacement.brdf);free(replacement.rgb);return 0;}
 for(level=0;level<DM1_MODERN_SPECULAR_LEVELS;level++){
  int width=128>>level,height=64>>level;
  float rough=fmaxf(0.04f,(float)level/(DM1_MODERN_SPECULAR_LEVELS-1));
  for(y=0;y<height;y++)for(x=0;x<width;x++){
   float color[3];size_t index=(size_t)replacement.levelOffset[level]+
      ((size_t)y*width+x)*3;
   specular_prefilter(environmentImage,fallbackRgb,
       (x+0.5f)/width,(y+0.5f)/height,rough,color);
   for(c=0;c<3;c++)replacement.rgb[index+c]=color[c];
  }
 }
 for(y=0;y<64;y++)for(x=0;x<64;x++)
  specular_integrate_brdf((x+0.5f)/64.0f,
      fmaxf(0.04f,(y+0.5f)/64.0f),
      &replacement.brdf[((size_t)y*64+x)*2]);
 for(y=0;y<8;y++)for(x=0;x<16;x++)
  diffuse_irradiance_texel(environmentImage,(x+0.5f)/16.0f,
      (y+0.5f)/8.0f,&replacement.diffuse[((size_t)y*16+x)*3]);
 replacement.sourceRgb=environmentImage->linearRgb;
 replacement.sourceWidth=environmentImage->width;
 replacement.sourceHeight=environmentImage->height;
 replacement.sourceStrideFloats=environmentImage->strideFloats;
 dm1_modern_specular_environment_destroy(owned);
 *owned=replacement;
 return 1;
}

void dm1_modern_specular_environment_destroy(Dm1ModernSpecularEnvironment *owned){
 if(!owned)return;
 free(owned->rgb);
 free(owned->brdf);
 free(owned->diffuse);
 memset(owned,0,sizeof(*owned));
}

static void specular_sample_level(const Dm1ModernSpecularEnvironment *cache,
 int level,float u,float v,float out[3]){
 int width=128>>level,height=64>>level;
 float px=u*width-0.5f,py=v*height-0.5f;
 int x0=(int)floorf(px),y0=(int)floorf(py),x1=x0+1,y1=y0+1,c;
 float tx=px-x0,ty=py-y0;
 const float *pixels=cache->rgb+cache->levelOffset[level];
 const float *a,*b,*d,*e;
 /* Each mip width is a power of two; unsigned masking wraps the seam
  * exactly while avoiding signed remainder in every pixel sample. */
 x0=(int)((unsigned)x0&(unsigned)(width-1));
 x1=(int)((unsigned)x1&(unsigned)(width-1));
 if(y0<0)y0=0;
 if(y0>=height)y0=height-1;
 if(y1<0)y1=0;
 if(y1>=height)y1=height-1;
 a=pixels+((size_t)y0*width+x0)*3;
 b=pixels+((size_t)y0*width+x1)*3;
 d=pixels+((size_t)y1*width+x0)*3;
 e=pixels+((size_t)y1*width+x1)*3;
 for(c=0;c<3;c++){
  float va=a[c],vb=b[c],vd=d[c],ve=e[c];
  out[c]=(va+(vb-va)*tx)*(1.0f-ty)+(vd+(ve-vd)*tx)*ty;
 }
}

static void specular_sample_brdf(const Dm1ModernSpecularEnvironment *cache,
 float ndotv,float rough,float out[2]){
 float px=ndotv*64.0f-0.5f,py=rough*64.0f-0.5f;
 int x0=(int)floorf(px),y0=(int)floorf(py),x1=x0+1,y1=y0+1,c;
 float tx=px-x0,ty=py-y0;
 const float *a,*b,*d,*e;
 if(x0<0)x0=0;
 if(x0>=64)x0=63;
 if(x1<0)x1=0;
 if(x1>=64)x1=63;
 if(y0<0)y0=0;
 if(y0>=64)y0=63;
 if(y1<0)y1=0;
 if(y1>=64)y1=63;
 a=cache->brdf+((size_t)y0*64+x0)*2;
 b=cache->brdf+((size_t)y0*64+x1)*2;
 d=cache->brdf+((size_t)y1*64+x0)*2;
 e=cache->brdf+((size_t)y1*64+x1)*2;
 for(c=0;c<2;c++){
  float va=a[c],vb=b[c],vd=d[c],ve=e[c];
  out[c]=(va+(vb-va)*tx)*(1.0f-ty)+(vd+(ve-vd)*tx)*ty;
 }
}

static int specular_environment_sample(const Dm1ModernScene *scene,
 const float reflection[3],float rough,float out[3]){
 const Dm1ModernSpecularEnvironment *cache=scene->specularEnvironment;
 float u,v,lod,t,low[3],high[3];int level,c;
 if(!cache||!cache->rgb||!cache->brdf||
    cache->sourceRgb!=scene->environment.linearRgb||
    cache->sourceWidth!=scene->environment.width||
    cache->sourceHeight!=scene->environment.height||
    cache->sourceStrideFloats!=scene->environment.strideFloats)return 0;
 u=dm1_modern_longitude(reflection[0],reflection[2]);
 v=acosf(limit(reflection[1],-1.0f,1.0f))/3.14159265f;
 lod=limit(rough,0.0f,1.0f)*(DM1_MODERN_SPECULAR_LEVELS-1);
 level=(int)floorf(lod);t=lod-level;
 specular_sample_level(cache,level,u,v,low);
 if(level==DM1_MODERN_SPECULAR_LEVELS-1){memcpy(out,low,sizeof(low));return 1;}
 specular_sample_level(cache,level+1,u,v,high);
 for(c=0;c<3;c++)out[c]=low[c]+(high[c]-low[c])*t;
 return 1;
}

static int diffuse_environment_sample(const Dm1ModernScene *scene,
 const float direction[3],float out[3]){
 const Dm1ModernSpecularEnvironment *cache=scene->specularEnvironment;
 float u,v,px,py,tx,ty;
 int x0,x1,y0,y1,c;
 const float *a,*b,*d,*e;
 if(!cache||!cache->diffuse||
    cache->sourceRgb!=scene->environment.linearRgb||
    cache->sourceWidth!=scene->environment.width||
    cache->sourceHeight!=scene->environment.height||
    cache->sourceStrideFloats!=scene->environment.strideFloats)return 0;
 u=dm1_modern_longitude(direction[0],direction[2]);
 v=acosf(limit(direction[1],-1.0f,1.0f))/3.14159265f;
 px=u*16.0f-0.5f;py=v*8.0f-0.5f;
 x0=(int)floorf(px);y0=(int)floorf(py);x1=x0+1;y1=y0+1;
 tx=px-x0;ty=py-y0;
 x0=(int)((unsigned)x0&15u);x1=(int)((unsigned)x1&15u);
 if(y0<0)y0=0;if(y0>7)y0=7;
 if(y1<0)y1=0;if(y1>7)y1=7;
 a=cache->diffuse+((size_t)y0*16+x0)*3;
 b=cache->diffuse+((size_t)y0*16+x1)*3;
 d=cache->diffuse+((size_t)y1*16+x0)*3;
 e=cache->diffuse+((size_t)y1*16+x1)*3;
 for(c=0;c<3;c++)
  out[c]=(a[c]+(b[c]-a[c])*tx)*(1.0f-ty)+
      (d[c]+(e[c]-d[c])*tx)*ty;
 return 1;
}

enum { ENV_DIFFUSE_CACHE_SIZE = 4096 };
typedef struct EnvironmentDiffuseEntry {
 uint32_t bits[3];
 float rgb[3];
 unsigned char valid;
} EnvironmentDiffuseEntry;

typedef struct EnvironmentDiffuseCache {
 EnvironmentDiffuseEntry entries[ENV_DIFFUSE_CACHE_SIZE];
} EnvironmentDiffuseCache;

static void environment_diffuse_cached(const Dm1ModernScene *s,
 const float direction[3],float out[3],EnvironmentDiffuseCache *cache){
 uint32_t bits[3];
 uint32_t hash;
 EnvironmentDiffuseEntry *entry;
 if(!s->environment.linearRgb){environment(s,direction,out);return;}
 memcpy(bits,direction,sizeof(bits));
 hash=(bits[0]*UINT32_C(0x9e3779b1))^
      (bits[1]*UINT32_C(0x85ebca77))^
      (bits[2]*UINT32_C(0xc2b2ae3d));
 entry=&cache->entries[hash&(ENV_DIFFUSE_CACHE_SIZE-1)];
 if(!entry->valid||memcmp(entry->bits,bits,sizeof(bits))!=0){
  if(!diffuse_environment_sample(s,direction,entry->rgb))
   environment(s,direction,entry->rgb);
  memcpy(entry->bits,bits,sizeof(bits));
  entry->valid=1;
 }
 memcpy(out,entry->rgb,sizeof(entry->rgb));
}

/* Periodic value noise keeps stone detail continuous across tile borders. */
static float stone_hash(int x,int y,int period,unsigned salt){
 uint32_t v=(uint32_t)(x&(period-1))*UINT32_C(0x9e3779b1)^
            (uint32_t)(y&(period-1))*UINT32_C(0x85ebca77)^salt;
 v^=v>>16;v*=UINT32_C(0x7feb352d);v^=v>>15;
 v*=UINT32_C(0x846ca68b);v^=v>>16;
 return (float)(v&65535u)/65535.0f;
}

static float stone_smooth(float t){return t*t*(3.0f-2.0f*t);}

/* G78 and G79 encode distance with alternating palette indices.
 * A separable tent averages them in display space before the ACES
 * inversion. Stop at ownership changes and F0108 marks. */
static uint8_t plane_average(const uint8_t *luma,const uint8_t *owner,
    const uint8_t *marks,int at,int step,int position,int length)
{
 int sum=5*luma[at],weight=5;
 for(int sign=-1;sign<=1;sign+=2)for(int i=1;i<5;i++){
  int k=at+i*sign*step;
  if(position+i*sign<0 || position+i*sign>=length ||
     owner[k]!=owner[at] || (marks&&marks[k]))break;
  sum+=(5-i)*luma[k];
  weight+=5-i;
 }
 return (uint8_t)((sum+weight/2)/weight);
}

void dm1_modern_source_ceiling_light(Dm1ModernScene *s,uint8_t *luma)
{
 if(!s)return;
 s->sourceCeilingLight=0;
 const uint8_t *owner=s->sourceSurfaceOwner;
 const Dm1ModernMaterial *m=&s->materials[7];
 if(!luma||!owner||s->sourceSurfaceOwnerStride!=224||
    luma!=(s->sourceSurfaceLuminance?s->sourceSurfaceLuminance:s->sourcePlaneLuminance)||
    !dm1_modern_source_floor_active(s)||!m->albedo.rgba8||
    m->albedo.rgba8!=s->proceduralAlbedo[0]||
    m->normal.rgba8!=s->proceduralNormal[0]||
    m->roughnessMap.rgba8!=s->proceduralSurfaceRoughness[0])return;
 /* ReDMCSB DUNVIEW.C F0098:2962-3000. The PC34 ceiling occupies
  * the top 39 rows and fades to a black opening at its far edge. */
 uint8_t horizontal[224*39];
 for(int y=0;y<39;y++)for(int x=0;x<224;x++){
  int k=y*224+x;
  if(owner[k]==3u)horizontal[k]=plane_average(luma,owner,NULL,k,1,x,224);
 }
 for(int y=0;y<39;y++)for(int x=0;x<224;x++){
  int k=y*224+x;
  if(owner[k]==3u)luma[k]=plane_average(horizontal,owner,NULL,k,224,y,39);
 }
 s->sourceCeilingLight=1;
}

void dm1_modern_filter_distant_floor(uint8_t *luma,const uint8_t *owner,
    const uint8_t *marks,float fieldOfViewRadians)
{
 uint8_t horizontal[224*136];
 if(!luma||!owner||!(fieldOfViewRadians>0.1f&&fieldOfViewRadians<3.0f))return;
 /* Fade out at the same D4 intersection used for floor lighting.
  * Work on the source grid so projection jitter never shifts a tap. */
 float focal=112.0f/tanf(fieldOfViewRadians*0.5f);
 float d4Row=focal*(0.5f/4.0f),farRow=focal*(0.5f/64.0f);
 int end=(int)fminf(136.0f,ceilf(68.0f+d4Row));
 for(int y=0;y<end+4&&y<136;y++)for(int x=0;x<224;x++){
  int k=y*224+x;
  if(owner[k]==2u && (!marks||!marks[k]))
   horizontal[k]=plane_average(luma,owner,marks,k,1,x,224);
 }
 for(int y=0;y<end;y++){
  float blend=stone_smooth(limit((y+0.5f-68.0f-farRow)/(d4Row-farRow),0.0f,1.0f));
  for(int x=0;x<224;x++){
   int k=y*224+x;
   if(owner[k]!=2u || (marks&&marks[k]))continue;
   float mean=plane_average(horizontal,owner,marks,k,224,y,136);
   luma[k]=(uint8_t)(mean+blend*(luma[k]-mean)+0.5f);
  }
 }
}

void dm1_modern_source_floor_relief(uint8_t *slopes,uint8_t *luma,
    const uint8_t *owner,const uint8_t *marks,const uint8_t *indexed,
    unsigned stride,const uint8_t rgb6[256][3],unsigned direction,float fov)
{
 static const int dx[4]={0,1,0,-1},dz[4]={-1,0,1,0};
 uint8_t original[224*136];
 if(!slopes||!luma||!owner||!indexed||stride<224||!rgb6||direction>3||
    !(fov>0.1f&&fov<3.0f))return;
 int fx=dx[direction],fz=dz[direction];
 float focal=112.0f/tanf(fov*0.5f);
 for(unsigned i=0;i<sizeof(original);i++){
  slopes[3*i]=slopes[3*i+1]=128;slopes[3*i+2]=0;
 }
 memcpy(original,luma,sizeof(original));
 /* ReDMCSB DUNVIEW.C F0098:2962-3000 and F0128:8333-8434 already
  * resolved the parity of the floor bitmap. Fade relief in between
  * eight and four cells from the camera, below its distant dither. */
 for(int y=68;y<136;y++){
  float blend=stone_smooth(limit((y+0.5f-68.0f)*16.0f/focal-1.0f,0.0f,1.0f));
  if(!blend)continue;
  for(int x=0;x<224;x++){
   int k=y*224+x;
   if(owner[k]!=2u||(marks&&marks[k]))continue;
   int h=rgb6[indexed[y*stride+x]][0],gx=0,gy=0,delta=0,heightDelta=0;
   /* Sobel derivatives of the undimmed stone. Extend the center at
    * boundaries so a dark object or F0108 mark cannot carve a joint. */
   for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
    if(x+i<0||x+i>=224||y+j>=136)continue;
    int a=k+224*j+i;
    if(owner[a]!=2u||(marks&&marks[a]))continue;
    int d=rgb6[indexed[(y+j)*stride+x+i]][0]-h;
    gx+=i*(j?1:2)*d;
    gy+=j*(i?1:2)*d;
    heightDelta+=(j?1:2)*(i?1:2)*d;
    delta+=(j?1:2)*(i?1:2)*(original[a]-original[k]);
   }
   /* Right = (-fz,fx), down points back toward the camera. The floor
    * shader's tangent and bitangent point along +X and -Z. */
   slopes[3*k]=(uint8_t)limit(128.5f+(fz*gx+fx*gy)*blend*0.4f,0,255);
   slopes[3*k+1]=(uint8_t)limit(128.5f+(fx*gx-fz*gy)*blend*0.4f,0,255);
   /* LIGHT0 index 13 (45/63) is the neutral face. Retain the joint
    * recess even when the active dark palette collapses its grays. */
   float deficit=45.0f-(h+heightDelta/16.0f);
   slopes[3*k+2]=(uint8_t)(blend*fmaxf(0.0f,deficit)+0.5f);
   /* Blend 80% of the 1:2:1 low-pass to soften enlarged source
    * steps without flattening the thin highlight beside each crack. */
   luma[k]=(uint8_t)(original[k]+blend*delta/20.0f+0.5f);
  }
 }
}

static float stone_noise(float u,float v,int period,unsigned salt){
 float x=u*period,y=v*period;
 int ix=(int)floorf(x),iy=(int)floorf(y);
 float a=stone_smooth(x-ix),b=stone_smooth(y-iy);
 float lo=stone_hash(ix,iy,period,salt)*(1.0f-a)+
          stone_hash(ix+1,iy,period,salt)*a;
 float hi=stone_hash(ix,iy+1,period,salt)*(1.0f-a)+
          stone_hash(ix+1,iy+1,period,salt)*a;
 return lo*(1.0f-b)+hi*b;
}

/* Keep the staggered PC-style courses. Measure the bed and head joints in
 * the same UV units so long blocks do not have wider vertical seams. */
static float stone_height(int material,float u,float v,float *face){
 float grain=stone_noise(u,v,32,157u+(unsigned)material)-0.5f;
 float fine=stone_noise(u,v,64,271u+(unsigned)material)-0.5f;
 if(material==2){*face=1.0f;return 0.5f+grain*0.09f+fine*0.035f;}
 float broad=stone_noise(u,v,8,91u+(unsigned)material)-0.5f;
 float chip=stone_noise(u,v,128,337u+(unsigned)material)-0.5f;
 float rows=material==0?8.0f:4.0f;
 float yy=v*rows+(broad*0.13f+grain*0.043f+chip*0.020f)*(rows/8.0f);
 int row=(int)floorf(yy);
 float rowShift=stone_hash(0,row&((int)rows-1),8,417u)-0.5f;
 float xx=u*4.0f+((row&1)?0.5f:0.0f)+rowShift*0.38f+
          grain*0.055f+fine*0.023f+chip*0.009f;
 float fy=yy-floorf(yy),fx=xx-floorf(xx);
 float edgeX=fminf(fx,1.0f-fx)*0.25f,edgeY=fminf(fy,1.0f-fy)/rows;
 float block=stone_hash((int)floorf(xx)&3,row&((int)rows-1),8,513u+(unsigned)material);
 /* Worn corners and small chips widen a bevel locally, never the whole
  * course. Blend the face height out at the joint to avoid abrupt steps
  * between neighbouring blocks. */
 float wear=fmaxf(0.0f,fine+chip*0.55f);
 float bevel=0.009f+wear*0.011f;
 float edge=stone_smooth(limit((edgeX-0.0016f)/bevel,0.0f,1.0f))*
            stone_smooth(limit((edgeY-0.0016f)/bevel,0.0f,1.0f));
 float body=0.55f+(block-0.5f)*0.065f+broad*0.07f+grain*0.047f;
 *face=edge;
 return 0.415f+(body-0.415f)*edge+fine*0.030f+chip*0.023f;
}

typedef struct StoneMaps {
 uint8_t albedo[3][DM1_MODERN_SURFACE_TILE_SIZE*DM1_MODERN_SURFACE_TILE_SIZE*4];
 uint8_t normal[3][DM1_MODERN_SURFACE_TILE_SIZE*DM1_MODERN_SURFACE_TILE_SIZE*4];
 uint8_t roughness[3][DM1_MODERN_SURFACE_TILE_SIZE*DM1_MODERN_SURFACE_TILE_SIZE*4];
} StoneMaps;

/* Scan slopes and pigment occupy the GBA channels of the built-in
 * roughness texture. The normal map alpha stores the scan roughness.
 * Source-owned joints and larger procedural relief remain separate. */
static const uint32_t rockGrain[128*128]={
#include "dm1_modern_rock_grain.inc"
};
static void stone_grain(uint8_t *map,uint8_t *normal){
 const int size=DM1_MODERN_SURFACE_TILE_SIZE;
 for(int y=0;y<size;y++)for(int x=0;x<size;x++){
  int sx=(x>>1)-((x&1)?0:1),sy=(y>>1)-((y&1)?0:1);
  float fx=(x&1)?0.25f:0.75f,fy=(y&1)?0.25f:0.75f;
  float channel[4]={0};
  for(int j=0;j<2;j++)for(int i=0;i<2;i++){
   uint32_t value=rockGrain[((sy+j)&127)*128+((sx+i)&127)];
   float weight=(i?fx:1-fx)*(j?fy:1-fy);
   for(int c=0;c<4;c++)channel[c]+=weight*((value>>(8*c))&255u);
  }
  size_t at=((size_t)y*size+x)*4;
  for(int c=0;c<3;c++)map[at+1+c]=(uint8_t)(channel[c]+0.5f);
  normal[at+3]=(uint8_t)(channel[3]+0.5f);
 }
}

static void generate_procedural_maps(Dm1ModernScene *scene){
 static StoneMaps maps;
 /* Scene initialization may occur in multiple render clients. Publish the
  * immutable cache only after all three maps have been generated. */
 static atomic_int state=ATOMIC_VAR_INIT(0);
 int expected=0,material,x,y,c;
 if(atomic_compare_exchange_strong_explicit(&state,&expected,1,
       memory_order_acq_rel,memory_order_acquire)){
  const int size=DM1_MODERN_SURFACE_TILE_SIZE;
  static float heights[DM1_MODERN_SURFACE_TILE_SIZE*DM1_MODERN_SURFACE_TILE_SIZE];
  for(material=0;material<3;material++){
   float baseRoughness=scene->materials[material].roughness;
   for(y=0;y<size;y++)for(x=0;x<size;x++){
    size_t i=((size_t)y*size+x)*4;
    float u=(x+0.5f)/size,v=(y+0.5f)/size,face;
    float height=stone_height(material,u,v,&face);
    float mineral=stone_noise(u,v,32,1193u);
    float weather=stone_noise(u,v,4,839u);
    float brightness=limit((material==2?0.87f:0.88f)+(height-0.53f)*0.95f+
                           (mineral-0.5f)*0.12f+(weather-0.5f)*0.10f-
                           (1.0f-face)*0.09f,0.55f,1.0f);
    /* Porous mortar scatters light, raised and worn stone catches it. */
    float roughness=limit(baseRoughness+(1.0f-face)*0.12f-
                          (height-0.5f)*0.45f+(mineral-0.5f)*0.07f,0.04f,1.0f);
    if(material==2)roughness=baseRoughness+(height-0.5f)*0.30f;
    heights[y*size+x]=height;
    for(c=0;c<3;c++){
     float tint=c==0?0.97f+weather*0.045f:
                c==2?0.96f+mineral*0.05f:1.0f;
     maps.albedo[material][i+c]=(uint8_t)(limit(brightness*tint,0.0f,1.0f)*255.0f+0.5f);
     maps.roughness[material][i+c]=(uint8_t)(roughness*255.0f+0.5f);
    }
    maps.albedo[material][i+3]=(uint8_t)(limit(height,0.0f,1.0f)*255.0f+0.5f);
    maps.roughness[material][i+3]=255;
   }
   for(y=0;y<size;y++)for(x=0;x<size;x++){
    size_t i=((size_t)y*size+x)*4;
    float dx=heights[y*size+((x+1)&(size-1))]-
             heights[y*size+((x-1)&(size-1))];
    float dy=heights[((y+1)&(size-1))*size+x]-
             heights[((y-1)&(size-1))*size+x];
    float slope=size*(material==2?3.0f/128.0f:0.0175f);
    float normal[3]={-dx*slope,-dy*slope,1.0f};
    unit(normal);
    for(c=0;c<3;c++)
     maps.normal[material][i+c]=(uint8_t)(limit(normal[c]*0.5f+0.5f,0.0f,1.0f)*255.0f+0.5f);
    maps.normal[material][i+3]=255;
   }
   if(material<2)stone_grain(maps.roughness[material],maps.normal[material]);
  }
  atomic_store_explicit(&state,2,memory_order_release);
 }else{
  while(atomic_load_explicit(&state,memory_order_acquire)!=2){}
 }
 for(material=0;material<3;material++){
  int size=DM1_MODERN_SURFACE_TILE_SIZE;
  scene->proceduralAlbedo[material]=maps.albedo[material];
  scene->proceduralNormal[material]=maps.normal[material];
  scene->proceduralSurfaceRoughness[material]=maps.roughness[material];
  scene->materials[material].albedo=(Dm1ModernTexture){
      scene->proceduralAlbedo[material],size,size,size*4};
  scene->materials[material].normal=(Dm1ModernTexture){
      scene->proceduralNormal[material],size,size,size*4};
  scene->materials[material].roughnessMap=(Dm1ModernTexture){
      scene->proceduralSurfaceRoughness[material],size,size,size*4};
 }
}

/* Host THING_TYPE maps to material 3 projectile, 4 creature, 5 item.
 * These neutral maps are visual placeholders, not source sprites. */
static void generate_object_placeholder_maps(Dm1ModernScene *scene){
 static const float roughness[3]={0.42f,0.82f,0.66f};
 static struct {
  uint8_t albedo[3][DM1_MODERN_PROCEDURAL_TILE_SIZE*DM1_MODERN_PROCEDURAL_TILE_SIZE*4];
  uint8_t normal[3][DM1_MODERN_PROCEDURAL_TILE_SIZE*DM1_MODERN_PROCEDURAL_TILE_SIZE*4];
  uint8_t roughness[3][DM1_MODERN_PROCEDURAL_TILE_SIZE*DM1_MODERN_PROCEDURAL_TILE_SIZE*4];
 } maps;
 static atomic_int state=ATOMIC_VAR_INIT(0);
 int expected=0,kind,x,y,c;
 if(atomic_compare_exchange_strong_explicit(&state,&expected,1,
       memory_order_acq_rel,memory_order_acquire)){
  for(kind=0;kind<3;kind++){
   for(y=0;y<DM1_MODERN_PROCEDURAL_TILE_SIZE;y++)
    for(x=0;x<DM1_MODERN_PROCEDURAL_TILE_SIZE;x++){
     size_t i=((size_t)y*DM1_MODERN_PROCEDURAL_TILE_SIZE+x)*4;
     float phase=6.2831853f/DM1_MODERN_PROCEDURAL_TILE_SIZE;
     float wave=sinf((x+kind*3)*phase)*cosf((y+kind)*phase);
     float dx=0.035f*cosf((x+kind*3)*phase)*cosf((y+kind)*phase);
     float dy=-0.035f*sinf((x+kind*3)*phase)*sinf((y+kind)*phase);
     float normal[3]={-dx,-dy,1.0f};
     float tint=limit(0.94f+wave*0.035f,0.0f,1.0f);
     float surface=limit(roughness[kind]+wave*0.045f,0.04f,1.0f);
     unit(normal);
     for(c=0;c<3;c++){
      maps.albedo[kind][i+c]=(uint8_t)(tint*255.0f+0.5f);
      maps.normal[kind][i+c]=(uint8_t)(
        limit(normal[c]*0.5f+0.5f,0.0f,1.0f)*255.0f+0.5f);
      maps.roughness[kind][i+c]=(uint8_t)(surface*255.0f+0.5f);
     }
     maps.albedo[kind][i+3]=255;
     maps.normal[kind][i+3]=255;
     maps.roughness[kind][i+3]=255;
    }
  }
  atomic_store_explicit(&state,2,memory_order_release);
 }else{
  while(atomic_load_explicit(&state,memory_order_acquire)!=2){}
 }
 memcpy(scene->proceduralObjectAlbedo,maps.albedo,sizeof(maps.albedo));
 memcpy(scene->proceduralObjectNormal,maps.normal,sizeof(maps.normal));
 memcpy(scene->proceduralObjectRoughness,maps.roughness,sizeof(maps.roughness));
 for(kind=0;kind<3;kind++){
  int material=kind+3;
  scene->materials[material].roughness=roughness[kind];
  scene->materials[material].baseColor[0]=0.56f;
  scene->materials[material].baseColor[1]=0.45f;
  scene->materials[material].baseColor[2]=0.30f;
  scene->materials[material].albedo=(Dm1ModernTexture){
    scene->proceduralObjectAlbedo[kind],DM1_MODERN_PROCEDURAL_TILE_SIZE,
    DM1_MODERN_PROCEDURAL_TILE_SIZE,DM1_MODERN_PROCEDURAL_TILE_SIZE*4};
  scene->materials[material].normal=(Dm1ModernTexture){
    scene->proceduralObjectNormal[kind],DM1_MODERN_PROCEDURAL_TILE_SIZE,
    DM1_MODERN_PROCEDURAL_TILE_SIZE,DM1_MODERN_PROCEDURAL_TILE_SIZE*4};
  scene->materials[material].roughnessMap=(Dm1ModernTexture){
    scene->proceduralObjectRoughness[kind],DM1_MODERN_PROCEDURAL_TILE_SIZE,
    DM1_MODERN_PROCEDURAL_TILE_SIZE,DM1_MODERN_PROCEDURAL_TILE_SIZE*4};
 }
 /* The authenticated F0115 item bitmap supplies its own RGB/alpha. Material
  * 6 only adds flat tangent-space normal and roughness inputs; no invented
  * object relief or color is mixed into source pixels. */
 scene->sourceItemNormal[0]=128;scene->sourceItemNormal[1]=128;
 scene->sourceItemNormal[2]=255;scene->sourceItemNormal[3]=255;
 scene->sourceItemRoughness[0]=217;scene->sourceItemRoughness[1]=217;
 scene->sourceItemRoughness[2]=217;scene->sourceItemRoughness[3]=255;
 scene->materials[6].baseColor[0]=1.0f;
 scene->materials[6].baseColor[1]=1.0f;
 scene->materials[6].baseColor[2]=1.0f;
 scene->materials[6].roughness=0.85f;
 scene->materials[6].normal=(Dm1ModernTexture){
    scene->sourceItemNormal,1,1,4};
 scene->materials[6].roughnessMap=(Dm1ModernTexture){
    scene->sourceItemRoughness,1,1,4};
 /* Source wall ornaments are flat, source-colored surface details. */
 scene->materials[12]=scene->materials[6];
}

void dm1_modern_scene_init(Dm1ModernScene *s){
 int x,z;
 if(!s)return;
 memset(s,0,sizeof(*s));
 s->sourceStaticHdrScale=1.0f;
 s->sourceRoomWhite=255;
 for(x=0;x<256;x++)s->srgbToLinear[x]=powf(x/255.0f,2.2f);
 for(z=0;z<DM1_MODERN_GRID_SIZE;z++)for(x=0;x<DM1_MODERN_GRID_SIZE;x++)
 {
  s->solid[z][x]=(x==0||z==0||x==DM1_MODERN_GRID_SIZE-1||z==DM1_MODERN_GRID_SIZE-1);
  s->sourceClass[z][x]=s->solid[z][x]?0:1;
 }
 s->materials[0].baseColor[0]=0.46f;s->materials[0].baseColor[1]=0.43f;s->materials[0].baseColor[2]=0.38f;
 s->materials[0].roughness=0.85f;
 s->materials[1].baseColor[0]=0.28f;s->materials[1].baseColor[1]=0.25f;s->materials[1].baseColor[2]=0.22f;
 s->materials[1].roughness=0.90f;s->floorMaterialId=1;
 s->materials[2].baseColor[0]=0.34f;s->materials[2].baseColor[1]=0.32f;s->materials[2].baseColor[2]=0.29f;
 s->materials[2].roughness=0.60f;s->ceilingMaterialId=0;
 generate_procedural_maps(s);
 s->materials[7]=s->materials[0]; /* Source ceiling: independent identity. */
 generate_object_placeholder_maps(s);
 s->environmentColor[0]=0.11f;s->environmentColor[1]=0.14f;s->environmentColor[2]=0.20f;
 s->atmosphere.color[0]=0.11f;s->atmosphere.color[1]=0.14f;
 s->atmosphere.color[2]=0.20f;s->atmosphere.maxOpacity=0.35f;
 /* A light blue haze in Modern rooms. The source presentation has its own
  * lighting owner; this density is used by the Modern scene renderer. */
 s->atmosphere.density=0.04f;s->atmosphere.heightFalloff=0.6f;
 s->lightDirection[0]=0.35f;s->lightDirection[1]=0.75f;s->lightDirection[2]=0.56f;
 s->lightColor[0]=1.0f;s->lightColor[1]=0.78f;s->lightColor[2]=0.52f;s->lightIntensity=3.0f;
}

int dm1_modern_scene_set_cell(Dm1ModernScene *s,int x,int z,int solid,unsigned material){
 if(!s||x<0||z<0||x>=DM1_MODERN_GRID_SIZE||z>=DM1_MODERN_GRID_SIZE||
    material>=DM1_MODERN_MATERIAL_CAPACITY)return 0;
 s->solid[z][x]=solid!=0;s->materialId[z][x]=(uint8_t)material;return 1;
}

int dm1_modern_scene_set_source_door(Dm1ModernScene *s,int x,int z,
                                      const Dm1ModernSourceDoor *source){
 if(!s||!source||x<0||z<0||x>=DM1_MODERN_GRID_SIZE||
    z>=DM1_MODERN_GRID_SIZE||!source->present||
    (source->rawSquare>>5)!=4||source->artType>1||
    source->ornamentOrdinal>15||source->vertical>1||source->button>1||
    source->thingPresent>1||source->mapDoorSet>3||
    source->panelPreviewMaterialId>=DM1_MODERN_MATERIAL_CAPACITY||
    source->panelPreviewDepthIndex>2||source->panelPreviewDoorState>5||
    (source->thingPresent&&
     (source->frontGraphic[0]<=0||source->frontGraphic[1]<=0||
      source->frontGraphic[2]<=0)))return 0;
 s->sourceDoor[z][x]=*source;
 return 1;
}

int dm1_modern_scene_add_primitive(Dm1ModernScene *scene,
                                    const Dm1ModernPrimitive *primitive){
 if(!scene||!primitive||scene->primitiveCount>=DM1_MODERN_PRIMITIVE_CAPACITY||
    primitive->materialId>=DM1_MODERN_MATERIAL_CAPACITY||
    primitive->kind<DM1_MODERN_CREATURE||primitive->kind>DM1_MODERN_PROJECTILE||
    primitive->width<=0.0f||primitive->height<=0.0f)return 0;
 scene->primitives[scene->primitiveCount++]=*primitive;
 return 1;
}

int dm1_modern_source_creature_from_pc34_rect(
    const Dm1ModernCamera *camera, float sourceDepth,
    int sourceX, int sourceY, int sourceW, int sourceH,
    uint8_t creatureType, const Dm1ModernTexture *sprite,
    Dm1ModernPrimitive *outPrimitive){
 const float scale=2.0f,viewportWidth=224.0f*scale;
 float focal,side,centerY,fx,fz;
 if(!camera||!sprite||!outPrimitive||!sprite->rgba8||
    !isfinite(sourceDepth)||sourceDepth<=0.01f||
    !isfinite(camera->fieldOfViewRadians)||
    camera->fieldOfViewRadians<=0.01f||
    camera->fieldOfViewRadians>=3.0f||
    sourceX<0||sourceY<33||sourceW<1||sourceH<1||
    sourceX+sourceW>224||sourceY+sourceH>169||
    sprite->width!=sourceW||sprite->height!=sourceH||
    sprite->strideBytes<sourceW*4)return 0;
 focal=viewportWidth/(2.0f*tanf(camera->fieldOfViewRadians*0.5f));
 side=((sourceX+sourceW*0.5f)*scale-viewportWidth*0.5f)*sourceDepth/focal;
 centerY=(sourceY-33+sourceH*0.5f)*scale;
 fx=cosf(camera->yawRadians);fz=sinf(camera->yawRadians);
 memset(outPrimitive,0,sizeof(*outPrimitive));
 outPrimitive->kind=DM1_MODERN_CREATURE;
 outPrimitive->materialId=6;
 outPrimitive->sourceCreatureType=creatureType;
 outPrimitive->x=camera->x+fx*sourceDepth-fz*side;
 outPrimitive->z=camera->z+fz*sourceDepth+fx*side;
 outPrimitive->y=-(centerY-136.0f)*sourceDepth/focal;
 outPrimitive->width=sourceW*scale*sourceDepth/focal;
 outPrimitive->height=sourceH*scale*sourceDepth/focal;
 outPrimitive->previousX=outPrimitive->x;
 outPrimitive->previousY=outPrimitive->y;
 outPrimitive->previousZ=outPrimitive->z;
 outPrimitive->sprite=*sprite;
 return 1;
}

void dm1_modern_fit_materializer(Dm1ModernPrimitive *p,int partyFacing,
 int depthIndex,int graphicsId,int mirrored,int width,int height){
 /* ReDMCSB DUNVIEW.C G0219:1681 and F0115:5321-5344,5560-5606.
  * Side and back take precedence over attack. Shrinking changes the
  * bounds of the surviving core, so fit each PC34 owner mask separately.
  * Keep the full source rectangle for visibility and ownership. */
 static const struct {int side,back,w,h,x,y,coreW,coreH;} views[]={
  {648,649,64,84,24,3,15,13},
  {889,891,42,55,16,2,10,9},
  {888,890,28,36,12,1,5,5}
 };
 if(!p||p->kind!=DM1_MODERN_CREATURE||!p->sourceCreatureMesh||
    p->sourceCreatureType!=19||partyFacing<0||partyFacing>3||
    depthIndex<0||depthIndex>2||width!=views[depthIndex].w||
    height!=views[depthIndex].h||p->sourceMaterializerForm)return;
 if(graphicsId==views[depthIndex].side && p->sourceCreatureFacing==((partyFacing+(mirrored?3:1))&3)){
  p->sourceMaterializerForm=DM1_MATERIALIZER_SPARKS;
  return;
 }
 if(p->sourceCreatureFacing!=partyFacing||graphicsId!=views[depthIndex].back||mirrored)return;
 static const int rightX[4]={1,0,-1,0},rightZ[4]={0,1,0,-1};
 int w=views[depthIndex].coreW,h=views[depthIndex].coreH;
 float shift=p->width*((views[depthIndex].x+0.5f*(w-width))/width);
 p->previousX=p->x+=rightX[partyFacing]*shift;
 p->previousZ=p->z+=rightZ[partyFacing]*shift;
 p->previousY=p->y+=p->height*((0.5f*(height-h)-views[depthIndex].y)/height);
 p->width*=(float)w/width;
 p->height*=(float)h/height;
 p->sourceMaterializerForm=DM1_MATERIALIZER_CORE;
}

void dm1_modern_fit_water_elemental(Dm1ModernPrimitive *p,float sourceDepth){
 /* ReDMCSB DUNVIEW.C G0219:1687 (I34E), F0115:5321-5344.
  * G651 occupies columns 10..104 and G652 occupies 16..100.
  * The resting fan is shallower than it is wide. At D1 its
  * visible front lip projects like a point 42% of the radius
  * towards the viewer. The rising column has a round base.
  * Keep the top droplet fixed when lifting the near edge. */
 if(!p||!p->sourceCreatureMesh||p->sourceCreatureType!=20||
    !isfinite(sourceDepth)||sourceDepth<=0.0f)return;
 int strike=p->height>0.5f*p->width;
 float width=p->width*((strike?85.0f:95.0f)/112.0f);
 float rimDepth=0.5f*width*(strike?1.0f:0.42f);
 float lift=(0.5f*p->height-p->y)*(rimDepth/sourceDepth);
 if(lift<0.0f||lift>=p->height)return;
 p->width=width;
 p->height-=lift;
 p->y+=0.5f*lift;
 p->previousY=p->y;
}

/* The relief trace samples only the alpha of the fixed, power-of-two
 * built-in tile. Match the color sampler's texel centres and rounding. */
static float stone_sample_height(const uint8_t *map,float u,float v){
 const int size=DM1_MODERN_SURFACE_TILE_SIZE,mask=size-1;
 float x=(u-floorf(u))*size-0.5f,y=(v-floorf(v))*size-0.5f;
 int x0=(int)floorf(x),y0=(int)floorf(y);
 float tx=x-x0,ty=y-y0;
 int left=(x0&mask)*4+3,right=((x0+1)&mask)*4+3;
 const uint8_t *top=map+(y0&mask)*size*4;
 const uint8_t *bottom=map+((y0+1)&mask)*size*4;
 float h=(1.0f-tx)*(1.0f-ty)*top[left]+tx*(1.0f-ty)*top[right]+
          (1.0f-tx)*ty*bottom[left]+tx*ty*bottom[right];
 return floorf(h+0.5f)/255.0f;
}

/* Trace a shallow height field in tangent space. Only the procedural stone
 * maps use albedo alpha for height. Source artwork and other materials retain
 * their original texture coordinates. */
static void stone_relief_uv(const Dm1ModernTexture *map,const float n[3],
                            const float view[3],float depth,float *u,float *v){
 float fade=stone_smooth(limit((6.0f-depth)/3.5f,0.0f,1.0f));
 float facing=fmaxf(0.25f,dot(n,view));
 float du=(fabsf(n[0])>0.5f?view[2]:view[0])*0.0175f*fade/facing;
 float dv=(fabsf(n[1])>0.5f?view[2]:view[1])*0.0175f*fade/facing;
 float startU=*u,startV=*v,previousGap=0.0f;
 for(int step=0;step<=8;step++){
  float depth=(float)step/8.0f;
  float cu=startU-du*depth,cv=startV-dv*depth;
  float h=stone_sample_height(map->rgba8,cu,cv);
  float surface=1.0f-limit((h-0.30f)/0.40f,0.0f,1.0f);
  float gap=depth-surface;
  if(gap>=0.0f){
   float t=step?limit(-previousGap/(gap-previousGap+0.00001f),0.0f,1.0f):0.0f;
   float hit=step?((float)(step-1)+t)/8.0f:0.0f;
   *u=startU-du*hit;*v=startV-dv*hit;return;
  }
  previousGap=gap;
 }
}

/* Project a ray towards the directional light onto the authored canopy.
 * Bilinear cell-center sampling softens the transition at a gap boundary. */
static float canopy_visibility(const Dm1ModernScene *s,const float p[3]){
 const Dm1ModernCanopy *c=&s->canopy;
 float x,z,fx,fz;
 int x0,z0,x1,z1;
 if(!c->enabled)return 1.0f;
 if(c->cellSize<=0.0f||s->lightDirection[1]<=0.0001f)return 0.0f;
 if(p[1]>=c->height)return 1.0f;
 x=(p[0]+s->lightDirection[0]*(c->height-p[1])/s->lightDirection[1]-c->originX)/c->cellSize;
 z=(p[2]+s->lightDirection[2]*(c->height-p[1])/s->lightDirection[1]-c->originZ)/c->cellSize;
 if(x<0.0f||z<0.0f||x>=DM1_MODERN_GRID_SIZE||z>=DM1_MODERN_GRID_SIZE)return 0.0f;
 x=limit(x-0.5f,0.0f,DM1_MODERN_GRID_SIZE-1.0f);
 z=limit(z-0.5f,0.0f,DM1_MODERN_GRID_SIZE-1.0f);
 x0=(int)x;z0=(int)z;x1=x0+1<DM1_MODERN_GRID_SIZE?x0+1:x0;
 z1=z0+1<DM1_MODERN_GRID_SIZE?z0+1:z0;fx=x-x0;fz=z-z0;
 return ((c->transmission[z0][x0]*(1.0f-fx)+c->transmission[z0][x1]*fx)*(1.0f-fz)+
         (c->transmission[z1][x0]*(1.0f-fx)+c->transmission[z1][x1]*fx)*fz)/255.0f;
}

/* Integrate sunlight through the medium over a bounded view ray. The same
 * four midpoint samples and phase function are used by the GL renderer. */
static float sunlight_scatter(const Dm1ModernScene *s,const Dm1ModernCamera *camera,
                              const float p[3],float cap){
 float ray[3]={p[0]-camera->x,p[1],p[2]-camera->z};
 float light[3]={s->lightDirection[0],s->lightDirection[1],s->lightDirection[2]};
 float length,step,density,falloff,transmission=1.0f,scatter=0.0f,cosine,phase;
 if(!s->canopy.enabled||s->lightIntensity<=0.0f||s->atmosphere.density<=0.0f||cap<=0.0f)
  return 0.0f;
 length=sqrtf(dot(ray,ray));if(length<0.0001f)return 0.0f;
 for(int i=0;i<3;i++)ray[i]/=length;
 unit(light);cosine=limit(dot(ray,light),-1.0f,1.0f);
 phase=(1.0f-0.65f*0.65f)/
       (12.5663706f*powf(fmaxf(1.0f+0.65f*0.65f-1.3f*cosine,0.001f),1.5f));
 step=fminf(length,16.0f)*0.25f;
 density=limit(s->atmosphere.density,0.0f,0.25f);
 falloff=limit(s->atmosphere.heightFalloff,0.0f,4.0f);
 for(int i=0;i<4;i++){
  float sample[3]={camera->x+ray[0]*(i+0.5f)*step,ray[1]*(i+0.5f)*step,
                   camera->z+ray[2]*(i+0.5f)*step};
  float local=density*expf(-falloff*limit(sample[1]+0.5f,0.0f,1.5f));
  float segmentT=expf(-local*step);
  scatter+=transmission*(1.0f-segmentT)*0.72f*phase*
           s->lightIntensity*canopy_visibility(s,sample);
  transmission*=segmentT;
 }
 return scatter*fminf(1.0f,cap/fmaxf(1.0f-transmission,0.0001f));
}

/* Keep the upstream air integration as the sole owner of extinction and
 * point scattering. The optional canopy contributes directional sunlight. */
static void modern_scene_air_shade(const Dm1ModernScene *s,const Dm1ModernCamera *camera,
    const float position[3],unsigned material,const float *shadow,float color[3]){
 dm1_modern_air_shade(s,camera,position,material,shadow,color);
 if(s->canopy.enabled&&s->atmosphere.density>0.0f&&s->atmosphere.maxOpacity>0.0f){
  float cap=limit(s->atmosphere.maxOpacity,0.0f,material>=2u?0.15f:0.35f);
  float sunlight=sunlight_scatter(s,camera,position,cap);
  float room=(material==0u||material==1u||(material==12u&&s->sourceFramePaint)||
              (material==7u&&!s->sourceCeilingLight))?
              s->srgbToLinear[s->sourceRoomWhite]:1.0f;
  for(int c=0;c<3;c++)color[c]+=sunlight*s->lightColor[c]*room;
 }
}

/* Use unwarped world coordinates for the fine grains. A single tap
 * along the relief trace made the dark wall look striated in profile.
 * The perpendicular pair shares the scan variance (1/sqrt(2)). Rotate
 * both sampled normals back to the original tangent basis. */
static void stone_scan_detail(const Dm1ModernTexture *map,float u,float v,
                              int wall,float strength,float base[3],float normal[3]){
 uint8_t first[4],second[4];
 float scale=wall?8.0f:5.0f;
 float su=wall?0.6f*u+0.8f*v:u;
 float sv=wall?0.6f*v-0.8f*u:v;
 const uint8_t *a=texel_linear(map,su*scale,sv*scale,first);
 const uint8_t *b=texel_linear(map,-sv*scale,su*scale,second);
 if(!a||!b)return;
 float pigment=((a[3]+b[3])/255.0f-1.0f)*0.707107f;
 float tone=limit(1.0f+pigment*strength,0.5f,1.5f);
 for(int c=0;c<3;c++)base[c]*=tone;
 float x=((a[1]+b[2])/255.0f-1.0f)*0.707107f;
 float y=((a[2]-b[1])/255.0f)*0.707107f;
 normal[0]+=(wall?(0.6f*x-0.8f*y)*0.45f:0.25f*x)*strength;
 normal[1]+=(wall?(0.6f*y+0.8f*x)*0.45f:0.25f*y)*strength;
}

/* Charlie sheen with a bounded Neubelt visibility term for rough wool. */
static float wool_sheen(float nl,float nv,float nh){
 float d=(2.0f+1.0f/0.75f)*powf(fmaxf(0.0001f,1.0f-nh*nh),0.5f/0.75f)/
         (2.0f*3.14159265f);
 return 0.12f*d/(4.0f*fmaxf(nl+nv-nl*nv,0.05f));
}
enum ClothResponse { CLOTH_DEFAULT, CLOTH_WOOL, CLOTH_LINEN };
static void shade(const Dm1ModernScene *s,unsigned id,const float geometryN[3],
                  const float view[3],const float position[3],const float receiver[3],float u,float v,
                  float depth,const float *pointShadow,const uint8_t *sprite,
                  float out[3],float normal[3],
                  EnvironmentDiffuseCache *environmentCache,
                  const Dm1ModernMaterial *override,const float *emissive,
                  const uint8_t *floorSlope,enum ClothResponse fabric,int skin,int silk){
 int wool=fabric==CLOTH_WOOL;
 float silkPoint=0.0f;
 const Dm1ModernMaterial *m=override?override:&s->materials[id];
 int stone=!override&&m->albedo.rgba8&&
    ((id==0u&&m->albedo.rgba8==s->proceduralAlbedo[0])||
     (id==1u&&m->albedo.rgba8==s->proceduralAlbedo[1])||
     (id==7u&&m->albedo.rgba8==s->proceduralAlbedo[0]));
 if(stone){u*=0.5f;v*=0.5f;}
 float scanU=u,scanV=v;
 if(s->sourceSmoothSurfaces&&depth<6.0f&&stone&&!floorSlope)
  stone_relief_uv(&m->albedo,geometryN,view,depth,&u,&v);
 uint8_t albedoSample[4],roughnessSample[4],normalSample[4],metallicSample[4];
 int smooth=(id==0u||id==1u||id==7u||(s->sourceSmoothSurfaces&&id==12u));
 const uint8_t *a=smooth?texel_linear(&m->albedo,u,v,albedoSample):texel(&m->albedo,u,v);
 const uint8_t *r=smooth?texel_linear(&m->roughnessMap,u,v,roughnessSample):texel(&m->roughnessMap,u,v);
 const uint8_t *n=smooth?texel_linear(&m->normal,u,v,normalSample):texel(&m->normal,u,v);
 const uint8_t *metalMap=smooth?texel_linear(&m->metallicMap,u,v,metallicSample):
                                  texel(&m->metallicMap,u,v);
 float base[3],light[3],halfway[3],envDiffuse[3],envSpecular[3],reflection[3];
 float environmentBrdf[2]={0.0f,0.0f};
 float rough=limit(r?r[0]/255.0f:m->roughness,0.04f,1.0f);
 float metal=limit(metalMap?metalMap[0]/255.0f:m->metallic,0.0f,1.0f);
 float ndotl,ndotv,ndoth,vdoth,alpha2,d,g,fog;
 float point[3],pointDistance,pointFactor=0.0f,pointScatter=0.0f;
 float pointHalf[3]={0.0f,0.0f,0.0f};
 int c,filteredSpecular;
 for(c=0;c<3;c++){
  base[c]=limit(m->baseColor[c],0.0f,1.0f)*(a?s->srgbToLinear[a[c]]:1.0f)*
      (sprite?s->srgbToLinear[sprite[c]]:1.0f);
  normal[c]=geometryN[c];light[c]=s->lightDirection[c];
 }
 /* The scene-owned 1x1 source-item map represents a flat surface. Keep it
  * bound for material completeness without paying a tangent transform for
  * every sprite pixel or perturbing its authenticated silhouette. */
 if(n&&n!=s->sourceItemNormal){
  float tangent[3]={0.0f,0.0f,0.0f},bitangent[3],mapped[3];
  if(fabsf(geometryN[1])>0.5f||fabsf(geometryN[0])<=0.5f)tangent[0]=1.0f;
  else tangent[2]=1.0f;
  bitangent[0]=geometryN[1]*tangent[2]-geometryN[2]*tangent[1];
  bitangent[1]=geometryN[2]*tangent[0]-geometryN[0]*tangent[2];
  bitangent[2]=geometryN[0]*tangent[1]-geometryN[1]*tangent[0];
  /* Wall V increases with world Y on every side. N x T would
   * invert the relief on +X and -Z faces. */
  int masonry=stone&&id==0u&&s->sourceSmoothSurfaces&&fabsf(geometryN[1])<0.5f&&
      m->normal.rgba8==s->proceduralNormal[0]&&
      m->roughnessMap.rgba8==s->proceduralSurfaceRoughness[0];
  if(masonry)bitangent[1]=1.0f;
  for(c=0;c<3;c++)mapped[c]=n[c]/127.5f-1.0f;
  if(floorSlope){
   /* Keep the mineral field, but do not cross G78's joints with a
    * second layout from the generated albedo/normal/roughness maps. */
   float pigment=0.76f+(r[3]/255.0f-0.5f)*0.90f-0.020f*floorSlope[2];
   for(c=0;c<3;c++)base[c]=m->baseColor[c]*fmaxf(0.2f,pigment);
   rough=limit(m->roughness,0.04f,1.0f);
   for(c=0;c<2;c++)mapped[c]=(floorSlope[c]-128)/127.0f+(r[c+1]/255.0f-0.5f)*0.80f;
   mapped[2]=1.0f;
  }
  if(override&&id!=12u){
   mapped[0]*=limit(s->creatureMeshDetailStrength,0.0f,1.0f);
   mapped[1]*=limit(s->creatureMeshDetailStrength,0.0f,1.0f);
  }
  if(stone&&s->sourceSmoothSurfaces&&depth<6.0f&&
     m->roughnessMap.rgba8==s->proceduralSurfaceRoughness[id==1u]){
   uint8_t sample[4],finish[4];
   const uint8_t *grain=texel_linear(&m->roughnessMap,u*2.0f,v*2.0f,sample);
   if(grain){
    float fade=stone_smooth(limit((6.0f-depth)*0.25f,0.0f,1.0f));
    float brightness=1.0f+(grain[3]/255.0f-0.5f)*1.5f*fade;
    for(c=0;c<3;c++)base[c]*=brightness;
    mapped[0]+=(grain[1]/255.0f-0.5f)*1.3f*fade;
    mapped[1]+=(grain[2]/255.0f-0.5f)*1.3f*fade;
    float strength=masonry?7.0f*stone_smooth(limit((2.25f-depth)*0.8f,0.0f,1.0f)):
                   floorSlope?9.0f*floorSlope[3]/255.0f:0.0f;
    if(strength>0.0f)
     stone_scan_detail(&m->roughnessMap,scanU,scanV,masonry,strength,base,mapped);
    const uint8_t *nfinish=m->normal.rgba8==s->proceduralNormal[id==1u]?
       texel_linear(&m->normal,u*2.0f,v*2.0f,finish):NULL;
    if(nfinish)rough=limit(rough+(nfinish[3]/255.0f-131.0f/255.0f)*0.45f*fade,0.04f,1.0f);
    /* The larger fractures in the scan follow the raised blocks.
     * Fade this second scale between the 0.415 bed and the worn face. */
    if(masonry&&a&&r){
     float face=stone_smooth(limit((a[3]/255.0f-0.415f)/0.105f,0.0f,1.0f));
     float relief=face*fade;
     float tone=1.0f+relief*(r[3]/255.0f-0.5f)*3.2f;
     for(c=0;c<3;c++)base[c]*=tone;
     for(c=0;c<2;c++)mapped[c]+=(r[c+1]/255.0f-0.5f)*5.5f*relief;
    }
   }
  }
  /* A filtered normal shorter than unit length represents unresolved
   * variation. Broaden the specular lobe to reduce distant highlights
   * flickering, matching the GPU material filtering. */
  {
   float variance=fmaxf(0.0f,1.0f-dot(mapped,mapped));
   rough=powf(limit(rough*rough*rough*rough+variance*0.25f,
                    0.00000256f,1.0f),0.25f);
  }
  for(c=0;c<3;c++)normal[c]=tangent[c]*mapped[0]+bitangent[c]*mapped[1]+geometryN[c]*mapped[2];
  unit(normal);
 }
 unit(light);for(c=0;c<3;c++)halfway[c]=light[c]+view[c];unit(halfway);
 for(c=0;c<3;c++)point[c]=s->pointLightPosition[c]-position[c];
 pointDistance=sqrtf(dot(point,point));
 if(s->pointLightIntensity>0.0f&&s->pointLightRadius>0.0f&&
    pointDistance>0.0001f&&
    pointDistance<s->pointLightRadius){
  float falloff=1.0f-pointDistance/s->pointLightRadius;
  float attenuation=falloff*falloff;
  if(s->pointLightPhysical){
   float ratio=pointDistance/s->pointLightRadius;
   float window=1.0f-ratio*ratio*ratio*ratio;
   attenuation=window*window/fmaxf(pointDistance*pointDistance,0.0625f);
  }
  unit(point);
  float power=attenuation*fmaxf(0.0f,s->pointLightIntensity)*
      (pointShadow?point_shadow_visibility(s,pointShadow,position):1.0f);
  pointFactor=power*limit(dot(normal,point),0.0f,1.0f);
  if(silk)silkPoint=power*dm1_silk_diffuse(dot(normal,point));
  if(skin){
   float nl=dot(normal,point);
   pointScatter=power*(fmaxf(0.0f,(nl+0.25f)/1.25f)-fmaxf(nl,0.0f));
  }
  if(pointFactor>0.0f){
  for(c=0;c<3;c++)pointHalf[c]=view[c]+point[c];
  unit(pointHalf);
  }
 }
 for(c=0;c<3;c++)reflection[c]=2.0f*dot(normal,view)*normal[c]-view[c];
 unit(reflection);environment_diffuse_cached(s,normal,envDiffuse,environmentCache);
 filteredSpecular=specular_environment_sample(s,reflection,rough,envSpecular);
 if(!filteredSpecular)
  environment(s,reflection,envSpecular);
 ndotl=limit(dot(normal,light),0.0f,1.0f);ndotv=limit(dot(normal,view),0.001f,1.0f);
 if(filteredSpecular)
  specular_sample_brdf(s->specularEnvironment,ndotv,rough,environmentBrdf);
 ndoth=limit(dot(normal,halfway),0.0f,1.0f);vdoth=limit(dot(view,halfway),0.0f,1.0f);
 alpha2=rough*rough*rough*rough;
 d=alpha2/(3.14159265f*powf(ndoth*ndoth*(alpha2-1.0f)+1.0f,2.0f));
 g=(2.0f*ndotv/(ndotv+sqrtf(alpha2+(1.0f-alpha2)*ndotv*ndotv)))*
   (2.0f*ndotl/(ndotl+sqrtf(alpha2+(1.0f-alpha2)*ndotl*ndotl)+0.0001f));
 /* The directional and environment terms light real geometry. The torch
  * and emission have independent power, and G79 has its own response. */
 float room=(id==0u||id==1u||emissive||(id==12u&&s->sourceFramePaint)||
             (id==7u&&!s->sourceCeilingLight))?s->srgbToLinear[s->sourceRoomWhite]:1.0f;
 float sunlight=(ndotl>0.0f||skin||silk)?dm1_modern_sun_surface(s,receiver):1.0f;
 fog=1.0f-expf(-depth*0.025f);
 for(c=0;c<3;c++){
  float f0=0.04f*(1.0f-metal)+base[c]*metal;
  float fresnel=f0+(1.0f-f0)*powf(1.0f-vdoth,5.0f);
  float spec=d*g*fresnel/(4.0f*ndotv*ndotl+0.0001f);
  float direct=((1.0f-metal)*base[c]/3.14159265f+spec)*s->lightColor[c]*s->lightIntensity*ndotl*sunlight*canopy_visibility(s,position);
  if(silk)direct+=base[c]*(dm1_silk_diffuse(dot(normal,light))-ndotl)*
                   s->lightColor[c]*s->lightIntensity*sunlight*canopy_visibility(s,position)/3.14159265f;
  if(wool)direct+=base[c]*wool_sheen(ndotl,ndotv,ndoth)*s->lightColor[c]*
                  s->lightIntensity*ndotl*sunlight*canopy_visibility(s,position);
  if(skin){
   static const float scatter[3]={0.35f,0.12f,0.06f};
   float wrap=fmaxf(0.0f,(dot(normal,light)+0.25f)/1.25f)-ndotl;
   direct+=base[c]*scatter[c]*wrap*s->lightColor[c]*s->lightIntensity*sunlight*canopy_visibility(s,position)/3.14159265f;
  }
  /* G613-G616 are mostly white and light grey. Let the matte linen
   * scatter more of the room light while retaining F0337 dimming. */
  float ambient=envDiffuse[c]*base[c]*(1.0f-metal)*(fabric==CLOTH_LINEN?0.92f:0.55f)+
      envSpecular[c]*(filteredSpecular?
          f0*environmentBrdf[0]+environmentBrdf[1]:
          fresnel*(1.0f-rough));
  if(wool)ambient+=envDiffuse[c]*base[c]*0.035f*powf(1.0f-ndotv,3.0f);
  float pointDirect=base[c]*(1.0f-metal)*s->pointLightColor[c]*(silk?silkPoint:pointFactor)/3.14159265f;
  if(skin){
   static const float scatter[3]={0.35f,0.12f,0.06f};
   pointDirect+=base[c]*scatter[c]*pointScatter*s->pointLightColor[c]/3.14159265f;
  }
  float pointSpecular=0.0f;
  if(pointFactor>0.0f){
  float pointNl=limit(dot(normal,point),0.0f,1.0f);
  float pointNh=limit(dot(normal,pointHalf),0.0f,1.0f);
  float pointVh=limit(dot(view,pointHalf),0.0f,1.0f);
  float pointD=alpha2/(3.14159265f*powf(pointNh*pointNh*(alpha2-1.0f)+1.0f,2.0f));
  float pointG=(2.0f*ndotv/(ndotv+sqrtf(alpha2+(1.0f-alpha2)*ndotv*ndotv)))*
      (2.0f*pointNl/(pointNl+sqrtf(alpha2+(1.0f-alpha2)*pointNl*pointNl)+0.0001f));
  float pointF=f0+(1.0f-f0)*powf(1.0f-pointVh,5.0f);
  float pointSpecularFactor=pointD*pointG*pointF/
      (4.0f*ndotv*pointNl+0.0001f);
  pointSpecular=pointSpecularFactor*s->pointLightColor[c]*pointFactor;
  if(wool)pointSpecular+=base[c]*wool_sheen(pointNl,ndotv,pointNh)*
                            s->pointLightColor[c]*pointFactor;
  }
  float ceilingBounce=id==7u?
      base[c]*(s->sourceCeilingLight?1.0f:fmaxf(0.0f,s->sourceCeilingBounce)):0.0f;
  out[c]=((direct+ambient)*room+pointDirect+pointSpecular+ceilingBounce+
          (emissive?emissive[c]:0.0f))*(1.0f-fog)+
      s->environmentColor[c]*room*fog;
 }

}

/* Reconstruct color within the source owner's footprint. The nearest
 * texel still decides ownership, so filtering cannot move an outline. */
static void source_surface_sample(const Dm1ModernScene *s,int px,int py,
    int scale,unsigned owner,int channel,uint8_t out[4]){
 float x=(px+0.5f)/scale-0.5f,y=(py+0.5f)/scale-0.5f;
 int x0=(int)floorf(x),y0=(int)floorf(y);
 float tx=x-x0,ty=y-y0,sum=0.0f,value[4]={0};
 /* Shape reconstructed stone luminance and floor relief into a smooth
  * bevel. This preserves the source grid's ownership at every tap. */
 if((owner==1u||owner==2u)&&(channel==2||channel==3)){
  tx=stone_smooth(tx);ty=stone_smooth(ty);
 }
 for(int j=0;j<2;j++)for(int i=0;i<2;i++){
  int xx=x0+i,yy=y0+j;
  float weight=(i?tx:1.0f-tx)*(j?ty:1.0f-ty);
  if(xx<0)xx=0;if(xx>223)xx=223;if(yy<0)yy=0;if(yy>135)yy=135;
  size_t at=(size_t)yy*s->sourceSurfaceOwnerStride+xx;
  if(s->sourceSurfaceOwner[at]!=owner)continue;
  if(channel==1){
   const uint8_t *p=s->sourceWallOrnamentsRgba+((size_t)yy*224u+xx)*4u;
   if(!p[3])continue;
   for(int c=0;c<4;c++)value[c]+=weight*p[c];
  }else if(channel==3){
   const uint8_t *p=s->sourceFloorRelief+((size_t)yy*224u+xx)*3u;
   for(int c=0;c<3;c++)value[c]+=weight*p[c];
  }else if(channel==2){
   const uint8_t *luma=s->sourceSurfaceLuminance?
       s->sourceSurfaceLuminance:s->sourcePlaneLuminance;
   value[0]+=weight*luma[at];
  }else{
   value[0]+=weight*s->sourceSurfaceDetail[at];
  }
  sum+=weight;
 }
 if(sum>0.0f)for(int c=0;c<4;c++)
  out[c]=(uint8_t)limit(value[c]/sum+0.5f,0.0f,255.0f);
}

static float wall_hit(const Dm1ModernScene *s,float x,float z,float dx,float dz,
                      int viewWestEast,
                      float *hitX,float *hitZ,float n[3],unsigned *material,
                      int *isDoor,float *doorLocal){
 int cx=(int)floorf(x),cz=(int)floorf(z),sx=dx<0?-1:1,sz=dz<0?-1:1,k;
 float deltaX=fabsf(dx)>0.00001f?fabsf(1.0f/dx):1.0e30f;
 float deltaZ=fabsf(dz)>0.00001f?fabsf(1.0f/dz):1.0e30f;
 float edgeX=(sx>0?cx+1.0f-x:x-cx)*deltaX;
 float edgeZ=(sz>0?cz+1.0f-z:z-cz)*deltaZ;
 for(k=0;k<2*DM1_MODERN_GRID_SIZE+2;k++){
  float distance;int side;
  if(edgeX<edgeZ){distance=edgeX;edgeX+=deltaX;cx+=sx;side=0;}
  else{distance=edgeZ;edgeZ+=deltaZ;cz+=sz;side=1;}
  if(cx<0||cz<0||cx>=DM1_MODERN_GRID_SIZE||cz>=DM1_MODERN_GRID_SIZE){
   int previousX=cx-(side==0?sx:0),previousZ=cz-(side==1?sz:0);
   /* F0151 supplies a virtual wall beyond an open source boundary. The GL
    * mesh emits this face for source-owned views; the ray marcher must stop
    * at the same plane instead of shading floor outside the dungeon. */
   if((s->sourceSurfaceOwner||s->worldBoundaryWalls)&&previousX>=0&&previousZ>=0&&
      previousX<DM1_MODERN_GRID_SIZE&&previousZ<DM1_MODERN_GRID_SIZE&&
      dm1_modern_open_boundary_cell(s,previousX,previousZ,viewWestEast)){
    *hitX=x+dx*distance;*hitZ=z+dz*distance;
    n[0]=side==0?-(float)sx:0.0f;n[1]=0.0f;
    n[2]=side==1?-(float)sz:0.0f;
    *material=0;*isDoor=0;
    *doorLocal=side==0?*hitZ-previousZ:*hitX-previousX;
    return distance;
   }
   break;
  }
  if(s->solid[cz][cx]){
   if(dm1_modern_source_door_side(s,cx,cz,viewWestEast))
    continue; /* ReDMCSB F0172: door side aspect renders as corridor. */
   *isDoor=s->sourceClass[cz][cx]==4;
   if(*isDoor){
    float center=distance+(side==0?0.5f*deltaX:0.5f*deltaZ);
    /* A nearer side wall can occlude the recessed door. The classic viewport
     * draws nearby wall squares over the door bitmap (ReDMCSB DUNVIEW.C
     * F0116/F0128); the ray must not extend the slab through that wall. */
    int wallX=cx+(side==1?sx:0),wallZ=cz+(side==0?sz:0);
    float cross=side==0?edgeZ:edgeX;
    if(cross<center&&wallX>=0&&wallZ>=0&&
       wallX<DM1_MODERN_GRID_SIZE&&wallZ<DM1_MODERN_GRID_SIZE&&
       s->solid[wallZ][wallX]){
     distance=cross;cx=wallX;cz=wallZ;side=1-side;
     *isDoor=0;
    }else distance=center;
   }
   *hitX=x+dx*distance;*hitZ=z+dz*distance;
   *doorLocal=side==0?*hitZ-cz:*hitX-cx;
   n[0]=side==0?-(float)sx:0.0f;n[1]=0.0f;n[2]=side==1?-(float)sz:0.0f;
   if(*isDoor && s->sourceDoor[cz][cx].present &&
      !s->sourceDoor[cz][cx].panelPreviewMaterialId &&
      dm1_modern_source_beyond_d3(s,x,z,cx,cz)){
    *material=0;*isDoor=0;
   }else *material=s->materialId[cz][cx];
   return distance;
  }
 }
 return 1.0e30f;
}

int dm1_modern_source_wall_columns(const Dm1ModernScene *s,
    const Dm1ModernCamera *camera,int width,int supersample,
    uint8_t *columns,size_t capacity){
 if(!s||!camera||!columns||width<1||width>DM1_MODERN_SOURCE_MAX_SCALE*224||
    capacity<(size_t)width*4u)return 0;
 float fx=cosf(camera->yawRadians),fz=sinf(camera->yawRadians);
 float plane=tanf(camera->fieldOfViewRadians*0.5f);
 memset(columns,0,(size_t)width*4u);
 /* Match render_columns and the GL jitter clip. The high-resolution
  * pass doubles both the sample count and the jitter in pixel units.
  * A single PC34 column can straddle two different wall faces. */
 for(int pass=0;pass<=(supersample!=0);pass++){
  int samples=width*(pass+1);
  float jitter=camera->jitterX*(pass+1);
  for(int col=0;col<samples;col++){
   float sx=(2.0f*(col+0.5f-jitter)/samples-1.0f)*plane;
   float x,z,n[3],doorLocal;
   unsigned material;
   int isDoor;
   float distance=wall_hit(s,camera->x,camera->z,fx-fz*sx,fz+fx*sx,
       fabsf(fx)>=fabsf(fz),&x,&z,n,&material,&isDoor,&doorLocal);
   if(distance<=0.0f||distance>64.0f||isDoor)continue;
   /* Zero denotes no wall. Grid coordinates 0..32 fit in six
    * bits after adding one. Bit 6 selects the Z plane. */
   int slot=pass?(col/2)*4+1+(col&1):col*4;
   columns[slot]=(uint8_t)(n[0]!=0.0f?1+lroundf(x):65+lroundf(z));
  }
 }
 return 1;
}

static void previous_pixel(const Dm1ModernCamera *camera,float x,float y,float z,
                           int width,int height,float *outX,float *outY){
 float dx=x-camera->previousX,dz=z-camera->previousZ;
 float fx=cosf(camera->previousYawRadians),fz=sinf(camera->previousYawRadians);
 float forward=dx*fx+dz*fz,right=-dx*fz+dz*fx;
 float focal=width/(2.0f*tanf(camera->fieldOfViewRadians*0.5f));
 if(forward<=0.01f){*outX=-100000.0f;*outY=-100000.0f;return;}
 *outX=width*0.5f+right*focal/forward+camera->previousJitterX;
 *outY=height*0.5f-y*focal/forward+camera->previousJitterY;
}

typedef struct CreatureCpuVertex {
 float x,y,depth,world[3],previousWorld[3],normal[3],color[3],emissive[3],roughness,metallic,u,v,turn;
} CreatureCpuVertex;

static float creature_edge(const CreatureCpuVertex *a,const CreatureCpuVertex *b,
                           float x,float y)
{
 return (x-a->x)*(b->y-a->y)-(y-a->y)*(b->x-a->x);
}

/* Texture-space surface contrast. Match GL's repeating bilinear filter,
 * preserving the independent corner UVs at each seam. */
static float creature_contrast(const uint8_t *map,int size,float u,float v){
 const int mask=size-1;
 float x=(u-floorf(u))*size-0.5f,y=(v-floorf(v))*size-0.5f;
 int x0=(int)floorf(x),y0=(int)floorf(y);
 float tx=x-x0,ty=y-y0;
 const uint8_t *top=map+(y0&mask)*size;
 const uint8_t *bottom=map+((y0+1)&mask)*size;
 float a=(1.0f-tx)*top[x0&mask]+tx*top[(x0+1)&mask];
 float b=(1.0f-tx)*bottom[x0&mask]+tx*bottom[(x0+1)&mask];
 return ((1.0f-ty)*a+ty*b)/128.0f;
}

/* Repeat staggered leaf tips around the G603 crown, with a bright fold
 * on one edge. The bark splits along the trunk. Keep the angular grain
 * periodic at the UV seam. Match the Modern GL fragment program. */
static float screamer_detail(float u,float v,int bark,float strike,float *dx,float *dy,float *fleck){
 if(bark){
  float angle=u*6.28318530718f;
  float warp=sinf(angle*9.0f+v*13.0f);
  float ridge=angle*63.0f+1.9f*warp+0.6f*sinf(angle*22.0f-v*24.0f);
  /* G603/G604 retain 38/41 grey bark pixels (12). Stagger short
   * streaks along the grain and repeat at the trunk seam. */
  float x=u*34.0f+0.22f*warp;
  float y=v*8.0f+0.5f*floorf(x);
  float seed=(5.0f*floorf(x)+7.0f*floorf(y)+0.125f)/17.0f;
  x-=floorf(x)+0.5f;y-=floorf(y)+0.5f;
  if(seed-floorf(seed)<0.32f)
   *fleck=fmaxf(0.0f,1.0f-13.0f*x*x-7.0f*y*y)*limit(5.0f-10.0f*fabsf(v-0.54f),0.0f,1.0f);
  /* The long split follows U around the trunk. Keep the smaller
   * colour harmonics out of the relief to limit distant shimmer. */
  *dx=0.32f*cosf(ridge);*dy=0.0f;
  return 0.26f*sinf(ridge)+0.14f*sinf(2.0f*ridge+v*5.0f);
 }
 float x=u*59.0f+0.56f*sinf(v*61.0f+u*14.0f);
 float y=v*45.0f+0.52f*sinf(u*37.0f-v*18.0f);
 x+=0.47f*floorf(y);
 float fold=x-floorf(x)-0.5f,edge=fabsf(fold);
 float tip=y-floorf(y)+1.9f*edge*edge;
 /* Slope of the main fold in leaf-local coordinates. */
 *dy=-0.23f*sinf(5.3f*tip-1.6f);
 *dx=3.8f*fold*(*dy);
 /* G603/G604 contain 64/68 cyan pixels. Scatter them on raised folds
  * in rest space, keeping both gait and strike free of flicker. */
 float seed=floorf(x)*0.7548777f+floorf(y)*0.5698403f;
 float offset=y-floorf(y)-0.34f;
 if(seed-floorf(seed)<0.31f)
  *fleck=fmaxf(0.0f,1.0f-8.0f*fold*fold-9.0f*offset*offset);
 /* The dark spots in the top 24 rows spread from 22 pixels in
  * G603 to 83 in G604. Keep the same centers on the swaying cap. */
 float row=14.0f*v+0.14f*sinf(31.0f*u);
 float col=15.0f*u+0.47f*floorf(row)+0.19f*sinf(29.0f*v);
 float a=col-floorf(col)-0.5f,b=row-floorf(row)-0.5f;
 float radius=0.095f+0.092f*limit(strike,0.0f,1.0f);
 float spot=limit(0.5f+74.0f*(radius*radius-a*a-b*b),0.0f,1.0f);
 *fleck*=1.0f-spot;
 float leaf=0.57f*cosf(5.3f*tip-1.6f)+0.19f*sinf(13.0f*edge+tip);
 return leaf-spot*(leaf+0.99f);
}

/* G635–638. Leave the existing palette gradients under the fine skin
 * relief. The Bob skin uses planar coordinates without a wrap seam. */
static float trolin_detail(float u,float v,float *dx,float *dy){
 float a=1.77f*u+2.6f*sinf(6.0f*v+0.36f*u);
 float b=47.0f*v+1.4f*sinf(0.9f*u-19.0f*v);
 /* Stagger fine pebbles along the folds. Keep the raised centre
  * smooth and darken the valleys between adjacent patches. */
 float sa=sinf(a),cb=cosf(b);
 float row=30.0f*v+0.21f*sa,col=1.61f*u+0.41f*floorf(row)+0.23f*cb;
 float x=col-floorf(col)-0.5f,y=row-floorf(row)-0.5f;
 float patch=fmaxf(0.0f,1.0f-4.0f*(x*x+y*y));
 *dx=0.16f*cosf(a)*cb-0.85f*x*patch;
 *dy=-0.16f*sa*sinf(b)-0.85f*y*patch;
 return 0.26f*sa*cb+0.11f*sinf(2.0f*a+b)+0.28f*(patch*patch-0.26f);
}

/* G584–587, G600–602 and G653–656. Follow the shell coordinates with shallow
 * ridges. Stagger the small pits so they do not form straight rows. */
static float chitin_detail(float u,float v,float *dx,float *dy){
 float a=u+17.0f*v,b=0.85f*u-20.0f*v;
 float ridge=3.0f*a+1.3f*sinf(b);
 float x=0.54f*b+0.19f*sinf(a),y=0.70f*a+0.29f*cosf(b);
 x-=floorf(x+0.5f);y-=floorf(y+0.5f);
 float pit=fmaxf(0.0f,1.0f-24.0f*(x*x+y*y));
 float slope=0.14f*cosf(ridge),edge=2.3f*pit;
 *dx=slope+edge*(x+y);
 *dy=slope+edge*(y-x);
 return 0.18f*sinf(ridge)+0.085f*cosf(2.0f*ridge+b)-0.44f*pit*pit;
}

/* Low ridges and finer striations on the ochre Demon hide. Both
 * waves are periodic across the seam on each coiled arm. */
static float demon_detail(float u,float v,float *dx,float *dy){
 float a=6.28318530718f*u;
 float warp=2.0f*a+11.0f*v;
 float ridge=13.0f*a+1.4f*sinf(warp)+0.7f*sinf(31.0f*v-a);
 float fibre=2.0f*ridge+0.8f*sinf(19.0f*v+a);
 *dx=0.16f*cosf(ridge)+0.08f*cosf(fibre);
 *dy=0.035f*cosf(warp)*cosf(ridge);
 return 0.13f*sinf(ridge)+0.07f*sinf(fibre);
}

/* Gather the Magenta Worm's fine wrinkles inside each existing fold.
 * Fade the pattern at the narrow tail to avoid pinching at the tip. */
static float worm_detail(float u,float v,float *dx,float *dy){
 float angle=6.28318530718f*u,fold=6.28318530718f*v;
 float gather=(0.62f+0.38f*cosf(fold))*fminf(1.0f,v*0.25f);
 float pleat=27.0f*angle+1.6f*sinf(9.0f*angle+fold);
 float lip=3.0f*fold+0.55f*sinf(13.0f*angle+fold);
 *dx=0.21f*gather*cosf(pleat);
 *dy=0.20f*gather*cosf(lip);
 return gather*(0.19f*sinf(pleat)+0.23f*sinf(lip));
}

/* Nearest of two staggered rows gives each G639 eye a hexagonal
 * array of small convex lenses. Keep the original dark pigment. */
static float wasp_detail(float u,float v,float *dx,float *dy){
 float x=20.0f*u,y=10.0f*v;
 float a=x-floorf(x+0.5f),b=1.7320508f*(y-floorf(y+0.5f));
 float c=x-floorf(x)-0.5f,d=1.7320508f*(y-floorf(y)-0.5f);
 if(c*c+d*d<a*a+b*b){a=c;b=d;}
 *dx=-0.65f*a;*dy=-0.65f*b;
 return 0.20f-1.5f*(a*a+b*b);
}

/* The Skeleton study's GLB omits the procedural bone finish.
 * Vary the ivory under shallow pores and fine longitudinal grain. */
static float bone_detail(float u,float v,float *dx,float *dy){
 float a=59.0f*u+1.6f*sinf(31.0f*v),b=44.0f*v+1.4f*cosf(27.0f*u);
 float x=2.3f*a+0.9f*sinf(4.0f*b),y=2.8f*b+1.2f*sinf(3.0f*a);
 float sx=sinf(x),sy=sinf(y),pore=fmaxf(0.0f,sx*sy-0.38f);
 *dx=0.25f*pore*cosf(x)*sy+0.145f*cosf(3.0f*a+b);
 *dy=0.25f*pore*sx*cosf(y)+0.10f*cosf(a-b);
 return -0.07f+0.17f*sinf(a)*cosf(b)+0.07f*sinf(3.0f*a+b)-0.58f*pore*pore;
}

/* Cross the G651 pool and G652 surge with two waves. Their slopes
 * steer the reflection while the crests catch a narrow highlight. */
static float water_detail(float u,float v,float *dx,float *dy){
 float a=6.28318530718f*u,b=6.28318530718f*v;
 float h=a+0.65f*sinf(b),k=b+0.45f*sinf(2.0f*a-b);
 float ch=cosf(h),ck=cosf(k),bend=0.45f*cosf(2.0f*a-b);
 *dx=0.19f*ch+0.26f*bend*ck;
 *dy=0.13f*(1.0f-bend)*ck+0.1235f*cosf(b)*ch;
 float wave=0.6f*sinf(h)+0.4f*sinf(k);
 float crest=fmaxf(0.0f,wave-0.60f);
 return 0.30f*wave+1.35f*crest*crest;
}

/* The Animated Armour study lofts eight flutes around each plate.
 * Turn the steel highlights across the ridges and finer polish marks. */
static float plate_detail(float u,float v,float *dx,float *dy){
 float angle=6.28318530718f*u;
 float waist=limit((1.36f-v)*12.5f,0,1);
 float bevor=limit((v-1.95f)*16.0f,0,1);
 float depth=(0.096f+0.072f*waist+0.136f*bevor)*limit((2.17f-v)*16.0f,0,1);
 float flute=8.0f*angle,grain=193.0f*v+1.4f*sinf(3.0f*angle+12.0f*v);
 float polish=0.55f+0.45f*cosf(23.0f*angle+29.0f*v);
 *dx=-depth*sinf(flute);
 *dy=polish*(0.055f*cosf(grain)+0.035f*cosf(1.7f*grain));
 return 0.62f*depth*cosf(flute)+0.033f*polish*sinf(grain);
}

static int draw_creature_mesh(const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,const Dm1ModernPrimitive *p,
    const Dm1ModernFrame *frame,float fx,float fz,float focal,
    const float *pointShadow,EnvironmentDiffuseCache *cache)
{
 /* Stone creatures use the built-in wall's mineral grain alone. Custom
  * roughness maps have no such channel and must stay off the creature. */
 int stoneGrain=dm1_creature_stone_surface(p,0)&&
    scene->creatureMeshDetailStrength>0.0f&&scene->materials[0].albedo.rgba8&&
    scene->materials[0].albedo.rgba8==scene->proceduralAlbedo[0]&&
    scene->materials[0].roughnessMap.rgba8==scene->proceduralSurfaceRoughness[0];
 const uint8_t *contrast=p->kind!=DM1_MODERN_CREATURE?NULL:
    p->sourceCreatureType==10?dm1_modern_mummy_cloth:
    p->sourceCreatureType==2?dm1_modern_giggler_detail:
    p->sourceCreatureType==3?dm1_modern_wizard_iris:
    p->sourceCreatureType==4?dm1_modern_pain_rat_detail:NULL;
 const DM1ModernCreatureMesh *mesh=NULL,*prior=NULL;
 Dm1ModernPrimitive previous;
 float previousScale=0.0f;
 int articulated=0;
 DM1ModernCreatureMaterial materials[DM1_MODERN_CREATURE_MATERIALS];
 CreatureCpuVertex *vertices=NULL;
 float scale;
 int result=0,sourceScale=source_pixel_scale(frame);
 if(!dm1_modern_lateral_mesh(scene,p,frame->width,frame->height) &&
    (!sourceScale||!p->sprite.rgba8||
    (p->sourceVisibility.rgba8&&
     (p->sourceVisibility.width!=224||p->sourceVisibility.height!=136||
      p->sourceVisibility.strideBytes<224*4))||
    p->sourceCreatureFacing>3u||p->sourceMaskX<0||p->sourceMaskY<33||
    p->sourceMaskX+p->sprite.width>224||p->sourceMaskY+p->sprite.height>169))
  return 0;
 Dm1ModernFlaskRect rect={0};
 float *behind=NULL;
 int stack=dm1_modern_flask_rect(scene,p,sourceScale,&rect);
 Dm1ModernPrimitive itemPose;
 const DM1ModernCreatureImport *asset;
 if(p->sourceItemMesh){
  if(p->kind!=DM1_MODERN_ITEM||p->sourceCreatureMesh||p->sourceItemFacing>3u)return 0;
  asset=dm1_modern_item_drawn_pose(p);
  if(!asset)return 0;
  itemPose=*p;itemPose.sourceCreatureFacing=p->sourceItemFacing;
  itemPose.hasPreviousCreaturePose=0;p=&itemPose;
  mesh=asset->rest;
 }else{
  asset=dm1_modern_creature_import(p->sourceCreatureType);
  mesh=dm1_creature_draw_mesh(p,p->creaturePhase,p->creatureAttack);
 }
 if(!mesh)goto done;
 vertices=calloc(mesh->vertexCount,sizeof(*vertices));
 if(!vertices)goto done;
 /* Reused item primitives can carry an unrelated creature ID. */
 scale=p->sourceItemMesh?dm1_creature_horizontal_scale(mesh,p->width):
       dm1_creature_pose_horizontal_scale(mesh,p->width,p->height,p->sourceCreatureType);
 if(scale<=0.0f)goto done;
 articulated=dm1_creature_previous_pose(p,mesh,&previous,&prior,&previousScale);
 if(p->sourceItemMesh){
  memset(materials,0,sizeof(materials));
  memcpy(materials,asset->materials,asset->materialCount*sizeof(materials[0]));
 }else for(unsigned i=0;i<DM1_MODERN_CREATURE_MATERIALS;i++)
  if(!dm1_creature_pose_material(p,(int)i,&materials[i]))goto done;
 const DM1ModernCreatureFinish *finish=asset?NULL:
    dm1_modern_creature_finish(p->sourceCreatureType,mesh->vertexCount);
 for(unsigned i=0;i<mesh->vertexCount;i++){
  const DM1ModernCreatureVertex *v=&mesh->vertices[i];
  CreatureCpuVertex *out=&vertices[i];
  DM1ModernCreatureMaterial mat;
  float dx,dz,side;
  if(v->material>=DM1_MODERN_CREATURE_MATERIALS)goto done;
  mat=dm1_creature_vertex_material(p,materials,v,finish,i);
  if(asset && p->kind==DM1_MODERN_CREATURE && p->sourceCreatureType==10)
   out->turn=dm1_mummy_linen_turn(&asset->rest->vertices[i]);
  if(asset && p->kind==DM1_MODERN_CREATURE && p->sourceCreatureType==4 && !v->material)
   out->turn=dm1_rat_tail_turn(&asset->rest->vertices[i]);
  dm1_creature_transform(p,v,scale,out->world,out->normal);
  if(articulated){
   float ignored[3];
   dm1_creature_transform(&previous,&prior->vertices[i],previousScale,
                          out->previousWorld,ignored);
  }else{
   out->previousWorld[0]=out->world[0]+p->previousX-p->x;
   out->previousWorld[1]=out->world[1]+p->previousY-p->y;
   out->previousWorld[2]=out->world[2]+p->previousZ-p->z;
  }
  dx=out->world[0]-camera->x;dz=out->world[2]-camera->z;
  out->depth=dx*fx+dz*fz;
  if(out->depth<=0.05f)goto done;
  side=-dx*fz+dz*fx;
  out->x=frame->width*0.5f+side*focal/out->depth+camera->jitterX;
  out->y=frame->height*0.5f-out->world[1]*focal/out->depth+camera->jitterY;
  for(int c=0;c<3;c++){
   out->color[c]=mat.baseColor[c];out->emissive[c]=mat.emissive[c];
  }
  out->roughness=mat.roughness;out->metallic=mat.metallic;out->u=v->u;out->v=v->v;
 }
 /* Snapshot the shaded floor and preceding items before the first
  * triangle of the flask. Never feed back its own far-facing surface. */
 if(stack){
  behind=malloc((size_t)rect.w*rect.h*3*sizeof(float));
  if(!behind)goto done;
  for(int row=0;row<rect.h;row++)
   memcpy(behind+3*row*rect.w,frame->hdrRgb+3*((rect.y+row)*frame->width+rect.x),
          rect.w*3*sizeof(float));
 }
 const int isolatedItem=p->sourceItemMesh && p->materialId==13 &&
     p->sourceVisibility.rgba8 && scene->primitiveCount==1 && scene->sourceSurfaceLuminance;
 float floorDiffuse[3];
 if(isolatedItem){
  float light[3]={scene->lightDirection[0],scene->lightDirection[1],scene->lightDirection[2]};
  unit(light);
  float direct=fmaxf(light[1],0.0f)*scene->lightIntensity/3.14159265f;
  for(int k=0;k<3;k++)
   floorDiffuse[k]=scene->materials[1].baseColor[k]*scene->sourceStaticHdrScale*
       scene->srgbToLinear[scene->sourceRoomWhite]*
       (direct*scene->lightColor[k]+scene->environmentColor[k]*0.55f);
 }
 for(unsigned i=0;i<mesh->indexCount;i+=3){
  const CreatureCpuVertex *a,*b,*c;
  float area;
  int left,right,top,bottom;
  if(i+2>=mesh->indexCount||mesh->indices[i]>=mesh->vertexCount||
     mesh->indices[i+1]>=mesh->vertexCount||mesh->indices[i+2]>=mesh->vertexCount)
   goto done;
  a=&vertices[mesh->indices[i]];b=&vertices[mesh->indices[i+1]];
  c=&vertices[mesh->indices[i+2]];
  CreatureCpuVertex corners[3];
  if(asset){
   for(unsigned k=0;k<3;k++){
    unsigned index=asset->corners[i+k];
    if(index>=asset->surfaceCount)goto done;
    const DM1ModernCreatureSurface *surface=asset->surfaces+index;
    corners[k]=vertices[mesh->indices[i+k]];
    /* Only independent corner samples can replace the posed normal. */
    if(asset->corners!=asset->rest->indices)
     dm1_creature_surface_normal(p,mesh,surface,scale,corners[k].normal);
    dm1_creature_surface_color(p,asset->rest->vertices+mesh->indices[i+k],surface,corners[k].color);
    if(p->kind==DM1_MODERN_CREATURE && p->sourceCreatureType==2)
     dm1_giggler_arm(asset->rest->vertices+mesh->indices[i+k],camera,corners[k].world[0],
                     corners[k].world[1],corners[k].world[2],corners[k].normal,corners[k].color);
    corners[k].u=surface->u;corners[k].v=surface->v;
    corners[k].roughness=surface->roughness;corners[k].metallic=surface->metallic;
   }
   float face[3];
   if(dm1_rockpile_facet(p,mesh,i,scale,face))
    for(int k=0;k<3;k++)dm1_rockpile_normal(face,corners[k].normal);
   a=corners;b=corners+1;c=corners+2;
  }
  float au=a->u,bu=b->u,cu=c->u;
  int chitin=!p->sourceItemMesh&&p->kind==DM1_MODERN_CREATURE&&
             (dm1_modern_scorpion_shell(p->sourceCreatureType,mesh->indices[i])||
              dm1_modern_ruster_chitin(p->sourceCreatureType,mesh->indices[i])||
              (p->sourceCreatureType==21&&mesh->vertices[mesh->indices[i]].material==0));
  int bone=!p->sourceItemMesh&&p->sourceCreatureType==12&&
           mesh->vertices[mesh->indices[i]].material==0;
  int water=!p->sourceItemMesh&&p->sourceCreatureType==20&&
            mesh->vertices[mesh->indices[i]].material<3;
  int streaks=chitin||bone||water||(!p->sourceItemMesh&&p->sourceCreatureType==16&&
             mesh->vertices[mesh->indices[i]].material==0);
  int worm=!p->sourceItemMesh&&p->sourceCreatureType==15&&
           mesh->indices[i]<DM1_MODERN_WORM_HIDE_VERTICES;
  int eye=!p->sourceItemMesh&&dm1_modern_wasp_eye(p->sourceCreatureType,mesh->indices[i]);
  int plate=!p->sourceItemMesh&&dm1_modern_fluted_plate(p->sourceCreatureType,mesh->indices[i]);
  int demon=!p->sourceItemMesh&&p->sourceCreatureType==22&&
            mesh->vertices[mesh->indices[i]].material==0;
  if(!asset&&!streaks&&!(p->sourceCreatureType==9&&!p->sourceItemMesh)&&
     fmaxf(au,fmaxf(bu,cu))-fminf(au,fminf(bu,cu))>0.5f){
   if(au<0.5f)au+=1.0f;if(bu<0.5f)bu+=1.0f;if(cu<0.5f)cu+=1.0f;
  }
  int glass=(isolatedItem || stack) &&
      dm1_modern_item_glass(p->sourceItemType,p->sourceItemSubtype,
                            mesh->vertices[mesh->indices[i]].material);
  int tree=p->kind==DM1_MODERN_CREATURE&&!p->sourceItemMesh&&p->sourceCreatureType==6&&
           mesh->vertices[mesh->indices[i]].material!=3;
  int bark=tree&&mesh->vertices[mesh->indices[i]].material==0;
  int scales=p->kind==DM1_MODERN_CREATURE&&!p->sourceItemMesh&&
             (p->sourceCreatureType==24||
              (p->sourceCreatureType==13&&
               dm1_creature_uv_continuous(13,au,a->v,bu,b->v,cu,c->v)))&&
             mesh->vertices[mesh->indices[i]].material==0;
  int mail=p->sourceItemMesh&&p->sourceItemType==THING_TYPE_ARMOUR&&
           dm1_modern_mail_surface(p->sourceItemSubtype,mesh->vertices[mesh->indices[i]].material);
  int robe=!p->sourceItemMesh&&(p->sourceCreatureType==14||p->sourceCreatureType==25||p->sourceCreatureType==26)&&
           mesh->vertices[mesh->indices[i]].material==0;
  int silk=p->sourceItemMesh && p->materialId==13 && p->sourceItemType==THING_TYPE_ARMOUR &&
           p->sourceItemSubtype==10;
  int skin=!p->sourceItemMesh&&dm1_modern_vexirk_skin(p->sourceCreatureType,
           mesh->vertexCount,mesh->indices[i],mesh->vertices[mesh->indices[i]].material);
  int cloth=p->sourceItemMesh?
            (p->sourceItemType==THING_TYPE_ARMOUR&&
             dm1_modern_woven_surface(p->sourceItemSubtype,mesh->vertices[mesh->indices[i]].material)):robe;
  int mineral=stoneGrain&&dm1_creature_stone_surface(p,mesh->vertices[mesh->indices[i]].material);
  int tail=p->kind==DM1_MODERN_CREATURE && p->sourceCreatureType==4 &&
           (a->turn>0.0f || b->turn>0.0f || c->turn>0.0f);
  int mapped=contrast&&(p->sourceCreatureType==10||
     (mesh->vertices[mesh->indices[i]].material==0&&
      dm1_creature_uv_continuous(p->sourceCreatureType,au,a->v,bu,b->v,cu,c->v)));
  float scaleT[3]={0},scaleB[3]={0};
  int scaleFrame=0;
  if((scales&&p->sourceCreatureType==13)||tree||plate||eye||worm||demon||streaks||mail||cloth||skin){
   float du=bu-au,dv=b->v-a->v,eu=cu-au,ev=c->v-a->v;
   float det=du*ev-dv*eu;
   if(fabsf(det)>0.00000001f){
    for(int k=0;k<3;k++){
     float ab=b->world[k]-a->world[k],ac=c->world[k]-a->world[k];
     scaleT[k]=(ab*ev-ac*dv)/det;
     scaleB[k]=(ac*du-ab*eu)/det;
    }
    scaleFrame=1;
   }
  }
  area=creature_edge(a,b,c->x,c->y);
  if(fabsf(area)<0.00001f)continue;
  left=(int)floorf(fminf(a->x,fminf(b->x,c->x)));
  right=(int)ceilf(fmaxf(a->x,fmaxf(b->x,c->x)));
  top=(int)floorf(fminf(a->y,fminf(b->y,c->y)));
  bottom=(int)ceilf(fmaxf(a->y,fmaxf(b->y,c->y)));
  if(left<0)left=0;if(top<0)top=0;
  if(right>frame->width)right=frame->width;
  if(bottom>frame->height)bottom=frame->height;
  for(int y=top;y<bottom;y++)for(int x=left;x<right;x++){
   float wa=creature_edge(b,c,x+0.5f,y+0.5f)/area;
   float wb=creature_edge(c,a,x+0.5f,y+0.5f)/area;
   float wc=1.0f-wa-wb,inv,distance,normal[3],view[3],position[3],color[3],emissive[3];
   Dm1ModernMaterial mat={0};
   Dm1ModernScene const *s=scene;
   size_t at=(size_t)y*frame->width+x;
   if(wa<0.0f||wb<0.0f||wc<0.0f)continue;
   if(p->sourceVisibility.rgba8&&
      p->sourceVisibility.rgba8[(size_t)(y/sourceScale)*p->sourceVisibility.strideBytes+
                                (x/sourceScale)*4+3]<128u)continue;
   inv=wa/a->depth+wb/b->depth+wc/c->depth;
   if(inv<=0.0f)continue;
   distance=1.0f/inv;
   if(distance>=frame->depth[at])continue;
   wa*=distance/a->depth;wb*=distance/b->depth;wc*=distance/c->depth;
   for(int k=0;k<3;k++){
    position[k]=wa*a->world[k]+wb*b->world[k]+wc*c->world[k];
    normal[k]=wa*a->normal[k]+wb*b->normal[k]+wc*c->normal[k];
    mat.baseColor[k]=wa*a->color[k]+wb*b->color[k]+wc*c->color[k];
    emissive[k]=wa*a->emissive[k]+wb*b->emissive[k]+wc*c->emissive[k];
    view[k]=(k==0?camera->x:k==2?camera->z:0.0f)-position[k];
   }
   unit(normal);unit(view);
   mat.roughness=wa*a->roughness+wb*b->roughness+wc*c->roughness;
   mat.metallic=wa*a->metallic+wb*b->metallic+wc*c->metallic;
   float u=(wa*au+wb*bu+wc*cu)*8.0f;
   float v=(wa*a->v+wb*b->v+wc*c->v)*8.0f;
   if(scales&&p->sourceCreatureType==13&&mesh->indices[i]<DM1_MODERN_COUATL_COIL){
    u*=DM1_MODERN_COUATL_UV_GAIN;v*=DM1_MODERN_COUATL_UV_GAIN;
   }
   if(mapped){
    float factor=creature_contrast(contrast,DM1_MODERN_CREATURE_ATLAS_SIZE,u*0.125f,v*0.125f);
    if(p->sourceCreatureType==10){
     float turn=wa*a->turn+wb*b->turn+wc*c->turn;
     float f=turn-floorf(turn);
     float occlusion=limit(1.0f-fabsf(f-0.23f)*7.5f,0.0f,1.0f);
     float lip=limit(1.0f-fabsf(f-0.54f)*5.0f,0.0f,1.0f);
     /* Fade the subpixel seam before the far views. */
     factor*=1.0f+limit((3.5f-distance)/1.5f,0.0f,1.0f)*
         (0.045f-0.65f*occlusion+0.21f*lip);
    }
    for(int k=0;k<3;k++)mat.baseColor[k]=fminf(1.0f,mat.baseColor[k]*factor);
   }
   if(tail){
    float turn=wa*a->turn+wb*b->turn+wc*c->turn;
    float ring=fmaxf(0.0f,1.0f-fabsf(turn-floorf(turn)-0.50f)*4.0f);
    float gain=1.0f-0.88f*ring*limit((3.5f-distance)/1.5f,0.0f,1.0f);
    for(int k=0;k<3;k++)mat.baseColor[k]*=gain;
   }
   if(s->creatureMeshDetailStrength>0.0f){
    const Dm1ModernMaterial *detail=&s->materials[4];
    const uint8_t *rough=texel(&detail->roughnessMap,u,v);
    float strength=limit(s->creatureMeshDetailStrength,0.0f,1.0f);
    if(mineral){
     uint8_t sample[4];
     const uint8_t *grain=texel_linear(&s->materials[0].roughnessMap,u*.125f,v*.125f,sample);
     if(grain){
      float pigment=grain[3]/255.0f-0.5f;
      float brightness=1.0f+strength*pigment;
      if(p->sourceCreatureType==9&&distance<3.8f){
       /* Fracture the G609 stone along the rest projection. Deflect
        * short branches with the scan and fade before the far view. */
       float stoneU=u*0.125f,stoneV=v*0.125f;
       float fade=limit((3.8f-distance)/2.2f,0.0f,1.0f);
       float gain=strength*fade*fade*(3.0f-2.0f*fade);
       float slope=grain[1]/255.0f-0.5f;
       float bed=sinf(14*stoneU+9*stoneV+1.5f*sinf(9*stoneV-5*stoneU)+
                       0.4f*sinf(42*stoneU+28*stoneV)+3*pigment);
       float cut=limit(1.0f-9*fabsf(bed),0.0f,1.0f)*limit(0.5f+8*slope+0.5f*sinf(26*stoneV-15*stoneU),0.0f,1.0f);
       brightness+=gain*(limit(3.2f*pigment+2*slope,-0.36f,0.36f)-0.62f*cut);
       mat.roughness=limit(mat.roughness+gain*(0.14f*cut-pigment),0.04f,1.0f);
      }
      for(int k=0;k<3;k++)mat.baseColor[k]*=brightness;
     }
    }
    mat.normal=detail->normal;
    if(tree||plate||eye||worm||demon||streaks||mail||cloth)mat.normal=(Dm1ModernTexture){0};
    if(scales&&p->sourceCreatureType==13)mat.normal=(Dm1ModernTexture){0};
    if(rough)mat.roughness*=1.0f+strength*(rough[0]/255.0f-0.82f)/0.82f;
    if(mail&&distance<3.8f){
     float dx,dy,h=dm1_mail_ring_detail(u*0.125f,v*0.125f,&dx,&dy);
     float fade=limit((distance-1.6f)/2.2f,0.0f,1.0f);
     float gain=strength*(1.0f-fade*fade*(3.0f-2.0f*fade));
     for(int k=0;k<3;k++)mat.baseColor[k]*=1.0f+gain*(-0.46f+0.46f*h);
     mat.roughness=limit(mat.roughness+gain*(0.10f-0.18f*h),0.04f,1.0f);
     if(scaleFrame){
      float t[3],b[3],nt=dot(normal,scaleT),nb=dot(normal,scaleB);
      for(int k=0;k<3;k++){t[k]=scaleT[k]-normal[k]*nt;b[k]=scaleB[k]-normal[k]*nb;}
      unit(t);unit(b);
      for(int k=0;k<3;k++)normal[k]-=(t[k]*dx+b[k]*dy)*gain;
      unit(normal);
     }
    }
    if(cloth&&distance<3.8f){
     float dx,dy,thread,woolRough=0.81f;
     if(robe){
      float pigment,fx,fy,fold;
      dm1_caban_sample(u*0.125f,v*0.125f,&pigment,&woolRough,&dx,&dy);
      fold=dm1_wool_elbow_folds(u*0.125f,v*0.125f,&fx,&fy);
      dx+=fx;dy+=fy;
      thread=2.0f*pigment-1.0f-0.18f*fold;
     }else thread=dm1_cloth_weave(u*0.125f,v*0.125f,&dx,&dy);
     float fade=limit((distance-1.6f)/2.2f,0.0f,1.0f);
     float gain=strength*(1.0f-fade*fade*(3.0f-2.0f*fade));
     if(silk)gain*=0.25f; /* Lower ridges on the finer silk weave. */
     for(int k=0;k<3;k++)mat.baseColor[k]*=1.0f+gain*(-0.046f+0.046f*thread);
     mat.roughness=limit(mat.roughness+gain*(robe?0.20f*(woolRough-0.81f):
                                                0.045f*thread),0.04f,1.0f);
     if(scaleFrame){
      float t[3],b[3],nt=dot(normal,scaleT),nb=dot(normal,scaleB);
      for(int k=0;k<3;k++){t[k]=scaleT[k]-normal[k]*nt;b[k]=scaleB[k]-normal[k]*nb;}
      unit(t);unit(b);
      for(int k=0;k<3;k++)normal[k]-=(t[k]*dx+b[k]*dy)*gain;
      unit(normal);
     }
    }
    if(skin&&distance<3.8f&&s->creatureMeshDetailStrength>0.0f){
     float dx,dy,variation=dm1_modern_skin_detail(u*0.125f,v*0.125f,&dx,&dy);
     float fade=limit((distance-1.6f)/2.2f,0.0f,1.0f);
     float gain=limit(s->creatureMeshDetailStrength,0.0f,1.0f)*
                (1.0f-fade*fade*(3.0f-2.0f*fade));
     const uint8_t *map=mesh->indices[i]>=2779?dm1_vexirk_palm:dm1_vexirk_face;
     float skinTone=creature_contrast(map,128,limit(u*0.125f,0.004f,0.996f),
                                              limit(v*0.125f,0.004f,0.996f));
     for(int k=0;k<3;k++)mat.baseColor[k]*=1.0f+gain*((skinTone-1.0f)+0.045f*variation);
     mat.roughness=limit(mat.roughness+0.035f*gain*variation,0.04f,1.0f);
     if(scaleFrame){
      float t[3],b[3],nt=dot(normal,scaleT),nb=dot(normal,scaleB);
      for(int k=0;k<3;k++){t[k]=scaleT[k]-normal[k]*nt;b[k]=scaleB[k]-normal[k]*nb;}
      unit(t);unit(b);
      for(int k=0;k<3;k++)normal[k]-=(t[k]*dx+b[k]*dy)*gain;
      unit(normal);
     }
    }
    if((scales||tree||plate||eye||worm||demon||streaks)&&distance<3.8f){
     float fade=limit((distance-1.6f)/2.2f,0.0f,1.0f);
     float dx=0,dy=0,fleck=0;
     float variation;
     if(plate)
      variation=plate_detail(u*0.125f,v*0.125f,&dx,&dy);
     else if(water)
      variation=water_detail(u*0.125f,v*0.125f,&dx,&dy);
     else if(bone)
      variation=bone_detail(u*0.125f,v*0.125f,&dx,&dy);
     else if(eye)
      variation=wasp_detail(u*0.125f,v*0.125f,&dx,&dy);
     else if(worm)
      variation=worm_detail(u*0.125f,v*0.125f,&dx,&dy);
     else if(demon)
      variation=demon_detail(u*0.125f,v*0.125f,&dx,&dy);
     else if(chitin)
      variation=chitin_detail(u*0.125f,v*0.125f,&dx,&dy);
     else if(streaks)
      variation=trolin_detail(u*0.125f,v*0.125f,&dx,&dy);
     else if(tree)
      variation=screamer_detail(u*0.125f,v*0.125f,bark,p->creatureAttack,&dx,&dy,&fleck);
     else
      variation=creature_contrast(dm1_modern_dragon_scales,DM1_MODERN_DRAGON_SCALE_SIZE,
                                  u*1.5f,v*1.5f)-1.0f;
     float detailGain=strength*(1.0f-fade*fade*(3.0f-2.0f*fade));
     float gain=detailGain*variation;
     for(int k=0;k<3;k++)mat.baseColor[k]*=1.0f+gain;
     if(fleck>0.0f){
      float mix=detailGain*fleck;
      for(int k=0;k<3;k++)mat.baseColor[k]+=mix*((bark?0.11f:(k?0.70f:0.0f))-mat.baseColor[k]);
     }
     mat.roughness=limit(mat.roughness-0.25f*gain,0.04f,1.0f);
     if(scaleFrame){
      /* Skin and bark slopes follow the rest-pose UVs. Couatl scales
       * use the gradients of the baked height field. */
      if(scales){
       float q=u*1.5f,r=v*1.5f,step=1.0f/64.0f;
       dx=(creature_contrast(dm1_modern_dragon_scales,64,q+step,r)-
           creature_contrast(dm1_modern_dragon_scales,64,q-step,r))*(128.0f/255.0f);
       dy=(creature_contrast(dm1_modern_dragon_scales,64,q,r+step)-
           creature_contrast(dm1_modern_dragon_scales,64,q,r-step))*(128.0f/255.0f);
      }
      float t[3],b[3],nt=dot(normal,scaleT),nb=dot(normal,scaleB);
      for(int k=0;k<3;k++){t[k]=scaleT[k]-normal[k]*nt;b[k]=scaleB[k]-normal[k]*nb;}
      unit(t);unit(b);
      float relief=detailGain*0.9f;
      for(int k=0;k<3;k++)normal[k]-=(t[k]*dx+b[k]*dy)*relief;
      unit(normal);
      mat.normal=(Dm1ModernTexture){0};
     }
    }
   }
   /* ReDMCSB DUNVIEW.C F0115:5109. Use only captured floor samples.
    * Approximate four air/glass interfaces with Schlick transmission.
    * Substitute the transmitted radiance for part of the diffuse term,
    * retaining the dielectric GGX highlight and the original depth. */
   if(glass){
    size_t pixel=(size_t)(y/sourceScale)*s->sourceSurfaceOwnerStride+x/sourceScale;
    if(s->sourceSurfaceOwner[pixel]==2u &&
       (!stack || (x>=rect.x && x<rect.x+rect.w && y>=rect.y && y<rect.y+rect.h))){
     float incoming[3];
     if(stack){
      memcpy(incoming,behind+3*((y-rect.y)*rect.w+x-rect.x),sizeof(incoming));
     }else{
      unsigned luma=s->sourceSurfaceLuminance[pixel];
      if(s->sourceSmoothSurfaces){
       uint8_t sample[4]={0};
       source_surface_sample(s,x,y,sourceScale,2,2,sample);
       luma=sample[0];
      }
      float floorLight=fminf(1.0f,source_luminance_hdr(luma));
      for(int k=0;k<3;k++)incoming[k]=0.60f*floorLight+0.40f*floorDiffuse[k];
     }
     float nv=limit(dot(normal,view),0.0f,1.0f);
     float pass=0.96f*(1.0f-powf(1.0f-nv,5.0f));
     float transmission=0.69f*pass*pass*pass*pass;
     static const float tint[3]={0.63f,0.88f,1.0f};
     mat.metallic=0;
     for(int k=0;k<3;k++){
      mat.baseColor[k]*=1.0f-transmission;
      emissive[k]+=transmission*tint[k]*incoming[k];
     }
    }
   }
   shade(s,p->materialId,normal,view,position,position,u,v,distance,
         pointShadow,NULL,color,normal,cache,&mat,emissive,NULL,
         mapped&&p->sourceCreatureType==10?CLOTH_LINEN:robe?CLOTH_WOOL:CLOTH_DEFAULT,skin,silk);
   modern_scene_air_shade(s,camera,position,p->materialId,pointShadow,color);
   for(int k=0;k<3;k++){
    frame->hdrRgb[at*3+k]=color[k];frame->normalXyz[at*3+k]=normal[k];
   }
   {
    float previousX,previousY;
    float previousPosition[3];
    for(int k=0;k<3;k++)
     previousPosition[k]=wa*a->previousWorld[k]+wb*b->previousWorld[k]+wc*c->previousWorld[k];
    previous_pixel(camera,previousPosition[0],previousPosition[1],previousPosition[2],
      frame->width,frame->height,&previousX,&previousY);
    frame->velocityXy[at*2]=x+0.5f-previousX;
    frame->velocityXy[at*2+1]=y+0.5f-previousY;
   }
   frame->depth[at]=distance;frame->materialId[at]=p->materialId;
  }
 }
 result=1;
done:
 free(behind);
 free(vertices);
 return result;
}

static int draw_primitives(const Dm1ModernScene *scene,const Dm1ModernCamera *camera,
                            const Dm1ModernFrame *frame,float forwardX,float forwardZ,
                            float focal,const float *pointShadow,
                            EnvironmentDiffuseCache *environmentCache){
 int primitiveIndex,targetsReady=0;
 float sourceTarget[256];
 for(primitiveIndex=0;primitiveIndex<scene->primitiveCount;primitiveIndex++){
  const Dm1ModernPrimitive *p=&scene->primitives[primitiveIndex];
  float deltaX=p->x-camera->x,deltaZ=p->z-camera->z;
  float distance=deltaX*forwardX+deltaZ*forwardZ;
  float side=-deltaX*forwardZ+deltaZ*forwardX;
  float centerX,centerY,halfWidth,halfHeight;
  float previousForwardX=cosf(camera->previousYawRadians);
  float previousForwardZ=sinf(camera->previousYawRadians);
  float previousRightX=-previousForwardZ,previousRightZ=previousForwardX;
  int left,right,top,bottom,x,y;
  if(p->sourceCreatureMesh||p->sourceItemMesh){
   if((p->sourceCreatureMesh&&p->kind!=DM1_MODERN_CREATURE)||
      !draw_creature_mesh(scene,camera,p,frame,forwardX,forwardZ,focal,
                          pointShadow,environmentCache))return 0;
   continue;
  }
  if(distance<=0.05f)continue;
  centerX=frame->width*0.5f+side*focal/distance+camera->jitterX;
  centerY=frame->height*0.5f-p->y*focal/distance+camera->jitterY;
  halfWidth=p->width*focal/(2.0f*distance);
  halfHeight=p->height*focal/(2.0f*distance);
  if(halfWidth<0.5f||halfHeight<0.5f)continue;
  left=(int)floorf(centerX-halfWidth);right=(int)ceilf(centerX+halfWidth);
  top=(int)floorf(centerY-halfHeight);bottom=(int)ceilf(centerY+halfHeight);
  if(left<0)left=0;
  if(top<0)top=0;
  if(right>frame->width)right=frame->width;
  if(bottom>frame->height)bottom=frame->height;
  for(y=top;y<bottom;y++)for(x=left;x<right;x++){
   size_t index=(size_t)y*frame->width+x;
   float u=(x+0.5f-(centerX-halfWidth))/(halfWidth*2.0f);
   float v=(y+0.5f-(centerY-halfHeight))/(halfHeight*2.0f);
   float facing[3]={-forwardX,0.0f,-forwardZ};
   float color[3],normal[3],view[3]={-forwardX,0.0f,-forwardZ};
   const uint8_t *sprite=texel(&p->sprite,u,v);
   float localX=(u-0.5f)*p->width;
   float previousWorldX=p->previousX+previousRightX*localX;
   float previousWorldY=p->previousY+(0.5f-v)*p->height;
   float previousWorldZ=p->previousZ+previousRightZ*localX;
   float previousDeltaX=previousWorldX-camera->previousX;
   float previousDeltaZ=previousWorldZ-camera->previousZ;
   float previousDistance=previousDeltaX*previousForwardX+
                          previousDeltaZ*previousForwardZ;
   float previousSide=-previousDeltaX*previousForwardZ+
                       previousDeltaZ*previousForwardX;
   float previousX,previousY;
   int c;
   if(distance>=frame->depth[index]||u<0.0f||u>=1.0f||v<0.0f||v>=1.0f||
      (sprite&&sprite[3]<128))continue;
   {
    /* Preserve centre point lighting for source sprites. Directional
     * transmission and the air path use the actual billboard sample. */
    float centre[3]={p->x,p->y,p->z};
    float position[3]={p->x-forwardZ*localX,p->y+(0.5f-v)*p->height,p->z+forwardX*localX};
    shade(scene,p->materialId,facing,view,centre,position,u,v,distance,
          pointShadow,sprite,color,normal,environmentCache,NULL,NULL,NULL,0,0,0);
    modern_scene_air_shade(scene,camera,position,p->materialId,pointShadow,color);
   }
   if(((scene->sourceMummyLuminance&&p->sourceMummyExtrusion)||
       p->sourceSpriteLuminance==1u)&&sprite){
    if(!targetsReady){
     for(unsigned i=0;i<256u;i++)sourceTarget[i]=source_luminance_hdr(i);
     targetsReady=1;
    }
    unsigned luma=(54u*sprite[0]+183u*sprite[1]+19u*sprite[2]+128u)>>8;
    calibrate_source_luminance(color,sourceTarget[luma]);
   }
   for(c=0;c<3;c++){
    frame->hdrRgb[index*3+c]=color[c];
    frame->normalXyz[index*3+c]=normal[c];
   }
   frame->depth[index]=distance;
   if(previousDistance<=0.01f){previousX=previousY=-100000.0f;}
   else{
    previousX=frame->width*0.5f+previousSide*focal/previousDistance+
              camera->previousJitterX;
    previousY=frame->height*0.5f-previousWorldY*focal/previousDistance+
              camera->previousJitterY;
   }
   frame->velocityXy[index*2]=x+0.5f-previousX;
   frame->velocityXy[index*2+1]=y+0.5f-previousY;
   frame->materialId[index]=p->materialId;
  }
 }
 return 1;
}

int dm1_modern_scene_apply_source_static_ownership(Dm1ModernFrame *frame,
    const uint8_t *ownership, unsigned int ownershipStride)
{
 int scale=source_pixel_scale(frame);
 if(!scale||!frame->normalXyz||!frame->materialId||!ownership||
    ownershipStride<224u)return 0;
 for(int y=0;y<136;y++)for(int x=0;x<224;x++){
  uint8_t owner=ownership[(size_t)y*ownershipStride+(size_t)x];
  if(owner>3u)return 0;
 }
 for(int y=0;y<frame->height;y++)for(int x=0;x<frame->width;x++){
  size_t at=(size_t)y*frame->width+(size_t)x;
  uint16_t material=frame->materialId[at];
  uint8_t owner=ownership[(size_t)(y/scale)*ownershipStride+(size_t)(x/scale)];
  if(owner==0u||material==6u||material==13u||material==14u||material==15u)continue;
  if(owner!=1u){
   frame->normalXyz[at*3u]=0.0f;
   frame->normalXyz[at*3u+2u]=0.0f;
  }
  frame->normalXyz[at*3u+1u]=owner==2u?1.0f:owner==3u?-1.0f:0.0f;
 }
 return 1;
}

/* Columns are independent until foreground primitives are drawn. Each worker
 * owns its shading cache; the source pages and shadow table are read-only. */
static int render_columns(const Dm1ModernScene *s,const Dm1ModernCamera *camera,
    const Dm1ModernFrame *frame,int begin,int end,int sourceScale,
    int skipBegin,int skipEnd,float fx,float fz,float focal,
    const float *pointShadowValues,const float *wallTarget)
{
 EnvironmentDiffuseCache environmentCache={0};
 int floorRelief=dm1_modern_source_floor_active(s);
 float plane=tanf(camera->fieldOfViewRadians*0.5f);
 for(int px=begin;px<end;px++){
  if(px>=skipBegin && px<skipEnd)continue;
  float sx=(2.0f*(px+0.5f-camera->jitterX)/frame->width-1.0f)*plane;
  float dx=fx-fz*sx,dz=fz+fx*sx;
  float hitX=0.0f,hitZ=0.0f,wallN[3]={0.0f,0.0f,0.0f},wallDistance;
  unsigned wallMaterial=0;
  int wallIsDoor=0;
  float doorLocal=0.0f;
  wallDistance=wall_hit(s,camera->x,camera->z,dx,dz,
                        fabsf(fx)>=fabsf(fz),&hitX,&hitZ,wallN,
                        &wallMaterial,&wallIsDoor,&doorLocal);
  for(int py=0;py<frame->height;py++){
   float sy=(frame->height*0.5f-(py+0.5f-camera->jitterY))/focal;
   float distance=wallDistance,x,y,z,n[3],view[3],color[3],prevX,prevY,u,v;
   unsigned material=wallMaterial;
   float sourceDetail=1.0f;
   const uint8_t *ornament=NULL;
   size_t index=(size_t)py*frame->width+px;
   if(fabsf(sy)>0.00001f&&fabsf(0.5f/sy)<wallDistance){
    int cellX,cellZ;
    y=sy>0?0.5f:-0.5f;distance=fabsf(0.5f/sy);
    x=camera->x+dx*distance;z=camera->z+dz*distance;
    cellX=(int)floorf(x);cellZ=(int)floorf(z);
    if(sy<0&&cellX>=0&&cellZ>=0&&
       cellX<DM1_MODERN_GRID_SIZE&&cellZ<DM1_MODERN_GRID_SIZE){
     unsigned kind=s->sourceClass[cellZ][cellX];
     if(kind==3 && dm1_modern_source_beyond_d3(s,camera->x,camera->z,cellX,cellZ))kind=1;
     if(kind==2)y=-1.25f; /* Open source pit: lower visible floor. */
     if(kind==3)y=-0.36f; /* First shallow source stair tread. */
     if(kind==2||kind==3){
      distance=fabsf(y/sy);
      x=camera->x+dx*distance;z=camera->z+dz*distance;
     }
    }
    n[0]=n[2]=0.0f;n[1]=sy>0?-1.0f:1.0f;
    material=sy>0?s->ceilingMaterialId:s->floorMaterialId;
    u=x;v=z;
    if(distance>=wallDistance){
     distance=wallDistance;x=hitX;z=hitZ;y=sy*wallDistance;
     memcpy(n,wallN,sizeof(n));material=wallMaterial;
     u=n[0]!=0.0f?z:x;v=y+0.5f;
    }
   }else{
    x=hitX;z=hitZ;y=sy*wallDistance;
    memcpy(n,wallN,sizeof(n));
    u=n[0]!=0.0f?z:x;v=y+0.5f;
   }
   view[0]=camera->x-x;view[1]=-y;view[2]=camera->z-z;unit(view);
   if(material>=DM1_MODERN_MATERIAL_CAPACITY)material=0;
   if(wallIsDoor&&material==wallMaterial&&fabsf(distance-wallDistance)<0.0001f){
    float edge=fminf(doorLocal,1.0f-doorLocal);
    int stone=edge<0.13f||y>0.34f||y< -0.43f;
    if(stone){
     material=0;
     /* Stone jamb and lintel stand slightly proud of the inset leaves. */
     distance=fmaxf(0.01f,distance-0.035f);
    }else material=2;
   }
   /* F0098 can project floor or ceiling over a wall. Shade the
    * requested plane, but reproject the hit just as GL does. A forced
    * height here gives a stationary camera a large vertical velocity. */
   float hitY=y;
   int horizontalFloor=n[1]>0.9f;
   uint8_t slope[4],*floorSlope=NULL;
   if(s->sourceSurfaceOwner&&material<=1u){
    unsigned owner=s->sourceSurfaceOwner[(size_t)(py/sourceScale)*
        s->sourceSurfaceOwnerStride+(size_t)(px/sourceScale)];
    if(owner&&s->sourceSurfaceDetail){
     uint8_t detail[4]={s->sourceSurfaceDetail[(size_t)(py/sourceScale)*
         s->sourceSurfaceOwnerStride+(size_t)(px/sourceScale)],0,0,0};
     if(s->sourceSmoothSurfaces)source_surface_sample(s,px,py,sourceScale,owner,0,detail);
     sourceDetail=detail[0]/128.0f;
    }
    if(owner==1u){
     material=0;
     if(fabsf(n[1])>0.5f){
      /* F0104 side walls can run above or below the physical
       * face. Continue its UVs there without moving the sampled hit. */
      if(s->sourceSmoothSurfaces&&wallDistance<=64.0f&&!wallIsDoor){
       n[0]=wallN[0];n[2]=wallN[2];
       u=n[0]!=0.0f?hitZ:hitX;v=sy*wallDistance+0.5f;
      }else{
       n[0]=fabsf(dx)>fabsf(dz)?-copysignf(1.0f,dx):0.0f;
       n[2]=n[0]==0.0f?-copysignf(1.0f,dz):0.0f;
       u=n[0]!=0.0f?z:x;v=y+0.5f;
      }
     }
     n[1]=0.0f;
    }
    else if(owner==2u||owner==3u){
     material=owner==2u?1u:7u;
     if(owner==2u&&floorRelief){
      source_surface_sample(s,px,py,sourceScale,owner,3,slope);
      /* F0098 can cover a nearer wall. Project the floor itself.
       * With camera height 0.5 the 320 scan rows per cell project to
       * 2*focal*sy^2/320 pixels each. The last byte is local scratch.
       * Fade the fine scan out at the horizon, keeping G78 intact. */
      float spacing=sy<0.0f?focal*sy*sy/160.0f:0.0f;
      /* CPU bilinear sampling lacks GL's anisotropic mip filter.
       * Averaging N independent grain samples would scale the RMS
       * contrast by 1/sqrt(N), with N approximated by 1/spacing. */
      float resolved=sqrtf(fminf(1.0f,spacing));
      float coverage=stone_smooth(limit((spacing-0.05f)/0.32f,0.0f,1.0f));
      slope[3]=(uint8_t)(255.0f*resolved*coverage+0.5f);
      floorSlope=slope;
     }
     /* DUNVIEW.C F0098 supplies projected floor and ceiling pixels.
      * Over a vertical face, intersect the ray with their plane for UVs
      * only. Keep the hit for visibility and reject beyond the far clip. */
     u=x;v=z;
     if(s->sourceSmoothSurfaces&&fabsf(n[1])<0.5f&&
        (owner==2u?-sy:sy)>=0.5f/64.0f){
      float planeDistance=0.5f/fabsf(sy);
      u=camera->x+dx*planeDistance;v=camera->z+dz*planeDistance;
     }
     n[0]=n[2]=0.0f;n[1]=owner==2u?1.0f:-1.0f;
     y=owner==2u?-0.5f:0.5f;
    }else if(owner>3u)return 0;
   }
   uint8_t filteredOrnament[4];
   if(s->sourceWallOrnamentsRgba) {
    size_t at=((size_t)(py/sourceScale)*224u+(size_t)(px/sourceScale))*4u;
    ornament=s->sourceWallOrnamentsRgba+at;
    if(ornament[3]) {
     if(s->sourceSmoothSurfaces){
      unsigned owner=s->sourceSurfaceOwner[(size_t)(py/sourceScale)*
          s->sourceSurfaceOwnerStride+(size_t)(px/sourceScale)];
      memcpy(filteredOrnament,ornament,4);
      source_surface_sample(s,px,py,sourceScale,owner,1,filteredOrnament);
      ornament=filteredOrnament;
     }
     material=12u;
     if(fabsf(n[1])>0.5f) {
      n[0]=fabsf(dx)>fabsf(dz)?-copysignf(1.0f,dx):0.0f;
      n[2]=n[0]==0.0f?-copysignf(1.0f,dz):0.0f;
      n[1]=0.0f;
     }
    } else ornament=NULL;
   }
   {
    float position[3]={x,y,z};
    Dm1ModernMaterial wallMaterial;
    const Dm1ModernMaterial *override=NULL;
    float waterNormal[3]={0,1,0};
    int wet=0;
    if((s->sourceSurfaceOwner!=NULL)==(s->sourcePuddle!=0)&&
       s->floorMaterialId==1&&material==1&&horizontalFloor&&fabsf(hitY+0.5f)<0.001f){
     int wx=(int)floorf(x),wz=(int)floorf(z);
     if(s->sourcePuddle){
      wx=px/sourceScale-DM1_PUDDLE_X;wz=py/sourceScale-DM1_PUDDLE_Y;
     }
     if(wx>=0&&wz>=0&&wx<DM1_MODERN_GRID_SIZE&&wz<DM1_MODERN_GRID_SIZE&&
        s->planarWater[wz][wx]&&(s->sourcePuddle?
         s->sourceSurfaceOwner[(py/sourceScale)*s->sourceSurfaceOwnerStride+px/sourceScale]==2:
         !s->solid[wz][wx]&&s->sourceClass[wz][wx]!=2&&s->sourceClass[wz][wx]!=3)){
      float t=isfinite(s->waterTimeSeconds)?s->waterTimeSeconds:0.0f;
      waterNormal[0]=0.055f*(sinf(17*x+11*z+1.3f*t)+0.4f*sinf(31*z-2*t));
      waterNormal[2]=0.055f*(cosf(13*z-7*x+1.1f*t)+0.4f*cosf(27*x+1.7f*t));
      unit(waterNormal);
      wallMaterial=(Dm1ModernMaterial){.baseColor={0.018f,0.055f,0.052f},.roughness=0.12f};
      override=&wallMaterial;
      floorSlope=NULL;
      wet=1;
     }
    }
    if(s->sourceSmoothSurfaces&&ornament&&material==12u){
     /* The source supplies pigment and ownership. Wall-space PBR maps
      * supply relief and roughness under the current lighting. */
     u=fabsf(n[0])>0.5f?z:x;v=y+0.5f;
     wallMaterial=s->materials[12];
     wallMaterial.normal=s->materials[0].normal;
     wallMaterial.roughnessMap=s->materials[0].roughnessMap;
     wallMaterial.roughness=s->materials[0].roughness;
     if(s->sourceWallBevel){
      unsigned b=s->sourceWallBevel[(size_t)(py/sourceScale)*224u+px/sourceScale];
      if(b!=255u){
       if(b==253u){
        n[0]=n[2]=0.0f;n[1]=1.0f;
       }else if(b<253u){
        int code=b>=144u?(int)b-144:(int)b,base=b>=144u?9:16;
        float right=(code%base-4)*0.06f,up=(code/base-4)*0.06f;
        float nx=n[0];
        n[0]+=n[2]*right;n[2]-=nx*right;n[1]+=up;unit(n);
       }
       wallMaterial.normal=(Dm1ModernTexture){0};
       wallMaterial.roughnessMap=(Dm1ModernTexture){0};
       wallMaterial.roughness=b==253u?0.26f:b>=144u?0.82f:0.52f;
       wallMaterial.metallic=b>=144u?0.0f:0.25f;
      }
     }
     override=&wallMaterial;
    }
    shade(s,material,wet?waterNormal:n,view,position,position,u,v,distance,pointShadowValues,
          ornament,color,n,&environmentCache,override,NULL,ornament?NULL:floorSlope,0,0,0);
    if(wet){
     /* Trace the reflected direction against the static dungeon. The GPU
      * mirror pass additionally includes posed geometry. */
     float nd=-dot(view,waterNormal);
     float ray[3],hitX,hitZ,wallN[3],hitY,refView[3],refNormal[3],refColor[3];
     unsigned hitMaterial=0;
     int door=0;
     float local=0,wallDistance,hitDistance,fresnel;
     for(int c=0;c<3;c++)ray[c]=-view[c]-2.0f*nd*waterNormal[c];
     if(ray[1]>0.0001f){
      wallDistance=wall_hit(s,x,z,ray[0],ray[2],fabsf(ray[0])>=fabsf(ray[2]),
                            &hitX,&hitZ,wallN,&hitMaterial,&door,&local);
      hitDistance=(0.5f-y)/ray[1];
      if(wallDistance<hitDistance){
       hitDistance=wallDistance;hitY=y+ray[1]*hitDistance;
      }else{
       hitX=x+ray[0]*hitDistance;hitZ=z+ray[2]*hitDistance;hitY=0.5f;
       wallN[0]=wallN[2]=0;wallN[1]=-1;hitMaterial=s->ceilingMaterialId;
      }
      if(hitMaterial>=DM1_MODERN_MATERIAL_CAPACITY)hitMaterial=0;
      float hit[3]={hitX,hitY,hitZ};
      for(int c=0;c<3;c++)refView[c]=-ray[c];
      shade(s,hitMaterial,wallN,refView,hit,hit,fabsf(wallN[0])>0.5f?hitZ:hitX,
            fabsf(wallN[1])>0.5f?hitZ:hitY+0.5f,distance+hitDistance,
            pointShadowValues,NULL,refColor,refNormal,&environmentCache,NULL,NULL,NULL,0,0,0);
      fresnel=0.02f+0.98f*powf(1.0f-limit(dot(view,waterNormal),0,1),5.0f);
      for(int c=0;c<3;c++)color[c]=color[c]*(1-fresnel)+refColor[c]*fresnel;
     }
    }
    modern_scene_air_shade(s,camera,position,material,pointShadowValues,color);
   }
   if(s->sourceWallLuminance&&ornament&&material==12u){
    unsigned luma=(54u*ornament[0]+183u*ornament[1]+19u*ornament[2]+128u)>>8;
    calibrate_source_luminance(color,wallTarget[luma]);
   }
   if(material==0u||material==1u||material==7u)
    for(int c=0;c<3;c++)color[c]*=sourceDetail;
   if(wallIsDoor&&fabsf(wallDistance-distance)<0.04f&&material==2){
    float seam=fabsf(doorLocal-0.5f);
    float leafEdge=fminf(doorLocal-0.13f,0.87f-doorLocal);
    float dark=0.12f;
    int c;
    if(seam<0.012f||leafEdge<0.012f)dark=0.035f;
    else if(seam<0.025f||leafEdge<0.030f)dark=0.07f;
    /* Two iron bands and paired round handles remain visible in low light. */
    if(fabsf(y-0.22f)<0.014f||fabsf(y+0.20f)<0.014f)dark=0.20f;
    if((fabsf(doorLocal-0.43f)<0.018f||fabsf(doorLocal-0.57f)<0.018f)&&
       fabsf(y)<0.026f)dark=0.72f;
    for(c=0;c<3;c++)color[c]*=dark;
   }
   previous_pixel(camera,x,hitY,z,frame->width,frame->height,&prevX,&prevY);
   frame->hdrRgb[index*3]=color[0];frame->hdrRgb[index*3+1]=color[1];frame->hdrRgb[index*3+2]=color[2];
   frame->depth[index]=distance;
   frame->normalXyz[index*3]=n[0];frame->normalXyz[index*3+1]=n[1];frame->normalXyz[index*3+2]=n[2];
   frame->velocityXy[index*2]=px+0.5f-prevX;frame->velocityXy[index*2+1]=py+0.5f-prevY;
   frame->materialId[index]=(uint16_t)material;
  }
 }
 return 1;
}

#ifdef FIRESTAFF_DM1_PARALLEL_SCENE
typedef struct Dm1ColumnWork {
 const Dm1ModernScene *scene;
 const Dm1ModernCamera *camera;
 const Dm1ModernFrame *frame;
 int begin,end,sourceScale,skipBegin,skipEnd;
 float fx,fz,focal;
 const float *pointShadow,*wallTarget;
 int result;
} Dm1ColumnWork;
static int SDLCALL render_columns_worker(void *arg)
{
 Dm1ColumnWork *w=(Dm1ColumnWork *)arg;
 w->result=render_columns(w->scene,w->camera,w->frame,w->begin,w->end,
     w->sourceScale,w->skipBegin,w->skipEnd,w->fx,w->fz,w->focal,
     w->pointShadow,w->wallTarget);
 return 0;
}
#endif

static int scene_render_region(const Dm1ModernScene *s,const Dm1ModernCamera *camera,
                            const Dm1ModernFrame *frame,int skipBegin,int skipEnd){
 float fx,fz,plane,focal;
 float pointShadow[DM1_MODERN_POINT_SHADOW_BINS];
 float wallTarget[256];
 EnvironmentDiffuseCache environmentCache={0};
 const float *pointShadowValues=NULL;
 if(!s||!camera||!frame||frame->width<=0||frame->height<=0||
    !frame->hdrRgb||!frame->depth||!frame->normalXyz||!frame->velocityXy||
    !frame->materialId||camera->fieldOfViewRadians<=0.1f||
    camera->fieldOfViewRadians>=3.0f)return 0;
 int sourceScale=source_pixel_scale(frame);
 if(s->sourceSurfaceOwner&&
    (!sourceScale||s->sourceSurfaceOwnerStride<224u))return 0;
 if((s->sourceWallOrnamentsRgba||s->sourceSurfaceDetail||s->sourceSurfaceLuminance||
     s->sourcePlaneLuminance)&&
    !s->sourceSurfaceOwner)return 0;
 if(s->sourceSurfaceOwner)for(int row=0;row<136;row++)
  for(int col=0;col<224;col++)
   if(s->sourceSurfaceOwner[(size_t)row*s->sourceSurfaceOwnerStride+col]>3u)
    return 0;
 fx=cosf(camera->yawRadians);fz=sinf(camera->yawRadians);
 if(s->pointLightRadius>0.0f&&s->pointLightIntensity>0.0f){
  point_shadow_build(s,pointShadow);pointShadowValues=pointShadow;
 }
 plane=tanf(camera->fieldOfViewRadians*0.5f);focal=frame->width/(2.0f*plane);
 if(s->sourceWallLuminance)
  for(unsigned i=0;i<256u;i++)wallTarget[i]=source_luminance_hdr(i);
#ifdef FIRESTAFF_DM1_PARALLEL_SCENE
 /* Avoid thread startup for small frames. Bound workers to keep the game,
  * audio and GPU driver responsive even on many-core systems. */
 int workers=SDL_GetNumLogicalCPUCores();
 const char *workerLimit=getenv("FIRESTAFF_DM1_CPU_WORKERS");
 if(workerLimit){
  char *end=NULL;
  long requested=strtol(workerLimit,&end,10);
  if(end!=workerLimit && *end=='\0' && requested>=1 && requested<=8)
   workers=(int)requested;
 }
 if(workers>8)workers=8;
 if(workers>frame->width)workers=frame->width;
 if(workers>1 && (size_t)frame->width*frame->height>=
    (skipEnd>skipBegin?65536u:896u*544u)){
  Dm1ColumnWork work[8];
  SDL_Thread *threads[8]={0};
  int ok=1;
  for(int i=0;i<workers;i++){
   work[i]=(Dm1ColumnWork){s,camera,frame,i*frame->width/workers,
       (i+1)*frame->width/workers,sourceScale,skipBegin,skipEnd,fx,fz,focal,
       pointShadowValues,wallTarget,0};
   if(i)threads[i]=SDL_CreateThread(render_columns_worker,"DM1 shading",&work[i]);
  }
  for(int i=0;i<workers;i++)
   if(!threads[i])render_columns_worker(&work[i]);
  for(int i=1;i<workers;i++)
   if(threads[i])SDL_WaitThread(threads[i],NULL);
  for(int i=0;i<workers;i++)ok=ok && work[i].result;
  if(!ok)return 0;
 }else
#endif
 if(!render_columns(s,camera,frame,0,frame->width,sourceScale,skipBegin,skipEnd,
                    fx,fz,focal,pointShadowValues,wallTarget))return 0;
 /* In a verified floor stack all primitives are item material 13.
  * Calibrate the floor before capturing the underlay, as GL does. */
 if(!s->sourceFlaskStack && !draw_primitives(s,camera,frame,fx,fz,focal,pointShadowValues,
                     &environmentCache))return 0;
 const float ceiling=dm1_modern_ceiling_reference(s);
 const uint8_t *luma=s->sourceSurfaceLuminance;
 if(!luma&&dm1_modern_source_floor_active(s))luma=s->sourcePlaneLuminance;
 if(s->sourceStaticHdrScale!=1.0f||luma){
  float target[256];
  if(luma)
   for(unsigned v=0;v<256u;v++)target[v]=source_luminance_hdr(v);
  for(size_t i=0;i<(size_t)frame->width*frame->height;i++)
   if(frame->materialId[i]==0u||frame->materialId[i]==1u||
      frame->materialId[i]==7u){
    for(int c=0;c<3;c++)frame->hdrRgb[i*3u+c]*=s->sourceStaticHdrScale;
    if(luma){
     size_t at=(i/(size_t)frame->width/(unsigned)sourceScale)*s->sourceSurfaceOwnerStride+
               (i%(size_t)frame->width/(unsigned)sourceScale);
     int lightCeiling=ceiling>0.0f&&s->sourceSurfaceOwner[at]==3u;
     if(s->sourceSurfaceOwner[at]&&(s->sourceSurfaceLuminance||
        (s->sourceStoneLight&&s->sourceSurfaceOwner[at]==1u)||
        s->sourceSurfaceOwner[at]==2u||lightCeiling)){
      uint8_t luminance=luma[at];
      if(s->sourceSmoothSurfaces){
       uint8_t filtered[4]={0};
       source_surface_sample(s,(int)(i%(size_t)frame->width),
           (int)(i/(size_t)frame->width),sourceScale,s->sourceSurfaceOwner[at],2,filtered);
       luminance=filtered[0];
      }
      if(lightCeiling&&frame->materialId[i]==7u){
       /* Scale the unit diffuse response to G79. Average its local
        * luminance with a plain stone face to retain material detail. */
       float *c=frame->hdrRgb+i*3u;
       float measured=0.2126f*c[0]+0.7152f*c[1]+0.0722f*c[2];
       float gain=target[luminance]/fmaxf(0.5f*(ceiling+measured),0.00001f);
       for(int j=0;j<3;j++)c[j]*=gain;
      }else calibrate_source_luminance(frame->hdrRgb+i*3u,target[luminance]);
      /* The PC34 F0098 floor starts on viewport row 39, above
       * the camera horizon at row 68. Past the last F0128 row
       * (D4), blend to the captured luminance at the far clip. */
      if(s->sourceSmoothSurfaces&&frame->materialId[i]==1u&&s->sourceSurfaceOwner[at]==2u){
       float row=(float)(i/(size_t)frame->width)+0.5f-camera->jitterY;
       float rise=(row-frame->height*0.5f)/focal;
       const float farRise=0.5f/64.0f,d4Rise=0.5f/4.0f;
       if(rise<d4Rise){
        float weight=stone_smooth(limit((rise-farRise)/(d4Rise-farRise),0.0f,1.0f));
        for(int c=0;c<3;c++){
         float *channel=&frame->hdrRgb[i*3u+c];
         *channel=target[luminance]+weight*(*channel-target[luminance]);
        }
       }
      }
     }
    }
   }
 }
 if(s->sourceFlaskStack && !draw_primitives(s,camera,frame,fx,fz,focal,pointShadowValues,
                     &environmentCache))return 0;
 return dm1_modern_contact_shadows(s,camera,frame);
}

int dm1_modern_scene_render(const Dm1ModernScene *s,const Dm1ModernCamera *camera,
                            const Dm1ModernFrame *frame)
{
 return scene_render_region(s,camera,frame,0,0);
}

int dm1_modern_scene_prepare_lateral(const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,int frameWidth,
    int centerLeft,int centerWidth,Dm1ModernScene *workspace,Dm1ModernCamera *wideOut)
{
 Dm1ModernCamera wide;
 float plane,shift;
 if(!scene||!camera||!wideOut||!workspace||scene==workspace||
    frameWidth<=0||centerWidth<=0||
    centerWidth>=frameWidth||centerLeft<0||
    centerLeft>frameWidth-centerWidth||
    !isfinite(camera->x)||!isfinite(camera->z)||
    camera->x<0.0f||camera->z<0.0f||
    camera->x>=DM1_MODERN_GRID_SIZE||camera->z>=DM1_MODERN_GRID_SIZE||
    !isfinite(camera->yawRadians)||!isfinite(camera->previousX)||
    !isfinite(camera->previousZ)||!isfinite(camera->previousYawRadians)||
    !isfinite(camera->jitterX)||!isfinite(camera->jitterY)||
    !isfinite(camera->previousJitterX)||!isfinite(camera->previousJitterY)||
    !isfinite(camera->fieldOfViewRadians)||camera->fieldOfViewRadians<=0.1f||
    camera->fieldOfViewRadians>=3.0f)return 0;
 plane=tanf(camera->fieldOfViewRadians*0.5f)*
       ((float)frameWidth/(float)centerWidth);
 wide=*camera;
 shift=(float)centerLeft+0.5f*(float)centerWidth-0.5f*(float)frameWidth;
 wide.jitterX+=shift;
 wide.previousJitterX+=shift;
 wide.fieldOfViewRadians=2.0f*atanf(plane);
 if(!isfinite(wide.fieldOfViewRadians)||wide.fieldOfViewRadians>=3.0f)return 0;
 /* The PC34 pages and primitive masks are screen-space data for the
  * central source view. They cannot establish visibility in lateral rays.
  * A caller may bind one independently verified mesh after this reset. */
 *workspace=*scene;
 workspace->worldBoundaryWalls=1;
 if(workspace->sourcePuddle){
  workspace->sourcePuddle=0;
  memset(workspace->planarWater,0,sizeof(workspace->planarWater));
 }
 workspace->sourceSurfaceOwner=NULL;
 workspace->sourceSurfaceOwnerStride=0;
 workspace->sourceWallOrnamentsRgba=NULL;
 workspace->sourceWallBevel=NULL;
 workspace->sourceSurfaceDetail=NULL;
 workspace->sourceSurfaceLuminance=NULL;
 workspace->sourceFloorRelief=NULL;
 workspace->sourcePlaneLuminance=NULL;
 workspace->sourceCeilingLight=0;
 workspace->sourceStoneLight=0;
 workspace->sourceFlaskStack=0;
 workspace->sourceWallLuminance=0;
 workspace->sourceWallTemporal=0;
 workspace->sourceDoorLuminance=0;
 memset(workspace->sourceDoor,0,sizeof(workspace->sourceDoor));
 workspace->sourceStaticHdrScale=1.0f;
 workspace->primitiveCount=0;
 workspace->primitiveContactShadowStrength=0.0f;
 *wideOut=wide;
 return 1;
}

int dm1_modern_scene_render_lateral_at(const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,const Dm1ModernFrame *frame,
    int centerLeft,int centerWidth,Dm1ModernScene *workspace)
{
 Dm1ModernCamera wide;
 if(!frame||frame->height<=0||
    !dm1_modern_scene_prepare_lateral(scene,camera,frame->width,centerLeft,
                                      centerWidth,workspace,&wide))return 0;
 /* The central source viewport is never written. */
 return scene_render_region(workspace,&wide,frame,centerLeft,centerLeft+centerWidth);
}

int dm1_modern_scene_render_lateral(const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,const Dm1ModernFrame *frame,
    int centerWidth,Dm1ModernScene *workspace)
{
 if(!frame||centerWidth<=0||centerWidth>=frame->width||
    ((frame->width-centerWidth)&1))return 0;
 return dm1_modern_scene_render_lateral_at(scene,camera,frame,
     (frame->width-centerWidth)/2,centerWidth,workspace);
}

int dm1_modern_scene_overlay_panel_preview(const Dm1ModernScene *s,
    const Dm1ModernCamera *camera, const Dm1ModernPanelSlice *slices,
    int sliceCount, const Dm1ModernFrame *frame){
 const Dm1ModernTexture *art;
 EnvironmentDiffuseCache environmentCache={0};
 float pointShadow[DM1_MODERN_POINT_SHADOW_BINS];
 float doorTarget[256];
 const float *pointShadowValues=NULL;
 float fx,fz,focal,plane,depth,normal[3]={0},position[3],view[3];
 int cellX=-1,cellZ=-1,axis,part,px,py,c,sourceScale;
 if(!s||!camera||!slices||sliceCount<0||sliceCount>2||!frame||
    !source_pixel_scale(frame)||!frame->hdrRgb||!frame->depth||
    !frame->normalXyz||!frame->velocityXy||!frame->materialId||
    camera->fieldOfViewRadians<=0.1f||camera->fieldOfViewRadians>=3.0f)return 0;
 sourceScale=source_pixel_scale(frame);
 if(s->sourceDoorLuminance)
  for(unsigned i=0;i<256u;i++)doorTarget[i]=source_luminance_hdr(i);
 art=&s->materials[15].albedo;
 if(!art->rgba8||art->width<=0||art->height<=0||
    art->strideBytes<art->width*4||!s->materials[15].normal.rgba8||
    !s->materials[15].roughnessMap.rgba8)return 0;
 for(int z=0;z<DM1_MODERN_GRID_SIZE;z++)for(int x=0;x<DM1_MODERN_GRID_SIZE;x++)
  if(s->sourceDoor[z][x].present&&s->sourceDoor[z][x].panelPreviewMaterialId==15){
   if(cellX>=0)return 0;
   cellX=x;cellZ=z;
  }
 if(cellX<0)return 0;
 fx=cosf(camera->yawRadians);fz=sinf(camera->yawRadians);
 axis=fabsf(camera->x-(cellX+0.5f))>=
      fabsf(camera->z-(cellZ+0.5f))?0:1;
 plane=(axis==0?cellX:cellZ)+0.5f+
     ((axis==0?camera->x:camera->z)>=
      (axis==0?cellX:cellZ)+0.5f?0.001f:-0.001f);
 if(axis==0)depth=(plane-camera->x)*fx;
 else depth=(plane-camera->z)*fz;
 if(depth<=0.0f||
    fabsf(depth-(s->sourceDoor[cellZ][cellX].panelPreviewDepthIndex+1))>0.02f||
    fabsf(axis==0?camera->z-(cellZ+0.5f):
                 camera->x-(cellX+0.5f))>0.02f)return 0;
 normal[axis==0?0:2]=(axis==0?camera->x:camera->z)>plane?1.0f:-1.0f;
 focal=frame->width/(2.0f*tanf(camera->fieldOfViewRadians*0.5f));
 if(s->pointLightRadius>0.0f&&s->pointLightIntensity>0.0f){
  point_shadow_build(s,pointShadow);pointShadowValues=pointShadow;
 }
 for(part=0;part<sliceCount;part++){
  const Dm1ModernPanelSlice *b=&slices[part];
  if(b->width<=0||b->height<=0||b->srcX<0||b->srcY<0||
     b->srcX+b->width>art->width||b->srcY+b->height>art->height||
     b->dstX<0||b->dstY<0||b->dstX+b->width>224||
     b->dstY+b->height>136)return 0;
 }
 for(part=0;part<sliceCount;part++){
  const Dm1ModernPanelSlice *b=&slices[part];
  for(py=0;py<b->height*sourceScale;py++)for(px=0;px<b->width*sourceScale;px++){
   int x=(b->dstX*sourceScale)+px,y=(b->dstY*sourceScale)+py;
   int sourceX=b->srcX+px/sourceScale,sourceY=b->srcY+py/sourceScale;
   const uint8_t *pixel=art->rgba8+(size_t)sourceY*art->strideBytes+sourceX*4;
   size_t index=(size_t)y*frame->width+x;
   float color[3],mappedNormal[3],prevX,prevY;
   float right=((x+0.5f)-frame->width*0.5f-camera->jitterX)*depth/focal;
   float up=(frame->height*0.5f-(y+0.5f)+camera->jitterY)*depth/focal;
   if(pixel[3]<128)continue;
   position[0]=axis==0?plane:camera->x-fz*right;
   position[1]=up;
   position[2]=axis==1?plane:camera->z+fx*right;
   view[0]=camera->x-position[0];view[1]=-up;
   view[2]=camera->z-position[2];unit(view);
   shade(s,15,normal,view,position,position,
         (sourceX+0.5f)/art->width,(sourceY+0.5f)/art->height,
         depth,pointShadowValues,NULL,color,mappedNormal,&environmentCache,NULL,NULL,NULL,0,0,0);
   modern_scene_air_shade(s,camera,position,15,pointShadowValues,color);
   if(s->sourceDoorLuminance){
    unsigned luma=(54u*pixel[0]+183u*pixel[1]+19u*pixel[2]+128u)>>8;
    calibrate_source_luminance(color,doorTarget[luma]);
   }
   previous_pixel(camera,position[0],position[1],position[2],
                  frame->width,frame->height,&prevX,&prevY);
   for(c=0;c<3;c++){
    frame->hdrRgb[index*3+c]=color[c];
    frame->normalXyz[index*3+c]=mappedNormal[c];
   }
   frame->depth[index]=depth;
   frame->velocityXy[index*2]=x+0.5f-prevX;
   frame->velocityXy[index*2+1]=y+0.5f-prevY;
   frame->materialId[index]=15;
  }
 }
 return 1;
}

/* Screen-space soft floor projection shared by CPU and GPU readback paths.
 * It uses existing source-owned primitive placement and only darkens visible
 * floor samples, so walls, objects, and hidden floor remain occluders. */
int dm1_modern_contact_shadows(const Dm1ModernScene *s,
                                const Dm1ModernCamera *camera,
                                const Dm1ModernFrame *frame){
 int p,x,y,c;float strength,fx,fz,plane,focal;
 if(!s||!camera||!frame||!frame->hdrRgb||!frame->depth||
    !frame->materialId||frame->width<=0||frame->height<=0||
    camera->fieldOfViewRadians<=0.1f||camera->fieldOfViewRadians>=3.0f)return 0;
 strength=limit(s->primitiveContactShadowStrength,0.0f,1.0f);
 if(strength==0.0f||s->primitiveCount==0)return 1;
 if(!frame->normalXyz)return 0;
 fx=cosf(camera->yawRadians);fz=sinf(camera->yawRadians);
 plane=tanf(camera->fieldOfViewRadians*0.5f);
 focal=frame->width/(2.0f*plane);
 for(p=0;p<s->primitiveCount;p++){
  const Dm1ModernPrimitive *object=&s->primitives[p];
  float cx=object->x,cz=object->z,ground[4],contacts[8];
  if(dm1_contact_mummy_floor(s,camera,frame->width,frame->height,contacts)){
   for(int j=0;j<8;j+=4){
    const float *foot=contacts+j;
    for(y=(int)(foot[1]-foot[3]);y<=(int)(foot[1]+foot[3]);y++){
     for(x=(int)(foot[0]-foot[2]);x<=(int)(foot[0]+foot[2]);x++){
      size_t i=(size_t)y*frame->width+x;
      if(frame->materialId[i]!=s->floorMaterialId || frame->depth[i]>20.0f ||
         !(frame->normalXyz[i*3+1]>0.0f))continue;
      float gx=(x+0.5f-foot[0])/foot[2],gy=(y+0.5f-foot[1])/foot[3];
      float gd=gx*gx+gy*gy;
      if(gd<1.0f)for(c=0;c<3;c++)
       frame->hdrRgb[i*3+c]*=1.0f-strength*0.72f*(1.0f-gd)*(1.0f-gd);
     }
    }
   }
   continue;
  }
  int hasGround=dm1_contact_ground_footprints(object,camera,ground,contacts);
  int stoneFloor=hasGround && dm1_contact_stone_floor(s);
  if((object->sourceCreatureMesh||object->sourceItemMesh)&&!hasGround)continue;
  float radius=fmaxf(0.10f,fminf(0.75f,object->width*0.65f));
  float height=fmaxf(0.0f,fminf(1.5f,object->height));
  float lx=s->lightDirection[0],lz=s->lightDirection[2],ly=s->lightDirection[1];
  int firstX=0,lastX=frame->width;
  if(s->pointLightIntensity>0.0f&&s->pointLightRadius>0.0f){
   lx=s->pointLightPosition[0]-cx;
   lz=s->pointLightPosition[2]-cz;
   ly=s->pointLightPosition[1]-object->y;
  }
  if(hasGround){
   cx=ground[0];cz=ground[1];
   radius=fmaxf(radius,1.4f*fmaxf(ground[2],ground[3]));
  }else if(ly>0.05f){
   float shift=fminf(0.6f,height*0.28f/ly);
   cx-=lx*shift;cz-=lz*shift;
  }
  if(cx<0.0f||cz<0.0f||cx>=DM1_MODERN_GRID_SIZE||
     cz>=DM1_MODERN_GRID_SIZE||
     s->solid[(int)floorf(cz)][(int)floorf(cx)])continue;
  {
   /* Project a conservative XZ bounding rectangle. Near the camera plane
    * retain the full width because its projection can be unbounded. */
   float dx=cx-camera->x,dz=cz-camera->z;
   float forward=dx*fx+dz*fz,side=-dx*fz+dz*fx;
   float bound=radius;
   if(hasGround)for(int i=0;i<8 && contacts[i+2]>0.0f;i+=4)
    bound=fmaxf(bound,hypotf(contacts[i]-cx,contacts[i+1]-cz)+
                      fmaxf(contacts[i+2],contacts[i+3]));
   if(forward>bound+0.01f){
    float nearD=forward-bound,farD=forward+bound;
    float a=(side-bound)/nearD,b=(side-bound)/farD;
    float d=(side+bound)/nearD,e=(side+bound)/farD;
    float lo=frame->width*0.5f+camera->jitterX+fminf(a,b)*focal;
    float hi=frame->width*0.5f+camera->jitterX+fmaxf(d,e)*focal;
    firstX=(int)fmaxf(0.0f,fminf((float)frame->width,floorf(lo)-1.0f));
    lastX=(int)fmaxf(0.0f,fminf((float)frame->width,ceilf(hi)+1.0f));
   }
  }
  for(y=frame->height/2;y<frame->height;y++){
   float sy=(frame->height*0.5f-(y+0.5f-camera->jitterY))/focal;
   if(sy>=0.0f)continue;
   for(x=firstX;x<lastX;x++){
    size_t i=(size_t)y*frame->width+x;
    float sx,dx,dz,wx,wz,dist2,weight;
    if(frame->materialId[i]!=s->floorMaterialId||frame->depth[i]>20.0f)continue;
    float ny=frame->normalXyz[i*3+1];
    if(!(ny>=0.9f || (stoneFloor && ny>0.0f)))continue;
    if(hasGround&&fabsf(sy*frame->depth[i]+0.5f)>=0.05f)continue;
    sx=(2.0f*(x+0.5f-camera->jitterX)/frame->width-1.0f)*plane;
    dx=fx-fz*sx;dz=fz+fx*sx;
    wx=camera->x+dx*frame->depth[i];
    wz=camera->z+dz*frame->depth[i];
    dist2=((wx-cx)*(wx-cx)+(wz-cz)*(wz-cz))/(radius*radius);
    weight=dist2<1.0f?strength*0.38f*(1.0f-dist2)*(1.0f-dist2):0.0f;
    if(hasGround){
     /* The nearest sole wins where soft edges overlap. */
     float gd=1.0f;
     for(int j=0;j<8 && contacts[j+2]>0.0f;j+=4){
      float gx=(wx-contacts[j])/contacts[j+2],gz=(wz-contacts[j+1])/contacts[j+3];
      gd=fminf(gd,gx*gx+gz*gz);
     }
     if(gd<1.0f)weight=1.0f-(1.0f-weight)*
         (1.0f-strength*0.72f*(1.0f-gd)*(1.0f-gd));
    }
    if(weight>0.0f)for(c=0;c<3;c++)frame->hdrRgb[i*3+c]*=1.0f-weight;
   }
  }
 }
 return 1;
}

void dm1_modern_exposure_reset(Dm1ModernExposure *state){
 if(state)state->valid=0;
}

int dm1_modern_exposure_update(const Dm1ModernFrame *frame,
                                Dm1ModernExposure *state,
                                const Dm1ModernExposureSettings *settings,
                                float deltaSeconds){
 enum { BINS=64 };
 unsigned histogram[BINS]={0};
 unsigned count=0,lower,upper,cumulative=0;
 double weighted=0.0,weight=0.0;
 int x,y,bin;
 float target,factor;
 if(!frame||!frame->hdrRgb||frame->width<1||frame->height<1||
    !state||!settings||!isfinite(deltaSeconds)||deltaSeconds<0.0f||
    !isfinite(settings->middleGray)||settings->middleGray<=0.0f||
    !isfinite(settings->minimum)||settings->minimum<=0.0f||
    !isfinite(settings->maximum)||settings->maximum<settings->minimum||
    !isfinite(settings->adaptationRate)||settings->adaptationRate<0.0f)return 0;
 for(y=0;y<frame->height;y+=2)for(x=0;x<frame->width;x+=2){
  size_t pixel=((size_t)y*frame->width+x)*3;
  float r=frame->hdrRgb[pixel],g=frame->hdrRgb[pixel+1],b=frame->hdrRgb[pixel+2];
  float luminance=0.2126f*r+0.7152f*g+0.0722f*b;
  float logLuminance;
  if(!isfinite(luminance))continue;
  logLuminance=log2f(fmaxf(luminance,0.000244140625f));
  bin=(int)floorf((logLuminance+12.0f)*(BINS/20.0f));
  if(bin<0)bin=0;
  if(bin>=BINS)bin=BINS-1;
  histogram[bin]++;count++;
 }
 if(!count)return 0;
 lower=count/20;upper=count-lower;
 for(bin=0;bin<BINS;bin++){
  unsigned start=cumulative>lower?cumulative:lower;
  unsigned end=cumulative+histogram[bin]<upper?cumulative+histogram[bin]:upper;
  if(end>start){
   double logCenter=-12.0+((double)bin+0.5)*(20.0/BINS);
   weighted+=logCenter*(end-start);weight+=end-start;
  }
  cumulative+=histogram[bin];
 }
 if(weight<=0.0)return 0;
 target=limit(settings->middleGray/exp2f((float)(weighted/weight)),
              settings->minimum,settings->maximum);
 if(!state->valid||!isfinite(state->value)||state->value<=0.0f){
  state->value=target;state->valid=1;return 1;
 }
 factor=1.0f-expf(-settings->adaptationRate*fminf(deltaSeconds,1.0f));
 state->value=limit(state->value+(target-state->value)*factor,
                    settings->minimum,settings->maximum);
 return 1;
}

int dm1_modern_tonemap_rgba8(const Dm1ModernFrame *frame,uint8_t *rgba8,
                             int strideBytes,float exposure){
 int x,y,c;
 if(!frame||!frame->hdrRgb||!rgba8||frame->width<=0||frame->height<=0||
    strideBytes<frame->width*4||!isfinite(exposure)||exposure<=0.0f)return 0;
 for(y=0;y<frame->height;y++){
  uint8_t *row=rgba8+(size_t)y*strideBytes;
  for(x=0;x<frame->width;x++){
   size_t i=(size_t)y*frame->width+x;
   for(c=0;c<3;c++){
    float v=fmaxf(0.0f,frame->hdrRgb[i*3+c]*exposure);
    /* The ACES curve clips to white above 8. Saturate before its quadratic
     * terms overflow on extreme HDR radiance or admitted exposure values. */
    if(v>=8.0f){row[x*4+c]=255;continue;}
    float mapped=(v*(2.51f*v+0.03f))/(v*(2.43f*v+0.59f)+0.14f);
    row[x*4+c]=(uint8_t)(powf(limit(mapped,0.0f,1.0f),1.0f/2.2f)*255.0f+0.5f);
   }
   row[x*4+3]=255;
  }
 }
 return 1;
}

static void motion_sample(const Dm1ModernFrame *frame,size_t center,
                          float x,float y,float color[3]){
 int bx=(int)floorf(x),by=(int)floorf(y);
 float fx=x-bx,fy=y-by;
 for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){
  int sx=bx+dx,sy=by+dy;
  float weight=(dx?fx:1.0f-fx)*(dy?fy:1.0f-fy);
  if(sx<0)sx=0;
  if(sx>=frame->width)sx=frame->width-1;
  if(sy<0)sy=0;
  if(sy>=frame->height)sy=frame->height-1;
  size_t at=(size_t)sy*frame->width+sx;
  if((frame->materialId&&frame->materialId[at]!=frame->materialId[center])||
     fabsf(frame->depth[at]-frame->depth[center])>=
       0.1f+frame->depth[center]*0.05f)at=center;
  for(int c=0;c<3;c++)color[c]+=weight*frame->hdrRgb[at*3+c];
 }
}

int dm1_modern_postprocess(Dm1ModernFrame *frame,float *scratch,
                            const Dm1ModernPostFx *settings){
 static const int offsetX[4]={-1,1,0,0};
 static const int offsetY[4]={0,0,-1,1};
 int x,y,c,k;
 float bloomStrength,blurStrength,aoStrength,threshold;
 if(!frame||!scratch||!settings||!frame->hdrRgb||!frame->depth||
    !frame->normalXyz||!frame->velocityXy||frame->width<=0||frame->height<=0||
    scratch==frame->hdrRgb)return 0;
 bloomStrength=limit(settings->bloomStrength,0.0f,1.0f);
 blurStrength=limit(settings->motionBlurStrength,0.0f,1.0f);
 aoStrength=limit(settings->contactAoStrength,0.0f,1.0f);
 threshold=fmaxf(0.0f,settings->bloomThreshold);
 if(bloomStrength==0.0f&&blurStrength==0.0f&&aoStrength==0.0f&&
    !(settings->dofAperture>0.0f&&settings->dofFocusDistance>0.0f))return 1;
 for(y=0;y<frame->height;y++)for(x=0;x<frame->width;x++){
  size_t i=(size_t)y*frame->width+x;
  float occlusion=0.0f,bloom[3]={0.0f,0.0f,0.0f};
  float blur[3]={0.0f,0.0f,0.0f};
  if(bloomStrength>0.0f||aoStrength>0.0f)for(k=0;k<4;k++){
   int nx=x+offsetX[k],ny=y+offsetY[k];
   size_t ni;
   if(nx<0||ny<0||nx>=frame->width||ny>=frame->height)continue;
   ni=(size_t)ny*frame->width+nx;
   if(bloomStrength>0.0f&&!settings->gaussianBloom){
    float luminance=0.2126f*frame->hdrRgb[ni*3]+
        0.7152f*frame->hdrRgb[ni*3+1]+0.0722f*frame->hdrRgb[ni*3+2];
    if(luminance>threshold)
     for(c=0;c<3;c++)bloom[c]+=frame->hdrRgb[ni*3+c]*0.25f;
   }
   if(aoStrength>0.0f){
    float depthGap=frame->depth[i]-frame->depth[ni];
    float normalAgreement=frame->normalXyz[i*3]*frame->normalXyz[ni*3]+
        frame->normalXyz[i*3+1]*frame->normalXyz[ni*3+1]+
        frame->normalXyz[i*3+2]*frame->normalXyz[ni*3+2];
    if(depthGap>0.02f&&depthGap<0.7f)
     occlusion+=limit(depthGap*1.5f,0.0f,1.0f)*
         (0.25f+0.75f*limit(normalAgreement,0.0f,1.0f))*0.25f;
   }
  }
  if(settings->gaussianBloom&&bloomStrength>0.0f){
   static const float weight[3]={1.0f,2.0f,1.0f};
   int ox,oy;
   for(oy=-1;oy<=1;oy++)for(ox=-1;ox<=1;ox++){
    int nx=x+ox,ny=y+oy;
    size_t ni;
    float luminance,scale;
    if(nx<0||ny<0||nx>=frame->width||ny>=frame->height)continue;
    ni=(size_t)ny*frame->width+nx;
    luminance=0.2126f*frame->hdrRgb[ni*3]+0.7152f*frame->hdrRgb[ni*3+1]+
              0.0722f*frame->hdrRgb[ni*3+2];
    if(luminance<=threshold)continue;
    scale=weight[ox+1]*weight[oy+1]/16.0f;
    for(c=0;c<3;c++)bloom[c]+=frame->hdrRgb[ni*3+c]*scale;
   }
  }
  if(blurStrength>0.0f){
   float rawX=frame->velocityXy[i*2]-settings->motionJitterX;
   float rawY=frame->velocityXy[i*2+1]-settings->motionJitterY;
   /* A point outside the previous camera frustum has no valid shutter
    * segment. Its sentinel projection must not become an eight-pixel smear. */
   int valid=isfinite(rawX)&&isfinite(rawY)&&
       fabsf(rawX)<=frame->width&&fabsf(rawY)<=frame->height;
   float vx=valid?limit(rawX*blurStrength,-8.0f,8.0f):0.0f;
   float vy=valid?limit(rawY*blurStrength,-8.0f,8.0f):0.0f;
   if(settings->motionBlurQuality&&fmaxf(fabsf(vx),fabsf(vy))>0.01f){
    static const float weights[5]={0.125f,0.25f,0.25f,0.25f,0.125f};
    for(k=-2;k<=2;k++){
     float sample[3]={0.0f,0.0f,0.0f};
     motion_sample(frame,i,x+vx*k*0.5f,y+vy*k*0.5f,sample);
     for(c=0;c<3;c++)blur[c]+=sample[c]*weights[k+2];
    }
   }else if(settings->motionBlurQuality){
    for(c=0;c<3;c++)blur[c]=frame->hdrRgb[i*3+c];
   }else if(vx==0.0f&&vy==0.0f){
    /* Preserve the three rounded samples and their float summation order. */
    for(k=-1;k<=1;k++)
     for(c=0;c<3;c++)blur[c]+=frame->hdrRgb[i*3+c]/3.0f;
   }else{
    for(k=-1;k<=1;k++){
     int nx=(int)floorf(x+vx*k+0.5f),ny=(int)floorf(y+vy*k+0.5f);
     size_t ni;
     if(nx<0)nx=0;
     if(ny<0)ny=0;
     if(nx>=frame->width)nx=frame->width-1;
     if(ny>=frame->height)ny=frame->height-1;
     ni=(size_t)ny*frame->width+nx;
     if(frame->materialId&&frame->materialId[ni]!=frame->materialId[i])ni=i;
     if(fabsf(frame->depth[ni]-frame->depth[i])>
        0.1f+frame->depth[i]*0.05f)ni=i;
     for(c=0;c<3;c++)blur[c]+=frame->hdrRgb[ni*3+c]/3.0f;
    }
   }
  }
  float radius=dm1_modern_dof_radius(frame->depth[i],settings->dofFocusDistance,
                                     settings->dofAperture,frame->width);
  float dof[3]={0.0f,0.0f,0.0f},dofWeight=4.0f;
  if(radius>0.0f){
   static const float disk[8][2]={{1,0},{-1,0},{0,1},{0,-1},
       {0.70710678f,0.70710678f},{-0.70710678f,0.70710678f},
       {0.70710678f,-0.70710678f},{-0.70710678f,-0.70710678f}};
   float r=fmaxf(radius,1.0f);
   for(c=0;c<3;c++)dof[c]=4.0f*frame->hdrRgb[i*3+c];
   for(k=0;k<8;k++){
    int nx=(int)floorf(x+disk[k][0]*r+0.5f);
    int ny=(int)floorf(y+disk[k][1]*r+0.5f);
    if(nx<0)nx=0;
    if(ny<0)ny=0;
    if(nx>=frame->width)nx=frame->width-1;
    if(ny>=frame->height)ny=frame->height-1;
    size_t ni=(size_t)ny*frame->width+nx;
    /* Keep independently composed surfaces from bleeding across ownership edges. */
    if(frame->materialId&&frame->materialId[ni]!=frame->materialId[i])continue;
    /* A nearer silhouette must not bleed into the defocused background. */
    if(frame->depth[ni]+0.1f+frame->depth[i]*0.05f<frame->depth[i])continue;
    for(c=0;c<3;c++)dof[c]+=frame->hdrRgb[ni*3+c];
    dofWeight+=1.0f;
   }
  }
  for(c=0;c<3;c++){
   float color=blurStrength>0.0f?blur[c]:frame->hdrRgb[i*3+c];
   if(radius>0.0f)color+=(dof[c]/dofWeight-color)*fminf(radius,1.0f);
   scratch[i*3+c]=fmaxf(0.0f,color*
       (1.0f-aoStrength*occlusion)+bloomStrength*bloom[c]);
  }
 }
 memcpy(frame->hdrRgb,scratch,(size_t)frame->width*frame->height*3*sizeof(float));
 return 1;
}

void dm1_modern_temporal_reset(Dm1ModernTemporalHistory *history){
 if(history)history->valid=0;
}

static float halton(uint32_t index,uint32_t base){
 float result=0.0f,factor=1.0f/base;
 while(index){result+=(index%base)*factor;index/=base;factor/=base;}
 return result;
}

void dm1_modern_halton_jitter(uint32_t frameIndex,float *x,float *y){
 uint32_t sample=frameIndex%8u+1u;
 if(x)*x=halton(sample,2u)-0.5f;
 if(y)*y=halton(sample,3u)-0.5f;
}

void dm1_modern_camera_advance_jitter(Dm1ModernCamera *camera,uint32_t frameIndex){
 if(!camera)return;
 camera->previousJitterX=camera->jitterX;
 camera->previousJitterY=camera->jitterY;
 dm1_modern_halton_jitter(frameIndex,&camera->jitterX,&camera->jitterY);
}

static void temporal_horizontal_extrema(const Dm1ModernFrame *frame,int y,
                                         float *minimum,float *maximum){
 int x,c;
 const float *row=frame->hdrRgb+(size_t)y*frame->width*3;
 for(x=0;x<frame->width;x++)for(c=0;c<3;c++){
  float lo=row[x*3+c],hi=lo,value;
  if(x>0){value=row[(x-1)*3+c];if(value<lo)lo=value;if(value>hi)hi=value;}
  if(x+1<frame->width){value=row[(x+1)*3+c];if(value<lo)lo=value;if(value>hi)hi=value;}
  minimum[x*3+c]=lo;maximum[x*3+c]=hi;
 }
}

int dm1_modern_wall_temporal_detail(uint8_t *out,const uint8_t *staticLuminance,
                                    const uint8_t *ornaments){
 if(!out||!staticLuminance||!ornaments||out==staticLuminance)return 0;
 memcpy(out,staticLuminance,224u*136u);
 for(size_t i=0;i<224u*136u;i++){
  const uint8_t *p=ornaments+i*4u;
  if(p[3])out[i]=(uint8_t)((54u*p[0]+183u*p[1]+19u*p[2]+128u)>>8);
 }
 return 1;
}

static int temporal_resolve(Dm1ModernFrame *frame,
                            Dm1ModernTemporalHistory *history,
                            float *scratch,float historyWeight,
                            const uint8_t *detail,uint8_t *historyDetail,
                            int includeOrnaments){
 int x,y,c,nx,ny;
 int scale=source_pixel_scale(frame);
 enum { FAST_WIDTH=1024 };
 float rowMinimum[3][FAST_WIDTH*3],rowMaximum[3][FAST_WIDTH*3];
 size_t pixels;
 float weight=limit(historyWeight,0.0f,0.98f);
 if(!frame||!history||!scratch||!frame->hdrRgb||!frame->depth||
    !frame->normalXyz||!frame->velocityXy||!history->hdrRgb||
    !history->depth||!history->normalXyz||frame->width<=0||frame->height<=0||
    history->width!=frame->width||history->height!=frame->height||
    scratch==frame->hdrRgb||scratch==history->hdrRgb||
    frame->hdrRgb==history->hdrRgb)return 0;
 if((detail||historyDetail)&&(!detail||!historyDetail||
    !scale||!frame->materialId||
    !history->materialId||detail==historyDetail))return 0;
 pixels=(size_t)frame->width*frame->height;
 if(frame->width<=FAST_WIDTH){
  temporal_horizontal_extrema(frame,0,rowMinimum[0],rowMaximum[0]);
  if(frame->height>1)
   temporal_horizontal_extrema(frame,1,rowMinimum[1],rowMaximum[1]);
 }
 for(y=0;y<frame->height;y++)for(x=0;x<frame->width;x++){
  size_t i=(size_t)y*frame->width+x;
  float blend=0.0f;
  float minimum[3],maximum[3];
  float priorColor[3]={0.0f,0.0f,0.0f};
  float previousX=x-frame->velocityXy[i*2],previousY=y-frame->velocityXy[i*2+1];
  if(history->valid&&previousX>=0.0f&&previousY>=0.0f&&
     previousX<=frame->width-1&&previousY<=frame->height-1){
   int baseX=(int)floorf(previousX),baseY=(int)floorf(previousY);
   float fx=previousX-baseX,fy=previousY-baseY,coverage=0.0f;
   /* Reject each bilinear history tap independently at disocclusions. */
   for(int dy=0;dy<2&&baseY+dy<frame->height;dy++)
    for(int dx=0;dx<2&&baseX+dx<frame->width;dx++){
     float tapWeight=(dx?fx:1.0f-fx)*(dy?fy:1.0f-fy);
     size_t previous=(size_t)(baseY+dy)*frame->width+baseX+dx;
     float agreement;
     if(tapWeight<=0.0f)continue;
     agreement=frame->normalXyz[i*3]*history->normalXyz[previous*3]+
       frame->normalXyz[i*3+1]*history->normalXyz[previous*3+1]+
       frame->normalXyz[i*3+2]*history->normalXyz[previous*3+2];
     if(!(agreement>0.85f&&
          fabsf(frame->depth[i]-history->depth[previous])<0.1f+frame->depth[i]*0.05f)||
        (frame->materialId&&history->materialId&&
         frame->materialId[i]!=history->materialId[previous]))continue;
     if(detail&&(frame->materialId[i]==0u||frame->materialId[i]==1u||
                 frame->materialId[i]==7u||
                 (includeOrnaments&&frame->materialId[i]==12u))){
      size_t currentDetail=(size_t)(y/scale)*224u+(unsigned)x/(unsigned)scale;
      size_t priorDetail=(size_t)((baseY+dy)/scale)*224u+(unsigned)(baseX+dx)/(unsigned)scale;
      if(abs((int)detail[currentDetail]-(int)historyDetail[priorDetail])>12)
       continue;
     }
     coverage+=tapWeight;
     for(c=0;c<3;c++)priorColor[c]+=tapWeight*history->hdrRgb[previous*3+c];
    }
   if(coverage>0.0f){
    for(c=0;c<3;c++)priorColor[c]/=coverage;
    blend=weight*coverage;
   }
  }
  if(frame->width<=FAST_WIDTH){
   if(x==0&&y+1>=2&&y+1<frame->height)
    temporal_horizontal_extrema(frame,y+1,rowMinimum[(y+1)%3],rowMaximum[(y+1)%3]);
   for(c=0;c<3;c++){
    size_t offset=(size_t)x*3+c;
    minimum[c]=rowMinimum[y%3][offset];maximum[c]=rowMaximum[y%3][offset];
    if(y>0){
     float lo=rowMinimum[(y-1)%3][offset],hi=rowMaximum[(y-1)%3][offset];
     if(lo<minimum[c])minimum[c]=lo;
     if(hi>maximum[c])maximum[c]=hi;
    }
    if(y+1<frame->height){
     float lo=rowMinimum[(y+1)%3][offset],hi=rowMaximum[(y+1)%3][offset];
     if(lo<minimum[c])minimum[c]=lo;
     if(hi>maximum[c])maximum[c]=hi;
    }
   }
  }else{
   for(c=0;c<3;c++)minimum[c]=maximum[c]=frame->hdrRgb[i*3+c];
   for(ny=y>0?y-1:y;ny<frame->height&&ny<=y+1;ny++)
    for(nx=x>0?x-1:x;nx<frame->width&&nx<=x+1;nx++){
     size_t neighbor=((size_t)ny*frame->width+nx)*3;
     for(c=0;c<3;c++){
      float value=frame->hdrRgb[neighbor+c];
      if(value<minimum[c])minimum[c]=value;
      if(value>maximum[c])maximum[c]=value;
     }
    }
  }
  for(c=0;c<3;c++){
   float prior=blend>0.0f?limit(priorColor[c],minimum[c],maximum[c]):0.0f;
   scratch[i*3+c]=frame->hdrRgb[i*3+c]*(1.0f-blend)+prior*blend;
  }
 }
 memcpy(frame->hdrRgb,scratch,pixels*3*sizeof(float));
 memcpy(history->hdrRgb,scratch,pixels*3*sizeof(float));
 memcpy(history->depth,frame->depth,pixels*sizeof(float));
 memcpy(history->normalXyz,frame->normalXyz,pixels*3*sizeof(float));
 if(frame->materialId&&history->materialId)
  memcpy(history->materialId,frame->materialId,pixels*sizeof(uint16_t));
 if(detail)memcpy(historyDetail,detail,224u*136u);
 history->valid=1;
 return 1;
}

int dm1_modern_temporal_resolve(Dm1ModernFrame *frame,
    Dm1ModernTemporalHistory *history,float *scratch,float historyWeight){
 return temporal_resolve(frame,history,scratch,historyWeight,NULL,NULL,0);
}

int dm1_modern_temporal_resolve_source_detail(Dm1ModernFrame *frame,
    Dm1ModernTemporalHistory *history,float *scratch,float historyWeight,
    const uint8_t *detail,uint8_t *historyDetail){
 if(!detail||!historyDetail)return 0;
 return temporal_resolve(frame,history,scratch,historyWeight,detail,historyDetail,0);
}

int dm1_modern_temporal_resolve_source_ornaments(Dm1ModernFrame *frame,
    Dm1ModernTemporalHistory *history,float *scratch,float historyWeight,
    const uint8_t *detail,uint8_t *historyDetail){
 if(!detail||!historyDetail)return 0;
 return temporal_resolve(frame,history,scratch,historyWeight,detail,historyDetail,1);
}

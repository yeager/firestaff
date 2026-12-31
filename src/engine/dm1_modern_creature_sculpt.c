#include "dm1_modern_creature_sculpt.h"
#include "dm1_modern_creature_skin.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { HEADER=36,THIN=8,SWELL=16, VERTEX=40 };

static uint32_t word(const uint8_t *p){
 return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}

static float number(const uint8_t *p){
 uint32_t bits=word(p);
 float value;
 memcpy(&value,&bits,sizeof(value));
 return value;
}

void dm1_modern_creature_sculpt_free(DM1ModernCreatureSculpt *s){
 if(!s)return;
 free(s->vertices);free(s->indices);free(s->frames);
 memset(s,0,sizeof(*s));
}

static int decode(DM1ModernCreatureSculpt *s,const uint8_t *p,size_t size){
 size_t header=HEADER;
 if(size<HEADER||memcmp(p,"DMSC",4)||!word(p+4)||word(p+4)>DM1_MODERN_SCULPT_VERSION)return 0;
 s->vertexCount=word(p+8);s->indexCount=word(p+12);s->jointCount=word(p+16);
 s->walkFrames=word(p+20);s->strikeFrames=word(p+24);s->span=number(p+28);s->frame=number(p+32);
 if(!s->vertexCount||s->vertexCount>65535u||!s->indexCount||s->indexCount%3u||
    s->indexCount>DM1_MODERN_SCULPT_MAX_INDICES||!s->jointCount||
    s->jointCount>DM1_MODERN_SCULPT_MAX_JOINTS||!s->walkFrames||s->walkFrames>64u||
    s->strikeFrames<2u||s->strikeFrames>64u||!isfinite(s->span)||s->span<=0.0f||
    !isfinite(s->frame)||s->frame<0.0f)return 0;
 s->solid=s->indexCount;s->opacity=1.0f;
 if(word(p+4)>1u){
  header+=THIN;
  if(size<header)return 0;
  s->solid=word(p+HEADER);s->opacity=number(p+HEADER+4);
  if(s->solid>s->indexCount||s->solid%3u||!(s->opacity>=0.0f&&s->opacity<=1.0f))return 0;
 }
 /* Version 2 let every body that was thin all over dissolve. */
 s->hem=s->solid?0.0f:0.75f;
 if(word(p+4)>2u){
  const uint8_t *q=p+header;
  header+=SWELL;
  if(size<header)return 0;
  s->hem=number(q);s->swell=number(q+4);s->waves=number(q+8);s->beats=word(q+12);
  if(!(s->hem>=0.0f&&s->hem<=2.0f)||!(s->swell>=0.0f&&s->swell<=0.2f)||
     !(s->waves>=0.0f&&s->waves<=20.0f)||s->beats>64u)return 0;
 }
 size_t floats=(size_t)(s->walkFrames+s->strikeFrames)*s->jointCount*12u;
 if(size!=header+(size_t)s->vertexCount*VERTEX+(size_t)s->indexCount*2u+floats*4u)return 0;
 s->vertices=malloc(s->vertexCount*sizeof(*s->vertices));
 s->indices=malloc(s->indexCount*sizeof(*s->indices));
 s->frames=malloc(floats*sizeof(*s->frames));
 if(!s->vertices||!s->indices||!s->frames)return 0;
 p+=header;
 for(unsigned i=0;i<s->vertexCount;i++,p+=VERTEX){
  DM1ModernSculptVertex *v=s->vertices+i;
  unsigned total=0;
  for(int k=0;k<3;k++){
   v->position[k]=number(p+4*k);v->normal[k]=number(p+12+4*k);
   if(!isfinite(v->position[k])||!isfinite(v->normal[k]))return 0;
  }
  for(int k=0;k<2;k++){
   v->uv[k]=number(p+24+4*k);
   if(!isfinite(v->uv[k]))return 0;
  }
  for(int k=0;k<4;k++){
   v->joint[k]=p[32+k];v->weight[k]=p[36+k];total+=v->weight[k];
   if(v->joint[k]>=s->jointCount)return 0;
  }
  if(total!=255u)return 0;
 }
 for(unsigned i=0;i<s->indexCount;i++,p+=2){
  s->indices[i]=(uint16_t)(p[0]|p[1]<<8);
  if(s->indices[i]>=s->vertexCount)return 0;
 }
 for(size_t i=0;i<floats;i++,p+=4){
  s->frames[i]=number(p);
  if(!isfinite(s->frames[i]))return 0;
 }
 return 1;
}

float dm1_modern_creature_sculpt_fade(const DM1ModernCreatureSculpt *s,float y){
 if(!s||!(s->hem>0.0f))return 1.0f;
 float t=fminf(1.0f,fmaxf(0.0f,1.0f-(s->hem-y)/(0.87f*s->hem)));
 return t*t*(3.0f-2.0f*t);
}

static int measure(DM1ModernCreatureSculpt *s){
 enum { STEPS=8 };
 float (*pose)[6]=malloc((size_t)s->vertexCount*sizeof(*pose));
 int ok=pose!=NULL;
 s->back=s->front=0.0f;
 for(int i=0;ok&&i<=STEPS;i++){
  ok=dm1_modern_creature_sculpt_pose(s,6.28318530718f*(float)i/STEPS,i==STEPS?1.0f:0.0f,pose);
  for(unsigned k=0;ok&&k<s->vertexCount;k++){
   s->back=fminf(s->back,pose[k][2]);s->front=fmaxf(s->front,pose[k][2]);
  }
 }
 free(pose);
 return ok;
}

int dm1_modern_creature_sculpt_load(int type,DM1ModernCreatureSculpt *s){
 char directory[2048],path[2100];
 uint8_t *bytes=NULL;
 long size=0;
 int ok=0;
 if(!s)return 0;
 memset(s,0,sizeof(*s));
 if(type<0||type>999||!dm1_modern_creature_skin_directory(type,directory,sizeof(directory)))return 0;
 snprintf(path,sizeof(path),"%s/%02d_body.mesh",directory,type);
 FILE *file=fopen(path,"rb");
 if(!file)return 0;
 if(!fseek(file,0,SEEK_END)&&(size=ftell(file))>0&&size<(16<<20)&&!fseek(file,0,SEEK_SET)&&
    (bytes=malloc((size_t)size))!=NULL&&fread(bytes,1,(size_t)size,file)==(size_t)size)
  ok=decode(s,bytes,(size_t)size)&&measure(s);
 free(bytes);fclose(file);
 if(!ok)dm1_modern_creature_sculpt_free(s);
 return ok;
}

/* Two crossing trains of waves run down the body. Move the vertex along its
 * normal and tilt the normal with the slope. All in the resting pose. */
static void swell(const DM1ModernCreatureSculpt *s,const DM1ModernSculptVertex *v,float turn,
                  float position[3],float normal[3]){
 static const float across[2][2]={{5.1f,3.7f},{-6.3f,4.9f}},pitch[2]={1.0f,1.7f},part[2]={0.65f,0.35f};
 float height=0.0f,slope[3]={0};
 for(int k=0;k<2;k++){
  const float up=6.28318530718f*s->waves*pitch[k];
  const float at=up*v->position[1]+across[k][0]*v->position[0]+across[k][1]*v->position[2]+
                 6.28318530718f*turn*(float)(s->beats+(unsigned)k);
  const float rise=s->swell*part[k]*cosf(at);
  height+=s->swell*part[k]*sinf(at);
  slope[0]+=rise*across[k][0];slope[1]+=rise*up;slope[2]+=rise*across[k][1];
 }
 const float *n=v->normal;
 const float along=slope[0]*n[0]+slope[1]*n[1]+slope[2]*n[2];
 for(int k=0;k<3;k++){
  position[k]=v->position[k]+height*n[k];
  normal[k]=n[k]-(slope[k]-along*n[k]);
 }
}

int dm1_modern_creature_sculpt_pose(const DM1ModernCreatureSculpt *s,float phase,
                                    float attack,float (*out)[6]){
 enum { TURN=12 };
 float pose[DM1_MODERN_SCULPT_MAX_JOINTS][TURN];
 if(!s||!s->frames||!out||!isfinite(phase)||!isfinite(attack))return 0;
 attack=fminf(1.0f,fmaxf(0.0f,attack));
 float turn=phase/6.28318530718f;
 float walk=(turn-floorf(turn))*(float)s->walkFrames;
 unsigned a=(unsigned)walk%s->walkFrames,b=(a+1u)%s->walkFrames;
 float t=walk-floorf(walk);
 float strike=attack*(float)(s->strikeFrames-1u);
 unsigned c=(unsigned)strike;
 if(c>s->strikeFrames-2u)c=s->strikeFrames-2u;
 float q=strike-(float)c;
 /* The strike takes over from the walk in its first quarter. */
 float mix=fminf(1.0f,4.0f*attack);
 const size_t stride=(size_t)s->jointCount*TURN;
 const float *walkA=s->frames+a*stride,*walkB=s->frames+b*stride;
 const float *strikeA=s->frames+(s->walkFrames+c)*stride,*strikeB=strikeA+stride;
 for(size_t i=0;i<stride;i++){
  float w=walkA[i]+t*(walkB[i]-walkA[i]),k=strikeA[i]+q*(strikeB[i]-strikeA[i]);
  pose[i/TURN][i%TURN]=w+mix*(k-w);
 }
 for(unsigned i=0;i<s->vertexCount;i++){
  const DM1ModernSculptVertex *v=s->vertices+i;
  float m[TURN]={0};
  for(int k=0;k<4;k++)if(v->weight[k]){
   const float *j=pose[v->joint[k]],w=v->weight[k]/255.0f;
   for(int e=0;e<TURN;e++)m[e]+=w*j[e];
  }
  float length=0,place[3],facing[3];
  const float *at=v->position,*n=v->normal;
  if(s->swell>0.0f){swell(s,v,turn,place,facing);at=place;n=facing;}
  for(int r=0;r<3;r++){
   const float *row=m+4*r;
   out[i][r]=row[0]*at[0]+row[1]*at[1]+row[2]*at[2]+row[3];
   out[i][3+r]=row[0]*n[0]+row[1]*n[1]+row[2]*n[2];
   length+=out[i][3+r]*out[i][3+r];
  }
  length=length>1e-12f?1.0f/sqrtf(length):0.0f;
  for(int r=3;r<6;r++)out[i][r]*=length;
 }
 return 1;
}

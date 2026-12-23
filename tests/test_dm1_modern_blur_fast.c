#include "dm1_modern_scene.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void){
 enum {W=64,H=40,N=W*H};
 Dm1ModernFrame f={0};Dm1ModernPostFx post={0};
 float *input,*expected,*scratch;int x,y,c,k;
 f.width=W;f.height=H;
 f.hdrRgb=(float *)malloc(N*3*sizeof(float));
 f.depth=(float *)calloc(N,sizeof(float));
 f.normalXyz=(float *)calloc(N*3,sizeof(float));
 f.velocityXy=(float *)calloc(N*2,sizeof(float));
 input=(float *)malloc(N*3*sizeof(float));expected=(float *)malloc(N*3*sizeof(float));
 scratch=(float *)malloc(N*3*sizeof(float));
 if(!f.hdrRgb||!f.depth||!f.normalXyz||!f.velocityXy||
    !input||!expected||!scratch)return 2;
 post.motionBlurStrength=0.8f;post.bloomThreshold=100.0f;
 for(y=0;y<H;y++)for(x=0;x<W;x++){
  size_t i=(size_t)y*W+x;
  for(c=0;c<3;c++)input[i*3+c]=(float)((x*31+y*17+c*7)%211)/37.0f;
  f.velocityXy[i*2]=(x%4==0)?0.0f:(x%4==1?0.4f:(x%4==2?2.0f:-3.0f));
  f.velocityXy[i*2+1]=(y%3==0)?0.0f:(y%3==1?0.8f:-1.6f);
 }
 memcpy(f.hdrRgb,input,N*3*sizeof(float));
 for(y=0;y<H;y++)for(x=0;x<W;x++){
  size_t i=(size_t)y*W+x;
  float vx=fmaxf(-8.0f,fminf(8.0f,f.velocityXy[i*2]*0.8f));
  float vy=fmaxf(-8.0f,fminf(8.0f,f.velocityXy[i*2+1]*0.8f));
  float blur[3]={0};
  for(k=-1;k<=1;k++){
   int nx=(int)floorf(x+vx*k+0.5f),ny=(int)floorf(y+vy*k+0.5f);
   size_t ni;
   if(nx<0)nx=0;
   if(nx>=W)nx=W-1;
   if(ny<0)ny=0;
   if(ny>=H)ny=H-1;
   ni=(size_t)ny*W+nx;
   for(c=0;c<3;c++)blur[c]+=input[ni*3+c]/3.0f;
  }
  for(c=0;c<3;c++)expected[i*3+c]=fmaxf(0.0f,blur[c]);
 }
 if(!dm1_modern_postprocess(&f,scratch,&post)||
    memcmp(expected,f.hdrRgb,N*3*sizeof(float)))return 3;
 f.materialId=(uint16_t *)calloc(N,sizeof(uint16_t));
 if(!f.materialId)return 4;
 for(y=0;y<H;y++)for(x=0;x<W;x++){
  size_t i=(size_t)y*W+x;
  f.materialId[i]=(uint16_t)(x<W/2?1:2);
 }
 memcpy(f.hdrRgb,input,N*3*sizeof(float));
 for(y=0;y<H;y++)for(x=0;x<W;x++){
  size_t i=(size_t)y*W+x;
  float vx=fmaxf(-8.0f,fminf(8.0f,f.velocityXy[i*2]*0.8f));
  float vy=fmaxf(-8.0f,fminf(8.0f,f.velocityXy[i*2+1]*0.8f));
  float blur[3]={0};
  for(k=-1;k<=1;k++){
   int nx=(int)floorf(x+vx*k+0.5f),ny=(int)floorf(y+vy*k+0.5f);
   size_t ni;
   if(nx<0)nx=0;if(nx>=W)nx=W-1;
   if(ny<0)ny=0;if(ny>=H)ny=H-1;
   ni=(size_t)ny*W+nx;
   if(f.materialId[ni]!=f.materialId[i])ni=i;
   for(c=0;c<3;c++)blur[c]+=input[ni*3+c]/3.0f;
  }
  for(c=0;c<3;c++)expected[i*3+c]=fmaxf(0.0f,blur[c]);
 }
 if(!dm1_modern_postprocess(&f,scratch,&post)||
    memcmp(expected,f.hdrRgb,N*3*sizeof(float)))return 5;
 for(y=0;y<H;y++)for(x=0;x<W;x++){
  size_t i=(size_t)y*W+x;
  f.materialId[i]=1;
  f.depth[i]=x<W/2?2.0f:4.0f;
 }
 memcpy(f.hdrRgb,input,N*3*sizeof(float));
 for(y=0;y<H;y++)for(x=0;x<W;x++){
  size_t i=(size_t)y*W+x;
  float vx=fmaxf(-8.0f,fminf(8.0f,f.velocityXy[i*2]*0.8f));
  float vy=fmaxf(-8.0f,fminf(8.0f,f.velocityXy[i*2+1]*0.8f));
  float blur[3]={0};
  for(k=-1;k<=1;k++){
   int nx=(int)floorf(x+vx*k+0.5f),ny=(int)floorf(y+vy*k+0.5f);
   size_t ni;
   if(nx<0)nx=0;if(nx>=W)nx=W-1;
   if(ny<0)ny=0;if(ny>=H)ny=H-1;
   ni=(size_t)ny*W+nx;
   if(fabsf(f.depth[ni]-f.depth[i])>0.1f+f.depth[i]*0.05f)ni=i;
   for(c=0;c<3;c++)blur[c]+=input[ni*3+c]/3.0f;
  }
  for(c=0;c<3;c++)expected[i*3+c]=fmaxf(0.0f,blur[c]);
 }
 if(!dm1_modern_postprocess(&f,scratch,&post)||
    memcmp(expected,f.hdrRgb,N*3*sizeof(float)))return 6;
 free(f.hdrRgb);free(f.depth);free(f.normalXyz);free(f.velocityXy);
 free(f.materialId);free(input);free(expected);free(scratch);return 0;
}

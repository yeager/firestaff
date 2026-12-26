#include "dm1_modern_scene.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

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
 /* A stationary scene with only camera jitter must not acquire blur. */
 post.motionJitterX=2.0f;post.motionJitterY=-1.0f;
 for(int pixel=0;pixel<N;pixel++){
  f.velocityXy[pixel*2]=post.motionJitterX;
  f.velocityXy[pixel*2+1]=post.motionJitterY;
  for(c=0;c<3;c++)
   expected[pixel*3+c]=input[pixel*3+c]/3.0f+
                       input[pixel*3+c]/3.0f+input[pixel*3+c]/3.0f;
 }
 memcpy(f.hdrRgb,input,N*3*sizeof(float));
 if(!dm1_modern_postprocess(&f,scratch,&post)||
    memcmp(expected,f.hdrRgb,N*3*sizeof(float)))return 9;
 post.motionJitterX=post.motionJitterY=0.0f;
 /* A one-pixel shutter span distributes an impulse over three pixels. */
 post.motionBlurQuality=1;
 memset(f.hdrRgb,0,N*3*sizeof(float));
 for(int pixel=0;pixel<N;pixel++){
  f.depth[pixel]=2.0f;f.materialId[pixel]=1;
  f.velocityXy[pixel*2]=1.25f;f.velocityXy[pixel*2+1]=0.0f;
 }
 int center=(H/2)*W+W/2;
 for(c=0;c<3;c++)f.hdrRgb[center*3+c]=1.0f;
 if(!dm1_modern_postprocess(&f,scratch,&post))return 10;
 for(c=0;c<3;c++)
  if(fabsf(f.hdrRgb[center*3+c]-0.5f)>0.00001f||
     fabsf(f.hdrRgb[(center-1)*3+c]-0.25f)>0.00001f||
     fabsf(f.hdrRgb[(center+1)*3+c]-0.25f)>0.00001f)return 11;
 memset(f.hdrRgb,0,N*3*sizeof(float));
 f.materialId[center]=2;
 for(c=0;c<3;c++)f.hdrRgb[center*3+c]=1.0f;
 if(!dm1_modern_postprocess(&f,scratch,&post)||
    fabsf(f.hdrRgb[center*3]-1.0f)>0.00001f||
    f.hdrRgb[(center-1)*3]!=0.0f)return 12;
 post.motionBlurQuality=0;
 /* Previous-frame projection behind the camera writes a far-off sentinel.
  * It must not turn a newly visible object into a capped blur streak. */
 for(int quality=0;quality<=1;quality++){
  post.motionBlurQuality=quality;
  memset(f.hdrRgb,0,N*3*sizeof(float));
  for(int pixel=0;pixel<N;pixel++){
   f.depth[pixel]=2.0f;f.materialId[pixel]=1;
   f.velocityXy[pixel*2]=100000.0f;
   f.velocityXy[pixel*2+1]=-100000.0f;
  }
  for(c=0;c<3;c++)f.hdrRgb[center*3+c]=1.0f;
  if(!dm1_modern_postprocess(&f,scratch,&post)||
     fabsf(f.hdrRgb[center*3]-1.0f)>0.00001f||
     f.hdrRgb[(center-1)*3]!=0.0f)return 13;
 }
 post.motionBlurQuality=0;
 {
  enum {PW=448,PH=272,PN=PW*PH};
  Dm1ModernFrame perf={0};
  float *perfScratch=(float *)malloc(PN*3*sizeof(float));
  clock_t start;
  perf.width=PW;perf.height=PH;
  perf.hdrRgb=(float *)calloc(PN*3,sizeof(float));
  perf.depth=(float *)calloc(PN,sizeof(float));
  perf.normalXyz=(float *)calloc(PN*3,sizeof(float));
  perf.velocityXy=(float *)calloc(PN*2,sizeof(float));
  perf.materialId=(uint16_t *)calloc(PN,sizeof(uint16_t));
  if(!perfScratch||!perf.hdrRgb||!perf.depth||!perf.normalXyz||
     !perf.velocityXy||!perf.materialId)return 7;
  for(int pixel=0;pixel<PN;pixel++){
   perf.hdrRgb[pixel*3]=(pixel%37)/37.0f;
   perf.depth[pixel]=2.0f;
   perf.normalXyz[pixel*3]=1.0f;
   perf.velocityXy[pixel*2]=1.0f;
  }
  start=clock();
  for(int run=0;run<30;run++)
   if(!dm1_modern_postprocess(&perf,perfScratch,&post))return 8;
  printf("CPU blur-only postprocess warm %.3f ms/frame\n",
         (double)(clock()-start)*1000.0/(CLOCKS_PER_SEC*30.0));
  free(perf.hdrRgb);free(perf.depth);free(perf.normalXyz);
  free(perf.velocityXy);free(perf.materialId);free(perfScratch);
 }
 free(f.hdrRgb);free(f.depth);free(f.normalXyz);free(f.velocityXy);
 free(f.materialId);free(input);free(expected);free(scratch);return 0;
}

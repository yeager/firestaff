#include "dm1_modern_scene.h"
#include <math.h>
#include <stdio.h>
#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); return 1; } } while (0)
#include <stdlib.h>
#include <time.h>

typedef struct Fixture {
 Dm1ModernFrame frame;
 Dm1ModernTemporalHistory history;
 float *scratch;
} Fixture;

static int init(Fixture *f,int width,int height){
 size_t pixels=(size_t)width*height;
 int x,y,c;
 f->frame.width=f->history.width=width;
 f->frame.height=f->history.height=height;
 f->frame.hdrRgb=(float *)calloc(pixels*3,sizeof(float));
 f->frame.depth=(float *)calloc(pixels,sizeof(float));
 f->frame.normalXyz=(float *)calloc(pixels*3,sizeof(float));
 f->frame.velocityXy=(float *)calloc(pixels*2,sizeof(float));
 f->frame.materialId=(uint16_t *)calloc(pixels,sizeof(uint16_t));
 f->history.hdrRgb=(float *)calloc(pixels*3,sizeof(float));
 f->history.depth=(float *)calloc(pixels,sizeof(float));
 f->history.normalXyz=(float *)calloc(pixels*3,sizeof(float));
 f->history.materialId=(uint16_t *)calloc(pixels,sizeof(uint16_t));
 f->scratch=(float *)calloc(pixels*3,sizeof(float));
 if(!f->frame.hdrRgb||!f->frame.depth||!f->frame.normalXyz||
    !f->frame.velocityXy||!f->frame.materialId||!f->history.hdrRgb||
    !f->history.depth||!f->history.normalXyz||!f->history.materialId||
    !f->scratch)return 0;
 for(y=0;y<height;y++)for(x=0;x<width;x++){
  size_t pixel=(size_t)y*width+x;
  f->frame.depth[pixel]=f->history.depth[pixel]=2.0f;
  f->frame.normalXyz[pixel*3]=f->history.normalXyz[pixel*3]=1.0f;
  for(c=0;c<3;c++){
   f->frame.hdrRgb[pixel*3+c]=((x*13+y*7+c*11)%41)/41.0f;
   f->history.hdrRgb[pixel*3+c]=((x*5+y*3+c*17)%47)/47.0f;
  }
 }
 f->history.valid=1;
 return 1;
}

static void release(Fixture *f){
 free(f->frame.hdrRgb);free(f->frame.depth);free(f->frame.normalXyz);
 free(f->frame.velocityXy);free(f->frame.materialId);
 free(f->history.hdrRgb);free(f->history.depth);
 free(f->history.normalXyz);free(f->history.materialId);free(f->scratch);
}

int main(void){
 Fixture fast={0},reference={0},swap={0},fractional={0},perf={0};
 int x,y,c;
 CHECK(init(&fast,1024,3)&&init(&reference,1025,3));
 CHECK(dm1_modern_temporal_resolve(&fast.frame,&fast.history,fast.scratch,0.83f));
 CHECK(dm1_modern_temporal_resolve(&reference.frame,&reference.history,reference.scratch,0.83f));
 for(y=0;y<3;y++)for(x=0;x<1023;x++)for(c=0;c<3;c++){
  float a=fast.frame.hdrRgb[((size_t)y*1024+x)*3+c];
  float b=reference.frame.hdrRgb[((size_t)y*1025+x)*3+c];
  CHECK(a==b);
 }
 CHECK(init(&swap,3,3));
 for(int pixel=0;pixel<9;pixel++){
  swap.frame.materialId[pixel]=swap.history.materialId[pixel]=1;
  swap.frame.hdrRgb[pixel*3]=0.9f;
  swap.history.hdrRgb[pixel*3]=0.9f;
 }
 swap.frame.materialId[4]=2;
 swap.frame.hdrRgb[4*3]=0.4f;
 swap.frame.hdrRgb[3*3]=0.3f;
 CHECK(dm1_modern_temporal_resolve(&swap.frame,&swap.history,swap.scratch,0.83f));
 CHECK(swap.frame.hdrRgb[4*3]==0.4f&&swap.history.materialId[4]==2);
 swap.frame.hdrRgb[4*3]=0.5f;
 swap.frame.hdrRgb[3*3]=0.3f;
 CHECK(dm1_modern_temporal_resolve(&swap.frame,&swap.history,swap.scratch,0.83f));
 CHECK(swap.frame.hdrRgb[4*3]<0.5f);
 CHECK(init(&fractional,3,3));
 for(int trial=0;trial<5;trial++){
  const float values[4]={0.1f,0.3f,0.7f,0.9f};
  const int taps[4]={0,1,3,4};
  for(int pixel=0;pixel<9;pixel++){
   fractional.frame.hdrRgb[pixel*3]=pixel==0?0.0f:1.0f;
   fractional.history.materialId[pixel]=fractional.frame.materialId[pixel]=1;
   fractional.history.depth[pixel]=2.0f;
   fractional.history.normalXyz[pixel*3]=1.0f;
  }
  fractional.frame.hdrRgb[4*3]=0.2f;
  fractional.frame.velocityXy[4*2]=fractional.frame.velocityXy[4*2+1]=0.5f;
  for(int tap=0;tap<4;tap++)
   fractional.history.hdrRgb[taps[tap]*3]=values[tap];
  if(trial==1)fractional.history.materialId[4]=2;
  if(trial==2)fractional.history.depth[4]=5.0f;
  if(trial==3)fractional.history.normalXyz[4*3]=-1.0f;
  if(trial==4)fractional.history.depth[4]=NAN;
  CHECK(dm1_modern_temporal_resolve(&fractional.frame,&fractional.history,
                                    fractional.scratch,0.8f));
  CHECK(fabsf(fractional.frame.hdrRgb[4*3]-(trial?0.3f:0.44f))<0.0001f);
 }
 CHECK(init(&perf,448,272));
 {
  Fixture detailFrame={0};
  static uint8_t detail[224*136],priorDetail[224*136];
  const int width=448,center=100*448+100;
  const int taps[4]={99*448+99,99*448+100,100*448+99,100*448+100};
  const float values[4]={0.1f,0.3f,0.7f,0.9f};
  CHECK(init(&detailFrame,width,272));
  for(int i=0;i<width*272;i++){
   detailFrame.frame.materialId[i]=detailFrame.history.materialId[i]=1;
   detailFrame.frame.hdrRgb[i*3]=1.0f;
  }
  detailFrame.frame.hdrRgb[center*3]=0.2f;
  detailFrame.frame.hdrRgb[(center-1)*3]=0.0f;
  detailFrame.frame.velocityXy[center*2]=0.5f;
  detailFrame.frame.velocityXy[center*2+1]=0.5f;
  for(int i=0;i<4;i++)detailFrame.history.hdrRgb[taps[i]*3]=values[i];
  for(size_t i=0;i<sizeof(detail);i++)detail[i]=priorDetail[i]=128;
  priorDetail[50*224+50]=160;
  CHECK(dm1_modern_temporal_resolve_source_detail(&detailFrame.frame,
      &detailFrame.history,detailFrame.scratch,0.8f,detail,priorDetail));
  CHECK(fabsf(detailFrame.frame.hdrRgb[center*3]-0.3f)<0.0001f);
  CHECK(priorDetail[50*224+50]==128);
  release(&detailFrame);
 }
 {
  uint16_t *materialHistory=perf.history.materialId;
  clock_t start=clock();
  for(int run=0;run<30;run++)
   CHECK(dm1_modern_temporal_resolve(&perf.frame,&perf.history,perf.scratch,0.85f));
  printf("CPU TAA material history warm %.3f ms/frame\n",
         (double)(clock()-start)*1000.0/(CLOCKS_PER_SEC*30.0));
  perf.history.materialId=NULL;
  start=clock();
  for(int run=0;run<30;run++)
   CHECK(dm1_modern_temporal_resolve(&perf.frame,&perf.history,perf.scratch,0.85f));
  printf("CPU TAA legacy history warm %.3f ms/frame\n",
         (double)(clock()-start)*1000.0/(CLOCKS_PER_SEC*30.0));
  perf.history.materialId=materialHistory;
 }
 release(&fast);release(&reference);release(&swap);release(&fractional);release(&perf);
 return 0;
}

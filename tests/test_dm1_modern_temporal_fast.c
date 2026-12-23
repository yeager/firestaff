#include "dm1_modern_scene.h"
#include <stdio.h>
#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); return 1; } } while (0)
#include <stdlib.h>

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
 f->history.hdrRgb=(float *)calloc(pixels*3,sizeof(float));
 f->history.depth=(float *)calloc(pixels,sizeof(float));
 f->history.normalXyz=(float *)calloc(pixels*3,sizeof(float));
 f->scratch=(float *)calloc(pixels*3,sizeof(float));
 if(!f->frame.hdrRgb||!f->frame.depth||!f->frame.normalXyz||
    !f->frame.velocityXy||!f->history.hdrRgb||!f->history.depth||
    !f->history.normalXyz||!f->scratch)return 0;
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
 free(f->frame.velocityXy);free(f->history.hdrRgb);free(f->history.depth);
 free(f->history.normalXyz);free(f->scratch);
}

int main(void){
 Fixture fast={0},reference={0};
 int x,y,c;
 CHECK(init(&fast,512,3)&&init(&reference,513,3));
 CHECK(dm1_modern_temporal_resolve(&fast.frame,&fast.history,fast.scratch,0.83f));
 CHECK(dm1_modern_temporal_resolve(&reference.frame,&reference.history,reference.scratch,0.83f));
 for(y=0;y<3;y++)for(x=0;x<511;x++)for(c=0;c<3;c++){
  float a=fast.frame.hdrRgb[((size_t)y*512+x)*3+c];
  float b=reference.frame.hdrRgb[((size_t)y*513+x)*3+c];
  CHECK(a==b);
 }
 release(&fast);release(&reference);
 return 0;
}

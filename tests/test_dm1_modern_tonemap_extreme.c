#include "dm1_modern_scene.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if(!(x)) { fprintf(stderr,"FAIL %s:%d: %s\n", \
    __FILE__,__LINE__,#x);return 1; } } while(0)

static uint8_t prior_finite_curve(float value){
 float v=fmaxf(0.0f,value);
 float mapped=(v*(2.51f*v+0.03f))/(v*(2.43f*v+0.59f)+0.14f);
 if(mapped<0.0f)mapped=0.0f;
 if(mapped>1.0f)mapped=1.0f;
 return (uint8_t)(powf(mapped,1.0f/2.2f)*255.0f+0.5f);
}

int main(void){
 float hdr[6*3]={
     0.0f,0.02f,0.18f,
     1.0f,4.0f,7.99f,
     8.0f,12.0f,100.0f,
     1.0e20f,INFINITY,NAN,
     -INFINITY,-1.0f,0.5f,
     0.1f,0.5f,2.0f};
 uint8_t rgba[6*4];
 Dm1ModernFrame frame={0};
 int i,c;
 frame.width=6;frame.height=1;frame.hdrRgb=hdr;
 memset(rgba,0xa5,sizeof(rgba));
 CHECK(!dm1_modern_tonemap_rgba8(&frame,rgba,6*4,NAN));
 CHECK(!dm1_modern_tonemap_rgba8(&frame,rgba,6*4,INFINITY));
 for(i=0;i<6*4;i++)CHECK(rgba[i]==0xa5);
 CHECK(dm1_modern_tonemap_rgba8(&frame,rgba,6*4,1.0f));
 for(i=0;i<6;i++){
  CHECK(rgba[i*4+3]==255);
  for(c=0;c<3;c++){
   float value=hdr[i*3+c];
   if(isfinite(value)&&value>=0.0f&&value<8.0f)
    CHECK(rgba[i*4+c]==prior_finite_curve(value));
  }
 }
 CHECK(rgba[2*4]==255&&rgba[2*4+1]==255&&rgba[2*4+2]==255);
 CHECK(rgba[3*4]==255&&rgba[3*4+1]==255&&rgba[3*4+2]==0);
 CHECK(rgba[4*4]==0&&rgba[4*4+1]==0);
 return 0;
}

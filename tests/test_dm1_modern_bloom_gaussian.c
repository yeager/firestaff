#include "dm1_modern_scene.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if(!(x)) { fprintf(stderr,"FAIL %s:%d: %s\n", \
    __FILE__,__LINE__,#x);return 1; } } while(0)

int main(void){
 enum { W=7,H=7,N=W*H };
 float hdr[N*3]={0},depth[N]={0},normal[N*3]={0};
 float velocity[N*2]={0},scratch[N*3];
 uint16_t ids[N]={0};
 Dm1ModernFrame frame={W,H,hdr,depth,normal,velocity,ids};
 Dm1ModernPostFx post={0};
 int x,y;
 post.bloomStrength=0.12f;post.bloomThreshold=1.0f;
 for(y=0;y<H;y++)for(x=0;x<W;x++)depth[y*W+x]=1.0f;
 for(x=0;x<3;x++)hdr[(3*W+3)*3+x]=4.0f;
 CHECK(dm1_modern_postprocess(&frame,scratch,&post));
 CHECK(hdr[(3*W+3)*3]==4.0f);
 CHECK(fabsf(hdr[(3*W+2)*3]-0.12f)<0.00001f);
 CHECK(hdr[(2*W+2)*3]==0.0f);
 memset(hdr,0,sizeof(hdr));
 for(x=0;x<3;x++)hdr[(3*W+3)*3+x]=4.0f;
 post.gaussianBloom=1;
 CHECK(dm1_modern_postprocess(&frame,scratch,&post));
 CHECK(fabsf(hdr[(3*W+3)*3]-4.12f)<0.00001f);
 CHECK(fabsf(hdr[(3*W+2)*3]-0.06f)<0.00001f);
 CHECK(fabsf(hdr[(2*W+2)*3]-0.03f)<0.00001f);
 {
  float added=0.0f;
  for(x=0;x<N;x++)added+=hdr[x*3];
  CHECK(fabsf(added-4.48f)<0.0001f);
 }
 return 0;
}

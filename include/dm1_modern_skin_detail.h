#ifndef DM1_MODERN_SKIN_DETAIL_H
#define DM1_MODERN_SKIN_DETAIL_H

#include <math.h>
#include <stdint.h>

/* The anatomical Vexirk has separate face and hand groups. Other dark
 * surfaces share their material slots and retain their own finishes. */
static inline int dm1_modern_vexirk_skin(int type,unsigned count,
                                        unsigned index,unsigned material){
    return type==14 && count==4055u &&
        ((material==2u && index>=84u && index<1176u) ||
         (material==1u && index>=2779u && index<3465u));
}

static inline float dm1_skin_hash(int x,int y){
    uint32_t h=(uint32_t)x*0x8da6b343u ^ (uint32_t)y*0xd8163841u;
    h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;h^=h>>16;
    return (float)(h&0x00ffffffu)*(1.0f/16777215.0f);
}
static inline float dm1_skin_noise(float x,float y,float *dx,float *dy){
    int ix=(int)floorf(x),iy=(int)floorf(y);
    float u=x-ix,v=y-iy,fu=u*u*(3.0f-2.0f*u),fv=v*v*(3.0f-2.0f*v);
    float a=dm1_skin_hash(ix,iy),b=dm1_skin_hash(ix+1,iy);
    float c=dm1_skin_hash(ix,iy+1),d=dm1_skin_hash(ix+1,iy+1);
    float lo=a+(b-a)*fu,hi=c+(d-c)*fu;
    *dx=2.0f*6.0f*u*(1.0f-u)*((b-a)*(1.0f-fv)+(d-c)*fv);
    *dy=2.0f*6.0f*v*(1.0f-v)*(hi-lo);
    return 2.0f*(lo+(hi-lo)*fv)-1.0f;
}
/* Irregular shallow relief at two pore scales and a broader pigment scale. */
static inline float dm1_modern_skin_detail(float u,float v,float *dx,float *dy){
    float ax,ay,bx,by,cx,cy;
    float a=dm1_skin_noise(u*74.0f,v*74.0f,&ax,&ay);
    float b=dm1_skin_noise(u*153.0f+17.0f,v*153.0f+31.0f,&bx,&by);
    float c=dm1_skin_noise(u*23.0f+9.0f,v*23.0f+4.0f,&cx,&cy);
    *dx=0.018f*ax+0.008f*bx;
    *dy=0.018f*ay+0.008f*by;
    return 0.35f*a+0.15f*b+0.30f*c;
}
#endif

#ifndef DM1_MODERN_MAIL_DETAIL_H
#define DM1_MODERN_MAIL_DETAIL_H

#include <math.h>

/* Two staggered rows of interlocking rings, in the garment's UV space.
 * The derivatives are tangent-space slopes for the shared CPU/GL relief. */
static inline float dm1_mail_ring_detail(float u,float v,float *dx,float *dy)
{
    float best=0.0f,gx=0.0f,gy=0.0f;
    for(int layer=0;layer<2;layer++){
        float x=u*28.0f+0.5f*layer,y=v*10.0f+0.5f*layer;
        x-=floorf(x+0.5f);y-=floorf(y+0.5f);
        float r=sqrtf(x*x+1.35f*y*y);
        float d=(r-0.32f)/0.09f,h=expf(-d*d);
        if(h>best){
            best=h;
            float slope=r>0.00001f?-2.0f*d*h/0.09f/r:0.0f;
            gx=slope*x;gy=slope*1.35f*y;
        }
    }
    *dx=gx*0.055f;*dy=gy*0.055f;
    return best;
}

#endif

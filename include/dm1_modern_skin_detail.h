#ifndef DM1_MODERN_SKIN_DETAIL_H
#define DM1_MODERN_SKIN_DETAIL_H

#include <math.h>

/* The anatomical Vexirk has separate face and hand groups. Other dark
 * surfaces share their material slots and retain their own finishes. */
static inline int dm1_modern_vexirk_skin(int type,unsigned count,
                                        unsigned index,unsigned material){
    return type==14 && count==4055u &&
        ((material==2u && index>=84u && index<1176u) ||
         (material==1u && index>=2779u && index<3545u));
}

/* Shallow, irregular skin relief in the authored planar coordinates.
 * The low amplitude keeps pores from reading as engraved lines. */
static inline float dm1_modern_skin_detail(float u,float v,float *dx,float *dy){
    float a=91.0f*u+1.7f*sinf(31.0f*v+7.0f*u);
    float b=113.0f*v+1.3f*sinf(27.0f*u-9.0f*v);
    float c=173.0f*u-139.0f*v+0.8f*sinf(43.0f*v);
    float sa=sinf(a),sb=sinf(b);
    *dx=0.052f*cosf(a)*sb+0.018f*cosf(c);
    *dy=0.052f*sa*cosf(b)-0.014f*cosf(c);
    return 0.55f*sa*sb+0.25f*sinf(c);
}
#endif

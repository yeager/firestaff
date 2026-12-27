#ifndef DM1_MODERN_CLOTH_DETAIL_H
#define DM1_MODERN_CLOTH_DETAIL_H

#include <math.h>

/* Warp and weft in the garment UVs. Slopes perturb the tangent normal. */
static inline float dm1_cloth_weave(float u,float v,float *dx,float *dy)
{
    float a=251.3274123f*u,b=100.5309649f*v;
    float sa=sinf(a),sb=sinf(b);
    *dx=0.16f*cosf(a)*sb;
    *dy=0.16f*sa*cosf(b);
    return sa*sb;
}

#endif

#ifndef DM1_MODERN_CLOTH_DETAIL_H
#define DM1_MODERN_CLOTH_DETAIL_H

#include <math.h>

/* The fine G523 silk scatters light from both faces. Front and back
 * cosines each integrate to pi over a sphere, the constant to 4*pi.
 * 0.44 + 0.16 + 4*0.10 = 1, conserving the diffuse lighting budget. */
static inline float dm1_silk_diffuse(float nl)
{
    return 0.44f*fmaxf(nl,0.0f)+0.16f*fmaxf(-nl,0.0f)+0.10f;
}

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

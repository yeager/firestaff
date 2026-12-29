#ifndef CSB_V22_SHADOW_CULL_H
#define CSB_V22_SHADOW_CULL_H

#include <math.h>

/* Bounds include every receiver vertex, including extended limbs.
 * The shader rejects a proxy outside the light-to-point XZ rectangle
 * enlarged by its maximum penumbra. Test the union of those rectangles
 * for the whole receiver before uploading its candidate mask. */
typedef struct CSB_V22_ShadowReceiverBounds {
    float min_x, max_x, min_z, max_z;
} CSB_V22_ShadowReceiverBounds;

static inline int csb_v22_shadow_may_reach_receiver(
    const float proxy[4], const float light[3],
    const CSB_V22_ShadowReceiverBounds *receiver)
{
    float margin=proxy[2]*1.65f+0.0001f;
    return !(proxy[0]+margin<fminf(light[0],receiver->min_x) ||
             proxy[0]-margin>fmaxf(light[0],receiver->max_x) ||
             proxy[1]+margin<fminf(light[2],receiver->min_z) ||
             proxy[1]-margin>fmaxf(light[2],receiver->max_z));
}

#endif

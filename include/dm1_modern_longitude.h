#ifndef DM1_MODERN_LONGITUDE_H
#define DM1_MODERN_LONGITUDE_H

#include <math.h>

/* At either vertical pole the azimuth is arbitrary. Match the GLSL
 * center column even when transformed coordinates carry negative zero. */
static inline float dm1_modern_longitude(float x, float z)
{
    if (x == 0.0f && z == 0.0f) return 0.5f;
    return atan2f(z, x) / 6.2831853f + 0.5f;
}

#endif

#include "csb_v22_brdf_lut.h"

#include <math.h>
#include <stdio.h>

int main(void)
{
    float lut[CSB_V22_BRDF_LUT_FLOATS];
    float saved;
    int i;
    if (!csb_v22_brdf_lut_build(lut, CSB_V22_BRDF_LUT_FLOATS))
        return 1;
    for (i = 0; i < CSB_V22_BRDF_LUT_FLOATS; i += 2)
        if (!isfinite(lut[i]) || !isfinite(lut[i + 1]) ||
            lut[i] < 0.0f || lut[i + 1] < 0.0f ||
            lut[i] + lut[i + 1] > 1.01f)
            return 2;
    /* A mirror at near-normal incidence retains its reflected energy;
     * a very rough dielectric sends less energy in that one direction. */
    if (lut[63 * 2] < 0.99f || lut[63 * 2 + 1] > 0.01f ||
        lut[(63 * CSB_V22_BRDF_LUT_SIZE + 63) * 2] > 0.5f)
        return 3;
    saved = lut[0];
    if (csb_v22_brdf_lut_build(lut, CSB_V22_BRDF_LUT_FLOATS - 1) ||
        lut[0] != saved)
        return 4;
    puts("CSB V2.2 BRDF LUT: finite bounded GGX, mirror and rough limits, short-buffer preservation pass");
    return 0;
}

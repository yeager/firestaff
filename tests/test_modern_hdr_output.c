#include "modern_hdr_output.h"
#include <stdio.h>

int main(void)
{
    const unsigned char white[4] = {255,255,255,255};
    const unsigned char gray[4] = {128,128,128,255};
    const float bright[3] = {8.0f,4.0f,2.0f};
    const float invalid[3] = {NAN, INFINITY, -1.0f};
    float out[4];
    modern_hdr_pixel(gray, NULL, 1, 4, out);
    if (fabsf(out[0] - 0.21586f) > 0.0001f || out[3] != 1) return 1;
    modern_hdr_pixel(white, bright, 1, 1, out);
    if (out[0] != 1 || out[1] != 1 || out[2] != 1) return 1;
    modern_hdr_pixel(white, bright, 1, 4, out);
    if (!(out[0] > out[1] && out[1] > out[2] && out[2] > 1 && out[0] <= 4)) return 1;
    modern_hdr_pixel(gray, invalid, 1, 4, out);
    if (!isfinite(out[0]) || fabsf(out[0] - 0.21586f) > 0.0001f) return 1;
    puts("Modern HDR output transfer and headroom checks passed");
    return 0;
}

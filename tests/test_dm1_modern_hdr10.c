#include "dm1_modern_hdr10.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

int main(void)
{
    float rgb[3] = {0.25f, 1.0f, 4.0f}, out[3];
    dm1_modern_hdr_linear_rgb(rgb, 1.0f, 4.0f, out);
    assert(out[2] > 1.0f && out[2] < 4.0f);
    assert(fabsf(out[0] / out[2] - 0.0625f) < 0.00001f);
    dm1_modern_hdr_linear_rgb(rgb, 1.0f, 1.0f, out);
    assert(fabsf(out[2] - 1.0f) < 0.00001f);
    rgb[0] = 0.2f; rgb[1] = 0.5f; rgb[2] = 1.0f;
    dm1_modern_hdr_linear_rgb(rgb, 1.0f, 4.0f, out);
    for (int i = 0; i < 3; ++i) assert(fabsf(out[i] - rgb[i]) < 0.00001f);
    assert(dm1_modern_srgb8_linear(0) == 0.0f);
    assert(fabsf(dm1_modern_srgb8_linear(255) - 1.0f) < 0.00001f);
    assert(fabsf(dm1_modern_srgb8_linear(128) - 0.21586f) < 0.0001f);
    return 0;
}

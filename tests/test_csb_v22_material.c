#include "csb_v22_material.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void)
{
    uint8_t palette[256][3] = {{0}};
    uint8_t indices[2] = {0, 1};
    CSB_V22_MaterialPixel pixels[2];
    palette[1][0] = 63;
    palette[1][1] = 32;
    assert(csb_v22_material_from_indexed(indices, 2, 1, palette, pixels, 2));
    assert(pixels[0].albedo_linear[0] == 0.0f);
    assert(pixels[1].albedo_linear[0] == 1.0f);
    assert(pixels[1].albedo_linear[1] > 0.2f &&
           pixels[1].albedo_linear[1] < 0.3f);
    assert(pixels[1].normal[2] == 1.0f);
    assert(pixels[1].roughness == 1.0f && pixels[1].metallic == 0.0f);
    assert(!csb_v22_material_from_indexed(indices, 2, 2, palette, pixels, 2));
    assert(!csb_v22_material_from_indexed(indices, (size_t)-1, 2,
                                          palette, pixels, 2));
    puts("csb_v22_material: 8 checks passed");
    return 0;
}

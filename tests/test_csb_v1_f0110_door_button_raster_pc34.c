#include "csb_v1_viewport_f0110_door_button_pc34_compat.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include <stdio.h>
#include <string.h>

/* F0675/M078 scales the bitmap first. F0791 then clips it to G0208.
 * F0129 uses 6.6 steps based on the scaled bitmap, not the clip width. */
int main(void)
{
    static const int sx3[] = {1, 3, 5, 7, 10, 12};
    static const int sy3[] = {1, 3, 5, 7};
    static const int sx2[] = {0, 2, 3, 5, 7, 8, 10, 11, 13, 15};
    static const int sy2[] = {0, 2, 3, 5, 6, 8};
    uint8_t src[16 * 9], dst[224 * 136];
    int i, x, y, failures = 0;
    const uint8_t *map3 = dm1_v1_viewport_get_door_button_palette_remap_pc34(DM1_VIEW_DOOR_BUTTON_D3R);
    const uint8_t *map2 = dm1_v1_viewport_get_door_button_palette_remap_pc34(DM1_VIEW_DOOR_BUTTON_D2C);
    if (!map3 || !map2) return 2;
    /* F0110 publishes C05 only for the native D1C button. D2/D3
     * projections remain visible without changing the clickable zone. */
    for (i = 0; i < DM1_VIEW_DOOR_BUTTON_COUNT; ++i) {
        CSB_V1_ViewportDoorButtonPlanPc34 plan;
        csb_v1_viewport_f0110_door_button_plan_pc34(1, i, &plan);
        if (!plan.valid || plan.is_clickable != (i == DM1_VIEW_DOOR_BUTTON_D1C))
            ++failures;
    }
    for (i = 0; i < 16 * 9; ++i) src[i] = (uint8_t)((i % 16 + 3 * (i / 16)) % 10);
    memset(dst, 0x55, sizeof(dst));
    if (csb_v1_viewport_f0110_door_button_raster_pc34(src, 16, 9,
            DM1_VIEW_DOOR_BUTTON_D3R, dst, 224, 224, 136) != 24) ++failures;
    for (y = 0; y < 4; ++y) for (x = 0; x < 6; ++x) {
        uint8_t expected = 0x10 | map3[src[sy3[y] * 16 + sx3[x]]];
        if (dst[(41+y)*224+199+x] != expected) ++failures;
    }
    memset(dst, 0x55, sizeof(dst));
    if (csb_v1_viewport_f0110_door_button_raster_pc34(src, 16, 9,
            DM1_VIEW_DOOR_BUTTON_D2C, dst, 224, 224, 136) != 60) ++failures;
    for (y = 0; y < 6; ++y) for (x = 0; x < 12; ++x) {
        uint8_t expected = x < 10 ? (uint8_t)(0x10 | map2[src[sy2[y]*16+sx2[x]]]) : 0x55;
        if (dst[(42+y)*224+144+x] != expected) ++failures;
    }
    memset(dst, 0x55, sizeof(dst));
    src[0] = 10;
    if (csb_v1_viewport_f0110_door_button_raster_pc34(src, 16, 9,
            DM1_VIEW_DOOR_BUTTON_D1C, dst, 224, 224, 136) != 143 ||
        dst[44*224+160] != 0x55 || dst[44*224+161] != (0x10 | src[1])) ++failures;
    printf("F0110 source-scale raster failures=%d\n", failures);
    return failures ? 1 : 0;
}

#include "dm1_v1_viewport_3d_pc34_compat.h"
#include <stdio.h>
#include <string.h>

/* ReDMCSB BLTSHRNK.C F0129/F0720/F0721 initialize each 6.6 axis
 * accumulator at half its integer step. F0675 flips the scaled bitmap. */
int main(void)
{
    uint8_t src[7 * 5], dst[6 * 4], palette[16];
    static const uint8_t centered[6] = {8, 10, 12, 22, 24, 26};
    static const uint8_t legacy[6] = {0, 2, 4, 14, 16, 18};
    int i, x, y, failures = 0;
    for (i = 0; i < 35; ++i) src[i] = (uint8_t)i;
    memset(dst, 0x55, sizeof(dst));
    if (dm1_v1_viewport_3d_blit_wall_ornament_redmcsb_pc34(
            dst, 6, 4, 6, 1, 1, 3, 2, src, 7, 5, 7, 0, 0,
            14, 14, -1, 0, NULL) != 6) ++failures;
    for (y = 0; y < 2; ++y) for (x = 0; x < 3; ++x)
        if (dst[(y+1)*6+x+1] != centered[y*3+x]) ++failures;
    if (dst[0] != 0x55 || dst[1*6+4] != 0x55) ++failures;
    memset(dst, 0x55, sizeof(dst));
    if (dm1_v1_viewport_3d_blit_wall_ornament_pc34(
            dst, 6, 4, 6, 1, 1, 3, 2, src, 7, 5, 7, 0, 0,
            14, 14, -1, 0, NULL) != 6) ++failures;
    for (y = 0; y < 2; ++y) for (x = 0; x < 3; ++x)
        if (dst[(y+1)*6+x+1] != legacy[y*3+x]) ++failures;
    for (i = 0; i < 16; ++i) palette[i] = (uint8_t)(15-i);
    memset(dst, 0x55, sizeof(dst));
    /* Flip the full 3-wide derived bitmap, then clip to a 2-wide zone.
     * Sampled source x positions are 5,3 and source y positions 1,3. */
    if (dm1_v1_viewport_3d_blit_wall_ornament_redmcsb_pc34(
            dst, 6, 4, 6, 1, 1, 2, 2, src, 7, 5, 7, 0, 0,
            14, 14, 10, 1, palette) != 3) ++failures;
    /* Source values 12,10,26,24; 10 is transparent. */
    if (dst[7] != 3 || dst[8] != 0x55 ||
        dst[13] != 5 || dst[14] != 7 || dst[9] != 0x55) ++failures;
    printf("F0129 sampling failures=%d\n", failures);
    return failures ? 1 : 0;
}

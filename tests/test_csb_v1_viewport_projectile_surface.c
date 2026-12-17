#include "csb_v1_viewport_surface_pc34_compat.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    static uint8_t page[320 * 200], expected[320 * 200];
    const uint8_t sprite[8] = {1, 2, 3, 4, 5, 10, 7, 8};
    uint8_t *viewport = NULL;
    int stride = 0;
    memset(page, 0xee, sizeof(page));
    memset(expected, 0xee, sizeof(expected));
    if (!csb_v1_viewport_screen_surface_pc34(
            page, sizeof(page), 320, 200, &viewport, &stride)) return 1;
    /* C2944: center X=66, bottom Y=47; the sprite is 4x2. */
    expected[(33 + 46) * 320 + 48 + 64] = 4;
    expected[(33 + 46) * 320 + 48 + 65] = 3;
    expected[(33 + 46) * 320 + 48 + 66] = 2;
    expected[(33 + 46) * 320 + 48 + 67] = 1;
    expected[(33 + 47) * 320 + 48 + 64] = 8;
    expected[(33 + 47) * 320 + 48 + 65] = 7;
    expected[(33 + 47) * 320 + 48 + 67] = 5;
    if (!csb_v1_viewport_surface_blit_projectile_pc34(
            viewport, stride, sprite, 4, 2, 64, 46, 4, 2, 1) ||
        memcmp(page, expected, sizeof(page)) != 0) {
        fprintf(stderr, "Projectile viewport origin or surrounding pixels differ\n");
        return 2;
    }
    /* A clipped sprite must not touch the next screen column or HUD row. */
    memset(page, 0xee, sizeof(page));
    memset(expected, 0xee, sizeof(expected));
    expected[(33 + 135) * 320 + 48 + 223] = 1;
    if (!csb_v1_viewport_surface_blit_projectile_pc34(
            viewport, stride, sprite, 4, 2, 223, 135, 4, 2, 0) ||
        memcmp(page, expected, sizeof(page)) != 0) return 3;
    if (csb_v1_viewport_surface_blit_projectile_pc34(
            viewport, 223, sprite, 4, 2, 0, 0, 4, 2, 0)) return 4;
    puts("PASS: CSB projectile local viewport, flip, C10 and clipping");
    return 0;
}

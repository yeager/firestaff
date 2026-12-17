#include "csb_v1_viewport_surface_pc34_compat.h"
#include "dm1_v1_projectile_explosion_render_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int check_raster(int x, int y, int w, int h, int flip)
{
    static unsigned char page[320 * 200], expected[320 * 200];
    unsigned char sprite[64];
    memset(sprite, 3, sizeof(sprite));
    memset(page, 0xee, sizeof(page));
    memset(expected, 0xee, sizeof(expected));
    for (int dy = 0; dy < h; ++dy) {
        for (int dx = 0; dx < w; ++dx) {
            int px = x + dx, py = y + dy;
            if (px >= 0 && px < 224 && py >= 0 && py < 136)
                expected[(33 + py) * 320 + px] = 3;
        }
    }
    return csb_v1_viewport_surface_blit_projectile_pc34(
        page + 33 * 320, 320, sprite, 8, 8, x, y, w, h, flip) &&
        memcmp(page, expected, sizeof(page)) == 0;
}

int main(void)
{
    int failures = 0;
    DM1_ProjectileSpriteBlitPlan p;
    DM1_ThrownObjectProjectileBlitPlanPc34 q;
    /* C2900 row 8, cell 2 has anchor (148,47). F0791 receives
     * the local F0128 aperture. DUNVIEW.C:5635-5900. */
    if (!dm1_v1_projectile_sprite_blit_plan_for_energy(
            &p, 454, 2, 2, 1, 8, 0, 0, 224, 136,
            0, 33, 224, 136, 8, 8, -1, 255) ||
        p.draw_x != 148 - p.draw_w / 2 ||
        p.draw_y != 47 - p.draw_h / 2 ||
        !check_raster(p.draw_x, p.draw_y, p.draw_w, p.draw_h, p.flip_flags)) {
        fprintf(stderr, "C14 local projectile plan mismatch\n");
        ++failures;
    }
    if (!dm1_v1_thrown_object_projectile_blit_plan_pc34(
            &q, 537, 38, 2, 2, 0, 8, 0, 0, 224, 136, 8, 8) ||
        q.draw_x != 148 - q.draw_w / 2 ||
        q.draw_y != 47 - q.draw_h + 1 ||
        !check_raster(q.draw_x, q.draw_y, q.draw_w, q.draw_h, q.use_mirror)) {
        fprintf(stderr, "C14 object local projectile plan mismatch\n");
        ++failures;
    }
    if (failures) return 1;
    puts("PASS: CSB local C2900 projectile plans and viewport raster");
    return 0;
}

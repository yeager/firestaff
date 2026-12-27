#include "csb_v22_wall_contact.h"
#include "csb_v22_wide_draw_packet.h"

#include <math.h>
#include <string.h>

static void mark(uint32_t *words, int x, int z, unsigned edge)
{
    if (x < -16 || x > 16 || z < -4 || z > 0) return;
    unsigned cell = (unsigned)(-z * 33 + x + 16);
    words[cell / 8u] |= edge << ((cell % 8u) * 4u);
}

int csb_v22_wall_contact_build(const CSB_V22_DrawWall *walls, int count,
                               uint32_t words[CSB_V22_CONTACT_WORDS])
{
    uint32_t next[CSB_V22_CONTACT_WORDS] = {0};
    const float epsilon = 0.0001f;
    if (!words || count < 0 || count > CSB_V22_WIDE_MAX_WALLS ||
        (count && !walls)) return 0;
    for (int i = 0; i < count; ++i) {
        const CSB_V22_DrawWall *w = &walls[i];
        if (!isfinite(w->x0) || !isfinite(w->x1) || !isfinite(w->z0) ||
            !isfinite(w->z1) || !isfinite(w->bottom) || !isfinite(w->top))
            return 0;
        if (w->masked || w->bottom > epsilon || w->top < 1.0f-epsilon ||
            w->x0 < -17.0f || w->x0 > 17.0f || w->x1 < -17.0f || w->x1 > 17.0f ||
            w->z0 < -5.0f || w->z0 > 1.0f || w->z1 < -5.0f || w->z1 > 1.0f)
            continue;
        float dx = fabsf(w->x1-w->x0), dz = fabsf(w->z1-w->z0);
        float x = 0.5f*(w->x0+w->x1), z = 0.5f*(w->z0+w->z1);
        /* F0172 source squares are unit cells. Reject non-grid geometry
         * rather than inventing a contact along an aperture or stair. */
        if (fabsf(dx-1.0f) <= epsilon && dz <= epsilon &&
            fabsf(x-roundf(x)) <= epsilon &&
            fabsf(z-(floorf(z)+0.5f)) <= epsilon) {
            int cx = (int)roundf(x), near_cell = (int)floorf(z+0.5f);
            mark(next, cx, near_cell, 8u);
            mark(next, cx, near_cell-1, 4u);
        } else if (fabsf(dz-1.0f) <= epsilon && dx <= epsilon &&
            fabsf(z-roundf(z)) <= epsilon &&
            fabsf(x-(floorf(x)+0.5f)) <= epsilon) {
            int cz = (int)roundf(z), right_cell = (int)floorf(x+0.5f);
            mark(next, right_cell, cz, 1u);
            mark(next, right_cell-1, cz, 2u);
        }
    }
    memcpy(words, next, sizeof(next));
    return 1;
}

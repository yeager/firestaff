#include "csb_v22_wall_ubo.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

_Static_assert(CSB_V22_WIDE_MAX_WALLS == 372, "Review wide wall bound");
_Static_assert(CSB_V22_WALL_UBO_MAX_MASKS == 186, "Review door mask bound");
_Static_assert(sizeof(float) == 4, "GL float size");
_Static_assert(offsetof(CSB_V22_WallUBO, info) == 5952, "std140 info offset");
_Static_assert(offsetof(CSB_V22_WallUBO, masks) == 11904, "std140 mask offset");
_Static_assert(sizeof(CSB_V22_WallUBO) == CSB_V22_WALL_UBO_BYTES, "std140 block size");
_Static_assert(CSB_V22_WALL_UBO_BYTES <= 16384, "GL 3.3 minimum UBO size");

static int valid_uv(float v)
{
    return isfinite(v) && v >= 0.0f && v <= 1.0f;
}

int csb_v22_wall_ubo_pack(const CSB_V22_DrawWall *walls, int count,
                           CSB_V22_WallUBO *output)
{
    CSB_V22_WallUBO next;
    int mask_count = 0;
    if (!output || count < 0 || count > CSB_V22_WIDE_MAX_WALLS ||
        (count && !walls)) return 0;
    memset(&next, 0, sizeof(next));
    for (int i = 0; i < count; ++i) {
        const CSB_V22_DrawWall *wall = &walls[i];
        if (!isfinite(wall->x0) || !isfinite(wall->z0) ||
            !isfinite(wall->x1) || !isfinite(wall->z1) ||
            !isfinite(wall->bottom) || !isfinite(wall->top) ||
            wall->bottom >= wall->top ||
            (wall->x0 == wall->x1 && wall->z0 == wall->z1) ||
            (wall->masked != 0 && wall->masked != 1)) return 0;
        next.segments[i][0] = wall->x0;
        next.segments[i][1] = wall->z0;
        next.segments[i][2] = wall->x1;
        next.segments[i][3] = wall->z1;
        next.info[i][0] = wall->bottom;
        next.info[i][1] = wall->top;
        next.info[i][2] = -1.0f;
        if (wall->masked) {
            if (mask_count >= CSB_V22_WALL_UBO_MAX_MASKS ||
                !valid_uv(wall->u0) || !valid_uv(wall->v0) ||
                !valid_uv(wall->u1) || !valid_uv(wall->v1)) return 0;
            next.info[i][2] = (float)mask_count;
            next.masks[mask_count][0] = wall->u0;
            next.masks[mask_count][1] = wall->v0;
            next.masks[mask_count][2] = wall->u1;
            next.masks[mask_count][3] = wall->v1;
            ++mask_count;
        }
    }
    *output = next;
    return 1;
}

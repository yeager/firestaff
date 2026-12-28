#include "csb_v22_wall_ubo.h"
#include "csb_v22_torch_wall_mask.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    CSB_V22_DrawWall walls[CSB_V22_WIDE_MAX_WALLS] = {{0}};
    CSB_V22_WallUBO block, previous;
    for (int i = 0; i < CSB_V22_WIDE_MAX_WALLS; ++i) {
        CSB_V22_DrawWall *w = &walls[i];
        w->x0 = (float)i; w->z0 = -1; w->x1 = (float)i + 1; w->z1 = -2;
        w->bottom = 0; w->top = 1;
        w->masked = (i & 1);
        w->u0 = 0.8f; w->v0 = 0.7f; w->u1 = 0.2f; w->v1 = 0.1f;
    }
    assert(csb_v22_wall_ubo_pack(walls, CSB_V22_WIDE_MAX_WALLS, &block));
    int masks = 0;
    for (int i = 0; i < CSB_V22_WIDE_MAX_WALLS; ++i) {
        const CSB_V22_DrawWall *w = &walls[i];
        const float segment[4] = {w->x0,w->z0,w->x1,w->z1};
        const float uv[4] = {w->u0,w->v0,w->u1,w->v1};
        assert(!memcmp(block.segments[i], segment, sizeof(segment)));
        assert(block.info[i][0] == w->bottom && block.info[i][1] == w->top);
        if (w->masked) {
            assert(block.info[i][2] == (float)masks);
            assert(!memcmp(block.masks[masks++], uv, sizeof(uv)));
        } else assert(block.info[i][2] == -1.0f);
    }
    assert(masks == CSB_V22_WALL_UBO_MAX_MASKS);
    previous = block;
    walls[0].masked = 1; /* One more than the mask capacity. */
    assert(!csb_v22_wall_ubo_pack(walls, CSB_V22_WIDE_MAX_WALLS, &block));
    assert(!memcmp(&block, &previous, sizeof(block)));
    walls[0].masked = 0; walls[0].x0 = NAN;
    assert(!csb_v22_wall_ubo_pack(walls, 1, &block));
    assert(!memcmp(&block, &previous, sizeof(block)));
    walls[0].x0 = 0; walls[0].masked = 1; walls[0].u0 = 1.1f;
    assert(!csb_v22_wall_ubo_pack(walls, 1, &block));
    assert(!memcmp(&block, &previous, sizeof(block)));
    assert(!csb_v22_wall_ubo_pack(NULL, 1, &block));
    assert(!csb_v22_wall_ubo_pack(walls, CSB_V22_WIDE_MAX_WALLS + 1, &block));
    assert(csb_v22_wall_ubo_pack(NULL, 0, &block));
    {
        float lights[8] = {31.5f, 0, -1.5f, 1, 200.0f, 0, -1.5f, 1};
        float segments[CSB_V22_WIDE_MAX_WALLS * 4];
        uint32_t bits[CSB_V22_TORCH_MASK_LIGHTS][CSB_V22_TORCH_MASK_WORDS];
        for (int i = 0; i < CSB_V22_WIDE_MAX_WALLS; ++i) {
            segments[i*4] = (float)i;
            segments[i*4+1] = -1;
            segments[i*4+2] = (float)i + 1;
            segments[i*4+3] = -2;
        }
        csb_v22_torch_wall_masks(segments, CSB_V22_WIDE_MAX_WALLS, lights, 2, bits);
        assert(bits[0][0] & (UINT32_C(1) << 30));
        assert(bits[0][0] & (UINT32_C(1) << 31));
        assert(bits[0][1] & UINT32_C(1));
        assert(!(bits[0][3] & UINT32_C(1)));
        assert(bits[1][6] & (UINT32_C(1) << 8));
        assert(!bits[2][0]);
        csb_v22_torch_wall_masks(segments, CSB_V22_WIDE_MAX_WALLS + 1, lights, 2, bits);
        assert(!bits[0][0] && !bits[1][6]);
    }
    puts("Wall UBO: 372 segments, 186 reversible masks, bounds and atomic failure passed");
    return 0;
}

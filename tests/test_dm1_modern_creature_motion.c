/* Position changes in the CPU mesh consumed by both Modern renderers. */
#include "dm1_modern_creature_mesh.h"
#include "dm1_v1_creature_render_pc34_compat.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

_Static_assert(DM1_CREATURE_TYPE_COUNT == DM1_MODERN_CREATURE_TYPES,
               "Cover every PC34 creature");

static const float phases[] = {0, -0.52359878f, 0.52359878f, -1.57079633f, 1.57079633f};
enum { PHASE_COUNT = sizeof(phases) / sizeof(phases[0]) };
static DM1ModernCreatureMesh gait[PHASE_COUNT], half, strike, ordinary;

static int valid_pose(int type, const DM1ModernCreatureMesh *m)
{
    const DM1ModernCreatureMesh *rest = &gait[0];
    if (!m->vertexCount || m->vertexCount > DM1_MODERN_CREATURE_MAX_VERTICES ||
        !m->indexCount || m->indexCount > dm1_modern_creature_index_limit(type) ||
        m->indexCount % 3 || m->vertexCount != rest->vertexCount ||
        m->indexCount != rest->indexCount ||
        memcmp(m->indices, rest->indices, m->indexCount * sizeof(m->indices[0])))
        return 0;
    for (unsigned i = 0; i < m->indexCount; ++i)
        if (m->indices[i] >= m->vertexCount) return 0;
    for (unsigned i = 0; i < m->vertexCount; ++i) {
        const DM1ModernCreatureVertex *p = &m->vertices[i];
        float length2 = p->nx*p->nx + p->ny*p->ny + p->nz*p->nz;
        if (!isfinite(p->x) || !isfinite(p->y) || !isfinite(p->z) ||
            !isfinite(length2) || fabsf(length2 - 1.0f) > 0.01f ||
            p->material >= DM1_MODERN_CREATURE_MATERIALS)
            return 0;
    }
    return 1;
}

/* Count each indexed vertex once. Lighting changes, unused vertices and
 * rounding noise alone must never pass as motion. */
static unsigned displaced(const DM1ModernCreatureMesh *a,
                          const DM1ModernCreatureMesh *b, float threshold)
{
    unsigned char seen[DM1_MODERN_CREATURE_MAX_VERTICES] = {0};
    unsigned moved = 0;
    for (unsigned i = 0; i < a->indexCount; ++i) {
        unsigned j = a->indices[i];
        if (seen[j]) continue;
        seen[j] = 1;
        const DM1ModernCreatureVertex *p = &a->vertices[j], *q = &b->vertices[j];
        float x = p->x-q->x, y = p->y-q->y, z = p->z-q->z;
        if (x*x + y*y + z*z > threshold*threshold) ++moved;
    }
    return moved;
}

#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "%s (%d), phase %.4f, line %d failed %s\n", \
                dm1_modern_creature_name(type), type, phase, __LINE__, #expr); \
        return 0; \
    } \
} while (0)

static int check_motion(int type)
{
    for (int i = 0; i < PHASE_COUNT; ++i) {
        float phase = phases[i];
        CHECK(dm1_modern_creature_mesh_build_pose(type, phase, 0, &gait[i]));
        CHECK(valid_pose(type, &gait[i]));
        CHECK(dm1_modern_creature_mesh_build(type, phase, &ordinary));
        CHECK(valid_pose(type, &ordinary));
        CHECK(displaced(&ordinary, &gait[i], 0) == 0);
        CHECK(dm1_modern_creature_mesh_build_pose(type, phase, 0.5f, &half));
        CHECK(valid_pose(type, &half));
        CHECK(dm1_modern_creature_mesh_build_pose(type, phase, 1, &strike));
        CHECK(valid_pose(type, &strike));
        CHECK(displaced(&gait[i], &half, 0.0005f) >= 16);
        CHECK(displaced(&half, &strike, 0.0005f) >= 16);
        CHECK(displaced(&gait[i], &strike, 0.0005f) >= 16);
    }
    for (int i = 1; i < PHASE_COUNT; ++i) {
        float phase = phases[i];
        for (int j = 0; j < i; ++j)
            CHECK(displaced(&gait[i], &gait[j], 0.0005f) >= 16);
    }
    return 1;
}

int main(void)
{
    int passed = 0;
    for (int type = 0; type < DM1_CREATURE_TYPE_COUNT; ++type)
        passed += check_motion(type);
    printf("DM1 Modern gait and attack motion passed for %d/%d creatures\n",
           passed, DM1_CREATURE_TYPE_COUNT);
    return passed == DM1_CREATURE_TYPE_COUNT ? 0 : 1;
}

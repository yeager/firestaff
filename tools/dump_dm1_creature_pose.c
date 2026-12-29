/* Offline authoring bridge. Sample the native mesh, including imported
 * topology, pose fitting and all runtime joint adjustments. */
#include "dm1_modern_creature_mesh.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static DM1ModernCreatureMesh rest, posed;

int main(int argc, char **argv)
{
    char *end;
    if (argc != 2) {
        fprintf(stderr, "usage: dump_dm1_creature_pose TYPE\n");
        return 2;
    }
    long type = strtol(argv[1], &end, 10);
    if (end == argv[1] || *end || type < 0 || type >= DM1_MODERN_CREATURE_TYPES)
        return 2;
    if (!dm1_modern_creature_mesh_build_pose(type, 0, 0, &rest)) return 1;
    printf("{\"type\":%ld,\"name\":\"%s\",\"vertices\":[", type,
           dm1_modern_creature_name(type));
    for (unsigned i = 0; i < rest.vertexCount; ++i) {
        const DM1ModernCreatureVertex *p = &rest.vertices[i];
        printf("%s[%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%u]",
               i ? "," : "", p->x,p->y,p->z,p->nx,p->ny,p->nz,p->u,p->v,
               (unsigned)p->material);
    }
    printf("],\"indices\":[");
    for (unsigned i = 0; i < rest.indexCount; ++i)
        printf("%s%u", i ? "," : "", (unsigned)rest.indices[i]);
    printf("],\"colors\":[");
    for (int i = 0; i < DM1_MODERN_CREATURE_MATERIALS; ++i) {
        DM1ModernCreatureMaterial m;
        if (!dm1_modern_creature_material(type, i, &m)) return 1;
        printf("%s[%.9g,%.9g,%.9g]", i ? "," : "",
               m.baseColor[0],m.baseColor[1],m.baseColor[2]);
    }
    static const float samples[][2] = {
        {-1.57079633f,0}, {-0.52359878f,0}, {0.52359878f,0}, {1.57079633f,0},
        {0,0.5f}, {0,1}
    };
    printf("],\"samples\":[");
    for (unsigned k = 0; k < sizeof(samples)/sizeof(samples[0]); ++k) {
        float phase = samples[k][0], attack = samples[k][1];
        if (!dm1_modern_creature_mesh_build_pose(type, phase, attack, &posed) ||
            rest.vertexCount != posed.vertexCount || rest.indexCount != posed.indexCount ||
            memcmp(rest.indices, posed.indices, rest.indexCount * sizeof(rest.indices[0])))
            return 1;
        printf("%s{\"phase\":%.9g,\"attack\":%.9g,\"vertices\":[",
               k ? "," : "", phase, attack);
        for (unsigned i = 0; i < posed.vertexCount; ++i) {
            const DM1ModernCreatureVertex *p = &posed.vertices[i];
            printf("%s[%.9g,%.9g,%.9g,%.9g,%.9g,%.9g]",
                   i ? "," : "", p->x,p->y,p->z,p->nx,p->ny,p->nz);
        }
        printf("]}");
    }
    puts("]}");
    return ferror(stdout) ? 1 : 0;
}

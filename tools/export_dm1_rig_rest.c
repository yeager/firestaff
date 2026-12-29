/* Export the native assembled rest vertices in runtime index order.
 * Pipe one JSON record per creature to generate_dm1_runtime_rig.py. */
#include "dm1_modern_creature_mesh.h"
#include <stdio.h>
#include <stdlib.h>

static DM1ModernCreatureMesh mesh;
int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    int type = atoi(argv[1]);
    if (!dm1_modern_creature_mesh_build(type, 0, &mesh)) return 1;
    printf("{\"type\":%d,\"vertices\":[", type);
    for (unsigned i=0; i<mesh.vertexCount; ++i) {
        const DM1ModernCreatureVertex *v=mesh.vertices+i;
        printf("%s[%.9g,%.9g,%.9g]", i ? "," : "", v->x, v->y, v->z);
    }
    printf("],\"indices\":[");
    for (unsigned i=0; i<mesh.indexCount; ++i)
        printf("%s%u", i ? "," : "", (unsigned)mesh.indices[i]);
    puts("]}");
    return ferror(stdout) ? 1 : 0;
}

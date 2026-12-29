#include "dm1_modern_skinning.h"
#include "dm1_modern_creature_mesh.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #x); return 1; \
} } while (0)

static DM1ModernCreatureMesh a, b;

int main(void)
{
    const float rotation[3][3] = {{0,-1,0},{1,0,0},{0,0,1}};
    const float pivot[3] = {1,0,0}, offset[3] = {0,0,2};
    DM1SkinJoint joints[2] = {dm1_skin_joint_identity(),
        dm1_skin_joint_at_pivot(rotation, pivot, offset)};
    DM1SkinWeights weights = {{0,1,0,0},{0.5f,0.5f,0,0},2};
    float pos[3] = {2,0,0}, normal[3] = {1,0,0};
    CHECK(dm1_skin_vertex(joints,2,&weights,pos,normal,pos,normal));
    CHECK(fabsf(pos[0]-1.5f)<0.00001f && fabsf(pos[1]-0.5f)<0.00001f &&
          fabsf(pos[2]-1.0f)<0.00001f);
    CHECK(fabsf(normal[0]-0.7071068f)<0.00001f &&
          fabsf(normal[1]-0.7071068f)<0.00001f);
    weights.joint[1] = 2;
    float saved[3];
    memcpy(saved,pos,sizeof(saved));
    CHECK(!dm1_skin_vertex(joints,2,&weights,pos,normal,pos,normal));
    CHECK(!memcmp(saved,pos,sizeof(saved)));
    weights.joint[1] = 1;
    weights.weight[1] = -1;
    CHECK(!dm1_skin_vertex(joints,2,&weights,pos,normal,pos,normal));
    weights.weight[1] = 0.1f;
    CHECK(!dm1_skin_vertex(joints,2,&weights,pos,normal,pos,normal));

    /* Both renderers consume this same mesh builder. */
    const int types[] = {7,12,16,18};
    CHECK(dm1_skin_bind_blend(0,1,0.5f,&weights));
    CHECK(!dm1_skin_bind_blend(0,1,NAN,&weights));
    CHECK(!dm1_skin_bind_blend(0,1,1.1f,&weights));
    for (unsigned t = 0; t < sizeof(types)/sizeof(types[0]); ++t) {
        int type = types[t];
        CHECK(dm1_modern_creature_mesh_build(type,0.0f,&a));
        CHECK(dm1_modern_creature_mesh_build(type,1.57079632679f,&b));
        CHECK(a.vertexCount == b.vertexCount && a.indexCount == b.indexCount);
        CHECK(!memcmp(a.indices,b.indices,a.indexCount*sizeof(a.indices[0])));
        unsigned moving = 0, grounded = 0;
        for (unsigned i=0; i<a.vertexCount; ++i) {
            const DM1ModernCreatureVertex *x=a.vertices+i, *y=b.vertices+i;
            float delta=fabsf(x->x-y->x)+fabsf(x->y-y->y)+fabsf(x->z-y->z);
            CHECK(isfinite(delta));
            CHECK(fabsf(y->nx*y->nx+y->ny*y->ny+y->nz*y->nz-1.0f)<0.002f);
            if (delta>0.0001f) ++moving;
            if (type==7 && x->y<0.09f && delta<0.00001f) ++grounded;
        }
        CHECK(moving>0);
        if (type==7) CHECK(grounded>0);
    }
    /* C012's left condyles and heels can cross x=0. Their source
     * part, rather than the individual vertex sign, owns the hip. */
    CHECK(dm1_modern_creature_mesh_build(12,1.57079632679f,&a));
    CHECK(dm1_modern_creature_mesh_build(12,-1.57079632679f,&b));
    unsigned crossed = 0;
    const unsigned left[][2]={{1713,1768},{1825,1910},{1997,2038},
        {2081,2122},{2165,2188},{2213,2254},{2297,2446}};
    for (unsigned r=0; r<sizeof(left)/sizeof(*left); ++r) {
        for (unsigned i=left[r][0]; i<=left[r][1]; ++i) {
            if (a.vertices[i].x > 0 && a.vertices[i].y < 0.65f) {
                CHECK(a.vertices[i].z > b.vertices[i].z);
                ++crossed;
            }
        }
    }
    CHECK(crossed > 0);
    return 0;
}

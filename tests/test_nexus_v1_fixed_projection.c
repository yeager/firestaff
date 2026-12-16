#include "nexus_v1_fixed_projection.h"

#include <limits.h>
#include <stdio.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "check failed at line %d\n", __LINE__); return 1; \
} } while (0)

int main(void) {
    int32_t xyz[3] = {65536, -65536, 65536};
    int32_t matrix[12] = {65536, 0, 0, 0, 0, 65536, 0, 0, 0, 0, 65536, 0};
    int32_t xy[2] = {0, 0};
    int32_t composed[12];
    int32_t translated[12] = {0, -65536, 0, 131072, 65536, 0, 0, -65536, 0, 0, 65536, 32768};
    unsigned i;
    CHECK(nexus_v1_fixed_compose(matrix, translated, composed));
    for (i = 0; i < 12; ++i) CHECK(composed[i] == translated[i]);
    CHECK(nexus_v1_fixed_compose(translated, matrix, translated));
    for (i = 0; i < 12; ++i) CHECK(composed[i] == translated[i]);
    CHECK(!nexus_v1_fixed_compose(NULL, matrix, composed));
    {
        const int32_t vertices[2][3] = {{65536, -65536, 65536}, {0, 0, 65536}};
        const int32_t invalid[2][3] = {{65536, 0, 65536}, {0, 0, 0}};
        uint32_t table[2] = {UINT32_C(0x12345678), UINT32_C(0x12345678)};
        CHECK(!nexus_v1_fixed_project_table(vertices, 2, matrix, table, 1));
        CHECK(!nexus_v1_fixed_project_table(invalid, 2, matrix, table, 2));
        CHECK(table[0] == UINT32_C(0x12345678) && table[1] == UINT32_C(0x12345678));
        CHECK(nexus_v1_fixed_project_table(vertices, 2, matrix, table, 2));
        CHECK(table[0] == UINT32_C(0x0100ff00) && table[1] == 0);
    }
    {
        const uint32_t table[3] = {UINT32_C(0xff8b0021), UINT32_C(0xffba0021),
                                   UINT32_C(0xffaa0028)};
        const uint16_t indices[4] = {2, 0, 1, 2};
        const uint16_t invalid[4] = {0, 1, 2, 3};
        uint32_t corners[4] = {1, 2, 3, 4};
        CHECK(!nexus_v1_fixed_face(table, 3, invalid, corners));
        CHECK(corners[0] == 1 && corners[1] == 2 && corners[2] == 3 && corners[3] == 4);
        CHECK(!nexus_v1_fixed_face(NULL, 3, indices, corners));
        CHECK(nexus_v1_fixed_face(table, 3, indices, corners));
        CHECK(corners[0] == table[2] && corners[1] == table[0] &&
              corners[2] == table[1] && corners[3] == table[2]);
    }
    {
        const int32_t bounds[4] = {-160, 160, -112, 112};
        const int32_t invalid_bounds[4] = {1, 0, -112, 112};
        const uint32_t samples[3][4] = {
            {0xff5d0021U, 0xff8b0021U, 0xff710028U, 0xff380028U},
            {0xff380028U, 0xff710028U, 0xff490034U, 0xff000034U},
            {0xff7fff8cU, 0xff40ff52U, 0xff400005U, 0xff7f0003U}
        };
        const unsigned order[3][4] = {{2, 3, 0, 1}, {1, 0, 3, 2}, {3, 2, 1, 0}};
        const uint32_t horizontal[4] = {0xff000001U, 0xfe000001U, 0xfd000001U, 0xfc000001U};
        uint32_t result[4] = {0, 0, 0, 0};
        unsigned sample, corner;
        /* Three reorder paths observed in the retail staging trace. */
        for (sample = 0; sample < 3; ++sample) {
            CHECK(nexus_v1_fixed_face_order(samples[sample], bounds, result) == 1);
            for (corner = 0; corner < 4; ++corner)
                CHECK(result[corner] == samples[sample][order[sample][corner]]);
        }
        CHECK(nexus_v1_fixed_face_order(horizontal, invalid_bounds, result) == -1);
        CHECK(nexus_v1_fixed_face_order(horizontal, bounds, result) == 0);
        for (corner = 0; corner < 4; ++corner) CHECK(result[corner] == UINT32_C(0xffffff80));
        CHECK(nexus_v1_fixed_face_order(NULL, bounds, result) == -1);
    }
    CHECK(nexus_v1_fixed_project(xyz, matrix, xy));
    CHECK(xy[0] == 256 && xy[1] == -256);
    xyz[0] = -65536;
    xyz[1] = 65536;
    xyz[2] = 196608;
    CHECK(nexus_v1_fixed_project(xyz, matrix, xy));
    CHECK(xy[0] == -86 && xy[1] == 85);
    xyz[0] = xyz[2];
    CHECK(nexus_v1_fixed_project(xyz, matrix, xy));
    CHECK(xy[0] == 255);
    xyz[2] = 0;
    CHECK(!nexus_v1_fixed_project(xyz, matrix, xy));
    CHECK(xy[0] == 255 && xy[1] == 85);
    CHECK(!nexus_v1_fixed_project(NULL, matrix, xy));
    xyz[0] = xyz[1] = xyz[2] = INT32_MAX;
    matrix[0] = matrix[1] = matrix[2] = INT32_MAX;
    CHECK(!nexus_v1_fixed_project(xyz, matrix, xy));
    return 0;
}

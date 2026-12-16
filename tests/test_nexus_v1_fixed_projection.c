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

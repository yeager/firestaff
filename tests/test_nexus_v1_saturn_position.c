#include "nexus_v1_saturn_position.h"

#include <limits.h>
#include <stdio.h>
#include <stddef.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "check failed at line %d\n", __LINE__); return 1; \
} } while (0)

int main(void)
{
    int32_t position[2];
    /* Japanese retail save, control and 30 frames of Up. */
    CHECK(nexus_v1_saturn_position(29, 47, 0, 0, position));
    CHECK(position[0] == 0x24e000 && position[1] == 0x3b6000);
    CHECK(nexus_v1_saturn_position(29, 47, 0, -1966080, position));
    CHECK(position[0] == 0x24e000 && position[1] == 0x3ae800);
    CHECK(nexus_v1_saturn_position(0, 0, -1, 63, position));
    CHECK(position[0] == 0x9fff && position[1] == 0xa000);
    CHECK(nexus_v1_saturn_position(INT16_MAX, INT16_MIN, 0, 0, position));
    CHECK(position[0] == -INT32_C(1610653696) && position[1] == INT32_C(1610653696));
    CHECK(!nexus_v1_saturn_position(0, 0, 0, 0, NULL));
    return 0;
}

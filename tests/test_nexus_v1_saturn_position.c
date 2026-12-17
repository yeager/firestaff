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
    {
        static const uint16_t headings[4] = {0x8000, 0x4000, 0x0000, 0xc000};
        unsigned value;
        int direction = -1;
        uint16_t heading = 123;
        for (value = 0; value < 65536u; ++value) {
            unsigned i;
            int expected = -1;
            for (i = 0; i < 4; ++i)
                if (headings[i] == value) expected = (int)i;
            direction = -1;
            CHECK(nexus_v1_saturn_heading_direction((uint16_t)value, &direction) ==
                  (expected >= 0));
            CHECK(direction == expected);
            if (expected >= 0) {
                CHECK(nexus_v1_saturn_direction_heading(direction, &heading));
                CHECK(heading == value);
            }
        }
        heading = 123;
        CHECK(!nexus_v1_saturn_direction_heading(-1, &heading) && heading == 123);
        CHECK(!nexus_v1_saturn_direction_heading(4, &heading) && heading == 123);
        CHECK(!nexus_v1_saturn_heading_direction(0, NULL));
    }
    CHECK(!nexus_v1_saturn_position(0, 0, 0, 0, NULL));
    return 0;
}

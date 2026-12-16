#include "nexus_v1_fixed_turn.h"
#include <stdio.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "check failed at line %d\n", __LINE__); return 1; \
} } while (0)

int main(void)
{
    Nexus_V1_FixedTurnState state = {0x8000, 100};
    CHECK(!nexus_v1_fixed_turn_step(NULL, 100, 1));
    CHECK(nexus_v1_fixed_turn_step(&state, 100, 1));
    CHECK(state.heading == 0x8064 && state.remaining == 0);
    state = (Nexus_V1_FixedTurnState){0x8000, 0xff9c};
    CHECK(nexus_v1_fixed_turn_step(&state, 0xff9c, 1));
    CHECK(state.heading == 0x7f9c && state.remaining == 0);
    state = (Nexus_V1_FixedTurnState){0xfffe, 10};
    CHECK(nexus_v1_fixed_turn_step(&state, 4, 1));
    CHECK(state.heading == 2 && state.remaining == 6);
    state = (Nexus_V1_FixedTurnState){0, 3};
    CHECK(nexus_v1_fixed_turn_step(&state, 10, 1));
    CHECK(state.heading == 3 && state.remaining == 0);
    return 0;
}

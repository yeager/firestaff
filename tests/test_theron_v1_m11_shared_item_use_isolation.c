#include "m11_game_view.h"

#include <stdio.h>
#include <string.h>

int main(void) {
    M11_GameViewState state;
    M11_GameViewState before;

    memset(&state, 0, sizeof(state));
    state.active = 1;
    state.sourceKind = M11_GAME_SOURCE_THERON_TRACK02;
    before = state;

    if (M11_GameView_UseItem(&state) != 0) {
        fputs("FAIL: shared M11 item-use entry accepted Theron state\n", stderr);
        return 1;
    }
    if (memcmp(&state, &before, sizeof(state)) != 0) {
        fputs("FAIL: rejected item-use call mutated Theron state\n", stderr);
        return 1;
    }

    puts("PASS: shared M11 item-use entry rejects Theron without mutation");
    return 0;
}

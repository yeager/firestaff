#include "theron_v1_boot.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Link the production startup implementation, without the fixture mirror
 * fallback enabled by the legacy startup test target. */
int main(void)
{
    static const char names[THERON_STARTUP_LAYOUT_ROSTER_CAPACITY]
        [THERON_TRACK02_STARTUP_ROSTER_NAME_CAPACITY] = {
            "THERON", "", "", "", "HAKAR"
        };
    Theron_V1_BootRuntimeStartupSnapshot snapshot = {0};
    Theron_V1_BootStartupViewModel view;
    Theron_StartupAction action;
    Theron_StartupInputReceipt receipt;
    snapshot.startup_phase = THERON_STARTUP_PHASE_SOUL_ROOM;
    snapshot.selected_dungeon = THERON_DUNGEON_1_AKUTUBA;
    snapshot.startup_cursor = 1;
    snapshot.startup_roster_names = names;
    snapshot.startup_roster_name_count = 8;
    assert(theron_v1_boot_startup_view_model_from_snapshot(&snapshot, &view));
    assert(theron_v1_boot_startup_execute_input_from_view_model(
        &view, THERON_STARTUP_INPUT_ACCEPT, &action, &receipt));
    assert(action.kind == THERON_STARTUP_ACTION_NONE);
    assert(theron_v1_boot_startup_execute_input_from_view_model(
        &view, THERON_STARTUP_INPUT_RIGHT, &action, &receipt));
    assert(action.kind == THERON_STARTUP_ACTION_MOVE_SOUL_CURSOR &&
           action.cursor == THERON_STARTUP_HERO_MIRROR_COUNT);
    puts("PASS: unavailable production Soul Room focus");
    return 0;
}

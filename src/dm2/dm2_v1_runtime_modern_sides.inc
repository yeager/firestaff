/* Part of dm2_v1_runtime.c. The side views of DM2 Modern in a wide window.
 *
 * Everything a frame leaves in the runtime (click areas, plans and traces)
 * is written again by the frame of the party itself, which follows. Only the
 * random numbers of its sparks would advance the game, so they are put back. */
#include "dm2_modern_tap.h"

static void dm2_runtime_record_modern_sides(DM2_V1_RuntimeState *rt,
    int party_dir, int party_x, int party_y)
{
    static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
    static uint8_t page[DM2_VP_WIDTH * DM2_VP_HEIGHT];
    static int busy;
    const int ahead = party_dir & 3, right = (party_dir + 1) & 3;
    const DM2_V1_DungeonData *dungeon = rt->boot
        ? (const DM2_V1_DungeonData *)rt->boot->dungeon_data : NULL;
    const DM2_V1_DropRng random = rt->session_rng;
    int sides;
    if (busy || (sides = dm2_modern_tap_sides()) == 0 || !dungeon) return;
    busy = 1;
    for (int aside = -sides; aside <= sides; ++aside) {
        const int x = party_x + dx[right] * aside, y = party_y + dy[right] * aside;
        int open = 0;
        if (!aside) continue;
        for (int step = 0; step < 5; ++step) {
            const int raw = dm2_v1_dungeon_get_tile_raw(dungeon, rt->dungeon_level,
                x + dx[ahead] * step, y + dy[ahead] * step);
            open |= raw >= 0 && ((raw >> 5) & 7) != 0;
        }
        if (!open || !dm2_modern_tap_beside(aside)) continue;
        (void)dm2_v1_runtime_render_frame(party_dir, x, y, page, DM2_VP_WIDTH,
                                          DM2_VP_WIDTH, DM2_VP_HEIGHT);
        rt->session_rng = random;
    }
    (void)dm2_modern_tap_beside(0);
    g_dm2_last_render_failure_stage = 0;
    busy = 0;
}

#include "dm2_v1_push_pull_pending.h"

int dm2_v1_push_pull_pending_tick(DM2_V1_PushPullPending *pending,
                                   int16_t map, int16_t party_x,
                                   int16_t party_y, int16_t party_dir,
                                   int16_t party_absdir,
                                   uint16_t creature_at_source)
{
    if (!pending || !pending->active) return 0;
    if (pending->ticks > 1) {
        pending->ticks--;
        return 0;
    }
    pending->active = 0;
    pending->ticks = 0;
    return pending->map == map &&
           pending->party_x == party_x &&
           pending->party_y == party_y &&
           pending->party_dir == party_dir &&
           pending->party_absdir == party_absdir &&
           pending->creature == creature_at_source ? 1 : -1;
}

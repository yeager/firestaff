#ifndef DM2_V1_PUSH_PULL_PENDING_H
#define DM2_V1_PUSH_PULL_PENDING_H

#include <stdint.h>

/* SKProject v5 skmove.cpp::DM2_PERFORM_MOVE (308-344) and
 * startend.cpp (900-907): the pending creature survives viewport-preview
 * cancellation until the movement countdown reaches its reentry tick. */
typedef struct {
    int active;
    int16_t ticks;
    int16_t map;
    int16_t party_x, party_y, party_dir, party_absdir;
    int16_t from_x, from_y, to_x, to_y;
    int16_t move_dir, turn_mode, command;
    uint16_t creature;
} DM2_V1_PushPullPending;

/* 0 waits, 1 admits reentry, -1 rejects a stale pose or creature. The
 * terminal tick clears active, as the source clears v1d4000 on exit. */
int dm2_v1_push_pull_pending_tick(DM2_V1_PushPullPending *pending,
                                   int16_t map, int16_t party_x,
                                   int16_t party_y, int16_t party_dir,
                                   int16_t party_absdir,
                                   uint16_t creature_at_source);

#endif

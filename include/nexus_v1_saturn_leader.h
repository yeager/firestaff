#ifndef NEXUS_V1_SATURN_LEADER_H
#define NEXUS_V1_SATURN_LEADER_H

#include <stddef.h>
#include <stdint.h>

#define NEXUS_SATURN_LEADER_CONTEXT_BYTES 16U
#define NEXUS_SATURN_CHAMPION_STRIDE 0x13cU

/* Select the next nonzero health long in party order. Return the selected
 * slot, the current slot if it is the only eligible one, or -1 on invalid
 * input or when no slot is eligible. */
int nexus_v1_saturn_leader_select(const uint32_t *health, size_t count,
                                  unsigned current, int previous);

/* Execute the leader selection stage at SH-2 0x06036bfa..0x06036c78.
 * Context, roster and redraw word are separate writable Saturn-order spans.
 * previous selects the decrementing direction when nonzero. Return 1 when
 * the leader changes, 0 when it remains the only eligible member, or -1 for
 * invalid input or no eligible member. Failure leaves all spans unchanged.
 * The preceding retail helper call and subsequent redraw are caller-owned. */
int nexus_v1_saturn_leader_cycle(uint8_t *context, size_t context_size,
    uint8_t *roster, size_t roster_size, uint8_t *redraw, size_t redraw_size,
    int previous);

#endif

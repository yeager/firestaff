#include "csb_v1_atari_f0115_projectile_plan.h"
#include <stdio.h>
int main(void)
{
    /* Square chain contains an object, then two C14s in reverse slot order.
     * ReDMCSB F0115 restarts at the first Thing for each cell. */
    const uint16_t chain[] = { (5u << 10) | 2u,
        (14u << 10) | (3u << 14) | 7u,
        (14u << 10) | (3u << 14) | 1u,
        (14u << 10) | (3u << 14) | 7u };
    size_t slots[8];
    const size_t expected[8] = {7, 1, 0, 2, 3, 4, 5, 6};
    size_t i;
    csb_v1_atari_f0115_projectile_slot_order(chain, 4, 8, slots);
    for (i = 0; i < 8; ++i) {
        if (slots[i] != expected[i]) {
            fprintf(stderr, "slot %zu: got %zu expected %zu\n",
                    i, slots[i], expected[i]);
            return 1;
        }
    }
    return 0;
}

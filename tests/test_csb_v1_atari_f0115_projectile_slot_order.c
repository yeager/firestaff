#include "csb_v1_atari_f0115_projectile_plan.h"
#include <stdio.h>
#include <string.h>
static int check_media009_projectile_side_flip(void)
{
    uint8_t c558[CSB_V1_ATARI_F0115_PROJECTILE_C558_SIZE] = {0};
    const uint8_t scales[7] = {13, 16, 19, 22, 25, 28, 32};
    CSB_V1_AtariF0115ProjectileInput input = {0};
    CSB_V1_AtariF0115ProjectilePlan plan;
    int i, type, party, direction;
    memcpy(c558 + CSB_V1_ATARI_F0115_PROJECTILE_G0215_OFFSET, scales, sizeof(scales));
    for (i = 0; i < CSB_V1_ATARI_F0115_PROJECTILE_ASPECT_COUNT; ++i) {
        uint8_t *aspect = c558 + CSB_V1_ATARI_F0115_PROJECTILE_G0210_OFFSET + i * 6;
        aspect[2] = 16;
        aspect[3] = 8;
    }
    c558[CSB_V1_ATARI_F0115_PROJECTILE_G0218_OFFSET + (4 * 5) * 2] = 10;
    input.c558 = c558;
    input.c558_size = sizeof(c558);
    input.f0142_selector = -1;
    input.view_square = 4;
    input.view_cell = 0;
    input.kinetic_energy = 255;
    for (type = 1; type <= 2; ++type) {
        c558[CSB_V1_ATARI_F0115_PROJECTILE_G0210_OFFSET + 5] = (uint8_t)type;
        for (party = 0; party < 4; ++party) {
            for (direction = 0; direction < 4; ++direction) {
                int expected;
                if ((party & 1) == (direction & 1)) continue;
                input.party_direction = party;
                input.projectile_direction = direction;
                expected = direction == ((party + 1) & 3);
                if (csb_v1_atari_f0115_plan_projectile(&input, &plan) !=
                    CSB_V1_ATARI_F0115_PROJECTILE_DRAW_PROJECTILE ||
                    plan.flip_horizontal != expected || plan.flip_vertical) {
                    fprintf(stderr, "MEDIA009 type %d party %d direction %d: flip %d expected %d\n",
                            type, party, direction, plan.flip_horizontal, expected);
                    return 0;
                }
            }
        }
    }
    return 1;
}

int main(void)
{
    if (!check_media009_projectile_side_flip()) return 1;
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

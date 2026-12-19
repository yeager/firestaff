#include "nexus_v1_title_initial_angle.h"

static uint16_t angle_word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

int nexus_v1_title_initial_angle(const uint8_t *dm, size_t size,
    uint32_t mode, uint16_t *output)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    uint16_t load;
    size_t literal;
    if (!dm || !output || mode != 0 || size != 555144U) return 0;
    for (size_t i = 0; i < size; ++i) {
        hash ^= dm[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x8d82bb551f4c5b67)) return 0;
    /* 060110FA MOV.W @(disp,PC),R0, followed by
     * 060110FC MOV.W R0,@(2,R13), R13 = 06064544. */
    load = angle_word(dm + 0x10fa);
    if ((load >> 8) != 0x90 || angle_word(dm + 0x10fc) != 0x81d1)
        return 0;
    literal = 0x10faU + 4U + (load & 255U) * 2U;
    if (literal + 2U > size) return 0;
    *output = angle_word(dm + literal);
    return 1;
}

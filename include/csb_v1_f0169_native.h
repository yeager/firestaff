#ifndef CSB_V1_F0169_NATIVE_H
#define CSB_V1_F0169_NATIVE_H

#include <stdint.h>

/* ReDMCSB DUNGEON.C F0169, DEFS.H OrnamentRandomSeed, COMPILE.H
 * int16_t. Aztec C 3.6a defaults to 16-bit int without +L
 * (MKAAGAME.BAT); Atari Megamax C also uses 16-bit int (MKSSGAME.BAT).
 * F31 HCD386P promotes unsigned short to 32-bit int.
 * This models compiler arithmetic, not a disassembly of the original game.
 * Keep the wraps before the first shift and before the second shift. */
static inline unsigned csb_v1_f0169_native_index(
    uint16_t a, uint16_t b, uint16_t seed, int int16_arithmetic)
{
    uint32_t value;
    if (int16_arithmetic) {
        uint16_t product = (uint16_t)((uint32_t)a * UINT32_C(31417));
        uint16_t sum = (uint16_t)((product >> 1) +
                                  (uint32_t)b * UINT32_C(11) + seed);
        value = sum >> 2;
    } else {
        value = (((uint32_t)a * UINT32_C(31417) >> 1) +
                 (uint32_t)b * UINT32_C(11) + seed) >> 2;
    }
    return value % 30u;
}

#endif

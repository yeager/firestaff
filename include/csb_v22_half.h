#ifndef FIRESTAFF_CSB_V22_HALF_H
#define FIRESTAFF_CSB_V22_HALF_H

#include <stdint.h>
#include <string.h>

/* IEEE binary16 storage used by GL_HALF_FLOAT and SDL RGBA64_FLOAT.
 * The renderer uses IEEE binary32 on all supported desktop targets. */
static inline uint16_t csb_v22_float_to_half(float value)
{
    uint32_t bits, sign, mantissa;
    int exponent;
    memcpy(&bits, &value, sizeof(bits));
    sign = (bits >> 16) & 0x8000u;
    exponent = (int)((bits >> 23) & 255u) - 127 + 15;
    mantissa = bits & 0x7fffffu;
    if (((bits >> 23) & 255u) == 255u)
        return (uint16_t)(sign | 0x7c00u | (mantissa ? 0x0200u : 0u));
    if (exponent >= 31) return (uint16_t)(sign | 0x7c00u);
    if (exponent <= 0) {
        if (exponent < -10) return (uint16_t)sign;
        mantissa |= 0x800000u;
        unsigned shift = (unsigned)(14 - exponent);
        uint32_t rounded = (mantissa + ((1u << (shift - 1)) - 1u) +
                            ((mantissa >> shift) & 1u)) >> shift;
        return (uint16_t)(sign | rounded);
    }
    mantissa += 0xfffu + ((mantissa >> 13) & 1u);
    if (mantissa & 0x800000u) {
        mantissa = 0;
        if (++exponent >= 31) return (uint16_t)(sign | 0x7c00u);
    }
    return (uint16_t)(sign | ((uint32_t)exponent << 10) | (mantissa >> 13));
}

static inline float csb_v22_half_to_float(uint16_t half)
{
    uint32_t sign = ((uint32_t)half & 0x8000u) << 16;
    uint32_t exponent = (half >> 10) & 31u, mantissa = half & 1023u, bits;
    if (!exponent) {
        if (!mantissa) bits = sign;
        else {
            int e = -14;
            while (!(mantissa & 1024u)) { mantissa <<= 1; --e; }
            bits = sign | ((uint32_t)(e + 127) << 23) | ((mantissa & 1023u) << 13);
        }
    } else if (exponent == 31u) bits = sign | 0x7f800000u | (mantissa << 13);
    else bits = sign | ((exponent + 112u) << 23) | (mantissa << 13);
    float value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}
#endif

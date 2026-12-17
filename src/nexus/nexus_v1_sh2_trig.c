#include "nexus_v1_sh2_trig.h"

static int32_t lookup(const uint8_t *table, uint16_t angle)
{
    unsigned index = (unsigned)angle >> 4;
    unsigned word;
    if (index & 0x800u) index = 0x1000u - index;
    word = ((unsigned)table[2u * index] << 8) | table[2u * index + 1u];
    /* SH-2 mov.w sign extends before the two-bit left shift. */
    return ((int32_t)word - (word & 0x8000u ? 65536 : 0)) * 4;
}

int nexus_v1_sh2_trig(const uint8_t *dm_bin, size_t size, uint16_t angle,
                      int32_t *cosine, int32_t *sine)
{
    const size_t bytes = 2 * NEXUS_V1_SH2_TRIG_WORDS;
    const uint8_t *table;
    if (!dm_bin || !cosine || !sine || size < NEXUS_V1_SH2_TRIG_OFFSET ||
        size - NEXUS_V1_SH2_TRIG_OFFSET < bytes) return 0;
    table = dm_bin + NEXUS_V1_SH2_TRIG_OFFSET;
    *cosine = lookup(table, angle);
    *sine = lookup(table, (uint16_t)(angle + 0xc000u));
    return 1;
}

static unsigned be_word(const uint8_t *p)
{
    return ((unsigned)p[0] << 8) | p[1];
}

static int32_t interpolate(const uint8_t *table, unsigned angle)
{
    unsigned index = angle >> 7;
    unsigned fraction = angle & 127u;
    unsigned delta = be_word(table + 4u * index);
    unsigned base = be_word(table + 4u * index + 2u);
    return (int32_t)(base + ((fraction * delta) >> 7));
}

int nexus_v1_sh2_dsp_trig(const uint8_t *dm_bin, size_t size, uint16_t angle,
                          int32_t *cosine, int32_t *sine)
{
    const size_t bytes = 4 * NEXUS_V1_SH2_DSP_TRIG_PAIRS;
    const uint8_t *table;
    int32_t signed_angle, magnitude, c, s;
    if (!dm_bin || !cosine || !sine || size < NEXUS_V1_SH2_DSP_TRIG_OFFSET ||
        size - NEXUS_V1_SH2_DSP_TRIG_OFFSET < bytes) return 0;
    table = dm_bin + NEXUS_V1_SH2_DSP_TRIG_OFFSET;
    signed_angle = angle < 0x8000u ? (int32_t)angle : (int32_t)angle - 65536;
    magnitude = signed_angle < 0 ? -signed_angle : signed_angle;
    if (magnitude > 16384) {
        magnitude = 32768 - magnitude;
        c = -interpolate(table, (unsigned)(16384 - magnitude));
    } else {
        c = interpolate(table, (unsigned)(16384 - magnitude));
    }
    s = interpolate(table, (unsigned)magnitude);
    if (signed_angle < 0) s = -s;
    *cosine = c;
    *sine = s;
    return 1;
}

static int32_t movement_word(uint32_t value)
{
    return value <= INT32_MAX ? (int32_t)value :
        (int32_t)((int64_t)value - INT64_C(4294967296));
}

static int32_t movement_product(int32_t a, int32_t b)
{
    int64_t product = (int64_t)a * b;
    int64_t shifted = product >= 0 ? product / 65536 : -((-product + 65535) / 65536);
    return movement_word((uint32_t)shifted);
}

int nexus_v1_sh2_move_horizontal(const uint8_t *dm_bin, size_t size,
    uint16_t angle, int32_t scale, int32_t position[3])
{
    int32_t cosine, sine;
    if (!position || !nexus_v1_sh2_trig(dm_bin, size, angle, &cosine, &sine))
        return 0;
    /* 0601ac24..0601ac6c calls the sine/cosine routines and
     * 060873b4 multiplies signed 16.16 values before adding them. */
    position[0] = movement_word((uint32_t)position[0] +
                                (uint32_t)movement_product(sine, scale));
    position[2] = movement_word((uint32_t)position[2] +
                                (uint32_t)movement_product(cosine, scale));
    return 1;
}

int nexus_v1_sh2_move_scaled_horizontal(const uint8_t *dm_bin, size_t size,
    uint16_t angle, int32_t scale, int32_t position[3])
{
    int32_t cosine, sine;
    uint32_t dx, dz;
    if (!position || !nexus_v1_sh2_trig(dm_bin, size, angle, &cosine, &sine))
        return 0;
    /* 0601976c and 06019782 extract the fixed products before the
     * three shll2 instructions at each axis. */
    dx = (uint32_t)movement_product(sine, scale) << 6;
    dz = (uint32_t)movement_product(cosine, scale) << 6;
    position[0] = movement_word((uint32_t)position[0] + dx);
    position[2] = movement_word((uint32_t)position[2] + dz);
    return 1;
}

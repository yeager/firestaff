#include "nexus_v1_warning_destination.h"

static uint32_t read_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}

static uint32_t read_signed_word(const uint8_t *p)
{
    uint32_t value = ((uint32_t)p[0] << 8) | p[1];
    return (value & 0x8000u) ? value | 0xffff0000u : value;
}

uint32_t nexus_v1_warning_destination(const uint8_t descriptor[20],
                                      uint32_t x, uint32_t y)
{
    /* SH2 ADD and MUL.L retain the low 32 bits.
     * 0602289e/060228aa load signed words at offsets 16 and 18.
     * 060228a0/060228a8 load the base and pitch. */
    uint32_t row = y + read_signed_word(descriptor + 18);
    return read_be32(descriptor) + read_signed_word(descriptor + 16) + x +
           row * read_be32(descriptor + 4);
}

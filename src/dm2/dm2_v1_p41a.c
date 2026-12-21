/*
 * The Player 4.1A depacker, adapted from libxmp ProWizard p40.c.
 * Copyright (C) 1997 Asle / ReDoX
 * Copyright (C) 2007 Claudio Matsuoka
 * Modified in 2021, 2023 by Alice Rowan.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */
#include "dm2_v1_p41a.h"
#include <stdlib.h>
#include <string.h>

static const uint16_t periods[37] = {
    0,856,808,762,720,678,640,604,570,538,508,480,453,428,404,381,
    360,339,320,302,285,269,254,240,226,214,202,190,180,170,160,151,
    143,135,127,120,113
};
static uint16_t be16(const uint8_t *p)
{
    return (uint16_t)((unsigned)p[0] << 8 | p[1]);
}
static uint32_t be32(const uint8_t *p)
{
    return (uint32_t)be16(p) << 16 | be16(p + 2);
}
static void put16(uint8_t *p, uint16_t n)
{
    p[0] = (uint8_t)(n >> 8);
    p[1] = (uint8_t)n;
}
static void event(uint8_t *p, uint8_t a, uint8_t b, uint8_t c)
{
    unsigned note = (a & 127u) / 2u;
    if (note >= 37u) { a = b = c = 0; note = 0; }
    uint16_t period = periods[note];
    unsigned effect = b & 15u;
    if (effect == 8u) b -= 8u;
    if ((effect == 5u || effect == 6u || effect == 10u) && c > 127u)
        c = (uint8_t)(c << 4);
    p[0] = (uint8_t)(((a << 4) & 16u) | (period >> 8));
    p[1] = (uint8_t)period;
    p[2] = b;
    p[3] = c;
}
static void emit(uint8_t *pattern, unsigned channel, unsigned *row,
                 const uint8_t *e)
{
    uint8_t decoded[4];
    unsigned r = *row, control = e[3];
    event(decoded, e[0], e[1], e[2]);
    memcpy(pattern + r * 16u + channel * 4u, decoded, 4);
    if (control < 128u) r += control;
    else {
        unsigned repeat = 256u - control;
        while (repeat-- && r + 1u < 64u) {
            ++r;
            memcpy(pattern + r * 16u + channel * 4u, decoded, 4);
        }
    }
    *row = r + 1u;
}
static int unpack_track(const uint8_t *in, size_t size, size_t base,
                        size_t cursor, unsigned channel, uint8_t *pattern)
{
    unsigned row = 0;
    while (row < 64u) {
        if (cursor > size || size - cursor < 4u) return 0;
        const uint8_t *e = in + cursor;
        cursor += 4u;
        if (e[0] != 128u) emit(pattern, channel, &row, e);
        else {
            size_t offset = be16(e + 2);
            if (offset > size - base) return 0;
            size_t ref = base + offset;
            unsigned count = (unsigned)e[1] + 1u;
            while (count-- && row < 64u) {
                if (ref > size || size - ref < 4u) return 0;
                emit(pattern, channel, &row, in + ref);
                ref += 4u;
            }
        }
    }
    return 1;
}
int dm2_v1_p41a_depack(const uint8_t *in, size_t size,
                       uint8_t **out, size_t *out_size)
{
    size_t base, table, sample, total = 0, pos, output_size;
    unsigned patterns, samples;
    uint8_t *result;
    if (out) *out = NULL;
    if (out_size) *out_size = 0;
    if (!in || !out || !out_size || size < 20u || memcmp(in, "P41A", 4)) return 0;
    patterns = in[5]; samples = in[6];
    if (!patterns || patterns >= 128u || samples > 31u ||
        size < 20u + samples * 16u) return 0;
    if (be32(in + 8) > size - 4u || be32(in + 12) > size - 4u ||
        be32(in + 16) > size - 4u) return 0;
    base = (size_t)be32(in + 8) + 4u;
    table = (size_t)be32(in + 12) + 4u;
    sample = (size_t)be32(in + 16) + 4u;
    if (base >= size || table >= size || sample >= size ||
        size - table < patterns * 8u) return 0;
    for (unsigned i = 0; i < samples; ++i) {
        const uint8_t *s = in + 20u + i * 16u;
        uint32_t addr = be32(s), loop = be32(s + 6);
        size_t length = (size_t)be16(s + 4) * 2u;
        if (addr > size - sample || loop < addr || loop > INT32_MAX) return 0;
        if (length > size - sample - addr) length = size - sample - addr;
        if (total > SIZE_MAX - length) return 0;
        total += length;
    }
    pos = 1084u + (size_t)patterns * 1024u;
    if (total > SIZE_MAX - pos) return 0;
    output_size = pos + total;
    result = calloc(1u, output_size);
    if (!result) return 0;
    for (unsigned i = 0; i < 31u; ++i) {
        uint8_t *dst = result + 20u + i * 30u + 22u;
        if (i < samples) {
            const uint8_t *s = in + 20u + i * 16u;
            int fine = (int16_t)be16(s + 14);
            put16(dst, be16(s + 4));
            dst[2] = (uint8_t)(fine / 74);
            dst[3] = s[13];
            put16(dst + 4, (uint16_t)((be32(s + 6) - be32(s)) / 2u));
            put16(dst + 6, be16(s + 10));
        } else put16(dst + 6, 1u);
    }
    result[950] = (uint8_t)patterns;
    result[951] = 0x7f;
    for (unsigned i = 0; i < patterns; ++i) result[952u + i] = (uint8_t)i;
    memcpy(result + 1080u, "M.K.", 4);
    for (unsigned p = 0; p < patterns; ++p) {
        for (unsigned ch = 0; ch < 4u; ++ch) {
            size_t offset = be16(in + table + (p * 4u + ch) * 2u);
            if (offset > size - base ||
                !unpack_track(in, size, base, base + offset, ch,
                              result + 1084u + p * 1024u)) {
                free(result);
                return 0;
            }
        }
    }
    for (unsigned i = 0; i < samples; ++i) {
        const uint8_t *s = in + 20u + i * 16u;
        size_t addr = be32(s), length = (size_t)be16(s + 4) * 2u;
        if (length > size - sample - addr) length = size - sample - addr;
        memcpy(result + pos, in + sample + addr, length);
        pos += length;
    }
    *out = result;
    *out_size = output_size;
    return 1;
}

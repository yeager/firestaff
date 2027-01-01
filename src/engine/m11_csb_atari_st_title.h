#ifndef M11_CSB_ATARI_ST_TITLE_H
#define M11_CSB_ATARI_ST_TITLE_H

#include <stdint.h>
#include <string.h>

/* TITLE.C F0437, MEDIA009/008, S20E/S21E. F0436 waits eight
 * VBlanks per palette transaction. Bitmap preparation has no source
 * VBlank wait, so its CPU-dependent duration is not simulated. */
enum {
    M11_CSB_ST_TITLE_FADE = 8,
    M11_CSB_ST_TITLE_ZOOM_START = 32,
    M11_CSB_ST_TITLE_ZOOM_COUNT = 18,
    M11_CSB_ST_TITLE_STRIKES_START = 52,
    M11_CSB_ST_TITLE_FADE_OUT = 61,
    M11_CSB_ST_TITLE_TICKS = 69,
    M11_CSB_ST_TITLE_PRESENTS_SHOWN = 15,
    M11_CSB_ST_TITLE_SHOWN = 60
};

/* How long a finished page stays, in VBlanks. An 8 MHz ST kept "Presents"
 * for about 340 while F0129 built the 18 title sizes, and the title for
 * about 1460 while the entrance and the dungeon came off the disk (measured
 * with ST 2.1 in Hatari). Firestaff has no such work to wait for; these are
 * long enough to read the pages. */
static inline unsigned m11_csb_st_title_hold(unsigned frame)
{
    return frame == M11_CSB_ST_TITLE_PRESENTS_SHOWN ? 100u
         : frame == M11_CSB_ST_TITLE_SHOWN ? 150u : 0u;
}

static inline uint16_t m11_csb_st_title_toward(uint16_t from, uint16_t to,
                                               unsigned ticks)
{
    uint16_t out = 0;
    for (unsigned shift = 0; shift <= 8; shift += 4) {
        unsigned a = (from >> shift) & 7u, b = (to >> shift) & 7u;
        if (a < b) a += b - a < ticks ? b - a : ticks;
        else if (a > b) a -= a - b < ticks ? a - b : ticks;
        out |= (uint16_t)(a << shift);
    }
    return out;
}

static inline uint16_t m11_csb_st_title_color(unsigned frame, unsigned index)
{
    static const uint16_t chaos[16] = {
        0x002,0x002,0x002,0x541,0x421,0x651,0x531,0x002,
        0x772,0x002,0x002,0x002,0x002,0x002,0x002,0x700
    };
    uint16_t blue = 0x002, white = index == 15u ? 0x777 : blue;
    uint16_t target = chaos[index & 15u];
    index &= 15u;
    if (frame < 8u) return m11_csb_st_title_toward(0, blue, frame + 1u);
    if (frame < 16u)
        return m11_csb_st_title_toward(blue, white, frame - 7u);
    if (frame < 24u)
        return m11_csb_st_title_toward(white, blue, frame - 15u);
    if (frame < 32u)
        return m11_csb_st_title_toward(blue, target, frame - 23u);
    if (frame < M11_CSB_ST_TITLE_STRIKES_START) return target;
    if (index == 10u) target = 0;
    if (index == 12u) target = 0x700;
    if (frame >= M11_CSB_ST_TITLE_FADE_OUT) {
        uint16_t final = target;
        return m11_csb_st_title_toward(final, 0,
            frame - M11_CSB_ST_TITLE_FADE_OUT + 1u);
    }
    return m11_csb_st_title_toward(chaos[index], target,
        frame < 60u ? frame - 51u : 8u);
}

/* C001 is the resident 320x200 indexed bitmap. F0132 presents C424,
 * the 18 reverse C425 shrink buffers, and transparent C426. */
static inline void m11_csb_st_title_raster(unsigned frame,
                                          const uint8_t *source,
                                          uint8_t *out)
{
    if (!source || !out) return;
    memset(out, 0, 320u * 200u);
    if (frame >= 8u && frame < 32u) {
        for (unsigned y = 0; y < 16; ++y)
            memcpy(out + (90u + y) * 320u, source + (137u + y) * 320u, 320);
    } else if (frame >= 32u && frame < M11_CSB_ST_TITLE_TICKS) {
        unsigned step = frame < 50u ? frame - 32u : 17u;
        unsigned width = 48u + step * 16u, height = 12u + step * 4u;
        unsigned left = (320u - width) / 2u, top = (160u - height) / 2u;
        /* ReDMCSB BLTSHRNK.C F0129, Atari assembly lines 252-276, uses
         * 10-bit truncated ratios promoted to 16.16. Both axes sample the
         * center of their first source interval. */
        unsigned xratio = ((1024u * 320u) / width) << 6;
        unsigned yratio = ((1024u * 80u) / height) << 6;
        unsigned xstart = (xratio >> 1) + 32767u;
        unsigned ystart = (yratio >> 1) + 32767u;
        for (unsigned y = 0; y < height; ++y)
            for (unsigned x = 0; x < width; ++x)
                out[(top + y) * 320u + left + x] =
                    source[((ystart + y * yratio) >> 16) * 320u +
                           ((xstart + x * xratio) >> 16)];
        if (frame >= M11_CSB_ST_TITLE_STRIKES_START)
            for (unsigned y = 0; y < 57; ++y)
                for (unsigned x = 0; x < 320; ++x) {
                    uint8_t pixel = source[(80u + y) * 320u + x];
                    if (pixel) out[(118u + y) * 320u + x] = pixel;
                }
    }
}
#endif

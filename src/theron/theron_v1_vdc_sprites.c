#include "theron_v1_vdc_sprites.h"

#include <stddef.h>

static bool sprite_scanline(const uint8_t vram[65536],
    const uint8_t sat[512], uint16_t mwr, unsigned int y,
    unsigned int width, uint16_t *background,const uint8_t *unavailable, bool *hit) {
    if (!vram || !sat || !background || !width || width > 1024u || y >= 1024u)
        return false;
    /* Sprite priority is resolved among SAT entries before
     * comparing the winning sprite with the background. */
    uint16_t sprite_line[1024] = {0};
    struct SpritePiece {
        uint16_t flags, pattern, palette;
        unsigned cgmode;
        bool sprite_zero;
        int x, row;
    } active[16];
    int active_count = 0;
    for (int sprite = 0; sprite < 64 && active_count < 16; ++sprite) {
        const uint8_t *s = sat + sprite * 8;
        uint16_t syw = (uint16_t)s[0] | ((uint16_t)s[1] << 8);
        uint16_t sxw = (uint16_t)s[2] | ((uint16_t)s[3] << 8);
        uint16_t pn = (uint16_t)s[4] | ((uint16_t)s[5] << 8);
        uint16_t flags = (uint16_t)s[6] | ((uint16_t)s[7] << 8);
        static const int heights[4] = {16, 32, 64, 64};
        static const unsigned masks[4] = {~0u, ~2u, ~6u, ~6u};
        int sy = (int)(syw & 0x03ffu) - 0x40;
        int height = heights[(flags >> 12) & 3u];
        int sprite_width = (flags & 0x0100u) ? 32 : 16;
        int row;
        unsigned base;
        if ((int)y < sy || (int)y >= sy + height) continue;
        row = (int)y - sy;
        if (flags & 0x8000u) row = height - 1 - row;
        base = ((pn >> 1) & 0x03ffu) & masks[(flags >> 12) & 3u];
        base |= (unsigned)(row & 0x30) >> 3;
        if (sprite_width == 32) base &= ~1u;
        for (int half = 0; half < sprite_width / 16 && active_count < 16;
             ++half) {
            unsigned pattern = base | (unsigned)half;
            int piece_x = (int)(sxw & 0x03ffu) - 0x20 + half * 16;
            if ((flags & 0x0800u) && sprite_width == 32) pattern ^= 1u;
            active[active_count].sprite_zero = sprite == 0 && half == 0;
            active[active_count].flags = flags;
            active[active_count].pattern = (uint16_t)pattern;
            active[active_count].cgmode = pn & 1u;
            active[active_count].palette = (uint16_t)((flags & 0xfu) << 4);
            active[active_count].x = piece_x;
            active[active_count].row = row & 15;
            ++active_count;
        }
    }
    for (int ai = active_count - 1; ai >= 0; --ai) {
        const struct SpritePiece *sp = &active[ai];
        size_t word_base = (size_t)sp->pattern * 64u +
                           (size_t)sp->row;
        if (sp->x>= (int)width || sp->x+16<=0) continue;
        uint16_t planes[4];
        /* PCE Fast CheckFixSpriteTileCache uses MWR bits 2..3
         * combined with SAT pattern bit 0. Modes 4/5 select
         * two planes from the lower/upper half of the pattern. */
        unsigned special = (mwr & 0x0cu) | sp->cgmode;
        int plane_count = (special == 4u || special == 5u) ? 2 : 4;
        size_t plane_offset = plane_count == 2 ?
            (size_t)(special & 1u) * 32u : 0u;
        if (word_base + plane_offset +
            (size_t)(plane_count - 1) * 16u >=
            32768u) continue;
        for (int plane = 0; plane < plane_count; ++plane) {
            size_t word=word_base+plane_offset+(size_t)plane*16u;
            if (unavailable && (unavailable[word>>3u] & (1u<<(word&7u))))
                return false;
            size_t byte = word * 2u;
            planes[plane] = (uint16_t)vram[byte] |
                ((uint16_t)vram[byte + 1] << 8);
        }
        for (int px = 0; px < 16; ++px) {
            int bit = (sp->flags & 0x0800u) ? px : 15 - px;
            unsigned pixel = 0;
            int dx = sp->x + px;
            if (dx < 0 || dx >= (int)width) continue;
            for (int plane = 0; plane < plane_count; ++plane)
                pixel |= ((planes[plane] >> bit) & 1u) << plane;
            if (!pixel) continue;
            /* PCE Fast tests sprite zero against the already drawn
             * nontransparent sprite pixels, before background priority.
             * Only the first 16-pixel unit of SAT entry zero carries
             * SPRF_SPRITE0 in DrawSprites. */
            if (hit && sp->sprite_zero && sprite_line[dx]) *hit = true;
            /* Lower SAT numbers overwrite higher ones, even
             * when the winning sprite is behind the background.
             * Bit 15 carries the priority through the mix. */
            sprite_line[dx] = (uint16_t)(0x100u | sp->palette |
                pixel | ((sp->flags & 0x0080u) ? 0x8000u : 0u));
        }
    }
    for (int x = 0; x < (int)width; ++x) {
        uint16_t *bg = &background[x];
        uint16_t sprite = sprite_line[x];
        if (sprite && ((sprite & 0x8000u) || (*bg & 0x0fu) == 0u))
            *bg = sprite & 0x01ffu;
    }
    return true;
}

bool theron_v1_vdc_sprite_scanline_checked(const uint8_t vram[65536],
    const uint8_t sat[512], uint16_t mwr, unsigned int y,
    unsigned int width, uint16_t *background,const uint8_t *unavailable)
{
    return sprite_scanline(vram,sat,mwr,y,width,background,unavailable,NULL);
}

/* Check the same visible sprite units used by the compositor. The caller
 * supplies the visible width after horizontal clipping. A missing pattern
 * word fails the check without publishing a collision result. */
bool theron_v1_vdc_sprite_collision_checked(const uint8_t vram[65536],
    const uint8_t sat[512], uint16_t mwr, unsigned y, unsigned width,
    const uint8_t *unavailable, bool *collision)
{
    uint16_t scratch[1024] = {0};
    bool hit = false;
    if (!collision || !sprite_scanline(vram,sat,mwr,y,width,scratch,unavailable,&hit))
        return false;
    *collision = hit;
    return true;
}

bool theron_v1_vdc_sprite_scanline(const uint8_t vram[65536],
    const uint8_t sat[512],uint16_t mwr,unsigned int y,
    unsigned int width,uint16_t *background)
{
    return theron_v1_vdc_sprite_scanline_checked(vram,sat,mwr,y,width,background,NULL);
}

/* Background layers, colours, frame timing and the pad
 * (yam/vdp2.c and the part of Sega's screen library it uses). */

#include "nexus_v1_play_internal.h"
#include "nexus_v1_play_platform.h"

enum { REGS = 0x06095278, REGS2 = 0x060952a0, SCROLL = 0x060952e8, ROTATION = 0x06095358,
       SPRITE_REGS = 0x06096164, PRIORITY = 0x06096174, PRIORITY2 = 0x0609617c, RATIO = 0x06096182,
       RATIO2 = 0x0609618a, OFFSET = 0x06096192, TOUCHED = 0x060961a4, CHANGE = 0x06097404,
       WHICH = 0x06097400, LAYERS = 0x06080af8, LAYER = 0x4c, LAYER_BITS = 0x0604b924,
       LAYER_LEVEL = 0x0604b94c, FADE = 0x06080c5c, FLASH = 0x06080af0, CYCLE = 0x06080c6c,
       SWAP_EVERY = 0x0609742c, SWAP_WAIT = 0x06097434 };

/* ---- library ---- */

static void touch(u32 bit) { w8(TOUCHED, r8u(TOUCHED) | bit); }
static void changed(void) { if (!r16s(CHANGE)) w16(CHANGE, 1); }
static void bits16(u32 a, u32 keep, u32 set) { w16(a, (r16u(a) & keep) | set); }

/* 060856DE: copy words. */
void nx_copy_words(u32 to, u32 from, u32 size) { u32 i; for (i = 0; i < size >> 1; i++) w16(to + i * 2u, r16u(from + i * 2u)); }

/* 06085E68: kind of colour memory. */
s32 nx_colour_kind(void) { return (s32)((r16u(REGS + 0xeu) & 0x3000u) >> 12); }

/* 0608D848: colour bank of a layer. */
u32 nx_layer_bank(u32 layer)
{
    u32 a = r16u(SPRITE_REGS + 4u), b = r16u(SPRITE_REGS + 6u);
    switch (layer) {
    case 1: return b & 7u;
    case 2: case 4: return a & 7u;
    case 0x10: return a >> 8 & 7u;
    case 0x20: return a >> 12 & 7u;
    case 0x100: return b >> 4 & 7u;
    case 8: case 0x80: return a >> 4 & 7u;
    case 0x40000: return r32(0x060961a8u);
    default: return layer;
    }
}

/* 06085928: set colours of a layer. */
void nx_colours_set(u32 layer, u32 at, s32 count, u32 from)
{
    u32 bank = nx_layer_bank(layer), wide = nx_colour_kind() == 2 ? 4u : 2u;
    u32 to = bank * (wide * 0x100u) + 0x25f00000u + at * wide;
    if (count != 1) nx_copy_words(to, from, (u32)count * wide);
    else if (wide == 4u) w32(to, r32(from));
    else w16(to, r16u(from));
}

/* 06085B04: priority of layers. */
void nx_priority(u32 layers, u32 v)
{
    u32 i;
    v &= 0xffu;
    for (i = 0; i < 8u; i++)
        if (layers & 0x100u << i) {
            touch(0x40u);
            bits16(PRIORITY + (i >> 1) * 2u, i & 1u ? 0xf0ffu : 0xfff0u, i & 1u ? v << 8 : v);
        }
    if (layers & 6u) { touch(0x20u); bits16(PRIORITY2, 0xff00u, v); }
    if (layers & 0x88u) { touch(0x20u); bits16(PRIORITY2, 0xffu, v << 8); }
    if (layers & 0x10u) { touch(0x20u); bits16(PRIORITY2 + 2u, 0xff00u, v); }
    if (layers & 0x20u) { touch(0x20u); bits16(PRIORITY2 + 2u, 0xffu, v << 8); }
    if (layers & 1u) { touch(0x20u); w16(PRIORITY2 + 4u, v); }
}

/* 06085C94 */
void nx_sprite_colour_mix(u32 how, u32 v)
{
    touch(0x80u);
    bits16(SPRITE_REGS, 0xfffu, (v & 0xffu) << 12);
    bits16(SPRITE_REGS, 0xf0ffu, how << 8);
}

/* 06085E94: see-through ratio of layers; 32 and more is off. */
void nx_mix(u32 layers, u32 v)
{
    static const struct { uint16_t layers, bit; uint8_t reg, high; } k[] = {
        {6, 1, 0, 0}, {0x88, 2, 0, 1}, {0x10, 4, 2, 0}, {0x20, 8, 2, 1}, {1, 0x10, 4, 2} };
    u32 control = SPRITE_REGS + 12u, i;
    int on;
    v &= 0xffu;
    on = v < 0x20u;
    touch(0x80u);
    bits16(control, 0xfcffu, 0);
    for (i = 0; i < 8u; i++) {
        if (!(layers & 0x100u << i)) continue;
        bits16(control, 0xffbfu, on ? 0x40u : 0);
        if (!on) continue;
        touch(0x10u);
        bits16(RATIO + (i >> 1) * 2u, i & 1u ? 0xffu : 0xff00u, i & 1u ? v << 8 : v);
    }
    for (i = 0; i < 5u; i++) {
        if (!(layers & k[i].layers)) continue;
        bits16(control, 0xffffu ^ k[i].bit, on ? k[i].bit : 0);
        if (!on) continue;
        touch(8u);
        if (k[i].high == 2u) w16(RATIO2 + k[i].reg, v);
        else bits16(RATIO2 + k[i].reg, k[i].high ? 0xffu : 0xff00u, k[i].high ? v << 8 : v);
    }
}

/* 06087138: add to the colours of layers, set A or B. */
void nx_colour_offset(u32 set, u32 layers, u32 r, u32 g, u32 b)
{
    static const struct { u32 layer; uint8_t bit; } k[] = {
        {0x100, 6}, {4, 0}, {8, 1}, {0x10, 2}, {0x20, 3}, {1, 4}, {0x80000, 5} };
    u32 a = OFFSET + (set ? 10u : 4u), i;
    touch(4u);
    w16(a, r); w16(a + 2u, g); w16(a + 4u, b);
    for (i = 0; i < 7u; i++) {
        u32 bit = 1u << k[i].bit;
        if (!(layers & k[i].layer)) continue;
        bits16(OFFSET, 0xffffu ^ bit, bit);
        bits16(OFFSET + 2u, 0xffffu ^ bit, (set << k[i].bit) & 0xffffu);
    }
}

/* 060851AA, 060851F0: begin and end changes to a layer. */
void nx_layer_begin(u32 layer) { if (r16s(CHANGE) == 1) w16(CHANGE, 0); w32(WHICH, layer); }
void nx_layer_end(void) { changed(); }

/* 06085200: place of the layer. */
void nx_layer_place(u32 x, u32 y)
{
    switch (r32(WHICH)) {
    case 4: w32(SCROLL, x); w32(SCROLL + 4u, y); break;
    case 8: w32(SCROLL + 16u, x); w32(SCROLL + 20u, y); break;
    case 0x10: w16(SCROLL + 0x20u, x >> 16); w16(SCROLL + 0x22u, y >> 16); break;
    case 0x20: w16(SCROLL + 0x24u, x >> 16); w16(SCROLL + 0x26u, y >> 16); break;
    default: nx_failed();
    }
}

static s32 scale_limit(s32 v) { return v > 0xff0000 ? 0xff0000 : v ? v < 0x4000 ? 0x4000 : v : 0x10000; }

/* 06085456: size of the layer. */
void nx_layer_scale(s32 x, s32 y)
{
    u32 a = r32(WHICH) == 8u ? 0x18u : 8u;
    w32(SCROLL + a, (u32)fxdiv(0x10000, scale_limit(x)));
    w32(SCROLL + a + 4u, (u32)fxdiv(0x10000, scale_limit(y)));
}

/* 06084034: colour behind everything, one or a line each. */
void nx_back_colour(u32 at, u32 count, u32 from)
{
    count &= 0xffffu;
    if (count != 1u && count != r16u(0x06097408u)) return;
    at &= 0x7ffffu;
    nx_copy_words(at | 0x25e00000u, from, count << 1);
    w32(SCROLL + 0x3cu, at >> 1 | (count != 1u ? 0x80000000u : 0));
    changed();
}

/* 060846B4 */
u32 nx_layer_clear(u32 l) { nx_fill(l, 0, 9); w16(l + 10u, 0); nx_fill(l + 12u, 0, 0x40); return 0x10; }

/* 060846F2: set up a tiled layer: 4, 8, 10 or 20. */
void nx_layer_setup(u32 layer, u32 l)
{
    static const struct { uint8_t on, reg, shift, pattern, plane, map; } k[4] = {
        {0, 0, 0, 8, 0, 0x18}, {1, 0, 8, 10, 2, 0x1c}, {2, 2, 0, 12, 4, 0x20}, {3, 2, 4, 14, 6, 0x24} };
    u32 n = layer == 4u ? 0 : layer == 8u ? 1u : layer == 0x10u ? 2u : 3u;
    u32 a = REGS2 + k[n].reg, s = k[n].shift, p, i, size;
    layer = (u32)sx(layer);
    if (layer != 4u && layer != 8u && layer != 0x10u && layer != 0x20u) { nx_failed(); return; }
    bits16(REGS + 0x20u, 0xffffu ^ 1u << k[n].on, (r8u(l) & 1u) << k[n].on);
    bits16(a, 0xffffu ^ 1u << s, (r8u(l + 1u) & 1u) << s);
    p = REGS2 + k[n].pattern;
    w16(p, r16u(l + 10u));
    bits16(p, 0x7fffu, (u32)r8u(l + 2u) << 15);
    bits16(p, 0xbfffu, (r8u(l + 8u) & 1u) << 14);
    bits16(REGS2 + 0x12u, 0xffffu ^ 3u << k[n].plane, (r8u(l + 3u) & 3u) << k[n].plane);
    if (n < 2u) {
        bits16(a, 0xffffu ^ 0xcu << s, (r8u(l + 4u) & 3u) << (s + 2u));
        bits16(a, 0xffffu ^ 0x70u << s, (r8u(l + 5u) & 7u) << (s + 4u));
        bits16(a, 0xffffu ^ 2u << s, (r8u(l + 6u) & 1u) << (s + 1u));
    } else bits16(a, 0xffffu ^ 2u << s, (r8u(l + 5u) & 1u) << (s + 1u));
    p = REGS2 + 0x14u;
    bits16(p, 0xffffu ^ 0xfu << (n * 4u), 0);
    if (r8u(l + 6u) == 1u) {
        size = 0;
        w16(p, r16u(p) | (((r32(l + 12u) + 0xda200000u) >> 17 & 7u) << (n * 4u)));
    } else {
        size = r8u(l + 2u) == 1u ? (r8u(l + 1u) ? 0x800u : 0x2000u) : (r8u(l + 1u) ? 0x1000u : 0x4000u);
        w16(p, r16u(p) | ((((r32(l + 12u) + 0xda200000u) / size & 0x1c0u) >> 6) << (n * 4u)));
    }
    for (i = 0; i < 2u; i++) {
        u32 from = l + 12u + i * 8u, to = REGS2 + k[n].map + i * 2u;
        if (!size) size = 0x20000u; /* bitmap layers have no pages */
        w16(to, (r32(from) + 0xda200000u) / size & 0x3fu);
        w16(to, r16u(to) | (((r32(from + 4u) + 0xda200000u) / size & 0x3fu) << 8));
    }
    changed();
}

/* 06085588: copy the layer registers to the screen hardware. */
void nx_registers_write(void)
{
    u32 to = r32(0x06095274u);
    nx_copy_words(to, REGS, 0x28); nx_copy_words(to + 0x28u, REGS2, 0x48);
    nx_copy_words(to + 0x70u, SCROLL, 0x40); nx_copy_words(to + 0xb0u, 0x06095328u, 0x10);
    nx_copy_words(to + 0xc0u, 0x06095338u, 0x20);
}

/* 0608575C: copy the changed priority and colour registers. The library's own
 * fades, which would run first, are never started by the game. */
void nx_registers_write_some(void)
{
    static const struct { uint8_t bit, size; u32 to, from; } k[] = {
        {0x80, 0x10, 0x0609740c, SPRITE_REGS}, {0x40, 8, 0x06097410, PRIORITY}, {0x20, 6, 0x06097414, PRIORITY2},
        {0x10, 8, 0x06097418, RATIO}, {8, 8, 0x0609741c, RATIO2}, {4, 0x10, 0x06097420, OFFSET} };
    u32 i;
    for (i = 0; i < 6u; i++)
        if (r8u(TOUCHED) & k[i].bit) { nx_copy_words(r32(k[i].to), k[i].from, k[i].size); w8(TOUCHED, r8u(TOUCHED) & ~(u32)k[i].bit); }
}

/* 0608562C */
void nx_registers_update(void)
{
    if (r16s(CHANGE) == 1) { nx_registers_write(); w16(CHANGE, 0); }
    else if (r16s(CHANGE) == 2) {
        nx_copy_words(r32(0x06095260u), r32(0x06095264u), (u32)r16u(0x060973f8u) << 2);
        nx_copy_words(r32(0x06095268u), r32(0x0609526cu), (u32)r16u(0x060973fau) << 2);
        nx_registers_write();
        w16(CHANGE, 0);
    }
    nx_registers_write_some();
}

/* 06086ECC: pictures per display interval; FFFF and FFFE draw at will. */
void nx_swap_mode(u32 n)
{
    u32 mode = r16u(0x060972beu);
    n &= 0xffffu;
    if (n >= 0xfffeu) {
        w16(0x06097424u, n == 0xffffu ? 2u : 3u); w32(0x06097428u, 0);
        w16(0x25d00002u, mode | 3u);
    } else {
        w32(0x06097428u, !(n & 0x8000u));
        n &= 0x7fffu;
        w16(0x06097424u, n > 1u);
        w16(0x25d00002u, n > 1u ? mode | 3u : mode);
    }
    w32(SWAP_EVERY, n);
}

/* 06086F52: wait until the drawn picture is on the screen. */
void nx_frame_wait(void)
{
    if (!r32(SWAP_EVERY)) return;
    w32(SWAP_WAIT, 1);
    while (r32(SWAP_WAIT)) nx_platform_vblank();
    while (r32(0x06097438u)) nx_platform_vblank();
}

/* ---- layers of the game ---- */

/* 060380BC: clear a layer. */
void nx_layer_wipe(u32 n)
{
    u32 wide = n == 1u || n == 2u;
    nx_clear(r32(n * 4u + 0x0604b914u), wide ? 0x40u : 0x100u);
    nx_fill_longs(r32(n * 4u + 0x0604b904u), wide ? 0x4000 : 0x1000, r32(n * 4u + 0x0604b940u));
}

/* 06038108 */
void nx_layers_wipe(void)
{
    nx_layer_wipe(0); nx_layer_wipe(1); nx_layer_wipe(2);
    nx_clear(0x25e7e000u, 0x20); nx_fill_words(0x25e7c000u, 0x1000, 0xf00);
}

/* 0603813E */
void nx_layer_tiles(u32 on)
{
    u32 l = LAYERS + LAYER, copy = nx_push(LAYER);
    nx_copy(copy, l, LAYER);
    w8(l + 5u, on ? 1u : 0u);
    if (on) w32(0x0604b944u, 0x1000u);
    nx_layer_setup(8, l);
    nx_priority(8, r32(LAYER_LEVEL + 4u));
    nx_layer_wipe(1);
    w16(CHANGE, 1);
    nx_frame_wait();
    nx_pop(LAYER);
}

/* 0603851C: letters and colours of the message layer. */
void nx_message_layer(void)
{
    u32 i, block = 0x060488f4u, p;
    bits16(REGS, 0x7fffu, 0); w16(CHANGE, 1); nx_frame_wait();
    for (i = 0; i < 16u; i++) {
        u32 c = 0x060488d2u + i * 2u;
        if (r16u(c)) nx_colours_set(0x20, 0x1f0u + i, 1, c);
    }
    p = nx_high_take(nx_packed_size(block));
    if (!p) nx_failed();
    nx_extract(block, p);
    nx_memmove(0x25e7e000u, p, nx_packed_size(block));
    nx_high_give(p);
    nx_clear(0x25e7c000u, 0x1000);
    nx_debug_layer();
    bits16(REGS, 0x7fffu, 0x8000u); w16(CHANGE, 1); nx_frame_wait();
}

static void layer_show(s32 n, u32 on)
{
    u32 l = LAYERS + (u32)n * LAYER, bit = r32(LAYER_BITS + (u32)n * 4u);
    if (n > 3 || n < 0) { nx_failed(); return; }
    w8(l, on);
    nx_layer_setup(bit, l);
    nx_priority(bit, on ? r32(LAYER_LEVEL + (u32)n * 4u) : 0);
}

/* 06038794, 060387F4, 06038848, 060388A0: show and hide a layer, the last two at once. */
void nx_layer_on(s32 n) { layer_show(n, 1); }
void nx_layer_off(s32 n) { layer_show(n, 0); }
void nx_layer_on_now(s32 n) { layer_show(n, 1); w16(CHANGE, 1); nx_frame_wait(); }
void nx_layer_off_now(s32 n) { layer_show(n, 0); w16(CHANGE, 1); nx_frame_wait(); }

/* 060388CC, 06038908: sprites over the layers in their order, or hidden. */
void nx_sprites_on(void)
{
    static const uint8_t k[8] = {2, 1, 0, 3, 4, 5, 6, 7};
    u32 i;
    for (i = 0; i < 8u; i++) nx_priority(0x100u << i, k[i]);
}
void nx_sprites_off(void) { nx_priority(0xff00u, 0); }

/* 06038910: scroll a layer. */
void nx_layer_scroll(u32 n, u32 x, u32 y) { nx_layer_begin(4u << (n & 31u)); nx_layer_place(x, y); nx_layer_end(); }

/* 0603893A: colours of a layer. */
void nx_layer_colours(u32 n, u32 from, u32 at, u32 count) { nx_colours_set(r32(n * 4u + LAYER_BITS), at, (s32)count, from); }

/* 06038A24 */
void nx_view_tint(u32 r, u32 g, u32 b) { nx_colour_offset(0, 0x11c, r, g, b); }

/* 06038B30: size of the first two layers. */
void nx_layer_zoom(u32 n, s32 x, s32 y)
{
    if (n > 1u) return;
    bits16(SCROLL + 0x28u, n ? 0xfeffu : 0xfffeu, x < 0x10000 ? n ? 0x100u : 1u : 0);
    nx_layer_begin(n ? 8 : 4); nx_layer_scale(x, y); nx_layer_end();
}

/* 06038C02 */
void nx_back_black(void) { u32 t = nx_push(0x1c0); nx_fill(t, 0, 0x1c0); nx_back_colour(0x25e7f000u, 0xe0, t); nx_pop(0x1c0); }

/* 06038C36: a sprite with other colours. */
s32 nx_sprite_colours(u32 x, u32 y, u32 clut, u32 a, u32 texture, u32 b, u32 c)
{
    u32 at = (texture & 0xffffu) * 10u + 4u;
    s32 was = r16s(r32(0x060951b4u) + at);
    if ((clut & 0xffffu) != 0xffffu) w16(r32(0x060951b4u) + at, clut);
    nx_cmd_sprite(x, y, clut, a, texture, b, c);
    w16(r32(0x060951b4u) + at, (u32)was);
    return was;
}

/* 06038C8E: colour cycling. */
void nx_cycle_colours(u32 on)
{
    if (!on) { w32(CYCLE, 0); return; }
    w32(CYCLE, 1); w16(CYCLE + 4u, 0x8000u); w32(CYCLE + 8u, 1);
    w32(0x06080c80u, 0); w32(0x06080c84u, 0); w32(0x06080c88u, 0);
}

/* 06038D08: white out; negative ends it. */
u32 nx_whiten(s32 on)
{
    if (on < 0) {
        if (r32(FADE + 12u)) { nx_clear(FADE, 16); nx_colour_offset(0, 0x11c, 0, 0, 0); }
        return 1;
    }
    if (r32(FADE + 12u)) return 0;
    nx_clear(FADE, 16);
    w32(FADE + 12u, 1);
    return 1;
}

/* 06038D60: coloured flash of the view. */
void nx_flash(s32 kind, s32 turn)
{
    u32 k = (u32)(kind - 1) * 8u + 0x0604b964u;
    s32 v;
    if (kind > 4) nx_failed();
    nx_fill(FLASH, 0, 8);
    if (!kind) { nx_colour_offset(0, 0x11c, 0, 0, 0); return; }
    nx_copy(FLASH, k, 6);
    w16(FLASH + 4u, (u32)(r16s(FLASH + 4u) * sx((u32)turn)));
    w16(FLASH + 6u, (u32)kind);
    v = r16s(FLASH);
    nx_colour_offset(0, 0x11c, (u32)v, (u32)v, (u32)v);
    add16(FLASH, (u32)(sx((u32)smod(0xff, r16s(FLASH + 4u))) * r16s(k + 4u)));
}

/* 0603EBF0: moving colours of the pointers. */
void nx_colour_steps(void)
{
    u32 a;
    for (a = 0x06082694u; a < 0x060826c4u; a += 12u) {
        if (!r8u(a) || (int16_t)add16(a + 2u, 0xffffu)) continue;
        nx_copy_words(r32(a + 8u), r32(a + 4u), 8);
        add32(a + 4u, 8);
        w16(a + 2u, 3);
        add8(a + 1u, 4);
        if (r8s(a + 1u) > 'K') w8(a, 0);
    }
}

/* 06038E30: colour changes of every display interval. */
void nx_colours_run(void)
{
    u32 a, i;
    if (r32(CYCLE)) {
        u32 v = r16u(CYCLE + 4u) & 0x1fu;
        if (!r32(CYCLE + 8u)) { v--; if (!(v & 0xffffu)) w32(CYCLE + 8u, 1); }
        else { v++; if (v == 0x1fu) w32(CYCLE + 8u, 0); }
        bits16(CYCLE + 4u, 0xffe0u, v & 0xffffu);
        w16(0x25f00018u, r16u(CYCLE + 4u));
        if (!r32(0x06080c80u)) {
            u32 n = r32(0x06080c84u), p = r32(0x06080c78u);
            for (i = 0; i < 3u; i++) w16(0x25f00100u + i * 2u, r16u(p + n * 2u + i * 0x20u));
            w32(0x06080c80u, 4); w32(0x06080c84u, (n + 1u) & 15u);
            n = r32(0x06080c88u);
            w16(0x25f00106u, r16u(n * 2u + r32(0x06079b08u)));
            w32(0x06080c88u, (n + 1u) & 0x1fu);
        }
        add32(0x06080c80u, 0xffffffffu);
        for (i = 0, a = 0x06080ae4u; i < 4u; i++, a += 3u) {
            if (!r8u(a) || (int8_t)add8(a + 1u, 0xffu) >= 1) continue;
            if ((int8_t)add8(a + 2u, 1) < ' ') {
                w16((i + 1u) * 0x20u + 0x25f00006u, r16u(i * 0x40u + r32(0x06080c7cu) + (u32)(r8s(a + 2u) * 2)));
                w8(a + 1u, 2);
            } else w8(a, 0);
        }
    }
    nx_colour_steps();
    if (r16u(FLASH + 6u)) {
        u32 v = add16(FLASH, r16u(FLASH + 4u));
        nx_colour_offset(0, 0x11c, v, v, v);
        if (r16s(FLASH) == r16s(FLASH + 2u)) w16(FLASH + 6u, 0);
    }
    if (r32(FADE + 12u)) {
        if (r32(FADE + 8u) == 1u) {
            if ((int16_t)add16(FADE, 0u - 16u) < 1) { nx_colour_offset(0, 0x11c, 0, 0, 0); w32(FADE + 12u, 0); }
        } else if ((int16_t)add16(FADE, 16) >= 0xff) { w16(FADE, 0xff); w32(FADE + 8u, 1); }
        nx_colour_offset(0, 0x10c, r16u(FADE), r16u(FADE + 2u), r16u(FADE + 4u));
    }
}

/* 0603902E: let four empty pictures pass. */
void nx_frames_flush(void)
{
    u32 i;
    for (i = 0; i < 4u; i++) { nx_frame_begin(1); nx_frame_end(); nx_frame_wait(); }
}

/* ---- display interrupts and the pad ---- */

/* 0603908C: start of the vertical blank. */
void nx_blank_in(void)
{
    if (r16s(0x06097424u) != 1 || (s32)add32(0x06097430u, 1) >= r32s(SWAP_EVERY)) nx_registers_update();
    add32(0x0604b988u, 1);
}

/* 06086FFC: picture change at the end of the vertical blank. */
void nx_swap_step(void)
{
    s32 kind = r16s(0x06097424u);
    if (kind == 0) w32(0x060967fcu, 4);
    else if (kind == 2 && r32(SWAP_WAIT)) w32(0x060967fcu, 2);
    else if (kind == 3 && r32(SWAP_WAIT)) w32(0x060967fcu, 3);
    else if (kind == 1 && r32s(SWAP_EVERY) <= r32s(0x06097430u)) {
        if (r32(SWAP_WAIT)) w32(0x060967fcu, 1);
        w32(0x06097430u, 0);
    }
    kind = r32s(0x060967fcu);
    if (kind == 1 || kind == 2) w16(0x25d00002u, 3);     /* show the other picture */
    if (r32(0x060967fcu)) { w32(0x060967fcu, 0); w32(0x06097438u, 0); w32(SWAP_WAIT, 0); }
}

/* 060390A0: end of the vertical blank: buttons, commands and colours.
 * The packet is the pad's Saturn report: kind, on, buttons, then movement;
 * 0 when nothing is connected. */
void nx_blank_out(u32 packet)
{
    enum { HELD = 0x0604b990, NEW = 0x0604b992, ANY = 0x0604b994, WAS = 0x0604b99c };
    u32 kind = 0;
    nx_swap_step();
    if (!packet) { w16(HELD, 0); w16(NEW, 0); }
    else {
        kind = r8u(packet);
        if (kind == 0x20u && r8u(packet + 1u)) {
            u32 b = r8u(packet + 2u);
            w16(HELD, (b & 1u ? 0x400u : 0) | (b & 4u ? 0x100u : 0) | (b & 2u ? 0x200u : 0) | (b & 8u ? 0x800u : 0));
        } else {
            w16(0x0604b99eu, r16u(HELD));
            w16(HELD, ~(u32)r16u(packet + 2u));
            if (kind == 0x10u && r8u(packet + 1u) == 6u) { w32(0x0607979cu, 3); nx_stick_directions(packet); }
            else if (!kind && r8u(packet + 1u)) w32(0x0607979cu, 0);
            else { w16(HELD, 0); w16(NEW, 0); }
        }
        w16(NEW, (r16u(HELD) ^ r16u(WAS)) & r16u(HELD));
        w16(ANY, r16u(ANY) | r16u(NEW));
    }
    w16(0x0604b998u, 0); w16(0x0604b996u, 0);
    w16(WAS, r16u(HELD));
    if ((r16u(HELD) & 0xf00u) == 0xf00u) w32(0x06080c8cu, 1);
    nx_input(packet);
    add32(0x0604b984u, 1); add32(0x0604b98cu, 1);
    if (!r32(0x06049b54u)) {
        if (r16u(NEW) & 0x700u) w32(0x06080c90u, 1);
        if (r32(0x06079e14u)) add32(0x06049b50u, 1);
    }
    nx_colours_run();
}

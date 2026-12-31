/* Memory lists, file unpacking, bitmaps and text
 * (yam/memman.c, yam/extract.c, yam/dslide.c, yam/bmplib.c, yam/text.c). */

#include "nexus_v1_play_internal.h"
#include "nexus_v1_play_platform.h"

enum { LOW_LIST = 0x060798bc, HIGH_LIST = 0x060798c0, PACKS = 0x060798c4,
       TARGET = 0x060795b0, SCREEN = 0x0607965c, SPREAD = 0x060795c0, FONTS = 0x06079650,
       ITEMS = 0x06064610, PICTURES = 0x06064618, PICTURE_DATA = 0x0606461c,
       COLOURS = 0x060795c4, TEXT = 0x06080cbc, SEED = 0x060798b8, FRAMES = 0x0604b98c,
       TILES = 0x25e5c000 };

/* ---- free lists of eight byte units ---- */

/* 060281F4: take memory from the low (0) or high list. */
u32 nx_heap_take(u32 size, u32 high)
{
    u32 list = high ? HIGH_LIST : LOW_LIST, first = r32(list), before = first, at, units;
    units = ((size + 7u) >> 3) + 1u;
    for (at = r32(first); ; before = at, at = r32(at)) {
        u32 have = r32(at + 4u);
        if (have >= units) {
            if (have == units) w32(before, r32(at));
            else { w32(at + 4u, have - units); at += (have - units) * 8u; w32(at + 4u, units); }
            w32(list, before);
            return at + 8u;
        }
        if (at == first) return 0;
    }
}

/* 0602825A: give memory back. */
void nx_heap_give(u32 p, u32 high)
{
    u32 list = high ? HIGH_LIST : LOW_LIST, at = p - 8u, q, next;
    if (!p) return;
    for (q = r32(list); ; q = next) {
        next = r32(q);
        if (at > q && at < next) break;
        if (q >= next && (at > q || at < next)) break;
    }
    if (at + r32(at + 4u) * 8u == next) { add32(at + 4u, r32(next + 4u)); w32(at, r32(next)); }
    else w32(at, next);
    if (q + r32(q + 4u) * 8u == at) { add32(q + 4u, r32(at + 4u)); w32(q, r32(at)); }
    else w32(q, at);
    w32(list, q);
}

/* 06028394, 06028420: low or high memory. */
u32 nx_low_take(u32 size) { u32 p = nx_heap_take(size, 0); if (!p) nx_failed(); return p; }
u32 nx_high_take(u32 size) { u32 p = nx_heap_take(size, 1); if (!p) nx_failed(); return p; }

/* 060281A4 */
u32 nx_clear_longs(u32 p, u32 size) { u32 i; for (i = 0; i < size >> 2; i++) w32(p + i * 4u, 0); return size >> 2; }

/* 06028490: cleared high memory. */
u32 nx_high_cleared(u32 size)
{
    u32 p = nx_high_take(size);
    if (p) nx_clear_longs(p, size);
    return p;
}

/* 060284DC, 060284E0 */
void nx_low_give(u32 p) { nx_heap_give(p, 0); }
void nx_high_give(u32 p) { nx_heap_give(p, 1); }

/* 06027E3A: size of a file. */
u32 nx_file_size(u32 name)
{
    char s[24];
    u32 i, f;
    for (i = 0; i < 23u && r8u(name + i); i++) s[i] = (char)r8u(name + i);
    s[i] = 0;
    f = nx_platform_file_open(s);
    return f ? nx_platform_file_size(f) : 0;
}

/* 060284EC: load a pack of numbered parts. */
void nx_pack_load(u32 name, s32 slot, u32 high)
{
    u32 size, p;
    if (slot > 5) nx_failed();
    size = nx_file_size(name);
    p = high ? nx_high_take(size) : nx_low_take(size);
    if (!p) { nx_failed(); return; }
    if (r32s(nx_file_load(name, p)) < 0) nx_failed();
    w16(p + 10u, high);
    w32(PACKS + (u32)slot * 4u, p);
}

/* 06028568: free a pack. */
void nx_pack_free(s32 slot)
{
    u32 a = PACKS + (u32)slot * 4u, p = r32(a);
    if (slot > 5 || !p) { nx_failed(); return; }
    nx_heap_give(p, r16s(p + 10u) != 0);
    w32(a, 0);
}

/* 060285DC: a part of a pack by its four letters and number. */
u32 nx_pack_part(u32 tag, u32 number, s32 slot)
{
    u32 pack, e;
    if (slot > 5) nx_failed();
    pack = r32(PACKS + (u32)slot * 4u);
    if (!pack) return 0;
    for (e = pack + 12u; r32(e) != 0x4c415354u; e += 12u)
        if (r32(e) == tag && r32(e + 4u) == number) return pack + r32(e + 8u) + 8u;
    return 0;
}

/* 06028688, 06028692: parts of the screen to redraw. */
void nx_redraw_add(u32 bits) { w32(0x060798e0u, r32(0x060798e0u) | bits); }
void nx_redraw_set(u32 bits) { w32(0x060798e0u, bits); }

/* 06028698: change the kind of screen. */
void nx_screen_kind(u32 kind) { w32(0x06079b18u, r32(0x060798dcu)); w32(0x060798dcu, kind); }

/* 06027CB0, 06027CE0, 06027CF6: fill. */
void nx_clear(u32 p, u32 size) { nx_fill(p, 0, size); }
void nx_fill_longs(u32 p, s32 size, u32 v) { s32 n; for (n = size >> 2; n; n--, p += 4u) w32(p, v); }
void nx_fill_words(u32 p, s32 size, u32 v) { s32 n; for (n = size >> 1; n; n--, p += 2u) w16(p, v); }

/* 06027E12 */
void nx_rect(u32 x0, u32 y0, u32 x1, u32 y1, u32 r) { w16(r, x0); w16(r + 2u, y0); w16(r + 4u, x1); w16(r + 6u, y1); }

/* 06027ED0: sort records with an order routine. */
void nx_sort(u32 list, s32 count, s32 size, u32 after)
{
    s32 gap = count, swaps, i, k;
    do {
        gap = gap * 10 / 13;
        if (!gap) gap = 1;
        else if (gap == 9 || gap == 10) gap = 11;
        swaps = 0;
        for (i = 0; i < count - gap; i++) {
            u32 a = list + (u32)(i * size), b = list + (u32)((i + gap) * size);
            if (!nx_call(after, a, b, 0, 0)) continue;
            for (k = 0; k < size; k++) { u32 t = r8u(a + (u32)k); w8(a + (u32)k, r8u(b + (u32)k)); w8(b + (u32)k, t); }
            swaps++;
        }
    } while (swaps || gap > 1);
}

/* 06027FB0 */
s32 nx_clamp(s32 low, s32 v, s32 high) { return v < low ? low : high < v ? high : v; }

/* 06027FC6 */
void nx_random_reset(void) { w32(SEED, 1); }

/* 06027FE6, 06028006: 0..1 with the clock mixed in, and 0..3. */
u32 nx_coin(void) { u32 v = r32(SEED) * 0xbb40e62du + 11u; w32(SEED, v); return (r32(FRAMES) + (v >> 8)) & 1u; }
u32 nx_random4(void) { u32 v = r32(SEED) * 0xbb40e62du + 11u; w32(SEED, v); return v >> 8 & 3u; }

/* 0602802C */
s32 nx_scaled(u32 a, u32 shift, u32 b) { return (s32)((a & 0xffffu) * (b & 0xffffu)) >> (shift & 31u); }

/* 06028042: turn a vector. */
void nx_turn(s32 angle, s32 x, s32 y, u32 out)
{
    s32 s = nx_sin((u32)sx((u32)angle)), c = nx_cos((u32)sx((u32)angle));
    w32(out + 4u, (u32)(fxmul(x, s) + fxmul(y, c)));
    w32(out, (u32)(fxmul(x, c) - fxmul(y, s)));
}

/* 060280AE */
void nx_vec_clear(u32 v) { w32(v, 0); w32(v + 4u, 0); w32(v + 8u, 0); }

/* 0602815C */
u32 nx_round4(u32 v) { return (v + 3u) & ~3u; }

/* 06028176 */
u32 nx_pack_bytes(u32 a, u32 b, u32 c)
{ return (a & 0xffu) << 24 | (b & 0xffu) << 16 | (c & 0xffu) << 8 | (c & 0xffu); }

/* ---- unpacking ---- */

/* 06024D80: LZSS with a 4 KB ring starting at FEE. */
u32 nx_unpack(u32 from, u32 to, s32 left)
{
    u32 ring = nx_high_cleared(0x1011u), flags = 0, at = 0xfeeu;
    if (!ring) nx_failed();
    while (ring) {
        flags >>= 1;
        if (!(flags & 0x100u)) {
            if (!left) break;
            flags = r8u(from++) | 0xff00u; left--;
        }
        if (flags & 1u) {
            u32 v;
            if (!left) break;
            left--; v = r8u(from++);
            w8(ring + at, v); w8(to++, v);
            at = (at + 1u) & 0xfffu;
        } else {
            u32 place, end;
            if ((left -= 2) < 0) break;
            place = r8u(from) | (r8u(from + 1u) << 4 & 0xf00u);
            end = place + (r8u(from + 1u) & 15u) + 2u;
            from += 2u;
            for (; place <= end; place++) {
                u32 v = r8u(ring + (place & 0xfffu));
                w8(ring + at, v); w8(to++, v);
                at = (at + 1u) & 0xfffu;
            }
        }
    }
    nx_high_give(ring);
    return 0;
}

/* 06024CBE */
u32 nx_packed_size(u32 p) { return r32(p + 8u); }

/* 06024CC2: unpack a PRS3 block; returns its size. */
u32 nx_extract(u32 p, u32 to)
{
    u32 size = 0, how;
    w32(0x06079858u, 0);
    if (r32(p) != 0x50525333u) { w32(0x06079858u, 1); return 0; }
    how = r16u(p + 6u); size = r32(p + 8u);
    if (how == 1u) nx_unpack(p + 16u, to, r32s(p + 12u));
    else if (how == 2u) nx_failed();
    else { w32(0x06079858u, 2); size = 0; }
    return size;
}

/* 06024FCE: undo run lengths. */
u32 nx_unrun(u32 p, u32 to, s32 left)
{
    u32 mark = r8u(p), v, n;
    w32(0x0602502cu, p); w32(0x06025030u, to); w32(0x06025034u, (u32)left);
    p++; left--;
    while (left > 0) {
        if (r8u(p) != mark) { w8(to++, r8u(p++)); left--; continue; }
        n = r8u(p + 1u);
        if (!n) { w8(to++, mark); p += 2u; left -= 2; continue; }
        v = r8u(p + 2u); p += 3u; left -= 3;
        nx_fill(to, v, n + 2u); to += n + 2u;
    }
    return 0x20000000u;
}

/* ---- bitmaps; the target holds start, line length, width, height, origin ---- */

/* 0602273E: draw to the screen. */
void nx_target_screen(void)
{
    w32(SCREEN, 0x25e00000u); w32(SCREEN + 4u, 0x200u); w32(SCREEN + 8u, 0x140u); w32(SCREEN + 12u, 0xe0u);
    w32(SCREEN + 16u, 0);
    w32(TARGET, SCREEN);
}

/* 0602275E: change the target. */
u32 nx_target(u32 target) { u32 was = r32(TARGET); w32(TARGET, target); return was; }

static u32 pitch(void) { return r32(r32(TARGET) + 4u); }

/* 06022898: address of a point. */
u32 nx_pixel(s32 x, s32 y)
{
    u32 t = r32(TARGET);
    return (u32)(r16s(t + 16u) + x) + r32(t) + (u32)((y + r16s(t + 18u)) * r32s(t + 4u));
}

/* 0602757A: colours of an item palette. */
u32 nx_item_palette(s32 n) { return (u32)n * 0x20u + r32(0x06064614u); }

/* 060228BA: match the item palettes with the screen's. */
void nx_palettes_match(u32 screen)
{
    s32 i, k, c;
    for (i = 0; i < 8; i++) nx_colours_set(0x100u, (u32)i * 16u + 0x170u, 16, nx_item_palette(i));
    for (i = 0; i < 8; i++) {
        u32 p = nx_item_palette(i), out = COLOURS + (u32)i * 16u;
        w8(out, 0);
        for (k = 1; k < 16; k++) {
            for (c = 0x80; c < 0x100 && r16u(screen + (u32)c * 2u) != r16u(p + (u32)k * 2u); c++) {}
            if (c > 0xff) nx_failed();
            w8(out + (u32)k, (u32)c);
        }
    }
}

/* 06022766: tables for text and items. */
void nx_bitmaps_init(void)
{
    u32 i;
    nx_debug_layer();
    nx_target_screen();
    w32(SPREAD, nx_low_take(0x400u));
    for (i = 0; i < 0x100u; i++)
        w32(r32(SPREAD) + i * 4u, (i & 0xc0u) << 18 | (i & 0x30u) << 12 | (i & 12u) << 6 | (i & 3u));
    for (i = 0; i < 3u; i++) {
        u32 p = nx_pack_part(0x464f4e54u, i, 1);
        w32(0x060795b4u + i * 4u, p);
        if (!p) nx_failed();
        w32(FONTS + i * 4u, p + 0x1cu);
    }
    nx_palettes_match(r32(0x060798e4u));
    nx_screen_clear();
}

/* 06022A02: picture of an item, 16 by 16; 0 when it has none. */
u32 nx_item_picture(u32 item, u32 to)
{
    u32 n, p, i, colours, number;
    if (r16s(item) == 15) n = 0x42u;
    else {
        n = r16u((u32)(r16s(item) * 0x28) + r32(ITEMS) + 0x14u) & 0xffu;
        if (n == 0xffu) return 0;
    }
    p = n * 2u + r32(PICTURES);
    if (r8u(p) == 0xffu) return 0;
    colours = r8u(p) * 16u + COLOURS;
    number = r8u(p + 1u);
    if (r16s(item) == 0x42) number += r16u(item + 2u) >> 2 & 3u;
    p = (number & 0xffu) * 0x80u + r32(PICTURE_DATA);
    for (i = 0; i < 0x80u; i++, p++, to += 2u) {
        w8(to, r8u(colours + (r8u(p) >> 4)));
        w8(to + 1u, r8u(colours + (r8u(p) & 15u)));
    }
    return 1;
}

/* One letter, four pixels a byte; back < 0 leaves the ground as it is. */
static void letter(u32 to, u32 p, u32 colour, s32 back, u32 width)
{
    u32 x, y, table = r32(SPREAD), bytes = width == 12u ? 3u : 2u;
    for (y = 0; y < 12u; y++, p += bytes, to += pitch())
        for (x = 0; x < width; x++) {
            u32 v = r8u(table + r8u(p + (x >> 2)) * 4u + (x & 3u));
            if (v) w8(to + x, v + colour);
            else if (back >= 0) w8(to + x, (u32)back);
        }
}

/* 06022ADC, 06022CCC, 06022D3A, 06022F84: narrow and wide letters without and with a ground. */
void nx_letter_narrow(u32 to, u32 p, u32 colour) { letter(to, p, colour, -1, 6); }
void nx_letter_wide(u32 to, u32 p, u32 colour) { letter(to, p, colour, -1, 12); }
void nx_letter_narrow_on(u32 to, u32 p, u32 colour, u32 back) { letter(to, p, colour, (s32)(back & 0xffu), 6); }
void nx_letter_wide_on(u32 to, u32 p, u32 colour, u32 back) { letter(to, p, colour, (s32)(back & 0xffu), 12); }

/* 06023006: draw a letter; returns its width. */
s32 nx_letter(s32 x, s32 y, u32 code, u32 colour, u32 back)
{
    u32 to = nx_pixel(x, y), t = nx_push(4);
    s32 kind = nx_letter_find((u32)sx(code), t), width;
    if (kind < 0) { nx_pop(4); return 0; }
    width = kind ? 6 : 12;
    letter(to, r32(t), colour, back & 0xffu ? (s32)(back & 0xffu) : -1, (u32)width);
    nx_pop(4);
    return width;
}

/* 06023080: clear the target. */
void nx_screen_clear(void)
{
    u32 t = r32(TARGET), p = nx_pixel(0, 0);
    s32 y;
    for (y = r32s(t + 12u); y >= 0; y--, p += (u32)(r32s(t + 8u) / 4 * 4 + (r32s(t + 4u) - r32s(t + 8u)) / 4 * 4))
        nx_fill(p, 0, r32(t + 8u));
}

/* 060230D2: copy a picture, colour 0 is clear. */
void nx_blit_clear(u32 to, u32 from, s32 w, s32 h)
{
    s32 x;
    for (; h > 0; h--, to += pitch())
        for (x = 0; x < w; x++) { u32 v = r8u(from++); if (v) w8(to + (u32)x, v); }
}

/* 06023108, 06023144: copy a picture. */
u32 nx_blit_bytes(u32 to, u32 from, s32 w, s32 h)
{
    s32 x;
    for (; h > 0; h--, to += pitch()) for (x = 0; x < w; x++) w8(to + (u32)x, r8u(from++));
    return TARGET;
}
u32 nx_blit(u32 to, u32 from, s32 w, s32 h) { return nx_blit_bytes(to, from, w, h); }

/* 06023232: fill at an address. */
u32 nx_fill_at(u32 to, u32 v, s32 w, s32 h)
{
    for (; h > 0; h--, to += pitch()) if (w > 0) nx_fill(to, v, (u32)w);
    return TARGET;
}

/* 060231F6: fill a rectangle. */
void nx_fill_box(u32 r, u32 v)
{
    nx_fill_at(nx_pixel(r16s(r), r16s(r + 2u)), v, r16s(r + 4u) - r16s(r), r16s(r + 6u) - r16s(r + 2u));
}

/* 0602325A: move a rectangle to a point. */
void nx_move_box(s32 x, s32 y, u32 r)
{
    u32 to = nx_pixel(x, y), from = nx_pixel(r16s(r), r16s(r + 2u));
    s32 w = r16s(r + 4u) - r16s(r), h = r16s(r + 6u) - r16s(r + 2u);
    for (; h > 0; h--, to += pitch(), from += pitch()) if (w > 0) nx_copy(to, from, (u32)w);
}

/* 060232B4: frame. */
void nx_frame(u32 to, u32 v, s32 w, s32 h)
{
    u32 line = pitch();
    s32 y;
    if (w > 0) { nx_fill(to, v, (u32)w); nx_fill(to + (u32)(h - 1) * line, v, (u32)w); }
    for (y = 0; y < h; y++) { w8(to + (u32)y * line, v); w8(to + (u32)(w - 1) + (u32)y * line, v); }
}

/* 060234A0, 06023368, 060233DA: fill or clear a rectangle that may not be empty. */
void nx_paint_box(u32 r, u32 v)
{
    if (r16s(r + 4u) <= r16s(r)) nx_failed();
    if (r16s(r + 6u) <= r16s(r + 2u)) nx_failed();
    nx_fill_box(r, v);
}
void nx_clear_box_slow(u32 r) { nx_paint_box(r, 0); }
void nx_clear_box(u32 r) { nx_paint_box(r, 0); }

/* 0602352C: text in 8 by 8 tiles. */
void nx_tile_text(s32 x, s32 y, u32 text, u32 how)
{
    u32 look = how == 1u ? 0x20101000u : how == 2u ? 0x20301000u : 0x20001000u, p;
    if (x > 0x27 || x < 0) nx_failed();
    if (y > 0x1d || x < 0) nx_failed();
    p = (u32)(y * 0x100 + x * 4) + TILES;
    for (; r8u(text); text++, p += 4u) w32(p, r8u(text) << 1 | look);
}

/* 060235B6: fill a box of tiles. */
void nx_tile_box(u32 r, u32 tile)
{
    s32 x, y;
    if (r16s(r) > 0x27 || r16s(r) < 0) nx_failed();
    if (r16s(r + 2u) > 0x1d || r16s(r + 2u) < 0) nx_failed();
    for (y = r16s(r + 2u); y < r16s(r + 6u); y++)
        for (x = r16s(r); x < r16s(r + 4u); x++)
            w32(TILES + (u32)(x * 4 + y * 0x100), (tile & 0xffu) << 1 | 0x20001000u);
}

/* 0602365C: clear the tiles. */
void nx_tiles_clear(void) { nx_fill_longs(TILES, 0x1e00, 0x20001100u); }

/* 06023668: 7 by 7 tiles of a portrait. */
void nx_tile_portrait(s32 x, s32 y, s32 n)
{
    u32 p = (u32)(y * 0x100 + x * 4) + TILES, i, k;
    u32 v = ((u32)n * 0xc40u + r32(0x06079af8u) - 0x25e00000u) >> 5 | 0x20200000u;
    for (i = 0; i < 7u; i++, p += 0xe4u) for (k = 0; k < 7u; k++, p += 4u, v += 2u) w32(p, v);
}

/* 060236BA: a bar: value, limit, rectangle, colours, direction. */
void nx_bar(u32 b)
{
    u32 r = r32(b + 8u), to = nx_pixel(r16s(r), r16s(r + 2u));
    s32 w = r16s(r + 4u) - r16s(r), h = r16s(r + 6u) - r16s(r + 2u), size, n;
    if (r32s(b) < 1) { nx_fill_at(to, r8u(b + 13u), w, h); return; }
    size = r32(b + 16u) ? w : h;
    n = sdiv(size * r32s(b), r32s(b + 4u));
    if (n > size) n = size;
    if (r32(b + 16u)) {
        nx_fill_at(to, r8u(b + 12u), n, h);
        nx_fill_at(to + (u32)n, r8u(b + 13u), w - n, h);
    } else {
        nx_fill_at(to, r8u(b + 13u), w, h - n);
        nx_fill_at(to + (u32)(h - n) * pitch(), r8u(b + 12u), w, n);
    }
}

/* ---- text ---- */

/* 06039378: find the texts. */
void nx_text_init(void)
{
    u32 i, p;
    for (i = 0; i < 5u; i++) { p = nx_pack_part(0x54455854u, i, 1); w32(0x06080c98u + i * 4u, p); if (!p) nx_failed(); }
    p = nx_pack_part(0x5441424cu, 0, 1);
    w32(0x06080cc0u, p);
    if (!p) nx_failed();
    w32(TEXT, 0x06080cacu);
    nx_text_reset(0x06080cacu);
}

/* 06039498: a text by group and number. */
u32 nx_text(s32 group, s32 n)
{
    u32 p;
    if (n < 0) return 0;
    if (group > 4 || group < 0) nx_failed();
    p = r32(0x06080c98u + (u32)group * 4u);
    if (r16s(p) <= n && r16u(p) <= (u32)n) nx_failed();
    return r16u(p + (u32)(n + 1) * 2u) + p;
}

/* 06039524 */
void nx_draw_text_at(u32 at, u32 text) { nx_draw_text(r16s(at), r16s(at + 2u), text); }

/* 0603953A: draw text with codes: 0 colour, 3 new line, 6 place, 7 letters,
 * 8 line height, 9 box. The box scrolls when full. */
void nx_draw_text(s32 x, s32 y, u32 text)
{
    u32 before = r32(TEXT), s = nx_push(16), box = nx_push(8), code;
    w16(before + 6u, 0);
    nx_copy(s, before, 16);
    w32(TEXT, s);
    while ((code = r8u(text)) != 0) {
        int line = 0;
        if (code == 3u) {
            code = r8u(text + 1u); text += 2u;
            if (code == 0) w16(s, r8u(text++));
            else if (code == 3u) line = 1;
            else if (code == 6u) { x = r16s(text); y = r16s(text + 2u); text += 4u; }
            else if (code == 7u) w16(s + 6u, r8u(text++));
            else if (code == 8u) { w16(s + 4u, r16u(text)); text += 2u; }
            else if (code == 9u) { nx_copy(s + 8u, text, 8); text += 8u; x = r16s(s + 8u); y = r16s(s + 10u); }
            else nx_failed();
        } else {
            if (code < 0xe0u) text++;
            else { code = r16u(text); text += 2u; }
            x += nx_letter(x, y, code, r32(0x06048d20u + (u32)(r16s(s) * 4)), (u32)r16s(s + 2u));
            if (r16s(s + 12u) < x) line = 1;
        }
        if (!line) continue;
        y += r16s(s + 4u); x = r16s(s + 8u);
        if (r16s(s + 14u) < y) {
            y -= r16s(s + 4u);
            nx_copy(box, s + 8u, 8);
            w16(box + 2u, r16u(s + 10u) + r16u(s + 4u));
            nx_move_box(r16s(s + 8u), r16s(s + 10u), box);
        }
    }
    w32(TEXT, before);
    nx_pop(8); nx_pop(16);
}

/* 06039738: text settings from the start. */
void nx_text_reset(u32 s)
{
    w16(s, 0); w16(s + 2u, 0); w16(s + 8u, 0); w16(s + 10u, 0);
    w16(s + 12u, 0x13fu); w16(s + 14u, 0xdfu); w16(s + 4u, 12);
}

/* 0603976C, 06039774: settings in use. */
u32 nx_text_settings(u32 s) { u32 was = r32(TEXT); w32(TEXT, s); return was; }
u32 nx_text_settings_now(void) { return r32(TEXT); }

/* 0603977A: find a letter: 1 narrow, 0 wide, -1 none. */
s32 nx_letter_find(u32 code, u32 out)
{
    static const struct { uint16_t from, to; int16_t shift; uint8_t narrow; } k[] = {
        {4, 6, -4, 0}, {6, 0x10, 10, 1}, {0x10, 0xe0, -14, 0},
        {0xe000, 0xe01a, 0x2021, 1}, {0xe01a, 0xe034, 0x2027, 1}, {0xe040, 0xe090, 0x2026, 1},
        {0xe093, 0xe0e0, 0x2024, 1}, {0xe0e0, 0xe0e4, 0x2025, 1}, {0xe0e4, 0xe0f3, 0x1f1d, 1},
        {0xe0f3, 0xe0fa, 0x1f27, 1}, {0xe150, 0xe178, 0x1f82, 0}, {0xe180, 0xe198, 0x1f8b, 1} };
    u32 i;
    if ((r16u(r32(TEXT) + 6u) & 1u) && (code & 0xffffu) > 0x62u && (code & 0xffffu) < 0xb7u) code += 0xe030u;
    code &= 0xffffu;
    if (code == 0xe034u) { w32(out, r32(FONTS + 4u) + 0x24u); return 1; }
    for (i = 0; i < sizeof k / sizeof k[0]; i++)
        if (code >= k[i].from && code < k[i].to) {
            u32 n = code >= 0xe000u ? code + 0xffff0000u + (u32)k[i].shift : code + (u32)k[i].shift;
            w32(out, k[i].narrow ? n * 0x18u + r32(FONTS) : n * 0x24u + r32(FONTS + 4u));
            return k[i].narrow;
        }
    if (code >= 0xe200u) { w32(out, (code - 0xe200u) * 0x24u + r32(FONTS + 8u)); return 0; }
    return -1;
}

/* 06039A38: ASCII to tile text. */
void nx_text_tiles(u32 to, u32 from)
{
    u32 c;
    while ((c = r8u(from++)) != 0) w8(to++, c == ' ' ? 0x80u : c - 0x20u);
    w8(to, 0);
}

/* 06039AB8: ASCII to letter codes. */
void nx_text_letters(u32 to, u32 from)
{
    u32 code = 0;
    s32 c;
    while ((c = r8s(from++)) != 0) {
        if (c == ' ') code = 0xe034u;
        else if (c > 0x20 && c <= 0x2f) code = (u32)c + 0xe0c3u;
        else if (c > 0x20 && c <= 0x39) code = (u32)c + 0xffd6u;
        else if (c > 0x20 && c <= 0x40) code = (u32)c + 0xe0b9u;
        else if (c > 0x20 && c <= 0x5a) code = (u32)c + 0xdfbfu;
        else if (c > 0x60 && c <= 0x7a) code = (u32)c + 0xdfb9u;
        else nx_failed();
        code &= 0xffffu;
        if (code >= 0x100u) w8(to++, code >> 8);
        w8(to++, code);
    }
    w8(to, 0);
}

/* 06039C0C: number of two digits. */
void nx_text_two(u32 to, s32 v)
{
    s32 tens;
    if (v > 99) v = 99;
    tens = v / 10 % 10;
    w8(to, tens ? (u32)tens + '0' : ' ');
    w8(to + 1u, (u32)(v % 10) + '0');
    w8(to + 2u, 0);
}

/* 06039C50: a load in kilograms. */
void nx_text_load(u32 to, s32 v)
{
    s32 a, b;
    if (v > 9999) v = 9999;
    a = v / 1000; v %= 1000;
    b = v / 100; v %= 100;
    w8(to, a ? (u32)a + '0' : ' ');
    w8(to + 1u, a || b ? (u32)b + '0' : ' ');
    w8(to + 2u, (u32)(v / 10) + '0'); w8(to + 3u, '.'); w8(to + 4u, (u32)(v % 10) + '0');
    w8(to + 5u, 'K'); w8(to + 6u, 'g'); w8(to + 7u, 0);
}

/* 06039D50: bytes of a text with codes. */
s32 nx_text_length(u32 p)
{
    s32 n = 0;
    u32 c;
    while ((c = r8u(p)) != 0) {
        u32 step = c >= 0xe0u ? 2u : 1u;
        if (c == 3u) {
            c = r8u(p + 1u);
            step = c == 0 || c == 7u ? 3u : 2u;
            if (c && c != 3u && c != 7u) nx_failed();
        }
        p += step; n += (s32)step;
    }
    return n;
}

/* 06039D22 */
void nx_text_copy(u32 to, u32 from)
{
    s32 n = nx_text_length(from);
    if (n > 0) { nx_copy(to, from, (u32)n); to += (u32)n; }
    w8(to, 0);
}

/* 06023E52: clear the layer the makers wrote messages on. */
u32 nx_debug_layer(void)
{
    w32(0x0607967cu, 0); w32(0x06079680u, 1);
    nx_fill_words(0x25e7c000u, 0x1000, 0xf00u);
    return 0x06079680u;
}

/* Sparks, stars and numbers over the panels (yam/effect2d.c). */

#include "nexus_v1_play_internal.h"

enum { AURAS = 0x06082694, SPARKS = 0x060826c4, SPARK = 0x34, SPARK_END = SPARKS + 0x138, TRAIL = 0x060827fc, TRAIL_END = TRAIL + 0x500 };

/* 0603EA20: their pictures. */
void nx_sparks_load(void)
{
    u32 raw, i;
    nx_pack_load(0x06048e38u, 2, 1);
    raw = nx_pack_part(0x44475432, 0, 2) + 0x26u;
    for (i = 0; i < 4u; i++) if (!nx_texture_load(0x288u + i, 0x80, 0x6110, 0x10, 0x10, raw + i * 0x80u)) nx_failed();
    nx_sparks_clear();
}

/* 0603EB0C */
void nx_sparks_clear(void)
{
    nx_fill(AURAS, 0, 0x30);
    nx_fill(SPARKS, 0, 0x138);
    nx_fill(TRAIL, 0, 0x500);
    nx_layer_colours(0, nx_pack_part(0x50414c54, 4, 2) + 0x20u, 0x110, 0x50);
}

/* 0603EB8C: the frame of a champion glows. */
void nx_aura(u32 n, u32 kind)
{
    u32 colours = nx_pack_part(0x50414c54, n, 2), a = (u32)(int8_t)(n * 12u) + AURAS;
    nx_fill(a, 0, 12);
    w8(a, 1); w16(a + 2u, 3); w32(a + 4u, colours + kind * 0xa0u); w32(a + 8u, n * 8u + 0x25f000a0u);
}

/* 0603EBF0: its next colours. */
void nx_auras_run(void)
{
    u32 a, i;
    for (a = AURAS; a < AURAS + 0x30u; a += 12u) {
        if (!r8u(a)) continue;
        if (add16(a + 2u, 0xffff) & 0xffffu) continue;
        for (i = 0; i < 4u; i++) w16(r32(a + 8u) + i * 2u, r16u(r32(a + 4u) + i * 2u));
        add32(a + 4u, 8);
        w16(a + 2u, 3);
        if ((int8_t)add8(a + 1u, 4) > 0x4b) w8(a, 0);
    }
}

/* 0603EC70: a new one: below 9 it draws together, below 18 it falls, 18 a number. */
u32 nx_spark(s32 kind, u32 at)
{
    u32 s, p, clut = 0, class = 0;
    for (s = SPARKS; s < SPARK_END && r16u(s); s += SPARK) ;
    if (s >= SPARK_END)
        for (s = 0, p = SPARKS; p < SPARK_END; p += SPARK)
            if (r16u(p) && r8u(p + 3u) && (!s || r16s(s + 14u) < r16s(p + 14u))) s = p;
    if (!s) { nx_failed(); return SPARKS; }
    nx_fill(s, 0, SPARK);
    if (kind == 18) class = 2;
    else if (kind < 9) clut = (u32)kind;
    else if (kind < 18) { class = 1; clut = (u32)kind - 9u; }
    else nx_failed();
    w16(s, 1); w8(s + 2u, (u32)kind); w8(s + 3u, class);
    w16(s + 12u, r16u(at)); w16(s + 14u, r16u(at + 2u));
    w16(s + 4u, clut * 8u + 0x6110u);
    w16(s + 6u, (clut & 1u) * 2u + (class ^ 1u) + 0x288u);
    return s;
}

/* 0603EDA4: all of them and what they leave behind. */
void nx_sparks_run(void)
{
    u32 p, t;
    if (r32(0x06049b54u) || r32(0x06049b58u)) return;
    t = nx_push(24);
    nx_fill(t, 0, 24);
    for (p = SPARKS; p < SPARK_END; p += SPARK) {
        if (!r16u(p)) continue;
        if (r8u(p + 3u) == 2u) nx_spark_number(p);
        else if (!r8u(p + 3u)) nx_spark_gather(p);
        else nx_spark_fall(p);
    }
    for (p = TRAIL; p < TRAIL_END; p += 16u) {
        if (!r32(p + 12u)) continue;
        if (r16s(p + 2u) >= 2) { add16(p + 2u, 0xffff); continue; }
        add32(p + 12u, 0u - 0x1000u);
        add16(p, 0x400);
        w16(t, r16u(p + 4u)); w16(t + 2u, 0x80); w16(t + 4u, r16u(p + 6u)); w16(t + 6u, r16u(p));
        w32(t + 8u, r32(p + 8u)); w16(t + 12u, 16); w16(t + 14u, 16); w32(t + 16u, 0x1fe); w32(t + 20u, r32(p + 12u));
        nx_spark_draw(t);
        if (r16s(p + 2u)) { add32(p + 12u, 0x800); add16(p + 10u, 1); }
    }
    nx_pop(24);
}

/* 0603EEA8: it swings to and fro and falls. */
void nx_spark_fall(u32 s)
{
    u32 t, k, e;
    if (!r16s(s + 8u)) { w16(s + 24u, 0); w16(s + 26u, 0x400); add16(s + 8u, 1); }
    else if (r16s(s + 8u) != 1) return;
    add16(s + 24u, r16u(s + 26u));
    if (r16s(s + 26u) < 1) {
        if (r16s(s + 24u) < -0x2000) { w16(s + 26u, 0u - r16u(s + 26u)); w16(s + 24u, 0xe000); add16(s + 28u, 1); }
    } else if (r16s(s + 24u) > 0x2000) { w16(s + 26u, 0u - r16u(s + 26u)); w16(s + 24u, 0x2000); }
    add16(s + 30u, 1);
    if (r16u(s + 30u) & 2u) add16(s + 14u, 1);
    if (r16u(s + 28u) == 2u) { w16(s, 0); return; }
    t = nx_push(24); k = nx_push(8);
    nx_fill(t, 0, 24);
    nx_turn(r16s(s + 24u), 0, 0x200000, k);
    w16(t, r16u(s + 6u)); w16(t + 2u, 0x80); w16(t + 4u, r16u(s + 4u)); w16(t + 6u, r16u(s + 32u));
    w16(t + 8u, r16u(s + 12u) + r16u(k)); w16(t + 10u, r16u(s + 14u) + r16u(k + 4u));
    w16(t + 12u, 16); w16(t + 14u, 16); w32(t + 16u, 0x1ff); w32(t + 20u, 0x10000);
    nx_spark_draw(t);
    add16(s + 32u, 0x400);
    if (r16u(s + 30u) & 4u) {
        w16(s + 30u, 0);
        for (e = TRAIL; e < TRAIL_END && r32(e + 12u); e += 16u) ;
        if (e < TRAIL_END) {
            w16(e + 4u, r16u(t)); w32(e + 8u, r32(t + 8u)); w16(e, r16u(t + 6u)); w16(e + 6u, r16u(t + 4u));
            w16(e + 2u, 0); w32(e + 12u, 0x10000);
        }
    }
    if (!r16u(s + 30u)) {
        for (e = TRAIL; e < TRAIL_END && r32(e + 12u); e += 16u) ;
        if (e < TRAIL_END) {
            w16(e + 4u, r16u(t)); w32(e + 8u, r32(t + 8u));
            add16(e + 8u, (u32)(smod((s32)nx_random(), 5) - 2));
            add16(e + 10u, (u32)(smod((s32)nx_random(), 5) + 2));
            w16(e, r16u(t + 6u)); w16(e + 6u, r16u(t + 4u)); w16(e + 2u, 8); w32(e + 12u, 0xe000);
        }
    }
    nx_pop(8); nx_pop(24);
}

/* 0603F080: four that draw together; then its routine is called. */
void nx_spark_gather(u32 s)
{
    static const int8_t way[4][4] = { {1, 0, 0, 1}, {0, 1, -1, 0}, {0, -1, 1, 0}, {-1, 0, 0, -1} };
    u32 t, k, i;
    s32 a, b;
    if (!r16s(s + 8u)) { w32(s + 32u, 0x10000); w32(s + 28u, 0x200000); w32(s + 36u, 0x10000); add16(s + 8u, 1); }
    else if (r16s(s + 8u) != 1) return;
    add32(s + 28u, 0u - r32(s + 32u));
    add32(s + 32u, 0x1000);
    add16(s + 24u, 0xc00);
    if (r32s(s + 28u) < 0x60000) { if (r32(s + 20u)) nx_call(r32(s + 20u), s, 0, 0, 0); w16(s, 0); return; }
    t = nx_push(24); k = nx_push(8);
    nx_fill(t, 0, 24);
    w16(t, r16u(s + 6u)); w16(t + 2u, 0x80); w16(t + 4u, r16u(s + 4u)); w16(t + 12u, 16); w16(t + 14u, 16);
    w32(t + 16u, 0x7fffffff); w32(t + 20u, r32(s + 36u));
    nx_turn(r16s(s + 24u), 0, r32s(s + 28u), k);
    add32(s + 36u, 0u - 0x800u);
    a = r16s(k); b = r16s(k + 4u);
    for (i = 0; i < 4u; i++) {
        w16(t + 8u, r16u(s + 12u) + (u32)(way[i][0] * a + way[i][1] * b));
        w16(t + 10u, r16u(s + 14u) + (u32)(way[i][2] * a + way[i][3] * b));
        nx_spark_draw(t);
    }
    nx_pop(8); nx_pop(24);
}

/* 0603F1CC: a number jumps over a portrait. */
void nx_spark_number(u32 s)
{
    u32 t, i = 0, digits = r32(0x06079aecu) + 0x132u;
    s32 v = r16s(s + 24u), y;
    if (r16s(s + 8u) == 0) {
        add16(s + 12u, 8);
        if (v >= 1000) v = 999;
        if (v / 100) { w16(s + 26u, r16u(digits + (u32)(v / 100) * 2u)); i++; add16(s + 12u, 0u - 4u); }
        if (v % 100 / 10) { w16(s + 26u + i * 2u, r16u(digits + (u32)(v % 100 / 10) * 2u)); i++; add16(s + 12u, 0u - 4u); }
        w16(s + 26u + i * 2u, r16u(digits + (u32)(v % 10) * 2u));
        w16(s + 28u + i * 2u, 0);
        add16(s + 8u, 1);
        add16(s + 12u, 0u - 4u);
        w32(s + 36u, 0x8000); w8(s + 48u, 0);
        w32(s + 40u, r16u(s + 14u) << 16); w32(s + 44u, 0x10000);
    } else if (r16s(s + 8u) == 1) {
        v = r32s(s + 36u);
        y = (s32)add32(s + 40u, (u32)fxmul(v, v) * 2u);
        w16(s + 14u, (u32)y >> 16);
        if (r16s(s + 14u) < 0x1e) add32(s + 36u, 0x4000);
        else { w32(s + 36u, (u32)-v); add16(s + 8u, 1); }
    } else if (r16s(s + 8u) == 2) {
        v = r32s(s + 36u);
        y = fxmul(v, v);
        w16(s + 14u, add32(s + 40u, (u32)(v < 0 ? -y : y)) >> 16);
        if (v > 0 && r16s(s + 14u) > 0x2d) { w16(s, 0); return; }
        add32(s + 36u, 0x4000);
        add32(s + 44u, 0u - 0x400u);
    }
    t = nx_push(24);
    nx_fill(t, 0, 24);
    w32(t + 16u, 0x7fffffff); w16(t + 2u, 0xa0); w16(t + 4u, 0x6000); w16(t + 12u, 8); w16(t + 14u, 8);
    w16(t + 8u, r16u(s + 12u)); w16(t + 10u, r16u(s + 14u)); w32(t + 20u, 0x10000);
    for (i = s + 26u; r16u(i); i += 2u) { w16(t, r16u(i)); nx_spark_draw(t); add16(t + 8u, 8); }
    nx_pop(24);
}



/* 0603F400: draw {texture, mode, colours, angle, x, y, w, h, depth, scale}. */
void nx_spark_draw(u32 p)
{
    static const int8_t corner[4][2] = { {-1, -1}, {1, -1}, {1, 1}, {-1, 1} };
    u32 r, k, i;
    s32 w, h;
    if (!r16u(p + 6u) && r32(p + 20u) == 0x10000u) {
        nx_cmd_sprite(r32(p + 16u), 0, (u32)r16s(p + 2u), (u32)r16s(p + 4u), (u32)r16s(p), p + 8u, 0xffff);
        return;
    }
    w = r16s(p + 12u) << 16; h = r16s(p + 14u) << 16;
    if (r32(p + 20u) != 0x10000u) { w = fxmul(w, r32s(p + 20u)); h = fxmul(h, r32s(p + 20u)); }
    w /= 2; h /= 2;
    r = nx_push(16); k = nx_push(8);
    for (i = 0; i < 4u; i++) {
        nx_turn(r16s(p + 6u), corner[i][0] * w, corner[i][1] * h, k);
        w16(r + i * 4u, r16u(p + 8u) + r16u(k));
        w16(r + i * 4u + 2u, r16u(p + 10u) + r16u(k + 4u));
    }
    nx_cmd_distorted(r32(p + 16u), 0, (u32)r16s(p + 2u), (u32)r16s(p + 4u), (u32)r16s(p), r, 0xffff);
    nx_pop(8); nx_pop(16);
}

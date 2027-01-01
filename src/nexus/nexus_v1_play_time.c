/* Things that happen after a while (yam/timeline.c). Up to 64 entries of eight
 * bytes: kind, who, ticks left, value. */

#include "nexus_v1_play_internal.h"

enum { LIST = 0x06079b50, COUNT = 0x40, PARTY = 0x06080090 };

/* 0602D504 */
void nx_later_clear(void) { nx_fill(LIST, 0, 0x200); }

/* 0602D50E: entries worth keeping with the game. */
u32 nx_later_keep(u32 to)
{
    u32 i, n = 0;
    for (i = 0; i < COUNT; i++) {
        u32 e = LIST + i * 8u;
        if (r8u(e) && r8u(e) < 0x80u) nx_copy(to + 4u + 8u * n++, e, 8);
    }
    w16(to, n); w16(to + 2u, 0);
    return n * 8u + 4u;
}

/* 0602D5E2 */
void nx_later_restore(u32 from)
{
    nx_fill(LIST, 0, 0x200);
    nx_copy(LIST, from + 4u, r16u(from) * 8u);
}

/* 0602D650: let something happen. */
u32 nx_later(u32 kind, u32 value, u32 who, u32 ticks)
{
    u32 e;
    if (ticks & 0xffff0000u) nx_failed();
    for (e = LIST; e < LIST + COUNT * 8u; e += 8u) if (!r8u(e)) {
        w8(e, kind); w8(e + 1u, who); w16(e + 2u, ticks); w32(e + 4u, value);
        return 1;
    }
    return 0;
}

/* 0602DA98: forget all of a kind. */
void nx_later_forget(u32 kind)
{
    u32 e;
    for (e = LIST; e < LIST + COUNT * 8u; e += 8u) if (r8u(e) == (kind & 0xffu)) w8(e, 0);
}

/* 0602DAE0 */
u32 nx_later_any(u32 kind)
{
    u32 e;
    for (e = LIST; e < LIST + COUNT * 8u; e += 8u) if (r8u(e) == (kind & 0xffu)) return 1;
    return 0;
}

/* 0602DB70 */
void nx_later_forget_one(u32 kind, u32 who)
{
    u32 e;
    for (e = LIST; e < LIST + COUNT * 8u; e += 8u)
        if (r8u(e) == (kind & 0xffu) && r8u(e + 1u) == (who & 0xffu)) w8(e, 0);
}

/* 0602DB00: a light spell fades one step. */
void nx_later_light(u32 e)
{
    s32 v = r16s(e + 6u), next, change;
    if (!v) return;
    next = nx_abs(v) - 1;
    change = r8s(0x06046afcu + (u32)nx_abs(v)) - r8s(0x06046afcu + (u32)next);
    if (v < 0) { change = -change; next = -next; }
    add16(PARTY + 20u, (u32)change);
    nx_light_from_items();
    if (next) nx_later(1, (u32)next, 0, 0x20);
}

/* 0602DBCA: petrifying or dying climbs over a creature, part by part. */
void nx_later_glow(u32 e)
{
    u32 model = r32(e + 4u), node = nx_node_find(r32(model + 4u), (u32)r8s(e + 1u));
    if (!node) return;
    nx_glow_start(model, node, 1);
    nx_later(0x80, r32(e + 4u), (u32)(r8s(e + 1u) + 1), 7); /* 0602DBEE */
}

/* 0602D6BC: time passes. */
void nx_later_run(s32 ticks)
{
    u32 i, e, c;
    for (i = 0, e = LIST; i < COUNT; i++, e += 8u) {
        s32 left, who = r8s(e + 1u);
        u32 value = r32(e + 4u);
        if (!r8u(e)) continue;
        left = (s32)r16u(e + 2u) - ticks;
        w16(e + 2u, (u32)left);
        if (left > 0) continue;
        switch (r8u(e)) {
        case 1:
            if (!who) nx_later_light(e);
            else { w8(e + 1u, (u32)who - 1u); nx_later(1, value, (u32)r8s(e + 1u), 0xffff); }
            break;
        case 2: if (!(add8(PARTY + 30u, 0xff) & 0xffu)) nx_redraw_add(0x100000); break;
        case 3: add16(PARTY + 22u, 0u - value); nx_redraw_champions(0x801000); break;
        case 4: add16(PARTY + 26u, 0u - value); nx_redraw_champions(0x801000); break;
        case 5: add16(PARTY + 24u, 0u - value); nx_redraw_champions(0x801000); break;
        case 6:
            c = nx_champion(who);
            add16(c + 40u, 0u - value);
            w32(c + 0x54u, r32(c + 0x54u) | 0x801000u);
            break;
        case 7: add8(nx_champion(who) + 76u, 0xff); nx_poison((u32)who, (s32)value); break;
        case 8: nx_refill((u32)who, value); break;
        case 9: nx_shoot((u32)who, value); break;
        case 10: add8(PARTY + 0x41u, 0xff); break;
        case 11: add8(PARTY + 0x42u, 0xff); break;
        case 12: add8(PARTY + 0x43u, 0xff); break;
        case 13: nx_drop_item(0, value >> 8 & 0xffu, value & 0xffu, (value & 0xffff0000u) | 2u | (who ? 0x8000u : 0)); break;
        case 0x80: nx_later_glow(e); break;
        case 0x81: nx_action((u32)who, value, 1); break;
        case 0x82: break;                          /* a line of text for the makers */
        case 0x83: {
            s32 v = (s32)nx_light_level();
            if (v == (s32)value) break;
            nx_light_step((u32)((s32)value < v ? v - 1 : v + 1));
            nx_later(0x83, value, 0, (u32)who);
            break;
        }
        case 0x84:
            if (who) w32(0x06064634u, 4);
            else { nx_flash(2, 2); nx_later(0x84, 0, 1, 120); }
            break;
        case 0x85: case 0x86: {
            u32 k = 0x0604b5f0u + (r8u(e) - 0x85u) * 2u, more;
            who = sx((u32)who + r8u(k)); w8(e + 1u, (u32)who); who = r8s(e + 1u);
            nx_mix(value & 0xffffu, (u32)who);
            more = value >> 24;
            if (more) {
                if (!--more) break;
                value = (value & 0xffffffu) | more << 24;
                w32(e + 4u, value);
            }
            if (who != r8s(k + 1u)) nx_later(r8u(e), value, (u32)who, value >> 16);
            break;
        }
        default: nx_failed();
        }
        w8(e, 0);
    }
}

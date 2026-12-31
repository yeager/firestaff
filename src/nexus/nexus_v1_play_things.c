/* Things placed in the level: items on the floor, fixtures and switches on
 * floors and columns (iwa/tlist.c, map2d.c). */

#include "nexus_v1_play_internal.h"

/*
 * Thing record, 0x14 bytes: +0 kind (10 floor item, 11 floor fixture, 12
 * floor plate, 20 alcove, 21 column fixture, 22 switch), +2 x, +3 y,
 * +10 next, +12 previous. Floor things are kept in one list per map row,
 * column things in one list per column.
 */
enum {
    FLOOR_ITEMS = 0x06064dd0, FIXTURES = 0x06064dcc, NEXT_SLOT = 0x06049bd8, SLOTS = 0x06049bc4,
    BASE_TEXTURE = 0x06049b0a, FIXTURE_TEXTURE = 0x06064630, MODEL_TABLE = 0x06064584,
    ITEM_TABLE = 0x06064610, ITEM_PICTURES = 0x06064618, ITEM_MODELS = 0x06064628,
    NEW_THING = 0x060675d4
};

/* 060159B6 */
u32 nx_thing(u32 i)
{
    if ((s32)i >= 0x200) nx_failed();
    return r32(level(0x28)) + i * 0x14u;
}

/* 060159E8: first thing in a cell; out gets the last record looked at. */
u32 nx_first_thing(u32 x, u32 y, u32 out)
{
    u32 i = (u32)(s32)r16s(r32(level(0x24)) + y * 2u), t, found = 0;
    if (i == NX_NONE) { if (out) w32(out, NX_NONE); return 0; }
    for (;;) {
        t = i * 0x14u + r32(level(0x28));
        if (r8u(t + 2u) == x) { found = t; break; }
        if ((s32)r8u(t + 2u) > (s32)x || r16u(t + 16u) == 0xffffu) break;
        i = r16u(t + 16u);
    }
    if (out) w32(out, i);
    return found;
}

/* 06015F9A: first thing on a face of a column. */
u32 nx_first_on_column(u32 column, u32 face, u32 out)
{
    u32 c = nx_column(column), i, t, found = 0;
    if (r16u(c + 16u) == 0xffffu) { if (out) w32(out, NX_NONE); return 0; }
    i = r16u(c + 16u);
    t = i * 0x14u + r32(level(0x28));
    if (face == NX_NONE) found = t;
    while (!found) {
        if (r8u(t + 1u) == face) { found = t; break; }
        if ((s32)r8u(t + 1u) > (s32)face || r16u(t + 16u) == 0xffffu) break;
        i = r16u(t + 16u);
        t = i * 0x14u + r32(level(0x28));
    }
    if (out) w32(out, i);
    return found;
}

/* 06016524: thing of one kind in a cell. */
u32 nx_find_thing(u32 x, u32 y, u32 kind, u32 out)
{
    u32 tmp, i, t, found = 0;
    if (!(r8u(nx_cell((s32)x, (s32)y) + 1u) & 0x40u)) return 0;
    tmp = nx_push(4);
    t = nx_first_thing(x, y, tmp);
    i = r32(tmp);
    nx_pop(4);
    if (!t) { nx_failed(); return 0; }
    do {
        if (r8u(t) == (kind & 0xffu)) { found = t; break; }
        if (r16u(t + 16u) == 0xffffu) break;
        i = r16u(t + 16u);
        t = nx_thing(i);
    } while (r8u(t + 2u) == (x & 0xffu));
    if (found && out) w32(out, i);
    return found;
}

/* 06015DD0: unused record. */
s32 nx_free_thing(void)
{
    s32 start = r32s(NEXT_SLOT), i = start;
    do {
        if (!r8u((u32)i * 0x14u + r32(level(0x28)))) {
            w32(NEXT_SLOT, i + 1 < r32s(SLOTS) ? (u32)i + 1u : 0u);
            return i;
        }
        if (++i >= r32s(SLOTS)) i = 0;
    } while (i != start);
    nx_failed();
    return -1;
}

/* Link record i into a list between after and before (indexes, -1 none). */
static void link_thing(s32 i, u32 from, u32 head, s32 after, s32 before)
{
    u32 base = r32(level(0x28)), t = base + (u32)i * 0x14u;
    if (after < 0) w16(head, (u32)i);
    else w16(base + (u32)after * 0x14u + 16u, (u32)i);
    if (before >= 0) w16(base + (u32)before * 0x14u + 18u, (u32)i);
    nx_memmove(t, from, 0x14u);
    w16(t + 16u, (u32)before);
    w16(t + 18u, (u32)after);
}

/* Place in a sorted list: found record or the last one looked at. */
static void list_place(u32 found, s32 last, u32 key_at, u32 key, s32 *after, s32 *before)
{
    u32 base = r32(level(0x28)), t;
    *after = *before = -1;
    if (!found) {
        if (last == -1) return;
        t = base + (u32)last * 0x14u;
        if (r8u(t + key_at) < key) { *after = last; return; }
    }
    *before = last;
    *after = r16s(base + (u32)last * 0x14u + 18u);
}

/* 06015A82: put a new floor thing in its row list. */
s32 nx_add_floor_thing(u32 from)
{
    u32 tmp, x, y, found, cell;
    s32 i, last, after, before;
    if (r32s(FIXTURES) + r32s(FLOOR_ITEMS) + 5 > 0x200 && !nx_drop_least_item()) nx_failed();
    i = nx_free_thing();
    if (i == -1) nx_failed();
    x = r8u(from + 2u); y = r8u(from + 3u);
    tmp = nx_push(4);
    found = nx_first_thing(x, y, tmp);
    last = r32s(tmp);
    nx_pop(4);
    list_place(found, last, 2, x, &after, &before);
    link_thing(i, from, r32(level(0x24)) + y * 2u, after, before);
    cell = nx_cell((s32)x, (s32)y);
    w8(cell + 1u, r8u(cell + 1u) | 0x40u);
    add32(r8u(r32(level(0x28)) + (u32)i * 0x14u) == 0x10u ? FLOOR_ITEMS : FIXTURES, 1u);
    return i;
}

/* 06015E46: put a new thing in its column list. */
void nx_add_column_thing(u32 from)
{
    s32 i = nx_free_thing(), last, after, before, column = r16s(from + 14u);
    u32 tmp, found, face = r8u(from + 1u);
    if (i == -1) nx_failed();
    tmp = nx_push(4);
    found = nx_first_on_column((u32)column, face + 1u, tmp);
    last = r32s(tmp);
    nx_pop(4);
    list_place(found, last, 1, face + 1u, &after, &before);
    link_thing(i, from, nx_column((u32)column) + 16u, after, before);
    add32(FIXTURES, 1u);
}

/* 06015C22: remove a record; 1 when it was already unused. */
u32 nx_remove_thing(u32 i)
{
    u32 base = r32(level(0x28)), t = base + i * 0x14u, next, prev, kind, shared = 0;
    if (!r8u(t)) return 1;
    next = r16u(t + 16u); prev = r16u(t + 18u); kind = r8u(t) & 0xf0u;
    if (prev != 0xffffu) w16(base + prev * 0x14u + 16u, next);
    else if (kind == 0x10u) w16(r32(level(0x24)) + r8u(t + 3u) * 2u, next);
    else if (kind == 0x20u) w16(nx_column((u32)(s32)r16s(t + 14u)) + 16u, next);
    else nx_failed();
    if (next != 0xffffu) w16(base + next * 0x14u + 18u, prev);
    if (kind == 0x10u) {
        if (prev != 0xffffu && r8u(base + prev * 0x14u + 2u) == r8u(t + 2u)) shared = 1;
        if (next != 0xffffu && r8u(base + next * 0x14u + 2u) == r8u(t + 2u)) shared = 1;
        if (!shared) {
            u32 cell = nx_cell(r8u(t + 2u), r8u(t + 3u));
            w8(cell + 1u, r8u(cell + 1u) & 0xbfu);
        }
    }
    add32(r8u(t) == 0x10u ? FLOOR_ITEMS : FIXTURES, NX_NONE);
    w8(t, 0);
    return 0;
}

/* 060166BE: the list is full, drop the least important floor item. */
u32 nx_drop_least_item(void)
{
    u32 rule, i, visible = NX_NONE, t = 0x06064dd4u, tmp, j, o;
    for (rule = 0x06049bf8u; r8u(rule) != 0xffu; rule += 2u) {
        for (i = 0; i < 0x200u; i++) {
            u32 it = t + i * 0x14u, want = r8u(rule + 1u);
            if (r8u(it) != 0x10u || r8u(it + 6u) != r8u(rule)) continue;
            if (want == 0xfeu && !nx_scroll_known(r8u(it + 6u))) continue;
            if (want != 0xffu && want != r8u(it + 15u)) continue;
            if (nx_plate_load(r8u(it + 2u), r8u(it + 3u), 1, 0)) {
                /* Keep the only item on a pressure plate. */
                tmp = nx_push(4);
                o = nx_find_thing(r8u(it + 2u), r8u(it + 3u), 0x10u, tmp);
                j = r32(tmp);
                nx_pop(4);
                if (!o) nx_failed();
                do {
                    if (j != i && r8u(o) == 0x10u) { j = NX_NONE; break; }
                    if (r16u(o + 16u) == 0xffffu) break;
                    j = r16u(o + 16u);
                    o = nx_thing(j);
                } while (r8u(o + 2u) == r8u(it + 2u));
                if (j != NX_NONE) continue;
            }
            if (!nx_in_view(r8u(it + 2u), r8u(it + 3u))) { nx_remove_thing(i); return 1; }
            if (visible == NX_NONE) visible = i;
        }
    }
    if (visible == NX_NONE) return 0;
    tmp = nx_push(4);
    if (nx_find_item_node((s32)visible, tmp)) nx_remove_node(r32s(tmp));
    nx_pop(4);
    nx_remove_thing(visible);
    return 1;
}

/* 06015950: empty all lists. */
void nx_things_clear(void)
{
    u32 i, n, cell;
    w32(NEXT_SLOT, 0);
    for (i = 0; i < r32(SLOTS); i++) w8(0x06064dd4u + i * 0x14u, 0);
    for (i = 0; i < level_height(); i++) w16(r32(level(0x24)) + i * 2u, 0xffffu);
    cell = r32(level(0x14));
    for (n = level_width() * level_height(); n; n--, cell += 8u) w8(cell + 1u, r8u(cell + 1u) & 0xbfu);
}

/* 06016024: scatter inside a quarter of the square. */
void nx_scatter(u32 quarter, u32 out)
{
    s32 a = r8s(quarter + 0x06049bdcu);
    w8(out, (u32)(a + r8s(0x06049bc8u + (nx_random() & 7u))));
    a = r8s(quarter + 0x06049be1u);
    w8(out + 1u, (u32)(a + r8s(0x06049bd0u + (nx_random() & 7u))));
}

/* 06027FCE */
u32 nx_random(void)
{
    u32 v = 11u - r32(0x060798b8u) * 0x44bf19d3u;
    w32(0x060798b8u, v);
    return v >> 8;
}

/* 0601BC2C: an opened pit or plate shows on the map cell. */
void nx_plate_mark(u32 t)
{
    u32 cell;
    if ((r8u(t + 9u) & 7u) != 2u || !(r8u(t + 15u) & 0x80u)) return;
    cell = nx_cell(r8u(t + 2u), r8u(t + 3u));
    if (r8u(t + 9u) & 8u) w8(cell + 2u, r8u(cell + 2u) | 4u);
    else w8(cell + 2u, r8u(cell + 2u) & 0xfbu);
}

static void take(u32 to, u32 from, const uint8_t *map, u32 n)
{ u32 i; for (i = 0; i < n; i++) if (map[i]) w8(to + i, r8u(from + map[i])); }

/* 0601570C: build the lists from level data. With no_items set the floor
 * items are left out, because the saved level brings its own. */
void nx_things_load(u32 d, u32 no_items)
{
    static const uint8_t fixture[10] = { 0, 7, 1, 2, 3, 4, 5, 6, 8, 9 };
    static const uint8_t plate[16] = { 0, 0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 13, 14, 15 };
    static const uint8_t alcove[9] = { 0, 1, 5, 6, 7, 4, 8, 9, 10 };
    static const uint8_t wall[9] = { 0, 1, 5, 6, 7, 4, 8, 9, 10 };
    static const uint8_t button[14] = { 0, 1, 5, 6, 7, 8, 4, 9, 12, 13, 14, 15, 10, 11 };
    u32 t = NEW_THING;
    nx_things_clear();
    w32(FIXTURES, 0); w32(FLOOR_ITEMS, 0);
    while (r8u(d)) {
        u32 kind = r8u(d);
        switch (kind) {
        case 0x10:
            if (!no_items) {
                w8(t, kind);
                w8(t + 1u, r8u(d + 3u)); w8(t + 2u, r8u(d + 1u)); w8(t + 3u, r8u(d + 2u));
                w8(t + 6u, r8u(d + 4u)); w8(t + 7u, r8u(d + 5u)); w16(t + 14u, r16u(d + 6u));
                nx_fill(t + 8u, 0, 6u);
                nx_scatter(r8u(d + 3u), t + 4u);
                nx_add_floor_thing(t);
            }
            d += 8u;
            break;
        case 0x11:
            w8(t, kind);
            take(t, d, fixture, sizeof(fixture));
            nx_fill(t + 10u, 0, 6u);
            nx_add_floor_thing(t);
            d += 12u;
            break;
        case 0x12:
            w8(t, kind);
            take(t, d, plate, sizeof(plate));
            nx_add_floor_thing(t);
            nx_plate_mark(t);
            d += 16u;
            break;
        case 0x20: case 0x21:
            w8(t, kind);
            take(t, d, kind == 0x20u ? alcove : wall, sizeof(alcove));
            w16(t + 14u, r16u(d + 2u));
            nx_fill(t + 9u, 0, 5u);
            nx_add_column_thing(t);
            d += 12u;
            break;
        case 0x22:
            w8(t, kind);
            take(t, d, button, sizeof(button));
            w16(t + 14u, r16u(d + 2u));
            nx_add_column_thing(t);
            d += 16u;
            break;
        default:
            nx_failed();
            return;
        }
    }
}

/* 06014E12: lay an item in a cell. */
s32 nx_lay_item(u32 where, u32 item, u32 state)
{
    u32 t = NEW_THING;
    w8(t, 0x10u);
    w8(t + 1u, where & 0x7fu); w8(t + 8u, (where & 0x80u) != 0);
    w8(t + 3u, where >> 8); w8(t + 2u, where >> 16);
    w8(t + 6u, item); w8(t + 7u, 0);
    w16(t + 14u, state);
    nx_fill(t + 9u, 0, 5u);
    nx_scatter(r8u(t + 1u), t + 4u);
    return nx_add_floor_thing(t);
}

static u32 fixture_texture(u32 n)
{ return n == 0xffu ? r16u(BASE_TEXTURE) : n + r16u(BASE_TEXTURE) + r16u(r32(FIXTURE_TEXTURE)); }

/* Picture of an item: returns its flag byte. */
static u32 item_picture(u32 item, u32 shape_at, u32 desc, u32 model_at)
{
    u32 r = r32(ITEM_TABLE) + item * 0x28u, flags = r8u(r + 3u), shape = flags & 7u;
    w16(desc + shape_at, shape);
    if (r16s(r + 22u) == -1) {
        w16(desc + 6u, r8u((u32)(r16s(r + 20u) * 2) + r32(ITEM_PICTURES) + 1u));
        flags |= 0x80u;
    } else if (shape == 3u) w32(desc + model_at, r32((u32)(r16s(r + 22u) * 4) + r32(ITEM_MODELS)));
    else w16(desc + 6u, r16u(r + 22u));
    if (shape != 3u) {
        w16(desc + 12u, r8u(r + 4u)); w16(desc + 14u, r8u(r + 5u));
        w32(desc + model_at, 0);
    }
    return flags;
}

/* 060160AC: how a floor thing looks; 0 when it lies on the other layer. */
u32 nx_floor_look(u32 t, u32 desc)
{
    u32 flags = 0, n, kind = r8u(t);
    if (kind == 0x10u) {
        if (r16s(desc + 20u) != r8s(t + 8u)) return 0;
    } else if (kind == 0x11u || kind == 0x12u) {
        if (r16u(desc + 20u)) return 0;
    } else nx_failed();
    w16(desc, (u32)(s32)r8s(t + 4u)); w16(desc + 2u, (u32)(s32)r8s(t + 5u));
    if (kind == 0x10u) {
        w16(desc + 10u, r8u(t + 7u) << 8);
        flags = item_picture(r8u(t + 6u), 4, desc, 16);
    } else if (kind == 0x11u) {
        flags = r8u(t + 1u);
        w16(desc + 4u, flags & 7u);
        w16(desc + 10u, r8u(t + 7u) << 8);
        if ((flags & 7u) == 3u) w32(desc + 16u, r32(r8u(t + 6u) * 4u + r32(MODEL_TABLE)));
        else {
            w16(desc + 6u, r8u(t + 6u) + r16u(BASE_TEXTURE) + r16u(r32(FIXTURE_TEXTURE)));
            w16(desc + 12u, r8u(t + 8u)); w16(desc + 14u, r8u(t + 9u));
            w32(desc + 16u, 0);
        }
    } else if (kind == 0x12u) {
        flags = r8u(t + 9u);
        w16(desc + 4u, (flags & 0x60u) >> 5);
        w16(desc + 10u, r8u(t + 8u) << 8);
        n = r8u(t + (flags & 8u ? 7u : 6u));
        if (r16u(desc + 4u) == 3u) w32(desc + 16u, n == 0xffu ? 0u : r32(n * 4u + r32(MODEL_TABLE)));
        else {
            w16(desc + 6u, fixture_texture(n));
            w16(desc + 12u, r8u(t + 10u)); w16(desc + 14u, r8u(t + 11u));
            w32(desc + 16u, 0);
        }
        flags &= 0x80u;
    }
    if (r16u(desc + 4u) != 3u) w16(desc + 8u, flags & 0x80u ? 0x6088u : 0x60a8u);
    w16(desc + 22u, 0xffffu);
    return 1;
}

/* 060162BC: how a thing on a column looks. */
void nx_column_look(u32 t, u32 desc)
{
    u32 flags = 0, n, kind = r8u(t);
    w16(desc, r8u(t + 1u)); w8(desc + 4u, r8u(t + 2u)); w8(desc + 5u, r8u(t + 3u));
    if (kind == 0x20u) {
        w16(desc + 10u, r8u(t + 5u) << 8);
        if (r8u(t + 4u) == 0xffu) {
            w16(desc + 2u, 0); w16(desc + 6u, r16u(BASE_TEXTURE));
            w16(desc + 12u, 0x28u); w16(desc + 14u, 0x28u);
            w32(desc + 20u, 0);
        } else flags = item_picture(r8u(t + 4u), 2, desc, 20);
    } else if (kind == 0x21u) {
        flags = r8u(t + 6u);
        w16(desc + 2u, flags & 7u);
        w16(desc + 10u, r8u(t + 5u) << 8);
        if ((flags & 7u) == 3u) w32(desc + 20u, r32(r8u(t + 4u) * 4u + r32(MODEL_TABLE)));
        else {
            w16(desc + 6u, r8u(t + 4u) + r16u(BASE_TEXTURE) + r16u(r32(FIXTURE_TEXTURE)));
            w16(desc + 12u, r8u(t + 7u)); w16(desc + 14u, r8u(t + 8u));
            w32(desc + 20u, 0);
        }
    } else if (kind == 0x22u) {
        flags = r8u(t + 7u);
        w16(desc + 2u, (flags & 0x60u) >> 5);
        w16(desc + 10u, r8u(t + 6u) << 8);
        n = r8u(t + (flags & 8u ? 5u : 4u));
        if (r16u(desc + 2u) != 3u) {
            w16(desc + 16u, fixture_texture(r8u(t + 5u)));
            w16(desc + 18u, fixture_texture(r8u(t + 4u)));
            w16(desc + 12u, r8u(t + 12u)); w16(desc + 14u, r8u(t + 13u));
            w16(desc + 6u, fixture_texture(n));
            w32(desc + 20u, 0);
        } else w32(desc + 20u, n == 0xffu ? 0u : r32(n * 4u + r32(MODEL_TABLE)));
        flags &= 0x80u;
    } else nx_failed();
    if (r16u(desc + 2u) != 3u) w16(desc + 8u, flags & 0x80u ? 0x5088u : 0x50a8u);
}

/* 06014EC0: an item falls to the floor. Bit 1 of how: at its exact place,
 * bit 2: with a sound. Without a position, how carries the cell. */
void nx_drop_item(u32 pos, u32 item, u32 state, u32 how)
{
    u32 where, x, y, q;
    s32 thing;
    if (!pos) {
        where = (u32)((s32)how >> 8) & 0xffffffu;
        how &= 2u;
        x = where >> 16; y = where >> 8 & 0xffu;
    } else {
        x = (u32)(s32)r16s(pos); y = (u32)(s32)r16s(pos + 2u);
        where = x << 16 | (y & 0xffu) << 8 | (r8u(pos + 4u) ? 0x80u : 0u);
    }
    if (!(how & 1u)) q = (nx_random() & 0xffu) % 5u;
    else q = nx_quarter(r32s(pos + 8u), r32s(pos + 12u));
    thing = nx_lay_item(where | q, item, state);
    if (nx_in_view((s32)x, (s32)y)) { nx_show_one_on_floor((u32)thing); w32(0x06064608u, 1u); }
    if (how & 2u) nx_play_sound((r8u((item & 0xffu) * 0x28u + r32(ITEM_TABLE) + 0x13u) & 7u) + 6u, x, y, 0x7f);
    nx_plate_event(x, y, 4);
}

/* 06015344: move all items of a cell to another cell (teleporter, pit). */
void nx_move_items(u32 to_x, u32 to_y, u32 x, u32 y)
{
    u32 t = nx_push(24), pos = t + 4u, seen = nx_in_view((s32)x, (s32)y), any = 0, th;
    nx_fill(pos, 0, 20u);
    w16(pos, to_x); w16(pos + 2u, to_y);
    while ((th = nx_find_thing(x, y, 0x10u, t)) != 0) {
        u32 item = r8u(th + 6u), state = r16u(th + 14u);
        any = 1;
        if (seen) {
            s32 n = nx_thing_node(r32s(t));
            if (n != -1) { nx_remove_node(n); nx_show_hidden_item((s32)x, (s32)y); w32(0x06064608u, 1u); }
        }
        if (nx_remove_thing(r32(t))) nx_failed();
        nx_drop_item(pos, item, state, 0);
    }
    nx_pop(24);
    if (any) nx_plate_event(x, y, 0x80u);
}

/* 060165D0: a thing on a wall, by column or (top bit) by cell; at most at
 * the given place along the wall, -1: anywhere. */
u32 nx_thing_on_wall(u32 where, u32 y, s32 place, u32 kind, u32 out)
{
    u32 tmp, t, i;
    if ((s32)where < 0) {
        u32 cell = nx_cell((s32)(where & 0xffu), (s32)y);
        if (!(r8u(cell + 4u) & 0x40u)) return 0;
        if (!(r8u(cell + 4u) & 0x80u)) cell = r32(level(0x14)) + nx_bits(cell + 4u, 8, 12) * 8u;
        where = nx_bits(cell + 4u, 8, 12);
    }
    tmp = nx_push(4);
    t = nx_first_on_column(where, (u32)place, tmp);
    i = r32(tmp);
    nx_pop(4);
    if (!t) nx_failed();
    if (place == -1) place = 200000;
    while (r8u(t) != (kind & 0xffu)) {
        if (r16u(t + 16u) == 0xffffu) return 0;
        i = r16u(t + 16u);
        t = nx_thing(i);
        if ((s32)r8u(t + 1u) > place) return 0;
    }
    if (out) w32(out, i);
    return t;
}

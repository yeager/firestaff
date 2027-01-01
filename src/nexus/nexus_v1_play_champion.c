/* Champions: abilities, load, food, wounds, items worn, attacks and the
 * champions of the hall (yam/player.c, yam/plrsub.c, yam/plretc.c, yam/item.c). */

#include "nexus_v1_play_internal.h"

enum { CHAMPIONS = 0x0607fba0, SIZE = 0x13c, PARTY = 0x06080090, ITEMS = 0x06064610, VIEW = 0x0606455c,
       HAND = 0x060645c8, RESTING = 0x060800c1, SLEEPER = 0x060800c0, COMBOS = 0x0607fb9c,
       JOINING = 0x06080960, STOCK = 0x060800f4, TALK = 0x0604b8c0, FACES = 0x06080990,
       /* champion */
       HP = 0, HP_MAX = 4, STAMINA = 8, STAMINA_MAX = 12, MANA = 16, MANA_MAX = 20, FOOD = 24, WATER = 26,
       PLACE = 29, ARMOUR = 36, SHIELD = 40, NAME = 44, FACE = 50, VOICE = 52, COMBO = 53, COMBO_TIME = 54,
       COMBO_END = 56, WAIT = 68, POISON = 76, REDRAW = 84, WOUNDS = 88, ABILITY = 90, SKILLS = 112,
       WORN = 0x110, LOAD_NOW = 0x134 };

static u32 worn(u32 c, u32 slot) { return c + WORN + slot * 4u; }
static void redraw(u32 c, u32 bits) { w32(c + REDRAW, r32(c + REDRAW) | bits); }
static u32 item(u32 number) { return number * 0x28u + r32(ITEMS); }
static s32 half(s32 v) { return v / 2; }

/* 06036B58: a champion. */
u32 nx_champion(s32 n)
{
    if (n > 3) { nx_debug_layer(); nx_failed(); }
    return (u32)sx((u32)(n * SIZE)) + CHAMPIONS;
}

/* 06039DD2: next stronger letter in a name. */
u32 nx_letter_marked(u32 c)
{
    u32 v = c & 0xffu;
    if (v >= 0x96u && v < 0xa5u) return c + 0x28u;
    if (v >= 0xaau && v <= 0xaeu) return c + 0x23u;
    return 0;
}

/* ---- load ---- */

/* 06039F38: less when tired. */
s32 nx_tired(u32 c, s32 v)
{
    s32 h;
    if (r32s(c + STAMINA) >= half(r32s(c + STAMINA_MAX))) return v;
    h = half(v);
    return h + sdiv(h * r32s(c + STAMINA), r32s(c + STAMINA_MAX));
}

/* 06039ECC: load a champion can carry. */
s32 nx_load_limit(u32 c)
{
    s32 v = nx_tired(c, r8u(c + 0x5eu) * 8 + 100) & 0xffff;
    if (r16s(c + WOUNDS)) v -= r16u(c + WOUNDS) & 0x10u ? v >> 2 : v >> 3;
    v += 9;
    return v - v % 10;
}

/* 06039E2C: load the party can carry. */
s32 nx_party_limit(void)
{
    s32 i, r = 0;
    for (i = 0; i < r16u(PARTY); i++) { u32 c = CHAMPIONS + (u32)i * SIZE; if (r32(c)) r += nx_load_limit(c); }
    return r;
}

/* 06039E6A: slowness from the load. */
u32 nx_party_slow(void)
{
    s32 limit, now = r32s(PARTY + 60u);
    u32 slow = 0;
    if (r16s(PARTY)) {
        limit = nx_party_limit() & 0xffff;
        if (now > limit) slow = now <= half(limit) + limit ? 1u : now > (limit * 2 < 4000 ? limit * 2 : 4000) ? 6u : 2u;
    }
    w8(PARTY + 17u, slow);
    return slow;
}

/* 060278A4: weight of an item. */
u32 nx_item_weight(u32 p)
{
    if (!p) nx_failed();
    if (r16s(p) == -1) return 0;
    if (r16s(p) == 0x9e) return (u32)(r16s(p + 2u) * 2 + r8u(item(0x9du) + 8u));
    return r8u(item((u32)r16s(p)) + 8u);
}

/* 060369B8: weigh everything. */
u32 nx_weigh(void)
{
    u32 i, k, v = 0;
    for (i = 0; i < 0x200u; i++) v += nx_item_weight(STOCK + i * 4u) & 0xffffu;
    for (i = 0; i < 4u; i++) {
        u32 c = CHAMPIONS + i * SIZE;
        if (r32(c)) for (k = 0; k < 7u; k++) v += nx_item_weight(worn(c, k)) & 0xffffu;
    }
    w32(PARTY + 60u, v);
    nx_party_slow();
    nx_redraw_add(0x200);
    nx_party_limit();
    return 1;
}

/* 0603A34E: strength a throw costs. */
s32 nx_throw_cost(u32 p)
{
    s32 w = (s32)(nx_item_weight(p) & 0xffffu) >> 1, r = nx_clamp(1, sx((u32)w), 10);
    while ((w -= 10), sx((u32)w) >= 1) r += half(sx((u32)w));
    return r;
}

/* ---- skills ---- */

/* 06039F76: level of a skill; 8000 leaves out what was learnt lately, 4000 items. */
s32 nx_skill(u32 n, u32 which)
{
    u32 c = (u32)sx(n * SIZE) + CHAMPIONS, k = which & 0xffff3fffu, s;
    int lately = !(which & 0x8000u);
    s32 v, level = 1, main_item;
    if (r8u(RESTING)) return 1;
    s = c + SKILLS + k * 8u;
    v = r32s(s + 4u) + (lately ? r16u(s) : 0);
    if ((s32)k > 3) {
        s = c + SKILLS + ((k - 4u) >> 2) * 8u;
        v = half(v + r32s(s + 4u) + (lately ? r16u(s) : 0));
    }
    for (; v >= 500; v = half(v)) level++;
    if (which & 0x4000u) return level;
    main_item = r16s(worn(c, 6));
    if (k == 2u) level += main_item == 0xa5;
    else if (k == 3u) level += main_item == 0xa6;
    else if (k == 13u) level += main_item == 0xa2 || r16s(worn(c, 1)) == 0x33;
    else if (k == 14u) level += main_item == 0xa4;
    else if (k == 15u) level += main_item == 0xa3;
    return level;
}

/* 0603A094: learn; a new level makes the champion stronger. */
void nx_learn(u32 n, s32 which, s32 amount)
{
    u32 c = (u32)sx(n * SIZE) + CHAMPIONS, k = (u32)which, a, b, d, s;
    s32 before, level, hp, stamina, magic = 0, v;
    if (!amount) return;
    if (r8u(0x06064570u) + 1u) amount *= r8u(0x06064570u) + 1;
    if (which > 3) k = (u32)((which - 4) >> 2);
    before = nx_skill(n, 0xc000u | k);
    s = c + SKILLS + (u32)which * 8u;
    w32(s + 4u, r32(s + 4u) + (u32)amount);
    if (r16u(s) < 32000u) add16(s, (u32)nx_clamp(1, amount / 8, 100));
    if (which > 3) add32(c + SKILLS + k * 8u + 4u, (u32)amount);
    level = nx_skill(n, 0xc000u | k);
    if (level <= before) return;
    a = nx_coin(); b = nx_coin() + 1u; d = nx_coin();
    if (k != 2u) d &= (u32)level;
    add8(c + 0x66u, d);
    stamina = r32s(c + STAMINA_MAX);
    add8(c + 0x6cu, nx_coin() & ~(u32)level);
    hp = level;
    if (k == 0) { stamina /= 16; hp = level * 3; add8(c + 0x5du, b); add8(c + 0x60u, a); }
    else if (k == 1u) { stamina = sdiv(stamina, 21); hp = level * 2; add8(c + 0x5du, a); add8(c + 0x60u, b); }
    else if (k == 2u || k == 3u) {
        if (k == 2u) { stamina = sdiv(stamina, 25); add32(c + MANA_MAX, (u32)level); magic = level + half(level + 1); add8(c + 0x63u, a); }
        else { stamina /= 32; add32(c + MANA_MAX, (u32)(half(level) + level)); magic = level; add8(c + 0x63u, b); }
        v = (s32)nx_random4();
        if (v < level - 1) v = (s32)nx_random4(); else v = level - 1;
        if ((s32)add32(c + MANA_MAX, (u32)v) > 900) w32(c + MANA_MAX, 900);
        add8(c + 0x69u, (u32)smod((s32)nx_random(), 3));
        hp = magic;
    }
    if ((s32)add32(c + HP_MAX, (u32)(smod((s32)nx_random(), (hp >> 1) + 1) + hp)) > 999) w32(c + HP_MAX, 999);
    if ((s32)add32(c + STAMINA_MAX, (u32)(smod((s32)nx_random(), (stamina >> 1) + 1) + stamina)) > 9999) w32(c + STAMINA_MAX, 9999);
    nx_play_sound(0x25, NX_NONE, 0, 0x7f);
    w8(c + 0x33u, 0x7f);
    redraw(c, 0x100);
}

/* 0603A3AC: what is left of harm after an ability helped. */
u32 nx_resist(u32 c, u32 which, u32 v)
{
    s32 left = sx(0xaau - r8u(c + which * 3u + 0x5bu));
    v &= 0xffffu;
    return left < 16 ? v >> 3 : (u32)((s32)(v * (u32)left) >> 7);
}

/* 0603A3F0: try the luck; 1 when unlucky. */
u32 nx_unlucky(u32 c, u32 chance)
{
    s32 v;
    chance &= 0xffffu;
    if (nx_coin() && smod((s32)nx_random(), 100) > (s32)chance) return 1;
    v = smod((s32)nx_random(), r8u(c + 0x5au));
    w8(c + 0x5bu, (u32)nx_clamp(r8u(c + 0x5cu), (v > (s32)chance ? -2 : 2) + r8u(c + 0x5bu), r8u(c + 0x5au)));
    return v > (s32)chance;
}

/* ---- items in use ---- */

/* 06027930: charges of an item. */
u32 nx_item_charges(u32 p)
{
    u32 kind;
    if (!p) nx_failed();
    if (r16s(p) == -1) return 0;
    kind = r8u(item((u32)r16s(p)) + 1u);
    return kind == 0 || kind == 1u || kind == 7u ? r16u(p + 2u) & 15u : 0;
}

/* 0602798A: use a charge of the thing in the weapon hand. */
void nx_use_charge(u32 c)
{
    u32 w = worn(c, 1), kind = r8u(item((u32)r16s(w)) + 1u), n = r16u(w + 2u) & 15u;
    if (n && (kind == 0 || kind == 1u || kind == 7u)) { n--; w16(w + 2u, (r16u(w + 2u) & 0xf0u) | n); }
    if (!kind && !n) {
        static const uint8_t spent[][2] = { {0x17, 0x20}, {0x1b, 0x21}, {0x43, 0x47}, {0x44, 0x48}, {0x45, 0x41} };
        u32 i;
        for (i = 0; i < 5u; i++) if (r16s(w) == spent[i][0]) { w16(w, spent[i][1]); break; }
        redraw(c, 0x1000);
    }
    nx_redraw_add(0x210);
    redraw(c, 0x440100);
}

/* 06027A74: armour of an item, halved by sharp things. */
u32 nx_item_armour(u32 record, u32 sharp)
{
    u32 v = r8u(record + 0x24u);
    return sharp ? (u32)nx_scaled(v, 3, (r8u(record + 0x25u) & 7u) + 4u) & 0xffffu : v;
}

static void changed_items(u32 c)
{
    nx_weigh();
    redraw(c, 0x200);
    nx_redraw_add(0x200);
    if (r16s(0x06079860u) == 2) nx_redraw_add(0x10);
}

/* 06036F70: abilities an item changes while worn. */
void nx_item_abilities(u32 c, u32 slot, s32 number, s32 sign)
{
    u32 i, p = (u32)number * 2u + 0x0604abc8u;
    (void)slot;
    if (number == -1) return;
    for (i = 0; i < 2u; i++) {
        u32 which = r8u(p + i) >> 4;
        s32 v = ((r8u(p + i) & 15) - 5) * sign;
        if (!which || !v) continue;
        which--;
        if (which < 7u) { u32 a = c + ABILITY + which * 3u; add8(a, (u32)v); add8(a + 1u, (u32)v); add8(a + 2u, (u32)v); }
        else if (which == 7u) add32(c + MANA_MAX, (u32)v);
        else nx_failed();
    }
}

static void lit_item(u32 slot, s32 number, s32 sign)
{
    u32 light = 0;
    if (slot == 6u && number == 0xa1) light = 0x06046affu;
    else if (slot <= 1u && number == 0x1c) light = 0x06046b00u;
    if (!light) return;
    add16(PARTY + 20u, (u32)(r8s(light) * sign));
    nx_light_from_items();
}

/* Take the item in a slot off: the result goes to out (retail 0603705C,
 * which returns the pair through a hidden pointer). */
void nx_take_off(u32 n, u32 slot, u32 out)
{
    u32 c = (u32)sx(n * SIZE) + CHAMPIONS, p = worn(c, slot);
    s32 number = r16s(p);
    u32 state = r16u(p + 2u);
    w16(p, 0xffff);
    w16(out, (u32)number); w16(out + 2u, state);
    if (number == -1) return;
    nx_item_abilities(c, slot, number, -1);
    lit_item(slot, number, -1);
    if (slot == 1u) nx_combo_start(n);
    if (slot <= 1u) { redraw(c, 0x100000); nx_light_from_items(); }
    add32(PARTY + 60u, 0u - r8u(item((u32)number) + 8u));
    changed_items(c);
}

/* 060371AC: put an item on. */
void nx_put_on(u32 n, u32 p, u32 slot)
{
    u32 c = (u32)sx(n * SIZE) + CHAMPIONS, to = worn(c, slot);
    s32 number = r16s(p);
    if (number == -1) return;
    lit_item(slot, number, 1);
    nx_item_abilities(c, slot, number, 1);
    w16(to, (u32)number); w16(to + 2u, r16u(p + 2u));
    w16(p, 0xffff); w16(p + 2u, 0);
    if (slot == 1u) nx_combo_start(n);
    if (slot <= 1u) { redraw(c, 0x100000); nx_light_from_items(); }
    add32(PARTY + 60u, r8u(item((u32)number) + 8u));
    changed_items(c);
}

/* Take the item out of the hand: -1 when there is none (retail 06036A4C,
 * which returns the pair through a hidden pointer). */
void nx_hand_take(u32 out)
{
    if (r8u(HAND + 0x13u) != 1u) { w16(out, 0xffff); return; }
    w16(out, r8u(HAND + 0x14u)); w16(out + 2u, r16u(HAND + 0x16u));
    add32(PARTY + 60u, 0u - (nx_item_weight(out) & 0xffffu));
    w8(HAND + 0x14u, 0xff); w16(HAND + 0x16u, 0);
    nx_cursor_set(HAND, 0);
    nx_redraw_add(0x200);
}

/* 06036AF0: give the hand an item. */
void nx_hand_give(u32 p)
{
    if (r16s(p) < 0) return;
    if (r8u(HAND + 0x13u)) nx_failed();
    w8(HAND + 0x14u, r16u(p)); w16(HAND + 0x16u, r16u(p + 2u));
    nx_cursor_set(HAND, 1);
    add32(PARTY + 60u, nx_item_weight(p) & 0xffffu);
    w16(p, 0xffff); w16(p + 2u, 0);
    nx_hand_examine(0);
    nx_redraw_add(0x200);
}

/* 06036D7A: exchange the hand and a place in the stock. */
u32 nx_stock_exchange(u32 place)
{
    u32 p = STOCK + place * 4u, number, state;
    if (place >= 0x200u) nx_failed();
    if (r16s(p) == -1 && !r8u(HAND + 0x13u)) return 0;
    if (r8u(HAND + 0x13u) == 1u) {
        number = r8u(HAND + 0x14u); state = r16u(HAND + 0x16u);
        if (r16s(p) == -1) nx_cursor_set(HAND, 0);
        else { w8(HAND + 0x14u, r16u(p)); w16(HAND + 0x16u, r16u(p + 2u)); nx_cursor_set(HAND, 1); }
        w16(p, number); w16(p + 2u, state);
        if (r8u(HAND + 0x13u)) nx_cursor_set(HAND, 1);
    } else {
        w8(HAND + 0x14u, r16u(p)); w16(HAND + 0x16u, r16u(p + 2u));
        w16(p, 0xffff); w16(p + 2u, 0);
        nx_cursor_set(HAND, 1);
    }
    return 1;
}

/* 06036E58: use the hand on a slot of a champion; slot 7 drops the item. */
u32 nx_slot_exchange(u32 n, u32 slot)
{
    u32 c = nx_champion((s32)n), t = nx_push(8), old = t + 4u, r = 1;
    nx_hand_take(t);
    if (slot == 7u) { if (r16s(t) != -1) nx_drop_item(r32(0x06064568u) + 0x28u, r16s(t), (u32)r16s(t + 2u), 0); }
    else if (r16s(t) < 0) {
        nx_take_off(n, slot, old);
        if (r16s(old) == -1) r = 0;
        else { nx_hand_give(old); redraw(c, 0x1000); }
    } else if (slot < 2u || (r8u(item((u32)r16s(t)) + 2u) & r32(0x06048874u + slot * 4u))) {
        nx_take_off(n, slot, old);
        nx_put_on(n, t, slot);
        if (r16s(old) > -1) nx_hand_give(old);
        redraw(c, 0x1000);
    } else { nx_hand_give(t); r = 0; }
    nx_pop(8);
    return r;
}

/* 060372EC: put an item in the stock, or on the floor when it is full. */
u32 nx_stock_add(u32 p)
{
    u32 i;
    if (r16s(p) < 0) return 0;
    for (i = 0; r16s(STOCK + i * 4u) != -1; i++)
        if (i >= 0x200u) { nx_drop_item(r32(VIEW + 12u) + 0x28u, r16s(p), (u32)r16s(p + 2u), 0); return 0; }
    w32(STOCK + i * 4u, r32(p));
    add32(PARTY + 60u, nx_item_weight(STOCK + i * 4u) & 0xffffu);
    nx_weigh();
    nx_redraw_add(0x200);
    return 1;
}

/* 0603737A: put the hand's item in the stock. */
s32 nx_hand_store(void)
{
    u32 t = nx_push(4);
    s32 number, r = -1;
    nx_hand_take(t);
    number = r16s(t);
    if (number >= 0) {
        u32 state = r16u(t + 2u);
        if (nx_stock_add(t)) { w16(0x0607988cu, (u32)number); w16(0x0607988eu, state); r = number; }
    }
    nx_pop(4);
    return r;
}

/* ---- food, potions and condition ---- */

/* 060360FC: change stamina; what is missing hurts. */
void nx_use_stamina(u32 n, s32 v)
{
    u32 c;
    if (v > 0) v = (v >> 2) + 1;
    c = nx_champion((s32)n);
    if (r16s(worn(c, 1)) == 0x31) { if (v > 0 && !(v = half(v))) return; }
    else if (r16s(worn(c, 1)) == 0x19 && v > 0) v *= 2;
    v = r32s(c + STAMINA) - v;
    w32(c + STAMINA, (u32)v);
    if (v < 1) { w32(c + STAMINA, 0); nx_hurt(n, -v >> 1, 0, 0); }
    else if (r32s(c + STAMINA_MAX) < v) w32(c + STAMINA, r32(c + STAMINA_MAX));
    redraw(c, 0x440300);
    nx_redraw_add(0x210);
}

/* 060378AA: strengthen or weaken an ability for a while. */
void nx_ability_change(u32 c, u32 which, s32 v)
{
    u32 a = c + ABILITY + which * 3u;
    s32 now = r8u(a + 1u);
    if (v < 0) { if (v <= r8u(a + 2u) - now) v = r8u(a + 2u) - now; }
    else {
        if (now > 0x78) v = (now > 0x96 ? v >> 2 : v >> 1) + 1;
        if (0xaa - now <= v) v = 0xaa - now;
    }
    add8(a + 1u, (u32)v);
}

/* 060373D0: eat or drink. */
u32 nx_consume(u32 n, u32 p)
{
    u32 c = (u32)sx(n * SIZE) + CHAMPIONS, rec = item((u32)r16s(p)), before = nx_item_weight(p), kind;
    s32 number = r16s(p), v;
    if (!(r8u(rec + 2u) & 1u)) return 0;
    kind = r8u(rec + 1u);
    if (kind == 2u) {
        v = r16s(rec + 0x24u) + r16s(c + FOOD);
        w16(c + FOOD, (u32)(v < 0x800 ? v : 0x800));
        nx_play_sound(12, NX_NONE, NX_NONE, 0x7f);
        if (number == 0x94) nx_poison_cure(n);
        else if (number == 0x95) { if (nx_coin()) nx_poison(n, smod((s32)nx_random(), 10) + 20); }
        else if (number == 0x96) { if (!smod((s32)nx_random(), 3)) nx_poison(n, smod((s32)nx_random(), 10) + 30); }
        else if (number >= 0x97 && number <= 0x99) {
            u32 a = c + (number == 0x97 ? (u32)HP_MAX : number == 0x98 ? (u32)STAMINA_MAX : (u32)MANA_MAX);
            /* The original limits the wrong value for mana. */
            if ((s32)add32(a, (u32)(smod((s32)nx_random(), 10) + 1)) > 999) w32(number == 0x99 ? c + STAMINA_MAX : a, 999);
        }
        w16(p, 0xffff);
        w16(p + 2u, 0);
    } else if (kind == 3u) {
        s32 power = r8u(p + 3u), strength, part, effect = -1, k;
        strength = sdiv(power, 25) + 8;
        part = sdiv(0x1ff - power, sdiv(power + 1, 8) + 32) >> 1;
        switch (number) {
        case 0: {
            u32 was = r16u(c + WOUNDS);
            s32 tries = 10, times = sdiv(power, 42);
            if (times < 1) times = 1;
            add32(c + HP, (u32)sdiv(r32s(c + HP_MAX), part));
            if (was) do {
                for (k = 0; k < times; k++) w16(c + WOUNDS, r16u(c + WOUNDS) & nx_random());
                times = 1;
            } while (was == (u32)r16s(c + WOUNDS) && --tries);
            redraw(c, 0x2200);
            effect = 14;
            break;
        }
        case 1: nx_ability_change(c, 2, strength); effect = 16; break;
        case 2: nx_ability_change(c, 1, sdiv(power, 35) + 5); effect = 9; break;
        case 3: nx_ability_change(c, 3, strength); effect = 12; break;
        case 4: nx_ability_change(c, 4, strength); effect = 13; break;
        case 5:
            strength += strength >> 1;
            if (r16s(c + SHIELD) > 50) strength >>= 2;
            add16(c + SHIELD, (u32)strength);
            nx_later(6, (u32)strength, n, (u32)(strength * strength * 8));
            redraw(c, 0x1000);
            nx_aura(n, 0);
            break;
        case 6:
            v = r32s(c + MANA) + strength * 2 - 8;
            if (v > 900) v = 900;
            if (r32s(c + MANA_MAX) < v) {
                s32 low = r32s(c + MANA_MAX);
                if (low < r32s(c + MANA)) low = r32s(c + MANA);
                v -= (v - low) >> 1;
            }
            w32(c + MANA, (u32)v);
            effect = 17;
            break;
        case 7: {
            s32 most = r32s(c + STAMINA_MAX), give = sdiv(most, part);
            if (most - r32s(c + STAMINA) < give) give = most - r32s(c + STAMINA);
            add32(c + STAMINA, (u32)give);
            effect = 11;
            break;
        }
        case 8: nx_poison_cure(n); effect = 15; break;
        case 9: w16(c + WATER, 0x800); break;
        default: break;
        }
        if (effect > 0) {
            u32 t = nx_push(4);
            w16(t, n * 0x40u + 0x28u); w16(t + 2u, 0xffee);
            nx_spark((u32)effect, t);
            nx_pop(4);
        }
        nx_play_sound(13, NX_NONE, NX_NONE, 0x7f);
        w16(p, 10);
        w16(p + 2u, 0);
    } else {
        if (number != 0x9e) nx_failed();
        v = r16u(p + 2u) & 15u;
        if (!v) return 0;
        nx_drink_sip(c);
        v--;
        w16(p + 2u, (r16u(p + 2u) & 0xf0u) | (u32)v);
        if (!v) { w16(p, 0x9d); w16(p + 2u, 0); }
    }
    if (r32s(c + STAMINA_MAX) < r32s(c + STAMINA)) w32(c + STAMINA, r32(c + STAMINA_MAX));
    if (r32s(c + HP_MAX) < r32s(c)) w32(c, r32(c + HP_MAX));
    add32(PARTY + 60u, (nx_item_weight(p) & 0xffffu) - (before & 0xffffu));
    nx_redraw_add(0x210);
    redraw(c, 0x440100);
    return 1;
}

/* A drink of water. */
void nx_drink_sip(u32 c)
{
    s32 v = 0x320 + r16s(c + WATER);
    w16(c + WATER, (u32)(v < 0x800 ? v : 0x800));
    nx_play_sound(13, NX_NONE, NX_NONE, 0x7f);
}

/* 06037876: the leader drinks from a fountain. */
void nx_drink_fountain(void) { nx_drink_sip((u32)sx(r16u(PARTY + 14u) * SIZE) + CHAMPIONS); }

/* 0603BDD0: food (0) or drink (1) in the stock, the best to use first. */
u32 nx_stock_food(u32 drink)
{
    u32 k = drink ? 0x0604bbf8u : 0x0604bbd4u, i;
    for (; r32s(k) != -1; k += 4u)
        for (i = 0; i < 0x200u; i++) if (r16s(STOCK + i * 4u) == r32s(k)) return STOCK + i * 4u;
    return 0;
}

/* 0603BE10: feed one champion. */
void nx_feed(u32 n)
{
    u32 c = nx_champion((s32)n), p;
    if (!r32(c)) return;
    while (r16s(c + FOOD) < 0x800 && (p = nx_stock_food(0)) != 0 && nx_consume(n, p)) {}
    while (r16s(c + WATER) < 0x800 && (p = nx_stock_food(1)) != 0 && nx_consume(n, p)) {}
}

/* 0603BE8C: feed everyone in turns. The original looks at the food when it
 * gives water too. */
void nx_feed_all(void)
{
    u32 drink;
    for (drink = 0; drink < 2u; drink++) {
        s32 full, i;
        do {
            full = 0;
            for (i = 0; i < r16u(PARTY); i++) {
                u32 c = nx_champion(i), p;
                if (!r32(c) || r16s(c + FOOD) >= 0x800) { full++; continue; }
                p = nx_stock_food(drink);
                if (p && nx_consume((u32)i, p)) continue;
                if (drink) return;
                full = 99;
                break;
            }
        } while (full < r16u(PARTY));
    }
}

/* ---- harm ---- */

/* 06035C44: hurt a champion: places that may be wounded, kind of harm. */
s32 nx_hurt(u32 n, s32 v, u32 places, s32 kind)
{
    u32 c, i, armour = 0, count = 0;
    s32 limit;
    if (n == NX_NONE || n + 1u == r32(JOINING) || r8u(0x060800d0u) || v < 1) return 0;
    c = (u32)sx(n * SIZE) + CHAMPIONS;
    kind = sx((u32)kind);
    if (!r32(c)) v = 0;
    else {
        if (kind) {
            for (i = 0; i < 6u; i++)
                if (places & 1u << i) { count++; armour += (u32)nx_armour(n, (kind == 4 ? 0x8000u : 0) | i); }
            armour &= 0xffffu;
            if (count) armour = (u32)sdiv((s32)armour, (s32)count) & 0xffffu;
            if (kind == 5) v = (s32)(nx_resist(c, 5, (u32)v) & 0xffffu) - r16u(0x060800aau);
            else if (kind == 6) {
                s32 left = sx(0x73u - r8u(c + 0x64u));
                v = left < 1 ? 0 : (s32)(nx_scaled((u32)v, 6, (u32)left) & 0xffff);
            } else {
                if (kind == 1) v = (s32)(nx_resist(c, 6, (u32)v) & 0xffffu) - r16u(0x060800a8u);
                else if (kind == 2) armour >>= 1;
                if (v > 0) {
                    v = nx_scaled((u32)v, 6, (u32)(0x82 - sx(armour))) & 0xffff;
                    nx_play_sound((u32)r8s(nx_coin() + TALK + (u32)(r8s(c + VOICE) * 4) + 1u), NX_NONE, NX_NONE, 0x7f);
                }
            }
            if (v > 0) {
                limit = sx(nx_resist(c, 4, (nx_random() & 0x7fu) + 10u));
                while (limit < v) {
                    u32 w = PARTY + 40u + n * 2u;
                    w16(w, r16u(w) | (((1u << (nx_random() & 7u)) & 0xffffu) & places));
                    limit = sx((u32)limit << 1);
                    if (!limit) break;
                }
                if (r8u(RESTING)) nx_rest_disturbed();
            }
        }
        if (v < 1) v = 0;
    }
    add16(PARTY + 32u + n * 2u, (u32)v);
    return v;
}

/* 06036048: hurt everyone, a little more or less each. */
s32 nx_hurt_all(s32 v, u32 places, s32 kind)
{
    s32 spread, i, hurt = 0;
    if (!v) return 0;
    spread = (v >> 3) + 1; v -= spread; spread *= 2;
    for (i = 0; i < r16u(PARTY); i++) {
        s32 now = smod((s32)nx_random(), spread) + v;
        now = now < 1 ? 1 : v + smod((s32)nx_random(), spread);
        if (nx_hurt((u32)i, now, places, kind)) hurt++;
    }
    return hurt;
}

/* 06035F58: poison; goes on while there is some left. */
void nx_poison(u32 n, s32 v)
{
    u32 c;
    s32 now;
    if (n == NX_NONE || n + 1u == r32(JOINING)) return;
    c = nx_champion((s32)n);
    now = v >> 6;
    nx_hurt(n, now < 1 ? 1 : now, 0, 0);
    redraw(c, 0x100);
    if (r32(0x0607985cu)) redraw(c, 0x800);
    if (v != 1) { add8(c + POISON, 1); nx_later(7, (u32)(v - 1), n, 0x120); }
}

/* 0603601C */
void nx_poison_cure(u32 n)
{
    if (n == NX_NONE) return;
    nx_later_forget_one(7, n);
    w8((u32)sx(n * SIZE) + CHAMPIONS + POISON, 0);
}

/* 060357A4: a champion drops everything. */
void nx_drop_all(u32 n)
{
    u32 i, t = nx_push(4);
    for (i = 0; i < 7u; i++) {
        nx_take_off(n, i, t);
        if (r16s(t) != -1) nx_drop_item(r32(VIEW + 8u), r16s(t), (u32)r16s(t + 2u), 0);
    }
    nx_pop(4);
    nx_weigh();
}

/* 0603ACFA: champions alive. */
s32 nx_alive(void)
{
    s32 i, r = 0;
    for (i = 0; i < r16u(PARTY); i++) r += r32((u32)sx((u32)(i * SIZE)) + CHAMPIONS) != 0;
    return r;
}

/* 060358B8: death of a champion. */
void nx_die(u32 n)
{
    u32 c;
    if (r32(0x06049b58u)) nx_failed();
    c = nx_champion((s32)n);
    nx_play_sound((u32)r8s((u32)(r8s(c + VOICE) * 4) + TALK + 3u), NX_NONE, NX_NONE, 0x7f);
    if (nx_alive() < 2) {
        if (r32(0x0604be1cu)) { w32(c, r32(c + HP_MAX)); redraw(c, 0x1000); return; }
        w32(c, 0);
        redraw(c, 0x2001000);
        nx_hand_store();
        w16(PARTY, 0);
        nx_later(0x84, 0, 0, 8);
        nx_whiten(-1);
        w8(PARTY + 16u, 0);
        nx_events_stop();
        return;
    }
    w32(c, 0); w32(c + STAMINA, 0); w32(c + MANA, 0);
    redraw(c, 0x2001000);
    if (r32(0x0607985cu)) nx_stock_close();
    nx_redraw_add(0x100000);
    nx_drop_all(n);
    nx_drop_item(r32(0x06064564u), 0x9c, n, 0);
    w8(c + 0x3du, 0);
    nx_fill(c + 0x3eu, 0x80, 5);
    if (r8u(c + POISON)) nx_poison_cure(n);
    if (r32(PARTY + 12u) == n) nx_leader_next(0);
}

/* 06035A1C: everyone dies. */
void nx_die_all(void)
{
    u32 safe = r32(0x0604be1cu);
    s32 i;
    w32(0x0604be1cu, 0);
    nx_hand_store();
    for (i = 0; i < r16u(PARTY); i++) nx_die((u32)i);
    w32(0x0604be1cu, safe);
}

/* 0603AE26: champion standing at a place. */
s32 nx_champion_at(u32 place)
{
    s32 i;
    for (i = 0; i < r16u(PARTY); i++) {
        u32 c = CHAMPIONS + (u32)i * SIZE;
        if (r8u(c + PLACE) == place && r32(c)) return i;
    }
    return -1;
}

/* 06035A62: bring a champion back at an altar. */
void nx_resurrect(u32 n)
{
    u32 c = nx_champion((s32)n);
    s32 v;
    if (nx_champion_at(r8u(c + PLACE)) != -1) {
        for (v = 0; nx_champion_at((u32)v) != -1; v++) {}
        w8(c + PLACE, (u32)v);
    }
    v = r32s(c + HP_MAX) - (r32s(c + HP_MAX) >> 6) - 1;
    if (v < 25) v = 25;
    w32(c + HP_MAX, (u32)v); w32(c, (u32)half(v));
    v = half(r32s(c + STAMINA_MAX));
    if (r32s(c + STAMINA) < v) w32(c + STAMINA, (u32)v);
    if (r16s(c + FOOD) < -0x200) w16(c + FOOD, 0u - 0x200u);
    if (r16s(c + WATER) < -0x200) w16(c + WATER, 0u - 0x200u);
    redraw(c, 0x19200);
    nx_redraw_champions(0x1080);
    nx_redraw_add(0x120200);
}

/* 06035B5A: take the collected harm from the champions. */
void nx_harm_apply(void)
{
    s32 i;
    for (i = 0; i < r16u(PARTY); i++) {
        u32 c = CHAMPIONS + (u32)i * SIZE, at = (u32)i * 2u + PARTY, wounds = r16u(at + 40u), v = r16u(at + 32u);
        w16(c + WOUNDS, r16u(c + WOUNDS) | wounds);
        w16(at + 40u, 0);
        if (!v) continue;
        w16(nx_spark(0x12, (u32)(i * 3 + 2) * 12u + 0x06048428u) + 0x18u, v);
        w16(at + 32u, 0);
        if (!r32(c)) continue;
        if (r32s(c) - (s32)v < 1) { nx_die((u32)i); continue; }
        w32(c, r32(c) - v);
        redraw(c, wounds ? 0x402100u : 0x400100u);
    }
}

/* ---- as time goes by ---- */

/* 060361A8: mana, stamina, food, health and abilities of a champion. */
void nx_champion_live(u32 n, s32 luck)
{
    u32 c = (u32)sx(n * SIZE) + CHAMPIONS, i, resting = r8u(RESTING), often;
    s32 wise = nx_skill(n, 3), v = nx_skill(n, 2), most, less = 0, step, level;
    int awake = !resting || r8s(SLEEPER) != (s32)n; /* one champion is looked at while the others rest */
    int slow_food = r16u(PARTY + 0x62u) & 1u, asleep = resting && awake;
    if (r32s(c + MANA) < r32s(c + MANA_MAX) && luck < r8u(c + 0x64u) + wise + v) {
        if (awake) {
            s32 cost = 16 - (wise + v), give = sdiv(r32s(c + MANA_MAX), 40);
            if (r16s(worn(c, 1)) == 0x30) give += half(give) + 1;
            if (asleep) give *= 2;
            give++;
            nx_use_stamina(n, (cost < 7 ? 7 : cost) * give);
            if (r32s(c + MANA_MAX) - r32s(c + MANA) < give) give = r32s(c + MANA_MAX) - r32s(c + MANA);
            add32(c + MANA, (u32)give);
        }
    } else if (r32s(c + MANA_MAX) < r32s(c + MANA)) add32(c + MANA, NX_NONE);
    for (i = 0; i < 20u; i++) if (r16s(c + SKILLS + i * 8u)) add16(c + SKILLS + i * 8u, 0xffff);

    level = 4;
    most = r32s(c + STAMINA_MAX);
    for (v = most >> 1; r32s(c + STAMINA) < v; v >>= 1) level += 2;
    step = nx_clamp(1, (most >> 8) - 1, 6);
    if (asleep) step <<= 1;
    do {
        int tired = level > 4;
        if (r16s(c + FOOD) < -0x200) { if (!tired) { less += step; add16(c + FOOD, 0xfffe); } }
        else {
            if (r16s(c + FOOD) >= 0) less -= step;
            add16(c + FOOD, 0u - (u32)(tired ? slow_food ? level / 2 / 2 + 2 : level / 2 / 4 + 1 : 2));
        }
        if (r16s(c + WATER) < -0x200) { if (!tired) { less += step; add16(c + WATER, 0xffff); } }
        else {
            if (r16s(c + WATER) >= 0) less -= step;
            add16(c + WATER, 0u - (u32)(tired ? slow_food ? level / 4 / 2 + 1 : level / 4 / 4 + 1 : 1));
        }
        level--;
    } while (level && r32s(c + STAMINA) - less < r32s(c + STAMINA_MAX));
    v = half(less);
    nx_use_stamina(n, less < 0 ? v ? v : -1 : v + 1);
    if (r16s(c + FOOD) < -0x400) w16(c + FOOD, 0u - 0x400u);
    if (r16s(c + WATER) < -0x400) w16(c + WATER, 0u - 0x400u);

    if (r32s(c) < r32s(c + HP_MAX) && r32s(c + STAMINA_MAX) / 4 <= r32s(c + STAMINA) && luck < r8u(c + 0x67u) + 12 && awake) {
        v = (r32s(c + HP_MAX) >> 7) + 1;
        if (asleep) v *= 2;
        if (r16s(worn(c, 6)) == 0xa3) v += half(v) + 1;
        if (r32s(c + HP_MAX) - r32s(c) < v) v = r32s(c + HP_MAX) - r32s(c);
        add32(c, (u32)v);
    }
    often = asleep ? 3u : 15u;
    if (!(r32(0x0604b8ecu) & often))
        for (i = 0; i < 7u; i++) {
            u32 a = c + ABILITY + i * 3u;
            s32 normal = r8u(a), now = r8u(a + 1u);
            if (now < normal) w8(a + 1u, (u32)now + 1u);
            else if (now > normal) w8(a + 1u, (u32)(now - sdiv(now, normal)));
        }
    redraw(c, 0x400100);
    nx_redraw_add(0x10);
}

/* 060366B8: time for the party. */
void nx_party_live(s32 ticks)
{
    s32 v;
    u32 i, c;
    add32(0x06080958u, (u32)ticks);
    if (r32(PARTY + 0x44u) && (s32)add32(PARTY + 0x44u, 0u - (u32)ticks) < 1) w32(PARTY + 0x44u, 0);
    nx_later_run((u32)ticks);
    if (!r16s(PARTY)) return;
    nx_harm_apply();
    if ((int16_t)add16(PARTY + 50u, (u32)ticks) >= 0xf00) { add16(PARTY + 50u, 0u - 0xf00u); nx_torches_burn(); }
    if (r16s(PARTY + 28u)) {
        add16(PARTY + 28u, 0u - (u32)ticks);
        if ((int16_t)add16(0x0608098eu, 0u - (u32)ticks) < 0) { add16(0x0608098eu, 0x3c); nx_play_sound(11, NX_NONE, 0, 0x7f); }
        if (r16s(PARTY + 28u) < 1) w16(PARTY + 28u, 0);
    }
    if ((r16u(PARTY + 0x62u) & 1u) && r8u(PARTY + 16u) && r8u(VIEW + 20u) >= 1u &&
        (!r8u(RESTING) || r8s(SLEEPER) != -1)) {
        c = (u32)sx(r32(PARTY + 12u) * SIZE) + CHAMPIONS;
        v = r16s(c + 0x46u) + ticks;
        if (r16s((u32)(r8u(VIEW + 20u) - 1) * 2u + 0x0604b8ccu) / 8 <= v) {
            v = 0;
            redraw(c, 0x400100);
            nx_redraw_add(0x10);
            if ((s32)add32(c + MANA, NX_NONE) < 1) { w32(c + MANA, 0); w8(PARTY + 16u, 0); nx_redraw_add(0x80010); }
        }
        w16(c + 0x46u, (u32)v);
    }
    for (i = 0; i < r16u(PARTY); i++) {
        c = CHAMPIONS + i * SIZE;
        if (!r32(c) || i + 1u == r32(JOINING)) continue;
        nx_combo_run(i, ticks);
        if (r16s(c + WAIT) && (int16_t)add16(c + WAIT, 0u - (u32)ticks) < 1) w16(c + WAIT, 0);
    }
    v = (s32)add32(0x06080994u, (u32)ticks);
    if (!r8u(RESTING)) { if (v < 0x80) return; add32(0x06080994u, 0u - 0x80u); add32(0x06080998u, 8); }
    else { if (v < 16) return; add32(0x06080994u, 0u - 16u); add32(0x06080998u, 1); }
    { /* where the party has been, for its shadows */
        u32 pos = r32(VIEW + 8u), trail = r8u(PARTY + 0x864u) * 4u + PARTY + 0x866u;
        if (r8s(trail) != r16s(pos) || r8s(trail + 1u) != r16s(pos + 2u)) {
            w8(trail, r16u(pos)); w8(trail + 1u, r16u(pos + 2u));
            w16(trail + 2u, r16u(r32(VIEW + 12u) + 16u));
            if ((add8(PARTY + 0x864u, 1) & 0xffu) == 24u) w8(PARTY + 0x864u, 0);
        }
    }
    if ((s32)add32(0x0604b8f0u, 0u - (u32)ticks) < 1) {
        u32 k;
        add32(0x0604b8f0u, 8);
        k = add32(0x0604b8ecu, 1);
        for (i = 0; i < r16u(PARTY); i++)
            if (r32(CHAMPIONS + i * SIZE) && i + 1u != r32(JOINING))
                nx_champion_live(i, (s32)(((k & 4u) >> 2) + (k & 1u) * 4u + (k & 2u)) * 16);
    }
    nx_light_from_items();
}

/* 0603BB3C: light from the things in the hands. */
void nx_light_from_items(void)
{
    s32 light[8], i, k, sum = 0, shift = 6, dark;
    if (nx_event_mode() == 12u) return;
    if (r8u(0x06064570u) < 2u) { w32(0x06079864u, 0); nx_light_step(7); return; }
    for (i = 0; i < 8; i++) {
        u32 w = worn(CHAMPIONS + (u32)(i / 2) * SIZE, (u32)i & 1u);
        light[i] = r16s(w) == 0x42 ? r16u(w + 2u) & 15 : 0;
    }
    for (i = 0; i < 4; i++)
        for (k = i + 1; k < 8; k++) if (light[i] < light[k]) { s32 t = light[k]; light[k] = light[i]; light[i] = t; }
    for (i = 0; i < 4; i++) {
        if (!light[i]) continue;
        sum += (s32)((u32)r8s(0x06046afcu + (u32)light[i]) << shift) >> 6;
        if (shift) shift--;
    }
    sum = sx((u32)sum + r16u(PARTY + 20u));
    if (sum < 1) dark = 7;
    else for (dark = 0; sum < r8s(0x06046b0cu + (u32)dark); dark++) {}
    w32(0x06079864u, (u32)dark);
    if (nx_event_mode() != 12u) nx_light_step((u32)(7 - dark));
}

/* 0603BD1E: torches burn down. */
void nx_torches_burn(void)
{
    u32 i, k, n = r16u(PARTY), any = 0;
    if (r32(JOINING)) n--;
    for (i = 0; i < n; i++)
        for (k = 0; k < 2u; k++) {
            u32 c = CHAMPIONS + i * SIZE, w = worn(c, k);
            if (r16s(w) != 0x42 || !(r16u(w + 2u) & 15u)) continue;
            any = 1;
            w16(w + 2u, (r16u(w + 2u) & 0xf0u) | ((r16u(w + 2u) & 15u) - 1u));
            redraw(c, 0x1000);
        }
    if (any) nx_light_from_items();
}

/* ---- the party ---- */

/* 06036CB0: parts of all champions to redraw. */
void nx_redraw_champions(u32 bits)
{
    s32 i;
    for (i = 0; i < r16u(PARTY); i++) redraw(CHAMPIONS + (u32)i * SIZE, bits);
}

/* 06036BD4: next or previous champion leads. */
void nx_leader_next(u32 back)
{
    s32 n = r32s(PARTY + 12u), count = r16u(PARTY);
    if (!count) return;
    if (nx_alive() < 1) { nx_failed(); return; }
    redraw(nx_champion(n), 0x4008000);
    do {
        if (back) { if (--n < 0) n = count - 1; }
        else if (++n >= count) n = 0;
    } while (!r32((u32)sx((u32)(n * SIZE)) + CHAMPIONS));
    if (n == r32s(PARTY + 12u)) return;
    redraw((u32)sx((u32)(n * SIZE)) + CHAMPIONS, 0x4008080);
    w32(PARTY + 12u, (u32)n);
    nx_redraw_add(0x50);
}

/* 06036C84 */
u32 nx_champion_place(u32 place)
{
    u32 c;
    for (c = CHAMPIONS; c < CHAMPIONS + 4u * SIZE; c += SIZE) if (r32(c) && r8u(c + PLACE) == place) return c;
    return 0;
}

/* 0603795E: wait before the next attack. */
void nx_wait_add(u32 n, u32 v)
{
    u32 c = nx_champion((s32)n);
    add16(c + WAIT, v);
    w16(c + COMBO_TIME, 0);
    redraw(c, 0x8000);
}

/* 060379E0 */
void nx_party_freeze(s32 v) { if ((s32)add32(PARTY + 0x44u, (u32)v) > 300) w32(PARTY + 0x44u, 300); }

/* 0603572A, 0603576E: rest, with one champion looked at or none, and wake. */
void nx_rest(s32 n)
{
    if (r8u(RESTING)) nx_wake();
    nx_events_flush();
    w8(RESTING, 1); w8(SLEEPER, (u32)n);
    if (n < 0) nx_redraw_add(0x800);
    w32(0x0604b8f0u, 0);
}
void nx_wake(void)
{
    if (r8s(SLEEPER) < 0) nx_redraw_add(0x1000);
    nx_redraw_add(0x100000);
    nx_events_flush();
    w8(RESTING, 0); w8(SLEEPER, 0xff);
}

/* 0603AE7C: can the champion reach the row in front. */
u32 nx_front(u32 c) { return !(r8u(c + PLACE) & 2u) || nx_champion_at(r8u(c + PLACE) & 1u) == -1; }

/* 0603AEB2: someone holds the firestaff's ring. */
u32 nx_holds_9f(void)
{
    s32 i;
    for (i = 0; i < r16u(PARTY); i++) {
        u32 c = CHAMPIONS + (u32)i * SIZE;
        if (r16s(worn(c, 0)) == 0x9f || r16s(worn(c, 1)) == 0x9f) return 1;
    }
    return 0;
}

/* ---- attacks ---- */

/* 0603A472: attack of the weapon at a step of the combination. A weapon has
 * three. The original lets a fourth through (it asks for a step below 4): it
 * takes the byte after the three for an attack and the number of the first
 * attack for the skill it needs. A champion that skilled stops the original
 * with "not found menu parts = 255", yam/menu.c line 795, as there is no
 * picture for a fourth. */
u32 nx_attack(u32 n, s32 step)
{
    u32 w, rec, r, need;
    if (step >= 3) return 0;
    w = worn(nx_champion((s32)n), 1);
    if (step < 0) nx_failed();
    if (r16s(w) == -1) return (u32)r8s((u32)step + 0x0604ba00u);
    rec = item((u32)r16s(w));
    r = r8u(rec + 16u + (u32)step);
    if (!step) return r;
    need = r8u((u32)step - 1u + rec + 14u);
    if ((need & 0x80u) && !nx_item_charges(w)) return 0;
    return nx_skill(n, r8u(r * 10u + r32(COMBOS) + 4u)) < (s32)(need & 0x7fu) ? 0 : r;
}

/* 0603A55C: the combination goes on with time. */
void nx_combo_run(u32 n, s32 ticks)
{
    u32 c = nx_champion((s32)n), a;
    if (r8s(c + COMBO) < 0 || !nx_attack(n, r8s(c + COMBO))) return;
    if ((int16_t)add16(c + COMBO_TIME, (u32)ticks) >= r16s(c + COMBO_END)) {
        if (r8s(c + COMBO) < 4) add8(c + COMBO, 1);
        a = nx_attack(n, r8s(c + COMBO));
        if (a) {
            add16(c + COMBO_TIME, 0u - r16u(c + COMBO_END));
            w16(c + COMBO_END, (u32)r8u(a * 10u + r32(COMBOS)) << 3);
        }
        redraw(c, 0x8000);
    }
    redraw(c, 0x200000);
}

/* 0603A602 */
void nx_combo_start(u32 n)
{
    u32 c = nx_champion((s32)n), a = nx_attack(n, 0);
    w16(c + COMBO_TIME, 0);
    w16(c + COMBO_END, a ? (u32)r8u(a * 10u + r32(COMBOS)) << 3 : 0);
    w8(c + COMBO, a ? 0 : 0xff);
    redraw(c, 0x8000);
}

/* 0603A678: armour of a part of the body. */
s32 nx_armour(u32 n, u32 part)
{
    u32 sharp = part & 0x8000u, c = (u32)sx(n * SIZE) + CHAMPIONS, i, rec;
    s32 held = 0, v;
    part &= 0xffff7fffu;
    for (i = 0; i < 2u; i++) {
        s32 number = r16s(worn(c, i));
        if (number < 0) continue;
        rec = item((u32)number);
        if (r8u(rec + 1u) != 1u || !(r8u(rec + 0x25u) & 0x80u)) continue;
        v = nx_hit_power(n, i);
        held += (s32)((nx_item_armour(rec, sharp) + (u32)v) * r8u(0x06048d41u + part)) >> (i == part ? 4 : 5);
    }
    v = smod((s32)nx_random(), (r8u(c + 0x67u) >> 3) + 1);
    if (sharp) v >>= 1;
    v += r16s(c + SHIELD) + r32s(c + ARMOUR) + r16u(PARTY + 22u) + held;
    rec = (u32)(r16s(worn(c, part)) * 0x28) + r32(ITEMS);
    if ((s32)part > 1 && r8u(rec + 1u) == 1u) v += (s32)nx_item_armour(rec, sharp);
    if (r16u(c + WOUNDS) & 1u << (part & 31u)) v -= (s32)nx_random4() + 8;
    if (r8u(RESTING)) v >>= 1;
    return nx_clamp(0, v >> 1, 100);
}

/* 0603A7FA: strength of a hand with what it holds. */
s32 nx_hit_power(u32 n, u32 slot)
{
    u32 c = (u32)sx(n * SIZE) + CHAMPIONS, w = worn(c, slot), rec;
    s32 v = (s32)(nx_random() & 15u), weight, limit;
    rec = (u32)(r16s(w) * 0x28) + r32(ITEMS);
    v += r8u(c + 0x5eu);
    weight = (s32)(nx_item_weight(w) & 0xffffu);
    limit = (s32)(nx_load_limit(c) & 0xffff) >> 4;
    if (limit < weight) {
        s32 far_limit = ((limit - 12) >> 1) + limit;
        v += far_limit < weight ? (weight - far_limit) * -2 : (weight - limit) >> 1;
    } else v += weight - 12;
    if (!r8u(rec + 1u)) {
        u32 kind = r8u(rec + 0x26u);
        s32 skill = 0;
        if (kind == 0 || kind == 2u) skill = nx_skill(n, 4);
        if (kind && kind < 16u) skill += nx_skill(n, 10);
        if (kind > 15u && kind < 0x70u) skill += nx_skill(n, 11);
        v += r8u(rec + 0x24u) + skill * 2;
    }
    v = nx_tired(c, v) & 0xffff;
    if (r16u(c + WOUNDS) & (slot ? 2u : 1u)) v >>= 1;
    return nx_clamp(0, v >> 1, 100);
}

/* 0603A9A0: how well a champion evades. */
s32 nx_quickness(u32 c)
{
    s32 v = (s32)(nx_random() & 7u) + r8u(c + 0x61u), top;
    v -= sdiv((v >> 1) * r32s(c + LOAD_NOW), nx_load_limit(c) & 0xffff);
    if (r8u(RESTING)) v >>= 1;
    top = 100 - (s32)(nx_random() & 7u);
    return nx_clamp((s32)(nx_random() & 7u) + 1, v >> 1, top);
}

/* 0603AA20: a throw tires and teaches. */
void nx_throw_learn(u32 n, u32 p, u32 speed, u32 harm)
{
    u32 rec = item((u32)r16s(p));
    s32 v = 8, h = 1;
    nx_use_stamina(n, nx_throw_cost(p));
    nx_wait_add(n, 4);
    if (!r8u(rec + 1u)) {
        v = 12;
        if (r8u(rec + 0x26u) < 13u) { h = r8u(rec + 0x25u); v += h >> 2; }
    }
    nx_learn(n, 10, v);
    if (speed) w32(speed, (u32)v);
    if (harm) w32(harm, (u32)h);
}

/* 0603AAB0: let an item fly. */
void nx_throw_item(u32 c, u32 p, s32 reach, s32 harm, u32 fall)
{
    u32 what = (u32)(r16s(p) << 8 | r16s(p + 2u) << 16) | (r8u(c + PLACE) & 1u ? 2u : 3u);
    if (reach >= 0xff) reach = 0xff;
    if (harm >= 0xff) harm = 0xff;
    nx_throw(what, r32(0x06064564u), r16s(r32(0x06064568u) + 16u), fall << 24 | (u32)reach << 8 | (u32)harm);
    w16(p, 0xffff);
}

/* 0603AB52: throw what a slot, or for -1 the pointer, holds. */
u32 nx_throw_from(u32 n, s32 slot)
{
    u32 c = nx_champion((s32)n), t = nx_push(12), hand = worn(c, 1), kept = 0;
    s32 v, h, skill, more;
    if (slot < 0) {
        if (r8u(HAND + 0x13u) != 1u) { nx_pop(12); return 0; }
        kept = r32(hand);
        w16(hand, r8u(HAND + 0x14u)); w16(hand + 2u, r16u(HAND + 0x16u));
        w32(t, r32(hand));
        v = nx_hit_power(n, 1);
        w32(hand, kept);
    } else {
        v = nx_hit_power(n, (u32)slot);
        nx_take_off(n, (u32)slot, t);
        if (r16s(t) < 0) { nx_pop(12); return 0; }
    }
    nx_throw_learn(n, t, t + 4u, t + 8u);
    v += r32s(t + 8u);
    skill = nx_skill(n, 10);
    more = (s32)(nx_random() & 15u) + (v >> 1) + skill;
    h = nx_clamp(40, skill * 8 + (s32)(nx_random() & 31u), 200);
    skill = 11 - skill;
    nx_throw_item(c, t, v + more, h, (u32)(skill < 5 ? 5 : skill));
    nx_pop(12);
    return 1;
}

/* 0603AC9C: the leader throws what the pointer holds. */
u32 nx_throw_hand(void)
{
    nx_throw_from(r32(PARTY + 12u), -1);
    nx_cursor_set(HAND, 0);
    nx_combo_start(r32(PARTY + 12u));
    return 1;
}

/* 0603AD2C, 0603AE22: is the spell of a scroll known; learn it. */
u32 nx_scroll(s32 number, u32 learn)
{
    u32 i, s, k, known;
    if (number < 0 || r8u(item((u32)number) + 1u) != 4u) return 0;
    for (i = 0, s = r32(0x06079b48u); i < 25u; i++, s += 0x1cu) {
        if (r8u(s + 10u) - 1 != number) continue;
        k = r8u(s + 11u) & 0x7fu;
        if (k > (r8u(s + 11u) & 0x80u ? 9u : 14u)) nx_failed();
        known = PARTY + (r8u(s + 11u) & 0x80u ? 0x48u : 0x52u) + k;
        if (!learn) return r8u(known) != 0;
        w8(known, 1);
        return 1;
    }
    return 0;
}
u32 nx_scroll_known(s32 number) { return nx_scroll(number, 0); }

/* ---- champions of the hall ---- */

/* 0603AF10: the things a champion of the hall owns go to the stock. */
void nx_hall_items(u32 n)
{
    u32 c = (u32)sx(n * SIZE) + CHAMPIONS, p = nx_pack_part(0x504c5244u, 0, 1), i;
    if (!p) nx_failed();
    p += (u32)(r8s(c + FACE) * 0x40) + 0x34u;
    for (i = 0; i < 3u; i++) if (r16s(p + i * 4u) != -1) nx_stock_add(p + i * 4u);
}

/* 0603AF94: a free place in the party. */
u32 nx_free_place(void)
{
    u32 used = 0, i;
    for (i = 0; i < r16u(PARTY); i++) used |= 1u << (r8u(CHAMPIONS + i * SIZE + PLACE) & 31u);
    for (i = 0; i < 4u; i++) if (!(used & 1u << i)) return i;
    return 0;
}

/* 060355C4: load the portrait of a champion. */
void nx_portrait_load(u32 n)
{
    u32 c = nx_champion((s32)n), p, from, to, raw = 0, i;
    if (!r32(FACES)) {
        u32 name = 0x06048824u;
        p = nx_low_take(nx_file_size(name));
        w32(FACES, p);
        if (r32s(nx_file_load(name, p)) < 0) nx_failed();
    }
    p = r32(FACES);
    if (r16s(p + 8u) <= r8s(c + FACE)) nx_failed();
    if (!r32(0x06079af8u)) nx_failed();
    from = p + r16u(p + r32(p + 12u) + (u32)(r8s(c + FACE) * 2));
    nx_layer_colours(1, from, n * 0x40u + 0x200u, 0x40);
    from += 0x80u;
    to = n * 0xc40u + r32(0x06079af8u);
    if (r32(from) == 0x50525333u) { raw = nx_high_take(0xc40); nx_extract(from, raw); from = raw; }
    for (i = 0; i < 0xc40u; i++) w8(to + i, r8u(from + i) | n << 6);
    if (raw) nx_high_give(raw);
}

/* 0603B014: make a champion from the hall's record. */
void nx_hall_champion(u32 n, u32 which)
{
    u32 c = (u32)sx(n * SIZE) + CHAMPIONS, p = nx_pack_part(0x504c5244u, 0, 1), i, k, t;
    if (which > 19u || !p) nx_failed();
    p += which * 0x40u;
    nx_fill(c, 0, SIZE);
    nx_fill(c + NAME, 0x80, 5);
    for (i = 0; r8u(p + i); i++) w8(c + NAME + i, r8u(p + i));
    w8(c + NAME + 5u, 0);
    for (i = 0; i < 3u; i++) { u32 v = (u32)r16s(p + 6u + i * 2u); w32(c + i * 8u, v); w32(c + i * 8u + 4u, v); }
    w8(c + VOICE, r8u(p + 0x17u)); w8(c + FACE, which);
    nx_portrait_load(n);
    for (i = 0; i < 7u; i++) {
        u32 a = c + ABILITY + i * 3u, v = r8u(p + 12u + i);
        w8(a, v); w8(a + 1u, v); w8(a + 2u, 30);
    }
    for (i = 0; i < 4u; i++) {
        s32 v = r8u(p + 0x13u + i);
        if (!v) continue;
        v = (s32)(1u << (v - 1)) * 500;
        w32(c + SKILLS + i * 8u + 4u, (u32)v);
        for (k = 0; k < 4u; k++) w32(c + SKILLS + (i * 4u + 4u + k) * 8u + 4u, (u32)(v / 4));
    }
    t = nx_push(4);
    for (i = 0; i < 7u; i++) {
        w16(worn(c, i), 0xffff);
        w32(t, r32(p + 0x18u + i * 4u));
        if (r16s(t) != -1) nx_put_on(n, t, i);
    }
    nx_pop(4);
    w32(c + REDRAW, NX_NONE);
    nx_fill(c + 0x3eu, 0x80, 5); nx_fill(c + 0x12cu, 0x80, 5);
    w16(c + FOOD, (nx_random() & 0xffu) + 1500u);
    w16(c + WATER, (nx_random() & 0xffu) + 1500u);
    w8(c + PLACE, nx_free_place());
    w32(c + 0x138u, n);
}

/* 06035166: an empty party, or the makers' test party with every item. */
void nx_party_init(u32 test)
{
    u32 i, p;
    w16(0x0608098eu, 0); w32(0x06080958u, 0); w32(0x0608095cu, 0); w32(0x06080994u, 0); w32(0x06080998u, 0);
    p = nx_pack_part(0x44594e41u, 0, 0);
    w32(COMBOS, p);
    if (!p) nx_failed();
    for (i = 0; i < 2u; i++) { p = nx_pack_part(0x43524554u, i, 1); w32(0x06080984u + i * 4u, p); if (!p) nx_failed(); }
    nx_spells_init();
    nx_later_clear();
    w32(0x0604b8ecu, 0); w32(0x0604b8f0u, 0);
    nx_random_reset();
    nx_fill(PARTY, 0, 0x8c8);
    w8(PARTY + 0x30u, 0xff);
    nx_fill(PARTY + 0x34u, 0x80, 5);
    w16(PARTY + 0x62u, r8u(0x06082cfeu) != 0);
    for (i = 0; i < 0x200u; i++) { w16(STOCK + i * 4u, 0xffff); w16(STOCK + i * 4u + 2u, 0); }
    nx_fill(CHAMPIONS, 0, 4u * SIZE);
    p = r32(ITEMS) + 0x807u;
    w8(p, r8u(p) & 0x7fu);
    if (test) {
        static const uint8_t who[4] = {4, 5, 7, 11}, more[][2] = { {0x3b, 10}, {0x38, 10}, {0x39, 10}, {0x3d, 1},
            {0x3e, 1}, {0x3f, 1}, {0x46, 1}, {0x34, 1}, {0x29, 1} };
        u32 k, n = 0;
        for (i = 0; i < 4u; i++) nx_hall_champion(i, who[i]);
        w16(PARTY, 4);
        while (r16s(STOCK + n * 4u) != -1) n++;
        w32(STOCK + n++ * 4u, 0x00be0000u);
        w32(STOCK + n++ * 4u, 0x00c00000u);
        for (i = 0; i < 0xf3u; i++, n++) {
            if (!r8u(item(i) + 8u)) continue;
            w32(STOCK + n * 4u, i << 16 | (i == 0x17u || i == 0x1bu || i == 0x9eu ? 3u : i == 0x42u ? 15u : 0));
            if (n >= 0x200u) nx_failed();
        }
        for (i = 0; i < sizeof more / sizeof more[0]; i++)
            for (k = 0; k < more[i][1]; k++) w32(STOCK + n++ * 4u, (u32)more[i][0] << 16);
    }
    for (i = 0; i < 24u; i++) w32(PARTY + 0x866u + i * 4u, 0xffff0000u);
    w32(JOINING, 0);
    nx_weigh();
    nx_light_from_items();
}

/* 0603515C */
void nx_party_boot(void) { w32(FACES, 0); nx_party_init(1); }

/* 06037A14: health of a champion, -1 for nobody. */
s32 nx_champion_health(s32 n) { u32 c = nx_champion(n); return r32(c) ? r32s(c + 4u) : -1; }

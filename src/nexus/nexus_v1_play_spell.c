/* Spells, and what champions do in a fight (yam/spell.c, yam/plretc.c). */

#include "nexus_v1_play_internal.h"

enum { CHAMPIONS = 0x0607fba0, SIZE = 0x13c, PARTY = 0x06080090, STOCK = 0x060800f4, ITEMS = 0x06064610,
       ACTIONS = 0x0607fb9c, SPELLS = 0x06079b48, FAILED = 0x06079af0, WHERE = 0x06064564, WHO = 0x06064568,
       DEPTH = 0x06064570, LIGHTS = 0x06046afc,
       HP = 0, HP_MAX = 4, MANA = 16, MANA_MAX = 20, PLACE = 29, WORDS = 61, LETTERS = 62, REDRAW = 84, WORN = 0x110,
       WEAPON = 0x114, COMBO = 53, COMBO_TIME = 54, LAST = 0x12c };

static void redraw(u32 c, u32 bits) { w32(c + REDRAW, r32(c + REDRAW) | bits); }
static u32 low(s32 v) { return v < 0xff ? (u32)v : 0xffu; }

/* 0601AC24: go ahead from a place. */
void nx_ahead(u32 pos, s32 far, u32 angle)
{
    s32 s = fxmul(far, nx_sin((u32)sx(angle))), c = fxmul(far, nx_cos((u32)sx(angle)));
    add32(pos, (u32)s); add32(pos + 8u, (u32)c);
}

/* 0602C3B6: the spell that four letters make. */
u32 nx_spell_of(u32 letters)
{
    u32 i, word = 0, e = r32(SPELLS);
    if (r8u(letters + 1u) == 0x80u) return 0;
    for (i = 0; i < 4u; i++) word = word << 8 | r8u(letters + i);
    for (i = 0; i < 25u; i++, e += 0x1cu) if (r32(e) == ((word & 0xffffffu) | 0x80000000u)) return e;
    return 0;
}

static void forget_letters(u32 c)
{
    u32 i;
    for (i = 0; i < 5u; i++) { u32 v = r8u(c + LETTERS + i); w8(c + LAST + i, v); if (!v) break; }
    nx_fill(c + LETTERS, 0x80, 5);
    w8(c + WORDS, 0);
    nx_redraw_add(0x40);
}

/* 0602C438: it did not work: 1 no such spell, 0 not learnt, 10 no flask. */
void nx_spell_failed(u32 c, u32 why)
{
    nx_play_sound(9, NX_NONE, NX_NONE, 0x7f);
    forget_letters(c);
    w16(FAILED, 0x78);
    if (why == 1u) w16(FAILED + 2u, 0);
    else if (why == 0) w16(FAILED + 2u, 1);
    else if (why == 10u) w16(FAILED + 2u, 2);
}

/* 0602C4CA: an empty flask in the stock when that is open, else in a hand. */
u32 nx_flask(u32 c, u32 slot)
{
    s32 i;
    if (r32(0x0607985cu))
        for (i = 0; i < 0x200; i++) if (r16s(STOCK + (u32)i * 4u) == 10) { w32(slot, (u32)(-1 - i)); return STOCK + (u32)i * 4u; }
    for (i = 1; i >= 0; i--) if (r16s(c + WORN + (u32)i * 4u) == 10) { w32(slot, (u32)i); return c + WORN + (u32)i * 4u; }
    return 0;
}

/* 0602C564: part of the health that a spell heals. */
s32 nx_heal_part(s32 power)
{
    s32 v = (s32)(nx_random() & 15u) + power * 0x28;
    return sdiv(0x1ff - v, ((v + 1) / 8) + 0x20) >> 1;
}

static void healed(u32 c, s32 v)
{
    s32 hp = r32s(c + HP) + v;
    w32(c + HP, (u32)(hp > r32s(c + HP_MAX) ? r32s(c + HP_MAX) : hp));
    redraw(c, 0x1000);
}
static u32 spark(u32 kind, u32 x, u32 y)
{
    u32 t = nx_push(4), s;
    w16(t, x); w16(t + 2u, y);
    s = nx_spark(kind, t);
    nx_pop(4);
    return s;
}

/* 0602C5A4: a champion speaks a spell. */
u32 nx_cast(u32 n)
{
    u32 c = nx_champion((s32)n), e, exp, v;
    s32 power, need, skill, i, k, t;
    if ((s32)r16u(PARTY) <= (s32)n || !r32(c)) return 0;
    e = nx_spell_of(c + LETTERS);
    if (!e) { nx_spell_failed(c, 1); return 0; }
    power = sx(r8u(c + LETTERS) - 0xd9u);
    need = (s32)r8u(e + 4u) + power;
    exp = ((nx_random() & 7u) + (u32)(need * 16 + (power - 1) * r8u(e + 4u) * 8 + need * need)) & 0xffffu;
    skill = nx_skill(n, r8u(e + 5u));
    if (skill < need) {
        s32 tries = need - skill;
        u32 less = tries > 31 ? 0 : exp >> tries;
        while (tries--) {
            u32 r = nx_random() & 0x7fu, wise = r8u(c + 0x64u) + 15u;
            if ((wise < 0x73u ? wise : 0x73u) >= r) continue;
            nx_learn(n, (s32)r8u(e + 5u), (s32)less);
            nx_spell_failed(c, 0);
            return 0;
        }
    }
    if (r32(0x06079b4cu)) { nx_spell_failed(c, 0); return 0; }
    switch (r16u(e + 8u) & 15u) {
    case 1: {
        u32 slot = nx_push(4), s;
        v = nx_flask(c, slot);
        k = r32s(slot);
        nx_pop(4);
        if (!v) { nx_spell_failed(c, 10); return 3; }
        if (k < 0) {
            k = -1 - k;
            s = spark(r8u(e + 7u), r16u(0x06079878u) + 8u, r16u(0x0607987au) + 8u);
            w32(s + 20u, 0x0602d294u);
            w8(s + 16u, ((u32)(k >> 8) & 15u) | n << 4);
        } else {
            s = spark(r8u(e + 7u), (n << 6) + ((u32)k << 4) + 0x28u, 0x21);
            w32(s + 20u, 0x0602d226u);
            w8(s + 16u, n);
        }
        w8(s + 17u, (u32)k); w8(s + 18u, r8u(e + 6u) - 1u); w8(s + 19u, (nx_random() & 15u) + (u32)power * 40u);
        if (r32(s + 20u) == 0x0602d294u) nx_events_stop();
        break;
    }
    case 2:
        if (r8u(e + 6u) == 3u) skill <<= 1;
        nx_bolt(n, r8u(e + 6u), nx_clamp(0x15, (skill * 2 + 4) * (power + 2), 0xff), 0);
        break;
    case 3:
        t = (power + 1) * 4;
        switch (r8u(e + 6u)) {
        case 0: i = t / 2 - 1; k = (t - 8) * 0x200 + 0x2710; goto light;
        case 5: i = t / 4 + 1; k = (t - 3) * 0x80 + 0x7d0;
        light:
            add16(PARTY + 20u, (u32)r8s(LIGHTS + (u32)i));
            nx_play_sound(0x26, NX_NONE, NX_NONE, 0x7f);
            nx_later(1, (u32)-i, (u32)k * 8u >> 16 & 0x7fu, (u32)k * 8u & 0xffffu);
            nx_light_from_items();
            break;
        case 1:
            i = t / 4;
            add16(PARTY + 20u, 0u - (u32)r8s(LIGHTS + (u32)i));
            nx_later(1, (u32)i, 0, 0x310);
            nx_light_from_items();
            break;
        case 3: add8(PARTY + 30u, 1); nx_later(2, 0, 0, (u32)(power + 1) * 0x180u); nx_redraw_add(0x100000); break;
        case 4: nx_shield(c, 1, (u32)(t * t) + 100u, 0); break;
        case 8: nx_shield(c, 0, (u32)(t * t) + 100u, 0); break;
        case 9: healed(c, sdiv(r32s(c + HP_MAX), nx_heal_part(power))); spark(14, (n << 6) + 0x28u, (u32)-18); break;
        case 10:
            k = nx_heal_part(power) << 1;
            for (i = 0; i < (s32)r16u(PARTY); i++) {
                u32 o = nx_champion(i);
                if (!r32(o)) continue;
                v = (u32)sdiv(r32s(o + HP_MAX), k);
                healed(o, v ? (s32)v : 1);
                spark(14, (u32)i * 0x40u + 0x28u, (u32)-18);
            }
            break;
        default: break;
        }
        break;
    default: break;
    }
    forget_letters(c);
    nx_learn(n, (s32)r8u(e + 5u), (s32)exp);
    nx_wait_add(n, r16u(e + 8u) >> 4);
    nx_combo_start(n);
    return 1;
}

static u32 spell_word(u32 kind, u32 power, u32 harm, u32 wear)
{ return wear << 24 | power << 8 | harm | kind << 16; }

/* 0602CAD6: a spell leaves a champion. */
void nx_spell_leaves(u32 c, u32 kind, s32 power, s32 harm, s32 wear)
{
    u32 what, view = r32(WHERE), word, angle = (u32)r16s(r32(WHO) + 16u);
    if ((s32)kind > 10) nx_failed();
    what = (u32)r8s(kind + 0x0604b5e2u);
    word = spell_word(kind, low(power), low(harm), low(wear));
    if (what == 0x15u) nx_strike(0x15, view, (s32)angle, word);
    else nx_throw((r8u(c + PLACE) & 1u ? 0x82u : 0x83u) | what << 8 | word << 16, view, (s32)angle, word);
}

/* 0602CBE8: a champion pays for it. Those with much mana lose less on the way. */
u32 nx_bolt(u32 n, u32 kind, s32 power, s32 cost)
{
    u32 c = nx_champion((s32)n);
    s32 wear;
    if (r32s(c + MANA) < cost) return 0;
    add32(c + MANA, (u32)-cost);
    redraw(c, 0x1000);
    wear = r32s(c + MANA_MAX) / 8;
    wear = 10 - (wear > 8 ? 8 : wear);
    if (power < wear * 4) { power += 3; wear--; }
    nx_spell_leaves(c, kind, power, 0x5a, wear);
    return 1;
}

/* 0602CC80: a spell leaves a creature. */
u32 nx_spell_from(u32 creature, u32 kind, s32 power, s32 harm, s32 wear)
{
    u32 b = r32(creature + 84u), t = nx_push(12), pos = nx_push(20), what, word, r;
    s32 angle = r16s(b + 16u);
    if ((s32)kind > 10) nx_failed();
    what = (u32)r8s(kind + 0x0604b5e2u);
    word = spell_word(kind, low(power), low(harm), low(wear));
    nx_copy(t, creature + 64u, 12);
    nx_ahead(t, 0x5000, (u32)angle);
    nx_map_position(t, pos);
    w32(pos + 16u, r32(b + 0x38u) - r32(pos + 16u));
    r = what == 0x15u ? nx_strike(0x15, pos, angle, word) : nx_throw(what << 8 | word << 16 | 0x80u, pos, angle, word);
    nx_pop(20); nx_pop(12);
    return r;
}

/* 0602CDBC: a shield round the party, 0 against fire, 1 against blows. */
u32 nx_shield(u32 c, u32 kind, u32 power, u32 pays)
{
    u32 ok = 1, v, at = PARTY + (sx(kind) ? 26u : 24u), i;
    power &= 0xffffu;
    if (sx(pays)) {
        if (!r32(c + MANA)) return 0;
        if (r32s(c + MANA) < 4) { w32(c + MANA, 0); power >>= 1; ok = 0; }
        else add32(c + MANA, (u32)-4);
    }
    v = power >> 5;
    if (r16s(at) > 0x32) v >>= 2;
    add16(at, v);
    nx_later(sx(kind) ? 4 : 5, v, 0, (power << 3) & 0xffffu);
    nx_redraw_champions(0x1000);
    for (i = 0; (s32)i < (s32)r16u(PARTY); i++) nx_aura(i, sx(kind) ? 1 : 2);
    return ok;
}

/* 0602CE7A: harm of a spell {wear, kind, power, harm}; its poison and kind of harm. */
s32 nx_spell_harm(u32 spell, u32 poison, u32 how)
{
    s32 harm = (s32)(spell & 0xffu), power = (s32)(spell >> 8 & 0xffu), v, base;
    u32 kind = spell >> 16 & 0xffu;
    w32(poison, 0);
    w32(how, 3);
    if (kind == 10u) v = (s32)(nx_random() & 15u) + 10;
    else if (kind < 2u) { w32(how, 1); v = (s32)(nx_random() & 3u) + 2; if (kind == 1u) w32(how, 7); }
    else {
        w32(how, 5);
        if (kind == 5u) { w32(poison, (nx_random() & 3u) + 1u); w32(how, 0); return 1; }
        if (kind == 4u) { base = power / 4; if (base < 3) base = 3; w32(poison, (nx_random() & 1u) + (u32)base); return 1; }
        if (kind != 2u) return 0;
        v = (s32)(nx_random() & 15u) + 10;
    }
    v = ((v + power) >> 4) + 1;
    v += smod((s32)nx_random(), v / 2 + 1);
    v += (s32)nx_random4();
    base = harm / 8 + v - 0x20;
    return base < v >> 1 ? v >> 1 : base;
}

/* 0602CFBA: what fire and lightning do besides. */
s32 nx_spell_more(u32 creature, u32 kind, s32 v)
{
    s32 part;
    if (kind > 1u) return 0;
    part = sdiv(v, 4);
    v += part + smod((s32)nx_random(), part) + 1;
    if (creature) {
        u32 d = r32(creature + 80u);
        s32 resist = r16u(d + 18u) >> 4 & 15u;
        if (resist == 15) return 0;
        if (r16u(d + 22u) & 1u) v = sdiv(v, 4);
        v -= smod((s32)nx_random(), resist * 2 + 1);
    }
    return v < 1 ? 0 : v;
}

/* 0602D090: harm of a thrown item. */
s32 nx_thrown_harm(u32 item, u32 speed, u32 poison, u32 how)
{
    u32 rec = (u32)r16s(item) * 0x28u + r32(ITEMS);
    s32 v, base;
    w32(poison, 0);
    w32(how, 3);
    v = r8u(rec + 1u) ? (s32)nx_random4() : (s32)r8u(rec + 0x25u);
    v = ((v + (s32)((nx_item_weight(item) & 0xffffu) >> 1) + (s32)(speed >> 8 & 0xffu)) >> 4) + 1;
    v += smod((s32)nx_random(), (v >> 1) + 1);
    v += (s32)nx_random4();
    base = (s32)((speed & 0xffu) >> 3) + v - 0x20;
    return v >> 1 <= base ? base : v >> 1;
}

/* 0602D144: mana for a letter; what the hand holds may halve it. */
s32 nx_letter_cost(u32 c, u32 row, u32 letter)
{
    s32 v = r8s(letter + 0x06046ad8u + (u32)(int8_t)(row * 6u));
    if (row) v = r8s(r8u(c + LETTERS) - 0xdau + (r32(0x060800f0u) & 1u ? 0x06046af0u : 0x06046af6u)) * v / 8;
    if (r16s(c + WEAPON) == 0x34 && (v /= 2) == 0) v = 1;
    return v;
}

/* 0602D1EC: change mana; 0 when there is not enough. */
u32 nx_mana(u32 c, s32 v)
{
    if (r32(0x0604be1cu)) return 1;
    if (v < 0 && r32s(c + MANA) < -v) return 0;
    add32(c + MANA, (u32)v);
    redraw(c, 0x100);
    return 1;
}

/* 0602D226: a flask in a hand is full. */
void nx_flask_hand(u32 s)
{
    u32 n = r8u(s + 16u), slot = r8u(s + 17u), t = nx_push(4);
    nx_take_off(n, slot, t);
    if (r16s(t) == 10) { w16(t, r8u(s + 18u)); w8(t + 3u, r8u(s + 19u)); }
    nx_put_on(n, t, slot);
    nx_pop(4);
    redraw(nx_champion((s32)n), 0x100000);
    nx_weigh();
}

/* 0602D294: one in the stock. */
void nx_flask_stock(u32 s)
{
    u32 p = ((r8u(s + 16u) & 15u) << 8 | r8u(s + 17u)) * 4u + STOCK;
    w16(p, r8u(s + 18u));
    w8(p + 3u, r8u(s + 19u));
    nx_redraw_add(0x20);
    nx_weigh();
    nx_events_start();
}

/* ---- fighting ---- */

/* 0603BF44: the champion something from this angle meets. */
u32 nx_champion_facing(s32 angle)
{
    u32 q = (u32)(sx((u32)angle) + 0x2000) >> 14 & 3u, at, c, i, k = q & 1u ? 2 : 1;
    if (!(q & 1u)) at = nx_coin() + (q ? 2u : 0);
    else at = nx_coin() * 2u + (q == 1u ? 0 : 1u);
    for (i = 0; i < 2u; i++, at ^= 3u - k) {
        c = nx_champion_place(at);
        if (c && r32(c)) return c;
        c = nx_champion_place(at ^ k);
        if (c && r32(c)) return c;
    }
    return 0;
}

/* 0603C04C: turn the champion the way the party looks. */
void nx_champion_turn(u32 c)
{
    if (r16u(c + 42u) == r16u(r32(WHO) + 16u)) return;
    w16(c + 42u, r16u(r32(WHO) + 16u));
    redraw(c, 0x400);
}

/* 0603C076: describe a blow: skill 5 bits, strength 8, aim 8, who 2, marks 6. */
u32 nx_blow_make(u32 n, u32 c, u32 action, u32 r7, u32 s0, u32 skill, u32 out)
{
    u32 e = action * 10u + r32(ACTIONS);
    (void)r7; (void)s0;
    if ((r8u(c + PLACE) & 2u) && nx_champion_at(r8u(c + PLACE) & 1u) != -1) return 0;
    nx_set_bits(out, 30, 1, r16s(c + WEAPON) == 0x16 || action == 0x19u);
    nx_set_bits(out, 24, 2, n);
    nx_set_bits(out, 16, 8, r8u(e + 1u));
    nx_set_bits(out, 8, 8, r8u(e + 6u));
    nx_set_bits(out, 0, 5, skill);
    if (r16s(c + WEAPON) == 0x1a) w8(out + 3u, r8u(out + 3u) | 4u);
    return 1;
}

/* 0603C120: a blow falls on a creature. */
u32 nx_blow(u32 creature, u32 blow, u32 harm)
{
    u32 d = r32(creature + 80u), n = nx_bits(blow, 24, 2), c, marks = r8u(blow + 3u), dead;
    s32 aim = r8u(blow + 2u), strength = r8u(blow + 1u), skill = (s32)nx_bits(blow, 0, 5);
    s32 v = 1, w, base, weapon;
    if (r16u(creature + 12u) & 0x200u) goto strike;
    base = ((s32)r8u(DEPTH) + 1) * 2;
    c = nx_champion((s32)n);
    weapon = r16s(c + WEAPON);
    if ((r16u(d + 22u) & 1u) && !(marks & 2u)) goto miss;
    w = nx_quickness(c);
    if (sx((nx_random() & 0x1fu) + r8u(d + 14u) + (u32)base) - 16 >= w && nx_coin() && !nx_unlucky(c, (u32)(0x4b - aim))) goto miss;
    if ((marks & 8u) && (r8u(d + 24u) & 2u)) { v = r16s(creature + 14u); goto strike; }
    if (marks & 0x10u) w32(creature + 40u, r32(creature + 40u) | 0x100u);
    if (marks & 0x20u) w32(creature + 40u, r32(creature + 40u) | 0x200u);
    v = nx_hit_power(n, 1);
    if (v) {
        w = (v + smod((s32)nx_random(), (v >> 1) + 1)) * strength >> 5 & 0xffff;
        base += (s32)(nx_random() & 0x1fu) + r8u(d + 10u);
        if (weapon == 0x1f) base -= base >> 2; else if (weapon == 0x28) base -= base >> 3;
        v = base = (s32)(nx_random() & 0x1fu) + w - base;
    }
    if (v < 2) {
        v = (s32)nx_random4();
        if (v == -1) goto miss;
        v += 2;
        base += (s32)(nx_random() & 15u);
        if (base > 0 || nx_coin()) {
            v += (s32)nx_random4();
            if (!nx_random4()) {
                if ((s32)(nx_random() & 15u) + base < 0) base = 0; else base += (s32)(nx_random() & 15u);
                v += base;
            }
        }
    }
    w = smod((s32)nx_random(), v >> 1);
    w += (v >> 1) + (s32)nx_random4();
    v = (w + smod((s32)nx_random(), w)) >> 2;
    v += (s32)nx_random4() + 1;
    if (weapon == 0x16 && !(r16u(d + 22u) & 1u) && (v >>= 1) == 0) goto miss;
    if ((marks & 4u) && r8s(creature + 2u) > 0x16 && r8s(creature + 2u) < 0x1c) v *= 2;
    w = (s32)(nx_random() & 0x3fu);
    if (w < nx_skill(n, (u32)skill)) {
        v = v * 2 + 10;
        w32(creature + 40u, r32(creature + 40u) | 0x100u);
        w16(creature + 12u, r16u(creature + 12u) | 0x80u);
    }
strike:
    if (v) {
        s32 most = nx_creature_health(creature), hp = r16s(creature + 14u);
        nx_harm_bar(hp, v < hp ? v : hp, most);
    }
    dead = nx_creature_harm(creature, v);
    nx_learn(n, skill, (v * (s32)(r16u(d + 22u) >> 8 & 15u) >> 4) + 3);
    nx_use_stamina(n, (s32)nx_random4() + 4);
    goto end;
miss:
    v = 0; dead = 0;
    nx_use_stamina(n, (s32)nx_coin() + 2);
end:
    w32(harm, (u32)v);
    w8(blow + 3u, v ? r8u(blow + 3u) | 1u : r8u(blow + 3u) & 0xfeu);
    return dead;
}

/* 0603798E: the combination ends in its blow. */
void nx_combo_strike(u32 n)
{
    u32 c = nx_champion((s32)n), action;
    if (r8s(c + COMBO) <= 0) return;
    action = nx_attack(n, r8s(c + COMBO) - 1);
    if (r8s(c + COMBO) <= 0) return;
    w8(c + COMBO, 0); w16(c + COMBO_TIME, 0);
    if (action) nx_action(n, action, 0);
    redraw(c, 0x8000);
}

/* 0603C4B2: one of the 47 things a weapon can do. */
u32 nx_action(u32 n, u32 action, u32 again)
{
    u32 c = (u32)sx(n * SIZE) + CHAMPIONS, e = action * 10u + r32(ACTIONS), out, done = 1, loud = 1, opens = 0, kind = 0, k, marks = 0;
    s32 wait, tired, skill, exp, cost = 0, power = 0, v, left;
    if ((s32)r16u(PARTY) <= (s32)n || !r32(c)) return 0;
    wait = r8u(e); skill = r8u(e + 4u); exp = r8u(e + 5u);
    tired = (s32)(r8u(e + 2u) + nx_coin());
    if ((skill > 15 && skill < 20) || skill == 3) { v = nx_skill(n, (u32)skill); cost = 7 - (v < 7 ? v : 6); }
    switch (action) {
    case 0: case 3: case 0x18: goto end;
    case 2: case 10: goto sound;
    case 4: power = 0xb4; kind = 1; goto bolt;
    case 6: power = 0x96; goto bolt;
    case 0x16: power = 0x96; kind = 2; goto bolt;
    case 0x2b: power = 0xfa; goto bolt;
    case 0x1f:
        power = (s32)(nx_random() & 0x7fu) + 100;
        v = smod((s32)nx_random(), 6);
        kind = v == 0 ? 4 : v == 1 ? 5 : v == 2 ? 2 : 0;
        goto bolt;
    case 7: case 0x14:
        if (!nx_shield(c, action == 0x14u, 0x118, 1)) { exp >>= 2; wait >>= 1; } else nx_use_charge(c);
        goto sound;
    case 8: if (!smod((s32)nx_random(), 4)) { add8(PARTY + 0x41u, 1); nx_later(10, 0, 0, 0x12c); } goto sound;
    case 0x1b: if (!smod((s32)nx_random(), 5)) { add8(PARTY + 0x41u, 1); nx_later(10, 0, 0, 0x4b0); } goto sound;
    case 0x12: if (!smod((s32)nx_random(), 20)) { add8(PARTY + 0x42u, 1); nx_later(11, 0, 0, 0x4b0); } goto sound;
    case 9: if (!smod((s32)nx_random(), 10)) marks = 0x20; break;
    case 0x23: if (!smod((s32)nx_random(), 20)) marks = 8; break;
    case 0x17: case 0x20: if (!smod((s32)nx_random(), action == 0x17u ? 4 : 7)) marks = 0x10; opens = 1; break;
    case 12: case 13: case 0x15: case 0x1a: case 0x28: case 0x2c: opens = 1; break;
    case 0x1d: case 0x1e: case 0x22:
        if (again) exp = 0;
        else if (!smod((s32)nx_random(), action == 0x1du ? 10 : action == 0x1eu ? 20 : 7)) nx_later(0x81, action, n, 15);
        break;
    case 15:
        v = r16s(c + WEAPON) == 0xc5 ? 0x1e : r16s(c + WEAPON) == 0xc6 ? 0x7d : 0x46;
        if (v == 0x46) nx_use_charge(c);
        else { k = nx_push(4); nx_take_off(n, 1, k); nx_pop(4); }
        w16(PARTY + 0x1cu, (u32)v * 0x3cu);
        loud = 0;
        goto end;
    case 0x10:
        left = sx(r32(c + HP_MAX) - r32(c + HP));
        if (left > 0 && r32(c + MANA)) {
            s32 heal = nx_skill(n, 13);
            if (heal >= 11) heal = 10;
            exp = 2;
            do {
                v = left < heal ? left : heal;
                add32(c + HP, (u32)v);
                exp += 2;
                add32(c + MANA, (u32)-2);
            } while (r32s(c + MANA) > 0 && (left = sx((u32)(left - v))) != 0);
            if (r32s(c + MANA) < 0) w32(c + MANA, 0);
            redraw(c, 0x400100);
            nx_redraw_add(0x10);
        }
        spark(14, n * 0x40u + 0x28u, (u32)-18);
        goto sound;
    case 0x11: case 0x24: case 0x25: case 0x26:
        k = action == 0x11u ? 1 : action - 0x22u;
        done = nx_shoot(n, r16s(c + WEAPON) == 0x3b ? k | 0x100u : k);
        if (!done) { loud = 0; exp = 0; }
        goto sound;
    case 0x13:
        for (k = 0; k < 4u; k++) {
            u32 o = CHAMPIONS + k * SIZE;
            if (!r32(o)) continue;
            w32(o + HP, r32(o + HP_MAX));
            spark(14, k * 0x40u + 0x28u, (u32)-18);
            redraw(o, 0x400100);
        }
        w16(c + WEAPON, 0x2b);
        goto sound;
    case 0x1c:
        nx_champion_turn(c);
        k = (u32)r16s(c + WEAPON);
        done = nx_throw_from(n, 1);
        if (done) { redraw(c, 0x100000); nx_later(8, k | 0x10000u, n, 0x1e); }
        goto sound;
    case 0x21:
        add16(PARTY + 20u, (u32)r8s(LIGHTS + 2u));
        nx_later(1, 0xfffffffeu, 0, 0x4e20);
        nx_use_charge(c);
        redraw(c, 0x100000);
        goto sound;
    case 0x27:
        add8(PARTY + 30u, 1);
        nx_later(2, 0, 0, 0x258);
        nx_effect((r8u(c + PLACE) & 1u) + r8u(e + 7u), 0, 0);
        goto sound;
    case 0x29:
        nx_consume(n, c + WEAPON);
        redraw(c, 0x100000);
        loud = 0;
        goto end;
    case 0x2e: nx_use_charge(c); done = 0; goto end;
    case 0x2f: done = 0; goto end;
    default: if (action > 0x2fu) goto end; break;
    }
    /* A blow. */
    out = nx_push(4);
    w32(out, marks);
    done = nx_blow_make(n, c, action, 0, 0, (u32)skill, out);
    if (!done) { wait = 0; exp = 0; loud = 0; }
    else if (r8u(e + 7u)) {
        nx_effect_ahead(r8u(e + 7u), opens, r8u(c + PLACE) & 1u, out);
        if (!(r8u(out + 3u) & 1u)) { exp >>= 1; wait >>= 1; }
    }
    nx_pop(4);
    goto end;
bolt:
    nx_champion_turn(c);
    if (r32s(c + MANA) < cost) {
        s32 mana = r32s(c + MANA);
        v = sdiv(mana * power, cost);
        power = v < 2 ? 2 : sx((u32)v);
        cost = mana;
    }
    done = nx_bolt(n, kind, power, cost) & 0xffffu;
    if (!done) exp >>= 1;
    nx_use_charge(c);
sound:
end:
    if (wait) nx_wait_add(n, (u32)wait);
    if (tired) nx_use_stamina(n, tired);
    if (exp) nx_learn(n, skill, exp);
    if (loud && r8s(e + 8u) > -1) nx_play_sound((u32)r8s(e + 8u), NX_NONE, 0, 0x7f);
    return done;
}

/* 0603CC02: something strikes the party from an angle: as nx_creature_hit. */
u32 nx_party_hit(s32 angle, u32 what, u32 by)
{
    u32 r = 0, t;
    if (what == 0) { u32 spell = r32(by + 36u); r = nx_party_spell(nx_champion_facing(angle), spell); }
    else if (what == 1u) {
        t = nx_push(4);
        w16(t, r8u(by + 2u)); w16(t + 2u, r16u(by + 12u));
        r = nx_party_thrown(nx_champion_facing(angle), t, r32(by + 36u));
        if (r16u(t) == 0xffffu) r |= 2u;
        nx_pop(4);
    } else if (what == 2u) r = nx_creature_touch(angle, by);
    else if (what == 3u) nx_hurt_all((((s32)(by & 7u) >> 1) + 1) * (((s32)r8u(DEPTH) + 1) / 4 + 1) * 2, by & 8u ? 12 : 11, 0);
    return r & 2u;
}

/* 0603CCF4: a spell strikes a champion, or all. */
u32 nx_party_spell(u32 c, u32 spell)
{
    u32 kind = spell >> 16 & 0xffu, t = nx_push(8), how, places = 12, i;
    s32 v, poison;
    v = nx_spell_harm(spell, t, t + 4u);
    v += nx_spell_more(0, kind, v);
    poison = r32s(t); how = r32(t + 4u);
    nx_pop(8);
    if (!v) return 0;
    if (kind == 4u) v += poison / 2;
    if (kind == 5u) { places = 0; v = poison; poison = 0; }
    if (kind != 10u && kind != 4u && kind != 2u) {
        for (i = 0; (s32)i < (s32)r16u(PARTY); i++)
            if (nx_hurt(i, v, places, (s32)how) && poison && nx_coin()) nx_poison(i, poison);
    } else if (nx_hurt(r32(c + 0x138u), v, places, (s32)how)) {
        if (poison && nx_coin()) nx_poison(r32(c + 0x138u), poison);
        if (kind == 10u) nx_whiten(0);
    }
    return 0;
}

/* 0603CE3A: a thrown item strikes one. */
u32 nx_party_thrown(u32 c, u32 item, u32 speed)
{
    u32 t, how;
    s32 v, poison;
    if (!c) return 0;
    t = nx_push(8);
    v = nx_thrown_harm(item, speed, t, t + 4u);
    poison = r32s(t); how = r32(t + 4u);
    nx_pop(8);
    if (v && nx_hurt(r32(c + 0x138u), v, 12, (s32)how) && poison && nx_coin()) nx_poison(r32(c + 0x138u), poison);
    return 0;
}

/* 0603CE9E: take the next one like it from the stock: place, number. */
void nx_refill(u32 n, u32 what)
{
    u32 c = nx_champion((s32)n), slot = what >> 16 & 0xffu, i, k, t;
    s32 number = (s32)(what & 0xffu);
    if (!r32(c) || r16s(c + slot * 4u + WORN) != -1) return;
    for (k = 0; k < 2u; k++) {
        for (i = 0; i < 0x200u; i++) if (r16s(STOCK + i * 4u) == number) {
            t = nx_push(4);
            nx_copy(t, STOCK + i * 4u, 4);
            nx_put_on(n, t, slot);
            nx_pop(4);
            w16(STOCK + i * 4u, 0xffff); w16(STOCK + i * 4u + 2u, 0);
            nx_weigh();
            return;
        }
        if (number == 0x38) number = 0x39; else if (number == 0x39) number = 0x38;
    }
}

/* 0603CF68: shoot, some times in a row. */
u32 nx_shoot(u32 n, u32 what)
{
    u32 times = what & 0xffu, how = what >> 8 & 0xffu, c = nx_champion((s32)n), w, a, t, aim;
    if (!r32(c)) return 0;
    w = (u32)r16s(c + WEAPON) * 0x28u + r32(ITEMS);
    if (!how) {
        a = (u32)r16s(c + WORN) * 0x28u + r32(ITEMS);
        if (r8u(a + 1u)) return 0;
        how = r8u(w + 0x26u);
        if (how > 15u && how < 0x20u) { if (r8u(a + 0x26u) != 10u) return 0; how -= 0x10u; }
        else if (how > 0x1fu && how < 0x30u) { if (r8u(a + 0x26u) != 11u) return 0; how -= 0x20u; }
        nx_champion_turn(c);
        t = nx_push(4);
        nx_take_off(n, 0, t);
        nx_later(8, (u32)r16s(t), n, 0x1e);
        aim = r8u(w + 0x27u) & 0x7fu;
        aim = ((u32)nx_skill(n, 11) + aim) * 2u;
        nx_throw_item(c, t, r8u(w + 0x25u) + r8u(a + 0x25u), (s32)aim, how);
        nx_pop(4);
        nx_play_sound(4, NX_NONE, 0, 0x7f);
        if (times - 1u) nx_later(9, times - 1u, n, 0x2a);
    } else if (r16s(c + WEAPON) == 0x3b) {
        nx_champion_turn(c);
        if (nx_throw_from(n, 1)) {
            redraw(c, 0x100000);
            nx_later(8, 0x1003b, n, 0x1e);
            if (times - 1u) nx_later(9, how << 8 | (times - 1u), n, 0x2a);
        }
    }
    redraw(c, 0x100000);
    return 1;
}

/* 0603D14A: has the weapon what it shoots. */
u32 nx_loaded(u32 c)
{
    s32 w = r16s(c + WEAPON), a = r16s(c + WORN);
    if (w == 0x3c) return a == 0x36;
    if (w > 0x3c && w < 0x40) return a == 0x38 || a == 0x39;
    return 1;
}

/* 0603D1AE: the champion furthest in a combination strikes. */
void nx_combo_best(void)
{
    u32 i, n = r32(PARTY + 12u), best = NX_NONE, c, e;
    s32 most = -1;
    for (i = 0; i < 4u; i++, n++) {
        n &= 3u;
        c = nx_champion((s32)n);
        if (!r32(c) || r8s(c + COMBO) <= most || r8s(c + COMBO) <= 0) continue;
        e = nx_attack(n, r8s(c + COMBO) - 1) * 10u + r32(ACTIONS);
        if (((r8u(e + 9u) & 1u) && nx_loaded(c)) || ((r8u(e + 9u) & 2u) && nx_front(c))) { most = r8s(c + COMBO); best = n; }
    }
    if (best != NX_NONE) nx_combo_strike(best);
}

/* 0603D26E: letters shown or not. */
void nx_letters_toggle(void) { w32(0x060800f0u, r32(0x060800f0u) ^ 2u); nx_redraw_add(4); }

/* 0602C33C: the table of spells. */
void nx_spells_init(void)
{
    u32 p = nx_pack_part(0x53504c4cu, 0, 0);
    w32(0x06079b48u, p);
    if (!p) nx_failed();
    w32(0x06079b4cu, 0);
}

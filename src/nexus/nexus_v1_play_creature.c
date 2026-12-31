/* Creatures: what they are made of, how they see, walk, strike, are hurt and
 * die (yam/cresub.c, yam/crenet.c, yam/creature.c). */

#include "nexus_v1_play_internal.h"

enum { CREATURES = 0x06080ce0, SIZE = 0x74, COUNT = 20, RETURNING = 0x060815f0, HERE = 0x06081690,
       PARTY = 0x06080090, CHAMPIONS = 0x0607fba0, ITEMS = 0x06064610, WHERE = 0x06064564, WHO = 0x06064568,
       DEPTH = 0x06064570, FROZEN = 0x060800ac, UNSEEN = 0x060800d2, SCARED = 0x060800d1, STILL = 0x060800ae,
       ITEM_USE = 0x0604aad3,
       /* creature */
       MASK = 0, KIND = 2, STRIKE = 3, NUMBER = 4, CLOSE = 5, LIVES = 6, SEES = 7, EVENT = 8, EVENT2 = 9, REST = 10,
       FLAGS = 12, HP = 14, STATE = 16, MOTION = 18, STEP = 20, WAITED = 22, TURN = 24, COUNTER = 26, OFF = 28,
       ANGLE = 30, TIMER = 32, STUN = 34, DISTANCE = 36, MARKS = 40, GONE = 44, TRIES = 48, SIDE = 50, PLACE = 52,
       HIT = 64, SPEED = 76, DEF = 80, BODY = 84, POSE = 88, CARRIES = 92, HOME = 108, REACH = 112 };

static u32 def(u32 c) { return r32(c + DEF); }
static u32 body(u32 c) { return r32(c + BODY); }
static u32 pose_flags(u32 c) { return r32(r32(c + POSE)); }
static void flag(u32 c, u32 on, u32 off) { w16(c + FLAGS, (r16u(c + FLAGS) & ~off) | on); }
static void mark(u32 c, u32 on, u32 off) { w32(c + MARKS, (r32(c + MARKS) & ~off) | on); }
static void walk(u32 c, u32 how, s32 speed, u32 ticks) { nx_body_request(body(c), how, (u32)speed, ticks); }
/* Does the body push against something: 1 to one side, 2 to the other. */
static u32 pushed(u32 c) { return r8u(body(c) + 12u) & 3u; }
static u32 creature(u32 n)
{
    if (n > 19u) nx_failed();
    return (u32)sx(n * SIZE) + CREATURES;
}

/* 0602EF74 */
u32 nx_creature(u32 n) { return creature(n); }

/* 0602F48A: drop an item, at once or later. The original loses the state of
 * an item that drops later: it packs the number twice. */
void nx_creature_drop(u32 at, s32 item, s32 state, s32 later)
{
    item &= 0xff; state &= 0xff;
    if (later && nx_later(13, nx_pack_bytes(r16u(at), r16u(at + 2u), (u32)item), r8u(at + 4u), (u32)later)) return;
    nx_drop_item(at, (u32)item, (u32)state, 2);
}

/* 0602F50A: drop what it carries and, unless bit 0 is set, what its kind
 * leaves. Bit 1: all at the same time. */
void nx_creature_drops(u32 c, u32 how, s32 later)
{
    u32 d = def(c), at = body(c) + 40u, i;
    if (later < 0) later = r16s(d + 0x5au);
    for (i = 0; i < 4u; i++) {
        u32 p = c + CARRIES + i * 4u;
        if (r16s(p) == -1) continue;
        nx_creature_drop(at, r16s(p), r16s(p + 2u), later);
        if (!(how & 2u)) later += (s32)(nx_random() & 15u) + 10;
        w16(p, 0xffff);
    }
    if ((how & 1u) || !r8s(d + 0x30u)) return;
    for (i = 0; i < 6u; i++) {
        if (smod((s32)nx_random(), 100) + 1 > r8s(d + 0x30u) || r8u(d + 0x32u + i) >= 0xf3u) continue;
        nx_creature_drop(at, r8s(d + 0x32u + i), 0, later);
        if (!(how & 2u)) later += (s32)(nx_random() & 15u) + 10;
    }
}

/* 0602F99C: may it go there: steps to the side and ahead. Point: size of a
 * step, place, what stops it, its number. */
u32 nx_creature_fits(s32 side, s32 ahead, s32 angle, u32 p)
{
    u32 t = nx_push(8), cell, who;
    s32 x, y;
    nx_turn(angle, side * 0x14000, ahead * r32s(p), t);
    x = sx((u32)fxdiv(r32s(p + 4u) - r32s(t), 0x14000) >> 16);
    y = sx((u32)fxdiv(r32s(p + 12u) + r32s(t + 4u), 0x14000) >> 16);
    nx_pop(8);
    if (x < 1 || y < 1) return 0;
    cell = nx_cell((u32)x, (u32)y);
    who = r8u((u32)(y * 0x40 + x) + HERE);
    if (!(r8u(p + 16u) & nx_bits(cell, 16, 5))) return 0;
    if (who && who != r8u(p + 17u)) return 0;
    return !(r8u(cell + 2u) & 4u);
}

/* 0602FA68: ways that are open: bits 0..2 beside it, 3..5 ahead, 6 behind. */
u32 nx_creature_ways(u32 c)
{
    u32 b = body(c), p = nx_push(20), ways = 0, bit = 1;
    s32 i, k;
    w8(p + 17u, r8u(c + NUMBER)); w8(p + 16u, r8u(c));
    w32(p, r32s(c + REACH) > 0xa000 ? r32(c + REACH) : 0xa000u);
    nx_scene_position(b + 40u, p + 4u);
    for (k = 0; k < 2; k++) for (i = -1; i < 2; i++, bit <<= 1) if (nx_creature_fits(i, k, r16s(b + 16u), p)) ways |= bit;
    if (pushed(c) == 3u) ways &= ~0x10u;
    if (nx_creature_fits(0, -1, r16s(b + 16u), p)) ways |= 0x40u;
    nx_pop(20);
    return ways;
}

/* 0602FB30: is the party in front of the body and near; angle and distance. */
u32 nx_creature_sees(u32 b, u32 angle, u32 distance)
{
    u32 t = nx_push(8), seen;
    nx_distance(b + 40u, r32(WHERE), t, t + 4u);
    if (angle) w16(angle, r16u(t + 4u));
    if (distance) w32(distance, r32(t));
    seen = ((r16u(t + 4u) - r16u(b + 16u) + 0xc000u) & 0xffffu) < 0x8000u && sx((u32)fxdiv(r32s(t), 0x14000) >> 16) < 6;
    nx_pop(8);
    return seen;
}

/* 0602FBA0: a giggler takes things from a champion. */
void nx_creature_steal(u32 c, u32 n)
{
    u32 who = nx_champion((s32)n), v, i, slot, any = 0;
    s32 chance = 100 - nx_quickness(who), item;
    v = nx_random();
    for (; sx((u32)chance) >= 1 && !nx_unlucky(who, (u32)chance); v = (v & 7u) + 1u, chance -= 20) {
        slot = r8u((v & 7u) + 0x0604b600u);
        item = r16s(slot * 4u + 0x110u + who);
        if (item < 0 || !(r8u(ITEM_USE + (u32)item) & 0x10u)) continue;
        for (i = 0; i < 4u && r16s(i * 4u + c + CARRIES) >= 0; i++) ;
        if (i == 4u) break;
        any = 1;
        nx_take_off(n, slot, i * 4u + c + CARRIES);
        mark(c, 0x40, 0);
    }
    if (nx_random() & 7u) { if (!any || !nx_coin()) return; }
    nx_creature_state(c, 4);
}

/* 0602FCF4: spoil the weapon that hit it. */
void nx_creature_rust(u32 c, u32 n)
{
    u32 who = nx_champion((s32)n), t;
    s32 chance = 100 - nx_quickness(who), item;
    (void)c;
    nx_random();
    if (sx((u32)chance) < 1 || nx_unlucky(who, (u32)chance)) return;
    item = r16s(who + 0x114u);
    if (item < 0 || !(r8u(ITEM_USE + (u32)item) & 0x20u) || r8u(r32(ITEMS) + (u32)item * 0x28u + 1u)) return;
    t = nx_push(4);
    nx_take_off(n, 1, t);
    w16(t, 0xcc);
    nx_put_on(n, t, 1);
    nx_pop(4);
    nx_play_sound(7, NX_NONE, NX_NONE, 0x7f);
}

/* 0602FD8C: take health; 1 when it dies of it. */
u32 nx_creature_harm(u32 c, s32 harm)
{
    if (harm < r16s(c + HP)) { if (harm > 0) add16(c + HP, 0u - (u32)harm); return 0; }
    nx_creature_drops(c, 0, -1);
    flag(c, 0x40, 0);
    nx_creature_return(c);
    if (r8u(c + EVENT)) { nx_level_event((u32)r8s(c + EVENT), 0); w8(c + EVENT, 0); }
    if (r16u(c + FLAGS) & 0x800u) nx_creature_script(c, 0);
    return 1;
}

/* 06030042: harm of a poison. */
s32 nx_creature_poison(u32 c, s32 v)
{
    s32 resist = r16u(def(c) + 18u) >> 8 & 15u;
    if (!v || resist == 15) return 0;
    return sdiv((v + (s32)nx_random4()) * 8, resist + 1);
}

/* 0602FE48: a spell strikes it. Only the spell against ghosts (2) hurts what
 * has no substance. */
u32 nx_creature_spell(u32 c, u32 spell, u32 harm)
{
    u32 kind = spell >> 16 & 0xffu, d = def(c), t;
    s32 v;
    if ((r16u(d + 22u) & 1u) != (kind == 2u)) return 0;
    if ((r8u(d + 24u) & 1u) && kind == 6u && nx_coin()) {
        u32 p = r32(c + POSE);
        flag(c, 0x200, 0);
        w32(p, r32(p) | 0x200u);
        nx_later(0x80, p, 0, 15);
        return 0;
    }
    t = nx_push(8);
    w32(t, 0);
    v = sdiv((s32)(nx_spell_harm(spell, t, t + 4u) << 6), (s32)r8u(d + 10u));
    v += (s32)nx_spell_more(c, kind, (u32)v);
    v += nx_creature_poison(c, r32s(t));
    nx_pop(8);
    if (harm) w32(harm, (u32)v);
    return v ? nx_creature_harm(c, v) : 0;
}

/* 0602FF58: a thrown item strikes it; some keep what does not kill them. */
u32 nx_creature_thrown(u32 c, u32 item, u32 speed, u32 harm)
{
    u32 d = def(c), rec = (u32)r16s(item) * 0x28u + r32(ITEMS), t, i;
    s32 v, poison;
    if (r16u(d + 22u) & 1u) return 0;
    t = nx_push(8);
    v = sdiv((s32)(nx_thrown_harm(item, speed, t, t + 4u) << 6), (s32)r8u(d + 10u));
    poison = r32s(t);
    nx_pop(8);
    if (r16u(c + FLAGS) & 0x200u) { v = 1; poison = 0; }
    w32(harm, (u32)v);
    if (!v) return 0;
    if (nx_creature_harm(c, v + nx_creature_poison(c, poison))) return 1;
    if ((r16u(d + 22u) & 8u) && !r8u(rec + 1u) && !(r16u(c + FLAGS) & 0x200u))
        for (i = 0; i < 4u; i++) if (r16s(c + CARRIES + i * 4u) == -1) {
            nx_copy(c + CARRIES + i * 4u, item, 4);
            w16(item, 0xffff); w16(item + 2u, 0);
            break;
        }
    return 0;
}

/* 0603009A: it strikes a champion; harm done. */
s32 nx_creature_strike(u32 c, u32 n)
{
    u32 who = nx_champion((s32)n), d = def(c), v, asleep, places;
    s32 level, a, b;
    if ((s32)n >= (s32)r16u(PARTY) || !r32(who)) return 0;
    asleep = r8u(PARTY + 0x31u);
    if (asleep) nx_rest_disturbed();
    level = ((s32)r8u(DEPTH) + 1) * 2;
    nx_learn(n, 7, r16u(d + 22u) >> 8 & 15);
    if (!asleep) {
        a = nx_quickness(who);
        if ((s32)(nx_random() & 0x1fu) + r8u(d + 14u) + level - 16 <= a && nx_random4()) return 0;
        if (nx_unlucky(who, 0x3c)) return 0;
    }
    places = nx_random();
    if (!(places & 0x70u)) places &= 1u;
    else {
        for (a = 0, v = r16u(d + 20u); (v & 15u) < (places & 15u); v >>= 4) a++;
        places = r32((u32)a * 4u + 0x0604b608u);
    }
    v = nx_random();
    a = (s32)(v & 15u) + r8u(d + 12u) + level - 2 * nx_skill(n, 7);
    if (a < 2) { if (nx_coin()) return 0; a = (s32)nx_random4() + 2; }
    b = smod((s32)nx_random(), a >> 1);
    b += (a >> 1) + (s32)nx_random4();
    a = smod((s32)nx_random(), b);
    b = ((b + a) >> 2) + (s32)nx_random4() + 1;
    if (nx_coin()) b -= smod((s32)nx_random(), (b >> 1) + 1) - 1;
    a = nx_hurt(n, b, places, r8s(d + 0x2cu + (u32)r8s(c + STRIKE)));
    if (!a) return 0;
    nx_play_sound((u32)r8s((u32)(r8s(nx_champion((s32)n) + 0x34u) * 4) + 0x0604b8c1u), NX_NONE, NX_NONE, 0x7f);
    if (r8u(d + 13u) && nx_coin()) nx_poison(n, (s32)nx_resist(who, 4, r8u(d + 13u)));
    return a;
}

/* 06030414: it casts or throws. */
u32 nx_creature_cast(u32 c)
{
    u32 d = def(c), at = body(c) + 40u, power;
    s32 a, b, spell = 0;
    if (r16s(body(c) + 6u) == -1) return 0;
    a = r8u(d + 12u);
    a += smod((s32)nx_random(), a);
    b = smod((s32)nx_random(), a);
    switch (r8u(c + KIND)) {
    case 3: spell = r8s(0x0604b618u + (nx_random() & 3u)); break;
    case 5: nx_party_freeze(0x78); nx_rockfall((u32)r16s(at), (u32)r16s(at + 2u)); break;
    case 6: case 0x19: break;
    case 0x10: spell = 10; break;
    case 0x12: case 0x13: spell = 4; break;
    case 0x17: nx_party_freeze(0xf0); return nx_rockfall((u32)r16s(at), (u32)r16s(at + 2u));
    case 0x1a: if (!nx_coin()) spell = 5; break;
    case 0x1c: case 0x1d: spell = r8s(0x0604b618u + (u32)smod((s32)nx_random(), 5)); break;
    default: return 0;
    }
    power = (u32)nx_clamp(0x14, a + b, 0xff);
    nx_spell_from(c, (u32)spell, power, r8u(d + 14u), 8);
    return 1;
}

/* 06030572: a part of it touches the party. */
u32 nx_creature_touch(s32 angle, u32 n)
{
    u32 c = creature((u32)(int8_t)n), d = def(c), who, k;
    s32 harm;
    if (r16u(c + FLAGS) & 0x100u) return 0;
    if (!(r16u(d + 22u) & 0x10u)) {
        who = nx_champion_facing((u32)sx((u32)angle));
        if (!who) return 0;
        who = r32(who + 0x138u);
    } else {
        who = nx_random4();
        for (k = 0; k < 4u && !r32((u32)sx(who * 0x13cu) + CHAMPIONS); k++) who = (who + 1u) & 3u;
        if (k == 4u) return 0;
    }
    if (r8s(d + 0x2cu + (u32)r8s(c + STRIKE)) == 8) { if (r8u(c + KIND) == 4u) nx_creature_steal(c, who); }
    else {
        harm = nx_creature_strike(c, who);
        flag(c, 0x100, 0);
        if (!harm) return 0;
        k = nx_champion((s32)who);
        if (r16s(k + 0x4au) < harm) { w16(k + 0x4au, (u32)harm); w16(k + 0x48u, (u32)angle); }
    }
    nx_whiten(0);
    return 0;
}

/* 060306C8: called with the place of a part that strikes. */
void nx_creature_part(u32 p, u32 node, u32 at)
{
    u32 c = r32(p + 0x258u), t;
    (void)node;
    nx_copy(c + HIT, at, 12);
    if (r8u(p + 31u)) return;
    t = nx_push(4);
    nx_distance(body(c) + 40u, r32(WHERE), 0, t);
    nx_creature_hit(NX_NONE, 1, r16s(t) - r16s(r32(WHO) + 16u), 2, r8u(c + NUMBER));
    nx_pop(4);
}

/* 06030722: a sound of its motion. */
void nx_creature_sound(u32 c, s32 n)
{
    s32 bank = n / 64, s = smod(n, 0x40);
    u32 at = body(c) + 40u;
    if (!r8u(DEPTH)) return;
    if (bank == 2) s += 0x40;
    else if (bank == 1) s += r8u(r8u(DEPTH) + def(c) + 0x49u) + 0x80;
    nx_play_sound((u32)s, (u32)r16s(at), (u32)r16s(at + 2u), 0x7f);
}

/* 060307A2: where to go: ahead, or turn to the side that is open. */
u32 nx_creature_turn(u32 c, u32 ways, u32 ahead)
{
    if (ahead && (ways & 0x10u)) return 0x100;
    if (!(ways & 4u)) return 0x202;
    if (ways & 1u) {
        u32 right = r16u(c + FLAGS) & 0x400u ? (u32)(r16s(c + ANGLE) < 0) : nx_random() & 1u;
        if (!right) return 0x202;
    }
    return 0x203;
}

/* 06030822: model of a kind. */
s32 nx_creature_model(u32 kind)
{
    s32 m = r8s(r32((r32(0x060800f0u) & 1u) * 4u + 0x06080984u) + kind * 0x60u + 15u);
    if (m < 0 || m > 0x1d) nx_failed();
    return m;
}

/* 06030864: some kinds come back after a while. */
void nx_creature_return(u32 c)
{
    u32 i, e;
    if (r8u(c + LIVES) == 1u) return;
    if (r8u(c + LIVES)) add8(c + LIVES, 0xff);
    for (i = 0, e = RETURNING; i < COUNT; i++, e += 8u) {
        if (r8s(e) >= 0) continue;
        w8(e, r8u(c + KIND));
        w8(e + 1u, r8u(c + LIVES) << 4 | (r8u(c) & 15u));
        w8(e + 2u, r8u(c + HOME + 1u)); w8(e + 3u, r8u(c + HOME + 3u)); w8(e + 4u, r8u(c + EVENT));
        w16(e + 6u, (u32)(smod((s32)nx_random(), 10) + 40) * 0x3cu);
        return;
    }
}

/* 06030904: make one from {kind, x, y, mask, lives, event, item, state}. */
u32 nx_creature_make(u32 p)
{
    u32 c;
    if (r32(0x06079e48u)) return r32(0x06079e48u);
    c = nx_creature_new(r8s(p), 0, (u32)r8s(p + 1u), (u32)r8s(p + 2u), (u32)r8s(p + 3u), (u32)r8s(p + 5u));
    if (!c) return 0;
    if (r16s(p + 6u) > -1) { w16(c + CARRIES, r16u(p + 6u)); w16(c + CARRIES + 2u, r16u(p + 8u)); }
    w8(c + LIVES, r8u(p + 4u));
    return 1;
}

/* 060309EC: the level's program leads it. */
void nx_creature_lead(u32 n, u32 event, u32 how)
{
    u32 c = creature(n);
    if (r16s(c + STATE) == 11) return;
    flag(c, 0x800, 0);
    if (how == 1u) { flag(c, 0x1000, 0); nx_creature_state(c, 9); }
    else flag(c, 0, 0x1000);
    w8(c + EVENT2, event);
}

/* 06030A58: all of them for some ticks; others come back. */
void nx_creatures_run(u32 ticks)
{
    u32 i, c, e;
    nx_fill(HERE, 0, 0x1000);
    for (i = 0, c = CREATURES; i < COUNT; i++, c += SIZE)
        if (r16s(c + FLAGS)) w8((u32)(r16s(body(c) + 40u) + r16s(body(c) + 42u) * 0x40) + HERE, i);
    for (i = 0, c = CREATURES; i < COUNT; i++, c += SIZE)
        if (r16s(c + FLAGS)) { nx_creature_run(c, ticks); if (r16u(c + FLAGS) & 1u) nx_pose_run(r32(c + POSE), (s32)ticks); }
    for (i = 0, c = CREATURES; i < COUNT && r16s(c + FLAGS); i++, c += SIZE) ;
    if (i == COUNT) return;
    for (i = 0, e = RETURNING; i < COUNT; i++, e += 8u) {
        s32 dx, dy;
        u32 t, ok;
        if (r8s(e) < 0) continue;
        if (r16s(e + 6u) >= 1) {
            if ((int16_t)add16(e + 6u, 0u - ticks) < 0) w16(e + 6u, 0);
            continue;
        }
        if (r8s((u32)(r8s(e + 3u) * 0x40 + r8s(e + 2u)) + HERE)) continue;
        dx = r8s(e + 2u) - r16s(r32(WHERE)); dy = r8s(e + 3u) - r16s(r32(WHERE) + 2u);
        if (dx * dx + dy * dy <= 0x23) continue;
        t = nx_push(12);
        w8(t, r8u(e)); w8(t + 1u, r8u(e + 2u)); w8(t + 2u, r8u(e + 3u)); w8(t + 3u, r8u(e + 1u) & 15u);
        w8(t + 4u, r8u(e + 1u) >> 4); w8(t + 5u, r8u(e + 4u)); w16(t + 6u, 0xffff);
        ok = nx_creature_make(t);
        nx_pop(12);
        if (!ok) return;
        w8(e, 0xff);
    }
}

/* 06030C34: a cloud or a blast touches creature n, or the party for -1. */
u32 nx_creature_blast(u32 n, u32 spell)
{
    u32 c;
    if (n == NX_NONE) return nx_party_spell(0, spell);
    c = creature(n);
    if (r16u(c + FLAGS) & 0x40u) return 0;
    if (!nx_creature_spell(c, spell, 0)) return 0;
    if (r8s(def(c) + 0x43u) > -1) nx_creature_motion(c, 11);
    if (r16s(c + STATE) != 9) nx_creature_state(c, 8);
    if (r16u(c + FLAGS) & 0x800u) { nx_creature_script(c, 0); if (r16s(c + STATE) != 9) nx_creature_state(c, 8); }
    return 1;
}

/* 06030D02: something strikes creature n, or the party for -1, from an
 * angle: 0 a spell, 1 an item, 2 a weapon, 3 a fall. */
u32 nx_creature_hit(u32 n, u32 on, s32 angle, u32 what, u32 by)
{
    u32 c, d, done = 0, dead, t;
    s32 harm = 0;
    if (!(on & 0xffu)) return 0;
    angle = sx((u32)angle);
    if (n == NX_NONE) return nx_party_hit((u32)angle, what, by);
    c = creature(n);
    mark(c, 0, 0x300);
    if (r16u(c + FLAGS) & 0x1000u) { nx_creature_script(c, 1); return 0; }
    if (!r16u(c + FLAGS) || (r16u(c + FLAGS) & 0x40u)) return 0;
    d = def(c);
    t = nx_push(8);
    w32(t, 0);
    if (what == 0) {
        if ((r32(by + 36u) >> 16 & 0xffu) == 5u) { nx_pop(8); return 0; }
        done = nx_creature_spell(c, r32(by + 36u), t);
    } else if (what == 1u) {
        w16(t + 4u, r8u(by + 2u)); w16(t + 6u, r16u(by + 12u));
        done = nx_creature_thrown(c, t + 4u, r32(by + 36u), t);
        if (r16u(t + 4u) == 0xffffu) done |= 2u;
    } else if (what == 2u) {
        u32 who = nx_bits(by, 24, 2);
        done = nx_blow(c, by, t);
        if (!done && r16s(c + MOTION) == 14 && r8u(c + KIND) == 12u && (r32(c + MARKS) & 4u)) nx_creature_rust(c, who);
    } else if (what == 3u && !(r16u(d + 22u) & 1u)) {
        w32(t, (((by & 7u) >> 1) + 1u) * (u32)(((s32)r8u(DEPTH) + 1) / 4 + 1) * 2u);
        done = nx_creature_harm(c, r32s(t));
    }
    harm = r32s(t);
    nx_pop(8);
    dead = done & 1u;
    if (r16u(FROZEN) && (r8u(d + 24u) & 2u)) {
        if (!dead) return done;
        w32(r32(c + POSE), pose_flags(c) & ~0x201u);
        nx_creature_motion(c, 11);
        nx_creature_state(c, 8);
        return done;
    }
    if (!harm) {
        if (r8s(d + 0x40u) > -1 && what == 2u && nx_coin() && r32s(c + DISTANCE) < r32s(d + 36u) + r32s(c + REACH) && (r32(c + MARKS) & 4u))
            nx_creature_motion(c, 8);
        else {
            if (r8s(d + 0x3fu) < 0) return done;
            nx_creature_motion(c, 7);
        }
        w16(r32(r32(c + POSE) + 44u), 8);
        flag(c, 0x2020, 0);
        nx_creature_state(c, 7);
        return done;
    }
    if ((r32(c + MARKS) & 0x200u) && (r8u(d + 24u) & 8u)) { add16(c + STUN, 0xf0); mark(c, 0x400, 0); }
    if (r8u(d + 24u) & 0x80u) flag(c, 0x2020, 0);
    else {
        if (!(r16u(c + FLAGS) & 0x20u)) {
            if ((r16u(c + FLAGS) & 0x10u) && !dead) return done;
            flag(c, 0x2020, 0);
            nx_creature_motion(c, angle + 0x4000 < 1 ? 10 : (r32(c + MARKS) & 0x100u) && r8s(d + 0x44u) >= 0 ? 12 : 9);
        }
        nx_creature_state(c, 7);
    }
    if (dead && (r8u(d + 24u) & 0x80u)) { nx_creature_motion(c, 11); nx_creature_state(c, 8); return 1; }
    return done;
}

/* 0603107A: a door comes down on it; 1 when it does not care. */
u32 nx_creature_crushed(u32 n)
{
    u32 c = creature(n);
    if (r16u(def(c) + 22u) & 2u) return 1;
    nx_creature_motion(c, 0);
    nx_creature_drops(c, 0, -1);
    nx_creature_return(c);
    return 0;
}

/* 0603110C: what to remember of the creatures of a level. */
u32 nx_creatures_keep(u32 to)
{
    u32 p = to + 4u, e, c, i, k, n = 0;
    if (r32(0x06079e4cu)) return 0;
    for (e = RETURNING; e < RETURNING + COUNT * 8u; e += 8u) if (r8s(e) >= 0) {
        nx_copy(p, e, 6);
        w8(p, r8u(p) | 0x80u); w8(p + 5u, (u32)r16s(e + 6u) >> 4);
        n++; p += 6u;
    }
    w8(to + 1u, n);
    p = nx_round4(p);
    for (n = 0, i = 0, c = CREATURES; i < COUNT; i++, c += SIZE) {
        if (r8u(c + KIND) == 0x20u || !(r16u(c + FLAGS) & 1u) || (r16u(c + FLAGS) & 0x40u)) continue;
        w8(p, (r8u(c) & 15u) | (r16u(c + FLAGS) & 0x200u ? 0x80u : 0));
        w8(p + 1u, r8u(c + KIND));
        w16(p + 6u, r16u(c + HP));
        for (k = 0; k < 8u; k++) w8(p + 8u + k, r8u(c + CARRIES + 1u + k * 2u));
        w8(p + 2u, r8u(c + LIVES)); w8(p + 3u, r8u(c + HOME + 1u)); w8(p + 4u, r8u(c + HOME + 3u)); w8(p + 5u, r8u(c + EVENT));
        w16(p + 16u, r16u(body(c) + 16u));
        nx_copy(p + 20u, body(c) + 40u, 20);
        n++; p += 0x28u;
    }
    w8(to, n); w8(to + 2u, 0); w8(to + 3u, 4);
    return nx_round4(p - to);
}

/* 060312CC: put them back. */
void nx_creatures_restore(u32 from)
{
    u32 p = from + r8u(from + 3u), i, k, n, c, e;
    nx_creatures_clear();
    n = r8u(from + 1u);
    for (i = 0; i < n; i++) {
        e = RETURNING + i * 8u;
        nx_copy(e, p, 6);
        if (!(r8u(p) & 0x80u)) { w16(e + 6u, 0); p += 5u; }
        else { w8(e, r8u(e) & 0x7fu); w16(e + 6u, r8u(p + 5u) << 4); p += 6u; }
    }
    p = nx_round4(p);
    for (n = r8u(from); n; n--, p += 0x28u) {
        c = nx_creature_new(r8s(p + 1u), p + 20u, 0, 0, r8u(p) & 15u, 0);
        if (!c) { nx_failed(); return; }
        w16(c + HP, r16u(p + 6u));
        w16(body(c) + 16u, r16u(p + 16u));
        w8(c + LIVES, r8u(p + 2u)); w16(c + HOME, (u32)r8s(p + 3u)); w16(c + HOME + 2u, (u32)r8s(p + 4u)); w8(c + EVENT, r8u(p + 5u));
        for (k = 0; k < 4u; k++) if (r8u(p + 8u + k * 2u) != 0xffu) {
            w16(c + CARRIES + k * 4u, r8u(p + 8u + k * 2u));
            w16(c + CARRIES + k * 4u + 2u, r8u(p + 9u + k * 2u));
        }
        if (r8u(p) & 0x80u) {
            flag(c, 0x200, 0);
            w32(r32(c + POSE), pose_flags(c) | 0x200u);
            nx_later(0x80, r32(c + POSE), 0, 1);
        }
    }
}

/* 06031524, 0603156C */
u32 nx_creature_parts(u32 n) { u32 c = creature(n); if (!r16u(c + FLAGS)) nx_failed(); return r32(r32(c + POSE) + 4u); }
void nx_creature_remove(u32 n) { u32 c = creature(n); if (!r16u(c + FLAGS)) nx_failed(); nx_creature_free(c); }

/* 060315B4: ask the level's program what it does now: 0 it dies, 1 its
 * motion ends or it is struck, 2 its motion ended by itself. */
u32 nx_creature_script(u32 c, u32 why)
{
    u32 t = nx_push(16), state = 0;
    s32 v;
    w32(t, (u32)r8s(c + NUMBER)); w32(t + 4u, why); w32(t + 8u, r32(r32(c + POSE) + 8u)); w32(t + 12u, body(c));
    v = (s32)nx_level_event((u32)r8s(c + EVENT2), t);
    nx_pop(16);
    if (v > -1) { nx_pose_motion(r32(c + POSE), (u32)v, 15); return 1; }
    if (v == -5) {
        if (r16s(c + STATE) == 11) return 1;
        nx_creature_drops(c, 1, 0x3c);
        w8(body(c) + 3u, r8u(body(c) + 3u) | 0x20u);
        state = 11;
    } else if (v == -4) flag(c, 0, 0x1000);
    else if (v == -3) { flag(c, 0x1000, 0); state = 9; }
    else if (v == -2) flag(c, 0, 0x1800);
    else return 0;
    nx_creature_state(c, state);
    return 1;
}

/* 0603D29C */
void nx_creatures_clear(void)
{
    u32 e;
    w32(0x0604bc04u, 0);
    nx_fill(CREATURES, 0, 0x910);
    for (e = RETURNING; e < RETURNING + COUNT * 8u; e += 8u) w8(e, 0xff);
}

/* 0603D2D0 */
void nx_creatures_end(void) { }

/* 0603D2D4: health on this level. */
s32 nx_creature_health(u32 c) { return sx((u32)sdiv((s32)r8u(def(c) + 11u) * r8s(r8u(DEPTH) + 0x0604bc08u), 10)); }

/* 0603D300: a new creature at a position, or in the middle of a square. */
u32 nx_creature_new(s32 kind, u32 at, u32 x, u32 y, u32 mask, u32 event)
{
    u32 i, c, p, k, chain = 0, e, root, b;
    s32 height = 0, wide = 0;
    if (kind > 0x20) nx_failed();
    for (i = 0, c = CREATURES; r16s(c + FLAGS); c += SIZE) if (++i >= COUNT) return 0;
    nx_fill(c, 0, SIZE);
    for (k = 0; k < 4u; k++) w16(c + CARRIES + k * 4u, 0xffff);
    w32(c + DEF, r32((r32(0x060800f0u) & 1u) * 4u + 0x06080984u) + (u32)kind * 0x60u);
    w8(c + NUMBER, i);
    p = nx_pose_new(nx_model((u32)r8s(def(c) + 15u)), i);
    w32(c + POSE, p);
    if (!p) { nx_failed(); return 0; }
    w32(p + 0x254u, 0x060306c8u); w32(p + 0x258u, c);
    root = r32(p + 4u);
    k = r32(r32(root + 24u) + 24u);
    if (k) {
        wide = sx((u32)fxdiv(r32s(k + 12u), 0x400) >> 16);
        w32(c + REACH, r32(k + 12u));
        height = r32s(root + 16u) + r32s(k + 4u);
    }
    w32(p + 0x8cu, (u32)height);
    for (k = 0x0604bc18u; r8s(k) >= 0; k++) if (r8s(k) == kind) { chain = p + 0x88u + 0x18u; break; }
    if (r16s(p + 0x24u) > 1 && !chain) nx_failed();
    for (e = chain; e; e = r32(e + 20u)) { w32(e, 0); w32(e + 4u, 0); w32(e + 8u, 0); w32(e + 12u, 1); }
    b = nx_new_creature_body(i, at, x, y, 0, (u32)wide, 0x1e, (u32)height, chain);
    w32(c + BODY, b);
    w16(c + HOME, r16u(b + 40u)); w16(c + HOME + 2u, r16u(b + 42u));
    w8(c + KIND, (u32)kind);
    w16(c + HP, (u32)nx_creature_health(c));
    w32(c + SPEED, r32(def(c) + 28u)); w16(c + TURN, r16u(def(c) + 26u));
    w8(c, mask); w8(c + EVENT, event);
    w16(c + FLAGS, 3);
    if (kind == 0x14) nx_creature_state(c, 5);
    return c;
}

/* 0603D560 */
void nx_creature_free(u32 c)
{
    if (!r16s(c + FLAGS)) return;
    if (r8u(c + EVENT)) { nx_level_event((u32)r8s(c + EVENT), 0); w8(c + EVENT, 0); }
    nx_pose_free(r32(c + POSE));
    nx_fill(c, 0, SIZE);
}

static int still(u32 c) { return r8u(STILL) && (r8u(def(c) + 24u) & 2u); }
static int blind(u32 c) { return (r8u(def(c) + 24u) & 0x20u) && r8u(UNSEEN); }

/* 0603D5C8: one creature. */
void nx_creature_run(u32 c, u32 ticks)
{
    u32 p = r32(c + POSE);
    s32 state;
    if (!c || !r16s(c + FLAGS)) nx_failed();
    nx_scene_position(body(c) + 40u, c + PLACE);
    w32(c + PLACE + 4u, r32(body(c) + 0x38u));
    w8(c + SEES, nx_creature_sees(body(c), c + ANGLE, c + DISTANCE));
    w16(c + OFF, r16u(c + ANGLE) - r16u(body(c) + 16u));
    if (r32s(c + DISTANCE) < 0x3c000) w32(0x06082690u, 1);
    state = r16s(c + STATE);
    if ((r16u(c + FLAGS) & 0x800u) && (r32(p) & 0x18u) && state != 8 && state != 11) nx_creature_script(c, 2);
    if (r16u(c + FLAGS) & 0x200u) {
        if (!(r16u(c + FLAGS) & 0x40u)) return;
        nx_creature_motion(c, 11);
        w32(p, r32(p) | 0x200u);
        flag(c, 0, 0x200);
        nx_creature_state(c, 8);
        return;
    }
    state = r16s(c + STATE);
    if (r16u(FROZEN) && (r8u(def(c) + 24u) & 2u) && state != 8 && state != 11) { w32(p, r32(p) | 0x200u); return; }
    w32(p, r32(p) & ~0x200u);
    if (r16u(c + REST) && (int16_t)add16(c + REST, 0u - ticks) < 0) w16(c + REST, 0);
    switch (r16s(c + STATE)) {
    case 0: nx_creature_wander(c, ticks); break;
    case 1: nx_creature_chase(c, ticks); break;
    case 2: nx_creature_fight(c, ticks); break;
    case 3: nx_creature_circle(c, ticks); break;
    case 4: nx_creature_flee(c, ticks); break;
    case 5: nx_creature_wait(c, ticks); break;
    case 7: nx_creature_reel(c, ticks); break;
    case 8:
        if (!(r32(p) & 0x18u)) break;
        if ((r16u(c + FLAGS) & 0x800u) && nx_creature_script(c, 1)) return;
        w8(body(c) + 3u, r8u(body(c) + 3u) | 0x20u);
        nx_creature_state(c, 11);
        return;
    default: break;
    }
    if (r8u(p + 31u)) { w8(p + 31u, 0); nx_creature_cast(c); }
    w32(0x06082690u, 0);
}

/* 0603D7F0: what it does next. */
void nx_creature_state(u32 c, u32 state)
{
    if (r16s(c + STATE) == (s32)state) return;
    if (state == 1u && (blind(c) || still(c))) {
        if (!r16s(c + STATE)) return;
        state = 0;
    }
    w16(c + STATE, state);
    w16(c + COUNTER, 0);
    flag(c, 2, 0);
    w32(c + SPEED, r32(def(c) + 28u));
}

/* 0603D860: how it moves: stand 0, start 1, walk 2, run 3, ... die 11. */
void nx_creature_motion(u32 c, s32 motion)
{
    s32 m;
    motion = sx((u32)motion);
    if (motion != 11 && (pose_flags(c) & 0x200u)) return;
    w16(c + MOTION, (u32)motion);
    m = r8s((u32)motion + def(c) + 0x38u);
    if (m == -1) nx_failed();
    nx_pose_motion(r32(c + POSE), (u32)m, 15);
    w8(r32(c + POSE) + 31u, 0); w8(r32(c + POSE) + 32u, 0);
}

/* 0603D8BE: turn towards the party where there is room. */
void nx_creature_face(u32 c, u32 ways, u32 off, u32 ticks)
{
    off &= 0xffffu;
    if (off > 0x7800u && off < 0x8800u) return;
    if (off > 0x4000u && off < 0x8000u) { if ((ways & 0x24u) == 0x24u) walk(c, 0x201, r16s(c + TURN), ticks); }
    else if ((ways & 9u) == 9u) walk(c, 0x200, r16s(c + TURN), ticks);
}

static u32 step_speed(u32 c, u32 how)
{ return how & 0x200u ? how & 2u ? r32(def(c) + 40u) : (u32)r16s(c + TURN) : r32(c + SPEED); }

static int near_party(u32 c) { return r32s(c + DISTANCE) < r32s(def(c) + 36u) + r32s(c + REACH); }
static void unsprint(u32 c) { if ((pose_flags(c) & 0x18u) && r16s(c + MOTION) == 1) nx_creature_motion(c, 2); }
static s32 start_motion(u32 c) { return !r16s(c + MOTION) && r8s(def(c) + 0x39u) > -1 ? 1 : 2; }
static u32 hunt(u32 c) { return !(r16u(c + FLAGS) & 0x400u) && r8u(c + KIND) != 0x1bu ? 1 : 4; }

/* 0603D910: state 0, wander until it notices the party. */
void nx_creature_wander(u32 c, u32 ticks)
{
    u32 d = def(c), ways, how = 0;
    if ((r8u(d + 24u) & 0x40u) && r8u(SCARED)) { nx_creature_state(c, 4); return; }
    if (r16u(c + FLAGS) & 2u) {
        s32 m = r8u(d) ? start_motion(c) : 0;
        w32(c + GONE, 0);
        flag(c, 0, 2);
        if (m) nx_creature_motion(c, m);
        flag(c, 4, 0);
    }
    unsprint(c);
    if (!blind(c) && !still(c) && ((r16u(c + FLAGS) & 0x2000u) || r8u(d + 1u)) && (r8u(c + SEES) || near_party(c))) {
        nx_creature_state(c, hunt(c));
        return;
    }
    if (!r8u(d)) { if (r16s(c + MOTION)) nx_creature_motion(c, 0); return; }
    ways = nx_creature_ways(c);
    if (!(ways & 0x55u)) { if (r16s(c + MOTION)) nx_creature_motion(c, 0); return; }
    if (!r16s(c + MOTION)) nx_creature_motion(c, 2);
    if (!(r8u(body(c) + 3u) & 2u)) {
        if (!(ways & 0x10u)) how = nx_creature_turn(c, ways, 1);
        else {
            s32 far = sx(r32(c + GONE) >> 16) - 2;
            u32 b;
            how = 0x100;
            if (far > -1) {
                far >>= 4;
                if (far > 2) far = 3;
                if (!(r32((u32)far * 4u + 0x0604bc20u) & nx_random())) { how = nx_creature_turn(c, ways, 0); w32(c + GONE, 0); }
            }
            b = body(c) + 12u;
            if ((r8u(b) & 3u) == 2u) { w8(b, r8u(b) & 3u); walk(c, 0x200, r16s(c + TURN), ticks); }
            if ((r8u(b) & 3u) == 1u) { w8(b, r8u(b) & 3u); walk(c, 0x201, r16s(c + TURN), ticks); }
        }
    }
    if (how == 0x100u) {
        add16(c + WAITED, ticks);
        if (r32s(0x0604bc04u) < r16s(c + WAITED)) w32(0x0604bc04u, (u32)r16s(c + WAITED));
    } else w16(c + WAITED, 0);
    if (how) {
        walk(c, how, (s32)step_speed(c, how), ticks);
        if (how & 0x200u) w32(c + GONE, 0); else add32(c + GONE, r32(body(c) + 24u));
    }
    w16(c + STEP, how);
}

/* 0603DBFC: state 5, wait or be stunned. */
void nx_creature_wait(u32 c, u32 ticks)
{
    if (r16u(c + FLAGS) & 2u) {
        flag(c, 0, 2);
        nx_creature_motion(c, r8u(c + KIND) == 0x14u ? 0x11 : 0);
        flag(c, 4, 0);
    }
    if (!r16s(c + STUN)) {
        if (r8u(def(c) + 1u) && (r8u(c + SEES) || near_party(c))) nx_creature_state(c, hunt(c));
    } else if ((int16_t)add16(c + STUN, 0u - ticks) < 1) {
        w16(c + STUN, 0);
        mark(c, 0, 0x400);
        nx_creature_state(c, 1);
    }
}

/* 0603DCBC: state 1, go to the party. */
void nx_creature_chase(u32 c, u32 ticks)
{
    u32 d = def(c), b = body(c), t, ways, how = 0;
    s32 far, angle;
    if ((r8u(d + 24u) & 0x40u) && r8u(SCARED)) { nx_creature_state(c, 4); flag(c, 0x400, 0); return; }
    if (blind(c)) { nx_creature_state(c, 0); return; }
    if (r16u(c + FLAGS) & 2u) {
        s32 m = r8s(d + 0x3au) < 0 ? 0 : start_motion(c);
        flag(c, 0, 2);
        if (r8u(d + 1u) == 3u && (nx_coin() || r32s(c + DISTANCE) > 0x3c000)) { m = 3; w32(c + SPEED, r32(d + 32u)); }
        nx_creature_motion(c, m);
        flag(c, 4, 0);
    }
    unsprint(c);
    t = nx_push(8);
    nx_distance(b + 40u, r32(WHERE), t, t + 4u);
    far = r32s(t); angle = r16s(t + 4u);
    nx_pop(8);
    if (sx((u32)fxdiv(far, 0x14000) >> 16) > 5) { nx_creature_state(c, 0); return; }
    if (r8u(c + KIND) == 0x1cu && r16s(c + REST) && far < r8s(d + 3u) * 0x1400) {
        nx_creature_state(c, 4);
        w16(c + TIMER, (nx_random() & 0x1fu) + 0x3cu);
        return;
    }
    if (far < r32s(d + 36u) / 2 + r32s(c + REACH) && !r16s(c + REST)) { w8(c + CLOSE, 1); nx_creature_state(c, 2); return; }
    if (r8u(d + 6u) && !r16s(c + REST) && !(((1u << r8u(d + 17u)) - 1u) & nx_random()) && far < r8s(d + 3u) * 0x1400) {
        w8(c + CLOSE, 0); nx_creature_state(c, 2);
        return;
    }
    if (r8s(d + 0x3au) == -1) return;
    ways = nx_creature_ways(c);
    if (!(ways & 0x55u)) {
        nx_creature_face(c, ways | 5u, r16u(c + OFF), ticks);
        if (r16s(c + MOTION)) nx_creature_motion(c, 0);
        w16(c + STEP, 0);
        return;
    }
    if (!r16s(c + MOTION)) nx_creature_motion(c, 2);
    if (!(r8u(b + 3u) & 2u)) {
        if (!(ways & 0x10u)) {
            if (r32(c + MARKS) & 1u) { walk(c, (u32)r16s(c + STEP), r16s(c + TURN), ticks); return; }
            how = !(ways & 4u) ? 0x202 : !(ways & 1u) || (nx_random() & 1u) ? 0x203 : 0x202;
        } else {
            u32 push;
            mark(c, 0, 1);
            angle -= r16s(b + 16u);
            walk(c, 0x100, r32s(c + SPEED), ticks);
            push = pushed(c);
            if (push == 2u || push == 1u) { w8(b + 12u, push); walk(c, push == 2u ? 0x101 : 0x103, 0x8000, ticks); }
            else nx_creature_face(c, ways, (u32)angle, ticks);
        }
    }
    if (how) walk(c, how, (s32)step_speed(c, how), ticks);
    w16(c + STEP, how);
}

/* 0603DFEC: state 4, away from the party. */
void nx_creature_flee(u32 c, u32 ticks)
{
    u32 d = def(c), b = body(c), ways, how = 0;
    s32 off;
    if (r16u(c + FLAGS) & 2u) {
        flag(c, 0, 2);
        mark(c, 0, 0x20);
        nx_creature_motion(c, start_motion(c));
        flag(c, 4, 0);
    }
    unsprint(c);
    if (sx((u32)fxdiv(r32s(c + DISTANCE), 0x14000) >> 16) > 5) { nx_creature_state(c, 0); return; }
    if (r16s(c + TIMER)) {
        if ((int16_t)add16(c + TIMER, 0u - ticks) < 1) { w16(c + TIMER, 0); nx_creature_state(c, 1); return; }
        if (!r16s(c + REST) && near_party(c)) nx_creature_state(c, 1);
    }
    if (!r16s(c + COUNTER)) {
        if (nx_abs(r16s(c + OFF)) >= 0x800) {
            if (r16s(c + MOTION) != 2) nx_creature_motion(c, 2);
            walk(c, r16u(c + OFF) > 0x8000u ? 0x201 : 0x200, r16s(c + TURN), ticks);
            return;
        }
        add16(c + COUNTER, 1);
        if (r8s(d + 0x3bu) > -1) { nx_creature_motion(c, 3); w32(c + SPEED, r32(d + 32u)); }
    }
    if (r8u(c + KIND) == 4u && !(r32(c + MARKS) & 0x20u)) {
        if (r16s(c + COUNTER) == 1) {
            if (pose_flags(c) & 0x18u) { nx_creature_motion(c, 0x11); add16(c + COUNTER, 1); return; }
        } else if (r16s(c + COUNTER) == 2) {
            if (!(pose_flags(c) & 0x18u)) return;
            nx_creature_motion(c, 3);
            mark(c, 0x20, 0);
            add16(c + COUNTER, 1);
            return;
        }
    }
    ways = nx_creature_ways(c);
    if (!(r8u(b + 3u) & 2u)) {
        if (!(ways & 0x10u)) {
            if (r32(c + MARKS) & 1u) { walk(c, (u32)r16s(c + STEP), r16s(c + TURN), ticks); return; }
            how = nx_creature_turn(c, ways, 0);
        } else {
            u32 push = pushed(c);
            mark(c, 0, 1);
            walk(c, 0x100, r32s(c + SPEED), ticks);
            off = nx_abs(r16s(c + OFF));
            if (off < 0x800 || push) {
                if (push == 2u) walk(c, 0x101, 0x8000, ticks);
                else if (push == 1u) walk(c, 0x103, 0x8000, ticks);
            } else if (r16u(c + OFF) > 0x8000u) { if ((ways & 0x24u) == 0x24u) walk(c, 0x201, r16s(c + TURN), ticks); }
            else if ((ways & 9u) == 9u) walk(c, 0x200, r16s(c + TURN), ticks);
        }
    }
    if (how) walk(c, how, (s32)step_speed(c, how), ticks);
    w16(c + STEP, how);
}

/* 0603E2D8: state 7, struck; then on with it, away, or dead. */
void nx_creature_reel(u32 c, u32 ticks)
{
    u32 d = def(c), ways = nx_creature_ways(c);
    if (r8u(r32(c + POSE) + 32u) && (ways & 0x40u)) walk(c, 0x102, r32s(d + 32u), ticks);
    if (!(pose_flags(c) & 0x18u)) return;
    flag(c, 0, 0x20);
    if (r16u(c + FLAGS) & 0x800u) nx_creature_script(c, 1);
    if (r16u(c + FLAGS) & 0x40u) {
        if (r8s(d + 0x43u) > -1) nx_creature_motion(c, 11);
        nx_creature_state(c, 8);
        if ((r16u(c + FLAGS) & 0x800u) && r16s(c + STATE) != 9) nx_creature_state(c, 8);
        return;
    }
    if (r8u(d + 11u) / 4 <= r16s(c + HP)) {
        if (r32(c + MARKS) & 0x400u) { nx_creature_state(c, 5); return; }
        if (r8u(c + KIND) == 0x11u && !(nx_random() & 3u)) {
            nx_creature_state(c, 4);
            w16(c + TIMER, (nx_random() & 3u) * 0x3cu + 0xf0u);
            return;
        }
    } else if (r8s(d + 2u) < 11) {
        if (smod((s32)nx_random(), 10) < r8s(d + 2u)) { nx_creature_state(c, 4); flag(c, 0x400, 0); return; }
    } else if (r8s(d + 2u) == 11) mark(c, 8, 0);
    else if (r8s(d + 2u) == 12) mark(c, 2, 0);
    else if (r8s(d + 2u) == 13) mark(c, 4, 0);
    nx_creature_state(c, 1);
}

/* 0603E494: which of its attacks, near or from afar. */
u32 nx_creature_choose(u32 c)
{
    s32 v = r8s(def(c) + (r8u(c + CLOSE) ? 5u : 6u));
    if (r8u(c + CLOSE)) mark(c, 0x10, 0); else mark(c, 0, 0x10);
    if ((v & 0xf0) && nx_coin()) v >>= 4;
    v = (v & 15) - 1;
    if (v > 3) nx_failed();
    return (u32)v;
}

/* 0603E534: rest until the next attack. */
void nx_creature_rest(u32 c, u32 d)
{
    w16(c + REST, r8u(d + (r32(c + MARKS) & 0x10u ? 7u : 0x31u)));
    if (r32(c + MARKS) & 2u) w16(c + REST, (u32)(r16s(c + REST) >> 1) + 1u);
}

/* 0603E55C: state 2, attack. */
void nx_creature_fight(u32 c, u32 ticks)
{
    u32 d = def(c), b = body(c), t = nx_push(8), sees, a;
    s32 far, angle;
    sees = nx_creature_sees(b, t + 4u, t);
    far = r32s(t); angle = r16u(t + 4u);
    nx_pop(8);
    if (far < r32s(c + REACH) * 2 + 0x8000) sees = 1;
    if (!r8u(d + 5u)) { nx_creature_state(c, 0); return; }
    if (r16u(c + FLAGS) & 2u) {
        flag(c, 0, 0x12);
        angle = (angle - r16s(b + 16u)) & 0xffff;
        if (r8s(d + 0x3au) < 0 || (angle > 0x7800 && angle < 0x8800)) {
            a = nx_creature_choose(c);
            flag(c, 0x10, 0x100);
            nx_creature_motion(c, (s32)a + 13);
            w8(c + STRIKE, a);
        }
    }
    if (!(r16u(c + FLAGS) & 0x10u)) {
        angle = r16u(c + OFF);
        if (r8s(d + 0x3au) > -1 && (angle <= 0x7c00 || angle >= 0x8400)) {
            if (r16s(c + MOTION) != 2) nx_creature_motion(c, 2);
            walk(c, angle > 0x4000 && angle < 0x8000 ? 0x201 : 0x200, r16s(c + TURN), ticks);
            return;
        }
        if (!r16s(c + REST)) {
            flag(c, 0x10, 0);
            a = nx_creature_choose(c);
            nx_creature_motion(c, (s32)a + 13);
            w8(c + STRIKE, a);
        }
    }
    if (!(pose_flags(c) & 0x18u) || r8s(c + STRIKE) + 13 != r16s(c + MOTION)) {
        a = nx_creature_ways(c);
        if (r8u(r32(c + POSE) + 32u) && (a & 0x10u)) walk(c, 0x100, r32s(d + 32u), ticks);
        return;
    }
    flag(c, 0, 0x110);
    if (r32(c + MARKS) & 0x40u) {
        mark(c, 0, 0x40);
        nx_creature_motion(c, 0);
        add16(b + 16u, 0x8000);
        walk(c, 0x100, 0, ticks);
        nx_creature_state(c, 4);
        return;
    }
    if (r8u(d + 0x59u) && (nx_random() & 15u) < r8u(d + 0x59u)) { nx_creature_state(c, 3); return; }
    if (far < r32s(d + 36u) / 2 + r32s(c + REACH)) {
        nx_creature_motion(c, 0);
        nx_creature_rest(c, d);
        w8(c + CLOSE, 1);
        return;
    }
    if (sees) nx_creature_rest(c, d);
    nx_creature_state(c, sees);
}

/* 0603E7C8: state 3, circle round the party. */
void nx_creature_circle(u32 c, u32 ticks)
{
    u32 d = def(c), b = body(c), ways = nx_creature_ways(c), side = (u32)r16s(c + STEP), off;
    s32 by;
    if ((r8u(d + 24u) & 0x40u) && r8u(SCARED)) { nx_creature_state(c, 4); flag(c, 0x400, 0); return; }
    if (blind(c)) { nx_creature_state(c, 0); return; }
    if (r16u(c + FLAGS) & 2u) {
        flag(c, 0, 2);
        w16(c + TRIES, 0);
        if (!(ways & 5u)) { nx_creature_state(c, 1); return; }
        side = !(ways & 4u) ? 0x101 : (ways & 1u) && !(nx_random() & 1u) ? 0x101 : 0x103;
        w16(c + SIDE, side);
        w32(c + GONE, (nx_random() & 0x7fu) * 0x100u + 0x14000u);
        nx_creature_motion(c, r8s(d + 0x3au) < 0 ? 0 : start_motion(c));
        flag(c, 4, 0);
    }
    unsprint(c);
    if (r16s(c + TRIES) > 12 || !r8u(c + SEES) || !near_party(c) || (r16s(c + SIDE) == 0x103 && !(ways & 4u)) ||
        (r16s(c + SIDE) == 0x101 && !(ways & 1u))) { nx_creature_state(c, 1); return; }
    walk(c, 0x100, r32s(d + 0x5cu), ticks);
    if (r16s(c + SIDE) == 0x103) { w16(b + 18u, 0xc000); by = 0xc00; }
    else { w16(b + 18u, 0x4000); by = -0xc00; }
    if (!r8u(b + 12u)) w16(c + TRIES, 0);
    else { add16(c + TRIES, 1); by = -by; }
    add16(b + 18u, (u32)by);
    off = r16u(c + OFF);
    if (off > 0x7c00u && off < 0x8400u) {
        if ((s32)add32(c + GONE, 0u - r32(b + 24u)) < 0) { nx_creature_state(c, 1); return; }
        w16(c + STEP, side);
    } else walk(c, off > 0x4000u && off < 0x8000u ? 0x201 : 0x200, r16s(c + TURN), ticks);
}

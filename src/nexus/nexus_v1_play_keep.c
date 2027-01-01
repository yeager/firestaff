/* Kept games: packing and unpacking (iwa/bkupctrl.c, yam/gmc.c) and the
 * screen where one is chosen (yam/inventry.c). */

#include "nexus_v1_play_internal.h"
#include "nexus_v1_play_platform.h"

enum { BUFFER = 0x00204000, ROOM = 0x060795ac, STORES = 0x0607952c, PARTY = 0x06080090, CHAMPIONS = 0x0607fba0,
       ITEMS = 0x060800f4, CHAMPION = 0x13c, KEPT = 0x060794f0, LOWER = 0x06049b48, FLAGS = 0x06082cfc,
       PLACE = 0x06064544, PLACE_AT = 0x06064564, SCENE = 0x06064560, TIME = 0x06049b50, COUNT = 0x06049b44,
       REDRAW = 0x060798e0, WINDOW = 0x06079e54, MENU = 0x06079e50, TEXT_SHOWN = 0x06079af4, BOARD = 0x06048328,
       /* the screen: store, row, 1 to keep and 0 to go back, menu, choice of store, lists */
       STORE = 0x06079890, ROW = 0x06079894, KEEPING = 0x06079898, SUB = 0x0607989c, CHOICE = 0x060798a0,
       LISTS = 0x060798a4, LISTED = 0x060798b0, STEP = 0x0607987c, SHOWN = 0x06079888, AFTER = 0x060797a4,
       /* a store */
       S_THERE = 0, S_USED = 4, S_FREE = 8, S_NUMBER = 12, S_NAME = 16, S_SIZE = 0x40,
       /* window and menu */
       W_ROW = 4, W_MODE = 0x58, W_WHICH = 0x34, W_ONLY = 0x38, W_FLAGS = 0x3c, W_DRAW = 0x6c, W_CHOSEN = 0x70,
       W_CLOSED = 0x78, M_CHOSEN = 8, M_KIND = 0x1c, M_TIPS = 0x24, M_WINDOW = 0x28, M_WINDOW2 = 0x2c, M_CLOSED = 0x60 };

/* ---- what is kept of the party and the champions ---- */

typedef struct Field { uint8_t how, kept; uint16_t at; } Field;
/* Kept as a byte or a word; in the game a byte, a word or a long. */
enum { BYTE, WORD, WORD_LONG, BYTE_LONG, BYTE_WORD, WORD_BYTE, UBYTE_WORD, SIX, TEN, FIFTEEN, TWENTY_ONE };

static const Field party_fields[] = {
    { SIX, 0x08, 0x34 }, { TEN, 0x0e, 0x48 }, { FIFTEEN, 0x18, 0x52 },
    { WORD, 0x28, 0x1c }, { WORD_BYTE, 0x2a, 0x1e }, { BYTE, 0x00, 0x1f }, { BYTE_LONG, 0x01, 0x0c }, { BYTE_WORD, 0x02, 0x00 },
    { WORD_LONG, 0x2c, 0x04 }, { WORD_LONG, 0x2e, 0x08 }, { WORD, 0x30, 0x12 }, { WORD, 0x32, 0x14 }, { WORD, 0x34, 0x16 },
    { WORD, 0x36, 0x18 }, { WORD, 0x38, 0x1a }, { WORD, 0x3a, 0x32 }, { WORD_LONG, 0x3c, 0x44 }, { BYTE, 0x56, 0x864 },
    { BYTE, 0x03, 0x10 }, { BYTE, 0x04, 0x41 }, { BYTE, 0x05, 0x42 }, { BYTE, 0x06, 0x43 }, { WORD, 0x50, 0x62 }
};
static const Field champion_fields[] = {
    { SIX, 0x00, 0x2c }, { SIX, 0x32, 0x3e }, { BYTE, 0x06, 0x32 }, { BYTE, 0x07, 0x1c }, { BYTE, 0x08, 0x1d }, { BYTE, 0x09, 0x35 },
    { UBYTE_WORD, 0x0a, 0x36 }, { UBYTE_WORD, 0x0b, 0x38 }, { TWENTY_ONE, 0x0c, 0x5a }, { BYTE, 0x2f, 0x4c }, { BYTE, 0x30, 0x3c },
    { BYTE, 0x31, 0x3d }, { WORD_LONG, 0x38, 0x00 }, { WORD_LONG, 0x3a, 0x04 }, { WORD_LONG, 0x3c, 0x08 }, { WORD_LONG, 0x3e, 0x0c },
    { WORD_LONG, 0x40, 0x10 }, { WORD_LONG, 0x42, 0x14 }, { WORD, 0x44, 0x18 }, { WORD, 0x46, 0x1a }, { WORD_LONG, 0x48, 0x20 },
    { WORD_LONG, 0x4a, 0x24 }, { WORD, 0x4c, 0x28 }, { WORD, 0x4e, 0x2a }, { WORD, 0x50, 0x44 }, { WORD, 0x52, 0x48 },
    { WORD, 0x54, 0x4a }, { WORD, 0x56, 0x58 }, { BYTE, 0xd0, 0x34 }, { WORD, 0xd8, 0x46 }, { SIX, 0xd1, 0x12c }
};
enum { PARTY_FIELDS = sizeof party_fields / sizeof *party_fields, CHAMPION_FIELDS = sizeof champion_fields / sizeof *champion_fields };

static u32 bytes(u32 how) { return how == SIX ? 6u : how == TEN ? 10u : how == FIFTEEN ? 15u : 21u; }

static void keep(const Field *f, u32 n, u32 to, u32 from)
{
    for (; n--; f++) {
        u32 k = to + f->kept, a = from + f->at;
        switch (f->how) {
        case BYTE: w8(k, r8u(a)); break;
        case WORD: w16(k, r16u(a)); break;
        case WORD_LONG: w16(k, r32(a)); break;
        case BYTE_LONG: w8(k, r32(a)); break;
        case BYTE_WORD: case UBYTE_WORD: w8(k, r16u(a)); break;
        case WORD_BYTE: w16(k, r8u(a)); break;
        default: nx_copy(k, a, bytes(f->how)); break;
        }
    }
}

static void put_back(const Field *f, u32 n, u32 to, u32 from)
{
    for (; n--; f++) {
        u32 k = from + f->kept, a = to + f->at;
        switch (f->how) {
        case BYTE: w8(a, r8u(k)); break;
        case WORD: w16(a, r16u(k)); break;
        case WORD_LONG: w32(a, (u32)r16s(k)); break;
        case BYTE_LONG: w32(a, (u32)r8s(k)); break;
        case BYTE_WORD: w16(a, (u32)r8s(k)); break;
        case UBYTE_WORD: w16(a, r8u(k)); break;
        case WORD_BYTE: w8(a, r16u(k)); break;
        default: nx_copy(a, k, bytes(f->how)); break;
        }
    }
}

static u32 one_state(s32 item) { return r8u((u32)item + 0x0604aad3u) & 0x40u; }

/* 06027AF0: items without the empty places, one byte when the kind has no state. */
u32 nx_items_pack(u32 to, u32 from, s32 count)
{
    u32 p = to + 2u, n = 0;
    s32 i;
    w16(to, (u32)count);
    for (i = 0; i < count; i++, from += 4u) {
        if (r16s(from) == -1) continue;
        n++;
        w8(p++, r16u(from));
        if (!one_state(r16s(from))) w8(p++, r16u(from + 2u));
    }
    w16(to, n);
    return p - to;
}

/* 06027B80 */
u32 nx_items_unpack(u32 to, u32 from)
{
    u32 n = r16u(from), p = from + 2u;
    for (; n; n--, to += 4u) {
        w16(to, r8u(p++));
        if (one_state(r16s(to))) w16(to + 2u, 0); else w16(to + 2u, r8u(p++));
    }
    return p - from - 2u;
}

/* 0602E7B4: the party, its items, the champions and what happens later. */
u32 nx_party_pack(u32 to)
{
    u32 p, n, c, i, k;
    if (to & 3u) nx_failed();
    w32(to + 4u, 0x10);
    p = to + 0x10u;
    keep(party_fields, PARTY_FIELDS, p, PARTY);
    nx_copy(p + 0x58u, PARTY + 0x866u, 0x60);
    n = nx_items_pack(p + 0xb8u, PARTY + 100u, 0x200);
    p += 0xb8u + n + ((4u - (n & 3u)) & 3u);
    w32(to + 8u, p - to);
    for (i = 0, c = CHAMPIONS; i < r16u(PARTY); i++, c += CHAMPION, p += 0xe0u) {
        keep(champion_fields, CHAMPION_FIELDS, p, c);
        for (k = 0; k < 7u; k++) { w8(p + 0x21u + k * 2u, r8u(c + 0x111u + k * 4u)); w8(p + 0x22u + k * 2u, r8u(c + 0x113u + k * 4u)); }
        for (k = 0; k < 20u; k++) { w16(p + 0x58u + k * 2u, r16u(c + 0x70u + k * 8u)); w32(p + 0x80u + k * 4u, r32(c + 0x74u + k * 8u)); }
    }
    w32(to + 12u, p - to);
    p += nx_later_keep(p);
    w32(to, 4);
    if ((p - to) & 3u) nx_failed();
    return p - to;
}

/* 0602EB4C */
void nx_party_unpack(u32 from)
{
    u32 p = from + r32(from + 4u), c = CHAMPIONS, i, k, v;
    nx_party_init(0);
    put_back(party_fields, PARTY_FIELDS, PARTY, p);
    nx_copy(PARTY + 0x866u, p + 0x58u, 0x60);
    nx_items_unpack(PARTY + 100u, p + 0xb8u);
    p = from + r32(from + 8u);
    for (i = 0; i < r16u(PARTY); i++, c += CHAMPION, p += 0xe0u) {
        put_back(champion_fields, CHAMPION_FIELDS, c, p);
        for (k = 0; k < 7u; k++) {
            v = r8u(p + 0x21u + k * 2u);
            w16(c + 0x110u + k * 4u, v == 0xffu ? 0xffffu : v);
            w16(c + 0x112u + k * 4u, r8u(p + 0x22u + k * 2u));
        }
        for (k = 0; k < 20u; k++) { w16(c + 0x70u + k * 8u, r16u(p + 0x58u + k * 2u)); w32(c + 0x74u + k * 8u, r32(p + 0x80u + k * 4u)); }
        nx_portrait_load(i);
        w32(c + 0x138u, i);
    }
    nx_weigh(); nx_light_from_items();
    nx_later_restore(from + r32(from + 12u));
}

/* 060226AA, 060226F8: which half of the dungeon, and the six game flags. */
u32 nx_flags_pack(u32 to) { w16(to, r16u(LOWER + 2u)); w16(to + 2u, r16u(LOWER + 6u)); nx_copy(to + 4u, FLAGS, 6); return 12; }
u32 nx_flags_unpack(u32 from)
{
    w32(LOWER, (u32)r16s(from)); w32(LOWER + 4u, (u32)r16s(from + 2u));
    nx_copy(FLAGS, from + 4u, 6);
    return 0;
}

/* 06022668, 0602268A: the sum of the bytes of a kept game. */
u32 nx_game_sum_right(u32 p) { return (nx_game_sum(p) & 0xffffu) == r16u(p + 2u); }
u32 nx_game_sum(u32 p)
{
    u32 n = r16u(p + 10u) - 4u, sum = 0;
    if (n > 0xffffu) return 0;                       /* the original would run through all memory */
    for (p += 4u; n; n--) sum += r8u(p++);
    return sum;
}

/* 0602233A: the whole game in the buffer for textures. Returns the address, 0 when
 * there is no room; the size goes to out. */
u32 nx_game_pack(u32 out)
{
    u32 b, at, n, i, last, k, size, t;
    nx_level_keep();
    b = r32(0x060758fcu + 4u); at = r32(PLACE_AT);
    nx_fill(b, 0, r32(ROOM));
    w16(b + 8u, r16u(COUNT + 2u) + 1u);
    w32(b + 12u, r32(TIME));
    w16(b + 16u, r8u(PLACE + 0x2cu));
    w16(b + 18u, r16u(r32(SCENE) + 14u));
    w16(b + 20u, r16u(at)); w16(b + 22u, r16u(at + 2u)); w8(b + 24u, r8u(at + 4u));
    w32(b + 28u, r32(at + 8u)); w32(b + 32u, r32(at + 12u)); w32(b + 36u, r32(at + 16u));
    if (r8u(PLACE + 0x2cu) < 8u) w32(LOWER, 0);
    k = b + 0x50u;
    n = nx_party_pack(k);
    w16(b + 0x28u, k - b); w16(b + 0x2au, n); k += n;
    n = nx_flags_pack(k);
    w16(b + 0x2cu, k - b); w16(b + 0x2eu, n); k += n;
    t = nx_push(8);
    i = r32(LOWER) ? 8u : 1u; last = r32(LOWER) ? 15u : 8u;
    for (n = 0; i <= last; i++, n += 4u) {           /* the levels that were visited */
        if (r16s(KEPT + i * 2u) == -1) { w32(b + 0x30u + n, 0); continue; }
        if (nx_block_place(r16s(KEPT + i * 2u), t, t + 4u) == NX_NONE) nx_failed();
        size = r32(t);
        nx_copy(k, r32(t + 4u), size);
        w16(b + 0x30u + n, k - b); w16(b + 0x32u + n, size);
        k += size;
    }
    nx_pop(8);
    w16(b + 10u, k - b);
    if (r32s(ROOM) < (s32)r16u(b + 10u)) return 0;
    w16(b + 2u, nx_game_sum(b));
    w32(out, r32(ROOM));
    return b;
}

/* 0602250E */
u32 nx_game_unpack(u32 b)
{
    u32 i, last, n, t;
    s32 block;
    if (r8u(b + 4u)) return 0;
    w8(b + 5u, 0); w8(b + 6u, 0); w8(b + 7u, 0);
    w32(COUNT, r16u(b + 8u));
    w32(TIME, r32(b + 12u));
    nx_copy(PLACE, b + 16u, 24);
    if (r16u(b + 0x2au)) nx_party_unpack(b + r16u(b + 0x28u));
    if (r16u(b + 0x2eu)) nx_flags_unpack(b + r16u(b + 0x2cu));
    for (i = 1; i <= 15u; i++) if (r16s(KEPT + i * 2u) != -1) { nx_release(r16s(KEPT + i * 2u)); w16(KEPT + i * 2u, 0xffff); }
    t = nx_push(4);
    i = r32(LOWER) ? 8u : 1u; last = r32(LOWER) ? 15u : 8u;
    for (n = 0; i <= last; i++, n += 4u) {
        s32 size = r16s(b + 0x32u + n);
        if (!size) continue;
        block = nx_reserve(1, 0xffff, (u32)size, t);
        if (block == -1) { nx_failed(); continue; }
        nx_copy(r32(t), b + r16u(b + 0x30u + n), (u32)size);
        w16(KEPT + i * 2u, (u32)block);
    }
    nx_pop(4);
    return 1;
}

/* ---- the two stores: one game in the first, four in the second ---- */

static u32 store_at(u32 store) { return STORES + store * S_SIZE; }

/* The name of a kept game: its level, the time played and E or N, as 06026B6C
 * writes it and the original's backup memory shows it. */
static void name_game(u32 to, u32 number, u32 frames, u32 normal)
{
    u32 minutes = frames / 60u / 60u, hours = minutes / 60u, k = 0;
    char text[11];
    minutes %= 60u;
    if (hours > 99u) hours = 99;
    text[0] = 'B'; text[1] = (char)('0' + number / 10u % 10u); text[2] = (char)('0' + number % 10u);
    text[3] = ' '; text[4] = hours > 9u ? (char)('0' + hours / 10u) : ' '; text[5] = (char)('0' + hours % 10u);
    text[6] = ':'; text[7] = (char)('0' + minutes / 10u); text[8] = (char)('0' + minutes % 10u);
    text[9] = normal ? 'N' : 'E'; text[10] = 0;
    for (; k < sizeof text; k++) w8(to + k, (u32)text[k]);
}

/* 06021CFC: see what is kept. The original looks in the backup memory of the
 * console and of a cartridge; here the surroundings keep files of the same
 * contents. It also warns when there is no room, which cannot happen here. */
u32 nx_games_scan(u32 size)
{
    u32 s, i, at, rows;
    w32(ROOM, size); w32(0x0604a614u, 0);
    for (s = 0, at = STORES; s < 2u; s++, at += S_SIZE) {
        nx_fill(at, 0, S_SIZE);
        nx_fill(at + S_NUMBER, 0xff, 4);
        if (!nx_platform_keep_there()) continue;
        rows = s ? 4u : 1u;
        w32(at + S_THERE, 1);
        for (i = 0; i < rows; i++) {
            if (!nx_platform_keep_read(s, i, BUFFER, size)) continue;
            name_game(at + S_NAME + i * 12u, r16u(BUFFER + 16u), r32(BUFFER + 12u), r16u(BUFFER + 0xb0u) & 1u);
            add32(at + S_USED, 1);
            w8(at + S_NUMBER + i, i);
        }
        w32(at + S_FREE, rows - r32(at + S_USED));
    }
    nx_fill(BUFFER, 0, size);
    return 0;
}

/* A file can hold anything: the parts must lie inside the game. */
static u32 parts_fit(u32 b)
{
    u32 all = r16u(b + 10u), p = b + 0x50u, i, a, n;
    if (all > r32(ROOM) || all < 0x200u || r8u(b + 4u) || !r16u(b + 16u) || r16u(b + 16u) > 15u) return 0;
    for (i = 0x28; i < 0x50u; i += 4u) {
        a = r16u(b + i); n = r16u(b + i + 2u);
        if (i < 0x30u ? !n || (a & 3u) : n > 0x7fffu) return 0;
        if (n && (a < 0x50u || a + n > all)) return 0;
    }
    n = r16u(b + 0x2au);
    if (r16u(b + 0x28u) != 0x50u || r32(p + 4u) != 0x10u || r16u(p + 0xc8u) > 0x200u) return 0;
    if (r8u(p + 0x12u) > 4u || r8u(p + 0x11u) > 3u) return 0;
    a = r32(p + 8u); i = r32(p + 12u);
    return a < n && i < n && !(a & 3u) && i == a + r8u(p + 0x12u) * 0xe0u && r16u(p + i) <= 0x40u && i + 4u + r16u(p + i) * 8u <= n;
}

/* 060220C0: read a kept game. Returns what to say, or -1. */
u32 nx_game_read(u32 store, u32 row)
{
    u32 number = r8u(store_at(store) + S_NUMBER + (store ? row : 0));
    w8(0x0604a612u, number + '1');
    if (!nx_platform_keep_read(store, number, BUFFER, r32(ROOM))) return 4;
    return nx_game_sum_right(BUFFER) && parts_fit(BUFFER) ? NX_NONE : 5;
}

/* 0602211C: keep the game. Returns what to say, or -1. */
u32 nx_game_write(u32 store, u32 row)
{
    u32 at = store_at(store), size, number, from, fresh, t = nx_push(4);
    number = store ? row : 0;
    fresh = r8u(at + S_NUMBER + number) == 0xffu;
    from = nx_game_pack(t);
    size = r32(t);
    nx_pop(4);
    if (!from) return 8;
    w8(0x0604a612u, number + '1');
    if (!nx_platform_keep_write(store, number, from, size)) return 7;
    if (fresh) { add32(at + S_USED, 1); add32(at + S_FREE, NX_NONE); }
    w8(at + S_NUMBER + number, number);
    return NX_NONE;
}

/* ---- the screen ---- */

static void say(u32 text, u32 redraw) { w32(TEXT_SHOWN, text); nx_redraw_add(redraw); }
static void say_wrong(u32 what) { say(nx_text(4, (s32)what), 0x2000); w32(AFTER, 0x06026aecu); nx_event_mode_set(0x10); }

/* 06026A88: move to the list of a store. */
u32 nx_games_enter(u32 store)
{
    u32 w = r32(LISTS + store * 4u);
    w32(STORE, store); w32(WINDOW, w);
    nx_window_enter();
    nx_redraw_add(0x20);
    return w;
}

/* 06026AEC: after a message. */
void nx_games_said(void) { say(0x06048d10u, 0x2000); nx_event_mode_set(5); }

static void ask(u32 load)
{
    w32(r32(MENU) + M_CHOSEN, 0);
    nx_event_send(0x38, load, r32(STORE) << 16 | r32(ROW));
    nx_redraw_add(0x20);
    nx_event_mode_set(15);
}

/* 06026B02, 06026B3E: keep or fetch, in the next frame so that the message shows. */
void nx_games_ask_save(void) { say(nx_text(4, 13), 0x2000); ask(0); }
void nx_games_ask_load(void) { ask(1); }

/* 06026B6C */
void nx_games_save(u32 store, u32 row)
{
    u32 answer;
    name_game(store_at(store) + S_NAME + row * 12u, r8u(PLACE + 0x2cu), r32(TIME), r16u(PARTY + 0x62u) & 1u);
    answer = nx_game_write(store, row);
    if (answer != NX_NONE) { say_wrong(answer); return; }
    nx_event_mode_set(5);
    nx_games_choice_close(r32(CHOICE));
    nx_games_close(r32(SUB));
    w32(REDRAW, r32(REDRAW) & ~0x2000u);
}

/* 06026CA8 */
void nx_games_load(u32 store, u32 row)
{
    u32 answer = nx_game_read(store, row);
    if (answer == NX_NONE) nx_go_kept(); else say_wrong(answer);
}

static void choose_store(void)
{
    u32 m = nx_menu_open(0x0604b6c0u, 5, 0x06026efau, 15);
    w32(m + M_TIPS, 0x0604b590u); w32(m + M_CLOSED, 0x06026f4eu);
    w32(CHOICE, m);
}

/* 06026CDE: 2 fetch a game, 4 back, 6 keep the game. */
void nx_games_menu(u32 m, u32 choice)
{
    u32 used0 = r32(STORES + S_USED), used1 = r32(STORES + S_SIZE + S_USED);
    u32 free0 = r32(STORES + S_FREE), free1 = r32(STORES + S_SIZE + S_FREE);
    w8(LISTED, 1);
    if (!r32(STEP)) {
        if (choice == 4u) { nx_games_close(m); return; }
        if (choice == 2u) {
            w32(KEEPING, 0);
            if (!used0 && !used1) { say(nx_text(4, 14), 0x2000); return; }
        } else if (choice == 6u) {
            w32(KEEPING, 1);
            if (!used0 && !used1 && !free0 && !free1) { say(nx_text(4, 3), 0x2000); return; }
            nx_redraw_add(0x800000);
            if (!free0 && !used0) nx_games_enter(1);
            else if (!free1 && !used1) nx_games_enter(0);
            else { choose_store(); w8(LISTED, 0); }
            return;
        } else return;
    }
    nx_redraw_add(0x800000);
    if (!used0) w32(nx_games_enter(1) + W_ONLY, 1);
    else if (!used1) w32(nx_games_enter(0) + W_ONLY, 1);
    else { w32(KEEPING, 0); choose_store(); nx_event_mode_set(5); w8(LISTED, 0); }
}

/* 06026EBE: close the screen. */
void nx_games_close(u32 m)
{
    nx_window_close(r32(m + M_WINDOW)); nx_window_close(r32(m + M_WINDOW2));
    nx_submenu_close(m);
    nx_redraw_add(0xff1a17bf);
    w32(0x06049b58u, 0); w32(SHOWN, 0);
    nx_redraw_champions(0x1000);
    w32(0x0606460cu, 0);
}

/* On the title the screen was all there is: leave it. */
static u32 only_screen(void)
{
    if (!r32(STEP)) return 0;
    nx_events_stop();
    add32(STEP, 1);
    return 1;
}

/* 06026EFA: 2 the second store, 6 the first, 4 back. */
void nx_games_store(u32 m, u32 choice)
{
    if (choice == 2u) nx_games_enter(1);
    else if (choice == 6u) nx_games_enter(0);
    else if (choice == 4u) { only_screen(); nx_games_choice_close(m); }
}

/* 06026F4E */
void nx_games_choice_close(u32 m)
{
    if (!m || only_screen()) return;
    nx_clear_box(BOARD);
    nx_menu_close();
    w32(REDRAW, r32(REDRAW) & 0xfffffff9u);
}

/* 06026FDA, 06026FFA: keep over another game? 6 yes, 2 no. */
void nx_games_over(u32 m, u32 choice)
{
    (void)m;
    if (choice != 6u && choice != 2u) return;
    nx_games_over_close();
    if (choice == 6u) nx_games_ask_save();
}
void nx_games_over_close(void)
{
    w32(TEXT_SHOWN, 0x06048d10u);
    nx_menu_close();
    w32(REDRAW, (r32(REDRAW) & 0xfffffff9u) | 0x2000u);
    nx_window_enter();
}

/* 06027020: a row is chosen. */
u32 nx_games_row(u32 w)
{
    u32 row = r32(w + W_ROW), taken = r8u(store_at(r32(w + W_WHICH)) + S_NUMBER + row) != 0xffu, m;
    w32(ROW, row);
    if (!r32(KEEPING)) { if (taken) nx_games_ask_load(); return 0; }
    if (!taken) { nx_games_ask_save(); return 0; }
    say(nx_text(4, 12), 0x2020);
    m = nx_menu_open(0x0604b6e0u, 5, 0x06026fdau, 15);
    w32(m + M_TIPS, 0x0604b598u); w32(m + M_CLOSED, 0x06026ffau);
    return 0x60;
}

/* 060270DC: back from a list. */
void nx_games_list_close(u32 w)
{
    if (r32(w + W_ONLY) && only_screen()) return;
    if (r8u(LISTED)) nx_clear_box(BOARD);
    nx_event_mode_set(r32(w + W_MODE));
    nx_redraw_add(0x20);
}

/* 06027132: draw a row. */
u32 nx_games_row_draw(u32 w, s32 x, s32 y, u32 at)
{
    u32 s = store_at(r32(w + W_WHICH)), name = s + S_NAME + (u32)y * 12u, t, n, k, last;
    const char *more = "";
    (void)x;
    nx_frame((u32)(r16s(at) + r16s(at + 2u) * 0x200) + 0x25e00000u, 0x76, r16s(w + 0x24u), r16s(w + 0x26u));
    if (!r32(s + S_THERE)) nx_draw_text_at(at, nx_text(4, 9));
    else if (r8u(s + S_NUMBER + (u32)y) == 0xffu) nx_draw_text_at(at, nx_text(4, y < (s32)(r32(s + S_USED) + r32(s + S_FREE)) ? 10 : 11));
    else {
        t = nx_push(0x80);
        for (n = 0; n < 11u && r8u(name + n); n++) w8(t + n, r8u(name + n));
        last = n ? r8u(name + n - 1u) : 0;
        if (last == 'E') more = " EASY";
        if (last == 'N') more = " NORMAL";
        if (*more) n--;
        for (k = 0; more[k]; k++) w8(t + n++, (u32)more[k]);
        w8(t + n, 0);
        nx_text_letters(t + 0x20u, t);
        nx_draw_text_at(at, t + 0x20u);
        nx_pop(0x80);
    }
    return 1;
}

static u32 list(u32 box, u32 cell, u32 which)
{
    u32 t = nx_push(4), w;
    w16(t, (u32)(r16s(cell + 4u) - r16s(cell))); w16(t + 2u, (u32)(r16s(cell + 6u) - r16s(cell + 2u)));
    w = nx_window_open(box, t, 15);
    nx_pop(4);
    w32(w + W_FLAGS, r32(w + W_FLAGS) | 4u);
    w32(w + W_WHICH, which);
    w32(w + W_DRAW, 0x06027132u); w32(w + W_CHOSEN, 0x06027020u); w32(w + W_CLOSED, 0x060270dcu);
    w32(LISTS + which * 4u, w);
    return w;
}

/* Both lists under the menu of the stock. From 060255DC. */
void nx_games_open(u32 m)
{
    u32 w;
    w32(0x06049b58u, 2); w32(SHOWN, 1);
    w32(m + M_CLOSED, 0x06026ebeu); w32(m + M_KIND, 15);
    nx_whiten(-1);
    w = list(0x06048348u, 0x06048320u, 0);
    w32(m + M_WINDOW, w);
    nx_event_mode_set(r32(w + W_MODE));
    w = list(0x06048350u, 0x06048330u, 1);
    w32(m + M_WINDOW2, w);
    w32(SUB, m); w32(CHOICE, 0);
    w32(0x0606460cu, 1);
    nx_event_mode_set(5);
    nx_redraw_add(0x230003);
}

/* 06027342: the screen on its own, to go on with a kept game. */
void nx_games_show(void)
{
    w32(STEP, 1);
    nx_screen_kind(1);
    nx_stock_menu(0, 3);
    w32(0x0607985cu, 1);
    nx_games_menu(r32(MENU), 2);
    w32(KEEPING, 0);
    nx_redraw_add(0x800000);
}

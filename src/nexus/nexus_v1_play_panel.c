/* The panels around the view: champions, stock, map, text (yam/menu.c). */

#include "nexus_v1_play_internal.h"

enum { REDRAW = 0x060798e0, SCREEN = 0x060798dc, OPEN = 0x0607985c, HELP = 0x06079870, HELP_TEXT = 0x06079874,
       HOW = 0x06079860, MENU = 0x06079e50, WINDOW = 0x06079e54, LETTERS_MENU = 0x06079afc, LETTERS_ON = 0x06079ae8,
       BUTTONS = 0x06079aec, TILES = 0x06079b10, MAP = 0x06079b00, MAP_TILES = 0x06079b04, MAP_AT = 0x06079b2c,
       PALETTE = 0x060798e4, TEXTURES = 0x060798e8, MENU_PACK = 0x06079b0c, PART = 0x060758fc,
       PARTY = 0x06080090, LEADER = 0x0608009c, CHAMPIONS = 0x0607fba0, SIZE = 0x13c, ITEMS = 0x06064610,
       PLACE_AT = 0x06064564, ONE = 0x06080960, ONE_HOW = 0x06080970, MESSAGE = 0x06079af4, PULSE = 0x06079b28,
       FRAMES = 0x060476d0, BOXES = 0x06047ce8, COLOURS = 0x06048360, MIRROR = 0x0604b5a8,
       TILE = 0x80, FONT_TILES = 0x25e20000, BACK_TILES = 0x25e64000, BACK = 0x25e60000, FRONT = 0x25e5c000,
       LETTERS = 0x3e, LETTER_COUNT = 0x3d, LAST_LETTERS = 0x12c, WORN = 0x110, WEAPON = 0x114, COMBO = 0x35,
       CHANGED = 0x54, NAME = 0x2c, FACE = 0x1d, HARM = 0x4c, WOUNDS = 0x58, BAR = 20 };

static void add_bits(u32 a, u32 v) { w32(a, r32(a) | v); }
static u32 leader(void) { return nx_champion(r32s(LEADER)); }
static void tile_text(s32 x, s32 y, u32 text) { nx_tile_text(x, y, text, 0); }   /* 060235B2 */

static void set_box(u32 r, s32 x0, s32 y0, s32 x1, s32 y1)
{ w16(r, (u32)x0); w16(r + 2u, (u32)y0); w16(r + 4u, (u32)x1); w16(r + 6u, (u32)y1); }

/* A number in at least three places. */
static u32 number(u32 to, s32 v)
{
    char text[12];
    s32 i = 11, minus = v < 0, n = 0;
    s64 rest = minus ? -(s64)v : v;
    do { text[--i] = (char)('0' + rest % 10); rest /= 10; } while (rest);
    if (minus) text[--i] = '-';
    while (11 - i < 3) text[--i] = ' ';
    for (; i < 11; i++, n++) w8(to + (u32)n, (u32)text[i]);
    w8(to + (u32)n, 0);
    return to + (u32)n;
}

static void bar(u32 b, s32 value, s32 top, u32 box, u32 full, u32 rest, u32 how)
{
    w32(b, (u32)value); w32(b + 4u, (u32)top); w32(b + 8u, box);
    w8(b + 12u, full); w8(b + 13u, rest); w32(b + 16u, how);
    nx_bar(b);
}
static u32 full_colour(u32 n) { return r8u(COLOURS + n); }
static u32 rest_colour(u32 n) { return r8u(COLOURS + n + 4u); }

/* ---- setting up ---- */

/* 06031F58: no menus and windows. */
void nx_menus_init(void)
{
    w32(0x0607a2f0u, 0); w32(MENU, 0); w32(0x0607a0ccu, 0); w8(0x06079e58u, 0); w32(WINDOW, 0); w32(0x0607a2d0u, 0);
    nx_fill(0x0607a0d0u, 0, 0x200); nx_fill(0x0607a2d4u, 0, 0x1c);
}

/* 0602272C: empty tiles, bitmap and the layer of the panel. */
void nx_panel_wipe(void) { nx_tiles_clear(); nx_screen_clear(); nx_layer_wipe(2); }

/* 06028AFC: letters for the tile layers. */
void nx_font_load(void)
{
    u32 at = nx_high_take(nx_file_size(0x060473ccu)), size;
    if (!at) { nx_failed(); return; }
    if (r32s(nx_file_load(0x060473ccu, at)) < 0) nx_failed();
    size = r32(at + 0x34u) - 0x10u;
    nx_copy(FONT_TILES, r32(at + 0x30u) + at + 0x10u, size);
    w32(0x06079af8u, size + FONT_TILES);
    nx_high_give(at);
}

/* 06028B60: tiles and pieces of the panel background. */
void nx_background_load(void)
{
    u32 at = r32(PART + 4u), p;
    if (r32s(nx_file_load(0x060473d8u, at)) < 0) nx_failed();
    nx_copy(BACK_TILES, r32(at + 0x18u) + at, r32(at + 0x1cu));
    p = nx_high_take(r32(at + 12u));
    w32(TILES, p);
    if (!p) { nx_failed(); return; }
    nx_copy(p, r32(at + 8u) + at, r32(at + 12u));
    for (at = p; r32(at); at += 4u) w32(at, (p & ~1u) + r32(at));
}

/* 06028C34: a piece of the background at a tile. */
void nx_back_piece(s32 n, s32 x, s32 y)
{
    u32 p, w, h, i, k, at;
    if (n > 10) nx_failed();
    p = r32((u32)n * 4u + r32(TILES)); w = r16u(p); h = r16u(p + 2u); p += 4u;
    for (k = 0; k < h; k++)
        for (i = 0, at = (u32)y * 0x100u + k * 0x100u + (u32)x * 4u + BACK; i < w; i++, p += 2u, at += 4u)
            w32(at, ((r16u(p) & 0xc000u) << 16 | (r16u(p) & 0x3fffu)) + 0x3200u);
}

/* 06028CD8: the same piece made empty. */
void nx_back_blank(s32 n, s32 x, s32 y)
{
    u32 p, w, h, i, k;
    if (n > 10) nx_failed();
    p = r32((u32)n * 4u + r32(TILES)); w = r16u(p); h = r16u(p + 2u);
    for (k = 0; k < h; k++)
        for (i = 0; i < w; i++) w32((u32)y * 0x100u + k * 0x100u + ((u32)x + i) * 4u + BACK, 0x3200);
}

static void panel_colours(void)
{
    u32 t = nx_push(0x20);
    nx_layer_colours(0, r32(PALETTE), 0, 0x100);
    nx_copy(t, r32(PALETTE), 0x20);
    w16(t + 6u, 0x83ff);
    nx_layer_colours(1, t, 0x100, 0x10);
    nx_pop(0x20);
}

/* 060286A4: everything the panels need for the whole game. */
void nx_panel_init(void)
{
    u32 p, i, pack;
    w32(0x06079b24u, 0); w32(HELP, 8); w16(0x06079886u, 0); w32(OPEN, 0); w32(0x06079888u, 0); w32(LETTERS_ON, 0);
    w32(MAP, 0); w32(0x0607987cu, 0);
    nx_font_load(); nx_background_load();
    pack = nx_low_take(nx_file_size(0x060473b4u));
    w32(MENU_PACK, pack);
    if (r32s(nx_file_load(0x060473b4u, pack)) < 0) nx_failed();
    for (p = pack + 12u; r32(p) != 0x50414c54u; p += r32(p + 4u)) { }
    w32(0x06079b1cu, p); w32(PALETTE, p + 12u); w16(p + 0x26u, 0);
    panel_colours();
    for (p = pack + 12u; r32(p) != 0x424d5044u; p += r32(p + 4u)) { }
    w32(0x06079b14u, p);
    for (i = p + 12u; r32(i); i += 4u) w32(i, r32(i) + p);
    nx_buttons_load(); nx_sparks_load();
    w32(SCREEN, 0); w32(0x06079b18u, NX_NONE); w32(HOW, 0);
    for (i = 0; i < 3u; i++) { p = nx_picture(r8s(0x0604b820u + i)); w16(p + 6u, r16u(p + 6u) & 0xfff7u); }
    p = nx_picture(0);
    w32(0x06079b34u, (u32)r16s(p)); w32(0x06079b38u, (u32)sdiv(r16s(p + 2u), 10));
    w32(0x06079b3cu, (u32)sdiv(r16s(p) * r16s(p + 2u), 10)); w32(0x06079b40u, p + 8u);
    nx_menus_init(); nx_pointer_init(); nx_bitmaps_init();
    p = nx_pack_part(0x50414c54u, 0, 0);
    w32(0x06079b08u, p);
    if (!p) nx_failed();
    p = TEXTURES;                                    /* a frame around an empty picture */
    nx_fill(p, 0xfd, 0x200); nx_fill(p, 9, 0x10); nx_fill(p + 0x100u, 9, 0x10); nx_fill(p + 0x1f0u, 9, 0x10);
    for (i = 0; i < 0x10u; i++) {
        w8(p + i * 0x10u + 15u, 9);
        w8(p + 0x100u + i * 0x10u, 9); w8(p + 0x10fu + i * 0x10u, 9);
    }
    for (i = 0; i < 7u; i++) nx_copy(0x0604850cu + i * 12u, 0x06047ff8u + i * 8u, 8);
    for (i = 0; i < 4u; i++) nx_portrait_load((s32)i);
    nx_cycle_colours(1);
    w16(0x06079af0u, 0); w32(REDRAW, 0x100403);
    nx_saving_allowed();
}

/* 060289DC: the panels as at the start of a level. */
void nx_panel_reset(void)
{
    nx_sparks_clear();
    w32(0x06079b24u, 0); w32(HELP, 8); w16(0x06079886u, 0); w32(OPEN, 0); w32(0x06079888u, 0); w32(LETTERS_ON, 0);
    w32(0x0607987cu, 0); w32(SCREEN, 0); w32(0x06079b18u, NX_NONE); w32(HOW, 0);
    nx_menus_init(); nx_pointer_init(); nx_cycle_colours(1);
    w16(0x06079af0u, 0); w32(REDRAW, 0x100403);
    panel_colours();
    nx_map_free();
    w32(MAP_AT, 0); w16(MAP_AT + 2u, 0xffff); w16(MAP_AT + 4u, 0xffff);
    nx_saving_allowed();
}

/* 06028D6C: the map of a level, SMAPnn.BIN. */
void nx_map_load(u32 n)
{
    static const char name[] = "SMAPnn.BIN";
    u32 t = nx_push(16), at = r32(PART + 4u), i, p;
    if (r32(MAP)) nx_failed();
    for (i = 0; i < sizeof name; i++) w8(t + i, (u32)name[i]);
    w8(t + 4u, '0' + n / 10u % 10u); w8(t + 5u, '0' + n % 10u);
    if (r32s(nx_file_load(t, at)) < 0) nx_failed();
    nx_pop(16);
    w32(MAP_TILES, r32(0x06079af8u) + 0x3100u);
    nx_copy(r32(MAP_TILES), r32(at + 0x18u) + at, r32(at + 0x1cu));
    p = r32(at + 0x10u) + at;
    w16(p + 6u, 0x80ff);
    nx_layer_colours(0, p, 0x300, 0x100);
    p = nx_low_take(r32(at + 12u));
    w32(MAP, p);
    if (!p) { nx_failed(); return; }
    nx_copy(p, r32(at + 8u) + at, r32(at + 12u));
}

/* 06028E18 */
void nx_map_free(void) { if (r32(MAP)) { nx_low_give(r32(MAP)); w32(MAP, 0); } }

/* ---- pieces ---- */

/* 06028E34: a picture {number, -, x, y} over the view. */
void nx_picture_over(u32 cmd, u32 d)
{ nx_cmd_sprite(cmd, 0, 0xa0, 0x6000, (u32)r16s((u32)r16s(d) * 2u + r32(BUTTONS)), d + 4u, 0xffff); }

/* 06028EBC: the same, grown around its middle. */
void nx_picture_grown(u32 cmd, u32 d, s32 scale)
{
    u32 p = nx_picture(r16s(d)), t = nx_push(8);
    s32 more = sx((u32)(r16s(p) * scale) >> 16) - r16s(p);
    (void)cmd;                                       /* the original always uses list 1F0 */
    w16(t, (u32)(r16s(d + 4u) - half16(more))); w16(t + 4u, (u32)(sx((u32)more) + r16s(p)));
    more = sx((u32)(r16s(p + 2u) * scale) >> 16) - r16s(p + 2u);
    w16(t + 2u, (u32)(r16s(d + 6u) - half16(more))); w16(t + 6u, (u32)(r16s(p + 2u) + sx((u32)more)));
    nx_cmd_scaled(0x1f0, 0x500, 0xa0, 0x6000, (u32)r16s((u32)r16s(d) * 2u + r32(BUTTONS)), t, 0xffff);
    nx_pop(8);
}

static void outline(u32 cmd, u32 colour, s32 x0, s32 y0, s32 x1, s32 y1)
{
    u32 t = nx_push(16);
    w16(t, (u32)x0); w16(t + 2u, (u32)y0); w16(t + 4u, (u32)x1); w16(t + 6u, (u32)y0);
    w16(t + 8u, (u32)x1); w16(t + 10u, (u32)y1); w16(t + 12u, (u32)x0); w16(t + 14u, (u32)y1);
    nx_cmd_polyline(cmd, 0xe0, colour, t, 0xffff);
    nx_pop(16);
}

/* 06028F58: the outline of a box. */
void nx_outline(u32 cmd, u32 colour, u32 r)
{ outline(cmd, (u32)sx(colour | 0x7000u), r16s(r), r16s(r + 2u), r16s(r + 4u) - 1, r16s(r + 6u) - 1); }

/* 060292E0: the place of a picture made empty. */
void nx_picture_blank(u32 d)
{
    u32 p = nx_picture(r16s(d));
    nx_fill_at((u32)r16s(d + 6u) * 0x200u + (u32)r16s(d + 4u) + 0x25e00000u, 0, r16s(p), r16s(p + 2u));
}

/* 06029310: a part of the map, w by h squares around the party. */
void nx_map_part(s32 w, s32 h, u32 r)
{
    u32 tiles = (r32(MAP_TILES) & 0xfffffu) >> 5, party = r32(PLACE_AT), from, to;
    s32 x = r16s(party), y = r16s(party + 2u), i, k, left = sdiv(r16s(r), 8), top = sdiv(r16s(r + 2u), 8);
    for (k = 0; k < h; k++) {
        from = (u32)(k * 0xa0 + ((y - h / 2 + 6) * 0x50 + 8 + (x - w / 2)) * 2) + r32(MAP);
        to = (u32)(sx((u32)left) * 4 + (sx((u32)top) + k) * 0x100) + FRONT;
        for (i = 0; i < w; i++, from += 2u, to += 4u)
            w32(to, ((0x20300000u | (r16u(from) & 0xc000u) << 16 | (r16u(from) & 0x3fffu)) + tiles) | 0x10000000u);
    }
    w16(MAP_AT + 2u, r16u(party)); w16(MAP_AT + 4u, r16u(party + 2u));
}

/* 06029412: the large map, or the small one below the view. */
void nx_map_draw(u32 small)
{
    if (small) nx_map_part(16, 11, 0x060480d8u);
    else nx_map_part(sdiv(r16s(BOXES + 4u) - r16s(BOXES), 8), sdiv(r16s(BOXES + 6u) - r16s(BOXES + 2u), 8), BOXES);
}

/* 06029482: no map. */
void nx_map_blank(void)
{
    u32 t = nx_push(8), i;
    for (i = 0; i < 4u; i++) w16(t + i * 2u, (u32)sdiv(r16s(0x060480d8u + i * 2u), 8));
    nx_tile_box(t, TILE);
    nx_pop(8);
}

/* 060294E2: health, stamina and mana of a champion. */
void nx_life_bars(s32 n)
{
    u32 t = nx_push(8 + BAR), r = BOXES + 0x28u, c = nx_champion(n), i;
    s32 step = sx(r16u(BOXES + 0x30u) - r16u(r));
    nx_copy(t, r, 8);
    add16(t, (u32)n * 0x40u); add16(t + 4u, (u32)n * 0x40u);
    for (i = 0; i < 3u; i++) {
        bar(t + 8u, r32s(c + i * 8u), r32s(c + i * 8u + 4u), t, full_colour((u32)n), rest_colour((u32)n), 0);
        add16(t, (u32)step); add16(t + 4u, (u32)step);
    }
    nx_pop(8 + BAR);
}

/* 060295B8: food and water of the leader. */
void nx_food_bars(void)
{
    u32 t = nx_push(BAR), c = CHAMPIONS + (u32)sx(r16u(LEADER + 2u) * SIZE);
    bar(t, r16s(c + 0x18u) + 0x400, 0xc00, 0x06047da8u, 7, 6, 0);
    bar(t, r16s(c + 0x1au) + 0x400, 0xc00, 0x06047db0u, 5, 4, 0);
    nx_pop(BAR);
}

/* 0602961A: an item with its name. */
void nx_item_line(u32 item, u32 at)
{
    u32 t = nx_push(0x140), name = nx_item_name((u32)r16s(item)), text = t + 0x100u;
    if (!name) { nx_fill(text, 5, 12); w8(text + 12u, 0); }
    else nx_text_copy(text, name);
    nx_item_tile(t, item);
    nx_blit(nx_pixel(r16s(at), r16s(at + 2u)), t, 0x10, 0x10);
    add16(at, 0x10);
    nx_draw_text_at(at, text);
    add16(at, (u32)-0x10);
    nx_pop(0x140);
}

/* ---- the panel about a champion or an item ---- */

static void page_combo(u32 at)
{
    u32 t = nx_push(4), item = CHAMPIONS + (u32)sx(r16u(LEADER + 2u) * SIZE) + WEAPON, k, text;
    nx_picture_draw(0x06047798u);
    if (r16s(item) < 0) { w16(t, 0xf); item = t; }
    if (r16s(item) >= 0) {
        s32 number_ = r16s(item);
        nx_item_line(item, at);
        add16(at + 2u, 0x14); add16(at, 0x14);
        for (k = 0; k < 3u; k++) {
            if (nx_attack(r32(LEADER), (s32)k)) {
                text = nx_text(0, r16s(k * 2u + (u32)number_ * 0x28u + r32(ITEMS) + 0x1cu));
                if (text) nx_draw_text_at(at, text);
            }
            add16(at + 2u, 0x10);
        }
    }
    nx_pop(4);
}

static void page_powers(void)
{
    u32 t = nx_push(0x48), plain = t, text = t + 0x24u, i, at, p = CHAMPIONS + 0x5du + (u32)sx(r16u(LEADER + 2u) * SIZE);
    nx_picture_draw(0x060477a8u);
    for (i = 0; i < 6u; i++, p += 3u) {
        s32 now = r8u(p + 1u), base = r8u(p);
        at = 0x06047e00u + i * 8u;
        w16(nx_text_settings_now(), now < base ? 3u : now > base ? 1u : 0u);
        number(plain, now);
        nx_text_letters(text, plain);
        nx_draw_text(r16s(at), r16s(at + 2u), text);
        w16(nx_text_settings_now(), 0);
        w8(plain, '/'); number(plain + 1u, base);
        nx_text_letters(text, plain);
        nx_draw_text(r16s(at) + 0x12, r16s(at + 2u), text);
    }
    nx_pop(0x48);
}

static void page_skills(void)
{
    u32 t = nx_push(8 + BAR), i;
    nx_picture_draw(0x060477b8u);
    w16(t + 4u, r16u(0x06047e58u)); w16(t + 6u, r16u(0x06047e5au));
    for (i = 0; i < 4u; i++) {
        u32 n = r32(LEADER), rest = r8u(PARTY + 0x31u);
        s32 v;
        w8(PARTY + 0x31u, 0);
        v = nx_skill(n, i | 0x8000u);
        if (v >= 0x11) v = 0x10;
        w8(PARTY + 0x31u, rest);
        if (v != 1) { w16(t, r8u(0x06048578u + (u32)(v - 1))); nx_picture_draw(t); }
        bar(t + 8u, v - 1, 15, 0x06047e38u + i * 8u, full_colour(n), rest_colour(n), 1);
        add16(t + 6u, 0xf);
    }
    nx_pop(8 + BAR);
}

static void page_item(u32 at)
{
    enum { SEEN = 0x06079868 };
    u32 t = nx_push(0x48), item = t, plain = t + 4u, text = t + 0x24u, about, weight;
    nx_picture_draw(0x06047998u);
    if (r8u(SEEN + 1u) != 0xffu) {
        w16(item, r16u(SEEN)); w16(item + 2u, r16u(SEEN + 4u));
        nx_item_line(item, at);
        add16(at + 2u, 0x10);
        about = nx_item_about((u32)r16s(item));
        if (about) nx_draw_text_at(at, about);
        if (r16s(SEEN + 2u)) {
            w8(plain, 'x');
            nx_text_two(plain + 1u, r16s(SEEN + 2u));
            nx_text_letters(text, plain);
            w16(at, r16u(0x060480ccu) - 0x12u); w16(at + 2u, r16u(0x060480cau));
            nx_draw_text_at(at, text);
        }
        weight = nx_item_weight(item);
        w16(at, r16u(0x060480c8u) + (weight < 100u ? 0x30u : 0x38u));
        w16(at + 2u, r16u(0x060480cau) + 0x34u);
        nx_text_load(plain, (s32)weight);
        nx_text_letters(text, plain);
        nx_draw_text_at(at, text);
    }
    nx_pop(0x48);
}

/* 060296D8: the panel to the right: 0 food, 1 weapon, 2 powers, 3 skills,
 * 4 item in the hand, 5 help on a menu. */
void nx_page_draw(s32 page)
{
    enum { R = 0x06047dc0 };
    u32 t = nx_push(20 + 12 + 8), at = t + 36u, bits, old_target, old_text, text;
    s32 w = r16s(R + 4u) - r16s(R), h = r16s(R + 6u) - r16s(R + 2u);
    bits = nx_high_cleared((u32)(w * (h + 6)));
    w32(t, bits); w32(t + 4u, (u32)w); w32(t + 8u, (u32)w); w32(t + 12u, (u32)h);
    w16(t + 16u, (u32)-r16s(R)); w16(t + 18u, (u32)-r16s(R + 2u));
    old_target = nx_target(t);
    nx_copy(at, 0x060480c8u, 4);
    nx_text_reset(t + 20u);
    nx_copy(t + 28u, 0x060480c8u, 8);
    old_text = nx_text_settings(t + 20u);
    nx_copy(at, 0x060480c8u, 4);
    if (!r32(0x06079b24u) && page) {
        nx_tile_portrait(4, 0x12, r32s(LEADER));
        nx_tile_box(0x0604b5b6u, TILE);
    }
    w32(0x06079b24u, (u32)page);
    switch (page) {
    case 0: nx_picture_draw(0x06047778u); nx_food_bars(); nx_tile_portrait(4, 0x12, r32s(LEADER)); break;
    case 1: page_combo(at); break;
    case 2: page_powers(); break;
    case 3: page_skills(); break;
    case 4: page_item(at); break;
    case 5:
        if (r16s(0x0607986eu) > 0x18) nx_failed();
        nx_picture_draw(0x060479f0u);
        text = nx_text(3, r16s(0x0607986eu));
        if (text) nx_draw_text_at(at, text);
        break;
    default: break;
    }
    nx_text_settings(old_text);
    nx_target(old_target);
    nx_blit((u32)r16s(R + 2u) * 0x200u + (u32)r16s(R) + 0x25e00000u, bits, w, h);
    nx_high_give(bits);
    nx_pop(20 + 12 + 8);
}

/* ---- spell letters ---- */

/* 0602A0F4 */
u32 nx_letters_closed(void) { nx_event_send(0x15, 1, 0); return 1; }

/* 0602A106: open the letters of the leader. */
void nx_letters_open(void)
{
    u32 m;
    if (!r16u(PARTY) || r32(LETTERS_ON)) return;
    m = nx_menu_open(0x0604b780u, 0, 0x0602a242u, 3);
    w32(m + 0x60u, 0x0602a0f4u);
    w32(m, r32(m) & ~0x10u);
    w32(0x06079b18u, r32(SCREEN)); w32(SCREEN, 2);
    w32(LETTERS_MENU, m);
    add_bits(REDRAW, 0xc0);
    w32(LETTERS_ON, 1);
}

/* 0602A1CC: close them. */
void nx_letters_close(void)
{
    u32 before;
    if (!r32(LETTERS_ON)) return;
    nx_event_mode_back();
    before = r32(0x06079b18u);
    w32(0x06079b18u, r32(SCREEN)); w32(SCREEN, before);
    w32(REDRAW, r32(REDRAW) & ~0x80u);
    nx_menu_back();
    if (r32(OPEN)) add_bits(REDRAW, 0xa6);
    add_bits(REDRAW, 0x40);
    w32(LETTERS_ON, 0); w32(LETTERS_MENU, 0);
}

/* 0602A242: a choice among the letters: 0..5 a letter, 6 cast or the last
 * spell, 7 take one back. */
void nx_letters_choose(u32 m, s32 what)
{
    u32 c = leader(), word = c + LETTERS, i;
    s32 n = r8s(c + LETTER_COUNT), cost;
    if (what == 6) what = n ? 9 : 8;
    add_bits(REDRAW, 0x40);
    if (what < 6) {
        if (!nx_mana(c, -nx_letter_cost(c, n, what))) return;
        w8(word + (u32)n, (u32)(n * 6 + what - 0x26));
        if (n == 3) return;
        n++;
        add_bits(c + CHANGED, 0x400000);
    } else if (what == 7) {
        if (!n) return;
        if (n != 3 || r8u(word + 3u) == 0x80u) n--;
        if (!nx_mana(c, nx_letter_cost(c, n, (s32)r8u(word + (u32)n) - n * 6 - 0xda))) return;
        w8(word + (u32)n, 0x80);
        add_bits(c + CHANGED, 0x400000);
    } else if (what == 8) {
        nx_fill(word, 0x80, 5);
        for (n = 0, cost = 0, i = 0; i < 5u && r8u(c + LAST_LETTERS + i) != 0x80u; i++, n++) {
            w8(word + i, r8u(c + LAST_LETTERS + i));
            cost += nx_letter_cost(c, n, (s32)r8u(word + i) - n * 6 - 0xda);
        }
        if (!nx_mana(c, -cost)) { nx_fill(word, 0x80, 5); w8(c + LETTER_COUNT, 0); return; }
        if (n > 2) n = 3;
        add_bits(c + CHANGED, 0x400000);
    } else if (what == 9) {
        nx_event_send(0x20, 0, 0);
        w32(m + 4u, 0x0604b780u);
        w8(c + LETTER_COUNT, 0);
        add_bits(c + CHANGED, 0x400000);
        return;
    }
    w32(m + 4u, (u32)n * 0x20u + r32(m + 0x20u));
    w8(c + LETTER_COUNT, (u32)n);
}

/* 0602A234 */
void nx_letters_key(s32 key) { nx_letters_choose(r32(MENU), key); }

/* ---- champions ---- */

/* 0602A452: health, stamina and mana in numbers. */
void nx_life_numbers(u32 c, u32 r)
{
    u32 t = nx_push(16), i;
    for (i = 0; i < 3u; i++, r += 8u) {
        u32 p = number(t, r32s(c + i * 8u));
        w8(p, '/'); number(p + 1u, r32s(c + i * 8u + 4u));
        nx_text_tiles(t, t);
        tile_text(sdiv(r16s(r), 8), sdiv(r16s(r + 2u), 8), t);
    }
    nx_pop(16);
}

static void picture_moved(u32 t, u32 d, s32 dx) { nx_copy(t, d, 8); add16(t + 4u, (u32)dx); }

/* The page of one champion while the stock of the party is open. */
static u32 stock_rows(u32 n, u32 t)
{
    s32 kind = r32s(HELP);
    if (kind == 4) nx_picture_draw(n * 8u + 0x060477c8u);
    else if (kind == 6) nx_picture_draw((n + 6u) * 8u + 0x06047870u);
    else if (kind == 8) nx_picture_draw(n * 8u + 0x06047bc0u);
    (void)t;
    return kind == 4 || kind == 6 || kind == 8 ? TILE : 0;
}

static void stock_bars(u32 n, u32 c, u32 t)
{
    u32 full = full_colour(n), rest = rest_colour(n), i;
    if (r32(HELP) == 6u) {
        bar(t, r16s(c + 0x18u) + 0x400, 0xc00, (n * 2u + 4u) * 8u + 0x06047f40u, 7, 6, 1);
        bar(t, r16s(c + 0x1au) + 0x400, 0xc00, (n * 2u + 5u) * 8u + 0x06047f40u, 5, 4, 1);
    } else if (r32(HELP) == 4u) {
        for (i = 0; i < 3u; i++)
            bar(t, r32s(c + i * 8u), r32s(c + i * 8u + 4u), (n + 5u + i * 4u) * 8u + 0x06047e68u, full, rest, 0);
        bar(t, r16s(c + 0x18u) + 0x400, 0xc00, (n + 0x11u) * 8u + 0x06047e68u, full, rest, 0);
        bar(t, r16s(c + 0x1au) + 0x400, 0xc00, (n + 0x15u) * 8u + 0x06047e68u, full, rest, 0);
    }
}

static void names(u32 n, u32 c)
{
    u32 r;
    s32 off = 1;
    tile_text((s32)n * 8 + 2, 1, c + NAME);
    if (!r32(OPEN)) {
        if (r32(SCREEN) == 4u) tile_text(0x12, 6, nx_champion(r32s(ONE) - 1) + NAME);
        return;
    }
    if (r32(LEADER) == n) tile_text(0x12, 6, c + NAME);
    switch (r32s(HELP)) {
    case 4: r = (n + 1u) * 8u + 0x06047e68u; off = 0; break;
    case 6: r = (n + 6u) * 8u + 0x06047874u; break;
    case 8: r = n * 8u + 0x06047bc4u; break;
    default: return;
    }
    tile_text(sdiv(r16s(r), 8) + off, sdiv(r16s(r + 2u), 8) + (off && r32(HELP) == 8u), c + NAME);
}

/* 0602A53C: a champion at the top of the screen, and on the open page. */
void nx_champion_draw(s32 n, s32 ticks)
{
    u32 c = nx_champion(n), what = r32(c + CHANGED), t, r, i;
    s32 dx = sx((u32)n << 6), col = n * 8 + 1;
    if (r32(SCREEN) == 5u) return;
    t = nx_push(BAR + 12);
    if (r8s(c + 0x33u)) {                            /* a mark that rises */
        s32 up;
        w8(c + 0x33u, (u32)(r8s(c + 0x33u) - (s32)(int8_t)ticks));
        if (r8s(c + 0x33u) < 1) w8(c + 0x33u, 0);
        up = 0x7f - r8s(c + 0x33u);
        if (up < 0) up += 3;
        picture_moved(t, 0x060476e0u, dx);
        w16(t + 6u, (u32)(r16s(0x060476e6u) - (up >> 2)));
        nx_picture_over(0x1ef, t);
    }
    if ((what & 0x2000000u) && !r32(OPEN) && r32(SCREEN) != 4u) {
        r = ((u32)n + 0x13u) * 8u + BOXES;
        set_box(t, r16s(r), r16s(r + 2u) - 8, r16s(r + 4u) + 8, r16s(r + 6u));
        nx_clear_box(t);
        nx_back_blank(9, sdiv(r16s(t), 8), sdiv(r16s(t + 2u), 8));
    }
    if (what & 0x800000u) nx_back_blank(n + 1, col, 0);
    if (what & 0x1000u) what |= r32(OPEN) ? 0x5500180u : 0x5508100u;
    if (what & 0x4000000u) nx_back_piece(n + (r32s(LEADER) == n ? 1 : 5), col, 0);
    if (what & 0x100000u) {
        set_box(t + 8u, r16s(0x06047d48u) + dx, r16s(0x06047d4au), 0, 0);
        for (i = 0; i < 2u; i++) {
            if (r16s(c + WORN + i * 4u) == -1) { w16(t, 0x33u + i); nx_copy(t + 4u, t + 8u, 4); nx_picture_draw(t); }
            else nx_item_tile_at(t + 8u, c + WORN + i * 4u);
            add16(t + 8u, 0x10);
        }
    }
    if (!r32(c)) {
        if (what & 0x1000u) {
            nx_life_bars(n);
            picture_moved(t, 0x06047788u, dx);
            nx_picture_draw(t);
            tile_text(n * 8 + 2, 1, MIRROR);
        }
        goto done;
    }
    if (r32s(LEADER) == n && r32s(ONE) - 1 != n) {
        if (r32(OPEN) && r32(HELP) == 6u) nx_outline(0x180, 0x83, r32((u32)n * 8u + 0x0604b824u));
        nx_outline(0x180, 0x83, r32(r8u(c + FACE) * 8u + 0x0604b828u));
        nx_picture_over(0x181, ((u32)n + 12u) * 8u + FRAMES);
    }
    if (what & 0x1000000u) {                         /* shields */
        static const u32 at[3] = { 0x06047d38u, 0x06047d30u, 0x06047d28u };
        s32 w = sx(r16u(at[0] + 4u) - r16u(at[0])), h = sx(r16u(at[0] + 6u) - r16u(at[0] + 2u));
        u32 on[3];
        on[0] = r16s(PARTY + 0x18u) ? 0xffffff82u : 0;
        on[1] = r16s(PARTY + 0x1au) ? 0xffffff81u : 0;
        on[2] = r16s(PARTY + 0x16u) || r16s(c + 40u) ? 0xffffff80u : 0;
        for (i = 0; i < 3u; i++)
            nx_fill_at((u32)(sx(r16u(at[i]) + (u32)dx) + r16s(at[i] + 2u) * 0x200) + 0x25e00000u, on[i], w, h);
    }
    if ((what & 0x80000u) && r32(OPEN)) what |= stock_rows((u32)n, t);
    if (what & 0x400000u) nx_life_bars(n);
    if (what & 0x100u) {
        what |= 0x40000u;
        if (!r32(OPEN)) {
            if (r32(SCREEN) == 4u) { nx_life_numbers(nx_champion(r32s(ONE) - 1), 0x060481f0u); what |= TILE; }
        } else if (r32(HELP) == 8u) { nx_life_numbers(c, (u32)n * 0x18u + 0x06048180u); what |= TILE; }
    }
    if ((what & 0x8000u) && !r32(OPEN) && r32(SCREEN) != 4u) {
        r = ((u32)n + 0x13u) * 8u + BOXES;
        nx_back_piece(r32s(LEADER) == n ? 9 : 10, sdiv(r16s(r), 8), sdiv(r16s(r + 2u), 8) - 1);
        if (r16s(c + WEAPON) == -1) nx_clear_box(r); else nx_item_tile_at(r, c + WEAPON);
        nx_copy(t + 4u, ((u32)n + 1u) * 8u + BOXES, 4);
        if (r8s(c + COMBO) < 1) { w16(t, r8u(0x0604b820u)); nx_picture_blank(t); }
        else { w16(t, r8u(0x0604b820u + (u32)(r8s(c + COMBO) - 1))); nx_picture_draw(t); }
        what |= 0x200000u;
    }
    if ((what & 0x200000u) && !r32(OPEN) && r32(SCREEN) != 4u)
        bar(t, r16s(c + 0x36u), r16s(c + 0x38u), ((u32)n + 15u) * 8u + BOXES, full_colour((u32)n), rest_colour((u32)n), 0);
    if ((what & 0x40000u) && r32(OPEN)) stock_bars((u32)n, c, t);
    if (what & TILE) names((u32)n, c);
    if (r32(OPEN) && r32(HELP) == 4u) {
        if (r8s(c + HARM)) nx_picture_over(0x1f0, ((u32)n + 4u) * 8u + 0x060477c8u);
        if (r8s(PARTY + 0x30u) == n) nx_picture_over(0x1f0, ((u32)n + 12u) * 8u + 0x060477c8u);
        else if (r8s(PARTY + 0x31u)) nx_picture_grown(0x1f0, ((u32)n + 8u) * 8u + 0x060477c8u, r32s(PULSE));
    }
done:
    w32(c + CHANGED, 0);
    nx_pop(BAR + 12);
}

/* 06034CE8: the pointer with what it carries. Its layer comes last. */
void nx_pointer_draw(void)
{
    enum { HAND = 0x060645c8, LAST = 0x7fffffff };
    u32 t, at;
    if (!r32(0x0607fb60u)) return;
    t = nx_push(16); at = t + 8u;
    if (r32(0x0607fb7cu)) {
        w32(t, 0); w16(t + 4u, 0x13f); w16(t + 6u, 0xdf);
        nx_cmd_user_clip(LAST, t);
        w32(t, 0);
        nx_cmd_origin(LAST, t);
        w16(at, r16u(HAND)); w16(at + 2u, r16u(HAND + 4u));
        nx_sprite_colours(LAST, 0, r16u(HAND + 0x18u), r16u(HAND + 0x1au), r16u(HAND + 0x10u), at, 0xffff);
        if (r8u(HAND + 0x35u))
            nx_sprite_colours(LAST, 0, r16u(HAND + 0x18u), r16u(HAND + 0x38u), r8u(HAND + 0x35u), at, 0xffff);
    }
    nx_pop(16);
}

/* ---- the whole screen, every frame ---- */

static u32 item_clut(u32 item) { return r8u((u32)r16s(item * 0x28u + r32(ITEMS) + 0x14u) * 2u + r32(ITEMS + 8u)) * 0x10u + 0x6170u; }
static u32 item_texture(u32 item) { return r8u((u32)r16s(item * 0x28u + r32(ITEMS) + 0x14u) * 2u + r32(ITEMS + 8u) + 1u); }

static void back_pieces_blank(void)
{
    s32 n, x;
    for (n = 1, x = 1; x < 0x21; n += 2, x += 16) { nx_back_blank(n, x, 0); nx_back_blank(n + 1, x + 8, 0); }
}

/* What a champion wears, on the doll. */
static void worn_draw(u32 c, u32 cmd)
{
    u32 i;
    for (i = 0; i < 7u; i++) {
        s32 item = r16s(c + WORN + i * 4u);
        u32 at = i * 8u + 0x06047ff8u;
        if (item != -1) {
            u32 tex = item_texture((u32)item);
            if (item == 0x42) tex += (r16u(c + WORN + i * 4u + 2u) & 15u) >> 2;
            nx_sprite_colours(cmd, 0, TILE, item_clut((u32)item), tex, at, 0xffff);
        }
        if (r8u(0x0604b5c6u + i) & r16u(c + WOUNDS)) {
            at = (u32)(r8s(0x0604b5cdu + i) * 8) + 0x06047ff8u;
            outline(cmd, 0x7033, r16s(at), r16s(at + 2u), r16s(at) + 15, r16s(at + 2u) + 15);
        }
    }
}

static void one_champion(u32 t, s32 ticks)           /* the page of a mirror */
{
    u32 c = nx_champion(r32s(ONE) - 1), i;
    nx_picture_draw(0x06047c08u); nx_picture_draw(0x06047c28u); nx_picture_draw(0x06047c00u); nx_picture_draw(0x06047c30u);
    nx_tile_portrait(5, 8, r32s(ONE) - 1);
    nx_copy(t, 0x06048250u, 4);
    for (i = 0; i < 3u; i++) { nx_item_tile_at(t, 0x06080974u + i * 4u); add16(t, 0x10); }
    add_bits(c + CHANGED, TILE);
    nx_champion_draw(r32s(ONE) - 1, ticks);
    add_bits(REDRAW, 0x100000);
}

static void party_faces(u32 t)
{
    enum { TURNS = 0x06047b30 };
    u32 i, n = r16u(PARTY), c, inside = r32(OPEN) && r32(HELP) == 1u;
    set_box(t, r16s(0x060476f4u), r16s(0x060476f6u), r16s(0x060476f4u) + 0x20, r16s(0x060476f6u) + 0x20);
    nx_fill_box(t, 0);
    if (inside) {
        set_box(t, r16s(TURNS + 0x3cu), r16s(TURNS + 0x3eu), r16s(TURNS + 0x3cu) + 0x20, r16s(TURNS + 0x3eu) + 0x20);
        nx_fill_box(t, 0xf);
    }
    if (r32(SCREEN) == 4u) n++;
    for (i = 0, c = CHAMPIONS; i < n; i++, c += SIZE) {
        if (!r32(c)) continue;
        w16(t, r16u((i + (r8u(PARTY + 0x1eu) ? 8u : 4u)) * 8u + FRAMES));
        nx_copy(t + 4u, (r8u(c + FACE) + 4u) * 8u + FRAMES + 4u, 4);
        nx_picture_draw(t);
        if (inside) {
            w16(t, r16u((i + 7u) * 8u + TURNS));
            nx_copy(t + 4u, (r8u(c + FACE) + 7u) * 8u + TURNS + 4u, 4);
            nx_picture_draw(t);
        }
    }
}

static void letters_draw(u32 c, u32 t)
{
    nx_copy(t, FRAMES, 8);
    w16(t, r16u(LEADER + 2u) + 0x40u);
    if (r32(SCREEN) == 2u || r8u(c + LETTERS) != 0x80u) {
        nx_picture_draw(t);
        tile_text(0x21, 0x11, c + LETTERS);
        if (r32(LETTERS_MENU)) w32(r32(LETTERS_MENU) + 4u, (u32)(r8s(c + LETTER_COUNT) * 0x20) + r32(r32(LETTERS_MENU) + 0x20u));
    } else {
        nx_picture_blank(t);
        tile_text(0x21, 0x11, MIRROR);
    }
}

static void load_draw(void)
{
    u32 t = nx_push(16), colour = nx_party_slow() & 3u;
    nx_text_load(t, r32s(0x060800ccu)); nx_text_tiles(t, t); nx_tile_text(0x20, 6, t, colour);
    nx_text_load(t, (s32)(nx_party_limit() & 0xffffu)); nx_text_tiles(t, t); nx_tile_text(0x20, 7, t, colour);
    nx_pop(16);
}

static void page_frame(void)                         /* bit 2: the frame of the open page */
{
    enum { P = 0x06047bc0 };
    if (r32s(HELP) < 8) {
        u32 d = r32(HELP) * 12u + 0x060483acu, list = r32(d + 4u);
        for (; r16s(list) >= 0; list += 2u) nx_picture_draw((u32)(r16s(list) * 8) + r32(d));
    } else {
        nx_picture_draw(P + 0x20u);
        nx_clear_box(0x060481e0u);
        nx_picture_draw(P + (r16u(0x060800f2u) & 2u ? 0x28u : 0x30u));
        nx_redraw_champions(0x100);
    }
}

/* 0602AF2C: draw what has changed. */
void nx_panel_draw(s32 ticks)
{
    u32 cmd = 0x180, c, t, i, page, party = r32(PLACE_AT), list, text;
    s32 v, open, screen;
#define WANT(bits) (r32(REDRAW) & (bits))
    if (r32(0x06079e10u) && nx_title_state() != 6) return;
    if (r16s(MAP_AT + 2u) != r16s(party) || r16s(MAP_AT + 4u) != r16s(party + 2u)) add_bits(REDRAW, 0x80000);
    w32(PULSE, (u32)(nx_sin(r32(0x0604b98cu) << 9) / 8 + 0x11000));
    c = leader();
    nx_cmd_user_clip(cmd, 0x0604b95cu);
    nx_cmd_origin(cmd++, 0x0604b95cu);
    t = nx_push(16);
    if (WANT(0x20000u)) {
        nx_rect(0, 0, 0x28, 6, t); nx_tile_box(t, TILE);
        nx_rect(0, 0, 0x13f, 0x30, t); nx_clear_box(t);
        back_pieces_blank();
    }
    if (WANT(1u)) {
        nx_tile_box(0x0604b5beu, TILE);
        if (r32(SCREEN) == 5u) {
            nx_rect(0, 0, 0x13f, 0x30, t); nx_clear_box(t);
            w16(t + 4u, 0x28); w16(t + 6u, 6);
            nx_tile_box(t, TILE);
        } else nx_fill(nx_pixel(r16s(0x060480e8u), r16s(0x060480eau)), 0, 0x14bff);
    }
    if (WANT(0x40000u) && r32(0x06080964u)) {
        v = r32s(0x06080964u);
        set_box(t, (v - 1) * 0x40 + 8, 0, (v - 1) * 0x40 + 0x48, 0x30);
        nx_clear_box(t);
        nx_back_blank(v, (v - 1) * 8 + 1, 0);
        w32(0x06080964u, 0);
    }
    if (!r32(OPEN) && !nx_pointer_is_on() && r8u(0x060645dbu) == 1u) {
        i = r8u(0x060645dcu);
        nx_sprite_colours(cmd, 0, TILE, item_clut(i), item_texture(i), FRAMES + 0x84u, 0xffff);
    }
    if (!r32(OPEN) && WANT(0x400000u)) {
        if (!r32(0x060644e0u)) nx_picture_blank(0x060476e8u); else nx_picture_draw(0x060476e8u);
    }
    nx_harm_bar_draw(cmd, ticks);
    open = r32(OPEN) != 0; page = r32(HELP); screen = r32s(SCREEN);
    if (WANT(2u)) {
        if (open && page == 3u) nx_back_blank(0, 0, 6);
        else if (screen == 5) {
            for (list = 0x06047c40u; r16s(list) > -1; list += 8u) nx_picture_draw(list);
            nx_tile_portrait(2, 2, r32s(ONE) - 1);
        } else if (open || screen == 4) {
            nx_back_piece(0, 0, 6);
            set_box(t, 0x12, 9, 0x28, 0x1a); nx_tile_box(t, TILE);
            set_box(t, 0x8b, 0x30, 0x140, 0xd0); nx_clear_box(t);
            nx_redraw_champions(0x80000);
        } else {
            nx_back_blank(0, 0, 6);
            if (r16u(PARTY)) nx_picture_draw(FRAMES + 0x80u);
        }
    }
    if (WANT(0x400u)) {
        if (open || screen == 4) {
            for (list = 0x0604836cu; r32s(list) > -1; list += 4u) nx_picture_draw(r32(list) * 8u + 0x060479a8u);
            nx_redraw_champions(0x80000);
        } else if (r16u(PARTY)) nx_picture_draw(FRAMES + 0x80u);
    }
    if (WANT(0x4000u) && screen == 4) one_champion(t, ticks);
    if (open && WANT(4u)) page_frame();
    if (open && page == 1u && r16s(0x06079884u) > -1)
        nx_outline(0x1f0, 0x83, (u32)(r16s(0x06079884u) * 8) + 0x060480f8u);
    if (open || screen == 4) {
        u32 who = screen == 4 ? nx_champion(r32s(ONE) - 1) : c;
        if (page == 0u || screen == 4 || page == 6u || page == 5u || (page == 7u && !r32(LETTERS_ON))) worn_draw(who, cmd);
    }
    if (WANT(0x40u) && r16u(PARTY) && (!open || screen == 2)) letters_draw(c, t);
    if (open && WANT(0x200u)) load_draw();
    if (WANT(0x80u)) nx_menu_draw(r32(MENU));
    if (WANT(0x10u)) {
        if (screen == 4) {
            u32 before = r32(LEADER);
            w32(LEADER, r32(ONE) - 1u);
            nx_page_draw(r32s(ONE_HOW));
            w32(LEADER, before);
        } else if (screen != 5 && screen != 6) {
            if (!open && r16u(PARTY)) nx_picture_draw(FRAMES + 0x80u);
            else if (open && page != 3u) nx_page_draw(r16s(HOW));
        }
    }
    if (open) {
        if (WANT(0x800u)) { nx_picture_draw(0x06047860u); nx_map_blank(); }
        if (WANT(0x1000u)) { nx_clear_box(0x06047e68u); add_bits(REDRAW, 0x80000); }
    }
    if (WANT(0x100u) && (open || screen == 4 || screen == 6)) {
        u32 at = 0x060480e0u;
        if (page == 3u) { nx_picture_draw(0x06047cd8u); at = 0x06048340u; } else nx_clear_box(at);
        text = r32(HELP_TEXT) ? nx_text(1, r32s(HELP_TEXT)) : 0;
        if (text) nx_draw_text_at(at, text);
    }
    if (WANT(0x200000u)) { nx_map_blank(); back_pieces_blank(); }
    if (WANT(0x800000u)) nx_picture_draw(r32(0x06079898u) ? 0x06047c98u : 0x06047c90u);
    if (WANT(0x10000u) && r32(r32(WINDOW) + 0x50u)) nx_window_draw(r32(r32(WINDOW) + 0x50u), 1);
    if (r32(WINDOW)) nx_window_draw(r32(WINDOW), WANT(0x20u));
    if (!open || page != 3u) for (i = 0; i < r16u(PARTY); i++) nx_champion_draw((s32)i, ticks);
    if (WANT(0x100000u) && page != 3u) party_faces(t);
    if (r16s(0x06079af0u)) {                         /* a face that bobs */
        w16(0x06079af0u, r16u(0x06079af0u) - (u32)ticks);
        if (r16s(0x06079af0u) < 1) w16(0x06079af0u, 0);
        if (!open || screen == 2) {
            nx_copy(t, 0x06047758u, 8);
            w16(t, r16u((u32)(r16s(0x06079af2u) * 2) + 0x0604b5d4u));
            add16(t + 6u, (u32)(sx((u32)(nx_sin((u32)(r16s(0x06079af0u) << 11)) / 0x8000)) - 4));
            nx_picture_over(0x1f0, t);
        } else w16(0x06079af0u, 0);
    }
    if (page != 3u && open && !r16s(HOW) && r8s(c + HARM)) nx_picture_over(0x1f0, 0x06047780u);
    if (WANT(0x80000u) && screen != 4 && screen != 5 && screen != 6) {
        if (!r8u(PARTY + 0x10u)) nx_map_blank(); else nx_map_draw(1);
    }
    if (r8u(PARTY + 0x10u) && (!r8u(PARTY + 0x31u) || r8s(PARTY + 0x30u) != -1) && screen != 4 && screen != 5 && page != 3u) {
        u32 body = r32(PLACE_AT + 4u);
        w16(MAP_AT, r16u(body + 16u));
        nx_needle_draw(r16s(0x060480d8u) + 0x44, r16s(0x060480dau) + 0x2c, r16s(body + 16u), r16s(r32(BUTTONS) + 0x122u));
    }
    if (WANT(0x2000u)) {
        if (!open && page != 3u) nx_message_draw();
        else {
            u32 before;
            nx_text_reset(t); nx_copy(t + 8u, 0x06048338u, 8);
            before = nx_text_settings(t);
            nx_fill_box(0x06048338u, 0x76);
            nx_draw_text_at(0x06048338u, r32(MESSAGE));
            nx_text_settings(before);
        }
    }
    w32(REDRAW, r32(REDRAW) & 0x80u);
    if (cmd > 0x1efu) nx_failed();
    nx_pop(16);
    nx_sparks_run();
    nx_pointer_draw();
    w32(0x06079840u, 0);
#undef WANT
}

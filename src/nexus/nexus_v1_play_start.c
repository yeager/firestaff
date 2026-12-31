/* What the console's libraries and the game set up once: lists for the picture
 * processor, registers of the background layers, view (06084FF8, 060830A8,
 * 06037BD8, 06089038). The library routines are replaced by the values they
 * leave for this game's settings; the others are the game's own. */

#include "nexus_v1_play_internal.h"

enum { TOUCHED = 0x060961a4, SPRITES = 0x06096164, LAYERS = 0x06080af8, LAYER = 0x4c, LISTS = 0x0604be44 };

static void words(u32 a, const u32 *v, u32 n) { u32 i; for (i = 0; i < n; i++) w32(a + i * 4u, v[i]); }
#define WORDS(a, ...) do { static const u32 v_[] = { __VA_ARGS__ }; words(a, v_, sizeof v_ / 4u); } while (0)

/* 06084FF8, 060840B4, 06084274, 06084FBC, 060856FA: 320 by 224 dots, colour
 * memory of 2,048 colours, who may read the picture memory when. */
void nx_video_setup(void)
{
    u32 i;
    WORDS(0x06095274u, 0x25f80000u, 0x80000000u);
    WORDS(0x06095284u, 0x00000300u, 0xffff4444u, 0xffff5555u, 0x11ff5555u, 0x6632fff7u, 0x00070000u);
    for (i = 0; i < 4u; i++) w32(0x060952f0u + (i & 1u) * 4u + (i >> 1) * 16u, 0x10000);   /* scale 1 */
    w32(0x06095324u, 0x8003f800u);
    w32(0x060961acu, 0x4013c);
    w16(0x06097406u, 0x140); w16(0x06097408u, 0xe0);
    w32(0x060972b4u, 0x140); w32(0x060972b8u, 0xe0);
    WORDS(0x06097430u, 0x0000ffffu);
    WORDS(0x06097488u, 0x0000013fu, 0x00df0000u);
}

/* 060830A8, 060494E8: two command lists of 1,536 sprites and 192 colour
 * tables, and tables for sorting them in 1,024 steps. */
void nx_lists_setup(void)
{
    enum { SPRITES_N = 0x60, STEPS = 0x400, FREE = 0x06095248 };
    u32 i;
    WORDS(0x060951b4u, LISTS, STEPS, 0x200, 4);
    WORDS(0x060951d4u, LISTS + 0x8800u, LISTS + 0x2800u);
    WORDS(0x060951e0u, LISTS + 0xf000u, LISTS + 0x9000u);
    WORDS(0x060951ecu, 0x30e40000u, SPRITES_N, LISTS + 0xf800u);
    w32(0x06095200u, 0x25c00000);
    WORDS(0x06095208u, 0x25c00000u, 0x06040604u, 0x00600018u, 0x00c000c0u, 0x25c18720u, 0x30e40000u, 0x25c19f20u,
          0x33070000u, 0x25c00020u, 0x00040000u, 0x25c0c0a0u, 0x18140000u, 0x25c0c3a0u, 0x18740000u, 0x25c18420u,
          0x30840000u, 0x25c19f20u, 0x0000ffffu);
    nx_fill(LISTS + 0x8800u, 0xff, 0x800);
    nx_fill(LISTS + 0xf000u, 0xff, 0x800);
    w16(0x25c00000u, 0x8000);
    for (i = 0; i < STEPS; i++) w16(LISTS + i * 10u, 0);
    w32(FREE, 0x25c19f20u); w32(0x25c19f20u, 0); w16(0x25c19f24u, 0x3307);   /* the rest is for pictures */
}

/* 06089038, 06089644, 060116B0: the lists of the 3D view, grey tables, and how
 * the view turns, moves and fades with distance. */
void nx_view_setup(void)
{
    u32 i, k, grey = LISTS + 0xf800u;
    WORDS(0x060969acu, 0x06062d30u, 0x0605cef0u, 0x060615a0u, 0x0605b944u);
    WORDS(0x060969c0u, 0x06096880u, 0x060968ccu, 0x060968f8u, 0x06096924u, 0x06096954u);
    for (i = 0; i < 3u; i++) { w32(0x06096a04u + i * 20u, 0x10000); w32(0x06096a34u + i * 20u, 0x10000); }
    WORDS(0x06097040u, 0x10000, 0x06096a04u, 0x06096a04u, 0x00200000u, 0x06096a34u, 0x06096a34u);
    w32(0x06097058u, 1);
    WORDS(0x060970a0u, 0x0605b944u, 0x0605cef0u, 0x060615a0u, 0x06062d30u);
    w32(0x060970c0u, 0xfff60000u); w16(0x060970d0u, 0x200); w32(0x060970d8u, 5); w32(0x060970e0u, 2);
    WORDS(0x060970ecu, 0x100, 0x100, 0xfffc1800u, 0xfffc1800u, 0xffec0000u, 0xffffe667u, 0x20);
    w32(0x06097104u + 4u, grey + 0x100u); w32(0x0609710cu, grey + 0x200u);
    for (i = 0; i < 32u; i++) for (k = 0; k < 4u; k++) w16(grey + i * 8u + k * 2u, 0x8000u + i * 0x421u);
    w32(0x0604be30u, 0x20000000);
}

/* Films of the models. */
void nx_films_init(void) { nx_glows_boot(); }

/* 060281C2: two heaps and the two packs that always stay. */
void nx_heaps_init(u32 low, u32 low_size, u32 high, u32 high_size)
{
    w32(low, low); w32(0x060798bcu, low); w32(low + 4u, low_size >> 3);
    w32(high, high); w32(0x060798c0u, high); w32(high + 4u, high_size >> 3);
    nx_fill(0x060798c4u, 0, 0x18);
    nx_pack_load(0x0604735cu, 0, 1); nx_pack_load(0x06047368u, 1, 0);
}

static void layer(u32 n, u32 kind, u32 map)
{
    u32 p = LAYERS + n * LAYER, i;
    w8(p, 1); w8(p + 5u, 1);
    if (n == 0) { w8(p + 1u, 1); w8(p + 6u, 1); }
    if (n == 3) { w8(p + 2u, 1); w8(p + 5u, 0); w8(p + 8u, 1); w16(p + 10u, 0x2c); }
    for (i = 0; i < 4u; i++) w32(p + 12u + i * 4u, map);
    nx_layer_setup(kind, p);
    nx_priority(kind, r32(0x0604b94cu + n * 4u));
}

/* 06037BD8: a bitmap, two layers of tiles and one of letters. */
void nx_layers_init(void)
{
    static const u32 levels[8][2] = { {0x100,2}, {0x200,1}, {0x400,0}, {0x800,3}, {0x1000,4}, {0x2000,5}, {0x4000,6}, {0x8000,7} };
    u32 i, p;
    w32(0x06080c6cu, 0);
    nx_layers_wipe();
    w32(0x06079e14u, 0); w32(0x06080c50u, 0); w32(0x06080c54u, 0);
    for (i = 0; i < 8u; i++) nx_priority(levels[i][0], levels[i][1]);
    w16(SPRITES, 0x1536);                            /* sprite kind 6 with colour and window bits */
    for (i = 0, p = LAYERS; i < 4u; i++, p += LAYER) { nx_layer_clear(p); w32(0x06080c28u + i * 4u, 0); }
    layer(0, 4, 0x25e00000u);
    nx_fill(0x25e00000u, 0, 0x20000);
    layer(1, 8, 0x25e5c000u); nx_layer_wipe(1);
    layer(2, 0x10, 0x25e60000u); nx_layer_wipe(2);
    layer(3, 0x20, 0x25e7c000u);
    nx_clear(0x25e7c000u, 0x1000); nx_clear(0x25e7e000u, 0x20);
    w8(TOUCHED, r8u(TOUCHED) | 0x80u);
    w16(SPRITES + 10u, (r16u(SPRITES + 10u) & ~0x3fu) | 0x15u);
    nx_sprite_colour_mix(5, 1);
    w8(SPRITES + 29u, r8u(SPRITES + 29u) | 4u);
    nx_mix(0x100, 0); nx_mix(0x200, 0x10); nx_mix(0x400, 0x10); nx_mix(0x800, 0x10);
    w32(0x06079670u, 4); w32(0x06079794u, 0); w32(0x06079798u, 0x1c); w32(0x06079678u, 1);
    w32(0x06079680u, 0); w32(0x0607967cu, 0); w32(0x06079684u, 0); w32(0x06079688u, 6);
    nx_debug_layer();
    nx_message_layer(); nx_back_black();
    nx_colour_offset(0, 0x8011c, -0xff, -0xff, -0xff);
    nx_fill(0x06080c5cu, 0, 0x10);
    nx_cycle_colours(0);
    w16(0x06095278u, r16u(0x06095278u) | 0x8000u);
    w8(TOUCHED, r8u(TOUCHED) | 0x80u);
    w16(SPRITES + 14u, (r16u(SPRITES + 14u) & 0xfff3u) | 4u);
    nx_mix(8, 0x10);
    w16(SPRITES + 12u, r16u(SPRITES + 12u) | 0x140u);
    w32(0x06080c78u, nx_pack_part(0x50414c54u, 0, 1));
    w32(0x06080c7cu, nx_pack_part(0x50414c54u, 1, 0));
    nx_fill(0x06080ae4u, 0, 12);
}

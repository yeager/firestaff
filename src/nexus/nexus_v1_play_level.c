/* Memory blocks, disc files, unpacking of a level and what is remembered of
 * the levels already visited (iwa/loader.c, iwa/mapinit.c, iwa/overlay.c). */

#include "nexus_v1_play_internal.h"
#include "nexus_v1_play_platform.h"

enum { POOL = 0x06076410, LOW_POOL = 0x06074de8, HIGH_POOL = 0x060758fc, POOL_LIST = 0x114, BLOCK = 20,
       FILE_HANDLE = 0x06049cec, SECTOR = 0x0607892c, FILE_NAME = 0x06073a70,
       PROGRAM = 0x00200010, LEVEL_PROGRAM = 0x060792ac };

/* ---- movable memory blocks ---- */

static u32 pool(void) { return r32(POOL); }
static u32 block(s32 i) { return pool() + POOL_LIST + (u32)(sx((u32)i * BLOCK)); }

/* 0601DE04: empty the current pool. */
void nx_pool_reset(void)
{
    u32 p = pool();
    nx_fill(p + 0x14u, 0xffu, 0xb00u);
    w32(p + 4u, r32(p)); w16(p + 0x10u, 0); w16(p + 0x12u, 0); w32(p + 12u, 0);
}

/* 0601D760: two pools: one in high and one in low work memory. */
u32 nx_pools_init(u32 high, u32 high_size, u32 low, u32 low_size)
{
    w32(HIGH_POOL - 0xb14u, high); w32(LOW_POOL + 8u, high_size); w32(POOL, LOW_POOL); nx_pool_reset();
    w32(HIGH_POOL, low); w32(HIGH_POOL + 8u, low_size); w32(POOL, HIGH_POOL); nx_pool_reset();
    w16(0x06076414u, 0); w16(0x06076416u, 0);
    return 0;
}

/* 0601DFAC: unused block number. */
s32 nx_pool_number(void)
{
    s32 n;
    do {
        u32 p = pool();
        n = r16s(p + 0x12u);
        w16(p + 0x12u, (u32)n + 1u);
        if (r16s(p + 0x12u) > 0x7e) w16(p + 0x12u, 0);
    } while (r16s(pool() + 0x14u + (u32)n * 2u) != -1);
    return n;
}

/* 0601DE3E: append a block. */
u32 nx_pool_add(u32 owner, u32 state, u32 tag, u32 size)
{
    u32 p = pool(), room = 0, e, outside = 0;
    s32 n = r16s(p + 0x10u);
    if (n >= 0x80) return 1;
    if (!(owner & 0x80u)) {
        room = (u32)(((s32)size + 3) >> 2) * 4u;
        if (r32s(p + 8u) < (s32)(r32(p + 12u) + room)) return 2;
        add32(p + 12u, room);
    } else { owner &= 0x7fu; state = 0x10; outside = size; size = 0; }
    e = block(n);
    w16(e + 4u, tag); w32(e + 12u, size); w8(e, state); w8(e + 1u, owner);
    w16(e + 6u, (u32)nx_pool_number());
    if (state == 0x10u) w32(e + 16u, outside);
    w32(e + 8u, r32(p + 4u) - r32(p));
    add32(p + 4u, room);
    w16(p + 0x14u + (u32)r16s(e + 6u) * 2u, (u32)n);
    add16(p + 0x10u, 1);
    return 0;
}

static u32 choose_pool(s32 number)
{
    number = sx((u32)number);
    w32(POOL, number < 0x1000 ? (u32)LOW_POOL : (u32)HIGH_POOL);
    return (u32)(number < 0x1000 ? number : number - 0x1000);
}

/* 0601D796: reserve memory; returns its number or -1. */
s32 nx_reserve(u32 where, u32 tag, u32 size, u32 out)
{
    u32 e;
    w32(POOL, where & 0xffu ? (u32)HIGH_POOL : (u32)LOW_POOL);
    if (nx_pool_add(where, 1, tag, size) & 0xffu) return -1;
    e = block(r16s(pool() + 0x10u) - 1);
    w32(out, r32(pool()) + r32(e + 8u));
    return r16s(e + 6u) + (where & 0xffu ? 0x1000 : 0);
}

/* 0601DCF8: place of a block in the list. */
u32 nx_pool_find(u32 owner, u32 number, u32 out)
{
    u32 p = pool();
    s32 i, n = sx(number);
    if ((owner & 0xffu) == 0xffu) {
        i = r16s(p + 0x14u + (u32)n * 2u);
        if (i == -1) return owner;
    } else {
        for (i = 0; i < r16s(p + 0x10u); i++) {
            u32 e = block(i);
            if (r8u(e) == 0xffu) return 0xffu;
            if (r8u(e + 1u) != (owner & 0xffu)) continue;
            if (n == 0xff) { w8(e, r8u(e) | 1u); break; }
            if (r16s(e + 4u) == n) break;
        }
        if (i == r16s(p + 0x10u)) return 1;
    }
    if (r8u(block(i)) & 0x20u) return 2;
    if (r8u(block(i)) & 0x10u) return 3;
    w16(out, (u32)i);
    return 0;
}

/* 0601DC5E: address and size of a block. */
u32 nx_block_place(s32 number, u32 size, u32 where)
{
    u32 t = nx_push(4), r;
    number = (s32)choose_pool(number);
    r = nx_pool_find(0xffu, (u32)number, t) & 0xffu;
    if (r) { w32(size, r); nx_pop(4); return NX_NONE; }
    w32(size, r32(block(r16s(t)) + 12u));
    w32(where, r32(pool()) + r32(block(r16s(t)) + 8u));
    nx_pop(4);
    return 0;
}

/* 0601D92A: mark a block free. */
u32 nx_pool_mark(u32 owner, u32 number)
{
    u32 t = nx_push(4), r = nx_pool_find(owner, number, t) & 0xffu, e;
    s32 i = r16s(t);
    nx_pop(4);
    if (r == 1u || r == 0xffu) return NX_NONE;
    e = block(i);
    w8(e, r8u(e) | 0x20u);
    w16(pool() + 0x14u + (u32)r16s(e + 6u) * 2u, 0xffffu);
    return 0;
}

/* 0601D9B4: move the used blocks together. */
void nx_pool_pack(void)
{
    u32 p = pool(), end = r32(p + 4u) - r32(p), at = 0;
    s32 i, kept = 0, total = r16s(p + 0x10u), gone = 0;
    for (i = 0; i < total; i++) {
        u32 e = block(i), to, n;
        if (r8u(e) & 0x20u) { if (!gone++) at = r32(e + 8u); continue; }
        if (gone) {
            u32 k;
            to = block(kept); n = (r32(e + 12u) + 3u) >> 2 << 2;
            for (k = 0; k < n; k++) w8(r32(p) + at + k, r8u(r32(p) + r32(e + 8u) + k));
            nx_copy(to, e, BLOCK);
            w32(to + 8u, at);
            at += n;
        }
        kept++;
    }
    if (gone) {
        w16(p + 0x10u, (u32)kept);
        w32(p + 4u, r32(p) + at); w32(p + 12u, at);
        for (i = kept; i < total; i++) w8(block(i), 0xffu);
        w32(block(kept) + 8u, at);
    } else (void)end;
    for (i = 0; r8u(block(i)) != 0xffu; i++) w16(p + 0x14u + (u32)r16s(block(i) + 6u) * 2u, (u32)i);
}

/* 0601D850 */
u32 nx_release(s32 number)
{
    number = (s32)choose_pool(number);
    if (nx_pool_mark(0xffu, (u32)number) == NX_NONE) return NX_NONE;
    nx_pool_pack();
    return 0;
}

/* 0601D8A4: free later. */
u32 nx_release_later(s32 number)
{
    u32 high = sx((u32)number) >= 0x1000;
    if (nx_pool_mark(0xffu, choose_pool(number)) == NX_NONE) return NX_NONE;
    w16(high ? 0x06076416u : 0x06076414u, 1u);
    return 0;
}

/* 0601D8FA */
void nx_release_now(void)
{
    if (r16s(0x06076416u)) { w32(POOL, HIGH_POOL); nx_pool_pack(); w16(0x06076416u, 0); }
    if (r16s(0x06076414u)) { w32(POOL, LOW_POOL); nx_pool_pack(); w16(0x06076414u, 0); }
}

/* ---- files ---- */

static u32 open_file(u32 name)
{
    char s[24];
    u32 i;
    for (i = 0; i < 23u && r8u(name + i); i++) s[i] = (char)r8u(name + i);
    s[i] = 0;
    return nx_platform_file_open(s);
}

/* 0601E2DA: open a file and read its first sector. */
u32 nx_file_open(u32 name)
{
    u32 r = 0x06079144u, f;
    if (r32(FILE_HANDLE)) w32(FILE_HANDLE, 0);
    f = open_file(name);
    w32(FILE_HANDLE, f);
    if (!f) { w32(r, 0xfffffffeu); return r; }
    nx_platform_file_read(f, 0, SECTOR, 0x800u);
    w32(r + 4u, SECTOR); w32(r, 0);
    return r;
}

/* 0601E38E: read from a sector of the open file. */
u32 nx_file_read(u32 to, u32 sector, u32 size)
{
    if (!r32(FILE_HANDLE)) return 1;
    return nx_platform_file_read(r32(FILE_HANDLE), sector * 0x800u, to, size) ? 0u : 2u;
}

/* 0601E484 */
void nx_file_close(void) { w32(FILE_HANDLE, 0); }

/* 0601E1B2: read a whole file to an address. */
u32 nx_file_load(u32 name, u32 to)
{
    u32 r = 0x06079138u, f = open_file(name), n;
    w32(r + 8u, 0); w32(r + 4u, to); w32(r, 0);
    if (!f) { w32(r, 0xfffffffeu); return r; }
    n = nx_platform_file_size(f);
    if (!nx_platform_file_read(f, 0, to, n)) w32(r, 0xfffffffdu);
    w32(r + 8u, n);
    return r;
}

/* 0601E034: read a whole file into reserved memory. */
u32 nx_file_reserve(u32 name, u32 where)
{
    u32 r = 0x0607912cu, f = open_file(name), t;
    w32(r + 8u, 0); w32(r + 4u, 0);
    if (!f) { w32(r, 0xfffffffeu); return r; }
    w32(r + 8u, nx_platform_file_size(f));
    t = nx_push(4);
    w32(r, (u32)nx_reserve(where, 0xffffu, r32(r + 8u), t));
    if (r32s(r) == -1) w32(r, 0xfffffffcu);
    else {
        w32(r + 4u, r32(t));
        if (!nx_platform_file_read(f, 0, r32(t), r32(r + 8u))) w32(r, 0xfffffffdu);
    }
    nx_pop(4);
    return r;
}

/* A file name; # stands for one digit of the number. */
static u32 file_name(const char *pattern, u32 number)
{
    u32 i, tens = 1;
    for (i = 0; ; i++) {
        u32 c = (u32)(uint8_t)pattern[i];
        if (c == '#') { c = '0' + (tens ? number / 10u : number) % 10u; tens = 0; }
        w8(FILE_NAME + i, c);
        if (!c) return FILE_NAME;
    }
}

/* ---- the level ---- */

/* 0601F138, 0601F50E: the program memory is empty at first. */
u32 nx_program_init(void)
{
    w32(LEVEL_PROGRAM, 0x00200000u);
    return nx_program_none();
}
u32 nx_program_none(void)
{
    w8(0x00200004u, 0x4cu); w8(0x00200005u, 100u); w32(0x00200000u, 0); w32(0x00200008u, 0);
    return 0;
}

/* 0601F474: load the program of a level. */
void nx_level_program(u32 number, u32 name)
{
    u32 p = r32(LEVEL_PROGRAM);
    file_name("SLEV##.BIN", number);
    if (r32(nx_file_load(name, PROGRAM))) nx_failed();
    w8(p + 4u, 'S'); w8(p + 5u, 'C'); w8(p + 6u, r8u(name + 4u)); w8(p + 7u, r8u(name + 5u));
    w32(p + 12u, 0x0602075cu);
}

/* 0602075C: services for the level program. */
void nx_level_service(u32 which, u32 arg) { nx_call(r32(which * 4u + 0x0604a588u), arg, 0, 0, 0); }

/* 06017E30 */
void nx_memory_init(void)
{
    nx_pools_init(0x060a0000u, 0x5c000u, 0x0020c000u, 0xf4000u);
    w16(0x06064574u, 0xffffu);
    w16(0x06073ac0u, 0xffffu); w16(0x06073ac2u, 0xffffu); w16(0x06073ac4u, 0xffffu);
    nx_program_init();
}

/* 06018298: turn the offsets in a map into addresses. */
void nx_map_relocate(u32 map)
{
    static const uint8_t used[] = { 0x10, 0x14, 0x18, 0x1c, 0x24, 0x30 };
    u32 i;
    w32(NX_LEVEL, map);
    for (i = 0; i < sizeof used; i++) if (r32(map + used[i])) add32(map + used[i], map);
    if (r32(map + 0x20u) || r32(map + 0x28u) || r32(map + 0x2cu)) nx_failed();
    if (r32(map + 0x34u)) {
        w32(0x06064630u, r32(map + 0x34u) + map);
        w32(map + 0x34u, r32(map + 0x34u) + map + 16u);
    }
}

/* 06018360: textures of a map; returns the number with a palette. */
u32 nx_textures_relocate(u32 t, u32 size, u32 first_palette, u32 first)
{
    u32 list = t, palettes = 0;
    (void)size;
    w16(0x060739dcu, 0);
    for (; r16u(t) != 0xffffu; t += 20u) {
        add32(t + 12u, list);
        if (r16u(t + 2u) == 8u) {
            if (r32(t + 16u)) { palettes++; add32(t + 16u, list); }
            add16(t + 4u, first_palette);
        }
        if (r16u(t) < 0x20u) w16(0x06064588u + r16u(t) * 2u, r16u(t + 2u) == 8u ? 0x40c8u : 0x40a8u);
        add16(t, first);
        add16(0x060739dcu, 1);
    }
    return palettes;
}

/* 0601840C: models of a map or of the items. */
void nx_models_relocate(u32 list, u32 size, u32 first, u32 order, u32 of_map)
{
    static const uint8_t used[] = { 8, 12, 16, 20, 28, 36 };
    s32 n = r16s(list + 2u), i;
    u32 k;
    (void)size;
    w16(of_map ? 0x06064580u : 0x06064624u, (u32)n);
    w32(of_map ? 0x06064584u : 0x06064628u, list + 4u);
    for (i = 0; i < n; i++) add32(list + 4u + (u32)i * 4u, list);
    for (i = 0; i < n; i++) {
        u32 m;
        for (m = r32(list + 4u + (u32)i * 4u); m; m = r32(m + 36u)) {
            u32 f, count;
            add16(m, order);
            for (k = 0; k < sizeof used; k++) if (r32(m + used[k])) add32(m + used[k], list);
            for (f = r32(m + 16u), count = r16u(m + 6u); count; count--, f += 12u)
                if ((r16u(f + 8u) & 0xc000u) == 0x4000u && !(r16u(f + 10u) & 0x800u)) add16(f + 10u, first);
        }
    }
}

static u32 part_of_file(u32 header, u32 pool_no, u32 number, u32 t)
{
    s32 n = nx_reserve(pool_no, 0xffffu, r32(header + 4u), t);
    w16(number, (u32)n);
    if (n == -1) nx_failed();
    if (nx_file_read(r32(t), r16u(header) & 0x7fffu, r32(header + 4u))) nx_failed();
    return r32(t);
}

/* 06017E6E: read map, textures and models of a level. */
void nx_level_load(u32 number, u32 variant)
{
    enum { HEAD = 0x060739de, PARTS = 0x060739ec, COUNTS = 0x060739e2, LISTS = 0x06073a1c };
    u32 r, from, i, j, k = 0, t = nx_push(4), h, at;

    r = nx_file_open(file_name("LEV##.DGN", number));
    if (r32s(r) < 0) nx_failed();
    from = r32(r + 4u);
    nx_copy(HEAD, from, 12u);
    from += 12u;
    for (i = 0; i < 3u; i++) {
        w32(LISTS + i * 4u, r8u(COUNTS + i) ? PARTS + k * 8u : 0u);
        for (j = r8u(COUNTS + i); j; j--, k++, from += 8u) nx_copy(PARTS + k * 8u, from, 8u);
    }
    w32(0x06073a28u, 0); w32(0x06073a2cu, 0); w32(0x06073a30u, 0);

    h = r32(LISTS) + variant * 8u;
    if (variant >= r8u(COUNTS) || (r8u(h) & 0x80u)) nx_failed();
    at = part_of_file(h, 0, 0x06073ac0u, t);
    nx_map_relocate(at);

    h = r32(LISTS + 4u) + r8u(level(5)) * 8u;
    at = r32(HIGH_POOL - 0xb14u + 0xb18u);        /* free end of low memory */
    if (nx_file_read(at, r16u(h) & 0x7fffu, r32(h + 4u))) nx_failed();
    w16(0x06049b08u, nx_textures_relocate(at, r32(h + 4u), (u32)r16s(0x06049b06u), (u32)r16s(0x06049b0au)));
    w16(0x06049b0cu, r16u(0x060739dcu));
    w16(0x06064622u, r16u(0x06049b0au) + r16u(0x06049b0cu));
    nx_textures_load(at);

    h = r32(LISTS + 8u) + r8u(level(4)) * 8u;
    at = part_of_file(h, 0, 0x06073ac2u, t);
    nx_models_relocate(at, r32(h + 4u), (u32)r16s(0x06049b0au), 0x2000, 1);
    nx_pop(4);
    nx_file_close();
    nx_level_program(number, FILE_NAME);
}

/* 06018208: give back the memory of a level. */
void nx_level_unload(void)
{
    s32 n, last;
    if (r16s(0x06073ac2u) != -1) { nx_release(r16s(0x06073ac2u)); w16(0x06073ac2u, 0xffffu); }
    if (r16s(0x06073ac0u) != -1) { nx_release(r16s(0x06073ac0u)); w16(0x06073ac0u, 0xffffu); }
    n = r16s(0x06049b0cu);
    for (last = r16s(0x06049b0au) + n - 1; n; n--, last--) nx_texture_free((u32)last);
}

/* 06018520: item definitions, small pictures and item models. */
void nx_items_load(void)
{
    enum { HEAD = 0x06073a34 };
    u32 r, t = nx_push(4), at;
    s32 i, n;
    r = nx_file_open(file_name("ITEM.IBS", 0));
    if (r32s(r) < 0) nx_failed();
    nx_copy(HEAD, r32(r + 4u), 60u);
    if (r8u(HEAD + 1u) != '1') nx_failed();
    n = nx_reserve(1, 0xffffu, r32(HEAD + 24u) + r32(HEAD + 32u) + r32(HEAD + 56u), t);
    w16(0x06064620u, (u32)n);
    if (n == -1) nx_failed();
    at = r32(t);
    if (nx_file_read(at, r16u(HEAD + 20u) & 0x7fffu, r32(HEAD + 24u))) nx_failed();
    w32(0x06064610u, at);
    at += (u32)r16s(HEAD + 2u) * 0x28u;
    if (nx_file_read(at, r16u(HEAD + 28u) & 0x7fffu, r32(HEAD + 32u))) nx_failed();
    w32(0x06064614u, at);
    for (i = 0; i < r16s(HEAD + 4u); i++, at += 0x20u) nx_clut_load((u32)i, at);
    w32(0x06064618u, at);
    at += (u32)r16s(HEAD + 6u) * 2u;
    w32(0x0606461cu, at);
    for (i = 0; i < r16s(HEAD + 6u); i++) {
        u32 p = r32(0x06064618u) + (u32)i * 2u;
        if (r8u(p) == 0xffu) continue;
        nx_texture_load(r8u(p + 1u), 8, r8u(p), 0x10, 0x10, at);
        at += 0x80u;
    }
    w16(0x06049b0au, r16u(HEAD + 8u));
    w16(0x06049b06u, r16u(HEAD + 4u));
    if (r16u(HEAD + 12u)) {
        u32 models = part_of_file(HEAD + 36u, 0, 0x06073ac4u, t);
        nx_models_relocate(models, r32(HEAD + 40u), (u32)r16s(0x06049b0au), 0x1000, 0);
    }
    if (r16u(HEAD + 14u)) {
        u32 tex = r32(HIGH_POOL + 4u);
        if (nx_file_read(tex, r16u(HEAD + 44u) & 0x7fffu, r32(HEAD + 48u))) nx_failed();
        add16(0x06049b06u, nx_textures_relocate(tex, r32(HEAD + 48u), 0, (u32)r16s(0x06049b0au)));
        add16(0x06049b0au, r16u(HEAD + 14u));
        nx_textures_load(tex);
        w16(0x06073ac6u, r16u(tex + 0x50u)); w16(0x06073ac8u, r16u(tex + 0x54u));
    }
    if (!r16u(HEAD + 16u)) w32(0x0606462cu, 0);
    else {
        if (nx_file_read(at, r16u(HEAD + 52u) & 0x7fffu, r32(HEAD + 56u))) nx_failed();
        w32(0x0606462cu, at);
    }
    nx_pop(4);
    nx_file_close();
}

/* 06018848 */
void nx_bodies_clear(void) { u32 i; for (i = 0; i < 0x33u; i++) w8(nx_body(i), 0); }

/* 0601A548 */
void nx_moving_clear(void)
{ u32 i; for (i = 0; i < 12u; i++) { w32(0x0607470cu + i * 12u, 0); w16(0x0607470au + i * 12u, i); } }

/* 0601A576: free movement job. */
u32 nx_moving_slot(void)
{
    u32 i;
    for (i = 0; i < 12u; i++) if (!r32(0x0607470cu + i * 12u)) return 0x06074704u + i * 12u;
    nx_failed();
    return 0;
}

/* 0601A5A4: add a job; it waits until it is started. */
s32 nx_moving_add(u32 job)
{
    u32 j = nx_moving_slot();
    w16(j, 0xffffu); w16(j + 4u, 0); w16(j + 2u, 0xffffu); w32(j + 8u, job);
    return r16s(j + 6u);
}

/* 0601A5CA, 0601A604: start and hold a job; -2 ends it. */
u32 nx_moving_start(u32 i)
{
    u32 j = (i * 12u & 0xffu) + 0x06074704u;
    if (!r32(j + 8u)) nx_failed();
    if (r16s(j) == -2) w32(j + 8u, 0); else w16(j, 0);
    return 0;
}
s32 nx_moving_stop(u32 i)
{
    u32 j = (i * 12u & 0xffu) + 0x06074704u;
    if (!r32(j + 8u)) nx_failed();
    if (r16s(j) == -1) w16(j, 0xfffeu); else w32(j + 8u, 0);
    return r16s(j);
}

/* 0601FB20 */
void nx_timers_clear(void) { u32 i; for (i = 0; i < 0x40u; i++) w16(0x060792ecu + i * 8u, 0xffffu); }

/* 0601BFA0: set up one animation; without a slot it goes to its own number. */
u32 nx_animation_setup(u32 from, u32 frames, u32 take_slot)
{
    u32 a;
    if (!take_slot) { a = r8u(from) * 16u + 0x060747a8u; if (r8u(a + 2u) != 0x7fu) nx_failed(); }
    else if (!(a = nx_animation_slot(1))) return 0;
    w8(a + 2u, r8u(from + 2u)); w8(a + 1u, r8u(from + 1u));
    if (!r8u(a + 1u)) { w16(a + 10u, r16u(from + 4u)); w16(a + 8u, r8u(from + 3u) ? 0x5088u : 0x50a8u); }
    w32(a + 12u, (u32)(r16s(from + 6u) * 4) + frames);
    return a;
}

/* 0601BC70: animations of the level. */
void nx_animations_load(void)
{
    u32 i, base;
    for (i = 0; i < 0x5cu; i++) {
        u32 a = 0x060747a8u + i * 16u;
        w8(a, i); w8(a + 2u, 0x7fu); w8(a + 3u, 0xffu);
    }
    w32(0x06049c94u, 0);
    base = r32(level(0x1c));
    if (!base) return;
    for (i = base + 4u; r8u(i) != 0xffu; i += 8u) {
        if (r8u(i) > 0x13u) nx_failed();
        nx_animation_setup(i, base + (u32)(s32)r16s(base + 2u), 0);
    }
}

/* 0601F584: place the party. */
void nx_party_place(u32 pos, u32 facing)
{
    enum { VIEW = 0x0606455c, SCENE = 0x060792b0 };
    u32 b = nx_new_body(0, pos, facing);
    w32(VIEW + 12u, b);
    w32(VIEW, SCENE); w32(VIEW + 4u, SCENE); w8(VIEW + 0x15u, 0);
    w32(VIEW + 8u, b + 0x28u);
    w16(SCENE + 12u, 0); w16(SCENE + 14u, facing); w16(SCENE + 16u, 0);
    nx_scene_position(b + 0x28u, SCENE);
    w32(SCENE + 4u, r32(pos + 16u));
    w32(VIEW + 16u, 0xffffffffu);
    if (r8u(pos + 4u)) {
        u32 t = nx_push(4);
        if (nx_platform_height(nx_cell(r16s(pos), r16s(pos + 2u)), t)) {
            w8(b + 0x2cu, 1u);
            w32(b + 0x38u, r32(t));
        }
        nx_pop(4);
    }
}

/* ---- levels already visited ---- */

enum { KEPT = 0x060794f0, STATE = 0x06079514, THINGS = 0x06049bc4 };

/* 06020FCC */
void nx_kept_clear(void) { u32 i; for (i = 0; i < 18u; i++) w16(KEPT + i * 2u, 0xffffu); }

/* 06021C8A: forget the levels 1 to 7. */
void nx_kept_forget(void)
{
    u32 i;
    w32(0x06049b48u, 1u);
    for (i = 1; i <= 7u; i++) if (r16s(KEPT + i * 2u) != -1) { nx_release(r16s(KEPT + i * 2u)); w16(KEPT + i * 2u, 0xffffu); }
}

static u32 keep_items(u32 n, u32 to)
{
    u32 row, count = 0;
    for (row = 0; row < level_height(); row++) {
        s32 first = r16s(r32(level(0x24)) + row * 2u);
        u32 t;
        if (first == -1) continue;
        for (t = r32(level(0x28)) + (u32)first * 20u;; t = r32(level(0x28)) + r16u(t + 16u) * 20u) {
            if (r8u(t) == 0x10u) {
                w32(to, 0);
                nx_set_bits(to, 0, 6, r8u(t + 2u)); nx_set_bits(to, 6, 6, r8u(t + 3u));
                nx_set_bits(to, 12, 1, r8u(t + 8u)); nx_set_bits(to, 13, 3, r8u(t + 1u));
                w8(to + 2u, r8u(t + 6u)); w8(to + 3u, r8u(t + 15u));
                to += 4u; count++;
            }
            if (r16u(t + 16u) == 0xffffu) break;
        }
    }
    w16(n + 2u, count);
    return count * 4u;
}

static u32 keep_alcoves(u32 n, u32 to)
{
    u32 t = r32(level(0x28)), count = 0;
    s32 i;
    for (i = 0; i < r32s(THINGS); i++, t += 20u)
        if (r8u(t) == 0x20u) { w8(to, r8u(t + 4u)); w8(to + 1u, r16u(t + 6u)); to += 2u; count++; }
    w16(n + 2u, count);
    return ((count + 1u) >> 1) << 2;
}

static u32 keep_switches(u32 n, u32 to)
{
    u32 t = r32(level(0x28)), count = 0;
    s32 i;
    for (i = 0; i < r32s(THINGS); i++, t += 20u)
        if (r8u(t) == 0x12u || r8u(t) == 0x22u) { w8(to++, r8u(t + (r8u(t) == 0x22u ? 7u : 9u))); count++; }
    w16(n + 2u, count);
    return (count + 3u) & ~3u;
}

/* Doors that are held open by somebody are kept as 0x60. */
static u32 keep_doors(u32 n, u32 to)
{
    u32 first = r32(level(0x30)), d, count = 0, i;
    if (!first) { w16(n + 2u, 0); return 0; }
    for (d = first; r8u(d) != 0xffu; d += 16u) w8(to + count++, r8u(d + 2u) & 0xf0u);
    for (d = first, i = 0; r8u(d) != 0xffu; d += 16u, i++) {
        u32 state = r8u(to + i);
        if (state == 0x30u || state == 0x50u) {
            if (nx_body_in_cell(r8u(d + 1u), r8u(d), 0) == -1) w8(to + i, 0);
            else if (r8u(d + 7u) == 0xffu) w8(to + i, 0x60u);
            else {
                u32 k = r8u(d + 3u) & 0x7fu, leaf = d;
                if (r8u(d + 7u) != k) { k = r8u(d + 7u); leaf = nx_door(NX_NONE, k); }
                for (;;) {
                    w8(to + k, 0x60u);
                    if (r8u(leaf + 6u) == 0xffu) break;
                    k = r8u(leaf + 6u);
                    leaf = nx_door(NX_NONE, k);
                }
            }
        }
        if (state == 0x20u) w8(to + i, 0x10u);
    }
    w16(n + 2u, count);
    return (count + 3u) & ~3u;
}

static u32 keep_program(u32 n, u32 to)
{
    s32 count;
    u32 from;
    w32(STATE, 2u);
    nx_level_event(0, STATE);
    count = r32s(STATE + 8u); from = r32(STATE + 4u);
    w16(n + 2u, (u32)count);
    nx_copy(to, from, (u32)count * 4u);
    return r16u(n + 2u) * 4u;
}

static u32 keep_timers(u32 n, u32 to)
{
    u32 i, count = 0;
    for (i = 0; i < 0x40u; i++) {
        u32 e = 0x060792ecu + i * 8u;
        if (r16s(e) == -1 || r8u(e + 2u) == 9u) continue;
        nx_copy(to, e, 8u); to += 8u; count++;
    }
    w16(n + 2u, count);
    return count * 8u;
}

static u32 keep_missiles(u32 n, u32 to)
{
    u32 i, count = 0;
    for (i = 0; i < 0x33u; i++) {
        u32 b = nx_body(i);
        if (!r8u(b) || r8u(b + 1u) != 3u) continue;
        w8(to, r8u(b + 2u)); w8(to + 1u, r8u(b + 13u));
        w16(to + 2u, r16u(b + 16u)); w16(to + 4u, r16u(b + 8u)); w16(to + 6u, r16u(b + 10u));
        nx_copy(to + 8u, b + 0x14u, 16u);
        nx_copy(to + 24u, b + 0x28u, 20u);
        to += 0x2cu; count++;
    }
    w16(n + 2u, count);
    return count * 0x2cu;
}

/* 0602114C: remember the state of the level that is left. */
void nx_level_keep(void)
{
    static u32 (*const part[7])(u32, u32) = { keep_items, keep_alcoves, keep_switches, keep_doors,
                                              keep_program, keep_timers, keep_missiles };
    u32 d = r32(LOW_POOL + 4u), at = 0x28, i, t, slot;
    s32 n;
    for (i = 0; i < 7u; i++) { w16(d + 4u + i * 4u, at); at += part[i](d + 4u + i * 4u, d + at); }
    w16(d + 0x20u, at);
    for (i = 0; i < 0x14u; i++) w8(d + at + i, r8u(0x060747aau + i * 16u));
    w16(d + 0x22u, 0x14u);
    at += 0x14u;
    w16(d + 0x24u, at);
    i = nx_creatures_keep(d + at);
    at += i;
    w16(d + 0x26u, i);
    w16(d, at); w16(d + 2u, 8u);
    slot = KEPT + r8u(0x06064570u) * 2u;
    if (r16s(slot) != -1) nx_release(r16s(slot));
    t = nx_push(4);
    n = nx_reserve(1, 0xffffu, at, t);
    if (n == -1) nx_failed();
    w16(slot, (u32)n);
    nx_memmove(r32(t), d, at);
    nx_pop(4);
}

/* 06021926: items lying around. */
void nx_restore_items(u32 from, u32 n)
{
    u32 i, t = 0x060675d4u;
    for (i = 0; i < n; i++, from += 4u) {
        w8(t, 0x10u); w8(t + 1u, r8u(from + 1u) & 7u);
        w8(t + 2u, nx_bits(from, 0, 6)); w8(t + 3u, nx_bits(from, 6, 6));
        w8(t + 6u, r8u(from + 2u)); w8(t + 7u, i << 4); w16(t + 14u, r8u(from + 3u));
        w8(t + 8u, (r8u(from + 1u) & 8u) != 0);
        nx_fill(t + 9u, 0, 5u);
        nx_scatter(r8u(t + 1u), t + 4u);
        nx_add_floor_thing(t);
    }
}

/* 060219E6, 06021A22: alcoves, then plates and switches. */
void nx_restore_alcoves(u32 from, u32 n)
{
    u32 t = r32(level(0x28));
    s32 i;
    for (i = 0; i < r32s(THINGS); i++, t += 20u) {
        if (r8u(t) != 0x20u) continue;
        w8(t + 4u, r8u(from)); w16(t + 6u, r8u(from + 1u));
        from += 2u;
        if (!--n) return;
    }
    nx_failed();
}
void nx_restore_switches(u32 from, u32 n)
{
    u32 t = r32(level(0x28));
    s32 i;
    for (i = 0; i < r32s(THINGS); i++, t += 20u) {
        if (r8u(t) == 0x22u) w8(t + 7u, r8u(from));
        else if (r8u(t) == 0x12u) { w8(t + 9u, r8u(from)); nx_plate_mark(t); }
        else continue;
        from++;
        if (!--n) return;
    }
    nx_failed();
}

/* 06021AC4: doors; those that were blocked start closing soon. */
void nx_restore_doors(u32 from, u32 n)
{
    u32 d = r32(level(0x30));
    if (!d) { nx_failed(); return; }
    for (; r8u(d) != 0xffu; d += 16u, n--) {
        u32 state = r8u(from++) & 0xf0u;
        if (state == 0x60u) {
            if (r8u(d + 7u) == 0xffu || (r8u(d + 3u) & 0x7fu) == r8u(d + 7u)) {
                u32 e = nx_push(8);
                w16(e, 5u); w16(e + 2u, 0x800u); w8(e + 3u, r8u(d + 1u)); w8(e + 4u, r8u(d)); w8(e + 5u, 0);
                w16(e + 6u, 0);
                if (nx_timer_add(e, 0) < 0) nx_failed();
                nx_pop(8);
            }
            state = 0x10u;
        }
        w32(d + 8u, state == 0x10u ? 0x1000000u : 0u);
        w8(d + 2u, state | (r8u(d + 2u) & 15u));
    }
    if (n) nx_failed();
}

/* 06021BA8, 06021BF6, 06021C72: events, missiles and animations. */
void nx_restore_timers(u32 from, s32 n)
{ for (; n > 0; n--, from += 8u) if (nx_timer_add(from, 0) < 0) nx_failed(); }
void nx_restore_missiles(u32 from, s32 n)
{
    for (; n > 0; n--, from += 0x2cu) {
        u32 b = nx_new_body(3, from + 0x18u, (u32)(s32)r16s(from + 2u));
        w8(b + 2u, r8u(from)); w16(b + 12u, r8u(from + 1u));
        w16(b + 8u, r16u(from + 4u)); w16(b + 10u, r16u(from + 6u));
        nx_copy(b + 0x14u, from + 8u, 16u);
        w8(b + 5u, 0xffu); w8(b + 4u, 1u); w16(b + 14u, 9u); w16(b + 6u, 0xffffu);
    }
}
void nx_restore_animations(u32 from, s32 n)
{ u32 a = 0x060747aau; for (; n > 0; n--, a += 16u) w8(a, r8u(from++)); }

/* 06021844: bring back a level already visited; returns the program's part. */
u32 nx_level_restore(u32 number)
{
    u32 t = nx_push(8), k;
    if (nx_block_place(r16s(KEPT + number * 2u), t, t + 4u) == NX_NONE) nx_failed();
    k = r32(t + 4u);
    nx_pop(8);
    if (r16u(k + 6u)) nx_restore_items(k + r16u(k + 4u), r16u(k + 6u));
    if (r16u(k + 10u)) nx_restore_alcoves(k + r16u(k + 8u), r16u(k + 10u));
    if (r16u(k + 14u)) nx_restore_switches(k + r16u(k + 12u), r16u(k + 14u));
    if (r16u(k + 18u)) nx_restore_doors(k + r16u(k + 16u), r16u(k + 18u));
    if (r16u(k + 26u)) nx_restore_timers(k + r16u(k + 24u), r16u(k + 26u));
    if (r16u(k + 30u)) nx_restore_missiles(k + r16u(k + 28u), r16u(k + 30u));
    if (r16u(k + 34u)) nx_restore_animations(k + r16u(k + 32u), r16u(k + 34u));
    if (r16u(k + 38u)) nx_creatures_restore(k + r16u(k + 36u));
    return k + r16u(k + 20u);
}

/* 06020FEE: enter a level. */
void nx_level_enter(u32 where, u32 keep_height)
{
    u32 number = r16u(where), known, t;
    w8(0x06064570u, number);
    known = r16s(KEPT + r8u(0x06064570u) * 2u) != -1;
    if (!known && r8u(0x06064570u) > 8u && !r32(0x06049b48u)) nx_kept_forget();
    nx_level_load(number, 0);
    w32(level(0x28), 0x06064dd4u);
    if (!r32(level(0x34))) nx_failed(); else nx_things_load(r32(level(0x34)), known);
    nx_level_music(number);
    nx_bodies_clear();
    nx_animations_load();
    t = nx_push(20);
    w16(t, r16u(where + 4u)); w16(t + 2u, r16u(where + 6u)); w8(t + 4u, r8u(where + 8u)); w8(t + 5u, r8u(where + 9u));
    w16(t + 6u, 0);
    w32(t + 8u, r32(where + 12u)); w32(t + 12u, r32(where + 16u)); w32(t + 16u, 0xe666u);
    nx_party_place(t, (u32)(s32)r16s(where + 2u));
    nx_pop(20);
    if (keep_height) w32(r32(0x06064564u) + 16u, r32(where + 20u));
    nx_nodes_init();
    nx_moving_clear();
    nx_timers_clear();
    if (!known) nx_light_step((u32)7);
    nx_light_effect(8);
    if (known) { w32(STATE + 4u, nx_level_restore(r8u(0x06064570u))); w32(STATE, 1u); } else w32(STATE, 0);
    nx_level_event(0, STATE);
}

/* VDP1 command buffers, sprite helpers and texture memory (retail 3D
 * library, 060830A8..06084274). */

#include "nexus_v1_play_internal.h"

enum {
    LINK_BASE = 0x060951d0, BUCKETS = 0x060951bc, FRAME = 0x060951c0,
    FRAME_BUFFER = 0x060951cc, TEX_TABLE = 0x060951b4, VRAM = 0x06095200,
    LIST_A = 0x060951d4, CMDS_A = 0x060951d8, COUNT_A = 0x060951dc,
    LIST_B = 0x060951e0, CMDS_B = 0x060951e4, COUNT_B = 0x060951e8,
    NEXT_A = 0x060951f8, NEXT_B = 0x060951fc, FREE_LIST = 0x06095248
};

/* Memory to memory or video transfer (0608B7AE and its wait 0608B8CE). */
void nx_transfer(u32 dst, u32 src, u32 n) { nx_copy(dst, src, n); }

/* 06041F6C, 06041FB0 */
u32 nx_memmove(u32 dst, u32 src, u32 n)
{
    if (dst < src) nx_copy(dst, src, n);
    else if (dst > src) while (n--) w8(dst + n, r8u(src + n));
    return dst;
}
u32 nx_memset(u32 dst, u32 v, u32 n) { nx_fill(dst, v, n); return dst; }

/* 06083498 */
u32 nx_gouraud_slot(u32 i) { return (u32)(s32)r16s(0x06095234u + r32(0x06095204u) * 16u) + i; }

/* 0608D62C: append the next command to a depth bucket. */
static u32 next_command(u32 layer)
{
    u32 n = r32(COUNT_A), slot, cmd;
    if ((s32)layer >= r32s(BUCKETS)) layer = r32(BUCKETS) - 1u;
    slot = r32(LIST_A) + layer * 4u;
    if (r16s(slot) == -1) w16(slot, n);
    else w16(r32(CMDS_A) + r16u(slot + 2u) * 32u + 2u, n);
    w16(slot + 2u, n);
    cmd = r32(NEXT_A);
    w32(NEXT_A, cmd + 32u);
    w32(COUNT_A, n + 1u);
    return cmd;
}

static void set_colour(u32 cmd, u32 mode, u32 colr)
{
    if ((mode & 0x38u) == 8u) colr = colr * 4u + r16u(0x0609521cu);
    w16(cmd + 6u, colr);
}

static void set_gouraud(u32 cmd, u32 g)
{ w16(cmd + 28u, (g & 0xffffu) == 0xffffu ? 0u : r16u(0x06095250u) + g); }

static void set_points(u32 cmd, u32 pts, u32 n)
{ u32 i; for (i = 0; i < n; i++) w16(cmd + 12u + i * 2u, r16u(pts + i * 2u)); }

/* 06083832: user clip rectangle. */
u32 nx_cmd_user_clip(u32 layer, u32 rect)
{
    u32 cmd = next_command(layer), i;
    w16(cmd, 0x1008u);
    set_points(cmd, rect, 2);
    for (i = 0; i < 4u; i += 2u) w16(cmd + 20u + i, r16u(rect + 4u + i));
    return (u32)(s32)r16s(rect + 6u);
}

/* 060837BC: local origin. */
u32 nx_cmd_origin(u32 layer, u32 point)
{
    u32 cmd = next_command(layer);
    w16(cmd, 0x100au);
    set_points(cmd, point, 2);
    w32(0x060951a8u, (u32)(s32)r16s(point));
    w32(0x060951acu, (u32)(s32)r16s(point + 2u));
    return (u32)(s32)r16s(point + 2u);
}

/* 060837FC: system clip. */
u32 nx_cmd_system_clip(u32 layer, u32 size)
{
    u32 cmd = next_command(layer);
    w16(cmd, 0x1009u);
    w16(cmd + 20u, r16u(size)); w16(cmd + 22u, r16u(size + 2u));
    return (u32)(s32)r16s(size + 2u);
}

static void plain_command(u32 kind, u32 layer, u32 mode, u32 colr, u32 pts, u32 g)
{
    u32 cmd = next_command(layer);
    w16(cmd, kind);
    w16(cmd + 4u, mode);
    set_colour(cmd, mode, colr);
    set_points(cmd, pts, 8);
    set_gouraud(cmd, g);
}

/* 06083920, 06083998: line loop and filled polygon. */
void nx_cmd_polyline(u32 layer, u32 mode, u32 colr, u32 pts, u32 g)
{ plain_command(0x1005u, layer, mode, colr, pts, g); }
void nx_cmd_polygon(u32 layer, u32 mode, u32 colr, u32 pts, u32 g)
{ plain_command(0x1004u, layer, mode, colr, pts, g); }

static u32 texture_command(u32 kind, u32 layer, u32 flip, u32 mode, u32 colr, u32 tex, u32 g)
{
    u32 cmd = next_command(layer), t = r32(TEX_TABLE) + (tex & 0xffffu) * 10u;
    w16(cmd, flip | kind);
    w16(cmd + 8u, r16u(t)); w16(cmd + 10u, r16u(t + 2u));
    mode = (mode & 0xffc7u) | r16u(t + 4u);
    w16(cmd + 4u, mode);
    if ((colr & 0xffffu) == 0xffffu) colr = r16u(t + 6u);
    set_colour(cmd, mode, colr);
    set_gouraud(cmd, g);
    return cmd;
}

/* 06083A30: sprite at its own size. */
void nx_cmd_sprite(u32 layer, u32 flip, u32 mode, u32 colr, u32 tex, u32 pts, u32 g)
{ set_points(texture_command(0x1000u, layer, flip, mode, colr, tex, g), pts, 2); }

/* 06083B0C: scaled sprite; a zoom point in flip selects position plus size. */
void nx_cmd_scaled(u32 layer, u32 flip, u32 mode, u32 colr, u32 tex, u32 pts, u32 g)
{
    u32 cmd = texture_command(0x1001u, layer, flip, mode, colr, tex, g);
    if (flip & 0xf00u) set_points(cmd, pts, 4);
    else {
        set_points(cmd, pts, 2);
        w16(cmd + 20u, r16u(pts + 4u)); w16(cmd + 22u, r16u(pts + 6u));
    }
}

/* 06083C0C: sprite stretched over four corners. */
void nx_cmd_distorted(u32 layer, u32 flip, u32 mode, u32 colr, u32 tex, u32 pts, u32 g)
{ set_points(texture_command(0x1002u, layer, flip, mode, colr, tex, g), pts, 8); }

/* 06083572: start a frame in the other command buffer. */
void nx_frame_begin(u32 kind)
{
    u32 b;
    w32(0x060951b0u, 1u);
    w32(0x06095204u, r32(0x06095204u) ^ 1u);
    w32(0x060951c4u, kind & 0xffffu);
    b = 0x06095228u + r32(0x06095204u) * 16u;
    w32(FRAME_BUFFER, r32(b));
    w16(LINK_BASE, r16u(b + 4u));
    w16(0x06095250u, r16u(b + 12u));
    w32(0x06095254u, r32(b + 8u));
    w16(r32(FRAME_BUFFER) + 0x80u, 0x4000u);
    w32(FRAME, 5u);
    w32(NEXT_A, r32(CMDS_A)); w32(NEXT_B, r32(CMDS_B));
    w32(COUNT_A, 0u); w32(COUNT_B, 0u);
}

/* Turn the command numbers of one bucket into VRAM links. Returns the last
 * command, or 0 when the bucket is empty. */
static u32 link_bucket(u32 slot, u32 cmds, u32 base, u32 *first)
{
    s32 head = r16s(slot), tail = r16s(slot + 2u), i = head;
    w16(slot, 0xffffu);
    if (head == -1) return 0;
    while (i != tail) {
        u32 c = cmds + (u32)i * 32u;
        s32 next = r16s(c + 2u);
        w16(c + 2u, (u32)next * 4u + base);
        i = next;
    }
    *first = (u32)head * 4u + base;
    return cmds + (u32)tail * 32u;
}

/* 0608D678: chain the buckets of both command lists, back to front. */
u32 nx_link_buckets(u32 n, u32 a, u32 b, u32 last_out)
{
    u32 base_a = r16u(LINK_BASE) + r32(FRAME) * 4u, base_b = base_a + r32(COUNT_A) * 4u;
    u32 last = 0, first = 0, start;

    base_a = (u32)(s32)r16s(LINK_BASE) + r32(FRAME) * 4u;
    base_b = base_a + r32(COUNT_A) * 4u;
    for (; n; n--, a += 4u, b += 4u) {
        u32 end = link_bucket(a, r32(CMDS_A), base_a, &start);
        if (end) {
            if (last) w16(last + 2u, start);
            if (!first) first = start;
            last = end;
        }
        if (!r32(CMDS_B)) continue;
        end = link_bucket(b, r32(CMDS_B), base_b, &start);
        if (end) {
            if (last) w16(last + 2u, start);
            if (!first) first = start;
            last = end;
        }
    }
    w32(last_out, last);
    return first;
}

/* 06083FFC */
void nx_link_first_half(void)
{
    w16(0x0609525cu, nx_link_buckets(r32(BUCKETS) >> 1, r32(LIST_A), r32(LIST_B), 0x06095258u));
}

/* 06083E80: link the depth buckets and copy the commands to VRAM. */
void nx_frame_flush(void)
{
    u32 half = r32(BUCKETS) >> 1, tail = nx_push(4), start, last;

    nx_link_first_half();
    start = nx_link_buckets(r32(BUCKETS) - half, half * 4u + r32(LIST_A),
                            half * 4u + r32(LIST_B), tail);
    last = r32(tail);
    nx_pop(4);
    if (r32(0x06095258u)) {
        w16(r32(0x06095258u) + 2u, start);
        start = r16u(0x0609525cu);
        if (!last) last = r32(0x06095258u);
    }
    if (last) {
        u32 at = r32(FRAME), prev = at * 32u + r32(FRAME_BUFFER) - 32u, end, na, nb;
        w16(prev, r16u(prev) | 0x1000u);
        w16(prev + 2u, start);
        na = r32(COUNT_A); nb = r32(COUNT_B);
        end = add32(FRAME, na + nb);
        w16(last + 2u, end * 4u + r16u(LINK_BASE));
        w32(FRAME, end + 1u);
        w16(end * 32u + r32(FRAME_BUFFER), 0x4000u);
        prev = at * 32u + r32(FRAME_BUFFER);
        if (na) nx_transfer(prev, r32(CMDS_A), na * 32u);
        if (nb) nx_transfer(prev + na * 32u, r32(CMDS_B), nb * 32u);
    }
    w32(NEXT_A, r32(CMDS_A)); w32(NEXT_B, r32(CMDS_B));
    w32(COUNT_A, 0u); w32(COUNT_B, 0u);
}

/* 0608376A */
void nx_frame_flush_part(void) { nx_frame_flush(); }

/* 0608362C: finish the frame and make it the active command list. */
void nx_frame_end(void)
{
    u32 fb, i;

    nx_frame_flush();
    fb = r32(FRAME_BUFFER);
    w16(r32(FRAME) * 32u + fb, 0x8000u);
    w16(r32(0x06095208u), 0x5000u);
    if (r16u(0x0609524eu) == 0xffffu) {  /* clear with a polygon first */
        u32 w = r32(0x060972b4u) - 1u, h = r32(0x060972b8u) - 1u;
        w16(fb, 10u); w16(fb + 12u, 0u); w16(fb + 14u, 0u);
        w16(fb + 32u, 4u); w16(fb + 36u, 0xe8u); w16(fb + 38u, r16u(0x0609524cu));
        for (i = 0; i < 4u; i++) {
            w16(fb + 44u + i * 4u, i == 1u || i == 2u ? w : 0u);
            w16(fb + 46u + i * 4u, i >= 2u ? h : 0u);
        }
        w16(fb + 60u, 0u);
        w16(fb + 64u, 10u);
        w16(fb + 76u, r16u(0x060951aau)); w16(fb + 78u, r16u(0x060951aeu));
        w32(FRAME, 3u);
        w16(fb + 96u, 0x5000u);
        w16(fb + 98u, r16u(LINK_BASE) + 16u);
        w16(r32(0x06095208u) + 2u, r16u(LINK_BASE));
    } else w16(r32(0x06095208u) + 2u, r16u(LINK_BASE) + 16u);
    if (r32(0x060951f0u))
        nx_transfer(r32(0x06095254u), r32(0x060951f4u), r32(0x060951f0u) * 8u);
}

/* ---- texture memory ---- */

/* 06083CFA: best-fit block of 32-byte cells; returns its VDP1 address / 8. */
u32 nx_vram_alloc(u32 cells)
{
    u32 link = FREE_LIST, b, best = 0, best_link = 0, best_size = 0xffffffffu;

    for (b = r32(link); b; link = b, b = r32(b))
        if (r16u(b + 4u) >= cells && r16u(b + 4u) < best_size) {
            best_size = r16u(b + 4u); best = b; best_link = link;
        }
    if (!best) return 0;
    w16(best + 4u, r16u(best + 4u) - cells);
    if (!r16u(best + 4u)) w32(best_link, r32(best));
    return (best + r16u(best + 4u) * 32u - r32(VRAM)) >> 3;
}

/* 06083D8C: return a block and join it with its neighbours. */
void nx_vram_free(u32 where, u32 cells)
{
    u32 base = r32(VRAM), end = base + 0x80000u;
    u32 b = base + (where & 0xffffu) * 8u, after = b + cells * 32u;
    u32 prev = base, next = r32(FREE_LIST), prev_end;

    while (b < prev || next <= b) {
        if (next == end) return;
        prev = next;
        next = r32(next);
        if (!next) next = end;
    }
    if (prev == base) {
        if (next == after) { w32(b, r32(next)); cells += r16u(next + 4u); }
        else w32(b, r32(FREE_LIST));
        w16(b + 4u, cells);
        w32(FREE_LIST, b);
        return;
    }
    prev_end = prev + r16u(prev + 4u) * 32u;
    if (next == end) {
        if (prev_end == b) w16(prev + 4u, r16u(prev + 4u) + cells);
        else { w32(prev, b); w32(b, 0u); w16(b + 4u, cells); }
        return;
    }
    if (prev_end == b) {
        w16(prev + 4u, r16u(prev + 4u) + cells);
        if (after == next) {
            w32(prev, r32(next));
            w16(prev + 4u, r16u(prev + 4u) + r16u(next + 4u));
        }
    } else if (after == next) {
        w32(b, r32(next));
        w16(b + 4u, r16u(next + 4u) + cells);
        w32(prev, b);
    } else {
        w32(b, next);
        w16(b + 4u, cells);
        w32(prev, b);
    }
}

/* 06083314: load a texture into a slot. Returns its address or 0. */
u32 nx_texture_load(u32 slot, u32 mode, u32 colr, u32 w, u32 h, u32 src)
{
    u32 size, t = r32(TEX_TABLE) + (slot & 0xffffu) * 10u;

    mode &= 0xffffu; w &= 0xffffu; h &= 0xffffu;
    size = w * h;
    if (mode >= 0x28u) size *= 2u;
    else if (mode < 9u) size >>= 1;
    size = (size + 31u) >> 5;
    if (r16u(t)) return 0;
    w16(t, nx_vram_alloc(size));
    w16(t + 8u, size);
    if (!r16u(t)) return 0;
    if (src) nx_transfer(r32(VRAM) + r16u(t) * 8u, src, size * 32u);
    w16(t + 4u, mode);
    w16(t + 6u, colr);
    w16(t + 2u, w * 32u + h);
    return r16u(t);
}

/* 06083416 */
void nx_texture_free(u32 slot)
{
    u32 t = r32(TEX_TABLE) + (slot & 0xffffu) * 10u;
    if (!r16u(t)) return;
    nx_vram_free(r16u(t), r16u(t + 8u));
    w16(t, 0u);
}

/* 060832F2: 16-colour table. */
void nx_clut_load(u32 slot, u32 src)
{ nx_transfer(r32(0x06095218u) + (slot & 0xffffu) * 32u, src, 32u); }

/* 0608345A */
u32 nx_texture_reset(void)
{
    s32 i;
    u32 b;
    for (i = 0; i < r32s(0x060951b8u); i++) w16(r32(TEX_TABLE) + (u32)i * 10u, 0u);
    if (!r16u(0x06095224u)) { w32(FREE_LIST, 0u); return 0; }
    b = r32(0x06095220u);
    w32(FREE_LIST, b);
    w32(b, 0u);
    w16(b + 4u, r16u(0x06095224u));
    return (u32)(s32)r16s(0x06095224u);
}

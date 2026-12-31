/* Software VDP1 and VDP2 output for the native Nexus game rules. */

#include "nexus_v1_play_video.h"
#include "nexus_v1_play_mem.h"

#include <stdlib.h>
#include <string.h>

/* ---- VDP1: command list to frame buffer ---- */

typedef struct {
    uint16_t *fb;
    int sx, sy;                       /* system clip */
    int ux0, uy0, ux1, uy1;           /* user clip */
    int lx, ly;                       /* local origin */
    uint16_t pmod, colr;
    uint32_t src;
    int cw, ch;
    int gouraud;
    int g[4][3];
} Vdp1;

static uint16_t v16(uint32_t a)
{
    a &= 0x7ffffu;
    return (uint16_t)((g_nx->vdp1[a] << 8) | g_nx->vdp1[(a + 1u) & 0x7ffffu]);
}

static int s13(uint16_t v) { return (int)(int16_t)(uint16_t)(v << 3) >> 3; }

static int clamp5(int v) { return v < 0 ? 0 : v > 31 ? 31 : v; }

static void plot(const Vdp1 *c, int x, int y, uint16_t pix, const int *g)
{
    uint16_t *d;
    int cc = c->pmod & 7;

    if (x < 0 || y < 0 || x > c->sx || y > c->sy ||
        x >= NEXUS_V1_PLAY_FB_W || y >= NEXUS_V1_PLAY_FB_H) return;
    if (c->pmod & 0x400) {
        int in = x >= c->ux0 && x <= c->ux1 && y >= c->uy0 && y <= c->uy1;
        if ((c->pmod & 0x200) ? in : !in) return;
    }
    if ((c->pmod & 0x100) && ((x ^ y) & 1)) return;
    d = &c->fb[y * NEXUS_V1_PLAY_FB_W + x];
    if (c->pmod & 0x8000) { *d |= 0x8000; return; }
    if ((cc & 4) && (pix & 0x8000)) {
        int r = clamp5((pix & 31) + g[0] - 16);
        int gr = clamp5(((pix >> 5) & 31) + g[1] - 16);
        int b = clamp5(((pix >> 10) & 31) + g[2] - 16);
        pix = (uint16_t)(0x8000 | (b << 10) | (gr << 5) | r);
    }
    switch (cc & 3) {
    case 0: *d = pix; break;
    case 1: if (*d & 0x8000) *d = (uint16_t)(((*d >> 1) & 0x3def) | 0x8000); break;
    case 2: *d = (uint16_t)(((pix >> 1) & 0x3def) | (pix & 0x8000)); break;
    default:
        if (*d & 0x8000)
            *d = (uint16_t)((((pix & 0x7bde) >> 1) + ((*d & 0x7bde) >> 1) +
                             (pix & *d & 0x0421)) | 0x8000);
        else *d = pix;
        break;
    }
}

/* Returns 0 for a transparent texel, 2 for an end code. */
static int texel(const Vdp1 *c, int u, int v, uint16_t *out)
{
    int cm = (c->pmod >> 3) & 7, spd = c->pmod & 0x40, ecd = c->pmod & 0x80;
    uint32_t i = (uint32_t)(v * c->cw + u);
    unsigned t;

    switch (cm) {
    case 0: case 1:
        t = g_nx->vdp1[(c->src + (i >> 1)) & 0x7ffffu];
        t = (i & 1u) ? t & 15u : t >> 4;
        if (t == 15u && !ecd) return 2;
        if (!t && !spd) return 0;
        *out = cm ? v16((uint32_t)c->colr * 8u + t * 2u)
                  : (uint16_t)((c->colr & 0xfff0u) | t);
        return 1;
    case 2: case 3: case 4:
        t = g_nx->vdp1[(c->src + i) & 0x7ffffu];
        if (t == 0xffu && !ecd) return 2;
        if (!t && !spd) return 0;
        if (cm == 2) *out = (uint16_t)((c->colr & 0xffc0u) | (t & 0x3fu));
        else if (cm == 3) *out = (uint16_t)((c->colr & 0xff80u) | (t & 0x7fu));
        else *out = (uint16_t)((c->colr & 0xff00u) | t);
        return 1;
    default:
        t = v16(c->src + i * 2u);
        if (t == 0x7fffu && !ecd) return 2;
        if (!(t & 0x8000u) && !spd) return 0;
        *out = (uint16_t)t;
        return 1;
    }
}

/* One raster line of a part; v < 0 draws the plain colour. */
static void line(const Vdp1 *c, int x0, int y0, int x1, int y1, int v,
                 int u0, int u1, const int *ga, const int *gb, int aa)
{
    int dx = x1 - x0, dy = y1 - y0;
    int ax = abs(dx), ay = abs(dy), n = ax > ay ? ax : ay;
    int stx = dx < 0 ? -1 : 1, sty = dy < 0 ? -1 : 1;
    int err = -n, i, ends = 0, lastu = -1;
    int g[3] = {16, 16, 16};

    if ((x0 < 0 && x1 < 0) || (y0 < 0 && y1 < 0) ||
        (x0 > c->sx && x1 > c->sx) || (y0 > c->sy && y1 > c->sy)) return;
    for (i = 0; i <= n; i++) {
        uint16_t pix = c->colr;
        int ok = 1;
        if (v >= 0) {
            int u = u0;
            if (n) {
                int span = u1 - u0;
                u = span >= 0 ? u0 + (int)(((int64_t)i * (span + 1)) / (n + 1))
                              : u0 - (int)(((int64_t)i * (1 - span)) / (n + 1));
            }
            ok = texel(c, u, v, &pix);
            if (ok == 2) {
                if (u != lastu && ++ends == 2) return;
                ok = 0;
            }
            lastu = u;
        }
        if (ok) {
            if (c->gouraud) {
                int k;
                for (k = 0; k < 3; k++)
                    g[k] = n ? (ga[k] * (n - i) + gb[k] * i) / (n * 256)
                             : ga[k] / 256;
            }
            plot(c, x0, y0, pix, g);
        }
        if (i == n) break;
        if (ax > ay) {
            x0 += stx; err += 2 * ay;
            if (err >= 0) {
                err -= 2 * n;
                if (aa && ok) plot(c, x0, y0, pix, g);
                y0 += sty;
            }
        } else {
            y0 += sty; err += 2 * ax;
            if (err >= 0) {
                err -= 2 * n;
                if (aa && ok) plot(c, x0, y0, pix, g);
                x0 += stx;
            }
        }
    }
}

typedef struct { int x, y, sx, sy, ax, ay, n, err, step, total; } Edge;

static void edge_init(Edge *e, const int *a, const int *b, int total)
{
    int dx = b[0] - a[0], dy = b[1] - a[1];
    e->x = a[0]; e->y = a[1];
    e->sx = dx < 0 ? -1 : 1; e->sy = dy < 0 ? -1 : 1;
    e->ax = abs(dx); e->ay = abs(dy);
    e->total = total;
}

static void edge_at(const Edge *e, int i, int *x, int *y)
{
    /* Rounded position after i of total steps. */
    if (!e->total) { *x = e->x; *y = e->y; return; }
    *x = e->x + e->sx * ((2 * e->ax * i + e->total) / (2 * e->total));
    *y = e->y + e->sy * ((2 * e->ay * i + e->total) / (2 * e->total));
}

static void quad(const Vdp1 *c, int p[4][2], int textured, int flip)
{
    Edge l, r;
    int n = 0, i, k;

    for (k = 0; k < 2; k++) {
        int a = abs(p[3][k] - p[0][k]), b = abs(p[2][k] - p[1][k]);
        if (a > n) n = a;
        if (b > n) n = b;
    }
    if (n > 2048) return;
    edge_init(&l, p[0], p[3], n);
    edge_init(&r, p[1], p[2], n);
    for (i = 0; i <= n; i++) {
        int x0, y0, x1, y1, v = -1, u0 = 0, u1 = 0, ga[3] = {0}, gb[3] = {0};
        edge_at(&l, i, &x0, &y0);
        edge_at(&r, i, &x1, &y1);
        if (textured) {
            v = (int)(((int64_t)i * c->ch) / (n + 1));
            if (flip & 2) v = c->ch - 1 - v;
            u0 = (flip & 1) ? c->cw - 1 : 0;
            u1 = (flip & 1) ? 0 : c->cw - 1;
        }
        if (c->gouraud) {
            for (k = 0; k < 3; k++) {
                ga[k] = n ? (c->g[0][k] * (n - i) + c->g[3][k] * i) * 256 / n
                          : c->g[0][k] * 256;
                gb[k] = n ? (c->g[1][k] * (n - i) + c->g[2][k] * i) * 256 / n
                          : c->g[1][k] * 256;
            }
        }
        line(c, x0, y0, x1, y1, v, u0, u1, ga, gb, 1);
    }
}

static void load_gouraud(Vdp1 *c, uint32_t a)
{
    int i;
    c->gouraud = (c->pmod & 4) != 0;
    for (i = 0; i < 4; i++) {
        uint16_t w = v16(a + (uint32_t)i * 2u);
        c->g[i][0] = w & 31; c->g[i][1] = (w >> 5) & 31; c->g[i][2] = (w >> 10) & 31;
    }
}

static uint32_t run_list(uint16_t *fb)
{
    Vdp1 c;
    uint32_t a = 0, ret = 0xffffffffu, n = 0;

    memset(&c, 0, sizeof c);
    c.fb = fb;
    c.sx = 319; c.sy = 223; c.ux1 = 319; c.uy1 = 223;
    while (n < 16384u) {
        uint16_t ctrl = v16(a);
        int p[4][2], i, type = ctrl & 15, flip = (ctrl >> 4) & 3;
        if (ctrl & 0x8000) break;
        if (!(ctrl & 0x4000)) {
            uint16_t size = v16(a + 10u);
            n++;
            c.pmod = v16(a + 4u); c.colr = v16(a + 6u);
            c.src = (uint32_t)v16(a + 8u) * 8u;
            c.cw = ((size >> 8) & 0x3f) * 8; c.ch = size & 0xff;
            for (i = 0; i < 4; i++) {
                p[i][0] = s13(v16(a + 12u + (uint32_t)i * 4u)) + c.lx;
                p[i][1] = s13(v16(a + 14u + (uint32_t)i * 4u)) + c.ly;
            }
            load_gouraud(&c, (uint32_t)v16(a + 28u) * 8u);
            switch (type) {
            case 0:
                if (!c.cw || !c.ch) break;
                p[1][0] = p[2][0] = p[0][0] + c.cw - 1; p[1][1] = p[0][1];
                p[2][1] = p[3][1] = p[0][1] + c.ch - 1; p[3][0] = p[0][0];
                quad(&c, p, 1, flip);
                break;
            case 1: {
                int zp = (ctrl >> 8) & 15, x = p[0][0], y = p[0][1];
                int x2 = p[2][0], y2 = p[2][1];
                if (!c.cw || !c.ch) break;
                if (zp) {
                    int w = s13(v16(a + 16u)), h = s13(v16(a + 18u));
                    switch (zp & 3) { case 2: x -= w / 2; break; case 3: x -= w; break; default: break; }
                    switch (zp >> 2) { case 2: y -= h / 2; break; case 3: y -= h; break; default: break; }
                    x2 = x + w; y2 = y + h;
                }
                p[0][0] = x; p[0][1] = y; p[1][0] = x2; p[1][1] = y;
                p[2][0] = x2; p[2][1] = y2; p[3][0] = x; p[3][1] = y2;
                quad(&c, p, 1, flip);
                break; }
            case 2: case 3: if (c.cw && c.ch) quad(&c, p, 1, flip); break;
            case 4: quad(&c, p, 0, 0); break;
            case 5: case 6: case 7: {
                int e = type == 6 ? 1 : 4;
                for (i = 0; i < e; i++) {
                    int j = (i + 1) & 3, k, ga[3], gb[3];
                    for (k = 0; k < 3; k++) { ga[k] = c.g[i][k] * 256; gb[k] = c.g[j][k] * 256; }
                    line(&c, p[i][0], p[i][1], p[j][0], p[j][1], -1, 0, 0, ga, gb, 0);
                }
                break; }
            case 8: case 11:
                c.ux0 = v16(a + 12u); c.uy0 = v16(a + 14u);
                c.ux1 = v16(a + 20u); c.uy1 = v16(a + 22u);
                break;
            case 9: c.sx = v16(a + 20u); c.sy = v16(a + 22u); break;
            case 10: c.lx = (int16_t)v16(a + 12u); c.ly = (int16_t)v16(a + 14u); break;
            default: return n;
            }
        }
        switch ((ctrl >> 12) & 3) {
        case 0: a += 32u; break;
        case 1: a = (uint32_t)v16(a + 2u) * 8u; break;
        case 2:
            if (ret == 0xffffffffu) ret = a + 32u;
            a = (uint32_t)v16(a + 2u) * 8u;
            break;
        default:
            if (ret != 0xffffffffu) { a = ret; ret = 0xffffffffu; } else a += 32u;
            break;
        }
        a &= 0x7ffffu;
    }
    return n;
}

void nexus_v1_play_video_swap(Nexus_V1_PlayVideo *v)
{
    uint16_t erase = (uint16_t)((g_nx->vdp1_regs[6] << 8) | g_nx->vdp1_regs[7]);
    uint16_t *fb;
    size_t i;

    v->draw ^= 1;
    fb = v->fb[v->draw];
    for (i = 0; i < NEXUS_V1_PLAY_FB_W * NEXUS_V1_PLAY_FB_H; i++) fb[i] = erase;
    v->commands = run_list(fb);
}

/* ---- VDP2: backgrounds, priorities, colour calculation ---- */

#define R2(o) ((unsigned)((g_nx->vdp2_regs[o] << 8) | g_nx->vdp2_regs[(o) + 1]))

typedef struct { uint8_t on, prio, cc, ratio, offs, is_rgb; } Layer;
typedef struct { uint32_t rgb; uint8_t prio, cc, ratio, offs; } Pix;

static unsigned p16(uint32_t a)
{
    a &= 0x7ffffu;
    return (unsigned)((g_nx->vdp2[a] << 8) | g_nx->vdp2[(a + 1u) & 0x7ffffu]);
}

static uint32_t rgb555(unsigned v)
{
    unsigned r = v & 31u, g = (v >> 5) & 31u, b = (v >> 10) & 31u;
    return (r << 19) | (g << 11) | (b << 3);
}

static uint32_t cram(unsigned i)
{
    unsigned mode = (R2(0x0e) >> 12) & 3u;
    if (mode == 2u) {
        const uint8_t *p = &g_nx->cram[(i * 4u) & 0xffcu];
        return ((uint32_t)p[3] << 16) | ((uint32_t)p[2] << 8) | p[1];
    } else {
        const uint8_t *p = &g_nx->cram[(i * 2u) & (mode ? 0xffeu : 0x7feu)];
        return rgb555((unsigned)((p[0] << 8) | p[1]));
    }
}

static unsigned special_dot(int n, unsigned dot)
{
    unsigned codes = (R2(0x24) >> n) & 1u ? R2(0x26) >> 8 : R2(0x26) & 255u;
    return (codes >> ((dot & 15u) >> 1)) & 1u ? 4u : 0u;
}

/* Colour of a normal background at a display position; 0 when transparent.
 * special: 1 the character's own priority bit, 2 its colour calculation bit,
 * 4 the dot is one of the special function codes (registers 24h, 26h). */
static int nbg(int n, int x, int y, uint32_t *rgb, unsigned *special)
{
    static const uint8_t sx_reg[4] = {0x70, 0x80, 0x90, 0x94};
    unsigned ch = R2(n < 2 ? 0x28 : 0x2a), cfg, bitmap = 0, depth, big, tp;
    unsigned caos, pal, dot, bmsize = 0;
    uint32_t char_a, base;
    int scx, scy, cx, cy;

    if (n < 2) {
        uint32_t zx = ((uint32_t)R2(0x78 + n * 16) << 16) | R2(0x7a + n * 16);
        uint32_t zy = ((uint32_t)R2(0x7c + n * 16) << 16) | R2(0x7e + n * 16);
        uint32_t ox = ((uint32_t)R2(sx_reg[n]) << 16) | R2(sx_reg[n] + 2);
        uint32_t oy = ((uint32_t)R2(sx_reg[n] + 4) << 16) | R2(sx_reg[n] + 6);
        cfg = n ? ch >> 8 : ch;
        big = cfg & 1u; bitmap = (cfg >> 1) & 1u; bmsize = (cfg >> 2) & 3u;
        depth = (cfg >> 4) & (n ? 3u : 7u);
        scx = (int)((ox + (uint32_t)x * zx) >> 16);
        scy = (int)((oy + (uint32_t)y * zy) >> 16);
    } else {
        cfg = n == 3 ? ch >> 4 : ch;
        big = cfg & 1u; depth = (cfg >> 1) & 1u;
        scx = x + (int)R2(sx_reg[n]); scy = y + (int)R2(sx_reg[n] + 2);
    }
    tp = (R2(0x20) >> (8 + n)) & 1u;       /* transparent code is shown */
    caos = (R2(0xe4) >> (n * 4)) & 7u;
    if (bitmap) {
        int w = (bmsize & 2u) ? 1024 : 512, h = (bmsize & 1u) ? 512 : 256;
        uint32_t i;
        cx = scx & (w - 1); cy = scy & (h - 1);
        base = ((R2(0x3c) >> (n * 4)) & 7u) * 0x20000u;
        pal = (R2(0x2c) >> (n * 8)) & 0x37u;
        *special = ((pal >> 5) & 1u) | ((pal >> 3) & 2u);
        pal &= 7u;
        i = (uint32_t)(cy * w + cx);
        switch (depth) {
        case 0:
            dot = g_nx->vdp2[(base + (i >> 1)) & 0x7ffffu];
            dot = (i & 1u) ? dot & 15u : dot >> 4;
            if (!dot && !tp) return 0;
            *special |= special_dot(n, dot);
            *rgb = cram((caos << 8) + (pal << 8) + dot);
            return 1;
        case 1:
            dot = g_nx->vdp2[(base + i) & 0x7ffffu];
            if (!dot && !tp) return 0;
            *special |= special_dot(n, dot);
            *rgb = cram((caos << 8) + (pal << 8) + dot);
            return 1;
        case 2:
            dot = p16(base + i * 2u) & 0x7ffu;
            if (!dot && !tp) return 0;
            *special |= special_dot(n, dot);
            *rgb = cram((caos << 8) + dot);
            return 1;
        default:
            dot = p16(base + i * 2u);
            if (!(dot & 0x8000u) && !tp) return 0;
            *special |= special_dot(n, dot);
            *rgb = rgb555(dot);
            return 1;
        }
    } else {
        unsigned pncn = R2(0x30 + n * 2), plsz = (R2(0x3a) >> (n * 2)) & 3u;
        unsigned mp = R2(0x40 + n * 4 + ((scy & 512 << (plsz >> 1)) ? 2 : 0));
        int two = !(pncn & 0x8000u), pw = (plsz & 1u) ? 1024 : 512;
        int ph = (plsz & 2u) ? 1024 : 512, cells = big ? 32 : 64, cs = big ? 16 : 8;
        uint32_t pagesz = (uint32_t)(cells * cells) * (two ? 4u : 2u), pn;
        unsigned plane, hf = 0, vf = 0, tile, words;
        int px, py, pageno, tx, ty;
        plane = (scx & pw) ? (mp >> 8) & 0x3fu : mp & 0x3fu;
        plane |= ((R2(0x3c) >> (n * 4)) & 7u) << 6;
        px = scx & (pw - 1); py = scy & (ph - 1);
        /* plane start is aligned to its size */
        plane &= ~((plsz & 1u) | ((plsz & 2u)));
        pageno = (px >> 9) + (py >> 9) * ((plsz & 1u) ? 2 : 1);
        tx = (px & 511) / cs; ty = (py & 511) / cs;
        pn = (uint32_t)plane * pagesz + (uint32_t)pageno * pagesz +
             (uint32_t)(ty * cells + tx) * (two ? 4u : 2u);
        cx = px & (cs - 1); cy = py & (cs - 1);
        if (two) {
            unsigned a = p16(pn), b = p16(pn + 2u);
            vf = a >> 15; hf = (a >> 14) & 1u; pal = a & 0x7fu; tile = b & 0x7fffu;
            *special = ((a >> 13) & 1u) | ((a >> 11) & 2u);
        } else {
            unsigned a = p16(pn), spl = (pncn >> 5) & 7u, spc = pncn & 31u;
            *special = ((pncn >> 9) & 1u) | ((pncn >> 7) & 2u);
            if (depth == 0) pal = (a >> 12) | (spl << 4); else pal = (a >> 8) & 0x70u;
            if (!(pncn & 0x4000u)) {
                hf = (a >> 10) & 1u; vf = (a >> 11) & 1u; tile = a & 0x3ffu;
                tile = big ? (tile << 2) | (spc & 3u) | ((spc & 0x1cu) << 10)
                           : tile | (spc << 10);
            } else {
                tile = a & 0xfffu;
                tile = big ? (tile << 2) | (spc & 3u) | ((spc & 0x10u) << 10)
                           : tile | ((spc & 0x1cu) << 10);
            }
        }
        if (hf) cx = cs - 1 - cx;
        if (vf) cy = cs - 1 - cy;
        words = depth == 0 ? 1u : depth == 1 ? 2u : 4u;
        if (big) { tile += (unsigned)((cx >> 3) + (cy >> 3) * 2) * words; cx &= 7; cy &= 7; }
        char_a = (uint32_t)tile * 32u;
        if (depth == 0) {
            dot = g_nx->vdp2[(char_a + (uint32_t)(cy * 4 + (cx >> 1))) & 0x7ffffu];
            dot = (cx & 1) ? dot & 15u : dot >> 4;
            if (!dot && !tp) return 0;
            *special |= special_dot(n, dot);
            *rgb = cram((caos << 8) + pal * 16u + dot);
        } else if (depth == 1) {
            dot = g_nx->vdp2[(char_a + (uint32_t)(cy * 8 + cx)) & 0x7ffffu];
            if (!dot && !tp) return 0;
            *special |= special_dot(n, dot);
            *rgb = cram((caos << 8) + (pal & 0x70u) * 16u + dot);
        } else {
            dot = p16(char_a + (uint32_t)(cy * 8 + cx) * 2u);
            if (depth == 2) {
                if (!(dot & 0x7ffu) && !tp) return 0;
                *special |= special_dot(n, dot);
                *rgb = cram((caos << 8) + (dot & 0x7ffu));
            } else {
                if (!(dot & 0x8000u) && !tp) return 0;
                *special |= special_dot(n, dot);
                *rgb = rgb555(dot);
            }
        }
        return 1;
    }
}

/* Window test for a layer's control byte: 1 means the pixel is hidden. */
static int windowed(unsigned ctl, int x, int y)
{
    int k, any = 0, hide = (ctl & 0x80u) ? 1 : 0;
    for (k = 0; k < 2; k++) {
        if (ctl & (2u << (k * 2))) {
            unsigned sx = R2(0xc0 + k * 8), sy = R2(0xc2 + k * 8);
            unsigned ex = R2(0xc4 + k * 8), ey = R2(0xc6 + k * 8);
            int in = x >= (int)(sx >> 1) && x <= (int)(ex >> 1) && y >= (int)sy && y <= (int)ey;
            int area = (ctl & (1u << (k * 2))) ? in : !in; /* 1: outside is shown */
            if (!any) { any = 1; hide = area; }
            else if (ctl & 0x80u) hide = hide && area;
            else hide = hide || area;
        }
    }
    return any ? hide : 0;
}

static uint32_t offset_colour(uint32_t c, unsigned sel)
{
    int k, ch[3];
    for (k = 0; k < 3; k++) {
        int o = (int)(R2(0x114 + (sel ? 6 : 0) + k * 2) & 0x1ffu);
        if (o & 0x100) o -= 0x200;
        ch[k] = (int)((c >> (16 - k * 8)) & 255u) + o;
        if (ch[k] < 0) ch[k] = 0;
        if (ch[k] > 255) ch[k] = 255;
    }
    return ((uint32_t)ch[0] << 16) | ((uint32_t)ch[1] << 8) | (uint32_t)ch[2];
}

static uint32_t mix(uint32_t a, uint32_t b, unsigned ratio, int add)
{
    uint32_t out = 0;
    int k;
    for (k = 0; k < 24; k += 8) {
        unsigned x = (a >> k) & 255u, y = (b >> k) & 255u, z;
        if (add) { z = x + y; if (z > 255u) z = 255u; }
        else z = (x * (31u - ratio) + y * (ratio + 1u)) >> 5;
        out |= (uint32_t)z << k;
    }
    return out;
}

static int sprite_pixel(unsigned raw, Pix *out, int *shadow)
{
    static const uint8_t pri_shift[8] = {14, 13, 14, 13, 13, 12, 12, 12};
    static const uint8_t pri_mask[8] = {3, 7, 1, 3, 3, 7, 7, 7};
    static const uint8_t cc_shift[8] = {11, 11, 11, 11, 10, 11, 10, 9};
    static const uint8_t cc_mask[8] = {7, 3, 7, 3, 7, 1, 3, 7};
    static const uint16_t dc_mask[8] = {0x7ff, 0x7ff, 0x7ff, 0x7ff, 0x3ff, 0x7ff, 0x3ff, 0x1ff};
    unsigned ctl = R2(0xe0), type = ctl & 15u, pr, cr, prio;

    *shadow = 0;
    if ((ctl & 0x20u) && (raw & 0x8000u)) {
        prio = R2(0xf0) & 7u;
        cr = R2(0x100) & 31u;
        out->rgb = rgb555(raw);
    } else {
        unsigned dc;
        type &= 7u;                      /* 16 bit frame buffer types */
        dc = raw & dc_mask[type];
        if (!dc && !(raw & 0x7fffu)) return 0;
        pr = (raw >> pri_shift[type]) & pri_mask[type];
        cr = (raw >> cc_shift[type]) & cc_mask[type];
        prio = (R2(0xf0 + (pr >> 1) * 2) >> ((pr & 1u) * 8u)) & 7u;
        cr = (R2(0x100 + (cr >> 1) * 2) >> ((cr & 1u) * 8u)) & 31u;
        if (dc == (unsigned)(dc_mask[type] & ~1u)) { *shadow = 1; out->prio = (uint8_t)prio; return 1; }
        if (!dc) return 0;
        out->rgb = cram((((R2(0xe6) >> 4) & 7u) << 8) + dc);
    }
    if (!prio) return 0;
    out->prio = (uint8_t)prio;
    out->ratio = (uint8_t)cr;
    out->offs = (uint8_t)((R2(0x110) >> 6) & 1u) | (uint8_t)(((R2(0x112) >> 6) & 1u) << 1);
    out->cc = 0;
    if (R2(0xec) & 0x40u) {
        unsigned cond = (ctl >> 12) & 3u, num = (ctl >> 8) & 7u;
        if (cond == 0) out->cc = prio <= num;
        else if (cond == 1) out->cc = prio == num;
        else if (cond == 2) out->cc = prio >= num;
        else out->cc = 1;
    }
    return 1;
}

void nexus_v1_play_video_compose(Nexus_V1_PlayVideo *v)
{
    static const uint8_t wctl[4] = {0xd1, 0xd0, 0xd3, 0xd2};
    unsigned bgon = R2(0x20), ccctl = R2(0xec), tv = R2(0), i;
    unsigned prina = R2(0xf8), prinb = R2(0xfa), n;
    const uint16_t *fb = v->fb[v->draw ^ 1];
    unsigned prio[4], ratio[4];
    uint32_t back;
    int x, y, hires = (int)((tv >> 1) & 1u), yshift;

    v->width = (tv & 1u) ? 352 : 320;
    if (hires) v->width *= 2;
    v->height = ((tv >> 4) & 3u) == 1 ? 240 : ((tv >> 4) & 3u) == 2 ? 256 : 224;
    yshift = ((tv >> 6) & 3u) == 3u ? 1 : 0;
    v->height <<= yshift;
    if (!(tv & 0x8000u)) {
        memset(v->rgb, 0, sizeof v->rgb);
        return;
    }
    prio[0] = prina & 7u; prio[1] = (prina >> 8) & 7u;
    prio[2] = prinb & 7u; prio[3] = (prinb >> 8) & 7u;
    ratio[0] = R2(0x108) & 31u; ratio[1] = (R2(0x108) >> 8) & 31u;
    ratio[2] = R2(0x10a) & 31u; ratio[3] = (R2(0x10a) >> 8) & 31u;
    for (y = 0; y < v->height; y++) {
        uint32_t ba = ((uint32_t)(R2(0xac) & 7u) << 16 | R2(0xae)) * 2u;
        if (R2(0xac) & 0x8000u) ba += (uint32_t)y * 2u;
        back = rgb555(p16(ba));
        for (x = 0; x < v->width; x++) {
            Pix top[2], s;
            int cnt = 0, shadow = 0, shadow_prio = -1, k, ins;
            memset(top, 0, sizeof top);
            top[0].rgb = back; top[1].rgb = back;
            top[0].offs = (uint8_t)(((R2(0x110) >> 5) & 1u) | (((R2(0x112) >> 5) & 1u) << 1));
            top[1].offs = top[0].offs;
            memset(&s, 0, sizeof s);
            if (!windowed(R2(0xd4) & 255u, x, y) &&
                sprite_pixel(fb[(y >> yshift) * NEXUS_V1_PLAY_FB_W + ((x >> hires) & 511)], &s, &shadow)) {
                if (shadow) shadow_prio = s.prio;
                else { top[1] = top[0]; top[0] = s; cnt = 1; }
            }
            for (n = 0; n < 4; n++) {
                Pix q;
                unsigned special = 0, how;
                if (!(bgon & (1u << n)) || !prio[n]) continue;
                if (windowed(g_nx->vdp2_regs[wctl[n]], x, y)) continue;
                if (!nbg((int)n, x, y, &q.rgb, &special)) continue;
                q.prio = (uint8_t)prio[n];
                q.cc = (uint8_t)((ccctl >> n) & 1u);
                how = (R2(0xea) >> (n * 2)) & 3u;  /* priority by character or dot */
                if (how) {
                    unsigned on = how == 1 ? special & 1u : (special & 5u) == 5u;
                    q.prio = (uint8_t)((prio[n] & 6u) | on);
                }
                how = (R2(0xee) >> (n * 2)) & 3u;  /* and colour calculation */
                if (how == 1 && !(special & 2u)) q.cc = 0;
                else if (how == 2 && (special & 6u) != 6u) q.cc = 0;
                q.ratio = (uint8_t)ratio[n];
                q.offs = (uint8_t)(((R2(0x110) >> n) & 1u) | (((R2(0x112) >> n) & 1u) << 1));
                /* sprite wins ties, then lower background numbers */
                for (ins = 0, k = 0; k < cnt; k++) if (top[k].prio >= q.prio) ins = k + 1;
                if (ins == 0) { top[1] = top[0]; top[0] = q; }
                else if (ins == 1) top[1] = q;
                if (cnt < 2) cnt++;
            }
            {
                uint32_t c = top[0].rgb;
                if (cnt && top[0].cc)
                    c = mix(c, top[1].rgb,
                            (ccctl & 0x200u) ? top[1].ratio : top[0].ratio,
                            (ccctl & 0x100u) != 0);
                if (top[0].offs & 1u) c = offset_colour(c, top[0].offs >> 1);
                if (shadow_prio >= (int)top[0].prio) c = (c >> 1) & 0x7f7f7fu;
                v->rgb[y * v->width + x] = c;
            }
        }
    }
    (void)i;
}

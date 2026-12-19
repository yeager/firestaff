#include "nexus_v1_vdp2_scene_compositor.h"
#include "nexus_v1_vdp2_tilemap_capture_compositor.h"
#include "nexus_v1_vdp2_tilemap_capture_compositor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_exact(const char *path, uint8_t *out, size_t size)
{
    FILE *f = fopen(path, "rb");
    int ok;
    if (!f) return 0;
    ok = fread(out, 1, size, f) == size && fgetc(f) == EOF;
    fclose(f);
    return ok;
}

static unsigned word_at(const uint8_t *p)
{
    return ((unsigned)p[0] << 8U) | p[1];
}

static int all_bytes_are(const void *data, size_t size, uint8_t value)
{
    const uint8_t *p = data;
    size_t i;
    for (i = 0; i < size; ++i) if (p[i] != value) return 0;
    return 1;
}

static int check_scanline_binding(const uint8_t *registers)
{
    Nexus_V1_Vdp2YmirNbg0RowState rows0[NEXUS_FB_H], rows1[NEXUS_FB_H];
    Nexus_V1_Vdp2Nbg2LineState lines2[NEXUS_FB_H];
    uint8_t *snapshots = malloc(NEXUS_FB_H * 512U);
    const unsigned fixed[] = {0x00U, 0x0eU, 0x28U, 0x44U, 0x98U, 0xe4U, 0x100U, 0x11eU};
    size_t y, i;
    int ok = 0;
    if (!snapshots) return 0;
    for (y = 0; y < NEXUS_FB_H; ++y) memcpy(snapshots + y * 512U, registers, 512U);
    /* Each scroll lane may change independently on a later line. */
    snapshots[(NEXUS_FB_H - 1U) * 512U + 0x71U] ^= 1U;
    snapshots[(NEXUS_FB_H - 1U) * 512U + 0x81U] ^= 1U;
    snapshots[(NEXUS_FB_H - 1U) * 512U + 0x91U] ^= 1U;
    if (!nexus_v1_vdp2_scene_build_gameplay_scanlines(rows0, rows1, lines2,
            NEXUS_FB_H, registers, 512U, snapshots, 512U, NEXUS_FB_H) ||
        rows0[NEXUS_FB_H - 1U].scroll_h_11_8 == rows0[0].scroll_h_11_8 ||
        rows1[NEXUS_FB_H - 1U].scroll_h_11_8 == rows1[0].scroll_h_11_8 ||
        lines2[NEXUS_FB_H - 1U].scroll_x == lines2[0].scroll_x) goto done;
    for (i = 0; i < sizeof(fixed) / sizeof(fixed[0]); ++i) {
        uint8_t *changed = snapshots + (NEXUS_FB_H - 1U) * 512U + fixed[i] + 1U;
        *changed ^= 1U;
        memset(rows0, 0x55, sizeof(rows0));
        memset(rows1, 0x55, sizeof(rows1));
        memset(lines2, 0x55, sizeof(lines2));
        if (nexus_v1_vdp2_scene_build_gameplay_scanlines(rows0, rows1, lines2,
                NEXUS_FB_H, registers, 512U, snapshots, 512U, NEXUS_FB_H) ||
            !all_bytes_are(rows0, sizeof(rows0), 0x55) ||
            !all_bytes_are(rows1, sizeof(rows1), 0x55) ||
            !all_bytes_are(lines2, sizeof(lines2), 0x55)) goto done;
        *changed ^= 1U;
    }
    ok = 1;
done:
    free(snapshots);
    return ok;
}

static uint32_t expanded_rgb555(unsigned word)
{
    unsigned r = word & 31U, g = (word >> 5U) & 31U, b = (word >> 10U) & 31U;
    return UINT32_C(0xff000000) | ((r * 8U + r / 4U) << 16U) |
        ((g * 8U + g / 4U) << 8U) | (b * 8U + b / 4U);
}

static uint32_t shifted_rgb555(unsigned word)
{
    return UINT32_C(0xff000000) | ((word & 31U) << 19U) |
        (((word >> 5U) & 31U) << 11U) | (((word >> 10U) & 31U) << 3U);
}

static uint32_t saturated_rgb(uint32_t a, uint32_t b)
{
    unsigned shift;
    uint32_t result = UINT32_C(0xff000000);
    for (shift = 0; shift < 24U; shift += 8U) {
        unsigned v = ((a >> shift) & 255U) + ((b >> shift) & 255U);
        result |= (v > 255U ? 255U : v) << shift;
    }
    return result;
}

static uint32_t weighted_rgb(uint32_t top, uint32_t bottom, unsigned weight)
{
    unsigned shift;
    uint32_t result = UINT32_C(0xff000000);
    for (shift = 0; shift < 24U; shift += 8U) {
        unsigned value = (((top >> shift) & 255U) * weight +
            ((bottom >> shift) & 255U) * (32U - weight)) / 32U;
        result |= value << shift;
    }
    return result;
}

static uint32_t offset_rgb(uint32_t color, int red, int green, int blue)
{
    int offsets[3] = {red, green, blue};
    unsigned c, result = 0xff000000U;
    for (c = 0; c < 3U; ++c) {
        unsigned shift = 16U - c * 8U;
        int value = (int)((color >> shift) & 255U) + offsets[c];
        if (value < 0) value = 0;
        if (value > 255) value = 255;
        result |= (unsigned)value << shift;
    }
    return result;
}

static Nexus_V1_Vdp2YmirNbg0RowState scroll_row(const uint8_t *r, unsigned start)
{
    Nexus_V1_Vdp2YmirNbg0RowState row = {0};
    row.row_count = NEXUS_FB_H;
    row.scroll_h_11_8 = ((word_at(r + start) & 0x7ffU) << 8U) | (word_at(r + start + 2U) >> 8U);
    row.scroll_v_11_8 = ((word_at(r + start + 4U) & 0x7ffU) << 8U) | (word_at(r + start + 6U) >> 8U);
    row.increment_h_8_8 = (uint16_t)(((word_at(r + start + 8U) & 7U) << 8U) | (word_at(r + start + 10U) >> 8U));
    row.increment_v_8_8 = (uint16_t)(((word_at(r + start + 12U) & 7U) << 8U) | (word_at(r + start + 14U) >> 8U));
    return row;
}

/* Derive layer-disable cases from the authenticated frame's registers.
 * The same state must render identically through static and line paths. */
static int check_disabled_layers(const uint8_t *vram, const uint8_t *cram,
    const uint8_t *registers, const Nexus_V1_SceneVdp1WordSurface *display)
{
    Nexus_V1_Vdp2SceneFrame *a = malloc(sizeof(*a)), *b = malloc(sizeof(*b));
    Nexus_V1_Vdp2YmirNbg0RowState *rows0 = malloc(NEXUS_FB_H * sizeof(*rows0));
    Nexus_V1_Vdp2YmirNbg0RowState *rows1 = malloc(NEXUS_FB_H * sizeof(*rows1));
    Nexus_V1_Vdp2Nbg2LineState *rows2 = malloc(NEXUS_FB_H * sizeof(*rows2));
    uint8_t *lines = malloc(NEXUS_FB_H * 512U), regs[512];
    Nexus_V1_Vdp2SceneInput input = {0};
    Nexus_V1_Vdp2SceneGameplayReceipt receipt;
    unsigned mask;
    size_t y;
    int ok = 0;
    if (!a || !b || !rows0 || !rows1 || !rows2 || !lines) goto done;
    input.display = display; input.display_state_verified = 1;
    input.vram = vram; input.vram_size = NEXUS_V1_SATURN_VDP2_VRAM_BYTES;
    input.cram = cram; input.cram_size = NEXUS_V1_SATURN_VDP2_CRAM_BYTES;
    input.registers = regs; input.registers_size = sizeof(regs);
    for (mask = 0; mask < 8U; ++mask) {
        memcpy(regs, registers, sizeof(regs));
        regs[0x20] = 0; regs[0x21] = (uint8_t)mask;
        for (y = 0; y < NEXUS_FB_H; ++y) memcpy(lines + y * 512U, regs, 512U);
        if (!nexus_v1_vdp2_scene_build_gameplay_scanlines(rows0, rows1, rows2,
                NEXUS_FB_H, regs, sizeof(regs), lines, 512U, NEXUS_FB_H) ||
            !nexus_v1_vdp2_scene_compose_gameplay(a, &input, &receipt) ||
            (!(mask & 1U) && receipt.nbg0_pixels) ||
            (!(mask & 2U) && receipt.nbg1_pixels) ||
            (!(mask & 4U) && receipt.nbg2_pixels) ||
            receipt.nbg0_pixels + receipt.nbg1_pixels + receipt.nbg2_pixels +
            receipt.vdp1_rgb_pixels + receipt.vdp1_palette_pixels +
            receipt.back_pixels != NEXUS_FB_W * NEXUS_FB_H ||
            !nexus_v1_vdp2_scene_compose_gameplay_scanlines(b, &input, rows0,
                NEXUS_FB_H, rows1, NEXUS_FB_H, rows2, NEXUS_FB_H, 1, &receipt) ||
            memcmp(a, b, sizeof(*a))) {
            fprintf(stderr, "Disabled background comparison failed for BGON=%u\n", mask);
            goto done;
        }
    }
    ok = 1;
done:
    free(lines); free(rows2); free(rows1); free(rows0); free(b); free(a);
    return ok;
}

static int check_gameplay_normal_scanlines(const uint8_t *vram, const uint8_t *cram,
    const uint8_t *registers, const Nexus_V1_SceneVdp1WordSurface *display)
{
    Nexus_V1_Vdp2SceneFrame *base = malloc(sizeof(*base));
    Nexus_V1_Vdp2SceneFrame *shifted = malloc(sizeof(*shifted));
    Nexus_V1_Vdp2SceneFrame *actual = malloc(sizeof(*actual));
    Nexus_V1_Vdp2SceneInput input = {0};
    Nexus_V1_Vdp2SceneGameplayReceipt receipt;
    Nexus_V1_Vdp2YmirNbg0RowState nbg0, nbg1[2];
    Nexus_V1_Vdp2Nbg2LineState nbg2[NEXUS_FB_H];
    Nexus_V1_Vdp2YmirNbg0RowState *built = malloc(NEXUS_FB_H * sizeof(*built));
    uint8_t *snapshots = malloc(NEXUS_FB_H * 512U);
    uint8_t regs[512];
    uint32_t h;
    size_t i = 0, changed = 0;
    int ok = 0, stage = 0;
    if (!base || !shifted || !actual || !built || !snapshots ||
        !check_scanline_binding(registers)) goto done;
    input.display = display; input.display_state_verified = 1;
    input.vram = vram; input.vram_size = NEXUS_V1_SATURN_VDP2_VRAM_BYTES;
    input.cram = cram; input.cram_size = NEXUS_V1_SATURN_VDP2_CRAM_BYTES;
    input.registers = registers; input.registers_size = sizeof(regs);
    nbg0 = scroll_row(registers, 0x70U);
    nbg1[0] = scroll_row(registers, 0x80U);
    for (i = 0; i < NEXUS_FB_H; ++i) memcpy(snapshots + i * 512U, registers, 512U);
    if (!nexus_v1_vdp2_scene_build_normal_rows(built, NEXUS_FB_H, snapshots, 512U,
            NEXUS_FB_H, 1U)) goto done;
    if (!nexus_v1_vdp2_scene_build_nbg2_lines(nbg2, NEXUS_FB_H, snapshots, 512U,
            NEXUS_FB_H)) goto done;
    for (i = 0; i < NEXUS_FB_H; ++i)
        if (nbg2[i].scroll_x != (word_at(registers + 0x90U) & 0x7ffU) ||
            nbg2[i].scroll_y != (word_at(registers + 0x92U) & 0x7ffU)) goto done;
    for (i = 0; i < NEXUS_FB_H; ++i) {
        if (built[i].first_output_row != i || built[i].row_count != 1U ||
            built[i].scroll_h_11_8 != nbg1[0].scroll_h_11_8 ||
            built[i].scroll_v_11_8 != nbg1[0].scroll_v_11_8 ||
            built[i].fractional_scroll_y_11_8 != i * nbg1[0].increment_v_8_8) goto done;
    }
    /* A line-scroll enable must reject the entire snapshot sequence. */
    snapshots[(NEXUS_FB_H - 1U) * 512U + 0x98U] |= 1U;
    if (nexus_v1_vdp2_scene_build_normal_rows(built, NEXUS_FB_H, snapshots, 512U,
            NEXUS_FB_H, 1U)) goto done;
    snapshots[(NEXUS_FB_H - 1U) * 512U + 0x23U] |= 4U;
    if (nexus_v1_vdp2_scene_build_nbg2_lines(nbg2, NEXUS_FB_H, snapshots, 512U,
            NEXUS_FB_H)) goto done;
    stage = 1;
    if (!nexus_v1_vdp2_scene_compose_gameplay(base, &input, &receipt) ||
        !nexus_v1_vdp2_scene_compose_gameplay_layer_rows(actual, &input, &nbg0, 1,
            nbg1, 1, 1, &receipt) || memcmp(base, actual, sizeof(*base))) goto done;
    memcpy(regs, registers, sizeof(regs));
    h = (nbg1[0].scroll_h_11_8 + 17U * 256U) & 0x7ffffU;
    regs[0x80] = (uint8_t)(h >> 16U); regs[0x81] = (uint8_t)(h >> 8U);
    regs[0x82] = (uint8_t)h; regs[0x83] = 0;
    input.registers = regs;
    stage = 2;
    if (!nexus_v1_vdp2_scene_compose_gameplay(shifted, &input, &receipt)) goto done;
    input.registers = registers;
    nbg1[0].row_count = 1;
    nbg1[1] = nbg1[0]; nbg1[1].first_output_row = 1;
    nbg1[1].row_count = NEXUS_FB_H - 1; nbg1[1].scroll_h_11_8 = h;
    nbg1[1].fractional_scroll_y_11_8 = 1U * nbg1[0].increment_v_8_8;
    stage = 3;
    if (!nexus_v1_vdp2_scene_compose_gameplay_layer_rows(actual, &input, &nbg0, 1,
            nbg1, 2, 1, &receipt)) goto done;
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
        if (actual->rgba[i] != (i < NEXUS_FB_W ? base->rgba[i] : shifted->rgba[i])) goto done;
        if (actual->rgba[i] != base->rgba[i]) ++changed;
    }
    if (!changed) goto done;
    /* Compare NBG2 line state with the same static and shifted memory. */
    nbg1[0] = scroll_row(registers, 0x80U);
    if (!nexus_v1_vdp2_scene_compose_gameplay_scanlines(actual, &input, &nbg0, 1,
            nbg1, 1, nbg2, NEXUS_FB_H, 1, &receipt) ||
        memcmp(base, actual, sizeof(*base))) goto done;
    memcpy(regs, registers, sizeof(regs));
    h = (nbg2[0].scroll_x + 17U) & 0x7ffU;
    regs[0x90] = (uint8_t)(h >> 8U); regs[0x91] = (uint8_t)h;
    {
        unsigned v = (nbg2[0].scroll_y + 3U) & 0x7ffU;
        regs[0x92] = (uint8_t)(v >> 8U); regs[0x93] = (uint8_t)v;
        for (i = 1; i < NEXUS_FB_H; ++i) nbg2[i].scroll_y = (uint16_t)v;
    }
    input.registers = regs;
    if (!nexus_v1_vdp2_scene_compose_gameplay(shifted, &input, &receipt)) goto done;
    input.registers = registers;
    for (i = 1; i < NEXUS_FB_H; ++i) nbg2[i].scroll_x = (uint16_t)h;
    if (!nexus_v1_vdp2_scene_compose_gameplay_scanlines(actual, &input, &nbg0, 1,
            nbg1, 1, nbg2, NEXUS_FB_H, 1, &receipt)) goto done;
    changed = 0;
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
        if (actual->rgba[i] != (i < NEXUS_FB_W ? base->rgba[i] : shifted->rgba[i])) goto done;
        if (actual->rgba[i] != base->rgba[i]) ++changed;
    }
    if (!changed) goto done;
    memset(actual, 0x55, sizeof(*actual)); nbg2[1].scroll_x = 0x800U;
    if (nexus_v1_vdp2_scene_compose_gameplay_scanlines(actual, &input, &nbg0, 1,
            nbg1, 1, nbg2, NEXUS_FB_H, 1, &receipt) ||
        actual->rgba[0] != UINT32_C(0x55555555)) goto done;
    memset(actual, 0x55, sizeof(*actual)); nbg1[1].first_output_row++;
    if (nexus_v1_vdp2_scene_compose_gameplay_layer_rows(actual, &input, &nbg0, 1,
            nbg1, 2, 1, &receipt) || actual->rgba[0] != UINT32_C(0x55555555)) goto done;
    ok = 1;
done:
    if (!ok) fprintf(stderr, "Normal background scanline comparison failed, stage=%d changed=%zu pixel=%zu\n", stage, changed, i);
    free(snapshots); free(built); free(actual); free(shifted); free(base);
    return ok;
}

static int check_gameplay_nbg0_rows(const uint8_t *vram, const uint8_t *cram,
    const uint8_t *registers, const Nexus_V1_SceneVdp1WordSurface *display)
{
    Nexus_V1_Vdp2SceneFrame *base = malloc(sizeof(*base));
    Nexus_V1_Vdp2SceneFrame *shifted = malloc(sizeof(*shifted));
    Nexus_V1_Vdp2SceneFrame *actual = malloc(sizeof(*actual));
    Nexus_V1_Vdp2SceneInput input = {0};
    Nexus_V1_Vdp2SceneGameplayReceipt receipt;
    Nexus_V1_Vdp2YmirNbg0RowState rows[2] = {{0}};
    uint8_t regs[512];
    uint32_t h, v;
    unsigned ih, iv;
    size_t i, changed = 0;
    int ok = 0;
    if (!base || !shifted || !actual) goto done;
    input.display = display; input.display_state_verified = 1;
    input.vram = vram; input.vram_size = NEXUS_V1_SATURN_VDP2_VRAM_BYTES;
    input.cram = cram; input.cram_size = NEXUS_V1_SATURN_VDP2_CRAM_BYTES;
    input.registers = registers; input.registers_size = sizeof(regs);
    h = ((word_at(registers + 0x70) & 0x7ffU) << 8U) | (word_at(registers + 0x72) >> 8U);
    v = ((word_at(registers + 0x74) & 0x7ffU) << 8U) | (word_at(registers + 0x76) >> 8U);
    ih = ((word_at(registers + 0x78) & 7U) << 8U) | (word_at(registers + 0x7a) >> 8U);
    iv = ((word_at(registers + 0x7c) & 7U) << 8U) | (word_at(registers + 0x7e) >> 8U);
    rows[0] = (Nexus_V1_Vdp2YmirNbg0RowState){0, NEXUS_FB_H, h, v, (uint16_t)ih, (uint16_t)iv, 0, 0};
    if (!nexus_v1_vdp2_scene_compose_gameplay(base, &input, &receipt) ||
        !nexus_v1_vdp2_scene_compose_gameplay_rows(actual, &input, rows, 1, 1, &receipt) ||
        memcmp(base, actual, sizeof(*base))) goto done;
    /* Compare a mid-frame horizontal scroll change with a separately
     * composed static register state over the same authentic memory. */
    memcpy(regs, registers, sizeof(regs));
    h = (h + 17U * 256U) & 0x7ffffU;
    regs[0x70] = (uint8_t)(h >> 16U); regs[0x71] = (uint8_t)(h >> 8U);
    regs[0x72] = (uint8_t)h; regs[0x73] = 0;
    input.registers = regs;
    if (!nexus_v1_vdp2_scene_compose_gameplay(shifted, &input, &receipt)) goto done;
    input.registers = registers;
    rows[0].row_count = 100;
    rows[1] = rows[0]; rows[1].first_output_row = 100; rows[1].row_count = NEXUS_FB_H - 100;
    rows[1].scroll_h_11_8 = h; rows[1].fractional_scroll_y_11_8 = 100U * iv;
    if (!nexus_v1_vdp2_scene_compose_gameplay_rows(actual, &input, rows, 2, 1, &receipt)) goto done;
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
        uint32_t expected = i < 100U * NEXUS_FB_W ? base->rgba[i] : shifted->rgba[i];
        if (actual->rgba[i] != expected) goto done;
        if (actual->rgba[i] != base->rgba[i]) ++changed;
    }
    if (!changed) goto done;
    memset(actual, 0x55, sizeof(*actual));
    rows[1].first_output_row++;
    if (nexus_v1_vdp2_scene_compose_gameplay_rows(actual, &input, rows, 2, 1, &receipt) ||
        actual->rgba[0] != UINT32_C(0x55555555) ||
        nexus_v1_vdp2_scene_compose_gameplay_rows(actual, &input, rows, 2, 0, &receipt)) goto done;
    ok = 1;
done:
    free(actual); free(shifted); free(base);
    return ok;
}

static int check_color_offsets(const uint8_t *vram, const uint8_t *cram,
    const uint8_t *registers, const Nexus_V1_SceneVdp1WordSurface *display)
{
    Nexus_V1_Vdp2SceneFrame *base = malloc(sizeof(*base)), *frame = malloc(sizeof(*frame));
    Nexus_V1_Vdp2SceneInput input = {0};
    Nexus_V1_Vdp2SceneGameplayReceipt receipt;
    uint8_t regs[512];
    unsigned bank, i;
    int ok = 0;
    if (!base || !frame) goto done;
    memcpy(regs, registers, sizeof(regs));
    regs[0x110] = regs[0x111] = 0;
    input.vram = vram; input.vram_size = NEXUS_V1_SATURN_VDP2_VRAM_BYTES;
    input.cram = cram; input.cram_size = NEXUS_V1_SATURN_VDP2_CRAM_BYTES;
    input.registers = regs; input.registers_size = sizeof(regs);
    input.display_state_verified = 1; input.display = display;
    if (!nexus_v1_vdp2_scene_compose_gameplay(base, &input, &receipt)) goto done;
    for (bank = 0; bank < 2U; ++bank) {
        static const unsigned words[6] = {64U, 480U, 200U, 256U, 15U, 511U};
        regs[0x111] = 0x67; regs[0x113] = bank ? 0x67 : 0;
        for (i = 0; i < 6U; ++i) {
            regs[0x114 + i * 2U] = (uint8_t)(words[i] >> 8U);
            regs[0x115 + i * 2U] = (uint8_t)words[i];
        }
        if (!nexus_v1_vdp2_scene_compose_gameplay(frame, &input, &receipt)) goto done;
        for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
            uint32_t expected = bank ? offset_rgb(base->rgba[i], -256, 15, -1) :
                                       offset_rgb(base->rgba[i], 64, -32, 200);
            if (frame->rgba[i] != expected) goto done;
        }
    }
    ok = 1;
done:
    free(frame); free(base);
    return ok;
}

static int sprite_below_nbg0(unsigned sprite, const uint8_t *regs)
{
    unsigned index, priority;
    if (!sprite || sprite == 0x8000U) return 1;
    index = (sprite & 0x8000U) ? 0U : ((sprite >> 12U) & 7U);
    priority = (word_at(regs + 0xf0U + (index / 2U) * 2U) >> ((index & 1U) * 8U)) & 7U;
    return priority < 4U;
}

static int check_nbg1_addition(const uint8_t *vram, const uint8_t *cram,
    const uint8_t *registers, const Nexus_V1_SceneVdp1WordSurface *display)
{
    Nexus_V1_Vdp2CapturePlane *p0 = malloc(sizeof(*p0)), *p1 = malloc(sizeof(*p1)),
                             *p2 = malloc(sizeof(*p2));
    Nexus_V1_Vdp2SceneFrame *base = malloc(sizeof(*base)), *added = malloc(sizeof(*added));
    Nexus_V1_Vdp2SceneInput input = {0};
    Nexus_V1_Vdp2Nbg0CapturePlaneReceipt r0;
    Nexus_V1_Vdp2Nbg1CapturePlaneReceipt r1;
    Nexus_V1_Vdp2Nbg2CapturePlaneReceipt r2;
    Nexus_V1_Vdp2SceneGameplayReceipt receipt;
    uint8_t regs[512];
    unsigned i, checked = 0, changed = 0;
    int ok = 0;
    if (!p0 || !p1 || !p2 || !base || !added) goto done;
    memcpy(regs, registers, sizeof(regs));
    regs[0x32] = 0x82; regs[0x33] = 0;
    regs[0x80] = regs[0x84] = 1; regs[0x81] = regs[0x85] = 0x90;
    regs[0x82] = regs[0x83] = regs[0x86] = regs[0x87] = 0;
    regs[0x90] = regs[0x92] = 1; regs[0x91] = regs[0x93] = 0x90;
    regs[0x44] = 0x3e; regs[0x45] = 0x17; regs[0x46] = 0x18; regs[0x47] = 0x17;
    input.vram = vram; input.vram_size = NEXUS_V1_SATURN_VDP2_VRAM_BYTES;
    input.cram = cram; input.cram_size = NEXUS_V1_SATURN_VDP2_CRAM_BYTES;
    input.registers = regs; input.registers_size = sizeof(regs);
    input.display_state_verified = 1; input.display = display;
    if (!nexus_v1_vdp2_scene_decode_nbg0(p0, &input, &r0) ||
        !nexus_v1_vdp2_scene_decode_nbg1(p1, &input, &r1) ||
        !nexus_v1_vdp2_scene_decode_nbg2(p2, &input, &r2) ||
        !nexus_v1_vdp2_scene_compose_gameplay(base, &input, &receipt)) {
        fprintf(stderr, "NBG1 addition baseline failed\n"); goto done;
    }
    regs[0x32] = 0x83;
    if (!nexus_v1_vdp2_scene_compose_gameplay(added, &input, &receipt)) goto done;
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
        if (p1->index_buffer[i] && p0->index_buffer[i] && !p2->index_buffer[i] &&
            sprite_below_nbg0(display->words[i], regs) &&
            base->rgba[i] == p1->rgba_buffer[i]) {
            uint32_t lower = shifted_rgb555(word_at(cram + p0->index_buffer[i] * 2U));
            if (added->rgba[i] != saturated_rgb(base->rgba[i], lower)) {
                fprintf(stderr, "NBG1 addition mismatch at %u\n", i); goto done;
            }
            if (added->rgba[i] != base->rgba[i]) ++changed;
            ++checked;
        }
    }
    regs[0xec] = 0; regs[0xed] = 0x42;
    regs[0x108] = 0x10;
    if (!nexus_v1_vdp2_scene_compose_gameplay(added, &input, &receipt)) goto done;
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
        if (p1->index_buffer[i] && p0->index_buffer[i] && !p2->index_buffer[i] &&
            sprite_below_nbg0(display->words[i], regs) && base->rgba[i] == p1->rgba_buffer[i]) {
            uint32_t lower = shifted_rgb555(word_at(cram + p0->index_buffer[i] * 2U));
            if (added->rgba[i] != weighted_rgb(base->rgba[i], lower, 15U)) {
                fprintf(stderr, "NBG1 ratio mismatch at %u\n", i); goto done;
            }
        }
    }
    /* Select the lower NBG0 ratio while keeping the NBG1 ratio at zero. */
    regs[0xec] = 2; regs[0xed] = 0x42;
    regs[0x108] = 0; regs[0x109] = 16;
    if (!nexus_v1_vdp2_scene_compose_gameplay(added, &input, &receipt)) goto done;
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
        if (p1->index_buffer[i] && p0->index_buffer[i] && !p2->index_buffer[i] &&
            sprite_below_nbg0(display->words[i], regs) && base->rgba[i] == p1->rgba_buffer[i]) {
            uint32_t lower = shifted_rgb555(word_at(cram + p0->index_buffer[i] * 2U));
            if (added->rgba[i] != weighted_rgb(base->rgba[i], lower, 15U)) goto done;
        }
    }
    {
        uint8_t diagnostic_cram[NEXUS_V1_SATURN_VDP2_CRAM_BYTES];
        unsigned mode;
        memcpy(diagnostic_cram, cram, sizeof(diagnostic_cram));
        input.cram = diagnostic_cram;
        regs[0xec] = 1; regs[0xed] = 0x42;
        regs[0x24] = 0; regs[0x25] = 2;
        regs[0x26] = 0x55; regs[0x27] = 0;
        for (mode = 0; mode < 7U; ++mode) {
            unsigned j;
            regs[0x32] = mode >= 5U ? 0x82 : 0x83;
            regs[0xee] = 0;
            regs[0xef] = (uint8_t)((mode < 4U ? mode : mode == 4U ? 3U : mode - 4U) << 2U);
            if (mode == 3U || mode == 4U) for (j = 0; j < sizeof(diagnostic_cram); j += 2U)
                diagnostic_cram[j] = (uint8_t)((diagnostic_cram[j] & 0x7fU) | (mode == 3U ? 0x80U : 0U));
            if (!nexus_v1_vdp2_scene_compose_gameplay(added, &input, &receipt)) goto done;
            for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
                if (p1->index_buffer[i] && p0->index_buffer[i] && !p2->index_buffer[i] &&
                    sprite_below_nbg0(display->words[i], regs) && base->rgba[i] == p1->rgba_buffer[i]) {
                    uint32_t lower = shifted_rgb555(word_at(cram + p0->index_buffer[i] * 2U));
                    int enabled = mode == 0U || mode == 1U || mode == 3U ||
                        (mode == 2U && (0x55U & (1U << ((p1->index_buffer[i] >> 1U) & 7U))));
                    uint32_t expected = enabled ? saturated_rgb(base->rgba[i], lower) : base->rgba[i];
                    if (added->rgba[i] != expected) {
                        fprintf(stderr, "NBG1 special mode %u mismatch at %u\n", mode, i); goto done;
                    }
                }
            }
        }
    }
    if (!checked) fprintf(stderr, "NBG1 addition has no eligible overlap\n");
    ok = checked > 0 && changed > 0;
done:
    free(added); free(base); free(p2); free(p1); free(p0);
    return ok;
}

static int check_sprite_addition(const uint8_t *vram, const uint8_t *cram,
    const uint8_t *registers, const Nexus_V1_SceneVdp1WordSurface *display)
{
    Nexus_V1_Vdp2CapturePlane *p0 = malloc(sizeof(*p0)), *p1 = malloc(sizeof(*p1)),
                             *p2 = malloc(sizeof(*p2));
    Nexus_V1_SceneVdp1WordSurface *sprites = malloc(sizeof(*sprites));
    Nexus_V1_Vdp2SceneFrame *frame = malloc(sizeof(*frame));
    Nexus_V1_Vdp2SceneInput input = {0};
    Nexus_V1_Vdp2Nbg0CapturePlaneReceipt r0;
    Nexus_V1_Vdp2Nbg1CapturePlaneReceipt r1;
    Nexus_V1_Vdp2Nbg2CapturePlaneReceipt r2;
    Nexus_V1_Vdp2SceneGameplayReceipt receipt;
    uint8_t selected[NEXUS_FB_W * NEXUS_FB_H] = {0};
    uint8_t regs[512];
    unsigned i, checked = 0;
    int ok = 0;
    if (!p0 || !p1 || !p2 || !sprites || !frame) goto done;
    input.vram = vram; input.vram_size = NEXUS_V1_SATURN_VDP2_VRAM_BYTES;
    input.cram = cram; input.cram_size = NEXUS_V1_SATURN_VDP2_CRAM_BYTES;
    input.registers = registers; input.registers_size = 512;
    input.display_state_verified = 1;
    if (!nexus_v1_vdp2_scene_decode_nbg0(p0, &input, &r0) ||
        !nexus_v1_vdp2_scene_decode_nbg1(p1, &input, &r1) ||
        !nexus_v1_vdp2_scene_decode_nbg2(p2, &input, &r2)) goto done;
    *sprites = *display;
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
        unsigned code = display->words[i] & 0x3ffU;
        if (p0->index_buffer[i] && !p1->index_buffer[i] && !p2->index_buffer[i] && code != 0x3feU) {
            /* Retag authentic sprite color codes with the observed priority-5 index. */
            sprites->words[i] = (uint16_t)(0x5000U | code);
            selected[i] = 1;
        }
    }
    input.display = sprites;
    if (!nexus_v1_vdp2_scene_compose_gameplay(frame, &input, &receipt)) goto done;
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) if (selected[i]) {
        unsigned code = sprites->words[i] & 0x3ffU;
        uint32_t top = shifted_rgb555(word_at(cram + code * 2U));
        uint32_t lower = shifted_rgb555(word_at(cram + p0->index_buffer[i] * 2U));
        if (frame->rgba[i] != saturated_rgb(top, lower)) goto done;
        ++checked;
    }
    if (!checked) goto done;
    memcpy(regs, registers, sizeof(regs));
    regs[0xec] = 0; regs[0xed] = 0x42;
    regs[0x100] = 0; regs[0x101] = 16;
    input.registers = regs;
    if (!nexus_v1_vdp2_scene_compose_gameplay(frame, &input, &receipt)) goto done;
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) if (selected[i]) {
        unsigned code = sprites->words[i] & 0x3ffU;
        uint32_t top = shifted_rgb555(word_at(cram + code * 2U));
        uint32_t lower = shifted_rgb555(word_at(cram + p0->index_buffer[i] * 2U));
        if (frame->rgba[i] != weighted_rgb(top, lower, 15U)) {
            fprintf(stderr, "Sprite ratio mismatch at %u\n", i); goto done;
        }
    }
    regs[0xec] = 2; regs[0x100] = 0; regs[0x101] = 0;
    regs[0x108] = 0; regs[0x109] = 16;
    if (!nexus_v1_vdp2_scene_compose_gameplay(frame, &input, &receipt)) goto done;
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) if (selected[i]) {
        unsigned code = sprites->words[i] & 0x3ffU;
        uint32_t top = shifted_rgb555(word_at(cram + code * 2U));
        uint32_t lower = shifted_rgb555(word_at(cram + p0->index_buffer[i] * 2U));
        if (frame->rgba[i] != weighted_rgb(top, lower, 15U)) goto done;
        sprites->words[i] = 0x53feU;
    }
    memcpy(regs, registers, sizeof(regs));
    regs[0xe2] = 0; regs[0xe3] = 0;
    input.registers = regs;
    if (!nexus_v1_vdp2_scene_compose_gameplay(frame, &input, &receipt)) goto done;
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) if (selected[i]) {
        uint32_t lower = shifted_rgb555(word_at(cram + p0->index_buffer[i] * 2U));
        if (frame->rgba[i] != lower) goto done;
    }
    regs[0xe3] = 1U;
    if (!nexus_v1_vdp2_scene_compose_gameplay(frame, &input, &receipt)) goto done;
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) if (selected[i]) {
        uint32_t lower = shifted_rgb555(word_at(cram + p0->index_buffer[i] * 2U));
        uint32_t expected = UINT32_C(0xff000000) | ((lower >> 1U) & UINT32_C(0x007f7f7f));
        if (frame->rgba[i] != expected) goto done;
    }
    ok = 1;
done:
    free(frame); free(sprites); free(p2); free(p1); free(p0);
    return ok;
}

static int check_nbg2_color_modes(const uint8_t *vram, const uint8_t *cram,
    const uint8_t *registers, const Nexus_V1_SceneVdp1WordSurface *display)
{
    Nexus_V1_Vdp2SceneFrame *off = malloc(sizeof(*off)), *on = malloc(sizeof(*on)),
                            *actual = malloc(sizeof(*actual));
    Nexus_V1_Vdp2SceneInput input = {0};
    Nexus_V1_Vdp2SceneGameplayReceipt receipt;
    uint8_t regs[512], colors[NEXUS_V1_SATURN_VDP2_CRAM_BYTES];
    unsigned i, changed = 0;
    int ok = 0;
    if (!off || !on || !actual) goto done;
    memcpy(regs, registers, sizeof(regs));
    memcpy(colors, cram, sizeof(colors));
    regs[0xec] = 1; regs[0xed] = 4;
    regs[0xee] = regs[0xef] = 0;
    input.vram = vram; input.vram_size = NEXUS_V1_SATURN_VDP2_VRAM_BYTES;
    input.cram = colors; input.cram_size = sizeof(colors);
    input.registers = regs; input.registers_size = sizeof(regs);
    input.display_state_verified = 1; input.display = display;
    for (i = 0; i < sizeof(colors); i += 2U) colors[i] &= 0x7fU;
    if (!nexus_v1_vdp2_scene_compose_gameplay(on, &input, &receipt)) goto done;
    regs[0xed] = 0;
    if (!nexus_v1_vdp2_scene_compose_gameplay(off, &input, &receipt)) goto done;
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i)
        if (on->rgba[i] != off->rgba[i]) ++changed;
    if (!changed) { fprintf(stderr, "NBG2 color calculation has no visible overlap\n"); goto done; }
    regs[0xed] = 4; regs[0xef] = 0x30;
    if (!nexus_v1_vdp2_scene_compose_gameplay(actual, &input, &receipt) ||
        memcmp(actual->rgba, off->rgba, sizeof(off->rgba))) goto done;
    for (i = 0; i < sizeof(colors); i += 2U) colors[i] |= 0x80U;
    if (!nexus_v1_vdp2_scene_compose_gameplay(actual, &input, &receipt) ||
        memcmp(actual->rgba, on->rgba, sizeof(on->rgba))) goto done;
    /* One-word names supply the special-color flag from PNCNC. */
    regs[0x34] = 0x81; regs[0x35] = 0;
    regs[0xef] = 0;
    if (!nexus_v1_vdp2_scene_compose_gameplay(on, &input, &receipt)) goto done;
    regs[0xed] = 0;
    if (!nexus_v1_vdp2_scene_compose_gameplay(off, &input, &receipt)) goto done;
    regs[0xed] = 4; regs[0xef] = 0x10;
    if (!nexus_v1_vdp2_scene_compose_gameplay(actual, &input, &receipt) ||
        memcmp(actual->rgba, on->rgba, sizeof(on->rgba))) goto done;
    regs[0xef] = 0x20; regs[0x26] = regs[0x27] = 0;
    if (!nexus_v1_vdp2_scene_compose_gameplay(actual, &input, &receipt) ||
        memcmp(actual->rgba, off->rgba, sizeof(off->rgba))) goto done;
    regs[0x26] = regs[0x27] = 0xff;
    if (!nexus_v1_vdp2_scene_compose_gameplay(actual, &input, &receipt) ||
        memcmp(actual->rgba, on->rgba, sizeof(on->rgba))) goto done;
    regs[0x34] = 0x80; regs[0xef] = 0x10;
    if (!nexus_v1_vdp2_scene_compose_gameplay(actual, &input, &receipt) ||
        memcmp(actual->rgba, off->rgba, sizeof(off->rgba))) goto done;
    ok = 1;
done:
    free(actual); free(on); free(off);
    return ok;
}

static int check_nbg0_color_modes(const uint8_t *vram, const uint8_t *cram,
    const uint8_t *registers, const Nexus_V1_SceneVdp1WordSurface *display)
{
    Nexus_V1_Vdp2SceneFrame *off = malloc(sizeof(*off)), *on = malloc(sizeof(*on)),
                            *actual = malloc(sizeof(*actual));
    Nexus_V1_Vdp2SceneInput input = {0};
    Nexus_V1_Vdp2SceneGameplayReceipt receipt;
    uint8_t regs[512], colors[NEXUS_V1_SATURN_VDP2_CRAM_BYTES];
    unsigned i, changed = 0;
    int ok = 0;
    if (!off || !on || !actual) goto done;
    memcpy(regs, registers, sizeof(regs)); memcpy(colors, cram, sizeof(colors));
    regs[0xec] = 1; regs[0xed] = 1;
    regs[0xee] = regs[0xef] = 0;
    input.vram = vram; input.vram_size = NEXUS_V1_SATURN_VDP2_VRAM_BYTES;
    input.cram = colors; input.cram_size = sizeof(colors);
    input.registers = regs; input.registers_size = sizeof(regs);
    input.display_state_verified = 1; input.display = display;
    if (!nexus_v1_vdp2_scene_compose_gameplay(on, &input, &receipt)) goto done;
    regs[0xed] = 0;
    if (!nexus_v1_vdp2_scene_compose_gameplay(off, &input, &receipt)) goto done;
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i)
        if (on->rgba[i] != off->rgba[i]) ++changed;
    if (!changed) { fprintf(stderr, "NBG0 color calculation has no visible overlap\n"); goto done; }
    regs[0xed] = 1; regs[0xef] = 1; regs[0x2d] &= (uint8_t)~0x10U;
    if (!nexus_v1_vdp2_scene_compose_gameplay(actual, &input, &receipt) ||
        memcmp(actual->rgba, off->rgba, sizeof(off->rgba))) goto done;
    regs[0x2d] |= 0x10U;
    if (!nexus_v1_vdp2_scene_compose_gameplay(actual, &input, &receipt) ||
        memcmp(actual->rgba, on->rgba, sizeof(on->rgba))) goto done;
    regs[0xef] = 2; regs[0x26] = regs[0x27] = 0;
    if (!nexus_v1_vdp2_scene_compose_gameplay(actual, &input, &receipt) ||
        memcmp(actual->rgba, off->rgba, sizeof(off->rgba))) goto done;
    regs[0x26] = regs[0x27] = 0xff;
    if (!nexus_v1_vdp2_scene_compose_gameplay(actual, &input, &receipt) ||
        memcmp(actual->rgba, on->rgba, sizeof(on->rgba))) goto done;
    regs[0xef] = 3;
    for (i = 0; i < sizeof(colors); i += 2U) colors[i] &= 0x7fU;
    if (!nexus_v1_vdp2_scene_compose_gameplay(actual, &input, &receipt) ||
        memcmp(actual->rgba, off->rgba, sizeof(off->rgba))) goto done;
    for (i = 0; i < sizeof(colors); i += 2U) colors[i] |= 0x80U;
    if (!nexus_v1_vdp2_scene_compose_gameplay(actual, &input, &receipt) ||
        memcmp(actual->rgba, on->rgba, sizeof(on->rgba))) goto done;
    regs[0x2d] |= 0x20U;
    if (!nexus_v1_vdp2_scene_compose_gameplay(actual, &input, &receipt)) goto done;
    ok = 1;
done:
    free(actual); free(on); free(off);
    return ok;
}

/* Independent two-word pattern-name address calculation for 1x1, 2x1
 * and 2x2 planes. Each page covers 512x512 output-space dots. */
static unsigned expected_name_address(const uint8_t *regs, unsigned mapreg,
    unsigned offset_shift, unsigned cell_shift, unsigned plane_size,
    unsigned x, unsigned y)
{
    unsigned h = plane_size & 1U, v = plane_size >> 1U;
    unsigned plane = ((x / (512U << h)) & 1U) + 2U * ((y / (512U << v)) & 1U);
    unsigned page = ((x / 512U) & h) + 2U * ((y / 512U) & v);
    unsigned map = (word_at(regs + mapreg + 2U * (plane / 2U)) >> (8U * (plane & 1U))) & 63U;
    unsigned index = (((word_at(regs + 0x3cU) >> offset_shift) & 7U) << 6U) | map;
    unsigned one_word = !!(word_at(regs + (mapreg == 0x44U ? 0x32U : 0x34U)) & 0x8000U);
    unsigned mask = one_word ? (cell_shift ? 511U : 127U) : (cell_shift ? 255U : 63U);
    unsigned n = 64U >> cell_shift, size = 8U << cell_shift;
    unsigned page_bytes = (cell_shift ? 4096U : 16384U) >> one_word;
    if (plane_size == 1U) mask &= ~1U;
    if (plane_size == 3U) mask &= ~3U;
    return (((index & mask) + page) * page_bytes +
        (((y / size) % n) * n + (x / size) % n) * (one_word ? 2U : 4U)) & 0x7ffffU;
}

static int check_one_word_patterns(const uint8_t *vram, const uint8_t *cram,
    const uint8_t *registers, const Nexus_V1_SceneVdp1WordSurface *display)
{
    Nexus_V1_Vdp2CapturePlane *plane = malloc(sizeof(*plane));
    Nexus_V1_Vdp2SceneFrame *frame = malloc(sizeof(*frame));
    Nexus_V1_Vdp2SceneInput input = {0};
    uint8_t regs[512];
    unsigned layer, cell, ext, format, x, y, visible_total = 0;
    int ok = 0;
    if (!plane || !frame) goto done;
    memcpy(regs, registers, sizeof(regs));
    regs[0xe4] = regs[0xe5] = 0;
    regs[0x0e] &= 0xcfU;
    regs[0x80] = regs[0x84] = regs[0x90] = regs[0x92] = 1;
    regs[0x81] = regs[0x85] = regs[0x91] = regs[0x93] = 0x90;
    regs[0x82] = regs[0x83] = regs[0x86] = regs[0x87] = 0;
    regs[0x88] = regs[0x8a] = regs[0x8c] = regs[0x8e] = 0;
    regs[0x89] = regs[0x8d] = 1;
    regs[0x8b] = regs[0x8f] = 0;
    input.vram = vram; input.vram_size = NEXUS_V1_SATURN_VDP2_VRAM_BYTES;
    input.cram = cram; input.cram_size = NEXUS_V1_SATURN_VDP2_CRAM_BYTES;
    input.registers = regs; input.registers_size = sizeof(regs);
    input.display_state_verified = 1; input.display = display;
    for (layer = 1; layer <= 2U; ++layer) for (cell = 0; cell < 2U; ++cell)
    for (ext = 0; ext < 2U; ++ext) for (format = 0; format < (layer == 1U ? 2U : 1U); ++format) {
        unsigned bpp = format ? 8U : (layer == 1U ? 4U : 8U);
        unsigned pncn = 0x8353U | (ext << 14U);
        unsigned mapreg = layer == 1U ? 0x44U : 0x48U;
        Nexus_V1_Vdp2Nbg1CapturePlaneReceipt r1;
        Nexus_V1_Vdp2Nbg2CapturePlaneReceipt r2;
        regs[0x32] = (uint8_t)(pncn >> 8U); regs[0x33] = (uint8_t)pncn;
        regs[0x34] = (uint8_t)(pncn >> 8U); regs[0x35] = (uint8_t)pncn;
        regs[0x28] = (uint8_t)((regs[0x28] & 0xceU) | cell | (bpp == 8U ? 0x10U : 0U));
        regs[0x2b] = (uint8_t)((regs[0x2b] & 0xfeU) | cell);
        if (layer == 1U ? !nexus_v1_vdp2_scene_decode_nbg1(plane, &input, &r1) :
                          !nexus_v1_vdp2_scene_decode_nbg2(plane, &input, &r2)) goto done;
        for (y = 0; y < NEXUS_FB_H; ++y) for (x = 0; x < NEXUS_FB_W; ++x) {
            unsigned sx = x + 400U, sy = y + 400U;
            unsigned address = expected_name_address(regs, mapreg, layer == 1U ? 4U : 8U,
                cell, (word_at(regs + 0x3aU) >> (layer == 1U ? 2U : 4U)) & 3U, sx, sy);
            unsigned w = word_at(vram + address), ch, size = 8U << cell;
            unsigned px = sx & (size - 1U), py = sy & (size - 1U), sub, index, color, packed;
            if (!cell && !ext) ch = (w & 0x3ffU) | ((pncn & 31U) << 10U);
            else if (!cell) ch = (w & 0xfffU) | ((pncn & 0x1cU) << 10U);
            else if (!ext) ch = ((w & 0x3ffU) << 2U) | ((pncn & 0x1cU) << 10U) | (pncn & 3U);
            else ch = ((w & 0xfffU) << 2U) | ((pncn & 0x10U) << 10U) | (pncn & 3U);
            ch &= 0x7fffU;
            if (!ext && (w & 0x400U)) px = size - 1U - px;
            if (!ext && (w & 0x800U)) py = size - 1U - py;
            sub = px / 8U + 2U * (py / 8U);
            packed = vram[(((ch + sub * (bpp == 8U ? 2U : 1U)) * 32U) +
                (py & 7U) * (bpp == 8U ? 8U : 4U) +
                ((px & 7U) / (bpp == 8U ? 1U : 2U))) & 0x7ffffU];
            index = bpp == 8U ? packed : ((px & 1U) ? packed & 15U : packed >> 4U);
            if (plane->index_buffer[y * NEXUS_FB_W + x] != index) goto done;
            color = bpp == 8U ? (((w >> 12U) & 7U) << 8U) | index :
                (((((pncn >> 5U) & 7U) << 4U) | (w >> 12U)) * 16U) + index;
            if (index && plane->rgba_buffer[y * NEXUS_FB_W + x] !=
                shifted_rgb555(word_at(cram + (color & 0x3ffU) * 2U))) goto done;
            if (index) ++visible_total;
        }
    }
    /* Disable special color calculation for the composition check. */
    regs[0x32] = regs[0x34] = 0x80U;
    {
        Nexus_V1_Vdp2SceneGameplayReceipt receipt;
        if (!nexus_v1_vdp2_scene_compose_gameplay(frame, &input, &receipt) || !receipt.valid)
            goto done;
    }
    ok = visible_total > 0;
done:
    free(frame); free(plane);
    return ok;
}

/* Check bitmap wrapping against authentic VRAM with diagnostic scroll values. */
static int check_nbg0_scroll(const uint8_t *vram, const uint8_t *cram,
                            const uint8_t *registers,
                            const Nexus_V1_SceneVdp1WordSurface *display)
{
    Nexus_V1_Vdp2CapturePlane *plane = malloc(sizeof(*plane));
    Nexus_V1_Vdp2SceneFrame *frame = malloc(sizeof(*frame));
    Nexus_V1_Vdp2Nbg0CapturePlaneReceipt receipt;
    Nexus_V1_Vdp2SceneGameplayReceipt composed;
    Nexus_V1_Vdp2SceneInput input = {0};
    uint8_t regs[512];
    unsigned x, y, base, total_visible = 0, total_composed = 0;
    int ok = 0;
    if (!plane || !frame) goto done;
    memcpy(regs, registers, sizeof(regs));
    regs[0x70] = 1; regs[0x71] = 0x90; /* 400 */
    regs[0x74] = 0; regs[0x75] = 200;
    input.vram = vram; input.vram_size = NEXUS_V1_SATURN_VDP2_VRAM_BYTES;
    input.cram = cram; input.cram_size = NEXUS_V1_SATURN_VDP2_CRAM_BYTES;
    input.registers = regs; input.registers_size = sizeof(regs);
    input.display_state_verified = 1; input.display = display;
    for (base = 0; base < 8U; ++base) {
        unsigned visible = 0;
        regs[0x3d] = (uint8_t)((regs[0x3d] & 0xf8U) | base);
        if (!nexus_v1_vdp2_scene_decode_nbg0(plane, &input, &receipt) ||
            receipt.original_ymir_capture_verified ||
            receipt.bitmap_vram_offset != (int)(base << 17U)) goto done;
        for (y = 0; y < NEXUS_FB_H; ++y) for (x = 0; x < NEXUS_FB_W; ++x) {
            unsigned address = ((base << 17U) + ((y + 200U) & 255U) * 512U +
                                ((x + 400U) & 511U)) & 0x7ffffU;
            uint8_t index = vram[address];
            if (plane->index_buffer[y * NEXUS_FB_W + x] != index) goto done;
            if (index) ++visible;
        }
        if (receipt.written_pixels != visible ||
            !nexus_v1_vdp2_scene_compose_gameplay(frame, &input, &composed) ||
            !composed.valid) goto done;
        total_visible += visible;
        total_composed += (unsigned)composed.nbg0_pixels;
    }
    if (!total_visible || !total_composed) goto done;
    regs[0x3d] &= 0xf8U;
    regs[0x70] = 3; regs[0x71] = 0x84; /* 900 */
    regs[0x74] = 1; regs[0x75] = 0xcc; /* 460 */
    for (base = 0; base < 4U; ++base) {
        unsigned width = (base & 2U) ? 1024U : 512U;
        unsigned height = (base & 1U) ? 512U : 256U;
        regs[0x29] = (uint8_t)((regs[0x29] & 0xf3U) | (base << 2U));
        if (!nexus_v1_vdp2_scene_decode_nbg0(plane, &input, &receipt) ||
            !nexus_v1_vdp2_scene_compose_gameplay(frame, &input, &composed)) goto done;
        for (y = 0; y < NEXUS_FB_H; ++y) for (x = 0; x < NEXUS_FB_W; ++x) {
            unsigned address = (((y + 460U) & (height - 1U)) * width +
                ((x + 900U) & (width - 1U))) & 0x7ffffU;
            if (plane->index_buffer[y * NEXUS_FB_W + x] != vram[address]) goto done;
        }
    }
    regs[0x29] &= 0xf3U;
    for (base = 0; base < 4U; ++base) {
        static const unsigned increments[] = {0x080U, 0x180U, 0x240U, 0x3ffU};
        unsigned ix = increments[base], iy = increments[3U - base];
        regs[0x72] = 0x80; regs[0x73] = 0;
        regs[0x76] = 0x40; regs[0x77] = 0;
        regs[0x79] = (uint8_t)(ix >> 8U); regs[0x7a] = (uint8_t)ix; regs[0x7b] = 0;
        regs[0x7d] = (uint8_t)(iy >> 8U); regs[0x7e] = (uint8_t)iy; regs[0x7f] = 0;
        if (!nexus_v1_vdp2_scene_decode_nbg0(plane, &input, &receipt) ||
            !nexus_v1_vdp2_scene_compose_gameplay(frame, &input, &composed)) goto done;
        for (y = 0; y < NEXUS_FB_H; ++y) for (x = 0; x < NEXUS_FB_W; ++x) {
            unsigned sx = ((900U * 256U + 0x80U + x * ix) >> 8U) & 511U;
            unsigned sy = ((460U * 256U + 0x40U + y * iy) >> 8U) & 255U;
            if (plane->index_buffer[y * NEXUS_FB_W + x] != vram[sy * 512U + sx]) goto done;
        }
    }
    for (base = 0; base < 16U; ++base) {
        unsigned palette = base & 7U, offset = (palette * 3U) & 7U;
        unsigned mask = base < 8U ? 0x3ffU : 0x7ffU;
        regs[0x2d] = (uint8_t)palette;
        regs[0xe5] = (uint8_t)((regs[0xe5] & 0xf8U) | offset);
        regs[0x0e] = (uint8_t)((regs[0x0e] & 0xcfU) | (base >= 8U ? 0x10U : 0U));
        if (!nexus_v1_vdp2_scene_decode_nbg0(plane, &input, &receipt) ||
            !nexus_v1_vdp2_scene_compose_gameplay(frame, &input, &composed)) goto done;
        for (x = 0; x < NEXUS_FB_W * NEXUS_FB_H; ++x) {
            unsigned index = plane->index_buffer[x];
            unsigned color = ((offset << 8U) + ((palette << 8U) | index)) & mask;
            if (index && plane->rgba_buffer[x] != expanded_rgb555(word_at(cram + color * 2U)))
                goto done;
        }
    }
    for (base = 0; base < 4U; ++base) {
        regs[0x9b] = (uint8_t)(1U << base);
        if (nexus_v1_vdp2_scene_decode_nbg0(plane, &input, &receipt) ||
            nexus_v1_vdp2_scene_compose_gameplay(frame, &input, &composed)) goto done;
    }
    regs[0x9b] = 0;
    for (base = 0; base < 3U; ++base) {
        regs[0x23] = (uint8_t)(1U << base);
        if (nexus_v1_vdp2_scene_compose_gameplay(frame, &input, &composed)) goto done;
    }
    ok = 1;
done:
    free(frame); free(plane);
    return ok;
}

/* Test integer scrolling with different map selectors and both NBG1
 * character formats using the authentic VRAM as the source. */
static int check_nbg1_scroll(const uint8_t *vram, const uint8_t *cram,
                            const uint8_t *registers,
                            const Nexus_V1_SceneVdp1WordSurface *display)
{
    Nexus_V1_Vdp2CapturePlane *plane = malloc(sizeof(*plane));
    Nexus_V1_Vdp2Nbg1CapturePlaneReceipt receipt;
    Nexus_V1_Vdp2SceneInput input = {0};
    uint8_t regs[512];
    unsigned x, y, bpp, mode;
    int ok = 0;
    if (!plane) return 0;
    memcpy(regs, registers, sizeof(regs));
    regs[0x80] = 1; regs[0x81] = 0x90;
    regs[0x84] = 1; regs[0x85] = 0x90;
    regs[0x44] = 0x3e; regs[0x45] = 0x17;
    regs[0x46] = 0x18; regs[0x47] = 0x17;
    regs[0xe5] = (uint8_t)((regs[0xe5] & 0x8fU) | 0x50U);
    input.vram = vram; input.vram_size = NEXUS_V1_SATURN_VDP2_VRAM_BYTES;
    input.cram = cram; input.cram_size = NEXUS_V1_SATURN_VDP2_CRAM_BYTES;
    input.registers = regs; input.registers_size = sizeof(regs);
    input.display_state_verified = 1;
    for (mode = 0; mode < 24U; ++mode) {
        unsigned visible = 0;
        unsigned dx = (mode & 2U) ? 0x180U : 0x100U;
        unsigned dy = (mode & 2U) ? 0x0c0U : 0x100U;
        unsigned fraction = (mode & 2U) ? 0x80U : 0U;
        unsigned shift = (mode >> 2U) & 1U, size = 8U << shift;
        unsigned plane_size = (mode / 8U == 2U) ? 3U : mode / 8U;
        regs[0x3b] = (uint8_t)((regs[0x3b] & 0xf3U) | (plane_size << 2U));
        if (shift) {
            /* The authentic 0x5c000 page has no special color-calc bits. */
            regs[0x44] = regs[0x45] = regs[0x46] = regs[0x47] = 0x1c;
            regs[0x3d] = (uint8_t)((regs[0x3d] & 0x8fU) | 0x10U);
        }
        bpp = (mode & 1U) ? 8U : 4U;
        regs[0x82] = regs[0x86] = (uint8_t)fraction;
        regs[0x89] = (uint8_t)(dx >> 8U); regs[0x8a] = (uint8_t)dx;
        regs[0x8d] = (uint8_t)(dy >> 8U); regs[0x8e] = (uint8_t)dy;
        regs[0x28] = (uint8_t)((regs[0x28] & 0xceU) | shift | (bpp == 8 ? 0x10U : 0U));
        if (!nexus_v1_vdp2_scene_decode_nbg1(plane, &input, &receipt) ||
            receipt.bits_per_pixel != (int)bpp || receipt.original_ymir_capture_verified)
            { fprintf(stderr, "NBG1 decode mode %u failed\n", mode); goto done; }
        for (y = 0; y < NEXUS_FB_H; ++y) for (x = 0; x < NEXUS_FB_W; ++x) {
            unsigned sx = (400U * 256U + fraction + x * dx) >> 8U;
            unsigned sy = (400U * 256U + fraction + y * dy) >> 8U;
            unsigned pnd = expected_name_address(regs, 0x44U, 4U, shift, plane_size, sx, sy);
            unsigned attr, ch, px = sx & (size - 1U), py = sy & (size - 1U), index, cell;
            attr = word_at(vram + pnd); ch = word_at(vram + pnd + 2U) & 0x7fffU;
            if (attr & 0x4000U) px = size - 1U - px;
            if (attr & 0x8000U) py = size - 1U - py;
            cell = (px / 8U) + 2U * (py / 8U);
            index = vram[((ch + cell * (bpp == 4 ? 1U : 2U)) * 32U +
                          (py & 7U) * (bpp == 4 ? 4U : 8U) +
                          (bpp == 4 ? (px & 7U) / 2U : px & 7U)) & 0x7ffffU];
            if (bpp == 4) index = (px & 1U) ? index & 15U : index >> 4U;
            if (plane->index_buffer[y * NEXUS_FB_W + x] != index) {
                fprintf(stderr, "NBG1 mode %u pixel %u,%u index mismatch\n", mode, x, y);
                goto done;
            }
            if (index) {
                unsigned color = (0x500U + (bpp == 4 ? (attr & 0x7fU) * 16U + index :
                    ((attr & 0x70U) << 4U) | index)) &
                    (((word_at(regs + 0x0eU) >> 12U) & 3U) ? 0x7ffU : 0x3ffU);
                if (plane->rgba_buffer[y * NEXUS_FB_W + x] !=
                    shifted_rgb555(word_at(cram + color * 2U))) {
                    fprintf(stderr, "NBG1 mode %u color mismatch\n", mode); goto done;
                }
            }
            if (index) ++visible;
        }
        if (receipt.written_pixels != visible) {
            fprintf(stderr, "NBG1 mode %u visibility %u\n", mode, visible);
            goto done;
        }
    }
    {
        Nexus_V1_Vdp2SceneFrame *frame = malloc(sizeof(*frame));
        Nexus_V1_Vdp2SceneGameplayReceipt composed;
        regs[0x3b] = (uint8_t)((regs[0x3b] & 0xf3U) | 8U);
        if (nexus_v1_vdp2_scene_decode_nbg1(plane, &input, &receipt)) {
            free(frame); goto done;
        }
        regs[0x3b] &= 0xf3U;
        input.display = display;
        if (!frame) goto done;
        ok = nexus_v1_vdp2_scene_compose_gameplay(frame, &input, &composed) &&
             composed.valid && composed.nbg1_pixels > 0;
        if (!ok) fprintf(stderr, "NBG1 composed valid %d pixels %d\n", composed.valid, composed.nbg1_pixels);
        free(frame);
        if (!ok) goto done;
    }
    ok = 1;
done:
    free(plane);
    return ok;
}

/* Exercise scroll and all four map selectors using the authentic VRAM.
 * Register perturbations are diagnostic and carry no capture receipt. */
static int check_nbg2_scroll(const uint8_t *vram, const uint8_t *cram,
                            const uint8_t *registers,
                            const Nexus_V1_SceneVdp1WordSurface *display)
{
    Nexus_V1_Vdp2CapturePlane *plane = malloc(sizeof(*plane));
    Nexus_V1_Vdp2Nbg2CapturePlaneReceipt receipt;
    Nexus_V1_Vdp2SceneInput input = {0};
    uint8_t regs[512];
    unsigned x, y, shift, plane_mode, visible = 0;
    int ok = 0;
    if (!plane) return 0;
    memcpy(regs, registers, sizeof(regs));
    regs[0x90] = 1; regs[0x91] = 0x90; /* 400 */
    regs[0x92] = 1; regs[0x93] = 0x90;
    regs[0xe4] = (uint8_t)((regs[0xe4] & 0xf8U) | 6U);
    input.vram = vram; input.vram_size = NEXUS_V1_SATURN_VDP2_VRAM_BYTES;
    input.cram = cram; input.cram_size = NEXUS_V1_SATURN_VDP2_CRAM_BYTES;
    input.registers = regs; input.registers_size = sizeof(regs);
    input.display_state_verified = 1;
    for (plane_mode = 0; plane_mode < 3U; ++plane_mode)
    for (shift = 0; shift < 2U; ++shift) {
    unsigned size = 8U << shift;
    unsigned plane_size = plane_mode == 2U ? 3U : plane_mode;
    regs[0x3b] = (uint8_t)((regs[0x3b] & 0xcfU) | (plane_size << 4U));
    visible = 0;
    if (shift) {
        regs[0x48] = regs[0x49] = regs[0x4a] = regs[0x4b] = 0x1c;
        regs[0x3c] = (uint8_t)((regs[0x3c] & 0xf8U) | 1U);
    }
    regs[0x2b] = (uint8_t)((regs[0x2b] & 0xfeU) | shift);
    if (!nexus_v1_vdp2_scene_decode_nbg2(plane, &input, &receipt) ||
        receipt.original_ymir_capture_verified) { fprintf(stderr, "NBG2 decode failed\n"); goto done; }
    for (y = 0; y < NEXUS_FB_H; ++y) for (x = 0; x < NEXUS_FB_W; ++x) {
        unsigned sx = x + 400U, sy = y + 400U;
        unsigned pnd = expected_name_address(regs, 0x48U, 8U, shift, plane_size, sx, sy);
        unsigned attr, character, px = sx & (size - 1U), py = sy & (size - 1U), cell;
        attr = word_at(vram + pnd);
        character = word_at(vram + pnd + 2U) & 0x7fffU;
        if (attr & 0x4000U) px = size - 1U - px;
        if (attr & 0x8000U) py = size - 1U - py;
        cell = px / 8U + 2U * (py / 8U);
        if (plane->index_buffer[y * NEXUS_FB_W + x] !=
            vram[(((character + cell * 2U) * 32U) + (py & 7U) * 8U + (px & 7U)) & 0x7ffffU]) goto done;
        if (plane->index_buffer[y * NEXUS_FB_W + x]) {
            unsigned index = plane->index_buffer[y * NEXUS_FB_W + x];
            unsigned color = (0x600U + (((attr & 0x70U) << 4U) | index)) &
                (((word_at(regs + 0x0eU) >> 12U) & 3U) ? 0x7ffU : 0x3ffU);
            if (plane->rgba_buffer[y * NEXUS_FB_W + x] !=
                shifted_rgb555(word_at(cram + color * 2U))) goto done;
            ++visible;
        }
    }
    if (!receipt.valid || receipt.written_pixels != visible) {
        fprintf(stderr, "NBG2 shift %u visibility %u\n", shift, visible);
        goto done;
    }
    }
    {
        Nexus_V1_Vdp2SceneFrame *frame = malloc(sizeof(*frame));
        Nexus_V1_Vdp2SceneGameplayReceipt composed;
        regs[0x3b] = (uint8_t)((regs[0x3b] & 0xcfU) | 0x20U);
        if (nexus_v1_vdp2_scene_decode_nbg2(plane, &input, &receipt)) {
            free(frame); goto done;
        }
        regs[0x3b] = (uint8_t)((regs[0x3b] & 0xcfU) | 0x30U);
        input.display = display;
        if (!frame) goto done;
        ok = nexus_v1_vdp2_scene_compose_gameplay(frame, &input, &composed) && composed.valid;
        free(frame);
        if (!ok) goto done;
    }
    ok = 1;
done:
    free(plane);
    return ok;
}

int main(int argc, char **argv)
{
    Nexus_V1_SceneVdp1WordSurface *display = malloc(sizeof(*display));
    Nexus_V1_Vdp2SceneFrame *frame = malloc(sizeof(*frame));
    Nexus_V1_Vdp2SceneFrame *composed = malloc(sizeof(*composed));
    uint8_t *fbs = malloc(NEXUS_V1_SATURN_VDP1_VRAM_BYTES);
    uint8_t *vram = malloc(NEXUS_V1_SATURN_VDP2_VRAM_BYTES);
    uint8_t *cram = malloc(NEXUS_V1_SATURN_VDP2_CRAM_BYTES);
    uint8_t registers[512];
    uint8_t *reference = malloc(NEXUS_FB_W * NEXUS_FB_H * 4U);
    Nexus_V1_Vdp2SceneInput input = {0};
    Nexus_V1_Vdp2SceneGameplayReceipt receipt;
    Nexus_V1_SceneFrameReceipt frame_receipt = {0};
    size_t x, y, matches = 0;
    int result = 1;
    int capture_only = argc == 7 && strcmp(argv[6], "--capture") == 0;
    int reference_only = argc == 7 && strcmp(argv[6], "--reference") == 0;
    if ((argc != 6 && argc != 7) || !display || !frame || !composed || !fbs || !vram || !cram || !reference)
        goto done;
    if (!read_exact(argv[1], fbs, NEXUS_V1_SATURN_VDP1_VRAM_BYTES) ||
        !read_exact(argv[2], vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES) ||
        !read_exact(argv[3], cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES) ||
        !read_exact(argv[4], registers, sizeof(registers)) ||
        !read_exact(argv[5], reference, NEXUS_FB_W * NEXUS_FB_H * 4U))
        goto done;
    memset(display, 0, sizeof(*display));
    /* Ymir stores the draw buffer first and the displayed buffer second. */
    for (y = 0; y < NEXUS_FB_H; ++y) for (x = 0; x < NEXUS_FB_W; ++x) {
        size_t offset = NEXUS_V1_SATURN_VDP1_VRAM_BYTES / 2U + (y * 512U + x) * 2U;
        display->words[y * NEXUS_FB_W + x] =
            (uint16_t)(((uint16_t)fbs[offset] << 8U) | fbs[offset + 1U]);
    }
    if (argc == 7 && !capture_only && !reference_only) {
        const size_t bytes = (size_t)NEXUS_FB_W * NEXUS_FB_H * 2U;
        uint8_t *native = malloc(bytes);
        if (!native || !read_exact(argv[6], native, bytes)) {
            free(native);
            goto done;
        }
        for (x = 0; x < (size_t)NEXUS_FB_W * NEXUS_FB_H; ++x) {
            uint16_t word = (uint16_t)(((uint16_t)native[x * 2U] << 8U) |
                                      native[x * 2U + 1U]);
            if (word != display->words[x]) {
                free(native);
                goto done;
            }
            display->words[x] = word;
        }
        free(native);
    }
    input.display = display;
    input.vram = vram; input.vram_size = NEXUS_V1_SATURN_VDP2_VRAM_BYTES;
    input.cram = cram; input.cram_size = NEXUS_V1_SATURN_VDP2_CRAM_BYTES;
    input.registers = registers; input.registers_size = sizeof(registers);
    memset(frame, 0x55, sizeof(*frame));
    if (nexus_v1_vdp2_scene_compose_gameplay(frame, &input, &receipt) ||
        frame->rgba[0] != UINT32_C(0x55555555)) goto done;
    input.display_state_verified = 1;
    if (!nexus_v1_vdp2_scene_compose_gameplay(frame, &input, &receipt)) {
        fprintf(stderr, "Gameplay compositor rejected the display state\n");
        if (capture_only) {
            Nexus_V1_Vdp2YmirPriorityStackPlane *plane = malloc(sizeof(*plane));
            Nexus_V1_Vdp2YmirPriorityStackReceipt diagnostic = {0};
            if (plane) {
                nexus_v1_vdp2_capture_compose_ymir_priority_stack(plane, fbs,
                    NEXUS_V1_SATURN_VDP1_VRAM_BYTES, vram,
                    NEXUS_V1_SATURN_VDP2_VRAM_BYTES, cram,
                    NEXUS_V1_SATURN_VDP2_CRAM_BYTES, registers, sizeof(registers),
                    NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG, 1, 1, &diagnostic);
                fprintf(stderr, "registers=%d priority=%d color=%d shadow=%d empty=%d\n",
                    diagnostic.registers_verified, diagnostic.pixel_priority_stack_verified,
                    diagnostic.color_calculation_cases_unsupported,
                    diagnostic.shadow_cases_unsupported, diagnostic.empty_pixels);
                free(plane);
            }
        }
        goto done;
    }
    if (!receipt.valid || (capture_only && receipt.back_pixels != 13031) ||
        (!capture_only && !reference_only && (receipt.vdp1_rgb_pixels != 65500 ||
        receipt.vdp1_palette_pixels != 491 || receipt.nbg0_pixels != 2110 ||
        receipt.nbg1_pixels != 74 || receipt.nbg2_pixels != 3505))) goto done;
    memset(composed, 0x55, sizeof(*composed));
    if (!nexus_v1_vdp2_scene_render_gameplay(composed, &input, NULL, 0, 0,
            NULL, NULL, 0, NULL, &frame_receipt) ||
        !frame_receipt.composition.valid || frame_receipt.draws.commands ||
        memcmp(frame, composed, sizeof(*frame))) goto done;
    input.display_state_verified = 0;
    if (nexus_v1_vdp2_scene_render_gameplay(composed, &input, NULL, 0, 0,
            NULL, NULL, 0, NULL, &frame_receipt) ||
        memcmp(frame, composed, sizeof(*frame))) goto done;
    for (x = 0; x < NEXUS_FB_W * NEXUS_FB_H; ++x) {
        uint32_t color = frame->rgba[x];
        if ((uint8_t)(color >> 16U) == reference[x * 4U] &&
            (uint8_t)(color >> 8U) == reference[x * 4U + 1U] &&
            (uint8_t)color == reference[x * 4U + 2U]) ++matches;
    }
    printf("Gameplay scene RGB matches: %zu/%u\n", matches,
           (unsigned)(NEXUS_FB_W * NEXUS_FB_H));
    if (capture_only && matches == NEXUS_FB_W * NEXUS_FB_H) {
        size_t changed = 0;
        /* Perturb the captured per-line back table to verify addressing and
         * that foreground pixels retain their original composition. */
        for (y = 0; y < NEXUS_FB_H; ++y) {
            size_t address = 0x7f000U + y * 2U;
            vram[address] = 0;
            vram[address + 1U] = (uint8_t)((y & 1U) ? 0xe0U : 0x1fU);
            if (y & 1U) vram[address] = 0x03U;
        }
        input.display_state_verified = 1;
        if (!nexus_v1_vdp2_scene_compose_gameplay(composed, &input, &receipt) ||
            receipt.back_pixels != 13031) goto done;
        for (x = 0; x < NEXUS_FB_W * NEXUS_FB_H; ++x) {
            if (frame->rgba[x] != composed->rgba[x]) {
                uint32_t expected = ((x / NEXUS_FB_W) & 1U)
                    ? UINT32_C(0xff00f800) : UINT32_C(0xfff80000);
                if (composed->rgba[x] != expected) goto done;
                ++changed;
            }
        }
        if (changed != 13031U) goto done;
    }
    if (matches == NEXUS_FB_W * NEXUS_FB_H &&
        (capture_only || reference_only || (check_disabled_layers(vram, cram, registers, display) &&
                          check_gameplay_normal_scanlines(vram, cram, registers, display) &&
                          check_gameplay_nbg0_rows(vram, cram, registers, display) &&
                          check_color_offsets(vram, cram, registers, display) &&
                          check_sprite_addition(vram, cram, registers, display) &&
                          check_nbg1_addition(vram, cram, registers, display) &&
                          check_nbg2_color_modes(vram, cram, registers, display) &&
                          check_nbg0_color_modes(vram, cram, registers, display) &&
                          check_one_word_patterns(vram, cram, registers, display) &&
                          check_nbg0_scroll(vram, cram, registers, display) &&
                          check_nbg1_scroll(vram, cram, registers, display) &&
                          check_nbg2_scroll(vram, cram, registers, display)))) result = 0;
done:
    free(reference); free(cram); free(vram); free(fbs); free(composed); free(frame); free(display);
    return result;
}

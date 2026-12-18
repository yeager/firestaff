#include "nexus_v1_vdp2_scene_compositor.h"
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

static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8U |
        (uint32_t)p[2] << 16U | (uint32_t)p[3] << 24U;
}

int main(int argc, char **argv)
{
    const size_t pixels = NEXUS_FB_W * NEXUS_FB_H;
    uint8_t *fbs = malloc(0x80000U), *vram = malloc(0x80000U);
    uint8_t cram[4096], regs[512], raw_rows[NEXUS_FB_H * 24U];
    uint8_t *reference = malloc(pixels * 4U);
    Nexus_V1_SceneVdp1WordSurface *display = malloc(sizeof(*display));
    Nexus_V1_Vdp2SceneFrame *frame = malloc(sizeof(*frame));
    Nexus_V1_Vdp2YmirNbg0RowState rows[NEXUS_FB_H];
    Nexus_V1_Vdp2SceneInput input = {0};
    Nexus_V1_Vdp2SceneGameplayReceipt receipt;
    Nexus_V1_SceneFrameReceipt scene_receipt, previous;
    Nexus_V1_Vdp2SceneFrame *composed = malloc(sizeof(*composed));
    size_t i;
    int result = 1;
    if (argc != 7 || !fbs || !vram || !reference || !display || !frame || !composed ||
        !read_exact(argv[1], fbs, 0x80000U) || !read_exact(argv[2], vram, 0x80000U) ||
        !read_exact(argv[3], cram, sizeof(cram)) || !read_exact(argv[4], regs, sizeof(regs)) ||
        !read_exact(argv[5], reference, pixels * 4U) ||
        !read_exact(argv[6], raw_rows, sizeof(raw_rows))) goto done;
    memset(display, 0, sizeof(*display));
    for (i = 0; i < pixels; ++i) {
        size_t offset = 0x40000U + ((i / NEXUS_FB_W) * 512U + i % NEXUS_FB_W) * 2U;
        display->words[i] = (uint16_t)((uint16_t)fbs[offset] << 8U | fbs[offset + 1U]);
    }
    for (i = 0; i < NEXUS_FB_H; ++i) {
        const uint8_t *p = raw_rows + i * 24U;
        rows[i].first_output_row = (unsigned)i; rows[i].row_count = 1;
        rows[i].scroll_h_11_8 = le32(p); rows[i].scroll_v_11_8 = le32(p + 4);
        if (le32(p + 8) > 0x7ffU || le32(p + 12) > 0x7ffU) goto done;
        rows[i].increment_h_8_8 = (uint16_t)le32(p + 8);
        rows[i].increment_v_8_8 = (uint16_t)le32(p + 12);
        rows[i].fractional_scroll_x_11_8 = le32(p + 16);
        rows[i].fractional_scroll_y_11_8 = le32(p + 20);
    }
    input.display = display; input.vram = vram; input.vram_size = 0x80000U;
    input.cram = cram; input.cram_size = sizeof(cram);
    input.registers = regs; input.registers_size = sizeof(regs);
    input.display_state_verified = 1;
    if (!nexus_v1_vdp2_scene_compose_gameplay_rows(frame, &input, rows, NEXUS_FB_H, 1, &receipt) ||
        !receipt.valid) goto done;
    memset(&scene_receipt, 0x55, sizeof(scene_receipt));
    previous = scene_receipt;
    memset(composed, 0x55, sizeof(*composed));
    if (nexus_v1_vdp2_scene_render_gameplay_rows(composed, &input, NULL, 0, 0,
            NULL, NULL, 0, NULL, rows, NEXUS_FB_H, 0, &scene_receipt) ||
        composed->rgba[0] != UINT32_C(0x55555555) ||
        memcmp(&previous, &scene_receipt, sizeof(previous))) goto done;
    if (!nexus_v1_vdp2_scene_render_gameplay_rows(composed, &input, NULL, 0, 0,
            NULL, NULL, 0, NULL, rows, NEXUS_FB_H, 1, &scene_receipt) ||
        !scene_receipt.composition.valid || scene_receipt.draws.commands ||
        memcmp(frame, composed, sizeof(*frame))) goto done;
    for (i = 0; i < pixels; ++i) {
        uint32_t c = frame->rgba[i];
        if ((uint8_t)(c >> 16U) != reference[i * 4U] ||
            (uint8_t)(c >> 8U) != reference[i * 4U + 1U] ||
            (uint8_t)c != reference[i * 4U + 2U]) {
            fprintf(stderr, "Gameplay row mismatch at %zu,%zu\n", i % NEXUS_FB_W, i / NEXUS_FB_W);
            goto done;
        }
    }
    puts("PASS: gameplay NBG0 rows match all 71680 Ymir RGB pixels");
    result = 0;
done:
    free(composed); free(frame); free(display); free(reference); free(vram); free(fbs);
    return result;
}

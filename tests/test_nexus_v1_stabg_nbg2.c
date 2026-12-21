#include "nexus_v1_stabg_nbg2.h"
#include "nexus_v1_vdp2_scene_compositor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_file(const char *path, uint8_t *data, size_t size)
{
    FILE *f = fopen(path, "rb");
    int ok;
    if (!f) return 0;
    ok = fread(data, 1, size, f) == size && fgetc(f) == EOF;
    fclose(f);
    return ok;
}

static uint64_t fingerprint(const uint8_t *data, size_t size)
{
    uint64_t hash = UINT64_C(14695981039346656037);
    size_t i;
    for (i = 0; i < size; ++i) {
        hash ^= data[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

static int read_dump(const char *root, const char *name, uint8_t *data, size_t size)
{
    char path[4096];
    int n = snprintf(path, sizeof(path), "%s/capture-301/dumps/%s", root, name);
    return n > 0 && (size_t)n < sizeof(path) && read_file(path, data, size);
}

int main(void)
{
    const char *source = getenv("FIRESTAFF_NEXUS_STABG_FILE");
    const char *capture = getenv("FIRESTAFF_NEXUS_FRAME300_EVIDENCE_DIR");
    uint8_t data[53744], regs[512], *vram = NULL, *cram = NULL;
    Nexus_UI_Manager manager;
    Nexus_V1_StabgNbg2Panels *panels = NULL;
    Nexus_V1_Vdp2CapturePlane *before = NULL, *after = NULL;
    Nexus_V1_Vdp2Nbg2CapturePlaneReceipt receipt;
    Nexus_V1_Vdp2SceneInput input = {0};
    int maps[4] = {1, 6, 7, 8}, bad[2] = {1, 9};
    size_t slot, x, y;
    int result = 1;
    if (!source || !capture) { puts("SKIP: retail STABG and frame 300 required"); return 77; }
    if (!read_file(source, data, sizeof(data))) return 1;
    vram = malloc(0x80000); cram = malloc(4096);
    panels = malloc(sizeof(*panels)); before = malloc(sizeof(*before)); after = malloc(sizeof(*after));
    if (!vram || !cram || !panels || !before || !after) goto done;
    if (!read_dump(capture, "vdp2-vram.bin", vram, 0x80000) ||
        !read_dump(capture, "vdp2-cram.bin", cram, 4096) ||
        !read_dump(capture, "vdp2-registers.bin", regs, sizeof(regs)) ||
        fingerprint(vram, 0x80000) != UINT64_C(0x1bca631b6500a9c6) ||
        fingerprint(cram, 4096) != UINT64_C(0x54057c8d63f03f81) ||
        fingerprint(regs, sizeof(regs)) != UINT64_C(0x4b23df9fb461fcfa)) goto done;
    nexus_ui_manager_init(&manager);
    if (nexus_ui_load_stabg(&manager, data, sizeof(data), NULL) <= 0) goto manager_done;
    memset(panels, 0x5a, sizeof(*panels));
    if (nexus_v1_stabg_nbg2_build(panels, &manager, bad, 2, 0x20000) ||
        nexus_v1_stabg_nbg2_build(panels, &manager, maps, 4, 0x20001) ||
        nexus_v1_stabg_nbg2_build(panels, &manager, maps, 4, 0x7f000) ||
        ((uint8_t *)panels)[0] != 0x5a) goto manager_done;
    if (!nexus_v1_stabg_nbg2_build(panels, &manager, maps, 4, 0x20000) ||
        panels->slot_count != 4) goto manager_done;
    for (slot = 0; slot < 4; ++slot) {
        const uint8_t *panel = nexus_ui_stabg_panel_pixels(&manager, maps[slot]);
        for (y = 0; y < 48; ++y) for (x = 0; x < 64; ++x) {
            size_t tile = slot * 48 + (y / 8) * 8 + x / 8;
            size_t name = ((size_t)panels->names[slot][y / 8][x / 8][2] << 8) |
                           panels->names[slot][y / 8][x / 8][3];
            if (name * 32 != 0x20000 + tile * 64 ||
                panels->names[slot][y / 8][x / 8][0] ||
                panels->names[slot][y / 8][x / 8][1] ||
                panels->characters[tile][(y % 8) * 8 + x % 8] != panel[y * 64 + x])
                goto manager_done;
        }
    }
    input.vram = vram; input.vram_size = 0x80000;
    input.cram = cram; input.cram_size = 4096;
    input.registers = regs; input.registers_size = sizeof(regs);
    input.display_state_verified = 1;
    if (!nexus_v1_vdp2_scene_decode_nbg2(before, &input, &receipt)) goto manager_done;
    memset(vram + 0x64000U, 0x5a, sizeof(manager.stabg_tiles->tiles));
    if (!nexus_v1_stabg_nbg2_initialize_tiles(&manager, vram, 0x80000U) ||
        fingerprint(vram, 0x80000U) != UINT64_C(0x1bca631b6500a9c6)) goto manager_done;
    /* Restore the exact captured names from the original STABG tile IDs. */
    for (y = 0; y < 6U; ++y)
        memset(vram + 0x60000U + (y * 64U + 1U) * 4U, 0, 16U * 4U);
    if (!nexus_v1_stabg_nbg2_upload_retail(&manager, maps, 2, vram, 0x80000U,
            cram, 4096U, 0x60000U) ||
        fingerprint(vram, 0x80000U) != UINT64_C(0x1bca631b6500a9c6) ||
        fingerprint(cram, 4096U) != UINT64_C(0x54057c8d63f03f81)) goto manager_done;
    vram[0x64040U] ^= 1U;
    if (nexus_v1_stabg_nbg2_upload_retail(&manager, maps, 2, vram, 0x80000U,
            cram, 4096U, 0x60000U) ||
        fingerprint(vram, 0x80000U) == UINT64_C(0x1bca631b6500a9c6)) goto manager_done;
    vram[0x64040U] ^= 1U;
    /* Frame 300 contains maps 1 and 6 at cells (1,0) and (9,0).
     * Replace only those names with independently allocated source tiles. */
    {
        uint8_t saved = panels->names[0][0][0][0];
        panels->names[0][0][0][0] = 1;
        if (nexus_v1_stabg_nbg2_upload(panels, vram, 0x80000, cram, 4096, 0x60000, 1, 0))
            goto manager_done;
        panels->names[0][0][0][0] = saved;
        if (nexus_v1_stabg_nbg2_upload(panels, vram, 0x80000, cram, 4096, 0x20000, 1, 0) ||
            nexus_v1_stabg_nbg2_upload(panels, vram, 0x80000, cram, 4096, 0x60000, 40, 0) ||
            fingerprint(vram, 0x80000) != UINT64_C(0x1bca631b6500a9c6) ||
            fingerprint(cram, 4096) != UINT64_C(0x54057c8d63f03f81))
            goto manager_done;
    }
    /* Build the two-slot variant to preserve the captured empty slots. */
    {
        uint8_t prior[4096], used[256] = {0};
        size_t index;
        memcpy(prior, cram, sizeof(prior));
        if (!nexus_v1_stabg_nbg2_build(panels, &manager, maps, 2, 0x20000))
            goto manager_done;
        for (index = 0; index < 2U * 64U * 48U; ++index)
            used[((const uint8_t *)panels->characters)[index]] = 1U;
        if (!nexus_v1_stabg_nbg2_upload(panels, vram, 0x80000, cram, 4096, 0x60000, 1, 0))
            goto manager_done;
        for (index = 0; index < sizeof(prior); ++index) {
            uint8_t expected = index < 512U && index / 2U && used[index / 2U]
                ? panels->cram[index] : prior[index];
            if (cram[index] != expected) goto manager_done;
        }
    }
    if (!nexus_v1_vdp2_scene_decode_nbg2(after, &input, &receipt)) goto manager_done;
    for (y = 0; y < 48; ++y) for (x = 8; x < 136; ++x) {
        size_t p = y * 320 + x;
        if (before->index_buffer[p] != after->index_buffer[p] ||
            (before->index_buffer[p] && before->rgba_buffer[p] != after->rgba_buffer[p])) {
            fprintf(stderr, "STABG NBG2 mismatch at %zu,%zu\n", x, y);
            goto manager_done;
        }
    }
    puts("PASS: source STABG names and characters reproduce both captured NBG2 panels");
    result = 0;
manager_done:
    nexus_ui_manager_free(&manager);
done:
    free(after); free(before); free(panels); free(cram); free(vram);
    return result;
}

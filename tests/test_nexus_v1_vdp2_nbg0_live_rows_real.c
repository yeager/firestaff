#include "firestaff_x68k_media_receipt.h"
#include "nexus_v1_vdp2_capture_compositor.h"
#include "nexus_v1_vdp2_scene_compositor.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t *data; size_t size; } Blob;

static Blob read_file(const char *path)
{
    Blob b = {NULL, 0U}; FILE *f; long n;
    if (!path || !(f = fopen(path, "rb"))) return b;
    if (fseek(f, 0, SEEK_END) || (n = ftell(f)) < 0 || fseek(f, 0, SEEK_SET)) { fclose(f); return b; }
    b.data = (uint8_t *)malloc((size_t)n + 1U);
    if (!b.data || fread(b.data, 1U, (size_t)n, f) != (size_t)n) { free(b.data); b.data = NULL; fclose(f); return b; }
    fclose(f); b.data[n] = 0U; b.size = (size_t)n; return b;
}

static int hash_is(const Blob *b, const char *expected)
{
    char actual[65];
    return b->data && firestaff_x68k_media_receipt_sha256_hex(b->data, b->size, actual, sizeof(actual)) == 0 && strcmp(actual, expected) == 0;
}

static Blob read_capture_file(const char *root, const char *relative)
{
    size_t n = strlen(root) + strlen(relative) + 2U;
    char *path = (char *)malloc(n);
    Blob b = {NULL, 0U};
    if (!path) return b;
    snprintf(path, n, "%s/%s", root, relative);
    b = read_file(path);
    free(path);
    return b;
}

int main(void)
{
    const char *root = getenv("FIRESTAFF_NEXUS_NBG0_LIVE_CAPTURE_DIR");
    const char *replay_path = getenv("FIRESTAFF_NEXUS_NBG0_LIVE_REPLAY_RGB");
    Blob fbs = {0}, vram = {0}, cram = {0}, regs = {0};
    Nexus_V1_Vdp2YmirMenuCaptureFramebuffer *fb = NULL;
    Nexus_V1_Vdp2YmirNbg0ScanlineCaptureInput input;
    Nexus_V1_Vdp2YmirNbg0ScanlineCaptureReceipt receipt;
    const Nexus_V1_Vdp2YmirNbg0RowState rows[] = {
        {0U, 224U, 0x1f79U, 0x0bcdU, 0x00cdU, 0x00cdU, 0U, 0U}
    };
    FILE *out = NULL; size_t p; int rc = 1;
    if (!root || !*root) {
        puts("SKIP: set FIRESTAFF_NEXUS_NBG0_LIVE_CAPTURE_DIR");
        return 77;
    }
    fbs = read_capture_file(root, "dumps/vdp1-fbs.bin");
    vram = read_capture_file(root, "dumps/vdp2-vram.bin");
    cram = read_capture_file(root, "dumps/vdp2-cram.bin");
    regs = read_capture_file(root, "dumps/vdp2-registers.bin");
    fb = (Nexus_V1_Vdp2YmirMenuCaptureFramebuffer *)malloc(sizeof(*fb));
    if (!fbs.data || fbs.size != 524288U || !vram.data || vram.size != 524288U || !cram.data || cram.size != 4096U || !regs.data || regs.size != 512U || !fb ||
        !hash_is(&fbs, "0570c79b067adde55161ba2e16c09a628dcdf99b7b49f168d803c948b4479420") ||
        !hash_is(&vram, "2b6fe0392b1ff23c0c55f08423d179a74d7f481990e37aadd4e6bfd657d9cf45") ||
        !hash_is(&cram, "db282593790dec4a2bf8f76293c0458a1a140adc3351650bd56a417f0359e0de") ||
        !hash_is(&regs, "2d3ed242492f06aa8bac0aa90acfc823c488a6d07ec76d5932882233e80d2ff4")) {
        fprintf(stderr, "FAIL: authenticated NBG0 live-row capture size/hash\n"); goto done;
    }
    memset(&input, 0, sizeof(input));
    input.vdp1_display_framebuffer = fbs.data + 512U*256U*2U;
    input.vdp1_display_framebuffer_size = 512U*256U*2U;
    input.vdp2_vram = vram.data; input.vdp2_vram_size = vram.size;
    input.vdp2_cram = cram.data; input.vdp2_cram_size = cram.size;
    input.vdp2_registers = regs.data; input.vdp2_registers_size = regs.size;
    input.register_byte_order = NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG;
    input.row_states = rows; input.row_state_count = sizeof(rows)/sizeof(rows[0]);
    input.original_ymir_capture_verified = 1; input.row_states_verified = 1;
    memset(&receipt, 0, sizeof(receipt));
    if (nexus_v1_vdp2_capture_replay_ymir_nbg0_scanlines(fb, &input, &receipt) || receipt.valid) {
        fprintf(stderr, "FAIL: scanline replay accepted an unattested enabled NBG1 layer\n");
        goto done;
    }
    input.nbg1_transparency_verified = 1;
    if (!nexus_v1_vdp2_capture_replay_ymir_nbg0_scanlines(fb, &input, &receipt) || !receipt.valid || !receipt.capture_only || receipt.renderer_permitted || !receipt.nbg1_transparency_verified || receipt.uncovered_rows != 0 || receipt.nbg0_pixels != 21455 || receipt.vdp1_pixels != 50225 || receipt.vdp1_sprite_pixels != 41341 || receipt.back_screen_pixels != 8884) {
        fprintf(stderr, "FAIL: live-row replay receipt nbg0=%d vdp1=%d uncovered=%d\n", receipt.nbg0_pixels, receipt.vdp1_pixels, receipt.uncovered_rows); goto done;
    }
    /* The scene path must match every pixel of the authentic capture replay.
     * Its admission also checks NBG1 from VRAM rather than trusting a flag. */
    {
        Nexus_V1_SceneVdp1WordSurface *surface = malloc(sizeof(*surface));
        Nexus_V1_Vdp2SceneFrame *scene = malloc(sizeof(*scene));
        Nexus_V1_Vdp2SceneInput scene_input = {0};
        Nexus_V1_Vdp2StartupRowsReceipt scene_receipt;
        Nexus_V1_Vdp2YmirNbg0RowState built_rows[224];
        Blob snapshots = read_file(getenv("FIRESTAFF_NEXUS_NBG0_LINE_REGISTERS"));
        size_t x, y;
        int scene_ok = 0;
        if (!snapshots.data || snapshots.size != 224U * 512U ||
            !nexus_v1_vdp2_scene_build_startup_rows(built_rows, 224U,
                snapshots.data, 512U, 224U)) {
            free(snapshots.data); free(surface); free(scene); goto done;
        }
        for (y = 0U; y < 224U; ++y) {
            if (built_rows[y].first_output_row != y || built_rows[y].row_count != 1U ||
                built_rows[y].scroll_h_11_8 != 8057U || built_rows[y].scroll_v_11_8 != 3021U ||
                built_rows[y].increment_h_8_8 != 205U || built_rows[y].increment_v_8_8 != 205U ||
                built_rows[y].fractional_scroll_x_11_8 != 0U ||
                built_rows[y].fractional_scroll_y_11_8 != y * 205U) {
                free(snapshots.data); free(surface); free(scene); goto done;
            }
        }
        snapshots.data[223U * 512U + 0x99U] |= 1U;
        if (nexus_v1_vdp2_scene_build_startup_rows(built_rows, 224U,
                snapshots.data, 512U, 224U) ||
            built_rows[223].fractional_scroll_y_11_8 != 223U * 205U) {
            free(snapshots.data); free(surface); free(scene); goto done;
        }
        free(snapshots.data);
        if (!surface || !scene) { free(surface); free(scene); goto done; }
        for (y = 0; y < 224U; ++y) for (x = 0; x < 320U; ++x) {
            size_t offset = 512U * 256U * 2U + (y * 512U + x) * 2U;
            surface->words[y * 320U + x] =
                (uint16_t)(((uint16_t)fbs.data[offset] << 8U) | fbs.data[offset + 1U]);
        }
        scene_input.display = surface; scene_input.display_state_verified = 1;
        scene_input.vram = vram.data; scene_input.vram_size = vram.size;
        scene_input.cram = cram.data; scene_input.cram_size = cram.size;
        scene_input.registers = regs.data; scene_input.registers_size = regs.size;
        memset(scene, 0xa5, sizeof(*scene));
        if (nexus_v1_vdp2_scene_compose_startup_rows(scene, &scene_input, built_rows, 224U, 0, &scene_receipt) ||
            nexus_v1_vdp2_scene_compose_startup_rows(scene, &scene_input, built_rows, 224U, 1, &scene_receipt) == 0 ||
            !scene_receipt.valid || scene_receipt.nbg0_pixels != 21455U ||
            scene_receipt.sprite_pixels != 41341U || scene_receipt.back_pixels != 8884U ||
            memcmp(scene->rgba, fb->rgba_buffer, sizeof(scene->rgba)) != 0) goto scene_done;
        {
            Nexus_V1_Vdp2YmirNbg0RowState incomplete = rows[0];
            incomplete.row_count = 223U;
            memset(scene, 0xa5, sizeof(*scene));
            if (nexus_v1_vdp2_scene_compose_startup_rows(scene, &scene_input, &incomplete, 1U, 1, &scene_receipt) ||
                scene->rgba[0] != UINT32_C(0xa5a5a5a5) ||
                scene->rgba[320U * 224U - 1U] != UINT32_C(0xa5a5a5a5)) goto scene_done;
        }
        {
            uint8_t *probe = malloc(vram.size);
            size_t character = (((size_t)vram.data[0x5c002U] << 8U) |
                                vram.data[0x5c003U]) << 5U;
            if (!probe) goto scene_done;
            memcpy(probe, vram.data, vram.size);
            probe[character & 0x7ffffU] = 0xffU;
            scene_input.vram = probe;
            if (nexus_v1_vdp2_scene_compose_startup_rows(scene, &scene_input, rows, 1U, 1, &scene_receipt) ||
                scene->rgba[0] != UINT32_C(0xa5a5a5a5)) {
                free(probe); goto scene_done;
            }
            free(probe);
        }
        scene_ok = 1;
scene_done:
        free(scene); free(surface);
        if (!scene_ok) { fprintf(stderr, "FAIL: startup scene scanline parity or admission\n"); goto done; }
    }
    /* Probe the ninth horizontal pixel bit and live fractional accumulators
     * using authentic VRAM. Row 50 contains visible bitmap differences. */
    {
        Nexus_V1_Vdp2YmirNbg0RowState probe_rows[] = {
            {0U, 224U, 0x11f65U, 0x0bc6U, 0x00cdU, 0x00cdU, 0U, 0U},
            {50U, 1U, 0x11e65U, 0x0ac6U, 0x00cdU, 0x00cdU,
             0x100U, 50U * 0x00cdU + 0x100U}
        };
        uint8_t probe_registers[512U];
        size_t bytes = 224U * 320U * sizeof(uint32_t);
        uint32_t *expected = (uint32_t *)malloc(bytes);
        if (!expected) goto done;
        memcpy(probe_registers, regs.data, sizeof(probe_registers));
        probe_registers[0x70] |= 1U;
        input.vdp2_registers = probe_registers;
        input.row_states = probe_rows; input.row_state_count = 1U;
        if (!nexus_v1_vdp2_capture_replay_ymir_nbg0_scanlines(fb, &input, &receipt)) {
            free(expected);
            goto done;
        }
        memcpy(expected, fb->rgba_buffer, bytes);
        input.row_states = &probe_rows[1]; input.row_state_count = 1U;
        if (!nexus_v1_vdp2_capture_replay_ymir_nbg0_scanlines(fb, &input, &receipt) ||
            receipt.uncovered_rows != 223 ||
            memcmp(expected, fb->rgba_buffer, bytes) != 0) {
            free(expected);
            fprintf(stderr, "FAIL: NBG0 fallback or fractional scroll differs\n");
            goto done;
        }
        free(expected);
        input.vdp2_registers = regs.data;
        input.row_states = rows; input.row_state_count = sizeof(rows)/sizeof(rows[0]);
        if (!nexus_v1_vdp2_capture_replay_ymir_nbg0_scanlines(fb, &input, &receipt))
            goto done;
    }
    /* Probe the per-line back screen with a color from the captured VRAM.
     * The retail frame's back table is black, so preserve the original bytes. */
    {
        uint8_t *probe_vram = (uint8_t *)malloc(vram.size);
        size_t color_offset, pixel;
        uint16_t color;
        if (!probe_vram) goto done;
        for (color_offset = 0U; color_offset + 1U < vram.size; color_offset += 2U)
            if ((vram.data[color_offset] & 0x7fU) || vram.data[color_offset + 1U]) break;
        for (pixel = 320U; pixel < 320U * 224U; ++pixel) {
            size_t y = pixel / 320U, x = pixel % 320U;
            size_t sx = ((0x1f79U + x * 0xcdU) >> 8U) & 511U;
            size_t sy = ((0x0bcdU + y * 0xcdU) >> 8U) & 255U;
            size_t sprite = (y * 512U + x) * 2U;
            const uint8_t *display = input.vdp1_display_framebuffer;
            if (display[sprite] == 0x80U && display[sprite + 1U] == 0U &&
                vram.data[sy * 512U + sx] == 0U)
                break;
        }
        if (color_offset + 1U >= vram.size || pixel == 320U * 224U) {
            free(probe_vram);
            goto done;
        }
        color = (uint16_t)(((uint16_t)vram.data[color_offset] << 8U) |
                           vram.data[color_offset + 1U]);
        memcpy(probe_vram, vram.data, vram.size);
        {
            size_t back = 0x7f000U + (pixel / 320U) * 2U;
            probe_vram[back] = vram.data[color_offset];
            probe_vram[back + 1U] = vram.data[color_offset + 1U];
        }
        input.vdp2_vram = probe_vram;
        if (!nexus_v1_vdp2_capture_replay_ymir_nbg0_scanlines(fb, &input, &receipt) ||
            fb->rgba_buffer[pixel] != (UINT32_C(0xff000000) |
                (((uint32_t)color & 0x1fU) << 19U) |
                (((uint32_t)color & 0x03e0U) << 6U) |
                (((uint32_t)color & 0x7c00U) >> 7U))) {
            free(probe_vram);
            fprintf(stderr, "FAIL: per-line NBG0 back-screen color\n");
            goto done;
        }
        {
            uint8_t probe_registers[512U];
            memcpy(probe_registers, regs.data, sizeof(probe_registers));
            probe_registers[0xac] &= 0x7fU;
            probe_vram[0x7f000U] = vram.data[color_offset];
            probe_vram[0x7f001U] = vram.data[color_offset + 1U];
            input.vdp2_registers = probe_registers;
            if (!nexus_v1_vdp2_capture_replay_ymir_nbg0_scanlines(fb, &input, &receipt) ||
                fb->rgba_buffer[pixel] != (UINT32_C(0xff000000) |
                    (((uint32_t)color & 0x1fU) << 19U) |
                    (((uint32_t)color & 0x03e0U) << 6U) |
                    (((uint32_t)color & 0x7c00U) >> 7U))) {
                free(probe_vram);
                fprintf(stderr, "FAIL: single-color NBG0 back screen\n");
                goto done;
            }
        }
        free(probe_vram);
        input.vdp2_registers = regs.data;
        input.vdp2_vram = vram.data;
        if (!nexus_v1_vdp2_capture_replay_ymir_nbg0_scanlines(fb, &input, &receipt))
            goto done;
    }
    {
        uint8_t *probe_display = (uint8_t *)malloc(input.vdp1_display_framebuffer_size);
        if (!probe_display) goto done;
        memcpy(probe_display, input.vdp1_display_framebuffer,
               input.vdp1_display_framebuffer_size);
        size_t last = (223U * 512U + 319U) * 2U;
        probe_display[last] = 0U; probe_display[last + 1U] = 1U;
        memset(fb, 0xa5, sizeof(*fb));
        input.vdp1_display_framebuffer = probe_display;
        if (nexus_v1_vdp2_capture_replay_ymir_nbg0_scanlines(fb, &input, &receipt) ||
            receipt.valid) {
            free(probe_display);
            fprintf(stderr, "FAIL: unhandled indexed sprite was accepted\n");
            goto done;
        }
        for (p = 0U; p < 320U * 224U; ++p) {
            if (fb->rgba_buffer[p] != UINT32_C(0xa5a5a5a5)) {
                free(probe_display);
                fprintf(stderr, "FAIL: rejected indexed sprite changed output\n");
                goto done;
            }
        }
        free(probe_display);
        input.vdp1_display_framebuffer = fbs.data + 512U * 256U * 2U;
        if (!nexus_v1_vdp2_capture_replay_ymir_nbg0_scanlines(fb, &input, &receipt))
            goto done;
    }
    if (!replay_path || !(out = fopen(replay_path, "wb"))) { fprintf(stderr, "FAIL: replay output path\n"); goto done; }
    for (p = 0; p < 320U*224U; ++p) {
        uint32_t c = fb->rgba_buffer[p]; uint8_t rgb[3] = {(uint8_t)(c>>16U), (uint8_t)(c>>8U), (uint8_t)c};
        if (fwrite(rgb, 1U, 3U, out) != 3U) { fclose(out); out = NULL; goto done; }
    }
    if (fclose(out)) { out = NULL; goto done; } out = NULL;
    printf("PASS: live NBG0 rows composed: NBG0=%d VDP1=%d rows=0..223; capture-only\n", receipt.nbg0_pixels, receipt.vdp1_pixels);
    rc = 0;
done:
    if (out) fclose(out);
    free(fb); free(fbs.data); free(vram.data); free(cram.data); free(regs.data);
    return rc;
}

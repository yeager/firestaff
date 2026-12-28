#include "nexus_v1_vdp2_tilemap_capture_compositor.h"
#include "nexus_v1_vdp2_scene_compositor.h"
#include "firestaff_x68k_media_receipt.h"

#include <limits.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const ymir_pass0_environment[] = {
    "FIRESTAFF_NEXUS_YMIR_PASS0_VDP1_FBS",
    "FIRESTAFF_NEXUS_YMIR_PASS0_VDP2_VRAM",
    "FIRESTAFF_NEXUS_YMIR_PASS0_VDP2_CRAM",
    "FIRESTAFF_NEXUS_YMIR_PASS0_VDP2_REGS",
    "FIRESTAFF_NEXUS_YMIR_PASS0_RENDERED",
    "FIRESTAFF_NEXUS_YMIR_PASS0_STACK_OUT"
};

static int any_environment_value_set(
    const char *const *names, size_t count)
{
    size_t i;
    for (i = 0U; i < count; ++i) {
        const char *value = getenv(names[i]);
        if (value && *value) return 1;
    }
    return 0;
}

static int all_environment_values_set(
    const char *const *names, size_t count)
{
    size_t i;
    for (i = 0U; i < count; ++i) {
        const char *value = getenv(names[i]);
        if (!value || !*value) return 0;
    }
    return 1;
}

static void le16(uint8_t *p, unsigned int value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8U);
}

static void be16(uint8_t *p, unsigned int value)
{
    p[0] = (uint8_t)(value >> 8U);
    p[1] = (uint8_t)value;
}

static uint32_t expected_ymir_rgb555(uint16_t value)
{
    uint32_t red = ((uint32_t)value & 0x1fU) << 3U;
    uint32_t green = ((uint32_t)value >> 2U) & 0xf8U;
    uint32_t blue = ((uint32_t)value >> 7U) & 0xf8U;
    return UINT32_C(0xff000000) | (red << 16U) | (green << 8U) | blue;
}

static uint8_t *read_exact_bytes(const char *path, size_t expected_size)
{
    FILE *file;
    uint8_t *bytes;
    long size;
    if (!path || !*path) return NULL;
    file = fopen(path, "rb");
    if (!file || fseek(file, 0, SEEK_END) != 0 ||
        (size = ftell(file)) < 0 || (size_t)size != expected_size ||
        fseek(file, 0, SEEK_SET) != 0) {
        if (file) fclose(file);
        return NULL;
    }
    bytes = (uint8_t *)malloc(expected_size);
    if (!bytes || fread(bytes, 1U, expected_size, file) != expected_size) {
        free(bytes);
        fclose(file);
        return NULL;
    }
    fclose(file);
    return bytes;
}

static uint8_t *read_all_bytes(const char *path, size_t *out_size)
{
    FILE *file;
    uint8_t *bytes;
    long size;
    if (out_size) *out_size = 0U;
    if (!path || !*path) return NULL;
    file = fopen(path, "rb");
    if (!file || fseek(file, 0, SEEK_END) != 0 ||
        (size = ftell(file)) < 0 || fseek(file, 0, SEEK_SET) != 0) {
        if (file) fclose(file);
        return NULL;
    }
    bytes = (uint8_t *)malloc((size_t)size);
    if (!bytes || fread(bytes, 1U, (size_t)size, file) != (size_t)size) {
        free(bytes);
        fclose(file);
        return NULL;
    }
    fclose(file);
    if (out_size) *out_size = (size_t)size;
    return bytes;
}

static uint32_t read_le32_local(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8U) |
        ((uint32_t)bytes[2] << 16U) | ((uint32_t)bytes[3] << 24U);
}

static uint64_t read_le64_local(const uint8_t *bytes)
{
    uint64_t value = 0U;
    unsigned int i;
    for (i = 0U; i < 8U; ++i) value |= (uint64_t)bytes[i] << (i * 8U);
    return value;
}

static int bytes_have_sha256(const uint8_t *bytes, size_t size,
                             const char *expected)
{
    char actual[65];
    return bytes && expected &&
        firestaff_x68k_media_receipt_sha256_hex(
            bytes, size, actual, sizeof(actual)) == 0 &&
        strcmp(actual, expected) == 0;
}

static int capture_plane_have_sha256(
    const Nexus_V1_Vdp2CapturePlane *plane, const char *expected)
{
    const size_t pixels = NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH *
        NEXUS_V1_VDP2_NBG2_CAPTURE_HEIGHT;
    uint8_t *serialized;
    size_t pixel;
    int matches;
    if (!plane || !expected) return 0;
    serialized = (uint8_t *)malloc(pixels * 4U);
    if (!serialized) return 0;
    for (pixel = 0U; pixel < pixels; ++pixel) {
        uint32_t rgba = plane->rgba_buffer[pixel];
        serialized[pixel * 4U] = plane->index_buffer[pixel];
        serialized[pixel * 4U + 1U] = (uint8_t)(rgba >> 16U);
        serialized[pixel * 4U + 2U] = (uint8_t)(rgba >> 8U);
        serialized[pixel * 4U + 3U] = (uint8_t)rgba;
    }
    matches = bytes_have_sha256(serialized, pixels * 4U, expected);
    free(serialized);
    return matches;
}

static int write_capture_plane(const char *path,
                               const Nexus_V1_Vdp2CapturePlane *plane)
{
    FILE *output;
    size_t pixel;
    if (!path || !*path) return 1;
    output = fopen(path, "wb");
    if (!output) return 0;
    for (pixel = 0U; pixel < NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH *
                            NEXUS_V1_VDP2_NBG2_CAPTURE_HEIGHT; ++pixel) {
        uint32_t rgba = plane->rgba_buffer[pixel];
        uint8_t encoded[4] = {
            plane->index_buffer[pixel], (uint8_t)(rgba >> 16U),
            (uint8_t)(rgba >> 8U), (uint8_t)rgba
        };
        if (fwrite(encoded, 1U, sizeof(encoded), output) != sizeof(encoded)) {
            fclose(output);
            return 0;
        }
    }
    return fclose(output) == 0;
}

static int write_ymir_priority_stack(const char *path,
    const Nexus_V1_Vdp2YmirPriorityStackPlane *plane)
{
    FILE *output;
    size_t pixel;
    if (!path || !*path) return 1;
    output = fopen(path, "wb");
    if (!output) return 0;
    for (pixel = 0U; pixel < NEXUS_V1_VDP2_CAPTURE_PIXELS; ++pixel) {
        uint32_t rgba = plane->rgba_buffer[pixel];
        uint8_t encoded[4] = {plane->top_layer_buffer[pixel],
            (uint8_t)(rgba >> 16U), (uint8_t)(rgba >> 8U), (uint8_t)rgba};
        if (fwrite(encoded, 1U, sizeof(encoded), output) != sizeof(encoded)) {
            fclose(output);
            return 0;
        }
    }
    return fclose(output) == 0;
}

typedef struct {
    const char *vdp1_path;
    const char *vram_path;
    const char *cram_path;
    const char *registers_path;
    const char *output_path;
    const char *vdp1_sha256;
    const char *vram_sha256;
    const char *cram_sha256;
    const char *registers_sha256;
    const char *reference_path;
    const char *reference_sha256;
    int expected_vdp1_rgb_pixels;
    int expected_vdp1_cram_pixels;
    int expected_nbg0_pixels;
    int expected_nbg1_pixels;
    int expected_nbg2_pixels;
} YmirPriorityStackCapture;

/* Probe the title compositor with the authenticated three-layer image.
 * NBG0 uses per-character priority, so bit zero comes from BMPNA. */
static int title_nbg0_priority_probe(const uint8_t *fbs, const uint8_t *vram,
    const uint8_t *cram, uint8_t *registers)
{
    Nexus_V1_SceneVdp1WordSurface *surface = calloc(1, sizeof(*surface));
    Nexus_V1_Vdp2SceneFrame *first = malloc(sizeof(*first)), *next = malloc(sizeof(*next));
    Nexus_V1_Vdp2SceneReceipt a, b;
    Nexus_V1_Vdp2SceneInput input;
    uint8_t original = registers[0xf9];
    uint8_t sprite_control_high = registers[0xe0];
    int ok = 0, stage = 0;
    if (!surface || !first || !next) goto done;
    for (size_t y = 0; y < NEXUS_FB_H; ++y)
        for (size_t x = 0; x < NEXUS_FB_W; ++x) {
            size_t p = (y * 512U + x) * 2U;
            surface->words[y * NEXUS_FB_W + x] = (uint16_t)((fbs[p] << 8U) | fbs[p + 1U]);
        }
    input = (Nexus_V1_Vdp2SceneInput){surface, vram, cram, registers, 0x80000U, 0x1000U, 512U, 1};
    {
        uint8_t original_bgon = registers[0x21];
        static const uint8_t masks[] = {0, 1, 2, 3, 4, 5, 6, 7};
        for (size_t i = 0; i < sizeof(masks); ++i) {
            unsigned mask = masks[i];
            registers[0x21] = (uint8_t)mask;
            stage = 10 + (int)i;
            if (!nexus_v1_vdp2_scene_compose_title_nbg1(first, &input, &a) ||
                (!!a.nbg0_pixels != !!(mask & 1U)) ||
                (!!a.nbg1_pixels != !!(mask & 2U)) ||
                (!!a.nbg2_pixels != !!(mask & 4U))) {
                registers[0x21] = original_bgon;
                goto done;
            }
        }
        registers[0x21] = original_bgon;
    }
    stage = 20;
    registers[0xe0] = 0x05;
    if (!nexus_v1_vdp2_scene_compose_title_nbg1(first, &input, &a)) goto done;
    registers[0xe0] = 0x15;
    if (!nexus_v1_vdp2_scene_compose_title_nbg1(next, &input, &b) ||
        memcmp(first, next, sizeof(*first))) goto done;
    registers[0xe0] = 0x25;
    if (nexus_v1_vdp2_scene_compose_title_nbg1(next, &input, &b)) goto done;
    registers[0xe0] = sprite_control_high;
    registers[0xf9] = (uint8_t)(original & 0xf8U);
    stage = 1;
    if (!nexus_v1_vdp2_scene_compose_title_nbg1(first, &input, &a) || a.nbg0_pixels) goto done;
    registers[0xf9] |= 1U;
    stage = 2;
    if (!nexus_v1_vdp2_scene_compose_title_nbg1(next, &input, &b) ||
        memcmp(first, next, sizeof(*first)) || b.nbg0_pixels) goto done;
    registers[0xf9] = (uint8_t)((original & 0xf8U) | 6U);
    stage = 3;
    if (!nexus_v1_vdp2_scene_compose_title_nbg1(first, &input, &a) || !a.nbg0_pixels) goto done;
    registers[0xf9] |= 1U;
    stage = 4;
    if (!nexus_v1_vdp2_scene_compose_title_nbg1(next, &input, &b) ||
        memcmp(first, next, sizeof(*first)) || a.nbg0_pixels != b.nbg0_pixels) goto done;
    ok = 1;
done:
    if (!ok) fprintf(stderr, "FAIL: title NBG0 priority probe stage %d\n", stage);
    registers[0xf9] = original;
    registers[0xe0] = sprite_control_high;
    free(next); free(first); free(surface);
    return ok;
}

static int run_external_ymir_priority_stack_capture(
    const YmirPriorityStackCapture *capture)
{
    uint8_t *vdp1 = NULL, *vdp1_display = NULL;
    uint8_t *vram = NULL, *cram = NULL, *registers = NULL;
    uint8_t *reference = NULL;
    Nexus_V1_Vdp2YmirPriorityStackPlane *plane = NULL;
    Nexus_V1_Vdp2YmirPriorityStackReceipt receipt;
    int ok = 0;
    if (!capture || !capture->vdp1_path || !capture->vram_path ||
        !capture->cram_path || !capture->registers_path ||
        !capture->output_path || !capture->vdp1_sha256 ||
        !capture->vram_sha256 || !capture->cram_sha256 ||
        !capture->registers_sha256 ||
        ((capture->reference_path == NULL) !=
         (capture->reference_sha256 == NULL)))
        return 0;
    vdp1 = read_exact_bytes(capture->vdp1_path,
                            NEXUS_V1_SATURN_VDP1_VRAM_BYTES);
    vram = read_exact_bytes(capture->vram_path,
                            NEXUS_V1_SATURN_VDP2_VRAM_BYTES);
    cram = read_exact_bytes(capture->cram_path,
                            NEXUS_V1_SATURN_VDP2_CRAM_BYTES);
    registers = read_exact_bytes(capture->registers_path, 512U);
    if (capture->reference_path)
        reference = read_exact_bytes(capture->reference_path,
            NEXUS_V1_VDP2_CAPTURE_PIXELS * 4U);
    vdp1_display = (uint8_t *)calloc(1U, NEXUS_V1_SATURN_VDP1_VRAM_BYTES);
    plane = (Nexus_V1_Vdp2YmirPriorityStackPlane *)malloc(sizeof(*plane));
    if (!vdp1 || !vdp1_display || !vram || !cram || !registers || !plane ||
        (capture->reference_path && !reference) ||
        !bytes_have_sha256(vdp1, NEXUS_V1_SATURN_VDP1_VRAM_BYTES,
                           capture->vdp1_sha256) ||
        !bytes_have_sha256(vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
                           capture->vram_sha256) ||
        !bytes_have_sha256(cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES,
                           capture->cram_sha256) ||
        !bytes_have_sha256(registers, 512U, capture->registers_sha256) ||
        (reference && !bytes_have_sha256(reference,
            NEXUS_V1_VDP2_CAPTURE_PIXELS * 4U,
            capture->reference_sha256)))
        goto cleanup;
    /* Ymir's --dump-memory VDP1 FBS payload stores the draw framebuffer
     * first and the display framebuffer second. VDP2 samples the latter. */
    memcpy(vdp1_display,
           vdp1 + NEXUS_V1_SATURN_VDP1_VRAM_BYTES / 2U,
           NEXUS_V1_SATURN_VDP1_VRAM_BYTES / 2U);
    if (!nexus_v1_vdp2_capture_compose_ymir_priority_stack(
            plane, vdp1_display, NEXUS_V1_SATURN_VDP1_VRAM_BYTES,
            vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
            cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES, registers, 512U,
            NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG, 1, 1, &receipt))
        goto cleanup;
    if (!receipt.valid || !receipt.capture_only || receipt.renderer_permitted ||
        !receipt.registers_verified || !receipt.vdp1_framebuffer_verified ||
        !receipt.original_ymir_capture_verified ||
        !receipt.pixel_priority_stack_verified ||
        receipt.color_calculation_cases_unsupported ||
        receipt.shadow_cases_unsupported ||
        receipt.vdp1_rgb_pixels != capture->expected_vdp1_rgb_pixels ||
        receipt.vdp1_cram_pixels != capture->expected_vdp1_cram_pixels ||
        receipt.nbg0_pixels != capture->expected_nbg0_pixels ||
        receipt.nbg1_pixels != capture->expected_nbg1_pixels ||
        receipt.nbg2_pixels != capture->expected_nbg2_pixels ||
        receipt.empty_pixels != 0 ||
        !write_ymir_priority_stack(capture->output_path, plane))
        goto cleanup;
    if (reference) {
        size_t pixel;
        for (pixel = 0U; pixel < NEXUS_V1_VDP2_CAPTURE_PIXELS; ++pixel) {
            uint32_t rgba = plane->rgba_buffer[pixel];
            if ((uint8_t)(rgba >> 16U) != reference[pixel * 4U] ||
                (uint8_t)(rgba >> 8U) != reference[pixel * 4U + 1U] ||
                (uint8_t)rgba != reference[pixel * 4U + 2U])
                goto cleanup;
        }
    }
    if (registers[0x21] == 7U && !(registers[0x2d] & 0x20U) &&
        !title_nbg0_priority_probe(vdp1_display, vram, cram, registers)) goto cleanup;
    /* With SPCTL type 6 and the sprite window enabled, 0x8000 and
     * 0x0000 both expose the underlying layers. Probe a visible RGB sprite. */
    {
        Nexus_V1_Vdp2YmirPriorityStackPlane *zero_plane = malloc(sizeof(*zero_plane));
        Nexus_V1_Vdp2YmirPriorityStackReceipt zero_receipt, window_receipt;
        size_t pixel, offset;
        int zero_ok, window_ok;
        if (!zero_plane) goto cleanup;
        for (pixel = 0U; pixel < NEXUS_V1_VDP2_CAPTURE_PIXELS; ++pixel) {
            offset = ((pixel / 320U) * 512U + pixel % 320U) * 2U;
            if (plane->top_layer_buffer[pixel] == NEXUS_V1_VDP2_STACK_LAYER_VDP1 &&
                (vdp1_display[offset] & 0x80U)) break;
        }
        if (pixel == NEXUS_V1_VDP2_CAPTURE_PIXELS) {
            free(zero_plane);
            goto cleanup;
        }
        offset = ((pixel / 320U) * 512U + pixel % 320U) * 2U;
        vdp1_display[offset] = 0U; vdp1_display[offset + 1U] = 0U;
        zero_ok = nexus_v1_vdp2_capture_compose_ymir_priority_stack(
            zero_plane, vdp1_display, NEXUS_V1_SATURN_VDP1_VRAM_BYTES,
            vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES, cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES,
            registers, 512U, NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG, 1, 1, &zero_receipt);
        vdp1_display[offset] = 0x80U;
        window_ok = nexus_v1_vdp2_capture_compose_ymir_priority_stack(
            plane, vdp1_display, NEXUS_V1_SATURN_VDP1_VRAM_BYTES,
            vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES, cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES,
            registers, 512U, NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG, 1, 1, &window_receipt);
        if (zero_ok != window_ok || memcmp(&zero_receipt, &window_receipt, sizeof(zero_receipt)) ||
            memcmp(zero_plane, plane, sizeof(*plane))) {
            free(zero_plane);
            fprintf(stderr, "FAIL: sprite-window transparency differs from zero\n");
            goto cleanup;
        }
        free(zero_plane);
    }
    ok = 1;
cleanup:
    free(plane);
    free(vdp1_display);
    free(reference);
    free(registers);
    free(cram);
    free(vram);
    free(vdp1);
    return ok;
}

static int run_external_ymir_priority_stack(void)
{
    static const YmirPriorityStackCapture frame0 = {
        NULL, NULL, NULL, NULL, NULL,
        "e8757bb073a981ad3aaa95c32a0c657818c1264334e7c5fdea523b3f3085b2c0",
        "13abf6999d4b2a06b8286954bd603bbc47181d0456c396c337cc45a92bd1c3d8",
        "a6391dc71fd9e5d757b6648d17d4d8da8dc83755ba7eb48749cdfdd5b2a8c382",
        "38991f55938600816730aa8c634771347790a13349236a5933e336e6861e08c4",
        NULL,
        "9dcb81a08e186aedf674ac72a89669715926f205e072322114c9ac5edc528ebb",
        62471U, 2333U, 3297U, 74U, 3505U
    };
    static const YmirPriorityStackCapture frame239 = {
        NULL, NULL, NULL, NULL, NULL,
        "82caef1162741e5baca99e3a8747abb62bd0568df84c75cc0a781176b6636f04",
        "148eebc95b80465a278b7f6d9c1025ee378ec6d288563de3e52ba8af986d94cc",
        "f97f5ebf7bcfab263514895097ec40e6c5dca6dd91fe878f1691e9f204d8515d",
        "308b3c23bb1db102d3833801a836f0141540fe0870069abb37d2041e57f9b555",
        NULL, NULL, 59884U, 491U, 3954U, 148U, 7203U
    };
    static const YmirPriorityStackCapture frame397 = {
        NULL, NULL, NULL, NULL, NULL,
        "82caef1162741e5baca99e3a8747abb62bd0568df84c75cc0a781176b6636f04",
        "148eebc95b80465a278b7f6d9c1025ee378ec6d288563de3e52ba8af986d94cc",
        "76c0f491634b7ddcb86f0fe688e35e1e08e0c594640b068bb175abecec669c77",
        "e853e43bfc7d73d3425c56bf9c5258217c6db63d12859d4cbf587662be0799cd",
        NULL, NULL, 59884U, 491U, 3954U, 148U, 7203U
    };
    static const YmirPriorityStackCapture frame2173 = {
        NULL, NULL, NULL, NULL, NULL,
        "82caef1162741e5baca99e3a8747abb62bd0568df84c75cc0a781176b6636f04",
        "972bf6209ec8543a0665b5077a1c8f069ec213cea100be623b591268e1a03e31",
        "244e7d84c910f5555f12250dde6ccf698171682588ba88253fa73fb2478006de",
        "e853e43bfc7d73d3425c56bf9c5258217c6db63d12859d4cbf587662be0799cd",
        NULL, NULL, 59884U, 491U, 3954U, 148U, 7203U
    };
    static const YmirPriorityStackCapture frame300 = {
        NULL, NULL, NULL, NULL, NULL,
        "82caef1162741e5baca99e3a8747abb62bd0568df84c75cc0a781176b6636f04",
        "6a5660371b4814156efdb6d62f80b884b2515b1014b075366666aa1d071dd711",
        "faf2c8f3adbd4d89a562e28b744f772683cbbc822e0413e2088298a51a35f85a",
        "e26d0632deaad24ae9672eff670536749cf86ae34fdf39b7ad8e06999ee9d607",
        NULL,
        "0428f9e456ea7b211657a5a6b012f08f72ded4c73a75327edc4dc90d3e607273",
        65500U, 491U, 2110U, 74U, 3505U
    };
    YmirPriorityStackCapture capture;
    int ran = 0;
    if (any_environment_value_set(ymir_pass0_environment,
            sizeof(ymir_pass0_environment) / sizeof(ymir_pass0_environment[0]))) {
        if (!all_environment_values_set(ymir_pass0_environment,
                sizeof(ymir_pass0_environment) /
                    sizeof(ymir_pass0_environment[0])))
            return 0;
        capture = frame0;
        capture.vdp1_path = getenv("FIRESTAFF_NEXUS_YMIR_PASS0_VDP1_FBS");
        capture.vram_path = getenv("FIRESTAFF_NEXUS_YMIR_PASS0_VDP2_VRAM");
        capture.cram_path = getenv("FIRESTAFF_NEXUS_YMIR_PASS0_VDP2_CRAM");
        capture.registers_path = getenv("FIRESTAFF_NEXUS_YMIR_PASS0_VDP2_REGS");
        capture.output_path = getenv("FIRESTAFF_NEXUS_YMIR_PASS0_STACK_OUT");
        capture.reference_path = getenv("FIRESTAFF_NEXUS_YMIR_PASS0_RENDERED");
        if (!run_external_ymir_priority_stack_capture(&capture)) return 0;
        ran = 1;
    }
    if (getenv("FIRESTAFF_NEXUS_YMIR_VDP1_FBS")) {
        capture = frame239;
        capture.vdp1_path = getenv("FIRESTAFF_NEXUS_YMIR_VDP1_FBS");
        capture.vram_path = getenv("FIRESTAFF_NEXUS_YMIR_NBG2_VRAM");
        capture.cram_path = getenv("FIRESTAFF_NEXUS_YMIR_NBG2_CRAM");
        capture.registers_path = getenv("FIRESTAFF_NEXUS_YMIR_NBG2_REGS");
        capture.output_path = getenv("FIRESTAFF_NEXUS_YMIR_VDP2_STACK_CAPTURE_OUT");
        if (!run_external_ymir_priority_stack_capture(&capture)) return 0;
        ran = 1;
    }
    if (getenv("FIRESTAFF_NEXUS_YMIR_FRAME397_VDP1_FBS")) {
        capture = frame397;
        capture.vdp1_path = getenv("FIRESTAFF_NEXUS_YMIR_FRAME397_VDP1_FBS");
        capture.vram_path = getenv("FIRESTAFF_NEXUS_YMIR_FRAME397_VDP2_VRAM");
        capture.cram_path = getenv("FIRESTAFF_NEXUS_YMIR_FRAME397_VDP2_CRAM");
        capture.registers_path = getenv("FIRESTAFF_NEXUS_YMIR_FRAME397_VDP2_REGS");
        capture.output_path = getenv("FIRESTAFF_NEXUS_YMIR_FRAME397_STACK_CAPTURE_OUT");
        if (!run_external_ymir_priority_stack_capture(&capture)) return 0;
        ran = 1;
    }
    if (getenv("FIRESTAFF_NEXUS_YMIR_FRAME300_VDP1_FBS")) {
        capture = frame300;
        capture.vdp1_path = getenv("FIRESTAFF_NEXUS_YMIR_FRAME300_VDP1_FBS");
        capture.vram_path = getenv("FIRESTAFF_NEXUS_YMIR_FRAME300_VDP2_VRAM");
        capture.cram_path = getenv("FIRESTAFF_NEXUS_YMIR_FRAME300_VDP2_CRAM");
        capture.registers_path = getenv("FIRESTAFF_NEXUS_YMIR_FRAME300_VDP2_REGS");
        capture.output_path = getenv("FIRESTAFF_NEXUS_YMIR_FRAME300_STACK_OUT");
        capture.reference_path = getenv("FIRESTAFF_NEXUS_YMIR_FRAME300_RENDERED");
        capture.reference_sha256 = frame300.reference_sha256;
        if (!run_external_ymir_priority_stack_capture(&capture)) return 0;
        ran = 1;
    }
    if (getenv("FIRESTAFF_NEXUS_YMIR_FRAME2173_VDP1_FBS")) {
        capture = frame2173;
        capture.vdp1_path = getenv("FIRESTAFF_NEXUS_YMIR_FRAME2173_VDP1_FBS");
        capture.vram_path = getenv("FIRESTAFF_NEXUS_YMIR_FRAME2173_VDP2_VRAM");
        capture.cram_path = getenv("FIRESTAFF_NEXUS_YMIR_FRAME2173_VDP2_CRAM");
        capture.registers_path = getenv("FIRESTAFF_NEXUS_YMIR_FRAME2173_VDP2_REGS");
        capture.output_path = getenv("FIRESTAFF_NEXUS_YMIR_FRAME2173_STACK_OUT");
        if (!run_external_ymir_priority_stack_capture(&capture)) return 0;
        ran = 1;
    }
    return ran;
}

static int run_external_ymir_mapd_nbg1_pass(void)
{
    const char *vram_path = getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG1_VRAM");
    const char *cram_path = getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG1_CRAM");
    const char *registers_path = getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG1_REGS");
    const char *output_path = getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG1_OUT");
    const char *source_version = getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG1_SOURCE_VERSION");
    const int previous_source = source_version &&
        strcmp(source_version, "previous") == 0;
    uint8_t *vram = NULL, *cram = NULL, *registers = NULL;
    Nexus_V1_Vdp2CapturePlane *plane = NULL;
    Nexus_V1_Vdp2Nbg1CapturePlaneReceipt receipt;
    uint8_t saved_scrctl[2], saved_bgon[2];
    static const uint16_t unsupported_scrctl_flags[] = {
        0x0100U, 0x0200U, 0x0400U, 0x0800U
    };
    unsigned int i;
    int ok = 0;

    if (!vram_path && !cram_path && !registers_path) return 1;
    if (source_version && strcmp(source_version, "current") != 0 &&
        strcmp(source_version, "previous") != 0)
        goto cleanup;
    vram = read_exact_bytes(vram_path, NEXUS_V1_SATURN_VDP2_VRAM_BYTES);
    cram = read_exact_bytes(cram_path, NEXUS_V1_SATURN_VDP2_CRAM_BYTES);
    registers = read_exact_bytes(registers_path, 512U);
    plane = (Nexus_V1_Vdp2CapturePlane *)malloc(sizeof(*plane));
    if (!vram || !cram || !registers || !plane ||
        !bytes_have_sha256(vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
            previous_source ?
                "2b6fe0392b1ff23c0c55f08423d179a74d7f481990e37aadd4e6bfd657d9cf45" :
                "7367347e6adcb72ac09c946d03a15e1486e12f32593cee7bf3992e58da3b3d9f") ||
        !bytes_have_sha256(cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES,
            "db282593790dec4a2bf8f76293c0458a1a140adc3351650bd56a417f0359e0de") ||
        !bytes_have_sha256(registers, 512U,
            "774fa7f2e815b14770b83feb83e8c15406041a931e65ed465b1062944a811dd1"))
        goto cleanup;
    if (!nexus_v1_vdp2_capture_decode_ymir_nbg1_tilemap_plane(
            plane, vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
            cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES,
            registers, 512U, NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG,
            1, &receipt) || !receipt.valid || !receipt.capture_only ||
        receipt.renderer_permitted || !receipt.registers_verified ||
        !receipt.original_ymir_capture_verified || !receipt.nbg1_enabled ||
        !receipt.nbg1_tilemap_mode || !receipt.pnd_size_two_words ||
        receipt.colour_code_256 || receipt.bits_per_pixel != 4 ||
        receipt.name_table_vram_offset != 0x5c000 ||
        receipt.map_page_columns != 64 || receipt.map_page_rows != 64 ||
        receipt.visible_columns != 40 || receipt.visible_rows != 28 ||
        receipt.tiles_decoded != 1120 ||
        (!previous_source &&
         (receipt.written_pixels != 71680 || receipt.transparent_pixels != 0 ||
          !capture_plane_have_sha256(plane,
              "a7d55feabe7ec09beb568808cb7674274f04b7e90be3758f8d91ed8aad2a0dea"))) ||
        !write_capture_plane(output_path, plane))
        goto cleanup;
    memcpy(saved_scrctl, registers + 0x9aU, sizeof(saved_scrctl));
    for (i = 0U; i < sizeof(unsupported_scrctl_flags) /
                        sizeof(unsupported_scrctl_flags[0]); ++i) {
        uint16_t original_scrctl =
            (uint16_t)(((uint16_t)saved_scrctl[0] << 8U) | saved_scrctl[1]);
        be16(registers + 0x9aU,
            (uint16_t)(original_scrctl | unsupported_scrctl_flags[i]));
        if (nexus_v1_vdp2_capture_decode_ymir_nbg1_tilemap_plane(
                plane, vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
                cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES,
                registers, 512U, NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG,
                1, &receipt)) goto cleanup;
    }
    memcpy(registers + 0x9aU, saved_scrctl, sizeof(saved_scrctl));
    memcpy(saved_bgon, registers + 0x20U, sizeof(saved_bgon));
    be16(registers + 0x20U,
        ((unsigned int)registers[0x20U] << 8U |
         registers[0x21U]) | 0x0030U);
    if (nexus_v1_vdp2_capture_decode_ymir_nbg1_tilemap_plane(
            plane, vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
            cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES,
            registers, 512U, NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG,
            1, &receipt)) goto cleanup;
    memcpy(registers + 0x20U, saved_bgon, sizeof(saved_bgon));
    ok = 1;
cleanup:
    free(plane);
    free(registers);
    free(cram);
    free(vram);
    return ok;
}

static int read_mapd_nbg0_scroll_rows(
    const char *path, Nexus_V1_Vdp2Nbg0MapdRowState *rows)
{
    FILE *input;
    char line[1024];
    uint8_t seen[NEXUS_V1_VDP2_NBG2_CAPTURE_HEIGHT] = {0};
    unsigned int y;
    input = fopen(path, "r");
    if (!input || !fgets(line, sizeof(line), input)) {
        if (input) fclose(input);
        return 0;
    }
    while (fgets(line, sizeof(line), input)) {
        unsigned int frame, serial, ordinal, row, field;
        int32_t scroll_h, scroll_v, inc_h, inc_v, frac_x, frac_y;
        int parsed = sscanf(line,
            "%u,%u,%u,%u,%u,%" SCNd32 ",%" SCNd32 ",%" SCNd32
            ",%" SCNd32 ",%" SCNd32 ",%" SCNd32,
            &frame, &serial, &ordinal, &row, &field, &scroll_h, &scroll_v,
            &inc_h, &inc_v, &frac_x, &frac_y);
        (void)ordinal;
        (void)field;
        if (parsed != 11) {
            fclose(input);
            return 0;
        }
        if (frame != 891U || serial != 1280U) continue;
        if (row >= NEXUS_V1_VDP2_NBG2_CAPTURE_HEIGHT || seen[row]) {
            fclose(input);
            return 0;
        }
        seen[row] = 1U;
        rows[row].scroll_h_11_8 = scroll_h;
        rows[row].scroll_v_11_8 = scroll_v;
        rows[row].scroll_inc_h_11_8 = inc_h;
        rows[row].scroll_inc_v_11_8 = inc_v;
        rows[row].fractional_scroll_x_11_8 = frac_x;
        rows[row].fractional_scroll_y_11_8 = frac_y;
    }
    fclose(input);
    for (y = 0U; y < NEXUS_V1_VDP2_NBG2_CAPTURE_HEIGHT; ++y)
        if (!seen[y]) return 0;
    return 1;
}

static int run_external_ymir_mapd_nbg0_pass(void)
{
    const char *vram_path = getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG0_VRAM");
    const char *cram_path = getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG0_CRAM");
    const char *registers_path = getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG0_REGS");
    const char *render_state_path = getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG0_RENDER_STATE");
    const char *layers_path = getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG0_LAYERS");
    const char *wrap_only = getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG0_WRAP_ONLY");
    const char *output_path = getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG0_OUT");
    uint8_t *vram = NULL, *cram = NULL, *registers = NULL;
    uint8_t *render_state = NULL, *layers = NULL;
    size_t render_state_size = 0U, layers_size = 0U, offset;
    Nexus_V1_Vdp2Nbg0MapdRowState row_state[NEXUS_V1_VDP2_NBG2_CAPTURE_HEIGHT];
    uint8_t layer_rows_seen[NEXUS_V1_VDP2_NBG2_CAPTURE_HEIGHT] = {0};
    Nexus_V1_Vdp2CapturePlane *plane = NULL;
    Nexus_V1_Vdp2Nbg0CapturePlaneReceipt receipt;
    Nexus_V1_Vdp2Nbg0MapdRowState saved_row;
    size_t active_pixels = 0U, transparent_pixels = 0U;
    unsigned int rows_seen = 0U;
    const char *failure = "input files";
    int ok = 0;

    if (!vram_path && !cram_path && !registers_path && !render_state_path &&
        !layers_path) return 1;
    vram = read_exact_bytes(vram_path, NEXUS_V1_SATURN_VDP2_VRAM_BYTES);
    cram = read_exact_bytes(cram_path, NEXUS_V1_SATURN_VDP2_CRAM_BYTES);
    registers = read_exact_bytes(registers_path, 512U);
    render_state = read_all_bytes(render_state_path, &render_state_size);
    if (layers_path) layers = read_all_bytes(layers_path, &layers_size);
    plane = (Nexus_V1_Vdp2CapturePlane *)malloc(sizeof(*plane));
    if ((!layers_path && (!wrap_only || strcmp(wrap_only, "1") != 0)) ||
        !vram || !cram || !registers || !render_state ||
        (layers_path && !layers) || !plane)
        goto cleanup;
    failure = "authenticated input hashes";
    if (!bytes_have_sha256(vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
            "7367347e6adcb72ac09c946d03a15e1486e12f32593cee7bf3992e58da3b3d9f") ||
        !bytes_have_sha256(cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES,
            "db282593790dec4a2bf8f76293c0458a1a140adc3351650bd56a417f0359e0de") ||
        !bytes_have_sha256(registers, 512U,
            "774fa7f2e815b14770b83feb83e8c15406041a931e65ed465b1062944a811dd1") ||
        !bytes_have_sha256(render_state, render_state_size,
            "2dd3b31b0d0ab7bbf6df8e392094063e1ef97b2cbadccd2a575d3b69050de878") ||
        (layers && !bytes_have_sha256(layers, layers_size,
            "086d660dce00d0df4f38a33fe1591043676d0e72482cd0e867540d215a494526")))
        goto cleanup;
    failure = "Ymir row-state parse";
    if ((layers && (layers_size < 8U || memcmp(layers, "YMLYR001", 8U) != 0)) ||
        !read_mapd_nbg0_scroll_rows(render_state_path, row_state))
        goto cleanup;
    failure = "capture-only NBG0 decoder";
    if (!nexus_v1_vdp2_capture_decode_ymir_mapd_nbg0_bitmap_plane(
            plane, vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
            cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES,
            registers, 512U, NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG,
            row_state, NEXUS_V1_VDP2_NBG2_CAPTURE_HEIGHT, 1, &receipt) ||
        !receipt.valid || !receipt.capture_only || receipt.renderer_permitted ||
        !receipt.registers_verified || !receipt.original_ymir_capture_verified ||
        !receipt.nbg0_bitmap_mode || !receipt.colour_code_256 ||
        receipt.bitmap_vram_offset != 0 || receipt.written_pixels != 20302 ||
        receipt.transparent_pixels != 51378)
        goto cleanup;

    /* Probe the 256-line bitmap wrap using the authentic row's pixel data.
     * Moving the sampled coordinate by one bitmap height must preserve it. */
    {
        uint8_t expected_indices[NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH];
        uint32_t expected_rgba[NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH];
        memcpy(expected_indices, plane->index_buffer, sizeof(expected_indices));
        memcpy(expected_rgba, plane->rgba_buffer, sizeof(expected_rgba));
        saved_row = row_state[0];
        if (row_state[0].fractional_scroll_y_11_8 > 0x2ffff)
            goto cleanup;
        row_state[0].fractional_scroll_y_11_8 += 0x10000;
        if (!nexus_v1_vdp2_capture_decode_ymir_mapd_nbg0_bitmap_plane(
                plane, vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
                cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES,
                registers, 512U, NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG,
                row_state, NEXUS_V1_VDP2_NBG2_CAPTURE_HEIGHT, 1, &receipt) ||
            memcmp(expected_indices, plane->index_buffer, sizeof(expected_indices)) ||
            memcmp(expected_rgba, plane->rgba_buffer, sizeof(expected_rgba)))
            goto cleanup;
        row_state[0] = saved_row;
        if (!nexus_v1_vdp2_capture_decode_ymir_mapd_nbg0_bitmap_plane(
                plane, vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
                cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES,
                registers, 512U, NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG,
                row_state, NEXUS_V1_VDP2_NBG2_CAPTURE_HEIGHT, 1, &receipt))
            goto cleanup;
    }

    /* The real Ymir row trace stays within the VDP2 18-bit scroll and
     * 10-bit increment fields. A one-field-corrupted capture row must fail
     * closed instead of wrapping through the final bitmap coordinate mask. */
    saved_row = row_state[0];
    row_state[0].fractional_scroll_x_11_8 = 0x40000;
    if (nexus_v1_vdp2_capture_decode_ymir_mapd_nbg0_bitmap_plane(
            plane, vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
            cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES,
            registers, 512U, NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG,
            row_state, NEXUS_V1_VDP2_NBG2_CAPTURE_HEIGHT, 1, &receipt))
        goto cleanup;
    row_state[0] = saved_row;
    row_state[0].scroll_inc_v_11_8 = 0x400;
    if (nexus_v1_vdp2_capture_decode_ymir_mapd_nbg0_bitmap_plane(
            plane, vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
            cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES,
            registers, 512U, NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG,
            row_state, NEXUS_V1_VDP2_NBG2_CAPTURE_HEIGHT, 1, &receipt))
        goto cleanup;
    row_state[0] = saved_row;

    if (!layers) {
        printf("PASS: authentic MAPD NBG0 bitmap wrap probe; layer comparison not requested\n");
        ok = 1;
        goto cleanup;
    }
    failure = "Ymir candidate-layer comparison";
    offset = 8U;
    while (offset + 28U <= layers_size) {
        uint64_t frame = read_le64_local(layers + offset);
        uint64_t serial = read_le64_local(layers + offset + 8U);
        unsigned int row = (unsigned int)layers[offset + 20U] |
            ((unsigned int)layers[offset + 21U] << 8U) |
            ((unsigned int)layers[offset + 22U] << 16U) |
            ((unsigned int)layers[offset + 23U] << 24U);
        unsigned int layer = layers[offset + 25U];
        unsigned int width = (unsigned int)layers[offset + 26U] |
            ((unsigned int)layers[offset + 27U] << 8U);
        size_t record_offset = offset + 28U;
        size_t record_size = 28U + (size_t)width * 6U;
        unsigned int x;
        if (record_size > layers_size - offset || width != 320U ||
            layer >= 7U || row >= 224U) goto cleanup;
        if (frame == 891U && serial == 1280U && layer == 2U) {
            const uint8_t *priorities = layers + record_offset + width * 4U;
            const uint8_t *special = priorities + width;
            if (layer_rows_seen[row]) goto cleanup;
            layer_rows_seen[row] = 1U;
            for (x = 0U; x < width; ++x) {
                size_t pixel = (size_t)row * width + x;
                uint32_t ymir_color = read_le32_local(
                    layers + record_offset + (size_t)x * 4U);
                uint32_t rgba = plane->rgba_buffer[pixel];
                if (plane->index_buffer[pixel] == 0U) {
                    if (priorities[x] != 0U || special[x] != 0U)
                        goto cleanup;
                    ++transparent_pixels;
                } else {
                    if (priorities[x] != 4U || special[x] != 1U ||
                        (uint8_t)(rgba >> 16U) != (uint8_t)ymir_color ||
                        (uint8_t)(rgba >> 8U) != (uint8_t)(ymir_color >> 8U) ||
                        (uint8_t)rgba != (uint8_t)(ymir_color >> 16U))
                        goto cleanup;
                    ++active_pixels;
                }
            }
            ++rows_seen;
        }
        offset += record_size;
    }
    failure = "complete target-layer coverage";
    if (offset != layers_size || rows_seen != 224U || active_pixels != 20302U ||
        transparent_pixels != 51378U || !write_capture_plane(output_path, plane))
        goto cleanup;
    ok = 1;
cleanup:
    if (!ok) fprintf(stderr, "MAPD NBG0 source regression failed at %s\n", failure);
    free(plane);
    free(layers);
    free(render_state);
    free(registers);
    free(cram);
    free(vram);
    return ok;
}

static int nbg2_priority_invariant(const Nexus_V1_Vdp2CapturePlane *plane,
    const uint8_t *vram, const uint8_t *cram, uint8_t *registers)
{
    Nexus_V1_Vdp2CapturePlane *alternate = malloc(sizeof(*alternate));
    uint8_t original = registers[0xfbU];
    int same = alternate != NULL;
    for (unsigned priority = 0; same && priority < 8U; ++priority) {
        Nexus_V1_Vdp2Nbg2CapturePlaneReceipt receipt;
        registers[0xfbU] = (uint8_t)((original & 0xf8U) | priority);
        same = nexus_v1_vdp2_capture_decode_ymir_nbg2_tilemap_plane(
            alternate, vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
            cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES, registers, 512U,
            NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG, 1, &receipt) &&
            !memcmp(plane, alternate, sizeof(*plane));
    }
    registers[0xfbU] = original;
    free(alternate);
    return same;
}

static int nbg1_priority_invariant(const uint8_t *vram, const uint8_t *cram,
    uint8_t *registers)
{
    Nexus_V1_Vdp2CapturePlane *baseline = malloc(sizeof(*baseline));
    Nexus_V1_Vdp2CapturePlane *alternate = malloc(sizeof(*alternate));
    Nexus_V1_Vdp2Nbg1CapturePlaneReceipt receipt;
    uint8_t original = registers[0xf8U];
    int same = baseline && alternate && nexus_v1_vdp2_capture_decode_ymir_nbg1_tilemap_plane(
        baseline, vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
        cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES, registers, 512U,
        NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG, 1, &receipt);
    for (unsigned priority = 0; same && priority < 8U; ++priority) {
        registers[0xf8U] = (uint8_t)((original & 0xf8U) | priority);
        same = nexus_v1_vdp2_capture_decode_ymir_nbg1_tilemap_plane(
            alternate, vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
            cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES, registers, 512U,
            NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG, 1, &receipt) &&
            !memcmp(baseline, alternate, sizeof(*baseline));
    }
    registers[0xf8U] = original;
    free(alternate);
    free(baseline);
    return same;
}

static int run_external_ymir_capture_planes(void)
{
    const char *vram_path = getenv("FIRESTAFF_NEXUS_YMIR_NBG2_VRAM");
    const char *cram_path = getenv("FIRESTAFF_NEXUS_YMIR_NBG2_CRAM");
    const char *registers_path = getenv("FIRESTAFF_NEXUS_YMIR_NBG2_REGS");
    const char *output_path = getenv("FIRESTAFF_NEXUS_YMIR_NBG2_CAPTURE_OUT");
    const char *nbg0_output_path = getenv("FIRESTAFF_NEXUS_YMIR_NBG0_CAPTURE_OUT");
    const char *nbg1_output_path = getenv("FIRESTAFF_NEXUS_YMIR_NBG1_CAPTURE_OUT");
    uint8_t *vram = NULL;
    uint8_t *cram = NULL;
    uint8_t *registers = NULL;
    Nexus_V1_Vdp2CapturePlane *plane = NULL;
    Nexus_V1_Vdp2Nbg2CapturePlaneReceipt receipt;
    Nexus_V1_Vdp2Nbg0CapturePlaneReceipt nbg0_receipt;
    Nexus_V1_Vdp2Nbg1CapturePlaneReceipt nbg1_receipt;
    size_t pixel;
    int checked_nbg2_colour = 0;
    int ok = 0;

    if (!vram_path && !cram_path && !registers_path) return 1;
    vram = read_exact_bytes(vram_path, NEXUS_V1_SATURN_VDP2_VRAM_BYTES);
    cram = read_exact_bytes(cram_path, NEXUS_V1_SATURN_VDP2_CRAM_BYTES);
    registers = read_exact_bytes(registers_path, 512U);
    plane = (Nexus_V1_Vdp2CapturePlane *)malloc(sizeof(*plane));
    /* Frame 300 provides an independent authenticated priority probe. */
    if (vram && cram && registers && plane &&
        bytes_have_sha256(vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
            "6a5660371b4814156efdb6d62f80b884b2515b1014b075366666aa1d071dd711") &&
        bytes_have_sha256(cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES,
            "faf2c8f3adbd4d89a562e28b744f772683cbbc822e0413e2088298a51a35f85a") &&
        bytes_have_sha256(registers, 512U,
            "e26d0632deaad24ae9672eff670536749cf86ae34fdf39b7ad8e06999ee9d607")) {
        ok = nexus_v1_vdp2_capture_decode_ymir_nbg2_tilemap_plane(
            plane, vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
            cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES, registers, 512U,
            NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG, 1, &receipt) &&
            receipt.written_pixels > 0 && nbg2_priority_invariant(plane, vram, cram, registers) &&
            nbg1_priority_invariant(vram, cram, registers);
        goto cleanup;
    }
    if (!vram || !cram || !registers || !plane ||
        !bytes_have_sha256(vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
            "148eebc95b80465a278b7f6d9c1025ee378ec6d288563de3e52ba8af986d94cc") ||
        !bytes_have_sha256(cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES,
            "f97f5ebf7bcfab263514895097ec40e6c5dca6dd91fe878f1691e9f204d8515d") ||
        !bytes_have_sha256(registers, 512U,
            "308b3c23bb1db102d3833801a836f0141540fe0870069abb37d2041e57f9b555")) {
        goto cleanup;
    }
    if (!nexus_v1_vdp2_capture_decode_ymir_nbg2_tilemap_plane(
            plane, vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
            cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES,
            registers, 512U, NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG,
            1, &receipt) || !receipt.valid || !receipt.capture_only ||
        receipt.renderer_permitted || !receipt.registers_verified ||
        !receipt.original_ymir_capture_verified || !receipt.nbg2_tilemap_mode ||
        !receipt.pnd_size_two_words || !receipt.colour_code_256 ||
        receipt.name_table_vram_offset != 0x60000 ||
        receipt.map_page_columns != 64 || receipt.map_page_rows != 64 ||
        receipt.visible_columns != 40 || receipt.visible_rows != 28 ||
        receipt.tiles_decoded != 1120 || receipt.written_pixels != 11232 ||
        receipt.transparent_pixels != 60448) goto cleanup;
    for (pixel = 0U; pixel < NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH *
                            NEXUS_V1_VDP2_NBG2_CAPTURE_HEIGHT; ++pixel) {
        if ((plane->index_buffer[pixel] == 0U) !=
            (plane->rgba_buffer[pixel] == 0U)) goto cleanup;
        if (!checked_nbg2_colour && plane->index_buffer[pixel] != 0U) {
            unsigned int x = (unsigned int)(pixel %
                NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH);
            unsigned int y = (unsigned int)(pixel /
                NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH);
            size_t map_entry = 0x60000U +
                ((size_t)(y >> 3U) * 64U + (x >> 3U)) * 4U;
            uint16_t attr = (uint16_t)(((uint16_t)vram[map_entry] << 8U) |
                vram[map_entry + 1U]);
            uint16_t charno = (uint16_t)(((uint16_t)vram[map_entry + 2U] << 8U) |
                vram[map_entry + 3U]);
            unsigned int px = x & 7U, py = y & 7U;
            size_t char_base = ((size_t)(charno & 0x7fffU) << 5U) & 0x7ffffU;
            size_t source;
            unsigned int ramctl = ((unsigned int)registers[0xfcU] << 8U) |
                registers[0xfdU];
            unsigned int cram_index;
            uint16_t color;
            if ((attr & 0x4000U) != 0U) px = 7U - px;
            if ((attr & 0x8000U) != 0U) py = 7U - py;
            source = (char_base + py * 8U + px) & 0x7ffffU;
            cram_index = (((unsigned int)(attr & 0x70U) << 4U) +
                vram[source]) & ((ramctl >> 12U) == 0U ? 0x3ffU : 0x7ffU);
            color = (uint16_t)(((uint16_t)cram[cram_index * 2U] << 8U) |
                cram[cram_index * 2U + 1U]);
            if (vram[source] != plane->index_buffer[pixel] ||
                plane->rgba_buffer[pixel] != expected_ymir_rgb555(color))
                goto cleanup;
            checked_nbg2_colour = 1;
        }
    }
    if (!checked_nbg2_colour) goto cleanup;
    /* A layer's decoded pixels do not depend on its composition priority. */
    if (!nbg2_priority_invariant(plane, vram, cram, registers)) goto cleanup;
    if (!write_capture_plane(output_path, plane)) goto cleanup;
    if (!nexus_v1_vdp2_capture_decode_ymir_nbg0_bitmap_plane(
            plane, vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
            cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES,
            registers, 512U, NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG,
            1, &nbg0_receipt) || !nbg0_receipt.valid ||
        !nbg0_receipt.capture_only || nbg0_receipt.renderer_permitted ||
        !nbg0_receipt.registers_verified ||
        !nbg0_receipt.original_ymir_capture_verified ||
        !nbg0_receipt.nbg0_bitmap_mode || !nbg0_receipt.colour_code_256 ||
        nbg0_receipt.bitmap_vram_offset != 0 ||
        nbg0_receipt.written_pixels != 3968 ||
        nbg0_receipt.transparent_pixels != 67712) goto cleanup;
    for (pixel = 0U; pixel < NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH *
                            NEXUS_V1_VDP2_NBG2_CAPTURE_HEIGHT; ++pixel) {
        if ((plane->index_buffer[pixel] == 0U) !=
            (plane->rgba_buffer[pixel] == 0U)) goto cleanup;
    }
    if (!write_capture_plane(nbg0_output_path, plane)) goto cleanup;
    if (!nexus_v1_vdp2_capture_decode_ymir_nbg1_tilemap_plane(
            plane, vram, NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
            cram, NEXUS_V1_SATURN_VDP2_CRAM_BYTES,
            registers, 512U, NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG,
            1, &nbg1_receipt) || !nbg1_receipt.valid ||
        !nbg1_receipt.capture_only || nbg1_receipt.renderer_permitted ||
        !nbg1_receipt.registers_verified ||
        !nbg1_receipt.original_ymir_capture_verified ||
        !nbg1_receipt.nbg1_tilemap_mode || !nbg1_receipt.pnd_size_two_words ||
        !nbg1_receipt.colour_code_256 ||
        nbg1_receipt.name_table_vram_offset != 0x5c000 ||
        nbg1_receipt.map_page_columns != 64 || nbg1_receipt.map_page_rows != 64 ||
        nbg1_receipt.visible_columns != 40 || nbg1_receipt.visible_rows != 28 ||
        nbg1_receipt.tiles_decoded != 1120 || nbg1_receipt.written_pixels != 148 ||
        nbg1_receipt.transparent_pixels != 71532) goto cleanup;
    if (!write_capture_plane(nbg1_output_path, plane)) goto cleanup;
    ok = 1;
cleanup:
    free(plane);
    free(registers);
    free(cram);
    free(vram);
    return ok;
}

static int run_external_tilemap_capture(void)
{
    const char *path = getenv("FIRESTAFF_NEXUS_RUNTIME_CAPTURE");
    const char *frame_text = getenv("FIRESTAFF_NEXUS_RUNTIME_CAPTURE_FRAME");
    FILE *file;
    long file_size;
    uint8_t *capture;
    Nexus_Framebuffer framebuffer;
    Nexus_V1_SaturnRuntimeCaptureFrameReceipt frame;
    Nexus_V1_SaturnVdp2RegisterReceipt registers;
    Nexus_V1_Vdp2TilemapCaptureReceipt receipt;
    unsigned int frame_index;
    int ok;

    if (!path || !*path || !frame_text || !*frame_text) return 1;
    frame_index = (unsigned int)strtoul(frame_text, NULL, 0);
    file = fopen(path, "rb");
    if (!file || fseek(file, 0, SEEK_END) != 0 ||
        (file_size = ftell(file)) <= 0 || fseek(file, 0, SEEK_SET) != 0) {
        if (file) fclose(file);
        return 0;
    }
    capture = (uint8_t *)malloc((size_t)file_size);
    if (!capture || fread(capture, 1U, (size_t)file_size, file) !=
            (size_t)file_size) {
        free(capture);
        fclose(file);
        return 0;
    }
    fclose(file);
    if (!nexus_v1_saturn_runtime_capture_frame(
            capture, (size_t)file_size, frame_index, &frame) ||
        !frame.valid) {
        free(capture);
        return 0;
    }
    {
        Nexus_V1_Vdp2TilemapCaptureInput bounds_input;
        memset(&bounds_input, 0, sizeof(bounds_input));
        bounds_input.capture_name_table = frame.vdp2_vram;
        bounds_input.capture_name_table_size = 4;
        bounds_input.capture_character_generator = frame.vdp2_vram;
        bounds_input.capture_character_generator_size = 64;
        bounds_input.capture_cram = frame.vdp2_cram;
        bounds_input.capture_cram_size = (int)frame.vdp2_cram_size;
        bounds_input.vdp2_registers = frame.vdp2_registers;
        bounds_input.vdp2_registers_size = (int)frame.vdp2_register_size;
        bounds_input.register_byte_order = frame.vdp2_word_order;
        bounds_input.source_name_table = frame.vdp2_vram;
        bounds_input.source_name_table_size = 4;
        bounds_input.source_character_generator = frame.vdp2_vram;
        bounds_input.source_character_generator_size = 64;
        bounds_input.source_cram = frame.vdp2_cram;
        bounds_input.source_cram_size = (int)frame.vdp2_cram_size;
        bounds_input.map_columns = 1;
        bounds_input.map_rows = 1;
        bounds_input.destination_x = INT_MAX;
        if (nexus_v1_vdp2_capture_composite_nbg1_tilemap(
                &framebuffer, &bounds_input, &receipt) || receipt.valid ||
            receipt.renderer_permitted) {
            free(capture);
            return 0;
        }
        bounds_input.destination_x = 0;
        bounds_input.destination_y = INT_MAX;
        if (nexus_v1_vdp2_capture_composite_nbg1_tilemap(
                &framebuffer, &bounds_input, &receipt) || receipt.valid ||
            receipt.renderer_permitted) {
            free(capture);
            return 0;
        }
    }
    nexus_fb_init(&framebuffer);
    nexus_fb_clear(&framebuffer);
    if (nexus_v1_vdp2_capture_decode_runtime_frame_nbg1_tilemap(
            &framebuffer, capture, (size_t)file_size, frame_index,
            INT_MAX, 0, 1, 1, 0, 0, &frame, &registers, &receipt) ||
        nexus_v1_vdp2_capture_decode_runtime_frame_nbg1_tilemap(
            &framebuffer, capture, (size_t)file_size, frame_index,
            0, INT_MAX, 1, 1, 0, 0, &frame, &registers, &receipt) ||
        nexus_v1_vdp2_capture_decode_runtime_frame_nbg1_tilemap(
            &framebuffer, capture, (size_t)file_size, frame_index,
            0, 0, 1, 1, INT_MAX, 0, &frame, &registers, &receipt) ||
        nexus_v1_vdp2_capture_decode_runtime_frame_nbg1_tilemap(
            &framebuffer, capture, (size_t)file_size, frame_index,
            0, 0, 1, 1, 0, INT_MAX, &frame, &registers, &receipt)) {
        free(capture);
        return 0;
    }
    memset(&frame, 0, sizeof(frame));
    memset(&registers, 0, sizeof(registers));
    memset(&receipt, 0, sizeof(receipt));
    ok = nexus_v1_vdp2_capture_decode_runtime_frame_nbg1_tilemap(
        &framebuffer, capture, (size_t)file_size, frame_index,
        0, 0, 64, 64, 0, 0, &frame, &registers, &receipt) &&
        frame.valid && registers.valid && registers.nbg1_enabled &&
        !registers.nbg1_bitmap_mode && receipt.valid && receipt.capture_only &&
        !receipt.renderer_permitted && receipt.original_saturn_capture_verified &&
        receipt.tiles_decoded == 64;
    if (!ok) {
        fprintf(stderr,
            "NBG1 capture decode rejected: frame=%u frame_valid=%d "
            "registers_valid=%d enabled=%d bitmap=%d bpp=%d "
            "receipt_valid=%d capture_only=%d renderer=%d tiles=%d "
            "transparent=%d written=%d\n",
            frame_index, frame.valid, registers.valid, registers.nbg1_enabled,
            registers.nbg1_bitmap_mode, registers.nbg1_colour_code,
            receipt.valid, receipt.capture_only, receipt.renderer_permitted,
            receipt.tiles_decoded, receipt.transparent_pixels,
            receipt.written_pixels);
    }
    free(capture);
    return ok;
}

/* Controlled VRAM probe for the one-word auxiliary-mode address rule.
 * The expected character addresses follow Mednafen TileFetcher::Fetch.
 * This probe verifies address decoding, and supplies no game graphics. */
static int test_nbg1_auxiliary_character_address(void)
{
    uint8_t *vram = calloc(1, NEXUS_V1_SATURN_VDP2_VRAM_BYTES);
    uint8_t *cram = calloc(1, NEXUS_V1_SATURN_VDP2_CRAM_BYTES);
    Nexus_V1_Vdp2CapturePlane *plane = malloc(sizeof(*plane));
    uint8_t registers[512] = {0};
    Nexus_V1_Vdp2Nbg1CapturePlaneReceipt receipt;
    Nexus_V1_Vdp2SceneInput input;
    int ok = 0;
    if (!vram || !cram || !plane) goto done;
    be16(registers + 0x00, 0x8000);
    be16(registers + 0x20, 2);
    be16(registers + 0x88, 1);
    be16(registers + 0x8c, 1);
    input = (Nexus_V1_Vdp2SceneInput){NULL, vram, cram, registers,
        NEXUS_V1_SATURN_VDP2_VRAM_BYTES, NEXUS_V1_SATURN_VDP2_CRAM_BYTES, sizeof(registers), 1};
    be16(vram, 1);
    /* With supplement 7, auxiliary mode ignores bits 0..1. */
    vram[0x20020] = 0x10;
    vram[0x38020] = 0x20;
    be16(registers + 0x32, 0xc007);
    if (!nexus_v1_vdp2_scene_decode_nbg1(plane, &input, &receipt) ||
        plane->index_buffer[0] != 1) { fprintf(stderr, "aux first index %u valid %d\n", plane->index_buffer[0], receipt.valid); goto done; }
    /* Normal mode retains all five supplement bits. */
    be16(registers + 0x32, 0x8007);
    if (!nexus_v1_vdp2_scene_decode_nbg1(plane, &input, &receipt) ||
        plane->index_buffer[0] != 2) { fprintf(stderr, "aux second index %u valid %d\n", plane->index_buffer[0], receipt.valid); goto done; }
    ok = 1;
done:
    free(plane);
    free(cram);
    free(vram);
    return ok;
}

int main(void)
{
    const size_t prefix = sizeof(NEXUS_V1_SATURN_RUNTIME_CAPTURE_MAGIC) - 1U;
    const size_t vdp1_marker = sizeof(NEXUS_V1_SATURN_VDP1_RAW_MAGIC_V1) - 1U;
    const size_t vdp2_marker = sizeof(NEXUS_V1_SATURN_VDP2_RAW_MAGIC) - 1U;
    const size_t blob_size = prefix + sizeof("frame=0\n") - 1U + vdp1_marker +
        NEXUS_V1_SATURN_VDP1_PAYLOAD_BYTES + vdp2_marker +
        NEXUS_V1_SATURN_VDP2_PAYLOAD_BYTES;
    uint8_t *blob = (uint8_t *)calloc(1U, blob_size);
    uint8_t *legacy_blob = NULL;
    uint8_t source_name[4] = {0, 0, 0, 0};
    uint8_t source_character[64];
    uint8_t source_cram[NEXUS_V1_SATURN_VDP2_CRAM_BYTES];
    Nexus_V1_Vdp2RuntimeTilemapBinding binding;
    Nexus_V1_Vdp2TilemapCaptureReceipt receipt;
    Nexus_V1_SaturnVdp2RegisterReceipt registers;
    Nexus_Framebuffer framebuffer;
    size_t offset = 0U;
    size_t vdp2_marker_offset;
    uint8_t *vdp2_payload;
    uint8_t *vdp2_vram;
    uint8_t *vdp2_regs;
    int i;

    if (!blob) return 1;
    if (!test_nbg1_auxiliary_character_address()) {
        fprintf(stderr, "FAIL: NBG1 auxiliary character address\n");
        free(blob);
        return 1;
    }
    memcpy(blob + offset, NEXUS_V1_SATURN_RUNTIME_CAPTURE_MAGIC, prefix);
    offset += prefix;
    memcpy(blob + offset, "frame=0\n", sizeof("frame=0\n") - 1U);
    offset += sizeof("frame=0\n") - 1U;
    memcpy(blob + offset, NEXUS_V1_SATURN_VDP1_RAW_MAGIC_V1, vdp1_marker);
    offset += vdp1_marker + NEXUS_V1_SATURN_VDP1_PAYLOAD_BYTES;
    vdp2_marker_offset = offset;
    memcpy(blob + offset, NEXUS_V1_SATURN_VDP2_RAW_MAGIC, vdp2_marker);
    offset += vdp2_marker;
    vdp2_payload = blob + offset;
    vdp2_regs = vdp2_payload;
    vdp2_vram = vdp2_payload + NEXUS_V1_SATURN_VDP2_REG_BYTES;
    le16(vdp2_regs + 0x00, 0x8020U);
    le16(vdp2_regs + 0x20, 0x0002U);
    le16(vdp2_regs + 0x28, 0x1000U);
    le16(vdp2_regs + 0xe4, 0x0000U);
    le16(vdp2_vram + 0, 0U);
    le16(vdp2_vram + 2, 0U);
    for (i = 0; i < 64; ++i) {
        source_character[i] = 0x11U;
        vdp2_vram[0x100 + i] = 0x11U;
    }
    le16(vdp2_vram + 0, 0U);
    memcpy(source_cram,
           vdp2_vram + NEXUS_V1_SATURN_VDP2_VRAM_BYTES,
           sizeof(source_cram));
    memset(&binding, 0, sizeof(binding));
    binding.capture_name_table_offset = 0U;
    binding.capture_character_generator_offset = 0x100U;
    binding.capture_character_generator_size = sizeof(source_character);
    binding.source_name_table = source_name;
    binding.source_name_table_size = sizeof(source_name);
    binding.source_character_generator = source_character;
    binding.source_character_generator_size = sizeof(source_character);
    binding.source_cram = source_cram;
    binding.source_cram_size = sizeof(source_cram);
    binding.map_columns = 1;
    binding.map_rows = 1;
    binding.destination_x = 20;
    binding.destination_y = 30;
    binding.source_hash_verified = 1;
    binding.transparent_index_zero_verified = 1;
    nexus_fb_init(&framebuffer);
    nexus_fb_clear(&framebuffer);
    if (!nexus_v1_vdp2_capture_replay_runtime_frame_nbg1_tilemap(
            &framebuffer, blob, blob_size, 0U, &binding, &receipt) ||
        !receipt.valid || receipt.layer_registers_verified != 1 ||
        receipt.tiles_decoded != 1 || framebuffer.color_buffer[
            30 * NEXUS_FB_W + 20] != 0x11U) {
        fprintf(stderr, "FAIL: raw Saturn VDP2 tilemap replay\n");
        free(blob);
        return 1;
    }
    /* The same frame must also be decodable as a raw capture-only consumer;
     * this path intentionally does not grant source or host-composition
     * admission. */
    /* VDP2 character numbers advance in 32-byte units, including at 8bpp. */
    le16(vdp2_vram + 2, 8U);
    le16(vdp2_regs + 0x3c, 0U);
    le16(vdp2_regs + 0x44, 0U);
    le16(vdp2_regs + 0x46, 0U);
    nexus_fb_clear(&framebuffer);
    if (!nexus_v1_vdp2_capture_decode_runtime_frame_nbg1_tilemap(
            &framebuffer, blob, blob_size, 0U, 0, 0, 1, 1, 25, 35,
            NULL, NULL, &receipt) || !receipt.valid || !receipt.capture_only ||
        receipt.renderer_permitted || framebuffer.color_buffer[
            35 * NEXUS_FB_W + 25] != 0x11U) {
        fprintf(stderr, "FAIL: raw Saturn VDP2 tilemap capture decode\n");
        free(blob);
        return 1;
    }
    /* NBG1 SCXIN1 (0x80) and SCYIN1 (0x84) offset the name-table lookup.
     * Put the only visible character at map cell (1,1) and require an 8x8
     * source scroll to select it. */
    le16(vdp2_vram + 2, 0U);
    le16(vdp2_vram + (65U * 4U), 0U);
    le16(vdp2_vram + (65U * 4U) + 2U, 8U);
    le16(vdp2_regs + 0x80U, 8U);
    le16(vdp2_regs + 0x84U, 8U);
    nexus_fb_clear(&framebuffer);
    memset(&registers, 0, sizeof(registers));
    memset(&receipt, 0, sizeof(receipt));
    if (!nexus_v1_vdp2_capture_decode_runtime_frame_nbg1_tilemap(
            &framebuffer, blob, blob_size, 0U, 0, 0, 1, 1, 27, 37,
            NULL, &registers, &receipt) || !receipt.valid ||
        registers.nbg1_scroll_x != 8U || registers.nbg1_scroll_y != 8U ||
        framebuffer.color_buffer[37 * NEXUS_FB_W + 27] != 0x11U) {
        fprintf(stderr, "FAIL: NBG1 scroll is not applied to tile fetch\n");
        free(blob);
        return 1;
    }
    le16(vdp2_regs + 0x80U, 0U);
    le16(vdp2_regs + 0x84U, 0U);
    /* The upstream Mednafen candidate serializes every Saturn word in
     * big-endian bus order. Exercise the same capture-only decoder with that
     * representation so the local little-endian fixture cannot mask a
     * producer-order regression. */
    be16(vdp2_regs + 0x00, 0x8020U);
    be16(vdp2_regs + 0x20, 0x0002U);
    be16(vdp2_regs + 0x28, 0x1000U);
    be16(vdp2_regs + 0xe4, 0x0000U);
    be16(vdp2_regs + 0x3c, 0x0000U);
    be16(vdp2_regs + 0x44, 0x0000U);
    be16(vdp2_regs + 0x46, 0x0000U);
    be16(vdp2_vram + 0, 0U);
    be16(vdp2_vram + 2, 8U);
    nexus_fb_clear(&framebuffer);
    memset(&registers, 0, sizeof(registers));
    memset(&receipt, 0, sizeof(receipt));
    if (!nexus_v1_vdp2_capture_decode_runtime_frame_nbg1_tilemap(
            &framebuffer, blob, blob_size, 0U, 0, 0, 1, 1, 26, 36,
            NULL, &registers, &receipt) || !receipt.valid ||
        registers.byte_order != NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG ||
        !registers.nbg1_enabled || receipt.renderer_permitted ||
        framebuffer.color_buffer[36 * NEXUS_FB_W + 26] != 0x11U) {
        fprintf(stderr, "FAIL: big-endian Mednafen VDP2 tilemap capture decode\n");
        free(blob);
        return 1;
    }
    /* Early V2 captures carried one redundant draw-buffer byte before the
     * VDP2 marker. The transport reader must retain it without shifting VDP1
     * or VDP2 regions. */
    legacy_blob = (uint8_t *)calloc(1U, blob_size + 1U);
    if (!legacy_blob) {
        free(blob);
        return 1;
    }
    memcpy(legacy_blob, blob, vdp2_marker_offset);
    legacy_blob[vdp2_marker_offset] = 1U;
    memcpy(legacy_blob + vdp2_marker_offset + 1U,
           blob + vdp2_marker_offset, blob_size - vdp2_marker_offset);
    {
        Nexus_V1_SaturnRuntimeCaptureFrameReceipt frame_receipt;
        if (!nexus_v1_saturn_runtime_capture_frame(
                legacy_blob, blob_size + 1U, 0U, &frame_receipt) ||
            !frame_receipt.valid || !frame_receipt.vdp1_draw_which ||
            *frame_receipt.vdp1_draw_which != 1U) {
            fprintf(stderr, "FAIL: legacy draw-buffer transport\n");
            free(legacy_blob);
            free(blob);
            return 1;
        }
    }
    free(legacy_blob);
    free(blob);
    if (getenv("FIRESTAFF_NEXUS_RUNTIME_CAPTURE") &&
        getenv("FIRESTAFF_NEXUS_RUNTIME_CAPTURE_FRAME") &&
        !run_external_tilemap_capture()) {
        fprintf(stderr, "FAIL: external VDP2 NBG1 tilemap capture decode\n");
        return 1;
    }
    if ((getenv("FIRESTAFF_NEXUS_YMIR_NBG2_VRAM") ||
         getenv("FIRESTAFF_NEXUS_YMIR_NBG2_CRAM") ||
         getenv("FIRESTAFF_NEXUS_YMIR_NBG2_REGS")) &&
        !run_external_ymir_capture_planes()) {
        fprintf(stderr, "FAIL: authentic Ymir NBG0/NBG2 capture decode\n");
        return 1;
    }
    if ((getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG1_VRAM") ||
         getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG1_CRAM") ||
         getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG1_REGS")) &&
        !run_external_ymir_mapd_nbg1_pass()) {
        fprintf(stderr, "FAIL: authentic Ymir MAPD NBG1 4bpp plane decode\n");
        return 1;
    }
    if ((getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG0_VRAM") ||
         getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG0_CRAM") ||
         getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG0_REGS") ||
         getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG0_RENDER_STATE") ||
         getenv("FIRESTAFF_NEXUS_YMIR_MAPD_NBG0_LAYERS")) &&
        !run_external_ymir_mapd_nbg0_pass()) {
        fprintf(stderr, "FAIL: authentic Ymir MAPD NBG0 bitmap source decode\n");
        return 1;
    }
    if ((any_environment_value_set(ymir_pass0_environment,
             sizeof(ymir_pass0_environment) /
                 sizeof(ymir_pass0_environment[0])) ||
         getenv("FIRESTAFF_NEXUS_YMIR_VDP1_FBS") ||
         getenv("FIRESTAFF_NEXUS_YMIR_FRAME397_VDP1_FBS") ||
         getenv("FIRESTAFF_NEXUS_YMIR_FRAME300_VDP1_FBS") ||
         getenv("FIRESTAFF_NEXUS_YMIR_FRAME2173_VDP1_FBS")) &&
        !run_external_ymir_priority_stack()) {
        fprintf(stderr, "FAIL: authentic Ymir VDP1/VDP2 priority composition\n");
        return 1;
    }
    puts("test_nexus_v1_vdp2_runtime_tilemap: PASS");
    return 0;
}

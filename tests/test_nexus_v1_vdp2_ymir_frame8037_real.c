#include "firestaff_x68k_media_receipt.h"
#include "nexus_v1_vdp2_capture_compositor.h"
#include "nexus_v1_vdp2_scene_compositor.h"
#include "nexus_v1_title_nbg0_source.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FRAME_WIDTH 320U
#define FRAME_HEIGHT 224U
#define FRAME_PIXELS (FRAME_WIDTH * FRAME_HEIGHT)
#define FBS_BYTES (512U * 256U * 2U)
#define VRAM_BYTES (512U * 1024U)
#define CRAM_BYTES (4U * 1024U)
#define REGISTER_BYTES 512U
#define RGBX_BYTES (FRAME_PIXELS * 4U)

/* Project the title NBG1 register profile over authentic VRAM. Move one
 * existing character into the visible map for a nontransparent sample. */
static int verify_title_nbg1(const Nexus_V1_Vdp2SceneInput *input)
{
    Nexus_V1_Vdp2SceneInput projected = *input;
    Nexus_V1_Vdp2SceneFrame *frame = malloc(sizeof(*frame));
    Nexus_V1_Vdp2CapturePlane *plane = malloc(sizeof(*plane));
    Nexus_V1_Vdp2Nbg1CapturePlaneReceipt decoded;
    Nexus_V1_Vdp2SceneReceipt composed;
    uint8_t regs[REGISTER_BYTES], *vram = malloc(VRAM_BYTES);
    size_t character = 0, visible = 0;
    int ok = 0;
    if (!frame || !plane || !vram || input->registers_size < sizeof(regs)) goto done;
    memcpy(regs, input->registers, sizeof(regs));
    memcpy(vram, input->vram, VRAM_BYTES);
    regs[0x20] = 0; regs[0x21] = 2;
    memset(regs + 0xf0, 0, 8);
    regs[0xf8] = 4; regs[0xf9] = 0;
    regs[0xfa] = regs[0xfb] = 0;
    regs[0xec] = regs[0xed] = 0;
    regs[0x110] = regs[0x111] = 0;
    /* Select a nonzero 4-bpp character from the captured title bitmap. */
    for (character = 0; character < 0x20000U; character += 32U) {
        size_t i;
        for (i = 0; i < 32U && !vram[character + i]; ++i) {}
        if (i != 32U) break;
    }
    if (character == 0x20000U) goto done;
    vram[0x5c000] = vram[0x5c001] = 0;
    vram[0x5c002] = (uint8_t)((character >> 5U) >> 8U);
    vram[0x5c003] = (uint8_t)(character >> 5U);
    projected.registers = regs;
    projected.vram = vram;
    if (!nexus_v1_vdp2_scene_decode_nbg1(plane, &projected, &decoded) ||
        !nexus_v1_vdp2_scene_compose_title_nbg1(frame, &projected, &composed) ||
        !composed.valid || composed.nbg1_pixels != (unsigned)decoded.written_pixels)
        goto done;
    for (size_t i = 0; i < FRAME_PIXELS; ++i) {
        if (!plane->index_buffer[i]) continue;
        ++visible;
        if (frame->rgba[i] != plane->rgba_buffer[i]) goto done;
    }
    if (!visible) goto done;
    regs[0xf0] = 8; /* Reserved priority bits remain unsupported. */
    frame->rgba[0] = UINT32_C(0x5a5a5a5a);
    if (nexus_v1_vdp2_scene_compose_title_nbg1(frame, &projected, &composed) ||
        frame->rgba[0] != UINT32_C(0x5a5a5a5a)) goto done;
    {
        Nexus_V1_Vdp2SceneFrame *reference = malloc(sizeof(*reference));
        if (!reference) goto done;
        regs[0x21] = 3;
        regs[0xf0] = 0;
        regs[0xf8] = regs[0xf9] = 4;
        regs[0xf1] = 2; regs[0xf3] = 3;
        regs[0xf4] = 5; regs[0xf5] = 4;
        regs[0xf6] = 7; regs[0xf7] = 6;
        regs[0x110] = 0; regs[0x111] = 0x47;
        for (unsigned i = 0; i < 3; ++i) {
            regs[0x114 + i*2] = 0xff;
            regs[0x115 + i*2] = 1;
        }
        if (!nexus_v1_vdp2_scene_compose_title_nbg1(frame, &projected, &composed) ||
            !composed.nbg0_pixels || !composed.nbg1_pixels) {
            free(reference); goto done;
        }
        memcpy(reference, frame, sizeof(*reference));
        for (unsigned i = 0; i < 3; ++i) regs[0x114 + i*2] = 1;
        if (!nexus_v1_vdp2_scene_compose_title_nbg1(frame, &projected, &composed) ||
            memcmp(reference, frame, sizeof(*reference))) {
            free(reference); goto done;
        }
        regs[0x114] = 2;
        if (nexus_v1_vdp2_scene_compose_title_nbg1(frame, &projected, &composed)) {
            free(reference); goto done;
        }
        free(reference);
    }
    ok = 1;
done:
    free(vram);
    free(plane);
    free(frame);
    return ok;
}

/* Ymir expands RGB555 by shifting each channel by three before blending. */
static uint32_t expected_sprite_over_bitmap(uint16_t sprite, uint16_t bitmap,
                                            unsigned ratio)
{
    uint32_t result = UINT32_C(0xff000000);
    unsigned channel;
    for (channel = 0; channel < 3; ++channel) {
        unsigned top = ((sprite >> (channel * 5U)) & 31U) << 3U;
        unsigned below = ((bitmap >> (channel * 5U)) & 31U) << 3U;
        result |= ((top * ratio + below * (32U - ratio)) / 32U) << (16U - channel * 8U);
    }
    return result;
}

/* Compare the title compositor's zoom sampling with the independent bitmap
 * decoder using the authenticated frame's VRAM and sprite surface. */
static int verify_title_zoom(const Nexus_V1_Vdp2SceneInput *input)
{
    Nexus_V1_Vdp2SceneInput zoom = *input, unity = *input;
    Nexus_V1_Vdp2SceneFrame *a = malloc(sizeof(*a)), *b = malloc(sizeof(*b));
    Nexus_V1_Vdp2CapturePlane *plane = malloc(sizeof(*plane));
    uint8_t *warped = malloc(VRAM_BYTES);
    uint8_t regs[REGISTER_BYTES], unity_regs[REGISTER_BYTES];
    Nexus_V1_Vdp2SceneReceipt scene_receipt;
    Nexus_V1_Vdp2Nbg0CapturePlaneReceipt plane_receipt;
    int ok = 0;
    if (!a || !b || !plane || !warped || input->registers_size < sizeof(regs))
        goto done;
    zoom.registers = regs;
    memcpy(unity_regs, input->registers, sizeof(unity_regs));
    unity_regs[0x70] = unity_regs[0x71] = unity_regs[0x72] = unity_regs[0x73] = 0;
    unity_regs[0x74] = unity_regs[0x75] = unity_regs[0x76] = unity_regs[0x77] = 0;
    unity_regs[0x78] = unity_regs[0x7a] = unity_regs[0x7c] = unity_regs[0x7e] = 0;
    unity_regs[0x79] = unity_regs[0x7d] = 1;
    unity_regs[0x7b] = unity_regs[0x7f] = 0;
    unity.registers = unity_regs;
    unity.vram = warped;
    for (unsigned variant = 0; variant < 2; ++variant) {
        memcpy(regs, input->registers, sizeof(regs));
        /* Initial retail title zoom, followed by an asymmetric diagnostic. */
        regs[0x78] = regs[0x79] = regs[0x7c] = regs[0x7d] = 0;
        regs[0x7a] = 0xa9; regs[0x7b] = 0xc8;
        regs[0x7e] = variant ? 0xcd : 0xa9; regs[0x7f] = variant ? 0 : 0xc8;
        if (variant) {
            /* Exercise fractional scroll across the bitmap wrap boundary. */
            regs[0x70] = 0x01; regs[0x71] = 0xf0;
            regs[0x72] = 0xa5; regs[0x73] = 0x37;
            regs[0x74] = 0x00; regs[0x75] = 0xf8;
            regs[0x76] = 0x4d; regs[0x77] = 0x21;
        }
        Nexus_V1_Vdp2SceneInput decode = zoom;
        decode.registers = regs;
        if (!nexus_v1_vdp2_scene_decode_nbg0(plane, &decode, &plane_receipt))
            goto done;
        memcpy(warped, input->vram, VRAM_BYTES);
        for (size_t y = 0; y < FRAME_HEIGHT; ++y)
            memcpy(warped + y * 512U, plane->index_buffer + y * FRAME_WIDTH, FRAME_WIDTH);
        if (!nexus_v1_vdp2_scene_compose_title(a, &zoom, &scene_receipt) ||
            !nexus_v1_vdp2_scene_compose_title(b, &unity, &scene_receipt) ||
            memcmp(a, b, sizeof(*a))) goto done;
    }
    ok = 1;
done:
    free(a); free(b); free(plane); free(warped);
    return ok;
}

typedef struct { uint8_t *data; size_t size; } Blob;

static Blob read_file(const char *path)
{
    Blob blob = {NULL, 0U};
    FILE *file = fopen(path, "rb");
    long length;
    if (!file || fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) < 0 || fseek(file, 0, SEEK_SET) != 0) {
        if (file) fclose(file);
        return blob;
    }
    blob.data = (uint8_t *)malloc((size_t)length + 1U);
    if (!blob.data || fread(blob.data, 1U, (size_t)length, file) !=
            (size_t)length) {
        free(blob.data);
        blob.data = NULL;
        fclose(file);
        return blob;
    }
    fclose(file);
    blob.data[length] = 0U;
    blob.size = (size_t)length;
    return blob;
}

static void free_blob(Blob *blob)
{
    free(blob->data);
    blob->data = NULL;
    blob->size = 0U;
}

static int has_sha256(const Blob *blob, const char *expected)
{
    char actual[65];
    return blob->data && firestaff_x68k_media_receipt_sha256_hex(
        blob->data, blob->size, actual, sizeof(actual)) == 0 &&
        strcmp(actual, expected) == 0;
}

static int read_capture_file(const char *root, const char *name, Blob *blob)
{
    char path[4096];
    int length = snprintf(path, sizeof(path), "%s/%s", root, name);
    if (length < 0 || (size_t)length >= sizeof(path)) return 0;
    *blob = read_file(path);
    return blob->data != NULL;
}

static int read_reference_file(const char *root, const char *name, Blob *blob)
{
    char path[4096];
    int length = snprintf(path, sizeof(path), "%s/%s", root, name);
    if (length < 0 || (size_t)length >= sizeof(path)) return 0;
    *blob = read_file(path);
    return blob->data != NULL;
}

static int contains(const Blob *blob, const char *text)
{
    return blob->data && strstr((const char *)blob->data, text) != NULL;
}

int main(int argc, char **argv)
{
    int source_test = argc > 1 && strcmp(argv[1], "--source") == 0;
    const char *title_path = getenv("FIRESTAFF_NEXUS_JAPANESE_TITLE_BIN");
    const char *capture_root = getenv("FIRESTAFF_NEXUS_YMIR_FRAME8037_CAPTURE_DIR");
    const char *reference_root = getenv("FIRESTAFF_NEXUS_YMIR_FRAME8037_REFERENCE_DIR");
    static const char *const pass_names[2] = {
        "vdp1-8037-vdp2-9118-320x224.rgbx8888le",
        "vdp1-8037-vdp2-9119-320x224.rgbx8888le"
    };
    static const char *const pass_sha[2] = {
        "0a37fe5d4c31821001f0b6973e8c768150df3a35429b581ebd8131fa34802602",
        "0a37fe5d4c31821001f0b6973e8c768150df3a35429b581ebd8131fa34802602"
    };
    Blob fbs = {0}, vram = {0}, cram = {0}, registers = {0};
    Blob bundle = {0}, trace = {0}, register_receipt = {0};
    Blob passes[2] = {{0}};
    Nexus_V1_Vdp2YmirMenuCaptureFramebuffer *framebuffer = NULL;
    Nexus_V1_Vdp2YmirMenuCaptureInput input;
    Nexus_V1_Vdp2YmirMenuCaptureReceipt receipt;
    unsigned int pass, pixel, exact = 0U;
    int result = 1;

    if (source_test && (!title_path || !*title_path)) return 77;
    if (!capture_root || !*capture_root || !reference_root || !*reference_root) {
        fprintf(stderr, "SKIP: set both authentic frame-8037 capture directories\n");
        return 77;
    }
    if (!read_capture_file(capture_root, "vdp1-fbs.bin", &fbs) ||
        !read_capture_file(capture_root, "vdp2-vram.bin", &vram) ||
        !read_capture_file(capture_root, "vdp2-cram.bin", &cram) ||
        !read_capture_file(capture_root, "vdp2-registers.bin", &registers) ||
        !read_capture_file(capture_root, "vdp1-capture-bundle.txt", &bundle) ||
        !read_capture_file(capture_root, "vdp1-command-trace.csv", &trace) ||
        !read_capture_file(capture_root, "vdp-register-snapshot.txt", &register_receipt)) {
        fprintf(stderr, "missing authentic frame-8037 Ymir capture file\n");
        goto done;
    }
    if (fbs.size != FBS_BYTES * 2U || vram.size != VRAM_BYTES ||
        cram.size != CRAM_BYTES || registers.size != REGISTER_BYTES ||
        !has_sha256(&fbs, "2dc15ef07aaacd89a00af18fe3e0bf3677bdb626f3a852f37820eb29bc9ce1ce") ||
        !has_sha256(&vram, "de1a77427dc62457eb4b59fa0424fd25e9768ce229505445311929d3bdae405c") ||
        !has_sha256(&cram, "db282593790dec4a2bf8f76293c0458a1a140adc3351650bd56a417f0359e0de") ||
        !has_sha256(&registers, "e69d03094ef856922413e073cb9078015e52849786268d6421c7df00a655965e") ||
        !has_sha256(&bundle, "10e9dd1ef6bff3ca95ffb7a57265819d92ab46621ab157d19b32478af360b874") ||
        !has_sha256(&trace, "f15eb2038f2195c7d7cc64947e5d50b679b8280073e2aadbcec4d72b9a5ccf29") ||
        !has_sha256(&register_receipt, "4181505354f1ba4f4c9615ca9a337f2dcd9fc30a4448869d06b43e5d15ee0cc6")) {
        fprintf(stderr, "frame-8037 capture size or SHA-256 mismatch\n");
        goto done;
    }
    if (!contains(&bundle, "capture_frame_index=8037\n") ||
        !contains(&bundle, "capture_next_command_index=178\n") ||
        !contains(&bundle, "trace_file_complete=1\n") ||
        !contains(&bundle, "trace_rows=329584\n") ||
        !contains(&bundle, "trace_rows_for_capture_frame=178\n") ||
        !contains(&bundle, "trace_dropped_total=0\n") ||
        !contains(&register_receipt, "vdp1_frame_index=8037\n") ||
        !contains(&register_receipt, "vdp1_next_command_index=178\n")) {
        fprintf(stderr, "capture receipts do not bind complete frame 8037\n");
        goto done;
    }
    for (pass = 0U; pass < 2U; ++pass) {
        if (!read_reference_file(reference_root, pass_names[pass], &passes[pass]) ||
            passes[pass].size != RGBX_BYTES ||
            !has_sha256(&passes[pass], pass_sha[pass])) {
            fprintf(stderr, "missing or invalid Ymir VDP2 pass reference %s\n",
                    pass_names[pass]);
            goto done;
        }
    }
    if (memcmp(passes[0].data, passes[1].data, RGBX_BYTES) != 0) {
        fprintf(stderr, "the two authenticated VDP2 passes differ\n");
        goto done;
    }

    framebuffer = (Nexus_V1_Vdp2YmirMenuCaptureFramebuffer *)
        malloc(sizeof(*framebuffer));
    if (!framebuffer) { fprintf(stderr, "out of memory\n"); goto done; }
    memset(&input, 0, sizeof(input));
    /* The capture exports draw then display FBS; use the displayed bank. */
    input.vdp1_display_framebuffer = fbs.data + FBS_BYTES;
    input.vdp1_display_framebuffer_size = FBS_BYTES;
    input.vdp2_vram = vram.data;
    input.vdp2_vram_size = vram.size;
    input.vdp2_cram = cram.data;
    input.vdp2_cram_size = cram.size;
    input.vdp2_registers = registers.data;
    input.vdp2_registers_size = registers.size;
    input.register_byte_order = NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG;
    input.original_ymir_capture_verified = 1;
    input.command_trace_complete_verified = 1;
    if (!nexus_v1_vdp2_capture_replay_ymir_title_menu(
            framebuffer, &input, &receipt) || !receipt.valid ||
        !receipt.capture_only || receipt.renderer_permitted ||
        !receipt.registers_verified ||
        !receipt.command_trace_complete_verified ||
        !receipt.original_ymir_capture_verified ||
        receipt.width != (int)FRAME_WIDTH || receipt.height != (int)FRAME_HEIGHT ||
        receipt.vdp1_direct_pixels + receipt.vdp1_palette_pixels != (int)FRAME_PIXELS ||
        receipt.vdp1_direct_pixels != 70185 ||
        receipt.vdp1_palette_pixels != 1495 ||
        receipt.nbg0_overlay_pixels <= 0) {
        fprintf(stderr, "frame-8037 replay rejected: valid=%d direct=%d palette=%d NBG0=%d renderer=%d\n",
                receipt.valid, receipt.vdp1_direct_pixels,
                receipt.vdp1_palette_pixels, receipt.nbg0_overlay_pixels,
                receipt.renderer_permitted);
        goto done;
    }
    {
        Nexus_V1_SceneVdp1WordSurface *words = malloc(sizeof(*words));
        Nexus_V1_Vdp2SceneFrame *scene = malloc(sizeof(*scene));
        Nexus_V1_Vdp2SceneInput scene_input;
        Nexus_V1_Vdp2SceneReceipt scene_receipt;
        if (!words || !scene) { free(words); free(scene); goto done; }
        for (pixel = 0; pixel < FRAME_PIXELS; ++pixel) {
            size_t offset = FBS_BYTES + ((pixel / FRAME_WIDTH) * 512U +
                pixel % FRAME_WIDTH) * 2U;
            words->words[pixel] = (uint16_t)(((uint16_t)fbs.data[offset] << 8U) |
                fbs.data[offset + 1U]);
            words->command_owner[pixel] = UINT16_MAX;
        }
        memset(&scene_input, 0, sizeof(scene_input));
        scene_input.display = words;
        scene_input.vram = vram.data; scene_input.vram_size = vram.size;
        scene_input.cram = cram.data; scene_input.cram_size = cram.size;
        scene_input.registers = registers.data;
        scene_input.registers_size = registers.size;
        memset(scene, 0x5a, sizeof(*scene));
        if (nexus_v1_vdp2_scene_compose_title(scene, &scene_input, &scene_receipt) ||
            scene_receipt.valid || scene->rgba[0] != UINT32_C(0x5a5a5a5a)) {
            fprintf(stderr, "unverified display state was accepted\n");
            free(words); free(scene); goto done;
        }
        scene_input.display_state_verified = 1;
        if (!verify_title_nbg1(&scene_input)) {
            fprintf(stderr, "title NBG1 composition differs from the tile decoder\n");
            free(words); free(scene); goto done;
        }
        if (!verify_title_zoom(&scene_input)) {
            fprintf(stderr, "title zoom differs from independent NBG0 decoder\n");
            free(words); free(scene); goto done;
        }
        if (!nexus_v1_vdp2_scene_compose_title(scene, &scene_input, &scene_receipt) ||
            !scene_receipt.valid || scene_receipt.direct_pixels != 70185U ||
            scene_receipt.palette_pixels != 1495U ||
            scene_receipt.nbg0_pixels != (unsigned)receipt.nbg0_overlay_pixels) {
            fprintf(stderr, "source scene composition rejected\n");
            free(words); free(scene); goto done;
        }
        for (pixel = 0; pixel < FRAME_PIXELS; ++pixel) {
            uint32_t expected = framebuffer->rgba_buffer[pixel];
            if (scene->rgba[pixel] != expected) {
                fprintf(stderr, "source scene mismatch pixel %u\n", pixel);
                free(words); free(scene); goto done;
            }
        }
        {
            Nexus_V1_Vdp2SceneFrame *stacked = malloc(sizeof(*stacked));
            uint8_t regs[REGISTER_BYTES];
            if (!stacked || !nexus_v1_vdp2_scene_compose_title_nbg1(stacked,
                    &scene_input, &scene_receipt) || memcmp(stacked, scene, sizeof(*scene))) {
                fprintf(stderr, "title priority stack differs from frame 8037\n");
                free(stacked); free(words); free(scene); goto done;
            }
            memcpy(regs, scene_input.registers, sizeof(regs));
            regs[0xf1] ^= 1U;
            scene_input.registers = regs;
            if (nexus_v1_vdp2_scene_compose_title(stacked, &scene_input, &scene_receipt) ||
                !nexus_v1_vdp2_scene_compose_title_nbg1(stacked, &scene_input, &scene_receipt)) {
                fprintf(stderr, "live sprite priority profile rejected\n");
                free(stacked); free(words); free(scene); goto done;
            }
            scene_input.registers = registers.data;
            free(stacked);
        }
        {
            uint8_t *bytes = malloc(RGBX_BYTES);
            if (!bytes) { free(words); free(scene); goto done; }
            memset(bytes, 0x5a, RGBX_BYTES);
            if (nexus_v1_vdp2_scene_rgba_bytes(scene, bytes, RGBX_BYTES - 1U) ||
                bytes[0] != 0x5a ||
                !nexus_v1_vdp2_scene_rgba_bytes(scene, bytes, RGBX_BYTES)) {
                free(bytes); free(words); free(scene); goto done;
            }
            for (pixel = 0; pixel < FRAME_PIXELS; ++pixel)
                if (memcmp(bytes + pixel * 4U, passes[0].data + pixel * 4U, 3U) ||
                    bytes[pixel * 4U + 3U] != 255U) {
                    free(bytes); free(words); free(scene); goto done;
                }
            free(bytes);
        }
        if (source_test) {
            Blob title = read_file(title_path);
            uint8_t *source_vram = malloc(vram.size);
            uint8_t *source_cram = malloc(cram.size);
            int valid = title.data && source_vram && source_cram && title.size == 112216U &&
                has_sha256(&title, "51f1f18b68acf5993b00ffcb458ef2a7372b21595656f3ed5b95520c9a305fc3");
            if (valid) {
                memcpy(source_vram, vram.data, vram.size);
                memcpy(source_cram, cram.data, cram.size);
                valid = nexus_v1_title_nbg0_build_palette(title.data, title.size,
                            source_cram, cram.size) &&
                    memcmp(source_cram, cram.data, NEXUS_V1_TITLE_NBG0_PALETTE_BYTES) == 0 &&
                    nexus_v1_title_nbg0_build_bitmap(title.data, title.size,
                            source_vram, vram.size) &&
                    memcmp(source_vram, vram.data, NEXUS_V1_TITLE_NBG0_BITMAP_BYTES) == 0;
            }
            if (valid) {
                scene_input.vram = source_vram;
                scene_input.cram = source_cram;
                valid = nexus_v1_vdp2_scene_compose_title(scene, &scene_input, &scene_receipt) &&
                    memcmp(scene->rgba, framebuffer->rgba_buffer, sizeof(scene->rgba)) == 0;
                scene_input.vram = vram.data;
                scene_input.cram = cram.data;
            }
            free(source_cram);
            free(source_vram);
            free_blob(&title);
            if (!valid) {
                fprintf(stderr, "retail title bitmap composition failed\n");
                free(words); free(scene); goto done;
            }
            printf("PASS: retail TITLE.BIN NBG0 bitmap and palette with captured VDP1 matches Ymir\n");
        }
        /* Exercise each type-6 color calculation selector over a real bitmap
         * pixel. The modified command is a test input, not a captured pixel. */
        for (pixel = 0; pixel < FRAME_PIXELS; ++pixel)
            if (vram.data[(pixel / FRAME_WIDTH) * 512U + pixel % FRAME_WIDTH]) break;
        if (pixel == FRAME_PIXELS) { free(words); free(scene); goto done; }
        {
            unsigned index, priority_index;
            uint8_t nbg = vram.data[(pixel / FRAME_WIDTH) * 512U + pixel % FRAME_WIDTH];
            uint16_t bitmap = (uint16_t)((cram.data[nbg * 2U] << 8U) | cram.data[nbg * 2U + 1U]);
            uint16_t sprite = (uint16_t)((cram.data[2] << 8U) | cram.data[3]);
            for (index = 0; index < 4; ++index) {
                size_t offset = 0x100U + 2U * (index / 2U);
                unsigned ratio = 31U - (registers.data[offset + (index % 2U ? 0U : 1U)] & 31U);
                words->words[pixel] = (uint16_t)(0x5001U | (index << 10U));
                if (!nexus_v1_vdp2_scene_compose_title(scene, &scene_input, &scene_receipt) ||
                    scene->rgba[pixel] != expected_sprite_over_bitmap(sprite, bitmap, ratio)) {
                    fprintf(stderr, "sprite bitmap blend mismatch for ratio %u\n", index);
                    free(words); free(scene); goto done;
                }
            }
            for (priority_index = 0; priority_index < 8; ++priority_index) {
                size_t offset = 0xf0U + 2U * (priority_index / 2U);
                unsigned byte = priority_index % 2U ? 0U : 1U;
                unsigned priority = registers.data[offset + byte] & 7U;
                unsigned bitmap_ratio = 31U - (registers.data[0x109U] & 31U);
                uint32_t expected;
                words->words[pixel] = (uint16_t)((priority_index << 12U) | 1U);
                if (priority >= 4U)
                    expected = expected_sprite_over_bitmap(sprite, bitmap, priority == 5U ? 31U : 32U);
                else
                    expected = expected_sprite_over_bitmap(bitmap, priority ? sprite : 0U, bitmap_ratio);
                if (!nexus_v1_vdp2_scene_compose_title(scene, &scene_input, &scene_receipt) ||
                    scene->rgba[pixel] != expected) {
                    fprintf(stderr, "sprite priority mismatch for index %u\n", priority_index);
                    free(words); free(scene); goto done;
                }
            }
            {
                uint8_t regs[REGISTER_BYTES];
                unsigned bitmap_ratio = 31U - (registers.data[0x109U] & 31U);
                memcpy(regs, registers.data, sizeof(regs));
                scene_input.registers = regs;
                words->words[pixel] = 0x3001U; /* Sprite priority three. */
                for (unsigned priority = 0; priority <= 7; ++priority) {
                    uint32_t expected = (priority & 6U) > 3U
                        ? expected_sprite_over_bitmap(bitmap, sprite, bitmap_ratio)
                        : expected_sprite_over_bitmap(sprite, 0, 32U);
                    regs[0xf9] = (uint8_t)((regs[0xf9] & ~7U) | priority);
                    if (!nexus_v1_vdp2_scene_compose_title(scene, &scene_input, &scene_receipt) ||
                        scene->rgba[pixel] != expected) {
                        fprintf(stderr, "NBG0 priority mismatch for %u\n", priority);
                        free(words); free(scene); goto done;
                    }
                }
                scene_input.registers = registers.data;
            }
        }
        {
            uint8_t regs[REGISTER_BYTES];
            uint32_t base, expected;
            unsigned channel;
            memcpy(regs, registers.data, sizeof(regs));
            scene_input.registers = regs;
            regs[0x110] = regs[0x111] = 0;
            regs[0xe2] = regs[0xe3] = 0;
            words->words[pixel] = 0;
            if (!nexus_v1_vdp2_scene_compose_title(scene, &scene_input, &scene_receipt)) {
                free(words); free(scene); goto done;
            }
            base = scene->rgba[pixel];
            regs[0xe3] = 1U;
            words->words[pixel] = 0x53feU;
            expected = UINT32_C(0xff000000) | ((base >> 1U) & UINT32_C(0x007f7f7f));
            if (!nexus_v1_vdp2_scene_compose_title(scene, &scene_input, &scene_receipt) ||
                scene->rgba[pixel] != expected) { free(words); free(scene); goto done; }
            words->words[pixel] = 0x03feU;
            if (!nexus_v1_vdp2_scene_compose_title(scene, &scene_input, &scene_receipt) ||
                scene->rgba[pixel] != base) { free(words); free(scene); goto done; }
            words->words[pixel] = 0;
            regs[0x111] = regs[0x113] = 1U; /* Select offset B for NBG0. */
            regs[0x11a] = 1U; regs[0x11b] = 0xffU; /* Red -1. */
            regs[0x11c] = 0; regs[0x11d] = 127U;
            regs[0x11e] = 1U; regs[0x11f] = 0U; /* Blue -256. */
            expected = UINT32_C(0xff000000);
            for (channel = 0; channel < 3U; ++channel) {
                unsigned shift = 16U - channel * 8U;
                int value = (int)((base >> shift) & 255U) + (channel == 0 ? -1 : channel == 1 ? 127 : -256);
                if (value < 0) value = 0;
                if (value > 255) value = 255;
                expected |= (uint32_t)value << shift;
            }
            if (!nexus_v1_vdp2_scene_compose_title(scene, &scene_input, &scene_receipt) ||
                scene->rgba[pixel] != expected) { free(words); free(scene); goto done; }
            regs[0xe0] ^= 1U;
            memset(scene, 0x5a, sizeof(*scene));
            if (nexus_v1_vdp2_scene_compose_title(scene, &scene_input, &scene_receipt) ||
                scene_receipt.valid || scene->rgba[0] != UINT32_C(0x5a5a5a5a) ||
                scene->rgba[FRAME_PIXELS - 1U] != UINT32_C(0x5a5a5a5a)) {
                free(words); free(scene); goto done;
            }
        }
        printf("PASS: source scene compositor matches %u title pixels\n", FRAME_PIXELS);
        free(words); free(scene);
    }
    for (pixel = 0U; pixel < FRAME_PIXELS; ++pixel) {
        uint32_t rgba = framebuffer->rgba_buffer[pixel];
        const uint8_t actual[3] = {
            (uint8_t)(rgba >> 16U), (uint8_t)(rgba >> 8U), (uint8_t)rgba
        };
        if (memcmp(actual, passes[0].data + (size_t)pixel * 4U, 3U) != 0 ||
            memcmp(actual, passes[1].data + (size_t)pixel * 4U, 3U) != 0) {
            fprintf(stderr, "frame-8037 RGB mismatch at x=%u y=%u\n",
                    pixel % FRAME_WIDTH, pixel / FRAME_WIDTH);
            goto done;
        }
        ++exact;
    }
    printf("PASS: authentic Nexus frame 8037 capture-only composition matches both Ymir passes exactly (%u/%u RGB pixels; direct=%d palette=%d NBG0-overlay=%d); DGN ownership=unclaimed; renderer_permitted=false\n",
           exact, FRAME_PIXELS, receipt.vdp1_direct_pixels,
           receipt.vdp1_palette_pixels, receipt.nbg0_overlay_pixels);
    result = 0;
done:
    free(framebuffer);
    free_blob(&fbs); free_blob(&vram); free_blob(&cram); free_blob(&registers);
    free_blob(&bundle); free_blob(&trace); free_blob(&register_receipt);
    free_blob(&passes[0]); free_blob(&passes[1]);
    return result;
}

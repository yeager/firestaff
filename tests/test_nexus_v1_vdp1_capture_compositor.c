#include "nexus_v1_vdp1_capture_compositor.h"
#include "nexus_v1_vdp1_dgn_material_resolver.h"
#include "nexus_v1_viewport.h"
#include "asset_find_by_hash.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void wl16(uint8_t *p, unsigned int value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

typedef struct {
    uint8_t dgn_image[4];
    uint8_t dgn_palette[32];
    int reject;
} SequenceMaterialFixture;

static int resolve_sequence_material(
    const uint8_t *vdp1_vram, int vdp1_vram_size,
    const uint8_t *command, int command_size,
    const Nexus_V1_Vdp1TextureCommand *parsed,
    uint32_t command_byte_offset,
    Nexus_V1_Vdp1CaptureCompositeInput *out_input,
    void *context)
{
    SequenceMaterialFixture *fixture = (SequenceMaterialFixture *)context;
    int i;

    (void)command;
    (void)command_size;
    (void)command_byte_offset;
    if (!fixture || fixture->reject || !vdp1_vram ||
        vdp1_vram_size != (int)NEXUS_V1_VDP1_VRAM_BYTES || !parsed ||
        !out_input || parsed->colour_mode != 1U ||
        parsed->texture_byte_count != sizeof(fixture->dgn_image) ||
        parsed->texture_source_byte_offset != 0x100U) return 0;
    for (i = 0; i < (int)sizeof(fixture->dgn_image); i += 2) {
        fixture->dgn_image[i] = vdp1_vram[0x100 + i + 1];
        fixture->dgn_image[i + 1] = vdp1_vram[0x100 + i];
    }
    for (i = 0; i < (int)sizeof(fixture->dgn_palette); i += 2) {
        fixture->dgn_palette[i] = vdp1_vram[0x200 + i + 1];
        fixture->dgn_palette[i + 1] = vdp1_vram[0x200 + i];
    }
    memset(out_input, 0, sizeof(*out_input));
    out_input->dgn_image = fixture->dgn_image;
    out_input->dgn_image_size = sizeof(fixture->dgn_image);
    out_input->dgn_palette = fixture->dgn_palette;
    out_input->dgn_palette_size = sizeof(fixture->dgn_palette);
    out_input->dgn_source_hash_verified = 1;
    out_input->palette_slot_base = 16;
    return 1;
}

static int run_external_direct_color_capture(void)
{
    const char *path = getenv("FIRESTAFF_NEXUS_RUNTIME_CAPTURE_DIRECT_COLOR");
    const char *frame_text = getenv("FIRESTAFF_NEXUS_RUNTIME_CAPTURE_FRAME_DIRECT_COLOR");
    FILE *file;
    long file_size;
    uint8_t *capture;
    Nexus_V1_SaturnRuntimeCaptureFrameReceipt frame;
    Nexus_V1_Vdp1CommandSequenceReceipt sequence;
    Nexus_V1_Vdp1DirectColorFramebuffer framebuffer;
    Nexus_V1_Vdp1DirectColorCaptureReceipt receipt;
    Nexus_Viewport viewport;
    Nexus_V1_SaturnRuntimeCaptureFrameReceipt viewport_frame;
    Nexus_V1_Vdp1CommandSequenceReceipt viewport_sequence;
    Nexus_V1_Vdp1DirectColorCaptureReceipt viewport_receipt;
    unsigned int frame_index;
    int found;

    /* Direct-colour and indexed DGN material witnesses are different
     * authenticated windows in the retained corpus.  Fall back to the
     * historical shared variables for single-window callers, but allow the
     * two real windows to be supplied independently. */
    if (!path || !*path) path = getenv("FIRESTAFF_NEXUS_RUNTIME_CAPTURE");
    if (!frame_text || !*frame_text) {
        frame_text = getenv("FIRESTAFF_NEXUS_RUNTIME_CAPTURE_FRAME");
    }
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
    memset(&framebuffer, 0, sizeof(framebuffer));
    memset(&receipt, 0, sizeof(receipt));
    found = nexus_v1_vdp1_capture_decode_direct_color_runtime_frame(
        &framebuffer, capture, (size_t)file_size, frame_index, &frame,
        &sequence, &receipt) && receipt.valid && receipt.capture_only &&
        receipt.direct_color_mode && receipt.source_word_order_verified &&
        !receipt.renderer_permitted && receipt.written_pixels > 0 &&
        receipt.command_byte_offset != 0U;
    nexus_viewport_init(&viewport);
    memset(&viewport_frame, 0, sizeof(viewport_frame));
    memset(&viewport_sequence, 0, sizeof(viewport_sequence));
    memset(&viewport_receipt, 0, sizeof(viewport_receipt));
    found = found &&
        nexus_viewport_replay_vdp1_direct_color_capture(
            &viewport, capture, (size_t)file_size, frame_index,
            &viewport_frame, &viewport_sequence, &viewport_receipt) &&
        viewport_receipt.valid && viewport_receipt.capture_only &&
        !viewport_receipt.renderer_permitted &&
        viewport_receipt.written_pixels > 0 &&
        viewport.last_vdp1_direct_color_capture_receipt.valid;
    free(capture);
    return found;
}

static int run_external_dgn_mode1_capture(void)
{
    const char *capture_path = getenv("FIRESTAFF_NEXUS_RUNTIME_CAPTURE");
    const char *dgn_path = getenv("FIRESTAFF_NEXUS_DGN_SOURCE");
    const char *frame_text = getenv("FIRESTAFF_NEXUS_RUNTIME_CAPTURE_FRAME");
    const char *item_path = getenv("FIRESTAFF_NEXUS_ITEM_IBS");
    FILE *capture_file;
    FILE *dgn_file;
    long capture_size;
    long dgn_size;
    uint8_t *capture;
    uint8_t *dgn;
    Nexus_V1_Vdp1DgnMaterialResolverInput resolver;
    Nexus_V1_Vdp1DgnItemMaterialResolverInput combined;
    Nexus_V1_ItemIbsBank *item_bank = NULL;
    uint8_t *item_bytes = NULL;
    Nexus_Framebuffer framebuffer;
    Nexus_V1_SaturnRuntimeCaptureFrameReceipt frame;
    Nexus_V1_Vdp1CaptureVramSequenceReceipt replay;
    unsigned int frame_index;
    int known_capture_window;
    int ok;

    if (!capture_path || !*capture_path || !dgn_path || !*dgn_path ||
        !frame_text || !*frame_text) return 1;
    frame_index = (unsigned int)strtoul(frame_text, NULL, 0);
    capture_file = fopen(capture_path, "rb");
    dgn_file = fopen(dgn_path, "rb");
    if (!capture_file || !dgn_file || fseek(capture_file, 0, SEEK_END) != 0 ||
        (capture_size = ftell(capture_file)) <= 0 ||
        fseek(capture_file, 0, SEEK_SET) != 0 ||
        fseek(dgn_file, 0, SEEK_END) != 0 || (dgn_size = ftell(dgn_file)) <= 0 ||
        fseek(dgn_file, 0, SEEK_SET) != 0) {
        if (capture_file) fclose(capture_file);
        if (dgn_file) fclose(dgn_file);
        return 0;
    }
    capture = (uint8_t *)malloc((size_t)capture_size);
    dgn = (uint8_t *)malloc((size_t)dgn_size);
    if (!capture || !dgn || fread(capture, 1U, (size_t)capture_size,
                                  capture_file) != (size_t)capture_size ||
        fread(dgn, 1U, (size_t)dgn_size, dgn_file) != (size_t)dgn_size) {
        free(capture);
        free(dgn);
        fclose(capture_file);
        fclose(dgn_file);
        return 0;
    }
    fclose(capture_file);
    fclose(dgn_file);
    memset(&resolver, 0, sizeof(resolver));
    resolver.dgn_bytes = dgn;
    resolver.dgn_byte_count = (int)dgn_size;
    resolver.source_hash_verified = 1;
    memset(&combined, 0, sizeof(combined));
    combined.dgn = resolver;
    if (item_path && *item_path) {
        FILE *item_file = fopen(item_path, "rb");
        item_bytes = (uint8_t *)malloc(NEXUS_V1_ITEM_IBS_BYTES);
        item_bank = (Nexus_V1_ItemIbsBank *)malloc(sizeof(*item_bank));
        if (!item_file || !item_bytes || !item_bank ||
            !asset_file_matches_md5(item_path, "309dc91bd14ded1223c72dd6c743f17c") ||
            !asset_file_matches_md5(capture_path, "e5949cf146af22b7956b94ef663623d9") ||
            !asset_file_matches_md5(dgn_path, "603ec9c531a92539babdda84ab09e78e") ||
            fread(item_bytes, 1, NEXUS_V1_ITEM_IBS_BYTES, item_file) != NEXUS_V1_ITEM_IBS_BYTES ||
            nexus_v1_item_ibs_parse_verified(item_bytes, NEXUS_V1_ITEM_IBS_BYTES, 1, item_bank) != 0) {
            if (item_file) fclose(item_file);
            free(item_bytes); free(item_bank); free(capture); free(dgn);
            return 0;
        }
        fclose(item_file);
        combined.item.item_ibs = item_bytes;
        combined.item.item_ibs_size = NEXUS_V1_ITEM_IBS_BYTES;
        combined.item.item_ibs_hash_verified = 1;
        combined.item.bank = item_bank;
    }
    nexus_fb_init(&framebuffer);
    nexus_fb_clear(&framebuffer);
    memset(&frame, 0, sizeof(frame));
    memset(&replay, 0, sizeof(replay));
    /* These are two independently authenticated witness windows: the
     * original 900-frame receipt and the later 800-frame gameplay receipt.
     * Unowned commands stay capture-only in both windows. */
    ok = nexus_v1_vdp1_capture_replay_runtime_frame_mode1_sequence(
        &framebuffer, capture, (size_t)capture_size, frame_index,
        item_bank ? nexus_v1_vdp1_dgn_item_material_resolver : nexus_v1_vdp1_dgn_material_resolver,
        item_bank ? (void *)&combined : (void *)&resolver, &frame, &replay) &&
        frame.valid && replay.valid && replay.command_sequence.valid &&
        ((replay.draw_commands_seen == 235 &&
          replay.draw_commands_resolved == 218 &&
          replay.unowned_non_mode1_draw_commands == 1 &&
          replay.unowned_mode1_draw_commands == 16 &&
          replay.skipped_non_draw_commands == 7) ||
         (replay.draw_commands_seen == 212 &&
          replay.draw_commands_resolved == 194 &&
          replay.unowned_non_mode1_draw_commands == 1 &&
          replay.unowned_mode1_draw_commands == 17 &&
          replay.skipped_non_draw_commands == 7) ||
         (replay.draw_commands_seen == 237 &&
          replay.draw_commands_resolved == 219 &&
          replay.unowned_non_mode1_draw_commands == 3 &&
          replay.unowned_mode1_draw_commands == 15 &&
          replay.skipped_non_draw_commands == 7) ||
         /* The retained 701-frame retail window ends on this verified frame.
          * It resolves byte-identical Structure2 aliases through a unique
          * CLUT join; 17 records remain capture-only and semantic admission
          * must remain blocked. */
         (replay.draw_commands_seen == 242 &&
          replay.draw_commands_resolved == 225 &&
          replay.unowned_non_mode1_draw_commands == 0 &&
          replay.unowned_mode1_draw_commands == 17 &&
          replay.skipped_non_draw_commands == 7) ||
         (item_bank && frame_index == 0 && replay.draw_commands_seen == 224 &&
          replay.draw_commands_resolved == 221 && replay.unowned_mode1_draw_commands == 3 &&
          replay.unowned_non_mode1_draw_commands == 0 && replay.skipped_non_draw_commands == 8) ||
         (item_bank && frame_index == 0 && replay.draw_commands_seen == 222 &&
          replay.draw_commands_resolved == 221 && replay.unowned_mode1_draw_commands == 1 &&
          replay.unowned_non_mode1_draw_commands == 0 && replay.skipped_non_draw_commands == 9)) &&
        replay.replay.valid &&
         ((replay.replay.source_joins_verified == 218 &&
           replay.replay.palette_joins_verified == 218) ||
         (replay.replay.source_joins_verified == 194 &&
          replay.replay.palette_joins_verified == 194) ||
         (replay.replay.source_joins_verified == 219 &&
          replay.replay.palette_joins_verified == 219) ||
         (replay.replay.source_joins_verified == 225 &&
          replay.replay.palette_joins_verified == 225) ||
         (item_bank && replay.replay.source_joins_verified == 201 &&
          replay.replay.palette_joins_verified == 201)) &&
        replay.semantic_admission_blocked &&
        !replay.system_clip_state_missing &&
        replay.system_clip_state_verified && replay.system_clip_x == 319 &&
        replay.system_clip_y == 223 && replay.replay.renderer_permitted;
    known_capture_window =
        (replay.draw_commands_seen == 235 && replay.draw_commands_resolved == 218) ||
        (replay.draw_commands_seen == 212 && replay.draw_commands_resolved == 194) ||
        (replay.draw_commands_seen == 237 && replay.draw_commands_resolved == 219) ||
        (replay.draw_commands_seen == 242 && replay.draw_commands_resolved == 225) ||
        (item_bank && (replay.draw_commands_seen == 224 || replay.draw_commands_seen == 222) &&
         replay.draw_commands_resolved == 221);
    if (ok && !known_capture_window) ok = 0;
    if (!ok) {
        int k;
        fprintf(stderr, "sequence start=%x count=%d draws=%d origins:",
            replay.command_sequence.start_byte_offset, replay.command_sequence.command_count,
            replay.command_sequence.draw_count);
        for (k = 0; k < replay.command_sequence.command_count && k < 12; ++k)
            fprintf(stderr, " %x/%d", replay.command_sequence.command_byte_offsets[k],
                replay.command_sequence.command_origin_verified[k]);
        fputc('\n', stderr);
        fprintf(stderr,
                "external VDP1 replay: frame=%u draws=%d resolved=%d "
                "unowned_mode1=%d unowned_other=%d skipped=%d "
                "clip_missing=%d clip_verified=%d clip=%d,%d "
                "replay_valid=%d joins=%d/%d renderer=%d\n",
                frame_index, replay.draw_commands_seen,
                replay.draw_commands_resolved,
                replay.unowned_mode1_draw_commands,
                replay.unowned_non_mode1_draw_commands,
                replay.skipped_non_draw_commands,
                replay.system_clip_state_missing,
                replay.system_clip_state_verified,
                replay.system_clip_x, replay.system_clip_y,
                replay.replay.valid, replay.replay.source_joins_verified,
                replay.replay.palette_joins_verified,
                replay.replay.renderer_permitted);
    }
    free(capture);
    free(dgn);
    free(item_bytes);
    free(item_bank);
    return ok;
}

int main(void)
{
    uint8_t command[NEXUS_V1_VDP1_COMMAND_BYTES] = {0};
    uint8_t texture[32] = {0};
    uint8_t direct_texture[128] = {0};
    uint8_t dgn_image[32];
    uint8_t dgn_direct_image[128];
    uint8_t palette_state[32] = {0};
    uint8_t dgn_palette[32];
    Nexus_Framebuffer framebuffer;
    Nexus_Viewport viewport;
    Nexus_V1_Vdp1CaptureCompositeInput input;
    Nexus_V1_Vdp1CaptureCompositeReceipt receipt;
    Nexus_V1_Vdp1CaptureCompositeInput rgba_commands[3];
    Nexus_V1_Vdp1RgbaCaptureSequenceInput rgba_sequence_input;
    Nexus_V1_Vdp1RgbaCaptureSequenceReceipt rgba_sequence_receipt;
    Nexus_V1_Vdp1RgbaCaptureFramebuffer rgba_framebuffer;
    uint8_t rgba_command_bytes[3][NEXUS_V1_VDP1_COMMAND_BYTES];
    uint8_t rgba_palette_state[3][32];
    uint8_t rgba_dgn_palette[3][32];
    uint8_t rgba_zero_texture[32] = {0};
    uint8_t rgba_zero_dgn_image[32] = {0};
    static uint8_t rgba_vdp1_vram[0x80000] = {0};
    uint32_t rgba_trace_indices[3] = {4U, 8U, 9U};
    int rgba_origin_x[3] = {160, 160, 160};
    int rgba_origin_y[3] = {112, 112, 112};
    uint8_t rgba_origin_verified[3] = {1U, 1U, 1U};
    Nexus_V1_Vdp1DirectColorFramebuffer direct_framebuffer;
    Nexus_V1_Vdp1DirectColorCaptureReceipt direct_receipt;
    Nexus_V1_Vdp1CaptureSequenceInput sequence_input;
    Nexus_V1_Vdp1CaptureSequenceReceipt sequence_receipt;
    int sequence_origin_x[1] = {160};
    int sequence_origin_y[1] = {112};
    uint8_t sequence_origin_verified[1] = {1U};
    Nexus_V1_Vdp1CaptureVramSequenceInput vram_sequence_input;
    Nexus_V1_Vdp1CaptureVramSequenceReceipt vram_sequence_receipt;
    SequenceMaterialFixture material_fixture;
    Nexus_Framebuffer before_rejected_vram_replay;
    Nexus_Framebuffer quad_framebuffer;
    Nexus_V1_Vdp1CaptureCompositeInput quad_input;
    Nexus_V1_Vdp1CaptureCompositeReceipt quad_receipt;
    uint8_t quad_command[NEXUS_V1_VDP1_COMMAND_BYTES] = {0};
    uint8_t quad_texture[8] = {0x11U, 0x11U, 0x11U, 0x11U,
                               0x34U, 0x56U, 0x78U, 0x9aU};
    uint8_t quad_dgn_image[8];
    uint8_t quad_palette[32];
    uint8_t quad_dgn_palette[32];
    uint8_t *vdp1_vram;
    Nexus_Framebuffer before_failed_replay;
    int i;

    /* 16x4 mode-1 quad, signed coordinates around the Saturn display
     * centre. Capture lanes are little-endian word images; DGN source lanes
     * are their canonical big-endian word order. */
    wl16(command + 0, 0x1002U);
    wl16(command + 4, 1U << 3);
    wl16(command + 6, 0x3278U);
    wl16(command + 8, 0x0040U);
    wl16(command + 10, 0x0204U);
    wl16(command + 12, 0xfff0U);
    wl16(command + 14, 0xfff0U);
    wl16(command + 16, 0x0010U);
    wl16(command + 18, 0xfff0U);
    wl16(command + 20, 0x0010U);
    wl16(command + 22, 0x0010U);
    wl16(command + 24, 0xfff0U);
    wl16(command + 26, 0x0010U);
    for (i = 0; i < (int)sizeof(texture); ++i) texture[i] = 0x12U;
    for (i = 0; i < (int)sizeof(texture); i += 2) {
        dgn_image[i] = texture[i + 1];
        dgn_image[i + 1] = texture[i];
    }
    for (i = 0; i < 16; ++i) {
        wl16(palette_state + i * 2, (unsigned int)(0x8000U + i));
        dgn_palette[i * 2] = palette_state[i * 2 + 1];
        dgn_palette[i * 2 + 1] = palette_state[i * 2];
    }
    memset(&input, 0, sizeof(input));
    input.command = command;
    input.command_size = sizeof(command);
    input.texture_span = texture;
    input.texture_span_size = sizeof(texture);
    input.palette_state = palette_state;
    input.palette_state_size = sizeof(palette_state);
    input.dgn_image = dgn_image;
    input.dgn_image_size = sizeof(dgn_image);
    input.dgn_palette = dgn_palette;
    input.dgn_palette_size = sizeof(dgn_palette);
    input.dgn_source_hash_verified = 1;
    input.original_saturn_capture_verified = 1;
    input.screen_origin_x = 160;
    input.screen_origin_y = 112;
    input.palette_slot_base = 32;

    nexus_fb_init(&framebuffer);
    nexus_fb_clear(&framebuffer);
    memset(&receipt, 0, sizeof(receipt));
    if (!nexus_v1_vdp1_capture_composite_mode1(
            &framebuffer, &input, &receipt) || !receipt.valid ||
        !receipt.source_join_verified || !receipt.palette_join_verified ||
        !receipt.renderer_permitted || receipt.written_pixels <= 0 ||
        framebuffer.color_buffer[112 * NEXUS_FB_W + 160] != 33U) {
        fprintf(stderr, "FAIL: authenticated VDP1 capture composite\n");
        return 1;
    }
    /* A user-clipped command cannot be replayed without its live rectangle. */
    before_failed_replay = framebuffer;
    wl16(command + 4, (1U << 3) | 0x0400U);
    if (nexus_v1_vdp1_capture_composite_mode1(&framebuffer, &input, &receipt) ||
        memcmp(&before_failed_replay, &framebuffer, sizeof(framebuffer)) != 0) {
        fprintf(stderr, "FAIL: unverified VDP1 user clip changed framebuffer\n");
        return 1;
    }
    wl16(command + 4, 1U << 3);
    {
        static const unsigned modes[] = {1U, 4U, 0x0100U, 0x1000U, 0x8000U};
        size_t mode;
        for (mode = 0; mode < sizeof(modes) / sizeof(modes[0]); ++mode) {
            wl16(command + 4, (1U << 3) | modes[mode]);
            if (!nexus_v1_vdp1_capture_composite_mode1(
                    &framebuffer, &input, &receipt) || receipt.renderer_permitted) {
                fprintf(stderr, "FAIL: unsupported VDP1 operation permitted\n");
                return 1;
            }
        }
        wl16(command + 4, 1U << 3);
        wl16(command, 0x1012U);
        if (!nexus_v1_vdp1_capture_composite_mode1(
                &framebuffer, &input, &receipt) || receipt.renderer_permitted) {
            fprintf(stderr, "FAIL: unimplemented VDP1 flip permitted\n");
            return 1;
        }
        wl16(command, 0x1002U);
        framebuffer = before_failed_replay;
    }
    /* The RGBA lane resolves each command through its own authenticated
     * palette before drawing the next command. Reusing palette slot zero
     * must not recolor pixels from the earlier command. */
    memcpy(rgba_command_bytes[0], command, sizeof(command));
    memcpy(rgba_command_bytes[1], command, sizeof(command));
    for (i = 0; i < 3; ++i) {
        wl16(rgba_command_bytes[i] + 4,
            (1U << 2) | (1U << 3));
        wl16(rgba_command_bytes[i] + 28, 4U);
        wl16(rgba_vdp1_vram + 32 + i * 2, 0x7fffU);
    }
    wl16(rgba_vdp1_vram + 38, 0x7fffU);
    for (i = 0; i < 32; i += 2) {
        wl16(rgba_palette_state[0] + i, i == 2 ? 0x8001U : 0x8000U);
        wl16(rgba_palette_state[1] + i, i == 2 ? 0x801fU : 0x8000U);
        rgba_dgn_palette[0][i] = rgba_palette_state[0][i + 1];
        rgba_dgn_palette[0][i + 1] = rgba_palette_state[0][i];
        rgba_dgn_palette[1][i] = rgba_palette_state[1][i + 1];
        rgba_dgn_palette[1][i + 1] = rgba_palette_state[1][i];
    }
    for (i = 0; i < 2; ++i) {
        rgba_commands[i] = input;
        rgba_commands[i].command = rgba_command_bytes[i];
        rgba_commands[i].palette_state = rgba_palette_state[i];
        rgba_commands[i].palette_state_size = sizeof(rgba_palette_state[i]);
        rgba_commands[i].dgn_palette = rgba_dgn_palette[i];
        rgba_commands[i].dgn_palette_size = sizeof(rgba_dgn_palette[i]);
        rgba_commands[i].system_clip_state_verified = 1;
        rgba_commands[i].system_clip_x = 320;
        rgba_commands[i].system_clip_y = 224;
    }
    /* Each draw retains the system clip effective when it was executed. */
    rgba_commands[1].system_clip_x = 319;
    rgba_commands[1].system_clip_y = 223;
    memcpy(rgba_command_bytes[2], command, sizeof(command));
    /* TPD disables transparent-texel handling, so source index zero must
     * still write the CLUT's zero entry. */
    wl16(rgba_command_bytes[2] + 4,
        (1U << 2) | (1U << 3) | (1U << 6));
    wl16(rgba_command_bytes[2] + 28, 4U);
    memset(rgba_palette_state[2], 0, sizeof(rgba_palette_state[2]));
    wl16(rgba_palette_state[2], 0xfc00U);
    for (i = 0; i < 32; i += 2) {
        rgba_dgn_palette[2][i] = rgba_palette_state[2][i + 1];
        rgba_dgn_palette[2][i + 1] = rgba_palette_state[2][i];
    }
    rgba_commands[2] = input;
    rgba_commands[2].command = rgba_command_bytes[2];
    rgba_commands[2].texture_span = rgba_zero_texture;
    rgba_commands[2].texture_span_size = sizeof(rgba_zero_texture);
    /* The authentic DGN image is all zero nibbles for this synthetic quad. */
    rgba_commands[2].dgn_image = rgba_zero_dgn_image;
    rgba_commands[2].dgn_image_size = sizeof(rgba_zero_dgn_image);
    rgba_commands[2].palette_state = rgba_palette_state[2];
    rgba_commands[2].palette_state_size = sizeof(rgba_palette_state[2]);
    rgba_commands[2].dgn_palette = rgba_dgn_palette[2];
    rgba_commands[2].dgn_palette_size = sizeof(rgba_dgn_palette[2]);
    rgba_commands[2].system_clip_state_verified = 1;
    rgba_commands[2].system_clip_x = 320;
    rgba_commands[2].system_clip_y = 224;
    memset(&rgba_framebuffer, 0, sizeof(rgba_framebuffer));
    memset(&rgba_sequence_input, 0, sizeof(rgba_sequence_input));
    rgba_sequence_input.commands = rgba_commands;
    rgba_sequence_input.vdp1_vram = rgba_vdp1_vram;
    rgba_sequence_input.vdp1_vram_size = sizeof(rgba_vdp1_vram);
    rgba_sequence_input.vdp1_vram_hash_verified = 1;
    rgba_sequence_input.command_trace_indices = rgba_trace_indices;
    rgba_sequence_input.command_origin_x = rgba_origin_x;
    rgba_sequence_input.command_origin_y = rgba_origin_y;
    rgba_sequence_input.command_origin_verified = rgba_origin_verified;
    rgba_sequence_input.command_count = 3;
    rgba_sequence_input.trace_draw_command_count = 4;
    rgba_sequence_input.trace_row_count = 10;
    rgba_sequence_input.trace_complete_verified = 1;
    rgba_sequence_input.command_order_verified = 1;
    rgba_sequence_input.local_coordinate_state_verified = 1;
    rgba_sequence_input.end_record_verified = 1;
    rgba_sequence_input.system_clip_state_verified = 1;
    rgba_sequence_input.single_density_verified = 1;
    rgba_sequence_input.system_clip_x = 320;
    rgba_sequence_input.system_clip_y = 224;
    memset(&rgba_sequence_receipt, 0, sizeof(rgba_sequence_receipt));
    if (!nexus_v1_vdp1_capture_composite_mode1_rgba_sequence(
            &rgba_framebuffer, &rgba_sequence_input,
            &rgba_sequence_receipt) || !rgba_sequence_receipt.valid ||
        !rgba_sequence_receipt.capture_only ||
        !rgba_sequence_receipt.command_order_verified ||
        !rgba_sequence_receipt.trace_complete_verified ||
        !rgba_sequence_receipt.end_record_verified ||
        rgba_sequence_receipt.source_joins_verified != 3 ||
        rgba_sequence_receipt.palette_joins_verified != 3 ||
        rgba_sequence_receipt.capture_gap_commands != 1 ||
        rgba_sequence_receipt.gouraud_commands_applied != 3 ||
        rgba_sequence_receipt.gouraud_commands_unrendered != 0 ||
        rgba_sequence_receipt.renderer_permitted ||
        rgba_framebuffer.rgba_buffer[112 * NEXUS_FB_W + 160] !=
            UINT32_C(0xff7b7bff)) {
        fprintf(stderr, "FAIL: per-command palette RGBA sequence (valid=%d source=%d palette=%d gaps=%d clip=%d written=%d rgba=%08x)\n",
            rgba_sequence_receipt.valid, rgba_sequence_receipt.source_joins_verified,
            rgba_sequence_receipt.palette_joins_verified,
            rgba_sequence_receipt.capture_gap_commands,
            rgba_sequence_receipt.user_clip_commands_verified,
            rgba_sequence_receipt.written_pixels,
            rgba_framebuffer.rgba_buffer[112 * NEXUS_FB_W + 160]);
        return 1;
    }
    if (rgba_framebuffer.rgba_buffer[112 * NEXUS_FB_W + 161] !=
            UINT32_C(0xff7b7bff)) {
        fprintf(stderr, "FAIL: command-local palette preservation\n");
        return 1;
    }
    wl16(rgba_command_bytes[0] + 4, (1U << 2) | (1U << 3) | 0x1000U);
    if (nexus_v1_vdp1_capture_composite_mode1_rgba_sequence(
            &rgba_framebuffer, &rgba_sequence_input, &rgba_sequence_receipt)) {
        fprintf(stderr, "FAIL: unverified shrink coordinate selection accepted\n");
        return 1;
    }
    rgba_sequence_input.even_odd_coord_select_verified = 1;
    rgba_sequence_input.even_odd_coord_select = 0;
    if (!nexus_v1_vdp1_capture_composite_mode1_rgba_sequence(
            &rgba_framebuffer, &rgba_sequence_input, &rgba_sequence_receipt)) {
        fprintf(stderr, "FAIL: verified shrink coordinate selection rejected\n");
        return 1;
    }
    wl16(rgba_command_bytes[0] + 4, (1U << 2) | (1U << 3));
    rgba_sequence_input.single_density_verified = 0;
    if (nexus_v1_vdp1_capture_composite_mode1_rgba_sequence(
            &rgba_framebuffer, &rgba_sequence_input, &rgba_sequence_receipt) ||
        rgba_sequence_receipt.valid ||
        rgba_framebuffer.rgba_buffer[112 * NEXUS_FB_W + 160] !=
            UINT32_C(0xff7b7bff)) {
        fprintf(stderr, "FAIL: unverified density must reject atomically\n");
        return 1;
    }
    rgba_sequence_input.single_density_verified = 1;
    wl16(rgba_vdp1_vram + 32, 0x0000U);
    if (!nexus_v1_vdp1_capture_composite_mode1_rgba_sequence(
            &rgba_framebuffer, &rgba_sequence_input,
            &rgba_sequence_receipt) || !rgba_sequence_receipt.valid ||
        rgba_sequence_receipt.renderer_permitted ||
        rgba_sequence_receipt.gouraud_commands_applied != 3 ||
        rgba_framebuffer.rgba_buffer[112 * NEXUS_FB_W + 160] ==
            UINT32_C(0xff7b7bff)) {
        fprintf(stderr, "FAIL: non-uniform Gouraud capture interpolation\n");
        return 1;
    }
    wl16(rgba_vdp1_vram + 32, 0x7fffU);
    if (!nexus_v1_vdp1_capture_composite_mode1_rgba_sequence(
            &rgba_framebuffer, &rgba_sequence_input, &rgba_sequence_receipt))
        return 1;
    rgba_sequence_input.vdp1_vram_hash_verified = 0;
    if (nexus_v1_vdp1_capture_composite_mode1_rgba_sequence(
            &rgba_framebuffer, &rgba_sequence_input,
            &rgba_sequence_receipt) || rgba_sequence_receipt.valid ||
        rgba_framebuffer.rgba_buffer[112 * NEXUS_FB_W + 160] !=
            UINT32_C(0xff7b7bff)) {
        fprintf(stderr, "FAIL: unauthenticated Gouraud VRAM must reject atomically\n");
        return 1;
    }
    rgba_sequence_input.vdp1_vram_hash_verified = 1;
    rgba_origin_verified[2] = 0U;
    if (nexus_v1_vdp1_capture_composite_mode1_rgba_sequence(
            &rgba_framebuffer, &rgba_sequence_input,
            &rgba_sequence_receipt) || rgba_sequence_receipt.valid ||
        rgba_sequence_receipt.renderer_permitted ||
        rgba_framebuffer.rgba_buffer[112 * NEXUS_FB_W + 160] !=
            UINT32_C(0xff7b7bff)) {
        fprintf(stderr, "FAIL: RGBA sequence must reject unverified local state atomically\n");
        return 1;
    }
    rgba_origin_verified[1] = 1U;
    /* User-clip mode bits are a coupled field: inside/outside mode without
     * the enable bit has no captured rectangle semantics and must fail. */
    wl16(rgba_command_bytes[0] + 4, (1U << 3) | 0x0200U);
    if (nexus_v1_vdp1_capture_composite_mode1_rgba_sequence(
            &rgba_framebuffer, &rgba_sequence_input,
            &rgba_sequence_receipt) || rgba_sequence_receipt.valid ||
        rgba_framebuffer.rgba_buffer[112 * NEXUS_FB_W + 160] !=
            UINT32_C(0xff7b7bff)) {
        fprintf(stderr, "FAIL: unsupported VDP1 user-clip mode must reject atomically\n");
        return 1;
    }
    wl16(rgba_command_bytes[0] + 4, 1U << 3);
    /* Mode 5 is a direct 16-bit RGB stream, not a CLUT texture.  Its
     * capture decoder must preserve the word semantics but remain capture-
     * only until a DGN owner/material receipt exists. */
    for (i = 0; i < (int)sizeof(direct_texture); i += 2)
        wl16(direct_texture + i, (i < 32) ? 0x000fU : 0x801fU);
    for (i = 0; i < (int)sizeof(direct_texture); i += 2) {
        dgn_direct_image[i] = direct_texture[i + 1];
        dgn_direct_image[i + 1] = direct_texture[i];
    }
    wl16(command + 4, 5U << 3);
    input.texture_span = direct_texture;
    input.texture_span_size = sizeof(direct_texture);
    input.dgn_direct_image = dgn_direct_image;
    input.dgn_direct_image_size = sizeof(dgn_direct_image);
    input.dgn_direct_source_hash_verified = 1;
    memset(&direct_framebuffer, 0, sizeof(direct_framebuffer));
    memset(&direct_receipt, 0, sizeof(direct_receipt));
    if (!nexus_v1_vdp1_capture_decode_direct_color(
            &direct_framebuffer, &input, &direct_receipt) ||
        !direct_receipt.valid || !direct_receipt.capture_only ||
        !direct_receipt.direct_color_mode ||
        !direct_receipt.source_word_order_verified ||
        !direct_receipt.source_join_verified ||
        direct_receipt.renderer_permitted ||
        direct_receipt.written_pixels <= 0 ||
        direct_receipt.transparent_pixels <= 0) {
        fprintf(stderr, "FAIL: authenticated direct-color capture decode\n");
        return 1;
    }
    /* In mode 5, bit 15 is the transparent flag. Exact word 7fff is the
     * ECD marker only when ECD is enabled; TPD makes bit-15-clear pixels
     * visible. Exercise all three controls independently. */
    for (i = 0; i < (int)sizeof(direct_texture); i += 2)
        wl16(direct_texture + i, 0x000fU);
    for (i = 0; i < (int)sizeof(direct_texture); i += 2) {
        dgn_direct_image[i] = direct_texture[i + 1];
        dgn_direct_image[i + 1] = direct_texture[i];
    }
    wl16(command + 4, (5U << 3U));
    memset(&direct_framebuffer, 0, sizeof(direct_framebuffer));
    if (!nexus_v1_vdp1_capture_decode_direct_color(
            &direct_framebuffer, &input, &direct_receipt) ||
        !direct_receipt.valid || direct_receipt.written_pixels != 0 ||
        direct_receipt.transparent_pixels == 0) {
        fprintf(stderr, "FAIL: mode-5 bit-15 transparency\n");
        return 1;
    }
    for (i = 0; i < (int)sizeof(direct_texture); i += 2)
        wl16(direct_texture + i, 0x7fffU);
    for (i = 0; i < (int)sizeof(direct_texture); i += 2) {
        dgn_direct_image[i] = direct_texture[i + 1];
        dgn_direct_image[i + 1] = direct_texture[i];
    }
    memset(&direct_framebuffer, 0, sizeof(direct_framebuffer));
    if (!nexus_v1_vdp1_capture_decode_direct_color(
            &direct_framebuffer, &input, &direct_receipt) ||
        direct_receipt.written_pixels != 0) {
        fprintf(stderr, "FAIL: mode-5 ECD marker\n");
        return 1;
    }
    wl16(command + 4, (5U << 3U) | 0x00c0U);
    memset(&direct_framebuffer, 0, sizeof(direct_framebuffer));
    if (!nexus_v1_vdp1_capture_decode_direct_color(
            &direct_framebuffer, &input, &direct_receipt) ||
        direct_receipt.written_pixels == 0) {
        fprintf(stderr, "FAIL: mode-5 ECD disable\n");
        return 1;
    }
    for (i = 0; i < (int)sizeof(direct_texture); i += 2)
        wl16(direct_texture + i, 0x000fU);
    for (i = 0; i < (int)sizeof(direct_texture); i += 2) {
        dgn_direct_image[i] = direct_texture[i + 1];
        dgn_direct_image[i + 1] = direct_texture[i];
    }
    wl16(command + 4, (5U << 3U) | 0x0040U);
    memset(&direct_framebuffer, 0, sizeof(direct_framebuffer));
    if (!nexus_v1_vdp1_capture_decode_direct_color(
            &direct_framebuffer, &input, &direct_receipt) ||
        direct_receipt.written_pixels == 0) {
        fprintf(stderr, "FAIL: mode-5 TPD disable\n");
        return 1;
    }
    wl16(command + 4, 5U << 3U);
    for (i = 0; i < (int)sizeof(direct_texture); i += 2)
        wl16(direct_texture + i, (i < 32) ? 0x000fU : 0x801fU);
    for (i = 0; i < (int)sizeof(direct_texture); i += 2) {
        dgn_direct_image[i] = direct_texture[i + 1];
        dgn_direct_image[i + 1] = direct_texture[i];
    }
    input.original_saturn_capture_verified = 0;
    if (nexus_v1_vdp1_capture_decode_direct_color(
            &direct_framebuffer, &input, &direct_receipt) ||
        direct_receipt.renderer_permitted) {
        fprintf(stderr, "FAIL: unauthenticated direct-color capture admitted\n");
        return 1;
    }
    input.original_saturn_capture_verified = 1;
    /* Restore the indexed mode-1 fixture for the remaining compositor tests. */
    wl16(command + 4, 1U << 3);
    input.texture_span = texture;
    input.texture_span_size = sizeof(texture);
    nexus_viewport_init(&viewport);
    memset(&receipt, 0, sizeof(receipt));
    if (!nexus_viewport_replay_vdp1_capture(&viewport, &input, &receipt) ||
        !receipt.valid || receipt.written_pixels <= 0 ||
        viewport.last_vdp1_capture_receipt.written_pixels !=
            receipt.written_pixels) {
        fprintf(stderr, "FAIL: viewport VDP1 capture replay adapter\n");
        return 1;
    }
    /* The first F is skipped, while the second F ends its source row. */
    texture[0] = 0x1fU;
    for (i = 0; i < (int)sizeof(texture); i += 2) {
        dgn_image[i] = texture[i + 1];
        dgn_image[i + 1] = texture[i];
    }
    nexus_fb_clear(&framebuffer);
    memset(&receipt, 0, sizeof(receipt));
    if (!nexus_v1_vdp1_capture_composite_mode1(
            &framebuffer, &input, &receipt) || receipt.end_code_pixels <= 0 ||
        receipt.written_pixels <= 0 || receipt.renderer_permitted ||
        framebuffer.color_buffer[96 * NEXUS_FB_W + 146] != 34U) {
        fprintf(stderr, "FAIL: VDP1 end-code row termination\n");
        return 1;
    }
    texture[1] = 0x1fU;
    for (i = 0; i < (int)sizeof(texture); i += 2) {
        dgn_image[i] = texture[i + 1];
        dgn_image[i + 1] = texture[i];
    }
    nexus_fb_clear(&framebuffer);
    if (!nexus_v1_vdp1_capture_composite_mode1(&framebuffer, &input, &receipt) ||
        framebuffer.color_buffer[96 * NEXUS_FB_W + 154] != 0U) {
        fprintf(stderr, "FAIL: second VDP1 end code did not stop row\n");
        return 1;
    }
    input.original_saturn_capture_verified = 0;
    if (nexus_v1_vdp1_capture_composite_mode1(
            &framebuffer, &input, &receipt) || receipt.renderer_permitted) {
        fprintf(stderr, "FAIL: unauthenticated VDP1 composite was admitted\n");
        return 1;
    }
    input.original_saturn_capture_verified = 1;
    /* A valid but fully off-screen command must not publish its palette or
     * leave partial pixels behind when the bounded replay returns failure. */
    before_failed_replay = framebuffer;
    wl16(command + 12, 0x0100U);
    wl16(command + 14, 0x0100U);
    wl16(command + 16, 0x0110U);
    wl16(command + 18, 0x0100U);
    wl16(command + 20, 0x0110U);
    wl16(command + 22, 0x0110U);
    wl16(command + 24, 0x0100U);
    wl16(command + 26, 0x0110U);
    if (nexus_v1_vdp1_capture_composite_mode1(
            &framebuffer, &input, &receipt) ||
        memcmp(&before_failed_replay, &framebuffer,
               sizeof(framebuffer)) != 0) {
        fprintf(stderr, "FAIL: failed VDP1 replay mutated framebuffer\n");
        return 1;
    }
    /* Restore the in-frame command before exercising sequence composition. */
    wl16(command + 12, 0xfff0U);
    wl16(command + 14, 0xfff0U);
    wl16(command + 16, 0x0010U);
    wl16(command + 18, 0xfff0U);
    wl16(command + 20, 0x0010U);
    wl16(command + 22, 0x0010U);
    wl16(command + 24, 0xfff0U);
    wl16(command + 26, 0x0010U);
    memset(&sequence_input, 0, sizeof(sequence_input));
    sequence_input.commands = &input;
    sequence_input.command_count = 1;
    sequence_input.system_clip_state_verified = 1;
    sequence_input.local_coordinate_state_verified = 1;
    sequence_input.display_origin_state_verified = 1;
    sequence_input.display_origin_x = 160;
    sequence_input.display_origin_y = 112;
    sequence_input.command_order_verified = 1;
    sequence_input.end_record_verified = 1;
    memset(&sequence_receipt, 0, sizeof(sequence_receipt));
    if (!nexus_v1_vdp1_capture_composite_mode1_sequence(
            &framebuffer, &sequence_input, &sequence_receipt) ||
        !sequence_receipt.valid || !sequence_receipt.sequence_state_verified ||
        sequence_receipt.command_frames_verified != 1) {
        fprintf(stderr, "FAIL: authenticated VDP1 sequence composite\n");
        return 1;
    }
    nexus_viewport_init(&viewport);
    if (!nexus_viewport_replay_vdp1_capture_sequence(
            &viewport, &sequence_input, &sequence_receipt) ||
        viewport.last_vdp1_sequence_receipt.command_count != 1) {
        fprintf(stderr, "FAIL: viewport VDP1 sequence replay adapter\n");
        return 1;
    }
    sequence_input.display_origin_x = 159;
    if (nexus_v1_vdp1_capture_composite_mode1_sequence(
            &framebuffer, &sequence_input, &sequence_receipt)) {
        fprintf(stderr, "FAIL: VDP1 sequence accepted mismatched origin\n");
        return 1;
    }
    /* A complete CMDLINK replay supplies the live local-coordinate state per
     * draw. That state intentionally overrides the receipt's first origin. */
    sequence_input.command_origin_x = sequence_origin_x;
    sequence_input.command_origin_y = sequence_origin_y;
    sequence_input.command_origin_verified = sequence_origin_verified;
    if (!nexus_v1_vdp1_capture_composite_mode1_sequence(
            &framebuffer, &sequence_input, &sequence_receipt) ||
        !sequence_receipt.valid) {
        fprintf(stderr, "FAIL: VDP1 sequence rejected verified live origin\n");
        return 1;
    }
    sequence_input.command_origin_x = NULL;
    sequence_input.command_origin_y = NULL;
    sequence_input.command_origin_verified = NULL;
    sequence_input.display_origin_x = 160;
    sequence_input.end_record_verified = 0;
    if (nexus_v1_vdp1_capture_composite_mode1_sequence(
            &framebuffer, &sequence_input, &sequence_receipt)) {
        fprintf(stderr, "FAIL: incomplete VDP1 sequence admitted\n");
        return 1;
    }

    /* The production-facing adapter builds the replay inputs from one
     * authenticated VRAM/CMDLINK chain. The resolver is deliberately the
     * only owner of DGN source bytes; an unresolved draw must not mutate the
     * framebuffer. */
    vdp1_vram = (uint8_t *)calloc(1U, NEXUS_V1_VDP1_VRAM_BYTES);
    if (!vdp1_vram) return 1;
    wl16(vdp1_vram + 0, 0x0009U);       /* system clip */
    wl16(vdp1_vram + 20, 319U);
    wl16(vdp1_vram + 22, 223U);
    wl16(vdp1_vram + 32, 0x000aU);      /* local coordinate */
    wl16(vdp1_vram + 44, 160U);
    wl16(vdp1_vram + 46, 112U);
    wl16(vdp1_vram + 64, 0x0002U);      /* mode-1 draw */
    wl16(vdp1_vram + 68, 1U << 3);
    wl16(vdp1_vram + 70, 0x0040U);      /* CLUT at 0x200 (byte offset) */
    wl16(vdp1_vram + 72, 0x0020U);      /* texture at 0x100 */
    wl16(vdp1_vram + 74, 0x0101U);      /* 8x1 */
    wl16(vdp1_vram + 76, 0xfffcU);
    wl16(vdp1_vram + 78, 0xfffcU);
    wl16(vdp1_vram + 80, 0x0004U);
    wl16(vdp1_vram + 82, 0xfffcU);
    wl16(vdp1_vram + 84, 0x0004U);
    wl16(vdp1_vram + 86, 0x0004U);
    wl16(vdp1_vram + 88, 0xfffcU);
    wl16(vdp1_vram + 90, 0x0004U);
    wl16(vdp1_vram + 96, 0x8000U);      /* END */
    memset(vdp1_vram + 0x100, 0x11, 4);
    for (i = 0; i < 16; ++i) wl16(vdp1_vram + 0x200 + i * 2,
                                   0x8000U + (unsigned)i);
    memset(&material_fixture, 0, sizeof(material_fixture));
    memset(&vram_sequence_input, 0, sizeof(vram_sequence_input));
    vram_sequence_input.vdp1_vram = vdp1_vram;
    vram_sequence_input.vdp1_vram_size = NEXUS_V1_VDP1_VRAM_BYTES;
    vram_sequence_input.copr_word = 12U;
    vram_sequence_input.original_saturn_capture_verified = 1;
    vram_sequence_input.resolve_material = resolve_sequence_material;
    vram_sequence_input.resolver_context = &material_fixture;
    nexus_fb_init(&framebuffer);
    nexus_fb_clear(&framebuffer);
    memset(&vram_sequence_receipt, 0, sizeof(vram_sequence_receipt));
    if (!nexus_v1_vdp1_capture_replay_vram_sequence(
            &framebuffer, &vram_sequence_input, &vram_sequence_receipt) ||
        !vram_sequence_receipt.valid ||
        vram_sequence_receipt.draw_commands_seen != 1 ||
        vram_sequence_receipt.draw_commands_resolved != 1 ||
        vram_sequence_receipt.replay.valid <= 0) {
        free(vdp1_vram);
        fprintf(stderr, "FAIL: VDP1 VRAM sequence adapter\n");
        return 1;
    }
    {
        uint8_t captured_commands[128];
        uint32_t captured_offsets[4] = {0U, 32U, 64U, 96U};
        memcpy(captured_commands, vdp1_vram, sizeof(captured_commands));
        /* The later snapshot differs from the command actually executed. */
        wl16(vdp1_vram + 64, 0x8000U);
        vram_sequence_input.trace_commands = captured_commands;
        vram_sequence_input.trace_offsets = captured_offsets;
        vram_sequence_input.trace_command_count = 4;
        vram_sequence_input.trace_complete_verified = 1;
        vram_sequence_input.system_clip_state_present = 1;
        vram_sequence_input.system_clip_x = 319U;
        vram_sequence_input.system_clip_y = 223U;
        if (!nexus_v1_vdp1_capture_replay_vram_sequence(
                &framebuffer, &vram_sequence_input, &vram_sequence_receipt) ||
            vram_sequence_receipt.draw_commands_resolved != 1 ||
            vram_sequence_receipt.replay.renderer_permitted) {
            free(vdp1_vram);
            fprintf(stderr, "FAIL: traced replay did not use captured commands\n");
            return 1;
        }
        vram_sequence_input.trace_complete_verified = 0;
        if (nexus_v1_vdp1_capture_replay_vram_sequence(
                &framebuffer, &vram_sequence_input, &vram_sequence_receipt)) {
            free(vdp1_vram);
            fprintf(stderr, "FAIL: unverified trace was admitted\n");
            return 1;
        }
        wl16(vdp1_vram + 64, 0x0002U);
        vram_sequence_input.trace_commands = NULL;
        vram_sequence_input.trace_offsets = NULL;
        vram_sequence_input.trace_command_count = 0;
        vram_sequence_input.system_clip_state_present = 0;
    }
    before_rejected_vram_replay = framebuffer;
    material_fixture.reject = 1;
    if (nexus_v1_vdp1_capture_replay_vram_sequence(
            &framebuffer, &vram_sequence_input, &vram_sequence_receipt) ||
        memcmp(&before_rejected_vram_replay, &framebuffer,
               sizeof(framebuffer)) != 0 ||
        vram_sequence_receipt.unresolved_draw_commands != 1) {
        free(vdp1_vram);
        fprintf(stderr, "FAIL: unresolved VDP1 draw was admitted\n");
        return 1;
    }
    /* The second A/C/D triangle must retain D=(0,1). A distinct texel at
     * row 1, column 1 exposes the former D=(1,1) host-raster bug. */
    for (i = 0; i < (int)sizeof(quad_texture); i += 2) {
        quad_dgn_image[i] = quad_texture[i + 1];
        quad_dgn_image[i + 1] = quad_texture[i];
    }
    for (i = 0; i < 16; ++i) {
        wl16(quad_palette + i * 2, (unsigned int)(0x8000U + i));
        quad_dgn_palette[i * 2] = quad_palette[i * 2 + 1];
        quad_dgn_palette[i * 2 + 1] = quad_palette[i * 2];
    }
    wl16(quad_command + 0, 2U);
    wl16(quad_command + 4, 1U << 3);
    wl16(quad_command + 10, 0x0102U);
    wl16(quad_command + 16, 8U);
    wl16(quad_command + 20, 8U);
    wl16(quad_command + 22, 8U);
    wl16(quad_command + 26, 8U);
    memset(&quad_input, 0, sizeof(quad_input));
    quad_input.command = quad_command;
    quad_input.command_size = sizeof(quad_command);
    quad_input.texture_span = quad_texture;
    quad_input.texture_span_size = sizeof(quad_texture);
    quad_input.palette_state = quad_palette;
    quad_input.palette_state_size = sizeof(quad_palette);
    quad_input.dgn_image = quad_dgn_image;
    quad_input.dgn_image_size = sizeof(quad_dgn_image);
    quad_input.dgn_palette = quad_dgn_palette;
    quad_input.dgn_palette_size = sizeof(quad_dgn_palette);
    quad_input.dgn_source_hash_verified = 1;
    quad_input.original_saturn_capture_verified = 1;
    quad_input.screen_origin_x = 160;
    quad_input.screen_origin_y = 112;
    quad_input.palette_slot_base = 32;
    nexus_fb_init(&quad_framebuffer);
    nexus_fb_clear(&quad_framebuffer);
    memset(&quad_receipt, 0, sizeof(quad_receipt));
    if (!nexus_v1_vdp1_capture_composite_mode1(
            &quad_framebuffer, &quad_input, &quad_receipt) ||
        quad_framebuffer.color_buffer[117 * NEXUS_FB_W + 161] != 38U) {
        free(vdp1_vram);
        fprintf(stderr, "FAIL: VDP1 second-triangle quad UV mapping\n");
        return 1;
    }
    quad_input.item_image = quad_input.dgn_image;
    quad_input.item_image_size = quad_input.dgn_image_size;
    quad_input.item_palette = quad_input.dgn_palette;
    quad_input.item_palette_size = quad_input.dgn_palette_size;
    quad_input.item_source_hash_verified = 1;
    quad_input.dgn_source_hash_verified = 0;
    nexus_fb_clear(&quad_framebuffer);
    if (!nexus_v1_vdp1_capture_composite_mode1(
            &quad_framebuffer, &quad_input, &quad_receipt) ||
        !quad_receipt.item_source_join_verified ||
        quad_framebuffer.color_buffer[117 * NEXUS_FB_W + 161] != 38U) {
        free(vdp1_vram);
        fprintf(stderr, "FAIL: ITEM.IBS capture material lane\n");
        return 1;
    }
    free(vdp1_vram);
    /* Direct-colour and DGN/Mode-1 are separate authenticated windows in
     * the Saturn capture. Allow an explicit direct-colour capture to be
     * supplied alongside the independent Mode-1 capture. */
    if (((getenv("FIRESTAFF_NEXUS_RUNTIME_CAPTURE_DIRECT_COLOR") &&
          getenv("FIRESTAFF_NEXUS_RUNTIME_CAPTURE_FRAME_DIRECT_COLOR")) ||
         (getenv("FIRESTAFF_NEXUS_RUNTIME_CAPTURE") &&
          getenv("FIRESTAFF_NEXUS_RUNTIME_CAPTURE_FRAME") &&
          !getenv("FIRESTAFF_NEXUS_DGN_SOURCE"))) &&
        !run_external_direct_color_capture()) {
        fprintf(stderr, "FAIL: external direct-color capture decode\n");
        return 1;
    }
    if (getenv("FIRESTAFF_NEXUS_RUNTIME_CAPTURE") &&
        getenv("FIRESTAFF_NEXUS_RUNTIME_CAPTURE_FRAME") &&
        getenv("FIRESTAFF_NEXUS_DGN_SOURCE") &&
        !run_external_dgn_mode1_capture()) {
        fprintf(stderr, "FAIL: external DGN mode-1 capture replay\n");
        return 1;
    }
    puts("test_nexus_v1_vdp1_capture_compositor: PASS");
    return 0;
}

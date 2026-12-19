#include "nexus_v1_vdp1_command_sequence.h"

#include <string.h>

static uint16_t read_le16(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8U);
}

static int valid_offset(uint32_t offset, int size)
{
    return offset < (uint32_t)size && (offset % NEXUS_V1_VDP1_COMMAND_BYTES) == 0U &&
        offset <= (uint32_t)size - NEXUS_V1_VDP1_COMMAND_BYTES;
}

static int signed_13(uint16_t value)
{
    value &= 0x1fffU;
    return (value & 0x1000U) != 0U ? (int)value - 0x2000 : (int)value;
}

static void update_clip(Nexus_V1_Vdp1CommandClipState *clip, const uint8_t *record)
{
    uint16_t control = read_le16(record);
    unsigned type = control & 15u;
    if (control & 0xc000u) return;
    if (type == 8u) {
        clip->user_x0 = read_le16(record + 12u) & 0x1fffu;
        clip->user_y0 = read_le16(record + 14u) & 0x1fffu;
        clip->user_x1 = read_le16(record + 20u) & 0x1fffu;
        clip->user_y1 = read_le16(record + 22u) & 0x1fffu;
        clip->user_verified = 1;
    } else if (type == 9u) {
        clip->system_x = read_le16(record + 20u) & 0x1fffu;
        clip->system_y = read_le16(record + 22u) & 0x1fffu;
        clip->system_verified = 1;
    }
}

static void publish_final_clip(Nexus_V1_Vdp1CommandSequenceReceipt *r,
    const Nexus_V1_Vdp1CommandClipState *clip)
{
    r->system_clip_state_verified = clip->system_verified;
    r->system_clip_x = clip->system_x; r->system_clip_y = clip->system_y;
    r->user_clip_x0 = clip->user_x0; r->user_clip_y0 = clip->user_y0;
    r->user_clip_x1 = clip->user_x1; r->user_clip_y1 = clip->user_y1;
}

static int first_draw_clip_score(const uint8_t *vram, const uint32_t *offsets,
                                 int count, int initial_system_clip)
{
    Nexus_V1_Vdp1CommandClipState clip = {0};
    int i;
    clip.system_verified = (uint8_t)(initial_system_clip != 0);
    for (i = 0; i < count; ++i) {
        const uint8_t *record = vram + offsets[i];
        uint16_t control = read_le16(record);
        if (control & 0x8000u) break;
        if (control & 0x4000u) continue;
        update_clip(&clip, record);
        if ((control & 15u) <= 7u)
            return 2 * clip.system_verified + clip.user_verified;
    }
    return 0;
}

static int contains_offset(const uint32_t *offsets, int count, uint32_t target)
{
    int i;
    for (i = 0; i < count; ++i) {
        if (offsets[i] == target) return 1;
    }
    return 0;
}

static int follow_candidate(const uint8_t *vram, int vram_size,
                            uint32_t start, uint32_t copr,
                            uint32_t offsets[NEXUS_V1_VDP1_SEQUENCE_MAX_COMMANDS],
                            int *out_count, int *out_draw_count,
                            int *out_user_clip_count,
                            int *out_system_clip_count,
                            int *out_local_count, int *out_has_copr)
{
    uint32_t return_address = 0;
    int has_return = 0;
    int count = 0;
    int draws = 0;
    int user_clips = 0;
    int system_clips = 0;
    int locals = 0;
    int have_origin = 0;
    int has_copr = 0;
    uint32_t offset = start;

    while (1) {
        uint16_t control;
        uint16_t link;
        unsigned jump_mode;
        uint8_t type;

        if (!valid_offset(offset, vram_size) ||
            contains_offset(offsets, count, offset) ||
            count >= NEXUS_V1_VDP1_SEQUENCE_MAX_COMMANDS) return 0;
        control = read_le16(vram + offset);
        link = read_le16(vram + offset + 2U);
        if (control == 0U && link == 0U &&
            !memcmp(vram + offset, "\0\0\0\0", 4U)) return 0;
        offsets[count++] = offset;
        if (offset == copr) has_copr = 1;
        type = (uint8_t)(control & 0x000fU);
        if (control & 0x8000U) break;
        if (!(control & 0x4000U)) {
            if (type <= 7U) {
                /* Snapshot inference has no earlier local-coordinate state.
                 * A draw before LOCAL cannot be replayed with verified origin. */
                if (!have_origin) return 0;
                ++draws;
            }
            else if (type == 8U) ++user_clips;
            else if (type == 9U) ++system_clips;
            else if (type == 10U) { ++locals; have_origin = 1; }
        }

        jump_mode = (unsigned)((control >> 12U) & 0x3U);
        if (jump_mode == 0U) {
            offset = (offset + NEXUS_V1_VDP1_COMMAND_BYTES) & 0x7ffffU;
        } else if (jump_mode == 1U) {
            offset = ((uint32_t)link << 3U) & 0x7ffe0U;
        } else if (jump_mode == 2U) {
            if (!has_return) {
                return_address = (offset + NEXUS_V1_VDP1_COMMAND_BYTES) & 0x7ffffU;
                has_return = 1;
            }
            offset = ((uint32_t)link << 3U) & 0x7ffe0U;
        } else {
            offset = has_return ? return_address :
                (offset + NEXUS_V1_VDP1_COMMAND_BYTES) & 0x7ffffU;
            has_return = 0;
        }
    }

    if (out_count) *out_count = count;
    if (out_draw_count) *out_draw_count = draws;
    if (out_user_clip_count) *out_user_clip_count = user_clips;
    if (out_system_clip_count) *out_system_clip_count = system_clips;
    if (out_local_count) *out_local_count = locals;
    if (out_has_copr) *out_has_copr = has_copr;
    return count > 0 && (read_le16(vram + offsets[count - 1]) & 0x8000U) != 0U;
}

int nexus_v1_vdp1_command_sequence_frame(
    const Nexus_V1_Vdp1CommandSequenceInput *input,
    Nexus_V1_Vdp1CommandSequenceReceipt *out_receipt)
{
    Nexus_V1_Vdp1CommandSequenceReceipt receipt;
    uint32_t best[NEXUS_V1_VDP1_SEQUENCE_MAX_COMMANDS];
    int best_count = 0;
    int best_draws = 0;
    int best_user_clips = 0;
    int best_system_clips = 0;
    int best_locals = 0;
    int best_score_draws = -1;
    int best_score_length = 0;
    int best_clip_score = -1;
    uint32_t copr;
    uint32_t start;

    if (!out_receipt) return 0;
    memset(&receipt, 0, sizeof(receipt));
    receipt.semantic_admission_blocked = 1;
    if (!input || !input->vdp1_vram ||
        input->vdp1_vram_size != (int)NEXUS_V1_VDP1_VRAM_BYTES ||
        input->copr_word > (uint32_t)NEXUS_V1_VDP1_VRAM_BYTES / 8U ||
        (input->system_clip_state_present &&
         (input->system_clip_x > 0x1fffU || input->system_clip_y > 0x1fffU))) {
        *out_receipt = receipt;
        return 0;
    }
    copr = input->copr_word << 3U;
    receipt.copr_byte_offset = copr;
    if (!valid_offset(copr, input->vdp1_vram_size)) {
        *out_receipt = receipt;
        return 0;
    }

    for (start = 0U;
         start <= (uint32_t)input->vdp1_vram_size - NEXUS_V1_VDP1_COMMAND_BYTES;
         start += NEXUS_V1_VDP1_COMMAND_BYTES) {
        uint32_t candidate[NEXUS_V1_VDP1_SEQUENCE_MAX_COMMANDS];
        int count;
        int draws;
        int user_clips;
        int system_clips;
        int locals;
        int has_copr;
        int score_length;
        int clip_score;

        if (!follow_candidate(input->vdp1_vram, input->vdp1_vram_size,
                              start, copr, candidate, &count, &draws,
                              &user_clips, &system_clips, &locals,
                              &has_copr) || !has_copr || draws <= 0 ||
            (user_clips + system_clips <= 0 &&
             !input->system_clip_state_present) || locals <= 0) continue;
        score_length = -count;
        clip_score = first_draw_clip_score(input->vdp1_vram, candidate, count,
                                           input->system_clip_state_present);
        if (draws > best_score_draws ||
            (draws == best_score_draws && (clip_score > best_clip_score ||
             (clip_score == best_clip_score && score_length > -best_score_length)))) {
            memcpy(best, candidate, (size_t)count * sizeof(*best));
            best_count = count;
            best_draws = draws;
            best_user_clips = user_clips;
            best_system_clips = system_clips;
            best_locals = locals;
            best_score_draws = draws;
            best_score_length = count;
            best_clip_score = clip_score;
        }
    }
    if (best_count <= 0) {
        *out_receipt = receipt;
        return 0;
    }

    memcpy(receipt.command_byte_offsets, best,
           (size_t)best_count * sizeof(*best));
    receipt.start_byte_offset = best[0];
    receipt.end_byte_offset = best[best_count - 1];
    receipt.command_count = best_count;
    receipt.draw_count = best_draws;
    receipt.user_clip_count = best_user_clips;
    receipt.system_clip_count = best_system_clips;
    receipt.system_clip_state_verified = best_system_clips > 0 ||
        input->system_clip_state_present;
    if (input->system_clip_state_present) {
        receipt.system_clip_x = input->system_clip_x;
        receipt.system_clip_y = input->system_clip_y;
    }
    receipt.local_coordinate_count = best_locals;
    receipt.command_order_verified = 1;
    receipt.end_record_verified =
        (read_le16(input->vdp1_vram + receipt.end_byte_offset) & 0x8000U) != 0U;
    receipt.complete = receipt.command_order_verified && receipt.end_record_verified;

    /* VDP1 Local Coordinate is live display-space origin state. Record the
     * effective value for every command so later LOCAL commands cannot cause
     * a replay to reuse the first origin. Camera/mesh meaning remains
     * deliberately blocked. */
    {
        int i;
        int origin_x = 0;
        int origin_y = 0;
        int origin_verified = 0;
        Nexus_V1_Vdp1CommandClipState clip = {0};
        if (input->system_clip_state_present) {
            clip.system_verified = 1;
            clip.system_x = (uint16_t)input->system_clip_x;
            clip.system_y = (uint16_t)input->system_clip_y;
        }
        for (i = 0; i < best_count; ++i) {
            const uint8_t *record = input->vdp1_vram + best[i];
            update_clip(&clip, record);
            receipt.command_clips[i] = clip;
            if ((read_le16(record) & 0x000fU) == 10U &&
                !(read_le16(record) & 0xc000U)) {
                origin_x = signed_13(read_le16(record + 12U));
                origin_y = signed_13(read_le16(record + 14U));
                origin_verified = 1;
                if (!receipt.display_origin_verified) {
                    receipt.display_origin_x = origin_x;
                    receipt.display_origin_y = origin_y;
                    receipt.display_origin_verified = 1;
                }
            }
            receipt.command_origin_x[i] = origin_x;
            receipt.command_origin_y[i] = origin_y;
            receipt.command_origin_verified[i] = (uint8_t)origin_verified;
        }
        publish_final_clip(&receipt, &clip);
    }
    receipt.valid = receipt.complete && receipt.display_origin_verified;
    *out_receipt = receipt;
    return receipt.valid;
}

int nexus_v1_vdp1_command_sequence_trace(
    const uint8_t *commands, const uint32_t *offsets, int count,
    Nexus_V1_Vdp1CommandSequenceReceipt *out)
{
    Nexus_V1_Vdp1CommandSequenceReceipt r;
    Nexus_V1_Vdp1CommandClipState clip = {0};
    uint32_t return_address = 0;
    int has_return = 0, origin_x = 0, origin_y = 0, have_origin = 0, i;
    if (!out) return 0;
    memset(&r, 0, sizeof(r));
    r.semantic_admission_blocked = 1;
    if (!commands || !offsets || count <= 0 || count > NEXUS_V1_VDP1_SEQUENCE_MAX_COMMANDS) {
        *out = r; return 0;
    }
    for (i = 0; i < count; ++i) {
        const uint8_t *p = commands + (size_t)i * NEXUS_V1_VDP1_COMMAND_BYTES;
        uint16_t control = read_le16(p), type = control & 15U;
        unsigned mode = (control >> 12U) & 3U;
        uint32_t next;
        if (!valid_offset(offsets[i], NEXUS_V1_VDP1_VRAM_BYTES)) { *out = r; return 0; }
        r.command_byte_offsets[i] = offsets[i];
        update_clip(&clip, p);
        r.command_clips[i] = clip;
        if (!(control & 0xc000U)) {
            if (type <= 7U) ++r.draw_count;
            else if (type == 8U) ++r.user_clip_count;
            else if (type == 9U) ++r.system_clip_count;
            else if (type == 10U) {
                ++r.local_coordinate_count;
                origin_x = signed_13(read_le16(p + 12U));
                origin_y = signed_13(read_le16(p + 14U));
                have_origin = 1;
                if (!r.display_origin_verified) {
                    r.display_origin_x = origin_x; r.display_origin_y = origin_y;
                    r.display_origin_verified = 1;
                }
            }
        }
        r.command_origin_x[i] = origin_x; r.command_origin_y[i] = origin_y;
        r.command_origin_verified[i] = (uint8_t)have_origin;
        if (control & 0x8000U) {
            if (i != count - 1) { *out = r; return 0; }
            r.end_record_verified = 1; break;
        }
        if (mode == 0U) next = (offsets[i] + NEXUS_V1_VDP1_COMMAND_BYTES) & 0x7ffffU;
        else if (mode == 1U) next = ((uint32_t)read_le16(p + 2U) << 3U) & 0x7ffe0U;
        else if (mode == 2U) {
            if (!has_return) {
                return_address = (offsets[i] + NEXUS_V1_VDP1_COMMAND_BYTES) & 0x7ffffU;
                has_return = 1;
            }
            next = ((uint32_t)read_le16(p + 2U) << 3U) & 0x7ffe0U;
        } else {
            next = has_return ? return_address :
                (offsets[i] + NEXUS_V1_VDP1_COMMAND_BYTES) & 0x7ffffU;
            has_return = 0;
        }
        if (i + 1 >= count || offsets[i + 1] != next) { *out = r; return 0; }
    }
    r.start_byte_offset = offsets[0]; r.end_byte_offset = offsets[count - 1];
    publish_final_clip(&r, &clip);
    r.command_count = count; r.command_order_verified = 1;
    r.complete = r.end_record_verified; r.valid = r.complete && r.display_origin_verified;
    *out = r; return r.valid;
}

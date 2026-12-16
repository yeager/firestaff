#include "csb_v1_amiga_enda_playback.h"

#include <string.h>

typedef struct {
    const uint8_t *bytes;
    uint8_t tag0;
    uint8_t tag1;
    uint16_t byte_count;
    uint16_t attribute;
    size_t payload_offset;
    size_t next_offset;
} CSB_V1_AmigaEndaStep;

static uint16_t csb_v1_amiga_enda_playback_u16be(const uint8_t *bytes)
{
    return (uint16_t)(((uint16_t)bytes[0] << 8u) | bytes[1]);
}

static int csb_v1_amiga_enda_playback_step(
    const CSB_V1_AmigaEndaPlayback *playback, size_t offset,
    CSB_V1_AmigaEndaStep *step)
{
    size_t payload_offset;
    uint16_t byte_count;

    if (!playback || !step || offset > playback->size ||
        playback->size - offset < 6u) return 0;
    byte_count = csb_v1_amiga_enda_playback_u16be(
        playback->data + offset + 2u);
    payload_offset = offset + 6u;
    if ((size_t)byte_count > playback->size - payload_offset) return 0;
    step->bytes = playback->data + offset;
    step->tag0 = step->bytes[0];
    step->tag1 = step->bytes[1];
    step->byte_count = byte_count;
    step->attribute = csb_v1_amiga_enda_playback_u16be(step->bytes + 4u);
    step->payload_offset = payload_offset;
    step->next_offset = payload_offset + (size_t)byte_count;
    return 1;
}

int csb_v1_amiga_enda_playback_init(CSB_V1_AmigaEndaPlayback *playback,
                                    const uint8_t *data, size_t size)
{
    CSB_V1_AmigaEndaReceipt inventory;

    if (!playback || !data ||
        csb_v1_amiga_enda_dat_decode(data, size, &inventory) != 0) return 0;
    memset(playback, 0, sizeof(*playback));
    playback->data = data;
    playback->size = size;
    playback->inventory = inventory;
    return 1;
}

int csb_v1_amiga_enda_playback_advance(
    CSB_V1_AmigaEndaPlayback *playback, uint32_t elapsed_vbl,
    CSB_V1_AmigaEndaEvent *event)
{
    size_t control_steps = 0u;

    if (!playback || !playback->data || !event) return -1;
    memset(event, 0, sizeof(*event));
    if (playback->finished) return 0;
    /* No frame has been displayed before the first image. Afterwards keep
     * elapsed time beyond a frame boundary so advance(0) can drain all due
     * frames without stretching the source VBlank schedule. */
    if (playback->clock_started) {
        if (elapsed_vbl > UINT32_MAX - playback->pending_vbl)
            playback->pending_vbl = UINT32_MAX;
        else
            playback->pending_vbl += elapsed_vbl;
    }

    /* Reject hostile loop structures without unbounded work in one host tick.
     * The authentic ENDA stream needs fewer than 500 record transitions. */
    while (control_steps++ < 4096u) {
        CSB_V1_AmigaEndaStep step;
        CSB_V1_AmigaEndaStep child;
        CSB_V1_AmigaEndaStep child_after;
        size_t offset = playback->next_offset;

        if (!csb_v1_amiga_enda_playback_step(playback, offset, &step))
            return -1;
        /* F1204/F1205 call F1227 before setting the new VBlank count.
         * F1181/F1186 still run immediately between presentations. Only the
         * next F1227 must wait for the preceding frame's deadline. */
        if ((step.tag0 == 'E' && step.tag1 == 'N') ||
            (step.tag0 == 'D' && step.tag1 == 'L') ||
            (step.tag0 == 'D' && step.tag1 == 'O')) {
            /* F1199 also waits for the final presentation before returning. */
            if (playback->wait_vbl > playback->pending_vbl) {
                playback->wait_vbl = (uint16_t)(
                    playback->wait_vbl - playback->pending_vbl);
                playback->pending_vbl = 0u;
                return 0;
            }
            playback->pending_vbl -= playback->wait_vbl;
            playback->wait_vbl = 0u;
        }
        playback->next_offset = step.next_offset;

        if (step.tag0 == 'F' && step.tag1 == 'O') {
            if (step.attribute == 0u ||
                playback->loop_depth >= CSB_V1_AMIGA_ENDA_LOOP_DEPTH ||
                !csb_v1_amiga_enda_playback_step(
                    playback, step.next_offset, &child) ||
                !csb_v1_amiga_enda_playback_step(
                    playback, child.next_offset, &child_after)) return -1;
            playback->loops[playback->loop_depth].branch_offset =
                child_after.bytes - playback->data;
            playback->loops[playback->loop_depth].remaining =
                (uint16_t)(step.attribute - 1u);
            ++playback->loop_depth;
            continue;
        }
        if (step.tag0 == 'N' && step.tag1 == 'E') {
            if (playback->loop_depth == 0u) return -1;
            if (playback->loops[playback->loop_depth - 1u].remaining != 0u) {
                --playback->loops[playback->loop_depth - 1u].remaining;
                continue;
            }
            --playback->loop_depth;
            /* F1191 skips the first two records after NE when its loop ends.
             * ENDA's first is the trailing DL and the second is BN. */
            if (!csb_v1_amiga_enda_playback_step(
                    playback, step.next_offset, &child) ||
                !csb_v1_amiga_enda_playback_step(
                    playback, child.next_offset, &child_after)) return -1;
            playback->next_offset = child_after.next_offset;
            continue;
        }
        if (step.tag0 == 'B' && step.tag1 == 'N') {
            if (playback->loop_depth == 0u) return -1;
            playback->next_offset =
                playback->loops[playback->loop_depth - 1u].branch_offset;
            continue;
        }

        event->record_offset = (uint32_t)offset;
        event->payload_offset = (uint32_t)step.payload_offset;
        event->byte_count = step.byte_count;
        event->attribute = step.attribute;

        if (step.tag0 == 'B' && step.tag1 == 'R') {
            event->kind = CSB_V1_AMIGA_ENDA_EVENT_BREAK_CONTROL;
        } else if (step.tag0 == 'P' && step.tag1 == 'L') {
            event->kind = CSB_V1_AMIGA_ENDA_EVENT_PALETTE;
        } else if (step.tag0 == 'E' && step.tag1 == 'N') {
            event->kind = CSB_V1_AMIGA_ENDA_EVENT_BASE_FRAME;
        } else if (step.tag0 == 'D' && step.tag1 == 'L') {
            event->kind = CSB_V1_AMIGA_ENDA_EVENT_DELTA_FRAME;
        } else if (step.tag0 == 'S' && step.tag1 == 'O') {
            uint16_t i;
            if (playback->size - step.payload_offset < 4u ||
                step.attribute == 0u) return -1;
            event->kind = CSB_V1_AMIGA_ENDA_EVENT_SOUND;
            event->left_volume = playback->data[step.payload_offset];
            event->right_volume = playback->data[step.payload_offset + 1u];
            event->period = (int16_t)csb_v1_amiga_enda_playback_u16be(
                playback->data + step.payload_offset + 2u);
            event->sound_data_index = (uint16_t)(step.attribute - 1u);
            for (i = 0u; i < playback->inventory.sound_event_count; ++i) {
                const CSB_V1_AmigaEndaSoundEvent *cue =
                    &playback->inventory.sound_events[i];
                if (cue->record_offset == offset) {
                    event->sample_offset = cue->sample_offset;
                    event->sample_bytes = cue->sample_bytes;
                    break;
                }
            }
            if (i == playback->inventory.sound_event_count) return -1;
        } else if (step.tag0 == 'D' && step.tag1 == 'O') {
            if (step.byte_count != 0u || step.next_offset != playback->size)
                return -1;
            event->kind = CSB_V1_AMIGA_ENDA_EVENT_DONE;
            playback->finished = 1u;
        }

        if (event->kind != CSB_V1_AMIGA_ENDA_EVENT_NONE) {
            if (event->kind == CSB_V1_AMIGA_ENDA_EVENT_BASE_FRAME ||
                event->kind == CSB_V1_AMIGA_ENDA_EVENT_DELTA_FRAME) {
                event->duration_vbl = step.attribute;
                playback->wait_vbl = step.attribute;
                playback->clock_started = 1u;
            }
            return 1;
        }
    }
    return -1;
}

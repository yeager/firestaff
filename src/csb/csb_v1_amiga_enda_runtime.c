#include "csb_v1_amiga_enda_runtime.h"

#include <string.h>

static uint16_t csb_v1_amiga_enda_runtime_u16be(const uint8_t *bytes)
{
    return (uint16_t)(((uint16_t)bytes[0] << 8u) | bytes[1]);
}

static int csb_v1_amiga_enda_runtime_apply_palette(
    CSB_V1_AmigaEndaRuntime *runtime, const uint8_t *data, size_t size,
    const CSB_V1_AmigaEndaEvent *event)
{
    const uint8_t *payload;
    uint16_t color_count;
    uint16_t index;

    if (!runtime || !data || !event ||
        event->payload_offset > size ||
        (size_t)event->byte_count > size - event->payload_offset ||
        event->byte_count < 2u) return 0;
    /* F1181/F1206 update the pending colour registers. F1227 makes
     * them visible with the next EN/DL screen swap after its VBlank wait. */
    if (!runtime->palette_pending) {
        memcpy(runtime->pending_palette_rgb4, runtime->palette_rgb4,
               sizeof(runtime->palette_rgb4));
        runtime->palette_pending = 1;
    }
    payload = data + event->payload_offset;
    color_count = csb_v1_amiga_enda_runtime_u16be(payload);
    if (color_count > 16u ||
        (size_t)event->byte_count != 2u + (size_t)color_count * 4u) {
        return 0;
    }
    for (index = 0u; index < color_count; ++index) {
        const uint8_t *color = payload + 2u + (size_t)index * 4u;
        if (color[0] >= 16u || color[1] >= 16u || color[2] >= 16u ||
            color[3] >= 16u) return 0;
        runtime->pending_palette_rgb4[color[0]][0] = color[1];
        runtime->pending_palette_rgb4[color[0]][1] = color[2];
        runtime->pending_palette_rgb4[color[0]][2] = color[3];
    }
    ++runtime->palette_event_count;
    return 1;
}

static void csb_v1_amiga_enda_runtime_present_palette(
    CSB_V1_AmigaEndaRuntime *runtime)
{
    if (!runtime->palette_pending) return;
    memcpy(runtime->palette_rgb4, runtime->pending_palette_rgb4,
           sizeof(runtime->palette_rgb4));
    runtime->palette_pending = 0;
}

/* The authentic ENDA SO records immediately follow displayed frames.
 * F1186 runs before the next F1227 waits for the frame deadline. */
static int csb_v1_amiga_enda_runtime_dispatch_adjacent_sound(
    CSB_V1_AmigaEndaRuntime *runtime,
    CSB_V1_AmigaEndaSoundCallback play_sound, void *sound_context)
{
    CSB_V1_AmigaEndaPlayback *playback = &runtime->playback;
    while (playback->next_offset <= playback->size &&
           playback->size - playback->next_offset >= 6u &&
           playback->data[playback->next_offset] == 'S' &&
           playback->data[playback->next_offset + 1u] == 'O') {
        CSB_V1_AmigaEndaEvent event;
        if (csb_v1_amiga_enda_playback_advance(playback, 0u, &event) != 1 ||
            event.kind != CSB_V1_AMIGA_ENDA_EVENT_SOUND) return 0;
        ++runtime->sound_event_count;
        if (play_sound) play_sound(sound_context, &event);
    }
    return 1;
}

int csb_v1_amiga_enda_runtime_init(CSB_V1_AmigaEndaRuntime *runtime,
                                   const uint8_t *data, size_t size)
{
    if (!runtime || !data) return 0;
    memset(runtime, 0, sizeof(*runtime));
    if (!csb_v1_amiga_enda_playback_init(&runtime->playback, data, size))
        return 0;
    runtime->initialized = 1;
    return 1;
}

int csb_v1_amiga_enda_runtime_advance(
    CSB_V1_AmigaEndaRuntime *runtime, uint32_t elapsed_vbl,
    CSB_V1_AmigaEndaSoundCallback play_sound, void *sound_context)
{
    uint32_t remaining_vbl = elapsed_vbl;
    uint32_t transitions;

    if (!runtime || !runtime->initialized) return -1;
    if (runtime->finished) return 2;
    for (transitions = 0u;
         transitions < CSB_V1_AMIGA_ENDA_ZERO_DELAY_LIMIT;
         ++transitions) {
        CSB_V1_AmigaEndaEvent event;
        const uint8_t *data = runtime->playback.data;
        size_t size = runtime->playback.size;
        int result = csb_v1_amiga_enda_playback_advance(
            &runtime->playback, remaining_vbl, &event);
        remaining_vbl = 0u;
        if (result < 0) return -1;
        if (result == 0) return 0;

        switch (event.kind) {
        case CSB_V1_AMIGA_ENDA_EVENT_BREAK_CONTROL:
            /* ANIM.C F1180 copies BR.Attribute verbatim. A zero value keeps
             * F1201 from consuming input as an animation break request. */
            runtime->breakable = event.attribute != 0u;
            break;
        case CSB_V1_AMIGA_ENDA_EVENT_PALETTE:
            if (!csb_v1_amiga_enda_runtime_apply_palette(
                    runtime, data, size, &event)) return -1;
            break;
        case CSB_V1_AMIGA_ENDA_EVENT_BASE_FRAME: {
            CSB_V1_AmigaGrf1FrameReceipt frame;
            if (event.payload_offset > size ||
                !csb_v1_amiga_grf1_decode_base(
                    data + event.payload_offset,
                    size - event.payload_offset, runtime->pixels,
                    sizeof(runtime->pixels), &frame) ||
                frame.width != CSB_V1_AMIGA_GRF1_WIDTH ||
                frame.height != CSB_V1_AMIGA_GRF1_HEIGHT ||
                frame.decoded_pixel_count != sizeof(runtime->pixels)) {
                return -1;
            }
            csb_v1_amiga_enda_runtime_present_palette(runtime);
            ++runtime->base_frame_count;
            if (!csb_v1_amiga_enda_runtime_dispatch_adjacent_sound(
                    runtime, play_sound, sound_context)) return -1;
            return 1;
        }
        case CSB_V1_AMIGA_ENDA_EVENT_DELTA_FRAME: {
            CSB_V1_AmigaGrf1DeltaReceipt frame;
            if (event.payload_offset > size ||
                !csb_v1_amiga_grf1_apply_delta(
                    data + event.payload_offset,
                    size - event.payload_offset, runtime->pixels,
                    sizeof(runtime->pixels), &frame) ||
                frame.width != CSB_V1_AMIGA_GRF1_WIDTH ||
                frame.height != CSB_V1_AMIGA_GRF1_HEIGHT ||
                frame.decoded_pixel_count != sizeof(runtime->pixels)) {
                return -1;
            }
            csb_v1_amiga_enda_runtime_present_palette(runtime);
            ++runtime->delta_frame_count;
            if (!csb_v1_amiga_enda_runtime_dispatch_adjacent_sound(
                    runtime, play_sound, sound_context)) return -1;
            return 1;
        }
        case CSB_V1_AMIGA_ENDA_EVENT_SOUND:
            ++runtime->sound_event_count;
            if (play_sound) play_sound(sound_context, &event);
            break;
        case CSB_V1_AMIGA_ENDA_EVENT_DONE:
            runtime->finished = 1;
            return 2;
        case CSB_V1_AMIGA_ENDA_EVENT_NONE:
        default:
            return -1;
        }
    }
    return -1;
}

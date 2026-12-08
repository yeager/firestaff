#include "csb_v1_amiga_enda_dat.h"

#include <string.h>

typedef struct {
    size_t payload_offset;
    size_t record_end;
    uint16_t sample_bytes;
} CSB_V1_AmigaEndaSoundData;

static uint16_t csb_v1_amiga_enda_read_u16be(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8u) | p[1]);
}

int csb_v1_amiga_enda_dat_decode(const uint8_t *data, size_t size,
                                 CSB_V1_AmigaEndaReceipt *out)
{
    CSB_V1_AmigaEndaSoundData sound_data[
        CSB_V1_AMIGA_ENDA_MAX_SOUND_DATA];
    CSB_V1_AmigaEndaReceipt receipt;
    size_t offset = 0u;
    int saw_do = 0;

    if (!data || !out || size < 6u || size > UINT32_MAX) return -1;
    memset(&receipt, 0, sizeof(receipt));
    memset(sound_data, 0, sizeof(sound_data));

    while (offset < size) {
        const uint8_t *step;
        uint16_t byte_count;
        uint16_t attribute;
        size_t payload_offset;
        size_t next_offset;

        if (size - offset < 6u || receipt.record_count == UINT32_MAX) {
            return -1;
        }
        byte_count = csb_v1_amiga_enda_read_u16be(data + offset + 2u);
        attribute = csb_v1_amiga_enda_read_u16be(data + offset + 4u);
        payload_offset = offset + 6u;
        if ((size_t)byte_count > size - payload_offset) return -1;
        step = data + offset;
        next_offset = payload_offset + (size_t)byte_count;

        if (step[0] == 'S' && step[1] == 'D') {
            CSB_V1_AmigaEndaSoundData *sample;
            if (receipt.sound_data_count >=
                    CSB_V1_AMIGA_ENDA_MAX_SOUND_DATA || byte_count < 2u) {
                return -1;
            }
            sample = &sound_data[receipt.sound_data_count++];
            sample->payload_offset = payload_offset;
            sample->record_end = next_offset;
            sample->sample_bytes = csb_v1_amiga_enda_read_u16be(
                data + payload_offset);
            if ((size_t)sample->sample_bytes >
                    (size_t)byte_count - 2u) {
                return -1;
            }
        } else if (step[0] == 'D' && step[1] == 'L') {
            if (receipt.delta_count == UINT32_MAX) return -1;
            ++receipt.delta_count;
        } else if (step[0] == 'F' && step[1] == 'O') {
            if (receipt.for_loop_count == UINT16_MAX) return -1;
            if (receipt.for_loop_count == 0u) {
                receipt.first_for_loop_attribute = attribute;
                receipt.first_for_loop_offset = (uint32_t)offset;
            }
            ++receipt.for_loop_count;
        } else if (step[0] == 'S' && step[1] == 'O') {
            CSB_V1_AmigaEndaSoundEvent *event;
            const CSB_V1_AmigaEndaSoundData *sound;
            uint16_t sound_index;
            if (receipt.sound_event_count >=
                    CSB_V1_AMIGA_ENDA_MAX_SOUND_EVENTS ||
                attribute == 0u || attribute > receipt.sound_data_count ||
                size - payload_offset < 4u) {
                return -1;
            }
            sound_index = (uint16_t)(attribute - 1u);
            sound = &sound_data[sound_index];
            event = &receipt.sound_events[receipt.sound_event_count++];
            event->record_offset = (uint32_t)offset;
            event->preceding_delta_count = receipt.delta_count;
            event->sample_offset = (uint32_t)(sound->payload_offset + 2u);
            event->sample_bytes = sound->sample_bytes;
            event->sound_data_index = sound_index;
            /* F1186 reads SO_DATA from step+sizeof(ANIMSTEP), regardless of
             * ByteCount. For ENDA's zero-length SO steps these bytes are the
             * next DL record's tag and ByteCount, exactly as on the source. */
            event->left_volume = data[payload_offset];
            event->right_volume = data[payload_offset + 1u];
            event->period = (int16_t)csb_v1_amiga_enda_read_u16be(
                data + payload_offset + 2u);
            if ((size_t)event->sample_bytes >
                sound->record_end - event->sample_offset) {
                return -1;
            }
        }

        ++receipt.record_count;
        if (step[0] == 'D' && step[1] == 'O') {
            if (byte_count != 0u || next_offset != size) return -1;
            receipt.ended_with_do = 1u;
            saw_do = 1;
            break;
        }
        offset = next_offset;
    }
    if (!saw_do) return -1;
    *out = receipt;
    return 0;
}

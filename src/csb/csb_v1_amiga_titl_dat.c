#include "csb_v1_amiga_titl_dat.h"
#include "redmcsb_amiga_graphic_expand.h"

#include <stdlib.h>
#include <string.h>

/* ReDMCSB APPA.C:51-53 invokes SWSH followed by ANIM with FTL_TITL.  The
 * Amiga TITL.DAT item order and VBL durations below are independently
 * catalogued by Greatstone's CSB Amiga 3.1 EN/FR/GE extraction. */

static uint16_t csb_v1_rd16be(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static int csb_v1_amiga_titl_take_record(const uint8_t *data, size_t size,
                                         size_t *offset,
                                         char first_tag, char second_tag,
                                         const uint8_t **payload,
                                         uint16_t *payload_size)
{
    size_t at = *offset;
    uint16_t length;

    if (size - at < 4u || data[at] != (uint8_t)first_tag ||
        data[at + 1u] != (uint8_t)second_tag) {
        return -1;
    }
    length = csb_v1_rd16be(data + at + 2u);
    at += 4u;
    if ((size_t)length > size - at) {
        return -1;
    }
    if (size - at < (size_t)length + 2u) {
        return -1;
    }
    *payload = data + at;
    *payload_size = length;
    /* ANIMSTEP's ByteCount starts after its attribute word. The two final
     * bytes below therefore complete that body; they are not a separate
     * record trailer. ReDMCSB ANIM.C F1179 advances by sizeof(ANIMSTEP) +
     * ByteCount, exactly to this next record boundary. */
    *offset = at + length + 2u;
    return 0;
}

int csb_v1_amiga_titl_dat_decode(const uint8_t *data, size_t size,
                                 CSB_V1_AmigaTitlSchedule *out)
{
    const uint8_t *payload;
    uint16_t payload_size;
    size_t offset = 0u;
    uint32_t total;
    uint16_t i;

    if (!data || !out) {
        return -1;
    }
    memset(out, 0, sizeof(*out));

    if (csb_v1_amiga_titl_take_record(data, size, &offset,
                                      'A', 'N', &payload, &payload_size) != 0 ||
        payload_size != 8u ||
        csb_v1_rd16be(payload + 2u) != CSB_V1_AMIGA_TITL_WIDTH ||
        csb_v1_rd16be(payload + 4u) != CSB_V1_AMIGA_TITL_HEIGHT ||
        csb_v1_rd16be(payload + 6u) != CSB_V1_AMIGA_TITL_BIT_DEPTH) {
        return -1;
    }

    if (csb_v1_amiga_titl_take_record(data, size, &offset,
                                      'P', 'L', &payload, &payload_size) != 0 ||
        payload_size != 66u) {
        return -1;
    }
    if (csb_v1_amiga_titl_take_record(data, size, &offset,
                                      'E', 'N', &payload, &payload_size) != 0 ||
        payload_size < 2u) {
        return -1;
    }

    total = csb_v1_rd16be(payload);
    out->initial_duration_vbl = (uint16_t)total;
    for (i = 0u; i < CSB_V1_AMIGA_TITL_DELTA_COUNT; ++i) {
        if (csb_v1_amiga_titl_take_record(data, size, &offset,
                                          'D', 'L',
                                          &payload, &payload_size) != 0 ||
            payload_size < 2u) {
            return -1;
        }
        out->delta_durations_vbl[i] = csb_v1_rd16be(payload);
        total += out->delta_durations_vbl[i];
    }
    if (csb_v1_amiga_titl_take_record(data, size, &offset,
                                      'D', 'O', &payload, &payload_size) != 0 ||
        payload_size != 0u || offset != size) {
        return -1;
    }

    out->width = CSB_V1_AMIGA_TITL_WIDTH;
    out->height = CSB_V1_AMIGA_TITL_HEIGHT;
    out->bit_depth = CSB_V1_AMIGA_TITL_BIT_DEPTH;
    out->delta_count = CSB_V1_AMIGA_TITL_DELTA_COUNT;
    out->total_duration_vbl = total;
    return 0;
}

int csb_v1_amiga_titl_dat_decode_palette(const uint8_t *data, size_t size,
                                         CSB_V1_AmigaTitlPalette *out)
{
    const uint8_t *payload;
    uint16_t payload_size;
    uint16_t color_count;
    uint16_t index;
    size_t offset = 0u;

    if (!data || !out ||
        csb_v1_amiga_titl_take_record(data, size, &offset,
                                      'A', 'N', &payload, &payload_size) != 0 ||
        payload_size != 8u ||
        csb_v1_amiga_titl_take_record(data, size, &offset,
                                      'P', 'L', &payload, &payload_size) != 0 ||
        payload_size < 2u || payload_size > 66u) {
        return -1;
    }
    /* ReDMCSB ANIM.C F1181 sees PL_DATA at the byte after Attribute. Its
     * ByteCount body includes the final two bytes immediately before EN. */
    color_count = csb_v1_rd16be(payload + 2u);
    if (color_count > 16u || (size_t)color_count * 4u + 2u != payload_size) {
        return -1;
    }
    memset(out, 0, sizeof(*out));
    for (index = 0u; index < color_count; ++index) {
        const uint8_t *color = payload + 4u + (size_t)index * 4u;
        if (color[0] >= 16u || color[1] >= 16u || color[2] >= 16u ||
            color[3] >= 16u) {
            return -1;
        }
        out->rgb4[color[0]][0] = color[1];
        out->rgb4[color[0]][1] = color[2];
        out->rgb4[color[0]][2] = color[3];
    }
    out->color_count = color_count;
    return 0;
}

/* ReDMCSB EXPAND.C F0466, built by GRF1.C for MEDIA619_A31E_A31M, expands
 * this command stream into four planar words.  The base EN destination is
 * cleared by ANIM.C F1219, so writing the resulting colour index directly
 * produces the same indexed pixels without host-created source data. */
/* The native F0466 expander owns both EN and DL command semantics.
 * EN starts cleared, while DL retains pixels skipped by transparent runs. */
static int csb_v1_amiga_grf1_expand(
    const uint8_t *stream, size_t stream_size, uint8_t *pixels, size_t capacity,
    int clear, uint16_t *width, uint16_t *height, size_t *consumed)
{
    size_t header = 0u;
    const size_t total = CSB_V1_AMIGA_GRF1_WIDTH * CSB_V1_AMIGA_GRF1_HEIGHT;
    if (!stream || !pixels || capacity < total) return 0;
    while (header + 2u <= stream_size &&
           stream[header] == 0xffu && stream[header + 1u] == 0x81u)
        header += 2u;
    if (header + 4u > stream_size ||
        csb_v1_rd16be(stream + header) != CSB_V1_AMIGA_GRF1_WIDTH ||
        csb_v1_rd16be(stream + header + 2u) != CSB_V1_AMIGA_GRF1_HEIGHT)
        return 0;
    if (clear) memset(pixels, 0, total);
    return redmcsb_amiga_graphic_apply(stream, stream_size, pixels, capacity,
                                       width, height, consumed);
}

int csb_v1_amiga_grf1_decode_base(
    const uint8_t *stream, size_t stream_size, uint8_t *pixels,
    size_t capacity, CSB_V1_AmigaGrf1FrameReceipt *out)
{
    CSB_V1_AmigaGrf1FrameReceipt result = {0};
    if (out) memset(out, 0, sizeof(*out));
    if (!csb_v1_amiga_grf1_expand(stream, stream_size, pixels, capacity, 1,
            &result.width, &result.height, &result.source_bytes_consumed))
        return 0;
    result.decoded_pixel_count =
        CSB_V1_AMIGA_GRF1_WIDTH * CSB_V1_AMIGA_GRF1_HEIGHT;
    if (out) *out = result;
    return 1;
}

int csb_v1_amiga_titl_dat_decode_initial_frame(
    const uint8_t *data, size_t size, uint8_t *indexed_pixels,
    size_t indexed_pixel_capacity, CSB_V1_AmigaTitlFrameReceipt *out)
{
    const uint8_t *payload;
    uint16_t payload_size;
    size_t offset = 0u;

    if (out) memset(out, 0, sizeof(*out));
    if (!data || !indexed_pixels ||
        csb_v1_amiga_titl_take_record(data, size, &offset,
                                      'A', 'N', &payload, &payload_size) != 0 ||
        payload_size != 8u ||
        csb_v1_amiga_titl_take_record(data, size, &offset,
                                      'P', 'L', &payload, &payload_size) != 0 ||
        payload_size != 66u ||
        csb_v1_amiga_titl_take_record(data, size, &offset,
                                      'E', 'N', &payload, &payload_size) != 0 ||
        payload_size < 4u) {
        return 0;
    }
    /* F1204 passes only the address after ANIMSTEP to the GRF1 expander;
     * unlike the ANIM reader, it does not pass ByteCount.  The final EN
     * command therefore deliberately consumes six bytes that begin the
     * following DL record before reaching the 320x200 destination limit.
     * Keep the whole TITL.DAT tail available, while still validating EN's
     * declared record above.  ReDMCSB ANIM.C F1182 / EXPAND.C F0466. */
    return csb_v1_amiga_grf1_decode_base(payload + 2u,
                                          size - (size_t)((payload + 2u) - data),
                                          indexed_pixels,
                                          indexed_pixel_capacity, out);
}

int csb_v1_amiga_grf1_apply_delta(
    const uint8_t *stream, size_t stream_size, uint8_t *pixels,
    size_t capacity, CSB_V1_AmigaGrf1DeltaReceipt *out)
{
    CSB_V1_AmigaGrf1DeltaReceipt result = {0};
    if (out) memset(out, 0, sizeof(*out));
    if (!csb_v1_amiga_grf1_expand(stream, stream_size, pixels, capacity, 0,
            &result.width, &result.height, &result.source_bytes_consumed))
        return 0;
    result.decoded_pixel_count =
        CSB_V1_AMIGA_GRF1_WIDTH * CSB_V1_AMIGA_GRF1_HEIGHT;
    if (out) *out = result;
    return 1;
}

int csb_v1_amiga_titl_dat_apply_delta(
    const uint8_t *data, size_t size, uint16_t delta_index,
    uint8_t *indexed_pixels, size_t indexed_pixel_capacity,
    CSB_V1_AmigaTitlDeltaReceipt *out)
{
    const uint8_t *payload;
    uint16_t payload_size;
    size_t offset = 0u;
    uint16_t index;
    uint8_t *working_pixels;
    int decoded;

    if (out) memset(out, 0, sizeof(*out));
    if (!data || !indexed_pixels ||
        indexed_pixel_capacity < CSB_V1_AMIGA_TITL_WIDTH * CSB_V1_AMIGA_TITL_HEIGHT ||
        delta_index >= CSB_V1_AMIGA_TITL_DELTA_COUNT ||
        csb_v1_amiga_titl_take_record(data, size, &offset,
                                      'A', 'N', &payload, &payload_size) != 0 ||
        csb_v1_amiga_titl_take_record(data, size, &offset,
                                      'P', 'L', &payload, &payload_size) != 0 ||
        csb_v1_amiga_titl_take_record(data, size, &offset,
                                      'E', 'N', &payload, &payload_size) != 0) {
        return 0;
    }
    for (index = 0u; index <= delta_index; ++index) {
        if (csb_v1_amiga_titl_take_record(data, size, &offset,
                                          'D', 'L', &payload,
                                          &payload_size) != 0 ||
            payload_size < 6u) {
            return 0;
        }
    }
    /* ANIM.C F1205 first prepares a separate draw buffer. Mirror that
     * ownership here: an incomplete source stream may not partially alter
     * the caller's displayed frame. This matters for final DL, whose F1177
     * file allocation has no documented zero-filled tail. */
    working_pixels = (uint8_t *)malloc(CSB_V1_AMIGA_TITL_WIDTH *
                                       CSB_V1_AMIGA_TITL_HEIGHT);
    if (!working_pixels) return 0;
    memcpy(working_pixels, indexed_pixels,
           CSB_V1_AMIGA_TITL_WIDTH * CSB_V1_AMIGA_TITL_HEIGHT);
    decoded = csb_v1_amiga_grf1_apply_delta(
            payload + 2u, size - (size_t)((payload + 2u) - data),
            working_pixels, CSB_V1_AMIGA_TITL_WIDTH *
                            CSB_V1_AMIGA_TITL_HEIGHT, out);
    if (!decoded) {
        free(working_pixels);
        return 0;
    }
    memcpy(indexed_pixels, working_pixels,
           CSB_V1_AMIGA_TITL_WIDTH * CSB_V1_AMIGA_TITL_HEIGHT);
    free(working_pixels);
    if (out) {
        out->delta_index = delta_index;
        out->duration_vbl = csb_v1_rd16be(payload);
    }
    return 1;
}

int csb_v1_amiga_appb_decode_language_selection(
    const uint8_t *data, size_t size, uint8_t *indexed_pixels,
    size_t indexed_pixel_capacity, CSB_V1_AmigaAppbSelectionReceipt *out)
{
    CSB_V1_AmigaTitlDeltaReceipt frame;
    size_t color;

    if (out) memset(out, 0, sizeof(*out));
    if (!data || !indexed_pixels ||
        size < CSB_V1_AMIGA_APPB_SELECTION_END_OFFSET ||
        indexed_pixel_capacity < CSB_V1_AMIGA_TITL_WIDTH *
                                 CSB_V1_AMIGA_TITL_HEIGHT) {
        return 0;
    }
    /* SWITCH.C F1288 clears the selection bitmap before invoking GRF1_05.
     * The delta-style decoder faithfully implements its transparent skips,
     * which leave that cleared source destination untouched. */
    memset(indexed_pixels, 0, CSB_V1_AMIGA_TITL_WIDTH *
                              CSB_V1_AMIGA_TITL_HEIGHT);
    if (!csb_v1_amiga_grf1_apply_delta(
            data + CSB_V1_AMIGA_APPB_SELECTION_BITMAP_OFFSET,
            size - CSB_V1_AMIGA_APPB_SELECTION_BITMAP_OFFSET,
            indexed_pixels, indexed_pixel_capacity, &frame)) {
        return 0;
    }
    if (out) {
        memset(out->rgb4, 0, sizeof(out->rgb4));
        for (color = 1u; color < 16u; ++color) {
            /* The executable aligns its final two palette rows to a word.
             * Retain the observed A31M storage gap rather than pretending
             * the compiler emitted a packed host structure. SWITCHDA.C's
             * G3300 is the source declaration. */
            const size_t at = color < 14u
                ? CSB_V1_AMIGA_APPB_SELECTION_PALETTE_OFFSET +
                      (color - 1u) * 4u
                : 0x0d0u + (color - 14u) * 4u;
            if (at + 4u > size || data[at] != color ||
                (data[at + 1u] & 0x0fu) != 0u ||
                (data[at + 2u] & 0x0fu) != 0u ||
                (data[at + 3u] & 0x0fu) != 0u) {
                return 0;
            }
            out->rgb4[color][0] = (uint8_t)(data[at + 1u] >> 4u);
            out->rgb4[color][1] = (uint8_t)(data[at + 2u] >> 4u);
            out->rgb4[color][2] = (uint8_t)(data[at + 3u] >> 4u);
        }
        out->width = frame.width;
        out->height = frame.height;
        out->source_bytes_consumed = frame.source_bytes_consumed;
    }
    return 1;
}

int csb_v1_amiga_a35m_appb_decode_language_selection(
    const uint8_t *data, size_t size, uint8_t *indexed_pixels,
    size_t indexed_pixel_capacity, CSB_V1_AmigaAppbSelectionReceipt *out)
{
    enum {
        CSB_V1_A35M_APPB_PALETTE_OFFSET = 0x0deu,
        CSB_V1_A35M_APPB_SELECTION_OFFSET = 0x122u
    };
    CSB_V1_AmigaTitlDeltaReceipt frame;
    size_t color;

    if (out) memset(out, 0, sizeof(*out));
    if (!data || !indexed_pixels ||
        size < CSB_V1_A35M_APPB_SELECTION_OFFSET + 5u ||
        indexed_pixel_capacity < CSB_V1_AMIGA_TITL_WIDTH *
                                 CSB_V1_AMIGA_TITL_HEIGHT) {
        return 0;
    }
    /* ReDMCSB SWITCHDA.C (MEDIA742_A35M) declares G3300 immediately before
     * G3301. SWITCH.C F1288 installs G3300 then calls VDEO_05/F0466 with
     * G3301. The generic Amiga F0466 command semantics are preserved by the
     * source-locked GRF1 decoder above; do not feed this program image into
     * A31M's APPB envelope decoder. */
    for (color = 0u; color < 16u; ++color) {
        const size_t at = color < 12u
            ? CSB_V1_A35M_APPB_PALETTE_OFFSET + color * 4u
            : 0x110u + (color - 12u) * 4u;
        if (at + 4u > size || data[at] != color ||
            (data[at + 1u] & 0x0fu) != 0u ||
            (data[at + 2u] & 0x0fu) != 0u ||
            (data[at + 3u] & 0x0fu) != 0u) {
            return 0;
        }
        if (out) {
            out->rgb4[color][0] = (uint8_t)(data[at + 1u] >> 4u);
            out->rgb4[color][1] = (uint8_t)(data[at + 2u] >> 4u);
            out->rgb4[color][2] = (uint8_t)(data[at + 3u] >> 4u);
        }
    }
    memset(indexed_pixels, 0, CSB_V1_AMIGA_TITL_WIDTH *
                              CSB_V1_AMIGA_TITL_HEIGHT);
    if (!csb_v1_amiga_grf1_apply_delta(
            data + CSB_V1_A35M_APPB_SELECTION_OFFSET,
            size - CSB_V1_A35M_APPB_SELECTION_OFFSET, indexed_pixels,
            indexed_pixel_capacity, &frame)) {
        return 0;
    }
    if (out) {
        out->width = frame.width;
        out->height = frame.height;
        out->source_bytes_consumed = frame.source_bytes_consumed;
    }
    return 1;
}

int csb_v1_amiga_appb_blit_language_choice(
    const uint8_t *data, size_t size, int a35m, unsigned int language_index,
    uint8_t *pixels, size_t capacity)
{
    /* SWITCHDA.C G3305/G3306 orders French, English, German. SWITCH.C
     * F1288 expands the selected bitmap and blits it without transparency. */
    static const size_t offsets[2][3] = {
        {0x0db2u, 0x0dc4u, 0x0f04u},
        {0x4056u, 0x4070u, 0x4118u}
    };
    static const unsigned int option_for_language[3] = {1u, 0u, 2u};
    static const unsigned int zones[2][3][4] = {
        {{68u, 28u, 62u, 44u}, {68u, 79u, 62u, 44u}, {68u, 130u, 62u, 44u}},
        {{138u, 136u, 32u, 23u}, {122u, 62u, 32u, 23u}, {194u, 91u, 32u, 23u}}
    };
    uint8_t bitmap[62u * 44u] = {0};
    unsigned int option, x, y, width, height;
    uint16_t decoded_width, decoded_height;
    size_t offset;

    if (!data || !pixels || capacity < 320u * 200u || language_index > 2u ||
        (a35m != 0 && a35m != 1)) return 0;
    option = option_for_language[language_index];
    offset = offsets[a35m][option];
    x = zones[a35m][option][0];
    y = zones[a35m][option][1];
    width = zones[a35m][option][2];
    height = zones[a35m][option][3];
    if (offset >= size || !redmcsb_amiga_graphic_apply(
            data + offset, size - offset, bitmap, sizeof(bitmap),
            &decoded_width, &decoded_height, NULL) ||
        decoded_width != width || decoded_height != height) return 0;
    for (unsigned int row = 0u; row < height; ++row)
        memcpy(pixels + (y + row) * 320u + x, bitmap + row * width, width);
    return 1;
}

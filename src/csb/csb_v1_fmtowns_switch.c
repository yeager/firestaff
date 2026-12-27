#include "csb_v1_fmtowns_switch.h"

#include <string.h>

void csb_v1_fmtowns_switch_palette_rgb8(
    const CSB_V1_FmtownsSwitchColor palette[16], uint8_t rgb8[256][3])
{
    unsigned i;
    for (i = 0u; i < 256u; ++i) {
        const CSB_V1_FmtownsSwitchColor *c = &palette[i & 15u];
        /* F2261 writes the six-bit components to EGB. The F31 switch
         * display captured in Tsugaru uses the high four bits, expanded
         * to the host's eight-bit channels. */
        rgb8[i][0] = (uint8_t)(((c->red6 >> 2u) & 15u) * 17u);
        rgb8[i][1] = (uint8_t)(((c->green6 >> 2u) & 15u) * 17u);
        rgb8[i][2] = (uint8_t)(((c->blue6 >> 2u) & 15u) * 17u);
    }
}

/* ReDMCSB SWITCHDA.C, MEDIA670_F31E_F31J data declarations. These are the
 * compressed stream lengths in the retail executable, not replacement art. */
static const size_t k_switch_resource_bytes[6] = {
    499u, 315u, 698u, 304u, 108u, 7314u
};
static const uint16_t k_switch_widths[6] = {
    51u, 42u, 62u, 55u, 55u, 320u
};
static const uint16_t k_switch_heights[6] = {
    38u, 40u, 39u, 31u, 31u, 200u
};
static const uint16_t k_switch_button_x[CSB_FMTOWNS_SWITCH_BUTTON_COUNT] = {
    52u, 57u, 47u, 50u
};
static const uint16_t k_switch_button_y[CSB_FMTOWNS_SWITCH_BUTTON_COUNT] = {
    15u, 59u, 105u, 150u
};

/* ReDMCSB SWITCHDA.C G8172_, selected as C26_SWITCH by SWITCH.C F0694.
 * These bytes are solely an identity signature: published colours always
 * come from the original executable after this exact sequence is found. */
static const uint8_t k_switch_c26_signature[17u * 4u] = {
    0x00u, 0x00u, 0x00u, 0x00u, 0x01u, 0x00u, 0x00u, 0x14u,
    0x02u, 0x00u, 0x00u, 0x1cu, 0x03u, 0x00u, 0x00u, 0x24u,
    0x04u, 0x00u, 0x00u, 0x34u, 0x05u, 0x00u, 0x18u, 0x2cu,
    0x06u, 0x00u, 0x24u, 0x28u, 0x07u, 0x1cu, 0x14u, 0x0cu,
    0x08u, 0x3fu, 0x3fu, 0x00u, 0x09u, 0x14u, 0x14u, 0x14u,
    0x0au, 0x20u, 0x20u, 0x20u, 0x0bu, 0x28u, 0x28u, 0x28u,
    0x0cu, 0x28u, 0x1cu, 0x14u, 0x0du, 0x3fu, 0x00u, 0x00u,
    0x0eu, 0x28u, 0x08u, 0x08u, 0x0fu, 0x3fu, 0x30u, 0x28u,
    0xffu, 0x00u, 0x00u, 0x00u
};

static uint16_t read_le16(const uint8_t *bytes)
{
    return (uint16_t)(bytes[0] | ((uint16_t)bytes[1] << 8u));
}

static uint32_t fnv1a32(const uint8_t *bytes, size_t byte_count)
{
    uint32_t hash = 2166136261u;
    size_t index;
    for (index = 0u; index < byte_count; ++index) {
        hash ^= bytes[index];
        hash *= 16777619u;
    }
    return hash;
}

static int find_c26_palette(const uint8_t *bytes, size_t byte_count,
                            size_t before_offset, size_t *out_offset)
{
    size_t offset;
    if (!bytes || !out_offset || before_offset > byte_count ||
        before_offset < sizeof(k_switch_c26_signature))
        return 0;
    for (offset = before_offset - sizeof(k_switch_c26_signature); ; --offset) {
        if (memcmp(bytes + offset, k_switch_c26_signature,
                   sizeof(k_switch_c26_signature)) == 0) {
            *out_offset = offset;
            return 1;
        }
        if (offset == 0u) break;
    }
    return 0;
}

static int aligned_after(const uint8_t *bytes, size_t byte_count,
                         size_t offset, size_t resource_bytes,
                         uint16_t expected_width, uint16_t expected_height,
                         size_t *out_offset)
{
    size_t padding;
    if (!bytes || !out_offset || offset > byte_count ||
        resource_bytes > byte_count - offset) return 0;
    offset += resource_bytes;
    for (padding = 0u; padding <= 3u && offset + padding + 4u <= byte_count;
         ++padding) {
        if (padding != 0u && bytes[offset + padding - 1u] != 0u) break;
        if (read_le16(bytes + offset + padding) == expected_width &&
            read_le16(bytes + offset + padding + 2u) == expected_height) {
            *out_offset = offset + padding;
            return 1;
        }
    }
    return 0;
}

static int decode_resource(const uint8_t *bytes, size_t byte_count,
                           size_t offset, size_t resource_bytes,
                           uint16_t width, uint16_t height,
                           uint8_t *pixels, size_t pixel_capacity,
                           CSB_V1_FmtownsItemDecodeReceipt *out)
{
    if (!bytes || offset > byte_count || resource_bytes > byte_count - offset ||
        !pixels || pixel_capacity < (size_t)width * height) return 0;
    if (!csb_v1_fmtowns_img2_decode(bytes + offset, resource_bytes,
                                    width, height, pixels, pixel_capacity, out))
        return 0;
    return out && out->stream_bytes_consumed == resource_bytes &&
           out->pixel_count == (size_t)width * height;
}

int csb_v1_fmtowns_switch_parse(const uint8_t *executable,
                                size_t executable_size,
                                CSB_V1_FmtownsSwitchReceipt *out)
{
    size_t candidate;
    uint8_t pixels[CSB_FMTOWNS_SWITCH_PIXELS];

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!executable || executable_size < 16000u) return 0;

    /* The P3 executable contains unrelated 320x200 streams. Require the
     * exact F2279 registration sequence immediately preceding G4167/G4168. */
    for (candidate = 0u; candidate + k_switch_resource_bytes[0] < executable_size;
         ++candidate) {
        size_t offsets[7];
        size_t index;
        CSB_V1_FmtownsItemDecodeReceipt decoded[7];
        int matches = 1;

        if (read_le16(executable + candidate) != k_switch_widths[0] ||
            read_le16(executable + candidate + 2u) != k_switch_heights[0])
            continue;
        offsets[0] = candidate;
        for (index = 0u; index < 6u; ++index) {
            size_t next;
            if (read_le16(executable + offsets[index]) != k_switch_widths[index] ||
                read_le16(executable + offsets[index] + 2u) != k_switch_heights[index] ||
                !decode_resource(executable, executable_size, offsets[index],
                                 k_switch_resource_bytes[index],
                                 k_switch_widths[index], k_switch_heights[index],
                                 pixels, sizeof(pixels), &decoded[index]) ||
                !aligned_after(executable, executable_size, offsets[index],
                               k_switch_resource_bytes[index],
                               index == 5u ? 320u : k_switch_widths[index + 1u],
                               index == 5u ? 200u : k_switch_heights[index + 1u],
                               &next)) {
                matches = 0;
                break;
            }
            offsets[index + 1u] = next;
        }
        if (!matches || read_le16(executable + offsets[6]) != 320u ||
            read_le16(executable + offsets[6] + 2u) != 200u ||
            !decode_resource(executable, executable_size, offsets[6], 6541u,
                             320u, 200u, pixels, sizeof(pixels), &decoded[6]))
            continue;

        out->valid = 1;
        out->executable_fnv1a = fnv1a32(executable, executable_size);
        if (!find_c26_palette(executable, executable_size, candidate,
                              &out->palette_offset)) {
            memset(out, 0, sizeof(*out));
            return 0;
        }
        out->palette_byte_count = sizeof(k_switch_c26_signature);
        for (index = 0u; index < 16u; ++index) {
            size_t palette_entry = out->palette_offset + index * 4u;
            out->palette[index].red6 = executable[palette_entry + 1u];
            out->palette[index].green6 = executable[palette_entry + 2u];
            out->palette[index].blue6 = executable[palette_entry + 3u];
        }
        out->japanese_page_offset = offsets[5];
        out->japanese_page_byte_count = k_switch_resource_bytes[5];
        out->english_page_offset = offsets[6];
        out->english_page_byte_count = 6541u;
        out->japanese_page = decoded[5];
        out->english_page = decoded[6];
        for (index = 0u; index < CSB_FMTOWNS_SWITCH_BUTTON_COUNT; ++index) {
            out->buttons[index].x = k_switch_button_x[index];
            out->buttons[index].y = k_switch_button_y[index];
            out->buttons[index].width = k_switch_widths[index];
            out->buttons[index].height = k_switch_heights[index];
            out->buttons[index].source_offset = offsets[index];
            out->buttons[index].source_byte_count = k_switch_resource_bytes[index];
            out->buttons[index].image = decoded[index];
        }
        out->language_buttons[CSB_FMTOWNS_SWITCH_JAPANESE] = out->buttons[3];
        out->language_buttons[CSB_FMTOWNS_SWITCH_ENGLISH] = out->buttons[3];
        out->language_buttons[CSB_FMTOWNS_SWITCH_ENGLISH].source_offset =
            offsets[4];
        out->language_buttons[CSB_FMTOWNS_SWITCH_ENGLISH].source_byte_count =
            k_switch_resource_bytes[4];
        out->language_buttons[CSB_FMTOWNS_SWITCH_ENGLISH].image = decoded[4];
        return 1;
    }
    return 0;
}

int csb_v1_fmtowns_switch_decode_page(const uint8_t *executable,
                                      size_t executable_size,
                                      const CSB_V1_FmtownsSwitchReceipt *receipt,
                                      CSB_V1_FmtownsSwitchLanguage language,
                                      uint8_t *out_pixels,
                                      size_t out_pixel_capacity,
                                      CSB_V1_FmtownsItemDecodeReceipt *out)
{
    size_t offset;
    size_t byte_count;
    if (!receipt || !receipt->valid ||
        (language != CSB_FMTOWNS_SWITCH_JAPANESE &&
         language != CSB_FMTOWNS_SWITCH_ENGLISH)) return 0;
    offset = language == CSB_FMTOWNS_SWITCH_JAPANESE
                 ? receipt->japanese_page_offset : receipt->english_page_offset;
    byte_count = language == CSB_FMTOWNS_SWITCH_JAPANESE
                     ? receipt->japanese_page_byte_count : receipt->english_page_byte_count;
    return decode_resource(executable, executable_size, offset, byte_count,
                           CSB_FMTOWNS_SWITCH_WIDTH, CSB_FMTOWNS_SWITCH_HEIGHT,
                           out_pixels, out_pixel_capacity, out);
}

int csb_v1_fmtowns_switch_compose_page(
    const uint8_t *executable, size_t executable_size,
    const CSB_V1_FmtownsSwitchReceipt *receipt,
    CSB_V1_FmtownsSwitchLanguage language, uint8_t *out_pixels,
    size_t out_pixel_capacity)
{
    CSB_V1_FmtownsItemDecodeReceipt page;
    /* SWITCH.C main expands the page with F2280. F2279 only registers
     * button bounds. The button bitmaps are drawn after a hit. */
    return csb_v1_fmtowns_switch_decode_page(executable, executable_size,
        receipt, language, out_pixels, out_pixel_capacity, &page);
}

int csb_v1_fmtowns_switch_draw_button(
    const uint8_t *executable, size_t executable_size,
    const CSB_V1_FmtownsSwitchReceipt *receipt,
    CSB_V1_FmtownsSwitchLanguage language, unsigned index,
    uint8_t *pixels, size_t pixel_capacity)
{
    uint8_t button_pixels[62u * 40u];
    const CSB_V1_FmtownsSwitchButton *button;
    CSB_V1_FmtownsItemDecodeReceipt decoded;
    size_t row;
    if (!receipt || !receipt->valid || !pixels ||
        pixel_capacity < CSB_FMTOWNS_SWITCH_PIXELS ||
        index >= CSB_FMTOWNS_SWITCH_BUTTON_COUNT ||
        (language != CSB_FMTOWNS_SWITCH_JAPANESE &&
         language != CSB_FMTOWNS_SWITCH_ENGLISH)) return 0;
    button = index == 3u ? &receipt->language_buttons[language]
                         : &receipt->buttons[index];
    if (!button->width || !button->height ||
        (uint32_t)button->x + button->width > CSB_FMTOWNS_SWITCH_WIDTH ||
        (uint32_t)button->y + button->height > CSB_FMTOWNS_SWITCH_HEIGHT ||
        (size_t)button->width * button->height > sizeof(button_pixels) ||
        !decode_resource(executable, executable_size, button->source_offset,
                         button->source_byte_count, button->width, button->height,
                         button_pixels, sizeof(button_pixels), &decoded)) return 0;
    for (row = 0u; row < button->height; ++row) {
        memcpy(pixels + ((size_t)button->y + row) * CSB_FMTOWNS_SWITCH_WIDTH + button->x,
               button_pixels + row * button->width, button->width);
    }
    return 1;
}

int csb_v1_fmtowns_switch_route_click(const CSB_V1_FmtownsSwitchReceipt *receipt,
                                      CSB_V1_FmtownsSwitchLanguage language,
                                      int16_t x, int16_t y,
                                      int left_button_down,
                                      CSB_V1_FmtownsSwitchInputReceipt *out)
{
    size_t index;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!receipt || !receipt->valid || !left_button_down ||
        (language != CSB_FMTOWNS_SWITCH_JAPANESE &&
         language != CSB_FMTOWNS_SWITCH_ENGLISH)) return 0;
    for (index = 0u; index < CSB_FMTOWNS_SWITCH_BUTTON_COUNT; ++index) {
        const CSB_V1_FmtownsSwitchButton *button = &receipt->buttons[index];
        uint32_t right = (uint32_t)button->x + button->width - 1u;
        uint32_t bottom = (uint32_t)button->y + button->height - 1u;
        if (x < (int16_t)button->x || y < (int16_t)button->y ||
            (uint32_t)x > right || (uint32_t)y > bottom) continue;
        out->valid = 1;
        out->button_index = (uint8_t)index;
        if (index == 3u) {
            out->action = CSB_FMTOWNS_SWITCH_ACTION_TOGGLE_LANGUAGE;
            return 1;
        }
        out->source_exit_status = (uint8_t)(index + 1u +
            (language == CSB_FMTOWNS_SWITCH_ENGLISH ? 3u : 0u));
        out->action = (CSB_V1_FmtownsSwitchAction)(index + 1u);
        return 1;
    }
    return 0;
}

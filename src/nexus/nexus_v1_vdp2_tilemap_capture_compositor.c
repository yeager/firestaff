#include "nexus_v1_vdp2_tilemap_capture_compositor.h"
#include "nexus_v1_vdp2_scene_compositor.h"

#include <string.h>
#include <stdlib.h>

static uint16_t read_be16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8U) | p[1]);
}

/* The title stores signed offsets as words before writing the 9-bit
 * VDP2 registers. Both the bus value and its sign extension are valid. */
static int color_offset_word_valid(uint16_t value)
{
    return (value & 0xfe00U) == 0U || (value & 0xff00U) == 0xff00U;
}

static uint16_t read_le16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[1] << 8U) | p[0]);
}

static uint16_t read_vram16_ordered(
    const uint8_t *p, Nexus_V1_SaturnVdp2RegisterByteOrder byte_order)
{
    /* The Mednafen review candidate preserves Saturn bus order explicitly;
     * older Firestaff fixtures remain readable through the little-endian
     * compatibility branch selected by the register receipt. */
    return byte_order == NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_LITTLE
        ? read_le16(p) : read_be16(p);
}

static int vdp2_register_score(const uint8_t *registers, int little)
{
    uint16_t tvmd = little ? read_le16(registers) : read_be16(registers);
    uint16_t bgon = little ? read_le16(registers + 0x20U) :
        read_be16(registers + 0x20U);
    uint16_t chctla = little ? read_le16(registers + 0x28U) :
        read_be16(registers + 0x28U);
    int score = 0;

    if ((tvmd & 0x8000U) != 0U) score += 3;
    if ((bgon & 0x001fU) != 0U) score += 4;
    if ((bgon & ~0x1f3fU) == 0U) score += 1;
    if ((bgon & 0x0002U) != 0U) {
        score += 2;
        if ((chctla & 0x0200U) != 0U) score += 1;
    }
    return score;
}

static uint16_t read_register16(const uint8_t *registers, size_t offset)
{
    uint16_t big = read_be16(registers);
    uint16_t little = read_le16(registers);

    /* Real captures use Saturn's TVMD display-enable bit 0x8000. Keep the
     * older 0x0080 fixture witness as a compatibility serialization. A
     * big-endian 0x0080 TVMD must stay big-endian; otherwise the little-endian
     * probe below reverses every subsequent VDP2 register. */
    if (big == 0x0080U)
        return read_be16(registers + offset);
    if (big != 0x0080U && little == 0x0080U)
        return read_le16(registers + offset);
    return vdp2_register_score(registers, 1) >=
        vdp2_register_score(registers, 0)
        ? read_le16(registers + offset) : read_be16(registers + offset);
}

static uint16_t read_register16_ordered(
    const uint8_t *registers, size_t offset,
    Nexus_V1_SaturnVdp2RegisterByteOrder order)
{
    if (order == NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG)
        return read_be16(registers + offset);
    if (order == NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_LITTLE)
        return read_le16(registers + offset);
    return read_register16(registers, offset);
}

static uint8_t expand5(uint16_t value, unsigned shift)
{
    uint8_t result = (uint8_t)(((value >> shift) & 0x1fU) << 3U);
    return (uint8_t)(result | (result >> 5U));
}

static uint32_t cram_to_rgba_ordered(
    const uint8_t *entry, Nexus_V1_SaturnVdp2RegisterByteOrder byte_order)
{
    uint16_t value = byte_order == NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_LITTLE
        ? read_le16(entry) : read_be16(entry);
    return UINT32_C(0xff000000) |
        ((uint32_t)expand5(value, 0U) << 16U) |
        ((uint32_t)expand5(value, 5U) << 8U) |
        (uint32_t)expand5(value, 10U);
}

int nexus_v1_vdp2_capture_composite_nbg1_tilemap(
    Nexus_Framebuffer *framebuffer,
    const Nexus_V1_Vdp2TilemapCaptureInput *input,
    Nexus_V1_Vdp2TilemapCaptureReceipt *out_receipt)
{
    Nexus_V1_Vdp2TilemapCaptureReceipt receipt;
    uint16_t bgon;
    uint16_t chctla;
    uint16_t pncn1;
    uint16_t craofa;
    int bpp;
    int map_bytes;
    int x;
    int y;

    memset(&receipt, 0, sizeof(receipt));
    if (!out_receipt) return 0;
    if (!framebuffer || !input || !input->capture_name_table ||
        !input->capture_character_generator || !input->capture_cram ||
        !input->vdp2_registers || !input->source_name_table ||
        !input->source_character_generator || !input->source_cram ||
        input->map_columns <= 0 || input->map_rows <= 0 ||
        input->map_columns > 1024 || input->map_rows > 1024 ||
        input->source_tile_x != 0 || input->source_tile_y != 0 ||
        input->destination_x < 0 || input->destination_y < 0 ||
        input->destination_x > NEXUS_FB_W ||
        input->destination_y > NEXUS_FB_H ||
        input->map_columns * 8 > NEXUS_FB_W - input->destination_x ||
        input->map_rows * 8 > NEXUS_FB_H - input->destination_y ||
        input->vdp2_registers_size < (int)NEXUS_V1_VDP2_TILEMAP_REGISTERS_BYTES ||
        input->capture_cram_size != 4096 || input->source_cram_size != 4096 ||
        input->capture_name_table_size != input->map_columns * input->map_rows * 4 ||
        input->source_name_table_size != input->map_columns * input->map_rows * 4 ||
        input->capture_character_generator_size <= 0 ||
        input->source_character_generator_size !=
            input->capture_character_generator_size) {
        *out_receipt = receipt;
        return 0;
    }
    if (!input->source_hash_verified ||
        !input->original_saturn_capture_verified ||
        !input->transparent_index_zero_verified) {
        *out_receipt = receipt;
        return 0;
    }

    map_bytes = input->map_columns * input->map_rows * 4;
    bgon = read_register16_ordered(input->vdp2_registers,
                                   NEXUS_V1_VDP2_TILEMAP_BGON_OFFSET,
                                   input->register_byte_order);
    chctla = read_register16_ordered(input->vdp2_registers,
                                     NEXUS_V1_VDP2_TILEMAP_CHCTLA_OFFSET,
                                     input->register_byte_order);
    pncn1 = read_register16_ordered(input->vdp2_registers,
                                    NEXUS_V1_VDP2_TILEMAP_PNCN1_OFFSET,
                                    input->register_byte_order);
    craofa = read_register16_ordered(input->vdp2_registers,
                                     NEXUS_V1_VDP2_TILEMAP_CRAOFA_OFFSET,
                                     input->register_byte_order);
    /* CHCTLA bit 9 is NBG1 bitmap enable; clear means tilemap. Bit 8 is
     * 8x8/16x16 character size; only 8x8 is admitted by this bounded lane. */
    bpp = ((chctla >> 12U) & 3U) == 0U ? 4 :
        (((chctla >> 12U) & 3U) == 1U ? 8 : 0);
    if ((bgon & 0x0002U) == 0U || (chctla & 0x0200U) != 0U ||
        (chctla & 0x0100U) != 0U || bpp == 0 ||
        (pncn1 & 0x8000U) != 0U || ((craofa >> 4U) & 7U) != 0U ||
        memcmp(input->capture_name_table, input->source_name_table,
               (size_t)map_bytes) != 0 ||
        memcmp(input->capture_character_generator,
               input->source_character_generator,
               (size_t)input->capture_character_generator_size) != 0 ||
        memcmp(input->capture_cram, input->source_cram, 4096U) != 0) {
        *out_receipt = receipt;
        return 0;
    }
    receipt.layer_registers_verified = 1;
    receipt.nbg1_tilemap_mode = 1;
    receipt.pnd_size_two_words = 1;
    receipt.colour_code_4_or_8bpp = 1;
    receipt.name_table_span_join_verified = 1;
    receipt.character_generator_span_join_verified = 1;
    receipt.cram_span_join_verified = 1;
    receipt.original_saturn_capture_verified = 1;
    receipt.bits_per_pixel = bpp;
    receipt.destination_x = input->destination_x;
    receipt.destination_y = input->destination_y;
    receipt.map_columns = input->map_columns;
    receipt.map_rows = input->map_rows;
    for (x = 0; x < 256; ++x)
        framebuffer->palette[x] = cram_to_rgba_ordered(
            input->source_cram + x * 2, input->register_byte_order);

    for (y = 0; y < input->map_rows; ++y) {
        for (x = 0; x < input->map_columns; ++x) {
            int map_offset = (y * input->map_columns + x) * 4;
            uint16_t attr = read_vram16_ordered(
                input->source_name_table + map_offset,
                input->register_byte_order);
            uint16_t charno = read_vram16_ordered(
                input->source_name_table + map_offset + 2,
                input->register_byte_order);
            int palno = attr & 0x7f;
            int hflip = (attr & 0x4000U) != 0U;
            int vflip = (attr & 0x8000U) != 0U;
            int pcco = bpp == 4 ? palno * 16 : (palno * 16) & ~255;
            int tile_bytes = bpp == 4 ? 32 : 64;
            /* Saturn/Ymir character numbers advance in 32-byte units in
             * both color modes; an 8bpp tile reads 64 bytes from that base
             * and can overlap the next character number. */
            uint32_t cg_offset = ((uint32_t)(charno & 0x7fffU) << 5U) &
                UINT32_C(0x7ffff);
            int py;
            if ((input->source_character_generator_size <
                    (int)NEXUS_V1_SATURN_VDP2_VRAM_BYTES &&
                 cg_offset + (uint32_t)tile_bytes >
                    (uint32_t)input->source_character_generator_size) ||
                pcco + ((1 << bpp) - 1) >= 256) {
                *out_receipt = (Nexus_V1_Vdp2TilemapCaptureReceipt){0};
                return 0;
            }
            ++receipt.tiles_decoded;
            for (py = 0; py < 8; ++py) {
                int sy = vflip ? 7 - py : py;
                int px;
                for (px = 0; px < 8; ++px) {
                    int sx = hflip ? 7 - px : px;
                    uint8_t index;
                    if (bpp == 4) {
                        uint32_t pixel_offset = (cg_offset +
                            (uint32_t)sy * 4U + (uint32_t)(sx / 2)) &
                            UINT32_C(0x7ffff);
                        uint8_t packed = input->source_character_generator[
                            pixel_offset];
                        index = (uint8_t)((sx & 1) == 0 ? packed >> 4 : packed & 0xf);
                    } else {
                        uint32_t pixel_offset = (cg_offset +
                            (uint32_t)sy * 8U + (uint32_t)sx) &
                            UINT32_C(0x7ffff);
                        index = input->source_character_generator[pixel_offset];
                    }
                    if (index == 0U) {
                        ++receipt.transparent_pixels;
                        continue;
                    }
                    framebuffer->color_buffer[(input->destination_y + y * 8 + py) *
                        NEXUS_FB_W + input->destination_x + x * 8 + px] =
                        (uint8_t)(pcco + index);
                    ++receipt.written_pixels;
                }
            }
        }
    }
    receipt.valid = receipt.written_pixels > 0;
    receipt.renderer_permitted = receipt.valid;
    *out_receipt = receipt;
    return receipt.valid;
}

int nexus_v1_vdp2_capture_replay_runtime_frame_nbg1_tilemap(
    Nexus_Framebuffer *framebuffer,
    const uint8_t *capture_bytes, size_t capture_byte_count,
    unsigned int frame_index,
    const Nexus_V1_Vdp2RuntimeTilemapBinding *binding,
    Nexus_V1_Vdp2TilemapCaptureReceipt *out_receipt)
{
    Nexus_V1_SaturnRuntimeCaptureFrameReceipt frame;
    Nexus_V1_Vdp2TilemapCaptureInput input;
    int map_bytes;

    memset(&frame, 0, sizeof(frame));
    memset(&input, 0, sizeof(input));
    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!framebuffer || !binding || !binding->source_name_table ||
        !binding->source_character_generator ||
        !binding->source_cram ||
        binding->capture_character_generator_size <= 0 ||
        binding->map_columns <= 0 || binding->map_rows <= 0 ||
        !nexus_v1_saturn_runtime_capture_frame(
            capture_bytes, capture_byte_count, frame_index, &frame) ||
        !frame.valid || !frame.vdp2_vram || !frame.vdp2_cram ||
        !frame.vdp2_registers || frame.vdp2_cram_size != 4096U ||
        frame.vdp2_register_size < NEXUS_V1_VDP2_TILEMAP_REGISTERS_BYTES) {
        return 0;
    }
    map_bytes = binding->map_columns * binding->map_rows * 4;
    if (binding->map_columns > 1024 || binding->map_rows > 1024 ||
        binding->source_name_table_size != map_bytes ||
        binding->capture_name_table_offset > frame.vdp2_vram_size ||
        (size_t)map_bytes > frame.vdp2_vram_size -
            binding->capture_name_table_offset ||
        binding->capture_character_generator_offset > frame.vdp2_vram_size ||
        (size_t)binding->capture_character_generator_size >
            frame.vdp2_vram_size - binding->capture_character_generator_offset ||
        binding->source_character_generator_size !=
            binding->capture_character_generator_size) return 0;
    input.capture_name_table = frame.vdp2_vram +
        binding->capture_name_table_offset;
    input.capture_name_table_size = map_bytes;
    input.capture_character_generator = frame.vdp2_vram +
        binding->capture_character_generator_offset;
    input.capture_character_generator_size =
        binding->capture_character_generator_size;
    input.capture_cram = frame.vdp2_cram;
    input.capture_cram_size = (int)frame.vdp2_cram_size;
    input.vdp2_registers = frame.vdp2_registers;
    input.vdp2_registers_size = (int)frame.vdp2_register_size;
    {
        Nexus_V1_SaturnVdp2RegisterReceipt registers;
        if (!nexus_v1_saturn_runtime_capture_vdp2_register_receipt(
                &frame, &registers) || !registers.valid) return 0;
        input.register_byte_order = registers.byte_order;
    }
    input.source_name_table = binding->source_name_table;
    input.source_name_table_size = binding->source_name_table_size;
    input.source_character_generator = binding->source_character_generator;
    input.source_character_generator_size =
        binding->source_character_generator_size;
    input.source_cram = binding->source_cram;
    input.source_cram_size = binding->source_cram_size;
    input.map_columns = binding->map_columns;
    input.map_rows = binding->map_rows;
    input.source_tile_x = binding->source_tile_x;
    input.source_tile_y = binding->source_tile_y;
    input.destination_x = binding->destination_x;
    input.destination_y = binding->destination_y;
    input.source_hash_verified = binding->source_hash_verified;
    input.original_saturn_capture_verified = 1;
    input.transparent_index_zero_verified =
        binding->transparent_index_zero_verified;
    return nexus_v1_vdp2_capture_composite_nbg1_tilemap(
        framebuffer, &input, out_receipt);
}

int nexus_v1_vdp2_capture_decode_runtime_frame_nbg1_tilemap(
    Nexus_Framebuffer *framebuffer,
    const uint8_t *capture_bytes, size_t capture_byte_count,
    unsigned int frame_index,
    int source_x, int source_y, int width, int height,
    int destination_x, int destination_y,
    Nexus_V1_SaturnRuntimeCaptureFrameReceipt *out_frame_receipt,
    Nexus_V1_SaturnVdp2RegisterReceipt *out_register_receipt,
    Nexus_V1_Vdp2TilemapCaptureReceipt *out_receipt)
{
    Nexus_V1_SaturnRuntimeCaptureFrameReceipt frame;
    Nexus_V1_SaturnVdp2RegisterReceipt registers;
    Nexus_V1_Vdp2TilemapCaptureReceipt receipt;
    uint16_t pncn1;
    uint16_t plsz;
    uint16_t mpofn;
    uint16_t map_a;
    uint16_t map_b;
    uint16_t map_offset;
    int bpp;
    int x;
    int y;
    uint8_t visited_tiles[64 * 64] = {0};

    memset(&frame, 0, sizeof(frame));
    memset(&registers, 0, sizeof(registers));
    memset(&receipt, 0, sizeof(receipt));
    receipt.capture_only = 1;
    if (out_frame_receipt) *out_frame_receipt = frame;
    if (out_register_receipt) *out_register_receipt = registers;
    if (out_receipt) *out_receipt = receipt;
    if (!framebuffer || !capture_bytes ||
        source_x < 0 || source_y < 0 || width <= 0 || height <= 0 ||
        source_x > 512 || source_y > 512 ||
        width > 512 - source_x || height > 512 - source_y ||
        destination_x < 0 || destination_y < 0 ||
        destination_x > NEXUS_FB_W || destination_y > NEXUS_FB_H ||
        width > NEXUS_FB_W - destination_x ||
        height > NEXUS_FB_H - destination_y ||
        !nexus_v1_saturn_runtime_capture_frame(
            capture_bytes, capture_byte_count, frame_index, &frame) ||
        !frame.valid || !frame.vdp2_vram || !frame.vdp2_cram ||
        !frame.vdp2_registers ||
        frame.vdp2_vram_size != NEXUS_V1_SATURN_VDP2_VRAM_BYTES ||
        frame.vdp2_cram_size != NEXUS_V1_SATURN_VDP2_CRAM_BYTES ||
        frame.vdp2_register_size < NEXUS_V1_VDP2_TILEMAP_REGISTERS_BYTES ||
        !nexus_v1_saturn_runtime_capture_vdp2_register_receipt(
            &frame, &registers) || !registers.valid ||
        !registers.nbg1_enabled || registers.nbg1_bitmap_mode ||
        registers.nbg1_16x16_character_mode ||
        registers.nbg1_colour_code > 1) {
        if (out_frame_receipt) *out_frame_receipt = frame;
        if (out_register_receipt) *out_register_receipt = registers;
        return 0;
    }
    pncn1 = read_register16_ordered(frame.vdp2_registers, 0x32U,
                                    registers.byte_order);
    plsz = read_register16_ordered(frame.vdp2_registers, 0x3aU,
                                   registers.byte_order);
    mpofn = read_register16_ordered(frame.vdp2_registers, 0x3cU,
                                    registers.byte_order);
    map_a = read_register16_ordered(frame.vdp2_registers, 0x44U,
                                    registers.byte_order) & 0x3fU;
    map_b = read_register16_ordered(frame.vdp2_registers, 0x46U,
                                    registers.byte_order) & 0x3fU;
    map_offset = (mpofn >> 4U) & 7U;
    bpp = registers.nbg1_colour_code == 0 ? 4 : 8;
    /* This is the smallest fully specified Mednafen TileFetcher lane:
     * PNDSize=0, CharSize=0, PlaneSize=0 and identical A/B maps. */
    if ((pncn1 & 0x8000U) != 0U || (plsz & 0x000cU) != 0U ||
        map_a != map_b || map_a >= 0x20U) {
        if (out_frame_receipt) *out_frame_receipt = frame;
        if (out_register_receipt) *out_register_receipt = registers;
        return 0;
    }
    receipt.valid = 1;
    receipt.capture_only = 1;
    receipt.layer_registers_verified = 1;
    receipt.nbg1_tilemap_mode = 1;
    receipt.pnd_size_two_words = 1;
    receipt.colour_code_4_or_8bpp = 1;
    receipt.original_saturn_capture_verified = 1;
    receipt.bits_per_pixel = bpp;
    receipt.destination_x = destination_x;
    receipt.destination_y = destination_y;
    receipt.map_columns = 64;
    receipt.map_rows = 64;
    for (x = 0; x < 256; ++x)
        framebuffer->palette[x] = cram_to_rgba_ordered(
            frame.vdp2_cram + x * 2, registers.byte_order);
    for (y = 0; y < height; ++y) {
        for (x = 0; x < width; ++x) {
            int tile_x = source_x + x + registers.nbg1_scroll_x;
            int tile_y = source_y + y + registers.nbg1_scroll_y;
            int map_index = ((tile_y >> 3) & 0x3f) * 64 +
                ((tile_x >> 3) & 0x3f);
            /* Match the bounded TileFetcher address derivation mirrored by
             * scripts/analyze_nexus_vdp2_composition.py::
             * visible_character_spans (name_word wrap and byte conversion). */
            uint32_t name_word_address =
                ((((uint32_t)map_offset << 6U) + map_a) << 13U) +
                (uint32_t)map_index * 2U;
            uint32_t map_address =
                (name_word_address & 0x3ffffU) * 2U;
            uint16_t attr = read_vram16_ordered(
                frame.vdp2_vram + map_address, registers.byte_order);
            uint16_t charno = read_vram16_ordered(
                frame.vdp2_vram + map_address + 2U, registers.byte_order);
            int palno = attr & 0x7f;
            uint32_t char_address = ((uint32_t)charno << 5U) & 0x7ffffU;
            int px = tile_x & 7;
            int py = tile_y & 7;
            uint8_t index;
            int palette_index;
            int destination;
            if ((attr & 0x4000U) != 0U) px = 7 - px;
            if ((attr & 0x8000U) != 0U) py = 7 - py;
            if (bpp == 4) {
                uint32_t pixel_address = (char_address +
                    (uint32_t)py * 4U + (uint32_t)(px / 2)) & 0x7ffffU;
                uint8_t packed = frame.vdp2_vram[pixel_address];
                index = (uint8_t)((px & 1) == 0 ? packed >> 4 : packed & 0xf);
                palette_index = palno * 16 + index;
            } else {
                uint32_t pixel_address = (char_address +
                    (uint32_t)py * 8U + (uint32_t)px) & 0x7ffffU;
                index = frame.vdp2_vram[pixel_address];
                palette_index = ((palno * 16) & ~255) + index;
            }
            destination = (destination_y + y) * NEXUS_FB_W +
                destination_x + x;
            if (!visited_tiles[map_index]) {
                visited_tiles[map_index] = 1U;
                ++receipt.tiles_decoded;
            }
            if (index == 0U) {
                ++receipt.transparent_pixels;
            } else {
                framebuffer->color_buffer[destination] = (uint8_t)palette_index;
                ++receipt.written_pixels;
            }
        }
    }
    receipt.renderer_permitted = 0;
    if (out_frame_receipt) *out_frame_receipt = frame;
    if (out_register_receipt) *out_register_receipt = registers;
    if (out_receipt) *out_receipt = receipt;
    return 1;
}

static uint32_t ymir_rgb555_shift(uint16_t value);

/* Normal backgrounds with 8x8 characters, two-word PNDs and 1x1 pages per plane.
 * Match Ymir's plane selection before reducing coordinates to a page. */
typedef struct { uint32_t base[4]; unsigned cell_shift, plane_size, two_words; } NormalMapBases;
typedef struct { unsigned x, y, dx, dy; } NormalScroll;

static NormalScroll normal_scroll(const uint8_t *registers,
    Nexus_V1_SaturnVdp2RegisterByteOrder order, unsigned start)
{
    NormalScroll s;
    s.x = ((read_register16_ordered(registers, start, order) & 0x7ffU) << 8U) |
        (read_register16_ordered(registers, start + 2U, order) >> 8U);
    s.y = ((read_register16_ordered(registers, start + 4U, order) & 0x7ffU) << 8U) |
        (read_register16_ordered(registers, start + 6U, order) >> 8U);
    s.dx = ((read_register16_ordered(registers, start + 8U, order) & 7U) << 8U) |
        (read_register16_ordered(registers, start + 10U, order) >> 8U);
    s.dy = ((read_register16_ordered(registers, start + 12U, order) & 7U) << 8U) |
        (read_register16_ordered(registers, start + 14U, order) >> 8U);
    return s;
}

static NormalMapBases normal_map_bases(const uint8_t *registers,
    Nexus_V1_SaturnVdp2RegisterByteOrder order, unsigned map_register,
    unsigned offset_shift, unsigned cell_shift, unsigned plane_size, unsigned two_words)
{
    NormalMapBases maps;
    uint16_t offset = read_register16_ordered(registers, 0x3cU, order);
    unsigned plane;
    maps.cell_shift = cell_shift;
    maps.plane_size = plane_size;
    maps.two_words = two_words;
    for (plane = 0; plane < 4U; ++plane) {
        uint16_t pair = read_register16_ordered(registers, map_register + (plane & 2U), order);
        unsigned map = (pair >> ((plane & 1U) ? 8U : 0U)) & 0x3fU;
        uint32_t index = ((((uint32_t)(offset >> offset_shift) & 7U) << 6U) | map);
        unsigned mask = two_words ? (cell_shift ? 0xffU : 0x3fU) :
                                    (cell_shift ? 0x1ffU : 0x7fU);
        if (plane_size == 1U) mask &= ~1U;
        if (plane_size == 3U) mask &= ~3U;
        maps.base[plane] = ((index & mask) << ((cell_shift ? 11U : 13U) + two_words)) & 0x7ffffU;
    }
    return maps;
}

static uint32_t normal_name_address(const NormalMapBases *maps, unsigned x, unsigned y)
{
    unsigned plane_x = maps->plane_size & 1U, plane_y = maps->plane_size >> 1U;
    unsigned plane = ((x >> (9U + plane_x)) & 1U) |
                     (((y >> (9U + plane_y)) & 1U) << 1U);
    unsigned page = ((x >> 9U) & plane_x) | (((y >> 9U) & plane_y) << 1U);
    unsigned bits = 6U - maps->cell_shift;
    unsigned mask = (1U << bits) - 1U;
    unsigned tile = (((y >> (3U + maps->cell_shift)) & mask) << bits) |
                    ((x >> (3U + maps->cell_shift)) & mask);
    return (maps->base[plane] + (page << ((maps->cell_shift ? 11U : 13U) + maps->two_words)) +
            (tile << (1U + maps->two_words))) & UINT32_C(0x7ffff);
}

typedef struct { unsigned attr, character; } NormalPattern;

static NormalPattern normal_pattern(const uint8_t *vram, uint32_t address,
    Nexus_V1_SaturnVdp2RegisterByteOrder order, unsigned pncn,
    unsigned cell_shift, unsigned bpp)
{
    NormalPattern p;
    unsigned word = read_vram16_ordered(vram + address, order);
    if (!(pncn & 0x8000U)) {
        p.attr = word;
        p.character = read_vram16_ordered(vram + ((address + 2U) & 0x7ffffU), order) & 0x7fffU;
    } else {
        unsigned ext = (pncn >> 14U) & 1U;
        unsigned start = 2U * (cell_shift + ext);
        unsigned base_mask = (1U << (10U + 2U * ext)) - 1U;
        p.character = ((word & base_mask) << (2U * cell_shift)) |
            (((pncn & 31U) >> start) << (10U + start));
        if (cell_shift) p.character |= pncn & 3U;
        p.character &= 0x7fffU;
        p.attr = (pncn & 0x0300U) << 4U;
        if (!ext) p.attr |= (word & 0x0c00U) << 4U;
        if (bpp == 4U) p.attr |= ((word >> 12U) & 15U) | ((pncn >> 1U) & 0x70U);
        else p.attr |= (word >> 8U) & 0x70U;
    }
    return p;
}

/* Two-word character names address 32-byte cells. A 16x16 pattern has
 * four cells, and 8bpp cells occupy two consecutive address units. */
static uint8_t normal_character_pixel(const uint8_t *vram, unsigned charno,
    unsigned attr, unsigned x, unsigned y, unsigned cell_shift, unsigned bpp)
{
    unsigned size = 8U << cell_shift;
    unsigned px = x & (size - 1U), py = y & (size - 1U);
    unsigned cell, address, value;
    if (attr & 0x4000U) px = size - 1U - px;
    if (attr & 0x8000U) py = size - 1U - py;
    cell = (px >> 3U) + 2U * (py >> 3U);
    address = (((charno + (cell << (bpp == 8U ? 1U : 0U))) << 5U) +
        (py & 7U) * (bpp == 8U ? 8U : 4U) +
        ((px & 7U) >> (bpp == 8U ? 0U : 1U))) & 0x7ffffU;
    value = vram[address];
    return (uint8_t)(bpp == 8U ? value : ((px & 1U) ? value & 15U : value >> 4U));
}

static int decode_verified_nbg2_tilemap_plane(
    Nexus_V1_Vdp2CapturePlane *plane,
    const uint8_t *vdp2_vram, size_t vdp2_vram_size,
    const uint8_t *vdp2_cram, size_t vdp2_cram_size,
    const uint8_t *vdp2_registers, size_t vdp2_registers_size,
    Nexus_V1_SaturnVdp2RegisterByteOrder register_byte_order,
    int display_state_verified, int original_ymir_capture_verified,
    Nexus_V1_Vdp2Nbg2CapturePlaneReceipt *out_receipt)
{
    Nexus_V1_Vdp2Nbg2CapturePlaneReceipt receipt;
    uint16_t bgon;
    uint16_t chctlb;
    uint16_t pncnc;
    uint16_t plsz;
    uint16_t craofa;
    uint16_t ramctl;
    uint32_t cram_mode;
    uint32_t map_base;
    NormalMapBases maps;
    unsigned int y, x, scroll_x, scroll_y;

    memset(&receipt, 0, sizeof(receipt));
    receipt.capture_only = 1;
    receipt.name_table_vram_offset = -1;
    if (out_receipt) *out_receipt = receipt;
    if (!plane || !vdp2_vram || !vdp2_cram || !vdp2_registers ||
        vdp2_vram_size != NEXUS_V1_SATURN_VDP2_VRAM_BYTES ||
        vdp2_cram_size != NEXUS_V1_SATURN_VDP2_CRAM_BYTES ||
        vdp2_registers_size < 0x100U ||
        register_byte_order == NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_UNKNOWN ||
        !display_state_verified) return 0;
#define NBG2_REG(offset) read_register16_ordered( \
        vdp2_registers, (offset), register_byte_order)
    bgon = NBG2_REG(0x20U);
    chctlb = NBG2_REG(0x2aU);
    pncnc = NBG2_REG(0x34U);
    plsz = NBG2_REG(0x3aU);
    craofa = NBG2_REG(NEXUS_V1_VDP2_TILEMAP_CRAOFA_OFFSET);
    ramctl = NBG2_REG(NEXUS_V1_VDP2_TILEMAP_RAMCTL_OFFSET);
    cram_mode = (ramctl >> 12U) & 3U;
    if (NBG2_REG(0x00U) != 0x8000U || !(bgon & 4U) || (bgon & ~7U) || (NBG2_REG(0x22U) & 4U) ||
        (chctlb & ~1U) != 0x0002U || (pncnc && (!(pncnc & 0x8000U) || (pncnc & ~0xc3ffU))) || cram_mode >= 2U ||
        ((plsz >> 4U) & 3U) == 2U) {
        if (out_receipt) *out_receipt = receipt;
        return 0;
    }
    /* The map base returned in the receipt is the unscrolled plane A base. */
    maps = normal_map_bases(vdp2_registers, register_byte_order, 0x48U, 8U,
                            chctlb & 1U, (plsz >> 4U) & 3U, !(pncnc & 0x8000U));
    map_base = maps.base[0];
    scroll_x = NBG2_REG(0x90U) & 0x7ffU;
    scroll_y = NBG2_REG(0x92U) & 0x7ffU;
    memset(plane, 0, sizeof(*plane));
    receipt.registers_verified = 1;
    receipt.original_ymir_capture_verified = original_ymir_capture_verified ? 1 : 0;
    receipt.nbg2_tilemap_mode = 1;
    receipt.pnd_size_two_words = 1;
    receipt.colour_code_256 = 1;
    receipt.name_table_vram_offset = (int)map_base;
    receipt.map_page_columns = receipt.map_page_rows = 64 >> maps.cell_shift;
    receipt.visible_columns = (int)((NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH + (scroll_x & ((8U << maps.cell_shift) - 1U)) + (8U << maps.cell_shift) - 1U) / (8U << maps.cell_shift));
    receipt.visible_rows = (int)((NEXUS_V1_VDP2_NBG2_CAPTURE_HEIGHT + (scroll_y & ((8U << maps.cell_shift) - 1U)) + (8U << maps.cell_shift) - 1U) / (8U << maps.cell_shift));
    for (y = 0U; y < NEXUS_V1_VDP2_NBG2_CAPTURE_HEIGHT; ++y) {
        for (x = 0U; x < NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH; ++x) {
            unsigned int sx = x + scroll_x, sy = y + scroll_y;
            uint32_t map_offset = normal_name_address(&maps, sx, sy);
            NormalPattern pattern = normal_pattern(vdp2_vram, map_offset,
                register_byte_order, pncnc, maps.cell_shift, 8U);
            unsigned attr = pattern.attr;
            uint32_t cram_index;
            uint8_t index;
            size_t destination = (size_t)y *
                NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH + x;
            index = normal_character_pixel(vdp2_vram, pattern.character, attr,
                                          sx, sy, maps.cell_shift, 8U);
            plane->index_buffer[destination] = index;
            if (index == 0U) {
                ++receipt.transparent_pixels;
            } else {
                /* Ymir's Palette256 path combines PND palette bits with the
                 * dot index, then wraps by the active CRAM word mode. */
                cram_index = ((((uint32_t)craofa >> 8U & 7U) << 8U) +
                    (((uint32_t)(attr & 0x70U) << 4U) | index)) &
                    (cram_mode == 0U ? 0x3ffU : 0x7ffU);
                plane->rgba_buffer[destination] = ymir_rgb555_shift(
                    read_vram16_ordered(
                        vdp2_cram + (size_t)cram_index * 2U,
                        register_byte_order));
                ++receipt.written_pixels;
            }
        }
    }
    receipt.tiles_decoded = receipt.visible_columns * receipt.visible_rows;
    receipt.valid = 1;
    receipt.renderer_permitted = 0;
    if (out_receipt) *out_receipt = receipt;
#undef NBG2_REG
    return 1;
}

int nexus_v1_vdp2_capture_decode_ymir_nbg2_tilemap_plane(
    Nexus_V1_Vdp2CapturePlane *plane,
    const uint8_t *vram, size_t vram_size,
    const uint8_t *cram, size_t cram_size,
    const uint8_t *registers, size_t registers_size,
    Nexus_V1_SaturnVdp2RegisterByteOrder order,
    int original_ymir_capture_verified,
    Nexus_V1_Vdp2Nbg2CapturePlaneReceipt *receipt)
{
    return decode_verified_nbg2_tilemap_plane(plane, vram, vram_size, cram, cram_size,
        registers, registers_size, order, original_ymir_capture_verified,
        original_ymir_capture_verified, receipt);
}

int nexus_v1_vdp2_scene_decode_nbg2(Nexus_V1_Vdp2CapturePlane *plane,
    const Nexus_V1_Vdp2SceneInput *input, Nexus_V1_Vdp2Nbg2CapturePlaneReceipt *receipt)
{
    if (!input) return 0;
    return decode_verified_nbg2_tilemap_plane(plane, input->vram, input->vram_size,
        input->cram, input->cram_size, input->registers, input->registers_size,
        NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG, input->display_state_verified, 0, receipt);
}


static int decode_verified_nbg0_bitmap_plane(
    Nexus_V1_Vdp2CapturePlane *plane,
    const uint8_t *vdp2_vram, size_t vdp2_vram_size,
    const uint8_t *vdp2_cram, size_t vdp2_cram_size,
    const uint8_t *vdp2_registers, size_t vdp2_registers_size,
    Nexus_V1_SaturnVdp2RegisterByteOrder register_byte_order,
    int display_state_verified, int original_ymir_capture_verified,
    Nexus_V1_Vdp2Nbg0CapturePlaneReceipt *out_receipt)
{
    Nexus_V1_Vdp2Nbg0CapturePlaneReceipt receipt;
    uint16_t bgon;
    uint16_t chctla;
    uint16_t bmpna;
    uint16_t mpofn;
    uint16_t craofa;
    unsigned int y, scroll_x, scroll_y, cram_mode, palette_base, cram_offset;
    unsigned int bitmap_width, bitmap_height;
    unsigned int increment_x, increment_y;
    unsigned int x;

    memset(&receipt, 0, sizeof(receipt));
    receipt.capture_only = 1;
    receipt.bitmap_vram_offset = -1;
    if (out_receipt) *out_receipt = receipt;
    if (!plane || !vdp2_vram || !vdp2_cram || !vdp2_registers ||
        vdp2_vram_size != NEXUS_V1_SATURN_VDP2_VRAM_BYTES ||
        vdp2_cram_size != NEXUS_V1_SATURN_VDP2_CRAM_BYTES ||
        vdp2_registers_size < 0x100U ||
        register_byte_order == NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_UNKNOWN ||
        !display_state_verified) return 0;
#define NBG0_REG(offset) read_register16_ordered( \
        vdp2_registers, (offset), register_byte_order)
    bgon = NBG0_REG(0x20U);
    chctla = NBG0_REG(0x28U);
    bmpna = NBG0_REG(0x2cU);
    mpofn = NBG0_REG(0x3cU);
    craofa = NBG0_REG(NEXUS_V1_VDP2_TILEMAP_CRAOFA_OFFSET);
    cram_mode = (NBG0_REG(NEXUS_V1_VDP2_TILEMAP_RAMCTL_OFFSET) >> 12U) & 3U;
    if (NBG0_REG(0x00U) != 0x8000U || !(bgon & 1U) || (bgon & ~7U) ||
        (NBG0_REG(0x22U) & 1U) || (NBG0_REG(0x9aU) & 0x000fU) ||
        (chctla & ~0x310cU) != 0x0013U || (mpofn & ~0x0777U) != 0U ||
        cram_mode >= 2U ||
        (NBG0_REG(0x70U) & 0xf800U) || (NBG0_REG(0x74U) & 0xf800U) ||
        (NBG0_REG(0x78U) & 0xfff8U) || (NBG0_REG(0x7cU) & 0xfff8U) ||
        (!NBG0_REG(0x78U) && !(NBG0_REG(0x7aU) & 0xff00U)) ||
        (!NBG0_REG(0x7cU) && !(NBG0_REG(0x7eU) & 0xff00U))) {
        if (out_receipt) *out_receipt = receipt;
        return 0;
    }
    memset(plane, 0, sizeof(*plane));
    receipt.registers_verified = 1;
    receipt.original_ymir_capture_verified = original_ymir_capture_verified ? 1 : 0;
    receipt.nbg0_bitmap_mode = 1;
    receipt.colour_code_256 = 1;
    receipt.bitmap_vram_offset = (int)((mpofn & 7U) << 17U);
    scroll_x = (NBG0_REG(0x70U) << 8U) | (NBG0_REG(0x72U) >> 8U);
    scroll_y = (NBG0_REG(0x74U) << 8U) | (NBG0_REG(0x76U) >> 8U);
    increment_x = (NBG0_REG(0x78U) << 8U) | (NBG0_REG(0x7aU) >> 8U);
    increment_y = (NBG0_REG(0x7cU) << 8U) | (NBG0_REG(0x7eU) >> 8U);
    palette_base = (bmpna & 7U) << 8U;
    cram_offset = (craofa & 7U) << 8U;
    bitmap_width = (chctla & 8U) ? 1024U : 512U;
    bitmap_height = (chctla & 4U) ? 512U : 256U;
    for (y = 0U; y < NEXUS_V1_VDP2_NBG2_CAPTURE_HEIGHT; ++y) {
        for (x = 0U; x < NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH; ++x) {
            size_t source = ((size_t)receipt.bitmap_vram_offset +
                (size_t)(((y * increment_y + scroll_y) >> 8U) & (bitmap_height - 1U)) * bitmap_width +
                (((x * increment_x + scroll_x) >> 8U) & (bitmap_width - 1U))) & 0x7ffffU;
            size_t destination = (size_t)y *
                NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH + x;
            uint8_t index = vdp2_vram[source];
            plane->index_buffer[destination] = index;
            if (index == 0U) {
                ++receipt.transparent_pixels;
            } else {
                unsigned int color = (cram_offset + (palette_base | index)) &
                    (cram_mode == 0U ? 0x3ffU : 0x7ffU);
                plane->rgba_buffer[destination] = cram_to_rgba_ordered(
                    vdp2_cram + (size_t)color * 2U, register_byte_order);
                ++receipt.written_pixels;
            }
        }
    }
    receipt.valid = 1;
    receipt.renderer_permitted = 0;
    if (out_receipt) *out_receipt = receipt;
#undef NBG0_REG
    return 1;
}

int nexus_v1_vdp2_scene_decode_nbg0(Nexus_V1_Vdp2CapturePlane *plane,
    const Nexus_V1_Vdp2SceneInput *input, Nexus_V1_Vdp2Nbg0CapturePlaneReceipt *receipt)
{
    if (!input) return 0;
    return decode_verified_nbg0_bitmap_plane(plane, input->vram, input->vram_size,
        input->cram, input->cram_size, input->registers, input->registers_size,
        NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG, input->display_state_verified, 0, receipt);
}

int nexus_v1_vdp2_capture_decode_ymir_nbg0_bitmap_plane(
    Nexus_V1_Vdp2CapturePlane *plane,
    const uint8_t *vram, size_t vram_size,
    const uint8_t *cram, size_t cram_size,
    const uint8_t *registers, size_t registers_size,
    Nexus_V1_SaturnVdp2RegisterByteOrder order,
    int original_ymir_capture_verified,
    Nexus_V1_Vdp2Nbg0CapturePlaneReceipt *receipt)
{
    return decode_verified_nbg0_bitmap_plane(plane, vram, vram_size, cram, cram_size,
        registers, registers_size, order, original_ymir_capture_verified,
        original_ymir_capture_verified, receipt);
}


static int decode_verified_nbg1_tilemap_plane(
    Nexus_V1_Vdp2CapturePlane *plane,
    const uint8_t *vdp2_vram, size_t vdp2_vram_size,
    const uint8_t *vdp2_cram, size_t vdp2_cram_size,
    const uint8_t *vdp2_registers, size_t vdp2_registers_size,
    Nexus_V1_SaturnVdp2RegisterByteOrder register_byte_order,
    int display_state_verified, int original_ymir_capture_verified,
    Nexus_V1_Vdp2Nbg1CapturePlaneReceipt *out_receipt)
{
    Nexus_V1_Vdp2Nbg1CapturePlaneReceipt receipt;
    uint16_t bgon, chctla, pncn1, plsz, craofa, ramctl;
    uint16_t scrctl;
    NormalMapBases maps;
    unsigned int x, y;
    NormalScroll scroll;
    uint8_t visited[128U * 128U] = {0};
    int bpp;
    int cram_mode;
    memset(&receipt, 0, sizeof(receipt));
    receipt.capture_only = 1;
    receipt.name_table_vram_offset = -1;
    if (out_receipt) *out_receipt = receipt;
    if (!plane || !vdp2_vram || !vdp2_cram || !vdp2_registers ||
        vdp2_vram_size != NEXUS_V1_SATURN_VDP2_VRAM_BYTES ||
        vdp2_cram_size != NEXUS_V1_SATURN_VDP2_CRAM_BYTES ||
        vdp2_registers_size < 0x100U ||
        register_byte_order == NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_UNKNOWN ||
        !display_state_verified) return 0;
#define NBG1_REG(offset) read_register16_ordered( \
        vdp2_registers, (offset), register_byte_order)
    bgon = NBG1_REG(0x20U); chctla = NBG1_REG(0x28U);
    pncn1 = NBG1_REG(0x32U); plsz = NBG1_REG(0x3aU);
    craofa = NBG1_REG(NEXUS_V1_VDP2_TILEMAP_CRAOFA_OFFSET);
    ramctl = NBG1_REG(NEXUS_V1_VDP2_TILEMAP_RAMCTL_OFFSET);
    scrctl = NBG1_REG(0x9aU);
    cram_mode = (ramctl >> 12U) & 3U;
    bpp = ((chctla >> 12U) & 3U) == 0U ? 4 :
        (((chctla >> 12U) & 3U) == 1U ? 8 : 0);
    /* NBG1 SCRCTL bits 8..11 enable line or cell scroll modes. */
    if (NBG1_REG(0x00U) != 0x8000U || (NBG1_REG(0x22U) & 2U) || (bgon & 0x0002U) == 0U ||
        (bgon & 0x0200U) != 0U || (bgon & ~0x1f3fU) != 0U || (chctla & 0x0200U) != 0U ||
        (bgon & 0x0030U) == 0x0030U || (scrctl & 0x0f00U) != 0U ||
        bpp == 0 || cram_mode >= 2 ||
        (pncn1 && (!(pncn1 & 0x8000U) || (pncn1 & ~0xc3ffU))) || ((plsz >> 2U) & 3U) == 2U ||
        (NBG1_REG(0x80U) & 0xf800U) || (NBG1_REG(0x82U) & 0xffU) ||
        (NBG1_REG(0x84U) & 0xf800U) ||
        (NBG1_REG(0x86U) & 0xffU) || (NBG1_REG(0x88U) & 0xfff8U) ||
        (NBG1_REG(0x8aU) & 0xffU) || (NBG1_REG(0x8cU) & 0xfff8U) ||
        (NBG1_REG(0x8eU) & 0xffU) || (!NBG1_REG(0x88U) && !NBG1_REG(0x8aU)) ||
        (!NBG1_REG(0x8cU) && !NBG1_REG(0x8eU)))
        return 0;
    maps = normal_map_bases(vdp2_registers, register_byte_order, 0x44U, 4U,
                            (chctla >> 8U) & 1U, (plsz >> 2U) & 3U, !(pncn1 & 0x8000U));
    scroll = normal_scroll(vdp2_registers, register_byte_order, 0x80U);
    memset(plane, 0, sizeof(*plane));
    receipt.registers_verified = 1;
    receipt.original_ymir_capture_verified = original_ymir_capture_verified ? 1 : 0;
    receipt.nbg1_tilemap_mode = receipt.pnd_size_two_words = 1;
    receipt.colour_code_256 = bpp == 8;
    receipt.nbg1_enabled = (bgon & 0x0002U) != 0U;
    receipt.bits_per_pixel = bpp;
    receipt.name_table_vram_offset = (int)maps.base[0];
    receipt.map_page_columns = receipt.map_page_rows = 64 >> maps.cell_shift;
    receipt.visible_columns = (int)(((scroll.x + 319U * scroll.dx) >> (11U + maps.cell_shift)) -
                                    (scroll.x >> (11U + maps.cell_shift)) + 1U);
    receipt.visible_rows = (int)(((scroll.y + 223U * scroll.dy) >> (11U + maps.cell_shift)) -
                                 (scroll.y >> (11U + maps.cell_shift)) + 1U);
    for (y = 0; y < 224; ++y) for (x = 0; x < 320; ++x) {
        unsigned sx = (scroll.x + x * scroll.dx) >> 8U;
        unsigned sy = (scroll.y + y * scroll.dy) >> 8U;
        unsigned tile_mask = (128U >> maps.cell_shift) - 1U;
        unsigned tile = ((sy >> (3U + maps.cell_shift)) & tile_mask) * 128U +
                        ((sx >> (3U + maps.cell_shift)) & tile_mask);
        uint32_t ma = normal_name_address(&maps, sx, sy);
        NormalPattern pattern = normal_pattern(vdp2_vram, ma, register_byte_order,
                                               pncn1, maps.cell_shift, (unsigned)bpp);
        unsigned attr = pattern.attr;
        uint8_t index;
        size_t dst = (size_t)y * 320U + x;
        if (!visited[tile]) { visited[tile] = 1U; ++receipt.tiles_decoded; }
        index = normal_character_pixel(vdp2_vram, pattern.character, attr,
                                      sx, sy, maps.cell_shift, (unsigned)bpp);
        {
            uint32_t cram_index = bpp == 4
                ? ((uint32_t)(attr & 0x7fU) * 16U + index)
                : (((uint32_t)(attr & 0x70U) << 4U) + index);
            cram_index = (cram_index + (((uint32_t)craofa >> 4U & 7U) << 8U)) &
                (cram_mode == 0 ? 0x3ffU : 0x7ffU);
            uint16_t color555 = read_vram16_ordered(
                vdp2_cram + (size_t)cram_index * 2U, register_byte_order);
            plane->index_buffer[dst] = index;
            if (!index) {
                ++receipt.transparent_pixels;
            } else {
                plane->rgba_buffer[dst] = ymir_rgb555_shift(color555);
                ++receipt.written_pixels;
            }
        }
    }
    receipt.valid = 1; receipt.renderer_permitted = 0;
    if (out_receipt) *out_receipt = receipt;
#undef NBG1_REG
    return 1;
}

int nexus_v1_vdp2_capture_decode_ymir_nbg1_tilemap_plane(
    Nexus_V1_Vdp2CapturePlane *plane,
    const uint8_t *vram, size_t vram_size,
    const uint8_t *cram, size_t cram_size,
    const uint8_t *registers, size_t registers_size,
    Nexus_V1_SaturnVdp2RegisterByteOrder order,
    int original_ymir_capture_verified,
    Nexus_V1_Vdp2Nbg1CapturePlaneReceipt *receipt)
{
    return decode_verified_nbg1_tilemap_plane(plane, vram, vram_size, cram, cram_size,
        registers, registers_size, order, original_ymir_capture_verified,
        original_ymir_capture_verified, receipt);
}

int nexus_v1_vdp2_scene_decode_nbg1(Nexus_V1_Vdp2CapturePlane *plane,
    const Nexus_V1_Vdp2SceneInput *input, Nexus_V1_Vdp2Nbg1CapturePlaneReceipt *receipt)
{
    if (!input) return 0;
    return decode_verified_nbg1_tilemap_plane(plane, input->vram, input->vram_size,
        input->cram, input->cram_size, input->registers, input->registers_size,
        NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG, input->display_state_verified, 0, receipt);
}


static uint32_t ymir_rgb555_shift(uint16_t value)
{
    uint32_t red = ((uint32_t)value & 0x1fU) << 3U;
    uint32_t green = ((uint32_t)value >> 2U) & 0xf8U;
    uint32_t blue = ((uint32_t)value >> 7U) & 0xf8U;
    return UINT32_C(0xff000000) | (red << 16U) | (green << 8U) | blue;
}

static int32_t ymir_floor_11_8(int64_t value)
{
    if (value >= 0) return (int32_t)(value / 256);
    return (int32_t)(-((-value + 255) / 256));
}

int nexus_v1_vdp2_capture_decode_ymir_mapd_nbg0_bitmap_plane(
    Nexus_V1_Vdp2CapturePlane *plane,
    const uint8_t *vdp2_vram, size_t vdp2_vram_size,
    const uint8_t *vdp2_cram, size_t vdp2_cram_size,
    const uint8_t *vdp2_registers, size_t vdp2_registers_size,
    Nexus_V1_SaturnVdp2RegisterByteOrder register_byte_order,
    const Nexus_V1_Vdp2Nbg0MapdRowState *row_state,
    size_t row_state_count,
    int original_ymir_capture_verified,
    Nexus_V1_Vdp2Nbg0CapturePlaneReceipt *out_receipt)
{
    Nexus_V1_Vdp2Nbg0CapturePlaneReceipt receipt;
    uint16_t ramctl;
    size_t y;

    memset(&receipt, 0, sizeof(receipt));
    receipt.capture_only = 1;
    receipt.bitmap_vram_offset = -1;
    if (out_receipt) *out_receipt = receipt;
    if (!plane || !vdp2_vram || !vdp2_cram || !vdp2_registers || !row_state ||
        vdp2_vram_size != NEXUS_V1_SATURN_VDP2_VRAM_BYTES ||
        vdp2_cram_size != NEXUS_V1_SATURN_VDP2_CRAM_BYTES ||
        vdp2_registers_size < 0x120U || row_state_count !=
            NEXUS_V1_VDP2_NBG2_CAPTURE_HEIGHT ||
        register_byte_order != NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG ||
        !original_ymir_capture_verified)
        return 0;
#define MAPD_NBG0_REG(offset) read_register16_ordered( \
        vdp2_registers, (offset), register_byte_order)
    ramctl = MAPD_NBG0_REG(NEXUS_V1_VDP2_TILEMAP_RAMCTL_OFFSET);
    if (MAPD_NBG0_REG(0x00U) != 0x8000U ||
        MAPD_NBG0_REG(0x20U) != 0x0002U ||
        MAPD_NBG0_REG(0x28U) != 0x0013U ||
        MAPD_NBG0_REG(0x2aU) != 0x0002U ||
        MAPD_NBG0_REG(0x2cU) != 0U || MAPD_NBG0_REG(0x3cU) != 0U ||
        MAPD_NBG0_REG(0xe4U) != 0U || (ramctl >> 12U) != 0U ||
        MAPD_NBG0_REG(0xecU) != 0x0043U ||
        MAPD_NBG0_REG(0xf8U) != 0x0400U) {
        return 0;
    }
    for (y = 0U; y < row_state_count; ++y) {
        if (row_state[y].scroll_h_11_8 < 0 ||
            row_state[y].scroll_v_11_8 < 0 ||
            row_state[y].scroll_inc_h_11_8 < 0 ||
            row_state[y].scroll_inc_v_11_8 < 0 ||
            row_state[y].fractional_scroll_x_11_8 < 0 ||
            row_state[y].fractional_scroll_y_11_8 < 0 ||
            (uint32_t)row_state[y].scroll_h_11_8 > 0x3ffffU ||
            (uint32_t)row_state[y].scroll_v_11_8 > 0x3ffffU ||
            (uint32_t)row_state[y].scroll_inc_h_11_8 > 0x3ffU ||
            (uint32_t)row_state[y].scroll_inc_v_11_8 > 0x3ffU ||
            (uint32_t)row_state[y].fractional_scroll_x_11_8 > 0x3ffffU ||
            (uint32_t)row_state[y].fractional_scroll_y_11_8 > 0x3ffffU) {
            return 0;
        }
    }

    memset(plane, 0, sizeof(*plane));
    receipt.registers_verified = 1;
    receipt.original_ymir_capture_verified = 1;
    receipt.nbg0_bitmap_mode = 1;
    receipt.colour_code_256 = 1;
    receipt.bitmap_vram_offset = 0;
    for (y = 0U; y < NEXUS_V1_VDP2_NBG2_CAPTURE_HEIGHT; ++y) {
        unsigned int x;
        int64_t source_y_fixed =
            (int64_t)row_state[y].fractional_scroll_y_11_8 +
            row_state[y].scroll_v_11_8;
        /* CHCTLA=0x0013 selects a 512x256 bitmap. Ymir's
         * VDP2FetchBitmapPixel masks by bitmapSizeV - 1 before fetching. */
        unsigned int source_y = (unsigned int)ymir_floor_11_8(source_y_fixed) & 255U;
        for (x = 0U; x < NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH; ++x) {
            int64_t source_x_fixed =
                (int64_t)row_state[y].fractional_scroll_x_11_8 +
                row_state[y].scroll_h_11_8 +
                (int64_t)x * row_state[y].scroll_inc_h_11_8;
            unsigned int source_x =
                (unsigned int)ymir_floor_11_8(source_x_fixed) & 511U;
            size_t destination = y * NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH + x;
            uint8_t index = vdp2_vram[(size_t)source_y * 512U + source_x];
            plane->index_buffer[destination] = index;
            if (index == 0U) {
                ++receipt.transparent_pixels;
            } else {
                plane->rgba_buffer[destination] = ymir_rgb555_shift(
                    read_vram16_ordered(vdp2_cram + (size_t)index * 2U,
                                        register_byte_order));
                ++receipt.written_pixels;
            }
        }
    }
    receipt.valid = 1;
    receipt.renderer_permitted = 0;
    if (out_receipt) *out_receipt = receipt;
#undef MAPD_NBG0_REG
    return 1;
}

static uint8_t ymir_sprite_priority(const uint8_t *registers,
                                    unsigned int priority_index)
{
    unsigned int register_offset = 0xf0U + (priority_index / 2U) * 2U;
    unsigned int shift = (priority_index & 1U) ? 8U : 0U;
    return (uint8_t)((read_register16_ordered(registers, register_offset,
        NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG) >> shift) & 7U);
}

static int ymir_stack_wins(const Nexus_V1_Vdp2YmirPriorityStackPlane *plane,
    size_t pixel, uint8_t priority, uint8_t ymir_layer)
{
    uint8_t layer = plane->top_layer_buffer[pixel];
    uint8_t current = plane->priority_buffer[pixel];
    return priority && (layer == NEXUS_V1_VDP2_STACK_LAYER_EMPTY || priority > current ||
        (priority == current && ymir_layer <
         (layer == NEXUS_V1_VDP2_STACK_LAYER_VDP1 ? 0U : layer + 1U)));
}

static void ymir_stack_consider(
    Nexus_V1_Vdp2YmirPriorityStackPlane *plane,
    Nexus_V1_Vdp2YmirPriorityStackPlane *below, size_t pixel,
    uint8_t priority, uint8_t ymir_layer, uint8_t output_layer,
    uint32_t rgba)
{
    if (!priority) return;
    if (!ymir_stack_wins(plane, pixel, priority, ymir_layer)) {
        if (ymir_stack_wins(below, pixel, priority, ymir_layer)) {
            below->top_layer_buffer[pixel] = output_layer;
            below->priority_buffer[pixel] = priority;
            below->rgba_buffer[pixel] = rgba;
        }
        return;
    }
    below->top_layer_buffer[pixel] = plane->top_layer_buffer[pixel];
    below->priority_buffer[pixel] = plane->priority_buffer[pixel];
    below->rgba_buffer[pixel] = plane->rgba_buffer[pixel];
    plane->top_layer_buffer[pixel] = output_layer;
    plane->priority_buffer[pixel] = priority;
    plane->rgba_buffer[pixel] = rgba;
}

static uint32_t ymir_add_rgb(uint32_t a, uint32_t b)
{
    unsigned shift;
    uint32_t result = UINT32_C(0xff000000);
    for (shift = 0; shift <= 16U; shift += 8U) {
        unsigned value = ((a >> shift) & 255U) + ((b >> shift) & 255U);
        result |= (value > 255U ? 255U : value) << shift;
    }
    return result;
}

static uint32_t ymir_ratio_rgb(uint32_t top, uint32_t bottom, unsigned ratio)
{
    unsigned shift;
    uint32_t result = UINT32_C(0xff000000);
    for (shift = 0; shift <= 16U; shift += 8U) {
        int a = (int)((top >> shift) & 255U), b = (int)((bottom >> shift) & 255U);
        int delta = (a - b) * (int)ratio;
        int value = b + (delta >= 0 ? delta / 32 : -((-delta + 31) / 32));
        result |= (uint32_t)value << shift;
    }
    return result;
}

static int ymir_normal_color_calc(unsigned mode, unsigned meta, unsigned dot,
    unsigned bpp, unsigned code, unsigned cram_offset, unsigned cram_mask,
    const uint8_t *cram, Nexus_V1_SaturnVdp2RegisterByteOrder order)
{
    unsigned color;
    if (mode == 0U) return 1;
    if (mode == 1U) return !!(meta & 0x1000U);
    if (mode == 2U)
        return !!(meta & 0x1000U) && !!(code & (1U << ((dot >> 1U) & 7U)));
    color = (cram_offset + (bpp == 8U ? (((meta & 0x70U) << 4U) | dot) :
        ((meta & 0x7fU) * 16U + dot))) & cram_mask;
    return !!(read_vram16_ordered(cram + color * 2U, order) & 0x8000U);
}

static uint32_t ymir_back_pixel(const uint8_t *vram, const uint8_t *registers,
    Nexus_V1_SaturnVdp2RegisterByteOrder order, size_t pixel)
{
    unsigned upper = read_register16_ordered(registers, 0xacU, order);
    unsigned address = ((upper & 7U) << 17U) |
        (read_register16_ordered(registers, 0xaeU, order) << 1U);
    if (upper & 0x8000U) address += (unsigned)(pixel / NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH) * 2U;
    return ymir_rgb555_shift(read_vram16_ordered(vram + (address & 0x7fffeU), order));
}

static uint32_t ymir_color_offset(uint32_t color, const uint8_t *registers,
    Nexus_V1_SaturnVdp2RegisterByteOrder order, unsigned layer)
{
    unsigned bit, channel, base;
    uint32_t result = UINT32_C(0xff000000);
    switch (layer) {
    case NEXUS_V1_VDP2_STACK_LAYER_NBG0: bit = 0; break;
    case NEXUS_V1_VDP2_STACK_LAYER_NBG1: bit = 1; break;
    case NEXUS_V1_VDP2_STACK_LAYER_NBG2: bit = 2; break;
    case NEXUS_V1_VDP2_STACK_LAYER_BACK: bit = 5; break;
    case NEXUS_V1_VDP2_STACK_LAYER_VDP1: bit = 6; break;
    default: return color;
    }
    if (!(read_register16_ordered(registers, 0x110U, order) & (1U << bit))) return color;
    base = (read_register16_ordered(registers, 0x112U, order) & (1U << bit)) ? 0x11aU : 0x114U;
    for (channel = 0; channel < 3U; ++channel) {
        unsigned raw = read_register16_ordered(registers, base + channel * 2U, order) & 0x1ffU;
        int offset = (raw & 0x100U) ? (int)raw - 512 : (int)raw;
        unsigned shift = 16U - channel * 8U;
        int value = (int)((color >> shift) & 255U) + offset;
        if (value < 0) value = 0;
        if (value > 255) value = 255;
        result |= (uint32_t)value << shift;
    }
    return result;
}

/* Replace NBG0 bitmap samples using scanline accumulators. Other layer
 * registers and memory remain bound to the same static state. */
static int apply_nbg0_gameplay_rows(Nexus_V1_Vdp2CapturePlane *plane,
    const uint8_t *vram, const uint8_t *registers,
    const Nexus_V1_Vdp2YmirNbg0RowState *rows, size_t count)
{
    size_t i, y = 0;
    unsigned width, height, base;
    if (!plane || !vram || !registers || !rows || !count || count > NEXUS_FB_H)
        return 0;
    for (i = 0; i < count; ++i) {
        const Nexus_V1_Vdp2YmirNbg0RowState *r = &rows[i];
        if (r->first_output_row != y || !r->row_count ||
            r->row_count > NEXUS_FB_H - y || !r->increment_h_8_8 ||
            !r->increment_v_8_8 || r->increment_h_8_8 > 0x7ffU ||
            r->increment_v_8_8 > 0x7ffU || r->scroll_h_11_8 > 0x7ffffU ||
            r->scroll_v_11_8 > 0x7ffffU) return 0;
        y += r->row_count;
    }
    if (y != NEXUS_FB_H) return 0;
    width = (read_be16(registers + 0x28U) & 8U) ? 1024U : 512U;
    height = (read_be16(registers + 0x28U) & 4U) ? 512U : 256U;
    base = (read_be16(registers + 0x3cU) & 7U) << 17U;
    for (i = 0; i < count; ++i) {
        const Nexus_V1_Vdp2YmirNbg0RowState *r = &rows[i];
        unsigned int line, x;
        for (line = 0; line < r->row_count; ++line) {
            uint64_t sy = (uint64_t)r->scroll_v_11_8 + r->fractional_scroll_y_11_8 +
                (uint64_t)line * r->increment_v_8_8;
            size_t row_base = (size_t)((sy >> 8U) & (height - 1U)) * width;
            size_t dest = (size_t)(r->first_output_row + line) * NEXUS_FB_W;
            for (x = 0; x < NEXUS_FB_W; ++x) {
                uint64_t sx = (uint64_t)r->scroll_h_11_8 + r->fractional_scroll_x_11_8 +
                    (uint64_t)x * r->increment_h_8_8;
                size_t address = (base + row_base + ((sx >> 8U) & (width - 1U))) & 0x7ffffU;
                plane->index_buffer[dest + x] = vram[address];
            }
        }
    }
    return 1;
}

/* Build per-line coordinates using the same fixed-point accumulators as
 * Ymir's normal background renderer. No line/cell scroll tables are applied. */
static int normal_scroll_lines(NormalScroll lines[NEXUS_FB_H],
    const Nexus_V1_Vdp2YmirNbg0RowState *rows, size_t count)
{
    size_t i, y = 0;
    if (!lines || !rows || !count || count > NEXUS_FB_H) return 0;
    for (i = 0; i < count; ++i) {
        const Nexus_V1_Vdp2YmirNbg0RowState *r = &rows[i];
        unsigned line;
        if (r->first_output_row != y || !r->row_count ||
            r->row_count > NEXUS_FB_H - y || !r->increment_h_8_8 ||
            !r->increment_v_8_8 || r->increment_h_8_8 > 0x7ffU ||
            r->increment_v_8_8 > 0x7ffU || r->scroll_h_11_8 > 0x7ffffU ||
            r->scroll_v_11_8 > 0x7ffffU) return 0;
        for (line = 0; line < r->row_count; ++line) {
            uint64_t sy = (uint64_t)r->scroll_v_11_8 + r->fractional_scroll_y_11_8 +
                (uint64_t)line * r->increment_v_8_8;
            lines[y + line].x = r->scroll_h_11_8 + r->fractional_scroll_x_11_8;
            lines[y + line].y = (unsigned)sy;
            lines[y + line].dx = r->increment_h_8_8;
            lines[y + line].dy = r->increment_v_8_8;
        }
        y += r->row_count;
    }
    return y == NEXUS_FB_H;
}

static void apply_normal_gameplay_rows(Nexus_V1_Vdp2CapturePlane *plane,
    const uint8_t *vram, const uint8_t *cram, const uint8_t *registers,
    const NormalMapBases *maps, const NormalScroll lines[NEXUS_FB_H], unsigned layer)
{
    unsigned x, y;
    uint16_t pncn = read_be16(registers + (layer == 1U ? 0x32U : 0x34U));
    unsigned bpp = layer == 2U || ((read_be16(registers + 0x28U) >> 12U) & 3U) ? 8U : 4U;
    unsigned palette = (read_be16(registers + 0xe4U) >> (layer * 4U)) & 7U;
    unsigned mask = ((read_be16(registers + 0x0eU) >> 12U) & 3U) == 0U ? 0x3ffU : 0x7ffU;
    for (y = 0; y < NEXUS_FB_H; ++y) for (x = 0; x < NEXUS_FB_W; ++x) {
        unsigned sx = (lines[y].x + x * lines[y].dx) >> 8U;
        unsigned sy = lines[y].y >> 8U;
        uint32_t address = normal_name_address(maps, sx, sy);
        NormalPattern pattern = normal_pattern(vram, address,
            NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG, pncn, maps->cell_shift, bpp);
        uint8_t index = normal_character_pixel(vram, pattern.character, pattern.attr,
                                              sx, sy, maps->cell_shift, bpp);
        unsigned color = bpp == 4U ? (pattern.attr & 0x7fU) * 16U + index :
            ((pattern.attr & 0x70U) << 4U) + index;
        size_t dest = (size_t)y * NEXUS_FB_W + x;
        color = (color + (palette << 8U)) & mask;
        plane->index_buffer[dest] = index;
        plane->rgba_buffer[dest] = index ? ymir_rgb555_shift(read_be16(cram + color * 2U)) : 0U;
    }
}

struct Nexus_V1_Vdp2GameplayWorkspace {
    Nexus_V1_Vdp2CapturePlane nbg0, nbg1, nbg2;
    Nexus_V1_Vdp2YmirPriorityStackPlane plane, below;
    uint8_t fbs[NEXUS_V1_SATURN_VDP1_VRAM_BYTES];
};

Nexus_V1_Vdp2GameplayWorkspace *nexus_v1_vdp2_gameplay_workspace_create(void)
{
    return malloc(sizeof(Nexus_V1_Vdp2GameplayWorkspace));
}

void nexus_v1_vdp2_gameplay_workspace_destroy(Nexus_V1_Vdp2GameplayWorkspace *workspace)
{
    free(workspace);
}

static int compose_verified_priority_stack(
    Nexus_V1_Vdp2YmirPriorityStackPlane *plane,
    const uint8_t *vdp1_framebuffer, size_t vdp1_framebuffer_size,
    const uint8_t *vdp2_vram, size_t vdp2_vram_size,
    const uint8_t *vdp2_cram, size_t vdp2_cram_size,
    const uint8_t *vdp2_registers, size_t vdp2_registers_size,
    Nexus_V1_SaturnVdp2RegisterByteOrder register_byte_order,
    int display_state_verified, int original_ymir_capture_verified,
    int vdp1_framebuffer_verified,
    const Nexus_V1_Vdp2YmirNbg0RowState *rows, size_t row_count,
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg1_rows, size_t nbg1_row_count,
    const Nexus_V1_Vdp2Nbg2LineState *nbg2_rows, size_t nbg2_row_count,
    Nexus_V1_Vdp2GameplayWorkspace *workspace,
    const uint8_t *nbg0_overlay,
    int title_profile,
    Nexus_V1_Vdp2YmirPriorityStackReceipt *out_receipt)
{
    Nexus_V1_Vdp2YmirPriorityStackReceipt receipt;
    Nexus_V1_Vdp2YmirPriorityStackPlane *below = NULL;
    Nexus_V1_Vdp2CapturePlane *nbg0 = NULL, *nbg1 = NULL, *nbg2 = NULL;
    Nexus_V1_Vdp2Nbg0CapturePlaneReceipt r0;
    Nexus_V1_Vdp2Nbg1CapturePlaneReceipt r1;
    Nexus_V1_Vdp2Nbg2CapturePlaneReceipt r2;
    uint16_t sfprmd, ccctl, spctl, craofb, ramctl;
    uint32_t cram_mode;
    NormalMapBases nbg1_maps, nbg2_maps;
    NormalScroll nbg1_scroll, nbg1_lines[NEXUS_FB_H];
    NormalScroll nbg2_lines[NEXUS_FB_H];
    size_t pixel;
    int ok = 0;

    memset(&receipt, 0, sizeof(receipt));
    receipt.capture_only = 1;
    if (out_receipt) *out_receipt = receipt;
    if (!plane || !vdp1_framebuffer || !vdp2_vram || !vdp2_cram ||
        !vdp2_registers || vdp1_framebuffer_size !=
            NEXUS_V1_SATURN_VDP1_VRAM_BYTES ||
        vdp2_vram_size != NEXUS_V1_SATURN_VDP2_VRAM_BYTES ||
        vdp2_cram_size != NEXUS_V1_SATURN_VDP2_CRAM_BYTES ||
        vdp2_registers_size < 0x120U ||
        register_byte_order != NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG ||
        !display_state_verified || !vdp1_framebuffer_verified)
        return 0;
#define STACK_REG(offset) read_register16_ordered( \
        vdp2_registers, (offset), register_byte_order)
    sfprmd = STACK_REG(0xeaU);
    ccctl = STACK_REG(0xecU);
    spctl = STACK_REG(0xe0U);
    craofb = STACK_REG(0xe6U);
    ramctl = STACK_REG(NEXUS_V1_VDP2_TILEMAP_RAMCTL_OFFSET);
    cram_mode = (ramctl >> 12U) & 3U;
    if (cram_mode >= 2U ||
        STACK_REG(0x00U) != 0x8000U || (STACK_REG(0x20U) & ~7U) ||
        (STACK_REG(0x28U) & ~0x310cU) != 0x0013U ||
        (STACK_REG(0x2aU) & ~1U) != 0x0002U ||
        (STACK_REG(0x2cU) & ~0x37U) != 0U ||
        (STACK_REG(0x3aU) & ~0x003cU) != 0U ||
        (STACK_REG(0x3cU) & ~0x0777U) != 0U || STACK_REG(0x40U) != 0U ||
        STACK_REG(0x42U) != 0U || (STACK_REG(0xe4U) & ~0x0777U) != 0U ||
        craofb != 0U || (STACK_REG(0xe2U) & ~0x0027U) ||
        (STACK_REG(0x110U) & ~0x0067U) || (STACK_REG(0x112U) & ~0x0067U) ||
        !color_offset_word_valid(STACK_REG(0x114U)) || !color_offset_word_valid(STACK_REG(0x116U)) ||
        !color_offset_word_valid(STACK_REG(0x118U)) || !color_offset_word_valid(STACK_REG(0x11aU)) ||
        !color_offset_word_valid(STACK_REG(0x11cU)) || !color_offset_word_valid(STACK_REG(0x11eU)) ||
        (title_profile == 3 ? (STACK_REG(0x20U) != 7U ||
            (STACK_REG(0xf0U) & ~0x0707U) || (STACK_REG(0xf2U) & ~0x0707U) ||
            (STACK_REG(0xf4U) & ~0x0707U) || (STACK_REG(0xf6U) & ~0x0707U) ||
            (STACK_REG(0xf8U) & ~0x0707U) || (STACK_REG(0xfaU) & ~0x0007U))
         : title_profile == 2 ? (STACK_REG(0x20U) != 3U || STACK_REG(0xf8U) != 0x0404U ||
            (STACK_REG(0xf0U) & ~0x0707U) || (STACK_REG(0xf2U) & ~0x0707U) ||
            (STACK_REG(0xf4U) & ~0x0707U) || (STACK_REG(0xf6U) & ~0x0707U))
         : title_profile ? (STACK_REG(0x20U) != 2U || STACK_REG(0xf8U) != 0x0400U ||
            STACK_REG(0xf0U) || STACK_REG(0xf2U) || STACK_REG(0xf4U) || STACK_REG(0xf6U))
            : (STACK_REG(0xf8U) != 0x0404U || STACK_REG(0xf0U) != 0x0102U ||
               STACK_REG(0xf2U) != 0x0300U || STACK_REG(0xf4U) != 0x0504U ||
               STACK_REG(0xf6U) != 0x0706U)) ||
        (title_profile != 3 && STACK_REG(0xfaU) != (title_profile ? 0x0000U : 0x0004U)) || sfprmd != 0x0015U ||
        (ccctl & ~0x0347U) || (STACK_REG(0xeeU) & ~0x003fU) ||
        spctl != 0x1536U ||
        (STACK_REG(0x90U) & 0xf800U) || (STACK_REG(0x92U) & 0xf800U)) {
        goto cleanup;
    }
    if (workspace) {
        nbg0 = &workspace->nbg0; nbg1 = &workspace->nbg1; nbg2 = &workspace->nbg2;
        below = &workspace->below;
        memset(below, 0, sizeof(*below));
    } else {
        nbg0 = malloc(sizeof(*nbg0)); nbg1 = malloc(sizeof(*nbg1));
        nbg2 = malloc(sizeof(*nbg2)); below = calloc(1U, sizeof(*below));
    }
    if (!nbg0 || !nbg1 || !nbg2 || !below) goto cleanup;
    /* Disabled normal backgrounds contribute no pixels. Their register
     * contents may describe a different mode while they are off. */
    memset(nbg0, 0, sizeof(*nbg0));
    memset(nbg1, 0, sizeof(*nbg1));
    memset(nbg2, 0, sizeof(*nbg2));
    if (((STACK_REG(0x20U) & 1U) && !decode_verified_nbg0_bitmap_plane(
            nbg0, vdp2_vram, vdp2_vram_size, vdp2_cram, vdp2_cram_size,
            vdp2_registers, vdp2_registers_size, register_byte_order, 1, original_ymir_capture_verified, &r0)) ||
        ((STACK_REG(0x20U) & 2U) && !decode_verified_nbg1_tilemap_plane(
            nbg1, vdp2_vram, vdp2_vram_size, vdp2_cram, vdp2_cram_size,
            vdp2_registers, vdp2_registers_size, register_byte_order, 1, original_ymir_capture_verified, &r1)) ||
        ((STACK_REG(0x20U) & 4U) && !decode_verified_nbg2_tilemap_plane(
            nbg2, vdp2_vram, vdp2_vram_size, vdp2_cram, vdp2_cram_size,
            vdp2_registers, vdp2_registers_size, register_byte_order, 1, original_ymir_capture_verified, &r2))) {
        goto cleanup;
    }
    if ((STACK_REG(0x20U) & 1U) && rows &&
        !apply_nbg0_gameplay_rows(nbg0, vdp2_vram, vdp2_registers,
            rows, row_count)) goto cleanup;
    if (nbg0_overlay) {
        size_t row_index = 0;
        uint32_t sx0, sy0, dx, dy;
        /* HUD indices describe the first 320x224 pixels of the retail
         * 512x256 bitmap at VRAM zero. Sample them with NBG0's accumulators. */
        if (!(STACK_REG(0x20U) & 1U) || (STACK_REG(0x2cU) & 7U) ||
            (STACK_REG(0xe4U) & 7U) || (STACK_REG(0x28U) & 0x0cU) ||
            (STACK_REG(0x3cU) & 7U)) goto cleanup;
        sx0 = ((uint32_t)STACK_REG(0x70U) << 8U) | (STACK_REG(0x72U) >> 8U);
        sy0 = ((uint32_t)STACK_REG(0x74U) << 8U) | (STACK_REG(0x76U) >> 8U);
        dx = ((uint32_t)STACK_REG(0x78U) << 8U) | (STACK_REG(0x7aU) >> 8U);
        dy = ((uint32_t)STACK_REG(0x7cU) << 8U) | (STACK_REG(0x7eU) >> 8U);
        for (unsigned y = 0; y < NEXUS_FB_H; ++y) {
            uint64_t sx = sx0, sy = (uint64_t)sy0 + (uint64_t)y * dy;
            uint32_t step = dx;
            if (rows) {
                while (row_index + 1U < row_count &&
                       y >= rows[row_index].first_output_row + rows[row_index].row_count)
                    ++row_index;
                const Nexus_V1_Vdp2YmirNbg0RowState *r = &rows[row_index];
                sx = (uint64_t)r->scroll_h_11_8 + r->fractional_scroll_x_11_8;
                sy = (uint64_t)r->scroll_v_11_8 + r->fractional_scroll_y_11_8 +
                    (uint64_t)(y - r->first_output_row) * r->increment_v_8_8;
                step = r->increment_h_8_8;
            }
            unsigned source_y = (unsigned)(sy >> 8U) & 255U;
            if (source_y >= NEXUS_FB_H) continue;
            for (unsigned x = 0; x < NEXUS_FB_W; ++x) {
                unsigned source_x = (unsigned)((sx + (uint64_t)x * step) >> 8U) & 511U;
                if (source_x < NEXUS_FB_W) {
                    uint8_t index = nbg0_overlay[source_y * NEXUS_FB_W + source_x];
                    if (index) nbg0->index_buffer[y * NEXUS_FB_W + x] = index;
                }
            }
        }
    }
    memset(plane->rgba_buffer, 0, sizeof(plane->rgba_buffer));
    memset(plane->top_layer_buffer, NEXUS_V1_VDP2_STACK_LAYER_EMPTY,
           sizeof(plane->top_layer_buffer));
    memset(plane->priority_buffer, 0, sizeof(plane->priority_buffer));
    memset(below->top_layer_buffer, NEXUS_V1_VDP2_STACK_LAYER_EMPTY, sizeof(below->top_layer_buffer));
    receipt.registers_verified = receipt.vdp1_framebuffer_verified = 1;
    receipt.original_ymir_capture_verified = original_ymir_capture_verified ? 1 : 0;
    receipt.pixel_priority_stack_verified = 1;
    nbg1_maps = normal_map_bases(vdp2_registers, register_byte_order, 0x44U, 4U,
                                 (STACK_REG(0x28U) >> 8U) & 1U,
                                 (STACK_REG(0x3aU) >> 2U) & 3U, !(STACK_REG(0x32U) & 0x8000U));
    nbg1_scroll = normal_scroll(vdp2_registers, register_byte_order, 0x80U);
    if (nbg1_rows && (STACK_REG(0x20U) & 2U)) {
        if (!normal_scroll_lines(nbg1_lines, nbg1_rows, nbg1_row_count)) goto cleanup;
        apply_normal_gameplay_rows(nbg1, vdp2_vram, vdp2_cram, vdp2_registers,
                                   &nbg1_maps, nbg1_lines, 1U);
    } else {
        unsigned y;
        for (y = 0; y < NEXUS_FB_H; ++y) {
            nbg1_lines[y] = nbg1_scroll;
            nbg1_lines[y].y += y * nbg1_scroll.dy;
        }
    }
    nbg2_maps = normal_map_bases(vdp2_registers, register_byte_order, 0x48U, 8U,
                                 STACK_REG(0x2aU) & 1U, (STACK_REG(0x3aU) >> 4U) & 3U,
                                 !(STACK_REG(0x34U) & 0x8000U));
    {
        unsigned y;
        if (nbg2_rows && nbg2_row_count != NEXUS_FB_H) goto cleanup;
        for (y = 0; y < NEXUS_FB_H; ++y) {
            unsigned sx = nbg2_rows ? nbg2_rows[y].scroll_x : STACK_REG(0x90U) & 0x7ffU;
            unsigned sy = nbg2_rows ? nbg2_rows[y].scroll_y : STACK_REG(0x92U) & 0x7ffU;
            if ((STACK_REG(0x20U) & 4U) && ((sx | sy) & ~0x7ffU)) goto cleanup;
            nbg2_lines[y].x = sx << 8U;
            nbg2_lines[y].y = (sy + y) << 8U;
            nbg2_lines[y].dx = 0x100U;
            nbg2_lines[y].dy = 0x100U;
        }
        if (nbg2_rows && (STACK_REG(0x20U) & 4U))
            apply_normal_gameplay_rows(nbg2, vdp2_vram, vdp2_cram, vdp2_registers,
                                       &nbg2_maps, nbg2_lines, 2U);
    }

    for (pixel = 0U; pixel < NEXUS_V1_VDP2_CAPTURE_PIXELS; ++pixel) {
        unsigned int x = (unsigned int)(pixel % NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH);
        unsigned int y = (unsigned int)(pixel / NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH);
        uint32_t nbg1_address = normal_name_address(&nbg1_maps,
            (nbg1_lines[y].x + x * nbg1_lines[y].dx) >> 8U,
            nbg1_lines[y].y >> 8U);
        unsigned nbg1_meta = normal_pattern(vdp2_vram, nbg1_address, register_byte_order,
            STACK_REG(0x32U), nbg1_maps.cell_shift, ((STACK_REG(0x28U) >> 12U) & 3U) ? 8U : 4U).attr;
        uint32_t nbg2_address = normal_name_address(&nbg2_maps,
            (nbg2_lines[y].x >> 8U) + x, nbg2_lines[y].y >> 8U);
        unsigned nbg2_meta = normal_pattern(vdp2_vram, nbg2_address, register_byte_order,
            STACK_REG(0x34U), nbg2_maps.cell_shift, 8U).attr;
        uint8_t i0 = nbg0->index_buffer[pixel];
        uint8_t i1 = nbg1->index_buffer[pixel];
        uint8_t i2 = nbg2->index_buffer[pixel];
        uint16_t sprite = read_be16(vdp1_framebuffer +
            ((size_t)y * 512U + x) * 2U);
        if (i0) {
            uint32_t color = (((STACK_REG(0xe4U) & 7U) << 8U) +
                (((STACK_REG(0x2cU) & 7U) << 8U) | i0)) &
                (cram_mode == 0U ? 0x3ffU : 0x7ffU);
            /* SFPRMD selects per-character priority for NBG0. The
             * bitmap's supplemental bit replaces the priority low bit. */
            unsigned priority = (STACK_REG(0xf8U) & 6U) |
                                ((STACK_REG(0x2cU) >> 5U) & 1U);
            ymir_stack_consider(plane, below, pixel, priority, 2U,
                NEXUS_V1_VDP2_STACK_LAYER_NBG0,
                ymir_rgb555_shift(read_vram16_ordered(
                    vdp2_cram + (size_t)color * 2U, register_byte_order)));
        }
        if (i1) {
            uint8_t priority = (uint8_t)((STACK_REG(0xf8U) >> 8U) & 7U);
            priority = (uint8_t)((priority & (uint8_t)~1U) |
                ((sfprmd & 0x000cU) == 0x0004U ? ((nbg1_meta >> 13U) & 1U) : 0U));
            ymir_stack_consider(plane, below, pixel, priority, 1U,
                NEXUS_V1_VDP2_STACK_LAYER_NBG1,
                nbg1->rgba_buffer[pixel]);
        }
        if (i2) {
            uint8_t priority = (uint8_t)(STACK_REG(0xfaU) & 7U);
            priority = (uint8_t)((priority & (uint8_t)~1U) |
                ((sfprmd & 0x0030U) == 0x0010U ? ((nbg2_meta >> 13U) & 1U) : 0U));
            {
                uint32_t cram_index =
                    ((((uint32_t)STACK_REG(0xe4U) >> 8U & 7U) << 8U) +
                     (((uint32_t)(nbg2_meta & 0x70U) << 4U) | i2)) &
                    (cram_mode == 0U ? 0x3ffU : 0x7ffU);
                ymir_stack_consider(plane, below, pixel, priority, 2U,
                    NEXUS_V1_VDP2_STACK_LAYER_NBG2,
                    ymir_rgb555_shift(read_vram16_ordered(
                        vdp2_cram + (size_t)cram_index * 2U,
                        register_byte_order)));
            }
        }
        /* SPCTL=0x1536 selects type 6 with sprite-window handling.
         * Ymir VDP2DrawSpritePixel treats 0x8000 as transparent here. */
        if ((sprite & 0x8000U) != 0U && sprite != 0x8000U) {
            ymir_stack_consider(plane, below, pixel,
                ymir_sprite_priority(vdp2_registers, 0U), 0U,
                NEXUS_V1_VDP2_STACK_LAYER_VDP1,
                ymir_rgb555_shift((uint16_t)(sprite & 0x7fffU)));
        } else if (sprite != 0U && sprite != 0x8000U) {
            uint8_t priority = ymir_sprite_priority(vdp2_registers,
                ((unsigned int)sprite >> 12U) & 7U);
            uint16_t colour_code = sprite & 0x03ffU;
            if (colour_code == 0x03feU) {
                /* Normal shadow affects the winning background after composition. */
                continue;
            }
            ymir_stack_consider(plane, below, pixel, priority, 0U,
                NEXUS_V1_VDP2_STACK_LAYER_VDP1,
                ymir_rgb555_shift(read_vram16_ordered(
                    vdp2_cram + (size_t)colour_code * 2U,
                    register_byte_order)));
        }
    }
    for (pixel = 0U; pixel < NEXUS_V1_VDP2_CAPTURE_PIXELS; ++pixel) {
        uint8_t current = plane->top_layer_buffer[pixel];
        if (current == NEXUS_V1_VDP2_STACK_LAYER_EMPTY) {
            plane->rgba_buffer[pixel] = ymir_back_pixel(vdp2_vram, vdp2_registers,
                                                        register_byte_order, pixel);
            plane->top_layer_buffer[pixel] = NEXUS_V1_VDP2_STACK_LAYER_BACK;
            ++receipt.back_pixels;
            continue;
        }
        {
            int calculate = 0;
            unsigned ratio = 0;
            if (current == NEXUS_V1_VDP2_STACK_LAYER_NBG0 && (ccctl & 1U)) {
                unsigned mode = STACK_REG(0xeeU) & 3U;
                unsigned code = (STACK_REG(0x26U) >> ((STACK_REG(0x24U) & 1U) * 8U)) & 255U;
                calculate = ymir_normal_color_calc(mode,
                    (STACK_REG(0x2cU) & 0x10U) << 8U, nbg0->index_buffer[pixel], 8U, code,
                    ((((STACK_REG(0xe4U) & 7U) + (STACK_REG(0x2cU) & 7U))) << 8U),
                    cram_mode == 0U ? 0x3ffU : 0x7ffU, vdp2_cram, register_byte_order);
                ratio = STACK_REG(0x108U) & 31U;
            } else if (current == NEXUS_V1_VDP2_STACK_LAYER_NBG1 && (ccctl & 2U)) {
                unsigned x = (unsigned)(pixel % NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH);
                unsigned y = (unsigned)(pixel / NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH);
                uint32_t address = normal_name_address(&nbg1_maps,
                    (nbg1_lines[y].x + x * nbg1_lines[y].dx) >> 8U,
                    nbg1_lines[y].y >> 8U);
                unsigned bpp = ((STACK_REG(0x28U) >> 12U) & 3U) ? 8U : 4U;
                unsigned meta = normal_pattern(vdp2_vram, address, register_byte_order,
                    STACK_REG(0x32U), nbg1_maps.cell_shift, bpp).attr;
                unsigned mode = (STACK_REG(0xeeU) >> 2U) & 3U;
                unsigned code = (STACK_REG(0x26U) >> (((STACK_REG(0x24U) >> 1U) & 1U) * 8U)) & 255U;
                calculate = ymir_normal_color_calc(mode, meta, nbg1->index_buffer[pixel], bpp, code,
                    (STACK_REG(0xe4U) & 7U) << 8U, cram_mode == 0U ? 0x3ffU : 0x7ffU,
                    vdp2_cram, register_byte_order);
                ratio = (STACK_REG(0x108U) >> 8U) & 31U;
            } else if (current == NEXUS_V1_VDP2_STACK_LAYER_NBG2 && (ccctl & 4U)) {
                unsigned x = (unsigned)(pixel % NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH);
                unsigned y = (unsigned)(pixel / NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH);
                uint32_t address = normal_name_address(&nbg2_maps,
                    (nbg2_lines[y].x >> 8U) + x, nbg2_lines[y].y >> 8U);
                unsigned meta = normal_pattern(vdp2_vram, address, register_byte_order,
                    STACK_REG(0x34U), nbg2_maps.cell_shift, 8U).attr;
                unsigned mode = (STACK_REG(0xeeU) >> 4U) & 3U;
                unsigned code = (STACK_REG(0x26U) >> (((STACK_REG(0x24U) >> 2U) & 1U) * 8U)) & 255U;
                calculate = ymir_normal_color_calc(mode, meta, nbg2->index_buffer[pixel], 8U, code,
                    ((STACK_REG(0xe4U) >> 8U) & 7U) << 8U, cram_mode == 0U ? 0x3ffU : 0x7ffU,
                    vdp2_cram, register_byte_order);
                ratio = STACK_REG(0x10aU) & 31U;
            } else if (current == NEXUS_V1_VDP2_STACK_LAYER_VDP1 && (ccctl & 0x40U)) {
                unsigned x = (unsigned)(pixel % NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH);
                unsigned y = (unsigned)(pixel / NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH);
                unsigned sprite = read_be16(vdp1_framebuffer + ((size_t)y * 512U + x) * 2U);
                /* SPCTL=0x1536 selects priority equality against 5. */
                if (!(sprite & 0x8000U) && ymir_sprite_priority(vdp2_registers,
                        (sprite >> 12U) & 7U) == 5U) {
                    unsigned index = (sprite >> 10U) & 3U;
                    calculate = 1;
                    ratio = (STACK_REG(0x100U + (index / 2U) * 2U) >> ((index & 1U) * 8U)) & 31U;
                }
            }
            if (calculate) {
                if ((ccctl & 0x200U) && !(ccctl & 0x100U)) {
                    switch (below->top_layer_buffer[pixel]) {
                    case NEXUS_V1_VDP2_STACK_LAYER_NBG0:
                        ratio = STACK_REG(0x108U) & 31U; break;
                    case NEXUS_V1_VDP2_STACK_LAYER_NBG1:
                        ratio = (STACK_REG(0x108U) >> 8U) & 31U; break;
                    case NEXUS_V1_VDP2_STACK_LAYER_NBG2:
                        ratio = STACK_REG(0x10aU) & 31U; break;
                    case NEXUS_V1_VDP2_STACK_LAYER_VDP1: {
                        unsigned x = (unsigned)(pixel % NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH);
                        unsigned y = (unsigned)(pixel / NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH);
                        unsigned sprite = read_be16(vdp1_framebuffer + ((size_t)y * 512U + x) * 2U);
                        unsigned index = (sprite & 0x8000U) ? 0U : (sprite >> 10U) & 3U;
                        ratio = (STACK_REG(0x100U + (index / 2U) * 2U) >> ((index & 1U) * 8U)) & 31U;
                        break;
                    }
                    default: ratio = (STACK_REG(0x10eU) >> 8U) & 31U; break;
                    }
                }
                uint32_t lower = below->top_layer_buffer[pixel] == NEXUS_V1_VDP2_STACK_LAYER_EMPTY
                    ? ymir_back_pixel(vdp2_vram, vdp2_registers, register_byte_order, pixel)
                    : below->rgba_buffer[pixel];
                plane->rgba_buffer[pixel] = (ccctl & 0x100U)
                    ? ymir_add_rgb(plane->rgba_buffer[pixel], lower)
                    : ymir_ratio_rgb(plane->rgba_buffer[pixel], lower, ratio ^ 31U);
            }
        }
        switch (current) {
        case NEXUS_V1_VDP2_STACK_LAYER_VDP1:
            if ((read_be16(vdp1_framebuffer +
                    ((pixel / NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH) * 512U +
                     pixel % NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH) * 2U) &
                 0x8000U) != 0U)
                ++receipt.vdp1_rgb_pixels;
            else
                ++receipt.vdp1_cram_pixels;
            break;
        case NEXUS_V1_VDP2_STACK_LAYER_NBG0: ++receipt.nbg0_pixels; break;
        case NEXUS_V1_VDP2_STACK_LAYER_NBG1: ++receipt.nbg1_pixels; break;
        case NEXUS_V1_VDP2_STACK_LAYER_NBG2: ++receipt.nbg2_pixels; break;
        case NEXUS_V1_VDP2_STACK_LAYER_BACK: ++receipt.back_pixels; break;
        default: goto cleanup;
        }
    }
    if (STACK_REG(0xe2U) & 0x0027U) {
    for (pixel = 0U; pixel < NEXUS_V1_VDP2_CAPTURE_PIXELS; ++pixel) {
        unsigned x = (unsigned)(pixel % NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH);
        unsigned y = (unsigned)(pixel / NEXUS_V1_VDP2_NBG2_CAPTURE_WIDTH);
        unsigned sprite = read_be16(vdp1_framebuffer + ((size_t)y * 512U + x) * 2U);
        unsigned layer = plane->top_layer_buffer[pixel], shadow_bit;
        if ((sprite & 0x8000U) || (sprite & 0x03ffU) != 0x03feU ||
            ymir_sprite_priority(vdp2_registers, (sprite >> 12U) & 7U) < plane->priority_buffer[pixel])
            continue;
        if (layer == NEXUS_V1_VDP2_STACK_LAYER_NBG0) shadow_bit = 0U;
        else if (layer == NEXUS_V1_VDP2_STACK_LAYER_NBG1) shadow_bit = 1U;
        else if (layer == NEXUS_V1_VDP2_STACK_LAYER_NBG2) shadow_bit = 2U;
        else if (layer == NEXUS_V1_VDP2_STACK_LAYER_BACK) shadow_bit = 5U;
        else continue;
        if (STACK_REG(0xe2U) & (1U << shadow_bit)) {
            uint32_t color = plane->rgba_buffer[pixel];
            plane->rgba_buffer[pixel] = UINT32_C(0xff000000) | ((color >> 1U) & UINT32_C(0x007f7f7f));
        }
    }
    }
    if (STACK_REG(0x110U)) {
        for (pixel = 0U; pixel < NEXUS_V1_VDP2_CAPTURE_PIXELS; ++pixel)
            plane->rgba_buffer[pixel] = ymir_color_offset(plane->rgba_buffer[pixel],
                vdp2_registers, register_byte_order, plane->top_layer_buffer[pixel]);
    }
    receipt.valid = receipt.empty_pixels == 0;
    ok = receipt.valid;
cleanup:
    if (!workspace) {
        free(below); free(nbg2); free(nbg1); free(nbg0);
    }
    if (out_receipt) *out_receipt = receipt;
    if (ok) return 1;
    memset(plane->rgba_buffer, 0, sizeof(plane->rgba_buffer));
    memset(plane->top_layer_buffer, NEXUS_V1_VDP2_STACK_LAYER_EMPTY,
           sizeof(plane->top_layer_buffer));
    memset(plane->priority_buffer, 0, sizeof(plane->priority_buffer));
#undef STACK_REG
    return 0;
}

int nexus_v1_vdp2_capture_compose_ymir_priority_stack(
    Nexus_V1_Vdp2YmirPriorityStackPlane *plane,
    const uint8_t *fbs, size_t fbs_size,
    const uint8_t *vram, size_t vram_size,
    const uint8_t *cram, size_t cram_size,
    const uint8_t *registers, size_t registers_size,
    Nexus_V1_SaturnVdp2RegisterByteOrder order,
    int original_ymir_capture_verified, int vdp1_framebuffer_verified,
    Nexus_V1_Vdp2YmirPriorityStackReceipt *receipt)
{
    return compose_verified_priority_stack(plane, fbs, fbs_size, vram, vram_size,
        cram, cram_size, registers, registers_size, order,
        original_ymir_capture_verified, original_ymir_capture_verified,
        vdp1_framebuffer_verified, NULL, 0U, NULL, 0U, NULL, 0U, NULL, NULL, 0, receipt);
}

static int compose_gameplay(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    const Nexus_V1_Vdp2YmirNbg0RowState *rows, size_t row_count,
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg1_rows, size_t nbg1_row_count,
    const Nexus_V1_Vdp2Nbg2LineState *nbg2_rows, size_t nbg2_row_count,
    Nexus_V1_Vdp2GameplayWorkspace *workspace,
    const uint8_t *nbg0_overlay,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    Nexus_V1_Vdp2SceneGameplayReceipt result = {0};
    Nexus_V1_Vdp2YmirPriorityStackReceipt stack_receipt;
    Nexus_V1_Vdp2YmirPriorityStackPlane *plane = NULL;
    uint8_t *fbs = NULL;
    size_t x, y;
    int ok = 0;
    if (!receipt) return 0;
    *receipt = result;
    if (!output || !input || !input->display || !input->display_state_verified)
        return 0;
    if (workspace) {
        fbs = workspace->fbs;
        plane = &workspace->plane;
        memset(fbs, 0, sizeof(workspace->fbs));
    } else {
        fbs = calloc(1U, NEXUS_V1_SATURN_VDP1_VRAM_BYTES);
        plane = malloc(sizeof(*plane));
    }
    if (!fbs || !plane) goto done;
    for (y = 0; y < NEXUS_FB_H; ++y) {
        for (x = 0; x < NEXUS_FB_W; ++x) {
            uint16_t word = input->display->words[y * NEXUS_FB_W + x];
            size_t offset = (y * 512U + x) * 2U;
            fbs[offset] = (uint8_t)(word >> 8U);
            fbs[offset + 1U] = (uint8_t)word;
        }
    }
    if (!compose_verified_priority_stack(plane, fbs,
            NEXUS_V1_SATURN_VDP1_VRAM_BYTES, input->vram, input->vram_size,
            input->cram, input->cram_size, input->registers, input->registers_size,
            NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG, 1, 0, 1,
            rows, row_count, nbg1_rows, nbg1_row_count, nbg2_rows, nbg2_row_count, workspace,
            nbg0_overlay, 0, &stack_receipt)) {
        goto done;
    }
    memcpy(output->rgba, plane->rgba_buffer, sizeof(output->rgba));
    result.valid = 1;
    result.vdp1_rgb_pixels = stack_receipt.vdp1_rgb_pixels;
    result.vdp1_palette_pixels = stack_receipt.vdp1_cram_pixels;
    result.nbg0_pixels = stack_receipt.nbg0_pixels;
    result.nbg1_pixels = stack_receipt.nbg1_pixels;
    result.nbg2_pixels = stack_receipt.nbg2_pixels;
    result.back_pixels = stack_receipt.back_pixels;
    ok = 1;
done:
    if (!workspace) { free(plane); free(fbs); }
    *receipt = result;
    return ok;
}

int nexus_v1_vdp2_scene_compose_title_nbg1(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    Nexus_V1_Vdp2SceneReceipt *receipt)
{
    Nexus_V1_Vdp2GameplayWorkspace *workspace;
    Nexus_V1_Vdp2YmirPriorityStackReceipt stack;
    Nexus_V1_Vdp2SceneReceipt result = {0};
    int ok = 0;
    if (!receipt) return 0;
    *receipt = result;
    if (!output || !input || !input->display || !input->display_state_verified ||
        !input->vram || !input->cram || !input->registers) return 0;
    workspace = nexus_v1_vdp2_gameplay_workspace_create();
    if (!workspace) return 0;
    memset(workspace->fbs, 0, sizeof(workspace->fbs));
    for (size_t y = 0; y < NEXUS_FB_H; ++y) {
        for (size_t x = 0; x < NEXUS_FB_W; ++x) {
            uint16_t word = input->display->words[y * NEXUS_FB_W + x];
            size_t offset = (y * 512U + x) * 2U;
            workspace->fbs[offset] = (uint8_t)(word >> 8U);
            workspace->fbs[offset + 1U] = (uint8_t)word;
        }
    }
    if (compose_verified_priority_stack(&workspace->plane, workspace->fbs,
            sizeof(workspace->fbs), input->vram, input->vram_size,
            input->cram, input->cram_size, input->registers, input->registers_size,
            NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG, 1, 0, 1,
            NULL, 0, NULL, 0, NULL, 0, workspace, NULL,
            input->registers_size >= 0x22U && read_register16_ordered(input->registers,
                0x20U, NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG) == 7U ? 3 :
                read_register16_ordered(input->registers, 0x20U,
                    NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG) == 3U ? 2 : 1, &stack)) {
        memcpy(output->rgba, workspace->plane.rgba_buffer, sizeof(output->rgba));
        result.valid = 1;
        result.nbg1_pixels = (unsigned)stack.nbg1_pixels;
        result.nbg2_pixels = (unsigned)stack.nbg2_pixels;
        result.nbg0_pixels = (unsigned)stack.nbg0_pixels;
        result.palette_pixels = (unsigned)stack.vdp1_cram_pixels;
        result.direct_pixels = (unsigned)(stack.vdp1_rgb_pixels + stack.back_pixels);
        ok = 1;
    }
    nexus_v1_vdp2_gameplay_workspace_destroy(workspace);
    *receipt = result;
    return ok;
}

int nexus_v1_vdp2_scene_compose_gameplay(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    return compose_gameplay(output, input, NULL, 0U, NULL, 0U, NULL, 0U, NULL, NULL, receipt);
}

int nexus_v1_vdp2_scene_compose_gameplay_rows(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    const Nexus_V1_Vdp2YmirNbg0RowState *rows, size_t row_count,
    int row_state_verified, Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    if (!rows || !row_count || !row_state_verified) return 0;
    return compose_gameplay(output, input, rows, row_count, NULL, 0U, NULL, 0U, NULL, NULL, receipt);
}

int nexus_v1_vdp2_scene_compose_gameplay_layer_rows(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg0_rows, size_t nbg0_count,
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg1_rows, size_t nbg1_count,
    int row_state_verified, Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    if (!nbg0_rows || !nbg0_count || !nbg1_rows || !nbg1_count ||
        !row_state_verified) return 0;
    return compose_gameplay(output, input, nbg0_rows, nbg0_count,
                            nbg1_rows, nbg1_count, NULL, 0U, NULL, NULL, receipt);
}

int nexus_v1_vdp2_scene_compose_gameplay_scanlines(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg0_rows, size_t nbg0_count,
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg1_rows, size_t nbg1_count,
    const Nexus_V1_Vdp2Nbg2LineState *nbg2_lines, size_t nbg2_count,
    int row_state_verified, Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    if (!nbg0_rows || !nbg0_count || !nbg1_rows || !nbg1_count ||
        !nbg2_lines || nbg2_count != NEXUS_FB_H || !row_state_verified) return 0;
    return compose_gameplay(output, input, nbg0_rows, nbg0_count,
                            nbg1_rows, nbg1_count, nbg2_lines, nbg2_count, NULL, NULL, receipt);
}

int nexus_v1_vdp2_scene_compose_gameplay_workspace(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg0_rows, size_t nbg0_count,
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg1_rows, size_t nbg1_count,
    const Nexus_V1_Vdp2Nbg2LineState *nbg2_rows, size_t nbg2_count,
    int rows_verified, Nexus_V1_Vdp2GameplayWorkspace *workspace,
    Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    if (!workspace ||
        ((nbg0_rows || nbg0_count || nbg1_rows || nbg1_count || nbg2_rows || nbg2_count ||
          rows_verified) && (!rows_verified || !nbg0_rows || !nbg0_count)) ||
        ((nbg1_rows || nbg1_count) && (!nbg1_rows || !nbg1_count)) ||
        ((nbg2_rows || nbg2_count) &&
         (!nbg1_rows || !nbg2_rows || nbg2_count != NEXUS_FB_H))) return 0;
    return compose_gameplay(output, input, nbg0_rows, nbg0_count, nbg1_rows, nbg1_count,
                            nbg2_rows, nbg2_count, workspace, NULL, receipt);
}

int nexus_v1_vdp2_scene_compose_gameplay_nbg0_overlay(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg0_rows, size_t nbg0_count,
    const Nexus_V1_Vdp2YmirNbg0RowState *nbg1_rows, size_t nbg1_count,
    const Nexus_V1_Vdp2Nbg2LineState *nbg2_rows, size_t nbg2_count,
    int rows_verified, Nexus_V1_Vdp2GameplayWorkspace *workspace,
    const uint8_t *overlay, size_t overlay_size, Nexus_V1_Vdp2SceneGameplayReceipt *receipt)
{
    if (!workspace || !overlay || overlay_size != NEXUS_FB_W * NEXUS_FB_H ||
        ((nbg0_rows || nbg0_count || nbg1_rows || nbg1_count || nbg2_rows || nbg2_count ||
          rows_verified) && (!rows_verified || !nbg0_rows || !nbg0_count)) ||
        ((nbg1_rows || nbg1_count) && (!nbg1_rows || !nbg1_count)) ||
        ((nbg2_rows || nbg2_count) &&
         (!nbg1_rows || !nbg2_rows || nbg2_count != NEXUS_FB_H))) return 0;
    return compose_gameplay(output, input, nbg0_rows, nbg0_count, nbg1_rows, nbg1_count,
                            nbg2_rows, nbg2_count, workspace, overlay, receipt);
}

static int render_gameplay(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    const uint8_t *dgn, int dgn_size, int verified,
    const Nexus_V1_SceneVdp1Bank *bank, const Nexus_V1_SceneVdp1Draw *draws,
    size_t count, Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    const Nexus_V1_Vdp2YmirNbg0RowState *rows, size_t row_count,
    int row_state_verified, Nexus_V1_SceneFrameReceipt *receipt)
{
    Nexus_V1_SceneFrameReceipt result = {0};
    Nexus_V1_SceneVdp1WordSurface *display = NULL, *scratch = NULL;
    Nexus_V1_Vdp2SceneInput composed;
    int ok = 0;
    if (!output || !input || !input->display || !input->display_state_verified ||
        !receipt) return 0;
    composed = *input;
    if (count) {
        display = malloc(sizeof(*display));
        scratch = malloc(sizeof(*scratch));
        if (!display || !scratch) goto done;
        *display = *input->display;
        if (!nexus_v1_scene_vdp1_rasterize_bank_batch(display, scratch, dgn,
                dgn_size, verified, bank, draws, count, workspace, &result.draws))
            goto done;
        composed.display = display;
    }
    if (rows || row_count || row_state_verified) {
        if (!nexus_v1_vdp2_scene_compose_gameplay_rows(output, &composed, rows,
                row_count, row_state_verified, &result.composition)) goto done;
    } else if (!nexus_v1_vdp2_scene_compose_gameplay(output, &composed,
                                                   &result.composition)) goto done;
    *receipt = result;
    ok = 1;
done:
    free(scratch);
    free(display);
    return ok;
}

int nexus_v1_vdp2_scene_render_gameplay(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    const uint8_t *dgn, int dgn_size, int verified,
    const Nexus_V1_SceneVdp1Bank *bank, const Nexus_V1_SceneVdp1Draw *draws,
    size_t count, Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    Nexus_V1_SceneFrameReceipt *receipt)
{
    return render_gameplay(output, input, dgn, dgn_size, verified, bank, draws,
                           count, workspace, NULL, 0U, 0, receipt);
}

int nexus_v1_vdp2_scene_render_gameplay_rows(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    const uint8_t *dgn, int dgn_size, int verified,
    const Nexus_V1_SceneVdp1Bank *bank, const Nexus_V1_SceneVdp1Draw *draws,
    size_t count, Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    const Nexus_V1_Vdp2YmirNbg0RowState *rows, size_t row_count,
    int row_state_verified, Nexus_V1_SceneFrameReceipt *receipt)
{
    if (!rows || !row_count || !row_state_verified) return 0;
    return render_gameplay(output, input, dgn, dgn_size, verified, bank, draws,
                           count, workspace, rows, row_count, row_state_verified, receipt);
}

/* Shared scanline renderer. Capture admission is enforced by its public
 * replay wrapper; scene admission is established from the supplied state. */
extern int nexus_v1_vdp2_render_nbg0_scanlines(
    Nexus_V1_Vdp2YmirMenuCaptureFramebuffer *,
    const Nexus_V1_Vdp2YmirNbg0ScanlineCaptureInput *,
    Nexus_V1_Vdp2YmirNbg0ScanlineCaptureReceipt *);

int nexus_v1_vdp2_scene_compose_startup_rows(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    const Nexus_V1_Vdp2YmirNbg0RowState *rows, size_t row_count,
    int row_state_verified, Nexus_V1_Vdp2StartupRowsReceipt *receipt)
{
    Nexus_V1_Vdp2CapturePlane *nbg1 = NULL;
    Nexus_V1_Vdp2YmirMenuCaptureFramebuffer *frame = NULL;
    Nexus_V1_SceneVdp1WordSurface const *display;
    Nexus_V1_Vdp2Nbg1CapturePlaneReceipt layer;
    Nexus_V1_Vdp2YmirNbg0ScanlineCaptureInput scan = {0};
    Nexus_V1_Vdp2YmirNbg0ScanlineCaptureReceipt rendered;
    uint8_t *fbs = NULL;
    size_t x, y;
    int ok = 0;
    if (!receipt) return 0;
    memset(receipt, 0, sizeof(*receipt));
    if (!output || !input || !input->display || !input->display_state_verified ||
        !rows || !row_count || !row_state_verified) return 0;
    nbg1 = malloc(sizeof(*nbg1));
    frame = malloc(sizeof(*frame));
    fbs = calloc(1U, NEXUS_V1_VDP1_YMIR_FRAMEBUFFER_BYTES);
    if (!nbg1 || !frame || !fbs) goto done;
    if (!decode_verified_nbg1_tilemap_plane(nbg1, input->vram, input->vram_size,
            input->cram, input->cram_size, input->registers, input->registers_size,
            NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG, 1, 0, &layer) ||
        !layer.valid || layer.written_pixels != 0) goto done;
    display = input->display;
    for (y = 0; y < NEXUS_FB_H; ++y) for (x = 0; x < NEXUS_FB_W; ++x) {
        uint16_t word = display->words[y * NEXUS_FB_W + x];
        size_t offset = (y * 512U + x) * 2U;
        fbs[offset] = (uint8_t)(word >> 8U);
        fbs[offset + 1U] = (uint8_t)word;
    }
    scan.vdp1_display_framebuffer = fbs;
    scan.vdp1_display_framebuffer_size = NEXUS_V1_VDP1_YMIR_FRAMEBUFFER_BYTES;
    scan.vdp2_vram = input->vram; scan.vdp2_vram_size = input->vram_size;
    scan.vdp2_cram = input->cram; scan.vdp2_cram_size = input->cram_size;
    scan.vdp2_registers = input->registers;
    scan.vdp2_registers_size = input->registers_size;
    scan.register_byte_order = NEXUS_V1_SATURN_VDP2_REGISTER_ORDER_BIG;
    scan.row_states = rows; scan.row_state_count = row_count;
    scan.row_states_verified = 1; scan.nbg1_transparency_verified = 1;
    if (!nexus_v1_vdp2_render_nbg0_scanlines(frame, &scan, &rendered) ||
        !rendered.valid || rendered.uncovered_rows) goto done;
    memcpy(output->rgba, frame->rgba_buffer, sizeof(output->rgba));
    receipt->valid = 1;
    receipt->nbg0_pixels = (unsigned int)rendered.nbg0_pixels;
    receipt->back_pixels = (unsigned int)rendered.back_screen_pixels;
    receipt->sprite_pixels = (unsigned int)rendered.vdp1_sprite_pixels;
    ok = 1;
done:
    free(fbs); free(frame); free(nbg1);
    return ok;
}

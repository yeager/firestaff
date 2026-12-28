#include "nexus_v1_scene_vdp1_raster.h"
#include "nexus_v1_scene_face_texture.h"
#include "nexus_v1_scene_bank_candidates.h"
#include "nexus_v1_vdp1_ymir_stepper_internal.h"

#include <limits.h>
#include <string.h>

static uint16_t shade_colour(uint8_t level)
{
    return (uint16_t)(0x8000u | level | (level << 5) | (level << 10));
}

int nexus_v1_scene_shade_tables_load(const uint8_t *levels, size_t count,
    int verified, uint16_t base, uint8_t *vram, size_t size)
{
    uint8_t source[32];
    size_t i, corner, offset = (size_t)base * 8u;
    if (!levels || count != sizeof(source) || !verified || !vram || size != 0x80000u ||
        offset > size || sizeof(source) * 8u > size - offset) return 0;
    memcpy(source, levels, sizeof(source));
    for (i = 0; i < sizeof(source); ++i) if (source[i] > 31u) return 0;
    for (i = 0; i < sizeof(source); ++i) {
        uint16_t colour = shade_colour(source[i]);
        for (corner = 0; corner < 4; ++corner) {
            vram[offset++] = (uint8_t)(colour >> 8);
            vram[offset++] = (uint8_t)colour;
        }
    }
    return 1;
}

int nexus_v1_scene_shade_tables_load_pair(const uint8_t *levels, size_t count,
    int verified, uint16_t first, uint16_t second, uint8_t *vram, size_t size)
{
    uint8_t source[32];
    size_t a = (size_t)first * 8u, b = (size_t)second * 8u;
    if (!levels || count != 32u || !verified || !vram || size != 0x80000u ||
        a > size - 256u || b > size - 256u ||
        (a <= b ? b - a : a - b) < 256u) return 0;
    memcpy(source, levels, sizeof(source));
    for (size_t i = 0; i < count; ++i) if (source[i] > 31u) return 0;
    return nexus_v1_scene_shade_tables_load(source, count, verified, first, vram, size) &&
        nexus_v1_scene_shade_tables_load(source, count, verified, second, vram, size);
}

int nexus_v1_scene_shade_tables_match(const uint8_t *levels, size_t count,
    int verified, uint16_t base, const uint8_t *vram, size_t size)
{
    size_t i, corner, offset = (size_t)base * 8u;
    if (!levels || count != 32 || !verified || !vram || size != 0x80000u ||
        offset > size || 256u > size - offset) return 0;
    for (i = 0; i < count; ++i) {
        uint16_t colour;
        if (levels[i] > 31u) return 0;
        colour = shade_colour(levels[i]);
        for (corner = 0; corner < 4; ++corner, offset += 2)
            if (vram[offset] != (uint8_t)(colour >> 8) ||
                vram[offset + 1] != (uint8_t)colour) return 0;
    }
    return 1;
}

static uint16_t bus_word(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static int rasterize(
    Nexus_V1_SceneVdp1Surface *surface, Nexus_V1_SceneVdp1WordSurface *words,
    const uint8_t *dgn, int dgn_size, int source_hash_verified,
    const Nexus_V1_DgnStructure3Face *source_face,
    const Nexus_V1_SceneTextureFace *command,
    const Nexus_V1_SceneVdp1Bank *bank,
    const Nexus_V1_SceneVdp1PacketState *packet_state,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    Nexus_V1_SceneVdp1RasterReceipt *receipt, int scratch_inplace)
{
    Nexus_V1_SceneVdp1RasterReceipt result = {0};
    Nexus_V1_SceneFaceTextureReceipt source;
    Nexus_V1_SceneFaceTexturePackReceipt packed;
    Nexus_V1_Vdp1YmirCaptureInput input;
    Nexus_V1_Vdp1YmirCaptureReceipt raster;
    Nexus_V1_Vdp1TextureCommand parsed;
    uint16_t palette[16];
    uint8_t packet[32], command_le[32], palette_bus[32], palette_le[32];
    unsigned int mode;
    size_t i, decoded_bytes;
    if (!receipt) return 0;
    *receipt = result;
    if ((!surface && !words) || !state || !state->state_verified || !workspace ||
        !workspace->decoded_pixels || !workspace->packed_image ||
        workspace->decoded_capacity > INT_MAX ||
        !nexus_v1_scene_vdp1_packet(command, packet_state, packet, sizeof(packet)))
        return 0;
    /* The stepper reads command words in little-endian host order. */
    for (i = 0; i < sizeof(packet); i += 2) {
        command_le[i] = packet[i + 1];
        command_le[i + 1] = packet[i];
    }
    if (nexus_v1_vdp1_texture_command_parse(command_le, sizeof(command_le),
                                            &parsed) != 0 ||
        parsed.command_type != 2u ||
        (parsed.colour_mode != 1u && parsed.colour_mode != 5u)) return 0;
    mode = parsed.colour_mode;
    if (mode == 1u && !state->source_palette_active) return 0;
    if (!nexus_v1_scene_face_texture(dgn, dgn_size, source_hash_verified,
            source_face, workspace->decoded_pixels, (int)workspace->decoded_capacity,
            palette, 16, &source) ||
        source.texture.width > 504U || source.texture.height > 255U ||
        /* The retail loader stores width * 32 + height without rounding.
         * LEV05 includes a six-pixel width, which decodes as zero H in
         * CMDSIZE. Preserve the uploaded bytes and the original size word. */
        (source.texture.width != parsed.texture_width ||
         source.texture.height != parsed.texture_height
            ? !(source.texture.width == 6u && parsed.texture_width == 0u &&
                (uint32_t)source.texture.width * 32u + source.texture.height ==
                    command->words.size)
            : 0) ||
        (mode == 1u && !source.texture.indexed4) ||
        (mode == 5u && !source.texture.direct_color_555)) return 0;
    decoded_bytes = (size_t)source.texture.width * source.texture.height *
                    (mode == 5u ? 2u : 1u);
    if (!nexus_v1_scene_face_texture_pack(&source, workspace->decoded_pixels,
            decoded_bytes, palette, 16, workspace->packed_image,
            workspace->packed_capacity, palette_bus, sizeof(palette_bus), &packed) ||
        packed.image_bytes > INT_MAX) return 0;
    if (bank) {
        size_t index, image, clut;
        const uint8_t *descriptor;
        if (!bank->descriptors || !bank->vram_bus || bank->vram_size != 0x80000u ||
            bank->first > 0x7ffu || bank->count > 0x800u - bank->first ||
            bank->palette_vram_base > bank->vram_size ||
            !source_face || !command || (source_face->fill_selector & 0xff00u) ||
            command->descriptor_index < bank->first ||
            (size_t)bank->first + source_face->fill_selector != command->descriptor_index)
            return 0;
        index = (size_t)command->descriptor_index - bank->first;
        if (index >= bank->count || index > SIZE_MAX / 10u) return 0;
        descriptor = bank->descriptors + index * 10u;
        if (bus_word(descriptor) != command->words.source ||
            bus_word(descriptor + 2) != command->words.size ||
            bus_word(descriptor + 4) != (mode == 1u ? 8u : 40u)) return 0;
        image = (size_t)command->words.source * 8u;
        if (image > bank->vram_size || packed.image_bytes > bank->vram_size - image ||
            memcmp(bank->vram_bus + image, workspace->packed_image, packed.image_bytes))
            return 0;
        if (mode == 1u) {
            clut = (size_t)command->words.colour * 8u;
            if ((size_t)bus_word(descriptor + 6) * 32u > bank->vram_size - bank->palette_vram_base ||
                clut != (size_t)bank->palette_vram_base + (size_t)bus_word(descriptor + 6) * 32u ||
                clut > bank->vram_size || 32u > bank->vram_size - clut ||
                memcmp(bank->vram_bus + clut, palette_bus, 32u)) return 0;
        }
    }
    if (mode == 1u) {
        for (i = 0; i < sizeof(palette_le); i += 2) {
            palette_le[i] = palette_bus[i + 1];
            palette_le[i + 1] = palette_bus[i];
        }
    }
    memset(&input, 0, sizeof(input));
    input.command = command_le;
    input.command_size = sizeof(command_le);
    input.texture_bytes = workspace->packed_image;
    input.texture_size = (int)packed.image_bytes;
    input.palette_bytes = mode == 1u ? palette_le : NULL;
    input.palette_size = mode == 1u ? 32 : 0;
    input.source_image_join_verified = 1;
    input.direct_source_join_verified = 1;
    input.palette_join_verified = mode == 1u;
    input.vdp1_vram = state->vram_le;
    input.vdp1_vram_size = state->vram_size;
    input.vdp1_vram_hash_verified = state->vram_verified;
    input.command_index = state->command_index;
    input.local_origin_verified = 1;
    input.local_origin_x = state->local_x;
    input.local_origin_y = state->local_y;
    input.system_clip_verified = 1;
    input.sys_clip_h = state->sys_clip_h;
    input.sys_clip_v = state->sys_clip_v;
    input.user_clip_verified = state->user_clip_verified;
    input.user_clip_x0 = state->user_clip_x0;
    input.user_clip_y0 = state->user_clip_y0;
    input.user_clip_x1 = state->user_clip_x1;
    input.user_clip_y1 = state->user_clip_y1;
    input.even_odd_coord_select_verified = state->even_odd_verified;
    input.even_odd_coord_select = state->even_odd_coord_select;
    input.single_density_verified = state->single_density;
    if (!(words ? (scratch_inplace
                    ? nexus_v1_vdp1_ymir_rasterize_source_words_scratch(words, &input, &raster, mode)
                    : nexus_v1_vdp1_ymir_rasterize_source_words_distorted(words, &input, &raster, mode))
                : nexus_v1_vdp1_ymir_rasterize_source_distorted(
                    surface, &input, &raster, mode))) return 0;
    result.valid = 1;
    result.pixels_written = raster.pixels_written;
    result.transparent_texels = raster.transparent_texels;
    result.clipped_pixels = raster.system_or_host_clipped_pixels +
                            raster.user_clipped_pixels;
    *receipt = result;
    return 1;
}

int nexus_v1_scene_vdp1_rasterize(
    Nexus_V1_SceneVdp1Surface *surface,
    const uint8_t *dgn, int dgn_size, int source_hash_verified,
    const Nexus_V1_DgnStructure3Face *source_face,
    const Nexus_V1_SceneTextureFace *command,
    const Nexus_V1_SceneVdp1PacketState *packet_state,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    Nexus_V1_SceneVdp1RasterReceipt *receipt)
{
    return rasterize(surface, NULL, dgn, dgn_size, source_hash_verified,
                     source_face, command, NULL, packet_state, state, workspace, receipt, 0);
}

int nexus_v1_scene_vdp1_rasterize_words(
    Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t *dgn, int dgn_size, int source_hash_verified,
    const Nexus_V1_DgnStructure3Face *source_face,
    const Nexus_V1_SceneTextureFace *command,
    const Nexus_V1_SceneVdp1PacketState *packet_state,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    Nexus_V1_SceneVdp1RasterReceipt *receipt)
{
    return rasterize(NULL, surface, dgn, dgn_size, source_hash_verified,
                     source_face, command, NULL, packet_state, state, workspace, receipt, 0);
}

int nexus_v1_scene_vdp1_rasterize_bank_words(Nexus_V1_SceneVdp1WordSurface *surface,
    const uint8_t *dgn, int dgn_size, int verified,
    const Nexus_V1_DgnStructure3Face *face, const Nexus_V1_SceneTextureFace *command,
    const Nexus_V1_SceneVdp1Bank *bank, const Nexus_V1_SceneVdp1PacketState *packet,
    const Nexus_V1_SceneVdp1RasterState *state, Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    Nexus_V1_SceneVdp1RasterReceipt *receipt)
{
    if (!bank) {
        if (receipt) memset(receipt, 0, sizeof(*receipt));
        return 0;
    }
    return rasterize(NULL, surface, dgn, dgn_size, verified, face, command, bank,
                     packet, state, workspace, receipt, 0);
}

int nexus_v1_scene_vdp1_rasterize_bank_packet_words(
    Nexus_V1_SceneVdp1WordSurface *surface, const uint8_t *dgn, int dgn_size,
    int verified, const Nexus_V1_DgnStructure3Face *source_face,
    const uint8_t *packet, size_t packet_size, const Nexus_V1_SceneVdp1Bank *bank,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1RasterWorkspace *workspace, Nexus_V1_SceneVdp1RasterReceipt *receipt)
{
    Nexus_V1_SceneTextureFace command;
    Nexus_V1_SceneVdp1PacketState fields;
    uint32_t index;
    if (!source_face || !bank || (source_face->fill_selector & 0xff00u)) return 0;
    index = (uint32_t)bank->first + source_face->fill_selector;
    if (index >= 0x800u || !nexus_v1_scene_vdp1_packet_decode(packet, packet_size,
            (uint16_t)index, &command, &fields)) return 0;
    return nexus_v1_scene_vdp1_rasterize_bank_words(surface, dgn, dgn_size, verified,
        source_face, &command, bank, &fields, state, workspace, receipt);
}

int nexus_v1_scene_vdp1_rasterize_bank_relocated_packet_words(
    Nexus_V1_SceneVdp1WordSurface *surface, const uint8_t *dgn, int dgn_size,
    int verified, const Nexus_V1_DgnStructure3Face *face, const uint8_t *packet,
    size_t size, uint32_t colour_base, const Nexus_V1_SceneVdp1Bank *bank,
    const Nexus_V1_SceneVdp1RasterState *state, Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    Nexus_V1_SceneVdp1RasterReceipt *receipt)
{
    uint8_t relocated[32];
    size_t index;
    uint32_t colour;
    if (!face || !packet || size < sizeof(relocated) || !bank || !bank->descriptors ||
        (face->fill_selector & 0xff00u) || (face->raw_byte_9 & 0x38u) != 8u ||
        ((bus_word(packet + 4) >> 3) & 7u) != 1u || (bank->palette_vram_base & 7u) ||
        bank->palette_vram_base >= bank->vram_size) return 0;
    index = face->fill_selector;
    if (index >= bank->count || index > SIZE_MAX / 10u) return 0;
    const uint8_t *descriptor = bank->descriptors + index * 10u;
    if (bus_word(packet + 6) != (uint16_t)((uint32_t)bus_word(descriptor + 6) * 4u + colour_base))
        return 0;
    colour = (uint32_t)(bank->palette_vram_base / 8u) + (uint32_t)bus_word(descriptor + 6) * 4u;
    if (colour > UINT16_MAX) return 0;
    memcpy(relocated, packet, sizeof(relocated));
    relocated[6] = (uint8_t)(colour >> 8);
    relocated[7] = (uint8_t)colour;
    return nexus_v1_scene_vdp1_rasterize_bank_packet_words(surface, dgn, dgn_size, verified,
        face, relocated, sizeof(relocated), bank, state, workspace, receipt);
}

int nexus_v1_scene_vdp1_rasterize_bank_batch(
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1WordSurface *scratch,
    const uint8_t *dgn, int dgn_size, int verified,
    const Nexus_V1_SceneVdp1Bank *bank, const Nexus_V1_SceneVdp1Draw *draws,
    size_t count, Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    Nexus_V1_SceneVdp1BatchReceipt *receipt)
{
    Nexus_V1_SceneVdp1BatchReceipt result = {0};
    size_t i;
    if (!output || !scratch || output == scratch || !dgn || dgn_size <= 0 ||
        !verified || !bank || !draws || !count || !workspace || !receipt)
        return 0;
    memcpy(scratch, output, sizeof(*scratch));
    for (i = 0; i < count; ++i) {
        Nexus_V1_SceneVdp1RasterReceipt item;
        if (!nexus_v1_scene_vdp1_rasterize_bank_words(scratch, dgn, dgn_size,
                verified, draws[i].face, draws[i].command, bank, &draws[i].packet,
                &draws[i].state, workspace, &item)) return 0;
        result.commands++;
        result.pixels_written += (size_t)item.pixels_written;
        result.transparent_texels += (size_t)item.transparent_texels;
        result.clipped_pixels += (size_t)item.clipped_pixels;
    }
    memcpy(output, scratch, sizeof(*output));
    *receipt = result;
    return 1;
}

/* Mode-0 polygon color at SH-2 0608f5a0..0608f5f6. */
static uint16_t flat_colour(uint16_t material, uint16_t shade)
{
    uint32_t r = ((material & 31u) * shade) >> 5U;
    uint32_t g = (((material >> 5U) & 31u) * shade) >> 5U;
    uint32_t b = (((material >> 10U) & 31u) * shade) >> 5U;
    return (uint16_t)(0x8000u + r + (g << 5U) + (b << 10U));
}

static void flat_write_word(uint8_t *p, uint16_t word)
{
    p[0] = (uint8_t)word; p[1] = (uint8_t)(word >> 8U);
}

static int rasterize_flat(Nexus_V1_SceneVdp1WordSurface *surface,
    const Nexus_V1_SceneQueuedFace *entry, const Nexus_V1_SceneShadeState *shading,
    const Nexus_V1_SceneVdp1RasterState *state, Nexus_V1_SceneVdp1RasterReceipt *receipt)
{
    Nexus_V1_Vdp1YmirCaptureInput input = {0};
    Nexus_V1_Vdp1YmirCaptureReceipt raster;
    uint8_t command[32] = {0};
    uint16_t table, shade;
    unsigned i;
    if (!state->state_verified || !state->single_density || !shading ||
        !nexus_v1_scene_shade_table(entry->visibility, entry->camera_depths,
            shading, &table) || table < shading->table_base) return 0;
    shade = (uint16_t)(table - shading->table_base);
    if (shade > 31u) return 0;
    flat_write_word(command, 0x1004U);
    flat_write_word(command + 4, entry->texture.words.pmod);
    flat_write_word(command + 6, flat_colour(entry->texture.words.colour, shade));
    for (i = 0; i < 4; ++i) {
        flat_write_word(command + 12U + i * 4U, (uint16_t)(entry->texture.corners[i] >> 16U));
        flat_write_word(command + 14U + i * 4U, (uint16_t)entry->texture.corners[i]);
    }
    input.command = command; input.command_size = sizeof(command);
    input.command_index = state->command_index;
    input.local_origin_verified = input.system_clip_verified = 1;
    input.local_origin_x = state->local_x; input.local_origin_y = state->local_y;
    input.sys_clip_h = state->sys_clip_h; input.sys_clip_v = state->sys_clip_v;
    input.user_clip_verified = state->user_clip_verified;
    input.user_clip_x0 = state->user_clip_x0; input.user_clip_y0 = state->user_clip_y0;
    input.user_clip_x1 = state->user_clip_x1; input.user_clip_y1 = state->user_clip_y1;
    input.single_density_verified = state->single_density;
    if (!nexus_v1_vdp1_ymir_rasterize_source_polygon_words(surface, &input, 1, &raster)) return 0;
    receipt->valid = 1; receipt->pixels_written = raster.pixels_written;
    receipt->transparent_texels = raster.transparent_texels;
    receipt->clipped_pixels = raster.system_or_host_clipped_pixels + raster.user_clipped_pixels;
    return 1;
}

int nexus_v1_scene_vdp1_rasterize_queue_insert(
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1WordSurface *scratch,
    const uint8_t *dgn, int dgn_size, int verified, const Nexus_V1_SceneVdp1Bank *bank,
    const Nexus_V1_SceneDrawQueue *q, uint32_t ground_node, uint16_t ground_base,
    int descending, const Nexus_V1_SceneVdp1PacketState *packet, const Nexus_V1_SceneShadeState *shading,
    const Nexus_V1_SceneVdp1RasterState *state, Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    size_t before, Nexus_V1_SceneVdp1InsertDraw insert, void *context,
    Nexus_V1_SceneVdp1BatchReceipt *receipt)
{
    Nexus_V1_SceneVdp1BatchReceipt result = {0};
    uint8_t visited[4096] = {0};
    size_t b;
    int inserted = 0;
    if (!output || !scratch || output == scratch || !dgn || dgn_size <= 0 || !verified ||
        !bank || !q || !q->heads || !q->tails || !q->links || !q->faces ||
        !q->bucket_count || q->bucket_count > 32768u || q->count > q->capacity ||
        q->count > 32768u || !packet || !state || !workspace || !receipt ||
        /* UINT16_MAX is reserved for pixels without a command owner. */
        (descending != 0 && descending != 1) ||
        q->count > (size_t)UINT16_MAX - state->command_index ||
        (insert && (before > q->count || q->count >= 65535u - state->command_index)))
        return 0;
    *scratch = *output;
    for (b = 0; b < q->bucket_count; ++b) {
        size_t bucket = descending ? q->bucket_count - 1u - b : b;
        int index = q->heads[bucket], last = -1;
        while (index != -1) {
            const Nexus_V1_SceneQueuedFace *entry;
            const Nexus_V1_DgnStructure3Face *face;
            Nexus_V1_DgnStructure3Face ground_face;
            Nexus_V1_SceneFaceCandidate candidate = {0};
            Nexus_V1_SceneVdp1Bank floor_bank;
            const Nexus_V1_SceneVdp1Bank *draw_bank = bank;
            Nexus_V1_SceneVdp1RasterState draw_state = *state;
            Nexus_V1_SceneVdp1PacketState draw_packet = *packet;
            Nexus_V1_SceneVdp1RasterReceipt rr;
            if (index < 0 || (size_t)index >= q->count || result.commands >= q->count)
                return 0;
            if (visited[(unsigned)index / 8u] & (1u << ((unsigned)index & 7u))) return 0;
            visited[(unsigned)index / 8u] |= (uint8_t)(1u << ((unsigned)index & 7u));
            entry = &q->faces[index];
            if (entry->submission_pass > 1 ||
                (last >= 0 && entry->submission_pass < q->faces[last].submission_pass)) return 0;
            face = &entry->face;
            if (entry->clipped_submission) {
                /* The retail command advances the VDP1 list without drawing.
                 * Reject any non-sentinel geometry before bypassing texture rasterization. */
                unsigned corner;
                for (corner = 0; corner < 4; ++corner)
                    if (entry->texture.corners[corner] != UINT32_C(0xffffff80)) return 0;
                if (entry->flat || !state->state_verified || !state->single_density ||
                    ((int64_t)state->local_x - 1 >= 0 &&
                     (int64_t)state->local_x - 1 <= state->sys_clip_h &&
                     (int64_t)state->local_y - 128 >= 0 &&
                     (int64_t)state->local_y - 128 <= state->sys_clip_v)) return 0;
                if (insert && !inserted && result.commands == before) {
                    if (!insert(scratch, context)) return 0;
                    inserted = 1;
                }
                ++result.commands;
                last = index;
                index = q->links[index];
                continue;
            }
            if (!entry->flat && entry->floor_texture) {
                size_t base, offset;
                /* The queued face names its original Structure2 image. Rebase
                 * the descriptor view to that source's first scene slot. */
                if (!bank->descriptors || entry->face.fill_selector > 0xffu ||
                    entry->texture.descriptor_index < entry->face.fill_selector) return 0;
                base = entry->texture.descriptor_index - entry->face.fill_selector;
                if (base < bank->first) return 0;
                offset = base - bank->first;
                if (offset >= bank->count || offset > SIZE_MAX / 10u) return 0;
                floor_bank = *bank;
                floor_bank.first = (uint16_t)base;
                floor_bank.count -= offset;
                floor_bank.descriptors += offset * 10u;
                draw_bank = &floor_bank;
            } else if (!entry->flat && (entry->node_index == ground_node || entry->generated_grid)) {
                candidate.path = NEXUS_V1_FACE_TEXTURED;
                candidate.texture = entry->texture;
                if (!nexus_v1_scene_ground_texture_face(face, &candidate, ground_base,
                                                         &ground_face)) return 0;
                face = &ground_face;
            }
            if (!entry->flat && shading && (entry->texture.words.pmod & 4u) &&
                !nexus_v1_scene_shade_table(entry->visibility, entry->camera_depths,
                                            shading, &draw_packet.gouraud)) return 0;
            if (insert && !inserted && result.commands == before) {
                if (!insert(scratch, context)) return 0;
                inserted = 1;
            }
            draw_state.command_index = (uint16_t)(state->command_index + result.commands + inserted);
            if (entry->flat) {
                if (!rasterize_flat(scratch, entry, shading, &draw_state, &rr)) return 0;
            } else if (!rasterize(NULL, scratch, dgn, dgn_size, verified,
                    face, &entry->texture, draw_bank, &draw_packet, &draw_state, workspace, &rr, 1))
                return 0;
            ++result.commands;
            result.pixels_written += (size_t)rr.pixels_written;
            result.transparent_texels += (size_t)rr.transparent_texels;
            result.clipped_pixels += (size_t)rr.clipped_pixels;
            last = index;
            index = q->links[index];
        }
        if (last != q->tails[bucket]) return 0;
    }
    if (result.commands != q->count) return 0;
    if (insert && !inserted) {
        if (before != result.commands || !insert(scratch, context)) return 0;
    }
    *output = *scratch;
    *receipt = result;
    return 1;
}

int nexus_v1_scene_vdp1_rasterize_queue_shaded(
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1WordSurface *scratch,
    const uint8_t *dgn, int dgn_size, int verified, const Nexus_V1_SceneVdp1Bank *bank,
    const Nexus_V1_SceneDrawQueue *q, uint32_t ground_node, uint16_t ground_base,
    int descending, const Nexus_V1_SceneVdp1PacketState *packet, const Nexus_V1_SceneShadeState *shading,
    const Nexus_V1_SceneVdp1RasterState *state, Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    Nexus_V1_SceneVdp1BatchReceipt *receipt)
{
    return nexus_v1_scene_vdp1_rasterize_queue_insert(output, scratch, dgn, dgn_size,
        verified, bank, q, ground_node, ground_base, descending, packet, shading,
        state, workspace, 0, NULL, NULL, receipt);
}

int nexus_v1_scene_vdp1_rasterize_queue(
    Nexus_V1_SceneVdp1WordSurface *output, Nexus_V1_SceneVdp1WordSurface *scratch,
    const uint8_t *dgn, int dgn_size, int verified, const Nexus_V1_SceneVdp1Bank *bank,
    const Nexus_V1_SceneDrawQueue *queue, uint32_t ground_node, uint16_t ground_base,
    int descending, const Nexus_V1_SceneVdp1PacketState *packet,
    const Nexus_V1_SceneVdp1RasterState *state, Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    Nexus_V1_SceneVdp1BatchReceipt *receipt)
{
    return nexus_v1_scene_vdp1_rasterize_queue_shaded(output, scratch, dgn, dgn_size,
        verified, bank, queue, ground_node, ground_base, descending, packet, NULL,
        state, workspace, receipt);
}

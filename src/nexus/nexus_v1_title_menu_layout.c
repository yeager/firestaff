#include "nexus_v1_title_menu_layout.h"
#include "nexus_v1_scene_vram_pool.h"

#include <string.h>
#include <stdlib.h>

static uint16_t read_be16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

int nexus_v1_title_menu_layout(
    const uint8_t *dm_bin, size_t dm_size, unsigned int selected_row,
    unsigned int marker_frame, Nexus_V1_TitleMenuLayoutSprite *output,
    size_t output_count)
{
    Nexus_V1_TitleMenuLayoutSprite sprites[NEXUS_V1_TITLE_MENU_SPRITE_COUNT];
    uint64_t fingerprint = UINT64_C(1469598103934665603);
    size_t i, row, count = 0;
    if (!dm_bin || dm_size != 555144U || !output ||
        output_count < NEXUS_V1_TITLE_MENU_SPRITE_COUNT || selected_row >= 3U ||
        marker_frame >= NEXUS_V1_TITLE_MENU_MARKER_FRAMES) return 0;
    for (i = 0; i < dm_size; ++i) {
        fingerprint ^= dm_bin[i];
        fingerprint *= UINT64_C(1099511628211);
    }
    if (fingerprint != UINT64_C(0x8d82bb551f4c5b67)) return 0;
    for (row = 0; row < 3; ++row) {
        const uint8_t *record = dm_bin + 0x3bc50U + row * 18U;
        if (row == selected_row) {
            Nexus_V1_TitleMenuLayoutSprite marker;
            marker.sprite_id = (uint16_t)(0x336U + marker_frame);
            marker.width = marker.height = 24;
            marker.control_flags = 0;
            marker.x = (int16_t)read_be16(record + 10);
            marker.y = (int16_t)read_be16(record + 12);
            sprites[count++] = marker;
            marker.control_flags = 0x10;
            marker.x = (int16_t)read_be16(record + 14);
            marker.y = (int16_t)read_be16(record + 16);
            sprites[count++] = marker;
        }
        /* The selected label uses the adjacent highlighted descriptor. */
        sprites[count].sprite_id = (uint16_t)(read_be16(record) +
                                              (row == selected_row ? 1U : 0U));
        sprites[count].x = (int16_t)read_be16(record + 2);
        sprites[count].y = (int16_t)read_be16(record + 4);
        sprites[count].width = read_be16(record + 6);
        sprites[count].height = read_be16(record + 8);
        sprites[count].control_flags = 0;
        ++count;
    }
    memcpy(output, sprites, sizeof(sprites));
    return 1;
}

int nexus_v1_title_menu_marker_advance(
    Nexus_V1_TitleMenuMarkerClock *clock, unsigned int elapsed)
{
    int timer;
    if (!clock || clock->frame >= NEXUS_V1_TITLE_MENU_MARKER_FRAMES ||
        clock->timer > 5U || elapsed > 5U) return 0;
    timer = (int)clock->timer - (int)elapsed;
    if (timer <= 0) {
        timer += 5;
        clock->frame = (uint16_t)((clock->frame + 1U) %
                                  NEXUS_V1_TITLE_MENU_MARKER_FRAMES);
    }
    clock->timer = (uint16_t)timer;
    return 1;
}

int nexus_v1_title_menu_marker_span(
    unsigned int frame, size_t *image_offset, size_t *palette_offset)
{
    size_t image;
    if (frame >= NEXUS_V1_TITLE_MENU_MARKER_FRAMES ||
        !image_offset || !palette_offset || image_offset == palette_offset)
        return 0;
    /* Runtime descriptor IDs 0x336..0x344 join consecutive retail spans. */
    image = 0xb76U + (size_t)frame * 0x150U;
    *image_offset = image;
    *palette_offset = image - 32U;
    return 1;
}

int nexus_v1_title_menu_sprite_source(uint16_t sprite_id,
                                      Nexus_V1_TitleMenuSource *output)
{
    /* Descriptor IDs and their TITLE.BIN spans were joined against the
     * Japanese runtime descriptor table and VDP1 VRAM. */
    static const Nexus_V1_TitleMenuSource labels[] = {
        {0x316U, 0x2f6U, 64U, 8U}, {0x446U, 0x2f6U, 64U, 8U},
        {0x576U, 0x2f6U, 64U, 8U}, {0x6a6U, 0x2f6U, 64U, 8U},
        {0x7d6U, 0x2f6U, 104U, 8U}, {0x9a6U, 0x2f6U, 104U, 8U}
    };
    Nexus_V1_TitleMenuSource source;
    if (!output) return 0;
    if (sprite_id >= 0x330U && sprite_id <= 0x335U) {
        source = labels[sprite_id - 0x330U];
    } else if (sprite_id >= 0x336U && sprite_id <= 0x344U) {
        if (!nexus_v1_title_menu_marker_span(sprite_id - 0x336U,
                &source.image_offset, &source.palette_offset)) return 0;
        source.width = source.height = 24U;
    } else return 0;
    *output = source;
    return 1;
}

static void write_be16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8);
    p[1] = (uint8_t)value;
}

int nexus_v1_title_menu_describe_sprite(
    uint16_t sprite_id, uint16_t source_address, uint16_t colour,
    uint8_t *output, size_t output_size)
{
    Nexus_V1_TitleMenuSource source;
    uint8_t descriptor[10];
    size_t bytes, address = (size_t)source_address * 8U;
    if (!output || output_size < sizeof(descriptor) ||
        (colour & 0xfc0fU) != 0x5000U ||
        !nexus_v1_title_menu_sprite_source(sprite_id, &source)) return 0;
    bytes = (size_t)source.width * source.height / 2U;
    if (address > 0x80000U || bytes > 0x80000U - address || bytes % 8U)
        return 0;
    write_be16(descriptor, source_address);
    write_be16(descriptor + 2, (uint16_t)(((source.width / 8U) << 8U) | source.height));
    write_be16(descriptor + 4, 0x80U);
    write_be16(descriptor + 6, colour);
    write_be16(descriptor + 8, (uint16_t)(bytes / 8U));
    memcpy(output, descriptor, sizeof(descriptor));
    return 1;
}

static uint32_t read_be32(const uint8_t *p)
{
    return ((uint32_t)read_be16(p) << 16U) | read_be16(p + 2);
}

static void write_be32(uint8_t *p, uint32_t value)
{
    write_be16(p, (uint16_t)(value >> 16U));
    write_be16(p + 2, (uint16_t)value);
}

int nexus_v1_title_menu_allocate_sprite(
    uint16_t sprite_id, uint16_t colour, uint8_t *vram, size_t vram_size,
    uint32_t *free_head, uint8_t *descriptor, size_t descriptor_size)
{
    const uint32_t base = UINT32_C(0x25c00000);
    uint8_t visited[0x80000U / 32U / 8U] = {0};
    uint8_t result[10];
    Nexus_V1_TitleMenuSource source;
    uint32_t node, previous = 0, best = 0, best_previous = 0;
    unsigned best_blocks = 0xffffU, request;
    size_t offset, slot, address;
    if (!vram || vram_size != 0x80000U || !free_head || !descriptor ||
        descriptor_size < sizeof(result) || (colour & 0xfc0fU) != 0x5000U ||
        !nexus_v1_title_menu_sprite_source(sprite_id, &source)) return 0;
    /* SH-2 reserves 16-bit pixel storage, rounded to 32-byte blocks. */
    request = ((unsigned)source.width * source.height * 2U + 31U) / 32U;
    node = *free_head;
    while (node) {
        unsigned blocks;
        if (node < base || node - base > vram_size - 32U ||
            ((node - base) & 31U)) return 0;
        offset = node - base;
        slot = offset / 32U;
        if (visited[slot >> 3U] & (1U << (slot & 7U))) return 0;
        visited[slot >> 3U] |= (uint8_t)(1U << (slot & 7U));
        blocks = read_be16(vram + offset + 4U);
        if (!blocks || (size_t)blocks * 32U > vram_size - offset) return 0;
        if (blocks >= request && blocks < best_blocks) {
            best = node;
            best_previous = previous;
            best_blocks = blocks;
        }
        previous = node;
        node = read_be32(vram + offset);
    }
    if (!best) return 0;
    offset = best - base;
    address = offset + (size_t)(best_blocks - request) * 32U;
    if (!address || address / 8U > 0xffffU ||
        !nexus_v1_title_menu_describe_sprite(sprite_id, (uint16_t)(address / 8U),
            colour, result, sizeof(result))) return 0;
    /* Allocate from the end of the smallest fitting free block. */
    if (best_blocks == request) {
        uint32_t next = read_be32(vram + offset);
        if (best_previous) write_be32(vram + (best_previous - base), next);
        else *free_head = next;
    } else {
        write_be16(vram + offset + 4U, (uint16_t)(best_blocks - request));
    }
    memcpy(descriptor, result, sizeof(result));
    return 1;
}

static int descriptor_matches_source(const uint8_t *descriptor,
                                     const Nexus_V1_TitleMenuSource *source)
{
    uint16_t size = read_be16(descriptor + 2);
    return (((size >> 8) & 63U) * 8U) == source->width &&
        (size & 255U) == source->height && read_be16(descriptor + 4) == 0x80U &&
        read_be16(descriptor + 8) * 8U ==
            (unsigned)source->width * source->height / 2U;
}

int nexus_v1_title_menu_release_sprite(
    uint16_t sprite_id, const uint8_t *descriptor, size_t descriptor_size,
    int descriptor_join_verified, uint8_t *vram, size_t vram_size,
    uint32_t *free_head)
{
    Nexus_V1_TitleMenuSource source;
    uint16_t blocks;
    if (!descriptor || descriptor_size != 10u || !descriptor_join_verified ||
        !nexus_v1_title_menu_sprite_source(sprite_id, &source) ||
        !descriptor_matches_source(descriptor, &source) ||
        (read_be16(descriptor + 6) & 0xfc0fU) != 0x5000U) return 0;
    /* The menu allocator reserves 16-bit pixel storage, even though the
     * descriptor describes a packed 4bpp image. Release the reservation. */
    blocks = (uint16_t)(((unsigned)source.width * source.height * 2U + 31U) / 32U);
    return nexus_v1_scene_vram_release(vram, vram_size, free_head,
        (uint32_t)read_be16(descriptor) * 8u, blocks);
}

static int title_menu_source_valid(const uint8_t *title, size_t size)
{
    uint64_t fingerprint = UINT64_C(1469598103934665603);
    size_t i;
    if (!title || size != 112216U) return 0;
    for (i = 0; i < size; ++i) {
        fingerprint ^= title[i];
        fingerprint *= UINT64_C(1099511628211);
    }
    return fingerprint == UINT64_C(0x064414f722d0409c);
}

int nexus_v1_title_menu_command_prefix(
    const Nexus_V1_TitleMenuLayoutSprite *sprite,
    const uint8_t *descriptor, size_t descriptor_size,
    int descriptor_join_verified, uint16_t link,
    uint8_t *output, size_t output_size)
{
    Nexus_V1_TitleMenuSource source;
    uint8_t prefix[16];
    if (!sprite || !descriptor || descriptor_size != 10U ||
        !descriptor_join_verified || !output || output_size < sizeof(prefix) ||
        (sprite->control_flags != 0U && sprite->control_flags != 0x10U) ||
        !nexus_v1_title_menu_sprite_source(sprite->sprite_id, &source) ||
        sprite->width != source.width || sprite->height != source.height ||
        !descriptor_matches_source(descriptor, &source))
        return 0;
    write_be16(prefix, (uint16_t)(0x1000U | sprite->control_flags));
    write_be16(prefix + 2, link);
    write_be16(prefix + 4, read_be16(descriptor + 4));
    write_be16(prefix + 6, read_be16(descriptor + 6));
    write_be16(prefix + 8, read_be16(descriptor));
    write_be16(prefix + 10, read_be16(descriptor + 2));
    write_be16(prefix + 12, (uint16_t)sprite->x);
    write_be16(prefix + 14, (uint16_t)sprite->y);
    memcpy(output, prefix, sizeof(prefix));
    return 1;
}

int nexus_v1_title_menu_descriptors_from_work_ram(
    const Nexus_V1_TitleMenuLayoutSprite *layout, size_t count,
    const uint8_t *ram, size_t ram_size, int scene_verified,
    uint8_t *output, size_t output_size)
{
    uint8_t staged[NEXUS_V1_TITLE_MENU_SPRITE_COUNT * 10U];
    size_t i;
    if (!layout || count != NEXUS_V1_TITLE_MENU_SPRITE_COUNT ||
        !ram || ram_size != 0x100000U || !scene_verified || !output ||
        output_size < sizeof(staged) ||
        ram[0x951b4U] != 0x06U || ram[0x951b5U] != 0x04U ||
        ram[0x951b6U] != 0xbeU || ram[0x951b7U] != 0x44U) return 0;
    for (i = 0; i < count; ++i) {
        Nexus_V1_TitleMenuSource source;
        const uint8_t *descriptor;
        uint8_t prefix[16];
        size_t address, bytes;
        if (!nexus_v1_title_menu_sprite_source(layout[i].sprite_id, &source)) return 0;
        descriptor = ram + 0x4be44U + (size_t)layout[i].sprite_id * 10U;
        if (!nexus_v1_title_menu_command_prefix(&layout[i], descriptor, 10U, 1, 0,
                prefix, sizeof(prefix)) ||
            (read_be16(descriptor + 6U) & 0xfc0fU) != 0x5000U) return 0;
        address = (size_t)read_be16(descriptor) * 8U;
        bytes = (size_t)source.width * source.height / 2U;
        if (address > 0x80000U || bytes > 0x80000U - address) return 0;
        memcpy(staged + i * 10U, descriptor, 10U);
    }
    memcpy(output, staged, sizeof(staged));
    return 1;
}

int nexus_v1_title_menu_layout_from_work_ram(
    const uint8_t *dm, size_t dm_size, const uint8_t *ram, size_t ram_size,
    int scene_verified, Nexus_V1_TitleMenuLayoutSprite *output, size_t output_count)
{
    uint32_t selection;
    unsigned marker;
    if (!ram || ram_size != 0x100000U || !scene_verified) return 0;
    /* 0603ffd4 reads the long at 06082d0c. The marker update at
     * 0603fc70 reads the word at 06082d10. */
    selection = ((uint32_t)read_be16(ram + 0x82d0cU) << 16U) |
                 read_be16(ram + 0x82d0eU);
    marker = read_be16(ram + 0x82d10U);
    return nexus_v1_title_menu_layout(dm, dm_size, selection, marker, output, output_count);
}

int nexus_v1_title_menu_upload_palette(
    uint16_t sprite_id, const uint8_t *descriptor, size_t descriptor_size,
    int descriptor_join_verified, const uint8_t *title_bin, size_t title_size,
    uint8_t *cram, size_t cram_size)
{
    Nexus_V1_TitleMenuSource source;
    uint16_t colour;
    size_t destination;
    if (!descriptor || descriptor_size != 10U || !descriptor_join_verified ||
        !title_bin || title_size != 112216U || !cram || cram_size != 0x1000U ||
        !nexus_v1_title_menu_sprite_source(sprite_id, &source) ||
        !descriptor_matches_source(descriptor, &source)) return 0;
    colour = read_be16(descriptor + 6);
    if ((colour & 0xfc0fU) != 0x5000U) return 0;
    destination = (size_t)(colour & 0x03f0U) * 2U;
    if (source.palette_offset > title_size - 32U || destination > cram_size - 32U)
        return 0;
    if (!title_menu_source_valid(title_bin, title_size)) return 0;
    memmove(cram + destination, title_bin + source.palette_offset, 32U);
    return 1;
}

int nexus_v1_title_menu_upload_texture(
    uint16_t sprite_id, const uint8_t *descriptor, size_t descriptor_size,
    int descriptor_join_verified, const uint8_t *title_bin, size_t title_size,
    uint8_t *vram, size_t vram_size)
{
    Nexus_V1_TitleMenuSource source;
    size_t destination, bytes;
    if (!descriptor || descriptor_size != 10U || !descriptor_join_verified ||
        !vram || vram_size != 0x80000U ||
        !nexus_v1_title_menu_sprite_source(sprite_id, &source) ||
        !descriptor_matches_source(descriptor, &source)) return 0;
    destination = (size_t)read_be16(descriptor) * 8U;
    bytes = (size_t)source.width * source.height / 2U;
    if (destination > vram_size || bytes > vram_size - destination ||
        source.image_offset > title_size || bytes > title_size - source.image_offset ||
        !title_menu_source_valid(title_bin, title_size)) return 0;
    memmove(vram + destination, title_bin + source.image_offset, bytes);
    return 1;
}

int nexus_v1_title_menu_build_sprite(
    uint16_t sprite_id, uint16_t colour, const uint8_t *title_bin, size_t title_size,
    uint8_t *vram, size_t vram_size, uint32_t *free_head,
    uint8_t *cram, size_t cram_size, uint8_t *descriptor, size_t descriptor_size)
{
    Nexus_V1_TitleMenuSource source;
    uint8_t result[10];
    size_t texture, palette, bytes;
    if (!vram || vram_size != 0x80000U || !free_head || !cram ||
        cram_size != 0x1000U || !descriptor || descriptor_size < sizeof(result) ||
        (colour & 0xfc0fU) != 0x5000U ||
        !nexus_v1_title_menu_sprite_source(sprite_id, &source) ||
        !title_menu_source_valid(title_bin, title_size)) return 0;
    if (!nexus_v1_title_menu_allocate_sprite(sprite_id, colour, vram, vram_size,
            free_head, result, sizeof(result))) return 0;
    texture = (size_t)read_be16(result) * 8U;
    palette = (size_t)(colour & 0x03f0U) * 2U;
    bytes = (size_t)source.width * source.height / 2U;
    memmove(vram + texture, title_bin + source.image_offset, bytes);
    memmove(cram + palette, title_bin + source.palette_offset, 32U);
    memcpy(descriptor, result, sizeof(result));
    return 1;
}

static int title_menu_layout_valid(const Nexus_V1_TitleMenuLayoutSprite *layout,
                                   size_t count)
{
    size_t i;
    if (!layout || count != NEXUS_V1_TITLE_MENU_SPRITE_COUNT) return 0;
    for (i = 0; i < count; ++i) {
        Nexus_V1_TitleMenuSource source;
        if (!nexus_v1_title_menu_sprite_source(layout[i].sprite_id, &source) ||
            source.width != layout[i].width || source.height != layout[i].height ||
            (layout[i].control_flags != 0 && layout[i].control_flags != 0x10U)) return 0;
    }
    return 1;
}

int nexus_v1_title_menu_build_layout(
    const Nexus_V1_TitleMenuLayoutSprite *layout, size_t count,
    const uint16_t *colours, const uint8_t *title, size_t title_size,
    uint8_t *vram, size_t vram_size, uint32_t *head,
    uint8_t *cram, size_t cram_size, uint8_t *descriptors, size_t descriptor_size)
{
    uint8_t staged_cram[0x1000], staged_descriptors[NEXUS_V1_TITLE_MENU_SPRITE_COUNT * 10];
    uint8_t *staged_vram;
    uint32_t staged_head;
    size_t i;
    int ok = 0;
    if (!title_menu_layout_valid(layout, count) || !colours || !vram || vram_size != 0x80000U ||
        !head || !cram || cram_size != sizeof(staged_cram) || !descriptors ||
        descriptor_size < sizeof(staged_descriptors)) return 0;
    staged_vram = malloc(vram_size);
    if (!staged_vram) return 0;
    memcpy(staged_vram, vram, vram_size);
    memcpy(staged_cram, cram, cram_size);
    staged_head = *head;
    for (i = 0; i < count; ++i) {
        if (!nexus_v1_title_menu_build_sprite(layout[i].sprite_id, colours[i], title,
                title_size, staged_vram, vram_size, &staged_head, staged_cram,
                cram_size, staged_descriptors + i * 10u, 10u)) goto done;
    }
    memcpy(vram, staged_vram, vram_size);
    memcpy(cram, staged_cram, cram_size);
    memcpy(descriptors, staged_descriptors, sizeof(staged_descriptors));
    *head = staged_head;
    ok = 1;
done:
    free(staged_vram);
    return ok;
}

int nexus_v1_title_menu_release_layout(
    const Nexus_V1_TitleMenuLayoutSprite *layout, size_t count,
    const uint8_t *descriptors, size_t descriptor_size, int verified,
    uint8_t *vram, size_t vram_size, uint32_t *head)
{
    uint8_t *staged;
    uint32_t staged_head;
    size_t i;
    int ok = 0;
    if (!title_menu_layout_valid(layout, count) || !descriptors || !verified ||
        descriptor_size < count * 10u || !vram || vram_size != 0x80000U || !head) return 0;
    staged = malloc(vram_size);
    if (!staged) return 0;
    memcpy(staged, vram, vram_size);
    staged_head = *head;
    for (i = count; i > 0; --i) {
        if (!nexus_v1_title_menu_release_sprite(layout[i - 1].sprite_id,
                descriptors + (i - 1u) * 10u, 10u, verified, staged, vram_size,
                &staged_head)) goto done;
    }
    memcpy(vram, staged, vram_size);
    *head = staged_head;
    ok = 1;
done:
    free(staged);
    return ok;
}

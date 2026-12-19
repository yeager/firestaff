#ifndef NEXUS_V1_TITLE_MENU_LAYOUT_H
#define NEXUS_V1_TITLE_MENU_LAYOUT_H

#include <stddef.h>
#include <stdint.h>

#define NEXUS_V1_TITLE_MENU_SPRITE_COUNT 5
#define NEXUS_V1_TITLE_MENU_MARKER_FRAMES 15

typedef struct {
    uint16_t sprite_id;
    int16_t x, y;
    uint16_t width, height;
    uint16_t control_flags;
} Nexus_V1_TitleMenuLayoutSprite;

/* Decode the shared retail DM.BIN's three-row menu table in SH-2 emission order.
 * selected_row and marker_frame must come from the caller's live menu state.
 * Marker dimensions are the observed 24x24 descriptor dimensions. The result
 * identifies sprite IDs, not their runtime VDP1 allocations. Failure leaves
 * output unchanged. */
int nexus_v1_title_menu_layout(
    const uint8_t *dm_bin, size_t dm_size, unsigned int selected_row,
    unsigned int marker_frame, Nexus_V1_TitleMenuLayoutSprite *output,
    size_t output_count);

typedef struct {
    uint16_t frame;
    uint16_t timer;
} Nexus_V1_TitleMenuMarkerClock;

/* Advance the SH-2 marker timer for a bounded elapsed value (0 through 5).
 * The original adds five once on expiry and wraps the frame at 15. */
int nexus_v1_title_menu_marker_advance(
    Nexus_V1_TitleMenuMarkerClock *clock, unsigned int elapsed);

/* Return the Japanese TITLE.BIN image and palette offsets for a marker ID.
 * The caller authenticates the source file before consuming these spans. */
int nexus_v1_title_menu_marker_span(
    unsigned int frame, size_t *image_offset, size_t *palette_offset);

typedef struct {
    size_t image_offset, palette_offset;
    uint16_t width, height;
} Nexus_V1_TitleMenuSource;

/* Resolve a Japanese runtime sprite ID to its retail TITLE.BIN spans.
 * The caller authenticates TITLE.BIN before consuming the returned offsets.
 * Failure leaves output unchanged. */
int nexus_v1_title_menu_sprite_source(uint16_t sprite_id,
                                      Nexus_V1_TitleMenuSource *output);

/* Build a mode-0 descriptor using the live VDP1 allocation and CRAM colour
 * bank returned by the caller's allocator. Values are Saturn bus words.
 * The output is the ten-byte runtime descriptor. */
int nexus_v1_title_menu_describe_sprite(
    uint16_t sprite_id, uint16_t source_address, uint16_t colour,
    uint8_t *output, size_t output_size);

/* Allocate the original 32-byte VRAM blocks from a caller-owned Saturn
 * free list and build a menu descriptor. Nodes contain a big-endian next
 * pointer and a 16-bit block count. The head uses the 0x25c00000 VRAM
 * address space. The descriptor, head and VRAM must be distinct. */
int nexus_v1_title_menu_allocate_sprite(
    uint16_t sprite_id, uint16_t colour, uint8_t *vram, size_t vram_size,
    uint32_t *free_head, uint8_t *descriptor, size_t descriptor_size);

/* Return the allocation owned by a joined menu descriptor to the VRAM pool.
 * Retire all references first. Failure leaves the pool unchanged. */
int nexus_v1_title_menu_release_sprite(
    uint16_t sprite_id, const uint8_t *descriptor, size_t descriptor_size,
    int descriptor_join_verified, uint8_t *vram, size_t vram_size,
    uint32_t *free_head);

/* Encode the eight words written for a normal menu sprite by the SH-2
 * command builder. The caller binds the 10-byte runtime descriptor to
 * sprite->sprite_id and supplies the allocator's link word. The remaining
 * command words belong to the caller. Failure leaves output unchanged. */
int nexus_v1_title_menu_command_prefix(
    const Nexus_V1_TitleMenuLayoutSprite *sprite,
    const uint8_t *descriptor, size_t descriptor_size,
    int descriptor_join_verified, uint16_t link,
    uint8_t *output, size_t output_size);

/* Gather the active layout's descriptors from the Japanese scene's
 * high work RAM descriptor table. Failure leaves output unchanged. */
int nexus_v1_title_menu_descriptors_from_work_ram(
    const Nexus_V1_TitleMenuLayoutSprite *layout, size_t count,
    const uint8_t *ram, size_t ram_size, int scene_verified,
    uint8_t *output, size_t output_size);

/* Decode the current menu selection and marker frame from the active
 * Japanese scene's work RAM, then build the corresponding DM.BIN layout. */
int nexus_v1_title_menu_layout_from_work_ram(
    const uint8_t *dm, size_t dm_size, const uint8_t *ram, size_t ram_size,
    int scene_verified, Nexus_V1_TitleMenuLayoutSprite *output, size_t output_count);

/* Copy one authenticated Japanese TITLE.BIN sprite palette into its
 * descriptor's Saturn CRAM bank. The caller binds the descriptor to the
 * sprite ID and supplies the live CRAM image. Failure leaves CRAM unchanged. */
int nexus_v1_title_menu_upload_palette(
    uint16_t sprite_id, const uint8_t *descriptor, size_t descriptor_size,
    int descriptor_join_verified, const uint8_t *title_bin, size_t title_size,
    uint8_t *cram, size_t cram_size);

/* Copy the authenticated sprite's packed 4bpp image to the descriptor's
 * VDP1 VRAM allocation. Failure leaves VRAM unchanged. */
int nexus_v1_title_menu_upload_texture(
    uint16_t sprite_id, const uint8_t *descriptor, size_t descriptor_size,
    int descriptor_join_verified, const uint8_t *title_bin, size_t title_size,
    uint8_t *vram, size_t vram_size);

/* Allocate and upload one authenticated sprite. The caller supplies the
 * live colour-bank allocation. All buffers and the head must be distinct.
 * Failure leaves the descriptor, free list, VRAM and CRAM unchanged. */
int nexus_v1_title_menu_build_sprite(
    uint16_t sprite_id, uint16_t colour, const uint8_t *title_bin, size_t title_size,
    uint8_t *vram, size_t vram_size, uint32_t *free_head,
    uint8_t *cram, size_t cram_size, uint8_t *descriptor, size_t descriptor_size);

/* Build or retire the five sprites of an authenticated layout in emission
 * order. Colours are live CRAM words supplied by the caller. Buffers must
 * be distinct. Failure leaves all outputs unchanged. */
int nexus_v1_title_menu_build_layout(
    const Nexus_V1_TitleMenuLayoutSprite *layout, size_t count,
    const uint16_t *colours, const uint8_t *title_bin, size_t title_size,
    uint8_t *vram, size_t vram_size, uint32_t *free_head,
    uint8_t *cram, size_t cram_size, uint8_t *descriptors, size_t descriptor_size);
int nexus_v1_title_menu_release_layout(
    const Nexus_V1_TitleMenuLayoutSprite *layout, size_t count,
    const uint8_t *descriptors, size_t descriptor_size, int descriptor_join_verified,
    uint8_t *vram, size_t vram_size, uint32_t *free_head);

#endif

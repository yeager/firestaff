#ifndef NEXUS_V1_SATURN_BKR_H
#define NEXUS_V1_SATURN_BKR_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NEXUS_V1_SATURN_BKR_MAX_IMAGE_BYTES (4U * 1024U * 1024U)
#define NEXUS_V1_SATURN_BKR_MAX_ENTRIES 128U
#define NEXUS_V1_SATURN_BKR_MAX_PARTY 4U
#define NEXUS_V1_SATURN_BKR_NEXUS_PAYLOAD_BYTES 20480U

typedef struct {
    char name[12];
    uint8_t language;
    char comment[11];
    uint32_t timestamp_minutes;
    uint32_t payload_bytes;
    uint32_t payload_offset;
    uint32_t first_block;
    uint32_t allocated_block_count;
} Nexus_V1_SaturnBkrEntry;

/* Geometry decoded from the retail menu control record used by
 * FUN_0603242c. Coordinates are NBG0 pixels. */
typedef struct {
    unsigned columns, rows, selected_index;
    unsigned origin_x, origin_y, step_x, step_y;
} Nexus_V1_SaturnBkrLoadGrid;

/* Decode the active Load control's bus-order record. The caller establishes
 * that this is the Load control for the current frame. */
int nexus_v1_saturn_bkr_decode_load_grid(const uint8_t *control, size_t size,
    Nexus_V1_SaturnBkrLoadGrid *grid);

/* Logical fields used by the retail menu cursor handler. */
typedef struct {
    unsigned column, row, first_column, first_row;
    unsigned visible_columns, visible_rows, columns, rows, flags;
} Nexus_V1_SaturnBkrLoadCursor;

enum {
    NEXUS_BKR_CURSOR_UP = 0, NEXUS_BKR_CURSOR_RIGHT = 1,
    NEXUS_BKR_CURSOR_DOWN = 2, NEXUS_BKR_CURSOR_LEFT = 3
};

int nexus_v1_saturn_bkr_decode_load_cursor(const uint8_t *control, size_t size,
    Nexus_V1_SaturnBkrLoadCursor *cursor);
/* Apply one direction as in FUN_06032266, including wrapping and scrolling.
 * Callback dispatch and global dirty flags remain caller-owned. */
int nexus_v1_saturn_bkr_move_load_cursor(Nexus_V1_SaturnBkrLoadCursor *cursor,
    unsigned direction);

enum {
    NEXUS_BKR_DEVICE_INTERNAL = 0, NEXUS_BKR_DEVICE_CARTRIDGE = 1,
    NEXUS_BKR_DEVICE_CANCEL = 2, NEXUS_BKR_DEVICE_NEUTRAL = 3
};
enum {
    NEXUS_BKR_LOAD_DEVICE = 0, NEXUS_BKR_LOAD_SLOT = 1, NEXUS_BKR_LOAD_EXIT = 2
};
enum {
    NEXUS_BKR_LOAD_ACCEPT = 4, NEXUS_BKR_LOAD_BACK = 5
};
enum {
    NEXUS_BKR_LOAD_INVALID = -1, NEXUS_BKR_LOAD_UNCHANGED = 0,
    NEXUS_BKR_LOAD_REDRAW = 1, NEXUS_BKR_LOAD_REQUEST = 2,
    NEXUS_BKR_LOAD_EXIT_REQUEST = 3
};
typedef struct {
    unsigned phase, device, cartridge_row;
    unsigned internal_mask, cartridge_mask;
} Nexus_V1_BkrLoadNavigation;

/* Bind the available retail slots and the current device and cartridge row.
 * The masks use bit zero for slot 1. Device availability remains caller-owned. */
int nexus_v1_bkr_load_navigation_init(Nexus_V1_BkrLoadNavigation *navigation,
    unsigned device, unsigned cartridge_row, unsigned internal_mask, unsigned cartridge_mask);
/* Directions use NEXUS_BKR_CURSOR_* or LOAD_ACCEPT/LOAD_BACK. A load request
 * identifies the selected device and row without applying its payload. */
int nexus_v1_bkr_load_navigation_step(Nexus_V1_BkrLoadNavigation *navigation, unsigned input);
/* Bind a moved cursor to the control's pixel geometry. A cursor outside
 * the current viewport is rejected until the viewport reaches it. */
int nexus_v1_saturn_bkr_load_grid_from_cursor(const uint8_t *control, size_t size,
    const Nexus_V1_SaturnBkrLoadCursor *cursor, Nexus_V1_SaturnBkrLoadGrid *grid);

/* Compose all active cells in the control's row-major order. The caller
 * supplies the entries bound to those cells. Failure leaves NBG0 unchanged. */
int nexus_v1_saturn_bkr_compose_load_grid_nbg0(
    const Nexus_V1_SaturnBkrLoadGrid *grid, const Nexus_V1_SaturnBkrEntry *entries,
    size_t entry_count, const uint8_t *menu, size_t menu_size,
    const uint8_t *rlowfix, size_t rlowfix_size, uint8_t *nbg0, size_t nbg0_size);

typedef struct {
    int valid;
    uint32_t image_bytes;
    uint32_t block_bytes;
    uint32_t block_count;
    uint32_t entry_count;
    uint32_t payload_bytes;
} Nexus_V1_SaturnBkrReceipt;

typedef struct {
    int valid;
    uint16_t level;
    uint16_t heading;
    uint16_t x;
    uint16_t y;
} Nexus_V1_SaturnBkrLoaderTupleReceipt;

/* A source-relative section in the retail save payload. Zero length denotes
 * an absent section. Section contents remain owned by the caller. */
typedef struct {
    uint32_t offset, bytes;
} Nexus_V1_SaturnBkrSection;

/* Bounded receipt for a retail DMNEXUS__01 through DMNEXUS__04 payload. Champion records stay
 * opaque apart from fields supported by retail decompilation and authentic
 * payload/WorkRAM captures. */
typedef struct {
    int valid;
    uint32_t payload_bytes;
    uint32_t champion_count;
    uint32_t party_leader_index;
    /* Retail FUN_0602eb4c copies record +0x06 to runtime +0x32,
     * the FACE.BIN index used by FUN_060355c4. */
    uint8_t champion_face_index[NEXUS_V1_SATURN_BKR_MAX_PARTY];
    /* Retail BKR byte +0x09 maps to champion runtime +0x35. Its domain
     * meaning is unresolved; keep the byte opaque until its consumer is bound. */
    union {
        uint8_t champion_byte_09_runtime_35[NEXUS_V1_SATURN_BKR_MAX_PARTY];
        /* Deprecated source-compatibility alias. The byte remains opaque and
         * is not established as a rune-sequence cursor. */
        uint8_t champion_rune_sequence_cursor[NEXUS_V1_SATURN_BKR_MAX_PARTY];
    };
    int32_t champion_health_current[NEXUS_V1_SATURN_BKR_MAX_PARTY];
    int32_t champion_max_health[NEXUS_V1_SATURN_BKR_MAX_PARTY];
    int32_t champion_stamina_current[NEXUS_V1_SATURN_BKR_MAX_PARTY];
    int32_t champion_stamina_max[NEXUS_V1_SATURN_BKR_MAX_PARTY];
    int32_t champion_mana_current[NEXUS_V1_SATURN_BKR_MAX_PARTY];
    int32_t champion_max_mana[NEXUS_V1_SATURN_BKR_MAX_PARTY];
    uint32_t champion_records_offset;
    uint32_t champion_record_stride;
    uint32_t champion_records_bytes;
    uint32_t declared_payload_span;
    /* FUN_0602233a writes the world, a 12-byte global section and
     * up to eight level sections into the payload directory. */
    Nexus_V1_SaturnBkrSection world_section, global_section;
    Nexus_V1_SaturnBkrSection level_sections[8];
    /* Retail Continue copies the two payload dwords at +0x10/+0x14 into an
     * eight-byte loader tuple. This receipt preserves those decoded halves;
     * it does not apply them to the Firestaff engine. */
    Nexus_V1_SaturnBkrLoaderTupleReceipt loader_tuple;
} Nexus_V1_SaturnBkrNexusPayloadReceipt;

/* Receipt for one explicitly selected card file. This only validates the
 * container and exposes proven metadata; it does not load or apply game
 * state. */
typedef struct {
    int valid;
    Nexus_V1_SaturnBkrReceipt card;
    Nexus_V1_SaturnBkrEntry entry;
    Nexus_V1_SaturnBkrNexusPayloadReceipt nexus_payload;
} Nexus_V1_SaturnBkrNexusFileReceipt;

/* Format the retail Load-panel label from a parsed directory comment.
 * The retail callback replaces a trailing N or E with NORMAL or EASY.
 * Other suffixes and non-ASCII comments remain unverified and are rejected.
 * Failure leaves the destination unchanged. */
int nexus_v1_saturn_bkr_format_slot_label(
    const Nexus_V1_SaturnBkrEntry *entry, char *out, size_t capacity);

/* Encode the supported Load label alphabet with the retail glyph converter's
 * byte representation. The returned size includes the final zero byte.
 * Glyphs may contain zero bytes, so consumers must use the returned size.
 * Unsupported characters or insufficient capacity return zero without writes. */
size_t nexus_v1_saturn_bkr_encode_slot_label(
    const Nexus_V1_SaturnBkrEntry *entry, uint8_t *out, size_t capacity);

/* Draw the source-bound glyphs at a caller-owned origin. The caller must
 * establish the active layout and slot origin. Zero glyph pixels remain
 * transparent. Invalid bounds or sources leave the plane unchanged. */
int nexus_v1_saturn_bkr_render_slot_label_at_nbg0(
    const Nexus_V1_SaturnBkrEntry *entry, unsigned origin_x, unsigned origin_y,
    const uint8_t *rlowfix, size_t rlowfix_size,
    uint8_t *nbg0, size_t nbg0_size);

/* Draw the observed 108x14 outline at a caller-owned origin. The caller
 * establishes the selected slot and color. Invalid bounds leave the plane
 * unchanged. */
int nexus_v1_saturn_bkr_render_slot_border_at_nbg0(
    unsigned origin_x, unsigned origin_y, uint8_t color_index,
    uint8_t *nbg0, size_t nbg0_size);

/* Draw the source-bound Load label into a 320x224 NBG0 index plane.
 * Requires the authenticated Japanese RLOWFIX.BIN. The retail trace places
 * the first 6x12 glyph at (26,56), with a six-pixel advance. Index zero is
 * transparent. Failure leaves the plane unchanged. This does not compose
 * palettes or other layers. */
int nexus_v1_saturn_bkr_render_slot_label_nbg0(
    const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *rlowfix, size_t rlowfix_size,
    uint8_t *nbg0, size_t nbg0_size);

/* Draw the captured empty-cell text or active cartridge heading from the
 * authenticated Japanese RLOWFIX FONT012 resources. */
int nexus_v1_saturn_bkr_render_empty_slot_nbg0(unsigned x, unsigned y,
    const uint8_t *font, size_t font_size, uint8_t *nbg0, size_t nbg0_size);
int nexus_v1_saturn_bkr_render_cartridge_heading_nbg0(
    const uint8_t *font, size_t font_size, uint8_t *nbg0, size_t nbg0_size);

/* Compose the observed cartridge-active layout. Null entries denote empty
 * slots. Cartridge entries are indexed by retail slot number minus one.
 * The selected slot is zero-based. Failure leaves NBG0 unchanged. */
int nexus_v1_saturn_bkr_compose_cartridge_load_nbg0(
    const Nexus_V1_SaturnBkrEntry *internal,
    const Nexus_V1_SaturnBkrEntry *const cartridge[4], unsigned selected,
    const uint8_t *menu, size_t menu_size, const uint8_t *font, size_t font_size,
    uint8_t *nbg0, size_t nbg0_size);

/* Compose the observed internal-memory selection with both device panels. */
int nexus_v1_saturn_bkr_compose_internal_load_nbg0(
    const Nexus_V1_SaturnBkrEntry *internal,
    const Nexus_V1_SaturnBkrEntry *const cartridge[4],
    const uint8_t *menu, size_t menu_size, const uint8_t *font, size_t font_size,
    uint8_t *nbg0, size_t nbg0_size);

/* Device 0 selects internal memory, 1 selects the cartridge, 2 selects
 * Cancel and 3 denotes the neutral selection. No slot outline is drawn. */
int nexus_v1_saturn_bkr_compose_device_selection_nbg0(
    const Nexus_V1_SaturnBkrEntry *internal,
    const Nexus_V1_SaturnBkrEntry *const cartridge[4], unsigned device,
    const uint8_t *menu, size_t menu_size, const uint8_t *font, size_t font_size,
    uint8_t *nbg0, size_t nbg0_size);

/* Draw the six Japanese glyphs of the observed Load heading from the
 * authenticated FONT012 bank in RLOWFIX. The source glyph order and
 * placement are bound to the frame-536 writer trace. Zero is transparent. */
int nexus_v1_saturn_bkr_render_load_heading_nbg0(
    const uint8_t *rlowfix, size_t rlowfix_size,
    uint8_t *nbg0, size_t nbg0_size);

/* Draw the first Load slot's retail 108x14 selection outline. The caller
 * supplies the source-bound NBG0 colour index for the current animation state.
 * The SH-2 writer stores the index on all four edges, including zero. */
int nexus_v1_saturn_bkr_render_first_slot_border_nbg0(
    uint8_t color_index, uint8_t *nbg0, size_t nbg0_size);

/* Compose the observed Japanese Load panel's NBG0 plane with the first
 * selected card. Retail FUN_0603242c supplies outline index 0x83; its
 * visible colour is animated through CRAM. This replaces the 320x224 plane
 * atomically. Other VDP layers and the live Continue transition are separate. */
int nexus_v1_saturn_bkr_compose_first_load_slot_nbg0(
    const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *menu_bpk, size_t menu_size,
    const uint8_t *rlowfix, size_t rlowfix_size,
    uint8_t *nbg0, size_t nbg0_size);

/* Palette for the observed Japanese Load NBG0 plane. The retail animation
 * writes PALT v0's current word to CRAM index 0x83. The caller supplies the
 * animation counter (0..31). Other entries retain MENU.BPK PALT words.
 * This is not a complete VDP2 CRAM image. Failure leaves out unchanged. */
int nexus_v1_saturn_bkr_load_nbg0_palette(
    const uint8_t *menu_bpk, size_t menu_size,
    const uint8_t *rhifix, size_t rhifix_size, unsigned int animation_index,
    uint16_t *out, size_t out_count);

/* FUN_06038e30 advances the PALT v0 index every four active calls.
 * Initialize after a known write. The caller owns activation and call timing. */
typedef struct {
    uint8_t displayed_index;
    uint8_t calls_until_write;
} Nexus_V1_LoadPaletteClock;

int nexus_v1_saturn_bkr_load_palette_clock_after_write(
    Nexus_V1_LoadPaletteClock *clock, unsigned int index);
/* Returns 1 on a palette write, 0 between writes, or -1 for invalid state. */
int nexus_v1_saturn_bkr_load_palette_clock_step(Nexus_V1_LoadPaletteClock *clock);

/* Parse a Saturn Backup RAM image and copy each game payload, in directory
 * order, to caller-owned storage. The destination must be at least image_size
 * bytes, which bounds the total copied payload for every valid card image.
 * No game-specific payload fields are interpreted. */
int nexus_v1_saturn_bkr_parse(
    const uint8_t *image, size_t image_size,
    Nexus_V1_SaturnBkrEntry *entries, size_t entry_capacity,
    uint8_t *payload_storage, size_t payload_capacity,
    Nexus_V1_SaturnBkrReceipt *out_receipt);

/* Validate the source-relative offsets, roster count, leader index, record
 * stride, and bounded span observed in hash-verified retail payloads. Extract
 * health, stamina, and mana pairs whose payload/runtime mappings are bound by
 * retail SH-2 decompilation. Other champion fields stay opaque. */
int nexus_v1_saturn_bkr_nexus_payload_probe(
    const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size,
    Nexus_V1_SaturnBkrNexusPayloadReceipt *out_receipt);

/* Probe one caller-selected path. The file is read only into bounded memory,
 * and succeeds only when the card contains exactly one valid DMNEXUS__01
 * payload. No card discovery or payload application occurs. */
int nexus_v1_saturn_bkr_probe_nexus_file(
    const char *path,
    Nexus_V1_SaturnBkrNexusFileReceipt *out_receipt);

/* Read the explicitly selected card and copy its single validated
 * DMNEXUS__01 payload to caller-owned storage. The caller supplies capacity;
 * on failure the receipt is cleared and no partial payload is reported.
 * This preserves the retail payload bytes and does not apply them to runtime
 * game state. */
int nexus_v1_saturn_bkr_read_nexus_file(
    const char *path,
    uint8_t *payload_out, size_t payload_capacity,
    Nexus_V1_SaturnBkrNexusFileReceipt *out_receipt);

/* Read and validate all Nexus slots from one bounded card snapshot. Bit zero
 * denotes slot 1. An empty valid card succeeds with mask zero. Duplicate or
 * malformed Nexus entries fail and clear the outputs. Entry offsets refer
 * to the parsed snapshot's payload storage and are metadata only. */
int nexus_v1_saturn_bkr_read_nexus_directory(
    const char *path, Nexus_V1_SaturnBkrEntry entries[4], unsigned *mask);

/* Read an explicitly selected retail slot (1 through 4). Each slot must
 * have exactly one matching directory entry and a valid payload. */
int nexus_v1_saturn_bkr_read_nexus_slot(
    const char *path, unsigned slot, uint8_t *payload_out, size_t payload_capacity,
    Nexus_V1_SaturnBkrNexusFileReceipt *out_receipt);

#ifdef __cplusplus
}
#endif

#endif

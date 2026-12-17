#ifndef FIRESTAFF_CSB_V1_CSBWIN_LAYOUT_0232_H
#define FIRESTAFF_CSB_V1_CSBWIN_LAYOUT_0232_H

#include <stddef.h>
#include <stdint.h>

/* CSBWin expands GRAPHICS.DAT item 0x232 to Data::Byte1830.  It is a
 * 0x722-byte configuration record, not a bitmap.  These offsets are relative
 * to Byte1830 and follow Data.h / CSBCode.cpp's post-expand byte swaps. */
#define CSB_V1_CSBWIN_LAYOUT_0232_DECODED_SIZE 0x722u

typedef struct {
    int16_t x1;
    int16_t x2;
    int16_t y1;
    int16_t y2;
} CSB_V1_CSBWinRect0232;

#define CSB_V1_CSBWIN_LAYOUT_0232_ICON_COUNT 46u
#define CSB_V1_CSBWIN_LAYOUT_0232_OBJECT_GRAPHIC_GROUPS 7u
#define CSB_V1_CSBWIN_LAYOUT_0232_DEFAULT_GRAPHIC_COUNT 70u
/* The always-present HUD contains the four direction buttons plus movement
 * and magic controls. ReDMCSB DEFS.H:8152 declares F0345 as the separate
 * inventory food/water/poison panel owner. */
#define CSB_V1_CSBWIN_LAYOUT_0232_HUD_MATERIAL_COUNT 2u
#define CSB_V1_CSBWIN_LAYOUT_0232_INVENTORY_SLOT_FIRST 8u
#define CSB_V1_CSBWIN_LAYOUT_0232_INVENTORY_SLOT_COUNT 30u
#define CSB_V1_CSBWIN_LAYOUT_0232_OBJECT_GRAPHIC_FIRST 42u
#define CSB_V1_CSBWIN_LAYOUT_0232_VIEWPORT_PALETTE_COUNT 6u
#define CSB_V1_CSBWIN_LAYOUT_0232_PALETTE_COLOR_COUNT 16u

typedef struct {
    int16_t pixel_x;
    int16_t pixel_y;
    int16_t object_type;
} CSB_V1_CSBWinIconDisplay0232;

typedef struct {
    int valid;
    CSB_V1_CSBWinRect0232 party_direction[4];
    CSB_V1_CSBWinRect0232 eye_box;
    CSB_V1_CSBWinRect0232 mouth_box;
    CSB_V1_CSBWinRect0232 poison_box;
    CSB_V1_CSBWinRect0232 food_water_box;
    CSB_V1_CSBWinRect0232 food_label_box;
    CSB_V1_CSBWinRect0232 water_label_box;
    CSB_V1_CSBWinRect0232 movement_box;
    CSB_V1_CSBWinRect0232 magic_box;
    CSB_V1_CSBWinIconDisplay0232 icon_display[
        CSB_V1_CSBWIN_LAYOUT_0232_ICON_COUNT];
    uint16_t object_graphic_first[
        CSB_V1_CSBWIN_LAYOUT_0232_OBJECT_GRAPHIC_GROUPS];
    uint16_t default_graphic_list[
        CSB_V1_CSBWIN_LAYOUT_0232_DEFAULT_GRAPHIC_COUNT];
    /* CSBWin Data.h::Palette552. ReadTablesFromGraphicsFile() byte-swaps
     * these six native ST RGB palettes after expanding item 0x232, then the
     * boot path installs Palette552[0]. Values are 0x0RGB ST words. */
    uint16_t viewport_palettes[
        CSB_V1_CSBWIN_LAYOUT_0232_VIEWPORT_PALETTE_COUNT][
        CSB_V1_CSBWIN_LAYOUT_0232_PALETTE_COLOR_COUNT];
    int16_t palette_brightness[CSB_V1_CSBWIN_LAYOUT_0232_VIEWPORT_PALETTE_COUNT];
    int16_t torch_light_power[16];
} CSB_V1_CSBWinLayout0232;

typedef enum {
    CSB_V1_CSBWIN_HUD_MATERIAL_DIRECTION = 0,
    CSB_V1_CSBWIN_HUD_MATERIAL_FOOD_WATER,
    CSB_V1_CSBWIN_HUD_MATERIAL_FOOD_LABEL,
    CSB_V1_CSBWIN_HUD_MATERIAL_WATER_LABEL,
    CSB_V1_CSBWIN_HUD_MATERIAL_POISON,
    CSB_V1_CSBWIN_HUD_MATERIAL_MOVEMENT,
    CSB_V1_CSBWIN_HUD_MATERIAL_MAGIC
} CSB_V1_CSBWinHudMaterialKind0232;

typedef struct {
    CSB_V1_CSBWinHudMaterialKind0232 kind;
    uint16_t graphic_index;
    uint16_t source_x;
    CSB_V1_CSBWinRect0232 destination;
} CSB_V1_CSBWinHudMaterial0232;

typedef struct {
    int valid;
    size_t count;
    CSB_V1_CSBWinHudMaterial0232 entries[
        CSB_V1_CSBWIN_LAYOUT_0232_HUD_MATERIAL_COUNT];
} CSB_V1_CSBWinHudMaterialPlan0232;

/* CSBWin Character.cpp::DrawItem takes a 16x16 icon from C042..C048.
 * The C232 Word612 table supplies the first object-name index in each atlas;
 * IconDisplay[8..37] supplies the corresponding inventory destinations in
 * the 224x136 C017 viewport. */
typedef struct {
    int valid;
    uint16_t graphic_index;
    uint16_t source_x;
    uint16_t source_y;
    CSB_V1_CSBWinIconDisplay0232 destination;
} CSB_V1_CSBWinInventoryIconMaterial0232;

/* F0292 draws each living champion's facing icon into the screen cell
 * selected by Cell and party direction. Array positions are champion indices. */
typedef struct {
    int living;
    uint8_t cell;
    uint8_t direction;
} CSB_V1_CSBWinChampionIcon0232;

/* A source image resolver is deliberately supplied by the caller.  C232 is
 * a layout record; it never owns a synthetic replacement for a missing
 * GRAPHICS.DAT image.  Pixels stay valid for the whole composition call. */
typedef int (*CSB_V1_CSBWinHudPixelResolver0232)(
    void *user_data, uint16_t graphic_index, const uint8_t **out_pixels,
    int *out_width, int *out_height);

int csb_v1_csbwin_layout_0232_draw_champion_icons(
    const CSB_V1_CSBWinLayout0232 *layout,
    const CSB_V1_CSBWinChampionIcon0232 champions[4],
    int party_direction, int held_icon_ordinal,
    CSB_V1_CSBWinHudPixelResolver0232 resolver, void *resolver_user_data,
    uint8_t *pixels, size_t size);

typedef struct {
    int valid;
    size_t material_count;
    uint32_t source_hash;
    uint32_t composed_hash;
} CSB_V1_CSBWinHudCompositionReceipt0232;

/* Decode only the source-owned layout record.  The caller owns decompression
 * of graphic 0x232 and can decide independently whether its graphics package
 * is admitted for runtime use. */
int csb_v1_csbwin_layout_0232_decode(
    const uint8_t *decoded_graphic, size_t decoded_size,
    CSB_V1_CSBWinLayout0232 *out_layout);

/* Read and LZW-decompress standard CSBWin/Atari GRAPHICS.DAT item 0x232,
 * then decode its source layout. The file must expose the original 563-item
 * DMCSB1 index and item 0x232 must expand to exactly 0x722 bytes. */
int csb_v1_csbwin_layout_0232_read_graphics_dat(
    const char *graphics_dat_path, CSB_V1_CSBWinLayout0232 *out_layout);

/* ReDMCSB PANEL.C F0337. The caller supplies the map's source multiplier,
 * PARTY_INFO MagicalLightAmount and both hand-slot torch charges for all
 * champions; the five brightest torches contribute to the selected row. */
int csb_v1_csbwin_layout_0232_select_light_palette(
    const CSB_V1_CSBWinLayout0232 *layout, int experience_multiplier,
    int magical_light, const uint8_t torch_charges[8], uint8_t *out_palette_index);

/* Rectangles use inclusive CSBWin screen coordinates. */
int csb_v1_csbwin_layout_0232_rect_is_screen_valid(
    const CSB_V1_CSBWinRect0232 *rect);

/* Build CSBWin's source-owned always-visible HUD material composition.
 * Direction uses a 19-pixel slice from C028. ReDMCSB DEFS.H:8152 declares
 * F0345_INVENTORY_DrawPanel_FoodWaterPoisoned as transient inventory content. */
int csb_v1_csbwin_layout_0232_build_hud_material_plan(
    const CSB_V1_CSBWinLayout0232 *layout,
    CSB_V1_CSBWinHudMaterialPlan0232 *out_plan);

/* Build the precise source-atlas crop and C017-local destination used by
 * DrawItem(squareNumber = source_slot + 8, object_name_index).  The caller
 * owns the actual source pixels and must reject an unresolved atlas. */
int csb_v1_csbwin_layout_0232_build_inventory_icon_material(
    const CSB_V1_CSBWinLayout0232 *layout, uint16_t source_slot,
    uint16_t object_name_index,
    CSB_V1_CSBWinInventoryIconMaterial0232 *out_material);

/* C232 face rectangles include their one-pixel frames and are local
 * to C017. Resolve the 16x16 inner controls after viewport placement.
 * Commands are the ReDMCSB G0449 C070/C071 values. */
int csb_v1_csbwin_layout_0232_inventory_face_at_point(
    const CSB_V1_CSBWinLayout0232 *layout, int viewport_x, int viewport_y,
    int x, int y, int *out_command);

/* CSBWin Character.cpp::DisplayBackpackItem uses IconDisplay[n + 8] as an
 * inclusive 18x18 screen-space slot rectangle after C017 is copied to its
 * viewport origin. Returns one matching raw C00..C29 slot, never a PC3.4
 * inventory-zone approximation. */
int csb_v1_csbwin_layout_0232_inventory_slot_at_point(
    const CSB_V1_CSBWinLayout0232 *layout, int viewport_x, int viewport_y,
    int x, int y, uint16_t *out_source_slot);

/* Atomically overlay C232's original indexed HUD materials onto a 320x200
 * logical frame. Every one of the ten original records must resolve with
 * sufficient source pixels; otherwise the caller's frame and receipt remain
 * unchanged/invalid.
 * This is intentionally only the C232 source-owned panel layer.  Dungeon,
 * party-state and DSA execution retain their independent CSBWin owners. */
int csb_v1_csbwin_layout_0232_compose_hud(
    const CSB_V1_CSBWinHudMaterialPlan0232 *plan,
    CSB_V1_CSBWinHudPixelResolver0232 resolver, void *resolver_user_data,
    uint8_t *out_pixels, size_t out_size,
    CSB_V1_CSBWinHudCompositionReceipt0232 *out_receipt);

#endif

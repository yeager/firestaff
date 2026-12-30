#ifndef CSB_V1_INSCRIPTION_PRESENTATION_H
#define CSB_V1_INSCRIPTION_PRESENTATION_H

#include "csb_v1_runtime_pc34_compat.h"

/* ReDMCSB DEFS.H MEDIA020/MEDIA720 and DUNVIEW.C F0107.  This describes
 * source-owned material only; callers must still obtain the pixels from the
 * selected CSB archive and must not substitute a DM1 cache entry. */
typedef struct CSB_V1_InscriptionPresentationPlan {
    int valid;
    unsigned int font_graphic;
    int glyph_width;
    int glyph_height;
    int transparent_colour;
    int fixed_geometry;
    int line_y[4];
} CSB_V1_InscriptionPresentationPlan;

/* F0168 inscription output is a sequence of M648 cell indices, including
 * zero for A. 0x80 separates lines and 0x81 terminates the sequence. */
int csb_v1_m648_decode_glyphs(const CSB_V1_RuntimeProfile *runtime,
                               uint16_t text_thing, uint8_t *out,
                               size_t capacity, size_t *out_size);

typedef struct CSB_V1_VisibleInscriptionReceipt {
    int valid;
    int front_wall_has_inscription;
    int map_x;
    int map_y;
    uint16_t selected_text_thing;
    char source_text[256];
} CSB_V1_VisibleInscriptionReceipt;

typedef struct CSB_V1_WallAspectInscriptionReceipt {
    int valid;
    int view_wall_index;
    int wall_cell;
    int map_x;
    int map_y;
    uint16_t selected_text_thing;
    int line_count;
    int unreadable_shift_x_is_raster_width;
    int unreadable_shift_y;
} CSB_V1_WallAspectInscriptionReceipt;

typedef struct CSB_V1_F31InventorySlotRectangle {
    int x;
    int y;
    int width;
    int height;
} CSB_V1_F31InventorySlotRectangle;

int csb_v1_media720_f0281_rename_origin(
    const uint8_t *layout, size_t size, int be, int title,
    int *out_x, int *out_y);
int csb_v1_fmtowns_f0281_rename_origin(
    const uint8_t *layout, size_t size, int title, int *out_x, int *out_y);

/* F0281/G2045 native rename command at a viewport-relative point. */
int csb_v1_fmtowns_f0281_rename_command_at_point(
    const uint8_t *layout, size_t size, int x, int y);

typedef struct CSB_V1_F31JPrintableSubstringReceipt {
    int valid;
    size_t source_begin;
    size_t source_end;
    size_t output_size;
    int pixel_width;
    int japanese_character_count;
    int ank_character_count;
    int stopped_at_explicit_break;
} CSB_V1_F31JPrintableSubstringReceipt;

/* ENTRANCE.C F0441: select a 14x13 C011 row using native C696/CDATA zones. */
int csb_v1_media720_entrance_button_blit(const uint8_t *layout, size_t size,
    int big_endian, const uint8_t *buttons, int width, int height, int resume,
    uint8_t *screen, size_t screen_stride, size_t screen_size);

/* ENTRANCE.C F0441: C011's 14x13 row at C435/C436. */
int csb_v1_fmtowns_entrance_button_blit(const uint8_t *layout, size_t size,
    const uint8_t *buttons, int width, int height, int resume,
    uint8_t *screen, size_t screen_size);

/* ReDMCSB COORD.C F0635/F0788, native C427/C430/C431 entrance zones. */
int csb_v1_media720_f0635_amiga_entrance_origin(
    const uint8_t *layout, size_t size, int zone_index,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y);

/* COORD.C F0635/F0788 for the F31 C430/C431 doors and C432 viewport. */
int csb_v1_media720_f0635_entrance_origin(
    const uint8_t *layout, size_t size, int big_endian, int zone_index,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y);

/* CHAMDRAW.C F0287 resolves the native C195..C206 bar zones.
 * Screen-space rectangle and bottom-up colored height, in pixels. */
int csb_v1_media720_f0287_bar(const uint8_t *layout, size_t size, int big_endian,
    int champion, int bar, int current, int maximum,
    int *x, int *y, int *width, int *height, int *colored_height);

/* F0290/F0289: resolve the seven-character numeric value through C696.
 * The returned coordinates are viewport-local glyph top-left. */
int csb_v1_media720_f0290_value_origin(
    const uint8_t *layout, size_t size, int big_endian, int value_index,
    int *out_x, int *out_y);

/* PANEL.C F0354 resolves the selected C175..C178 screen portrait zone. */
int csb_v1_media720_f0354_portrait_origin(
    const uint8_t *layout, size_t size, int big_endian, int champion_index,
    int *out_x, int *out_y);

/* F0292/F0650 resolves the F31 C163 status name at its left-centered anchor. */
/* F0818 selects the Japanese font for a leading ESC or any high-bit byte. */
int csb_v1_f31j_f0818_is_japanese(const uint8_t *text, size_t size);
int csb_v1_media720_f0292_status_name_origin(
    const uint8_t *layout, size_t size, int big_endian, int champion_index,
    int *out_x, int *out_y);

/* CHAMDRAW.C F0623/F0650 resolves C015/C016 and their centered
 * damage text through the selected MEDIA720 C696 layout. */
typedef struct CSB_V1_Media720DamageGeometry {
    int x, y, source_x, width, height, text_x, text_y;
} CSB_V1_Media720DamageGeometry;
int csb_v1_media720_f0623_damage_geometry(
    const uint8_t *layout, size_t size, int big_endian, int champion_index,
    int inventory_champion, size_t text_length, CSB_V1_Media720DamageGeometry *out);

/* ACTIDRAW.C F0386 resolves each C089/C093 action cell and icon
 * through MEDIA720 C696, in screen coordinates. */
typedef struct CSB_V1_Media720ActionIconGeometry {
    int x, y, width, height, icon_x, icon_y;
} CSB_V1_Media720ActionIconGeometry;
int csb_v1_media720_f0386_action_icon_geometry(
    const uint8_t *layout, size_t size, int big_endian, int champion_index,
    CSB_V1_Media720ActionIconGeometry *out);

/* F31E F0341/F0340/F0644 scroll line top, in viewport coordinates. */
/* F0341 counts lines after clearing the first separator. */
/* F0340 maps the F0168 scroll glyph bank to M653 indices. */
int csb_v1_f31e_scroll_glyph_pc34(unsigned char glyph);
int csb_v1_f0341_scroll_center_lines(const char *text);
int csb_v1_f31e_scroll_line_top_pc34(int anchor_y, int line_count, int line_index);

/* F0292/F0648 resolves the C553 name/title against the native layout. */
int csb_v1_media720_f0292_identity_origin(
    const uint8_t *layout, size_t size, int big_endian, size_t text_length,
    int *out_x, int *out_y);

/* F31J F0645/F0648 measure the entire native name/title using
 * F0952 ANK/SJIS widths before resolving C553. */
int csb_v1_media720_f0292_japanese_identity_origin(
    const uint8_t *layout, size_t size, int big_endian,
    const uint8_t *text, size_t text_size, int *out_x, int *out_y);

/* PANEL.C F0345/F0344 and COORD.C F0635/F0637, viewport-local. */
typedef struct CSB_V1_F31FoodWaterLayout {
    int panel_x, panel_y;
    int label_x[3], label_y[3];
    int bar_x[2], bar_y[2], bar_width, bar_height;
} CSB_V1_F31FoodWaterLayout;

/* F31/Amiga F0344 shifts the shadow by G2097 on both axes. */
typedef struct CSB_V1_F31FoodWaterBar {
    int x, y, width, height, shadow_x, shadow_y, color;
} CSB_V1_F31FoodWaterBar;
int csb_v1_media720_f0344_food_water_bar(
    const CSB_V1_F31FoodWaterLayout *layout, int bar, int amount,
    int shadow_offset, CSB_V1_F31FoodWaterBar *out);

/* A zero width and height for label 2 means C032 is not requested. */
int csb_v1_media720_f0345_food_water_layout(
    const uint8_t *layout, size_t size, int big_endian,
    const int label_width[3], const int label_height[3],
    CSB_V1_F31FoodWaterLayout *out);

/* PANEL.C F0351 resolves C557/C559 through native C101. Coordinates
 * are viewport-relative text baselines, not framebuffer coordinates. */
int csb_v1_media720_f0351_text_origins(
    const uint8_t *layout, size_t size, int big_endian,
    int *skill_x, int *skill_y, int *stat_x, int *stat_y);

/* F31E F0342 resets the F0335 text baseline after the name. */
int csb_v1_fmtowns_f0342_english_text_origin(
    const uint8_t *layout, size_t size, int *out_x, int *out_y);

/* F0648 resolves a Latin text bitmap against a native viewport zone.
 * Also supports F0649 magic-map symbols C615..C618. */
/* F0379/F0649 centered rest-screen text in the native viewport. */
int csb_v1_media720_f0379_rest_text_origin(
    const uint8_t *layout, size_t size, int be, size_t length, int *x, int *y);
int csb_v1_media720_f0379_rest_japanese_origin(
    const uint8_t *layout, size_t size, int be, int *x, int *y);

int csb_v1_media720_f0648_text_origin(
    const uint8_t *layout, size_t size, int big_endian, int zone,
    size_t text_length, int *out_x, int *out_y);

/* F31E F0355 labels C547..C549. F31J has no corresponding text calls. */
int csb_v1_media720_f0355_label_origin(
    const uint8_t *layout, size_t size, int big_endian, int label_index,
    int *out_x, int *out_y);

int csb_v1_inscription_presentation_plan(
    CSB_V1_VariantId variant,
    CSB_V1_InscriptionPresentationPlan *out);

int csb_v1_visible_front_inscription_receipt(
    const CSB_V1_RuntimeProfile *runtime,
    CSB_V1_VisibleInscriptionReceipt *out);

int csb_v1_inscription_media720_f0635_lines(
    const uint8_t *layout, size_t size, int big_endian,
    int out_center_x[4], int out_bottom_y[4]);

/* COORD.C F0635: C696 zone relative to the centered C101 panel.
 * Accepts Amiga and FM Towns byte order. required_type is the source
 * alignment type, or -1 to accept the types supported by this helper.
 * Returns the fully visible bitmap origin. */
int csb_v1_media720_f0635_amiga_panel_anchor(
    const uint8_t *layout, size_t size, int zone, int required_type,
    int width, int height, int *out_x, int *out_y);

/* Resolve the native MEDIA720 F0107 wall-ornament anchor from C696.  The
 * caller supplies the already-scaled bitmap dimensions because F0635 places
 * the decoded/derived bitmap against the source layout anchor. */
int csb_v1_inscription_media720_f0635_wall_ornament_anchor(
    const uint8_t *layout, size_t size, int big_endian,
    int coordinate_set, int view_wall_index,
    int bitmap_width, int bitmap_height,
    int *out_x, int *out_y);

/* F0172 publishes the last C127 sensor's portrait ordinal for this wall. */
int csb_v1_fmtowns_front_wall_portrait_index(const CSB_V1_RuntimeProfile *runtime);
/* F0172 portrait selection for native Atari and FM Towns. */
int csb_v1_front_wall_portrait_index(const CSB_V1_RuntimeProfile *runtime);
/* F0107 blits one 32x29 C026 cell into C737 with C01 transparent. */
int csb_v1_fmtowns_f0107_wall_portrait_blit(
    const uint8_t *layout, size_t layout_size, int portrait_index,
    const uint8_t *atlas, int atlas_width, int atlas_height, int atlas_stride,
    uint8_t *viewport, int viewport_width, int viewport_height, int viewport_stride);

/* A31/A35 use the same C026 atlas and C737 zone, with big-endian C696. */
int csb_v1_amiga_f0107_wall_portrait_blit(
    const uint8_t *layout, size_t layout_size, int portrait_index,
    const uint8_t *atlas, int atlas_width, int atlas_height, int atlas_stride,
    uint8_t *viewport, int viewport_width, int viewport_height, int viewport_stride);

/* F31 F0107/F0104 restores M712 from the current D1C wall before M648.
 * The native negative bitmap is the transparent 4x26 crop at (90,28). */
int csb_v1_fmtowns_f0107_inscription_wall_patch(
    int variant_id, const uint8_t *layout, size_t layout_size,
    const uint8_t *wall, int wall_width, int wall_height, int wall_stride,
    uint8_t *viewport, int viewport_width, int viewport_height, int viewport_stride);

/* Resolve a C2500 object bitmap through the selected F31 C696 record using
 * COORD.C F0635's object-pile translation. */
int csb_v1_media720_f0635_object_origin(
    const uint8_t *layout, size_t size, int zone_index,
    int bitmap_width, int bitmap_height, int shift_x, int shift_y,
    int *out_x, int *out_y);
/* F31 F0377/F0664. Returns 1 for the wooden thud and 2 for
 * pressing a closed imaginary wall. Zero means no knock. */
int csb_v1_media720_f0664_wall_knock_kind(
    const uint8_t *layout, size_t size, int big_endian, int square,
    int wall_ordinal, int x, int y);
int csb_v1_fmtowns_f0664_wall_knock_kind(
    const uint8_t *layout, size_t size, int square, int wall_ordinal,
    int x, int y);
/* F31 F0377 uses the C05 rectangle copied by F0110 from F0791 C1953.
 * The native door button is graphic 453. Coordinates are viewport-local. */
/* MEDIA720 F0110/F0377, D1C C1953, native M634 8x9. */
int csb_v1_media720_f0377_door_button_contains(
    const uint8_t *layout, size_t size, int big_endian, int x, int y);
int csb_v1_fmtowns_f0377_door_button_contains(
    const uint8_t *layout, size_t size, int x, int y);
/* Big-endian C696 counterpart used by the original CSB Amiga MEDIA720
 * C2500 object zones. */
int csb_v1_media720_f0635_amiga_object_origin(
    const uint8_t *layout, size_t size, int zone_index,
    int bitmap_width, int bitmap_height, int shift_x, int shift_y,
    int *out_x, int *out_y);

/* ReDMCSB COORD.C F0635 native MEDIA720 floor-pit placement for C850/C851.
 * `big_endian` selects the original Amiga layout byte order; F31 is LE. */
int csb_v1_media720_f0635_floorpit_origin(
    const uint8_t *layout, size_t size, int big_endian,
    int zone_index, int bitmap_width, int bitmap_height,
    int *out_x, int *out_y);

/* F0635 origins for MEDIA720 F0676/F0677 D3L2/D3R2 front stairs. */
int csb_v1_media720_f0635_stairs_front_d3_origin(
    const uint8_t *layout, size_t size, int big_endian, int zone_index,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y);

/* F0635 origins for MEDIA720 D2/D1 front stair zones. */
int csb_v1_media720_f0635_stairs_front_d12_origin(
    const uint8_t *layout, size_t size, int big_endian, int zone_index,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y);

/* Amiga compatibility wrapper retained for existing call sites. */
int csb_v1_media720_f0635_amiga_floorpit_origin(
    const uint8_t *layout, size_t size, int zone_index,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y);
/* Resolve F0104 against the boot-owned decoded C696 layout. */
int csb_v1_fmtowns_media720_floorpit_layout_origin(
    const uint8_t *layout, size_t layout_size, int graphic_index,
    int zone_index, int bitmap_width, int bitmap_height, int *out_x, int *out_y);

int csb_v1_fmtowns_media720_floorpit_origin(
    const uint8_t *graphics, size_t graphics_size, int graphic_index,
    int zone_index, int bitmap_width, int bitmap_height,
    int *out_x, int *out_y);
/* ReDMCSB COORD.C F0635 for MEDIA720 F0108 floor-ornament zones C1500..C1532. */
int csb_v1_media720_f0635_amiga_floor_ornament_origin(
    const uint8_t *layout, size_t size, int graphic_index, int zone_index,
    int bitmap_width, int bitmap_height, int *out_x, int *out_y);
/* Resolve F0635 against the boot-owned, decoded C696 layout. */
int csb_v1_fmtowns_media720_floor_ornament_layout_origin(
    const uint8_t *layout, size_t layout_size, int graphic_index,
    int zone_index, int bitmap_width, int bitmap_height,
    int *out_x, int *out_y);
int csb_v1_fmtowns_media720_floor_ornament_origin(
    const uint8_t *graphics, size_t graphics_size, int graphic_index,
    int zone_index, int bitmap_width, int bitmap_height,
    int *out_x, int *out_y);

/* F31 F0107/F0635 resolves scaled wall ornaments against native C696. */
int csb_v1_fmtowns_media720_wall_ornament_geometry(
    const uint8_t *layout, size_t layout_size,
    int coordinate_set, int view_wall_index,
    int source_width, int source_height, int max_height,
    int *out_source_x, int *out_source_y, int *out_scale_x32,
    int *out_scale_y32, int *out_x, int *out_y);

/* F31J DUNGEON.C F0168's second pass.  The first F0168 pass represents each
 * source byte as two letters A..P (apart from literal separators/control
 * bytes); this pass restores the original Shift-JIS byte stream in place.
 * The terminal 0x81 inscription marker is not a character and is omitted. */
int csb_v1_f31j_unpack_f0168_text(
    const uint8_t *first_pass, size_t first_pass_size,
    uint8_t *output, size_t output_capacity, size_t *out_size);

/* PANEL.C F0341/F0340 and TEXT.C F0818: F31J scroll lines use
 * 17-pixel baseline spacing even when a line selects the ASCII font. */
typedef struct {
    size_t offset, length;
    int baseline_y, japanese;
} CSB_V1_F31JScrollLine;
int csb_v1_f31j_scroll_lines(const uint8_t *text, size_t size, int anchor_y,
    CSB_V1_F31JScrollLine *lines, size_t capacity, size_t *out_count);

/* TEXT.C F0646 for MEDIA686_F31J.  It copies the largest complete substring
 * whose next glyph would not reach max_width.  Shift-JIS pairs are 16 pixels,
 * ANK bytes are 8, 0x1b/0x7c are zero-width controls, and '|' is an explicit
 * break opportunity.  Invalid/truncated Shift-JIS fails closed. */
int csb_v1_f31j_f0646_printable_substring(
    const uint8_t *source, size_t source_size, size_t *in_out_index,
    int max_width, uint8_t *output, size_t output_capacity,
    CSB_V1_F31JPrintableSubstringReceipt *out_receipt);

/* F31J F0644 uses 16x16 EGB glyphs for pairs and 8x16 for single
 * bytes when the row is Japanese. A zero trail requests a single-byte
 * glyph, stored in the high byte of each 16-bit row. ASCII rows instead
 * use the native 768-byte M653 1bpp interface font (1024x6). */
typedef int (*CSB_V1_F31JGlyphProvider)(
    void *context, uint8_t lead, uint8_t trail, uint8_t glyph[32]);

/* F0644 Japanese branch: validate the entire label before painting.
 * F0952 returns 8px ANK or 16px SJIS, with ESC and | consuming no width.
 * x is the left edge, or the horizontal centre when centered is set. */
int csb_v1_f31j_japanese_label_raster(
    const uint8_t *text, size_t size, CSB_V1_F31JGlyphProvider provider,
    void *context, uint8_t *pixels, size_t stride, int width, int height,
    int x, int y, int centered, uint8_t foreground, uint8_t background);

/* F0340 draws into the 224x136 viewport bitmap. The screen framebuffer
 * may have a larger stride and contains HUD pixels outside that bitmap. */
int csb_v1_f31j_scroll_label_raster(
    const uint8_t *text, size_t size, CSB_V1_F31JGlyphProvider provider,
    void *context, uint8_t *screen, size_t stride, int screen_width,
    int screen_height, int viewport_x, int viewport_y, int center_x,
    int baseline_y);


int csb_v1_f31j_inscription_raster(
    const uint8_t *text, size_t text_size, int plaque_width,
    const int anchor_x[4], const int anchor_y[4],
    CSB_V1_F31JGlyphProvider glyph_provider, void *context,
    const uint8_t *interface_font, size_t interface_font_size,
    uint8_t *viewport, size_t stride, int width, int height);

/* ReDMCSB COORD.C F0639/F0635 over the selected F31 GRAPHICS.DAT item 696.
 * C507..C536 are children of the C105 16x16 pointer-box record.  The call
 * rejects any other record graph instead of falling back to Atari/PC data. */
int csb_v1_media720_f0635_f31_inventory_rectangles(
    const uint8_t *layout, size_t size, int big_endian,
    CSB_V1_F31InventorySlotRectangle out_rectangles[30]);

/* C545/C546 are the native mouth/eye pointer boxes, in viewport coordinates. */
int csb_v1_media720_f0635_f31_face_rectangles(
    const uint8_t *layout, size_t size, int big_endian,
    CSB_V1_F31InventorySlotRectangle out_rectangles[2]);

/* F0346/G0457 native C570/C571/C573 hit boxes in viewport coordinates. */
int csb_v1_fmtowns_f0346_candidate_rectangles(
    const uint8_t *layout, size_t size,
    CSB_V1_F31InventorySlotRectangle out_rectangles[3]);

/* Amiga G0449 C562/C564/C566, in C003 viewport coordinates.
 * C568 is not an Amiga command. */
int csb_v1_media720_amiga_inventory_button_rectangles(
    const uint8_t *layout, size_t size,
    CSB_V1_F31InventorySlotRectangle out_rectangles[3]);
int csb_v1_media720_amiga_inventory_button_command(
    const uint8_t *layout, size_t size, int x, int y);

/* F31 C568 is a 9x9 child of the viewport-sized control record. */
int csb_v1_fmtowns_music_button_rectangle(
    const uint8_t *layout, size_t size, CSB_V1_F31InventorySlotRectangle *out);

/* F31 G0449's save/rest/close/music controls, in viewport coordinates. */
int csb_v1_fmtowns_inventory_button_command(
    const uint8_t *layout, size_t size, int x, int y);

/* C537..C544 chest children of C106, relative to centered C101/C100. */
int csb_v1_media720_f0635_f31_chest_rectangles(
    const uint8_t *layout, size_t size, int big_endian,
    CSB_V1_F31InventorySlotRectangle out_rectangles[8]);

/* F0107/F0377: a frame-owned C05 receipt. The host publishes it only
 * after the complete viewport page has been rendered successfully. */
typedef struct CSB_V1_FmtownsFountainReceipt {
    const void *owner;
    const CSB_V1_DungeonData *dungeon;
    int level, party_x, party_y, party_dir;
    int x, y, width, height, valid;
    /* One-based global ordinal of whatever ornament F0107 drew at D1C with
     * this box (G2210[C05]); 0 without one. `valid` marks only a fountain. */
    int ornament_ordinal;
} CSB_V1_FmtownsFountainReceipt;

void csb_v1_fmtowns_fountain_receipt_capture(
    CSB_V1_FmtownsFountainReceipt *out, const void *owner,
    const CSB_V1_RuntimeProfile *runtime, int coordinate_set, int view_wall_index,
    int source_width, int source_height, int max_height, int x, int y);
/* F0377 with F0798: the drawn D1C ornament under this point. Returns its
 * one-based global ordinal, -1 beside the ornament, or 0 when the receipt has
 * no ornament for the current party position. */
int csb_v1_media720_wall_ornament_hit(
    const CSB_V1_FmtownsFountainReceipt *receipt, const void *owner,
    const CSB_V1_RuntimeProfile *runtime, int x, int y);

int csb_v1_fmtowns_fountain_receipt_contains(
    const CSB_V1_FmtownsFountainReceipt *receipt, const void *owner,
    const CSB_V1_RuntimeProfile *runtime, int x, int y);

/* F0377/F0638: return 1 for a front pile zone, 0 outside, -1 if
 * the native F31 C740/C741 layout cannot be resolved. Coordinates are
 * viewport-local, including the inclusive source-zone edges. */
/* MEDIA720 F0638 C740/C741, including Amiga big-endian C696. */
/* Returns 1 for a matching C740..C743 cell, 0 for a miss and -1
 * for an invalid layout or cell. */
int csb_v1_media720_f0638_pile_cell_contains(
    const uint8_t *layout, size_t size, int big_endian, int cell, int x, int y);
/* Compatibility entry for the two front-of-party cells. */
int csb_v1_media720_f0638_front_pile_cell_contains(
    const uint8_t *layout, size_t size, int big_endian, int cell, int x, int y);
int csb_v1_media720_f0638_front_pile_contains(
    const uint8_t *layout, size_t size, int big_endian, int x, int y);
int csb_v1_media720_f0638_f31_front_pile_contains(
    const uint8_t *layout, size_t size, int x, int y);

int csb_v1_wall_aspect_inscription_receipt(
    const CSB_V1_RuntimeProfile *runtime, int map_x, int map_y,
    int view_wall_index, CSB_V1_WallAspectInscriptionReceipt *out);

/* DM1_ViewportWallAspectCallback-compatible adapter.  Global ornament zero
 * is represented as ordinal one, exactly as F0173 exposes M615 to F0107. */
int csb_v1_wall_aspect_inscription_ordinal_callback(
    void *user_data, int map_x, int map_y, int view_wall_index,
    int *out_inscription_line_count);

int csb_v1_unreadable_inscription_shift(
    int view_wall_index, int line_count, int raster_width,
    int *out_shift_x, int *out_shift_y);

/* PANEL.C F0336 F31J attributes in source bit order.
 * kind: 1 = weapon, 0 = armour, -1 = consumable (flags bit 0). */
int csb_v1_f31j_object_attributes(int kind, unsigned flags,
                                     uint8_t *out, size_t capacity);

/* PANEL.C F0805: expand CREANAME using the F31J source name.
 * A negative type denotes an empty square. Failure leaves text intact. */
int csb_v1_f31e_creature_name_scroll(uint8_t *text, size_t capacity, int creature_type);
int csb_v1_f31j_creature_name_scroll(uint8_t *text, size_t capacity, int creature_type);

/* F31 C017 is a point in the C016 rectangle. F0635 clips the measured
 * text height to that rectangle before F0644 positions the glyph. */
typedef struct CSB_V1_F31HandNameGeometry {
    int x, clear_y, clear_width, clear_height, japanese_y;
} CSB_V1_F31HandNameGeometry;
int csb_v1_media720_f31_hand_name_geometry(const uint8_t *layout, size_t size,
    int big_endian, CSB_V1_F31HandNameGeometry *out);

/* F31 C407/C434/C411 primary entrance mouse commands, resolved from native
 * C696 layout records. Returns 200, 216 or 203 for a hit, zero otherwise. */
int csb_v1_fmtowns_entrance_primary_command_at_point(
    const uint8_t *layout, size_t size, int x, int y);

#endif

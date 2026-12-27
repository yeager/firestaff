#ifndef FIRESTAFF_CSB_V1_FMTOWNS_UTILITY_RENDER_H
#define FIRESTAFF_CSB_V1_FMTOWNS_UTILITY_RENDER_H

#include <stddef.h>
#include <stdint.h>

#include "csb_v1_fmtowns_game.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CSB_V1_FMTOWNS_UTILITY_SCREEN_WIDTH 320u
#define CSB_V1_FMTOWNS_UTILITY_SCREEN_HEIGHT 200u
#define CSB_V1_FMTOWNS_UTILITY_SCREEN_PIXELS \
    (CSB_V1_FMTOWNS_UTILITY_SCREEN_WIDTH * CSB_V1_FMTOWNS_UTILITY_SCREEN_HEIGHT)

/* F31J C06 delegates its first selector to the Towns Shift-JIS text path.
 * Tsugaru capture shows this page is a native 640x400 surface, not the
 * 320x200 F31E editor raster doubled by a host scaler. */
#define CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_WIDTH 640u
#define CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_HEIGHT 400u
#define CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS \
    (CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_WIDTH * \
     CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_HEIGHT)

typedef struct CSB_V1_FmtownsUtilityRenderReceipt {
    int valid;
    CSB_V1_FmtownsSwitchLanguage language;
    uint32_t source_fnv1a;
    uint32_t pixel_fnv1a;
    uint16_t rendered_champion_count;
    uint16_t selected_champion_index;
    uint8_t selected_color_index;
    uint16_t file_picker_first_index;
    uint16_t file_picker_selected_index;
    const char *source_evidence;
} CSB_V1_FmtownsUtilityRenderReceipt;

enum {
    CSB_V1_FMTOWNS_FILE_PICKER_FILE_LIST = 1,
    CSB_V1_FMTOWNS_FILE_PICKER_NEW_DISK = 2,
    CSB_V1_FMTOWNS_FILE_PICKER_CANCEL = 3,
    CSB_V1_FMTOWNS_FILE_PICKER_UP = 4,
    CSB_V1_FMTOWNS_FILE_PICKER_DOWN = 5
};

typedef struct CSB_V1_FmtownsUtilityFilePicker {
    int valid;
    uint16_t first_index;
    uint16_t selected_index;
    uint32_t catalog_fnv1a;
    uint32_t hold_vblank_phase;
    int hold_command;
    const CSB_V1_FmtownsUtilityPortraitCatalog *catalog;
    const char *source_evidence;
} CSB_V1_FmtownsUtilityFilePicker;

/* CEDT008.C F7083/F7084 file-list state.  The catalogue is the admitted
 * PORTRAIT directory; this state never owns or invents a filename. */
int csb_v1_fmtowns_utility_file_picker_open(
    const CSB_V1_FmtownsUtilityPortraitCatalog *catalog,
    uint16_t initial_index,
    CSB_V1_FmtownsUtilityFilePicker *out_picker);

/* Apply one source-coordinate mouse command.  The returned command is one
 * of the five C06 ordinals above; a file-list command returns the selected
 * catalogue index, while buttons return -1. */
int csb_v1_fmtowns_utility_file_picker_input(
    CSB_V1_FmtownsUtilityFilePicker *picker,
    int16_t source_x, int16_t source_y,
    int *out_command, int *out_catalog_index);

/* F7084 repeats a held arrow after each F7323 video blank. */
int csb_v1_fmtowns_utility_file_picker_hold_advance(
    CSB_V1_FmtownsUtilityFilePicker *picker, uint32_t elapsed_ms);

/* Render the native C06 file-picker surface from the authenticated
 * executable's arrow bitmap, interface font and portrait catalogue. */
int csb_v1_fmtowns_utility_render_file_picker(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_FmtownsUtilityFilePicker *picker,
    uint8_t *indexed_pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt);
int csb_v1_fmtowns_utility_render_japanese_file_picker(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_FmtownsUtilityFilePicker *picker,
    uint8_t *pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt);

/* Recreate C06_CEDT's first F31E editor frame directly from the selected
 * retail executable and MINI.DAT payload.  Every glyph, menu label, portrait
 * and raster comes from a verified receipt; no fallback font, translated
 * label, placeholder portrait or host artwork is accepted.  F31J is
 * deliberately rejected until its native Shift-JIS/TBIOS text consumer is
 * recovered from runtime evidence. */
int csb_v1_fmtowns_utility_render_editor(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityMenuReceipt *menu,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_PartyState *party,
    const CSB_V1_FmtownsStartupPortraitReceipt *portraits,
    uint16_t selected_champion_index, uint8_t selected_color_index,
    int edit_field, uint8_t edit_character_index, int text_cursor_visible,
    uint8_t *indexed_pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt);

/* First F7042 frame: champion and palette index zero. */
int csb_v1_fmtowns_utility_render_initial(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityMenuReceipt *menu,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_PartyState *party,
    const CSB_V1_FmtownsStartupPortraitReceipt *portraits,
    uint8_t *indexed_pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt);

/* C06's first modal is not the portrait editor.  F31E CEDTDATA.C G7085 and
 * G7065 ask which saved-game family is to become C0_GAME_SOURCE.  The F31J
 * equivalent remains deliberately closed until its TBIOS glyph path is
 * reproduced rather than replaced with host text. */
int csb_v1_fmtowns_utility_render_game_source_dialog(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityGameSourceReceipt *game_source,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    uint8_t *indexed_pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt);

/* Render the observed F31J C06 source chooser at its original 640x400
 * geometry.  Japanese glyphs are fetched through the bound TBIOS host, so
 * this function rejects the page unless a verified FMT_FNT.ROM-backed host
 * can supply every Shift-JIS glyph.  The bytes are the exact choices read
 * from the original Tsugaru C06 capture, not translated host strings. */
int csb_v1_fmtowns_utility_render_japanese_game_source_dialog(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    uint8_t *indexed_pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt);

/* F7271 clears the statistics area, then F7040 draws the four base
 * skill levels. Call F7039 vitals afterward. */
int csb_v1_fmtowns_utility_draw_japanese_editor_skills(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_FmtownsUtilitySkillLabelsReceipt *labels,
    const CSB_V1_PartyState *party, uint16_t selected_index,
    uint8_t *pixels, size_t pixel_capacity);

/* F7039's health, stamina and mana lines. F7271 clears the statistics
 * area separately before the caller draws skill levels and these lines. */
int csb_v1_fmtowns_utility_draw_japanese_editor_vitals(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_FmtownsUtilityVitalsReceipt *labels,
    const CSB_V1_PartyState *party, uint16_t selected_index,
    uint8_t *pixels, size_t pixel_capacity);

/* F7038 draws the selected champion's name/title editing fields and
 * underscores. Cursor drawing remains owned by F7027. */
int csb_v1_fmtowns_utility_draw_japanese_editor_fields(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_PartyState *party, uint16_t selected_index,
    uint8_t *pixels, size_t pixel_capacity);

/* F7032/F7033 top-row portraits and native names. Japanese names use
 * F0952/TBIOS glyphs; ASCII names use the C06 interface font. */
int csb_v1_fmtowns_utility_draw_japanese_editor_roster(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_PartyState *party,
    const CSB_V1_FmtownsStartupPortraitReceipt *portraits,
    uint16_t selected_index, uint8_t *pixels, size_t pixel_capacity);

/* Compose the F7042 editor from admitted source data. No file writes
 * or host controls are performed by this renderer. */
int csb_v1_fmtowns_utility_render_japanese_editor(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityMenuReceipt *menu,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_PartyState *party,
    const CSB_V1_FmtownsStartupPortraitReceipt *portraits,
    uint16_t selected_champion, uint8_t selected_color,
    int edit_field, uint8_t character_index, int cursor_visible,
    uint8_t *pixels, size_t pixel_capacity);

/* G2274 maps palette selection indices to native 4-bit pixel colors. */
int csb_v1_fmtowns_utility_palette_color(uint8_t index, uint8_t *out_color);
/* F7043 uses the logical C06 mouse coordinates, including box edges. */
int csb_v1_fmtowns_utility_palette_index_at(int x, int y, uint8_t *out_index);

/* F7045 converts held-pointer coordinates to a portrait pixel. The initial
 * command is bounded by G2272[4]; subsequent samples use C integer division. */
int csb_v1_fmtowns_utility_stroke_pixel_at(
    int x, int y, int *out_pixel_x, int *out_pixel_y);

/* Draw the selected portrait's mirror, small image and 3x zoom as
 * F7040/F7031 do. The caller retains ownership of the editor surface. */
int csb_v1_fmtowns_utility_draw_japanese_selected_portrait(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsStartupPortraitReceipt *portraits,
    uint16_t selected_index, uint8_t *pixels, size_t pixel_capacity);

/* Draw F7042's empty zoom/palette panels and initial selected swatch.
 * This leaves portraits, text and the rest of the surface untouched. */
int csb_v1_fmtowns_utility_draw_japanese_editor_initial_panels(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    uint8_t *pixels, size_t pixel_capacity);

/* Draw only F7042's six Japanese editor buttons onto an existing C06
 * surface. This does not initialize the editor or draw party data. */
int csb_v1_fmtowns_utility_draw_japanese_editor_buttons(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityMenuReceipt *menu,
    uint8_t *pixels, size_t pixel_capacity);

/* F7051 draws G7071 while reading, then G7082 with OK on invalid data.
 * damaged is 0 for loading, 1 for the error, or 2 for inverted OK. */
int csb_v1_fmtowns_utility_render_japanese_load_status(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityLoadStatusReceipt *status, int damaged,
    uint8_t *pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt);

/* Overlay F7001/F7004's native dialog on an already rendered editor. */
int csb_v1_fmtowns_utility_render_japanese_file_dialog(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityJapaneseFileDialogReceipt *dialog,
    int save, uint8_t *pixels, size_t pixel_capacity);

/* F31E F7243/F7247 and F7051 status dialogs. Stage 1 is missing,
 * 2 loading, 3 damaged and 4 inverted OK. */
int csb_v1_fmtowns_utility_render_english_csb_status(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_FmtownsUtilityMissingCsbReceipt *missing,
    const CSB_V1_FmtownsUtilityLoadStatusReceipt *status, int stage,
    uint8_t *pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt);

/* F7243 file-not-found retry/cancel dialog, rendered with F31J TBIOS glyphs. */
int csb_v1_fmtowns_utility_render_japanese_missing_csb(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityMissingCsbReceipt *missing,
    uint8_t *pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt);
int csb_v1_fmtowns_utility_render_japanese_disk_prompt(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityJapaneseDiskPrompt *prompt,
    uint8_t *pixels, size_t pixel_capacity);
int csb_v1_fmtowns_utility_invert_japanese_disk_choice(
    uint8_t *pixels, size_t pixel_capacity, int cancel);

/* After the CSB branch C06 waits for its selected native game-save medium in
 * drive A:.  This is intentionally a distinct modal: it must not fall
 * through to the retail CD's MINI.DAT bootstrap as though it were a save. */
int csb_v1_fmtowns_utility_render_game_save_medium_dialog(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityGameSourceReceipt *game_source,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    uint8_t *indexed_pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt);

/* CEDT001.C F7001's native three-choice save dialog.  The editor beneath
 * it and its 5x6 font remain receipt-bound; the choices use CEDTDATA.C
 * G2261 source hit rectangles: GAME, PORTRAIT, CANCEL. */
int csb_v1_fmtowns_utility_render_save_dialog(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityMenuReceipt *menu,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_PartyState *party,
    const CSB_V1_FmtownsStartupPortraitReceipt *portraits,
    uint16_t selected_champion_index, uint8_t selected_color_index,
    uint8_t *indexed_pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt);

/* CEDT001.C F7004's native three-choice load dialog.  It reuses G2261's
 * GAME/PORTRAIT/CANCEL hit rectangles, but carries G7068's distinct text. */
int csb_v1_fmtowns_utility_render_load_dialog(
    const CSB_V1_FmtownsUtilityHandoffReceipt *handoff,
    const CSB_V1_FmtownsUtilityMenuReceipt *menu,
    const CSB_V1_FmtownsUtilityFontReceipt *font,
    const CSB_V1_PartyState *party,
    const CSB_V1_FmtownsStartupPortraitReceipt *portraits,
    uint16_t selected_champion_index, uint8_t selected_color_index,
    uint8_t *indexed_pixels, size_t pixel_capacity,
    CSB_V1_FmtownsUtilityRenderReceipt *out_receipt);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_CSB_V1_FMTOWNS_UTILITY_RENDER_H */

#ifndef CSB_V1_FMTOWNS_RESUME_DIALOG_H
#define CSB_V1_FMTOWNS_RESUME_DIALOG_H
#include "csb_v1_fmtowns_game.h"
typedef struct {
    uint8_t missing[32], insert_disk[32], load[20], cancel[8], ok[4], damaged[24];
    int japanese;
} CSB_V1_FmtownsResumeDialogText;
/* Values match the live resume presentation state. */
typedef enum {
    CSB_FMTOWNS_RESUME_CLOSED = 0,
    CSB_FMTOWNS_RESUME_PROMPT = 1,
    CSB_FMTOWNS_RESUME_MISSING_NOTICE = 2,
    CSB_FMTOWNS_RESUME_DAMAGED_NOTICE = 3
} CSB_V1_FmtownsResumePhase;
CSB_V1_FmtownsResumePhase csb_v1_fmtowns_resume_dialog_failure_phase(
    int load_result, int japanese);
/* F0435/F0427 text remains owned by the verified CHTW executable. */
int csb_v1_fmtowns_resume_dialog_text_open(
    const CSB_V1_FmtownsGameHandoffReceipt *game,
    CSB_V1_FmtownsResumeDialogText *out);
typedef enum {
    CSB_FMTOWNS_RESUME_NO_CHOICE = 0,
    CSB_FMTOWNS_RESUME_RETRY = 1,
    CSB_FMTOWNS_RESUME_CANCEL = 2,
    CSB_FMTOWNS_RESUME_ACK = 3
} CSB_V1_FmtownsResumeChoice;
CSB_V1_FmtownsResumeChoice csb_v1_fmtowns_resume_dialog_choice(
    int screen_x, int screen_y, int left_button, int notice);
/* Glyph callback returns a 16-row, MSB-first ANK or Shift-JIS bitmap.
 * Width is 8 for one byte and 16 for a two-byte character. */
typedef int (*CSB_V1_ResumeGlyph)(void *context, uint8_t lead, uint8_t trail,
                                  uint8_t glyph[32]);
int csb_v1_fmtowns_resume_dialog_render(
    const CSB_V1_FmtownsResumeDialogText *text, int notice,
    const uint8_t *dialog_graphic, size_t graphic_size,
    const uint8_t *font, size_t font_size, CSB_V1_ResumeGlyph glyph,
    void *context, uint8_t *viewport, size_t viewport_size);

/* LOADSAVE.C F0433 in the Japanese program: the save list and the question
 * before quitting, read from the player's own CHTWJ.EXP. */
typedef struct {
    uint8_t insert_disk[36], cancel[8], save[8], quit[8], not_saved[48];
} CSB_V1_FmtownsSaveDialogText;
int csb_v1_fmtowns_save_dialog_text_open(
    const CSB_V1_FmtownsGameHandoffReceipt *game,
    CSB_V1_FmtownsSaveDialogText *out);
typedef struct {
    const uint8_t *text;
    int center_x, center_y, selected;
} CSB_V1_FmtownsDialogLabel;
/* Print a Japanese message and its buttons on a finished 224x136 dialog
 * picture with two or more buttons. */
int csb_v1_fmtowns_japanese_dialog_print(
    const uint8_t *message, const CSB_V1_FmtownsDialogLabel *labels,
    size_t label_count, CSB_V1_ResumeGlyph glyph, void *context,
    uint8_t *viewport, size_t viewport_size);
#endif

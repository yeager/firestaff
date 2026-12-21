#ifndef CSB_V1_AMIGA_MESSAGE_AREA_H
#define CSB_V1_AMIGA_MESSAGE_AREA_H

#include <stddef.h>
#include <stdint.h>

/* Indexed C015 pixels, relative to the zone origin. ReDMCSB TEXT.C
 * F0042–F0046 and VBLANK.C F0577 (MEDIA A31/A33/A35). */
enum {
    CSB_AMIGA_MESSAGE_WIDTH = 320,
    CSB_AMIGA_MESSAGE_HEIGHT = 27,
    CSB_AMIGA_MESSAGE_LINE_HEIGHT = 7,
    CSB_AMIGA_MESSAGE_ROWS = 4
};

typedef struct {
    uint8_t screen[CSB_AMIGA_MESSAGE_HEIGHT][CSB_AMIGA_MESSAGE_WIDTH];
    uint8_t new_row[CSB_AMIGA_MESSAGE_LINE_HEIGHT][CSB_AMIGA_MESSAGE_WIDTH];
    uint32_t expires[CSB_AMIGA_MESSAGE_ROWS];
    uint8_t expiry_valid[CSB_AMIGA_MESSAGE_ROWS];
    int row, column, scrolling_lines, scroll_pending;
} CSB_AmigaMessageArea;

void csb_amiga_message_init(CSB_AmigaMessageArea *area);
/* MoveCursor uses a character column and a row. */
void csb_amiga_message_move(CSB_AmigaMessageArea *area, int column, int row);
/* F0045. Returns zero while the source would wait for vertical blanks.
 * The caller must retain and retry the operation in source order. */
int csb_amiga_message_new_row(CSB_AmigaMessageArea *area);
/* F0046 raster input: each glyph has six MSB-first rows, five ink pixels
 * per row and a preserved spacing column. Call once per source fragment. The cursor is unchanged. */
void csb_amiga_message_fragment(CSB_AmigaMessageArea *area,
    const uint8_t (*glyphs)[6], size_t count, uint8_t color, uint32_t game_time);
/* F0047 advances the cursor after printing a fragment. */
void csb_amiga_message_advance(CSB_AmigaMessageArea *area, unsigned pixels);
/* One eligible vertical blank. A blocked update leaves all state intact. */
void csb_amiga_message_vblank(CSB_AmigaMessageArea *area,
    int updates_allowed, int viewport_blitting);
/* F0044 runs on game ticks and waits for an active scroll before clearing.
 * Returns the number of source VBlanks consumed by that wait. */
unsigned csb_amiga_message_expire(CSB_AmigaMessageArea *area, uint32_t game_time);

/* F0047/F0646 with the original 1024x6 one-bit M653 bitmap (768 bytes,
 * MSB-first). Source waits at F0045 are advanced synchronously; the caller
 * receives the number of VBlanks consumed to account for them in its clock.
 * Failure leaves the area unchanged. ASCII only. */
/* F31E uses the same C015 dimensions but F0696 scrolls the complete
 * seven-pixel row synchronously, without Amiga's VBlank animation. */
int csb_fmtowns_en_message_print(CSB_AmigaMessageArea *area,
    const uint8_t *font, size_t font_size, const char *text, uint8_t color,
    uint32_t game_time);

int csb_amiga_message_print(CSB_AmigaMessageArea *area,
    const uint8_t *font, size_t font_size, const char *text, uint8_t color,
    uint32_t game_time, unsigned *waited_vblanks);

#endif

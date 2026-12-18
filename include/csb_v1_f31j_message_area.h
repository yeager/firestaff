#ifndef CSB_V1_F31J_MESSAGE_AREA_H
#define CSB_V1_F31J_MESSAGE_AREA_H
#include <stddef.h>
#include <stdint.h>

/* F31J C015, a persistent indexed screen region and its F0696 row buffer.
 * Coordinates are relative to C015. Keep this state across print calls,
 * including expiration. The caller owns the source font implementation. */
enum { CSB_F31J_MESSAGE_WIDTH = 224, CSB_F31J_MESSAGE_HEIGHT = 33,
       CSB_F31J_MESSAGE_ROW_HEIGHT = 17 };
typedef struct {
    uint32_t screen[CSB_F31J_MESSAGE_WIDTH * CSB_F31J_MESSAGE_HEIGHT];
    uint32_t expires[2];
    uint8_t expiry_valid[2];
    int row, column, initialized;
} CSB_F31JMessageArea;

/* Japanese cells contain 16 rows of two MSB-first bytes (8 or 16 pixels).
 * M653 cells contain six rows in the high six bits of each byte.
 * A zero return rejects the complete print without changing the area. */
typedef int (*CSB_F31JMessageGlyph)(void *context, int japanese,
    uint8_t lead, uint8_t trail, uint8_t bits[32]);
void csb_f31j_message_init(CSB_F31JMessageArea *area);
void csb_f31j_message_move(CSB_F31JMessageArea *area, int column, int row);
void csb_f31j_message_expire(CSB_F31JMessageArea *area, uint32_t now);
int csb_f31j_message_print(CSB_F31JMessageArea *area, const uint8_t *text,
    size_t size, uint8_t color, uint32_t now);
/* Resolve retained source glyphs only at presentation time. Missing glyphs
 * remain black and cause a zero return; source state is never modified. */
int csb_f31j_message_render(const CSB_F31JMessageArea *area, uint8_t *pixels,
    size_t stride, CSB_F31JMessageGlyph glyph, void *context, uint32_t now);
#endif

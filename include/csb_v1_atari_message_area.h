#ifndef CSB_V1_ATARI_MESSAGE_AREA_H
#define CSB_V1_ATARI_MESSAGE_AREA_H
#include <stddef.h>
#include <stdint.h>

/* ReDMCSB S20/S21 C015: 320x28 pixels, plus the 320x7 staging row.
 * TEXT.C F0042–F0047 and BASE.C S0017 (T0017009–T0017012). */
typedef struct {
    uint8_t screen[28][320];
    uint8_t new_row[7][320];
    uint32_t expires[4];
    uint8_t expiry_valid[4];
    int row, column, scrolling_lines, scroll_pending;
    unsigned prepaid_vblanks;
} CSB_AtariMessageArea;

void csb_atari_message_init(CSB_AtariMessageArea *area);
int csb_atari_message_print(CSB_AtariMessageArea *area,
    const uint8_t *font, size_t font_size, const char *text,
    uint8_t color, uint32_t game_time);
/* CHAMPION.C F0304 calls F0051, then F0047 separately for the
 * name, literal prefix, base-skill label and literal suffix. */
int csb_atari_message_level(CSB_AtariMessageArea *area, const uint8_t *font,
    size_t font_size, const char *name, const char *skill, uint8_t color,
    uint32_t game_time);
void csb_atari_message_vblank(CSB_AtariMessageArea *area);
void csb_atari_message_expire(CSB_AtariMessageArea *area, uint32_t game_time);
#endif

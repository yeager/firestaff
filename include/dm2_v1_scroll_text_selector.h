#ifndef DM2_V1_SCROLL_TEXT_SELECTOR_H
#define DM2_V1_SCROLL_TEXT_SELECTOR_H

#include <stdint.h>
enum { DM2_V1_SCROLL_RECORD_POOL = 7 };

/* SKWINDOS/dm2byf.cpp:2795-2846. A scroll can directly select a
 * GDAT message or refer to a DB2 text record. QUERY_MESSAGE_TEXT is
 * called with 0x8002, so the text visibility bit does not gate it. */
typedef struct {
    uint16_t index;
    uint8_t gdat;
} DM2_V1_ScrollTextSelector;

static inline int dm2_v1_scroll_text_select(
    uint16_t scroll_word, uint16_t text_word, int has_text,
    DM2_V1_ScrollTextSelector *out)
{
    unsigned direct = scroll_word >> 10;
    unsigned mode;
    if (!out) return 0;
    out->index = 0;
    out->gdat = 0;
    if (direct) {
        out->index = (uint16_t)direct;
        out->gdat = 1;
        return 1;
    }
    if (!has_text) return 0;
    mode = (text_word >> 1) & 3u;
    if (mode == 0u) {
        out->index = text_word >> 3;
        return 1;
    }
    if (mode != 1u || ((text_word >> 11) & 31u) != 14u) return 0;
    out->index = (text_word >> 3) & 255u;
    out->gdat = 1;
    return 1;
}
#endif

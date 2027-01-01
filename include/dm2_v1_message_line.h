#ifndef DM2_V1_MESSAGE_LINE_H
#define DM2_V1_MESSAGE_LINE_H

#include <stdint.h>

/* The three message lines at the bottom of the screen in the DOS edition.
 *
 * Source: skproject SKULLWIN/c_gfx_str.cpp:775 DM2_DISPLAY_HINT_TEXT,
 * c_gfx_main.cpp:79 and :101 (new line, draw) and startend.cpp:720
 * DM2_3929_086f (a line goes away by itself). */

#define DM2_V1_MESSAGE_LINES 3
#define DM2_V1_MESSAGE_LINE_HEIGHT 7
#define DM2_V1_MESSAGE_LINE_TICKS 90
#define DM2_V1_MESSAGE_LINE_PIECES 4

typedef struct {
    int16_t x;
    uint8_t color;      /* index into the interface palette */
    char text[54];
} DM2_V1_MessagePiece;

typedef struct {
    DM2_V1_MessagePiece pieces[DM2_V1_MESSAGE_LINE_PIECES];
    int piece_count;
    int until_tick;     /* gone at this tick; -1 for an empty line */
} DM2_V1_MessageLine;

typedef struct {
    /* The last line is the lowest, where new text is written. */
    DM2_V1_MessageLine lines[DM2_V1_MESSAGE_LINES];
    int x;              /* where the next text goes on (v1d70ea) */
} DM2_V1_MessageLog;

/* A line feed in the text moves the lines up. */
void dm2_v1_message_log_add(DM2_V1_MessageLog *log, const char *text,
                            int color, int tick);

/* The line to draw at this tick, or NULL. Later pieces cover earlier ones. */
const DM2_V1_MessageLine *dm2_v1_message_log_line(
    const DM2_V1_MessageLog *log, int line, int tick);

#endif

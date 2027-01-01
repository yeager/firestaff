/* Message lines, see dm2_v1_message_line.h.
 * Part of dm2_v1_asset_loader.c; included there, never compiled on its own. */

#include "dm2_v1_message_line.h"

static void dm2_v1_message_log_feed(DM2_V1_MessageLog *log)
{
    DM2_V1_MessageLine *last = &log->lines[DM2_V1_MESSAGE_LINES - 1];
    memmove(log->lines, log->lines + 1,
            (DM2_V1_MESSAGE_LINES - 1) * sizeof(log->lines[0]));
    memset(last, 0, sizeof(*last));
    last->until_tick = -1;
}

static void dm2_v1_message_log_put(DM2_V1_MessageLog *log, const char *text,
                                   int length, int color, int tick)
{
    DM2_V1_MessageLine *line = &log->lines[DM2_V1_MESSAGE_LINES - 1];
    DM2_V1_MessagePiece *piece;
    /* An old line that has run out is black again. */
    if (line->until_tick <= tick) line->piece_count = 0;
    line->until_tick = tick + DM2_V1_MESSAGE_LINE_TICKS;
    if (length <= 0) return;
    if (line->piece_count == DM2_V1_MESSAGE_LINE_PIECES) {
        memmove(line->pieces, line->pieces + 1,
                (DM2_V1_MESSAGE_LINE_PIECES - 1) * sizeof(line->pieces[0]));
        --line->piece_count;
    }
    piece = &line->pieces[line->piece_count++];
    piece->x = (int16_t)log->x;
    piece->color = (uint8_t)color;
    memcpy(piece->text, text, (size_t)length);
    piece->text[length] = '\0';
}

void dm2_v1_message_log_add(DM2_V1_MessageLog *log, const char *text,
                            int color, int tick)
{
    if (!log || !text) return;
    while (*text) {
        /* DM2_gfxstr_3929_04e2: n letters take 6n-1 pixels; break at the
         * last blank that fits. */
        const int fit = (320 - log->x + 1) / 6;
        int length = 0, blank = -1, skip = 0;
        while (length < fit && length < 53 && text[length] &&
               text[length] != '\n') {
            if (text[length] == ' ') blank = length;
            ++length;
        }
        if (text[length] && text[length] != '\n') {
            if (text[length] == ' ') blank = length;
            if (blank >= 0) {
                length = blank;
                skip = 1;
            }
            dm2_v1_message_log_put(log, text, length, color, tick);
            dm2_v1_message_log_feed(log);
            if (length + skip == 0) ++skip; /* never stand still */
            log->x = 12;
        } else if (text[length] == '\n') {
            dm2_v1_message_log_feed(log);
            dm2_v1_message_log_put(log, text, length, color, tick);
            log->x = 0;
            skip = 1;
        } else {
            dm2_v1_message_log_put(log, text, length, color, tick);
            log->x += 6 * length - 1;
        }
        text += length + skip;
    }
}

const DM2_V1_MessageLine *dm2_v1_message_log_line(
    const DM2_V1_MessageLog *log, int line, int tick)
{
    if (!log || line < 0 || line >= DM2_V1_MESSAGE_LINES ||
        log->lines[line].piece_count == 0 ||
        log->lines[line].until_tick <= tick ||
        /* left over from before an older game was loaded */
        log->lines[line].until_tick > tick + DM2_V1_MESSAGE_LINE_TICKS)
        return NULL;
    return &log->lines[line];
}

/*
 * dm1_v1_text_message_pc34_compat.c — DM1 V1 Message/Text Display System.
 *
 * Source-locked to ReDMCSB TEXT.C for the PC (F20E) media variant.
 *
 * ReDMCSB source audit:
 *
 *   TEXT.C F0045_TEXT_MESSAGEAREA_CreateNewRow:
 *     if cursorRow == ROW_COUNT-1:
 *       if scrollPending: F0696 (scroll up); clear bitmap
 *       scrollPending = true
 *       shift expirations up
 *     else: cursorRow++; scrollPending = false
 *
 *   TEXT.C F0047 (F20E):
 *     At start: if scrollPending: F0696, clear, scrollPending=false
 *     Word-wrap loop with F0646/PrintString/CreateNewRow
 *     At end: if scrollPending: F0696, clear, scrollPending=false
 *
 * Our text-buffer model maps scrollPending to:
 *   "The current bottom row text is written to the offscreen bitmap
 *    and has NOT yet been committed to the visible row array."
 *   Flushing means: shift all rows up, put the offscreen content
 *   into the new bottom position, clear the offscreen.
 *
 * Q3.6+Opus source-locked implementation.
 */

#include "dm1_v1_text_message_pc34_compat.h"
#include <string.h>
#include <stdio.h>

static int dm1_v1_text_copy_scroll_line(char* dst, int dstSize,
                                        const char* start, int len) {
    if (!dst || dstSize <= 0) return 0;
    if (!start || len < 0) len = 0;
    if (len >= dstSize) len = dstSize - 1;
    if (len > 0) memcpy(dst, start, (size_t)len);
    dst[len] = '\0';
    return len;
}

/* ── Internal: shift visible rows up by one ─────────────────────────── */
static void dm1_v1_text_shift_rows_up(DM1_V1_TextMessageState* state) {
    int i;
    for (i = 0; i < DM1_V1_MESSAGE_AREA_ROW_COUNT - 1; i++) {
        state->rows[i] = state->rows[i + 1];
    }
    memset(state->rows[DM1_V1_MESSAGE_AREA_ROW_COUNT - 1].text, 0,
           DM1_V1_MESSAGE_MAX_LENGTH);
    memset(state->rows[DM1_V1_MESSAGE_AREA_ROW_COUNT - 1].textColors, 0,
           sizeof(state->rows[0].textColors));
    state->rows[DM1_V1_MESSAGE_AREA_ROW_COUNT - 1].color = 0;
    state->rows[DM1_V1_MESSAGE_AREA_ROW_COUNT - 1].startX = 0;
    state->rows[DM1_V1_MESSAGE_AREA_ROW_COUNT - 1].expirationTime = -1;
}

/* ── Internal: F0045 CreateNewRow ───────────────────────────────────── */
/*
 * When at bottom row: make room for new text.
 * If there's already pending content (scrollPending), shift everything
 * up first. Then mark that the current bottom row is "pending" (not yet
 * scrolled to its final position).
 *
 * Effectively: scrollPending means "bottom row has content that needs
 * to be visible but hasn't been shifted into the stable area yet."
 * When CreateNewRow is called again while scrollPending, the previous
 * content gets committed (shifted up) and new space is made.
 */
static void dm1_v1_text_create_new_row(DM1_V1_TextMessageState* state) {
    if (state->cursorRow == DM1_V1_MESSAGE_AREA_ROW_COUNT - 1) {
        /* Always shift rows up when at bottom to make room.
         * This handles both the "scrollPending was set" case (content
         * from previous write) and the fresh case. */
        dm1_v1_text_shift_rows_up(state);

        /* Mark scroll as committed — the row content is now in place */
        state->scrollPending = 0;
    } else {
        state->cursorRow++;
        state->scrollPending = 0;
    }
}

/* ── Internal: F0046 PrintString ────────────────────────────────────── */
static size_t dm1_v1_text_utf8_character_bytes(const unsigned char* cursor) {
    size_t expected, i;
    if ((*cursor & 0xe0u) == 0xc0u) expected = 2u;
    else if ((*cursor & 0xf0u) == 0xe0u) expected = 3u;
    else if ((*cursor & 0xf8u) == 0xf0u) expected = 4u;
    else return 1u;
    for (i = 1u; i < expected; ++i) {
        if ((cursor[i] & 0xc0u) != 0x80u) return 1u;
    }
    return expected;
}

static size_t dm1_v1_text_utf8_glyph_count(const char* text) {
    size_t count = 0u;
    const unsigned char* cursor = (const unsigned char*)text;
    if (!cursor) return 0u;
    while (*cursor) {
        cursor += dm1_v1_text_utf8_character_bytes(cursor);
        ++count;
    }
    return count;
}

static void dm1_v1_text_print_string(DM1_V1_TextMessageState* state,
                                     int color, const char* text) {
    DM1_V1_MessageRow* row;
    size_t existingLen, addLen, maxLen, copied;

    if (!text) return;

    row = &state->rows[state->cursorRow];
    /* F0046:1663 renews the row's lifetime also when nothing is printed. */
    if (!text[0]) {
        row->expirationTime = state->gameTime + DM1_V1_MESSAGE_ROW_EXPIRATION_TICKS;
        return;
    }
    existingLen = strlen(row->text);
    if (existingLen == 0) row->startX = state->cursorColumn;
    addLen = strlen(text);
    maxLen = DM1_V1_MESSAGE_MAX_LENGTH - 1;

    copied = addLen < maxLen - existingLen ? addLen : maxLen - existingLen;
    if (copied > 0) {
        memcpy(row->text + existingLen, text, copied);
        memset(row->textColors + existingLen, (unsigned char)color, copied);
        row->text[existingLen + copied] = '\0';
    }

    row->color = color;
    row->expirationTime = state->gameTime + DM1_V1_MESSAGE_ROW_EXPIRATION_TICKS;
    state->cursorColumn +=
        (int)dm1_v1_text_utf8_glyph_count(text) *
        DM1_V1_TEXT_CHARACTER_WIDTH;
}

/* ── Public API ─────────────────────────────────────────────────────── */

void dm1_v1_text_init(DM1_V1_TextMessageState* state) {
    int i;
    if (!state) return;
    memset(state, 0, sizeof(*state));

    state->fontCharWidth = DM1_V1_TEXT_CHARACTER_WIDTH;
    state->fontCharHeight = 6;
    state->fontLineHeight = DM1_V1_TEXT_LINE_HEIGHT;
    state->messageAreaWidth = DM1_V1_MESSAGE_AREA_WIDTH;

    state->cursorRow = DM1_V1_MESSAGE_AREA_ROW_COUNT - 1;
    state->cursorColumn = 0;
    state->scrollPending = 0;
    state->gameTime = 0;

    for (i = 0; i < DM1_V1_MESSAGE_AREA_ROW_COUNT; i++) {
        state->rows[i].expirationTime = -1;
    }

    state->scrollText.active = 0;

    for (i = 0; i < DM1_V1_MAX_DAMAGE_INDICATORS; i++) {
        state->damageIndicators[i].active = 0;
    }
}

void dm1_v1_text_move_cursor(DM1_V1_TextMessageState* state,
                             int column, int row) {
    int maxCol;
    if (!state) return;

    if (column < 0) column = 0;
    maxCol = state->messageAreaWidth - DM1_V1_TEXT_CHARACTER_WIDTH;
    state->cursorColumn = column * DM1_V1_TEXT_CHARACTER_WIDTH;
    if (state->cursorColumn > maxCol) {
        state->cursorColumn = maxCol;
    }

    if (row < 0) row = 0;
    if (row >= DM1_V1_MESSAGE_AREA_ROW_COUNT) {
        row = DM1_V1_MESSAGE_AREA_ROW_COUNT - 1;
    }
    state->cursorRow = row;
    state->scrollPending = 0;
}

void dm1_v1_text_clear_all_rows(DM1_V1_TextMessageState* state) {
    int i;
    if (!state) return;

    for (i = 0; i < DM1_V1_MESSAGE_AREA_ROW_COUNT; i++) {
        memset(state->rows[i].text, 0, DM1_V1_MESSAGE_MAX_LENGTH);
        memset(state->rows[i].textColors, 0, sizeof(state->rows[i].textColors));
        state->rows[i].color = 0;
        state->rows[i].startX = 0;
        state->rows[i].expirationTime = -1;
    }

    dm1_v1_text_move_cursor(state, 0, DM1_V1_MESSAGE_AREA_ROW_COUNT - 1);
}

void dm1_v1_text_clear_expired_rows(DM1_V1_TextMessageState* state) {
    int i;
    if (!state) return;

    for (i = 0; i < DM1_V1_MESSAGE_AREA_ROW_COUNT; i++) {
        long exp = state->rows[i].expirationTime;
        if (exp != -1 && exp <= state->gameTime) {
            memset(state->rows[i].text, 0, DM1_V1_MESSAGE_MAX_LENGTH);
            memset(state->rows[i].textColors, 0, sizeof(state->rows[i].textColors));
            state->rows[i].color = 0;
            state->rows[i].startX = 0;
            state->rows[i].expirationTime = -1;
        }
    }
}

void dm1_v1_text_print_message(DM1_V1_TextMessageState* state,
                               int color, const char* text) {
    if (!state || !text) return;

    while (*text) {
        char segment[DM1_V1_MESSAGE_MAX_LENGTH];
        const char* scan = text;
        const char* lastSpace = NULL;
        size_t bytes = 0u;
        int width = 0;
        int available = state->messageAreaWidth - state->cursorColumn;

        /* ReDMCSB TEXT.C F0646:406-449 (F20E) measures six pixels
         * per character and stops when the next character reaches the
         * available width. It remembers the last space before the stop.
         * Keep UTF-8 glyphs intact for localized text. */
        while (*scan && *scan != '\n') {
            size_t glyphBytes;
            if (*scan == ' ') lastSpace = scan;
            glyphBytes = dm1_v1_text_utf8_character_bytes(
                (const unsigned char*)scan);
            if (width + DM1_V1_TEXT_CHARACTER_WIDTH >= available ||
                bytes + glyphBytes >= sizeof(segment)) break;
            memcpy(segment + bytes, scan, glyphBytes);
            bytes += glyphBytes;
            scan += glyphBytes;
            width += DM1_V1_TEXT_CHARACTER_WIDTH;
        }
        segment[bytes] = '\0';
        /* Atari ST and Amiga 2.x F0047 print word by word, and F0646 of
         * I34E and A36M ends the row at the last space: the word that does
         * not fit appears on the next row only. F20E alone keeps the scanned
         * start of that word in its buffer and prints it on both rows. */
        if (lastSpace && *scan && *scan != '\n' && !state->printsScannedPrefix)
            segment[lastSpace - text] = '\0';
        if (segment[0] || *scan != '\n' ||
            state->feedRenews == DM1_V1_TEXT_FEED_RENEWS_OLD_ROW)
            dm1_v1_text_print_string(state, color, segment);
        if (*scan == '\n') {
            /* F0047:1752-1762 creates a row even at (0,0) and resets
             * the column. F0051 passes its line feed through F0047. */
            dm1_v1_text_create_new_row(state);
            if (!segment[0] &&
                state->feedRenews == DM1_V1_TEXT_FEED_RENEWS_NEW_ROW)
                dm1_v1_text_print_string(state, color, segment);
            state->cursorColumn = 0;
            text = scan + 1;
        } else if (!*scan) {
            break;
        } else {
            const char* next = lastSpace ? lastSpace + 1 : scan;
            /* F20E's no-space overflow leaves the saved index/width
             * undefined. Split at the measured glyph boundary here to
             * guarantee progress for oversized custom/localized words. */
            if (next == text && state->cursorColumn ==
                                    DM1_V1_MESSAGE_CONTINUATION_INDENT) {
                char forced[5];
                size_t glyphBytes = dm1_v1_text_utf8_character_bytes(
                    (const unsigned char*)next);
                memcpy(forced, next, glyphBytes);
                forced[glyphBytes] = '\0';
                dm1_v1_text_print_string(state, color, forced);
                next += glyphBytes;
                if (!*next) break;
            }
            dm1_v1_text_create_new_row(state);
            state->cursorColumn = DM1_V1_MESSAGE_CONTINUATION_INDENT;
            text = next;
        }
    }
}

void dm1_v1_text_print_character(DM1_V1_TextMessageState* state,
                                 int color, char ch) {
    char str[2];
    str[0] = ch;
    str[1] = '\0';
    dm1_v1_text_print_message(state, color, str);
}

void dm1_v1_text_print_linefeed(DM1_V1_TextMessageState* state) {
    dm1_v1_text_print_message(state, DM1_V1_COLOR_BLACK, "\n");
}

int dm1_v1_text_print_spell_failure_f0410(
    DM1_V1_TextMessageState* state,
    long gameTime,
    int color,
    int printsLineFeed,
    const char* championName,
    const char* messageBeforeSkill,
    const char* baseSkillName,
    const char* messageAfterSkill) {
    if (!state || !championName || championName[0] == '\0' ||
        !messageBeforeSkill) {
        return 0;
    }
    dm1_v1_text_set_game_time(state, gameTime);
    if (printsLineFeed) dm1_v1_text_print_linefeed(state);
    dm1_v1_text_print_message(state, color, championName);
    if (messageBeforeSkill[0] != '\0')
        dm1_v1_text_print_message(state, color, messageBeforeSkill);
    if (baseSkillName && baseSkillName[0] != '\0')
        dm1_v1_text_print_message(state, color, baseSkillName);
    if (messageAfterSkill && messageAfterSkill[0] != '\0')
        dm1_v1_text_print_message(state, color, messageAfterSkill);
    return 1;
}

int dm1_v1_text_print_message_after_replacements_f0381(
    DM1_V1_TextMessageState* state,
    long gameTime,
    const char* sourceText,
    const char* championName) {
    char output[DM1_V1_MESSAGE_MAX_LENGTH];
    size_t sourceIndex = 0u;
    size_t outputIndex = 0u;

    if (!state || !sourceText || sourceText[0] == '\0') return 0;
    while (sourceText[sourceIndex] != '\0') {
        if (sourceText[sourceIndex] == '@') {
            size_t nameLength;
            if (sourceText[sourceIndex + 1u] != 'p' || !championName ||
                championName[0] == '\0') {
                return 0;
            }
            nameLength = strlen(championName);
            if (outputIndex != 0u && output[outputIndex - 1u] != '\n') {
                if (outputIndex + 1u >= sizeof(output)) return 0;
                output[outputIndex++] = ' ';
            }
            if (nameLength + outputIndex + 1u >= sizeof(output)) return 0;
            memcpy(output + outputIndex, championName, nameLength);
            outputIndex += nameLength;
            output[outputIndex++] = ' ';
            sourceIndex += 2u;
            continue;
        }
        if (outputIndex + 1u >= sizeof(output)) return 0;
        output[outputIndex++] = sourceText[sourceIndex++];
    }
    output[outputIndex] = '\0';
    dm1_v1_text_set_game_time(state, gameTime);
    dm1_v1_text_print_linefeed(state);
    dm1_v1_text_print_message(state, DM1_V1_COLOR_CYAN, output);
    return 1;
}

int dm1_v1_text_expand_l10n_template(
    const char* textTemplate,
    const char* championName,
    const char* skillName,
    char* output,
    size_t outputSize) {
    static const char championToken[] = "{champion}";
    static const char skillToken[] = "{skill}";
    size_t inputIndex = 0u;
    size_t outputIndex = 0u;

    if (!textTemplate || !output || outputSize == 0u) return 0;
    while (textTemplate[inputIndex] != '\0') {
        const char* replacement = NULL;
        size_t tokenLength = 0u;
        size_t replacementLength;
        if (strncmp(textTemplate + inputIndex, championToken,
                    sizeof(championToken) - 1u) == 0) {
            replacement = championName;
            tokenLength = sizeof(championToken) - 1u;
        } else if (strncmp(textTemplate + inputIndex, skillToken,
                           sizeof(skillToken) - 1u) == 0) {
            replacement = skillName;
            tokenLength = sizeof(skillToken) - 1u;
        } else if (textTemplate[inputIndex] == '{') {
            output[0] = '\0';
            return 0;
        }
        if (replacement) {
            if (replacement[0] == '\0') {
                output[0] = '\0';
                return 0;
            }
            replacementLength = strlen(replacement);
            if (outputIndex + replacementLength >= outputSize) {
                output[0] = '\0';
                return 0;
            }
            memcpy(output + outputIndex, replacement, replacementLength);
            outputIndex += replacementLength;
            inputIndex += tokenLength;
        } else {
            if (outputIndex + 1u >= outputSize) {
                output[0] = '\0';
                return 0;
            }
            output[outputIndex++] = textTemplate[inputIndex++];
        }
    }
    output[outputIndex] = '\0';
    return 1;
}

int dm1_v1_text_print_localized_message(
    DM1_V1_TextMessageState* state,
    long gameTime,
    int color,
    int printsLineFeed,
    const char* text) {
    if (!state || !text || text[0] == '\0') return 0;
    dm1_v1_text_set_game_time(state, gameTime);
    if (printsLineFeed) dm1_v1_text_print_linefeed(state);
    dm1_v1_text_print_message(state, color, text);
    return 1;
}

void dm1_v1_text_set_game_time(DM1_V1_TextMessageState* state, long gameTime) {
    if (state) state->gameTime = gameTime;
}

void dm1_v1_text_tick(DM1_V1_TextMessageState* state, int deltaTicks) {
    if (!state) return;
    state->gameTime += deltaTicks;
    dm1_v1_text_clear_expired_rows(state);
    dm1_v1_text_tick_damage(state, deltaTicks);
}

/* ── Scroll / Inscription Text ──────────────────────────────────────── */

void dm1_v1_text_show_scroll(DM1_V1_TextMessageState* state,
                             const char* text, int textType, int color) {
    if (!state || !text) return;
    strncpy(state->scrollText.text, text, DM1_V1_SCROLL_TEXT_MAX_LENGTH - 1);
    state->scrollText.text[DM1_V1_SCROLL_TEXT_MAX_LENGTH - 1] = '\0';
    state->scrollText.textType = textType;
    state->scrollText.color = color;
    state->scrollText.active = 1;
}

void dm1_v1_text_clear_scroll(DM1_V1_TextMessageState* state) {
    if (!state) return;
    state->scrollText.active = 0;
    state->scrollText.text[0] = '\0';
}

int dm1_v1_text_scroll_active(const DM1_V1_TextMessageState* state) {
    return state ? state->scrollText.active : 0;
}

int dm1_v1_text_scroll_encode_line(const char* src, unsigned char* dst,
                                   int dstSize) {
    int count = 0;
    if (!src || !dst || dstSize <= 0) return 0;

    /* Source lock: ReDMCSB F0340_INVENTORY_DrawPanel_ScrollTextLine and
     * CSBWin DisplayScrollText_OneLine remap A-Z to scroll glyphs by
     * subtracting 64, and bytes >= '{' by subtracting 96, before drawing. */
    while (*src && count < dstSize - 1) {
        unsigned char ch = (unsigned char)*src++;
        if (ch >= 'A' && ch <= 'Z') ch = (unsigned char)(ch - 64);
        else if (ch >= '{') ch = (unsigned char)(ch - 96);
        dst[count++] = ch;
    }
    dst[count] = 0;
    return count;
}

int dm1_v1_text_scroll_measure_layout(const char* text,
                                      DM1_V1_ScrollLayout* outLayout) {
    const char* p;
    const char* lineStart;
    int lineCount;
    int stored;

    if (!text) text = "";
    if (outLayout) memset(outLayout, 0, sizeof(*outLayout));

    /* Source lock: ReDMCSB F0341_INVENTORY_DrawPanel_Scroll splits the
     * decoded scroll text at newlines, counts one first line plus each later
     * newline, adds a final line when the text does not end in newline, and
     * subtracts one for a double trailing newline. Unlike CSBWin DisplayScroll,
     * the original DM1 path intentionally does not clamp long custom scrolls. */
    p = text;
    while (*p && *p != '\n') p++;
    lineCount = 1;
    if (*p == '\n') {
        const char* tail = p + 1;
        const char* end = tail;
        for (; *end; end++) {
            if (*end == '\n') lineCount++;
        }
        if (end > tail) {
            if (*(end - 1) != '\n') lineCount++;
            /* The preceding character may be the first separator itself
             * (e.g. "ONE\n\n"). It still counts as a double terminator.
             * ReDMCSB PANEL.C F0341:990-997 tests the full string here. */
            else if (*(end - 2) == '\n') lineCount--;
        }
    }

    if (!outLayout) return lineCount;
    outLayout->lineCount = lineCount;
    outLayout->firstLineY = DM1_V1_SCROLL_TEXT_CENTER_Y -
        ((DM1_V1_TEXT_LINE_HEIGHT * lineCount) / 2);
    outLayout->overflow = lineCount > DM1_V1_SCROLL_LAYOUT_MAX_LINES;

    lineStart = text;
    stored = 0;
    while (stored < DM1_V1_SCROLL_LAYOUT_MAX_LINES && stored < lineCount) {
        const char* lineEnd = lineStart;
        while (*lineEnd && *lineEnd != '\n') lineEnd++;
        dm1_v1_text_copy_scroll_line(outLayout->lines[stored],
                                     DM1_V1_MESSAGE_MAX_LENGTH,
                                     lineStart, (int)(lineEnd - lineStart));
        stored++;
        if (!*lineEnd) break;
        lineStart = lineEnd + 1;
    }
    outLayout->storedLineCount = stored;
    return lineCount;
}


/* ── Damage Indicators ──────────────────────────────────────────────── */

void dm1_v1_text_show_damage(DM1_V1_TextMessageState* state,
                             int championIndex, int damageValue, int big) {
    int i;
    if (!state) return;
    if (championIndex < 0 || championIndex >= DM1_V1_MAX_DAMAGE_INDICATORS) return;

    for (i = 0; i < DM1_V1_MAX_DAMAGE_INDICATORS; i++) {
        if (state->damageIndicators[i].active &&
            state->damageIndicators[i].championIndex == championIndex) {
            state->damageIndicators[i].value = damageValue;
            state->damageIndicators[i].ticksRemaining = DM1_V1_DAMAGE_DISPLAY_TICKS;
            state->damageIndicators[i].big = big;
            return;
        }
    }
    for (i = 0; i < DM1_V1_MAX_DAMAGE_INDICATORS; i++) {
        if (!state->damageIndicators[i].active) {
            state->damageIndicators[i].active = 1;
            state->damageIndicators[i].championIndex = championIndex;
            state->damageIndicators[i].value = damageValue;
            state->damageIndicators[i].ticksRemaining = DM1_V1_DAMAGE_DISPLAY_TICKS;
            state->damageIndicators[i].big = big;
            return;
        }
    }
}

void dm1_v1_text_tick_damage(DM1_V1_TextMessageState* state, int deltaTicks) {
    int i;
    if (!state) return;
    for (i = 0; i < DM1_V1_MAX_DAMAGE_INDICATORS; i++) {
        if (state->damageIndicators[i].active) {
            state->damageIndicators[i].ticksRemaining -= deltaTicks;
            if (state->damageIndicators[i].ticksRemaining <= 0) {
                state->damageIndicators[i].active = 0;
            }
        }
    }
}

int dm1_v1_text_get_damage_count(const DM1_V1_TextMessageState* state) {
    int i, count = 0;
    if (!state) return 0;
    for (i = 0; i < DM1_V1_MAX_DAMAGE_INDICATORS; i++) {
        if (state->damageIndicators[i].active) count++;
    }
    return count;
}

const DM1_V1_DamageIndicator* dm1_v1_text_get_damage(
    const DM1_V1_TextMessageState* state, int index) {
    if (!state || index < 0 || index >= DM1_V1_MAX_DAMAGE_INDICATORS) return NULL;
    if (!state->damageIndicators[index].active) return NULL;
    return &state->damageIndicators[index];
}

/* ── Read-only access ───────────────────────────────────────────────── */

const DM1_V1_MessageRow* dm1_v1_text_get_row(
    const DM1_V1_TextMessageState* state, int rowIndex) {
    if (!state || rowIndex < 0 || rowIndex >= DM1_V1_MESSAGE_AREA_ROW_COUNT) return NULL;
    return &state->rows[rowIndex];
}

void dm1_v1_text_get_cursor(const DM1_V1_TextMessageState* state,
                            int* outColumn, int* outRow) {
    if (!state) return;
    if (outColumn) *outColumn = state->cursorColumn;
    if (outRow) *outRow = state->cursorRow;
}

int dm1_v1_text_get_active_row_count(const DM1_V1_TextMessageState* state) {
    int i, count = 0;
    if (!state) return 0;
    for (i = 0; i < DM1_V1_MESSAGE_AREA_ROW_COUNT; i++) {
        if (state->rows[i].text[0] != '\0') count++;
    }
    return count;
}

const char* DM1_V1_TextMessage_StripTickPrefixPc34Compat(const char* text) {
    const char* p;
    if (!text || text[0] != 'T') {
        return text;
    }
    p = text + 1;
    if (*p < '0' || *p > '9') {
        return text;
    }
    while (*p >= '0' && *p <= '9') {
        ++p;
    }
    if (p[0] == ':' && p[1] == ' ') {
        return p + 2;
    }
    return text;
}

int DM1_V1_TextMessage_IsPlayerFacingPc34Compat(const char* stripped) {
    static const char* const kSuppress[] = {
        "DUNGEON MASTER LOADED",
        "CHAOS STRIKES BACK LOADED",
        "DUNGEON MASTER II LOADED",
        "PARTY MOVED TO",
        "PARTY MOVED",
        "SPELL PANEL OPENED",
        "SPELL CLEARED",
        "RUNE ",
        "DOOR STATE CHANGED",
        "IDLE TICK",
        "GAME VIEW NOT STARTED",
        "GAME DATA LOADED",
        /* Firestaff M11's generic inspect/startup prompts. They have no
         * ReDMCSB TEXT.C F0047/F0048 producer and must not be rerouted into
         * the source-visible C015 message area. Real inscription/scroll
         * reads continue through their explicit TEXT.C routes. */
        "NO FOCUS: PRESS ENTER OR CLICK THE VIEW TO READ THE FRONT CELL",
        "PRESS ENTER ON A REAL FRONT-CELL TARGET",
        "CLICK CENTER TO ADVANCE OR READ, CLICK SIDES TO TURN, TAB PICKS THE FRONT CHAMPION",
        "FACING UPDATED",
        "TURN IGNORED",
        "MOVEMENT BLOCKED",
        "STRIKE COMMITTED",
        "SPELL COMMITTED",
        " FADES",
        " OUT OF BOUNDS",
        " COLLIDES IN FLIGHT",
        " HIT BY ",
        "LAUNCHES PROJECTILE",
        "REACHES THE PARTY",
        "CAST SPELL #",
        NULL
    };
    int i;
    if (!stripped || stripped[0] == '\0') {
        return 0;
    }
    for (i = 0; kSuppress[i] != NULL; ++i) {
        if (strstr(stripped, kSuppress[i]) != NULL) {
            return 0;
        }
    }
    return 1;
}

void DM1_V1_TextMessage_BuildLogRenderPlanPc34Compat(
    const char* const* newestFirstTexts,
    const int* newestFirstColors,
    int count,
    DM1_V1_MessageRenderPlanPc34Compat* outPlan) {
    int i;
    int visibleCount = 0;
    if (!outPlan) {
        return;
    }
    memset(outPlan, 0, sizeof(*outPlan));
    outPlan->lineHeight = DM1_V1_TEXT_LINE_HEIGHT;
    outPlan->characterWidth = DM1_V1_TEXT_CHARACTER_WIDTH;
    outPlan->textTopAdjust = 0;
    if (!newestFirstTexts || !newestFirstColors || count <= 0) {
        return;
    }

    /* ReDMCSB: TEXT.C/DRAWMSGA.C owns the four bottom rows. Firestaff's
     * runtime log is newest-first, so place accepted entries bottom-up. */
    for (i = 0; i < count && visibleCount < DM1_V1_MESSAGE_AREA_ROW_COUNT; ++i) {
        const char* text =
            DM1_V1_TextMessage_StripTickPrefixPc34Compat(newestFirstTexts[i]);
        int rowIndex;
        if (!DM1_V1_TextMessage_IsPlayerFacingPc34Compat(text)) {
            continue;
        }
        rowIndex = DM1_V1_MESSAGE_AREA_ROW_COUNT - 1 - visibleCount;
        outPlan->rows[rowIndex].text = text;
        outPlan->rows[rowIndex].color = newestFirstColors[i];
        ++visibleCount;
    }
    outPlan->rowCount = visibleCount;
}

/* ══════════════════════════════════════════════════════════════════════
 * Legacy DM1_V1_LegacyTextStatePc34 compatibility shim
 * ══════════════════════════════════════════════════════════════════════ */

void DM1_V1_LegacyText_InitPc34Compat(DM1_V1_LegacyTextStatePc34* s) {
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->fontWidth = 8;
    s->fontHeight = 8;
}

void DM1_V1_LegacyText_ShowPc34Compat(DM1_V1_LegacyTextStatePc34* s, const char* text,
                   int x, int y, int color, int priority) {
    int idx = -1;
    if (!s || !text) return;

    if (s->messageCount < DM1_V1_LEGACY_TEXT_MAX_MESSAGES_PC34) {
        idx = s->messageCount;
    } else {
        int lowest = 0x7FFFFFFF;
        int i;
        for (i = 0; i < DM1_V1_LEGACY_TEXT_MAX_MESSAGES_PC34; i++) {
            if (s->messages[i].priority < lowest) {
                lowest = s->messages[i].priority;
                idx = i;
            }
        }
    }
    if (idx < 0) return;

    strncpy(s->messages[idx].text, text, DM1_V1_LEGACY_TEXT_MAX_LENGTH_PC34 - 1);
    s->messages[idx].text[DM1_V1_LEGACY_TEXT_MAX_LENGTH_PC34 - 1] = '\0';
    s->messages[idx].ticksRemaining = DM1_V1_LEGACY_TEXT_DISPLAY_TICKS_PC34;
    s->messages[idx].x = x;
    s->messages[idx].y = y;
    s->messages[idx].color = color;
    s->messages[idx].priority = priority;
    if (s->messageCount < DM1_V1_LEGACY_TEXT_MAX_MESSAGES_PC34) s->messageCount++;
}

void DM1_V1_LegacyText_ShowCenteredPc34Compat(DM1_V1_LegacyTextStatePc34* s, const char* text,
                            int y, int color) {
    int len, x;
    if (!s || !text) return;
    len = (int)strlen(text);
    x = (224 - len * s->fontWidth) / 2;
    DM1_V1_LegacyText_ShowPc34Compat(s, text, x, y, color, 0);
}

void DM1_V1_LegacyText_TickPc34Compat(DM1_V1_LegacyTextStatePc34* s, int tickMs) {
    int w = 0, r;
    if (!s || tickMs <= 0) return;
    for (r = 0; r < s->messageCount; r++) {
        if (s->messages[r].ticksRemaining > tickMs) {
            s->messages[r].ticksRemaining -= tickMs;
            if (w != r) s->messages[w] = s->messages[r];
            w++;
        }
    }
    s->messageCount = w;
}

int DM1_V1_LegacyText_GetActiveCountPc34Compat(const DM1_V1_LegacyTextStatePc34* s) {
    return s ? s->messageCount : 0;
}

const DM1_V1_LegacyTextMessagePc34* DM1_V1_LegacyText_GetMessagePc34Compat(const DM1_V1_LegacyTextStatePc34* s, int index) {
    if (!s || index < 0 || index >= s->messageCount) return NULL;
    return &s->messages[index];
}

/* ══════════════════════════════════════════════════════════════════════
 * Pass602b — TEXT.C remaining function citations
 *
 *   TEXT.C:1408 F0553_TEXT_MESSAGEAREA_M
 *   TEXT.C:1919 F0554_TEXT_MESSAGEAREA_D
 *   TEXT.C:2033 F0555_TEXT_A
 *   TEXT.C:2054 F0556_TEXT_D
 *   TEXT.C:1443 F0560_SCROLLER_S
 *   TEXT.C:1378 F0561_SCROLLER_I
 *   TEXT.C:73 F0818_I
 *   TEXT.C:154 F0952_JAPANESE_P
 *   TEXT.C:2002 F1001_JAPANESE_L
 *   TEXT.C:112 F1029_I
 * ══════════════════════════════════════════════════════════════════════ */

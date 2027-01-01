/*
 * test_dm1_v1_text_message_pc34_compat.c — CTest source-lock gate for
 * the DM1 V1 message/text display system.
 *
 * Verifies the text message state machine matches ReDMCSB TEXT.C behavior:
 *   - Initialization (F0054)
 *   - Cursor movement (F0042)
 *   - Row clearing (F0043, F0044)
 *   - Row creation / scrolling (F0045)
 *   - Word-wrapping (F0047)
 *   - Character printing (F0048)
 *   - Line feed (F0051)
 *   - Scroll/inscription text
 *   - Damage indicators
 *   - Row expiration timing
 */

#include "dm1_v1_text_message_pc34_compat.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int g_pass = 0;
static int g_fail = 0;

#define ASSERT_EQ(a, b, msg) do { \
    if ((a) == (b)) { g_pass++; } \
    else { g_fail++; fprintf(stderr, "FAIL: %s: expected %d, got %d\n", (msg), (int)(b), (int)(a)); } \
} while(0)

#define ASSERT_STR_EQ(a, b, msg) do { \
    if (strcmp((a), (b)) == 0) { g_pass++; } \
    else { g_fail++; fprintf(stderr, "FAIL: %s: expected '%s', got '%s'\n", (msg), (b), (a)); } \
} while(0)

#define ASSERT_NONNULL(p, msg) do { \
    if ((p) != NULL) { g_pass++; } \
    else { g_fail++; fprintf(stderr, "FAIL: %s: unexpected NULL\n", (msg)); } \
} while(0)

/* ── Test: Initialization (F0054) ───────────────────────────────────── */
static void test_init(void) {
    DM1_V1_TextMessageState state;
    int i, col, row;

    dm1_v1_text_init(&state);

    /* Cursor at (0, ROW_COUNT-1) */
    dm1_v1_text_get_cursor(&state, &col, &row);
    ASSERT_EQ(col, 0, "init cursor column");
    ASSERT_EQ(row, DM1_V1_MESSAGE_AREA_ROW_COUNT - 1, "init cursor row");

    /* All rows empty */
    for (i = 0; i < DM1_V1_MESSAGE_AREA_ROW_COUNT; i++) {
        const DM1_V1_MessageRow* r = dm1_v1_text_get_row(&state, i);
        ASSERT_NONNULL(r, "init row non-null");
        ASSERT_EQ(r->text[0], '\0', "init row empty");
        ASSERT_EQ(r->expirationTime, -1, "init row expiration");
    }

    /* No scroll pending */
    ASSERT_EQ(state.scrollPending, 0, "init no scroll pending");

    /* Font constants */
    ASSERT_EQ(state.fontCharWidth, DM1_V1_TEXT_CHARACTER_WIDTH, "init font width");
    ASSERT_EQ(state.fontLineHeight, DM1_V1_TEXT_LINE_HEIGHT, "init line height");
    ASSERT_EQ(state.messageAreaWidth, DM1_V1_MESSAGE_AREA_WIDTH, "init msg width");

    /* No damage indicators */
    ASSERT_EQ(dm1_v1_text_get_damage_count(&state), 0, "init no damage");

    /* No scroll text */
    ASSERT_EQ(dm1_v1_text_scroll_active(&state), 0, "init no scroll text");
}

/* ── Test: Cursor movement (F0042) ──────────────────────────────────── */
static void test_cursor_movement(void) {
    DM1_V1_TextMessageState state;
    int col, row;

    dm1_v1_text_init(&state);

    /* Normal move */
    dm1_v1_text_move_cursor(&state, 10, 2);
    dm1_v1_text_get_cursor(&state, &col, &row);
    ASSERT_EQ(col, 10 * DM1_V1_TEXT_CHARACTER_WIDTH, "cursor col 10");
    ASSERT_EQ(row, 2, "cursor row 2");

    /* Clamp negative */
    dm1_v1_text_move_cursor(&state, -5, -1);
    dm1_v1_text_get_cursor(&state, &col, &row);
    ASSERT_EQ(col, 0, "cursor col clamped low");
    ASSERT_EQ(row, 0, "cursor row clamped low");

    /* Clamp high: column * 6 > 320 - 6 = 314 → clamped to 314 */
    dm1_v1_text_move_cursor(&state, 100, 10);
    dm1_v1_text_get_cursor(&state, &col, &row);
    ASSERT_EQ(col, DM1_V1_MESSAGE_AREA_WIDTH - DM1_V1_TEXT_CHARACTER_WIDTH,
              "cursor col clamped high");
    ASSERT_EQ(row, DM1_V1_MESSAGE_AREA_ROW_COUNT - 1, "cursor row clamped high");

    /* Move clears scrollPending */
    state.scrollPending = 1;
    dm1_v1_text_move_cursor(&state, 0, 0);
    ASSERT_EQ(state.scrollPending, 0, "move clears scroll pending");
}

/* ── Test: Clear all rows (F0043) ───────────────────────────────────── */
static void test_clear_all_rows(void) {
    DM1_V1_TextMessageState state;
    int col, row;

    dm1_v1_text_init(&state);

    /* Print some messages */
    dm1_v1_text_print_message(&state, DM1_V1_COLOR_WHITE, "Hello world");

    /* Clear */
    dm1_v1_text_clear_all_rows(&state);

    /* Verify cursor at (0, ROW_COUNT-1) */
    dm1_v1_text_get_cursor(&state, &col, &row);
    ASSERT_EQ(col, 0, "clear cursor col");
    ASSERT_EQ(row, DM1_V1_MESSAGE_AREA_ROW_COUNT - 1, "clear cursor row");

    /* All rows empty */
    ASSERT_EQ(dm1_v1_text_get_active_row_count(&state), 0, "clear all empty");
}

/* ── Test: Print message and word wrapping (F0047) ──────────────────── */
static void test_print_message_basic(void) {
    DM1_V1_TextMessageState state;
    const DM1_V1_MessageRow* r;

    dm1_v1_text_init(&state);

    /* Print a simple message — should go to row 3 (bottom) */
    dm1_v1_text_print_message(&state, DM1_V1_COLOR_WHITE, "Hello");

    r = dm1_v1_text_get_row(&state, DM1_V1_MESSAGE_AREA_ROW_COUNT - 1);
    ASSERT_NONNULL(r, "print basic row exists");
    ASSERT_STR_EQ(r->text, "Hello", "print basic text");
    ASSERT_EQ(r->color, DM1_V1_COLOR_WHITE, "print basic color");

    /* Expiration should be set to gameTime + 70 */
    ASSERT_EQ(r->expirationTime, DM1_V1_MESSAGE_ROW_EXPIRATION_TICKS,
              "print basic expiration");
}

static void test_print_message_newline(void) {
    DM1_V1_TextMessageState state;
    const DM1_V1_MessageRow* r;

    dm1_v1_text_init(&state);

    /* Print with newline — should create a new row */
    dm1_v1_text_print_message(&state, DM1_V1_COLOR_CYAN, "Line 1\nLine 2");

    /* After newline processing, we should have text on two rows.
     * Initial cursor is at row 3. After "Line 1", cursor is on row 3.
     * '\n' creates new row: since row 3 is bottom, scroll happens.
     * "Line 2" goes to the new bottom row 3. */
    r = dm1_v1_text_get_row(&state, DM1_V1_MESSAGE_AREA_ROW_COUNT - 2);
    ASSERT_NONNULL(r, "newline upper row exists");
    /* After scroll, "Line 1" should have been shifted up */
    ASSERT_STR_EQ(r->text, "Line 1", "newline upper row text");

    r = dm1_v1_text_get_row(&state, DM1_V1_MESSAGE_AREA_ROW_COUNT - 1);
    ASSERT_NONNULL(r, "newline lower row exists");
    ASSERT_STR_EQ(r->text, "Line 2", "newline lower row text");
}

static void test_print_message_word_wrap(void) {
    DM1_V1_TextMessageState state;

    dm1_v1_text_init(&state);

    /* Print a long message that should wrap.
     * Max chars per line = 53. Build a string > 53 chars. */
    dm1_v1_text_print_message(&state, DM1_V1_COLOR_WHITE,
        "This is a very long message that should definitely wrap around to the next line below");

    /* Should have text on at least 2 rows */
    ASSERT_EQ(dm1_v1_text_get_active_row_count(&state) >= 2, 1,
              "word wrap creates multiple rows");
}

/* F0047 sets column 2 before creating each continuation row. */
static void test_message_wrap_source_columns(void) {
    DM1_V1_TextMessageState state;
    const DM1_V1_MessageRow* row;
    int i;

    dm1_v1_text_init(&state);
    dm1_v1_text_print_message(&state, DM1_V1_COLOR_WHITE,
        "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA "
        "BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB "
        "CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC\nDone");
    for (i = 0; i < 4; ++i) {
        row = dm1_v1_text_get_row(&state, i);
        ASSERT_NONNULL(row, "wrapped row exists");
        ASSERT_EQ(row->startX, (i == 1 || i == 2) ?
            DM1_V1_MESSAGE_CONTINUATION_INDENT : 0,
            "wrapped row retains source cursor column");
    }
    dm1_v1_text_clear_all_rows(&state);
    for (i = 0; i < 4; ++i) {
        row = dm1_v1_text_get_row(&state, i);
        ASSERT_EQ(row->startX, 0, "clear resets source cursor column");
    }
    dm1_v1_text_move_cursor(&state, 3, 0);
    dm1_v1_text_print_message(&state, DM1_V1_COLOR_WHITE, "X");
    row = dm1_v1_text_get_row(&state, 0);
    ASSERT_EQ(row->startX, 18, "explicit cursor position retained");
}

static void test_message_wrap_boundaries(void) {
    DM1_V1_TextMessageState state;
    const DM1_V1_MessageRow* row;
    char word[61];

    memset(word, 'A', sizeof(word) - 1);
    word[sizeof(word) - 1] = '\0';
    dm1_v1_text_init(&state);
    dm1_v1_text_print_message(&state, DM1_V1_COLOR_WHITE, word);
    row = dm1_v1_text_get_row(&state, 2);
    ASSERT_EQ(strlen(row->text), 53, "F20E width 320 fits 53 glyphs");
    row = dm1_v1_text_get_row(&state, 3);
    ASSERT_EQ(strlen(row->text), 7, "oversized word continues without loss");
    ASSERT_EQ(row->startX, 12, "oversized word continuation origin");
    ASSERT_EQ(state.cursorColumn, 54, "oversized word final cursor");

    dm1_v1_text_init(&state);
    state.messageAreaWidth = 318;
    dm1_v1_text_print_message(&state, DM1_V1_COLOR_WHITE, word);
    ASSERT_EQ(strlen(dm1_v1_text_get_row(&state, 2)->text), 52,
              "F20E stops when next glyph reaches width");
    ASSERT_EQ(strlen(dm1_v1_text_get_row(&state, 3)->text), 8,
              "remaining glyphs continue");

    dm1_v1_text_init(&state);
    dm1_v1_text_move_cursor(&state, 46, 0);
    dm1_v1_text_print_message(&state, DM1_V1_COLOR_WHITE, "AB CDEFG");
    ASSERT_STR_EQ(dm1_v1_text_get_row(&state, 0)->text, "AB",
                  "the row ends at the last space");
    ASSERT_STR_EQ(dm1_v1_text_get_row(&state, 1)->text, "CDEFG",
                  "the whole word moves to the next row");

    dm1_v1_text_init(&state);
    state.printsScannedPrefix = 1;
    dm1_v1_text_move_cursor(&state, 46, 0);
    dm1_v1_text_print_message(&state, DM1_V1_COLOR_WHITE, "AB CDEFG");
    row = dm1_v1_text_get_row(&state, 0);
    ASSERT_STR_EQ(row->text, "AB CDEF", "F20E scanned prefix is printed");
    ASSERT_EQ(row->startX, 276, "prefix retains cursor origin");
    row = dm1_v1_text_get_row(&state, 1);
    ASSERT_STR_EQ(row->text, "CDEFG", "wrap resumes after last space");
    ASSERT_EQ(row->startX, 12, "wrapped word uses continuation origin");
    ASSERT_EQ(state.cursorColumn, 42, "wrapped word final cursor");

    /* F20E has no defined last-space result for an oversized single word.
     * The port guarantees progress even with a non-native narrow width. */
    dm1_v1_text_init(&state);
    state.messageAreaWidth = 18;
    state.cursorColumn = 12;
    dm1_v1_text_print_message(&state, DM1_V1_COLOR_WHITE, "Å");
    ASSERT_STR_EQ(dm1_v1_text_get_row(&state, 3)->text, "Å",
                  "narrow fallback keeps the complete UTF-8 glyph");
    ASSERT_EQ(state.cursorColumn, 18, "narrow fallback advances one glyph");
}

static void test_message_segment_colors(void) {
    DM1_V1_TextMessageState state;
    const DM1_V1_MessageRow* row;
    int i;

    dm1_v1_text_init(&state);
    dm1_v1_text_print_message(&state, DM1_V1_COLOR_CYAN, "ABC ");
    dm1_v1_text_print_message(&state, DM1_V1_COLOR_WHITE, "DEF");
    row = dm1_v1_text_get_row(&state, 3);
    ASSERT_STR_EQ(row->text, "ABC DEF", "mixed message text");
    for (i = 0; i < 7; ++i) {
        ASSERT_EQ(row->textColors[i], i < 4 ? DM1_V1_COLOR_CYAN :
                  DM1_V1_COLOR_WHITE, "append preserves source color");
    }
    dm1_v1_text_print_message(&state, DM1_V1_COLOR_RED,
        " GGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGG");
    row = dm1_v1_text_get_row(&state, 2);
    ASSERT_EQ(row->textColors[0], DM1_V1_COLOR_CYAN, "scroll preserves first color");
    ASSERT_EQ(row->textColors[4], DM1_V1_COLOR_WHITE, "scroll preserves second color");
    row = dm1_v1_text_get_row(&state, 3);
    ASSERT_EQ(row->startX, DM1_V1_MESSAGE_CONTINUATION_INDENT, "color wrap indent");
    ASSERT_EQ(row->textColors[0], DM1_V1_COLOR_RED, "wrapped color");
    dm1_v1_text_set_game_time(&state, DM1_V1_MESSAGE_ROW_EXPIRATION_TICKS);
    dm1_v1_text_clear_expired_rows(&state);
    for (i = 0; i < 4; ++i) {
        row = dm1_v1_text_get_row(&state, i);
        ASSERT_EQ(row->textColors[0], 0, "expired colors cleared");
    }
    dm1_v1_text_print_message(&state, DM1_V1_COLOR_RED, "A");
    dm1_v1_text_clear_all_rows(&state);
    row = dm1_v1_text_get_row(&state, 3);
    ASSERT_EQ(row->textColors[0], 0, "clear removes colors");
}

/* ── Test: Character printing (F0048) ───────────────────────────────── */
static void test_print_character(void) {
    DM1_V1_TextMessageState state;
    const DM1_V1_MessageRow* r;

    dm1_v1_text_init(&state);

    dm1_v1_text_print_character(&state, DM1_V1_COLOR_RED, 'X');

    r = dm1_v1_text_get_row(&state, DM1_V1_MESSAGE_AREA_ROW_COUNT - 1);
    ASSERT_NONNULL(r, "print char row");
    ASSERT_STR_EQ(r->text, "X", "print char text");
    ASSERT_EQ(r->color, DM1_V1_COLOR_RED, "print char color");
}

/* ── Test: Linefeed (F0051) ─────────────────────────────────────────── */
static void test_linefeed(void) {
    DM1_V1_TextMessageState state;
    int col, row;

    dm1_v1_text_init(&state);

    dm1_v1_text_print_message(&state, DM1_V1_COLOR_WHITE, "Before");
    dm1_v1_text_print_linefeed(&state);

    /* F0051 delegates to F0047, which resets the explicit line feed. */
    dm1_v1_text_get_cursor(&state, &col, &row);
    ASSERT_EQ(col, 0, "linefeed cursor col");
}

static void test_linefeed_at_top_left(void) {
    DM1_V1_TextMessageState state;
    int col, row;

    dm1_v1_text_init(&state);
    dm1_v1_text_move_cursor(&state, 0, 0);
    dm1_v1_text_print_message(&state, DM1_V1_COLOR_WHITE, "\n\nX");
    dm1_v1_text_get_cursor(&state, &col, &row);
    ASSERT_EQ(row, 2, "F0047 advances for both empty line feeds");
    ASSERT_EQ(col, DM1_V1_TEXT_CHARACTER_WIDTH, "F0047 linefeed cursor");
    ASSERT_STR_EQ(dm1_v1_text_get_row(&state, 2)->text, "X", "linefeed text");
    ASSERT_EQ(dm1_v1_text_get_row(&state, 2)->startX, 0, "linefeed text origin");
}

static void test_linefeed_refreshes_previous_row(void) {
    DM1_V1_TextMessageState state;
    const DM1_V1_MessageRow* row;

    /* PC 3.4 renews the new row, Atari ST none: the old text keeps its time. */
    for (int renews = DM1_V1_TEXT_FEED_RENEWS_NEW_ROW;
         renews <= DM1_V1_TEXT_FEED_RENEWS_NOTHING; renews += 2) {
        dm1_v1_text_init(&state);
        state.feedRenews = renews;
        dm1_v1_text_print_message(&state, DM1_V1_COLOR_WHITE, "ONE");
        dm1_v1_text_set_game_time(&state, 30);
        dm1_v1_text_print_linefeed(&state);
        row = dm1_v1_text_get_row(&state, DM1_V1_MESSAGE_AREA_ROW_COUNT - 2);
        ASSERT_STR_EQ(row->text, "ONE", "linefeed preserves previous text");
        ASSERT_EQ(row->expirationTime, 70, "linefeed keeps the old deadline");
        row = dm1_v1_text_get_row(&state, DM1_V1_MESSAGE_AREA_ROW_COUNT - 1);
        ASSERT_EQ(row->expirationTime, renews ? -1 : 100, "new row");
    }

    dm1_v1_text_init(&state);
    state.feedRenews = DM1_V1_TEXT_FEED_RENEWS_OLD_ROW;
    dm1_v1_text_print_message(&state, DM1_V1_COLOR_WHITE, "ONE");
    dm1_v1_text_set_game_time(&state, 30);
    dm1_v1_text_print_linefeed(&state);
    row = dm1_v1_text_get_row(&state, DM1_V1_MESSAGE_AREA_ROW_COUNT - 2);
    ASSERT_STR_EQ(row->text, "ONE", "linefeed preserves previous text");
    ASSERT_EQ(row->textColors[0], DM1_V1_COLOR_WHITE,
              "empty F0046 does not recolor previous text");
    ASSERT_EQ(row->expirationTime, 100, "empty F0046 refreshes previous row");
    dm1_v1_text_set_game_time(&state, 70);
    dm1_v1_text_clear_expired_rows(&state);
    ASSERT_STR_EQ(row->text, "ONE", "refreshed row survives original expiry");
    dm1_v1_text_set_game_time(&state, 100);
    dm1_v1_text_clear_expired_rows(&state);
    ASSERT_STR_EQ(row->text, "", "refreshed row expires at its new deadline");
}

/* ── Test: Row expiration (F0044) ───────────────────────────────────── */
static void test_row_expiration(void) {
    DM1_V1_TextMessageState state;
    const DM1_V1_MessageRow* r;

    dm1_v1_text_init(&state);

    dm1_v1_text_print_message(&state, DM1_V1_COLOR_WHITE, "Temporary");

    /* Row should have expiration = 70 */
    r = dm1_v1_text_get_row(&state, DM1_V1_MESSAGE_AREA_ROW_COUNT - 1);
    ASSERT_EQ(r->expirationTime, DM1_V1_MESSAGE_ROW_EXPIRATION_TICKS,
              "expiration set to 70");

    /* Advance time past expiration */
    dm1_v1_text_set_game_time(&state, 71);
    dm1_v1_text_clear_expired_rows(&state);

    /* Row should be cleared */
    r = dm1_v1_text_get_row(&state, DM1_V1_MESSAGE_AREA_ROW_COUNT - 1);
    ASSERT_EQ(r->text[0], '\0', "expired row cleared");
    ASSERT_EQ(r->expirationTime, -1, "expired row expiration reset");
}

static void test_tick(void) {
    DM1_V1_TextMessageState state;

    dm1_v1_text_init(&state);
    dm1_v1_text_print_message(&state, DM1_V1_COLOR_WHITE, "Test tick");

    ASSERT_EQ(dm1_v1_text_get_active_row_count(&state), 1, "pre-tick active");

    /* Tick past expiration */
    dm1_v1_text_tick(&state, DM1_V1_MESSAGE_ROW_EXPIRATION_TICKS + 1);

    ASSERT_EQ(dm1_v1_text_get_active_row_count(&state), 0, "post-tick cleared");
}

/* ── Test: Scroll text ──────────────────────────────────────────────── */
static void test_scroll_text(void) {
    DM1_V1_TextMessageState state;

    dm1_v1_text_init(&state);

    ASSERT_EQ(dm1_v1_text_scroll_active(&state), 0, "scroll init inactive");

    dm1_v1_text_show_scroll(&state, "BEWARE!", DM1_V1_TEXT_TYPE_INSCRIPTION,
                            DM1_V1_COLOR_WHITE);
    ASSERT_EQ(dm1_v1_text_scroll_active(&state), 1, "scroll active");
    ASSERT_STR_EQ(state.scrollText.text, "BEWARE!", "scroll text content");
    ASSERT_EQ(state.scrollText.textType, DM1_V1_TEXT_TYPE_INSCRIPTION,
              "scroll text type");

    dm1_v1_text_clear_scroll(&state);
    ASSERT_EQ(dm1_v1_text_scroll_active(&state), 0, "scroll cleared");
}


static void test_scroll_layout_source_lock(void) {
    DM1_V1_ScrollLayout layout;
    unsigned char encoded[16];

    ASSERT_EQ(dm1_v1_text_scroll_measure_layout("ONE\nTWO\nTHREE", &layout),
              3, "scroll layout three lines");
    ASSERT_EQ(layout.lineCount, 3, "scroll layout lineCount");
    ASSERT_EQ(layout.storedLineCount, 3, "scroll layout stored count");
    ASSERT_EQ(layout.firstLineY,
              DM1_V1_SCROLL_TEXT_CENTER_Y - ((DM1_V1_TEXT_LINE_HEIGHT * 3) / 2),
              "scroll layout first Y centered");
    ASSERT_STR_EQ(layout.lines[0], "ONE", "scroll layout line 0");
    ASSERT_STR_EQ(layout.lines[1], "TWO", "scroll layout line 1");
    ASSERT_STR_EQ(layout.lines[2], "THREE", "scroll layout line 2");

    /* ReDMCSB F0341 preserves the double-trailing-newline quirk by reducing
     * the logical line count by one. */
    ASSERT_EQ(dm1_v1_text_scroll_measure_layout("ONE\nTWO\n\n", &layout),
              2, "scroll layout double trailing newline quirk");
    ASSERT_EQ(dm1_v1_text_scroll_measure_layout("ONE\n\n", &layout),
              1, "first separator is part of the double terminator");
    ASSERT_EQ(layout.storedLineCount, 1, "double terminator stores one line");
    ASSERT_STR_EQ(layout.lines[0], "ONE", "double terminator first line");
    ASSERT_EQ(layout.firstLineY,
              DM1_V1_SCROLL_TEXT_CENTER_Y - DM1_V1_TEXT_LINE_HEIGHT / 2,
              "double terminator centers one line");
    ASSERT_EQ(dm1_v1_text_scroll_measure_layout("ONE\n\n\n", &layout),
              2, "triple terminator retains one empty line");
    ASSERT_STR_EQ(layout.lines[1], "", "retained empty line");
    ASSERT_EQ(dm1_v1_text_scroll_measure_layout("ONE\n", &layout),
              1, "single terminator retains one line");

    /* ReDMCSB F0340 / CSBWin DisplayScrollText_OneLine scroll-glyph remap. */
    ASSERT_EQ(dm1_v1_text_scroll_encode_line("AZ{a", encoded, sizeof(encoded)),
              4, "scroll glyph encoded length");
    ASSERT_EQ(encoded[0], 1, "scroll glyph A maps to 1");
    ASSERT_EQ(encoded[1], 26, "scroll glyph Z maps to 26");
    ASSERT_EQ(encoded[2], 27, "scroll glyph { maps to 27");
    ASSERT_EQ(encoded[3], 'a', "scroll glyph lowercase unchanged");
}

static void test_log_render_plan(void) {
    const char* texts[8];
    int colors[8];
    DM1_V1_MessageRenderPlanPc34Compat plan;

    texts[0] = "T42: YOU SEE A SCROLL";
    colors[0] = DM1_V1_COLOR_WHITE;
    texts[1] = "SPELL PANEL OPENED";
    colors[1] = DM1_V1_COLOR_CYAN;
    texts[2] = "A DOOR OPENS";
    colors[2] = DM1_V1_COLOR_RED;
    texts[3] = "PARTY MOVED";
    colors[3] = DM1_V1_COLOR_CYAN;
    texts[4] = "THE WALL READS RUN";
    colors[4] = DM1_V1_COLOR_WHITE;
    texts[5] = "CAST SPELL #17";
    colors[5] = DM1_V1_COLOR_RED;
    texts[6] = "NO FOCUS: PRESS ENTER OR CLICK THE VIEW TO READ THE FRONT CELL";
    colors[6] = DM1_V1_COLOR_CYAN;
    texts[7] = "READY: CLICK CENTER TO ADVANCE OR READ, CLICK SIDES TO TURN, TAB PICKS THE FRONT CHAMPION";
    colors[7] = DM1_V1_COLOR_CYAN;

    ASSERT_STR_EQ(DM1_V1_TextMessage_StripTickPrefixPc34Compat(texts[0]),
                  "YOU SEE A SCROLL", "strip tick prefix");
    ASSERT_EQ(DM1_V1_TextMessage_IsPlayerFacingPc34Compat("SPELL PANEL OPENED"),
              0, "suppress debug spell panel");
    ASSERT_EQ(DM1_V1_TextMessage_IsPlayerFacingPc34Compat(
                  "NO FOCUS: PRESS ENTER OR CLICK THE VIEW TO READ THE FRONT CELL"),
              0, "suppress Firestaff synthetic no-focus inspect reroute");
    ASSERT_EQ(DM1_V1_TextMessage_IsPlayerFacingPc34Compat(
                  "PRESS ENTER ON A REAL FRONT-CELL TARGET"),
              0, "suppress Firestaff synthetic fallback inspect reroute");
    ASSERT_EQ(DM1_V1_TextMessage_IsPlayerFacingPc34Compat(
                  texts[7]),
              0, "suppress Firestaff synthetic HoC advance prompt reroute");
    ASSERT_EQ(DM1_V1_TextMessage_IsPlayerFacingPc34Compat("A DOOR OPENS"),
              1, "accept player-facing message");

    DM1_V1_TextMessage_BuildLogRenderPlanPc34Compat(texts, colors, 8, &plan);
    ASSERT_EQ(plan.rowCount, 3, "render plan accepted count");
    ASSERT_EQ(plan.lineHeight, DM1_V1_TEXT_LINE_HEIGHT, "render line height");
    ASSERT_EQ(plan.characterWidth, DM1_V1_TEXT_CHARACTER_WIDTH, "render char width");
    ASSERT_STR_EQ(plan.rows[3].text, "YOU SEE A SCROLL", "newest visible on bottom");
    ASSERT_EQ(plan.rows[3].color, DM1_V1_COLOR_WHITE, "newest color kept");
    ASSERT_STR_EQ(plan.rows[2].text, "A DOOR OPENS", "second visible above");
    ASSERT_STR_EQ(plan.rows[1].text, "THE WALL READS RUN", "third visible above");
}

/* ── Test: Damage indicators ────────────────────────────────────────── */
static void test_damage_indicators(void) {
    DM1_V1_TextMessageState state;
    const DM1_V1_DamageIndicator* d;

    dm1_v1_text_init(&state);

    ASSERT_EQ(dm1_v1_text_get_damage_count(&state), 0, "damage init empty");

    dm1_v1_text_show_damage(&state, 0, 25, 0);
    ASSERT_EQ(dm1_v1_text_get_damage_count(&state), 1, "damage count 1");

    d = dm1_v1_text_get_damage(&state, 0);
    ASSERT_NONNULL(d, "damage 0 non-null");
    ASSERT_EQ(d->value, 25, "damage value 25");
    ASSERT_EQ(d->championIndex, 0, "damage champion 0");
    ASSERT_EQ(d->big, 0, "damage small");

    /* Add big damage to champion 2 */
    dm1_v1_text_show_damage(&state, 2, 100, 1);
    ASSERT_EQ(dm1_v1_text_get_damage_count(&state), 2, "damage count 2");

    /* Tick to expire */
    dm1_v1_text_tick_damage(&state, DM1_V1_DAMAGE_DISPLAY_TICKS + 1);
    ASSERT_EQ(dm1_v1_text_get_damage_count(&state), 0, "damage all expired");
}

/* ── Test: Multiple scroll messages fill and scroll ─────────────────── */
static void test_multiple_messages_scroll(void) {
    DM1_V1_TextMessageState state;
    int i;
    char buf[32];

    dm1_v1_text_init(&state);

    /* Print 6 messages to force scrolling (4 rows, so 5th+ forces scroll) */
    for (i = 0; i < 6; i++) {
        snprintf(buf, sizeof(buf), "Message %d", i);
        dm1_v1_text_print_linefeed(&state);
        dm1_v1_text_print_message(&state, DM1_V1_COLOR_WHITE, buf);
    }

    /* Should have exactly 4 active rows */
    ASSERT_EQ(dm1_v1_text_get_active_row_count(&state) <= DM1_V1_MESSAGE_AREA_ROW_COUNT, 1,
              "scroll keeps at most ROW_COUNT rows");

    /* The latest message should be in the bottom row */
    const DM1_V1_MessageRow* lastRow =
        dm1_v1_text_get_row(&state, DM1_V1_MESSAGE_AREA_ROW_COUNT - 1);
    ASSERT_NONNULL(lastRow, "scroll bottom row exists");
    /* It should contain "Message 5" */
    ASSERT_STR_EQ(lastRow->text, "Message 5", "scroll bottom has latest msg");
}

/* ── Test: Constants match ReDMCSB ──────────────────────────────────── */
static void test_constants(void) {
    /* M532_MESSAGE_AREA_ROW_COUNT = 4 for PC */
    ASSERT_EQ(DM1_V1_MESSAGE_AREA_ROW_COUNT, 4, "ROW_COUNT=4");

    /* G2087_C6_TextCharacterWidth = 6 */
    ASSERT_EQ(DM1_V1_TEXT_CHARACTER_WIDTH, 6, "CharWidth=6");

    /* G2088_C7_TextLineHeight = 7 */
    ASSERT_EQ(DM1_V1_TEXT_LINE_HEIGHT, 7, "LineHeight=7");

    /* G2092_MessageAreaWidth = 320 */
    ASSERT_EQ(DM1_V1_MESSAGE_AREA_WIDTH, 320, "MsgAreaWidth=320");

    /* Max chars per row = 53 */
    ASSERT_EQ(DM1_V1_MESSAGE_MAX_CHARS_PER_ROW, 53, "MaxChars=53");

    /* Row expiration = 70 */
    ASSERT_EQ(DM1_V1_MESSAGE_ROW_EXPIRATION_TICKS, 70, "Expiration=70");

    /* Text types */
    ASSERT_EQ(DM1_V1_TEXT_TYPE_INSCRIPTION, 0, "TextType inscription=0");
    ASSERT_EQ(DM1_V1_TEXT_TYPE_MESSAGE, 1, "TextType message=1");
    ASSERT_EQ(DM1_V1_TEXT_TYPE_SCROLL, 2, "TextType scroll=2");

    /* Continuation indent = 12 */
    ASSERT_EQ(DM1_V1_MESSAGE_CONTINUATION_INDENT, 12, "ContIndent=12");
}

/* ── Test: SPELFAIL.C F0410 publishes through visible C015 ────────── */
static void test_spell_failure_f0410(void) {
    static const struct {
        const char* before;
        const char* skill;
        const char* after;
        const char* expected;
    } cases[] = {
        {" NEEDS MORE PRACTICE WITH THIS ", "WIZARD", " SPELL.",
         "HALK NEEDS MORE PRACTICE WITH THIS WIZARD SPELL."},
        {" MUMBLES A MEANINGLESS SPELL.", "", "",
         "HALK MUMBLES A MEANINGLESS SPELL."},
        {" NEEDS AN EMPTY FLASK IN HAND FOR POTION.", "", "",
         "HALK NEEDS AN EMPTY FLASK IN HAND FOR POTION."}
    };
    size_t i;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        DM1_V1_TextMessageState state;
        const DM1_V1_MessageRow* row;
        dm1_v1_text_init(&state);
        ASSERT_EQ(dm1_v1_text_print_spell_failure_f0410(
                      &state, 47, DM1_V1_COLOR_CYAN, 1, "HALK",
                      cases[i].before, cases[i].skill, cases[i].after),
                  1, "F0410 accepts authenticated source fragments");
        ASSERT_EQ(dm1_v1_text_get_active_row_count(&state), 1,
                  "F0410 writes exactly one visible row for stock text");
        row = dm1_v1_text_get_row(
            &state, DM1_V1_MESSAGE_AREA_ROW_COUNT - 1);
        ASSERT_NONNULL(row, "F0410 bottom row exists");
        ASSERT_STR_EQ(row->text, cases[i].expected,
                      "F0410 assembles exact stock English text");
        ASSERT_EQ(row->color, DM1_V1_COLOR_CYAN,
                  "F0410 writes C04 cyan");
        ASSERT_EQ(row->expirationTime, 117,
                  "F0410 expiration is current tick plus 70");
    }

    {
        DM1_V1_TextMessageState state;
        dm1_v1_text_init(&state);
        ASSERT_EQ(dm1_v1_text_print_spell_failure_f0410(
                      &state, 47, DM1_V1_COLOR_CYAN, 1, "", "bad", "", ""),
                  0, "F0410 rejects a missing champion name");
        ASSERT_EQ(dm1_v1_text_get_active_row_count(&state), 0,
                  "rejected F0410 input cannot mutate C015");
    }
}

static void test_message_after_replacements_f0381(void) {
    DM1_V1_TextMessageState state;
    const DM1_V1_MessageRow* row;

    dm1_v1_text_init(&state);
    ASSERT_EQ(dm1_v1_text_print_message_after_replacements_f0381(
                  &state, 23, "IT COMES UP HEADS.", "HALK"),
              1, "F0381 accepts the stock HEADS message");
    row = dm1_v1_text_get_row(&state, DM1_V1_MESSAGE_AREA_ROW_COUNT - 1);
    ASSERT_STR_EQ(row->text, "IT COMES UP HEADS.",
                  "F0381 publishes exact HEADS text");
    ASSERT_EQ(row->color, DM1_V1_COLOR_CYAN,
              "F0381 publishes C04 cyan");
    ASSERT_EQ(row->expirationTime, 93,
              "F0381 expiry is source tick plus 70");

    dm1_v1_text_init(&state);
    ASSERT_EQ(dm1_v1_text_print_message_after_replacements_f0381(
                  &state, 24, "@pFLIPS THE COIN.", "HALK"),
              1, "F0381 accepts its bounded champion replacement");
    row = dm1_v1_text_get_row(&state, DM1_V1_MESSAGE_AREA_ROW_COUNT - 1);
    ASSERT_STR_EQ(row->text, "HALK FLIPS THE COIN.",
                  "F0381 replaces @p with champion name and source space");

    dm1_v1_text_init(&state);
    ASSERT_EQ(dm1_v1_text_print_message_after_replacements_f0381(
                  &state, 24, "BAD @x TOKEN", "HALK"),
              0, "F0381 fails closed on unsupported replacement token");
    ASSERT_EQ(dm1_v1_text_get_active_row_count(&state), 0,
              "rejected F0381 replacement cannot mutate C015");
}

static void test_l10n_named_template_expansion(void) {
    char output[128];

    ASSERT_EQ(dm1_v1_text_expand_l10n_template(
                  "{champion} NEEDS PRACTICE WITH {skill}.",
                  "HALK", "WIZARD", output, sizeof(output)),
              1, "DM1 l10n template accepts named fields");
    ASSERT_STR_EQ(output, "HALK NEEDS PRACTICE WITH WIZARD.",
                  "DM1 l10n template expands the English order");
    ASSERT_EQ(dm1_v1_text_expand_l10n_template(
                  "{skill}: PRACTICE NEEDED BY {champion}.",
                  "HALK", "WIZARD", output, sizeof(output)),
              1, "DM1 l10n template permits translated word order");
    ASSERT_STR_EQ(output, "WIZARD: PRACTICE NEEDED BY HALK.",
                  "translated order is independent of source order");
    ASSERT_EQ(dm1_v1_text_expand_l10n_template(
                  "BAD {unknown}", "HALK", "WIZARD",
                  output, sizeof(output)),
              0, "unknown fields fail closed");
    ASSERT_STR_EQ(output, "", "failed expansion cannot leak partial text");

    {
        DM1_V1_TextMessageState state;
        const DM1_V1_MessageRow* row;
        dm1_v1_text_init(&state);
        ASSERT_EQ(dm1_v1_text_print_localized_message(
                      &state, 31, DM1_V1_COLOR_CYAN, 1,
                      "WIZARD: PRACTICE NEEDED BY HALK."),
                  1, "localized C015 writer accepts reordered text");
        row = dm1_v1_text_get_row(
            &state, DM1_V1_MESSAGE_AREA_ROW_COUNT - 1);
        ASSERT_STR_EQ(row->text, "WIZARD: PRACTICE NEEDED BY HALK.",
                      "localized C015 writer publishes expanded text");
        ASSERT_EQ(row->color, DM1_V1_COLOR_CYAN,
                  "localized C015 writer preserves caller color");
        ASSERT_EQ(row->expirationTime, 101,
                  "localized C015 writer preserves source lifetime");

        dm1_v1_text_init(&state);
        ASSERT_EQ(dm1_v1_text_print_localized_message(
                      &state, 31, DM1_V1_COLOR_CYAN, 0,
                      "ÅÄÖ"),
                  1, "localized C015 writer accepts UTF-8 text");
        ASSERT_EQ(state.cursorColumn,
                  3 * DM1_V1_TEXT_CHARACTER_WIDTH,
                  "C015 advances once per Unicode codepoint, not UTF-8 byte");
    }
}

/* ── Test: Legacy DM1_V1_LegacyTextStatePc34 compatibility ───────────────────────── */
static void test_legacy_compat(void) {
    DM1_V1_LegacyTextStatePc34 s;
    const DM1_V1_LegacyTextMessagePc34* msg;

    DM1_V1_LegacyText_InitPc34Compat(&s);
    ASSERT_EQ(DM1_V1_LegacyText_GetActiveCountPc34Compat(&s), 0, "legacy init empty");

    DM1_V1_LegacyText_ShowPc34Compat(&s, "Test", 10, 20, 15, 0);
    ASSERT_EQ(DM1_V1_LegacyText_GetActiveCountPc34Compat(&s), 1, "legacy count 1");

    msg = DM1_V1_LegacyText_GetMessagePc34Compat(&s, 0);
    ASSERT_NONNULL(msg, "legacy msg non-null");
    ASSERT_STR_EQ(msg->text, "Test", "legacy msg text");
    ASSERT_EQ(msg->x, 10, "legacy msg x");
    ASSERT_EQ(msg->y, 20, "legacy msg y");
    ASSERT_EQ(msg->color, 15, "legacy msg color");

    DM1_V1_LegacyText_ShowCenteredPc34Compat(&s, "Centered", 100, 8);
    ASSERT_EQ(DM1_V1_LegacyText_GetActiveCountPc34Compat(&s), 2, "legacy count 2");

    {
        int remaining = s.messages[0].ticksRemaining;
        DM1_V1_LegacyText_TickPc34Compat(&s, -1);
        ASSERT_EQ(s.messages[0].ticksRemaining, remaining, "negative elapsed time ignored");
        DM1_V1_LegacyText_TickPc34Compat(&s, 0);
        ASSERT_EQ(s.messages[0].ticksRemaining, remaining, "zero elapsed time ignored");
    }
    DM1_V1_LegacyText_TickPc34Compat(&s, DM1_V1_LEGACY_TEXT_DISPLAY_TICKS_PC34 + 1);
    ASSERT_EQ(DM1_V1_LegacyText_GetActiveCountPc34Compat(&s), 0, "legacy tick expired");
}

/* ── Main ───────────────────────────────────────────────────────────── */
int main(void) {
    printf("=== DM1 V1 Text/Message Display Source-Lock Gate ===\n");
    printf("ReDMCSB: TEXT.C F0042-F0054, DRAWMSGA.C F0696, DEFS.H\n\n");

    test_constants();
    test_spell_failure_f0410();
    test_message_after_replacements_f0381();
    test_l10n_named_template_expansion();
    test_init();
    test_cursor_movement();
    test_clear_all_rows();
    test_print_message_basic();
    test_print_message_newline();
    test_print_message_word_wrap();
    test_message_wrap_source_columns();
    test_message_wrap_boundaries();
    test_message_segment_colors();
    test_print_character();
    test_linefeed();
    test_linefeed_at_top_left();
    test_linefeed_refreshes_previous_row();
    test_row_expiration();
    test_tick();
    test_scroll_text();
    test_scroll_layout_source_lock();
    test_log_render_plan();
    test_damage_indicators();
    test_multiple_messages_scroll();
    test_legacy_compat();

    printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}

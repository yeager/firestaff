#include "csb_v1_runtime_pc34_compat.h"
#include "dm1_v1_input_command_queue_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int passed;
static int failed;

#define CHECK(condition, message) do { \
    if (condition) { ++passed; printf("  PASS: %s\n", message); } \
    else { ++failed; printf("  FAIL: %s\n", message); } \
} while (0)

static void put_le16(unsigned char *bytes, int offset, unsigned short value)
{
    bytes[offset] = (unsigned char)(value & 0xffu);
    bytes[offset + 1] = (unsigned char)(value >> 8);
}

static void make_dungeon(CSB_V1_DungeonData *dungeon,
                         unsigned char *raw, int visible)
{
    memset(dungeon, 0, sizeof(*dungeon));
    memset(raw, (unsigned char)(1u << 5), 256u);
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 3;
    dungeon->level_heights[0] = 3;
    dungeon->square_bytes = 1;
    dungeon->raw_data = raw;
    dungeon->raw_size = 256;
    dungeon->square_first_thing_base = 66;
    dungeon->square_first_thing_count = 1;
    dungeon->thing_data_bases[2] = 68;
    dungeon->thing_type_counts[2] = 3;
    dungeon->text_data_base = 160;
    dungeon->text_word_count = 4;
    raw[1] |= 0x10u;
    put_le16(raw, 60, 0u);
    put_le16(raw, 66, (unsigned short)((2u << 10) | 2u));
    /* Chain index 2 -> 1 -> 0: visible HEL, hidden BAD, visible TWO. */
    put_le16(raw, 68, 0xfffeu);
    put_le16(raw, 70, (unsigned short)((visible ? 1u : 0u) | (2u << 3)));
    put_le16(raw, 72, (unsigned short)(2u << 10));
    put_le16(raw, 74, (unsigned short)(2u << 3));
    put_le16(raw, 76, (unsigned short)((2u << 10) | 1u));
    put_le16(raw, 78, (unsigned short)(visible ? 1u : 0u));
    put_le16(raw, 160, (unsigned short)((7u << 10) | (4u << 5) | 11u));
    put_le16(raw, 162, (unsigned short)(31u << 10));
    put_le16(raw, 164, (unsigned short)((19u << 10) | (22u << 5) | 14u));
    put_le16(raw, 166, (unsigned short)(31u << 10));
}

static void prepare_party(CSB_V1_RuntimeProfile *profile,
                          CSB_V1_DungeonData *dungeon)
{
    csb_v1_runtime_init(profile, NULL);
    profile->chaos_magic.magic_initialized = 1;
    profile->dungeon_handle = dungeon;
    profile->current_level = 0;
    profile->party_x = 0;
    profile->party_y = 0;
    profile->party_dir = CSB_V1_DIR_SOUTH;
    profile->champion_count = 1;
    profile->party_state_valid = 1;
    profile->party_state.ChampionCount = 1;
    profile->party_state.Champions[0].CurrentHealth = 100;
}

static int move_forward(CSB_V1_RuntimeProfile *profile)
{
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;

    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    if (!DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
            &queue, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0)) return 0;
    return csb_v1_runtime_process_input_queue(profile, &queue, 0, 0, 0,
                                              &result) == 1 &&
           result.movement_step_applied == 1;
}

/* A long valid C02 must not overwrite the next display row or lose the
 * separately retained full decoded receipt. */
static void check_long_message(CSB_V1_VariantId variant)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    unsigned char raw[512];
    int i;

    make_dungeon(&dungeon, raw, 1);
    memset(raw + 160, 0, sizeof(raw) - 160u);
    dungeon.raw_size = sizeof(raw);
    dungeon.thing_type_counts[2] = 1;
    dungeon.text_word_count = 47;
    put_le16(raw, 66, (unsigned short)(2u << 10));
    put_le16(raw, 68, 0xfffeu);
    put_le16(raw, 70, 1u);
    /* 138 A glyphs followed by the F0168 terminator. */
    for (i = 0; i < 46; ++i) put_le16(raw, 160 + i * 2, 0u);
    put_le16(raw, 252, (unsigned short)(31u << 10));
    prepare_party(&profile, &dungeon);
    profile.variant_id = variant;
    CHECK(move_forward(&profile), "F0267 enters the long C02 square");
    CHECK(profile.csbwin_text_message_receipt.valid &&
              strlen(profile.csbwin_text_message_receipt.text) == 138u,
          "F0276 retains the full 138-glyph decoded receipt");
    CHECK(profile.csb_party_text_rows_receipt.valid &&
              strlen(profile.csb_party_text_rows_receipt.rows[1]) == 53u &&
              strlen(profile.csb_party_text_rows_receipt.rows[2]) == 53u &&
              strncmp(profile.csb_party_text_rows_receipt.rows[2], "  ", 2u) == 0 &&
              strlen(profile.csb_party_text_rows_receipt.rows[3]) == 36u &&
              strncmp(profile.csb_party_text_rows_receipt.rows[3], "  ", 2u) == 0 &&
              profile.csb_party_text_row_colors[1] == 15u &&
              profile.csb_party_text_row_colors[2] == 15u &&
              profile.csb_party_text_row_colors[3] == 15u,
          "F0646 splits long words and F0047 indents continuation rows");
}

/* Encode the F31J F0168 second-pass bytes into F0508's five-bit codes. */
static void put_f31j_text(unsigned char *raw, int offset,
                          const unsigned char *text, size_t length)
{
    unsigned codes[128];
    size_t n = 0;
    for (size_t i = 0; i < length && n + 4 < 128; ++i) {
        codes[n++] = text[i] >> 4;
        codes[n++] = text[i] & 15u;
    }
    do { codes[n++] = 31u; } while (n % 3u);
    for (size_t i = 0; i < n; i += 3) {
        unsigned word = (codes[i] << 10) | (codes[i+1] << 5) | codes[i+2];
        put_le16(raw, offset + (int)(i / 3u) * 2, (unsigned short)word);
    }
}

/* F0044 tests each row's F0046 timestamp independently. A later
 * message cannot extend the earlier row's lifetime. */
static void check_f31j_row_expiry(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    unsigned char raw[256];
    make_dungeon(&dungeon, raw, 1);
    dungeon.text_word_count = 8;
    put_le16(raw, 70, (4u << 3) | 1u);
    put_le16(raw, 74, 4u << 3);
    put_le16(raw, 78, 1u);
    put_f31j_text(raw, 160, (const unsigned char *)"HEL", 3);
    put_f31j_text(raw, 168, (const unsigned char *)"TWO", 3);
    prepare_party(&profile, &dungeon);
    profile.variant_id = CSB_V1_VARIANT_FMTOWNS_JA;
    profile.game_time = 10u;
    CHECK(move_forward(&profile) &&
          strcmp(profile.csb_party_text_rows_receipt.rows[2], "HEL") == 0 &&
          strcmp(profile.csb_party_text_rows_receipt.rows[3], "TWO") == 0 &&
          profile.csb_party_text_row_game_times[2] == 10u &&
          profile.csb_party_text_row_game_times[3] == 10u,
          "F31J F0276 publishes each source row with its own timestamp");
    /* A Japanese double-byte glyph must survive F0168's second pass
     * even when the display has no ROM to render it. */
    {
        static const unsigned char jis[] = {0x82u, 0xa0u};
        put_f31j_text(raw, 160, jis, sizeof(jis));
        put_le16(raw, 70, 1u);
        put_le16(raw, 66, (2u << 10) | 0u);
        prepare_party(&profile, &dungeon);
        profile.variant_id = CSB_V1_VARIANT_FMTOWNS_JA;
        CHECK(move_forward(&profile) && profile.csbwin_text_message_receipt.valid &&
              (unsigned char)profile.csbwin_text_message_receipt.text[0] == 0x82u &&
              (unsigned char)profile.csbwin_text_message_receipt.text[1] == 0xa0u &&
              profile.csbwin_text_message_receipt.text[2] == 0,
              "F31J F0168 preserves native Shift-JIS bytes in the message receipt");
        CHECK(profile.csb_party_text_rows_receipt.valid &&
              (unsigned char)profile.csb_party_text_rows_receipt.rows[3][0] == 0x82u &&
              (unsigned char)profile.csb_party_text_rows_receipt.rows[3][1] == 0xa0u,
              "F31J F0646 retains native JIS for the ROM renderer");
        {
            char rows[4][128];
            CHECK(csb_v1_runtime_format_f31j_message_rows_pc34(
                      "\x82\xa0|\x82\xa2", rows) == 1 &&
                  (unsigned char)rows[0][0] == 0x82u &&
                  (unsigned char)rows[0][1] == 0xa0u &&
                  (unsigned char)rows[0][2] == 0x82u &&
                  (unsigned char)rows[0][3] == 0xa2u && rows[0][4] == 0,
                  "F31J F0646 consumes the source break marker");
            CHECK(csb_v1_runtime_format_f31j_message_rows_pc34(
                      "\x82", rows) == 0,
                  "F31J rejects a truncated Shift-JIS glyph");
        }
        /* Recreate the two-row receipt for the expiry checks below. */
        put_f31j_text(raw, 160, (const unsigned char *)"HEL", 3);
        put_le16(raw, 70, (4u << 3) | 1u);
        put_le16(raw, 66, (2u << 10) | 2u);
        prepare_party(&profile, &dungeon);
        profile.variant_id = CSB_V1_VARIANT_FMTOWNS_JA;
        profile.game_time = 10u;
        CHECK(move_forward(&profile), "F31J rebuilds native rows for expiry");
    }
    /* Model a subsequent F0046 print at tick 40. */
    profile.csb_party_text_row_game_times[3] = 40u;
    profile.csb_party_text_rows_receipt.source_game_time = 40u;
    profile.game_time = 79u;
    CHECK(csb_v1_runtime_text_row_active_pc34(&profile, 2) &&
          csb_v1_runtime_text_row_active_pc34(&profile, 3),
          "F31J both rows remain through the older row's tick 69");
    profile.game_time = 80u;
    CHECK(!csb_v1_runtime_text_row_active_pc34(&profile, 2) &&
           csb_v1_runtime_text_row_active_pc34(&profile, 3),
          "F31J F0044 expires only the older row at tick 70");
    profile.game_time = 110u;
    CHECK(!csb_v1_runtime_text_row_active_pc34(&profile, 3),
          "F31J F0044 expires the newer row at its own tick 70");
    /* F31E, Atari and Amiga retain four C015 rows. F0044 applies the
     * same independent expiration to each row. */
    profile.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    for (int row = 0; row < 4; ++row) {
        strcpy(profile.csb_party_text_rows_receipt.rows[row], "ROW");
        profile.csb_party_text_row_game_times[row] = 10u + (uint32_t)row * 10u;
    }
    profile.game_time = 80u;
    CHECK(!csb_v1_runtime_text_row_active_pc34(&profile, 0) &&
          csb_v1_runtime_text_row_active_pc34(&profile, 1) &&
          csb_v1_runtime_text_row_active_pc34(&profile, 2) &&
          csb_v1_runtime_text_row_active_pc34(&profile, 3) &&
          !csb_v1_runtime_text_row_active_pc34(&profile, -1) &&
          !csb_v1_runtime_text_row_active_pc34(&profile, 4),
          "F0044 expires each of the four C015 rows independently");
    profile.game_time = 100u;
    CHECK(!csb_v1_runtime_text_row_active_pc34(&profile, 2) &&
          csb_v1_runtime_text_row_active_pc34(&profile, 3),
          "F0044 retains the final row after earlier rows expire");
}

static void check_f31j_ank_rows(void)
{
    char rows[4][128], long_text[81];
    memset(long_text, 'A', sizeof(long_text));
    long_text[sizeof(long_text) - 1] = 0;
    CHECK(csb_v1_runtime_format_f31j_ank_rows_pc34("ONE\nTWO", rows) == 2 &&
          strcmp(rows[0], "ONE") == 0 && strcmp(rows[1], "TWO") == 0,
          "F31J F0047 explicit rows have no continuation inset");
    CHECK(csb_v1_runtime_format_f31j_ank_rows_pc34(long_text, rows) == 2 &&
          strlen(rows[0]) == 37 && strlen(rows[1]) == 6,
          "F31J F0646 keeps the last two 224px rows");
    CHECK(csb_v1_runtime_format_f31j_ank_rows_pc34(
              "012345678901234567890123456789 ABCDEFGHIJKLM", rows) == 2 &&
          strcmp(rows[0], "012345678901234567890123456789") == 0 &&
          strcmp(rows[1], "ABCDEFGHIJKLM") == 0,
          "F31J F0646 wraps at the last space");
    CHECK(csb_v1_runtime_format_f31j_ank_rows_pc34("\x82\xa0", rows) == 0,
          "F31J JIS requires the original ROM font");
    CHECK(csb_v1_runtime_format_f31j_ank_rows_pc34("\x1b" "ABC", rows) == 0 &&
          rows[0][0] == 0,
          "F0818 leading ESC requires the Japanese ROM path");
}

static void check_f0646_rows(void)
{
    char rows[4][128], long_text[230];
    memset(long_text, 'A', sizeof(long_text));
    long_text[sizeof(long_text) - 1u] = 0;
    CHECK(csb_v1_runtime_format_dungeon_text_rows_pc34(
              "ONE\nTWO", rows) == 2 &&
          strcmp(rows[0], "ONE") == 0 && strcmp(rows[1], "TWO") == 0,
          "Explicit line break is retained in bounded text rows");
    CHECK(csb_v1_runtime_format_dungeon_text_rows_pc34(
              "01234567890123456789012345678901234567890123456789 WORD NEXT", rows) == 2 &&
          strcmp(rows[0], "01234567890123456789012345678901234567890123456789") == 0 &&
          strcmp(rows[1], "  WORD NEXT") == 0,
          "F0646 prefers the final space and F0047 applies the continuation inset");
    CHECK(csb_v1_runtime_format_dungeon_text_rows_pc34(long_text, rows) == 4 &&
          strlen(rows[0]) == 53u && strlen(rows[1]) == 53u &&
          strlen(rows[2]) == 53u && strlen(rows[3]) == 25u,
          "Only the last four source rows survive scrolling");
}

int main(void)
{
    static const CSB_V1_VariantId amigaVariants[] = {
        CSB_V1_VARIANT_AMIGA31_EN,
        CSB_V1_VARIANT_AMIGA31_MULTI,
        CSB_V1_VARIANT_AMIGA35_EN,
        CSB_V1_VARIANT_AMIGA35_MULTI
    };
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    unsigned char raw[256];
    int variantIndex;

    check_f0646_rows();
    check_f31j_ank_rows();
    check_f31j_row_expiry();
    make_dungeon(&dungeon, raw, 1);
    prepare_party(&profile, &dungeon);
    CHECK(move_forward(&profile), "F0267 moves party onto the loaded C02 square");
    CHECK(profile.csbwin_text_message_receipt.valid &&
              strcmp(profile.csbwin_text_message_receipt.text, "TWO") == 0,
          "F0276 retains the last visible C02 receipt after processing the chain in order");
    CHECK(profile.csb_party_text_rows_receipt.valid &&
              strcmp(profile.csb_party_text_rows_receipt.rows[2], "HEL") == 0 &&
              strcmp(profile.csb_party_text_rows_receipt.rows[3], "TWO") == 0 &&
              profile.csb_party_text_row_colors[2] == 15u &&
              profile.csb_party_text_row_colors[3] == 15u,
          "F0276 prints multiple visible C02s in source order and skips hidden text");
    profile.game_time = profile.csbwin_text_message_receipt.source_game_time + 69u;
    CHECK(csb_v1_runtime_text_message_active_pc34(&profile),
          "F0046 retains the authentic C015 message through tick 69");
    profile.game_time = profile.csbwin_text_message_receipt.source_game_time + 70u;
    CHECK(!csb_v1_runtime_text_message_active_pc34(&profile),
          "F0046 expires the authentic C015 message exactly at tick 70");

    profile.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    profile.csbwin_text_message_receipt.valid = 1;
    profile.csbwin_text_message_receipt.text[0] = 'X';
    profile.csbwin_text_message_receipt.text[1] = '\0';
    profile.csbwin_text_message_receipt.source_game_time = profile.game_time;
    profile.game_time += 69u;
    CHECK(csb_v1_runtime_text_message_active_pc34(&profile),
          "FM Towns MEDIA099 retains a C015 row through tick 69");
    profile.game_time += 1u;
    CHECK(!csb_v1_runtime_text_message_active_pc34(&profile),
          "FM Towns MEDIA099 expires a C015 row at tick 70");

    profile.csbwin_text_message_receipt.valid = 1;
    profile.csbwin_text_message_receipt.text[0] = 'X';
    profile.csbwin_text_message_receipt.text[1] = '\0';
    profile.csbwin_text_message_receipt.source_game_time = 0;
    for (variantIndex = 0;
         variantIndex < (int)(sizeof(amigaVariants) / sizeof(amigaVariants[0]));
         ++variantIndex) {
        char label[96];
        profile.variant_id = amigaVariants[variantIndex];
        profile.game_time = 69u;
        (void)snprintf(label, sizeof(label),
                       "MEDIA099 Amiga variant %d retains C015 through tick 69",
                       (int)profile.variant_id);
        CHECK(csb_v1_runtime_text_message_active_pc34(&profile), label);
        profile.game_time = 70u;
        (void)snprintf(label, sizeof(label),
                       "MEDIA099 Amiga variant %d expires C015 at tick 70",
                       (int)profile.variant_id);
        CHECK(!csb_v1_runtime_text_message_active_pc34(&profile), label);
    }

    /* The original Amiga and Atari Dungeon.DAT share the normalized
     * TEXTSTRING layout: Visible is bit 0 and the offset starts at bit 3. */
    for (variantIndex = 0;
         variantIndex < (int)(sizeof(amigaVariants) / sizeof(amigaVariants[0]));
         ++variantIndex) {
        char label[96];
        make_dungeon(&dungeon, raw, 1);
        put_le16(raw, 70, (2u << 3) | 1u);
        put_le16(raw, 74, 2u << 3);
        put_le16(raw, 78, 1u);
        prepare_party(&profile, &dungeon);
        profile.variant_id = amigaVariants[variantIndex];
        (void)snprintf(label, sizeof(label),
                       "Amiga variant %d decodes only source-visible C02s",
                       (int)profile.variant_id);
        CHECK(move_forward(&profile) && profile.csb_party_text_rows_receipt.valid &&
                  strcmp(profile.csb_party_text_rows_receipt.rows[2], "HEL") == 0 &&
                  strcmp(profile.csb_party_text_rows_receipt.rows[3], "TWO") == 0,
              label);
    }

    make_dungeon(&dungeon, raw, 0);
    prepare_party(&profile, &dungeon);
    CHECK(move_forward(&profile), "F0267 still moves onto an invisible C02 square");
    CHECK(!profile.csbwin_text_message_receipt.valid,
          "invisible or malformed C02 text remains fail-closed");

    check_long_message(CSB_V1_VARIANT_AMIGA31_EN);
    check_long_message(CSB_V1_VARIANT_FMTOWNS_EN);
    printf("PASSED: %d\nFAILED: %d\n", passed, failed);
    return failed ? 1 : 0;
}

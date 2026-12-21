#include "dm2_v1_querydb_pc34_compat.h"
#include "dm2_v1_scroll_text_selector.h"
#include "dm2_v1_scroll_text_format.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* ---- Mock state ---- */
static int16_t mock_gdat_return = 0;
static int8_t mock_gdat_last_a, mock_gdat_last_b, mock_gdat_last_c, mock_gdat_last_d;

static int16_t mock_query_gdat_entry_data_index(void *ctx __attribute__((unused)),
    int8_t a, int8_t b, int8_t c, int8_t d)
{
    mock_gdat_last_a = a; mock_gdat_last_b = b;
    mock_gdat_last_c = c; mock_gdat_last_d = d;
    return mock_gdat_return;
}

static int32_t mock_dbspec_return = 0;
static int32_t mock_dbspec_last_record = 0;
static int32_t mock_dbspec_last_index = 0;

static int32_t mock_query_gdat_dbspec_word_value(void *ctx __attribute__((unused)),
    int32_t record, int32_t idx)
{
    mock_dbspec_last_record = record;
    mock_dbspec_last_index = idx;
    return mock_dbspec_return;
}

static uint8_t mock_cls1_return = 0;

static uint8_t mock_actuator_record[8];
static void *mock_get_address_of_record(void *ctx __attribute__((unused)),
    uint16_t record __attribute__((unused)))
{
    return mock_actuator_record;
}

static uint8_t mock_query_cls1_from_record(void *ctx __attribute__((unused)),
    int32_t record __attribute__((unused)))
{
    return mock_cls1_return;
}

static void *mock_ai_spec_ptr = NULL;

static int16_t mock_hero_max_load;
static int16_t mock_player_weight;

static int16_t mock_get_hero_max_load(void *ctx __attribute__((unused)),
                                     int hero __attribute__((unused)))
{
    return mock_hero_max_load;
}

static int16_t mock_get_player_weight(void *ctx __attribute__((unused)),
                                      int hero __attribute__((unused)))
{
    return mock_player_weight;
}

static void *mock_query_creature_ai_spec_from_type(void *ctx __attribute__((unused)),
    int32_t type __attribute__((unused)))
{
    return mock_ai_spec_ptr;
}

static int mock_text_queries;
static int8_t mock_text_a, mock_text_b, mock_text_c;

static char *mock_query_gdat_text(void *ctx __attribute__((unused)),
    int8_t a, int8_t b, int8_t c, char *buf)
{
    mock_text_queries++;
    mock_text_a = a;
    mock_text_b = b;
    mock_text_c = c;
    strcpy(buf, "FIGHTER");
    return buf;
}

/* ---- Helper: build callback struct with all NULLs ---- */
static DM2_V1_QueryDbCallbacks null_callbacks(void)
{
    DM2_V1_QueryDbCallbacks cb;
    memset(&cb, 0, sizeof(cb));
    return cb;
}

/* ================================================================ */
/* Test 1: dm2_v1_query_098d_000f — 5x5 grid position calculation   */
/* ================================================================ */
static void test_query_098d_000f(void)
{
    int16_t w1, w2;

    dm2_v1_query_098d_000f(0, 0, 0, &w1, &w2);
    assert(w1 == 0 && w2 == 0);

    dm2_v1_query_098d_000f(0, 0, 4, &w1, &w2);
    assert(w1 == 4 && w2 == 0);

    dm2_v1_query_098d_000f(0, 0, 5, &w1, &w2);
    assert(w1 == 0 && w2 == 1);

    dm2_v1_query_098d_000f(1, 1, 6, &w1, &w2);
    assert(w1 == 5 && w2 == 5);

    dm2_v1_query_098d_000f(2, 3, 12, &w1, &w2);
    assert(w1 == 10 && w2 == 14);

    dm2_v1_query_098d_000f(0, 0, 24, &w1, &w2);
    assert(w1 == 4 && w2 == 4);

    printf("  PASS: test_query_098d_000f\n");
}

/* ================================================================ */
/* Test 2: dm2_v1_is_cls1_critical_for_load                         */
/* ================================================================ */
static void test_is_cls1_critical_for_load(void)
{
    /* True cases */
    assert(dm2_v1_is_cls1_critical_for_load(0x1b) == true);
    assert(dm2_v1_is_cls1_critical_for_load(0x06) == true);
    assert(dm2_v1_is_cls1_critical_for_load(0x05) == true);

    /* False cases */
    assert(dm2_v1_is_cls1_critical_for_load(0x00) == false);
    assert(dm2_v1_is_cls1_critical_for_load(0x01) == false);
    assert(dm2_v1_is_cls1_critical_for_load(0x1a) == false);
    assert(dm2_v1_is_cls1_critical_for_load(0x07) == false);

    printf("  PASS: test_is_cls1_critical_for_load\n");
}

/* ================================================================ */
/* Test 3: dm2_v1_is_tile_blocked                                    */
/* ================================================================ */
static void test_is_tile_blocked(void)
{
    /* type=0: wall => blocked */
    assert(dm2_v1_is_tile_blocked(0x00) == 1);

    /* type=1 corridor: not blocked */
    assert(dm2_v1_is_tile_blocked(0x20) == 0);

    /* type=2 pit: not blocked */
    assert(dm2_v1_is_tile_blocked(0x40) == 0);

    /* type=3 stairs: not blocked */
    assert(dm2_v1_is_tile_blocked(0x60) == 0);

    /* type=4 door subtypes */
    assert(dm2_v1_is_tile_blocked(0x80) == 0);  /* subtype 0: open */
    assert(dm2_v1_is_tile_blocked(0x81) == 0);  /* subtype 1: open */
    assert(dm2_v1_is_tile_blocked(0x82) == 1);  /* subtype 2: blocked */
    assert(dm2_v1_is_tile_blocked(0x83) == 1);  /* subtype 3: blocked */
    assert(dm2_v1_is_tile_blocked(0x84) == 1);  /* subtype 4: blocked */
    assert(dm2_v1_is_tile_blocked(0x85) == 0);  /* subtype 5: open */

    /* type=5: not blocked */
    assert(dm2_v1_is_tile_blocked(0xA0) == 0);

    /* type=6: conditional on bits */
    assert(dm2_v1_is_tile_blocked(0xC0) == 1);  /* no bit2, no bit0: blocked */
    assert(dm2_v1_is_tile_blocked(0xC1) == 0);  /* bit0=1: not blocked */
    assert(dm2_v1_is_tile_blocked(0xC4) == 0);  /* bit2=1: not blocked */

    /* type=7: blocked */
    assert(dm2_v1_is_tile_blocked(0xE0) == 1);

    printf("  PASS: test_is_tile_blocked\n");
}

static void test_query_tile_encoding(void)
{
    /* ReDMCSB DEFS.H: M034_SQUARE_TYPE/M035_SQUARE and C02/C03/C05
     * element constants (lines 1001-1012). */
    assert(dm2_v1_query_tile_type(0x65, NULL, NULL) == 3);
    assert(dm2_v1_query_tile_flags(0x65, NULL, NULL) == 5);
    assert(dm2_v1_query_tile_type(0x1e5, NULL, NULL) == 7);
    assert(dm2_v1_query_tile_flags(0x1e5, NULL, NULL) == 5);

    assert(dm2_v1_query_tile_is_pit(0x40, NULL, NULL) == 1);
    assert(dm2_v1_query_tile_is_stairs(0x60, NULL, NULL) == 1);
    assert(dm2_v1_query_tile_is_teleporter(0xa0, NULL, NULL) == 1);
    assert(dm2_v1_query_tile_is_pit(0x60, NULL, NULL) == 0);
    assert(dm2_v1_query_tile_is_stairs(0xa0, NULL, NULL) == 0);
    assert(dm2_v1_query_tile_is_teleporter(0xe0, NULL, NULL) == 0);

    printf("  PASS: test_query_tile_encoding\n");
}

/* ================================================================ */
/* Test 4: dm2_v1_dir_from_5x5_pos                                  */
/* ================================================================ */
static void test_dir_from_5x5_pos(void)
{
    assert(dm2_v1_dir_from_5x5_pos(0x06) == 0);   /* north */
    assert(dm2_v1_dir_from_5x5_pos(0x08) == 1);   /* east */
    assert(dm2_v1_dir_from_5x5_pos(0x12) == 2);   /* south */
    assert(dm2_v1_dir_from_5x5_pos(0x10) == 3);   /* west */
    assert(dm2_v1_dir_from_5x5_pos(0x0c) == 4);   /* center */
    assert(dm2_v1_dir_from_5x5_pos(0x00) == -1);  /* invalid */
    assert(dm2_v1_dir_from_5x5_pos(0xFF) == -1);  /* invalid */

    printf("  PASS: test_dir_from_5x5_pos\n");
}

/* ================================================================ */
/* Test 5: dm2_v1_query_creature_blit_recti with identity rotation  */
/* ================================================================ */
static void test_creature_blit_recti(void)
{
    /* n=0, rotate=0, wb=12 => 12 + 0 + 5000 = 5012 */
    assert(dm2_v1_query_creature_blit_recti(0, 0, 12) == 5012);

    /* n=1, rotate=0, wb=6 => 6 + 25 + 5000 = 5031 */
    assert(dm2_v1_query_creature_blit_recti(1, 0, 6) == 5031);

    /* n=3, rotate=0, wb=0 => 0 + 75 + 5000 = 5075 */
    assert(dm2_v1_query_creature_blit_recti(3, 0, 0) == 5075);

    /* SKProject util.cpp rotates a 5x5 position before adding the
     * depth row. Anchor 7 rotates to 11, 17 and 13 clockwise. */
    assert(dm2_v1_query_creature_blit_recti(0, 1, 7) == 5011);
    assert(dm2_v1_query_creature_blit_recti(0, 2, 7) == 5017);
    assert(dm2_v1_query_creature_blit_recti(0, 3, 7) == 5013);

    printf("  PASS: test_creature_blit_recti\n");
}

/* ================================================================ */
/* Test 6: dm2_v1_query_door_damage_resist                          */
/* ================================================================ */
static void test_door_damage_resist(void)
{
    DM2_V1_QueryDbCallbacks cb = null_callbacks();
    cb.query_gdat_entry_data_index = mock_query_gdat_entry_data_index;

    /* Mock returns 42 for query (14, type, 11, 15) */
    mock_gdat_return = 42;
    int32_t result = dm2_v1_query_door_damage_resist(3, &cb, NULL);
    assert(result == 42);
    assert(mock_gdat_last_a == 14);
    assert(mock_gdat_last_c == 11);
    assert(mock_gdat_last_d == 15);

    /* NULL callbacks => safe default 0 */
    result = dm2_v1_query_door_damage_resist(3, NULL, NULL);
    assert(result == 0);

    printf("  PASS: test_door_damage_resist\n");
}

/* ================================================================ */
/* Test 7: dm2_v1_is_wall_ornate_alcove                             */
/* ================================================================ */
static void test_is_wall_ornate_alcove(void)
{
    DM2_V1_QueryDbCallbacks cb = null_callbacks();
    cb.query_gdat_entry_data_index = mock_query_gdat_entry_data_index;

    /* ornament == 0xff (-1 as uint8_t) => guard returns 0 */
    int32_t result = dm2_v1_is_wall_ornate_alcove(0xff, &cb, NULL);
    assert(result == 0);

    /* ornament=5, mock returns 3 */
    mock_gdat_return = 3;
    result = dm2_v1_is_wall_ornate_alcove(5, &cb, NULL);
    assert(result == 3);

    /* NULL callbacks => safe default 0 */
    result = dm2_v1_is_wall_ornate_alcove(5, NULL, NULL);
    assert(result == 0);

    printf("  PASS: test_is_wall_ornate_alcove\n");
}

/* ================================================================ */
/* Test 8: dm2_v1_is_miscitem_currency                              */
/* ================================================================ */
static void test_is_miscitem_currency(void)
{
    DM2_V1_QueryDbCallbacks cb = null_callbacks();
    cb.query_cls1_from_record = mock_query_cls1_from_record;
    cb.query_gdat_dbspec_word_value = mock_query_gdat_dbspec_word_value;

    /* cls != 0x0a => 0 */
    mock_cls1_return = 0x05;
    int32_t result = dm2_v1_is_miscitem_currency(100, &cb, NULL);
    assert(result == 0);

    /* cls == 0x0a, dbspec returns 0x4000 => 1 (currency bit set) */
    mock_cls1_return = 0x0a;
    mock_dbspec_return = 0x4000;
    result = dm2_v1_is_miscitem_currency(100, &cb, NULL);
    assert(result == 1);

    /* cls == 0x0a, dbspec returns 0x0000 => 0 (no currency bit) */
    mock_cls1_return = 0x0a;
    mock_dbspec_return = 0x0000;
    result = dm2_v1_is_miscitem_currency(100, &cb, NULL);
    assert(result == 0);

    /* NULL callbacks => safe default 0 */
    result = dm2_v1_is_miscitem_currency(100, NULL, NULL);
    assert(result == 0);

    printf("  PASS: test_is_miscitem_currency\n");
}

/* ================================================================ */
/* Test 9: dm2_v1_query_door_strength                               */
/* ================================================================ */
static void test_door_strength(void)
{
    DM2_V1_QueryDbCallbacks cb = null_callbacks();
    cb.query_gdat_entry_data_index = mock_query_gdat_entry_data_index;

    /* Mock returns strength=5 for (14,type,11,17) => returns 5 */
    mock_gdat_return = 5;
    int32_t result = dm2_v1_query_door_strength(2, &cb, NULL);
    assert(result == 5);

    /* NULL callbacks => safe default 0 */
    result = dm2_v1_query_door_strength(2, NULL, NULL);
    assert(result == 0);

    printf("  PASS: test_door_strength\n");
}

/* ================================================================ */
/* Test 10: dm2_v1_get_creature_weight                              */
/* ================================================================ */
static void test_get_creature_weight(void)
{
    DM2_V1_QueryDbCallbacks cb = null_callbacks();
    cb.query_creature_ai_spec_from_type = mock_query_creature_ai_spec_from_type;

    /* Create a 0x20-byte buffer with byte at offset 0x1d = 100 */
    uint8_t ai_spec[0x20];
    memset(ai_spec, 0, sizeof(ai_spec));
    ai_spec[0x1d] = 100;
    mock_ai_spec_ptr = ai_spec;

    int32_t result = dm2_v1_get_creature_weight(7, &cb, NULL);
    assert(result == 100);

    /* NULL ai_spec => safe default */
    mock_ai_spec_ptr = NULL;
    result = dm2_v1_get_creature_weight(7, &cb, NULL);
    assert(result == 0);

    /* NULL callbacks => safe default 0 */
    result = dm2_v1_get_creature_weight(7, NULL, NULL);
    assert(result == 0);

    printf("  PASS: test_get_creature_weight\n");
}

/* AI specifications are packed little-endian DOS bytes.  These reads used
 * to depend on host endianness and alignment, which breaks the real G1 data
 * on non-x86 hosts. */
static void test_creature_ai_spec_little_endian_words(void)
{
    DM2_V1_QueryDbCallbacks cb = null_callbacks();
    uint8_t ai_spec[0x22];

    cb.query_creature_ai_spec_from_type = mock_query_creature_ai_spec_from_type;
    memset(ai_spec, 0, sizeof(ai_spec));
    ai_spec[0x04] = 0x34; ai_spec[0x05] = 0x12;
    ai_spec[0x14] = 0xfe; ai_spec[0x15] = 0xff;
    ai_spec[0x18] = 0x78; ai_spec[0x19] = 0x56;
    ai_spec[0x1e] = 0x80; ai_spec[0x1f] = 0xff;
    ai_spec[0x20] = 0x01; ai_spec[0x21] = 0x80;
    mock_ai_spec_ptr = ai_spec;

    assert(dm2_v1_query_creature_hp(7, &cb, NULL) == 0x1234);
    assert(dm2_v1_query_creature_experience(7, &cb, NULL) == -2);
    assert(dm2_v1_query_creature_items_mask(7, &cb, NULL) == 0x5678);
    assert(dm2_v1_query_0cee_2df4(7, &cb, NULL) == -128);
    assert(dm2_v1_query_0cee_2e09(7, &cb, NULL) == -32767);

    printf("  PASS: test_creature_ai_spec_little_endian_words\n");
}

/* ================================================================ */
/* Test 11: dm2_v1_query_gdat_text -- original text callback route  */
/* ================================================================ */
static void test_query_gdat_text(void)
{
    DM2_V1_QueryDbCallbacks cb = null_callbacks();
    char text[16];

    cb.query_gdat_text = mock_query_gdat_text;
    mock_text_queries = 0;
    memset(text, 0x5a, sizeof(text));

    assert(dm2_v1_query_gdat_text(0x07, 0x00, 0x00, text,
                                  (int32_t)sizeof(text), &cb, NULL) == 1);
    assert(mock_text_queries == 1);
    assert(mock_text_a == 0x07 && mock_text_b == 0x00 && mock_text_c == 0x00);
    assert(strcmp(text, "FIGHTER") == 0);

    /* GDAT keys are bytes in the source ABI; out-of-range values must not
     * wrap to an unrelated original entry. */
    mock_text_queries = 0;
    strcpy(text, "stale");
    assert(dm2_v1_query_gdat_text(0x100, 0, 0, text,
                                  (int32_t)sizeof(text), &cb, NULL) == 0);
    assert(mock_text_queries == 0);
    assert(text[0] == '\0');

    strcpy(text, "stale");
    assert(dm2_v1_query_gdat_text(7, 0, 0, text, 0, &cb, NULL) == 0);
    assert(strcmp(text, "stale") == 0);

    printf("  PASS: test_query_gdat_text\n");
}

/* ================================================================ */
/* Test 12: source-shaped actuator type query                       */
/* ================================================================ */
static void test_query_actuator_type_from_record(void)
{
    DM2_V1_QueryDbCallbacks cb = null_callbacks();

    cb.query_cls1_from_record = mock_query_cls1_from_record;
    cb.get_address_of_record = mock_get_address_of_record;
    memset(mock_actuator_record, 0, sizeof(mock_actuator_record));
    mock_actuator_record[2] = 0x3f; /* shop-panel type */
    mock_actuator_record[3] = 0x80; /* high bits are actuator data */
    mock_cls1_return = 3;          /* dbActuator */
    assert(dm2_v1_query_actuator_type_from_record(0x1234, &cb, NULL) == 0x3f);

    /* Non-actuator records and source sentinel ObjectIDs are not actuators. */
    mock_cls1_return = 2;
    assert(dm2_v1_query_actuator_type_from_record(0x1234, &cb, NULL) == 0);
    mock_cls1_return = 3;
    assert(dm2_v1_query_actuator_type_from_record(0xfffe, &cb, NULL) == 0);
    assert(dm2_v1_query_actuator_type_from_record(0xffff, &cb, NULL) == 0);
    assert(dm2_v1_query_actuator_type_from_record(0x10000, &cb, NULL) == 0);
    assert(dm2_v1_query_actuator_type_from_record(0x1234, NULL, NULL) == 0);

    printf("  PASS: test_query_actuator_type_from_record\n");
}

static void test_source_gdat_item_word_fields(void)
{
    DM2_V1_QueryDbCallbacks cb = null_callbacks();
    cb.query_gdat_dbspec_word_value = mock_query_gdat_dbspec_word_value;
    mock_dbspec_return = 0x2468;

    assert(dm2_v1_query_gdat_potion_spell_type_from_record(0x12345, &cb, NULL) ==
           mock_dbspec_return);
    assert(mock_dbspec_last_record == 0x2345 && mock_dbspec_last_index == 0x4d);

    assert(dm2_v1_query_gdat_potion_behaviour_from_record(0x12345, &cb, NULL) ==
           mock_dbspec_return);
    assert(mock_dbspec_last_record == 0x2345 && mock_dbspec_last_index == 0x05);

    assert(dm2_v1_query_gdat_water_value_from_record(0x12345, &cb, NULL) ==
           mock_dbspec_return);
    assert(mock_dbspec_last_record == 0x2345 && mock_dbspec_last_index == 0x43);

    assert(dm2_v1_query_gdat_potion_spell_type_from_record(0x12345, NULL, NULL) == 0);
    assert(dm2_v1_query_gdat_potion_behaviour_from_record(0x12345, NULL, NULL) == 0);
    assert(dm2_v1_query_gdat_water_value_from_record(0x12345, NULL, NULL) == 0);
    printf("  PASS: test_source_gdat_item_word_fields\n");
}

static void test_player_load_queries(void)
{
    DM2_V1_QueryDbCallbacks cb = null_callbacks();
    cb.get_hero_max_load = mock_get_hero_max_load;
    cb.get_player_weight = mock_get_player_weight;

    mock_hero_max_load = 83;
    mock_player_weight = 97;
    assert(dm2_v1_query_player_max_load(2, &cb, NULL) == 83);
    assert(dm2_v1_query_player_load(2, &cb, NULL) == 97);
    assert(dm2_v1_query_player_max_load(2, NULL, NULL) == 0);
    assert(dm2_v1_query_player_load(2, NULL, NULL) == 0);

    printf("  PASS: test_player_load_queries\n");
}

/* ================================================================ */
/* Main                                                              */
/* ================================================================ */
static void test_scroll_text_format(void)
{
    char output[64];
    const char compact[] = {'A', 1, 0x26, 'B', 0};
    assert(dm2_v1_scroll_text_format("A.Z005B.Z029C", output, sizeof(output), 1));
    assert(strcmp(output, "ABC") == 0);
    assert(dm2_v1_scroll_text_format(compact, output, sizeof(output), 1));
    assert(strcmp(output, "AB") == 0);
    assert(dm2_v1_scroll_text_format(".Z003/.Z004/.Z008/.Z009/.Z020/.Z026",
                                      output, sizeof(output), 1));
    assert(strcmp(output, "C:/C:/C:/C:/C:DATA\\/C:DATA\\") == 0);
    for (unsigned code = 0; code <= 28; ++code) {
        char token[8];
        int bound = code == 3 || code == 4 || code == 5 || code == 6 ||
                    code == 8 || code == 9 || code == 16 || code == 18 ||
                    code == 19 || code == 20 || code == 21 || code == 26;
        snprintf(token, sizeof(token), ".Z%03u", code);
        assert(dm2_v1_scroll_text_format(token, output, sizeof(output), 1)
               == bound);
    }
    assert(!dm2_v1_scroll_text_format(".Z003", output, sizeof(output), 0));
    assert(!dm2_v1_scroll_text_format("A.Z007B", output, sizeof(output), 1));
    assert(!dm2_v1_scroll_text_format("A.Z05", output, sizeof(output), 1));
    assert(!dm2_v1_scroll_text_format(".Z020", output, 3, 1));
}

static void test_item_weight_text_format(void)
{
    char output[64];
    /* GDAT 7/0/0x1f uses compact variables 10 and 11. */
    const char original[] = {'\1', 0x2a, '.', '\1', 0x2b, ' ', 'K', 'G', '.', 0};
    assert(dm2_v1_item_weight_text_format(original, 237, output, sizeof(output)));
    assert(strcmp(output, "23.7 KG.") == 0);
    assert(dm2_v1_item_weight_text_format(".Z010/.Z011 KG", 0, output,
                                          sizeof(output)));
    assert(strcmp(output, "0/0 KG") == 0);
    assert(!dm2_v1_item_weight_text_format(".Z012", 237, output, sizeof(output)));
    assert(!dm2_v1_item_weight_text_format(".Z010", -1, output, sizeof(output)));
    assert(!dm2_v1_item_weight_text_format(".Z010", 237, output, 2));
}

static void test_scroll_text_selectors(void)
{
    DM2_V1_ScrollTextSelector selector;
    /* Direct scroll messages take precedence over a DB2 reference. */
    assert(dm2_v1_scroll_text_select(0xffffu, 0xffffu, 0, &selector));
    assert(selector.gdat && selector.index == 63u);
    assert(dm2_v1_scroll_text_select(0x0400u, 0, 0, &selector));
    assert(selector.gdat && selector.index == 1u);
    /* A zero direct selector requires the referenced text record. */
    assert(!dm2_v1_scroll_text_select(0x03ffu, 0, 0, &selector));
    assert(dm2_v1_scroll_text_select(0x03ffu, 0xfff9u, 1, &selector));
    assert(!selector.gdat && selector.index == 8191u);
    assert(dm2_v1_scroll_text_select(0, 0, 1, &selector));
    assert(!selector.gdat && selector.index == 0u);
    /* Mode 1, extension 14, eight-bit GDAT index, visibility clear. */
    assert(dm2_v1_scroll_text_select(0, (14u << 11) | (255u << 3) | 2u,
                                     1, &selector));
    assert(selector.gdat && selector.index == 255u);
    assert(!dm2_v1_scroll_text_select(0, (13u << 11) | 2u, 1, &selector));
    assert(!dm2_v1_scroll_text_select(0, 4u, 1, &selector));
    assert(!dm2_v1_scroll_text_select(0, 6u, 1, &selector));
}

int main(void)
{
    test_scroll_text_format();
    test_item_weight_text_format();
    test_scroll_text_selectors();
    test_query_098d_000f();
    test_is_cls1_critical_for_load();
    test_is_tile_blocked();
    test_query_tile_encoding();
    test_dir_from_5x5_pos();
    test_creature_blit_recti();
    test_door_damage_resist();
    test_is_wall_ornate_alcove();
    test_is_miscitem_currency();
    test_door_strength();
    test_get_creature_weight();
    test_creature_ai_spec_little_endian_words();
    test_query_gdat_text();
    test_query_actuator_type_from_record();
    test_source_gdat_item_word_fields();
    test_player_load_queries();

    printf("All dm2_v1_querydb tests passed.\n");
    return 0;
}

/*
 * test_theron_v1_save_load.c — Theron V1 Phase 7: Save/Load Tests
 *
 * Tests:
 *   - Slot path construction
 *   - Save to slot / load from slot round-trip
 *   - Slot enumeration
 *   - Slot deletion
 *   - Save slot verification
 *   - Default root path
 *
 * Phase 7 source-lock (2026-05-27)
 * Run: cd build_test_phase7 && ./test_theron_v1_save_load
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <sys/types.h>
#include <sys/stat.h>
#ifdef __linux__
#include <unistd.h>
#endif
#ifdef _WIN32
#include <direct.h>
#endif
#include "theron_v1_save_load.h"
#include "theron_v1_dungeon_progression.h"

/* ── Temp dir for tests ─────────────────────────────────────────── */

static char g_test_dir[256];
static char g_import_dir[256];

static int test_mkdir(const char *path) {
#ifdef _WIN32
    return _mkdir(path);
#else
    return mkdir(path, 0755);
#endif
}

static void test_dir_remove(void) {
    char cmd[512];
#ifdef _WIN32
    snprintf(cmd, sizeof(cmd), "rmdir /S /Q \"%s\" >NUL 2>NUL", g_test_dir);
    system(cmd);
    snprintf(cmd, sizeof(cmd), "rmdir /S /Q \"%s\" >NUL 2>NUL", g_import_dir);
#else
    snprintf(cmd, sizeof(cmd), "rm -rf \"%s\"", g_test_dir);
    system(cmd);
    snprintf(cmd, sizeof(cmd), "rm -rf \"%s\"", g_import_dir);
#endif
    system(cmd);
}

static void test_dir_setup(void) {
#ifdef _WIN32
    const char *tmp = getenv("TEMP");
#else
    const char *tmp = getenv("TMPDIR");
#endif
    snprintf(g_test_dir, sizeof(g_test_dir), "%s/test_theron_save",
             tmp ? tmp : ".");
    snprintf(g_import_dir, sizeof(g_import_dir), "%s/test_theron_save_import",
             tmp ? tmp : ".");
    /* Remove any old test dir */
    test_dir_remove();
    test_mkdir(g_test_dir);
    test_mkdir(g_import_dir);
}

static void test_dir_teardown(void) {
    test_dir_remove();
}

/* ── Test helpers ─────────────────────────────────────────────────── */

static int g_tests_run = 0;
static int g_tests_passed = 0;

#define TEST(name) do { \
    printf("  %-55s ", name); \
    fflush(stdout); \
    g_tests_run++; \
} while (0)

#define PASS() do { \
    printf("PASS\n"); \
    g_tests_passed++; \
} while (0)

#define FAIL(msg) do { \
    printf("FAIL: %s\n", msg); \
} while (0)

#define ASSERT(cond, msg) do { \
    if (!(cond)) { FAIL(msg); return 0; } \
} while (0)

/* ── Test: slot path construction ────────────────────────────────── */

static int test_slot_path(void) {
    TEST("Slot path — format saves/theron/slotN.tqsv");

    char path[256];
    theron_v1_save_slot_path(g_test_dir, 0, path, sizeof(path));
    ASSERT(strstr(path, "slot0.tqsv") != NULL, "slot 0 path wrong");

    theron_v1_save_slot_path(g_test_dir, 7, path, sizeof(path));
    ASSERT(strstr(path, "slot7.tqsv") != NULL, "slot 7 path wrong");

    /* Invalid slot → empty path */
    path[0] = '\0';
    theron_v1_save_slot_path(g_test_dir, -1, path, sizeof(path));
    ASSERT(path[0] == '\0', "negative slot should give empty path");
    theron_v1_save_slot_path(g_test_dir, 8, path, sizeof(path));
    ASSERT(path[0] == '\0', "slot 8 should give empty path");

    PASS();
    return 1;
}

/* ── Test: default root ───────────────────────────────────────────── */

static int test_default_root(void) {
    TEST("Default root — contains .firestaff/saves/theron");

    char buf[256];
    theron_v1_save_default_root(buf, sizeof(buf));
    ASSERT(strstr(buf, ".firestaff") != NULL, "default root missing .firestaff");
    ASSERT(strstr(buf, "theron") != NULL, "default root missing theron");

    PASS();
    return 1;
}

/* ── Test: save / load round-trip ─────────────────────────────────── */

static int test_save_load_roundtrip(void) {
    TEST("Save/load round-trip — champion + progression");

    /* Build a dummy champion block (4 × 128 bytes) */
    uint8_t champ_data[THERON_SAVE_CHAMPION_COUNT * THERON_SAVE_CHAMPION_BLOCK_SIZE];
    memset(champ_data, 0, sizeof(champ_data));
    champ_data[0] = 0x42; champ_data[128] = 0x43; champ_data[256] = 0x44;

    /* Build a dummy dungeon progression */
    Theron_DungeonProgression prog;
    theron_v1_dungeon_progression_init(&prog);
    prog.quest_items_collected = 0x0F; /* items 0-3 collected */
    prog.current_dungeon = THERON_DUNGEON_4_SARMON;
    prog.dungeon_states[0] = THERON_DUNGEON_STATE_COMPLETE;
    prog.dungeon_states[1] = THERON_DUNGEON_STATE_COMPLETE;
    prog.dungeon_states[2] = THERON_DUNGEON_STATE_COMPLETE;
    prog.dungeon_states[3] = THERON_DUNGEON_STATE_AVAILABLE;

    /* Save to slot 3 */
    int r = theron_v1_save_to_slot(g_test_dir, 3, champ_data,
                                    sizeof(champ_data), &prog, "Test dungeon 4");
    ASSERT(r == 0, "save to slot failed");

    /* Load into fresh buffers */
    uint8_t champ_read[sizeof(champ_data)];
    memset(champ_read, 0, sizeof(champ_read));
    Theron_DungeonProgression prog_read;
    memset(&prog_read, 0, sizeof(prog_read));
    Theron_SaveSlot slot_info;
    memset(&slot_info, 0, sizeof(slot_info));

    r = theron_v1_save_load_from_slot(g_test_dir, 3,
                                       champ_read, sizeof(champ_read),
                                       &prog_read, sizeof(prog_read),
                                       &slot_info);
    ASSERT(r == 0, "load from slot failed");
    ASSERT(slot_info.valid == 1, "loaded slot not valid");
    ASSERT(slot_info.quest_items == 0x0F, "quest_items mismatch");
    ASSERT(slot_info.current_dungeon == THERON_DUNGEON_4_SARMON,
           "current_dungeon mismatch");

    /* Verify champion data survived */
    ASSERT(champ_read[0] == 0x42, "champion data[0] mismatch");
    ASSERT(champ_read[128] == 0x43, "champion data[128] mismatch");
    ASSERT(champ_read[256] == 0x44, "champion data[256] mismatch");

    /* Verify progression */
    ASSERT(prog_read.quest_items_collected == 0x0F, "restored quest_items mismatch");
    ASSERT(prog_read.current_dungeon == THERON_DUNGEON_4_SARMON,
           "restored current_dungeon mismatch");

    PASS();
    return 1;
}

/* ── Test: slot enumeration ───────────────────────────────────────── */

static int test_slot_enumeration(void) {
    TEST("Slot enumeration — 8 slots, slot 5 populated");

    /* Save to slot 5 */
    uint8_t champ_data[THERON_SAVE_CHAMPION_COUNT * THERON_SAVE_CHAMPION_BLOCK_SIZE];
    memset(champ_data, 0, sizeof(champ_data));
    champ_data[0] = 0x99;

    Theron_DungeonProgression prog;
    theron_v1_dungeon_progression_init(&prog);
    prog.quest_items_collected = 0x03;
    prog.current_dungeon = THERON_DUNGEON_2_DRATOR;

    int r = theron_v1_save_to_slot(g_test_dir, 5, champ_data,
                                    sizeof(champ_data), &prog, "After dungeon 2");
    ASSERT(r == 0, "save to slot 5 failed");

    /* Enumerate slots */
    Theron_SaveSlot slots[THERON_SAVE_SLOT_COUNT];
    memset(slots, 0, sizeof(slots));
    int count = theron_v1_save_enum_slots(g_test_dir, slots, THERON_SAVE_SLOT_COUNT);
    ASSERT(count > 0, "no slots enumerated");

    /* Find slot 5 in the enumeration */
    Theron_SaveSlot *slot5 = NULL;
    for (int i = 0; i < count; i++) {
        if (slots[i].slot_index == 5) {
            slot5 = &slots[i];
            break;
        }
    }
    ASSERT(slot5 != NULL, "slot 5 not found in enumeration");
    ASSERT(slot5->valid == 1, "slot 5 not valid");
    ASSERT(slot5->quest_items == 0x03, "slot 5 quest_items wrong");
    ASSERT(slot5->current_dungeon == THERON_DUNGEON_2_DRATOR,
           "slot 5 current_dungeon wrong");

    PASS();
    return 1;
}

/* ── Test: slot deletion ───────────────────────────────────────────── */

static int test_slot_deletion(void) {
    TEST("Slot deletion — slot removed, enum updated");

    uint8_t champ_data[THERON_SAVE_CHAMPION_COUNT * THERON_SAVE_CHAMPION_BLOCK_SIZE];
    memset(champ_data, 0, sizeof(champ_data));

    Theron_DungeonProgression prog;
    theron_v1_dungeon_progression_init(&prog);

    int r = theron_v1_save_to_slot(g_test_dir, 2, champ_data,
                                    sizeof(champ_data), &prog, "To delete");
    ASSERT(r == 0, "save to slot 2 failed");

    /* Verify slot 2 is occupied */
    Theron_SaveSlot slots[THERON_SAVE_SLOT_COUNT];
    int count_before = theron_v1_save_enum_slots(g_test_dir, slots, THERON_SAVE_SLOT_COUNT);
    ASSERT(count_before >= 1, "no slots before delete");

    /* Delete slot 2 */
    r = theron_v1_save_delete_slot(g_test_dir, 2);
    ASSERT(r == 0, "delete failed");

    /* Verify slot 2 is gone */
    r = theron_v1_save_verify_slot(g_test_dir, 2);
    ASSERT(r == 0, "deleted slot still verifies");

    PASS();
    return 1;
}

/* ── Test: progression marker round-trip ────────────────────────── */

static int test_progression_marker_roundtrip(void) {
    TEST("Progression marker — chapter checkpoint fields");

    Theron_DungeonProgression prog;
    theron_v1_dungeon_progression_init(&prog);

    uint8_t champ_data[THERON_SAVE_CHAMPION_COUNT * THERON_SAVE_CHAMPION_BLOCK_SIZE];
    memset(champ_data, 0, sizeof(champ_data));
    champ_data[1] = 0xAA;
    champ_data[33] = 0x55;

    prog.current_dungeon = THERON_DUNGEON_5_SHADO;
    prog.current_level = 2;
    prog.dungeon_states[THERON_DUNGEON_1_AKUTUBA - 1] = THERON_DUNGEON_STATE_COMPLETE;
    prog.dungeon_states[THERON_DUNGEON_2_DRATOR - 1] = THERON_DUNGEON_STATE_COMPLETE;
    prog.dungeon_states[THERON_DUNGEON_3_FORMIC - 1] = THERON_DUNGEON_STATE_COMPLETE;
    prog.dungeon_states[THERON_DUNGEON_4_SARMON - 1] = THERON_DUNGEON_STATE_COMPLETE;
    prog.dungeon_states[THERON_DUNGEON_5_SHADO - 1] = THERON_DUNGEON_STATE_AVAILABLE;
    prog.quest_items_collected = (THERON_QUEST_ITEM_1_SHIELD_DEFIANT |
                                 THERON_QUEST_ITEM_2_TAZA_BOOTS |
                                 THERON_QUEST_ITEM_4_SOULCAGE |
                                 THERON_QUEST_ITEM_5_TAZA_ARMOUR);
    prog.quest_items_in_current_dungeon = 2;
    prog.item_reset_mode = THERON_ITEM_RESET_MODE_PARTY;
    prog.item_reset_applied = 1;
    prog.dungeon_playtime_seconds = 0x12345678u;
    for (int i = 0; i < THERON_DUNGEON_COUNT; i++) {
        prog.dungeon_seeds[i] = (uint32_t)(0x11110000u + i);
    }

    int r = theron_v1_save_to_slot(g_test_dir, 6, champ_data,
                                   sizeof(champ_data), &prog,
                                   "After Chapter 4 checkpoint");
    ASSERT(r == 0, "save to slot 6 failed");

    uint8_t champ_read[sizeof(champ_data)];
    memset(champ_read, 0, sizeof(champ_read));
    Theron_DungeonProgression prog_read;
    memset(&prog_read, 0, sizeof(prog_read));
    Theron_SaveSlot slot_info;
    memset(&slot_info, 0, sizeof(slot_info));

    r = theron_v1_save_load_from_slot(g_test_dir, 6,
                                      champ_read, sizeof(champ_read),
                                      &prog_read, sizeof(prog_read),
                                      &slot_info);
    ASSERT(r == 0, "load from slot 6 failed");

    ASSERT(slot_info.current_dungeon == THERON_DUNGEON_5_SHADO,
           "slot info current_dungeon mismatch");
    ASSERT(slot_info.dungeon_state == THERON_DUNGEON_STATE_AVAILABLE,
           "slot info dungeon_state mismatch");
    ASSERT(slot_info.quest_items == prog.quest_items_collected,
           "slot info quest marker mismatch");
    ASSERT(strcmp(slot_info.label, "After Chapter 4 checkpoint") == 0,
           "slot label mismatch");

    ASSERT(memcmp(champ_read, champ_data, sizeof(champ_data)) == 0,
           "champion data changed during round-trip");
    ASSERT(prog_read.current_dungeon == prog.current_dungeon,
           "progression current_dungeon mismatch");
    ASSERT(prog_read.current_level == prog.current_level,
           "progression current_level mismatch");
    ASSERT(prog_read.quest_items_collected == prog.quest_items_collected,
           "progression quest_items mismatch");
    ASSERT(prog_read.quest_items_in_current_dungeon ==
           prog.quest_items_in_current_dungeon,
           "progression per-dungeon marker mismatch");
    ASSERT(prog_read.item_reset_mode == prog.item_reset_mode,
           "progression item_reset_mode mismatch");
    ASSERT(prog_read.item_reset_applied == prog.item_reset_applied,
           "progression item_reset_applied mismatch");
    ASSERT(prog_read.quest_complete == prog.quest_complete,
           "progression quest_complete mismatch");
    ASSERT(prog_read.dungeon_playtime_seconds == prog.dungeon_playtime_seconds,
           "progression playtime mismatch");
    for (int i = 0; i < THERON_DUNGEON_COUNT; i++) {
        ASSERT(prog_read.dungeon_seeds[i] == prog.dungeon_seeds[i],
               "progression dungeon_seeds mismatch");
        ASSERT(prog_read.dungeon_states[i] == prog.dungeon_states[i],
               "progression dungeon_states mismatch");
    }

    PASS();
    return 1;
}

/* ── Test: slot verification ──────────────────────────────────────── */

static int test_slot_verification(void) {
    TEST("Slot verification — valid and invalid slots");

    uint8_t champ_data[THERON_SAVE_CHAMPION_COUNT * THERON_SAVE_CHAMPION_BLOCK_SIZE];
    memset(champ_data, 0, sizeof(champ_data));
    Theron_DungeonProgression prog;
    theron_v1_dungeon_progression_init(&prog);

    /* Valid slot */
    int r = theron_v1_save_to_slot(g_test_dir, 1, champ_data,
                                    sizeof(champ_data), &prog, "Verify me");
    ASSERT(r == 0, "save failed");
    r = theron_v1_save_verify_slot(g_test_dir, 1);
    ASSERT(r == 1, "valid slot fails verification");

    /* Empty slot */
    r = theron_v1_save_verify_slot(g_test_dir, 7);
    ASSERT(r == 0, "empty slot should not verify");

    /* Invalid slot index */
    r = theron_v1_save_verify_slot(g_test_dir, -1);
    ASSERT(r == 0, "negative slot should not verify");
    r = theron_v1_save_verify_slot(g_test_dir, 99);
    ASSERT(r == 0, "large slot should not verify");

    PASS();
    return 1;
}

/* ── Test: multi-slot isolation ───────────────────────────────────── */

static int test_multi_slot_isolation(void) {
    TEST("Multi-slot isolation — 4 slots, independent data");

    Theron_DungeonProgression prog;
    for (int slot = 0; slot < 4; slot++) {
        theron_v1_dungeon_progression_init(&prog);
        prog.quest_items_collected = (uint8_t)(1 << slot);
        prog.current_dungeon = (Theron_DungeonID)(slot + 1);

        uint8_t champ_data[THERON_SAVE_CHAMPION_COUNT * THERON_SAVE_CHAMPION_BLOCK_SIZE];
        memset(champ_data, 0, sizeof(champ_data));
        champ_data[0] = (uint8_t)(0x10 + slot);

        int r = theron_v1_save_to_slot(g_test_dir, slot,
                                       champ_data, sizeof(champ_data), &prog, "Test");
        ASSERT(r == 0, "save failed");
    }

    /* Load each slot and verify independence */
    for (int slot = 0; slot < 4; slot++) {
        uint8_t champ_read[THERON_SAVE_CHAMPION_COUNT * THERON_SAVE_CHAMPION_BLOCK_SIZE];
        memset(champ_read, 0, sizeof(champ_read));
        Theron_DungeonProgression prog_read;
        memset(&prog_read, 0, sizeof(prog_read));
        Theron_SaveSlot slot_info;
        memset(&slot_info, 0, sizeof(slot_info));

        int r = theron_v1_save_load_from_slot(g_test_dir, slot,
                                               champ_read, sizeof(champ_read),
                                               &prog_read, sizeof(prog_read),
                                               &slot_info);
        ASSERT(r == 0, "load failed");
        ASSERT(slot_info.quest_items == (1 << slot), "quest_items mismatch");
        ASSERT(prog_read.current_dungeon == (Theron_DungeonID)(slot + 1),
               "current_dungeon mismatch");
        ASSERT(champ_read[0] == (uint8_t)(0x10 + slot), "champion data mismatch");
    }

    PASS();
    return 1;
}

/* ── Test: cross-root slot export/import ─────────────────────────── */

static int test_cross_slot_export_import(void) {
    TEST("Cross-slot export/import — valid save image copied");

    uint8_t champ_data[THERON_SAVE_CHAMPION_COUNT * THERON_SAVE_CHAMPION_BLOCK_SIZE];
    memset(champ_data, 0, sizeof(champ_data));
    for (size_t i = 0; i < sizeof(champ_data); ++i) {
        champ_data[i] = (uint8_t)((i * 17U + 3U) & 0xFFU);
    }

    Theron_DungeonProgression prog;
    theron_v1_dungeon_progression_init(&prog);
    prog.current_dungeon = THERON_DUNGEON_6_THIEF;
    prog.current_level = 3;
    prog.quest_items_collected = (THERON_QUEST_ITEM_1_SHIELD_DEFIANT |
                                  THERON_QUEST_ITEM_2_TAZA_BOOTS |
                                  THERON_QUEST_ITEM_3_TAZA_POLEYN |
                                  THERON_QUEST_ITEM_4_SOULCAGE |
                                  THERON_QUEST_ITEM_5_TAZA_ARMOUR);
    prog.dungeon_states[THERON_DUNGEON_6_THIEF - 1] =
        THERON_DUNGEON_STATE_AVAILABLE;
    prog.dungeon_playtime_seconds = 0x01020304u;
    for (int i = 0; i < THERON_DUNGEON_COUNT; ++i) {
        prog.dungeon_seeds[i] = (uint32_t)(0xCAFE0000u + (unsigned)i);
    }

    int r = theron_v1_save_to_slot(g_test_dir, 1, champ_data,
                                   sizeof(champ_data), &prog,
                                   "Export source slot");
    ASSERT(r == 0, "source save failed");

    char export_path[512];
    snprintf(export_path, sizeof(export_path), "%s/exported_slot.tqsv", g_test_dir);
    r = theron_v1_save_export_slot(g_test_dir, 1, export_path);
    ASSERT(r == 0, "export failed");

    Theron_SaveSlot imported_info;
    memset(&imported_info, 0, sizeof(imported_info));
    r = theron_v1_save_import_slot(g_import_dir, 4, export_path, &imported_info);
    ASSERT(r == 0, "import failed");
    ASSERT(imported_info.valid == 1, "imported slot info not valid");
    ASSERT(imported_info.slot_index == 4, "imported slot index mismatch");
    ASSERT(imported_info.current_dungeon == THERON_DUNGEON_6_THIEF,
           "imported metadata current_dungeon mismatch");

    uint8_t champ_read[sizeof(champ_data)];
    memset(champ_read, 0, sizeof(champ_read));
    Theron_DungeonProgression prog_read;
    memset(&prog_read, 0, sizeof(prog_read));
    Theron_SaveSlot load_info;
    memset(&load_info, 0, sizeof(load_info));

    r = theron_v1_save_load_from_slot(g_import_dir, 4,
                                      champ_read, sizeof(champ_read),
                                      &prog_read, sizeof(prog_read),
                                      &load_info);
    ASSERT(r == 0, "imported load failed");
    ASSERT(memcmp(champ_read, champ_data, sizeof(champ_data)) == 0,
           "imported champion bytes mismatch");
    ASSERT(prog_read.current_dungeon == prog.current_dungeon,
           "imported progression current_dungeon mismatch");
    ASSERT(prog_read.current_level == prog.current_level,
           "imported progression current_level mismatch");
    ASSERT(prog_read.quest_items_collected == prog.quest_items_collected,
           "imported progression quest_items mismatch");
    ASSERT(prog_read.dungeon_playtime_seconds == prog.dungeon_playtime_seconds,
           "imported progression playtime mismatch");

    Theron_SaveSlot slots[THERON_SAVE_SLOT_COUNT];
    memset(slots, 0, sizeof(slots));
    int count = theron_v1_save_enum_slots(g_import_dir, slots, THERON_SAVE_SLOT_COUNT);
    ASSERT(count == THERON_SAVE_SLOT_COUNT, "import root enumeration count mismatch");
    ASSERT(slots[4].valid == 1, "imported slot not enumerated valid");

    PASS();
    return 1;
}

/* ── Test: invalid export/import guards ──────────────────────────── */

static int test_export_import_rejects_invalid_images(void) {
    TEST("Cross-slot export/import — invalid images rejected");

    char export_path[512];
    snprintf(export_path, sizeof(export_path), "%s/missing_export.tqsv", g_test_dir);
    ASSERT(theron_v1_save_export_slot(g_test_dir, 7, export_path) == -1,
           "empty slot export should fail");
    ASSERT(theron_v1_save_import_slot(g_import_dir, -1, export_path, NULL) == -1,
           "negative import slot should fail");
    ASSERT(theron_v1_save_import_slot(g_import_dir, 0, export_path, NULL) == -1,
           "missing import file should fail");

    snprintf(export_path, sizeof(export_path), "%s/bad_import.tqsv", g_test_dir);
    FILE *fp = fopen(export_path, "wb");
    ASSERT(fp != NULL, "bad fixture open failed");
    fputs("not a Theron save", fp);
    fclose(fp);

    uint8_t champ_data[THERON_SAVE_CHAMPION_COUNT * THERON_SAVE_CHAMPION_BLOCK_SIZE];
    memset(champ_data, 0, sizeof(champ_data));
    Theron_DungeonProgression prog;
    theron_v1_dungeon_progression_init(&prog);
    ASSERT(theron_v1_save_to_slot(g_import_dir, 0, champ_data,
                                  sizeof(champ_data), &prog,
                                  "preexisting") == 0,
           "preexisting import-root slot failed");

    ASSERT(theron_v1_save_import_slot(g_import_dir, 0, export_path, NULL) == -1,
           "bad import image should fail");
    ASSERT(theron_v1_save_verify_slot(g_import_dir, 0) == 1,
           "failed import should preserve existing slot");

    PASS();
    return 1;
}

/* ── Test: source evidence ───────────────────────────────────────── */

static int test_source_evidence(void) {
    TEST("Source evidence string — non-empty");

    const char *ev = theron_v1_save_source_evidence();
    ASSERT(ev != NULL && strlen(ev) > 10, "source evidence too short");
    ASSERT(strstr(ev, "TQSV host/interchange format") != NULL,
           "source evidence must label the Firestaff host format");
    ASSERT(strstr(ev, "not original PC Engine Backup RAM") != NULL,
           "source evidence must distinguish retail Backup RAM");

    PASS();
    return 1;
}

#ifdef __linux__
static int test_save_close_failure(void) {
    char path[512];
    int result;
    TEST("Save reports buffered write failure on close");
    if (access("/dev/full", W_OK) != 0) {
        PASS();
        return 1;
    }
    theron_v1_save_slot_path(g_import_dir, 7, path, sizeof(path));
    remove(path);
    ASSERT(symlink("/dev/full", path) == 0, "cannot create full-device link");
    result = theron_v1_save_to_slot(g_import_dir, 7, NULL, 0, NULL, "close failure");
    unlink(path);
    ASSERT(result == -1, "save ignored close failure");
    PASS();
    return 1;
}
#endif

static int test_verify_truncated_slot(void) {
    char path[512];
    FILE *fp;
    TEST("Verification rejects truncated slot files");
    theron_v1_save_slot_path(g_import_dir, 7, path, sizeof(path));
    fp = fopen(path, "wb");
    ASSERT(fp != NULL, "cannot create truncated slot");
    fputc(0, fp);
    ASSERT(fclose(fp) == 0, "cannot close truncated slot");
    ASSERT(theron_v1_save_verify_slot(g_import_dir, 7) == 0,
           "truncated slot accepted");
    remove(path);
    PASS();
    return 1;
}

/* ── Main ─────────────────────────────────────────────────────────── */

int main(void) {
    printf("\n=== Theron V1 Phase 7 — Save/Load Tests ===\n\n");

    test_dir_setup();

    int (*tests[])(void) = {
        test_slot_path,
        test_default_root,
        test_save_load_roundtrip,
        test_progression_marker_roundtrip,
        test_slot_enumeration,
        test_slot_deletion,
        test_slot_verification,
        test_multi_slot_isolation,
        test_cross_slot_export_import,
        test_export_import_rejects_invalid_images,
#ifdef __linux__
        test_save_close_failure,
#endif
        test_verify_truncated_slot,
        test_source_evidence,
    };
    int n = (int)(sizeof(tests) / sizeof(tests[0]));

    for (int i = 0; i < n; i++) {
        if (!tests[i]()) {
            printf("*** TEST FAILED ***\n");
        }
    }

    test_dir_teardown();

    printf("\n=====================================================\n");
    printf("Results: %d/%d passed\n", g_tests_passed, g_tests_run);
    printf("=====================================================\n\n");

    return (g_tests_passed == g_tests_run) ? 0 : 1;
}

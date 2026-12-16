#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE 1
#endif
#define _POSIX_C_SOURCE 200809L

/* FM Towns F0435 user-save corpus boundary.
 *
 * This is deliberately opt-in: it consumes only user-supplied licensed F31
 * media and two external candidate saves. ReDMCSB LOADSAVE.C F0435 first
 * accepts the C5 header and five F7057 parts, then F0434 consumes the F7063
 * dungeon stream from the same file handle. A candidate whose party pose
 * cannot be represented by that authenticated dungeon must not reach M11.
 */
#include "csb_v1_boot.h"
#include "csb_v1_fmtowns_game.h"
#include "asset_status_m12.h"
#include "config_m12.h"
#include "menu_startup_m12.h"
#include "dm1_v1_event_timer_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <process.h>
#define mkdir(path, mode) _mkdir(path)
#define rmdir _rmdir
#define access _access
#define getpid _getpid
#ifndef F_OK
#define F_OK 0
#endif
static int csb_test_setenv(const char *name, const char *value, int overwrite)
{
    if (!overwrite && getenv(name)) return 0;
    return _putenv_s(name, value);
}
static int csb_test_unsetenv(const char *name)
{
    return _putenv_s(name, "");
}
#define setenv csb_test_setenv
#define unsetenv csb_test_unsetenv
#else
#include <unistd.h>
#endif

static int failures;

#define CHECK(condition, message) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL: %s\n", (message)); \
        ++failures; \
    } \
} while (0)

static uint32_t file_fnv1a(const char *path, uint32_t *out_size)
{
    FILE *file;
    uint32_t hash = UINT32_C(2166136261);
    uint32_t size = 0u;
    unsigned char bytes[4096];
    size_t count;

    if (out_size) *out_size = 0u;
    if (!path || !(file = fopen(path, "rb"))) return 0u;
    while ((count = fread(bytes, 1u, sizeof(bytes), file)) != 0u) {
        size_t index;
        if (size > UINT32_MAX - (uint32_t)count) {
            fclose(file);
            return 0u;
        }
        for (index = 0u; index < count; ++index) {
            hash ^= bytes[index];
            hash *= UINT32_C(16777619);
        }
        size += (uint32_t)count;
    }
    if (ferror(file) || fclose(file) != 0) return 0u;
    if (out_size) *out_size = size;
    return hash;
}

/* F0183/F0184 and F0433/F0435 own the same sparse ACTIVE_GROUP
 * slot in both the group record and the saved table. Exercise a real
 * source dungeon after moving one live group to a different free slot.
 * All writes go to a private temporary copy, never the supplied corpus. */
static void check_group_save_roundtrip(
    CSB_V1_BootProfile *profile,
    const CSB_V1_FmtownsGameHandoffReceipt *game,
    CSB_V1_FmtownsStartupState *initial,
    const CSB_V1_FmtownsUserSaveReceipt *original,
    const char *source_path)
{
    CSB_V1_FmtownsUserSaveReceipt saved = {0};
    CSB_V1_FmtownsStartupState decoded = {0};
    CSB_V1_RuntimeProfile *runtime = &profile->runtime;
    CSB_V1_InputCommandRuntimeResult result = {0};
    const char *tmp = getenv("TMPDIR");
    char dir[1024], path[1100], backup[1100];
    FILE *src = NULL, *dst = NULL;
    unsigned char buffer[8192];
    size_t count;
    int level, x, y, found = 0, i, j, type, size, copied = 0;
    uint16_t thing;
    unsigned char cells;
    unsigned short direction;
    const unsigned char *record;
    if (!tmp || !*tmp) {
#ifdef _WIN32
        tmp = getenv("TEMP");
        if (!tmp || !*tmp) tmp = ".";
#else
        tmp = "/tmp";
#endif
    }
    {
        int attempt, length;
        for (attempt = 0; attempt < 100; ++attempt) {
            length = snprintf(dir, sizeof(dir), "%s/csb-f31-groups-%ld-%d",
                              tmp, (long)getpid(), attempt);
            if (length < 0 || (size_t)length >= sizeof(dir)) break;
            if (mkdir(dir, 0700) == 0) break;
        }
        if (attempt == 100 || length < 0 || (size_t)length >= sizeof(dir)) {
            CHECK(0, "private F31 group-save directory is available");
            return;
        }
    }
    snprintf(path, sizeof(path), "%s/CSBGAME.DAT", dir);
    snprintf(backup, sizeof(backup), "%s/CSBGAME.BAK", dir);
    src = fopen(source_path, "rb");
    dst = fopen(path, "wb");
    if (!src || !dst) goto done;
    while ((count = fread(buffer, 1u, sizeof(buffer), src)) != 0u)
        if (fwrite(buffer, 1u, count, dst) != count) goto done;
    if (ferror(src)) goto done;
    copied = 1;
done:
    if (src) fclose(src);
    if (dst && fclose(dst) != 0) copied = 0;
    CHECK(copied, "F31 group-save fixture is copied privately");
    if (!copied) goto cleanup;
    {
        int applied = csb_v1_fmtowns_game_apply_startup_state(initial, runtime);
        CHECK(applied, "F31 original state transfers before group-save test");
        if (!applied || !runtime->dungeon_handle) goto cleanup;
    }
    for (level = 0; level < runtime->dungeon_handle->level_count && !found; ++level)
        for (y = 0; y < runtime->dungeon_handle->level_heights[level] && !found; ++y)
            for (x = 0; x < runtime->dungeon_handle->level_widths[level] && !found; ++x) {
                uint16_t link = (uint16_t)csb_v1_dungeon_get_first_thing(
                    runtime->dungeon_handle, level, x, y);
                int guard;
                for (guard = 0; guard < 1024 && link != THING_NONE &&
                     link != THING_ENDOFLIST; ++guard) {
                    const unsigned char *r = csb_v1_dungeon_get_thing_record(
                        runtime->dungeon_handle, link, &type, NULL, &size);
                    if (!r || size < 2) break;
                    if (type == CSB_V1_THING_TYPE_GROUP && level != runtime->current_level) {
                        found = 1;
                        break;
                    }
                    link = (uint16_t)(r[0] | ((uint16_t)r[1] << 8));
                }
            }
    CHECK(found, "F31 source contains a group on another map");
    if (!found) goto cleanup;
    --level; --x; --y;
    runtime->current_level = level;
    runtime->party_x = x;
    runtime->party_y = y;
    csb_v1_dungeon_set_current_level(level);
    CHECK(csb_v1_runtime_initialize_destination_groups(runtime, &result) >= 0,
          "F31 source initializes destination groups");
    for (i = 0; i < original->active_group_capacity &&
                i < CSB_V1_RUNTIME_ACTIVE_GROUP_CAP; ++i)
        if (runtime->active_group_state[i].valid) break;
    for (j = i + 1; j < original->active_group_capacity &&
                    j < CSB_V1_RUNTIME_ACTIVE_GROUP_CAP; ++j)
        if (!runtime->active_group_state[j].valid) break;
    CHECK(i < original->active_group_capacity &&
              j < original->active_group_capacity &&
              j < CSB_V1_RUNTIME_ACTIVE_GROUP_CAP,
          "F31 source has a live group and free native slot");
    if (i >= original->active_group_capacity || j >= original->active_group_capacity ||
        j >= CSB_V1_RUNTIME_ACTIVE_GROUP_CAP) goto cleanup;
    thing = runtime->active_group_state[i].group_thing;
    cells = runtime->active_group_state[i].cells;
    direction = runtime->active_group_state[i].directions;
    runtime->active_group_state[j] = runtime->active_group_state[i];
    memset(&runtime->active_group_state[i], 0, sizeof(runtime->active_group_state[i]));
    CHECK(csb_v1_fmtowns_game_write_user_save(profile, game, path),
          "F31 writes sparse active-group table and native dungeon");
    if (!csb_v1_fmtowns_game_user_save_open(profile, game, path, &saved) ||
        !csb_v1_fmtowns_game_load_user_save_state(&saved, &decoded)) {
        CHECK(0, "F31 saved active groups resolve against the saved dungeon");
        goto cleanup;
    }
    {
        CSB_V1_FmtownsStartupPortraitReceipt before = {0}, after = {0};
        CHECK(csb_v1_fmtowns_game_load_user_save_portraits(original, &before) &&
                  csb_v1_fmtowns_game_load_user_save_portraits(&saved, &after) &&
                  memcmp(before.source_bytes, after.source_bytes,
                         sizeof(before.source_bytes)) == 0,
              "F31 save preserves all four native portrait planes");
    }
    record = csb_v1_dungeon_get_thing_record(&decoded.dungeon, thing, &type, NULL, &size);
    CHECK((int16_t)(decoded.active_groups[i][0] |
                    (decoded.active_groups[i][1] << 8)) == -1 &&
              decoded.active_group_owners[j].valid &&
              record && type == CSB_V1_THING_TYPE_GROUP && size >= 16 &&
              record[5] == j,
          "F31 writes free and occupied slots plus the C04 native slot reference");
    if (csb_v1_fmtowns_game_apply_startup_state(&decoded, runtime)) {
        record = csb_v1_dungeon_get_thing_record(runtime->dungeon_handle, thing,
                                                  &type, NULL, &size);
        CHECK(runtime->active_group_state[j].valid &&
                  runtime->active_group_state[j].group_thing == thing &&
                  record && size >= 16 && record[5] == cells &&
                  (record[15] & 3u) == (direction & 3u),
              "F31 resume restores canonical group cells and direction");
    } else {
        CHECK(0, "F31 sparse active-group save resumes");
    }
cleanup:
    csb_v1_fmtowns_game_startup_state_free(&decoded);
    remove(path);
    remove(backup);
    rmdir(dir);
}

static void check_candidate(const char *data_dir, const char *corpus_dir,
                            const char *filename,
                            CSB_V1_FmtownsSwitchLanguage language,
                            CSB_V1_VariantId variant, int expected_valid)
{
    CSB_V1_BootStartupLaunch_PC34 launch;
    CSB_V1_FmtownsGameHandoffReceipt game;
    CSB_V1_FmtownsUserSaveReceipt save;
    CSB_V1_FmtownsStartupState state;
    char path[1024];
    uint32_t before_size;
    uint32_t before_hash;
    uint32_t after_size;
    uint32_t after_hash;

    if (snprintf(path, sizeof(path), "%s/%s", corpus_dir, filename) <= 0 ||
        strlen(path) >= sizeof(path)) {
        CHECK(0, "candidate path is bounded");
        return;
    }
    before_hash = file_fnv1a(path, &before_size);
    CHECK(before_hash != 0u && before_size >= 512u,
          "external F31 candidate is readable");
    if (before_hash == 0u || before_size < 512u) return;

    memset(&launch, 0, sizeof(launch));
    CHECK(csb_v1_boot_startup_launch_alloc_with_variant_pc34(
              data_dir, NULL, NULL, NULL, NULL, (int)variant, &launch) &&
              launch.profile && launch.profile->assets_verified &&
              launch.profile->variant_id == variant,
          "selected original F31 media opens before corpus admission");
    if (!launch.profile || !launch.profile->assets_verified ||
        launch.profile->variant_id != variant) {
        csb_v1_boot_startup_launch_cleanup_pc34(&launch);
        return;
    }
    memset(&game, 0, sizeof(game));
    CHECK(csb_v1_fmtowns_game_handoff_open(launch.profile, language, &game) &&
              game.valid && game.language == language,
          "selected original C03 game program owns the candidate language");
    memset(&save, 0, sizeof(save));
    if (expected_valid) {
        int off_party_group_events = 0;
        int event_index;
        CHECK(csb_v1_fmtowns_game_user_save_open(launch.profile, &game, path,
                                                  &save) && save.valid,
              "coherent F31J F0435 candidate is admitted");
        memset(&state, 0, sizeof(state));
        CHECK(save.valid && csb_v1_fmtowns_game_load_user_save_state(
                                  &save, &state) && state.valid &&
                  state.party.PartyMapX == save.party_map_x &&
                  state.party.PartyMapY == save.party_map_y &&
                  state.party_map_index == save.party_map_index,
              "admitted F31J candidate materializes its authenticated state");
        if (state.valid) {
            CHECK(state.timeline_queue.eventCount == (int)save.event_count,
                  "F31J save timeline preserves the authenticated F0435 event count");
            for (event_index = 0;
                 event_index < state.timeline_queue.eventCount &&
                 event_index < DM1_EVENT_MAX_COUNT;
                 ++event_index) {
                const struct DM1_Event_V1 *event =
                    &state.timeline_queue.events[event_index];
                const int map_index =
                    (int)DM1_MAP_TIME_MAP(event->map_time);
                if (map_index != state.party_map_index && event->type >=
                        DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE &&
                    event->type <= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3) {
                    ++off_party_group_events;
                }
            }
            printf("F31J save event census: map=%d events=%d off-party-C29-C41=%d\n",
                   (int)state.party_map_index,
                   state.timeline_queue.eventCount,
                   off_party_group_events);
        }
        if (state.valid && getenv("FIRESTAFF_CSB_FMTOWNS_GROUP_SAVE_TEST"))
            check_group_save_roundtrip(launch.profile, &game, &state, &save, path);
        csb_v1_fmtowns_game_startup_state_free(&state);
    } else {
        CHECK(!csb_v1_fmtowns_game_user_save_open(launch.profile, &game, path,
                                                   &save) && !save.valid,
              "incoherent F31E F0435 candidate remains fail-closed");
    }
    after_hash = file_fnv1a(path, &after_size);
    CHECK(after_hash == before_hash && after_size == before_size,
          "rejected F31 candidate remains byte-identical");
    csb_v1_boot_startup_launch_cleanup_pc34(&launch);
}

static void check_launcher_quick_resume(const char *data_dir,
                                        const char *corpus_dir)
{
    char home_template[1024];
    char cwd[512];
    char config_path[1024];
    char config_tmp_path[1024];
    char cache_dir[1024];
    char cache_path[1024];
    char firestaff_dir[1024];
    char save_path[1024];
    M12_Config config;
    M12_StartupMenuState menu;
    M12_LaunchIntent intent;

    if (!getcwd(cwd, sizeof(cwd))) {
        CHECK(0, "test working directory is readable");
        return;
    }
    if (snprintf(home_template, sizeof(home_template),
                 "%s/firestaff-fmtowns-quick-resume-%ld-%u", cwd,
                 (long)getpid(), (unsigned int)rand()) <= 0 ||
        mkdir(home_template, 0700) != 0) {
        CHECK(0, "isolated launcher HOME is created in the build directory");
        return;
    }
    if (snprintf(config_path, sizeof(config_path), "%s/startup-menu.toml",
                 home_template) <= 0 ||
        snprintf(config_tmp_path, sizeof(config_tmp_path), "%s.tmp",
                 config_path) <= 0 ||
        snprintf(firestaff_dir, sizeof(firestaff_dir), "%s/.firestaff",
                 home_template) <= 0 ||
        snprintf(cache_dir, sizeof(cache_dir), "%s/cache", firestaff_dir) <= 0 ||
        snprintf(cache_path, sizeof(cache_path), "%s/asset_scan_cache_v2.dat",
                 cache_dir) <= 0 ||
        snprintf(save_path, sizeof(save_path), "%s/CSBGAME-JP.DAT",
                 corpus_dir) <= 0) {
        CHECK(0, "private launcher config, cache and save paths are prepared");
        return;
    }
    CHECK(setenv("HOME", home_template, 1) == 0 &&
              setenv("FIRESTAFF_CONFIG_PATH", config_path, 1) == 0,
          "launcher test redirects configuration to its private HOME");
    M12_Config_Load(&config, data_dir);
    snprintf(config.dataDir, sizeof(config.dataDir), "%s", data_dir);
    snprintf(config.lastSavePath, sizeof(config.lastSavePath), "%s", save_path);
    config.gameArchitectureIndex[1] = M12_ARCH_FM_TOWNS;
    config.gameVersionIndex[1] = M12_AssetStatus_FindVersionIndex(
        "csb", "fmtowns-ja");
    M12_Config_Save(&config);
    M12_StartupMenu_InitWithDataDir(&menu, data_dir, "csb");
    CHECK(menu.quickResumeAvailable &&
              strcmp(menu.quickResumeGameId, "csb") == 0 &&
              strcmp(menu.quickResumeSavePath, save_path) == 0,
          "M12 offers the authentic language-matched F31J save as Quick Resume");
    menu.selectedIndex = -1;
    M12_StartupMenu_HandleInput(&menu, M12_MENU_INPUT_ACCEPT);
    intent = M12_StartupMenu_GetLaunchIntent(&menu);
    CHECK(intent.valid && intent.gameId && strcmp(intent.gameId, "csb") == 0 &&
              intent.savePath && strcmp(intent.savePath, save_path) == 0,
          "M12 Quick Resume carries the exact F31J save path to M11");

    M12_Config_Load(&config, data_dir);
    snprintf(config.lastSavePath, sizeof(config.lastSavePath), "%s/CSBGAME.DAT",
             corpus_dir);
    config.gameVersionIndex[1] = M12_AssetStatus_FindVersionIndex(
        "csb", "fmtowns-en");
    M12_Config_Save(&config);
    M12_StartupMenu_InitWithDataDir(&menu, data_dir, "csb");
    CHECK(!menu.quickResumeAvailable,
          "M12 continues to reject the incoherent F31E candidate");

    CHECK(remove(config_path) == 0 || access(config_path, F_OK) != 0,
          "private launcher config is removed");
    CHECK(remove(config_tmp_path) == 0 || access(config_tmp_path, F_OK) != 0,
          "private launcher temporary config is removed");
    CHECK(remove(cache_path) == 0 || access(cache_path, F_OK) != 0,
          "private launcher asset cache is removed");
    CHECK(rmdir(cache_dir) == 0 || access(cache_dir, F_OK) != 0,
          "private launcher cache directory is removed");
    CHECK(rmdir(firestaff_dir) == 0 || access(firestaff_dir, F_OK) != 0,
          "private launcher data directory is removed");
    CHECK(rmdir(home_template) == 0 || access(home_template, F_OK) != 0,
          "isolated launcher HOME is removed");
    CHECK(unsetenv("FIRESTAFF_CONFIG_PATH") == 0,
          "launcher test clears its private config override");
}

/* Optional native F31 save/allocator regression. All writes target a private
 * mkdtemp directory under TMPDIR; the supplied corpus is read-only. */
static void check_fmtowns_timeline_chain(const char *data_dir,
                                         const char *corpus_dir)
{
    CSB_V1_BootStartupLaunch_PC34 launch = {0};
    CSB_V1_RuntimeStartupHandoffReceipt_PC34 hand = {0};
    CSB_V1_FmtownsGameHandoffReceipt game = {0};
    CSB_V1_FmtownsUserSaveReceipt receipt = {0};
    CSB_V1_FmtownsStartupState state = {0};
    struct DM1_Event_V1 event = {0};
    struct DM1_EventQueue_V1 *queue;
    char directory[1024], path[1100] = {0}, source[1100];
    const char *tmp = getenv("TMPDIR");
    FILE *input = NULL, *output = NULL;
    int slots[4], n, ok = 0;
    unsigned char bytes[4096];
    size_t count;

    if (!getenv("FIRESTAFF_CSB_FMTOWNS_TIMELINE_SAVE_TEST")) return;
    if (!tmp || !tmp[0]) {
        CHECK(0, "F31 timeline test requires private TMPDIR");
        return;
    }
    n = snprintf(directory, sizeof(directory), "%s/csb-timeline-XXXXXX", tmp);
    if (n < 0 || (size_t)n >= sizeof(directory) || !mkdtemp(directory)) {
        CHECK(0, "F31 timeline private directory is created");
        return;
    }
    if (snprintf(path, sizeof(path), "%s/CSBGAME.DAT", directory) < 0 ||
        snprintf(source, sizeof(source), "%s/CSBGAME-JP.DAT", corpus_dir) < 0)
        goto done;
    input = fopen(source, "rb");
    output = fopen(path, "wb");
    if (!input || !output) goto done;
    while ((count = fread(bytes, 1, sizeof(bytes), input)) != 0)
        if (fwrite(bytes, 1, count, output) != count) goto done;
    if (ferror(input) || fclose(output) != 0) { output = NULL; goto done; }
    output = NULL;
    fclose(input); input = NULL;
    if (!csb_v1_boot_startup_launch_alloc_with_variant_pc34(
            data_dir, NULL, NULL, NULL, NULL, CSB_V1_VARIANT_FMTOWNS_JA, &launch) ||
        !launch.profile ||
        !csb_v1_fmtowns_game_handoff_open(
            launch.profile, CSB_FMTOWNS_SWITCH_JAPANESE, &game) ||
        !csb_v1_boot_apply_startup_handoff_pc34(launch.profile, path, NULL, &hand))
        goto done;
    queue = &launch.profile->runtime.timeline_queue;
    CHECK(queue->orderingPolicy == DM1_EVENT_ORDER_FMTOWNS_MEDIA203_CHAIN &&
          queue->pc34FreeListValid,
          "F31 F0435 rebuilds the F0651 unused-event chain");
    for (n = 0; n < 4; ++n) {
        event.type = (uint8_t)(DM1_EVENT_LIGHT + n);
        event.map_time = (uint32_t)(100 + n);
        slots[n] = dm1v1_event_add(queue, &event);
        if (slots[n] < 0) goto done;
    }
    if (!dm1v1_event_delete(queue, slots[0]) ||
        !dm1v1_event_delete(queue, slots[2])) goto done;
    event.type = DM1_EVENT_THIEVES_EYE;
    event.map_time = 200;
    CHECK(dm1v1_event_add(queue, &event) == slots[2],
          "F0238 pops the most recently deleted F31 slot");
    /* Leave two holes with non-ascending history. F0433 calls F0651,
     * which restores ascending physical order before writing. */
    if (!dm1v1_event_delete(queue, slots[1])) goto done;
    if (!csb_v1_fmtowns_game_write_user_save(launch.profile, &game, path) ||
        !csb_v1_fmtowns_game_user_save_open(launch.profile, &game, path, &receipt) ||
        !csb_v1_fmtowns_game_load_user_save_state(&receipt, &state))
        goto done;
    queue = &state.timeline_queue;
    CHECK(queue->orderingPolicy == DM1_EVENT_ORDER_FMTOWNS_MEDIA203_CHAIN &&
          queue->pc34FreeListValid,
          "F31 reload restores the native allocator policy");
    CHECK(queue->firstUnusedIndex == slots[0] &&
          queue->pc34FreeNext[slots[0]] == slots[1],
          "F0651 rebuilds free slots in ascending physical order");
    CHECK((queue->events[slots[0]].map_time & 0xffffu) == (unsigned)slots[1] &&
          (queue->events[slots[1]].map_time & 0xffffu) ==
              queue->pc34FreeNext[slots[1]],
          "F0433 writes native UNUSED_EVENT next words");
    event.type = DM1_EVENT_PARTY_SHIELD;
    event.map_time = 300;
    CHECK(dm1v1_event_add(queue, &event) == slots[0] &&
          dm1v1_event_add(queue, &event) == slots[1],
          "F0238 allocates the rebuilt F31 chain after reload");
    ok = 1;
done:
    CHECK(ok, "F31 original-save timeline roundtrip completes");
    if (input) fclose(input);
    if (output) fclose(output);
    csb_v1_fmtowns_game_startup_state_free(&state);
    csb_v1_boot_startup_launch_cleanup_pc34(&launch);
    remove(path);
    {
        char backup[1120];
        snprintf(backup, sizeof(backup), "%s.bak", path);
        remove(backup);
        snprintf(backup, sizeof(backup), "%s.tmp", path);
        remove(backup);
    }
    rmdir(directory);
}

int main(void)
{
    const char *data_dir = getenv("FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR");
    const char *loose_data_dir =
        getenv("FIRESTAFF_CSB_FMTOWNS_LOOSE_DATA_DIR");
    const char *corpus_dir = getenv("FIRESTAFF_CSB_FMTOWNS_SAVE_CORPUS_DIR");
    char english_data_dir[M12_ASSET_DATA_DIR_CAPACITY];
    char japanese_data_dir[M12_ASSET_DATA_DIR_CAPACITY];
    M12_AssetStatus asset_status;

    if ((!data_dir || !data_dir[0]) &&
        (!loose_data_dir || !loose_data_dir[0])) {
        printf("SKIP: set FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR or "
               "FIRESTAFF_CSB_FMTOWNS_LOOSE_DATA_DIR, and "
               "FIRESTAFF_CSB_FMTOWNS_SAVE_CORPUS_DIR\n");
        return 77;
    }
    if (!corpus_dir || !corpus_dir[0]) {
        printf("SKIP: set FIRESTAFF_CSB_FMTOWNS_SAVE_CORPUS_DIR\n");
        return 77;
    }
    if (loose_data_dir && loose_data_dir[0]) {
        memset(&asset_status, 0, sizeof(asset_status));
        memset(english_data_dir, 0, sizeof(english_data_dir));
        memset(japanese_data_dir, 0, sizeof(japanese_data_dir));
        M12_AssetStatus_ScanGame(&asset_status, loose_data_dir, "csb");
        if (!M12_AssetStatus_MaterializeCSBRuntimeVersion(
                &asset_status, "fmtowns-en", english_data_dir,
                sizeof(english_data_dir)) ||
            !M12_AssetStatus_MaterializeCSBRuntimeVersion(
                &asset_status, "fmtowns-ja", japanese_data_dir,
                sizeof(japanese_data_dir))) {
            printf("SKIP: verified English and Japanese F31 packages are "
                   "unavailable under FIRESTAFF_CSB_FMTOWNS_LOOSE_DATA_DIR\n");
            return 77;
        }
        check_candidate(english_data_dir, corpus_dir, "CSBGAME.DAT",
                        CSB_FMTOWNS_SWITCH_ENGLISH,
                        CSB_V1_VARIANT_FMTOWNS_EN, 0);
        check_candidate(japanese_data_dir, corpus_dir, "CSBGAME-JP.DAT",
                        CSB_FMTOWNS_SWITCH_JAPANESE,
                        CSB_V1_VARIANT_FMTOWNS_JA, 1);
        return failures == 0 ? 0 : 1;
    }
    check_candidate(data_dir, corpus_dir, "CSBGAME.DAT",
                    CSB_FMTOWNS_SWITCH_ENGLISH, CSB_V1_VARIANT_FMTOWNS_EN, 0);
    check_candidate(data_dir, corpus_dir, "CSBGAME-JP.DAT",
                    CSB_FMTOWNS_SWITCH_JAPANESE, CSB_V1_VARIANT_FMTOWNS_JA, 1);
    check_fmtowns_timeline_chain(data_dir, corpus_dir);
    check_launcher_quick_resume(data_dir, corpus_dir);
    return failures == 0 ? 0 : 1;
}

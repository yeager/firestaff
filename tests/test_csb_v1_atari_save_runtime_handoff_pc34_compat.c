#include "csb_v1_atari_save_runtime_handoff_pc34_compat.h"
#include "csb_v1_native_active_groups_pc34_compat.h"
#include "csb_v1_save_load_pc34_compat.h"
#include "asset_find_by_hash.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#if defined(_WIN32) || defined(_WIN64)
#include <direct.h>
#else
#include <sys/stat.h>
#endif

static int make_directory(const char *path)
{
#if defined(_WIN32) || defined(_WIN64)
    return _mkdir(path) == 0 || errno == EEXIST;
#else
    return mkdir(path, 0700) == 0 || errno == EEXIST;
#endif
}

static int make_scratch_path(char *out, size_t out_size, const char *root,
                             const char *name)
{
    int written;
    if (!out || !root || !root[0] || !name || !name[0]) return 0;
    written = snprintf(out, out_size, "%s/%s", root, name);
    return written > 0 && (size_t)written < out_size;
}

static int read_file(const char *path, uint8_t **out, size_t *out_size)
{
    FILE *fp; long n; uint8_t *p = NULL;
    if (!path || !(fp = fopen(path, "rb"))) return 0;
    if (fseek(fp, 0, SEEK_END) || (n = ftell(fp)) < 1 || fseek(fp, 0, SEEK_SET) ||
        !(p = (uint8_t *)malloc((size_t)n)) || fread(p, 1u, (size_t)n, fp) != (size_t)n) {
        free(p); fclose(fp); return 0;
    }
    fclose(fp); *out = p; *out_size = (size_t)n; return 1;
}

static int write_file(const char *path, const uint8_t *bytes, size_t size)
{
    FILE *fp;
    size_t written;
    int close_result;
    if (!path || !bytes || size == 0u || !(fp = fopen(path, "wb"))) return 0;
    written = fwrite(bytes, 1u, size, fp);
    close_result = fclose(fp);
    return written == size && close_result == 0;
}

/* Decode an individual native word independently of the production
 * champion reader so a symmetric field swap cannot pass a round trip. */
static uint16_t native_plain_word(const uint8_t *bytes, uint16_t key,
                                  size_t word_count, size_t index)
{
    size_t i;
    uint16_t temporary = key;
    for (i = 0u; i < index; ++i)
        temporary = (uint16_t)(temporary + word_count - i);
    return (uint16_t)((((uint16_t)bytes[index * 2u] << 8) |
                       bytes[index * 2u + 1u]) ^ temporary);
}

static int native_champion_header_matches(const uint8_t *bytes,
                                          const CSB_V1_AtariSaveInfo *info)
{
    const uint8_t *base = bytes + info->initial_word_bytes;
    uint16_t block2_key = (uint16_t)(((uint16_t)base[58] << 8) | base[59]);
    uint16_t character_key = native_plain_word(base + 256u, block2_key, 128u, 30u);
    const uint8_t *characters = base + 640u + (size_t)info->item16_capacity * 16u;
    size_t second = info->character_record_bytes / 2u;
    size_t count = info->character_data_bytes / 2u;
    return native_plain_word(characters, character_key, count, second + 12u) == 0x5152u &&
           native_plain_word(characters, character_key, count, second + 14u) == 0x0301u &&
           native_plain_word(characters, character_key, count, second + 32u) == 0xfff6u &&
           native_plain_word(characters, character_key, count, second + 46u) == 1u &&
           native_plain_word(characters, character_key, count, second + 46u + 19u * 3u) == 321u;
}

/* F0003 calls F0194 and F0195 after a load too (BUG0_63), which gives the
 * groups on the party's map new events. All other saved events stay. */
static int is_party_map_group_event(const struct DM1_Event_V1 *event, int level)
{
    return event->type >= DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE &&
           event->type <= 41u && (int)(event->map_time >> 24) == level;
}

static int runtime_keeps_saved_events(const CSB_V1_RuntimeProfile *runtime,
                                      const struct DM1_EventQueue_V1 *saved)
{
    int i, j, level = runtime->current_level;
    for (i = 0; i < saved->maxEvents; ++i) {
        struct DM1_Event_V1 kept = saved->events[i];
        const struct DM1_Event_V1 *event = &kept;
        if (!event->type || is_party_map_group_event(event, level)) continue;
        if (event->type >= DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE &&
            event->type <= 41u) {
            /* C.Ticks is the first byte of C and lives in c_effect here. */
            kept.c_effect = kept.c_cell;
            kept.c_cell = 0u;
        }
        for (j = 0; j < runtime->timeline_queue.maxEvents; ++j)
            if (memcmp(&runtime->timeline_queue.events[j], event,
                       sizeof(*event)) == 0) break;
        if (j == runtime->timeline_queue.maxEvents) return 0;
    }
    return 1;
}

/* Atari S12/S13 TIMELINE.C F0234 compares the full Type_Priority
 * before address, and F0237/F0238 reuse the lowest free slot. Exercise
 * the policy imported from an actual save, not a separately initialized
 * queue. PC34's priority-or-address comparator fails this case. */
static int check_atari_timeline_order(const struct DM1_EventQueue_V1 *source)
{
    struct DM1_EventQueue_V1 q = *source;
    struct DM1_Event_V1 event = {0};
    int i, first, high, third;
    if (q.orderingPolicy != DM1_EVENT_ORDER_MEDIA203_STRICT ||
        q.pc34FreeListValid) return 0;
    for (i = 0; i < q.maxEvents; ++i)
        if (q.events[i].type && !dm1v1_event_delete(&q, i)) return 0;
    event.type = DM1_EVENT_PLAY_SOUND;
    event.map_time = 100u;
    event.priority = 10u;
    first = dm1v1_event_add(&q, &event);
    event.priority = 200u;
    high = dm1v1_event_add(&q, &event);
    third = dm1v1_event_add(&q, &event);
    if (first != 0 || high != 1 || third != 2 ||
        !dm1v1_event_delete(&q, first) || !dm1v1_event_delete(&q, third))
        return 0;
    event.priority = 1u;
    if (dm1v1_event_add(&q, &event) != 0 ||
        q.timeline[0] != (uint16_t)high ||
        dm1v1_event_add(&q, &event) != 2) return 0;
    return 1;
}

int main(void)
{
    const char *path = getenv("FIRESTAFF_CSB_ATARI_MINI");
    const char *corpus_path = getenv("FIRESTAFF_CSB_ATARI_SAVE_CORPUS");
    const char *fmtowns_mini = getenv("FIRESTAFF_CSB_FMTOWNS_MINI");
    const char *scratch_root = getenv("FIRESTAFF_CSB_TEST_SCRATCH");
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_AtariSaveInfo info;
    uint8_t *bytes = NULL;
    size_t size = 0u;

    csb_v1_runtime_init(&runtime, NULL);
    if (csb_v1_atari_save_handoff_runtime_pc34_compat(&runtime, NULL, 0u, &info) !=
        CSB_V1_ATARI_RUNTIME_ERR_NULL) return 1;
    /* ReDMCSB LOADSAVE.C F0435 selects F31E/F31J's native save-header path.
     * Its CDATA/CJDATA MINI.DAT startup bytes are not Atari ST/Amiga
     * GAMEBLOCK saves, despite sharing the filename.  Do not let the
     * big-endian Atari decoder turn an unverified FM Towns layout into a
     * Resume candidate while that platform-specific handoff is still open. */
    if (fmtowns_mini && fmtowns_mini[0]) {
        if (csb_v1_runtime_can_load_resume_path(fmtowns_mini) ||
            csb_v1_runtime_load_game_from_path(&runtime, fmtowns_mini) ==
                CSB_V1_LOAD_OK ||
            runtime.dungeon_handle != NULL ||
            runtime.party_state.ChampionCount != 0) {
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        puts("PASS: FM Towns MINI.DAT stays outside the Atari/Amiga save handoff");
    }
    if (corpus_path && corpus_path[0]) {
        char written_path[1024];
        char backup_path[1024];
        char amiga_multilingual_path[1024];
        char amiga_multilingual_backup_path[1024];
        char amiga_windows_path[1024];
        char amiga_windows_backup_path[1024];
        char foreign_source_path[1024];
        char blocked_dir[1024];
        char blocked_keep[1024];
        char blocked_backup[1024];
        CSB_V1_AtariSaveInfo written_info;
        CSB_V1_AtariSaveHandoffCandidate staged_candidate;
        uint8_t *written = NULL;
        uint8_t *backup = NULL;
        size_t written_size = 0u;
        size_t backup_size = 0u;
        if (!scratch_root || !make_directory(scratch_root) ||
            !make_scratch_path(written_path, sizeof(written_path), scratch_root,
                               "CSBGAME2.DAT") ||
            !make_scratch_path(backup_path, sizeof(backup_path), scratch_root,
                               "CSBGAME2.BAK") ||
            !make_scratch_path(amiga_multilingual_path,
                               sizeof(amiga_multilingual_path), scratch_root,
                               "CSBGAMEF.DAT") ||
            !make_scratch_path(amiga_multilingual_backup_path,
                               sizeof(amiga_multilingual_backup_path), scratch_root,
                               "CSBGAMEF.BAK") ||
            !make_scratch_path(amiga_windows_path, sizeof(amiga_windows_path),
                               scratch_root, "\\\\CSBGAMEG.DAT") ||
            !make_scratch_path(amiga_windows_backup_path,
                               sizeof(amiga_windows_backup_path), scratch_root,
                               "\\\\CSBGAMEG.BAK") ||
            !make_scratch_path(foreign_source_path,
                               sizeof(foreign_source_path), scratch_root,
                               "CSB-FOREIGN-MINI.DAT") ||
            !make_scratch_path(blocked_dir, sizeof(blocked_dir), scratch_root,
                               "CSBGAME3.DAT") ||
            !make_scratch_path(blocked_keep, sizeof(blocked_keep), blocked_dir,
                               "keep") ||
            !make_scratch_path(blocked_backup, sizeof(blocked_backup),
                               scratch_root, "CSBGAME3.BAK")) {
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        if (!read_file(corpus_path, &bytes, &size) ||
            csb_v1_atari_save_decode_pc34_compat(bytes, size, &info) !=
                CSB_V1_ATARI_SAVE_OK ||
            !csb_v1_runtime_can_load_resume_path(corpus_path) ||
            csb_v1_runtime_load_game_from_path(&runtime, corpus_path) !=
                CSB_V1_LOAD_OK ||
            runtime.dungeon_handle == NULL ||
            runtime.current_level != info.party_map_index ||
            runtime.party_x != info.party_x || runtime.party_y != info.party_y ||
            runtime.party_dir != info.party_direction ||
            runtime.game_time != info.game_time ||
            runtime.party_state.ChampionCount != info.champion_count ||
            csb_v1_dungeon_get_current() != runtime.dungeon_handle ||
            strcmp(csb_v1_runtime_original_atari_save_source_path(&runtime),
                   corpus_path) != 0 ||
            !csb_v1_runtime_original_atari_save_source_current(&runtime) ||
            csb_v1_atari_save_handoff_runtime_pc34_compat(&runtime, bytes, size,
                                                           NULL) != 0) {
            free(bytes);
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        /* CEDT005.C:207-209 / CEDT101.C:7-9 use MINI.DAT only as the
         * campaign source; F0433 writes CSBGAME.DAT plus CSBGAME.BAK.  An
         * explicitly supplied host quicksave path must not turn the real
         * source image into a writable slot.  Keep the corpus byte-identical
         * rather than fabricating a substitute MINI.DAT. */
        if (csb_v1_runtime_write_original_atari_save_to_path(
                &runtime, corpus_path, corpus_path) == 0 ||
            !csb_v1_runtime_original_atari_save_source_current(&runtime) ||
            !read_file(corpus_path, &written, &written_size) ||
            written_size != size || memcmp(written, bytes, size) != 0) {
            free(written);
            free(bytes);
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        free(written);
        written = NULL;
        written_size = 0u;
        /* F0435 backup validation is deliberately read-only until the
         * canonical slot can be restored.  Use the authentic corpus rather
         * than an invented malformed save to lock that ownership boundary. */
        memset(&staged_candidate, 0, sizeof(staged_candidate));
        if (csb_v1_atari_save_prepare_runtime_handoff_pc34_compat(
                bytes, size, &staged_candidate) != CSB_V1_ATARI_RUNTIME_OK ||
            staged_candidate.dungeon == NULL ||
            csb_v1_dungeon_get_current() != runtime.dungeon_handle) {
            csb_v1_atari_save_discard_runtime_handoff_candidate_pc34_compat(
                &staged_candidate);
            free(bytes);
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        csb_v1_atari_save_discard_runtime_handoff_candidate_pc34_compat(
            &staged_candidate);
        if (!csb_v1_runtime_can_load_resume_path(corpus_path) ||
            csb_v1_dungeon_get_current() != runtime.dungeon_handle ||
            runtime.current_level != info.party_map_index ||
            runtime.game_time != info.game_time) {
            free(bytes);
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        /* A byte-identical copy is still not F0435's selected source slot.
         * This verifies that write-back remains bound to the authenticated
         * Amiga/Atari resume path, rather than accepting an arbitrary
         * MINI.DAT template supplied after the campaign has started. */
        remove(foreign_source_path);
        if (!write_file(foreign_source_path, bytes, size) ||
            csb_v1_runtime_write_original_atari_save_to_path(
                &runtime, foreign_source_path, written_path) == 0) {
            remove(foreign_source_path);
            free(bytes);
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        remove(foreign_source_path);
        runtime.game_time += 3u;
        runtime.party_x = info.party_x;
        runtime.party_y = info.party_y;
        runtime.party_dir = info.party_direction;
        runtime.current_level = info.party_map_index;
        runtime.party_state.LeaderHandThing = (uint16_t)info.leader_hand_thing;
        runtime.party_state.Champions[0].CurrentHealth -= 1;
        snprintf(runtime.party_state.Champions[0].Name,
                 sizeof(runtime.party_state.Champions[0].Name), "SOURCE");
        remove(written_path);
        remove(backup_path);
        if (!write_file(written_path, bytes, size)) {
            free(bytes);
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        if (csb_v1_runtime_write_original_atari_save_to_path(
                &runtime, corpus_path, written_path) != 0 ||
            !read_file(written_path, &written, &written_size) ||
            !read_file(backup_path, &backup, &backup_size) ||
            backup_size != size || memcmp(backup, bytes, size) != 0 ||
            csb_v1_atari_save_decode_pc34_compat(written, written_size,
                                                  &written_info) !=
                CSB_V1_ATARI_SAVE_OK ||
            written_info.game_time != runtime.game_time ||
            written_info.random_seed != info.random_seed ||
            written_info.dungeon_size != info.dungeon_size ||
            memcmp(written + written_info.dungeon_offset,
                   bytes + info.dungeon_offset, info.dungeon_size) != 0) {
            free(written);
            free(backup);
            free(bytes);
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        {
            CSB_V1_PartyState written_party;
            if (csb_v1_atari_save_decode_party_pc34_compat(
                    written, written_size, &written_party, NULL) !=
                    CSB_V1_ATARI_SAVE_OK ||
                strcmp(written_party.Champions[0].Name, "SOURCE") != 0 ||
                written_party.Champions[0].CurrentHealth !=
                    runtime.party_state.Champions[0].CurrentHealth) {
                free(written);
                free(backup);
                free(bytes);
                csb_v1_runtime_cleanup(&runtime);
                return 1;
            }
        }
        /* CSBWin restores CSBGAMEx.BAK when the selected original slot is
         * unreadable.  Verify that the runtime admits the recovered save and
         * restores its canonical .DAT name only after Atari validation. */
        free(written);
        written = NULL;
        written_size = 0u;
        if (!write_file(backup_path, backup, backup_size) ||
            !write_file(written_path, (const uint8_t *)"bad", 3u) ||
            !csb_v1_runtime_can_load_resume_path(written_path) ||
            csb_v1_runtime_load_game_from_path(&runtime, written_path) !=
                CSB_V1_LOAD_OK ||
            strcmp(csb_v1_runtime_original_atari_save_source_path(&runtime),
                   written_path) != 0 ||
            !csb_v1_runtime_original_atari_save_source_current(&runtime) ||
            !read_file(written_path, &written, &written_size) ||
            written_size != backup_size ||
            memcmp(written, backup, backup_size) != 0) {
            free(written);
            free(backup);
            free(bytes);
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        /* LOADSAVE.C F0435 restores with M570_RenameFile rather than a
         * prerequisite delete.  A user can therefore have the authentic
         * CSBGAMEx.BAK while the selected .DAT is absent entirely; it must
         * remain a real resumable slot, not be rejected as a host-only
         * missing-path edge case. */
        free(written);
        written = NULL;
        written_size = 0u;
        remove(written_path);
        if (!write_file(backup_path, backup, backup_size) ||
            !csb_v1_runtime_can_load_resume_path(written_path) ||
            csb_v1_runtime_load_game_from_path(&runtime, written_path) !=
                CSB_V1_LOAD_OK ||
            strcmp(csb_v1_runtime_original_atari_save_source_path(&runtime),
                   written_path) != 0 ||
            !csb_v1_runtime_original_atari_save_source_current(&runtime) ||
            !read_file(written_path, &written, &written_size) ||
            written_size != backup_size ||
            memcmp(written, backup, backup_size) != 0) {
            free(written);
            free(backup);
            free(bytes);
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        /* ReDMCSB FILENAME.C F0745 maps its Amiga '~' template to F/G for
         * French/German before LOADSAVE.C F0435 tries the matching .BAK.
         * Reuse only authentic Atari GAMEBLOCK bytes here: this checks the
         * selected-slot filename and recovery transaction, not a fabricated
         * save layout. */
        free(written);
        written = NULL;
        written_size = 0u;
        remove(amiga_multilingual_path);
        remove(amiga_multilingual_backup_path);
        if (!write_file(amiga_multilingual_backup_path, backup, backup_size) ||
            !csb_v1_runtime_can_load_resume_path(amiga_multilingual_path) ||
            csb_v1_runtime_load_game_from_path(&runtime,
                                               amiga_multilingual_path) !=
                CSB_V1_LOAD_OK ||
            strcmp(csb_v1_runtime_original_atari_save_source_path(&runtime),
                   amiga_multilingual_path) != 0 ||
            !csb_v1_runtime_original_atari_save_source_current(&runtime) ||
            !read_file(amiga_multilingual_path, &written, &written_size) ||
            written_size != backup_size ||
            memcmp(written, backup, backup_size) != 0) {
            free(written);
            free(backup);
            free(bytes);
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        remove(amiga_multilingual_path);
        remove(amiga_multilingual_backup_path);
        /* The same F0745 Amiga G-language slot may arrive from M12 with a
         * Windows path.  These are deliberately literal host filenames on
         * POSIX: the corpus bytes remain authentic, while the test proves
         * basename/backup selection rather than relying on the host path
         * parser to normalize separators for us. */
        free(written);
        written = NULL;
        written_size = 0u;
        remove(amiga_windows_path);
        remove(amiga_windows_backup_path);
        if (!write_file(amiga_windows_backup_path, backup, backup_size) ||
            !csb_v1_runtime_can_load_resume_path(amiga_windows_path) ||
            csb_v1_runtime_load_game_from_path(&runtime,
                                               amiga_windows_path) !=
                CSB_V1_LOAD_OK ||
            strcmp(csb_v1_runtime_original_atari_save_source_path(&runtime),
                   amiga_windows_path) != 0 ||
            !csb_v1_runtime_original_atari_save_source_current(&runtime) ||
            !read_file(amiga_windows_path, &written, &written_size) ||
            written_size != backup_size ||
            memcmp(written, backup, backup_size) != 0) {
            free(written);
            free(backup);
            free(bytes);
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        free(written);
        written = NULL;
        written_size = 0u;
        remove(amiga_windows_path);
        remove(amiga_windows_backup_path);
        /* ReDMCSB LOADSAVE.C F0435 loads the complete dungeon/party handoff
         * before its final M570_RenameFile call.  A host replacement failure
         * therefore cannot undo a validated backup resume; it merely leaves
         * the old .BAK in place and prevents Firestaff from claiming a
         * current canonical write-back source.  The MINI.DAT bytes remain
         * authentic Atari/Amiga GAMEBLOCK data; only the deliberately blocked
         * destination exercises this filesystem boundary. */
        remove(blocked_backup);
        remove(blocked_dir);
        if (!make_directory(blocked_dir) ||
            !write_file(blocked_keep, (const uint8_t *)"x", 1u) ||
            !write_file(blocked_backup, backup, backup_size) ||
            csb_v1_runtime_load_game_from_path(&runtime, blocked_dir) !=
                CSB_V1_LOAD_OK ||
            runtime.dungeon_handle == NULL ||
            runtime.current_level != info.party_map_index ||
            runtime.party_x != info.party_x || runtime.party_y != info.party_y ||
            runtime.party_dir != info.party_direction ||
            runtime.game_time != info.game_time ||
            csb_v1_runtime_original_atari_save_source_current(&runtime) ||
            !read_file(blocked_backup, &written, &written_size) ||
            written_size != backup_size ||
            memcmp(written, backup, backup_size) != 0) {
            free(written);
            free(backup);
            free(bytes);
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        free(written);
        written = NULL;
        remove(blocked_keep);
        remove(blocked_dir);
        remove(blocked_backup);
        remove(written_path);
        remove(backup_path);
        free(written);
        free(backup);
        printf("PASS: original Atari CSB corpus loads through Resume/runtime (%d champions)\n",
               info.champion_count);
        free(bytes);
        csb_v1_runtime_cleanup(&runtime);
        return 0;
    }
    if (!path || !path[0]) { puts("SKIP: FIRESTAFF_CSB_ATARI_MINI is not set"); return 0; }
    /* Archive members stay virtual: this is the production representation
     * for the supplied STX/ZIP media, and must never be materialized as a
     * temporary MINI.DAT merely for the native resume probe. */
    if (!asset_read_path_alloc(path, &bytes, &size)) {
        puts("SKIP: configured Atari CSB MINI.DAT media is unavailable");
        return 77;
    }
    if (
        !csb_v1_runtime_can_load_resume_path(path) ||
        csb_v1_runtime_load_game_from_path(&runtime, path) != CSB_V1_LOAD_OK ||
        runtime.dungeon_handle == NULL || runtime.level_count != 11 || runtime.current_level != 4 ||
        runtime.party_x != 22 || runtime.party_y != 18 || runtime.party_dir != 2 ||
        runtime.game_time != 19u || runtime.party_state.PartyMapX != 22 ||
        runtime.party_state.ChampionCount != 1 ||
        strcmp(runtime.party_state.Champions[0].Name, "HALK") != 0 ||
        /* The supplied Atari MINI has ActionDefense = -10 at CHAMPION +64. */
        runtime.party_state.Champions[0].ActionDefense != 0xfff6u ||
        runtime.party_state.Champions[0].SkillTemporaryExperience[0] != 0 ||
        runtime.party_state.Champions[0].SkillExperience[0] != 17000u ||
        runtime.party_state.Champions[0].Skills[0] != 7u ||
        csb_v1_dungeon_get_current() != runtime.dungeon_handle ||
        strcmp(csb_v1_runtime_original_atari_save_source_path(&runtime), path) != 0 ||
        !csb_v1_runtime_original_atari_save_source_current(&runtime) ||
        csb_v1_atari_save_handoff_runtime_pc34_compat(&runtime, bytes, size, &info) != 0) {
        free(bytes); csb_v1_runtime_cleanup(&runtime); return 1;
    }
    {
        struct DM1_EventQueue_V1 timeline;
        struct DM1_EventQueue_V1 restored;
        struct DM1_Event_V1 event;
        uint8_t *copy;
        if (csb_v1_atari_save_decode_timeline_pc34_compat(bytes, size, &timeline) !=
                CSB_V1_ATARI_SAVE_OK ||
            timeline.eventCount != 25 || timeline.maxEvents != 436 ||
            timeline.timeline[0] != 15 ||
            timeline.events[15].map_time != UINT32_C(0x04000014) ||
            timeline.events[15].type != DM1_EVENT_UPDATE_BEHAVIOR_GROUP ||
            timeline.events[15].priority != 247 || timeline.firstUnusedIndex != 25 ||
            !check_atari_timeline_order(&timeline) ||
            !runtime_keeps_saved_events(&runtime, &timeline)) {
            free(bytes);
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        /* F0433 writes the physical EVENT array. Inactive Atari rows
         * retain their original bytes rather than fabricated PC free links. */
        copy = (uint8_t *)malloc(size);
        if (!copy) {
            free(bytes); csb_v1_runtime_cleanup(&runtime); return 1;
        }
        memcpy(copy, bytes, size);
        if (csb_v1_atari_save_patch_timeline_pc34_compat(copy, size, &timeline) !=
                CSB_V1_ATARI_SAVE_OK || memcmp(copy, bytes, size) != 0) {
            fputs("FAIL: Atari unchanged timer array must roundtrip byte-for-byte\n", stderr);
            free(copy); free(bytes); csb_v1_runtime_cleanup(&runtime); return 1;
        }
        free(copy);
        memset(&event, 0, sizeof(event));
        event.map_time = UINT32_C(0x040003e8);
        /* Native 68k EVENT.C.SoundIndex is a big-endian int16_t. */
        event.type = DM1_EVENT_PLAY_SOUND;
        event.c_cell = 0u;
        event.c_effect = CSB_V1_SOUND_SWITCH;
        if (dm1v1_event_add(&timeline, &event) != 25) {
            free(bytes);
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        copy = (uint8_t *)malloc(size);
        if (!copy) {
            free(bytes);
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        memcpy(copy, bytes, size);
        if (csb_v1_atari_save_patch_timeline_pc34_compat(copy, size, &timeline) !=
                CSB_V1_ATARI_SAVE_OK ||
            csb_v1_atari_save_decode_timeline_pc34_compat(copy, size, &restored) !=
                CSB_V1_ATARI_SAVE_OK ||
            restored.eventCount != 26 || restored.firstUnusedIndex != 26 ||
            restored.events[25].type != DM1_EVENT_PLAY_SOUND ||
            restored.events[25].c_cell != 0u ||
            restored.events[25].c_effect != CSB_V1_SOUND_SWITCH ||
            restored.events[25].map_time != event.map_time ||
            memcmp(restored.timeline, timeline.timeline,
                   (size_t)timeline.eventCount * sizeof(timeline.timeline[0])) != 0) {
            free(copy);
            free(bytes);
            csb_v1_runtime_cleanup(&runtime);
            return 1;
        }
        {
            CSB_V1_AtariSaveGameBlock2Patch patch;
            CSB_V1_PartyState party = runtime.party_state, decoded_party;
            memset(&patch, 0, sizeof(patch));
            patch.game_time = info.game_time;
            patch.random_seed = info.random_seed;
            patch.leader_hand_thing = info.leader_hand_thing;
            patch.party_x = info.party_x;
            patch.party_y = info.party_y;
            patch.party_direction = info.party_direction;
            patch.party_map_index = info.party_map_index;
            party.Champions[1] = party.Champions[0];
            party.ChampionCount = 2;
            party.LeaderIndex = 1;
            party.MagicCasterIndex = 1;
            strcpy(party.Champions[1].Title, "ABCDEFGHIJKLMNOPQRS");
            party.Champions[1].Direction = 3u;
            party.Champions[1].Cell = 1u;
            party.Champions[1].ActionDefense = 0xfff6u;
            party.Champions[1].SkillExperience[0] = 499u;
            party.Champions[1].SkillTemporaryExperience[0] = 1;
            party.Champions[1].SkillTemporaryExperience[19] = 321;
            party.Champions[1].Skills[0] = 99u; /* stale cache must not be written */
            party.Champions[1].CsbWinByte30 = 17u;
            party.Champions[1].CsbWinByte31 = 23u;
            party.Champions[1].CsbWinByte33 = -7;
            if (csb_v1_atari_save_patch_gameblock2_and_party_pc34_compat(
                    bytes, size, &patch, &party, copy, size, NULL) != CSB_V1_ATARI_SAVE_OK ||
                !native_champion_header_matches(copy, &info) ||
                csb_v1_atari_save_decode_party_pc34_compat(copy, size, &decoded_party, NULL) !=
                    CSB_V1_ATARI_SAVE_OK || decoded_party.ChampionCount != 2 ||
                decoded_party.LeaderIndex != 1 || decoded_party.MagicCasterIndex != 1 ||
                strcmp(decoded_party.Champions[1].Title, "ABCDEFGHIJKLMNOPQRS") != 0 ||
                decoded_party.Champions[1].Direction != 3u ||
                decoded_party.Champions[1].Cell != 1u ||
                decoded_party.Champions[1].ActionDefense != 0xfff6u ||
                decoded_party.Champions[1].SkillTemporaryExperience[0] != 1 ||
                decoded_party.Champions[1].SkillTemporaryExperience[19] != 321 ||
                decoded_party.Champions[1].SkillExperience[0] != 499u ||
                decoded_party.Champions[1].Skills[0] != 2u ||
                decoded_party.Champions[1].CsbWinByte30 != 17u ||
                decoded_party.Champions[1].CsbWinByte31 != 23u ||
                decoded_party.Champions[1].CsbWinByte33 != -7) {
                free(copy);
                free(bytes);
                csb_v1_runtime_cleanup(&runtime);
                return 1;
            }
        }
        {
            CSB_V1_DungeonData restored;
            CSB_V1_DungeonData native_clone = *runtime.dungeon_handle;
            CSB_V1_DungeonData *live = &native_clone;
            int square = live->level_offsets[0];
            uint8_t previous = live->raw_data[square];
            /* F0433 serializes active C04 slot indices. The runtime owns
             * packed cells, so transform a private copy before writing. */
            live->raw_data = (uint8_t *)malloc((size_t)live->raw_size);
            if (!live->raw_data) {
                free(copy); free(bytes); csb_v1_runtime_cleanup(&runtime); return 1;
            }
            memcpy(live->raw_data, runtime.dungeon_handle->raw_data,
                   (size_t)live->raw_size);
            if (csb_v1_native_groups_mark_slots_pc34(&runtime.native_groups,
                    live, runtime.current_level) != 0) {
                free(live->raw_data); free(copy); free(bytes);
                csb_v1_runtime_cleanup(&runtime); return 1;
            }
            memset(&restored, 0, sizeof(restored));
            memcpy(copy, bytes, size);
            copy[size - 1u] ^= 1u;
            if (csb_v1_atari_save_load_dungeon_pc34_compat(copy, size, &restored, NULL) !=
                    CSB_V1_ATARI_SAVE_ERR_DUNGEON_CHECKSUM ||
                csb_v1_atari_save_patch_dungeon_pc34_compat(copy, size, live) !=
                    CSB_V1_ATARI_SAVE_ERR_DUNGEON_CHECKSUM) {
                free(live->raw_data); free(copy); free(bytes);
                csb_v1_runtime_cleanup(&runtime); return 1;
            }
            memcpy(copy, bytes, size);
            if (csb_v1_atari_save_patch_dungeon_pc34_compat(copy, size, live) !=
                    CSB_V1_ATARI_SAVE_OK ||
                memcmp(copy + info.dungeon_offset, bytes + info.dungeon_offset,
                       info.dungeon_size) != 0) {
                free(live->raw_data); free(copy); free(bytes);
                csb_v1_runtime_cleanup(&runtime); return 1;
            }
            live->raw_data[square] ^= 1u;
            if (csb_v1_atari_save_patch_dungeon_pc34_compat(copy, size, live) !=
                    CSB_V1_ATARI_SAVE_OK ||
                csb_v1_atari_save_load_dungeon_pc34_compat(copy, size, &restored, NULL) !=
                    CSB_V1_ATARI_SAVE_OK || restored.raw_data[square] != live->raw_data[square]) {
                live->raw_data[square] = previous;
                csb_v1_dungeon_free(&restored);
                free(live->raw_data); free(copy); free(bytes);
                csb_v1_runtime_cleanup(&runtime); return 1;
            }
            live->raw_data[square] = previous;
            csb_v1_dungeon_free(&restored);
            free(live->raw_data);
        }
        free(copy);
    }
    free(bytes);
    csb_v1_runtime_cleanup(&runtime);
    puts("PASS: original MINI.DAT loads through Resume/runtime and direct handoff");
    return 0;
}

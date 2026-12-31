#include "csb_v1_native_active_groups_pc34_compat.h"
#include "csb_v1_atari_save_runtime_handoff_pc34_compat.h"
#include "asset_find_by_hash.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { \
    fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); \
    goto done; } } while (0)

static int synthetic(void)
{
    CSB_V1_NativeGroupTable original, captured, unchanged;
    CSB_V1_RuntimeActiveGroupState states[3];
    memset(&original, 0, sizeof(original));
    memset(states, 0, sizeof(states));
    original.capacity = 4;
    original.count = 2;
    original.records[0].slot = 2;
    original.records[0].bytes[1] = 4;
    original.records[0].bytes[12] = 0x2du;
    original.records[1].slot = 3;
    original.records[1].bytes[1] = 7; /* Removed from the live world. */
    states[0].valid = 1;
    states[0].group_thing = (uint16_t)((THING_TYPE_GROUP << 10) | 9);
    states[0].map_index = 1;
    states[0].map_x = 3;
    states[0].map_y = 4;
    states[1] = states[0];
    states[1].group_thing = (uint16_t)((THING_TYPE_GROUP << 10) | 4);
    states[1].aspect[0] = 0x80u;
    states[1].last_move_time = 0x1234u;
    CHECK(csb_v1_native_groups_capture_pc34(&original, states, 3, 1, &captured) == 0);
    CHECK(captured.count == 2 && captured.records[0].slot == 2 &&
          captured.records[0].bytes[1] == 4 &&
          captured.records[0].bytes[12] == 0xadu &&
          captured.records[0].bytes[4] == 0x34u);
    CHECK(captured.records[1].slot == 0 && captured.records[1].bytes[1] == 9);
    unchanged = captured;
    states[2] = states[1];
    CHECK(csb_v1_native_groups_capture_pc34(&original, states, 3, 1, &captured) < 0);
    CHECK(memcmp(&captured, &unchanged, sizeof(captured)) == 0);
    states[2].valid = 0;
    original.capacity = 1; /* Existing slot no longer fits. */
    CHECK(csb_v1_native_groups_capture_pc34(&original, states, 3, 1, &captured) < 0);
    return 0;
done:
    return 1;
}

static int integration(const char *source, const char *destination)
{
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_RuntimeActiveGroupState expected;
    CSB_V1_NativeGroupTable table;
    uint8_t *saved = NULL, *raw = NULL;
    size_t saved_size = 0, raw_size = 0;
    int i, ok = 0, initialized = 0;
    if (!destination || !destination[0]) return 0;
    csb_v1_runtime_init(&runtime, NULL);
    initialized = 1;
    if (csb_v1_runtime_load_game_from_path(&runtime, source) != 0 ||
        !runtime.native_groups_valid || runtime.active_group_state_count == 0 ||
        !runtime.dungeon_handle) {
        fprintf(stderr, "native integration: initial load failed\n");
        goto done;
    }
    for (i = 0; i < CSB_V1_RUNTIME_ACTIVE_GROUP_CAP; ++i)
        if (runtime.active_group_state[i].valid) break;
    if (i == CSB_V1_RUNTIME_ACTIVE_GROUP_CAP) goto done;
    runtime.active_group_state[i].delay_fleeing_from_target ^= 0x3fu;
    runtime.active_group_state[i].aspect[0] ^= 0x40u;
    expected = runtime.active_group_state[i];
    raw_size = (size_t)runtime.dungeon_handle->raw_size;
    raw = (uint8_t *)malloc(raw_size);
    if (!raw) goto done;
    memcpy(raw, runtime.dungeon_handle->raw_data, raw_size);
    if (csb_v1_runtime_write_original_atari_save_to_path(
            &runtime, source, destination) != 0 ||
        memcmp(raw, runtime.dungeon_handle->raw_data, raw_size) != 0 ||
        !asset_read_path_alloc(destination, &saved, &saved_size)) {
        fprintf(stderr, "native integration: save failed or changed live dungeon\n");
        goto done;
    }
    /* The file itself carries the changed ACTIVE_GROUP. */
    if (csb_v1_native_groups_decode_pc34(saved, saved_size, &table) != 0)
        goto done;
    for (i = 0; i < table.count; ++i)
        if ((((unsigned)table.records[i].bytes[0] << 8) |
             table.records[i].bytes[1]) == (expected.group_thing & 0x03ffu))
            break;
    if (i == (int)table.count || table.records[i].bytes[3] != expected.cells ||
        table.records[i].bytes[2] != expected.directions ||
        table.records[i].bytes[5] != expected.delay_fleeing_from_target ||
        (table.records[i].bytes[12] & 0xc0u) != (expected.aspect[0] & 0xc0u)) {
        fprintf(stderr, "native integration: saved group differs\n");
        goto done;
    }
    csb_v1_runtime_cleanup(&runtime);
    initialized = 0;
    csb_v1_runtime_init(&runtime, NULL);
    initialized = 1;
    if (csb_v1_atari_save_handoff_runtime_pc34_compat(
            &runtime, saved, saved_size, NULL) != 0) {
        fprintf(stderr, "native integration: reload failed\n");
        goto done;
    }
    for (i = 0; i < CSB_V1_RUNTIME_ACTIVE_GROUP_CAP; ++i) {
        const CSB_V1_RuntimeActiveGroupState *actual =
            &runtime.active_group_state[i];
        if (!actual->valid || actual->group_thing != expected.group_thing)
            continue;
        /* BUG0_63: F0003 calls F0194 and F0195 after a load too. The saved
         * ACTIVE_GROUP is written back to the group and started again, so
         * only the cells survive; the fleeing delay is dropped. */
        if (actual->cells != expected.cells ||
            actual->delay_fleeing_from_target != 0)
            goto done;
        ok = 1;
        break;
    }
done:
    if (initialized) csb_v1_runtime_cleanup(&runtime);
    free(saved);
    free(raw);
    remove(destination);
    return ok;
}

int main(int argc, char **argv)
{
    const char *path = getenv("FIRESTAFF_CSB_NATIVE_SAVE");
    uint8_t *bytes = NULL, *written = NULL, *before = NULL;
    size_t size = 0;
    CSB_V1_AtariSaveInfo info;
    CSB_V1_DungeonData dungeon;
    CSB_V1_NativeGroupTable table, restored, changed;
    CSB_V1_RuntimeActiveGroupState states[CSB_V1_NATIVE_GROUP_CAP];
    int loaded = 0, rc = 1;
    size_t i;
    if (argc > 1 && strcmp(argv[1], "--synthetic") == 0) return synthetic();
    if (!path || !asset_read_path_alloc(path, &bytes, &size)) return 77;
    written = (uint8_t *)malloc(size);
    CHECK(written != NULL);
    CHECK(csb_v1_atari_save_load_dungeon_pc34_compat(bytes, size, &dungeon, &info) == 0);
    loaded = 1;
    CHECK(csb_v1_native_groups_decode_pc34(bytes, size, &table) == 0);
    CHECK(table.count > 0 && table.capacity == info.item16_capacity);
    before = (uint8_t *)malloc((size_t)dungeon.raw_size);
    CHECK(before != NULL);
    memcpy(before, dungeon.raw_data, (size_t)dungeon.raw_size);
    changed = table;
    changed.records[0].slot = changed.capacity;
    CHECK(csb_v1_native_groups_restore_pc34(&changed, &dungeon, info.party_map_index,
        states, CSB_V1_NATIVE_GROUP_CAP) < 0);
    CHECK(memcmp(before, dungeon.raw_data, (size_t)dungeon.raw_size) == 0);
    CHECK(csb_v1_native_groups_restore_pc34(&table, &dungeon, info.party_map_index,
        states, CSB_V1_NATIVE_GROUP_CAP) == table.count);
    for (i = 0; i < table.count; ++i) {
        const uint8_t *p = table.records[i].bytes;
        CHECK(states[i].valid && states[i].map_index == info.party_map_index);
        CHECK((states[i].group_thing & 0x03ffu) == ((unsigned)p[0] * 256u + p[1]));
        CHECK(states[i].cells == p[3] && states[i].directions == p[2]);
        CHECK(states[i].map_x == p[10] && states[i].map_y == p[11]);
        {
            size_t creature;
            for (creature = 0; creature < 4u; ++creature)
                CHECK(states[i].aspect[creature] == (p[12u + creature] & 0xc0u));
        }
    }
    CHECK(csb_v1_native_groups_patch_pc34(bytes, size, &table, written, size) == 0);
    CHECK(csb_v1_native_groups_decode_pc34(written, size, &restored) == 0);
    CHECK(memcmp(&table, &restored, sizeof(table)) == 0);
    CHECK(memcmp(bytes + info.dungeon_offset, written + info.dungeon_offset,
                 info.dungeon_size) == 0);
    changed = table;
    changed.records[0].bytes[5] ^= 0x3fu;
    CHECK(csb_v1_native_groups_patch_pc34(bytes, size, &changed, written, size) == 0);
    CHECK(csb_v1_native_groups_decode_pc34(written, size, &restored) == 0);
    CHECK(memcmp(&changed, &restored, sizeof(changed)) == 0);
    if (table.count > 1) {
        changed.records[1].slot = changed.records[0].slot;
        CHECK(csb_v1_native_groups_patch_pc34(bytes, size, &changed, written, size) < 0);
    }
    bytes[info.initial_word_bytes + 255u] ^= 1u;
    CHECK(csb_v1_native_groups_decode_pc34(bytes, size, &restored) < 0);
    CHECK(integration(path, getenv("FIRESTAFF_CSB_NATIVE_SAVE_OUTPUT")));
    printf("PASS: %u native active groups, %u slots\n", table.count, table.capacity);
    rc = 0;
done:
    if (loaded) csb_v1_dungeon_free(&dungeon);
    free(before);
    free(written);
    free(bytes);
    return rc;
}

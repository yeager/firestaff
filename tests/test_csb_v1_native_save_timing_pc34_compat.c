/* Native GAMEBLOCK2 timing fields: ReDMCSB LOADSAVE.C F0433/F0435. */
#include "csb_v1_atari_save_runtime_handoff_pc34_compat.h"
#include "asset_find_by_hash.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "csb_v1_input_command_bridge_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { \
    fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); \
    goto done; } } while (0)

/* Decode the original word stream independently of the save API. */
static void read_timing(const unsigned char *bytes, size_t base, uint32_t *attack,
                        uint32_t *move, uint16_t *disable, uint16_t *word12,
                        uint16_t *word14)
{
    uint16_t block2[128], block3[64], key;
    size_t i;
    key = (uint16_t)((bytes[base + 58] << 8) | bytes[base + 59]);
    for (i = 0; i < 128; ++i) {
        size_t pos = base + 256 + i * 2;
        block2[i] = (uint16_t)(((bytes[pos] << 8) | bytes[pos + 1]) ^ key);
        key = (uint16_t)(key + 128 - i);
    }
    key = block2[28];
    for (i = 0; i < 64; ++i) {
        size_t pos = base + 512 + i * 2;
        block3[i] = (uint16_t)(((bytes[pos] << 8) | bytes[pos + 1]) ^ key);
        key = (uint16_t)(key + 64 - i);
    }
    *attack = ((uint32_t)block3[16] << 16) | block3[17];
    *move = ((uint32_t)block3[18] << 16) | block3[19];
    *disable = block3[20];
    *word12 = block3[21];
    *word14 = block3[22];
}

int main(void)
{
    const char *path = getenv("FIRESTAFF_CSB_TIMING_SAVE");
    const char *dest = getenv("FIRESTAFF_CSB_TIMING_OUTPUT");
    unsigned char *bytes = NULL, *written = NULL;
    size_t size = 0, written_size = 0;
    CSB_V1_AtariSaveInfo info, decoded;
    CSB_V1_RuntimeProfile runtime;
    struct GameWorld_Compat *world = NULL;
    CSB_V1_InputCommandBridgeResult bridge;
    uint32_t attack, move;
    uint16_t disable, word12, word14;
    int initialized = 0, rc = 1;
    if (!path || !dest || !asset_read_path_alloc(path, &bytes, &size)) return 77;
    CHECK(csb_v1_atari_save_decode_pc34_compat(bytes, size, &info) == 0);
    read_timing(bytes, info.initial_word_bytes, &attack, &move, &disable, &word12, &word14);
    CHECK(info.last_monster_attack_time == attack && info.last_party_move_time == move &&
          info.party_move_disable_timer == disable && info.word11712 == word12 &&
          info.word11714 == word14);
    csb_v1_runtime_init(&runtime, NULL);
    initialized = 1;
    CHECK(csb_v1_runtime_load_game_from_path(&runtime, path) == 0);
    CHECK(runtime.csbwin_last_monster_attack_time == attack &&
          runtime.csbwin_last_party_move_time == move &&
          runtime.csbwin_party_move_disable_timer == disable &&
          runtime.csbwin_word11712 == word12 && runtime.csbwin_word11714 == word14);
    runtime.csbwin_last_monster_attack_time = UINT32_C(0xfedcba98);
    runtime.csbwin_last_party_move_time = UINT32_C(0x12345678);
    world = calloc(1u, sizeof(*world));
    CHECK(world);
    csb_v1_atari_save_restore_movement_pc34_compat(&runtime, world);
    CHECK(world->disabledMovementTicks == (int16_t)disable &&
          world->projectileDisabledMovementTicks == (int16_t)word12 &&
          world->lastProjectileDisabledMovementDirection == word14);
    world->disabledMovementTicks = 3;
    world->projectileDisabledMovementTicks = 2;
    world->lastProjectileDisabledMovementDirection = runtime.party_dir & 3;
    csb_v1_atari_save_capture_movement_pc34_compat(&runtime, world);
    CHECK(csb_v1_runtime_write_original_atari_save_to_path(&runtime, path, dest) == 0);
    CHECK(asset_read_path_alloc(dest, &written, &written_size));
    CHECK(csb_v1_atari_save_decode_pc34_compat(written, written_size, &decoded) == 0);
    read_timing(written, decoded.initial_word_bytes, &attack, &move, &disable, &word12, &word14);
    CHECK(attack == UINT32_C(0xfedcba98) && move == UINT32_C(0x12345678) &&
          disable == 3u && word12 == 2u && word14 <= 3u);
    csb_v1_runtime_cleanup(&runtime);
    initialized = 0;
    csb_v1_runtime_init(&runtime, NULL);
    initialized = 1;
    CHECK(csb_v1_atari_save_handoff_runtime_pc34_compat(
              &runtime, written, written_size, NULL) == 0);
    CHECK(runtime.csbwin_last_monster_attack_time == attack &&
          runtime.csbwin_last_party_move_time == move &&
          runtime.csbwin_party_move_disable_timer == disable &&
          runtime.csbwin_word11712 == word12 && runtime.csbwin_word11714 == word14);
    memset(world, 0, sizeof(*world));
    csb_v1_atari_save_restore_movement_pc34_compat(&runtime, world);
    CHECK(world->disabledMovementTicks == 3 &&
          world->projectileDisabledMovementTicks == 2 &&
          world->lastProjectileDisabledMovementDirection == word14);
    /* The restored counters must reach the same F0380 gate used by M11. */
    memset(&bridge, 0, sizeof(bridge));
    CHECK(CSB_V1_InputCommandBridge_ProcessMenuInputPc34Compat(
              &runtime, M12_MENU_INPUT_UP, 0, 0, world->disabledMovementTicks,
              world->projectileDisabledMovementTicks,
              world->lastProjectileDisabledMovementDirection, &bridge) == 0);
    CHECK(bridge.queue_result.movementDisabledGate &&
          !bridge.queue_result.dequeued);
    memset(&bridge, 0, sizeof(bridge));
    CHECK(CSB_V1_InputCommandBridge_ProcessMenuInputPc34Compat(
              &runtime, M12_MENU_INPUT_UP, 0, 0, 0,
              world->projectileDisabledMovementTicks,
              world->lastProjectileDisabledMovementDirection, &bridge) == 0);
    CHECK(bridge.queue_result.movementDisabledGate &&
          !bridge.queue_result.dequeued);
    puts("PASS: native timing, movement gate restoration and modified save/reload");
    rc = 0;
done:
    if (initialized) csb_v1_runtime_cleanup(&runtime);
    free(world);
    free(written);
    free(bytes);
    if (dest) remove(dest);
    return rc;
}

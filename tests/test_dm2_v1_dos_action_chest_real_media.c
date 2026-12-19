#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_game_load_world_owner.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int overfull_in_memory(const char *archive, const char *save)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    uint8_t *child, *chest;
    uint8_t child_copy[32];
    uint16_t extra[8], owner, slots[8];
    int count = 0, ok = 0;
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, save)) goto done;
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    if (!candidate || dm2_v1_record_pool_record_size(5) > (int)sizeof(child_copy) ||
        !(child = dm2_v1_record_pool_address_mut(&candidate->record_pools, 0x1400)) ||
        !(chest = dm2_v1_record_pool_address_mut(&candidate->record_pools, 0x2400)) ||
        (uint16_t)(chest[2] | ((uint16_t)chest[3] << 8)) != 0x1400u ||
        (uint16_t)(child[0] | ((uint16_t)child[1] << 8)) != 0xfffeu)
        goto done;
    memcpy(child_copy, child, (size_t)dm2_v1_record_pool_record_size(5));
    for (int i = candidate->record_pools.pools[5].record_count - 1;
         i >= 0 && count < 8; --i) {
        uint16_t handle = (uint16_t)(0x1400u | (uint16_t)i);
        uint8_t *record = dm2_v1_record_pool_address_mut(
            &candidate->record_pools, (int16_t)handle);
        if (record && record[0] == 0xffu && record[1] == 0xffu)
            extra[count++] = handle;
    }
    if (count != 8) goto done;
    child[0] = (uint8_t)extra[0]; child[1] = (uint8_t)(extra[0] >> 8);
    for (int i = 0; i < 8; ++i) {
        uint16_t next = i == 7 ? 0xfffeu : extra[i + 1];
        uint8_t *record = dm2_v1_record_pool_address_mut(
            &candidate->record_pools, (int16_t)extra[i]);
        memcpy(record, child_copy, (size_t)dm2_v1_record_pool_record_size(5));
        record[0] = (uint8_t)next; record[1] = (uint8_t)(next >> 8);
    }
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        dm2_v1_runtime_set_leader_hand_object(0x1400u) != 0 ||
        dm2_v1_runtime_set_champion_inventory_object(1, 21, 0xffffu) != 0 ||
        dm2_v1_runtime_set_champion_inventory_object(3, 1, 0x2400u) != 0 ||
        !dm2_v1_runtime_activate_action_hand(3, 1) ||
        !dm2_v1_runtime_get_active_hand_chest(&owner, slots) ||
        slots[1] != extra[0] ||
        !dm2_v1_runtime_open_active_hand_chest() ||
        !dm2_v1_runtime_get_open_chest(&owner, slots) ||
        owner != 0x2400u || slots[0] != 0x1400u) goto done;
    for (int i = 1; i < 8; ++i)
        if (slots[i] != extra[i - 1]) goto done;
    if (!dm2_v1_runtime_get_active_hand_chest(&owner, slots) ||
        slots[0] != extra[7]) goto done;
    if (
        !dm2_v1_runtime_close_open_chest() ||
        !dm2_v1_runtime_get_active_hand_chest(&owner, slots) ||
        slots[0] != extra[7]) goto done;
    for (int i = 1; i < 8; ++i)
        if (slots[i] != (i == 1 ? 0x1400u : extra[i - 2])) goto done;
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    DM2_V1_BootStartupLaunch launch;
    uint16_t owner = 0xffffu, slots[8];
    char save[1024];
    int ok = 0;
    if (!archive || !*archive) return 77;
    { FILE *file = fopen(archive, "rb"); if (!file) return 77; fclose(file); }
    if (snprintf(save, sizeof(save), "%s::data/sksave2.bak", archive) >=
        (int)sizeof(save)) return 1;
    memset(&launch, 0, sizeof(launch));
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, save) ||
        !dm2_v1_boot_commit_sksave_resume_session(launch.profile)) goto done;
    /* The original save owns this chest in hero 1 slot 21. Move only the
     * in-memory session handle to that hero's action hand. */
    if (dm2_v1_runtime_set_leader_hand_object(0x1400u) != 0 ||
        dm2_v1_runtime_get_champion_inventory_object(1, 21) != 0x2400u ||
        dm2_v1_runtime_set_champion_inventory_object(1, 21, 0xffffu) != 0 ||
        dm2_v1_runtime_set_champion_inventory_object(3, 1, 0x2400u) != 0 ||
        !dm2_v1_runtime_activate_action_hand(3, 1) ||
        !dm2_v1_runtime_get_active_hand_chest(&owner, slots) ||
        owner != 0x2400u || slots[0] != 0x1400u ||
        dm2_v1_runtime_get_leader_hand_object() != 0x1400u) goto done;
    for (int i = 1; i < 8; ++i)
        if (slots[i] != 0xffffu) goto done;
    if (dm2_v1_runtime_get_open_chest(&owner, slots) ||
        !dm2_v1_runtime_open_active_hand_chest() ||
        !dm2_v1_runtime_open_active_hand_chest() ||
        !dm2_v1_runtime_get_open_chest(&owner, slots) ||
        owner != 0x2400u || slots[0] != 0x1400u ||
        dm2_v1_runtime_get_leader_hand_object() != 0x1400u) goto done;
    for (int i = 1; i < 8; ++i)
        if (slots[i] != 0xffffu) goto done;
    if (!dm2_v1_runtime_get_active_hand_chest(&owner, slots) ||
        owner != 0x2400u) goto done;
    for (int i = 0; i < 8; ++i)
        if (slots[i] != 0xffffu) goto done;
    if (!dm2_v1_runtime_close_open_chest() ||
        dm2_v1_runtime_close_open_chest() ||
        dm2_v1_runtime_get_open_chest(&owner, slots) ||
        !dm2_v1_runtime_get_active_hand_chest(&owner, slots) ||
        owner != 0x2400u || slots[0] != 0x1400u ||
        dm2_v1_runtime_get_leader_hand_object() != 0x1400u) goto done;
    if (dm2_v1_runtime_set_champion_inventory_object(3, 1, 0x2401u) != 0 ||
        dm2_v1_runtime_get_active_hand_chest(&owner, slots)) goto done;
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    if (!ok || !overfull_in_memory(archive, save)) {
        fputs("FAIL: active action-hand chest owner or overfull tail\n", stderr);
        return 1;
    }
    puts("PASS: original DOS action-hand chest owner and cursor independence");
    return 0;
}

#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    if (dm2_v1_runtime_set_champion_inventory_object(3, 1, 0x2401u) != 0 ||
        dm2_v1_runtime_get_active_hand_chest(&owner, slots)) goto done;
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    if (!ok) { fputs("FAIL: active action-hand chest owner\n", stderr); return 1; }
    puts("PASS: original DOS action-hand chest owner and cursor independence");
    return 0;
}

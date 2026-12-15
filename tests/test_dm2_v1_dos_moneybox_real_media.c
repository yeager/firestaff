#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    DM2_V1_BootStartupLaunch launch;
    char path[1024];
    uint16_t box, values[10], ids[10];
    uint8_t cls2;
    int16_t order[10], before[10], after[10];
    int passed = 0, stage = 0;

    if (!archive || !*archive) return 77;
    if (snprintf(path, sizeof(path), "%s::data/sksave2.bak", archive) >=
        (int)sizeof(path)) return 1;
    memset(&launch, 0, sizeof(launch));
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) || !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path) ||
        !dm2_v1_boot_commit_sksave_resume_session(launch.profile)) goto done;
    stage = 1;

    /* Retail backup has a moneybox in champion 3's second hand. */
    if (!dm2_v1_runtime_activate_action_hand(3, 1)) goto done;
    stage = 2;
    if (!dm2_v1_runtime_get_active_moneybox(&box, &cls2) || box != 0x2401u)
        goto done;
    stage = 3;
    if (!dm2_v1_runtime_get_active_moneybox_coins(order, before, values, ids))
        goto done;
    stage = 4;
    /* The backup contains a non-currency item. Source COUNT_BY_COIN_TYPES
     * ignores it. The cursor holds a non-currency object, so a deposit is
     * rejected without changing either owner. */
    {
        static const int16_t expected[10] = {5, 4, 3, 2, 1, 0, -1, -1, -1, -1};
        uint32_t held = dm2_v1_runtime_get_leader_hand_object();
        int total = 0;
        for (int i = 0; i < 10; ++i) {
            if (order[i] != expected[i]) goto done;
            total += before[i];
        }
        if (total == 0 && held != 0xffffu && held != 0u) {
            if (!dm2_v1_runtime_click_moneybox_slot(0) ||
                dm2_v1_runtime_get_leader_hand_object() != held ||
                !dm2_v1_runtime_get_active_moneybox_coins(order, after, values, ids))
                goto done;
            for (int i = 0; i < 10; ++i) if (after[i] != before[i]) goto done;
            passed = 1;
            goto done;
        }
    }
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    if (!passed) {
        fprintf(stderr, "FAIL: retail DOS moneybox interaction stage=%d\n", stage);
        if (stage >= 4) {
            for (int i = 0; i < 10; ++i)
                fprintf(stderr, "slot=%d order=%d count=%d\n", i, order[i], before[i]);
        }
        return 1;
    }
    puts("PASS: retail DOS moneybox ordering and rejected deposit");
    return 0;
}

/* Exercise HEAL_SELF against an authentic DOS session with a seeded wound.
 * This verifies the runtime owner, not a naturally selected hand command. */
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE1");
    DM2_V1_BootStartupLaunch launch;
    DM2_V1_EngageCommandRequest request;
    DM2_V1_EngageCommandReceipt receipt;
    DM2_V1_RuntimeSourceHeroStateReceipt before, after;
    DM2_V1_WoundRuntimeTestReceipt wound;
    FILE *media;
    int ok = 0;

#define REQUIRE(condition, message) do { \
    if (!(condition)) { fputs("FAIL: " message "\n", stderr); goto cleanup; } \
} while (0)
    if (!archive || !save) return 77;
    media = fopen(archive, "rb");
    if (!media) return 77;
    fclose(media);
    /* Archive-member paths are resolved by the boot loader. */
    if (!strstr(save, "::")) {
        media = fopen(save, "rb");
        if (!media) return 77;
        fclose(media);
    }
    memset(&launch, 0, sizeof(launch));
    memset(&request, 0, sizeof(request));
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) && launch.profile,
            "DOS launch");
    REQUIRE(dm2_v1_boot_prepare_sksave_resume_path(&launch, save) &&
            dm2_v1_boot_commit_sksave_resume_session(launch.profile),
            "DOS saved session");
    REQUIRE(dm2_v1_runtime_get_source_hero_state(0, &before) && before.cur_mp > 0,
            "hero with mana");
    REQUIRE(dm2_v1_runtime_test_live_wound(0, 10, 4, 0, &wound) &&
            dm2_v1_runtime_get_source_hero_state(0, &before) &&
            before.cur_hp > 0 && before.cur_hp < before.max_hp,
            "seed live wound");
    request.hero_alive = 1;
    request.hero_index = 0;
    request.cmd.action_id = 36;
    REQUIRE(dm2_v1_runtime_engage_command(&request, &receipt) &&
            receipt.healed_self &&
            dm2_v1_runtime_get_source_hero_state(0, &after) &&
            after.cur_hp == before.cur_hp + receipt.healed_hp &&
            after.cur_mp == before.cur_mp - receipt.heal_mp_spent &&
            receipt.healed_hp > 0 && receipt.heal_mp_spent > 0 &&
            after.cur_hp <= after.max_hp && after.cur_mp >= 0 &&
            (after.heroflag & 0x0800), "live healing and mana");
    puts("PASS: HEAL_SELF updates authentic DOS hero HP and mana");
    ok = 1;
cleanup:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}

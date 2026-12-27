/* Exercise the runtime speed owner with an explicitly constructed command
 * against an authentic DOS session. This does not prove a natural hand slot. */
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
    uint8_t before, after;
    int ok = 0;
    FILE *media;

#define REQUIRE(condition, message) do { \
    if (!(condition)) { fputs("FAIL: " message "\n", stderr); goto cleanup; } \
} while (0)
    if (!archive || !save) return 77;
    media = fopen(archive, "rb");
    if (!media) return 77;
    fclose(media);
    memset(&launch, 0, sizeof(launch));
    memset(&request, 0, sizeof(request));
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) && launch.profile,
            "DOS launch");
    REQUIRE(dm2_v1_boot_prepare_sksave_resume_path(&launch, save) &&
            dm2_v1_boot_commit_sksave_resume_session(launch.profile),
            "DOS saved session");
    REQUIRE(dm2_v1_runtime_get_source_aura_of_speed(&before), "speed owner");
    request.hero_alive = 1;
    request.hero_hp = 1;
    request.cmd.action_id = 9;
    request.cmd.delay = 1;
    REQUIRE(dm2_v1_runtime_engage_command(&request, &receipt) &&
            receipt.healed_party && receipt.cooldown_applied == 32 &&
            dm2_v1_runtime_get_source_aura_of_speed(&after) &&
            after == (before > 223 ? 255 : before + 32), "speed increment");
    request.cmd.delay = 250;
    REQUIRE(dm2_v1_runtime_engage_command(&request, &receipt) &&
            dm2_v1_runtime_get_source_aura_of_speed(&after) && after == 255,
            "speed saturation");
    dm2_v1_runtime_tick();
    REQUIRE(dm2_v1_runtime_get_source_aura_of_speed(&after) && after == 254,
            "source tick consumes speed");
    puts("PASS: seeded command updates authentic session speed, saturates and ticks");
    ok = 1;
cleanup:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}

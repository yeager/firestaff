/* Exercise the source MANA_GAIN owner in an authentic DOS session.
 * The constructed command does not establish a natural hand slot. */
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
    FILE *media;
    int ok = 0;

#define REQUIRE(condition, message) do { \
    if (!(condition)) { fputs("FAIL: " message "\n", stderr); goto cleanup; } \
} while (0)
    if (!archive || !save) return 77;
    media = fopen(archive, "rb");
    if (!media) return 77;
    fclose(media);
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
    /* Retail rows omit WHERE and damage type. The hand dispatcher must
     * accept these optional fields as zero. */
    {
        const int rows[][3] = {{16, 0, 80}, {16, 36, 40}, {21, 43, 30}};
        const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(launch.profile);
        DM2_V1_CmdstrEntryReceipt field;
        for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
            REQUIRE(dm2_v1_query_cmdstr_entry_receipt(loader, rows[i][0],
                    rows[i][1], 8, 2, &field) && field.found && field.value == 11,
                    "retail MANA_GAIN action");
            REQUIRE(dm2_v1_query_cmdstr_entry_receipt(loader, rows[i][0],
                    rows[i][1], 8, 5, &field) && field.found &&
                    field.value == rows[i][2], "retail MANA_GAIN delay");
            REQUIRE(!dm2_v1_query_cmdstr_entry_receipt(loader, rows[i][0],
                    rows[i][1], 8, 17, &field) || !field.found,
                    "retail MANA_GAIN has no WHERE");
        }
    }
    REQUIRE(dm2_v1_runtime_get_source_mana_gain(&before), "mana owner");
    request.hero_alive = 1;
    request.hero_hp = 1;
    request.cmd.action_id = 11;
    request.cmd.delay = 17;
    REQUIRE(dm2_v1_runtime_engage_command(&request, &receipt) &&
            receipt.mana_gained &&
            dm2_v1_runtime_get_source_mana_gain(&after) &&
            after == (before > 183 ? 200 : before + 17), "mana gain");
    request.cmd.delay = 250;
    REQUIRE(dm2_v1_runtime_engage_command(&request, &receipt) &&
            dm2_v1_runtime_get_source_mana_gain(&after) && after == 200,
            "mana cap");
    dm2_v1_runtime_tick();
    REQUIRE(dm2_v1_runtime_get_source_mana_gain(&after) && after == 199,
            "source tick consumes mana gain");
    puts("PASS: MANA_GAIN updates the DOS source byte, caps and ticks");
    ok = 1;
cleanup:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}

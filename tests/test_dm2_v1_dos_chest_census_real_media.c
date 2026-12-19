#include "dm2_v1_asset_loader.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_sksave_game_load_owner.h"
#include "dm2_v1_skproject_core.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* SKWINDOS/dm2byc.cpp:1147-1163 classifies a DB9/type-zero record as a
 * chest only when GDAT container text field 0x40 has no moneybox list. */
int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    const DM2_V1_SksaveGameLoadOwner *source;
    const uint8_t *chest, *child;
    DM2_V1_BootStartupLaunch launch;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    char path[1024];
    uint16_t data_index = 0xffffu;
    uint8_t cls2 = 0xffu;
    int ok = 0, moneybox;

    if (!archive || !*archive) return 77;
    {
        FILE *media = fopen(archive, "rb");
        if (!media) return 77;
        fclose(media);
    }
    if (snprintf(path, sizeof(path), "%s::data/sksave2.bak", archive) >=
        (int)sizeof(path)) return 1;
    memset(&launch, 0, sizeof(launch));
    memset(&cls2_receipt, 0, sizeof(cls2_receipt));
    if (!dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, path)) goto done;
    source = launch.profile->sksave_game_load_source;
    if (!source || source->state.champion_count <= 1 ||
        source->heroes[1].item[21] != 0x2400 ||
        !(chest = dm2_v1_record_pool_address(&source->record_pools, 0x2400)) ||
        !(child = dm2_v1_record_pool_address(&source->record_pools, 0x1400)) ||
        (chest[4] & 0x06u) != 0u ||
        (uint16_t)(chest[2] | ((uint16_t)chest[3] << 8)) != 0x1400u ||
        (uint16_t)(child[0] | ((uint16_t)child[1] << 8)) != 0xfffeu ||
        !dm2_v1_skproject_query_cls2_from_record(
            0x2400, &source->record_pools, &cls2, &cls2_receipt) ||
        cls2 != 3u) goto done;
    moneybox = dm2_v1_query_gdat_entry_data_index(
        dm2_v1_boot_asset_loader(launch.profile), 0x14, cls2, 5, 0x40,
        &data_index) && data_index != 0xffffu;
    if (moneybox) goto done;
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    if (!ok) {
        fputs("FAIL: authentic DOS backup chest census\n", stderr);
        return 1;
    }
    puts("PASS: authentic DOS backup chest owner, child and GDAT class");
    return 0;
}

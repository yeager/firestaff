#include "dm2_v1_boot.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_spell.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t db8_hash(const DM2_V1_RecordPoolSet *pools)
{
    const DM2_V1_RecordPool *pool = &pools->pools[8];
    uint32_t hash = 2166136261u;
    int count = pool->record_count + pool->extension_count;
    for (int i = 0; i < count * pool->record_size; ++i) {
        hash ^= pool->bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    char save[1024];
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeSpellCastReceipt cast = {0};
    DM2_V1_RuntimeSpellFailureGdatReceipt image = {0};
    DM2_V1_RuntimeSourceHeroStateReceipt hero = {0};
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    uint8_t runes[4] = {DM2_RUNE_YA, DM2_RUNE_YA, DM2_RUNE_BRO, 0};
    uint8_t after[4] = {0};
    int rune_count = 0, ok = 0;
    uint32_t before_hash;

    if (!archive || !*archive) return 77;
    if (snprintf(save, sizeof(save), "%s::data/sksave1.dat", archive) >=
            (int)sizeof(save) ||
        !dm2_v1_boot_startup_launch_alloc(archive, &launch) ||
        !launch.profile ||
        !dm2_v1_boot_prepare_sksave_resume_path(&launch, save)) goto done;
    candidate = launch.profile->game_load_runtime_session_candidate;
    if (!candidate || candidate->party.heros_in_party < 1 ||
        candidate->party.hero[0].curHP <= 0) goto done;
    /* The source table's 0x00667000 row is a potion spell (w6=0x30c1).
     * Strengthen only this private SKSAVE1 candidate to reach the no-flask
     * execution gate; the baseline save and archive are untouched. */
    candidate->party.hero[0].curMP = 999;
    candidate->party.hero[0].maxMP = 999;
    for (int major = 0; major < 5; ++major)
        for (int minor = 0; minor < 4; ++minor)
            candidate->party.hero[0].skill[major][minor] = 1000000;
    candidate->party.hero[0].item[0] = -1;
    candidate->party.hero[0].item[1] = -1;
    candidate->leader_hand_record = -1;
    if (!dm2_v1_boot_commit_sksave_resume_session(launch.profile) ||
        !dm2_v1_runtime_enter_spell_mode(0, 0) ||
        !dm2_v1_runtime_set_spell_runes(0, runes, 3) ||
        !dm2_v1_runtime_get_source_hero_state(0, &hero) ||
        hero.cur_mp != 999 ||
        !dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) || !dungeon || !loader ||
        !pools) goto done;
    before_hash = db8_hash(pools);
    if (!dm2_v1_runtime_cast_spell_player(0, -1, &cast) ||
        !dm2_v1_runtime_get_spell_runes(0, after, 4, &rune_count) ||
        !dm2_v1_runtime_last_spell_failure_gdat_receipt(&image) ||
        !image.valid || !image.no_draw || !image.source_bound ||
        image.category != DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
        image.entry_index != 5 || image.image_field != 0x0b ||
        image.destination_rect != 0x5c ||
        !image.decoded_pixels_hash || !image.palette_hash ||
        !image.identity_hash ||
        !cast.cast.valid || cast.cast.cast_success ||
        cast.cast.failure_class != 0x30 ||
        dm2_v1_runtime_last_spell_failure_class() != 0x30 ||
        rune_count != 3 || memcmp(after, runes, 3) != 0 ||
        dm2_v1_runtime_get_champion_inventory_object(0, 0) != 0u ||
        dm2_v1_runtime_get_champion_inventory_object(0, 1) != 0u ||
        dm2_v1_runtime_get_leader_hand_object() != 0xffffu ||
        db8_hash(pools) != before_hash) goto done;
    ok = 1;
done:
    if (!ok) fprintf(stderr, "FAIL: DOS SKSAVE1 potion no-flask gate\n");
    dm2_v1_boot_startup_launch_cleanup(&launch);
    if (ok) puts("PASS: DOS SKSAVE1 potion failure class 0x30 retains runes and DB8");
    return ok ? 0 : 1;
}

/* Real-media admission proof for the private CAII prerequisite owner. */
#include "dm2_v1_boot.h"
#include "dm2_v1_caii_source_owner.h"
#include "dm2_v1_creature.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* SKWINSPX/src/v4/skcore.cpp::getAIName labels AI 12 TRADING TABLE. */
#define DM2_DOS_AI_TRADING_TABLE 12

typedef struct {
    int merchants;
    int map[32];
    int x[32];
    int y[32];
    int tables;
    int table_map[32];
    int table_x[32];
    int table_y[32];
} MerchantCensus;

static int scan_merchant(void *context, uint16_t thing, int type, int index,
                         const uint8_t *record, int record_size,
                         int level, int x, int y)
{
    MerchantCensus *census = (MerchantCensus *)context;
    (void)thing;
    (void)index;
    if (!census || !record || type != 4 || record_size < 5)
        return 0;
    if (record[4] == DM2_AI_MERCHANT) {
        if (census->merchants < 32) {
            census->map[census->merchants] = level;
            census->x[census->merchants] = x;
            census->y[census->merchants] = y;
        }
        ++census->merchants;
    } else if (record[4] == DM2_DOS_AI_TRADING_TABLE) {
        if (census->tables < 32) {
            census->table_map[census->tables] = level;
            census->table_x[census->tables] = x;
            census->table_y[census->tables] = y;
        }
        ++census->tables;
    }
    return 0;
}

static int census_merchants(const DM2_V1_DungeonData *dungeon,
                            MerchantCensus *out)
{
    MerchantCensus census;
    memset(&census, 0, sizeof(census));
    if (!dungeon || !out) return 0;
    for (int level = 0; level < dungeon->level_count; ++level) {
        for (int y = 0; y < dungeon->level_heights[level]; ++y) {
            for (int x = 0; x < dungeon->level_widths[level]; ++x) {
                if (dm2_v1_dungeon_walk_square_things(
                        dungeon, level, x, y, 256, scan_merchant, &census) < 0)
                    return 0;
            }
        }
    }
    *out = census;
    return 1;
}

int main(void)
{
    DM2_V1_BootProfile profile;
    DM2_V1_CaiiSourceOwner owner;
    const DM2_V1_DungeonData *dungeon;
    const DM2_V1_AssetLoader *loader;
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
    int comparable = 0;
    int distinct = 0;
    uint8_t previous = 0xffu;
    MerchantCensus merchants;

    if (!archive || !archive[0]) {
        puts("SKIP: FIRESTAFF_DM2_DOS_ARCHIVE is not configured");
        return 0;
    }
    dm2_v1_boot_profile_init(&profile);
    /* CAII retains only data admitted through the selected original ZIP.
     * Its private DB4/GDAT source state must never require a loose install. */
    if (dm2_v1_boot_scan_assets(&profile, archive) != 0 ||
        dm2_v1_boot_enter_game(&profile) != 0) {
        fputs("FAIL: canonical DM2 profile unavailable\n", stderr); return 1;
    }
    dungeon = (const DM2_V1_DungeonData *)profile.dungeon_data;
    loader = dm2_v1_boot_asset_loader(&profile);
    if (!census_merchants(dungeon, &merchants)) {
        fputs("FAIL: could not census authentic DM2 merchant records\n", stderr);
        dm2_v1_boot_cleanup(&profile);
        return 1;
    }
    if (!dungeon || !loader || !dm2_v1_caii_source_owner_init(&owner, loader, dungeon) ||
        !owner.valid || !owner.slots_unowned || owner.source_hash == 0u ||
        owner.db4_record_count != (uint16_t)dungeon->thing_type_counts[4] ||
        owner.creature_binding_count == 0u || owner.ai_row_count != DM2_V1_SOURCE_AI_TABLE_SIZE) {
        fputs("FAIL: CAII source owner did not retain admitted source state\n", stderr);
        dm2_v1_caii_source_owner_free(&owner); dm2_v1_boot_cleanup(&profile); return 1;
    }
    for (int i = 0; i < DM2_CREATURE_TYPE_COUNT; ++i) {
        const DM2_AIDefinition *a = NULL, *b = NULL;
        if (dm2_v1_caii_source_owner_ai_spec_def(&owner, i, &a)) {
            if (!dm2_v1_creature_ai_spec_def(i, &b) || !a || !b ||
                a->w0AIFlags != b->w0AIFlags || a->BaseHP != b->BaseHP ||
                a->Defense != b->Defense) {
                fputs("FAIL: private AI row diverges from admitted GDAT route\n", stderr);
                dm2_v1_caii_source_owner_free(&owner); dm2_v1_boot_cleanup(&profile); return 1;
            }
            ++comparable;
        }
    }
    for (uint16_t i = 0u; i < owner.db4_record_count; ++i) {
        uint8_t type = 0u;
        if (!dm2_v1_caii_source_owner_db4_type(&owner, i, &type)) {
            fputs("FAIL: private DB4 source copy is incomplete\n", stderr);
            dm2_v1_caii_source_owner_free(&owner); dm2_v1_boot_cleanup(&profile); return 1;
        }
        if (type != previous) { ++distinct; previous = type; }
    }
    if (comparable == 0 || distinct == 0 ||
        dm2_v1_caii_source_owner_db4_type(&owner, owner.db4_record_count, &previous)) {
        fputs("FAIL: CAII source owner query bounds are not fail-closed\n", stderr);
        dm2_v1_caii_source_owner_free(&owner); dm2_v1_boot_cleanup(&profile); return 1;
    }
    printf("PASS: private CAII owner rows=%u bindings=%u DB4=%u hash=%08x\n",
           owner.ai_row_count, owner.creature_binding_count, owner.db4_record_count,
           owner.source_hash);
    if (merchants.merchants) {
        printf("DM2 DOS merchant census: %d AI-33 records\n",
               merchants.merchants);
        for (int i = 0; i < merchants.merchants && i < 32; ++i)
            printf("  merchant %d: map=%d tile=(%d,%d)\n", i + 1,
                   merchants.map[i], merchants.x[i], merchants.y[i]);
    } else {
        puts("DM2 DOS merchant census: no AI-33 creatures in admitted static map chains");
    }
    if (merchants.tables) {
        printf("DM2 DOS trading-table census: %d AI-12 records\n",
               merchants.tables);
        for (int i = 0; i < merchants.tables && i < 32; ++i)
            printf("  table %d: map=%d tile=(%d,%d)\n", i + 1,
                   merchants.table_map[i], merchants.table_x[i],
                   merchants.table_y[i]);
    } else {
        puts("DM2 DOS trading-table census: no AI-12 records in admitted static map chains");
    }
    dm2_v1_caii_source_owner_free(&owner);
    dm2_v1_boot_cleanup(&profile);
    return 0;
}

/* ReDMCSB PROJEXPL.C F0220:813-819 draws attack on every C25,
 * including smoke and poison clouds on empty squares. */
#include "csb_v1_runtime_pc34_compat.h"
#include "memory_combat_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int check_explosion_rng(int type)
{
    static CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    unsigned char raw[16];
    struct ExplosionCreateInput_Compat input;
    struct TimelineEvent_Compat first;
    struct DM1_Event_V1 event;
    struct RngState_Compat expected = {1};
    int slot = -1;
    int ok = 1;

    memset(raw, 0x20, sizeof(raw)); /* Empty corridor squares. */
    memset(&dungeon, 0, sizeof(dungeon));
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.square_bytes = 1;
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 3;
    dungeon.level_heights[0] = 3;

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.variant_id = CSB_V1_VARIANT_ST20_EN;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 1;
    profile.party_x = profile.party_y = 2;

    memset(&input, 0, sizeof(input));
    input.explosionType = type;
    input.attack = 96;
    input.mapX = input.mapY = 1;
    input.cell = EXPLOSION_CELL_CENTERED;
    input.centered = 1;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = -1;
    input.creatorProjectileSlot = -1;
    if (!F0821_EXPLOSION_Create_Compat(&input, &profile.explosions, &slot, &first)) {
        ok = 0;
        goto done;
    }
    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_EXPLOSION;
    event.map_time = DM1_MAP_TIME_MAKE(0, first.fireAtTick);
    event.priority = (unsigned char)slot;
    event.b_mapX = (unsigned char)first.mapX;
    event.b_mapY = (unsigned char)first.mapY;
    event.c_cell = (unsigned char)first.cell;
    event.c_effect = (unsigned char)first.aux1;
    if (csb_v1_runtime_add_timeline_event(&profile, &event) < 0) {
        ok = 0;
        goto done;
    }
    profile.game_time = first.fireAtTick;
    profile.timeline_queue.gameTick = profile.game_time;
    for (int tick = 0; tick < 2; ++tick) {
        if (csb_v1_runtime_tick_v1(&profile) != 1) {
            ok = 0;
            break;
        }
        /* F0220 uses RANDOM(2) for poison and RANDOM((96 >> 1) + 1)
         * for smoke. Each draw must advance the shared source stream. */
        (void)F0732_COMBAT_RngRandom_Compat(&expected,
            type == C007_EXPLOSION_POISON_CLOUD ? 2 : 49);
        if (profile.csbwin_random_seed != expected.seed ||
            profile.explosions.count != 1) {
            fprintf(stderr, "type %d tick %d seed %u expected %u count %d\n",
                type, tick, profile.csbwin_random_seed, expected.seed,
                profile.explosions.count);
            ok = 0;
        }
    }

done:
    profile.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&profile);
    return ok;
}

int main(void)
{
    int ok = check_explosion_rng(C040_EXPLOSION_SMOKE);
    ok &= check_explosion_rng(C007_EXPLOSION_POISON_CLOUD);
    return !ok;
}

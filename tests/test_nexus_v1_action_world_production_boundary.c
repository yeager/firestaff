#include "nexus_v1_action_timer.h"
#include "nexus_v1_engine.h"
#include "nexus_v1_game.h"
#include "nexus_v1_mechanics.h"
#include "nexus_v1_doors.h"
#include "nexus_v1_squares.h"
#include "nexus_v1_traps.h"
#include "nexus_v1_projectiles.h"
#include "nexus_v1_movement.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    Nexus_V1_Engine engine;
    Nexus_MechanicsState mechanics;
    Nexus_ActionTimers timers;
    Nexus_DoorManager doors;
    Nexus_V1_TrapManager traps;
    Nexus_ProjectileManager projectiles;
    Nexus_V1_Trap trap;

    if (nexus_v1_action_semantics_proven() != 0) {
        fprintf(stderr,
                "FAIL: un-captured Saturn action semantics opened production dispatch\n");
        return 1;
    }

    /* A retail source identity alone is not an action receipt. Basic
     * movement has Ymir evidence, but it must wait for a loaded DGN and a
     * placed party pose before consuming commands or advancing ticks. */
    memset(&engine, 0, sizeof(engine));
    memset(&mechanics, 0, sizeof(mechanics));
    engine.source = NEXUS_SRC_ISO;
    nexus_mechanics_init(&mechanics, 7, 9, 0);
    mechanics.map_index = 1;
    if (nexus_mechanics_push_command(&mechanics, NEXUS_CMD_FORWARD) != 0 ||
        nexus_mechanics_tick(&mechanics, &engine) != 0 ||
        mechanics.party_x != 7 || mechanics.party_y != 9 ||
        mechanics.party_dir != 0 ||
        mechanics.total_ticks != 0 || mechanics.input_count != 1) {
        fprintf(stderr,
                "FAIL: retail movement consumed input before DGN startup\n");
        return 1;
    }

    engine.current_level.width = NEXUS_MAX_MAP_SIZE;
    engine.current_level.height = NEXUS_MAX_MAP_SIZE;
    engine.level_loaded = 1;
    /* A loaded map alone cannot authorize retail movement. An unbound
     * command is consumed without advancing the simulation. */
    if (nexus_mechanics_tick(&mechanics, &engine) != 0 ||
        mechanics.total_ticks != 0 || mechanics.input_count != 0 ||
        mechanics.party_x != 7 || mechanics.party_y != 9) {
        fprintf(stderr, "FAIL: unbound retail movement escaped pose gate\n");
        return 1;
    }

    mechanics.party_x = -1;
    mechanics.party_y = -1;
    if (nexus_mechanics_push_command(&mechanics, NEXUS_CMD_TURN_LEFT) != 0 ||
        nexus_mechanics_tick(&mechanics, &engine) != 0 ||
        mechanics.party_x != -1 || mechanics.party_y != -1 ||
        mechanics.party_dir != 0 ||
        mechanics.total_ticks != 0 || mechanics.input_count != 1) {
        fprintf(stderr,
                "FAIL: retail movement consumed input without party placement\n");
        return 1;
    }

    /* Unit-test the binding boundary with a neutral placement. Original
     * movement and collision evidence is checked by the real-media tests. */
    {
        const uint8_t placement[16] = {0, 7, 0, 9};
        mechanics.party_x = 7;
        mechanics.party_y = 9;
        nexus_v1_game_sync_pose(&engine.game, 1, 7, 9, 0);
        if (!nexus_v1_game_bind_saturn_pose(&engine.game, placement, 16, 0, 0x8000)) {
            fprintf(stderr, "FAIL: could not bind unit-test pose\n");
            return 1;
        }
    }
    (void)nexus_mechanics_tick(&mechanics, &engine);
    if (engine.game.saturn_live_heading == 0x8000 ||
        mechanics.total_ticks != 1 || mechanics.input_count != 0) {
        fprintf(stderr, "FAIL: bound retail turn did not advance\n");
        return 1;
    }

    if (nexus_mechanics_push_command(&mechanics, NEXUS_CMD_INTERACT) != 0 ||
        nexus_mechanics_tick(&mechanics, &engine) != 0 ||
        mechanics.total_ticks != 1 || mechanics.input_count != 0) {
        fprintf(stderr, "FAIL: unsupported retail Nexus action escaped the Saturn receipt gate\n");
        return 1;
    }

    /* Production adapters deliberately preserve caller-owned state.  Give
     * their no-mutation contract a deterministic baseline on every ABI. */
    memset(&timers, 0, sizeof(timers));
    memset(&doors, 0, sizeof(doors));
    memset(&traps, 0, sizeof(traps));
    memset(&projectiles, 0, sizeof(projectiles));
    nexus_v1_action_timers_init(&timers);
    nexus_v1_action_start_cooldown(&timers, 0, 24, NULL);
    nexus_v1_action_timers_tick(&timers);
    if (timers.cooldown[0] != 0 || nexus_v1_action_remaining(&timers, 0) != 0) {
        fprintf(stderr, "FAIL: production action route mutated timer state\n");
        return 1;
    }

    nexus_v1_door_manager_init(&doors);
    if (nexus_v1_door_register(&doors, 1, 2, 0, 0, -1, 0, 0) != -1) {
        fprintf(stderr, "FAIL: production door route opened dispatch\n");
        return 1;
    }

    nexus_v1_trap_manager_init(&traps);
    memset(&trap, 0, sizeof(trap));
    trap.kind = NEXUS_TRAP_PRESSURE_PLATE;
    trap.armed = 1;
    if (nexus_v1_trap_add(&traps, &trap) != 0 ||
        nexus_v1_trap_find(&traps, 0, 0, 0) != NULL) {
        fprintf(stderr, "FAIL: production trap route mutated state\n");
        return 1;
    }

    nexus_v1_projectiles_init(&projectiles);
    if (nexus_v1_projectile_spawn(&projectiles, NEXUS_PROJ_FIREBALL,
                                  1, 2, 0, 10, 2, 0) != -1 ||
        nexus_v1_projectile_count(&projectiles) != 0) {
        fprintf(stderr, "FAIL: production projectile route mutated state\n");
        return 1;
    }

    puts("PASS: production Nexus action/world boundary remains fail-closed");
    return 0;
}

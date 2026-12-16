/*
 * firestaff_theron_v1_teleporter_chain_probe.c
 *
 * Theron's Quest V1 Phase 5 — Focused probe: teleporter chain resolution.
 *
 * Mechanic: TQ teleporter squares link to objects; if target is itself a
 * teleporter, the chain continues up to THERON_TELEPORTER_CHAIN_MAX (100).
 * The party should end up at the non-teleporter endpoint.
 *
 * Source: movement_features.md — ReDMCSB MOVESENS.C:475-537
 *         THQUEST.ASM T600 — map transitions
 *
 * Compile: gcc -o probe probes/theron/firestaff_theron_v1_teleporter_chain_probe.c \
 *            -I include -L build -lfirestaff_theron -lm -Wall -O2
 * Run:     ./probe
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "theron_v1_world.h"
#include "theron_v1_mechanics.h"
#include "theron_v1_boot.h"
#include "theron_v1_combat.h"

/* ── Minimal test world ───────────────────────────────────────────── */
static void init_world_with_teleporter_chain(
    Theron_V1_World *world,
    int tp0_x, int tp0_y,   /* entry teleporter */
    int tp1_x, int tp1_y,   /* intermediate */
    int dest_x, int dest_y  /* final non-teleporter target */
)
{
    memset(world, 0, sizeof(*world));
    world->current_level = 0;

    /* Level 0 — 8x8 grid, all floor except our teleporter chain */
    Theron_V1_Level *lvl = &world->levels[0][0];
    lvl->width  = 8;
    lvl->height = 8;
    lvl->level_index = 0;
    memset(lvl->squares, THERON_SQUARE_FLOOR, sizeof(lvl->squares));

    /* Place entry teleporter at tp0 */
    lvl->squares[tp0_y][tp0_x] = THERON_SQUARE_TELEPORTER;

    /* Objects: teleporter chain objects */
    world->object_count = 3;
    world->objects[0].id       = 10;
    world->objects[0].type     = THERON_OBJTYPE_TELEPORTER;
    world->objects[0].x        = tp0_x;
    world->objects[0].y        = tp0_y;
    world->objects[0].level    = 0;
    world->objects[0].linked_id = 11;   /* points to intermediate */

    world->objects[1].id       = 11;
    world->objects[1].type     = THERON_OBJTYPE_TELEPORTER;
    world->objects[1].x        = tp1_x;
    world->objects[1].y        = tp1_y;
    world->objects[1].level    = 0;
    world->objects[1].linked_id = 12;  /* points to final destination */

    world->objects[2].id       = 12;
    world->objects[2].type     = THERON_OBJTYPE_CHEST;  /* non-teleporter endpoint */
    world->objects[2].x        = dest_x;
    world->objects[2].y       = dest_y;
    world->objects[2].level   = 0;

    /* Party starts at teleporter entry square */
    world->party.leader_x = tp0_x;
    world->party.leader_y = tp0_y;
    world->party.leader_dir = 0;
    world->party.champion_count = 1;
    world->party.active_slot = 0;
    world->party.champions[0].alive = 1;
    world->party.champions[0].health = 50;
}

/* ── Test helper ────────────────────────────────────────────────────── */
static int probe_ok = 1;

static void check_int(const char *label, int got, int want)
{
    if (got != want) {
        fprintf(stderr, "FAIL %s: got %d want %d\n", label, got, want);
        probe_ok = 0;
    }
}

int main(void)
{
    printf("=== Theron V1 — Teleporter Chain Resolution Probe ===\n\n");

    /* ── Test 1: Two-teleporter chain → final non-teleporter ── */
    {
        Theron_V1_World world;
        init_world_with_teleporter_chain(&world, 3, 3, 5, 5, 7, 7);

        printf("[test:two-hop-chain]\n");
        printf("tp0=(3,3) → tp1=(5,5) → dest=(7,7) endpoint\n");

        int r = theron_v1_teleporter_resolve(&world, 3, 3);

        printf("resolve returned=%d transition_pending=%d\n", r, world.transition_pending);
        printf("party leader pos=(%d,%d)\n", world.party.leader_x, world.party.leader_y);
        printf("spawn pos=(%d,%d) level=%d type=%d\n",
               world.transition_spawn_x, world.transition_spawn_y,
               world.transition_target_level, world.transition_type);

        check_int("resolve returned 0", r, 0);
        check_int("transition pending", world.transition_pending, 1);
        check_int("transition type TELEPORTER", world.transition_type, THERON_TRANSITION_TELEPORTER);
        check_int("spawn x at dest", world.transition_spawn_x, 7);
        check_int("spawn y at dest", world.transition_spawn_y, 7);
        check_int("target level = 0", world.transition_target_level, 0);
        check_int("party leader x updated", world.party.leader_x, 7);
        check_int("party leader y updated", world.party.leader_y, 7);
    }

    printf("\n");

    /* ── Test 2: Dead-end teleporter (no linked target) ── */
    {
        Theron_V1_World world;
        memset(&world, 0, sizeof(world));
        world.current_level = 0;

        Theron_V1_Level *lvl = &world.levels[0][0];
        lvl->width = lvl->height = 4;
        memset(lvl->squares, THERON_SQUARE_FLOOR, sizeof(lvl->squares));
        lvl->squares[1][1] = THERON_SQUARE_TELEPORTER;

        world.object_count = 1;
        world.objects[0].id = 99;
        world.objects[0].type = THERON_OBJTYPE_TELEPORTER;
        world.objects[0].x = 1;
        world.objects[0].y = 1;
        world.objects[0].level = 0;
        world.objects[0].linked_id = 999; /* no matching object */

        world.party.leader_x = 1;
        world.party.leader_y = 1;

        printf("[test:dead-end-teleporter]\n");
        int r = theron_v1_teleporter_resolve(&world, 1, 1);
        printf("resolve returned=%d party at=(%d,%d) spawn=(%d,%d)\n",
               r, world.party.leader_x, world.party.leader_y,
               world.transition_spawn_x, world.transition_spawn_y);

        /* Missing object records must not become a successful transition. */
        check_int("resolve rejected missing target", r, -1);
        check_int("party stays at teleporter x", world.party.leader_x, 1);
        check_int("party stays at teleporter y", world.party.leader_y, 1);
        check_int("transition remains clear", world.transition_pending, 0);
    }

    printf("\n");

    /* ── Test 4: Teleporter cycle fallback -> return to source square ── */
    {
        Theron_V1_World world;
        memset(&world, 0, sizeof(world));
        world.current_level = 0;

        Theron_V1_Level *lvl = &world.levels[0][0];
        lvl->width = lvl->height = 8;
        memset(lvl->squares, THERON_SQUARE_FLOOR, sizeof(lvl->squares));
        lvl->squares[3][3] = THERON_SQUARE_TELEPORTER;

        /* 2-cycle teleporter chain: (3,3)->(4,3)->(3,3) */
        world.object_count = 2;
        world.objects[0].id        = 101;
        world.objects[0].type      = THERON_OBJTYPE_TELEPORTER;
        world.objects[0].x         = 3;
        world.objects[0].y         = 3;
        world.objects[0].level     = 0;
        world.objects[0].linked_id = 102;

        world.objects[1].id        = 102;
        world.objects[1].type      = THERON_OBJTYPE_TELEPORTER;
        world.objects[1].x         = 4;
        world.objects[1].y         = 3;
        world.objects[1].level     = 0;
        world.objects[1].linked_id = 101;

        world.party.leader_x    = 3;
        world.party.leader_y    = 3;
        world.party.leader_dir  = THERON_DIR_EAST;
        world.party.active_slot = 1;
        world.party.champion_count = 2;
        world.party.champions[1].alive = 1;
        world.party.champions[1].health = 41;
        world.party.champions[1].wounds = THERON_WOUND_HEAD;
        world.party.levitating = 0;

        /* ensure previous state does not leak into return state */
        world.transition_type = THERON_TRANSITION_EXIT;
        world.transition_pending = 0;
        world.transition_target_level = 2;
        world.transition_spawn_x = 99;
        world.transition_spawn_y = 99;

        printf("[test:cycle-return-path]\n");
        int r = theron_v1_teleporter_resolve(&world, 3, 3);
        printf("resolve returned=%d transition_pending=%d type=%d party dir=%d health=%d wounds=%d\n",
               r,
               world.transition_pending,
               world.transition_type,
               world.party.leader_dir,
               world.party.champions[1].health,
               world.party.champions[1].wounds);

        /*
         * A cycle has no terminal non-teleporter destination, so the
         * resolver must reject it and keep party/transition state intact.
         */
        check_int("cycle rejected", r, -1);
        check_int("transition remains clear", world.transition_pending, 0);
        check_int("transition type unchanged", world.transition_type,
                 THERON_TRANSITION_EXIT);
        check_int("return path spawn unchanged x", world.transition_spawn_x, 99);
        check_int("return path spawn unchanged y", world.transition_spawn_y, 99);
        check_int("return path party x", world.party.leader_x, 3);
        check_int("return path party y", world.party.leader_y, 3);
        check_int("return path keeps leader dir", world.party.leader_dir,
                 THERON_DIR_EAST);
        check_int("return path keeps active slot", world.party.active_slot, 1);
        check_int("return path keeps active champion hp", world.party.champions[1].health, 41);
        check_int("return path keeps active champion wounds", world.party.champions[1].wounds,
                 THERON_WOUND_HEAD);
        check_int("return path keeps levitate flag", world.party.levitating, 0);
        check_int("return path keeps target level", world.transition_target_level, 2);
    }

    printf("\n");

    /* ── Test 3: Single teleporter → non-teleporter ── */
    {
        Theron_V1_World world;
        memset(&world, 0, sizeof(world));
        world.current_level = 0;

        Theron_V1_Level *lvl = &world.levels[0][0];
        lvl->width = lvl->height = 6;
        memset(lvl->squares, THERON_SQUARE_FLOOR, sizeof(lvl->squares));
        lvl->squares[2][2] = THERON_SQUARE_TELEPORTER;

        world.object_count = 2;
        world.objects[0].id = 7;
        world.objects[0].type = THERON_OBJTYPE_TELEPORTER;
        world.objects[0].x = 2;
        world.objects[0].y = 2;
        world.objects[0].level = 0;
        world.objects[0].linked_id = 8;

        world.objects[1].id = 8;
        world.objects[1].type = THERON_OBJTYPE_POTION;  /* non-teleporter */
        world.objects[1].x = 5;
        world.objects[1].y = 5;
        world.objects[1].level = 0;

        world.party.leader_x = 2;
        world.party.leader_y = 2;

        printf("[test:single-teleporter]\n");
        int r = theron_v1_teleporter_resolve(&world, 2, 2);
        printf("resolve returned=%d party pos=(%d,%d) spawn=(%d,%d)\n",
               r, world.party.leader_x, world.party.leader_y,
               world.transition_spawn_x, world.transition_spawn_y);

        check_int("resolve returned 0", r, 0);
        check_int("party x = dest", world.party.leader_x, 5);
        check_int("party y = dest", world.party.leader_y, 5);
        check_int("transition pending", world.transition_pending, 1);
        check_int("spawn x", world.transition_spawn_x, 5);
        check_int("spawn y", world.transition_spawn_y, 5);
    }

    /* ── Test 4: real Track 02 packed level/y/x link ── */
    {
        Theron_V1_World world;
        memset(&world, 0, sizeof(world));
        world.current_dungeon = THERON_DUNGEON_1_AKUTUBA;
        world.current_level = 0;
        world.level_loaded[0][0] = 1;
        world.level_loaded[0][1] = 1;
        world.levels[0][0].width = world.levels[0][0].height = 8;
        world.levels[0][1].width = world.levels[0][1].height = 8;
        world.objects[0] = (Theron_V1_Object){
            .id = 1, .type = THERON_OBJTYPE_TELEPORTER,
            .x = 1, .y = 1, .level = 0, .dungeon_id = 1,
            .linked_id = (1 << 10) | (3 << 5) | 4,
            .state = 1,
            .flags = THERON_OBJ_F_TRACK02_COORD_LINK |
                     (2u << THERON_OBJ_F_SOURCE_TELEPORTER_SCOPE_SHIFT)
        };
        world.objects[1] = (Theron_V1_Object){
            .id = 2, .type = THERON_OBJTYPE_CHEST,
            .x = 4, .y = 3, .level = 1, .dungeon_id = 1
        };
        world.object_count = 2;
        world.levels[0][0].squares[1][1] = THERON_SQUARE_TELEPORTER;
        /* A packed coordinate link lands on the target map tile itself; the
         * target needs real passable map geometry, not a zeroed wall byte. */
        world.levels[0][1].squares[3][4] = THERON_SQUARE_FLOOR;

        printf("[test:track02-packed-level-link]\n");
        check_int("packed link resolves",
                  theron_v1_teleporter_resolve(&world, 1, 1), 0);
        check_int("packed link target level", world.transition_target_level, 1);
        check_int("packed link target x", world.transition_spawn_x, 4);
        check_int("packed link target y", world.transition_spawn_y, 3);
        check_int("packed link transition executes",
                  theron_v1_transition_execute(&world), 0);
        check_int("packed link current level", world.current_level, 1);
        check_int("packed link party x", world.party.leader_x, 4);
        check_int("packed link party y", world.party.leader_y, 3);
    }

    printf("\n=== SUMMARY ===\n");
    printf("probe_ok=%d\n", probe_ok ? 1 : 0);
    printf("locks=movement_features.md(MOVESENS.C:475-537),THQUEST.ASM:T600\n");
    return probe_ok ? 0 : 1;
}

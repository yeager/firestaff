#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v22_scene_snapshot.h"
#include "csb_v22_scene_things_pc34.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int asset_read_virtual_path_alloc(const char *path, uint8_t **bytes,
                                  size_t *size)
{
    (void)path; (void)bytes; (void)size;
    return 0;
}

static int square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(
        (const CSB_V1_DungeonData *)context, level, x, y);
}

static int check_edition(const char *path)
{
    CSB_V1_DungeonData dungeon = {0};
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_SceneThings things, before;
    uint8_t *mummy, *extended;
    float explosion_x, explosion_z, projectile_x, projectile_z;
    int visible;
    int old_size, ok = 0;
    if (csb_v1_dungeon_load_from_file(&dungeon, path) != 0 ||
        !csb_v22_scene_snapshot_build(square, &dungeon, 1, 0, 9, 1,
                                      &snapshot) ||
        !csb_v22_scene_things_collect_pc34(&dungeon, &snapshot, &things) ||
        things.count != 1 || things.items[0].handle != 0x1003u ||
        things.items[0].projectile_slot != 0xffffu ||
        things.items[0].explosion_type != 0xffu ||
        dungeon.thing_type_counts[14] != 0 ||
        dungeon.thing_type_counts[15] != 0)
        goto cleanup;

    /* The original F31 startup dungeon has no stored C14/C15 records.
     * Attach source-format records to its authentic map-1 Mummy chain,
     * retaining the real map and Thing traversal for this controlled case. */
    old_size = dungeon.raw_size;
    extended = (uint8_t *)realloc(dungeon.raw_data, (size_t)old_size + 12u);
    if (!extended) goto cleanup;
    dungeon.raw_data = extended;
    dungeon.raw_size = old_size + 12;
    dungeon.thing_data_bases[14] = old_size;
    dungeon.thing_data_bases[15] = old_size + 8;
    dungeon.thing_type_counts[14] = 1;
    dungeon.thing_type_counts[15] = 1;
    mummy = (uint8_t *)csb_v1_dungeon_get_thing_record(
        &dungeon, 0x1003u, NULL, NULL, NULL);
    if (!mummy) goto cleanup;
    mummy[0] = 0x00; mummy[1] = 0x38; /* Next: C14 index 0 */
    {
        static const uint8_t projectile[8] = {
            0x00, 0x3c, /* Next: C15 index 0 */
            0x80, 0xff, /* Slot: fireball pseudo-Thing */
            0x2a, 0x63, /* kinetic energy, attack */
            0x34, 0x12  /* event index */
        };
        static const uint8_t explosion[4] = {
            0xfe, 0xff, /* End of list */
            0x87, 0x55  /* centered poison cloud, attack */
        };
        memcpy(extended + old_size, projectile, sizeof(projectile));
        memcpy(extended + old_size + 8, explosion, sizeof(explosion));
    }
    if (!csb_v22_scene_things_collect_pc34(&dungeon, &snapshot, &things) ||
        things.count != 3 || things.items[1].handle != 0x3800u ||
        things.items[1].projectile_slot != 0xff80u ||
        things.items[1].projectile_kinetic_energy != 0x2au ||
        things.items[1].projectile_attack != 0x63u ||
        things.items[1].projectile_event_index != 0x1234u ||
        things.items[2].handle != 0x3c00u ||
        things.items[2].explosion_type != 7u ||
        things.items[2].explosion_centered != 1u ||
        things.items[2].explosion_attack != 0x55u)
        goto cleanup;
    if (!csb_v22_scene_explosion_position_pc34(
            &things.items[2], 1, &visible,
            &explosion_x, &explosion_z) || !visible ||
        explosion_x != (float)things.items[2].lateral ||
        explosion_z != -(float)things.items[2].depth)
        goto cleanup;
    if (!csb_v22_scene_projectile_position_pc34(
            &things.items[1], 1, &visible,
            &projectile_x, &projectile_z) || !visible ||
        projectile_x != (float)things.items[1].lateral - 0.25f ||
        projectile_z != -(float)things.items[1].depth + 0.25f)
        goto cleanup;
    {
        CSB_V22_SceneThing projectile = things.items[1];
        projectile.view_square = 0;
        if (!csb_v22_scene_projectile_position_pc34(
                &projectile, 1, &visible,
                &projectile_x, &projectile_z) || visible)
            goto cleanup;
        projectile.view_square = 11;
        if (!csb_v22_scene_projectile_position_pc34(
                &projectile, 1, &visible,
                &projectile_x, &projectile_z) || !visible)
            goto cleanup;
        projectile.view_square = 16;
        if (!csb_v22_scene_projectile_position_pc34(
                &projectile, 1, &visible,
                &projectile_x, &projectile_z) || visible)
            goto cleanup;
    }
    {
        CSB_V22_SceneThing uncentered = things.items[2];
        uncentered.explosion_centered = 0;
        if (!csb_v22_scene_explosion_position_pc34(
                &uncentered, 1, &visible,
                &explosion_x, &explosion_z) || !visible ||
            explosion_x != (float)uncentered.lateral - 0.25f ||
            explosion_z != -(float)uncentered.depth + 0.25f)
            goto cleanup;
        uncentered.view_square = 16;
        if (!csb_v22_scene_explosion_position_pc34(
                &uncentered, 1, &visible,
                &explosion_x, &explosion_z) || visible)
            goto cleanup;
    }
    before = things;
    dungeon.raw_size = old_size + 7;
    if (csb_v22_scene_things_collect_pc34(&dungeon, &snapshot, &things) ||
        memcmp(&things, &before, sizeof(things)) != 0)
        goto cleanup;
    dungeon.raw_size = old_size + 11;
    if (csb_v22_scene_things_collect_pc34(&dungeon, &snapshot, &things) ||
        memcmp(&things, &before, sizeof(things)) != 0)
        goto cleanup;
    ok = 1;
cleanup:
    csb_v1_dungeon_free(&dungeon);
    return ok;
}

int main(int argc, char **argv)
{
    if (argc != 3 || !check_edition(argv[1]) ||
        !check_edition(argv[2])) {
        fputs("FAIL: CSB V2.2 F31 C14/C15 record collection\n", stderr);
        return 1;
    }
    puts("CSB V2.2 F31 C14/C15 record collection: EN/JP original chains and controlled records passed");
    return 0;
}

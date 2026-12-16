#include "theron_v1_startup_runtime_entry.h"
#include "theron_v1_world.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_ground_snapshot.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
    FILE *f;
    size_t size;
    uint8_t *media;
    Theron_V1_World *world;
    const Theron_V1_Level *level;
    const char *md5;
    int jp;
    assert(argc == 3);
    jp = strcmp(argv[2], "jp-bin") == 0 || strcmp(argv[2], "jp-iso") == 0;
    md5 = strcmp(argv[2], "jp-bin") == 0 ? THERON_TRACK02_MD5_JP_BIN :
          strcmp(argv[2], "jp-iso") == 0 ? THERON_TRACK02_MD5_JP_ISO :
          strcmp(argv[2], "us-iso") == 0 ? THERON_TRACK02_MD5_US_ISO :
          THERON_TRACK02_MD5_US_BIN;
    f = fopen(argv[1], "rb");
    assert(f && fseek(f, 0, SEEK_END) == 0);
    size = (size_t)ftell(f);
    rewind(f);
    media = malloc(size);
    world = calloc(1u, sizeof(*world));
    assert(media && world && fread(media, 1, size, f) == size);
    fclose(f);
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(
        world, media, size, md5, THERON_DUNGEON_1_AKUTUBA, NULL, 0));
    level = &world->levels[0][0];
    assert(level->source_header_verified && level->width == 5 && level->height == 7);
    assert(world->current_dungeon == 1 && world->current_level == 0);
    assert(!world->transition_pending && world->world_tick == 0);
    assert(level->source_tiles[0][0] == 0xb8 && level->source_tiles[3][2] == 0xb4);
    assert(level->start_pose_provenance == (jp ?
        THERON_START_POSE_PROVENANCE_JP_INITIALIZER_ROUTE :
        THERON_START_POSE_PROVENANCE_US_INITIALIZER_ROUTE));
    assert(level->start_x == 2 && level->start_y == 3 && level->start_dir == 1);
    assert(world->party.leader_x == 2 && world->party.leader_y == 3 &&
           world->party.leader_dir == 1);
    if (!strcmp(argv[2], "us-iso")) {
        TheronV1SceneRecordSnapshotUS snapshot;
        TheronV1SceneGroundReceipt receipt;
        uint8_t table[64] = {0};
        assert(theron_v1_scene_record_snapshot_read_us(media, size, md5, &snapshot));
        assert(theron_v1_scene_ground_snapshot_bounds_us(world, md5, 1, 0,
            0, 0, &snapshot, 3, table, sizeof table, &receipt));
        assert(receipt.initial_ref == 0x0400 && receipt.scene.selected_handle == 0x0800);
    }
    for (int quest = 2; quest <= THERON_DUNGEON_COUNT; ++quest) {
        theron_v1_world_init(world);
        assert(theron_v1_startup_runtime_load_initial_level_verified_only(
            world, media, size, md5, (Theron_DungeonID)quest, NULL, 0));
        level = &world->levels[quest - 1][0];
        assert(world->current_dungeon == quest && world->current_level == 0);
        assert(!world->transition_pending && world->world_tick == 0);
        assert(level->source_tiles[0][0] == 0xb8 && level->source_tiles[3][2] == 0xb4);
        assert(level->start_pose_provenance == (jp ?
            THERON_START_POSE_PROVENANCE_JP_INITIALIZER_ROUTE :
            THERON_START_POSE_PROVENANCE_US_INITIALIZER_ROUTE));
        assert(level->start_x == 2 && level->start_y == 3 && level->start_dir == 1);
        assert(world->party.leader_x == 2 && world->party.leader_y == 3 &&
               world->party.leader_dir == 1);
    }
    free(world);
    free(media);
    puts("PASS: authenticated startup initializer route");
    return 0;
}

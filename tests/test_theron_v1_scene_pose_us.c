#include "theron_v1_scene_pose_us.h"
#include "theron_v1_startup_runtime_entry.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    assert(argc == 3);
    const char *md5 = !strcmp(argv[2], "bin") ?
        THERON_TRACK02_MD5_US_BIN : THERON_TRACK02_MD5_US_ISO;
    assert(!strcmp(argv[2], "bin") || !strcmp(argv[2], "iso"));
    FILE *f = fopen(argv[1], "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *media = malloc((size_t)length);
    Theron_V1_World *world = calloc(1u, sizeof *world);
    assert(media && world && fread(media, 1, (size_t)length, f) == (size_t)length);
    fclose(f);
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,
        media, (size_t)length, md5, THERON_DUNGEON_1_AKUTUBA, NULL, 0));
    TheronV1ScenePoseProbe p, before;
    assert(theron_v1_scene_pose_probe_us(world, md5, 0, &p));
    assert(p.x == 2 && p.y == 3 && p.direction == 1 && !p.has_back_direction);
    assert(theron_v1_scene_pose_probe_us(world, md5, 1, &p));
    assert(p.x == 3 && p.y == 3 && p.back_direction == 3 && p.has_back_direction);
    before = p;
    assert(!theron_v1_scene_pose_probe_us(world, THERON_TRACK02_MD5_JP_BIN, 1, &p));
    assert(!theron_v1_scene_pose_probe_us(world, md5, 2, &p));
    assert(!memcmp(&before, &p, sizeof p));
    const Theron_V1_Level *map = &world->levels[0][0];
    static const int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
    for (int y = 0; y < map->height; ++y)
        for (int x = 0; x < map->width; ++x)
            for (int d = 0; d < 4; ++d)
                for (uint8_t stage = 0; stage < 2; ++stage) {
                    world->party.leader_x = x;
                    world->party.leader_y = y;
                    world->party.leader_dir = d;
                    uint8_t nx = (uint8_t)(x + (stage ? dx[d] : 0));
                    uint8_t ny = (uint8_t)(y + (stage ? dy[d] : 0));
                    uint16_t ref, ordinal;
                    assert(theron_v1_world_initial_ground_ref(world, 1, 0,
                        nx, ny, &ref, &ordinal));
                    assert(theron_v1_scene_pose_probe_us(world, md5, stage, &p));
                    assert(p.x == nx && p.y == ny && p.direction == d &&
                        p.ground_ref == ref && p.ground_ordinal == ordinal &&
                        p.has_back_direction == (stage != 0));
                    if (stage) assert(p.back_direction == ((d + 2) & 3));
                }
    world->party.leader_dir = -1;
    assert(!theron_v1_scene_pose_probe_us(world, md5, 0, &p));
    free(world);
    free(media);
    puts("PASS: US scene pose probes");
    return 0;
}

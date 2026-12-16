#include "theron_v1_world.h"
#include "theron_v1_scene_neighbor_probe.h"
#include "theron_v1_track02_dungeon_map.h"
#include "theron_v1_track02_thing_data.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const uint8_t *ud, size_t size, Theron_Track02Variant variant)
{
    Theron_V1_World *world = calloc(1, sizeof *world);
    Theron_DungeonData *dd = calloc(1, sizeof *dd);
    uint16_t refs[THERON_MAX_GROUND_REFS];
    assert(world && dd);
    unsigned total = 0;
    for (unsigned dungeon = 0; dungeon < THERON_TRACK02_DUNGEON_COUNT; ++dungeon) {
        Theron_QuestBlockOffsets offsets;
        assert(theron_v1_track02_dungeon_map_quest_block_offsets_for_variant(
            variant, dungeon, &offsets));
        assert(theron_v1_track02_dungeon_map_load_for_variant(
            ud, size, variant, dungeon, dd));
        world->source_thing_directory_verified[dungeon] = 1;
        world->source_column_thing_count_total[dungeon] = dd->column_thing_count_total;
        unsigned n = 0;
        for (unsigned m = 0; m < dd->map_count; ++m) {
            Theron_V1_Level *level = &world->levels[dungeon][m];
            world->level_loaded[dungeon][m] = 1;
            level->source_header_verified = 1;
            level->width = dd->maps[m].header.x_dim;
            level->height = dd->maps[m].header.y_dim;
            level->source_cumulative_column_items = dd->cumulative_column_items[m];
            for (int x = 0; x < level->width; ++x)
                for (int y = 0; y < level->height; ++y) {
                    uint8_t tile = dd->maps[m].tiles[x][y];
                    level->source_tiles[y][x] = tile;
                    if (tile & 0x10u) {
                        size_t off = 225u * 2048u + offsets.ground_refs_offset + 2u * n;
                        assert(n < THERON_MAX_GROUND_REFS && off + 1u < size);
                        refs[n++] = (uint16_t)ud[off] | ((uint16_t)ud[off + 1u] << 8);
                    }
                }
        }
        assert(theron_v1_world_bind_initial_ground_refs(world, (int)dungeon + 1,
                                                        dd, refs, n));
        unsigned ordinal = 0;
        for (unsigned m = 0; m < dd->map_count; ++m) {
            Theron_V1_Level *level = &world->levels[dungeon][m];
            for (int x = 0; x < level->width; ++x)
                for (int y = 0; y < level->height; ++y) {
                    uint16_t ref = 0, index = 0;
                    assert(theron_v1_world_initial_ground_ref(world, dungeon + 1,
                                                               m, x, y, &ref, &index));
                    if (level->source_tiles[y][x] & 0x10u) {
                        assert(index == ordinal && ref == refs[ordinal]);
                        unsigned cat = (ref >> 10u) & 15u, id = ref & 1023u;
                        assert(ref < 0xfffeu && id < dd->object_counts[cat]);
                        ++ordinal;
                    } else assert(ref == 0xfffeu && index == 0xffffu);
                    if (variant == THERON_TRACK02_VARIANT_JP_BIN) {
                        static const int dx[4] = {0, 1, 0, -1};
                        static const int dy[4] = {-1, 0, 1, 0};
                        for (unsigned dir = 0; dir < 4; ++dir) {
                            TheronV1SceneNeighborProbe probe;
                            uint16_t neighbor_ref, neighbor_ordinal;
                            uint8_t nx = (uint8_t)(x + dx[dir]);
                            uint8_t ny = (uint8_t)(y + dy[dir]);
                            assert(theron_v1_scene_neighbor_probe_jp(world,
                                dungeon + 1, m, x, y, dir, &probe));
                            assert(theron_v1_world_initial_ground_ref(world,
                                dungeon + 1, m, nx, ny,
                                &neighbor_ref, &neighbor_ordinal));
                            assert(probe.x == nx && probe.y == ny &&
                                probe.opposite_direction == ((dir + 2u) & 3u) &&
                                probe.ground_ref == neighbor_ref &&
                                probe.ground_ordinal == neighbor_ordinal);
                        }
                    }
                }
            uint16_t ref = 0, index = 0;
            assert(theron_v1_world_initial_ground_ref(world, dungeon + 1,
                                                       m, -1, 0, &ref, &index));
            assert(ref == 0xfffeu && index == 0xffffu);
        }
        assert(ordinal == n);
        total += n;
        /* A corrupted prefix or count must invalidate the cache. */
        ++dd->column_thing_counts[0];
        assert(!theron_v1_world_bind_initial_ground_refs(world, dungeon + 1, dd, refs, n));
        uint16_t ref = 0;
        assert(!theron_v1_world_initial_ground_ref(world, dungeon + 1, 0, 0, 0, &ref, NULL));
        --dd->column_thing_counts[0];
        assert(!theron_v1_world_bind_initial_ground_refs(world, dungeon + 1, dd, refs, n - 1));
        assert(theron_v1_world_bind_initial_ground_refs(world, dungeon + 1, dd, refs, n));
    }
    assert(total == 1338);
    free(dd);
    free(world);
}

int main(int argc, char **argv)
{
    assert(argc == 3);
    FILE *f = fopen(argv[1], "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long length = ftell(f);
    assert(length > 0 && length % 2352 == 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *raw = malloc((size_t)length);
    size_t sectors = (size_t)length / 2352u, size = sectors * 2048u;
    uint8_t *ud = malloc(size);
    assert(raw && ud && fread(raw, 1, (size_t)length, f) == (size_t)length);
    fclose(f);
    for (size_t i = 0; i < sectors; ++i)
        memcpy(ud + i * 2048u, raw + i * 2352u + 16u, 2048u);
    free(raw);
    check(ud, size, !strcmp(argv[2], "jp") ? THERON_TRACK02_VARIANT_JP_BIN :
                                           THERON_TRACK02_VARIANT_US_BIN);
    free(ud);
    puts("PASS: authentic initial ground references");
}

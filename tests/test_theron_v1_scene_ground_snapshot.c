#include "theron_v1_scene_ground_snapshot.h"
#include "theron_v1_track02_dungeon_map.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02_thing_data.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long n = ftell(f);
    assert(n > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *p = malloc((size_t)n);
    assert(p && fread(p, 1, (size_t)n, f) == (size_t)n);
    fclose(f);
    *size = (size_t)n;
    return p;
}

static void same_scene(const TheronV1SceneRecordReceipt *a,
                       const TheronV1SceneRecordReceipt *b)
{
    assert(a->selected_handle == b->selected_handle &&
           a->descriptor_address == b->descriptor_address &&
           a->descriptor_bank == b->descriptor_bank &&
           a->packed == b->packed && a->followed == b->followed);
}

static unsigned check_world(const uint8_t *raw, size_t size,
    const char *md5, const uint8_t *scene_raw, size_t scene_size,
    const TheronV1SceneRecordSnapshot *snapshot,
    const TheronV1SceneRecordSnapshotUS *us_snapshot)
{
    Theron_Track02Variant variant = us_snapshot ? THERON_TRACK02_VARIANT_US_BIN :
        THERON_TRACK02_VARIANT_JP_BIN;
    size_t sectors = size / 2352u, ud_size = sectors * 2048u;
    uint8_t *ud = malloc(ud_size);
    Theron_V1_World *world = calloc(1, sizeof *world);
    Theron_DungeonData *dd = calloc(1, sizeof *dd);
    uint16_t refs[THERON_MAX_GROUND_REFS];
    assert(ud && world && dd && size % 2352u == 0);
    for (size_t i = 0; i < sectors; ++i)
        memcpy(ud + i * 2048u, raw + i * 2352u + 16u, 2048u);
    unsigned matched = 0;
    for (unsigned d = 0; d < THERON_TRACK02_DUNGEON_COUNT; ++d) {
        Theron_QuestBlockOffsets offsets;
        assert(theron_v1_track02_dungeon_map_quest_block_offsets_for_variant(
            variant, d, &offsets));
        assert(theron_v1_track02_dungeon_map_load_for_variant(ud, ud_size, variant, d, dd));
        world->source_thing_directory_verified[d] = 1;
        world->source_column_thing_count_total[d] = dd->column_thing_count_total;
        unsigned n = 0;
        for (unsigned m = 0; m < dd->map_count; ++m) {
            Theron_V1_Level *level = &world->levels[d][m];
            world->level_loaded[d][m] = 1;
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
                        assert(n < THERON_MAX_GROUND_REFS && off + 1u < ud_size);
                        refs[n++] = (uint16_t)ud[off] | ((uint16_t)ud[off+1] << 8);
                    }
                }
        }
        assert(theron_v1_world_bind_initial_ground_refs(world, d + 1, dd, refs, n));
        unsigned ordinal = 0;
        for (unsigned m = 0; m < dd->map_count; ++m) {
            const Theron_V1_Level *level = &world->levels[d][m];
            for (int x = 0; x < level->width; ++x)
                for (int y = 0; y < level->height; ++y) {
                    uint8_t a[256], b[256], before[256];
                    TheronV1SceneGroundReceipt result, old;
                    TheronV1SceneRecordReceipt direct;
                    memset(a, 0xa5, sizeof a); memcpy(b, a, sizeof a);
                    memcpy(before, a, sizeof a);
                    memset(&result, 0xa5, sizeof result); memcpy(&old, &result, sizeof old);
                    bool flagged = (level->source_tiles[y][x] & 0x10u) != 0;
                    uint16_t ref = flagged ? refs[ordinal++] : 0xfffeu;
                    bool expected = flagged && (!strcmp(md5, THERON_TRACK02_MD5_JP_BIN) ||
                        !strcmp(md5, THERON_TRACK02_MD5_JP_ISO)) &&
                        theron_v1_scene_record_snapshot_bounds(snapshot, ref, 3,
                                                                 b, sizeof b, &direct);
                    bool actual = theron_v1_scene_ground_snapshot_bounds_jp(world,
                        md5, d + 1, m, x, y, snapshot, 3, a, sizeof a, &result);
                    assert(actual == expected);
                    if (us_snapshot) {
                        bool us_expected = flagged &&
                            theron_v1_scene_record_snapshot_bounds_us(us_snapshot,
                                ref, 3, b, sizeof b, &direct);
                        actual = theron_v1_scene_ground_snapshot_bounds_us(world,
                            md5, d + 1, m, x, y, us_snapshot, 3, a, sizeof a, &result);
                        assert(actual == us_expected);
                        if (actual && matched < 16) {
                            uint8_t original[256];
                            TheronV1SceneRecordReceipt receipt;
                            memcpy(original, before, sizeof original);
                            assert(theron_v1_scene_record_bounds_from_handle_us(
                                scene_raw, scene_size, md5, ref, 3, original,
                                sizeof original, &receipt));
                            assert(!memcmp(a, original, sizeof a));
                            same_scene(&result.scene, &receipt);
                        }
                    }
                    if (actual) {
                        assert(result.initial_ref == ref && result.ground_ordinal == ordinal - 1u);
                        assert(!memcmp(a, b, sizeof a));
                        same_scene(&result.scene, &direct);
                        if (matched < 16 && !us_snapshot) {
                            uint8_t original[256]; TheronV1SceneRecordReceipt receipt;
                            memcpy(original, before, sizeof original);
                            assert(theron_v1_scene_record_bounds_from_handle_jp(scene_raw, scene_size,
                                md5, ref, 3,
                                original, sizeof original, &receipt));
                            assert(!memcmp(a, original, sizeof a));
                            same_scene(&result.scene, &receipt);
                        }
                        ++matched;
                    } else {
                        assert(!memcmp(a, before, sizeof a));
                        assert(!memcmp(&result, &old, sizeof result));
                    }
                }
        }
        assert(ordinal == n);
    }
    free(dd); free(world); free(ud);
    return matched;
}

int main(int argc, char **argv)
{
    assert(argc == 4 || argc == 5);
    size_t jp_size, iso_size, us_size;
    uint8_t *jp = read_file(argv[1], &jp_size);
    uint8_t *iso = read_file(argv[2], &iso_size);
    uint8_t *us = read_file(argv[3], &us_size);
    assert(theron_v1_track02_raw_bytes_match_md5(jp, jp_size, THERON_TRACK02_MD5_JP_BIN));
    assert(theron_v1_track02_raw_bytes_match_md5(iso, iso_size, THERON_TRACK02_MD5_JP_ISO));
    assert(theron_v1_track02_raw_bytes_match_md5(us, us_size, THERON_TRACK02_MD5_US_BIN));
    /* Verify the ISO and BIN user-data association before using the same
     * initial world for both. The ISO starts at BIN sector 224. */
    assert(iso_size % 2048u == 0 && jp_size / 2352u == iso_size / 2048u + 224u);
    for (size_t i = 0; i < iso_size / 2048u; ++i)
        assert(!memcmp(iso + i * 2048u, jp + (i + 224u) * 2352u + 16u, 2048u));
    TheronV1SceneRecordSnapshot bin_snapshot, iso_snapshot;
    assert(theron_v1_scene_record_snapshot_read_jp(jp, jp_size,
        THERON_TRACK02_MD5_JP_BIN, &bin_snapshot));
    assert(theron_v1_scene_record_snapshot_read_jp(iso, iso_size,
        THERON_TRACK02_MD5_JP_ISO, &iso_snapshot));
    assert(!memcmp(&bin_snapshot, &iso_snapshot, sizeof bin_snapshot));
    unsigned bin = check_world(jp, jp_size, THERON_TRACK02_MD5_JP_BIN,
                               jp, jp_size, &bin_snapshot, NULL);
    unsigned cue = check_world(jp, jp_size, THERON_TRACK02_MD5_JP_ISO,
                               iso, iso_size, &iso_snapshot, NULL);
    TheronV1SceneRecordSnapshotUS us_snapshot;
    assert(theron_v1_scene_record_snapshot_read_us(us, us_size,
        THERON_TRACK02_MD5_US_BIN, &us_snapshot));
    unsigned us_count = check_world(us, us_size, THERON_TRACK02_MD5_US_BIN,
                                    us, us_size, &bin_snapshot, &us_snapshot);
    assert(bin > 0 && bin == cue && us_count > 0);
    if (argc == 5) {
        size_t us_iso_size;
        uint8_t *us_iso = read_file(argv[4], &us_iso_size);
        TheronV1SceneRecordSnapshotUS iso_us_snapshot;
        assert(theron_v1_track02_raw_bytes_match_md5(us_iso, us_iso_size,
                                                     THERON_TRACK02_MD5_US_ISO));
        assert(us_iso_size % 2048u == 0 &&
               us_size / 2352u == us_iso_size / 2048u + 225u);
        for (size_t i = 0; i < us_iso_size / 2048u; ++i)
            assert(!memcmp(us_iso + i * 2048u, us + (i + 225u) * 2352u + 16u, 2048u));
        assert(theron_v1_scene_record_snapshot_read_us(us_iso, us_iso_size,
            THERON_TRACK02_MD5_US_ISO, &iso_us_snapshot));
        assert(!memcmp(&us_snapshot, &iso_us_snapshot, sizeof us_snapshot));
        assert(check_world(us, us_size, THERON_TRACK02_MD5_US_ISO,
            us_iso, us_iso_size, &bin_snapshot, &iso_us_snapshot) == us_count);
        free(us_iso);
    }
    free(jp); free(iso); free(us);
    printf("PASS: %u JP BIN, %u JP CUE ISO and %u US BIN initial scene bounds\n",
           bin, cue, us_count);
}

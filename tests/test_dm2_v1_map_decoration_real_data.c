/* Real-media boundary test for SKProject's local map graphics tables.
 *
 * Source references:
 *   SKWINSPX/src/v5/sklodlvl.cpp:1084-1120
 *   SKWINSPX/src/v0/dme.h:238-246
 *   SKWINSPX/src/v5/skmap.cpp:586-612
 *
 * This test never manufactures a dungeon. It reads paths supplied by the
 * operator, or known extracted retail layouts beneath FIRESTAFF_DM2_DATA_DIR.
 */

#include "dm2_v1_dungeon_loader.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char *read_file(const char *path, int *out_size)
{
    FILE *file;
    long size;
    unsigned char *bytes;

    *out_size = 0;
    file = fopen(path, "rb");
    if (!file) return NULL;
    if (fseek(file, 0, SEEK_END) != 0 || (size = ftell(file)) <= 0 ||
        fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    bytes = (unsigned char *)malloc((size_t)size);
    if (!bytes || fread(bytes, 1u, (size_t)size, file) != (size_t)size) {
        free(bytes);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *out_size = (int)size;
    return bytes;
}

static int check_corpus(const char *path)
{
    DM2_V1_DungeonData dungeon;
    unsigned char *bytes;
    int size;
    int next_map_limit;
    int candidate_bytes = 0;
    int empty_class0_summaries = 0;

    bytes = read_file(path, &size);
    if (!bytes) {
        fprintf(stderr, "FAIL: cannot read authentic dungeon media: %s\n", path);
        return 0;
    }
    if (dm2_v1_dungeon_load(&dungeon, bytes, size) != 0) {
        fprintf(stderr, "FAIL: dungeon loader rejected authentic media: %s\n", path);
        free(bytes);
        return 0;
    }
    free(bytes);
    if (dungeon.level_count <= 0 || !dungeon.raw_map_data_source_bound) {
        fprintf(stderr, "FAIL: no source-bounded map block: %s\n", path);
        dm2_v1_dungeon_free(&dungeon);
        return 0;
    }

    for (int level = 0; level < dungeon.level_count; ++level) {
        DM2_V1_SkprojectMapDecorationCandidateReceipt receipt;
        uint32_t expected_offset;
        int grid_end;
        int map_end;

        if (!dm2_v1_dungeon_skproject_map_decoration_candidates(
                &dungeon, level, &receipt) || !receipt.valid) {
            fprintf(stderr, "FAIL: missing bounded decoration table: %s map %d\n",
                    path, level);
            dm2_v1_dungeon_free(&dungeon);
            return 0;
        }
        grid_end = dungeon.level_offsets[level] +
                   dungeon.level_widths[level] * dungeon.level_heights[level];
        map_end = grid_end + receipt.creature_type_count +
                  receipt.wall_graphic_count + receipt.floor_graphic_count +
                  receipt.door_decoration_graphic_count;
        next_map_limit = (int)dungeon.raw_map_data_byte_count;
        for (int other = 0; other < dungeon.level_count; ++other) {
            if (other != level && dungeon.level_offsets[other] >
                                      dungeon.level_offsets[level] &&
                dungeon.level_offsets[other] < next_map_limit) {
                next_map_limit = dungeon.level_offsets[other];
            }
        }
        expected_offset = (uint32_t)dungeon.raw_map_data_base +
                          (uint32_t)grid_end +
                          (uint32_t)receipt.creature_type_count;
        if (map_end < grid_end || map_end > next_map_limit ||
            receipt.wall_graphic_count > sizeof(receipt.candidates) ||
            receipt.wall_random_decoration_count > receipt.wall_graphic_count ||
            receipt.candidate_table_byte_count != receipt.wall_graphic_count ||
            receipt.candidate_table_offset != expected_offset ||
            receipt.candidate_table_offset > (uint32_t)dungeon.raw_size ||
            receipt.candidate_table_byte_count >
                (uint32_t)dungeon.raw_size - receipt.candidate_table_offset ||
            memcmp(receipt.candidates,
                   dungeon.raw_data + receipt.candidate_table_offset,
                   receipt.wall_graphic_count) != 0) {
            fprintf(stderr, "FAIL: invalid source table span: %s map %d\n",
                    path, level);
            dm2_v1_dungeon_free(&dungeon);
            return 0;
        }
        candidate_bytes += receipt.wall_graphic_count;

        for (int x = 0; x < dungeon.level_widths[level]; ++x) {
            for (int y = 0; y < dungeon.level_heights[level]; ++y) {
                int tile = dm2_v1_dungeon_get_tile_raw(&dungeon, level, x, y);
                int first = dm2_v1_dungeon_get_first_thing(
                    &dungeon, level, x, y);
                DM2_V1_MagicMapTileSummaryReceipt summary;

                if (tile < 0 || tile > 0xff || ((unsigned)tile >> 5) != 0u ||
                    (first != -1 && first != (int)DM2_THING_END_MARKER)) {
                    continue;
                }
                if (!dm2_v1_dungeon_magic_map_class0_empty_summary(
                        &dungeon, level, x, y, 0, &summary) || !summary.valid) {
                    fprintf(stderr,
                            "FAIL: class-0 empty summary rejected: %s map %d (%d,%d)\n",
                            path, level, x, y);
                    dm2_v1_dungeon_free(&dungeon);
                    return 0;
                }
                ++empty_class0_summaries;
            }
        }
    }

    if (candidate_bytes == 0 || empty_class0_summaries == 0) {
        fprintf(stderr, "FAIL: authentic media has no checked wall/empty cells: %s\n",
                path);
        dm2_v1_dungeon_free(&dungeon);
        return 0;
    }

    printf("PASS: %s: %d maps, %d wall-graphic bytes, %d class-0 empty tiles\n",
           path, dungeon.level_count, candidate_bytes, empty_class0_summaries);
    dm2_v1_dungeon_free(&dungeon);
    return 1;
}

static int append_existing_layouts(const char *root, char paths[][1024], int count)
{
    static const char *relative[] = {
        "/dos_extract/data/dungeon.dat",
        "/fmtowns_iso/DATA/DUNGEON.DAT",
        "/mac-en/Dungeon Master II/DMFiles/Dungeon.dat"
    };

    if (!root || !root[0]) return count;
    for (size_t i = 0; i < sizeof(relative) / sizeof(relative[0]); ++i) {
        FILE *file;
        if (count >= 8) break;
        if (snprintf(paths[count], sizeof(paths[count]), "%s%s", root,
                     relative[i]) >= (int)sizeof(paths[count])) {
            continue;
        }
        file = fopen(paths[count], "rb");
        if (file) {
            fclose(file);
            ++count;
        }
    }
    return count;
}

int main(int argc, char **argv)
{
    char paths[8][1024];
    int count = 0;
    int passed = 0;
    const char *root = getenv("FIRESTAFF_DM2_DATA_DIR");

    for (int i = 1; i < argc && count < 8; ++i) {
        if (snprintf(paths[count], sizeof(paths[count]), "%s", argv[i]) <
            (int)sizeof(paths[count])) {
            ++count;
        }
    }
    if (count == 0) count = append_existing_layouts(root, paths, count);
    if (count == 0) {
        puts("SKIP: no extracted authentic DM2 Dungeon.dat files configured");
        return 77;
    }
    for (int i = 0; i < count; ++i) passed += check_corpus(paths[i]);
    return passed == count ? 0 : 1;
}

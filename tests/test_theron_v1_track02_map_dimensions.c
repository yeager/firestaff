#include "theron_v1_track02_dungeon_map.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Input is a hash-checked raw Track 02 image, supplied by the test wrapper. */
int main(int argc, char **argv)
{
    FILE *file;
    long size;
    unsigned char *raw, *payload;
    size_t sectors, payload_size;
    Theron_DungeonData *data;
    Theron_Track02Variant variant;
    assert(argc == 3);
    variant = strcmp(argv[2], "jp") == 0 ? THERON_TRACK02_VARIANT_JP_BIN :
                                          THERON_TRACK02_VARIANT_US_BIN;
    file = fopen(argv[1], "rb");
    assert(file && fseek(file, 0, SEEK_END) == 0);
    size = ftell(file);
    assert(size > 0 && size % 2352 == 0 && fseek(file, 0, SEEK_SET) == 0);
    sectors = (size_t)size / 2352u;
    payload_size = sectors * 2048u;
    raw = malloc((size_t)size);
    payload = malloc(payload_size);
    data = calloc(1, sizeof(*data));
    assert(raw && payload && data);
    assert(fread(raw, 1, (size_t)size, file) == (size_t)size);
    fclose(file);
    for (size_t sector = 0; sector < sectors; ++sector)
        memcpy(payload + sector * 2048u, raw + sector * 2352u + 16u, 2048u);
    for (unsigned int dungeon = 0; dungeon < 7u; ++dungeon) {
        Theron_QuestBlockOffsets offsets;
        size_t cursor, dims;
        assert(theron_v1_track02_dungeon_map_quest_block_offsets_for_variant(
            variant, dungeon, &offsets));
        assert(theron_v1_track02_dungeon_map_load_for_variant(
            payload, payload_size, variant, dungeon, data));
        dims = 225u * 2048u + offsets.dims_offset;
        cursor = 225u * 2048u + offsets.map_data_offset;
        for (unsigned int map = 0; map < data->map_count; ++map) {
            unsigned int width = payload[dims + map];
            unsigned int height = payload[dims + data->map_count + map];
            assert(width && height && width <= THERON_TRACK02_MAX_MAP_DIM &&
                   height <= THERON_TRACK02_MAX_MAP_DIM);
            assert(data->maps[map].header.x_dim == width);
            assert(data->maps[map].header.y_dim == height);
            assert(cursor + (size_t)width * height <= payload_size);
            for (unsigned int x = 0; x < width; ++x)
                for (unsigned int y = 0; y < height; ++y)
                    assert(data->maps[map].tiles[x][y] ==
                           payload[cursor + (size_t)x * height + y]);
            cursor += (size_t)width * height;
        }
        if (variant == THERON_TRACK02_VARIANT_JP_BIN && dungeon == 0u) {
            /* The live JP $50FE movement reads returned B4 at (2,3)
             * and 00 at (2,2). Header dimensions are 5 by 7. */
            assert(data->maps[0].header.x_dim == 5u);
            assert(data->maps[0].header.y_dim == 7u);
            assert(data->maps[0].tiles[2][3] == 0xb4u);
            assert(data->maps[0].tiles[2][2] == 0x00u);
        }
    }
    free(data);
    free(payload);
    free(raw);
    puts("PASS: authentic Track 02 map dimensions and tile strides");
    return 0;
}

#include "csb_v1_dungeon_tail_pc34_compat.h"
#include "csb_v1_atari_save_decode_pc34_compat.h"
#include "asset_find_by_hash.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)

static int test_fmtowns(void)
{
    const char *path = getenv("FIRESTAFF_CSB_FMTOWNS_MINI");
    enum { TAIL_OFFSET = 10092, TAIL_SIZE = 32682 };
    uint8_t *original, *encoded;
    CSB_V1_DungeonData dungeon, restored;
    FILE *file;
    int square, link;
    uint16_t checksum = 0u;
    size_t i;
    if (!path || !path[0]) { puts("SKIP: FIRESTAFF_CSB_FMTOWNS_MINI not set"); return 77; }
    file = fopen(path, "rb");
    CHECK(file != NULL);
    original = (uint8_t *)malloc(TAIL_SIZE + 2u);
    encoded = (uint8_t *)malloc(TAIL_SIZE + 2u);
    CHECK(original && encoded);
    CHECK(fseek(file, TAIL_OFFSET, SEEK_SET) == 0);
    CHECK(fread(original, 1u, TAIL_SIZE + 2u, file) == TAIL_SIZE + 2u);
    CHECK(fclose(file) == 0);
    memset(&dungeon, 0, sizeof(dungeon));
    CHECK(csb_v1_dungeon_load_source_bytes(&dungeon, original, TAIL_SIZE) == 0);
    CHECK(csb_v1_dungeon_encode_le_tail_pc34_compat(&dungeon, encoded, TAIL_SIZE + 2u));
    CHECK(memcmp(original, encoded, TAIL_SIZE + 2u) == 0);
    CHECK(!csb_v1_dungeon_encode_le_tail_pc34_compat(&dungeon, encoded, TAIL_SIZE));
    square = dungeon.level_offsets[0];
    link = dungeon.square_first_thing_base;
    CHECK(square >= 0 && square < TAIL_SIZE && link >= 0 && link + 1 < TAIL_SIZE &&
          dungeon.square_first_thing_count > 0);
    /* Change a raw square flag and exchange two first-Thing links. */
    {
        uint8_t first_link[2];
        uint16_t first = (uint16_t)(dungeon.raw_data[link] |
            ((uint16_t)dungeon.raw_data[link + 1] << 8));
        uint16_t second = (uint16_t)(dungeon.raw_data[link + 2] |
            ((uint16_t)dungeon.raw_data[link + 3] << 8));
        CHECK(dungeon.square_first_thing_count >= 2 && first != second &&
              csb_v1_dungeon_get_thing_record(&dungeon, first, NULL, NULL, NULL) &&
              csb_v1_dungeon_get_thing_record(&dungeon, second, NULL, NULL, NULL));
        memcpy(first_link, dungeon.raw_data + link, 2u);
        memcpy(dungeon.raw_data + link, dungeon.raw_data + link + 2, 2u);
        memcpy(dungeon.raw_data + link + 2, first_link, 2u);
    }
    dungeon.raw_data[square] ^= 1u;
    CHECK(csb_v1_dungeon_encode_le_tail_pc34_compat(&dungeon, encoded, TAIL_SIZE + 2u));
    for (i = 0u; i < TAIL_SIZE; ++i) checksum = (uint16_t)(checksum + encoded[i]);
    CHECK(encoded[TAIL_SIZE] == (uint8_t)checksum && encoded[TAIL_SIZE + 1] == (uint8_t)(checksum >> 8));
    memset(&restored, 0, sizeof(restored));
    CHECK(csb_v1_dungeon_load_source_bytes(&restored, encoded, TAIL_SIZE) == 0);
    CHECK(restored.raw_data[square] == dungeon.raw_data[square] &&
          memcmp(restored.raw_data + link, dungeon.raw_data + link, 4u) == 0);
    csb_v1_dungeon_free(&restored);
    csb_v1_dungeon_free(&dungeon);
    free(encoded); free(original);
    puts("PASS: F31 native dungeon tail and changed square/Thing link roundtrip");
    return 0;
}

static int test_atari(const char *path)
{
    uint8_t *save = NULL, *encoded, *normalized;
    size_t size = 0u, i;
    CSB_V1_AtariSaveInfo info;
    CSB_V1_DungeonData dungeon, restored;
    uint16_t checksum = 0u;
    int square, link;
    if (strstr(path, "::")) {
        CHECK(asset_read_virtual_path_alloc(path, &save, &size));
    } else {
        FILE *file = fopen(path, "rb");
        long length;
        CHECK(file && fseek(file, 0, SEEK_END) == 0 && (length = ftell(file)) > 0 &&
              fseek(file, 0, SEEK_SET) == 0);
        size = (size_t)length;
        save = (uint8_t *)malloc(size);
        CHECK(save && fread(save, 1u, size, file) == size && fclose(file) == 0);
    }
    CHECK(csb_v1_atari_save_decode_pc34_compat(save, size, &info) ==
          CSB_V1_ATARI_SAVE_OK && info.dungeon_size > 2u);
    /* F0422's final two bytes are the checksum, not dungeon data. */
    info.dungeon_size -= 2u;
    for (i = 0u; i < info.dungeon_size; ++i)
        checksum = (uint16_t)(checksum + save[info.dungeon_offset + i]);
    CHECK(save[info.dungeon_offset + info.dungeon_size] == (uint8_t)(checksum >> 8) &&
          save[info.dungeon_offset + info.dungeon_size + 1u] == (uint8_t)checksum);
    checksum = 0u;
    encoded = (uint8_t *)malloc(info.dungeon_size + 2u);
    normalized = (uint8_t *)malloc(info.dungeon_size);
    CHECK(encoded && normalized);
    memcpy(normalized, save + info.dungeon_offset, info.dungeon_size);
    CHECK(csb_v1_dungeon_normalize_big_endian_tail_pc34_compat(
        normalized, (int)info.dungeon_size));
    memset(&dungeon, 0, sizeof(dungeon));
    CHECK(csb_v1_dungeon_load_source_bytes(&dungeon, normalized,
          (int)info.dungeon_size) == 0);
    CHECK(csb_v1_dungeon_encode_be_tail_pc34_compat(
        &dungeon, encoded, info.dungeon_size + 2u));
    CHECK(memcmp(encoded, save + info.dungeon_offset, info.dungeon_size + 2u) == 0);
    square = dungeon.level_offsets[0];
    link = dungeon.square_first_thing_base;
    CHECK(dungeon.square_first_thing_count >= 2 && square >= 0 && link >= 0 &&
          (size_t)link + 3u < info.dungeon_size);
    {
        uint8_t first_link[2];
        uint16_t first = (uint16_t)(dungeon.raw_data[link] |
            ((uint16_t)dungeon.raw_data[link + 1] << 8));
        uint16_t second = (uint16_t)(dungeon.raw_data[link + 2] |
            ((uint16_t)dungeon.raw_data[link + 3] << 8));
        CHECK(first != second && csb_v1_dungeon_get_thing_record(
            &dungeon, first, NULL, NULL, NULL) && csb_v1_dungeon_get_thing_record(
            &dungeon, second, NULL, NULL, NULL));
        memcpy(first_link, dungeon.raw_data + link, 2u);
        memcpy(dungeon.raw_data + link, dungeon.raw_data + link + 2, 2u);
        memcpy(dungeon.raw_data + link + 2, first_link, 2u);
    }
    dungeon.raw_data[square] ^= 1u;
    CHECK(csb_v1_dungeon_encode_be_tail_pc34_compat(
        &dungeon, encoded, info.dungeon_size + 2u));
    for (i = 0u; i < info.dungeon_size; ++i)
        checksum = (uint16_t)(checksum + encoded[i]);
    CHECK(encoded[info.dungeon_size] == (uint8_t)(checksum >> 8) &&
          encoded[info.dungeon_size + 1u] == (uint8_t)checksum);
    memcpy(normalized, encoded, info.dungeon_size);
    CHECK(csb_v1_dungeon_normalize_big_endian_tail_pc34_compat(
        normalized, (int)info.dungeon_size));
    memset(&restored, 0, sizeof(restored));
    CHECK(csb_v1_dungeon_load_source_bytes(&restored, normalized,
          (int)info.dungeon_size) == 0);
    CHECK(restored.raw_data[square] == dungeon.raw_data[square] &&
          memcmp(restored.raw_data + link, dungeon.raw_data + link, 4u) == 0);
    csb_v1_dungeon_free(&restored);
    csb_v1_dungeon_free(&dungeon);
    free(normalized); free(encoded); free(save);
    puts("PASS: Atari native dungeon tail and changed square/Thing links roundtrip");
    return 0;
}

int main(void)
{
    const char *fmtowns = getenv("FIRESTAFF_CSB_FMTOWNS_MINI");
    const char *atari = getenv("FIRESTAFF_CSB_ATARI_MINI");
    if ((!fmtowns || !fmtowns[0]) && (!atari || !atari[0])) return 77;
    if (fmtowns && fmtowns[0] && test_fmtowns() != 0) return 1;
    if (atari && atari[0] && test_atari(atari) != 0) return 1;
    return 0;
}

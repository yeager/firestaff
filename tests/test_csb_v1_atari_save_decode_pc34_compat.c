#include "csb_v1_atari_save_decode_pc34_compat.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "asset_find_by_hash.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_file(const char *path, uint8_t **out, size_t *out_size)
{
    FILE *fp;
    long length;
    uint8_t *bytes;
    if (!path || !out || !out_size) return 0;
    fp = fopen(path, "rb");
    if (!fp) return 0;
    if (fseek(fp, 0, SEEK_END) != 0 || (length = ftell(fp)) < 1 ||
        fseek(fp, 0, SEEK_SET) != 0) { fclose(fp); return 0; }
    bytes = (uint8_t *)malloc((size_t)length);
    if (!bytes || fread(bytes, 1u, (size_t)length, fp) != (size_t)length) {
        free(bytes); fclose(fp); return 0;
    }
    fclose(fp); *out = bytes; *out_size = (size_t)length; return 1;
}

/* A supplied CSB Utility STX owns MINI.DAT as a virtual member.  Test the
 * same bounded-RAM representation the runtime uses; never demand that an
 * operator unpack the save merely to satisfy this real-media regression. */
static int read_source_path(const char *path, uint8_t **out, size_t *out_size)
{
    if (path && strstr(path, "::"))
        return asset_read_virtual_path_alloc(path, out, out_size);
    return read_file(path, out, out_size);
}

static int run_metadata_tail_boundary_test(void)
{
    uint8_t six_missing[63] = { 0 };
    uint8_t seven_missing[63] = { 0 };
    uint8_t strict[63] = { 0 };
    uint8_t *fixtures[] = { six_missing, seven_missing, strict };
    int index;

    /* One 1x1 map: 44-byte header + 16-byte MAP + one column word places
     * the square byte at offset 62. The map then declares six metadata
     * bytes beyond the payload, matching the authenticated Atari MINI.DAT. */
    for (index = 0; index < 3; ++index) {
        fixtures[index][4] = 1u; /* map count */
        fixtures[index][44] = 0u; /* relative raw-map offset */
        fixtures[index][52] = 0u; /* 1x1 dimensions */
        fixtures[index][53] = 0u;
        fixtures[index][54] = 0u; /* B metadata count */
        fixtures[index][55] = (uint8_t)(index == 1 ? 7u : 6u);
    }
    six_missing[62] = 0x20u; /* the complete map square remains present */
    seven_missing[62] = 0x20u;
    strict[62] = 0x20u;

    if (!csb_v1_dungeon_normalize_big_endian_save_pc34_compat(
            six_missing, (int)sizeof(six_missing))) {
        fputs("FAIL: save normalizer rejected an exactly six-byte metadata tail\n", stderr);
        return 0;
    }
    if (csb_v1_dungeon_normalize_big_endian_save_pc34_compat(
            seven_missing, (int)sizeof(seven_missing))) {
        fputs("FAIL: save normalizer accepted a seven-byte metadata tail\n", stderr);
        return 0;
    }
    if (csb_v1_dungeon_normalize_big_endian_pc34_compat(
            strict, (int)sizeof(strict))) {
        fputs("FAIL: strict dungeon normalizer accepted an incomplete metadata tail\n", stderr);
        return 0;
    }
    puts("PASS: Atari save metadata tail accepts six missing bytes and rejects seven");
    return 1;
}

int main(void)
{
    uint8_t tiny[640] = { 0 };
    const char *path = getenv("FIRESTAFF_CSB_ATARI_MINI");
    const char *corpus_path = getenv("FIRESTAFF_CSB_ATARI_SAVE_CORPUS");
    uint8_t *bytes = NULL;
    size_t size = 0u;
    CSB_V1_AtariSaveInfo info;
    CSB_V1_AtariSaveInfo patched_info;
    CSB_V1_AtariSaveGameBlock2Patch patch;
    CSB_V1_DungeonData dungeon;
    CSB_V1_PartyState party;

    if (!run_metadata_tail_boundary_test() ||
        csb_v1_atari_save_decode_pc34_compat(NULL, 0u, &info) != CSB_V1_ATARI_SAVE_ERR_NULL ||
        csb_v1_atari_save_decode_pc34_compat(tiny, sizeof(tiny), &info) != CSB_V1_ATARI_SAVE_ERR_BLOCK2_CHECKSUM) {
        return 1;
    }
    if (corpus_path && corpus_path[0]) {
        uint8_t *patched;
        if (!read_file(corpus_path, &bytes, &size) ||
            csb_v1_atari_save_decode_pc34_compat(bytes, size, &info) !=
                CSB_V1_ATARI_SAVE_OK ||
            info.champion_count < 1 || info.champion_count > CSB_V1_MAX_CHAMPIONS ||
            info.dungeon_offset >= size || info.dungeon_size == 0u) {
            free(bytes);
            return 1;
        }
        patched = (uint8_t *)malloc(size);
        if (!patched) { free(bytes); return 1; }
        memset(&patch, 0, sizeof(patch));
        patch.game_time = info.game_time + 1u;
        patch.random_seed = info.random_seed ^ 0x10203040u;
        patch.leader_hand_thing = info.leader_hand_thing;
        patch.party_x = info.party_x;
        patch.party_y = info.party_y;
        patch.party_direction = info.party_direction;
        patch.party_map_index = info.party_map_index;
        if (csb_v1_atari_save_patch_gameblock2_pc34_compat(
                bytes, size, &patch, patched, size, &patched_info) !=
                CSB_V1_ATARI_SAVE_OK ||
            patched_info.game_time != patch.game_time ||
            patched_info.random_seed != patch.random_seed ||
            patched_info.dungeon_offset != info.dungeon_offset ||
            patched_info.dungeon_size != info.dungeon_size ||
            memcmp(bytes + info.dungeon_offset,
                   patched + patched_info.dungeon_offset,
                   info.dungeon_size) != 0) {
            free(patched);
            free(bytes);
            return 1;
        }
        free(patched);
        printf("PASS: original Atari CSB corpus decodes (%d champions, dungeon at %zu)\n",
               info.champion_count, info.dungeon_offset);
        free(bytes);
        return 0;
    }
    if (!path || !path[0]) {
        puts("SKIP: FIRESTAFF_CSB_ATARI_MINI is not set");
        return 77;
    }
    if (!read_source_path(path, &bytes, &size) ||
        csb_v1_atari_save_load_dungeon_pc34_compat(bytes, size, &dungeon, &info) != CSB_V1_ATARI_SAVE_OK ||
        info.champion_count != 1 || info.party_x != 22 || info.party_y != 18 ||
        info.party_direction != 2 || info.party_map_index != 4 ||
        info.dungeon_offset != 10160u || info.dungeon_size != 32655u ||
        dungeon.level_count != 11 || !dungeon.raw_data) {
        free(bytes); return 1;
    }
    if (csb_v1_atari_save_decode_party_pc34_compat(bytes, size, &party, NULL) !=
            CSB_V1_ATARI_SAVE_OK || party.ChampionCount != 1 ||
        strcmp(party.Champions[0].Name, "HALK") != 0 ||
        strcmp(party.Champions[0].Title, "GONZO BARBARIAN") != 0 ||
        party.Champions[0].CurrentHealth != 602 ||
        party.Champions[0].MaximumStamina != 1262 ||
        party.Champions[0].Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_CUR] != 82u ||
        party.Champions[0].Slots[0] != 0xffffu) {
        csb_v1_dungeon_free(&dungeon); free(bytes); return 1;
    }
    csb_v1_dungeon_free(&dungeon);
    free(bytes);
    puts("PASS: original Atari CSB MINI.DAT decrypts to its source dungeon");
    return 0;
}

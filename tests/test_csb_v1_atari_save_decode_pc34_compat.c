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

static int run_128_map_descriptor_capacity_test(void)
{
    enum { MAPS = 128, HEADER = 44, MAP_DESC = 16,
           COLUMN_WORDS = MAPS * 2, RAW_MAP_BASE = HEADER + MAPS * MAP_DESC +
               COLUMN_WORDS, SIZE = RAW_MAP_BASE + MAPS };
    uint8_t bytes[SIZE];
    CSB_V1_DungeonData dungeon;
    int map;
    memset(bytes, 0, sizeof(bytes));
    memset(&dungeon, 0, sizeof(dungeon));
    bytes[0] = 0x07u; bytes[1] = 0x8bu; /* A31 ornament seed */
    bytes[2] = 0x00u; bytes[3] = MAPS;  /* raw-map byte count */
    bytes[4] = MAPS;                    /* source MapCount */
    bytes[5] = 0x30u;                   /* source Unreferenced byte */
    for (map = 0; map < MAPS; ++map) {
        uint8_t *desc = bytes + HEADER + map * MAP_DESC;
        desc[0] = (uint8_t)(map >> 8);
        desc[1] = (uint8_t)map;
        bytes[RAW_MAP_BASE + map] = 0x20u; /* one corridor square */
    }
    if (!csb_v1_dungeon_normalize_big_endian_save_pc34_compat(
            bytes, (int)sizeof(bytes)) ||
        csb_v1_dungeon_load_source_bytes(&dungeon, bytes,
                                         (int)sizeof(bytes)) != 0 ||
        dungeon.level_count != MAPS || dungeon.level_widths[127] != 1 ||
        dungeon.level_heights[127] != 1 ||
        dungeon.level_offsets[127] != RAW_MAP_BASE + 127) {
        csb_v1_dungeon_free(&dungeon);
        fputs("FAIL: 128-map Amiga descriptor table did not load from BE data\n",
              stderr);
        return 0;
    }
    csb_v1_dungeon_free(&dungeon);
    puts("PASS: Amiga BE dungeon accepts 128 map descriptors and opaque header padding");
    return 1;
}

/* Verify PARTY_INFO.ShieldDefense at the native F0433/F0435 boundary
 * against an authentic, independently checksum-validated save. */
static int check_shield_roundtrip(const uint8_t *bytes, size_t size,
                                  const CSB_V1_AtariSaveInfo *info,
                                  const CSB_V1_PartyState *party)
{
    CSB_V1_AtariSaveGameBlock2Patch patch = {0};
    CSB_V1_PartyState changed = *party, restored;
    uint8_t *output = (uint8_t *)malloc(size);
    int ok;
    if (!output) return 0;
    patch.game_time = info->game_time;
    patch.random_seed = info->random_seed;
    patch.leader_hand_thing = info->leader_hand_thing;
    patch.party_x = info->party_x;
    patch.party_y = info->party_y;
    patch.party_direction = info->party_direction;
    patch.party_map_index = info->party_map_index;
    changed.ShieldDefense = 53;
    changed.FireShieldDefense = 41;
    changed.SpellShieldDefense = 37;
    changed.Event73CountThievesEye = 17u;
    changed.Event71CountInvisibility = 29u;
    changed.ScentStateValid = 1u;
    changed.Event79CountFootprints = 3u;
    changed.ScentCount = 2u;
    changed.FreezeLifeTicks = 7u;
    changed.FirstScentIndex = 0u;
    changed.LastScentIndex = 2u;
    changed.ScentWords[0] = (uint16_t)(17u | (9u << 5) | (4u << 10));
    changed.ScentWords[1] = (uint16_t)(3u | (21u << 5) | (12u << 10));
    changed.ScentStrengths[0] = 24u;
    changed.ScentStrengths[1] = 71u;
    changed.Champions[0].MagicMapWizardSpellCount = 2;
    changed.Champions[0].MagicMapNinjaSpellCount = 3;
    changed.Champions[0].MagicMapFighterSpellCount = 4;
    changed.Champions[0].MagicMapPriestSpellDirectionOrdinal = 2;
    changed.Champions[0].MagicMapPriestLocationWord = 0x1234;
    ok = csb_v1_atari_save_patch_gameblock2_and_party_pc34_compat(
             bytes, size, &patch, &changed, output, size, NULL) == CSB_V1_ATARI_SAVE_OK &&
         csb_v1_atari_save_decode_party_pc34_compat(output, size, &restored, NULL) ==
             CSB_V1_ATARI_SAVE_OK && restored.ShieldDefense == 53 &&
         restored.FireShieldDefense == 41 && restored.SpellShieldDefense == 37 &&
         restored.Event73CountThievesEye == 17u &&
         restored.Event71CountInvisibility == 29u &&
         restored.ScentStateValid && restored.Event79CountFootprints == 3u &&
         restored.ScentCount == 2u && restored.FreezeLifeTicks == 7u &&
         restored.FirstScentIndex == 0u && restored.LastScentIndex == 2u &&
         restored.ScentWords[0] == changed.ScentWords[0] &&
         restored.ScentWords[1] == changed.ScentWords[1] &&
         restored.ScentStrengths[0] == 24u && restored.ScentStrengths[1] == 71u &&
         restored.Champions[0].MagicMapWizardSpellCount == 2 &&
         restored.Champions[0].MagicMapNinjaSpellCount == 3 &&
         restored.Champions[0].MagicMapFighterSpellCount == 4 &&
         restored.Champions[0].MagicMapPriestSpellDirectionOrdinal == 2 &&
         restored.Champions[0].MagicMapPriestLocationWord == 0x1234;
    free(output);
    if (!ok) fputs("FAIL: native PARTY_INFO shield roundtrip\n", stderr);
    return ok;
}

int main(void)
{
    uint8_t tiny[640] = { 0 };
    const char *path = getenv("FIRESTAFF_CSB_ATARI_MINI");
    const char *amiga_mini = getenv("FIRESTAFF_CSB_AMIGA_MINI");
    const char *corpus_path = getenv("FIRESTAFF_CSB_ATARI_SAVE_CORPUS");
    uint8_t *bytes = NULL;
    size_t size = 0u;
    CSB_V1_AtariSaveInfo info;
    CSB_V1_AtariSaveInfo patched_info;
    CSB_V1_AtariSaveGameBlock2Patch patch;
    CSB_V1_DungeonData dungeon;
    CSB_V1_PartyState party;

    if (!run_metadata_tail_boundary_test() ||
        !run_128_map_descriptor_capacity_test() ||
        csb_v1_atari_save_decode_pc34_compat(NULL, 0u, &info) != CSB_V1_ATARI_SAVE_ERR_NULL ||
        csb_v1_atari_save_decode_pc34_compat(tiny, sizeof(tiny), &info) != CSB_V1_ATARI_SAVE_ERR_BLOCK2_CHECKSUM) {
        return 1;
    }
    if (amiga_mini && amiga_mini[0]) {
        int load_result;
        uint8_t *normalization_probe;
        if (!read_source_path(amiga_mini, &bytes, &size) ||
            csb_v1_atari_save_decode_pc34_compat(bytes, size, &info) !=
                CSB_V1_ATARI_SAVE_OK ||
            info.initial_word_magic != 0xdeadu ||
            info.champion_count != 1 ||
            info.party_map_index != 4 || info.party_x != 22 ||
            info.party_y != 18 || info.party_direction != 2 ||
            info.portrait_data_bytes != 1856u ||
            info.dungeon_offset != 10098u || info.dungeon_size != 32688u) {
            free(bytes);
            fputs("FAIL: authentic Amiga MINI.DAT save-block boundary/pose\n",
                  stderr);
            return 1;
        }
        if (csb_v1_atari_save_decode_party_pc34_compat(
                bytes, size, &party, NULL) != CSB_V1_ATARI_SAVE_OK ||
            party.ChampionCount != 1) {
            free(bytes);
            fputs("FAIL: authentic Amiga MINI.DAT compact champion section\n",
                  stderr);
            return 1;
        }
        if (!check_shield_roundtrip(bytes, size, &info, &party)) {
            free(bytes); return 1;
        }
        {
            /* F0516 converts the source's ST-interleaved planes into the
             * Amiga portrait. Check every pixel independently, then mutate
             * one pixel and verify F0515 writes exactly its plane bit. */
            const size_t portrait_offset = info.dungeon_offset - info.portrait_data_bytes;
            const uint8_t *source = bytes + portrait_offset;
            uint8_t *patched = (uint8_t *)malloc(size);
            CSB_V1_AtariSaveGameBlock2Patch portrait_patch = {0};
            CSB_V1_PartyState restored;
            size_t x, y, plane, bit_offset = 12u * 16u + 8u;
            if (!patched) { free(bytes); return 1; }
            for (y = 0u; y < 29u; ++y) {
                for (x = 0u; x < 32u; ++x) {
                    unsigned int color = 0u;
                    unsigned int packed = party.Champions[0].Portrait[y * 16u + x / 2u];
                    for (plane = 0u; plane < 4u; ++plane) {
                        size_t offset = y * 16u + (x / 16u) * 8u + plane * 2u +
                                        (x % 16u) / 8u;
                        if (source[offset] & (0x80u >> (x & 7u))) color |= 1u << plane;
                    }
                    if (((x & 1u) ? packed & 15u : packed >> 4) != color) {
                        free(patched); free(bytes);
                        fputs("FAIL: Amiga portrait source plane conversion\n", stderr);
                        return 1;
                    }
                }
            }
            party.Champions[0].Portrait[12u * 16u + 17u / 2u] ^= 1u;
            portrait_patch.game_time = info.game_time;
            portrait_patch.random_seed = info.random_seed;
            portrait_patch.leader_hand_thing = info.leader_hand_thing;
            portrait_patch.party_x = info.party_x;
            portrait_patch.party_y = info.party_y;
            portrait_patch.party_direction = info.party_direction;
            portrait_patch.party_map_index = info.party_map_index;
            if (csb_v1_atari_save_patch_gameblock2_and_party_pc34_compat(
                    bytes, size, &portrait_patch, &party, patched, size, NULL) !=
                    CSB_V1_ATARI_SAVE_OK ||
                patched[portrait_offset + bit_offset] != (uint8_t)(source[bit_offset] ^ 0x40u) ||
                memcmp(patched + portrait_offset, source, bit_offset) != 0 ||
                memcmp(patched + portrait_offset + bit_offset + 1u,
                       source + bit_offset + 1u, info.portrait_data_bytes - bit_offset - 1u) != 0 ||
                csb_v1_atari_save_decode_party_pc34_compat(patched, size, &restored, NULL) !=
                    CSB_V1_ATARI_SAVE_OK ||
                memcmp(restored.Champions[0].Portrait, party.Champions[0].Portrait, 464u) != 0) {
                free(patched); free(bytes);
                fputs("FAIL: Amiga portrait mutation roundtrip\n", stderr);
                return 1;
            }
            free(patched);
        }
        normalization_probe = (uint8_t *)malloc(info.dungeon_size);
        if (!normalization_probe) { free(bytes); return 1; }
        memcpy(normalization_probe, bytes + info.dungeon_offset,
               info.dungeon_size);
        if (!csb_v1_dungeon_normalize_big_endian_save_pc34_compat(
                normalization_probe, (int)info.dungeon_size)) {
            fprintf(stderr, "Amiga dungeon BE header: seed=%04x raw=%04x maps=%u pad=%02x text=%04x initial=%04x squares=%04x\n",
                (unsigned)((normalization_probe[0] << 8) | normalization_probe[1]),
                (unsigned)((normalization_probe[2] << 8) | normalization_probe[3]),
                normalization_probe[4], normalization_probe[5],
                (unsigned)((normalization_probe[6] << 8) | normalization_probe[7]),
                (unsigned)((normalization_probe[8] << 8) | normalization_probe[9]),
                (unsigned)((normalization_probe[10] << 8) | normalization_probe[11]));
            free(normalization_probe); free(bytes);
            fputs("FAIL: authentic Amiga dungeon normalization rejected\n", stderr);
            return 1;
        }
        free(normalization_probe);
        memset(&dungeon, 0, sizeof(dungeon));
        load_result = csb_v1_atari_save_load_dungeon_pc34_compat(
            bytes, size, &dungeon, NULL);
        if (load_result != CSB_V1_ATARI_SAVE_OK ||
            dungeon.level_count != 11 || dungeon.square_bytes != 1 ||
            dungeon.level_widths[4] <= 22 || dungeon.level_heights[4] <= 18 ||
            csb_v1_dungeon_get_raw_square(
                &dungeon, info.party_map_index, info.party_x, info.party_y) < 0) {
            fprintf(stderr,
                "FAIL: authentic Amiga MINI.DAT dungeon failed source load (%d, maps %d)\n",
                load_result, dungeon.level_count);
            csb_v1_dungeon_free(&dungeon);
            free(bytes);
            return 1;
        }
        {
            const int square = csb_v1_dungeon_get_raw_square(
                &dungeon, info.party_map_index, info.party_x, info.party_y);
            const int first = csb_v1_dungeon_get_first_thing(
                &dungeon, info.party_map_index, info.party_x, info.party_y);
            const uint16_t object = csb_v1_dungeon_f0162_get_square_first_object_pc34(
                &dungeon, info.party_map_index, info.party_x, info.party_y);
            const int object_type = (object >> 10) & 0x0f;
            const int object_index = object & 0x03ff;
            if (square != 0x30 || first < 0 ||
                (((unsigned)first >> 10) & 0x0fu) !=
                    CSB_V1_THING_TYPE_ACTUATOR ||
                object == 0xfffeu || object_type != 5 ||
                object_index >= dungeon.thing_type_counts[object_type]) {
                fputs("FAIL: A31 start-cell F0162 did not skip its actuator to the source weapon\n",
                      stderr);
                csb_v1_dungeon_free(&dungeon);
                free(bytes);
                return 1;
            }
            printf("Amiga campaign pose square=0x%02x head=0x%04x first-object=0x%04x\n",
                   square, (unsigned)first, object);
        }
        printf("PASS: authentic Amiga MINI.DAT loads %d map descriptors after "
               "%zu portrait bytes; "
               "party map %d at (%d,%d), raw square 0x%02x\n",
               dungeon.level_count, info.portrait_data_bytes,
               info.party_map_index, info.party_x,
               info.party_y, csb_v1_dungeon_get_raw_square(
                   &dungeon, info.party_map_index, info.party_x,
                   info.party_y));
        csb_v1_dungeon_free(&dungeon);
        free(bytes);
        return 0;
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
    if (!check_shield_roundtrip(bytes, size, &info, &party)) {
        csb_v1_dungeon_free(&dungeon); free(bytes); return 1;
    }
    {
        /* DEFS.H CHAMPION.Portrait is the last 464 bytes of the 800-byte
         * record. It must load, and a changed one must survive a save. */
        CSB_V1_PartyState restored;
        uint8_t *patched = (uint8_t *)malloc(size);
        size_t i, painted = 0u;
        int ok = patched != NULL;
        for (i = 0u; i < 464u; ++i)
            painted += party.Champions[0].Portrait[i] != 0u;
        memset(&patch, 0, sizeof(patch));
        patch.game_time = info.game_time;
        patch.random_seed = info.random_seed;
        patch.leader_hand_thing = info.leader_hand_thing;
        patch.party_x = info.party_x;
        patch.party_y = info.party_y;
        patch.party_direction = info.party_direction;
        patch.party_map_index = info.party_map_index;
        party.Champions[0].Portrait[200] ^= 0x35u;
        ok = ok && painted > 200u &&
            csb_v1_atari_save_patch_gameblock2_and_party_pc34_compat(
                bytes, size, &patch, &party, patched, size, NULL) ==
                CSB_V1_ATARI_SAVE_OK &&
            csb_v1_atari_save_decode_party_pc34_compat(
                patched, size, &restored, NULL) == CSB_V1_ATARI_SAVE_OK &&
            memcmp(restored.Champions[0].Portrait,
                   party.Champions[0].Portrait, 464u) == 0;
        free(patched);
        if (!ok) {
            fputs("FAIL: Atari champion portrait load and save\n", stderr);
            csb_v1_dungeon_free(&dungeon); free(bytes); return 1;
        }
    }
    csb_v1_dungeon_free(&dungeon);
    free(bytes);
    puts("PASS: original Atari CSB MINI.DAT decrypts to its source dungeon");
    return 0;
}

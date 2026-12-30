#include "csb_v1_new_adventure_pc34_compat.h"

#include "asset_find_by_hash.h"
#include "csb_v1_atari_save_decode_pc34_compat.h"
#include "redmcsb_f7090_make_new_adventure_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { PLATFORM_ATARI_ST = 1, PLATFORM_AMIGA = 3,
       DUNGEON_CSB_PRISON = 12, DUNGEON_CSB_GAME = 13,
       SAVE_MAXIMUM_BYTES = 1024 * 1024 };

static uint8_t new_adventure_random_byte(void *context)
{
    uint32_t *seed = (uint32_t *)context;
    *seed = *seed * 1103515245u + 12345u;
    return (uint8_t)(*seed >> 16);
}

/* CEDTINCI.C:206 passes the *source* game to F7020, after F7088 has copied
 * its champions (CEDTINCR.C:93). The object modifiers are therefore taken off
 * the loaded source party only, never off the one that is saved; the Atari ST
 * version has no call at all. The new party keeps them on every platform. */
static void new_adventure_keep_modifier(void *context, uint16_t champion,
                                        uint16_t slot, uint16_t thing)
{
    (void)context;
    (void)champion;
    (void)slot;
    (void)thing;
}

CSB_V1_NewAdventureResult csb_v1_new_adventure_build_pc34(
    const uint8_t *source, size_t source_size,
    const uint8_t *mini, size_t mini_size, uint32_t random_seed,
    uint8_t **out_bytes, size_t *out_size)
{
    CSB_V1_NewAdventureResult result = CSB_V1_NEW_ADVENTURE_ERR_BUILD;
    CSB_V1_AtariSaveInfo source_info, mini_info;
    CSB_V1_AtariSaveGameBlock2Patch patch;
    CSB_V1_SaveHeader unused_source, unused_destination;
    CSB_V1_PartyState *party, *destination;
    uint16_t platform = 0u, useless = 0u;
    uint8_t *bytes = NULL;

    if (!source || !mini || !out_bytes || !out_size)
        return CSB_V1_NEW_ADVENTURE_ERR_ARGUMENT;
    *out_bytes = NULL;
    *out_size = 0u;
    party = (CSB_V1_PartyState *)calloc(1u, sizeof(*party));
    destination = (CSB_V1_PartyState *)calloc(1u, sizeof(*destination));
    if (!party || !destination) goto done;
    if (csb_v1_atari_save_decode_party_pc34_compat(
            source, source_size, party, &source_info) != CSB_V1_ATARI_SAVE_OK ||
        (source_info.platform != PLATFORM_ATARI_ST &&
         source_info.platform != PLATFORM_AMIGA) || party->ChampionCount < 1) {
        result = CSB_V1_NEW_ADVENTURE_ERR_SOURCE;
        goto done;
    }
    /* F7086/F7272 criterion 3: only the prison (or a DM party) may move on. */
    if (source_info.dungeon_id != DUNGEON_CSB_PRISON) {
        result = CSB_V1_NEW_ADVENTURE_ERR_NOT_PRISON;
        goto done;
    }
    if (csb_v1_atari_save_decode_party_pc34_compat(
            mini, mini_size, destination, &mini_info) != CSB_V1_ATARI_SAVE_OK ||
        mini_info.platform != source_info.platform ||
        mini_info.dungeon_id != DUNGEON_CSB_GAME) goto done;

    memcpy(destination->Champions, party->Champions,
           sizeof(destination->Champions));
    memset(&unused_source, 0, sizeof(unused_source));
    memset(&unused_destination, 0, sizeof(unused_destination));
    if (!redmcsb_f7090_make_new_adventure_pc34(
            &unused_source, source_info.platform, &unused_destination,
            &platform, &useless, party, destination,
            (uint16_t)party->ChampionCount, new_adventure_random_byte,
            new_adventure_keep_modifier, &random_seed)) goto done;

    /* Everything but the champions comes from MINI.DAT. */
    memset(&patch, 0, sizeof(patch));
    patch.game_time = mini_info.game_time;
    patch.random_seed = mini_info.random_seed;
    patch.leader_hand_thing = mini_info.leader_hand_thing;
    patch.party_x = mini_info.party_x;
    patch.party_y = mini_info.party_y;
    patch.party_direction = mini_info.party_direction;
    patch.party_map_index = mini_info.party_map_index;
    bytes = (uint8_t *)malloc(mini_size);
    if (!bytes ||
        csb_v1_atari_save_patch_gameblock2_and_party_pc34_compat(
            mini, mini_size, &patch, destination, bytes, mini_size, NULL) !=
            CSB_V1_ATARI_SAVE_OK ||
        csb_v1_atari_save_adopt_identity_pc34_compat(
            bytes, mini_size, source, source_size) != CSB_V1_ATARI_SAVE_OK)
        goto done;
    *out_bytes = bytes;
    *out_size = mini_size;
    bytes = NULL;
    result = CSB_V1_NEW_ADVENTURE_OK;
done:
    free(bytes);
    free(destination);
    free(party);
    return result;
}

static int new_adventure_read_source(const char *path, uint8_t **out_bytes,
                                     size_t *out_size,
                                     CSB_V1_AtariSaveInfo *out_info)
{
    *out_bytes = NULL;
    *out_size = 0u;
    if (!path || !path[0] ||
        !asset_read_path_alloc(path, out_bytes, out_size) ||
        *out_size > SAVE_MAXIMUM_BYTES ||
        csb_v1_atari_save_decode_pc34_compat(*out_bytes, *out_size,
                                             out_info) !=
            CSB_V1_ATARI_SAVE_OK) {
        free(*out_bytes);
        *out_bytes = NULL;
        return 0;
    }
    return 1;
}

int csb_v1_new_adventure_source_ready_pc34(const char *source_path)
{
    CSB_V1_AtariSaveInfo info;
    uint8_t *bytes;
    size_t size;

    if (!new_adventure_read_source(source_path, &bytes, &size, &info)) return 0;
    free(bytes);
    return info.dungeon_id == DUNGEON_CSB_PRISON && info.champion_count > 0 &&
        (info.platform == PLATFORM_ATARI_ST || info.platform == PLATFORM_AMIGA);
}

int csb_v1_new_adventure_save_platform_pc34(const char *path)
{
    CSB_V1_AtariSaveInfo info;
    uint8_t *bytes;
    size_t size;

    if (!new_adventure_read_source(path, &bytes, &size, &info)) return 0;
    free(bytes);
    return info.platform == PLATFORM_ATARI_ST || info.platform == PLATFORM_AMIGA
        ? (int)info.platform : 0;
}

int csb_v1_new_adventure_destination_pc34(const char *source_path,
                                          char *out, size_t out_size)
{
    const char *slash, *backslash;
    size_t directory;
    int number;

    if (!source_path || !source_path[0] || !out || out_size == 0u) return 0;
    slash = strrchr(source_path, '/');
    backslash = strrchr(source_path, '\\');
    if (backslash && (!slash || backslash > slash)) slash = backslash;
    directory = slash ? (size_t)(slash - source_path) + 1u : 0u;
    if (directory > 900u) return 0;
    for (number = 1; number < 100; ++number) {
        FILE *existing;
        int length = number == 1
            ? snprintf(out, out_size, "%.*sfirestaff-csb-adventure.sav",
                       (int)directory, source_path)
            : snprintf(out, out_size, "%.*sfirestaff-csb-adventure%d.sav",
                       (int)directory, source_path, number);
        if (length < 0 || (size_t)length >= out_size) return 0;
        existing = fopen(out, "rb");
        if (!existing) return 1;
        fclose(existing);
    }
    return 0;
}

CSB_V1_NewAdventureResult csb_v1_new_adventure_create_file_pc34(
    const char *data_dir, const char *source_path,
    const char *destination_path, int language, uint32_t random_seed)
{
    /* MINI.DAT as read from the original Utility Disks. */
    static const char *const atari_st[] = {
        "531ea104a2fbc2011ea73d11f274c57d", /* 2.0 and 2.1 English */
        NULL };
    static const char *const amiga[] = {
        "c36c341624b19626d0da25d688ed2bed", /* English release 2 and 3 */
        "7988c5fb1a0baa2bdad6d4687fe30fe3", /* English release 1 */
        "ee3bed007a93d65c003e547d635e18e3", /* French, MINIF.DAT */
        "539e9da346eda3ae42a9476be8c7761e", /* German, MINIG.DAT */
        NULL };
    static const int amiga_order[3][4] = {
        { 0, 1, 2, 3 }, { 2, 0, 1, 3 }, { 3, 0, 1, 2 } };
    CSB_V1_NewAdventureResult result;
    CSB_V1_AtariSaveInfo info;
    char (*paths)[ASSET_PATH_MAX] = NULL;
    char stage[1024];
    int matched[4] = { 0 };
    uint8_t *source = NULL, *mini = NULL, *output = NULL;
    size_t source_size = 0u, mini_size = 0u, output_size = 0u;
    int count, i, length, chosen = -1;
    FILE *file;

    if (!data_dir || !data_dir[0] || !destination_path || !destination_path[0])
        return CSB_V1_NEW_ADVENTURE_ERR_ARGUMENT;
    if (!new_adventure_read_source(source_path, &source, &source_size, &info) ||
        info.champion_count < 1 || (info.platform != PLATFORM_ATARI_ST &&
                                    info.platform != PLATFORM_AMIGA)) {
        result = CSB_V1_NEW_ADVENTURE_ERR_SOURCE;
        goto done;
    }
    if (info.dungeon_id != DUNGEON_CSB_PRISON) {
        result = CSB_V1_NEW_ADVENTURE_ERR_NOT_PRISON;
        goto done;
    }
    result = CSB_V1_NEW_ADVENTURE_ERR_NO_MINI;
    count = info.platform == PLATFORM_AMIGA ? 4 : 1;
    paths = (char (*)[ASSET_PATH_MAX])calloc((size_t)count, sizeof(*paths));
    if (!paths || asset_find_all_by_md5_list(
            data_dir, count == 4 ? amiga : atari_st, paths, matched, count,
            8) < 1) goto done;
    for (i = 0; i < count && chosen < 0; ++i) {
        int candidate = count == 4
            ? amiga_order[language >= 0 && language < 3 ? language : 0][i] : i;
        if (matched[candidate]) chosen = candidate;
    }
    if (chosen < 0 ||
        !asset_read_path_alloc(paths[chosen], &mini, &mini_size)) goto done;
    result = csb_v1_new_adventure_build_pc34(source, source_size, mini,
                                              mini_size, random_seed,
                                              &output, &output_size);
    if (result != CSB_V1_NEW_ADVENTURE_OK) goto done;
    result = CSB_V1_NEW_ADVENTURE_ERR_WRITE;
    length = snprintf(stage, sizeof(stage), "%s.firestaff-adventure",
                      destination_path);
    if (length < 0 || (size_t)length >= sizeof(stage) ||
        !(file = fopen(stage, "wb"))) goto done;
    i = fwrite(output, 1u, output_size, file) == output_size;
    if (fclose(file) != 0) i = 0;
#if defined(_WIN32)
    if (i) (void)remove(destination_path);
#endif
    if (i && rename(stage, destination_path) == 0)
        result = CSB_V1_NEW_ADVENTURE_OK;
    else
        (void)remove(stage);
done:
    free(paths);
    free(output);
    free(mini);
    free(source);
    return result;
}

/* Synthetic packed original-layout regression; no original-media claim.
 * LOADSAVE.C F0434:1985-2029 adds 300 rows on NewGame only. */
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v1_dungeon_world_pc34_compat.h"
#include "csb_v1_runtime_pc34_compat.h"
#include "asset_find_by_hash.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#if defined(_WIN32)
#include <direct.h>
#include <process.h>
#define TEST_MKDIR(path) _mkdir(path)
#define TEST_RMDIR(path) _rmdir(path)
static int test_pid(void) { return _getpid(); }
#else
#include <sys/stat.h>
#include <unistd.h>
#define TEST_MKDIR(path) mkdir((path), 0700)
#define TEST_RMDIR(path) rmdir(path)
static int test_pid(void) { return (int)getpid(); }
#endif

static int failures, checks;
#define CHECK(c, label) do { ++checks; if (!(c)) { ++failures; \
    fprintf(stderr, "FAIL reserve: %s line %d\n", label, __LINE__); } } while (0)
#ifdef CSB_TEST_WRAP_MALLOC
static int fail_next_malloc;
static int fail_reserve_malloc;
static int blocked_reserve_allocations;
void *__real_malloc(size_t size);
void *__wrap_malloc(size_t size)
{
    if (fail_next_malloc) { fail_next_malloc = 0; return NULL; }
    if (fail_reserve_malloc && size == 698u) {
        ++blocked_reserve_allocations;
        return NULL;
    }
    return __real_malloc(size);
}
#endif
static void put16(unsigned char *raw, int offset, unsigned value)
{
    raw[offset] = (unsigned char)value;
    raw[offset + 1] = (unsigned char)(value >> 8);
}
static unsigned get16(const unsigned char *raw, int offset)
{
    return raw[offset] | ((unsigned)raw[offset + 1] << 8);
}
/* Two full SFT rows: a linked weapon and door. A second allocated weapon
 * is unlinked, so placing it consumes capacity without freeing a source. */
static void fixture(unsigned char raw[98])
{
    memset(raw, 0, 98);
    put16(raw, 2, 6); /* native map byte count */
    raw[4] = 1; put16(raw, 6, 2); put16(raw, 10, 2);
    put16(raw, 12, 1); put16(raw, 12 + 5 * 2, 2);
    put16(raw, 44 + 8, (2u << 6) | (1u << 11)); /* 3x2 */
    put16(raw, 60, 0); put16(raw, 62, 1); put16(raw, 64, 2);
    put16(raw, 66, 5u << 10); put16(raw, 68, 0);
    put16(raw, 70, 0x1234); put16(raw, 72, 0xabcd); /* text */
    put16(raw, 74, 0xfffe); put16(raw, 76, 0x5566); /* door */
    put16(raw, 78, 0xfffe); put16(raw, 80, 0x7788); /* weapon0 */
    put16(raw, 82, 0xfffe); put16(raw, 84, 0x99aa); /* weapon1 */
    for (int i = 86; i < 92; ++i) raw[i] = 1u << 5;
    raw[86] |= 0x10; raw[88] |= 0x10;
    for (int i = 92; i < 98; ++i) raw[i] = (unsigned char)(i + 1);
}
static int initialize(CSB_V1_DungeonData *d)
{
#ifdef CSB_TEST_BASELINE_NO_NEWGAME_RESERVE
    (void)d;
    return 0;
#else
    return csb_v1_dungeon_initialize_new_game_sft_pc34(d);
#endif
}
static void unchanged_failure(CSB_V1_DungeonData *d, const char *label)
{
    CSB_V1_DungeonData before = *d;
    unsigned char bytes[98];
    memcpy(bytes, d->raw_data, sizeof(bytes));
    CHECK(initialize(d) < 0, label);
    CHECK(memcmp(d, &before, sizeof(before)) == 0 &&
          memcmp(d->raw_data, bytes, sizeof(bytes)) == 0,
          "failure leaves struct, ownership and raw bytes unchanged");
}
/* Exercise the public C201 replacement with a hash-pinned synthetic
 * custom source package. Using the same path for its active owner and
 * selected candidate avoids weakening the original/custom admission gate.
 * These bytes are generated fixture data, never original game media. */
static void bonus_replacement(void)
{
    const char *scratch = getenv("FIRESTAFF_TEST_SCRATCH");
    char root[ASSET_PATH_MAX], path[ASSET_PATH_MAX], md5[33];
    unsigned char raw[98];
    CSB_V1_DungeonData *old = NULL;
    CSB_V1_RuntimeProfile *profile = NULL;
    FILE *file;
    int n;
    if (!scratch || !scratch[0]) scratch = ".";
    n = snprintf(root, sizeof(root), "%s/csb-reserve-bonus-%d", scratch,
                 test_pid());
    CHECK(n > 0 && (size_t)n < sizeof(root), "bounded bonus scratch path");
    if (n <= 0 || (size_t)n >= sizeof(root)) return;
    n = snprintf(path, sizeof(path), "%s/DUNGEONB.DAT", root);
    CHECK(n > 0 && (size_t)n < sizeof(path), "bounded bonus file path");
    if (n <= 0 || (size_t)n >= sizeof(path)) return;
    int created = TEST_MKDIR(root);
    CHECK(created == 0, "create owned bonus fixture directory");
    if (created != 0) return;
    fixture(raw);
    file = fopen(path, "wb");
    CHECK(file != NULL, "open generated bonus source fixture");
    if (!file) { (void)TEST_RMDIR(root); return; }
    size_t written = fwrite(raw, 1, sizeof(raw), file);
    int closed = fclose(file);
    CHECK(written == sizeof(raw) && closed == 0,
          "write generated bonus source fixture");
    if (written != sizeof(raw) || closed != 0) goto cleanup;
    int hashed = asset_file_md5_hex(path, md5);
    CHECK(hashed == 1, "hash-pin the exact generated source package");
    if (!hashed) goto cleanup;
    old = calloc(1, sizeof(*old));
    profile = calloc(1, sizeof(*profile));
    CHECK(old && profile, "allocate owned bonus runtime and dungeon");
    if (!old || !profile) goto cleanup;
    csb_v1_runtime_init(profile, NULL);
    CHECK(csb_v1_dungeon_load_source_bytes(old, raw, sizeof(raw)) == 0 &&
          initialize(old) == 0, "initialize the old live source world");
    if (!old->raw_data || old->raw_size != 698) goto cleanup;
    profile->dungeon_handle = old;
    profile->dungeon_path = path;
    profile->dungeon_asset.path = path;
    profile->load_bonus_dungeon = 1;
    profile->custom_bonus_dungeon_registered = 1;
    snprintf(profile->custom_bonus_dungeon_path,
             sizeof(profile->custom_bonus_dungeon_path), "%s", path);
    snprintf(profile->custom_bonus_dungeon_md5,
             sizeof(profile->custom_bonus_dungeon_md5), "%s", md5);
    snprintf(profile->dungeon_package_md5,
             sizeof(profile->dungeon_package_md5), "%s", md5);
    snprintf(profile->dungeon_save_namespace,
             sizeof(profile->dungeon_save_namespace), "csb-%s", md5);
    profile->champion_count = profile->party_state.ChampionCount = 1;
    snprintf(profile->party_state.Champions[0].Name,
             sizeof(profile->party_state.Champions[0].Name), "RESERVE");
    profile->party_state.Champions[0].CurrentHealth = 101;
    profile->party_state.Champions[0].CurrentMana = 37;
    CSB_V1_PartyState party_before = profile->party_state;
    csb_v1_dungeon_set_current(old);
    csb_v1_dungeon_set_current_level(0);
    CHECK(csb_v1_runtime_bonus_dungeon_active_owner_admitted(profile),
          "public bonus owner gate admits the exact hash-pinned package");
#ifdef CSB_TEST_WRAP_MALLOC
    CSB_V1_RuntimeProfile *before = malloc(sizeof(*before));
    CHECK(before != NULL, "allocate bonus failure-state snapshot");
    if (before) {
        unsigned char before_raw[698];
        CSB_V1_DungeonData before_dungeon = *old;
        *before = *profile;
        memcpy(before_raw, old->raw_data, sizeof(before_raw));
        blocked_reserve_allocations = 0;
        fail_reserve_malloc = 1;
        int result = csb_v1_runtime_try_load_bonus_dungeon(profile);
        fail_reserve_malloc = 0;
        CHECK(result == 0 && blocked_reserve_allocations > 0,
              "bonus reserve allocation failure rejects before publication");
        CHECK(csb_v1_dungeon_get_current() == old &&
              csb_v1_dungeon_get_current_level() == 0 &&
              memcmp(profile, before, sizeof(*before)) == 0 &&
              memcmp(old, &before_dungeon, sizeof(*old)) == 0 &&
              memcmp(old->raw_data, before_raw, sizeof(before_raw)) == 0,
              "failed bonus initialization retains full profile, singleton and old world");
        free(before);
    }
#endif
    CHECK(csb_v1_runtime_try_load_bonus_dungeon(profile) == 1,
          "public C201 path publishes a fully initialized fresh source world");
    CSB_V1_DungeonData *live = profile->dungeon_handle;
    CHECK(live && csb_v1_dungeon_get_current() == live &&
          live->square_first_thing_count == 302 && live->raw_size == 698 + 3340 &&
          live->new_game_sft_reserved == 2 && live->thing_type_counts[15] == 50 &&
          get16(live->raw_data, 10) == 302,
          "bonus replacement gets one fresh SFT and Thing reserve");
    CHECK(memcmp(&profile->party_state, &party_before, sizeof(party_before)) == 0 &&
          profile->champion_count == 1 &&
          strcmp(profile->dungeon_package_md5, md5) == 0 &&
          profile->dungeon_path == profile->bonus_dungeon_path &&
          profile->dungeon_asset.path == profile->bonus_dungeon_path,
          "successful bonus replacement retains champions and publishes package ownership");
    if (live && live->square_first_thing_count == 302) {
        CHECK(csb_dungeon_move_thing_default((5u << 10) | 1u,
                                            -1, -1, 2, 1) == 0 &&
              csb_v1_dungeon_get_first_thing(live, 0, 2, 1) == ((5 << 10) | 1),
              "fresh bonus world accepts new occupancy without a source unlink");
    }
    /* The replacement has consumed/freed old on success; cleanup owns
     * whichever heap dungeon is still installed, including failure paths. */
    old = NULL;
cleanup:
    if (profile) {
        if (profile->dungeon_handle == old) old = NULL;
        csb_v1_runtime_cleanup(profile);
        free(profile);
    }
    if (old) { csb_v1_dungeon_free(old); free(old); }
    (void)remove(path);
    (void)TEST_RMDIR(root);
}

/* Source F0434 adds the exact G0236 counts to fresh banks. The packed
 * header, old Thing handles, map bytes, and saved-image parse agree. */
static void test_new_game_thing_pools(void)
{
    static const int extra[16] = {0,0,0,0,75,100,120,0,5,0,140,0,0,0,60,50};
    static const int sizes[16] = {4,6,4,8,16,4,4,4,4,8,4,0,0,0,8,4};
    unsigned char raw[98];
    CSB_V1_DungeonData d, saved, reload;
    int old_base[16], old_count[16], map_base, i;
    fixture(raw);
    memset(&d, 0, sizeof(d)); memset(&reload, 0, sizeof(reload));
    CHECK(csb_v1_dungeon_load_source_bytes(&d, raw, sizeof(raw)) == 0,
          "parse fresh pool fixture");
    if (!d.raw_data) return;
    CHECK(csb_v1_dungeon_initialize_new_game_sft_pc34(&d) == 0,
          "reserve SFT before Things");
    memcpy(old_base, d.thing_data_bases, sizeof(old_base));
    memcpy(old_count, d.thing_type_counts, sizeof(old_count));
    map_base = d.raw_map_data_base;
    CHECK(csb_v1_dungeon_initialize_new_game_things_pc34(&d) == 0 &&
          d.new_game_sft_reserved == 2, "allocate source Thing pools");
    for (i = 0; i < 16; ++i) {
        int size = sizes[i];
        CHECK(d.thing_type_counts[i] == old_count[i] + extra[i] &&
              get16(d.raw_data, 12 + i * 2) == d.thing_type_counts[i],
              "source count is published in RAM header");
        if (old_count[i])
            CHECK(memcmp(d.raw_data + d.thing_data_bases[i],
                         raw + (old_base[i] - 600), old_count[i] * size) == 0,
                  "old Thing records retain their handles and bytes");
        for (int j = old_count[i]; j < d.thing_type_counts[i]; ++j)
            CHECK(get16(d.raw_data, d.thing_data_bases[i] + j * size) == 0xffff,
                  "additional Thing is free");
    }
    CHECK(d.raw_map_data_base == map_base + 3340 &&
          memcmp(d.raw_data + d.raw_map_data_base, raw + 86, 12) == 0,
          "map suffix is unchanged after source pool expansion");
    saved = d;
    CHECK(csb_v1_dungeon_initialize_new_game_things_pc34(&d) == 0 &&
          memcmp(&saved, &d, sizeof(d)) == 0, "fresh pool expansion is idempotent");
    CHECK(csb_v1_dungeon_f0166_get_unused_thing_pc34(&d, 15, NULL, NULL) == 0x3c00,
          "fresh C15 allocation works without a disk C15");
    CHECK(csb_v1_dungeon_load_source_bytes(&reload, d.raw_data, d.raw_size) == 0 &&
          reload.thing_type_counts[15] == 50 && reload.raw_size == d.raw_size &&
          memcmp(reload.raw_data, d.raw_data, (size_t)d.raw_size) == 0,
          "saved expanded pools parse without a second allocation");
    csb_v1_dungeon_free(&reload);
    csb_v1_dungeon_free(&d);
}

/* Exercise the Firestaff container with a real parsed dungeon, including
 * legacy v12 and malformed v13 trailers. No original media is written. */
static void test_native_world_save(void)
{
    unsigned char raw[98], *bytes = NULL;
    CSB_V1_DungeonData *d = calloc(1, sizeof(*d));
    CSB_V1_RuntimeProfile *p = calloc(1, sizeof(*p)), *snapshot = malloc(sizeof(*p));
    char path[1024], bad[1024], legacy[1024];
    const char *dir = getenv("FIRESTAFF_TEST_SCRATCH");
    FILE *f;
    long len;
    int offset, old_level, image_size;
    unsigned char original;
    uint32_t version = 12;
    if (!dir || !dir[0]) dir = ".";
    if (!d || !p || !snapshot || !dir ||
        snprintf(path, sizeof(path), "%s/world-%d.fsav", dir, test_pid()) >= (int)sizeof(path) ||
        snprintf(bad, sizeof(bad), "%s/world-%d-bad.fsav", dir, test_pid()) >= (int)sizeof(bad) ||
        snprintf(legacy, sizeof(legacy), "%s/world-%d-v12.fsav", dir, test_pid()) >= (int)sizeof(legacy)) {
        CHECK(0, "world fixture allocation"); free(d); free(p); free(snapshot); return;
    }
    fixture(raw);
    if (csb_v1_dungeon_load_source_bytes(d, raw, sizeof(raw)) != 0 ||
        csb_v1_dungeon_initialize_new_game_sft_pc34(d) != 0 ||
        csb_v1_dungeon_initialize_new_game_things_pc34(d) != 0) {
        CHECK(0, "world fixture parse"); csb_v1_dungeon_free(d);
        free(d); free(p); free(snapshot); return;
    }
    csb_v1_runtime_init(p, NULL);
    p->dungeon_handle = d;
    csb_v1_dungeon_set_current(d);
    old_level = csb_v1_dungeon_get_current_level();
    offset = d->level_offsets[0];
    original = d->raw_data[offset];
    CHECK(csb_v1_runtime_save_game_to_path(p, path) == 0, "save v13 world");
    {
        unsigned char invalid_raw[128] = {0};
        CSB_V1_DungeonData invalid = {0};
        invalid.raw_data = invalid_raw;
        invalid.raw_size = sizeof(invalid_raw);
        invalid.square_bytes = 1;
        p->dungeon_handle = &invalid;
        CHECK(csb_v1_runtime_save_game_to_path(p, path) != 0,
              "reject an unreadable dungeon before replacing an existing save");
        p->dungeon_handle = d;
    }
    d->raw_data[offset] ^= 1;
    CHECK(csb_v1_runtime_load_game_from_path(p, path) == 0 &&
          p->dungeon_handle == d && csb_v1_dungeon_get_current() == d &&
          d->raw_data[offset] == original &&
          d->thing_type_counts[15] == 50 && d->new_game_sft_reserved == 2,
          "restore world and C15 without changing owner address or expanding again");
    csb_v1_runtime_init(snapshot, NULL);
    CHECK(csb_v1_runtime_load_game_from_path(snapshot, path) == 0 &&
          snapshot->dungeon_handle && snapshot->dungeon_handle != d &&
          snapshot->dungeon_handle->raw_data != d->raw_data &&
          snapshot->dungeon_handle->raw_data[offset] == original &&
          csb_v1_dungeon_get_current() == d &&
          csb_v1_dungeon_get_current_level() == old_level,
          "detached restore owns an independent dungeon and preserves singleton");
    csb_v1_runtime_cleanup(snapshot);
    f = fopen(path, "rb");
    if (!f) { CHECK(0, "read saved world"); goto done; }
    if (fseek(f, 0, SEEK_END) || (len = ftell(f)) < 524 ||
        fseek(f, 0, SEEK_SET) || !(bytes = malloc((size_t)len)) ||
        fread(bytes, 1, (size_t)len, f) != (size_t)len) {
        CHECK(0, "read complete world"); fclose(f); goto done;
    }
    fclose(f);
    memcpy(&image_size, bytes + 512 + 8, 4);
    CHECK(image_size > 0 && image_size < len - 524, "world trailer follows runtime image");
    if (image_size <= 0 || image_size >= len - 524) goto done;
    d->raw_data[offset] ^= 1;
    *snapshot = *p;
    bytes[len - 1] ^= 1;
    f = fopen(bad, "wb");
    if (f) { fwrite(bytes, 1, (size_t)len, f); fclose(f); }
    CHECK(f && csb_v1_runtime_load_game_from_path(p, bad) != 0 &&
          !memcmp(snapshot, p, sizeof(*p)) && d->raw_data[offset] != original &&
          csb_v1_dungeon_get_current() == d &&
          csb_v1_dungeon_get_current_level() == old_level,
          "reject corrupt checksum without changing live owner or state");
    CHECK(!csb_v1_runtime_can_load_resume_path(bad), "reject corrupt resume");
    bytes[len - 1] ^= 1;
    f = fopen(bad, "wb");
    if (f) { fwrite(bytes, 1, (size_t)len - 1, f); fclose(f); }
    CHECK(f && csb_v1_runtime_load_game_from_path(p, bad) != 0 &&
          !memcmp(snapshot, p, sizeof(*p)) && d->raw_data[offset] != original,
          "reject truncated world without changing live state");
    CHECK(!csb_v1_runtime_can_load_resume_path(bad), "reject truncated resume");
    memcpy(bytes + 512 + 4, &version, 4);
    f = fopen(legacy, "wb");
    if (f) { fwrite(bytes, 1, 512u + (size_t)image_size, f); fclose(f); }
    CHECK(f && csb_v1_runtime_can_load_resume_path(legacy) &&
          csb_v1_runtime_load_game_from_path(p, legacy) == 0 &&
          p->dungeon_handle == d && d->raw_data[offset] != original,
          "legacy v12 loads with its existing world unchanged");
done:
    free(bytes);
    csb_v1_runtime_cleanup(p);
    free(p); free(snapshot);
    remove(path); remove(bad); remove(legacy);
}

int main(void)
{
    unsigned char raw[98];
    CSB_V1_DungeonData d, disk;
    fixture(raw);
    memset(&d, 0, sizeof(d)); memset(&disk, 0, sizeof(disk));
    CHECK(csb_v1_dungeon_load_source_bytes(&d, raw, sizeof(raw)) == 0,
          "parse full original-format SFT");
    if (!d.raw_data) return 1;
    CHECK(d.square_first_thing_count == 2 && d.raw_size == 98 &&
          memcmp(d.raw_data, raw, sizeof(raw)) == 0,
          "generic parser preserves disk count and bytes");
    int old_map = d.level_offsets[0], old_text = d.text_data_base;
    int old_db[16]; memcpy(old_db, d.thing_data_bases, sizeof(old_db));
    CHECK(initialize(&d) == 0, "explicit fresh initializer");
    CHECK(d.square_first_thing_count == 302 && get16(d.raw_data, 10) == 302 &&
          d.raw_size == 698, "live count/header/allocation add exactly 300 rows");
    if (d.raw_size != 698) {
        /* Baseline still reaches genuine placement below, without hiding
         * the missing reserve behind a test-side capacity increase. */
        csb_v1_dungeon_set_current(&d); csb_v1_dungeon_set_current_level(0);
        CHECK(csb_dungeon_move_thing_default((5u << 10) | 1u, -1, -1, 2, 1) == 0,
              "new-square placement succeeds without preceding unlink");
        csb_v1_dungeon_unload();
        printf("CSB newgame reserve: %d checks, %d failures\n", checks, failures);
        return failures ? 1 : 0;
    }
    CHECK(memcmp(d.raw_data, raw, 10) == 0 &&
          memcmp(d.raw_data + 12, raw + 12, 58) == 0 &&
          memcmp(d.raw_data + 670, raw + 70, 28) == 0,
          "original prefix except count and complete suffix preserved");
    for (int i = 0; i < 300; ++i)
        CHECK(get16(d.raw_data, 70 + i * 2) == 0xffff, "reserve is THING_NONE");
    CHECK(d.text_data_base == old_text + 600 &&
          d.raw_map_data_base == 686 && d.level_offsets[0] == old_map + 600,
          "text and map offsets rebased");
    for (int i = 0; i < 16; ++i)
        CHECK(d.thing_data_bases[i] == old_db[i] + 600, "every DB offset rebased");
    CSB_V1_DungeonData once = d;
    CHECK(initialize(&d) == 0 && memcmp(&d, &once, sizeof(d)) == 0,
          "lifetime guard prevents double expansion");
    /* Re-admit an expanded saved payload through the unchanged parser. */
    CHECK(csb_v1_dungeon_load_source_bytes(&disk, d.raw_data, d.raw_size) == 0 &&
          disk.square_first_thing_count == 302 && disk.raw_size == d.raw_size &&
          memcmp(disk.raw_data, d.raw_data, (size_t)d.raw_size) == 0,
          "saved-payload parse never expands count or alters bytes");
    csb_v1_dungeon_free(&disk);
    csb_v1_dungeon_set_current(&d); csb_v1_dungeon_set_current_level(0);
    CHECK(csb_dungeon_move_thing_default((5u << 10) | 1u, -1, -1, 2, 1) == 0,
          "new-square placement succeeds without preceding unlink");
    CHECK(csb_v1_dungeon_get_first_thing(&d, 0, 0, 0) == (5 << 10) &&
          csb_v1_dungeon_get_first_thing(&d, 0, 1, 0) == 0 &&
          csb_v1_dungeon_get_first_thing(&d, 0, 2, 1) == ((5 << 10) | 1) &&
          get16(d.raw_data, 70) == 0x1401 && get16(d.raw_data, 72) == 0xffff,
          "insertion retains original chains and consumes exactly one row");
    CHECK(get16(d.raw_data, 60) == 0 && get16(d.raw_data, 62) == 1 &&
          get16(d.raw_data, 64) == 2 &&
          (d.raw_data[d.level_offsets[0] + 5] & 0x10),
          "last-column insertion sets destination flag and preserves counters");
    csb_v1_dungeon_unload();

    CHECK(csb_v1_dungeon_load_source_bytes(&d, raw, sizeof(raw)) == 0,
          "fresh input for transactional failure tests");
    int saved = d.square_bytes; d.square_bytes = 2;
    unchanged_failure(&d, "reject retired square layout"); d.square_bytes = saved;
    d.square_first_thing_count = 0xffff;
    unchanged_failure(&d, "reject count overflow"); d.square_first_thing_count = 2;
    saved = d.raw_size; d.raw_size = INT_MAX;
    unchanged_failure(&d, "reject allocation-size overflow"); d.raw_size = saved;
    d.text_data_base++;
    unchanged_failure(&d, "reject stale packed offset"); d.text_data_base--;
    d.level_offsets[0] = 0;
    unchanged_failure(&d, "reject invalid map span"); d.level_offsets[0] = 86;
    d.dsa_count = 1;
    unchanged_failure(&d, "reject non-original DSA ownership"); d.dsa_count = 0;
#ifdef CSB_TEST_WRAP_MALLOC
    fail_next_malloc = 1;
    unchanged_failure(&d, "allocation failure is transactional");
#endif
    csb_v1_dungeon_free(&d);
    CHECK(initialize(NULL) < 0, "reject null dungeon");
    bonus_replacement();
    test_native_world_save();
    test_new_game_thing_pools();
    printf("CSB newgame reserve: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}

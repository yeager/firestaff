#include "theron_v1_track02_dungeon_loader.h"
#include "theron_v1_track02_dungeon_map.h"
#include "theron_v1_track02_thing_data.h"
#include "theron_v1_track02_actuator.h"
#include "theron_v1_track02_door.h"
#include "theron_v1_track02_creature_names.h"
#include "theron_v1_track02_creature_spawn.h"
#include "theron_v1_mechanics.h"
#include "theron_v1_boot.h"
#include "theron_v1_startup_flow.h"
#include "theron_v1_world.h"
#include "menu_input_m12.h"
#include "asset_find_by_hash.h"
#include "firestaff_cp932.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define SECTOR_SIZE 2352
#define UD_PER_SECTOR 2048
#define SYNC_OFFSET 16

static int assert_real_item_roundtrip(Theron_V1_World *world);

static void assert_real_source_same_level_stair_move(const Theron_V1_World *world,
                                                     int dungeon) {
    Theron_V1_World *copy;
    int creature_count;
    if (dungeon != 1) return;
    copy = malloc(sizeof(*copy));
    assert(copy);
    memcpy(copy, world, sizeof(*copy));
    copy->current_level = 2;
    copy->party.leader_x = 5;
    copy->party.leader_y = 8;
    copy->party.leader_dir = 1;
    copy->transition_pending = 0;
    copy->source_actuator_event_count = 0u;
    creature_count = copy->creature_count;
    assert(copy->levels[0][2].source_tiles[8][6] == 0x6cu);
    assert(theron_v1_get_move_result(copy, THERON_DIR_EAST) == THERON_MOVE_STAIRS);
    assert(theron_v1_move_party_original_command(
               copy, THERON_ORIGINAL_COMMAND_MOVE_FORWARD) == THERON_MOVE_STAIRS);
    assert(copy->current_level == 2 && copy->party.leader_x == 6 &&
           copy->party.leader_y == 7 && copy->party.leader_dir == 2);
    assert(copy->creature_count == creature_count);
    memcpy(copy, world, sizeof(*copy));
    copy->current_level = 2;
    copy->party.leader_x = 5;
    copy->party.leader_y = 8;
    copy->party.leader_dir = 1;
    copy->transition_pending = 0;
    assert(copy->creature_count < THERON_MAX_CREATURES_PER_LEVEL);
    {
        Theron_V1_Creature *creature = &copy->creatures[copy->creature_count++];
        memset(creature, 0, sizeof(*creature));
        creature->flags = THERON_CF_ACTIVE;
        creature->dungeon_id = dungeon;
        creature->level = 2;
        creature->x = 6;
        creature->y = 7;
    }
    assert(theron_v1_get_move_result(copy, THERON_DIR_EAST) == THERON_MOVE_BLOCKED);
    assert(theron_v1_move_party(copy, THERON_DIR_EAST) == THERON_MOVE_BLOCKED);
    assert(copy->current_level == 2 && copy->party.leader_x == 5 &&
           copy->party.leader_y == 8);
    free(copy);
}

static void assert_real_source_plain_stair_move(const Theron_V1_World *world,
                                                int dungeon) {
    Theron_V1_World *copy;
    if (dungeon != 2) return;
    copy = malloc(sizeof(*copy));
    assert(copy);
    memcpy(copy, world, sizeof(*copy));
    copy->current_level = 1;
    copy->party.leader_x = 2;
    copy->party.leader_y = 6;
    copy->party.leader_dir = 0;
    copy->transition_pending = 0;
    copy->source_actuator_event_count = 0u;
    assert(copy->levels[dungeon - 1][1].source_tiles[5][2] == 0x68u);
    assert(theron_v1_get_move_result(copy, THERON_DIR_NORTH) == THERON_MOVE_STAIRS);
    assert(theron_v1_move_party(copy, THERON_DIR_NORTH) == THERON_MOVE_STAIRS);
    assert(copy->current_level == 2 && copy->party.leader_x == 4 &&
           copy->party.leader_y == 5 && copy->party.leader_dir == 0);
    memcpy(copy, world, sizeof(*copy));
    copy->current_level = 1;
    copy->party.leader_x = 2;
    copy->party.leader_y = 6;
    copy->party.leader_dir = 2;
    copy->transition_pending = 0;
    copy->source_actuator_event_count = 0u;
    assert(theron_v1_move_party_original_command(
               copy, THERON_ORIGINAL_COMMAND_MOVE_BACKWARD) == THERON_MOVE_STAIRS);
    assert(copy->current_level == 2 && copy->party.leader_x == 4 &&
           copy->party.leader_y == 5 && copy->party.leader_dir == 3);
    memcpy(copy, world, sizeof(*copy));
    copy->current_level = 1;
    copy->party.leader_x = 2;
    copy->party.leader_y = 6;
    copy->party.leader_dir = 0;
    copy->transition_pending = 0;
    copy->source_actuator_event_count = 0u;
    {
        unsigned int i;
        for (i = 0u; i < copy->source_object_count; ++i) {
            Theron_V1_SourceObjectRecord *o = &copy->source_objects[i];
            if (o->dungeon_id == dungeon && o->level == 2 &&
                o->x == 4 && o->y == 5 && o->category == THERON_CAT_ACTUATOR) {
                o->raw_size = 0u;
                break;
            }
        }
        assert(i < copy->source_object_count);
    }
    assert(theron_v1_get_move_result(copy, THERON_DIR_NORTH) == THERON_MOVE_BLOCKED);
    assert(theron_v1_move_party(copy, THERON_DIR_NORTH) == THERON_MOVE_BLOCKED);
    assert(copy->current_level == 1 && copy->party.leader_x == 2 &&
           copy->party.leader_y == 6 && copy->source_actuator_event_count == 0u);
    free(copy);
}

static void assert_real_source_stair_exits(Theron_V1_World *world, int dungeon,
                                           const Theron_DungeonData *maps) {
    static const int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
    static const int facing_after[4][4] = {
        {3, 2, 2, 3}, {0, 0, 3, 3}, {0, 1, 1, 0}, {1, 1, 2, 2}
    };
    for (unsigned int s = 0u; s < maps->map_count; ++s) {
        const Theron_MapHeader *source = &maps->maps[s].header;
        for (unsigned int x = 0u; x <= source->x_dim; ++x)
            for (unsigned int y = 0u; y <= source->y_dim; ++y) {
                uint8_t tile = maps->maps[s].tiles[x][y];
                int target = -1, lx = 0, ly = 0, direction = 0, ex = 0, ey = 0;
                if ((tile >> 5) != 3u) continue;
                if (!(tile & 4u)) {
                    unsigned int gx = (x + source->x_offset) & 255u;
                    unsigned int gy = (y + source->y_offset) & 255u;
                    unsigned int ordinal = (source->map_id + 1u) & 255u;
                    for (unsigned int t = 0u; t < maps->map_count; ++t) {
                        const Theron_MapHeader *h = &maps->maps[t].header;
                        if (h->map_id != ordinal || gx < h->x_offset || gy < h->y_offset ||
                            gx - h->x_offset > h->x_dim || gy - h->y_offset > h->y_dim)
                            continue;
                        target = (int)t;
                        lx = (int)(gx - h->x_offset);
                        ly = (int)(gy - h->y_offset);
                        direction = (maps->maps[t].tiles[lx][ly] & 8u) ? 0 : 1;
                        int px = (uint8_t)(lx + dx[direction]);
                        int py = (uint8_t)(ly + dy[direction]);
                        uint8_t probe = (px > h->x_dim || py > h->y_dim) ? 0u :
                            maps->maps[t].tiles[px][py];
                        if ((probe >> 5) == 0u || (probe >> 5) == 3u) direction += 2;
                        ex = (uint8_t)(lx + dx[direction]);
                        ey = (uint8_t)(ly + dy[direction]);
                        if (ex > h->x_dim || ey > h->y_dim) target = -1;
                        break;
                    }
                } else {
                    int px, py;
                    uint8_t probe;
                    target = (int)s;
                    lx = (int)x;
                    ly = (int)y;
                    direction = (tile & 8u) ? 0 : 1;
                    px = (uint8_t)(lx + dx[direction]);
                    py = (uint8_t)(ly + dy[direction]);
                    probe = (px > source->x_dim || py > source->y_dim) ? 0u :
                        maps->maps[s].tiles[px][py];
                    if ((probe >> 5) == 0u || (probe >> 5) == 3u) direction += 2;
                    ex = (uint8_t)(lx + dx[direction]);
                    ey = (uint8_t)(ly + dy[direction]);
                    if (ex > source->x_dim || ey > source->y_dim) target = -1;
                }
                for (unsigned int facing = 0u; facing < 4u; ++facing) {
                    Theron_V1_SourceStairExit result = {{-1, -1, -1}, -1};
                    int ok = theron_v1_source_stair_exit(world, dungeon, (int)s,
                        (uint8_t)x, (uint8_t)y, (uint8_t)facing, &result);
                    assert(ok == (target >= 0));
                    if (ok)
                        assert(result.position.level == target && result.position.x == ex &&
                               result.position.y == ey && result.facing == facing_after[direction][facing]);
                }
            }
    }
}

/* Compare the native lookup with the original header arrays, including
 * inclusive edges and byte-wrapped source coordinates/ordinals. */
static void assert_real_source_map_lookup(Theron_V1_World *world, int dungeon,
                                          const Theron_DungeonData *maps, int jp) {
    static const uint8_t deltas[] = {0u, 1u, 255u, 128u};
    static const int active[2][7] = {{6, 44, 34, 25, 16, 2, 5},
                                     {7, 42, 33, 25, 16, 2, 5}};
    static const int resolved[7] = {5, 38, 30, 12, 16, 2, 3};
    int active_count = 0, resolved_count = 0;
    for (unsigned int s = 0u; s < maps->map_count; ++s) {
        const Theron_MapHeader *source = &maps->maps[s].header;
        const uint8_t xs[] = {0u, source->x_dim / 2u, source->x_dim};
        const uint8_t ys[] = {0u, source->y_dim / 2u, source->y_dim};
        for (unsigned int xi = 0u; xi < 3u; ++xi)
            for (unsigned int yi = 0u; yi < 3u; ++yi)
                for (unsigned int di = 0u; di < sizeof(deltas); ++di) {
                    unsigned int gx = (xs[xi] + source->x_offset) & 255u;
                    unsigned int gy = (ys[yi] + source->y_offset) & 255u;
                    unsigned int ordinal = (source->map_id + deltas[di]) & 255u;
                    int expected = -1, ex = 0, ey = 0;
                    Theron_V1_SourceMapPosition result = {-1, -1, -1};
                    for (unsigned int t = 0u; t < maps->map_count; ++t) {
                        const Theron_MapHeader *target = &maps->maps[t].header;
                        if (target->map_id != ordinal || gx < target->x_offset ||
                            gy < target->y_offset ||
                            gx - target->x_offset > target->x_dim ||
                            gy - target->y_offset > target->y_dim) continue;
                        expected = (int)t;
                        ex = (int)(gx - target->x_offset);
                        ey = (int)(gy - target->y_offset);
                        break;
                    }
                    assert(theron_v1_source_map_lookup(world, dungeon, (int)s,
                               xs[xi], ys[yi], deltas[di], &result) == (expected >= 0));
                    if (expected >= 0)
                        assert(result.level == expected && result.x == ex && result.y == ey);
                    else
                        assert(result.level == -1 && result.x == -1 && result.y == -1);
                }
        for (unsigned int x = 0u; x <= source->x_dim; ++x)
            for (unsigned int y = 0u; y <= source->y_dim; ++y) {
                uint8_t tile = maps->maps[s].tiles[x][y];
                Theron_V1_SourceMapPosition result;
                if ((tile >> 5) != 2u || !(tile & 8u) || (tile & 1u)) continue;
                ++active_count;
                resolved_count += theron_v1_source_map_lookup(
                    world, dungeon, (int)s, (uint8_t)x, (uint8_t)y, 1u, &result);
            }
    }
    assert(active_count == active[jp != 0][dungeon - 1]);
    assert(resolved_count == resolved[dungeon - 1]);
    assert_real_source_stair_exits(world, dungeon, maps);
    assert_real_source_plain_stair_move(world, dungeon);
    assert_real_source_same_level_stair_move(world, dungeon);
    if (maps->map_count > 0u) {
        Theron_V1_SourceMapPosition result = {-1, -1, -1};
        uint8_t verified = world->levels[dungeon - 1][0].source_header_verified;
        world->levels[dungeon - 1][0].source_header_verified = 0u;
        assert(!theron_v1_source_map_lookup(world, dungeon, 0, 0u, 0u, 0u, &result));
        world->levels[dungeon - 1][0].source_header_verified = verified;
        assert(result.level == -1);
    }
}

static uint8_t *load_track02_ud(const char *path, size_t *out_size) {
    FILE *fp;
    long fsize;
    uint8_t *raw;
    size_t sectors;
    size_t ud_size;
    uint8_t *ud;

    if (!path || !out_size) return NULL;
    fp = fopen(path, "rb");
    if (!fp) return NULL;
    if (fseek(fp, 0, SEEK_END) != 0 ||
        (fsize = ftell(fp)) <= 0 ||
        fseek(fp, 0, SEEK_SET) != 0 ||
        (size_t)fsize % SECTOR_SIZE != 0u) {
        fclose(fp);
        return NULL;
    }
    raw = (uint8_t *)malloc((size_t)fsize);
    if (!raw) { fclose(fp); return NULL; }
    if (fread(raw, 1u, (size_t)fsize, fp) != (size_t)fsize) {
        free(raw);
        fclose(fp);
        return NULL;
    }
    fclose(fp);
    sectors = (size_t)fsize / SECTOR_SIZE;
    ud_size = sectors * UD_PER_SECTOR;
    ud = (uint8_t *)calloc(1u, ud_size);
    if (!ud) { free(raw); return NULL; }
    for (size_t s = 0; s < sectors; s++)
        memcpy(ud + s * UD_PER_SECTOR, raw + s * SECTOR_SIZE + SYNC_OFFSET, UD_PER_SECTOR);
    free(raw);
    *out_size = ud_size;
    return ud;
}

static uint8_t *load_raw_bytes(const char *path, size_t *out_size) {
    FILE *fp;
    long file_size;
    uint8_t *raw;

    if (!path || !out_size) return NULL;
    if (strstr(path, "::") != NULL) {
        if (!asset_read_path_alloc(path, &raw, out_size) || !raw ||
            *out_size == 0u) {
            free(raw);
            return NULL;
        }
        return raw;
    }
    fp = fopen(path, "rb");
    if (!fp) return NULL;
    if (fseek(fp, 0, SEEK_END) != 0 ||
        (file_size = ftell(fp)) <= 0 ||
        fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return NULL;
    }
    raw = (uint8_t *)malloc((size_t)file_size);
    if (!raw || fread(raw, 1u, (size_t)file_size, fp) != (size_t)file_size) {
        free(raw);
        fclose(fp);
        return NULL;
    }
    fclose(fp);
    *out_size = (size_t)file_size;
    return raw;
}

static int test_bytes_contain(const uint8_t *haystack, size_t haystack_size,
                              const char *needle) {
    size_t needle_size;
    if (!haystack || !needle) {
        return 0;
    }
    needle_size = strlen(needle);
    if (needle_size == 0u || needle_size > haystack_size) return 0;
    for (size_t i = 0u; i <= haystack_size - needle_size; ++i) {
        if (memcmp(haystack + i, needle, needle_size) == 0) {
            return 1;
        }
    }
    return 0;
}

static void bind_real_track02_party(
    Theron_V1_World *world,
    const uint8_t *track02,
    size_t track02_size,
    const char *md5_hex) {
    Theron_Track02StartupRosterNameCatalog catalog;
    Theron_DungeonProgression progression;
    Theron_StartupFlow flow;
    const char *names[THERON_TRACK02_MAX_STARTUP_ROSTER_NAMES] = {0};

    assert(world != NULL && track02 != NULL && md5_hex != NULL);
    memset(&catalog, 0, sizeof(catalog));
    assert(theron_v1_track02_catalog_startup_roster_names(
               track02, track02_size, md5_hex, &catalog) ==
           THERON_TRACK02_SIGNAL_OK);
    assert(catalog.name_count == THERON_TRACK02_MAX_STARTUP_ROSTER_NAMES);
    for (size_t i = 0u; i < catalog.name_count; ++i)
        names[i] = catalog.names[i].name;

    /* TAKE owns an inventory transition and therefore requires a live
     * champion. Bind Theron's regional source record through the same
     * authenticated Track 02 roster route as production; never seed a test
     * champion into this real-data regression. The Akutuba roster entry is
     * the authenticated source handoff while the loop inspects later banks;
     * it makes no claim about cross-dungeon save persistence. */
    theron_v1_startup_flow_init(&flow);
    theron_v1_dungeon_progression_init(&progression);
    assert(theron_v1_startup_choose_stage(
               &flow, &progression, THERON_DUNGEON_1_AKUTUBA) ==
           THERON_STARTUP_OK);
    assert(theron_v1_startup_enter_forcefield_with_track02_roster(
               &flow, &world->party, track02, track02_size, md5_hex,
               names, (int)catalog.name_count) == THERON_STARTUP_OK);
    assert(world->party.champion_count >= 1);
    assert(world->party.active_slot == THERON_CHAMPION_SLOT_THERON);
    assert(world->party.champions[THERON_CHAMPION_SLOT_THERON].health > 0);
}

static void test_real_item_name_sources(
    uint8_t *ud, size_t ud_size, int variant) {
    static const size_t us_offsets[THERON_DUNGEON_COUNT] = {
        0x099517u, 0x0d9b32u, 0x11a22bu, 0x159a71u,
        0x19a397u, 0x1d9737u, 0x21a08eu
    };
    static const size_t jp_offsets[THERON_DUNGEON_COUNT] = {
        0x098d77u, 0x0d938au, 0x119a97u, 0x1592b1u,
        0x199bfbu, 0x1d8f7fu, 0x21988eu
    };
    static const uint8_t counts[THERON_DUNGEON_COUNT] = {
        80u, 65u, 69u, 69u, 67u, 63u, 66u
    };
    static const size_t us_property_offsets[THERON_DUNGEON_COUNT] = {
        0x099825u, 0x0d9dc5u, 0x11a4d4u, 0x159d1du,
        0x19a64eu, 0x1d999fu, 0x21a32du
    };
    static const size_t jp_property_offsets[THERON_DUNGEON_COUNT] = {
        0x0990a2u, 0x0d9616u, 0x119d4du, 0x15955du,
        0x199eb1u, 0x1d91d9u, 0x219b13u
    };
    static const uint8_t jp_compass[8] = {
        0x83u, 0x52u, 0x83u, 0x93u,
        0x83u, 0x70u, 0x83u, 0x58u
    };
    static const char *const us_quest_names[THERON_DUNGEON_COUNT] = {
        "SHIELD DEFIANT", "TAZA BOOTS", "TAZA POLEYN", "SOUL CAGE",
        "TAZA ARMOR", "TAZAHELM", "THE RETALIATOR"
    };
    static const uint8_t jp_quest_names[THERON_DUNGEON_COUNT][20] = {
        {0x83u,0x66u,0x83u,0x74u,0x83u,0x42u,0x83u,0x41u,0x83u,0x93u,
         0x83u,0x67u,0x83u,0x56u,0x81u,0x5bu,0x83u,0x8bu,0x83u,0x68u},
        {0x83u,0x5eu,0x83u,0x55u,0x83u,0x75u,0x81u,0x5bu,0x83u,0x63u},
        {0x83u,0x5eu,0x83u,0x55u,0x83u,0x4fu,0x83u,0x8au,0x81u,0x5bu,
         0x83u,0x75u},
        {0x83u,0x5cu,0x83u,0x45u,0x83u,0x8bu,0x83u,0x50u,0x81u,0x5bu,
         0x83u,0x57u},
        {0x83u,0x5eu,0x83u,0x55u,0x83u,0x41u,0x81u,0x5bu,0x83u,0x7du,
         0x81u,0x5bu},
        {0x83u,0x5eu,0x83u,0x55u,0x83u,0x77u,0x83u,0x8bu,0x83u,0x81u,
         0x83u,0x62u,0x83u,0x67u},
        {0x95u,0x9cu,0x8fu,0x51u,0x82u,0xccu,0x8cu,0x95u}
    };
    static const uint8_t jp_quest_name_sizes[THERON_DUNGEON_COUNT] = {
        20u, 10u, 12u, 12u, 12u, 14u, 8u
    };
    const size_t *offsets = variant == 1 ? jp_offsets : us_offsets;
    const size_t *property_offsets =
        variant == 1 ? jp_property_offsets : us_property_offsets;
    Theron_V1_World *world = calloc(1u, sizeof(*world));
    unsigned int dungeon;
    assert(world != NULL);
    theron_v1_world_init(world);
    {
        Theron_Track02RetrievalTextSource retrieval;
        Theron_Track02CampaignMaskSource campaign_mask;
        const uint8_t *message = NULL;
        size_t message_size = 0u;
        assert(theron_v1_track02_decode_retrieval_text_source(
                   ud, ud_size, variant, &retrieval) == 1);
        assert(theron_v1_world_bind_track02_retrieval_text_source(
                   world, &retrieval, variant) == 1);
        assert(theron_v1_world_retrieval_text_record_raw(
                   world, 0u, &message, &message_size) == 1);
        assert(message_size == retrieval.raw_message_sizes[0]);
        assert(memcmp(message, retrieval.raw_messages[0], message_size) == 0);
        assert(theron_v1_world_retrieval_text_record_raw(
                   world, THERON_TRACK02_RETRIEVAL_TEXT_COUNT,
                   &message, &message_size) == 0);
        {
            Theron_Track02RetrievalTextSource forged = retrieval;
            forged.resource_offset += 2048u;
            assert(theron_v1_world_bind_track02_retrieval_text_source(
                       world, &forged, variant) == 0);
            forged = retrieval;
            forged.track02_resource_block += 1u;
            assert(theron_v1_world_bind_track02_retrieval_text_source(
                       world, &forged, variant) == 0);
            forged = retrieval;
            forged.post_dungeon_text_selector_fnv1a ^= 1u;
            assert(theron_v1_world_bind_track02_retrieval_text_source(
                       world, &forged, variant) == 0);
        }
        retrieval.retrieval_event_relation_proven = 0;
        assert(theron_v1_world_bind_track02_retrieval_text_source(
                   world, &retrieval, variant) == 0);
        assert(theron_v1_world_retrieval_text_record_raw(
                   world, 0u, &message, &message_size) == 0);
        retrieval.retrieval_event_relation_proven = 1;
        assert(theron_v1_world_bind_track02_retrieval_text_source(
                   world, &retrieval, variant) == 1);
        assert(theron_v1_track02_decode_campaign_mask_source(
                   ud, ud_size, variant, &campaign_mask) == 1);
        assert(theron_v1_world_bind_track02_campaign_mask_source(
                   world, &campaign_mask, variant) == 1);
        assert(world->track02_campaign_mask.runtime_address == 0x267cu);
        assert(world->track02_campaign_mask.campaign_bits_mask == 0x7fu);
        assert(world->track02_campaign_mask
                   .artifact_collection_relation_proven == 0);
        {
            uint8_t completion_mask = 0u;
            Theron_DungeonProgression saved_progression = world->progression;
            uint8_t saved_completion_mask = world->campaign_completion_mask;
            assert(theron_v1_world_campaign_completion_mask(
                       world, 0x01u, &completion_mask) == 1);
            assert(completion_mask == 0x01u);
            world->progression.current_dungeon = THERON_DUNGEON_1_AKUTUBA;
            world->progression.current_level = 2u;
            world->progression.dungeon_playtime_seconds = 321u;
            assert(theron_v1_world_apply_campaign_completion_byte(
                       world, 0x01u) == 1);
            assert(world->campaign_completion_mask == 0x01u);
            assert(world->progression.quest_items_collected ==
                   saved_progression.quest_items_collected);
            assert(world->progression.quest_complete == 0u);
            assert(world->progression.current_dungeon ==
                   THERON_DUNGEON_1_AKUTUBA);
            assert(world->progression.current_level == 2u);
            assert(world->progression.dungeon_playtime_seconds == 321u);
            assert(world->progression.dungeon_states[0] ==
                   THERON_DUNGEON_STATE_COMPLETE);
            assert(world->dungeon_complete == 1);
            world->progression = saved_progression;
            world->campaign_completion_mask = saved_completion_mask;
            world->dungeon_complete = 0;
        }
        {
            /* Exercise this low-level projection helper with a reserved-stage
             * bit. Original BRAM Continue rejects masked campaign values >= 7;
             * see the body-layout source lock before interpreting this as a
             * reachable save state. */
            Theron_DungeonProgression saved_progression = world->progression;
            uint8_t saved_completion_mask = world->campaign_completion_mask;
            int saved_dungeon_complete = world->dungeon_complete;
            world->progression.current_dungeon = THERON_DUNGEON_7_DEMON;
            world->progression.quest_items_collected = 0x05u;
            assert(theron_v1_world_apply_campaign_completion_byte(
                       world, 0x40u) == 1);
            assert(world->campaign_completion_mask == 0x40u);
            assert(world->progression.quest_items_collected == 0x05u);
            assert(world->progression.dungeon_states[
                       THERON_DUNGEON_7_DEMON - 1] !=
                   THERON_DUNGEON_STATE_COMPLETE);
            assert(world->dungeon_complete == 0);
            world->progression = saved_progression;
            world->campaign_completion_mask = saved_completion_mask;
            world->dungeon_complete = saved_dungeon_complete;
        }
        {
            Theron_Track02CampaignMaskSource forged = campaign_mask;
            forged.post_dungeon_cd_base_track_bcd = 0x02u;
            assert(theron_v1_world_bind_track02_campaign_mask_source(
                       world, &forged, variant) == 0);
            forged = campaign_mask;
            forged.descriptor_loader_fnv1a ^= 1u;
            assert(theron_v1_world_bind_track02_campaign_mask_source(
                       world, &forged, variant) == 0);
            forged = campaign_mask;
            forged.post_dungeon_record_stride = 8u;
            assert(theron_v1_world_bind_track02_campaign_mask_source(
                       world, &forged, variant) == 0);
            forged = campaign_mask;
            forged.post_dungeon_shared_record = 0x040du;
            assert(theron_v1_world_bind_track02_campaign_mask_source(
                       world, &forged, variant) == 0);
        }
        campaign_mask.artifact_collection_relation_proven = 1;
        assert(theron_v1_world_bind_track02_campaign_mask_source(
                   world, &campaign_mask, variant) == 0);
        assert(world->track02_campaign_mask.valid == 0);
        campaign_mask.artifact_collection_relation_proven = 0;
        assert(theron_v1_world_bind_track02_campaign_mask_source(
                   world, &campaign_mask, variant) == 1);
        assert(world->track02_campaign_mask
                   .artifact_collection_relation_proven == 0);
    }
    for (dungeon = 1u; dungeon <= THERON_DUNGEON_COUNT; ++dungeon) {
        Theron_Track02ItemNameSource source;
        const uint8_t *name = NULL;
        size_t name_size = 0u;
        uint8_t saved;
        assert(theron_v1_track02_decode_item_name_source(
                   ud, ud_size, variant, dungeon, &source) == 1);
        assert(source.valid == 1);
        assert(source.variant == variant);
        assert(source.dungeon_id == dungeon);
        assert(source.count == counts[dungeon - 1u]);
        assert(source.source_offset == offsets[dungeon - 1u]);
        assert(source.type_code_source_offset ==
               offsets[dungeon - 1u] - counts[dungeon - 1u] - 6u);
        assert(source.type_code_source_fnv1a != 0u);
        assert(source.property_source_offset ==
               property_offsets[dungeon - 1u]);
        assert(source.property_source_fnv1a ==
               ((variant == 1 && dungeon == 2u) ?
                    0x6c4d1386u : 0xb97787efu));
        assert(source.object_item_index_relation_proven == 1);
        assert(source.host_text_rendering_proven == 0);
        assert(theron_v1_world_bind_track02_item_name_source(
                   world, &source, variant) == 1);
        assert(theron_v1_world_track02_item_name_raw(
                   world, dungeon, 0u, &name, &name_size) == 1);
        if (variant == 1) {
            assert(name_size == sizeof(jp_compass));
            assert(memcmp(name, jp_compass, sizeof(jp_compass)) == 0);
        } else {
            assert(name_size == 7u);
            assert(memcmp(name, "COMPASS", 7u) == 0);
        }
        assert(theron_v1_track02_quest_item_name_raw(
                   &source, &name, &name_size) == 1);
        assert(theron_v1_world_quest_item_name_raw(
                   world, dungeon - 1u, &name, &name_size) == 1);
        if (variant == 1) {
            assert(name_size == jp_quest_name_sizes[dungeon - 1u]);
            assert(memcmp(name, jp_quest_names[dungeon - 1u], name_size) == 0);
        } else {
            assert(name_size == strlen(us_quest_names[dungeon - 1u]));
            assert(memcmp(name, us_quest_names[dungeon - 1u], name_size) == 0);
        }
        /* Dungeon 6 has only 63 source entries.  Do not consume the first
         * property-table zero as a fabricated empty name. */
        if (dungeon == 6u) {
            assert(theron_v1_world_track02_item_name_raw(
                       world, dungeon, 64u, &name, &name_size) == 0);
        }
        saved = ud[offsets[dungeon - 1u]];
        ud[offsets[dungeon - 1u]] ^= 1u;
        assert(theron_v1_track02_decode_item_name_source(
                   ud, ud_size, variant, dungeon, &source) == 0);
        ud[offsets[dungeon - 1u]] = saved;
        saved = ud[offsets[dungeon - 1u] - counts[dungeon - 1u] - 6u];
        ud[offsets[dungeon - 1u] - counts[dungeon - 1u] - 6u] ^= 1u;
        assert(theron_v1_track02_decode_item_name_source(
                   ud, ud_size, variant, dungeon, &source) == 0);
        ud[offsets[dungeon - 1u] - counts[dungeon - 1u] - 6u] = saved;
        saved = ud[property_offsets[dungeon - 1u]];
        ud[property_offsets[dungeon - 1u]] ^= 1u;
        assert(theron_v1_track02_decode_item_name_source(
                   ud, ud_size, variant, dungeon, &source) == 0);
        ud[property_offsets[dungeon - 1u]] = saved;
    }
    assert(theron_v1_world_track02_item_name_raw(
               world, 0u, 0u, NULL, NULL) == 0);
    assert(theron_v1_world_quest_item_name_raw(
               world, THERON_DUNGEON_COUNT, NULL, NULL) == 0);
    free(world);
    printf("  authentic %s dungeon-local item name/type-code tables bind losslessly\n",
           variant == 1 ? "JP" : "US");
}

static void test_real_sarmon_track19_mapping(
        const uint8_t *ud, size_t ud_size,
        const uint8_t *raw_track02, size_t raw_track02_size, int variant) {
    const char *home = getenv("HOME");
    char track19_path[1024];
    Theron_Track02ItemNameSource track02;
    Theron_V1Track19ItemNameBank track19;
    Theron_V1_World *world;
    const Theron_V1_Object *object = NULL;
    Theron_DungeonLoadResult result;
    const uint8_t *name = NULL;
    size_t name_size = 0u;

    if (!home) return;
    snprintf(track19_path, sizeof(track19_path),
             "%s/.firestaff/data/theron/%s", home,
             variant == 1 ? "TQJP19.iso" : "TQUS19.iso");
    if (!theron_v1_track19_item_name_bank_file(track19_path, &track19)) {
        snprintf(track19_path, sizeof(track19_path),
                 "%s/.firestaff/data/theron/%s", home,
                 variant == THERON_TRACK02_VARIANT_JP_BIN
                     ? "Dungeon Master - Theron's Quest (Japan) (Rev 1) (Track 19).bin"
                     : "Dungeon Master - Theron's Quest (USA) (Track 19).bin");
        if (!theron_v1_track19_item_name_bank_file(track19_path, &track19))
            return;
    }
    assert(track19.count == THERON_V1_TRACK19_ITEM_NAME_COUNT);
    {
        /* Verify host UTF-8 projection of the complete authentic regional
         * name banks; this does not establish the original T900 font path. */
        unsigned int decoded_names = 0u;
        unsigned int multibyte_projections = 0u;
        for (unsigned int item_index = 0u; item_index < track19.count;
             ++item_index) {
            const size_t raw_size = track19.raw_name_sizes[item_index];
            char utf8[THERON_V1_TRACK19_ITEM_NAME_RAW_CAPACITY * 3u +
                      1u] = {0};
            const int utf8_size = firestaff_cp932_to_utf8(
                (const char *)track19.raw_names[item_index], raw_size,
                utf8, sizeof(utf8));
            assert(raw_size > 0u);
            assert(utf8_size > 0);
            assert((size_t)utf8_size < sizeof(utf8));
            assert(utf8[utf8_size] == '\0');
            if (variant == THERON_TRACK02_VARIANT_JP_BIN &&
                (size_t)utf8_size != raw_size)
                ++multibyte_projections;
            if (variant == THERON_TRACK02_VARIANT_US_BIN) {
                assert((size_t)utf8_size == raw_size);
                assert(memcmp(utf8, track19.raw_names[item_index], raw_size) ==
                       0);
            }
            ++decoded_names;
        }
        assert(decoded_names == THERON_V1_TRACK19_ITEM_NAME_COUNT);
        if (variant == THERON_TRACK02_VARIANT_JP_BIN)
            assert(multibyte_projections > 0u);
        {
            const char truncated_sjis[] = {'A', (char)0x81};
            char rejected[8] = "stale";
            assert(firestaff_cp932_to_utf8(
                       truncated_sjis, sizeof(truncated_sjis),
                       rejected, sizeof(rejected)) == -1);
            assert(rejected[0] == '\0');
        }
    }
    /* The authentic property table has 66 slots; do not infer properties for
     * name/type-only entries beyond that source-backed boundary. */
    for (unsigned int dungeon = 1u; dungeon <= THERON_DUNGEON_COUNT;
         ++dungeon) {
        Theron_Track02ItemNameSource dungeon_names;
        unsigned int source_matches[
            THERON_TRACK02_ITEM_NAME_SOURCE_MAX_COUNT] = {0};
        unsigned int target_matches[
            THERON_V1_TRACK19_ITEM_NAME_COUNT] = {0};
        unsigned int exact_pairs = 0u;
        unsigned int off_index_pairs = 0u;
        unsigned int mutually_unique_pairs = 0u;

        assert(theron_v1_track02_decode_item_name_source(
                   ud, ud_size, variant, dungeon, &dungeon_names) == 1);
        for (unsigned int source_index = 0u;
             source_index < dungeon_names.count &&
                 source_index < THERON_TRACK02_ITEM_SLOT_COUNT;
             ++source_index) {
            if (dungeon_names.raw_name_sizes[source_index] == 0u) continue;
            for (unsigned int target_index = 0u;
                 target_index < track19.count &&
                     target_index < THERON_TRACK02_ITEM_SLOT_COUNT;
                 ++target_index) {
                if (dungeon_names.raw_type_codes[source_index] !=
                        track19.raw_type_codes[target_index] ||
                    dungeon_names.raw_name_sizes[source_index] !=
                        track19.raw_name_sizes[target_index] ||
                    memcmp(dungeon_names.raw_names[source_index],
                           track19.raw_names[target_index],
                           dungeon_names.raw_name_sizes[source_index]) != 0 ||
                    memcmp(dungeon_names.raw_properties[source_index],
                           track19.raw_properties[target_index],
                           THERON_TRACK02_ITEM_PROPERTY_SOURCE_SIZE) != 0)
                    continue;
                ++source_matches[source_index];
                ++target_matches[target_index];
                ++exact_pairs;
                if (source_index != target_index) ++off_index_pairs;
            }
        }
        for (unsigned int source_index = 0u;
             source_index < dungeon_names.count &&
                 source_index < THERON_TRACK02_ITEM_SLOT_COUNT;
             ++source_index) {
            if (source_matches[source_index] != 1u) continue;
            for (unsigned int target_index = 0u;
                 target_index < track19.count &&
                     target_index < THERON_TRACK02_ITEM_SLOT_COUNT;
                 ++target_index) {
                if (target_matches[target_index] == 1u &&
                    dungeon_names.raw_type_codes[source_index] ==
                        track19.raw_type_codes[target_index] &&
                    dungeon_names.raw_name_sizes[source_index] ==
                        track19.raw_name_sizes[target_index] &&
                    memcmp(dungeon_names.raw_names[source_index],
                           track19.raw_names[target_index],
                           dungeon_names.raw_name_sizes[source_index]) == 0 &&
                    memcmp(dungeon_names.raw_properties[source_index],
                           track19.raw_properties[target_index],
                           THERON_TRACK02_ITEM_PROPERTY_SOURCE_SIZE) == 0)
                    ++mutually_unique_pairs;
            }
        }
        printf("  authentic %s Track 02 dungeon %u vs Track 19: %u exact ",
               variant == 1 ? "JP" : "US", dungeon, exact_pairs);
        printf("name/type/property pairs (%u off-index, %u mutually unique)\n",
               off_index_pairs, mutually_unique_pairs);
        if (dungeon == 4u) {
            assert(exact_pairs == 66u && off_index_pairs == 0u &&
                   mutually_unique_pairs == 66u);
        } else {
            assert(exact_pairs == 0u && off_index_pairs == 0u &&
                   mutually_unique_pairs == 0u);
        }
    }
    assert(theron_v1_track02_decode_item_name_source(
               ud, ud_size, variant, 4u, &track02) == 1);
    world = (Theron_V1_World *)calloc(1u, sizeof(*world));
    assert(world != NULL);
    theron_v1_world_init(world);
    assert(theron_v1_world_bind_track19_item_name_bank(
               world, &track19, variant) == 1);
    assert(world->track19_item_names.item_mapping_proven == 0);
    assert(world->track19_item_names.level_label_count ==
           THERON_V1_TRACK19_LEVEL_LABEL_COUNT);
    assert(world->track19_item_names.level_label_source_offset ==
           (variant == THERON_V1_TRACK02_VARIANT_JP_BIN
                ? THERON_V1_TRACK19_LEVEL_LABEL_JP_OFFSET
                : THERON_V1_TRACK19_LEVEL_LABEL_US_OFFSET));
    assert(world->track19_item_names.level_label_source_fnv1a ==
           (variant == THERON_V1_TRACK02_VARIANT_JP_BIN
                ? THERON_V1_TRACK19_LEVEL_LABEL_JP_FNV1A
                : THERON_V1_TRACK19_LEVEL_LABEL_US_FNV1A));
    for (unsigned int label_index = 0u;
         label_index < THERON_V1_TRACK19_LEVEL_LABEL_COUNT; ++label_index) {
        const uint8_t *label = NULL;
        size_t label_size = 0u;
        assert(theron_v1_world_track19_level_label_raw(
                   world, label_index, &label, &label_size) == 1);
        assert(label ==
               world->track19_item_names.raw_level_labels[label_index]);
        assert(label_size == (variant == THERON_V1_TRACK02_VARIANT_JP_BIN
                                  ? THERON_V1_TRACK19_LEVEL_LABEL_RAW_CAPACITY
                                  : 8u));
        if (variant == THERON_V1_TRACK02_VARIANT_US_BIN) {
            static const char *const expected_us_labels[] = {
                "LEVEL  1", "LEVEL  2", "LEVEL  3", "LEVEL  4", "LEVEL  5",
                "LEVEL  6", "LEVEL  7", "LEVEL  8", "LEVEL  9", "LEVEL 10",
                "LEVEL 11", "LEVEL 12", "LEVEL 13", "LEVEL 14", "LEVEL 15"
            };
            assert(memcmp(label, expected_us_labels[label_index],
                          label_size) == 0);
        }
    }
    {
        const uint8_t *label = (const uint8_t *)"stale";
        size_t label_size = 99u;
        assert(theron_v1_world_track19_level_label_raw(
                   world, THERON_V1_TRACK19_LEVEL_LABEL_COUNT,
                   &label, &label_size) == 0);
        assert(label == NULL && label_size == 0u);
    }
    {
        const uint8_t *label = (const uint8_t *)"stale";
        size_t label_size = 99u;
        const size_t valid_count = world->track19_item_names.level_label_count;
        const uint8_t valid_size =
            world->track19_item_names.raw_level_label_sizes[0];
        world->track19_item_names.level_label_count =
            THERON_V1_TRACK19_LEVEL_LABEL_COUNT + 1u;
        assert(theron_v1_world_track19_level_label_raw(
                   world, THERON_V1_TRACK19_LEVEL_LABEL_COUNT,
                   &label, &label_size) == 0);
        assert(label == NULL && label_size == 0u);
        world->track19_item_names.level_label_count = valid_count;
        world->track19_item_names.raw_level_label_sizes[0] =
            THERON_V1_TRACK19_LEVEL_LABEL_RAW_CAPACITY + 1u;
        assert(theron_v1_world_track19_level_label_raw(
                   world, 0u, &label, &label_size) == 0);
        assert(label == NULL && label_size == 0u);
        world->track19_item_names.raw_level_label_sizes[0] = valid_size;
    }
    assert(theron_v1_world_bind_track02_item_name_source(
               world, &track02, variant) == 1);
    assert(world->track19_item_names.item_mapping_proven == 1);
    assert(world->track19_item_names.mapped_track02_dungeon_mask == (1u << 3));
    printf("  authentic %s Sarmon/Track19 bank and item-name mapping verified\n",
           variant == THERON_TRACK02_VARIANT_JP_BIN ? "JP" : "US");
    {
        Theron_V1Track19ItemNameBank mutated = track19;
        Theron_V1_World *rejected_world =
            (Theron_V1_World *)calloc(1u, sizeof(*rejected_world));
        assert(rejected_world != NULL);
        mutated.raw_level_labels[0][0] ^= 1u;
        theron_v1_world_init(rejected_world);
        assert(theron_v1_world_bind_track19_item_name_bank(
                   rejected_world, &mutated, variant) == 0);
        mutated = track19;
        theron_v1_world_init(rejected_world);
        assert(theron_v1_world_bind_track19_item_name_bank(
                   rejected_world, &mutated,
                   variant == THERON_V1_TRACK02_VARIANT_JP_BIN
                       ? THERON_V1_TRACK02_VARIANT_US_BIN
                       : THERON_V1_TRACK02_VARIANT_JP_BIN) == 0);
        printf("  authentic %s Track 19 raw labels retained; mutation and wrong-region controls rejected\n",
               variant == THERON_V1_TRACK02_VARIANT_JP_BIN ? "JP" : "US");
        free(rejected_world);
    }
    {
        Theron_Track02ItemNameSource dungeon2_names;
        Theron_V1_World *dungeon2_world =
            (Theron_V1_World *)malloc(sizeof(*dungeon2_world));
        assert(dungeon2_world != NULL);
        assert(theron_v1_track02_decode_item_name_source(
                   ud, ud_size, variant, 2u, &dungeon2_names) == 1);
        *dungeon2_world = *world;
        assert(theron_v1_world_bind_track02_item_name_source(
                   dungeon2_world, &dungeon2_names, variant) == 1);
        assert(dungeon2_world->track02_item_names[1].valid == 1);
        assert(dungeon2_world->track02_item_names[1].dungeon_id == 2u);
        assert(dungeon2_world->track02_item_names[1].count == 65u);
        assert(dungeon2_world->track19_item_names.item_mapping_proven == 1);
        assert(dungeon2_world->track19_item_names
                   .mapped_track02_dungeon_mask == (1u << 3));
        printf("  authentic %s dungeon-2 names remain in their own bank; Sarmon mapping stays isolated\n",
               variant == THERON_TRACK02_VARIANT_JP_BIN ? "JP" : "US");
        free(dungeon2_world);
    }
    bind_real_track02_party(
        world, raw_track02, raw_track02_size,
        variant == THERON_TRACK02_VARIANT_JP_BIN ?
            THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN);
    world->current_dungeon = 4;
    assert(theron_v1_track02_load_full_dungeon_for_variant(
               world, 4, ud, ud_size, variant, &result) == 0);
    for (int i = 0; i < world->object_count; ++i) {
        if (world->objects[i].source_origin_valid &&
            world->objects[i].source_dungeon == 4u &&
            world->objects[i].source_property_valid) {
            object = &world->objects[i];
            break;
        }
    }
    assert(object != NULL);
    assert(theron_v1_world_object_track19_item_name_raw(
               world, object, &name, &name_size) == 1);
    assert(name != NULL && name_size > 0u);
    {
        Theron_V1_Object wrong_dungeon = *object;
        wrong_dungeon.source_dungeon = 3u;
    assert(theron_v1_world_object_track19_item_name_raw(
               world, &wrong_dungeon, &name, &name_size) == 0);
    }
    {
        unsigned int rejected_mutations = 0u;
        for (unsigned int item_index = 0u; item_index < track19.count;
             ++item_index) {
            for (unsigned int mismatch_kind = 0u; mismatch_kind < 2u;
                 ++mismatch_kind) {
                Theron_Track02ItemNameSource mismatched_track02 = track02;
                Theron_V1_World *mismatch_world =
                    (Theron_V1_World *)malloc(sizeof(*mismatch_world));
                Theron_V1_Object authentic_object = *object;
                assert(mismatch_world != NULL);
                *mismatch_world = *world;
                if (mismatch_kind == 0u) {
                    assert(mismatched_track02.raw_name_sizes[item_index] > 0u);
                    mismatched_track02.raw_names[item_index][0] ^= 1u;
                } else {
                    assert(mismatched_track02.raw_name_sizes[item_index] > 1u);
                    --mismatched_track02.raw_name_sizes[item_index];
                }
                assert(theron_v1_world_bind_track02_item_name_source(
                           mismatch_world, &mismatched_track02, variant) == 1);
                assert(mismatch_world->track19_item_names.item_mapping_proven == 0);
                assert(mismatch_world->track19_item_names
                           .mapped_track02_dungeon_mask == 0u);
                assert(theron_v1_world_object_track19_item_name_raw(
                           mismatch_world, &authentic_object,
                           &name, &name_size) == 0);
                ++rejected_mutations;
                free(mismatch_world);
            }
        }
        assert(rejected_mutations == track19.count * 2u);
        printf("  authentic %s Sarmon byte/length mutation controls rejected for all %zu names\n",
               variant == THERON_TRACK02_VARIANT_JP_BIN ? "JP" : "US",
               track19.count);
    }
    {
        Theron_V1_Object wrong_property = *object;
        wrong_property.source_property[0] ^= 1u;
        assert(theron_v1_world_object_track19_item_name_raw(
                   world, &wrong_property, &name, &name_size) == 0);
        wrong_property = *object;
        wrong_property.source_property_valid = 0u;
        assert(theron_v1_world_object_track19_item_name_raw(
                   world, &wrong_property, &name, &name_size) == 0);
    }
    assert(assert_real_item_roundtrip(world) == 1);
    track19.raw_properties[0][0] ^= 1u;
    assert(theron_v1_world_bind_track19_item_name_bank(
               world, &track19, variant) == 0);
    free(world);
}

static void test_authenticated_world_spawn_binding(
    const char *us_path, const char *jp_path) {
    size_t raw_size = 0u;
    uint8_t *raw = load_raw_bytes(us_path, &raw_size);
    Theron_Track02SpawnSource source;
    Theron_V1_World world;

    assert(raw != NULL);
    memset(&source, 0, sizeof(source));
    assert(theron_v1_track02_decode_spawn_source(
               raw, raw_size, THERON_V1_TRACK02_VARIANT_US_BIN,
               &source) == 1);
    theron_v1_world_init(&world);
    assert(theron_v1_world_bind_track02_spawn_source(
               &world, &source, THERON_V1_TRACK02_VARIANT_US_BIN) == 1);
    assert(world.track02_spawn_source.authenticated == 1);
    assert(world.track02_spawn_source.variant ==
           THERON_V1_TRACK02_VARIANT_US_BIN);
    for (unsigned int i = 0u; i < THERON_TRACK02_SPAWN_ZONE_COUNT; ++i) {
        const Theron_SpawnZoneDesc *zone = theron_v1_track02_spawn_zone(i);
        assert(zone != NULL);
        assert(world.track02_spawn_source.zones[i].map_width == zone->map_width);
        assert(world.track02_spawn_source.zones[i].map_height == zone->map_height);
        assert(theron_v1_world_track02_spawn_category(&world, i) ==
               world.track02_spawn_source.zones[i].category);
    }
    assert(theron_v1_world_track02_spawn_category(
               &world, THERON_TRACK02_SPAWN_ZONE_COUNT) == 0xffu);
    free(raw);

    if (jp_path) {
        raw = load_raw_bytes(jp_path, &raw_size);
        assert(raw != NULL);
        memset(&source, 0, sizeof(source));
        assert(theron_v1_track02_decode_spawn_source(
                   raw, raw_size, THERON_V1_TRACK02_VARIANT_JP_BIN,
                   &source) == 1);
        theron_v1_world_init(&world);
        assert(theron_v1_world_bind_track02_spawn_source(
                   &world, &source,
                   THERON_V1_TRACK02_VARIANT_JP_BIN) == 1);
        assert(world.track02_spawn_source.authenticated == 1);
        assert(world.track02_spawn_source_variant ==
               THERON_V1_TRACK02_VARIANT_JP_BIN);
        /* JP source bytes are now retained, but category semantics remain
         * closed until the JP runtime consumer is authenticated. */
        assert(theron_v1_world_track02_spawn_category(&world, 0u) == 0xffu);
        free(raw);
    }
    printf("  authenticated Track 02 spawn source reaches world binding\n");
}

static const char *find_track02(void) {
    const char *explicit_path = getenv("FIRESTAFF_THERON_TRACK02_RAW");
    const char *home = getenv("HOME");
    static char path[512];
    const char *candidates[3] = { explicit_path, NULL, NULL };
    if (home && home[0]) {
        snprintf(path, sizeof(path), "%s/.firestaff/data/theron/TQUS02.bin",
                 home);
        candidates[1] = path;
        snprintf(path + 256, sizeof(path) - 256,
                 "%s/.firestaff/data/theron/raw-us/"
                 "Dungeon Master - Theron's Quest (USA) (Track 02).bin",
                 home);
        candidates[2] = path + 256;
    }
    for (unsigned int i = 0; i < 3u; ++i) {
        FILE *fp;
        if (!candidates[i] || !candidates[i][0]) continue;
        fp = fopen(candidates[i], "rb");
        if (fp) { fclose(fp); return candidates[i]; }
    }
    return NULL;
}

static void test_real_us_iso_dungeons_against_raw(
    const uint8_t *raw_user_data, size_t raw_user_data_size) {
    static const unsigned int expected_maps[THERON_DUNGEON_COUNT] = {
        4u, 8u, 5u, 6u, 3u, 4u, 4u
    };
    static const unsigned int expected_source_objects[THERON_DUNGEON_COUNT] = {
        291u, 291u, 299u, 382u, 403u, 343u, 260u
    };
    const size_t pregap_bytes =
        225u * THERON_TRACK02_RAW_USER_DATA_BYTES;
    const char *home = getenv("HOME");
    const char *path = getenv("FIRESTAFF_THERON_US_ISO");
    char fallback[1024];
    uint8_t *iso = NULL;
    uint8_t *normalized = NULL;
    size_t iso_size = 0u;

    if ((!path || !path[0]) && home && home[0]) {
        snprintf(fallback, sizeof(fallback),
                 "%s/.firestaff/cache/theron/"
                 "TQUS02-ceb02343868f80cec899e9b239aff2da.iso", home);
        path = fallback;
    }
    if (!path || !(iso = load_raw_bytes(path, &iso_size))) {
        printf("  SKIP: authentic assembled US Track 02 ISO unavailable\n");
        return;
    }
    assert(iso_size == 6596608u);
    assert(theron_v1_track02_raw_bytes_match_md5(
        iso, iso_size, THERON_TRACK02_MD5_US_ISO));
    assert(raw_user_data_size == pregap_bytes + iso_size);
    assert(memcmp(raw_user_data + pregap_bytes, iso, iso_size) == 0);

    /* This zero prefix restores only the raw image's absent 225-sector
     * address space. All media bytes remain from the hash-verified ISO. */
    normalized = (uint8_t *)calloc(raw_user_data_size, 1u);
    assert(normalized != NULL);
    memcpy(normalized + pregap_bytes, iso, iso_size);

    for (int dungeon = 1; dungeon <= THERON_DUNGEON_COUNT; ++dungeon) {
        Theron_V1_World *raw_world =
            (Theron_V1_World *)calloc(1u, sizeof(*raw_world));
        Theron_V1_World *iso_world =
            (Theron_V1_World *)calloc(1u, sizeof(*iso_world));
        Theron_DungeonLoadResult raw_result;
        Theron_DungeonLoadResult iso_result;
        assert(raw_world != NULL && iso_world != NULL);
        theron_v1_world_init(raw_world);
        theron_v1_world_init(iso_world);
        raw_world->current_dungeon = dungeon;
        iso_world->current_dungeon = dungeon;
        assert(theron_v1_track02_load_full_dungeon_for_variant(
                   raw_world, dungeon, raw_user_data, raw_user_data_size,
                   THERON_TRACK02_VARIANT_US_BIN, &raw_result) == 0);
        assert(theron_v1_track02_load_full_dungeon_for_variant(
                   iso_world, dungeon, normalized, raw_user_data_size,
                   THERON_TRACK02_VARIANT_US_BIN, &iso_result) == 0);
        assert((unsigned int)iso_result.levels_loaded ==
               expected_maps[dungeon - 1]);
        assert(iso_result.levels_loaded == raw_result.levels_loaded);
        assert(iso_result.source_object_count ==
               expected_source_objects[dungeon - 1]);
        assert(iso_result.source_object_count == raw_result.source_object_count);
        assert(iso_result.source_records_decoded ==
               raw_result.source_records_decoded);
        assert(iso_result.source_property_table_verified == 1);
        assert(iso_result.source_property_table_offset ==
               raw_result.source_property_table_offset);
        assert(memcmp(iso_result.source_category_counts,
                      raw_result.source_category_counts,
                      sizeof(iso_result.source_category_counts)) == 0);
        assert(memcmp(iso_world->source_objects, raw_world->source_objects,
                      iso_result.source_object_count *
                          sizeof(iso_world->source_objects[0])) == 0);
        for (int level = 0; level < iso_result.levels_loaded; ++level) {
            const Theron_V1_Level *raw_level =
                &raw_world->levels[dungeon - 1][level];
            const Theron_V1_Level *iso_level =
                &iso_world->levels[dungeon - 1][level];
            assert(iso_level->source_header_verified == 1);
            assert(iso_level->source_header_level_index ==
                   raw_level->source_header_level_index);
            assert(iso_level->width == raw_level->width);
            assert(iso_level->height == raw_level->height);
            assert(iso_level->source_xp_modifier ==
                   raw_level->source_xp_modifier);
            assert(iso_level->source_door_type1 ==
                   raw_level->source_door_type1);
            assert(iso_level->source_door_type2 ==
                   raw_level->source_door_type2);
            assert(memcmp(iso_level->source_tiles, raw_level->source_tiles,
                          sizeof(iso_level->source_tiles)) == 0);
        }
        printf("  authentic US ISO %s: %u maps and %u source objects match raw Track 02\n",
               (const char *const[]) {"AKUTUBA", "DRATOR", "FORMICIA",
                   "SARMON", "SHADODAN", "THIEVES", "DEMON"}[dungeon - 1],
               iso_result.levels_loaded, iso_result.source_object_count);
        free(raw_world);
        free(iso_world);
    }
    free(normalized);
    free(iso);
}

static void test_real_clonecd_dungeons(const char *path) {
    static const size_t us_property_offsets[THERON_DUNGEON_COUNT] = {
        0x099825u, 0x0d9dc5u, 0x11a4d4u, 0x159d1du,
        0x19a64eu, 0x1d999fu, 0x21a32du
    };
    static const uint16_t text_words[THERON_DUNGEON_COUNT] = {
        0x013cu, 208u, 224u, 232u, 224u, 217u, 232u
    };
    size_t track02_size = 0u, user_data_size = 0u;
    uint8_t *track02 = load_raw_bytes(path, &track02_size);
    uint8_t *user_data = load_track02_ud(path, &user_data_size);
    assert(track02 != NULL && user_data != NULL);
    for (int dungeon = 1; dungeon <= THERON_DUNGEON_COUNT; ++dungeon) {
        Theron_V1_World *world = (Theron_V1_World *)calloc(1u, sizeof(*world));
        Theron_DungeonLoadResult result;
        Theron_DungeonData maps;
        assert(world != NULL);
        theron_v1_world_init(world);
        world->current_dungeon = dungeon;
        bind_real_track02_party(world, track02, track02_size,
                                THERON_TRACK02_MD5_US_CLONECD_BIN);
        assert(theron_v1_track02_load_full_dungeon_for_variant(
                   world, dungeon, user_data, user_data_size,
                   THERON_TRACK02_VARIANT_US_CLONECD_RAW, &result) == 0);
        assert(theron_v1_track02_dungeon_map_load_for_variant(
                   user_data, user_data_size,
                   THERON_TRACK02_VARIANT_US_CLONECD_RAW,
                   (unsigned int)(dungeon - 1), &maps) == 1);
        assert(result.levels_loaded == maps.map_count);
        assert(result.source_records_decoded > 0);
        assert(result.raw_only_item_refs == 0);
        assert(result.source_property_table_verified == 1);
        assert(result.source_property_table_offset ==
               us_property_offsets[dungeon - 1] - 0x70800u);
        assert(result.source_text_data_count == text_words[dungeon - 1]);
        assert(result.source_object_count ==
               (unsigned int)result.source_occurrences_decoded);
        assert(result.source_item_properties_bound > 0);
        printf("  authentic US CloneCD %s: %d maps, %u source objects, "
               "%u text words OK\n",
               (const char *const[]){"AKUTUBA", "DRATOR", "FORMICIA",
                   "SARMON", "SHADODAN", "THIEVES", "DEMON"}[dungeon - 1],
               result.levels_loaded, result.source_object_count,
               result.source_text_data_count);
        free(world);
    }
    free(track02);
    free(user_data);
}

static const char *find_jp_track02(void) {
    const char *explicit_path = getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *home = getenv("HOME");
    static char path[512];
    if (explicit_path && explicit_path[0]) return explicit_path;
    if (!home || !home[0]) return NULL;
    snprintf(path, sizeof(path), "%s/.firestaff/data/theron/TQJP02.bin",
             home);
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;
    fclose(fp);
    return path;
}

/* TQJP02End.iso is the authentic empty 149-sector suffix of the full JP raw
 * Track 02. Keep its non-launchable suffix contract separate from the full
 * CUE projection recovered from Track 02. */
static void test_jp_rev1_iso_empty_suffix_dungeon_boundary(void) {
    const char *path = getenv("FIRESTAFF_THERON_JP_STUB_ISO");
    uint8_t *iso;
    size_t iso_size = 0u;
    Theron_DungeonData maps;
    Theron_Track02ItemNameSource names;
    Theron_ThingData things;
    Theron_V1_World *world;
    Theron_DungeonLoadResult result;

    if (!path || !path[0]) {
        path = NULL;
    }
    if (path && path[0]) {
        struct stat st;
        if (stat(path, &st) != 0 || st.st_size != 305152) path = NULL;
    }
    if (!path || !(iso = load_raw_bytes(path, &iso_size))) {
        puts("  SKIP: authentic JP Rev. 1 empty ISO suffix unavailable");
        return;
    }
    assert(iso_size == 305152u);
    assert(theron_v1_track02_raw_bytes_match_md5(
        iso, iso_size, "397039af02d50d15c70b74088eb8a1cb"));
    for (size_t i = 0u; i < iso_size; ++i) assert(iso[i] == 0u);
    assert(!theron_v1_track02_dungeon_map_load_for_variant(
        iso, iso_size, THERON_TRACK02_VARIANT_JP_REV1_ISO, 0u, &maps));
    assert(!theron_v1_track02_decode_item_name_source(
        iso, iso_size, 1, 1u, &names));
    assert(!theron_v1_track02_thing_data_load_for_variant(
        iso, iso_size, THERON_TRACK02_VARIANT_JP_REV1_ISO, 0u,
        (const uint16_t[THERON_ITEM_CATEGORY_COUNT]){0}, 0u, &things));

    world = (Theron_V1_World *)calloc(1u, sizeof(*world));
    assert(world != NULL);
    theron_v1_world_init(world);
    assert(theron_v1_track02_load_full_dungeon_for_variant(
        world, 1, iso, iso_size, THERON_TRACK02_VARIANT_JP_REV1_ISO,
        &result) == -1);
    free(world);
    free(iso);
    puts("  authentic JP Rev. 1 empty ISO suffix is rejected as a complete dungeon source");
}

static void test_jp_cue_iso_map_source(void) {
    const char *path = getenv("FIRESTAFF_THERON_JP_TRACK02_ISO");
    const char *raw_path = find_jp_track02();
    uint8_t *iso;
    uint8_t *raw_user_data;
    uint8_t *normalized;
    size_t iso_size = 0u;
    size_t raw_user_data_size = 0u;
    static const unsigned int expected_maps[THERON_DUNGEON_COUNT] = {
        4u, 8u, 5u, 6u, 3u, 4u, 4u
    };
    static const unsigned int expected_objects[THERON_DUNGEON_COUNT] = {
        291u, 291u, 299u, 382u, 403u, 343u, 260u
    };
    static const char *const expected_roster_names[8] = {
        "THERON", "MARA", "LINOS", "HEXA", "HAKAR", "TIRAN", "DOTAN",
        "PENTAI"
    };
    static const char *const expected_roster_titles[8] = {
        "", "GUARDIAN OF WISDO", "THE RESOLUTE", "LORD OF FEALTY",
        "THE BRAVE", "KNIGHT OF STRENGT", "MASTER OF THE WIN",
        "THE SURVIVOR"
    };
    Theron_DungeonData maps;
    Theron_Track02UserDataWindowCatalog windows;
    Theron_Track02BankSignal bank_signal;
    Theron_Track02UserDataWindow window;
    Theron_Track02InitialCandidateBinding candidate_binding;
    Theron_Track02StartupTextMarkerCatalog text;
    Theron_Track02StartupTextMarker text_marker;
    Theron_Track02StartupRosterNameCatalog roster;
    Theron_Track02StartupBitmapCatalog bitmaps;
    Theron_Track02FontTileReceipt font;
    Theron_Track02PaletteWindowEvidence palette;
    char text_bytes[768];
    size_t text_byte_count = 0u;
    uint8_t window_bytes[12u + 32u * 27u];
    size_t window_byte_count = 0u;
    if (!path || !path[0] || !(iso = load_raw_bytes(path, &iso_size))) {
        puts("  SKIP: authentic JP CUE-projected ISO unavailable");
        return;
    }
    assert(iso_size == 6596608u);
    assert(theron_v1_track02_raw_bytes_match_md5(
        iso, iso_size, THERON_TRACK02_MD5_JP_ISO));
    assert(raw_path != NULL);
    raw_user_data = load_track02_ud(raw_path, &raw_user_data_size);
    assert(raw_user_data != NULL);
    assert(raw_user_data_size >= 224u * UD_PER_SECTOR + iso_size);
    assert(memcmp(iso, raw_user_data + 224u * UD_PER_SECTOR, iso_size) == 0);
    assert(theron_v1_track02_find_bank_signal(
        iso, iso_size, THERON_TRACK02_MD5_JP_ISO, &bank_signal) ==
        THERON_TRACK02_SIGNAL_OK);
    assert(bank_signal.anchor_count == 3u);
    assert(bank_signal.descriptor_offsets[0] == 0x5b2406u);
    normalized = (uint8_t *)calloc(raw_user_data_size, 1u);
    assert(normalized != NULL);
    memcpy(normalized + 224u * UD_PER_SECTOR, iso, iso_size);
    assert(!theron_v1_track02_dungeon_map_load_for_variant(
        iso, iso_size, THERON_TRACK02_VARIANT_JP_REV1_ISO, 0u, &maps));
    assert(theron_v1_track02_catalog_user_data_windows(
        iso, iso_size, THERON_TRACK02_MD5_JP_ISO, &windows) ==
        THERON_TRACK02_SIGNAL_OK);
    assert(windows.variant == THERON_TRACK02_VARIANT_JP_REV1_ISO);
    assert(windows.entry_count == 7u);
    assert(windows.overflow_count == 0u);
    for (size_t anchor = 0u; anchor < bank_signal.anchor_count; ++anchor) {
        const Theron_Track02UserDataWindowRole roles[2] = {
            THERON_TRACK02_USER_DATA_WINDOW_BANK_DESCRIPTOR_TABLE,
            THERON_TRACK02_USER_DATA_WINDOW_POST_BOUNDARY_SPAN
        };
        const size_t offsets[2] = {
            bank_signal.descriptor_offsets[anchor],
            bank_signal.post_boundary_span_offsets[anchor]
        };
        const size_t lengths[2] = {18u, 44u};
        for (size_t kind = 0u; kind < 2u; ++kind) {
            const Theron_Track02UserDataWindow *entry =
                &windows.entries[anchor * 2u + kind];
            assert(entry->role == roles[kind]);
            assert(entry->source_offset_kind ==
                   THERON_TRACK02_SOURCE_OFFSET_JP_CUE_INDEX01);
            assert(entry->raw_offset == offsets[kind]);
            assert(entry->user_data_offset == offsets[kind]);
            assert(entry->byte_count == lengths[kind]);
            assert(entry->anchor_index == anchor);
            assert(memcmp(iso + offsets[kind],
                          raw_user_data + 224u * UD_PER_SECTOR + offsets[kind],
                          lengths[kind]) == 0);
            assert(theron_v1_track02_copy_user_data_window_by_role(
                iso, iso_size, THERON_TRACK02_MD5_JP_ISO, roles[kind],
                anchor, window_bytes, sizeof(window_bytes),
                &window_byte_count, &window) == THERON_TRACK02_SIGNAL_OK);
            assert(window_byte_count == lengths[kind]);
            assert(window.source_offset_kind ==
                   THERON_TRACK02_SOURCE_OFFSET_JP_CUE_INDEX01);
            assert(window.raw_offset == offsets[kind]);
            assert(window.user_data_offset == offsets[kind]);
            assert(memcmp(window_bytes, iso + offsets[kind], lengths[kind]) ==
                   0);
        }
    }
    assert(theron_v1_track02_bind_initial_level_candidate(
        iso, iso_size, THERON_TRACK02_MD5_JP_ISO,
        bank_signal.descriptor_offsets[0], &candidate_binding) ==
        THERON_TRACK02_LEVEL_HANDOFF_OK);
    assert(candidate_binding.candidate_count == 1u);
    assert(candidate_binding.expected_offset_valid);
    assert(candidate_binding.expected_offset == 0x5a9114u);
    assert(candidate_binding.matches_initial_anchor);
    assert(candidate_binding.candidate.absolute_offset == 0x5a9114u);
    assert(candidate_binding.candidate.descriptor_delta == 0x92f2u);
    assert(candidate_binding.candidate.user_data_offset_valid);
    assert(candidate_binding.candidate.user_data_offset == 0x5a9114u);
    assert(candidate_binding.candidate.byte_count == 0x36cu);
    assert(memcmp(iso + 0x5a9114u,
                  raw_user_data + 224u * UD_PER_SECTOR + 0x5a9114u,
                  0x36cu) == 0);
    assert(theron_v1_track02_copy_user_data_window_by_role(
        iso, iso_size, THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_USER_DATA_WINDOW_INITIAL_LEVEL_CANDIDATE, 0u,
        window_bytes, sizeof(window_bytes), &window_byte_count, &window) ==
        THERON_TRACK02_SIGNAL_OK);
    assert(window.source_offset_kind ==
           THERON_TRACK02_SOURCE_OFFSET_JP_CUE_INDEX01);
    assert(window.raw_offset == 0x5a9114u);
    assert(window.user_data_offset == 0x5a9114u);
    assert(window.byte_count == 0x36cu);
    assert(window.anchor_index == 0u);
    assert(window.candidate_index == 0u);
    assert(window_byte_count == 0x36cu);
    assert(memcmp(window_bytes, iso + 0x5a9114u, 0x36cu) == 0);
    assert(memcmp(window_bytes,
                  raw_user_data + 224u * UD_PER_SECTOR + 0x5a9114u,
                  0x36cu) == 0);
    assert(theron_v1_track02_catalog_user_data_windows(
        iso, iso_size, "397039af02d50d15c70b74088eb8a1cb", &windows) ==
        THERON_TRACK02_SIGNAL_UNSUPPORTED_VARIANT);
    assert(theron_v1_track02_copy_user_data_window_by_role(
        iso, iso_size, "397039af02d50d15c70b74088eb8a1cb",
        THERON_TRACK02_USER_DATA_WINDOW_BANK_DESCRIPTOR_TABLE, 0u,
        window_bytes, sizeof(window_bytes), &window_byte_count, &window) ==
        THERON_TRACK02_SIGNAL_UNSUPPORTED_VARIANT);
    assert(theron_v1_track02_catalog_startup_text_markers(
        iso, iso_size, THERON_TRACK02_MD5_JP_ISO, &text) ==
        THERON_TRACK02_SIGNAL_OK);
    assert(text.variant == THERON_TRACK02_VARIANT_JP_REV1_ISO);
    assert(text.marker_count > 0u);
    assert(text.markers[0].kind ==
           THERON_TRACK02_STARTUP_TEXT_JP_CHAMPION_ROSTER_CLUSTER);
    assert(text.markers[0].raw_offset == text.markers[0].user_data_offset);
    assert(theron_v1_track02_copy_startup_text_marker(
        iso, iso_size, THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_STARTUP_TEXT_JP_CHAMPION_ROSTER_CLUSTER, 0u,
        text_bytes, sizeof(text_bytes), &text_byte_count,
        &text_marker) == THERON_TRACK02_SIGNAL_OK);
    assert(text_byte_count == text_marker.byte_count);
    assert(text_marker.raw_offset == text_marker.user_data_offset);
    assert(memcmp(text_bytes, "THERON", 6u) == 0);
    for (size_t i = 0u; i < 7u; ++i) {
        assert(test_bytes_contain((const uint8_t *)text_bytes,
                                  text_byte_count,
                                  expected_roster_names[i]));
    }
    assert(theron_v1_track02_catalog_startup_roster_names(
        iso, iso_size, THERON_TRACK02_MD5_JP_ISO, &roster) ==
        THERON_TRACK02_SIGNAL_OK);
    assert(roster.variant == THERON_TRACK02_VARIANT_JP_REV1_ISO);
    assert(roster.name_count == 8u);
    assert(strcmp(roster.names[0].name, "THERON") == 0);
    assert(roster.names[0].raw_offset == 0x0b3d98u);
    for (size_t i = 0u; i < roster.name_count; ++i) {
        assert(strcmp(roster.names[i].name, expected_roster_names[i]) == 0);
        assert(strcmp(roster.names[i].title, expected_roster_titles[i]) == 0);
        assert(roster.names[i].raw_offset >= 0x0b3d98u);
        assert(roster.names[i].raw_offset < 0x0b3d98u + 2352u);
        assert(roster.names[i].title_raw_offset ==
               roster.names[i].raw_offset + strlen(expected_roster_names[i]) +
                   1u);
    }
    assert(theron_v1_track02_catalog_startup_bitmap_samples(
        iso, iso_size, THERON_TRACK02_MD5_JP_ISO, &bitmaps) ==
        THERON_TRACK02_SIGNAL_OK);
    assert(bitmaps.variant == THERON_TRACK02_VARIANT_JP_REV1_ISO);
    assert(bitmaps.sample_count > 0u);
    assert((bitmaps.route_mask &
            (THERON_TRACK02_STARTUP_BITMAP_ROUTE_TITLE |
             THERON_TRACK02_STARTUP_BITMAP_ROUTE_STAGE |
             THERON_TRACK02_STARTUP_BITMAP_ROUTE_SOUL_ROOM |
             THERON_TRACK02_STARTUP_BITMAP_ROUTE_FORCEFIELD)) ==
           (THERON_TRACK02_STARTUP_BITMAP_ROUTE_TITLE |
            THERON_TRACK02_STARTUP_BITMAP_ROUTE_STAGE |
            THERON_TRACK02_STARTUP_BITMAP_ROUTE_SOUL_ROOM |
            THERON_TRACK02_STARTUP_BITMAP_ROUTE_FORCEFIELD));
    assert(theron_v1_track02_extract_font_tiles(
        iso, iso_size, THERON_TRACK02_MD5_JP_ISO, &font) ==
        THERON_TRACK02_SIGNAL_OK);
    assert(font.valid == 1);
    assert(font.variant == THERON_TRACK02_VARIANT_JP_REV1_ISO);
    assert(font.tile_count == THERON_TRACK02_FONT_TILE_COUNT);
    assert(font.user_data_offset == 0x1F2A00u);
    assert(theron_v1_track02_inspect_4bpp_palette_window(
        iso, iso_size, THERON_TRACK02_MD5_JP_ISO, 0u, &palette) ==
        THERON_TRACK02_SIGNAL_UNSUPPORTED_VARIANT);
    for (int dungeon = 1; dungeon <= THERON_DUNGEON_COUNT; ++dungeon) {
        Theron_V1_World *world =
            (Theron_V1_World *)calloc(1u, sizeof(*world));
        Theron_DungeonLoadResult result;
        assert(world != NULL);
        theron_v1_world_init(world);
        world->current_dungeon = dungeon;
        assert(theron_v1_track02_load_full_dungeon_for_variant(
            world, dungeon, normalized, raw_user_data_size,
            THERON_TRACK02_VARIANT_JP_BIN, &result) == 0);
        assert((unsigned int)result.levels_loaded == expected_maps[dungeon - 1]);
        assert(result.source_object_count == expected_objects[dungeon - 1]);
        assert(result.source_property_table_verified == 1);
        free(world);
    }
    free(normalized);
    free(raw_user_data);
    free(iso);
    puts("  authentic JP CUE ISO matches raw Track 02 after INDEX 01, catalogs its bounded startup candidate, and loads all seven source dungeon banks through the JP decoder");
}

static void assert_source_category_census(
    const Theron_DungeonLoadResult *result) {
    unsigned int total = 0;
    for (unsigned int category = 0; category < THERON_ITEM_CATEGORY_COUNT;
         ++category) {
        total += result->source_category_counts[category];
        if ((category > THERON_CAT_MISC && category < THERON_CAT_MISSILE) ||
            category > THERON_CAT_CLOUD)
            assert(result->source_category_counts[category] == 0);
    }
    assert(total == result->source_object_count);
}

static void assert_source_type_census(
    const Theron_DungeonLoadResult *result) {
    uint32_t expected[THERON_ITEM_CATEGORY_COUNT][8] = {{0}};
    for (unsigned int i = 0; i < result->source_object_count; ++i) {
        const Theron_Track02SourceObjectOccurrence *occ =
            &result->source_objects[i];
        assert(occ->source_index < THERON_MAX_ITEMS_PER_CAT);
        unsigned int type_value = 0;
        int has_type = 1;
        switch (occ->category) {
        case THERON_CAT_MONSTER:
            type_value = occ->decoded.value.monster.type;
            break;
        case THERON_CAT_WEAPON:
            type_value = occ->decoded.value.weapon.type;
            break;
        case THERON_CAT_CLOTHING:
            type_value = occ->decoded.value.clothing.type;
            break;
        case THERON_CAT_SCROLL:
            type_value = occ->decoded.value.scroll.type;
            break;
        case THERON_CAT_POTION:
            type_value = occ->decoded.value.potion.type;
            break;
        case THERON_CAT_MISC:
            type_value = occ->decoded.value.misc.type;
            break;
        default:
            has_type = 0;
            break;
        }
        if (has_type)
            expected[occ->category][type_value >> 5] |=
                1u << (type_value & 31u);
    }
    assert(memcmp(expected, result->source_type_value_mask,
                  sizeof(expected)) == 0);
}

static unsigned int expected_live_monsters(const Theron_V1_World *world) {
    unsigned int count = 0;
    for (unsigned int i = 0; i < world->source_monster_count; ++i) {
        const Theron_V1_SourceMonsterRecord *record =
            &world->source_monsters[i];
        if (record->dungeon_id != world->current_dungeon ||
            record->level != world->current_level) continue;
        unsigned int members = (unsigned int)record->number + 1u;
        if (members > 4u) members = 4u;
        for (unsigned int slot = 0; slot < members; ++slot)
            if (record->health[slot] != 0u) ++count;
    }
    return count;
}

static void assert_real_monster_ledger_roundtrip(
    const Theron_V1_World *source_world) {
    Theron_V1_World *restored;
    uint8_t *bytes;
    size_t size;
    int later_level = -1;

    assert(source_world != NULL);
    assert(source_world->source_monster_count > 0u);
    size = theron_v1_world_serialize_size(source_world);
    assert(size > 0u);
    bytes = (uint8_t *)malloc(size);
    restored = (Theron_V1_World *)malloc(sizeof(*restored));
    assert(bytes != NULL && restored != NULL);
    assert(theron_v1_world_serialize(source_world, bytes, size) == size);

    /* Keep the already authenticated level/media envelope, but erase the
     * category-4 ledger so success cannot come from the destination world. */
    *restored = *source_world;
    restored->source_monster_count = 0u;
    memset(restored->source_monsters, 0, sizeof(restored->source_monsters));
    assert(theron_v1_world_deserialize(restored, bytes, size) == 0);
    assert(restored->source_monster_count ==
           source_world->source_monster_count);
    for (unsigned int i = 0; i < source_world->source_monster_count; ++i) {
        const Theron_V1_SourceMonsterRecord *left =
            &source_world->source_monsters[i];
        const Theron_V1_SourceMonsterRecord *right =
            &restored->source_monsters[i];
        assert(right->dungeon_id == left->dungeon_id);
        assert(right->level == left->level);
        assert(right->x == left->x && right->y == left->y);
        assert(right->source_ref == left->source_ref);
        assert(right->source_index == left->source_index);
        assert(right->chested == left->chested);
        assert(right->type == left->type);
        assert(right->position == left->position);
        assert(right->number == left->number);
        assert(right->direction_flags == left->direction_flags);
        assert(right->flags_word == left->flags_word);
        assert(right->unknown_word == left->unknown_word);
        assert(memcmp(right->health, left->health,
                      sizeof(left->health)) == 0);
        assert(right->raw_size == left->raw_size);
        assert(memcmp(right->raw, left->raw, sizeof(left->raw)) == 0);
        if (left->level != source_world->current_level)
            later_level = left->level;
    }

    /* A Continue must be able to rebuild another real level from the saved
     * ledger, not merely retain the creatures that were live at save time. */
    assert(later_level >= 0);
    restored->current_level = later_level;
    restored->creature_count = 0;
    memset(restored->creatures, 0, sizeof(restored->creatures));
    assert(theron_v1_world_spawn_level_creatures(restored) == 0);
    assert((unsigned int)restored->creature_count ==
           expected_live_monsters(restored));
    assert(restored->creature_count > 0);

    free(restored);
    free(bytes);
}

static int assert_real_item_roundtrip(Theron_V1_World *world) {
    int found = 0;
    int selected_nonfirst = 0;
    int original_level = world->current_level;
    int initial_objects;

    /* Exercise one object from the loaded level, not a hand-built fixture.
     * T900 ownership remains source-gated: the item must carry its real
     * category, source reference, item type and verified 6-byte property row
     * through TAKE and DROP. */
    for (int i = 0; i < world->object_count; ++i) {
        Theron_V1_Object *object = &world->objects[i];
        int inventory_slot = -1;
        int earlier_carryable = 0;
        int facing = -1;
        uint16_t source_ref;
        uint16_t source_next_ref;
        uint16_t source_index;
        uint8_t source_category;
        uint8_t source_position;
        uint8_t source_dungeon;
        uint8_t source_level;
        uint8_t source_x;
        uint8_t source_y;
        uint8_t source_raw_size;
        uint8_t source_raw[16];
        const uint8_t *source_item_name = NULL;
        size_t source_item_name_size = 0u;
        const uint8_t *status_item_name = NULL;
        size_t status_item_name_size = 0u;
        int status_item_name_variant = 0;
        Theron_V1_BootRuntimeInputReceipt input_receipt;
        if (object->level != world->current_level ||
            !object->source_ref || !object->source_property_valid ||
            (object->source_category != THERON_CAT_WEAPON &&
             object->source_category != THERON_CAT_CLOTHING &&
             object->source_category != THERON_CAT_SCROLL &&
             object->source_category != THERON_CAT_POTION &&
             object->source_category != THERON_CAT_MISC)) {
            continue;
        }
        if (world->track19_item_names.item_mapping_proven &&
            object->source_dungeon == 4u) {
            const uint8_t *track19_name = NULL;
            size_t track19_name_size = 0u;
            if (!theron_v1_world_object_track19_item_name_raw(
                    world, object, &track19_name, &track19_name_size)) {
                continue;
            }
        }
        for (int j = 0; j < i; ++j) {
            const Theron_V1_Object *earlier = &world->objects[j];
            if (earlier->dungeon_id == object->dungeon_id &&
                earlier->level == object->level &&
                earlier->x == object->x && earlier->y == object->y &&
                !(earlier->flags & THERON_OBJ_F_PICKED_UP) &&
                (earlier->source_category == THERON_CAT_WEAPON ||
                 earlier->source_category == THERON_CAT_CLOTHING ||
                 earlier->source_category == THERON_CAT_SCROLL ||
                 earlier->source_category == THERON_CAT_POTION ||
                 earlier->source_category == THERON_CAT_MISC)) {
                earlier_carryable = 1;
                break;
            }
        }
        if (earlier_carryable) continue;
        for (int dir = 0; dir < THERON_DIR_COUNT; ++dir) {
            int px = object->x - g_theron_dir_dx[dir];
            int py = object->y - g_theron_dir_dy[dir];
            const Theron_V1_Level *level =
                &world->levels[world->current_dungeon - 1][object->level];
            if (px >= 0 && py >= 0 && px < level->width && py < level->height &&
                level->squares[py][px] != THERON_SQUARE_WALL) {
                theron_v1_party_place(world, px, py, dir);
                facing = dir;
                break;
            }
        }
        if (facing < 0) continue;
        /* Prefer a real occurrence hidden behind another source record.  It
         * is the regression case for TAKE's category-aware chain walk. */
        if (theron_v1_object_at_in_dungeon(
                world, world->current_dungeon, world->current_level,
                object->x, object->y) == object && selected_nonfirst == 0)
            continue;
        selected_nonfirst = 1;
        world->current_level = object->level;
        initial_objects = world->object_count;
        source_ref = object->source_ref;
        source_next_ref = object->source_next_ref;
        source_index = object->source_index;
        source_category = object->source_category;
        source_position = object->source_position;
        assert(object->source_origin_valid);
        source_dungeon = object->source_dungeon;
        source_level = object->source_level;
        source_x = object->source_x;
        source_y = object->source_y;
        source_raw_size = object->source_raw_size;
        memcpy(source_raw, object->source_raw, sizeof(source_raw));
        assert(theron_v1_world_object_item_name_raw(
            world, object, &source_item_name, &source_item_name_size));
        assert(source_item_name_size > 0u);
        assert(theron_v1_boot_runtime_handle_m12_input_with_inventory_slot(
                   world, NULL, M12_MENU_INPUT_PICKUP_ITEM, -1,
                   &input_receipt) == 1);
        assert(input_receipt.picked_up == 1);
        inventory_slot = input_receipt.inventory_slot;
        assert(inventory_slot >= 0);
        assert(world->inventory_source[world->party.active_slot]
                   [inventory_slot].source_ref == source_ref);
        assert(world->inventory_source[world->party.active_slot]
                   [inventory_slot].source_position == source_position);
        assert(world->inventory_source[world->party.active_slot]
                   [inventory_slot].source_origin_valid);
        assert(world->inventory_source[world->party.active_slot]
                   [inventory_slot].source_dungeon == source_dungeon);
        assert(world->inventory_source[world->party.active_slot]
                   [inventory_slot].source_level == source_level);
        assert(world->inventory_source[world->party.active_slot]
                   [inventory_slot].source_x == source_x);
        assert(world->inventory_source[world->party.active_slot]
                   [inventory_slot].source_y == source_y);
        assert(world->inventory_source[world->party.active_slot]
                   [inventory_slot].source_raw_size == source_raw_size);
        assert(memcmp(world->inventory_source[world->party.active_slot]
                          [inventory_slot].source_raw,
                      source_raw, source_raw_size) == 0);
        assert(world->inventory_source[world->party.active_slot]
                   [inventory_slot].property_valid);
        assert(memcmp(world->inventory_source[world->party.active_slot]
                          [inventory_slot].property,
                      object->source_property,
                      sizeof(object->source_property)) == 0);
        {
            const uint8_t *inventory_item_name = NULL;
            size_t inventory_item_name_size = 0u;
            Theron_V1_InventorySourceRecord *carried =
                &world->inventory_source[world->party.active_slot]
                                        [inventory_slot];
            uint8_t saved_property_byte = carried->property[0];
            assert(theron_v1_world_inventory_source_track02_item_name_raw(
                world, world->party.active_slot, inventory_slot,
                &inventory_item_name, &inventory_item_name_size));
            assert(inventory_item_name_size == source_item_name_size);
            assert(memcmp(inventory_item_name, source_item_name,
                          source_item_name_size) == 0);
            carried->property[0] ^= 0x01u;
            inventory_item_name = source_item_name;
            inventory_item_name_size = 1u;
            assert(!theron_v1_world_inventory_source_track02_item_name_raw(
                world, world->party.active_slot, inventory_slot,
                &inventory_item_name, &inventory_item_name_size));
            assert(inventory_item_name == NULL &&
                   inventory_item_name_size == 0u);
            carried->property[0] = saved_property_byte;
        }
        status_item_name = source_item_name;
        status_item_name_size = source_item_name_size;
        status_item_name_variant =
            world->track02_item_names[source_dungeon - 1u].variant;
        if (world->track19_item_names.item_mapping_proven &&
            source_dungeon == 4u) {
            assert(theron_v1_world_inventory_source_track19_item_name_raw(
                world, world->party.active_slot, inventory_slot,
                &status_item_name, &status_item_name_size) == 1);
            status_item_name_variant = world->track19_item_names.variant;
        }
        assert(theron_v1_boot_runtime_handle_m12_input_with_inventory_slot(
                   world, NULL, M12_MENU_INPUT_INVENTORY_TOGGLE, -1,
                   &input_receipt) == 1);
        assert(input_receipt.inventory_selected == 1);
        assert(input_receipt.inventory_slot == inventory_slot);
        {
            char expected_name[128] = {0};
            assert(input_receipt.source_item_name_utf8[0] != '\0');
            if (status_item_name_variant ==
                THERON_TRACK02_VARIANT_JP_BIN) {
                assert(firestaff_cp932_to_utf8(
                           (const char *)status_item_name,
                           status_item_name_size, expected_name,
                           sizeof(expected_name)) >= 0);
            } else {
                assert(status_item_name_size < sizeof(expected_name));
                memcpy(expected_name, status_item_name,
                       status_item_name_size);
            }
            assert(strcmp(input_receipt.source_item_name_utf8,
                          expected_name) == 0);
        }
        inventory_slot = input_receipt.inventory_slot;
        {
            Theron_V1_InventorySourceRecord *carried =
                &world->inventory_source[world->party.active_slot]
                                        [inventory_slot];
            uint8_t saved_origin_valid = carried->source_origin_valid;
            carried->source_origin_valid = 0u;
            assert(theron_v1_boot_runtime_handle_m12_input_with_inventory_slot(
                       world, NULL, M12_MENU_INPUT_INVENTORY_TOGGLE, -1,
                       &input_receipt) == 1);
            assert(input_receipt.inventory_selected == 1 &&
                   input_receipt.inventory_slot == inventory_slot);
            assert(input_receipt.source_item_name_utf8[0] == '\0');
            assert(strcmp(input_receipt.status, "SOURCE ITEM SELECTED") == 0);
            carried->source_origin_valid = saved_origin_valid;
            {
                uint8_t saved_property = carried->property[0];
                carried->property[0] ^= 0x01u;
                assert(theron_v1_boot_runtime_handle_m12_input_with_inventory_slot(
                           world, NULL, M12_MENU_INPUT_INVENTORY_TOGGLE, -1,
                           &input_receipt) == 1);
                assert(input_receipt.inventory_selected == 1 &&
                       input_receipt.inventory_slot == inventory_slot);
                assert(input_receipt.source_item_name_utf8[0] == '\0');
                assert(strcmp(input_receipt.status,
                              "SOURCE ITEM SELECTED") == 0);
                carried->property[0] = saved_property;
            }
        }
        {
            size_t save_size = theron_v1_world_serialize_size(world);
            uint8_t *save_bytes = malloc(save_size);
            Theron_V1_World *restored = malloc(sizeof(*restored));
            Theron_V1_BootRuntimeInputReceipt restored_receipt;
            assert(save_bytes != NULL && restored != NULL);
            /* Resume starts from the same authenticated, already loaded
             * Track 02 bank, then applies the saved mutable world. */
            memcpy(restored, world, sizeof(*restored));
            assert(theron_v1_world_serialize(world, save_bytes, save_size) ==
                   save_size);
            assert(theron_v1_world_deserialize(restored, save_bytes,
                                               save_size) == 0);
            assert(restored->inventory_source[restored->party.active_slot]
                       [inventory_slot].source_origin_valid);
            assert(restored->inventory_source[restored->party.active_slot]
                       [inventory_slot].source_dungeon == source_dungeon);
            assert(restored->inventory_source[restored->party.active_slot]
                       [inventory_slot].source_level == source_level);
            assert(restored->inventory_source[restored->party.active_slot]
                       [inventory_slot].source_x == source_x);
            assert(restored->inventory_source[restored->party.active_slot]
                       [inventory_slot].source_y == source_y);
            assert(restored->inventory_source[restored->party.active_slot]
                       [inventory_slot].source_raw_size == source_raw_size);
            assert(memcmp(
                       restored->inventory_source[restored->party.active_slot]
                           [inventory_slot].source_raw,
                       source_raw, source_raw_size) == 0);
            assert(restored->inventory_source[restored->party.active_slot]
                       [inventory_slot].property_valid);
            assert(memcmp(
                       restored->inventory_source[restored->party.active_slot]
                           [inventory_slot].property,
                       object->source_property,
                       sizeof(object->source_property)) == 0);
            assert(theron_v1_boot_runtime_handle_m12_input_with_inventory_slot(
                       restored, NULL, M12_MENU_INPUT_INVENTORY_TOGGLE, -1,
                       &restored_receipt) == 1);
            assert(restored_receipt.inventory_selected == 1 &&
                   restored_receipt.inventory_slot == inventory_slot);
            assert(theron_v1_boot_runtime_handle_m12_input_with_inventory_slot(
                       restored, NULL, M12_MENU_INPUT_DROP_ITEM,
                       restored_receipt.inventory_slot,
                       &restored_receipt) == 1);
            assert(restored_receipt.dropped == 1);
            free(restored);
            free(save_bytes);
        }
        assert(theron_v1_boot_runtime_handle_m12_input_with_inventory_slot(
                   world, NULL, M12_MENU_INPUT_DROP_ITEM, inventory_slot,
                   &input_receipt) == 1);
        assert(input_receipt.dropped == 1 &&
               input_receipt.inventory_slot == inventory_slot);
        assert(world->object_count == initial_objects);
        assert(object->source_ref == source_ref);
        assert(object->source_next_ref == source_next_ref);
        assert(object->source_index == source_index);
        assert(object->source_category == source_category);
        assert(object->source_position == source_position);
        assert(object->source_origin_valid);
        assert(object->source_dungeon == source_dungeon);
        assert(object->source_level == source_level);
        assert(object->source_x == source_x);
        assert(object->source_y == source_y);
        assert(((object->flags >> THERON_OBJ_F_SOURCE_POSITION_SHIFT) & 3u) ==
               source_position);
        assert(object->source_raw_size == source_raw_size);
        assert(memcmp(object->source_raw, source_raw, sizeof(source_raw)) == 0);

        /* The dropped occurrence must remain source-backed on the next real
         * input cycle; otherwise DROP merely created a host-side lookalike. */
        facing = -1;
        for (int dir = 0; dir < THERON_DIR_COUNT; ++dir) {
            int px = object->x - g_theron_dir_dx[dir];
            int py = object->y - g_theron_dir_dy[dir];
            const Theron_V1_Level *level =
                &world->levels[world->current_dungeon - 1][object->level];
            if (px >= 0 && py >= 0 && px < level->width &&
                py < level->height &&
                level->squares[py][px] != THERON_SQUARE_WALL) {
                theron_v1_party_place(world, px, py, dir);
                facing = dir;
                break;
            }
        }
        assert(facing >= 0);
        assert(theron_v1_boot_runtime_handle_m12_input_with_inventory_slot(
                   world, NULL, M12_MENU_INPUT_PICKUP_ITEM, -1,
                   &input_receipt) == 1);
        assert(input_receipt.picked_up == 1);
        inventory_slot = input_receipt.inventory_slot;
        assert(inventory_slot >= 0);
        assert(world->inventory_source[world->party.active_slot]
                   [inventory_slot].source_ref == source_ref);
        assert(world->inventory_source[world->party.active_slot]
                   [inventory_slot].source_position == source_position);
        assert(world->inventory_source[world->party.active_slot]
                   [inventory_slot].source_origin_valid);
        assert(world->inventory_source[world->party.active_slot]
                   [inventory_slot].source_dungeon == source_dungeon);
        assert(world->inventory_source[world->party.active_slot]
                   [inventory_slot].source_level == source_level);
        assert(world->inventory_source[world->party.active_slot]
                   [inventory_slot].source_x == source_x);
        assert(world->inventory_source[world->party.active_slot]
                   [inventory_slot].source_y == source_y);
        assert(theron_v1_boot_runtime_handle_m12_input_with_inventory_slot(
                   world, NULL, M12_MENU_INPUT_DROP_ITEM, inventory_slot,
                   &input_receipt) == 1);
        assert(input_receipt.dropped == 1);
        assert(world->object_count == initial_objects);
        assert(object->source_ref == source_ref);
        assert(object->source_position == source_position);
        assert(object->source_origin_valid);
        assert(object->source_dungeon == source_dungeon);
        assert(object->source_level == source_level);
        assert(object->source_x == source_x);
        assert(object->source_y == source_y);
        assert(object->source_raw_size == source_raw_size);
        assert(memcmp(object->source_raw, source_raw, sizeof(source_raw)) == 0);
        found = 1;
        break;
    }
    world->current_level = original_level;
    assert(found);
    return selected_nonfirst;
}

static void assert_real_misc_roundtrip(Theron_V1_World *world) {
    int found = 0;
    int original_level = world->current_level;

    /* Category 10 is the newly admitted neutral source-item carrier.  Walk
     * every loaded level because MISC occurrences are not guaranteed on the
     * initial map. */
    for (int i = 0; i < world->object_count; ++i) {
        Theron_V1_Object *object = &world->objects[i];
        int inventory_slot = -1;
        int before;
        if (object->source_category != THERON_CAT_MISC ||
            !object->source_ref || !object->source_property_valid ||
            object->type != THERON_OBJTYPE_SOURCE_ITEM ||
            theron_v1_object_at_in_dungeon(
                world, world->current_dungeon, object->level,
                object->x, object->y) != object) {
            continue;
        }
        world->current_level = object->level;
        before = world->object_count;
        assert(theron_v1_click_route(world, object->x, object->y,
                                     THERON_CMD_TAKE) == 0);
        for (int slot = 0; slot < THERON_INVENTORY_SLOTS; ++slot) {
            if (theron_v1_inventory_id_matches_source_type(
                    world->party.champions[world->party.active_slot]
                        .inventory[slot], object->source_item_type) &&
                world->inventory_source[world->party.active_slot][slot]
                    .valid) {
                inventory_slot = slot;
                break;
            }
        }
        assert(inventory_slot >= 0);
        assert(world->inventory_source[world->party.active_slot]
                   [inventory_slot].category == THERON_CAT_MISC);
        assert(theron_v1_drop_inventory_source_item(
                   world, world->party.active_slot, inventory_slot,
                   object->x, object->y) > 0);
        assert(world->object_count == before);
        assert(object->source_ref != 0u);
        assert(!(object->flags & THERON_OBJ_F_PICKED_UP));
        found = 1;
        break;
    }
    world->current_level = original_level;
    assert(found);
}

static void assert_real_chests_are_not_itemrecords(
    const Theron_V1_World *world, unsigned int expected_chests) {
    unsigned int chest_count = 0;

    for (int i = 0; i < world->object_count; ++i) {
        const Theron_V1_Object *object = &world->objects[i];
        if (object->source_category != THERON_CAT_CHEST) continue;
        ++chest_count;
        assert(object->type == THERON_OBJTYPE_CHEST);
        assert(object->source_property_valid == 0);
        assert(object->source_item_category == 0);
        assert(object->source_item_type == 0);
    }
    /* This is a real-data regression guard, not a synthetic chest fixture. */
    assert(chest_count == expected_chests);
}

static void assert_real_doors_preserve_record_without_runtime_aliases(
    const Theron_V1_World *world, unsigned int expected_doors) {
    unsigned int doors = 0u;
    unsigned int open_doors = 0u;
    unsigned int closed_doors = 0u;

    for (int i = 0; i < world->object_count; ++i) {
        const Theron_V1_Object *object = &world->objects[i];
        const Theron_V1_SourceObjectRecord *source = NULL;
        Theron_Door door;
        if (object->type != THERON_OBJTYPE_DOOR) continue;
        for (unsigned int j = 0; j < world->source_object_count; ++j) {
            const Theron_V1_SourceObjectRecord *candidate =
                &world->source_objects[j];
            if (candidate->category == THERON_CAT_DOOR &&
                candidate->dungeon_id == object->dungeon_id &&
                candidate->level == object->level &&
                candidate->x == object->x && candidate->y == object->y &&
                candidate->position ==
                    ((object->flags &
                      THERON_OBJ_F_SOURCE_POSITION_MASK) >>
                     THERON_OBJ_F_SOURCE_POSITION_SHIFT)) {
                source = candidate;
                break;
            }
        }
        assert(source != NULL);
        assert(source->raw_size == 4u);
        assert(object->source_origin_valid == 1u);
        assert(object->source_dungeon == source->dungeon_id);
        assert(object->source_level == source->level);
        assert(object->source_x == source->x);
        assert(object->source_y == source->y);
        assert(object->source_ref == source->source_ref);
        assert(object->source_next_ref == source->next_ref);
        assert(object->source_index == source->source_index);
        assert(object->source_category == THERON_CAT_DOOR);
        assert(object->source_position == source->position);
        assert(object->source_raw_size == source->raw_size);
        assert(memcmp(object->source_raw, source->raw, source->raw_size) == 0);
        assert(theron_v1_track02_door_decode(source->raw, &door) == 0);
        {
            uint8_t tile = world->levels[object->dungeon_id - 1][object->level]
                               .source_tiles[object->y][object->x];
            assert(object->state == ((tile & 0x04u)
                ? THERON_DOOR_STATE_CLOSED : THERON_DOOR_STATE_OPEN));
            if (tile & 0x04u) ++closed_doors;
            else ++open_doors;
        }
        assert((object->flags & (THERON_DOOR_F_LOCKED |
                                 THERON_DOOR_F_SECRET |
                                 THERON_DOOR_F_BROKEN |
                                 THERON_DOOR_F_AUTO_OPEN |
                                 THERON_DOOR_F_MANUAL)) == 0u);
        assert(((object->flags & THERON_OBJ_F_SOURCE_POSITION_MASK) >>
                THERON_OBJ_F_SOURCE_POSITION_SHIFT) == source->position);
        assert(!!(object->flags & THERON_OBJ_F_SOURCE_DOOR_IRON) ==
               !!door.type);
        assert(!!(object->flags & THERON_OBJ_F_SOURCE_DOOR_OPENS_UP) ==
               !!door.opens_up);
        assert(!!(object->flags & THERON_OBJ_F_SOURCE_DOOR_BUTTON) ==
               !!door.button);
        assert(!!(object->flags & THERON_OBJ_F_SOURCE_DOOR_DESTROYABLE) ==
               !!door.destroyable);
        assert(!!(object->flags & THERON_OBJ_F_SOURCE_DOOR_BASHABLE) ==
               !!door.bashable);
        assert(object->quantity == door.ornate);
        /* Category 0 does not create host geometry.  Its independently
         * decoded map byte must already identify the square as a door. */
        assert(world->levels[object->dungeon_id - 1][object->level]
                            .squares[object->y][object->x] ==
               THERON_SQUARE_DOOR);
        ++doors;
    }
    assert(doors == expected_doors);
    /* Ak-Tu-Ba contains both initially open and initially closed doors. */
    if (world->current_dungeon == 1) {
        assert(open_doors > 0u);
        assert(closed_doors > 0u);
    }
}

typedef struct {
    unsigned int count[4][4][2][2];
    unsigned int total;
} Theron_TeleporterMetadataCensus;

static void census_real_teleporter_metadata_object(
    const Theron_V1_Object *object,
    Theron_TeleporterMetadataCensus *census) {
    Theron_Teleporter source;
    assert(object != NULL && census != NULL);
    assert(object->type == THERON_OBJTYPE_TELEPORTER && object->state != 0u);
    assert(object->source_raw_size == 6u);
    assert(theron_v1_track02_teleporter_decode(
               object->source_raw, &source) == 0);
    assert(source.scope < 4u && source.rotation < 4u &&
           source.absolute < 2u && source.sound < 2u);
    ++census->count[source.scope][source.rotation]
                   [source.absolute][source.sound];
    ++census->total;
}

static void census_real_teleporter_metadata(
    const Theron_V1_World *world,
    Theron_TeleporterMetadataCensus *census) {
    assert(world != NULL && census != NULL);
    for (int i = 0; i < world->object_count; ++i) {
        const Theron_V1_Object *object = &world->objects[i];
        if (object->type != THERON_OBJTYPE_TELEPORTER ||
            object->state == 0u)
            continue;
        census_real_teleporter_metadata_object(object, census);
    }
}

static void print_real_teleporter_metadata_census(
    const char *region, const Theron_TeleporterMetadataCensus *census) {
    static const unsigned int expected[4][4][2][2] = {
        [0][0][0][0] = 61u,
        [0][1][0][0] = 5u,
        [0][1][1][0] = 1u,
        [0][2][0][0] = 21u,
        [0][2][0][1] = 1u,
        [0][3][0][0] = 2u,
        [1][0][0][0] = 9u,
        [1][0][1][0] = 2u,
        [1][1][0][0] = 1u,
        [1][3][1][0] = 2u,
        [2][0][0][1] = 25u,
        [2][0][1][1] = 1u,
        [2][1][1][1] = 1u,
        [2][3][1][1] = 2u,
        [3][0][0][1] = 5u,
        [3][0][1][1] = 3u,
        [3][1][0][0] = 4u,
        [3][1][1][0] = 7u,
        [3][1][1][1] = 4u,
        [3][2][0][0] = 1u,
        [3][2][0][1] = 1u,
        [3][2][1][0] = 2u,
        [3][2][1][1] = 1u,
        [3][3][0][0] = 3u,
        [3][3][1][1] = 5u
    };
    unsigned int expected_total = 0u;

    assert(region != NULL && census != NULL);
    for (unsigned int scope = 0u; scope < 4u; ++scope)
        for (unsigned int rotation = 0u; rotation < 4u; ++rotation)
            for (unsigned int absolute = 0u; absolute < 2u; ++absolute)
                for (unsigned int sound = 0u; sound < 2u; ++sound) {
                    expected_total +=
                        expected[scope][rotation][absolute][sound];
                    assert(census->count[scope][rotation][absolute][sound] ==
                           expected[scope][rotation][absolute][sound]);
                }
    assert(expected_total == 170u && census->total == expected_total);
    printf("  authentic %s active Track 02 teleporter metadata: %u ",
           region, census->total);
    for (unsigned int scope = 0u; scope < 4u; ++scope)
        for (unsigned int rotation = 0u; rotation < 4u; ++rotation)
            for (unsigned int absolute = 0u; absolute < 2u; ++absolute)
                for (unsigned int sound = 0u; sound < 2u; ++sound) {
                    unsigned int count =
                        census->count[scope][rotation][absolute][sound];
                    if (count == 0u) continue;
                    printf("[scope=%u rotation=%u absolute=%u sound=%u:%u] ",
                           scope, rotation, absolute, sound, count);
                }
    printf("\n");
}

static void print_real_firestaff_routed_teleporter_metadata_census(
    const char *region, const Theron_TeleporterMetadataCensus *census,
    unsigned int expected_routes) {
    static const unsigned int expected[4][4][2][2] = {
        [2][0][0][1] = 10u,
        [2][0][1][1] = 1u,
        [3][0][0][1] = 2u,
        [3][1][0][0] = 3u,
        [3][1][1][0] = 7u,
        [3][1][1][1] = 1u,
        [3][2][0][1] = 1u,
        [3][3][1][1] = 1u
    };
    unsigned int expected_total = 0u;

    assert(region != NULL && census != NULL);
    assert(census->total == expected_routes);
    for (unsigned int scope = 0u; scope < 4u; ++scope)
        for (unsigned int rotation = 0u; rotation < 4u; ++rotation)
            for (unsigned int absolute = 0u; absolute < 2u; ++absolute)
                for (unsigned int sound = 0u; sound < 2u; ++sound) {
                    expected_total +=
                        expected[scope][rotation][absolute][sound];
                    assert(census->count[scope][rotation][absolute][sound] ==
                           expected[scope][rotation][absolute][sound]);
                }
    assert(expected_total == expected_routes);
    printf("  authentic %s Firestaff-routed teleporter metadata: %u ",
           region, census->total);
    for (unsigned int scope = 0u; scope < 4u; ++scope)
        for (unsigned int rotation = 0u; rotation < 4u; ++rotation)
            for (unsigned int absolute = 0u; absolute < 2u; ++absolute)
                for (unsigned int sound = 0u; sound < 2u; ++sound) {
                    unsigned int count =
                        census->count[scope][rotation][absolute][sound];
                    if (count == 0u) continue;
                    printf("[scope=%u rotation=%u absolute=%u sound=%u:%u] ",
                           scope, rotation, absolute, sound, count);
                }
    printf("\n");
}

static unsigned int assert_real_teleporters_preserve_map_state(
    const Theron_V1_World *world, unsigned int expected_teleporters,
    unsigned int *active_to_inactive,
    Theron_TeleporterMetadataCensus *metadata_census) {
    unsigned int teleporters = 0u;
    unsigned int active = 0u;

    if (active_to_inactive) *active_to_inactive = 0u;
    census_real_teleporter_metadata(world, metadata_census);
    for (int i = 0; i < world->object_count; ++i) {
        const Theron_V1_Object *object = &world->objects[i];
        Theron_Teleporter source;
        uint8_t tile;
        if (object->type != THERON_OBJTYPE_TELEPORTER) continue;
        assert(object->source_raw_size == 6u);
        assert(theron_v1_track02_teleporter_decode(
                   object->source_raw, &source) == 0);
        assert(object->source_origin_valid == 1u);
        tile = world->levels[object->dungeon_id - 1][object->level]
                    .source_tiles[object->y][object->x];
        assert(theron_tile_type(tile) == THERON_TILE_TELEPORTER);
        assert(object->state == ((tile & 0x08u) ? 1u : 0u));
        assert(((object->flags &
                 THERON_OBJ_F_SOURCE_TELEPORTER_SCOPE_MASK) >>
                THERON_OBJ_F_SOURCE_TELEPORTER_SCOPE_SHIFT) == source.scope);
        assert(object->quantity == source.rotation);
        assert(((object->flags >> 8) & 1u) == source.absolute);
        assert(((object->flags >> 9) & 1u) == source.sound);
        assert(world->levels[object->dungeon_id - 1][object->level]
                            .squares[object->y][object->x] ==
               THERON_SQUARE_TELEPORTER);
        if (object->state != 0u) {
            int target_level = (object->linked_id >> 10) & 0x3f;
            int target_y = (object->linked_id >> 5) & 0x1f;
            int target_x = object->linked_id & 0x1f;
            ++active;
            for (int j = 0; j < world->object_count; ++j) {
                const Theron_V1_Object *target = &world->objects[j];
                if (target->type == THERON_OBJTYPE_TELEPORTER &&
                    target->dungeon_id == object->dungeon_id &&
                    target->level == target_level && target->x == target_x &&
                    target->y == target_y && target->state == 0u &&
                    active_to_inactive)
                    ++*active_to_inactive;
            }
        }
        ++teleporters;
    }
    assert(teleporters == expected_teleporters);
    return active;
}

static unsigned int assert_real_active_to_inactive_teleporter_links(
    Theron_V1_World *world, unsigned int *movement_verified) {
    unsigned int verified = 0u;

    if (movement_verified) *movement_verified = 0u;
    for (int i = 0; i < world->object_count; ++i) {
        const Theron_V1_Object *source = &world->objects[i];
        int target_level;
        int target_y;
        int target_x;
        if (source->type != THERON_OBJTYPE_TELEPORTER ||
            !(source->flags & THERON_OBJ_F_TRACK02_COORD_LINK) ||
            source->state == 0u)
            continue;
        target_level = (source->linked_id >> 10) & 0x3f;
        target_y = (source->linked_id >> 5) & 0x1f;
        target_x = source->linked_id & 0x1f;
        for (int j = 0; j < world->object_count; ++j) {
            const Theron_V1_Object *target = &world->objects[j];
            Theron_V1_World *candidate;
            if (target->type != THERON_OBJTYPE_TELEPORTER ||
                target->dungeon_id != source->dungeon_id ||
                target->level != target_level || target->x != target_x ||
                target->y != target_y || target->state != 0u)
                continue;
            candidate = (Theron_V1_World *)malloc(sizeof(*candidate));
            assert(candidate != NULL);
            memcpy(candidate, world, sizeof(*candidate));
            candidate->current_dungeon = source->dungeon_id;
            candidate->current_level = source->level;
            for (int direction = 0; direction < THERON_DIR_COUNT;
                 ++direction) {
                int approach_x = (int)source->x - g_theron_dir_dx[direction];
                int approach_y = (int)source->y - g_theron_dir_dy[direction];
                int preview;
                int moved;
                if (approach_x < 0 || approach_x >= THERON_MAX_MAP_SIZE ||
                    approach_y < 0 || approach_y >= THERON_MAX_MAP_SIZE ||
                    candidate->levels[source->dungeon_id - 1][source->level]
                            .squares[approach_y][approach_x] !=
                        THERON_SQUARE_FLOOR)
                    continue;
                candidate->party.leader_x = approach_x;
                candidate->party.leader_y = approach_y;
                candidate->party.leader_dir = (int8_t)direction;
                preview = theron_v1_get_move_result(candidate, direction);
                if (preview != THERON_MOVE_TELEPORT) continue;
                moved = theron_v1_move_party_original_command(
                    candidate, THERON_ORIGINAL_COMMAND_MOVE_FORWARD);
                if (moved != THERON_MOVE_TELEPORT ||
                    candidate->current_level != target_level ||
                    candidate->party.leader_x != target_x ||
                    candidate->party.leader_y != target_y) {
                    fprintf(stderr,
                            "Track 02 teleporter movement mismatch: d=%d "
                            "src=(%u,%u,L%d) dst=(%d,%d,L%d) "
                            "approach=(%d,%d) dir=%d preview=%d moved=%d "
                            "level=%d pose=(%d,%d) pending=%d\n",
                            source->dungeon_id, source->x, source->y,
                            source->level, target_x, target_y, target_level,
                            approach_x, approach_y, direction, preview, moved,
                            candidate->current_level,
                            candidate->party.leader_x,
                            candidate->party.leader_y,
                            candidate->transition_pending);
                }
                assert(moved == THERON_MOVE_TELEPORT);
                assert(candidate->current_level == target_level);
                assert(candidate->party.leader_x == target_x);
                assert(candidate->party.leader_y == target_y);
                if (movement_verified) ++*movement_verified;
                break;
            }
            free(candidate);
            ++verified;
            break;
        }
    }
    return verified;
}

/* Every admitted Track 02 coordinate link must land within a loaded map
 * square in its own authentic dungeon bank.  This checks source/map
 * coherence only; it deliberately does not decide whether a destination
 * teleporter should chain or settle. */
static unsigned int assert_real_active_teleporter_destinations_are_loaded(
    const Theron_V1_World *world) {
    unsigned int verified = 0u;

    for (int i = 0; i < world->object_count; ++i) {
        const Theron_V1_Object *source = &world->objects[i];
        int dungeon_slot;
        int target_level;
        int target_x;
        int target_y;
        const Theron_V1_Level *destination;

        if (source->type != THERON_OBJTYPE_TELEPORTER ||
            !(source->flags & THERON_OBJ_F_TRACK02_COORD_LINK) ||
            source->state == 0u)
            continue;

        dungeon_slot = source->dungeon_id - 1;
        target_x = source->linked_id & 0x1f;
        target_y = (source->linked_id >> 5) & 0x1f;
        target_level = (source->linked_id >> 10) & 0x3f;
        assert(dungeon_slot >= 0 && dungeon_slot < THERON_DUNGEON_COUNT);
        assert(target_level >= 0 &&
               target_level < THERON_MAX_LEVELS_PER_DUNGEON);
        assert(world->level_loaded[dungeon_slot][target_level]);
        destination = &world->levels[dungeon_slot][target_level];
        assert(target_x >= 0 && target_x < destination->width);
        assert(target_y >= 0 && target_y < destination->height);
        if (destination->squares[target_y][target_x] ==
            THERON_SQUARE_TELEPORTER) {
            const Theron_V1_Object *endpoint = NULL;
            for (int j = 0; j < world->object_count; ++j) {
                const Theron_V1_Object *candidate = &world->objects[j];
                if (candidate->type == THERON_OBJTYPE_TELEPORTER &&
                    candidate->dungeon_id == source->dungeon_id &&
                    candidate->level == target_level &&
                    candidate->x == target_x && candidate->y == target_y) {
                    endpoint = candidate;
                    break;
                }
            }
            assert(endpoint != NULL);
            assert(endpoint->flags & THERON_OBJ_F_TRACK02_COORD_LINK);
        }
        ++verified;
    }
    return verified;
}

static void assert_real_source_pit_gate(
    Theron_V1_World *world, const char *edition,
    unsigned int attribute_counts[16]) {
    int exercised_source_pit_move = 0;
    int exercised_bypassed_pit = 0;
    int exercised_runtime_overlay = 0;
    int saved_level = world->current_level;

    for (int level_index = 0;
         level_index < THERON_MAX_LEVELS_PER_DUNGEON; ++level_index) {
        Theron_V1_Level *level;
        if (!world->level_loaded[world->current_dungeon - 1][level_index])
            continue;
        level = &world->levels[world->current_dungeon - 1][level_index];
        int candidate_reported = 0;
        for (int y = 0; y < level->height; ++y) {
            for (int x = 0; x < level->width; ++x) {
                uint8_t source_tile = level->source_tiles[y][x];
                uint8_t attributes;
                if (theron_tile_type(source_tile) != THERON_TILE_PIT)
                    continue;
                attributes = (uint8_t)(source_tile & 0x0fu);
                ++attribute_counts[attributes];
                for (int dir = 0; dir < THERON_DIR_COUNT; ++dir) {
                    int px = x - g_theron_dir_dx[dir];
                    int py = y - g_theron_dir_dy[dir];
                    Theron_V1_Party saved_party;
                    int before_pending;
                    if (px < 0 || px >= level->width ||
                        py < 0 || py >= level->height ||
                        level->squares[py][px] != THERON_SQUARE_FLOOR)
                        continue;
                    saved_party = world->party;
                    before_pending = world->transition_pending;
                    world->current_level = level_index;
                    world->party.leader_x = px;
                    world->party.leader_y = py;
                    world->party.leader_dir = (int8_t)dir;
                    if (!(source_tile & 0x08u) || (source_tile & 0x01u)) {
                        assert(theron_v1_get_move_result(world, dir) ==
                               THERON_MOVE_OK);
                        if (!exercised_bypassed_pit) {
                            const Theron_V1_Creature *creature =
                                theron_v1_creature_at_in_dungeon(
                                    world, world->current_dungeon,
                                    level_index, x, y);
                            if (!creature || !(creature->flags & THERON_CF_ACTIVE)) {
                                Theron_V1_World *attempt = malloc(sizeof(*attempt));
                                assert(attempt != NULL);
                                memcpy(attempt, world, sizeof(*attempt));
                                assert(theron_v1_move_party(attempt, dir) ==
                                       THERON_MOVE_OK);
                                assert(attempt->party.leader_x == x &&
                                       attempt->party.leader_y == y);
                                assert(!attempt->transition_pending);
                                free(attempt);
                                exercised_bypassed_pit = 1;
                            }
                        }
                        world->party = saved_party;
                        world->transition_pending = before_pending;
                        break;
                    }
                    world->party.levitating = 0;
                    assert(theron_v1_get_move_result(world, dir) ==
                           THERON_MOVE_BLOCKED);
                    world->party.levitating = 1;
                    assert(theron_v1_get_move_result(world, dir) ==
                           THERON_MOVE_BLOCKED);
                    world->party.levitating = 0;
                    if (!exercised_runtime_overlay &&
                        world->source_square_state_count <
                            THERON_MAX_SOURCE_SQUARE_STATES) {
                        const Theron_V1_Creature *creature =
                            theron_v1_creature_at_in_dungeon(
                                world, world->current_dungeon, level_index, x, y);
                        if (!creature || !(creature->flags & THERON_CF_ACTIVE)) {
                            Theron_V1_World *attempt = malloc(sizeof(*attempt));
                            assert(attempt != NULL);
                            memcpy(attempt, world, sizeof(*attempt));
                            /* Model an actuator closing this authentic pit.
                             * The source byte itself remains unchanged. */
                            Theron_V1_SourceSquareState *state =
                                &attempt->source_square_states[
                                    attempt->source_square_state_count++];
                            state->dungeon_id = (int16_t)world->current_dungeon;
                            state->level = (int16_t)level_index;
                            state->x = (uint8_t)x;
                            state->y = (uint8_t)y;
                            state->tile = (uint8_t)(source_tile & ~0x08u);
                            assert(theron_v1_get_move_result(attempt, dir) ==
                                   THERON_MOVE_OK);
                            assert(theron_v1_move_party(attempt, dir) ==
                                   THERON_MOVE_OK);
                            assert(attempt->party.leader_x == x &&
                                   attempt->party.leader_y == y);
                            assert(attempt->levels[world->current_dungeon - 1]
                                                  [level_index].source_tiles[y][x]
                                   == source_tile);
                            free(attempt);
                            exercised_runtime_overlay = 1;
                        }
                    }
                    if (!exercised_source_pit_move) {
                        Theron_V1_Creature *creature =
                            theron_v1_creature_at_in_dungeon(
                                world, world->current_dungeon,
                                level_index, x, y);
                        if (creature && (creature->flags & THERON_CF_ACTIVE)) {
                            Theron_V1_Party before_move = world->party;
                            Theron_V1_Creature before_creature = *creature;
                            world->party = saved_party;
                            world->transition_pending = before_pending;
                            world->party.leader_x = px;
                            world->party.leader_y = py;
                            world->party.leader_dir = (int8_t)dir;
                            assert(theron_v1_move_party(world, dir) ==
                                   THERON_MOVE_BLOCKED);
                            assert(memcmp(&world->party, &before_move,
                                          sizeof(before_move)) == 0);
                            assert(memcmp(creature, &before_creature,
                                          sizeof(before_creature)) == 0);
                            assert(world->transition_pending == before_pending);
                            printf("  authentic source pit/co-located creature "
                                   "blocks movement without combat mutation\n");
                            exercised_source_pit_move = 1;
                            break;
                        }
                        if (!candidate_reported) {
                            printf("THERON_SOURCE_PIT_CANDIDATE edition=%s "
                                   "dungeon=%d level_slot=%d "
                                   "source_header_level_index=0x%04x "
                                   "pit=(%d,%d) raw_byte=0x%02x "
                                   "floor_approach=(%d,%d) direction=%d\n",
                                   edition, world->current_dungeon,
                                   level_index,
                                   (unsigned int)
                                       level->source_header_level_index,
                                   x, y, source_tile, px, py, dir);
                            candidate_reported = 1;
                        }
                        Theron_V1_Party before_move = world->party;
                        int rc = theron_v1_move_party(world, dir);
                        assert(rc == THERON_MOVE_BLOCKED);
                        assert(memcmp(&world->party, &before_move,
                                      sizeof(before_move)) == 0);
                        assert(world->party.leader_x == px);
                        assert(world->party.leader_y == py);
                        assert(world->transition_pending == before_pending);
                        world->party.levitating = 1;
                        before_move = world->party;
                        assert(theron_v1_move_party(world, dir) ==
                               THERON_MOVE_BLOCKED);
                        assert(memcmp(&world->party, &before_move,
                                      sizeof(before_move)) == 0);
                        assert(world->party.leader_x == px);
                        assert(world->party.leader_y == py);
                        assert(world->transition_pending == before_pending);
                        exercised_source_pit_move = 1;
                    }
                    world->party = saved_party;
                    world->transition_pending = before_pending;
                    break;
                }
            }
        }
    }
    assert(exercised_source_pit_move);
    world->current_level = saved_level;
}

static unsigned int assert_real_pit_target_events_coalesce(
    const uint8_t *ud, size_t ud_size,
    const uint8_t *track02, size_t track02_size,
    Theron_Track02Variant variant, const char *md5_hex)
{
    unsigned int verified = 0u;
    for (int dungeon = 1; dungeon <= THERON_DUNGEON_COUNT; ++dungeon) {
        Theron_V1_World *world =
            (Theron_V1_World *)malloc(sizeof(*world));
        Theron_DungeonLoadResult result;
        assert(world != NULL);
        theron_v1_world_init(world);
        world->current_dungeon = dungeon;
        assert(theron_v1_track02_load_full_dungeon_for_variant(
                   world, dungeon, ud, ud_size, variant, &result) == 0);
        bind_real_track02_party(world, track02, track02_size, md5_hex);
        for (unsigned int i = 0; i < world->source_object_count; ++i) {
            const Theron_V1_SourceObjectRecord *source =
                &world->source_objects[i];
            Theron_Actuator actuator;
            Theron_ActuatorPartyEvent party_event;
            int trigger_addition = -1;
            int trigger_party_square = -1;
            int trigger_direction = -1;
            if (source->category != THERON_CAT_ACTUATOR ||
                source->raw_size != 8u || source->dungeon_id != dungeon ||
                theron_v1_track02_actuator_decode(
                    source->raw, &actuator) != 0 || actuator.local_effect ||
                source->level < 0 ||
                source->level >= THERON_MAX_LEVELS_PER_DUNGEON ||
                !world->level_loaded[dungeon - 1][source->level])
                continue;
            const Theron_V1_Level *level =
                &world->levels[dungeon - 1][source->level];
            if (actuator.target_x >= level->width ||
                actuator.target_y >= level->height ||
                theron_tile_type(level->source_tiles[actuator.target_y]
                                                  [actuator.target_x]) !=
                    THERON_TILE_PIT)
                continue;
            for (int addition = 0; addition <= 1 && trigger_addition < 0;
                 ++addition) {
                for (int already = 0; already <= 1 &&
                     trigger_addition < 0; ++already) {
                    for (int direction = 0; direction < 4; ++direction) {
                        if (theron_v1_track02_actuator_evaluate_party_event(
                                &actuator, addition, already,
                                world->party.champion_count,
                                (unsigned int)direction, &party_event) == 0 &&
                            party_event.triggered) {
                            trigger_addition = addition;
                            trigger_party_square = already;
                            trigger_direction = direction;
                            break;
                        }
                    }
                }
            }
            if (trigger_addition < 0) continue;
            const uint8_t source_tile =
                level->source_tiles[actuator.target_y][actuator.target_x];
            for (unsigned int repeat = 0u; repeat < 128u; ++repeat) {
                assert(theron_v1_world_queue_track02_party_events(
                           world, source->level, source->x, source->y,
                           trigger_addition, trigger_party_square,
                           (unsigned int)trigger_direction) >= 0);
                unsigned int source_events = 0u;
                for (unsigned int event_index = 0u;
                     event_index < world->source_actuator_event_count;
                     ++event_index) {
                    const Theron_V1_SourceActuatorEvent *event =
                        &world->source_actuator_events[event_index];
                    source_events += event->dungeon_id == dungeon &&
                        event->level == source->level &&
                        event->source_ref == source->source_ref &&
                        event->source_index == source->source_index;
                }
                assert(source_events == 1u);
                assert(level->source_tiles[actuator.target_y]
                                          [actuator.target_x] == source_tile);
            }
            ++verified;
        }
        free(world);
    }
    return verified;
}

static void assert_real_door_source_gate_survives_save(
    Theron_V1_World *world) {
    const Theron_V1_Object *door = NULL;
    Theron_V1_World *restored;
    uint8_t *bytes;
    size_t size;

    for (int i = 0; i < world->object_count; ++i) {
        /* This test exercises the unresolved closed-door opening gate.
         * Some authentic doors start open, where opening is a no-op. */
        if (world->objects[i].type == THERON_OBJTYPE_DOOR &&
            world->objects[i].state == THERON_DOOR_STATE_CLOSED) {
            door = &world->objects[i];
            break;
        }
    }
    if (!door) return;
    size = theron_v1_world_serialize_size(world);
    bytes = (uint8_t *)malloc(size);
    restored = (Theron_V1_World *)malloc(sizeof(*restored));
    assert(size > 0u && bytes != NULL && restored != NULL);
    memcpy(restored, world, sizeof(*restored));
    assert(theron_v1_world_serialize(world, bytes, size) == size);
    assert(theron_v1_world_deserialize(restored, bytes, size) == 0);
    restored->current_dungeon = door->dungeon_id;
    restored->current_level = door->level;
    {
        Theron_V1_Object *restored_door = NULL;
        for (int i = 0; i < restored->object_count; ++i) {
            Theron_V1_Object *candidate = &restored->objects[i];
            if (candidate->type == THERON_OBJTYPE_DOOR &&
                candidate->source_ref == door->source_ref &&
                candidate->source_dungeon == door->source_dungeon &&
                candidate->source_level == door->source_level &&
                candidate->source_x == door->source_x &&
                candidate->source_y == door->source_y) {
                restored_door = candidate;
                break;
            }
        }
        assert(restored_door != NULL);
        assert(restored_door->source_origin_valid == 1u);
        assert(restored_door->source_ref == door->source_ref);
        assert(restored_door->source_raw_size == door->source_raw_size);
        assert(memcmp(restored_door->source_raw, door->source_raw,
                      door->source_raw_size) == 0);
        assert(restored->level_loaded[door->source_dungeon - 1u]
                                     [door->source_level]);
        assert(restored->levels[door->source_dungeon - 1u]
                               [door->source_level].source_header_verified);
        {
            int occurrence_found = 0;
            for (unsigned int i = 0; i < restored->source_object_count; ++i) {
                const Theron_V1_SourceObjectRecord *source =
                    &restored->source_objects[i];
                if (source->dungeon_id == restored_door->source_dungeon &&
                    source->level == restored_door->source_level &&
                    source->x == restored_door->source_x &&
                    source->y == restored_door->source_y &&
                    source->source_ref == restored_door->source_ref &&
                    source->next_ref == restored_door->source_next_ref &&
                    source->source_index == restored_door->source_index &&
                    source->category == restored_door->source_category &&
                    source->position == restored_door->source_position &&
                    source->raw_size == restored_door->source_raw_size &&
                    memcmp(source->raw, restored_door->source_raw,
                           source->raw_size) == 0) {
                    occurrence_found = 1;
                    break;
                }
            }
            assert(occurrence_found);
        }
        {
            Theron_V1_Object *selected = NULL;
            for (int i = 0; i < restored->object_count; ++i) {
                Theron_V1_Object *candidate = &restored->objects[i];
                if (candidate->dungeon_id == restored->current_dungeon &&
                    candidate->level == restored->current_level &&
                    candidate->x == door->x && candidate->y == door->y &&
                    candidate->type == THERON_OBJTYPE_DOOR) {
                    selected = candidate;
                    break;
                }
            }
            assert(selected != NULL);
            assert(selected->state == THERON_DOOR_STATE_CLOSED);
            assert(selected->source_origin_valid == 1u);
            assert(selected->source_category == THERON_CAT_DOOR);
            assert(selected->source_raw_size == 4u);
        }
        assert(theron_v1_door_open(restored, door->x, door->y) == -1);
        assert(restored_door->state == THERON_DOOR_STATE_CLOSED);
    }
    free(restored);
    free(bytes);
}

static void assert_real_teleporter_source_gate_survives_save(
    Theron_V1_World *world) {
    const Theron_V1_Object *teleporter = NULL;
    Theron_V1_World *restored;
    uint8_t *bytes;
    size_t size;
    int target_level;
    int target_x;
    int target_y;

    for (int i = 0; i < world->object_count; ++i) {
        const Theron_V1_Object *candidate = &world->objects[i];
        if (candidate->type == THERON_OBJTYPE_TELEPORTER &&
            candidate->state != 0u &&
            (candidate->flags & THERON_OBJ_F_TRACK02_COORD_LINK)) {
            teleporter = candidate;
            break;
        }
    }
    if (!teleporter) return;
    target_level = (teleporter->linked_id >> 10) & 0x3f;
    target_y = (teleporter->linked_id >> 5) & 0x1f;
    target_x = teleporter->linked_id & 0x1f;
    size = theron_v1_world_serialize_size(world);
    bytes = (uint8_t *)malloc(size);
    restored = (Theron_V1_World *)malloc(sizeof(*restored));
    assert(size > 0u && bytes != NULL && restored != NULL);
    memcpy(restored, world, sizeof(*restored));
    assert(theron_v1_world_serialize(world, bytes, size) == size);
    assert(theron_v1_world_deserialize(restored, bytes, size) == 0);
    {
        Theron_V1_Object *restored_teleporter = NULL;
        for (int i = 0; i < restored->object_count; ++i) {
            Theron_V1_Object *candidate = &restored->objects[i];
            if (candidate->type == THERON_OBJTYPE_TELEPORTER &&
                candidate->source_ref == teleporter->source_ref &&
                candidate->source_dungeon == teleporter->source_dungeon &&
                candidate->source_level == teleporter->source_level &&
                candidate->source_x == teleporter->source_x &&
                candidate->source_y == teleporter->source_y) {
                restored_teleporter = candidate;
                break;
            }
        }
        assert(restored_teleporter != NULL);
        assert(restored_teleporter->state == 1u);
        assert(restored_teleporter->linked_id == teleporter->linked_id);
        assert(restored_teleporter->source_raw_size == 6u);
        assert(memcmp(restored_teleporter->source_raw,
                      teleporter->source_raw, 6u) == 0);
        assert((restored_teleporter->flags &
                THERON_OBJ_F_SOURCE_TELEPORTER_SCOPE_MASK) ==
               (teleporter->flags &
                THERON_OBJ_F_SOURCE_TELEPORTER_SCOPE_MASK));
        assert(restored->levels[teleporter->source_dungeon - 1u]
                               [teleporter->source_level]
                                   .source_tiles[teleporter->source_y]
                                                [teleporter->source_x] & 0x08u);
        restored->current_dungeon = teleporter->dungeon_id;
        restored->current_level = teleporter->level;
        restored->transition_pending = 0;
        assert(theron_v1_teleporter_resolve(
                   restored, teleporter->x, teleporter->y) == 0);
        assert(restored->transition_pending == 1);
        assert(restored->transition_target_level == target_level);
        assert(restored->transition_spawn_x == target_x);
        assert(restored->transition_spawn_y == target_y);
    }
    free(restored);
    free(bytes);
}

static void assert_real_control_records_have_no_fixture_mutation_aliases(
    const Theron_V1_World *world, unsigned int expected_teleporters,
    unsigned int expected_actuators) {
    unsigned int teleporters = 0u;
    unsigned int actuators = 0u;
    const uint32_t mutation_mask =
        THERON_OBJ_F_PICKED_UP | THERON_OBJ_F_OPENED |
        THERON_OBJ_F_ACTIVATED | THERON_OBJ_F_DESTROYED |
        THERON_OBJ_F_LOCKED | THERON_OBJ_F_USED;

    for (int i = 0; i < world->object_count; ++i) {
        const Theron_V1_Object *object = &world->objects[i];
        const Theron_V1_SourceObjectRecord *source = NULL;
        if (object->type != THERON_OBJTYPE_TELEPORTER &&
            object->type != THERON_OBJTYPE_SOURCE_ACTUATOR) continue;
        for (unsigned int j = 0; j < world->source_object_count; ++j) {
            const Theron_V1_SourceObjectRecord *candidate =
                &world->source_objects[j];
            if (candidate->dungeon_id == object->dungeon_id &&
                candidate->level == object->level &&
                candidate->x == object->x && candidate->y == object->y &&
                candidate->source_ref == object->source_ref &&
                candidate->source_index == object->source_index) {
                source = candidate;
                break;
            }
        }
        assert(source != NULL);
        assert(object->source_origin_valid == 1u);
        assert(object->source_dungeon == source->dungeon_id);
        assert(object->source_level == source->level);
        assert(object->source_x == source->x);
        assert(object->source_y == source->y);
        assert(object->source_next_ref == source->next_ref);
        assert(object->source_category == source->category);
        assert(object->source_position == source->position);
        assert(object->source_raw_size == source->raw_size);
        assert(memcmp(object->source_raw, source->raw, source->raw_size) == 0);
        assert((object->flags & mutation_mask) == 0u);
        assert(((object->flags & THERON_OBJ_F_SOURCE_POSITION_MASK) >>
                THERON_OBJ_F_SOURCE_POSITION_SHIFT) <= 3u);
        if (object->type == THERON_OBJTYPE_TELEPORTER) {
            assert(object->flags & THERON_OBJ_F_TRACK02_COORD_LINK);
            ++teleporters;
        } else {
            ++actuators;
        }
    }
    assert(teleporters == expected_teleporters);
    assert(actuators == expected_actuators);
}

static void census_real_actuator_types(
    const Theron_V1_World *world, unsigned int floor_types[128],
    unsigned int wall_types[128], unsigned int effects[8],
    unsigned int *local_effects, unsigned int *reverted, unsigned int *once,
    unsigned int *high_values, unsigned int *max_value,
    unsigned int party_tiles[8], unsigned int party_positions[4],
    unsigned int party_effects[8], unsigned int *party_once,
    unsigned int *party_local_effects, unsigned int *party_reverted,
    unsigned int *party_with_teleporter,
    unsigned int *party_with_open_teleporter,
    unsigned int *party_reverted_set_shared_entry,
    unsigned int *party_reverted_set_other) {
    static const uint8_t shared_entry_raw[8] = {
        0xfe, 0xff, 0x03, 0x00, 0xa4, 0x07, 0x80, 0x18
    };
    static const uint8_t formicia_reverted_set_raw[8] = {
        0xfe, 0xff, 0x03, 0x01, 0x60, 0x02, 0xa0, 0x21
    };
    for (unsigned int i = 0; i < world->source_object_count; ++i) {
        const Theron_V1_SourceObjectRecord *source = &world->source_objects[i];
        Theron_Actuator actuator;
        const Theron_V1_Level *level;
        uint8_t tile_type;
        if (source->category != THERON_CAT_ACTUATOR) continue;
        assert(source->raw_size == 8u);
        assert(theron_v1_track02_actuator_decode(source->raw, &actuator) == 0);
        level = &world->levels[source->dungeon_id - 1][source->level];
        tile_type = (uint8_t)(level->source_tiles[source->y][source->x] & 0xe0u);
        if (tile_type == THERON_TILE_WALL)
            ++wall_types[actuator.type];
        else
            ++floor_types[actuator.type];
        ++effects[actuator.effect];
        *local_effects += actuator.local_effect != 0u;
        *reverted += actuator.revert_effect != 0u;
        *once += actuator.once != 0u;
        *high_values += actuator.value > 0xffu;
        if (actuator.value > *max_value) *max_value = actuator.value;
        if (tile_type != THERON_TILE_WALL &&
            actuator.type == TQ_ACT_FLOOR_PARTY) {
            ++party_tiles[tile_type >> 5];
            ++party_positions[source->position];
            ++party_effects[actuator.effect];
            *party_once += actuator.once != 0u;
            *party_local_effects += actuator.local_effect != 0u;
            *party_reverted += actuator.revert_effect != 0u;
            if (actuator.effect == 0u && actuator.revert_effect != 0u) {
                if (source->level == 0 && source->x == 2 && source->y == 1 &&
                    level->source_tiles[source->y][source->x] == 0xb4u &&
                    memcmp(source->raw, shared_entry_raw,
                           sizeof(shared_entry_raw)) == 0)
                    ++*party_reverted_set_shared_entry;
                else {
                    assert(source->dungeon_id == 3);
                    assert(source->level == 3 && source->x == 11 &&
                           source->y == 8);
                    assert(level->source_tiles[source->y][source->x] == 0x30u);
                    assert(memcmp(source->raw, formicia_reverted_set_raw,
                                  sizeof(formicia_reverted_set_raw)) == 0);
                    assert(actuator.once == 0u && actuator.local_effect == 0u);
                    assert(actuator.value == 2u);
                    assert(actuator.target_x == 6u && actuator.target_y == 4u &&
                           actuator.target_facing == 2u);
                    ++*party_reverted_set_other;
                }
            }
            for (unsigned int j = 0; j < world->source_object_count; ++j) {
                const Theron_V1_SourceObjectRecord *candidate =
                    &world->source_objects[j];
                if (candidate->category == THERON_CAT_TELEPORTER &&
                    candidate->dungeon_id == source->dungeon_id &&
                    candidate->level == source->level &&
                    candidate->x == source->x && candidate->y == source->y) {
                    ++*party_with_teleporter;
                    *party_with_open_teleporter +=
                        (level->source_tiles[source->y][source->x] & 0x08u) != 0u;
                    break;
                }
            }
        }
    }
}

static void print_real_actuator_census(
    const char *region, const unsigned int floor_types[128],
    const unsigned int wall_types[128], const unsigned int effects[8],
    unsigned int local_effects, unsigned int reverted, unsigned int once,
    unsigned int high_values, unsigned int max_value) {
    unsigned int type_total = 0u;
    unsigned int effect_total = 0u;
    printf("  %s source actuators:", region);
    for (unsigned int i = 0; i < 128u; ++i) {
        type_total += floor_types[i] + wall_types[i];
        if (floor_types[i]) printf(" floor%u=%u", i, floor_types[i]);
        if (wall_types[i]) printf(" wall%u=%u", i, wall_types[i]);
    }
    printf("; effects:");
    for (unsigned int i = 0; i < 8u; ++i) {
        effect_total += effects[i];
        if (effects[i]) printf(" %u=%u", i, effects[i]);
    }
    printf("; once=%u local-effect=%u reverted=%u value>255=%u max-value=%u\n",
           once, local_effects, reverted, high_values, max_value);
    /* Both authenticated retail regions currently carry this exact corpus.
     * Keep the dominant party-square and generator families explicit so a
     * decoder regression cannot silently turn real records into another
     * host actuator kind. */
    assert(type_total == 1109u);
    assert(effect_total == type_total);
    assert(effects[0] == 632u && effects[1] == 158u &&
           effects[2] == 103u && effects[3] == 216u);
    assert(effects[4] == 0u && effects[5] == 0u && effects[6] == 0u &&
           effects[7] == 0u);
    assert(floor_types[TQ_ACT_FLOOR_PARTY] == 393u);
    assert(floor_types[TQ_ACT_FLOOR_MONSTER_GEN] == 46u);
    assert(once == 286u);
    assert(local_effects == 116u);
    assert(reverted == 70u);
    assert(high_values == 0u);
    assert(max_value == 255u);
}

static void print_real_party_actuator_context(
    const char *region, const unsigned int tiles[8],
    const unsigned int positions[4], const unsigned int effects[8],
    unsigned int once, unsigned int local_effects, unsigned int reverted,
    unsigned int with_teleporter, unsigned int with_open_teleporter,
    unsigned int reverted_set_shared_entry, unsigned int reverted_set_other) {
    printf("  %s floor-party actuator context: tiles", region);
    for (unsigned int i = 0; i < 8u; ++i)
        if (tiles[i]) printf(" %u=%u", i, tiles[i]);
    printf("; positions");
    for (unsigned int i = 0; i < 4u; ++i)
        if (positions[i]) printf(" %u=%u", i, positions[i]);
    printf("; effects");
    for (unsigned int i = 0; i < 8u; ++i)
        if (effects[i]) printf(" %u=%u", i, effects[i]);
    printf("; once=%u local-effect=%u reverted=%u teleporter=%u "
           "open-teleporter=%u reverted-set-entry=%u reverted-set-other=%u\n",
           once, local_effects, reverted, with_teleporter,
           with_open_teleporter, reverted_set_shared_entry,
           reverted_set_other);
    /* Exact US/JP retail corpus.  Floor-party records occur on several map
     * families, including both closed and open teleporters; no one tile kind
     * or OPEN bit may therefore be promoted into the missing event gate. */
    assert(tiles[1] == 210u);
    assert(tiles[2] == 92u);
    assert(tiles[3] == 8u);
    assert(tiles[5] == 83u);
    assert(tiles[0] + tiles[1] + tiles[2] + tiles[3] + tiles[4] +
               tiles[5] + tiles[6] + tiles[7] == 393u);
    assert(positions[0] == 393u && positions[1] == 0u &&
           positions[2] == 0u && positions[3] == 0u);
    assert(effects[0] == 190u && effects[1] == 66u &&
           effects[2] == 40u && effects[3] == 97u &&
           effects[4] == 0u && effects[5] == 0u &&
           effects[6] == 0u && effects[7] == 0u);
    assert(once == 91u);
    assert(local_effects == 12u);
    assert(reverted == 19u);
    assert(with_teleporter == 83u);
    assert(with_open_teleporter == 7u);
    assert(reverted_set_shared_entry == 7u);
    assert(reverted_set_other == 1u);
}

static void census_real_actuator_dispatch_context(
    const Theron_V1_World *world, unsigned int local_multiples[4096],
    unsigned int remote_target_tiles[9],
    unsigned int target_categories[8][16],
    unsigned int targets_without_things[8],
    unsigned int target_actuator_types[8][128]) {
    for (unsigned int i = 0; i < world->source_object_count; ++i) {
        const Theron_V1_SourceObjectRecord *source = &world->source_objects[i];
        Theron_Actuator actuator;
        const Theron_V1_Level *level;
        if (source->category != THERON_CAT_ACTUATOR || source->raw_size != 8u)
            continue;
        assert(theron_v1_track02_actuator_decode(source->raw, &actuator) == 0);
        if (actuator.type != TQ_ACT_FLOOR_PARTY) continue;
        level = &world->levels[source->dungeon_id - 1][source->level];
        if ((level->source_tiles[source->y][source->x] & 0xe0u) ==
                THERON_TILE_WALL)
            continue;
        if (actuator.local_effect) {
            ++local_multiples[actuator.local_multiple];
            continue;
        }
        if (actuator.target_x >= level->width ||
            actuator.target_y >= level->height) {
            static const uint8_t thieves_outside_raw[8] = {
                0xfe, 0xff, 0x03, 0x00, 0x78, 0x15, 0x40, 0x50
            };
            ++remote_target_tiles[8];
            assert(source->dungeon_id == 6 && source->level == 0 &&
                   source->x == 5 && source->y == 5 &&
                   actuator.target_x == 1u && actuator.target_y == 10u &&
                   memcmp(source->raw, thieves_outside_raw,
                          sizeof(thieves_outside_raw)) == 0);
        } else {
            const unsigned int family =
                level->source_tiles[actuator.target_y][actuator.target_x] >> 5;
            int found = 0;
            ++remote_target_tiles[family];
            for (unsigned int j = 0; j < world->source_object_count; ++j) {
                const Theron_V1_SourceObjectRecord *target =
                    &world->source_objects[j];
                if (target->dungeon_id == source->dungeon_id &&
                    target->level == source->level &&
                    target->x == actuator.target_x &&
                    target->y == actuator.target_y &&
                    target->category < 16u) {
                    ++target_categories[family][target->category];
                    if (target->category == THERON_CAT_ACTUATOR &&
                        target->raw_size == 8u) {
                        Theron_Actuator target_actuator;
                        assert(theron_v1_track02_actuator_decode(
                                   target->raw, &target_actuator) == 0);
                        assert(target_actuator.type < 128u);
                        if (family == THERON_TILE_OPEN &&
                            target_actuator.type == TQ_ACT_FLOOR_MONSTER_GEN) {
                            Theron_ActuatorGeneratorPlan generator_plan;
                            static const uint8_t drator_raw[8] = {
                                0xfe, 0xff, 0x06, 0x06,
                                0x80, 0x08, 0x20, 0x40
                            };
                            static const uint8_t formicia_raw[8] = {
                                0xfe, 0xff, 0x06, 0x08,
                                0x00, 0x0e, 0x10, 0x20
                            };
                            static const uint8_t thieves_raw[8] = {
                                0xfe, 0xff, 0x06, 0x01,
                                0x80, 0x08, 0x10, 0x40
                            };
                            static const uint8_t demon_raw[8] = {
                                0xfe, 0xff, 0x06, 0x0b,
                                0x80, 0x08, 0x10, 0xf0
                            };
                            assert(theron_v1_track02_actuator_generator_plan(
                                       &target_actuator, &generator_plan));
                            if (source->dungeon_id == 2) {
                                static const uint8_t drator_event_raw[4][8] = {
                                    {0x33,0x0c,0x03,0x00,0xc4,0x10,0x00,0x19},
                                    {0xfe,0xff,0x03,0x00,0x98,0x00,0x00,0x19},
                                    {0xfe,0xff,0x03,0x00,0x80,0x00,0x10,0x19},
                                    {0xfe,0xff,0x03,0x00,0xd8,0x00,0x00,0x19}
                                };
                                const unsigned int event_slot =
                                    source->source_ref == 0x0c81u ? 0u :
                                    source->source_ref == 0x0c94u ? 1u :
                                    source->source_ref == 0x0cacu ? 2u : 3u;
                                static const uint8_t event_xy[4][2] = {
                                    {2,3}, {11,7}, {12,2}, {12,3}
                                };
                                assert(source->level == 2 &&
                                       target->source_ref == 0x0c38u &&
                                       target->x == 4 && target->y == 3 &&
                                       (source->source_ref == 0x0c81u ||
                                        source->source_ref == 0x0c94u ||
                                        source->source_ref == 0x0cacu ||
                                       source->source_ref == 0x0c9eu) &&
                                       source->x == event_xy[event_slot][0] &&
                                       source->y == event_xy[event_slot][1] &&
                                       memcmp(source->raw,
                                              drator_event_raw[event_slot],
                                              sizeof(drator_event_raw[event_slot])) == 0 &&
                                       memcmp(target->raw, drator_raw,
                                              sizeof(drator_raw)) == 0 &&
                                       target_actuator.value == 12u &&
                                       target_actuator.generator_generation == 1u &&
                                       target_actuator.generator_toughness == 32u &&
                                       target_actuator.generator_pause == 64u &&
                                       generator_plan.creature_type_value == 12u &&
                                       !generator_plan.count_is_random &&
                                       generator_plan.fixed_count_minus_one == 0u);
                            } else if (source->dungeon_id == 3) {
                                static const uint8_t formicia_event_raw[8] = {
                                    0xfe,0xff,0x03,0x00,0x80,0x00,0xc0,0x11
                                };
                                assert(source->level == 1 &&
                                       source->source_ref == 0x0c6bu &&
                                       source->x == 8 && source->y == 6 &&
                                       memcmp(source->raw, formicia_event_raw,
                                              sizeof(formicia_event_raw)) == 0 &&
                                       target->source_ref == 0x0c57u &&
                                       target->x == 7 && target->y == 2 &&
                                       memcmp(target->raw, formicia_raw,
                                              sizeof(formicia_raw)) == 0 &&
                                       target_actuator.value == 16u &&
                                       target_actuator.generator_generation == 12u &&
                                       target_actuator.generator_toughness == 16u &&
                                       target_actuator.generator_pause == 32u &&
                                       generator_plan.creature_type_value == 16u &&
                                       generator_plan.count_is_random &&
                                       generator_plan.random_count_bound == 4u);
                            } else if (source->dungeon_id == 6) {
                                static const uint8_t thieves_event_raw[8] = {
                                    0xfe,0xff,0x03,0x00,0x04,0x00,0x40,0x1c
                                };
                                assert(source->level == 2 &&
                                       source->source_ref == 0x0c7fu &&
                                       source->x == 18 && source->y == 16 &&
                                       memcmp(source->raw, thieves_event_raw,
                                              sizeof(thieves_event_raw)) == 0 &&
                                       target->source_ref == 0x0c70u &&
                                       target->x == 17 && target->y == 3 &&
                                       memcmp(target->raw, thieves_raw,
                                              sizeof(thieves_raw)) == 0 &&
                                       target_actuator.value == 2u &&
                                       target_actuator.generator_generation == 1u &&
                                       target_actuator.generator_toughness == 16u &&
                                       target_actuator.generator_pause == 64u &&
                                       generator_plan.creature_type_value == 2u &&
                                       !generator_plan.count_is_random &&
                                       generator_plan.fixed_count_minus_one == 0u);
                            } else {
                                static const uint8_t demon_event_raw[8] = {
                                    0xfe,0xff,0x03,0x00,0x50,0x20,0x80,0x2c
                                };
                                assert(source->dungeon_id == 7 &&
                                       source->level == 2 &&
                                       source->source_ref == 0x0c58u &&
                                       source->x == 16 && source->y == 9 &&
                                       memcmp(source->raw, demon_event_raw,
                                              sizeof(demon_event_raw)) == 0 &&
                                       target->source_ref == 0x0c64u &&
                                       target->x == 18 && target->y == 5 &&
                                       memcmp(target->raw, demon_raw,
                                              sizeof(demon_raw)) == 0 &&
                                       target_actuator.value == 22u &&
                                       target_actuator.generator_generation == 1u &&
                                       target_actuator.generator_toughness == 16u &&
                                       target_actuator.generator_pause == 240u &&
                                       generator_plan.creature_type_value == 22u &&
                                       !generator_plan.count_is_random &&
                                       generator_plan.fixed_count_minus_one == 0u);
                            }
                        }
                        ++target_actuator_types[family]
                                               [target_actuator.type];
                    }
                    found = 1;
                }
            }
            if (!found) ++targets_without_things[family];
        }
    }
}

static void print_real_actuator_dispatch_context(
    const char *region, const unsigned int local_multiples[4096],
    const unsigned int remote_target_tiles[9],
    const unsigned int target_categories[8][16],
    const unsigned int targets_without_things[8],
    const unsigned int target_actuator_types[8][128]) {
    printf("  %s actuator dispatch context: local", region);
    for (unsigned int i = 0; i < 4096u; ++i)
        if (local_multiples[i]) printf(" %u=%u", i, local_multiples[i]);
    printf("; remote-target-tiles");
    for (unsigned int i = 0; i < 8u; ++i)
        if (remote_target_tiles[i])
            printf(" %u=%u", i, remote_target_tiles[i]);
    if (remote_target_tiles[8]) printf(" outside=%u", remote_target_tiles[8]);
    printf("\n");
    printf("  %s actuator target C03 types:", region);
    for (unsigned int family = 0; family < 8u; ++family) {
        printf(" family%u[", family);
        for (unsigned int type = 0; type < 128u; ++type)
            if (target_actuator_types[family][type])
                printf(" t%u=%u", type,
                       target_actuator_types[family][type]);
        printf(" ]");
    }
    printf("\n");
    printf("  %s actuator target thing context:", region);
    for (unsigned int family = 0; family < 8u; ++family) {
        printf(" family%u[empty=%u", family, targets_without_things[family]);
        for (unsigned int category = 0; category < 16u; ++category)
            if (target_categories[family][category])
                printf(" c%u=%u", category,
                       target_categories[family][category]);
        printf("]");
    }
    printf("\n");
    {
        static const unsigned int expected_types[8][128] = {
            { [0] = 4u, [1] = 4u, [2] = 4u, [3] = 4u, [4] = 3u,
              [5] = 16u, [15] = 1u },
            { [1] = 1u, [2] = 1u, [3] = 8u, [6] = 7u, [7] = 4u },
            { [3] = 10u },
            { [3] = 2u },
            { 0u },
            { [1] = 2u, [3] = 4u },
            { 0u },
            { 0u }
        };
        assert(memcmp(target_actuator_types, expected_types,
                      sizeof(expected_types)) == 0);
    }
    {
        static const unsigned int expected_categories[8][16] = {
            { [3] = 36u, [5] = 1u, [6] = 1u, [8] = 1u, [10] = 1u },
            { [2] = 1u, [3] = 21u, [4] = 7u, [5] = 1u, [10] = 4u },
            { [3] = 10u },
            { [3] = 2u },
            { [0] = 9u },
            { [1] = 18u, [3] = 6u },
            { 0u },
            { 0u }
        };
        static const unsigned int expected_empty_us[8] = {
            186u, 86u, 13u, 5u, 2u, 0u, 5u, 6u
        };
        static const unsigned int expected_empty_jp[8] = {
            185u, 86u, 13u, 5u, 2u, 2u, 6u, 4u
        };
        const unsigned int *expected_empty =
            strcmp(region, "US") == 0 ? expected_empty_us : expected_empty_jp;
        assert(memcmp(target_categories, expected_categories,
                      sizeof(expected_categories)) == 0);
        assert(memcmp(targets_without_things, expected_empty,
                      sizeof(expected_empty_us)) == 0);
    }
    unsigned int local_total = 0u;
    unsigned int remote_total = 0u;
    for (unsigned int i = 0; i < 4096u; ++i) {
        local_total += local_multiples[i];
        if (i != 176u) assert(local_multiples[i] == 0u);
    }
    for (unsigned int i = 0; i < 9u; ++i)
        remote_total += remote_target_tiles[i];
    assert(local_multiples[176] == 12u && local_total == 12u);
    assert(remote_total == 381u && remote_target_tiles[8] == 1u);
    assert(remote_target_tiles[1] == 114u &&
           remote_target_tiles[2] == 18u &&
           remote_target_tiles[3] == 7u &&
           remote_target_tiles[4] == 11u);
    if (strcmp(region, "US") == 0) {
        assert(remote_target_tiles[0] == 201u &&
               remote_target_tiles[5] == 18u &&
               remote_target_tiles[6] == 5u &&
               remote_target_tiles[7] == 6u);
    } else {
        assert(remote_target_tiles[0] == 200u &&
               remote_target_tiles[5] == 20u &&
               remote_target_tiles[6] == 6u &&
               remote_target_tiles[7] == 4u);
    }
}

static void census_real_control_square_first_object_aliases(
    const Theron_V1_World *world, unsigned int *out_door_aliases,
    unsigned int *out_teleporter_aliases) {
    unsigned int door_aliases = 0u;
    unsigned int teleporter_aliases = 0u;

    for (int i = 0; i < world->object_count; ++i) {
        const Theron_V1_Object *control = &world->objects[i];
        const Theron_V1_Object *first;
        if (control->type != THERON_OBJTYPE_DOOR &&
            control->type != THERON_OBJTYPE_TELEPORTER) continue;
        first = theron_v1_object_at_in_dungeon(
            (Theron_V1_World *)world, control->dungeon_id, control->level,
            control->x, control->y);
        assert(first != NULL);
        if (first->type != control->type) {
            if (control->type == THERON_OBJTYPE_DOOR) ++door_aliases;
            else ++teleporter_aliases;
        }
    }
    *out_door_aliases += door_aliases;
    *out_teleporter_aliases += teleporter_aliases;
}

static unsigned int census_real_carryable_not_first(
    const Theron_V1_World *world) {
    unsigned int count = 0u;
    for (int i = 0; i < world->object_count; ++i) {
        const Theron_V1_Object *object = &world->objects[i];
        const Theron_V1_Object *first;
        if (object->source_category != THERON_CAT_WEAPON &&
            object->source_category != THERON_CAT_CLOTHING &&
            object->source_category != THERON_CAT_SCROLL &&
            object->source_category != THERON_CAT_POTION &&
            object->source_category != THERON_CAT_MISC) continue;
        first = theron_v1_object_at_in_dungeon(
            (Theron_V1_World *)world, object->dungeon_id, object->level,
            object->x, object->y);
        if (first != object) ++count;
    }
    return count;
}

#define THERON_AUTHENTIC_STAIR_PARTY_ACTUATOR_COUNT 8u
#define THERON_STAIR_PARTY_TARGET_SOURCE_MAX 4u

typedef struct {
    uint16_t source_ref;
    uint16_t next_ref;
    uint16_t source_index;
    uint8_t category;
    uint8_t position;
    uint8_t raw_size;
    uint8_t raw[16];
} Theron_StairPartyTargetSource;

typedef struct {
    uint8_t dungeon;
    uint8_t level;
    uint8_t x;
    uint8_t y;
    uint8_t stair_tile;
    uint8_t position;
    uint16_t source_ref;
    uint16_t next_ref;
    uint16_t source_index;
    uint8_t actuator_type;
    uint8_t effect;
    uint8_t revert_effect;
    uint8_t delay;
    uint8_t once;
    uint8_t local_effect;
    uint8_t sound;
    uint8_t graphism;
    uint16_t value;
    uint8_t target_x;
    uint8_t target_y;
    uint8_t target_facing;
    uint8_t target_in_bounds;
    uint8_t target_tile;
    uint8_t target_source_count;
    Theron_StairPartyTargetSource
        target_sources[THERON_STAIR_PARTY_TARGET_SOURCE_MAX];
    uint8_t raw[8];
} Theron_StairPartyActuatorOccurrence;

static Theron_StairPartyActuatorOccurrence g_us_stair_party_actuators[
    THERON_AUTHENTIC_STAIR_PARTY_ACTUATOR_COUNT];
static Theron_StairPartyActuatorOccurrence g_jp_stair_party_actuators[
    THERON_AUTHENTIC_STAIR_PARTY_ACTUATOR_COUNT];
static unsigned int g_us_stair_party_actuator_count;
static unsigned int g_jp_stair_party_actuator_count;
static int g_us_stair_party_actuator_census_valid;
static int g_jp_stair_party_actuator_census_valid;

static unsigned int print_real_stair_party_actuator_census(
    const char *region, const Theron_V1_World *world,
    Theron_StairPartyActuatorOccurrence *out, unsigned int out_capacity) {
    unsigned int count = 0u;

    assert(region != NULL && world != NULL);
    for (unsigned int i = 0u; i < world->source_object_count; ++i) {
        const Theron_V1_SourceObjectRecord *source = &world->source_objects[i];
        const Theron_V1_Level *level;
        Theron_Actuator actuator;

        if (source->dungeon_id < 1 ||
            source->dungeon_id > THERON_DUNGEON_COUNT || source->level < 0 ||
            source->level >= THERON_MAX_LEVELS_PER_DUNGEON || source->x < 0 ||
            source->x >= THERON_MAX_MAP_SIZE || source->y < 0 ||
            source->y >= THERON_MAX_MAP_SIZE ||
            source->category != THERON_CAT_ACTUATOR || source->raw_size != 8u ||
            theron_v1_track02_actuator_decode(source->raw, &actuator) != 0 ||
            actuator.type != TQ_ACT_FLOOR_PARTY)
            continue;

        level = &world->levels[source->dungeon_id - 1][source->level];
        if (!level->source_header_verified || source->x >= level->width ||
            source->y >= level->height ||
            (level->source_tiles[source->y][source->x] >> 5) !=
                THERON_TILE_STAIRS)
            continue;

        ++count;
        assert(count <= out_capacity);
        memset(&out[count - 1u], 0, sizeof(out[count - 1u]));
        out[count - 1u].dungeon = (uint8_t)source->dungeon_id;
        out[count - 1u].level = (uint8_t)source->level;
        out[count - 1u].x = (uint8_t)source->x;
        out[count - 1u].y = (uint8_t)source->y;
        out[count - 1u].stair_tile =
            level->source_tiles[source->y][source->x];
        out[count - 1u].position = source->position;
        out[count - 1u].source_ref = source->source_ref;
        out[count - 1u].next_ref = source->next_ref;
        out[count - 1u].source_index = source->source_index;
        out[count - 1u].actuator_type = actuator.type;
        out[count - 1u].effect = actuator.effect;
        out[count - 1u].revert_effect = actuator.revert_effect;
        out[count - 1u].delay = actuator.delay;
        out[count - 1u].once = actuator.once;
        out[count - 1u].local_effect = actuator.local_effect;
        out[count - 1u].sound = actuator.sound;
        out[count - 1u].graphism = actuator.graphism;
        out[count - 1u].value = actuator.value;
        out[count - 1u].target_x = actuator.target_x;
        out[count - 1u].target_y = actuator.target_y;
        out[count - 1u].target_facing = actuator.target_facing;
        out[count - 1u].target_in_bounds =
            actuator.target_x < level->width &&
            actuator.target_y < level->height;
        out[count - 1u].target_tile = out[count - 1u].target_in_bounds
            ? level->source_tiles[actuator.target_y][actuator.target_x]
            : 0xffu;
        if (out[count - 1u].target_in_bounds) {
            for (unsigned int j = 0u; j < world->source_object_count; ++j) {
                const Theron_V1_SourceObjectRecord *target =
                    &world->source_objects[j];
                Theron_StairPartyTargetSource *target_copy;
                if (target->dungeon_id != source->dungeon_id ||
                    target->level != source->level ||
                    target->x != actuator.target_x ||
                    target->y != actuator.target_y)
                    continue;
                assert(target->raw_size <= sizeof(target->raw));
                assert(out[count - 1u].target_source_count <
                       THERON_STAIR_PARTY_TARGET_SOURCE_MAX);
                target_copy = &out[count - 1u].target_sources[
                    out[count - 1u].target_source_count++];
                target_copy->source_ref = target->source_ref;
                target_copy->next_ref = target->next_ref;
                target_copy->source_index = target->source_index;
                target_copy->category = target->category;
                target_copy->position = target->position;
                target_copy->raw_size = target->raw_size;
                memcpy(target_copy->raw, target->raw, target->raw_size);
                printf("    authentic %s stair-actuator target source: "
                       "category=%u ref=%04x index=%u next=%04x "
                       "position=%u raw=",
                       region, target->category, target->source_ref,
                       target->source_index, target->next_ref,
                       target->position);
                for (size_t byte = 0u; byte < target->raw_size; ++byte)
                    printf("%02x", target->raw[byte]);
                printf("\n");
            }
        }
        memcpy(out[count - 1u].raw, source->raw, sizeof(out[count - 1u].raw));
        printf("  authentic %s stair-hosted party actuator: dungeon=%d "
               "level=%d xy=(%d,%d) stair=%02x ref=%04x index=%u "
               "next=%04x position=%u type=%u effect=%u revert=%u "
               "delay=%u once=%u local=%u sound=%u graphism=%u value=%u "
               "target=(%u,%u,%u) target-in-bounds=%u target-tile=%02x "
               "target-sources=%u raw=",
               region, source->dungeon_id, source->level, source->x, source->y,
               out[count - 1u].stair_tile, source->source_ref,
               source->source_index, source->next_ref, source->position,
               actuator.type, actuator.effect, actuator.revert_effect,
               actuator.delay, actuator.once, actuator.local_effect,
               actuator.sound, actuator.graphism, actuator.value,
               actuator.target_x, actuator.target_y, actuator.target_facing,
               out[count - 1u].target_in_bounds,
               out[count - 1u].target_tile,
               out[count - 1u].target_source_count);
        for (unsigned int byte = 0u; byte < source->raw_size; ++byte)
            printf("%02x", source->raw[byte]);
        printf("\n");
    }
    return count;
}

static int assert_authentic_type7_approach_fails_closed(
    Theron_V1_World *world, int level_index, int tile_x, int tile_y) {
    const Theron_V1_Level *level;
    int saved_level;
    int saved_x;
    int saved_y;
    int saved_direction;

    assert(world != NULL);
    level = &world->levels[world->current_dungeon - 1][level_index];
    for (int direction = 0; direction < THERON_DIR_COUNT; ++direction) {
        const int approach_x = tile_x - g_theron_dir_dx[direction];
        const int approach_y = tile_y - g_theron_dir_dy[direction];
        uint64_t before_hash;
        if (approach_x < 0 || approach_x >= level->width || approach_y < 0 ||
            approach_y >= level->height ||
            level->squares[approach_y][approach_x] != THERON_SQUARE_FLOOR)
            continue;

        saved_level = world->current_level;
        saved_x = world->party.leader_x;
        saved_y = world->party.leader_y;
        saved_direction = world->party.leader_dir;
        world->current_level = level_index;
        world->party.leader_x = approach_x;
        world->party.leader_y = approach_y;
        world->party.leader_dir = (int8_t)direction;
        before_hash = theron_v1_world_hash(world);
        assert(theron_v1_get_move_result(world, direction) ==
               THERON_MOVE_BLOCKED);
        assert(theron_v1_world_hash(world) == before_hash);
        assert(theron_v1_move_party_original_command(
                   world, THERON_ORIGINAL_COMMAND_MOVE_FORWARD) ==
               THERON_MOVE_BLOCKED);
        assert(theron_v1_world_hash(world) == before_hash);
        world->current_level = saved_level;
        world->party.leader_x = saved_x;
        world->party.leader_y = saved_y;
        world->party.leader_dir = (int8_t)saved_direction;
        return 1;
    }
    return 0;
}

static void test_all_dungeons(
    const uint8_t *ud, size_t ud_size,
    const uint8_t *track02, size_t track02_size) {
    static const size_t property_offsets[THERON_DUNGEON_COUNT] = {
        0x099825u, 0x0d9dc5u, 0x11a4d4u, 0x159d1du,
        0x19a64eu, 0x1d999fu, 0x21a32du
    };
    const char *names[] = {
        "AKUTUBA","DRATOR","FORMICIA","SARMON","SHADODAN","THIEVES","DEMON"
    };
    /* Only generators reachable from real ground-reference chains are
     * placed in the world ledger; the remaining category-3 records are
     * source table entries without a map occurrence. */
    const unsigned int expected_source_generators[] = {3, 7, 9, 2, 1, 14, 10};
    unsigned int door_aliases = 0u;
    unsigned int teleporter_aliases = 0u;
    unsigned int carryable_not_first = 0u;
    unsigned int nonfirst_take_roundtrips = 0u;
    unsigned int active_teleporters = 0u;
    unsigned int active_teleporter_destinations = 0u;
    unsigned int active_to_inactive = 0u;
    unsigned int active_to_inactive_movement = 0u;
    unsigned int type7_tiles = 0u;
    unsigned int type7_movement_routes = 0u;
    Theron_TeleporterMetadataCensus teleporter_metadata = {0};
    unsigned int pit_attribute_counts[16] = {0};
    unsigned int floor_actuators[128] = {0};
    unsigned int wall_actuators[128] = {0};
    unsigned int actuator_effects[8] = {0};
    unsigned int local_effect_actuators = 0u;
    unsigned int reverted_actuators = 0u;
    unsigned int once_actuators = 0u;
    unsigned int high_actuator_values = 0u;
    unsigned int max_actuator_value = 0u;
    unsigned int party_tiles[8] = {0};
    unsigned int party_positions[4] = {0};
    unsigned int party_effects[8] = {0};
    unsigned int party_once = 0u;
    unsigned int party_local_effects = 0u;
    unsigned int party_reverted = 0u;
    unsigned int party_with_teleporter = 0u;
    unsigned int party_with_open_teleporter = 0u;
    unsigned int party_reverted_set_shared_entry = 0u;
    unsigned int party_reverted_set_other = 0u;
    unsigned int local_multiples[4096] = {0};
    unsigned int remote_target_tiles[9] = {0};
    unsigned int target_categories[8][16] = {{0}};
    unsigned int targets_without_things[8] = {0};
    unsigned int target_actuator_types[8][128] = {{0}};
    unsigned int stair_party_actuator_count = 0u;

    for (int d = 0; d < 7; d++) {
        Theron_V1_World *world = calloc(1, sizeof(Theron_V1_World));
        assert(world);
        theron_v1_world_init(world);
        world->current_dungeon = d + 1;
        bind_real_track02_party(
            world, track02, track02_size, THERON_TRACK02_MD5_US_BIN);

        {
            Theron_Track02ItemNameSource name_source;
            assert(theron_v1_track02_decode_item_name_source(
                       ud, ud_size, 2, (unsigned int)d + 1u,
                       &name_source) == 1);
            assert(theron_v1_world_bind_track02_item_name_source(
                       world, &name_source, 2) == 1);
        }

        Theron_DungeonLoadResult result;
        int rc = theron_v1_track02_load_full_dungeon(
            world, d + 1, ud, ud_size, &result);
        assert(rc == 0);
        Theron_DungeonData source_maps;
        assert(theron_v1_track02_dungeon_map_load(
                   ud, ud_size, (unsigned int)d, &source_maps));
        stair_party_actuator_count += print_real_stair_party_actuator_census(
            "US", world,
            g_us_stair_party_actuators + stair_party_actuator_count,
            THERON_AUTHENTIC_STAIR_PARTY_ACTUATOR_COUNT -
                stair_party_actuator_count);
        assert(source_maps.map_count == (uint8_t)result.levels_loaded);
        assert_real_source_map_lookup(world, d + 1, &source_maps, 0);
        assert(world->source_thing_directory_verified[d] == 1);
        assert(world->source_column_thing_count_total[d] ==
               source_maps.column_thing_count_total);
        assert(memcmp(world->source_thing_descriptor_sizes[d],
                      source_maps.thing_descriptor_sizes,
                      sizeof(source_maps.thing_descriptor_sizes)) == 0);
        for (unsigned int m = 0; m < source_maps.map_count; ++m) {
            const Theron_MapHeader *src = &source_maps.maps[m].header;
            const Theron_V1_Level *dst = &world->levels[d][m];
            assert(dst->source_header_verified == 1);
            /* Authentic map bytes do not authenticate the generic
             * first-floor/North pose as a retail spawn. */
            assert(dst->start_pose_provenance ==
                   THERON_START_POSE_PROVENANCE_FIRST_FLOOR_FALLBACK);
            assert(dst->source_header_level_index == src->map_id);
            assert(dst->source_map_x_offset == src->x_offset);
            assert(dst->source_map_y_offset == src->y_offset);
            assert(dst->source_header_unk1 == src->unk1);
            assert(dst->source_header_unk2 == src->unk2);
            assert(dst->source_xp_modifier == src->xp_modifier);
            assert(dst->source_door_type1 == src->door_type1);
            assert(dst->source_door_type2 == src->door_type2);
            assert(dst->source_creature_gfx_bank ==
                   source_maps.creature_gfx_bank[m]);
            assert(dst->source_cumulative_column_items ==
                   source_maps.cumulative_column_items[m]);
            assert(dst->creature_budget == src->creature_count);
            assert(dst->width == (int)src->x_dim + 1);
            assert(dst->height == (int)src->y_dim + 1);
            for (unsigned int x = 0u; x <= src->x_dim; ++x)
                for (unsigned int y = 0u; y <= src->y_dim; ++y) {
                    assert(dst->source_tiles[y][x] ==
                           source_maps.maps[m].tiles[x][y]);
                    if ((source_maps.maps[m].tiles[x][y] >> 5) ==
                        THERON_TILE_TYPE7) {
                        assert(dst->squares[y][x] ==
                               THERON_SQUARE_TYPE7_UNRESOLVED);
                        ++type7_tiles;
                        if (type7_movement_routes == 0u)
                            type7_movement_routes +=
                                (unsigned int)
                                assert_authentic_type7_approach_fails_closed(
                                    world, (int)m, (int)x, (int)y);
                    }
                    if ((source_maps.maps[m].tiles[x][y] >> 5) ==
                        THERON_TILE_STAIRS) {
                        assert(dst->squares[y][x] ==
                               THERON_SQUARE_STAIRS_UNRESOLVED);
                    }
                }
        }

        printf("  %s: %d levels, %d things placed "
               "(%d doors, %d telep, %d act[%d fixed], %d source records, "
               "%d unbound, %d raw-only, %d materialized, %d properties) "
               "%d refs linked\n",
               names[d],
               result.levels_loaded,
               result.total_things_placed,
               result.doors_placed,
               result.teleporters_placed,
               result.actuators_placed,
               result.actuator_value_fixes,
               result.source_records_decoded,
               result.unbound_item_refs,
               result.raw_only_item_refs,
               result.source_objects_materialized,
               result.source_item_properties_bound,
               result.ground_refs_linked);

        printf("    source categories: monster=%u weapon=%u clothing=%u "
               "scroll=%u potion=%u chest=%u misc=%u missile=%u cloud=%u\n",
               result.source_category_counts[THERON_CAT_MONSTER],
               result.source_category_counts[THERON_CAT_WEAPON],
               result.source_category_counts[THERON_CAT_CLOTHING],
               result.source_category_counts[THERON_CAT_SCROLL],
               result.source_category_counts[THERON_CAT_POTION],
               result.source_category_counts[THERON_CAT_CHEST],
               result.source_category_counts[THERON_CAT_MISC],
               result.source_category_counts[THERON_CAT_MISSILE],
               result.source_category_counts[THERON_CAT_CLOUD]);

        assert(result.levels_loaded > 0);
        assert(result.total_things_placed > 0);
        assert(result.source_records_decoded > 0);
        assert(result.unbound_item_refs == result.source_records_decoded +
               result.raw_only_item_refs);
        assert(result.raw_only_item_refs == 0);
        assert(result.source_objects_materialized > 0);
        assert(result.source_item_properties_bound > 0);
        assert((unsigned int)result.source_item_properties_bound ==
               (unsigned int)result.source_objects_materialized -
                   result.source_category_counts[THERON_CAT_CHEST]);
        assert(result.source_property_table_verified == 1);
        assert(result.source_property_table_offset == property_offsets[d]);
        assert(result.source_text_data_count <= THERON_TRACK02_SOURCE_TEXT_MAX);
        assert(theron_v1_world_source_dungeon_text_count(world) ==
               result.source_text_data_count);
        if (result.source_text_data_count > 0u) {
            uint16_t source_word = 0;
            assert(theron_v1_world_source_dungeon_text_word(
                world, 0u, &source_word));
            assert(source_word == result.source_text_data[0]);
            assert(world->source_dungeon_text_dungeon_id == (int)d + 1);
        }
        if (d == 0)
            assert(result.source_text_data_count == 0x013C);
        assert(result.source_object_count ==
               (unsigned int)result.source_occurrences_decoded);
        assert(result.source_occurrences_decoded ==
               (int)result.source_object_count);
        assert(world->source_monster_count ==
               result.source_category_counts[THERON_CAT_MONSTER]);
        assert(world->source_generator_count == expected_source_generators[d]);
        /* Every decoded Track 02 ground-reference occurrence is retained in
         * the world provenance ledger; gameplay consumers remain separately
         * gated until their source semantics are authenticated. */
        assert(world->source_object_count ==
               (unsigned int)result.source_object_count);
        /* Static category-4 group records are now admitted to the live pool
         * for the current level.  This is source materialization, not the
         * still-gated random generator path. */
        assert((unsigned int)world->creature_count ==
               expected_live_monsters(world));
        for (int ci = 0; ci < world->creature_count; ++ci) {
            const Theron_V1_Creature *creature = &world->creatures[ci];
            const Theron_V1_SourceMonsterRecord *source = NULL;
            for (unsigned int si = 0; si < world->source_monster_count; ++si) {
                const Theron_V1_SourceMonsterRecord *candidate =
                    &world->source_monsters[si];
                if (candidate->source_ref == creature->source_ref &&
                    candidate->source_index == creature->source_index) {
                    source = candidate;
                    break;
                }
            }
            assert(creature->flags & THERON_CF_ACTIVE);
            assert(creature->source_ref != 0u);
            assert(source != NULL);
            assert(source->raw_size == 16u);
            assert(creature->type == source->type);
            assert(creature->source_chested == source->chested);
            assert(creature->source_cell ==
                   (uint8_t)((creature->source_position >>
                              (creature->source_slot * 2u)) & 0x03u));
            assert(creature->source_slot < 4u);
            assert(creature->source_group_count ==
                   (uint8_t)(source->number + 1u));
            assert(creature->hp == (int)source->health[creature->source_slot]);
            assert(creature->source_raw_size == source->raw_size);
            assert(memcmp(creature->source_raw, source->raw,
                          source->raw_size) == 0);
            assert(creature->max_hp == creature->hp);
            assert(creature->attack == 0);
            assert(creature->defense == 0);
            assert(creature->speed == 0);
            assert(creature->hp == creature->max_hp);
            assert(creature->primary_attack == THERON_ATTACK_NONE);
            assert(creature->ai == THERON_AI_UNAVAILABLE);
            assert(creature->secondary_attack == THERON_ATTACK_NONE);
            /* This direct user-data loader has no authenticated spawn-source
             * receipt.  Static creature type must not be promoted into a
             * regular-spawn category; the authenticated binding test above
             * covers the real source-consumer path. */
            assert(creature->source_spawn_category == 0xffu);
        }
        theron_v1_world_init_generators(world);
        world->world_tick = 60;
        theron_v1_world_tick_generators(world);
        assert((unsigned int)world->creature_count ==
               expected_live_monsters(world));
        for (int i = 0; i < world->generator_active_count; ++i)
            assert(world->generator_spawn_count[i] == 0);
        if (d == 0)
            assert_real_monster_ledger_roundtrip(world);
        assert_source_category_census(&result);
        assert_source_type_census(&result);
        for (unsigned int i = 0; i < result.source_object_count; ++i) {
            const Theron_Track02SourceObjectOccurrence *occ =
                &result.source_objects[i];
            assert(occ->category <= THERON_CAT_MISC ||
                   occ->category == THERON_CAT_MISSILE ||
                   occ->category == THERON_CAT_CLOUD);
            assert(occ->raw_size == theron_item_bytes[occ->category]);
            assert(occ->next_ref ==
                   ((uint16_t)occ->raw[0] | ((uint16_t)occ->raw[1] << 8)));
            assert(occ->decoded_valid);
            assert(occ->decoded.category == occ->category);
            assert(occ->decoded.next_ref == occ->next_ref);
        }
        for (unsigned int i = 0; i < world->source_monster_count; ++i) {
            const Theron_V1_SourceMonsterRecord *monster =
                &world->source_monsters[i];
            const Theron_Track02SourceObjectOccurrence *source = NULL;
            assert(monster->dungeon_id == d + 1);
            assert(monster->level >= 0 &&
                   monster->level < THERON_MAX_LEVELS_PER_DUNGEON);
            assert(monster->x < THERON_MAX_MAP_SIZE);
            assert(monster->y < THERON_MAX_MAP_SIZE);
            for (unsigned int j = 0; j < result.source_object_count; ++j) {
                const Theron_Track02SourceObjectOccurrence *candidate =
                    &result.source_objects[j];
                if (candidate->category == THERON_CAT_MONSTER &&
                    candidate->source_ref == monster->source_ref &&
                    candidate->source_index == monster->source_index) {
                    source = candidate;
                    break;
                }
            }
            assert(source != NULL);
            assert(monster->level == (int)source->map);
            assert(monster->x == (int)source->x);
            assert(monster->y == (int)source->y);
            assert(monster->type == source->decoded.value.monster.type);
            assert(monster->position == source->decoded.value.monster.position);
            assert(monster->number == source->decoded.value.monster.number);
            assert(monster->direction_flags ==
                   source->decoded.value.monster.direction_flags);
            assert(memcmp(monster->health, source->decoded.value.monster.health,
                          sizeof(monster->health)) == 0);
            assert(source->raw_size == 16u);
            assert(source->next_ref ==
                   ((uint16_t)source->raw[0] |
                    ((uint16_t)source->raw[1] << 8)));
            assert(monster->chested ==
                   (int16_t)((uint16_t)source->raw[2] |
                             ((uint16_t)source->raw[3] << 8)));
            assert(monster->type == source->raw[4]);
            assert(monster->position == source->raw[5]);
            for (unsigned int hi = 0; hi < 4u; ++hi)
                assert(monster->health[hi] ==
                       ((uint16_t)source->raw[6u + hi * 2u] |
                        ((uint16_t)source->raw[7u + hi * 2u] << 8)));
            assert(monster->flags_word ==
                   ((uint16_t)source->raw[14] |
                    ((uint16_t)source->raw[15] << 8)));
            assert(monster->direction_flags == source->raw[15]);
            assert(monster->unknown_word == 0u);
        }
        for (unsigned int i = 0; i < world->source_generator_count; ++i) {
            const Theron_V1_SourceGeneratorRecord *generator =
                &world->source_generators[i];
            assert(generator->dungeon_id == d + 1);
            assert(generator->level >= 0 &&
                   generator->level < THERON_MAX_LEVELS_PER_DUNGEON);
            assert(generator->x < THERON_MAX_MAP_SIZE);
            assert(generator->y < THERON_MAX_MAP_SIZE);
            assert(generator->type == TQ_ACT_FLOOR_MONSTER_GEN);
        }
        for (unsigned int i = 0; i < world->source_object_count; ++i) {
            const Theron_V1_SourceObjectRecord *object =
                &world->source_objects[i];
            const Theron_Track02SourceObjectOccurrence *source = NULL;
            for (unsigned int j = 0; j < result.source_object_count; ++j) {
                const Theron_Track02SourceObjectOccurrence *candidate =
                    &result.source_objects[j];
                if (candidate->source_ref == object->source_ref &&
                    candidate->source_index == object->source_index &&
                    candidate->category == object->category) {
                    source = candidate;
                    break;
                }
            }
            assert(source != NULL);
            assert(object->dungeon_id == d + 1);
            assert(object->level == (int)source->map);
            assert(object->x == (int)source->x);
            assert(object->y == (int)source->y);
            assert(object->source_ref == source->source_ref);
            assert(object->next_ref == source->next_ref);
            assert(object->source_index == source->source_index);
            assert(object->category == source->category);
            assert(object->position == source->position);
            assert(object->raw_size == source->raw_size);
            assert(memcmp(object->raw, source->raw, object->raw_size) == 0);
        }
        /* Champions and creatures are linked through actuators (champion
         * mirror type 127), not directly through ground refs. */
        assert(world->object_count == result.total_things_placed);
        carryable_not_first += census_real_carryable_not_first(world);
        nonfirst_take_roundtrips +=
            (unsigned int)assert_real_item_roundtrip(world);
        if (d == 0)
            assert_real_misc_roundtrip(world);
        assert_real_chests_are_not_itemrecords(
            world, result.source_category_counts[THERON_CAT_CHEST]);
        assert_real_doors_preserve_record_without_runtime_aliases(
            world, (unsigned int)result.doors_placed);
        {
            unsigned int chained = 0u;
            active_teleporters += assert_real_teleporters_preserve_map_state(
                world, (unsigned int)result.teleporters_placed, &chained,
                &teleporter_metadata);
            {
                unsigned int movement_verified = 0u;
                assert(assert_real_active_to_inactive_teleporter_links(
                           world, &movement_verified) == chained);
                assert(movement_verified <= chained);
                active_to_inactive_movement += movement_verified;
            }
            active_teleporter_destinations +=
                assert_real_active_teleporter_destinations_are_loaded(world);
            active_to_inactive += chained;
        }
        assert_real_door_source_gate_survives_save(world);
        assert_real_teleporter_source_gate_survives_save(world);
        assert_real_source_pit_gate(
            world, "US", pit_attribute_counts);
        assert_real_control_records_have_no_fixture_mutation_aliases(
            world, (unsigned int)result.teleporters_placed,
            (unsigned int)result.actuators_placed);
        census_real_control_square_first_object_aliases(
            world, &door_aliases, &teleporter_aliases);
        census_real_actuator_types(
            world, floor_actuators, wall_actuators, actuator_effects,
            &local_effect_actuators, &reverted_actuators, &once_actuators,
            &high_actuator_values, &max_actuator_value,
            party_tiles, party_positions, party_effects,
            &party_once, &party_local_effects, &party_reverted,
            &party_with_teleporter, &party_with_open_teleporter,
            &party_reverted_set_shared_entry, &party_reverted_set_other);
        census_real_actuator_dispatch_context(
            world, local_multiples, remote_target_tiles,
            target_categories, targets_without_things,
            target_actuator_types);
        for (int oi = 0; oi < world->object_count; ++oi) {
            const Theron_V1_Object *object = &world->objects[oi];
            const uint8_t *raw_name = NULL;
            size_t raw_name_size = 0u;
            uint8_t type_code = 0u;
            if (!object->source_property_valid) continue;
            assert(theron_v1_world_object_item_name_raw(
                       world, object, &raw_name, &raw_name_size) == 1);
            assert(raw_name != NULL);
            assert(raw_name_size < THERON_TRACK02_ITEM_NAME_SOURCE_CAPACITY);
            assert(theron_v1_world_object_item_type_code(
                       world, object, &type_code) == 1);
            assert(type_code ==
                   world->track02_item_names[d]
                       .raw_type_codes[object->source_item_type]);
        }

        free(world);
    }
    printf("  US first-object aliases: doors=%u teleporters=%u\n",
           door_aliases, teleporter_aliases);
    printf("  US carryable records not first at square: %u\n",
           carryable_not_first);
    printf("  US active teleporters=%u active-to-inactive targets=%u\n",
           active_teleporters, active_to_inactive);
    printf("  US floor-approach movement-command routes verified=%u\n",
           active_to_inactive_movement);
    assert(active_teleporter_destinations == active_teleporters);
    printf("  US active teleporter destinations on loaded maps=%u\n",
           active_teleporter_destinations);
    printf("  US source pit low-nibble counts:");
    for (unsigned int attr = 0u; attr < 16u; ++attr)
        printf(" %x=%u", attr, pit_attribute_counts[attr]);
    putchar('\n');
    print_real_actuator_census(
        "US", floor_actuators, wall_actuators, actuator_effects,
        local_effect_actuators, reverted_actuators, once_actuators,
        high_actuator_values, max_actuator_value);
    print_real_party_actuator_context(
        "US", party_tiles, party_positions, party_effects,
        party_once, party_local_effects, party_reverted,
        party_with_teleporter, party_with_open_teleporter,
        party_reverted_set_shared_entry, party_reverted_set_other);
    print_real_actuator_dispatch_context(
        "US", local_multiples, remote_target_tiles,
        target_categories, targets_without_things,
        target_actuator_types);
    printf("  authentic US stair-hosted party actuators: %u\n",
           stair_party_actuator_count);
    assert(stair_party_actuator_count ==
           THERON_AUTHENTIC_STAIR_PARTY_ACTUATOR_COUNT);
    assert(type7_tiles == 82u);
    assert(type7_movement_routes == 1u);
    printf("  authentic US type-7 tiles retained opaque and block movement: %u\n",
           type7_tiles);
    g_us_stair_party_actuator_count = stair_party_actuator_count;
    g_us_stair_party_actuator_census_valid = 1;
    assert(nonfirst_take_roundtrips > 0u);
    assert(teleporter_metadata.total == 170u);
    print_real_teleporter_metadata_census("US", &teleporter_metadata);
}

static void test_all_jp_dungeons(
    const uint8_t *ud, size_t ud_size,
    const uint8_t *track02, size_t track02_size) {
    static const size_t property_offsets[THERON_DUNGEON_COUNT] = {
        0x0990a2u, 0x0d9616u, 0x119d4du, 0x15955du,
        0x199eb1u, 0x1d91d9u, 0x219b13u
    };
    unsigned int door_aliases = 0u;
    unsigned int teleporter_aliases = 0u;
    unsigned int carryable_not_first = 0u;
    unsigned int nonfirst_take_roundtrips = 0u;
    unsigned int active_teleporters = 0u;
    unsigned int active_teleporter_destinations = 0u;
    unsigned int active_to_inactive = 0u;
    unsigned int active_to_inactive_movement = 0u;
    unsigned int type7_tiles = 0u;
    unsigned int type7_movement_routes = 0u;
    Theron_TeleporterMetadataCensus teleporter_metadata = {0};
    unsigned int pit_attribute_counts[16] = {0};
    unsigned int floor_actuators[128] = {0};
    unsigned int wall_actuators[128] = {0};
    unsigned int actuator_effects[8] = {0};
    unsigned int local_effect_actuators = 0u;
    unsigned int reverted_actuators = 0u;
    unsigned int once_actuators = 0u;
    unsigned int high_actuator_values = 0u;
    unsigned int max_actuator_value = 0u;
    unsigned int party_tiles[8] = {0};
    unsigned int party_positions[4] = {0};
    unsigned int party_effects[8] = {0};
    unsigned int party_once = 0u;
    unsigned int party_local_effects = 0u;
    unsigned int party_reverted = 0u;
    unsigned int party_with_teleporter = 0u;
    unsigned int party_with_open_teleporter = 0u;
    unsigned int party_reverted_set_shared_entry = 0u;
    unsigned int party_reverted_set_other = 0u;
    unsigned int local_multiples[4096] = {0};
    unsigned int remote_target_tiles[9] = {0};
    unsigned int target_categories[8][16] = {{0}};
    unsigned int targets_without_things[8] = {0};
    unsigned int target_actuator_types[8][128] = {{0}};
    unsigned int stair_party_actuator_count = 0u;
    for (int d = 0; d < 7; d++) {
        Theron_V1_World *world = calloc(1, sizeof(Theron_V1_World));
        Theron_DungeonData source_maps;
        assert(world);
        theron_v1_world_init(world);
        world->current_dungeon = d + 1;
        bind_real_track02_party(
            world, track02, track02_size, THERON_TRACK02_MD5_JP_BIN);

        {
            Theron_Track02ItemNameSource name_source;
            assert(theron_v1_track02_decode_item_name_source(
                       ud, ud_size, 1, (unsigned int)d + 1u,
                       &name_source) == 1);
            assert(theron_v1_world_bind_track02_item_name_source(
                       world, &name_source, 1) == 1);
        }

        Theron_DungeonLoadResult result;
        assert(theron_v1_track02_load_full_dungeon_for_variant(
                   world, d + 1, ud, ud_size,
                   THERON_TRACK02_VARIANT_JP_BIN, &result) == 0);
        {
            const int saved_level = world->current_level;
            const int saved_x = world->party.leader_x;
            const int saved_y = world->party.leader_y;
            assert(world->levels[d][0].source_header_verified);
            world->transition_pending = 1u;
            world->transition_type = THERON_TRANSITION_STAIRS;
            world->transition_target_level = 0;
            world->transition_spawn_x = 0;
            world->transition_spawn_y = 0;
            assert(theron_v1_transition_execute(world) == -1);
            assert(world->current_level == saved_level &&
                   world->party.leader_x == saved_x &&
                   world->party.leader_y == saved_y &&
                   world->transition_pending == 0u);
        }
        assert(theron_v1_track02_dungeon_map_load_for_variant(
                   ud, ud_size, THERON_TRACK02_VARIANT_JP_BIN,
                   (unsigned int)d, &source_maps) == 1);
        stair_party_actuator_count += print_real_stair_party_actuator_census(
            "JP", world,
            g_jp_stair_party_actuators + stair_party_actuator_count,
            THERON_AUTHENTIC_STAIR_PARTY_ACTUATOR_COUNT -
                stair_party_actuator_count);
        assert(result.levels_loaded > 0);
        assert(result.source_records_decoded > 0);
        assert(result.raw_only_item_refs == 0);
        assert(result.source_item_properties_bound > 0);
        assert((unsigned int)result.source_item_properties_bound ==
               (unsigned int)result.source_objects_materialized -
                   result.source_category_counts[THERON_CAT_CHEST]);
        assert(result.source_property_table_verified == 1);
        assert(result.source_property_table_offset == property_offsets[d]);
        assert(result.source_text_data_count == 0);
        assert(result.source_object_count ==
               (unsigned int)result.source_occurrences_decoded);
        assert(result.levels_loaded == source_maps.map_count);
        assert_real_source_map_lookup(world, d + 1, &source_maps, 1);
        for (unsigned int map_index = 0u;
             map_index < source_maps.map_count; ++map_index) {
            const Theron_Map *raw_map = &source_maps.maps[map_index];
            const Theron_V1_Level *published = &world->levels[d][map_index];
            const unsigned int width = (unsigned int)raw_map->header.x_dim + 1u;
            const unsigned int height = (unsigned int)raw_map->header.y_dim + 1u;
            assert(published->source_header_verified);
            /* Regional source-map admission stays separate from runtime
             * start-pose provenance. */
            assert(published->start_pose_provenance ==
                   THERON_START_POSE_PROVENANCE_FIRST_FLOOR_FALLBACK);
            assert(published->width == (int)width);
            assert(published->height == (int)height);
            for (unsigned int x = 0u; x < width; ++x)
                for (unsigned int y = 0u; y < height; ++y) {
                    assert(published->source_tiles[y][x] ==
                           raw_map->tiles[x][y]);
                    if ((raw_map->tiles[x][y] >> 5) == THERON_TILE_TYPE7) {
                        assert(published->squares[y][x] ==
                               THERON_SQUARE_TYPE7_UNRESOLVED);
                        ++type7_tiles;
                        if (type7_movement_routes == 0u)
                            type7_movement_routes +=
                                (unsigned int)
                                assert_authentic_type7_approach_fails_closed(
                                    world, (int)map_index, (int)x, (int)y);
                    }
                }
        }
        for (int oi = 0; oi < world->object_count; ++oi) {
            const Theron_V1_Object *object = &world->objects[oi];
            const uint8_t *raw_name = NULL;
            size_t raw_name_size = 0u;
            uint8_t type_code = 0u;
            if (!object->source_property_valid) continue;
            assert(theron_v1_world_object_item_name_raw(
                       world, object, &raw_name, &raw_name_size) == 1);
            assert(raw_name != NULL);
            assert(raw_name_size < THERON_TRACK02_ITEM_NAME_SOURCE_CAPACITY);
            assert(theron_v1_world_object_item_type_code(
                       world, object, &type_code) == 1);
            assert(type_code ==
                   world->track02_item_names[d]
                       .raw_type_codes[object->source_item_type]);
        }
        assert_source_category_census(&result);
        assert_source_type_census(&result);
        /* JP category-4 records must reach the same source-bound live pool as
         * US records.  This is static group materialization only; the
         * separate random-generator consumer remains fail-closed. */
        assert((unsigned int)world->creature_count ==
               expected_live_monsters(world));
        for (int ci = 0; ci < world->creature_count; ++ci) {
            const Theron_V1_Creature *creature = &world->creatures[ci];
            assert(creature->flags & THERON_CF_ACTIVE);
            assert(creature->source_ref != 0u);
            assert(creature->hp == creature->max_hp);
            assert(creature->primary_attack == THERON_ATTACK_NONE);
            assert(creature->ai == THERON_AI_UNAVAILABLE);
            assert(creature->secondary_attack == THERON_ATTACK_NONE);
        }
        carryable_not_first += census_real_carryable_not_first(world);
        nonfirst_take_roundtrips +=
            (unsigned int)assert_real_item_roundtrip(world);
        if (d == 0)
            assert_real_misc_roundtrip(world);
        assert_real_chests_are_not_itemrecords(
            world, result.source_category_counts[THERON_CAT_CHEST]);
        assert_real_doors_preserve_record_without_runtime_aliases(
            world, (unsigned int)result.doors_placed);
        {
            unsigned int chained = 0u;
            active_teleporters += assert_real_teleporters_preserve_map_state(
                world, (unsigned int)result.teleporters_placed, &chained,
                &teleporter_metadata);
            {
                unsigned int movement_verified = 0u;
                assert(assert_real_active_to_inactive_teleporter_links(
                           world, &movement_verified) == chained);
                assert(movement_verified <= chained);
                active_to_inactive_movement += movement_verified;
            }
            active_teleporter_destinations +=
                assert_real_active_teleporter_destinations_are_loaded(world);
            active_to_inactive += chained;
        }
        assert_real_door_source_gate_survives_save(world);
        assert_real_teleporter_source_gate_survives_save(world);
        assert_real_source_pit_gate(
            world, "JP", pit_attribute_counts);
        assert_real_control_records_have_no_fixture_mutation_aliases(
            world, (unsigned int)result.teleporters_placed,
            (unsigned int)result.actuators_placed);
        census_real_control_square_first_object_aliases(
            world, &door_aliases, &teleporter_aliases);
        census_real_actuator_types(
            world, floor_actuators, wall_actuators, actuator_effects,
            &local_effect_actuators, &reverted_actuators, &once_actuators,
            &high_actuator_values, &max_actuator_value,
            party_tiles, party_positions, party_effects,
            &party_once, &party_local_effects, &party_reverted,
            &party_with_teleporter, &party_with_open_teleporter,
            &party_reverted_set_shared_entry, &party_reverted_set_other);
        census_real_actuator_dispatch_context(
            world, local_multiples, remote_target_tiles,
            target_categories, targets_without_things,
            target_actuator_types);
        free(world);
    }
    printf("  JP first-object aliases: doors=%u teleporters=%u\n",
           door_aliases, teleporter_aliases);
    printf("  JP carryable records not first at square: %u\n",
           carryable_not_first);
    printf("  JP active teleporters=%u active-to-inactive targets=%u\n",
           active_teleporters, active_to_inactive);
    printf("  JP floor-approach movement-command routes verified=%u\n",
           active_to_inactive_movement);
    assert(active_teleporter_destinations == active_teleporters);
    printf("  JP active teleporter destinations on loaded maps=%u\n",
           active_teleporter_destinations);
    printf("  JP source pit low-nibble counts:");
    for (unsigned int attr = 0u; attr < 16u; ++attr)
        printf(" %x=%u", attr, pit_attribute_counts[attr]);
    putchar('\n');
    print_real_actuator_census(
        "JP", floor_actuators, wall_actuators, actuator_effects,
        local_effect_actuators, reverted_actuators, once_actuators,
        high_actuator_values, max_actuator_value);
    print_real_party_actuator_context(
        "JP", party_tiles, party_positions, party_effects,
        party_once, party_local_effects, party_reverted,
        party_with_teleporter, party_with_open_teleporter,
        party_reverted_set_shared_entry, party_reverted_set_other);
    print_real_actuator_dispatch_context(
        "JP", local_multiples, remote_target_tiles,
        target_categories, targets_without_things,
        target_actuator_types);
    printf("  authentic JP stair-hosted party actuators: %u\n",
           stair_party_actuator_count);
    assert(stair_party_actuator_count ==
           THERON_AUTHENTIC_STAIR_PARTY_ACTUATOR_COUNT);
    assert(type7_tiles == 78u);
    assert(type7_movement_routes == 1u);
    printf("  authentic JP type-7 tiles retained opaque and block movement: %u\n",
           type7_tiles);
    g_jp_stair_party_actuator_count = stair_party_actuator_count;
    g_jp_stair_party_actuator_census_valid = 1;
    assert(nonfirst_take_roundtrips > 0u);
    assert(teleporter_metadata.total == 170u);
    print_real_teleporter_metadata_census("JP", &teleporter_metadata);
    printf("  JP Track 02: all dungeon object records OK\n");
}

static void test_real_bank_reload_clears_stale_levels(
    const uint8_t *ud, size_t ud_size) {
    Theron_V1_World *world = calloc(1, sizeof(Theron_V1_World));
    Theron_DungeonData long_bank;
    Theron_DungeonData short_bank;

    assert(world);
    theron_v1_world_init(world);
    assert(theron_v1_track02_dungeon_map_load_for_variant(
               ud, ud_size, THERON_TRACK02_VARIANT_US_BIN, 1u,
               &long_bank));
    assert(long_bank.map_count == 8u);
    assert(theron_v1_world_load_track02_dungeon(world, 2, &long_bank) == 8);
    assert(world->level_loaded[1][7] == 1);

    assert(theron_v1_track02_dungeon_map_load_for_variant(
               ud, ud_size, THERON_TRACK02_VARIANT_US_BIN, 4u,
               &short_bank));
    assert(short_bank.map_count == 3u);
    assert(theron_v1_world_load_track02_dungeon(world, 2, &short_bank) == 3);
    for (unsigned int level = 0u; level < 3u; ++level)
        assert(world->level_loaded[1][level] == 1);
    for (unsigned int level = 3u; level < THERON_MAX_LEVELS_PER_DUNGEON;
         ++level)
        assert(world->level_loaded[1][level] == 0);

    free(world);
    printf("  US Track 02: real bank reload clears stale level records\n");
}

static unsigned int count_objects_in_dungeon(
    const Theron_V1_World *world, int dungeon_id) {
    unsigned int count = 0;
    for (int i = 0; i < world->object_count; ++i)
        if (world->objects[i].dungeon_id == dungeon_id) ++count;
    return count;
}

static void assert_object_ids_unique(const Theron_V1_World *world) {
    for (int i = 0; i < world->object_count; ++i) {
        assert(world->objects[i].id > 0);
        for (int j = i + 1; j < world->object_count; ++j)
            assert(world->objects[i].id != world->objects[j].id);
    }
}

static void test_real_source_ledgers_survive_other_dungeon_reload(
    const uint8_t *ud, size_t ud_size) {
    Theron_V1_World *world = calloc(1, sizeof(Theron_V1_World));
    Theron_DungeonLoadResult first;
    Theron_DungeonLoadResult second;
    Theron_DungeonLoadResult reloaded;
    unsigned int first_monsters;
    unsigned int first_generators;
    unsigned int first_source_objects;
    unsigned int first_placed_objects;
    unsigned int second_monsters;
    unsigned int second_generators;
    unsigned int second_source_objects;

    assert(world);
    theron_v1_world_init(world);
    world->current_dungeon = 1;
    assert(theron_v1_track02_load_full_dungeon_for_variant(
               world, 1, ud, ud_size, THERON_TRACK02_VARIANT_US_BIN,
               &first) == 0);
    first_monsters = world->source_monster_count;
    first_generators = world->source_generator_count;
    first_source_objects = world->source_object_count;
    first_placed_objects = count_objects_in_dungeon(world, 1);
    assert(first_monsters > 0);
    assert(first_generators > 0);
    assert(first_source_objects > 0);
    assert(first_placed_objects == (unsigned int)first.total_things_placed);

    /* Loading dungeon 2 must replace only dungeon 2's records.  Dungeon 1
     * remains source-authenticated so a later Continue/return route does not
     * silently lose its monster, generator, or object consumers. */
    world->current_dungeon = 2;
    world->current_level = 0;
    assert(theron_v1_track02_load_full_dungeon_for_variant(
               world, 2, ud, ud_size, THERON_TRACK02_VARIANT_US_BIN,
               &second) == 0);
    assert(world->source_monster_count > first_monsters);
    assert(world->source_generator_count > first_generators);
    assert(world->source_object_count > first_source_objects);
    assert(count_objects_in_dungeon(world, 1) == first_placed_objects);
    assert(count_objects_in_dungeon(world, 2) ==
           (unsigned int)second.total_things_placed);
    second_monsters = world->source_monster_count - first_monsters;
    second_generators = world->source_generator_count - first_generators;
    second_source_objects = world->source_object_count - first_source_objects;
    assert(second_monsters == second.source_category_counts[THERON_CAT_MONSTER]);
    assert(second_generators > 0);
    assert(second_source_objects == (unsigned int)second.source_object_count);
    for (unsigned int i = 0; i < world->source_monster_count; ++i)
        assert(world->source_monsters[i].dungeon_id == 1 ||
               world->source_monsters[i].dungeon_id == 2);
    for (unsigned int i = 0; i < world->source_generator_count; ++i)
        assert(world->source_generators[i].dungeon_id == 1 ||
               world->source_generators[i].dungeon_id == 2);
    for (unsigned int i = 0; i < world->source_object_count; ++i)
        assert(world->source_objects[i].dungeon_id == 1 ||
               world->source_objects[i].dungeon_id == 2);
    assert_object_ids_unique(world);

    /* A second load of the same dungeon must not duplicate its records or
     * objects, while the untouched dungeon-1 ledger remains unchanged. */
    assert(theron_v1_track02_load_full_dungeon_for_variant(
               world, 2, ud, ud_size, THERON_TRACK02_VARIANT_US_BIN,
               &reloaded) == 0);
    assert(world->source_monster_count == first_monsters + second_monsters);
    assert(world->source_generator_count == first_generators + second_generators);
    assert(world->source_object_count == first_source_objects +
           second_source_objects);
    assert(count_objects_in_dungeon(world, 1) == first_placed_objects);
    assert(count_objects_in_dungeon(world, 2) ==
           (unsigned int)reloaded.total_things_placed);
    assert_object_ids_unique(world);

    free(world);
    printf("  US Track 02: dungeon-scoped source ledgers survive reload\n");
}

static void test_real_campaign_source_capacity(
    const uint8_t *ud, size_t ud_size) {
    static const unsigned int expected_generators[THERON_DUNGEON_COUNT] =
        {3u, 7u, 9u, 2u, 1u, 14u, 10u};
    Theron_V1_World *world = calloc(1, sizeof(Theron_V1_World));
    unsigned int expected_monsters = 0;
    unsigned int expected_generators_total = 0;
    unsigned int expected_source_objects = 0;
    unsigned int expected_placed_objects = 0;

    assert(world);
    theron_v1_world_init(world);
    for (int dungeon = 1; dungeon <= THERON_DUNGEON_COUNT; ++dungeon) {
        Theron_DungeonLoadResult result;
        unsigned int previous_monsters = world->source_monster_count;
        unsigned int previous_generators = world->source_generator_count;
        unsigned int previous_source_objects = world->source_object_count;

        world->current_dungeon = dungeon;
        world->current_level = 0;
        assert(theron_v1_track02_load_full_dungeon_for_variant(
                   world, dungeon, ud, ud_size,
                   THERON_TRACK02_VARIANT_US_BIN, &result) == 0);
        assert(world->source_monster_count > previous_monsters);
        assert(world->source_generator_count > previous_generators);
        assert(world->source_object_count > previous_source_objects);
        assert(world->source_monster_count - previous_monsters ==
               result.source_category_counts[THERON_CAT_MONSTER]);
        assert(world->source_generator_count - previous_generators ==
               expected_generators[dungeon - 1]);
        assert(world->source_object_count - previous_source_objects ==
               (unsigned int)result.source_object_count);
        assert(count_objects_in_dungeon(world, dungeon) ==
               (unsigned int)result.total_things_placed);

        expected_monsters += result.source_category_counts[THERON_CAT_MONSTER];
        expected_generators_total += expected_generators[dungeon - 1];
        expected_source_objects += (unsigned int)result.source_object_count;
        expected_placed_objects += (unsigned int)result.total_things_placed;
    }

    assert(world->source_monster_count == expected_monsters);
    assert(world->source_generator_count == expected_generators_total);
    assert(world->source_object_count == expected_source_objects);
    assert(world->object_count == (int)expected_placed_objects);
    assert(expected_monsters == 165u);
    assert(expected_generators_total == 46u);
    /* Category-4 records retain the generic item-list link before their
     * 14-byte dm_monster payload.  Three authentic follow-on objects depend
     * on those links in the US campaign. */
    assert(expected_source_objects == 2269u);
    assert(expected_placed_objects == 2189u);
    assert_object_ids_unique(world);
    /* Version 18 must carry the complete real seven-dungeon category-4
     * ledger, not merely fit the first dungeon used by the focused test. */
    assert_real_monster_ledger_roundtrip(world);
    {
        unsigned int ambiguous_source_identities = 0u;
        for (unsigned int i = 0u; i < world->source_object_count; ++i) {
            const Theron_V1_SourceObjectRecord *a = &world->source_objects[i];
            for (unsigned int j = i + 1u; j < world->source_object_count; ++j) {
                const Theron_V1_SourceObjectRecord *b = &world->source_objects[j];
                if (a->source_ref == b->source_ref &&
                    a->next_ref == b->next_ref &&
                    a->source_index == b->source_index &&
                    a->category == b->category &&
                    a->position == b->position &&
                    a->raw_size == b->raw_size &&
                    memcmp(a->raw, b->raw, a->raw_size) == 0 &&
                    (a->dungeon_id != b->dungeon_id || a->level != b->level ||
                     a->x != b->x || a->y != b->y)) {
                    ++ambiguous_source_identities;
                }
            }
        }
        printf("  US Track 02: %u source identities need origin coordinates\n",
               ambiguous_source_identities);
        assert(ambiguous_source_identities > 0u);
    }

    free(world);
    printf("  US Track 02: all seven dungeon ledgers fit and remain distinct\n");
}

static void test_generator_binding_rejects_non_source_records(void) {
    Theron_V1_World world;
    memset(&world, 0, sizeof(world));
    world.level_loaded[0][0] = 1;
    world.levels[0][0].source_header_verified = 1;

    assert(theron_v1_world_bind_track02_generator(
               &world, 1, 0, 1, 2, 3, 4, TQ_ACT_FLOOR_MONSTER, 5,
               0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0) == -1);
    assert(world.source_generator_count == 0);
    assert(theron_v1_world_bind_track02_generator(
               &world, 1, 0, 1, 2, THERON_MAX_MAP_SIZE, 4,
               TQ_ACT_FLOOR_MONSTER_GEN, 5, 0, 0, 0, 0, 0, 0, 0, 0,
               0, 0, 0, 0, 0, 0) == -1);
    assert(world.source_generator_count == 0);
    assert(theron_v1_world_bind_track02_generator(
               &world, 1, 0, 1, 2, 3, 4, TQ_ACT_FLOOR_MONSTER_GEN, 5,
               0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0) == 0);
    assert(world.source_generator_count == 1);
}

static void test_world_load_rejects_invalid_directory_envelope(void) {
    Theron_DungeonData invalid = {0};
    Theron_V1_World world;

    theron_v1_world_init(&world);
    world.level_loaded[0][0] = 1;
    world.levels[0][0].source_header_verified = 1;
    world.levels[0][0].width = 7;
    world.levels[0][0].height = 9;

    invalid.map_count = 1;
    invalid.maps[0].header.x_dim = THERON_MAX_MAP_SIZE;
    invalid.maps[0].header.y_dim = 0;
    assert(theron_v1_world_load_track02_dungeon(&world, 1, &invalid) == -1);
    assert(world.level_loaded[0][0] == 1);
    assert(world.levels[0][0].source_header_verified == 1);
    assert(world.levels[0][0].width == 7);
    assert(world.levels[0][0].height == 9);

    invalid.maps[0].header.x_dim = 0;
    invalid.map_count = THERON_MAX_LEVELS_PER_DUNGEON + 1u;
    assert(theron_v1_world_load_track02_dungeon(&world, 1, &invalid) == -1);
    assert(world.level_loaded[0][0] == 1);
}

static void test_object_binding_rejects_unverified_locations(void) {
    Theron_V1_World world;
    const uint8_t raw[2] = {0xFF, 0xFF};
    memset(&world, 0, sizeof(world));

    assert(theron_v1_world_bind_track02_source_object(
               &world, 1, 0, 1, 2, 3, THERON_CAT_WEAPON, 0, 3, 4,
               raw, sizeof(raw)) == -1);
    assert(world.source_object_count == 0);
    world.level_loaded[0][0] = 1;
    world.levels[0][0].source_header_verified = 1;
    assert(theron_v1_world_bind_track02_source_object(
               &world, 1, 0, 1, 2, 3, THERON_CAT_WEAPON, 0,
               THERON_MAX_MAP_SIZE, 4, raw, sizeof(raw)) == -1);
    assert(world.source_object_count == 0);
    assert(theron_v1_world_bind_track02_source_object(
               &world, 1, 0, 1, 2, 3, THERON_CAT_WEAPON, 0, 3, 4,
               raw, sizeof(raw)) == 0);
    assert(world.source_object_count == 1);
}

static void test_authentic_coordinate_teleporter_without_endpoint(
    const uint8_t *ud, size_t ud_size,
    const uint8_t *track02, size_t track02_size) {
    Theron_V1_World world;
    Theron_DungeonLoadResult result;
    Theron_V1_Object *active;
    Theron_V1_Object *inactive;

    theron_v1_world_init(&world);
    world.current_dungeon = 1;
    world.current_level = 0;
    assert(theron_v1_track02_load_full_dungeon(
               &world, 1, ud, ud_size, &result) == 0);
    bind_real_track02_party(
        &world, track02, track02_size, THERON_TRACK02_MD5_US_BIN);

    active = theron_v1_object_at_in_dungeon(&world, 1, 0, 0, 0);
    inactive = theron_v1_object_at_in_dungeon(&world, 1, 0, 2, 1);
    assert(active->type == THERON_OBJTYPE_TELEPORTER);
    assert(inactive->type == THERON_OBJTYPE_TELEPORTER);
    assert(world.levels[0][0].source_tiles[0][0] == 0xB8u);
    assert(world.levels[0][0].source_tiles[1][2] == 0xB4u);
    assert(active->state == 1u);
    assert(inactive->state == 0u);
    {
        static const uint8_t expected_actuator[8] = {
            0xfe, 0xff, 0x03, 0x00, 0xa4, 0x07, 0x80, 0x18
        };
        int found_actuator = 0;
        for (unsigned int i = 0; i < world.source_object_count; ++i) {
        const Theron_V1_SourceObjectRecord *source = &world.source_objects[i];
        if (source->level == 0 && source->x == 2 && source->y == 1 &&
            source->category == THERON_CAT_ACTUATOR) {
            assert(source->source_ref == 0x0c05u);
            assert(source->source_index == 5u);
            assert(source->raw_size == sizeof(expected_actuator));
            assert(memcmp(source->raw, expected_actuator,
                          sizeof(expected_actuator)) == 0);
            found_actuator = 1;
        }
        }
        assert(found_actuator);
    }

    /* Authentic US AKUTUBA M0 teleporter record 0 is at (0,0) and points to
     * (2,3) on M0. Start from the source-verified pose (1,0,north), turn
     * left, and enter the real active pad through the original command path.
     * (2,3) is a floor square without a second object record, so requiring
     * an endpoint object would reject this authentic destination. */
    world.party.leader_x = 1;
    world.party.leader_y = 0;
    world.party.leader_dir = 0;
    assert(theron_v1_turn_party_original_command(
               &world, THERON_ORIGINAL_COMMAND_TURN_LEFT) == 0);
    assert(world.party.leader_dir == 3);
    assert(theron_v1_move_party_original_command(
               &world, THERON_ORIGINAL_COMMAND_MOVE_FORWARD) ==
           THERON_MOVE_TELEPORT);
    assert(world.current_level == 0);
    assert(world.party.leader_x == 2);
    assert(world.party.leader_y == 3);
    assert(world.transition_pending == 0);
    printf("  authentic Track 02 coordinate teleporter movement commits OK\n");

    /* The original accepts a northward step from (2,2) onto the B4 pad but
     * leaves the party on (2,1), map 0.  Its clear OPEN bit therefore means
     * passable floor, not an active cross-map teleporter and not a wall. */
    world.party.leader_x = 2;
    world.party.leader_y = 2;
    world.party.leader_dir = 0;
    world.transition_pending = 0;
    assert(theron_v1_get_move_result(&world, 0) == THERON_MOVE_OK);
    assert(theron_v1_move_party(&world, 0) == THERON_MOVE_OK);
    assert(world.current_level == 0);
    assert(world.party.leader_x == 2);
    assert(world.party.leader_y == 1);
    assert(world.transition_pending == 0);
    assert(theron_v1_teleporter_resolve(&world, 2, 1) == -1);
    assert(world.source_actuator_event_count == 0u);
    {
        int exit_direction = -1;
        for (int direction = 0; direction < 4; ++direction) {
            if (theron_v1_get_move_result(&world, direction) ==
                    THERON_MOVE_OK) {
                exit_direction = direction;
                break;
            }
        }
        assert(exit_direction >= 0);
        assert(theron_v1_move_party(&world, exit_direction) == THERON_MOVE_OK);
    }
    assert(world.source_actuator_event_count == 0u);
    assert(world.party.leader_x != 2 || world.party.leader_y != 1);
    assert(theron_v1_world_queue_track02_party_events(
               &world, 0, 2, 1, 0, 1, 0) == 0);
    printf("  authentic Track 02 closed B4 teleporter remains passable floor OK\n");
    printf("  authentic reverted B4 party actuator remains silent on exit OK\n");

    {
        const Theron_V1_SourceObjectRecord *directional_source = NULL;
        Theron_Actuator directional_actuator;
        for (int dungeon = 1; dungeon <= 7 && !directional_source; ++dungeon) {
            if (dungeon != 1) {
                theron_v1_world_init(&world);
                world.current_dungeon = dungeon;
                world.current_level = 0;
                assert(theron_v1_track02_load_full_dungeon(
                           &world, dungeon, ud, ud_size, &result) == 0);
                bind_real_track02_party(
                    &world, track02, track02_size, THERON_TRACK02_MD5_US_BIN);
            }
            for (unsigned int i = 0; i < world.source_object_count; ++i) {
                const Theron_V1_SourceObjectRecord *source =
                    &world.source_objects[i];
                Theron_Actuator actuator;
                if (source->category != THERON_CAT_ACTUATOR ||
                    source->raw_size != 8u ||
                    theron_v1_track02_actuator_decode(
                        source->raw, &actuator) != 0 ||
                    actuator.type != TQ_ACT_FLOOR_PARTY ||
                    actuator.value < 1u || actuator.value > 4u ||
                    actuator.revert_effect ||
                    actuator.effect == TQ_ACT_EFFECT_HOLD ||
                    (world.levels[dungeon - 1][source->level]
                         .source_tiles[source->y][source->x] & 0xe0u) ==
                        THERON_TILE_WALL)
                    continue;
                directional_source = source;
                directional_actuator = actuator;
                break;
            }
        }
        assert(directional_source != NULL);
        {
            static const uint8_t expected_directional_raw[8] = {
                0xfe, 0xff, 0x83, 0x00, 0x80, 0x00, 0x80, 0x29
            };
            assert(directional_source->dungeon_id == 3 &&
                   directional_source->level == 2 &&
                   directional_source->x == 5 && directional_source->y == 0 &&
                   directional_source->source_ref == 0x0c5du &&
                   directional_source->source_index == 93u &&
                   memcmp(directional_source->raw, expected_directional_raw,
                          sizeof(expected_directional_raw)) == 0);
        }
        world.source_actuator_event_count = 0u;
        memset(world.source_actuator_events, 0,
               sizeof(world.source_actuator_events));
        world.current_level = directional_source->level;
        world.party.leader_x = directional_source->x;
        world.party.leader_y = directional_source->y;
        world.party.leader_dir =
            (int8_t)((directional_actuator.value + 2u) & 3u);
        const uint64_t directional_base_tick = world.world_tick;
        assert(theron_v1_turn_party(&world, 1) == 0);
        assert(world.party.leader_dir ==
               (int8_t)(directional_actuator.value - 1u));
        assert(world.source_actuator_event_count == 1u);
        assert(world.source_actuator_events[0].source_ref ==
               directional_source->source_ref);
        assert(world.source_actuator_events[0].source_index ==
               directional_source->source_index);
        assert(world.source_actuator_events[0].effect ==
               directional_actuator.effect);
        assert(world.source_actuator_events[0].due_tick ==
               directional_base_tick + 1u);
        assert(world.source_actuator_events[0].target_x == 6u &&
               world.source_actuator_events[0].target_y == 5u &&
               world.source_actuator_events[0].target_facing == 0u &&
               world.source_actuator_events[0].local_multiple == 0x0980u);
        printf("  authentic directional party actuator triggers after turn OK\n");
    }

    {
        const Theron_V1_SourceObjectRecord *stair_source = NULL;
        int approach_direction = -1;
        int approach_x = -1;
        int approach_y = -1;
        for (int dungeon = 1; dungeon <= 7 && !stair_source; ++dungeon) {
            theron_v1_world_init(&world);
            world.current_dungeon = dungeon;
            world.current_level = 0;
            assert(theron_v1_track02_load_full_dungeon(
                       &world, dungeon, ud, ud_size, &result) == 0);
            bind_real_track02_party(
                &world, track02, track02_size, THERON_TRACK02_MD5_US_BIN);
            for (unsigned int i = 0;
                 i < world.source_object_count && !stair_source; ++i) {
                const Theron_V1_SourceObjectRecord *source =
                    &world.source_objects[i];
                Theron_Actuator actuator;
                Theron_ActuatorPartyEvent event;
                const Theron_V1_Level *level;
                if (source->category != THERON_CAT_ACTUATOR ||
                    source->raw_size != 8u ||
                    theron_v1_track02_actuator_decode(
                        source->raw, &actuator) != 0 ||
                    actuator.type != TQ_ACT_FLOOR_PARTY)
                    continue;
                level = &world.levels[dungeon - 1][source->level];
                if ((level->source_tiles[source->y][source->x] >> 5) !=
                        THERON_TILE_STAIRS)
                    continue;
                for (int direction = 0; direction < 4; ++direction) {
                    int old_x = source->x - g_theron_dir_dx[direction];
                    int old_y = source->y - g_theron_dir_dy[direction];
                    int old_has_party_actuator = 0;
                    if (old_x < 0 || old_x >= level->width || old_y < 0 ||
                        old_y >= level->height)
                        continue;
                    for (unsigned int j = 0; j < world.source_object_count; ++j) {
                        const Theron_V1_SourceObjectRecord *old_source =
                            &world.source_objects[j];
                        Theron_Actuator old_actuator;
                        if (old_source->dungeon_id == dungeon &&
                            old_source->level == source->level &&
                            old_source->x == old_x && old_source->y == old_y &&
                            old_source->category == THERON_CAT_ACTUATOR &&
                            old_source->raw_size == 8u &&
                            theron_v1_track02_actuator_decode(
                                old_source->raw, &old_actuator) == 0 &&
                            old_actuator.type == TQ_ACT_FLOOR_PARTY) {
                            old_has_party_actuator = 1;
                            break;
                        }
                    }
                    if (old_has_party_actuator ||
                        theron_v1_track02_actuator_evaluate_party_event(
                            &actuator, 1, 0, world.party.champion_count,
                            (unsigned int)direction, &event) != 0 ||
                        !event.triggered)
                        continue;
                    world.current_level = source->level;
                    world.party.leader_x = old_x;
                    world.party.leader_y = old_y;
                    world.party.leader_dir = (int8_t)direction;
                    if (theron_v1_get_move_result(&world, direction) !=
                            THERON_MOVE_BLOCKED)
                        continue;
                    stair_source = source;
                    approach_direction = direction;
                    approach_x = old_x;
                    approach_y = old_y;
                    break;
                }
            }
        }
        assert(stair_source != NULL && approach_direction >= 0);
        {
            static const uint8_t expected_stair_raw[8] = {
                0x3a, 0x0c, 0x03, 0x00, 0x00, 0x00, 0xd0, 0x21
            };
            assert(stair_source->dungeon_id == 2 &&
                   stair_source->level == 4 && stair_source->x == 0 &&
                   stair_source->y == 6 &&
                   stair_source->source_ref == 0x0c0au &&
                   stair_source->source_index == 10u &&
                   memcmp(stair_source->raw, expected_stair_raw,
                          sizeof(expected_stair_raw)) == 0);
        }
        world.current_level = stair_source->level;
        world.party.leader_x = approach_x;
        world.party.leader_y = approach_y;
        world.party.leader_dir = (int8_t)approach_direction;
        world.source_actuator_event_count = 0u;
        memset(world.source_actuator_events, 0,
               sizeof(world.source_actuator_events));
        assert(theron_v1_get_move_result(&world, approach_direction) ==
               THERON_MOVE_BLOCKED);
        assert(theron_v1_move_party(&world, approach_direction) ==
               THERON_MOVE_BLOCKED);
        assert(world.current_level == stair_source->level &&
               world.party.leader_x == approach_x &&
               world.party.leader_y == approach_y &&
               world.transition_pending == 0u);
        assert(world.source_actuator_event_count == 0u);
        world.transition_pending = 1u;
        world.transition_type = THERON_TRANSITION_TELEPORTER;
        assert(theron_v1_world_get_square(&world, stair_source->x,
                                          stair_source->y) ==
               THERON_SQUARE_STAIRS_UNRESOLVED);
        assert(theron_v1_check_transition(&world, stair_source->x,
                                          stair_source->y) == 0);
        assert(world.current_level == stair_source->level &&
               world.party.leader_x == approach_x &&
               world.party.leader_y == approach_y &&
               world.transition_pending == 0u);
        world.transition_pending = 1u;
        world.transition_type = THERON_TRANSITION_STAIRS;
        world.transition_target_level = stair_source->level;
        world.transition_spawn_x = stair_source->x;
        world.transition_spawn_y = stair_source->y;
        assert(theron_v1_transition_execute(&world) == -1);
        assert(world.current_level == stair_source->level &&
               world.party.leader_x == approach_x &&
               world.party.leader_y == approach_y &&
               world.transition_pending == 0u);
        for (unsigned int i = 0; i < world.source_object_count; ++i) {
            const Theron_V1_SourceObjectRecord *target =
                &world.source_objects[i];
            assert(target->dungeon_id != stair_source->dungeon_id ||
                   target->level != stair_source->level || target->x != 8 ||
                   target->y != 1);
        }
        assert(world.source_square_state_count == 0u);
        {
            uint8_t runtime_tile_0 = 0u;
            uint8_t runtime_tile_1 = 0u;
            const Theron_V1_Level *source_level =
                &world.levels[stair_source->dungeon_id - 1]
                             [stair_source->level];
            assert((source_level->source_tiles[4][7] & 0x08u) != 0u &&
                   (source_level->source_tiles[1][9] & 0x08u) != 0u);
            assert(theron_v1_world_track02_runtime_tile(
                       &world, stair_source->dungeon_id,
                       stair_source->level, 7, 4, &runtime_tile_0) &&
                   theron_v1_world_track02_runtime_tile(
                       &world, stair_source->dungeon_id,
                       stair_source->level, 9, 1, &runtime_tile_1));
            assert((runtime_tile_0 & 0x08u) != 0u &&
                   (runtime_tile_1 & 0x08u) != 0u);
        }
        printf("  authentic stair party actuator is retained while "
               "unbound transition remains blocked: "
               "d=%d m=%d (%d,%d) ref=%04x index=%u raw=",
               stair_source->dungeon_id, stair_source->level,
               stair_source->x, stair_source->y, stair_source->source_ref,
               stair_source->source_index);
        for (unsigned int byte = 0; byte < stair_source->raw_size; ++byte)
            printf("%02x", stair_source->raw[byte]);
        printf(" OK\n");
    }

    {
        const Theron_V1_SourceObjectRecord *trigger_source = NULL;
        Theron_V1_Object *target = NULL;
        Theron_Actuator trigger;
        int trigger_direction = -1;
        uint8_t initial_state = 0u;
        uint8_t expected_state = 0u;
        uint8_t source_tile_before = 0u;
        uint64_t due_tick = 0u;
        for (int dungeon = 1; dungeon <= 7 && !trigger_source; ++dungeon) {
            theron_v1_world_init(&world);
            world.current_dungeon = dungeon;
            assert(theron_v1_track02_load_full_dungeon(
                       &world, dungeon, ud, ud_size, &result) == 0);
            bind_real_track02_party(
                &world, track02, track02_size, THERON_TRACK02_MD5_US_BIN);
            for (unsigned int i = 0;
                 i < world.source_object_count && !trigger_source; ++i) {
                const Theron_V1_SourceObjectRecord *source =
                    &world.source_objects[i];
                Theron_ActuatorPartyEvent gate;
                const Theron_V1_Level *level;
                if (source->category != THERON_CAT_ACTUATOR ||
                    source->raw_size != 8u ||
                    theron_v1_track02_actuator_decode(
                        source->raw, &trigger) != 0 ||
                    trigger.type != TQ_ACT_FLOOR_PARTY ||
                    trigger.local_effect || source->level < 0 ||
                    source->level >= THERON_MAX_LEVELS_PER_DUNGEON)
                    continue;
                level = &world.levels[dungeon - 1][source->level];
                if (trigger.target_x >= level->width ||
                    trigger.target_y >= level->height ||
                    (level->source_tiles[trigger.target_y]
                                        [trigger.target_x] >> 5) !=
                        THERON_TILE_TELEPORTER)
                    continue;
                target = NULL;
                for (int j = 0; j < world.object_count; ++j) {
                    Theron_V1_Object *candidate = &world.objects[j];
                    if (candidate->dungeon_id == dungeon &&
                        candidate->level == source->level &&
                        candidate->x == trigger.target_x &&
                        candidate->y == trigger.target_y &&
                        candidate->type == THERON_OBJTYPE_TELEPORTER &&
                        (candidate->flags & THERON_OBJ_F_TRACK02_COORD_LINK)) {
                        target = candidate;
                        break;
                    }
                }
                if (!target) continue;
                initial_state = target->state;
                expected_state = trigger.effect == TQ_ACT_EFFECT_SET ? 1u :
                    trigger.effect == TQ_ACT_EFFECT_CLEAR ? 0u :
                    trigger.effect == TQ_ACT_EFFECT_TOGGLE ?
                        (uint8_t)!initial_state : initial_state;
                if (expected_state == initial_state) continue;
                for (int direction = 0; direction < 4; ++direction) {
                    if (theron_v1_track02_actuator_evaluate_party_event(
                            &trigger, 1, 0, world.party.champion_count,
                            (unsigned int)direction, &gate) == 0 &&
                        gate.triggered) {
                        trigger_source = source;
                        trigger_direction = direction;
                        break;
                    }
                }
            }
        }
        assert(trigger_source != NULL && target != NULL &&
               trigger_direction >= 0);
        {
            static const uint8_t expected_trigger_raw[8] = {
                0xfe, 0xff, 0x03, 0x00, 0x40, 0x07, 0x40, 0x68
            };
            assert(trigger_source->dungeon_id == 4 &&
                   trigger_source->level == 1 && trigger_source->x == 0 &&
                   trigger_source->y == 21 &&
                   trigger_source->source_ref == 0x0cd6u &&
                   trigger_source->source_index == 214u &&
                   trigger.target_x == 1u && trigger.target_y == 13u &&
                   trigger.effect == TQ_ACT_EFFECT_SET &&
                   trigger.delay == 14u && initial_state == 0u &&
                   expected_state == 1u &&
                   memcmp(trigger_source->raw, expected_trigger_raw,
                          sizeof(expected_trigger_raw)) == 0);
        }
        source_tile_before = world.levels[trigger_source->dungeon_id - 1]
                                         [trigger_source->level]
                                         .source_tiles[trigger.target_y]
                                                      [trigger.target_x];
        assert(theron_v1_world_queue_track02_party_events(
                   &world, trigger_source->level, trigger_source->x,
                   trigger_source->y, 1, 0,
                   (unsigned int)trigger_direction) > 0);
        for (unsigned int i = 0;
             i < world.source_actuator_event_count; ++i) {
            if (world.source_actuator_events[i].source_ref ==
                    trigger_source->source_ref &&
                world.source_actuator_events[i].source_index ==
                    trigger_source->source_index) {
                due_tick = world.source_actuator_events[i].due_tick;
                break;
            }
        }
        assert(due_tick >= world.world_tick);
        while (world.world_tick + 1u < due_tick)
            theron_v1_world_tick(&world);
        assert(target->state == initial_state);
        theron_v1_world_tick(&world);
        assert(world.world_tick == due_tick);
        assert(target->state == expected_state);
        assert(world.levels[trigger_source->dungeon_id - 1]
                           [trigger_source->level]
                           .source_tiles[trigger.target_y][trigger.target_x] ==
               source_tile_before);
        for (unsigned int i = 0;
             i < world.source_actuator_event_count; ++i)
            assert(world.source_actuator_events[i].source_ref !=
                       trigger_source->source_ref ||
                   world.source_actuator_events[i].source_index !=
                       trigger_source->source_index);
        printf("  authentic delayed teleporter SET dispatch preserves raw "
               "tile OK\n");
    }

    {
        const Theron_V1_SourceObjectRecord *trigger_source = NULL;
        const Theron_V1_SourceObjectRecord *door_source = NULL;
        Theron_V1_Object *source_actuator = NULL;
        Theron_V1_Object *door = NULL;
        Theron_Actuator trigger;
        int trigger_direction = -1;
        uint64_t due_tick = 0u;
        uint8_t source_tile_before = 0u;
        uint16_t valid_source_ref = 0u;
        uint16_t valid_source_next_ref = 0u;
        uint16_t valid_source_index = 0u;
        uint8_t valid_source_position = 0u;
        uint8_t valid_source_raw_size = 0u;
        uint8_t valid_source_raw_last = 0u;
        uint8_t valid_source_raw_last_index = 0u;
        uint8_t valid_source_origin = 0u;
        uint8_t valid_source_category = 0u;
        uint8_t valid_source_level = 0u;
        uint8_t valid_source_dungeon = 0u;
        uint8_t valid_source_x = 0u;
        uint8_t valid_source_y = 0u;
        uint8_t valid_actuator_raw_first = 0u;
        int valid_dungeon_id = 0;
        int valid_level = 0;
        int valid_x = 0;
        int valid_y = 0;
        for (int dungeon = 1; dungeon <= 7 && !trigger_source; ++dungeon) {
            theron_v1_world_init(&world);
            world.current_dungeon = dungeon;
            assert(theron_v1_track02_load_full_dungeon(
                       &world, dungeon, ud, ud_size, &result) == 0);
            bind_real_track02_party(
                &world, track02, track02_size, THERON_TRACK02_MD5_US_BIN);
            for (unsigned int i = 0;
                 i < world.source_object_count && !trigger_source; ++i) {
                const Theron_V1_SourceObjectRecord *source =
                    &world.source_objects[i];
                Theron_ActuatorPartyEvent gate;
                const Theron_V1_Level *level;
                if (source->category != THERON_CAT_ACTUATOR ||
                    source->raw_size != 8u ||
                    theron_v1_track02_actuator_decode(
                        source->raw, &trigger) != 0 ||
                    trigger.type != TQ_ACT_FLOOR_PARTY ||
                    trigger.local_effect ||
                    (trigger.effect != TQ_ACT_EFFECT_CLEAR &&
                     trigger.effect != TQ_ACT_EFFECT_TOGGLE))
                    continue;
                level = &world.levels[dungeon - 1][source->level];
                if (trigger.target_x >= level->width ||
                    trigger.target_y >= level->height ||
                    (level->source_tiles[trigger.target_y]
                                        [trigger.target_x] >> 5) !=
                        THERON_TILE_DOOR)
                    continue;
                door = NULL;
                for (int j = 0; j < world.object_count; ++j) {
                    Theron_V1_Object *candidate = &world.objects[j];
                    if (candidate->dungeon_id == dungeon &&
                        candidate->level == source->level &&
                        candidate->x == trigger.target_x &&
                        candidate->y == trigger.target_y &&
                        candidate->type == THERON_OBJTYPE_DOOR &&
                        candidate->source_category == THERON_CAT_DOOR) {
                        door = candidate;
                        break;
                    }
                }
                if (!door || door->state != THERON_DOOR_STATE_CLOSED)
                    continue;
                for (int direction = 0; direction < 4; ++direction) {
                    if (theron_v1_track02_actuator_evaluate_party_event(
                            &trigger, 1, 0, world.party.champion_count,
                            (unsigned int)direction, &gate) == 0 &&
                        gate.triggered) {
                        unsigned int triggered_at_source = 0u;
                        for (unsigned int k = 0;
                             k < world.source_object_count; ++k) {
                            const Theron_V1_SourceObjectRecord *peer =
                                &world.source_objects[k];
                            Theron_Actuator peer_actuator;
                            Theron_ActuatorPartyEvent peer_gate;
                            if (peer->dungeon_id != dungeon ||
                                peer->level != source->level ||
                                peer->x != source->x || peer->y != source->y ||
                                peer->category != THERON_CAT_ACTUATOR ||
                                peer->raw_size != 8u ||
                                theron_v1_track02_actuator_decode(
                                    peer->raw, &peer_actuator) != 0 ||
                                peer_actuator.type != TQ_ACT_FLOOR_PARTY ||
                                theron_v1_track02_actuator_evaluate_party_event(
                                    &peer_actuator, 1, 0,
                                    world.party.champion_count,
                                    (unsigned int)direction, &peer_gate) != 0)
                                continue;
                            triggered_at_source += peer_gate.triggered != 0u;
                        }
                        if (triggered_at_source != 1u) continue;
                        trigger_source = source;
                        trigger_direction = direction;
                        break;
                    }
                }
            }
        }
        assert(trigger_source != NULL && door != NULL &&
               trigger_direction >= 0);
        for (unsigned int i = 0; i < world.source_object_count; ++i) {
            const Theron_V1_SourceObjectRecord *source =
                &world.source_objects[i];
            if (source->category == THERON_CAT_DOOR &&
                source->dungeon_id == trigger_source->dungeon_id &&
                source->level == trigger_source->level &&
                source->x == trigger.target_x &&
                source->y == trigger.target_y &&
                source->source_ref == door->source_ref &&
                source->source_index == door->source_index) {
                door_source = source;
                break;
            }
        }
        assert(door_source != NULL);
        for (int i = 0; i < world.object_count; ++i) {
            Theron_V1_Object *candidate = &world.objects[i];
            if (candidate->type == THERON_OBJTYPE_SOURCE_ACTUATOR &&
                candidate->dungeon_id == trigger_source->dungeon_id &&
                candidate->level == trigger_source->level &&
                candidate->x == trigger_source->x &&
                candidate->y == trigger_source->y &&
                candidate->source_ref == trigger_source->source_ref &&
                candidate->source_index == trigger_source->source_index) {
                source_actuator = candidate;
                break;
            }
        }
        assert(source_actuator != NULL &&
               source_actuator->source_origin_valid == 1u &&
               source_actuator->source_raw_size == trigger_source->raw_size &&
               memcmp(source_actuator->source_raw, trigger_source->raw,
                      trigger_source->raw_size) == 0);
        valid_actuator_raw_first = source_actuator->source_raw[0];
        {
            static const uint8_t expected_trigger_raw[8] = {
                0xfe, 0xff, 0x03, 0x00, 0xd0, 0x00, 0x80, 0x18
            };
            assert(trigger_source->dungeon_id == 2 &&
                   trigger_source->level == 6 && trigger_source->x == 1 &&
                   trigger_source->y == 0 &&
                   trigger_source->source_ref == 0x0c04u &&
                   trigger_source->source_index == 4u &&
                   trigger.target_x == 2u && trigger.target_y == 3u &&
                   trigger.effect == TQ_ACT_EFFECT_TOGGLE &&
                   trigger.delay == 1u &&
                   memcmp(trigger_source->raw, expected_trigger_raw,
                          sizeof(expected_trigger_raw)) == 0);
        }
        source_tile_before = world.levels[trigger_source->dungeon_id - 1]
                                         [trigger_source->level]
                                         .source_tiles[trigger.target_y]
                                                      [trigger.target_x];
        assert(door->source_origin_valid == 1u &&
               door_source->raw_size > 0u &&
               door->source_raw_size == door_source->raw_size &&
               door->source_ref == door_source->source_ref &&
               door->source_next_ref == door_source->next_ref &&
               door->source_index == door_source->source_index &&
               door->source_category == door_source->category &&
               door->source_position == door_source->position &&
               door->source_dungeon == door_source->dungeon_id &&
               door->source_level == door_source->level &&
               door->source_x == door_source->x &&
               door->source_y == door_source->y &&
               memcmp(door->source_raw, door_source->raw,
                      door_source->raw_size) == 0);
        valid_source_ref = door->source_ref;
        valid_source_next_ref = door->source_next_ref;
        valid_source_index = door->source_index;
        valid_source_position = door->source_position;
        valid_source_raw_size = door->source_raw_size;
        valid_source_raw_last_index = (uint8_t)(door_source->raw_size - 1u);
        valid_source_raw_last =
            door->source_raw[valid_source_raw_last_index];
        valid_source_origin = door->source_origin_valid;
        valid_source_category = door->source_category;
        valid_source_level = door->source_level;
        valid_source_dungeon = door->source_dungeon;
        valid_source_x = door->source_x;
        valid_source_y = door->source_y;
        valid_dungeon_id = door->dungeon_id;
        valid_level = door->level;
        valid_x = door->x;
        valid_y = door->y;
        assert(theron_v1_world_queue_track02_party_events(
                   &world, trigger_source->level, trigger_source->x,
                   trigger_source->y, 1, 0,
                   (unsigned int)trigger_direction) > 0);
        for (unsigned int i = 0;
             i < world.source_actuator_event_count; ++i) {
            if (world.source_actuator_events[i].source_ref ==
                    trigger_source->source_ref &&
                world.source_actuator_events[i].source_index ==
                    trigger_source->source_index) {
                due_tick = world.source_actuator_events[i].due_tick;
                break;
            }
        }
        while (world.world_tick + 1u < due_tick)
            theron_v1_world_tick(&world);

        for (unsigned int mutation = 0u; mutation < 16u; ++mutation) {
            switch (mutation) {
            case 0u: door->source_ref ^= 1u; break;
            case 1u: door->source_next_ref ^= 1u; break;
            case 2u: door->source_index ^= 1u; break;
            case 3u:
                door->source_raw[valid_source_raw_last_index] ^= 1u;
                break;
            case 4u: door->source_origin_valid = 0u; break;
            case 5u: door->source_category = THERON_CAT_TELEPORTER; break;
            case 6u: door->source_dungeon ^= 1u; break;
            case 7u: door->source_x ^= 1u; break;
            case 8u: door->source_level ^= 1u; break;
            case 9u: door->source_y ^= 1u; break;
            case 10u: door->source_position ^= 1u; break;
            case 11u: door->source_raw_size ^= 1u; break;
            case 12u: door->dungeon_id ^= 1; break;
            case 13u: door->level ^= 1; break;
            case 14u: door->x ^= 1; break;
            default: door->y ^= 1; break;
            }
            theron_v1_world_tick(&world);
            assert(door->state == THERON_DOOR_STATE_CLOSED);
            {
                int event_pending = 0;
                for (unsigned int i = 0;
                     i < world.source_actuator_event_count; ++i) {
                    if (world.source_actuator_events[i].source_ref ==
                            trigger_source->source_ref &&
                        world.source_actuator_events[i].source_index ==
                            trigger_source->source_index) {
                        event_pending = 1;
                        break;
                    }
                }
                assert(event_pending);
            }
            door->source_ref = valid_source_ref;
            door->source_next_ref = valid_source_next_ref;
            door->source_index = valid_source_index;
            door->source_position = valid_source_position;
            door->source_raw_size = valid_source_raw_size;
            door->source_raw[valid_source_raw_last_index] =
                valid_source_raw_last;
            door->source_origin_valid = valid_source_origin;
            door->source_category = valid_source_category;
            door->source_level = valid_source_level;
            door->source_dungeon = valid_source_dungeon;
            door->source_x = valid_source_x;
            door->source_y = valid_source_y;
            door->dungeon_id = valid_dungeon_id;
            door->level = valid_level;
            door->x = valid_x;
            door->y = valid_y;
        }
        assert(door->state == THERON_DOOR_STATE_CLOSED);
        source_actuator->source_raw[0] ^= 1u;
        theron_v1_world_tick(&world);
        assert(door->state == THERON_DOOR_STATE_CLOSED);
        {
            int event_pending = 0;
            for (unsigned int i = 0;
                 i < world.source_actuator_event_count; ++i) {
                if (world.source_actuator_events[i].source_ref ==
                        trigger_source->source_ref &&
                    world.source_actuator_events[i].source_index ==
                        trigger_source->source_index) {
                    event_pending = 1;
                    break;
                }
            }
            assert(event_pending);
        }
        source_actuator->source_raw[0] = valid_actuator_raw_first;
        for (int frame = 1; frame <= 4; ++frame) {
            theron_v1_world_tick(&world);
            assert(door->state == frame);
        }
        assert(door->state == THERON_DOOR_STATE_OPEN);
        assert(world.levels[trigger_source->dungeon_id - 1]
                           [trigger_source->level]
                           .source_tiles[trigger.target_y][trigger.target_x] ==
               source_tile_before);
        for (unsigned int i = 0;
             i < world.source_actuator_event_count; ++i)
            assert(world.source_actuator_events[i].source_ref !=
                       trigger_source->source_ref ||
                   world.source_actuator_events[i].source_index !=
                       trigger_source->source_index);
        printf("  authentic delayed door TOGGLE rejects sixteen altered target "
               "fields and mutated actuator provenance, then animates for "
               "four ticks OK\n");
    }

    {
        const Theron_V1_SourceObjectRecord *trigger_source = NULL;
        Theron_Actuator trigger;
        int trigger_direction = -1;
        uint8_t source_tile = 0u;
        uint8_t expected_tile = 0u;
        uint8_t runtime_tile = 0u;
        uint64_t due_tick = 0u;
        for (int dungeon = 1; dungeon <= 7 && !trigger_source; ++dungeon) {
            theron_v1_world_init(&world);
            world.current_dungeon = dungeon;
            assert(theron_v1_track02_load_full_dungeon(
                       &world, dungeon, ud, ud_size, &result) == 0);
            bind_real_track02_party(
                &world, track02, track02_size, THERON_TRACK02_MD5_US_BIN);
            for (unsigned int i = 0;
                 i < world.source_object_count && !trigger_source; ++i) {
                const Theron_V1_SourceObjectRecord *source =
                    &world.source_objects[i];
                Theron_ActuatorPartyEvent gate;
                const Theron_V1_Level *level;
                if (source->category != THERON_CAT_ACTUATOR ||
                    source->raw_size != 8u ||
                    theron_v1_track02_actuator_decode(
                        source->raw, &trigger) != 0 ||
                    trigger.type != TQ_ACT_FLOOR_PARTY ||
                    trigger.local_effect)
                    continue;
                level = &world.levels[dungeon - 1][source->level];
                if (trigger.target_x >= level->width ||
                    trigger.target_y >= level->height)
                    continue;
                source_tile =
                    level->source_tiles[trigger.target_y][trigger.target_x];
                if ((source_tile >> 5) != THERON_TILE_FAKEWALL)
                    continue;
                expected_tile = source_tile;
                if (trigger.effect == TQ_ACT_EFFECT_SET)
                    expected_tile |= 0x04u;
                else if (trigger.effect == TQ_ACT_EFFECT_CLEAR)
                    expected_tile &= (uint8_t)~0x04u;
                else if (trigger.effect == TQ_ACT_EFFECT_TOGGLE)
                    expected_tile ^= 0x04u;
                if (expected_tile == source_tile) continue;
                for (int direction = 0; direction < 4; ++direction) {
                    if (theron_v1_track02_actuator_evaluate_party_event(
                            &trigger, 1, 0, world.party.champion_count,
                            (unsigned int)direction, &gate) == 0 &&
                        gate.triggered) {
                        trigger_source = source;
                        trigger_direction = direction;
                        break;
                    }
                }
            }
        }
        assert(trigger_source != NULL && trigger_direction >= 0);
        {
            static const uint8_t expected_trigger_raw[8] = {
                0xfe, 0xff, 0x03, 0x00, 0x90, 0x00, 0x40, 0x68
            };
            assert(trigger_source->dungeon_id == 4 &&
                   trigger_source->level == 2 && trigger_source->x == 0 &&
                   trigger_source->y == 1 &&
                   trigger_source->source_ref == 0x0c9bu &&
                   trigger_source->source_index == 155u &&
                   trigger.target_x == 1u && trigger.target_y == 13u &&
                   trigger.effect == TQ_ACT_EFFECT_TOGGLE &&
                   trigger.delay == 1u && source_tile == 0xc0u &&
                   expected_tile == 0xc4u &&
                   memcmp(trigger_source->raw, expected_trigger_raw,
                          sizeof(expected_trigger_raw)) == 0);
        }
        assert(theron_v1_world_queue_track02_party_events(
                   &world, trigger_source->level, trigger_source->x,
                   trigger_source->y, 1, 0,
                   (unsigned int)trigger_direction) > 0);
        for (unsigned int i = 0;
             i < world.source_actuator_event_count; ++i) {
            if (world.source_actuator_events[i].source_ref ==
                    trigger_source->source_ref &&
                world.source_actuator_events[i].source_index ==
                    trigger_source->source_index) {
                due_tick = world.source_actuator_events[i].due_tick;
                break;
            }
        }
        while (world.world_tick + 1u < due_tick)
            theron_v1_world_tick(&world);
        assert(theron_v1_world_track02_runtime_tile(
                   &world, trigger_source->dungeon_id, trigger_source->level,
                   trigger.target_x, trigger.target_y, &runtime_tile) &&
               runtime_tile == source_tile);
        theron_v1_world_tick(&world);
        assert(theron_v1_world_track02_runtime_tile(
                   &world, trigger_source->dungeon_id, trigger_source->level,
                   trigger.target_x, trigger.target_y, &runtime_tile) &&
               runtime_tile == expected_tile);
        assert(world.levels[trigger_source->dungeon_id - 1]
                           [trigger_source->level]
                           .source_tiles[trigger.target_y][trigger.target_x] ==
               source_tile);
        {
            const size_t save_size = theron_v1_world_serialize_size(&world);
            uint8_t *save = (uint8_t *)malloc(save_size);
            Theron_V1_World *restored =
                (Theron_V1_World *)malloc(sizeof(*restored));
            uint8_t restored_tile = 0u;
            assert(save != NULL && restored != NULL && save_size > 0u);
            assert(theron_v1_world_serialize(
                       &world, save, save_size) == save_size);
            *restored = world;
            restored->source_square_state_count = 0u;
            memset(restored->source_square_states, 0,
                   sizeof(restored->source_square_states));
            assert(theron_v1_world_deserialize(
                       restored, save, save_size) == 0);
            assert(theron_v1_world_track02_runtime_tile(
                       restored, trigger_source->dungeon_id,
                       trigger_source->level, trigger.target_x,
                       trigger.target_y, &restored_tile) &&
                   restored_tile == expected_tile);
            free(restored);
            free(save);
        }
        world.current_level = trigger_source->level;
        assert(theron_v1_world_get_square(
                   &world, trigger.target_x, trigger.target_y) ==
               ((expected_tile & 0x04u) ? THERON_SQUARE_FLOOR :
                                          THERON_SQUARE_SECRET));
        for (unsigned int i = 0;
             i < world.source_actuator_event_count; ++i)
            assert(world.source_actuator_events[i].source_ref !=
                       trigger_source->source_ref ||
                   world.source_actuator_events[i].source_index !=
                       trigger_source->source_index);
        assert(world.source_square_state_count == 1u);
        assert(theron_v1_track02_load_full_dungeon(
                   &world, 4, ud, ud_size, &result) == 0);
        assert(world.source_square_state_count == 0u);
        assert(theron_v1_world_track02_runtime_tile(
                   &world, 4, 2, 1, 13, &runtime_tile) &&
               runtime_tile == 0xc0u);
        printf("  authentic delayed fakewall TOGGLE opens passage and "
               "preserves raw tile across save/reload OK\n");
    }

    {
        const Theron_V1_SourceObjectRecord *trigger_source = NULL;
        Theron_Actuator trigger;
        int trigger_direction = -1;
        uint8_t source_tile = 0u;
        uint8_t runtime_tile = 0u;
        uint64_t due_tick = 0u;
        int pit_event_pending = 0;
        for (int dungeon = 1; dungeon <= 7 && !trigger_source; ++dungeon) {
            theron_v1_world_init(&world);
            world.current_dungeon = dungeon;
            assert(theron_v1_track02_load_full_dungeon(
                       &world, dungeon, ud, ud_size, &result) == 0);
            bind_real_track02_party(
                &world, track02, track02_size, THERON_TRACK02_MD5_US_BIN);
            for (unsigned int i = 0;
                 i < world.source_object_count && !trigger_source; ++i) {
                const Theron_V1_SourceObjectRecord *source =
                    &world.source_objects[i];
                Theron_ActuatorPartyEvent gate;
                const Theron_V1_Level *level;
                if (source->category != THERON_CAT_ACTUATOR ||
                    source->raw_size != 8u ||
                    theron_v1_track02_actuator_decode(
                        source->raw, &trigger) != 0 ||
                    trigger.type != TQ_ACT_FLOOR_PARTY ||
                    trigger.local_effect || source->level != 1 ||
                    trigger.target_x != 2u || trigger.target_y != 16u ||
                    trigger.effect != TQ_ACT_EFFECT_CLEAR ||
                    trigger.delay != 15u)
                    continue;
                level = &world.levels[dungeon - 1][source->level];
                if (trigger.target_x >= level->width ||
                    trigger.target_y >= level->height)
                    continue;
                source_tile =
                    level->source_tiles[trigger.target_y][trigger.target_x];
                if ((source_tile >> 5) != THERON_TILE_PIT)
                    continue;
                for (int direction = 0; direction < 4; ++direction) {
                    if (theron_v1_track02_actuator_evaluate_party_event(
                            &trigger, 1, 0, world.party.champion_count,
                            (unsigned int)direction, &gate) == 0 &&
                        gate.triggered) {
                        trigger_source = source;
                        trigger_direction = direction;
                        break;
                    }
                }
            }
        }
        assert(trigger_source != NULL && trigger_direction >= 0);
        {
            static const uint8_t expected_trigger_raw[8] = {
                0xeb, 0x0c, 0x03, 0x00, 0xc8, 0x07, 0x80, 0x80
            };
            assert(trigger_source->dungeon_id == 4 &&
                   trigger_source->level == 1 && trigger_source->x == 2 &&
                   trigger_source->y == 1 &&
                   trigger_source->source_ref == 0x0ceau &&
                   trigger_source->source_index == 234u &&
                   trigger.target_x == 2u && trigger.target_y == 16u &&
                   trigger.effect == TQ_ACT_EFFECT_CLEAR &&
                   trigger.delay == 15u && source_tile == 0x48u &&
                   memcmp(trigger_source->raw, expected_trigger_raw,
                          sizeof(expected_trigger_raw)) == 0);
        }
        assert(theron_v1_world_queue_track02_party_events(
                   &world, trigger_source->level, trigger_source->x,
                   trigger_source->y, 1, 0,
                   (unsigned int)trigger_direction) > 0);
        for (unsigned int i = 0;
             i < world.source_actuator_event_count; ++i) {
            if (world.source_actuator_events[i].source_ref ==
                    trigger_source->source_ref &&
                world.source_actuator_events[i].source_index ==
                    trigger_source->source_index) {
                due_tick = world.source_actuator_events[i].due_tick;
                break;
            }
        }
        while (world.world_tick + 1u < due_tick)
            theron_v1_world_tick(&world);
        assert(theron_v1_world_track02_runtime_tile(
                   &world, trigger_source->dungeon_id, trigger_source->level,
                   trigger.target_x, trigger.target_y, &runtime_tile) &&
               runtime_tile == source_tile);
        theron_v1_world_tick(&world);
        assert(theron_v1_world_track02_runtime_tile(
                   &world, trigger_source->dungeon_id, trigger_source->level,
                   trigger.target_x, trigger.target_y, &runtime_tile) &&
               runtime_tile == source_tile);
        assert(world.levels[trigger_source->dungeon_id - 1]
                           [trigger_source->level]
                           .source_tiles[trigger.target_y][trigger.target_x] ==
               source_tile);
        for (unsigned int i = 0u;
             i < world.source_actuator_event_count; ++i) {
            if (world.source_actuator_events[i].source_ref ==
                    trigger_source->source_ref &&
                world.source_actuator_events[i].source_index ==
                    trigger_source->source_index)
                pit_event_pending = 1;
        }
        assert(pit_event_pending);
        world.current_level = trigger_source->level;
        {
            int approach_found = 0;
            const Theron_V1_Level *level =
                &world.levels[trigger_source->dungeon_id - 1]
                             [trigger_source->level];
            for (int direction = 0; direction < 4; ++direction) {
                const int old_x =
                    trigger.target_x - g_theron_dir_dx[direction];
                const int old_y =
                    trigger.target_y - g_theron_dir_dy[direction];
                if (old_x < 0 || old_x >= level->width || old_y < 0 ||
                    old_y >= level->height)
                    continue;
                world.party.leader_x = old_x;
                world.party.leader_y = old_y;
                world.party.levitating = 0;
                assert(theron_v1_get_move_result(&world, direction) ==
                       THERON_MOVE_BLOCKED);
                assert(theron_v1_move_party(&world, direction) ==
                       THERON_MOVE_BLOCKED);
                assert(world.party.leader_x == old_x &&
                       world.party.leader_y == old_y);
                world.party.levitating = 1;
                assert(theron_v1_get_move_result(&world, direction) ==
                       THERON_MOVE_BLOCKED);
                assert(theron_v1_move_party(&world, direction) ==
                       THERON_MOVE_BLOCKED);
                assert(world.party.leader_x == old_x &&
                       world.party.leader_y == old_y);
                approach_found = 1;
                break;
            }
            assert(approach_found);
        }
        world.party.levitating = 0;
        memset(world.source_actuator_events, 0,
               sizeof(world.source_actuator_events));
        world.source_actuator_event_count = 0u;
        printf("  authentic delayed actuator targeting pit remains unresolved "
               "without mutating tile or party OK\n");
    }

    {
        const Theron_V1_SourceObjectRecord *trigger_source = NULL;
        const Theron_V1_SourceObjectRecord *text_target = NULL;
        Theron_Actuator trigger;
        int trigger_direction = -1;
        int trigger_is_addition = -1;
        int trigger_party_square = -1;
        uint16_t source_word = 0u;
        uint16_t expected_word = 0u;
        uint16_t runtime_word = 0u;
        uint64_t due_tick = 0u;
        for (int dungeon = 1; dungeon <= 7 && !trigger_source; ++dungeon) {
            theron_v1_world_init(&world);
            world.current_dungeon = dungeon;
            assert(theron_v1_track02_load_full_dungeon(
                       &world, dungeon, ud, ud_size, &result) == 0);
            bind_real_track02_party(
                &world, track02, track02_size, THERON_TRACK02_MD5_US_BIN);
            for (unsigned int i = 0;
                 i < world.source_object_count && !trigger_source; ++i) {
                const Theron_V1_SourceObjectRecord *source =
                    &world.source_objects[i];
                Theron_ActuatorPartyEvent gate;
                const Theron_V1_Level *level;
                unsigned int text_count = 0u;
                int unsupported = 0;
                if (source->category != THERON_CAT_ACTUATOR ||
                    source->raw_size != 8u ||
                    theron_v1_track02_actuator_decode(
                        source->raw, &trigger) != 0 ||
                    trigger.type != TQ_ACT_FLOOR_PARTY ||
                    trigger.local_effect)
                    continue;
                level = &world.levels[dungeon - 1][source->level];
                if (trigger.target_x >= level->width ||
                    trigger.target_y >= level->height ||
                    (level->source_tiles[trigger.target_y]
                                        [trigger.target_x] >> 5) !=
                        THERON_TILE_OPEN)
                    continue;
                text_target = NULL;
                for (unsigned int j = 0;
                     j < world.source_object_count; ++j) {
                    const Theron_V1_SourceObjectRecord *target =
                        &world.source_objects[j];
                    Theron_Actuator target_actuator;
                    if (target->dungeon_id != dungeon ||
                        target->level != source->level ||
                        target->x != trigger.target_x ||
                        target->y != trigger.target_y)
                        continue;
                    if (target->category == THERON_CAT_TEXT) {
                        text_target = target;
                        ++text_count;
                    } else if (target->category == THERON_CAT_ACTUATOR &&
                               target->raw_size == 8u &&
                               theron_v1_track02_actuator_decode(
                                   target->raw, &target_actuator) == 0 &&
                               target_actuator.type ==
                                   TQ_ACT_FLOOR_MONSTER_GEN) {
                        unsupported = 1;
                    }
                }
                if (text_count != 1u || unsupported || !text_target ||
                    !theron_v1_world_track02_runtime_object_word(
                        &world, text_target, &source_word))
                    continue;
                for (int context = 0; context < 4 && !trigger_source;
                     ++context) {
                    const int is_addition = context == 0 || context == 3;
                    const int party_square = context >= 2;
                    for (int direction = 0; direction < 4; ++direction) {
                        if (theron_v1_track02_actuator_evaluate_party_event(
                                &trigger, is_addition, party_square,
                                world.party.champion_count,
                                (unsigned int)direction, &gate) != 0 ||
                            !gate.triggered)
                            continue;
                        expected_word = source_word;
                        if (gate.resolved_effect == TQ_ACT_EFFECT_SET)
                            expected_word |= 0x0001u;
                        else if (gate.resolved_effect == TQ_ACT_EFFECT_CLEAR)
                            expected_word &= (uint16_t)~0x0001u;
                        else if (gate.resolved_effect ==
                                 TQ_ACT_EFFECT_TOGGLE)
                            expected_word ^= 0x0001u;
                        trigger_source = source;
                        trigger_direction = direction;
                        trigger_is_addition = is_addition;
                        trigger_party_square = party_square;
                        break;
                    }
                }
            }
        }
        assert(trigger_source != NULL && text_target != NULL &&
               trigger_direction >= 0 && trigger_is_addition >= 0 &&
               trigger_party_square >= 0);
        {
            static const uint8_t expected_trigger_raw[8] = {
                0xfe, 0xff, 0x03, 0x00, 0x00, 0x00, 0x40, 0x48
            };
            static const uint8_t expected_text_raw[4] = {
                0xfe, 0xff, 0x09, 0x02
            };
            assert(trigger_source->dungeon_id == 4 &&
                   trigger_source->level == 1 && trigger_source->x == 6 &&
                   trigger_source->y == 11 &&
                   trigger_source->source_ref == 0x0c41u &&
                   trigger_source->source_index == 65u &&
                   trigger.target_x == 1u && trigger.target_y == 9u &&
                   trigger.effect == TQ_ACT_EFFECT_SET &&
                   trigger.delay == 0u && trigger_is_addition == 1 &&
                   trigger_party_square == 0 && source_word == 0x0209u &&
                   expected_word == source_word &&
                   memcmp(trigger_source->raw, expected_trigger_raw,
                          sizeof(expected_trigger_raw)) == 0 &&
                   text_target->source_ref == 0x0803u &&
                   text_target->source_index == 3u &&
                   memcmp(text_target->raw, expected_text_raw,
                          sizeof(expected_text_raw)) == 0);
        }
        assert(theron_v1_world_queue_track02_party_events(
                   &world, trigger_source->level, trigger_source->x,
                   trigger_source->y, trigger_is_addition,
                   trigger_party_square,
                   (unsigned int)trigger_direction) > 0);
        for (unsigned int i = 0;
             i < world.source_actuator_event_count; ++i) {
            if (world.source_actuator_events[i].source_ref ==
                    trigger_source->source_ref &&
                world.source_actuator_events[i].source_index ==
                    trigger_source->source_index) {
                due_tick = world.source_actuator_events[i].due_tick;
                break;
            }
        }
        while (world.world_tick + 1u < due_tick)
            theron_v1_world_tick(&world);
        assert(theron_v1_world_track02_runtime_object_word(
                   &world, text_target, &runtime_word) &&
               runtime_word == source_word);
        theron_v1_world_tick(&world);
        assert(theron_v1_world_track02_runtime_object_word(
                   &world, text_target, &runtime_word) &&
               runtime_word == expected_word);
        assert(((uint16_t)text_target->raw[2] |
                ((uint16_t)text_target->raw[3] << 8)) == source_word);
        assert(world.source_object_state_count == 0u);
        for (unsigned int i = 0;
             i < world.source_actuator_event_count; ++i)
            assert(world.source_actuator_events[i].source_ref !=
                       trigger_source->source_ref ||
                   world.source_actuator_events[i].source_index !=
                       trigger_source->source_index);
        printf("  authentic corridor text SET is idempotent and preserves "
               "raw Visible bit OK\n");
    }

    {
        const Theron_V1_SourceObjectRecord *trigger_source = NULL;
        const Theron_V1_SourceObjectRecord *gate_target = NULL;
        Theron_Actuator trigger;
        int trigger_direction = -1;
        int trigger_is_addition = -1;
        int trigger_party_square = -1;
        uint16_t source_gate_word = 0u;
        uint16_t runtime_gate_word = 0u;
        uint64_t due_tick = 0u;
        for (int dungeon = 1; dungeon <= 7 && !trigger_source; ++dungeon) {
            theron_v1_world_init(&world);
            world.current_dungeon = dungeon;
            assert(theron_v1_track02_load_full_dungeon(
                       &world, dungeon, ud, ud_size, &result) == 0);
            bind_real_track02_party(
                &world, track02, track02_size, THERON_TRACK02_MD5_US_BIN);
            for (unsigned int i = 0;
                 i < world.source_object_count && !trigger_source; ++i) {
                const Theron_V1_SourceObjectRecord *source =
                    &world.source_objects[i];
                Theron_ActuatorPartyEvent gate_event;
                const Theron_V1_Level *level;
                unsigned int gate_count = 0u;
                int unsupported = 0;
                if (source->category != THERON_CAT_ACTUATOR ||
                    source->raw_size != 8u ||
                    theron_v1_track02_actuator_decode(
                        source->raw, &trigger) != 0 ||
                    trigger.type != TQ_ACT_FLOOR_PARTY ||
                    trigger.local_effect)
                    continue;
                level = &world.levels[dungeon - 1][source->level];
                if (trigger.target_x >= level->width ||
                    trigger.target_y >= level->height ||
                    (level->source_tiles[trigger.target_y]
                                        [trigger.target_x] >> 5) !=
                        THERON_TILE_WALL)
                    continue;
                gate_target = NULL;
                for (unsigned int j = 0;
                     j < world.source_object_count; ++j) {
                    const Theron_V1_SourceObjectRecord *target =
                        &world.source_objects[j];
                    Theron_Actuator target_actuator;
                    if (target->dungeon_id != dungeon ||
                        target->level != source->level ||
                        target->x != trigger.target_x ||
                        target->y != trigger.target_y)
                        continue;
                    if (target->category == THERON_CAT_TEXT &&
                        target->position == trigger.target_facing)
                        unsupported = 1;
                    if (target->category != THERON_CAT_ACTUATOR ||
                        target->raw_size != 8u ||
                        theron_v1_track02_actuator_decode(
                            target->raw, &target_actuator) != 0)
                        continue;
                    if (target_actuator.type == TQ_ACT_WALL_TRIGGER) {
                        gate_target = target;
                        ++gate_count;
                    } else if (target_actuator.type == 6u ||
                               target_actuator.type == 7u ||
                               target_actuator.type == 8u ||
                               target_actuator.type == 9u ||
                               target_actuator.type == 10u ||
                               target_actuator.type == 14u ||
                               target_actuator.type == 15u ||
                               target_actuator.type == 18u) {
                        unsupported = 1;
                    }
                }
                if (gate_count != 1u || unsupported || !gate_target ||
                    !theron_v1_world_track02_runtime_object_word(
                        &world, gate_target, &source_gate_word))
                    continue;
                for (int addition = 0; addition <= 1 && !trigger_source;
                     ++addition) {
                    for (int already = 0; already <= 1 && !trigger_source;
                         ++already) {
                        for (int direction = 0; direction < 4; ++direction) {
                            Theron_Actuator gate;
                            uint16_t data;
                            uint16_t bit;
                            int trigger_set;
                            int gate_triggers;
                            if (theron_v1_track02_actuator_evaluate_party_event(
                                    &trigger, addition, already,
                                    world.party.champion_count,
                                    (unsigned int)direction, &gate_event) != 0 ||
                                !gate_event.triggered ||
                                theron_v1_track02_actuator_decode(
                                    gate_target->raw, &gate) != 0)
                                continue;
                            data = (source_gate_word >> 7) & 0x01ffu;
                            bit = (uint16_t)(1u <<
                                (trigger.target_facing & 3u));
                            if (gate_event.resolved_effect ==
                                    TQ_ACT_EFFECT_TOGGLE)
                                data ^= bit;
                            else if (gate_event.resolved_effect ==
                                     TQ_ACT_EFFECT_SET)
                                data |= bit;
                            else if (gate_event.resolved_effect ==
                                     TQ_ACT_EFFECT_CLEAR)
                                data &= (uint16_t)~bit;
                            trigger_set =
                                ((data & 0x000fu) ==
                                 ((data & 0x00f0u) >> 4)) !=
                                gate.revert_effect;
                            gate_triggers = gate.effect ==
                                    TQ_ACT_EFFECT_HOLD || trigger_set;
                            if (!gate_triggers)
                                continue;
                            trigger_source = source;
                            trigger_direction = direction;
                            trigger_is_addition = addition;
                            trigger_party_square = already;
                            break;
                        }
                    }
                }
            }
        }
        assert(trigger_source != NULL && gate_target != NULL &&
               trigger_direction >= 0 && trigger_is_addition >= 0 &&
               trigger_party_square >= 0);
        {
            static const uint8_t expected_trigger_raw[8] = {
                0xa8, 0x0c, 0x03, 0x00, 0xd8, 0x10, 0x40, 0x19
            };
            static const uint8_t expected_gate_raw[8] = {
                0xfe, 0xff, 0x05, 0x00, 0x08, 0x00, 0x00, 0x32
            };
            assert(trigger_source->dungeon_id == 2 &&
                   trigger_source->level == 2 && trigger_source->x == 12 &&
                   trigger_source->y == 11 &&
                   trigger_source->source_ref == 0x0ca7u &&
                   trigger_source->source_index == 167u &&
                   trigger.target_x == 5u && trigger.target_y == 3u &&
                   trigger.target_facing == 0u &&
                   trigger.effect == TQ_ACT_EFFECT_HOLD &&
                   trigger.delay == 1u && trigger_is_addition == 0 &&
                   trigger_party_square == 0 && trigger_direction == 0 &&
                   source_gate_word == 0x0005u &&
                   memcmp(trigger_source->raw, expected_trigger_raw,
                          sizeof(expected_trigger_raw)) == 0 &&
                   gate_target->source_ref == 0xcc78u &&
                   gate_target->source_index == 120u &&
                   memcmp(gate_target->raw, expected_gate_raw,
                          sizeof(expected_gate_raw)) == 0);
        }
        assert(theron_v1_world_queue_track02_party_events(
                   &world, trigger_source->level, trigger_source->x,
                   trigger_source->y, trigger_is_addition,
                   trigger_party_square,
                   (unsigned int)trigger_direction) > 0);
        for (unsigned int i = 0;
             i < world.source_actuator_event_count; ++i) {
            if (world.source_actuator_events[i].source_ref ==
                    trigger_source->source_ref &&
                world.source_actuator_events[i].source_index ==
                    trigger_source->source_index) {
                due_tick = world.source_actuator_events[i].due_tick;
                break;
            }
        }
        while (world.world_tick + 1u < due_tick)
            theron_v1_world_tick(&world);
        theron_v1_world_tick(&world);
        assert(theron_v1_world_track02_runtime_object_word(
                   &world, gate_target, &runtime_gate_word));
        assert(runtime_gate_word == 0x0005u &&
               world.source_object_state_count == 0u &&
               world.source_actuator_event_count == 1u &&
               world.source_actuator_events[0].source_ref == 0xcc78u &&
               world.source_actuator_events[0].source_index == 120u &&
               world.source_actuator_events[0].target_x == 8u &&
               world.source_actuator_events[0].target_y == 6u &&
               world.source_actuator_events[0].target_facing == 0u &&
               world.source_actuator_events[0].effect ==
                   TQ_ACT_EFFECT_CLEAR &&
               world.source_actuator_events[0].delay == 0u &&
               world.source_actuator_events[0].due_tick == world.world_tick);
        {
            const size_t save_size = theron_v1_world_serialize_size(&world);
            uint8_t *save = (uint8_t *)malloc(save_size);
            Theron_V1_World *restored =
                (Theron_V1_World *)malloc(sizeof(*restored));
            uint16_t restored_word = 0u;
            assert(save != NULL && restored != NULL && save_size > 0u);
            assert(theron_v1_world_serialize(
                       &world, save, save_size) == save_size);
            *restored = world;
            restored->source_actuator_event_count = 0u;
            restored->source_object_state_count = 0u;
            assert(theron_v1_world_deserialize(
                       restored, save, save_size) == 0);
            assert(theron_v1_world_track02_runtime_object_word(
                       restored, gate_target, &restored_word) &&
                   restored_word == runtime_gate_word &&
                   restored->source_actuator_event_count == 1u &&
                   memcmp(&restored->source_actuator_events[0],
                          &world.source_actuator_events[0],
                          sizeof(world.source_actuator_events[0])) == 0);
            theron_v1_world_tick(&world);
            theron_v1_world_tick(restored);
            assert(restored->source_actuator_event_count ==
                       world.source_actuator_event_count &&
                   restored->source_actuator_event_count == 0u);
            free(restored);
            free(save);
        }
        printf("  authentic wall AND/OR gate dispatch and save/reload OK\n");
    }

    {
        const Theron_V1_SourceObjectRecord *source = NULL;
        const Theron_V1_SourceObjectRecord *launcher = NULL;
        Theron_Actuator actuator;
        int event_addition = -1;
        int event_already = -1;
        int event_direction = -1;
        uint64_t due_tick = 0u;
        static const uint8_t expected_source_raw[8] = {
            0xfe, 0xff, 0x03, 0x00, 0x04, 0x00, 0x80, 0x9a
        };
        static const uint8_t expected_launcher_raw[8] = {
            0x18, 0x98, 0x0f, 0x00, 0x84, 0x08, 0xf0, 0x0f
        };
        theron_v1_world_init(&world);
        world.current_dungeon = 5;
        assert(theron_v1_track02_load_full_dungeon(
                   &world, 5, ud, ud_size, &result) == 0);
        bind_real_track02_party(
            &world, track02, track02_size, THERON_TRACK02_MD5_US_BIN);
        for (unsigned int i = 0; i < world.source_object_count; ++i) {
            const Theron_V1_SourceObjectRecord *record =
                &world.source_objects[i];
            if (record->source_ref == 0x0c59u &&
                record->source_index == 89u)
                source = record;
            if (record->source_ref == 0x4c65u &&
                record->source_index == 101u)
                launcher = record;
        }
        assert(source != NULL && launcher != NULL &&
               source->dungeon_id == 5 && source->level == 1 &&
               source->x == 15 && source->y == 11 &&
               launcher->x == 10 && launcher->y == 19 &&
               launcher->position == 1u &&
               memcmp(source->raw, expected_source_raw,
                      sizeof(expected_source_raw)) == 0 &&
               memcmp(launcher->raw, expected_launcher_raw,
                      sizeof(expected_launcher_raw)) == 0 &&
               theron_v1_track02_actuator_decode(
                   source->raw, &actuator) == 0 &&
               actuator.target_x == 10u && actuator.target_y == 19u &&
               actuator.target_facing == 0u);
        for (int addition = 0; addition <= 1 && event_addition < 0;
             ++addition) {
            for (int already = 0; already <= 1 && event_addition < 0;
                 ++already) {
                for (int direction = 0; direction < 4; ++direction) {
                    Theron_ActuatorPartyEvent event;
                    if (theron_v1_track02_actuator_evaluate_party_event(
                            &actuator, addition, already,
                            world.party.champion_count,
                            (unsigned int)direction, &event) == 0 &&
                        event.triggered) {
                        event_addition = addition;
                        event_already = already;
                        event_direction = direction;
                        break;
                    }
                }
            }
        }
        assert(event_addition >= 0 && event_already >= 0 &&
               event_direction >= 0);
        assert(theron_v1_world_queue_track02_party_events(
                   &world, source->level, source->x, source->y,
                   event_addition, event_already,
                   (unsigned int)event_direction) > 0);
        for (unsigned int i = 0;
             i < world.source_actuator_event_count; ++i) {
            if (world.source_actuator_events[i].source_ref ==
                    source->source_ref &&
                world.source_actuator_events[i].source_index ==
                    source->source_index) {
                due_tick = world.source_actuator_events[i].due_tick;
                break;
            }
        }
        while (world.world_tick + 1u < due_tick)
            theron_v1_world_tick(&world);
        theron_v1_world_tick(&world);
        for (unsigned int i = 0;
             i < world.source_actuator_event_count; ++i)
            assert(world.source_actuator_events[i].source_ref !=
                       source->source_ref ||
                   world.source_actuator_events[i].source_index !=
                       source->source_index);
        assert(world.source_object_state_count == 0u);
        printf("  authentic mismatched-cell wall launcher is a no-op OK\n");
    }

    {
        unsigned int resolved_generator_events = 0u;
        for (int dungeon = 1; dungeon <= 7; ++dungeon) {
            theron_v1_world_init(&world);
            world.current_dungeon = dungeon;
            assert(theron_v1_track02_load_full_dungeon(
                       &world, dungeon, ud, ud_size, &result) == 0);
            bind_real_track02_party(
                &world, track02, track02_size, THERON_TRACK02_MD5_US_BIN);
            for (unsigned int i = 0; i < world.source_object_count; ++i) {
                const Theron_V1_SourceObjectRecord *source =
                    &world.source_objects[i];
                Theron_Actuator actuator;
                int targets_generator = 0;
                int queued = 0;
                if (source->category != THERON_CAT_ACTUATOR ||
                    source->raw_size != 8u ||
                    theron_v1_track02_actuator_decode(
                        source->raw, &actuator) != 0 ||
                    actuator.type != TQ_ACT_FLOOR_PARTY ||
                    actuator.local_effect)
                    continue;
                for (unsigned int g = 0; g < world.source_generator_count; ++g) {
                    const Theron_V1_SourceGeneratorRecord *generator =
                        &world.source_generators[g];
                    targets_generator |= generator->dungeon_id == dungeon &&
                        generator->level == source->level &&
                        generator->x == actuator.target_x &&
                        generator->y == actuator.target_y;
                }
                if (!targets_generator) continue;
                for (int addition = 0; addition <= 1 && !queued; ++addition) {
                    for (int already = 0; already <= 1 && !queued; ++already) {
                        for (int direction = 0; direction < 4; ++direction) {
                            Theron_ActuatorPartyEvent party_event;
                            if (theron_v1_track02_actuator_evaluate_party_event(
                                    &actuator, addition, already,
                                    world.party.champion_count,
                                    (unsigned int)direction,
                                    &party_event) == 0 &&
                                party_event.triggered) {
                                const unsigned int first_event =
                                    world.source_actuator_event_count;
                                assert(theron_v1_world_queue_track02_party_events(
                                           &world, source->level, source->x,
                                           source->y, addition, already,
                                           (unsigned int)direction) > 0);
                                for (unsigned int e = first_event;
                                     e < world.source_actuator_event_count; ++e) {
                                    unsigned int generator_index = 0u;
                                    const Theron_V1_SourceActuatorEvent *event =
                                        &world.source_actuator_events[e];
                                    const Theron_V1_SourceGeneratorRecord *generator;
                                    Theron_Actuator generator_actuator;
                                    Theron_ActuatorGeneratorPlan plan;
                                    Theron_V1_GeneratorExecutionWitness witness;
                                    Theron_V1_GeneratorMaterializationReceipt receipt;
                                    int plan_found = 0;
                                    if (event->source_ref != source->source_ref ||
                                        event->source_index != source->source_index)
                                        continue;
                                    assert(theron_v1_world_resolve_track02_generator_event(
                                               &world, event,
                                               &generator_index) == 1);
                                    generator =
                                        &world.source_generators[generator_index];
                                    assert(generator->dungeon_id == dungeon &&
                                           generator->level == source->level &&
                                           generator->x == actuator.target_x &&
                                           generator->y == actuator.target_y);
                                    for (unsigned int o = 0;
                                         o < world.source_object_count; ++o) {
                                        const Theron_V1_SourceObjectRecord *object =
                                            &world.source_objects[o];
                                        if (object->source_ref ==
                                                generator->source_ref &&
                                            object->source_index ==
                                                generator->source_index) {
                                            assert(theron_v1_track02_actuator_decode(
                                                       object->raw,
                                                       &generator_actuator) == 0);
                                            assert(theron_v1_track02_actuator_generator_plan(
                                                       &generator_actuator,
                                                       &plan) == 1);
                                            plan_found = 1;
                                            break;
                                        }
                                    }
                                    assert(plan_found &&
                                           plan.creature_type_value ==
                                               generator->value &&
                                           plan.toughness ==
                                               generator->generator_toughness &&
                                           plan.pause ==
                                               generator->generator_pause);
                                    memset(&witness, 0, sizeof(witness));
                                    memcpy(witness.event_raw, source->raw, 8u);
                                    for (unsigned int o = 0;
                                         o < world.source_object_count; ++o) {
                                        const Theron_V1_SourceObjectRecord *object =
                                            &world.source_objects[o];
                                        if (object->source_ref ==
                                                generator->source_ref &&
                                            object->source_index ==
                                                generator->source_index) {
                                            memcpy(witness.generator_raw,
                                                   object->raw, 8u);
                                            break;
                                        }
                                    }
                                    assert(theron_v1_world_bind_track02_generator_execution_witness(
                                               &world, event, &witness,
                                               &receipt) == 0);
                                    assert(receipt.event_identity_verified &&
                                           receipt.event_raw_verified &&
                                           receipt.generator_identity_verified &&
                                           receipt.generator_raw_verified &&
                                           !receipt.event_bound_rng_witness_verified &&
                                           receipt.generator_index == generator_index &&
                                           receipt.creature_type_value == plan.creature_type_value &&
                                           receipt.toughness == plan.toughness &&
                                           receipt.pause == plan.pause);
                                    if (source->dungeon_id == 2 &&
                                        source->source_ref == 0x0c81u) {
                                        static const uint8_t cc55_source[32] = {
                                            0xc4,0x46,0xd0,0x1e,0xda,0x20,0x67,0x46,
                                            0x29,0x02,0x18,0x69,0x00,0x8d,0x77,0x28,
                                            0xfa,0xa5,0x45,0x08,0xa9,0x03,0x28,0x30,
                                            0xe6,0xe4,0x45,0x90,0x02,0xd0,0xe0,0xa9
                                        };
                                        static const uint8_t before[3] =
                                            {0x2a,0x54,0x29};
                                        static const uint8_t after[3] =
                                            {0x98,0x8f,0x29};
                                        static const uint8_t runtime_record[10] = {
                                            0xa5,0x00,0x00,0x01,0x20,
                                            0xee,0x11,0x03,0x08,0x00
                                        };
                                        static const uint8_t position_consumer_source[27] = {
                                            0xad,0x3b,0x29,0x85,0xb5,0xad,0x3c,0x29,0x85,
                                            0xb6,0xad,0x3d,0x29,0x85,0xb4,0xa5,0xb4,0x18,
                                            0x69,0x02,0x29,0x03,0x85,0xbb,0x20,0xf8,0x51
                                        };
                                        static const uint32_t lifecycle_sequence[8] = {
                                            0u,2u,431u,467u,592u,795u,936u,966u
                                        };
                                        static const uint16_t lifecycle_pc[8] = {
                                            0x47b7u,0xc799u,0xca7eu,0xcaa3u,
                                            0xcbc9u,0xcbbeu,0xc9f3u,0xca78u
                                        };
                                        static const uint32_t lifecycle_physical_pc[8] = {
                                            0x000d07b7u,0x000de799u,0x000dea7eu,0x000deaa3u,
                                            0x000dabc9u,0x000dabbeu,0x000da9f3u,0x000daa78u
                                        };
                                        witness.authenticated_track02_execution = 1;
                                        witness.same_execution_window_verified = 1;
                                        witness.rng_return_boundary_verified = 1;
                                        witness.rng_caller_source_bytes_verified = 1;
                                        witness.generator_consumer_contract_verified = 1;
                                        witness.rng_entry_pc = 0x4667u;
                                        witness.rng_physical_entry_pc = 0x000d0667u;
                                        witness.rng_caller_pc = 0xcc55u;
                                        witness.rng_physical_caller_pc = 0x000d8c55u;
                                        witness.rng_return_value = 0x8fu;
                                        witness.rng_caller_source_size = 32u;
                                        memcpy(witness.rng_caller_source,
                                               cc55_source, sizeof(cc55_source));
                                        memcpy(witness.rng_state_before,
                                               before, sizeof(before));
                                        memcpy(witness.rng_state_after,
                                               after, sizeof(after));
                                        witness.successor_caller_pc = 0x4639u;
                                        witness.successor_physical_caller_pc =
                                            0x000d0639u;
                                        memcpy(witness.successor_state_before,
                                               after, sizeof(after));
                                        witness.runtime_materialization_verified = 1;
                                        witness.runtime_copy_pc = 0xcbceu;
                                        witness.runtime_physical_copy_pc =
                                            0x000dabceu;
                                        witness.runtime_slot = 0u;
                                        witness.runtime_record_address = 0x60ffu;
                                        memcpy(witness.runtime_record,
                                               runtime_record,
                                               sizeof(runtime_record));
                                        witness.runtime_first_consumer_verified = 1;
                                        witness.runtime_first_consumer_pc[0] = 0xc9f3u;
                                        witness.runtime_first_consumer_pc[1] = 0xc9fbu;
                                        witness.runtime_first_consumer_pc[2] = 0xca02u;
                                        witness.runtime_first_consumer_physical_pc[0] = 0x000da9f3u;
                                        witness.runtime_first_consumer_physical_pc[1] = 0x000da9fbu;
                                        witness.runtime_first_consumer_physical_pc[2] = 0x000daa02u;
                                        memcpy(witness.runtime_first_consumer_value,
                                               runtime_record, 3u);
                                        witness.runtime_unlink_verified = 1;
                                        witness.runtime_unlink_pc = 0xca78u;
                                        witness.runtime_unlink_physical_pc = 0x000daa78u;
                                        witness.runtime_lifecycle_window_verified = 1;
                                        memcpy(witness.runtime_lifecycle_sequence,
                                               lifecycle_sequence,
                                               sizeof(lifecycle_sequence));
                                        memcpy(witness.runtime_lifecycle_pc,
                                               lifecycle_pc, sizeof(lifecycle_pc));
                                        memcpy(witness.runtime_lifecycle_physical_pc,
                                               lifecycle_physical_pc,
                                               sizeof(lifecycle_physical_pc));
                                        witness.runtime_position_consumer_source_verified = 1;
                                        witness.runtime_position_consumer_pc = 0xc852u;
                                        witness.runtime_position_consumer_raw_offset = 0x000a1612u;
                                        witness.runtime_position_consumer_source_size = 27u;
                                        memcpy(witness.runtime_position_consumer_source,
                                               position_consumer_source,
                                               sizeof(position_consumer_source));
                                        assert(theron_v1_world_bind_track02_generator_execution_witness(
                                                   &world, event, &witness,
                                                   &receipt) == 1);
                                        assert(receipt.event_bound_rng_witness_verified &&
                                               receipt.rng_return_value == 0x8fu &&
                                               receipt.creature_type_value == 12u &&
                                               !receipt.count_is_random &&
                                               receipt.fixed_count_minus_one == 0u &&
                                               receipt.toughness == 32u &&
                                               receipt.pause == 64u &&
                                               receipt.runtime_slot == 0u &&
                                               receipt.runtime_record_address == 0x60ffu &&
                                               memcmp(receipt.runtime_record,
                                                      runtime_record,
                                                      sizeof(runtime_record)) == 0 &&
                                               receipt.runtime_first_consumer_pc[0] == 0xc9f3u &&
                                               receipt.runtime_first_consumer_pc[1] == 0xc9fbu &&
                                               receipt.runtime_first_consumer_pc[2] == 0xca02u &&
                                               receipt.runtime_unlink_pc == 0xca78u &&
                                               receipt.runtime_unlink_physical_pc == 0x000daa78u &&
                                               receipt.runtime_lifecycle_window_verified &&
                                               memcmp(receipt.runtime_lifecycle_sequence,
                                                      lifecycle_sequence,
                                                      sizeof(lifecycle_sequence)) == 0 &&
                                               memcmp(receipt.runtime_lifecycle_pc,
                                                      lifecycle_pc,
                                                      sizeof(lifecycle_pc)) == 0 &&
                                               memcmp(receipt.runtime_lifecycle_physical_pc,
                                                      lifecycle_physical_pc,
                                                      sizeof(lifecycle_physical_pc)) == 0 &&
                                               receipt.runtime_record[6] == 17u &&
                                               receipt.runtime_record[7] == 3u &&
                                               receipt.runtime_record[8] == 8u);
                                        witness.successor_state_before[0] ^= 1u;
                                        assert(theron_v1_world_bind_track02_generator_execution_witness(
                                                   &world, event, &witness,
                                                   &receipt) == 0);
                                        assert(!receipt.event_bound_rng_witness_verified);
                                        witness.successor_state_before[0] ^= 1u;
                                        witness.rng_caller_source[0] ^= 1u;
                                        assert(theron_v1_world_bind_track02_generator_execution_witness(
                                                   &world, event, &witness,
                                                   &receipt) == 0);
                                        assert(!receipt.event_bound_rng_witness_verified);
                                        witness.rng_caller_source[0] ^= 1u;
                                        witness.runtime_record[4] ^= 1u;
                                        assert(theron_v1_world_bind_track02_generator_execution_witness(
                                                   &world, event, &witness,
                                                   &receipt) == 0);
                                        assert(!receipt.event_bound_rng_witness_verified);
                                        witness.runtime_record[4] ^= 1u;
                                        witness.runtime_first_consumer_value[0] ^= 1u;
                                        assert(theron_v1_world_bind_track02_generator_execution_witness(
                                                   &world, event, &witness,
                                                   &receipt) == 0);
                                        assert(!receipt.event_bound_rng_witness_verified);
                                        witness.runtime_first_consumer_value[0] ^= 1u;
                                        ++witness.runtime_lifecycle_sequence[4];
                                        assert(theron_v1_world_bind_track02_generator_execution_witness(
                                                   &world, event, &witness,
                                                   &receipt) == 0);
                                        assert(!receipt.event_bound_rng_witness_verified &&
                                               !receipt.runtime_lifecycle_window_verified);
                                        --witness.runtime_lifecycle_sequence[4];
                                        witness.runtime_position_consumer_source[0] ^= 1u;
                                        assert(theron_v1_world_bind_track02_generator_execution_witness(
                                                   &world, event, &witness,
                                                   &receipt) == 0);
                                        assert(!receipt.event_bound_rng_witness_verified);
                                        witness.runtime_position_consumer_source[0] ^= 1u;
                                        ++witness.runtime_position_consumer_raw_offset;
                                        assert(theron_v1_world_bind_track02_generator_execution_witness(
                                                   &world, event, &witness,
                                                   &receipt) == 0);
                                        assert(!receipt.event_bound_rng_witness_verified);
                                        --witness.runtime_position_consumer_raw_offset;
                                    }
                                    witness.generator_raw[0] ^= 1u;
                                    assert(theron_v1_world_bind_track02_generator_execution_witness(
                                               &world, event, &witness,
                                               &receipt) == 0);
                                    assert(receipt.event_raw_verified &&
                                           !receipt.generator_raw_verified &&
                                           !receipt.event_bound_rng_witness_verified);
                                    ++resolved_generator_events;
                                    queued = 1;
                                    break;
                                }
                                break;
                            }
                        }
                    }
                }
                assert(queued);
            }
            for (unsigned int tick = 0; tick < 32u; ++tick)
                theron_v1_world_tick(&world);
            /* Identity and source plan are now resolved, but events remain
             * queued until their event-bound RNG witness is authenticated. */
            for (unsigned int e = 0;
                 e < world.source_actuator_event_count; ++e) {
                unsigned int generator_index = 0u;
                assert(theron_v1_world_resolve_track02_generator_event(
                           &world, &world.source_actuator_events[e],
                           &generator_index) == 1);
            }
            assert(world.creature_count == (int)expected_live_monsters(&world));
        }
        assert(resolved_generator_events == 7u);
        printf("  all 7 authentic generator events resolve to unique source plans OK\n");
    }

    {
        unsigned int local_events = 0u;
        for (int dungeon = 1; dungeon <= 7; ++dungeon) {
            theron_v1_world_init(&world);
            world.current_dungeon = dungeon;
            assert(theron_v1_track02_load_full_dungeon(
                       &world, dungeon, ud, ud_size, &result) == 0);
            bind_real_track02_party(
                &world, track02, track02_size, THERON_TRACK02_MD5_US_BIN);
            for (unsigned int i = 0; i < world.source_object_count; ++i) {
                const Theron_V1_SourceObjectRecord *source =
                    &world.source_objects[i];
                Theron_Actuator actuator;
                int already_queued = 0;
                if (source->category != THERON_CAT_ACTUATOR ||
                    source->raw_size != 8u ||
                    theron_v1_track02_actuator_decode(
                        source->raw, &actuator) != 0 ||
                    actuator.type != TQ_ACT_FLOOR_PARTY ||
                    !actuator.local_effect)
                    continue;
                assert(actuator.local_multiple == 176u);
                for (unsigned int j = 0;
                     j < world.source_actuator_event_count; ++j) {
                    if (world.source_actuator_events[j].source_ref ==
                            source->source_ref &&
                        world.source_actuator_events[j].source_index ==
                            source->source_index) {
                        already_queued = 1;
                        break;
                    }
                }
                if (!already_queued) {
                    int published = 0;
                    for (int addition = 0;
                         addition <= 1 && !published; ++addition) {
                        for (int already = 0;
                             already <= 1 && !published; ++already) {
                            for (int direction = 0; direction < 4;
                                 ++direction) {
                                Theron_ActuatorPartyEvent party_event;
                                if (theron_v1_track02_actuator_evaluate_party_event(
                                        &actuator, addition, already,
                                        world.party.champion_count,
                                        (unsigned int)direction,
                                        &party_event) == 0 &&
                                    party_event.triggered) {
                                    assert(theron_v1_world_queue_track02_party_events(
                                               &world, source->level,
                                               source->x, source->y,
                                               addition, already,
                                               (unsigned int)direction) > 0);
                                    published = 1;
                                    break;
                                }
                            }
                        }
                    }
                    assert(published);
                }
            }
            for (unsigned int i = 0;
                 i < world.source_actuator_event_count; ++i)
                local_events += world.source_actuator_events[i].local_effect;
            for (unsigned int tick = 0; tick < 16u; ++tick)
                theron_v1_world_tick(&world);
            for (unsigned int i = 0;
                 i < world.source_actuator_event_count; ++i)
                assert(!world.source_actuator_events[i].local_effect);
            assert(world.source_object_state_count == 0u);
        }
        assert(local_events == 12u);
        printf("  all 12 authentic local effect 176 events are no-ops OK\n");
    }
}

/* Follow authentic Track 02 coordinate records using the host chain policy.
 * The JP source lock establishes the packed decode, while the complete
 * return path remains under investigation. Special-square arrivals are
 * outside the movement claim. */
static int authentic_teleporter_test_terminal(
    const Theron_V1_World *world,
    int dungeon_id,
    const Theron_V1_Object *source,
    int *out_level,
    int *out_x,
    int *out_y,
    int *out_terminal_closed_teleporter,
    unsigned int *out_chain_hops) {
    const Theron_V1_Object *current = source;
    int visited_level[THERON_TELEPORTER_CHAIN_MAX];
    int visited_x[THERON_TELEPORTER_CHAIN_MAX];
    int visited_y[THERON_TELEPORTER_CHAIN_MAX];
    unsigned int visited_count = 0u;
    unsigned int chain_hops = 0u;

    *out_chain_hops = 0u;
    if (!(source->flags &
          (2u << THERON_OBJ_F_SOURCE_TELEPORTER_SCOPE_SHIFT)))
        return 4; /* Active pad excludes the party. */

    for (unsigned int iteration = 0u;
         iteration < THERON_TELEPORTER_CHAIN_MAX;
         ++iteration) {
        int target_level;
        int target_x;
        int target_y;
        const Theron_V1_Level *destination;
        int terminal_closed_teleporter = 0;

        if (current->dungeon_id != dungeon_id ||
            current->type != THERON_OBJTYPE_TELEPORTER ||
            !(current->flags & THERON_OBJ_F_TRACK02_COORD_LINK) ||
            current->state == 0u || current->level < 0 ||
            current->level >= THERON_MAX_LEVELS_PER_DUNGEON)
            return 0;
        for (unsigned int i = 0u; i < visited_count; ++i) {
            if (visited_level[i] == current->level &&
                visited_x[i] == current->x && visited_y[i] == current->y)
                return 0;
        }
        visited_level[visited_count] = current->level;
        visited_x[visited_count] = current->x;
        visited_y[visited_count] = current->y;
        ++visited_count;

        target_level = (current->linked_id >> 10) & 0x3f;
        target_x = current->linked_id & 0x1f;
        target_y = (current->linked_id >> 5) & 0x1f;
        if (target_level < 0 ||
            target_level >= THERON_MAX_LEVELS_PER_DUNGEON ||
            !world->level_loaded[dungeon_id - 1][target_level])
            return 0;
        destination = &world->levels[dungeon_id - 1][target_level];
        if (target_x < 0 || target_x >= destination->width ||
            target_y < 0 || target_y >= destination->height)
            return 0;
        if (destination->squares[target_y][target_x] == THERON_SQUARE_WALL) {
            *out_level = target_level;
            *out_x = target_x;
            *out_y = target_y;
            *out_terminal_closed_teleporter = 0;
            *out_chain_hops = chain_hops;
            return 2;
        }

        if (destination->squares[target_y][target_x] ==
            THERON_SQUARE_TELEPORTER) {
            const Theron_V1_Object *target_teleporter = NULL;
            for (int i = 0; i < world->object_count; ++i) {
                const Theron_V1_Object *candidate = &world->objects[i];
                if (candidate->dungeon_id == dungeon_id &&
                    candidate->level == target_level &&
                    candidate->x == target_x && candidate->y == target_y &&
                    candidate->type == THERON_OBJTYPE_TELEPORTER) {
                    target_teleporter = candidate;
                    break;
                }
            }
            if (!target_teleporter ||
                !(target_teleporter->flags &
                  THERON_OBJ_F_TRACK02_COORD_LINK))
                return 0;
            /* The candidate $C328 path exits on the $C293 self-link flag. */
            if (target_level == current->level && target_x == current->x &&
                target_y == current->y)
                goto terminal;
            if (target_teleporter->state != 0u &&
                (target_teleporter->flags &
                 (2u << THERON_OBJ_F_SOURCE_TELEPORTER_SCOPE_SHIFT))) {
                current = target_teleporter;
                ++chain_hops;
                *out_chain_hops = chain_hops;
                continue;
            }
            /* A closed pad or one excluding the party ends this chain. */
            terminal_closed_teleporter = 1;
        }
terminal:
        *out_level = target_level;
        *out_x = target_x;
        *out_y = target_y;
        *out_terminal_closed_teleporter = terminal_closed_teleporter;
        *out_chain_hops = chain_hops;
        return destination->squares[target_y][target_x] == THERON_SQUARE_FLOOR ||
                       terminal_closed_teleporter ||
                       (target_level == current->level &&
                        target_x == current->x && target_y == current->y)
                   ? 1
                   : 3;
    }
    return 0;
}

static void assert_authentic_teleporter_preview_fails_closed_without_link(
    const Theron_V1_World *world, Theron_V1_World *attempt_world,
    int dungeon_id, const Theron_V1_Object *source,
    int approach_x, int approach_y, int approach_direction) {
    for (int missing_mode = 0; missing_mode < 2; ++missing_mode) {
        int source_index = -1;
        int moved;
        uint64_t before_move_hash;

        memcpy(attempt_world, world, sizeof(*attempt_world));
        attempt_world->current_dungeon = dungeon_id;
        attempt_world->current_level = source->level;
        attempt_world->party.leader_x = approach_x;
        attempt_world->party.leader_y = approach_y;
        attempt_world->party.leader_dir = (int8_t)approach_direction;
        assert(attempt_world->levels[dungeon_id - 1][source->level]
                   .source_header_verified == 1);
        for (int i = 0; i < attempt_world->object_count; ++i) {
            const Theron_V1_Object *candidate =
                &attempt_world->objects[i];
            if (candidate->dungeon_id == dungeon_id &&
                candidate->level == source->level &&
                candidate->x == source->x && candidate->y == source->y &&
                candidate->type == THERON_OBJTYPE_TELEPORTER &&
                (candidate->flags & THERON_OBJ_F_TRACK02_COORD_LINK)) {
                source_index = i;
                break;
            }
        }
        assert(source_index >= 0);
        if (missing_mode == 0) {
            attempt_world->objects[source_index].flags &=
                ~THERON_OBJ_F_TRACK02_COORD_LINK;
        } else {
            /* Model a missing source record without changing the authentic
             * map tile or its verified level header. */
            attempt_world->objects[source_index].dungeon_id = 0;
        }

        before_move_hash = theron_v1_world_hash(attempt_world);
        assert(theron_v1_get_move_result(attempt_world,
                                          approach_direction) ==
               THERON_MOVE_BLOCKED);
        assert(theron_v1_world_hash(attempt_world) == before_move_hash);
        moved = theron_v1_move_party_original_command(
            attempt_world, THERON_ORIGINAL_COMMAND_MOVE_FORWARD);
        if (moved != THERON_MOVE_BLOCKED) {
            fprintf(stderr,
                    "missing teleporter link gate mismatch: mode=%d "
                    "dungeon=%d level=%d tile=(%d,%d) approach=(%d,%d) "
                    "direction=%d moved=%d source_state=%u source_flags=%08x\n",
                    missing_mode, dungeon_id, source->level, source->x,
                    source->y, approach_x, approach_y, approach_direction,
                    moved, attempt_world->objects[source_index].state,
                    attempt_world->objects[source_index].flags);
        }
        assert(moved == THERON_MOVE_BLOCKED);
        assert(theron_v1_world_hash(attempt_world) == before_move_hash);
    }
}

static void test_authentic_coordinate_teleporter_movement_corpus(
    const uint8_t *ud, size_t ud_size,
    const uint8_t *track02, size_t track02_size,
    int variant) {
    const Theron_Track02Variant track02_variant = variant == 1
        ? THERON_TRACK02_VARIANT_JP_BIN
        : THERON_TRACK02_VARIANT_US_BIN;
    const char *md5_hex = variant == 1
        ? THERON_TRACK02_MD5_JP_BIN
        : THERON_TRACK02_MD5_US_BIN;
    Theron_V1_World *world =
        (Theron_V1_World *)calloc(1u, sizeof(*world));
    Theron_V1_World *attempt_world =
        (Theron_V1_World *)calloc(1u, sizeof(*attempt_world));
    unsigned int routes_tested = 0u;
    unsigned int preview_comparisons = 0u;
    unsigned int preview_teleports = 0u;
    unsigned int preview_blocks = 0u;
    unsigned int scope_excluded_routes = 0u;
    unsigned int direct_wall_routes_blocked = 0u;
    unsigned int cross_level_routes_tested = 0u;
    unsigned int closed_terminal_routes_tested = 0u;
    unsigned int chained_routes_tested = 0u;
    unsigned int chained_wall_routes_blocked = 0u;
    unsigned int active_chain_roots = 0u;
    unsigned int unresolved_chained_routes_with_approach = 0u;
    unsigned int unresolved_chained_routes_blocked = 0u;
    unsigned int special_terminal_routes_deferred = 0u;
    unsigned int special_terminal_chains_deferred = 0u;
    unsigned int chained_routes_without_floor_approach = 0u;
    int missing_link_gate_checked = 0;
    int self_link_checked = 0;
    unsigned int authentic_self_links = 0u;
    Theron_TeleporterMetadataCensus routed_metadata = {0};

    assert(world != NULL && attempt_world != NULL);
    assert(ud != NULL && track02 != NULL);
    theron_v1_world_init(world);
    for (int dungeon_id = 1; dungeon_id <= THERON_DUNGEON_COUNT;
         ++dungeon_id) {
        Theron_DungeonLoadResult result;
        world->current_dungeon = dungeon_id;
        world->current_level = 0;
        assert(theron_v1_track02_load_full_dungeon_for_variant(
                   world, dungeon_id, ud, ud_size, track02_variant,
                   &result) == 0);
        bind_real_track02_party(world, track02, track02_size, md5_hex);

        for (int object_index = 0; object_index < world->object_count;
             ++object_index) {
            Theron_V1_Object *teleporter = &world->objects[object_index];
            Theron_V1_Level *source_level;
            int target_level;
            int target_x;
            int target_y;
            int terminal_closed_teleporter = 0;
            int terminal_status;
            unsigned int chain_hops = 0u;
            int approach_direction = -1;

            if (teleporter->dungeon_id != dungeon_id ||
                teleporter->type != THERON_OBJTYPE_TELEPORTER ||
                !(teleporter->flags & THERON_OBJ_F_TRACK02_COORD_LINK) ||
                teleporter->state == 0u || teleporter->level < 0 ||
                teleporter->level >= THERON_MAX_LEVELS_PER_DUNGEON ||
                !world->level_loaded[dungeon_id - 1][teleporter->level])
                continue;

            if (teleporter->linked_id ==
                ((teleporter->level << 10) | (teleporter->y << 5) |
                 teleporter->x))
                ++authentic_self_links;

            source_level = &world->levels[dungeon_id - 1][teleporter->level];
            if (teleporter->x < 0 || teleporter->x >= source_level->width ||
                teleporter->y < 0 || teleporter->y >= source_level->height ||
                source_level->squares[teleporter->y][teleporter->x] !=
                    THERON_SQUARE_TELEPORTER)
                continue;
            terminal_status = authentic_teleporter_test_terminal(
                    world, dungeon_id, teleporter, &target_level, &target_x,
                    &target_y, &terminal_closed_teleporter, &chain_hops);
            if (chain_hops > 0u) ++active_chain_roots;
            if (terminal_status == 3) {
                ++special_terminal_routes_deferred;
                if (chain_hops > 0u)
                    ++special_terminal_chains_deferred;
            }

            for (int direction = 0; direction < THERON_DIR_COUNT;
                 ++direction) {
                int approach_x =
                    teleporter->x - g_theron_dir_dx[direction];
                int approach_y =
                    teleporter->y - g_theron_dir_dy[direction];
                if (approach_x >= 0 && approach_y >= 0 &&
                    approach_x < source_level->width &&
                    approach_y < source_level->height &&
                    source_level->squares[approach_y][approach_x] ==
                        THERON_SQUARE_FLOOR) {
                    approach_direction = direction;
                    world->party.leader_x = approach_x;
                    world->party.leader_y = approach_y;
                    break;
                }
            }
            if (approach_direction < 0) {
                if (chain_hops > 0u)
                    ++chained_routes_without_floor_approach;
                continue;
            }

            world->current_level = teleporter->level;
            world->party.leader_dir = approach_direction;
            if (!self_link_checked &&
                (teleporter->flags &
                 (2u << THERON_OBJ_F_SOURCE_TELEPORTER_SCOPE_SHIFT))) {
                /* Controlled mutation of a real loaded pad. This exercises
                 * the original self-link branch even if the media has none. */
                for (int absolute = 0; absolute < 2; ++absolute) {
                    Theron_V1_Object *pad;
                    memcpy(attempt_world, world, sizeof(*world));
                    pad = &attempt_world->objects[object_index];
                    pad->linked_id = (pad->level << 10) | (pad->y << 5) |
                                     pad->x;
                    pad->quantity = 1;
                    pad->flags = (pad->flags & ~(1u << 8)) |
                                 ((unsigned int)absolute << 8);
                    assert(theron_v1_get_move_result(
                               attempt_world, approach_direction) ==
                           THERON_MOVE_TELEPORT);
                    assert(theron_v1_move_party_original_command(
                               attempt_world,
                               THERON_ORIGINAL_COMMAND_MOVE_FORWARD) ==
                           THERON_MOVE_TELEPORT);
                    assert(attempt_world->current_level == pad->level);
                    assert(attempt_world->party.leader_x == pad->x);
                    assert(attempt_world->party.leader_y == pad->y);
                    assert(attempt_world->party.leader_dir ==
                           (absolute ? 1 : ((approach_direction + 1) & 3)));
                    assert(attempt_world->transition_pending == 0);
                }
                self_link_checked = 1;
            }
            if (terminal_status == 4) {
                memcpy(attempt_world, world, sizeof(*world));
                assert(theron_v1_get_move_result(world, approach_direction) ==
                       THERON_MOVE_OK);
                assert(theron_v1_move_party_original_command(
                           attempt_world, THERON_ORIGINAL_COMMAND_MOVE_FORWARD) ==
                       THERON_MOVE_OK);
                assert(attempt_world->party.leader_x == teleporter->x);
                assert(attempt_world->party.leader_y == teleporter->y);
                assert(attempt_world->party.leader_dir == approach_direction);
                ++scope_excluded_routes;
                continue;
            }
            if (!missing_link_gate_checked) {
                assert_authentic_teleporter_preview_fails_closed_without_link(
                    world, attempt_world, dungeon_id, teleporter,
                    world->party.leader_x, world->party.leader_y,
                    approach_direction);
                missing_link_gate_checked = 1;
            }
            {
                const uint64_t before_preview_hash =
                    theron_v1_world_hash(world);
                const Theron_MoveResult preview_result =
                    theron_v1_get_move_result(world, approach_direction);
                int command_result;

                assert(theron_v1_world_hash(world) == before_preview_hash);
                memcpy(attempt_world, world, sizeof(*world));
                command_result = theron_v1_move_party_original_command(
                    attempt_world, THERON_ORIGINAL_COMMAND_MOVE_FORWARD);
                assert(command_result == (int)preview_result);
                assert(preview_result == THERON_MOVE_TELEPORT ||
                       preview_result == THERON_MOVE_BLOCKED);
                ++preview_comparisons;
                if (preview_result == THERON_MOVE_TELEPORT)
                    ++preview_teleports;
                else
                    ++preview_blocks;
                if (terminal_status == 1)
                    assert(preview_result == THERON_MOVE_TELEPORT);
                else if (terminal_status == 2 || terminal_status == 0)
                    assert(preview_result == THERON_MOVE_BLOCKED);
                if (terminal_status == 2 && chain_hops == 0u &&
                    preview_result == THERON_MOVE_BLOCKED)
                    ++direct_wall_routes_blocked;
            }

            /* The host resolver follows open destination pads and fails
             * closed without a supported terminal. Exercise authentic wall terminals and
             * unresolved chains through the command path below. Special-square
             * arrivals above check host preview/mutator consistency only;
             * defer their game policy until its consumer is source-bound.
             * See theron_v1_teleporter_resolve() and the coordinate-teleporter
             * source lock.
             */
            if (terminal_status == 0 && chain_hops > 0u)
                ++unresolved_chained_routes_with_approach;
            if (terminal_status == 3) continue;
            if (terminal_status != 1 &&
                !(terminal_status == 2) &&
                !(terminal_status == 0 && chain_hops > 0u))
                continue;

            world->current_level = teleporter->level;
            world->party.leader_dir = 0;
            for (int turns = 0;
                 world->party.leader_dir != approach_direction &&
                 turns < THERON_DIR_COUNT;
                 ++turns) {
                assert(theron_v1_turn_party_original_command(
                           world,
                           THERON_ORIGINAL_COMMAND_TURN_LEFT) == 0);
            }
            assert(world->party.leader_dir == approach_direction);
            if (terminal_status == 2 || terminal_status == 0) {
                const int source_x = world->party.leader_x;
                const int source_y = world->party.leader_y;
                const int source_dir = world->party.leader_dir;
                const int previous_transition_pending =
                    world->transition_pending;
                const Theron_TransitionType previous_transition_type =
                    world->transition_type;
                const int previous_target_level =
                    world->transition_target_level;
                const int previous_spawn_x = world->transition_spawn_x;
                const int previous_spawn_y = world->transition_spawn_y;
                /* Keep the read-only movement preview aligned with the
                 * original-command path for authentic coordinate chains
                 * whose destination is unsupported or a wall. */
                assert(theron_v1_get_move_result(
                           world, approach_direction) == THERON_MOVE_BLOCKED);
                assert(theron_v1_move_party_original_command(
                           world, THERON_ORIGINAL_COMMAND_MOVE_FORWARD) ==
                       THERON_MOVE_BLOCKED);
                assert(world->current_dungeon == dungeon_id);
                assert(world->current_level == teleporter->level);
                assert(world->party.leader_x == source_x);
                assert(world->party.leader_y == source_y);
                assert(world->party.leader_dir == source_dir);
                assert(world->transition_pending ==
                       previous_transition_pending);
                assert(world->transition_type == previous_transition_type);
                assert(world->transition_target_level ==
                       previous_target_level);
                assert(world->transition_spawn_x == previous_spawn_x);
                assert(world->transition_spawn_y == previous_spawn_y);
                if (terminal_status == 2 && chain_hops > 0u)
                    ++chained_wall_routes_blocked;
                else if (terminal_status == 0)
                    ++unresolved_chained_routes_blocked;
            } else {
                assert(theron_v1_get_move_result(
                           world, approach_direction) == THERON_MOVE_TELEPORT);
                assert(theron_v1_move_party_original_command(
                           world, THERON_ORIGINAL_COMMAND_MOVE_FORWARD) ==
                       THERON_MOVE_TELEPORT);
                assert(world->current_dungeon == dungeon_id);
                assert(world->current_level == target_level);
                assert(world->party.leader_x == target_x);
                assert(world->party.leader_y == target_y);
                assert(world->transition_pending == 0);
                census_real_teleporter_metadata_object(
                    teleporter, &routed_metadata);
                ++routes_tested;
                if (target_level != teleporter->level)
                    ++cross_level_routes_tested;
                if (terminal_closed_teleporter)
                    ++closed_terminal_routes_tested;
                if (chain_hops > 0u) ++chained_routes_tested;
            }
        }
    }
    assert(preview_comparisons == 56u);
    assert(scope_excluded_routes == 35u);
    assert(preview_teleports + preview_blocks == preview_comparisons);
    assert(preview_teleports == 28u);
    assert(preview_blocks == 28u);
    assert(routes_tested == 26u);
    assert(cross_level_routes_tested == 0u);
    assert(closed_terminal_routes_tested == 8u);
    assert(chained_routes_tested == 0u);
    assert(active_chain_roots == 4u);
    assert(chained_wall_routes_blocked == 2u);
    assert(direct_wall_routes_blocked == 26u);
    assert(unresolved_chained_routes_with_approach == 0u);
    assert(unresolved_chained_routes_blocked == 0u);
    assert(special_terminal_routes_deferred == 3u);
    assert(special_terminal_chains_deferred == 1u);
    assert(chained_routes_without_floor_approach == 1u);
    assert(unresolved_chained_routes_blocked ==
           unresolved_chained_routes_with_approach);
    assert(missing_link_gate_checked == 1);
    assert(self_link_checked == 1);
    printf("  authentic %s self-linked pads: %u; controlled self-link "
           "rotation and termination verified\n",
           variant == 1 ? "JP" : "US", authentic_self_links);
    printf("  authentic %s coordinate-teleporter movement routes: %u total, "
           "%u preview/command comparisons (%u teleport, %u blocked; "
           "%u direct-wall blocks), "
           "%u cross-level, %u closed-pad terminals, %u chained routes, "
           "%u active-chain roots, %u chain walls blocked, "
           "%u unresolved chains blocked, %u special terminals deferred "
           "(%u chained), "
           "%u chains without floor approach\n",
           variant == 1 ? "JP" : "US", routes_tested,
           preview_comparisons, preview_teleports, preview_blocks,
           direct_wall_routes_blocked,
           cross_level_routes_tested, closed_terminal_routes_tested,
           chained_routes_tested, active_chain_roots,
           chained_wall_routes_blocked, unresolved_chained_routes_blocked,
           special_terminal_routes_deferred, special_terminal_chains_deferred,
           chained_routes_without_floor_approach);
    print_real_firestaff_routed_teleporter_metadata_census(
        variant == 1 ? "JP" : "US", &routed_metadata, routes_tested);
    free(world);
    free(attempt_world);
}

static void test_authentic_jp_akutuba_coordinate_teleporter(
    const uint8_t *ud, size_t ud_size,
    const uint8_t *track02, size_t track02_size) {
    Theron_V1_World *world =
        (Theron_V1_World *)calloc(1u, sizeof(*world));
    Theron_DungeonLoadResult result;
    Theron_V1_Object *teleporter;

    assert(world != NULL && ud != NULL && track02 != NULL);
    theron_v1_world_init(world);
    world->current_dungeon = 1;
    world->current_level = 0;
    assert(theron_v1_track02_load_full_dungeon_for_variant(
               world, 1, ud, ud_size, THERON_TRACK02_VARIANT_JP_BIN,
               &result) == 0);
    bind_real_track02_party(
        world, track02, track02_size, THERON_TRACK02_MD5_JP_BIN);

    teleporter = theron_v1_object_at_in_dungeon(world, 1, 0, 0, 0);
    assert(world->levels[0][0].source_tiles[0][0] == 0xB8u);
    assert(teleporter->type == THERON_OBJTYPE_TELEPORTER);
    assert(teleporter->state == 1u);
    assert((teleporter->flags & THERON_OBJ_F_TRACK02_COORD_LINK) != 0u);
    assert(teleporter->linked_id == ((0 << 10) | (3 << 5) | 2));

    /* The Track 02 decoder reads destination x/y from word 1 and destination
     * level from word 2; the loader packs those decoded coordinates as
     * level/y/x. The resulting route matches the isolated original Akutuba
     * run captured on 2026-08-21, documented in DONE-theron.md under
     * "Track 02 teleporter's real OPEN attribute". That capture established
     * tile (0,0) -> (2,3), but not scope, rotation, sound, or facing policy.
     * See theron_v1_track02_teleporter_decode() in
     * src/theron/theron_v1_track02_door.c:28-55 and the category loader in
     * src/theron/theron_v1_track02_dungeon_loader.c:532-566. */
    world->party.leader_x = 1;
    world->party.leader_y = 0;
    world->party.leader_dir = 0;
    assert(theron_v1_turn_party_original_command(
               world, THERON_ORIGINAL_COMMAND_TURN_LEFT) == 0);
    assert(theron_v1_move_party_original_command(
               world, THERON_ORIGINAL_COMMAND_MOVE_FORWARD) ==
           THERON_MOVE_TELEPORT);
    assert(world->current_level == 0);
    assert(world->party.leader_x == 2);
    assert(world->party.leader_y == 3);
    assert(world->transition_pending == 0);

    /* Enter the same authentic pad with each facing using the appropriate
     * movement command. Strafing must retain the incoming facing until the
     * pad applies its source rotation. */
    for (int facing = 0; facing < 4; ++facing) {
        const int rotation = teleporter->quantity & 3;
        const int expected = (teleporter->flags & (1u << 8))
            ? rotation : ((facing + rotation) & 3);
        world->party.leader_x = 1;
        world->party.leader_y = 0;
        world->party.leader_dir = (int8_t)facing;
        assert(theron_v1_move_party_original_command(
                   world, (uint8_t)(THERON_ORIGINAL_COMMAND_MOVE_FORWARD +
                                     ((3 - facing) & 3))) ==
               THERON_MOVE_TELEPORT);
        assert(world->party.leader_x == 2 && world->party.leader_y == 3);
        assert(world->party.leader_dir == expected);
    }

    /* Change only the decoded scope of the real pad to exercise the
     * original actor-mask branch for objects and monsters. */
    {
        const uint32_t original_flags = teleporter->flags;
        for (unsigned int scope = 0; scope < 2; ++scope) {
            teleporter->flags =
                (original_flags & ~THERON_OBJ_F_SOURCE_TELEPORTER_SCOPE_MASK) |
                (scope << THERON_OBJ_F_SOURCE_TELEPORTER_SCOPE_SHIFT);
            world->party.leader_x = 1;
            world->party.leader_y = 0;
            world->party.leader_dir = 3;
            assert(theron_v1_get_move_result(world, 3) == THERON_MOVE_OK);
            assert(theron_v1_move_party_original_command(
                       world, THERON_ORIGINAL_COMMAND_MOVE_FORWARD) ==
                   THERON_MOVE_OK);
            assert(world->party.leader_x == 0 && world->party.leader_y == 0);
            assert(world->party.leader_dir == 3);
        }
        teleporter->flags = original_flags;
    }

    printf("  authentic JP Akutuba coordinate teleporter host route commits OK\n");
    free(world);
}

static void test_authentic_take_requires_matching_item_record(
    const uint8_t *ud, size_t ud_size,
    const uint8_t *track02, size_t track02_size, int variant,
    int dungeon_id) {
    Theron_V1_World *world = calloc(1u, sizeof(*world));
    Theron_DungeonLoadResult result;
    Theron_Track02ItemNameSource item_name_source;
    int *suppressed_indices = NULL;
    unsigned int tested = 0u;
    unsigned int zero_id_records = 0u;
    unsigned int zero_id_tested = 0u;
    unsigned int zero_id_deferred = 0u;
    assert(theron_v1_inventory_id_from_source_type(0u) ==
           THERON_ITEM_SOURCE_TYPE_ZERO);
    assert(theron_v1_inventory_id_from_source_type(1u) == 1u);
    assert(theron_v1_inventory_id_from_source_type(
               THERON_TRACK02_ITEM_SLOT_COUNT - 1u) ==
           THERON_TRACK02_ITEM_SLOT_COUNT - 1u);
    assert(!THERON_IS_QUEST_ITEM(THERON_ITEM_SOURCE_TYPE_ZERO));
    assert(world != NULL);
    theron_v1_world_init(world);
    assert(dungeon_id >= 1 && dungeon_id <= THERON_DUNGEON_COUNT);
    world->current_dungeon = dungeon_id;
    assert(theron_v1_track02_load_full_dungeon_for_variant(
               world, dungeon_id, ud, ud_size,
               variant == 1 ? THERON_TRACK02_VARIANT_JP_BIN
                            : THERON_TRACK02_VARIANT_US_BIN,
               &result) == 0);
    suppressed_indices = malloc((size_t)world->object_count *
                                sizeof(*suppressed_indices));
    assert(suppressed_indices != NULL || world->object_count == 0);
    assert(result.source_property_table_verified == 1);
    bind_real_track02_party(
        world, track02, track02_size,
        variant == 1 ? THERON_TRACK02_MD5_JP_BIN
                     : THERON_TRACK02_MD5_US_BIN);
    assert(theron_v1_track02_decode_item_name_source(
               ud, ud_size, variant, (unsigned int)dungeon_id,
               &item_name_source) == 1);
    assert(theron_v1_world_bind_track02_item_name_source(
               world, &item_name_source, variant) == 1);

    for (int i = 0; i < world->object_count; ++i) {
        Theron_V1_Object *object = &world->objects[i];
        Theron_V1_Object saved_object;
        Theron_V1_InventorySourceRecord saved_inventory_source;
        Theron_V1_Champion *champion;
        uint8_t saved_inventory[THERON_INVENTORY_SLOTS];
        Theron_V1_BootRuntimeInputReceipt input_receipt;
        int saved_x, saved_y, saved_dir, saved_level;
        int approach_found = 0;
        int suppressed_count = 0;

        if (object->dungeon_id != dungeon_id ||
            !object->source_origin_valid || !object->source_property_valid ||
            (object->source_category != THERON_CAT_WEAPON &&
             object->source_category != THERON_CAT_CLOTHING &&
             object->source_category != THERON_CAT_SCROLL &&
             object->source_category != THERON_CAT_POTION &&
             object->source_category != THERON_CAT_MISC) ||
            (object->flags & (THERON_OBJ_F_PICKED_UP |
                              THERON_OBJ_F_DESTROYED)))
            continue;
        /* Count category-local type zero and exercise it using the dedicated
         * compact ID, while keeping its raw value in the source receipt. */
        if (object->item_index == THERON_ITEM_NONE) {
            ++zero_id_records;
        }
        saved_object = *object;
        saved_x = world->party.leader_x;
        saved_y = world->party.leader_y;
        saved_dir = world->party.leader_dir;
        saved_level = world->current_level;
        world->current_level = object->level;
        for (int dir = 0; dir < THERON_DIR_COUNT; ++dir) {
            int px = object->x - g_theron_dir_dx[dir];
            int py = object->y - g_theron_dir_dy[dir];
            const Theron_V1_Level *level =
                &world->levels[dungeon_id - 1][object->level];
            if (px >= 0 && py >= 0 && px < level->width &&
                py < level->height &&
                level->squares[py][px] == THERON_SQUARE_FLOOR) {
                theron_v1_party_place(world, px, py, dir);
                approach_found = 1;
                break;
            }
        }
        if (!approach_found) {
            world->current_level = saved_level;
            if (object->item_index == THERON_ITEM_NONE) {
                const Theron_V1_Level *level =
                    &world->levels[dungeon_id - 1][object->level];
                unsigned int incoming_teleporters = 0u;
                const uint8_t north = object->y > 0
                    ? level->source_tiles[object->y - 1][object->x] : 0xffu;
                const uint8_t east = object->x + 1 < level->width
                    ? level->source_tiles[object->y][object->x + 1] : 0xffu;
                const uint8_t south = object->y + 1 < level->height
                    ? level->source_tiles[object->y + 1][object->x] : 0xffu;
                const uint8_t west = object->x > 0
                    ? level->source_tiles[object->y][object->x - 1] : 0xffu;
                const uint8_t north_square = object->y > 0
                    ? level->squares[object->y - 1][object->x] : 0xffu;
                const uint8_t east_square = object->x + 1 < level->width
                    ? level->squares[object->y][object->x + 1] : 0xffu;
                const uint8_t south_square = object->y + 1 < level->height
                    ? level->squares[object->y + 1][object->x] : 0xffu;
                const uint8_t west_square = object->x > 0
                    ? level->squares[object->y][object->x - 1] : 0xffu;
                printf("  %s deferred raw-type-zero source: dungeon=%d "
                       "level=%d pos=(%d,%d) ref=%04x category=%u "
                       "tile=%02x N/E/S/W=%02x/%02x/%02x/%02x "
                       "square=%u N/E/S/W=%u/%u/%u/%u\n",
                       variant == 1 ? "JP" : "US", dungeon_id,
                       object->level, object->x, object->y,
                       object->source_ref, object->source_category,
                       level->source_tiles[object->y][object->x],
                       north, east, south, west,
                       level->squares[object->y][object->x],
                       north_square, east_square, south_square, west_square);
                for (int j = 0; j < world->object_count; ++j) {
                    const Theron_V1_Object *teleporter =
                        &world->objects[j];
                    int target_level;
                    int target_x;
                    int target_y;
                    if (teleporter->type != THERON_OBJTYPE_TELEPORTER ||
                        teleporter->dungeon_id != dungeon_id ||
                        !(teleporter->flags &
                          THERON_OBJ_F_TRACK02_COORD_LINK))
                        continue;
                    target_level = (teleporter->linked_id >> 10) & 0x3f;
                    target_x = teleporter->linked_id & 0x1f;
                    target_y = (teleporter->linked_id >> 5) & 0x1f;
                    if (target_level == object->level &&
                        target_x == object->x && target_y == object->y) {
                        ++incoming_teleporters;
                        printf("    incoming authentic teleporter: "
                               "level=%d pos=(%d,%d) ref=%04x active=%u\n",
                               teleporter->level, teleporter->x, teleporter->y,
                               teleporter->source_ref, teleporter->state);
                    }
                }
                printf("    direct Track 02 coordinate teleporter links: %u\n",
                       incoming_teleporters);
                for (int map_level = 0;
                     map_level < THERON_MAX_LEVELS_PER_DUNGEON;
                     ++map_level) {
                    const Theron_V1_Level *same_cell_level;
                    if (!world->level_loaded[dungeon_id - 1][map_level])
                        continue;
                    same_cell_level =
                        &world->levels[dungeon_id - 1][map_level];
                    if (object->x >= same_cell_level->width ||
                        object->y >= same_cell_level->height)
                        continue;
                    printf("    same-coordinate source map: level=%d "
                           "tile=%02x square=%u\n", map_level,
                           same_cell_level->source_tiles[object->y]
                                                       [object->x],
                           same_cell_level->squares[object->y][object->x]);
                }
                for (unsigned int source_index = 0u;
                     source_index < world->source_object_count;
                     ++source_index) {
                    const Theron_V1_SourceObjectRecord *source =
                        &world->source_objects[source_index];
                    int distance;
                    if (source->dungeon_id != dungeon_id ||
                        source->level != object->level ||
                        (source->category != THERON_CAT_DOOR &&
                         source->category != THERON_CAT_TELEPORTER &&
                         source->category != THERON_CAT_ACTUATOR))
                        continue;
                    distance = abs(source->x - object->x) +
                               abs(source->y - object->y);
                    if (distance != 1) continue;
                    printf("    adjacent source control: category=%u "
                           "ref=%04x pos=(%d,%d) raw=",
                           source->category, source->source_ref,
                           source->x, source->y);
                    for (unsigned int byte_index = 0u;
                         byte_index < source->raw_size; ++byte_index)
                        printf("%02x", source->raw[byte_index]);
                    putchar('\n');
                    if (source->category == THERON_CAT_ACTUATOR &&
                        source->raw_size >= 8u) {
                        Theron_Actuator actuator;
                        assert(theron_v1_track02_actuator_decode(
                                   source->raw, &actuator) == 0);
                        printf("      decoded adjacent actuator: type=%u "
                               "value=%u effect=%u target=(%u,%u) "
                               "facing=%u local=%u\n",
                               actuator.type, actuator.value,
                               actuator.effect, actuator.target_x,
                               actuator.target_y, actuator.target_facing,
                               actuator.local_multiple);
                    }
                }
                ++zero_id_deferred;
            }
            continue;
        }

        /* TAKE walks carryable occurrences in authentic object-table order.
         * Temporarily treat preceding co-located occurrences as already
         * carried so this test reaches the selected authentic source record;
         * restore every flag before leaving the case. The source records,
         * item bytes, property rows and target coordinates remain untouched. */
        for (int j = 0; j < i; ++j) {
            Theron_V1_Object *earlier = &world->objects[j];
            if (earlier->dungeon_id == object->dungeon_id &&
                earlier->level == object->level &&
                earlier->x == object->x && earlier->y == object->y &&
                !(earlier->flags & (THERON_OBJ_F_PICKED_UP |
                                    THERON_OBJ_F_DESTROYED)) &&
                (earlier->source_category == THERON_CAT_WEAPON ||
                 earlier->source_category == THERON_CAT_CLOTHING ||
                 earlier->source_category == THERON_CAT_SCROLL ||
                 earlier->source_category == THERON_CAT_POTION ||
                 earlier->source_category == THERON_CAT_MISC)) {
                assert(suppressed_count < world->object_count);
                suppressed_indices[suppressed_count++] = j;
                earlier->flags |= THERON_OBJ_F_PICKED_UP;
            }
        }

        champion = &world->party.champions[world->party.active_slot];
        memcpy(saved_inventory, champion->inventory, sizeof(saved_inventory));
        memset(&saved_inventory_source, 0, sizeof(saved_inventory_source));
        {
            uint8_t saved_raw_byte = object->source_raw[0];
            object->source_raw[0] ^= 1u;
            assert(theron_v1_click_route(world, object->x, object->y,
                                         THERON_CMD_TAKE) == -1);
            assert(memcmp(champion->inventory, saved_inventory,
                          sizeof(saved_inventory)) == 0);
            assert(!(object->flags & THERON_OBJ_F_PICKED_UP));
            object->source_raw[0] = saved_raw_byte;
        }
        {
            uint8_t saved_property_byte = object->source_property[0];
            object->source_property[0] ^= 1u;
            assert(theron_v1_click_route(world, object->x, object->y,
                                         THERON_CMD_TAKE) == -1);
            assert(memcmp(champion->inventory, saved_inventory,
                          sizeof(saved_inventory)) == 0);
            assert(!(object->flags & THERON_OBJ_F_PICKED_UP));
            object->source_property[0] = saved_property_byte;
        }
        assert(theron_v1_boot_runtime_handle_m12_input_with_inventory_slot(
                   world, NULL, M12_MENU_INPUT_PICKUP_ITEM, -1,
                   &input_receipt) == 1);
        assert(input_receipt.picked_up == 1);
        {
            int inventory_slot = input_receipt.inventory_slot;
            const uint8_t *object_name = NULL;
            const uint8_t *inventory_name = NULL;
            size_t object_name_size = 0u;
            size_t inventory_name_size = 0u;
            assert(inventory_slot >= 0 &&
                   inventory_slot < THERON_INVENTORY_SLOTS);
            for (int slot = 0; slot < THERON_INVENTORY_SLOTS; ++slot) {
                if (slot != inventory_slot)
                    assert(champion->inventory[slot] == saved_inventory[slot]);
            }
            assert(theron_v1_inventory_id_matches_source_type(
                champion->inventory[inventory_slot],
                object->source_item_type));
            assert(world->inventory_source[world->party.active_slot]
                       [inventory_slot].valid);
            assert(theron_v1_world_object_item_name_raw(
                world, object, &object_name, &object_name_size));
            assert(theron_v1_world_inventory_source_track02_item_name_raw(
                world, world->party.active_slot, inventory_slot,
                &inventory_name, &inventory_name_size));
            assert(object_name_size == inventory_name_size);
            assert(memcmp(object_name, inventory_name, object_name_size) == 0);
            assert(theron_v1_boot_runtime_handle_m12_input_with_inventory_slot(
                       world, NULL, M12_MENU_INPUT_INVENTORY_TOGGLE, -1,
                       &input_receipt) == 1);
            assert(input_receipt.inventory_selected == 1);
            assert(input_receipt.inventory_slot == inventory_slot);
            saved_inventory_source =
                world->inventory_source[world->party.active_slot]
                                       [inventory_slot];
            assert(saved_inventory_source.source_origin_valid);
            assert(saved_inventory_source.source_dungeon ==
                   object->source_dungeon);
            assert(saved_inventory_source.source_level ==
                   object->source_level);
            assert(saved_inventory_source.source_x == object->source_x);
            assert(saved_inventory_source.source_y == object->source_y);
            assert(saved_inventory_source.source_ref == object->source_ref);
            assert(saved_inventory_source.source_raw_size ==
                   object->source_raw_size);
            assert(memcmp(saved_inventory_source.source_raw,
                          object->source_raw, object->source_raw_size) == 0);
            assert(saved_inventory_source.property_valid);
            assert(memcmp(saved_inventory_source.property,
                          object->source_property,
                          sizeof(object->source_property)) == 0);

            /* A compact ID detached from its source occurrence must not be
             * moved together with that occurrence into another inventory
             * slot. */
            {
                uint8_t saved_compact_id = champion->inventory[inventory_slot];
                int other_slot =
                    (inventory_slot + 1) % THERON_INVENTORY_SLOTS;
                uint8_t saved_other_id = champion->inventory[other_slot];
                Theron_V1_InventorySourceRecord saved_compact_source =
                    world->inventory_source[world->party.active_slot]
                                           [inventory_slot];
                Theron_V1_InventorySourceRecord saved_other_source =
                    world->inventory_source[world->party.active_slot]
                                           [other_slot];
                uint8_t mismatched_compact_id;

                champion->inventory[inventory_slot] =
                    saved_compact_id == THERON_ITEM_SOURCE_TYPE_ZERO
                        ? (uint8_t)(THERON_ITEM_SOURCE_TYPE_ZERO - 1)
                        : (uint8_t)(saved_compact_id + 1u);
                mismatched_compact_id = champion->inventory[inventory_slot];
                assert(theron_v1_swap_inventory_source_slots(
                           world, world->party.active_slot, inventory_slot,
                           other_slot) == -1);
                assert(champion->inventory[inventory_slot] ==
                       mismatched_compact_id);
                assert(champion->inventory[other_slot] == saved_other_id);
                assert(memcmp(&world->inventory_source[world->party.active_slot]
                                                      [inventory_slot],
                              &saved_compact_source,
                              sizeof(saved_compact_source)) == 0);
                assert(memcmp(&world->inventory_source[world->party.active_slot]
                                                      [other_slot],
                              &saved_other_source,
                              sizeof(saved_other_source)) == 0);
                champion->inventory[inventory_slot] = saved_compact_id;
            }

            /* A changed authentic property row must prevent reinsertion into
             * the live inventory and leave the source occurrence untouched. */
            world->inventory_source[world->party.active_slot]
                                   [inventory_slot].property[0] ^= 1u;
            assert(theron_v1_swap_inventory_source_slots(
                       world, world->party.active_slot, inventory_slot,
                       (inventory_slot + 1) % THERON_INVENTORY_SLOTS) == -1);
            assert(theron_v1_drop_inventory_source_item(
                       world, world->party.active_slot, inventory_slot,
                       object->x, object->y) == -1);
            assert(object->flags & THERON_OBJ_F_PICKED_UP);
            world->inventory_source[world->party.active_slot]
                                   [inventory_slot] = saved_inventory_source;
            assert(theron_v1_boot_runtime_handle_m12_input_with_inventory_slot(
                       world, NULL, M12_MENU_INPUT_DROP_ITEM, inventory_slot,
                       &input_receipt) == 1);
            assert(input_receipt.dropped == 1);
            assert(!(object->flags & THERON_OBJ_F_PICKED_UP));
            assert(object->x == world->party.leader_x &&
                   object->y == world->party.leader_y);
            assert(object->source_ref == saved_object.source_ref);
            assert(object->source_raw_size == saved_object.source_raw_size);
            assert(memcmp(object->source_raw, saved_object.source_raw,
                          saved_object.source_raw_size) == 0);
            memcpy(champion->inventory, saved_inventory,
                   sizeof(saved_inventory));
            memset(&world->inventory_source[world->party.active_slot]
                                            [inventory_slot],
                   0, sizeof(world->inventory_source[0][0]));
            ++tested;
            if (object->item_index == THERON_ITEM_NONE) ++zero_id_tested;
        }
        *object = saved_object;
        for (int j = 0; j < suppressed_count; ++j) {
            world->objects[suppressed_indices[j]].flags &=
                ~THERON_OBJ_F_PICKED_UP;
        }
        world->current_level = saved_level;
        theron_v1_party_place(world, saved_x, saved_y, saved_dir);
    }
    assert(tested > 0u);
    assert(zero_id_tested + zero_id_deferred == zero_id_records);
    printf("  authentic %s dungeon %d TAKE/DROP property-integrity cases: %u "
           "(type-zero records tested/deferred: %u/%u)\n",
           variant == 1 ? "JP" : "US", dungeon_id, tested,
           zero_id_tested, zero_id_deferred);
    free(suppressed_indices);
    free(world);
}

int main(void) {
    uint8_t *raw;
    size_t raw_size = 0u;
    printf("test_theron_v1_track02_dungeon_loader\n");

    test_generator_binding_rejects_non_source_records();
    test_world_load_rejects_invalid_directory_envelope();
    test_object_binding_rejects_unverified_locations();
    test_jp_rev1_iso_empty_suffix_dungeon_boundary();
    test_jp_cue_iso_map_source();

    const char *jp_path = find_jp_track02();
    if (jp_path) {
        size_t jp_ud_size = 0;
        uint8_t *jp_ud = load_track02_ud(jp_path, &jp_ud_size);
        if (jp_ud) {
            raw = load_raw_bytes(jp_path, &raw_size);
            assert(raw != NULL);
            test_all_jp_dungeons(jp_ud, jp_ud_size, raw, raw_size);
            printf("  authentic JP pit-target party actuator events coalesced: %u\n",
                   assert_real_pit_target_events_coalesce(
                       jp_ud, jp_ud_size, raw, raw_size,
                       THERON_TRACK02_VARIANT_JP_BIN,
                       THERON_TRACK02_MD5_JP_BIN));
            test_authentic_jp_akutuba_coordinate_teleporter(
                jp_ud, jp_ud_size, raw, raw_size);
            test_authentic_coordinate_teleporter_movement_corpus(
                jp_ud, jp_ud_size, raw, raw_size, 1);
            test_real_item_name_sources(jp_ud, jp_ud_size, 1);
            for (int dungeon_id = 1;
                 dungeon_id <= THERON_DUNGEON_COUNT; ++dungeon_id) {
                test_authentic_take_requires_matching_item_record(
                    jp_ud, jp_ud_size, raw, raw_size, 1, dungeon_id);
            }
            test_real_sarmon_track19_mapping(
                jp_ud, jp_ud_size, raw, raw_size,
                THERON_TRACK02_VARIANT_JP_BIN);
            free(raw);
            free(jp_ud);
        }
    } else {
        printf("  SKIP: Japanese Track 02 BIN not found\n");
    }

    const char *clonecd_path = getenv("FIRESTAFF_THERON_TRACK02_CLONECD_RAW");
    if (clonecd_path && clonecd_path[0])
        test_real_clonecd_dungeons(clonecd_path);

    const char *path = find_track02();
    if (!path) {
        printf("  SKIP: US Track 02 BIN not found\n");
        return 77;
    }
    size_t ud_size = 0;
    uint8_t *ud = load_track02_ud(path, &ud_size);
    if (!ud) {
        printf("  SKIP: could not load Track 02\n");
        return 77;
    }
    raw = load_raw_bytes(path, &raw_size);
    assert(raw != NULL);
    test_all_dungeons(ud, ud_size, raw, raw_size);
    printf("  authentic US pit-target party actuator events coalesced: %u\n",
           assert_real_pit_target_events_coalesce(
               ud, ud_size, raw, raw_size,
               THERON_TRACK02_VARIANT_US_BIN,
               THERON_TRACK02_MD5_US_BIN));
    test_authentic_coordinate_teleporter_movement_corpus(
        ud, ud_size, raw, raw_size, 2);
    if (g_jp_stair_party_actuator_census_valid) {
        unsigned int target_source_record_differences = 0u;
        assert(g_us_stair_party_actuator_census_valid);
        assert(g_jp_stair_party_actuator_count ==
               g_us_stair_party_actuator_count);
        for (unsigned int i = 0u; i < g_us_stair_party_actuator_count; ++i) {
            Theron_StairPartyActuatorOccurrence us =
                g_us_stair_party_actuators[i];
            Theron_StairPartyActuatorOccurrence jp =
                g_jp_stair_party_actuators[i];
            assert(us.target_source_count == jp.target_source_count);
            if (memcmp(us.target_sources, jp.target_sources,
                       sizeof(us.target_sources)) != 0) {
                ++target_source_record_differences;
                assert(us.dungeon == 4u && us.level == 1u && us.x == 6u &&
                       us.y == 11u && us.target_x == 1u &&
                       us.target_y == 9u && us.target_source_count == 1u &&
                       jp.target_source_count == 1u &&
                       us.target_sources[0].category == 2u &&
                       jp.target_sources[0].category == 2u &&
                       us.target_sources[0].source_ref == 0x0803u &&
                       jp.target_sources[0].source_ref == 0x0803u &&
                       us.target_sources[0].source_index == 3u &&
                       jp.target_sources[0].source_index == 3u &&
                       us.target_sources[0].next_ref ==
                       jp.target_sources[0].next_ref &&
                       us.target_sources[0].position ==
                       jp.target_sources[0].position &&
                       us.target_sources[0].raw_size == 4u &&
                       jp.target_sources[0].raw_size == 4u &&
                       memcmp(us.target_sources[0].raw,
                              (const uint8_t[]){0xfe, 0xff, 0x09, 0x02},
                              4u) == 0 &&
                       memcmp(jp.target_sources[0].raw,
                              (const uint8_t[]){0xfe, 0xff, 0x31, 0x06},
                              4u) == 0);
            }
            memset(us.target_sources, 0, sizeof(us.target_sources));
            memset(jp.target_sources, 0, sizeof(jp.target_sources));
            assert(memcmp(&us, &jp, sizeof(us)) == 0);
        }
        assert(target_source_record_differences == 1u);
        printf("  authentic US/JP stair-hosted party actuator source "
               "records and decoded fields match (%u records); one target "
               "source raw record is region-specific; semantics remain "
               "unbound\n", g_us_stair_party_actuator_count);
    }
    test_real_us_iso_dungeons_against_raw(ud, ud_size);
    test_real_item_name_sources(ud, ud_size, 2);
    for (int dungeon_id = 1;
         dungeon_id <= THERON_DUNGEON_COUNT; ++dungeon_id) {
        test_authentic_take_requires_matching_item_record(
            ud, ud_size, raw, raw_size, 2, dungeon_id);
    }
    test_real_sarmon_track19_mapping(
        ud, ud_size, raw, raw_size, THERON_TRACK02_VARIANT_US_BIN);
    test_authentic_coordinate_teleporter_without_endpoint(
        ud, ud_size, raw, raw_size);
    test_real_bank_reload_clears_stale_levels(ud, ud_size);
    test_real_source_ledgers_survive_other_dungeon_reload(ud, ud_size);
    test_real_campaign_source_capacity(ud, ud_size);

    test_authenticated_world_spawn_binding(path, jp_path);
    free(raw);
    free(ud);
    printf("PASS\n");
    return 0;
}

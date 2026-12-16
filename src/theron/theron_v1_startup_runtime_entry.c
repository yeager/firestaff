#include "theron_v1_startup_runtime_entry.h"

#include "theron_v1_boot.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_mechanics.h"
#include "theron_v1_track02_dungeon_loader.h"
#include "theron_v1_stage2_runtime_handoff.h"
#include "theron_v1_track02.h"
#include "theron_v1_track02_creature_spawn.h"
#include "theron_v1_track02_item_name_source.h"
#include "theron_v1_champions.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int theron_v1_startup_runtime_has_verified_track02_request(
    const uint8_t *hucard_rom,
    size_t hucard_rom_size,
    const char *md5_hex);

static int theron_v1_startup_runtime_has_declared_track02_identity(
    const char *md5_hex);

typedef struct {
    const uint8_t *hucard_rom;
    size_t hucard_rom_size;
    const char *md5_hex;
} Theron_V1StartupRuntimeLevelLoadContext;

/* Source-only handoff for interactive raw Track 02 forcefield entry. The
 * loader consumes authentic map/thing bytes; visual and host-item consumers
 * remain separate gates. */
int theron_v1_startup_runtime_load_source_dungeon(
    Theron_V1_World *world, const uint8_t *track02, size_t track02_size,
    const char *md5_hex, Theron_DungeonID dungeon_id,
    char *receipt, size_t receipt_cap) {
    Theron_Track02Variant variant;
    Theron_Track02Variant dungeon_data_variant;
    Theron_DungeonLoadResult load_result;
    Theron_Track02SpawnSource spawn_source;
    Theron_Track02ItemNameSource item_name_source;
    uint8_t *user_data;
    size_t sectors, user_size, i;
    int iso_pregap_normalized = 0;
    int loaded;

    if (!world || !track02 || !track02_size || !md5_hex ||
        dungeon_id < THERON_DUNGEON_1_AKUTUBA ||
        dungeon_id > THERON_DUNGEON_COUNT) return 0;
    variant = theron_v1_track02_variant_for_md5(md5_hex);
    if (variant != THERON_TRACK02_VARIANT_JP_BIN &&
        variant != THERON_TRACK02_VARIANT_US_BIN &&
        variant != THERON_TRACK02_VARIANT_US_CLONECD_RAW &&
        variant != THERON_TRACK02_VARIANT_US_ISO &&
        !(variant == THERON_TRACK02_VARIANT_JP_REV1_ISO &&
          strcmp(md5_hex, THERON_TRACK02_MD5_JP_ISO) == 0)) return 0;
    /* Bind the regional raw spawn records before converting the BIN into a
     * user-data view.  This is the source-record -> live-world boundary;
     * RNG, AI, combat, generator, T700 and T900 consumers remain separate
     * gates.  JP source records are retained, while their runtime category
     * consumer remains closed in theron_v1_world_track02_spawn_category(). */
    memset(&spawn_source, 0, sizeof(spawn_source));
    if (variant == THERON_TRACK02_VARIANT_US_BIN ||
        variant == THERON_TRACK02_VARIANT_JP_BIN) {
        if (track02_size % THERON_TRACK02_RAW_SECTOR_BYTES != 0u) return 0;
        Theron_V1Track02Variant spawn_variant =
            variant == THERON_TRACK02_VARIANT_US_BIN ?
                THERON_V1_TRACK02_VARIANT_US_BIN :
                THERON_V1_TRACK02_VARIANT_JP_BIN;
        if (!theron_v1_track02_decode_spawn_source(
                track02, track02_size, spawn_variant, &spawn_source) ||
            !theron_v1_world_bind_track02_spawn_source(
                world, &spawn_source, (int)variant)) return 0;
    } else if (variant == THERON_TRACK02_VARIANT_US_ISO) {
        Theron_V1Track02Variant spawn_variant =
            THERON_V1_TRACK02_VARIANT_US_BIN;
        if (!theron_v1_track02_decode_spawn_source_iso(
                track02, track02_size, spawn_variant, &spawn_source) ||
            !theron_v1_world_bind_track02_spawn_source(
                world, &spawn_source, (int)spawn_variant)) return 0;
        /* Retail US ISO is the byte-identical raw user-data stream after
         * raw Track 02's 225-sector pregap. The prefix below restores only
         * that absent raw-BIN coordinate space. */
        const size_t pregap_bytes = 225u * THERON_TRACK02_RAW_USER_DATA_BYTES;
        if (track02_size > SIZE_MAX - pregap_bytes) return 0;
        user_size = pregap_bytes + track02_size;
        user_data = (uint8_t *)calloc(user_size, 1u);
        if (!user_data) return 0;
        memcpy(user_data + pregap_bytes, track02, track02_size);
        dungeon_data_variant = THERON_TRACK02_VARIANT_US_BIN;
        iso_pregap_normalized = 1;
        goto load_dungeon;
    } else if (variant == THERON_TRACK02_VARIANT_JP_REV1_ISO) {
        Theron_V1Track02Variant spawn_variant =
            THERON_V1_TRACK02_VARIANT_JP_BIN;
        if (!theron_v1_track02_decode_spawn_source_iso(
                track02, track02_size, spawn_variant, &spawn_source) ||
            !theron_v1_world_bind_track02_spawn_source(
                world, &spawn_source, (int)spawn_variant)) return 0;
        /* The authenticated full JP CUE projection is byte-identical to
         * JP raw Track 02 after INDEX 01 at sector 224. Restore only that
         * omitted address prefix; source decoders then run as JP BIN against
         * the verified original bytes. This projection carries no raw-sector
         * witness; the exact ISO hash and source marker authenticate the
         * spawn-record projection above. */
        const size_t pregap_bytes = 224u * THERON_TRACK02_RAW_USER_DATA_BYTES;
        if (track02_size > SIZE_MAX - pregap_bytes) return 0;
        user_size = pregap_bytes + track02_size;
        user_data = (uint8_t *)calloc(user_size, 1u);
        if (!user_data) return 0;
        memcpy(user_data + pregap_bytes, track02, track02_size);
        dungeon_data_variant = THERON_TRACK02_VARIANT_JP_BIN;
        iso_pregap_normalized = 1;
        goto load_dungeon;
    }
    /* JP is an authenticated raw MODE1/2352 image.  It shares the sector
     * extraction route below with US BIN, but intentionally does not bind
     * the US-only spawn-record consumer above.  Routing it through the ISO
     * branch would reject its verified raw bytes before the native map and
     * thing decoder can see them. */
    sectors = track02_size / THERON_TRACK02_RAW_SECTOR_BYTES;
    if (!sectors || sectors > SIZE_MAX / THERON_TRACK02_RAW_USER_DATA_BYTES) return 0;
    user_size = sectors * THERON_TRACK02_RAW_USER_DATA_BYTES;
    user_data = (uint8_t *)malloc(user_size);
    if (!user_data) return 0;
    for (i = 0u; i < sectors; ++i) {
        memcpy(user_data + i * THERON_TRACK02_RAW_USER_DATA_BYTES,
               track02 + i * THERON_TRACK02_RAW_SECTOR_BYTES +
                   THERON_TRACK02_RAW_USER_DATA_OFFSET,
               THERON_TRACK02_RAW_USER_DATA_BYTES);
    }
    dungeon_data_variant = variant;

load_dungeon:
    /* Every quest block owns a different 66-entry name table.  Bind all
     * seven from this authenticated regional medium so a later dungeon
     * transition never borrows dungeon 7's old host table or another
     * region's labels. */
    for (i = 1u; i <= THERON_DUNGEON_COUNT; ++i) {
        int item_name_variant =
            dungeon_data_variant == THERON_TRACK02_VARIANT_JP_BIN ? 1 :
            dungeon_data_variant == THERON_TRACK02_VARIANT_US_CLONECD_RAW
                ? 3 : 2;
        if (!theron_v1_track02_decode_item_name_source(
                user_data, user_size, item_name_variant, (unsigned int)i,
                &item_name_source) ||
            !theron_v1_world_bind_track02_item_name_source(
                world, &item_name_source,
                item_name_variant == 3 ? 2 : item_name_variant)) {
            free(user_data);
            return 0;
        }
    }
    memset(&load_result, 0, sizeof(load_result));
    loaded = theron_v1_track02_load_full_dungeon_for_variant(
        world, (int)dungeon_id, user_data, user_size, dungeon_data_variant,
        &load_result);
    free(user_data);
    if (loaded != 0 || load_result.levels_loaded < 1) return 0;
    world->current_dungeon = (int)dungeon_id;
    world->current_level = 0;
    if (!world->level_loaded[(int)dungeon_id - 1][0]) return 0;
    theron_v1_party_place(world,
                          world->levels[(int)dungeon_id - 1][0].start_x,
                          world->levels[(int)dungeon_id - 1][0].start_y,
                          world->levels[(int)dungeon_id - 1][0].start_dir);
    if (receipt && receipt_cap > 0u) {
        snprintf(receipt, receipt_cap,
                 "Track 02 %s source handoff: dungeon=%d maps=%d objects=%u; visual capture remains gated",
                 iso_pregap_normalized ? "ISO user-data" : "raw",
                 (int)dungeon_id, load_result.levels_loaded,
                 world->source_object_count);
    }
    return 1;
}

static void theron_v1_startup_copy_object_anchor_receipt(
    int out_status[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint32_t out_hash[THERON_TRACK02_MAX_BANK_ANCHORS],
    const int in_status[THERON_TRACK02_MAX_BANK_ANCHORS],
    const uint32_t in_hash[THERON_TRACK02_MAX_BANK_ANCHORS]);

static void theron_v1_startup_copy_level_anchor_receipt_u64(
    int out_status[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint64_t out_raw_offsets[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint64_t out_user_data_offsets[THERON_TRACK02_MAX_BANK_ANCHORS],
    int out_user_data_valid[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint16_t out_width[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint16_t out_height[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint32_t out_seed[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint16_t out_level_index[THERON_TRACK02_MAX_BANK_ANCHORS],
    const int in_status[THERON_TRACK02_MAX_BANK_ANCHORS],
    const uint64_t in_raw_offsets[THERON_TRACK02_MAX_BANK_ANCHORS],
    const uint64_t in_user_data_offsets[THERON_TRACK02_MAX_BANK_ANCHORS],
    const int in_user_data_valid[THERON_TRACK02_MAX_BANK_ANCHORS],
    const uint16_t in_width[THERON_TRACK02_MAX_BANK_ANCHORS],
    const uint16_t in_height[THERON_TRACK02_MAX_BANK_ANCHORS],
    const uint32_t in_seed[THERON_TRACK02_MAX_BANK_ANCHORS],
    const uint16_t in_level_index[THERON_TRACK02_MAX_BANK_ANCHORS]);

static uint32_t theron_v1_startup_runtime_fnv1a32(const uint8_t *bytes,
                                                   size_t byte_count) {
    uint32_t hash = 2166136261u;
    size_t i;

    if (!bytes && byte_count != 0u) return 0u;
    for (i = 0u; i < byte_count; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

/* The only original dynamic stage-two CD_READ proved so far is the JP/US
 * one-sector stage-three load. Direct runtime entry must verify its physical
 * `$3800` BRK $ff bytes too, rather than trusting a previously built startup
 * receipt. No descriptor semantics are admitted at this boundary. */
static int theron_v1_startup_runtime_stage3_loader_ready(
    const uint8_t *track02_data,
    size_t track02_size,
    const char *md5_hex) {
    Theron_Track02Variant variant;
    Theron_V1Stage2RuntimeHandoff stage2_handoff;

    if (!track02_data || track02_size == 0u || !md5_hex || !md5_hex[0]) {
        return 0;
    }
    variant = theron_v1_track02_variant_for_md5(md5_hex);
    if (variant != THERON_TRACK02_VARIANT_JP_BIN &&
        variant != THERON_TRACK02_VARIANT_US_BIN &&
        variant != THERON_TRACK02_VARIANT_US_CLONECD_RAW) {
        return 1;
    }
    memset(&stage2_handoff, 0, sizeof(stage2_handoff));
    return theron_v1_stage2_runtime_handoff_from_original_media(
               track02_data, track02_size, md5_hex, &stage2_handoff) &&
           stage2_handoff.ipl_preload_local_read_verified &&
           stage2_handoff.ipl_preload_cpu_address == 0x40cdu &&
           stage2_handoff.ipl_preload_destination == 0x3000u &&
           stage2_handoff.ipl_preload_record_proven &&
           stage2_handoff.ipl_preload_record == 0x0003e3u &&
           stage2_handoff.ipl_preload_sector_count == 2u &&
           stage2_handoff.ipl_preload_returns_to_ipl_proven &&
           stage2_handoff.ipl_preload_user_data_bytes == 4096u &&
           stage2_handoff.ipl_preload_first_nonzero_offset == 243u &&
           stage2_handoff.ipl_preload_nonzero_byte_count == 2911u &&
           stage2_handoff.ipl_preload_user_data_hash != 0u &&
           stage2_handoff.stage2_cd_exec_table_verified &&
           stage2_handoff.stage2_cd_read_setup_verified &&
           stage2_handoff.stage2_post_read_transfer_verified &&
           stage2_handoff.work_ram_cleared_before_entry &&
           stage2_handoff.cleared_work_ram_start == 0x2700u &&
           stage2_handoff.cleared_work_ram_bytes == 0x1100u &&
           stage2_handoff.cleared_work_ram_end == 0x3800u &&
           stage2_handoff.physical_stage3_entry_verified &&
           stage2_handoff.stage3_entry_opcode == 0x00u &&
           stage2_handoff.stage3_irq2_selector == 0xffu &&
           stage2_handoff.stage3_continuation_address == 0x3802u &&
           stage2_handoff.stage3_mode1_header_verified &&
           stage2_handoff.stage3_selector_catalog_complete &&
           stage2_handoff.stage3_resolved_descriptor_selector_count != 0u &&
           stage2_handoff.stage3_out_of_bounds_descriptor_selector_count == 0u &&
           stage2_handoff.stage3_resolved_descriptor_selector_count ==
               stage2_handoff.stage3_nonzero_descriptor_selector_count &&
           stage2_handoff.stage3_resolved_descriptor_selector_hash != 0u &&
           stage2_handoff.stage3_first_descriptor_record_boundary_verified &&
           stage2_handoff.stage3_first_descriptor_raw_sector ==
               stage2_handoff.stage3_cd_read_raw_sector &&
           stage2_handoff.stage3_first_descriptor_user_data_offset ==
               stage2_handoff.stage3_cd_read_user_data_offset &&
           stage2_handoff.stage3_first_descriptor_user_data_bytes ==
               stage2_handoff.user_data_bytes &&
           stage2_handoff.stage3_first_descriptor_user_data_hash ==
               stage2_handoff.user_data_hash &&
           !stage2_handoff.stage3_first_descriptor_semantics_proven;
}

/* The JP cold route writes $3F=1, $40=0, $41=0 at
 * $41F2/$41F6/$41FA. Its first map square is an open coordinate
 * teleporter. $C1FC copies the initial pose and $C2AF copies the
 * source destination. The seven quest banks share the checked initial
 * route, with a different first link byte in quest 7. The cold trace
 * establishes execution only for Akutuba. See the source locks.
 */
static int theron_v1_startup_apply_initializer_route(
    Theron_V1_World *world, const uint8_t *media, size_t media_size,
    const char *md5_hex, Theron_DungeonID dungeon_id) {
    Theron_V1_Level *level;
    const Theron_V1_Object *pad = NULL;
    int previous_pending, previous_type, previous_target, previous_x, previous_y;
    if (!world || !media || !md5_hex) return 0;
    /* The two source layouts have independently verified matching
     * initializer values and bounded first-pad routes. */
    int jp = strcmp(md5_hex, THERON_TRACK02_MD5_JP_BIN) == 0 ||
             strcmp(md5_hex, THERON_TRACK02_MD5_JP_ISO) == 0;
    int us = strcmp(md5_hex, THERON_TRACK02_MD5_US_BIN) == 0 ||
             strcmp(md5_hex, THERON_TRACK02_MD5_US_ISO) == 0;
    if (dungeon_id < THERON_DUNGEON_1_AKUTUBA ||
        dungeon_id > THERON_DUNGEON_COUNT || (!jp && !us))
        return 1;
    int dungeon_index = (int)dungeon_id - 1;
    if (!theron_v1_track02_raw_bytes_match_md5(media, media_size, md5_hex) ||
        world->current_dungeon != (int)dungeon_id || world->current_level != 0 ||
        !world->level_loaded[dungeon_index][0] || world->transition_pending)
        return 0;
    level = &world->levels[dungeon_index][0];
    if (!level->source_header_verified || level->width != 5 ||
        level->height != 7 || level->source_tiles[0][0] != 0xb8u ||
        level->source_tiles[3][2] != 0xb4u)
        return 0;
    for (int i = 0; i < world->object_count; ++i) {
        const Theron_V1_Object *o = &world->objects[i];
        if (o->dungeon_id == (int)dungeon_id && o->level == 0 &&
            o->x == 0 && o->y == 0 && o->type == THERON_OBJTYPE_TELEPORTER &&
            o->source_category == THERON_CAT_TELEPORTER &&
            (o->flags & THERON_OBJ_F_TRACK02_COORD_LINK)) {
            if (pad) return 0;
            pad = o;
        }
    }
    /* Quest 7 has $08 in the first link byte. The destination and
     * rotation bytes remain the same in all seven source records. */
    const uint8_t expected_pad[6] = {
        dungeon_id == THERON_DUNGEON_COUNT ? 0x08u : 0x00u,
        0x08u,0x62u,0x74u,0x00u,0x00u
    };
    if (!pad || pad->source_raw_size != 6u ||
        memcmp(pad->source_raw, expected_pad, sizeof expected_pad) ||
        pad->state != 1u || pad->linked_id != ((3 << 5) | 2) ||
        pad->quantity != 1u || !(pad->flags & (1u << 8)))
        return 0;
    /* The source resolver commits coordinates/facing and prepares a
     * same-level handoff. No level-entry effects are needed here. */
    {
        int old_x = world->party.leader_x, old_y = world->party.leader_y;
        int old_dir = world->party.leader_dir;
        previous_pending = world->transition_pending;
        previous_type = world->transition_type;
        previous_target = world->transition_target_level;
        previous_x = world->transition_spawn_x;
        previous_y = world->transition_spawn_y;
        theron_v1_party_place(world, 0, 0, 1);
        if (theron_v1_teleporter_resolve(world, 0, 0) < 0 ||
            !world->transition_pending ||
            world->transition_type != THERON_TRANSITION_TELEPORTER ||
            world->transition_target_level != 0 ||
            world->party.leader_x != 2 || world->party.leader_y != 3 ||
            world->party.leader_dir != 1) {
            theron_v1_party_place(world, old_x, old_y, old_dir);
            world->transition_pending = previous_pending;
            world->transition_type = previous_type;
            world->transition_target_level = previous_target;
            world->transition_spawn_x = previous_x;
            world->transition_spawn_y = previous_y;
            return 0;
        }
        world->transition_pending = 0;
        world->transition_type = 0;
        world->transition_target_level = 0;
        world->transition_spawn_x = 0;
        world->transition_spawn_y = 0;
        level->start_x = 2;
        level->start_y = 3;
        level->start_dir = 1;
        level->start_pose_provenance = jp ?
            THERON_START_POSE_PROVENANCE_JP_INITIALIZER_ROUTE :
            THERON_START_POSE_PROVENANCE_US_INITIALIZER_ROUTE;
    }
    return 1;
}

static int theron_v1_startup_runtime_level_load_callback(
    Theron_V1_World *world,
    Theron_DungeonID dungeon_id,
    void *userdata,
    char *receipt,
    size_t receipt_cap) {

    const Theron_V1StartupRuntimeLevelLoadContext *ctx =
        (const Theron_V1StartupRuntimeLevelLoadContext *)userdata;

    if (!ctx) {
        return 0;
    }
    if (theron_v1_startup_runtime_load_source_dungeon(
            world, ctx->hucard_rom, ctx->hucard_rom_size, ctx->md5_hex,
            dungeon_id, receipt, receipt_cap))
        return theron_v1_startup_apply_initializer_route(
            world, ctx->hucard_rom, ctx->hucard_rom_size, ctx->md5_hex,
            dungeon_id);
    return theron_v1_startup_runtime_load_initial_level(world,
                                                        ctx->hucard_rom,
                                                        ctx->hucard_rom_size,
                                                        ctx->md5_hex,
                                                        dungeon_id,
                                                        receipt,
                                                        receipt_cap);
}

int theron_v1_startup_runtime_load_initial_level_verified_only(
    Theron_V1_World *world,
    const uint8_t *hucard_rom,
    size_t hucard_rom_size,
    const char *md5_hex,
    Theron_DungeonID dungeon_id,
    char *receipt,
    size_t receipt_cap) {
    if (!theron_v1_startup_runtime_has_verified_track02_request(
            hucard_rom, hucard_rom_size, md5_hex)) {
        if (receipt && receipt_cap > 0u) {
            snprintf(receipt, receipt_cap,
                     "no verified Track 02 semantic runtime handoff; synthetic fallback room disabled");
        }
        return 0;
    }
    /* Production raw-BIN startup must use the same full source loader as an
     * interactive forcefield transition.  The older semantic entry below is
     * intentionally retained for ISO/capture-bound routes, but routing a
     * verified raw BIN through it here discarded the already decoded source
     * object occurrences at the direct-launch boundary. */
    if (theron_v1_startup_runtime_load_source_dungeon(
            world, hucard_rom, hucard_rom_size, md5_hex, dungeon_id,
            receipt, receipt_cap)) {
        return theron_v1_startup_apply_initializer_route(
            world, hucard_rom, hucard_rom_size, md5_hex, dungeon_id);
    }
    return theron_v1_startup_runtime_load_initial_level(
        world, hucard_rom, hucard_rom_size, md5_hex, dungeon_id,
        receipt, receipt_cap);
}

/* Receipt collection may load only into a caller-owned staging world. It does
 * not authorize publication or a live transition; those go through the
 * preflighted wrapper below. */
static int theron_v1_startup_runtime_inspect_track02_initial_level(
    Theron_V1_World *world,
    const uint8_t *hucard_rom,
    size_t hucard_rom_size,
    const char *md5_hex,
    Theron_DungeonID dungeon_id,
    char *receipt,
    size_t receipt_cap) {
    Theron_Track02BankSignal signal;
    Theron_Track02SignalStatus signal_status;
    Theron_Track02UserDataWindowCatalog user_window_catalog;
    Theron_Track02StartupTextMarkerCatalog text_marker_catalog;
    Theron_Track02LevelHandoffStatus last_semantic_status =
        THERON_TRACK02_LEVEL_HANDOFF_BAD_INPUT;
    Theron_Track02SemanticBindingStatus last_seed_status =
        THERON_TRACK02_SEMANTIC_BINDING_BAD_INPUT;
    int last_user_data_offset_valid = 0;
    size_t last_user_data_offset = 0u;
    size_t user_window_descriptor_count = 0u;
    size_t user_window_span_count = 0u;
    size_t user_window_initial_count = 0u;
    size_t startup_text_us_count = 0u;
    size_t startup_text_jp_count = 0u;
    size_t anchor;
    int tried = 0;

    if (receipt && receipt_cap > 0u) {
        receipt[0] = '\0';
    }
    if (!world || !hucard_rom || hucard_rom_size == 0u ||
        !md5_hex || md5_hex[0] == '\0') {
        if (receipt && receipt_cap > 0u) {
            snprintf(receipt, receipt_cap, "no raw Track 02 bytes");
        }
        return 0;
    }
    if (dungeon_id != THERON_DUNGEON_1_AKUTUBA) {
        if (receipt && receipt_cap > 0u) {
            snprintf(receipt, receipt_cap,
                     "Track 02 initial loader route only proves AKUTUBA level 0; selected stage has no source-locked record");
        }
        return 0;
    }
    /* This staging-only helper is intentionally usable by bounded receipt
     * fixtures. It cannot authorize a live Track 02 transition. */
    signal_status = theron_v1_track02_find_bank_signal(hucard_rom,
                                                       hucard_rom_size,
                                                       md5_hex,
                                                       &signal);
    if (signal_status != THERON_TRACK02_SIGNAL_OK) {
        if (receipt && receipt_cap > 0u) {
            snprintf(receipt,
                     receipt_cap,
                     "Track 02 bank signal %s",
                     theron_v1_track02_signal_status_name(signal_status));
        }
        return 0;
    }

    memset(&user_window_catalog, 0, sizeof(user_window_catalog));
    if (theron_v1_track02_catalog_user_data_windows(hucard_rom,
                                                    hucard_rom_size,
                                                    md5_hex,
                                                    &user_window_catalog) ==
        THERON_TRACK02_SIGNAL_OK) {
        size_t i;
        for (i = 0u; i < user_window_catalog.entry_count; ++i) {
            switch (user_window_catalog.entries[i].role) {
            case THERON_TRACK02_USER_DATA_WINDOW_BANK_DESCRIPTOR_TABLE:
                ++user_window_descriptor_count;
                break;
            case THERON_TRACK02_USER_DATA_WINDOW_POST_BOUNDARY_SPAN:
                ++user_window_span_count;
                break;
            case THERON_TRACK02_USER_DATA_WINDOW_INITIAL_LEVEL_CANDIDATE:
                ++user_window_initial_count;
                break;
            case THERON_TRACK02_USER_DATA_WINDOW_UNKNOWN:
            default:
                break;
            }
        }
    }

    memset(&text_marker_catalog, 0, sizeof(text_marker_catalog));
    if (theron_v1_track02_catalog_startup_text_markers(
            hucard_rom,
            hucard_rom_size,
            md5_hex,
            &text_marker_catalog) == THERON_TRACK02_SIGNAL_OK) {
        size_t i;
        for (i = 0u; i < text_marker_catalog.marker_count; ++i) {
            switch (text_marker_catalog.markers[i].kind) {
            case THERON_TRACK02_STARTUP_TEXT_US_RESURRECT_THERON_PROMPT:
                ++startup_text_us_count;
                break;
            case THERON_TRACK02_STARTUP_TEXT_JP_CHAMPION_ROSTER_CLUSTER:
                ++startup_text_jp_count;
                break;
            case THERON_TRACK02_STARTUP_TEXT_UNKNOWN:
            default:
                break;
            }
        }
    }

    for (anchor = 0u; anchor < signal.anchor_count; ++anchor) {
        Theron_Track02StartupSemanticHandoff semantic_handoff;
        Theron_Track02LevelHandoff semantic_level_handoff;
        Theron_Track02LevelHandoffStatus semantic_status;
        Theron_V1_Level semantic_level;

        semantic_status = theron_v1_track02_load_startup_semantic_level(
            hucard_rom,
            hucard_rom_size,
            md5_hex,
            signal.descriptor_offsets[anchor],
            dungeon_id,
            0,
            &semantic_level,
            &semantic_handoff,
            &semantic_level_handoff);
        ++tried;
        last_semantic_status = semantic_status;
        last_seed_status = semantic_handoff.seed_table_status;
        last_user_data_offset_valid =
            semantic_handoff.user_data_offset_valid;
        last_user_data_offset = semantic_handoff.user_data_offset;
        if (semantic_status == THERON_TRACK02_LEVEL_HANDOFF_OK) {
            Theron_RuntimeMediaIdentity identity;

            memset(&identity, 0, sizeof(identity));
            identity.ready = 1;
            identity.track02_variant = (int)signal.variant;
            identity.bank_anchor_index = anchor;
            identity.bank_descriptor_offset = signal.descriptor_offsets[anchor];
            identity.bank_first_value = signal.first_value;
            identity.bank_last_value = signal.last_value;
            identity.bank_stride = signal.stride;
            identity.audio_frame_ready = signal.audio_bank_id_recognized[anchor] ? 1 : 0;
            identity.audio_bank_id = signal.audio_bank_id[anchor];
            identity.audio_bank_id_offset = signal.audio_bank_id_offsets[anchor];
            identity.audio_bank_prefix_offset = signal.audio_bank_prefix_offsets[anchor];
            identity.checksum = identity.audio_bank_id ^
                (uint32_t)identity.bank_descriptor_offset ^
                ((uint32_t)identity.bank_first_value << 16) ^ identity.bank_last_value;
            world->current_dungeon = dungeon_id;
            world->current_level = 0;
            world->levels[(int)dungeon_id - 1][0] = semantic_level;
            world->level_loaded[(int)dungeon_id - 1][0] = 1;
            theron_v1_party_place(world,
                                  world->levels[(int)dungeon_id - 1][0].start_x,
                                  world->levels[(int)dungeon_id - 1][0].start_y,
                                  world->levels[(int)dungeon_id - 1][0].start_dir);
            if (!theron_v1_world_runtime_media_set_identity(world, &identity)) {
                return 0;
            }
            if (receipt && receipt_cap > 0u) {
                snprintf(receipt,
                         receipt_cap,
                         "Track 02 semantic initial level stage=%d anchor=%zu offset=0x%zx user_valid=%d user=0x%zx seed_status=%s startup_seed=0x%08x startup_level=0x%04x header=%ux%u start=(%d,%d,%d)",
                         (int)dungeon_id,
                         anchor,
                         semantic_level_handoff.absolute_offset,
                         semantic_handoff.user_data_offset_valid,
                         semantic_handoff.user_data_offset,
                         theron_v1_track02_semantic_binding_status_name(
                             semantic_handoff.seed_table_status),
                         (unsigned)semantic_handoff.startup_seed,
                         (unsigned)semantic_handoff.startup_level_index,
                         (unsigned)semantic_level_handoff.header_width,
                         (unsigned)semantic_level_handoff.header_height,
                         (int)world->levels[(int)dungeon_id - 1][0].start_x,
                         (int)world->levels[(int)dungeon_id - 1][0].start_y,
                         (int)world->levels[(int)dungeon_id - 1][0].start_dir);
            }
            return 1;
        }
    }

    if (receipt && receipt_cap > 0u) {
        snprintf(receipt,
                 receipt_cap,
                 "Track 02 semantic startup handoff scanned anchors=%zu attempts=%d last_status=%s last_seed_status=%s last_user_valid=%d last_user=0x%zx user_windows=%zu user_desc=%zu user_span=%zu user_initial=%zu text_markers=%zu text_us=%zu text_jp=%zu; no semantic runtime level claim",
                 signal.anchor_count,
                 tried,
                 theron_v1_track02_level_handoff_status_name(
                     last_semantic_status),
                 theron_v1_track02_semantic_binding_status_name(
                     last_seed_status),
                 last_user_data_offset_valid,
                 last_user_data_offset,
                 user_window_catalog.entry_count,
                 user_window_descriptor_count,
                 user_window_span_count,
                 user_window_initial_count,
                 text_marker_catalog.marker_count,
                 startup_text_us_count,
                 startup_text_jp_count);
    }
    return 0;
}

static int theron_v1_startup_runtime_try_track02_initial_level(
    Theron_V1_World *world,
    const uint8_t *hucard_rom,
    size_t hucard_rom_size,
    const char *md5_hex,
    Theron_DungeonID dungeon_id,
    char *receipt,
    size_t receipt_cap) {

    if (!theron_v1_startup_runtime_stage3_loader_ready(
            hucard_rom, hucard_rom_size, md5_hex)) {
        if (receipt && receipt_cap > 0u) {
            snprintf(receipt, receipt_cap,
                     "stage-three loader bytes rejected; Track 02 runtime route blocked");
        }
        return 0;
    }
    return theron_v1_startup_runtime_inspect_track02_initial_level(
        world, hucard_rom, hucard_rom_size, md5_hex, dungeon_id, receipt,
        receipt_cap);
}

static int theron_v1_startup_runtime_has_verified_track02_request(
    const uint8_t *hucard_rom,
    size_t hucard_rom_size,
    const char *md5_hex) {

    if (!hucard_rom || hucard_rom_size == 0u ||
        !md5_hex || md5_hex[0] == '\0') {
        return 0;
    }
    return theron_v1_track02_variant_for_md5(md5_hex) !=
               THERON_TRACK02_VARIANT_UNKNOWN &&
           theron_v1_track02_raw_bytes_match_md5(
               hucard_rom, hucard_rom_size, md5_hex);
}

static int theron_v1_startup_runtime_has_declared_track02_identity(
    const char *md5_hex) {

    return md5_hex && md5_hex[0] != '\0' &&
           theron_v1_track02_variant_for_md5(md5_hex) !=
               THERON_TRACK02_VARIANT_UNKNOWN;
}

int theron_v1_startup_runtime_consume_boot_profile_initial_payload(
    const void *boot_profile,
    const uint8_t *hucard_rom,
    size_t hucard_rom_size,
    Theron_V1StartupRuntimeInitialPayloadReceipt *out_receipt) {
    const Theron_V1_BootProfile *profile =
        (const Theron_V1_BootProfile *)boot_profile;
    const Theron_V1RawLoaderTraceInitialLevelHandoffReceipt *handoff;
    Theron_V1StartupRuntimeInitialPayloadReceipt receipt = {0};
    size_t raw_offset;

    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !hucard_rom || !out_receipt ||
        !theron_v1_startup_runtime_has_verified_track02_request(
            hucard_rom, hucard_rom_size, profile->graphics_md5)) {
        return 0;
    }
    handoff = &profile->track02_initial_level_handoff;
    if (!theron_v1_raw_loader_trace_manifest_initial_level_handoff_is_complete(handoff) ||
        strcmp(handoff->track02_md5, profile->graphics_md5) != 0 ||
        handoff->loader_intake.track02_variant != handoff->variant ||
        !handoff->loader_payload.handed_off ||
        !handoff->loader_payload.no_fallback ||
        handoff->loader_payload.track02_variant != handoff->variant ||
        handoff->loader_payload.record != handoff->observed_track02_record ||
        handoff->loader_payload.destination !=
            THERON_V1_INITIAL_ENVELOPE_DESTINATION ||
        handoff->loader_payload.payload_bytes !=
            THERON_TRACK02_RAW_USER_DATA_BYTES ||
        handoff->loader_payload.payload_checksum !=
            handoff->complete_payload_checksum ||
        handoff->loader_payload.payload_checksum !=
            handoff->loader_intake.observed_payload_checksum ||
        !handoff->loader_level_envelope.handed_off ||
        !handoff->loader_level_envelope.no_fallback ||
        handoff->loader_level_envelope.track02_variant != handoff->variant ||
        handoff->loader_level_envelope.record != handoff->observed_track02_record ||
        handoff->loader_level_envelope.record_user_data_offset !=
            handoff->initial_level_boundary.level_user_data_offset_in_record ||
        handoff->loader_level_envelope.envelope_bytes !=
            handoff->initial_level_boundary.level_byte_count ||
        handoff->loader_level_envelope.envelope_checksum !=
            handoff->initial_level_boundary.level_payload_hash ||
        handoff->loader_post_envelope.record_user_data_offset !=
            handoff->loader_level_envelope.record_user_data_offset +
                handoff->loader_level_envelope.envelope_bytes ||
        !handoff->loader_post_envelope.handed_off ||
        !handoff->loader_post_envelope.no_fallback ||
        handoff->loader_post_envelope.track02_variant != handoff->variant ||
        handoff->loader_post_envelope.record != handoff->observed_track02_record ||
        handoff->loader_post_envelope.record_user_data_offset !=
            handoff->initial_level_boundary.object_boundary_user_data_offset_in_record ||
        handoff->loader_post_envelope.byte_count !=
            handoff->initial_level_boundary.following_user_data_bytes_in_record ||
        handoff->loader_post_envelope.checksum !=
            handoff->initial_level_boundary.following_user_data_hash) {
        return 0;
    }
    /* The loader record is INDEX 01-relative; the bound boundary retains
     * the physical raw-BIN sector selected by the authenticated IPL. */
    raw_offset = handoff->initial_level_boundary.level_first_raw_sector *
            THERON_TRACK02_RAW_SECTOR_BYTES +
        THERON_TRACK02_RAW_USER_DATA_OFFSET;
    if (raw_offset > hucard_rom_size ||
        handoff->loader_payload.payload_bytes > hucard_rom_size - raw_offset ||
        theron_v1_startup_runtime_fnv1a32(
            hucard_rom + raw_offset,
            handoff->loader_payload.payload_bytes) !=
            handoff->loader_payload.payload_checksum ||
        handoff->loader_level_envelope.record_user_data_offset >
            handoff->loader_payload.payload_bytes ||
        handoff->loader_level_envelope.envelope_bytes >
            handoff->loader_payload.payload_bytes -
                handoff->loader_level_envelope.record_user_data_offset ||
        theron_v1_startup_runtime_fnv1a32(
            hucard_rom + raw_offset +
                handoff->loader_level_envelope.record_user_data_offset,
            handoff->loader_level_envelope.envelope_bytes) !=
            handoff->loader_level_envelope.envelope_checksum ||
        theron_v1_startup_runtime_fnv1a32(
            hucard_rom + raw_offset +
                handoff->loader_post_envelope.record_user_data_offset,
            handoff->loader_post_envelope.byte_count) !=
            handoff->loader_post_envelope.checksum ||
        memcmp(hucard_rom + raw_offset, handoff->loader_payload.payload,
               handoff->loader_payload.payload_bytes) != 0 ||
        memcmp(hucard_rom + raw_offset +
                   handoff->loader_level_envelope.record_user_data_offset,
               handoff->loader_level_envelope.envelope,
               handoff->loader_level_envelope.envelope_bytes) != 0 ||
        memcmp(hucard_rom + raw_offset +
                   handoff->loader_post_envelope.record_user_data_offset,
               handoff->loader_post_envelope.bytes,
               handoff->loader_post_envelope.byte_count) != 0) {
        return 0;
    }

    receipt.consumed = 1;
    receipt.no_fallback = 1;
    receipt.record = handoff->loader_payload.record;
    receipt.destination = handoff->loader_payload.destination;
    receipt.payload_bytes = handoff->loader_payload.payload_bytes;
    receipt.payload_checksum = handoff->loader_payload.payload_checksum;
    receipt.raw_track02_offset = raw_offset;
    receipt.status = "initial_envelope_payload_runtime_consumed_no_semantics";
    *out_receipt = receipt;
    return 1;
}

int theron_v1_startup_runtime_receive_boot_profile_initial_route(
    const void *boot_profile,
    Theron_V1_World *world,
    const uint8_t *hucard_rom,
    size_t hucard_rom_size,
    Theron_DungeonID dungeon_id,
    Theron_V1StartupRuntimeInitialRouteReceipt *out_receipt) {
    const Theron_V1_BootProfile *profile =
        (const Theron_V1_BootProfile *)boot_profile;
    const Theron_V1RawLoaderTraceInitialLevelHandoffReceipt *handoff;
    Theron_V1StartupRuntimeInitialPayloadReceipt payload_receipt;
    Theron_Track02InitialLevelLoaderRoute route;
    Theron_V1_Level payload_level;
    Theron_V1_World candidate;
    Theron_V1StartupRuntimeInitialRouteReceipt receipt = {0};

    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !world || !hucard_rom || !out_receipt ||
        dungeon_id != THERON_DUNGEON_1_AKUTUBA ||
        !theron_v1_startup_runtime_consume_boot_profile_initial_payload(
            profile, hucard_rom, hucard_rom_size, &payload_receipt)) {
        return 0;
    }
    handoff = &profile->track02_initial_level_handoff;
    candidate = *world;
    if (!theron_v1_world_runtime_media_set_loader_record(
            &candidate, profile->graphics_md5, payload_receipt.record,
            payload_receipt.destination,
            (size_t)payload_receipt.raw_track02_offset,
            (size_t)payload_receipt.payload_bytes,
            payload_receipt.payload_checksum,
            handoff->loader_level_envelope.record_user_data_offset,
            handoff->loader_level_envelope.envelope_bytes,
            handoff->loader_level_envelope.envelope_checksum,
            handoff->loader_post_envelope.record_user_data_offset,
            handoff->loader_post_envelope.byte_count,
            handoff->loader_post_envelope.checksum)) {
        return 0;
    }
    /* This is a source-only runtime handoff.  It intentionally publishes no
     * level/object/visual state until the later loader consumer is proven. */
    receipt.loader_record_received = 1;
    receipt.loader_record = payload_receipt.record;
    receipt.loader_record_raw_user_data_offset =
        payload_receipt.raw_track02_offset;
    receipt.loader_record_payload_checksum = payload_receipt.payload_checksum;
    receipt.level_envelope_offset =
        handoff->loader_level_envelope.record_user_data_offset;
    receipt.level_envelope_bytes = handoff->loader_level_envelope.envelope_bytes;
    receipt.level_envelope_checksum =
        handoff->loader_level_envelope.envelope_checksum;
    memset(&route, 0, sizeof(route));
    if (!theron_v1_raw_loader_trace_manifest_initial_level_handoff_is_complete(
            handoff) ||
        handoff->object_tail_semantics_proven ||
        !handoff->initial_level_semantics_proven ||
        handoff->fallback_visuals_allowed ||
        !handoff->loader_level_envelope.handed_off ||
        !handoff->loader_level_envelope.no_fallback ||
        handoff->loader_level_envelope.track02_variant != handoff->variant ||
        handoff->loader_level_envelope.record != handoff->observed_track02_record ||
        handoff->loader_level_envelope.record_user_data_offset !=
            handoff->initial_level_boundary.level_user_data_offset_in_record ||
        handoff->loader_level_envelope.envelope_bytes !=
            handoff->initial_level_boundary.level_byte_count ||
        handoff->loader_level_envelope.envelope_checksum !=
            handoff->initial_level_boundary.level_payload_hash ||
        !handoff->loader_post_envelope.handed_off ||
        handoff->loader_post_envelope.track02_variant != handoff->variant ||
        handoff->loader_post_envelope.checksum !=
            handoff->initial_level_boundary.following_user_data_hash ||
        theron_v1_level_load(&payload_level,
            handoff->loader_level_envelope.envelope,
            (int)handoff->loader_level_envelope.envelope_bytes,
            dungeon_id, 0) != THERON_MAP_OK ||
        theron_v1_track02_load_initial_level_loader_route(
            hucard_rom, hucard_rom_size, profile->graphics_md5, dungeon_id, 0,
            &route) != THERON_TRACK02_SIGNAL_OK ||
        !route.valid || route.object_tail_semantics_proven ||
        route.fallback_visuals_allowed ||
        route.route_hash != handoff->initial_level_route.route_hash ||
        route.dungeon_id != handoff->initial_level_route.dungeon_id ||
        route.sub_level_index != handoff->initial_level_route.sub_level_index ||
        route.semantics.receipt_hash !=
            handoff->initial_level_route.semantics.receipt_hash ||
        route.semantics.envelope.track02_record != handoff->observed_track02_record ||
        route.semantics.envelope.track02_record !=
            handoff->initial_level_boundary.track02_record ||
        payload_level.width != route.level.width ||
        payload_level.height != route.level.height ||
        payload_level.start_x != route.level.start_x ||
        payload_level.start_y != route.level.start_y ||
        payload_level.start_dir != route.level.start_dir ||
        memcmp(payload_level.squares, route.level.squares,
               sizeof(payload_level.squares)) != 0) {
        *world = candidate;
        *out_receipt = receipt;
        return 0;
    }

    candidate.current_dungeon = dungeon_id;
    candidate.current_level = 0;
    /* The loader-owned envelope is the live source of level bytes. The
     * independently reconstructed route above is an audit comparison. */
    candidate.levels[(int)dungeon_id - 1][0] = payload_level;
    candidate.levels[(int)dungeon_id - 1][0].thing_count = 0;
    candidate.level_loaded[(int)dungeon_id - 1][0] = 1;
    theron_v1_party_place(&candidate, payload_level.start_x, payload_level.start_y,
                          payload_level.start_dir);

    receipt.received = 1;
    receipt.no_fallback = 1;
    receipt.dungeon_id = dungeon_id;
    receipt.sub_level_index = 0;
    receipt.route_hash = route.route_hash;
    receipt.payload_checksum = payload_receipt.payload_checksum;
    receipt.envelope_checksum = handoff->loader_level_envelope.envelope_checksum;
    receipt.status = "initial_level_record_runtime_received_no_object_or_visual_semantics";
    *world = candidate;
    *out_receipt = receipt;
    return 1;
}

int theron_v1_startup_runtime_bind_track02_soul_room_handoff(
    Theron_V1_World *world,
    const uint8_t *hucard_rom,
    size_t hucard_rom_size,
    const char *md5_hex,
    Theron_DungeonID dungeon_id,
    Theron_StartupMediaStateReceipt *out_media_receipt,
    Theron_RuntimeLevelBankSelection *out_level_bank) {

    Theron_StartupMediaStateReceipt media_receipt;
    Theron_V1_World candidate_world;

    if (out_media_receipt) {
        memset(out_media_receipt, 0, sizeof(*out_media_receipt));
    }
    if (out_level_bank) {
        memset(out_level_bank, 0, sizeof(*out_level_bank));
    }
    if (!world || !hucard_rom || hucard_rom_size == 0u || !md5_hex ||
        md5_hex[0] == '\0' ||
        dungeon_id < THERON_DUNGEON_1_AKUTUBA ||
        dungeon_id > THERON_DUNGEON_COUNT ||
        !theron_v1_startup_runtime_has_verified_track02_request(
            hucard_rom, hucard_rom_size, md5_hex) ||
        !theron_v1_startup_runtime_stage3_loader_ready(
            hucard_rom, hucard_rom_size, md5_hex)) {
        return 0;
    }

    memset(&media_receipt, 0, sizeof(media_receipt));
    theron_v1_startup_media_capture_track02_state_receipt(
        hucard_rom, hucard_rom_size, md5_hex, &media_receipt);
    if (!theron_v1_startup_media_state_receipt_has_complete_bitmap_routes(
            &media_receipt)) {
        return 0;
    }

    /* Keep this receipt-only handoff atomic. It authenticates source media
     * for the forcefield transition but never creates a dungeon interpretation.
     * Stage-two evidence: theron-us-stage2-huc6280.asm:163-181. */
    candidate_world = *world;
    if (!theron_v1_startup_media_bind_runtime_receipt(&candidate_world,
                                                      &media_receipt) ||
        !theron_v1_world_runtime_media_select_level_bank(
            &candidate_world, THERON_RUNTIME_LEVEL_BANK_STARTUP_FORCEFIELD,
            dungeon_id, 0)) {
        return 0;
    }
    (void)theron_v1_startup_media_bind_runtime_palette(
        &candidate_world, hucard_rom, hucard_rom_size, md5_hex);
    *world = candidate_world;
    if (out_media_receipt) {
        *out_media_receipt = media_receipt;
    }
    if (out_level_bank) {
        *out_level_bank = world->runtime_media.level_bank;
    }
    return 1;
}

int theron_v1_startup_runtime_load_initial_level(
    Theron_V1_World *world,
    const uint8_t *hucard_rom,
    size_t hucard_rom_size,
    const char *md5_hex,
    Theron_DungeonID dungeon_id,
    char *receipt,
    size_t receipt_cap) {
#if defined(THERON_STARTUP_RUNTIME_FIXTURE_FALLBACK)
    uint8_t level_data[THERON_V1_FIRST_ROOM_HEADER_BYTES + 32 * 27];
    const Theron_DungeonMeta *meta;
    Theron_V1_Level preview;
    size_t level_size;
    int dungeon_index;
    uint32_t seed;
    Theron_MapLoadResult r;
#endif
    int verified_track02_request;

    if (!world) {
        return 0;
    }
    if (dungeon_id < THERON_DUNGEON_1_AKUTUBA ||
        dungeon_id > THERON_DUNGEON_COUNT) {
        dungeon_id = THERON_DUNGEON_1_AKUTUBA;
    }
    verified_track02_request =
        theron_v1_startup_runtime_has_verified_track02_request(
            hucard_rom, hucard_rom_size, md5_hex);
    if (!verified_track02_request &&
        theron_v1_startup_runtime_has_declared_track02_identity(md5_hex)) {
        if (receipt && receipt_cap > 0u) {
            snprintf(receipt,
                     receipt_cap,
                     "Track 02 bytes do not match the declared source identity; fallback visuals blocked");
        }
        return 0;
    }
    if (theron_v1_startup_runtime_try_track02_initial_level(world,
                                                            hucard_rom,
                                                            hucard_rom_size,
                                                            md5_hex,
                                                            dungeon_id,
                                                            receipt,
                                                            receipt_cap)) {
        return 1;
    }
    if (verified_track02_request) {
        if (receipt && receipt_cap > 0u) {
            char semantic_detail[256];
            semantic_detail[0] = '\0';
            if (receipt[0] != '\0') {
                snprintf(semantic_detail,
                         sizeof(semantic_detail),
                         "%s",
                         receipt);
            }
            if (semantic_detail[0] != '\0') {
                snprintf(receipt,
                         receipt_cap,
                         "Track 02 verified profile present but no semantic runtime handoff; fallback visuals blocked; %s",
                         semantic_detail);
            } else {
                snprintf(receipt,
                         receipt_cap,
                         "Track 02 verified profile present but no semantic runtime handoff; fallback visuals blocked");
            }
        }
        return 0;
    }
    if (receipt && receipt_cap > 0u) {
        receipt[0] = '\0';
    }

#if defined(THERON_STARTUP_RUNTIME_FIXTURE_FALLBACK)
    dungeon_index = (int)dungeon_id - 1;
    /* Explicit fixture-only entry: production must not synthesize a level. */
    meta = theron_v1_dungeon_meta(dungeon_id);
    seed = meta ? meta->dungeon_seed : 0u;
    memset(&preview, 0, sizeof(preview));
    level_size = theron_v1_startup_fallback_room_synthesize(
        level_data, sizeof(level_data), dungeon_id, &preview);
    if (level_size == 0u) return 0;
    world->current_dungeon = dungeon_id;
    world->current_level = 0;
    r = theron_v1_level_load(&world->levels[dungeon_index][0],
                             level_data, (int)level_size,
                             (int)world->current_dungeon,
                             world->current_level);
    if (r != THERON_MAP_OK) return 0;
    world->levels[dungeon_index][0].start_x = preview.start_x;
    world->levels[dungeon_index][0].start_y = preview.start_y;
    world->levels[dungeon_index][0].start_dir = preview.start_dir;
    world->level_loaded[dungeon_index][0] = 1;
    theron_v1_party_place(world,
                          world->levels[dungeon_index][0].start_x,
                          world->levels[dungeon_index][0].start_y,
                          world->levels[dungeon_index][0].start_dir);
    if (receipt && receipt_cap > 0u && receipt[0] == '\0') {
        snprintf(receipt, receipt_cap,
                 "Track 02 descriptor scan unavailable; fallback room stage=%d size=%dx%d seed=%u start=(%d,%d,%d)",
                 (int)dungeon_id, preview.width, preview.height,
                 (unsigned)seed, (int)preview.start_x,
                 (int)preview.start_y, (int)preview.start_dir);
    }
    return 1;
#else
    /* No verified Track 02 level and no source-owned semantic decoder means
     * no runtime level. Production must remain unavailable. */
    return 0;
#endif
}

void theron_v1_startup_runtime_entry_request_init(
    Theron_V1StartupRuntimeEntryRequest *request) {

    if (!request) {
        return;
    }
    memset(request, 0, sizeof(*request));
}

void theron_v1_startup_runtime_entry_result_init(
    Theron_V1StartupRuntimeEntryResult *result) {

    if (!result) {
        return;
    }
    memset(result, 0, sizeof(*result));
    result->result = THERON_STARTUP_OK;
    result->runtime_level_source = THERON_V1_STARTUP_RUNTIME_LEVEL_NONE;
}

void theron_v1_startup_runtime_entry_apply_receipt_init(
    Theron_V1StartupRuntimeEntryApplyReceipt *receipt) {

    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    receipt->input_result = THERON_STARTUP_INPUT_RESULT_IGNORED;
}

static void theron_v1_startup_runtime_entry_apply_receipt_copy_media_spans(
    Theron_V1StartupRuntimeEntryApplyReceipt *out_receipt,
    const Theron_StartupMediaStateReceipt *media_receipt) {

    if (!out_receipt || !media_receipt) {
        return;
    }
    out_receipt->track02_media_title_first_raw_offset =
        (uint64_t)media_receipt->startup_bitmap_title_first_raw_offset;
    out_receipt->track02_media_title_last_raw_offset =
        (uint64_t)media_receipt->startup_bitmap_title_last_raw_offset;
    out_receipt->track02_media_title_first_user_data_offset =
        (uint64_t)media_receipt->startup_bitmap_title_first_user_data_offset;
    out_receipt->track02_media_title_last_user_data_offset =
        (uint64_t)media_receipt->startup_bitmap_title_last_user_data_offset;
    out_receipt->track02_media_stage_first_raw_offset =
        (uint64_t)media_receipt->startup_bitmap_stage_first_raw_offset;
    out_receipt->track02_media_stage_last_raw_offset =
        (uint64_t)media_receipt->startup_bitmap_stage_last_raw_offset;
    out_receipt->track02_media_stage_first_user_data_offset =
        (uint64_t)media_receipt->startup_bitmap_stage_first_user_data_offset;
    out_receipt->track02_media_stage_last_user_data_offset =
        (uint64_t)media_receipt->startup_bitmap_stage_last_user_data_offset;
    out_receipt->track02_media_soul_room_first_raw_offset =
        (uint64_t)media_receipt->startup_bitmap_soul_room_first_raw_offset;
    out_receipt->track02_media_soul_room_last_raw_offset =
        (uint64_t)media_receipt->startup_bitmap_soul_room_last_raw_offset;
    out_receipt->track02_media_soul_room_first_user_data_offset =
        (uint64_t)media_receipt->startup_bitmap_soul_room_first_user_data_offset;
    out_receipt->track02_media_soul_room_last_user_data_offset =
        (uint64_t)media_receipt->startup_bitmap_soul_room_last_user_data_offset;
    out_receipt->track02_media_forcefield_first_raw_offset =
        (uint64_t)media_receipt->startup_bitmap_forcefield_first_raw_offset;
    out_receipt->track02_media_forcefield_last_raw_offset =
        (uint64_t)media_receipt->startup_bitmap_forcefield_last_raw_offset;
    out_receipt->track02_media_forcefield_first_user_data_offset =
        (uint64_t)media_receipt->startup_bitmap_forcefield_first_user_data_offset;
    out_receipt->track02_media_forcefield_last_user_data_offset =
        (uint64_t)media_receipt->startup_bitmap_forcefield_last_user_data_offset;
}

int theron_v1_startup_host_receipt_from_runtime_entry_apply(
    const Theron_V1StartupRuntimeEntryApplyReceipt *apply_receipt,
    Theron_StartupHostReceipt *out_receipt) {

    if (!apply_receipt || !out_receipt) {
        return 0;
    }
    theron_v1_startup_host_receipt_init(out_receipt);
    out_receipt->input_result = apply_receipt->input_result;
    out_receipt->status_scope = apply_receipt->status_scope;
    out_receipt->status = apply_receipt->status;
    out_receipt->inspect_scope = apply_receipt->inspect_scope;
    snprintf(out_receipt->inspect_detail,
             sizeof(out_receipt->inspect_detail),
             "%s",
             apply_receipt->inspect_detail);
    out_receipt->track02_media_route = apply_receipt->track02_media_route;
    out_receipt->track02_media_route_mask =
        apply_receipt->track02_media_route_mask;
    out_receipt->track02_media_checksum =
        apply_receipt->track02_media_checksum;
    out_receipt->track02_media_title_first_raw_offset =
        apply_receipt->track02_media_title_first_raw_offset;
    out_receipt->track02_media_title_last_raw_offset =
        apply_receipt->track02_media_title_last_raw_offset;
    out_receipt->track02_media_title_first_user_data_offset =
        apply_receipt->track02_media_title_first_user_data_offset;
    out_receipt->track02_media_title_last_user_data_offset =
        apply_receipt->track02_media_title_last_user_data_offset;
    out_receipt->track02_media_stage_first_raw_offset =
        apply_receipt->track02_media_stage_first_raw_offset;
    out_receipt->track02_media_stage_last_raw_offset =
        apply_receipt->track02_media_stage_last_raw_offset;
    out_receipt->track02_media_stage_first_user_data_offset =
        apply_receipt->track02_media_stage_first_user_data_offset;
    out_receipt->track02_media_stage_last_user_data_offset =
        apply_receipt->track02_media_stage_last_user_data_offset;
    out_receipt->track02_media_soul_room_first_raw_offset =
        apply_receipt->track02_media_soul_room_first_raw_offset;
    out_receipt->track02_media_soul_room_last_raw_offset =
        apply_receipt->track02_media_soul_room_last_raw_offset;
    out_receipt->track02_media_soul_room_first_user_data_offset =
        apply_receipt->track02_media_soul_room_first_user_data_offset;
    out_receipt->track02_media_soul_room_last_user_data_offset =
        apply_receipt->track02_media_soul_room_last_user_data_offset;
    out_receipt->track02_media_forcefield_first_raw_offset =
        apply_receipt->track02_media_forcefield_first_raw_offset;
    out_receipt->track02_media_forcefield_last_raw_offset =
        apply_receipt->track02_media_forcefield_last_raw_offset;
    out_receipt->track02_media_forcefield_first_user_data_offset =
        apply_receipt->track02_media_forcefield_first_user_data_offset;
    out_receipt->track02_media_forcefield_last_user_data_offset =
        apply_receipt->track02_media_forcefield_last_user_data_offset;
    out_receipt->object_table_blocked_anchor_mask =
        apply_receipt->object_table_blocked_anchor_mask;
    out_receipt->object_table_blocked_anchor_count =
        apply_receipt->object_table_blocked_anchor_count;
    out_receipt->nonstartup_level_blocked_anchor_mask =
        apply_receipt->nonstartup_level_blocked_anchor_mask;
    out_receipt->nonstartup_level_blocked_anchor_count =
        apply_receipt->nonstartup_level_blocked_anchor_count;
    out_receipt->startup_level_blocked_anchor_mask =
        apply_receipt->startup_level_blocked_anchor_mask;
    out_receipt->startup_level_blocked_anchor_count =
        apply_receipt->startup_level_blocked_anchor_count;
    theron_v1_startup_copy_object_anchor_receipt(
        out_receipt->object_table_anchor_binding_status,
        out_receipt->object_table_anchor_hash,
        apply_receipt->object_table_anchor_binding_status,
        apply_receipt->object_table_anchor_hash);
    theron_v1_startup_copy_level_anchor_receipt_u64(
        out_receipt->startup_level_anchor_status,
        out_receipt->startup_level_anchor_raw_offsets,
        out_receipt->startup_level_anchor_user_data_offsets,
        out_receipt->startup_level_anchor_user_data_valid,
        out_receipt->startup_level_anchor_width,
        out_receipt->startup_level_anchor_height,
        out_receipt->startup_level_anchor_seed,
        out_receipt->startup_level_anchor_level_index,
        apply_receipt->startup_level_anchor_status,
        apply_receipt->startup_level_anchor_raw_offsets,
        apply_receipt->startup_level_anchor_user_data_offsets,
        apply_receipt->startup_level_anchor_user_data_valid,
        apply_receipt->startup_level_anchor_width,
        apply_receipt->startup_level_anchor_height,
        apply_receipt->startup_level_anchor_seed,
        apply_receipt->startup_level_anchor_level_index);
    out_receipt->log_first_line = apply_receipt->log_first_line;
    out_receipt->log_receipt = apply_receipt->log_receipt ? 1 : 0;
    return 1;
}

static void theron_v1_startup_runtime_entry_capture_result(
    Theron_V1_World *world,
    const char *runtime_receipt,
    int verified_track02_request,
    int semantic_handoff,
    const Theron_StartupMediaStateReceipt *media_receipt,
    Theron_V1StartupRuntimeEntryResult *out_result) {

    (void)runtime_receipt;
    if (!world || !out_result) {
        return;
    }
    theron_v1_startup_runtime_entry_result_init(out_result);
    out_result->result = THERON_STARTUP_OK;
    out_result->level_loaded = 1;
    out_result->structured_runtime_route = 1;
    out_result->runtime_receipt_text_route = 0;
    if (verified_track02_request && media_receipt &&
        theron_v1_startup_media_state_receipt_has_complete_bitmap_routes(
            media_receipt)) {
        out_result->track02_media_route = 1;
        out_result->track02_media = *media_receipt;
        if (world->runtime_media.identity.ready) {
            out_result->track02_media.runtime_media_identity =
                world->runtime_media.identity;
        }
        if (world->runtime_media.restored &&
            theron_v1_world_runtime_media_select_level_bank(
                world,
                world->current_level > 0
                    ? THERON_RUNTIME_LEVEL_BANK_LATER_LEVEL
                    : THERON_RUNTIME_LEVEL_BANK_STARTUP_FORCEFIELD,
                (Theron_DungeonID)world->current_dungeon,
                world->current_level)) {
            out_result->track02_level_bank = world->runtime_media.level_bank;
        }
    }
    if (!semantic_handoff && verified_track02_request && media_receipt &&
        theron_v1_startup_media_state_receipt_has_complete_bitmap_routes(
            media_receipt)) {
        out_result->fallback_visuals_blocked = 1;
    }
    if (semantic_handoff) {
        out_result->runtime_level_source =
            THERON_V1_STARTUP_RUNTIME_LEVEL_TRACK02_SEMANTIC;
        out_result->track02_semantic_handoff = 1;
    } else if (verified_track02_request && media_receipt &&
               theron_v1_startup_media_state_receipt_has_complete_bitmap_routes(
                   media_receipt)) {
        out_result->runtime_level_source =
            THERON_V1_STARTUP_RUNTIME_LEVEL_TRACK02_MEDIA;
    } else {
        out_result->runtime_level_source =
            THERON_V1_STARTUP_RUNTIME_LEVEL_FALLBACK_ROOM;
    }
    out_result->party_x = world->party.leader_x;
    out_result->party_y = world->party.leader_y;
    out_result->party_dir = world->party.leader_dir;
    out_result->tick_count = (int)world->world_tick;
}

static void theron_v1_startup_runtime_entry_capture_failure_route(
    const char *runtime_receipt,
    int verified_track02_request,
    const Theron_StartupMediaStateReceipt *media_receipt,
    Theron_V1StartupRuntimeEntryResult *out_result) {

    if (!out_result) {
        return;
    }
    if (verified_track02_request && media_receipt &&
        theron_v1_startup_media_state_receipt_has_complete_bitmap_routes(
            media_receipt)) {
        out_result->track02_media_route = 1;
        out_result->track02_media = *media_receipt;
    }
    if (verified_track02_request) {
        /* Research/playability escape hatch.  The bytes are authenticated and
         * the source loader may still provide the real map/object records, but
         * the original CD consumer has not been captured.  Keep the default
         * fail-closed route; callers may explicitly opt into a clearly
         * non-parity source-data session for investigation. */
        if (getenv("FIRESTAFF_THERON_ALLOW_AUTHENTICATED_FALLBACK") &&
            strcmp(getenv("FIRESTAFF_THERON_ALLOW_AUTHENTICATED_FALLBACK"),
                   "1") == 0) {
            out_result->runtime_level_source =
                THERON_V1_STARTUP_RUNTIME_LEVEL_TRACK02_MEDIA;
            out_result->fallback_visuals_blocked = 0;
            out_result->structured_runtime_route = 1;
            out_result->runtime_receipt_text_route = 1;
            return;
        }
        out_result->runtime_level_source =
            THERON_V1_STARTUP_RUNTIME_LEVEL_TRACK02_BLOCKED;
        out_result->fallback_visuals_blocked = 1;
        out_result->structured_runtime_route = 1;
        out_result->runtime_receipt_text_route = 0;
        return;
    }
    if (runtime_receipt && strstr(runtime_receipt, "fallback visuals blocked")) {
        out_result->runtime_level_source =
            THERON_V1_STARTUP_RUNTIME_LEVEL_TRACK02_BLOCKED;
        out_result->fallback_visuals_blocked = 1;
        out_result->structured_runtime_route = 0;
        out_result->runtime_receipt_text_route = 1;
    }
}

static const char *theron_v1_startup_runtime_level_source_name(
    int runtime_level_source) {

    switch (runtime_level_source) {
    case THERON_V1_STARTUP_RUNTIME_LEVEL_FALLBACK_ROOM:
        return "fallback-room";
    case THERON_V1_STARTUP_RUNTIME_LEVEL_TRACK02_SEMANTIC:
        return "track02-semantic";
    case THERON_V1_STARTUP_RUNTIME_LEVEL_TRACK02_BLOCKED:
        return "track02-blocked";
    case THERON_V1_STARTUP_RUNTIME_LEVEL_TRACK02_MEDIA:
        return "track02-media";
    case THERON_V1_STARTUP_RUNTIME_LEVEL_NONE:
    default:
        return "none";
    }
}

void theron_v1_startup_all_dungeon_route_receipt_init(
    Theron_V1StartupAllDungeonRouteReceipt *receipt) {

    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
}

static void theron_v1_startup_copy_object_anchor_receipt(
    int out_status[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint32_t out_hash[THERON_TRACK02_MAX_BANK_ANCHORS],
    const int in_status[THERON_TRACK02_MAX_BANK_ANCHORS],
    const uint32_t in_hash[THERON_TRACK02_MAX_BANK_ANCHORS]) {

    memcpy(out_status,
           in_status,
           sizeof(int) * THERON_TRACK02_MAX_BANK_ANCHORS);
    memcpy(out_hash,
           in_hash,
           sizeof(uint32_t) * THERON_TRACK02_MAX_BANK_ANCHORS);
}

static void theron_v1_startup_copy_level_anchor_receipt(
    int out_status[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint64_t out_raw_offsets[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint64_t out_user_data_offsets[THERON_TRACK02_MAX_BANK_ANCHORS],
    int out_user_data_valid[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint16_t out_width[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint16_t out_height[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint32_t out_seed[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint16_t out_level_index[THERON_TRACK02_MAX_BANK_ANCHORS],
    const int in_status[THERON_TRACK02_MAX_BANK_ANCHORS],
    const size_t in_raw_offsets[THERON_TRACK02_MAX_BANK_ANCHORS],
    const size_t in_user_data_offsets[THERON_TRACK02_MAX_BANK_ANCHORS],
    const int in_user_data_valid[THERON_TRACK02_MAX_BANK_ANCHORS],
    const uint16_t in_width[THERON_TRACK02_MAX_BANK_ANCHORS],
    const uint16_t in_height[THERON_TRACK02_MAX_BANK_ANCHORS],
    const uint32_t in_seed[THERON_TRACK02_MAX_BANK_ANCHORS],
    const uint16_t in_level_index[THERON_TRACK02_MAX_BANK_ANCHORS]) {

    size_t i;

    memcpy(out_status,
           in_status,
           sizeof(int) * THERON_TRACK02_MAX_BANK_ANCHORS);
    memcpy(out_user_data_valid,
           in_user_data_valid,
           sizeof(int) * THERON_TRACK02_MAX_BANK_ANCHORS);
    memcpy(out_width,
           in_width,
           sizeof(uint16_t) * THERON_TRACK02_MAX_BANK_ANCHORS);
    memcpy(out_height,
           in_height,
           sizeof(uint16_t) * THERON_TRACK02_MAX_BANK_ANCHORS);
    memcpy(out_seed,
           in_seed,
           sizeof(uint32_t) * THERON_TRACK02_MAX_BANK_ANCHORS);
    memcpy(out_level_index,
           in_level_index,
           sizeof(uint16_t) * THERON_TRACK02_MAX_BANK_ANCHORS);
    for (i = 0u; i < THERON_TRACK02_MAX_BANK_ANCHORS; ++i) {
        out_raw_offsets[i] = (uint64_t)in_raw_offsets[i];
        out_user_data_offsets[i] = (uint64_t)in_user_data_offsets[i];
    }
}

static void theron_v1_startup_copy_level_anchor_receipt_u64(
    int out_status[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint64_t out_raw_offsets[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint64_t out_user_data_offsets[THERON_TRACK02_MAX_BANK_ANCHORS],
    int out_user_data_valid[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint16_t out_width[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint16_t out_height[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint32_t out_seed[THERON_TRACK02_MAX_BANK_ANCHORS],
    uint16_t out_level_index[THERON_TRACK02_MAX_BANK_ANCHORS],
    const int in_status[THERON_TRACK02_MAX_BANK_ANCHORS],
    const uint64_t in_raw_offsets[THERON_TRACK02_MAX_BANK_ANCHORS],
    const uint64_t in_user_data_offsets[THERON_TRACK02_MAX_BANK_ANCHORS],
    const int in_user_data_valid[THERON_TRACK02_MAX_BANK_ANCHORS],
    const uint16_t in_width[THERON_TRACK02_MAX_BANK_ANCHORS],
    const uint16_t in_height[THERON_TRACK02_MAX_BANK_ANCHORS],
    const uint32_t in_seed[THERON_TRACK02_MAX_BANK_ANCHORS],
    const uint16_t in_level_index[THERON_TRACK02_MAX_BANK_ANCHORS]) {

    memcpy(out_status,
           in_status,
           sizeof(int) * THERON_TRACK02_MAX_BANK_ANCHORS);
    memcpy(out_raw_offsets,
           in_raw_offsets,
           sizeof(uint64_t) * THERON_TRACK02_MAX_BANK_ANCHORS);
    memcpy(out_user_data_offsets,
           in_user_data_offsets,
           sizeof(uint64_t) * THERON_TRACK02_MAX_BANK_ANCHORS);
    memcpy(out_user_data_valid,
           in_user_data_valid,
           sizeof(int) * THERON_TRACK02_MAX_BANK_ANCHORS);
    memcpy(out_width,
           in_width,
           sizeof(uint16_t) * THERON_TRACK02_MAX_BANK_ANCHORS);
    memcpy(out_height,
           in_height,
           sizeof(uint16_t) * THERON_TRACK02_MAX_BANK_ANCHORS);
    memcpy(out_seed,
           in_seed,
           sizeof(uint32_t) * THERON_TRACK02_MAX_BANK_ANCHORS);
    memcpy(out_level_index,
           in_level_index,
           sizeof(uint16_t) * THERON_TRACK02_MAX_BANK_ANCHORS);
}

static int theron_v1_startup_runtime_level_matches_candidate(
    const Theron_V1_World *world,
    Theron_DungeonID dungeon_id) {

    const Theron_V1_Level *level;
    int dungeon_index;
    uint8_t start_square;

    if (!world || dungeon_id < THERON_DUNGEON_1_AKUTUBA ||
        dungeon_id > THERON_DUNGEON_COUNT) {
        return 0;
    }
    dungeon_index = (int)dungeon_id - 1;
    if (world->current_dungeon != (int)dungeon_id ||
        world->current_level != 0 ||
        !world->level_loaded[dungeon_index][0]) {
        return 0;
    }
    level = &world->levels[dungeon_index][0];
    if (level->width <= 0 || level->width > THERON_MAX_MAP_SIZE ||
        level->height <= 0 || level->height > THERON_MAX_MAP_SIZE ||
        level->start_x < 0 || level->start_x >= level->width ||
        level->start_y < 0 || level->start_y >= level->height) {
        return 0;
    }
    start_square = level->squares[level->start_y][level->start_x];
    return THERON_SQUARE_IS_PASSABLE(start_square) &&
           world->party.leader_x == level->start_x &&
           world->party.leader_y == level->start_y &&
           world->party.leader_dir == level->start_dir;
}

static int theron_v1_startup_runtime_level_pose_is_source_bound(
    const Theron_V1_World *world,
    Theron_DungeonID dungeon_id) {

    int dungeon_index;

    if (!world || dungeon_id < THERON_DUNGEON_1_AKUTUBA ||
        dungeon_id > THERON_DUNGEON_COUNT) {
        return 0;
    }
    dungeon_index = (int)dungeon_id - 1;
    return world->levels[dungeon_index][0].start_pose_provenance ==
        THERON_START_POSE_PROVENANCE_RUNTIME_CAPTURE;
}

static int theron_v1_startup_runtime_object_semantics_exact(
    const Theron_V1_World *world,
    Theron_DungeonID dungeon_id) {

    int i;

    if (!world || dungeon_id < THERON_DUNGEON_1_AKUTUBA ||
        dungeon_id > THERON_DUNGEON_COUNT || world->object_count < 0 ||
        world->object_count > THERON_MAX_OBJECTS) {
        return 0;
    }
    for (i = 0; i < world->object_count; ++i) {
        const Theron_V1_Object *object = &world->objects[i];
        const Theron_V1_Level *level;
        if (object->id <= 0 ||
            object->dungeon_id != (int)dungeon_id ||
            object->level < 0 ||
            object->level >= THERON_MAX_LEVELS_PER_DUNGEON ||
            !world->level_loaded[(int)dungeon_id - 1][object->level]) {
            return 0;
        }
        level = &world->levels[(int)dungeon_id - 1][object->level];
        if (object->x < 0 || object->x >= level->width ||
            object->y < 0 || object->y >= level->height ||
            object->type == THERON_OBJTYPE_NONE) {
            return 0;
        }
    }
    return world->object_count == world->levels[(int)dungeon_id - 1][0].thing_count;
}

static uint32_t theron_v1_startup_runtime_object_route_hash(
    const Theron_V1_World *world,
    Theron_DungeonID dungeon_id) {

    uint32_t hash = 2166136261u;
    int i;

    if (!world) {
        return 0u;
    }
    hash ^= (uint32_t)dungeon_id;
    hash *= 16777619u;
    hash ^= (uint32_t)world->object_count;
    hash *= 16777619u;
    for (i = 0; i < world->object_count; ++i) {
        const Theron_V1_Object *object = &world->objects[i];
        hash ^= (uint32_t)object->id;
        hash *= 16777619u;
        hash ^= (uint32_t)object->type;
        hash *= 16777619u;
        hash ^= (uint32_t)((object->level & 0xff) << 16) ^
                (uint32_t)((object->x & 0xff) << 8) ^
                (uint32_t)(object->y & 0xff);
        hash *= 16777619u;
        hash ^= (uint32_t)object->flags;
        hash *= 16777619u;
    }
    return hash ? hash : 1u;
}

int theron_v1_startup_runtime_capture_all_dungeon_routes(
    const uint8_t *hucard_rom,
    size_t hucard_rom_size,
    const char *md5_hex,
    const Theron_StartupMediaStateReceipt *media_receipt,
    Theron_V1StartupAllDungeonRouteReceipt *out_receipt) {

    Theron_DungeonID dungeon_id;
    Theron_Track02ObjectTableRouteReceipt object_table_route;
    Theron_Track02LevelRouteReceipt level_route;
    uint32_t hash = 2166136261u;
    uint32_t object_hash = 2166136261u;

    if (!out_receipt) {
        return 0;
    }
    theron_v1_startup_all_dungeon_route_receipt_init(out_receipt);
    if (!theron_v1_startup_runtime_has_verified_track02_request(
            hucard_rom, hucard_rom_size, md5_hex) ||
        !media_receipt ||
        !theron_v1_startup_media_state_receipt_has_complete_bitmap_routes(
            media_receipt)) {
        return 0;
    }

    theron_v1_track02_object_table_route_receipt_init(&object_table_route);
    theron_v1_track02_level_route_receipt_init(&level_route);

    if (theron_v1_track02_capture_object_table_route_receipt(
            hucard_rom,
            hucard_rom_size,
            md5_hex,
            &object_table_route) &&
        object_table_route.blocked_for_missing_real_object_evidence &&
        !object_table_route.fallback_visuals_allowed) {
        out_receipt->no_fallback_semantic_role_mask |=
            object_table_route.semantic_role_mask;
        out_receipt->object_table_no_fallback_ready = 1;
        out_receipt->object_table_blocked_anchor_mask =
            object_table_route.object_table_blocked_anchor_mask;
        out_receipt->object_table_blocked_anchor_count =
            (int)object_table_route.object_table_blocked_anchor_count;
        out_receipt->object_table_route_hash =
            object_table_route.route_hash;
        theron_v1_startup_copy_object_anchor_receipt(
            out_receipt->object_table_anchor_binding_status,
            out_receipt->object_table_anchor_hash,
            object_table_route.object_table_anchor_binding_status,
            object_table_route.object_table_anchor_hash);
        hash ^= object_table_route.route_hash;
        hash *= 16777619u;
    }
    if (theron_v1_track02_capture_level_route_receipt(hucard_rom,
                                                       hucard_rom_size,
                                                       md5_hex,
                                                       &level_route) &&
        level_route.blocked_for_missing_nonstartup_level_evidence &&
        !level_route.fallback_visuals_allowed) {
        out_receipt->no_fallback_semantic_role_mask |=
            level_route.semantic_role_mask;
        out_receipt->nonstartup_level_no_fallback_ready = 1;
        out_receipt->nonstartup_level_blocked_anchor_mask =
            level_route.nonstartup_level_blocked_anchor_mask;
        out_receipt->nonstartup_level_blocked_anchor_count =
            (int)level_route.nonstartup_level_blocked_anchor_count;
        out_receipt->startup_level_blocked_anchor_mask =
            level_route.startup_level_blocked_anchor_mask;
        out_receipt->startup_level_blocked_anchor_count =
            (int)level_route.startup_level_blocked_anchor_count;
        out_receipt->level_route_hash = level_route.route_hash;
        theron_v1_startup_copy_level_anchor_receipt(
            out_receipt->startup_level_anchor_status,
            out_receipt->startup_level_anchor_raw_offsets,
            out_receipt->startup_level_anchor_user_data_offsets,
            out_receipt->startup_level_anchor_user_data_valid,
            out_receipt->startup_level_anchor_width,
            out_receipt->startup_level_anchor_height,
            out_receipt->startup_level_anchor_seed,
            out_receipt->startup_level_anchor_level_index,
            level_route.startup_level_anchor_status,
            level_route.startup_level_anchor_raw_offsets,
            level_route.startup_level_anchor_user_data_offsets,
            level_route.startup_level_anchor_user_data_valid,
            level_route.startup_level_anchor_width,
            level_route.startup_level_anchor_height,
            level_route.startup_level_anchor_seed,
            level_route.startup_level_anchor_level_index);
        hash ^= level_route.route_hash;
        hash *= 16777619u;
    }

    for (dungeon_id = THERON_DUNGEON_1_AKUTUBA;
         dungeon_id <= THERON_DUNGEON_1_AKUTUBA;
         dungeon_id = (Theron_DungeonID)((int)dungeon_id + 1)) {
        Theron_V1_World world;
        char receipt[320];
        int level_candidate_ok;
        int level_pose_source_bound;
        int object_ok;

        theron_v1_world_init_runtime(&world);
        receipt[0] = '\0';
        if (!theron_v1_startup_media_bind_runtime_receipt(
                &world, media_receipt) ||
            !theron_v1_startup_runtime_inspect_track02_initial_level(
                &world,
                hucard_rom,
                hucard_rom_size,
                md5_hex,
                dungeon_id,
                receipt,
                sizeof(receipt)) ||
            !theron_v1_world_runtime_media_select_level_bank(
                &world,
                THERON_RUNTIME_LEVEL_BANK_STARTUP_FORCEFIELD,
                dungeon_id,
                0)) {
            return 0;
        }
        level_candidate_ok =
            theron_v1_startup_runtime_level_matches_candidate(&world,
                                                              dungeon_id);
        level_pose_source_bound =
            theron_v1_startup_runtime_level_pose_is_source_bound(&world,
                                                                 dungeon_id);
        /* The initial loader record proves a level envelope only.  A zero
         * projected object count is not proof that the opaque tail contains
         * no objects, so never promote it to an object route. */
        object_ok = object_table_route.object_table_decode_ready &&
            theron_v1_startup_runtime_object_semantics_exact(&world,
                                                             dungeon_id);
        if (!level_candidate_ok) {
            return 0;
        }
        out_receipt->level_banks[(int)dungeon_id - 1] =
            world.runtime_media.level_bank;
        out_receipt->object_counts[(int)dungeon_id - 1] = world.object_count;
        if (object_ok) {
            ++out_receipt->object_capture_count;
            out_receipt->object_capture_mask |=
                1u << ((unsigned)dungeon_id - 1u);
            out_receipt->object_count_total += world.object_count;
        }
        out_receipt->dungeon_mask |= 1u << ((unsigned)dungeon_id - 1u);
        ++out_receipt->capture_count;
        if (level_pose_source_bound) {
            ++out_receipt->semantic_level_count;
        }
        hash ^= (uint32_t)dungeon_id;
        hash *= 16777619u;
        hash ^= world.runtime_media.level_bank.surface_checksum;
        hash *= 16777619u;
        hash ^= (uint32_t)world.levels[(int)dungeon_id - 1][0].start_x << 16;
        hash ^= (uint32_t)world.levels[(int)dungeon_id - 1][0].start_y;
        hash *= 16777619u;
        object_hash ^= theron_v1_startup_runtime_object_route_hash(
            &world, dungeon_id);
        object_hash *= 16777619u;
    }

    out_receipt->exact_level_semantics_ready =
        out_receipt->semantic_level_count == THERON_DUNGEON_COUNT;
    out_receipt->exact_object_semantics_ready =
        out_receipt->object_capture_count == THERON_DUNGEON_COUNT &&
        out_receipt->object_capture_mask ==
            ((1u << THERON_DUNGEON_COUNT) - 1u);
    out_receipt->real_data_capture_ready =
        out_receipt->capture_count == THERON_DUNGEON_COUNT &&
        out_receipt->dungeon_mask ==
            ((1u << THERON_DUNGEON_COUNT) - 1u) &&
        out_receipt->object_table_no_fallback_ready &&
        out_receipt->nonstartup_level_no_fallback_ready &&
        out_receipt->exact_level_semantics_ready &&
        out_receipt->exact_object_semantics_ready;
    out_receipt->route_hash = hash;
    out_receipt->object_route_hash = object_hash;
    /* A source receipt remains useful when only its one proven level is
     * present: callers consume its no-fallback evidence while the remaining
     * dungeon/object records stay unavailable. */
    out_receipt->valid = out_receipt->capture_count != 0;
    return out_receipt->valid;
}

int theron_v1_startup_runtime_enter_from_forcefield(
    Theron_StartupFlow *flow,
    Theron_V1_World *world,
    const Theron_V1StartupRuntimeEntryRequest *request,
    Theron_V1StartupRuntimeEntryResult *out_result,
    char *receipt,
    size_t receipt_cap) {

    Theron_V1StartupRuntimeLevelLoadContext level_load_context;
    Theron_Track02StartupRosterNameCatalog source_roster_catalog;
    const char *source_roster_names[THERON_STARTUP_MEDIA_ROSTER_CAPACITY];
    const char *const *effective_roster_names = NULL;
    int effective_roster_name_count = 0;
    Theron_StartupResult result;
    Theron_StartupFlow saved_flow;
    Theron_V1_World *saved_world = NULL;
    int verified_track02_request = 0;
    Theron_StartupMediaStateReceipt media_receipt;

    if (receipt && receipt_cap > 0u) {
        receipt[0] = '\0';
    }
    if (out_result) {
        theron_v1_startup_runtime_entry_result_init(out_result);
    }
    if (!flow || !world || !request) {
        if (out_result) {
            out_result->result = THERON_STARTUP_ERR_NULL;
        }
        return 0;
    }

    verified_track02_request =
        theron_v1_startup_runtime_has_verified_track02_request(
            request->hucard_rom, request->hucard_rom_size, request->md5_hex);
    if (!verified_track02_request) {
        if (receipt && receipt_cap > 0u) {
            snprintf(receipt, receipt_cap,
                     "Track 02 bytes do not match the declared source identity");
        }
        if (out_result) out_result->result = THERON_STARTUP_ERR_NOT_READY;
        return 0;
    }
    if (verified_track02_request &&
        (theron_v1_track02_variant_for_md5(request->md5_hex) ==
             THERON_TRACK02_VARIANT_US_BIN ||
         theron_v1_track02_variant_for_md5(request->md5_hex) ==
             THERON_TRACK02_VARIANT_US_CLONECD_RAW ||
         theron_v1_track02_variant_for_md5(request->md5_hex) ==
             THERON_TRACK02_VARIANT_JP_BIN ||
         (theron_v1_track02_variant_for_md5(request->md5_hex) ==
              THERON_TRACK02_VARIANT_JP_REV1_ISO &&
          strcmp(request->md5_hex, THERON_TRACK02_MD5_JP_ISO) == 0) ||
         theron_v1_track02_variant_for_md5(request->md5_hex) ==
             THERON_TRACK02_VARIANT_US_ISO)) {
        memset(&source_roster_catalog, 0, sizeof(source_roster_catalog));
        if (theron_v1_track02_catalog_startup_roster_names(
                request->hucard_rom, request->hucard_rom_size,
                request->md5_hex, &source_roster_catalog) ==
                THERON_TRACK02_SIGNAL_OK &&
            source_roster_catalog.name_count > 0u &&
            source_roster_catalog.name_count <=
                THERON_STARTUP_MEDIA_ROSTER_CAPACITY) {
            memset(source_roster_names, 0, sizeof(source_roster_names));
            for (size_t i = 0u; i < source_roster_catalog.name_count; ++i) {
                source_roster_names[i] = source_roster_catalog.names[i].name;
            }
            effective_roster_names = source_roster_names;
            effective_roster_name_count = (int)source_roster_catalog.name_count;
        } else {
            /* Text is an optional presentation consumer.  The source roster
             * records still own stats, skills and equipment even when the
             * text marker is absent or the caller is a capture fixture. */
            effective_roster_names = request->roster_names;
            effective_roster_name_count = request->roster_name_count;
        }
    } else {
        effective_roster_names = request->roster_names;
        effective_roster_name_count = request->roster_name_count;
    }

    saved_world = (Theron_V1_World *)malloc(sizeof(*saved_world));
    if (!saved_world) {
        if (out_result) out_result->result = THERON_STARTUP_ERR_NOT_READY;
        return 0;
    }
    saved_flow = *flow;
    *saved_world = *world;

    result = theron_v1_startup_enter_forcefield_with_track02_roster(
        flow,
        &world->party,
        request->hucard_rom,
        request->hucard_rom_size,
        request->md5_hex,
        effective_roster_names,
        effective_roster_name_count);
    if (result != THERON_STARTUP_OK) {
        if (receipt && receipt_cap > 0u) {
            snprintf(receipt,
                     receipt_cap,
                     "startup-flow forcefield failed: %s",
                     theron_v1_startup_result_name(result));
        }
        if (out_result) {
            out_result->result = result;
        }
        *flow = saved_flow;
        *world = *saved_world;
        free(saved_world);
        return 0;
    }

    level_load_context.hucard_rom = request->hucard_rom;
    level_load_context.hucard_rom_size = request->hucard_rom_size;
    level_load_context.md5_hex = request->md5_hex;
    /* The atomic Track 02 roster handoff has already replaced the fixture
     * party with source-bound regional records.  Do not clear that party here:
     * the old cleanup erased the real HP/skills/equipment immediately before
     * the authenticated level-load gate.  Fixture callers remain isolated by
     * the compile-time fallback route; a verified request must retain its
     * source roster even when capture later blocks dungeon promotion. */
    theron_v1_startup_media_capture_track02_state_receipt(
        request->hucard_rom, request->hucard_rom_size, request->md5_hex,
        &media_receipt);
    result = theron_v1_startup_enter_runtime_from_forcefield(
        flow,
        world,
        theron_v1_startup_runtime_level_load_callback,
        &level_load_context,
        receipt,
        receipt_cap);
    if (out_result) {
        out_result->result = result;
    }
    if (result != THERON_STARTUP_OK) {
        if (receipt && receipt_cap > 0u && receipt[0] == '\0') {
            snprintf(receipt,
                     receipt_cap,
                     "startup-flow runtime entry failed: %s",
                     theron_v1_startup_result_name(result));
        }
        theron_v1_startup_runtime_entry_capture_failure_route(receipt,
                                                              verified_track02_request,
                                                              &media_receipt,
                                                              out_result);
        *flow = saved_flow;
        *world = *saved_world;
        free(saved_world);
        return 0;
    }

    theron_v1_startup_runtime_entry_capture_result(world,
                                                   receipt,
                                                   verified_track02_request,
                                                   verified_track02_request,
                                                   &media_receipt,
                                                   out_result);
    if (out_result) {
        Theron_V1StartupAllDungeonRouteReceipt all_routes;
        if (theron_v1_startup_runtime_capture_all_dungeon_routes(
                request->hucard_rom,
                request->hucard_rom_size,
                request->md5_hex,
                &media_receipt,
                &all_routes)) {
            out_result->all_dungeon_real_data_capture_ready =
                all_routes.real_data_capture_ready;
            out_result->all_dungeon_capture_count = all_routes.capture_count;
            out_result->all_dungeon_capture_mask = all_routes.dungeon_mask;
            out_result->exact_level_semantics_ready =
                all_routes.exact_level_semantics_ready;
            out_result->exact_object_semantics_ready =
                all_routes.exact_object_semantics_ready;
            out_result->no_fallback_semantic_role_mask =
                all_routes.no_fallback_semantic_role_mask;
            out_result->object_table_no_fallback_ready =
                all_routes.object_table_no_fallback_ready;
            out_result->object_table_blocked_anchor_mask =
                all_routes.object_table_blocked_anchor_mask;
            out_result->object_table_blocked_anchor_count =
                all_routes.object_table_blocked_anchor_count;
            out_result->nonstartup_level_no_fallback_ready =
                all_routes.nonstartup_level_no_fallback_ready;
            out_result->nonstartup_level_blocked_anchor_mask =
                all_routes.nonstartup_level_blocked_anchor_mask;
            out_result->nonstartup_level_blocked_anchor_count =
                all_routes.nonstartup_level_blocked_anchor_count;
            out_result->startup_level_blocked_anchor_mask =
                all_routes.startup_level_blocked_anchor_mask;
            out_result->startup_level_blocked_anchor_count =
                all_routes.startup_level_blocked_anchor_count;
            out_result->object_table_route_hash =
                all_routes.object_table_route_hash;
            out_result->level_route_hash = all_routes.level_route_hash;
            theron_v1_startup_copy_object_anchor_receipt(
                out_result->object_table_anchor_binding_status,
                out_result->object_table_anchor_hash,
                all_routes.object_table_anchor_binding_status,
                all_routes.object_table_anchor_hash);
            theron_v1_startup_copy_level_anchor_receipt_u64(
                out_result->startup_level_anchor_status,
                out_result->startup_level_anchor_raw_offsets,
                out_result->startup_level_anchor_user_data_offsets,
                out_result->startup_level_anchor_user_data_valid,
                out_result->startup_level_anchor_width,
                out_result->startup_level_anchor_height,
                out_result->startup_level_anchor_seed,
                out_result->startup_level_anchor_level_index,
                all_routes.startup_level_anchor_status,
                all_routes.startup_level_anchor_raw_offsets,
                all_routes.startup_level_anchor_user_data_offsets,
                all_routes.startup_level_anchor_user_data_valid,
                all_routes.startup_level_anchor_width,
                all_routes.startup_level_anchor_height,
                all_routes.startup_level_anchor_seed,
                all_routes.startup_level_anchor_level_index);
        }
    }
    free(saved_world);
    return 1;
}

int theron_v1_startup_runtime_entry_apply_receipt(
    const Theron_StartupActionPlan *plan,
    const Theron_V1StartupRuntimeEntryResult *result,
    const char *runtime_receipt,
    Theron_V1StartupRuntimeEntryApplyReceipt *out_receipt) {

    if (!out_receipt) {
        return 0;
    }
    theron_v1_startup_runtime_entry_apply_receipt_init(out_receipt);
    if (!plan || !result || result->result != THERON_STARTUP_OK ||
        !result->level_loaded) {
        return 0;
    }

    out_receipt->input_result = THERON_STARTUP_INPUT_RESULT_REDRAW;
    out_receipt->status_scope = plan->status_scope
        ? plan->status_scope
        : "BOOT";
    out_receipt->status = plan->status ? plan->status : "THERON READY";
    out_receipt->inspect_scope = "READY";
    out_receipt->runtime_level_source = result->runtime_level_source;
    out_receipt->track02_semantic_handoff =
        result->track02_semantic_handoff;
    out_receipt->track02_media_route = result->track02_media_route;
    out_receipt->track02_media_route_mask =
        result->track02_media.startup_bitmap_atlas_route_mask;
    out_receipt->track02_media_checksum =
        result->track02_media.startup_bitmap_atlas_checksum;
    theron_v1_startup_runtime_entry_apply_receipt_copy_media_spans(
        out_receipt,
        &result->track02_media);
    out_receipt->fallback_visuals_blocked =
        result->fallback_visuals_blocked;
    out_receipt->structured_runtime_route =
        result->structured_runtime_route;
    out_receipt->runtime_receipt_text_route =
        result->runtime_receipt_text_route;
    out_receipt->track02_level_bank = result->track02_level_bank;
    out_receipt->all_dungeon_real_data_capture_ready =
        result->all_dungeon_real_data_capture_ready;
    out_receipt->all_dungeon_capture_count =
        result->all_dungeon_capture_count;
    out_receipt->all_dungeon_capture_mask =
        result->all_dungeon_capture_mask;
    out_receipt->exact_level_semantics_ready =
        result->exact_level_semantics_ready;
    out_receipt->exact_object_semantics_ready =
        result->exact_object_semantics_ready;
    out_receipt->no_fallback_semantic_role_mask =
        result->no_fallback_semantic_role_mask;
    out_receipt->object_table_no_fallback_ready =
        result->object_table_no_fallback_ready;
    out_receipt->object_table_blocked_anchor_mask =
        result->object_table_blocked_anchor_mask;
    out_receipt->object_table_blocked_anchor_count =
        result->object_table_blocked_anchor_count;
    out_receipt->nonstartup_level_no_fallback_ready =
        result->nonstartup_level_no_fallback_ready;
    out_receipt->nonstartup_level_blocked_anchor_mask =
        result->nonstartup_level_blocked_anchor_mask;
    out_receipt->nonstartup_level_blocked_anchor_count =
        result->nonstartup_level_blocked_anchor_count;
    out_receipt->startup_level_blocked_anchor_mask =
        result->startup_level_blocked_anchor_mask;
    out_receipt->startup_level_blocked_anchor_count =
        result->startup_level_blocked_anchor_count;
    out_receipt->object_table_route_hash = result->object_table_route_hash;
    out_receipt->level_route_hash = result->level_route_hash;
    theron_v1_startup_copy_object_anchor_receipt(
        out_receipt->object_table_anchor_binding_status,
        out_receipt->object_table_anchor_hash,
        result->object_table_anchor_binding_status,
        result->object_table_anchor_hash);
    theron_v1_startup_copy_level_anchor_receipt_u64(
        out_receipt->startup_level_anchor_status,
        out_receipt->startup_level_anchor_raw_offsets,
        out_receipt->startup_level_anchor_user_data_offsets,
        out_receipt->startup_level_anchor_user_data_valid,
        out_receipt->startup_level_anchor_width,
        out_receipt->startup_level_anchor_height,
        out_receipt->startup_level_anchor_seed,
        out_receipt->startup_level_anchor_level_index,
        result->startup_level_anchor_status,
        result->startup_level_anchor_raw_offsets,
        result->startup_level_anchor_user_data_offsets,
        result->startup_level_anchor_user_data_valid,
        result->startup_level_anchor_width,
        result->startup_level_anchor_height,
        result->startup_level_anchor_seed,
        result->startup_level_anchor_level_index);
    if (runtime_receipt && runtime_receipt[0]) {
        snprintf(out_receipt->inspect_detail,
                 sizeof(out_receipt->inspect_detail),
                 "%s route=%s semantic=%d fallback_blocked=%d structured=%d text_route=%d no_fallback_roles=0x%x object_block=0x%x level_block=0x%x",
                 runtime_receipt,
                 theron_v1_startup_runtime_level_source_name(
                     result->runtime_level_source),
                 result->track02_semantic_handoff,
                 result->fallback_visuals_blocked,
                 result->structured_runtime_route,
                 result->runtime_receipt_text_route,
                 result->no_fallback_semantic_role_mask,
                 result->object_table_blocked_anchor_mask,
                 result->nonstartup_level_blocked_anchor_mask);
        out_receipt->log_receipt = 1;
    }
    out_receipt->log_first_line = "T0: THERON LOADED";
    return 1;
}

static int theron_v1_startup_runtime_entry_failure_apply_receipt(
    const Theron_StartupActionPlan *plan,
    const Theron_V1StartupRuntimeEntryResult *result,
    const char *runtime_receipt,
    Theron_V1StartupRuntimeEntryApplyReceipt *out_receipt) {

    const char *status;

    if (!out_receipt) {
        return 0;
    }
    theron_v1_startup_runtime_entry_apply_receipt_init(out_receipt);
    status = (runtime_receipt && runtime_receipt[0])
        ? runtime_receipt
        : "THERON RUNTIME ENTRY FAILED";
    out_receipt->input_result = THERON_STARTUP_INPUT_RESULT_REDRAW;
    out_receipt->status_scope = (plan && plan->status_scope)
        ? plan->status_scope
        : "READY";
    out_receipt->status = status;
    out_receipt->inspect_scope = "READY";
    if (result) {
        out_receipt->runtime_level_source = result->runtime_level_source;
        out_receipt->track02_semantic_handoff =
            result->track02_semantic_handoff;
        out_receipt->track02_media_route = result->track02_media_route;
        out_receipt->track02_media_route_mask =
            result->track02_media.startup_bitmap_atlas_route_mask;
        out_receipt->track02_media_checksum =
            result->track02_media.startup_bitmap_atlas_checksum;
        theron_v1_startup_runtime_entry_apply_receipt_copy_media_spans(
            out_receipt,
            &result->track02_media);
        out_receipt->fallback_visuals_blocked =
            result->fallback_visuals_blocked;
        out_receipt->structured_runtime_route =
            result->structured_runtime_route;
        out_receipt->runtime_receipt_text_route =
            result->runtime_receipt_text_route;
        out_receipt->all_dungeon_real_data_capture_ready =
            result->all_dungeon_real_data_capture_ready;
        out_receipt->all_dungeon_capture_count =
            result->all_dungeon_capture_count;
        out_receipt->all_dungeon_capture_mask =
            result->all_dungeon_capture_mask;
        out_receipt->exact_level_semantics_ready =
            result->exact_level_semantics_ready;
        out_receipt->exact_object_semantics_ready =
            result->exact_object_semantics_ready;
        out_receipt->no_fallback_semantic_role_mask =
            result->no_fallback_semantic_role_mask;
        out_receipt->object_table_no_fallback_ready =
            result->object_table_no_fallback_ready;
        out_receipt->object_table_blocked_anchor_mask =
            result->object_table_blocked_anchor_mask;
        out_receipt->object_table_blocked_anchor_count =
            result->object_table_blocked_anchor_count;
        out_receipt->nonstartup_level_no_fallback_ready =
            result->nonstartup_level_no_fallback_ready;
        out_receipt->nonstartup_level_blocked_anchor_mask =
            result->nonstartup_level_blocked_anchor_mask;
        out_receipt->nonstartup_level_blocked_anchor_count =
            result->nonstartup_level_blocked_anchor_count;
        out_receipt->startup_level_blocked_anchor_mask =
            result->startup_level_blocked_anchor_mask;
        out_receipt->startup_level_blocked_anchor_count =
            result->startup_level_blocked_anchor_count;
        out_receipt->object_table_route_hash =
            result->object_table_route_hash;
        out_receipt->level_route_hash = result->level_route_hash;
        theron_v1_startup_copy_object_anchor_receipt(
            out_receipt->object_table_anchor_binding_status,
            out_receipt->object_table_anchor_hash,
            result->object_table_anchor_binding_status,
            result->object_table_anchor_hash);
        theron_v1_startup_copy_level_anchor_receipt_u64(
            out_receipt->startup_level_anchor_status,
            out_receipt->startup_level_anchor_raw_offsets,
            out_receipt->startup_level_anchor_user_data_offsets,
            out_receipt->startup_level_anchor_user_data_valid,
            out_receipt->startup_level_anchor_width,
            out_receipt->startup_level_anchor_height,
            out_receipt->startup_level_anchor_seed,
            out_receipt->startup_level_anchor_level_index,
            result->startup_level_anchor_status,
            result->startup_level_anchor_raw_offsets,
            result->startup_level_anchor_user_data_offsets,
            result->startup_level_anchor_user_data_valid,
            result->startup_level_anchor_width,
            result->startup_level_anchor_height,
            result->startup_level_anchor_seed,
            result->startup_level_anchor_level_index);
    }
    snprintf(out_receipt->inspect_detail,
             sizeof(out_receipt->inspect_detail),
             "%s%s%s route=%s semantic=%d fallback_blocked=%d structured=%d text_route=%d",
             status,
             result ? " result=" : "",
             result ? theron_v1_startup_result_name(result->result) : "",
             result
                 ? theron_v1_startup_runtime_level_source_name(
                       result->runtime_level_source)
                 : "none",
             result ? result->track02_semantic_handoff : 0,
             result ? result->fallback_visuals_blocked : 0,
             result ? result->structured_runtime_route : 0,
             result ? result->runtime_receipt_text_route : 0);
    out_receipt->log_first_line = "T0: THERON BLOCKED";
    out_receipt->log_receipt = 1;
    return 1;
}

int theron_v1_startup_runtime_entry_state_receipt_from_result(
    const Theron_StartupFlow *flow,
    const Theron_V1StartupRuntimeEntryResult *result,
    Theron_StartupStateReceipt *out_receipt) {

    if (!flow || !result || !out_receipt ||
        result->result != THERON_STARTUP_OK) {
        return 0;
    }
    if (!theron_v1_startup_state_receipt_from_flow(flow, out_receipt)) {
        return 0;
    }
    out_receipt->set_level_loaded = 1;
    out_receipt->level_loaded = result->level_loaded;
    out_receipt->set_party_pose = 1;
    out_receipt->party_x = result->party_x;
    out_receipt->party_y = result->party_y;
    out_receipt->party_dir = result->party_dir;
    out_receipt->set_tick_count = 1;
    out_receipt->tick_count = result->tick_count;
    out_receipt->set_runtime_level_route = 1;
    out_receipt->runtime_level_source = result->runtime_level_source;
    out_receipt->runtime_track02_semantic_handoff =
        result->track02_semantic_handoff;
    out_receipt->runtime_fallback_visuals_blocked =
        result->fallback_visuals_blocked;
    out_receipt->runtime_structured_route =
        result->structured_runtime_route;
    out_receipt->runtime_receipt_text_route =
        result->runtime_receipt_text_route;
    out_receipt->runtime_track02_media_route =
        result->track02_media_route;
    out_receipt->runtime_track02_media_route_mask =
        result->track02_media.startup_bitmap_atlas_route_mask;
    out_receipt->runtime_track02_media_checksum =
        result->track02_media.startup_bitmap_atlas_checksum;
    out_receipt->runtime_track02_media_title_first_raw_offset =
        (uint64_t)result->track02_media.startup_bitmap_title_first_raw_offset;
    out_receipt->runtime_track02_media_title_last_raw_offset =
        (uint64_t)result->track02_media.startup_bitmap_title_last_raw_offset;
    out_receipt->runtime_track02_media_title_first_user_data_offset =
        (uint64_t)
            result->track02_media.startup_bitmap_title_first_user_data_offset;
    out_receipt->runtime_track02_media_title_last_user_data_offset =
        (uint64_t)
            result->track02_media.startup_bitmap_title_last_user_data_offset;
    out_receipt->runtime_track02_media_stage_first_raw_offset =
        (uint64_t)result->track02_media.startup_bitmap_stage_first_raw_offset;
    out_receipt->runtime_track02_media_stage_last_raw_offset =
        (uint64_t)result->track02_media.startup_bitmap_stage_last_raw_offset;
    out_receipt->runtime_track02_media_stage_first_user_data_offset =
        (uint64_t)
            result->track02_media.startup_bitmap_stage_first_user_data_offset;
    out_receipt->runtime_track02_media_stage_last_user_data_offset =
        (uint64_t)
            result->track02_media.startup_bitmap_stage_last_user_data_offset;
    out_receipt->runtime_track02_media_soul_room_first_raw_offset =
        (uint64_t)
            result->track02_media.startup_bitmap_soul_room_first_raw_offset;
    out_receipt->runtime_track02_media_soul_room_last_raw_offset =
        (uint64_t)
            result->track02_media.startup_bitmap_soul_room_last_raw_offset;
    out_receipt->runtime_track02_media_soul_room_first_user_data_offset =
        (uint64_t)result->track02_media
            .startup_bitmap_soul_room_first_user_data_offset;
    out_receipt->runtime_track02_media_soul_room_last_user_data_offset =
        (uint64_t)result->track02_media
            .startup_bitmap_soul_room_last_user_data_offset;
    out_receipt->runtime_track02_media_forcefield_first_raw_offset =
        (uint64_t)
            result->track02_media.startup_bitmap_forcefield_first_raw_offset;
    out_receipt->runtime_track02_media_forcefield_last_raw_offset =
        (uint64_t)
            result->track02_media.startup_bitmap_forcefield_last_raw_offset;
    out_receipt->runtime_track02_media_forcefield_first_user_data_offset =
        (uint64_t)result->track02_media
            .startup_bitmap_forcefield_first_user_data_offset;
    out_receipt->runtime_track02_media_forcefield_last_user_data_offset =
        (uint64_t)result->track02_media
            .startup_bitmap_forcefield_last_user_data_offset;
    out_receipt->runtime_object_table_blocked_anchor_mask =
        result->object_table_blocked_anchor_mask;
    out_receipt->runtime_object_table_blocked_anchor_count =
        result->object_table_blocked_anchor_count;
    out_receipt->runtime_nonstartup_level_blocked_anchor_mask =
        result->nonstartup_level_blocked_anchor_mask;
    out_receipt->runtime_nonstartup_level_blocked_anchor_count =
        result->nonstartup_level_blocked_anchor_count;
    out_receipt->runtime_startup_level_blocked_anchor_mask =
        result->startup_level_blocked_anchor_mask;
    out_receipt->runtime_startup_level_blocked_anchor_count =
        result->startup_level_blocked_anchor_count;
    theron_v1_startup_copy_object_anchor_receipt(
        out_receipt->runtime_object_table_anchor_binding_status,
        out_receipt->runtime_object_table_anchor_hash,
        result->object_table_anchor_binding_status,
        result->object_table_anchor_hash);
    theron_v1_startup_copy_level_anchor_receipt_u64(
        out_receipt->runtime_startup_level_anchor_status,
        out_receipt->runtime_startup_level_anchor_raw_offsets,
        out_receipt->runtime_startup_level_anchor_user_data_offsets,
        out_receipt->runtime_startup_level_anchor_user_data_valid,
        out_receipt->runtime_startup_level_anchor_width,
        out_receipt->runtime_startup_level_anchor_height,
        out_receipt->runtime_startup_level_anchor_seed,
        out_receipt->runtime_startup_level_anchor_level_index,
        result->startup_level_anchor_status,
        result->startup_level_anchor_raw_offsets,
        result->startup_level_anchor_user_data_offsets,
        result->startup_level_anchor_user_data_valid,
        result->startup_level_anchor_width,
        result->startup_level_anchor_height,
        result->startup_level_anchor_seed,
        result->startup_level_anchor_level_index);
    return 1;
}

static int theron_v1_startup_runtime_initial_level_with_receipts_impl(
    Theron_V1_World *world,
    const uint8_t *hucard_rom,
    size_t hucard_rom_size,
    const char *md5_hex,
    Theron_DungeonID dungeon_id,
    const Theron_StartupActionPlan *plan,
    Theron_V1StartupRuntimeEntryResult *out_result,
    Theron_V1StartupRuntimeEntryApplyReceipt *out_apply_receipt,
    Theron_StartupStateReceipt *out_state_receipt,
    char *receipt,
    size_t receipt_cap,
    int receipt_only) {

    Theron_V1StartupRuntimeEntryResult local_result;
    Theron_V1StartupRuntimeEntryResult *result =
        out_result ? out_result : &local_result;
    Theron_V1StartupRuntimeEntryApplyReceipt apply_receipt;
    Theron_StartupFlow flow;
    int verified_track02_request;
    Theron_StartupMediaStateReceipt media_receipt;
    Theron_V1_World inspection_world;
    Theron_V1_World *result_world = world;

    theron_v1_startup_runtime_entry_result_init(result);
    theron_v1_startup_runtime_entry_apply_receipt_init(&apply_receipt);
    if (out_apply_receipt) {
        theron_v1_startup_runtime_entry_apply_receipt_init(
            out_apply_receipt);
    }
    if (out_state_receipt) {
        theron_v1_startup_state_receipt_init(out_state_receipt);
    }

    verified_track02_request =
        theron_v1_startup_runtime_has_verified_track02_request(
            hucard_rom,
            hucard_rom_size,
            md5_hex);
    theron_v1_startup_media_capture_track02_state_receipt(
        hucard_rom, hucard_rom_size, md5_hex, &media_receipt);
    if (receipt_only) {
        if (!world) return 0;
        inspection_world = *world;
        if (!theron_v1_startup_media_bind_runtime_receipt(
                &inspection_world, &media_receipt) ||
            !theron_v1_startup_runtime_inspect_track02_initial_level(
                &inspection_world, hucard_rom, hucard_rom_size, md5_hex,
                dungeon_id, receipt, receipt_cap)) {
            result->result = THERON_STARTUP_ERR_LEVEL_LOAD;
            theron_v1_startup_runtime_entry_capture_failure_route(
                receipt, verified_track02_request, &media_receipt, result);
            theron_v1_startup_runtime_entry_failure_apply_receipt(
                plan, result, receipt, &apply_receipt);
            if (out_apply_receipt) *out_apply_receipt = apply_receipt;
            return 0;
        }
        result_world = &inspection_world;
    } else if (!theron_v1_startup_runtime_load_initial_level(world,
                                                      hucard_rom,
                                                      hucard_rom_size,
                                                      md5_hex,
                                                      dungeon_id,
                                                      receipt,
                                                      receipt_cap)) {
        result->result = THERON_STARTUP_ERR_LEVEL_LOAD;
        theron_v1_startup_runtime_entry_capture_failure_route(receipt,
                                                              verified_track02_request,
                                                              &media_receipt,
                                                              result);
        theron_v1_startup_runtime_entry_failure_apply_receipt(
            plan,
            result,
            receipt,
            &apply_receipt);
        if (out_apply_receipt) {
            *out_apply_receipt = apply_receipt;
        }
        return 0;
    }

    theron_v1_startup_runtime_entry_capture_result(result_world,
                                                   receipt,
                                                   verified_track02_request,
                                                   verified_track02_request,
                                                   &media_receipt,
                                                   result);
    if (verified_track02_request) {
        Theron_V1StartupAllDungeonRouteReceipt all_routes;
        if (theron_v1_startup_runtime_capture_all_dungeon_routes(
                hucard_rom,
                hucard_rom_size,
                md5_hex,
                &media_receipt,
                &all_routes)) {
            result->all_dungeon_real_data_capture_ready =
                all_routes.real_data_capture_ready;
            result->all_dungeon_capture_count = all_routes.capture_count;
            result->all_dungeon_capture_mask = all_routes.dungeon_mask;
            result->exact_level_semantics_ready =
                all_routes.exact_level_semantics_ready;
            result->exact_object_semantics_ready =
                all_routes.exact_object_semantics_ready;
            result->no_fallback_semantic_role_mask =
                all_routes.no_fallback_semantic_role_mask;
            result->object_table_no_fallback_ready =
                all_routes.object_table_no_fallback_ready;
            result->object_table_blocked_anchor_mask =
                all_routes.object_table_blocked_anchor_mask;
            result->object_table_blocked_anchor_count =
                all_routes.object_table_blocked_anchor_count;
            result->nonstartup_level_no_fallback_ready =
                all_routes.nonstartup_level_no_fallback_ready;
            result->nonstartup_level_blocked_anchor_mask =
                all_routes.nonstartup_level_blocked_anchor_mask;
            result->nonstartup_level_blocked_anchor_count =
                all_routes.nonstartup_level_blocked_anchor_count;
            result->startup_level_blocked_anchor_mask =
                all_routes.startup_level_blocked_anchor_mask;
            result->startup_level_blocked_anchor_count =
                all_routes.startup_level_blocked_anchor_count;
            result->object_table_route_hash =
                all_routes.object_table_route_hash;
            result->level_route_hash = all_routes.level_route_hash;
            theron_v1_startup_copy_object_anchor_receipt(
                result->object_table_anchor_binding_status,
                result->object_table_anchor_hash,
                all_routes.object_table_anchor_binding_status,
                all_routes.object_table_anchor_hash);
            theron_v1_startup_copy_level_anchor_receipt_u64(
                result->startup_level_anchor_status,
                result->startup_level_anchor_raw_offsets,
                result->startup_level_anchor_user_data_offsets,
                result->startup_level_anchor_user_data_valid,
                result->startup_level_anchor_width,
                result->startup_level_anchor_height,
                result->startup_level_anchor_seed,
                result->startup_level_anchor_level_index,
                all_routes.startup_level_anchor_status,
                all_routes.startup_level_anchor_raw_offsets,
                all_routes.startup_level_anchor_user_data_offsets,
                all_routes.startup_level_anchor_user_data_valid,
                all_routes.startup_level_anchor_width,
                all_routes.startup_level_anchor_height,
                all_routes.startup_level_anchor_seed,
                all_routes.startup_level_anchor_level_index);
        }
    }
    theron_v1_startup_flow_init(&flow);
    flow.phase = THERON_STARTUP_PHASE_IN_DUNGEON;
    flow.selected_dungeon = dungeon_id;
    flow.forcefield_entered = 1;
    if (out_state_receipt &&
        !theron_v1_startup_runtime_entry_state_receipt_from_result(
            &flow,
            result,
            out_state_receipt)) {
        return 0;
    }
    if (!theron_v1_startup_runtime_entry_apply_receipt(plan,
                                                       result,
                                                       receipt,
                                                       &apply_receipt)) {
        return 0;
    }
    if (out_apply_receipt) {
        *out_apply_receipt = apply_receipt;
    }
    return 1;
}

int theron_v1_startup_runtime_load_initial_level_with_receipts(
    Theron_V1_World *world,
    const uint8_t *hucard_rom,
    size_t hucard_rom_size,
    const char *md5_hex,
    Theron_DungeonID dungeon_id,
    const Theron_StartupActionPlan *plan,
    Theron_V1StartupRuntimeEntryResult *out_result,
    Theron_V1StartupRuntimeEntryApplyReceipt *out_apply_receipt,
    Theron_StartupStateReceipt *out_state_receipt,
    char *receipt,
    size_t receipt_cap) {
    return theron_v1_startup_runtime_initial_level_with_receipts_impl(
        world, hucard_rom, hucard_rom_size, md5_hex, dungeon_id, plan,
        out_result, out_apply_receipt, out_state_receipt, receipt, receipt_cap,
        0);
}

int theron_v1_startup_runtime_inspect_initial_level_with_receipts(
    Theron_V1_World *world,
    const uint8_t *hucard_rom,
    size_t hucard_rom_size,
    const char *md5_hex,
    Theron_DungeonID dungeon_id,
    const Theron_StartupActionPlan *plan,
    Theron_V1StartupRuntimeEntryResult *out_result,
    Theron_V1StartupRuntimeEntryApplyReceipt *out_apply_receipt,
    Theron_StartupStateReceipt *out_state_receipt,
    char *receipt,
    size_t receipt_cap) {
    return theron_v1_startup_runtime_initial_level_with_receipts_impl(
        world, hucard_rom, hucard_rom_size, md5_hex,
        dungeon_id, plan, out_result, out_apply_receipt, out_state_receipt,
        receipt, receipt_cap, 1);
}

int theron_v1_startup_runtime_load_initial_level_with_host_receipts(
    Theron_V1_World *world,
    const uint8_t *hucard_rom,
    size_t hucard_rom_size,
    const char *md5_hex,
    Theron_DungeonID dungeon_id,
    const Theron_StartupActionPlan *plan,
    Theron_V1StartupRuntimeEntryResult *out_result,
    Theron_StartupHostReceipt *out_host_receipt,
    Theron_StartupStateReceipt *out_state_receipt,
    char *receipt,
    size_t receipt_cap) {

    Theron_V1StartupRuntimeEntryApplyReceipt apply_receipt;

    theron_v1_startup_runtime_entry_apply_receipt_init(&apply_receipt);
    if (out_host_receipt) {
        theron_v1_startup_host_receipt_init(out_host_receipt);
    }
    if (!theron_v1_startup_runtime_load_initial_level_with_receipts(
            world,
            hucard_rom,
            hucard_rom_size,
            md5_hex,
            dungeon_id,
            plan,
            out_result,
            &apply_receipt,
            out_state_receipt,
            receipt,
            receipt_cap)) {
        if (out_host_receipt) {
            theron_v1_startup_host_receipt_from_runtime_entry_apply(
                &apply_receipt,
                out_host_receipt);
        }
        return 0;
    }
    if (out_host_receipt &&
        !theron_v1_startup_host_receipt_from_runtime_entry_apply(
            &apply_receipt,
            out_host_receipt)) {
        return 0;
    }
    return 1;
}

int theron_v1_startup_runtime_enter_from_forcefield_with_receipts(
    Theron_StartupFlow *flow,
    Theron_V1_World *world,
    const Theron_V1StartupRuntimeEntryRequest *request,
    const Theron_StartupActionPlan *plan,
    Theron_V1StartupRuntimeEntryResult *out_result,
    Theron_V1StartupRuntimeEntryApplyReceipt *out_apply_receipt,
    Theron_StartupStateReceipt *out_state_receipt,
    char *receipt,
    size_t receipt_cap) {

    Theron_V1StartupRuntimeEntryResult local_result;
    Theron_V1StartupRuntimeEntryResult *result =
        out_result ? out_result : &local_result;

    theron_v1_startup_runtime_entry_result_init(result);
    if (out_apply_receipt) {
        theron_v1_startup_runtime_entry_apply_receipt_init(
            out_apply_receipt);
    }
    if (out_state_receipt) {
        theron_v1_startup_state_receipt_init(out_state_receipt);
    }
    if (!theron_v1_startup_runtime_enter_from_forcefield(flow,
                                                         world,
                                                         request,
                                                         result,
                                                         receipt,
                                                         receipt_cap)) {
        if (out_apply_receipt) {
            theron_v1_startup_runtime_entry_failure_apply_receipt(
                plan,
                result,
                receipt,
                out_apply_receipt);
        }
        return 0;
    }
    if (out_state_receipt &&
        !theron_v1_startup_runtime_entry_state_receipt_from_result(
            flow,
            result,
            out_state_receipt)) {
        return 0;
    }
    if (out_apply_receipt &&
        !theron_v1_startup_runtime_entry_apply_receipt(plan,
                                                       result,
                                                       receipt,
                                                       out_apply_receipt)) {
        return 0;
    }
    return 1;
}

int theron_v1_startup_runtime_enter_from_forcefield_facts_with_receipts(
    Theron_StartupFlow *flow,
    Theron_V1_World *world,
    const uint8_t *hucard_rom,
    size_t hucard_rom_size,
    const char *md5_hex,
    const char startup_roster_names[][THERON_TRACK02_STARTUP_ROSTER_NAME_CAPACITY],
    int startup_roster_name_count,
    const Theron_StartupActionPlan *plan,
    Theron_V1StartupRuntimeEntryResult *out_result,
    Theron_V1StartupRuntimeEntryApplyReceipt *out_apply_receipt,
    Theron_StartupStateReceipt *out_state_receipt,
    char *receipt,
    size_t receipt_cap) {

    Theron_V1StartupRuntimeEntryRequest request;
    const char *roster_names[THERON_STARTUP_MEDIA_ROSTER_CAPACITY];
    int roster_count;
    int i;

    memset(roster_names, 0, sizeof(roster_names));
    roster_count = startup_roster_name_count;
    if (roster_count < 0) {
        roster_count = 0;
    }
    if (roster_count > (int)THERON_STARTUP_MEDIA_ROSTER_CAPACITY) {
        roster_count = (int)THERON_STARTUP_MEDIA_ROSTER_CAPACITY;
    }
    for (i = 0; i < roster_count; ++i) {
        roster_names[i] = startup_roster_names ? startup_roster_names[i] : NULL;
    }

    theron_v1_startup_runtime_entry_request_init(&request);
    request.hucard_rom = hucard_rom;
    request.hucard_rom_size = hucard_rom_size;
    request.md5_hex = md5_hex;
    request.roster_names = roster_names;
    request.roster_name_count = roster_count;
    return theron_v1_startup_runtime_enter_from_forcefield_with_receipts(
        flow,
        world,
        &request,
        plan,
        out_result,
        out_apply_receipt,
        out_state_receipt,
        receipt,
        receipt_cap);
}

int theron_v1_startup_runtime_enter_from_forcefield_facts_with_host_receipts(
    Theron_StartupFlow *flow,
    Theron_V1_World *world,
    const uint8_t *hucard_rom,
    size_t hucard_rom_size,
    const char *md5_hex,
    const char startup_roster_names[][THERON_TRACK02_STARTUP_ROSTER_NAME_CAPACITY],
    int startup_roster_name_count,
    const Theron_StartupActionPlan *plan,
    Theron_V1StartupRuntimeEntryResult *out_result,
    Theron_StartupHostReceipt *out_host_receipt,
    Theron_StartupStateReceipt *out_state_receipt,
    char *receipt,
    size_t receipt_cap) {

    Theron_V1StartupRuntimeEntryApplyReceipt apply_receipt;

    theron_v1_startup_runtime_entry_apply_receipt_init(&apply_receipt);
    if (out_host_receipt) {
        theron_v1_startup_host_receipt_init(out_host_receipt);
    }
    if (!theron_v1_startup_runtime_enter_from_forcefield_facts_with_receipts(
            flow,
            world,
            hucard_rom,
            hucard_rom_size,
            md5_hex,
            startup_roster_names,
            startup_roster_name_count,
            plan,
            out_result,
            &apply_receipt,
            out_state_receipt,
            receipt,
            receipt_cap)) {
        if (out_host_receipt) {
            theron_v1_startup_host_receipt_from_runtime_entry_apply(
                &apply_receipt,
                out_host_receipt);
        }
        return 0;
    }
    if (out_host_receipt &&
        !theron_v1_startup_host_receipt_from_runtime_entry_apply(
            &apply_receipt,
            out_host_receipt)) {
        return 0;
    }
    return 1;
}

int theron_v1_startup_runtime_enter_from_forcefield_boot_profile_with_host_receipts(
    Theron_StartupFlow *flow,
    Theron_V1_World *world,
    const uint8_t *hucard_rom,
    size_t hucard_rom_size,
    const void *boot_profile,
    const char startup_roster_names[][THERON_TRACK02_STARTUP_ROSTER_NAME_CAPACITY],
    int startup_roster_name_count,
    const Theron_StartupActionPlan *plan,
    Theron_V1StartupRuntimeEntryResult *out_result,
    Theron_StartupHostReceipt *out_host_receipt,
    Theron_StartupStateReceipt *out_state_receipt,
    char *receipt,
    size_t receipt_cap) {

    const Theron_V1_BootProfile *profile =
        (const Theron_V1_BootProfile *)boot_profile;
    const char *md5_hex =
        (profile && profile->graphics_md5[0]) ? profile->graphics_md5 : NULL;
    Theron_Track02Variant variant =
        theron_v1_track02_variant_for_md5(md5_hex);
    Theron_V1StartupRuntimeInitialRouteReceipt route_receipt;
    Theron_V1_World candidate_world;
    int jp_cue_iso_source =
        variant == THERON_TRACK02_VARIANT_JP_REV1_ISO &&
        md5_hex && strcmp(md5_hex, THERON_TRACK02_MD5_JP_ISO) == 0;

    /* Capture admission controls visual presentation. Verified raw BINs may
     * still use the source-only map/thing handoff in the common route. The
     * complete JP CUE ISO has the same authenticated user-data bytes after
     * INDEX 01, so it can use that source handoff without inventing a raw
     * sector spawn witness. */
    if (variant == THERON_TRACK02_VARIANT_JP_BIN ||
        variant == THERON_TRACK02_VARIANT_US_BIN ||
        variant == THERON_TRACK02_VARIANT_US_CLONECD_RAW ||
        jp_cue_iso_source) {
        if (theron_v1_boot_track02_capture_admission_allows_initial_level(
                profile, hucard_rom, hucard_rom_size,
                flow ? flow->selected_dungeon : 0, 0)) {
            candidate_world = *world;
            if (theron_v1_startup_runtime_receive_boot_profile_initial_route(
                    profile, &candidate_world, hucard_rom, hucard_rom_size,
                    flow ? flow->selected_dungeon : 0, &route_receipt)) {
                *world = candidate_world;
            }
        } else {
            candidate_world = *world;
            if (!theron_v1_startup_runtime_load_source_dungeon(
                    &candidate_world, hucard_rom, hucard_rom_size, md5_hex,
                    flow ? flow->selected_dungeon : 0, NULL, 0u)) {
                if (out_result) {
                    theron_v1_startup_runtime_entry_result_init(out_result);
                    out_result->result = THERON_STARTUP_ERR_DUNGEON_ENTRY;
                }
                if (out_host_receipt) {
                    theron_v1_startup_host_receipt_init(out_host_receipt);
                    out_host_receipt->input_result =
                        THERON_STARTUP_INPUT_RESULT_REDRAW;
                    out_host_receipt->status_scope = "TRACK02 ADMISSION";
                    out_host_receipt->status =
                        "AUTHENTIC CAPTURE ADMISSION REQUIRED; fallback visuals blocked";
                    out_host_receipt->inspect_scope = "TRACK02 ADMISSION";
                    snprintf(out_host_receipt->inspect_detail,
                             sizeof(out_host_receipt->inspect_detail),
                             "%s", out_host_receipt->status);
                }
                if (out_state_receipt)
                    theron_v1_startup_state_receipt_init(out_state_receipt);
                if (receipt && receipt_cap > 0u)
                    snprintf(receipt, receipt_cap,
                             "Track02 capture admission required before forcefield entry; fallback visuals blocked");
                return 0;
            }
        }
    } else if (variant != THERON_TRACK02_VARIANT_US_ISO) {
        return 0;
    }

    candidate_world = *world;

    if (!theron_v1_startup_runtime_enter_from_forcefield_facts_with_host_receipts(
        flow,
        &candidate_world,
        hucard_rom,
        hucard_rom_size,
        md5_hex,
        startup_roster_names,
        startup_roster_name_count,
        plan,
        out_result,
        out_host_receipt,
        out_state_receipt,
        receipt,
        receipt_cap)) {
        return 0;
    }
    *world = candidate_world;
    return 1;
}

/*
 * dm2_v1_boot.c — DM2 V1 Boot Profile Implementation
 *
 * Phase 1: Runtime profile split for Skullkeep/DM2.
 * Separates DM2 boot from DM1/CSB, including:
 *   - Asset discovery by known DM2 hashes; filenames are display metadata
 *   - Menu launch routing
 *   - Save namespace (saves/dm2/)
 *   - Platform/version diagnostics
 *   - Deterministic config
 *
 * Source-lock anchors:
 *   SKULL.ASM T560  — DUNGEON_Load: header parsing, dungeon_seed
 *   SKULL.ASM T000  — DM2 title screen / startup entry
 *   SKULL.ASM T800  — outdoor/shop/NPC entry points
 *   SKULL.ASM T520  — party placement and start position
 *   SKULL.ASM T048  — platform detection and version label
 *   SKULL.ASM T200  — save namespace resolution
 */

#include "dm2_v1_boot.h"
#include "dm2_v1_media_path.h"
#include "dm2_v1_gdat_hud_m11_command.h"
#include "dm2_v1_gdat_wall_m11_command.h"
#include "dm2_v1_gdat_door_overlay_m11_command.h"
#include "dm2_v1_boot_startup_view_model.h"
#include "dm2_v1_asset_loader.h"
#include "dm2_v1_weather_gdat.h"
#include "dm2_v1_creature.h"
#include "dm2_v1_creature_animation_gdat.h"
#include "dm2_v1_game.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_sksave_game_load_owner.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_random_pc34_compat.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_save_load.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_xrect_pc34_compat.h"
#include "dm2_v1_sound.h"
#include "dm2_v1_music_map.h"
#include "dm2_v1_cdda_cd_dat.h"
#include "dm2_v1_mac_media.h"
#include "firestaff_zip_extract.h"
#include "dm2_v1_startup_menu.h"
#include "dm2_v1_startup_presentation.h"
#include "dm2_v1_viewport_renderer.h"
#include "asset_find_by_hash.h"
#include "dm2_v1_amiga_lzx.h"
#include "dm2_v1_fmtowns_disc.h"
#include "dm2_v1_fmtowns_cdda_music.h"
#include "dm2_v1_dos_intro_mve_owner.h"
#include "firestaff_amiga_adf.h"
#include "firestaff_fmtowns_disc.h"
#include "fs_portable_compat.h"
#include <stdlib.h>
#include <string.h>

static void dm2_v1_boot_release_fmtowns_disc_image(
    DM2_V1_BootProfile *profile) {
    if (!profile) return;
    if (profile->fmtowns_disc_image_is_mapped) {
        firestaff_zip_free_mapped(profile->fmtowns_disc_image,
                                  profile->fmtowns_disc_image_size);
    } else {
        free(profile->fmtowns_disc_image);
    }
    profile->fmtowns_disc_image = NULL;
    profile->fmtowns_disc_image_size = 0u;
    profile->fmtowns_disc_image_is_mapped = 0;
}

static uint32_t dm2_v1_boot_packaged_capture_hash_step(uint32_t hash,
                                                        uint32_t value);
static int dm2_v1_boot_viewport_asset_address(int gdat_index,
                                              int *out_category,
                                              int *out_index,
                                              int *out_field);
static void dm2_md5_bytes_hex(const uint8_t *bytes, size_t size,
                              char out_hex[33]);

static int dm2_v1_boot_query_creature_ai_flags(
    void *context, uint16_t record_link, uint8_t creature_type,
    uint16_t *out_flags)
{
    (void)context;
    (void)record_link;
    return dm2_v1_creature_ai_spec_flags(creature_type, out_flags) == 1
               ? 0
               : -1;
}

static int dm2_v1_boot_load_mac_zip_with_image(
    DM2_V1_BootProfile *profile, const char *base,
    const uint8_t *selected_image, size_t selected_image_size) {
    static const char *names[] = {
        "Dungeon-Master-II-Skullkeep_Mac_EN.zip"
    };
    char candidates[5][512];
    size_t i;
    if (!profile || !base) return 0;
    if (dm2_v1_media_path_is_zip(base) && FSP_FileExists(base)) {
        snprintf(candidates[0], sizeof(candidates[0]), "%s", base);
        i = 1;
    } else {
        i = 0;
        for (size_t n = 0; n < sizeof(names) / sizeof(names[0]); ++n) {
            snprintf(candidates[i++], sizeof(candidates[0]), "%s/%s", base, names[n]);
            snprintf(candidates[i++], sizeof(candidates[0]), "%s/dm2/%s", base, names[n]);
        }
    }
    for (size_t c = 0; c < i; ++c) {
        DM2_V1_MacMedia media;
        if (!FSP_FileExists(candidates[c]) ||
            (selected_image
                 ? dm2_v1_mac_media_read_image(selected_image,
                                               selected_image_size, &media)
                 : dm2_v1_mac_media_read_zip(candidates[c], &media)) != 0) {
            continue;
        }
        profile->graphics_mem = media.graphics;
        profile->graphics_mem_size = media.graphics_size;
        profile->dungeon_mem = media.dungeon;
        profile->dungeon_mem_size = media.dungeon_size;
        media.graphics = NULL; media.dungeon = NULL;
        for (size_t movie_index = 0u;
             movie_index < DM2_V1_MAC_MOVIE_COUNT; ++movie_index) {
            profile->mac_movie_data[movie_index] = media.movie[movie_index];
            profile->mac_movie_data_size[movie_index] = media.movie_size[movie_index];
            profile->mac_movie_resource[movie_index] = media.movie_resource[movie_index];
            profile->mac_movie_resource_size[movie_index] =
                media.movie_resource_size[movie_index];
            profile->mac_movie_moov[movie_index] = media.movie_moov[movie_index];
            profile->mac_movie_moov_size[movie_index] = media.movie_moov_size[movie_index];
            media.movie[movie_index] = NULL;
            media.movie_resource[movie_index] = NULL;
            media.movie_moov[movie_index] = NULL;
        }
        for (size_t sound_index = 0u;
             sound_index < DM2_V1_MAC_SOUND_RESOURCE_COUNT; ++sound_index) {
            profile->mac_sound_resource_fork[sound_index] =
                media.sound_resource_fork[sound_index];
            profile->mac_sound_resource_fork_size[sound_index] =
                media.sound_resource_fork_size[sound_index];
            media.sound_resource_fork[sound_index] = NULL;
        }
        profile->mac_sound_resource_fork_present_mask =
            media.sound_resource_fork_present_mask;
        profile->mac_application_data = media.application_data;
        profile->mac_application_data_size = media.application_data_size;
        profile->mac_application_resource = media.application_resource;
        profile->mac_application_resource_size = media.application_resource_size;
        media.application_data = NULL;
        media.application_resource = NULL;
        profile->mac_movie_present_mask = media.movie_present_mask;
        profile->mac_movie_resource_present_mask = media.movie_resource_present_mask;
        profile->mac_movie_moov_present_mask = media.movie_moov_present_mask;
        for (size_t movie_index = 0u;
             movie_index < DM2_V1_MAC_MOVIE_COUNT; ++movie_index) {
            if ((profile->mac_movie_present_mask & (1u << movie_index)) == 0u ||
                (profile->mac_movie_moov_present_mask & (1u << movie_index)) == 0u ||
                dm2_v1_mac_movie_view_build(
                    profile->mac_movie_data[movie_index],
                    profile->mac_movie_data_size[movie_index],
                    profile->mac_movie_moov[movie_index],
                    profile->mac_movie_moov_size[movie_index],
                    &profile->mac_movie_view[movie_index]) != 0) {
                continue;
            }
            profile->mac_movie_view_present_mask |= 1u << movie_index;
        }
        if (media.music_map && media.music_map_size <= sizeof(profile->music_map_data)) {
            memcpy(profile->music_map_data, media.music_map, media.music_map_size);
            profile->music_map_size = media.music_map_size;
            profile->music_map_verified = media.music_map_size == sizeof(profile->music_map_data);
            snprintf(profile->music_map_path, sizeof(profile->music_map_path),
                     "%s::HFS/DMFiles/md.dat", candidates[c]);
        }
        dm2_v1_mac_media_free(&media);
        profile->graphics_size = profile->graphics_mem_size;
        profile->dungeon_size = profile->dungeon_mem_size;
        dm2_md5_bytes_hex(profile->graphics_mem, profile->graphics_mem_size,
                          profile->graphics_md5);
        dm2_md5_bytes_hex(profile->dungeon_mem, profile->dungeon_mem_size,
                          profile->dungeon_md5);
        snprintf(profile->graphics_path, sizeof(profile->graphics_path),
                 "%s::HFS/DMFiles/Graphics.dat", candidates[c]);
        snprintf(profile->dungeon_path, sizeof(profile->dungeon_path),
                 "%s::HFS/DMFiles/Dungeon.dat", candidates[c]);
        snprintf(profile->asset_root, sizeof(profile->asset_root), "%s", candidates[c]);
        return 1;
    }
    return 0;
}

static int dm2_v1_boot_load_mac_zip(DM2_V1_BootProfile *profile,
                                    const char *base)
{
    return dm2_v1_boot_load_mac_zip_with_image(profile, base, NULL, 0u);
}

static uint16_t dm2_v1_boot_read_le16(const uint8_t *data)
{
    return (uint16_t)data[0] | ((uint16_t)data[1] << 8);
}

static uint32_t dm2_v1_boot_read_le32(const uint8_t *data)
{
    return (uint32_t)data[0] | ((uint32_t)data[1] << 8) |
           ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24);
}

static const uint8_t dm2_v1_fmtowns_mouse_input_anchor[] = {
    0x70u, 0x00u, 0x3bu, 0x00u, 0x02u, 0x80u,
    0x71u, 0x00u, 0x3fu, 0x00u, 0x02u, 0x20u,
    0x72u, 0x00u, 0x40u, 0x00u, 0x02u, 0x20u
};

static const uint8_t dm2_v1_fmtowns_mouse_input_table_prefix[] = {
    0xd7u, 0x80u, 0x97u, 0x01u, 0x02u, 0x80u
};

#define DM2_V1_FMTOWNS_MOUSE_INPUT_TABLE_HASH 0x1500c4c9u

static uint32_t dm2_v1_boot_fnv1a32(const uint8_t *bytes, size_t size)
{
    uint32_t hash = 2166136261u;
    size_t i;
    if (!bytes) return 0u;
    for (i = 0u; i < size; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

static int dm2_v1_boot_fmtowns_mouse_input_anchor_present(
    const uint8_t *bytes, size_t size)
{
    size_t offset;
    if (!bytes || size < sizeof(dm2_v1_fmtowns_mouse_input_anchor)) return 0;
    for (offset = 0u;
         offset + sizeof(dm2_v1_fmtowns_mouse_input_anchor) <= size;
         ++offset) {
        if (memcmp(bytes + offset, dm2_v1_fmtowns_mouse_input_anchor,
                   sizeof(dm2_v1_fmtowns_mouse_input_anchor)) == 0)
            return 1;
    }
    return 0;
}

static uint32_t dm2_v1_boot_fmtowns_mouse_input_table_hash(
    const uint8_t *bytes, size_t size, uint8_t *out_table)
{
    size_t offset;
    if (!bytes || size < DM2_V1_FMTOWNS_MOUSE_INPUT_TABLE_BYTES) return 0u;
    for (offset = 0u;
         offset + sizeof(dm2_v1_fmtowns_mouse_input_table_prefix) <= size;
         ++offset) {
        uint32_t hash;
        if (memcmp(bytes + offset,
                   dm2_v1_fmtowns_mouse_input_table_prefix,
                   sizeof(dm2_v1_fmtowns_mouse_input_table_prefix)) != 0)
            continue;
        if (offset + DM2_V1_FMTOWNS_MOUSE_INPUT_TABLE_BYTES > size)
            continue;
        hash = dm2_v1_boot_fnv1a32(
            bytes + offset, DM2_V1_FMTOWNS_MOUSE_INPUT_TABLE_BYTES);
        if (hash == DM2_V1_FMTOWNS_MOUSE_INPUT_TABLE_HASH) {
            if (out_table) {
                memcpy(out_table, bytes + offset,
                       DM2_V1_FMTOWNS_MOUSE_INPUT_TABLE_BYTES);
            }
            return hash;
        }
    }
    return 0u;
}

static int dm2_v1_boot_parse_fmtowns_p3(
    const uint8_t *program, size_t size, DM2_V1_FmtownsP3Receipt *receipt)
{
    if (!receipt) return 0;
    memset(receipt, 0, sizeof(*receipt));
    if (!program || size < 0x80u || program[0] != 'P' ||
        program[1] != '3') return 0;

    receipt->level = dm2_v1_boot_read_le16(program + 2u);
    receipt->header_size = dm2_v1_boot_read_le16(program + 4u);
    receipt->file_size = dm2_v1_boot_read_le32(program + 6u);
    receipt->runtime_offset = dm2_v1_boot_read_le32(program + 0x0cu);
    receipt->runtime_size = dm2_v1_boot_read_le32(program + 0x10u);
    receipt->relocation_offset = dm2_v1_boot_read_le32(program + 0x14u);
    receipt->relocation_size = dm2_v1_boot_read_le32(program + 0x18u);
    receipt->load_image_offset = dm2_v1_boot_read_le32(program + 0x26u);
    receipt->load_image_size = dm2_v1_boot_read_le32(program + 0x2au);
    receipt->symbol_table_offset = dm2_v1_boot_read_le32(program + 0x2eu);
    receipt->symbol_table_size = dm2_v1_boot_read_le32(program + 0x32u);
    receipt->initial_eip = dm2_v1_boot_read_le32(program + 0x68u);
    receipt->memory_requirements = dm2_v1_boot_read_le32(program + 0x74u);

    /* The bounded fields match the Phar Lap P3 layout used by the native
     * FM Towns program loader.  This is the same size/offset discipline as
     * DM1's HMA-240 P3 reader, applied only to the selected HME-242 member.
     * A header receipt does not claim native SKULL execution or menu parity. */
    if (receipt->level != 1u || receipt->header_size < 0x80u ||
        receipt->header_size > size || receipt->file_size != size ||
        receipt->runtime_offset < receipt->header_size ||
        receipt->runtime_offset > size ||
        receipt->runtime_size > size - receipt->runtime_offset ||
        receipt->load_image_offset < receipt->header_size ||
        receipt->load_image_offset > size ||
        receipt->load_image_size > size - receipt->load_image_offset ||
        receipt->load_image_offset + receipt->load_image_size >
            receipt->file_size ||
        receipt->relocation_offset > size ||
        receipt->relocation_size > size - receipt->relocation_offset ||
        (receipt->relocation_size != 0u &&
         receipt->relocation_offset < receipt->header_size) ||
        (receipt->symbol_table_offset != 0u &&
         (receipt->symbol_table_offset < receipt->header_size ||
          receipt->symbol_table_offset > size ||
          receipt->symbol_table_size > size - receipt->symbol_table_offset)) ||
        receipt->memory_requirements < receipt->load_image_size ||
        receipt->initial_eip >= receipt->memory_requirements) {
        memset(receipt, 0, sizeof(*receipt));
        return 0;
    }
    receipt->valid = 1;
    return 1;
}

static const uint8_t *dm2_v1_boot_fmtowns_english_dialogue_text(
    void *userdata, int category, int index, int field, size_t *out_size)
{
    const DM2_V1_BootProfile *profile = (const DM2_V1_BootProfile *)userdata;

    if (out_size) *out_size = 0u;
    if (!profile || profile->platform != DM2_PLATFORM_FMTOWNS_JA ||
        !dm2_v1_runtime_i18n_ready()) {
        return NULL;
    }
    return dm2_v1_runtime_query_gdat_text_override(
        NULL, category, index, field, out_size);
}

/* The Towns CD remains the source owner, but an English session must not
 * start unless its explicitly selected PC corpus covers every source text
 * key. Checking one visible SAVE/CANCEL pair is not enough: a later native
 * GUI owner could otherwise fall back to Japanese or a host-made string.
 * This is the same keyed GDAT boundary that c_gfx_str.cpp::DM2_QUERY_GDAT_TEXT
 * consumes, evaluated while both authenticated containers are still RAM-only.
 */
static int dm2_v1_boot_fmtowns_english_text_overlay_complete(
    const DM2_V1_BootProfile *profile)
{
    const DM2_V1_AssetLoader *native_loader;
    DM2_V1_GdatEntryIterator iterator;
    DM2_V1_GdatEntryQueryReceipt entry;
    unsigned int native_text_count = 0u;

    if (!profile || profile->platform != DM2_PLATFORM_FMTOWNS_JA ||
        !dm2_v1_runtime_i18n_ready()) {
        return 0;
    }
    native_loader = dm2_v1_boot_asset_loader(profile);
    if (!native_loader) {
        return 0;
    }
    memset(&iterator, 0, sizeof(iterator));
    iterator.category_first = 0;
    iterator.category_last = DM2_GDAT_CATEGORY_LIMIT;
    iterator.index_filter = -1;
    iterator.type_filter = DM2_GDAT_ENTRY_TYPE_TEXT;
    iterator.field_filter = -1;
    while (dm2_v1_query_next_gdat_entry(native_loader, &iterator, &entry)) {
        const uint8_t *english_text;
        size_t english_text_size = 0u;

        if (!entry.present || entry.raw_length == 0u) {
            continue;
        }
        ++native_text_count;
        english_text = dm2_v1_runtime_i18n_text(entry.category, entry.index,
                                                 entry.field,
                                                 &english_text_size);
        if (!english_text || english_text_size == 0u) {
            return 0;
        }
    }
    return native_text_count != 0u;
}
#include <sys/stat.h>

#define DM2_GDAT_MAP_GRAPHICSSET_BOOT_WALL 0x01
#define DM2_GDAT_WALL_FIELD_CACHE_LIMIT 0x40
#define DM2_GDAT_DOOR_FRAME_FIELD_CACHE_LIMIT 0x20
#define DM2_GDAT_DOOR_PANEL_FIELD_CACHE_LIMIT 0x04
#define DM2_GDAT_DOOR_BUTTON_FIELD_CACHE_LIMIT 0x08
#define DM2_GDAT_DOOR_OVERLAY_CACHE_LIMIT 8
#define DM2_GDAT_WALL_BUTTON_CACHE_LIMIT 8
#define DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT 16
#define DM2_GDAT_HUD_PORTRAIT_CACHE_LIMIT 8
#define DM2_GDAT_OBJECT_ICON_FIELD_LIMIT 0x10
#define DM2_GDAT_TITLE_MENU_SCREEN_FIELD 4
#define DM2_GDAT_SCENE_MATERIAL_CACHE_LIMIT 16

/* ── Embedded MD5 (same implementation as asset_find_by_hash.c) ──────── */

typedef struct {
    unsigned int state[4];
    unsigned int count[2];
    unsigned char buffer[64];
} DM2_Md5Ctx;

static void dm2_md5_init(DM2_Md5Ctx *ctx);
static void dm2_md5_update(DM2_Md5Ctx *ctx, const unsigned char *input, unsigned int len);
static void dm2_md5_final(DM2_Md5Ctx *ctx, char outHex[33]);
static int path_md5_hex(const char *path, char out_hex[33]);

typedef struct {
    uint8_t *bytes;
    size_t size;
    DM2_V1_AssetLoader loader;
    uint8_t *scene_material_pixels[DM2_GDAT_SCENE_MATERIAL_CACHE_LIMIT][2];
    int scene_material_w[DM2_GDAT_SCENE_MATERIAL_CACHE_LIMIT][2];
    int scene_material_h[DM2_GDAT_SCENE_MATERIAL_CACHE_LIMIT][2];
    uint8_t *wall_pixels[DM2_GDAT_WALL_FIELD_CACHE_LIMIT];
    int wall_w[DM2_GDAT_WALL_FIELD_CACHE_LIMIT];
    int wall_h[DM2_GDAT_WALL_FIELD_CACHE_LIMIT];
    int wall_keys[DM2_GDAT_WALL_FIELD_CACHE_LIMIT];
    uint8_t *door_frame_pixels[DM2_GDAT_DOOR_FRAME_FIELD_CACHE_LIMIT];
    int door_frame_w[DM2_GDAT_DOOR_FRAME_FIELD_CACHE_LIMIT];
    int door_frame_h[DM2_GDAT_DOOR_FRAME_FIELD_CACHE_LIMIT];
    uint8_t *door_panel_pixels[DM2_GDAT_DOOR_PANEL_FIELD_CACHE_LIMIT];
    int door_panel_w[DM2_GDAT_DOOR_PANEL_FIELD_CACHE_LIMIT];
    int door_panel_h[DM2_GDAT_DOOR_PANEL_FIELD_CACHE_LIMIT];
    int door_panel_keys[DM2_GDAT_DOOR_PANEL_FIELD_CACHE_LIMIT];
    uint8_t *door_button_pixels[DM2_GDAT_DOOR_BUTTON_FIELD_CACHE_LIMIT];
    int door_button_w[DM2_GDAT_DOOR_BUTTON_FIELD_CACHE_LIMIT];
    int door_button_h[DM2_GDAT_DOOR_BUTTON_FIELD_CACHE_LIMIT];
    int door_overlay_keys[DM2_GDAT_DOOR_OVERLAY_CACHE_LIMIT];
    uint8_t *door_overlay_pixels[DM2_GDAT_DOOR_OVERLAY_CACHE_LIMIT];
    int door_overlay_w[DM2_GDAT_DOOR_OVERLAY_CACHE_LIMIT];
    int door_overlay_h[DM2_GDAT_DOOR_OVERLAY_CACHE_LIMIT];
    int wall_button_keys[DM2_GDAT_WALL_BUTTON_CACHE_LIMIT];
    uint8_t *wall_button_pixels[DM2_GDAT_WALL_BUTTON_CACHE_LIMIT];
    int wall_button_w[DM2_GDAT_WALL_BUTTON_CACHE_LIMIT];
    int wall_button_h[DM2_GDAT_WALL_BUTTON_CACHE_LIMIT];
    int creature_keys[DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT];
    uint8_t *creature_pixels[DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT];
    int creature_w[DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT];
    int creature_h[DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT];
    int item_keys[DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT];
    uint8_t *item_pixels[DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT];
    int item_w[DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT];
    int item_h[DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT];
    int projectile_keys[DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT];
    uint8_t *projectile_pixels[DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT];
    int projectile_w[DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT];
    int projectile_h[DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT];
    uint8_t *teleporter_pixels;
    int teleporter_w;
    int teleporter_h;
    uint8_t *floor_gfx_map_chip_pixels[0x100];
    int floor_gfx_map_chip_w[0x100];
    int floor_gfx_map_chip_h[0x100];
    uint8_t *wall_gfx_map_chip_pixels[0x100];
    int wall_gfx_map_chip_w[0x100];
    int wall_gfx_map_chip_h[0x100];
    uint8_t *door_map_chip_pixels[0x100];
    int door_map_chip_w[0x100];
    int door_map_chip_h[0x100];
    /* skproject c_bkgrnd.cpp ENVIRONMENT_DRAW_DISTANT_ELEMENT resolves
     * GRAPHICSSET-specific ENVIRONMENT image fields (0x64..0x6c) through
     * QUERY_TEMP_PICST. Cache the decoded pixels keyed by the packed gdat
     * index so real weather overlays can be fetched per frame. */
    int weather_environment_keys[DM2_V1_WEATHER_COMMAND_COUNT];
    uint8_t *weather_environment_pixels[DM2_V1_WEATHER_COMMAND_COUNT];
    int weather_environment_w[DM2_V1_WEATHER_COMMAND_COUNT];
    int weather_environment_h[DM2_V1_WEATHER_COMMAND_COUNT];
    uint8_t *hud_portrait_pixels[DM2_GDAT_HUD_PORTRAIT_CACHE_LIMIT];
    int hud_portrait_w[DM2_GDAT_HUD_PORTRAIT_CACHE_LIMIT];
    int hud_portrait_h[DM2_GDAT_HUD_PORTRAIT_CACHE_LIMIT];
    uint8_t *hud_core_pixels[DM2_V1_VIEWPORT_GFX_HUD_CORE_FIELD_MASK + 1];
    int hud_core_w[DM2_V1_VIEWPORT_GFX_HUD_CORE_FIELD_MASK + 1];
    int hud_core_h[DM2_V1_VIEWPORT_GFX_HUD_CORE_FIELD_MASK + 1];
    /* DRAW_HAND_ACTION_ICONS uses a different INTERFACE_GENERAL subcategory
     * than static HUD chrome. Keep its four source images in a separate
     * cache so entry 2..5 can never alias a logical chrome field. */
    uint8_t *hud_hand_action_pixels[4];
    int hud_hand_action_w[4];
    int hud_hand_action_h[4];
    uint8_t *dialogue_box_pixels;
    int dialogue_box_w;
    int dialogue_box_h;
    uint8_t *startup_title_pixels;
    int startup_title_w;
    int startup_title_h;
    int ccm_program_count;
    int ccm_program_field;
    /* READ_GRAPHICS_STRUCTURE is part of boot admission, not a test-only
     * parser. Keep its source-owned setup with this mounted GDAT owner. */
    DM2_V1_GraphicsStructureReceipt graphics_structure;
    DM2_V1_G1ChampionMirrorReceipt champion_mirrors;
    DM2_V1_GdatDyn4MaterializedSelection champion_dyn4;
    uint32_t champion_dynamic_load_id;
    int champion_dyn4_verified;
} DM2_V1_BootGraphicsDat;

int dm2_v1_boot_dialogue_box_draw_plan(
    const DM2_V1_BootProfile *profile,
    DM2_V1_DialogueBoxDrawPlan *out)
{
    const DM2_V1_BootGraphicsDat *gfx;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!profile || !profile->graphics_dat) return 0;
    gfx = (const DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    return dm2_v1_dialogue_box_draw_plan(&gfx->loader, out);
}

int dm2_v1_boot_leader_hand_image_field(
    const DM2_V1_BootProfile *profile,
    int gdat_category,
    int gdat_index,
    uint32_t object_index,
    uint32_t game_tick,
    int party_direction,
    uint8_t *out_image_field)
{
    const DM2_V1_BootGraphicsDat *gfx;
    DM2_V1_GdatImageMetadata metadata;
    uint8_t palette16[16];
    uint32_t palette_hash = 0u;
    uint16_t selector = 0u;
    uint8_t image_field = 0u;

    if (out_image_field) *out_image_field = 0u;
    if (!profile || !profile->graphics_dat || !out_image_field ||
        gdat_category < DM2_GDAT_CATEGORY_WEAPONS ||
        gdat_category > DM2_GDAT_CATEGORY_MISCELLANEOUS ||
        gdat_index < 0 || gdat_index > 0xff) {
        return 0;
    }
    gfx = (const DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    /* _2405_014a starts at image 0x18; an absent dtWordValue(6) leaves that
     * source default intact. */
    (void)dm2_v1_asset_load_word_value(&gfx->loader, gdat_category,
                                       gdat_index, 6, &selector);
    if (!dm2_v1_viewport_select_carried_item_image_field(
            selector, object_index, game_tick, party_direction,
            &image_field) ||
        !dm2_v1_asset_load_image_metadata(&gfx->loader, gdat_category,
                                          gdat_index, image_field,
                                          &metadata) ||
        metadata.bits_per_pixel != 4u ||
        !dm2_v1_asset_load_image_local_palette(&gfx->loader, gdat_category,
                                               gdat_index, image_field,
                                               palette16, &palette_hash) ||
        palette_hash == 0u) {
        return 0;
    }
    *out_image_field = image_field;
    return 1;
}

static int dm2_v1_boot_runtime_raw_gdat_hud_probe(
    DM2_V1_BootProfile *profile,
    int *out_portrait_count,
    uint32_t *out_portrait_hash,
    uint32_t *out_portrait_byte_count,
    uint32_t *out_core_hash,
    uint32_t *out_core_byte_count,
    int *out_interface_count);
static int dm2_v1_boot_startup_raw_gdat_hash(
    DM2_V1_BootProfile *profile,
    int category,
    int index,
    int field,
    uint32_t seed,
    uint32_t *out_hash,
    uint32_t *out_count);
static int dm2_v1_boot_runtime_decoded_gdat_hash_add(
    DM2_V1_BootProfile *profile,
    int category,
    int index,
    int field,
    uint32_t *io_hash,
    uint32_t *io_pixel_count);
static int dm2_v1_boot_runtime_decoded_gdat_hud_probe(
    DM2_V1_BootProfile *profile,
    int *out_portrait_count,
    uint32_t *out_portrait_hash,
    uint32_t *out_portrait_pixel_count,
    uint32_t *out_core_hash,
    uint32_t *out_core_pixel_count,
    int *out_interface_count);

static int dm2_v1_boot_runtime_interface_palette_receipt(
    DM2_V1_BootProfile *profile,
    uint32_t *out_hash,
    uint32_t *out_irgb_byte_count,
    uint32_t *out_pal16_byte_count,
    uint32_t *out_irgb_color_count,
    uint32_t *out_pal16_color_count);
static int dm2_v1_boot_runtime_graphicsset_word_values_receipt(
    DM2_V1_BootProfile *profile,
    int graphicsset_index,
    uint32_t *out_hash,
    uint32_t *out_present_mask,
    uint32_t *out_query_count,
    uint32_t *out_scene_flags,
    uint32_t *out_scene_colorkey,
    uint32_t *out_ambient_light,
    uint32_t *out_highest_light_level,
    uint32_t *out_void_random_fall,
    uint32_t *out_animated_floor,
    uint32_t *out_scene_rain,
    uint32_t *out_misty_map,
    uint32_t *out_thunder_position,
    uint32_t *out_ambient_darkness);
static int dm2_v1_boot_runtime_wall_gfx_image_offsets_receipt(
    DM2_V1_BootProfile *profile,
    uint32_t *out_hash,
    uint32_t *out_query_count,
    uint32_t *out_nonzero_count,
    uint32_t *out_present_mask);
static int dm2_v1_boot_startup_menu_raw_screen_receipt(
    DM2_V1_BootProfile *profile,
    uint32_t *out_hash,
    uint32_t *out_byte_count);
static int dm2_v1_boot_runtime_interface_rect14_placement_receipt(
    DM2_V1_BootProfile *profile,
    uint32_t *out_hash,
    uint32_t *out_placement_count,
    uint32_t *out_rotated_cell_mask,
    uint32_t *out_max_stretched_size);

/* ── MD5 implementation (same as asset_find_by_hash.c) ─────────────── */

#define DM2_F(x,y,z) (((x)&(y))|((~(x))&(z)))
#define DM2_G(x,y,z) (((x)&(z))|((y)&(~(z))))
#define DM2_H(x,y,z) ((x)^(y)^(z))
#define DM2_I(x,y,z) ((y)^((x)|(~(z))))
#define DM2_ROT(x,n) (((x)<<(n))|((x)>>(32-(n))))

static const unsigned char dm2_md5_padding[64] = {0x80};

static void dm2_md5_init(DM2_Md5Ctx *ctx) {
    ctx->state[0] = 0x67452301;
    ctx->state[1] = 0xefcdab89;
    ctx->state[2] = 0x98badcfe;
    ctx->state[3] = 0x10325476;
    ctx->count[0] = ctx->count[1] = 0;
}

static void dm2_md5_body(DM2_Md5Ctx *ctx, const unsigned char *data) {
    unsigned int a = ctx->state[0], b = ctx->state[1];
    unsigned int c = ctx->state[2], d = ctx->state[3];
    unsigned int X[16];
    int i;

    for (i = 0; i < 16; i++) {
        X[i] = (unsigned int)data[i*4] |
               ((unsigned int)data[i*4+1] << 8) |
               ((unsigned int)data[i*4+2] << 16) |
               ((unsigned int)data[i*4+3] << 24);
    }
    /* The pre-existing body had two bugs: (1) the trailing `+ a` on each
     * line was adding the wrong variable (it should be `+ b`, `+ c`, `+ d`,
     * `+ a` respectively for each step, not always the variable being
     * updated), and (2) the F/G/H/I argument order was wrong on 3 of 4
     * lines per cycle (it should always be the OTHER three variables in
     * cyclic order, not always starting with the same variable). Together
     * these produced wrong hashes for any input. The new body uses the
     * STEP macro form from asset_find_by_hash.c which is verified to match
     * the RFC 1321 reference test vectors. Round 1 (F function) */
    #define DM2_STEP(f,a,b,c,d,x,s,ac) { \
        (a) += f((b),(c),(d)) + (x) + (unsigned int)(ac); \
        (a) = DM2_ROT((a),(s)); (a) += (b); }
    DM2_STEP(DM2_F,a,b,c,d,X[ 0], 7,0xd76aa478) DM2_STEP(DM2_F,d,a,b,c,X[ 1],12,0xe8c7b756)
    DM2_STEP(DM2_F,c,d,a,b,X[ 2],17,0x242070db) DM2_STEP(DM2_F,b,c,d,a,X[ 3],22,0xc1bdceee)
    DM2_STEP(DM2_F,a,b,c,d,X[ 4], 7,0xf57c0faf) DM2_STEP(DM2_F,d,a,b,c,X[ 5],12,0x4787c62a)
    DM2_STEP(DM2_F,c,d,a,b,X[ 6],17,0xa8304613) DM2_STEP(DM2_F,b,c,d,a,X[ 7],22,0xfd469501)
    DM2_STEP(DM2_F,a,b,c,d,X[ 8], 7,0x698098d8) DM2_STEP(DM2_F,d,a,b,c,X[ 9],12,0x8b44f7af)
    DM2_STEP(DM2_F,c,d,a,b,X[10],17,0xffff5bb1) DM2_STEP(DM2_F,b,c,d,a,X[11],22,0x895cd7be)
    DM2_STEP(DM2_F,a,b,c,d,X[12], 7,0x6b901122) DM2_STEP(DM2_F,d,a,b,c,X[13],12,0xfd987193)
    DM2_STEP(DM2_F,c,d,a,b,X[14],17,0xa679438e) DM2_STEP(DM2_F,b,c,d,a,X[15],22,0x49b40821)
    /* Round 2 (G function) */
    DM2_STEP(DM2_G,a,b,c,d,X[ 1], 5,0xf61e2562) DM2_STEP(DM2_G,d,a,b,c,X[ 6], 9,0xc040b340)
    DM2_STEP(DM2_G,c,d,a,b,X[11],14,0x265e5a51) DM2_STEP(DM2_G,b,c,d,a,X[ 0],20,0xe9b6c7aa)
    DM2_STEP(DM2_G,a,b,c,d,X[ 5], 5,0xd62f105d) DM2_STEP(DM2_G,d,a,b,c,X[10], 9,0x02441453)
    DM2_STEP(DM2_G,c,d,a,b,X[15],14,0xd8a1e681) DM2_STEP(DM2_G,b,c,d,a,X[ 4],20,0xe7d3fbc8)
    DM2_STEP(DM2_G,a,b,c,d,X[ 9], 5,0x21e1cde6) DM2_STEP(DM2_G,d,a,b,c,X[14], 9,0xc33707d6)
    DM2_STEP(DM2_G,c,d,a,b,X[ 3],14,0xf4d50d87) DM2_STEP(DM2_G,b,c,d,a,X[ 8],20,0x455a14ed)
    DM2_STEP(DM2_G,a,b,c,d,X[13], 5,0xa9e3e905) DM2_STEP(DM2_G,d,a,b,c,X[ 2], 9,0xfcefa3f8)
    DM2_STEP(DM2_G,c,d,a,b,X[ 7],14,0x676f02d9) DM2_STEP(DM2_G,b,c,d,a,X[12],20,0x8d2a4c8a)
    /* Round 3 (H function) */
    DM2_STEP(DM2_H,a,b,c,d,X[ 5], 4,0xfffa3942) DM2_STEP(DM2_H,d,a,b,c,X[ 8],11,0x8771f681)
    DM2_STEP(DM2_H,c,d,a,b,X[11],16,0x6d9d6122) DM2_STEP(DM2_H,b,c,d,a,X[14],23,0xfde5380c)
    DM2_STEP(DM2_H,a,b,c,d,X[ 1], 4,0xa4beea44) DM2_STEP(DM2_H,d,a,b,c,X[ 4],11,0x4bdecfa9)
    DM2_STEP(DM2_H,c,d,a,b,X[ 7],16,0xf6bb4b60) DM2_STEP(DM2_H,b,c,d,a,X[10],23,0xbebfbc70)
    DM2_STEP(DM2_H,a,b,c,d,X[13], 4,0x289b7ec6) DM2_STEP(DM2_H,d,a,b,c,X[ 0],11,0xeaa127fa)
    DM2_STEP(DM2_H,c,d,a,b,X[ 3],16,0xd4ef3085) DM2_STEP(DM2_H,b,c,d,a,X[ 6],23,0x04881d05)
    DM2_STEP(DM2_H,a,b,c,d,X[ 9], 4,0xd9d4d039) DM2_STEP(DM2_H,d,a,b,c,X[12],11,0xe6db99e5)
    DM2_STEP(DM2_H,c,d,a,b,X[15],16,0x1fa27cf8) DM2_STEP(DM2_H,b,c,d,a,X[ 2],23,0xc4ac5665)
    /* Round 4 (I function) */
    DM2_STEP(DM2_I,a,b,c,d,X[ 0], 6,0xf4292244) DM2_STEP(DM2_I,d,a,b,c,X[ 7],10,0x432aff97)
    DM2_STEP(DM2_I,c,d,a,b,X[14],15,0xab9423a7) DM2_STEP(DM2_I,b,c,d,a,X[ 5],21,0xfc93a039)
    DM2_STEP(DM2_I,a,b,c,d,X[12], 6,0x655b59c3) DM2_STEP(DM2_I,d,a,b,c,X[ 3],10,0x8f0ccc92)
    DM2_STEP(DM2_I,c,d,a,b,X[10],15,0xffeff47d) DM2_STEP(DM2_I,b,c,d,a,X[ 1],21,0x85845dd1)
    DM2_STEP(DM2_I,a,b,c,d,X[ 8], 6,0x6fa87e4f) DM2_STEP(DM2_I,d,a,b,c,X[15],10,0xfe2ce6e0)
    DM2_STEP(DM2_I,c,d,a,b,X[ 6],15,0xa3014314) DM2_STEP(DM2_I,b,c,d,a,X[13],21,0x4e0811a1)
    DM2_STEP(DM2_I,a,b,c,d,X[ 4], 6,0xf7537e82) DM2_STEP(DM2_I,d,a,b,c,X[11],10,0xbd3af235)
    DM2_STEP(DM2_I,c,d,a,b,X[ 2],15,0x2ad7d2bb) DM2_STEP(DM2_I,b,c,d,a,X[ 9],21,0xeb86d391)
    #undef DM2_STEP
    ctx->state[0] += a; ctx->state[1] += b;
    ctx->state[2] += c; ctx->state[3] += d;
}

static void dm2_md5_update(DM2_Md5Ctx *ctx, const unsigned char *input, unsigned int len) {
    unsigned int idx = (ctx->count[0] >> 3) & 0x3F;
    unsigned int partLen = 64 - idx;
    ctx->count[0] += len << 3;
    if (ctx->count[0] < (len << 3)) ctx->count[1]++;
    ctx->count[1] += len >> 29;
    if (len >= partLen) {
        memcpy(ctx->buffer + idx, input, partLen);
        dm2_md5_body(ctx, ctx->buffer);
        for (unsigned int i = partLen; i + 63 < len; i += 64)
            dm2_md5_body(ctx, input + i);
        /* Tail copy: the pre-existing code did memcpy(ctx->buffer + 0,
         * input + 0, len - 0) which (a) re-hashed the head bytes AND
         * (b) overflowed ctx->buffer (64 bytes) whenever len > 64 —
         * i.e. always for DM2's GRAPHICS.DAT (~8.6 MB). That triggered
         * __stack_chk_fail (SIGABRT) on any DM2 launch. Tail must
         * skip past the partLen head + the 64-byte chunks walked by
         * the for-loop. Source: md5 RFC 1321 reference update. */
        idx = 0;
        unsigned int consumed = partLen + ((len - partLen) & ~0x3Fu);
        memcpy(ctx->buffer + idx, input + consumed, len - consumed);
    } else {
        /* len < partLen: head-fill only, no tail beyond idx. */
        memcpy(ctx->buffer + idx, input, len);
    }
}

static void dm2_md5_final(DM2_Md5Ctx *ctx, char outHex[33]) {
    unsigned int bits[2];
    bits[0] = ctx->count[0]; bits[1] = ctx->count[1];
    unsigned int idx = (ctx->count[0] >> 3) & 0x3F;
    unsigned int padLen = (idx < 56) ? (56 - idx) : (120 - idx);
    dm2_md5_update(ctx, dm2_md5_padding, padLen);
    dm2_md5_update(ctx, (const unsigned char *)bits, 8);
    int i;
    for (i = 0; i < 16; i++) {
        unsigned int v = ctx->state[i >> 2] >> ((i & 3) << 3);
        sprintf(outHex + i*2, "%02x", v & 0xff);
    }
    outHex[32] = '\0';
}

static void dm2_md5_bytes_hex(const uint8_t *bytes,
                              size_t size,
                              char out_hex[33]) {
    DM2_Md5Ctx ctx;
    dm2_md5_init(&ctx);
    if (bytes && size > 0u) {
        while (size > 0u) {
            unsigned int chunk = size > 0x40000000u
                ? 0x40000000u
                : (unsigned int)size;
            dm2_md5_update(&ctx, bytes, chunk);
            bytes += chunk;
            size -= chunk;
        }
    }
    dm2_md5_final(&ctx, out_hex);
}

static int dm2_v1_boot_recheck_asset_md5(const uint8_t *memory,
                                         size_t memory_size,
                                         const char *path,
                                         char out_md5[33])
{
    if (memory) {
        if (memory_size == 0u) return 0;
        dm2_md5_bytes_hex(memory, memory_size, out_md5);
        return 1;
    }
    return path_md5_hex(path, out_md5);
}

static int dm2_v1_boot_read_asset_bytes(const char *path,
                                        long max_size,
                                        uint8_t **out_bytes,
                                        size_t *out_size) {
    FILE *f;
    long fsize;
    uint8_t *bytes;
    size_t got;

    if (out_bytes) *out_bytes = NULL;
    if (out_size) *out_size = 0u;
    if (!path || path[0] == '\0' || !out_bytes || !out_size ||
        max_size <= 0) {
        return 0;
    }
    /* A scanner can select an authenticated archive member.  Load that one
     * member into the runtime-owned RAM buffer; never unpack game data to
     * disk just to satisfy a seekable FILE* path. */
    if (strstr(path, "::") != NULL) {
        if (!asset_read_path_alloc(path, &bytes, out_size) || !bytes ||
            *out_size == 0u || *out_size > (size_t)max_size) {
            free(bytes);
            *out_size = 0u;
            return 0;
        }
        *out_bytes = bytes;
        return 1;
    }
    f = fopen(path, "rb");
    if (!f) {
        return 0;
    }
    if (fseek(f, 0, SEEK_END) != 0 ||
        (fsize = ftell(f)) <= 0 || fsize > max_size ||
        fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return 0;
    }
    bytes = (uint8_t *)malloc((size_t)fsize);
    if (!bytes) {
        fclose(f);
        return 0;
    }
    got = fread(bytes, 1, (size_t)fsize, f);
    fclose(f);
    if (got != (size_t)fsize) {
        free(bytes);
        return 0;
    }
    *out_bytes = bytes;
    *out_size = got;
    return 1;
}

static void dm2_v1_boot_graphics_free(DM2_V1_BootGraphicsDat *gfx) {
    if (!gfx) return;
    for (int i = 0; i < DM2_GDAT_SCENE_MATERIAL_CACHE_LIMIT; ++i) {
        for (int field = 0; field < 2; ++field) {
            dm2_v1_asset_free_pixels(gfx->scene_material_pixels[i][field]);
        }
    }
    for (int i = 0; i < DM2_GDAT_WALL_FIELD_CACHE_LIMIT; ++i) {
        dm2_v1_asset_free_pixels(gfx->wall_pixels[i]);
    }
    for (int i = 0; i < DM2_GDAT_DOOR_FRAME_FIELD_CACHE_LIMIT; ++i) {
        dm2_v1_asset_free_pixels(gfx->door_frame_pixels[i]);
    }
    for (int i = 0; i < DM2_GDAT_DOOR_PANEL_FIELD_CACHE_LIMIT; ++i) {
        dm2_v1_asset_free_pixels(gfx->door_panel_pixels[i]);
    }
    for (int i = 0; i < DM2_GDAT_DOOR_BUTTON_FIELD_CACHE_LIMIT; ++i) {
        dm2_v1_asset_free_pixels(gfx->door_button_pixels[i]);
    }
    for (int i = 0; i < DM2_GDAT_DOOR_OVERLAY_CACHE_LIMIT; ++i) {
        dm2_v1_asset_free_pixels(gfx->door_overlay_pixels[i]);
    }
    for (int i = 0; i < DM2_GDAT_WALL_BUTTON_CACHE_LIMIT; ++i) {
        dm2_v1_asset_free_pixels(gfx->wall_button_pixels[i]);
    }
    for (int i = 0; i < DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT; ++i) {
        dm2_v1_asset_free_pixels(gfx->creature_pixels[i]);
        dm2_v1_asset_free_pixels(gfx->item_pixels[i]);
        dm2_v1_asset_free_pixels(gfx->projectile_pixels[i]);
    }
    dm2_v1_asset_free_pixels(gfx->teleporter_pixels);
    for (int i = 0; i < 0x100; ++i) {
        dm2_v1_asset_free_pixels(gfx->floor_gfx_map_chip_pixels[i]);
        dm2_v1_asset_free_pixels(gfx->wall_gfx_map_chip_pixels[i]);
        dm2_v1_asset_free_pixels(gfx->door_map_chip_pixels[i]);
    }
    for (int i = 0; i < (int)DM2_V1_WEATHER_COMMAND_COUNT; ++i) {
        dm2_v1_asset_free_pixels(gfx->weather_environment_pixels[i]);
    }
    for (int i = 0; i < DM2_GDAT_HUD_PORTRAIT_CACHE_LIMIT; ++i) {
        dm2_v1_asset_free_pixels(gfx->hud_portrait_pixels[i]);
    }
    for (int i = 0; i <= DM2_V1_VIEWPORT_GFX_HUD_CORE_FIELD_MASK; ++i) {
        dm2_v1_asset_free_pixels(gfx->hud_core_pixels[i]);
    }
    for (int i = 0; i < 4; ++i) {
        dm2_v1_asset_free_pixels(gfx->hud_hand_action_pixels[i]);
    }
    dm2_v1_asset_free_pixels(gfx->dialogue_box_pixels);
    dm2_v1_asset_free_pixels(gfx->startup_title_pixels);
    dm2_v1_gdat_dyn4_materialized_selection_free(&gfx->champion_dyn4);
    dm2_v1_asset_loader_free(&gfx->loader);
    dm2_v1_creature_reset_ai_table();
    dm2_v1_creature_reset_ccm_programs();
    free(gfx->bytes);
    memset(gfx, 0, sizeof(*gfx));
    free(gfx);
}

static int dm2_v1_boot_collect_champion_mirrors(
    DM2_V1_BootGraphicsDat *gfx, const DM2_V1_DungeonData *dungeon)
{
    DM2_V1_G1ChampionMirrorReceipt mirrors;

    if (!gfx || !dungeon) return 0;
    if (gfx->champion_mirrors.committed) return 1;
    memset(&mirrors, 0, sizeof(mirrors));
    if (!dm2_v1_dungeon_collect_g1_champion_mirrors(dungeon, &mirrors) ||
        !mirrors.committed || mirrors.mirror_count <= 0) {
        return 0;
    }

    /* SKProject c_loadlevel.cpp:604-611 emits one distinct 0x16xxffff
     * selector for each subtype-0x7e map marker.  Its later 0x16ffffff
     * marker is conditional (lines 374-383), after party/local-level state
     * has participated in the queue.  Never substitute that wildcard for a
     * mirror key or materialise any individual selector at boot: doing so
     * would bypass the original queue owner and fabricate champion data.
     *
     * The retail PC executable is a DOS4GW LE image without symbols, so it
     * cannot supply a trustworthy function boundary by itself. The recovered
     * SKProject control flow remains the line-addressable reference here. */
    gfx->champion_mirrors = mirrors;
    return 1;
}

int dm2_v1_boot_champion_mirror_receipt(
    const DM2_V1_BootProfile *profile,
    DM2_V1_G1ChampionMirrorReceipt *out_receipt)
{
    const DM2_V1_BootGraphicsDat *gfx;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !profile->graphics_dat ||
        !(gfx = (const DM2_V1_BootGraphicsDat *)profile->graphics_dat) ||
        !gfx->champion_mirrors.committed ||
        gfx->champion_mirrors.mirror_count <= 0) {
        return 0;
    }
    *out_receipt = gfx->champion_mirrors;
    return 1;
}

typedef struct {
    int selection_direction;
    int item_count;
    const DM2_V1_DungeonData *dungeon;
    uint16_t object_ids[30];
    uint16_t next_object_ids[30];
    uint8_t types[30];
    uint16_t indices[30];
} DM2_V1_BootChampionTileItems;

static int dm2_v1_boot_collect_champion_tile_item(
    void *user, uint16_t thing, int type, int index, const uint8_t *record,
    int record_size, int level, int x, int y)
{
    DM2_V1_BootChampionTileItems *items =
        (DM2_V1_BootChampionTileItems *)user;
    int record_direction;

    if (!items || !record || record_size < 2 || type < 0 || index < 0 ||
        level < 0 || x < 0 || y < 0) {
        return -1;
    }
    record_direction = ((unsigned int)thing >> 14) & 3;
    /* SKProject c_hero.cpp::DM2_SELECT_CHAMPION:1148-1155 tests the DB
     * type and record orientation before DM2_ADD_ITEM_TO_PLAYER. Retain the
     * original ObjectID in source chain order. No item is decoded, moved or
     * equipped by this receipt. */
    if (type > 3 && record_direction == items->selection_direction) {
        int next;
        if (items->item_count >= (int)(sizeof(items->object_ids) /
                                       sizeof(items->object_ids[0]))) {
            return -1;
        }
        if (!items->dungeon ||
            (next = dm2_v1_dungeon_get_next_thing(items->dungeon, thing)) < 0) {
            return -1;
        }
        items->object_ids[items->item_count++] = thing;
        items->next_object_ids[items->item_count - 1] = (uint16_t)next;
        items->types[items->item_count - 1] = (uint8_t)type;
        items->indices[items->item_count - 1] = (uint16_t)index;
    }
    return 0;
}

int dm2_v1_boot_champion_selection_candidate(
    const DM2_V1_BootProfile *profile,
    int map, int x, int y, int direction,
    DM2_V1_BootChampionSelectionCandidate *out_candidate)
{
    DM2_V1_G1ChampionMirrorReceipt mirrors;
    const DM2_V1_AssetLoader *loader;
    const DM2_V1_DungeonData *dungeon;
    int mirror_matches = 0;
    int i;

    if (!out_candidate) return 0;
    memset(out_candidate, 0, sizeof(*out_candidate));
    if (!profile || !profile->assets_verified || direction < 0 ||
        direction > 3 || !profile->dungeon_data ||
        !dm2_v1_boot_champion_mirror_receipt(profile, &mirrors) ||
        !mirrors.committed || !mirrors.incomplete_world ||
        mirrors.mirror_count <= 0 ||
        !(loader = dm2_v1_boot_asset_loader(profile))) {
        return 0;
    }

    /* DM2_SELECT_CHAMPION reaches its DB3 root through the clicked square.
     * A caller may not turn a second root at the same File_header coordinate
     * into a host-selected champion merely by supplying an orientation.
     * SKProject: skhero.cpp::DM2_SELECT_CHAMPION lines 1075-1101. */
    for (i = 0; i < mirrors.mirror_count; ++i) {
        const DM2_V1_G1ChampionMirrorRoot *mirror = &mirrors.mirrors[i];
        if (mirror->map == map && mirror->x == x && mirror->y == y) {
            ++mirror_matches;
        }
    }
    if (mirror_matches != 1) return 0;

    for (i = 0; i < mirrors.mirror_count; ++i) {
        const DM2_V1_G1ChampionMirrorRoot *mirror = &mirrors.mirrors[i];
        DM2_V1_BootChampionTileItems items;
        DM2_V1_FileHeaderRuntimeMapReceipt map_receipt;
        uint32_t identity_hash = 0x43484d50u; /* "CHMP" receipt domain. */

        if (mirror->map != map || mirror->x != x || mirror->y != y ||
            mirror->dynamic_hero_type > DM2_V1_HERO_TYPE_MAX) {
            continue;
        }
        /* SKProject c_hero.cpp::DM2_SELECT_CHAMPION reads htype from the
         * DB3 subtype-0x7e marker, then DM2_REVIVE_PLAYER reads precisely the
         * matching CHAMPIONS/htype Raw8 and text entries. Do not accept a
         * roster row merely because it is otherwise valid GDAT. */
        if (!dm2_v1_asset_champion_revive_data(
                loader, mirror->dynamic_hero_type,
                &out_candidate->revive_data)) {
            memset(out_candidate, 0, sizeof(*out_candidate));
            return 0;
        }
        dungeon = (const DM2_V1_DungeonData *)profile->dungeon_data;
        memset(&items, 0, sizeof(items));
        memset(&map_receipt, 0, sizeof(map_receipt));
        items.selection_direction = (direction + 2) & 3;
        items.dungeon = dungeon;
        if (!dm2_v1_dungeon_validate_file_header_runtime_map(
                dungeon, mirror->map, &map_receipt) ||
            !map_receipt.committed || map_receipt.record_count <= 0) {
            memset(out_candidate, 0, sizeof(*out_candidate));
            return 0;
        }
        if (dm2_v1_dungeon_walk_square_things(
                dungeon, mirror->map, mirror->x, mirror->y,
                map_receipt.record_count,
                dm2_v1_boot_collect_champion_tile_item, &items) < 0) {
            memset(out_candidate, 0, sizeof(*out_candidate));
            return 0;
        }
        identity_hash = dm2_v1_boot_packaged_capture_hash_step(
            identity_hash, (uint32_t)mirror->map);
        identity_hash = dm2_v1_boot_packaged_capture_hash_step(
            identity_hash, (uint32_t)mirror->x);
        identity_hash = dm2_v1_boot_packaged_capture_hash_step(
            identity_hash, (uint32_t)mirror->y);
        identity_hash = dm2_v1_boot_packaged_capture_hash_step(
            identity_hash, (uint32_t)direction);
        identity_hash = dm2_v1_boot_packaged_capture_hash_step(
            identity_hash, mirror->object_id);
        identity_hash = dm2_v1_boot_packaged_capture_hash_step(
            identity_hash, mirror->actuator_data);
        identity_hash = dm2_v1_boot_packaged_capture_hash_step(
            identity_hash, mirror->dynamic_load_id);
        identity_hash = dm2_v1_boot_packaged_capture_hash_step(
            identity_hash, out_candidate->revive_data.raw8_hash);
        identity_hash = dm2_v1_boot_packaged_capture_hash_step(
            identity_hash, out_candidate->revive_data.name_hash);
        out_candidate->source_item_chain_hash = 0x4348494eu; /* "CHIN". */
        for (int item = 0; item < items.item_count; ++item) {
            identity_hash = dm2_v1_boot_packaged_capture_hash_step(
                identity_hash, items.object_ids[item]);
            out_candidate->source_item_object_ids[item] =
                items.object_ids[item];
            out_candidate->source_item_records[item].object_id =
                items.object_ids[item];
            out_candidate->source_item_records[item].next_object_id =
                items.next_object_ids[item];
            out_candidate->source_item_records[item].type = items.types[item];
            out_candidate->source_item_records[item].index = items.indices[item];
            out_candidate->source_item_link_word_reads++;
            out_candidate->source_item_chain_hash =
                dm2_v1_boot_packaged_capture_hash_step(
                    out_candidate->source_item_chain_hash, items.object_ids[item]);
            out_candidate->source_item_chain_hash =
                dm2_v1_boot_packaged_capture_hash_step(
                    out_candidate->source_item_chain_hash,
                    items.next_object_ids[item]);
            out_candidate->source_item_chain_hash =
                dm2_v1_boot_packaged_capture_hash_step(
                    out_candidate->source_item_chain_hash, items.types[item]);
            out_candidate->source_item_chain_hash =
                dm2_v1_boot_packaged_capture_hash_step(
                    out_candidate->source_item_chain_hash, items.indices[item]);
        }
        if (out_candidate->source_item_chain_hash == 0u) {
            memset(out_candidate, 0, sizeof(*out_candidate));
            return 0;
        }
        identity_hash = dm2_v1_boot_packaged_capture_hash_step(
            identity_hash, out_candidate->source_item_chain_hash);
        out_candidate->selection_direction = direction;
        out_candidate->mirror = *mirror;
        out_candidate->source_item_count = items.item_count;
        out_candidate->identity_hash = identity_hash;
        out_candidate->incomplete_game_load = 1;
        out_candidate->valid = 1;
        return 1;
    }
    return 0;
}

int dm2_v1_boot_new_game_champion_admission_receipt(
    const DM2_V1_BootProfile *profile,
    int map, int x, int y, int direction,
    DM2_V1_BootNewGameChampionAdmissionReceipt *out_receipt)
{
    const DM2_V1_AssetLoader *loader;
    DM2_V1_BootNewGameChampionAdmissionReceipt candidate;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !(loader = dm2_v1_boot_asset_loader(profile)) ||
        !dm2_v1_boot_new_game_entrance_receipt(profile, &candidate.entrance) ||
        !candidate.entrance.valid ||
        !candidate.entrance.incomplete_game_load ||
        !dm2_v1_boot_champion_selection_candidate(
            profile, map, x, y, direction, &candidate.selection) ||
        !candidate.selection.valid ||
        !candidate.selection.incomplete_game_load ||
        !dm2_v1_gdat_dyn4_selection_receipt(
            loader, candidate.selection.mirror.dynamic_load_id,
            &candidate.dyn4) ||
        candidate.dyn4.rejected_raw_count != 0u ||
        candidate.dyn4.raw_loadable_entry_count == 0u ||
        candidate.dyn4.receipt_hash == 0u) {
        return 0;
    }

    /* SKProject skhero.cpp::DM2_SELECT_CHAMPION lines 1054-1156 gets the
     * DB3 subtype-0x7e hero type, calls REVIVE_PLAYER, then transfers the
     * direction-filtered tile ObjectIDs. sklodlvl.cpp::604-611 independently
     * marks the same 0x16<hero-type>ffff DYN4 selector before LOAD_DYN4.
     * Preserve those prerequisites together, but leave every mutation to the
     * future source-owned GAME_LOAD transaction. */
    candidate.receipt_hash = 0x4e474341u; /* "NGCA" receipt domain. */
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, candidate.entrance.receipt_hash);
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, candidate.selection.identity_hash);
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, candidate.selection.mirror.dynamic_load_id);
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, candidate.dyn4.receipt_hash);
    if (candidate.receipt_hash == 0u) return 0;
    candidate.incomplete_game_load = 1;
    candidate.valid = 1;
    *out_receipt = candidate;
    return 1;
}

/* REVIVE_PLAYER up to the food and water rolls, which stay at 1500. */
static int dm2_v1_boot_revive_hero(
    const DM2_V1_ChampionReviveDataReceipt *source,
    const DM2_V1_Party *party, int party_direction, int direction,
    DM2_V1_Hero *out_hero)
{
    DM2_V1_Hero hero;
    int i;
    int partypos = -1;

    if (!source || !party || !out_hero ||
        party->heros_in_party < 0 || party->heros_in_party >= DM2_MAX_HEROES) {
        return 0;
    }
    if (!source->valid || source->hero_type > DM2_V1_HERO_TYPE_MAX ||
        source->hit_points_base > 3276u ||
        source->stamina_base > 3276u || source->mana_base > 3276u) {
        return 0;
    }

    /* SKProject skhero.cpp::DM2_REVIVE_PLAYER lines 959-1052.  The source
     * searches from ddat.v1e0258 for the first unused position, rather than
     * assigning a host-side portrait slot. */
    for (i = 0; i < 4; ++i) {
        int probe = (i + party_direction) & 3;
        int occupied = 0;
        int h;
        for (h = 0; h < party->heros_in_party; ++h) {
            if (party->hero[h].partypos == probe) {
                occupied = 1;
                break;
            }
        }
        if (!occupied) {
            partypos = probe;
            break;
        }
    }
    if (partypos < 0) return 0;

    dm2_v1_party_hero_init(&hero);
    hero.herotype = (int8_t)source->hero_type;
    hero.handcmd[0] = -1;
    hero.handcmd[1] = -1;
    hero.timeridx = -1;
    hero.absdir = (int8_t)(direction & 3);
    hero.partypos = (int8_t)partypos;
    hero.b_28 = (int8_t)party_direction;
    memcpy(hero.name1, source->name1, sizeof(hero.name1));
    memcpy(hero.name2, source->name2, sizeof(hero.name2));
    hero.curHP = hero.maxHP = (int16_t)(source->hit_points_base);
    hero.curStamina = hero.maxStamina =
        (int16_t)(source->stamina_base);
    hero.curMP = hero.maxMP = (int16_t)(source->mana_base);
    for (i = 0; i < DM2_NUM_ABILITIES; ++i) {
        /* DOS SKW_REVIVE_PLAYER, SPX v4 REVIVE_PLAYER and SPX v5
         * DM2_REVIVE_PLAYER all clamp the seven source abilities to 30. */
        hero.ability[i][DM2_CUR] = hero.ability[i][DM2_MAX] =
            (int8_t)(source->ability_base[i] < 30u ? 30u :
                     source->ability_base[i]);
    }
    for (i = 0; i < 16; ++i) {
        uint8_t level = source->skill_level[i];
        int group = i / 4 + 1;
        int skill = i % 4;

        /* `0x40 << CUTX8(dp[i + 6])` must remain representable in the
         * original 32-bit skill member; reject damaged source templates. */
        if (level > 25u) return 0;
        hero.skill[group][skill] = level == 0u ? 0 :
            (int32_t)((uint32_t)0x40u << level);
        /* skhero.cpp:1036-1046: each class adds up its own four skills. */
        hero.skill[0][group - 1] += hero.skill[group][skill];
    }
    for (i = 0; i < DM2_NUM_ITEMS; ++i) hero.item[i] = -1;
    hero.food = 1500;
    hero.water = 1500;
    *out_hero = hero;
    return 1;
}

static int dm2_v1_boot_materialize_source_hero(
    const DM2_V1_BootNewGameChampionAdmissionReceipt *admission,
    DM2_V1_Party *party, DM2_V1_RandomState *random,
    int direction, DM2_V1_Hero *out_hero)
{
    if (!admission || !random || !admission->valid ||
        !admission->incomplete_game_load ||
        !dm2_v1_boot_revive_hero(&admission->selection.revive_data, party,
                                 admission->entrance.direction, direction,
                                 out_hero))
        return 0;
    out_hero->food = (int16_t)((uint8_t)dm2_v1_rand(random) + 1500);
    out_hero->water = (int16_t)((uint8_t)dm2_v1_rand(random) + 1500);
    return 1;
}

int dm2_v1_boot_revive_session_hero(
    const DM2_V1_BootProfile *profile, int hero_type,
    const DM2_V1_Party *party, int party_direction, DM2_V1_Hero *out_hero)
{
    DM2_V1_ChampionReviveDataReceipt data;
    const DM2_V1_AssetLoader *loader =
        profile ? dm2_v1_boot_asset_loader(profile) : NULL;
    memset(&data, 0, sizeof(data));
    return loader && hero_type >= 0 && (unsigned int)hero_type <= DM2_V1_HERO_TYPE_MAX &&
        dm2_v1_asset_champion_revive_data(loader, (uint8_t)hero_type, &data) &&
        dm2_v1_boot_revive_hero(&data, party, party_direction & 3,
                                party_direction, out_hero);
}

int dm2_v1_boot_new_game_first_champion_receipt(
    const DM2_V1_BootProfile *profile,
    int map, int x, int y, int direction,
    DM2_V1_BootNewGameFirstChampionReceipt *out_receipt)
{
    DM2_V1_BootNewGameFirstChampionReceipt candidate;
    DM2_V1_RandomState random;
    int i;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    memset(&candidate, 0, sizeof(candidate));
    if (!dm2_v1_boot_new_game_champion_admission_receipt(
            profile, map, x, y, direction, &candidate.admission) ||
        !candidate.admission.valid ||
        !candidate.admission.incomplete_game_load) {
        return 0;
    }
    /* Diagnostic projection of SKProject skhero.cpp::DM2_REVIVE_PLAYER
     * (959-1052), conditional on a zero input seed. Live selection follows
     * weather/arrangement/CAII and draws food then water from the world
     * owner's shared stream. This receipt owns no session random state. */
    dm2_v1_random_init(&random);
    candidate.source_rng_state_before = random.state;
    {
        DM2_V1_Party source_party;
        dm2_v1_party_state_init(&source_party);
        if (!dm2_v1_boot_materialize_source_hero(&candidate.admission,
                &source_party, &random, direction, &candidate.hero)) {
            return 0;
        }
    }
    candidate.source_rng_state_after = random.state;

    candidate.hero_hash = 2166136261u;
    for (i = 0; i < (int)sizeof(candidate.hero); ++i) {
        candidate.hero_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.hero_hash, ((const uint8_t *)&candidate.hero)[i]);
    }
    candidate.receipt_hash = 0x4e474631u; /* "NGF1" receipt domain. */
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, candidate.admission.receipt_hash);
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, candidate.source_rng_state_before);
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, candidate.source_rng_state_after);
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, candidate.hero_hash);
    if (candidate.hero_hash == 0u || candidate.receipt_hash == 0u) return 0;
    candidate.incomplete_game_load = 1;
    candidate.valid = 1;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_boot_new_game_party_receipt(
    const DM2_V1_BootProfile *profile,
    const DM2_V1_BootNewGamePartySelection *selections, int selection_count,
    DM2_V1_BootNewGamePartyReceipt *out_receipt)
{
    DM2_V1_BootNewGamePartyReceipt candidate;
    DM2_V1_RandomState random;
    int i;
    int b;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    memset(&candidate, 0, sizeof(candidate));
    if (!profile || !selections || selection_count <= 0 ||
        selection_count > DM2_MAX_HEROES) {
        return 0;
    }

    /* SKProject skhero.cpp::DM2_SELECT_CHAMPION lines 1054-1156 accepts
     * one mirror click at a time.  Keep the caller's click order, but
     * reject duplicate roots before anything can resemble a party. */
    dm2_v1_party_state_init(&candidate.party);
    dm2_v1_random_init(&random);
    candidate.source_rng_state_before = random.state;
    for (i = 0; i < selection_count; ++i) {
        const DM2_V1_BootNewGamePartySelection *selection = &selections[i];
        DM2_V1_BootNewGameChampionAdmissionReceipt *admission =
            &candidate.admissions[i];
        DM2_V1_Hero hero;

        for (b = 0; b < i; ++b) {
            if (selection->mirror_object_id == selections[b].mirror_object_id) {
                return 0;
            }
        }
        if (!dm2_v1_boot_new_game_champion_admission_receipt(profile,
                selection->map, selection->x, selection->y,
                selection->direction, admission) ||
            !admission->valid || !admission->incomplete_game_load ||
            admission->selection.mirror.object_id != selection->mirror_object_id ||
            !dm2_v1_boot_materialize_source_hero(admission, &candidate.party,
                &random, selection->direction, &hero)) {
            return 0;
        }
        candidate.party.hero[candidate.party.heros_in_party] = hero;
        candidate.party.heros_in_party++;
    }
    candidate.source_rng_state_after = random.state;
    candidate.hero_count = candidate.party.heros_in_party;
    candidate.party_hash = 2166136261u;
    for (i = 0; i < (int)sizeof(candidate.party); ++i) {
        candidate.party_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.party_hash, ((const uint8_t *)&candidate.party)[i]);
    }
    candidate.receipt_hash = 0x4e475052u; /* "NGPR" receipt domain. */
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, candidate.source_rng_state_before);
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, candidate.source_rng_state_after);
    for (i = 0; i < candidate.hero_count; ++i) {
        candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.receipt_hash, candidate.admissions[i].receipt_hash);
    }
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, candidate.party_hash);
    if (candidate.party_hash == 0u || candidate.receipt_hash == 0u) return 0;
    candidate.incomplete_game_load = 1;
    candidate.valid = 1;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_boot_project_source_possession(
    const DM2_V1_AssetLoader *loader, const DM2_V1_RecordPoolSet *pools,
    DM2_V1_Hero *hero, int hero_index, uint16_t source_object_id,
    uint16_t source_next_object_id, uint8_t source_type, uint16_t source_index,
    DM2_V1_BootNewGamePossession *out_possession)
{
    /* SKProject dm2data.cpp:843 table1d6a31 and
     * skhero.cpp:2190-2244 DM2_ADD_ITEM_TO_PLAYER.  Preserve the five group
     * passes literally: body (2..5), neck (10), type-5 hands, type-6 hands,
     * then pack slots (13..29).  ADD_ITEM_TO_PLAYER only calls
     * IS_ITEM_FIT_FOR_EQUIP with slots below 30, so this path never needs a
     * guessed current active-hand result. SELECT_CHAMPION lines 1140-1157
     * calls this routine without CUT_RECORD_FROM, so its ObjectID must stay
     * bound to the File_header tile chain rather than being copied or cut. */
    static const struct {
        uint8_t first_slot;
        uint8_t last_slot;
        int type_filter;
    } slot_groups[] = {
        { 2u, 5u, -1 }, { 10u, 10u, -1 }, { 0u, 1u, 5 },
        { 0u, 1u, 6 }, { 13u, 29u, -1 }
    };
    DM2_V1_SkprojectQueryCls1Receipt cls1_receipt;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt;
    uint8_t cls1 = 0xffu;
    uint8_t cls2 = 0xffu;
    int record_type;
    int group;

    if (!loader || !pools || !pools->valid || !hero || !out_possession ||
        hero_index < 0 || hero_index >= DM2_MAX_HEROES ||
        source_object_id >= 0xff80u || source_type > 15u ||
        source_type != ((source_object_id >> 10) & 15u) ||
        source_index != (source_object_id & DM2_V1_RECORD_INDEX_MASK)) {
        return 0;
    }
    record_type = (source_object_id >> 10) & 15u;
    memset(&cls1_receipt, 0, sizeof(cls1_receipt));
    memset(&cls2_receipt, 0, sizeof(cls2_receipt));
    if (!dm2_v1_skproject_query_cls1_from_record_ex(source_object_id, pools,
                                                     &cls1, &cls1_receipt) ||
        !cls1_receipt.valid || cls1 == 0xffu ||
        !dm2_v1_skproject_query_cls2_from_record(source_object_id, pools,
                                                   &cls2, &cls2_receipt) ||
        !cls2_receipt.valid || cls2 == 0xffu) {
        return 0;
    }

    for (group = 0; group < (int)(sizeof(slot_groups) / sizeof(slot_groups[0]));
         ++group) {
        int slot;
        for (slot = slot_groups[group].first_slot;
             slot <= slot_groups[group].last_slot; ++slot) {
            DM2_V1_ItemFitForEquipReceipt fit;

            if (hero->item[slot] != DM2_V1_RECORD_HANDLE_NULL ||
                (slot_groups[group].type_filter >= 0 &&
                 record_type != slot_groups[group].type_filter)) {
                continue;
            }
            memset(&fit, 0, sizeof(fit));
            if (!dm2_v1_is_item_fit_for_equip_receipt(loader, cls1, cls2,
                                                       slot, 0, -1, &fit) ||
                !fit.accepted) {
                return 0;
            }
            if (fit.result == 0u) continue;

            /* skhero.cpp:2172 masks the two orientation bits before the
             * record is installed in hero::item. Do not mutate the source
             * tile chain; the original object word is retained separately. */
            hero->item[slot] = (int16_t)(source_object_id & 0x3fffu);
            memset(out_possession, 0, sizeof(*out_possession));
            out_possession->hero_index = (uint8_t)hero_index;
            out_possession->inventory_slot = (uint8_t)slot;
            out_possession->record_type = (uint8_t)record_type;
            out_possession->cls1 = cls1;
            out_possession->cls2 = cls2;
            out_possession->source_object_id = source_object_id;
            out_possession->source_next_object_id = source_next_object_id;
            out_possession->equipped_record_id =
                (uint16_t)(source_object_id & 0x3fffu);
            out_possession->fit_receipt_hash = fit.receipt_hash;
            return 1;
        }
    }
    return 0;
}

int dm2_v1_boot_new_game_possession_receipt(
    const DM2_V1_BootProfile *profile,
    const DM2_V1_BootNewGamePartyReceipt *party,
    DM2_V1_BootNewGamePossessionReceipt *out_receipt)
{
    DM2_V1_BootNewGamePossessionReceipt candidate;
    DM2_V1_RecordPoolSet pools;
    const DM2_V1_AssetLoader *loader;
    const DM2_V1_DungeonData *dungeon;
    int hero_index;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    memset(&candidate, 0, sizeof(candidate));
    memset(&pools, 0, sizeof(pools));
    if (!profile || !party || !party->valid || !party->incomplete_game_load ||
        party->hero_count <= 0 || party->hero_count > DM2_MAX_HEROES ||
        party->hero_count != party->party.heros_in_party ||
        !(loader = dm2_v1_boot_asset_loader(profile)) ||
        !(dungeon = (const DM2_V1_DungeonData *)profile->dungeon_data)) {
        return 0;
    }
    if (!dm2_v1_record_pool_set_init_from_dungeon(&pools, dungeon)) {
        return 0;
    }

    candidate.source_party = *party;
    candidate.projected_party = party->party;
    candidate.hero_count = party->hero_count;
    candidate.source_chain_hash = 0x4e47504fu; /* "NGPO" receipt domain. */
    for (hero_index = 0; hero_index < party->hero_count; ++hero_index) {
        const DM2_V1_BootNewGameChampionAdmissionReceipt *admission =
            &party->admissions[hero_index];
        DM2_V1_BootChampionSelectionCandidate revalidated;
        int item_index;

        /* A detached party receipt must still belong to this exact profile.
         * Re-resolve the mirror and its File_header chain before consuming
         * any record bytes. */
        memset(&revalidated, 0, sizeof(revalidated));
        if (!admission->valid || !admission->incomplete_game_load ||
            !dm2_v1_boot_champion_selection_candidate(
                profile, admission->selection.mirror.map,
                admission->selection.mirror.x, admission->selection.mirror.y,
                admission->selection.selection_direction, &revalidated) ||
            !revalidated.valid ||
            revalidated.identity_hash != admission->selection.identity_hash ||
            revalidated.source_item_chain_hash !=
                admission->selection.source_item_chain_hash ||
            revalidated.source_item_count != admission->selection.source_item_count) {
            dm2_v1_record_pool_set_free(&pools);
            return 0;
        }
        for (item_index = 0;
             item_index < admission->selection.source_item_count; ++item_index) {
            uint16_t source_object_id =
                admission->selection.source_item_records[item_index].object_id;
            uint16_t source_next_object_id =
                admission->selection.source_item_records[item_index].next_object_id;
            uint8_t source_type =
                admission->selection.source_item_records[item_index].type;
            uint16_t source_index =
                admission->selection.source_item_records[item_index].index;
            DM2_V1_BootNewGamePossession *possession;

            if (candidate.source_item_count >=
                DM2_V1_BOOT_MAX_NEW_GAME_POSSESSIONS) {
                dm2_v1_record_pool_set_free(&pools);
                return 0;
            }
            ++candidate.source_item_count;
            candidate.source_chain_hash = dm2_v1_boot_packaged_capture_hash_step(
                candidate.source_chain_hash, source_object_id);
            candidate.source_chain_hash = dm2_v1_boot_packaged_capture_hash_step(
                candidate.source_chain_hash, source_next_object_id);
            candidate.source_chain_hash = dm2_v1_boot_packaged_capture_hash_step(
                candidate.source_chain_hash, source_type);
            candidate.source_chain_hash = dm2_v1_boot_packaged_capture_hash_step(
                candidate.source_chain_hash, source_index);
            possession = &candidate.possessions[candidate.placed_item_count];
            if (dm2_v1_boot_project_source_possession(
                    loader, &pools, &candidate.projected_party.hero[hero_index],
                    hero_index, source_object_id, source_next_object_id,
                    source_type, source_index, possession)) {
                ++candidate.placed_item_count;
            } else {
                ++candidate.unplaced_item_count;
            }
        }
    }
    dm2_v1_record_pool_set_free(&pools);

    /* An unplaceable original object is not silently discarded. The future
     * transaction must either bind its source behavior or reject the whole
     * selection; do not turn it into an invented backpack entry. */
    if (candidate.source_item_count != candidate.placed_item_count ||
        candidate.unplaced_item_count != 0 || candidate.source_chain_hash == 0u) {
        return 0;
    }
    candidate.projection_hash = 2166136261u;
    for (size_t i = 0u; i < sizeof(candidate.projected_party); ++i) {
        candidate.projection_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.projection_hash,
            ((const uint8_t *)&candidate.projected_party)[i]);
    }
    candidate.receipt_hash = 0x4e475052u; /* "NGPR" continuation domain. */
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, party->receipt_hash);
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, candidate.source_chain_hash);
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, candidate.projection_hash);
    if (candidate.projection_hash == 0u || candidate.receipt_hash == 0u) {
        return 0;
    }
    candidate.incomplete_game_load = 1;
    candidate.valid = 1;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_boot_new_game_transaction_receipt(
    const DM2_V1_BootProfile *profile,
    const DM2_V1_BootNewGamePartySelection *selections, int selection_count,
    DM2_V1_BootNewGameTransactionReceipt *out_receipt)
{
    DM2_V1_BootNewGameTransactionReceipt candidate;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    memset(&candidate, 0, sizeof(candidate));
    if (!profile || !profile->assets_verified || !profile->dungeon_data ||
        !selections || selection_count <= 0 ||
        selection_count > DM2_MAX_HEROES ||
        !dm2_v1_boot_new_game_entrance_receipt(profile, &candidate.entrance) ||
        !candidate.entrance.valid || !candidate.entrance.incomplete_game_load ||
        !dm2_v1_boot_file_header_world_interaction_receipt(
            profile, &candidate.world_interactions) ||
        !candidate.world_interactions.valid ||
        !candidate.world_interactions.incomplete_world ||
        candidate.world_interactions.map_count <= candidate.entrance.map ||
        !dm2_v1_boot_file_header_actuator_generator_receipt(
            profile, &candidate.actuator_generators) ||
        !candidate.actuator_generators.valid ||
        !candidate.actuator_generators.incomplete_game_load ||
        candidate.actuator_generators.map_count !=
            candidate.world_interactions.map_count ||
        candidate.actuator_generators.actuator_count !=
            candidate.world_interactions.total_actuators ||
        !dm2_v1_boot_file_header_runtime_map_receipt(
            profile, candidate.entrance.map, &candidate.entrance_map) ||
        !candidate.entrance_map.committed ||
        !candidate.entrance_map.incomplete_world ||
        candidate.entrance_map.map_data_hash != candidate.entrance.map_data_hash ||
        candidate.entrance_map.record_count <
            candidate.entrance.entrance_record_count ||
        !dm2_v1_boot_file_header_map_scene_census(
            profile, candidate.entrance.map, &candidate.entrance_scene) ||
        !candidate.entrance_scene.committed ||
        !candidate.entrance_scene.incomplete_world ||
        candidate.entrance_scene.record_count !=
            candidate.entrance_map.record_count ||
        !dm2_v1_boot_file_header_map_tile_census(
            profile, candidate.entrance.map, &candidate.entrance_tiles) ||
        !candidate.entrance_tiles.committed ||
        !candidate.entrance_tiles.incomplete_world ||
        candidate.entrance_tiles.tile_count !=
            candidate.entrance_map.width * candidate.entrance_map.height ||
        !dm2_v1_boot_file_header_map_objects_receipt(
            profile, candidate.entrance.map, &candidate.entrance_objects) ||
        !candidate.entrance_objects.committed ||
        !candidate.entrance_objects.incomplete_world ||
        candidate.entrance_objects.object_record_reads !=
            candidate.entrance_objects.object_record_count ||
        !dm2_v1_boot_file_header_map_texts_receipt(
            profile, candidate.entrance.map, &candidate.entrance_texts) ||
        !candidate.entrance_texts.committed ||
        !candidate.entrance_texts.incomplete_world ||
        candidate.entrance_texts.text_record_reads !=
            candidate.entrance_texts.text_record_count ||
        !dm2_v1_boot_file_header_map_doors_receipt(
            profile, candidate.entrance.map, &candidate.entrance_doors) ||
        !candidate.entrance_doors.committed ||
        !candidate.entrance_doors.incomplete_world ||
        candidate.entrance_doors.door_record_reads !=
            candidate.entrance_doors.door_root_count ||
        !dm2_v1_boot_file_header_map_teleporters_receipt(
            profile, candidate.entrance.map, &candidate.entrance_teleporters) ||
        !candidate.entrance_teleporters.committed ||
        !candidate.entrance_teleporters.incomplete_world ||
        candidate.entrance_teleporters.teleporter_record_reads !=
            candidate.entrance_teleporters.teleporter_root_count ||
        !dm2_v1_boot_file_header_map_actuators_receipt(
            profile, candidate.entrance.map, &candidate.entrance_actuators) ||
        !candidate.entrance_actuators.committed ||
        !candidate.entrance_actuators.incomplete_world ||
        candidate.entrance_actuators.actuator_record_reads !=
            candidate.entrance_actuators.actuator_root_count ||
        !dm2_v1_boot_champion_dyn4_roster_receipt(
            profile, &candidate.dyn4_roster) ||
        !candidate.dyn4_roster.valid ||
        !candidate.dyn4_roster.incomplete_champion_activation ||
        !dm2_v1_boot_new_game_party_receipt(
            profile, selections, selection_count, &candidate.party) ||
        !candidate.party.valid || !candidate.party.incomplete_game_load ||
        candidate.party.hero_count != selection_count ||
        !dm2_v1_boot_new_game_possession_receipt(
            profile, &candidate.party, &candidate.possessions) ||
        !candidate.possessions.valid ||
        !candidate.possessions.incomplete_game_load ||
        candidate.possessions.hero_count != candidate.party.hero_count) {
        return 0;
    }

    /* SKProject: sksvgame.cpp::DM2_GAME_LOAD lines 1519-1530 only reaches
     * DM2_PROCESS_ACTUATOR_TICK_GENERATOR after LOAD_NEW_DUNGEON has read
     * File_header roots and sklodlvl.cpp::DM2_LOAD_LOCALLEVEL_DYN has built
     * the dynamic selector list.  skhero.cpp::DM2_SELECT_CHAMPION lines
     * 1054-1168 then supplies the click-ordered hero/item inputs.  Keep all
     * of those preconditions in one immutable receipt so a later owner cannot
     * mix a party from one scan with a map, DYN4 roster or record chain from
     * another.  No field here is a permission to mutate source records. */
    candidate.hero_count = candidate.party.hero_count;
    candidate.transaction_hash = 0x4e475458u; /* "NGTX" receipt domain. */
    candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.transaction_hash, candidate.entrance.receipt_hash);
    candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.transaction_hash, candidate.world_interactions.interaction_hash);
    candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.transaction_hash, candidate.actuator_generators.candidate_hash);
    candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.transaction_hash,
        (uint32_t)candidate.actuator_generators.tick_generator_candidate_count);
    candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.transaction_hash,
        (uint32_t)candidate.actuator_generators.control_bit2_set_count);
    candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.transaction_hash, candidate.entrance_map.map_data_hash);
    candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.transaction_hash, (uint32_t)candidate.entrance_map.root_count);
    candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.transaction_hash, (uint32_t)candidate.entrance_map.record_count);
    for (int type = 0; type < 16; ++type) {
        candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.transaction_hash,
            (uint32_t)candidate.entrance_scene.type_count[type]);
    }
    for (int type = 0; type < 8; ++type) {
        candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.transaction_hash,
            (uint32_t)candidate.entrance_tiles.tile_type_count[type]);
    }
    for (int object = 0;
         object < candidate.entrance_objects.object_record_count; ++object) {
        const DM2_V1_FileHeaderObjectRecord *source =
            &candidate.entrance_objects.objects[object];
        candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.transaction_hash, source->object_id);
        candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.transaction_hash, source->type);
        candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.transaction_hash, (uint32_t)source->record_offset);
        candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.transaction_hash, (uint32_t)source->record_size);
    }
    for (int text = 0; text < candidate.entrance_texts.text_record_count;
         ++text) {
        const DM2_V1_FileHeaderTextRecord *source =
            &candidate.entrance_texts.texts[text];
        candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.transaction_hash, source->object_id);
        candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.transaction_hash, source->text_index);
        candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.transaction_hash,
            ((uint32_t)source->visible << 8) | source->mode);
    }
    for (int door = 0; door < candidate.entrance_doors.door_root_count; ++door) {
        const DM2_V1_G1DirectDoorRoot *source =
            &candidate.entrance_doors.doors[door];
        candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.transaction_hash, source->object_id);
        candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.transaction_hash, source->attributes);
    }
    for (int teleporter = 0;
         teleporter < candidate.entrance_teleporters.teleporter_root_count;
         ++teleporter) {
        const DM2_V1_G1DirectTeleporterRoot *source =
            &candidate.entrance_teleporters.teleporters[teleporter];
        candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.transaction_hash, source->object_id);
        candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.transaction_hash, source->destination_word);
    }
    for (int actuator = 0;
         actuator < candidate.entrance_actuators.actuator_root_count;
         ++actuator) {
        const DM2_V1_G1DirectActuatorRoot *source =
            &candidate.entrance_actuators.actuators[actuator];
        candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.transaction_hash, source->object_id);
        candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.transaction_hash, source->attributes);
        candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.transaction_hash, source->control_word);
        candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.transaction_hash, source->target_word);
    }
    candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.transaction_hash, candidate.dyn4_roster.selector_roster_hash);
    candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.transaction_hash, candidate.party.receipt_hash);
    candidate.transaction_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.transaction_hash, candidate.possessions.receipt_hash);
    if (candidate.transaction_hash == 0u) return 0;
    candidate.incomplete_game_load = 1;
    candidate.valid = 1;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_boot_champion_selection_census(
    const DM2_V1_BootProfile *profile,
    DM2_V1_BootChampionSelectionCensus *out_census)
{
    DM2_V1_G1ChampionMirrorReceipt mirrors;
    uint32_t roster_hash = 0x43524f53u; /* "CROS" receipt domain. */
    int i;

    if (!out_census) return 0;
    memset(out_census, 0, sizeof(*out_census));
    if (!profile || !dm2_v1_boot_champion_mirror_receipt(profile, &mirrors) ||
        !mirrors.committed || !mirrors.incomplete_world ||
        mirrors.mirror_count <= 0 ||
        mirrors.mirror_count > DM2_V1_BOOT_MAX_CHAMPION_SELECTION_CANDIDATES) {
        return 0;
    }
    for (i = 0; i < mirrors.mirror_count; ++i) {
        DM2_V1_BootChampionSelectionCandidate *candidate =
            &out_census->candidates[i];
        uint8_t hero_type = mirrors.mirrors[i].dynamic_hero_type;

        if (hero_type > DM2_V1_HERO_TYPE_MAX ||
            !dm2_v1_boot_champion_selection_candidate(
                profile, mirrors.mirrors[i].map, mirrors.mirrors[i].x,
                mirrors.mirrors[i].y, 0,
                candidate) || !candidate->valid ||
            !candidate->incomplete_game_load ||
            candidate->revive_data.hero_type != hero_type ||
            candidate->identity_hash == 0u) {
            memset(out_census, 0, sizeof(*out_census));
            return 0;
        }
        roster_hash = dm2_v1_boot_packaged_capture_hash_step(
            roster_hash, candidate->identity_hash);
    }
    out_census->candidate_count = mirrors.mirror_count;
    out_census->roster_hash = roster_hash;
    out_census->incomplete_game_load = 1;
    out_census->valid = 1;
    return 1;
}

int dm2_v1_boot_champion_dyn4_roster_receipt(
    const DM2_V1_BootProfile *profile,
    DM2_V1_BootChampionDyn4RosterReceipt *out_receipt)
{
    DM2_V1_BootChampionSelectionCensus census;
    const DM2_V1_AssetLoader *loader;
    DM2_V1_BootChampionDyn4RosterReceipt candidate;
    int i;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    memset(&candidate, 0, sizeof(candidate));
    if (!profile || !(loader = dm2_v1_boot_asset_loader(profile)) ||
        !dm2_v1_boot_champion_selection_census(profile, &census) ||
        !census.valid || !census.incomplete_game_load ||
        census.candidate_count <= 0 ||
        census.candidate_count > DM2_V1_BOOT_MAX_CHAMPION_SELECTION_CANDIDATES) {
        return 0;
    }

    /* SKProject sklodlvl.cpp::DM2_LOAD_LOCALLEVEL_DYN lines 604-611 derives
     * the selector from every DB3 Actuator::Data() subtype-0x7e root, then
     * calls DM2_MARK_DYN_LOAD before the later DM2_LOAD_DYN4 pass. Retain
     * the whole source list; choosing a representative hero key would lose
     * real GDAT ownership for the remaining mirrors. */
    candidate.selector_roster_hash = 2166136261u;
    for (i = 0; i < census.candidate_count; ++i) {
        const DM2_V1_BootChampionSelectionCandidate *selection =
            &census.candidates[i];
        DM2_V1_GdatDyn4SelectionReceipt *dyn4 = &candidate.selections[i];

        if (!selection->valid ||
            !dm2_v1_gdat_dyn4_selection_receipt(
                loader, selection->mirror.dynamic_load_id, dyn4) ||
            dyn4->rejected_raw_count != 0u ||
            dyn4->raw_loadable_entry_count == 0u ||
            dyn4->receipt_hash == 0u) {
            memset(out_receipt, 0, sizeof(*out_receipt));
            return 0;
        }
        candidate.selector_roster_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.selector_roster_hash, selection->mirror.dynamic_load_id);
        candidate.selector_roster_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.selector_roster_hash, dyn4->receipt_hash);
    }
    candidate.selector_count = census.candidate_count;
    candidate.incomplete_champion_activation = 1;
    candidate.valid = candidate.selector_roster_hash != 0u;
    if (!candidate.valid) return 0;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_boot_file_header_runtime_map_receipt(
    const DM2_V1_BootProfile *profile, int map,
    DM2_V1_FileHeaderRuntimeMapReceipt *out_receipt)
{
    const DM2_V1_DungeonData *dungeon;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !profile->assets_verified || !profile->dungeon_data) {
        return 0;
    }
    dungeon = (const DM2_V1_DungeonData *)profile->dungeon_data;
    return dm2_v1_dungeon_validate_file_header_runtime_map(
        dungeon, map, out_receipt);
}

int dm2_v1_boot_new_game_entrance_receipt(
    const DM2_V1_BootProfile *profile,
    DM2_V1_BootNewGameEntranceReceipt *out_receipt)
{
    const DM2_V1_DungeonData *dungeon;
    DM2_V1_FileHeaderRuntimeMapReceipt map_receipt;
    DM2_V1_BootNewGameEntranceReceipt candidate;
    int thing;
    int tile;
    int steps = 0;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !profile->assets_verified || !profile->dungeon_data)
        return 0;
    dungeon = (const DM2_V1_DungeonData *)profile->dungeon_data;

    /* SKProject SKWIN/SkWinCore.cpp::READ_DUNGEON_STRUCTURE changes to map
     * zero, then assigns File_header::w8 directly as the party pose. Before
     * GAME_LOAD may ever make that pose live, prove it against the exact
     * File_header c_map -> GenericRecord::w0 owner. */
    if (!dungeon->initial_party_pose_valid ||
        !dm2_v1_dungeon_validate_file_header_runtime_map(
            dungeon, 0, &map_receipt) || !map_receipt.committed ||
        dungeon->initial_party_x < 0 ||
        dungeon->initial_party_x >= map_receipt.width ||
        dungeon->initial_party_y < 0 ||
        dungeon->initial_party_y >= map_receipt.height) {
        return 0;
    }
    memset(&candidate, 0, sizeof(candidate));
    candidate.incomplete_game_load = 1;
    candidate.map = 0;
    candidate.x = dungeon->initial_party_x;
    candidate.y = dungeon->initial_party_y;
    candidate.direction = dungeon->initial_party_dir & 3;
    candidate.map_data_hash = map_receipt.map_data_hash;
    thing = dm2_v1_dungeon_get_first_thing(
        dungeon, candidate.map, candidate.x, candidate.y);
    if (thing < 0) return 0;
    candidate.first_object_id = (uint16_t)thing;
    tile = dm2_v1_dungeon_get_tile_raw(
        dungeon, candidate.map, candidate.x, candidate.y);
    if (tile < 0) return 0;
    candidate.tile_byte = (uint8_t)tile;

    /* A start square may legally have no ground stack. If it does, follow
     * the original link owner with the map validator's source-sized bound;
     * do not project records into an invented entrance model. */
    while (thing != (int)DM2_THING_END_MARKER) {
        if (++steps > map_receipt.record_count ||
            !dm2_v1_dungeon_get_thing_record(
                dungeon, (uint16_t)thing, NULL, NULL, NULL)) {
            return 0;
        }
        ++candidate.entrance_record_count;
        thing = dm2_v1_dungeon_get_next_thing(dungeon, (uint16_t)thing);
        if (thing < 0) return 0;
    }
    candidate.receipt_hash = 2166136261u;
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, (uint32_t)candidate.map);
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, (uint32_t)candidate.x);
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, (uint32_t)candidate.y);
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, (uint32_t)candidate.direction);
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, candidate.tile_byte);
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, candidate.first_object_id);
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, (uint32_t)candidate.entrance_record_count);
    candidate.receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.receipt_hash, candidate.map_data_hash);
    if (candidate.receipt_hash == 0u) return 0;
    candidate.valid = 1;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_boot_file_header_map_doors_receipt(
    const DM2_V1_BootProfile *profile, int map,
    DM2_V1_G1RuntimeMapDoorReceipt *out_receipt)
{
    const DM2_V1_DungeonData *dungeon;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !profile->assets_verified || !profile->dungeon_data)
        return 0;
    dungeon = (const DM2_V1_DungeonData *)profile->dungeon_data;
    return dm2_v1_dungeon_collect_file_header_runtime_map_doors(
        dungeon, map, out_receipt);
}

int dm2_v1_boot_file_header_map_teleporters_receipt(
    const DM2_V1_BootProfile *profile, int map,
    DM2_V1_FileHeaderRuntimeTeleporterReceipt *out_receipt)
{
    const DM2_V1_DungeonData *dungeon;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !profile->assets_verified || !profile->dungeon_data)
        return 0;
    dungeon = (const DM2_V1_DungeonData *)profile->dungeon_data;
    return dm2_v1_dungeon_collect_file_header_runtime_map_teleporters(
        dungeon, map, out_receipt);
}

int dm2_v1_boot_file_header_map_actuators_receipt(
    const DM2_V1_BootProfile *profile, int map,
    DM2_V1_G1RuntimeMapActuatorReceipt *out_receipt)
{
    const DM2_V1_DungeonData *dungeon;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !profile->assets_verified || !profile->dungeon_data)
        return 0;
    dungeon = (const DM2_V1_DungeonData *)profile->dungeon_data;
    return dm2_v1_dungeon_collect_file_header_runtime_map_actuators(
        dungeon, map, out_receipt);
}

int dm2_v1_boot_file_header_map_texts_receipt(
    const DM2_V1_BootProfile *profile, int map,
    DM2_V1_FileHeaderRuntimeTextReceipt *out_receipt)
{
    const DM2_V1_DungeonData *dungeon;
    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !profile->assets_verified || !profile->dungeon_data)
        return 0;
    dungeon = (const DM2_V1_DungeonData *)profile->dungeon_data;
    return dm2_v1_dungeon_materialize_file_header_runtime_map_texts(
        dungeon, map, out_receipt);
}

int dm2_v1_boot_file_header_world_interaction_receipt(
    const DM2_V1_BootProfile *profile,
    DM2_V1_FileHeaderWorldInteractionReceipt *out_receipt)
{
    const DM2_V1_DungeonData *dungeon;
    DM2_V1_FileHeaderWorldInteractionReceipt candidate;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    memset(&candidate, 0, sizeof(candidate));
    if (!profile || !profile->assets_verified || !profile->dungeon_data)
        return 0;
    dungeon = (const DM2_V1_DungeonData *)profile->dungeon_data;
    if (dungeon->level_count <= 0 || dungeon->level_count > DM2_V1_MAX_LEVELS)
        return 0;

    /* SKProject: sksvgame.cpp::DM2_LOAD_NEW_DUNGEON calls
     * READ_DUNGEON_STRUCTURE(1), which owns every File_header map before
     * DM2_PROCESS_ACTUATOR_TICK_GENERATOR runs.  Keep each payload tied to
     * that one mounted allocation; c_map/c_record remain the only walkers. */
    candidate.interaction_hash = 0x46485749u; /* "FHWI" domain. */
    candidate.map_count = dungeon->level_count;
    for (int map = 0; map < dungeon->level_count; ++map) {
        DM2_V1_FileHeaderRuntimeMapReceipt map_receipt;
        DM2_V1_FileHeaderRuntimeTileCensus tiles;
        DM2_V1_G1RuntimeMapDoorReceipt doors;
        DM2_V1_FileHeaderRuntimeTeleporterReceipt teleporters;
        DM2_V1_FileHeaderRuntimeTextReceipt texts;
        DM2_V1_G1RuntimeMapActuatorReceipt actuators;
        int doors_ok;
        int teleporters_ok;
        int texts_ok;
        int actuators_ok;
        memset(&map_receipt, 0, sizeof(map_receipt));
        memset(&tiles, 0, sizeof(tiles));
        memset(&doors, 0, sizeof(doors));
        memset(&teleporters, 0, sizeof(teleporters));
        memset(&texts, 0, sizeof(texts));
        memset(&actuators, 0, sizeof(actuators));
        if (!dm2_v1_boot_file_header_runtime_map_receipt(
                profile, map, &map_receipt) || !map_receipt.committed ||
            !map_receipt.incomplete_world ||
            !dm2_v1_boot_file_header_map_tile_census(profile, map, &tiles) ||
            !tiles.committed || !tiles.incomplete_world ||
            tiles.tile_count != map_receipt.width * map_receipt.height) {
            return 0;
        }
        doors_ok = dm2_v1_boot_file_header_map_doors_receipt(
            profile, map, &doors) && doors.committed && doors.incomplete_world &&
            doors.door_record_reads == doors.door_root_count;
        teleporters_ok = dm2_v1_boot_file_header_map_teleporters_receipt(
            profile, map, &teleporters) && teleporters.committed &&
            teleporters.incomplete_world &&
            teleporters.teleporter_record_reads ==
                teleporters.teleporter_root_count;
        texts_ok = dm2_v1_boot_file_header_map_texts_receipt(
            profile, map, &texts) && texts.committed && texts.incomplete_world &&
            texts.text_record_reads == texts.text_record_count;
        actuators_ok = dm2_v1_boot_file_header_map_actuators_receipt(
            profile, map, &actuators) && actuators.committed &&
            actuators.incomplete_world &&
            actuators.actuator_record_reads == actuators.actuator_root_count;
        /* A verified Macintosh level may contain bounded generic records
         * whose optional DB0/DB1/DB2/DB3 projections are not yet decoded.
         * Keep the raw map in the source interaction census, but do not
         * invent empty feature records. */
        if (!doors_ok && !teleporters_ok && !texts_ok && !actuators_ok) {
            continue;
        }
        if (!doors_ok || !teleporters_ok || !texts_ok || !actuators_ok) {
            return 0;
        }
        candidate.total_records += map_receipt.record_count;
        candidate.total_tiles += tiles.tile_count;
        candidate.total_doors += doors.door_root_count;
        candidate.total_teleporters += teleporters.teleporter_root_count;
        candidate.total_texts += texts.text_record_count;
        candidate.total_actuators += actuators.actuator_root_count;
        candidate.interaction_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.interaction_hash, map_receipt.map_data_hash);
        candidate.interaction_hash = dm2_v1_boot_packaged_capture_hash_step(
            candidate.interaction_hash, (uint32_t)map_receipt.record_count);
        for (int tile_type = 0; tile_type < 8; ++tile_type)
            candidate.interaction_hash = dm2_v1_boot_packaged_capture_hash_step(
                candidate.interaction_hash, (uint32_t)tiles.tile_type_count[tile_type]);
        for (int i = 0; i < doors.door_root_count; ++i)
            candidate.interaction_hash = dm2_v1_boot_packaged_capture_hash_step(
                dm2_v1_boot_packaged_capture_hash_step(
                    candidate.interaction_hash, doors.doors[i].object_id),
                doors.doors[i].attributes);
        for (int i = 0; i < teleporters.teleporter_root_count; ++i)
            candidate.interaction_hash = dm2_v1_boot_packaged_capture_hash_step(
                dm2_v1_boot_packaged_capture_hash_step(
                    candidate.interaction_hash, teleporters.teleporters[i].object_id),
                teleporters.teleporters[i].destination_word);
        for (int i = 0; i < texts.text_record_count; ++i)
            candidate.interaction_hash = dm2_v1_boot_packaged_capture_hash_step(
                dm2_v1_boot_packaged_capture_hash_step(
                    candidate.interaction_hash, texts.texts[i].object_id),
                texts.texts[i].text_index);
        for (int i = 0; i < actuators.actuator_root_count; ++i) {
            candidate.interaction_hash = dm2_v1_boot_packaged_capture_hash_step(
                candidate.interaction_hash, actuators.actuators[i].object_id);
            candidate.interaction_hash = dm2_v1_boot_packaged_capture_hash_step(
                candidate.interaction_hash, actuators.actuators[i].attributes);
            candidate.interaction_hash = dm2_v1_boot_packaged_capture_hash_step(
                candidate.interaction_hash, actuators.actuators[i].control_word);
            candidate.interaction_hash = dm2_v1_boot_packaged_capture_hash_step(
                candidate.interaction_hash, actuators.actuators[i].target_word);
        }
    }
    if (candidate.total_records <= 0 || candidate.total_tiles <= 0 ||
        candidate.interaction_hash == 0u) return 0;
    candidate.incomplete_world = 1;
    candidate.valid = 1;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_boot_file_header_actuator_generator_receipt(
    const DM2_V1_BootProfile *profile,
    DM2_V1_FileHeaderActuatorGeneratorReceipt *out_receipt)
{
    const DM2_V1_DungeonData *dungeon;
    DM2_V1_FileHeaderActuatorGeneratorReceipt candidate;
    int map;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    memset(&candidate, 0, sizeof(candidate));
    if (!profile || !profile->assets_verified || !profile->dungeon_data)
        return 0;
    dungeon = (const DM2_V1_DungeonData *)profile->dungeon_data;
    if (dungeon->level_count <= 0 || dungeon->level_count > DM2_V1_MAX_LEVELS)
        return 0;

    /* SKProject sktimprc.cpp::DM2_PROCESS_ACTUATOR_TICK_GENERATOR
     * lines 4395-4460 walks the complete loaded-map record graph after
     * DM2_GAME_LOAD/DM2_LOAD_NEW_DUNGEON.  The type family is 0x1e and
     * 0x33..0x37; byte offset four's bit 2 decides whether the original
     * clears the raw flag or changes map and activates the generator.
     * File_header is our immutable source owner here, not a replacement for
     * the later mutable c_map/c_record allocation. */
    candidate.candidate_hash = 0x41475452u; /* "AGTR" receipt domain. */
    candidate.map_count = dungeon->level_count;
    for (map = 0; map < dungeon->level_count; ++map) {
        DM2_V1_G1RuntimeMapActuatorReceipt actuators;
        int index;

        memset(&actuators, 0, sizeof(actuators));
        if (!dm2_v1_boot_file_header_map_actuators_receipt(
                profile, map, &actuators) || !actuators.committed ||
            !actuators.incomplete_world ||
            actuators.actuator_record_reads != actuators.actuator_root_count) {
            DM2_V1_FileHeaderRuntimeMapReceipt map_receipt;
            memset(&map_receipt, 0, sizeof(map_receipt));
            if (dm2_v1_boot_file_header_runtime_map_receipt(
                    profile, map, &map_receipt) && map_receipt.committed &&
                map_receipt.incomplete_world) {
                continue;
            }
            return 0;
        }
        candidate.actuator_count += actuators.actuator_root_count;
        for (index = 0; index < actuators.actuator_root_count; ++index) {
            const DM2_V1_G1DirectActuatorRoot *actuator =
                &actuators.actuators[index];
            const uint8_t type = actuator->actuator_type;

            if (type != 0x1eu && (type < 0x33u || type > 0x37u))
                continue;
            ++candidate.tick_generator_candidate_count;
            if ((actuator->control_word & 0x0004u) != 0u)
                ++candidate.control_bit2_set_count;
            else
                ++candidate.control_bit2_clear_count;
            candidate.candidate_hash = dm2_v1_boot_packaged_capture_hash_step(
                candidate.candidate_hash, (uint32_t)map);
            candidate.candidate_hash = dm2_v1_boot_packaged_capture_hash_step(
                candidate.candidate_hash, actuator->object_id);
            candidate.candidate_hash = dm2_v1_boot_packaged_capture_hash_step(
                candidate.candidate_hash, actuator->attributes);
            candidate.candidate_hash = dm2_v1_boot_packaged_capture_hash_step(
                candidate.candidate_hash, actuator->control_word);
            candidate.candidate_hash = dm2_v1_boot_packaged_capture_hash_step(
                candidate.candidate_hash, actuator->target_word);
        }
    }
    if (candidate.control_bit2_set_count + candidate.control_bit2_clear_count !=
            candidate.tick_generator_candidate_count ||
        candidate.candidate_hash == 0u) {
        return 0;
    }
    candidate.incomplete_game_load = 1;
    candidate.valid = 1;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_boot_file_header_map_scene_census(
    const DM2_V1_BootProfile *profile, int map,
    DM2_V1_FileHeaderRuntimeSceneCensus *out_receipt)
{
    const DM2_V1_DungeonData *dungeon;
    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !profile->assets_verified || !profile->dungeon_data)
        return 0;
    dungeon = (const DM2_V1_DungeonData *)profile->dungeon_data;
    return dm2_v1_dungeon_collect_file_header_runtime_map_scene_census(
        dungeon, map, out_receipt);
}

int dm2_v1_boot_file_header_map_tile_census(
    const DM2_V1_BootProfile *profile, int map,
    DM2_V1_FileHeaderRuntimeTileCensus *out_receipt)
{
    const DM2_V1_DungeonData *dungeon;
    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !profile->assets_verified || !profile->dungeon_data)
        return 0;
    dungeon = (const DM2_V1_DungeonData *)profile->dungeon_data;
    return dm2_v1_dungeon_collect_file_header_runtime_map_tile_census(
        dungeon, map, out_receipt);
}

int dm2_v1_boot_file_header_map_objects_receipt(
    const DM2_V1_BootProfile *profile, int map,
    DM2_V1_FileHeaderRuntimeObjectReceipt *out_receipt)
{
    const DM2_V1_DungeonData *dungeon;
    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !profile->assets_verified || !profile->dungeon_data)
        return 0;
    dungeon = (const DM2_V1_DungeonData *)profile->dungeon_data;
    return dm2_v1_dungeon_collect_file_header_runtime_map_objects(
        dungeon, map, out_receipt);
}

int dm2_v1_boot_champion_dyn4_receipt(
    const DM2_V1_BootProfile *profile,
    DM2_V1_BootChampionDyn4Receipt *out_receipt)
{
    const DM2_V1_BootGraphicsDat *gfx;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !profile->graphics_dat ||
        !(gfx = (const DM2_V1_BootGraphicsDat *)profile->graphics_dat) ||
        !gfx->champion_dyn4_verified ||
        !gfx->champion_dyn4.valid ||
        !gfx->champion_mirrors.committed) {
        return 0;
    }
    out_receipt->valid = 1;
    out_receipt->incomplete_champion_activation = 1;
    out_receipt->mirror_count = gfx->champion_mirrors.mirror_count;
    out_receipt->actuator_record_reads =
        gfx->champion_mirrors.actuator_record_reads;
    out_receipt->dynamic_load_id = gfx->champion_dynamic_load_id;
    out_receipt->block_count = gfx->champion_dyn4.block_count;
    out_receipt->skipped_sound_entry_count =
        gfx->champion_dyn4.skipped_sound_entry_count;
    out_receipt->byte_count = gfx->champion_dyn4.byte_count;
    out_receipt->payload_hash = gfx->champion_dyn4.payload_hash;
    out_receipt->receipt_hash = gfx->champion_dyn4.receipt_hash;
    return 1;
}

static DM2_V1_BootGraphicsDat *dm2_v1_boot_graphics_load_from_buffer(
    const uint8_t *mem, size_t mem_size) {
    uint8_t *bytes;
    DM2_V1_BootGraphicsDat *gfx;

    if (!mem || mem_size == 0) return NULL;
    bytes = (uint8_t *)malloc(mem_size);
    if (!bytes) return NULL;
    memcpy(bytes, mem, mem_size);

    gfx = (DM2_V1_BootGraphicsDat *)calloc(1, sizeof(*gfx));
    if (!gfx) { free(bytes); return NULL; }
    gfx->bytes = bytes;
    gfx->size = mem_size;
    if (dm2_v1_asset_loader_init(&gfx->loader, gfx->bytes, mem_size) != 0 ||
        !dm2_v1_asset_loader_verify(&gfx->loader) ||
        !dm2_v1_asset_loader_validate_typed_graph(&gfx->loader) ||
        !dm2_v1_read_graphics_structure_receipt(
            &gfx->loader, &gfx->graphics_structure)) {
        dm2_v1_boot_graphics_free(gfx);
        return NULL;
    }
    (void)dm2_v1_creature_load_ai_table_from_gdat(&gfx->loader);
    gfx->ccm_program_count =
        dm2_v1_creature_load_ccm_programs_from_gdat_auto(
            &gfx->loader, &gfx->ccm_program_field);
    return gfx;
}

static DM2_V1_BootGraphicsDat *dm2_v1_boot_graphics_load(
    const char *graphics_path) {
    uint8_t *bytes = NULL;
    size_t size = 0u;
    DM2_V1_BootGraphicsDat *gfx;

    if (!graphics_path || graphics_path[0] == '\0') return NULL;
    if (!dm2_v1_boot_read_asset_bytes(graphics_path,
                                      16L * 1024L * 1024L,
                                      &bytes,
                                      &size)) {
        return NULL;
    }
    gfx = (DM2_V1_BootGraphicsDat *)calloc(1, sizeof(*gfx));
    if (!gfx) {
        free(bytes);
        return NULL;
    }
    gfx->bytes = bytes;
    if (dm2_v1_asset_loader_init(&gfx->loader, gfx->bytes, size) != 0 ||
        !dm2_v1_asset_loader_verify(&gfx->loader) ||
        !dm2_v1_asset_loader_validate_typed_graph(&gfx->loader) ||
        !dm2_v1_read_graphics_structure_receipt(
            &gfx->loader, &gfx->graphics_structure)) {
        dm2_v1_boot_graphics_free(gfx);
        return NULL;
    }
    (void)dm2_v1_creature_load_ai_table_from_gdat(&gfx->loader);
    gfx->ccm_program_count =
        dm2_v1_creature_load_ccm_programs_from_gdat_auto(
            &gfx->loader, &gfx->ccm_program_field);
    gfx->size = size;
    return gfx;
}

/* ── Known DM2 hashes ──────────────────────────────────────────────── */

/*
 * DM2 PC English:
 *   GRAPHICS.DAT  (8.6 MB)  — MD5: 25247ede4dabb6a71e5dabdfbcd5907d
 *   DUNGEON.DAT   (39 KB)   — MD5: 6caccd7875009e82fe2e28e7f6d6adc0
 *
 * DM2 PC French:
 *   GRAPHICS.DAT             — MD5: b4d733576ea60c41737f79f212faf528
 *   (dungeon same as PC EN)   — MD5: 6caccd7875009e82fe2e28e7f6d6adc0
 *
 * DM2 PC German/English JewelCase:
 *   GRAPHICS.DAT             — MD5: e52ab5e01715042b16a4dcff02052e5d
 *   (dungeon same as PC EN)   — MD5: 6caccd7875009e82fe2e28e7f6d6adc0
 */
static const char *const g_dm2_graphics_hashes[] = {
    "25247ede4dabb6a71e5dabdfbcd5907d",  /* PC English */
    "b4d733576ea60c41737f79f212faf528",  /* PC French */
    "e52ab5e01715042b16a4dcff02052e5d",  /* PC German/English JewelCase */
    "027ff3b8ddc2c4c4cdda7ada0b0bc46c",  /* FM Towns Japanese (HME-242) */
    "5cab25f6b975957eae4a203174e7f2a6",  /* Mac EN/FR retail */
    "1c940ea95703eaea0ecdf84d17e954b9",  /* Amiga EN */
    "a654ba19e9a6919f46818ecd23d7ea9d",  /* Mega CD Japanese */
    NULL
};

static const char *const g_dm2_dungeon_hashes [] = {
    "6caccd7875009e82fe2e28e7f6d6adc0",  /* PC EN/FR/DE (all identical, LE) */
    "719ae78bc124027806c65491a256827d",  /* Mac/Amiga retail (BE) */
    "74c7549f174574201988bf936385841a",  /* FM Towns Japanese (LE) */
    "92f83c251fec69e01c594bc01ce5cd51",  /* Mega CD Japanese (BE) */
    NULL
};

typedef struct {
    const char *graphics_md5;
    const char *dungeon_md5;
} DM2_V1_AssetHashPair;

/* Original media pairs.  The PC retail localizations share the little-endian
 * DUNGEON.DAT; the FM Towns and Amiga ports do not.  Keep this relationship
 * explicit rather than treating independent recognised hashes as a launch
 * credential.  Source: DMWeb's DM2 data-file notes and the platform payload
 * identities audited from the supplied original media. */
static const DM2_V1_AssetHashPair g_dm2_asset_hash_pairs[] = {
    {"25247ede4dabb6a71e5dabdfbcd5907d", "6caccd7875009e82fe2e28e7f6d6adc0"},
    {"b4d733576ea60c41737f79f212faf528", "6caccd7875009e82fe2e28e7f6d6adc0"},
    {"e52ab5e01715042b16a4dcff02052e5d", "6caccd7875009e82fe2e28e7f6d6adc0"},
    {"027ff3b8ddc2c4c4cdda7ada0b0bc46c", "74c7549f174574201988bf936385841a"},
    {"5cab25f6b975957eae4a203174e7f2a6", "719ae78bc124027806c65491a256827d"},
    {"4bf28b3d84e6799d7686c6aaf96cbf23", "c9c909cb8cc2ed68def20211b8c1caf6"},
    {"1c940ea95703eaea0ecdf84d17e954b9", "719ae78bc124027806c65491a256827d"},
    {"a654ba19e9a6919f46818ecd23d7ea9d", "92f83c251fec69e01c594bc01ce5cd51"},
};

/* PC SONGLIST.DAT, 63 bytes. SHA-256:
 * 401540ad09f7fc85ba80cbaeb3b882fc5ba6a1a29c2db6ab83f6fb6f89bc8f72
 * The MD5 is used solely for the existing recursive asset-discovery API. */
static const char *const g_dm2_songlist_hashes[] = {
    "bd11f8ded337c4aea978d1304b91b8eb",
    NULL
};

/* Mac/Amiga 176-byte music map (CD.DAT or md.dat).
 * Amiga CD.DAT and Mac md.dat use the same 44×4-byte format but
 * differ in content (Amiga references MOD tracks, Mac references HMP). */
static const char *const g_dm2_music_map_hashes[] = {
    "a1692c182344952b6bffcb82e2e2f06e",  /* Mac EN/FR md.dat */
    "941f7d5450d9a6d448b69f1d8f9b59c8",  /* Amiga EN CD.DAT */
    NULL
};

/* FM Towns / Mega CD 40-byte CDDA coordinate trigger CD.DAT.
 * Both platform variants are byte-identical. */
static const char *const g_dm2_cdda_cd_dat_hashes[] = {
    "f09f14379326d7d4544b266790e2f84e",
    NULL
};

/* ── Platform label table ────────────────────────────────────────────── */

static const char *const g_platform_labels[DM2_PLATFORM_COUNT] = {
    [DM2_PLATFORM_PC_EN]       = "PC English",
    [DM2_PLATFORM_PC_FR]       = "PC French",
    [DM2_PLATFORM_PC_JEWEL]    = "PC German/English JewelCase",
    [DM2_PLATFORM_FMTOWNS_JA] = "FM Towns Japanese",
    [DM2_PLATFORM_MAC_EN]      = "Macintosh English",
    [DM2_PLATFORM_MAC_FR]      = "Macintosh French",
    [DM2_PLATFORM_AMIGA_EN]    = "Amiga English",
    [DM2_PLATFORM_MEGACD_JA]   = "Mega CD Japanese",
};

/* ── Path separator ──────────────────────────────────────────────────── */

#if defined(_WIN32)
#define DM2_PATH_SEP '\\'
#else
#define DM2_PATH_SEP '/'
#endif

/* ── MD5 string comparison (case-insensitive) ─────────────────────── */

static int md5_matches(const char *found_hex, const char *expected_hex) {
    size_t i;
    if (!found_hex || !expected_hex) return 0;
    if (strlen(found_hex) != 32 || strlen(expected_hex) != 32) return 0;
    for (i = 0; i < 32; i++) {
        char a = found_hex[i];
        char b = expected_hex[i];
        if (a >= 'A' && a <= 'F') a = a - 'A' + 'a';
        if (b >= 'A' && b <= 'F') b = b - 'A' + 'a';
        if (a != b) return 0;
    }
    return 1;
}

int dm2_v1_boot_asset_hash_pair_supported(const char *graphics_md5,
                                          const char *dungeon_md5) {
    size_t i;

    for (i = 0u;
         i < sizeof(g_dm2_asset_hash_pairs) / sizeof(g_dm2_asset_hash_pairs[0]);
         ++i) {
        if (md5_matches(graphics_md5, g_dm2_asset_hash_pairs[i].graphics_md5) &&
            md5_matches(dungeon_md5, g_dm2_asset_hash_pairs[i].dungeon_md5)) {
            return 1;
        }
    }
    return 0;
}

/* ── File size helper ─────────────────────────────────────────────────── */

static size_t file_size(const char *path) {
    struct stat st;
    uint8_t *bytes = NULL;
    size_t byte_count = 0u;
    if (path && strstr(path, "::") != NULL) {
        if (!asset_read_path_alloc(path, &bytes, &byte_count)) {
            free(bytes);
            return 0u;
        }
        free(bytes);
        return byte_count;
    }
    if (stat(path, &st) != 0) return 0;
    return (size_t)st.st_size;
}

/* ── MD5 hash string from path ───────────────────────────────────────── */

static int path_md5_hex(const char *path, char out_hex[33]) {
    uint8_t *bytes = NULL;
    size_t size = 0u;
    DM2_Md5Ctx ctx;
    FILE *f = fopen(path, "rb");
    if (!f) {
        if (!dm2_v1_boot_read_asset_bytes(path,
                                          32L * 1024L * 1024L,
                                          &bytes,
                                          &size)) {
            return 0;
        }
        dm2_md5_bytes_hex(bytes, size, out_hex);
        free(bytes);
        return 1;
    }
    dm2_md5_init(&ctx);
    unsigned char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
        dm2_md5_update(&ctx, buf, (unsigned int)n);
    }
    fclose(f);
    dm2_md5_final(&ctx, out_hex);
    return 1;
}

/* SKProject SKULLWIN c_gdatfile.cpp:21-24,368-377 and
 * c_savegame.cpp:616-634 bind GDAT and the new dungeon to one medium.
 * Host discovery may rename the payloads, but must retain that owner. */
static int dm2_bind_loose_hash_pair(const char *graphics,
                                    const char *graphics_hash,
                                    char graphics_path[512],
                                    size_t *graphics_size,
                                    char graphics_md5[33],
                                    char dungeon_path[512],
                                    size_t *dungeon_size,
                                    char dungeon_md5[33]) {
    char parent[512];
    size_t pair;
    if (!graphics || strlen(graphics) >= 512u ||
        strstr(graphics, "::") != NULL) return 0;
    if (!FSP_ParentDir(parent, sizeof(parent), graphics)) {
        if (strchr(graphics, '/') || strchr(graphics, '\\')) return 0;
        snprintf(parent, sizeof(parent), ".");
    }
    for (pair = 0u; pair < sizeof(g_dm2_asset_hash_pairs) /
                                  sizeof(g_dm2_asset_hash_pairs[0]); ++pair) {
        const DM2_V1_AssetHashPair *identity = &g_dm2_asset_hash_pairs[pair];
        const char *hashes[2] = {identity->dungeon_md5, NULL};
        char paths[1][ASSET_PATH_MAX];
        char dungeon_parent[512];
        int matched[1] = {0};
        if (!md5_matches(graphics_hash, identity->graphics_md5)) continue;
        /* Ordinary files only, depth zero: a sibling archive or child install
         * is not the selected graphics file's dungeon owner. */
        if (asset_find_all_files_by_md5_list(parent, hashes, paths, matched,
                                              1, 0) <= 0 || !matched[0] ||
            !FSP_ParentDir(dungeon_parent, sizeof(dungeon_parent), paths[0]) ||
            strcmp(parent, dungeon_parent) != 0) continue;
        snprintf(graphics_path, 512, "%s", graphics);
        snprintf(dungeon_path, 512, "%s", paths[0]);
        snprintf(graphics_md5, 33, "%s", identity->graphics_md5);
        snprintf(dungeon_md5, 33, "%s", identity->dungeon_md5);
        if (graphics_size) *graphics_size = file_size(graphics_path);
        if (dungeon_size) *dungeon_size = file_size(dungeon_path);
        return 1;
    }
    return 0;
}

int dm2_v1_boot_find_loose_pair(const char* root, const char* graphics_md5,
                                int max_depth, char graphics_path[512],
                                char dungeon_path[512]) {
    char (*paths)[ASSET_PATH_MAX];
    char found_graphics[512], found_dungeon[512];
    char actual_graphics_md5[33], actual_dungeon_md5[33];
    size_t pair;
    int count;
    int i;
    if (!graphics_path || !dungeon_path) return -1;
    graphics_path[0] = dungeon_path[0] = '\0';
    if (!root || !graphics_md5) return -1;
    for (pair = 0u; pair < sizeof(g_dm2_asset_hash_pairs) /
                                  sizeof(g_dm2_asset_hash_pairs[0]); ++pair) {
        if (md5_matches(graphics_md5, g_dm2_asset_hash_pairs[pair].graphics_md5)) break;
    }
    if (pair == sizeof(g_dm2_asset_hash_pairs) / sizeof(g_dm2_asset_hash_pairs[0])) return 0;
    paths = calloc(256u, sizeof(*paths));
    if (!paths) return -1;
    count = asset_collect_files_by_md5(root, graphics_md5, paths, 256u, max_depth);
    if (count < 0) {
        free(paths);
        return count;
    }
    for (i = 0; i < count; ++i) {
        if (dm2_bind_loose_hash_pair(paths[i], graphics_md5,
                found_graphics, NULL, actual_graphics_md5,
                found_dungeon, NULL, actual_dungeon_md5)) {
            snprintf(graphics_path, 512, "%s", found_graphics);
            snprintf(dungeon_path, 512, "%s", found_dungeon);
            free(paths);
            return 1;
        }
    }
    free(paths);
    return 0;
}

static int dm2_try_hash_scan_root(const char *root,
                                  char graphics_path[512],
                                  size_t *graphics_size,
                                  char graphics_md5[33],
                                  char dungeon_path[512],
                                  size_t *dungeon_size,
                                  char dungeon_md5[33]) {
    char paths[16][ASSET_PATH_MAX];
    int matched[16] = {0};
    int count = 0;
    int i;
    if (!root || !root[0]) return 0;
    while (g_dm2_graphics_hashes[count]) ++count;
    if (count > 16) return 0;
    for (i = 0; i < count; ++i) {
        char selected_graphics[512], selected_dungeon[512];
        int found = dm2_v1_boot_find_loose_pair(root, g_dm2_graphics_hashes[i],
                                                8, selected_graphics,
                                                selected_dungeon);
        if (found < 0) {
            fprintf(stderr, "firestaff: media-discovery-incomplete game=dm2 path=%s reason=%s\n",
                    root, found == -2 ? "candidate-limit" : "allocation");
            return 0;
        }
        if (found == 1 && dm2_bind_loose_hash_pair(selected_graphics,
                g_dm2_graphics_hashes[i], graphics_path, graphics_size,
                graphics_md5, dungeon_path, dungeon_size, dungeon_md5)) return 1;
    }
    /* Preserve generic ZIP-member discovery for existing directory callers.
     * Only members under the exact same virtual directory may form a pair. */
    (void)asset_find_all_by_md5_list(root, g_dm2_graphics_hashes,
                                     paths, matched, count, 8);
    for (i = 0; i < count; ++i) {
        size_t pair;
        const char* slash;
        const char* member;
        const char* next;
        size_t prefix;
        if (!matched[i] || !strstr(paths[i], "::")) continue;
        member = paths[i];
        while ((next = strstr(member, "::")) != NULL) member = next + 2;
        slash = strrchr(member, '/');
        prefix = slash ? (size_t)(slash - paths[i]) + 1u
                       : (size_t)(member - paths[i]);
        for (pair = 0u; pair < sizeof(g_dm2_asset_hash_pairs) /
                                      sizeof(g_dm2_asset_hash_pairs[0]); ++pair) {
            char candidate[ASSET_PATH_MAX];
            const DM2_V1_AssetHashPair* identity = &g_dm2_asset_hash_pairs[pair];
            if (!md5_matches(g_dm2_graphics_hashes[i], identity->graphics_md5) ||
                !asset_find_by_md5(root, identity->dungeon_md5, candidate,
                                    sizeof(candidate), 8) ||
                strncmp(paths[i], candidate, prefix) != 0 ||
                strchr(candidate + prefix, '/') != NULL ||
                strstr(candidate + prefix, "::") != NULL) continue;
            snprintf(graphics_path, 512, "%s", paths[i]);
            snprintf(dungeon_path, 512, "%s", candidate);
            snprintf(graphics_md5, 33, "%s", identity->graphics_md5);
            snprintf(dungeon_md5, 33, "%s", identity->dungeon_md5);
            if (graphics_size) *graphics_size = file_size(graphics_path);
            if (dungeon_size) *dungeon_size = file_size(dungeon_path);
            return 1;
        }
    }
    return 0;
}

static int dm2_scan_known_hash_assets(const char *base,
                                      char graphics_path[512],
                                      size_t *graphics_size,
                                      char graphics_md5[33],
                                      char dungeon_path[512],
                                      size_t *dungeon_size,
                                      char dungeon_md5[33]) {
    char subroot[512];
    const char *subdirs[] = {"dm2", "data", NULL};
    int i;
    int found = 0;

    if (!base || !base[0]) return 0;
    /* Keep the on-disk scan cache open across every subroot attempt.  Without
     * this batch, each dm2_try_hash_scan_root call opens+persists the same
     * cache file, which on external volumes (DM2 install commonly lives on a
     * secondary drive) added hundreds of ms per boot. */
    asset_scan_cache_batch_begin();
    for (i = 0; subdirs[i]; ++i) {
        if (snprintf(subroot, sizeof(subroot), "%s%c%s",
                     base, DM2_PATH_SEP, subdirs[i]) >= (int)sizeof(subroot)) {
            continue;
        }
        if (dm2_try_hash_scan_root(subroot,
                                   graphics_path, graphics_size, graphics_md5,
                                   dungeon_path, dungeon_size, dungeon_md5)) {
            found = 1;
            goto done;
        }
    }
    found = dm2_try_hash_scan_root(base,
                                   graphics_path, graphics_size, graphics_md5,
                                   dungeon_path, dungeon_size, dungeon_md5);
done:
    asset_scan_cache_batch_end();
    return found;
}

static void copy_parent_dir(char dst[512], const char *path) {
    const char *virtual_separator;
    const char *slash;
    const char *backslash;
    size_t n;
    if (!dst) return;
    dst[0] = '\0';
    if (!path || !path[0]) {
        snprintf(dst, 512, ".");
        return;
    }
    /* Archive provenance is deliberately represented as
     * `outer-archive::member`.  The selected outer archive is the actual
     * runtime owner; taking the last slash from the complete provenance used
     * to produce a nonexistent `outer-archive::nested-directory` path for
     * Amiga LZX and FM Towns media.  Preserve the outer archive exactly so
     * M12 and boot keep the same selected edition.  The bytes themselves are
     * still opened only through the RAM-backed media loader.
     *
     * Source ownership: SKProject SKWINSPX/src/v5/skfileop.cpp selects the
     * game medium before GDAT/DUNGEON reads; M12's virtual provenance is the
     * corresponding Firestaff medium receipt. */
    virtual_separator = strstr(path, "::");
    if (virtual_separator) {
        n = (size_t)(virtual_separator - path);
        if (n == 0u || n >= 512u) {
            snprintf(dst, 512, ".");
            return;
        }
        memcpy(dst, path, n);
        dst[n] = '\0';
        return;
    }
    slash = strrchr(path, '/');
    backslash = strrchr(path, '\\');
    if (!slash || (backslash && backslash > slash)) {
        slash = backslash;
    }
    if (!slash) {
        snprintf(dst, 512, ".");
        return;
    }
    n = (size_t)(slash - path);
    if (n >= 512) n = 511;
    memcpy(dst, path, n);
    dst[n] = '\0';
}

/* ── FM Towns disc image loading from ZIP ───────────────────────────── */

static void dm2_v1_boot_load_fmtowns_disc_from_zip_with_image(
    DM2_V1_BootProfile *profile, const char *data_dir,
    uint8_t **reused_image, size_t reused_image_size,
    const uint32_t *reused_track_starts, int reused_track_count,
    int reused_image_is_mapped)
{
    static const char archive_name[] =
        "Dungeon-Master-II-Skullkeep_FM-Towns_JA.zip";
    char zip_path[512];
    char nested_zip_path[512];
    char image_member[512];
    int explicit_zip;
    uint8_t *cue_data = NULL;
    size_t cue_size = 0;
    uint8_t *img_data = NULL;
    size_t img_size = 0;
    uint32_t track_starts[9] = {0};
    int track_count = 0;

    /* DMWeb's animation inventory
     * (http://dmweb.free.fr/community/documentation/file-formats/animations/)
     * identifies these exact HME-242 streams:
     * TITLE has 224 DL layers/five SO events, SWOOSH 18 DL layers, and END
     * is the native exit animation.  Keep the documented identities next to
     * the selected-media reader rather than accepting a filename-compatible
     * host replacement. */
    static const char fmtowns_swoosh_md5[] =
        "ecec4d7ac081b099056531043191b55a";
    static const char fmtowns_title_md5[] =
        "d795bab0b392b61534f64163fbbedc38";
    static const char fmtowns_end_md5[] =
        "b4a6a38657ac3c1857872952a25964d4";

    /* A configured root may be the Firestaff data root or the user's DM2
     * directory itself.  The archive is retained in place and all following
     * extraction is memory-only; neither spelling authorizes a cache or an
     * unpacked copy. */
    if (!profile || !data_dir || !data_dir[0]) return;
    memset(&profile->fmtowns_startup_plan, 0,
           sizeof(profile->fmtowns_startup_plan));
    profile->fmtowns_startup_media_verified = 0;
    profile->fmtowns_animation_media_verified = 0;
    profile->fmtowns_animation_streams_verified = 0;
    profile->fmtowns_swoosh_md5[0] = '\0';
    profile->fmtowns_title_md5[0] = '\0';
    profile->fmtowns_end_md5[0] = '\0';
    memset(&profile->fmtowns_swoosh_stream, 0,
           sizeof(profile->fmtowns_swoosh_stream));
    memset(&profile->fmtowns_title_stream, 0,
           sizeof(profile->fmtowns_title_stream));
    memset(&profile->fmtowns_end_stream, 0,
           sizeof(profile->fmtowns_end_stream));
    memset(&profile->fmtowns_cdda_music, 0,
           sizeof(profile->fmtowns_cdda_music));
    memset(&profile->fmtowns_twanim_p3, 0,
           sizeof(profile->fmtowns_twanim_p3));
    memset(&profile->fmtowns_skull_p3, 0,
           sizeof(profile->fmtowns_skull_p3));
    profile->fmtowns_twanim_md5[0] = '\0';
    profile->fmtowns_skull_md5[0] = '\0';
    profile->fmtowns_skull_mouse_input_anchor_verified = 0;
    profile->fmtowns_skull_mouse_input_table_hash = 0u;
    memset(profile->fmtowns_skull_mouse_input_table, 0,
           sizeof(profile->fmtowns_skull_mouse_input_table));
    /* M12 passes an explicitly selected retail archive verbatim.  Preserve
     * that choice: treating it as a directory would silently fall back to a
     * sibling PC install and change the selected platform. */
    explicit_zip = dm2_v1_media_path_is_zip(data_dir) && FSP_FileExists(data_dir);
    if (explicit_zip) {
        snprintf(zip_path, sizeof(zip_path), "%s", data_dir);
        nested_zip_path[0] = '\0';
    } else {
        snprintf(nested_zip_path, sizeof(nested_zip_path), "%s/dm2/%s",
                 data_dir, archive_name);
        snprintf(zip_path, sizeof(zip_path), "%s/%s", data_dir, archive_name);
    }

    if (reused_image && *reused_image) {
        if (reused_track_count < 3 || !reused_track_starts) return;
        memcpy(track_starts, reused_track_starts, sizeof(track_starts));
        track_count = reused_track_count;
        img_data = *reused_image;
        img_size = reused_image_size;
    } else if (firestaff_zip_extract_by_suffix(zip_path, ".cue",
                                               &cue_data, &cue_size) != 0) {
        /* An explicit file never authorizes a sibling or parent medium. */
        if (explicit_zip) return;
        snprintf(zip_path, sizeof(zip_path), "%s", nested_zip_path);
        if (firestaff_zip_extract_by_suffix(zip_path, ".cue",
                                            &cue_data, &cue_size) != 0) {
            /* A real extracted FM Towns tree is commonly selected as the
             * data directory while its original archive remains beside it
             * (for example an extracted fmtowns_iso directory beside the
             * original ZIP).  Keep the
             * archive as the source owner for CDDA and native startup media;
             * never manufacture a disc image from the loose files. */
            char parent[512];
            copy_parent_dir(parent, data_dir);
            snprintf(zip_path, sizeof(zip_path), "%s/%s", parent,
                     archive_name);
            if (firestaff_zip_extract_by_suffix(zip_path, ".cue",
                                                &cue_data, &cue_size) != 0) {
                return;
            }
        }
    }

    if (!(reused_image && *reused_image)) {
        track_count = fmtowns_cue_parse_track_starts(
            (const char *)cue_data, cue_size, track_starts, 9);
        if (!fmtowns_cue_parse_image_member((const char *)cue_data, cue_size,
                                            image_member, sizeof(image_member))) {
            free(cue_data);
            return;
        }
        free(cue_data);
        if (track_count < 3) return;

        /* The CUE sheet, rather than ZIP member order or a suffix, owns the
         * selected MODE1/2352 image. This keeps a multi-image archive from
         * silently binding another disc while retaining the original bytes. */
        if (firestaff_zip_extract_by_name(zip_path, image_member,
                                          &img_data, &img_size) != 0)
            return;
    }

    strncpy(profile->fmtowns_zip_path, zip_path,
            sizeof(profile->fmtowns_zip_path) - 1);
    profile->fmtowns_disc_image = img_data;
    profile->fmtowns_disc_image_is_mapped =
        reused_image && *reused_image == img_data && reused_image_is_mapped;
    if (reused_image && *reused_image == img_data) *reused_image = NULL;
    profile->fmtowns_disc_image_size = img_size;
    memcpy(profile->fmtowns_cdda_track_starts, track_starts,
           sizeof(profile->fmtowns_cdda_track_starts));
    profile->fmtowns_cdda_track_count = track_count;
    /* Extract game files from the disc image if not already found */
    /* DM2's HME-242 image has its own audited raw-sector ISO reader.
     * Do not route it through the generic FM Towns iterator: that reader is
     * shared with DM1, while this receipt is what establishes the exact DM2
     * DATA/ file identities used below. */
    DM2_V1_FmtownsDiscReceipt probe;
    if (dm2_v1_fmtowns_disc_probe(img_data, img_size, &probe) == 0) {
        const DM2_V1_FmtownsIsoEntry *animation_entries[3] = {
            &probe.swoosh, &probe.title, &probe.end
        };
        const char *animation_md5s[3] = {
            fmtowns_swoosh_md5, fmtowns_title_md5, fmtowns_end_md5
        };
        char *animation_actual_md5s[3] = {
            profile->fmtowns_swoosh_md5, profile->fmtowns_title_md5,
            profile->fmtowns_end_md5
        };
        DM2_V1_FmtownsAnimStreamReceipt *animation_receipts[3] = {
            &profile->fmtowns_swoosh_stream, &profile->fmtowns_title_stream,
            &profile->fmtowns_end_stream
        };
        int animation_index;
        /* HME-242 does not boot straight into SKULL: AUTOEXEC.BAT runs the
         * native TWANIM swoosh and title before SKULL, and again for END.
         * Refuse a partial/synthetic disc instead of presenting its data pair
         * through the PC-DOS static startup route. */
        if (dm2_v1_fmtowns_disc_startup_plan(img_data, img_size, &probe,
                                             &profile->fmtowns_startup_plan) != 0) {
            dm2_v1_boot_release_fmtowns_disc_image(profile);
            profile->fmtowns_zip_path[0] = '\0';
            memset(profile->fmtowns_cdda_track_starts, 0,
                   sizeof(profile->fmtowns_cdda_track_starts));
            profile->fmtowns_cdda_track_count = 0;
            return;
        }
        /* AUTOEXEC runs TWANIM.EXP for all three visible animation stages.
         * Its file name and the stream MD5s alone do not authenticate the
         * native player.  HME-242's original P3 image is 72,184 bytes and
         * must retain its own header/load-image facts before M11 is allowed
         * to decode TITLE/SWOOSH from this selected disc.  The extraction is
         * bounded RAM-only and is released before boot continues. */
        {
            static const char fmtowns_twanim_md5[] =
                "07a5629466e0c941bdc27c78cf8b9941";
            uint8_t *twanim_data = NULL;
            size_t twanim_size = 0u;
            char twanim_md5[33];
            memset(twanim_md5, 0, sizeof(twanim_md5));
            if (dm2_v1_fmtowns_disc_extract_alloc(
                    img_data, img_size, &probe.twanim_exp,
                    &twanim_data, &twanim_size) != 0 ||
                !twanim_data || twanim_size != 72184u) {
                free(twanim_data);
                dm2_v1_boot_release_fmtowns_disc_image(profile);
                profile->fmtowns_zip_path[0] = '\0';
                memset(profile->fmtowns_cdda_track_starts, 0,
                       sizeof(profile->fmtowns_cdda_track_starts));
                profile->fmtowns_cdda_track_count = 0;
                return;
            }
            dm2_md5_bytes_hex(twanim_data, twanim_size, twanim_md5);
            if (!md5_matches(twanim_md5, fmtowns_twanim_md5) ||
                !dm2_v1_boot_parse_fmtowns_p3(
                    twanim_data, twanim_size, &profile->fmtowns_twanim_p3)) {
                free(twanim_data);
                dm2_v1_boot_release_fmtowns_disc_image(profile);
                profile->fmtowns_zip_path[0] = '\0';
                memset(profile->fmtowns_cdda_track_starts, 0,
                       sizeof(profile->fmtowns_cdda_track_starts));
                profile->fmtowns_cdda_track_count = 0;
                memset(&profile->fmtowns_twanim_p3, 0,
                       sizeof(profile->fmtowns_twanim_p3));
                return;
            }
            memcpy(profile->fmtowns_twanim_md5, twanim_md5,
                   sizeof(profile->fmtowns_twanim_md5));
            free(twanim_data);
        }
        for (animation_index = 0; animation_index < 3; ++animation_index) {
            uint8_t *animation_data = NULL;
            size_t animation_size = 0u;
            if (dm2_v1_fmtowns_disc_extract_alloc(
                    img_data, img_size, animation_entries[animation_index],
                    &animation_data, &animation_size) != 0 ||
                !animation_data || animation_size == 0u) {
                free(animation_data);
                break;
            }
            dm2_md5_bytes_hex(animation_data, animation_size,
                              animation_actual_md5s[animation_index]);
            if (!md5_matches(animation_actual_md5s[animation_index],
                             animation_md5s[animation_index]) ||
                !dm2_v1_fmtowns_anim_stream_parse(
                    animation_data, animation_size,
                    animation_receipts[animation_index]) ||
                (animation_index == 0 &&
                 !dm2_v1_fmtowns_anim_stream_is_hme242_swoosh(
                     animation_receipts[animation_index])) ||
                (animation_index == 1 &&
                 !dm2_v1_fmtowns_anim_stream_is_hme242_title(
                     animation_receipts[animation_index])) ||
                (animation_index == 2 &&
                 !dm2_v1_fmtowns_anim_stream_is_hme242_end(
                     animation_receipts[animation_index]))) {
                free(animation_data);
                break;
            }
            free(animation_data);
        }
        if (animation_index != 3) {
            dm2_v1_boot_release_fmtowns_disc_image(profile);
            profile->fmtowns_zip_path[0] = '\0';
            memset(profile->fmtowns_cdda_track_starts, 0,
                   sizeof(profile->fmtowns_cdda_track_starts));
            profile->fmtowns_cdda_track_count = 0;
            profile->fmtowns_swoosh_md5[0] = '\0';
            profile->fmtowns_title_md5[0] = '\0';
            profile->fmtowns_end_md5[0] = '\0';
            memset(&profile->fmtowns_swoosh_stream, 0,
                   sizeof(profile->fmtowns_swoosh_stream));
            memset(&profile->fmtowns_title_stream, 0,
                   sizeof(profile->fmtowns_title_stream));
            memset(&profile->fmtowns_end_stream, 0,
                   sizeof(profile->fmtowns_end_stream));
            memset(&profile->fmtowns_twanim_p3, 0,
                   sizeof(profile->fmtowns_twanim_p3));
            profile->fmtowns_twanim_md5[0] = '\0';
            return;
        }
        /* SKULL.EXP is the native next startup stage after the verified
         * AUTOEXEC/TWANIM sequence.  Require a bounded Phar Lap P3 receipt
         * before keeping the selected disc.  Retain no executable bytes
         * beyond the original IMG and do not claim native menu execution. */
        {
            static const char fmtowns_skull_md5[] =
                "0f4b44d286cbee35924a95e7d75ad7e5";
            uint8_t *skull_data = NULL;
            size_t skull_size = 0u;
            char skull_md5[33];
            memset(skull_md5, 0, sizeof(skull_md5));
            if (dm2_v1_fmtowns_disc_extract_alloc(
                    img_data, img_size, &probe.skull_exp,
                    &skull_data, &skull_size) != 0 ||
                !skull_data || skull_size != 374416u) {
                free(skull_data);
                dm2_v1_boot_release_fmtowns_disc_image(profile);
                profile->fmtowns_zip_path[0] = '\0';
                memset(profile->fmtowns_cdda_track_starts, 0,
                       sizeof(profile->fmtowns_cdda_track_starts));
                profile->fmtowns_cdda_track_count = 0;
                return;
            }
            dm2_md5_bytes_hex(skull_data, skull_size, skull_md5);
            if (!md5_matches(skull_md5, fmtowns_skull_md5) ||
                !dm2_v1_boot_parse_fmtowns_p3(
                    skull_data, skull_size, &profile->fmtowns_skull_p3)) {
                free(skull_data);
                dm2_v1_boot_release_fmtowns_disc_image(profile);
                profile->fmtowns_zip_path[0] = '\0';
                memset(profile->fmtowns_cdda_track_starts, 0,
                       sizeof(profile->fmtowns_cdda_track_starts));
                profile->fmtowns_cdda_track_count = 0;
                return;
            }
            memcpy(profile->fmtowns_skull_md5, skull_md5,
                   sizeof(profile->fmtowns_skull_md5));
            profile->fmtowns_skull_mouse_input_anchor_verified =
                dm2_v1_boot_fmtowns_mouse_input_anchor_present(
                    skull_data, skull_size);
            profile->fmtowns_skull_mouse_input_table_hash =
                dm2_v1_boot_fmtowns_mouse_input_table_hash(
                    skull_data, skull_size,
                    profile->fmtowns_skull_mouse_input_table);
            /* The HMP-to-CDDA table is optional music evidence only.  A
             * malformed table stays silent; it cannot become a source
             * literal or invalidate the independently verified P3 program. */
            (void)dm2_v1_fmtowns_cdda_music_parse(
                skull_data, skull_size, &profile->fmtowns_cdda_music);
            free(skull_data);
        }
        profile->fmtowns_startup_media_verified = 1;
        profile->fmtowns_animation_media_verified = 1;
        profile->fmtowns_animation_streams_verified = 1;
        if (!profile->graphics_path[0]) {
            if (probe.has_graphics_dat) {
                dm2_v1_fmtowns_disc_extract_alloc(img_data, img_size,
                    &probe.graphics_dat,
                    &profile->graphics_mem, &profile->graphics_mem_size);
                if (profile->graphics_mem) {
                    profile->graphics_size = profile->graphics_mem_size;
                    /* The source image is a real CD-ROM container rather
                     * than a loose host file.  Admit its extracted payload
                     * by the same known GRAPHICS.DAT identity used for every
                     * other DM2 platform; otherwise the later common
                     * verification pass incorrectly resets this to PC. */
                    dm2_md5_bytes_hex(profile->graphics_mem,
                                      profile->graphics_mem_size,
                                      profile->graphics_md5);
                    snprintf(profile->graphics_path,
                             sizeof(profile->graphics_path),
                             "%s::DATA/GRAPHICS.DAT", zip_path);
                    profile->platform = DM2_PLATFORM_FMTOWNS_JA;
                    strncpy(profile->platform_label, "FM Towns Japanese",
                            sizeof(profile->platform_label) - 1);
                    strncpy(profile->version_id, "fmtowns-ja",
                            sizeof(profile->version_id) - 1);
                }
            }
        }
        if (!profile->dungeon_path[0]) {
            if (probe.has_dungeon_dat) {
                dm2_v1_fmtowns_disc_extract_alloc(img_data, img_size,
                    &probe.dungeon_dat,
                    &profile->dungeon_mem, &profile->dungeon_mem_size);
                if (profile->dungeon_mem) {
                    profile->dungeon_size = profile->dungeon_mem_size;
                    dm2_md5_bytes_hex(profile->dungeon_mem,
                                      profile->dungeon_mem_size,
                                      profile->dungeon_md5);
                    snprintf(profile->dungeon_path,
                             sizeof(profile->dungeon_path),
                             "%s::DATA/DUNGEON.DAT", zip_path);
                }
            }
        }
        if (!profile->cdda_cd_dat_verified) {
            if (probe.has_cd_dat && probe.cd_dat.size == 40u) {
                uint8_t *cd_data = NULL;
                size_t cd_size = 0;
                if (dm2_v1_fmtowns_disc_extract_alloc(img_data, img_size,
                        &probe.cd_dat,
                        &cd_data, &cd_size) == 0 && cd_size == 40u) {
                    dm2_md5_bytes_hex(cd_data, cd_size,
                                      profile->cdda_cd_dat_md5);
                    if (md5_matches(profile->cdda_cd_dat_md5,
                                    g_dm2_cdda_cd_dat_hashes[0])) {
                        memcpy(profile->cdda_cd_dat_data, cd_data, 40u);
                        profile->cdda_cd_dat_size = 40u;
                        profile->cdda_cd_dat_verified = 1;
                        snprintf(profile->cdda_cd_dat_path,
                                 sizeof(profile->cdda_cd_dat_path),
                                 "%s::CD.DAT", zip_path);
                    } else {
                        profile->cdda_cd_dat_md5[0] = '\0';
                    }
                }
                free(cd_data);
            }
        }
    }
}

/* Accept the original extracted HME-242 members when the user selected the
 * loose tree and no usable raw CD image is present.  This is not a generated
 * startup package: every member is admitted by its retail MD5 and the same
 * bounded P3/animation parsers used by the disc route.  CDDA remains
 * unavailable without the original mixed-mode image, so music still fails
 * closed rather than falling back to host audio. */
static void dm2_v1_boot_load_fmtowns_loose_media(
    DM2_V1_BootProfile *profile, const char *base)
{
    static const char twanim_md5[] = "07a5629466e0c941bdc27c78cf8b9941";
    static const char skull_md5[] = "0f4b44d286cbee35924a95e7d75ad7e5";
    static const char swoosh_md5[] = "ecec4d7ac081b099056531043191b55a";
    static const char title_md5[] = "d795bab0b392b61534f64163fbbedc38";
    static const char end_md5[] = "b4a6a38657ac3c1857872952a25964d4";
    const char *names[] = {"TWANIM.EXP", "SKULL.EXP", "SWOOSH",
                           "TITLE", "END"};
    const char *hashes[] = {twanim_md5, skull_md5, swoosh_md5,
                            title_md5, end_md5};
    uint8_t **bytes[] = {&profile->fmtowns_twanim_bytes,
                         &profile->fmtowns_skull_bytes,
                         &profile->fmtowns_swoosh_bytes,
                         &profile->fmtowns_title_bytes,
                         &profile->fmtowns_end_bytes};
    size_t *sizes[] = {&profile->fmtowns_twanim_byte_count,
                       &profile->fmtowns_skull_byte_count,
                       &profile->fmtowns_swoosh_byte_count,
                       &profile->fmtowns_title_byte_count,
                       &profile->fmtowns_end_byte_count};
    char path[512];
    uint8_t *autoexec = NULL;
    size_t autoexec_size = 0u;
    char actual_md5[33];
    int i;

    if (!profile || !base || !base[0] || profile->fmtowns_disc_image ||
        profile->fmtowns_animation_media_verified) return;

    snprintf(path, sizeof(path), "%s/AUTOEXEC.BAT", base);
    if (!dm2_v1_boot_read_asset_bytes(path, 4096L, &autoexec,
                                      &autoexec_size) || !autoexec ||
        autoexec_size == 0u) {
        free(autoexec);
        return;
    }
    {
        uint8_t *terminated = realloc(autoexec, autoexec_size + 1u);
        if (!terminated) {
            free(autoexec);
            return;
        }
        autoexec = terminated;
        autoexec[autoexec_size] = '\0';
    }
    if (!strstr((const char *)autoexec,
                "\\RUN386 TWANIM SWOOSH +AF +AH +AR") ||
        !strstr((const char *)autoexec,
                "\\RUN386 TWANIM TITLE +AB +AE +AR") ||
        !strstr((const char *)autoexec, "\\RUN386 SKULL") ||
        !strstr((const char *)autoexec,
                "\\RUN386 TWANIM END +AC7 +AR")) {
        free(autoexec);
        return;
    }
    free(autoexec);

    for (i = 0; i < 5; ++i) {
        snprintf(path, sizeof(path), "%s/%s", base, names[i]);
        if (!dm2_v1_boot_read_asset_bytes(path, 512L * 1024L,
                                          bytes[i], sizes[i]) ||
            !*bytes[i] || *sizes[i] == 0u) {
            break;
        }
        dm2_md5_bytes_hex(*bytes[i], *sizes[i], actual_md5);
        if (!md5_matches(actual_md5, hashes[i])) break;
    }
    if (i != 5 || !dm2_v1_boot_parse_fmtowns_p3(
            profile->fmtowns_twanim_bytes,
            profile->fmtowns_twanim_byte_count,
            &profile->fmtowns_twanim_p3) ||
        !dm2_v1_boot_parse_fmtowns_p3(
            profile->fmtowns_skull_bytes,
            profile->fmtowns_skull_byte_count,
            &profile->fmtowns_skull_p3) ||
        !dm2_v1_fmtowns_anim_stream_parse(
            profile->fmtowns_swoosh_bytes,
            profile->fmtowns_swoosh_byte_count,
            &profile->fmtowns_swoosh_stream) ||
        !dm2_v1_fmtowns_anim_stream_parse(
            profile->fmtowns_title_bytes,
            profile->fmtowns_title_byte_count,
            &profile->fmtowns_title_stream) ||
        !dm2_v1_fmtowns_anim_stream_parse(
            profile->fmtowns_end_bytes,
            profile->fmtowns_end_byte_count,
            &profile->fmtowns_end_stream) ||
        !dm2_v1_fmtowns_anim_stream_is_hme242_swoosh(
            &profile->fmtowns_swoosh_stream) ||
        !dm2_v1_fmtowns_anim_stream_is_hme242_title(
            &profile->fmtowns_title_stream) ||
        !dm2_v1_fmtowns_anim_stream_is_hme242_end(
            &profile->fmtowns_end_stream)) {
        for (i = 0; i < 5; ++i) {
            free(*bytes[i]);
            *bytes[i] = NULL;
            *sizes[i] = 0u;
        }
        return;
    }
    snprintf(profile->fmtowns_twanim_md5,
             sizeof(profile->fmtowns_twanim_md5), "%s", twanim_md5);
    snprintf(profile->fmtowns_skull_md5,
             sizeof(profile->fmtowns_skull_md5), "%s", skull_md5);
    profile->fmtowns_skull_mouse_input_anchor_verified =
        dm2_v1_boot_fmtowns_mouse_input_anchor_present(
            profile->fmtowns_skull_bytes, profile->fmtowns_skull_byte_count);
    profile->fmtowns_skull_mouse_input_table_hash =
        dm2_v1_boot_fmtowns_mouse_input_table_hash(
            profile->fmtowns_skull_bytes, profile->fmtowns_skull_byte_count,
            profile->fmtowns_skull_mouse_input_table);
    snprintf(profile->fmtowns_swoosh_md5,
             sizeof(profile->fmtowns_swoosh_md5), "%s", swoosh_md5);
    snprintf(profile->fmtowns_title_md5,
             sizeof(profile->fmtowns_title_md5), "%s", title_md5);
    snprintf(profile->fmtowns_end_md5,
             sizeof(profile->fmtowns_end_md5), "%s", end_md5);
    profile->fmtowns_startup_plan.valid = 1;
    profile->fmtowns_startup_plan.stage_count = 4;
    profile->fmtowns_startup_plan.stages[0] = DM2_FMTOWNS_STARTUP_STAGE_SWOOSH;
    profile->fmtowns_startup_plan.stages[1] = DM2_FMTOWNS_STARTUP_STAGE_TITLE;
    profile->fmtowns_startup_plan.stages[2] = DM2_FMTOWNS_STARTUP_STAGE_SKULL;
    profile->fmtowns_startup_plan.stages[3] = DM2_FMTOWNS_STARTUP_STAGE_END;
    profile->fmtowns_startup_media_verified = 1;
    profile->fmtowns_animation_media_verified = 1;
    profile->fmtowns_animation_streams_verified = 1;
}

static void dm2_v1_boot_load_fmtowns_disc_from_zip(
    DM2_V1_BootProfile *profile, const char *data_dir)
{
    dm2_v1_boot_load_fmtowns_disc_from_zip_with_image(
        profile, data_dir, NULL, 0u, NULL, 0, 0);
}

typedef struct {
    const char *name;
    uint8_t *bytes;
    size_t size;
} DM2_V1_AmigaPartCapture;

static int dm2_v1_boot_capture_amiga_part(const char *name,
                                          const uint8_t *bytes,
                                          size_t size,
                                          void *user_data)
{
    DM2_V1_AmigaPartCapture *capture =
        (DM2_V1_AmigaPartCapture *)user_data;
    if (!capture || !capture->name || !name ||
        strcmp(name, capture->name) != 0 || !bytes || size == 0u) {
        return 0;
    }
    capture->bytes = (uint8_t *)malloc(size);
    if (!capture->bytes) {
        return -1;
    }
    memcpy(capture->bytes, bytes, size);
    capture->size = size;
    return 1;
}

/* The Amiga release's install payload is not a loose directory and must not be
 * unpacked into one.  The original outer archive contains one ZIP per ADF;
 * each OFS volume contributes dm2_arcsplitN to the LZX archive.  Keep that
 * whole transport chain private to boot and retain only the two authenticated
 * runtime buffers.  This is deliberately the same nested-media order used by
 * the real-media LZX receipt, not a filename-shaped fallback. */
static int dm2_v1_boot_extract_amiga_animation(
    const DM2_V1_AmigaLzxArchive *archive, const uint8_t *joined,
    const char *name, const char *expected_md5, uint8_t **out_bytes,
    size_t *out_size, char out_md5[33], DM2_V1_FmtownsAnimStreamReceipt *out_stream)
{
    const DM2_V1_AmigaLzxEntry *entry;

    if (!archive || !joined || !name || !expected_md5 || !out_bytes ||
        !out_size || !out_md5 || !out_stream) return 0;
    *out_bytes = NULL;
    *out_size = 0u;
    memset(out_md5, 0, 33u);
    memset(out_stream, 0, sizeof(*out_stream));
    entry = dm2_v1_amiga_lzx_find(archive, name);
    if (!entry || !dm2_v1_amiga_lzx_extract_entry(archive, joined, entry,
                                                    out_bytes, out_size) ||
        *out_size != entry->uncompressed_size) return 0;
    dm2_md5_bytes_hex(*out_bytes, *out_size, out_md5);
    if (!md5_matches(out_md5, expected_md5) ||
        !dm2_v1_fmtowns_anim_stream_parse(*out_bytes, *out_size, out_stream)) {
        dm2_v1_amiga_lzx_free(*out_bytes);
        *out_bytes = NULL;
        *out_size = 0u;
        memset(out_md5, 0, 33u);
        memset(out_stream, 0, sizeof(*out_stream));
        return 0;
    }
    return 1;
}

/* P41A payloads from the verified Amiga EN installer. The LZX CRC checks
 * extraction integrity; these hashes also identify each original track. */
int dm2_v1_boot_amiga_mod_matches(int track, const uint8_t *bytes, size_t size)
{
    static const char *const hashes[10] = {
        "9c4f0d8a48773d36fc3ac7acd7048df0", "678f1faf0252ba374ce5e22b1891435b",
        "61b69f704d207aab1b1c1d27a55a3c26", "42465eee6f3c71ed584d8f05a699009f",
        "738499768633d87df1e121ebef990642", "3ed3cf04162760f2747860e61bff2c13",
        "d9f26e1296dda62eb205e7e57eab7475", "c6366e2e99ae7a88d2e784ab479cf992",
        "96cb8254b7555a7bd3c59a60cd0891dc", "3bdb2cbe4d1684144ec3c793ebc2ea04"
    };
    static const size_t sizes[10] = {
        75790u, 39408u, 90582u, 48268u, 39452u,
        32174u, 99508u, 41480u, 50532u, 55180u
    };
    char hash[33];
    if (track < 0 || track >= 10 || !bytes || size != sizes[track] ||
        memcmp(bytes, "P41A", 4u) != 0) return 0;
    dm2_md5_bytes_hex(bytes, size, hash);
    return md5_matches(hash, hashes[track]);
}

/* Extract the complete P41A set before publishing any pointers. The caller
 * owns the authenticated install and releases the entries during cleanup. */
static void dm2_v1_boot_load_amiga_mods(
    DM2_V1_BootProfile *profile, const DM2_V1_AmigaLzxArchive *archive,
    const uint8_t *joined)
{
    uint8_t *bytes[10] = {0};
    size_t sizes[10] = {0};
    for (int i = 0; i < 10; ++i) {
        char name[32];
        const DM2_V1_AmigaLzxEntry *entry;
        snprintf(name, sizeof(name), "music/SK%02d.MOD", i);
        entry = dm2_v1_amiga_lzx_find(archive, name);
        if (!entry || !dm2_v1_amiga_lzx_extract_entry(
                archive, joined, entry, &bytes[i], &sizes[i]) ||
            !dm2_v1_boot_amiga_mod_matches(i, bytes[i], sizes[i])) {
            for (int j = 0; j < 10; ++j) dm2_v1_amiga_lzx_free(bytes[j]);
            return;
        }
    }
    for (int i = 0; i < 10; ++i) {
        profile->amiga_mod_bytes[i] = bytes[i];
        profile->amiga_mod_sizes[i] = sizes[i];
    }
    profile->amiga_mods_ready = 1;
}

static int dm2_v1_boot_load_amiga_installer_from_zip(
    DM2_V1_BootProfile *profile, const char *data_dir)
{
    static const char archive_name[] =
        "Dungeon-Master-II-Skullkeep_Amiga_EN.zip";
    char candidates[2][512];
    size_t candidate_index;

    if (!profile || !data_dir || !data_dir[0] ||
        profile->graphics_mem || profile->dungeon_mem) {
        return 0;
    }
    /* A direct archive selection is a valid launcher handoff.  It avoids
     * letting a sibling PC install decide the platform when the user chose
     * the Amiga release explicitly. */
    if (dm2_v1_media_path_is_zip(data_dir) && FSP_FileExists(data_dir)) {
        snprintf(candidates[0], sizeof(candidates[0]), "%s", data_dir);
        candidates[1][0] = '\0';
    } else {
        snprintf(candidates[0], sizeof(candidates[0]), "%s/%s",
                 data_dir, archive_name);
        snprintf(candidates[1], sizeof(candidates[1]), "%s/dm2/%s",
                 data_dir, archive_name);
    }
    for (candidate_index = 0u; candidate_index < 2u; ++candidate_index) {
        DM2_V1_AmigaLzxPart parts[DM2_V1_AMIGA_LZX_PART_COUNT] = {{0}};
        DM2_V1_AmigaLzxArchive archive = {0};
        const DM2_V1_AmigaLzxEntry *graphics_entry = NULL;
        const DM2_V1_AmigaLzxEntry *dungeon_entry = NULL;
        const DM2_V1_AmigaLzxEntry *music_entry = NULL;
        uint8_t *joined = NULL;
        size_t joined_size = 0u;
        uint8_t *graphics = NULL;
        size_t graphics_size = 0u;
        uint8_t *dungeon = NULL;
        size_t dungeon_size = 0u;
        uint8_t *music = NULL;
        size_t music_size = 0u;
        uint8_t *swsh = NULL;
        uint8_t *titl = NULL;
        uint8_t *enda = NULL;
        size_t swsh_size = 0u;
        size_t titl_size = 0u;
        size_t enda_size = 0u;
        char swsh_md5[33];
        char titl_md5[33];
        char enda_md5[33];
        DM2_V1_FmtownsAnimStreamReceipt swsh_stream;
        DM2_V1_FmtownsAnimStreamReceipt titl_stream;
        DM2_V1_FmtownsAnimStreamReceipt enda_stream;
        unsigned int disk;
        int accepted = 0;

        if (!candidates[candidate_index][0] ||
            !FSP_FileExists(candidates[candidate_index])) {
            continue;
        }
        for (disk = 0u; disk < DM2_V1_AMIGA_LZX_PART_COUNT; ++disk) {
            char inner_suffix[128];
            char part_name[32];
            uint8_t *inner = NULL;
            uint8_t *adf = NULL;
            size_t inner_size = 0u;
            size_t adf_size = 0u;
            DM2_V1_AmigaPartCapture capture = {0};
            int visited;

            snprintf(inner_suffix, sizeof(inner_suffix),
                     "(1994)(Interplay)(AGA)(M3)(Disk %u of 6)[HD].zip",
                     disk + 1u);
            snprintf(part_name, sizeof(part_name), "dm2_arcsplit%u", disk + 1u);
            if (firestaff_zip_extract_by_suffix(candidates[candidate_index],
                                                inner_suffix,
                                                &inner, &inner_size) != 0 ||
                firestaff_zip_extract_memory_by_suffix(inner, inner_size,
                                                       ".adf", &adf,
                                                       &adf_size) != 0) {
                free(inner);
                free(adf);
                break;
            }
            capture.name = part_name;
            visited = firestaff_amiga_adf_visit_ofs_files(
                adf, adf_size, dm2_v1_boot_capture_amiga_part, &capture);
            free(inner);
            free(adf);
            if (visited < 0 || !capture.bytes || capture.size == 0u) {
                free(capture.bytes);
                break;
            }
            parts[disk].bytes = capture.bytes;
            parts[disk].size = capture.size;
        }
        if (disk == DM2_V1_AMIGA_LZX_PART_COUNT &&
            dm2_v1_amiga_lzx_join_parts(parts, &joined, &joined_size) &&
            dm2_v1_amiga_lzx_parse(&archive, joined, joined_size) &&
            dm2_v1_amiga_lzx_has_install_payload(&archive)) {
            graphics_entry = dm2_v1_amiga_lzx_find(&archive, "GRAPHICS.DAT");
            dungeon_entry = dm2_v1_amiga_lzx_find(&archive, "DUNGEON.DAT");
            music_entry = dm2_v1_amiga_lzx_find(&archive, "CD.DAT");
            if (graphics_entry && dungeon_entry &&
                dm2_v1_amiga_lzx_extract_entry(&archive, joined, graphics_entry,
                                                &graphics, &graphics_size) &&
                dm2_v1_amiga_lzx_extract_entry(&archive, joined, dungeon_entry,
                                                &dungeon, &dungeon_size)) {
                char graphics_md5[33];
                char dungeon_md5[33];
                dm2_md5_bytes_hex(graphics, graphics_size, graphics_md5);
                dm2_md5_bytes_hex(dungeon, dungeon_size, dungeon_md5);
                accepted = dm2_v1_boot_asset_hash_pair_supported(
                    graphics_md5, dungeon_md5) &&
                    md5_matches(graphics_md5,
                                "1c940ea95703eaea0ecdf84d17e954b9") &&
                    md5_matches(dungeon_md5,
                                "719ae78bc124027806c65491a256827d");
                if (accepted && music_entry &&
                    dm2_v1_amiga_lzx_extract_entry(&archive, joined, music_entry,
                                                    &music, &music_size) &&
                    music_size == sizeof(profile->music_map_data)) {
                    char music_md5[33];
                    dm2_md5_bytes_hex(music, music_size, music_md5);
                    if (md5_matches(music_md5, g_dm2_music_map_hashes[1])) {
                        memcpy(profile->music_map_data, music, music_size);
                        profile->music_map_size = music_size;
                        profile->music_map_verified = 1;
                        snprintf(profile->music_map_md5,
                                 sizeof(profile->music_map_md5), "%s", music_md5);
                        snprintf(profile->music_map_path,
                                 sizeof(profile->music_map_path),
                                 "%s::DM2_archive.LZX/CD.DAT",
                                 candidates[candidate_index]);
                    }
                }
                accepted = accepted &&
                    dm2_v1_boot_extract_amiga_animation(
                        &archive, joined, "SWSH.DAT",
                        "abca5430912a5c2d3d35dd8142740c72", &swsh, &swsh_size,
                        swsh_md5, &swsh_stream) &&
                    dm2_v1_boot_extract_amiga_animation(
                        &archive, joined, "TITL.DAT",
                        "f023fd370ab1594eeca5b139a244b063", &titl, &titl_size,
                        titl_md5, &titl_stream) &&
                    dm2_v1_boot_extract_amiga_animation(
                        &archive, joined, "ENDA.DAT",
                        "7f7fc31c4a1f41b8b2afa81953823ff1", &enda, &enda_size,
                        enda_md5, &enda_stream);
                if (accepted && profile->music_map_verified)
                    dm2_v1_boot_load_amiga_mods(profile, &archive, joined);
            }
        }
        dm2_v1_amiga_lzx_free(joined);
        dm2_v1_amiga_lzx_free(music);
        for (disk = 0u; disk < DM2_V1_AMIGA_LZX_PART_COUNT; ++disk) {
            free((void *)parts[disk].bytes);
        }
        if (!accepted) {
            dm2_v1_amiga_lzx_free(graphics);
            dm2_v1_amiga_lzx_free(dungeon);
            dm2_v1_amiga_lzx_free(swsh);
            dm2_v1_amiga_lzx_free(titl);
            dm2_v1_amiga_lzx_free(enda);
            continue;
        }
        profile->graphics_mem = graphics;
        profile->graphics_mem_size = graphics_size;
        profile->dungeon_mem = dungeon;
        profile->dungeon_mem_size = dungeon_size;
        profile->amiga_swsh_bytes = swsh;
        profile->amiga_swsh_byte_count = swsh_size;
        profile->amiga_titl_bytes = titl;
        profile->amiga_titl_byte_count = titl_size;
        profile->amiga_enda_bytes = enda;
        profile->amiga_enda_byte_count = enda_size;
        snprintf(profile->amiga_swsh_md5, sizeof(profile->amiga_swsh_md5), "%s", swsh_md5);
        snprintf(profile->amiga_titl_md5, sizeof(profile->amiga_titl_md5), "%s", titl_md5);
        snprintf(profile->amiga_enda_md5, sizeof(profile->amiga_enda_md5), "%s", enda_md5);
        profile->amiga_swsh_stream = swsh_stream;
        profile->amiga_titl_stream = titl_stream;
        profile->amiga_enda_stream = enda_stream;
        profile->amiga_animation_media_verified = 1;
        profile->graphics_size = graphics_size;
        profile->dungeon_size = dungeon_size;
        dm2_md5_bytes_hex(graphics, graphics_size, profile->graphics_md5);
        dm2_md5_bytes_hex(dungeon, dungeon_size, profile->dungeon_md5);
        snprintf(profile->graphics_path, sizeof(profile->graphics_path),
                 "%s::DM2_archive.LZX/GRAPHICS.DAT", candidates[candidate_index]);
        snprintf(profile->dungeon_path, sizeof(profile->dungeon_path),
                 "%s::DM2_archive.LZX/DUNGEON.DAT", candidates[candidate_index]);
        return 1;
    }
    return 0;
}

/* An extracted original Amiga install keeps these three startup streams
 * beside GRAPHICS.DAT. Give M11 ownership only when every file matches its
 * authenticated installer payload and parses as the original AN stream.
 * This reads the user-owned files into bounded RAM; it does not materialize
 * or synthesize game data. The AN file framing follows DMWeb's animation
 * format reference (docs/DMWEB_REFERENCE.md:74); frame decoding follows
 * SKWIN/SkWinCore.cpp::ANIM_DECODE_IMG1 (line 1110; symbol audit at
 * docs/reference/audits/SKPROJECT_DM2_NAMED_SYMBOL_AUDIT.tsv:1301). */
static int dm2_v1_boot_load_amiga_loose_animation_media(
    DM2_V1_BootProfile *profile, const char *data_root)
{
    static const char *const names[3] = {
        "SWSH.DAT", "TITL.DAT", "ENDA.DAT"
    };
    static const char *const expected_md5[3] = {
        "abca5430912a5c2d3d35dd8142740c72",
        "f023fd370ab1594eeca5b139a244b063",
        "7f7fc31c4a1f41b8b2afa81953823ff1"
    };
    uint8_t *bytes[3] = {NULL, NULL, NULL};
    size_t sizes[3] = {0u, 0u, 0u};
    char hashes[3][33] = {{0}};
    DM2_V1_FmtownsAnimStreamReceipt streams[3];
    unsigned int index;

    if (!profile || !data_root || !data_root[0]) return 0;
    memset(streams, 0, sizeof(streams));
    for (index = 0u; index < 3u; ++index) {
        char path[1024];
        if (snprintf(path, sizeof(path), "%s%c%s", data_root,
                     DM2_PATH_SEP, names[index]) >= (int)sizeof(path) ||
            !dm2_v1_boot_read_asset_bytes(path, 1024L * 1024L,
                                          &bytes[index], &sizes[index])) {
            goto reject;
        }
        dm2_md5_bytes_hex(bytes[index], sizes[index], hashes[index]);
        if (!md5_matches(hashes[index], expected_md5[index]) ||
            !dm2_v1_fmtowns_anim_stream_parse(bytes[index], sizes[index],
                                              &streams[index])) {
            goto reject;
        }
    }

    profile->amiga_swsh_bytes = bytes[0];
    profile->amiga_swsh_byte_count = sizes[0];
    profile->amiga_titl_bytes = bytes[1];
    profile->amiga_titl_byte_count = sizes[1];
    profile->amiga_enda_bytes = bytes[2];
    profile->amiga_enda_byte_count = sizes[2];
    snprintf(profile->amiga_swsh_md5, sizeof(profile->amiga_swsh_md5),
             "%s", hashes[0]);
    snprintf(profile->amiga_titl_md5, sizeof(profile->amiga_titl_md5),
             "%s", hashes[1]);
    snprintf(profile->amiga_enda_md5, sizeof(profile->amiga_enda_md5),
             "%s", hashes[2]);
    profile->amiga_swsh_stream = streams[0];
    profile->amiga_titl_stream = streams[1];
    profile->amiga_enda_stream = streams[2];
    profile->amiga_animation_media_verified = 1;
    return 1;

reject:
    for (index = 0u; index < 3u; ++index) free(bytes[index]);
    return 0;
}

/* ── Scan and verify DM2 assets ─────────────────────────────────────── */

/* The retail PC release is commonly preserved as one ZIP with its DATA
 * directory intact.  It is a selected medium in its own right: read just
 * the two authenticated runtime members into the profile, rather than
 * unpacking them beside another edition or allowing a sibling CD to win the
 * recursive scan. */
static int dm2_v1_boot_load_pc_dos_archive(DM2_V1_BootProfile *profile,
                                            const char *archive_path)
{
    static const char dungeon_md5[] = "6caccd7875009e82fe2e28e7f6d6adc0";
    uint8_t *graphics = NULL;
    uint8_t *dungeon = NULL;
    size_t graphics_size = 0u;
    size_t dungeon_size = 0u;
    char actual_md5[33];
    char graphics_actual_md5[33];
    char graphics_virtual_path[sizeof(profile->graphics_path)];
    char dungeon_virtual_path[sizeof(profile->dungeon_path)];

    if (!profile || !archive_path || !FSP_FileExists(archive_path) ||
        !dm2_v1_media_path_is_zip(archive_path)) {
        return 0;
    }
    /* Keep the selected archive as the media owner.  The generic ZIP helper
     * is useful for name discovery, but this boot boundary needs the exact
     * DATA members already recorded by M12.  Reading those virtual paths
     * also handles the retail archive's data-descriptor layout through the
     * common in-memory container reader, so a nearby FM Towns archive can
     * never replace an explicitly selected DOS package after a read error. */
    if (snprintf(graphics_virtual_path, sizeof(graphics_virtual_path),
                 "%s::data/graphics.dat", archive_path) >=
            (int)sizeof(graphics_virtual_path) ||
        snprintf(dungeon_virtual_path, sizeof(dungeon_virtual_path),
                 "%s::data/dungeon.dat", archive_path) >=
            (int)sizeof(dungeon_virtual_path) ||
        !asset_read_virtual_path_alloc(graphics_virtual_path,
                                       &graphics, &graphics_size) ||
        !asset_read_virtual_path_alloc(dungeon_virtual_path,
                                       &dungeon, &dungeon_size) ||
        !graphics || !dungeon || graphics_size == 0u || dungeon_size == 0u ||
        graphics_size > 64u * 1024u * 1024u ||
        dungeon_size > 10u * 1024u * 1024u) {
        free(graphics);
        free(dungeon);
        return 0;
    }
    dm2_md5_bytes_hex(graphics, graphics_size, actual_md5);
    /* The three DOS retail localisations share the same DUNGEON.DAT but
     * carry language-specific GRAPHICS.DAT data.  Admit only one of the
     * registered PC pairs; do not reduce a direct French/German ZIP to the
     * English hash just because the archive transport is shared. */
    if (!dm2_v1_boot_asset_hash_pair_supported(actual_md5, dungeon_md5) ||
        (!md5_matches(actual_md5, "25247ede4dabb6a71e5dabdfbcd5907d") &&
         !md5_matches(actual_md5, "b4d733576ea60c41737f79f212faf528") &&
         !md5_matches(actual_md5, "e52ab5e01715042b16a4dcff02052e5d"))) {
        free(graphics);
        free(dungeon);
        return 0;
    }
    snprintf(graphics_actual_md5, sizeof(graphics_actual_md5), "%s",
             actual_md5);
    dm2_md5_bytes_hex(dungeon, dungeon_size, actual_md5);
    if (!md5_matches(actual_md5, dungeon_md5)) {
        free(graphics);
        free(dungeon);
        return 0;
    }
    profile->graphics_mem = graphics;
    profile->graphics_mem_size = graphics_size;
    profile->dungeon_mem = dungeon;
    profile->dungeon_mem_size = dungeon_size;
    profile->graphics_size = graphics_size;
    profile->dungeon_size = dungeon_size;
    snprintf(profile->graphics_md5, sizeof(profile->graphics_md5), "%s",
             graphics_actual_md5);
    snprintf(profile->dungeon_md5, sizeof(profile->dungeon_md5), "%s",
             dungeon_md5);
    snprintf(profile->graphics_path, sizeof(profile->graphics_path),
             "%s::data/graphics.dat", archive_path);
    snprintf(profile->dungeon_path, sizeof(profile->dungeon_path),
             "%s::data/dungeon.dat", archive_path);
    return 1;
}

/* Read a ZIP's cue-owned data image once for the Mac HFS and FM Towns
 * readers. The cue sheet remains authoritative for both the selected image
 * and track starts; this only shares the decoded original bytes in memory. */
static int dm2_v1_boot_read_explicit_zip_cue_image(
    const char *archive, uint8_t **out_image, size_t *out_image_size,
    uint32_t out_track_starts[9], int *out_track_count,
    DM2_V1_BootScanProgressFn progressFn, void* progressUserData)
{
    uint8_t *cue = NULL;
    size_t cue_size = 0u;
    char image_member[512];

    if (!archive || !out_image || !out_image_size || !out_track_starts ||
        !out_track_count) return 0;
    *out_image = NULL;
    *out_image_size = 0u;
    *out_track_count = 0;
    memset(out_track_starts, 0, 9u * sizeof(out_track_starts[0]));
    if (firestaff_zip_extract_by_suffix(archive, ".cue", &cue,
                                        &cue_size) != 0) {
        free(cue);
        return 0;
    }
    *out_track_count = fmtowns_cue_parse_track_starts(
        (const char *)cue, cue_size, out_track_starts, 9);
    if (!fmtowns_cue_parse_image_member((const char *)cue, cue_size,
                                        image_member, sizeof(image_member))) {
        free(cue);
        return 0;
    }
    free(cue);
    {
        int extractResult =
            firestaff_zip_extract_by_name_mapped_with_progress(
                archive, image_member, out_image, out_image_size,
                progressFn, progressUserData);
        if (extractResult != 0) {
            firestaff_zip_free_mapped(*out_image, *out_image_size);
            *out_image = NULL;
            *out_image_size = 0u;
            return extractResult == -2 ? -2 : 0;
        }
    }
    if (!*out_image || *out_image_size == 0u) {
        firestaff_zip_free_mapped(*out_image, *out_image_size);
        *out_image = NULL;
        *out_image_size = 0u;
        return 0;
    }
    return 1;
}

/* Every reader receives the same explicit archive. Failed readers may own
 * partial disc/movie buffers, so release them before trying another format.
 * Platform identity is the authenticated DAT pair, never the outer name. */
static int dm2_v1_boot_load_explicit_zip(DM2_V1_BootProfile *profile,
                                         const char *archive,
                                         DM2_V1_BootScanProgressFn progressFn,
                                         void* progressUserData)
{
    char save_root[sizeof(profile->save_root)];
    uint8_t *cue_image = NULL;
    size_t cue_image_size = 0u;
    uint32_t cue_track_starts[9] = {0};
    int cue_track_count = 0;
    int cue_image_loaded = 0;
    int reader;
    memcpy(save_root, profile->save_root, sizeof(save_root));
    for (reader = 0; reader < 4; ++reader) {
        int reader_family;
        switch (reader) {
            case 0: (void)dm2_v1_boot_load_pc_dos_archive(profile, archive); break;
            case 1:
                cue_image_loaded = dm2_v1_boot_read_explicit_zip_cue_image(
                    archive, &cue_image, &cue_image_size, cue_track_starts,
                    &cue_track_count, progressFn, progressUserData);
                if (cue_image_loaded == -2) {
                    firestaff_zip_free_mapped(cue_image, cue_image_size);
                    dm2_v1_boot_cleanup(profile);
                    dm2_v1_boot_profile_init(profile);
                    memcpy(profile->save_root, save_root, sizeof(save_root));
                    return -2;
                }
                if (cue_image_loaded) {
                    (void)dm2_v1_boot_load_mac_zip_with_image(
                        profile, archive, cue_image, cue_image_size);
                } else {
                    (void)dm2_v1_boot_load_mac_zip(profile, archive);
                }
                break;
            case 2:
                if (cue_image_loaded) {
                    dm2_v1_boot_load_fmtowns_disc_from_zip_with_image(
                        profile, archive, &cue_image, cue_image_size,
                        cue_track_starts, cue_track_count, 1);
                } else {
                    dm2_v1_boot_load_fmtowns_disc_from_zip(profile, archive);
                }
                break;
            case 3: (void)dm2_v1_boot_load_amiga_installer_from_zip(profile, archive); break;
        }
        /* A recognised pair from another platform is not authority for this
         * transport reader. In particular, Mega CD pairs remain excluded. */
        reader_family = reader == 0
            ? (md5_matches(profile->graphics_md5, "25247ede4dabb6a71e5dabdfbcd5907d") ||
               md5_matches(profile->graphics_md5, "b4d733576ea60c41737f79f212faf528") ||
               md5_matches(profile->graphics_md5, "e52ab5e01715042b16a4dcff02052e5d"))
            : reader == 1
                ? (md5_matches(profile->graphics_md5, "5cab25f6b975957eae4a203174e7f2a6") ||
                   md5_matches(profile->graphics_md5, "4bf28b3d84e6799d7686c6aaf96cbf23"))
                : reader == 2
                    ? md5_matches(profile->graphics_md5, "027ff3b8ddc2c4c4cdda7ada0b0bc46c")
                    : md5_matches(profile->graphics_md5, "1c940ea95703eaea0ecdf84d17e954b9");
        if (reader_family && profile->graphics_path[0] && profile->dungeon_path[0] &&
            dm2_v1_boot_asset_hash_pair_supported(profile->graphics_md5,
                                                  profile->dungeon_md5)) {
            firestaff_zip_free_mapped(cue_image, cue_image_size);
            return 1;
        }
        dm2_v1_boot_cleanup(profile);
        dm2_v1_boot_profile_init(profile);
        memcpy(profile->save_root, save_root, sizeof(save_root));
    }
    firestaff_zip_free_mapped(cue_image, cue_image_size);
    return 0;
}

/* GRAPHICS.DAT lives one directory below the install's own files. */
static int dm2_v1_boot_dos_install_root(const DM2_V1_BootProfile *profile,
                                        char *out, size_t out_size)
{
    const char *virtual_member = strstr(profile->asset_root, "::");
    if (virtual_member) {
        const size_t length = (size_t)(virtual_member - profile->asset_root);
        if (length == 0u || length >= out_size) return 0;
        memcpy(out, profile->asset_root, length);
        out[length] = '\0';
    } else if (FSP_FileExists(profile->asset_root) &&
               dm2_v1_media_path_is_zip(profile->asset_root)) {
        snprintf(out, out_size, "%s", profile->asset_root);
    } else {
        copy_parent_dir(out, profile->asset_root);
    }
    return 1;
}

static int dm2_v1_boot_dos_edition(const DM2_V1_BootProfile *profile)
{
    return profile->platform == DM2_PLATFORM_PC_FR ? DM2_V1_DOS_EDITION_FRENCH
        : profile->platform == DM2_PLATFORM_PC_JEWEL
            ? DM2_V1_DOS_EDITION_JEWEL : DM2_V1_DOS_EDITION_ENGLISH;
}

int dm2_v1_boot_load_dos_end_mve(const DM2_V1_BootProfile *profile,
                                 uint8_t **out_bytes, size_t *out_byte_count)
{
    char root[sizeof(profile->asset_root)];
    if (out_bytes) *out_bytes = NULL;
    if (out_byte_count) *out_byte_count = 0u;
    if (!profile ||
        (profile->platform != DM2_PLATFORM_PC_EN &&
         profile->platform != DM2_PLATFORM_PC_FR &&
         profile->platform != DM2_PLATFORM_PC_JEWEL) ||
        !profile->dos_startup_media_verified ||
        !dm2_v1_boot_dos_install_root(profile, root, sizeof(root)))
        return 0;
    return dm2_v1_dos_startup_media_load_end_verified(
        root, &profile->dos_startup_media, out_bytes, out_byte_count);
}

int dm2_v1_boot_scan_assets_with_progress(
    DM2_V1_BootProfile *profile, const char *data_dir,
    DM2_V1_BootScanProgressFn progressFn, void* progressUserData) {
    char path[512];
    char save_root[sizeof(profile->save_root)];
    int explicit_zip;
    int explicit_loose;
    (void)path;
    const char *base = data_dir ? data_dir : ".";

    explicit_zip = dm2_v1_media_path_is_zip(base) && FSP_FileExists(base);
    explicit_loose = !explicit_zip && FSP_FileExists(base);

    if (!profile) return -1;
    /* A rescan selects a new user-owned medium.  No parsed world, mounted
     * archive payload, animation stream, MVE owner or source singleton may
     * survive it: otherwise a failed or cross-platform rescan can mix old
     * RAM bytes with new provenance paths.  Preserve only the configured
     * save namespace; it is host configuration, not game media. */
    memcpy(save_root, profile->save_root, sizeof(save_root));
    dm2_v1_boot_cleanup(profile);
    dm2_v1_boot_profile_init(profile);
    memcpy(profile->save_root, save_root, sizeof(profile->save_root));

    /* An explicitly selected unsupported archive must not launch a sibling
     * supported medium through the generic discovery fallbacks below. */
    if (strstr(base, "Dungeon-Master-II-Skullkeep_PC-9821_JA.zip") != NULL) {
        return -1;
    }

    /* Source-lock: SKULL.ASM T560 owns the DM2 data load. Firestaff
     * discovers user-supplied files by hash first so launch does not
     * depend on PC install names or directory layout. */
    if (explicit_zip) {
        int loadResult = dm2_v1_boot_load_explicit_zip(
            profile, base, progressFn, progressUserData);
        if (loadResult == -2) return -2;
        if (!loadResult) return -1;
    } else if (explicit_loose) {
        char selected_md5[33];
        if (!asset_file_md5_hex(base, selected_md5) ||
            !dm2_bind_loose_hash_pair(base, selected_md5,
                profile->graphics_path, &profile->graphics_size,
                profile->graphics_md5, profile->dungeon_path,
                &profile->dungeon_size, profile->dungeon_md5)) return -1;
    } else {
        (void)dm2_scan_known_hash_assets(base,
                                         profile->graphics_path,
                                         &profile->graphics_size,
                                         profile->graphics_md5,
                                         profile->dungeon_path,
                                         &profile->dungeon_size,
                                         profile->dungeon_md5);
    }

    /* Some extracted FM Towns trees use an uppercase DATA directory and
     * mixed-case file names.  The recursive hash cache is intentionally
     * conservative about that spelling; once GRAPHICS.DAT has selected the
     * platform, probe only its own sibling DUNGEON.DAT and admit it by the
     * platform-paired retail hash.  This keeps the source pair bound without
     * falling through to a filename-only or cross-edition match. */
    if (profile->graphics_path[0] && !profile->dungeon_path[0]) {
        char graphics_dir[512];
        char sibling[512];
        const char *expected = NULL;
        if (md5_matches(profile->graphics_md5,
                        "027ff3b8ddc2c4c4cdda7ada0b0bc46c")) {
            expected = "74c7549f174574201988bf936385841a";
        }
        copy_parent_dir(graphics_dir, profile->graphics_path);
        if (expected && snprintf(sibling, sizeof(sibling),
                                 "%s/DUNGEON.DAT", graphics_dir) <
                         (int)sizeof(sibling) &&
            path_md5_hex(sibling, profile->dungeon_md5) &&
            md5_matches(profile->dungeon_md5, expected)) {
            snprintf(profile->dungeon_path, sizeof(profile->dungeon_path),
                     "%s", sibling);
            profile->dungeon_size = file_size(sibling);
        }
    }

    /* An explicitly selected Amiga installer must win before the generic
     * sibling-archive probes. Otherwise a nearby FM Towns ZIP can hijack the
     * launch and make the caller appear to have selected the wrong platform. */
    /* A selected Macintosh ZIP also has a CUE sheet.  Probe its HFS owner
     * before the generic disc-image route, otherwise the MODE1 track can be
     * mistaken for FM Towns merely because the container carries a cue. */
    if (!explicit_zip &&
        (!profile->graphics_path[0] || !profile->dungeon_path[0])) {
        (void)dm2_v1_boot_load_mac_zip(profile, base);
    }
    /* If no loose files found, try FM Towns disc image in ZIP */
    if (!explicit_zip &&
        (!profile->graphics_path[0] || !profile->dungeon_path[0])) {
        dm2_v1_boot_load_fmtowns_disc_from_zip(profile, base);
    }
    if (!explicit_zip &&
        (!profile->graphics_path[0] || !profile->dungeon_path[0])) {
        (void)dm2_v1_boot_load_amiga_installer_from_zip(profile, base);
    }

    /* Determine if using DM2-specific filenames */
    profile->use_dm2_filenames =
        (strstr(profile->graphics_path, "DM2GRAPHICS") != NULL ||
         strstr(profile->graphics_path, "dm2graphics") != NULL ||
         strstr(profile->dungeon_path, "DM2DUNGEON") != NULL ||
         strstr(profile->dungeon_path, "dm2dungeon") != NULL) ? 1 : 0;

    /* Verify against known hashes */
    profile->assets_verified = 0;
    profile->assets_verified = dm2_v1_boot_asset_hash_pair_supported(
        profile->graphics_md5, profile->dungeon_md5);

    /* Detect platform */
    profile->platform = DM2_PLATFORM_PC_EN;
    if (profile->graphics_md5[0]) {
        if (md5_matches(profile->graphics_md5, "b4d733576ea60c41737f79f212faf528")) {
            profile->platform = DM2_PLATFORM_PC_FR;
        } else if (md5_matches(profile->graphics_md5, "e52ab5e01715042b16a4dcff02052e5d")) {
            profile->platform = DM2_PLATFORM_PC_JEWEL;
        } else if (md5_matches(profile->graphics_md5, "027ff3b8ddc2c4c4cdda7ada0b0bc46c")) {
            profile->platform = DM2_PLATFORM_FMTOWNS_JA;
        } else if (md5_matches(profile->graphics_md5, "5cab25f6b975957eae4a203174e7f2a6") ||
                   md5_matches(profile->graphics_md5, "4bf28b3d84e6799d7686c6aaf96cbf23")) {
            profile->platform = DM2_PLATFORM_MAC_EN;
        } else if (md5_matches(profile->graphics_md5, "1c940ea95703eaea0ecdf84d17e954b9")) {
            profile->platform = DM2_PLATFORM_AMIGA_EN;
        } else if (md5_matches(profile->graphics_md5, "a654ba19e9a6919f46818ecd23d7ea9d")) {
            profile->platform = DM2_PLATFORM_MEGACD_JA;
        }
    }

    /* Loose FM Towns files are authentic and useful for the data owner, but
     * the original startup/CDDA owner is the selected HME-242 medium.  When
     * the archive is next to an extracted tree, bind that real archive now
     * that the graphics hash has identified the platform. */
    if (profile->platform == DM2_PLATFORM_FMTOWNS_JA &&
        !profile->fmtowns_disc_image) {
        dm2_v1_boot_load_fmtowns_disc_from_zip(profile, base);
        if (!profile->fmtowns_disc_image) {
            dm2_v1_boot_load_fmtowns_loose_media(profile, base);
        }
    }

    strncpy(profile->platform_label,
            g_platform_labels[profile->platform],
            sizeof(profile->platform_label) - 1);
    profile->platform_label[sizeof(profile->platform_label) - 1] = '\0';

    /* Set version id */
    switch (profile->platform) {
        case DM2_PLATFORM_PC_EN:    strncpy(profile->version_id, "pc-en",   sizeof(profile->version_id) - 1); break;
        case DM2_PLATFORM_PC_FR:    strncpy(profile->version_id, "pc-fr",   sizeof(profile->version_id) - 1); break;
        case DM2_PLATFORM_PC_JEWEL:   strncpy(profile->version_id, "pc-jewel",    sizeof(profile->version_id) - 1); break;
        case DM2_PLATFORM_FMTOWNS_JA: strncpy(profile->version_id, "fmtowns-ja", sizeof(profile->version_id) - 1); break;
        case DM2_PLATFORM_MAC_EN:      strncpy(profile->version_id, "mac-en-retail", sizeof(profile->version_id) - 1); break;
        case DM2_PLATFORM_MAC_FR:      strncpy(profile->version_id, "mac-fr",      sizeof(profile->version_id) - 1); break;
        case DM2_PLATFORM_AMIGA_EN:    strncpy(profile->version_id, "amiga-en",    sizeof(profile->version_id) - 1); break;
        case DM2_PLATFORM_MEGACD_JA:   strncpy(profile->version_id, "megacd-ja",   sizeof(profile->version_id) - 1); break;
        default:                       strncpy(profile->version_id, "unknown",     sizeof(profile->version_id) - 1); break;
    }

    /* Build asset root from the actual resolved file location.  The
     * canonical user staging can be either <root>/dm2/ or an extracted
     * DOS install where the real files live in <root>/data/.  SKULL.ASM
     * T560 owns the DUNGEON.DAT load; this helper only normalizes the
     * Firestaff launch path before that parser runs. */
    if (explicit_zip) {
        snprintf(profile->asset_root, sizeof(profile->asset_root), "%s", base);
    } else if (profile->dungeon_path[0]) {
        copy_parent_dir(profile->asset_root, profile->dungeon_path);
    } else if (profile->graphics_path[0]) {
        copy_parent_dir(profile->asset_root, profile->graphics_path);
    } else {
        snprintf(profile->asset_root, sizeof(profile->asset_root),
                 "%s%cdm2", base, DM2_PATH_SEP);
    }

    /* A user may keep the original DATA directory behind a symlink (the
     * default Firestaff staging does this for an extracted DOS install).
     * M12 resolves the matched loose-file owner to its physical directory,
     * so boot must use that same owner before opening companion media.  Do
     * this only after the GRAPHICS/DUNGEON hash pair has selected the source;
     * resolving a path neither admits nor materializes any replacement data.
     * SKULL.ASM T560 owns the subsequent DUNGEON.DAT read. */
    /* A virtual member resolves to its selected outer archive above.  Keep
     * that user-selected archive spelling as the runtime ownership receipt:
     * resolving a symlink here would silently substitute the staging target
     * and make the boot profile disagree with M12's selected medium.  Loose
     * assets, in contrast, have a directory root and may still be resolved
     * for companion-file lookup. */
    if (!strstr(profile->asset_root, "::") &&
        !FSP_FileExists(profile->asset_root)) {
        char physical_asset_root[sizeof(profile->asset_root)];
        if (FSP_ResolvePhysicalPath(physical_asset_root,
                                    sizeof(physical_asset_root),
                                    profile->asset_root)) {
            snprintf(profile->asset_root, sizeof(profile->asset_root), "%s",
                     physical_asset_root);
        }
    }

    /* Extracted Amiga installs retain the original SWSH/TITL/ENDA files
     * beside the authenticated runtime pair.  Admit the M11 startup owner
     * from those exact files when the selected source is loose data; archives
     * continue to use the already-verified ZIP/ADF/LZX payload above. */
    if (profile->assets_verified &&
        profile->platform == DM2_PLATFORM_AMIGA_EN &&
        !profile->amiga_animation_media_verified &&
        profile->graphics_path[0] &&
        !strstr(profile->graphics_path, "::")) {
        char amiga_data_root[sizeof(profile->asset_root)];
        copy_parent_dir(amiga_data_root, profile->graphics_path);
        (void)dm2_v1_boot_load_amiga_loose_animation_media(
            profile, amiga_data_root);
    }

    /* Extracted Macintosh installs keep QuickTime's two movie forks beside
     * the authenticated DAT pair. Load the original Title.MooV and its
     * Resource Manager `moov` resource from the filesystem fork (or an
     * AppleDouble sidecar), so a loose retail install follows the same intro
     * path as the HFS CD image. This only reads the original files. */
    if (profile->assets_verified &&
        profile->platform == DM2_PLATFORM_MAC_EN &&
        profile->graphics_path[0] && !strstr(profile->graphics_path, "::")) {
        static const char *const movie_names[DM2_V1_MAC_MOVIE_COUNT] = {
            "Title.MooV", "Story.MooV", "Swoosh.MooV",
            "Credits.MooV", "Ending.MooV"
        };
        char movie_dir[512];
        size_t movie_index;
        copy_parent_dir(movie_dir, profile->graphics_path);
        for (movie_index = 0u; movie_index < DM2_V1_MAC_MOVIE_COUNT;
             ++movie_index) {
            char movie_path[1024];
            uint8_t *movie_data = NULL;
            uint8_t *movie_resource = NULL;
            uint8_t *movie_moov = NULL;
            size_t movie_data_size = 0u;
            size_t movie_resource_size = 0u;
            size_t movie_moov_size = 0u;
            if (snprintf(movie_path, sizeof(movie_path), "%s/%s", movie_dir,
                         movie_names[movie_index]) >= (int)sizeof(movie_path) ||
                dm2_v1_mac_media_read_loose_movie(
                    movie_path, &movie_data, &movie_data_size,
                    &movie_resource, &movie_resource_size,
                    &movie_moov, &movie_moov_size) != 0) {
                free(movie_data);
                free(movie_resource);
                free(movie_moov);
                continue;
            }
            profile->mac_movie_data[movie_index] = movie_data;
            profile->mac_movie_data_size[movie_index] = movie_data_size;
            profile->mac_movie_resource[movie_index] = movie_resource;
            profile->mac_movie_resource_size[movie_index] = movie_resource_size;
            profile->mac_movie_moov[movie_index] = movie_moov;
            profile->mac_movie_moov_size[movie_index] = movie_moov_size;
            profile->mac_movie_present_mask |= 1u << movie_index;
            profile->mac_movie_resource_present_mask |= 1u << movie_index;
            profile->mac_movie_moov_present_mask |= 1u << movie_index;
            if (dm2_v1_mac_movie_view_build(
                    movie_data, movie_data_size, movie_moov,
                    movie_moov_size,
                    &profile->mac_movie_view[movie_index]) == 0) {
                profile->mac_movie_view_present_mask |= 1u << movie_index;
            }
        }
    }

    /* The PC retail boot starts outside SKULL.EXE: DM2.BAT dispatches
     * IBMIOP, whose authenticated presentation members include the original
     * Interplay MVE intro.  GRAPHICS.DAT lives one DATA directory lower, so
     * derive the selected install owner from that source path.  This receipt
     * only proves media availability; M11 remains fail-closed until it owns
     * a source-accurate MVE decoder and playback clock. */
    memset(&profile->dos_startup_media, 0, sizeof(profile->dos_startup_media));
    profile->dos_startup_media_verified = 0;
    if (profile->assets_verified &&
        (profile->platform == DM2_PLATFORM_PC_EN ||
         profile->platform == DM2_PLATFORM_PC_FR ||
         profile->platform == DM2_PLATFORM_PC_JEWEL) &&
        profile->asset_root[0]) {
        char dos_install_root[sizeof(profile->asset_root)];
        if (!dm2_v1_boot_dos_install_root(profile, dos_install_root,
                                          sizeof(dos_install_root)))
            return -1;
        profile->dos_startup_media_verified =
            dm2_v1_dos_startup_media_probe_edition(
                dos_install_root, dm2_v1_boot_dos_edition(profile),
                &profile->dos_startup_media);
        if (profile->dos_startup_media_verified) {
            profile->dos_intro_mve_owner =
                dm2_v1_dos_intro_mve_owner_create(
                    dos_install_root, &profile->dos_startup_media);
        }
    }

    /* PC music routing is an optional extra for launch, but it must never
     * borrow a filename-matched or generated table. SKProject's
     * `SKWINSPX/src/v5/sfxsnd.cpp:493` consumes
     * SONGLIST.DAT's complete 63-byte selector prefix; leave routing
     * unavailable when the authentic file is absent or cannot be
     * hash-admitted.  SKProject's tblMusicsMap is 64 bytes, but its DOS
     * loader receives this exact 63-byte file prefix. */
    if (profile->assets_verified &&
        asset_find_by_md5(profile->asset_root, g_dm2_songlist_hashes[0],
                          profile->songlist_path,
                          (int)sizeof(profile->songlist_path), 4) &&
        path_md5_hex(profile->songlist_path, profile->songlist_md5) &&
        md5_matches(profile->songlist_md5, g_dm2_songlist_hashes[0])) {
        uint8_t *songlist_bytes = NULL;
        size_t songlist_size = 0u;
        if (dm2_v1_boot_read_asset_bytes(profile->songlist_path, 63L,
                                         &songlist_bytes, &songlist_size) &&
            songlist_size == 63u) {
            size_t i;
            int valid = 1;
            for (i = 0u; i < sizeof(profile->songlist_map); ++i) {
                uint8_t track = songlist_bytes[i];
                if (track != 0xffu && track >= 29u) {
                    valid = 0;
                    break;
                }
                profile->songlist_map[i] = track;
            }
            if (valid) {
                profile->songlist_size = songlist_size;
                profile->songlist_verified = 1;
            } else {
                memset(profile->songlist_map, 0,
                       sizeof(profile->songlist_map));
                profile->songlist_path[0] = '\0';
                profile->songlist_md5[0] = '\0';
            }
            free(songlist_bytes);
        }
    }

    /* Mac/Amiga 176-byte music map (CD.DAT or md.dat). */
    if (profile->assets_verified) {
        DM2_MusicSystem msys = dm2_v1_platform_music_system(profile->platform);
        if (msys == DM2_MUSIC_SYSTEM_HMP_MAP176 ||
            msys == DM2_MUSIC_SYSTEM_MOD_MAP176) {
            size_t hi;
            for (hi = 0; g_dm2_music_map_hashes[hi]; hi++) {
                if (asset_find_by_md5(profile->asset_root,
                                      g_dm2_music_map_hashes[hi],
                                      profile->music_map_path,
                                      (int)sizeof(profile->music_map_path), 4) &&
                    path_md5_hex(profile->music_map_path,
                                 profile->music_map_md5) &&
                    md5_matches(profile->music_map_md5,
                                g_dm2_music_map_hashes[hi])) {
                    uint8_t *mm_bytes = NULL;
                    size_t mm_size = 0u;
                    if (dm2_v1_boot_read_asset_bytes(
                            profile->music_map_path, 176L,
                            &mm_bytes, &mm_size) &&
                        mm_size == 176u) {
                        memcpy(profile->music_map_data, mm_bytes, 176u);
                        profile->music_map_size = mm_size;
                        profile->music_map_verified = 1;
                    }
                    free(mm_bytes);
                    break;
                }
            }
        }

        if (msys == DM2_MUSIC_SYSTEM_CDDA_COORD) {
            size_t ci;
            for (ci = 0; g_dm2_cdda_cd_dat_hashes[ci]; ci++) {
                if (asset_find_by_md5(profile->asset_root,
                                      g_dm2_cdda_cd_dat_hashes[ci],
                                      profile->cdda_cd_dat_path,
                                      (int)sizeof(profile->cdda_cd_dat_path), 4) &&
                    path_md5_hex(profile->cdda_cd_dat_path,
                                 profile->cdda_cd_dat_md5) &&
                    md5_matches(profile->cdda_cd_dat_md5,
                                g_dm2_cdda_cd_dat_hashes[ci])) {
                    uint8_t *cd_bytes = NULL;
                    size_t cd_size = 0u;
                    if (dm2_v1_boot_read_asset_bytes(
                            profile->cdda_cd_dat_path, 40L,
                            &cd_bytes, &cd_size) &&
                        cd_size == 40u) {
                        memcpy(profile->cdda_cd_dat_data, cd_bytes, 40u);
                        profile->cdda_cd_dat_size = cd_size;
                        profile->cdda_cd_dat_verified = 1;
                    }
                    free(cd_bytes);
                    break;
                }
            }

            if (profile->cdda_cd_dat_verified &&
                profile->platform == DM2_PLATFORM_FMTOWNS_JA &&
                !profile->fmtowns_disc_image) {
                /* FM Towns CDDA is read only from the selected archive's
                 * in-memory original image. Never accept a pre-extracted
                 * host `trackNN.raw` substitute. */
                dm2_v1_boot_load_fmtowns_disc_from_zip(profile, base);
            }
        }
    }

    /* Determine if we found both required files */
    if (profile->assets_verified && profile->graphics_path[0] &&
        profile->dungeon_path[0]) {
        return 0;  /* success */
    }
    return -1;  /* missing assets */
}

int dm2_v1_boot_scan_assets(DM2_V1_BootProfile *profile,
                            const char *data_dir) {
    return dm2_v1_boot_scan_assets_with_progress(profile, data_dir, NULL, NULL);
}

int dm2_v1_boot_dos_intro_mve_readonly(
    const DM2_V1_BootProfile *profile, const uint8_t **out_bytes,
    size_t *out_byte_count)
{
    if (out_bytes) *out_bytes = NULL;
    if (out_byte_count) *out_byte_count = 0u;
    if (!profile ||
        (profile->platform != DM2_PLATFORM_PC_EN &&
         profile->platform != DM2_PLATFORM_PC_FR &&
         profile->platform != DM2_PLATFORM_PC_JEWEL) ||
        profile->dos_startup_media.edition !=
            dm2_v1_boot_dos_edition(profile) ||
        !profile->dos_startup_media_verified ||
        !profile->dos_startup_media.valid || !profile->dos_intro_mve_owner)
        return 0;
    return dm2_v1_dos_intro_mve_owner_readonly(profile->dos_intro_mve_owner,
                                                out_bytes, out_byte_count);
}

int dm2_v1_boot_songlist_track_for_map(const DM2_V1_BootProfile *profile,
                                       int map_index, int *out_track) {
    uint8_t track;
    if (out_track) *out_track = -1;
    if (!profile || !profile->songlist_verified || map_index < 0 ||
        map_index >= (int)sizeof(profile->songlist_map)) return 0;
    track = profile->songlist_map[map_index];
    if (track == 0xffu || track >= 29u) return 0;
    if (out_track) *out_track = (int)track;
    return 1;
}

int dm2_v1_boot_music_track_for_level(const DM2_V1_BootProfile *profile,
                                       int level_index,
                                       int x, int y,
                                       int *out_track) {
    DM2_MusicSystem msys;
    if (out_track) *out_track = -1;
    if (!profile) return 0;

    msys = dm2_v1_platform_music_system(profile->platform);
    switch (msys) {
    case DM2_MUSIC_SYSTEM_HMP_SONGLIST:
        return dm2_v1_boot_songlist_track_for_map(profile, level_index,
                                                   out_track);

    case DM2_MUSIC_SYSTEM_HMP_MAP176:
    case DM2_MUSIC_SYSTEM_MOD_MAP176:
        if (profile->music_map_verified) {
            DM2_V1_MusicMap mm;
            DM2_MusicKind kind = (msys == DM2_MUSIC_SYSTEM_MOD_MAP176)
                ? DM2_MUSIC_KIND_MOD : DM2_MUSIC_KIND_HMP;
            if (dm2_v1_music_map_parse(&mm, profile->music_map_data,
                                        profile->music_map_size, kind)) {
                int track_id = dm2_v1_music_map_track_for_map(&mm, level_index);
                if (track_id >= 0) {
                    if (out_track) *out_track = track_id;
                    return 1;
                }
            }
        }
        return 0;

    case DM2_MUSIC_SYSTEM_CDDA_COORD:
        /* CD.DAT is shared by FM Towns and Mega CD. A coordinate
         * track is exposed only when the selected original BIN is retained
         * and its own CUE supplied the track boundaries. */
        if (profile->platform != DM2_PLATFORM_FMTOWNS_JA) return 0;
        if (profile->cdda_cd_dat_verified) {
            DM2_V1_CddaCdDat cd;
            if (dm2_v1_cdda_cd_dat_parse(&cd, profile->cdda_cd_dat_data,
                                          profile->cdda_cd_dat_size)) {
                int track_id = dm2_v1_cdda_cd_dat_track_at(
                    &cd, (uint8_t)level_index, (uint8_t)x, (uint8_t)y);
                if (track_id >= 0) {
                    if (out_track) *out_track = track_id;
                    return 1;
                }
            }
        }
        return 0;
    }
    return 0;
}

const uint8_t *dm2_v1_boot_amiga_mod_for_level(
    const DM2_V1_BootProfile *profile, int level_index, size_t *out_size)
{
    int track = -1;
    if (out_size) *out_size = 0u;
    if (!profile || !out_size || profile->platform != DM2_PLATFORM_AMIGA_EN ||
        !profile->amiga_mods_ready ||
        !dm2_v1_boot_music_track_for_level(profile, level_index, 0, 0, &track) ||
        track < 0 || track >= 10) return NULL;
    *out_size = profile->amiga_mod_sizes[track];
    return profile->amiga_mod_bytes[track];
}

size_t dm2_v1_boot_load_cdda_track(const DM2_V1_BootProfile *profile,
                                    int disc_track,
                                    uint8_t **out_data,
                                    int *out_media_verified)
{
    if (out_data) *out_data = NULL;
    if (out_media_verified) *out_media_verified = 0;
    if (!profile || !out_data || !out_media_verified) return 0;
    if (disc_track < 2 || disc_track > 99) return 0;

    /* The audio must come from this selected, hash-admitted original medium.
     * CD.DAT supplies the matching original trigger table. */
    if (profile->assets_verified && profile->cdda_cd_dat_verified &&
        profile->platform == DM2_PLATFORM_FMTOWNS_JA &&
        profile->fmtowns_disc_image && profile->fmtowns_disc_image_size > 0 &&
        disc_track >= (int)DM2_FMTOWNS_CDDA_FIRST_TRACK &&
        disc_track <= (int)DM2_FMTOWNS_CDDA_LAST_TRACK &&
        disc_track < profile->fmtowns_cdda_track_count + 2) {
        DM2_V1_FmtownsCddaTrackInfo info;
        if (dm2_v1_fmtowns_cdda_track_info(
                disc_track,
                profile->fmtowns_cdda_track_starts,
                profile->fmtowns_cdda_track_count,
                (uint32_t)(profile->fmtowns_disc_image_size /
                           DM2_FMTOWNS_SECTOR_SIZE),
                &info) == 0) {
            uint8_t *pcm = NULL;
            size_t pcm_size = 0;
            if (dm2_v1_fmtowns_cdda_extract(
                    profile->fmtowns_disc_image,
                    profile->fmtowns_disc_image_size,
                    info.start_sector, info.sector_count,
                    &pcm, &pcm_size) == 0) {
                *out_data = pcm;
                *out_media_verified = 1;
                return pcm_size;
            }
        }
    }

    return 0;
}

/* ── Init defaults ────────────────────────────────────────────────────── */

void dm2_v1_boot_profile_init(DM2_V1_BootProfile *profile) {
    if (!profile) return;
    memset(profile, 0, sizeof(*profile));

    strncpy(profile->game_id, "dm2", sizeof(profile->game_id) - 1);
    profile->platform = DM2_PLATFORM_PC_EN;
    strncpy(profile->platform_label, "PC English", sizeof(profile->platform_label) - 1);
    strncpy(profile->version_id, "pc-en", sizeof(profile->version_id) - 1);

    /* Deterministic defaults: V1 tick rate (18.2 Hz = 18 + 2/10) */
    profile->deterministic.tick_rate_hz      = 18;
    profile->deterministic.tick_rate_hz_frac = 2;  /* 18.2 Hz */
    profile->deterministic.tick_ms           = 55;  /* ~55ms per tick */
    profile->deterministic.dungeon_move_speed = 0x0080;  /* Q8: 0.5 squares/tick */
    profile->deterministic.outdoor_move_speed = 0x0100;  /* Q8: 1.0 squares/tick */
    profile->deterministic.max_champions      = 4;
    profile->deterministic.max_party_members  = 5;
    /* skweathr.cpp derives the environment clock from timdat plus runtime
     * globals. Do not publish a guessed 24-hour day-cycle configuration. */
    profile->deterministic.day_cycle_minutes  = 0u;
    profile->deterministic.day_cycle_ticks    = 0u;
    /* SKProject's File_header names the actual map count. Keep it unavailable
     * until that original DUNGEON.DAT payload has been admitted. */
    profile->deterministic.max_levels         = 0u;
    /* DUNGEON_Load obtains this from the verified File_header. A boot profile
     * without that file must not impersonate the PC-English seed. */
    profile->deterministic.dungeon_seed       = 0u;
}

/* ── Probe availability ───────────────────────────────────────────────── */

int dm2_v1_boot_probe_available(const char *data_dir) {
    char gfxPath[ASSET_PATH_MAX];
    char dunPath[ASSET_PATH_MAX];
    const char *base = data_dir ? data_dir : ".";
    gfxPath[0] = '\0';
    dunPath[0] = '\0';
    if (asset_find_by_md5_list(base, g_dm2_graphics_hashes, gfxPath,
                               (int)sizeof(gfxPath), NULL, 8) &&
        asset_find_by_md5_list(base, g_dm2_dungeon_hashes, dunPath,
                               (int)sizeof(dunPath), NULL, 8)) {
        return 1;
    }
    return 0;
}

/* ── Save root ───────────────────────────────────────────────────────── */

static int dm2_v1_boot_discover_dosbox_save_root(
    char *out_root, size_t out_root_size)
{
    const char *configured = getenv("FIRESTAFF_DM2_SAVE_ROOT");
    const char *home = getenv("HOME");
    char candidate[1024];
    DM2_SKSaveCorpusReceipt corpus;

    if (!out_root || out_root_size == 0u) return 0;
    out_root[0] = '\0';

    /* An explicit root is useful for DOSBox mounts and CI fixtures.  Accept
     * it only after the original SKSave header gate; a path alone must not
     * redirect an edition to an unrelated directory. */
    if (configured && configured[0] &&
        dm2_v1_sksave_corpus_scan(configured, &corpus) &&
        (corpus.has_last_session || corpus.has_last_session_backup ||
         corpus.valid_slot_mask != 0u ||
         corpus.valid_slot_backup_mask != 0u)) {
        snprintf(out_root, out_root_size, "%s", configured);
        return 1;
    }

    /* DOSBox's user-facing DM2 save location on macOS.  This is discovered
     * from HOME, never hard-coded to a developer account, and only selected
     * when the directory contains source-shaped SKSave files. */
    if (!home || !home[0]) return 0;
    snprintf(candidate, sizeof(candidate), "%s/<downloads>/dm2", home);
    if (!dm2_v1_sksave_corpus_scan(candidate, &corpus) ||
        (!corpus.has_last_session && !corpus.has_last_session_backup &&
         corpus.valid_slot_mask == 0u &&
         corpus.valid_slot_backup_mask == 0u)) {
        return 0;
    }
    snprintf(out_root, out_root_size, "%s", candidate);
    return 1;
}

void dm2_v1_boot_set_save_root(DM2_V1_BootProfile *profile,
                                const char *save_dir) {
    char discovered_root[1024];
    if (!profile) return;
    if (save_dir && save_dir[0]) {
        strncpy(profile->save_root, save_dir, sizeof(profile->save_root) - 1);
    } else {
        /* Default: <data_dir>/../saves/dm2/ */
        snprintf(profile->save_root, sizeof(profile->save_root),
                 "%s%c..%csaves%cdm2",
                 profile->asset_root[0] ? profile->asset_root : ".",
                 DM2_PATH_SEP, DM2_PATH_SEP, DM2_PATH_SEP);
        if (dm2_v1_boot_discover_dosbox_save_root(
                discovered_root, sizeof(discovered_root))) {
            snprintf(profile->save_root, sizeof(profile->save_root), "%s",
                     discovered_root);
        }
    }
}

/* ── Deterministic config from dungeon header ────────────────────────── */

/*
 * DM2 DUNGEON.DAT starts with SKProject's 44-byte File_header:
 *   0-1:  w0, random-decoration seed
 *   2-3:  cbMapData, source map-data byte count (0x3147 on PC DOS)
 *   4:    nMaps, 44 in the shipped PC-DOS member
 *   5:    padding
 *   6-7:  cwTextData
 *   8-9:  w8, initial party position, not a random seed
 *   10-11: cwListSize
 *
 * Source: SKProject SKWIN/DME.h::File_header; SKWIN/SkWinCore.cpp
 * READ_DUNGEON_STRUCTURE.
 */
static uint16_t dm2_rd16_le(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

void dm2_v1_boot_build_deterministic_config(DM2_V1_BootProfile *profile,
                                            const uint8_t *dungeon_header,
                                            int dungeon_size) {
    if (!profile || !dungeon_header || dungeon_size < 12) return;

    /* File_header::w0 drives the source random-decoration calculation.
     * `w8` at +8 is party position and must never become a synthetic seed. */
    uint16_t seed = dm2_rd16_le(dungeon_header + 0);
    profile->deterministic.dungeon_seed = seed;

    /* File_header::nMaps is one byte at +4. The retail PC-DOS member has 44
     * maps, including maps that the former fabricated G1 header reported as
     * an unrelated value at +6. */
    uint16_t level_count = dungeon_header[4];
    if (level_count > 0 && level_count <= DM2_V1_MAX_LEVELS) {
        profile->deterministic.max_levels = level_count;
    }

    /* Outdoor movement is 2x dungeon speed in DM2 */
    profile->deterministic.outdoor_move_speed = 0x0200;  /* Q8: 2.0 squares/tick */

    /* skweathr.cpp::DM2_UPDATE_WEATHER schedules its environment clock from
     * source globals. Its saved owner is not known, so retain the explicit
     * unavailable values set by profile_init instead of deriving a cadence. */
}

/* ── Enter game ──────────────────────────────────────────────────────── */

/* SKProject::IS_MAP_INSIDE does not infer indoor/outdoor from a map ordinal.
 * It queries the active map's GRAPHICSSET dtWordValue/0x65 and treats bit
 * 0x20 as outside.  G1 map zero is Skullkeep's initial cave (graphics set
 * 2, flags 0x000b), while maps 1 and 4 use the outside flag.  The former
 * "map zero is outdoor" convention made a real new game render landscape
 * planes over the cave viewport. */
static int dm2_v1_boot_bind_map_outdoor_flags(
    const DM2_V1_BootProfile *profile, DM2_V1_DungeonData *dungeon)
{
    DM2_V1_BootGraphicsDat *gfx;
    int classifications[DM2_V1_MAX_LEVELS];

    if (!profile || !profile->graphics_dat || !dungeon ||
        dungeon->level_count < 1 || dungeon->level_count > DM2_V1_MAX_LEVELS) {
        return 0;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    for (int map = 0; map < dungeon->level_count; ++map) {
        uint16_t scene_flags = 0u;
        int graphicsset = dm2_v1_dungeon_get_map_graphics_style(dungeon, map);
        if (graphicsset < 0) return 0;
        /* An absent word reads zero in the source: an indoor map. */
        (void)dm2_v1_asset_load_word_value(
            &gfx->loader, DM2_GDAT_CATEGORY_GRAPHICSSET, graphicsset,
            DM2_GDAT_GFXSET_SCENE_FLAGS, &scene_flags);
        classifications[map] = (scene_flags & 0x20u)
            ? DM2_LEVEL_OUTDOOR : DM2_LEVEL_INDOOR;
    }
    for (int map = 0; map < dungeon->level_count; ++map)
        dungeon->level_types[map] = classifications[map];
    return 1;
}

/*
 * dm2_v1_boot_enter_game — transition from boot to game state.
 *
 * Sets profile->dm2_state (DM2_V1_GameState*) and
 * profile->dungeon_data (DM2_V1_DungeonData*) from verified assets.
 *
 * On success (return 0), the caller can use profile->dm2_state
 * directly or cast to DM2_V1_GameState for game loop dispatch.
 *
 * Source: SKULL.ASM T520 — party placement after load
 *         SKULL.ASM T560 — dungeon load completion
 *         SKULL.ASM T200 — game state init after boot
 */

int dm2_v1_boot_enter_game(DM2_V1_BootProfile *profile) {
    char current_graphics_md5[33];
    char current_dungeon_md5[33];

    if (!profile || !profile->assets_verified) return -1;

    /* Scanning admits a hash pair, not a pair of pathnames. Recheck both
     * members at the point INIT leaves the title/menu: an altered file must
     * not inherit the scan-time receipt. SKProject's INIT proceeds to
     * READ_DUNGEON_STRUCTURE only with the mounted original media. */
    if (profile->graphics_path[0] == '\0' || profile->dungeon_path[0] == '\0' ||
        profile->graphics_md5[0] == '\0' || profile->dungeon_md5[0] == '\0' ||
        !dm2_v1_boot_recheck_asset_md5(profile->graphics_mem,
                                        profile->graphics_mem_size,
                                        profile->graphics_path,
                                        current_graphics_md5) ||
        !dm2_v1_boot_recheck_asset_md5(profile->dungeon_mem,
                                        profile->dungeon_mem_size,
                                        profile->dungeon_path,
                                        current_dungeon_md5) ||
        !md5_matches(current_graphics_md5, profile->graphics_md5) ||
        !md5_matches(current_dungeon_md5, profile->dungeon_md5)) {
        return -1;
    }

    /* Allocate DM2 game state */
    DM2_V1_GameState *gs = (DM2_V1_GameState *)
        calloc(1, sizeof(DM2_V1_GameState));
    if (!gs) return -1;

    /* Allocate dungeon data */
    DM2_V1_DungeonData *dd = (DM2_V1_DungeonData *)
        calloc(1, sizeof(DM2_V1_DungeonData));
    if (!dd) {
        free(gs);
        return -1;
    }

    /* Init game state with boot profile data_dir */
    dm2_v1_init(gs, profile->asset_root);

    /* Load the hash-admitted PC G1 dungeon.  The generic loader retains a
     * legacy 16-bit layout solely for isolated fixtures; it is not an
     * original DM2 runtime format and must never cross this boot boundary.
     * SKProject/SKWIN/DME.h File_header and SkWinCore.cpp::READ_DUNGEON_STRUCTURE
     * consume the byte-square G1 payload before INIT can place the party. */
    if (profile->dungeon_mem && profile->dungeon_mem_size > 0u) {
        uint8_t *dat = profile->dungeon_mem;
        size_t dat_size = profile->dungeon_mem_size;
        size_t n = dat_size < 64u ? dat_size : 64u;
        if (n >= 12u) dm2_v1_boot_build_deterministic_config(profile, dat, (int)n);
        if (dm2_v1_dungeon_load(dd, dat, (int)dat_size) != 0 || dd->square_bytes != 1) {
            dm2_v1_dungeon_free(dd);
            free(dd);
            free(gs);
            return -1;
        }
    } else if (profile->dungeon_path[0]) {
        uint8_t *dat = NULL;
        size_t dat_size = 0u;
        if (dm2_v1_boot_read_asset_bytes(profile->dungeon_path,
                                         10L * 1024L * 1024L,
                                         &dat,
                                         &dat_size)) {
            size_t n = dat_size < 64u ? dat_size : 64u;
            /* Build deterministic config from header */
            if (n >= 12) {
                dm2_v1_boot_build_deterministic_config(
                    profile, dat, (int)n);
            }
            if (dm2_v1_dungeon_load(dd, dat, (int)dat_size) != 0 ||
                dd->square_bytes != 1) {
                /* The real game may only leave the title/menu after
                 * its GDAT startup surface is ready. A malformed map is
                 * fatal, but record-graph completeness is a later world
                 * capability, not boot admission. */
                dm2_v1_dungeon_free(dd);
                free(dat);
                free(dd);
                free(gs);
                return -1;
            }
            free(dat);
        } else {
            dm2_v1_dungeon_free(dd);
            free(dd);
            free(gs);
            return -1;
        }
    } else {
        dm2_v1_dungeon_free(dd);
        free(dd);
        free(gs);
        return -1;
    }

    if (profile->graphics_mem && profile->graphics_mem_size > 0) {
        profile->graphics_dat =
            dm2_v1_boot_graphics_load_from_buffer(
                profile->graphics_mem, profile->graphics_mem_size);
    } else if (profile->graphics_path[0] != '\0') {
        profile->graphics_dat =
            dm2_v1_boot_graphics_load(profile->graphics_path);
    }
    if (profile->graphics_dat) {
        DM2_V1_BootGraphicsDat *gfx =
            (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
        if (profile->platform == DM2_PLATFORM_FMTOWNS_JA ||
            profile->platform == DM2_PLATFORM_AMIGA_EN ||
            profile->platform == DM2_PLATFORM_PC_EN ||
            profile->platform == DM2_PLATFORM_PC_FR ||
            profile->platform == DM2_PLATFORM_PC_JEWEL ||
            profile->platform == DM2_PLATFORM_MAC_EN) {
            (void)dm2_v1_boot_collect_champion_mirrors(gfx, dd);
        }
        /* c_sound.cpp consumes music through the already hash-admitted GDAT
         * handle.  Bind the same owner used by the title/HUD/viewport rather
         * than accepting loose HMP filenames from the data directory. */
        dm2_v1_sound_bind_gdat_loader(&gfx->loader, profile->assets_verified);
    } else {
        dm2_v1_sound_bind_gdat_loader(NULL, 0);
    }

    if (!dm2_v1_boot_bind_map_outdoor_flags(profile, dd)) {
        dm2_v1_dungeon_free(dd);
        free(dd);
        free(gs);
        return -1;
    }

    /* SKProject/SKWIN DME.h File_header stores the new-game party pose in
     * w8. The dungeon loader has already admitted that pose against map-0
     * dimensions; do not replace it with the old
     * synthetic Hall-of-Champions default. */
    if (dd->initial_party_pose_valid) {
        gs->party_x = dd->initial_party_x;
        gs->party_y = dd->initial_party_y;
        gs->party_dir = dd->initial_party_dir & 3;
    }
    gs->current_level = 0;
    /* G1's first map is already the source-selected New Game map.  Its
     * outdoor bit is part of the parsed dungeon header/map data, not a
     * later host presentation choice.  Leaving this clear routed the real
     * entrance pose through the indoor compositor until a subsequent map
     * transition happened to refresh it. */
    gs->outdoor = dm2_v1_dungeon_is_outdoor(dd, gs->current_level);

    profile->dm2_state = gs;
    profile->dungeon_data = dd;

    return 0;
}

int dm2_v1_boot_load_new_dungeon(
    DM2_V1_BootProfile *profile,
    DM2_V1_BootNewDungeonReceipt *out_receipt)
{
    size_t file_size = 0u;
    uint8_t *bytes = NULL;
    char current_md5[33];
    DM2_V1_DungeonData candidate;
    DM2_V1_DungeonData previous;
    DM2_V1_GameState *game;
    DM2_V1_BootNewDungeonReceipt receipt;
    uint32_t hash = 2166136261u;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !profile->assets_verified || !profile->dm2_state ||
        !profile->dungeon_data ||
        (!profile->dungeon_mem && profile->dungeon_path[0] == '\0')) {
        return 0;
    }
    /* The title scan admits an original DUNGEON.DAT by hash. GAME_LOAD must
     * not silently consume a replacement that appeared after that scan. */
    if (profile->dungeon_md5[0] != '\0' &&
        (!dm2_v1_boot_recheck_asset_md5(profile->dungeon_mem,
                                         profile->dungeon_mem_size,
                                         profile->dungeon_path,
                                         current_md5) ||
         !md5_matches(current_md5, profile->dungeon_md5))) {
        return 0;
    }
    if (profile->dungeon_mem) {
        if (profile->dungeon_mem_size == 0u ||
            profile->dungeon_mem_size > 10u * 1024u * 1024u) {
            return 0;
        }
        file_size = profile->dungeon_mem_size;
        bytes = (uint8_t *)malloc(file_size);
        if (!bytes) {
            return 0;
        }
        memcpy(bytes, profile->dungeon_mem, file_size);
    } else if (!dm2_v1_boot_read_asset_bytes(profile->dungeon_path,
                                              10L * 1024L * 1024L,
                                              &bytes,
                                              &file_size)) {
        return 0;
    }
    memset(&candidate, 0, sizeof(candidate));
    if (dm2_v1_dungeon_load(&candidate, bytes, (int)file_size) != 0 ||
        candidate.square_bytes != 1 || candidate.level_count <= 0 ||
        !candidate.initial_party_pose_valid) {
        dm2_v1_dungeon_free(&candidate);
        free(bytes);
        return 0;
    }
    for (size_t i = 0; i < file_size; ++i) {
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, bytes[i]);
    }
    free(bytes);
    if (hash == 0u) {
        dm2_v1_dungeon_free(&candidate);
        return 0;
    }
    if (!dm2_v1_boot_bind_map_outdoor_flags(profile, &candidate)) {
        dm2_v1_dungeon_free(&candidate);
        return 0;
    }

    memset(&receipt, 0, sizeof(receipt));
    receipt.source_party_reset_required = 1;
    receipt.source_leader_hand_reset_required = 1;
    receipt.synthetic_party_created = 0;
    receipt.map_count = candidate.level_count;
    receipt.dungeon_seed = candidate.raw_data && candidate.raw_size >= 2
        ? (int)dm2_rd16_le(candidate.raw_data) : -1;
    receipt.raw_byte_count = (uint32_t)candidate.raw_size;
    receipt.raw_hash = hash;
    if (receipt.raw_byte_count == 0u) {
        dm2_v1_dungeon_free(&candidate);
        return 0;
    }

    /* SKWINSPX skcore.cpp::GAME_LOAD reaches LOAD_NEW_DUNGEON before the
     * mirror-selection flow creates any champion. LOAD_NEW_DUNGEON still
     * replaces the source-owned G1 start pose: retaining an earlier world's
     * pose would make the eventual entrance synthetic. c_loadlevel.cpp's G1
     * header start word is therefore part of this atomic admission, not an
     * optional presentation hint. DM2_LOAD_NEW_DUNGEON explicitly clears
     * party.heros_in_party and ddat.savegamewpc.w_00 before the G1 read, so
     * discard any prior source-save party cache too. Gold and timers remain
     * owned by the still-unported GAME_LOAD records. */
    game = (DM2_V1_GameState *)profile->dm2_state;
    dm2_v1_runtime_clear_new_game_party_state();
    if (!dm2_v1_runtime_new_game_party_state_is_clear()) {
        dm2_v1_dungeon_free(&candidate);
        return 0;
    }
    /* DM2_LOAD_NEW_DUNGEON is the beginning of a new GAME_LOAD
     * transaction, not its completion.  A previous resume may have had a
     * complete party/session owner, but that owner is invalid as soon as the
     * source clears party.heros_in_party and LeaderPossession.  The later
     * c_savegame.cpp GAME_LOAD stages alone may publish readiness again,
     * after they restore records, heroes, timers and actuators together. */
    profile->source_game_load_session_ready = 0;
    receipt.source_party_reset_applied = 1;
    receipt.source_leader_hand_reset_applied = 1;
    game->party_x = candidate.initial_party_x;
    game->party_y = candidate.initial_party_y;
    game->party_dir = candidate.initial_party_dir & 3;
    game->current_level = 0;
    /* Keep the GRAPHICSSET/0x65 classification with the new-game pose.
     * GAME_LOAD may later replace it only as part of a source-backed map
     * transition. */
    game->outdoor = dm2_v1_dungeon_is_outdoor(&candidate,
                                               game->current_level);
    dm2_v1_boot_build_deterministic_config(
        profile, candidate.raw_data, candidate.raw_size);

    /* c_savegame.cpp reloads the structure before later GAME_LOAD party and
     * timer work. Swap only a complete candidate; a failed parse leaves the
     * active world untouched. */
    previous = *(DM2_V1_DungeonData *)profile->dungeon_data;
    *(DM2_V1_DungeonData *)profile->dungeon_data = candidate;
    memset(&candidate, 0, sizeof(candidate));
    dm2_v1_dungeon_free(&previous);
    receipt.reloaded = 1;
    receipt.valid = 1;
    *out_receipt = receipt;
    return 1;
}

const char *dm2_v1_boot_startup_prepare_result_name(
    DM2_V1_BootStartupPrepareResult result) {
    switch (result) {
    case DM2_V1_BOOT_STARTUP_PREPARE_OK:
        return "OK";
    case DM2_V1_BOOT_STARTUP_PREPARE_BAD_INPUT:
        return "BAD_INPUT";
    case DM2_V1_BOOT_STARTUP_PREPARE_OOM:
        return "OOM";
    case DM2_V1_BOOT_STARTUP_PREPARE_SCAN_FAILED:
        return "SCAN_FAILED";
    case DM2_V1_BOOT_STARTUP_PREPARE_UNVERIFIED_ASSETS:
        return "UNVERIFIED_ASSETS";
    case DM2_V1_BOOT_STARTUP_PREPARE_ENTER_GAME_FAILED:
        return "ENTER_GAME_FAILED";
    case DM2_V1_BOOT_STARTUP_PREPARE_RUNTIME_BIND_FAILED:
        return "RUNTIME_BIND_FAILED";
    default:
        return "UNKNOWN";
    }
}

int dm2_v1_boot_startup_host_facts_from_runtime_state(
    const DM2_V1_BootProfile *profile,
    int startup_menu_active,
    const char *startup_save_root,
    int resume_available,
    unsigned int slot_mask,
    int selected_row,
    DM2_V1_StartupHostFacts *out_facts)
{
    if (!out_facts) {
        return 0;
    }
    memset(out_facts, 0, sizeof(*out_facts));
    out_facts->startup_menu_active = startup_menu_active ? 1 : 0;
    out_facts->save_root = startup_save_root ? startup_save_root : "";
    out_facts->fallback_save_root = profile ? profile->save_root : NULL;
    out_facts->resume_available = resume_available ? 1 : 0;
    out_facts->slot_mask = slot_mask;
    out_facts->selected_row = selected_row;
    out_facts->scan_save_root = profile ? profile->save_root : NULL;
    return 1;
}

int dm2_v1_boot_startup_launch_from_runtime_state(
    const DM2_V1_BootProfile *profile,
    int startup_menu_active,
    const char *startup_save_root,
    int resume_available,
    unsigned int slot_mask,
    int selected_row,
    DM2_V1_StartupLaunchReceipt *out_receipt)
{
    DM2_V1_StartupHostFacts facts;
    if (!out_receipt) {
        return 0;
    }
    dm2_v1_startup_launch_receipt_clear(out_receipt);
    if (!dm2_v1_boot_startup_host_facts_from_runtime_state(
            profile,
            startup_menu_active,
            startup_save_root,
            resume_available,
            slot_mask,
            selected_row,
            &facts)) {
        return 0;
    }
    if (!dm2_v1_startup_launch_from_host_facts_with_receipt(
            &facts, out_receipt)) {
        return 0;
    }
    /* The real HME-242 menu calls DM2_PLAY_MUSIC(0, true), but its native
     * SKULL.EXP HMP-to-CDDA table maps cue zero to zero (silence).  Do not
     * route that request through the PC HMP scheduler or invent a CD track.
     * The table is parsed from the selected original executable in RAM.
     * Source: SKULLWIN/startend.cpp:545; HME-242 SKULL.EXP+0x3dac. */
    if (profile && profile->platform == DM2_PLATFORM_FMTOWNS_JA &&
        profile->fmtowns_cdda_music.valid &&
        dm2_v1_fmtowns_hmp_to_cdda(&profile->fmtowns_cdda_music, 0) == 0) {
        out_receipt->runtime_handoff.music_cue_played = 0;
        out_receipt->runtime_handoff.music_cue_source_silence = 1;
    } else if (profile && startup_menu_active &&
               dm2_v1_platform_music_system(profile->platform) ==
                   DM2_MUSIC_SYSTEM_HMP_SONGLIST) {
        /* Preserve the prior PC-only HMP route. Other platforms require
         * their own source media owner instead of falling through to it. */
        out_receipt->runtime_handoff.music_cue_played =
            dm2_v1_sound_play_music(0) == 0 ? 1 : 0;
    }
    return 1;
}

int dm2_v1_boot_startup_launch_from_snapshot(
    const DM2_V1_BootRuntimeStartupSnapshot *snapshot,
    DM2_V1_StartupLaunchReceipt *out_receipt)
{
    if (!snapshot) {
        return 0;
    }
    return dm2_v1_boot_startup_launch_from_runtime_state(
        snapshot->profile,
        snapshot->startup_menu_active,
        snapshot->startup_save_root,
        snapshot->resume_available,
        snapshot->slot_mask,
        snapshot->selected_row,
        out_receipt);
}

int dm2_v1_boot_startup_launch_from_launch_snapshot(
    const DM2_V1_BootStartupLaunch *launch,
    const DM2_V1_BootRuntimeStartupSnapshot *snapshot,
    DM2_V1_StartupLaunchReceipt *out_receipt)
{
    DM2_V1_BootRuntimeStartupSnapshot boot_snapshot;
    if (!launch || !launch->profile || !snapshot) {
        if (out_receipt) {
            dm2_v1_startup_launch_receipt_clear(out_receipt);
        }
        return 0;
    }
    boot_snapshot = *snapshot;
    boot_snapshot.profile = launch->profile;
    return dm2_v1_boot_startup_launch_from_snapshot(&boot_snapshot,
                                                    out_receipt);
}

int dm2_v1_boot_startup_launch_from_launch(
    const DM2_V1_BootStartupLaunch *launch,
    DM2_V1_StartupLaunchReceipt *out_receipt)
{
    if (!launch || !launch->profile) {
        if (out_receipt) {
            dm2_v1_startup_launch_receipt_clear(out_receipt);
        }
        return 0;
    }
    return dm2_v1_boot_startup_launch_from_runtime_state(
        launch->profile,
        1,
        NULL,
        0,
        0u,
        0,
        out_receipt);
}

int dm2_v1_boot_startup_advance_idle_from_runtime_state(
    const DM2_V1_BootProfile *profile,
    int startup_menu_active,
    const char *startup_save_root,
    int resume_available,
    unsigned int slot_mask,
    int selected_row,
    int mouth_redraw,
    DM2_V1_StartupIdleReceipt *out_receipt)
{
    DM2_V1_StartupHostFacts facts;
    if (!out_receipt) {
        return 0;
    }
    if (!dm2_v1_boot_startup_host_facts_from_runtime_state(
            profile,
            startup_menu_active,
            startup_save_root,
            resume_available,
            slot_mask,
            selected_row,
            &facts)) {
        return 0;
    }
    return dm2_v1_startup_advance_idle_from_host_facts_with_receipt(
        &facts,
        mouth_redraw,
        out_receipt);
}

int dm2_v1_boot_startup_advance_idle_from_snapshot(
    const DM2_V1_BootRuntimeStartupSnapshot *snapshot,
    int mouth_redraw,
    DM2_V1_StartupIdleReceipt *out_receipt)
{
    if (!snapshot) {
        return 0;
    }
    return dm2_v1_boot_startup_advance_idle_from_runtime_state(
        snapshot->profile,
        snapshot->startup_menu_active,
        snapshot->startup_save_root,
        snapshot->resume_available,
        snapshot->slot_mask,
        snapshot->selected_row,
        mouth_redraw,
        out_receipt);
}

int dm2_v1_boot_startup_execute_firestaff_input_from_runtime_state(
    const DM2_V1_BootProfile *profile,
    int startup_menu_active,
    const char *startup_save_root,
    int resume_available,
    unsigned int slot_mask,
    int selected_row,
    int menu_input,
    int (*apply_session)(void *userdata, const DM2_V1_SessionState *session),
    void *apply_userdata,
    DM2_V1_StartupExecution *out_execution,
    DM2_V1_StartupHostActionReceipt *out_receipt)
{
    DM2_V1_StartupHostFacts facts;
    if (!out_receipt) {
        return 0;
    }
    if (!dm2_v1_boot_startup_host_facts_from_runtime_state(
            profile,
            startup_menu_active,
            startup_save_root,
            resume_available,
            slot_mask,
            selected_row,
            &facts)) {
        return 0;
    }
    return dm2_v1_startup_execute_firestaff_input_from_host_facts_with_receipt(
        &facts,
        menu_input,
        apply_session,
        apply_userdata,
        out_execution,
        out_receipt);
}

int dm2_v1_boot_startup_execute_firestaff_input_from_snapshot(
    const DM2_V1_BootRuntimeStartupSnapshot *snapshot,
    int menu_input,
    int (*apply_session)(void *userdata, const DM2_V1_SessionState *session),
    void *apply_userdata,
    DM2_V1_StartupExecution *out_execution,
    DM2_V1_StartupHostActionReceipt *out_receipt)
{
    if (!snapshot) {
        return 0;
    }
    return dm2_v1_boot_startup_execute_firestaff_input_from_runtime_state(
        snapshot->profile,
        snapshot->startup_menu_active,
        snapshot->startup_save_root,
        snapshot->resume_available,
        snapshot->slot_mask,
        snapshot->selected_row,
        menu_input,
        apply_session,
        apply_userdata,
        out_execution,
        out_receipt);
}

int dm2_v1_boot_startup_execute_pointer_from_runtime_state(
    const DM2_V1_BootProfile *profile,
    int startup_menu_active,
    const char *startup_save_root,
    int resume_available,
    unsigned int slot_mask,
    int selected_row,
    int x,
    int y,
    int (*apply_session)(void *userdata, const DM2_V1_SessionState *session),
    void *apply_userdata,
    DM2_V1_StartupExecution *out_execution,
    DM2_V1_StartupHostActionReceipt *out_receipt)
{
    DM2_V1_StartupHostFacts facts;
    if (!out_receipt) {
        return 0;
    }
    if (!dm2_v1_boot_startup_host_facts_from_runtime_state(
            profile,
            startup_menu_active,
            startup_save_root,
            resume_available,
            slot_mask,
            selected_row,
            &facts)) {
        return 0;
    }
    return dm2_v1_startup_execute_pointer_from_host_facts_with_receipt(
        &facts,
        x,
        y,
        apply_session,
        apply_userdata,
        out_execution,
        out_receipt);
}

int dm2_v1_boot_startup_execute_pointer_from_snapshot(
    const DM2_V1_BootRuntimeStartupSnapshot *snapshot,
    int x,
    int y,
    int (*apply_session)(void *userdata, const DM2_V1_SessionState *session),
    void *apply_userdata,
    DM2_V1_StartupExecution *out_execution,
    DM2_V1_StartupHostActionReceipt *out_receipt)
{
    if (!snapshot) {
        return 0;
    }
    return dm2_v1_boot_startup_execute_pointer_from_runtime_state(
        snapshot->profile,
        snapshot->startup_menu_active,
        snapshot->startup_save_root,
        snapshot->resume_available,
        snapshot->slot_mask,
        snapshot->selected_row,
        x,
        y,
        apply_session,
        apply_userdata,
        out_execution,
        out_receipt);
}

static int dm2_v1_boot_startup_rect_contains(
    const DM2_V1_InterfaceRect *rect,
    int x,
    int y)
{
    return rect && rect->w > 0 && rect->h > 0 &&
           x >= rect->x && x < rect->x + rect->w &&
           y >= rect->y && y < rect->y + rect->h;
}

static int dm2_v1_boot_expand_hud_rect(const uint8_t *raw, size_t raw_size,
                                       uint16_t rect_id,
                                       DM2_V1_InterfaceRect *out);
static int dm2_v1_boot_query_compressed_rect(const uint8_t *raw,
                                             size_t raw_size,
                                             uint16_t rect_id,
                                             DM2_V1_InterfaceRect *out);
static uint16_t dm2_v1_boot_be16(const uint8_t *p);

typedef struct {
    uint8_t *bytes;
    size_t capacity;
    size_t used;
} DM2_V1_MacRectArena;

static void *dm2_v1_boot_mac_rect_alloc(void *ctx, int32_t size, bool clear)
{
    DM2_V1_MacRectArena *arena = (DM2_V1_MacRectArena *)ctx;
    size_t aligned;
    void *result;
    if (!arena || size <= 0) return NULL;
    aligned = (arena->used + sizeof(void *) - 1u) &
        ~(sizeof(void *) - 1u);
    if (aligned > arena->capacity ||
        (size_t)size > arena->capacity - aligned) return NULL;
    result = arena->bytes + aligned;
    arena->used = aligned + (size_t)size;
    if (clear) memset(result, 0, (size_t)size);
    return result;
}

/* Retail Mac CODE(9)+0x0dbe loads INTERFACE_GENERAL/0/RAW4/0 into its
 * FC0D rectangle tree. Original Amiga RAW4 has the same encoded floor rows.
 * CODE(8)'s held-hand event 0x50 probes 0x2f8..0x2fb
 * through CODE(9)+0x02d8 (QUERY_EXPANDED_RECT + point-in-rect). The raw
 * rows are links/anchors, not screen x/y/w/h. Query with the source xrect
 * engine after converting the big-endian media words to host order. The
 * ordinary viewport has the source clipping flags cleared; a future live
 * Mac clipping receipt must bind those callbacks before admitting a
 * different control state. */
static uint16_t dm2_v1_boot_rect_word(const uint8_t *p, int big_endian)
{
    return big_endian ? dm2_v1_boot_be16(p) :
        (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static int dm2_v1_boot_query_placement_rect(
    const uint8_t *raw, size_t raw_size, uint16_t rect_id, int big_endian,
    DM2_V1_InterfaceRect *out)
{
    DM2_V1_XrectState state;
    DM2_V1_XrectCallbacks callbacks;
    DM2_V1_MacRectArena arena;
    DM2_V1_RNode head;
    DM2_V1_Rect expanded;
    uint8_t *host_words = NULL;
    uint16_t groups;
    size_t pos;
    int accepted = 0;

    if (!raw || !out || rect_id < 0x2f8u || rect_id > 0x2fbu ||
        raw_size < 4u || raw_size > 1024u * 1024u || (raw_size & 1u) ||
        dm2_v1_boot_rect_word(raw, big_endian) != 0xfc0du) return 0;
    groups = dm2_v1_boot_rect_word(raw + 2u, big_endian);
    if (groups == 0u || groups > 256u ||
        4u + (size_t)groups * 4u > raw_size) return 0;
    pos = 4u + (size_t)groups * 4u;
    for (uint16_t i = 0u; i < groups; ++i) {
        uint16_t first = dm2_v1_boot_rect_word(raw + 4u + (size_t)i * 4u, big_endian);
        uint16_t last = dm2_v1_boot_rect_word(raw + 6u + (size_t)i * 4u, big_endian);
        if (last < first || (size_t)(last - first + 1u) >
            (raw_size - pos) / 8u) return 0;
        pos += (size_t)(last - first + 1u) * 8u;
    }
    host_words = (uint8_t *)malloc(raw_size);
    arena.bytes = (uint8_t *)malloc(raw_size * 4u + 4096u);
    if (!host_words || !arena.bytes) goto done;
    arena.capacity = raw_size * 4u + 4096u;
    arena.used = 0u;
    for (size_t i = 0u; i < raw_size; i += 2u) {
        uint16_t word = dm2_v1_boot_rect_word(raw + i, big_endian);
        memcpy(host_words + i, &word, sizeof(word));
    }
    memset(&callbacks, 0, sizeof(callbacks));
    callbacks.ctx = &arena;
    callbacks.alloc_freepool = dm2_v1_boot_mac_rect_alloc;
    dm2_v1_xrect_init(&state);
    memset(&head, 0, sizeof(head));
    state.rnodep_rectanglelist = &head;
    dm2_v1_compress_rects(&state, &callbacks, host_words, &head);
    if (dm2_v1_query_expanded_rect(&state, &callbacks,
                                   (int16_t)rect_id, &expanded) &&
        expanded.w > 0 && expanded.h > 0) {
        out->x = expanded.x;
        out->y = expanded.y;
        out->w = expanded.w;
        out->h = expanded.h;
        accepted = 1;
    }
done:
    free(arena.bytes);
    free(host_words);
    return accepted;
}
static int dm2_v1_boot_blit_anchor(int mode, int x0, int y0, int width,
                                   int height,
                                   DM2_V1_InterfaceRect *out);

static int dm2_v1_boot_startup_menu_event_rect(
    const uint8_t *raw,
    size_t raw_size,
    uint16_t rect_id,
    DM2_V1_InterfaceRect *out)
{
    DM2_V1_InterfaceRect current;
    DM2_V1_InterfaceRect next;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    /* skproject c_xrect.cpp QUERY_RECT keeps title-menu event rectangles in
     * the same compressed INTERFACE_GENERAL/0/dt04/0 table as HUD blit
     * chains. For input events, prefer the event chain itself over the HUD
     * drawable expansion path: 0xD7 is an anchor-backed event, while 0xD9 is
     * already a direct hit box. */
    if (!dm2_v1_boot_query_compressed_rect(raw, raw_size, rect_id,
                                           &current)) {
        memset(out, 0, sizeof(*out));
        return 0;
    }
    if (current.x > 0 && current.x <= 8 && current.y != 0 &&
        dm2_v1_boot_query_compressed_rect(raw, raw_size,
                                          (uint16_t)current.y, &next) &&
        next.x == 9 &&
        dm2_v1_boot_blit_anchor(current.x, current.w, current.h,
                                next.w, next.h, out)) {
        return 1;
    }
    *out = current;
    if (out->w <= 0 || out->h <= 0) {
        memset(out, 0, sizeof(*out));
        if (dm2_v1_boot_expand_hud_rect(raw, raw_size, rect_id, out) &&
            out->w > 0 && out->h > 0) {
            return 1;
        }
        memset(out, 0, sizeof(*out));
        return 0;
    }
    return 1;
}

int dm2_v1_boot_startup_execute_original_pointer_from_runtime_state(
    const DM2_V1_BootProfile *profile,
    int startup_menu_active,
    const char *startup_save_root,
    int resume_available,
    unsigned int slot_mask,
    int selected_row,
    int x,
    int y,
    int (*apply_session)(void *userdata, const DM2_V1_SessionState *session),
    void *apply_userdata,
    DM2_V1_StartupExecution *out_execution,
    DM2_V1_StartupHostActionReceipt *out_receipt)
{
    DM2_V1_StartupHostFacts facts;
    DM2_V1_StartupMenuPointerHitReceipt pointer_hit;
    DM2_V1_StartupAction action;

    if (!out_receipt || !startup_menu_active ||
        !dm2_v1_boot_startup_host_facts_from_runtime_state(
            profile, startup_menu_active, startup_save_root, resume_available,
            slot_mask, selected_row, &facts) ||
        !dm2_v1_boot_startup_menu_pointer_hit(
            (DM2_V1_BootProfile *)profile, x, y, &pointer_hit)) {
        return 0;
    }

    /* skproject SkWinCore.cpp HANDLE_UI_EVENT:32001-32021 maps 0xD7 to NEW
     * and 0xD9 to RESUME. Both rectangles came from INTERFACE_GENERAL raw4.
     * The source D9 branch opens SELECT_LOAD_GAME, whose ten rows are the
     * numbered SKSave slots; a standalone SKSave.dat is not one of those rows. */
    memset(&action, 0, sizeof(action));
    action.row = -1;
    action.slot = -1;
    if (pointer_hit.target == DM2_V1_STARTUP_POINTER_TARGET_NEW_GAME) {
        action.kind = DM2_V1_STARTUP_ACTION_NEW_GAME;
    } else if (pointer_hit.target == DM2_V1_STARTUP_POINTER_TARGET_RESUME_GAME &&
               facts.slot_mask != 0u &&
               dm2_v1_boot_uses_pc_interface(profile)) {
        action.kind = DM2_V1_STARTUP_ACTION_CONTINUE;
    } else {
        return 0;
    }
    return dm2_v1_startup_execute_action_from_host_facts_with_receipt(
        &action, &facts, apply_session, apply_userdata, out_execution,
        out_receipt);
}

int dm2_v1_boot_startup_presentation_build_from_runtime_state(
    const DM2_V1_BootProfile *profile,
    int startup_menu_active,
    const char *startup_save_root,
    int resume_available,
    unsigned int slot_mask,
    int selected_row,
    DM2_V1_StartupDrawCommand *out_commands,
    int max_commands)
{
    DM2_V1_StartupHostFacts facts;
    if (!out_commands || max_commands <= 0 || !startup_menu_active) {
        return 0;
    }
    if (!dm2_v1_boot_startup_host_facts_from_runtime_state(
            profile,
            startup_menu_active,
            startup_save_root,
            resume_available,
            slot_mask,
            selected_row,
            &facts)) {
        return 0;
    }
    return dm2_v1_startup_presentation_build_from_host_facts(
        &facts,
        out_commands,
        max_commands);
}

int dm2_v1_boot_startup_presentation_build_from_snapshot(
    const DM2_V1_BootRuntimeStartupSnapshot *snapshot,
    DM2_V1_StartupDrawCommand *out_commands,
    int max_commands)
{
    if (!snapshot) {
        return 0;
    }
    return dm2_v1_boot_startup_presentation_build_from_runtime_state(
        snapshot->profile,
        snapshot->startup_menu_active,
        snapshot->startup_save_root,
        snapshot->resume_available,
        snapshot->slot_mask,
        snapshot->selected_row,
        out_commands,
        max_commands);
}

int dm2_v1_boot_startup_view_model_from_snapshot(
    const DM2_V1_BootRuntimeStartupSnapshot *snapshot,
    void *out_commands,
    int max_commands,
    int *out_command_count,
    DM2_V1_StartupViewReceipt *out_view_receipt,
    char *out_phase,
    int out_phase_size,
    int *out_startup_active,
    char *out_animation,
    int out_animation_size,
    int *out_animation_active,
    int *out_title_frame,
    int *out_title_frame_max,
    int *out_title_ready)
{
    int command_count = 0;
    if (out_command_count) {
        *out_command_count = 0;
    }
    if (out_view_receipt) {
        memset(out_view_receipt, 0, sizeof(*out_view_receipt));
    }
    if (!snapshot) {
        return 0;
    }
    if (!snapshot->startup_menu_active) {
        if (out_view_receipt) {
            DM2_V1_StartupRuntimeHandoffReceipt *handoff =
                &out_view_receipt->runtime_handoff;
            memset(out_view_receipt, 0, sizeof(*out_view_receipt));
            out_view_receipt->valid = 1;
            out_view_receipt->render.valid = 1;
            out_view_receipt->render.hud_runtime_ready = 1;
            out_view_receipt->render.hud_overlay_suppressed = 0;
            (void)dm2_v1_startup_runtime_handoff_receipt_from_state(
                handoff,
                0,
                1);
        }
        if (out_command_count) {
            *out_command_count = 0;
        }
        (void)dm2_v1_boot_startup_presentation_receipt_from_snapshot(
            snapshot,
            out_phase,
            out_phase_size,
            out_startup_active,
            out_animation,
            out_animation_size,
            out_animation_active,
            out_title_frame,
            out_title_frame_max,
            out_title_ready);
        return 1;
    }
    if (out_commands && max_commands > 0) {
        if (out_view_receipt) {
            DM2_V1_StartupHostFacts facts;
            if (dm2_v1_boot_startup_host_facts_from_runtime_state(
                    snapshot->profile,
                    snapshot->startup_menu_active,
                    snapshot->startup_save_root,
                    snapshot->resume_available,
                    snapshot->slot_mask,
                    snapshot->selected_row,
                    &facts)) {
                (void)dm2_v1_startup_presentation_view_receipt_from_host_facts(
                    &facts,
                    1,
                    (DM2_V1_StartupDrawCommand *)out_commands,
                    max_commands,
                    out_view_receipt);
                command_count = out_view_receipt->command_count;
            }
        } else {
            command_count = dm2_v1_boot_startup_presentation_build_from_snapshot(
                snapshot,
                (DM2_V1_StartupDrawCommand *)out_commands,
                max_commands);
        }
        if (out_command_count) {
            *out_command_count = command_count;
        }
    }
    if (out_view_receipt && out_view_receipt->valid) {
        if (out_phase && out_phase_size > 0) {
            snprintf(out_phase,
                     (size_t)out_phase_size,
                     "%s",
                     out_view_receipt->runtime_handoff.animation);
        }
        if (out_startup_active) {
            *out_startup_active =
                out_view_receipt->runtime_handoff.startup_menu_active;
        }
        if (out_animation && out_animation_size > 0) {
            snprintf(out_animation,
                     (size_t)out_animation_size,
                     "%s",
                     out_view_receipt->runtime_handoff.animation);
        }
        if (out_animation_active) {
            *out_animation_active =
                out_view_receipt->runtime_handoff.animation_active;
        }
        if (out_title_frame) {
            *out_title_frame = out_view_receipt->runtime_handoff.title_frame;
        }
        if (out_title_frame_max) {
            *out_title_frame_max =
                out_view_receipt->runtime_handoff.title_frame_max;
        }
        if (out_title_ready) {
            *out_title_ready = out_view_receipt->runtime_handoff.title_ready;
        }
    } else {
        (void)dm2_v1_boot_startup_presentation_receipt_from_snapshot(
            snapshot,
            out_phase,
            out_phase_size,
            out_startup_active,
            out_animation,
            out_animation_size,
            out_animation_active,
            out_title_frame,
            out_title_frame_max,
            out_title_ready);
    }
    return 1;
}

void dm2_v1_boot_startup_view_model_clear(
    DM2_V1_BootStartupViewModel *out_view_model)
{
    if (!out_view_model) {
        return;
    }
    memset(out_view_model, 0, sizeof(*out_view_model));
}

static void dm2_v1_boot_startup_full_start_receipt_clear(
    DM2_V1_BootStartupFullStartReceipt *receipt)
{
    if (receipt) {
        memset(receipt, 0, sizeof(*receipt));
    }
}

static void dm2_v1_boot_startup_host_view_receipt_clear(
    DM2_V1_BootStartupHostViewReceipt *receipt)
{
    if (receipt) {
        memset(receipt, 0, sizeof(*receipt));
    }
}

static int dm2_v1_boot_startup_static_menu_timing_ready(
    const DM2_V1_BootStartupFullStartReceipt *receipt)
{
    return receipt &&
           receipt->title_animation_tick == 0 &&
           receipt->title_frame == 0 &&
           receipt->title_frame_max == 0 &&
           receipt->title_frame_duration_ticks == 0 &&
           receipt->title_cycle_ticks == 1 &&
           receipt->title_cycle_position_tick == 0 &&
           receipt->title_frame_start_tick == 0 &&
           receipt->title_next_frame_tick == 1 &&
           receipt->title_frame_elapsed_ticks == 0 &&
           receipt->title_frame_remaining_ticks == 1 &&
           receipt->title_cycle_remaining_ticks == 1;
}

static uint32_t dm2_v1_boot_packaged_capture_hash_step(uint32_t hash,
                                                       uint32_t value)
{
    hash ^= value + 0x9e3779b9u + (hash << 6) + (hash >> 2);
    return hash ? hash : 1u;
}

/* SkWinCore::EXTENDED_LOAD_SPELLS_DEFINITION scans the 254 custom SPELL_DEF
 * slots, admits a slot only when rune 1 is nonzero, and then reads words
 * 2..7 plus dtText/0x18. Keep the raw GDAT result inside boot receipt flow;
 * no Firestaff-local spell table is allowed to stand in for these records. */
static int dm2_v1_boot_extended_spells_definition_receipt(
    DM2_V1_BootProfile *profile,
    DM2_V1_ExtendedSpellsDefinitionReceipt *out_receipt)
{
    DM2_V1_BootGraphicsDat *gfx;
    uint32_t hash = 0x4553504cu;
    uint32_t count = 0u;
    uint32_t index;

    if (out_receipt) {
        memset(out_receipt, 0, sizeof(*out_receipt));
    }
    if (!profile || !profile->graphics_dat || !out_receipt) {
        return 0;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    for (index = 0u; index < 254u; ++index) {
        uint16_t words[7];
        const uint8_t *name;
        size_t name_size = 0u;
        uint32_t field;

        if (!dm2_v1_asset_load_word_value(
                &gfx->loader, DM2_GDAT_CATEGORY_SPELL_DEF,
                (int)index, 1, &words[0]) || words[0] == 0u) {
            continue;
        }
        for (field = 2u; field <= 7u; ++field) {
            if (!dm2_v1_asset_load_word_value(
                    &gfx->loader, DM2_GDAT_CATEGORY_SPELL_DEF,
                    (int)index, (int)field, &words[field - 1u])) {
                return 0;
            }
        }
        name = dm2_v1_asset_load_text_sized(
            &gfx->loader, DM2_GDAT_CATEGORY_SPELL_DEF, (int)index,
            0x18, &name_size);
        if (!name || name_size == 0u) {
            return 0;
        }
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, index);
        for (field = 0u; field < 7u; ++field) {
            hash = dm2_v1_boot_packaged_capture_hash_step(hash, words[field]);
        }
        for (field = 0u; field < name_size; ++field) {
            hash = dm2_v1_boot_packaged_capture_hash_step(hash, name[field]);
        }
        hash = dm2_v1_boot_packaged_capture_hash_step(hash,
                                                       (uint32_t)name_size);
        ++count;
    }
    if (count == 0u) {
        return 1;
    }
    out_receipt->loaded = 1;
    out_receipt->spell_count = count;
    out_receipt->gdat_hash = hash;
    return 1;
}

void dm2_v1_boot_startup_packaged_capture_proof_init(
    DM2_V1_BootStartupPackagedCaptureProof *proof)
{
    if (proof) {
        memset(proof, 0, sizeof(*proof));
    }
}

static int dm2_v1_boot_startup_fill_full_start_receipt(
    const DM2_V1_BootRuntimeStartupSnapshot *snapshot,
    DM2_V1_BootStartupViewModel *view_model)
{
    DM2_V1_BootStartupFullStartReceipt *receipt;
    const DM2_V1_StartupRuntimeHandoffReceipt *handoff;
    const DM2_V1_StartupRenderReceipt *render;
    int hud_raw_gdat_interface_count = 0;

    if (!snapshot || !view_model ||
        !view_model->view_receipt.valid ||
        !view_model->view_receipt.runtime_handoff.valid) {
        return 0;
    }
    receipt = &view_model->full_start_receipt;
    handoff = &view_model->view_receipt.runtime_handoff;
    render = &view_model->view_receipt.render;
    dm2_v1_boot_startup_full_start_receipt_clear(receipt);
    receipt->valid = 1;
    receipt->startup_menu_active = handoff->startup_menu_active;
    receipt->title_animation_tick = handoff->title_animation_tick;
    receipt->title_frame = handoff->title_frame;
    receipt->title_frame_max = handoff->title_frame_max;
    receipt->title_frame_duration_ticks =
        handoff->title_frame_duration_ticks;
    receipt->title_ready = handoff->title_ready;
    receipt->title_gdat_category = render->title_gdat_category;
    receipt->title_gdat_index = render->title_gdat_index;
    receipt->title_gdat_field = render->title_gdat_field;
    receipt->title_backdrop_ready = render->title_backdrop_ready;
    receipt->hud_overlay_suppressed = render->hud_overlay_suppressed;
    receipt->hud_runtime_ready = handoff->hud_runtime_ready;
    receipt->runtime_menu_ready = handoff->runtime_menu_ready;
    receipt->runtime_action_ready = handoff->runtime_action_ready;
    receipt->first_hud_frame_ready = handoff->first_hud_frame_ready;
    receipt->full_start_graphics_ready = render->full_start_graphics_ready;
    receipt->title_gdat_asset_ready = view_model->title_gdat_asset_ready;
    receipt->title_gdat_asset_w = view_model->title_gdat_asset_w;
    receipt->title_gdat_asset_h = view_model->title_gdat_asset_h;
    receipt->title_gdat_asset_stride = view_model->title_gdat_asset_stride;
    receipt->menu_gdat_category = render->menu_gdat_category;
    receipt->menu_gdat_index = render->menu_gdat_index;
    receipt->menu_gdat_field = render->menu_gdat_field;
    if (receipt->startup_menu_active &&
        receipt->title_frame_duration_ticks > 0 &&
        receipt->title_frame_max > 0) {
        int duration = receipt->title_frame_duration_ticks;
        receipt->title_cycle_ticks =
            duration * (receipt->title_frame_max + 1);
        receipt->title_cycle_position_tick =
            receipt->title_animation_tick % receipt->title_cycle_ticks;
        receipt->title_frame =
            receipt->title_cycle_position_tick / duration;
        receipt->title_frame_start_tick = receipt->title_frame * duration;
        receipt->title_next_frame_tick = receipt->title_frame_start_tick +
                                         duration;
        receipt->title_frame_elapsed_ticks =
            receipt->title_cycle_position_tick - receipt->title_frame_start_tick;
        receipt->title_frame_remaining_ticks =
            receipt->title_next_frame_tick -
            receipt->title_cycle_position_tick;
        receipt->title_cycle_remaining_ticks =
            receipt->title_cycle_ticks -
            receipt->title_cycle_position_tick;
    } else if (receipt->startup_menu_active) {
        receipt->title_cycle_ticks = 1;
        receipt->title_cycle_position_tick = 0;
        receipt->title_frame_start_tick = 0;
        receipt->title_next_frame_tick = 1;
        receipt->title_frame_elapsed_ticks = 0;
        receipt->title_frame_remaining_ticks = 1;
        receipt->title_cycle_remaining_ticks = 1;
    }
    receipt->exact_title_timing_ready =
        dm2_v1_boot_startup_static_menu_timing_ready(receipt);
    receipt->menu_row_count = render->row_count;
    receipt->menu_text_count = render->menu_text_count;
    receipt->selectable_text_count = render->selectable_text_count;
    receipt->selected_highlight_count = render->selected_highlight_count;
    receipt->menu_panel_ready = 1;
    receipt->startup_menu_assets_ready =
        receipt->title_backdrop_ready &&
        receipt->menu_gdat_field == DM2_GDAT_TITLE_MENU_SCREEN_FIELD;
    receipt->full_start_real_asset_ready =
        receipt->full_start_graphics_ready &&
        receipt->title_gdat_asset_ready &&
        receipt->startup_menu_assets_ready &&
        receipt->hud_overlay_suppressed &&
        receipt->hud_runtime_ready;
    if (snapshot->profile &&
        !dm2_v1_boot_extended_spells_definition_receipt(
            (DM2_V1_BootProfile *)snapshot->profile,
            &receipt->extended_spells)) {
        return 0;
    }
    if (snapshot && snapshot->profile &&
        dm2_v1_boot_gdat_raw_asset_proof(
            (DM2_V1_BootProfile *)snapshot->profile,
            receipt->title_gdat_category,
            receipt->title_gdat_index,
            receipt->title_gdat_field,
            0x32545257u,
            &receipt->title_raw_gdat_hash,
            &receipt->title_raw_gdat_byte_count) &&
        dm2_v1_boot_gdat_raw_asset_proof(
            (DM2_V1_BootProfile *)snapshot->profile,
            receipt->menu_gdat_category,
            receipt->menu_gdat_index,
            receipt->menu_gdat_field,
            0x324d5257u,
            &receipt->menu_raw_gdat_hash,
            &receipt->menu_raw_gdat_byte_count)) {
        receipt->title_menu_raw_gdat_capture_ready =
            receipt->title_raw_gdat_hash != 0u &&
            receipt->title_raw_gdat_byte_count > 0u &&
            receipt->menu_raw_gdat_hash != 0u &&
            receipt->menu_raw_gdat_byte_count > 0u;
    }
    if (snapshot && snapshot->profile) {
        uint32_t title_decoded_hash = 0x32544443u;
        uint32_t title_decoded_pixels = 0u;
        uint32_t menu_decoded_hash = 0x324d4443u;
        uint32_t menu_decoded_pixels = 0u;
        if (dm2_v1_boot_runtime_decoded_gdat_hash_add(
                (DM2_V1_BootProfile *)snapshot->profile,
                receipt->title_gdat_category,
                receipt->title_gdat_index,
                receipt->title_gdat_field,
                &title_decoded_hash,
                &title_decoded_pixels) &&
            dm2_v1_boot_runtime_decoded_gdat_hash_add(
                (DM2_V1_BootProfile *)snapshot->profile,
                receipt->menu_gdat_category,
                receipt->menu_gdat_index,
                receipt->menu_gdat_field,
                &menu_decoded_hash,
                &menu_decoded_pixels)) {
            receipt->title_decoded_gdat_hash = title_decoded_hash;
            receipt->title_decoded_gdat_pixel_count = title_decoded_pixels;
            receipt->menu_decoded_gdat_hash = menu_decoded_hash;
            receipt->menu_decoded_gdat_pixel_count = menu_decoded_pixels;
            receipt->title_menu_decoded_gdat_capture_ready =
                receipt->title_decoded_gdat_hash != 0u &&
                receipt->title_decoded_gdat_pixel_count == 320u * 200u &&
                receipt->menu_decoded_gdat_hash != 0u &&
                receipt->menu_decoded_gdat_pixel_count == 320u * 200u;
        }
    }
    if (snapshot && snapshot->profile) {
        if (dm2_v1_boot_runtime_raw_gdat_hud_probe(
                (DM2_V1_BootProfile *)snapshot->profile,
                &receipt->hud_raw_gdat_portrait_count,
                &receipt->hud_raw_gdat_portrait_hash,
                &receipt->hud_raw_gdat_portrait_byte_count,
                &receipt->hud_raw_gdat_core_hash,
                &receipt->hud_raw_gdat_core_byte_count,
                &hud_raw_gdat_interface_count)) {
            receipt->hud_raw_gdat_capture_ready = 1;
        }
    }
    if (receipt->hud_raw_gdat_capture_ready) {
        receipt->full_start_real_asset_ready =
            receipt->full_start_real_asset_ready &&
            receipt->title_menu_raw_gdat_capture_ready &&
            receipt->title_menu_decoded_gdat_capture_ready &&
            receipt->hud_raw_gdat_portrait_count >= 4 &&
            receipt->hud_raw_gdat_portrait_hash != 0u &&
            receipt->hud_raw_gdat_portrait_byte_count > 0u &&
            receipt->hud_raw_gdat_core_hash != 0u &&
            receipt->hud_raw_gdat_core_byte_count > 0u &&
            hud_raw_gdat_interface_count >= 3;
    }
    /* skproject/SKWIN title/menu startup keeps title timing, GDAT title art,
     * HUD suppression, and runtime handoff as one boot boundary. M11 can use
     * this receipt directly instead of combining command counts and flags. */
    (void)snapshot;
    return 1;
}

int dm2_v1_boot_startup_packaged_capture_proof_from_host_view(
    const DM2_V1_BootStartupHostViewReceipt *host_view,
    DM2_V1_BootStartupPackagedCaptureProof *out_proof)
{
    uint32_t hash = 0x324d3255u;
    const DM2_V1_BootStartupFullStartReceipt *full_start;

    dm2_v1_boot_startup_packaged_capture_proof_init(out_proof);
    if (!host_view || !out_proof || !host_view->valid) {
        return 0;
    }
    full_start = &host_view->full_start;
    out_proof->host_view_valid = host_view->valid;
    out_proof->full_start_valid = full_start->valid;
    out_proof->draw_startup_menu = host_view->draw_startup_menu;
    out_proof->command_count = host_view->command_count;
    out_proof->selected_row = host_view->selected_row;
    out_proof->title_animation_tick = host_view->title_animation_tick;
    out_proof->title_frame = host_view->title_frame;
    out_proof->title_frame_max = host_view->title_frame_max;
    out_proof->title_frame_duration_ticks =
        host_view->title_frame_duration_ticks;
    out_proof->title_ready = host_view->title_ready;
    out_proof->title_cycle_ticks = host_view->title_cycle_ticks;
    out_proof->title_cycle_position_tick =
        host_view->title_cycle_position_tick;
    out_proof->title_frame_start_tick = host_view->title_frame_start_tick;
    out_proof->title_next_frame_tick = host_view->title_next_frame_tick;
    out_proof->title_frame_elapsed_ticks =
        host_view->title_frame_elapsed_ticks;
    out_proof->title_frame_remaining_ticks =
        host_view->title_frame_remaining_ticks;
    out_proof->title_cycle_remaining_ticks =
        host_view->title_cycle_remaining_ticks;
    out_proof->exact_title_timing_ready =
        host_view->exact_title_timing_ready;
    out_proof->title_gdat_category = full_start->title_gdat_category;
    out_proof->title_gdat_index = full_start->title_gdat_index;
    out_proof->title_gdat_field = full_start->title_gdat_field;
    out_proof->title_gdat_asset_ready =
        host_view->title_gdat_asset_ready;
    out_proof->title_gdat_asset_w = host_view->title_gdat_asset_w;
    out_proof->title_gdat_asset_h = host_view->title_gdat_asset_h;
    out_proof->title_gdat_asset_stride =
        host_view->title_gdat_asset_stride;
    out_proof->menu_gdat_category = full_start->menu_gdat_category;
    out_proof->menu_gdat_index = full_start->menu_gdat_index;
    out_proof->menu_gdat_field = full_start->menu_gdat_field;
    out_proof->title_menu_raw_gdat_capture_ready =
        full_start->title_menu_raw_gdat_capture_ready;
    out_proof->title_raw_gdat_hash = full_start->title_raw_gdat_hash;
    out_proof->title_raw_gdat_byte_count =
        full_start->title_raw_gdat_byte_count;
    out_proof->menu_raw_gdat_hash = full_start->menu_raw_gdat_hash;
    out_proof->menu_raw_gdat_byte_count =
        full_start->menu_raw_gdat_byte_count;
    out_proof->title_menu_decoded_gdat_capture_ready =
        full_start->title_menu_decoded_gdat_capture_ready;
    out_proof->title_decoded_gdat_hash =
        full_start->title_decoded_gdat_hash;
    out_proof->title_decoded_gdat_pixel_count =
        full_start->title_decoded_gdat_pixel_count;
    out_proof->menu_decoded_gdat_hash =
        full_start->menu_decoded_gdat_hash;
    out_proof->menu_decoded_gdat_pixel_count =
        full_start->menu_decoded_gdat_pixel_count;
    out_proof->menu_row_count = host_view->menu_row_count;
    out_proof->menu_text_count = host_view->menu_text_count;
    out_proof->selectable_text_count = host_view->selectable_text_count;
    out_proof->selected_highlight_count =
        host_view->selected_highlight_count;
    out_proof->menu_panel_ready = host_view->menu_panel_ready;
    out_proof->startup_menu_assets_ready =
        host_view->startup_menu_assets_ready;
    out_proof->hud_overlay_suppressed = host_view->hud_overlay_suppressed;
    out_proof->hud_runtime_ready = host_view->hud_runtime_ready;
    out_proof->hud_raw_gdat_capture_ready =
        full_start->hud_raw_gdat_capture_ready;
    out_proof->hud_raw_gdat_portrait_count =
        full_start->hud_raw_gdat_portrait_count;
    out_proof->hud_raw_gdat_portrait_hash =
        full_start->hud_raw_gdat_portrait_hash;
    out_proof->hud_raw_gdat_portrait_byte_count =
        full_start->hud_raw_gdat_portrait_byte_count;
    out_proof->hud_raw_gdat_core_hash =
        full_start->hud_raw_gdat_core_hash;
    out_proof->hud_raw_gdat_core_byte_count =
        full_start->hud_raw_gdat_core_byte_count;
    out_proof->extended_spells = host_view->extended_spells;
    out_proof->first_hud_frame_ready = host_view->first_hud_frame_ready;
    out_proof->status_scope = host_view->status_scope;
    out_proof->status = host_view->status;
    out_proof->title_capture_ready =
        host_view->exact_title_timing_ready &&
        full_start->title_backdrop_ready &&
        host_view->title_gdat_asset_ready &&
        host_view->title_gdat_asset_w > 0 &&
        host_view->title_gdat_asset_h > 0 &&
        host_view->title_gdat_asset_stride >=
            host_view->title_gdat_asset_w;
    out_proof->menu_capture_ready = host_view->startup_menu_assets_ready;
    out_proof->hud_handoff_capture_ready =
        host_view->startup_hud_handoff_ready;
    out_proof->runtime_handoff_capture_ready =
        host_view->runtime_handoff_ready;
    out_proof->m11_consumer_ready =
        host_view->m11_host_view_ready &&
        ((host_view->draw_startup_menu &&
          out_proof->exact_title_timing_ready &&
          out_proof->menu_capture_ready &&
          out_proof->hud_handoff_capture_ready) ||
         out_proof->runtime_handoff_capture_ready);

    /* skproject/SKWIN startup title capture is one package: exact title
     * timing, GDAT title bitmap, menu panel/text, and HUD/runtime handoff.
     * The hash gives M11/tests a stable receipt without reading loose fields. */
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->draw_startup_menu);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->command_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->selected_row);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->title_animation_tick);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->title_frame);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->title_frame_duration_ticks);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->title_cycle_position_tick);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->title_frame_start_tick);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->title_next_frame_tick);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->title_frame_elapsed_ticks);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->title_frame_remaining_ticks);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->title_gdat_category);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->title_gdat_index);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->title_gdat_field);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->title_gdat_asset_w);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->title_gdat_asset_h);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->menu_gdat_category);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->menu_gdat_field);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->title_menu_raw_gdat_capture_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        out_proof->title_raw_gdat_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        out_proof->title_raw_gdat_byte_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        out_proof->menu_raw_gdat_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        out_proof->menu_raw_gdat_byte_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->title_menu_decoded_gdat_capture_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        out_proof->title_decoded_gdat_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        out_proof->title_decoded_gdat_pixel_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        out_proof->menu_decoded_gdat_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        out_proof->menu_decoded_gdat_pixel_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->menu_row_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->menu_text_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->hud_overlay_suppressed);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->hud_runtime_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->hud_raw_gdat_capture_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->hud_raw_gdat_portrait_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        out_proof->hud_raw_gdat_portrait_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        out_proof->hud_raw_gdat_core_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        (uint32_t)out_proof->extended_spells.loaded);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        out_proof->extended_spells.spell_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
        out_proof->extended_spells.gdat_hash);
    out_proof->packaged_capture_hash = hash;
    out_proof->valid =
        out_proof->host_view_valid &&
        out_proof->full_start_valid &&
        out_proof->m11_consumer_ready &&
        (!full_start->full_start_real_asset_ready ||
         (out_proof->title_menu_raw_gdat_capture_ready &&
          out_proof->title_raw_gdat_hash != 0u &&
          out_proof->title_raw_gdat_byte_count > 0u &&
          out_proof->menu_raw_gdat_hash != 0u &&
          out_proof->menu_raw_gdat_byte_count > 0u)) &&
        out_proof->packaged_capture_hash != 0u;
    return out_proof->valid;
}

void dm2_v1_boot_startup_packaged_full_start_receipt_init(
    DM2_V1_BootStartupPackagedFullStartReceipt *receipt)
{
    if (receipt) {
        memset(receipt, 0, sizeof(*receipt));
    }
}

int dm2_v1_boot_startup_packaged_full_start_receipt_from_host_view(
    const DM2_V1_BootStartupHostViewReceipt *host_view,
    DM2_V1_BootStartupPackagedFullStartReceipt *out_receipt)
{
    uint32_t hash = 0x32465354u;
    const DM2_V1_BootStartupFullStartReceipt *full_start;
    DM2_V1_BootStartupPackagedCaptureProof capture_proof;

    dm2_v1_boot_startup_packaged_full_start_receipt_init(out_receipt);
    if (!host_view || !out_receipt || !host_view->valid ||
        !host_view->full_start.valid ||
        !dm2_v1_boot_startup_packaged_capture_proof_from_host_view(
            host_view,
            &capture_proof)) {
        return 0;
    }
    full_start = &host_view->full_start;
    out_receipt->full_start = *full_start;
    out_receipt->capture_proof = capture_proof;
    out_receipt->full_start_valid = full_start->valid;
    out_receipt->capture_proof_valid = capture_proof.valid;
    out_receipt->full_start_graphics_ready =
        full_start->full_start_graphics_ready;
    out_receipt->full_start_real_asset_ready =
        full_start->full_start_real_asset_ready;
    out_receipt->exact_title_timing_ready =
        capture_proof.exact_title_timing_ready;
    out_receipt->title_capture_ready = capture_proof.title_capture_ready;
    out_receipt->menu_capture_ready = capture_proof.menu_capture_ready;
    out_receipt->hud_handoff_capture_ready =
        capture_proof.hud_handoff_capture_ready;
    out_receipt->runtime_handoff_capture_ready =
        capture_proof.runtime_handoff_capture_ready;
    out_receipt->m11_consumer_ready = capture_proof.m11_consumer_ready;
    out_receipt->title_ready = capture_proof.title_ready;
    out_receipt->runtime_menu_ready = full_start->runtime_menu_ready;
    out_receipt->runtime_action_ready = full_start->runtime_action_ready;
    out_receipt->first_hud_frame_ready = full_start->first_hud_frame_ready;
    out_receipt->startup_menu_active = full_start->startup_menu_active;
    out_receipt->draw_startup_menu = capture_proof.draw_startup_menu;
    out_receipt->command_count = capture_proof.command_count;
    out_receipt->selected_row = capture_proof.selected_row;
    out_receipt->title_animation_tick = capture_proof.title_animation_tick;
    out_receipt->title_frame = capture_proof.title_frame;
    out_receipt->title_frame_max = capture_proof.title_frame_max;
    out_receipt->title_frame_duration_ticks =
        capture_proof.title_frame_duration_ticks;
    out_receipt->title_cycle_ticks = capture_proof.title_cycle_ticks;
    out_receipt->title_cycle_position_tick =
        capture_proof.title_cycle_position_tick;
    out_receipt->title_frame_start_tick =
        capture_proof.title_frame_start_tick;
    out_receipt->title_next_frame_tick = capture_proof.title_next_frame_tick;
    out_receipt->title_frame_elapsed_ticks =
        capture_proof.title_frame_elapsed_ticks;
    out_receipt->title_frame_remaining_ticks =
        capture_proof.title_frame_remaining_ticks;
    out_receipt->title_cycle_remaining_ticks =
        capture_proof.title_cycle_remaining_ticks;
    out_receipt->title_gdat_category = capture_proof.title_gdat_category;
    out_receipt->title_gdat_index = capture_proof.title_gdat_index;
    out_receipt->title_gdat_field = capture_proof.title_gdat_field;
    out_receipt->title_gdat_asset_ready =
        capture_proof.title_gdat_asset_ready;
    out_receipt->title_gdat_asset_w = capture_proof.title_gdat_asset_w;
    out_receipt->title_gdat_asset_h = capture_proof.title_gdat_asset_h;
    out_receipt->title_gdat_asset_stride =
        capture_proof.title_gdat_asset_stride;
    out_receipt->menu_gdat_category = capture_proof.menu_gdat_category;
    out_receipt->menu_gdat_index = capture_proof.menu_gdat_index;
    out_receipt->menu_gdat_field = capture_proof.menu_gdat_field;
    out_receipt->title_menu_raw_gdat_capture_ready =
        capture_proof.title_menu_raw_gdat_capture_ready;
    out_receipt->title_raw_gdat_hash = capture_proof.title_raw_gdat_hash;
    out_receipt->title_raw_gdat_byte_count =
        capture_proof.title_raw_gdat_byte_count;
    out_receipt->menu_raw_gdat_hash = capture_proof.menu_raw_gdat_hash;
    out_receipt->menu_raw_gdat_byte_count =
        capture_proof.menu_raw_gdat_byte_count;
    out_receipt->title_menu_decoded_gdat_capture_ready =
        capture_proof.title_menu_decoded_gdat_capture_ready;
    out_receipt->title_decoded_gdat_hash =
        capture_proof.title_decoded_gdat_hash;
    out_receipt->title_decoded_gdat_pixel_count =
        capture_proof.title_decoded_gdat_pixel_count;
    out_receipt->menu_decoded_gdat_hash =
        capture_proof.menu_decoded_gdat_hash;
    out_receipt->menu_decoded_gdat_pixel_count =
        capture_proof.menu_decoded_gdat_pixel_count;
    out_receipt->menu_row_count = capture_proof.menu_row_count;
    out_receipt->menu_text_count = capture_proof.menu_text_count;
    out_receipt->selectable_text_count =
        capture_proof.selectable_text_count;
    out_receipt->selected_highlight_count =
        capture_proof.selected_highlight_count;
    out_receipt->menu_panel_ready = capture_proof.menu_panel_ready;
    out_receipt->startup_menu_assets_ready =
        capture_proof.startup_menu_assets_ready;
    out_receipt->hud_overlay_suppressed =
        capture_proof.hud_overlay_suppressed;
    out_receipt->hud_runtime_ready = capture_proof.hud_runtime_ready;
    out_receipt->hud_raw_gdat_capture_ready =
        capture_proof.hud_raw_gdat_capture_ready;
    out_receipt->hud_raw_gdat_portrait_count =
        capture_proof.hud_raw_gdat_portrait_count;
    out_receipt->hud_raw_gdat_portrait_hash =
        capture_proof.hud_raw_gdat_portrait_hash;
    out_receipt->hud_raw_gdat_portrait_byte_count =
        capture_proof.hud_raw_gdat_portrait_byte_count;
    out_receipt->hud_raw_gdat_core_hash =
        capture_proof.hud_raw_gdat_core_hash;
    out_receipt->hud_raw_gdat_core_byte_count =
        capture_proof.hud_raw_gdat_core_byte_count;
    out_receipt->extended_spells = capture_proof.extended_spells;
    out_receipt->status_scope = capture_proof.status_scope;
    out_receipt->status = capture_proof.status;

    /* skproject/SKWIN title startup is treated as one full-start package:
     * exact timing, real GDAT title/menu proof, HUD suppression, and host
     * consumer readiness. Host callers can consume this instead of pairing
     * full_start and capture_proof fields manually. */
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, capture_proof.packaged_capture_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->full_start_graphics_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->full_start_real_asset_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->title_capture_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->title_menu_raw_gdat_capture_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->title_raw_gdat_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->title_raw_gdat_byte_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->menu_raw_gdat_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->menu_raw_gdat_byte_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->title_menu_decoded_gdat_capture_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->title_decoded_gdat_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->title_decoded_gdat_pixel_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->menu_decoded_gdat_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->menu_decoded_gdat_pixel_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->menu_capture_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->hud_handoff_capture_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->hud_raw_gdat_capture_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->hud_raw_gdat_portrait_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->hud_raw_gdat_core_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->extended_spells.loaded);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->extended_spells.spell_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->extended_spells.gdat_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->first_hud_frame_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->runtime_action_ready);
    out_receipt->packaged_full_start_hash = hash;
    out_receipt->valid =
        out_receipt->full_start_valid &&
        out_receipt->capture_proof_valid &&
        out_receipt->exact_title_timing_ready &&
        (!out_receipt->full_start_real_asset_ready ||
         (out_receipt->title_menu_raw_gdat_capture_ready &&
          out_receipt->title_raw_gdat_hash != 0u &&
          out_receipt->title_raw_gdat_byte_count > 0u &&
          out_receipt->menu_raw_gdat_hash != 0u &&
          out_receipt->menu_raw_gdat_byte_count > 0u &&
          out_receipt->title_menu_decoded_gdat_capture_ready)) &&
        out_receipt->menu_capture_ready &&
        out_receipt->m11_consumer_ready &&
        out_receipt->packaged_full_start_hash != 0u;
    return out_receipt->valid;
}

static int dm2_v1_boot_startup_fill_host_view_receipt(
    DM2_V1_BootStartupViewModel *view_model)
{
    DM2_V1_BootStartupHostViewReceipt *receipt;
    const DM2_V1_BootStartupFullStartReceipt *full_start;

    if (!view_model || !view_model->full_start_receipt.valid) {
        return 0;
    }
    receipt = &view_model->host_view_receipt;
    full_start = &view_model->full_start_receipt;
    dm2_v1_boot_startup_host_view_receipt_clear(receipt);
    receipt->valid = 1;
    receipt->command_count = view_model->command_count;
    receipt->selected_row = view_model->view_receipt.menu_state.selected_row;
    receipt->render_commands_ready = view_model->command_count > 0;
    receipt->menu_state_ready =
        view_model->view_receipt.menu_state.row_count > 0 &&
        view_model->view_receipt.menu_state.selected_row >= 0 &&
        view_model->view_receipt.menu_state.selected_row <
            view_model->view_receipt.menu_state.row_count;
    receipt->row_selection_ready = receipt->menu_state_ready;
    receipt->resume_menu_ready =
        view_model->view_receipt.render.resume_menu_ready;
    receipt->save_slot_menu_ready =
        view_model->view_receipt.render.save_slot_menu_ready;
    receipt->new_game_menu_ready =
        view_model->view_receipt.render.new_game_menu_ready;
    receipt->title_timing_ready =
        full_start->startup_menu_active &&
        full_start->exact_title_timing_ready;
    receipt->title_asset_ready =
        full_start->full_start_real_asset_ready
            ? 1
            : full_start->title_backdrop_ready;
    receipt->title_menu_ready =
        receipt->title_timing_ready &&
        receipt->title_asset_ready &&
        receipt->new_game_menu_ready;
    receipt->title_animation_tick = full_start->title_animation_tick;
    receipt->draw_startup_menu =
        full_start->startup_menu_active &&
        full_start->full_start_graphics_ready &&
        full_start->hud_overlay_suppressed;
    receipt->title_frame = full_start->title_frame;
    receipt->title_frame_max = full_start->title_frame_max;
    receipt->title_frame_duration_ticks =
        full_start->title_frame_duration_ticks;
    receipt->title_ready = full_start->title_ready;
    receipt->title_gdat_asset_ready = full_start->title_gdat_asset_ready;
    receipt->title_gdat_asset_w = full_start->title_gdat_asset_w;
    receipt->title_gdat_asset_h = full_start->title_gdat_asset_h;
    receipt->title_gdat_asset_stride = full_start->title_gdat_asset_stride;
    receipt->full_start_real_asset_ready =
        full_start->full_start_real_asset_ready;
    receipt->title_cycle_ticks = full_start->title_cycle_ticks;
    receipt->title_cycle_position_tick =
        full_start->title_cycle_position_tick;
    receipt->title_frame_start_tick = full_start->title_frame_start_tick;
    receipt->title_next_frame_tick = full_start->title_next_frame_tick;
    receipt->title_frame_elapsed_ticks =
        full_start->title_frame_elapsed_ticks;
    receipt->title_frame_remaining_ticks =
        full_start->title_frame_remaining_ticks;
    receipt->title_cycle_remaining_ticks =
        full_start->title_cycle_remaining_ticks;
    receipt->exact_title_timing_ready = full_start->exact_title_timing_ready;
    receipt->menu_row_count = full_start->menu_row_count;
    receipt->menu_text_count = full_start->menu_text_count;
    receipt->selectable_text_count = full_start->selectable_text_count;
    receipt->selected_highlight_count = full_start->selected_highlight_count;
    receipt->menu_panel_ready = full_start->menu_panel_ready;
    receipt->startup_menu_assets_ready =
        full_start->startup_menu_assets_ready;
    receipt->hud_overlay_suppressed = full_start->hud_overlay_suppressed;
    receipt->hud_runtime_ready = full_start->hud_runtime_ready;
    receipt->runtime_menu_ready = full_start->runtime_menu_ready;
    receipt->runtime_action_ready = full_start->runtime_action_ready;
    receipt->first_hud_frame_ready = full_start->first_hud_frame_ready;
    receipt->extended_spells = full_start->extended_spells;
    receipt->startup_hud_handoff_ready =
        receipt->draw_startup_menu &&
        receipt->hud_overlay_suppressed &&
        receipt->hud_runtime_ready &&
        !receipt->first_hud_frame_ready;
    receipt->runtime_handoff_ready =
        full_start->title_ready &&
        receipt->runtime_action_ready &&
        receipt->first_hud_frame_ready;
    receipt->m11_host_view_ready =
        receipt->valid &&
        receipt->exact_title_timing_ready &&
        ((receipt->draw_startup_menu &&
          receipt->startup_menu_assets_ready &&
          receipt->startup_hud_handoff_ready) ||
         receipt->runtime_handoff_ready);
    receipt->status_scope =
        receipt->draw_startup_menu ? "STARTUP" : "RUNTIME";
    /* M11 may use the structured scope to select a flow, but must not render
     * a host-authored label while the original status-panel text owner is
     * absent. */
    receipt->status = NULL;
    receipt->log_line = NULL;
    receipt->full_start = *full_start;
    receipt->capture_proof_valid =
        dm2_v1_boot_startup_packaged_capture_proof_from_host_view(
            receipt,
            &receipt->capture_proof);
    /* M11 host consumption contract: callers gate startup drawing and probe
     * state on this receipt, not on ad-hoc command-count/HUD flag checks. */
    return 1;
}

int dm2_v1_boot_startup_view_model_receipt_from_snapshot(
    const DM2_V1_BootRuntimeStartupSnapshot *snapshot,
    DM2_V1_BootStartupViewModel *out_view_model)
{
    int ok;
    if (!snapshot || !out_view_model) {
        return 0;
    }
    dm2_v1_boot_startup_view_model_clear(out_view_model);
    ok = dm2_v1_boot_startup_view_model_from_snapshot(
        snapshot,
        out_view_model->commands,
        (int)(sizeof(out_view_model->commands) /
              sizeof(out_view_model->commands[0])),
        &out_view_model->command_count,
        &out_view_model->view_receipt,
        out_view_model->phase,
        (int)sizeof(out_view_model->phase),
        &out_view_model->startup_active,
        out_view_model->animation,
        (int)sizeof(out_view_model->animation),
        &out_view_model->animation_active,
        &out_view_model->title_frame,
        &out_view_model->title_frame_max,
        &out_view_model->title_ready);
    if (ok && out_view_model->view_receipt.runtime_handoff.valid) {
        const DM2_V1_StartupRuntimeHandoffReceipt *handoff =
            &out_view_model->view_receipt.runtime_handoff;
        out_view_model->initialize_v2_runtime =
            handoff->initialize_v2_runtime;
        out_view_model->initialize_hud_runtime =
            handoff->initialize_hud_runtime;
        out_view_model->initialize_touch_runtime =
            handoff->initialize_touch_runtime;
        out_view_model->hud_runtime_ready = handoff->hud_runtime_ready;
        out_view_model->runtime_menu_ready = handoff->runtime_menu_ready;
        out_view_model->runtime_action_ready = handoff->runtime_action_ready;
        out_view_model->first_hud_frame_ready =
            handoff->first_hud_frame_ready;
        out_view_model->title_backdrop_ready =
            out_view_model->view_receipt.render.title_backdrop_ready;
        out_view_model->resume_menu_ready =
            out_view_model->view_receipt.render.resume_menu_ready;
        out_view_model->save_slot_menu_ready =
            out_view_model->view_receipt.render.save_slot_menu_ready;
        out_view_model->new_game_menu_ready =
            out_view_model->view_receipt.render.new_game_menu_ready;
        out_view_model->full_start_graphics_ready =
            out_view_model->view_receipt.render.full_start_graphics_ready;
        if (snapshot->profile &&
            out_view_model->view_receipt.render.title_backdrop_ready) {
            uint8_t *pixels = NULL;
            int w = 0;
            int h = 0;
            int stride = 0;
            const DM2_V1_StartupRenderReceipt *render =
                &out_view_model->view_receipt.render;
            /* skproject/SKWIN boot title/menu uses the real GDAT title
             * bitmap. The boot profile owns the GRAPHICS.DAT cache, so M11
             * receives an asset receipt instead of probing GDAT itself. */
            if (dm2_v1_boot_gdat_image_asset_fetch(
                    (DM2_V1_BootProfile *)snapshot->profile,
                    render->title_gdat_category,
                    render->title_gdat_index,
                    render->title_gdat_field,
                    &pixels,
                    &w,
                    &h,
                    &stride) == 0 &&
                pixels &&
                w == render->title_rect.w &&
                h == render->title_rect.h &&
                stride >= w) {
                out_view_model->title_gdat_asset_ready = 1;
                out_view_model->title_gdat_asset_w = w;
                out_view_model->title_gdat_asset_h = h;
                out_view_model->title_gdat_asset_stride = stride;
            }
            dm2_v1_boot_gdat_image_asset_free(pixels);
        }
        out_view_model->full_start_real_asset_ready =
            out_view_model->full_start_graphics_ready &&
            out_view_model->title_gdat_asset_ready;
        (void)dm2_v1_boot_startup_fill_full_start_receipt(
            snapshot,
            out_view_model);
        (void)dm2_v1_boot_startup_fill_host_view_receipt(
            out_view_model);
    }
    return ok;
}

static int dm2_v1_boot_startup_view_model_receipt_from_snapshot_tick(
    const DM2_V1_BootRuntimeStartupSnapshot *snapshot,
    int title_animation_tick,
    DM2_V1_BootStartupViewModel *out_view_model)
{
    DM2_V1_StartupRuntimeHandoffReceipt handoff;

    if (!snapshot || !out_view_model ||
        !dm2_v1_boot_startup_view_model_receipt_from_snapshot(
            snapshot,
            out_view_model) ||
        !out_view_model->view_receipt.valid) {
        return 0;
    }
    memset(&handoff, 0, sizeof(handoff));
    if (!dm2_v1_startup_runtime_handoff_receipt_from_tick(
            &handoff,
            snapshot->startup_menu_active,
            1,
            title_animation_tick)) {
        return 0;
    }
    out_view_model->view_receipt.runtime_handoff = handoff;
    snprintf(out_view_model->phase,
             sizeof(out_view_model->phase),
             "%s",
             handoff.animation);
    out_view_model->startup_active = handoff.startup_menu_active;
    snprintf(out_view_model->animation,
             sizeof(out_view_model->animation),
             "%s",
             handoff.animation);
    out_view_model->animation_active = handoff.animation_active;
    out_view_model->title_frame = handoff.title_frame;
    out_view_model->title_frame_max = handoff.title_frame_max;
    out_view_model->title_ready = handoff.title_ready;
    out_view_model->initialize_v2_runtime = handoff.initialize_v2_runtime;
    out_view_model->initialize_hud_runtime = handoff.initialize_hud_runtime;
    out_view_model->initialize_touch_runtime = handoff.initialize_touch_runtime;
    out_view_model->hud_runtime_ready = handoff.hud_runtime_ready;
    out_view_model->runtime_menu_ready = handoff.runtime_menu_ready;
    out_view_model->runtime_action_ready = handoff.runtime_action_ready;
    out_view_model->first_hud_frame_ready = handoff.first_hud_frame_ready;
    (void)dm2_v1_boot_startup_fill_full_start_receipt(
        snapshot,
        out_view_model);
    (void)dm2_v1_boot_startup_fill_host_view_receipt(out_view_model);
    return out_view_model->full_start_receipt.valid &&
           out_view_model->host_view_receipt.valid;
}

int dm2_v1_boot_startup_host_view_receipt_from_snapshot(
    const DM2_V1_BootRuntimeStartupSnapshot *snapshot,
    DM2_V1_BootStartupHostViewReceipt *out_receipt)
{
    DM2_V1_BootStartupViewModel view_model;

    if (out_receipt) {
        dm2_v1_boot_startup_host_view_receipt_clear(out_receipt);
    }
    if (!snapshot || !out_receipt ||
        !dm2_v1_boot_startup_view_model_receipt_from_snapshot(
            snapshot,
            &view_model) ||
        !view_model.host_view_receipt.valid) {
        return 0;
    }
    *out_receipt = view_model.host_view_receipt;
    return 1;
}

int dm2_v1_boot_startup_host_view_receipt_from_runtime_state(
    const DM2_V1_BootProfile *profile,
    int startup_menu_active,
    const char *startup_save_root,
    int resume_available,
    unsigned int slot_mask,
    int selected_row,
    int title_animation_tick,
    DM2_V1_BootStartupHostViewReceipt *out_receipt)
{
    DM2_V1_BootRuntimeStartupSnapshot snapshot;
    DM2_V1_BootStartupViewModel view_model;

    if (out_receipt) {
        dm2_v1_boot_startup_host_view_receipt_clear(out_receipt);
    }
    if (!out_receipt) {
        return 0;
    }
    memset(&snapshot, 0, sizeof(snapshot));
    snapshot.profile = profile;
    snapshot.startup_menu_active = startup_menu_active;
    snapshot.startup_save_root = startup_save_root;
    snapshot.resume_available = resume_available;
    snapshot.slot_mask = slot_mask;
    snapshot.selected_row = selected_row;
    if (!dm2_v1_boot_startup_view_model_receipt_from_snapshot_tick(
            &snapshot,
            title_animation_tick,
            &view_model) ||
        !view_model.host_view_receipt.valid) {
        return 0;
    }
    *out_receipt = view_model.host_view_receipt;
    out_receipt->interface_rect14_host_ready =
        dm2_v1_boot_interface_rect14_host_receipt(
            (DM2_V1_BootProfile *)profile,
            &out_receipt->interface_rect14);
    {
        DM2_V1_ExtendedSpellGdatReceipt spells;
        if (dm2_v1_boot_extended_spell_gdat_receipt(
                (DM2_V1_BootProfile *)profile, &spells)) {
            out_receipt->extended_spell_gdat_ready = spells.valid;
            out_receipt->extended_spell_gdat_defined_count = spells.defined_count;
            out_receipt->extended_spell_gdat_word_hash = spells.word_hash;
        }
    }
    return 1;
}

int dm2_v1_boot_startup_packaged_full_start_receipt_from_snapshot(
    const DM2_V1_BootRuntimeStartupSnapshot *snapshot,
    DM2_V1_BootStartupPackagedFullStartReceipt *out_receipt)
{
    DM2_V1_BootStartupHostViewReceipt host_view;

    dm2_v1_boot_startup_packaged_full_start_receipt_init(out_receipt);
    if (!snapshot || !out_receipt ||
        !dm2_v1_boot_startup_host_view_receipt_from_snapshot(
            snapshot,
            &host_view)) {
        return 0;
    }
    return dm2_v1_boot_startup_packaged_full_start_receipt_from_host_view(
        &host_view,
        out_receipt);
}

int dm2_v1_boot_startup_packaged_full_start_receipt_from_runtime_state(
    const DM2_V1_BootProfile *profile,
    int startup_menu_active,
    const char *startup_save_root,
    int resume_available,
    unsigned int slot_mask,
    int selected_row,
    int title_animation_tick,
    DM2_V1_BootStartupPackagedFullStartReceipt *out_receipt)
{
    DM2_V1_BootStartupHostViewReceipt host_view;

    dm2_v1_boot_startup_packaged_full_start_receipt_init(out_receipt);
    if (!out_receipt ||
        !dm2_v1_boot_startup_host_view_receipt_from_runtime_state(
            profile,
            startup_menu_active,
            startup_save_root,
            resume_available,
            slot_mask,
            selected_row,
            title_animation_tick,
            &host_view)) {
        return 0;
    }
    return dm2_v1_boot_startup_packaged_full_start_receipt_from_host_view(
        &host_view,
        out_receipt);
}

void dm2_v1_boot_startup_packaged_consumer_receipt_init(
    DM2_V1_BootStartupPackagedConsumerReceipt *receipt)
{
    if (receipt) {
        memset(receipt, 0, sizeof(*receipt));
    }
}

int dm2_v1_boot_startup_packaged_consumer_receipt_from_full_start(
    const DM2_V1_BootStartupPackagedFullStartReceipt *package,
    DM2_V1_BootStartupPackagedConsumerReceipt *out_receipt)
{
    int draw_ready;

    dm2_v1_boot_startup_packaged_consumer_receipt_init(out_receipt);
    if (!package || !out_receipt || !package->valid) {
        return 0;
    }

    draw_ready =
        package->draw_startup_menu &&
        package->menu_capture_ready &&
        package->hud_handoff_capture_ready &&
        package->command_count > 0;

    /* skproject/SKWIN boot hosts consume the title/menu/HUD startup state as
     * one receipt; keep draw/probe gates here instead of exposing callers to
     * loose timing, command-count, and asset-readiness fields. */
    out_receipt->packaged_full_start_valid = package->valid;
    out_receipt->packaged_full_start_hash = package->packaged_full_start_hash;
    out_receipt->startup_active = package->draw_startup_menu;
    out_receipt->startup_animation_active =
        package->hud_handoff_capture_ready;
    out_receipt->startup_title_frame = package->title_frame;
    out_receipt->startup_title_frame_max = package->title_frame_max;
    out_receipt->startup_title_ready = package->title_ready;
    out_receipt->startup_hud_runtime_ready = package->hud_runtime_ready;
    out_receipt->startup_hud_raw_gdat_capture_ready =
        package->hud_raw_gdat_capture_ready;
    out_receipt->startup_hud_raw_gdat_portrait_count =
        package->hud_raw_gdat_portrait_count;
    out_receipt->startup_hud_raw_gdat_portrait_hash =
        package->hud_raw_gdat_portrait_hash;
    out_receipt->startup_hud_raw_gdat_portrait_byte_count =
        package->hud_raw_gdat_portrait_byte_count;
    out_receipt->startup_hud_raw_gdat_core_hash =
        package->hud_raw_gdat_core_hash;
    out_receipt->startup_hud_raw_gdat_core_byte_count =
        package->hud_raw_gdat_core_byte_count;
    out_receipt->startup_title_menu_raw_gdat_capture_ready =
        package->title_menu_raw_gdat_capture_ready;
    out_receipt->startup_title_raw_gdat_hash = package->title_raw_gdat_hash;
    out_receipt->startup_title_raw_gdat_byte_count =
        package->title_raw_gdat_byte_count;
    out_receipt->startup_menu_raw_gdat_hash = package->menu_raw_gdat_hash;
    out_receipt->startup_menu_raw_gdat_byte_count =
        package->menu_raw_gdat_byte_count;
    out_receipt->startup_title_menu_decoded_gdat_capture_ready =
        package->title_menu_decoded_gdat_capture_ready;
    out_receipt->startup_title_decoded_gdat_hash =
        package->title_decoded_gdat_hash;
    out_receipt->startup_title_decoded_gdat_pixel_count =
        package->title_decoded_gdat_pixel_count;
    out_receipt->startup_menu_decoded_gdat_hash =
        package->menu_decoded_gdat_hash;
    out_receipt->startup_menu_decoded_gdat_pixel_count =
        package->menu_decoded_gdat_pixel_count;
    out_receipt->extended_spells = package->extended_spells;
    out_receipt->startup_draw_ready = draw_ready;
    out_receipt->startup_draw_command_count = package->command_count;
    out_receipt->startup_draw_menu_capture_ready =
        package->menu_capture_ready;
    out_receipt->startup_draw_hud_handoff_ready =
        package->hud_handoff_capture_ready;
    out_receipt->title_capture_ready = package->title_capture_ready;
    out_receipt->menu_capture_ready = package->menu_capture_ready;
    out_receipt->hud_handoff_capture_ready =
        package->hud_handoff_capture_ready;
    out_receipt->runtime_handoff_capture_ready =
        package->runtime_handoff_capture_ready;
    out_receipt->exact_title_timing_ready =
        package->exact_title_timing_ready;
    out_receipt->packaged_title_timing_consumed =
        package->exact_title_timing_ready &&
        (!package->full_start_real_asset_ready ||
         (package->title_menu_raw_gdat_capture_ready &&
          package->title_raw_gdat_hash != 0u &&
          package->title_raw_gdat_byte_count > 0u &&
          package->menu_raw_gdat_hash != 0u &&
          package->menu_raw_gdat_byte_count > 0u &&
          package->title_menu_decoded_gdat_capture_ready)) &&
        package->exact_title_timing_ready &&
        package->title_animation_tick == 0 &&
        package->title_frame_duration_ticks == 0 &&
        package->title_frame_max == 0 &&
        package->title_cycle_ticks == 1;
    out_receipt->packaged_first_hud_receipt_consumed =
        (package->hud_handoff_capture_ready &&
         (!package->full_start_real_asset_ready ||
          package->hud_raw_gdat_capture_ready)) ||
        package->runtime_handoff_capture_ready;
    out_receipt->m11_startup_receipt_ready =
        package->m11_consumer_ready &&
        out_receipt->packaged_title_timing_consumed &&
        out_receipt->packaged_first_hud_receipt_consumed &&
        (!package->full_start_real_asset_ready ||
         (out_receipt->startup_title_menu_raw_gdat_capture_ready &&
          out_receipt->startup_title_raw_gdat_hash != 0u &&
          out_receipt->startup_title_raw_gdat_byte_count > 0u &&
          out_receipt->startup_menu_raw_gdat_hash != 0u &&
          out_receipt->startup_menu_raw_gdat_byte_count > 0u));
    out_receipt->full_start_real_asset_ready =
        package->full_start_real_asset_ready;
    out_receipt->runtime_menu_ready = package->runtime_menu_ready;
    out_receipt->runtime_action_ready = package->runtime_action_ready;
    out_receipt->first_hud_frame_ready = package->first_hud_frame_ready;
    out_receipt->title_gdat_asset_ready = package->title_gdat_asset_ready;
    out_receipt->title_gdat_asset_w = package->title_gdat_asset_w;
    out_receipt->title_gdat_asset_h = package->title_gdat_asset_h;
    out_receipt->title_frame_duration_ticks =
        package->title_frame_duration_ticks;
    out_receipt->title_cycle_ticks = package->title_cycle_ticks;
    out_receipt->title_cycle_position_tick =
        package->title_cycle_position_tick;
    out_receipt->title_frame_start_tick = package->title_frame_start_tick;
    out_receipt->title_next_frame_tick = package->title_next_frame_tick;
    out_receipt->title_frame_elapsed_ticks =
        package->title_frame_elapsed_ticks;
    out_receipt->title_frame_remaining_ticks =
        package->title_frame_remaining_ticks;
    out_receipt->phase =
        package->draw_startup_menu ? "dm2-startup-menu" : "dm2-runtime";
    out_receipt->animation = out_receipt->phase;
    out_receipt->status_scope = package->status_scope;
    out_receipt->status = package->status;
    out_receipt->valid =
        out_receipt->packaged_full_start_valid &&
        out_receipt->m11_startup_receipt_ready &&
        out_receipt->packaged_full_start_hash != 0u;
    return out_receipt->valid;
}

int dm2_v1_boot_startup_packaged_consumer_receipt_from_snapshot(
    const DM2_V1_BootRuntimeStartupSnapshot *snapshot,
    DM2_V1_BootStartupPackagedConsumerReceipt *out_receipt)
{
    DM2_V1_BootStartupPackagedFullStartReceipt package;

    dm2_v1_boot_startup_packaged_consumer_receipt_init(out_receipt);
    if (!snapshot || !out_receipt ||
        !dm2_v1_boot_startup_packaged_full_start_receipt_from_snapshot(
            snapshot,
            &package)) {
        return 0;
    }
    return dm2_v1_boot_startup_packaged_consumer_receipt_from_full_start(
        &package,
        out_receipt);
}

int dm2_v1_boot_startup_packaged_consumer_receipt_from_runtime_state(
    const DM2_V1_BootProfile *profile,
    int startup_menu_active,
    const char *startup_save_root,
    int resume_available,
    unsigned int slot_mask,
    int selected_row,
    int title_animation_tick,
    DM2_V1_BootStartupPackagedConsumerReceipt *out_receipt)
{
    DM2_V1_BootStartupPackagedFullStartReceipt package;

    dm2_v1_boot_startup_packaged_consumer_receipt_init(out_receipt);
    if (!out_receipt ||
        !dm2_v1_boot_startup_packaged_full_start_receipt_from_runtime_state(
            profile,
            startup_menu_active,
            startup_save_root,
            resume_available,
            slot_mask,
            selected_row,
            title_animation_tick,
            &package)) {
        return 0;
    }
    return dm2_v1_boot_startup_packaged_consumer_receipt_from_full_start(
        &package,
        out_receipt);
}

void dm2_v1_boot_startup_host_frame_receipt_init(
    DM2_V1_BootStartupHostFrameReceipt *receipt)
{
    if (receipt) {
        memset(receipt, 0, sizeof(*receipt));
    }
}

int dm2_v1_boot_startup_host_frame_receipt_from_consumer(
    const DM2_V1_BootStartupPackagedConsumerReceipt *consumer,
    DM2_V1_BootStartupHostFrameReceipt *out_receipt)
{
    dm2_v1_boot_startup_host_frame_receipt_init(out_receipt);
    if (!consumer || !out_receipt || !consumer->valid) {
        return 0;
    }

    /* skproject/SKWIN keeps boot-title drawing, startup menu selection, and
     * the first HUD/runtime handoff in one host frame decision. Preserve that
     * as a DM2-owned receipt so M11 does not re-derive draw/input/HUD gates
     * from individual timing and command-count fields. */
    out_receipt->consume_startup_package =
        consumer->m11_startup_receipt_ready;
    out_receipt->render_startup_title =
        consumer->startup_active &&
        consumer->startup_draw_ready &&
        consumer->packaged_title_timing_consumed &&
        (!consumer->full_start_real_asset_ready ||
         (consumer->startup_title_menu_raw_gdat_capture_ready &&
          consumer->startup_title_raw_gdat_hash != 0u &&
          consumer->startup_title_raw_gdat_byte_count > 0u &&
          consumer->startup_menu_raw_gdat_hash != 0u &&
          consumer->startup_menu_raw_gdat_byte_count > 0u &&
          consumer->startup_title_menu_decoded_gdat_capture_ready));
    out_receipt->render_startup_menu =
        consumer->startup_active &&
        consumer->startup_draw_ready &&
        consumer->startup_draw_menu_capture_ready;
    out_receipt->suppress_game_hud =
        consumer->startup_active &&
        consumer->startup_hud_runtime_ready &&
        (!consumer->full_start_real_asset_ready ||
         consumer->startup_hud_raw_gdat_capture_ready) &&
        !consumer->first_hud_frame_ready;
    out_receipt->enable_runtime_input =
        consumer->runtime_action_ready &&
        consumer->first_hud_frame_ready &&
        !consumer->startup_active;
    out_receipt->present_first_hud_frame =
        consumer->first_hud_frame_ready &&
        !out_receipt->suppress_game_hud;
    out_receipt->schedule_next_title_tick = 0;
    out_receipt->next_title_tick_delta =
        out_receipt->schedule_next_title_tick
            ? consumer->title_frame_remaining_ticks
            : 0;
    out_receipt->title_animation_tick =
        consumer->title_cycle_position_tick;
    out_receipt->title_frame = consumer->startup_title_frame;
    out_receipt->title_frame_max = consumer->startup_title_frame_max;
    out_receipt->title_frame_duration_ticks =
        consumer->title_frame_duration_ticks;
    out_receipt->title_frame_elapsed_ticks =
        consumer->title_frame_elapsed_ticks;
    out_receipt->title_frame_remaining_ticks =
        consumer->title_frame_remaining_ticks;
    out_receipt->title_next_frame_tick = consumer->title_next_frame_tick;
    out_receipt->startup_draw_command_count =
        consumer->startup_draw_command_count;
    out_receipt->startup_draw_ready = consumer->startup_draw_ready;
    out_receipt->startup_hud_runtime_ready =
        consumer->startup_hud_runtime_ready;
    out_receipt->startup_hud_raw_gdat_capture_ready =
        consumer->startup_hud_raw_gdat_capture_ready;
    out_receipt->startup_hud_raw_gdat_portrait_count =
        consumer->startup_hud_raw_gdat_portrait_count;
    out_receipt->startup_hud_raw_gdat_portrait_hash =
        consumer->startup_hud_raw_gdat_portrait_hash;
    out_receipt->startup_hud_raw_gdat_portrait_byte_count =
        consumer->startup_hud_raw_gdat_portrait_byte_count;
    out_receipt->startup_hud_raw_gdat_core_hash =
        consumer->startup_hud_raw_gdat_core_hash;
    out_receipt->startup_hud_raw_gdat_core_byte_count =
        consumer->startup_hud_raw_gdat_core_byte_count;
    out_receipt->startup_title_menu_raw_gdat_capture_ready =
        consumer->startup_title_menu_raw_gdat_capture_ready;
    out_receipt->startup_title_raw_gdat_hash =
        consumer->startup_title_raw_gdat_hash;
    out_receipt->startup_title_raw_gdat_byte_count =
        consumer->startup_title_raw_gdat_byte_count;
    out_receipt->startup_menu_raw_gdat_hash =
        consumer->startup_menu_raw_gdat_hash;
    out_receipt->startup_menu_raw_gdat_byte_count =
        consumer->startup_menu_raw_gdat_byte_count;
    out_receipt->startup_title_menu_decoded_gdat_capture_ready =
        consumer->startup_title_menu_decoded_gdat_capture_ready;
    out_receipt->startup_title_decoded_gdat_hash =
        consumer->startup_title_decoded_gdat_hash;
    out_receipt->startup_title_decoded_gdat_pixel_count =
        consumer->startup_title_decoded_gdat_pixel_count;
    out_receipt->startup_menu_decoded_gdat_hash =
        consumer->startup_menu_decoded_gdat_hash;
    out_receipt->startup_menu_decoded_gdat_pixel_count =
        consumer->startup_menu_decoded_gdat_pixel_count;
    out_receipt->extended_spells = consumer->extended_spells;
    out_receipt->runtime_menu_ready = consumer->runtime_menu_ready;
    out_receipt->runtime_action_ready = consumer->runtime_action_ready;
    out_receipt->first_hud_frame_ready = consumer->first_hud_frame_ready;
    out_receipt->packaged_full_start_hash =
        consumer->packaged_full_start_hash;
    out_receipt->phase = consumer->phase;
    out_receipt->animation = consumer->animation;
    out_receipt->status_scope = consumer->status_scope;
    out_receipt->status = consumer->status;
    out_receipt->valid =
        out_receipt->consume_startup_package &&
        ((out_receipt->render_startup_title &&
          out_receipt->render_startup_menu &&
          out_receipt->suppress_game_hud) ||
         (out_receipt->enable_runtime_input &&
          out_receipt->present_first_hud_frame)) &&
        out_receipt->packaged_full_start_hash != 0u;
    return out_receipt->valid;
}

int dm2_v1_boot_startup_host_frame_receipt_from_snapshot(
    const DM2_V1_BootRuntimeStartupSnapshot *snapshot,
    DM2_V1_BootStartupHostFrameReceipt *out_receipt)
{
    DM2_V1_BootStartupPackagedConsumerReceipt consumer;

    dm2_v1_boot_startup_host_frame_receipt_init(out_receipt);
    if (!snapshot || !out_receipt ||
        !dm2_v1_boot_startup_packaged_consumer_receipt_from_snapshot(
            snapshot,
            &consumer)) {
        return 0;
    }
    return dm2_v1_boot_startup_host_frame_receipt_from_consumer(
        &consumer,
        out_receipt);
}

int dm2_v1_boot_startup_host_frame_receipt_from_runtime_state(
    const DM2_V1_BootProfile *profile,
    int startup_menu_active,
    const char *startup_save_root,
    int resume_available,
    unsigned int slot_mask,
    int selected_row,
    int title_animation_tick,
    DM2_V1_BootStartupHostFrameReceipt *out_receipt)
{
    DM2_V1_BootStartupPackagedConsumerReceipt consumer;

    dm2_v1_boot_startup_host_frame_receipt_init(out_receipt);
    if (!out_receipt ||
        !dm2_v1_boot_startup_packaged_consumer_receipt_from_runtime_state(
            profile,
            startup_menu_active,
            startup_save_root,
            resume_available,
            slot_mask,
            selected_row,
            title_animation_tick,
            &consumer)) {
        return 0;
    }
    return dm2_v1_boot_startup_host_frame_receipt_from_consumer(
        &consumer,
        out_receipt);
}

void dm2_v1_boot_startup_render_ownership_receipt_init(
    DM2_V1_BootStartupRenderOwnershipReceipt *receipt)
{
    if (receipt) {
        memset(receipt, 0, sizeof(*receipt));
    }
}

static int dm2_v1_boot_startup_render_ownership_from_view_model(
    const DM2_V1_BootRuntimeStartupSnapshot *snapshot,
    const DM2_V1_BootStartupViewModel *view_model,
    DM2_V1_BootStartupRenderOwnershipReceipt *out_receipt)
{
    DM2_V1_BootStartupPackagedFullStartReceipt package;
    DM2_V1_BootStartupPackagedConsumerReceipt consumer;
    DM2_V1_BootStartupHostFrameReceipt host_frame;
    int i;

    dm2_v1_boot_startup_render_ownership_receipt_init(out_receipt);
    if (!snapshot || !view_model || !out_receipt ||
        !view_model->host_view_receipt.valid ||
        !dm2_v1_boot_startup_packaged_full_start_receipt_from_host_view(
            &view_model->host_view_receipt,
            &package) ||
        !dm2_v1_boot_startup_packaged_consumer_receipt_from_full_start(
            &package,
            &consumer) ||
        !dm2_v1_boot_startup_host_frame_receipt_from_consumer(
            &consumer,
            &host_frame)) {
        return 0;
    }

    /* skproject/SKWIN keeps startup rendering owned by the boot/title/menu
     * path: GDAT title blit, menu commands, HUD suppression, and next title
     * tick are consumed together before runtime HUD drawing can take over. */
    out_receipt->packaged_full_start_valid = package.valid;
    out_receipt->host_frame_valid = host_frame.valid;
    out_receipt->consume_host_frame_receipt =
        host_frame.consume_startup_package;
    out_receipt->execute_startup_draw_commands =
        host_frame.render_startup_title &&
        host_frame.render_startup_menu &&
        host_frame.suppress_game_hud;
    out_receipt->draw_command_count = view_model->command_count;
    out_receipt->title_gdat_command_count =
        package.title_gdat_category == DM2_GDAT_CATEGORY_TITLE &&
        package.title_gdat_field == DM2_GDAT_TITLE_MENU_SCREEN_FIELD ? 1 : 0;
    out_receipt->suppress_game_hud = host_frame.suppress_game_hud;
    out_receipt->startup_hud_raw_gdat_receipt_consumed =
        host_frame.startup_hud_raw_gdat_capture_ready;
    out_receipt->startup_title_menu_raw_gdat_receipt_consumed =
        host_frame.startup_title_menu_raw_gdat_capture_ready;
    out_receipt->startup_title_raw_gdat_hash =
        host_frame.startup_title_raw_gdat_hash;
    out_receipt->startup_title_raw_gdat_byte_count =
        host_frame.startup_title_raw_gdat_byte_count;
    out_receipt->startup_menu_raw_gdat_hash =
        host_frame.startup_menu_raw_gdat_hash;
    out_receipt->startup_menu_raw_gdat_byte_count =
        host_frame.startup_menu_raw_gdat_byte_count;
    out_receipt->startup_title_menu_decoded_gdat_receipt_consumed =
        host_frame.startup_title_menu_decoded_gdat_capture_ready;
    out_receipt->startup_title_decoded_gdat_hash =
        host_frame.startup_title_decoded_gdat_hash;
    out_receipt->startup_title_decoded_gdat_pixel_count =
        host_frame.startup_title_decoded_gdat_pixel_count;
    out_receipt->startup_menu_decoded_gdat_hash =
        host_frame.startup_menu_decoded_gdat_hash;
    out_receipt->startup_menu_decoded_gdat_pixel_count =
        host_frame.startup_menu_decoded_gdat_pixel_count;
    out_receipt->extended_spells = host_frame.extended_spells;
    out_receipt->extended_spells_definition_consumed =
        !out_receipt->extended_spells.loaded ||
        (out_receipt->extended_spells.spell_count > 0u &&
         out_receipt->extended_spells.gdat_hash != 0u);
    out_receipt->present_first_hud_frame =
        host_frame.present_first_hud_frame;
    out_receipt->schedule_next_title_tick =
        host_frame.schedule_next_title_tick;
    out_receipt->next_title_tick_delta =
        host_frame.next_title_tick_delta;
    out_receipt->title_animation_tick =
        host_frame.title_animation_tick;
    out_receipt->title_frame = host_frame.title_frame;
    out_receipt->title_frame_max = host_frame.title_frame_max;
    out_receipt->title_frame_duration_ticks =
        host_frame.title_frame_duration_ticks;
    out_receipt->title_frame_elapsed_ticks =
        host_frame.title_frame_elapsed_ticks;
    out_receipt->title_frame_remaining_ticks =
        host_frame.title_frame_remaining_ticks;
    out_receipt->title_next_frame_tick =
        host_frame.title_next_frame_tick;
    out_receipt->runtime_menu_ready = host_frame.runtime_menu_ready;
    out_receipt->runtime_action_ready = host_frame.runtime_action_ready;
    out_receipt->first_hud_frame_ready = host_frame.first_hud_frame_ready;
    out_receipt->packaged_full_start_hash =
        host_frame.packaged_full_start_hash;
    out_receipt->phase = host_frame.phase;
    out_receipt->animation = host_frame.animation;
    out_receipt->status_scope = host_frame.status_scope;
    out_receipt->status = host_frame.status;

    for (i = 0; i < view_model->command_count; ++i) {
        const DM2_V1_StartupDrawCommand *command =
            &view_model->commands[i];
        if (command->kind == DM2_V1_STARTUP_DRAW_NONE) {
            continue;
        }
        ++out_receipt->executed_command_count;
        if (command->kind == DM2_V1_STARTUP_DRAW_GDAT_IMAGE) {
            ++out_receipt->executed_gdat_image_count;
            if (command->gdat_category == DM2_GDAT_CATEGORY_TITLE &&
                command->frame_owner == DM2_V1_FRAME_OWNER_STARTUP_TITLE) {
                out_receipt->title_gdat_asset_ready =
                    package.title_gdat_asset_ready;
                out_receipt->title_gdat_asset_w =
                    package.title_gdat_asset_w;
                out_receipt->title_gdat_asset_h =
                    package.title_gdat_asset_h;
                out_receipt->title_gdat_asset_stride =
                    package.title_gdat_asset_stride;
                if (snapshot->profile) {
                    uint8_t *pixels = NULL;
                    int w = 0;
                    int h = 0;
                    int stride = 0;
                    out_receipt->title_gdat_asset_required = 1;
                    if (dm2_v1_boot_gdat_image_asset_fetch(
                            (DM2_V1_BootProfile *)snapshot->profile,
                            command->gdat_category,
                            command->gdat_index,
                            command->gdat_field,
                            &pixels,
                            &w,
                            &h,
                            &stride) == 0 &&
                        pixels &&
                        w == command->rect.w &&
                        h == command->rect.h &&
                        stride >= w) {
                        out_receipt->title_gdat_asset_consumed = 1;
                        out_receipt->title_gdat_asset_ready = 1;
                        out_receipt->title_gdat_asset_w = w;
                        out_receipt->title_gdat_asset_h = h;
                        out_receipt->title_gdat_asset_stride = stride;
                    }
                    dm2_v1_boot_gdat_image_asset_free(pixels);
                }
            } else if (command->gdat_category == DM2_GDAT_CATEGORY_TITLE &&
                       command->frame_owner == DM2_V1_FRAME_OWNER_STARTUP_MENU) {
                ++out_receipt->menu_gdat_command_count;
            }
        } else if (command->kind == DM2_V1_STARTUP_DRAW_FILL_RECT ||
                   command->kind == DM2_V1_STARTUP_DRAW_OUTLINE_RECT) {
            ++out_receipt->executed_rect_count;
        } else if (command->kind == DM2_V1_STARTUP_DRAW_TEXT) {
            ++out_receipt->executed_text_count;
        }
    }

    out_receipt->fallback_title_blit_used = 0;
    out_receipt->packaged_draw_commands_consumed =
        out_receipt->draw_command_count > 0 &&
        out_receipt->executed_command_count ==
            out_receipt->draw_command_count;
    out_receipt->title_timing_receipt_consumed =
        out_receipt->title_animation_tick == 0 &&
        out_receipt->title_frame_duration_ticks == 0 &&
        out_receipt->title_frame_max == 0 &&
        out_receipt->title_next_frame_tick >
            out_receipt->title_animation_tick &&
        out_receipt->title_frame_remaining_ticks > 0;
    out_receipt->real_gdat_title_asset_receipt_breadth =
        out_receipt->title_gdat_command_count == 1 &&
        out_receipt->menu_gdat_command_count == 1 &&
        ((out_receipt->title_gdat_asset_required &&
          out_receipt->title_gdat_asset_consumed &&
          out_receipt->title_gdat_asset_w > 0 &&
          out_receipt->title_gdat_asset_h > 0 &&
          out_receipt->title_gdat_asset_stride >=
              out_receipt->title_gdat_asset_w) ||
         (!out_receipt->title_gdat_asset_required &&
          package.title_gdat_asset_ready ==
              out_receipt->title_gdat_asset_ready)) &&
        (!package.full_start_real_asset_ready ||
         (out_receipt->startup_title_menu_raw_gdat_receipt_consumed &&
          out_receipt->startup_title_raw_gdat_hash != 0u &&
          out_receipt->startup_title_raw_gdat_byte_count > 0u &&
          out_receipt->startup_menu_raw_gdat_hash != 0u &&
          out_receipt->startup_menu_raw_gdat_byte_count > 0u));
    out_receipt->menu_hud_startup_receipt_breadth =
        package.menu_capture_ready &&
        package.hud_handoff_capture_ready &&
        (!package.full_start_real_asset_ready ||
         (out_receipt->startup_hud_raw_gdat_receipt_consumed &&
          out_receipt->startup_title_menu_raw_gdat_receipt_consumed &&
          out_receipt->startup_title_menu_decoded_gdat_receipt_consumed)) &&
        out_receipt->suppress_game_hud;
    out_receipt->final_m11_draw_caller_ready =
        out_receipt->consume_host_frame_receipt &&
        out_receipt->execute_startup_draw_commands &&
        out_receipt->packaged_draw_commands_consumed &&
        out_receipt->title_timing_receipt_consumed &&
        out_receipt->real_gdat_title_asset_receipt_breadth &&
        out_receipt->menu_hud_startup_receipt_breadth &&
        out_receipt->extended_spells_definition_consumed &&
        !out_receipt->fallback_title_blit_used;
    out_receipt->final_m11_draw_caller_consumes_ownership =
        out_receipt->final_m11_draw_caller_ready;

    out_receipt->valid =
        out_receipt->packaged_full_start_valid &&
        out_receipt->host_frame_valid &&
        out_receipt->consume_host_frame_receipt &&
        out_receipt->execute_startup_draw_commands &&
        out_receipt->draw_command_count > 0 &&
        out_receipt->packaged_draw_commands_consumed &&
        out_receipt->title_gdat_command_count == 1 &&
        out_receipt->suppress_game_hud &&
        out_receipt->extended_spells_definition_consumed &&
        (!package.full_start_real_asset_ready ||
         (out_receipt->startup_hud_raw_gdat_receipt_consumed &&
          out_receipt->startup_title_menu_raw_gdat_receipt_consumed &&
          out_receipt->startup_title_menu_decoded_gdat_receipt_consumed)) &&
        !out_receipt->fallback_title_blit_used &&
        (!out_receipt->title_gdat_asset_required ||
         out_receipt->title_gdat_asset_consumed) &&
        out_receipt->final_m11_draw_caller_ready &&
        out_receipt->packaged_full_start_hash != 0u;
    return out_receipt->valid;
}

int dm2_v1_boot_startup_render_ownership_receipt_from_snapshot(
    const DM2_V1_BootRuntimeStartupSnapshot *snapshot,
    DM2_V1_BootStartupRenderOwnershipReceipt *out_receipt)
{
    DM2_V1_BootStartupViewModel view_model;

    dm2_v1_boot_startup_render_ownership_receipt_init(out_receipt);
    if (!snapshot || !out_receipt ||
        !dm2_v1_boot_startup_view_model_receipt_from_snapshot(
            snapshot,
            &view_model)) {
        return 0;
    }
    return dm2_v1_boot_startup_render_ownership_from_view_model(
        snapshot,
        &view_model,
        out_receipt);
}

int dm2_v1_boot_startup_render_ownership_receipt_from_runtime_state(
    const DM2_V1_BootProfile *profile,
    int startup_menu_active,
    const char *startup_save_root,
    int resume_available,
    unsigned int slot_mask,
    int selected_row,
    int title_animation_tick,
    DM2_V1_BootStartupRenderOwnershipReceipt *out_receipt)
{
    DM2_V1_BootRuntimeStartupSnapshot snapshot;
    DM2_V1_BootStartupViewModel view_model;

    dm2_v1_boot_startup_render_ownership_receipt_init(out_receipt);
    if (!out_receipt) {
        return 0;
    }
    memset(&snapshot, 0, sizeof(snapshot));
    snapshot.profile = profile;
    snapshot.startup_menu_active = startup_menu_active;
    snapshot.startup_save_root = startup_save_root;
    snapshot.resume_available = resume_available;
    snapshot.slot_mask = slot_mask;
    snapshot.selected_row = selected_row;
    if (!dm2_v1_boot_startup_view_model_receipt_from_snapshot_tick(
            &snapshot,
            title_animation_tick,
            &view_model)) {
        return 0;
    }
    return dm2_v1_boot_startup_render_ownership_from_view_model(
        &snapshot,
        &view_model,
        out_receipt);
}

void dm2_v1_boot_startup_real_visual_capture_receipt_init(
    DM2_V1_BootStartupRealVisualCaptureReceipt *receipt)
{
    if (receipt) {
        memset(receipt, 0, sizeof(*receipt));
    }
}

static uint8_t dm2_v1_boot_startup_style_color(DM2_V1_StartupStyle style)
{
    switch (style) {
        case DM2_V1_STARTUP_STYLE_PANEL: return 0x08u;
        case DM2_V1_STARTUP_STYLE_BORDER: return 0x0fu;
        case DM2_V1_STARTUP_STYLE_TITLE: return 0x0eu;
        case DM2_V1_STARTUP_STYLE_SELECTED_FILL: return 0x04u;
        case DM2_V1_STARTUP_STYLE_SELECTED_TEXT: return 0x0fu;
        case DM2_V1_STARTUP_STYLE_TEXT:
        default: return 0x0cu;
    }
}

static void dm2_v1_boot_startup_composite_rect(uint8_t *frame,
                                               int width,
                                               int height,
                                               const DM2_V1_StartupDrawCommand *command)
{
    int x0;
    int y0;
    int x1;
    int y1;
    int x;
    int y;
    uint8_t color;

    if (!frame || !command || width <= 0 || height <= 0) {
        return;
    }
    x0 = command->rect.x < 0 ? 0 : command->rect.x;
    y0 = command->rect.y < 0 ? 0 : command->rect.y;
    x1 = command->rect.x + command->rect.w;
    y1 = command->rect.y + command->rect.h;
    if (x1 > width) x1 = width;
    if (y1 > height) y1 = height;
    if (x0 >= x1 || y0 >= y1) {
        return;
    }
    color = dm2_v1_boot_startup_style_color(command->style);
    if (command->kind == DM2_V1_STARTUP_DRAW_FILL_RECT) {
        for (y = y0; y < y1; ++y) {
            memset(frame + (size_t)y * (size_t)width + (size_t)x0,
                   color,
                   (size_t)(x1 - x0));
        }
        return;
    }
    for (x = x0; x < x1; ++x) {
        frame[(size_t)y0 * (size_t)width + (size_t)x] = color;
        frame[(size_t)(y1 - 1) * (size_t)width + (size_t)x] = color;
    }
    for (y = y0; y < y1; ++y) {
        frame[(size_t)y * (size_t)width + (size_t)x0] = color;
        frame[(size_t)y * (size_t)width + (size_t)(x1 - 1)] = color;
    }
}

static void dm2_v1_boot_startup_composite_text_zone(
    uint8_t *frame,
    int width,
    int height,
    const DM2_V1_StartupDrawCommand *command)
{
    int cx;
    int cy;
    size_t i;
    uint8_t color;

    if (!frame || !command || width <= 0 || height <= 0) {
        return;
    }
    color = dm2_v1_boot_startup_style_color(command->style);
    for (i = 0; command->text[i] != '\0'; ++i) {
        if (command->text[i] == ' ') {
            continue;
        }
        for (cy = 0; cy < 7; ++cy) {
            int y = command->y + cy;
            if (y < 0 || y >= height) {
                continue;
            }
            for (cx = 0; cx < 5; ++cx) {
                int x = command->x + (int)i * 6 + cx;
                if (x >= 0 && x < width) {
                    frame[(size_t)y * (size_t)width + (size_t)x] = color;
                }
            }
        }
    }
}

static int dm2_v1_boot_startup_composite_capture(
    DM2_V1_BootProfile *profile,
    const DM2_V1_StartupDrawCommand *commands,
    int command_count,
    DM2_V1_BootStartupRealVisualCaptureReceipt *out_receipt)
{
    uint8_t *frame;
    uint32_t pixel_hash = 0x32464346u;
    int i;
    int ready;
    int suppress_synthetic_menu_overlay;

    if (!profile || !commands || command_count <= 0 || !out_receipt) {
        return 0;
    }
    frame = (uint8_t *)calloc(320u * 200u, 1u);
    if (!frame) {
        return 0;
    }

    /* SKProject SHOW_MENU_SCREEN's boot menu uses TITLE/0/dt07/4.
     * TITLE/0/dt07/1 belongs to the separate SHOW_CREDITS event. When dt07/4
     * provides the complete raw menu screen, Firestaff must not redraw the
     * old synthetic panel/text overlay on top of it. */
    suppress_synthetic_menu_overlay =
        out_receipt->menu_raw_screen_route_ready &&
        out_receipt->menu_raw_screen_consumed;
    for (i = 0; i < command_count; ++i) {
        const DM2_V1_StartupDrawCommand *command = &commands[i];
        if (command->kind == DM2_V1_STARTUP_DRAW_GDAT_IMAGE) {
            uint8_t *pixels = NULL;
            int w = 0;
            int h = 0;
            int stride = 0;
            int consumed_raw_menu_screen = 0;
            if (suppress_synthetic_menu_overlay &&
                command->gdat_category == DM2_GDAT_CATEGORY_TITLE &&
                command->gdat_index == 0 &&
                command->gdat_field == DM2_GDAT_TITLE_MENU_SCREEN_FIELD &&
                profile->graphics_dat) {
                DM2_V1_BootGraphicsDat *gfx =
                    (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
                size_t raw_size = 0;
                const uint8_t *raw =
                    dm2_v1_asset_load_typed_sized(
                        &gfx->loader,
                        DM2_GDAT_CATEGORY_TITLE,
                        0,
                        DM2_GDAT_ENTRY_TYPE_RAW7,
                        DM2_GDAT_TITLE_MENU_SCREEN_FIELD,
                        &raw_size);
                if (raw && raw_size == 320u * 200u) {
                    memcpy(frame, raw, 320u * 200u);
                    ++out_receipt->composite_gdat_blit_count;
                    consumed_raw_menu_screen = 1;
                }
            }
            if (consumed_raw_menu_screen) {
                continue;
            }
            if (dm2_v1_boot_gdat_image_asset_fetch(profile,
                                                   command->gdat_category,
                                                   command->gdat_index,
                                                   command->gdat_field,
                                                   &pixels,
                                                   &w,
                                                   &h,
                                                   &stride) == 0 &&
                pixels && w > 0 && h > 0 && stride >= w) {
                int y;
                int copy_w = command->rect.w < w ? command->rect.w : w;
                int copy_h = command->rect.h < h ? command->rect.h : h;
                if (copy_w > 320 - command->rect.x) copy_w = 320 - command->rect.x;
                if (copy_h > 200 - command->rect.y) copy_h = 200 - command->rect.y;
                for (y = 0; y < copy_h; ++y) {
                    int dst_y = command->rect.y + y;
                    if (dst_y >= 0 && dst_y < 200 && command->rect.x >= 0 &&
                        command->rect.x < 320 && copy_w > 0) {
                        memcpy(frame + (size_t)dst_y * 320u +
                                   (size_t)command->rect.x,
                               pixels + (size_t)y * (size_t)stride,
                               (size_t)copy_w);
                    }
                }
                ++out_receipt->composite_gdat_blit_count;
            }
            dm2_v1_boot_gdat_image_asset_free(pixels);
        } else if (command->kind == DM2_V1_STARTUP_DRAW_FILL_RECT ||
                   command->kind == DM2_V1_STARTUP_DRAW_OUTLINE_RECT) {
            if (suppress_synthetic_menu_overlay) {
                ++out_receipt->synthetic_menu_overlay_command_count;
                out_receipt->synthetic_menu_overlay_suppressed = 1;
                continue;
            }
            dm2_v1_boot_startup_composite_rect(frame, 320, 200, command);
            ++out_receipt->composite_rect_count;
        } else if (command->kind == DM2_V1_STARTUP_DRAW_TEXT) {
            if (suppress_synthetic_menu_overlay) {
                ++out_receipt->synthetic_menu_overlay_command_count;
                out_receipt->synthetic_menu_overlay_suppressed = 1;
                continue;
            }
            dm2_v1_boot_startup_composite_text_zone(frame, 320, 200, command);
            ++out_receipt->composite_text_zone_count;
        }
    }

    for (i = 0; i < 320 * 200; ++i) {
        pixel_hash = dm2_v1_boot_packaged_capture_hash_step(
            pixel_hash,
            frame[i]);
    }
    out_receipt->composite_pixel_hash = pixel_hash;
    out_receipt->composite_pixel_count = 64000u;
    out_receipt->hud_suppressed_capture_ready =
        out_receipt->hud_handoff_capture_ready &&
        out_receipt->suppress_game_hud &&
        !out_receipt->present_first_hud_frame;
    out_receipt->real_menu_screen_no_synthetic_overlay_ready =
        out_receipt->composite_rect_count == 0 &&
        out_receipt->composite_text_zone_count == 0;
    ready =
        out_receipt->composite_gdat_blit_count == 2 &&
        out_receipt->real_menu_screen_no_synthetic_overlay_ready &&
        out_receipt->composite_pixel_hash != 0u &&
        out_receipt->composite_pixel_count == 64000u &&
        out_receipt->hud_suppressed_capture_ready;
    out_receipt->full_visual_composite_capture_ready = ready ? 1 : 0;
    free(frame);
    return ready;
}

static int dm2_v1_boot_startup_real_visual_breadth_probe(
    DM2_V1_BootProfile *profile,
    const DM2_V1_BootRuntimeStartupSnapshot *base_snapshot,
    DM2_V1_BootStartupRealVisualCaptureReceipt *out_receipt)
{
    static const int k_title_ticks[] = {0, 12, 42};
    static const int k_selected_rows[] = {0, 1, 2};
    uint32_t title_hashes[3];
    uint32_t menu_hashes[3];
    int title_hash_count = 0;
    int menu_hash_count = 0;
    int i;

    if (!profile || !base_snapshot || !out_receipt) {
        return 0;
    }

    /* fe7299.cpp presents one static TITLE/0 dt07/4 surface while the HUD is
     * suppressed. Capture that surface once; menu navigation remains input
     * state and must not generate Firestaff-owned pixels. */
    out_receipt->sampled_title_pixel_hash = 0x32545348u;
    for (i = 0; i < (int)(sizeof(k_title_ticks) / sizeof(k_title_ticks[0])); ++i) {
        DM2_V1_BootStartupViewModel sample_view;
        DM2_V1_BootStartupPackagedFullStartReceipt sample_package;
        DM2_V1_BootRuntimeStartupSnapshot sample_snapshot = *base_snapshot;
        const int tick = k_title_ticks[i];
        uint8_t *pixels = NULL;
        int w = 0;
        int h = 0;
        int stride = 0;
        uint32_t pixel_hash = 0x32544954u;
        int hash_i;
        int seen_hash = 0;

        if (!dm2_v1_boot_startup_view_model_receipt_from_snapshot_tick(
                &sample_snapshot,
                tick,
                &sample_view) ||
            !dm2_v1_boot_startup_packaged_full_start_receipt_from_host_view(
                &sample_view.host_view_receipt,
                &sample_package) ||
            !sample_package.exact_title_timing_ready ||
            sample_package.title_frame < 0 ||
            sample_package.title_frame > 30) {
            continue;
        }
        ++out_receipt->sampled_title_timing_capture_count;
        out_receipt->sampled_title_frame_mask |=
            1 << sample_package.title_frame;
        if (dm2_v1_boot_gdat_image_asset_fetch(
                profile,
                sample_package.title_gdat_category,
                sample_package.title_gdat_index,
                sample_package.title_gdat_field,
                &pixels,
                &w,
                &h,
                &stride) == 0 &&
            pixels &&
            w == 320 &&
            h == 200 &&
            stride >= w) {
            int y;
            ++out_receipt->sampled_title_pixel_capture_count;
            for (y = 0; y < h; ++y) {
                int x;
                const uint8_t *src = pixels + (size_t)y * (size_t)stride;
                for (x = 0; x < w; ++x) {
                    pixel_hash = dm2_v1_boot_packaged_capture_hash_step(
                        pixel_hash,
                        src[x]);
                }
            }
            out_receipt->sampled_title_pixel_hash =
                dm2_v1_boot_packaged_capture_hash_step(
                    out_receipt->sampled_title_pixel_hash,
                    pixel_hash);
            for (hash_i = 0; hash_i < title_hash_count; ++hash_i) {
                if (title_hashes[hash_i] == pixel_hash) {
                    seen_hash = 1;
                    break;
                }
            }
            if (!seen_hash && title_hash_count < 3) {
                title_hashes[title_hash_count++] = pixel_hash;
            }
        }
        dm2_v1_boot_gdat_image_asset_free(pixels);
    }
    out_receipt->sampled_title_unique_pixel_hash_count =
        title_hash_count;

    out_receipt->sampled_menu_composite_hash = 0x324d5348u;
    for (i = 0; i < (int)(sizeof(k_selected_rows) / sizeof(k_selected_rows[0])); ++i) {
        DM2_V1_BootStartupViewModel sample_view;
        DM2_V1_BootStartupPackagedFullStartReceipt sample_package;
        DM2_V1_BootStartupRealVisualCaptureReceipt sample_capture;
        DM2_V1_BootRuntimeStartupSnapshot sample_snapshot = *base_snapshot;
        int hash_i;
        int seen_hash = 0;
        sample_snapshot.selected_row = k_selected_rows[i];
        sample_snapshot.resume_available = 1;
        if (sample_snapshot.slot_mask == 0u) {
            sample_snapshot.slot_mask = 1u;
        }
        if (!dm2_v1_boot_startup_view_model_receipt_from_snapshot_tick(
                &sample_snapshot,
                out_receipt->title_animation_tick,
                &sample_view) ||
            !dm2_v1_boot_startup_packaged_full_start_receipt_from_host_view(
                &sample_view.host_view_receipt,
                &sample_package) ||
            sample_package.menu_row_count < 3 ||
            sample_package.selected_row != k_selected_rows[i] ||
            !sample_package.menu_capture_ready) {
            continue;
        }
        ++out_receipt->sampled_menu_selection_capture_count;
        out_receipt->sampled_menu_selection_mask |=
            1 << sample_package.selected_row;

        dm2_v1_boot_startup_real_visual_capture_receipt_init(&sample_capture);
        sample_capture.menu_row_count = sample_package.menu_row_count;
        sample_capture.hud_handoff_capture_ready =
            sample_package.hud_handoff_capture_ready;
        sample_capture.suppress_game_hud = 1;
        sample_capture.present_first_hud_frame = 0;
        sample_capture.menu_raw_screen_route_ready =
            dm2_v1_boot_startup_menu_raw_screen_receipt(
                profile,
                &sample_capture.menu_raw_screen_hash,
                &sample_capture.menu_raw_screen_byte_count);
        sample_capture.menu_raw_screen_consumed =
            sample_capture.menu_raw_screen_route_ready;
        if (dm2_v1_boot_startup_composite_capture(
                profile,
                sample_view.commands,
                sample_view.command_count,
                &sample_capture) &&
                sample_capture.composite_gdat_blit_count == 2 &&
            sample_capture.composite_pixel_hash != 0u) {
            ++out_receipt->sampled_menu_composite_capture_count;
            out_receipt->sampled_menu_composite_hash =
                dm2_v1_boot_packaged_capture_hash_step(
                    out_receipt->sampled_menu_composite_hash,
                    sample_capture.composite_pixel_hash);
            for (hash_i = 0; hash_i < menu_hash_count; ++hash_i) {
                if (menu_hashes[hash_i] ==
                    sample_capture.composite_pixel_hash) {
                    seen_hash = 1;
                    break;
                }
            }
            if (!seen_hash && menu_hash_count < 3) {
                menu_hashes[menu_hash_count++] =
                    sample_capture.composite_pixel_hash;
            }
        }
    }
    out_receipt->sampled_menu_unique_composite_hash_count =
        menu_hash_count;

    {
        DM2_V1_BootStartupHostViewReceipt runtime_view;
        dm2_v1_boot_startup_host_view_receipt_clear(&runtime_view);
        if (dm2_v1_boot_startup_host_view_receipt_from_runtime_state(
                profile,
                0,
                base_snapshot->startup_save_root,
                base_snapshot->resume_available,
                base_snapshot->slot_mask,
                base_snapshot->selected_row,
                0,
                &runtime_view) &&
            runtime_view.runtime_handoff_ready &&
            runtime_view.first_hud_frame_ready &&
            runtime_view.runtime_action_ready &&
            !runtime_view.draw_startup_menu &&
            runtime_view.status == NULL) {
            out_receipt->sampled_runtime_hud_handoff_capture_ready = 1;
        }
    }

    out_receipt->real_gdat_capture_breadth_ready =
        out_receipt->sampled_title_timing_capture_count >= 3 &&
        out_receipt->sampled_title_pixel_capture_count >= 3 &&
        out_receipt->sampled_title_unique_pixel_hash_count >= 1 &&
        out_receipt->sampled_title_pixel_hash != 0u &&
        out_receipt->sampled_menu_selection_capture_count >= 3 &&
        out_receipt->sampled_menu_composite_capture_count >= 3 &&
        /* SHOW_MENU_SCREEN is a source-owned static menu surface. Selection
         * remains input state; requiring Firestaff to generate three visual
         * variants would force a synthetic overlay. */
        out_receipt->sampled_menu_unique_composite_hash_count >= 1 &&
        out_receipt->sampled_menu_composite_hash != 0u &&
        (out_receipt->sampled_menu_selection_mask & 0x7) == 0x7 &&
        out_receipt->sampled_runtime_hud_handoff_capture_ready;
    return out_receipt->real_gdat_capture_breadth_ready;
}

static int dm2_v1_boot_startup_raw_gdat_hash(
    DM2_V1_BootProfile *profile,
    int category,
    int index,
    int field,
    uint32_t seed,
    uint32_t *out_hash,
    uint32_t *out_count)
{
    DM2_V1_BootGraphicsDat *gfx;
    const uint8_t *raw;
    size_t raw_size = 0;
    size_t i;
    uint32_t hash = seed;

    if (out_hash) *out_hash = 0u;
    if (out_count) *out_count = 0u;
    if (!profile || !profile->graphics_dat || !out_hash || !out_count) {
        return 0;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    raw = dm2_v1_asset_load_sized(&gfx->loader,
                                  category,
                                  index,
                                  field,
                                  &raw_size);
    if (!raw || raw_size == 0 || raw_size > UINT32_MAX) {
        return 0;
    }
    /* skproject/SKWIN/SkWinCore.cpp SHOW_MENU_SCREEN lines 55187-55196
     * first queries the raw TITLE GDAT entries, then presents/decodes them.
     * Hashing the raw GDAT payload alongside decoded pixels proves both
     * layers came from GRAPHICS.DAT. */
    for (i = 0; i < raw_size; ++i) {
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, raw[i]);
    }
    *out_hash = hash;
    *out_count = (uint32_t)raw_size;
    return 1;
}

static int dm2_v1_boot_startup_typed_raw_gdat_hash(
    DM2_V1_BootProfile *profile,
    int category,
    int index,
    int type,
    int field,
    uint32_t seed,
    uint32_t *out_hash,
    uint32_t *out_count)
{
    DM2_V1_BootGraphicsDat *gfx;
    const uint8_t *raw;
    size_t raw_size = 0;
    size_t i;
    uint32_t hash = seed;

    if (out_hash) *out_hash = 0u;
    if (out_count) *out_count = 0u;
    if (!profile || !profile->graphics_dat || !out_hash || !out_count) {
        return 0;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    raw = dm2_v1_asset_load_typed_sized(&gfx->loader,
                                        category,
                                        index,
                                        type,
                                        field,
                                        &raw_size);
    if (!raw || raw_size == 0 || raw_size > UINT32_MAX) {
        return 0;
    }
    /* skproject/SKWIN QUERY_GDAT_ENTRY_DATA_PTR(cls1, cls2, cls3, cls4)
     * keeps typed GDAT payloads separate: dtImage is decoded as a bitmap,
     * while dtRaw7/dtRaw8/dtPalIRGB/dtImageOffset remain data records. */
    for (i = 0; i < raw_size; ++i) {
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, raw[i]);
    }
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, (uint32_t)type);
    *out_hash = hash;
    *out_count = (uint32_t)raw_size;
    return 1;
}

int dm2_v1_boot_wall_gfx_ornate_animation_field(
    DM2_V1_BootProfile *profile, uint8_t wall_gfx_index, uint32_t tick,
    uint32_t delta, uint8_t *out_field, uint32_t *out_receipt_hash)
{
    DM2_V1_BootGraphicsDat *gfx;
    uint16_t frame = 0u;
    uint32_t receipt = 0u;

    if (out_field) *out_field = 0u;
    if (out_receipt_hash) *out_receipt_hash = 0u;
    if (!profile || !profile->graphics_dat || !out_field ||
        !out_receipt_hash) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    if (!dm2_v1_asset_query_ornate_animation_frame(
            &gfx->loader, DM2_GDAT_CATEGORY_WALL_GFX, wall_gfx_index,
            tick, delta, &frame, &receipt) || frame > 63u) {
        return 0;
    }
    /* SUMMARIZE_STONE_ROOM packs frame in bits 10.. then the viewport's
     * WALL_GFX resolver uses ((packed >> 8) & 0xff) + 1. */
    *out_field = (uint8_t)(frame * 4u + 1u);
    *out_receipt_hash = dm2_v1_boot_packaged_capture_hash_step(
        receipt, *out_field);
    return *out_receipt_hash != 0u;
}

int dm2_v1_boot_gdat_raw_asset_proof(
    DM2_V1_BootProfile *profile,
    int category,
    int index,
    int field,
    uint32_t seed,
    uint32_t *out_hash,
    uint32_t *out_byte_count)
{
    if (out_hash) *out_hash = 0u;
    if (out_byte_count) *out_byte_count = 0u;
    if (category < 0 || index < 0 || field < 0 || !out_hash ||
        !out_byte_count) {
        return 0;
    }
    /* The sized loader bounds the returned range to this GDAT entry.  Do not
     * let M11 consume decoded pixels until that original byte interval has
     * been independently accepted. */
    return dm2_v1_boot_startup_raw_gdat_hash(profile,
                                             category,
                                             index,
                                             field,
                                             seed,
                                             out_hash,
                                             out_byte_count) &&
           *out_hash != 0u && *out_byte_count > 0u;
}

int dm2_v1_boot_gdat_typed_raw_asset_proof(
    DM2_V1_BootProfile *profile,
    int category,
    int index,
    int type,
    int field,
    uint32_t seed,
    uint32_t *out_hash,
    uint32_t *out_byte_count)
{
    if (out_hash) *out_hash = 0u;
    if (out_byte_count) *out_byte_count = 0u;
    if (category < 0 || index < 0 || type < 0 || field < 0 || !out_hash ||
        !out_byte_count) {
        return 0;
    }
    return dm2_v1_boot_startup_typed_raw_gdat_hash(profile,
                                                   category,
                                                   index,
                                                   type,
                                                   field,
                                                   seed,
                                                   out_hash,
                                                   out_byte_count) &&
           *out_hash != 0u && *out_byte_count > 0u;
}

const DM2_V1_AssetLoader *dm2_v1_boot_asset_loader(
    const DM2_V1_BootProfile *profile)
{
    DM2_V1_BootGraphicsDat *gfx;
    if (!profile || !profile->graphics_dat) return NULL;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    return &gfx->loader;
}

static int dm2_v1_boot_runtime_raw_gdat_hash_add(
    DM2_V1_BootProfile *profile,
    int category,
    int index,
    int field,
    uint32_t *io_hash,
    uint32_t *io_count)
{
    uint32_t entry_hash = 0u;
    uint32_t entry_count = 0u;
    if (!io_hash || !io_count) {
        return 0;
    }
    if (!dm2_v1_boot_startup_raw_gdat_hash(profile,
                                           category,
                                           index,
                                           field,
                                           0x32485552u,
                                           &entry_hash,
                                           &entry_count)) {
        return 0;
    }
    *io_hash = dm2_v1_boot_packaged_capture_hash_step(*io_hash, entry_hash);
    *io_hash = dm2_v1_boot_packaged_capture_hash_step(*io_hash, entry_count);
    *io_hash = dm2_v1_boot_packaged_capture_hash_step(*io_hash,
                                                      (uint32_t)category);
    *io_hash = dm2_v1_boot_packaged_capture_hash_step(*io_hash,
                                                      (uint32_t)index);
    *io_hash = dm2_v1_boot_packaged_capture_hash_step(*io_hash,
                                                      (uint32_t)field);
    *io_count += entry_count;
    return 1;
}

static int dm2_v1_boot_runtime_typed_raw_gdat_hash_add(
    DM2_V1_BootProfile *profile,
    int category,
    int index,
    int type,
    int field,
    uint32_t *io_hash,
    uint32_t *io_count)
{
    uint32_t entry_hash = 0u;
    uint32_t entry_count = 0u;
    if (!io_hash || !io_count ||
        !dm2_v1_boot_startup_typed_raw_gdat_hash(profile,
                                                 category,
                                                 index,
                                                 type,
                                                 field,
                                                 0x32485452u,
                                                 &entry_hash,
                                                 &entry_count)) {
        return 0;
    }
    *io_hash = dm2_v1_boot_packaged_capture_hash_step(*io_hash, entry_hash);
    *io_hash = dm2_v1_boot_packaged_capture_hash_step(*io_hash, entry_count);
    *io_hash = dm2_v1_boot_packaged_capture_hash_step(*io_hash,
                                                      (uint32_t)category);
    *io_hash = dm2_v1_boot_packaged_capture_hash_step(*io_hash,
                                                      (uint32_t)index);
    *io_hash = dm2_v1_boot_packaged_capture_hash_step(*io_hash,
                                                      (uint32_t)type);
    *io_hash = dm2_v1_boot_packaged_capture_hash_step(*io_hash,
                                                      (uint32_t)field);
    *io_count += entry_count;
    return 1;
}

static int dm2_v1_boot_runtime_raw_gdat_hud_probe(
    DM2_V1_BootProfile *profile,
    int *out_portrait_count,
    uint32_t *out_portrait_hash,
    uint32_t *out_portrait_byte_count,
    uint32_t *out_core_hash,
    uint32_t *out_core_byte_count,
    int *out_interface_count)
{
    struct TypedEntry { int category; int index; int type; int field; };
    static const struct TypedEntry k_interface_entries[] = {
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
          DM2_GDAT_ENTRY_TYPE_PAL_IRGB, DM2_GDAT_INTERFACE_PALETTE_FIELD },
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
          DM2_GDAT_ENTRY_TYPE_PAL_16, DM2_GDAT_INTERFACE_PALETTE_FIELD },
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
          DM2_GDAT_ENTRY_TYPE_RAW7, DM2_GDAT_INTERFACE_RAW_LAYOUT_TABLE },
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
          DM2_GDAT_ENTRY_TYPE_RAW7, DM2_GDAT_INTERFACE_RAW_ACTION_TABLE },
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
          DM2_GDAT_ENTRY_TYPE_RAW6, 0x00 }
    };
    static const struct TypedEntry k_amiga_interface_entries[] = {
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
          DM2_GDAT_ENTRY_TYPE_PAL_IRGB, 0x00 },
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
          DM2_GDAT_ENTRY_TYPE_RAW7, DM2_GDAT_INTERFACE_RAW_LAYOUT_TABLE },
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
          DM2_GDAT_ENTRY_TYPE_RAW7, DM2_GDAT_INTERFACE_RAW_ACTION_TABLE },
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
          DM2_GDAT_ENTRY_TYPE_RAW6, 0x00 }
    };
    const struct TypedEntry *interface_entries = k_interface_entries;
    size_t interface_entry_count = sizeof(k_interface_entries) /
        sizeof(k_interface_entries[0]);
    int portrait_index;
    int portrait_count = 0;
    int interface_count = 0;
    uint32_t portrait_hash = 0x32485052u;
    uint32_t portrait_bytes = 0u;
    uint32_t core_hash = 0x32484352u;
    uint32_t core_bytes = 0u;

    if (out_portrait_count) *out_portrait_count = 0;
    if (out_portrait_hash) *out_portrait_hash = 0u;
    if (out_portrait_byte_count) *out_portrait_byte_count = 0u;
    if (out_core_hash) *out_core_hash = 0u;
    if (out_core_byte_count) *out_core_byte_count = 0u;
    if (out_interface_count) *out_interface_count = 0;
    if (!profile || !out_portrait_count || !out_portrait_hash ||
        !out_portrait_byte_count || !out_core_hash || !out_core_byte_count ||
        !out_interface_count) {
        return 0;
    }
    if (profile->platform == DM2_PLATFORM_AMIGA_EN) {
        interface_entries = k_amiga_interface_entries;
        interface_entry_count = sizeof(k_amiga_interface_entries) /
            sizeof(k_amiga_interface_entries[0]);
    }

    /* skproject/SKWIN/SkWinCore.cpp DRAW_CHAMPION_PICTURE lines
     * 12866-12880 draws the right HUD portraits from
     * GDAT_CATEGORY_CHAMPIONS; DISPLAY_RIGHT_PANEL_SQUAD_HANDS wires that
     * panel into startup/runtime handoff. */
    for (portrait_index = 0;
         portrait_index < DM2_GDAT_HUD_PORTRAIT_CACHE_LIMIT;
         ++portrait_index) {
        if (dm2_v1_boot_runtime_raw_gdat_hash_add(
                profile,
                DM2_GDAT_CATEGORY_CHAMPIONS,
                portrait_index,
                DM2_V1_VIEWPORT_GFX_HUD_PORTRAIT_FIELD,
                &portrait_hash,
                &portrait_bytes)) {
            ++portrait_count;
        }
    }
    /* skproject/SKWIN INIT and QUERY_GDAT_ENTRY_DATA_PTR keep these as
     * typed GDAT records, not as INTERFACE_GENERAL image fields. */
    for (size_t i = 0; i < interface_entry_count; ++i) {
        if (dm2_v1_boot_runtime_typed_raw_gdat_hash_add(
                profile,
                interface_entries[i].category,
                interface_entries[i].index,
                interface_entries[i].type,
                interface_entries[i].field,
                &core_hash,
                &core_bytes)) {
            ++interface_count;
        }
    }
    if (interface_count < 4 ||
        !dm2_v1_boot_runtime_raw_gdat_hash_add(profile,
                                               DM2_GDAT_CATEGORY_GRAPHICSSET,
                                               0,
                                               DM2_GDAT_GFXSET_FLOOR,
                                               &core_hash,
                                               &core_bytes) ||
        !dm2_v1_boot_runtime_raw_gdat_hash_add(profile,
                                               DM2_GDAT_CATEGORY_GRAPHICSSET,
                                               0,
                                               DM2_GDAT_GFXSET_CEIL,
                                               &core_hash,
                                               &core_bytes)) {
        return 0;
    }

    *out_portrait_count = portrait_count;
    *out_portrait_hash = portrait_hash;
    *out_portrait_byte_count = portrait_bytes;
    *out_core_hash = core_hash;
    *out_core_byte_count = core_bytes;
    *out_interface_count = interface_count;
    return portrait_count >= 4 &&
           portrait_hash != 0u &&
           portrait_bytes > 0u &&
           core_hash != 0u &&
           core_bytes > 0u;
}

static int dm2_v1_boot_runtime_decoded_gdat_hash_add(
    DM2_V1_BootProfile *profile,
    int category,
    int index,
    int field,
    uint32_t *io_hash,
    uint32_t *io_pixel_count)
{
    uint8_t *pixels = NULL;
    int w = 0;
    int h = 0;
    int stride = 0;
    uint32_t hash;
    int y;

    if (!io_hash || !io_pixel_count ||
        dm2_v1_boot_gdat_image_asset_fetch(profile,
                                           category,
                                           index,
                                           field,
                                           &pixels,
                                           &w,
                                           &h,
                                           &stride) != 0 ||
        !pixels || w <= 0 || h <= 0 || stride < w) {
        dm2_v1_boot_gdat_image_asset_free(pixels);
        return 0;
    }
    hash = *io_hash;
    for (y = 0; y < h; ++y) {
        const uint8_t *src = pixels + (size_t)y * (size_t)stride;
        int x;
        for (x = 0; x < w; ++x) {
            hash = dm2_v1_boot_packaged_capture_hash_step(hash, src[x]);
        }
    }
    *io_hash = dm2_v1_boot_packaged_capture_hash_step(hash,
                                                      (uint32_t)category);
    *io_hash = dm2_v1_boot_packaged_capture_hash_step(*io_hash,
                                                      (uint32_t)index);
    *io_hash = dm2_v1_boot_packaged_capture_hash_step(*io_hash,
                                                      (uint32_t)field);
    *io_hash = dm2_v1_boot_packaged_capture_hash_step(*io_hash,
                                                      (uint32_t)w);
    *io_hash = dm2_v1_boot_packaged_capture_hash_step(*io_hash,
                                                      (uint32_t)h);
    *io_pixel_count += (uint32_t)(w * h);
    dm2_v1_boot_gdat_image_asset_free(pixels);
    return 1;
}

static int dm2_v1_boot_runtime_map_chip_category_hash_add(
    DM2_V1_BootProfile *profile,
    int category,
    int max_materialized,
    uint32_t *io_raw_hash,
    uint32_t *io_raw_byte_count,
    uint32_t *io_decoded_hash,
    uint32_t *io_decoded_pixel_count)
{
    DM2_V1_BootGraphicsDat *gfx;
    int entry_count;
    int materialized = 0;

    if (!profile || !profile->graphics_dat || !io_raw_hash ||
        !io_raw_byte_count || !io_decoded_hash || !io_decoded_pixel_count ||
        max_materialized <= 0) {
        return 0;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    entry_count = dm2_v1_asset_category_entry_count(&gfx->loader, category);
    if (entry_count <= 0) return 0;

    for (int index = 0; index < entry_count && materialized < max_materialized;
         ++index) {
        uint32_t raw_hash = *io_raw_hash;
        uint32_t raw_bytes = *io_raw_byte_count;
        uint32_t decoded_hash = *io_decoded_hash;
        uint32_t decoded_pixels = *io_decoded_pixel_count;
        if (dm2_v1_boot_runtime_raw_gdat_hash_add(
                profile,
                category,
                index,
                DM2_GDAT_IMG_MAP_CHIP,
                &raw_hash,
                &raw_bytes) &&
            dm2_v1_boot_runtime_decoded_gdat_hash_add(
                profile,
                category,
                index,
                DM2_GDAT_IMG_MAP_CHIP,
                &decoded_hash,
                &decoded_pixels)) {
            *io_raw_hash = raw_hash;
            *io_raw_byte_count = raw_bytes;
            *io_decoded_hash = decoded_hash;
            *io_decoded_pixel_count = decoded_pixels;
            ++materialized;
        }
    }
    return materialized;
}

static int dm2_v1_boot_runtime_graphicsset_word_values_receipt(
    DM2_V1_BootProfile *profile,
    int graphicsset_index,
    uint32_t *out_hash,
    uint32_t *out_present_mask,
    uint32_t *out_query_count,
    uint32_t *out_scene_flags,
    uint32_t *out_scene_colorkey,
    uint32_t *out_ambient_light,
    uint32_t *out_highest_light_level,
    uint32_t *out_void_random_fall,
    uint32_t *out_animated_floor,
    uint32_t *out_scene_rain,
    uint32_t *out_misty_map,
    uint32_t *out_thunder_position,
    uint32_t *out_ambient_darkness)
{
    static const uint8_t k_fields[] = {
        DM2_GDAT_GFXSET_SCENE_COLORKEY,
        DM2_GDAT_GFXSET_SCENE_FLAGS,
        DM2_GDAT_GFXSET_SCENE_RAIN,
        DM2_GDAT_GFXSET_AMBIANT_LIGHT,
        DM2_GDAT_GFXSET_HIGHEST_LIGHT_LEVEL,
        DM2_GDAT_GFXSET_MISTY_MAP,
        DM2_GDAT_GFXSET_VOID_RANDOM_FALL,
        DM2_GDAT_GFXSET_ANIMATED_FLOOR,
        DM2_GDAT_GFXSET_THUNDER_POSITION,
        DM2_GDAT_GFXSET_AMBIANT_DARKNESS,
        DM2_GDAT_GFXSET_TRIM_WALL_D1,
        DM2_GDAT_GFXSET_TRIM_WALL_D2
    };
    DM2_V1_BootGraphicsDat *gfx;
    uint32_t best_hash = 0u;
    uint32_t best_mask = 0u;
    uint32_t best_count = 0u;
    uint32_t best_scene_flags = 0u;
    uint32_t best_scene_colorkey = 0u;
    uint32_t best_ambient_light = 0u;
    uint32_t best_highest_light_level = 0u;
    uint32_t best_void_random_fall = 0u;
    uint32_t best_animated_floor = 0u;
    uint32_t best_scene_rain = 0u;
    uint32_t best_misty_map = 0u;
    uint32_t best_thunder_position = 0u;
    uint32_t best_ambient_darkness = 0u;
    int best_ready = 0;

    if (out_hash) *out_hash = 0u;
    if (out_present_mask) *out_present_mask = 0u;
    if (out_query_count) *out_query_count = 0u;
    if (out_scene_flags) *out_scene_flags = 0u;
    if (out_scene_colorkey) *out_scene_colorkey = 0u;
    if (out_ambient_light) *out_ambient_light = 0u;
    if (out_highest_light_level) *out_highest_light_level = 0u;
    if (out_void_random_fall) *out_void_random_fall = 0u;
    if (out_animated_floor) *out_animated_floor = 0u;
    if (out_scene_rain) *out_scene_rain = 0u;
    if (out_misty_map) *out_misty_map = 0u;
    if (out_thunder_position) *out_thunder_position = 0u;
    if (out_ambient_darkness) *out_ambient_darkness = 0u;
    if (!profile || !profile->graphics_dat || !out_hash ||
        !out_present_mask || !out_query_count || !out_scene_flags ||
        !out_scene_colorkey || !out_ambient_light ||
        !out_highest_light_level || !out_void_random_fall ||
        !out_animated_floor || !out_scene_rain || !out_misty_map ||
        !out_thunder_position || !out_ambient_darkness ||
        graphicsset_index < 0) {
        return 0;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;

    /* SKWIN queries the active map graphics-set directly.  A control word
     * from another set is not a valid render handoff for this map. */
    for (int attempt = 0; attempt < 1; ++attempt) {
        int candidate = graphicsset_index;
        uint32_t hash = 0x32475756u;
        uint32_t mask = 0u;
        uint32_t count = 0u;
        uint32_t scene_flags = 0u;
        uint32_t scene_colorkey = 0u;
        uint32_t ambient_light = 0u;
        uint32_t highest_light_level = 0u;
        uint32_t void_random_fall = 0u;
        uint32_t animated_floor = 0u;
        uint32_t scene_rain = 0u;
        uint32_t misty_map = 0u;
        uint32_t thunder_position = 0u;
        uint32_t ambient_darkness = 0u;
        int ready;

        for (uint32_t i = 0u;
             i < (uint32_t)(sizeof(k_fields) / sizeof(k_fields[0])); ++i) {
            uint16_t value = 0u;
            if (!dm2_v1_asset_load_word_value(&gfx->loader,
                                              DM2_GDAT_CATEGORY_GRAPHICSSET,
                                              candidate,
                                              k_fields[i],
                                              &value)) {
                continue;
            }
            mask |= 1u << i;
            ++count;
            hash = dm2_v1_boot_packaged_capture_hash_step(hash, k_fields[i]);
            hash = dm2_v1_boot_packaged_capture_hash_step(hash, value);
            if (k_fields[i] == DM2_GDAT_GFXSET_SCENE_COLORKEY) {
                scene_colorkey = value;
            } else if (k_fields[i] == DM2_GDAT_GFXSET_SCENE_FLAGS) {
                scene_flags = value;
            } else if (k_fields[i] == DM2_GDAT_GFXSET_AMBIANT_LIGHT) {
                ambient_light = value;
            } else if (k_fields[i] == DM2_GDAT_GFXSET_HIGHEST_LIGHT_LEVEL) {
                highest_light_level = value;
            } else if (k_fields[i] == DM2_GDAT_GFXSET_VOID_RANDOM_FALL) {
                void_random_fall = value;
            } else if (k_fields[i] == DM2_GDAT_GFXSET_ANIMATED_FLOOR) {
                animated_floor = value;
            } else if (k_fields[i] == DM2_GDAT_GFXSET_SCENE_RAIN) {
                scene_rain = value;
            } else if (k_fields[i] == DM2_GDAT_GFXSET_MISTY_MAP) {
                misty_map = value;
            } else if (k_fields[i] == DM2_GDAT_GFXSET_THUNDER_POSITION) {
                thunder_position = value;
            } else if (k_fields[i] == DM2_GDAT_GFXSET_AMBIANT_DARKNESS) {
                ambient_darkness = value;
            }
        }
        hash = dm2_v1_boot_packaged_capture_hash_step(hash,
                                                      (uint32_t)candidate);
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, mask);
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, count);
        /* SKProject map setup admits the selected GRAPHICSSET after its
         * SCENE_COLORKEY and SCENE_FLAGS reads.  The later light and weather
         * words are separate consumers: requiring them here would let an
         * unproven subsystem block an otherwise source-owned dungeon surface.
         * Keep their successfully read values in this receipt for those
         * consumers, but do not promote them to map-scene prerequisites. */
        ready = (mask & ((1u << 0) | (1u << 1))) ==
                ((1u << 0) | (1u << 1));
        if (ready || count > best_count) {
            best_hash = hash;
            best_mask = mask;
            best_count = count;
            best_scene_flags = scene_flags;
            best_scene_colorkey = scene_colorkey;
            best_ambient_light = ambient_light;
            best_highest_light_level = highest_light_level;
            best_void_random_fall = void_random_fall;
            best_animated_floor = animated_floor;
            best_scene_rain = scene_rain;
            best_misty_map = misty_map;
            best_thunder_position = thunder_position;
            best_ambient_darkness = ambient_darkness;
            best_ready = ready;
        }
        if (ready) {
            break;
        }
    }
    *out_hash = best_hash;
    *out_present_mask = best_mask;
    *out_query_count = best_count;
    *out_scene_flags = best_scene_flags;
    *out_scene_colorkey = best_scene_colorkey;
    *out_ambient_light = best_ambient_light;
    *out_highest_light_level = best_highest_light_level;
    *out_void_random_fall = best_void_random_fall;
    *out_animated_floor = best_animated_floor;
    *out_scene_rain = best_scene_rain;
    *out_misty_map = best_misty_map;
    *out_thunder_position = best_thunder_position;
    *out_ambient_darkness = best_ambient_darkness;
    return best_ready;
}

int dm2_v1_boot_graphicsset_scene_control(
    DM2_V1_BootProfile *profile,
    int graphicsset_index,
    uint32_t *out_hash,
    uint32_t *out_present_mask,
    uint32_t *out_query_count,
    uint32_t *out_scene_flags,
    uint32_t *out_scene_colorkey,
    uint32_t *out_ambient_light,
    uint32_t *out_highest_light_level,
    uint32_t *out_void_random_fall,
    uint32_t *out_animated_floor,
    uint32_t *out_scene_rain,
    uint32_t *out_misty_map,
    uint32_t *out_thunder_position,
    uint32_t *out_ambient_darkness)
{
    return dm2_v1_boot_runtime_graphicsset_word_values_receipt(
        profile,
        graphicsset_index,
        out_hash,
        out_present_mask,
        out_query_count,
        out_scene_flags,
        out_scene_colorkey,
        out_ambient_light,
        out_highest_light_level,
        out_void_random_fall,
        out_animated_floor,
        out_scene_rain,
        out_misty_map,
        out_thunder_position,
        out_ambient_darkness);
}

int dm2_v1_boot_gdat_scene_m11_command_plan(
    DM2_V1_BootProfile *profile,
    int graphicsset_index,
    DM2_V1_GdatSceneM11CommandPlan *out_plan)
{
    DM2_V1_BootGraphicsDat *gfx;

    if (out_plan) memset(out_plan, 0, sizeof(*out_plan));
    if (!profile || !profile->graphics_dat || !out_plan ||
        graphicsset_index < 0 || graphicsset_index > 0xff) {
        return 0;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    return dm2_v1_gdat_scene_m11_command_plan_build(
        &gfx->loader, (uint8_t)graphicsset_index, out_plan);
}

int dm2_v1_boot_gdat_wall_m11_command_plan(
    DM2_V1_BootProfile *profile, int graphicsset_index,
    DM2_V1_GdatWallM11CommandPlan *out_plan)
{
    DM2_V1_BootGraphicsDat *gfx;
    if (out_plan) memset(out_plan, 0, sizeof(*out_plan));
    if (!profile || !profile->graphics_dat || !out_plan ||
        graphicsset_index < 0 || graphicsset_index > 0xff) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    return dm2_v1_gdat_wall_m11_command_plan_build(
        &gfx->loader, (uint8_t)graphicsset_index, out_plan);
}

int dm2_v1_boot_gdat_wall_m11_command_plan_for_scene(
    DM2_V1_BootProfile *profile, int graphicsset_index,
    int movement_active, int graphics_flip_parity,
    DM2_V1_GdatWallM11CommandPlan *out_plan)
{
    DM2_V1_BootGraphicsDat *gfx;
    if (out_plan) memset(out_plan, 0, sizeof(*out_plan));
    if (!profile || !profile->graphics_dat || !out_plan ||
        graphicsset_index < 0 || graphicsset_index > 0xff) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    return dm2_v1_gdat_wall_m11_command_plan_build_for_scene(
        &gfx->loader, (uint8_t)graphicsset_index, movement_active,
        graphics_flip_parity, out_plan);
}

int dm2_v1_boot_gdat_door_overlay_m11_command_plan(
    DM2_V1_BootProfile *profile, const DM2_V1_DoorRenderPlan *door_plan,
    DM2_V1_GdatDoorOverlayM11CommandPlan *out_plan)
{
    DM2_V1_BootGraphicsDat *gfx;
    if (out_plan) memset(out_plan, 0, sizeof(*out_plan));
    if (!profile || !profile->graphics_dat || !door_plan || !out_plan) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    return dm2_v1_gdat_door_overlay_m11_command_plan_build(
        &gfx->loader, door_plan, out_plan);
}

/* SKULLWIN/c_querydb.cpp:2447-2473 selects a different distance table
 * and GRAPHICSSET conversion field while the viewport is moving. */
static int dm2_v1_boot_door_temp_light(
    DM2_V1_BootGraphicsDat *gfx, const DM2_V1_GdatDoorOverlayM11Command *command,
    int half_step_light, uint8_t light, const uint8_t **conversion,
    uint8_t *darkness)
{
    static const uint8_t moving_distance_darkness[] = {0u, 0u, 5u, 19u, 36u};
    /* SKULLWIN/c_gui_vp.cpp:4890-4911 passes distance 0 for a panel that has
     * its own picture for the distance; only the shrunk retry is darkened. */
    uint8_t distance = command->kind == DM2_V1_GDAT_DOOR_PANEL
        ? command->light_palette
        : (command->kind == DM2_V1_GDAT_DOOR_BUTTON ||
           command->kind == DM2_V1_GDAT_DOOR_OVERLAY_ORNATE ||
           command->kind == DM2_V1_GDAT_DOOR_OVERLAY_DESTROYED_MASK)
        ? command->draw_distance : 0u;
    size_t size = 0u;
    if (!gfx || light > 64u || distance >= sizeof(moving_distance_darkness))
        return 0;
    *conversion = dm2_v1_asset_load_typed_sized(&gfx->loader,
        DM2_GDAT_CATEGORY_GRAPHICSSET, command->graphicsset_index,
        DM2_GDAT_ENTRY_TYPE_RAW7, distance + (half_step_light ? 9 : 0),
        &size);
    if (*conversion && size != 256u) return 0;
    if (*conversion) {
        *darkness = light;
        return 1;
    }
    if (half_step_light) {
        *darkness = (uint8_t)(64u -
            (((64u - moving_distance_darkness[distance]) * (64u - light)) >> 6));
        return 1;
    }
    return dm2_v1_gdat_door_light_palette_darkness(light, distance, darkness);
}

int dm2_v1_boot_gdat_door_overlay_apply_light_palette(
    DM2_V1_BootProfile *profile,
    uint8_t c_light_parameter,
    uint32_t c_light_receipt_hash,
    DM2_V1_GdatDoorOverlayM11CommandPlan *plan)
{
    DM2_V1_GdatDoorOverlayM11CommandPlan candidate;
    DM2_V1_InterfaceActionTable table;
    int table_loaded = 0;
    int transformed = 0;

    if (!profile || !profile->graphics_dat || !plan || !plan->valid ||
        !plan->command_hash || !c_light_receipt_hash ||
        c_light_parameter > 64u) {
        return 0;
    }
    /* HME-242 has no loadable INTERFACE_GENERAL/dt07/2 action table.
     * SKProject's source dispatch consequently does not enter _0b36_037e;
     * keep the authenticated 16-colour door-local palettes intact rather
     * than applying a PC-only transform or rejecting the door frame.
     * The Amiga file has no such table either. */
    if ((profile->platform == DM2_PLATFORM_FMTOWNS_JA ||
         profile->platform == DM2_PLATFORM_AMIGA_EN) &&
        !dm2_v1_boot_interface_action_table(profile, &table)) {
        return 1;
    }
    candidate = *plan;
    for (uint8_t i = 0u; i < candidate.command_count; ++i) {
        DM2_V1_GdatDoorOverlayM11Command *command = &candidate.commands[i];
        uint8_t darkness;
        uint32_t hash = 2166136261u;

        if (command->direct_scene_palette || command->direct_temp_palette) {
            const uint8_t *conversion = NULL;
            darkness = c_light_parameter;
            if (command->direct_temp_palette &&
                !dm2_v1_boot_door_temp_light(
                    (DM2_V1_BootGraphicsDat *)profile->graphics_dat, command,
                    candidate.half_step_light || command->movement_active,
                    c_light_parameter, &conversion, &darkness))
                return 0;
            for (unsigned p = 0u; p < 256u; ++p)
                command->lit_palette256[p] = conversion ? conversion[p] : (uint8_t)p;
            if (darkness &&
                ((!table_loaded && !dm2_v1_boot_interface_action_table(profile, &table)) ||
                 !dm2_v1_interface_action_table_remap_palette(&table,
                     command->lit_palette256, 256u, darkness, -1, -1)))
                return 0;
            if (darkness) table_loaded = 1;
            for (unsigned p = 0u; p < 256u; ++p) {
                hash ^= command->lit_palette256[p];
                hash *= 16777619u;
            }
            command->lit_palette256_hash = hash ? hash : 1u;
            memcpy(command->palette16, command->lit_palette256, 16u);
            hash = 2166136261u;
            for (unsigned p = 0u; p < 16u; ++p) {
                hash ^= command->palette16[p];
                hash *= 16777619u;
            }
            command->palette_hash = hash ? hash : 1u;
            command->palette_darkness = darkness;
            command->palette_light_receipt_hash = c_light_receipt_hash;
            command->palette_transform_hash = command->lit_palette256_hash;
            command->selection_hash = dm2_v1_boot_packaged_capture_hash_step(
                command->selection_hash, command->palette_transform_hash);
            ++transformed;
            continue;
        }
        int top_frame = command->kind == DM2_V1_GDAT_DOOR_FRAME &&
            command->rect_table_hash && command->rect_row_hash;
        if (command->kind != DM2_V1_GDAT_DOOR_PANEL &&
            command->kind != DM2_V1_GDAT_DOOR_BUTTON &&
            command->kind != DM2_V1_GDAT_DOOR_OVERLAY_ORNATE &&
            command->kind != DM2_V1_GDAT_DOOR_OVERLAY_DESTROYED_MASK && !top_frame &&
            command->kind != DM2_V1_GDAT_DOOR_SIDE_FRAME_LEFT &&
            command->kind != DM2_V1_GDAT_DOOR_SIDE_FRAME_RIGHT) {
            continue;
        }
        /* Top frames use DRAW_DUNGEON_GRAPHIC's direct _B073 mapping.
         * Panels and jambs use QUERY_TEMP_PICST and its optional
         * GRAPHICSSET conversion. Transparency is tested during the blit. */
        DM2_V1_BootGraphicsDat *gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
        uint8_t distance = (command->kind == DM2_V1_GDAT_DOOR_PANEL ||
                            command->kind == DM2_V1_GDAT_DOOR_BUTTON ||
                            command->kind == DM2_V1_GDAT_DOOR_OVERLAY_ORNATE ||
                            command->kind == DM2_V1_GDAT_DOOR_OVERLAY_DESTROYED_MASK)
            ? command->draw_distance : 0u;
        const uint8_t *conversion = NULL;
        if (top_frame) darkness = c_light_parameter;
        else if (!dm2_v1_boot_door_temp_light(
                     gfx, command,
                     candidate.half_step_light || command->movement_active,
                     c_light_parameter, &conversion, &darkness))
            return 0;
        if (conversion) {
            for (unsigned p = 0u; p < 16u; ++p)
                command->palette16[p] = conversion[command->palette16[p]];
        }
        if ((darkness && !table_loaded &&
             !dm2_v1_boot_interface_action_table(profile, &table)) ||
            (darkness && !dm2_v1_interface_action_table_remap_palette(
                &table, command->palette16, 16u, darkness, -1, -1))) {
            return 0;
        }
        if (darkness) table_loaded = 1;
        for (size_t p = 0u; p < sizeof(command->palette16); ++p) {
            /* The renderer checks this with the same FNV-1a sum. */
            hash ^= command->palette16[p];
            hash *= 16777619u;
        }
        command->palette_hash = hash ? hash : 1u;
        hash = dm2_v1_boot_packaged_capture_hash_step(
            2166136261u, c_light_receipt_hash);
        hash = dm2_v1_boot_packaged_capture_hash_step(
            hash, distance);
        hash = dm2_v1_boot_packaged_capture_hash_step(
            hash, c_light_parameter);
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, darkness);
        hash = dm2_v1_boot_packaged_capture_hash_step(
            hash, command->palette_hash);
        command->palette_darkness = darkness;
        command->palette_light_receipt_hash = c_light_receipt_hash;
        command->palette_transform_hash = hash ? hash : 1u;
        command->selection_hash = dm2_v1_boot_packaged_capture_hash_step(
            command->selection_hash, command->palette_transform_hash);
        ++transformed;
    }
    if (transformed > 0 &&
        !dm2_v1_gdat_door_overlay_m11_command_plan_refresh_hash(&candidate)) {
        return 0;
    }
    *plan = candidate;
    return 1;
}

static uint32_t dm2_v1_boot_hash_u8_span(const uint8_t *bytes, size_t size);

int dm2_v1_boot_gdat_scene_m11_apply_light_palette(
    DM2_V1_BootProfile *profile,
    int movement_active,
    uint8_t c_light_parameter,
    uint32_t c_light_receipt_hash,
    DM2_V1_GdatSceneM11CommandPlan *plan)
{
    DM2_V1_GdatSceneM11CommandPlan candidate;
    DM2_V1_InterfaceActionTable table;

    (void)movement_active; /* Direct scene draws do not use the moving dt07 path. */

    if (!profile || !profile->graphics_dat || !plan || !plan->valid ||
        plan->command_hash == 0u || !c_light_receipt_hash ||
        c_light_parameter > 64u) {
        return 0;
    }
    /* HME-242 U4 and Amiga v5 IMG3 planes use their physical light palettes
     * when the PC interface action table is unavailable. */
    if (!dm2_v1_boot_interface_action_table(profile, &table)) {
        if (profile->platform == DM2_PLATFORM_FMTOWNS_JA ||
            profile->platform == DM2_PLATFORM_AMIGA_EN) {
            candidate = *plan;
            int native_plane_count = 0;
            for (size_t i = 0u; i < 2u; ++i) {
                DM2_V1_GdatSceneM11Command *command = &candidate.commands[i];
                int native_palette_plane =
                    (profile->platform == DM2_PLATFORM_FMTOWNS_JA &&
                     command->format == DM2_IMG_FMT_U4 &&
                     command->physical_palette_indices) ||
                    (profile->platform == DM2_PLATFORM_AMIGA_EN &&
                     command->format == DM2_IMG_FMT_IMG3 &&
                     !command->physical_palette_indices);
                if (native_palette_plane && command->palette_hash != 0u) {
                    ++native_plane_count;
                    command->palette_translation_field = 0u;
                    command->palette_translation_hash = 0u;
                    command->palette_darkness = 0u;
                    command->palette_light_receipt_hash = c_light_receipt_hash;
                    /* A nonzero transform receipt is required by M11. Its
                     * hash binds source mode, scene, c_light and palette. */
                    uint32_t hash = dm2_v1_boot_packaged_capture_hash_step(
                        2166136261u, c_light_receipt_hash);
                    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
                        command->field);
                    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
                        command->physical_palette_indices);
                    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
                        command->palette_hash);
                    command->palette_transform_hash = hash ? hash : 1u;
                }
            }
            if (native_plane_count != 2 ||
                !dm2_v1_gdat_scene_m11_command_plan_refresh_draw_order(
                    &candidate)) return 0;
            *plan = candidate;
            return 1;
        }
        return 0;
    }
    candidate = *plan;
    for (size_t i = 0u; i < 2u; ++i) {
        DM2_V1_GdatSceneM11Command *command = &candidate.commands[i];
        uint8_t translation_field;
        uint8_t darkness;
        uint32_t hash = 2166136261u;

        /* DRAW_DUNGEON_GRAPHIC lights the source palette directly. */
        if ((dm2_v1_boot_lights_like_pc(profile)) &&
            (command->format == DM2_IMG_FMT_IMG9 ||
             command->format == DM2_IMG_FMT_U8)) {
            uint32_t h = 2166136261u;
            /* DRAW_DUNGEON_GRAPHIC calls PALETTE_TRANSLATE_WITH_LIGHTING
             * directly. It does not enter the dt07 translation path. */
            /* SKWINSPX v4 skbltgfx.cpp QUERY_GDAT_SUMMARY_IMAGE and
             * PALETTE_TRANSLATE_WITH_LIGHTING use all 256 identity entries
             * when the source image has no local 4-bit palette. */
            command->palette_translation_field = 0u;
            command->palette_translation_hash = 0u;
            for (unsigned p = 0u; p < 256u; ++p)
                command->lit_palette256[p] = (uint8_t)p;
            if (c_light_parameter &&
                !dm2_v1_interface_action_table_remap_palette(
                    &table, command->lit_palette256, 256u,
                    c_light_parameter, -1, -1)) return 0;
            for (unsigned p = 0u; p < 256u; ++p) {
                h ^= command->lit_palette256[p];
                h *= 16777619u;
            }
            command->lit_palette256_hash = h ? h : 1u;
            command->palette_darkness = c_light_parameter;
            command->palette_light_receipt_hash = c_light_receipt_hash;
            command->palette_transform_hash = command->lit_palette256_hash;
            continue;
        }
        if (command->format != DM2_IMG_FMT_IMG3 &&
            command->format != DM2_IMG_FMT_U4) {
            command->palette_translation_field = 0u;
            command->palette_translation_hash = 0u;
            command->palette_darkness = 0u;
            command->palette_light_receipt_hash = 0u;
            command->palette_transform_hash = 0u;
            continue;
        }

        if (!dm2_v1_gdat_scene_m11_plane_palette_darkness(
                command->field, c_light_parameter, &darkness)) {
            return 0;
        }
        /* DRAW_DUNGEON_GRAPHIC calls the lighting transform directly,
         * including for local 16-colour palettes. The dt07 lookup belongs
         * to the separate _32cb_0804 temporary-picture path. */
        command->palette_translation_hash = 0u;
        translation_field = 0u;
        /* SKWIN/SkWinCore.cpp DRAW_DUNGEON_GRAPHIC (48016-48026)
         * passes -1 for both floor and ceiling color keys. The scene
         * colorkey is used by other graphics, not by these opaque planes.
         * _0b36_037e (21830) leaves the palette untouched at zero light. */
        if (darkness != 0u &&
            !dm2_v1_interface_action_table_remap_palette(
                &table, command->palette16, sizeof(command->palette16),
                darkness, -1, -1)) {
            return 0;
        }
        command->palette_translation_field = translation_field;
        /* The viewport recomputes this hash with FNV-1a over the 16-byte
         * local palette, so match that exactly rather than the boot's
         * packaged-capture step. */
        {
            uint32_t pal_hash = 2166136261u;
            for (size_t p = 0u; p < sizeof(command->palette16); ++p) {
                pal_hash ^= command->palette16[p];
                pal_hash *= 16777619u;
            }
            command->palette_hash = pal_hash ? pal_hash : 1u;
        }
        hash = dm2_v1_boot_packaged_capture_hash_step(
            2166136261u, c_light_receipt_hash);
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, command->field);
        hash = dm2_v1_boot_packaged_capture_hash_step(
            hash, command->palette_translation_field);
        hash = dm2_v1_boot_packaged_capture_hash_step(
            hash, command->palette_translation_hash);
        hash = dm2_v1_boot_packaged_capture_hash_step(
            hash, c_light_parameter);
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, darkness);
        hash = dm2_v1_boot_packaged_capture_hash_step(
            hash, command->palette_hash);
        command->palette_darkness = darkness;
        command->palette_light_receipt_hash = c_light_receipt_hash;
        command->palette_transform_hash = hash ? hash : 1u;
    }
    if (!dm2_v1_gdat_scene_m11_command_plan_refresh_draw_order(&candidate)) {
        return 0;
    }
    *plan = candidate;
    return 1;
}

static int dm2_v1_boot_gdat_hud_source_move_arrow_plan(
    DM2_V1_BootProfile *profile,
    DM2_V1_GdatHudM11CommandPlan *out_plan)
{
    DM2_V1_BootGraphicsDat *gfx;
    DM2_V1_ViewportRect destinations[6];
    uint32_t raw4_hash = 2166136261u;
    int built;
    if (!profile || !profile->graphics_dat || !out_plan) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    for (int arrow = 0; arrow < 6; ++arrow) {
        DM2_V1_InterfaceRect source_rect;
        if (!dm2_v1_boot_query_blit_rect_for_dimensions(
                profile, (uint16_t)(40 + arrow), 29, 23, &source_rect)) {
            profile->last_hud_m11_plan_failure_stage =
                DM2_V1_BOOT_HUD_PLAN_FAILURE_ARROW_RECT;
            profile->last_hud_m11_plan_failure_index = arrow;
            return 0;
        }
        destinations[arrow] = (DM2_V1_ViewportRect){
            source_rect.x, source_rect.y, source_rect.w, source_rect.h };
    }
    if (profile->platform == DM2_PLATFORM_MAC_EN ||
        profile->platform == DM2_PLATFORM_MAC_FR) {
        built = dm2_v1_gdat_hud_m11_command_plan_build_mac_move_arrows(
            &gfx->loader, destinations, out_plan);
    } else {
        built = dm2_v1_gdat_hud_m11_command_plan_build_source_move_arrows(
            &gfx->loader, destinations, out_plan);
    }
    if (!built) {
        profile->last_hud_m11_plan_failure_stage =
            DM2_V1_BOOT_HUD_PLAN_FAILURE_ARROW_ASSET;
        profile->last_hud_m11_plan_failure_index = -1;
        return 0;
    }
    /* DOS/Mac source-native and Amiga plans retain their existing receipts.
     * Towns' HUD compositor uniquely requires a table hash on each appended
     * command; its movement rows live in RAW4 QUERY_BLIT_RECT rather than the
     * expanded-rectangle receipt set. */
    if (profile->platform != DM2_PLATFORM_FMTOWNS_JA) return 1;
    {
        DM2_V1_BootExpandedRectReceipt table_identity;
        if (!dm2_v1_boot_query_expanded_rect_receipt(
                profile, 0x00a1u, &table_identity) ||
            !table_identity.valid || !table_identity.raw4_hash) {
            profile->last_hud_m11_plan_failure_stage =
                DM2_V1_BOOT_HUD_PLAN_FAILURE_ARROW_RAW4;
            profile->last_hud_m11_plan_failure_index = -1;
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        raw4_hash = table_identity.raw4_hash;
    }
    for (int arrow = 0; arrow < 6; ++arrow) {
        DM2_V1_GdatHudM11Command *command = &out_plan->commands[arrow];
        if (command->kind != DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW ||
            command->destination_rect_id != (uint16_t)(40 + arrow)) {
            profile->last_hud_m11_plan_failure_stage =
                DM2_V1_BOOT_HUD_PLAN_FAILURE_ARROW_RAW4;
            profile->last_hud_m11_plan_failure_index = arrow;
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        command->destination_table_hash = raw4_hash;
    }
    out_plan->command_hash =
        dm2_v1_gdat_hud_m11_command_plan_hash(out_plan);
    out_plan->valid = out_plan->command_hash != 0u;
    if (!out_plan->valid) {
        dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
        return 0;
    }
    return 1;
}

static int dm2_v1_boot_gdat_hud_source_native_platform(DM2_Platform platform)
{
    return platform == DM2_PLATFORM_PC_EN ||
        platform == DM2_PLATFORM_PC_FR ||
        /* JewelCase uses the DOS HUD layout. Its original GRAPHICS.DAT
         * has the same RAW4 and matching status/arrow dimensions and palettes. */
        platform == DM2_PLATFORM_PC_JEWEL ||
        platform == DM2_PLATFORM_MAC_EN ||
        platform == DM2_PLATFORM_MAC_FR ||
        platform == DM2_PLATFORM_AMIGA_EN ||
        platform == DM2_PLATFORM_FMTOWNS_JA;
}

int dm2_v1_boot_gdat_hud_m11_command_plan(
    DM2_V1_BootProfile *profile,
    const DM2_V1_HudPartyState *party,
    DM2_V1_GdatHudM11CommandPlan *out_plan)
{
    DM2_V1_BootGraphicsDat *gfx;
    DM2_V1_InterfaceRect source_portraits[4];
    DM2_V1_ViewportRect portrait_destinations[4];
    DM2_V1_ViewportRect status_pane_destinations[4];
    uint32_t status_pane_table_hash = 0u;
    uint32_t table_hash = 0u;
    int slot;

    if (out_plan) memset(out_plan, 0, sizeof(*out_plan));
    if (!profile || !profile->graphics_dat || !party || !out_plan) return 0;
    profile->last_hud_m11_plan_failure_stage =
        DM2_V1_BOOT_HUD_PLAN_FAILURE_NONE;
    profile->last_hud_m11_plan_failure_index = -1;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    if (dm2_v1_boot_gdat_hud_source_native_platform(profile->platform)) {
        DM2_V1_ViewportRect arrow_destinations[6];
        if (!dm2_v1_boot_gdat_hud_source_move_arrow_plan(
                profile, out_plan)) return 0;
        for (int arrow = 0; arrow < 6; ++arrow)
            arrow_destinations[arrow] = out_plan->commands[arrow].destination;
        dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
        if (!dm2_v1_boot_interface_hud_portrait_destinations(
                profile, source_portraits, &table_hash) || !table_hash) {
            return 0;
        }
        for (slot = 0; slot < 4; ++slot) {
            DM2_V1_BootExpandedRectReceipt pane_receipt;
            if (source_portraits[slot].x < 0 ||
                source_portraits[slot].y < 0 ||
                source_portraits[slot].w <= 0 ||
                source_portraits[slot].h <= 0) return 0;
            portrait_destinations[slot] = (DM2_V1_ViewportRect){0};
            if (slot < party->champion_count && party->champions[slot].occupied &&
                (!party->champions[slot].current_hp_source_bound ||
                 party->champions[slot].current_hp != 0)) {
                DM2_V1_InterfaceRect rect;
                if (!dm2_v1_boot_hud_portrait_rect(profile, slot,
                        party->champions[slot].portrait_index, &rect)) return 0;
                portrait_destinations[slot] = (DM2_V1_ViewportRect){
                    rect.x, rect.y, rect.w, rect.h };
            }
            if (!dm2_v1_boot_query_expanded_rect_receipt(
                    profile, (uint16_t)(0xa1u + slot), &pane_receipt) ||
                !pane_receipt.valid || !pane_receipt.raw4_hash ||
                pane_receipt.rect.x < 0 || pane_receipt.rect.y < 0 ||
                pane_receipt.rect.w <= 0 || pane_receipt.rect.h <= 0 ||
                (slot != 0 &&
                 pane_receipt.raw4_hash != status_pane_table_hash))
                return 0;
            status_pane_table_hash = pane_receipt.raw4_hash;
            status_pane_destinations[slot] = (DM2_V1_ViewportRect){
                pane_receipt.rect.x,
                pane_receipt.rect.y,
                pane_receipt.rect.w,
                pane_receipt.rect.h };
            if (status_pane_destinations[slot].w <= 0 ||
                status_pane_destinations[slot].h <= 0) return 0;
        }
        if (profile->platform == DM2_PLATFORM_MAC_EN) {
            return dm2_v1_gdat_hud_m11_command_plan_build_mac_native(
                &gfx->loader, arrow_destinations, party,
                portrait_destinations, table_hash, status_pane_destinations,
                status_pane_table_hash, out_plan);
        }
        return dm2_v1_gdat_hud_m11_command_plan_build_source_native(
            &gfx->loader, arrow_destinations, party, 1,
            portrait_destinations, table_hash, status_pane_destinations,
            status_pane_table_hash, out_plan);
    }
    if (profile->platform == DM2_PLATFORM_FMTOWNS_JA &&
        party->towns_squad_route_valid) {
        DM2_V1_GdatHudTownsSquadSlot towns_slots[4];
        memset(towns_slots, 0, sizeof(towns_slots));
        if (party->champion_count <= 0 || party->champion_count > 4 ||
            party->towns_party_direction > 3u ||
            !party->dos_drag_position_source_bound ||
            party->dos_drag_position > 4u) return 0;
        for (slot = 0; slot < party->champion_count; ++slot) {
            const DM2_V1_HudChampionState *hero = &party->champions[slot];
            DM2_V1_GdatHudTownsSquadSlot *destination = &towns_slots[slot];
            DM2_V1_BootExpandedRectReceipt formation;
            DM2_V1_BootExpandedRectReceipt status_pane;
            int relative;
            int spell_field;
            int status_field;
            int icon_width = 0;
            int icon_height = 0;
            DM2_ImageFormat icon_format = DM2_IMG_FMT_UNKNOWN;
            uint8_t *icon_pixels;
            DM2_V1_InterfaceRect queried_rect;
            if (!hero->occupied || !hero->towns_party_position_source_bound ||
                !hero->towns_current_hp_source_bound ||
                !hero->towns_spell_cooldown_source_bound ||
                hero->towns_party_position > 3u)
                continue;
            relative = (hero->towns_party_position + 4 -
                        party->towns_party_direction) & 3;
            if (!dm2_v1_boot_query_expanded_rect_receipt(
                    profile, (uint16_t)(0x4fu + relative), &formation) ||
                !formation.raw4_hash || !formation.raw4_byte_count ||
                formation.rect.x < 0 || formation.rect.y < 0 ||
                formation.rect.w <= 0 || formation.rect.h <= 0) return 0;
            destination->valid = 1;
            destination->hero_index = slot;
            destination->relative_position = relative;
            destination->raw4_hash = formation.raw4_hash;
            destination->formation_rect_id = formation.rect_id;
            destination->formation_rect = (DM2_V1_ViewportRect){
                formation.rect.x / 2, formation.rect.y / 2,
                formation.rect.w / 2, formation.rect.h / 2 };
            /* SKWINSPX v5 skguidrw.cpp:5091-5098 omits the carried
             * relative position's figure and aura from the formation. */
            if (hero->towns_current_hp != 0 &&
                relative + 1 != party->dos_drag_position) {
                DM2_V1_GdatImageMetadata figure_metadata;
                size_t figure_raw_size = 0u;
                const uint8_t *figure_raw = dm2_v1_asset_load_typed_sized(
                    &gfx->loader,
                    DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6,
                    DM2_GDAT_ENTRY_TYPE_IMAGE, slot, &figure_raw_size);
                if (figure_raw) {
                    DM2_V1_InterfaceRect figure_blit;
                    if (figure_raw_size == 0u ||
                        !hero->towns_absdir_source_bound ||
                        hero->towns_absdir > 3u ||
                        !dm2_v1_asset_load_image_metadata(
                            &gfx->loader,
                            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6, slot,
                            &figure_metadata) ||
                        figure_metadata.bits_per_pixel != 4u ||
                        figure_metadata.width != 136u ||
                        figure_metadata.height != 17u ||
                        !dm2_v1_boot_query_blit_rect_for_dimensions(
                            profile, (uint16_t)(0x35u + relative), 17, 17,
                            &figure_blit) || figure_blit.w != 17 ||
                        figure_blit.h != 17) return 0;
                    destination->draw_squad_figure = 1;
                    destination->squad_figure_direction = (uint8_t)(
                        (hero->towns_absdir + 4u -
                         party->towns_party_direction) & 3u);
                    destination->squad_figure_rect_raw4_hash =
                        formation.raw4_hash;
                    destination->squad_figure_rect = (DM2_V1_ViewportRect){
                        figure_blit.x, figure_blit.y, figure_blit.w,
                        figure_blit.h };
                    destination->squad_figure_rect_id =
                        (uint16_t)(0x35u + relative);
                }
            }
            if (!party->towns_status_hero_source_bound ||
                !dm2_v1_boot_query_expanded_rect_receipt(
                    profile, (uint16_t)(0xa1u + slot), &status_pane) ||
                !status_pane.valid || !status_pane.raw4_hash ||
                status_pane.rect.x < 0 || status_pane.rect.y < 0 ||
                status_pane.rect.w <= 0 || status_pane.rect.h <= 0) {
                return 0;
            }
            destination->status_pane_field =
                hero->towns_current_hp == 0 ? 1
                : party->towns_status_hero_index == slot ? 9 : 0;
            destination->status_pane_rect_raw4_hash = status_pane.raw4_hash;
            destination->status_pane_rect_id = status_pane.rect_id;
            destination->status_pane_rect = (DM2_V1_ViewportRect){
                status_pane.rect.x, status_pane.rect.y,
                status_pane.rect.w, status_pane.rect.h };
            destination->mirror_flip = relative == 1 || relative == 2;
            if (party->towns_selected_hero_source_bound &&
                party->towns_selected_hero_index == slot) {
                DM2_V1_BootExpandedRectReceipt selected_rect;
                if (!hero->towns_absdir_source_bound ||
                    !party->towns_savegames1_b02_source_bound ||
                    !dm2_v1_boot_query_expanded_rect_receipt(
                        profile, 0x5eu, &selected_rect) ||
                    !selected_rect.valid || !selected_rect.raw4_hash ||
                    !dm2_v1_boot_query_blit_rect_for_dimensions(
                        profile, 0x5eu, 17, 17, &queried_rect) ||
                    queried_rect.w != 17 || queried_rect.h != 17) return 0;
                destination->draw_selected_hero_icon = 1;
                destination->selected_hero_direction = (uint8_t)(
                    (hero->towns_absdir + 4u -
                     party->towns_party_direction) & 3u);
                destination->selected_hero_variant =
                    party->towns_savegames1_b02 != 0u;
                destination->selected_hero_rect_raw4_hash =
                    selected_rect.raw4_hash;
                destination->selected_hero_rect = (DM2_V1_ViewportRect){
                    queried_rect.x, queried_rect.y,
                    queried_rect.w, queried_rect.h };
                destination->selected_hero_rect_id = 0x5eu;
            }
            if (party->towns_selected_hero_source_bound &&
                party->towns_selected_hero_index == slot &&
                hero->towns_ench_aura_source_bound &&
                hero->towns_ench_power != 0) {
                DM2_V1_BootExpandedRectReceipt aura_rect;
                DM2_V1_InterfaceRect aura_blit;
                if (!party->towns_game_tick_source_bound ||
                    !hero->towns_absdir_source_bound ||
                    !dm2_v1_boot_query_expanded_rect_receipt(
                        profile, 0x5eu, &aura_rect) ||
                    !aura_rect.valid || !aura_rect.raw4_hash ||
                    !dm2_v1_boot_query_blit_rect_for_dimensions(
                        profile, 0x5eu, 17, 17, &aura_blit)) return 0;
                {
                    DM2_V1_GdatImageMetadata aura_metadata;
                    uint8_t aura_palette[16];
                    uint32_t aura_palette_hash = 0u;
                    int aura_width = 0;
                    int aura_height = 0;
                    DM2_ImageFormat aura_format = DM2_IMG_FMT_UNKNOWN;
                    uint8_t *aura_pixels = dm2_v1_asset_load_image_field(
                        &gfx->loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
                        7, hero->towns_ench_aura, &aura_width, &aura_height,
                        &aura_format);
                    if (!aura_pixels || aura_width != 84 ||
                        aura_height != 84 || aura_format != DM2_IMG_FMT_U4 ||
                        !dm2_v1_asset_load_image_metadata(
                            &gfx->loader,
                            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7,
                            hero->towns_ench_aura, &aura_metadata) ||
                        aura_metadata.width != 84u ||
                        aura_metadata.height != 84u ||
                        aura_metadata.bits_per_pixel != 4u ||
                        !dm2_v1_asset_load_image_local_palette(
                            &gfx->loader,
                            DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 7,
                            hero->towns_ench_aura, aura_palette,
                            &aura_palette_hash) || !aura_palette_hash) {
                        dm2_v1_asset_free_pixels(aura_pixels);
                        return 0;
                    }
                    dm2_v1_asset_free_pixels(aura_pixels);
                }
                destination->draw_enchantment_aura = 1;
                destination->enchantment_aura_id = hero->towns_ench_aura;
                destination->enchantment_aura_direction = (uint8_t)(
                    (hero->towns_absdir + 4u -
                     party->towns_party_direction) & 3u);
                destination->enchantment_aura_tick_frame = (uint8_t)(
                    party->towns_game_tick & 3u);
                destination->enchantment_aura_rect = (DM2_V1_ViewportRect){
                    aura_blit.x, aura_blit.y, 21, 21 };
                destination->enchantment_aura_rect_id = 0x5eu;
                destination->enchantment_aura_rect_raw4_hash =
                    aura_rect.raw4_hash;
            }
            if (hero->towns_current_hp == 0) continue;

            spell_field = relative <= 1 ? 6 : 8;
            status_field = relative <= 1 ? 10 : 12;
            if (party->champions[slot].leader) ++status_field;
            destination->draw_spell_icon = 1;
            destination->spell_icon_field = spell_field;
            destination->spell_icon_rect_id = (uint16_t)(0x57u + relative);
            icon_pixels = dm2_v1_asset_load_image_field(
                &gfx->loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 4,
                spell_field, &icon_width, &icon_height, &icon_format);
            if (!icon_pixels || icon_width <= 0 || icon_height <= 0 ||
                icon_format == DM2_IMG_FMT_UNKNOWN ||
                !dm2_v1_boot_query_blit_rect_for_dimensions(
                    profile, destination->spell_icon_rect_id,
                    icon_width, icon_height, &queried_rect)) {
                dm2_v1_asset_free_pixels(icon_pixels);
                return 0;
            }
            dm2_v1_asset_free_pixels(icon_pixels);
            destination->spell_icon_rect = (DM2_V1_ViewportRect){
                queried_rect.x, queried_rect.y,
                queried_rect.w, queried_rect.h };
            destination->draw_status_icon = 1;
            destination->status_icon_field = status_field;
            destination->status_icon_rect_id = (uint16_t)(0x53u + relative);
            icon_pixels = dm2_v1_asset_load_image_field(
                &gfx->loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 4,
                status_field, &icon_width, &icon_height, &icon_format);
            if (!icon_pixels || icon_width <= 0 || icon_height <= 0 ||
                icon_format == DM2_IMG_FMT_UNKNOWN ||
                !dm2_v1_boot_query_blit_rect_for_dimensions(
                    profile, destination->status_icon_rect_id,
                    icon_width, icon_height, &queried_rect)) {
                dm2_v1_asset_free_pixels(icon_pixels);
                return 0;
            }
            dm2_v1_asset_free_pixels(icon_pixels);
            destination->status_icon_rect = (DM2_V1_ViewportRect){
                queried_rect.x, queried_rect.y,
                queried_rect.w, queried_rect.h };
        }
        DM2_V1_GdatHudM11CommandPlan arrows;
        memset(&arrows, 0, sizeof(arrows));
        if (!dm2_v1_gdat_hud_m11_command_plan_build_fmtowns_squad(
                &gfx->loader, party, towns_slots, out_plan)) {
            profile->last_hud_m11_plan_failure_stage =
                DM2_V1_BOOT_HUD_PLAN_FAILURE_TOWNS_SQUAD;
            profile->last_hud_m11_plan_failure_index = -1;
            return 0;
        }
        if (!dm2_v1_boot_gdat_hud_source_move_arrow_plan(profile, &arrows)) {
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        if (arrows.command_count != 6 ||
            out_plan->command_count + arrows.command_count >
                DM2_V1_GDAT_HUD_M11_COMMAND_MAX) {
            profile->last_hud_m11_plan_failure_stage =
                DM2_V1_BOOT_HUD_PLAN_FAILURE_TOWNS_APPEND;
            profile->last_hud_m11_plan_failure_index = arrows.command_count;
            dm2_v1_gdat_hud_m11_command_plan_free(&arrows);
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        for (int arrow = 0; arrow < arrows.command_count; ++arrow) {
            out_plan->commands[out_plan->command_count++] =
                arrows.commands[arrow];
            arrows.commands[arrow].pixels = NULL;
        }
        dm2_v1_gdat_hud_m11_command_plan_free(&arrows);
        out_plan->command_hash =
            dm2_v1_gdat_hud_m11_command_plan_hash(out_plan);
        out_plan->valid = out_plan->command_hash != 0u;
        if (!out_plan->valid) {
            profile->last_hud_m11_plan_failure_stage =
                DM2_V1_BOOT_HUD_PLAN_FAILURE_TOWNS_HASH;
            profile->last_hud_m11_plan_failure_index = -1;
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        return 1;
    }
    if (!dm2_v1_gdat_hud_m11_command_plan_build_for_party(
            &gfx->loader, party, out_plan) ||
        !dm2_v1_boot_interface_hud_portrait_destinations(
            profile, source_portraits, &table_hash) || table_hash == 0u) {
        dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
        return 0;
    }
    for (slot = 0; slot < 4; ++slot) {
        if (source_portraits[slot].x < 0 || source_portraits[slot].y < 0 ||
            source_portraits[slot].w <= 0 || source_portraits[slot].h <= 0) {
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        portrait_destinations[slot] = (DM2_V1_ViewportRect){0};
        if (slot < party->champion_count && party->champions[slot].occupied &&
            (!party->champions[slot].current_hp_source_bound ||
             party->champions[slot].current_hp != 0)) {
            DM2_V1_InterfaceRect rect;
            if (!dm2_v1_boot_hud_portrait_rect(profile, slot,
                    party->champions[slot].portrait_index, &rect)) {
                dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
                return 0;
            }
            portrait_destinations[slot] = (DM2_V1_ViewportRect){
                rect.x, rect.y, rect.w, rect.h };
        }
    }
    if (!dm2_v1_gdat_hud_m11_command_plan_bind_portrait_destinations(
            out_plan, party, portrait_destinations, table_hash)) return 0;
    if (profile->platform == DM2_PLATFORM_AMIGA_EN) {
        DM2_V1_GdatHudM11CommandPlan arrows;
        DM2_V1_ViewportRect status_pane_destinations[4];
        uint32_t amiga_status_pane_hash = 0u;
        memset(&arrows, 0, sizeof(arrows));
        memset(status_pane_destinations, 0,
               sizeof(status_pane_destinations));
        /* SKProject's right-panel path uses RECT_47 for the squad panel.
         * Generic top/action/gold strip guesses are PC chrome and visibly
         * corrupt the Amiga HUD, so discard those three static commands. */
        if (out_plan->command_count < 4 ||
            out_plan->commands[3].kind !=
                DM2_V1_GDAT_HUD_M11_COMMAND_PORTRAIT_PANEL ||
            !dm2_v1_boot_gdat_hud_source_move_arrow_plan(profile, &arrows) ||
            out_plan->command_count + arrows.command_count >
                DM2_V1_GDAT_HUD_M11_COMMAND_MAX) {
            dm2_v1_gdat_hud_m11_command_plan_free(&arrows);
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        for (int i = 0; i < 3; ++i) {
            dm2_v1_asset_free_pixels(out_plan->commands[i].pixels);
            memset(&out_plan->commands[i], 0,
                   sizeof(out_plan->commands[i]));
        }
        memmove(&out_plan->commands[0], &out_plan->commands[3],
            (size_t)(out_plan->command_count - 3) *
                sizeof(out_plan->commands[0]));
        out_plan->command_count -= 3;
        memset(&out_plan->commands[out_plan->command_count], 0,
            (size_t)3 * sizeof(out_plan->commands[0]));
        for (int i = 0; i < arrows.command_count; ++i) {
            out_plan->commands[out_plan->command_count++] = arrows.commands[i];
            arrows.commands[i].pixels = NULL;
        }
        dm2_v1_gdat_hud_m11_command_plan_free(&arrows);
        /* SKWIN/SkWinCore.cpp:14588,14661 draws the picture only for
         * glbChampionInventory, on the Amiga as on the PC. */
        if (party->status_hero_source_bound) {
            int kept = 0;
            for (int i = 0; i < out_plan->command_count; ++i) {
                DM2_V1_GdatHudM11Command *command = &out_plan->commands[i];
                if (command->kind ==
                        DM2_V1_GDAT_HUD_M11_COMMAND_CHAMPION_PORTRAIT &&
                    command->destination_rect_id !=
                        173 + party->status_hero_index) {
                    dm2_v1_asset_free_pixels(command->pixels);
                    memset(command, 0, sizeof(*command));
                    continue;
                }
                if (kept != i) {
                    out_plan->commands[kept] = *command;
                    memset(command, 0, sizeof(*command));
                }
                ++kept;
            }
            out_plan->command_count = kept;
        }
        out_plan->amiga_native_move_arrows = 1;
        out_plan->command_hash =
            dm2_v1_gdat_hud_m11_command_plan_hash(out_plan);
        out_plan->valid = out_plan->command_hash != 0u;
        if (!out_plan->valid) {
            dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
            return 0;
        }
        if (party->status_hero_source_bound) {
            for (slot = 0; slot < party->champion_count; ++slot) {
                DM2_V1_BootExpandedRectReceipt pane_receipt;
                if (!party->champions[slot].occupied) continue;
                if (!dm2_v1_boot_query_expanded_rect_receipt(
                        profile, (uint16_t)(0xa1u + slot), &pane_receipt) ||
                    !pane_receipt.valid || !pane_receipt.raw4_hash ||
                    pane_receipt.rect.x < 0 || pane_receipt.rect.y < 0 ||
                    pane_receipt.rect.w <= 0 || pane_receipt.rect.h <= 0 ||
                    (slot != 0 && pane_receipt.raw4_hash !=
                        amiga_status_pane_hash)) {
                    dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
                    return 0;
                }
                amiga_status_pane_hash = pane_receipt.raw4_hash;
                status_pane_destinations[slot] = (DM2_V1_ViewportRect){
                    pane_receipt.rect.x,
                    pane_receipt.rect.y,
                    pane_receipt.rect.w,
                    pane_receipt.rect.h };
            }
            if (!amiga_status_pane_hash ||
                !dm2_v1_gdat_hud_m11_command_plan_append_amiga_status_panes(
                    &gfx->loader, out_plan, party,
                    status_pane_destinations, amiga_status_pane_hash)) {
                dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
                return 0;
            }
        }
        if (party->amiga_squad_route_valid) {
            if (!party->amiga_invisibility_source_bound ||
                party->amiga_party_direction > 3u) {
                dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
                return 0;
            }
            for (slot = 0; slot < party->champion_count; ++slot) {
                const DM2_V1_HudChampionState *hero =
                    &party->champions[slot];
                DM2_V1_BootExpandedRectReceipt formation;
                DM2_V1_InterfaceRect figure_rect;
                size_t raw_size = 0u;
                const uint8_t *source_image;
                int relative;
                int direction;
                DM2_V1_ViewportRect destination;
                if (!hero->occupied || !hero->current_hp_source_bound ||
                    hero->current_hp == 0) continue;
                if (!hero->amiga_party_position_source_bound ||
                    !hero->amiga_absdir_source_bound ||
                    hero->amiga_party_position > 3u ||
                    hero->amiga_absdir > 3u) continue;
                source_image = dm2_v1_asset_load_typed_sized(
                    &gfx->loader,
                    DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 6,
                    DM2_GDAT_ENTRY_TYPE_IMAGE, slot, &raw_size);
                /* SKProject QUERY_GDAT_SQUAD_ICON leaves this figure absent
                 * when that original GDAT slot has no image. Do not borrow
                 * another hero's sheet or invent an icon. */
                if (!source_image) continue;
                relative = (hero->amiga_party_position + 4 -
                    party->amiga_party_direction) & 3;
                direction = (hero->amiga_absdir + 4 -
                    party->amiga_party_direction) & 3;
                if (raw_size == 0u ||
                    !dm2_v1_boot_query_expanded_rect_receipt(
                        profile, (uint16_t)(0x4fu + relative), &formation) ||
                    !formation.valid || !formation.raw4_hash ||
                    !dm2_v1_boot_query_blit_rect_for_dimensions(
                        profile, (uint16_t)(0x35u + relative), 17, 17,
                        &figure_rect) ||
                    figure_rect.w != 17 || figure_rect.h != 17) {
                    dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
                    return 0;
                }
                destination = (DM2_V1_ViewportRect){
                    figure_rect.x, figure_rect.y,
                    figure_rect.w, figure_rect.h };
                if (!dm2_v1_gdat_hud_m11_command_plan_append_amiga_squad_figure(
                        &gfx->loader, out_plan, slot, relative, direction,
                        party->amiga_invisibility != 0u, &destination,
                        formation.raw4_hash)) {
                    dm2_v1_gdat_hud_m11_command_plan_free(out_plan);
                    return 0;
                }
            }
        }
    }
    return 1;
}

int dm2_v1_boot_gdat_hud_static_m11_command_plan(
    DM2_V1_BootProfile *profile,
    int is_outdoor,
    DM2_V1_GdatHudM11CommandPlan *out_plan)
{
    DM2_V1_BootGraphicsDat *gfx;

    if (out_plan) memset(out_plan, 0, sizeof(*out_plan));
    if (!profile || !profile->graphics_dat || !out_plan) return 0;
    if (dm2_v1_boot_gdat_hud_source_native_platform(profile->platform))
        return dm2_v1_boot_gdat_hud_source_move_arrow_plan(profile, out_plan);
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    return dm2_v1_gdat_hud_m11_command_plan_build(
        &gfx->loader, is_outdoor, out_plan);
}

static uint32_t dm2_v1_boot_hash_u8_span(const uint8_t *bytes, size_t size)
{
    uint32_t hash = 2166136261u;
    size_t i;

    if (!bytes || size == 0u) return 0u;
    for (i = 0u; i < size; ++i) {
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, bytes[i]);
    }
    return hash ? hash : 1u;
}

static int dm2_v1_boot_startup_image_receipt(
    DM2_V1_BootGraphicsDat *gfx,
    int field,
    int *out_width,
    int *out_height,
    DM2_ImageFormat *out_format,
    uint32_t *out_raw_hash,
    uint32_t *out_pixel_hash)
{
    const uint8_t *raw;
    size_t raw_size = 0u;
    uint8_t *pixels;
    int width = 0;
    int height = 0;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;

    if (out_width) *out_width = 0;
    if (out_height) *out_height = 0;
    if (out_format) *out_format = DM2_IMG_FMT_UNKNOWN;
    if (out_raw_hash) *out_raw_hash = 0u;
    if (out_pixel_hash) *out_pixel_hash = 0u;
    if (!gfx || !out_width || !out_height || !out_format ||
        !out_raw_hash || !out_pixel_hash) {
        return 0;
    }
    raw = dm2_v1_asset_load_sized(&gfx->loader, DM2_GDAT_CATEGORY_TITLE,
                                  0, field, &raw_size);
    pixels = dm2_v1_asset_load_image_field(&gfx->loader,
                                           DM2_GDAT_CATEGORY_TITLE,
                                           0, field,
                                           &width, &height, &format);
    if (!raw || raw_size == 0u || !pixels || width != 320 || height != 200 ||
        format == DM2_IMG_FMT_UNKNOWN) {
        dm2_v1_asset_free_pixels(pixels);
        return 0;
    }
    *out_width = width;
    *out_height = height;
    *out_format = format;
    *out_raw_hash = dm2_v1_boot_hash_u8_span(raw, raw_size);
    *out_pixel_hash = dm2_v1_boot_hash_u8_span(
        pixels, (size_t)width * (size_t)height);
    dm2_v1_asset_free_pixels(pixels);
    return *out_raw_hash != 0u && *out_pixel_hash != 0u;
}

int dm2_v1_boot_startup_menu_hud_gdat_receipt(
    DM2_V1_BootProfile *profile,
    DM2_V1_BootStartupMenuHudGdatReceipt *out_receipt)
{
    DM2_V1_BootGraphicsDat *gfx;
    DM2_V1_StartupMenuPointerLayout layout;
    DM2_V1_StartupMenuPointerHitReceipt new_hit;
    DM2_V1_StartupMenuPointerHitReceipt resume_hit;
    DM2_V1_InterfacePalette palette;
    DM2_V1_GdatHudM11CommandPlan hud;
    uint32_t hash = 2166136261u;
    int source_native_hud;
    int expected_hud_command_count;
    int i;

    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !out_receipt || !profile->graphics_dat) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    out_receipt->graphics_dat_ready = 1;

    out_receipt->title_image_ready = dm2_v1_boot_startup_image_receipt(
        gfx, 1, &out_receipt->title_width, &out_receipt->title_height,
        &out_receipt->title_format, &out_receipt->title_raw_hash,
        &out_receipt->title_pixel_hash);
    out_receipt->menu_image_ready = dm2_v1_boot_startup_image_receipt(
        gfx, 4, &out_receipt->menu_width, &out_receipt->menu_height,
        &out_receipt->menu_format, &out_receipt->menu_raw_hash,
        &out_receipt->menu_pixel_hash);

    memset(&layout, 0, sizeof(layout));
    out_receipt->pointer_layout_ready =
        dm2_v1_boot_startup_menu_pointer_layout(profile, &layout) &&
        layout.valid && layout.table_hash != 0u &&
        layout.new_game.w > 0 && layout.new_game.h > 0 &&
        layout.resume_game.w > 0 && layout.resume_game.h > 0;
    out_receipt->pointer_table_hash = layout.table_hash;
    memset(&new_hit, 0, sizeof(new_hit));
    memset(&resume_hit, 0, sizeof(resume_hit));
    if (out_receipt->pointer_layout_ready) {
        out_receipt->new_game_click_ready =
            dm2_v1_boot_startup_menu_pointer_hit_from_layout(
                &layout,
                layout.new_game.x + layout.new_game.w / 2,
                layout.new_game.y + layout.new_game.h / 2,
                &new_hit) &&
            new_hit.target == DM2_V1_STARTUP_POINTER_TARGET_NEW_GAME;
        out_receipt->resume_click_surface_ready =
            dm2_v1_boot_startup_menu_pointer_hit_from_layout(
                &layout,
                layout.resume_game.x + layout.resume_game.w / 2,
                layout.resume_game.y + layout.resume_game.h / 2,
                &resume_hit) &&
            resume_hit.target ==
                DM2_V1_STARTUP_POINTER_TARGET_RESUME_GAME;
    }

    memset(&palette, 0, sizeof(palette));
    out_receipt->interface_palette_ready =
        dm2_v1_boot_interface_palette(profile, &palette) &&
        palette.hash != 0u;
    out_receipt->interface_palette_hash = palette.hash;

    source_native_hud = dm2_v1_boot_gdat_hud_source_native_platform(
        profile->platform);
    expected_hud_command_count = source_native_hud ? 6
        : DM2_V1_GDAT_HUD_M11_STATIC_COMMAND_COUNT;
    memset(&hud, 0, sizeof(hud));
    out_receipt->hud_static_plan_ready =
        dm2_v1_boot_gdat_hud_static_m11_command_plan(profile, 0, &hud) &&
        hud.valid && hud.command_count == expected_hud_command_count &&
        hud.command_hash != 0u;
    if (out_receipt->hud_static_plan_ready && source_native_hud) {
        for (i = 0; i < 6; ++i) {
            const DM2_V1_GdatHudM11Command *command = &hud.commands[i];
            if (command->kind != DM2_V1_GDAT_HUD_M11_COMMAND_MOVE_ARROW ||
                command->destination_rect_id != (uint16_t)(40 + i) ||
                command->gdat_category !=
                    DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
                command->gdat_index != 3 || command->gdat_field != 2 + i * 2 ||
                !command->pixels || command->width != 29 ||
                command->height != 23 || !command->raw_hash ||
                !command->decoded_hash || !command->palette_hash ||
                !command->material_receipt_hash) {
                out_receipt->hud_static_plan_ready = 0;
                break;
            }
        }
    }
    out_receipt->hud_static_command_count = hud.command_count;
    out_receipt->hud_static_plan_hash = hud.command_hash;
    out_receipt->hud_palette_ready = out_receipt->hud_static_plan_ready;
    for (i = 0; i < hud.command_count; ++i) {
        if (hud.commands[i].palette_hash == 0u) {
            out_receipt->hud_palette_ready = 0;
            break;
        }
    }
    dm2_v1_gdat_hud_m11_command_plan_free(&hud);

    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->title_raw_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->title_pixel_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->menu_raw_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->menu_pixel_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->pointer_table_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->interface_palette_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->hud_static_plan_hash);
    out_receipt->receipt_hash = hash ? hash : 1u;
    out_receipt->valid =
        out_receipt->graphics_dat_ready &&
        out_receipt->title_image_ready &&
        out_receipt->menu_image_ready &&
        out_receipt->pointer_layout_ready &&
        out_receipt->new_game_click_ready &&
        out_receipt->resume_click_surface_ready &&
        out_receipt->interface_palette_ready &&
        out_receipt->hud_static_plan_ready &&
        out_receipt->hud_palette_ready &&
        out_receipt->receipt_hash != 0u;
    if (!out_receipt->valid) {
        return 0;
    }
    return 1;
}

int dm2_v1_boot_weather_gdat_receipt(
    DM2_V1_BootProfile *profile,
    int graphicsset_index,
    DM2_V1_WeatherGdatReceipt *out_receipt)
{
    DM2_V1_BootGraphicsDat *gfx;

    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !profile->graphics_dat || !out_receipt ||
        graphicsset_index < 0 || graphicsset_index > 0xff) {
        return 0;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    return dm2_v1_weather_gdat_receipt(
        &gfx->loader, (uint8_t)graphicsset_index, out_receipt);
}

int dm2_v1_boot_weather_gdat_destination_receipt(
    DM2_V1_BootProfile *profile,
    int graphicsset_index,
    DM2_V1_BootWeatherDestinationReceipt *out_receipt)
{
    DM2_V1_BootGraphicsDat *gfx;
    DM2_V1_WeatherGdatReceipt weather;
    const uint8_t *rect_table;
    size_t rect_table_size = 0u;
    unsigned int i;
    uint32_t hash = 2166136261u;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !profile->graphics_dat || graphicsset_index < 0 ||
        graphicsset_index > 0xff ||
        !dm2_v1_boot_weather_gdat_receipt(profile, graphicsset_index,
                                           &weather) ||
        !weather.valid) {
        return 0;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    rect_table = dm2_v1_asset_load_typed_sized(
        &gfx->loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
        DM2_GDAT_ENTRY_TYPE_RAW4, 0, &rect_table_size);
    if (!rect_table || rect_table_size == 0u) return 0;
    for (i = 0u; i < rect_table_size; ++i) {
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, rect_table[i]);
    }
    for (i = 0u; i < 6u; ++i) {
        if (!dm2_v1_weather_gdat_destination_clip(
                rect_table, rect_table_size, &weather.commands[i],
                &out_receipt->clips[i])) {
            memset(out_receipt, 0, sizeof(*out_receipt));
            return 0;
        }
        out_receipt->destination_mask |= (1u << i);
        hash = dm2_v1_boot_packaged_capture_hash_step(
            hash, weather.commands[i].material_hash);
        hash = dm2_v1_boot_packaged_capture_hash_step(
            hash, out_receipt->clips[i].table_hash);
    }
    out_receipt->graphicsset = (uint8_t)graphicsset_index;
    out_receipt->rect_table_hash = out_receipt->clips[0].table_hash;
    out_receipt->receipt_hash = hash;
    out_receipt->valid = out_receipt->rect_table_hash != 0u && hash != 0u;
    return out_receipt->valid;
}

int dm2_v1_boot_weather_renderer_receipt(
    DM2_V1_BootProfile *profile,
    int graphicsset_index,
    const DM2_V1_WeatherRestoredStateReceipt *restored_state,
    const DM2_V1_DistantEnvironmentReceipt *slots,
    unsigned int slot_count,
    const DM2_V1_WeatherDrawContext *context,
    DM2_V1_WeatherRendererReceipt *out_receipt)
{
    DM2_V1_BootGraphicsDat *gfx;
    DM2_V1_WeatherGdatReceipt weather;
    const uint8_t *rect_table;
    size_t rect_table_size = 0u;

    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !profile->graphics_dat || !restored_state || !slots ||
        slot_count == 0u || slot_count > DM2_V1_WEATHER_MAX_SLOTS ||
        !context || !out_receipt ||
        graphicsset_index < 0 || graphicsset_index > 0xff ||
        !dm2_v1_boot_weather_gdat_receipt(profile, graphicsset_index,
                                           &weather) || !weather.valid) {
        return 0;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    rect_table = dm2_v1_asset_load_typed_sized(
        &gfx->loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
        DM2_GDAT_ENTRY_TYPE_RAW4, 0, &rect_table_size);
    if (!rect_table || rect_table_size == 0u) return 0;
    return dm2_v1_weather_gdat_renderer_receipt(
        restored_state, &weather, slots, slot_count, context,
        rect_table, rect_table_size, out_receipt);
}

int dm2_v1_boot_dialogue_gdat_receipt(
    DM2_V1_BootProfile *profile,
    int graphicsset_index,
    uint8_t shell_field,
    DM2_V1_DialogueGdatReceipt *out_receipt)
{
    DM2_V1_BootGraphicsDat *gfx;

    if (out_receipt) memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !profile->graphics_dat || !out_receipt ||
        graphicsset_index < 0 || graphicsset_index > 0xff) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    return dm2_v1_dialogue_gdat_receipt(&gfx->loader,
                                         (uint8_t)graphicsset_index,
                                         shell_field, out_receipt);
}

static int dm2_v1_boot_runtime_wall_gfx_image_offsets_receipt(
    DM2_V1_BootProfile *profile,
    uint32_t *out_hash,
    uint32_t *out_query_count,
    uint32_t *out_nonzero_count,
    uint32_t *out_present_mask)
{
    static const int k_fields[] = { 0xf0, 0xf1, 0xf2, 0xfd };
    uint32_t hash = 0x32494f46u;
    uint32_t count = 0u;
    uint32_t nonzero = 0u;
    uint32_t mask = 0u;
    DM2_V1_BootGraphicsDat *gfx;

    if (out_hash) *out_hash = 0u;
    if (out_query_count) *out_query_count = 0u;
    if (out_nonzero_count) *out_nonzero_count = 0u;
    if (out_present_mask) *out_present_mask = 0u;
    if (!profile || !profile->graphics_dat || !out_hash ||
        !out_query_count || !out_nonzero_count || !out_present_mask) {
        return 0;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;

    /* skproject/SKWIN QUERY_GDAT_PICT_OFFSET and wall/shop drawing paths
     * consume WALL_GFX dtImageOffset fields 0xF0/0xF1/0xF2/0xFD as render
     * placement data, stored in ENT1 data_index. */
    for (int index = 0; index < 256; ++index) {
        for (uint32_t i = 0u; i < (uint32_t)(sizeof(k_fields) / sizeof(k_fields[0]));
             ++i) {
            uint16_t value = 0u;
            if (!dm2_v1_asset_load_image_offset(&gfx->loader,
                                                DM2_GDAT_CATEGORY_WALL_GFX,
                                                index,
                                                k_fields[i],
                                                &value)) {
                continue;
            }
            mask |= 1u << i;
            ++count;
            if (value != 0u) ++nonzero;
            hash = dm2_v1_boot_packaged_capture_hash_step(hash,
                                                          (uint32_t)index);
            hash = dm2_v1_boot_packaged_capture_hash_step(hash,
                                                          (uint32_t)k_fields[i]);
            hash = dm2_v1_boot_packaged_capture_hash_step(hash,
                                                          (uint32_t)value);
        }
    }

    hash = dm2_v1_boot_packaged_capture_hash_step(hash, mask);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, count);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, nonzero);
    *out_hash = hash;
    *out_query_count = count;
    *out_nonzero_count = nonzero;
    *out_present_mask = mask;
    return count > 0u &&
           nonzero > 0u &&
           mask != 0u &&
           hash != 0u;
}

static int dm2_v1_boot_startup_menu_raw_screen_receipt(
    DM2_V1_BootProfile *profile,
    uint32_t *out_hash,
    uint32_t *out_byte_count)
{
    DM2_V1_BootGraphicsDat *gfx;
    const uint8_t *raw;
    size_t raw_size = 0;
    uint32_t hash = 0x324d5253u;

    if (out_hash) *out_hash = 0u;
    if (out_byte_count) *out_byte_count = 0u;
    if (!profile || !profile->graphics_dat || !out_hash ||
        !out_byte_count) {
        return 0;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    raw = dm2_v1_asset_load_typed_sized(&gfx->loader,
                                        DM2_GDAT_CATEGORY_TITLE,
                                        0,
                                        DM2_GDAT_ENTRY_TYPE_RAW7,
                                        4,
                                        &raw_size);
    if (!raw || raw_size != 320u * 200u || raw_size > UINT32_MAX) {
        return 0;
    }

    /* skproject/SKWIN/SkWinCore.cpp SHOW_MENU_SCREEN first checks TITLE
     * category index 0 dt07/4 for a 64000-byte raw menu screen. Only if that
     * entry is absent does it fall back to TITLE image field 4. */
    for (size_t i = 0; i < raw_size; ++i) {
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, raw[i]);
    }
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, (uint32_t)raw_size);
    *out_hash = hash;
    *out_byte_count = (uint32_t)raw_size;
    return *out_hash != 0u && *out_byte_count == 320u * 200u;
}

static int dm2_v1_boot_runtime_interface_rect14_receipt(
    DM2_V1_BootProfile *profile,
    uint32_t *out_hash,
    uint32_t *out_byte_count,
    uint32_t *out_row_count,
    uint32_t *out_stride,
    uint32_t *out_nonzero_5x5_count,
    uint32_t *out_image_field_count,
    uint32_t *out_stretch_field_count,
    uint32_t *out_flag_field_count)
{
    DM2_V1_BootGraphicsDat *gfx;
    const uint8_t *raw;
    size_t raw_size = 0;
    uint32_t hash = 0x32495231u;
    uint32_t rows;
    uint32_t nonzero_5x5 = 0u;
    uint32_t image_fields = 0u;
    uint32_t stretch_fields = 0u;
    uint32_t flag_fields = 0u;

    if (out_hash) *out_hash = 0u;
    if (out_byte_count) *out_byte_count = 0u;
    if (out_row_count) *out_row_count = 0u;
    if (out_stride) *out_stride = 0u;
    if (out_nonzero_5x5_count) *out_nonzero_5x5_count = 0u;
    if (out_image_field_count) *out_image_field_count = 0u;
    if (out_stretch_field_count) *out_stretch_field_count = 0u;
    if (out_flag_field_count) *out_flag_field_count = 0u;
    if (!profile || !profile->graphics_dat || !out_hash ||
        !out_byte_count || !out_row_count || !out_stride ||
        !out_nonzero_5x5_count || !out_image_field_count ||
        !out_stretch_field_count || !out_flag_field_count) {
        return 0;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    raw = dm2_v1_asset_load_typed_sized(
        &gfx->loader,
        DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
        0,
        DM2_GDAT_ENTRY_TYPE_RAW7,
        DM2_GDAT_INTERFACE_RAW_RECT14_TABLE,
        &raw_size);
    if (!raw || raw_size == 0 || raw_size > UINT32_MAX ||
        (raw_size % 14u) != 0u) {
        return 0;
    }

    rows = (uint32_t)(raw_size / 14u);
    /* skproject/SKWIN/SkWinCore.cpp LOAD_GDAT_INTERFACE_00_0A loads
     * INTERFACE_GENERAL dt07/0x0A as U8 (*)[14] into _4976_5a98. Later
     * creature placement code reads [0] as the 5x5 slot, [2..5] as
     * direction image fields, [6..9] as stretch sizes via
     * CALC_STRETCHED_SIZE, and [10..13] as per-direction flags. */
    for (uint32_t row = 0; row < rows; ++row) {
        const uint8_t *r = raw + (size_t)row * 14u;
        if (r[0] != 0u) ++nonzero_5x5;
        for (int i = 2; i <= 5; ++i) {
            if (r[i] != 0xffu) ++image_fields;
        }
        for (int i = 6; i <= 9; ++i) {
            if (r[i] != 0u) ++stretch_fields;
        }
        for (int i = 10; i <= 13; ++i) {
            if (r[i] != 0u) ++flag_fields;
        }
        for (int i = 0; i < 14; ++i) {
            hash = dm2_v1_boot_packaged_capture_hash_step(hash, r[i]);
        }
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, row);
    }
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, rows);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, 14u);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, stretch_fields);

    *out_hash = hash;
    *out_byte_count = (uint32_t)raw_size;
    *out_row_count = rows;
    *out_stride = 14u;
    *out_nonzero_5x5_count = nonzero_5x5;
    *out_image_field_count = image_fields;
    *out_stretch_field_count = stretch_fields;
    *out_flag_field_count = flag_fields;
    return rows > 0u && image_fields > 0u;
}

static int dm2_v1_boot_runtime_interface_rect14_placement_receipt(
    DM2_V1_BootProfile *profile,
    uint32_t *out_hash,
    uint32_t *out_placement_count,
    uint32_t *out_rotated_cell_mask,
    uint32_t *out_max_stretched_size)
{
    static const int k_distance_stretch64[4] = { 64, 52, 40, 32 };
    DM2_V1_BootGraphicsDat *gfx;
    const uint8_t *raw;
    size_t raw_size = 0;
    uint32_t hash = 0x32523150u;
    uint32_t placement_count = 0u;
    uint32_t rotated_mask = 0u;
    uint32_t max_stretched = 0u;
    uint32_t rows;

    if (out_hash) *out_hash = 0u;
    if (out_placement_count) *out_placement_count = 0u;
    if (out_rotated_cell_mask) *out_rotated_cell_mask = 0u;
    if (out_max_stretched_size) *out_max_stretched_size = 0u;
    if (!profile || !profile->graphics_dat || !out_hash ||
        !out_placement_count || !out_rotated_cell_mask ||
        !out_max_stretched_size) {
        return 0;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    raw = dm2_v1_asset_load_typed_sized(
        &gfx->loader,
        DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
        0,
        DM2_GDAT_ENTRY_TYPE_RAW7,
        DM2_GDAT_INTERFACE_RAW_RECT14_TABLE,
        &raw_size);
    if (!raw || raw_size == 0 || raw_size > UINT32_MAX ||
        (raw_size % 14u) != 0u) {
        return 0;
    }

    rows = (uint32_t)(raw_size / 14u);
    for (uint32_t row = 0; row < rows; ++row) {
        const uint8_t *r = raw + (size_t)row * 14u;
        if (r[0] > 24u) {
            continue;
        }
        for (int cell = 0; cell < 4; ++cell) {
            DM2_V1_InterfaceRect14Placement placement;
            if (!dm2_v1_viewport_interface_rect14_placement(
                    r,
                    cell,
                    k_distance_stretch64[cell],
                    &placement)) {
                continue;
            }
            ++placement_count;
            hash = dm2_v1_boot_packaged_capture_hash_step(hash, row);
            hash = dm2_v1_boot_packaged_capture_hash_step(hash,
                                                          (uint32_t)cell);
            hash = dm2_v1_boot_packaged_capture_hash_step(
                hash, (uint32_t)(uint8_t)placement.lateral_offset);
            for (int dir = 0; dir < 4; ++dir) {
                uint32_t bit = (uint32_t)
                    (dm2_v1_viewport_rotate_5x5_pos(r[0], dir) & 31);
                rotated_mask |= 1u << bit;
                if (placement.stretched_size[dir] > max_stretched) {
                    max_stretched = placement.stretched_size[dir];
                }
                hash = dm2_v1_boot_packaged_capture_hash_step(
                    hash, placement.blit_rect_id[dir]);
                hash = dm2_v1_boot_packaged_capture_hash_step(
                    hash, placement.image_field[dir]);
                hash = dm2_v1_boot_packaged_capture_hash_step(
                    hash, placement.stretched_size[dir]);
                hash = dm2_v1_boot_packaged_capture_hash_step(
                    hash, placement.flags[dir]);
            }
        }
    }
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, placement_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, rotated_mask);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, max_stretched);

    *out_hash = hash;
    *out_placement_count = placement_count;
    *out_rotated_cell_mask = rotated_mask;
    *out_max_stretched_size = max_stretched;
    return placement_count >= 4u && rotated_mask != 0u && hash != 0u;
}

static int dm2_v1_boot_runtime_interface_action_table_receipt(
    DM2_V1_BootProfile *profile,
    uint32_t *out_hash,
    uint32_t *out_byte_count,
    uint32_t *out_group_count,
    uint32_t *out_entry_count,
    uint32_t *out_tail_byte_count)
{
    DM2_V1_BootGraphicsDat *gfx;
    const uint8_t *raw;
    size_t raw_size = 0;
    uint32_t hash = 0x32494132u;
    uint32_t group_count;
    uint32_t entry_count = 0u;
    size_t min_payload;

    if (out_hash) *out_hash = 0u;
    if (out_byte_count) *out_byte_count = 0u;
    if (out_group_count) *out_group_count = 0u;
    if (out_entry_count) *out_entry_count = 0u;
    if (out_tail_byte_count) *out_tail_byte_count = 0u;
    if (!profile || !profile->graphics_dat || !out_hash ||
        !out_byte_count || !out_group_count || !out_entry_count ||
        !out_tail_byte_count) {
        return 0;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    raw = dm2_v1_asset_load_typed_sized(
        &gfx->loader,
        DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
        0,
        DM2_GDAT_ENTRY_TYPE_RAW7,
        DM2_GDAT_INTERFACE_RAW_ACTION_TABLE,
        &raw_size);
    if (!raw || raw_size < 2 || raw_size > UINT32_MAX) {
        return 0;
    }

    /* skproject/SKWIN/SkWinCore.cpp LOAD_GDAT_INTERFACE_00_02 reads the
     * first byte as group count, copies one length byte per group into
     * _4976_4bde[].b0, then binds two variable-length blocks (pv1/pv5)
     * before the trailing _4976_4be2 command table. */
    group_count = raw[0];
    if (group_count == 0u || raw_size < 1u + (size_t)group_count) {
        return 0;
    }
    for (uint32_t i = 0; i < group_count; ++i) {
        entry_count += raw[1u + i];
    }
    min_payload = 1u + (size_t)group_count + ((size_t)entry_count * 2u);
    if (raw_size < min_payload) {
        return 0;
    }
    for (size_t i = 0; i < raw_size; ++i) {
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, raw[i]);
    }
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, group_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, entry_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash,
        (uint32_t)(raw_size - min_payload));

    *out_hash = hash;
    *out_byte_count = (uint32_t)raw_size;
    *out_group_count = group_count;
    *out_entry_count = entry_count;
    *out_tail_byte_count = (uint32_t)(raw_size - min_payload);
    return entry_count > 0u;
}

static int dm2_v1_boot_runtime_interface_font_table_receipt(
    DM2_V1_BootProfile *profile,
    uint32_t *out_hash,
    uint32_t *out_byte_count,
    uint32_t *out_row_count,
    uint32_t *out_char_count,
    uint32_t *out_nonzero_byte_count,
    uint32_t *out_printable_char_count)
{
    DM2_V1_BootGraphicsDat *gfx;
    const uint8_t *raw;
    size_t raw_size = 0;
    uint32_t hash = 0x32494654u;
    uint32_t nonzero = 0u;
    uint32_t printable = 0u;

    if (out_hash) *out_hash = 0u;
    if (out_byte_count) *out_byte_count = 0u;
    if (out_row_count) *out_row_count = 0u;
    if (out_char_count) *out_char_count = 0u;
    if (out_nonzero_byte_count) *out_nonzero_byte_count = 0u;
    if (out_printable_char_count) *out_printable_char_count = 0u;
    if (!profile || !profile->graphics_dat || !out_hash ||
        !out_byte_count || !out_row_count || !out_char_count ||
        !out_nonzero_byte_count || !out_printable_char_count) {
        return 0;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    raw = dm2_v1_asset_load_typed_sized(
        &gfx->loader,
        DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
        0,
        DM2_GDAT_ENTRY_TYPE_RAW7,
        DM2_GDAT_INTERFACE_RAW_LAYOUT_TABLE,
        &raw_size);
    if (!raw || raw_size != 0x300u) {
        return 0;
    }

    /* skproject/SKWIN/SkWinCore.cpp _3929_0e16 loads
     * INTERFACE_GENERAL dt07/0x00 into _4976_5c0e with 0x300 bytes.
     * QUERY_FONT indexes it as (row << 7) + character for six font rows. */
    for (size_t i = 0; i < raw_size; ++i) {
        if (raw[i] != 0u) ++nonzero;
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, raw[i]);
    }
    for (uint32_t ch = 0x20u; ch <= 0x7eu; ++ch) {
        int has_pixel = 0;
        for (uint32_t row = 0u; row < 6u; ++row) {
            if (raw[(row << 7) + ch] != 0u) {
                has_pixel = 1;
                break;
            }
        }
        if (has_pixel) ++printable;
    }
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, 6u);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, 128u);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, printable);

    *out_hash = hash;
    *out_byte_count = (uint32_t)raw_size;
    *out_row_count = 6u;
    *out_char_count = 128u;
    *out_nonzero_byte_count = nonzero;
    *out_printable_char_count = printable;
    return nonzero > 0u && printable > 0u;
}

static int dm2_v1_boot_runtime_interface_palette_receipt(
    DM2_V1_BootProfile *profile,
    uint32_t *out_hash,
    uint32_t *out_irgb_byte_count,
    uint32_t *out_pal16_byte_count,
    uint32_t *out_irgb_color_count,
    uint32_t *out_pal16_color_count)
{
    DM2_V1_BootGraphicsDat *gfx;
    DM2_V1_InterfacePalette palette;

    if (out_hash) *out_hash = 0u;
    if (out_irgb_byte_count) *out_irgb_byte_count = 0u;
    if (out_pal16_byte_count) *out_pal16_byte_count = 0u;
    if (out_irgb_color_count) *out_irgb_color_count = 0u;
    if (out_pal16_color_count) *out_pal16_color_count = 0u;
    if (!profile || !profile->graphics_dat || !out_hash ||
        !out_irgb_byte_count || !out_pal16_byte_count ||
        !out_irgb_color_count || !out_pal16_color_count) {
        return 0;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    if (!dm2_v1_asset_load_interface_palette(
            &gfx->loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
            DM2_GDAT_INTERFACE_PALETTE_FIELD, &palette)) {
        return 0;
    }
    *out_hash = palette.hash;
    *out_irgb_byte_count = 256u * 4u;
    *out_pal16_byte_count = 16u;
    *out_irgb_color_count = 256u;
    *out_pal16_color_count = 16u;
    return *out_hash != 0u &&
           *out_irgb_color_count > 0u &&
           *out_pal16_color_count > 0u;
}

int dm2_v1_boot_interface_palette(DM2_V1_BootProfile *profile,
                                  DM2_V1_InterfacePalette *out_palette)
{
    DM2_V1_BootGraphicsDat *gfx;
    if (!out_palette) return 0;
    memset(out_palette, 0, sizeof(*out_palette));
    if (!profile || !profile->graphics_dat) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    return dm2_v1_asset_load_interface_palette(
        &gfx->loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
        DM2_GDAT_INTERFACE_PALETTE_FIELD, out_palette);
}

static int dm2_v1_boot_parse_interface_action_table(
    const uint8_t *raw,
    size_t raw_size,
    DM2_V1_InterfaceActionTable *out_table)
{
    uint32_t hash = 0x49374154u; /* I7AT */
    size_t cursor;
    uint32_t group_count;
    uint32_t entry_count = 0u;
    uint32_t i;

    if (!out_table) return 0;
    memset(out_table, 0, sizeof(*out_table));
    if (!raw || raw_size == 0u || raw_size > UINT32_MAX) return 0;

    /* skproject/SKWIN/SkWinCore.cpp LOAD_GDAT_INTERFACE_00_02 reads
     * INTERFACE_GENERAL/0/dt07/2 as:
     *   group_count, length[group_count], primary[block], secondary[block], tail */
    group_count = raw[0];
    if (group_count == 0u ||
        group_count > DM2_V1_INTERFACE_ACTION_GROUP_MAX ||
        raw_size < 1u + group_count) {
        return 0;
    }

    cursor = 1u + (size_t)group_count;
    for (i = 0u; i < group_count; ++i) {
        uint8_t length = raw[1u + i];
        if (length == 0u) {
            memset(out_table, 0, sizeof(*out_table));
            return 0;
        }
        out_table->groups[i].length = length;
        entry_count += length;
    }

    if (entry_count == 0u ||
        raw_size < cursor + ((size_t)entry_count * 2u)) {
        memset(out_table, 0, sizeof(*out_table));
        return 0;
    }

    for (i = 0u; i < group_count; ++i) {
        out_table->groups[i].primary_offset = (uint32_t)cursor;
        cursor += out_table->groups[i].length;
    }
    for (i = 0u; i < group_count; ++i) {
        out_table->groups[i].secondary_offset = (uint32_t)cursor;
        cursor += out_table->groups[i].length;
    }

    for (i = 0u; i < raw_size; ++i) {
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, raw[i]);
    }

    out_table->valid = 1;
    out_table->raw = raw;
    out_table->raw_size = (uint32_t)raw_size;
    out_table->hash = hash;
    out_table->group_count = group_count;
    out_table->entry_count = entry_count;
    out_table->tail_offset = (uint32_t)cursor;
    out_table->tail_size = (uint32_t)(raw_size - cursor);
    return 1;
}

int dm2_v1_boot_interface_action_table(
    DM2_V1_BootProfile *profile,
    DM2_V1_InterfaceActionTable *out_table)
{
    DM2_V1_BootGraphicsDat *gfx;
    const uint8_t *raw;
    size_t raw_size = 0u;

    if (!out_table) return 0;
    memset(out_table, 0, sizeof(*out_table));
    if (!profile || !profile->graphics_dat) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    raw = dm2_v1_asset_load_typed_sized(
        &gfx->loader,
        DM2_GDAT_CATEGORY_INTERFACE_GENERAL,
        0,
        DM2_GDAT_ENTRY_TYPE_RAW7,
        DM2_GDAT_INTERFACE_RAW_ACTION_TABLE,
        &raw_size);
    /* skproject/SKWIN/SkWinCore.cpp LOAD_GDAT_INTERFACE_00_02 binds the
     * two group spans and command tail directly from this original dt07/2
     * payload. Firestaff retains those offsets without inventing actions. */
    return dm2_v1_boot_parse_interface_action_table(raw, raw_size, out_table);
}

int dm2_v1_boot_extended_spell_gdat_receipt(DM2_V1_BootProfile *profile, DM2_V1_ExtendedSpellGdatReceipt *out)
{
    DM2_V1_BootGraphicsDat *gfx;
    int i;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!profile || !profile->graphics_dat) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    out->word_hash = 0x53504c57u;
    for (i = 0; i < 254; ++i) {
        uint16_t w;
        int f;
        if (!dm2_v1_asset_load_word_value(&gfx->loader, DM2_GDAT_CATEGORY_SPELL_DEF, i, 1, &w) || w == 0u) continue;
        ++out->defined_count;
        for (f = 1; f <= 7; ++f) {
            if (!dm2_v1_asset_load_word_value(&gfx->loader, DM2_GDAT_CATEGORY_SPELL_DEF, i, f, &w)) return 0;
            out->word_hash = dm2_v1_boot_packaged_capture_hash_step(out->word_hash, (uint8_t)w);
            out->word_hash = dm2_v1_boot_packaged_capture_hash_step(out->word_hash, (uint8_t)(w >> 8));
        }
    }
    out->valid = 1;
    return 1;
}

int dm2_v1_interface_action_table_remap_palette(
    const DM2_V1_InterfaceActionTable *table,
    uint8_t *palette,
    uint32_t palette_count,
    uint8_t darkness_0_to_64,
    int colorkey1,
    int colorkey2)
{
    uint32_t attenuation;

    if (!table || !table->valid || !table->raw || !palette ||
        palette_count == 0u || palette_count > 256u ||
        table->tail_size < 512u ||
        table->tail_offset > table->raw_size - 512u) {
        return 0;
    }
    attenuation = darkness_0_to_64 > 64u ? 0u :
        64u - (uint32_t)darkness_0_to_64;
    for (uint32_t i = 0; i < palette_count; ++i) {
        uint8_t color;
        uint32_t pair_offset;
        uint8_t group_index;
        uint8_t threshold_index;
        const DM2_V1_InterfaceActionGroup *group;
        uint32_t target;
        uint32_t selected = 0u;

        if ((int)i == colorkey1 || (int)i == colorkey2) continue;
        color = palette[i];
        pair_offset = table->tail_offset + (uint32_t)color * 2u;
        group_index = table->raw[pair_offset];
        threshold_index = table->raw[pair_offset + 1u];
        if (group_index >= table->group_count) return 0;
        group = &table->groups[group_index];
        if (group->length == 0u || threshold_index >= group->length ||
            group->primary_offset > table->raw_size - group->length ||
            group->secondary_offset > table->raw_size - group->length) {
            return 0;
        }
        /* skproject _0b36_037e (0B36:03E6-04EB): scale the selected pv1
         * threshold, then choose the closest source pv1 entry. */
        target = ((uint32_t)table->raw[group->primary_offset + threshold_index] *
                  attenuation) >> 6;
        for (; selected + 1u < group->length; ++selected) {
            uint32_t left = table->raw[group->primary_offset + selected];
            uint32_t right = table->raw[group->primary_offset + selected + 1u];
            if (left <= target && right >= target) {
                if (target - left > right - target) ++selected;
                break;
            }
        }
        palette[i] = table->raw[group->secondary_offset + selected];
    }
    return 1;
}

int dm2_v1_boot_interface_font_table(
    DM2_V1_BootProfile *profile,
    const uint8_t **out_rows,
    uint32_t *out_hash)
{
    DM2_V1_BootGraphicsDat *gfx;
    const uint8_t *rows;
    size_t byte_count = 0u;
    uint32_t hash = 2166136261u;

    if (out_rows) *out_rows = NULL;
    if (out_hash) *out_hash = 0u;
    if (!profile || !profile->graphics_dat || !out_rows || !out_hash) {
        return 0;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    rows = dm2_v1_asset_load_typed_sized(
        &gfx->loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
        DM2_GDAT_ENTRY_TYPE_RAW7, DM2_GDAT_INTERFACE_RAW_LAYOUT_TABLE,
        &byte_count);
    if (!rows || byte_count != 0x300u) {
        return 0;
    }
    /* skproject/SKWIN/SkWinCore.cpp QUERY_FONT indexes exactly six rows of
     * 128 bytes: `(row << 7) + character`.  Keep the source payload whole;
     * no Firestaff font or inferred glyph shape is substituted. */
    for (size_t i = 0; i < byte_count; ++i) {
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, rows[i]);
    }
    *out_rows = rows;
    *out_hash = hash;
    return hash != 0u;
}

static int dm2_v1_boot_g1_wall_gfx_scalar_read(
    void *userdata,
    int entry_type,
    int category,
    int index,
    int field,
    uint16_t *out_value)
{
    const DM2_V1_BootGraphicsDat *gfx =
        (const DM2_V1_BootGraphicsDat *)userdata;

    if (!gfx || !out_value) return 0;
    if (entry_type == DM2_GDAT_ENTRY_TYPE_WORD_VALUE) {
        return dm2_v1_asset_load_word_value(&gfx->loader, category, index,
                                            field, out_value);
    }
    if (entry_type == DM2_GDAT_ENTRY_TYPE_IMAGE_OFFSET) {
        return dm2_v1_asset_load_image_offset(&gfx->loader, category, index,
                                               field, out_value);
    }
    return 0;
}

static int dm2_v1_boot_g1_raw_read(
    void *userdata,
    int entry_type,
    int category,
    int index,
    int field,
    const uint8_t **out_data,
    uint32_t *out_byte_count)
{
    const DM2_V1_BootGraphicsDat *gfx =
        (const DM2_V1_BootGraphicsDat *)userdata;
    size_t byte_count = 0u;
    const uint8_t *data;

    if (out_data) *out_data = NULL;
    if (out_byte_count) *out_byte_count = 0u;
    if (!gfx || !out_data || !out_byte_count) return 0;
    data = dm2_v1_asset_load_typed_sized(&gfx->loader, category, index,
                                          entry_type, field, &byte_count);
    if (!data || byte_count == 0u || byte_count > UINT32_MAX) return 0;
    *out_data = data;
    *out_byte_count = (uint32_t)byte_count;
    return 1;
}

static int dm2_v1_boot_g1_text_read(
    void *userdata,
    int category,
    int index,
    int field,
    const uint8_t **out_data,
    uint32_t *out_byte_count)
{
    const DM2_V1_BootGraphicsDat *gfx =
        (const DM2_V1_BootGraphicsDat *)userdata;
    size_t byte_count = 0u;
    const uint8_t *data;

    if (out_data) *out_data = NULL;
    if (out_byte_count) *out_byte_count = 0u;
    if (!gfx || !out_data || !out_byte_count) return 0;
    data = dm2_v1_asset_load_text_sized(&gfx->loader, category, index, field,
                                        &byte_count);
    if (!data || byte_count == 0u || byte_count > UINT32_MAX) return 0;
    *out_data = data;
    *out_byte_count = (uint32_t)byte_count;
    return 1;
}

static int dm2_v1_boot_g1_image_metadata_read(
    void *userdata,
    int category,
    int index,
    int field,
    int *out_width,
    int *out_height,
    int *out_format)
{
    const DM2_V1_BootGraphicsDat *gfx =
        (const DM2_V1_BootGraphicsDat *)userdata;
    DM2_ImageFormat format = DM2_IMG_FMT_UNKNOWN;
    uint8_t *pixels;
    int width = 0;
    int height = 0;

    if (out_width) *out_width = 0;
    if (out_height) *out_height = 0;
    if (out_format) *out_format = DM2_IMG_FMT_UNKNOWN;
    if (!gfx || !out_width || !out_height || !out_format) return 0;
    pixels = dm2_v1_asset_load_image_field(&gfx->loader, category, index,
                                            field, &width, &height, &format);
    if (!pixels || width <= 0 || height <= 0 ||
        (format != DM2_IMG_FMT_IMG3 && format != DM2_IMG_FMT_U4 &&
         format != DM2_IMG_FMT_U8 && format != DM2_IMG_FMT_IMG9)) {
        dm2_v1_asset_free_pixels(pixels);
        return 0;
    }
    dm2_v1_asset_free_pixels(pixels);
    *out_width = width;
    *out_height = height;
    *out_format = format;
    return 1;
}

static int dm2_v1_boot_g1_image_local_palette_read(
    void *userdata,
    int category,
    int index,
    int field,
    uint8_t out_palette16[16],
    uint32_t *out_hash)
{
    const DM2_V1_BootGraphicsDat *gfx =
        (const DM2_V1_BootGraphicsDat *)userdata;

    if (out_hash) *out_hash = 0u;
    if (out_palette16) memset(out_palette16, 0, 16u);
    if (!gfx || !out_palette16 || !out_hash) return 0;
    return dm2_v1_asset_load_image_local_palette(
        &gfx->loader, category, index, field, out_palette16, out_hash);
}

int dm2_v1_boot_g1_text_wall_gfx_materials(
    DM2_V1_BootProfile *profile,
    const DM2_V1_G1Map5TextRuntimeReceipt *texts,
    DM2_V1_G1TextWallGfxRuntimeReceipt *out)
{
    DM2_V1_BootGraphicsDat *gfx;
    int i;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!profile || !profile->graphics_dat) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    if (!dm2_v1_dungeon_materialize_g1_text_wall_gfx_image_material_runtime(
        texts, dm2_v1_boot_g1_wall_gfx_scalar_read,
        dm2_v1_boot_g1_image_metadata_read,
        dm2_v1_boot_g1_image_local_palette_read, gfx, out)) return 0;
    for (i = 0; i < out->material_count; ++i) {
        DM2_V1_GdatGfxRawMaterialReceipt raw;
        DM2_V1_G1TextWallGfxMaterial *material = &out->materials[i];

        if (!material->front_image_ready || !material->local_palette_hash ||
            !dm2_v1_gdat_image_raw_material_receipt(
                &gfx->loader, DM2_GDAT_CATEGORY_WALL_GFX,
                material->wall_gfx_index, 1, &raw) || !raw.accepted ||
            raw.source_hash == 0u || raw.receipt_hash == 0u) {
            memset(out, 0, sizeof(*out));
            return 0;
        }
        material->raw_material_index = raw.raw_index;
        material->raw_material_bytes = raw.source_bytes;
        material->raw_material_byte_count = raw.source_byte_count;
        material->raw_material_hash = raw.source_hash;
        material->raw_material_receipt_hash = raw.receipt_hash;
    }
    return 1;
}

int dm2_v1_boot_g1_gdat_text_materials(
    DM2_V1_BootProfile *profile,
    const DM2_V1_G1Map5TextRuntimeReceipt *texts,
    DM2_V1_G1GdatTextMessageRuntimeReceipt *out)
{
    DM2_V1_BootGraphicsDat *gfx;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!profile || !profile->graphics_dat) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    return dm2_v1_dungeon_materialize_g1_map5_gdat_text_messages(
        texts, dm2_v1_boot_g1_text_read, gfx, out);
}

int dm2_v1_boot_g1_actuator_wall_gfx_materials(
    DM2_V1_BootProfile *profile,
    int map,
    DM2_V1_G1ActuatorWallGfxRuntimeReceipt *out)
{
    DM2_V1_BootGraphicsDat *gfx;
    int i;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!profile || !profile->graphics_dat || !profile->dungeon_data) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    if (!dm2_v1_dungeon_materialize_g1_actuator_wall_gfx_image_material_runtime(
        (const DM2_V1_DungeonData *)profile->dungeon_data, map,
        dm2_v1_boot_g1_wall_gfx_scalar_read,
        dm2_v1_boot_g1_image_metadata_read,
        dm2_v1_boot_g1_image_local_palette_read, gfx, out)) return 0;
    for (i = 0; i < out->material_count; ++i) {
        DM2_V1_GdatGfxRawMaterialReceipt raw;
        DM2_V1_G1ActuatorWallGfxMaterial *material = &out->materials[i];

        if (!material->front_image_ready || !material->local_palette_hash ||
            !dm2_v1_gdat_image_raw_material_receipt(
                &gfx->loader, DM2_GDAT_CATEGORY_WALL_GFX,
                material->wall_gfx_index, 1, &raw) || !raw.accepted ||
            raw.source_hash == 0u || raw.receipt_hash == 0u) {
            memset(out, 0, sizeof(*out));
            return 0;
        }
        material->raw_material_index = raw.raw_index;
        material->raw_material_bytes = raw.source_bytes;
        material->raw_material_byte_count = raw.source_byte_count;
        material->raw_material_hash = raw.source_hash;
        material->raw_material_receipt_hash = raw.receipt_hash;
    }
    return 1;
}

static int dm2_v1_boot_bind_g1_creature_animation_0958(
    DM2_V1_BootProfile *profile,
    DM2_V1_G1CreatureMapChipRuntimeReceipt *receipt)
{
    const DM2_V1_DungeonData *dungeon;

    if (!profile || !profile->dungeon_data || !receipt || !receipt->valid) {
        return 0;
    }
    dungeon = (const DM2_V1_DungeonData *)profile->dungeon_data;
    for (int i = 0; i < receipt->material_count; ++i) {
        DM2_V1_G1CreatureMapChipMaterial *material = &receipt->materials[i];
        const DM2_AIDefinition *ai;
        const uint8_t *record;
        DM2_V1_CreatureAnimation0958Receipt animation;
        int record_size = 0;
        int record_type = 0;
        int record_index = 0;
        int result;

        record = dm2_v1_dungeon_get_thing_record(
            dungeon, material->object_id, &record_type, &record_index,
            &record_size);
        (void)record_type;
        (void)record_index;
        ai = dm2_v1_creature_ai_spec(material->creature_type);
        if (!record || record_size <= 0 || !ai) {
            /* The DB4/F9 map chip remains a valid source-owned static
             * material even when this edition has no admitted AI row for the
             * creature.  Preserve the explicit animation/CCM block on this
             * material; do not discard unrelated DB4 roots from the map. */
            material->animation_0958_blocked_caii = 1u;
            continue;
        }
        memset(&animation, 0, sizeof(animation));
        result = dm2_v1_creature_animation_gdat_query_0958_record(
            &((DM2_V1_BootGraphicsDat *)profile->graphics_dat)->loader,
            (uint8_t *)record, (size_t)record_size, ai, NULL, 0u, 0u,
            &animation);
        material->animation_0958_valid =
            (uint8_t)(result && animation.valid);
        material->animation_0958_frame_bit14 = animation.frame_bit14;
        material->animation_0958_blocked_caii =
            (uint8_t)(animation.blocked_caii_owner != 0);
        material->animation_0958_query_index = animation.query_index;
        material->animation_0958_blended_value = animation.blended_value;
        /* Static AIDefinition rows own their cursor at DB4+8 and must prove
         * the 0xfc read. Dynamic rows remain valid F9 material, but their
         * missing CAII owner is retained as an explicit block. */
        if ((ai->w0AIFlags & DM2_AIFLAG_STATIC) != 0u &&
            (!result || !animation.valid || !animation.cursor_static_owner)) {
            material->animation_0958_blocked_caii = 1u;
        }
    }
    return 1;
}

int dm2_v1_boot_g1_creature_map_chip_materials(
    DM2_V1_BootProfile *profile,
    int map,
    DM2_V1_G1CreatureMapChipRuntimeReceipt *out)
{
    DM2_V1_BootGraphicsDat *gfx;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!profile || !profile->graphics_dat || !profile->dungeon_data) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    if (!dm2_v1_dungeon_materialize_g1_creature_map_chip_runtime(
        (const DM2_V1_DungeonData *)profile->dungeon_data, map,
        dm2_v1_boot_g1_raw_read, dm2_v1_boot_g1_image_metadata_read,
        dm2_v1_boot_g1_image_local_palette_read, gfx, out)) {
        return 0;
    }
    return dm2_v1_boot_bind_g1_creature_animation_0958(profile, out);
}

static uint32_t dm2_v1_boot_g1_indexed_pixel_hash(const uint8_t *pixels,
                                                   int width,
                                                   int height,
                                                   int stride)
{
    uint32_t hash = 2166136261u;

    if (!pixels || width <= 0 || height <= 0 || stride < width) return 0u;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            hash ^= pixels[y * stride + x];
            hash *= 16777619u;
        }
    }
    return hash ? hash : 1u;
}

static int dm2_v1_boot_bind_g1_weapon_map_chip_pixels(
    DM2_V1_BootProfile *profile,
    DM2_V1_G1WeaponMapChipRuntimeReceipt *receipt)
{
    for (int i = 0; i < receipt->material_count; ++i) {
        DM2_V1_G1WeaponMapChipMaterial *material = &receipt->materials[i];
        DM2_V1_BootViewportAssetEvidence evidence;
        const uint8_t *pixels = NULL;
        int width = 0, height = 0, stride = 0;
        int gdat_index = dm2_v1_viewport_item_graphic_index(
            0x10, material->item_type, 0xf9);

        /* skproject DRAW_MAP_CHIP reaches exactly WEAPONS/itemType/F9. The
         * decoded image must still be the raw-GDAT-proven virtual resource
         * selected by the DB5 receipt, not merely a matching-size bitmap. */
        if (gdat_index == 0 ||
            !dm2_v1_boot_viewport_asset_evidence(profile, gdat_index,
                                                  &evidence) ||
            evidence.category != 0x10 ||
            evidence.entry_index != material->item_type ||
            evidence.field != 0xf9 ||
            evidence.raw_byte_count != material->raw_byte_count ||
            evidence.decoded_w != material->image_width ||
            evidence.decoded_h != material->image_height ||
            dm2_v1_boot_viewport_asset_fetch(profile, gdat_index, &pixels,
                                             &width, &height, &stride) != 0 ||
            width != material->image_width || height != material->image_height) {
            return 0;
        }
        material->decoded_pixel_hash = dm2_v1_boot_g1_indexed_pixel_hash(
            pixels, width, height, stride);
        if (material->decoded_pixel_hash == 0u) return 0;
    }
    return 1;
}

static int dm2_v1_boot_bind_g1_container_map_chip_pixels(
    DM2_V1_BootProfile *profile,
    DM2_V1_G1ContainerMapChipRuntimeReceipt *receipt)
{
    for (int i = 0; i < receipt->material_count; ++i) {
        DM2_V1_G1ContainerMapChipMaterial *material = &receipt->materials[i];
        DM2_V1_BootViewportAssetEvidence evidence;
        const uint8_t *pixels = NULL;
        int width = 0, height = 0, stride = 0;
        int gdat_index = dm2_v1_viewport_item_graphic_index(
            0x14, material->container_type, 0xf9);

        if (gdat_index == 0 ||
            !dm2_v1_boot_viewport_asset_evidence(profile, gdat_index,
                                                  &evidence) ||
            evidence.category != 0x14 ||
            evidence.entry_index != material->container_type ||
            evidence.field != 0xf9 ||
            evidence.raw_byte_count != material->raw_byte_count ||
            evidence.decoded_w != material->image_width ||
            evidence.decoded_h != material->image_height ||
            dm2_v1_boot_viewport_asset_fetch(profile, gdat_index, &pixels,
                                             &width, &height, &stride) != 0 ||
            width != material->image_width || height != material->image_height) {
            return 0;
        }
        material->decoded_pixel_hash = dm2_v1_boot_g1_indexed_pixel_hash(
            pixels, width, height, stride);
        if (material->decoded_pixel_hash == 0u) return 0;
    }
    return 1;
}

int dm2_v1_boot_g1_weapon_map_chip_materials(
    DM2_V1_BootProfile *profile,
    int map,
    DM2_V1_G1WeaponMapChipRuntimeReceipt *out)
{
    DM2_V1_BootGraphicsDat *gfx;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!profile || !profile->graphics_dat || !profile->dungeon_data) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    if (!dm2_v1_dungeon_materialize_g1_weapon_map_chip_runtime(
        (const DM2_V1_DungeonData *)profile->dungeon_data, map,
        dm2_v1_boot_g1_raw_read, dm2_v1_boot_g1_image_metadata_read,
        dm2_v1_boot_g1_image_local_palette_read, gfx, out) ||
        !dm2_v1_boot_bind_g1_weapon_map_chip_pixels(profile, out)) {
        memset(out, 0, sizeof(*out));
        return 0;
    }
    return 1;
}

int dm2_v1_boot_g1_container_map_chip_materials(
    DM2_V1_BootProfile *profile,
    int map,
    DM2_V1_G1ContainerMapChipRuntimeReceipt *out)
{
    DM2_V1_BootGraphicsDat *gfx;

    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!profile || !profile->graphics_dat || !profile->dungeon_data) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    if (!dm2_v1_dungeon_materialize_g1_container_map_chip_runtime(
        (const DM2_V1_DungeonData *)profile->dungeon_data, map,
        dm2_v1_boot_g1_raw_read, dm2_v1_boot_g1_image_metadata_read,
        dm2_v1_boot_g1_image_local_palette_read, gfx, out) ||
        !dm2_v1_boot_bind_g1_container_map_chip_pixels(profile, out)) {
        memset(out, 0, sizeof(*out));
        return 0;
    }
    return 1;
}

static uint16_t dm2_v1_boot_le16(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint16_t dm2_v1_boot_be16(const uint8_t *p)
{
    return ((uint16_t)p[0] << 8) | (uint16_t)p[1];
}

static uint16_t dm2_v1_boot_rect16(const uint8_t *p, int big_endian)
{
    return big_endian ? dm2_v1_boot_be16(p) : dm2_v1_boot_le16(p);
}

/* Forward declaration: the source-mapped QUERY_RECT decoder below handles
 * the compressed RAW4 rows used by both the PC and FM Towns archives. */
static int dm2_v1_boot_query_compressed_rect(const uint8_t *raw,
                                             size_t raw_size,
                                             uint16_t rect_id,
                                             DM2_V1_InterfaceRect *out);

static int dm2_v1_boot_expand_hud_rect(const uint8_t *raw, size_t raw_size,
                                       uint16_t rect_id,
                                       DM2_V1_InterfaceRect *out)
{
    DM2_V1_InterfaceRect current, next;
    int anchor, x, y, w, h;
    if (!dm2_v1_boot_query_compressed_rect(raw, raw_size, rect_id, &current) ||
        current.y == 0 || !dm2_v1_boot_query_compressed_rect(raw, raw_size,
                                                  (uint16_t)current.y, &next) ||
        next.x != 9) return 0;
    /* The common root -> marker form is exactly the uncomplicated
     * DM2_QUERY_BLIT_RECT path: root `w,h` are its anchor, while the marker
     * supplies the requested dimensions.  Do not add the root anchor a
     * second time.  In particular the retail PC rect 7 root is
     * (mode=1, link=3, x=0, y=40) and marker 3 is 224x136, so the source
     * aperture is (0,40,224,136), not y=80. */
    if (next.y == 0) {
        if (current.x < 0 || current.x > 8 ||
            current.w < 0 || current.h < 0) return 0;
        out->x = current.w;
        out->y = current.h;
        out->w = next.w;
        out->h = next.h;
        return out->w > 0 && out->h > 0;
    }
    anchor = current.x; x = current.w; y = current.h; w = next.w; h = next.h;
    for (int guard = 0; current.y != 0 && guard < 16; ++guard) {
        if (!dm2_v1_boot_query_compressed_rect(raw, raw_size,
                                               (uint16_t)current.y, &next)) return 0;
        if (next.x == 1) { x += next.w; y += next.h; }
        else if (next.x == 9) {
            int dx, dy;
            switch (current.x) {
            case 1: dx = current.w; dy = current.h; break;
            case 4: dx = current.w; dy = current.h - (next.h - 1); break;
            case 7: dx = current.w - ((next.w + 1) >> 1); dy = current.h - (next.h - 1); break;
            default: return 0;
            }
            x += dx; y += dy;
        } else return 0;
        current = next;
    }
    if (current.y != 0 || anchor < 1 || anchor > 8 || w <= 0 || h <= 0) return 0;
    if (anchor == 1 || anchor == 4 || anchor == 8) out->x = x;
    else out->x = x - ((w + 1) >> 1);
    if (anchor == 1 || anchor == 2 || anchor == 5) out->y = y;
    else out->y = y - (h - 1);
    out->w = w; out->h = h;
    return 1;
}

/* skproject c_xrect.cpp::DM2_COMPRESS_RECTS and DM2_QUERY_RECT.  raw4 is
 * not a flat rectangle table: it is compressed into c_rinfo nodes before
 * QUERY_BLIT_RECT consumes it.  This immutable decoder reproduces that node
 * view without inventing a second table or allocating source-derived state. */
static int dm2_v1_boot_query_compressed_rect(const uint8_t *raw, size_t raw_size,
                                             uint16_t rect_id,
                                             DM2_V1_InterfaceRect *out)
{
    uint16_t groups;
    size_t pos;
    int big_endian;

    if (!raw || !out || raw_size < 4u || rect_id == 0u) return 0;
    /* c_xrect.cpp consumes c_rinfo words in the selected GDAT byte order.
     * Amiga GRAPHICS.DAT carries the very same RAW4 rectangle graph in
     * 68000 order.  Detect its source header here rather than treating the
     * record as a PC-only little-endian table or installing host geometry. */
    if (dm2_v1_boot_le16(raw) == 0xfc0du) {
        big_endian = 0;
    } else if (dm2_v1_boot_be16(raw) == 0xfc0du) {
        big_endian = 1;
    } else {
        return 0;
    }
    groups = dm2_v1_boot_rect16(raw + 2u, big_endian);
    if (groups == 0u || 4u + (size_t)groups * 4u > raw_size) return 0;
    pos = 4u + (size_t)groups * 4u;
    for (uint16_t group = 0; group < groups; ++group) {
        uint16_t first = dm2_v1_boot_rect16(
            raw + 4u + (size_t)group * 4u, big_endian);
        uint16_t last = dm2_v1_boot_rect16(
            raw + 6u + (size_t)group * 4u, big_endian);
        size_t count;
        uint8_t mask = 0x1fu;
        uint16_t x0;
        uint16_t y0;
        const uint8_t *row;

        if (last < first) return 0;
        count = (size_t)(last - first) + 1u;
        if (count > (raw_size - pos) / 8u) return 0;
        if (rect_id < first || rect_id > last) {
            pos += count * 8u;
            continue;
        }
        x0 = dm2_v1_boot_rect16(raw + pos, big_endian);
        y0 = dm2_v1_boot_rect16(raw + pos + 2u, big_endian);
        for (size_t i = 0u; i < count; ++i) {
            const uint8_t *candidate = raw + pos + i * 8u;
            int16_t width = (int16_t)dm2_v1_boot_rect16(candidate + 4u, big_endian);
            int16_t height = (int16_t)dm2_v1_boot_rect16(candidate + 6u, big_endian);
            if (dm2_v1_boot_rect16(candidate, big_endian) != x0) mask &= (uint8_t)~0x02u;
            if (dm2_v1_boot_rect16(candidate + 2u, big_endian) != y0) mask &= (uint8_t)~0x01u;
            if (dm2_v1_boot_rect16(candidate + 2u, big_endian) > 0xffu) mask &= (uint8_t)~0x04u;
            if (width < 0 || width > 0xff || height < 0 || height > 0xff)
                mask &= (uint8_t)~0x10u;
            if (width < -128 || width > 127 || height < -128 || height > 127)
                mask &= (uint8_t)~0x08u;
        }
        if (mask & 0x03u) mask &= (uint8_t)~0x04u;
        row = raw + pos + (size_t)(rect_id - first) * 8u;
        if (big_endian) {
            /* Amiga GDAT RAW4 remains a list of source x,y,w,h words;
             * Skproject compresses those rows into c_rinfo at load time. */
            out->x = (int16_t)dm2_v1_boot_rect16(row, big_endian);
            out->y = (int16_t)dm2_v1_boot_rect16(row + 2u, big_endian);
            out->w = (int16_t)dm2_v1_boot_rect16(row + 4u, big_endian);
            out->h = (int16_t)dm2_v1_boot_rect16(row + 6u, big_endian);
            return 1;
        }
        out->x = (mask & 0x04u) ? (int)row[0] :
                 ((mask & 0x02u) ? (int)(uint8_t)x0 :
                  (int)(int16_t)dm2_v1_boot_rect16(row, big_endian));
        out->y = (mask & 0x04u) ? (int)row[2] :
                 ((mask & 0x01u) ? (int)(int16_t)y0 :
                  (int)(int16_t)dm2_v1_boot_rect16(row + 2u, big_endian));
        if (mask & 0x08u) {
            out->w = (int)(int8_t)row[4];
            out->h = (int)(int8_t)row[6];
        } else if (mask & 0x10u) {
            out->w = (int)row[4];
            out->h = (int)row[6];
        } else {
            out->w = (int)(int16_t)dm2_v1_boot_rect16(row + 4u, big_endian);
            out->h = (int)(int16_t)dm2_v1_boot_rect16(row + 6u, big_endian);
        }
        return 1;
    }
    return 0;
}

static int dm2_v1_boot_blit_anchor(int mode, int x0, int y0, int width,
                                   int height, DM2_V1_InterfaceRect *out)
{
    if (!out || width <= 0 || height <= 0 || mode < 0 || mode > 8) return 0;
    switch (mode) {
    case 0: out->x = x0 - (width + 1) / 2; out->y = y0 - (height + 1) / 2; break;
    case 1: out->x = x0; out->y = y0; break;
    case 2: out->x = x0 - width + 1; out->y = y0; break;
    case 3: out->x = x0 - width + 1; out->y = y0 - height + 1; break;
    case 4: out->x = x0; out->y = y0 - height + 1; break;
    case 5: out->x = x0 - (width + 1) / 2; out->y = y0; break;
    case 6: out->x = x0 - width + 1; out->y = y0 - (height + 1) / 2; break;
    case 7: out->x = x0 - (width + 1) / 2; out->y = y0 - height + 1; break;
    default: out->x = x0; out->y = y0 - (height + 1) / 2; break;
    }
    out->w = width;
    out->h = height;
    return 1;
}

/* Exact no-bitmap subset of c_xrect.cpp::DM2_QUERY_BLIT_RECT.  The dialog
 * labels call it with source font metrics; clipping remains the source's
 * unrestricted default rectangle. */
static int dm2_v1_boot_query_blit_text_rect(
    const uint8_t *raw, size_t raw_size, uint16_t rect_id,
    int text_width, int text_height, DM2_V1_InterfaceRect *out)
{
    DM2_V1_InterfaceRect current, next, clip;
    int mode, x0, y0, dx = 0, dy = 0;
    int clip_x = -10000, clip_y = -10000, clip_w = 20000, clip_h = 20000;

    if (!out || text_width <= 0 || text_height <= 0 ||
        !dm2_v1_boot_query_compressed_rect(raw, raw_size, rect_id, &current)) return 0;
    mode = current.x;
    if (mode == 9 || mode < 0 || mode > 18) return 0;
    if (mode > 8) { x0 = 0; y0 = 0; mode -= 10; }
    else { x0 = current.w; y0 = current.h; }

    for (int guard = 0; current.y != 0 && guard < 64; ++guard) {
        if (current.x < 10 || current.x > 18) {
            if (!dm2_v1_boot_query_compressed_rect(raw, raw_size,
                                                    (uint16_t)current.y, &next)) return 0;
            dx = next.w;
            dy = next.h;
            if (next.x != 1) {
                if (next.x == 9) {
                    if (current.x > 8 ||
                        !dm2_v1_boot_blit_anchor(current.x, current.w, current.h,
                                                   next.w, next.h, &clip)) return 0;
                    dx = clip.x;
                    dy = clip.y;
                    if (dx > clip_x) clip_x = dx;
                    if (clip_x + clip_w - 1 >= dx + next.w) clip_w = next.w - clip_x + dx;
                    if (clip_y < dy) clip_y = dy;
                    dy += next.h;
                    if (clip_y + clip_h - 1 >= dy) clip_h = dy - clip_y;
                } else if (next.x <= 8) {
                    /* Source sets a deferred anchor flag here.  The dialog
                     * labels only use the source-verified RECT_9 chain. */
                    return 0;
                } else return 0;
            } else {
                x0 += dx; y0 += dy; clip_x += dx; clip_y += dy;
            }
        } else {
            DM2_V1_InterfaceRect link;
            if (!dm2_v1_boot_query_compressed_rect(raw, raw_size,
                                                    (uint16_t)current.y, &link)) return 0;
            if (link.y == 0 || link.x < 0 || link.x > 8 ||
                !dm2_v1_boot_query_compressed_rect(raw, raw_size,
                                                    (uint16_t)link.y, &next)) return 0;
            dx = link.w; dy = link.h;
            switch (link.x) {
            case 0: dy -= (next.h + 1) / 2; /* fall through */
            case 5: dx -= (next.w + 1) / 2; break;
            case 1: break;
            case 3: dy -= next.h - 1; /* fall through */
            case 2: dx -= next.w - 1; break;
            case 6: dx -= next.w - 1; /* fall through */
            case 8: dy -= (next.h + 1) / 2; break;
            case 7: dx -= (next.w + 1) / 2; /* fall through */
            default: dy -= next.h - 1; break;
            }
            clip_x += dx; if (dx > clip_x) clip_x = dx;
            clip_w = (next.w + dx <= clip_x + clip_w - 1) ? next.w - clip_x + dx : next.w + dx;
            clip_y += dy; if (clip_y < dy) clip_y = dy;
            if (dy + next.h <= clip_y + clip_h - 1) clip_h = dy + next.h - clip_y;
            switch (current.x - 10) {
            case 0: dy += (next.h + 1) / 2; /* fall through */
            case 5: dx += (next.w + 1) / 2; break;
            case 1: break;
            case 3: dy += next.h - 1; /* fall through */
            case 2: dx += next.w - 1; break;
            case 6: dx += next.w - 1; /* fall through */
            case 8: dy += (next.h + 1) / 2; break;
            case 7: dx += (next.w + 1) / 2; /* fall through */
            default: dy += next.h - 1; break;
            }
            x0 += dx + current.w;
            y0 += dy + current.h;
        }
        current = next;
    }
    if (current.y != 0 ||
        !dm2_v1_boot_blit_anchor(mode, x0, y0, text_width, text_height, out)) return 0;
    dx = clip_x - out->x;
    if (dx > 0) { out->x = clip_x; out->w = text_width - dx < clip_w ? text_width - dx : clip_w; }
    else out->w = text_width < dx + clip_w ? text_width : dx + clip_w;
    dy = clip_y - out->y;
    if (dy > 0) { out->y = clip_y; out->h = text_height - dy < clip_h ? text_height - dy : clip_h; }
    else out->h = text_height < dy + clip_h ? text_height : dy + clip_h;
    return out->w > 0 && out->h > 0;
}

/* c_xrect.cpp::DM2_QUERY_BLIT_RECT for a positive rectangle ID and an image
 * already decoded by the caller. The query graph supplies both its anchor and
 * clipping window; the image's own dimensions supply the unscaled blit size. */
static int dm2_v1_boot_query_blit_image_rect(
    const uint8_t *raw, size_t raw_size, uint16_t rect_id,
    int query2, int image_width, int image_height, DM2_V1_InterfaceRect *out,
    DM2_V1_InterfaceRect *out_clip_window,
    int16_t *out_source_x, int16_t *out_source_y)
{
    DM2_V1_InterfaceRect current, next, clip;
    int mode, x0, y0, anchor_x, anchor_y, dx = 0, dy = 0, flag = 0;
    int clip_x = -10000, clip_y = -10000;
    int clip_w = 20000, clip_h = 20000;
    int query_w2 = 0;
    int first = 1;

    /* QUERY_BLIT_RECT ultimately reports source crops through signed 16-bit
     * offsets. Keep dimensions in that representable domain before doing
     * anchor arithmetic so callers cannot overflow width+1 or crop casts. */
    if (!out || !raw || rect_id == 0u || image_width <= 0 ||
        image_height <= 0 || image_width > INT16_MAX ||
        image_height > INT16_MAX ||
        !dm2_v1_boot_query_compressed_rect(raw, raw_size, rect_id, &current))
        return 0;
    mode = query2 == -1 ? current.x : query2;
    if (mode < 0 || mode > 18 || mode == 9) return 0;
    if (mode > 8) {
        x0 = 0;
        y0 = 0;
        mode -= 10;
    } else {
        x0 = current.w;
        y0 = current.h;
    }

    for (int guard = 0; current.y != 0 && guard < 64; ++guard) {
        int node_mode = first && query2 != -1 ? query2 : current.x;
        if (node_mode < 10 || node_mode > 18) {
            if (!dm2_v1_boot_query_compressed_rect(raw, raw_size,
                                                    (uint16_t)current.y, &next))
                break;
            query_w2 = current.y;
            dx = next.w;
            dy = next.h;
            if (next.x != 1) {
                if (next.x == 9) {
                    if (node_mode <= 8 &&
                        !dm2_v1_boot_blit_anchor(node_mode, current.w,
                            current.h, next.w, next.h, &clip)) return 0;
                    if (node_mode <= 8) {
                        dx = clip.x;
                        dy = clip.y;
                    }
                    if (flag) {
                        flag = 0;
                        x0 += dx;
                        y0 += dy;
                        clip_x += dx;
                        clip_y += dy;
                    }
                    if (dx > clip_x) clip_x = dx;
                    if (clip_x + clip_w - 1 >= dx + next.w)
                        clip_w = next.w - clip_x + dx;
                    if (clip_y < dy) clip_y = dy;
                    dy += next.h;
                    if (clip_y + clip_h - 1 >= dy)
                        clip_h = dy - clip_y;
                } else if (next.x <= 8) {
                    flag = 1;
                } else {
                    return 0;
                }
            } else {
                x0 += dx;
                y0 += dy;
                clip_x += dx;
                clip_y += dy;
            }
        } else {
            DM2_V1_InterfaceRect link;
            if (!dm2_v1_boot_query_compressed_rect(raw, raw_size,
                                                    (uint16_t)current.y, &link) ||
                link.y == 0 || link.x < 0 || link.x > 8 ||
                !dm2_v1_boot_query_compressed_rect(raw, raw_size,
                                                    (uint16_t)link.y, &next))
                break;
            query_w2 = link.y;
            dx = link.w;
            dy = link.h;
            switch (link.x) {
            case 0: dy -= (next.h + 1) / 2; /* fall through */
            case 5: dx -= (next.w + 1) / 2; break;
            case 1: break;
            case 3: dy -= next.h - 1; /* fall through */
            case 2: dx -= next.w - 1; break;
            case 6: dx -= next.w - 1; /* fall through */
            case 8: dy -= (next.h + 1) / 2; break;
            case 7: dx -= (next.w + 1) / 2; /* fall through */
            case 4: dy -= next.h - 1; break;
            default: return 0;
            }
            clip_x += dx;
            if (dx > clip_x) clip_x = dx;
            clip_w = next.w + dx <= clip_x + clip_w - 1
                ? next.w - clip_x + dx : next.w + dx;
            clip_y += dy;
            if (clip_y < dy) clip_y = dy;
            if (dy + next.h <= clip_y + clip_h - 1)
                clip_h = dy + next.h - clip_y;
            switch (node_mode - 10) {
            case 0: dy += (next.h + 1) / 2; /* fall through */
            case 5: dx += (next.w + 1) / 2; break;
            case 1: break;
            case 3: dy += next.h - 1; /* fall through */
            case 2: dx += next.w - 1; break;
            case 6: dx += next.w - 1; /* fall through */
            case 8: dy += (next.h + 1) / 2; break;
            case 7: dx += (next.w + 1) / 2; /* fall through */
            case 4: dy += next.h - 1; break;
            default: return 0;
            }
            dx += current.w;
            x0 += dx;
            y0 += dy + current.h;
        }
        current = next;
        first = 0;
    }
    if (query_w2 < 0 ||
        !dm2_v1_boot_blit_anchor(mode, x0, y0, image_width, image_height, out))
        return 0;
    anchor_x = out->x;
    anchor_y = out->y;

    dx = clip_x - out->x;
    if (dx > 0) {
        out->x = clip_x;
        out->w = image_width - dx < clip_w ? image_width - dx : clip_w;
    } else {
        out->w = image_width < dx + clip_w ? image_width : dx + clip_w;
    }
    dy = clip_y - out->y;
    if (dy > 0) {
        out->y = clip_y;
        out->h = image_height - dy < clip_h ? image_height - dy : clip_h;
    } else {
        out->h = image_height < dy + clip_h ? image_height : dy + clip_h;
    }
    if (out_clip_window) {
        out_clip_window->x = (int16_t)clip_x;
        out_clip_window->y = (int16_t)clip_y;
        out_clip_window->w = (int16_t)clip_w;
        out_clip_window->h = (int16_t)clip_h;
    }
    if (out_source_x) *out_source_x = (int16_t)(out->x - anchor_x);
    if (out_source_y) *out_source_y = (int16_t)(out->y - anchor_y);
    return out->w > 0 && out->h > 0;
}

int dm2_v1_boot_query_expanded_rect_receipt(
    const DM2_V1_BootProfile *profile, uint16_t rect_id,
    DM2_V1_BootExpandedRectReceipt *out_receipt)
{
    const DM2_V1_BootGraphicsDat *gfx;
    const uint8_t *raw;
    size_t raw_size = 0u;
    uint32_t hash = 2166136261u;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !profile->graphics_dat || rect_id == 0u) return 0;
    gfx = (const DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    raw = dm2_v1_asset_load_typed_sized(
        &gfx->loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
        DM2_GDAT_ENTRY_TYPE_RAW4, 0, &raw_size);
    if (!raw || raw_size < 4u ||
        (((profile->platform == DM2_PLATFORM_MAC_EN ||
           profile->platform == DM2_PLATFORM_MAC_FR ||
           profile->platform == DM2_PLATFORM_PC_EN ||
           profile->platform == DM2_PLATFORM_PC_FR ||
           profile->platform == DM2_PLATFORM_PC_JEWEL ||
           profile->platform == DM2_PLATFORM_AMIGA_EN ||
           profile->platform == DM2_PLATFORM_FMTOWNS_JA) &&
          rect_id >= 0x2f8u && rect_id <= 0x2fbu)
            ? !dm2_v1_boot_query_placement_rect(
                  raw, raw_size, rect_id,
                  profile->platform == DM2_PLATFORM_MAC_EN ||
                  profile->platform == DM2_PLATFORM_MAC_FR ||
                  profile->platform == DM2_PLATFORM_AMIGA_EN, &out_receipt->rect)
            : (!dm2_v1_boot_expand_hud_rect(raw, raw_size, rect_id,
                                            &out_receipt->rect) &&
               !dm2_v1_boot_query_compressed_rect(
                   raw, raw_size, rect_id, &out_receipt->rect))) ||
        out_receipt->rect.w <= 0 || out_receipt->rect.h <= 0) {
        memset(out_receipt, 0, sizeof(*out_receipt));
        return 0;
    }
    for (size_t i = 0u; i < raw_size; ++i)
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, raw[i]);
    out_receipt->rect_id = rect_id;
    out_receipt->raw4_bytes = raw;
    out_receipt->raw4_byte_count = raw_size;
    out_receipt->raw4_hash = hash ? hash : 1u;
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, rect_id);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, (uint32_t)out_receipt->rect.x);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, (uint32_t)out_receipt->rect.y);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, (uint32_t)out_receipt->rect.w);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, (uint32_t)out_receipt->rect.h);
    out_receipt->receipt_hash = hash ? hash : 1u;
    out_receipt->valid = 1;
    return 1;
}

int dm2_v1_boot_query_blit_rect_for_dimensions(
    const DM2_V1_BootProfile *profile, uint16_t rect_id,
    int source_width, int source_height, DM2_V1_InterfaceRect *out_rect)
{
    return dm2_v1_boot_query_blit_rect_details(
        profile, rect_id, source_width, source_height, out_rect, NULL, NULL);
}

int dm2_v1_boot_query_scale_rect(
    const DM2_V1_BootProfile *profile, uint16_t rect_id,
    int scale_w, int scale_h, DM2_V1_InterfaceRect *out_rect)
{
    const DM2_V1_BootGraphicsDat *gfx;
    const uint8_t *raw;
    size_t raw_size = 0u;
    DM2_V1_InterfaceRect current, marker;
    int width, height;

    if (out_rect) memset(out_rect, 0, sizeof(*out_rect));
    if (!profile || !profile->graphics_dat || !out_rect || rect_id == 0u ||
        scale_w < 0 || scale_w > 10000 || scale_h < 0 || scale_h > 10000)
        return 0;
    gfx = (const DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    raw = dm2_v1_asset_load_typed_sized(
        &gfx->loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
        DM2_GDAT_ENTRY_TYPE_RAW4, 0, &raw_size);
    if (!raw || raw_size < 4u ||
        !dm2_v1_boot_query_compressed_rect(raw, raw_size, rect_id, &current) ||
        current.y == 0 ||
        !dm2_v1_boot_query_compressed_rect(
            raw, raw_size, (uint16_t)current.y, &marker) || marker.x != 9 ||
        marker.w <= 0 || marker.h <= 0)
        return 0;

    /* SKProject SCALE_RECT follows root.y to a RECT_9 marker and scales that
     * marker's dimensions before QUERY_BLIT_RECT resolves the root anchor. */
    width = scale_w == 10000 ? marker.w : marker.w * scale_w / 10000;
    height = scale_h == 10000 ? marker.h : marker.h * scale_h / 10000;
    if (width == 0 && scale_w != 0) width = 1;
    if (height == 0 && scale_h != 0) height = 1;
    if (width <= 0 || height <= 0) return 0;
    return dm2_v1_boot_query_blit_image_rect(
        raw, raw_size, rect_id, -1, width, height,
        out_rect, NULL, NULL, NULL);
}

int dm2_v1_boot_query_blit_rect_from_loader(
    const DM2_V1_AssetLoader *loader, uint16_t rect_id,
    int source_width, int source_height, DM2_V1_InterfaceRect *out_rect,
    int16_t *out_source_x, int16_t *out_source_y)
{
    const uint8_t *raw;
    size_t raw_size = 0u;

    if (out_rect) memset(out_rect, 0, sizeof(*out_rect));
    if (out_source_x) *out_source_x = 0;
    if (out_source_y) *out_source_y = 0;
    if (!loader || !out_rect || rect_id == 0u ||
        source_width <= 0 || source_height <= 0) return 0;
    raw = dm2_v1_asset_load_typed_sized(
        loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
        DM2_GDAT_ENTRY_TYPE_RAW4, 0, &raw_size);
    return raw && raw_size >= 4u &&
        dm2_v1_boot_query_blit_image_rect(raw, raw_size, rect_id, -1,
                                          source_width, source_height,
                                          out_rect, NULL,
                                          out_source_x, out_source_y);
}

int dm2_v1_boot_query_blit_rect_details(
    const DM2_V1_BootProfile *profile, uint16_t rect_id,
    int source_width, int source_height, DM2_V1_InterfaceRect *out_rect,
    int16_t *out_source_x, int16_t *out_source_y)
{
    const DM2_V1_BootGraphicsDat *gfx =
        profile ? (const DM2_V1_BootGraphicsDat *)profile->graphics_dat : NULL;
    return dm2_v1_boot_query_blit_rect_from_loader(
        gfx ? &gfx->loader : NULL, rect_id, source_width, source_height,
        out_rect, out_source_x, out_source_y);
}

int dm2_v1_boot_query_temp_picst_rect(
    const DM2_V1_BootProfile *profile, uint16_t signed_rect_id,
    int scaled_width, int scaled_height, int anchor_offset_x,
    int anchor_offset_y, DM2_V1_InterfaceRect *out_rect,
    int16_t *out_source_x, int16_t *out_source_y)
{
    const DM2_V1_BootGraphicsDat *gfx;
    const uint8_t *raw;
    size_t raw_size = 0u;
    DM2_V1_InterfaceRect clipped, clip_window;
    int16_t source_x = 0;
    int16_t source_y = 0;
    int rect_id = signed_rect_id & 0x7fffu;
    int anchor_x, anchor_y, left, top, right, bottom;

    if (out_rect) memset(out_rect, 0, sizeof(*out_rect));
    if (out_source_x) *out_source_x = 0;
    if (out_source_y) *out_source_y = 0;
    if (!profile || !profile->graphics_dat || !out_rect || rect_id <= 0 ||
        scaled_width <= 0 || scaled_height <= 0 ||
        scaled_width > INT16_MAX || scaled_height > INT16_MAX ||
        anchor_offset_x < INT16_MIN || anchor_offset_x > INT16_MAX ||
        anchor_offset_y < INT16_MIN || anchor_offset_y > INT16_MAX ||
        signed_rect_id == 0xffffu ||
        !(signed_rect_id & 0x8000u)) return 0;
    gfx = (const DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    raw = dm2_v1_asset_load_typed_sized(
        &gfx->loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
        DM2_GDAT_ENTRY_TYPE_RAW4, 0, &raw_size);
    /* DRAW_FLYING_ITEM passes query2=0 and rect|0x8000. QUERY_PICST_IT has
     * already stretched the source image, so clipping receives final pixels.
     * The high bit shifts the destination anchor and clears the query's
     * source offset before DRAW_PICST applies its own source crop. */
    if (!raw || !dm2_v1_boot_query_blit_image_rect(
            raw, raw_size, (uint16_t)rect_id, 0, scaled_width, scaled_height,
            &clipped, &clip_window, &source_x, &source_y) ||
        clip_window.w <= 0 || clip_window.h <= 0) return 0;
    anchor_x = clipped.x - source_x + anchor_offset_x;
    anchor_y = clipped.y - source_y + anchor_offset_y;
    left = anchor_x > clip_window.x ? anchor_x : clip_window.x;
    top = anchor_y > clip_window.y ? anchor_y : clip_window.y;
    right = anchor_x + scaled_width < clip_window.x + clip_window.w
        ? anchor_x + scaled_width : clip_window.x + clip_window.w;
    bottom = anchor_y + scaled_height < clip_window.y + clip_window.h
        ? anchor_y + scaled_height : clip_window.y + clip_window.h;
    if (left >= right || top >= bottom) return 0;
    out_rect->x = (int16_t)left;
    out_rect->y = (int16_t)top;
    out_rect->w = (int16_t)(right - left);
    out_rect->h = (int16_t)(bottom - top);
    if (out_source_x) *out_source_x = (int16_t)(left - anchor_x);
    if (out_source_y) *out_source_y = (int16_t)(top - anchor_y);
    return 1;
}

int dm2_v1_boot_g1_static_object_material_receipt(
    const DM2_V1_BootProfile *profile,
    const DM2_V1_G1StaticObjectMaterialSelector *selector,
    uint16_t clip_rect_id, DM2_V1_G1StaticObjectMaterialReceipt *out_receipt)
{
    const DM2_V1_BootGraphicsDat *gfx;
    DM2_V1_GdatGfxRawMaterialReceipt raw;
    DM2_V1_BootExpandedRectReceipt rect;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !profile->graphics_dat || !selector || !selector->valid ||
        (selector->category < 0x10u || selector->category > 0x15u) ||
        (selector->category != 0x14u && selector->image_field != 0u) ||
        (selector->category == 0x14u && selector->image_field != 0u &&
         selector->image_field != 4u) || clip_rect_id == 0u) return 0;
    gfx = (const DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    if (!dm2_v1_gdat_image_raw_material_receipt(
            &gfx->loader, selector->category, selector->item_type,
            selector->image_field, &raw) || !raw.accepted || !raw.source_bytes ||
        !raw.source_byte_count || !raw.source_hash || !raw.receipt_hash ||
        !dm2_v1_asset_load_image_local_palette(
            &gfx->loader, selector->category, selector->item_type,
            selector->image_field, out_receipt->local_palette16,
            &out_receipt->local_palette_hash) || !out_receipt->local_palette_hash ||
        !dm2_v1_boot_query_expanded_rect_receipt(profile, clip_rect_id, &rect)) {
        memset(out_receipt, 0, sizeof(*out_receipt));
        return 0;
    }
    out_receipt->selector = *selector;
    out_receipt->raw_gfx256_bytes = raw.source_bytes;
    out_receipt->raw_gfx256_byte_count = raw.source_byte_count;
    out_receipt->raw_gfx256_hash = raw.source_hash;
    out_receipt->raw_gfx256_receipt_hash = raw.receipt_hash;
    out_receipt->clip_rect_id = clip_rect_id;
    out_receipt->raw4_hash = rect.raw4_hash;
    out_receipt->raw4_receipt_hash = rect.receipt_hash;
    return 1;
}

int dm2_v1_boot_g1_flying_item_material_receipt(
    const DM2_V1_BootProfile *profile,
    const DM2_V1_G1FlyingItemSourceReceipt *source,
    DM2_V1_G1FlyingItemMaterialReceipt *out_receipt)
{
    const DM2_V1_BootGraphicsDat *gfx;
    DM2_V1_GdatGfxRawMaterialReceipt raw;
    DM2_V1_BootExpandedRectReceipt rect;
    uint32_t hash = 2166136261u;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    /* DRAW_FLYING_ITEM reaches QUERY_TEMP_PICST only with these fields. */
    if (!profile || !profile->graphics_dat || !source || !source->valid ||
        (source->category != 0x0du && source->category != 0x0eu) ||
        (source->image_field != 8u && source->image_field != 9u &&
         source->image_field != 10u && source->image_field != 12u) ||
        source->clip_rect_id == 0u) return 0;
    gfx = (const DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    if (!dm2_v1_gdat_image_raw_material_receipt(
            &gfx->loader, source->category, source->item_type,
            source->image_field, &raw) || !raw.accepted || !raw.source_bytes ||
        !raw.source_byte_count || !raw.source_hash || !raw.receipt_hash ||
        !dm2_v1_asset_load_image_local_palette(
            &gfx->loader, source->category, source->item_type,
            source->image_field, out_receipt->local_palette16,
            &out_receipt->local_palette_hash) || !out_receipt->local_palette_hash ||
        !dm2_v1_boot_query_expanded_rect_receipt(
            profile, source->clip_rect_id, &rect)) {
        memset(out_receipt, 0, sizeof(*out_receipt));
        return 0;
    }
    out_receipt->source = *source;
    out_receipt->raw_gfx256_bytes = raw.source_bytes;
    out_receipt->raw_gfx256_byte_count = raw.source_byte_count;
    out_receipt->raw_gfx256_hash = raw.source_hash;
    out_receipt->raw_gfx256_receipt_hash = raw.receipt_hash;
    out_receipt->clip_rect_id = source->clip_rect_id;
    out_receipt->raw4_hash = rect.raw4_hash;
    out_receipt->raw4_receipt_hash = rect.receipt_hash;
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, source->identity_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, raw.source_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, raw.receipt_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, out_receipt->local_palette_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, rect.raw4_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, rect.receipt_hash);
    out_receipt->identity_hash = hash ? hash : 1u;
    out_receipt->valid = 1;
    return 1;
}

int dm2_v1_boot_g1_static_weapon_selector(
    const DM2_V1_BootProfile *profile, const DM2_V1_G1DirectWeaponRoot *root,
    DM2_V1_G1StaticObjectMaterialSelector *out_selector)
{
    const DM2_V1_BootGraphicsDat *gfx;
    uint16_t offset = 0;
    if (!profile || !profile->graphics_dat || !root) return 0;
    gfx = (const DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    /* SKWIN/SkWinCore.cpp DRAW_ITEM (tt == 0) reads the record's dtImageOffset
     * only at the default item index 0xFE, and QUERY_GDAT_ENTRY_DATA_INDEX
     * returns 0 when the entry is absent — the draw continues without an
     * offset.  A proven-absent entry therefore binds offset 0 instead of
     * blocking the weapon; the per-type offset entries are inventory-icon
     * material that the floor DRAW_ITEM route never consumes. */
    if (!dm2_v1_asset_load_image_offset(&gfx->loader, 0x10, 0xfe, 0u, &offset))
        offset = 0;
    return dm2_v1_g1_static_object_material_selector(root, offset, out_selector);
}

int dm2_v1_boot_g1_static_container_selector(
    const DM2_V1_BootProfile *profile, const DM2_V1_G1DirectContainerRoot *root,
    DM2_V1_G1StaticObjectMaterialSelector *out_selector)
{
    const DM2_V1_BootGraphicsDat *gfx;
    uint16_t offset = 0;
    uint8_t field;
    if (!profile || !profile->graphics_dat || !root) return 0;
    gfx = (const DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    field = root->opened ? 4u : 0u;
    /* Same DRAW_ITEM dtImageOffset rule as the weapon selector: default item
     * index 0xFE, proven-absent binds offset 0. */
    if (!dm2_v1_asset_load_image_offset(&gfx->loader, 0x14, 0xfe, field,
                                        &offset))
        offset = 0;
    return dm2_v1_g1_static_container_material_selector(root, offset, out_selector);
}

static int dm2_v1_boot_dialogue_text_width(const uint8_t *text, size_t size)
{
    size_t count = 0u;
    if (!text || size == 0u) return 0;
    while (count < size && text[count] && count < 80u) ++count;
    return count > 0u ? (int)count * 3 : 0;
}

int dm2_v1_boot_interface_hud_layout(DM2_V1_BootProfile *profile,
                                     DM2_V1_InterfaceHudLayout *out_layout)
{
    DM2_V1_BootGraphicsDat *gfx;
    const uint8_t *raw;
    size_t raw_size = 0u;
    uint32_t hash = 2166136261u;
    if (!out_layout) return 0;
    memset(out_layout, 0, sizeof(*out_layout));
    if (!profile || !profile->graphics_dat) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    raw = dm2_v1_asset_load_typed_sized(&gfx->loader, 1, 0,
        DM2_GDAT_ENTRY_TYPE_RAW4, 0, &raw_size);
    if (!raw || raw_size < 4u) return 0;
    for (size_t i = 0; i < raw_size; ++i) hash = dm2_v1_boot_packaged_capture_hash_step(hash, raw[i]);
    for (uint16_t slot = 0; slot < DM2_V1_INTERFACE_HUD_CHAMPION_COUNT; ++slot) {
        if (dm2_v1_boot_expand_hud_rect(raw, raw_size, (uint16_t)(173u + slot), &out_layout->portrait[slot]))
            out_layout->portrait_valid_mask |= (uint8_t)(1u << slot);
        if (dm2_v1_boot_expand_hud_rect(raw, raw_size, (uint16_t)(165u + slot), &out_layout->name[slot]))
            out_layout->name_valid_mask |= (uint8_t)(1u << slot);
        /* _098d_1208 addresses the three status columns in separate four-slot
         * runs.  RECT_185..188 are the large champion-status wells, whereas
         * the HP/stamina/mana fill strips are RECT_193..196, RECT_197..200,
         * and RECT_201..204 respectively.  Keeping the table's slot stride
         * here is essential: treating 185..204 as a contiguous 3x4 matrix
         * reaches absent RECT_189..192 in the authentic DOS GDAT and makes a
         * source-complete HUD falsely unavailable. */
        for (uint16_t stat = 0; stat < 3u; ++stat)
            if (dm2_v1_boot_expand_hud_rect(raw, raw_size,
                                             (uint16_t)(193u + slot + stat * 4u),
                                             &out_layout->status[slot][stat]))
                out_layout->status_valid_mask[slot] |= (uint8_t)(1u << stat);
    }
    out_layout->table_hash = hash;
    out_layout->valid = out_layout->portrait_valid_mask != 0u ||
        out_layout->name_valid_mask != 0u;
    return out_layout->valid;
}

/* SKWIN/SkWinCore.cpp:12866-12880 DRAW_CHAMPION_PICTURE passes the
 * decoded image dimensions to QUERY_BLIT_RECT (see 6901-6926).
 * RAW4 positions are already in screen pixels after that query. */
int dm2_v1_boot_hud_portrait_rect(
    const DM2_V1_BootProfile *profile, int slot, int hero_type,
    DM2_V1_InterfaceRect *out_rect)
{
    DM2_V1_GdatImageMetadata metadata;
    const DM2_V1_AssetLoader *loader;
    int16_t source_x = 0, source_y = 0;
    if (out_rect) memset(out_rect, 0, sizeof(*out_rect));
    if (!out_rect || slot < 0 || slot >= 4 || hero_type < 0 ||
        hero_type > 255 || !(loader = dm2_v1_boot_asset_loader(profile)))
        return 0;
    /* SKW_DRAW_ICON_PICT_ENTRY resolves missing images through the original
     * generic 15/FE/FE image, also used by the HUD command builder.
     * QUERY_BLIT_RECT must use the resolved image dimensions. */
    if (!dm2_v1_asset_load_image_metadata(loader, DM2_GDAT_CATEGORY_CHAMPIONS,
                                           hero_type, 0, &metadata) &&
        !dm2_v1_asset_load_image_metadata(loader, 0x15, 0xfe, 0xfe, &metadata))
        return 0;
    if (!dm2_v1_boot_query_blit_rect_details(profile, (uint16_t)(173 + slot),
            metadata.width, metadata.height, out_rect, &source_x, &source_y))
        return 0;
    /* QUERY_BLIT_RECT may crop the generic portrait to the slot. */
    return source_x >= 0 && source_y >= 0 &&
        source_x + out_rect->w <= metadata.width &&
        source_y + out_rect->h <= metadata.height &&
        out_rect->w > 0 && out_rect->h > 0 && out_rect->x >= 0 && out_rect->y >= 0 &&
        out_rect->x + out_rect->w <= DM2_VP_WIDTH &&
        out_rect->y + out_rect->h <= DM2_VP_HEIGHT;
}

int dm2_v1_boot_interface_hud_portrait_destinations(
    DM2_V1_BootProfile *profile,
    DM2_V1_InterfaceRect out_portraits[DM2_V1_INTERFACE_HUD_CHAMPION_COUNT],
    uint32_t *out_table_hash)
{
    DM2_V1_BootGraphicsDat *gfx;
    const uint8_t *raw;
    size_t raw_size = 0u;
    uint32_t hash = 2166136261u;
    uint16_t slot;

    if (!out_portraits || !out_table_hash || !profile || !profile->graphics_dat) {
        return 0;
    }
    memset(out_portraits, 0,
           sizeof(DM2_V1_InterfaceRect) * DM2_V1_INTERFACE_HUD_CHAMPION_COUNT);
    *out_table_hash = 0u;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    raw = dm2_v1_asset_load_typed_sized(&gfx->loader, 1, 0,
        DM2_GDAT_ENTRY_TYPE_RAW4, 0, &raw_size);
    if (!raw || raw_size < 4u) return 0;
    for (size_t i = 0; i < raw_size; ++i) {
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, raw[i]);
    }
    for (slot = 0; slot < DM2_V1_INTERFACE_HUD_CHAMPION_COUNT; ++slot) {
        if (!dm2_v1_boot_expand_hud_rect(raw, raw_size,
                                         (uint16_t)(173u + slot),
                                         &out_portraits[slot])) {
            memset(out_portraits, 0, sizeof(DM2_V1_InterfaceRect) *
                   DM2_V1_INTERFACE_HUD_CHAMPION_COUNT);
            return 0;
        }
    }
    *out_table_hash = hash ? hash : 1u;
    return 1;
}

int dm2_v1_boot_dialogue_box_host_command(
    DM2_V1_BootProfile *profile,
    DM2_V1_DialogueBoxHostCommand *out_command)
{
    DM2_V1_BootGraphicsDat *gfx;
    const uint8_t *raw;
    size_t raw_size = 0u;
    uint32_t hash = 2166136261u;

    if (!out_command) return 0;
    memset(out_command, 0, sizeof(*out_command));
    if (!profile || !profile->graphics_dat ||
        !dm2_v1_boot_dialogue_box_draw_plan(profile, &out_command->draw)) {
        return 0;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    raw = dm2_v1_asset_load_typed_sized(
        &gfx->loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
        DM2_GDAT_ENTRY_TYPE_RAW4, 0, &raw_size);
    if (!raw || raw_size < 4u ||
        !dm2_v1_boot_expand_hud_rect(
            raw, raw_size, out_command->draw.expanded_rect_index,
            &out_command->rect)) {
        memset(out_command, 0, sizeof(*out_command));
        return 0;
    }

    /* skproject/SKULLWIN/c_dialog.cpp:57-64 expands RECT_453, then blits
     * DIALOG_BOXES/0x81/0 at exactly that origin with its local palette. */
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_command->draw.plan_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_command->rect.x);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_command->rect.y);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_command->rect.w);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_command->rect.h);
    out_command->command_hash = hash ? hash : 1u;
    out_command->valid = 1;
    return 1;
}

int dm2_v1_boot_dialogue_open_panel_host_command(
    DM2_V1_BootProfile *profile,
    DM2_V1_DialogueOpenPanelHostCommand *out_command)
{
    DM2_V1_BootGraphicsDat *gfx;
    const uint8_t *raw;
    const DM2_V1_InterfaceRect *rects[4];
    size_t raw_size = 0u;
    uint32_t hash = 2166136261u;

    if (!out_command) return 0;
    memset(out_command, 0, sizeof(*out_command));
    if (!profile || !profile->graphics_dat) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    if (!dm2_v1_dialogue_open_panel_receipt_with_text_override(
            &gfx->loader, dm2_v1_boot_fmtowns_english_dialogue_text,
            profile, &out_command->draw))
        return 0;
    raw = dm2_v1_asset_load_typed_sized(
        &gfx->loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
        DM2_GDAT_ENTRY_TYPE_RAW4, 0, &raw_size);
    if (!raw || raw_size < 4u ||
        !dm2_v1_boot_expand_hud_rect(raw, raw_size,
            out_command->draw.panel_rect_index, &out_command->panel_rect) ||
        !dm2_v1_boot_query_blit_text_rect(raw, raw_size,
            out_command->draw.version_rect_index,
            dm2_v1_boot_dialogue_text_width(out_command->draw.version_text,
                                             out_command->draw.version_text_size),
            6, &out_command->version_text_rect) ||
        !dm2_v1_boot_query_blit_text_rect(raw, raw_size,
            DM2_V1_DIALOGUE_OPEN_PANEL_PRIMARY_TEXT_RECT,
            dm2_v1_boot_dialogue_text_width(out_command->draw.text[0],
                                             out_command->draw.text_size[0]),
            6, &out_command->primary_text_rect) ||
        !dm2_v1_boot_query_blit_text_rect(raw, raw_size,
            DM2_V1_DIALOGUE_OPEN_PANEL_SECONDARY_TEXT_RECT,
            dm2_v1_boot_dialogue_text_width(out_command->draw.text[1],
                                             out_command->draw.text_size[1]),
            6, &out_command->secondary_text_rect) ||
        !dm2_v1_boot_expand_hud_rect(raw, raw_size,
            out_command->draw.save_list_rect_index,
            &out_command->save_list_rect)) {
        memset(out_command, 0, sizeof(*out_command));
        return 0;
    }

    /* skproject/SKULLWIN/c_dialog.cpp:375-415 consumes the source version
     * string, GDAT button labels, panel image/local palette, and raw4
     * rectangles together. */
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_command->draw.receipt_hash);
    rects[0] = &out_command->panel_rect;
    rects[1] = &out_command->version_text_rect;
    rects[2] = &out_command->primary_text_rect;
    rects[3] = &out_command->secondary_text_rect;
    for (unsigned int i = 0; i < 4u; ++i) {
        hash = dm2_v1_boot_packaged_capture_hash_step(
            hash, (uint32_t)rects[i]->x);
        hash = dm2_v1_boot_packaged_capture_hash_step(
            hash, (uint32_t)rects[i]->y);
        hash = dm2_v1_boot_packaged_capture_hash_step(
            hash, (uint32_t)rects[i]->w);
        hash = dm2_v1_boot_packaged_capture_hash_step(
            hash, (uint32_t)rects[i]->h);
    }
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_command->draw.save_list_rect_index);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_command->save_list_rect.x);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_command->save_list_rect.y);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_command->save_list_rect.w);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_command->save_list_rect.h);
    out_command->command_hash = hash ? hash : 1u;
    out_command->valid = 1;
    return 1;
}

int dm2_v1_boot_dialogue_save_pointer_receipt(
    DM2_V1_BootProfile *profile,
    uint16_t event_rect_index,
    uint16_t event_top_left_index,
    int pointer_y,
    DM2_V1_DialogueSavePointerReceipt *out_receipt)
{
    DM2_V1_BootGraphicsDat *gfx;
    const uint8_t *raw;
    size_t raw_size = 0u;
    DM2_V1_InterfaceRect top_left;
    int row;
    uint32_t hash = 2166136261u;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!profile || !profile->graphics_dat || event_rect_index == 0u ||
        event_top_left_index == 0u) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    raw = dm2_v1_asset_load_typed_sized(
        &gfx->loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
        DM2_GDAT_ENTRY_TYPE_RAW4, 0, &raw_size);
    /* c_dialog.cpp:191-198 and c_savegame.cpp:775-780: expand the event
     * rect, query the source top-left with a 1x1 metric, then clamp the row
     * by the immutable c_gfx_str.cpp strxplus=7 line stride. */
    if (!raw || raw_size < 4u ||
        !dm2_v1_boot_expand_hud_rect(raw, raw_size, event_rect_index,
                                     &out_receipt->event_rect) ||
        !dm2_v1_boot_query_blit_text_rect(raw, raw_size, event_top_left_index,
                                          1, 1, &top_left)) {
        memset(out_receipt, 0, sizeof(*out_receipt));
        return 0;
    }
    if (pointer_y < out_receipt->event_rect.y + top_left.y) {
        memset(out_receipt, 0, sizeof(*out_receipt));
        return 0;
    }
    row = (pointer_y - (out_receipt->event_rect.y + top_left.y)) / 7;
    if (row > 10) row = 10;
    out_receipt->event_rect_index = event_rect_index;
    out_receipt->event_top_left_index = event_top_left_index;
    out_receipt->top_left_x = top_left.x;
    out_receipt->top_left_y = top_left.y;
    out_receipt->row_stride = 7;
    out_receipt->selected_slot = row;
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, event_rect_index);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, event_top_left_index);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
                                                   (uint32_t)out_receipt->event_rect.x);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
                                                   (uint32_t)out_receipt->event_rect.y);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, (uint32_t)top_left.x);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, (uint32_t)top_left.y);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, (uint32_t)pointer_y);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, (uint32_t)row);
    out_receipt->command_hash = hash ? hash : 1u;
    out_receipt->valid = 1;
    return 1;
}

int dm2_v1_boot_startup_menu_pointer_layout(
    DM2_V1_BootProfile *profile,
    DM2_V1_StartupMenuPointerLayout *out_layout)
{
    DM2_V1_BootGraphicsDat *gfx;
    DM2_V1_BootGraphicsDat *owned_gfx = NULL;
    const uint8_t *raw;
    size_t raw_size = 0u;
    uint32_t hash = 2166136261u;

    if (!out_layout) return 0;
    memset(out_layout, 0, sizeof(*out_layout));
    if (!profile) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    if (!gfx) {
        if (profile->graphics_mem && profile->graphics_mem_size > 0) {
            owned_gfx = dm2_v1_boot_graphics_load_from_buffer(
                profile->graphics_mem, profile->graphics_mem_size);
        } else if (profile->graphics_path[0] != '\0') {
            owned_gfx = dm2_v1_boot_graphics_load(profile->graphics_path);
        }
        gfx = owned_gfx;
    }
    if (!gfx) return 0;
    raw = dm2_v1_asset_load_typed_sized(
        &gfx->loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
        DM2_GDAT_ENTRY_TYPE_RAW4, 0, &raw_size);
    if (!raw || raw_size < 4u) {
        dm2_v1_boot_graphics_free(owned_gfx);
        return 0;
    }
    for (size_t i = 0; i < raw_size; ++i) {
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, raw[i]);
    }
    /* skproject skval1.h::_4976_0d9e binds input event 0xD7 to rectangle
     * 0x0197 and event 0xD9 to 0x0199. QUERY_RECT consumes the rectangle id,
     * not the event code; accepting the latter here merely hid the error
     * behind M11's retired fixed-coordinate click matrix. */
    if (!dm2_v1_boot_startup_menu_event_rect(raw, raw_size, 0x0197u,
                                             &out_layout->new_game) ||
        !dm2_v1_boot_startup_menu_event_rect(raw, raw_size, 0x0199u,
                                             &out_layout->resume_game)) {
        dm2_v1_boot_graphics_free(owned_gfx);
        return 0;
    }
    out_layout->table_hash = hash;
    out_layout->valid = 1;
    dm2_v1_boot_graphics_free(owned_gfx);
    return 1;
}

int dm2_v1_boot_startup_menu_aux_pointer_layout(
    DM2_V1_BootProfile *profile,
    DM2_V1_StartupMenuAuxPointerLayout *out_layout)
{
    DM2_V1_BootGraphicsDat *gfx;
    DM2_V1_BootGraphicsDat *owned_gfx = NULL;
    const uint8_t *raw;
    size_t raw_size = 0u;
    uint32_t hash = 2166136261u;

    if (!out_layout) return 0;
    memset(out_layout, 0, sizeof(*out_layout));
    if (!profile) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    if (!gfx && profile->graphics_mem && profile->graphics_mem_size > 0u) {
        owned_gfx = dm2_v1_boot_graphics_load_from_buffer(
            profile->graphics_mem, profile->graphics_mem_size);
        gfx = owned_gfx;
    } else if (!gfx && profile->graphics_path[0] != '\0') {
        owned_gfx = dm2_v1_boot_graphics_load(profile->graphics_path);
        gfx = owned_gfx;
    }
    if (!gfx) return 0;
    raw = dm2_v1_asset_load_typed_sized(&gfx->loader,
        DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0, DM2_GDAT_ENTRY_TYPE_RAW4,
        0, &raw_size);
    if (!raw || raw_size < 4u) goto done;
    for (size_t i = 0u; i < raw_size; ++i) {
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, raw[i]);
    }
    /* SKProject skval1.h _4976_0d9e and c_xrect.cpp::QUERY_RECT: event
     * records name these three installed rectangle ids; decode the mounted
     * RAW4 bytes rather than replaying the PC coordinate constants. */
    if (!dm2_v1_boot_startup_menu_event_rect(raw, raw_size, 0x019bu,
                                             &out_layout->show_credits) ||
        !dm2_v1_boot_startup_menu_event_rect(raw, raw_size, 0x01b2u,
                                             &out_layout->quit_game)) {
        memset(out_layout, 0, sizeof(*out_layout));
        goto done;
    }
    /* The Macintosh title table has the authenticated Credits and Quit
     * rectangles, but not the common PC 0x0002 dismissal rectangle.  The
     * Macintosh event table closes credits on Return/Enter instead; preserve
     * that source boundary instead of borrowing a PC coordinate. */
    if (!dm2_v1_boot_startup_menu_event_rect(raw, raw_size, 0x0002u,
                                             &out_layout->dismiss_credits) &&
        profile->platform != DM2_PLATFORM_MAC_EN) {
        memset(out_layout, 0, sizeof(*out_layout));
        goto done;
    }
    out_layout->table_hash = hash;
    out_layout->valid = 1;
done:
    dm2_v1_boot_graphics_free(owned_gfx);
    return out_layout->valid;
}

int dm2_v1_boot_startup_menu_pointer_hit(
    DM2_V1_BootProfile *profile,
    int x,
    int y,
    DM2_V1_StartupMenuPointerHitReceipt *out_receipt)
{
    DM2_V1_StartupMenuPointerLayout layout;

    if (!dm2_v1_boot_startup_menu_pointer_layout(profile, &layout)) {
        return 0;
    }
    return dm2_v1_boot_startup_menu_pointer_hit_from_layout(
        &layout, x, y, out_receipt);
}

int dm2_v1_boot_startup_menu_pointer_hit_from_layout(
    const DM2_V1_StartupMenuPointerLayout *layout,
    int x,
    int y,
    DM2_V1_StartupMenuPointerHitReceipt *out_receipt)
{
    DM2_V1_StartupMenuPointerHitReceipt candidate;

    if (!out_receipt || !layout || !layout->valid ||
        layout->table_hash == 0u) {
        return 0;
    }
    memset(&candidate, 0, sizeof(candidate));
    candidate.table_hash = layout->table_hash;
    if (dm2_v1_boot_startup_rect_contains(&layout->new_game, x, y)) {
        candidate.target = DM2_V1_STARTUP_POINTER_TARGET_NEW_GAME;
        candidate.rect = layout->new_game;
    } else if (dm2_v1_boot_startup_rect_contains(&layout->resume_game, x, y)) {
        candidate.target = DM2_V1_STARTUP_POINTER_TARGET_RESUME_GAME;
        candidate.rect = layout->resume_game;
    } else {
        return 0;
    }
    candidate.valid = 1;
    *out_receipt = candidate;
    return 1;
}

int dm2_v1_boot_interface_rect14_table(
    DM2_V1_BootProfile *profile,
    const uint8_t **out_rows,
    uint32_t *out_row_count,
    uint32_t *out_hash)
{
    DM2_V1_BootGraphicsDat *gfx;
    const uint8_t *rows;
    size_t byte_count = 0;
    uint32_t hash = 2166136261u;

    if (out_rows) *out_rows = NULL;
    if (out_row_count) *out_row_count = 0u;
    if (out_hash) *out_hash = 0u;
    if (!profile || !profile->graphics_dat || !out_rows ||
        !out_row_count || !out_hash) return 0;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    rows = dm2_v1_asset_load_typed_sized(
        &gfx->loader, DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
        DM2_GDAT_ENTRY_TYPE_RAW7, DM2_GDAT_INTERFACE_RAW_RECT14_TABLE,
        &byte_count);
    if (!rows || byte_count == 0u || byte_count > UINT32_MAX ||
        (byte_count % 14u) != 0u) return 0;
    for (size_t i = 0; i < byte_count; ++i) {
        hash = dm2_v1_boot_packaged_capture_hash_step(hash, rows[i]);
    }
    *out_rows = rows;
    *out_row_count = (uint32_t)(byte_count / 14u);
    *out_hash = hash;
    return *out_row_count > 0u;
}

int dm2_v1_boot_interface_rect14_host_receipt(
    DM2_V1_BootProfile *profile,
    DM2_V1_InterfaceRect14HostReceipt *out_receipt)
{
    const uint8_t *rows;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!dm2_v1_boot_interface_rect14_table(profile, &rows,
                                             &out_receipt->row_count,
                                             &out_receipt->table_hash) ||
        !rows ||
        !dm2_v1_boot_runtime_interface_rect14_placement_receipt(
            profile,
            &out_receipt->placement_hash,
            &out_receipt->placement_count,
            &out_receipt->rotated_cell_mask,
            &out_receipt->max_stretched_size)) {
        memset(out_receipt, 0, sizeof(*out_receipt));
        return 0;
    }
    /* skproject/SKWIN/SkWinCore.cpp LOAD_GDAT_INTERFACE_00_0A supplies the
     * 14-byte rows; the host receives only its bounded placement proof. */
    out_receipt->valid = 1;
    return 1;
}

int dm2_v1_boot_load_gdat_interface_00_0a_receipt(
    DM2_V1_BootProfile *profile,
    DM2_V1_LoadGdatInterface000AReceipt *out_receipt)
{
    DM2_V1_InterfaceRect14HostReceipt host;
    uint32_t hash = 0x4c303041u;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!dm2_v1_boot_interface_rect14_host_receipt(profile, &host) ||
        !host.valid || host.row_count == 0u || host.table_hash == 0u ||
        host.placement_hash == 0u ||
        host.placement_count < host.row_count ||
        host.rotated_cell_mask == 0u ||
        host.max_stretched_size == 0u) {
        return 0;
    }

    out_receipt->valid = 1;
    out_receipt->host_receipt_consumed = 1;
    out_receipt->table_hash = host.table_hash;
    out_receipt->row_count = host.row_count;
    out_receipt->stride = 14u;
    out_receipt->byte_count = host.row_count * 14u;
    out_receipt->placement_hash = host.placement_hash;
    out_receipt->placement_count = host.placement_count;
    out_receipt->rotated_cell_mask = host.rotated_cell_mask;
    out_receipt->max_stretched_size = host.max_stretched_size;
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, host.table_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, host.row_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, host.placement_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash, host.placement_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
                                                  host.rotated_cell_mask);
    hash = dm2_v1_boot_packaged_capture_hash_step(hash,
                                                  host.max_stretched_size);
    out_receipt->receipt_hash = hash ? hash : 1u;
    return 1;
}

static int dm2_v1_boot_runtime_decoded_gdat_hud_probe(
    DM2_V1_BootProfile *profile,
    int *out_portrait_count,
    uint32_t *out_portrait_hash,
    uint32_t *out_portrait_pixel_count,
    uint32_t *out_core_hash,
    uint32_t *out_core_pixel_count,
    int *out_interface_count)
{
    struct TypedEntry { int category; int index; int type; int field; };
    static const struct TypedEntry k_interface_entries[] = {
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
          DM2_GDAT_ENTRY_TYPE_PAL_IRGB, DM2_GDAT_INTERFACE_PALETTE_FIELD },
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
          DM2_GDAT_ENTRY_TYPE_PAL_16, DM2_GDAT_INTERFACE_PALETTE_FIELD },
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
          DM2_GDAT_ENTRY_TYPE_RAW7, DM2_GDAT_INTERFACE_RAW_LAYOUT_TABLE },
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
          DM2_GDAT_ENTRY_TYPE_RAW7, DM2_GDAT_INTERFACE_RAW_ACTION_TABLE },
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
          DM2_GDAT_ENTRY_TYPE_RAW6, 0x00 }
    };
    static const struct TypedEntry k_amiga_interface_entries[] = {
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
          DM2_GDAT_ENTRY_TYPE_PAL_IRGB, 0x00 },
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
          DM2_GDAT_ENTRY_TYPE_RAW7, DM2_GDAT_INTERFACE_RAW_LAYOUT_TABLE },
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
          DM2_GDAT_ENTRY_TYPE_RAW7, DM2_GDAT_INTERFACE_RAW_ACTION_TABLE },
        { DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
          DM2_GDAT_ENTRY_TYPE_RAW6, 0x00 }
    };
    const struct TypedEntry *interface_entries = k_interface_entries;
    size_t interface_entry_count = sizeof(k_interface_entries) /
        sizeof(k_interface_entries[0]);
    int portrait_index;
    int portrait_count = 0;
    int interface_count = 0;
    uint32_t portrait_hash = 0x32485044u;
    uint32_t portrait_pixels = 0u;
    uint32_t core_hash = 0x32484344u;
    uint32_t core_pixels = 0u;

    if (out_portrait_count) *out_portrait_count = 0;
    if (out_portrait_hash) *out_portrait_hash = 0u;
    if (out_portrait_pixel_count) *out_portrait_pixel_count = 0u;
    if (out_core_hash) *out_core_hash = 0u;
    if (out_core_pixel_count) *out_core_pixel_count = 0u;
    if (out_interface_count) *out_interface_count = 0;
    if (!profile || !out_portrait_count || !out_portrait_hash ||
        !out_portrait_pixel_count || !out_core_hash ||
        !out_core_pixel_count || !out_interface_count) {
        return 0;
    }
    if (profile->platform == DM2_PLATFORM_AMIGA_EN) {
        interface_entries = k_amiga_interface_entries;
        interface_entry_count = sizeof(k_amiga_interface_entries) /
            sizeof(k_amiga_interface_entries[0]);
    }

    /* skproject/SKWIN DRAW_CHAMPION_PICTURE consumes decoded CHAMPIONS
     * GDAT images in the right HUD. Hash decoded pixels too, so a startup
     * HUD bridge cannot pass with raw bytes alone. */
    for (portrait_index = 0;
         portrait_index < DM2_GDAT_HUD_PORTRAIT_CACHE_LIMIT;
         ++portrait_index) {
        if (dm2_v1_boot_runtime_decoded_gdat_hash_add(
                profile,
                DM2_GDAT_CATEGORY_CHAMPIONS,
                portrait_index,
                DM2_V1_VIEWPORT_GFX_HUD_PORTRAIT_FIELD,
                &portrait_hash,
                &portrait_pixels)) {
            ++portrait_count;
        }
    }
    for (size_t i = 0; i < interface_entry_count; ++i) {
        if (dm2_v1_boot_runtime_typed_raw_gdat_hash_add(
                profile,
                interface_entries[i].category,
                interface_entries[i].index,
                interface_entries[i].type,
                interface_entries[i].field,
                &core_hash,
                &core_pixels)) {
            ++interface_count;
        }
    }
    if (interface_count < 4 ||
        !dm2_v1_boot_runtime_decoded_gdat_hash_add(
            profile,
            DM2_GDAT_CATEGORY_GRAPHICSSET,
            0,
            DM2_GDAT_GFXSET_FLOOR,
            &core_hash,
            &core_pixels) ||
        !dm2_v1_boot_runtime_decoded_gdat_hash_add(
            profile,
            DM2_GDAT_CATEGORY_GRAPHICSSET,
            0,
            DM2_GDAT_GFXSET_CEIL,
            &core_hash,
            &core_pixels)) {
        return 0;
    }

    *out_portrait_count = portrait_count;
    *out_portrait_hash = portrait_hash;
    *out_portrait_pixel_count = portrait_pixels;
    *out_core_hash = core_hash;
    *out_core_pixel_count = core_pixels;
    *out_interface_count = interface_count;
    return portrait_count >= 4 &&
           portrait_hash != 0u &&
           portrait_pixels > 0u &&
           core_hash != 0u &&
           core_pixels > 0u;
}

int dm2_v1_boot_startup_real_visual_capture_receipt_from_runtime_state(
    DM2_V1_BootProfile *profile,
    int startup_menu_active,
    const char *startup_save_root,
    int resume_available,
    unsigned int slot_mask,
    int selected_row,
    int title_animation_tick,
    DM2_V1_BootStartupRealVisualCaptureReceipt *out_receipt)
{
    DM2_V1_BootRuntimeStartupSnapshot snapshot;
    DM2_V1_BootStartupViewModel view_model;
    DM2_V1_BootStartupPackagedFullStartReceipt package;
    DM2_V1_BootStartupPackagedConsumerReceipt consumer;
    DM2_V1_BootStartupHostFrameReceipt host_frame;
    DM2_V1_BootStartupRenderOwnershipReceipt ownership;
    uint8_t *title_pixels = NULL;
    uint8_t *menu_pixels = NULL;
    int title_w = 0;
    int title_h = 0;
    int title_stride = 0;
    int menu_w = 0;
    int menu_h = 0;
    int menu_stride = 0;
    uint32_t hash = 0x32475643u;
    int i;

    dm2_v1_boot_startup_real_visual_capture_receipt_init(out_receipt);
    if (!profile || !out_receipt) {
        return 0;
    }

    memset(&snapshot, 0, sizeof(snapshot));
    snapshot.profile = profile;
    snapshot.startup_menu_active = startup_menu_active;
    snapshot.startup_save_root = startup_save_root;
    snapshot.resume_available = resume_available;
    snapshot.slot_mask = slot_mask;
    snapshot.selected_row = selected_row;

    if (!dm2_v1_boot_startup_view_model_receipt_from_snapshot_tick(
            &snapshot,
            title_animation_tick,
            &view_model) ||
        !dm2_v1_boot_startup_packaged_full_start_receipt_from_host_view(
            &view_model.host_view_receipt,
            &package) ||
        !dm2_v1_boot_startup_packaged_consumer_receipt_from_full_start(
            &package,
            &consumer) ||
        !dm2_v1_boot_startup_host_frame_receipt_from_consumer(
            &consumer,
            &host_frame) ||
        !dm2_v1_boot_startup_render_ownership_from_view_model(
            &snapshot,
            &view_model,
            &ownership)) {
        return 0;
    }

    out_receipt->profile_ready = profile->assets_verified ? 1 : 0;
    out_receipt->graphics_dat_ready = profile->graphics_dat ? 1 : 0;
    out_receipt->packaged_full_start_valid = package.valid;
    out_receipt->packaged_consumer_valid = consumer.valid;
    out_receipt->host_frame_valid = host_frame.valid;
    out_receipt->render_ownership_valid = ownership.valid;
    out_receipt->real_visual_capture_consumes_package =
        package.valid &&
        consumer.packaged_full_start_valid &&
        consumer.packaged_full_start_hash == package.packaged_full_start_hash;
    out_receipt->real_visual_capture_consumes_host_frame =
        host_frame.valid &&
        host_frame.consume_startup_package &&
        host_frame.packaged_full_start_hash == package.packaged_full_start_hash;
    out_receipt->packaged_status_consumed =
        consumer.status_scope == package.status_scope &&
        consumer.status == package.status &&
        host_frame.status_scope == package.status_scope &&
        host_frame.status == package.status;
    out_receipt->packaged_startup_phase_consumed =
        consumer.phase &&
        host_frame.phase &&
        strcmp(consumer.phase, "dm2-startup-menu") == 0 &&
        strcmp(host_frame.phase, consumer.phase) == 0 &&
        host_frame.render_startup_title &&
        host_frame.render_startup_menu;
    out_receipt->packaged_hud_suppression_consumed =
        host_frame.suppress_game_hud &&
        !host_frame.present_first_hud_frame &&
        consumer.startup_hud_runtime_ready &&
        (!consumer.full_start_real_asset_ready ||
         consumer.startup_hud_raw_gdat_capture_ready) &&
        consumer.startup_draw_hud_handoff_ready;
    out_receipt->packaged_full_start_hash = package.packaged_full_start_hash;
    out_receipt->packaged_consumer_hash = consumer.packaged_full_start_hash;
    out_receipt->phase = host_frame.phase;
    out_receipt->animation = host_frame.animation;
    out_receipt->real_gdat_title_asset_required = 1;
    out_receipt->real_gdat_menu_asset_required = 1;
    out_receipt->title_gdat_category = package.title_gdat_category;
    out_receipt->title_gdat_index = package.title_gdat_index;
    out_receipt->title_gdat_field = package.title_gdat_field;
    out_receipt->menu_gdat_category =
        view_model.view_receipt.render.menu_gdat_category;
    out_receipt->menu_gdat_index =
        view_model.view_receipt.render.menu_gdat_index;
    out_receipt->menu_gdat_field =
        view_model.view_receipt.render.menu_gdat_field;
    out_receipt->skproject_title_query_ready =
        view_model.view_receipt.render.skproject_title_query_ready;
    out_receipt->skproject_menu_query_ready =
        view_model.view_receipt.render.skproject_menu_query_ready;
    out_receipt->skproject_title_category =
        view_model.view_receipt.render.skproject_title_category;
    out_receipt->skproject_title_index =
        view_model.view_receipt.render.skproject_title_index;
    out_receipt->skproject_credit_screen_field =
        view_model.view_receipt.render.skproject_credit_screen_field;
    out_receipt->skproject_menu_screen_field =
        view_model.view_receipt.render.skproject_menu_screen_field;
    out_receipt->menu_capture_ready = package.menu_capture_ready;
    out_receipt->menu_command_count = view_model.command_count;
    out_receipt->menu_row_count = package.menu_row_count;
    out_receipt->selected_highlight_count =
        package.selected_highlight_count;
    out_receipt->resume_menu_ready =
        view_model.view_receipt.render.resume_menu_ready;
    out_receipt->save_slot_menu_ready =
        view_model.view_receipt.render.save_slot_menu_ready;
    out_receipt->new_game_menu_ready =
        view_model.view_receipt.render.new_game_menu_ready;
    out_receipt->hud_handoff_capture_ready =
        package.hud_handoff_capture_ready;
    out_receipt->suppress_game_hud = ownership.suppress_game_hud;
    out_receipt->present_first_hud_frame = ownership.present_first_hud_frame;
    out_receipt->exact_title_timing_ready =
        package.exact_title_timing_ready;
    out_receipt->title_animation_tick = package.title_animation_tick;
    out_receipt->title_frame = package.title_frame;
    out_receipt->title_frame_remaining_ticks =
        package.title_frame_remaining_ticks;
    out_receipt->no_fallback_title_blit =
        ownership.fallback_title_blit_used ? 0 : 1;
    out_receipt->status_scope = package.status_scope;
    out_receipt->status = package.status;

    for (i = 0; i < view_model.command_count; ++i) {
        const DM2_V1_StartupDrawCommand *command = &view_model.commands[i];
        if (command->kind == DM2_V1_STARTUP_DRAW_GDAT_IMAGE) {
            ++out_receipt->menu_gdat_command_count;
        } else if (command->kind == DM2_V1_STARTUP_DRAW_FILL_RECT ||
                   command->kind == DM2_V1_STARTUP_DRAW_OUTLINE_RECT) {
            ++out_receipt->menu_rect_command_count;
        } else if (command->kind == DM2_V1_STARTUP_DRAW_TEXT) {
            ++out_receipt->menu_text_command_count;
        }
    }

    out_receipt->menu_raw_screen_route_ready =
        dm2_v1_boot_startup_menu_raw_screen_receipt(
            profile,
            &out_receipt->menu_raw_screen_hash,
            &out_receipt->menu_raw_screen_byte_count);
    if (dm2_v1_boot_gdat_raw_asset_proof(profile,
                                         package.title_gdat_category,
                                         package.title_gdat_index,
                                         package.title_gdat_field,
                                         0x32545257u,
                                         &out_receipt->title_raw_byte_hash,
                                         &out_receipt->title_raw_byte_count)) {
        if (out_receipt->menu_raw_screen_route_ready) {
            out_receipt->menu_raw_byte_hash =
                out_receipt->menu_raw_screen_hash;
            out_receipt->menu_raw_byte_count =
                out_receipt->menu_raw_screen_byte_count;
        } else {
            (void)dm2_v1_boot_gdat_raw_asset_proof(
                profile,
                out_receipt->menu_gdat_category,
                out_receipt->menu_gdat_index,
                out_receipt->menu_gdat_field,
                0x324d5257u,
                &out_receipt->menu_raw_byte_hash,
                &out_receipt->menu_raw_byte_count);
        }
        out_receipt->raw_gdat_capture_ready =
            out_receipt->title_raw_byte_hash != 0u &&
            out_receipt->title_raw_byte_count > 0u &&
            out_receipt->menu_raw_byte_hash != 0u &&
            out_receipt->menu_raw_byte_count > 0u;
    }

    if (dm2_v1_boot_gdat_image_asset_fetch(profile,
                                           package.title_gdat_category,
                                           package.title_gdat_index,
                                           package.title_gdat_field,
                                           &title_pixels,
                                           &title_w,
                                           &title_h,
                                           &title_stride) == 0 &&
        title_pixels &&
        title_w == 320 &&
        title_h == 200 &&
        title_stride >= title_w) {
        size_t row;
        uint32_t pixel_hash = 0x32544954u;
        out_receipt->real_gdat_title_asset_consumed = 1;
        out_receipt->title_gdat_asset_w = title_w;
        out_receipt->title_gdat_asset_h = title_h;
        out_receipt->title_gdat_asset_stride = title_stride;
        out_receipt->title_pixel_count =
            (uint32_t)(title_w * title_h);
        for (row = 0; row < (size_t)title_h; ++row) {
            const uint8_t *src =
                title_pixels + row * (size_t)title_stride;
            int x;
            for (x = 0; x < title_w; ++x) {
                pixel_hash = dm2_v1_boot_packaged_capture_hash_step(
                    pixel_hash,
                    src[x]);
            }
        }
        out_receipt->title_pixel_hash = pixel_hash;
    }
    dm2_v1_boot_gdat_image_asset_free(title_pixels);

    if (out_receipt->menu_raw_screen_route_ready) {
        out_receipt->real_gdat_menu_asset_consumed = 1;
        out_receipt->menu_raw_screen_consumed = 1;
        out_receipt->menu_gdat_asset_w = 320;
        out_receipt->menu_gdat_asset_h = 200;
        out_receipt->menu_gdat_asset_stride = 320;
        out_receipt->menu_pixel_count = 320u * 200u;
        out_receipt->menu_pixel_hash =
            out_receipt->menu_raw_screen_hash;
    } else if (dm2_v1_boot_gdat_image_asset_fetch(profile,
                                                  out_receipt->menu_gdat_category,
                                                  out_receipt->menu_gdat_index,
                                                  out_receipt->menu_gdat_field,
                                                  &menu_pixels,
                                                  &menu_w,
                                                  &menu_h,
                                                  &menu_stride) == 0 &&
               menu_pixels &&
               menu_w == 320 &&
               menu_h == 200 &&
               menu_stride >= menu_w) {
        size_t row;
        uint32_t pixel_hash = 0x324d454eu;
        out_receipt->real_gdat_menu_asset_consumed = 1;
        out_receipt->menu_decoded_image_route_used = 1;
        out_receipt->menu_gdat_asset_w = menu_w;
        out_receipt->menu_gdat_asset_h = menu_h;
        out_receipt->menu_gdat_asset_stride = menu_stride;
        out_receipt->menu_pixel_count = (uint32_t)(menu_w * menu_h);
        for (row = 0; row < (size_t)menu_h; ++row) {
            const uint8_t *src = menu_pixels + row * (size_t)menu_stride;
            int x;
            for (x = 0; x < menu_w; ++x) {
                pixel_hash = dm2_v1_boot_packaged_capture_hash_step(
                    pixel_hash,
                    src[x]);
            }
        }
        out_receipt->menu_pixel_hash = pixel_hash;
    }
    dm2_v1_boot_gdat_image_asset_free(menu_pixels);

    out_receipt->title_capture_ready =
        out_receipt->real_gdat_title_asset_consumed &&
        out_receipt->title_pixel_hash != 0u &&
        out_receipt->title_pixel_count == 64000u;
    out_receipt->full_title_frame_capture_ready =
        out_receipt->title_capture_ready &&
        out_receipt->title_gdat_asset_w == 320 &&
        out_receipt->title_gdat_asset_h == 200 &&
        out_receipt->title_gdat_asset_stride >= 320;
    out_receipt->menu_gdat_capture_ready =
        out_receipt->real_gdat_menu_asset_consumed &&
        out_receipt->menu_pixel_hash != 0u &&
        out_receipt->menu_pixel_count == 64000u &&
        out_receipt->menu_gdat_asset_w == 320 &&
        out_receipt->menu_gdat_asset_h == 200 &&
        out_receipt->menu_gdat_asset_stride >= 320;
    out_receipt->menu_title_composite_capture_ready =
        out_receipt->full_title_frame_capture_ready &&
        out_receipt->menu_gdat_capture_ready &&
        out_receipt->menu_capture_ready &&
        /* skproject SHOW_MENU_SCREEN may consume the complete menu through
         * its verified raw screen instead of emitting Firestaff text/rect
         * commands.  That route has one title image command; accept it only
         * when the raw screen is actually consumed and the later composite
         * receipt proves no synthetic overlay. */
        ((out_receipt->menu_raw_screen_route_ready &&
          out_receipt->menu_raw_screen_consumed &&
          !out_receipt->menu_decoded_image_route_used &&
          out_receipt->menu_gdat_command_count >= 1) ||
         /* This verified PC GDAT uses the decoded IMAGE field when no raw
          * SHOW_MENU_SCREEN record is present.  It is still an original
          * 320x200 menu surface; the composite gate below remains responsible
          * for rejecting any generated text/rect overlay. */
         (!out_receipt->menu_raw_screen_route_ready &&
          out_receipt->menu_decoded_image_route_used &&
          out_receipt->menu_gdat_command_count >= 1));
    out_receipt->exact_selected_highlight_ready =
        out_receipt->selected_highlight_count == 1;
    (void)dm2_v1_boot_startup_composite_capture(profile,
                                                view_model.commands,
                                                view_model.command_count,
                                                out_receipt);
    out_receipt->startup_title_menu_hud_breadth_ready =
        out_receipt->menu_title_composite_capture_ready &&
        out_receipt->full_visual_composite_capture_ready &&
        (!resume_available || out_receipt->resume_menu_ready) &&
        (slot_mask == 0u || out_receipt->save_slot_menu_ready) &&
        out_receipt->new_game_menu_ready &&
        out_receipt->hud_handoff_capture_ready &&
        out_receipt->suppress_game_hud &&
        !out_receipt->present_first_hud_frame;
    out_receipt->title_menu_hud_visual_proof_ready =
        out_receipt->menu_title_composite_capture_ready &&
        out_receipt->full_visual_composite_capture_ready &&
        out_receipt->skproject_title_query_ready &&
        out_receipt->skproject_menu_query_ready &&
        (!out_receipt->menu_raw_screen_route_ready ||
         (out_receipt->menu_raw_screen_consumed &&
          !out_receipt->menu_decoded_image_route_used &&
          out_receipt->real_menu_screen_no_synthetic_overlay_ready)) &&
        out_receipt->hud_suppressed_capture_ready &&
        out_receipt->no_fallback_title_blit;
    (void)dm2_v1_boot_startup_real_visual_breadth_probe(profile,
                                                        &snapshot,
                                                        out_receipt);
    /* SKWINSPX skcore.cpp::SHOW_MENU_SCREEN presents TITLE/0/4 before
     * GAME_LOAD; TITLE/0/1 belongs only to SHOW_CREDITS. There is no source
     * party at this point,
     * so startup proves the HUD handoff/suppression only. Runtime HUD pixels
     * are verified by the post-GAME_LOAD capture path; do not fabricate a
     * four-portrait frame merely to satisfy this title-menu receipt. */
    out_receipt->real_visual_status_consumer_ready =
        out_receipt->real_visual_capture_consumes_package &&
        out_receipt->real_visual_capture_consumes_host_frame &&
        out_receipt->packaged_status_consumed &&
        out_receipt->packaged_startup_phase_consumed &&
        out_receipt->packaged_hud_suppression_consumed &&
        out_receipt->title_menu_hud_visual_proof_ready &&
        out_receipt->real_gdat_capture_breadth_ready;

    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, package.packaged_full_start_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, consumer.packaged_full_start_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, ownership.packaged_full_start_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->title_raw_byte_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->menu_raw_byte_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->title_pixel_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->menu_pixel_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->menu_raw_screen_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->menu_raw_screen_consumed);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->menu_decoded_image_route_used);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->composite_pixel_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->composite_gdat_blit_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->synthetic_menu_overlay_suppressed);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->synthetic_menu_overlay_command_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->real_menu_screen_no_synthetic_overlay_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->hud_suppressed_capture_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->skproject_title_query_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->skproject_menu_screen_field);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->menu_command_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->menu_text_command_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->startup_title_menu_hud_breadth_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->hud_handoff_capture_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->suppress_game_hud);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->real_visual_status_consumer_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->sampled_title_frame_mask);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->sampled_title_unique_pixel_hash_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->sampled_title_pixel_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->sampled_menu_selection_mask);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->sampled_menu_unique_composite_hash_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->sampled_menu_composite_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->sampled_runtime_hud_handoff_capture_ready);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->runtime_hud_direction_mask);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->runtime_hud_sample_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->runtime_hud_min_asset_portrait_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->runtime_hud_min_asset_floor_ceiling_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->runtime_hud_min_asset_wall_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->runtime_hud_raw_portrait_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud_raw_portrait_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud_raw_core_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->runtime_hud_decoded_portrait_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud_decoded_portrait_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud_decoded_core_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud_frame_hash);
    out_receipt->packaged_visual_capture_hash = hash;

    /* skproject/SKWIN startup draws the real title GDAT surface, menu
     * commands, and HUD handoff as one package. This receipt proves that
     * Firestaff consumed real GRAPHICS.DAT pixels instead of accepting the
     * synthetic ownership path alone. */
    out_receipt->valid =
        out_receipt->profile_ready &&
        out_receipt->graphics_dat_ready &&
        out_receipt->packaged_full_start_valid &&
        out_receipt->packaged_consumer_valid &&
        out_receipt->host_frame_valid &&
        out_receipt->render_ownership_valid &&
        out_receipt->real_visual_capture_consumes_package &&
        out_receipt->real_visual_capture_consumes_host_frame &&
        out_receipt->real_visual_status_consumer_ready &&
        out_receipt->real_gdat_capture_breadth_ready &&
        out_receipt->raw_gdat_capture_ready &&
        out_receipt->full_title_frame_capture_ready &&
        out_receipt->menu_title_composite_capture_ready &&
        out_receipt->full_visual_composite_capture_ready &&
        out_receipt->hud_suppressed_capture_ready &&
        out_receipt->title_menu_hud_visual_proof_ready &&
        out_receipt->exact_title_timing_ready &&
        out_receipt->packaged_visual_capture_hash != 0u;
    return out_receipt->valid;
}

int dm2_v1_boot_startup_presentation_receipt_from_runtime_state(
    int startup_menu_active,
    char *out_phase,
    int out_phase_size,
    int *out_startup_active,
    char *out_animation,
    int out_animation_size,
    int *out_animation_active,
    int *out_title_frame,
    int *out_title_frame_max,
    int *out_title_ready)
{
    return dm2_v1_startup_presentation_receipt(
        startup_menu_active,
        out_phase,
        out_phase_size,
        out_startup_active,
        out_animation,
        out_animation_size,
        out_animation_active,
        out_title_frame,
        out_title_frame_max,
        out_title_ready);
}

int dm2_v1_boot_startup_presentation_receipt_from_snapshot(
    const DM2_V1_BootRuntimeStartupSnapshot *snapshot,
    char *out_phase,
    int out_phase_size,
    int *out_startup_active,
    char *out_animation,
    int out_animation_size,
    int *out_animation_active,
    int *out_title_frame,
    int *out_title_frame_max,
    int *out_title_ready)
{
    if (!snapshot) {
        return 0;
    }
    return dm2_v1_boot_startup_presentation_receipt_from_runtime_state(
        snapshot->startup_menu_active,
        out_phase,
        out_phase_size,
        out_startup_active,
        out_animation,
        out_animation_size,
        out_animation_active,
        out_title_frame,
        out_title_frame_max,
        out_title_ready);
}

int dm2_v1_boot_startup_execute_draw_commands(
    const DM2_V1_StartupDrawCommand *commands,
    int command_count,
    const void *executor)
{
    return dm2_v1_startup_execute_draw_commands(
        commands,
        command_count,
        (const DM2_V1_StartupDrawExecutor *)executor);
}

int dm2_v1_boot_startup_execute_save_path_with_host_receipt(
    const char *save_path,
    int (*apply_session)(void *userdata,
                         const DM2_V1_SessionState *session),
    void *apply_userdata,
    DM2_V1_StartupExecution *out_execution,
    void *out_direct_resume_receipt)
{
    return dm2_v1_startup_execute_save_path_with_host_receipt(
        save_path,
        apply_session,
        apply_userdata,
        out_execution,
        (DM2_V1_StartupDirectResumeReceipt *)out_direct_resume_receipt);
}

int dm2_v1_boot_startup_execute_launch_save_path_with_host_receipt(
    DM2_V1_BootStartupLaunch *launch,
    const char *save_path,
    int (*apply_session)(void *userdata,
                         const DM2_V1_SessionState *session),
    void *apply_userdata,
    DM2_V1_StartupExecution *out_execution,
    void *out_direct_resume_receipt)
{
    DM2_V1_StartupDirectResumeReceipt *receipt =
        (DM2_V1_StartupDirectResumeReceipt *)out_direct_resume_receipt;
    if (!launch || !launch->profile || !receipt) {
        return 0;
    }
    if (!dm2_v1_boot_startup_execute_save_path_with_host_receipt(
            save_path,
            apply_session,
            apply_userdata,
            out_execution,
            receipt)) {
        return 0;
    }
    if (receipt->save_root_valid) {
        dm2_v1_boot_set_save_root(launch->profile, receipt->save_root);
    }
    return 1;
}

static void dm2_v1_boot_runtime_receipt_clear(
    DM2_V1_BootRuntimeReceipt *receipt)
{
    if (receipt) {
        memset(receipt, 0, sizeof(*receipt));
        receipt->operation_result = -1;
    }
}

static int dm2_v1_boot_has_live_source_session(
    const DM2_V1_BootProfile *profile)
{
    /* A mounted File_header proves source bytes and map geometry, not the
     * mutable GAME_LOAD graph.  SKProject's GAME_LOAD restores c_hero,
     * record links and timers as one transaction before entering gameplay.
     * Do not let any public runtime mutator create a parallel host session. */
    return profile && profile->source_game_load_session_ready &&
           profile->dm2_state && profile->dungeon_data;
}

int dm2_v1_boot_runtime_capture(DM2_V1_BootProfile *profile,
                                DM2_V1_BootRuntimeReceipt *out_receipt)
{
    DM2_V1_GameState *game;
    dm2_v1_boot_runtime_receipt_clear(out_receipt);
    if (!profile || !profile->dm2_state || !out_receipt) {
        return 0;
    }
    game = (DM2_V1_GameState *)profile->dm2_state;
    out_receipt->runtime_ready = 1;
    out_receipt->current_level = game->current_level;
    out_receipt->outdoor = dm2_v1_dungeon_is_outdoor(
        (const DM2_V1_DungeonData *)profile->dungeon_data,
        game->current_level);
    out_receipt->party_x = dm2_v1_runtime_get_party_x();
    out_receipt->party_y = dm2_v1_runtime_get_party_y();
    out_receipt->party_dir = dm2_v1_runtime_get_party_dir();
    out_receipt->tick_count = dm2_v1_runtime_get_tick_count();
    out_receipt->leader_hand_object = dm2_v1_runtime_get_leader_hand_object();
    return 1;
}

int dm2_v1_boot_runtime_tick(DM2_V1_BootProfile *profile,
                             DM2_V1_BootRuntimeReceipt *out_receipt)
{
    if (!dm2_v1_boot_has_live_source_session(profile)) {
        dm2_v1_boot_runtime_receipt_clear(out_receipt);
        return 0;
    }
    dm2_v1_runtime_tick();
    if (!dm2_v1_boot_runtime_capture(profile, out_receipt)) {
        return 0;
    }
    if (out_receipt) {
        out_receipt->operation_result = 0;
    }
    return 1;
}

int dm2_v1_boot_runtime_turn(DM2_V1_BootProfile *profile,
                             int delta,
                             DM2_V1_BootRuntimeReceipt *out_receipt)
{
    int result;
    if (!dm2_v1_boot_has_live_source_session(profile)) {
        dm2_v1_boot_runtime_receipt_clear(out_receipt);
        return 0;
    }
    result = delta == 0 ? 0 : dm2_v1_runtime_press_step(delta < 0 ? -1 : 4);
    (void)dm2_v1_boot_runtime_capture(profile, out_receipt);
    if (out_receipt) {
        out_receipt->operation_result = result;
    }
    return result == 0;
}

int dm2_v1_boot_runtime_move(DM2_V1_BootProfile *profile,
                             int direction,
                             DM2_V1_BootRuntimeReceipt *out_receipt)
{
    int result;
    if (!dm2_v1_boot_has_live_source_session(profile)) {
        dm2_v1_boot_runtime_receipt_clear(out_receipt);
        return 0;
    }
    /* skmove.cpp PERFORM_MOVE: walking backwards or sideways leaves
     * glbPlayerDir alone. */
    result = dm2_v1_runtime_press_step(
        (direction - dm2_v1_runtime_get_party_dir()) & 3);
    (void)dm2_v1_boot_runtime_capture(profile, out_receipt);
    if (out_receipt) {
        out_receipt->operation_result = result;
    }
    return 1;
}

static void dm2_v1_boot_runtime_action_receipt_clear(
    DM2_V1_BootRuntimeActionReceipt *receipt)
{
    if (receipt) {
        memset(receipt, 0, sizeof(*receipt));
        receipt->action_kind = DM2_V1_BOOT_ACTION_NO_TARGET;
        receipt->target_square = -1;
        receipt->status_scope = "ACTION";
    }
}

int dm2_v1_boot_runtime_action_front_cell(
    DM2_V1_BootProfile *profile,
    int direction,
    DM2_V1_BootRuntimeActionReceipt *out_receipt)
{
    DM2_V1_GameState *game;
    DM2_V1_BootRuntimeReceipt runtime;
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    int dir = direction & 3;
    int level;
    int fx;
    int fy;
    int square;

    dm2_v1_boot_runtime_action_receipt_clear(out_receipt);
    if (!dm2_v1_boot_has_live_source_session(profile) || !out_receipt) {
        return 0;
    }
    game = (DM2_V1_GameState *)profile->dm2_state;
    if (!dm2_v1_boot_runtime_capture(profile, &runtime)) {
        return 0;
    }
    level = game->current_level;
    fx = runtime.party_x + dx[dir];
    fy = runtime.party_y + dy[dir];
    square = dm2_v1_runtime_get_square_type(level, fx, fy);

    out_receipt->runtime = runtime;
    out_receipt->target_level = level;
    out_receipt->target_x = fx;
    out_receipt->target_y = fy;
    out_receipt->target_square = square;
    out_receipt->status_scope = "ACTION";

    if (dm2_v1_runtime_enter_shop(level, fx, fy) == 0) {
        out_receipt->action_kind = DM2_V1_BOOT_ACTION_SHOP;
        out_receipt->reset_shop_selection = 1;
    } else if (square >= 0) {
        if (square == 4 &&
            dm2_v1_runtime_door_action(level, fx, fy, dir, 0) == 0) {
            out_receipt->action_kind = DM2_V1_BOOT_ACTION_DOOR;
        } else if (dm2_v1_runtime_invoke_square_actuators(level, fx, fy) > 0) {
            out_receipt->action_kind = DM2_V1_BOOT_ACTION_ACTUATOR;
        } else {
            out_receipt->action_kind = DM2_V1_BOOT_ACTION_NO_ACTION;
        }
    } else {
        out_receipt->action_kind = DM2_V1_BOOT_ACTION_NO_TARGET;
    }
    (void)dm2_v1_boot_runtime_capture(profile, &out_receipt->runtime);
    return 1;
}

static void dm2_v1_boot_runtime_inventory_receipt_clear(
    DM2_V1_BootRuntimeInventoryReceipt *receipt)
{
    if (receipt) {
        memset(receipt, 0, sizeof(*receipt));
        receipt->champion_index = -1;
        receipt->champion_slot = -1;
        receipt->status_scope = "INVENTORY";
    }
}

int dm2_v1_boot_runtime_swap_inventory_slot(
    DM2_V1_BootProfile *profile,
    int champion_index,
    int champion_slot,
    DM2_V1_BootRuntimeInventoryReceipt *out_receipt)
{
    uint32_t slot_object;
    uint32_t leader_object;
    uint32_t slot_after;
    uint32_t leader_after;
    uint32_t expected_slot_after;
    dm2_v1_boot_runtime_inventory_receipt_clear(out_receipt);
    if (!profile || !out_receipt ||
        champion_index < 0 || champion_index >= 4 ||
        champion_slot < 0 || champion_slot >= 30) {
        return 0;
    }
    if (!dm2_v1_boot_has_live_source_session(profile)) {
        return 0;
    }
    out_receipt->champion_index = champion_index;
    out_receipt->champion_slot = champion_slot;
    /* c_gui_vp.cpp routes an item click through the source leader-hand
     * possession and c_hero::item links.  Both runtime setters validate
     * non-empty handles against the admitted GAME_LOAD DB pool, so this
     * operation cannot create a host-only object or cross a partial session
     * boundary. */
    slot_object = dm2_v1_runtime_get_champion_inventory_object(
        (uint8_t)champion_index, (uint8_t)champion_slot);
    leader_object = dm2_v1_runtime_get_leader_hand_object();
    out_receipt->slot_object_before = slot_object;
    out_receipt->leader_hand_before = leader_object;
    if (dm2_v1_runtime_set_champion_inventory_object(
            (uint8_t)champion_index, (uint8_t)champion_slot,
            leader_object) != 0 ||
        dm2_v1_runtime_set_cursor_hand_object(slot_object) != 0) {
        /* The first write is source-validated, but keep the transaction
         * recoverable if a future owner tightens the second validation. */
        (void)dm2_v1_runtime_set_champion_inventory_object(
            (uint8_t)champion_index, (uint8_t)champion_slot, slot_object);
        (void)dm2_v1_runtime_set_cursor_hand_object(leader_object);
        (void)dm2_v1_boot_runtime_capture(profile, &out_receipt->runtime);
        return 0;
    }
    slot_after = dm2_v1_runtime_get_champion_inventory_object(
        (uint8_t)champion_index, (uint8_t)champion_slot);
    leader_after = dm2_v1_runtime_get_leader_hand_object();
    expected_slot_after = leader_object == 0xffffu ? 0u : leader_object;
    if (slot_after != expected_slot_after || leader_after != slot_object) {
        (void)dm2_v1_runtime_set_champion_inventory_object(
            (uint8_t)champion_index, (uint8_t)champion_slot, slot_object);
        (void)dm2_v1_runtime_set_cursor_hand_object(leader_object);
        (void)dm2_v1_boot_runtime_capture(profile, &out_receipt->runtime);
        return 0;
    }
    out_receipt->slot_object_after = slot_after;
    out_receipt->leader_hand_after = leader_after;
    out_receipt->status = "SOURCE INVENTORY SWAP";
    (void)dm2_v1_boot_runtime_capture(profile, &out_receipt->runtime);
    return 1;
}

static void dm2_v1_boot_runtime_render_receipt_clear(
    DM2_V1_BootRuntimeRenderReceipt *receipt)
{
    if (receipt) {
        memset(receipt, 0, sizeof(*receipt));
        receipt->render_result = -1;
    }
}

static uint32_t dm2_v1_boot_runtime_hud_hash_frame(const uint8_t *framebuffer,
                                                   int stride,
                                                   int width,
                                                   int height)
{
    uint32_t hash = 0x32485544u;
    int y;
    if (!framebuffer || stride <= 0 || width <= 0 || height <= 0) {
        return 0u;
    }
    for (y = 0; y < height; ++y) {
        int x;
        const uint8_t *row = framebuffer + (size_t)y * (size_t)stride;
        for (x = 0; x < width; ++x) {
            hash = dm2_v1_boot_packaged_capture_hash_step(hash, row[x]);
        }
    }
    return hash;
}

int dm2_v1_boot_runtime_render_frame(
    DM2_V1_BootProfile *profile,
    uint8_t *framebuffer,
    int fb_stride,
    int view_w,
    int view_h,
    DM2_V1_BootRuntimeRenderCallback v2_render,
    void *v2_userdata,
    DM2_V1_BootRuntimeRenderReceipt *out_receipt)
{
    DM2_V1_BootRuntimeReceipt runtime;
    DM2_V1_RuntimeFrameOwnershipReceipt frame_ownership;
    DM2_V1_ViewportM11FrameReceipt m11_frame;
    DM2_V1_RuntimeRawSaveHandoffReceipt raw_sksave_handoff;
    int rendered = -1;
    dm2_v1_boot_runtime_render_receipt_clear(out_receipt);
    if (!profile || !profile->dm2_state || !framebuffer) {
        return 0;
    }
    if (!dm2_v1_boot_runtime_capture(profile, &runtime)) {
        return 0;
    }
    if (out_receipt) {
        out_receipt->runtime = runtime;
        out_receipt->startup_title_ready = 1;
        out_receipt->startup_profile_verified =
            profile->assets_verified ? 1 : 0;
        out_receipt->startup_hud_runtime_ready = 1;
    }
    if (v2_render) {
        if (out_receipt) {
            out_receipt->v2_attempted = 1;
        }
        rendered = v2_render(runtime.party_dir,
                             runtime.party_x,
                             runtime.party_y,
                             framebuffer,
                             fb_stride,
                             view_w,
                             view_h,
                             v2_userdata);
        if (out_receipt && rendered == 0) {
            out_receipt->v2_succeeded = 1;
        }
    }
    if (rendered != 0) {
        if (out_receipt) {
            out_receipt->v1_attempted = 1;
        }
        rendered = dm2_v1_runtime_render_frame(runtime.party_dir,
                                               runtime.party_x,
                                               runtime.party_y,
                                               framebuffer,
                                               fb_stride,
                                               view_w,
                                               view_h);
        if (out_receipt && rendered == 0) {
            out_receipt->v1_succeeded = 1;
        }
    }
    /* Keep the ownership decision for the exact frame this API presented.
     * The later raw/decoded HUD probes render independent sample frames and
     * must not replace this frame's no-fallback/no-block decision. */
    memset(&frame_ownership, 0, sizeof(frame_ownership));
    memset(&m11_frame, 0, sizeof(m11_frame));
    memset(&raw_sksave_handoff, 0, sizeof(raw_sksave_handoff));
    (void)dm2_v1_runtime_last_frame_ownership(&frame_ownership);
    (void)dm2_v1_runtime_last_m11_frame_receipt(&m11_frame);
    (void)dm2_v1_runtime_last_raw_sksave_handoff_receipt(
        &raw_sksave_handoff);
    if (out_receipt) {
        out_receipt->render_result = rendered;
        out_receipt->startup_render_ready =
            rendered == 0 &&
            out_receipt->runtime.runtime_ready &&
            out_receipt->startup_title_ready &&
            out_receipt->startup_profile_verified &&
            out_receipt->startup_hud_runtime_ready;
        out_receipt->runtime_hud_asset_portrait_count =
            dm2_v1_runtime_last_asset_hud_portrait_count();
        out_receipt->runtime_hud_fallback_portrait_count =
            dm2_v1_runtime_last_fallback_hud_portrait_count();
        /* An empty original squad owns no portrait draw.  The viewport
         * blocks any occupied slot without a source HeroType, so zero
         * fallback draws is the correct no-invention receipt here. */
        out_receipt->runtime_hud_no_fallback_portraits =
            out_receipt->runtime_hud_fallback_portrait_count == 0;
        out_receipt->runtime_hud_raw_gdat_capture_ready =
            dm2_v1_boot_runtime_raw_gdat_hud_probe(
                profile,
                &out_receipt->runtime_hud_raw_portrait_count,
                &out_receipt->runtime_hud_raw_portrait_hash,
                &out_receipt->runtime_hud_raw_portrait_byte_count,
                &out_receipt->runtime_hud_raw_core_hash,
                &out_receipt->runtime_hud_raw_core_byte_count,
                &out_receipt->runtime_hud_raw_interface_count);
        out_receipt->runtime_hud_decoded_gdat_capture_ready =
            dm2_v1_boot_runtime_decoded_gdat_hud_probe(
                profile,
                &out_receipt->runtime_hud_decoded_portrait_count,
                &out_receipt->runtime_hud_decoded_portrait_hash,
                &out_receipt->runtime_hud_decoded_portrait_pixel_count,
                &out_receipt->runtime_hud_decoded_core_hash,
                &out_receipt->runtime_hud_decoded_core_pixel_count,
                &out_receipt->runtime_hud_decoded_interface_count);
        out_receipt->runtime_hud_frame_hash =
            dm2_v1_boot_runtime_hud_hash_frame(framebuffer,
                                               fb_stride,
                                               view_w,
                                               view_h);
        out_receipt->runtime_hud_frame_pixel_count =
            (uint32_t)(view_w * view_h);
        out_receipt->runtime_hud_real_asset_ready =
            profile->graphics_dat &&
            out_receipt->runtime_hud_no_fallback_portraits &&
            out_receipt->runtime_hud_raw_gdat_capture_ready &&
            out_receipt->runtime_hud_decoded_gdat_capture_ready &&
            out_receipt->runtime_hud_raw_interface_count >= 4 &&
            out_receipt->runtime_hud_decoded_interface_count >= 4 &&
            out_receipt->runtime_hud_frame_hash != 0u;
        out_receipt->runtime_hud_capture_ready =
            out_receipt->startup_render_ready &&
            out_receipt->runtime_hud_real_asset_ready;
        out_receipt->runtime_render_asset_floor_ceiling_count =
            dm2_v1_runtime_last_asset_floor_ceiling_count();
        out_receipt->runtime_raw_sksave_handoff_consumed =
            raw_sksave_handoff.valid &&
            raw_sksave_handoff.first_frame_consumed;
        out_receipt->runtime_raw_sksave_prefix_hash =
            raw_sksave_handoff.valid ? raw_sksave_handoff.prefix_hash : 0u;
        out_receipt->runtime_raw_sksave_map_data_hash =
            raw_sksave_handoff.valid ? raw_sksave_handoff.map_data_hash : 0u;
        out_receipt->runtime_raw_sksave_dungeon_byte_count =
            raw_sksave_handoff.valid &&
            raw_sksave_handoff.dungeon_byte_count <= UINT32_MAX
                ? (uint32_t)raw_sksave_handoff.dungeon_byte_count : 0u;
        if (raw_sksave_handoff.valid) {
            int type;
            for (type = 0; type < DM2_RAW_SKSAVE_DB_POOL_COUNT; ++type) {
                out_receipt->runtime_raw_sksave_db_record_count +=
                    raw_sksave_handoff.db_record_counts[type];
            }
        }
        out_receipt->runtime_render_blocked_material_draw_count =
            frame_ownership.blocked_material_draws;
        out_receipt->runtime_render_blocked_material_mask =
            frame_ownership.blocked_material_mask;
        out_receipt->runtime_render_wall_ornament_status_code =
            frame_ownership.wall_ornament_plan_status_code;
        out_receipt->runtime_render_wall_ornament_status_square =
            frame_ownership.wall_ornament_plan_status_square;
        out_receipt->runtime_render_wall_ornament_gdat_index =
            frame_ownership.wall_ornament_plan_status_gdat_index;
        out_receipt->runtime_render_wall_ornament_image_field =
            frame_ownership.wall_ornament_plan_status_image_field;
        out_receipt->runtime_render_wall_ornament_failure_stage =
            frame_ownership.wall_ornament_plan_failure_stage;
        out_receipt->runtime_render_fallback_floor_ceiling_count =
            dm2_v1_runtime_last_fallback_floor_ceiling_count();
        out_receipt->runtime_render_asset_wall_count =
            dm2_v1_runtime_last_asset_wall_count();
        out_receipt->runtime_render_fallback_wall_count =
            dm2_v1_runtime_last_fallback_wall_count();
        out_receipt->runtime_render_asset_door_panel_count =
            dm2_v1_runtime_last_asset_door_panel_count();
        out_receipt->runtime_render_asset_door_overlay_count =
            dm2_v1_runtime_last_asset_door_overlay_count();
        out_receipt->runtime_render_asset_door_frame_count =
            dm2_v1_runtime_last_asset_door_frame_count();
        out_receipt->runtime_render_asset_door_button_count =
            dm2_v1_runtime_last_asset_door_button_count();
        out_receipt->runtime_render_fallback_door_count =
            dm2_v1_runtime_last_fallback_door_count();
        out_receipt->runtime_render_asset_creature_count =
            dm2_v1_runtime_last_asset_creature_count();
        out_receipt->runtime_render_fallback_creature_count =
            dm2_v1_runtime_last_fallback_creature_count();
        out_receipt->runtime_render_asset_item_count =
            dm2_v1_runtime_last_asset_item_count();
        out_receipt->runtime_render_fallback_item_count =
            dm2_v1_runtime_last_fallback_item_count();
        out_receipt->runtime_render_asset_creature_possession_item_count =
            dm2_v1_runtime_last_asset_creature_possession_item_count();
        out_receipt->runtime_render_fallback_creature_possession_item_count =
            dm2_v1_runtime_last_fallback_creature_possession_item_count();
        out_receipt->runtime_render_asset_carried_item_count =
            dm2_v1_runtime_last_asset_carried_item_count();
        out_receipt->runtime_render_fallback_carried_item_count =
            dm2_v1_runtime_last_fallback_carried_item_count();
        out_receipt->runtime_render_asset_projectile_count =
            dm2_v1_runtime_last_asset_projectile_count();
        out_receipt->runtime_render_fallback_projectile_count =
            dm2_v1_runtime_last_fallback_projectile_count();
        /* Indoor frames consume floor and ceiling, then the source-selected
         * wall panels.  A clear view can select no wall cells at all; the
         * empty required/consumed masks prove that a wall blit was not
         * skipped.  Outdoor frames consume sky and ground planes. */
        out_receipt->runtime_render_no_core_fallbacks =
            out_receipt->runtime_render_asset_floor_ceiling_count >= 2 &&
            out_receipt->runtime_render_fallback_floor_ceiling_count == 0 &&
            (frame_ownership.is_outdoor ||
             out_receipt->runtime_render_asset_wall_count > 0 ||
             (frame_ownership.wall_source_cell_required_mask == 0u &&
              frame_ownership.wall_source_cell_consumed_mask == 0u)) &&
            out_receipt->runtime_render_fallback_wall_count == 0 &&
            out_receipt->runtime_render_fallback_door_count == 0 &&
            out_receipt->runtime_render_fallback_creature_count == 0 &&
            out_receipt->runtime_render_fallback_item_count == 0 &&
            out_receipt->runtime_render_fallback_creature_possession_item_count == 0 &&
            out_receipt->runtime_render_fallback_carried_item_count == 0 &&
            out_receipt->runtime_render_fallback_projectile_count == 0;
        out_receipt->runtime_render_real_asset_ready =
            (out_receipt->runtime_hud_capture_ready ||
             (profile->platform == DM2_PLATFORM_FMTOWNS_JA &&
              out_receipt->runtime_render_asset_floor_ceiling_count >= 2) ||
             /* Amiga's 16-colour interface has no PC dt07/2 action-table
              * or PAL16 record.  Its native frame receipt instead binds the
              * real field-0 PalIRGB palette, source HUD commands, and both
              * outdoor planes atomically. */
             (profile->platform == DM2_PLATFORM_AMIGA_EN &&
              m11_frame.valid && m11_frame.m11_consume_frame)) &&
            out_receipt->runtime_render_no_core_fallbacks;
        out_receipt->runtime_m11_frame_receipt_consumed =
            m11_frame.valid && m11_frame.m11_consume_frame;
        out_receipt->runtime_m11_frame_map_load_token =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.map_load_token : 0u;
        out_receipt->runtime_m11_frame_scene_control_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.scene_control_hash : 0u;
        out_receipt->runtime_m11_frame_scene_light_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.scene_light_hash : 0u;
        out_receipt->runtime_m11_frame_presentation_state_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.presentation_state_hash : 0u;
        out_receipt->runtime_m11_frame_scene_ambient_light =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.scene_ambient_light : 0u;
        out_receipt->runtime_m11_frame_weather_graphicsset_bound =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.weather_graphicsset_bound : 0;
        out_receipt->runtime_m11_frame_weather_graphicsset =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.weather_graphicsset : 0u;
        out_receipt->runtime_m11_frame_weather_source_receipt_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.weather_source_receipt_hash : 0u;
        out_receipt->runtime_m11_frame_weather_destination_receipt_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.weather_destination_receipt_hash : 0u;
        out_receipt->runtime_m11_frame_floor_material_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.floor_material_hash : 0u;
        out_receipt->runtime_m11_frame_ceiling_material_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.ceiling_material_hash : 0u;
        out_receipt->runtime_m11_frame_wall_material_plan_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.wall_material_plan_hash : 0u;
        out_receipt->runtime_m11_frame_wall_material_plan_command_count =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.wall_material_plan_command_count : 0;
        out_receipt->runtime_m11_frame_door_material_plan_required =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.door_material_plan_required : 0;
        out_receipt->runtime_m11_frame_door_material_plan_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.door_material_plan_hash : 0u;
        out_receipt->runtime_m11_frame_door_material_plan_command_count =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.door_material_plan_command_count : 0;
        out_receipt->runtime_m11_frame_door_material_plan_consumed =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.door_material_plan_consumed : 0;
        out_receipt->runtime_m11_frame_hud_material_plan_required =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.hud_material_plan_required : 0;
        out_receipt->runtime_m11_frame_hud_material_plan_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.hud_material_plan_hash : 0u;
        out_receipt->runtime_m11_frame_hud_scene_control_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.hud_scene_control_hash : 0u;
        out_receipt->runtime_m11_frame_hud_material_plan_command_count =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.hud_material_plan_command_count : 0;
        out_receipt->runtime_m11_frame_hud_material_plan_consumed =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.hud_material_plan_consumed : 0;
        out_receipt->runtime_m11_frame_creature_material_plan_required =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.creature_material_plan_required : 0;
        out_receipt->runtime_m11_frame_creature_material_plan_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.creature_material_plan_hash : 0u;
        out_receipt->runtime_m11_frame_creature_material_plan_command_count =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.creature_material_plan_command_count : 0;
        out_receipt->runtime_m11_frame_creature_material_plan_consumed =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.creature_material_plan_consumed : 0;
        out_receipt->runtime_m11_frame_projectile_material_plan_required =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.projectile_material_plan_required : 0;
        out_receipt->runtime_m11_frame_projectile_material_plan_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.projectile_material_plan_hash : 0u;
        out_receipt->runtime_m11_frame_projectile_material_plan_command_count =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.projectile_material_plan_command_count : 0;
        out_receipt->runtime_m11_frame_projectile_material_plan_consumed =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.projectile_material_plan_consumed : 0;
        out_receipt->runtime_m11_frame_item_material_plan_required =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.item_material_plan_required : 0;
        out_receipt->runtime_m11_frame_item_material_plan_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.item_material_plan_hash : 0u;
        out_receipt->runtime_m11_frame_item_scene_control_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.item_scene_control_hash : 0u;
        out_receipt->runtime_m11_frame_item_material_plan_command_count =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.item_material_plan_command_count : 0;
        out_receipt->runtime_m11_frame_item_material_plan_consumed =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.item_material_plan_consumed : 0;
        out_receipt->runtime_m11_frame_weather_material_plan_required =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.weather_material_plan_required : 0;
        out_receipt->runtime_m11_frame_weather_material_plan_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.weather_material_plan_hash : 0u;
        out_receipt->runtime_m11_frame_weather_material_plan_command_count =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.weather_material_plan_command_count : 0;
        out_receipt->runtime_m11_frame_weather_material_plan_consumed =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.weather_material_plan_consumed : 0;
        out_receipt->runtime_m11_frame_teleporter_material_plan_required =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.teleporter_material_plan_required : 0;
        out_receipt->runtime_m11_frame_teleporter_material_plan_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.teleporter_material_plan_hash : 0u;
        out_receipt->runtime_m11_frame_teleporter_material_plan_consumed =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.teleporter_material_plan_consumed : 0;
        out_receipt->runtime_m11_frame_floor_gfx_map_chip_material_plan_required =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.floor_gfx_map_chip_material_plan_required : 0;
        out_receipt->runtime_m11_frame_floor_gfx_map_chip_material_plan_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.floor_gfx_map_chip_material_plan_hash : 0u;
        out_receipt->runtime_m11_frame_floor_gfx_map_chip_material_plan_consumed =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.floor_gfx_map_chip_material_plan_consumed : 0;
        out_receipt->runtime_m11_frame_wall_gfx_map_chip_material_plan_required =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.wall_gfx_map_chip_material_plan_required : 0;
        out_receipt->runtime_m11_frame_wall_gfx_map_chip_material_plan_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.wall_gfx_map_chip_material_plan_hash : 0u;
        out_receipt->runtime_m11_frame_wall_gfx_map_chip_material_plan_consumed =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.wall_gfx_map_chip_material_plan_consumed : 0;
        out_receipt->runtime_m11_frame_door_map_chip_material_plan_required =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.door_map_chip_material_plan_required : 0;
        out_receipt->runtime_m11_frame_door_map_chip_material_plan_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.door_map_chip_material_plan_hash : 0u;
        out_receipt->runtime_m11_frame_door_map_chip_material_plan_consumed =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.door_map_chip_material_plan_consumed : 0;
        out_receipt->runtime_m11_frame_palette_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.palette_hash : 0u;
        out_receipt->runtime_m11_frame_interface_action_palette_required =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.interface_action_palette_required : 0;
        out_receipt->runtime_m11_frame_interface_action_palette_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.interface_action_palette_hash : 0u;
        out_receipt->runtime_m11_frame_interface_action_palette_consumed =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.interface_action_palette_consumed : 0;
        out_receipt->runtime_m11_frame_interface_rect14_required =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.interface_rect14_required : 0;
        out_receipt->runtime_m11_frame_interface_rect14_consumed =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.interface_rect14_consumed : 0;
        out_receipt->runtime_m11_frame_interface_rect14_table_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.interface_rect14_table_hash : 0u;
        out_receipt->runtime_m11_frame_interface_rect14_placement_hash =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.interface_rect14_placement_hash : 0u;
        out_receipt->runtime_m11_frame_interface_rect14_row_count =
            out_receipt->runtime_m11_frame_receipt_consumed ?
            m11_frame.interface_rect14_row_count : 0u;
    }
    return rendered == 0;
}

void dm2_v1_boot_runtime_hud_capture_receipt_init(
    DM2_V1_BootRuntimeHudCaptureReceipt *receipt)
{
    if (receipt) {
        memset(receipt, 0, sizeof(*receipt));
    }
}

int dm2_v1_boot_runtime_hud_capture_receipt(
    DM2_V1_BootProfile *profile,
    DM2_V1_BootRuntimeHudCaptureReceipt *out_receipt)
{
    uint8_t framebuffer[320 * 200];
    uint32_t frame_hashes[4];
    uint32_t combined_hash = 0x32485543u;
    DM2_V1_BootRuntimeReceipt initial_runtime;
    int dir;
    int frame_hash_count = 0;

    dm2_v1_boot_runtime_hud_capture_receipt_init(out_receipt);
    /* This probe rotates the party between frames.  It is consequently a
     * gameplay consumer, not a safe way to inspect the static startup
     * surface.  Do not turn a parsed File_header pose into four synthetic
     * runtime views while GAME_LOAD has no complete source session. */
    if (!dm2_v1_boot_has_live_source_session(profile) || !out_receipt) {
        return 0;
    }

    out_receipt->profile_ready = profile->assets_verified ? 1 : 0;
    out_receipt->graphics_dat_ready = profile->graphics_dat ? 1 : 0;
    out_receipt->runtime_ready = 1;
    out_receipt->min_asset_portrait_count = 9999;
    out_receipt->min_asset_floor_ceiling_count = 9999;
    out_receipt->min_asset_wall_count = 9999;
    if (!dm2_v1_boot_runtime_capture(profile, &initial_runtime)) {
        return 0;
    }

    /* skproject/SKWIN T560 renders the same right-side runtime HUD from
     * party state while the dungeon view changes by direction. Sampling all
     * directions proves Firestaff keeps HUD portraits GDAT-backed through the
     * real runtime frame path, not only through startup handoff receipts. */
    for (dir = 0; dir < 4; ++dir) {
        DM2_V1_BootRuntimeRenderReceipt frame_receipt;
        DM2_V1_BootRuntimeReceipt turn_receipt;
        int seen_hash = 0;
        int hash_i;
        memset(framebuffer, 0, sizeof(framebuffer));
        if (!dm2_v1_boot_runtime_render_frame(profile,
                                              framebuffer,
                                              320,
                                              320,
                                              200,
                                              NULL,
                                              NULL,
                                              &frame_receipt)) {
            continue;
        }
        ++out_receipt->render_sample_count;
        out_receipt->sampled_direction_mask |= 1 << (dir & 3);
        out_receipt->runtime_direction_mask |=
            1 << (frame_receipt.runtime.party_dir & 3);
        if (frame_receipt.render_result == 0 &&
            frame_receipt.runtime_hud_capture_ready) {
            ++out_receipt->render_success_count;
        }
        for (hash_i = 0; hash_i < frame_hash_count; ++hash_i) {
            if (frame_hashes[hash_i] ==
                frame_receipt.runtime_hud_frame_hash) {
                seen_hash = 1;
                break;
            }
        }
        if (!seen_hash && frame_hash_count < 4) {
            frame_hashes[frame_hash_count++] =
                frame_receipt.runtime_hud_frame_hash;
        }
        out_receipt->total_asset_portrait_count +=
            frame_receipt.runtime_hud_asset_portrait_count;
        out_receipt->total_fallback_portrait_count +=
            frame_receipt.runtime_hud_fallback_portrait_count;
        out_receipt->total_asset_floor_ceiling_count +=
            frame_receipt.runtime_render_asset_floor_ceiling_count;
        out_receipt->total_fallback_floor_ceiling_count +=
            frame_receipt.runtime_render_fallback_floor_ceiling_count;
        out_receipt->total_asset_wall_count +=
            frame_receipt.runtime_render_asset_wall_count;
        out_receipt->total_fallback_wall_count +=
            frame_receipt.runtime_render_fallback_wall_count;
        out_receipt->total_asset_door_panel_count +=
            frame_receipt.runtime_render_asset_door_panel_count;
        out_receipt->total_asset_door_overlay_count +=
            frame_receipt.runtime_render_asset_door_overlay_count;
        out_receipt->total_asset_door_frame_count +=
            frame_receipt.runtime_render_asset_door_frame_count;
        out_receipt->total_asset_door_button_count +=
            frame_receipt.runtime_render_asset_door_button_count;
        out_receipt->total_fallback_door_count +=
            frame_receipt.runtime_render_fallback_door_count;
        out_receipt->total_asset_creature_count +=
            frame_receipt.runtime_render_asset_creature_count;
        out_receipt->total_fallback_creature_count +=
            frame_receipt.runtime_render_fallback_creature_count;
        out_receipt->total_asset_item_count +=
            frame_receipt.runtime_render_asset_item_count;
        out_receipt->total_fallback_item_count +=
            frame_receipt.runtime_render_fallback_item_count;
        out_receipt->total_asset_creature_possession_item_count +=
            frame_receipt
                .runtime_render_asset_creature_possession_item_count;
        out_receipt->total_fallback_creature_possession_item_count +=
            frame_receipt
                .runtime_render_fallback_creature_possession_item_count;
        out_receipt->total_asset_carried_item_count +=
            frame_receipt.runtime_render_asset_carried_item_count;
        out_receipt->total_fallback_carried_item_count +=
            frame_receipt.runtime_render_fallback_carried_item_count;
        out_receipt->total_asset_projectile_count +=
            frame_receipt.runtime_render_asset_projectile_count;
        out_receipt->total_fallback_projectile_count +=
            frame_receipt.runtime_render_fallback_projectile_count;
        if (frame_receipt.runtime_hud_asset_portrait_count <
            out_receipt->min_asset_portrait_count) {
            out_receipt->min_asset_portrait_count =
                frame_receipt.runtime_hud_asset_portrait_count;
        }
        if (frame_receipt.runtime_render_asset_floor_ceiling_count <
            out_receipt->min_asset_floor_ceiling_count) {
            out_receipt->min_asset_floor_ceiling_count =
                frame_receipt.runtime_render_asset_floor_ceiling_count;
        }
        if (frame_receipt.runtime_render_asset_wall_count <
            out_receipt->min_asset_wall_count) {
            out_receipt->min_asset_wall_count =
                frame_receipt.runtime_render_asset_wall_count;
        }
        if (frame_receipt.runtime_hud_asset_portrait_count >
            out_receipt->max_asset_portrait_count) {
            out_receipt->max_asset_portrait_count =
                frame_receipt.runtime_hud_asset_portrait_count;
        }
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            frame_receipt.runtime_hud_frame_hash);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            (uint32_t)frame_receipt.runtime_hud_asset_portrait_count);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            (uint32_t)frame_receipt.runtime_render_asset_floor_ceiling_count);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            (uint32_t)frame_receipt.runtime_render_asset_wall_count);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            (uint32_t)frame_receipt.runtime_render_asset_door_panel_count);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            (uint32_t)frame_receipt.runtime_render_asset_door_frame_count);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            (uint32_t)frame_receipt.runtime_render_fallback_door_count);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            (uint32_t)frame_receipt.runtime_render_asset_item_count);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            (uint32_t)frame_receipt.runtime_render_fallback_item_count);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            (uint32_t)frame_receipt.runtime_render_asset_carried_item_count);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            (uint32_t)frame_receipt.runtime_render_fallback_carried_item_count);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            (uint32_t)frame_receipt.runtime_render_asset_creature_count);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            (uint32_t)frame_receipt.runtime_render_asset_projectile_count);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            (uint32_t)frame_receipt.runtime.party_dir);
        out_receipt->combined_pixel_count +=
            frame_receipt.runtime_hud_frame_pixel_count;
        if (out_receipt->render_sample_count == 1) {
            out_receipt->first_frame = frame_receipt;
        }
        memset(&turn_receipt, 0, sizeof(turn_receipt));
        if (dm2_v1_boot_runtime_turn(profile, 1, &turn_receipt) &&
            turn_receipt.runtime_ready &&
            turn_receipt.operation_result == 0) {
            ++out_receipt->runtime_turn_count;
        }
    }
    dm2_v1_runtime_set_position(initial_runtime.current_level,
                                initial_runtime.party_x,
                                initial_runtime.party_y,
                                initial_runtime.party_dir);
    if (out_receipt->min_asset_portrait_count == 9999) {
        out_receipt->min_asset_portrait_count = 0;
    }
    if (out_receipt->min_asset_floor_ceiling_count == 9999) {
        out_receipt->min_asset_floor_ceiling_count = 0;
    }
    if (out_receipt->min_asset_wall_count == 9999) {
        out_receipt->min_asset_wall_count = 0;
    }
    out_receipt->unique_frame_hash_count = frame_hash_count;
    out_receipt->combined_frame_hash = combined_hash;
    /* A raw G1 boot has no original squad record yet.  Its static HUD must
     * therefore prove zero portrait fallback rather than inventing one. */
    out_receipt->no_fallback_portraits =
        out_receipt->total_fallback_portrait_count == 0;
    out_receipt->no_core_render_fallbacks =
        out_receipt->total_asset_floor_ceiling_count > 0 &&
        out_receipt->total_fallback_floor_ceiling_count == 0 &&
        out_receipt->total_asset_wall_count > 0 &&
        out_receipt->total_fallback_wall_count == 0 &&
        out_receipt->total_fallback_door_count == 0 &&
        out_receipt->total_fallback_creature_count == 0 &&
        out_receipt->total_fallback_creature_possession_item_count == 0 &&
        out_receipt->total_fallback_projectile_count == 0;
    out_receipt->first_runtime_hud_ready =
        out_receipt->first_frame.runtime_hud_capture_ready;
    out_receipt->real_gdat_core_render_ready =
        out_receipt->graphics_dat_ready &&
        out_receipt->min_asset_floor_ceiling_count >= 2 &&
        out_receipt->min_asset_wall_count > 0 &&
        out_receipt->no_core_render_fallbacks;
    out_receipt->raw_gdat_runtime_hud_capture_ready =
        dm2_v1_boot_runtime_raw_gdat_hud_probe(
            profile,
            &out_receipt->raw_gdat_runtime_portrait_count,
            &out_receipt->raw_gdat_runtime_portrait_hash,
            &out_receipt->raw_gdat_runtime_portrait_byte_count,
            &out_receipt->raw_gdat_runtime_core_hash,
            &out_receipt->raw_gdat_runtime_core_byte_count,
            &out_receipt->raw_gdat_runtime_interface_count);
    out_receipt->decoded_gdat_runtime_hud_capture_ready =
        dm2_v1_boot_runtime_decoded_gdat_hud_probe(
            profile,
            &out_receipt->decoded_gdat_runtime_portrait_count,
            &out_receipt->decoded_gdat_runtime_portrait_hash,
            &out_receipt->decoded_gdat_runtime_portrait_pixel_count,
            &out_receipt->decoded_gdat_runtime_core_hash,
            &out_receipt->decoded_gdat_runtime_core_pixel_count,
            &out_receipt->decoded_gdat_runtime_interface_count);
    out_receipt->real_gdat_portrait_ready =
        out_receipt->graphics_dat_ready &&
        out_receipt->no_fallback_portraits &&
        out_receipt->raw_gdat_runtime_portrait_count >= 4 &&
        out_receipt->decoded_gdat_runtime_portrait_count >= 4;
    /* skproject/SKWIN/SkWinCore.cpp DRAW_MAP_CHIP calls
     * QUERY_DUNGEON_MAP_CHIP_PICT(GDAT_CATEGORY_TELEPORTERS, 0, ...)
     * for teleporter dungeon tiles.  This receipt proves the runtime
     * dungeon asset owner can materialize that real map-chip atlas, even
     * when the current startup view does not contain a visible teleporter. */
    out_receipt->teleporter_map_chip_raw_hash = 0x32485452u;
    out_receipt->teleporter_map_chip_decoded_hash = 0x32485444u;
    if (dm2_v1_boot_runtime_raw_gdat_hash_add(
            profile,
            DM2_GDAT_CATEGORY_TELEPORTERS,
            0,
            DM2_GDAT_IMG_MAP_CHIP,
            &out_receipt->teleporter_map_chip_raw_hash,
            &out_receipt->teleporter_map_chip_raw_byte_count) &&
        dm2_v1_boot_runtime_decoded_gdat_hash_add(
            profile,
            DM2_GDAT_CATEGORY_TELEPORTERS,
            0,
            DM2_GDAT_IMG_MAP_CHIP,
            &out_receipt->teleporter_map_chip_decoded_hash,
            &out_receipt->teleporter_map_chip_decoded_pixel_count)) {
        out_receipt->teleporter_map_chip_ready = 1;
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->teleporter_map_chip_raw_hash);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->teleporter_map_chip_decoded_hash);
    }
    /* skproject/SKWIN/SkWinCore.cpp DRAW_MAP_CHIP first pulls the base
     * magic-map tile from GDAT_CATEGORY_GRAPHICSSET, then overlays
     * GDAT_CATEGORY_WALL_GFX and GDAT_CATEGORY_FLOOR_GFX map chips via
     * QUERY_DUNGEON_MAP_CHIP_PICT before the teleporter/object routes. */
    out_receipt->dungeon_map_chip_raw_hash = 0x324d4352u;
    out_receipt->dungeon_map_chip_decoded_hash = 0x324d4344u;
    out_receipt->dungeon_map_chip_graphicsset_raw_hash = 0x32474752u;
    out_receipt->dungeon_map_chip_graphicsset_decoded_hash = 0x32474744u;
    out_receipt->dungeon_map_chip_wall_raw_hash = 0x32574752u;
    out_receipt->dungeon_map_chip_wall_decoded_hash = 0x32574744u;
    out_receipt->dungeon_map_chip_floor_raw_hash = 0x32464752u;
    out_receipt->dungeon_map_chip_floor_decoded_hash = 0x32464744u;
    out_receipt->dungeon_map_chip_graphicsset_count =
        dm2_v1_boot_runtime_map_chip_category_hash_add(
            profile,
            DM2_GDAT_CATEGORY_GRAPHICSSET,
            4,
            &out_receipt->dungeon_map_chip_raw_hash,
            &out_receipt->dungeon_map_chip_raw_byte_count,
            &out_receipt->dungeon_map_chip_decoded_hash,
            &out_receipt->dungeon_map_chip_decoded_pixel_count);
    dm2_v1_boot_runtime_map_chip_category_hash_add(
        profile,
        DM2_GDAT_CATEGORY_GRAPHICSSET,
        4,
        &out_receipt->dungeon_map_chip_graphicsset_raw_hash,
        &out_receipt->dungeon_map_chip_graphicsset_raw_byte_count,
        &out_receipt->dungeon_map_chip_graphicsset_decoded_hash,
        &out_receipt->dungeon_map_chip_graphicsset_decoded_pixel_count);
    out_receipt->dungeon_map_chip_wall_count =
        dm2_v1_boot_runtime_map_chip_category_hash_add(
            profile,
            DM2_GDAT_CATEGORY_WALL_GFX,
            8,
            &out_receipt->dungeon_map_chip_raw_hash,
            &out_receipt->dungeon_map_chip_raw_byte_count,
            &out_receipt->dungeon_map_chip_decoded_hash,
            &out_receipt->dungeon_map_chip_decoded_pixel_count);
    dm2_v1_boot_runtime_map_chip_category_hash_add(
        profile,
        DM2_GDAT_CATEGORY_WALL_GFX,
        8,
        &out_receipt->dungeon_map_chip_wall_raw_hash,
        &out_receipt->dungeon_map_chip_wall_raw_byte_count,
        &out_receipt->dungeon_map_chip_wall_decoded_hash,
        &out_receipt->dungeon_map_chip_wall_decoded_pixel_count);
    out_receipt->dungeon_map_chip_floor_count =
        dm2_v1_boot_runtime_map_chip_category_hash_add(
            profile,
            DM2_GDAT_CATEGORY_FLOOR_GFX,
            8,
            &out_receipt->dungeon_map_chip_raw_hash,
            &out_receipt->dungeon_map_chip_raw_byte_count,
            &out_receipt->dungeon_map_chip_decoded_hash,
            &out_receipt->dungeon_map_chip_decoded_pixel_count);
    dm2_v1_boot_runtime_map_chip_category_hash_add(
        profile,
        DM2_GDAT_CATEGORY_FLOOR_GFX,
        8,
        &out_receipt->dungeon_map_chip_floor_raw_hash,
        &out_receipt->dungeon_map_chip_floor_raw_byte_count,
        &out_receipt->dungeon_map_chip_floor_decoded_hash,
        &out_receipt->dungeon_map_chip_floor_decoded_pixel_count);
    out_receipt->dungeon_map_chip_graphicsset_ready =
        out_receipt->dungeon_map_chip_graphicsset_count > 0 &&
        out_receipt->dungeon_map_chip_graphicsset_raw_hash != 0u &&
        out_receipt->dungeon_map_chip_graphicsset_raw_byte_count > 0u &&
        out_receipt->dungeon_map_chip_graphicsset_decoded_hash != 0u &&
        out_receipt->dungeon_map_chip_graphicsset_decoded_pixel_count > 0u;
    out_receipt->dungeon_map_chip_wall_ready =
        out_receipt->dungeon_map_chip_wall_count > 0 &&
        out_receipt->dungeon_map_chip_wall_raw_hash != 0u &&
        out_receipt->dungeon_map_chip_wall_raw_byte_count > 0u &&
        out_receipt->dungeon_map_chip_wall_decoded_hash != 0u &&
        out_receipt->dungeon_map_chip_wall_decoded_pixel_count > 0u;
    out_receipt->dungeon_map_chip_floor_ready =
        out_receipt->dungeon_map_chip_floor_count > 0 &&
        out_receipt->dungeon_map_chip_floor_raw_hash != 0u &&
        out_receipt->dungeon_map_chip_floor_raw_byte_count > 0u &&
        out_receipt->dungeon_map_chip_floor_decoded_hash != 0u &&
        out_receipt->dungeon_map_chip_floor_decoded_pixel_count > 0u;
    out_receipt->dungeon_map_chip_ready =
        out_receipt->dungeon_map_chip_graphicsset_ready &&
        out_receipt->dungeon_map_chip_wall_ready &&
        out_receipt->dungeon_map_chip_floor_ready &&
        out_receipt->dungeon_map_chip_raw_hash != 0u &&
        out_receipt->dungeon_map_chip_raw_byte_count > 0u &&
        out_receipt->dungeon_map_chip_decoded_hash != 0u &&
        out_receipt->dungeon_map_chip_decoded_pixel_count > 0u;
    if (out_receipt->dungeon_map_chip_ready) {
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->dungeon_map_chip_raw_hash);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->dungeon_map_chip_decoded_hash);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->dungeon_map_chip_graphicsset_raw_hash);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->dungeon_map_chip_wall_raw_hash);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->dungeon_map_chip_floor_raw_hash);
    }
    out_receipt->graphicsset_word_values_ready =
        dm2_v1_boot_runtime_graphicsset_word_values_receipt(
            profile,
            DM2_GDAT_MAP_GRAPHICSSET_BOOT_WALL,
            &out_receipt->graphicsset_word_values_hash,
            &out_receipt->graphicsset_word_values_present_mask,
            &out_receipt->graphicsset_word_values_query_count,
            &out_receipt->graphicsset_scene_flags,
            &out_receipt->graphicsset_scene_colorkey,
            &out_receipt->graphicsset_ambient_light,
            &out_receipt->graphicsset_highest_light_level,
            &out_receipt->graphicsset_void_random_fall,
            &out_receipt->graphicsset_animated_floor,
            &out_receipt->graphicsset_scene_rain,
            &out_receipt->graphicsset_misty_map,
            &out_receipt->graphicsset_thunder_position,
            &out_receipt->graphicsset_ambient_darkness);
    if (out_receipt->graphicsset_word_values_ready) {
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->graphicsset_word_values_hash);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->graphicsset_word_values_present_mask);
    }
    out_receipt->wall_gfx_image_offsets_ready =
        dm2_v1_boot_runtime_wall_gfx_image_offsets_receipt(
            profile,
            &out_receipt->wall_gfx_image_offsets_hash,
            &out_receipt->wall_gfx_image_offsets_query_count,
            &out_receipt->wall_gfx_image_offsets_nonzero_count,
            &out_receipt->wall_gfx_image_offsets_present_mask);
    if (out_receipt->wall_gfx_image_offsets_ready) {
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->wall_gfx_image_offsets_hash);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->wall_gfx_image_offsets_present_mask);
    }
    out_receipt->interface_rect14_ready =
        dm2_v1_boot_runtime_interface_rect14_receipt(
            profile,
            &out_receipt->interface_rect14_hash,
            &out_receipt->interface_rect14_byte_count,
            &out_receipt->interface_rect14_row_count,
            &out_receipt->interface_rect14_stride,
            &out_receipt->interface_rect14_nonzero_5x5_count,
            &out_receipt->interface_rect14_image_field_count,
            &out_receipt->interface_rect14_stretch_field_count,
            &out_receipt->interface_rect14_flag_field_count);
    out_receipt->interface_rect14_placement_plan_ready =
        dm2_v1_boot_runtime_interface_rect14_placement_receipt(
            profile,
            &out_receipt->interface_rect14_placement_hash,
            &out_receipt->interface_rect14_placement_count,
            &out_receipt->interface_rect14_rotated_cell_mask,
            &out_receipt->interface_rect14_max_stretched_size);
    out_receipt->interface_action_table_ready =
        dm2_v1_boot_runtime_interface_action_table_receipt(
            profile,
            &out_receipt->interface_action_table_hash,
            &out_receipt->interface_action_table_byte_count,
            &out_receipt->interface_action_group_count,
            &out_receipt->interface_action_entry_count,
            &out_receipt->interface_action_tail_byte_count);
    out_receipt->interface_font_table_ready =
        dm2_v1_boot_runtime_interface_font_table_receipt(
            profile,
            &out_receipt->interface_font_table_hash,
            &out_receipt->interface_font_table_byte_count,
            &out_receipt->interface_font_table_row_count,
            &out_receipt->interface_font_table_char_count,
            &out_receipt->interface_font_table_nonzero_byte_count,
            &out_receipt->interface_font_table_printable_char_count);
    out_receipt->interface_palette_ready =
        dm2_v1_boot_runtime_interface_palette_receipt(
            profile,
            &out_receipt->interface_palette_hash,
            &out_receipt->interface_palette_irgb_byte_count,
            &out_receipt->interface_palette_pal16_byte_count,
            &out_receipt->interface_palette_irgb_color_count,
            &out_receipt->interface_palette_pal16_color_count);
    if (out_receipt->interface_rect14_ready) {
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->interface_rect14_hash);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->interface_rect14_row_count);
    }
    if (out_receipt->interface_rect14_placement_plan_ready) {
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->interface_rect14_placement_hash);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->interface_rect14_placement_count);
    }
    if (out_receipt->interface_action_table_ready) {
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->interface_action_table_hash);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->interface_action_entry_count);
    }
    if (out_receipt->interface_font_table_ready) {
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->interface_font_table_hash);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->interface_font_table_printable_char_count);
    }
    if (out_receipt->interface_palette_ready) {
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->interface_palette_hash);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->interface_palette_irgb_color_count);
        combined_hash = dm2_v1_boot_packaged_capture_hash_step(
            combined_hash,
            out_receipt->interface_palette_pal16_color_count);
    }
    out_receipt->combined_frame_hash = combined_hash;
    out_receipt->real_gdat_runtime_hud_breadth_ready =
        out_receipt->render_sample_count == 4 &&
        out_receipt->render_success_count == 4 &&
        out_receipt->sampled_direction_mask == 0x0f &&
        out_receipt->runtime_direction_mask == 0x0f &&
        out_receipt->runtime_turn_count == 4 &&
        out_receipt->unique_frame_hash_count > 0 &&
        out_receipt->real_gdat_portrait_ready &&
        out_receipt->real_gdat_core_render_ready &&
        out_receipt->raw_gdat_runtime_hud_capture_ready &&
        out_receipt->decoded_gdat_runtime_hud_capture_ready &&
        out_receipt->raw_gdat_runtime_interface_count >= 4 &&
        out_receipt->decoded_gdat_runtime_interface_count >= 4 &&
        out_receipt->teleporter_map_chip_ready &&
        out_receipt->dungeon_map_chip_ready &&
        out_receipt->wall_gfx_image_offsets_ready &&
        out_receipt->interface_action_table_ready &&
        out_receipt->interface_font_table_ready &&
        out_receipt->interface_palette_ready &&
        out_receipt->combined_frame_hash != 0u &&
        out_receipt->combined_pixel_count == 4u * 320u * 200u;
    out_receipt->valid =
        out_receipt->profile_ready &&
        out_receipt->runtime_ready &&
        out_receipt->real_gdat_runtime_hud_breadth_ready;
    return out_receipt->valid;
}

void dm2_v1_boot_creature_atlas_capture_receipt_init(
    DM2_V1_BootCreatureAtlasCaptureReceipt *receipt)
{
    if (!receipt) return;
    memset(receipt, 0, sizeof(*receipt));
    receipt->min_frame_count = 9999;
}

int dm2_v1_boot_creature_atlas_capture_receipt(
    DM2_V1_BootProfile *profile,
    DM2_V1_BootCreatureAtlasCaptureReceipt *out_receipt)
{
    uint32_t hash = 0x32434154u;

    dm2_v1_boot_creature_atlas_capture_receipt_init(out_receipt);
    if (!profile || !out_receipt) return 0;
    out_receipt->profile_ready =
        profile->assets_verified && profile->graphics_dat != NULL;
    out_receipt->graphics_dat_ready = profile->graphics_dat != NULL;
    if (!out_receipt->profile_ready) return 0;

    /* skproject SKWIN/SkWinCore.cpp QUERY_DUNGEON_MAP_CHIP_PICT feeds
     * creature category 0x0f map-chip images into DRAW_MAP_CHIP.  This
     * receipt materializes a bounded atlas sample through the same boot
     * viewport asset provider used by runtime, proving raw GDAT bytes and
     * decoded atlas pixels before complete DM2 support is reported. */
    for (int creature = 0; creature < 64; ++creature) {
        DM2_V1_BootViewportAssetEvidence ev;
        int gdat_index = dm2_v1_viewport_creature_graphic_index(creature, 0);
        int frame_count;
        int parity_rows = 0;
        if (gdat_index == 0 ||
            !dm2_v1_boot_viewport_asset_evidence(profile, gdat_index, &ev) ||
            ev.category != DM2_GDAT_CATEGORY_CREATURES ||
            ev.field != DM2_GDAT_IMG_MAP_CHIP) {
            continue;
        }
        frame_count =
            dm2_v1_viewport_map_chip_frame_count(ev.decoded_w, ev.decoded_h);
        if (frame_count <= 0) continue;
        for (int requested = 0; requested < frame_count && requested < 8;
             ++requested) {
            for (int creature_dir = 0; creature_dir < 4; ++creature_dir) {
                for (int party_dir = 0; party_dir < 4; ++party_dir) {
                    int selected =
                        dm2_v1_viewport_creature_frame_for_direction(
                            requested, creature_dir, party_dir, frame_count);
                    int expected;
                    if (frame_count <= 3) {
                        expected = dm2_v1_viewport_map_chip_frame_index(
                            requested, frame_count);
                    } else {
                        int base = requested & ~1;
                        int rel;
                        if (base + 1 >= frame_count) base = 0;
                        rel = ((party_dir & 3) - (creature_dir & 3)) & 3;
                        expected = dm2_v1_viewport_map_chip_frame_index(
                            base + (rel & 1), frame_count);
                    }
                    if (selected != expected) {
                        continue;
                    }
                    ++parity_rows;
                    out_receipt->frame_parity_hash =
                        dm2_v1_boot_packaged_capture_hash_step(
                            out_receipt->frame_parity_hash
                                ? out_receipt->frame_parity_hash
                                : 0x32434650u,
                            (uint32_t)((creature << 16) |
                                       (requested << 8) |
                                       (creature_dir << 4) |
                                       party_dir));
                    out_receipt->frame_parity_hash =
                        dm2_v1_boot_packaged_capture_hash_step(
                            out_receipt->frame_parity_hash,
                            (uint32_t)selected);
                }
            }
        }
        if (parity_rows <= 0) continue;
        ++out_receipt->sampled_creature_index_count;
        ++out_receipt->materialized_creature_index_count;
        out_receipt->frame_parity_matrix_count += parity_rows;
        if (creature < 32) {
            out_receipt->sampled_creature_mask_low |= (uint32_t)1u << creature;
        } else {
            out_receipt->sampled_creature_mask_high |=
                (uint32_t)1u << (creature - 32);
        }
        if (frame_count < out_receipt->min_frame_count) {
            out_receipt->min_frame_count = frame_count;
        }
        if (frame_count > out_receipt->max_frame_count) {
            out_receipt->max_frame_count = frame_count;
        }
        out_receipt->raw_gdat_byte_count += ev.raw_byte_count;
        out_receipt->decoded_gdat_pixel_count += ev.decoded_pixel_count;
        out_receipt->raw_gdat_hash =
            dm2_v1_boot_packaged_capture_hash_step(
                out_receipt->raw_gdat_hash ? out_receipt->raw_gdat_hash
                                           : 0x32435257u,
                ev.raw_hash);
        out_receipt->decoded_gdat_hash =
            dm2_v1_boot_packaged_capture_hash_step(
                out_receipt->decoded_gdat_hash
                    ? out_receipt->decoded_gdat_hash
                    : 0x32434445u,
                ev.decoded_hash);
        hash = dm2_v1_boot_packaged_capture_hash_step(hash,
                                                      (uint32_t)creature);
        hash = dm2_v1_boot_packaged_capture_hash_step(hash,
                                                      (uint32_t)frame_count);
        hash = dm2_v1_boot_packaged_capture_hash_step(hash,
                                                      ev.raw_hash);
        hash = dm2_v1_boot_packaged_capture_hash_step(hash,
                                                      ev.decoded_hash);
        hash = dm2_v1_boot_packaged_capture_hash_step(
            hash, out_receipt->frame_parity_hash);
        if (out_receipt->materialized_creature_index_count >= 4) {
            break;
        }
    }
    /* skproject/SKWIN/SkWinCore.cpp GET_CREATURE_ANIMATION_FRAME consumes
     * creature action/sequence tables for runtime frame choice.
     * skproject/SKWINSPX/src/v4/skcrture.cpp:
     * GET_CREATURE_COMMAND_ANIMATION_V5 reads dtRaw8/0xfb, while
     * GET_ANIM_SEQUENCE_INFO_V5 and GET_CREATURE_ANIMATION_IMAGE_ID_V5 read
     * dtRaw7/0xfc and dtRaw7/0xfd.  Keep this as boot/render asset evidence:
     * it proves the real GDAT tables are present for creature rendering
     * without executing creature AI or combat. */
    for (int creature = 0; creature < 64; ++creature) {
        uint32_t before_hash = out_receipt->animation_table_hash;
        uint32_t before_count = out_receipt->animation_table_byte_count;
        int table_count = 0;
        if (dm2_v1_boot_runtime_typed_raw_gdat_hash_add(
                profile,
                DM2_GDAT_CATEGORY_CREATURES,
                creature,
                DM2_GDAT_ENTRY_TYPE_RAW8,
                DM2_GDAT_CREATURE_ANIM_ATTRIBUTION,
                &out_receipt->animation_table_hash,
                &out_receipt->animation_table_byte_count)) {
            ++out_receipt->animation_attribution_count;
            ++table_count;
        }
        if (dm2_v1_boot_runtime_typed_raw_gdat_hash_add(
                profile,
                DM2_GDAT_CATEGORY_CREATURES,
                creature,
                DM2_GDAT_ENTRY_TYPE_RAW7,
                DM2_GDAT_CREATURE_ANIM_INFO_SEQUENCE,
                &out_receipt->animation_table_hash,
                &out_receipt->animation_table_byte_count)) {
            ++out_receipt->animation_info_sequence_count;
            ++table_count;
        }
        if (dm2_v1_boot_runtime_typed_raw_gdat_hash_add(
                profile,
                DM2_GDAT_CATEGORY_CREATURES,
                creature,
                DM2_GDAT_ENTRY_TYPE_RAW7,
                DM2_GDAT_CREATURE_ANIM_FRAME_SEQUENCE,
                &out_receipt->animation_table_hash,
                &out_receipt->animation_table_byte_count)) {
            ++out_receipt->animation_frame_sequence_count;
            ++table_count;
        }
        if (table_count > 0) {
            out_receipt->animation_table_hash =
                dm2_v1_boot_packaged_capture_hash_step(
                    out_receipt->animation_table_hash,
                    (uint32_t)((creature << 8) | table_count));
        } else {
            out_receipt->animation_table_hash = before_hash;
            out_receipt->animation_table_byte_count = before_count;
        }
        if (table_count == 3) {
            ++out_receipt->animation_complete_creature_index_count;
            if (creature < 32) {
                out_receipt->animation_complete_creature_mask_low |=
                    (uint32_t)1u << creature;
            } else {
                out_receipt->animation_complete_creature_mask_high |=
                    (uint32_t)1u << (creature - 32);
            }
            out_receipt->animation_complete_creature_hash =
                dm2_v1_boot_packaged_capture_hash_step(
                    out_receipt->animation_complete_creature_hash
                        ? out_receipt->animation_complete_creature_hash
                        : 0x32434149u,
                    (uint32_t)creature);
        }
    }
    out_receipt->animation_table_ready =
        out_receipt->animation_attribution_count > 0 &&
        out_receipt->animation_info_sequence_count > 0 &&
        out_receipt->animation_frame_sequence_count > 0 &&
        out_receipt->animation_complete_creature_index_count > 0 &&
        out_receipt->animation_complete_creature_hash != 0u &&
        out_receipt->animation_table_hash != 0u &&
        out_receipt->animation_table_byte_count > 0u;
    if (out_receipt->min_frame_count == 9999) {
        out_receipt->min_frame_count = 0;
    }
    out_receipt->atlas_material_hash = hash;
    out_receipt->valid =
        out_receipt->graphics_dat_ready &&
        out_receipt->materialized_creature_index_count >= 4 &&
        out_receipt->frame_parity_matrix_count >=
            out_receipt->materialized_creature_index_count * 16 &&
        out_receipt->min_frame_count > 0 &&
        out_receipt->raw_gdat_hash != 0u &&
        out_receipt->raw_gdat_byte_count > 0u &&
        out_receipt->decoded_gdat_hash != 0u &&
        out_receipt->decoded_gdat_pixel_count > 0u &&
        out_receipt->animation_table_ready &&
        out_receipt->frame_parity_hash != 0u &&
        out_receipt->atlas_material_hash != 0u;
    return out_receipt->valid;
}

void dm2_v1_boot_complete_support_receipt_init(
    DM2_V1_CompleteSupportReceipt *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    dm2_v1_boot_startup_real_visual_capture_receipt_init(
        &receipt->startup_visual);
    dm2_v1_boot_runtime_hud_capture_receipt_init(&receipt->runtime_hud);
    dm2_v1_boot_creature_atlas_capture_receipt_init(&receipt->creature_atlas);
    receipt->status_scope = "DM2";
    receipt->status = "invalid";
}

int dm2_v1_boot_complete_support_receipt_from_runtime_state(
    DM2_V1_BootProfile *profile,
    int startup_menu_active,
    const char *startup_save_root,
    int resume_available,
    unsigned int slot_mask,
    int selected_row,
    int title_animation_tick,
    DM2_V1_CompleteSupportReceipt *out_receipt)
{
    uint32_t hash = 0x32414353u;
    const char *save_corpus_root = NULL;
    DM2_SKSaveCorpusReceipt save_corpus;
    DM2_OriginalSaveStateCorpusReceipt original_save_state_corpus;
    int startup_visual_ready;
    int runtime_hud_ready;
    int creature_atlas_ready;

    dm2_v1_boot_complete_support_receipt_init(out_receipt);
    if (!profile || !out_receipt) {
        return 0;
    }
    startup_visual_ready =
        dm2_v1_boot_startup_real_visual_capture_receipt_from_runtime_state(
            profile,
            startup_menu_active,
            startup_save_root,
            resume_available,
            slot_mask,
            selected_row,
            title_animation_tick,
            &out_receipt->startup_visual);
    runtime_hud_ready =
        dm2_v1_boot_runtime_hud_capture_receipt(
            profile,
            &out_receipt->runtime_hud);
    creature_atlas_ready =
        dm2_v1_boot_creature_atlas_capture_receipt(
            profile,
            &out_receipt->creature_atlas);
    memset(&save_corpus, 0, sizeof(save_corpus));
    memset(&original_save_state_corpus, 0, sizeof(original_save_state_corpus));
    save_corpus_root = (startup_save_root && startup_save_root[0])
        ? startup_save_root
        : profile->save_root;
    out_receipt->save_corpus_scan_complete =
        dm2_v1_sksave_corpus_scan_ordered(
            save_corpus_root,
            profile->platform == DM2_PLATFORM_MAC_EN ? 1 : 0,
            &save_corpus) ? 1 : 0;
    out_receipt->save_corpus_valid_candidate_count =
        (int)save_corpus.has_last_session +
        (int)save_corpus.has_last_session_backup +
        (int)save_corpus.valid_slot_count;
    out_receipt->save_corpus_importable_candidate_count =
        (int)save_corpus.importable_candidate_count;
    out_receipt->save_corpus_rejected_candidate_count =
        (int)save_corpus.import_rejected_candidate_count +
        (int)save_corpus.invalid_candidate_count;
    out_receipt->save_corpus_original_candidate_count =
        (int)save_corpus.original_envelope_candidate_count +
        (int)save_corpus.original_raw_candidate_count;
    out_receipt->save_corpus_valid_slot_mask =
        (unsigned int)save_corpus.valid_slot_mask;
    out_receipt->save_corpus_hash = 0x32534353u;
    out_receipt->save_corpus_hash = dm2_v1_boot_packaged_capture_hash_step(
        out_receipt->save_corpus_hash,
        (uint32_t)out_receipt->save_corpus_scan_complete);
    out_receipt->save_corpus_hash = dm2_v1_boot_packaged_capture_hash_step(
        out_receipt->save_corpus_hash,
        (uint32_t)out_receipt->save_corpus_valid_candidate_count);
    out_receipt->save_corpus_hash = dm2_v1_boot_packaged_capture_hash_step(
        out_receipt->save_corpus_hash,
        (uint32_t)out_receipt->save_corpus_importable_candidate_count);
    out_receipt->save_corpus_hash = dm2_v1_boot_packaged_capture_hash_step(
        out_receipt->save_corpus_hash,
        (uint32_t)out_receipt->save_corpus_rejected_candidate_count);
    out_receipt->save_corpus_hash = dm2_v1_boot_packaged_capture_hash_step(
        out_receipt->save_corpus_hash,
        (uint32_t)out_receipt->save_corpus_original_candidate_count);
    out_receipt->save_corpus_hash = dm2_v1_boot_packaged_capture_hash_step(
        out_receipt->save_corpus_hash,
        out_receipt->save_corpus_valid_slot_mask);
    out_receipt->save_corpus_original_state_scan_complete =
        dm2_v1_original_save_state_corpus_probe_ordered(
            save_corpus_root,
            profile->platform == DM2_PLATFORM_MAC_EN ? 1 : 0,
            &original_save_state_corpus) ? 1 : 0;
    out_receipt->save_corpus_original_state_list_complete =
        original_save_state_corpus.original_candidate_list_complete;
    out_receipt->save_corpus_original_state_candidate_count =
        original_save_state_corpus.original_candidate_count;
    out_receipt->save_corpus_original_state_parsed_candidate_count =
        original_save_state_corpus.parsed_candidate_count;
    out_receipt->save_corpus_original_state_rejected_candidate_count =
        original_save_state_corpus.rejected_candidate_count;
    out_receipt->save_corpus_original_state_hash =
        original_save_state_corpus.corpus_hash;
    /* SKProject's DM2_GAME_LOAD publishes only after READ_SKSAVE_DUNGEON,
     * possession continuations, special timer chains, SORT_TIMERS and the
     * actuator generator share one live owner (sksvgame.cpp:1415-1530).
     * Firestaff currently keeps that transaction fail-closed, so the corpus
     * probe above is evidence only and cannot satisfy this runtime gate. */
    out_receipt->save_corpus_original_game_load_owner_complete = 0;

    out_receipt->skproject_gdat_queries_ready =
        out_receipt->startup_visual.skproject_title_query_ready &&
        out_receipt->startup_visual.skproject_menu_query_ready;
    out_receipt->startup_title_menu_complete =
        startup_visual_ready &&
        out_receipt->startup_visual.valid &&
        out_receipt->startup_visual.title_menu_hud_visual_proof_ready &&
        out_receipt->startup_visual.full_title_frame_capture_ready &&
        out_receipt->startup_visual.menu_gdat_capture_ready &&
        out_receipt->startup_visual.menu_title_composite_capture_ready &&
        out_receipt->startup_visual.exact_title_timing_ready;
    out_receipt->startup_hud_handoff_complete =
        out_receipt->startup_visual.hud_handoff_capture_ready &&
        out_receipt->startup_visual.hud_suppressed_capture_ready &&
        out_receipt->startup_visual.suppress_game_hud &&
        !out_receipt->startup_visual.present_first_hud_frame;
    out_receipt->runtime_gdat_hud_complete =
        runtime_hud_ready &&
        out_receipt->runtime_hud.valid &&
        out_receipt->runtime_hud.first_runtime_hud_ready &&
        out_receipt->runtime_hud.real_gdat_portrait_ready &&
        out_receipt->runtime_hud.no_fallback_portraits &&
        out_receipt->runtime_hud.raw_gdat_runtime_portrait_count >= 4 &&
        out_receipt->runtime_hud.decoded_gdat_runtime_portrait_count >= 4;
    out_receipt->runtime_gdat_dungeon_complete =
        out_receipt->runtime_hud.real_gdat_core_render_ready &&
        out_receipt->runtime_hud.no_core_render_fallbacks &&
        out_receipt->runtime_hud.min_asset_floor_ceiling_count >= 2 &&
        out_receipt->runtime_hud.min_asset_wall_count > 0 &&
        out_receipt->runtime_hud.teleporter_map_chip_ready &&
        out_receipt->runtime_hud.dungeon_map_chip_ready &&
        out_receipt->runtime_hud.dungeon_map_chip_graphicsset_ready &&
        out_receipt->runtime_hud.dungeon_map_chip_wall_ready &&
        out_receipt->runtime_hud.dungeon_map_chip_floor_ready &&
        out_receipt->runtime_hud.wall_gfx_image_offsets_ready &&
        out_receipt->runtime_hud.interface_action_table_ready &&
        out_receipt->runtime_hud.interface_font_table_ready &&
        out_receipt->runtime_hud.interface_palette_ready &&
        out_receipt->runtime_hud.total_fallback_door_count == 0 &&
        out_receipt->runtime_hud.total_fallback_creature_count == 0 &&
        out_receipt->runtime_hud.total_fallback_item_count == 0 &&
        out_receipt->runtime_hud.total_fallback_creature_possession_item_count == 0 &&
        out_receipt->runtime_hud.total_fallback_carried_item_count == 0 &&
        out_receipt->runtime_hud.total_fallback_projectile_count == 0;
    out_receipt->runtime_gdat_map_chip_categories_complete =
        out_receipt->runtime_hud.dungeon_map_chip_graphicsset_ready &&
        out_receipt->runtime_hud.dungeon_map_chip_wall_ready &&
        out_receipt->runtime_hud.dungeon_map_chip_floor_ready &&
        out_receipt->runtime_hud.dungeon_map_chip_graphicsset_raw_hash != 0u &&
        out_receipt->runtime_hud.dungeon_map_chip_wall_raw_hash != 0u &&
        out_receipt->runtime_hud.dungeon_map_chip_floor_raw_hash != 0u &&
        out_receipt->runtime_hud.dungeon_map_chip_graphicsset_decoded_hash != 0u &&
        out_receipt->runtime_hud.dungeon_map_chip_wall_decoded_hash != 0u &&
        out_receipt->runtime_hud.dungeon_map_chip_floor_decoded_hash != 0u &&
        (!out_receipt->runtime_hud.graphicsset_word_values_ready ||
         (out_receipt->runtime_hud.graphicsset_word_values_hash != 0u &&
          out_receipt->runtime_hud.graphicsset_word_values_query_count >= 2u &&
          (out_receipt->runtime_hud.graphicsset_word_values_present_mask &
           DM2_V1_GRAPHICSSET_SCENE_ADMISSION_PRESENT_MASK) ==
              DM2_V1_GRAPHICSSET_SCENE_ADMISSION_PRESENT_MASK)) &&
        out_receipt->runtime_hud.wall_gfx_image_offsets_ready &&
        out_receipt->runtime_hud.wall_gfx_image_offsets_hash != 0u &&
        out_receipt->runtime_hud.wall_gfx_image_offsets_query_count > 0u &&
        out_receipt->runtime_hud.wall_gfx_image_offsets_nonzero_count > 0u &&
        out_receipt->runtime_hud.wall_gfx_image_offsets_present_mask != 0u;
    out_receipt->runtime_gdat_interface_placement_complete =
        out_receipt->runtime_hud.wall_gfx_image_offsets_ready &&
        out_receipt->runtime_hud.wall_gfx_image_offsets_hash != 0u &&
        (!out_receipt->runtime_hud.interface_rect14_ready ||
         (out_receipt->runtime_hud.interface_rect14_stride == 14u &&
          out_receipt->runtime_hud.interface_rect14_row_count > 0u &&
          out_receipt->runtime_hud.interface_rect14_hash != 0u &&
          out_receipt->runtime_hud.interface_rect14_byte_count ==
              out_receipt->runtime_hud.interface_rect14_row_count * 14u &&
          out_receipt->runtime_hud.interface_rect14_image_field_count > 0u &&
          out_receipt->runtime_hud.interface_rect14_stretch_field_count > 0u &&
          out_receipt->runtime_hud.interface_rect14_placement_plan_ready &&
          out_receipt->runtime_hud.interface_rect14_placement_hash != 0u &&
          out_receipt->runtime_hud.interface_rect14_placement_count >=
              out_receipt->runtime_hud.interface_rect14_row_count &&
          out_receipt->runtime_hud.interface_rect14_rotated_cell_mask != 0u &&
          out_receipt->runtime_hud.interface_rect14_max_stretched_size > 0u)) &&
        out_receipt->runtime_hud.interface_font_table_ready &&
        out_receipt->runtime_hud.interface_font_table_byte_count == 0x300u &&
        out_receipt->runtime_hud.interface_font_table_row_count == 6u &&
        out_receipt->runtime_hud.interface_font_table_char_count == 128u &&
        out_receipt->runtime_hud.interface_font_table_printable_char_count > 0u &&
        out_receipt->runtime_hud.interface_palette_ready &&
        out_receipt->runtime_hud.interface_palette_hash != 0u &&
        out_receipt->runtime_hud.interface_palette_irgb_color_count > 0u &&
        out_receipt->runtime_hud.interface_palette_pal16_color_count > 0u;
    out_receipt->runtime_creature_atlas_complete =
        creature_atlas_ready &&
        out_receipt->creature_atlas.valid &&
        out_receipt->creature_atlas.materialized_creature_index_count >= 4 &&
        out_receipt->creature_atlas.frame_parity_matrix_count >=
            out_receipt->creature_atlas.materialized_creature_index_count * 16 &&
        out_receipt->creature_atlas.min_frame_count > 0 &&
        out_receipt->creature_atlas.raw_gdat_hash != 0u &&
        out_receipt->creature_atlas.decoded_gdat_hash != 0u &&
        out_receipt->creature_atlas.animation_table_ready &&
        out_receipt->creature_atlas.frame_parity_hash != 0u;
    out_receipt->runtime_gdat_direction_breadth_complete =
        out_receipt->runtime_hud.render_sample_count == 4 &&
        out_receipt->runtime_hud.render_success_count == 4 &&
        out_receipt->runtime_hud.sampled_direction_mask == 0x0f &&
        out_receipt->runtime_hud.runtime_direction_mask == 0x0f &&
        out_receipt->runtime_hud.runtime_turn_count == 4 &&
        out_receipt->runtime_hud.unique_frame_hash_count > 0;
    out_receipt->no_fallback_title_or_runtime_visuals =
        out_receipt->startup_visual.no_fallback_title_blit &&
        out_receipt->runtime_hud.no_fallback_portraits &&
        out_receipt->runtime_hud.no_core_render_fallbacks;
    out_receipt->raw_gdat_capture_complete =
        out_receipt->startup_visual.raw_gdat_capture_ready &&
        out_receipt->startup_visual.runtime_hud_raw_gdat_capture_ready &&
        out_receipt->runtime_hud.raw_gdat_runtime_hud_capture_ready &&
        out_receipt->runtime_hud.raw_gdat_runtime_interface_count >= 4 &&
        out_receipt->runtime_hud.raw_gdat_runtime_portrait_hash != 0u &&
        out_receipt->runtime_hud.raw_gdat_runtime_core_hash != 0u;
    out_receipt->decoded_gdat_capture_complete =
        out_receipt->startup_visual.runtime_hud_decoded_gdat_capture_ready &&
        out_receipt->runtime_hud.decoded_gdat_runtime_hud_capture_ready &&
        out_receipt->runtime_hud.decoded_gdat_runtime_interface_count >= 4 &&
        out_receipt->runtime_hud.decoded_gdat_runtime_portrait_hash != 0u &&
        out_receipt->runtime_hud.decoded_gdat_runtime_core_hash != 0u;

    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->startup_visual.packaged_visual_capture_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud.combined_frame_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->runtime_hud.render_sample_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->runtime_hud.min_asset_portrait_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->runtime_hud.min_asset_floor_ceiling_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->runtime_hud.min_asset_wall_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->runtime_hud.total_asset_item_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->runtime_hud.total_fallback_item_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->runtime_hud.total_asset_carried_item_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->runtime_hud.total_fallback_carried_item_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud.raw_gdat_runtime_portrait_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud.decoded_gdat_runtime_portrait_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud.dungeon_map_chip_graphicsset_raw_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud.dungeon_map_chip_wall_raw_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud.dungeon_map_chip_floor_raw_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud.graphicsset_word_values_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud.graphicsset_word_values_present_mask);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud.wall_gfx_image_offsets_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud.wall_gfx_image_offsets_present_mask);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud.interface_rect14_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud.interface_rect14_row_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud.interface_rect14_placement_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud.interface_rect14_placement_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud.interface_palette_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud.interface_palette_irgb_color_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->runtime_hud.interface_palette_pal16_color_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->creature_atlas.atlas_material_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->creature_atlas.frame_parity_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->save_corpus_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->save_corpus_original_state_scan_complete);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->save_corpus_original_state_list_complete);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->save_corpus_original_state_candidate_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->save_corpus_original_state_parsed_candidate_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->save_corpus_original_state_rejected_candidate_count);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, out_receipt->save_corpus_original_state_hash);
    hash = dm2_v1_boot_packaged_capture_hash_step(
        hash, (uint32_t)out_receipt->save_corpus_original_game_load_owner_complete);
    out_receipt->complete_support_hash = hash;

    /* skproject/SKWIN T520/T560 consumes GDAT title/menu, HUD, and dungeon
     * draw paths as one runtime contract. Firestaff only reports complete
     * DM2 support when startup and live dungeon rendering are backed by real
     * GDAT material, no legacy visual fallback remains, and at least one
     * original SKSave candidate has been parsed into source-owned state. */
    out_receipt->complete_support_ready =
        out_receipt->skproject_gdat_queries_ready &&
        out_receipt->startup_title_menu_complete &&
        out_receipt->startup_hud_handoff_complete &&
        out_receipt->runtime_gdat_hud_complete &&
        out_receipt->runtime_gdat_dungeon_complete &&
        out_receipt->runtime_gdat_map_chip_categories_complete &&
        out_receipt->runtime_gdat_interface_placement_complete &&
        out_receipt->runtime_creature_atlas_complete &&
        out_receipt->runtime_gdat_direction_breadth_complete &&
        out_receipt->no_fallback_title_or_runtime_visuals &&
        out_receipt->raw_gdat_capture_complete &&
        out_receipt->decoded_gdat_capture_complete &&
        out_receipt->save_corpus_scan_complete &&
        out_receipt->save_corpus_original_state_scan_complete &&
        out_receipt->save_corpus_original_state_list_complete &&
        out_receipt->save_corpus_original_state_candidate_count > 0 &&
        out_receipt->save_corpus_original_state_parsed_candidate_count > 0 &&
        out_receipt->save_corpus_original_state_rejected_candidate_count == 0 &&
        out_receipt->save_corpus_original_state_hash != 0u &&
        out_receipt->save_corpus_original_game_load_owner_complete &&
        out_receipt->complete_support_hash != 0u;
    out_receipt->valid = out_receipt->complete_support_ready;
    out_receipt->status_scope = "DM2";
    out_receipt->status = out_receipt->complete_support_ready
        ? "complete-support-ready"
        : (out_receipt->skproject_gdat_queries_ready &&
           out_receipt->startup_title_menu_complete &&
           out_receipt->startup_hud_handoff_complete &&
           out_receipt->runtime_gdat_hud_complete &&
           out_receipt->runtime_gdat_dungeon_complete &&
           out_receipt->runtime_gdat_map_chip_categories_complete &&
           out_receipt->runtime_gdat_interface_placement_complete &&
           out_receipt->runtime_creature_atlas_complete &&
           out_receipt->runtime_gdat_direction_breadth_complete &&
           out_receipt->no_fallback_title_or_runtime_visuals &&
           out_receipt->raw_gdat_capture_complete &&
           out_receipt->decoded_gdat_capture_complete)
        ? "incomplete-game-load-owner"
        : out_receipt->runtime_gdat_dungeon_complete
        ? "incomplete-startup-gdat"
        : "incomplete-runtime-gdat";
    return 1;
}

static const char *dm2_v1_boot_startup_prepare_host_status(
    DM2_V1_BootStartupPrepareResult result)
{
    /* SKProject c_gui_draw/DM2_DIALOGUE owns player-facing startup status.
     * The compatibility layer has no authenticated status-panel producer,
     * so a host-authored English label is not a valid failure receipt. Keep
     * the structured prepare_result for control flow and diagnostics, but
     * leave the visible status channel empty until the original GUI route is
     * bound. */
    (void)result;
    return NULL;
}

static void dm2_v1_boot_startup_set_failure_status(
    DM2_V1_BootStartupPrepareResult result,
    DM2_V1_BootStartupLaunch *launch)
{
    if (!launch) {
        return;
    }
    launch->failure_status_scope = "BOOT";
    launch->failure_status = dm2_v1_boot_startup_prepare_host_status(result);
}

int dm2_v1_boot_startup_prepare_failure_host_receipt(
    const DM2_V1_BootStartupLaunch *launch,
    DM2_V1_StartupHostReceipt *out_receipt)
{
    DM2_V1_BootStartupPrepareResult result =
        DM2_V1_BOOT_STARTUP_PREPARE_BAD_INPUT;
    if (!out_receipt) {
        return 0;
    }
    memset(out_receipt, 0, sizeof(*out_receipt));
    out_receipt->input_result = DM2_V1_STARTUP_HOST_INPUT_IGNORED;
    out_receipt->status_scope = "BOOT";
    out_receipt->status = dm2_v1_boot_startup_prepare_host_status(result);
    if (launch) {
        result = launch->prepare_result;
        out_receipt->status_scope =
            launch->failure_status_scope ? launch->failure_status_scope
                                         : "BOOT";
        out_receipt->status =
            launch->failure_status
                ? launch->failure_status
                : dm2_v1_boot_startup_prepare_host_status(result);
    }
    return 1;
}

/* M12 preserves archive provenance as "archive.zip::member".  The FM Towns
 * English companion is text-only auxiliary media, but it still has to retain
 * that provenance: materialising it beside the CD would violate the mounted
 * media contract.  ZIP extraction here is bounded and RAM-only; the bytes
 * are immediately MD5-checked before GDAT parsing.
 *
 * The normal DOS archive has `data/graphics.dat`; callers may also retain an
 * original uppercase member spelling. firestaff_zip_extract_by_name()
 * deliberately matches the final member name case-insensitively, which is
 * sufficient after the canonical PC-English content hash below is checked.
 */
static int dm2_v1_boot_read_english_companion(
    const char *path, uint8_t **out_bytes, size_t *out_size)
{
    static const char expected_md5[] = "25247ede4dabb6a71e5dabdfbcd5907d";
    const char *separator;
    char actual_md5[33];

    if (!path || !out_bytes || !out_size) return 0;
    *out_bytes = NULL;
    *out_size = 0u;
    separator = strstr(path, "::");
    if (separator) {
        char archive_path[1024];
        const char *member = separator + 2;
        const char *basename = strrchr(member, '/');
        size_t archive_length = (size_t)(separator - path);

        if (archive_length == 0u || archive_length >= sizeof(archive_path) ||
            member[0] == '\0') return 0;
        memcpy(archive_path, path, archive_length);
        archive_path[archive_length] = '\0';
        if (basename) ++basename;
        else basename = member;
        /* The supplied PC-DOS ZIP calls this data/graphics.dat, while callers
         * may also use an uppercase virtual spelling. ZIP member lookup and
         * the canonical content hash below are both case-insensitive/source-
         * bound, so do not reject either spelling before verification. */
        if (strcasecmp(basename, "graphics.dat") != 0 ||
            firestaff_zip_extract_by_name(archive_path, basename,
                                          out_bytes, out_size) != 0 ||
            !*out_bytes || *out_size == 0u ||
            *out_size > 64u * 1024u * 1024u) {
            free(*out_bytes);
            *out_bytes = NULL;
            *out_size = 0u;
            return 0;
        }
        dm2_md5_bytes_hex(*out_bytes, *out_size, actual_md5);
        if (strcmp(actual_md5, expected_md5) != 0) {
            free(*out_bytes);
            *out_bytes = NULL;
            *out_size = 0u;
            return 0;
        }
        return 1;
    }
    /* The launcher may pass the authenticated PC-English companion as the
     * archive path itself. Preserve the archive as the provenance owner and
     * select only the source member; do not unpack beside the FM Towns tree
     * or fall back to a sibling GRAPHICS.DAT. */
    {
        size_t path_len = strlen(path);
        if (path_len >= 4u &&
            strcasecmp(path + path_len - 4u, ".zip") == 0) {
            char virtual_path[1200];
            if (snprintf(virtual_path, sizeof(virtual_path),
                         "%s::data/graphics.dat", path) <= 0 ||
                strlen(virtual_path) >= sizeof(virtual_path))
                return 0;
            return dm2_v1_boot_read_english_companion(
                virtual_path, out_bytes, out_size);
        }
    }
    if (!asset_file_matches_md5(path, expected_md5) ||
        !dm2_v1_boot_read_asset_bytes(path, 64L * 1024L * 1024L,
                                      out_bytes, out_size) ||
        !*out_bytes || *out_size == 0u) {
        free(*out_bytes);
        *out_bytes = NULL;
        *out_size = 0u;
        return 0;
    }
    /* Bind the admitted payload to the bytes that will be parsed. The file
     * check above discovers a user-owned loose file; this second check closes
     * the interval before the RAM-only companion reaches the GDAT reader. */
    dm2_md5_bytes_hex(*out_bytes, *out_size, actual_md5);
    if (strcmp(actual_md5, expected_md5) != 0) {
        free(*out_bytes);
        *out_bytes = NULL;
        *out_size = 0u;
        return 0;
    }
    return 1;
}

int dm2_v1_boot_startup_launch_alloc_with_language(
    const char *data_dir,
    const char *english_companion_graphics_path,
    int language_index,
    DM2_V1_BootStartupLaunch *out_launch) {
    DM2_V1_BootProfile *profile;
    uint8_t *english_companion = NULL;
    size_t english_companion_size = 0u;
    if (!out_launch) return 0;
    memset(out_launch, 0, sizeof(*out_launch));
    if (!data_dir || data_dir[0] == '\0') {
        out_launch->prepare_result = DM2_V1_BOOT_STARTUP_PREPARE_BAD_INPUT;
        dm2_v1_boot_startup_set_failure_status(out_launch->prepare_result,
                                               out_launch);
        return 0;
    }
    profile = (DM2_V1_BootProfile *)calloc(1, sizeof(*profile));
    if (!profile) {
        out_launch->prepare_result = DM2_V1_BOOT_STARTUP_PREPARE_OOM;
        dm2_v1_boot_startup_set_failure_status(out_launch->prepare_result,
                                               out_launch);
        return 0;
    }
    dm2_v1_boot_profile_init(profile);
    if (dm2_v1_boot_scan_assets(profile, data_dir) != 0) {
        out_launch->prepare_result = DM2_V1_BOOT_STARTUP_PREPARE_SCAN_FAILED;
        dm2_v1_boot_startup_set_failure_status(out_launch->prepare_result,
                                               out_launch);
        free(profile);
        return 0;
    }
    if (!profile->assets_verified) {
        out_launch->prepare_result =
            DM2_V1_BOOT_STARTUP_PREPARE_UNVERIFIED_ASSETS;
        dm2_v1_boot_startup_set_failure_status(out_launch->prepare_result,
                                               out_launch);
        dm2_v1_boot_cleanup(profile);
        free(profile);
        return 0;
    }
    /* The Towns retail disc is Japanese.  The host launcher locale is not a
     * game-data locale: the built-in keyed bridge supplies canonical gettext
     * entries from the selected Towns media alone.  A caller may additionally
     * provide a verified PC-English GDAT only for diagnostic cross-checking;
     * it is optional and must never become a selected-media fallback. */
    if (profile->platform == DM2_PLATFORM_FMTOWNS_JA &&
        english_companion_graphics_path &&
        english_companion_graphics_path[0] != '\0') {
        if (!dm2_v1_boot_read_english_companion(
                english_companion_graphics_path, &english_companion,
                &english_companion_size)) {
            out_launch->prepare_result = DM2_V1_BOOT_STARTUP_PREPARE_UNVERIFIED_ASSETS;
            dm2_v1_boot_startup_set_failure_status(out_launch->prepare_result,
                                                   out_launch);
            dm2_v1_boot_cleanup(profile);
            free(profile);
            return 0;
        }
    }
    dm2_v1_boot_set_save_root(profile, NULL);
    if (dm2_v1_boot_enter_game(profile) != 0) {
        out_launch->prepare_result =
            DM2_V1_BOOT_STARTUP_PREPARE_ENTER_GAME_FAILED;
        dm2_v1_boot_startup_set_failure_status(out_launch->prepare_result,
                                               out_launch);
        dm2_v1_boot_cleanup(profile);
        free(english_companion);
        free(profile);
        return 0;
    }
    /* SKULL.ASM T520/T560: the verified boot profile owns the V1 game
     * state, so bind the runtime singleton here before M11 applies resume
     * or startup-session state. */
    if (!dm2_v1_runtime_bind_boot_profile(profile)) {
        out_launch->prepare_result =
            DM2_V1_BOOT_STARTUP_PREPARE_RUNTIME_BIND_FAILED;
        dm2_v1_boot_startup_set_failure_status(out_launch->prepare_result,
                                               out_launch);
        dm2_v1_boot_cleanup(profile);
        free(english_companion);
        free(profile);
        return 0;
    }
    if (english_companion &&
        (!dm2_v1_runtime_bind_fmtowns_english_text_companion(
             english_companion, english_companion_size) ||
         !dm2_v1_boot_fmtowns_english_text_overlay_complete(profile))) {
        out_launch->prepare_result = DM2_V1_BOOT_STARTUP_PREPARE_UNVERIFIED_ASSETS;
        dm2_v1_boot_startup_set_failure_status(out_launch->prepare_result,
                                               out_launch);
        free(english_companion);
        dm2_v1_boot_cleanup(profile);
        free(profile);
        return 0;
    }
    /* Japanese is an explicit presentation choice. Every other selected
     * locale uses the reviewed GDAT-keyed English bridge and then gettext;
     * the Towns disc remains the sole game-data owner. */
    if (!english_companion && profile->platform == DM2_PLATFORM_FMTOWNS_JA &&
        language_index != 4 &&
        !dm2_v1_runtime_bind_fmtowns_builtin_l10n_overlay()) {
        out_launch->prepare_result = DM2_V1_BOOT_STARTUP_PREPARE_UNVERIFIED_ASSETS;
        dm2_v1_boot_startup_set_failure_status(out_launch->prepare_result,
                                               out_launch);
        dm2_v1_boot_cleanup(profile);
        free(profile);
        return 0;
    }
    free(english_companion);
    out_launch->profile = profile;
    out_launch->prepare_result = DM2_V1_BOOT_STARTUP_PREPARE_OK;
    out_launch->runtime_bound = 1;
    return 1;
}

int dm2_v1_boot_startup_launch_alloc(
    const char *data_dir,
    DM2_V1_BootStartupLaunch *out_launch)
{
    return dm2_v1_boot_startup_launch_alloc_with_language(
        data_dir, NULL, -1, out_launch);
}

int dm2_v1_boot_startup_launch_detach_runtime(
    DM2_V1_BootStartupLaunch *launch,
    DM2_V1_BootStartupRuntimeReceipt *out_receipt)
{
    if (!out_receipt) {
        return 0;
    }
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!launch || !launch->profile) {
        return 0;
    }
    out_receipt->profile = launch->profile;
    out_receipt->dm2_state = launch->profile->dm2_state;
    snprintf(out_receipt->boot_asset_md5,
             sizeof(out_receipt->boot_asset_md5),
             "%s",
             launch->profile->graphics_md5);
    snprintf(out_receipt->dungeon_path,
             sizeof(out_receipt->dungeon_path),
             "%s",
             launch->profile->dungeon_path[0]
                 ? launch->profile->dungeon_path
                 : "DUNGEON.DAT");
    snprintf(out_receipt->title,
             sizeof(out_receipt->title),
             "%s",
             "DUNGEON MASTER II: SKULLKEEP");
    snprintf(out_receipt->source_id,
             sizeof(out_receipt->source_id),
             "%s",
             "dm2");
    out_receipt->initialize_v2_runtime = 1;
    out_receipt->initialize_hud_runtime = 1;
    out_receipt->initialize_touch_runtime = 1;
    launch->profile = NULL;
    return 1;
}

void dm2_v1_boot_startup_launch_cleanup(
    DM2_V1_BootStartupLaunch *launch) {
    if (!launch) return;
    if (launch->profile) {
        dm2_v1_boot_cleanup(launch->profile);
        free(launch->profile);
    }
    memset(launch, 0, sizeof(*launch));
}

int dm2_v1_boot_hud_core_asset_address(int field,
                                       int *out_category,
                                       int *out_index,
                                       int *out_field)
{
    if (!out_category || !out_index || !out_field ||
        field < 0 || field > DM2_V1_VIEWPORT_GFX_HUD_CORE_FIELD_MASK) {
        return 0;
    }
    /* Only the source-backed HUD pieces below have GDAT addresses.
     * An unknown logical field must never fall through to interface 0. */
    if (field != DM2_V1_VIEWPORT_GFX_HUD_CORE_TOP_BAR &&
        field != DM2_V1_VIEWPORT_GFX_HUD_CORE_ACTION_STRIP &&
        field != DM2_V1_VIEWPORT_GFX_HUD_CORE_GOLD_BOX &&
        field != DM2_V1_VIEWPORT_GFX_HUD_CORE_PORTRAIT_PANEL &&
        !(field >= DM2_V1_VIEWPORT_GFX_HUD_CORE_ACTION_ICON_BASE &&
          field < DM2_V1_VIEWPORT_GFX_HUD_CORE_ACTION_ICON_BASE +
                      DM2_V1_HUD_ACTION_ICON_COUNT)) {
        return 0;
    }

    *out_category = DM2_GDAT_CATEGORY_INTERFACE_GENERAL;
    *out_index = 0;
    *out_field = field;

    /* skproject/SKWINSPX loads the base interface tables with
     * LOAD_GDAT_INTERFACE_00_02, then draws HUD pieces through
     * QUERY_GDAT_IMAGE_ENTRY_BUFF(1, subcat, field).  PC DM2 stores these
     * core HUD images under subcategories 2-7 rather than index 0. */
    if (field == DM2_V1_VIEWPORT_GFX_HUD_CORE_TOP_BAR) {
        *out_index = 6;
        *out_field = 0x00;
    } else if (field == DM2_V1_VIEWPORT_GFX_HUD_CORE_ACTION_STRIP) {
        *out_index = 5;
        *out_field = 0x0b;
    } else if (field == DM2_V1_VIEWPORT_GFX_HUD_CORE_GOLD_BOX) {
        *out_index = 2;
        *out_field = 0x03;
    } else if (field == DM2_V1_VIEWPORT_GFX_HUD_CORE_PORTRAIT_PANEL) {
        *out_index = 4;
        *out_field = 0x01;
    } else if (field >= DM2_V1_VIEWPORT_GFX_HUD_CORE_ACTION_ICON_BASE &&
               field < DM2_V1_VIEWPORT_GFX_HUD_CORE_ACTION_ICON_BASE +
                           DM2_V1_HUD_ACTION_ICON_COUNT) {
        *out_index = 3;
        *out_field =
            0x02 + (field - DM2_V1_VIEWPORT_GFX_HUD_CORE_ACTION_ICON_BASE);
    }
    return 1;
}

int dm2_v1_boot_viewport_asset_fetch(void *user,
                                     int gdat_index,
                                     const uint8_t **out_pixels,
                                     int *out_w,
                                     int *out_h,
                                     int *out_stride) {
    DM2_V1_BootProfile *profile = (DM2_V1_BootProfile *)user;
    DM2_V1_BootGraphicsDat *gfx;
    uint8_t **cache_pixels;
    int *cache_w;
    int *cache_h;
    DM2_ImageFormat fmt = DM2_IMG_FMT_UNKNOWN;
    int category;
    int index;
    int field;
    int wall_button_key = 0;

    if (out_pixels) *out_pixels = NULL;
    if (out_w) *out_w = 0;
    if (out_h) *out_h = 0;
    if (out_stride) *out_stride = 0;
    if (!profile || !profile->graphics_dat) return -1;
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;

    /* Bound each packed sprite range before masking its category. A masked
     * category alone can reinterpret an item address as a projectile. */
    if (dm2_v1_viewport_scene_material_graphic_address(
            gdat_index, &index, &field)) {
        if (index >= DM2_GDAT_SCENE_MATERIAL_CACHE_LIMIT) return -1;
        cache_pixels = &gfx->scene_material_pixels[index][field];
        cache_w = &gfx->scene_material_w[index][field];
        cache_h = &gfx->scene_material_h[index][field];
        category = DM2_GDAT_CATEGORY_GRAPHICSSET;
    } else if (gdat_index == dm2_v1_viewport_dialogue_box_graphic_index()) {
        cache_pixels = &gfx->dialogue_box_pixels;
        cache_w = &gfx->dialogue_box_w;
        cache_h = &gfx->dialogue_box_h;
        category = DM2_GDAT_CATEGORY_DIALOG_BOXES;
        index = DM2_V1_DIALOGUE_BOX_INDEX;
        field = DM2_V1_DIALOGUE_BOX_FIELD;
    } else if (gdat_index == DM2_V1_VIEWPORT_GFX_TELEPORTER_MAP_CHIP) {
        cache_pixels = &gfx->teleporter_pixels;
        cache_w = &gfx->teleporter_w;
        cache_h = &gfx->teleporter_h;
        category = DM2_GDAT_CATEGORY_TELEPORTERS;
        index = 0;
        field = DM2_GDAT_IMG_MAP_CHIP;
    } else if (dm2_v1_viewport_floor_gfx_map_chip_graphic_address(
                   gdat_index, &index)) {
        cache_pixels = &gfx->floor_gfx_map_chip_pixels[index];
        cache_w = &gfx->floor_gfx_map_chip_w[index];
        cache_h = &gfx->floor_gfx_map_chip_h[index];
        category = DM2_GDAT_CATEGORY_FLOOR_GFX;
        field = DM2_GDAT_IMG_MAP_CHIP;
    } else if (dm2_v1_viewport_wall_gfx_map_chip_graphic_address(
                   gdat_index, &index)) {
        cache_pixels = &gfx->wall_gfx_map_chip_pixels[index];
        cache_w = &gfx->wall_gfx_map_chip_w[index];
        cache_h = &gfx->wall_gfx_map_chip_h[index];
        category = DM2_GDAT_CATEGORY_WALL_GFX;
        field = DM2_GDAT_IMG_MAP_CHIP;
    } else if (dm2_v1_viewport_door_map_chip_graphic_address(
                   gdat_index, &index)) {
        cache_pixels = &gfx->door_map_chip_pixels[index];
        cache_w = &gfx->door_map_chip_w[index];
        cache_h = &gfx->door_map_chip_h[index];
        category = DM2_GDAT_CATEGORY_DOORS;
        field = DM2_GDAT_IMG_MAP_CHIP;
    } else if (gdat_index == DM2_V1_VIEWPORT_GFX_CEILING ||
               gdat_index == DM2_V1_VIEWPORT_GFX_FLOOR) {
        int material_field = gdat_index == DM2_V1_VIEWPORT_GFX_CEILING ?
            DM2_GDAT_GFXSET_CEIL : DM2_GDAT_GFXSET_FLOOR;
        cache_pixels = &gfx->scene_material_pixels[0][material_field];
        cache_w = &gfx->scene_material_w[0][material_field];
        cache_h = &gfx->scene_material_h[0][material_field];
        category = DM2_GDAT_CATEGORY_GRAPHICSSET;
        index = 0;
        field = material_field;
    } else if (dm2_v1_viewport_wall_graphic_address(
                   gdat_index, &index, &field)) {
        if (field < 0 || field >= DM2_GDAT_WALL_FIELD_CACHE_LIMIT) {
            return -1;
        }
        if (gfx->wall_pixels[field] && gfx->wall_keys[field] != gdat_index) {
            dm2_v1_asset_free_pixels(gfx->wall_pixels[field]);
            gfx->wall_pixels[field] = NULL;
            gfx->wall_w[field] = 0;
            gfx->wall_h[field] = 0;
        }
        cache_pixels = &gfx->wall_pixels[field];
        cache_w = &gfx->wall_w[field];
        cache_h = &gfx->wall_h[field];
        category = DM2_GDAT_CATEGORY_GRAPHICSSET;
        gfx->wall_keys[field] = gdat_index;
    } else if (dm2_v1_viewport_weather_environment_graphic_address(
                   gdat_index, &index, &field)) {
        int slot = -1;
        if (index < 0 || index >= DM2_GDAT_SCENE_MATERIAL_CACHE_LIMIT ||
            field < (int)DM2_V1_WEATHER_BOLT_CMD_BASE ||
            field > (int)DM2_V1_WEATHER_RAIN_STORM_CMD) {
            return -1;
        }
        for (int i = 0; i < (int)DM2_V1_WEATHER_COMMAND_COUNT; ++i) {
            if (gfx->weather_environment_pixels[i] &&
                gfx->weather_environment_keys[i] == gdat_index) {
                slot = i;
                break;
            }
            if (slot < 0 && !gfx->weather_environment_pixels[i]) {
                slot = i;
            }
        }
        if (slot < 0) {
            slot = (index + field) % (int)DM2_V1_WEATHER_COMMAND_COUNT;
            dm2_v1_asset_free_pixels(gfx->weather_environment_pixels[slot]);
            gfx->weather_environment_pixels[slot] = NULL;
            gfx->weather_environment_w[slot] = 0;
            gfx->weather_environment_h[slot] = 0;
        }
        cache_pixels = &gfx->weather_environment_pixels[slot];
        cache_w = &gfx->weather_environment_w[slot];
        cache_h = &gfx->weather_environment_h[slot];
        gfx->weather_environment_keys[slot] = gdat_index;
        category = DM2_GDAT_CATEGORY_ENVIRONMENT;
    } else if (gdat_index <= DM2_V1_VIEWPORT_GFX_PROJECTILE_FIELD_BASE &&
               DM2_V1_VIEWPORT_GFX_PROJECTILE_FIELD_BASE - gdat_index <
                   ((DM2_GDAT_CATEGORY_MISCELLANEOUS + 1) <<
                    DM2_V1_VIEWPORT_GFX_PROJECTILE_CATEGORY_SHIFT) &&
               (((DM2_V1_VIEWPORT_GFX_PROJECTILE_FIELD_BASE - gdat_index) >>
                 DM2_V1_VIEWPORT_GFX_PROJECTILE_CATEGORY_SHIFT) & 0xff) >=
                   DM2_GDAT_CATEGORY_SPELL_MISSILES &&
               (((DM2_V1_VIEWPORT_GFX_PROJECTILE_FIELD_BASE - gdat_index) >>
                 DM2_V1_VIEWPORT_GFX_PROJECTILE_CATEGORY_SHIFT) & 0xff) <=
                   DM2_GDAT_CATEGORY_MISCELLANEOUS) {
        int packed = DM2_V1_VIEWPORT_GFX_PROJECTILE_FIELD_BASE - gdat_index;
        int slot = -1;
        category = (packed >> DM2_V1_VIEWPORT_GFX_PROJECTILE_CATEGORY_SHIFT) & 0xff;
        index = (packed >> DM2_V1_VIEWPORT_GFX_PROJECTILE_INDEX_SHIFT) & 0xff;
        field = DM2_GDAT_IMG_MAP_CHIP;
        for (int i = 0; i < DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT; ++i) {
            if (gfx->projectile_pixels[i] &&
                gfx->projectile_keys[i] == gdat_index) {
                slot = i;
                break;
            }
            if (slot < 0 && !gfx->projectile_pixels[i]) {
                slot = i;
            }
        }
        if (slot < 0) {
            slot = (category + index) % DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT;
            dm2_v1_asset_free_pixels(gfx->projectile_pixels[slot]);
            gfx->projectile_pixels[slot] = NULL;
            gfx->projectile_w[slot] = 0;
            gfx->projectile_h[slot] = 0;
        }
        cache_pixels = &gfx->projectile_pixels[slot];
        cache_w = &gfx->projectile_w[slot];
        cache_h = &gfx->projectile_h[slot];
        gfx->projectile_keys[slot] = gdat_index;
    } else if (gdat_index <= DM2_V1_VIEWPORT_GFX_ITEM_FIELD_BASE &&
               DM2_V1_VIEWPORT_GFX_ITEM_FIELD_BASE - gdat_index <
                   ((DM2_GDAT_CATEGORY_MISCELLANEOUS + 1) <<
                    DM2_V1_VIEWPORT_GFX_ITEM_CATEGORY_SHIFT) &&
               ((((DM2_V1_VIEWPORT_GFX_ITEM_FIELD_BASE - gdat_index) >>
                  DM2_V1_VIEWPORT_GFX_ITEM_CATEGORY_SHIFT) & 0xff) ==
                    DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
                (((DM2_V1_VIEWPORT_GFX_ITEM_FIELD_BASE - gdat_index) >>
                  DM2_V1_VIEWPORT_GFX_ITEM_CATEGORY_SHIFT) & 0xff) >=
                    DM2_GDAT_CATEGORY_WEAPONS) &&
               (((DM2_V1_VIEWPORT_GFX_ITEM_FIELD_BASE - gdat_index) >>
                 DM2_V1_VIEWPORT_GFX_ITEM_CATEGORY_SHIFT) & 0xff) <=
                   DM2_GDAT_CATEGORY_MISCELLANEOUS) {
        int packed = DM2_V1_VIEWPORT_GFX_ITEM_FIELD_BASE - gdat_index;
        int slot = -1;
        category = (packed >> DM2_V1_VIEWPORT_GFX_ITEM_CATEGORY_SHIFT) & 0xff;
        index = (packed >> DM2_V1_VIEWPORT_GFX_ITEM_INDEX_SHIFT) & 0xff;
        field = packed & DM2_V1_VIEWPORT_GFX_ITEM_FIELD_MASK;
        if (category != DM2_GDAT_CATEGORY_INTERFACE_GENERAL &&
            (category < DM2_GDAT_CATEGORY_WEAPONS ||
             category > DM2_GDAT_CATEGORY_MISCELLANEOUS)) {
            return -1;
        }
        for (int i = 0; i < DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT; ++i) {
            if (gfx->item_pixels[i] && gfx->item_keys[i] == gdat_index) {
                slot = i;
                break;
            }
            if (slot < 0 && !gfx->item_pixels[i]) {
                slot = i;
            }
        }
        if (slot < 0) {
            slot = (category + index) % DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT;
            dm2_v1_asset_free_pixels(gfx->item_pixels[slot]);
            gfx->item_pixels[slot] = NULL;
            gfx->item_w[slot] = 0;
            gfx->item_h[slot] = 0;
        }
        cache_pixels = &gfx->item_pixels[slot];
        cache_w = &gfx->item_w[slot];
        cache_h = &gfx->item_h[slot];
        gfx->item_keys[slot] = gdat_index;
    } else if ((gdat_index <= DM2_V1_VIEWPORT_GFX_CREATURE_DIRECT_FIELD_BASE &&
                DM2_V1_VIEWPORT_GFX_CREATURE_DIRECT_FIELD_BASE - gdat_index <
                    (0x100 << DM2_V1_VIEWPORT_GFX_CREATURE_INDEX_SHIFT)) ||
               (gdat_index <= DM2_V1_VIEWPORT_GFX_CREATURE_FIELD_BASE &&
                DM2_V1_VIEWPORT_GFX_CREATURE_FIELD_BASE - gdat_index <
                    (0x100 << DM2_V1_VIEWPORT_GFX_CREATURE_INDEX_SHIFT))) {
        int direct_field =
            gdat_index <= DM2_V1_VIEWPORT_GFX_CREATURE_DIRECT_FIELD_BASE;
        int packed = (direct_field
            ? DM2_V1_VIEWPORT_GFX_CREATURE_DIRECT_FIELD_BASE
            : DM2_V1_VIEWPORT_GFX_CREATURE_FIELD_BASE) - gdat_index;
        int slot = -1;
        if (packed < 0 ||
            packed >= (0x100 << DM2_V1_VIEWPORT_GFX_CREATURE_INDEX_SHIFT)) {
            return -1;
        }
        category = DM2_GDAT_CATEGORY_CREATURES;
        index = (packed >> DM2_V1_VIEWPORT_GFX_CREATURE_INDEX_SHIFT) & 0xff;
        field = direct_field
            ? (packed & DM2_V1_VIEWPORT_GFX_CREATURE_FIELD_MASK)
            : DM2_GDAT_IMG_MAP_CHIP;
        for (int i = 0; i < DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT; ++i) {
            if (gfx->creature_pixels[i] &&
                gfx->creature_keys[i] == gdat_index) {
                slot = i;
                break;
            }
            if (slot < 0 && !gfx->creature_pixels[i]) {
                slot = i;
            }
        }
        if (slot < 0) {
            slot = index % DM2_GDAT_VIEWPORT_SPRITE_CACHE_LIMIT;
            dm2_v1_asset_free_pixels(gfx->creature_pixels[slot]);
            gfx->creature_pixels[slot] = NULL;
            gfx->creature_w[slot] = 0;
            gfx->creature_h[slot] = 0;
        }
        cache_pixels = &gfx->creature_pixels[slot];
        cache_w = &gfx->creature_w[slot];
        cache_h = &gfx->creature_h[slot];
        gfx->creature_keys[slot] = gdat_index;
    } else if (dm2_v1_viewport_hud_hand_action_graphic_address(
                   gdat_index, &index, &field, &wall_button_key)) {
        /* SKProject SkWinCore.cpp::DRAW_HAND_ACTION_ICONS passes
         * (1, 4, (possession << 1) + side + 2) to DRAW_ICON_PICT_ENTRY.
         * The private packed index carries that last entry only. */
        int entry = wall_button_key;
        int cache_slot = entry - 2;
        if (cache_slot < 0 || cache_slot >= 4) {
            return -1;
        }
        category = DM2_GDAT_CATEGORY_INTERFACE_GENERAL;
        index = 4;
        field = entry;
        cache_pixels = &gfx->hud_hand_action_pixels[cache_slot];
        cache_w = &gfx->hud_hand_action_w[cache_slot];
        cache_h = &gfx->hud_hand_action_h[cache_slot];
    } else if (gdat_index <= DM2_V1_VIEWPORT_GFX_HUD_CORE_FIELD_BASE &&
               DM2_V1_VIEWPORT_GFX_HUD_CORE_FIELD_BASE - gdat_index <=
                   DM2_V1_VIEWPORT_GFX_HUD_CORE_FIELD_MASK) {
        int logical_field;
        field = DM2_V1_VIEWPORT_GFX_HUD_CORE_FIELD_BASE - gdat_index;
        logical_field = field;
        if (!dm2_v1_boot_hud_core_asset_address(logical_field,
                                                &category,
                                                &index,
                                                &field)) {
            return -1;
        }
        cache_pixels = &gfx->hud_core_pixels[logical_field];
        cache_w = &gfx->hud_core_w[logical_field];
        cache_h = &gfx->hud_core_h[logical_field];
    } else if (gdat_index <= DM2_V1_VIEWPORT_GFX_HUD_PORTRAIT_FIELD_BASE &&
               DM2_V1_VIEWPORT_GFX_HUD_PORTRAIT_FIELD_BASE - gdat_index <
                   (0x100 << DM2_V1_VIEWPORT_GFX_HUD_PORTRAIT_INDEX_SHIFT)) {
        int packed = DM2_V1_VIEWPORT_GFX_HUD_PORTRAIT_FIELD_BASE - gdat_index;
        index = (packed >> DM2_V1_VIEWPORT_GFX_HUD_PORTRAIT_INDEX_SHIFT) & 0xff;
        field = packed & DM2_V1_VIEWPORT_GFX_HUD_PORTRAIT_FIELD_MASK;
        if (index < 0 || index >= DM2_GDAT_HUD_PORTRAIT_CACHE_LIMIT) {
            return -1;
        }
        cache_pixels = &gfx->hud_portrait_pixels[index];
        cache_w = &gfx->hud_portrait_w[index];
        cache_h = &gfx->hud_portrait_h[index];
        /* skproject SKWIN/SkWinCore.cpp DRAW_CHAMPION_PICTURE
         * (_2e62_061d) draws runtime HUD portraits from
         * GDAT_CATEGORY_CHAMPIONS, hero type, image field 0. */
        category = DM2_GDAT_CATEGORY_CHAMPIONS;
    } else if (gdat_index <=
                   DM2_V1_VIEWPORT_GFX_DOOR_RECORD_PANEL_FIELD_BASE &&
               gdat_index > DM2_V1_VIEWPORT_GFX_DOOR_ORNATE_FIELD_BASE) {
        int packed =
            DM2_V1_VIEWPORT_GFX_DOOR_RECORD_PANEL_FIELD_BASE - gdat_index;
        /* skproject SKWIN/SkWinCore.cpp lines 46405-46457 load door panels
         * from GDAT_CATEGORY_DOORS using the map-local door graphic index. */
        field = packed & DM2_V1_VIEWPORT_GFX_DOOR_PANEL_FIELD_MASK;
        if (packed < 0 ||
            packed >= (0x100 << DM2_V1_VIEWPORT_GFX_DOOR_PANEL_INDEX_SHIFT) ||
            field >= DM2_GDAT_DOOR_PANEL_FIELD_CACHE_LIMIT) {
            return -1;
        }
        index = (packed >> DM2_V1_VIEWPORT_GFX_DOOR_PANEL_INDEX_SHIFT) & 0xff;
        if (gfx->door_panel_pixels[field] &&
            gfx->door_panel_keys[field] != gdat_index) {
            dm2_v1_asset_free_pixels(gfx->door_panel_pixels[field]);
            gfx->door_panel_pixels[field] = NULL;
            gfx->door_panel_w[field] = 0;
            gfx->door_panel_h[field] = 0;
        }
        cache_pixels = &gfx->door_panel_pixels[field];
        cache_w = &gfx->door_panel_w[field];
        cache_h = &gfx->door_panel_h[field];
        gfx->door_panel_keys[field] = gdat_index;
        category = DM2_GDAT_CATEGORY_DOORS;
    } else if (gdat_index <= DM2_V1_VIEWPORT_GFX_DOOR_ORNATE_FIELD_BASE &&
               gdat_index > DM2_V1_VIEWPORT_GFX_DOOR_DESTROYED_MASK_FIELD_BASE) {
        int packed = DM2_V1_VIEWPORT_GFX_DOOR_ORNATE_FIELD_BASE - gdat_index;
        int slot = -1;
        if (packed < 0 ||
            packed >= (0x100 << DM2_V1_VIEWPORT_GFX_DOOR_OVERLAY_INDEX_SHIFT)) {
            return -1;
        }
        index = (packed >> DM2_V1_VIEWPORT_GFX_DOOR_OVERLAY_INDEX_SHIFT) & 0xff;
        field = packed & DM2_V1_VIEWPORT_GFX_DOOR_OVERLAY_FIELD_MASK;
        for (int i = 0; i < DM2_GDAT_DOOR_OVERLAY_CACHE_LIMIT; ++i) {
            if (gfx->door_overlay_pixels[i] &&
                gfx->door_overlay_keys[i] == gdat_index) {
                slot = i;
                break;
            }
            if (slot < 0 && !gfx->door_overlay_pixels[i]) {
                slot = i;
            }
        }
        if (slot < 0) {
            slot = (index + field) % DM2_GDAT_DOOR_OVERLAY_CACHE_LIMIT;
            dm2_v1_asset_free_pixels(gfx->door_overlay_pixels[slot]);
            gfx->door_overlay_pixels[slot] = NULL;
            gfx->door_overlay_w[slot] = 0;
            gfx->door_overlay_h[slot] = 0;
        }
        cache_pixels = &gfx->door_overlay_pixels[slot];
        cache_w = &gfx->door_overlay_w[slot];
        cache_h = &gfx->door_overlay_h[slot];
        gfx->door_overlay_keys[slot] = gdat_index;
        category = DM2_GDAT_CATEGORY_DOOR_GFX;
    } else if (gdat_index <=
                   DM2_V1_VIEWPORT_GFX_DOOR_DESTROYED_MASK_FIELD_BASE &&
               DM2_V1_VIEWPORT_GFX_DOOR_DESTROYED_MASK_FIELD_BASE -
                       gdat_index <
                   (0x100 << DM2_V1_VIEWPORT_GFX_DOOR_OVERLAY_INDEX_SHIFT)) {
        int packed =
            DM2_V1_VIEWPORT_GFX_DOOR_DESTROYED_MASK_FIELD_BASE - gdat_index;
        int slot = -1;
        if (packed < 0 ||
            packed >= (0x100 << DM2_V1_VIEWPORT_GFX_DOOR_OVERLAY_INDEX_SHIFT)) {
            return -1;
        }
        index = (packed >> DM2_V1_VIEWPORT_GFX_DOOR_OVERLAY_INDEX_SHIFT) & 0xff;
        field = packed & DM2_V1_VIEWPORT_GFX_DOOR_OVERLAY_FIELD_MASK;
        for (int i = 0; i < DM2_GDAT_DOOR_OVERLAY_CACHE_LIMIT; ++i) {
            if (gfx->door_overlay_pixels[i] &&
                gfx->door_overlay_keys[i] == gdat_index) {
                slot = i;
                break;
            }
            if (slot < 0 && !gfx->door_overlay_pixels[i]) {
                slot = i;
            }
        }
        if (slot < 0) {
            slot = (index + field) % DM2_GDAT_DOOR_OVERLAY_CACHE_LIMIT;
            dm2_v1_asset_free_pixels(gfx->door_overlay_pixels[slot]);
            gfx->door_overlay_pixels[slot] = NULL;
            gfx->door_overlay_w[slot] = 0;
            gfx->door_overlay_h[slot] = 0;
        }
        cache_pixels = &gfx->door_overlay_pixels[slot];
        cache_w = &gfx->door_overlay_w[slot];
        cache_h = &gfx->door_overlay_h[slot];
        gfx->door_overlay_keys[slot] = gdat_index;
        category = DM2_GDAT_CATEGORY_DOORS;
    } else if (gdat_index <= DM2_V1_VIEWPORT_GFX_WALL_BUTTON_FIELD_BASE) {
        int packed = DM2_V1_VIEWPORT_GFX_WALL_BUTTON_FIELD_BASE - gdat_index;
        int slot = -1;
        if (packed < 0 ||
            packed >= (0x100 << DM2_V1_VIEWPORT_GFX_WALL_BUTTON_INDEX_SHIFT)) {
            return -1;
        }
        index = (packed >> DM2_V1_VIEWPORT_GFX_WALL_BUTTON_INDEX_SHIFT) & 0xff;
        field = packed & DM2_V1_VIEWPORT_GFX_WALL_BUTTON_FIELD_MASK;
        wall_button_key = gdat_index;
        for (int i = 0; i < DM2_GDAT_WALL_BUTTON_CACHE_LIMIT; ++i) {
            if (gfx->wall_button_pixels[i] && gfx->wall_button_keys[i] == wall_button_key) {
                slot = i;
                break;
            }
            if (slot < 0 && !gfx->wall_button_pixels[i]) {
                slot = i;
            }
        }
        if (slot < 0) {
            slot = (index + field) % DM2_GDAT_WALL_BUTTON_CACHE_LIMIT;
            dm2_v1_asset_free_pixels(gfx->wall_button_pixels[slot]);
            gfx->wall_button_pixels[slot] = NULL;
            gfx->wall_button_w[slot] = 0;
            gfx->wall_button_h[slot] = 0;
        }
        cache_pixels = &gfx->wall_button_pixels[slot];
        cache_w = &gfx->wall_button_w[slot];
        cache_h = &gfx->wall_button_h[slot];
        gfx->wall_button_keys[slot] = wall_button_key;
        category = DM2_GDAT_CATEGORY_WALL_GFX;
    } else if (gdat_index <=
               DM2_V1_VIEWPORT_GFX_DOOR_BUTTON_FIELD_BASE -
                   DM2_V1_VIEWPORT_GFX_DOOR_BUTTON_RELEASED) {
        field = DM2_V1_VIEWPORT_GFX_DOOR_BUTTON_FIELD_BASE - gdat_index;
        if (field < 0 ||
            field >= DM2_GDAT_DOOR_BUTTON_FIELD_CACHE_LIMIT) {
            return -1;
        }
        cache_pixels = &gfx->door_button_pixels[field];
        cache_w = &gfx->door_button_w[field];
        cache_h = &gfx->door_button_h[field];
        category = DM2_GDAT_CATEGORY_DOOR_BUTTONS;
        index = 0;
    } else if (gdat_index <=
               DM2_V1_VIEWPORT_GFX_DOOR_PANEL_FIELD_BASE -
                   DM2_V1_VIEWPORT_GFX_DOOR_PANEL_FRONT) {
        field = DM2_V1_VIEWPORT_GFX_DOOR_PANEL_FIELD_BASE - gdat_index;
        if (field < 0 ||
            field >= DM2_GDAT_DOOR_PANEL_FIELD_CACHE_LIMIT) {
            return -1;
        }
        cache_pixels = &gfx->door_panel_pixels[field];
        cache_w = &gfx->door_panel_w[field];
        cache_h = &gfx->door_panel_h[field];
        if (gfx->door_panel_pixels[field] &&
            gfx->door_panel_keys[field] != gdat_index) {
            dm2_v1_asset_free_pixels(gfx->door_panel_pixels[field]);
            gfx->door_panel_pixels[field] = NULL;
            gfx->door_panel_w[field] = 0;
            gfx->door_panel_h[field] = 0;
        }
        gfx->door_panel_keys[field] = gdat_index;
        category = DM2_GDAT_CATEGORY_DOORS;
        index = 0;
    } else if (gdat_index <=
               DM2_V1_VIEWPORT_GFX_DOOR_FRAME_FIELD_BASE -
                   DM2_V1_VIEWPORT_GFX_DOOR_FRAME_FRONT) {
        field = DM2_V1_VIEWPORT_GFX_DOOR_FRAME_FIELD_BASE - gdat_index;
        if (field < 0 ||
            field >= DM2_GDAT_DOOR_FRAME_FIELD_CACHE_LIMIT) {
            return -1;
        }
        cache_pixels = &gfx->door_frame_pixels[field];
        cache_w = &gfx->door_frame_w[field];
        cache_h = &gfx->door_frame_h[field];
        category = DM2_GDAT_CATEGORY_GRAPHICSSET;
        index = DM2_GDAT_MAP_GRAPHICSSET_BOOT_WALL;
    } else {
        return -1;
    }

    if (!*cache_pixels) {
        /* skproject SKWIN/defines.h lines ~484-490 names GRAPHICSSET
         * floor/ceiling/front-frame fields; SkWinCore.cpp lines
         * ~47373-47474 and ~48011-48026 draw those through GDAT image
         * queries during dungeon tile rendering. */
        *cache_pixels = dm2_v1_asset_load_image_field(&gfx->loader,
                                                      category,
                                                      index,
                                                      field,
                                                      cache_w,
                                                      cache_h,
                                                      &fmt);
    }
    if (!*cache_pixels || *cache_w <= 0 || *cache_h <= 0) return -1;
    if (out_pixels) *out_pixels = *cache_pixels;
    if (out_w) *out_w = *cache_w;
    if (out_h) *out_h = *cache_h;
    if (out_stride) *out_stride = *cache_w;
    (void)fmt;
    return 0;
}

int dm2_v1_boot_viewport_asset_palette_fetch(void *user,
                                             int gdat_index,
                                             uint8_t out_palette16[16],
                                             uint32_t *out_hash)
{
    DM2_V1_BootProfile *profile = (DM2_V1_BootProfile *)user;
    DM2_V1_BootGraphicsDat *gfx;
    int category;
    int index;
    int field;

    if (out_palette16) memset(out_palette16, 0, 16u);
    if (out_hash) *out_hash = 0u;
    if (!profile || !profile->graphics_dat || !out_palette16 ||
        !dm2_v1_boot_viewport_asset_address(
            gdat_index, &category, &index, &field)) {
        return -1;
    }
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    if (category == DM2_GDAT_CATEGORY_ENVIRONMENT) {
        /* Weather ENVIRONMENT images may be 4bpp IMG3 or 8bpp IMG9.  The
         * 8bpp path has no 16-color local palette; SUMMARY_IMAGE installs a
         * 256-entry identity translation instead. */
        if (!dm2_v1_weather_environment_asset_palette_fetch(
                &gfx->loader, (uint8_t)index, (uint8_t)field,
                out_palette16, out_hash)) {
            return -1;
        }
        return 0;
    }
    if (!dm2_v1_asset_load_image_local_palette(
            &gfx->loader, category, index, field, out_palette16, out_hash)) {
        return -1;
    }
    return 0;
}

static int dm2_v1_boot_viewport_asset_address(int gdat_index,
                                              int *out_category,
                                              int *out_index,
                                              int *out_field)
{
    int packed;
    if (!out_category || !out_index || !out_field) return 0;
    if (dm2_v1_viewport_scene_material_graphic_address(
            gdat_index, out_index, out_field)) {
        *out_category = DM2_GDAT_CATEGORY_GRAPHICSSET;
    } else if (dm2_v1_viewport_weather_environment_graphic_address(
                   gdat_index, out_index, out_field)) {
        *out_category = DM2_GDAT_CATEGORY_ENVIRONMENT;
    } else if (gdat_index == dm2_v1_viewport_dialogue_box_graphic_index()) {
        *out_category = DM2_GDAT_CATEGORY_DIALOG_BOXES;
        *out_index = DM2_V1_DIALOGUE_BOX_INDEX;
        *out_field = DM2_V1_DIALOGUE_BOX_FIELD;
    } else if (gdat_index == DM2_V1_VIEWPORT_GFX_TELEPORTER_MAP_CHIP) {
        *out_category = DM2_GDAT_CATEGORY_TELEPORTERS;
        *out_index = 0;
        *out_field = DM2_GDAT_IMG_MAP_CHIP;
    } else if (dm2_v1_viewport_floor_gfx_map_chip_graphic_address(
                   gdat_index, out_index)) {
        *out_category = DM2_GDAT_CATEGORY_FLOOR_GFX;
        *out_field = DM2_GDAT_IMG_MAP_CHIP;
    } else if (dm2_v1_viewport_wall_gfx_map_chip_graphic_address(
                   gdat_index, out_index)) {
        *out_category = DM2_GDAT_CATEGORY_WALL_GFX;
        *out_field = DM2_GDAT_IMG_MAP_CHIP;
    } else if (dm2_v1_viewport_door_map_chip_graphic_address(
                   gdat_index, out_index)) {
        *out_category = DM2_GDAT_CATEGORY_DOORS;
        *out_field = DM2_GDAT_IMG_MAP_CHIP;
    } else if (gdat_index == DM2_V1_VIEWPORT_GFX_FLOOR) {
        *out_category = DM2_GDAT_CATEGORY_GRAPHICSSET;
        *out_index = 0;
        *out_field = DM2_GDAT_GFXSET_FLOOR;
    } else if (gdat_index == DM2_V1_VIEWPORT_GFX_CEILING) {
        *out_category = DM2_GDAT_CATEGORY_GRAPHICSSET;
        *out_index = 0;
        *out_field = DM2_GDAT_GFXSET_CEIL;
    } else if (dm2_v1_viewport_wall_graphic_address(
                   gdat_index, out_index, out_field)) {
        *out_category = DM2_GDAT_CATEGORY_GRAPHICSSET;
    } else if (gdat_index <= DM2_V1_VIEWPORT_GFX_PROJECTILE_FIELD_BASE &&
               DM2_V1_VIEWPORT_GFX_PROJECTILE_FIELD_BASE - gdat_index <
                   ((DM2_GDAT_CATEGORY_MISCELLANEOUS + 1) <<
                    DM2_V1_VIEWPORT_GFX_PROJECTILE_CATEGORY_SHIFT) &&
               (((DM2_V1_VIEWPORT_GFX_PROJECTILE_FIELD_BASE - gdat_index) >>
                 DM2_V1_VIEWPORT_GFX_PROJECTILE_CATEGORY_SHIFT) & 0xff) >=
                   DM2_GDAT_CATEGORY_SPELL_MISSILES &&
               (((DM2_V1_VIEWPORT_GFX_PROJECTILE_FIELD_BASE - gdat_index) >>
                 DM2_V1_VIEWPORT_GFX_PROJECTILE_CATEGORY_SHIFT) & 0xff) <=
                   DM2_GDAT_CATEGORY_MISCELLANEOUS) {
        packed = DM2_V1_VIEWPORT_GFX_PROJECTILE_FIELD_BASE - gdat_index;
        *out_category =
            (packed >> DM2_V1_VIEWPORT_GFX_PROJECTILE_CATEGORY_SHIFT) & 0xff;
        *out_index =
            (packed >> DM2_V1_VIEWPORT_GFX_PROJECTILE_INDEX_SHIFT) & 0xff;
        *out_field = DM2_GDAT_IMG_MAP_CHIP;
    } else if (gdat_index <= DM2_V1_VIEWPORT_GFX_ITEM_FIELD_BASE &&
               DM2_V1_VIEWPORT_GFX_ITEM_FIELD_BASE - gdat_index <
                   ((DM2_GDAT_CATEGORY_MISCELLANEOUS + 1) <<
                    DM2_V1_VIEWPORT_GFX_ITEM_CATEGORY_SHIFT) &&
               ((((DM2_V1_VIEWPORT_GFX_ITEM_FIELD_BASE - gdat_index) >>
                  DM2_V1_VIEWPORT_GFX_ITEM_CATEGORY_SHIFT) & 0xff) ==
                    DM2_GDAT_CATEGORY_INTERFACE_GENERAL ||
                (((DM2_V1_VIEWPORT_GFX_ITEM_FIELD_BASE - gdat_index) >>
                  DM2_V1_VIEWPORT_GFX_ITEM_CATEGORY_SHIFT) & 0xff) >=
                    DM2_GDAT_CATEGORY_WEAPONS) &&
               (((DM2_V1_VIEWPORT_GFX_ITEM_FIELD_BASE - gdat_index) >>
                 DM2_V1_VIEWPORT_GFX_ITEM_CATEGORY_SHIFT) & 0xff) <=
                   DM2_GDAT_CATEGORY_MISCELLANEOUS) {
        packed = DM2_V1_VIEWPORT_GFX_ITEM_FIELD_BASE - gdat_index;
        *out_category =
            (packed >> DM2_V1_VIEWPORT_GFX_ITEM_CATEGORY_SHIFT) & 0xff;
        *out_index =
            (packed >> DM2_V1_VIEWPORT_GFX_ITEM_INDEX_SHIFT) & 0xff;
        *out_field = packed & DM2_V1_VIEWPORT_GFX_ITEM_FIELD_MASK;
    } else if (gdat_index <= DM2_V1_VIEWPORT_GFX_DOOR_RECORD_PANEL_FIELD_BASE &&
               gdat_index > DM2_V1_VIEWPORT_GFX_DOOR_ORNATE_FIELD_BASE) {
        packed = DM2_V1_VIEWPORT_GFX_DOOR_RECORD_PANEL_FIELD_BASE - gdat_index;
        *out_category = DM2_GDAT_CATEGORY_DOORS;
        *out_index = (packed >> DM2_V1_VIEWPORT_GFX_DOOR_PANEL_INDEX_SHIFT) & 0xff;
        *out_field = packed & DM2_V1_VIEWPORT_GFX_DOOR_PANEL_FIELD_MASK;
    } else if ((gdat_index <= DM2_V1_VIEWPORT_GFX_CREATURE_DIRECT_FIELD_BASE &&
                DM2_V1_VIEWPORT_GFX_CREATURE_DIRECT_FIELD_BASE - gdat_index <
                    (0x100 << DM2_V1_VIEWPORT_GFX_CREATURE_INDEX_SHIFT)) ||
               (gdat_index <= DM2_V1_VIEWPORT_GFX_CREATURE_FIELD_BASE &&
                DM2_V1_VIEWPORT_GFX_CREATURE_FIELD_BASE - gdat_index <
                    (0x100 << DM2_V1_VIEWPORT_GFX_CREATURE_INDEX_SHIFT))) {
        int direct_field =
            gdat_index <= DM2_V1_VIEWPORT_GFX_CREATURE_DIRECT_FIELD_BASE;
        packed = (direct_field
            ? DM2_V1_VIEWPORT_GFX_CREATURE_DIRECT_FIELD_BASE
            : DM2_V1_VIEWPORT_GFX_CREATURE_FIELD_BASE) - gdat_index;
        *out_category = DM2_GDAT_CATEGORY_CREATURES;
        *out_index = (packed >> DM2_V1_VIEWPORT_GFX_CREATURE_INDEX_SHIFT) & 0xff;
        *out_field = direct_field
            ? (packed & DM2_V1_VIEWPORT_GFX_CREATURE_FIELD_MASK)
            : DM2_GDAT_IMG_MAP_CHIP;
    } else if (dm2_v1_viewport_hud_hand_action_graphic_address(
                   gdat_index, out_index, out_field, &packed)) {
        *out_category = DM2_GDAT_CATEGORY_INTERFACE_GENERAL;
        *out_index = 4;
        *out_field = packed;
    } else if (gdat_index <= DM2_V1_VIEWPORT_GFX_HUD_CORE_FIELD_BASE &&
               DM2_V1_VIEWPORT_GFX_HUD_CORE_FIELD_BASE - gdat_index <=
                   DM2_V1_VIEWPORT_GFX_HUD_CORE_FIELD_MASK) {
        return dm2_v1_boot_hud_core_asset_address(
            DM2_V1_VIEWPORT_GFX_HUD_CORE_FIELD_BASE - gdat_index,
            out_category,
            out_index,
            out_field);
    } else if (gdat_index <= DM2_V1_VIEWPORT_GFX_HUD_PORTRAIT_FIELD_BASE &&
               DM2_V1_VIEWPORT_GFX_HUD_PORTRAIT_FIELD_BASE - gdat_index <
                   (0x100 << DM2_V1_VIEWPORT_GFX_HUD_PORTRAIT_INDEX_SHIFT)) {
        packed = DM2_V1_VIEWPORT_GFX_HUD_PORTRAIT_FIELD_BASE - gdat_index;
        *out_category = DM2_GDAT_CATEGORY_CHAMPIONS;
        *out_index =
            (packed >> DM2_V1_VIEWPORT_GFX_HUD_PORTRAIT_INDEX_SHIFT) & 0xff;
        *out_field = packed & DM2_V1_VIEWPORT_GFX_HUD_PORTRAIT_FIELD_MASK;
    } else if (gdat_index <= DM2_V1_VIEWPORT_GFX_DOOR_ORNATE_FIELD_BASE &&
               gdat_index > DM2_V1_VIEWPORT_GFX_DOOR_DESTROYED_MASK_FIELD_BASE) {
        packed = DM2_V1_VIEWPORT_GFX_DOOR_ORNATE_FIELD_BASE - gdat_index;
        *out_category = DM2_GDAT_CATEGORY_DOOR_GFX;
        *out_index =
            (packed >> DM2_V1_VIEWPORT_GFX_DOOR_OVERLAY_INDEX_SHIFT) & 0xff;
        *out_field = packed & DM2_V1_VIEWPORT_GFX_DOOR_OVERLAY_FIELD_MASK;
    } else if (gdat_index <= DM2_V1_VIEWPORT_GFX_DOOR_DESTROYED_MASK_FIELD_BASE &&
               DM2_V1_VIEWPORT_GFX_DOOR_DESTROYED_MASK_FIELD_BASE - gdat_index <
                   (0x100 << DM2_V1_VIEWPORT_GFX_DOOR_OVERLAY_INDEX_SHIFT)) {
        packed = DM2_V1_VIEWPORT_GFX_DOOR_DESTROYED_MASK_FIELD_BASE -
                 gdat_index;
        *out_category = DM2_GDAT_CATEGORY_DOORS;
        *out_index =
            (packed >> DM2_V1_VIEWPORT_GFX_DOOR_OVERLAY_INDEX_SHIFT) & 0xff;
        *out_field = packed & DM2_V1_VIEWPORT_GFX_DOOR_OVERLAY_FIELD_MASK;
    } else if (gdat_index <= DM2_V1_VIEWPORT_GFX_WALL_BUTTON_FIELD_BASE) {
        packed = DM2_V1_VIEWPORT_GFX_WALL_BUTTON_FIELD_BASE - gdat_index;
        *out_category = DM2_GDAT_CATEGORY_WALL_GFX;
        *out_index =
            (packed >> DM2_V1_VIEWPORT_GFX_WALL_BUTTON_INDEX_SHIFT) & 0xff;
        *out_field = packed & DM2_V1_VIEWPORT_GFX_WALL_BUTTON_FIELD_MASK;
    } else if (gdat_index <=
               DM2_V1_VIEWPORT_GFX_DOOR_BUTTON_FIELD_BASE -
                   DM2_V1_VIEWPORT_GFX_DOOR_BUTTON_RELEASED) {
        *out_category = DM2_GDAT_CATEGORY_DOOR_BUTTONS;
        *out_index = 0;
        *out_field = DM2_V1_VIEWPORT_GFX_DOOR_BUTTON_FIELD_BASE - gdat_index;
    } else if (gdat_index <= DM2_V1_VIEWPORT_GFX_DOOR_PANEL_FIELD_BASE -
                            DM2_V1_VIEWPORT_GFX_DOOR_PANEL_FRONT) {
        *out_category = DM2_GDAT_CATEGORY_DOORS;
        *out_index = 0;
        *out_field = DM2_V1_VIEWPORT_GFX_DOOR_PANEL_FIELD_BASE - gdat_index;
    } else if (gdat_index <= DM2_V1_VIEWPORT_GFX_DOOR_FRAME_FIELD_BASE -
                            DM2_V1_VIEWPORT_GFX_DOOR_FRAME_FRONT) {
        *out_category = DM2_GDAT_CATEGORY_GRAPHICSSET;
        *out_index = DM2_GDAT_MAP_GRAPHICSSET_BOOT_WALL;
        *out_field = DM2_V1_VIEWPORT_GFX_DOOR_FRAME_FIELD_BASE - gdat_index;
    } else {
        return 0;
    }
    return *out_field >= 0;
}

int dm2_v1_boot_viewport_asset_evidence(
    DM2_V1_BootProfile *profile,
    int gdat_index,
    DM2_V1_BootViewportAssetEvidence *out_evidence)
{
    const uint8_t *pixels = NULL;
    int w = 0;
    int h = 0;
    int stride = 0;
    uint32_t hash = 0x32445644u;
    int x;
    int y;
    if (!out_evidence) return 0;
    memset(out_evidence, 0, sizeof(*out_evidence));
    out_evidence->gdat_index = gdat_index;
    if (!dm2_v1_boot_viewport_asset_address(gdat_index,
                                            &out_evidence->category,
                                            &out_evidence->entry_index,
                                            &out_evidence->field) ||
        !dm2_v1_boot_gdat_raw_asset_proof(profile,
                                           out_evidence->category,
                                           out_evidence->entry_index,
                                           out_evidence->field,
                                           0x32445652u,
                                           &out_evidence->raw_hash,
                                           &out_evidence->raw_byte_count) ||
        dm2_v1_boot_viewport_asset_fetch(profile, gdat_index, &pixels,
                                         &w, &h, &stride) != 0 ||
        !pixels || w <= 0 || h <= 0 || stride < w) {
        return 0;
    }
    out_evidence->decoded_w = w;
    out_evidence->decoded_h = h;
    out_evidence->decoded_stride = stride;
    for (y = 0; y < h; ++y) {
        for (x = 0; x < w; ++x) {
            hash = dm2_v1_boot_packaged_capture_hash_step(
                hash, pixels[(size_t)y * (size_t)stride + (size_t)x]);
        }
    }
    out_evidence->decoded_hash = hash;
    out_evidence->decoded_pixel_count = (uint32_t)((size_t)w * (size_t)h);
    return out_evidence->raw_hash != 0u && out_evidence->raw_byte_count > 0u &&
           out_evidence->decoded_hash != 0u &&
           out_evidence->decoded_pixel_count > 0u;
}

int dm2_v1_boot_dynamic_creature_material_receipt(
    DM2_V1_BootProfile *profile,
    int creature_type,
    uint16_t command,
    uint16_t previous_frame,
    int direction,
    DM2_V1_BootDynamicCreatureMaterialReceipt *out_receipt)
{
    DM2_V1_BootDynamicCreatureMaterialReceipt candidate;
    DM2_V1_BootGraphicsDat *gfx;
    const DM2_AIDefinition *ai;
    DM2_V1_CreatureAnimationGdatReceipt animation;
    uint8_t palette16[16];
    const uint8_t *raw_material;
    size_t raw_material_size = 0u;
    int gdat_index;
    uint32_t palette_hash = 0u;

    if (!out_receipt || !profile || !profile->graphics_dat ||
        creature_type < 0 || creature_type >= DM2_AI_TABLE_SIZE) {
        return 0;
    }
    memset(&candidate, 0, sizeof(candidate));
    memset(&animation, 0, sizeof(animation));
    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    ai = dm2_v1_creature_ai_spec(creature_type);
    if (!ai || (ai->w0AIFlags & DM2_AIFLAG_STATIC) != 0u ||
        !dm2_v1_creature_animation_gdat_select_dynamic_v5(
            &gfx->loader, creature_type, command, previous_frame,
            ai->w0AIFlags, direction, &animation) ||
        !animation.valid || !animation.dynamic) {
        return 0;
    }
    gdat_index = dm2_v1_viewport_creature_field_graphic_index(
        creature_type, animation.image_id);
    if (gdat_index == 0 ||
        !dm2_v1_boot_viewport_asset_evidence(
            profile, gdat_index, &candidate.image) ||
        candidate.image.category != DM2_GDAT_CATEGORY_CREATURES ||
        candidate.image.entry_index != creature_type ||
        candidate.image.field != animation.image_id ||
        dm2_v1_boot_viewport_asset_palette_fetch(
            profile, gdat_index, palette16, &palette_hash) != 0 ||
        palette_hash == 0u) {
        return 0;
    }
    raw_material = dm2_v1_asset_load_sized(
        &gfx->loader, DM2_GDAT_CATEGORY_CREATURES, creature_type,
        animation.image_id, &raw_material_size);
    if (!raw_material || raw_material_size == 0u ||
        raw_material_size > UINT32_MAX) {
        return 0;
    }
    for (uint16_t raw_index = 0u; raw_index < gfx->loader.raw_data_count;
         ++raw_index) {
        if (gfx->loader.raw_sizes[raw_index] == raw_material_size &&
            gfx->loader.data + gfx->loader.raw_offsets[raw_index] ==
                raw_material) {
            DM2_V1_GdatGfxRawMaterialReceipt raw_receipt;

            if (!dm2_v1_gdat_allocate_gfx256_raw_material_receipt(
                    &gfx->loader, raw_index, &raw_receipt) ||
                raw_receipt.source_bytes != raw_material ||
                raw_receipt.source_byte_count != raw_material_size ||
                !raw_receipt.source_hash || !raw_receipt.receipt_hash) {
                return 0;
            }
            candidate.raw_material_index = raw_receipt.raw_index;
            candidate.raw_material_bytes = raw_receipt.source_bytes;
            candidate.raw_material_byte_count = (uint32_t)raw_receipt.source_byte_count;
            candidate.raw_material_hash = raw_receipt.source_hash;
            candidate.raw_material_receipt_hash = raw_receipt.receipt_hash;
            break;
        }
    }
    if (!candidate.raw_material_bytes || candidate.raw_material_byte_count !=
            candidate.image.raw_byte_count || !candidate.raw_material_hash ||
        !candidate.raw_material_receipt_hash) {
        return 0;
    }
    candidate.creature_type = creature_type;
    candidate.command = command;
    candidate.previous_frame = previous_frame;
    candidate.selected_frame = animation.selected_frame;
    candidate.sequence_offset = animation.sequence_offset;
    candidate.direction = animation.direction;
    candidate.image_field = animation.image_id;
    candidate.animation_table_hash = animation.table_hash;
    candidate.palette_hash = palette_hash;
    candidate.material_hash = dm2_v1_boot_packaged_capture_hash_step(
        animation.table_hash, candidate.image.raw_hash);
    candidate.material_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.material_hash, candidate.image.decoded_hash);
    candidate.material_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.material_hash, palette_hash);
    candidate.material_hash = dm2_v1_boot_packaged_capture_hash_step(
        candidate.material_hash, candidate.raw_material_receipt_hash);
    candidate.valid = candidate.material_hash != 0u;
    if (!candidate.valid) return 0;
    *out_receipt = candidate;
    return 1;
}

static int dm2_v1_boot_object_pool_to_gdat_category(uint8_t pool)
{
    switch (pool) {
        case 5: return DM2_GDAT_CATEGORY_WEAPONS;
        case 6: return DM2_GDAT_CATEGORY_CLOTHES;
        case 7: return DM2_GDAT_CATEGORY_SCROLLS;
        case 10: return DM2_GDAT_CATEGORY_MISCELLANEOUS;
        default: return -1;
    }
}

int dm2_v1_boot_object_icon_asset_fetch(
    DM2_V1_BootProfile *profile,
    uint32_t object_id,
    uint8_t **out_pixels,
    int *out_w,
    int *out_h,
    int *out_stride)
{
    DM2_V1_BootGraphicsDat *gfx;
    uint8_t pool;
    uint32_t index;
    int category;
    int field;
    DM2_ImageFormat fmt = DM2_IMG_FMT_UNKNOWN;

    if (out_pixels) *out_pixels = NULL;
    if (out_w) *out_w = 0;
    if (out_h) *out_h = 0;
    if (out_stride) *out_stride = 0;
    if (!profile || !profile->graphics_dat || !out_pixels) return -1;
    if (!dm2_db_decode_handle(object_id, &pool, &index)) return -1;
    if (index > 0xffu) return -1;
    category = dm2_v1_boot_object_pool_to_gdat_category(pool);
    if (category < 0) return -1;

    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    for (field = 0; field < DM2_GDAT_OBJECT_ICON_FIELD_LIMIT; ++field) {
        uint8_t *pixels = dm2_v1_asset_load_image_field(&gfx->loader,
                                                        category,
                                                        (int)index,
                                                        field,
                                                        out_w,
                                                        out_h,
                                                        &fmt);
        if (pixels && out_w && out_h && *out_w > 0 && *out_h > 0) {
            *out_pixels = pixels;
            if (out_stride) *out_stride = *out_w;
            (void)fmt;
            return 0;
        }
        dm2_v1_asset_free_pixels(pixels);
    }
    return -1;
}

void dm2_v1_boot_object_icon_asset_free(uint8_t *pixels)
{
    dm2_v1_asset_free_pixels(pixels);
}

int dm2_v1_boot_gdat_image_asset_fetch(
    DM2_V1_BootProfile *profile,
    int category,
    int index,
    int field,
    uint8_t **out_pixels,
    int *out_w,
    int *out_h,
    int *out_stride)
{
    DM2_V1_BootGraphicsDat *gfx;
    DM2_ImageFormat fmt = DM2_IMG_FMT_UNKNOWN;
    uint8_t *pixels;
    size_t bytes;

    if (out_pixels) *out_pixels = NULL;
    if (out_w) *out_w = 0;
    if (out_h) *out_h = 0;
    if (out_stride) *out_stride = 0;
    if (!profile || !profile->graphics_dat || !out_pixels) return -1;

    gfx = (DM2_V1_BootGraphicsDat *)profile->graphics_dat;
    /* skproject/SKWIN/SkWinCore.cpp SHOW_MENU_SCREEN lines 55187-55196
     * selects TITLE/0 dt07/4 as the complete 320x200 menu surface before
     * considering the decoded image entry. Keep that source choice inside
     * the boot-owned GDAT API so M11 cannot silently substitute an image
     * field or synthesize a menu when the original raw screen is present. */
    if (category == DM2_GDAT_CATEGORY_TITLE && index == 0 &&
        field == DM2_GDAT_TITLE_MENU_SCREEN_FIELD) {
        const uint8_t *raw;
        size_t raw_size = 0u;

        raw = dm2_v1_asset_load_typed_sized(
            &gfx->loader, category, index, DM2_GDAT_ENTRY_TYPE_RAW7, field,
            &raw_size);
        /* FM Towns HME-242 stores TITLE/0/4 as the source screen payload
         * without the PC RAW7 type tag.  Keep the exact same bounded entry
         * bytes, but accept the untyped representation when its authentic
         * 320x200 size proves the source surface. */
        if (!raw || raw_size != 320u * 200u) {
            raw = dm2_v1_asset_load_sized(&gfx->loader, category, index,
                                          field, &raw_size);
        }
        if (raw && raw_size == 320u * 200u) {
            pixels = (uint8_t *)malloc(raw_size);
            if (!pixels) return -1;
            memcpy(pixels, raw, raw_size);
            *out_pixels = pixels;
            if (out_w) *out_w = 320;
            if (out_h) *out_h = 200;
            if (out_stride) *out_stride = 320;
            return 0;
        }
        /* The authenticated PC-DOS TITLE/0/dt07/4 entry is a packed GDAT
         * image (38,473 bytes in the retail English corpus), not an already
         * expanded 320x200 RAW7 buffer.  Decode that original entry through
         * the same bounded native GDAT reader used for all other image
         * fields; do not substitute a generated title surface. */
        {
            int decoded_w = 0;
            int decoded_h = 0;
            pixels = dm2_v1_asset_load_image_field(
                &gfx->loader, category, index, field,
                &decoded_w, &decoded_h, &fmt);
            if (pixels && decoded_w == 320 && decoded_h == 200) {
                *out_pixels = pixels;
                if (out_w) *out_w = decoded_w;
                if (out_h) *out_h = decoded_h;
                if (out_stride) *out_stride = decoded_w;
                return 0;
            }
            dm2_v1_asset_free_pixels(pixels);
        }
    }
    if (category == DM2_GDAT_CATEGORY_TITLE && index == 0 && field == 1) {
        if (!gfx->startup_title_pixels) {
            gfx->startup_title_pixels =
                dm2_v1_asset_load_image_field(&gfx->loader,
                                              category,
                                              index,
                                              field,
                                              &gfx->startup_title_w,
                                              &gfx->startup_title_h,
                                              &fmt);
            if (!gfx->startup_title_pixels ||
                gfx->startup_title_w <= 0 ||
                gfx->startup_title_h <= 0) {
                dm2_v1_asset_free_pixels(gfx->startup_title_pixels);
                gfx->startup_title_pixels = NULL;
                gfx->startup_title_w = 0;
                gfx->startup_title_h = 0;
                return -1;
            }
        }
        bytes = (size_t)gfx->startup_title_w * (size_t)gfx->startup_title_h;
        pixels = (uint8_t *)malloc(bytes ? bytes : 1U);
        if (!pixels) return -1;
        memcpy(pixels, gfx->startup_title_pixels, bytes);
        *out_pixels = pixels;
        if (out_w) *out_w = gfx->startup_title_w;
        if (out_h) *out_h = gfx->startup_title_h;
        if (out_stride) *out_stride = gfx->startup_title_w;
        return 0;
    }

    pixels = dm2_v1_asset_load_image_field(&gfx->loader,
                                           category,
                                           index,
                                           field,
                                           out_w,
                                           out_h,
                                           &fmt);
    if (!pixels || !out_w || !out_h || *out_w <= 0 || *out_h <= 0) {
        dm2_v1_asset_free_pixels(pixels);
        return -1;
    }
    *out_pixels = pixels;
    if (out_stride) *out_stride = *out_w;
    (void)fmt;
    return 0;
}

void dm2_v1_boot_gdat_image_asset_free(uint8_t *pixels)
{
    dm2_v1_asset_free_pixels(pixels);
}

/* ── Cleanup ─────────────────────────────────────────────────────────── */

static void dm2_v1_boot_free_runtime_session_candidate(
    DM2_V1_BootProfile *profile)
{
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;

    if (!profile || !profile->game_load_runtime_session_candidate) return;
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        profile->game_load_runtime_session_candidate;
    dm2_v1_game_load_runtime_session_candidate_free(candidate);
    free(candidate);
    profile->game_load_runtime_session_candidate = NULL;
    if (profile->sksave_game_load_source_owned &&
        profile->sksave_game_load_source) {
        DM2_V1_SksaveGameLoadOwner *source =
            (DM2_V1_SksaveGameLoadOwner *)profile->sksave_game_load_source;
        dm2_v1_sksave_game_load_owner_free(source);
        free(source);
    }
    profile->sksave_game_load_source = NULL;
    profile->sksave_game_load_source_owned = 0;
}

/* Retain a distinct RAM clone only after every source-owned mutable
 * predecessor is materialized.  The source owner remains intact: the later
 * GAME_LOAD session commit must be able to abandon this candidate without
 * rewinding the authenticated File_header world.
 * Source: SKProject SKWINSPX/src/v5/sksvgame.cpp::DM2_GAME_LOAD (1415-1565),
 * startend.cpp::DM2_RESET_CAII (1033-1070), SK1C9A.cpp::
 * DM2_FILL_CAII_CUR_MAP (9896-10012). */
static int dm2_v1_boot_retain_runtime_session_candidate(
    DM2_V1_BootProfile *profile, const DM2_V1_GameLoadWorldOwner *source)
{
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;

    if (!profile || !source || profile->source_game_load_session_ready) {
        return 0;
    }
    candidate = calloc(1, sizeof(*candidate));
    {
        int init_ok = candidate && dm2_v1_game_load_runtime_session_candidate_init(
            candidate, source);
        if (!init_ok) {
        if (candidate) {
            dm2_v1_game_load_runtime_session_candidate_free(candidate);
            free(candidate);
        }
        return 0;
        }
    }
    dm2_v1_boot_free_runtime_session_candidate(profile);
    profile->game_load_runtime_session_candidate = candidate;
    return 1;
}

int dm2_v1_boot_retain_sksave_resume_candidate(
    DM2_V1_BootProfile *profile,
    const struct DM2_V1_SksaveGameLoadOwner *source)
{
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;

    if (!profile || !source || profile->source_game_load_session_ready ||
        profile->game_load_runtime_session_candidate) return 0;
    candidate = calloc(1, sizeof(*candidate));
    if (!candidate || !dm2_v1_game_load_runtime_session_candidate_init_from_sksave(
            candidate, source)) {
        if (candidate) {
            dm2_v1_game_load_runtime_session_candidate_free(candidate);
            free(candidate);
        }
        return 0;
    }
    profile->game_load_runtime_session_candidate = candidate;
    profile->sksave_game_load_source = (void *)source;
    return 1;
}

int dm2_v1_boot_prepare_sksave_resume_path(
    DM2_V1_BootStartupLaunch *launch, const char *save_path)
{
    DM2_V1_BootProfile *profile;
    DM2_V1_DungeonData *dungeon = NULL;
    DM2_V1_SksaveGameLoadOwner *source = NULL;
    uint8_t *bytes = NULL;
    size_t size = 0U;
    int ok = 0;

    if (!launch || !(profile = launch->profile) || !save_path ||
        !save_path[0] || profile->source_game_load_session_ready ||
        !(dungeon = (DM2_V1_DungeonData *)profile->dungeon_data) ||
        !dungeon->raw_data || dungeon->raw_size <= 0 ||
        !dm2_v1_boot_asset_loader(profile)) {
        return 0;
    }
    /* Save data follows the same read-only virtual-media contract as the
     * mounted game data.  In particular, a real DOS archive can be resumed
     * through "game.zip::data/sksave1.dat" without creating a loose copy.
     * asset_read_path_alloc() owns the returned RAM buffer on success. */
    if (!asset_read_path_alloc(save_path, &bytes, &size) || size <= 42U ||
        dm2_v1_save_detect_game_version(bytes) != DM2V1_VERSION_DM2) {
        goto done;
    }
    /* A new game that was prepared but never entered gives way to the save. */
    dm2_v1_boot_free_runtime_session_candidate(profile);
    source = (DM2_V1_SksaveGameLoadOwner *)calloc(1, sizeof(*source));
    if (!source || !dm2_v1_sksave_game_load_owner_init(
            source, bytes + 42u, size - 42u,
            (uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8),
            dm2_v1_boot_asset_loader(profile),
            dm2_v1_boot_query_creature_ai_flags, NULL)) {
        goto done;
    }
    source->owned_raw_file = bytes;
    source->owned_raw_file_size = size;
    bytes = NULL;
    if (!dm2_v1_sksave_game_load_owner_bind_dungeon_layout(
            source, dungeon->raw_data, (size_t)dungeon->raw_size)) goto done;
    if (!dm2_v1_sksave_game_load_owner_bind_current_map_sound(
            source, dm2_v1_boot_asset_loader(profile))) goto done;
    if (!dm2_v1_sksave_game_load_owner_materialize_timer_owner(source)) goto done;
    if (!dm2_v1_sksave_game_load_owner_materialize_runtime_caii(source, NULL)) goto done;
    if (dm2_v1_boot_uses_pc_interface(profile) &&
        !dm2_v1_sksave_game_load_owner_materialize_dungeon_mirror(source))
        goto done;
    if (!dm2_v1_boot_retain_sksave_resume_candidate(profile, source)) goto done;
    profile->sksave_game_load_source = source;
    profile->sksave_game_load_source_owned = 1;
    source = NULL;
    ok = 1;
done:
    free(bytes);
    if (source) {
        dm2_v1_sksave_game_load_owner_free(source);
        free(source);
    }
    return ok;
}

int dm2_v1_boot_retain_new_game_world(
    DM2_V1_BootProfile *profile,
    const DM2_V1_BootNewGamePartySelection *selections,
    int selection_count)
{
    DM2_V1_GameLoadWorldOwner *candidate;
    DM2_V1_GameLoadWorldOwner *previous;

    if (!profile || !selections || selection_count < 1 ||
        selection_count > DM2_MAX_HEROES || !profile->assets_verified ||
        !profile->dungeon_data || profile->source_game_load_session_ready) {
        return 0;
    }
    candidate = (DM2_V1_GameLoadWorldOwner *)calloc(1, sizeof(*candidate));
    if (!candidate || !dm2_v1_game_load_world_owner_init_new_game(candidate,
            profile, selections, selection_count) ||
        !dm2_v1_game_load_world_owner_process_actuator_tick_generators(
            candidate, NULL) ||
        !dm2_v1_game_load_world_owner_materialize_source_map_context(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_local_graphics(
            candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_sound_spatial(
            candidate) ||
        !dm2_v1_game_load_world_owner_materialize_static_caii(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_caii_local_context(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_dynamic_caii(candidate, NULL) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_map_doors(
            candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_map_objects(
            candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_map_texts(
            candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_map_teleporters(
            candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_map_actuators(
            candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_map_creatures(
            candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_creature_possessions(
            candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_light(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_scene(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_view(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_viewport(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_champion_selection(candidate)) {
        if (candidate) {
            dm2_v1_game_load_world_owner_free(candidate);
            free(candidate);
        }
        return 0;
    }
    previous = (DM2_V1_GameLoadWorldOwner *)profile->game_load_world_owner;
    profile->game_load_world_owner = candidate;
    if (previous) {
        dm2_v1_game_load_world_owner_free(previous);
        free(previous);
    }
    return 1;
}

int dm2_v1_boot_prepare_new_game_world(DM2_V1_BootProfile *profile)
{
    DM2_V1_GameLoadWorldOwner *candidate;
    DM2_V1_GameLoadWorldOwner *previous;
#define DM2_PREPARE_DEBUG_STEP(label, expression) (expression)
    if (!profile || !profile->assets_verified || !profile->dungeon_data ||
        profile->source_game_load_session_ready) {
        return 0;
    }
    candidate = (DM2_V1_GameLoadWorldOwner *)calloc(1, sizeof(*candidate));
    if (!candidate || !dm2_v1_game_load_world_owner_prepare_new_game(
            candidate, profile) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_init_game_ui(candidate) ||
        !dm2_v1_game_load_world_owner_process_actuator_tick_generators(candidate, NULL) ||
        !dm2_v1_game_load_world_owner_materialize_source_map_context(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_local_graphics(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_sound_spatial(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_static_caii(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_caii_local_context(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_dynamic_caii(candidate, NULL) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_map_doors(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_map_objects(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_map_texts(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_map_teleporters(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_map_actuators(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_map_creatures(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_creature_possessions(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_light(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_scene(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_view(candidate) ||
        !dm2_v1_game_load_world_owner_materialize_preselection_viewport(candidate)) {
        if (candidate) {
            dm2_v1_game_load_world_owner_free(candidate);
            free(candidate);
        }
        return 0;
    }
#undef DM2_PREPARE_DEBUG_STEP
    /* INIT_CHAMPIONS / DM2_2f3f_0789 is part of fresh GAME_LOAD, before
     * HANDLE_UI_EVENT can consume movement. Install the candidate only long
     * enough for its existing File_header-rooted Thoram atom to resolve; on
     * any missing DB3-0x7e proof restore the previous private owner intact.
     * SKProject SkWinCore.cpp:26367-26492. */
    previous = (DM2_V1_GameLoadWorldOwner *)profile->game_load_world_owner;
    profile->game_load_world_owner = candidate;
    if (!dm2_v1_boot_materialize_startend_first_champion(profile)) {
        profile->game_load_world_owner = previous;
        dm2_v1_game_load_world_owner_free(candidate);
        free(candidate);
        return 0;
    }
    if (!dm2_v1_boot_retain_runtime_session_candidate(profile, candidate)) {
        profile->game_load_world_owner = previous;
        dm2_v1_game_load_world_owner_free(candidate);
        free(candidate);
        return 0;
    }
    if (previous) {
        dm2_v1_game_load_world_owner_free(previous);
        free(previous);
    }
    return 1;
}

static int dm2_v1_boot_startend_first_mirror_from_file_header(
    const DM2_V1_GameLoadWorldOwner *owner, uint16_t *out_object_id)
{
    int thing;
    int steps = 0;
    int record_limit = 0;

    if (out_object_id) *out_object_id = 0u;
    if (!owner || !out_object_id || owner->current_map < 0 ||
        owner->current_map >= owner->dungeon.level_count ||
        !owner->dungeon.record_graph_complete) {
        return 0;
    }
    for (int type = 0;
         type < (int)(sizeof(owner->dungeon.thing_type_counts) /
                      sizeof(owner->dungeon.thing_type_counts[0]));
         ++type) {
        if (owner->dungeon.thing_type_counts[type] < 0) return 0;
        record_limit += owner->dungeon.thing_type_counts[type];
    }
    if (record_limit <= 0) return 0;

    /* startend.cpp::DM2_2f3f_0789 calls GET_TILE_RECORD_LINK(0,0) and
     * walks its GenericRecord::w0 sequence. The selected DB3 is not merely
     * a roster entry at that coordinate: it must occur in this exact live
     * File_header-owned chain. */
    thing = dm2_v1_dungeon_get_first_thing(&owner->dungeon,
                                           owner->current_map, 0, 0);
    if (thing < 0 || thing == (int)DM2_THING_NULL_MARKER) return 0;
    while (thing != (int)DM2_THING_END_MARKER) {
        const uint8_t *record;
        int type = -1;
        int record_size = 0;
        uint16_t w2;

        if (++steps > record_limit ||
            !(record = dm2_v1_dungeon_get_thing_record(
                  &owner->dungeon, (uint16_t)thing, &type, NULL,
                  &record_size))) {
            return 0;
        }
        if (type == 3) {
            if (record_size < 8) return 0;
            w2 = owner->dungeon.source_words_big_endian
                ? (uint16_t)(((uint16_t)record[2] << 8) | record[3])
                : dm2_v1_boot_read_le16(record + 2);
            if ((w2 & 0x007fu) == 0x007eu) {
                *out_object_id = (uint16_t)thing;
                return 1;
            }
        }
        thing = dm2_v1_dungeon_get_next_thing(&owner->dungeon,
                                               (uint16_t)thing);
        if (thing < 0) return 0;
    }
    return 0;
}

int dm2_v1_boot_materialize_startend_first_champion(
    DM2_V1_BootProfile *profile)
{
    DM2_V1_GameLoadWorldOwner *owner = NULL;
    DM2_V1_BootNewGamePartySelection selection;
    const DM2_V1_BootChampionSelectionCandidate *first = NULL;
    uint8_t *record;
    uint8_t old_record4;
    DM2_V1_Party old_party;
    int16_t old_next_champion_number;
    int old_released;
    uint32_t old_release_tick;
    uint16_t old_release_object;
    uint16_t source_first_mirror_object;
    int i;

    if (!profile || profile->source_game_load_session_ready ||
        !(owner = (DM2_V1_GameLoadWorldOwner *)profile->game_load_world_owner) ||
        !dm2_v1_game_load_world_owner_is_prepared(owner) ||
        !owner->source_preselection_ready ||
        !owner->source_map_context_materialized || owner->committed ||
        owner->champion_selection_materialized ||
        owner->selected_mirror_count != 0u ||
        owner->source_startend_first_champion_released ||
        owner->source_party_map != owner->current_map ||
        owner->source_party_x != owner->preselection_entrance.x ||
        owner->source_party_y != owner->preselection_entrance.y ||
        owner->source_party_direction != owner->preselection_entrance.direction ||
        !owner->preselection_mirror_roster.valid ||
        owner->preselection_mirror_roster.candidate_count <= 0) {
        return 0;
    }

    /* DM2_2f3f_0789 is not a player viewport click: fresh GAME_LOAD walks
     * GET_TILE_RECORD_LINK(0,0) on ddat.v1e0266 and selects the first DB3
     * subtype-0x7e marker through DM2_SELECT_CHAMPION(0,1,0,map).  The
     * roster was collected in that same map/x/y/chain order from the owned
     * File_header image. Verify the actual (0,0) chain first, then admit
     * only its matching roster marker.
     * SKProject: SKULLWIN/startend.cpp:1138-1167; c_hero.cpp:1052-1157. */
    if (owner->dungeon.source_words_big_endian) {
        source_first_mirror_object = 0u;
        for (i = 0; i < owner->preselection_mirror_roster.candidate_count; ++i) {
            if (owner->preselection_mirror_roster.candidates[i].valid) {
                source_first_mirror_object = owner->preselection_mirror_roster.candidates[i].mirror.object_id;
                break;
            }
        }
    } else if (!dm2_v1_boot_startend_first_mirror_from_file_header(
                   owner, &source_first_mirror_object)) {
        return 0;
    }
    for (i = 0; i < owner->preselection_mirror_roster.candidate_count; ++i) {
        const DM2_V1_BootChampionSelectionCandidate *candidate =
            &owner->preselection_mirror_roster.candidates[i];
        if (!candidate->valid || candidate->mirror.map != owner->current_map ||
            (!owner->dungeon.source_words_big_endian &&
             (candidate->mirror.x != 0 || candidate->mirror.y != 0)) ||
            candidate->mirror.object_id != source_first_mirror_object) {
            continue;
        }
        first = candidate;
        break;
    }
    if (!first || first->mirror.object_id == 0u) {
        return 0;
    }

    memset(&selection, 0, sizeof(selection));
    selection.map = first->mirror.map;
    selection.x = first->mirror.x;
    selection.y = first->mirror.y;
    /* The party stands at 0,1 facing north for this call
     * (startend.cpp:1138-1167), so the first champion brings what lies on
     * the south side of 0,0. */
    selection.direction = 0;
    selection.mirror_object_id = first->mirror.object_id;
    record = dm2_v1_record_pool_address_mut(
            &owner->record_pools, (int16_t)first->mirror.object_id);
    if (!record ||
        !dm2_v1_boot_select_new_game_champion(profile, &selection) ||
        owner->selected_party.heros_in_party != 1 ||
        owner->source_next_champion_number != 1) {
        return 0;
    }

    /* In this exact startend branch v1d6a2d is set to one before
     * DM2_events_2f3f_04ea(0,1,0,map,0x92): the hand is source-null, lever
     * and hint branches are skipped, `v1e0288` becomes zero, and the
     * destination's subtype-0x7e Actuator byte+4 loses bit 2.  Its only
     * remaining visible-state mutation is c_party::set_hero_flags.  Keep it
     * private and roll it back if the authenticated selection ceases to
     * describe exactly that first hero.  Source: SKULLWIN/c_events.cpp
     * 1996-2104; startend.cpp 1148-1162. */
    old_record4 = record[4];
    old_party = owner->selected_party;
    old_next_champion_number = owner->source_next_champion_number;
    old_released = owner->source_startend_first_champion_released;
    old_release_tick = owner->source_startend_first_champion_tick;
    old_release_object = owner->source_startend_first_champion_object_id;
    record[4] &= (uint8_t)~0x04u;
    owner->selected_party.hero[0].absdir =
        (int8_t)owner->source_party_direction;
    owner->selected_party.hero[0].partypos =
        (int8_t)owner->source_party_direction;
    dm2_v1_party_state_set_hero_flags(&owner->selected_party);
    owner->source_next_champion_number = 0;
    owner->source_startend_first_champion_released = 1;
    /* c_timerdata::init establishes gametick zero for a fresh DUNGEON; no
     * timer is queued by this 0x92 path. */
    owner->source_startend_first_champion_tick = 0u;
    owner->source_startend_first_champion_object_id = first->mirror.object_id;
    if (owner->selected_party.hero[0].partypos !=
            (int8_t)owner->preselection_entrance.direction ||
        owner->selected_party.hero[0].absdir !=
            (int8_t)owner->preselection_entrance.direction ||
        (owner->selected_party.hero[0].heroflag & 0x4000) == 0 ||
        owner->source_next_champion_number != 0 ||
        !owner->source_startend_first_champion_released) {
        record[4] = old_record4;
        owner->selected_party = old_party;
        owner->source_next_champion_number = old_next_champion_number;
        owner->source_startend_first_champion_released = old_released;
        owner->source_startend_first_champion_tick = old_release_tick;
        owner->source_startend_first_champion_object_id = old_release_object;
        return 0;
    }
    return 1;
}

int dm2_v1_boot_select_new_game_champion(
    DM2_V1_BootProfile *profile,
    const DM2_V1_BootNewGamePartySelection *selection)
{
    DM2_V1_GameLoadWorldOwner *owner;

    if (!profile || !selection || !profile->game_load_world_owner ||
        profile->source_game_load_session_ready) return 0;
    owner = (DM2_V1_GameLoadWorldOwner *)profile->game_load_world_owner;
    if (!dm2_v1_game_load_world_owner_is_prepared(owner) ||
        !owner->source_preselection_ready ||
        !owner->actuator_generators_processed ||
        !owner->source_map_context_materialized ||
        !owner->preselection_local_graphics.valid ||
        !owner->preselection_map_doors.committed ||
        !owner->preselection_map_objects.committed ||
        !owner->preselection_map_texts.committed ||
        !owner->preselection_map_teleporters.committed ||
        !owner->preselection_map_actuators.committed ||
        !owner->preselection_map_creatures.committed ||
        !owner->preselection_creature_possessions_materialized ||
        !owner->preselection_mirror_roster.valid ||
        !owner->preselection_light.valid ||
        !owner->preselection_scene_materialized ||
        !owner->preselection_view.valid) return 0;
    if (!dm2_v1_game_load_world_owner_select_champion(owner, selection)) {
        return 0;
    }

    /* A mirror click changes the source party, event queue, possession roots,
     * CAII-backed records and timer prerequisites as one private transaction.
     * Refresh the retained candidate from that same owner immediately; leaving
     * the pre-click clone in the profile would make a later handoff observe a
     * stale party while the source owner reports the new click order.  The
     * helper replaces the old candidate only after the complete clone has
     * succeeded, so a failed refresh remains private and cannot publish a
     * partially selected session. */
    if (profile->game_load_runtime_session_candidate &&
        owner->source_startend_first_champion_released &&
        !dm2_v1_boot_retain_runtime_session_candidate(profile, owner)) {
        return 0;
    }
    return 1;
}

int dm2_v1_boot_commit_new_game_session(DM2_V1_BootProfile *profile)
{
    return dm2_v1_runtime_commit_source_game_load(profile);
}

int dm2_v1_boot_commit_sksave_resume_session(DM2_V1_BootProfile *profile)
{
    if (!profile || !profile->sksave_game_load_source ||
        profile->game_load_world_owner) return 0;
    return dm2_v1_runtime_commit_source_game_load(profile);
}

int dm2_v1_boot_prepared_new_game_input(
    DM2_V1_BootProfile *profile, int source_event)
{
    DM2_V1_GameLoadWorldOwner *owner;

    if (!profile || profile->source_game_load_session_ready ||
        !(owner = (DM2_V1_GameLoadWorldOwner *)
            profile->game_load_world_owner) ||
        !dm2_v1_game_load_world_owner_is_prepared(owner) ||
        !owner->source_preselection_ready ||
        !owner->source_map_context_materialized || owner->committed ||
        owner->champion_selection_materialized ||
        owner->selected_mirror_count != 0u) {
        return 0;
    }
    /* uiinput.cpp routes exactly 1/2 to DM2_PERFORM_TURN_SQUAD and 3..6
     * to DM2_PERFORM_MOVE.  These two private atoms reject every source
     * branch whose mutable party/session ownership is not yet present. */
    if (source_event == 1 || source_event == 2) {
        return dm2_v1_game_load_world_owner_turn_preselection(
            owner, source_event);
    }
    if (source_event >= 3 && source_event <= 6) {
        return dm2_v1_game_load_world_owner_move_preselection(
            owner, source_event);
    }
    return 0;
}

int dm2_v1_boot_select_prepared_new_game_champion_by_mirror(
    DM2_V1_BootProfile *profile, uint16_t mirror_object_id)
{
    DM2_V1_GameLoadWorldOwner *owner;
    DM2_V1_BootChampionSelectionCensus roster;
    DM2_V1_BootChampionSelectionCandidate resolved;
    DM2_V1_BootNewGamePartySelection selection;
    const DM2_V1_GameLoadPreselectionViewCell *front = NULL;
    const int retail_68k_startend = profile &&
        (profile->platform == DM2_PLATFORM_FMTOWNS_JA ||
         profile->platform == DM2_PLATFORM_MAC_EN);
    int i;


    if (!profile || mirror_object_id == 0u ||
        profile->source_game_load_session_ready ||
        !(owner = (DM2_V1_GameLoadWorldOwner *)
            profile->game_load_world_owner) ||
        !dm2_v1_game_load_world_owner_is_prepared(owner) ||
        !owner->source_preselection_ready ||
        !owner->source_map_context_materialized ||
        owner->committed || owner->source_party_direction > 3u ||
        !dm2_v1_boot_prepared_new_game_mirror_roster(profile, &roster)) {
        return 0;
    }
    /* SKProject v5/startend.cpp:1215-1240 DM2_2f3f_0789 admitted the first
     * File_header-rooted champion before the FM Towns or Mac viewport.
     * The visible mirror event confirms it rather than appending another
     * roster member. Keep that source selection intact for GAME_LOAD. */
    if (retail_68k_startend && owner->selected_mirror_count == 1u &&
        owner->selected_mirrors[0].mirror_object_id == mirror_object_id) {
        return 1;
    }
    for (i = 0; i < owner->preselection_view.cell_count; ++i) {
        const DM2_V1_GameLoadPreselectionViewCell *cell =
            &owner->preselection_view.cells[i];
        if (cell->view_square == DM2_SQ_D0C && cell->source_available) {
            front = cell;
            break;
        }
    }
    /* The 68k retail start stores the first visible mirror on the entrance
     * cell itself.  Unlike the PC-DOS title projection, that source event is
     * not represented by the forward D0C cell; retain the authenticated
     * current-cell root as the edition-native fallback. */
    if (!front && !owner->dungeon.source_words_big_endian &&
        !retail_68k_startend) return 0;

    for (i = 0; i < roster.candidate_count; ++i) {
        const DM2_V1_BootChampionSelectionCandidate *candidate =
            &roster.candidates[i];

        if (!candidate->valid || candidate->mirror.object_id !=
                mirror_object_id) {
            continue;
        }
        /* The event dispatcher reaches a subtype-0x7e record from the
         * presently loaded map and passes ddat.v1e0258 as ebxl.  Before a
         * live movement owner exists, this is the exact File_header pose
         * retained by DM2_move_2fcf_0b8b, not a host-panel direction.
         * SKProject: skevents.cpp around 3C7E5; skhero.cpp:1054-1101. */
        {
            const int at_front = front &&
                candidate->mirror.map == owner->source_party_map &&
                candidate->mirror.x == front->map_x &&
                candidate->mirror.y == front->map_y;
            const int at_current = owner->dungeon.source_words_big_endian &&
                candidate->mirror.map == owner->source_party_map &&
                candidate->mirror.x == owner->source_party_x &&
                candidate->mirror.y == owner->source_party_y;
            const int at_retail_68k_startend = retail_68k_startend &&
                i == (int)(owner->selected_mirror_count ?
                    owner->selected_mirror_count - 1u : 0u) &&
                candidate->mirror.map == owner->current_map &&
                candidate->mirror.object_id != 0u;
            if ((!at_front && !at_current && !at_retail_68k_startend) ||
            (!owner->dungeon.source_words_big_endian &&
             !retail_68k_startend &&
             candidate->mirror.direction !=
                 ((owner->source_party_direction + 2u) & 3u))) {
            /* PC-DOS stores the mirror-facing direction in the little-endian
             * DB3 handle as the opposite-facing root used by the original
             * title viewport. The 68k editions retain the same source root
             * but their big-endian File_header loader exposes the native
             * actor direction; the mirror event is still identified by the
             * authenticated map/x/y/object chain, not a DOS-only direction
             * literal. */
            /* STARTEND's private (0,0) selection is retained first in the
             * source roster. It is not the later D0C viewport target. */
            continue;
            }
        }
        memset(&resolved, 0, sizeof(resolved));
        if (!dm2_v1_boot_champion_selection_candidate(
                profile, candidate->mirror.map, candidate->mirror.x,
                candidate->mirror.y,
                (owner->dungeon.source_words_big_endian || retail_68k_startend)
                    ? candidate->mirror.direction
                    : owner->source_party_direction,
                &resolved) ||
            !resolved.valid || !resolved.incomplete_game_load ||
            resolved.mirror.object_id != candidate->mirror.object_id ||
            resolved.mirror.map != candidate->mirror.map ||
            resolved.mirror.x != candidate->mirror.x ||
            resolved.mirror.y != candidate->mirror.y ||
            resolved.revive_data.hero_type !=
                candidate->revive_data.hero_type) {
            return 0;
        }
        memset(&selection, 0, sizeof(selection));
        selection.map = resolved.mirror.map;
        selection.x = resolved.mirror.x;
        selection.y = resolved.mirror.y;
        selection.direction = resolved.selection_direction;
        selection.mirror_object_id = resolved.mirror.object_id;
        return dm2_v1_boot_select_new_game_champion(profile, &selection);
    }
    return 0;
}

int dm2_v1_boot_select_prepared_new_game_champion_at_viewport(
    DM2_V1_BootProfile *profile, int viewport_x, int viewport_y)
{
    DM2_V1_GameLoadWorldOwner *owner;
    DM2_V1_BootChampionSelectionCensus roster;
    const DM2_V1_GameLoadPreselectionViewCell *front = NULL;
    const int retail_68k_startend = profile &&
        (profile->platform == DM2_PLATFORM_FMTOWNS_JA ||
         profile->platform == DM2_PLATFORM_MAC_EN);
    int i;

    /* The source C080 viewport command does not use host-authored pixel
     * rectangles to identify a mirror.  It resolves the current D0C cell,
     * then walks that cell's authenticated record chain.  Keep the host
     * coordinates as a zone check only; object identity remains source-owned.
     * The 224x136 rectangle is the original DM2/DM1 viewport on the 320x200
     * framebuffer. */
    if (!profile || viewport_x < 0 || viewport_x >= 224 ||
        viewport_y < 33 || viewport_y >= 169 ||
        profile->source_game_load_session_ready ||
        !(owner = (DM2_V1_GameLoadWorldOwner *)profile->game_load_world_owner) ||
        !dm2_v1_game_load_world_owner_is_prepared(owner) ||
        !owner->source_preselection_ready || !owner->preselection_view.valid ||
        !dm2_v1_boot_prepared_new_game_mirror_roster(profile, &roster)) {
        return 0;
    }
    for (i = 0; i < owner->preselection_view.cell_count; ++i) {
        const DM2_V1_GameLoadPreselectionViewCell *cell =
            &owner->preselection_view.cells[i];
        if (cell->view_square == DM2_SQ_D0C && cell->source_available) {
            front = cell;
            break;
        }
    }
    if (!front && !owner->dungeon.source_words_big_endian &&
        !retail_68k_startend) return 0;
    for (i = 0; i < roster.candidate_count; ++i) {
        const DM2_V1_BootChampionSelectionCandidate *candidate =
            &roster.candidates[i];
        {
        const int at_front = front && candidate->valid &&
            candidate->mirror.map == owner->source_party_map &&
            candidate->mirror.x == front->map_x &&
            candidate->mirror.y == front->map_y;
        const int at_current = owner->dungeon.source_words_big_endian &&
            candidate->valid && candidate->mirror.map == owner->source_party_map &&
            candidate->mirror.x == owner->source_party_x &&
            candidate->mirror.y == owner->source_party_y;
        const int at_retail_68k_startend = retail_68k_startend &&
            i == (int)(owner->selected_mirror_count ?
                owner->selected_mirror_count - 1u : 0u) &&
            candidate->valid && candidate->mirror.map == owner->current_map &&
            candidate->mirror.object_id != 0u;
        if ((!at_front && !at_current && !at_retail_68k_startend) ||
            (!owner->dungeon.source_words_big_endian &&
             !retail_68k_startend &&
             candidate->mirror.direction !=
                 ((owner->source_party_direction + 2u) & 3u))) {
            continue;
        }
        return dm2_v1_boot_select_prepared_new_game_champion_by_mirror(
            profile, candidate->mirror.object_id);
        }
    }
    return 0;
}

const void *dm2_v1_boot_new_game_world_readonly(
    const DM2_V1_BootProfile *profile)
{
    const DM2_V1_GameLoadWorldOwner *owner;
    if (!profile || !profile->game_load_world_owner ||
        profile->source_game_load_session_ready) return NULL;
    owner = (const DM2_V1_GameLoadWorldOwner *)profile->game_load_world_owner;
    return dm2_v1_game_load_world_owner_is_prepared(owner) &&
           owner->champion_selection_materialized ? owner : NULL;
}

const void *dm2_v1_boot_new_game_runtime_candidate_readonly(
    const DM2_V1_BootProfile *profile)
{
    const DM2_V1_GameLoadWorldOwner *owner;
    const DM2_V1_GameLoadRuntimeSessionCandidate *candidate;

    if (!profile || profile->source_game_load_session_ready ||
        !profile->game_load_world_owner ||
        !profile->game_load_runtime_session_candidate) {
        return NULL;
    }
    owner = (const DM2_V1_GameLoadWorldOwner *)profile->game_load_world_owner;
    candidate = (const DM2_V1_GameLoadRuntimeSessionCandidate *)
        profile->game_load_runtime_session_candidate;
    if (!dm2_v1_game_load_world_owner_is_prepared(owner) || owner->committed ||
        !candidate->valid ||
        candidate->source_transaction_hash != owner->source_transaction_hash) {
        return NULL;
    }
    return candidate;
}

const void *dm2_v1_boot_prepared_new_game_world_readonly(
    const DM2_V1_BootProfile *profile)
{
    const DM2_V1_GameLoadWorldOwner *owner;
    if (!profile || !profile->game_load_world_owner ||
        profile->source_game_load_session_ready) return NULL;
    owner = (const DM2_V1_GameLoadWorldOwner *)profile->game_load_world_owner;
    return dm2_v1_game_load_world_owner_is_prepared(owner) &&
           owner->source_preselection_ready &&
           owner->actuator_generators_processed &&
           owner->source_map_context_materialized &&
           owner->preselection_local_graphics.valid &&
           owner->preselection_light.valid &&
           owner->preselection_scene_materialized &&
           owner->preselection_view.valid ? owner : NULL;
}

int dm2_v1_boot_prepared_new_game_mirror_roster(
    const DM2_V1_BootProfile *profile,
    DM2_V1_BootChampionSelectionCensus *out_roster)
{
    const DM2_V1_GameLoadWorldOwner *owner;

    if (!out_roster) return 0;
    memset(out_roster, 0, sizeof(*out_roster));
    if (!profile || profile->source_game_load_session_ready ||
        !(owner = (const DM2_V1_GameLoadWorldOwner *)
            profile->game_load_world_owner) ||
        !dm2_v1_game_load_world_owner_is_prepared(owner) ||
        !owner->source_preselection_ready ||
        !owner->preselection_mirror_roster.valid ||
        !owner->preselection_mirror_roster.incomplete_game_load ||
        owner->preselection_mirror_roster.candidate_count <= 0 ||
        owner->preselection_mirror_roster.candidate_count >
            DM2_V1_BOOT_MAX_CHAMPION_SELECTION_CANDIDATES) {
        return 0;
    }
    *out_roster = owner->preselection_mirror_roster;
    return 1;
}

void dm2_v1_boot_cleanup(DM2_V1_BootProfile *profile) {
    if (!profile) return;
    /* The runtime borrows this profile's source-owned GDAT and disc buffers.
     * Release that exact binding before their owner is freed.  This also
     * covers an FM Towns English-companion rejection after runtime bind. */
    dm2_v1_runtime_unbind_boot_profile(profile);
    /* The sound singleton borrows the loader stored in graphics_dat. */
    dm2_v1_sound_bind_gdat_loader(NULL, 0);
    dm2_v1_sound_bind_runtime_queue(NULL);
    dm2_v1_boot_free_runtime_session_candidate(profile);
    if (profile->game_load_world_owner) {
        DM2_V1_GameLoadWorldOwner *owner =
            (DM2_V1_GameLoadWorldOwner *)profile->game_load_world_owner;
        dm2_v1_game_load_world_owner_free(owner);
        free(owner);
        profile->game_load_world_owner = NULL;
    }
    dm2_v1_dos_intro_mve_owner_destroy(profile->dos_intro_mve_owner);
    profile->dos_intro_mve_owner = NULL;
    if (profile->graphics_dat) {
        dm2_v1_boot_graphics_free(
            (DM2_V1_BootGraphicsDat *)profile->graphics_dat);
        profile->graphics_dat = NULL;
    }
    if (profile->dungeon_data) {
        DM2_V1_DungeonData *dd = (DM2_V1_DungeonData *)profile->dungeon_data;
        dm2_v1_dungeon_free(dd);
        free(dd);
        profile->dungeon_data = NULL;
    }
    if (profile->dm2_state) {
        free(profile->dm2_state);
        profile->dm2_state = NULL;
    }
    free(profile->graphics_mem);
    profile->graphics_mem = NULL;
    profile->graphics_mem_size = 0u;
    free(profile->dungeon_mem);
    profile->dungeon_mem = NULL;
    profile->dungeon_mem_size = 0u;
    for (size_t movie_index = 0u;
         movie_index < DM2_V1_MAC_MOVIE_COUNT; ++movie_index) {
        dm2_v1_mac_movie_view_free(&profile->mac_movie_view[movie_index]);
        free(profile->mac_movie_data[movie_index]);
        free(profile->mac_movie_resource[movie_index]);
        free(profile->mac_movie_moov[movie_index]);
        profile->mac_movie_data[movie_index] = NULL;
        profile->mac_movie_resource[movie_index] = NULL;
        profile->mac_movie_moov[movie_index] = NULL;
        profile->mac_movie_data_size[movie_index] = 0u;
        profile->mac_movie_resource_size[movie_index] = 0u;
        profile->mac_movie_moov_size[movie_index] = 0u;
    }
    profile->mac_movie_present_mask = 0u;
    profile->mac_movie_resource_present_mask = 0u;
    profile->mac_movie_moov_present_mask = 0u;
    profile->mac_movie_view_present_mask = 0u;
    for (size_t sound_index = 0u;
         sound_index < DM2_V1_MAC_SOUND_RESOURCE_COUNT; ++sound_index) {
        free(profile->mac_sound_resource_fork[sound_index]);
        profile->mac_sound_resource_fork[sound_index] = NULL;
        profile->mac_sound_resource_fork_size[sound_index] = 0u;
    }
    profile->mac_sound_resource_fork_present_mask = 0u;
    free(profile->mac_application_data);
    free(profile->mac_application_resource);
    profile->mac_application_data = NULL;
    profile->mac_application_resource = NULL;
    profile->mac_application_data_size = 0u;
    profile->mac_application_resource_size = 0u;
    dm2_v1_amiga_lzx_free(profile->amiga_swsh_bytes);
    dm2_v1_amiga_lzx_free(profile->amiga_titl_bytes);
    dm2_v1_amiga_lzx_free(profile->amiga_enda_bytes);
    for (int i = 0; i < 10; ++i) {
        dm2_v1_amiga_lzx_free(profile->amiga_mod_bytes[i]);
        profile->amiga_mod_bytes[i] = NULL;
        profile->amiga_mod_sizes[i] = 0u;
    }
    profile->amiga_mods_ready = 0;
    profile->amiga_swsh_bytes = NULL;
    profile->amiga_titl_bytes = NULL;
    profile->amiga_enda_bytes = NULL;
    profile->amiga_swsh_byte_count = 0u;
    profile->amiga_titl_byte_count = 0u;
    profile->amiga_enda_byte_count = 0u;
    profile->amiga_animation_media_verified = 0;
    dm2_v1_boot_release_fmtowns_disc_image(profile);
    free(profile->fmtowns_twanim_bytes);
    free(profile->fmtowns_skull_bytes);
    free(profile->fmtowns_swoosh_bytes);
    free(profile->fmtowns_title_bytes);
    free(profile->fmtowns_end_bytes);
    profile->fmtowns_twanim_bytes = NULL;
    profile->fmtowns_skull_bytes = NULL;
    profile->fmtowns_swoosh_bytes = NULL;
    profile->fmtowns_title_bytes = NULL;
    profile->fmtowns_end_bytes = NULL;
    profile->fmtowns_twanim_byte_count = 0u;
    profile->fmtowns_skull_byte_count = 0u;
    profile->fmtowns_swoosh_byte_count = 0u;
    profile->fmtowns_title_byte_count = 0u;
    profile->fmtowns_end_byte_count = 0u;
    profile->graphics_path[0] = '\0';
    profile->dungeon_path[0] = '\0';
}

/* ── Diagnostics ─────────────────────────────────────────────────────── */

size_t dm2_v1_diagnostic_report(const DM2_V1_BootProfile *profile,
                                 char *buf, size_t buf_size) {
    if (!profile || !buf || buf_size == 0) return 0;
    int n = snprintf(buf, buf_size,
        "=== DM2 V1 Boot Profile ===\n"
        "Game:         %s\n"
        "Platform:     %s (%s)\n"
        "Asset root:   %s\n"
        "GRAPHICS:     %s\n"
        "  size:       %zu bytes\n"
        "  MD5:        %.32s%s\n"
        "DUNGEON:      %s\n"
        "  size:       %zu bytes\n"
        "  MD5:        %.32s%s\n"
        "Resolved names:%s\n"
        "Hash verified:%s\n"
        "Save root:    %s\n"
        "\n"
        "=== Deterministic Config ===\n"
        "Tick rate:    %u.%u Hz (~%u ms/tick)\n"
        "Dungeon move: 0x%04x Q8 (%.2f sq/tick)\n"
        "Outdoor move: 0x%04x Q8 (%.2f sq/tick)\n"
        "Max levels:   %u\n"
        "Dungeon seed: %u\n"
        "Day cycle:    %u min (%u ticks)\n"
        "Max champions:%u\n",
        profile->game_id,
        profile->platform_label,
        profile->version_id,
        profile->asset_root,
        profile->graphics_path[0] ? profile->graphics_path : "(not found)",
        profile->graphics_size,
        profile->graphics_md5,
        profile->assets_verified ? "" : "  ← UNVERIFIED",
        profile->dungeon_path[0] ? profile->dungeon_path : "(not found)",
        profile->dungeon_size,
        profile->dungeon_md5,
        profile->assets_verified ? "" : "  ← UNVERIFIED",
        profile->use_dm2_filenames ? " DM2GRAPHICS.DAT/DM2DUNGEON.DAT" : " GRAPHICS.DAT/DUNGEON.DAT",
        profile->assets_verified ? "YES" : "NO",
        profile->save_root,
        profile->deterministic.tick_rate_hz,
        profile->deterministic.tick_rate_hz_frac,
        profile->deterministic.tick_ms,
        profile->deterministic.dungeon_move_speed,
        (double)profile->deterministic.dungeon_move_speed / 256.0,
        profile->deterministic.outdoor_move_speed,
        (double)profile->deterministic.outdoor_move_speed / 256.0,
        profile->deterministic.max_levels,
        profile->deterministic.dungeon_seed,
        profile->deterministic.day_cycle_minutes,
        profile->deterministic.day_cycle_ticks,
        profile->deterministic.max_champions
    );
    if ((size_t)n >= buf_size) return buf_size;
    return (size_t)n;
}

const char *dm2_v1_boot_source_evidence(void) {
    return
        "DM2 V1 Boot Profile — Phase 1 implementation\n"
        "Source: SKULL.ASM T560  — DUNGEON_Load: header parsing, dungeon_seed\n"
        "Source: SKULL.ASM T000  — DM2 title screen / startup entry\n"
        "Source: SKULL.ASM T800  — outdoor/shop/NPC entry points\n"
        "Source: SKULL.ASM T520  — party placement and start position\n"
        "Source: SKULL.ASM T048  — platform detection and version label\n"
        "Source: SKULL.ASM T200  — save namespace resolution\n"
        "Asset hashes: PC EN=25247ede4dabb6a71e5dabdfbcd5907d/6caccd7875009e82fe2e28e7f6d6adc0\n"
        "              PC FR=b4d733576ea60c41737f79f212faf528\n"
        "              PC Jewel=e52ab5e01715042b16a4dcff02052e5d\n";
}

int dm2_v1_boot_source_menu_plan(const DM2_V1_BootProfile *profile,
                                 uint8_t menu, DM2_V1_SourceMenuPlan *out)
{
    const DM2_V1_AssetLoader *loader;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    loader = dm2_v1_boot_asset_loader(profile);
    if (!loader) return 0;
    /* SKWINDOS/dm2byh.cpp:4553-4574 scans text fields in order.
     * A zero low byte uses the text index as the returned menu code. */
    for (uint8_t field = 0; field < 20u; ++field) {
        DM2_V1_GdatTextReceipt text;
        uint16_t data = 0u;
        if (!dm2_v1_query_gdat_text_receipt(loader, 0x1a, menu, field, &text) ||
            !text.accepted || !text.byte_count || !text.text[0]) continue;
        (void)dm2_v1_query_gdat_entry_data_index(loader, 0x1a, menu, 0x0b,
                                                field, &data);
        out->code[out->count] = (uint8_t)data ? (uint8_t)data : field;
        memcpy(out->text[out->count], text.text, sizeof(text.text));
        ++out->count;
    }
    return out->count != 0u;
}

int dm2_v1_boot_reset_defeated_session(DM2_V1_BootProfile *profile)
{
    DM2_V1_BootNewDungeonReceipt receipt;
    if (!profile || !dm2_v1_runtime_all_heroes_defeated() ||
        (!dm2_v1_boot_uses_pc_interface(profile))) return 0;
    /* SKW_END_GAME calls GAME_LOAD after Restart Game. LOAD_NEW_DUNGEON
     * restores the original structure before the selected save is read.
     * The defeated session is terminal, so its owners can then be released. */
    if (!dm2_v1_boot_load_new_dungeon(profile, &receipt)) return 0;
    dm2_v1_runtime_unbind_boot_profile(profile);
    dm2_v1_boot_free_runtime_session_candidate(profile);
    if (profile->game_load_world_owner) {
        DM2_V1_GameLoadWorldOwner *owner = profile->game_load_world_owner;
        dm2_v1_game_load_world_owner_free(owner);
        free(owner);
        profile->game_load_world_owner = NULL;
    }
    dm2_v1_runtime_init(profile);
    return 1;
}

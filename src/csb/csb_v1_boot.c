#include "csb_v1_amiga_english_programs.h"
#include "csb_v1_amiga_spell_table.h"
#include "csb_v1_boot.h"
#include "csb_v1_f0169_native.h"
#include "firestaff_x68k_media_receipt.h"
#include "csb_v1_startup_session_contract_pc34_compat.h"

#include "asset_find_by_hash.h"
#include "csb_v1_csbgraphics_dat_real_scan.h"
#include "csb_v1_csbgraphics_runtime_plan.h"
#include "csb_v1_graphics_atari_st_loader_pc34_compat.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "csb_v1_engine_version_display_pc34_compat.h"
#include "csb_v1_fmtowns_game.h"
#include "csb_v1_fmtowns_cd.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_amiga_graphics_dat.h"
#include "csb_v1_inscription_presentation.h"
#include "csb_v1_save_load_pc34_compat.h"
#include "csb_v1_viewport_d3l2_d3r2_f0111_door_pc34_compat.h"
#include "csb_v1_startup_session_contract_pc34_compat.h"
#include "dm1_v1_projectile_explosion_render_pc34_compat.h"
#include "entrance_frontend_pc34_compat.h"
#include "entrance_mouse_routes_pc34_compat.h"
#include "firestaff/csb/v1/startup_entrance_pointer_pc34_compat.h"
#include "fs_portable_compat.h"
#include "firestaff_fmtowns_disc.h"
#include "firestaff_zip_extract.h"
#include "swsh_frontend_pc34_compat.h"
#include "vga_palette_pc34_compat.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ReDMCSB source-lock for this boot/profile boundary:
 * ENTRANCE.C F0806 lines 409-441 builds the entrance micro-dungeon and
 * selects C28_ENTRANCE_CSB for CSB media.
 * ENTRANCE.C F0806 lines 857-883 waits on the entrance state machine and
 * switches G0298_B_NewGame to C001_MODE_LOAD_DUNGEON.
 * LOADSAVE.C F0435 lines 1940-1944 loads the initial party location from
 * DUNGEON.DAT and sets G0309_i_PartyMapIndex to map 0 for new games.
 */

static const char *const g_csb_boot_graphics_hashes[] = {
    /* ReDMCSB COMPILE.H:199-243: original A31E media family. */
    "21197b1d4994fd835c403d5a33dcac2b",
    /* ReDMCSB COMPILE.H:246-269: A31M shares the I34 reference byte set;
     * TITL.DAT below is required to prove the original Amiga package. */
    "61fbfd56887c94adc26888a9491c6611",
    "ebf6a57af3f27782e358c0490bfd2f2e",
    "e0ce7ac5160ca5540e90cf09ab9fad49",
    "291e1bc6803e3dc4b974c60117ca5d68",
    "cefaddfdf5651df2c91f61b5611a8362",
    "405b757038eea3c263e60f240854d6de", /* F31E CDATA */
    "761d6fc588b31aeaaa9caf3725e111b9", /* F31J CJDATA */
    NULL
};

static const CSB_V1_VariantId g_csb_boot_graphics_variants[] = {
    CSB_V1_VARIANT_AMIGA31_EN,
    CSB_V1_VARIANT_AMIGA31_MULTI,
    CSB_V1_VARIANT_ST21_EN,
    CSB_V1_VARIANT_ST21_EN,
    CSB_V1_VARIANT_AMIGA35_EN,
    CSB_V1_VARIANT_AMIGA35_MULTI,
    CSB_V1_VARIANT_FMTOWNS_EN,
    CSB_V1_VARIANT_FMTOWNS_JA
};

static void csb_v1_boot_free_fmtowns_media(CSB_V1_BootProfile *profile)
{
    uint16_t index;

    if (!profile) return;
    free(profile->fmtowns_graphics_bytes);
    free(profile->fmtowns_layout696_bytes);
    free(profile->fmtowns_dungeon_bytes);
    free(profile->fmtowns_executable_bytes);
    free(profile->fmtowns_mini_bytes);
    free(profile->fmtowns_animtw_bytes);
    free(profile->fmtowns_title_bytes);
    free(profile->fmtowns_story_bytes);
    free(profile->fmtowns_ending_bytes);
    free(profile->fmtowns_switch_bytes);
    free(profile->fmtowns_utility_bytes);
    for (index = 0u; index < profile->fmtowns_portrait_count; ++index)
        free(profile->fmtowns_portrait_bytes[index]);
    profile->fmtowns_graphics_bytes = NULL;
    profile->fmtowns_graphics_size = 0u;
    profile->fmtowns_layout696_bytes = NULL;
    profile->fmtowns_layout696_size = 0u;
    profile->fmtowns_dungeon_bytes = NULL;
    profile->fmtowns_dungeon_size = 0u;
    profile->fmtowns_executable_bytes = NULL;
    profile->fmtowns_executable_size = 0u;
    profile->fmtowns_mini_bytes = NULL;
    profile->fmtowns_mini_size = 0u;
    profile->fmtowns_animtw_bytes = NULL;
    profile->fmtowns_animtw_size = 0u;
    profile->fmtowns_title_bytes = NULL;
    profile->fmtowns_title_size = 0u;
    profile->fmtowns_story_bytes = NULL;
    profile->fmtowns_story_size = 0u;
    profile->fmtowns_ending_bytes = NULL;
    profile->fmtowns_ending_size = 0u;
    profile->fmtowns_switch_bytes = NULL;
    profile->fmtowns_switch_size = 0u;
    profile->fmtowns_utility_bytes = NULL;
    profile->fmtowns_utility_size = 0u;
    profile->fmtowns_portrait_count = 0u;
}

static void csb_v1_boot_free_native_media(CSB_V1_BootProfile *profile)
{
    if (!profile) return;
    free(profile->media_graphics_bytes);
    free(profile->media_dungeon_bytes);
    profile->media_graphics_bytes = NULL;
    profile->media_graphics_size = 0u;
    profile->media_dungeon_bytes = NULL;
    profile->media_dungeon_size = 0u;
}

/* M12 materializes an admitted A31M package under this exact leaf. The
 * A31M title sidecar is only a presentation discriminator after that
 * selected-package handoff: a shared or generic CSB directory can contain a
 * valid PC34 GRAPHICS.DAT and an unrelated A31M TITL.DAT at the same time.
 * ReDMCSB COMPILE.H:199-243 keeps the media families separate, so never use
 * a neighbouring TITL.DAT to rewrite an already hash-admitted PC34 pair. */
static int csb_v1_boot_root_is_selected_amiga31_cache(const char *root)
{
    const char *slash;
    const char *backslash;
    const char *leaf;

    if (!root || !root[0]) return 0;
    slash = strrchr(root, '/');
    backslash = strrchr(root, '\\');
    leaf = slash;
    if (!leaf || (backslash && backslash > leaf)) leaf = backslash;
    leaf = leaf ? leaf + 1 : root;
    return strcmp(leaf, "csb-amiga31-multi") == 0;
}

/* Bind the A31M/A33M title discriminator to the selected graphics package.
 * A nested original ZIP -> ADF receipt keeps its full virtual path, while an
 * installed AmigaDOS folder uses TITL.DAT beside Graphics.DAT. Never search
 * the outer archive or an unrelated neighbouring host directory.
 * ReDMCSB APPA.C:51-81 selects TITL/ANIM/APPB in this disk context;
 * unique ASCII case matching preserves AmigaDOS companion names on POSIX. */
static int csb_v1_boot_selected_amiga31_title_path(
    const char *graphics_path, char *out, size_t out_size)
{
    const char *component;
    const char *next;
    char parent[ASSET_PATH_MAX];

    if (!graphics_path || !out || out_size == 0u) return 0;
    if (!strstr(graphics_path, "::")) {
        return FSP_ParentDir(parent, sizeof(parent), graphics_path) &&
               FSP_FindUniqueFileIgnoreCase(parent, "TITL.DAT", out, out_size) == 1;
    }
    component = graphics_path;
    while ((next = strstr(component, "::")) != NULL) component = next + 2;
    if (component == graphics_path || !component[0]) return 0;
    if ((size_t)(component - graphics_path) + strlen("TITL.DAT") >= out_size)
        return 0;
    snprintf(out, out_size, "%.*s%s", (int)(component - graphics_path),
             graphics_path, "TITL.DAT");
    return 1;
}

static uint32_t csb_v1_boot_packaged_capture_hash_step_pc34(uint32_t hash,
                                                            uint32_t value)
{
    hash ^= value;
    hash *= 16777619u;
    return hash;
}

static int csb_v1_boot_runtime_execute_startup_firestaff_input_gate_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    int menu_input,
    CSB_V1_BootStartupInputGateReceipt_PC34 *out_receipt);
static int csb_v1_boot_runtime_execute_startup_pointer_gate_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    int x,
    int y,
    unsigned int button_mask,
    CSB_V1_BootStartupInputGateReceipt_PC34 *out_receipt);
static int csb_v1_boot_startup_host_decision_from_action_receipt_pc34(
    const CSB_V1_BootStartupActionReceipt_PC34 *receipt,
    CSB_V1_BootStartupHostDecisionReceipt_PC34 *out_decision);
extern int csb_v1_startup_execute_render_plan_pc34(
    const CSB_V1_StartupRenderPlan_PC34 *plan,
    const CSB_V1_StartupRenderExecutor_PC34 *executor);

static int csb_v1_boot_count_unique_hashes_pc34(const uint32_t *hashes,
                                                int count)
{
    int unique_count = 0;
    int i;
    if (!hashes || count <= 0) {
        return 0;
    }
    for (i = 0; i < count; ++i) {
        int j;
        int seen = 0;
        if (hashes[i] == 0u) {
            continue;
        }
        for (j = 0; j < i; ++j) {
            if (hashes[j] == hashes[i]) {
                seen = 1;
                break;
            }
        }
        if (!seen) {
            ++unique_count;
        }
    }
    return unique_count;
}

static const char *const g_csb_boot_dungeon_hashes[] = {
    "6695d2acebce49f95db1d8f3a5c733de",
    "83c56cf1b779e7460a55c9299ebeb04b", /* F31E CDATA */
    "7ca51c17ef8bd542ca5f0273672ec1a5", /* F31J CJDATA */
    NULL
};

static const char *const g_csb_boot_fast_scan_subdirs[] = {
    "csb",
    "csb-atari-st-2x",
    "csb-amiga-35-en",
    "csb-amiga-35-multilingual",
    "csb-fmtowns-en",
    "csb-fmtowns-ja",
    "csb-extras",
    NULL
};

static void csb_v1_boot_copy(char *dst, size_t dst_size, const char *src);

/* M12 normally materializes archive members before the M11 launch handoff,
 * but the CSB boot API is also used directly by the CLI and real-data probes.
 * A hash match represented as archive::member is discovery evidence, not an
 * fopen-able runtime path. Keep the two required bytes as one private pair
 * and recheck both hashes before publishing them to the profile.
 *
 * ReDMCSB LOADSAVE.C F0435 lines 1936-1944 opens the selected dungeon as an
 * ordinary file after media selection; it never treats a container locator as
 * a game-data handle. */
static int csb_v1_boot_path_is_virtual_asset_pc34(const char *path)
{
    return path && strstr(path, "::") != NULL;
}

/* ReDMCSB STARTUP2.C F1051 and SOUND.C F1051 preload A31E/A31M/A33M
 * sound records before entrance. Keep the authenticated graphics container
 * as their owner for loose media too. The existing native-media cleanup
 * releases it, and virtual assets already have the same owner. */
static int csb_v1_boot_retain_amiga31_graphics(CSB_V1_BootProfile *profile)
{
    FILE *file;
    long length;
    uint8_t *bytes;
    if (profile->media_graphics_bytes)
        return profile->media_graphics_size != 0u &&
            asset_memory_matches_md5(profile->media_graphics_bytes,
                profile->media_graphics_size, profile->graphics_md5);
    file = fopen(profile->graphics_path, "rb");
    if (!file) return 0;
    if (fseek(file, 0L, SEEK_END) != 0 || (length = ftell(file)) < 0 ||
        (unsigned long)length < CSB_AMIGA_GRAPHICS_MIN_SIZE ||
        (unsigned long)length > CSB_AMIGA_GRAPHICS_MAX_SIZE ||
        fseek(file, 0L, SEEK_SET) != 0) {
        fclose(file);
        return 0;
    }
    bytes = (uint8_t *)malloc((size_t)length);
    if (!bytes) { fclose(file); return 0; }
    if (fread(bytes, 1u, (size_t)length, file) != (size_t)length) {
        fclose(file);
        free(bytes);
        return 0;
    }
    if (fclose(file) != 0 ||
        !csb_v1_amiga_graphics_probe(bytes, (size_t)length) ||
        !asset_memory_matches_md5(bytes, (size_t)length, profile->graphics_md5)) {
        free(bytes);
        return 0;
    }
    profile->media_graphics_bytes = bytes;
    profile->media_graphics_size = (size_t)length;
    return 1;
}

static int csb_v1_boot_load_native_runtime_pair_pc34(CSB_V1_BootProfile *profile)
{
    int graphics_virtual;
    int dungeon_virtual;

    if (!profile || !profile->graphics_path[0] || !profile->dungeon_path[0] ||
        !profile->graphics_md5[0] || !profile->dungeon_md5[0]) return 0;
    graphics_virtual = csb_v1_boot_path_is_virtual_asset_pc34(
        profile->graphics_path);
    dungeon_virtual = csb_v1_boot_path_is_virtual_asset_pc34(
        profile->dungeon_path);
    if (!graphics_virtual && !dungeon_virtual) {
        if (profile->variant_id == CSB_V1_VARIANT_AMIGA31_EN ||
            profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI)
            return csb_v1_boot_retain_amiga31_graphics(profile);
        return 1;
    }
    /* The scanner's matched paths are the ownership receipt.  Read virtual
     * members through the container reader into process-owned RAM; retain
     * their locators for the consumers that can read virtual paths directly.
     * ReDMCSB LOADSAVE.C F0435 opens selected media, it does not create a
     * replacement host package. */
    csb_v1_boot_free_native_media(profile);
    if ((graphics_virtual &&
         !asset_read_virtual_path_alloc(profile->graphics_path,
                                        &profile->media_graphics_bytes,
                                        &profile->media_graphics_size)) ||
        (dungeon_virtual &&
         !asset_read_virtual_path_alloc(profile->dungeon_path,
                                        &profile->media_dungeon_bytes,
                                        &profile->media_dungeon_size)) ||
        (graphics_virtual && profile->media_graphics_size == 0u) ||
        (dungeon_virtual && profile->media_dungeon_size == 0u)) {
        csb_v1_boot_free_native_media(profile);
        return 0;
    }
    if (!graphics_virtual &&
        (profile->variant_id == CSB_V1_VARIANT_AMIGA31_EN ||
         profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI) &&
        !csb_v1_boot_retain_amiga31_graphics(profile)) {
        csb_v1_boot_free_native_media(profile);
        return 0;
    }
    return 1;
}

enum { CSB_V1_BOOT_SWOOSH_SOURCE_BYTES_PC34 = 9078 };

static uint32_t csb_v1_boot_swoosh_fnv1a_pc34(const uint8_t *bytes,
                                               size_t byte_count)
{
    uint32_t hash = 2166136261u;
    size_t index;

    if (!bytes || byte_count != CSB_V1_BOOT_SWOOSH_SOURCE_BYTES_PC34) {
        return 0u;
    }
    for (index = 0u; index < byte_count; ++index) {
        hash ^= bytes[index];
        hash *= 16777619u;
    }
    return hash ? hash : 1u;
}

int csb_v1_boot_load_swoosh_source_pc34(CSB_V1_BootProfile *profile)
{
    static const char *const names[] = {
        /* ReDMCSB SWSHSND.C owns G0746.  Original PC3.4 packages use both
         * the source-style filename and extension-renamed distribution
         * forms; all still have the exact same fixed DMA byte count. */
        "SWSHSND.C", "SWSHSND.DAT", "SWSH.SND", "SWSHSDAT.BIN",
        "SWSHSDAT.DAT", NULL
    };
    static const char *const dirs[] = { "", "DATA", "data", NULL };
    unsigned int directory;
    unsigned int name;

    if (!profile) return 0;
    profile->swoosh_source_path[0] = '\0';
    memset(profile->swoosh_source_bytes, 0, sizeof(profile->swoosh_source_bytes));
    profile->swoosh_source_fnv1a = 0u;
    profile->swoosh_source_bound = 0;
    if (!profile->assets_verified || !profile->asset_root[0]) return 0;

    for (directory = 0u; dirs[directory]; ++directory) {
        for (name = 0u; names[name]; ++name) {
            char path[sizeof(profile->swoosh_source_path)];
            FILE *file;
            size_t read_count;
            int written;

            written = dirs[directory][0]
                ? snprintf(path, sizeof(path), "%s/%s/%s", profile->asset_root,
                           dirs[directory], names[name])
                : snprintf(path, sizeof(path), "%s/%s", profile->asset_root,
                           names[name]);
            if (written <= 0 || (size_t)written >= sizeof(path)) continue;
            file = fopen(path, "rb");
            if (!file) continue;
            int trailing_bytes;
            int close_failed;

            read_count = fread(profile->swoosh_source_bytes, 1u,
                               sizeof(profile->swoosh_source_bytes), file);
            /* fclose() must run before the || chain can short-circuit: a
             * candidate larger than swoosh_source_bytes makes the fgetc test
             * true, and the old form then leaked one handle per rejected
             * candidate across all 4 directories x 5 names. */
            trailing_bytes = (fgetc(file) != EOF);
            close_failed = (fclose(file) != 0);
            if (trailing_bytes || close_failed ||
                read_count != sizeof(profile->swoosh_source_bytes)) {
                continue;
            }
            profile->swoosh_source_fnv1a = csb_v1_boot_swoosh_fnv1a_pc34(
                profile->swoosh_source_bytes,
                sizeof(profile->swoosh_source_bytes));
            if (profile->swoosh_source_fnv1a == 0u) continue;
            csb_v1_boot_copy(profile->swoosh_source_path,
                             sizeof(profile->swoosh_source_path), path);
            profile->swoosh_source_bound = 1;
            return 1;
        }
    }
    /* Fallback: extract SWSHSND from SWOOSH executable (LZEXE-compressed). */
    {
        static const char *const exe_names[] = {
            "SWOOSH", "SWOOSH.DAT", NULL
        };
        unsigned int ed, en;
        for (ed = 0u; dirs[ed]; ++ed) {
            for (en = 0u; exe_names[en]; ++en) {
                char path[sizeof(profile->swoosh_source_path)];
                FILE *file;
                long file_size;
                unsigned char *exe_buf;
                size_t read_count;
                int written;

                written = dirs[ed][0]
                    ? snprintf(path, sizeof(path), "%s/%s/%s",
                               profile->asset_root, dirs[ed], exe_names[en])
                    : snprintf(path, sizeof(path), "%s/%s",
                               profile->asset_root, exe_names[en]);
                if (written <= 0 || (size_t)written >= sizeof(path)) continue;
                file = fopen(path, "rb");
                if (!file) continue;
                if (fseek(file, 0, SEEK_END) != 0) { fclose(file); continue; }
                file_size = ftell(file);
                if (file_size <= 0 || file_size > 1024L * 1024L) {
                    fclose(file); continue;
                }
                rewind(file);
                exe_buf = (unsigned char *)malloc((size_t)file_size);
                if (!exe_buf) { fclose(file); continue; }
                read_count = fread(exe_buf, 1u, (size_t)file_size, file);
                fclose(file);
                if (read_count != (size_t)file_size) { free(exe_buf); continue; }

                if (SWSH_Compat_ExtractSoundFromExe(
                        exe_buf, (unsigned int)file_size,
                        profile->swoosh_source_bytes,
                        sizeof(profile->swoosh_source_bytes),
                        &profile->swoosh_source_fnv1a)) {
                    free(exe_buf);
                    csb_v1_boot_copy(profile->swoosh_source_path,
                                     sizeof(profile->swoosh_source_path), path);
                    profile->swoosh_source_bound = 1;
                    return 1;
                }
                free(exe_buf);
            }
        }
    }

    memset(profile->swoosh_source_bytes, 0, sizeof(profile->swoosh_source_bytes));
    return 0;
}

enum {
    CSB_V1_GRAPHIC_TITLE = 1u,
    CSB_V1_GRAPHIC_ENTRANCE_LEFT_DOOR = 2u,
    CSB_V1_GRAPHIC_ENTRANCE_RIGHT_DOOR = 3u,
    CSB_V1_GRAPHIC_ENTRANCE_SCREEN = 4u,
    CSB_V1_GRAPHIC_ENTRANCE_CREDITS = 5u,
    CSB_V1_GRAPHIC_HUD_INVENTORY = 17u,
    CSB_V1_GRAPHIC_HUD_RESURRECT = 40u,
    CSB_V1_CSBGRAPHICS_HUD_INVENTORY = 17u,
    CSB_V1_CSBGRAPHICS_HUD_RESURRECT = 40u
};

static void csb_v1_boot_startup_asset_binding_set_pc34(
    CSB_V1_StartupAssetSelection_PC34 *selection,
    CSB_V1_StartupAssetRole_PC34 role,
    CSB_V1_StartupAssetSource_PC34 source,
    uint32_t graphic_index,
    const char *path,
    int verified)
{
    CSB_V1_StartupAssetBinding_PC34 *binding;
    if (!selection || role <= CSB_V1_STARTUP_ASSET_ROLE_NONE_PC34 ||
        role >= CSB_V1_STARTUP_ASSET_ROLE_COUNT_PC34) {
        return;
    }
    binding = &selection->bindings[role];
    memset(binding, 0, sizeof(*binding));
    binding->role = role;
    binding->source = source;
    binding->graphic_index = graphic_index;
    binding->verified = verified ? 1 : 0;
    binding->rejects_generic_or_test_asset =
        selection->reject_generic_or_test_assets;
    snprintf(binding->path, sizeof(binding->path), "%s", path ? path : "");
}

static int csb_v1_boot_csbgraphics_has_m11_entry_pc34(
    const CSB_V1_BootProfile *profile,
    uint32_t entry_index)
{
    return profile && profile->csbgraphics_cache.loaded &&
           profile->csbgraphics_runtime_plan.ready &&
           csb_v1_csbgraphics_runtime_plan_find_entry(
               &profile->csbgraphics_runtime_plan, entry_index) != NULL;
}

/* Viewport.cpp custom backgrounds consume a bitmap/mask pair from the same
 * GRAPHICS.DAT session as the live dungeon frame.  A decoded plan alone is
 * not enough: it must retain the profile's original path, hash and palette
 * provenance before F0128 may receive any custom-background material. */
static int csb_v1_boot_csbgraphics_viewport_material_current_pc34(
    const CSB_V1_BootProfile *profile)
{
    if (!profile || !profile->assets_verified || !profile->graphics_verified ||
        !profile->csbgraphics_cache.loaded ||
        !profile->csbgraphics_runtime_plan.ready ||
        !profile->graphics_path[0] || !profile->graphics_md5[0]) {
        return 0;
    }
    return strcmp(profile->csbgraphics_cache.resolved_path,
                  profile->graphics_path) == 0 &&
           strcmp(profile->csbgraphics_cache.matched_md5,
                  profile->graphics_md5) == 0 &&
           csb_v1_boot_csbgraphics_palette_receipt_ready(profile);
}

int csb_v1_boot_csbgraphics_palette_receipt_ready(
    const CSB_V1_BootProfile *profile)
{
    const CSB_V1_CSBGraphicsDatPaletteSourceReceipt *receipt;

    if (!profile || !profile->csbgraphics_cache.loaded ||
        !profile->csbgraphics_cache.resolved_path[0] ||
        !profile->csbgraphics_cache.matched_md5[0]) {
        return 0;
    }
    receipt = &profile->csbgraphics_palette_receipt;
    return receipt->valid && receipt->decoded_fnv1a != 0u &&
        receipt->entry_span.decompressed_size ==
            CSB_V1_CSBGRAPHICS_DAT_PALETTE_BYTES &&
        strcmp(receipt->source_path,
               profile->csbgraphics_cache.resolved_path) == 0 &&
        strcmp(receipt->source_md5,
               profile->csbgraphics_cache.matched_md5) == 0;
}

void csb_v1_boot_startup_assets_resolve_pc34(CSB_V1_BootProfile *profile)
{
    CSB_V1_StartupAssetSelection_PC34 *selection;
    const char *graphics_path;
    const char *hud_path;
    int graphics_ready;
    int inventory_override;
    int resurrect_override;
    int palette_ready;

    if (!profile) {
        return;
    }
    selection = &profile->startup_assets;
    memset(selection, 0, sizeof(*selection));
    graphics_ready = profile->assets_verified && profile->graphics_verified &&
                     profile->graphics_path[0] != '\0';
    selection->real_graphics_available = graphics_ready ? 1 : 0;
    selection->reject_generic_or_test_assets = graphics_ready ? 1 : 0;
    graphics_path = graphics_ready ? profile->graphics_path : NULL;

    /* ReDMCSB TITLE.C F0437 lines 424-461 loads C001 once, then presents
     * its C424/C425/C426 zones. ENTRANCE.C F0806 lines 721-778 loads
     * C002-C005 and derives all opening frames from C002/C003. */
    csb_v1_boot_startup_asset_binding_set_pc34(
        selection, CSB_V1_STARTUP_ASSET_ROLE_TITLE_PRESENTS_PC34,
        CSB_V1_STARTUP_ASSET_SOURCE_GRAPHICS_DAT_PC34,
        CSB_V1_GRAPHIC_TITLE, graphics_path, graphics_ready);
    csb_v1_boot_startup_asset_binding_set_pc34(
        selection, CSB_V1_STARTUP_ASSET_ROLE_TITLE_CHAOS_PC34,
        CSB_V1_STARTUP_ASSET_SOURCE_GRAPHICS_DAT_PC34,
        CSB_V1_GRAPHIC_TITLE, graphics_path, graphics_ready);
    csb_v1_boot_startup_asset_binding_set_pc34(
        selection, CSB_V1_STARTUP_ASSET_ROLE_TITLE_STRIKES_BACK_PC34,
        CSB_V1_STARTUP_ASSET_SOURCE_GRAPHICS_DAT_PC34,
        CSB_V1_GRAPHIC_TITLE, graphics_path, graphics_ready);
    csb_v1_boot_startup_asset_binding_set_pc34(
        selection, CSB_V1_STARTUP_ASSET_ROLE_ENTRANCE_LEFT_DOOR_PC34,
        CSB_V1_STARTUP_ASSET_SOURCE_GRAPHICS_DAT_PC34,
        CSB_V1_GRAPHIC_ENTRANCE_LEFT_DOOR, graphics_path, graphics_ready);
    csb_v1_boot_startup_asset_binding_set_pc34(
        selection, CSB_V1_STARTUP_ASSET_ROLE_ENTRANCE_RIGHT_DOOR_PC34,
        CSB_V1_STARTUP_ASSET_SOURCE_GRAPHICS_DAT_PC34,
        CSB_V1_GRAPHIC_ENTRANCE_RIGHT_DOOR, graphics_path, graphics_ready);
    csb_v1_boot_startup_asset_binding_set_pc34(
        selection, CSB_V1_STARTUP_ASSET_ROLE_ENTRANCE_SCREEN_PC34,
        CSB_V1_STARTUP_ASSET_SOURCE_GRAPHICS_DAT_PC34,
        CSB_V1_GRAPHIC_ENTRANCE_SCREEN, graphics_path, graphics_ready);
    csb_v1_boot_startup_asset_binding_set_pc34(
        selection, CSB_V1_STARTUP_ASSET_ROLE_ENTRANCE_CREDITS_PC34,
        CSB_V1_STARTUP_ASSET_SOURCE_GRAPHICS_DAT_PC34,
        CSB_V1_GRAPHIC_ENTRANCE_CREDITS, graphics_path, graphics_ready);

    /* CSBWin Graphics.cpp:1918-1983 accepts an override only after its
     * index is parsed. Restrict the startup HUD handoff to the existing
     * geometry-validated M11 entries instead of accepting an arbitrary
     * CSBgraphics.dat payload as a generic test surface. */
    inventory_override = csb_v1_boot_csbgraphics_has_m11_entry_pc34(
        profile, CSB_V1_CSBGRAPHICS_HUD_INVENTORY);
    resurrect_override = csb_v1_boot_csbgraphics_has_m11_entry_pc34(
        profile, CSB_V1_CSBGRAPHICS_HUD_RESURRECT);
    palette_ready = csb_v1_boot_csbgraphics_palette_receipt_ready(profile);
    selection->csbgraphics_available =
        inventory_override || resurrect_override;
    hud_path = selection->csbgraphics_available
        ? profile->csbgraphics_cache.resolved_path : graphics_path;
    csb_v1_boot_startup_asset_binding_set_pc34(
        selection, CSB_V1_STARTUP_ASSET_ROLE_HUD_INVENTORY_PC34,
        inventory_override ? CSB_V1_STARTUP_ASSET_SOURCE_CSBGRAPHICS_DAT_PC34
                           : CSB_V1_STARTUP_ASSET_SOURCE_GRAPHICS_DAT_PC34,
        inventory_override ? CSB_V1_CSBGRAPHICS_HUD_INVENTORY
                           : CSB_V1_GRAPHIC_HUD_INVENTORY,
        inventory_override ? hud_path : graphics_path,
        inventory_override ? palette_ready : graphics_ready);
    csb_v1_boot_startup_asset_binding_set_pc34(
        selection, CSB_V1_STARTUP_ASSET_ROLE_HUD_RESURRECT_PC34,
        resurrect_override ? CSB_V1_STARTUP_ASSET_SOURCE_CSBGRAPHICS_DAT_PC34
                           : CSB_V1_STARTUP_ASSET_SOURCE_GRAPHICS_DAT_PC34,
        resurrect_override ? CSB_V1_CSBGRAPHICS_HUD_RESURRECT
                           : CSB_V1_GRAPHIC_HUD_RESURRECT,
        resurrect_override ? hud_path : graphics_path,
        resurrect_override ? palette_ready : graphics_ready);
}

const CSB_V1_StartupAssetBinding_PC34 *
csb_v1_boot_startup_asset_binding_pc34(
    const CSB_V1_BootProfile *profile,
    CSB_V1_StartupAssetRole_PC34 role)
{
    if (!profile || role <= CSB_V1_STARTUP_ASSET_ROLE_NONE_PC34 ||
        role >= CSB_V1_STARTUP_ASSET_ROLE_COUNT_PC34) {
        return NULL;
    }
    return &profile->startup_assets.bindings[role];
}

const char *csb_v1_boot_startup_asset_source_name_pc34(
    CSB_V1_StartupAssetSource_PC34 source)
{
    switch (source) {
    case CSB_V1_STARTUP_ASSET_SOURCE_GRAPHICS_DAT_PC34: return "graphics.dat";
    case CSB_V1_STARTUP_ASSET_SOURCE_CSBGRAPHICS_DAT_PC34: return "csbgraphics.dat";
    case CSB_V1_STARTUP_ASSET_SOURCE_NONE_PC34:
    default: return "none";
    }
}

static CSB_V1_StartupAssetRole_PC34
csb_v1_boot_startup_role_for_command_pc34(
    const CSB_V1_StartupRenderPlan_PC34 *plan,
    const CSB_V1_StartupAssetCommand_PC34 *command)
{
    if (!plan || !command) {
        return CSB_V1_STARTUP_ASSET_ROLE_NONE_PC34;
    }
    if (command->kind == CSB_V1_STARTUP_ASSET_CLOSED_LEFT_DOOR_PC34) {
        return CSB_V1_STARTUP_ASSET_ROLE_ENTRANCE_LEFT_DOOR_PC34;
    }
    if (command->kind == CSB_V1_STARTUP_ASSET_CLOSED_RIGHT_DOOR_PC34) {
        return CSB_V1_STARTUP_ASSET_ROLE_ENTRANCE_RIGHT_DOOR_PC34;
    }
    if (plan->surface == CSB_V1_STARTUP_RENDER_TITLE_PC34) {
        switch (plan->title_stage) {
        case CSB_V1_STARTUP_STAGE_TITLE_PRESENTS_PC34:
            return CSB_V1_STARTUP_ASSET_ROLE_TITLE_PRESENTS_PC34;
        case CSB_V1_STARTUP_STAGE_TITLE_CHAOS_ZOOM_PC34:
            return CSB_V1_STARTUP_ASSET_ROLE_TITLE_CHAOS_PC34;
        case CSB_V1_STARTUP_STAGE_TITLE_STRIKES_BACK_PC34:
            return CSB_V1_STARTUP_ASSET_ROLE_TITLE_STRIKES_BACK_PC34;
        default:
            return CSB_V1_STARTUP_ASSET_ROLE_NONE_PC34;
        }
    }
    if (plan->surface == CSB_V1_STARTUP_RENDER_ENTRANCE_CREDITS_PC34) {
        return CSB_V1_STARTUP_ASSET_ROLE_ENTRANCE_CREDITS_PC34;
    }
    return CSB_V1_STARTUP_ASSET_ROLE_ENTRANCE_SCREEN_PC34;
}

int csb_v1_boot_startup_render_plan_uses_real_assets_pc34(
    const CSB_V1_BootProfile *profile,
    const CSB_V1_StartupRenderPlan_PC34 *plan)
{
    int i;
    int seen = 0;
    if (!profile || !plan || !profile->startup_assets.real_graphics_available) {
        return 0;
    }
    for (i = 0; i < plan->asset_command_count &&
                i < CSB_V1_STARTUP_ASSET_COMMAND_CAP_PC34; ++i) {
        const CSB_V1_StartupAssetBinding_PC34 *binding;
        CSB_V1_StartupAssetRole_PC34 role;
        if (!plan->asset_commands[i].visible) {
            continue;
        }
        ++seen;
        role = csb_v1_boot_startup_role_for_command_pc34(
            plan, &plan->asset_commands[i]);
        binding = csb_v1_boot_startup_asset_binding_pc34(profile, role);
        if (!binding || !binding->verified ||
            binding->source == CSB_V1_STARTUP_ASSET_SOURCE_NONE_PC34 ||
            binding->path[0] == '\0') {
            return 0;
        }
        if (plan->asset_commands[i].asset_id !=
            (int)binding->graphic_index) {
            return 0;
        }
    }
    return seen > 0;
}

void csb_v1_boot_startup_runtime_asset_gate_receipt_init_pc34(
    CSB_V1_BootStartupRuntimeAssetGateReceipt_PC34 *receipt)
{
    if (receipt) {
        memset(receipt, 0, sizeof(*receipt));
        csb_v1_runtime_startup_session_state_receipt_init_pc34(
            &receipt->session_state);
        csb_v1_startup_real_receipt_init(&receipt->real_asset_receipt);
    }
}

static int csb_v1_boot_startup_asset_roles_owned_pc34(
    const CSB_V1_BootProfile *profile,
    const CSB_V1_StartupAssetRole_PC34 *roles,
    size_t role_count)
{
    size_t i;
    if (!profile || !roles) {
        return 0;
    }
    for (i = 0; i < role_count; ++i) {
        const CSB_V1_StartupAssetBinding_PC34 *binding =
            csb_v1_boot_startup_asset_binding_pc34(profile, roles[i]);
        if (!binding || !binding->verified || !binding->rejects_generic_or_test_asset ||
            binding->path[0] == '\0' ||
            binding->source == CSB_V1_STARTUP_ASSET_SOURCE_NONE_PC34) {
            return 0;
        }
    }
    return 1;
}

static uint32_t csb_v1_boot_startup_asset_binding_hash_pc34(
    const CSB_V1_BootProfile *profile,
    const CSB_V1_StartupAssetRole_PC34 *roles,
    size_t role_count,
    int *out_bound_count)
{
    uint32_t hash = 2166136261u;
    int bound_count = 0;
    size_t i;

    if (out_bound_count) {
        *out_bound_count = 0;
    }
    if (!profile || !roles || role_count == 0) {
        return 0u;
    }
    for (i = 0; i < role_count; ++i) {
        const CSB_V1_StartupAssetBinding_PC34 *binding =
            csb_v1_boot_startup_asset_binding_pc34(profile, roles[i]);
        const unsigned char *p;
        if (!binding || !binding->verified ||
            !binding->rejects_generic_or_test_asset ||
            binding->source == CSB_V1_STARTUP_ASSET_SOURCE_NONE_PC34 ||
            binding->path[0] == '\0') {
            return 0u;
        }
        hash = csb_v1_boot_packaged_capture_hash_step_pc34(
            hash, (uint32_t)roles[i]);
        hash = csb_v1_boot_packaged_capture_hash_step_pc34(
            hash, (uint32_t)binding->source);
        hash = csb_v1_boot_packaged_capture_hash_step_pc34(
            hash, binding->graphic_index);
        for (p = (const unsigned char *)binding->path; *p; ++p) {
            hash = csb_v1_boot_packaged_capture_hash_step_pc34(hash, *p);
        }
        ++bound_count;
    }
    if (out_bound_count) {
        *out_bound_count = bound_count;
    }
    return hash ? hash : 1u;
}

int csb_v1_boot_startup_runtime_asset_gate_from_launch_receipts_pc34(
    const CSB_V1_BootProfile *profile,
    const CSB_V1_BootStartupLaunchReceipts_PC34 *launch_receipts,
    CSB_V1_BootStartupRuntimeAssetGateReceipt_PC34 *out_receipt)
{
    static const CSB_V1_StartupAssetRole_PC34 title_roles[] = {
        CSB_V1_STARTUP_ASSET_ROLE_TITLE_PRESENTS_PC34,
        CSB_V1_STARTUP_ASSET_ROLE_TITLE_CHAOS_PC34,
        CSB_V1_STARTUP_ASSET_ROLE_TITLE_STRIKES_BACK_PC34
    };
    static const CSB_V1_StartupAssetRole_PC34 entrance_roles[] = {
        CSB_V1_STARTUP_ASSET_ROLE_ENTRANCE_LEFT_DOOR_PC34,
        CSB_V1_STARTUP_ASSET_ROLE_ENTRANCE_RIGHT_DOOR_PC34,
        CSB_V1_STARTUP_ASSET_ROLE_ENTRANCE_SCREEN_PC34,
        CSB_V1_STARTUP_ASSET_ROLE_ENTRANCE_CREDITS_PC34
    };
    static const CSB_V1_StartupAssetRole_PC34 hud_roles[] = {
        CSB_V1_STARTUP_ASSET_ROLE_HUD_INVENTORY_PC34,
        CSB_V1_STARTUP_ASSET_ROLE_HUD_RESURRECT_PC34
    };

    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_runtime_asset_gate_receipt_init_pc34(out_receipt);
    if (!profile || !launch_receipts || !profile->assets_verified ||
        !profile->graphics_verified || !profile->dungeon_verified ||
        !profile->startup_assets.real_graphics_available) {
        return 0;
    }
    out_receipt->real_asset_matched =
        csb_v1_startup_real_receipt_from_profile_fields(
            profile->asset_root, profile->graphics_path, profile->dungeon_path,
            profile->graphics_md5, profile->dungeon_md5, 0u, 0u,
            profile->variant_id, profile->graphics_kind, 4,
            profile->assets_verified, profile->graphics_verified,
            profile->dungeon_verified, &out_receipt->real_asset_receipt);
    out_receipt->title_assets_owned = csb_v1_boot_startup_asset_roles_owned_pc34(
        profile, title_roles, sizeof(title_roles) / sizeof(title_roles[0]));
    out_receipt->entrance_assets_owned = csb_v1_boot_startup_asset_roles_owned_pc34(
        profile, entrance_roles, sizeof(entrance_roles) / sizeof(entrance_roles[0]));
    out_receipt->hud_assets_owned = csb_v1_boot_startup_asset_roles_owned_pc34(
        profile, hud_roles, sizeof(hud_roles) / sizeof(hud_roles[0]));
    out_receipt->asset_ownership_valid =
        out_receipt->title_assets_owned && out_receipt->entrance_assets_owned &&
                out_receipt->hud_assets_owned ? 1 : 0;
    out_receipt->session_state = launch_receipts->session_state;
    out_receipt->session_state_valid =
        (!out_receipt->session_state.entrance_resume_available ||
         out_receipt->session_state.entrance_resume_path[0] != '\0') &&
                (!out_receipt->session_state.import_available ||
                 out_receipt->session_state.import_champion_count > 0) &&
                out_receipt->session_state.import_selected_action_index >= 0
            ? 1 : 0;
    out_receipt->rejects_fallback_sources =
        profile->startup_assets.reject_generic_or_test_assets ? 1 : 0;
    out_receipt->real_asset_receipt_hash =
        out_receipt->real_asset_receipt.receipt_hash;
    out_receipt->source_evidence =
        "ReDMCSB TITLE.C F0437 lines 94-95; ENTRANCE.C F0438 lines 116-152; "
        "CSBWin Viewport.cpp startup HUD/menu ownership";
    out_receipt->valid = out_receipt->real_asset_matched &&
                         out_receipt->real_asset_receipt.matched &&
                         out_receipt->asset_ownership_valid &&
                         out_receipt->session_state_valid &&
                         out_receipt->rejects_fallback_sources ? 1 : 0;
    return out_receipt->valid;
}

static void csb_v1_boot_startup_route_from_presentation_pc34(
    const CSB_V1_StartupPresentationReceipt_PC34 *presentation,
    const CSB_V1_StartupHostFacts_PC34 *facts,
    CSB_V1_BootStartupPresentationRouteReceipt_PC34 *out_receipt);
static void csb_v1_boot_startup_hud_menu_state_init_pc34(
    CSB_V1_BootStartupHudMenuStateReceipt_PC34 *state);
static int csb_v1_boot_startup_closed_door_menu_render_plan_from_view_receipt_pc34(
    const CSB_V1_BootStartupRenderViewReceipt_PC34 *receipt,
    CSB_V1_StartupRenderPlan_PC34 *out_plan);
int csb_v1_boot_startup_presentation_state_receipt_from_runtime_state_pc34(
    CSB_V1_StartupPresentationReceipt_PC34 *out_receipt,
    int title_active,
    int title_frame,
    int title_source_step,
    int entrance_active,
    int entrance_source_step,
    int entrance_dismissed,
    int credits_active,
    int credits_remaining_ticks,
    int opening_active,
    int opening_delay_ticks,
    int opening_step,
    int pending_command,
    int entrance_frame,
    int utility_overlay_active,
    int utility_selected_action_index,
    int utility_imported_champion_count,
    int utility_preview_active,
    const char *utility_prompt,
    int resume_available,
    const char *resume_path,
    const CSB_V1_BootProfile *boot_profile);

/* ── DM1-assumption rejection strings ────────────────────────────────────
 *
 * Each csb_v1_boot_assume_no_dm1_runtime() failure has a stable reason
 * string.  The probe and any future diagnostics depend on these exact
 * phrases, so do not rename them without updating
 * probes/firestaff_csb_v1_no_dm1_runtime_assumption_gate_probe.c.
 *
 *   "csb_boot/assume_no_dm1_runtime: game_id is not 'csb'"
 *       Rejects profiles routed from DM1/DM2 launchers.
 *   "csb_boot/assume_no_dm1_runtime: variant_id outside CSB range"
 *       Catches raw enum values that escape the CSB_V1_VARIANT_* enum.
 *   "csb_boot/assume_no_dm1_runtime: party default matches DM1 HoC (11,29)"
 *       Catches (11,29) DM1 Hall of Champions defaults leaking into CSB.
 *   "csb_boot/assume_no_dm1_runtime: tick_ms is not CSB nominal (55)"
 *       Catches non-CSB tick quantum (DM1 is also 55; this makes CSB origin explicit).
 *   "csb_boot/assume_no_dm1_runtime: entrance_map_index != 255"
 *       ReDMCSB ENTRANCE.C F0806 selects C255_MAP_INDEX_ENTRANCE for CSB.
 *   "csb_boot/assume_no_dm1_runtime: start_map_index != 0"
 *       ReDMCSB LOADSAVE.C F0435 line 1940-1944 sets map 0 for new games. */
static const char *g_csb_assume_last_reason = "csb_boot/assume_no_dm1_runtime: ok";

/* ReDMCSB DEFS.H:2394: the PC3.4/I34E media layout stores symbol M564 at
 * GRAPHICS.DAT item 694. The symbol number is not a file index. */
#define CSB_V1_GRAPHICS_OBJECT_NAMES_INDEX 694u
#define CSB_V1_GRAPHICS_ACTION_NAMES_INDEX 699u
#define CSB_V1_GRAPHICS_OBJECT_NAMES_MAX_BYTES 65535u
#define CSB_V1_GRAPHICS_LZW_MAX_CODE 4096
#define CSB_V1_GRAPHICS_LZW_CLEAR_CODE 256
#define CSB_V1_GRAPHICS_LZW_END_CODE 257
#define CSB_V1_GRAPHICS_LZW_FIRST_CODE 258

typedef struct {
    const uint8_t *bytes;
    size_t size;
    size_t byte_pos;
    uint8_t chunk[12];
    int chunk_bit_idx;
    int chunk_bit_count;
    int needs_refill;
} CSB_V1_GraphicsBitReader;

static uint16_t csb_v1_graphics_read_be16(const uint8_t *bytes)
{
    return (uint16_t)(((uint16_t)bytes[0] << 8) | (uint16_t)bytes[1]);
}

static uint16_t csb_v1_graphics_read_le16(const uint8_t *bytes)
{
    return (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8));
}

static int csb_v1_graphics_read_bits(CSB_V1_GraphicsBitReader *br,
                                     int bit_count,
                                     uint16_t *out_code)
{
    static const uint8_t lsb_masks[9] = {
        0x00u, 0x01u, 0x03u, 0x07u, 0x0fu, 0x1fu, 0x3fu, 0x7fu, 0xffu
    };
    uint32_t value = 0u;
    int bit_index;
    int required;
    const uint8_t *p;
    if (!br || !out_code || bit_count <= 0 || bit_count > 12) {
        return -1;
    }
    /* ReDMCSB LZW.C F0495 reads codeBitCount bytes into a chunk and
     * extracts up to eight variable-width codes from that chunk. Width
     * changes force a refill instead of continuing through a flat stream. */
    if (br->needs_refill || br->chunk_bit_idx >= br->chunk_bit_count) {
        int chunk_bytes = bit_count;
        if (br->byte_pos + (size_t)chunk_bytes > br->size) {
            chunk_bytes = (int)(br->size - br->byte_pos);
        }
        if (chunk_bytes <= 0) {
            return -1;
        }
        memset(br->chunk, 0, sizeof(br->chunk));
        memcpy(br->chunk, br->bytes + br->byte_pos, (size_t)chunk_bytes);
        br->byte_pos += (size_t)chunk_bytes;
        br->chunk_bit_idx = 0;
        br->chunk_bit_count = (chunk_bytes << 3) - (bit_count - 1);
        br->needs_refill = 0;
    }
    bit_index = br->chunk_bit_idx;
    required = bit_count;
    p = br->chunk + (bit_index >> 3);
    bit_index &= 7;

    value = (uint32_t)(*p++ >> bit_index);
    required -= (8 - bit_index);
    bit_index = 8 - bit_index;
    if (required >= 8) {
        value |= (uint32_t)(*p++) << bit_index;
        bit_index += 8;
        required -= 8;
    }
    if (required > 0) {
        value |= (uint32_t)(*p & lsb_masks[required]) << bit_index;
    }
    br->chunk_bit_idx += bit_count;
    *out_code = (uint16_t)value;
    return 0;
}

static void csb_v1_graphics_lzw_reset(uint16_t *prefix,
                                      uint8_t *append,
                                      int *next_code,
                                      int *code_bits)
{
    int i;
    for (i = 0; i < 256; i++) {
        prefix[i] = 0xffffu;
        append[i] = (uint8_t)i;
    }
    *next_code = CSB_V1_GRAPHICS_LZW_FIRST_CODE;
    *code_bits = 9;
}

static int csb_v1_graphics_lzw_emit(uint16_t code,
                                    const uint16_t *prefix,
                                    const uint8_t *append,
                                    uint8_t *stack,
                                    uint8_t *out,
                                    size_t out_capacity,
                                    size_t *out_pos,
                                    uint8_t *out_first)
{
    int stack_len = 0;
    uint16_t cursor = code;

    while (cursor >= 256u) {
        if (cursor >= CSB_V1_GRAPHICS_LZW_MAX_CODE ||
            prefix[cursor] == 0xffffu ||
            stack_len >= CSB_V1_GRAPHICS_LZW_MAX_CODE) {
            return -1;
        }
        stack[stack_len++] = append[cursor];
        cursor = prefix[cursor];
    }
    if (cursor >= 256u) {
        return -1;
    }
    if (out_first) {
        *out_first = (uint8_t)cursor;
    }
    if (*out_pos >= out_capacity) {
        return -1;
    }
    out[(*out_pos)++] = (uint8_t)cursor;
    while (stack_len > 0) {
        if (*out_pos >= out_capacity) {
            return -1;
        }
        out[(*out_pos)++] = stack[--stack_len];
    }
    return 0;
}

static int csb_v1_graphics_lzw_decode(const uint8_t *input,
                                      size_t input_size,
                                      uint8_t *out,
                                      size_t out_capacity,
                                      size_t *out_size)
{
    uint16_t prefix[CSB_V1_GRAPHICS_LZW_MAX_CODE];
    uint8_t append[CSB_V1_GRAPHICS_LZW_MAX_CODE];
    uint8_t stack[CSB_V1_GRAPHICS_LZW_MAX_CODE];
    CSB_V1_GraphicsBitReader br;
    int next_code;
    int code_bits;
    int old_code = -1;
    uint8_t old_first = 0u;
    size_t out_pos = 0u;

    if (!input || !out || !out_size || input_size == 0u) {
        return -1;
    }
    br.bytes = input;
    br.size = input_size;
    br.byte_pos = 0u;
    br.chunk_bit_idx = 0;
    br.chunk_bit_count = 0;
    br.needs_refill = 1;
    csb_v1_graphics_lzw_reset(prefix, append, &next_code, &code_bits);

    for (;;) {
        uint16_t code;
        uint8_t first = 0u;
        if (csb_v1_graphics_read_bits(&br, code_bits, &code) != 0) {
            return -1;
        }
        if (code == CSB_V1_GRAPHICS_LZW_CLEAR_CODE) {
            csb_v1_graphics_lzw_reset(prefix, append, &next_code, &code_bits);
            old_code = -1;
            continue;
        }
        if (code == CSB_V1_GRAPHICS_LZW_END_CODE) {
            *out_size = out_pos;
            return 0;
        }
        if (code < (uint16_t)next_code) {
            if (csb_v1_graphics_lzw_emit(code, prefix, append, stack,
                                         out, out_capacity, &out_pos,
                                         &first) != 0) {
                return -1;
            }
        } else if (code == (uint16_t)next_code && old_code >= 0) {
            first = old_first;
            if (csb_v1_graphics_lzw_emit((uint16_t)old_code, prefix, append,
                                         stack, out, out_capacity, &out_pos,
                                         NULL) != 0 ||
                out_pos >= out_capacity) {
                return -1;
            }
            out[out_pos++] = first;
        } else {
            return -1;
        }

        if (old_code >= 0 && next_code < CSB_V1_GRAPHICS_LZW_MAX_CODE) {
            prefix[next_code] = (uint16_t)old_code;
            append[next_code] = first;
            next_code++;
            if (next_code > ((1 << code_bits) - 1) && code_bits < 12) {
                code_bits++;
                br.needs_refill = 1;
            }
        }
        old_code = (int)code;
        old_first = first;
    }
}

int csb_v1_graphics_decode_raw_entry_pc34(const uint8_t *file_bytes,
                                          size_t file_size,
                                          unsigned int entry_index,
                                          uint8_t *out,
                                          size_t out_capacity,
                                          size_t *out_size)
{
    uint16_t signature;
    uint16_t count;
    size_t compressed_table;
    size_t decompressed_table;
    size_t dimensions_table;
    size_t payload_offset;
    size_t entry_offset;
    size_t i;
    uint16_t compressed_size;
    uint16_t decompressed_size;
    size_t decoded_size = 0u;
    int little_endian;

    if (!file_bytes || !out || !out_size || file_size < 4u) {
        return -1;
    }
    *out_size = 0u;
    /* MEMORY.C F0479 accepts the 0x8001 new-file marker.  PC3.4 data is
     * little-endian on disk (01 80, count C9 02); imported big-endian media
     * also exists, so preserve both byte orders at this raw-member boundary. */
    little_endian = file_bytes[0] == 0x01u && file_bytes[1] == 0x80u;
    signature = little_endian ? csb_v1_graphics_read_le16(file_bytes)
                              : csb_v1_graphics_read_be16(file_bytes);
    count = little_endian ? csb_v1_graphics_read_le16(file_bytes + 2u)
                          : csb_v1_graphics_read_be16(file_bytes + 2u);
    if ((signature & 0x8000u) == 0u ||
        count <= entry_index) {
        return -1;
    }
    compressed_table = 4u;
    decompressed_table = compressed_table + (size_t)count * 2u;
    dimensions_table = decompressed_table + (size_t)count * 2u;
    payload_offset = dimensions_table + (size_t)count * 4u;
    if (payload_offset > file_size) {
        return -1;
    }

    entry_offset = payload_offset;
    for (i = 0u; i < entry_index; i++) {
        entry_offset += (size_t)(little_endian
            ? csb_v1_graphics_read_le16(file_bytes + compressed_table + i * 2u)
            : csb_v1_graphics_read_be16(file_bytes + compressed_table + i * 2u));
        if (entry_offset > file_size) {
            return -1;
        }
    }
    compressed_size = little_endian
        ? csb_v1_graphics_read_le16(file_bytes + compressed_table + entry_index * 2u)
        : csb_v1_graphics_read_be16(file_bytes + compressed_table + entry_index * 2u);
    decompressed_size = little_endian
        ? csb_v1_graphics_read_le16(file_bytes + decompressed_table + entry_index * 2u)
        : csb_v1_graphics_read_be16(file_bytes + decompressed_table + entry_index * 2u);
    if (compressed_size == 0u || decompressed_size == 0u ||
        decompressed_size > out_capacity ||
        entry_offset + (size_t)compressed_size > file_size) {
        return -1;
    }

    /* ReDMCSB MEMORY.C F0490/F0474 loads an equal-size member directly and
     * invokes F0497 LZW only when compressed and decompressed counts differ.
     * The verified PC3.4 M564/item-556 name stream is an equal-size raw
     * record, while the test fixture also exercises the compressed route. */
    if (compressed_size == decompressed_size) {
        memcpy(out, file_bytes + entry_offset, (size_t)decompressed_size);
        decoded_size = (size_t)decompressed_size;
    } else if (csb_v1_graphics_lzw_decode(file_bytes + entry_offset,
                                           (size_t)compressed_size,
                                           out,
                                           (size_t)decompressed_size,
                                           &decoded_size) != 0 ||
               decoded_size != (size_t)decompressed_size) {
        return -1;
    }
    *out_size = decoded_size;
    return 0;
}

/* MEMORY.C G2004/F0608 selects these three rows with G2000 before
 * F0031, F0620 and F0757 load their graphics. The media owner must be the
 * selected game disk, never a neighbouring archive or a PC34 table. */
static int csb_v1_boot_amiga_localized_graphic(
    const CSB_V1_BootProfile *profile, unsigned int row,
    uint8_t *decoded, size_t capacity, size_t *decoded_size)
{
    static const unsigned int indices[3][3] = {
        {694u, 735u, 745u}, {699u, 736u, 746u}, {700u, 737u, 747u}
    };
    const uint8_t *graphics;
    uint8_t *owned = NULL;
    size_t size;
    int result;
    if (!profile || row >= 3u || profile->amiga_language_index >= 3u ||
        (profile->variant_id != CSB_V1_VARIANT_AMIGA31_MULTI &&
         profile->variant_id != CSB_V1_VARIANT_AMIGA35_MULTI)) return 0;
    graphics = profile->media_graphics_bytes;
    size = profile->media_graphics_size;
    if (!graphics || !size) {
        if (!asset_read_path_alloc(profile->graphics_path, &owned, &size) ||
            !owned || !size) { free(owned); return 0; }
        graphics = owned;
    }
    result = csb_v1_graphics_decode_raw_entry_pc34(
        graphics, size, indices[row][profile->amiga_language_index],
        decoded, capacity, decoded_size) == 0;
    free(owned);
    return result;
}

static int csb_v1_boot_load_amiga_language_texts(CSB_V1_BootProfile *profile)
{
    uint8_t decoded[4096];
    size_t size = 0u;
    return csb_v1_boot_amiga_localized_graphic(profile, 2u, decoded,
               sizeof(decoded), &size) &&
           csb_v1_runtime_load_language_texts_c700(&profile->runtime,
                                                   decoded, size);
}

/* M653 is the raw 1024x6 interface font. Bind the selected disk's item
 * before runtime text operations, including when GRAPHICS.DAT is loose. */
/* TEXT.C loads M653 without expansion. F31E item 695 is a raw
 * 768-byte bitmap in the selected GRAPHICS.DAT. */
static int csb_v1_boot_bind_fmtowns_en_message_font(CSB_V1_BootProfile *profile)
{
    uint8_t font[768];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    if (!profile || !profile->fmtowns_graphics_bytes ||
        !csb_v1_fmtowns_graphics_copy_raw_item(profile->fmtowns_graphics_bytes,
            profile->fmtowns_graphics_size, 695u, font, sizeof(font), &receipt))
        return 0;
    return csb_v1_runtime_bind_amiga_message_font(&profile->runtime, font, sizeof(font));
}

static int csb_v1_boot_bind_amiga_message_font(CSB_V1_BootProfile *profile)
{
    const uint8_t *graphics;
    uint8_t *owned = NULL;
    size_t size;
    CSB_V1_AmigaGraphicsItem font;
    int ok = 0;
    if (!profile) return 0;
    graphics = profile->media_graphics_bytes;
    size = profile->media_graphics_size;
    if (!graphics || !size) {
        if (!asset_read_path_alloc(profile->graphics_path, &owned, &size) ||
            !owned || !size) {
            free(owned);
            return 0;
        }
        graphics = owned;
    }
    if (csb_v1_amiga_graphics_item(graphics, size, 695u, &font) &&
        font.compressedByteCount == 768u &&
        font.decompressedByteCount == 768u &&
        (size_t)font.dataOffset <= size &&
        768u <= size - (size_t)font.dataOffset)
        ok = csb_v1_runtime_bind_amiga_message_font(
            &profile->runtime, graphics + font.dataOffset, 768u);
    free(owned);
    return ok;
}

static int csb_v1_boot_load_object_names_m564(CSB_V1_BootProfile *profile)
{
    uint8_t *file_bytes = NULL;
    uint8_t *decoded = NULL;
    size_t file_bytes_count = 0u;
    size_t decoded_size = 0u;
    int ok = 0;

    if (!profile || profile->graphics_path[0] == '\0') {
        return 0;
    }
    if (profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI ||
        profile->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI) {
        uint8_t names[4096];
        size_t size = 0u;
        return csb_v1_boot_amiga_localized_graphic(profile, 0u, names,
                   sizeof(names), &size) &&
               csb_v1_runtime_load_object_names_m564(&profile->runtime, names, size);
    }
    if (profile->variant_id == CSB_V1_VARIANT_FMTOWNS_EN ||
        profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA) {
        if (!profile->fmtowns_graphics_bytes ||
            profile->fmtowns_graphics_size == 0u) return 0;
        decoded = (uint8_t *)malloc(CSB_V1_GRAPHICS_OBJECT_NAMES_MAX_BYTES);
        if (!decoded) return 0;
        if (csb_v1_graphics_decode_raw_entry_pc34(
                profile->fmtowns_graphics_bytes,
                profile->fmtowns_graphics_size,
                CSB_V1_GRAPHICS_OBJECT_NAMES_INDEX, decoded,
                CSB_V1_GRAPHICS_OBJECT_NAMES_MAX_BYTES, &decoded_size) == 0) {
            ok = profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA
                ? csb_v1_runtime_load_object_names_m564_f31j(
                    &profile->runtime, decoded, decoded_size)
                : csb_v1_runtime_load_object_names_m564(
                    &profile->runtime, decoded, decoded_size);
        }
        free(decoded);
        return ok;
    }
    if (profile->variant_id == CSB_V1_VARIANT_ST20_EN ||
        profile->variant_id == CSB_V1_VARIANT_ST21_EN) {
        CSB_AtariStLoader loader;
        int read_size;
        csb_atari_st_graphics_loader_init(&loader);
        if (!csb_atari_st_graphics_loader_open(&loader,
                                                profile->graphics_path) ||
            loader.item_count <= 556u ||
            loader.items[556u].decompressed_size == 0u) {
            csb_atari_st_graphics_loader_close(&loader);
            return 0;
        }
        decoded_size = loader.items[556u].decompressed_size;
        decoded = (uint8_t *)malloc(decoded_size);
        read_size = decoded ? csb_atari_st_graphics_loader_read_item(
            &loader, 556u, decoded, decoded_size) : -1;
        if (read_size == (int)decoded_size) {
            ok = csb_v1_runtime_load_object_names_m564(
                &profile->runtime, decoded, decoded_size);
        }
        free(decoded);
        csb_atari_st_graphics_loader_close(&loader);
        return ok;
    }
    if (!asset_read_path_alloc(profile->graphics_path, &file_bytes,
                               &file_bytes_count) ||
        !file_bytes || file_bytes_count == 0u) {
        free(file_bytes);
        return 0;
    }
    decoded = (uint8_t *)malloc(CSB_V1_GRAPHICS_OBJECT_NAMES_MAX_BYTES);
    if (!decoded) {
        free(decoded);
        free(file_bytes);
        return 0;
    }
    if (csb_v1_graphics_decode_raw_entry_pc34(
            file_bytes,
            file_bytes_count,
            CSB_V1_GRAPHICS_OBJECT_NAMES_INDEX,
            decoded,
            CSB_V1_GRAPHICS_OBJECT_NAMES_MAX_BYTES,
            &decoded_size) == 0) {
        /* ReDMCSB OBJECT.C F0031 loads M564_GRAPHIC_OBJECT_NAMES from
         * GRAPHICS.DAT and decodes C199 high-bit-terminated object names
         * before object UI asks F0033 for icon-indexed names. */
        ok = csb_v1_runtime_load_object_names_m564(&profile->runtime,
                                                   decoded,
                                                   decoded_size);
    }
    free(decoded);
    free(file_bytes);
    return ok == 1 ? 1 : 0;
}

/* English A31/A35 compile G0490 into C03_GAME rather than GRAPHICS.DAT.
 * Resolve APPB through the already-admitted GRAPHICS.DAT disk context so a
 * neighbouring host file or another edition can never supply presentation
 * text.  Nested ZIP::ADF locators remain read-only in-memory views. */
static int csb_v1_boot_amiga_program_locator(const CSB_V1_BootProfile *profile,
                                             const char *program_name,
                                             char *out, size_t out_size)
{
    const char *last_separator = NULL;
    const char *cursor;
    size_t prefix_size;

    if (!profile || !program_name || !program_name[0] || !out || out_size == 0u)
        return 0;
    for (cursor = profile->graphics_path; (cursor = strstr(cursor, "::")) != NULL;
         cursor += 2) last_separator = cursor;
    if (last_separator) {
        prefix_size = (size_t)(last_separator - profile->graphics_path) + 2u;
        if (prefix_size + strlen(program_name) + 1u > out_size) return 0;
        memcpy(out, profile->graphics_path, prefix_size);
        strcpy(out + prefix_size, program_name);
        return 1;
    }
    {
        char parent[ASSET_PATH_MAX];
        return FSP_ParentDir(parent, sizeof(parent), profile->graphics_path) &&
            FSP_FindUniqueFileIgnoreCase(parent, program_name, out, out_size) == 1;
    }
}

/* Bind only the selected C03_GAME executable, never a neighboring language
 * program. A33M shares the A31M graphics family but has its own KAOS hash. */
static int csb_v1_boot_load_amiga_spell_table(CSB_V1_BootProfile *profile)
{
    CSB_AmigaSpellEdition edition;
    const char *name, *md5;
    char path[1024], actual[33];
    uint8_t *bytes = NULL;
    size_t size = 0u;
    int ok;
    if (!profile) return 0;
    profile->amiga_a33_program_verified = 0;
    if (!profile->graphics_verified) return 0;
    switch (profile->variant_id) {
    case CSB_V1_VARIANT_AMIGA31_EN:
        name = "APPB.FTL"; md5 = "af50ff33c61c22e20784d74266d81d1e";
        edition = CSB_AMIGA_SPELL_A31E; break;
    case CSB_V1_VARIANT_AMIGA31_MULTI:
        name = "KAOS.FTL"; md5 = NULL; edition = CSB_AMIGA_SPELL_A31M; break;
    case CSB_V1_VARIANT_AMIGA35_EN:
        name = "APPB.FTL"; md5 = "11d8d059cd8f241d6f68ec09c5c8b66d";
        edition = CSB_AMIGA_SPELL_A35E; break;
    case CSB_V1_VARIANT_AMIGA35_MULTI:
        name = "KAOS.FTL"; md5 = "229d3253968d6e616f8b5171efdf04a5";
        edition = CSB_AMIGA_SPELL_A35M; break;
    default: return 0;
    }
    if (!csb_v1_boot_amiga_program_locator(profile, name, path, sizeof(path)) ||
        !asset_file_md5_hex(path, actual)) return 0;
    if (profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI) {
        if (strcmp(actual, "dbb79832c9cc3db82886ba8d3f72748a") == 0)
            md5 = "dbb79832c9cc3db82886ba8d3f72748a";
        else if (strcmp(actual, "dc2f97e177843046a969ebc2d7b74778") == 0) {
            md5 = "dc2f97e177843046a969ebc2d7b74778";
            edition = CSB_AMIGA_SPELL_A33M;
        }
    }
    if (!md5 || strcmp(actual, md5) != 0 ||
        !asset_read_path_alloc(path, &bytes, &size)) return 0;
    ok = csb_v1_amiga_spell_table_and_cost_from_program(
        bytes, size, edition, &profile->atari_magic_spell_table,
        &profile->amiga_magic_rune_cost_table);
    if (ok) profile->amiga_a33_program_verified = edition == CSB_AMIGA_SPELL_A33M;
    free(bytes);
    return ok;
}

static int csb_v1_boot_load_amiga_english_action_names(CSB_V1_BootProfile *profile)
{
    const char *expected_md5;
    char path[1024];
    char actual_md5[33];
    uint8_t *program = NULL;
    size_t program_size = 0u;
    size_t start;
    unsigned int matches = 0u;
    size_t match_start = 0u;
    size_t match_size = 0u;
    int ok = 0;

    if (profile->variant_id == CSB_V1_VARIANT_AMIGA31_EN)
        expected_md5 = "af50ff33c61c22e20784d74266d81d1e";
    else if (profile->variant_id == CSB_V1_VARIANT_AMIGA35_EN)
        expected_md5 = "11d8d059cd8f241d6f68ec09c5c8b66d";
    else
        return 0;
    if (!csb_v1_boot_amiga_program_locator(profile, "APPB.FTL", path,
                                             sizeof(path)) ||
        !asset_file_md5_hex(path, actual_md5) ||
        strcmp(actual_md5, expected_md5) != 0 ||
        !asset_read_path_alloc(path, &program, &program_size))
        return 0;

    /* MENU.C declares G0490[44][13] but only the NUL-terminated source rows
     * are significant.  Require the sole complete BLOCK..FUSE table and its
     * two X sentinels; incidental executable strings therefore fail closed. */
    for (start = 0u; start + 2u < program_size; ++start) {
        size_t row_start[44];
        size_t pos = start;
        unsigned int row;
        if (program[start] != 'N' || program[start + 1u] != 0u) continue;
        for (row = 0u; row < 44u; ++row) {
            row_start[row] = pos;
            while (pos < program_size && program[pos] != 0u &&
                   pos - start < 300u) ++pos;
            if (pos >= program_size || pos - start >= 300u) break;
            ++pos;
        }
        if (row != 44u ||
            strcmp((const char *)program + row_start[1], "BLOCK") != 0 ||
            strcmp((const char *)program + row_start[2], "CHOP") != 0 ||
            strcmp((const char *)program + row_start[3], "X") != 0 ||
            strcmp((const char *)program + row_start[26], "X") != 0 ||
            strcmp((const char *)program + row_start[43], "FUSE") != 0)
            continue;
        ++matches;
        match_start = start;
        match_size = pos - start;
    }
    if (matches == 1u)
        ok = csb_v1_runtime_load_action_names_c699(
            &profile->runtime, program + match_start, match_size);
    free(program);
    return ok;
}

static int csb_v1_boot_load_action_names_c699(CSB_V1_BootProfile *profile)
{
    uint8_t *file_bytes = NULL;
    uint8_t *decoded = NULL;
    size_t file_bytes_count = 0u;
    size_t decoded_size = 0u;
    int ok = 0;

    if (!profile || !profile->graphics_verified || !profile->graphics_path[0]) {
        return 0;
    }
    if (profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI ||
        profile->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI) {
        uint8_t names[1024];
        size_t size = 0u;
        return csb_v1_boot_amiga_localized_graphic(profile, 1u, names,
                   sizeof(names), &size) &&
               csb_v1_runtime_load_action_names_c699(&profile->runtime, names, size);
    }
    if (profile->variant_id == CSB_V1_VARIANT_AMIGA31_EN ||
        profile->variant_id == CSB_V1_VARIANT_AMIGA35_EN)
        return csb_v1_boot_load_amiga_english_action_names(profile);
    if (profile->variant_id == CSB_V1_VARIANT_FMTOWNS_EN ||
        profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA) {
        const size_t expected_offset =
            profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA
                ? 0x2a0ecu : 0x29f50u;
        size_t cursor = expected_offset;
        unsigned int row;
        if (!profile->fmtowns_executable_bytes ||
            expected_offset >= profile->fmtowns_executable_size) return 0;
        /* FMTOWNS.H aliases G0490 to CHTWE/CHTWJ's DYNA_BUTTONS. These
         * edition-hash-locked offsets are shared with the catalog reader;
         * validate all 44 bounded rows and both X sentinels before the live
         * runtime may consume the original English or Shift-JIS bytes. */
        for (row = 0u; row < 44u; ++row) {
            size_t row_start = cursor;
            while (cursor < profile->fmtowns_executable_size &&
                   profile->fmtowns_executable_bytes[cursor] != 0u &&
                   cursor - expected_offset < 360u) ++cursor;
            if (cursor >= profile->fmtowns_executable_size ||
                cursor == row_start || cursor - expected_offset >= 360u)
                return 0;
            if ((row == 0u &&
                 (cursor - row_start != 1u ||
                  profile->fmtowns_executable_bytes[row_start] != 'N')) ||
                ((row == 3u || row == 26u) &&
                 (cursor - row_start != 1u ||
                  profile->fmtowns_executable_bytes[row_start] != 'X')))
                return 0;
            ++cursor;
        }
        return csb_v1_runtime_load_action_names_c699(
            &profile->runtime,
            profile->fmtowns_executable_bytes + expected_offset,
            cursor - expected_offset);
    }
    if (profile->variant_id == CSB_V1_VARIANT_ST20_EN ||
        profile->variant_id == CSB_V1_VARIANT_ST21_EN) {
        CSB_AtariStLoader loader;
        size_t start;
        unsigned int matches = 0u;
        size_t match_start = 0u;
        size_t match_size = 0u;
        int read_size;
        csb_atari_st_graphics_loader_init(&loader);
        if (!csb_atari_st_graphics_loader_open(&loader,
                                                profile->graphics_path) ||
            loader.item_count <= 560u ||
            loader.items[560u].decompressed_size == 0u) {
            csb_atari_st_graphics_loader_close(&loader);
            return 0;
        }
        decoded_size = loader.items[560u].decompressed_size;
        decoded = (uint8_t *)malloc(decoded_size);
        read_size = decoded ? csb_atari_st_graphics_loader_read_item(
            &loader, 560u, decoded, decoded_size) : -1;
        if (read_size != (int)decoded_size) goto atari_done;
        /* STARTUP2.C F0750 expands C560 over G0485..G0505. Admit only the
         * sole complete G0490 subtable; do not borrow the PC/F31 record 699
         * or a compiled DM1 string array. */
        for (start = 0u; start + 2u < decoded_size; ++start) {
            size_t row_start[44];
            size_t cursor = start;
            unsigned int row;
            if (decoded[start] != 'N' || decoded[start + 1u] != 0u) continue;
            for (row = 0u; row < 44u; ++row) {
                row_start[row] = cursor;
                while (cursor < decoded_size && decoded[cursor] != 0u &&
                       cursor - start < 300u) ++cursor;
                if (cursor >= decoded_size || cursor - start >= 300u) break;
                ++cursor;
            }
            if (row != 44u ||
                strcmp((const char *)decoded + row_start[1], "BLOCK") != 0 ||
                strcmp((const char *)decoded + row_start[2], "CHOP") != 0 ||
                strcmp((const char *)decoded + row_start[3], "X") != 0 ||
                strcmp((const char *)decoded + row_start[43], "FUSE") != 0)
                continue;
            ++matches;
            match_start = start;
            match_size = cursor - start;
        }
        if (matches == 1u) {
            ok = csb_v1_runtime_load_action_names_c699(
                &profile->runtime, decoded + match_start, match_size);
        }
atari_done:
        free(decoded);
        csb_atari_st_graphics_loader_close(&loader);
        return ok;
    }
    if (!asset_read_path_alloc(profile->graphics_path, &file_bytes,
                               &file_bytes_count) ||
        !file_bytes || file_bytes_count == 0u) {
        free(file_bytes);
        return 0;
    }
    decoded = (uint8_t *)malloc(CSB_V1_GRAPHICS_OBJECT_NAMES_MAX_BYTES);
    if (!decoded) {
        free(decoded);
        free(file_bytes);
        return 0;
    }
    if (csb_v1_graphics_decode_raw_entry_pc34(
            file_bytes, file_bytes_count, CSB_V1_GRAPHICS_ACTION_NAMES_INDEX,
            decoded, CSB_V1_GRAPHICS_OBJECT_NAMES_MAX_BYTES, &decoded_size) == 0) {
        ok = csb_v1_runtime_load_action_names_c699(&profile->runtime,
                                                    decoded, decoded_size);
    }
    free(decoded);
    free(file_bytes);
    return ok;
}

const char *csb_v1_boot_last_assumption_reason(void)
{
    return g_csb_assume_last_reason;
}

static void csb_v1_boot_assume_fail(const char *reason)
{
    g_csb_assume_last_reason = reason ? reason : "csb_boot/assume_no_dm1_runtime: (null)";
}

int csb_v1_boot_assume_no_dm1_runtime(const CSB_V1_BootProfile *profile)
{
    if (!profile) {
        csb_v1_boot_assume_fail(
            "csb_boot/assume_no_dm1_runtime: NULL profile");
        return -1;
    }
    /* game_id must be the CSB literal.  ReDMCSB ENTRANCE.C F0806 selects
     * C28_ENTRANCE_CSB and the loader branches on game_id; a DM1 or DM2
     * profile routed here would otherwise inherit the CSB runtime
     * structure but keep DM1 start defaults. */
    if (strcmp(profile->game_id, CSB_V1_BOOT_GAME_ID) != 0) {
        csb_v1_boot_assume_fail(
            "csb_boot/assume_no_dm1_runtime: game_id is not 'csb'");
        return -1;
    }
    /* variant_id must stay inside the CSB enum.  A raw integer from a
     * DM1 or DM2 catalog that happens to land in this range would
     * otherwise resolve to a CSB variant silently.  We use a strict
     * inclusive check: variant_id >= 0 && variant_id < CSB_V1_VARIANT_COUNT. */
    if (profile->variant_id < 0 ||
        (unsigned)profile->variant_id >= (unsigned)CSB_V1_VARIANT_COUNT) {
        csb_v1_boot_assume_fail(
            "csb_boot/assume_no_dm1_runtime: variant_id outside CSB range");
        return -1;
    }
    /* DM1 Hall of Champions default is (11,29) facing North.  CSB's
     * Hall of Champions is (5,5) facing North.  These are disjoint
     * source-locked defaults — a profile carrying (11,29) almost
     * certainly came from a DM1 launcher side-effect.
     * Source: ReDMCSB ENTRANCE.C (DM1) line ~430 vs (CSB) line ~430
     * Source: csb_v1_runtime_pc34_compat.h CSB_V1_START_PARTY_{X,Y} */
    if (profile->default_party_x == 11U &&
        profile->default_party_y == 29U) {
        csb_v1_boot_assume_fail(
            "csb_boot/assume_no_dm1_runtime: party default matches DM1 HoC (11,29)");
        return -1;
    }
    /* CSB V1 tick is 55ms nominal (shared with DM1, but the assertion
     * makes CSB origin explicit; the runtime must use CSB_V1_TICK_MS_NOMINAL
     * exactly, not a DM2 or Nexus tick quantum). */
    if (profile->tick_ms != CSB_V1_TICK_MS_NOMINAL) {
        csb_v1_boot_assume_fail(
            "csb_boot/assume_no_dm1_runtime: tick_ms is not CSB nominal (55)");
        return -1;
    }
    /* entrance_map_index is 255 (C255_MAP_INDEX_ENTRANCE) for CSB.
     * Rejecting any other value catches DM1 maps 0..14 or future variants
     * that escape the source-locked entrance selection. */
    if (profile->entrance_map_index != 255U) {
        csb_v1_boot_assume_fail(
            "csb_boot/assume_no_dm1_runtime: entrance_map_index != 255");
        return -1;
    }
    /* start_map_index is 0 for new games.  Anything else implies DM1-style
     * dungeon-of-doom selection or a corrupted scan. */
    if (profile->start_map_index != 0U) {
        csb_v1_boot_assume_fail(
            "csb_boot/assume_no_dm1_runtime: start_map_index != 0");
        return -1;
    }
    csb_v1_boot_assume_fail("csb_boot/assume_no_dm1_runtime: ok");
    return 0;
}

static void csb_v1_boot_copy(char *dst, size_t dst_size, const char *src)
{
    if (!dst || dst_size == 0U) return;
    if (!src) src = "";
    snprintf(dst, dst_size, "%s", src);
}

static CSB_V1_AssetGfxArchiveType csb_v1_boot_graphics_kind(const char *path)
{
    const char *name;
    if (!path) return CSB_V1_ASSET_GFX_ARCHIVE_NONE;
    name = strrchr(path, '/');
#if defined(_WIN32)
    {
        const char *slash = strrchr(path, '\\');
        if (slash && (!name || slash > name)) name = slash;
    }
#endif
    name = name ? name + 1 : path;
    if (strcmp(name, "CSB.DAT") == 0 || strcmp(name, "csb.dat") == 0) {
        return CSB_V1_ASSET_GFX_ARCHIVE_CSB;
    }
    if (strcmp(name, "CSBGRAPH.DAT") == 0 || strcmp(name, "csbgraph.dat") == 0) {
        return CSB_V1_ASSET_GFX_ARCHIVE_CSBGRAF;
    }
    return CSB_V1_ASSET_GFX_ARCHIVE_GRAPHICS;
}

void csb_v1_boot_profile_init(CSB_V1_BootProfile *profile)
{
    if (!profile) return;
    memset(profile, 0, sizeof(*profile));
    csb_v1_boot_copy(profile->game_id, sizeof(profile->game_id), CSB_V1_BOOT_GAME_ID);
    profile->state = CSB_V1_BOOT_STATE_PROFILE_READY;
    profile->variant_id = CSB_V1_VARIANT_UNKNOWN;
    csb_v1_boot_copy(profile->version_id, sizeof(profile->version_id), "unknown");
    csb_v1_boot_copy(profile->variant_label, sizeof(profile->variant_label), "Unknown");
    profile->tick_ms = CSB_V1_TICK_MS_NOMINAL;
    profile->entrance_map_index = 255U;
    profile->start_map_index = 0U;
    profile->default_party_x = CSB_V1_START_PARTY_X;
    profile->default_party_y = CSB_V1_START_PARTY_Y;
    profile->default_party_dir = CSB_V1_START_PARTY_DIR;
    profile->amiga_language_index = 0u;
    profile->imported_party_ready = 0;
    profile->cmp_import_attempted = 0;
    profile->cmp_import_succeeded = 0;
    profile->cmp_imported_slot = -1;
    profile->cmp_imported_champion_count = 0;
    profile->engine_version_displayed = 0;
    profile->csbgraphics_scan_attempted = 0;
    profile->csbgraphics_scan_result =
        CSB_V1_CSBGRAPHICS_DAT_REAL_ERR_NOT_FOUND;
    profile->csbgraphics_inventory_ready = 0;
    profile->csbgraphics_inventory_result =
        CSB_V1_CSBGRAPHICS_INVENTORY_ERR_ARGUMENT;
    profile->csbgraphics_plan_result =
        CSB_V1_CSBGRAPHICS_RUNTIME_PLAN_ERR_NO_CACHE;
    profile->csbgraphics_palette_admission_attempted = 0;
    profile->csbgraphics_palette_admission_result =
        CSB_V1_CSBGRAPHICS_DAT_REAL_ERR_NOT_FOUND;
    profile->csbgraphics_skin_def_loaded = 0;
    profile->csbgraphics_skin_def_word_count = 0u;
    memset(profile->csbgraphics_skin_def_words, 0,
           sizeof(profile->csbgraphics_skin_def_words));
    csb_v1_csbgraphics_dat_real_cache_init(&profile->csbgraphics_cache);
    memset(&profile->csbgraphics_inventory, 0,
           sizeof(profile->csbgraphics_inventory));
    csb_v1_csbgraphics_runtime_plan_init(&profile->csbgraphics_runtime_plan);
    csb_v1_boot_startup_assets_resolve_pc34(profile);
    csb_v1_character_init_default(&profile->imported_party);
    csb_v1_runtime_init(&profile->runtime, NULL);
    csb_v1_engine_version_display_set_csb(0);
}

static void csb_v1_boot_reset_csbgraphics(CSB_V1_BootProfile *profile)
{
    if (!profile) {
        return;
    }
    csb_v1_csbgraphics_dat_real_cache_free(&profile->csbgraphics_cache);
    csb_v1_csbgraphics_dat_real_cache_init(&profile->csbgraphics_cache);
    csb_v1_csbgraphics_runtime_plan_init(&profile->csbgraphics_runtime_plan);
    profile->csbgraphics_scan_attempted = 0;
    profile->csbgraphics_scan_result =
        CSB_V1_CSBGRAPHICS_DAT_REAL_ERR_NOT_FOUND;
    profile->csbgraphics_inventory_ready = 0;
    profile->csbgraphics_inventory_result =
        CSB_V1_CSBGRAPHICS_INVENTORY_ERR_ARGUMENT;
    profile->csbgraphics_plan_result =
        CSB_V1_CSBGRAPHICS_RUNTIME_PLAN_ERR_NO_CACHE;
    profile->csbgraphics_palette_admission_attempted = 0;
    profile->csbgraphics_palette_admission_result =
        CSB_V1_CSBGRAPHICS_DAT_REAL_ERR_NOT_FOUND;
    memset(&profile->csbgraphics_palette_receipt, 0,
           sizeof(profile->csbgraphics_palette_receipt));
    profile->csbgraphics_skin_def_loaded = 0;
    profile->csbgraphics_skin_def_word_count = 0u;
    memset(profile->csbgraphics_skin_def_words, 0,
           sizeof(profile->csbgraphics_skin_def_words));
    memset(&profile->csbgraphics_inventory, 0,
           sizeof(profile->csbgraphics_inventory));
}

static int csb_v1_boot_csbgraphics_index_matches(
    const CSB_V1_CSBGraphicsIndex *left,
    const CSB_V1_CSBGraphicsIndex *right)
{
    return left && right &&
        left->byte_order == right->byte_order &&
        left->count == right->count &&
        left->total_compressed == right->total_compressed &&
        left->total_decompressed == right->total_decompressed &&
        left->payload_offset == right->payload_offset &&
        left->payload_bytes_avail == right->payload_bytes_avail &&
        left->max_compressed == right->max_compressed &&
        left->max_decompressed == right->max_decompressed;
}

/* Publish only a second classification of the manifest-admitted cache. The
 * receipt stays closed until the cached byte view and parsed index agree. */
static int csb_v1_boot_publish_csbgraphics_inventory(
    CSB_V1_BootProfile *profile)
{
    CSB_V1_CSBGraphicsIndex verified_index;
    CSB_V1_CSBGraphicsInventory inventory;
    int rc;

    if (!profile || profile->csbgraphics_scan_result !=
                         CSB_V1_CSBGRAPHICS_DAT_REAL_OK ||
        !profile->csbgraphics_cache.loaded ||
        !profile->csbgraphics_cache.file_buffer ||
        profile->csbgraphics_cache.file_size == 0u ||
        !profile->csbgraphics_cache.resolved_path[0] ||
        !profile->csbgraphics_cache.matched_md5[0]) {
        if (profile) {
            profile->csbgraphics_inventory_ready = 0;
            profile->csbgraphics_inventory_result =
                CSB_V1_CSBGRAPHICS_INVENTORY_ERR_ARGUMENT;
            memset(&profile->csbgraphics_inventory, 0,
                   sizeof(profile->csbgraphics_inventory));
        }
        return CSB_V1_CSBGRAPHICS_INVENTORY_ERR_ARGUMENT;
    }

    memset(&verified_index, 0, sizeof(verified_index));
    memset(&inventory, 0, sizeof(inventory));
    rc = csb_v1_csbgraphics_dat_inventory_from_bytes(
        profile->csbgraphics_cache.file_buffer,
        profile->csbgraphics_cache.file_size,
        &verified_index, &inventory);
    if (rc != CSB_V1_CSBGRAPHICS_INVENTORY_OK ||
        !csb_v1_boot_csbgraphics_index_matches(
            &profile->csbgraphics_cache.index, &verified_index)) {
        profile->csbgraphics_inventory_ready = 0;
        profile->csbgraphics_inventory_result =
            (rc == CSB_V1_CSBGRAPHICS_INVENTORY_OK)
                ? CSB_V1_CSBGRAPHICS_INVENTORY_ERR_CLASSIFY
                : rc;
        memset(&profile->csbgraphics_inventory, 0,
               sizeof(profile->csbgraphics_inventory));
        return profile->csbgraphics_inventory_result;
    }

    profile->csbgraphics_inventory = inventory;
    profile->csbgraphics_inventory_ready = 1;
    profile->csbgraphics_inventory_result =
        CSB_V1_CSBGRAPHICS_INVENTORY_OK;
    return CSB_V1_CSBGRAPHICS_INVENTORY_OK;
}

static int csb_v1_boot_scan_required_paths(const char *root,
                                           char *graphics_path,
                                           size_t graphics_path_size,
                                           int *graphics_match,
                                           char *dungeon_path,
                                           size_t dungeon_path_size,
                                           int *dungeon_match)
{
    enum {
        HASH_CAPACITY = sizeof(g_csb_boot_graphics_hashes) /
                            sizeof(g_csb_boot_graphics_hashes[0]) +
                        sizeof(g_csb_boot_dungeon_hashes) /
                            sizeof(g_csb_boot_dungeon_hashes[0]) - 1
    };
    const char *hashes[HASH_CAPACITY];
    char paths[HASH_CAPACITY][ASSET_PATH_MAX];
    int matched[HASH_CAPACITY];
    int graphics_hash_count = 0;
    int hash_count = 0;
    int i;
    int scan_depth;
    if (!root || !graphics_path || !graphics_match ||
        !dungeon_path || !dungeon_match) {
        return 0;
    }

    graphics_path[0] = '\0';
    dungeon_path[0] = '\0';
    *graphics_match = -1;
    *dungeon_match = -1;
    /* An explicitly selected ST/STX/MSA image is itself the scan root.
     * The native disk reader accepts depth zero; asking it to recurse as a
     * directory silently drops the image before the virtual-member receipt
     * can be returned. */
    scan_depth = FSP_FileExists(root) && !FSP_DirExists(root) ? 0 : 4;

    /* Match M12's explicit-disk admission exactly.  The list walker is for
     * directory roots; an STX selected on the command line has no children
     * for that walker to recurse into, while asset_find_by_md5() dispatches
     * directly to the native ST/STX/MSA member reader. */
    if (scan_depth == 0) {
        int graphics_index;
        int dungeon_index;
        for (graphics_index = 0;
             g_csb_boot_graphics_hashes[graphics_index] != NULL;
             ++graphics_index) {
            if (asset_find_by_md5(root,
                                  g_csb_boot_graphics_hashes[graphics_index],
                                  graphics_path, (int)graphics_path_size, 0)) {
                *graphics_match = graphics_index;
                break;
            }
        }
        for (dungeon_index = 0;
             g_csb_boot_dungeon_hashes[dungeon_index] != NULL;
             ++dungeon_index) {
            if (asset_find_by_md5(root,
                                  g_csb_boot_dungeon_hashes[dungeon_index],
                                  dungeon_path, (int)dungeon_path_size, 0)) {
                *dungeon_match = dungeon_index;
                break;
            }
        }
        if (*graphics_match >= 0 && *dungeon_match >= 0) {
            const CSB_V1_VariantInfo *variant = csb_v1_runtime_get_variant_info(
                g_csb_boot_graphics_variants[*graphics_match]);
            if (variant && strcmp(variant->md5_dungeon,
                                  g_csb_boot_dungeon_hashes[*dungeon_match]) == 0)
                return 1;
        }
        graphics_path[0] = '\0';
        dungeon_path[0] = '\0';
        *graphics_match = -1;
        *dungeon_match = -1;
    }

    /* A selected FM Towns runtime cache has its chosen CDATA or CJDATA pair
     * at its root, but preserves both original language directories as
     * sidecars.  ReDMCSB COMPILE.H EXEID60/61 keeps F31E and F31J separate;
     * scan that selected root pair first so a recursive walk cannot replace
     * CJDATA with the sibling CDATA package merely because it sorts first. */
    {
        char direct_graphics[ASSET_PATH_MAX];
        char direct_dungeon[ASSET_PATH_MAX];
        int direct_graphics_match = -1;
        int direct_dungeon_match = -1;
        const CSB_V1_VariantInfo *direct_variant;

        if (snprintf(direct_graphics, sizeof(direct_graphics),
                     "%s/GRAPHICS.DAT", root) > 0 &&
            snprintf(direct_dungeon, sizeof(direct_dungeon),
                     "%s/DUNGEON.DAT", root) > 0) {
            for (i = 0; g_csb_boot_graphics_hashes[i] != NULL; ++i) {
                if (asset_file_matches_md5(direct_graphics,
                                           g_csb_boot_graphics_hashes[i])) {
                    direct_graphics_match = i;
                    break;
                }
            }
            for (i = 0; g_csb_boot_dungeon_hashes[i] != NULL; ++i) {
                if (asset_file_matches_md5(direct_dungeon,
                                           g_csb_boot_dungeon_hashes[i])) {
                    direct_dungeon_match = i;
                    break;
                }
            }
        }
        direct_variant = direct_graphics_match >= 0
            ? csb_v1_runtime_get_variant_info(
                  g_csb_boot_graphics_variants[direct_graphics_match])
            : NULL;
        if (direct_variant && direct_dungeon_match >= 0 &&
            strcmp(direct_variant->md5_dungeon,
                   g_csb_boot_dungeon_hashes[direct_dungeon_match]) == 0) {
            csb_v1_boot_copy(graphics_path, graphics_path_size,
                              direct_graphics);
            csb_v1_boot_copy(dungeon_path, dungeon_path_size,
                              direct_dungeon);
            *graphics_match = direct_graphics_match;
            *dungeon_match = direct_dungeon_match;
            return 1;
        }
    }

    /* A normal CSB install is a loose GRAPHICS.DAT/DUNGEON.DAT pair.  Verify
     * that pair by content before considering any container.  In particular,
     * do not ask archive tools to enumerate unrelated, potentially enormous
     * media under a shared .firestaff/data root.  The complete container scan
     * below remains the archive-only media path. */
    while (g_csb_boot_graphics_hashes[graphics_hash_count] != NULL &&
           hash_count < (int)(sizeof(hashes) / sizeof(hashes[0])) - 1) {
        hashes[hash_count++] = g_csb_boot_graphics_hashes[graphics_hash_count++];
    }
    for (i = 0; g_csb_boot_dungeon_hashes[i] != NULL &&
                hash_count < (int)(sizeof(hashes) / sizeof(hashes[0])) - 1; ++i) {
        hashes[hash_count++] = g_csb_boot_dungeon_hashes[i];
    }
    hashes[hash_count] = NULL;
    /* Search loose files first, then containers in one traversal. Select
     * the first complete edition, never an independently matched pair.
     * See ReDMCSB COMPILE.H EXEID60/61 and LOADSAVE.C F0435. */
    for (int pass = 0; pass < 2; ++pass) {
        memset(paths, 0, sizeof(paths));
        memset(matched, 0, sizeof(matched));
        if (pass == 0) {
            (void)asset_find_all_files_by_md5_list(root, hashes, paths,
                                                   matched, hash_count, scan_depth);
        } else {
            (void)asset_find_all_by_md5_list(root, hashes, paths,
                                             matched, hash_count, scan_depth);
        }
        for (i = 0; i < graphics_hash_count; ++i) {
            const CSB_V1_VariantInfo *variant;
            int j;
            if (!matched[i]) continue;
            variant = csb_v1_runtime_get_variant_info(g_csb_boot_graphics_variants[i]);
            for (j = graphics_hash_count; variant && j < hash_count; ++j) {
                if (matched[j] && strcmp(hashes[j], variant->md5_dungeon) == 0) {
                    csb_v1_boot_copy(graphics_path, graphics_path_size, paths[i]);
                    csb_v1_boot_copy(dungeon_path, dungeon_path_size, paths[j]);
                    *graphics_match = i;
                    *dungeon_match = j - graphics_hash_count;
                    return 1;
                }
            }
        }
    }
    graphics_path[0] = 0;
    dungeon_path[0] = 0;
    return 0;
}

static int csb_v1_boot_scan_required_paths_fast(const char *root,
                                                char *graphics_path,
                                                size_t graphics_path_size,
                                                int *graphics_match,
                                                char *dungeon_path,
                                                size_t dungeon_path_size,
                                                int *dungeon_match)
{
    size_t i;
    char candidate[ASSET_PATH_MAX];
    if (!root || !root[0]) {
        return 0;
    }
    for (i = 0U; g_csb_boot_fast_scan_subdirs[i] != NULL; ++i) {
        if (snprintf(candidate, sizeof(candidate), "%s/%s", root,
                     g_csb_boot_fast_scan_subdirs[i]) >=
            (int)sizeof(candidate)) {
            continue;
        }
        if (csb_v1_boot_scan_required_paths(candidate,
                                            graphics_path,
                                            graphics_path_size,
                                            graphics_match,
                                            dungeon_path,
                                            dungeon_path_size,
                                            dungeon_match)) {
            return 1;
        }
    }
    return 0;
}

int csb_v1_boot_scan_csbgraphics(CSB_V1_BootProfile *profile,
                                 const char *cache_dir)
{
    const char *root;

    if (!profile) {
        return CSB_V1_CSBGRAPHICS_DAT_REAL_ERR_ARGUMENT;
    }
    root = profile->asset_root[0] ? profile->asset_root : NULL;
    csb_v1_boot_reset_csbgraphics(profile);
    profile->csbgraphics_scan_attempted = 1;
    profile->csbgraphics_scan_result =
        csb_v1_csbgraphics_dat_real_scan_and_load(
            root, cache_dir, 4, &profile->csbgraphics_cache);
    if (profile->csbgraphics_scan_result !=
        CSB_V1_CSBGRAPHICS_DAT_REAL_OK) {
        return profile->csbgraphics_scan_result;
    }
    profile->csbgraphics_inventory_result =
        csb_v1_boot_publish_csbgraphics_inventory(profile);
    if (profile->csbgraphics_inventory_result !=
        CSB_V1_CSBGRAPHICS_INVENTORY_OK) {
        return profile->csbgraphics_inventory_result;
    }
    profile->csbgraphics_plan_result =
        csb_v1_csbgraphics_runtime_plan_build_from_cache(
            &profile->csbgraphics_cache,
            &profile->csbgraphics_runtime_plan);
    {
        size_t skin_def_word_count = 0u;
        int skin_rc =
            csb_v1_csbgraphics_runtime_plan_decode_custom_background_skin_def(
                &profile->csbgraphics_cache,
                profile->csbgraphics_skin_def_words,
                CSB_V1_CSBGRAPHICS_RUNTIME_SKIN_DEF_MAX_WORDS,
                &skin_def_word_count);
        if (skin_rc == CSB_V1_CSBGRAPHICS_RUNTIME_PLAN_OK) {
            int add_rc;
            profile->csbgraphics_skin_def_loaded = 1;
            profile->csbgraphics_skin_def_word_count = skin_def_word_count;
            add_rc =
                csb_v1_csbgraphics_runtime_plan_add_custom_background_skin_def(
                    &profile->csbgraphics_cache,
                    profile->csbgraphics_skin_def_words,
                    profile->csbgraphics_skin_def_word_count,
                    &profile->csbgraphics_runtime_plan);
            if (add_rc == CSB_V1_CSBGRAPHICS_RUNTIME_PLAN_OK) {
                profile->csbgraphics_plan_result =
                    CSB_V1_CSBGRAPHICS_RUNTIME_PLAN_OK;
            }
        }
    }
    return profile->csbgraphics_plan_result;
}

int csb_v1_boot_admit_csbgraphics_palette_candidate(
    CSB_V1_BootProfile *profile,
    const CSB_V1_CSBGraphicsDatPaletteAdmissionSpec *spec)
{
    CSB_V1_CSBGraphicsDatPaletteCandidateReport report;
    size_t i;
    int rc;

    if (!profile || !spec) {
        return CSB_V1_CSBGRAPHICS_DAT_REAL_ERR_ARGUMENT;
    }
    profile->csbgraphics_palette_admission_attempted = 1;
    profile->csbgraphics_palette_admission_result =
        CSB_V1_CSBGRAPHICS_DAT_REAL_ERR_NOT_FOUND;
    memset(&profile->csbgraphics_palette_receipt, 0,
           sizeof(profile->csbgraphics_palette_receipt));
    memset(&report, 0, sizeof(report));
    rc = csb_v1_csbgraphics_dat_real_scan_palette_candidates(
        &profile->csbgraphics_cache, &report);
    if (rc != CSB_V1_CSBGRAPHICS_DAT_REAL_OK) {
        profile->csbgraphics_palette_admission_result = rc;
        return rc;
    }
    for (i = 0u; i < report.candidate_count; ++i) {
        rc = csb_v1_csbgraphics_dat_real_admit_palette_candidate(
            &profile->csbgraphics_cache, &report.candidates[i], spec,
            &profile->csbgraphics_palette_receipt);
        if (rc == CSB_V1_CSBGRAPHICS_DAT_REAL_OK) {
            profile->csbgraphics_palette_admission_result = rc;
            csb_v1_csbgraphics_dat_real_palette_candidate_report_free(&report);
            csb_v1_boot_startup_assets_resolve_pc34(profile);
            return rc;
        }
    }
    csb_v1_csbgraphics_dat_real_palette_candidate_report_free(&report);
    csb_v1_boot_startup_assets_resolve_pc34(profile);
    return profile->csbgraphics_palette_admission_result;
}

int csb_v1_boot_startup_csbgraphics_palette_readiness_pc34(
    const CSB_V1_BootProfile *profile,
    CSB_V1_BootStartupCSBGraphicsPaletteReadiness_PC34 *out_receipt)
{
    const CSB_V1_StartupAssetSelection_PC34 *assets;
    int palette_ready;

    if (out_receipt) {
        memset(out_receipt, 0, sizeof(*out_receipt));
    }
    if (!profile || !out_receipt) {
        return 0;
    }
    assets = &profile->startup_assets;
    palette_ready = csb_v1_boot_csbgraphics_palette_receipt_ready(profile);
    out_receipt->cache_identity_ready = profile->csbgraphics_cache.loaded &&
        profile->csbgraphics_cache.resolved_path[0] &&
        profile->csbgraphics_cache.matched_md5[0];
    out_receipt->palette_receipt_ready = palette_ready;
    out_receipt->m11_no_draw_without_palette = palette_ready ? 0 : 1;
    if (palette_ready) {
        const CSB_V1_CSBGraphicsDatPaletteSourceReceipt *palette =
            &profile->csbgraphics_palette_receipt;
        out_receipt->palette_entry_index = palette->entry_span.entry_index;
        out_receipt->palette_decoded_fnv1a = palette->decoded_fnv1a;
        snprintf(out_receipt->source_path, sizeof(out_receipt->source_path),
                 "%s", palette->source_path);
        snprintf(out_receipt->source_md5, sizeof(out_receipt->source_md5),
                 "%s", palette->source_md5);
    }
    out_receipt->title_palette_ready = palette_ready &&
        assets->bindings[CSB_V1_STARTUP_ASSET_ROLE_TITLE_PRESENTS_PC34].source ==
            CSB_V1_STARTUP_ASSET_SOURCE_CSBGRAPHICS_DAT_PC34 &&
        assets->bindings[CSB_V1_STARTUP_ASSET_ROLE_TITLE_CHAOS_PC34].source ==
            CSB_V1_STARTUP_ASSET_SOURCE_CSBGRAPHICS_DAT_PC34 &&
        assets->bindings[CSB_V1_STARTUP_ASSET_ROLE_TITLE_STRIKES_BACK_PC34].source ==
            CSB_V1_STARTUP_ASSET_SOURCE_CSBGRAPHICS_DAT_PC34;
    out_receipt->door_palette_ready = palette_ready &&
        assets->bindings[CSB_V1_STARTUP_ASSET_ROLE_ENTRANCE_LEFT_DOOR_PC34].source ==
            CSB_V1_STARTUP_ASSET_SOURCE_CSBGRAPHICS_DAT_PC34 &&
        assets->bindings[CSB_V1_STARTUP_ASSET_ROLE_ENTRANCE_RIGHT_DOOR_PC34].source ==
            CSB_V1_STARTUP_ASSET_SOURCE_CSBGRAPHICS_DAT_PC34;
    out_receipt->hud_palette_ready = palette_ready &&
        assets->bindings[CSB_V1_STARTUP_ASSET_ROLE_HUD_INVENTORY_PC34].verified &&
        assets->bindings[CSB_V1_STARTUP_ASSET_ROLE_HUD_RESURRECT_PC34].verified &&
        assets->bindings[CSB_V1_STARTUP_ASSET_ROLE_HUD_INVENTORY_PC34].source ==
            CSB_V1_STARTUP_ASSET_SOURCE_CSBGRAPHICS_DAT_PC34 &&
        assets->bindings[CSB_V1_STARTUP_ASSET_ROLE_HUD_RESURRECT_PC34].source ==
            CSB_V1_STARTUP_ASSET_SOURCE_CSBGRAPHICS_DAT_PC34;
    return palette_ready;
}

const CSB_V1_CSBGraphicsRuntimePlan *
csb_v1_boot_csbgraphics_runtime_plan(const CSB_V1_BootProfile *profile)
{
    return profile ? &profile->csbgraphics_runtime_plan : NULL;
}

const CSB_V1_CSBGraphicsDatRealCache *
csb_v1_boot_csbgraphics_cache(const CSB_V1_BootProfile *profile)
{
    return profile ? &profile->csbgraphics_cache : NULL;
}

int csb_v1_boot_csbgraphics_inventory_receipt_ready(
    const CSB_V1_BootProfile *profile)
{
    return profile && profile->csbgraphics_inventory_ready &&
        profile->csbgraphics_inventory_result ==
            CSB_V1_CSBGRAPHICS_INVENTORY_OK &&
        profile->csbgraphics_scan_result ==
            CSB_V1_CSBGRAPHICS_DAT_REAL_OK &&
        profile->csbgraphics_cache.loaded &&
        profile->csbgraphics_cache.file_buffer &&
        profile->csbgraphics_cache.file_size > 0u &&
        profile->csbgraphics_cache.resolved_path[0] &&
        profile->csbgraphics_cache.matched_md5[0];
}

const CSB_V1_CSBGraphicsInventory *
csb_v1_boot_csbgraphics_inventory(const CSB_V1_BootProfile *profile)
{
    return csb_v1_boot_csbgraphics_inventory_receipt_ready(profile)
        ? &profile->csbgraphics_inventory : NULL;
}

const uint16_t *
csb_v1_boot_csbgraphics_skin_def_words(const CSB_V1_BootProfile *profile,
                                       size_t *out_word_count)
{
    if (out_word_count) {
        *out_word_count = 0u;
    }
    if (!profile || !profile->csbgraphics_skin_def_loaded ||
        profile->csbgraphics_skin_def_word_count == 0u) {
        return NULL;
    }
    if (out_word_count) {
        *out_word_count = profile->csbgraphics_skin_def_word_count;
    }
    return profile->csbgraphics_skin_def_words;
}

void csb_v1_boot_viewport_origin_pc34(
    const CSB_V1_BootProfile *profile, int *x, int *y)
{
    const int towns = profile &&
        (profile->variant_id == CSB_V1_VARIANT_FMTOWNS_EN ||
         profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA);
    /* ReDMCSB COORD.C F0635 resolves C696 C007 against C003's
     * 224x136 extent. A31/A33/A35 and F31E use (0,33), F31J (0,31).
     * DRAWVIEW.C F0097 blits G0296 to C007. */
    /* Atari BASE.C:975-986 copies 224 pixels to screen + 5280
     * bytes (0,33). F31 has its own source layout. */
    const int atari = profile &&
        (profile->variant_id == CSB_V1_VARIANT_ST20_EN ||
         profile->variant_id == CSB_V1_VARIANT_ST21_EN);
    const int amiga = profile &&
        (profile->variant_id == CSB_V1_VARIANT_AMIGA31_EN ||
         profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI ||
         profile->variant_id == CSB_V1_VARIANT_AMIGA35_EN ||
         profile->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI);
    if (x) *x = (towns || atari || amiga) ? 0 : 48;
    if (y) *y = towns && profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA ? 31 : 33;
}

int csb_v1_boot_fmtowns_inventory_slot_at_screen_point_pc34(
    const CSB_V1_BootProfile *profile, int chest_open,
    int x, int y, int *out_slot)
{
    int slot, vx = 0, vy = 33;
    if (out_slot) *out_slot = -1;
    if (!profile ||
        (profile->variant_id != CSB_V1_VARIANT_FMTOWNS_EN &&
         profile->variant_id != CSB_V1_VARIANT_FMTOWNS_JA) ||
        !profile->graphics_verified ||
        !profile->fmtowns_inventory_rectangles_valid) return 0;
    csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
    for (slot = 0; slot < (chest_open ? 38 : 30); ++slot) {
        int left = vx + profile->fmtowns_inventory_rectangle_x[slot];
        int top = vy + profile->fmtowns_inventory_rectangle_y[slot];
        int width = profile->fmtowns_inventory_rectangle_width[slot];
        int height = profile->fmtowns_inventory_rectangle_height[slot];
        if (width <= 0 || height <= 0) return 0;
        if (x >= left && x < left + width && y >= top && y < top + height) {
            if (out_slot) *out_slot = slot;
            return 1;
        }
    }
    return 0;
}

/* F0107 MEDIA720 uses C696 anchors and G0198/G0199 for FM Towns
 * wall ornaments. Supply the same source geometry to standalone viewport
 * consumers as M11 uses. Explicit bindings retain precedence. */
static int csb_v1_boot_fmtowns_wall_ornament_geometry(
    void *user_data, int coordinate_set, int view_wall_index,
    int width, int height, int max_height,
    int *source_x, int *source_y, int *scale_x32, int *scale_y32,
    int *x, int *y)
{
    const CSB_V1_BootProfile *profile = (const CSB_V1_BootProfile *)user_data;
    return profile && csb_v1_fmtowns_media720_wall_ornament_geometry(
        profile->fmtowns_layout696_bytes, profile->fmtowns_layout696_size,
        coordinate_set, view_wall_index, width, height, max_height,
        source_x, source_y, scale_x32, scale_y32, x, y);
}

static int csb_v1_boot_fmtowns_wall_ornament_palette(
    void *user_data, int view_wall_index, unsigned char palette[16])
{
    return user_data && csb_v1_viewport_amiga_wall_ornament_palette_map_pc34(
        view_wall_index, palette);
}

int csb_v1_boot_render_viewport_frame_pc34(
    void *boot_profile,
    unsigned char *framebuffer,
    int framebuffer_width,
    int framebuffer_height,
    const CSB_V1_ViewportRuntimeDrawerBinding *drawer_binding,
    CSB_V1_ViewportRuntimeDrawCounts *out_counts)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)boot_profile;
    CSB_V1_ViewportConfig cfg;
    uint8_t dungeon_grid[32 * 32];
    uint8_t dungeon_aspect_grid[32 * 32];
    uint8_t dungeon_stairs_up_grid[32 * 32];
    uint8_t dungeon_pit_invisible_grid[32 * 32];
    uint8_t custom_background_cell_skins[32 * 32];
    int viewport_x, viewport_y;

    if (out_counts) {
        csb_v1_viewport_runtime_draw_counts_reset(out_counts);
    }
    if (!profile || !framebuffer || framebuffer_width < 320 ||
        framebuffer_height < 200 || !profile->runtime.dungeon_handle) {
        return 0;
    }

    /* Consume only receipts that the live F0219 runtime produced.  This is
     * intentionally before F0128 config construction so the frame sees a
     * coherent, source-admitted C14 set rather than host-injected markers. */
    (void)csb_v1_boot_sync_post_teleport_projectile_runtime_pc34(profile);

    csb_v1_viewport_init(&cfg);
    /* F0128 and all sprite callbacks address the same local aperture.
     * Apply the selected source's screen offset exactly once. */
    csb_v1_boot_viewport_origin_pc34(profile, &viewport_x, &viewport_y);
    cfg.viewport_pixels = framebuffer +
        (size_t)viewport_y * (size_t)framebuffer_width + (size_t)viewport_x;
    cfg.viewport_stride = framebuffer_width;
    if (!csb_v1_viewport_bind_live_dungeon_grid(
            &cfg, profile->runtime.dungeon_handle,
            profile->runtime.current_level, dungeon_grid)) {
        return 0;
    }
    if (!csb_v1_viewport_build_dungeon_aspect_grids_pc34(
            profile->runtime.dungeon_handle,
            profile->runtime.current_level, profile->runtime.party_dir,
            dungeon_aspect_grid, dungeon_stairs_up_grid,
            dungeon_pit_invisible_grid)) {
        return 0;
    }
    cfg.dungeon_aspect_grid = dungeon_aspect_grid;
    cfg.dungeon_stairs_up_grid = dungeon_stairs_up_grid;
    cfg.dungeon_pit_invisible_grid = dungeon_pit_invisible_grid;
    (void)csb_v1_viewport_resolve_closed_d3_door_graphic_pc34(
        profile->runtime.dungeon_handle, profile->runtime.current_level,
        profile->runtime.party_dir, profile->runtime.party_x,
        profile->runtime.party_y, -2, &cfg.dungeon_d3_closed_door_graphic[0]);
    (void)csb_v1_viewport_resolve_closed_d3_door_graphic_pc34(
        profile->runtime.dungeon_handle, profile->runtime.current_level,
        profile->runtime.party_dir, profile->runtime.party_x,
        profile->runtime.party_y, 2, &cfg.dungeon_d3_closed_door_graphic[1]);
    /* F0094/F0095 load the current MAP.C FloorSet/WallSet before F0128.
     * A fixed zero here makes every later level borrow Prison's surfaces. */
    if (profile->runtime.current_level < 0 ||
        profile->runtime.current_level >=
            profile->runtime.dungeon_handle->level_count) {
        return 0;
    }
    cfg.wall_set_index = profile->runtime.dungeon_handle->map_wall_set[
        profile->runtime.current_level];
    cfg.dungeon_map_index = profile->runtime.current_level;
    /* ReDMCSB DUNVIEW.C F0108/F0128 reads the active MAP.C floor-ornament
     * selector table and dungeon seed. Bind the same authenticated level
     * metadata as the live wall set before drawing the aperture. */
    cfg.floor_ornament_random_count =
        profile->runtime.dungeon_handle->map_random_floor_ornament_count[
            profile->runtime.current_level];
    cfg.floor_ornament_index_table =
        profile->runtime.dungeon_handle->map_floor_ornament_indices[
            profile->runtime.current_level];
    cfg.floor_ornament_index_table_count =
        profile->runtime.dungeon_handle->map_floor_ornament_count[
            profile->runtime.current_level];
    cfg.ornament_random_seed =
        profile->runtime.dungeon_handle->ornament_random_seed;
    cfg.runtime_profile = &profile->runtime;
    /* F0172 owns a different C01 ordinal for each visible wall face.  The
     * view-wall-aware callback admits the real C02 inscription as M615 in
     * the ordinary F0107 transaction; front M648 remains M11's later
     * readable-text consumer of the same source receipt. */
    cfg.wall_aspect_callback =
        csb_v1_wall_aspect_inscription_ordinal_callback;
    cfg.wall_aspect_user_data = &profile->runtime;
    /* ReDMCSB DUNVIEW.C F0127:8185-8216 gates the D0C temporary-frame
     * composition on G0407.Event73Count_ThievesEye. CSBWin's authenticated
     * character tail owns that same persisted counter. */
    cfg.event73_count_thieves_eye =
        (int)profile->runtime.csbwin_character_tail_see_thru_walls;
    cfg.field_animation_tick = profile->runtime.tick_count;
    cfg.field_random_state = profile->runtime.csbwin_random_seed_valid
        ? &profile->runtime.csbwin_random_seed : NULL;
    cfg.runtime_projectiles = &profile->runtime.projectiles;
    cfg.runtime_explosions = &profile->runtime.explosions;
    cfg.post_teleport_projectile_handoffs =
        profile->post_teleport_projectile_handoffs;
    cfg.post_teleport_projectile_handoff_count =
        profile->post_teleport_projectile_handoff_count;
    if (drawer_binding) {
        csb_v1_viewport_apply_runtime_drawer_binding(&cfg, drawer_binding);
    }
    if ((profile->runtime.variant_id == CSB_V1_VARIANT_FMTOWNS_EN ||
         profile->runtime.variant_id == CSB_V1_VARIANT_FMTOWNS_JA) &&
        profile->fmtowns_layout696_bytes && profile->fmtowns_layout696_size) {
        if (!cfg.wall_ornament_geometry_callback) {
            cfg.wall_ornament_geometry_callback =
                csb_v1_boot_fmtowns_wall_ornament_geometry;
            cfg.wall_ornament_geometry_user_data = profile;
        }
        if (!cfg.wall_ornament_palette_callback) {
            cfg.wall_ornament_palette_callback =
                csb_v1_boot_fmtowns_wall_ornament_palette;
            cfg.wall_ornament_palette_user_data = profile;
        }
    }
    if (csb_v1_boot_csbgraphics_viewport_material_current_pc34(profile)) {
        cfg.csbgraphics_plan = csb_v1_boot_csbgraphics_runtime_plan(profile);
        cfg.csbgraphics_cache = csb_v1_boot_csbgraphics_cache(profile);
        cfg.custom_background_skin_def_words =
            csb_v1_boot_csbgraphics_skin_def_words(
                profile,
                &cfg.custom_background_skin_def_word_count);
    }

    if (csb_v1_runtime_custom_background_skin_grid(
            &profile->runtime,
            custom_background_cell_skins,
            (int)sizeof(custom_background_cell_skins),
            &cfg.custom_background_cell_skin_width,
            &cfg.custom_background_cell_skin_height,
            &cfg.custom_background_loaded_level,
            &cfg.custom_background_default_skin)) {
        cfg.custom_background_cell_skins = custom_background_cell_skins;
    }

    /* Source-lock: ReDMCSB DUNVIEW.C F0128 is the CSB viewport draw
     * boundary; CSBWin Viewport.cpp keeps the same party pose contract.
     * The boot profile owns the runtime pose and CSBGRAPHICS state. */
    csb_v1_viewport_render_frame(&cfg,
                                 profile->runtime.party_dir,
                                 profile->runtime.party_x,
                                 profile->runtime.party_y);
    if (out_counts) {
        csb_v1_viewport_runtime_draw_counts_from_config(&cfg, out_counts);
    }

    /* CSBgraphics viewport-derived entries are no longer applied by a broad
     * runtime-plan loop. Live wall/floor/door pixels must enter through the
     * explicit declaration + verified-ingress route below; otherwise F0128
     * remains no-draw for those override materials. */
    return 1;
}

int csb_v1_boot_admit_post_teleport_projectile_impact_pc34(
    CSB_V1_BootProfile *profile,
    int map_index,
    int map_x,
    int map_y,
    uint16_t projectile_thing,
    int projectile_aspect_ordinal,
    int side,
    int coordinate_set,
    CSB_V1_F0219ProjectileImpactMaterialHandoffPc34 *out_handoff)
{
    CSB_V1_F0219ProjectileImpactMaterialHandoffPc34 handoff;
    size_t slot;

    if (out_handoff) memset(out_handoff, 0, sizeof(*out_handoff));
    if (!profile || !profile->runtime.dungeon_handle ||
        profile->post_teleport_projectile_handoff_count >=
            CSB_V1_BOOT_POST_TELEPORT_PROJECTILE_MAX_PC34 ||
        !csb_v1_f0219_post_teleport_projectile_impact_material_handoff_pc34(
            profile->runtime.dungeon_handle, map_index, map_x, map_y,
            projectile_thing, projectile_aspect_ordinal, side, coordinate_set,
            &handoff) || !handoff.valid) {
        return 0;
    }
    slot = profile->post_teleport_projectile_handoff_count++;
    profile->post_teleport_projectile_handoffs[slot] = handoff;
    if (out_handoff) *out_handoff = handoff;
    return 1;
}

int csb_v1_boot_sync_post_teleport_projectile_runtime_pc34(
    CSB_V1_BootProfile *profile)
{
    size_t i;
    int admitted = 0;

    if (!profile || !profile->runtime.dungeon_handle) return 0;
    if (profile->runtime.post_teleport_projectile_count == 0) {
        if (profile->post_teleport_projectile_runtime_frame_active) {
            profile->post_teleport_projectile_handoff_count = 0;
            profile->post_teleport_projectile_runtime_frame_active = 0;
        }
        return 0;
    }
    profile->post_teleport_projectile_handoff_count = 0;
    profile->post_teleport_projectile_runtime_frame_active = 1;
    for (i = 0; i < profile->runtime.post_teleport_projectile_count &&
                i < CSB_V1_RUNTIME_POST_TELEPORT_PROJECTILE_MAX_PC34;
         ++i) {
        const CSB_V1_RuntimePostTeleportProjectileReceiptPc34 *receipt =
            &profile->runtime.post_teleport_projectiles[i];
        const struct ProjectileInstance_Compat *projectile;
        CSB_V1_ViewportRuntimeProjectileOverlayPlacement placement;
        int aspect;
        int ordinal;
        int side;
        int coordinate_set;
        uint16_t thing;

        if (!receipt->valid || receipt->projectile_slot < 0 ||
            receipt->projectile_slot >= PROJECTILE_LIST_CAPACITY) continue;
        projectile = &profile->runtime.projectiles.entries[receipt->projectile_slot];
        if (projectile->reserved3 == 0 || projectile->slotIndex != receipt->projectile_slot ||
            projectile->mapIndex != receipt->map_index ||
            projectile->mapX != receipt->map_x || projectile->mapY != receipt->map_y ||
            (projectile->cell & 3) != receipt->cell) continue;
        if (!csb_v1_viewport_runtime_projectile_overlay_placement(
                profile->runtime.party_dir, profile->runtime.party_x,
                profile->runtime.party_y, receipt->map_x, receipt->map_y,
                receipt->cell, &placement) || !placement.visible) continue;
        aspect = dm1_v1_projectile_subtype_to_aspect(projectile->projectileSubtype);
        /* The verified C14 F0115 table currently owns the first six source
         * aspect rows only.  Unsupported rows are deliberately no-draw. */
        if (aspect < 0 || aspect > 5) continue;
        ordinal = CSB_V1_F0115_PROJECTILE_ORDINAL_M715 + aspect;
        side = placement.side < 0 ? CSB_V1_F0115_PROJECTILE_SIDE_LEFT :
                                    CSB_V1_F0115_PROJECTILE_SIDE_RIGHT;
        coordinate_set = placement.forward <= 1
            ? CSB_V1_F0115_PROJECTILE_COORDINATE_SET_NEAR
            : (placement.forward == 2
                ? CSB_V1_F0115_PROJECTILE_COORDINATE_SET_MIDDLE
                : CSB_V1_F0115_PROJECTILE_COORDINATE_SET_FAR);
        thing = (uint16_t)(((receipt->cell & 3) << 14) | (14u << 10) |
                           (uint16_t)(receipt->projectile_slot & 0x03ff));
        if (csb_v1_boot_admit_post_teleport_projectile_impact_pc34(
                profile, receipt->map_index, receipt->map_x, receipt->map_y,
                thing, ordinal, side, coordinate_set, NULL)) {
            ++admitted;
        }
    }
    /* The receipt belongs to the immediate F0128 frame after F0219.  The
     * validated handoff remains alive for this render only; a later frame
     * must receive a new runtime receipt rather than replay stale material. */
    profile->runtime.post_teleport_projectile_count = 0;
    return admitted;
}

static int csb_v1_boot_render_declared_live_material_pc34(
    CSB_V1_BootProfile *profile,
    const CSB_V1_FirstLiveDungeonFrameReceipt_PC34 *first_receipt,
    const CSB_V1_ViewportLiveFrameDeclarationPc34 *declarations,
    size_t declaration_count,
    const CSB_V1_ViewportLiveDungeonStatePc34 *explicit_identity,
    int square_x, int square_y,
    CSB_V1_ViewportLiveFrameProgressionPc34 *progression,
    const CSB_V1_ViewportLiveDungeonSelectionPc34 *previous_selection,
    uint8_t *framebuffer, int framebuffer_width, int framebuffer_height,
    CSB_V1_ViewportLiveDungeonSelectionPc34 *out_selection)
{
    CSB_V1_ViewportVerifiedDungeonIngressPc34 ingress;
    CSB_V1_ViewportLiveDungeonStatePc34 state;
    CSB_V1_ViewportLiveFrameMaterialPc34 material;
    CSB_V1_ViewportFirstFrameMaterializationReceipt base;
    CSB_V1_ViewportLiveFrameReceiptPc34 receipt;
    uint8_t dungeon_grid[32 * 32];

    if (out_selection) memset(out_selection, 0, sizeof(*out_selection));
    memset(&material, 0, sizeof(material));
    memset(&base, 0, sizeof(base));
    if (!profile || !profile->runtime.dungeon_handle || !progression ||
        !framebuffer || !csb_v1_boot_project_verified_dungeon_ingress_pc34(
            first_receipt, &ingress) ||
        !csb_v1_viewport_build_dungeon_grid(profile->runtime.dungeon_handle,
                                             profile->runtime.current_level,
                                             dungeon_grid) ||
        !csb_v1_viewport_live_dungeon_state_from_verified_ingress_pc34(
            &ingress, dungeon_grid, 32, 32, square_x, square_y,
            explicit_identity, &state) ||
        !csb_v1_viewport_select_live_dungeon_state_pc34(
            declarations, declaration_count, &state, previous_selection,
            out_selection) ||
        !csb_v1_viewport_materialize_live_frame_from_csbgraphics_pc34(
            &profile->csbgraphics_cache, out_selection->declaration, &material)) goto reject;
    base.valid = base.consumed_by_m11_render = base.real_graphics_session = 1;
    base.no_synthetic_pixels = base.no_fallback_visuals = 1;
    if (!csb_v1_viewport_admit_live_frame_progression_pc34(
            progression, &base, &material.source, material.source.source_path,
            material.source.source_md5, &receipt) ||
        !csb_v1_viewport_consume_live_frame_raster_pc34(
            &receipt, &material.source, framebuffer, framebuffer_width,
            framebuffer_height, NULL)) goto reject;
    csb_v1_viewport_live_frame_material_free_pc34(&material);
    return 1;
reject:
    csb_v1_viewport_live_frame_material_free_pc34(&material);
    if (out_selection) memset(out_selection, 0, sizeof(*out_selection));
    return 0;
}

static int csb_v1_boot_render_admitted_live_material_pc34(
    CSB_V1_BootProfile *profile,
    const CSB_V1_FirstLiveDungeonFrameReceipt_PC34 *first_receipt,
    const CSB_V1_ViewportOperatorDeclarationCorpusPc34 *corpus,
    const CSB_V1_ViewportLiveDungeonStatePc34 *explicit_identity,
    int square_x, int square_y,
    CSB_V1_ViewportLiveFrameProgressionPc34 *progression,
    const CSB_V1_ViewportLiveDungeonSelectionPc34 *previous_selection,
    uint8_t *framebuffer, int framebuffer_width, int framebuffer_height,
    CSB_V1_ViewportLiveDungeonSelectionPc34 *out_selection)
{
    if (!profile || !csb_v1_viewport_admit_operator_declaration_corpus_pc34(
            &profile->csbgraphics_cache, corpus)) {
        if (out_selection) memset(out_selection, 0, sizeof(*out_selection));
        return 0;
    }
    return csb_v1_boot_render_declared_live_material_pc34(
        profile, first_receipt, corpus->declarations, corpus->declaration_count,
        explicit_identity, square_x, square_y, progression, previous_selection,
        framebuffer, framebuffer_width, framebuffer_height, out_selection);
}

int csb_v1_boot_render_manifest_live_material_pc34(
    CSB_V1_BootProfile *profile,
    const CSB_V1_FirstLiveDungeonFrameReceipt_PC34 *first_receipt,
    const CSB_V1_ViewportOperatorDeclarationManifestPc34 *manifest,
    const CSB_V1_ViewportLiveDungeonStatePc34 *explicit_identity,
    int square_x, int square_y,
    CSB_V1_ViewportLiveFrameProgressionPc34 *progression,
    const CSB_V1_ViewportLiveDungeonSelectionPc34 *previous_selection,
    uint8_t *framebuffer, int framebuffer_width, int framebuffer_height,
    CSB_V1_ViewportLiveDungeonSelectionPc34 *out_selection)
{
    CSB_V1_ViewportOperatorDeclarationCorpusPc34 corpus;
    if (out_selection) memset(out_selection, 0, sizeof(*out_selection));
    if (!manifest || !manifest->valid) return 0;
    memset(&corpus, 0, sizeof(corpus));
    corpus.valid = 1;
    corpus.source_path = manifest->source_path;
    corpus.source_md5 = manifest->source_md5;
    corpus.palette_receipt = manifest->palette_receipt;
    corpus.declarations = manifest->declarations;
    corpus.declaration_count = manifest->declaration_count;
    return csb_v1_boot_render_admitted_live_material_pc34(
        profile, first_receipt, &corpus, explicit_identity, square_x, square_y,
        progression, previous_selection, framebuffer, framebuffer_width,
        framebuffer_height, out_selection);
}

int csb_v1_boot_first_live_dungeon_frame_receipt_from_session_pc34(
    const CSB_V1_BootProfile *profile,
    const CSB_V1_StartupRuntimeAssetSession_PC34 *session,
    const CSB_V1_ViewportRuntimeDrawCounts *draw_counts,
    const unsigned char *framebuffer,
    int framebuffer_width,
    int framebuffer_height,
    CSB_V1_FirstLiveDungeonFrameReceipt_PC34 *out_receipt)
{
    CSB_V1_StartupSessionTerminalReceipt_PC34 terminal;
    CSB_V1_StartupFullRuntimeReceipt_PC34 full_runtime;
    CSB_V1_FirstLiveDungeonFrameReceipt_PC34 receipt;
    uint32_t pixel_hash = 2166136261u;
    uint32_t counts_hash = 2166136261u;
    int viewport_x, viewport_y;
    int x;
    int y;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    memset(&receipt, 0, sizeof(receipt));
    if (!profile || !session || !draw_counts || !framebuffer ||
        framebuffer_width < 320 || framebuffer_height < 200 ||
        !profile->assets_verified || !profile->graphics_verified ||
        !profile->dungeon_verified || !profile->runtime.dungeon_handle ||
        (!session->direct_resume_loaded &&
         (!csb_v1_startup_session_terminal_receipt_pc34(session, &terminal) ||
          !terminal.valid ||
          !csb_v1_boot_startup_full_runtime_receipt_from_session_pc34(
              session, &full_runtime) ||
          !full_runtime.valid || !full_runtime.title_to_hud_same_session ||
          !full_runtime.playback_route_ready ||
          full_runtime.session_generation != terminal.session_generation))) {
        return 0;
    }
    if (session->direct_resume_loaded &&
        (!session->valid || !session->real_asset_matched ||
         !session->hud_assets_bound || session->generation == 0u ||
         session->csbStartupPackageIdentity == 0u)) {
        return 0;
    }

    /* Hash the same source aperture that F0128 actually rendered. */
    csb_v1_boot_viewport_origin_pc34(profile, &viewport_x, &viewport_y);
    for (y = viewport_y; y < viewport_y + 136; ++y) {
        for (x = viewport_x; x < viewport_x + 224; ++x) {
            pixel_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
                pixel_hash, framebuffer[(size_t)y * (size_t)framebuffer_width +
                                       (size_t)x]);
        }
    }
    counts_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        counts_hash, (uint32_t)draw_counts->object_sprite_drawn_count);
    counts_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        counts_hash, (uint32_t)draw_counts->object_icon_drawn_count);
    counts_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        counts_hash, (uint32_t)draw_counts->group_sprite_drawn_count);
    counts_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        counts_hash, (uint32_t)draw_counts->projectile_sprite_drawn_count);
    counts_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        counts_hash, (uint32_t)draw_counts->explosion_sprite_drawn_count);
    counts_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        counts_hash, (uint32_t)draw_counts->real_asset_blocked_count);

    receipt.real_asset_matched = 1;
    receipt.terminal_session_owned = 1;
    receipt.viewport_frame_consumed = 1;
    receipt.no_synthetic_surface = 1;
    receipt.session_generation = session->direct_resume_loaded
        ? session->generation : terminal.session_generation;
    receipt.source_tick = session->direct_resume_loaded
        ? session->source_tick : terminal.source_tick;
    receipt.viewport_pixel_hash = pixel_hash ? pixel_hash : 1u;
    receipt.draw_counts_hash = counts_hash ? counts_hash : 1u;
    receipt.source_evidence =
        "ReDMCSB ENTRANCE.C F0806 lines 857-889; DUNVIEW.C F0128 "
        "lines 8318-8542; PANEL.C F0346/F0347; LOADSAVE.C F0435";
    receipt.valid = receipt.real_asset_matched && receipt.terminal_session_owned &&
        receipt.viewport_frame_consumed && receipt.no_synthetic_surface &&
        receipt.session_generation != 0u && receipt.viewport_pixel_hash != 0u &&
        receipt.draw_counts_hash != 0u;
    if (!receipt.valid) return 0;
    *out_receipt = receipt;
    return 1;
}

int csb_v1_boot_project_verified_dungeon_ingress_pc34(
    const CSB_V1_FirstLiveDungeonFrameReceipt_PC34 *receipt,
    CSB_V1_ViewportVerifiedDungeonIngressPc34 *out_ingress)
{
    if (out_ingress) memset(out_ingress, 0, sizeof(*out_ingress));
    if (!receipt || !out_ingress || !receipt->valid || !receipt->real_asset_matched ||
        !receipt->terminal_session_owned || !receipt->viewport_frame_consumed ||
        !receipt->no_synthetic_surface || receipt->session_generation == 0u) return 0;
    out_ingress->valid = 1;
    out_ingress->real_asset_matched = 1;
    out_ingress->terminal_session_owned = 1;
    out_ingress->viewport_frame_consumed = 1;
    out_ingress->no_synthetic_surface = 1;
    out_ingress->session_generation = receipt->session_generation;
    out_ingress->source_tick = receipt->source_tick;
    return 1;
}

int csb_v1_boot_apply_startup_handoff_pc34(
    CSB_V1_BootProfile *profile,
    const char *save_path,
    const char *import_dm1_save_path,
    CSB_V1_RuntimeStartupHandoffReceipt_PC34 *out_receipt)
{
    CSB_V1_FmtownsGameHandoffReceipt fmtowns_game;
    CSB_V1_FmtownsStartupState fmtowns_state;
    CSB_V1_FmtownsUserSaveReceipt fmtowns_save;

    if (!profile) {
        return 0;
    }
    /* FM Towns CHTWE/CHTWJ owns F31's C5 header, five keyed parts and
     * dungeon tail.  It is not an Atari/Amiga GAMEBLOCK nor a CSBWin
     * CSBGAME container, so the shared original-save classifier below must
     * not reject it before STARTUP1.C F0435's native reader sees it.
     *
     * ReDMCSB: STARTUP1.C:163; LOADSAVE.C F0435; CEDTINC8.C G2297. */
    if (save_path && save_path[0] != '\0' &&
        (profile->variant_id == CSB_V1_VARIANT_FMTOWNS_EN ||
         profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA)) {
        memset(&fmtowns_game, 0, sizeof(fmtowns_game));
        memset(&fmtowns_state, 0, sizeof(fmtowns_state));
        memset(&fmtowns_save, 0, sizeof(fmtowns_save));
        if (!csb_v1_fmtowns_game_handoff_open(
                profile,
                profile->variant_id == CSB_V1_VARIANT_FMTOWNS_EN
                    ? CSB_FMTOWNS_SWITCH_ENGLISH
                    : CSB_FMTOWNS_SWITCH_JAPANESE,
                &fmtowns_game) ||
            !csb_v1_fmtowns_game_user_save_open_or_restore_backup(
                profile, &fmtowns_game, save_path, &fmtowns_save) ||
            !csb_v1_fmtowns_game_load_user_save_state(&fmtowns_save,
                                                       &fmtowns_state) ||
            !csb_v1_fmtowns_game_apply_startup_state(&fmtowns_state,
                                                      &profile->runtime)) {
            csb_v1_fmtowns_game_startup_state_free(&fmtowns_state);
            if (out_receipt) {
                csb_v1_runtime_startup_handoff_receipt_init_pc34(out_receipt);
                out_receipt->kind = CSB_V1_RUNTIME_STARTUP_HANDOFF_RESUME_PC34;
                out_receipt->status_scope = "BOOT";
                out_receipt->status = "CSB FM TOWNS SAVE INVALID";
            }
            return 0;
        }
        csb_v1_fmtowns_game_startup_state_free(&fmtowns_state);
        if (!out_receipt) return 0;
        csb_v1_runtime_startup_handoff_receipt_init_pc34(out_receipt);
        out_receipt->kind = CSB_V1_RUNTIME_STARTUP_HANDOFF_RESUME_PC34;
        out_receipt->direct_resume_loaded = 1;
        out_receipt->status_scope = "BOOT";
        out_receipt->status = "CSB RESUMED";
        return 1;
    }
    if (save_path && save_path[0] != '\0' &&
        !csb_v1_runtime_can_load_resume_path(save_path)) {
        /* ReDMCSB LOADSAVE.C F0435 restores one original whole-save
         * container.  The boot API is shared by launcher direct-resume and
         * M11, so reject a private snapshot here rather than relying on a
         * later UI-specific F9 guard. */
        if (out_receipt) {
            csb_v1_runtime_startup_handoff_receipt_init_pc34(out_receipt);
            out_receipt->kind = CSB_V1_RUNTIME_STARTUP_HANDOFF_RESUME_PC34;
            out_receipt->status_scope = "BOOT";
            out_receipt->status = "CSB ORIGINAL SAVE REQUIRED";
        }
        return 0;
    }
    return csb_v1_runtime_apply_startup_handoff_pc34(
        &profile->runtime, save_path, import_dm1_save_path, out_receipt);
}

int csb_v1_boot_build_startup_session_state_receipt_pc34(
    const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeStartupHandoffReceipt_PC34 *handoff,
    const char *import_dm1_save_path,
    const char *resume_save_path,
    CSB_V1_RuntimeStartupSessionStateReceipt_PC34 *out_receipt)
{
    return profile ? csb_v1_runtime_build_startup_session_state_receipt_pc34(
                         &profile->runtime,
                         handoff,
                         import_dm1_save_path,
                         resume_save_path,
                         out_receipt)
                   : 0;
}

int csb_v1_boot_build_startup_launch_receipts_pc34(
    CSB_V1_BootProfile *profile,
    const char *save_path,
    const char *import_dm1_save_path,
    const char *resume_save_path,
    CSB_V1_BootStartupLaunchReceipts_PC34 *out_receipts)
{
    int direct_resume;

    if (!out_receipts) {
        return 0;
    }
    memset(out_receipts, 0, sizeof(*out_receipts));
    csb_v1_runtime_startup_handoff_receipt_init_pc34(
        &out_receipts->handoff);
    csb_v1_startup_init_state_receipt_init_pc34(
        &out_receipts->init_state);
    csb_v1_runtime_startup_session_state_receipt_init_pc34(
        &out_receipts->session_state);
    csb_v1_startup_host_receipt_init_pc34(
        &out_receipts->launch_host_receipt);
    if (!profile) {
        return 0;
    }
    if (!csb_v1_boot_apply_startup_handoff_pc34(profile,
                                                save_path,
                                                import_dm1_save_path,
                                                &out_receipts->handoff)) {
        return 0;
    }
    direct_resume = (save_path && save_path[0] != '\0') ? 1 : 0;
    if (!csb_v1_startup_init_state_receipt_pc34(
            direct_resume,
            &out_receipts->init_state)) {
        return 0;
    }
    if (!csb_v1_boot_build_startup_session_state_receipt_pc34(
            profile,
            &out_receipts->handoff,
            import_dm1_save_path,
            resume_save_path,
            &out_receipts->session_state)) {
        return 0;
    }
    out_receipts->launch_host_receipt.input_result =
        CSB_V1_STARTUP_ENTRANCE_INPUT_REDRAW_PC34;
    out_receipts->launch_host_receipt.status_scope = "BOOT";
    out_receipts->launch_host_receipt.status =
        direct_resume ? "CSB RESUMED" : "CSB ENTRANCE";
    out_receipts->launch_host_receipt.log_color = 11U;
    out_receipts->launch_host_receipt.log_line =
        out_receipts->launch_host_receipt.status;
    return 1;
}

static void csb_v1_boot_startup_failure_host_receipt_pc34(
    CSB_V1_StartupHostReceipt_PC34 *receipt,
    const char *status)
{
    if (!receipt) {
        return;
    }
    csb_v1_startup_host_receipt_init_pc34(receipt);
    receipt->input_result = CSB_V1_STARTUP_ENTRANCE_INPUT_IGNORE_PC34;
    receipt->status_scope = "BOOT";
    receipt->status = status ? status : "CSB STARTUP FAILED";
    receipt->log_color = 8U;
    receipt->log_line = receipt->status;
}

void csb_v1_boot_startup_launch_cleanup_pc34(
    CSB_V1_BootStartupLaunch_PC34 *launch)
{
    if (!launch) {
        return;
    }
    if (launch->profile) {
        csb_v1_boot_cleanup(launch->profile);
        free(launch->profile);
    }
    memset(launch, 0, sizeof(*launch));
}

static int csb_v1_boot_read_fmtowns_archive_member_pc34(
    const char *archive_path, const char *member_name,
    uint8_t **out_bytes, size_t *out_size)
{
    char virtual_path[ASSET_PATH_MAX];
    char alternate_name[ASSET_PATH_MAX];
    char *extension;
    int path_length;
    if (!archive_path || !member_name || !out_bytes || !out_size ||
        snprintf(virtual_path, sizeof(virtual_path), "%s::%s", archive_path,
                 member_name) >= (int)sizeof(virtual_path)) {
        return 0;
    }
    if (firestaff_zip_extract_by_name(archive_path, member_name, out_bytes,
                                      out_size) == 0) {
        return 1;
    }
    if (asset_read_virtual_path_alloc(virtual_path, out_bytes, out_size)) {
        return 1;
    }
    /* F31's RAR stores the CUE-referenced BIN suffix in lowercase while the
     * original CUE spells it uppercase.  Retry only that suffix. */
    if (snprintf(alternate_name, sizeof(alternate_name), "%s", member_name) >=
        (int)sizeof(alternate_name)) {
        return 0;
    }
    extension = strrchr(alternate_name, '.');
    if (!extension || strlen(extension) != 4U) return 0;
    if (extension[1] >= 'A' && extension[1] <= 'Z') extension[1] += 'a' - 'A';
    if (extension[2] >= 'A' && extension[2] <= 'Z') extension[2] += 'a' - 'A';
    if (extension[3] >= 'A' && extension[3] <= 'Z') extension[3] += 'a' - 'A';
    if (strcmp(alternate_name, member_name) == 0 ||
        (path_length = snprintf(virtual_path, sizeof(virtual_path), "%s::%s",
                                archive_path, alternate_name)) < 0 ||
        (size_t)path_length >= sizeof(virtual_path)) {
        return 0;
    }
    return asset_read_virtual_path_alloc(virtual_path, out_bytes, out_size);
}

/* The Towns BIN/IMG is hundreds of MiB. Keep its temporary storage outside
 * the general-purpose heap so releasing it after the bounded ISO reads does
 * not leave the full image resident in malloc's reusable large regions. ZIP
 * members that cannot use this path (including non-ZIP containers) retain
 * the existing byte-reader fallback. */
static int csb_v1_boot_read_fmtowns_archive_image_pc34(
    const char *archive_path, const char *member_name,
    uint8_t **out_image, size_t *out_image_size, int *out_image_mapped)
{
    int result;

    if (out_image) *out_image = NULL;
    if (out_image_size) *out_image_size = 0U;
    if (out_image_mapped) *out_image_mapped = 0;
    if (!archive_path || !member_name || !out_image || !out_image_size ||
        !out_image_mapped) return 0;

    result = firestaff_zip_extract_by_name_mapped(
        archive_path, member_name, out_image, out_image_size);
    if (result == 0 && *out_image && *out_image_size > 0U) {
        *out_image_mapped = 1;
        return 1;
    }
    firestaff_zip_free_mapped(*out_image, *out_image_size);
    *out_image = NULL;
    *out_image_size = 0U;
    return csb_v1_boot_read_fmtowns_archive_member_pc34(
        archive_path, member_name, out_image, out_image_size);
}

static void csb_v1_boot_free_fmtowns_archive_image_pc34(
    uint8_t *image, size_t image_size, int image_mapped)
{
    if (image_mapped) firestaff_zip_free_mapped(image, image_size);
    else free(image);
}

static int csb_v1_boot_read_loose_file_pc34(const char *path,
                                             uint8_t **out_bytes,
                                             size_t *out_size)
{
    FILE *file;
    long file_size;
    uint8_t *bytes;
    size_t read_count;
    int close_result;
    const long max_file_size = 64L * 1024L * 1024L;

    if (out_bytes) *out_bytes = NULL;
    if (out_size) *out_size = 0u;
    if (!path || !out_bytes || !out_size) return 0;
    file = fopen(path, "rb");
    if (!file) return 0;
    if (fseek(file, 0, SEEK_END) != 0 ||
        (file_size = ftell(file)) <= 0 || file_size > max_file_size ||
        fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return 0;
    }
    bytes = (uint8_t *)malloc((size_t)file_size);
    if (!bytes) {
        fclose(file);
        return 0;
    }
    read_count = fread(bytes, 1u, (size_t)file_size, file);
    close_result = fclose(file);
    if (read_count != (size_t)file_size || close_result != 0) {
        free(bytes);
        return 0;
    }
    *out_bytes = bytes;
    *out_size = (size_t)file_size;
    return 1;
}

static int csb_v1_boot_read_loose_member_pc34(
    const char *root, const char *name, uint8_t **out_bytes,
    size_t *out_size)
{
    char path[ASSET_PATH_MAX];
    return root && name && FSP_JoinPath(path, sizeof(path), root, name) &&
           csb_v1_boot_read_loose_file_pc34(path, out_bytes, out_size);
}

static int csb_v1_boot_load_fmtowns_loose_media_pc34(
    CSB_V1_BootProfile *profile,
    const char *disc_root,
    const char *data_directory,
    const char *graphics_path,
    const char *dungeon_path,
    const char *mini_md5,
    const char *executable_name,
    const char *utility_name)
{
    static const char *const portrait_names[] = {
        "LEYLA.CMP", "TIGGY.CMP", "WUTSE.CMP", "LEIF.CMP", "ELIJA.CMP",
        "STAMM.CMP", "HALK.CMP", "ZED.CMP", "DAROOU.CMP", "CHANI.CMP",
        "SYRA.CMP", "IAIDO.CMP", "GANDO.CMP", "HISSSSA.CMP", "WUUF.CMP",
        "NABI.CMP", "AZIZI.CMP", "SONJA.CMP", "GOTHMOG.CMP", "BORIS.CMP",
        "MOPHUS.CMP", "ALEX.CMP", "HAWK.CMP", "LINFLAS.CMP"
    };
    char portrait_root[ASSET_PATH_MAX];
    size_t index;

    if (!profile || !disc_root || !data_directory || !graphics_path ||
        !dungeon_path || !mini_md5 || !executable_name || !utility_name)
        return 0;
    csb_v1_boot_free_fmtowns_media(profile);

#define READ_FMT_MEMBER(label, root, name, bytes, size) \
    do { \
        if (!csb_v1_boot_read_loose_member_pc34(root, name, bytes, size)) { \
            csb_v1_boot_free_fmtowns_media(profile); return 0; \
        } \
    } while (0)
    if (!csb_v1_boot_read_loose_file_pc34(
            graphics_path, &profile->fmtowns_graphics_bytes,
            &profile->fmtowns_graphics_size) ||
        !csb_v1_boot_read_loose_file_pc34(
            dungeon_path, &profile->fmtowns_dungeon_bytes,
            &profile->fmtowns_dungeon_size)) {
        csb_v1_boot_free_fmtowns_media(profile);
        return 0;
    }
    READ_FMT_MEMBER("executable", disc_root, executable_name,
                    &profile->fmtowns_executable_bytes, &profile->fmtowns_executable_size);
    READ_FMT_MEMBER("mini", data_directory, "MINI.DAT",
                    &profile->fmtowns_mini_bytes, &profile->fmtowns_mini_size);
    READ_FMT_MEMBER("F31 animation player", disc_root, "ANIMTW.EXP",
                    &profile->fmtowns_animtw_bytes, &profile->fmtowns_animtw_size);
    READ_FMT_MEMBER("title", disc_root, "TITLE.ANM",
                    &profile->fmtowns_title_bytes, &profile->fmtowns_title_size);
    READ_FMT_MEMBER("story", disc_root, "STORY.ANM",
                    &profile->fmtowns_story_bytes, &profile->fmtowns_story_size);
    READ_FMT_MEMBER("ending", disc_root, "ENDING.ANM",
                    &profile->fmtowns_ending_bytes, &profile->fmtowns_ending_size);
    READ_FMT_MEMBER("switch", disc_root, "SWITCHTW.EXP",
                    &profile->fmtowns_switch_bytes, &profile->fmtowns_switch_size);
    READ_FMT_MEMBER("utility", disc_root, utility_name,
                    &profile->fmtowns_utility_bytes, &profile->fmtowns_utility_size);
#undef READ_FMT_MEMBER
    {
        char mini_path[ASSET_PATH_MAX];
        if (!mini_md5 ||
            !FSP_JoinPath(mini_path, sizeof(mini_path), data_directory,
                          "MINI.DAT") ||
            !asset_file_matches_md5(mini_path, mini_md5)) {
            csb_v1_boot_free_fmtowns_media(profile);
            return 0;
        }
    }
    if (!FSP_JoinPath(portrait_root, sizeof(portrait_root), disc_root,
                      "PORTRAIT")) {
        csb_v1_boot_free_fmtowns_media(profile);
        return 0;
    }
    profile->fmtowns_portrait_count = 0u;
    for (index = 0u; index < sizeof(portrait_names) / sizeof(portrait_names[0]);
         ++index) {
        uint16_t portrait = (uint16_t)index;
        /* Use the exact 508-byte F31 resource size enforced by the CD reader. */
        if (!csb_v1_boot_read_loose_member_pc34(
                portrait_root, portrait_names[index],
                &profile->fmtowns_portrait_bytes[portrait],
                &profile->fmtowns_portrait_sizes[portrait]) ||
            profile->fmtowns_portrait_sizes[portrait] !=
                CSB_FMTOWNS_PORTRAIT_FILE_SIZE) {
            csb_v1_boot_free_fmtowns_media(profile);
            return 0;
        }
        csb_v1_boot_copy(profile->fmtowns_portrait_names[portrait],
                         sizeof(profile->fmtowns_portrait_names[portrait]),
                         portrait_names[index]);
        ++profile->fmtowns_portrait_count;
    }
    return profile->fmtowns_portrait_count == 24u;
}

static int csb_v1_boot_reselect_fmtowns_variant_pc34(
    CSB_V1_BootProfile *profile,
    const char *data_dir,
    int requested_variant)
{
    const char *directory;
    const char *graphics_md5;
    const char *dungeon_md5;
    char candidate_root[ASSET_PATH_MAX];
    char graphics_path[ASSET_PATH_MAX] = {0};
    char dungeon_path[ASSET_PATH_MAX] = {0};
    char disc_root[ASSET_PATH_MAX] = {0};
    char selected_data_directory[ASSET_PATH_MAX] = {0};
    const char *mini_md5;
    const char *executable_name;
    const char *utility_name;

    if (!profile || !data_dir || !data_dir[0] ||
        (requested_variant != CSB_V1_VARIANT_FMTOWNS_EN &&
         requested_variant != CSB_V1_VARIANT_FMTOWNS_JA)) {
        return 0;
    }
    /* --data-dir may name the scanner's selected loose file itself. Such a
     * GRAPHICS.DAT/DUNGEON.DAT is not a ZIP or CD image: authenticate it for
     * the requested language, then recover the FM Towns disc root above
     * CDATA/CJDATA so the loose-tree path can bind its sibling files. */
    if (FSP_FileExists(data_dir) && !FSP_DirExists(data_dir)) {
        graphics_md5 = requested_variant == CSB_V1_VARIANT_FMTOWNS_JA
            ? "761d6fc588b31aeaaa9caf3725e111b9"
            : "405b757038eea3c263e60f240854d6de";
        dungeon_md5 = requested_variant == CSB_V1_VARIANT_FMTOWNS_JA
            ? "7ca51c17ef8bd542ca5f0273672ec1a5"
            : "83c56cf1b779e7460a55c9299ebeb04b";
        if (asset_file_matches_md5(data_dir, graphics_md5) ||
            asset_file_matches_md5(data_dir, dungeon_md5)) {
            const char *selected_parent_leaf;
            const char *path_separator;
            if (!FSP_ParentDir(selected_data_directory,
                               sizeof(selected_data_directory), data_dir)) {
                return 0;
            }
            path_separator = strrchr(selected_data_directory, '/');
#ifdef _WIN32
            {
                const char *backslash = strrchr(selected_data_directory, '\\');
                if (backslash && (!path_separator || backslash > path_separator))
                    path_separator = backslash;
            }
#endif
            selected_parent_leaf = path_separator
                ? path_separator + 1 : selected_data_directory;
            /* Loose Towns images may select a file inside CDATA/CJDATA or
             * a file placed directly at disc root. Walk up twice only for
             * the language-private directory; otherwise the parent already
             * is the disc root. */
            if (strcmp(selected_parent_leaf, "CDATA") == 0 ||
                strcmp(selected_parent_leaf, "CJDATA") == 0) {
                if (!FSP_ParentDir(disc_root, sizeof(disc_root),
                                   selected_data_directory)) return 0;
            } else {
                snprintf(disc_root, sizeof(disc_root), "%s",
                         selected_data_directory);
            }
            if (!disc_root[0] || !FSP_DirExists(disc_root)) return 0;
            data_dir = disc_root;
        }
    }

    /* A selected FM Towns ZIP is a source container, not a directory.  Read
     * its original IMG/BIN member into bounded RAM and expose the selected
     * CDATA/CJDATA files as memory-owned runtime assets. */
    if (FSP_FileExists(data_dir) && !FSP_DirExists(data_dir)) {
        uint8_t *image = NULL;
        size_t image_size = 0u;
        int image_mapped = 0;
        uint8_t *cue = NULL;
        size_t cue_size = 0u;
        char image_member[ASSET_PATH_MAX];
        char cue_member[ASSET_PATH_MAX];
        CSB_V1_FmtownsCdLayout layout;
        const char *directory;
        const char *graphics_md5;
        const char *dungeon_md5;
        const CSB_V1_FmtownsCdFile *graphics_entry;
        const CSB_V1_FmtownsCdFile *dungeon_entry;
        const CSB_V1_FmtownsCdFile *executable_entry;
        const CSB_V1_FmtownsCdFile *mini_entry;
        const CSB_V1_FmtownsCdFile *animtw_entry;
        const CSB_V1_FmtownsCdFile *title_entry;
        const CSB_V1_FmtownsCdFile *story_entry;
        const CSB_V1_FmtownsCdFile *ending_entry;
        const CSB_V1_FmtownsCdFile *switch_entry;
        const CSB_V1_FmtownsCdFile *utility_entry;
        const char *executable_name;
        const char *mini_name;
        if (firestaff_zip_extract_by_suffix(data_dir, ".cue", &cue,
                                            &cue_size) != 0) {
            snprintf(cue_member, sizeof(cue_member),
                     "Chaos Strikes Back for FM-Towns.cue");
            if (!csb_v1_boot_read_fmtowns_archive_member_pc34(
                    data_dir, cue_member, &cue, &cue_size)) {
                return 0;
            }
        }
        if (!fmtowns_cue_parse_image_member((const char *)cue, cue_size,
                                            image_member,
                                            sizeof(image_member)) ||
            !csb_v1_boot_read_fmtowns_archive_image_pc34(
                data_dir, image_member, &image, &image_size, &image_mapped) ||
            csb_v1_fmtowns_cd_parse(image, image_size, &layout) != 0) {
            free(cue);
            csb_v1_boot_free_fmtowns_archive_image_pc34(
                image, image_size, image_mapped);
            return 0;
        }
        free(cue);
        directory = requested_variant == CSB_V1_VARIANT_FMTOWNS_JA
            ? "CJDATA" : "CDATA";
        graphics_md5 = requested_variant == CSB_V1_VARIANT_FMTOWNS_JA
            ? "761d6fc588b31aeaaa9caf3725e111b9"
            : "405b757038eea3c263e60f240854d6de";
        dungeon_md5 = requested_variant == CSB_V1_VARIANT_FMTOWNS_JA
            ? "7ca51c17ef8bd542ca5f0273672ec1a5"
            : "83c56cf1b779e7460a55c9299ebeb04b";
        graphics_entry = csb_v1_fmtowns_cd_find(&layout, directory,
                                                "GRAPHICS.DAT");
        dungeon_entry = csb_v1_fmtowns_cd_find(&layout, directory,
                                                "DUNGEON.DAT");
        executable_name = requested_variant == CSB_V1_VARIANT_FMTOWNS_JA
            ? "CHTWJ.EXP" : "CHTWE.EXP";
        mini_name = requested_variant == CSB_V1_VARIANT_FMTOWNS_JA
            ? "MINI.DAT" : "MINI.DAT";
        executable_entry = csb_v1_fmtowns_cd_find(&layout, NULL,
                                                   executable_name);
        mini_entry = csb_v1_fmtowns_cd_find(&layout, directory, mini_name);
        animtw_entry = csb_v1_fmtowns_cd_find(&layout, NULL, "ANIMTW.EXP");
        title_entry = csb_v1_fmtowns_cd_find(&layout, NULL, "TITLE.ANM");
        story_entry = csb_v1_fmtowns_cd_find(&layout, NULL, "STORY.ANM");
        ending_entry = csb_v1_fmtowns_cd_find(&layout, NULL, "ENDING.ANM");
        switch_entry = csb_v1_fmtowns_cd_find(&layout, NULL, "SWITCHTW.EXP");
        utility_entry = csb_v1_fmtowns_cd_find(
            &layout, NULL,
            requested_variant == CSB_V1_VARIANT_FMTOWNS_JA
                ? "UTILJ.EXP" : "UTILE.EXP");
        if (!graphics_entry || !dungeon_entry || graphics_entry->is_directory ||
            dungeon_entry->is_directory || !executable_entry ||
            executable_entry->is_directory || !mini_entry ||
            mini_entry->is_directory ||
            !title_entry || title_entry->is_directory ||
            !story_entry || story_entry->is_directory ||
            !ending_entry || ending_entry->is_directory ||
            !switch_entry || switch_entry->is_directory ||
            !utility_entry || utility_entry->is_directory ||
            !(profile->fmtowns_graphics_bytes =
                  (uint8_t *)malloc(graphics_entry->size)) ||
            !(profile->fmtowns_dungeon_bytes =
                  (uint8_t *)malloc(dungeon_entry->size)) ||
            !(profile->fmtowns_executable_bytes =
                  (uint8_t *)malloc(executable_entry->size)) ||
            !(profile->fmtowns_mini_bytes =
                  (uint8_t *)malloc(mini_entry->size)) ||
            !(profile->fmtowns_title_bytes =
                  (uint8_t *)malloc(title_entry->size)) ||
            !(profile->fmtowns_story_bytes =
                  (uint8_t *)malloc(story_entry->size)) ||
            !(profile->fmtowns_ending_bytes =
                  (uint8_t *)malloc(ending_entry->size)) ||
            !(profile->fmtowns_switch_bytes =
                  (uint8_t *)malloc(switch_entry->size)) ||
            !(profile->fmtowns_utility_bytes =
                  (uint8_t *)malloc(utility_entry->size)) ||
            csb_v1_fmtowns_cd_extract(image, image_size, graphics_entry,
                                      profile->fmtowns_graphics_bytes,
                                      graphics_entry->size) != 0 ||
            csb_v1_fmtowns_cd_extract(image, image_size, dungeon_entry,
                                      profile->fmtowns_dungeon_bytes,
                                      dungeon_entry->size) != 0 ||
            csb_v1_fmtowns_cd_extract(image, image_size, executable_entry,
                                      profile->fmtowns_executable_bytes,
                                      executable_entry->size) != 0 ||
            csb_v1_fmtowns_cd_extract(image, image_size, mini_entry,
                                      profile->fmtowns_mini_bytes,
                                      mini_entry->size) != 0 ||
            csb_v1_fmtowns_cd_extract(image, image_size, title_entry,
                                      profile->fmtowns_title_bytes,
                                      title_entry->size) != 0 ||
            csb_v1_fmtowns_cd_extract(image, image_size, story_entry,
                                      profile->fmtowns_story_bytes,
                                      story_entry->size) != 0 ||
            csb_v1_fmtowns_cd_extract(image, image_size, ending_entry,
                                      profile->fmtowns_ending_bytes,
                                      ending_entry->size) != 0 ||
            csb_v1_fmtowns_cd_extract(image, image_size, switch_entry,
                                      profile->fmtowns_switch_bytes,
                                      switch_entry->size) != 0 ||
            csb_v1_fmtowns_cd_extract(image, image_size, utility_entry,
                                      profile->fmtowns_utility_bytes,
                                      utility_entry->size) != 0) {
            csb_v1_boot_free_fmtowns_media(profile);
            csb_v1_boot_free_fmtowns_archive_image_pc34(
                image, image_size, image_mapped);
            return 0;
        }
        /* ANIMTW.EXP owns the F31 pre-title logo and sound. Reject an
         * incomplete CD rather than skipping the source startup sequence. */
        if (!animtw_entry || animtw_entry->is_directory ||
            animtw_entry->size == 0u || animtw_entry->size > 4000000u ||
            !(profile->fmtowns_animtw_bytes = (uint8_t *)malloc(animtw_entry->size)) ||
            csb_v1_fmtowns_cd_extract(image, image_size, animtw_entry,
                profile->fmtowns_animtw_bytes, animtw_entry->size) != 0) {
            csb_v1_boot_free_fmtowns_media(profile);
            csb_v1_boot_free_fmtowns_archive_image_pc34(
                image, image_size, image_mapped);
            return 0;
        }
        profile->fmtowns_animtw_size = animtw_entry->size;
        profile->fmtowns_graphics_size = graphics_entry->size;
        profile->fmtowns_dungeon_size = dungeon_entry->size;
        profile->fmtowns_executable_size = executable_entry->size;
        profile->fmtowns_mini_size = mini_entry->size;
        profile->fmtowns_title_size = title_entry->size;
        profile->fmtowns_story_size = story_entry->size;
        profile->fmtowns_ending_size = ending_entry->size;
        profile->fmtowns_switch_size = switch_entry->size;
        profile->fmtowns_utility_size = utility_entry->size;
        profile->fmtowns_portrait_count = 0u;
        {
            int file_index;
            for (file_index = 0; file_index < layout.file_count; ++file_index) {
                const CSB_V1_FmtownsCdFile *portrait = &layout.files[file_index];
                if (strcmp(portrait->parent, "PORTRAIT") != 0 ||
                    portrait->is_directory) continue;
                if (profile->fmtowns_portrait_count >= 24u ||
                    portrait->size != CSB_FMTOWNS_PORTRAIT_FILE_SIZE) {
                    csb_v1_boot_free_fmtowns_media(profile);
                    csb_v1_boot_free_fmtowns_archive_image_pc34(
                        image, image_size, image_mapped);
                    return 0;
                }
                {
                    uint16_t index = profile->fmtowns_portrait_count;
                    profile->fmtowns_portrait_bytes[index] =
                        (uint8_t *)malloc(portrait->size);
                    if (!profile->fmtowns_portrait_bytes[index] ||
                        csb_v1_fmtowns_cd_extract(
                            image, image_size, portrait,
                            profile->fmtowns_portrait_bytes[index],
                            portrait->size) != 0) {
                        free(profile->fmtowns_portrait_bytes[index]);
                        profile->fmtowns_portrait_bytes[index] = NULL;
                        csb_v1_boot_free_fmtowns_media(profile);
                        csb_v1_boot_free_fmtowns_archive_image_pc34(
                            image, image_size, image_mapped);
                        return 0;
                    }
                    snprintf(profile->fmtowns_portrait_names[index],
                             sizeof(profile->fmtowns_portrait_names[index]),
                             "%s", portrait->name);
                    profile->fmtowns_portrait_sizes[index] = portrait->size;
                    ++profile->fmtowns_portrait_count;
                }
            }
        }
        if (profile->fmtowns_portrait_count != 24u) {
            csb_v1_boot_free_fmtowns_media(profile);
            csb_v1_boot_free_fmtowns_archive_image_pc34(
                image, image_size, image_mapped);
            return 0;
        }
        snprintf(profile->graphics_path, sizeof(profile->graphics_path),
                 "%s::%s/GRAPHICS.DAT", data_dir, directory);
        snprintf(profile->dungeon_path, sizeof(profile->dungeon_path),
                 "%s::%s/DUNGEON.DAT", data_dir, directory);
        snprintf(profile->graphics_md5, sizeof(profile->graphics_md5), "%s",
                 graphics_md5);
        snprintf(profile->dungeon_md5, sizeof(profile->dungeon_md5), "%s",
                 dungeon_md5);
        profile->graphics_kind = csb_v1_boot_graphics_kind(
            profile->graphics_path);
        profile->variant_id = (CSB_V1_VariantId)requested_variant;
        profile->graphics_verified = 1;
        profile->dungeon_verified = 1;
        profile->assets_verified = 1;
        csb_v1_boot_startup_assets_resolve_pc34(profile);
        csb_v1_boot_free_fmtowns_archive_image_pc34(
            image, image_size, image_mapped);
        return 1;
    }

    directory = requested_variant == CSB_V1_VARIANT_FMTOWNS_JA
        ? "CJDATA" : "CDATA";
    graphics_md5 = requested_variant == CSB_V1_VARIANT_FMTOWNS_JA
        ? "761d6fc588b31aeaaa9caf3725e111b9"
        : "405b757038eea3c263e60f240854d6de";
    dungeon_md5 = requested_variant == CSB_V1_VARIANT_FMTOWNS_JA
        ? "7ca51c17ef8bd542ca5f0273672ec1a5"
        : "83c56cf1b779e7460a55c9299ebeb04b";
    mini_md5 = requested_variant == CSB_V1_VARIANT_FMTOWNS_JA
        ? "dcac9931a5a1f1fd5fbb99ebb89e68d0"
        : "a5a82d0bda4c6ac7d55f63a7b4ca3862";
    executable_name = requested_variant == CSB_V1_VARIANT_FMTOWNS_JA
        ? "CHTWJ.EXP" : "CHTWE.EXP";
    utility_name = requested_variant == CSB_V1_VARIANT_FMTOWNS_JA
        ? "UTILJ.EXP" : "UTILE.EXP";
    /* M12's materialized cache has the selected pair at its root.  A loose
     * original extraction has it below CDATA/CJDATA.  Try both layouts, but
     * admit only the requested hash pair. */
    if (FSP_JoinPath(candidate_root, sizeof(candidate_root), data_dir,
                     "GRAPHICS.DAT") &&
        FSP_JoinPath(dungeon_path, sizeof(dungeon_path), data_dir,
                     "DUNGEON.DAT")) {
        if (asset_file_matches_md5(candidate_root, graphics_md5) &&
            asset_file_matches_md5(dungeon_path, dungeon_md5)) {
            csb_v1_boot_copy(graphics_path, sizeof(graphics_path),
                             candidate_root);
            csb_v1_boot_copy(disc_root, sizeof(disc_root), data_dir);
            if (!FSP_JoinPath(selected_data_directory,
                              sizeof(selected_data_directory), data_dir,
                              directory)) {
                return 0;
            }
        }
    }
    if (!graphics_path[0]) {
        /* M12 preserves the source installation root for a verified loose
         * F31 file. In that layout the selected package is directly below
         * the root as CDATA/CJDATA; its TITLE.ANM and program companions are
         * siblings of those directories. */
        if (FSP_JoinPath(candidate_root, sizeof(candidate_root), data_dir,
                         directory) &&
            FSP_JoinPath(graphics_path, sizeof(graphics_path), candidate_root,
                         "GRAPHICS.DAT") &&
            FSP_JoinPath(dungeon_path, sizeof(dungeon_path), candidate_root,
                         "DUNGEON.DAT") &&
            asset_file_matches_md5(graphics_path, graphics_md5) &&
            asset_file_matches_md5(dungeon_path, dungeon_md5)) {
            csb_v1_boot_copy(disc_root, sizeof(disc_root), data_dir);
            csb_v1_boot_copy(selected_data_directory,
                             sizeof(selected_data_directory), candidate_root);
        }
    }
    if (!graphics_path[0]) {
        if (!FSP_JoinPath(candidate_root, sizeof(candidate_root), data_dir,
                          "fmtowns_iso") ||
            !FSP_JoinPath(candidate_root, sizeof(candidate_root), candidate_root,
                          directory) ||
            !FSP_JoinPath(graphics_path, sizeof(graphics_path), candidate_root,
                          "GRAPHICS.DAT") ||
            !FSP_JoinPath(dungeon_path, sizeof(dungeon_path), candidate_root,
                          "DUNGEON.DAT") ||
            !asset_file_matches_md5(graphics_path, graphics_md5) ||
            !asset_file_matches_md5(dungeon_path, dungeon_md5)) {
            return 0;
        }
        if (!FSP_JoinPath(disc_root, sizeof(disc_root), data_dir,
                          "fmtowns_iso") ||
            !FSP_JoinPath(selected_data_directory,
                          sizeof(selected_data_directory), disc_root,
                          directory)) {
            return 0;
        }
    }
    if (!csb_v1_boot_load_fmtowns_loose_media_pc34(
            profile, disc_root, selected_data_directory, graphics_path,
            dungeon_path, mini_md5, executable_name, utility_name)) {
        return 0;
    }
    csb_v1_boot_copy(profile->graphics_path, sizeof(profile->graphics_path),
                     graphics_path);
    csb_v1_boot_copy(profile->dungeon_path, sizeof(profile->dungeon_path),
                     dungeon_path);
    csb_v1_boot_copy(profile->graphics_md5, sizeof(profile->graphics_md5),
                     graphics_md5);
    csb_v1_boot_copy(profile->dungeon_md5, sizeof(profile->dungeon_md5),
                     dungeon_md5);
    profile->graphics_kind = csb_v1_boot_graphics_kind(graphics_path);
    profile->variant_id = (CSB_V1_VariantId)requested_variant;
    profile->graphics_verified = 1;
    profile->dungeon_verified = 1;
    profile->assets_verified = 1;
    csb_v1_boot_startup_assets_resolve_pc34(profile);
    return 1;
}

static int csb_v1_boot_scan_selected_graphics_pc34(
    CSB_V1_BootProfile *profile, const char *data_dir,
    const char *graphics_path, const char *graphics_md5);

static int csb_v1_boot_has_suffix_pc34(const char *path, const char *suffix)
{
    size_t path_length;
    size_t suffix_length;
    size_t index;
    if (!path || !suffix) return 0;
    path_length = strlen(path);
    suffix_length = strlen(suffix);
    if (suffix_length > path_length) return 0;
    path += path_length - suffix_length;
    for (index = 0; index < suffix_length; ++index) {
        char left = path[index];
        char right = suffix[index];
        if (left >= 'A' && left <= 'Z') left = (char)(left + ('a' - 'A'));
        if (right >= 'A' && right <= 'Z') right = (char)(right + ('a' - 'A'));
        if (left != right) return 0;
    }
    return 1;
}

static int csb_v1_boot_startup_launch_alloc_internal_pc34(
    const char *data_dir,
    const char *utility_search_dir,
    const char *save_path,
    const char *import_dm1_save_path,
    const char *resume_save_path,
    int requested_variant,
    const char *verified_graphics_path,
    const char *verified_graphics_md5,
    CSB_V1_BootStartupLaunch_PC34 *out_launch)
{
    CSB_V1_StartupHostReceipt_PC34 failure_receipt;
    int effective_variant = requested_variant;

    /* A selected file is not necessarily an FM Towns archive: Amiga ZIP
     * packages are also direct, native media.  Only M12's authenticated
     * version selection may request an F31 language branch; guessing from a
     * host file made an explicit Amiga ZIP enter the FM Towns reselector. */

    if (!out_launch) {
        return 0;
    }
    memset(out_launch, 0, sizeof(*out_launch));
    csb_v1_boot_startup_failure_host_receipt_pc34(
        &out_launch->failure_host_receipt,
        "CSB STARTUP FAILED");
    out_launch->profile =
        (CSB_V1_BootProfile *)calloc(1, sizeof(*out_launch->profile));
    if (!out_launch->profile) {
        csb_v1_boot_startup_failure_host_receipt_pc34(
            &out_launch->failure_host_receipt,
            "CSB OOM");
        return 0;
    }
    csb_v1_boot_profile_init(out_launch->profile);
    if (((verified_graphics_path && verified_graphics_path[0] &&
          verified_graphics_md5 && verified_graphics_md5[0] &&
          (effective_variant == CSB_V1_VARIANT_ST20_EN ||
           effective_variant == CSB_V1_VARIANT_ST21_EN ||
           effective_variant == CSB_V1_VARIANT_AMIGA31_EN ||
           effective_variant == CSB_V1_VARIANT_AMIGA31_MULTI ||
           effective_variant == CSB_V1_VARIANT_AMIGA35_EN ||
           effective_variant == CSB_V1_VARIANT_AMIGA35_MULTI))
             ? !csb_v1_boot_scan_selected_graphics_pc34(
                   out_launch->profile, data_dir, verified_graphics_path,
                   verified_graphics_md5)
             : csb_v1_boot_scan_assets(out_launch->profile, data_dir) != 0) &&
        !(effective_variant == CSB_V1_VARIANT_FMTOWNS_EN ||
          effective_variant == CSB_V1_VARIANT_FMTOWNS_JA)) {
        csb_v1_boot_startup_failure_host_receipt_pc34(
            &failure_receipt,
            "CSB ASSETS MISSING");
        csb_v1_boot_startup_launch_cleanup_pc34(out_launch);
        out_launch->failure_host_receipt = failure_receipt;
        return 0;
    }
    /* M12's explicit Japanese switch is needed to distinguish F31J from a
     * shared broad root, but a selected English F31 package has no separate
     * boolean in the launch spec.  Once the scanner has hash-identified its
     * GRAPHICS.DAT/DUNGEON.DAT as F31, retain that native identity rather
     * than treating the flattened selected cache as a generic PC package.
     * This is essential for both direct CLI launch and the start menu: the
     * subsequent reselect binds CHTWE/CHTWJ, TITLE.ANM and MINI.DAT from the
     * same selected source package. */
    if (effective_variant == CSB_V1_VARIANT_UNKNOWN &&
        (out_launch->profile->variant_id == CSB_V1_VARIANT_FMTOWNS_EN ||
         out_launch->profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA)) {
        effective_variant = out_launch->profile->variant_id;
    }
    if (effective_variant == CSB_V1_VARIANT_FMTOWNS_EN ||
        effective_variant == CSB_V1_VARIANT_FMTOWNS_JA) {
        if (!csb_v1_boot_reselect_fmtowns_variant_pc34(
                out_launch->profile, data_dir, effective_variant)) {
            csb_v1_boot_startup_failure_host_receipt_pc34(
                &failure_receipt,
                "CSB SELECTED FM TOWNS VARIANT MISSING");
            csb_v1_boot_startup_launch_cleanup_pc34(out_launch);
            out_launch->failure_host_receipt = failure_receipt;
            return 0;
        }
    }
    if (utility_search_dir && utility_search_dir[0] != '\0') {
        csb_v1_boot_copy(out_launch->profile->utility_search_root,
                         sizeof(out_launch->profile->utility_search_root),
                         utility_search_dir);
    } else {
        csb_v1_boot_copy(out_launch->profile->utility_search_root,
                         sizeof(out_launch->profile->utility_search_root),
                         out_launch->profile->asset_root);
    }
    if (csb_v1_boot_enter_game(out_launch->profile) != 0) {
        csb_v1_boot_startup_failure_host_receipt_pc34(
            &failure_receipt,
            "CSB ENTER GAME FAILED");
        csb_v1_boot_startup_launch_cleanup_pc34(out_launch);
        out_launch->failure_host_receipt = failure_receipt;
        return 0;
    }
    if (!csb_v1_boot_build_startup_launch_receipts_pc34(
            out_launch->profile,
            save_path,
            import_dm1_save_path,
            resume_save_path,
            &out_launch->receipts)) {
        csb_v1_boot_startup_failure_host_receipt_pc34(
            &failure_receipt,
            out_launch->receipts.handoff.status
                ? out_launch->receipts.handoff.status
                : "CSB STARTUP FAILED");
        failure_receipt.status_scope =
            out_launch->receipts.handoff.status_scope
                ? out_launch->receipts.handoff.status_scope
                : "BOOT";
        csb_v1_boot_startup_launch_cleanup_pc34(out_launch);
        out_launch->failure_host_receipt = failure_receipt;
        return 0;
    }
    return 1;
}

int csb_v1_boot_startup_launch_alloc_with_variant_pc34(
    const char *data_dir,
    const char *utility_search_dir,
    const char *save_path,
    const char *import_dm1_save_path,
    const char *resume_save_path,
    int requested_variant,
    CSB_V1_BootStartupLaunch_PC34 *out_launch)
{
    return csb_v1_boot_startup_launch_alloc_internal_pc34(
        data_dir, utility_search_dir, save_path, import_dm1_save_path,
        resume_save_path, requested_variant, NULL, NULL, out_launch);
}

int csb_v1_boot_startup_launch_alloc_with_verified_graphics_pc34(
    const char *data_dir,
    const char *utility_search_dir,
    const char *save_path,
    const char *import_dm1_save_path,
    const char *resume_save_path,
    int requested_variant,
    const char *verified_graphics_path,
    const char *verified_graphics_md5,
    CSB_V1_BootStartupLaunch_PC34 *out_launch)
{
    return csb_v1_boot_startup_launch_alloc_internal_pc34(
        data_dir, utility_search_dir, save_path, import_dm1_save_path,
        resume_save_path, requested_variant, verified_graphics_path,
        verified_graphics_md5, out_launch);
}

int csb_v1_boot_startup_launch_alloc_pc34(
    const char *data_dir,
    const char *utility_search_dir,
    const char *save_path,
    const char *import_dm1_save_path,
    const char *resume_save_path,
    CSB_V1_BootStartupLaunch_PC34 *out_launch)
{
    return csb_v1_boot_startup_launch_alloc_with_variant_pc34(
        data_dir, utility_search_dir, save_path, import_dm1_save_path,
        resume_save_path, CSB_V1_VARIANT_UNKNOWN, out_launch);
}

int csb_v1_boot_startup_launch_detach_runtime_pc34(
    CSB_V1_BootStartupLaunch_PC34 *launch,
    CSB_V1_BootStartupRuntimeReceipt_PC34 *out_receipt)
{
    if (!out_receipt) {
        return 0;
    }
    memset(out_receipt, 0, sizeof(*out_receipt));
    if (!launch || !launch->profile) {
        return 0;
    }
    csb_v1_boot_startup_assets_resolve_pc34(launch->profile);
    out_receipt->startup_asset_gate_valid =
        csb_v1_boot_startup_runtime_asset_gate_from_launch_receipts_pc34(
            launch->profile, &launch->receipts,
            &out_receipt->startup_asset_gate);
    if (!out_receipt->startup_asset_gate_valid) {
        return 0;
    }
    out_receipt->profile = launch->profile;
    out_receipt->receipts = launch->receipts;
    snprintf(out_receipt->boot_asset_md5,
             sizeof(out_receipt->boot_asset_md5),
             "%s",
             launch->profile->graphics_md5);
    snprintf(out_receipt->title,
             sizeof(out_receipt->title),
             "CHAOS STRIKES BACK");
    snprintf(out_receipt->source_id,
             sizeof(out_receipt->source_id),
             "csb");
    out_receipt->bind_graphics_to_runtime_asset_loader =
        launch->profile->graphics_path[0] != '\0';
    out_receipt->load_original_font_from_graphics =
        out_receipt->bind_graphics_to_runtime_asset_loader;
    out_receipt->real_asset_receipt_valid =
        csb_v1_startup_real_receipt_from_profile_fields(
            launch->profile->asset_root,
            launch->profile->graphics_path,
            launch->profile->dungeon_path,
            launch->profile->graphics_md5,
            launch->profile->dungeon_md5,
            0u,
            0u,
            launch->profile->variant_id,
            launch->profile->graphics_kind,
            4,
            launch->profile->assets_verified,
            launch->profile->graphics_verified,
            launch->profile->dungeon_verified,
            &out_receipt->real_asset_receipt);
    snprintf(out_receipt->graphics_path,
             sizeof(out_receipt->graphics_path),
             "%s",
             launch->profile->graphics_path);
    snprintf(out_receipt->dungeon_path,
             sizeof(out_receipt->dungeon_path),
             "%s",
             launch->profile->dungeon_path[0]
                 ? launch->profile->dungeon_path
                 : "DUNGEON.DAT");
    launch->profile = NULL;
    return 1;
}

static int csb_v1_boot_startup_host_facts_from_runtime_state_pc34(
    CSB_V1_StartupHostFacts_PC34 *facts,
    int title_active,
    int title_frame,
    int title_source_step,
    int entrance_active,
    int entrance_source_step,
    int entrance_dismissed,
    int credits_active,
    int credits_remaining_ticks,
    int opening_active,
    int opening_delay_ticks,
    int opening_step,
    int pending_command,
    int entrance_frame,
    int utility_overlay_active,
    int utility_selected_action_index,
    int utility_imported_champion_count,
    int utility_preview_active,
    const char *utility_prompt,
    int resume_available,
    const char *resume_path,
    const CSB_V1_BootProfile *boot_profile)
{
    return csb_v1_startup_host_facts_from_runtime_state_pc34(
        facts,
        title_active,
        title_frame,
        title_source_step,
        entrance_active,
        entrance_source_step,
        entrance_dismissed,
        credits_active,
        credits_remaining_ticks,
        opening_active,
        opening_delay_ticks,
        opening_step,
        pending_command,
        entrance_frame,
        utility_overlay_active,
        utility_selected_action_index,
        utility_imported_champion_count,
        utility_preview_active,
        utility_prompt,
        resume_available,
        resume_path,
        boot_profile);
}

static int csb_v1_boot_startup_runtime_facts_pc34(
    CSB_V1_StartupHostFacts_PC34 *facts,
    int title_active,
    int title_frame,
    int title_source_step,
    int entrance_active,
    int entrance_source_step,
    int entrance_dismissed,
    int credits_active,
    int credits_remaining_ticks,
    int opening_active,
    int opening_delay_ticks,
    int opening_step,
    int pending_command,
    int entrance_frame,
    int utility_overlay_active,
    int utility_selected_action_index,
    int utility_imported_champion_count,
    int utility_preview_active,
    const char *utility_prompt,
    int resume_available,
    const char *resume_path,
    const CSB_V1_BootProfile *boot_profile)
{
    return csb_v1_boot_startup_host_facts_from_runtime_state_pc34(
        facts,
        title_active,
        title_frame,
        title_source_step,
        entrance_active,
        entrance_source_step,
        entrance_dismissed,
        credits_active,
        credits_remaining_ticks,
        opening_active,
        opening_delay_ticks,
        opening_step,
        pending_command,
        entrance_frame,
        utility_overlay_active,
        utility_selected_action_index,
        utility_imported_champion_count,
        utility_preview_active,
        utility_prompt,
        resume_available,
        resume_path,
        boot_profile);
}

static int csb_v1_boot_startup_facts_from_snapshot_pc34(
    CSB_V1_StartupHostFacts_PC34 *facts,
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot)
{
    if (!snapshot) {
        csb_v1_startup_host_facts_init_pc34(facts);
        return 0;
    }
    return csb_v1_boot_startup_runtime_facts_pc34(
        facts,
        snapshot->title_active,
        snapshot->title_frame,
        snapshot->title_source_step,
        snapshot->entrance_active,
        snapshot->entrance_source_step,
        snapshot->entrance_dismissed,
        snapshot->credits_active,
        snapshot->credits_remaining_ticks,
        snapshot->opening_active,
        snapshot->opening_delay_ticks,
        snapshot->opening_step,
        snapshot->pending_command,
        snapshot->entrance_frame,
        snapshot->utility_overlay_active,
        snapshot->utility_selected_action_index,
        snapshot->utility_imported_champion_count,
        snapshot->utility_preview_active,
        snapshot->utility_prompt,
        snapshot->resume_available,
        snapshot->resume_path,
        snapshot->boot_profile);
}

int csb_v1_boot_startup_advance_idle_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    CSB_V1_StartupIdleReceipt_PC34 *out_receipt)
{
    CSB_V1_StartupHostFacts_PC34 facts;

    if (!csb_v1_boot_startup_facts_from_snapshot_pc34(&facts, snapshot)) {
        csb_v1_startup_idle_receipt_init_pc34(out_receipt);
        return 0;
    }
    return csb_v1_startup_advance_idle_from_host_facts_with_receipt_pc34(
        &facts,
        out_receipt);
}

void csb_v1_boot_startup_door_runtime_receipt_init_pc34(
    CSB_V1_BootStartupDoorRuntimeReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    receipt->route = CSB_V1_BOOT_STARTUP_DOOR_RUNTIME_ROUTE_NONE_PC34;
    csb_v1_startup_idle_receipt_init_pc34(&receipt->idle);
    csb_v1_runtime_m11_mirror_receipt_init_pc34(&receipt->runtime_mirror);
}

static int csb_v1_boot_startup_terminal_hud_matches_profile_pc34(
    const CSB_V1_BootProfile *profile,
    const CSB_V1_StartupRuntimeAssetSession_PC34 *session)
{
    const CSB_V1_StartupRuntimeSurface_PC34 *inventory;
    const CSB_V1_StartupRuntimeSurface_PC34 *resurrect;

    if (!profile || !session || !profile->assets_verified ||
        !profile->graphics_verified || !profile->dungeon_verified ||
        !profile->graphics_path[0] || !session->valid ||
        !session->real_asset_matched || !session->full_startup_ready ||
        !session->rejects_legacy_wrappers ||
        !session->playback.no_fallback_routes ||
        session->playback.stage != CSB_V1_STARTUP_PLAYBACK_STAGE_ENTRANCE_PC34 ||
        !session->playback.entrance_complete ||
        session->generation == 0u ||
        !session->surfaces.valid || !session->surfaces.hud_surfaces_ready ||
        !session->hud_assets_bound || !session->hud_inventory_binding.verified ||
        session->hud_inventory_binding.graphic_index != 17u ||
        strcmp(session->hud_inventory_binding.path, profile->graphics_path) != 0) {
        return 0;
    }
    if (session->hud_inventory_binding.source !=
            CSB_V1_STARTUP_ASSET_SOURCE_GRAPHICS_DAT_PC34 &&
        session->hud_inventory_binding.source !=
            CSB_V1_STARTUP_ASSET_SOURCE_CSBGRAPHICS_DAT_PC34) {
        return 0;
    }
    if (session->hud_resurrect_binding.verified) {
        if (session->hud_resurrect_binding.graphic_index != 40u ||
            strcmp(session->hud_resurrect_binding.path,
                   profile->graphics_path) != 0 ||
            (session->hud_resurrect_binding.source !=
                 CSB_V1_STARTUP_ASSET_SOURCE_GRAPHICS_DAT_PC34 &&
             session->hud_resurrect_binding.source !=
                 CSB_V1_STARTUP_ASSET_SOURCE_CSBGRAPHICS_DAT_PC34)) {
            return 0;
        }
    } else if (session->hud_inventory_binding.source !=
                   CSB_V1_STARTUP_ASSET_SOURCE_CSBGRAPHICS_DAT_PC34) {
        return 0;
    }

    /* ReDMCSB ENTRANCE.C F0806/F0807 reaches the dungeon only after the
     * complete C001 title sequence and C004/C002/C003 opening package have
     * run. The terminal handoff is therefore not allowed to validate C017/C040
     * in isolation; otherwise a stale title phase or swapped door strip can
     * open the runtime HUD through an old wrapper path. */
    if (!csb_v1_startup_session_title_handoff_complete_pc34(session) ||
        !session->surfaces.valid || !session->surfaces.hud_surfaces_ready ||
        !csb_v1_startup_session_full_surface_contract_pc34(session)) {
        return 0;
    }

    inventory = &session->surfaces.surfaces[
        CSB_V1_STARTUP_RUNTIME_SURFACE_HUD_INVENTORY_PC34];
    resurrect = &session->surfaces.surfaces[
        CSB_V1_STARTUP_RUNTIME_SURFACE_HUD_RESURRECT_PC34];
    if (!inventory->valid || !inventory->pixels ||
        inventory->source_asset_id != 17 ||
        inventory->width != CSB_V1_STARTUP_HUD_INVENTORY_WIDTH_PC34 ||
        inventory->height != CSB_V1_STARTUP_HUD_INVENTORY_HEIGHT_PC34 ||
        inventory->transparent_color != -1) {
        return 0;
    }
    if (resurrect->valid && resurrect->pixels && resurrect->height > 0) {
        return resurrect->source_asset_id == 40 &&
            resurrect->width == CSB_V1_STARTUP_HUD_RESURRECT_WIDTH_PC34 &&
            resurrect->height == CSB_V1_STARTUP_HUD_RESURRECT_HEIGHT_PC34 &&
            resurrect->transparent_color ==
                CSB_V1_STARTUP_HUD_RESURRECT_TRANSPARENT_COLOR_PC34;
    }
    return session->hud_inventory_binding.source ==
        CSB_V1_STARTUP_ASSET_SOURCE_CSBGRAPHICS_DAT_PC34;
}

int csb_v1_boot_startup_door_runtime_handoff_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    CSB_V1_StartupRuntimeAssetSession_PC34 *session,
    CSB_V1_BootStartupDoorRuntimeReceipt_PC34 *out_receipt)
{
    const CSB_V1_BootProfile *profile;

    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_door_runtime_receipt_init_pc34(out_receipt);
    if (!snapshot || !session || !snapshot->boot_profile) {
        return 0;
    }

    /* M11 consumes the idle receipt before requesting the F0806 handoff.
     * Once that source receipt has dismissed entrance, advancing the opening
     * state a second time would turn the terminal step back into an ordinary
     * no-op frame. Treat the source-owned dismissal as the terminal proof. */
    if (snapshot->entrance_dismissed) {
        out_receipt->idle.finish_receipt_valid = 1;
        out_receipt->idle.finish_receipt.entrance_dismissed = 1;
    } else if (!csb_v1_boot_startup_advance_idle_from_snapshot_pc34(
                   snapshot, &out_receipt->idle)) {
        return 0;
    }

    out_receipt->valid = 1;
    if (!out_receipt->idle.finish_receipt_valid) {
        out_receipt->route =
            CSB_V1_BOOT_STARTUP_DOOR_RUNTIME_ROUTE_OPENING_PC34;
        out_receipt->status_scope = "BOOT";
        out_receipt->status = "CSB DOORS";
        return 1;
    }

    profile = snapshot->boot_profile;
    out_receipt->door_opening_finished = 1;
    if (!session->playback.entrance_complete &&
        !csb_v1_boot_startup_playback_complete_entrance_pc34(session)) {
        out_receipt->route =
            CSB_V1_BOOT_STARTUP_DOOR_RUNTIME_ROUTE_RUNTIME_BLOCKED_PC34;
        out_receipt->status_scope = "BOOT";
        out_receipt->status = "CSB ENTRANCE INCOMPLETE";
        return 1;
    }
    /* ReDMCSB ENTRANCE.C F0806 lines 857-889 and CSBWin CSBCode.cpp
     * lines 9515-9535 only return from the entrance after the door action.
     * C017/C040 must remain bound to the verified GRAPHICS.DAT that supplied
     * this boot profile. Build the live dungeon/HUD mirror before changing
     * the media owner so a swapped session or failed mirror cannot expose a
     * HUD with stale entrance state. */
    if (!csb_v1_boot_startup_terminal_hud_matches_profile_pc34(
            profile, session) ||
        !csb_v1_runtime_m11_mirror_receipt_from_profile_pc34(
            &profile->runtime, &out_receipt->runtime_mirror) ||
        !out_receipt->runtime_mirror.valid ||
        !out_receipt->runtime_mirror.view.level_loaded) {
        out_receipt->route =
            CSB_V1_BOOT_STARTUP_DOOR_RUNTIME_ROUTE_RUNTIME_BLOCKED_PC34;
        out_receipt->status_scope = "BOOT";
        out_receipt->status = "CSB RUNTIME BLOCKED";
        return 1;
    }
    out_receipt->runtime_view_ready = 1;

    if (!csb_v1_boot_startup_playback_enter_hud_pc34(session)) {
        out_receipt->route =
            CSB_V1_BOOT_STARTUP_DOOR_RUNTIME_ROUTE_RUNTIME_BLOCKED_PC34;
        out_receipt->status_scope = "BOOT";
        out_receipt->status = "CSB HUD BLOCKED";
        return 1;
    }
    out_receipt->hud_session_ready = 1;
    out_receipt->route = CSB_V1_BOOT_STARTUP_DOOR_RUNTIME_ROUTE_HUD_READY_PC34;
    out_receipt->status_scope = out_receipt->idle.host_receipt.status_scope;
    out_receipt->status = out_receipt->idle.host_receipt.status;
    return 1;
}

int csb_v1_boot_startup_entrance_accepts_input_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot)
{
    CSB_V1_StartupHostFacts_PC34 facts;

    if (!csb_v1_boot_startup_facts_from_snapshot_pc34(&facts, snapshot)) {
        return 0;
    }
    return csb_v1_startup_entrance_accepts_input_from_host_facts_pc34(
        &facts);
}

int csb_v1_boot_startup_presentation_receipt_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    char *out_phase,
    int out_phase_size,
    int *out_startup_active,
    int *out_startup_frame,
    char *out_animation,
    int out_animation_size,
    int *out_animation_active,
    int *out_title_frame,
    int *out_title_frame_max,
    int *out_title_ready)
{
    CSB_V1_StartupPresentationReceipt_PC34 receipt;

    if (!csb_v1_boot_startup_presentation_state_receipt_from_snapshot_pc34(
            snapshot,
            &receipt)) {
        return 0;
    }
    if (out_phase && out_phase_size > 0) {
        snprintf(out_phase, (size_t)out_phase_size, "%s", receipt.phase);
    }
    if (out_startup_active) {
        *out_startup_active = receipt.startup_active;
    }
    if (out_startup_frame) {
        *out_startup_frame = receipt.startup_frame;
    }
    if (out_animation && out_animation_size > 0) {
        snprintf(out_animation, (size_t)out_animation_size, "%s",
                 receipt.animation);
    }
    if (out_animation_active) {
        *out_animation_active = receipt.animation_active;
    }
    if (out_title_frame) {
        *out_title_frame = receipt.title_frame;
    }
    if (out_title_frame_max) {
        *out_title_frame_max = receipt.title_frame_max;
    }
    if (out_title_ready) {
        *out_title_ready = receipt.title_ready;
    }
    return 1;
}

int csb_v1_boot_startup_presentation_state_receipt_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    CSB_V1_StartupPresentationReceipt_PC34 *out_receipt)
{
    CSB_V1_StartupHostFacts_PC34 facts;

    if (!out_receipt) {
        return 0;
    }
    csb_v1_startup_presentation_receipt_init_pc34(out_receipt);
    if (!csb_v1_boot_startup_facts_from_snapshot_pc34(&facts, snapshot)) {
        return 0;
    }
    return csb_v1_startup_presentation_receipt_from_host_facts_pc34(
        &facts,
        out_receipt);
}

static int csb_v1_boot_startup_presentation_route_receipt_from_facts_pc34(
    const CSB_V1_StartupHostFacts_PC34 *facts,
    CSB_V1_BootStartupPresentationRouteReceipt_PC34 *out_receipt)
{
    CSB_V1_StartupPresentationReceipt_PC34 presentation;

    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_presentation_route_receipt_init_pc34(out_receipt);
    if (!facts ||
        !csb_v1_startup_presentation_receipt_from_host_facts_pc34(facts,
                                                                  &presentation)) {
        return 0;
    }
    csb_v1_boot_startup_route_from_presentation_pc34(&presentation,
                                                     facts,
                                                     out_receipt);
    /* ReDMCSB ENTRANCE.C F0441/F0806 lines 850-883 keeps input waiting
     * inside the entrance loop; CSBWin/Viewport.cpp mirrors CSB HUD/menu
     * ownership in the CSB view layer.  Export the utility render plan in
     * the same route receipt so M11 does not rebuild startup menu state. */
    if (out_receipt->route ==
            CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_CLOSED_PC34 &&
        facts->utility_overlay_active &&
        csb_v1_runtime_util_render_plan_from_boot_profile_facts_pc34(
            facts->utility_selected_action_index,
            facts->utility_imported_champion_count,
            facts->boot_profile,
            facts->utility_prompt,
            facts->utility_preview_active,
            &out_receipt->utility_plan)) {
        out_receipt->utility_plan_valid = 1;
        out_receipt->draw_utility_panel = 1;
        out_receipt->hud_menu_state.valid = 1;
        out_receipt->hud_menu_state.kind =
            CSB_V1_BOOT_STARTUP_HUD_MENU_UTILITY_PC34;
        out_receipt->hud_menu_state.utility_selected_action_index =
            facts->utility_selected_action_index;
        out_receipt->hud_menu_state.utility_preview_active =
            facts->utility_preview_active ? 1 : 0;
        out_receipt->hud_menu_state.utility_menu_row_count =
            out_receipt->utility_plan.menu_row_count;
        out_receipt->hud_menu_state.option_count =
            out_receipt->utility_plan.menu_row_count;
        snprintf(out_receipt->hud_menu_state.prompt,
                 sizeof(out_receipt->hud_menu_state.prompt),
                 "%s",
                 out_receipt->utility_plan.has_prompt_row
                     ? out_receipt->utility_plan.prompt_row.text
                     : "");
    }
    return out_receipt->valid;
}

int csb_v1_boot_startup_presentation_route_receipt_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    CSB_V1_BootStartupPresentationRouteReceipt_PC34 *out_receipt)
{
    CSB_V1_StartupHostFacts_PC34 facts;

    if (!csb_v1_boot_startup_facts_from_snapshot_pc34(&facts, snapshot)) {
        if (out_receipt) {
            csb_v1_boot_startup_presentation_route_receipt_init_pc34(
                out_receipt);
        }
        return 0;
    }
    return csb_v1_boot_startup_presentation_route_receipt_from_facts_pc34(
        &facts,
        out_receipt);
}

void csb_v1_boot_startup_render_view_receipt_init_pc34(
    CSB_V1_BootStartupRenderViewReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    csb_v1_boot_startup_presentation_route_receipt_init_pc34(
        &receipt->route_receipt);
}

void csb_v1_boot_startup_host_decision_receipt_init_pc34(
    CSB_V1_BootStartupHostDecisionReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    receipt->utility_selected_action_index = -1;
    receipt->entrance_command_id =
        CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34;
    receipt->pre_render_route =
        CSB_V1_BOOT_STARTUP_RENDER_ROUTE_NONE_PC34;
    receipt->post_render_route =
        CSB_V1_BOOT_STARTUP_RENDER_ROUTE_NONE_PC34;
}

void csb_v1_boot_startup_hud_menu_draw_receipt_init_pc34(
    CSB_V1_BootStartupHudMenuDrawReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    receipt->kind = CSB_V1_BOOT_STARTUP_HUD_MENU_NONE_PC34;
    receipt->route = CSB_V1_BOOT_STARTUP_RENDER_ROUTE_NONE_PC34;
    receipt->selected_command_id =
        CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34;
    receipt->selected_utility_action_index = -1;
    csb_v1_boot_startup_host_decision_receipt_init_pc34(
        &receipt->host_decision);
}

void csb_v1_boot_startup_input_render_receipt_init_pc34(
    CSB_V1_BootStartupInputRenderReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    csb_v1_boot_startup_action_receipt_init_pc34(&receipt->action);
    csb_v1_boot_startup_host_decision_receipt_init_pc34(
        &receipt->host_decision);
    csb_v1_boot_startup_readiness_receipt_init_pc34(
        &receipt->pre_input_readiness);
    csb_v1_boot_startup_readiness_receipt_init_pc34(
        &receipt->post_input_readiness);
    csb_v1_boot_startup_hud_menu_draw_receipt_init_pc34(
        &receipt->hud_menu_draw);
}

void csb_v1_boot_startup_input_gate_receipt_init_pc34(
    CSB_V1_BootStartupInputGateReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    csb_v1_boot_startup_readiness_receipt_init_pc34(&receipt->readiness);
    csb_v1_boot_startup_input_render_receipt_init_pc34(
        &receipt->input_render);
}

void csb_v1_boot_startup_capture_receipt_init_pc34(
    CSB_V1_BootStartupCaptureReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    csb_v1_boot_startup_presentation_route_receipt_init_pc34(
        &receipt->route);
    csb_v1_boot_startup_render_view_receipt_init_pc34(
        &receipt->render_view);
    csb_v1_boot_startup_readiness_receipt_init_pc34(
        &receipt->readiness);
    csb_v1_boot_startup_hud_menu_draw_receipt_init_pc34(
        &receipt->hud_menu_draw);
    csb_v1_startup_real_receipt_init(&receipt->real_asset_receipt);
    receipt->render_route = CSB_V1_BOOT_STARTUP_RENDER_ROUTE_NONE_PC34;
    receipt->hud_menu_kind = CSB_V1_BOOT_STARTUP_HUD_MENU_NONE_PC34;
    receipt->selected_command_id =
        CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34;
    receipt->selected_utility_action_index = -1;
}

void csb_v1_boot_startup_packaged_capture_proof_init_pc34(
    CSB_V1_BootStartupPackagedCaptureProof_PC34 *proof)
{
    if (!proof) {
        return;
    }
    memset(proof, 0, sizeof(*proof));
    proof->route = CSB_V1_BOOT_STARTUP_RENDER_ROUTE_NONE_PC34;
    proof->hud_menu_kind = CSB_V1_BOOT_STARTUP_HUD_MENU_NONE_PC34;
    proof->selected_command_id =
        CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34;
    proof->selected_utility_action_index = -1;
    proof->source_evidence =
        "ReDMCSB TITLE.C F0437 lines 424-463; "
        "ENTRANCE.C F0441/F0806 lines 850-883";
}

void csb_v1_boot_startup_visual_sequence_capture_receipt_init_pc34(
    CSB_V1_BootStartupVisualSequenceCaptureReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    receipt->source_evidence =
        "ReDMCSB TITLE.C F0437 lines 424-463; "
        "ENTRANCE.C F0441/F0806 lines 850-883; "
        "ENTRANCE.C F0438/F0807 door-opening frames";
}

void csb_v1_boot_startup_runtime_visual_capture_receipt_init_pc34(
    CSB_V1_BootStartupRuntimeVisualCaptureReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    csb_v1_boot_startup_visual_sequence_capture_receipt_init_pc34(
        &receipt->visual_sequence);
    receipt->source_evidence =
        "ReDMCSB TITLE.C F0437 lines 424-463; "
        "ENTRANCE.C F0441/F0806 lines 850-883; "
        "ENTRANCE.C F0438/F0807 door-opening frames; "
        "CSBWin Viewport startup/HUD ownership";
}

void csb_v1_boot_startup_runtime_route_hardening_receipt_init_pc34(
    CSB_V1_BootStartupRuntimeRouteHardeningReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    receipt->source_evidence =
        "ReDMCSB TITLE.C F0437 lines 424-463; "
        "ENTRANCE.C F0441/F0806 lines 850-883; "
        "ENTRANCE.C F0438/F0807 door-opening frames; "
        "CSBWin Viewport startup/HUD ownership";
}

void csb_v1_boot_startup_runtime_host_capture_gate_receipt_init_pc34(
    CSB_V1_BootStartupRuntimeHostCaptureGateReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    csb_v1_boot_startup_runtime_visual_capture_receipt_init_pc34(
        &receipt->runtime_visual);
    csb_v1_boot_startup_runtime_route_hardening_receipt_init_pc34(
        &receipt->title_route_hardening);
    csb_v1_boot_startup_runtime_route_hardening_receipt_init_pc34(
        &receipt->closed_door_route_hardening);
    csb_v1_boot_startup_runtime_route_hardening_receipt_init_pc34(
        &receipt->utility_route_hardening);
    csb_v1_boot_startup_runtime_route_hardening_receipt_init_pc34(
        &receipt->door_opening_route_hardening);
    receipt->source_evidence =
        "ReDMCSB TITLE.C F0437 lines 424-463; "
        "ENTRANCE.C F0441/F0806 lines 850-883; "
        "ENTRANCE.C F0438/F0807 door-opening frames; "
        "CSBWin startup host loop keeps title/HUD/opening on one route";
}

void csb_v1_boot_startup_readiness_receipt_init_pc34(
    CSB_V1_BootStartupReadinessReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    receipt->route = CSB_V1_BOOT_STARTUP_RENDER_ROUTE_NONE_PC34;
    receipt->hud_menu_kind = CSB_V1_BOOT_STARTUP_HUD_MENU_NONE_PC34;
    receipt->selected_command_id =
        CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34;
    receipt->selected_utility_action_index = -1;
    snprintf(receipt->animation, sizeof(receipt->animation), "%s", "none");
}

static int csb_v1_boot_startup_render_view_receipt_from_route_pc34(
    const CSB_V1_BootStartupPresentationRouteReceipt_PC34 *route,
    CSB_V1_BootStartupRenderViewReceipt_PC34 *out_receipt)
{
    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_render_view_receipt_init_pc34(out_receipt);
    if (!route || !route->valid) {
        return 0;
    }

    out_receipt->valid = route->valid;
    out_receipt->route_receipt = *route;
    out_receipt->render_plan = route->presentation.render_plan;
    out_receipt->render_plan_valid = route->presentation.valid;
    out_receipt->boot_executor_route =
        route->draw_title || route->draw_surface || route->draw_closed_doors ||
                route->draw_opening_frame || route->draw_fallback_text ||
                route->draw_utility_panel
            ? 1
            : 0;
    /* ReDMCSB TITLE.C F0437 lines 424-463 is the post-FTL CSB title
     * transaction; ENTRANCE.C F0441/F0806 lines 409-447 and 850-883 own the
     * closed-door wait/menu; F0438/F0807 owns door-opening frames.
     * CSBWin/Viewport.cpp keeps those HUD/menu surfaces under the CSB view.
     * This view receipt lets M11 consume one CSB-owned render/HUD route
     * instead of rebuilding title, door, and utility fallback gates. */
    out_receipt->title_after_swoosh_route =
        route->route == CSB_V1_BOOT_STARTUP_RENDER_ROUTE_TITLE_PC34 &&
                route->draw_title &&
                strcmp(route->presentation.animation, "csb-title") == 0
            ? 1
            : 0;
    if (out_receipt->title_after_swoosh_route) {
        out_receipt->title_stage = route->presentation.render_plan.title_stage;
        out_receipt->title_source_step =
            route->presentation.render_plan.title_source_step;
        out_receipt->title_frame = route->presentation.title_frame;
        out_receipt->title_frame_max = route->presentation.title_frame_max;
        if (out_receipt->title_stage ==
                   CSB_V1_STARTUP_STAGE_TITLE_STRIKES_BACK_PC34) {
            out_receipt->title_stage =
                CSB_V1_STARTUP_STAGE_TITLE_STRIKES_BACK_PC34;
            out_receipt->render_plan.title_stage =
                CSB_V1_STARTUP_STAGE_TITLE_STRIKES_BACK_PC34;
            out_receipt->render_plan.title_source_x = 0;
            out_receipt->render_plan.title_source_y = 80;
            out_receipt->render_plan.title_source_w = 320;
            out_receipt->render_plan.title_source_h = 57;
            out_receipt->render_plan.title_dest_x = 0;
            out_receipt->render_plan.title_dest_y = 118;
            out_receipt->render_plan.title_dest_w = 320;
            out_receipt->render_plan.title_dest_h = 57;
            out_receipt->render_plan.title_blit_kind =
                CSB_V1_STARTUP_TITLE_BLIT_REGION_PC34;
            out_receipt->render_plan.title_transparent_color = 0;
        }
        if (!csb_v1_boot_startup_title_capture_plan_admit_pc34(
                &out_receipt->render_plan, out_receipt->title_frame)) {
            csb_v1_boot_startup_render_view_receipt_init_pc34(out_receipt);
            return 0;
        }
        if (out_receipt->render_plan.asset_command_count > 0 &&
            out_receipt->render_plan.asset_commands[0].kind ==
                CSB_V1_STARTUP_ASSET_TITLE_SCALED_REGION_PC34) {
            out_receipt->render_plan.asset_commands[0].source_x =
                out_receipt->render_plan.title_source_x;
            out_receipt->render_plan.asset_commands[0].source_y =
                out_receipt->render_plan.title_source_y;
            out_receipt->render_plan.asset_commands[0].source_w =
                out_receipt->render_plan.title_source_w;
            out_receipt->render_plan.asset_commands[0].source_h =
                out_receipt->render_plan.title_source_h;
            out_receipt->render_plan.asset_commands[0].dest_x =
                out_receipt->render_plan.title_dest_x;
            out_receipt->render_plan.asset_commands[0].dest_y =
                out_receipt->render_plan.title_dest_y;
            out_receipt->render_plan.asset_commands[0].dest_w =
                out_receipt->render_plan.title_dest_w;
            out_receipt->render_plan.asset_commands[0].dest_h =
                out_receipt->render_plan.title_dest_h;
        }
        /* ReDMCSB TITLE.C F0437 lines 424-463 draws CM58 PRESENTS for 60
         * ticks, animates 20 PC-path CM59 CHAOS frames through source steps
         * 2..21, holds CHAOS with F0022_MAIN_Delay(20), then blits C426
         * STRIKES BACK and holds it with F0022_MAIN_Delay(2).
         * CSBWin/Viewport.cpp keeps the active
         * title/HUD surface as view-owned state. Publish the exact stage and
         * source/destination route here so M11 does not derive
         * PRESENTS/CHAOS/STRIKES from frame math. */
        out_receipt->title_presents_visible =
            out_receipt->title_stage ==
                    CSB_V1_STARTUP_STAGE_TITLE_PRESENTS_PC34
                ? 1
                : 0;
        out_receipt->title_chaos_visible =
            out_receipt->title_stage ==
                    CSB_V1_STARTUP_STAGE_TITLE_CHAOS_ZOOM_PC34
                ? 1
                : 0;
        out_receipt->title_strikes_back_visible =
            out_receipt->title_stage ==
                    CSB_V1_STARTUP_STAGE_TITLE_STRIKES_BACK_PC34
                ? 1
                : 0;
        if (out_receipt->title_presents_visible) {
            out_receipt->title_phase_tick = out_receipt->title_frame;
            out_receipt->title_phase_tick_count =
                csb_v1_startup_title_presents_ticks_pc34();
        } else if (out_receipt->title_chaos_visible) {
            const int chaos_frame =
                out_receipt->title_frame -
                csb_v1_startup_title_presents_ticks_pc34();
            const int zoom_ticks =
                csb_v1_startup_title_chaos_zoom_ticks_pc34();
            const int hold_source_step =
                (int)csb_v1_startup_title_source_step_for_frame_pc34(
                    csb_v1_startup_title_presents_ticks_pc34() +
                    csb_v1_startup_title_chaos_zoom_ticks_pc34() - 1);
            out_receipt->title_chaos_zoom_visible =
                out_receipt->title_source_step < hold_source_step ? 1 : 0;
            out_receipt->title_chaos_hold_visible =
                out_receipt->title_source_step >= hold_source_step ? 1 : 0;
            out_receipt->title_phase_tick =
                out_receipt->title_chaos_zoom_visible
                    ? chaos_frame
                    : out_receipt->title_source_step - hold_source_step;
            out_receipt->title_phase_tick_count =
                out_receipt->title_chaos_zoom_visible
                    ? zoom_ticks
                    : csb_v1_startup_title_chaos_hold_ticks_pc34();
        } else if (out_receipt->title_strikes_back_visible) {
            const int strikes_source_step =
                (int)csb_v1_startup_title_source_step_for_frame_pc34(
                    csb_v1_startup_title_presents_ticks_pc34() +
                    csb_v1_startup_title_chaos_zoom_ticks_pc34());
            out_receipt->title_phase_tick =
                out_receipt->title_source_step - strikes_source_step;
            out_receipt->title_phase_tick_count =
                csb_v1_startup_title_strikes_back_ticks_pc34();
        }
        out_receipt->title_render_command_count =
            route->presentation.render_plan.render_command_count;
        out_receipt->title_blit_kind =
            out_receipt->render_plan.title_blit_kind;
        out_receipt->title_transparent_color =
            out_receipt->render_plan.title_transparent_color;
        out_receipt->title_special_palette =
            out_receipt->render_plan.title_special_palette;
        out_receipt->title_source_x =
            out_receipt->render_plan.title_source_x;
        out_receipt->title_source_y =
            out_receipt->render_plan.title_source_y;
        out_receipt->title_source_w =
            out_receipt->render_plan.title_source_w;
        out_receipt->title_source_h =
            out_receipt->render_plan.title_source_h;
        out_receipt->title_dest_x =
            out_receipt->render_plan.title_dest_x;
        out_receipt->title_dest_y =
            out_receipt->render_plan.title_dest_y;
        out_receipt->title_dest_w =
            out_receipt->render_plan.title_dest_w;
        out_receipt->title_dest_h =
            out_receipt->render_plan.title_dest_h;
    }
    out_receipt->closed_door_menu_route =
        route->route == CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_CLOSED_PC34 &&
                route->draw_closed_doors && route->hud_menu_visible
            ? 1
            : 0;
    if (out_receipt->closed_door_menu_route) {
        out_receipt->closed_door_render_command_count =
            route->presentation.render_plan.render_command_count;
        out_receipt->closed_door_asset_command_count =
            route->presentation.render_plan.asset_command_count;
        out_receipt->closed_door_menu_option_count =
            route->hud_menu_state.option_count;
        out_receipt->closed_door_selected_command_id =
            route->hud_menu_state.selected_command_id;
        out_receipt->closed_door_resume_enabled =
            route->hud_menu_state.resume_enabled;
        out_receipt->closed_door_resume_available =
            route->hud_menu_state.resume_available;
        out_receipt->closed_door_resume_option_visible =
            route->hud_menu_state.resume_option_visible;
        out_receipt->closed_door_resume_option_selected =
            route->hud_menu_state.resume_option_selected;
        snprintf(out_receipt->closed_door_prompt,
                 sizeof(out_receipt->closed_door_prompt),
                 "%s",
                 route->hud_menu_state.prompt);
    }
    out_receipt->utility_menu_route =
        route->route == CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_CLOSED_PC34 &&
                route->draw_utility_panel &&
                route->utility_plan_valid &&
                route->hud_menu_state.valid &&
                route->hud_menu_state.kind ==
                    CSB_V1_BOOT_STARTUP_HUD_MENU_UTILITY_PC34
            ? 1
            : 0;
    if (out_receipt->utility_menu_route) {
        out_receipt->utility_menu_row_count =
            route->hud_menu_state.utility_menu_row_count;
        out_receipt->utility_selected_action_index =
            route->hud_menu_state.utility_selected_action_index;
        out_receipt->utility_preview_active =
            route->hud_menu_state.utility_preview_active;
        snprintf(out_receipt->utility_prompt,
                 sizeof(out_receipt->utility_prompt),
                 "%s",
                 route->hud_menu_state.prompt);
    }
    out_receipt->opening_door_route =
        (route->route ==
             CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_OPENING_DELAY_PC34 ||
         route->route ==
             CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_OPENING_FRAME_PC34) &&
                (route->draw_closed_doors || route->draw_opening_frame) &&
                !route->accepts_input
            ? 1
            : 0;
    out_receipt->hud_menu_receipt_ready =
        route->hud_menu_visible && route->hud_menu_state.valid ? 1 : 0;
    out_receipt->suppress_legacy_utility_fallback =
        route->route == CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_CLOSED_PC34 &&
                route->hud_menu_visible && !route->draw_utility_panel &&
                !route->utility_plan_valid
            ? 1
            : 0;
    return out_receipt->valid;
}

int csb_v1_boot_startup_readiness_receipt_from_view_pc34(
    const CSB_V1_BootStartupRenderViewReceipt_PC34 *view,
    CSB_V1_BootStartupReadinessReceipt_PC34 *out_receipt)
{
    const CSB_V1_BootStartupHudMenuStateReceipt_PC34 *hud = NULL;

    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_readiness_receipt_init_pc34(out_receipt);
    if (!view || !view->valid || !view->route_receipt.valid) {
        return 0;
    }

    out_receipt->valid = 1;
    out_receipt->startup_active =
        view->route_receipt.presentation.startup_active ? 1 : 0;
    out_receipt->route = view->route_receipt.route;
    out_receipt->post_ftl_title_active =
        view->title_after_swoosh_route ? 1 : 0;
    out_receipt->title_ready =
        view->route_receipt.presentation.title_ready ? 1 : 0;
    out_receipt->title_frame = view->title_frame;
    out_receipt->title_frame_max = view->title_frame_max;
    out_receipt->title_stage = view->title_stage;
    out_receipt->title_presents_visible =
        view->title_presents_visible ? 1 : 0;
    out_receipt->title_chaos_visible = view->title_chaos_visible ? 1 : 0;
    out_receipt->title_chaos_zoom_visible =
        view->title_chaos_zoom_visible ? 1 : 0;
    out_receipt->title_chaos_hold_visible =
        view->title_chaos_hold_visible ? 1 : 0;
    out_receipt->title_strikes_back_visible =
        view->title_strikes_back_visible ? 1 : 0;
    out_receipt->title_phase_tick = view->title_phase_tick;
    out_receipt->title_phase_tick_count = view->title_phase_tick_count;
    out_receipt->input_ready =
        view->route_receipt.accepts_input ? 1 : 0;
    out_receipt->hud_menu_ready =
        view->hud_menu_receipt_ready ? 1 : 0;
    out_receipt->host_startup_input_ready =
        out_receipt->startup_active && out_receipt->input_ready ? 1 : 0;
    out_receipt->host_input_blocked =
        out_receipt->startup_active && !out_receipt->input_ready ? 1 : 0;
    out_receipt->host_startup_hud_ready =
        out_receipt->startup_active && out_receipt->hud_menu_ready ? 1 : 0;
    out_receipt->host_hud_blocked =
        out_receipt->startup_active && !out_receipt->hud_menu_ready ? 1 : 0;
    out_receipt->suppress_legacy_utility_fallback =
        view->suppress_legacy_utility_fallback ? 1 : 0;
    snprintf(out_receipt->animation, sizeof(out_receipt->animation), "%s",
             view->route_receipt.presentation.animation);

    hud = &view->route_receipt.hud_menu_state;
    if (view->hud_menu_receipt_ready && hud->valid) {
        out_receipt->hud_menu_kind = hud->kind;
        out_receipt->hud_menu_option_count = hud->option_count;
        out_receipt->utility_menu_row_count = hud->utility_menu_row_count;
        out_receipt->selected_command_id = hud->selected_command_id;
        out_receipt->selected_utility_action_index =
            hud->utility_selected_action_index;
        out_receipt->resume_available = hud->resume_available ? 1 : 0;
    }

    /* ReDMCSB TITLE.C F0437 lines 424-463 owns the post-FTL PRESENTS,
     * CHAOS zoom, and STRIKES BACK title sequence. ENTRANCE.C F0441/F0806
     * lines 850-883 owns the later closed-door HUD/menu wait loop. Keep
     * those readiness gates in one CSB receipt for M11 boot probes. */
    return 1;
}

int csb_v1_boot_startup_readiness_receipt_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    CSB_V1_BootStartupReadinessReceipt_PC34 *out_receipt)
{
    CSB_V1_BootStartupRenderViewReceipt_PC34 view;
    int receipt_valid;

    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_readiness_receipt_init_pc34(out_receipt);
    if (!csb_v1_boot_startup_render_view_receipt_from_snapshot_pc34(
            snapshot,
            &view)) {
        if (snapshot && snapshot->runtime_level_loaded &&
            !snapshot->title_active && !snapshot->entrance_active &&
            !snapshot->opening_active && !snapshot->credits_active) {
            /* ReDMCSB ENTRANCE.C F0438/F0807 lines 725-790 exits the door
             * sequence before normal dungeon redraw resumes; CSBWin keeps the
             * viewport/HUD readiness in the CSB view transition instead of
             * deriving it in the host. */
            out_receipt->valid = 1;
            out_receipt->title_ready = 1;
            out_receipt->runtime_handoff_ready = 1;
            out_receipt->runtime_viewport_ready = 1;
            out_receipt->runtime_hud_ready = 1;
            out_receipt->host_runtime_input_ready = 1;
            out_receipt->host_runtime_hud_ready = 1;
            out_receipt->runtime_level_loaded =
                snapshot->runtime_level_loaded;
            out_receipt->runtime_map_index = snapshot->runtime_map_index;
            out_receipt->runtime_party_x = snapshot->runtime_party_x;
            out_receipt->runtime_party_y = snapshot->runtime_party_y;
            out_receipt->runtime_party_dir = snapshot->runtime_party_dir;
            out_receipt->runtime_champion_count =
                snapshot->runtime_champion_count;
            out_receipt->runtime_tick_count = snapshot->runtime_tick_count;
            return 1;
        }
        return 0;
    }
    receipt_valid = csb_v1_boot_startup_readiness_receipt_from_view_pc34(
        &view,
        out_receipt);
    if (receipt_valid && snapshot && snapshot->runtime_level_loaded &&
        !snapshot->title_active && !snapshot->entrance_active &&
        !snapshot->opening_active && !snapshot->credits_active) {
        /* ReDMCSB ENTRANCE.C F0438/F0807 lines 725-790 exits the door
         * sequence before normal dungeon redraw resumes; CSBWin keeps the
         * viewport/HUD readiness in the CSB view transition instead of
         * deriving it in the host. */
        out_receipt->runtime_handoff_ready = 1;
        out_receipt->runtime_viewport_ready = 1;
        out_receipt->runtime_hud_ready = 1;
        out_receipt->host_input_blocked = 0;
        out_receipt->host_startup_input_ready = 0;
        out_receipt->host_runtime_input_ready = 1;
        out_receipt->host_hud_blocked = 0;
        out_receipt->host_startup_hud_ready = 0;
        out_receipt->host_runtime_hud_ready = 1;
        out_receipt->runtime_level_loaded = snapshot->runtime_level_loaded;
        out_receipt->runtime_map_index = snapshot->runtime_map_index;
        out_receipt->runtime_party_x = snapshot->runtime_party_x;
        out_receipt->runtime_party_y = snapshot->runtime_party_y;
        out_receipt->runtime_party_dir = snapshot->runtime_party_dir;
        out_receipt->runtime_champion_count =
            snapshot->runtime_champion_count;
        out_receipt->runtime_tick_count = snapshot->runtime_tick_count;
    }
    return receipt_valid;
}

int csb_v1_boot_startup_capture_receipt_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    CSB_V1_BootStartupCaptureReceipt_PC34 *out_receipt)
{
    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_capture_receipt_init_pc34(out_receipt);
    if (!snapshot) {
        return 0;
    }
    out_receipt->route_valid =
        csb_v1_boot_startup_presentation_route_receipt_from_snapshot_pc34(
            snapshot,
            &out_receipt->route);
    out_receipt->render_view_valid =
        csb_v1_boot_startup_render_view_receipt_from_snapshot_pc34(
            snapshot,
            &out_receipt->render_view);
    out_receipt->readiness_valid =
        csb_v1_boot_startup_readiness_receipt_from_snapshot_pc34(
            snapshot,
            &out_receipt->readiness);
    if (!out_receipt->route_valid && !out_receipt->render_view_valid &&
        !out_receipt->readiness_valid) {
        return 0;
    }
    if (out_receipt->render_view_valid) {
        out_receipt->hud_menu_draw_valid =
            csb_v1_boot_startup_hud_menu_draw_receipt_from_view_pc34(
                &out_receipt->render_view,
                &out_receipt->hud_menu_draw);
    }
    if (snapshot->boot_profile) {
        out_receipt->real_asset_receipt_valid =
            csb_v1_startup_real_receipt_from_profile_fields(
                snapshot->boot_profile->asset_root,
                snapshot->boot_profile->graphics_path,
                snapshot->boot_profile->dungeon_path,
                snapshot->boot_profile->graphics_md5,
                snapshot->boot_profile->dungeon_md5,
                0u,
                0u,
                snapshot->boot_profile->variant_id,
                snapshot->boot_profile->graphics_kind,
                4,
                snapshot->boot_profile->assets_verified,
                snapshot->boot_profile->graphics_verified,
                snapshot->boot_profile->dungeon_verified,
                &out_receipt->real_asset_receipt);
    }
    out_receipt->valid = 1;
    out_receipt->render_route =
        out_receipt->readiness_valid
            ? out_receipt->readiness.route
            : (out_receipt->route_valid
                   ? out_receipt->route.route
                   : CSB_V1_BOOT_STARTUP_RENDER_ROUTE_NONE_PC34);
    out_receipt->hud_menu_kind =
        out_receipt->readiness_valid
            ? out_receipt->readiness.hud_menu_kind
            : CSB_V1_BOOT_STARTUP_HUD_MENU_NONE_PC34;
    out_receipt->title_capture_ready =
        out_receipt->render_view_valid &&
                out_receipt->render_view.title_after_swoosh_route
            ? 1
            : 0;
    out_receipt->hud_menu_capture_ready =
        out_receipt->readiness_valid && out_receipt->hud_menu_draw_valid &&
                out_receipt->readiness.hud_menu_ready &&
                !out_receipt->readiness.host_hud_blocked
            ? 1
            : 0;
    out_receipt->runtime_capture_ready =
        out_receipt->readiness_valid &&
                out_receipt->readiness.runtime_handoff_ready &&
                out_receipt->readiness.host_runtime_hud_ready
            ? 1
            : 0;
    out_receipt->host_input_blocked =
        out_receipt->readiness_valid &&
                out_receipt->readiness.host_input_blocked
            ? 1
            : 0;
    out_receipt->host_hud_blocked =
        out_receipt->readiness_valid && out_receipt->readiness.host_hud_blocked
            ? 1
            : 0;
    out_receipt->startup_input_ready =
        out_receipt->readiness_valid &&
                out_receipt->readiness.host_startup_input_ready
            ? 1
            : 0;
    out_receipt->startup_hud_ready =
        out_receipt->readiness_valid &&
                out_receipt->readiness.host_startup_hud_ready
            ? 1
            : 0;
    out_receipt->title_stage =
        out_receipt->render_view_valid ? out_receipt->render_view.title_stage : 0;
    out_receipt->title_frame =
        out_receipt->render_view_valid ? out_receipt->render_view.title_frame : 0;
    out_receipt->title_source_step =
        out_receipt->render_view_valid
            ? out_receipt->render_view.title_source_step
            : 0;
    out_receipt->selected_command_id =
        out_receipt->readiness_valid
            ? out_receipt->readiness.selected_command_id
            : CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34;
    out_receipt->selected_utility_action_index =
        out_receipt->readiness_valid
            ? out_receipt->readiness.selected_utility_action_index
            : -1;
    out_receipt->suppress_legacy_utility_fallback =
        out_receipt->readiness_valid &&
                out_receipt->readiness.suppress_legacy_utility_fallback
            ? 1
            : 0;
    if (out_receipt->hud_menu_draw_valid) {
        out_receipt->hud_menu_kind = out_receipt->hud_menu_draw.kind;
        if (out_receipt->hud_menu_draw.kind ==
            CSB_V1_BOOT_STARTUP_HUD_MENU_ENTRANCE_PC34) {
            out_receipt->selected_command_id =
                out_receipt->hud_menu_draw.selected_command_id;
        } else if (out_receipt->hud_menu_draw.kind ==
                   CSB_V1_BOOT_STARTUP_HUD_MENU_UTILITY_PC34) {
            out_receipt->selected_utility_action_index =
                out_receipt->hud_menu_draw.selected_utility_action_index;
        }
        out_receipt->suppress_legacy_utility_fallback =
            out_receipt->hud_menu_draw.suppress_legacy_utility_fallback
                ? 1
                : out_receipt->suppress_legacy_utility_fallback;
    }
    /* ReDMCSB TITLE.C F0437 lines 424-463 owns the post-FTL title draw,
     * and ENTRANCE.C F0441/F0806 lines 850-883 owns the closed-door
     * input/HUD loop. This aggregate receipt is the CSB-owned capture
     * package for M11/probes, so callers consume route, render-view,
     * readiness, real-asset proof, and HUD/menu draw gates together. */
    return 1;
}

static int csb_v1_boot_startup_render_view_receipt_from_runtime_state_pc34(
    CSB_V1_BootStartupRenderViewReceipt_PC34 *out_receipt,
    int title_active,
    int title_frame,
    int title_source_step,
    int entrance_active,
    int entrance_source_step,
    int entrance_dismissed,
    int credits_active,
    int credits_remaining_ticks,
    int opening_active,
    int opening_delay_ticks,
    int opening_step,
    int pending_command,
    int entrance_frame,
    int utility_overlay_active,
    int utility_selected_action_index,
    int utility_imported_champion_count,
    int utility_preview_active,
    const char *utility_prompt,
    int resume_available,
    const char *resume_path,
    const CSB_V1_BootProfile *boot_profile)
{
    CSB_V1_StartupHostFacts_PC34 facts;
    CSB_V1_BootStartupPresentationRouteReceipt_PC34 route;

    if (!csb_v1_boot_startup_runtime_facts_pc34(
            &facts,
            title_active,
            title_frame,
            title_source_step,
            entrance_active,
            entrance_source_step,
            entrance_dismissed,
            credits_active,
            credits_remaining_ticks,
            opening_active,
            opening_delay_ticks,
            opening_step,
            pending_command,
            entrance_frame,
            utility_overlay_active,
            utility_selected_action_index,
            utility_imported_champion_count,
            utility_preview_active,
            utility_prompt,
            resume_available,
            resume_path,
            boot_profile) ||
        !csb_v1_boot_startup_presentation_route_receipt_from_facts_pc34(
            &facts,
            &route)) {
        if (out_receipt) {
            csb_v1_boot_startup_render_view_receipt_init_pc34(out_receipt);
        }
        return 0;
    }
    return csb_v1_boot_startup_render_view_receipt_from_route_pc34(
        &route,
        out_receipt);
}

int csb_v1_boot_startup_render_view_receipt_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    CSB_V1_BootStartupRenderViewReceipt_PC34 *out_receipt)
{
    if (!snapshot) {
        if (out_receipt) {
            csb_v1_boot_startup_render_view_receipt_init_pc34(out_receipt);
        }
        return 0;
    }
    return csb_v1_boot_startup_render_view_receipt_from_runtime_state_pc34(
        out_receipt,
        snapshot->title_active,
        snapshot->title_frame,
        snapshot->title_source_step,
        snapshot->entrance_active,
        snapshot->entrance_source_step,
        snapshot->entrance_dismissed,
        snapshot->credits_active,
        snapshot->credits_remaining_ticks,
        snapshot->opening_active,
        snapshot->opening_delay_ticks,
        snapshot->opening_step,
        snapshot->pending_command,
        snapshot->entrance_frame,
        snapshot->utility_overlay_active,
        snapshot->utility_selected_action_index,
        snapshot->utility_imported_champion_count,
        snapshot->utility_preview_active,
        snapshot->utility_prompt,
        snapshot->resume_available,
        snapshot->resume_path,
        snapshot->boot_profile);
}

static int csb_v1_boot_startup_title_render_plan_from_view_receipt_pc34(
    const CSB_V1_BootStartupRenderViewReceipt_PC34 *receipt,
    CSB_V1_StartupRenderPlan_PC34 *out_plan)
{
    CSB_V1_StartupAssetCommand_PC34 *asset;
    CSB_V1_StartupRenderCommand_PC34 *render;
    if (!out_plan) {
        return 0;
    }
    memset(out_plan, 0, sizeof(*out_plan));
    if (!receipt || !receipt->valid || !receipt->render_plan_valid ||
        !receipt->title_after_swoosh_route ||
        receipt->title_render_command_count <= 0 ||
        receipt->title_source_w <= 0 || receipt->title_source_h <= 0 ||
        receipt->title_dest_w <= 0 || receipt->title_dest_h <= 0 ||
        receipt->render_plan.source_asset_id <= 0) {
        return 0;
    }

    *out_plan = receipt->render_plan;
    out_plan->surface = CSB_V1_STARTUP_RENDER_TITLE_PC34;
    out_plan->title_stage = receipt->title_stage;
    out_plan->title_source_step = receipt->title_source_step;
    out_plan->title_blit_kind = receipt->title_blit_kind;
    out_plan->title_transparent_color = receipt->title_transparent_color;
    out_plan->title_special_palette = receipt->title_special_palette;
    out_plan->special_palette = receipt->title_special_palette;
    out_plan->title_source_x = receipt->title_source_x;
    out_plan->title_source_y = receipt->title_source_y;
    out_plan->title_source_w = receipt->title_source_w;
    out_plan->title_source_h = receipt->title_source_h;
    out_plan->title_dest_x = receipt->title_dest_x;
    out_plan->title_dest_y = receipt->title_dest_y;
    out_plan->title_dest_w = receipt->title_dest_w;
    out_plan->title_dest_h = receipt->title_dest_h;
    out_plan->asset_command_count = 0;
    out_plan->render_command_count = 0;

    if (receipt->title_blit_kind ==
        CSB_V1_STARTUP_TITLE_BLIT_REGION_PC34) {
        asset = &out_plan->asset_commands[out_plan->asset_command_count++];
        asset->kind = CSB_V1_STARTUP_ASSET_TITLE_REGION_PC34;
    } else if (receipt->title_blit_kind ==
               CSB_V1_STARTUP_TITLE_BLIT_SCALED_REGION_PC34) {
        asset = &out_plan->asset_commands[out_plan->asset_command_count++];
        asset->kind = CSB_V1_STARTUP_ASSET_TITLE_SCALED_REGION_PC34;
    } else {
        return 0;
    }

    /* ReDMCSB TITLE.C F0437 lines 424-463 draws PRESENTS, CHAOS zoom,
     * then STRIKES BACK. M11 consumes this receipt-built asset command so
     * it no longer reconstructs post-FTL title rectangles from host state. */
    asset->asset_id = out_plan->source_asset_id;
    asset->source_x = receipt->title_source_x;
    asset->source_y = receipt->title_source_y;
    asset->source_w = receipt->title_source_w;
    asset->source_h = receipt->title_source_h;
    asset->dest_x = receipt->title_dest_x;
    asset->dest_y = receipt->title_dest_y;
    asset->dest_w = receipt->title_dest_w;
    asset->dest_h = receipt->title_dest_h;
    asset->transparent_color = receipt->title_transparent_color;
    asset->visible = 1;

    render = &out_plan->render_commands[out_plan->render_command_count++];
    render->kind = CSB_V1_STARTUP_RENDER_COMMAND_CLEAR_BLACK_PC34;
    render = &out_plan->render_commands[out_plan->render_command_count++];
    render->kind = CSB_V1_STARTUP_RENDER_COMMAND_TITLE_PC34;
    return 1;
}

static int csb_v1_boot_startup_capture_title_render_plan_pc34(
    const CSB_V1_BootStartupCaptureReceipt_PC34 *capture_receipt,
    CSB_V1_StartupRenderPlan_PC34 *out_plan)
{
    if (!out_plan) {
        return 0;
    }
    memset(out_plan, 0, sizeof(*out_plan));
    if (!capture_receipt || !capture_receipt->valid ||
        !capture_receipt->title_capture_ready ||
        !capture_receipt->render_view_valid ||
        !capture_receipt->real_asset_receipt_valid ||
        !capture_receipt->real_asset_receipt.matched) {
        return 0;
    }
    /* ReDMCSB TITLE.C F0437 lines 424-463 owns the post-FTL PRESENTS,
     * CHAOS, and STRIKES BACK draw route. Require the aggregate capture's
     * verified asset proof before exposing a title render plan to M11. */
    return csb_v1_boot_startup_title_render_plan_from_view_receipt_pc34(
        &capture_receipt->render_view,
        out_plan);
}

static int csb_v1_boot_startup_capture_render_plan_pc34(
    const CSB_V1_BootStartupCaptureReceipt_PC34 *capture_receipt,
    CSB_V1_StartupRenderPlan_PC34 *out_plan)
{
    int i;
    if (!out_plan) {
        return 0;
    }
    memset(out_plan, 0, sizeof(*out_plan));
    if (!capture_receipt || !capture_receipt->valid ||
        !capture_receipt->render_view_valid ||
        !capture_receipt->render_view.render_plan_valid ||
        !capture_receipt->real_asset_receipt_valid ||
        !capture_receipt->real_asset_receipt.matched) {
        return 0;
    }

    if (capture_receipt->title_capture_ready) {
        return csb_v1_boot_startup_capture_title_render_plan_pc34(
            capture_receipt,
            out_plan);
    }

    if (capture_receipt->hud_menu_capture_ready &&
        capture_receipt->hud_menu_draw_valid &&
        capture_receipt->hud_menu_draw.startup_render_plan_valid) {
        if (capture_receipt->hud_menu_kind ==
            CSB_V1_BOOT_STARTUP_HUD_MENU_ENTRANCE_PC34) {
            return csb_v1_boot_startup_closed_door_menu_render_plan_from_view_receipt_pc34(
                &capture_receipt->render_view,
                out_plan);
        }
        *out_plan = capture_receipt->hud_menu_draw.startup_render_plan;
        /* ReDMCSB ENTRANCE.C F0441/F0806 lines 850-883 keeps the utility
         * overlay in the same full startup surface as the closed entrance.
         * Return the CSB-built base render plan so M11 can draw full startup
         * graphics before consuming the HUD/menu draw receipt. */
        return 1;
    }

    if (capture_receipt->render_view.route_receipt.route ==
        CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_CREDITS_PC34) {
        *out_plan = capture_receipt->render_view.render_plan;
        for (i = 0; i < out_plan->render_command_count &&
                    i < CSB_V1_STARTUP_RENDER_COMMAND_CAP_PC34; ++i) {
            if (out_plan->render_commands[i].kind ==
                CSB_V1_STARTUP_RENDER_COMMAND_SURFACE_OR_TEXT_PC34) {
                out_plan->render_commands[i].kind =
                    CSB_V1_STARTUP_RENDER_COMMAND_SURFACE_PC34;
            }
        }
        /* ReDMCSB ENTRANCE.C F0442 draws Graphic5 as a full-screen credits
         * page while startup input/HUD are blocked. Keep that surface on the
         * packaged render path instead of letting M11 fall back to text. */
        return 1;
    }

    if (!capture_receipt->host_hud_blocked &&
        capture_receipt->render_view.boot_executor_route) {
        *out_plan = capture_receipt->render_view.render_plan;
        return 1;
    }

    if (capture_receipt->render_view.opening_door_route) {
        *out_plan = capture_receipt->render_view.render_plan;
        /* ReDMCSB ENTRANCE.C F0806 lines 857-883 moves from title/menu into
         * the door-open startup animation before runtime handoff. Keep that
         * full-start graphic path available through the aggregate receipt,
         * but strip the old fallback-door branch from the capture plan. */
        return 1;
    }

    return 0;
}

static int csb_v1_boot_startup_render_draw_receipt_from_capture_pc34(
    const CSB_V1_BootStartupCaptureReceipt_PC34 *capture_receipt,
    CSB_V1_BootStartupRenderDrawReceipt_PC34 *out_receipt)
{
    int i;
    int title_asset_count = 0;
    int closed_left_count = 0;
    int closed_right_count = 0;
    int opening_frame_command_count = 0;
    static const char *k_draw_source =
        "ReDMCSB TITLE.C F0437 lines 424-463; "
        "ENTRANCE.C F0441 lines 620-943; "
        "ENTRANCE.C F0580/F0581 lines 1123-1165";
    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_render_draw_receipt_init_pc34(out_receipt);
    if (!capture_receipt || !capture_receipt->valid ||
        !capture_receipt->real_asset_receipt_valid ||
        !capture_receipt->real_asset_receipt.matched) {
        return 0;
    }
    if (!csb_v1_boot_startup_capture_render_plan_pc34(
            capture_receipt,
            &out_receipt->render_plan)) {
        return 0;
    }

    out_receipt->valid = 1;
    out_receipt->render_plan_valid = 1;
    out_receipt->route = capture_receipt->render_route;
    out_receipt->surface = out_receipt->render_plan.surface;
    out_receipt->real_asset_matched = 1;
    out_receipt->source_evidence = k_draw_source;
    out_receipt->title_draw_ready =
        capture_receipt->title_capture_ready ? 1 : 0;
    out_receipt->hud_menu_draw_ready =
        capture_receipt->hud_menu_capture_ready &&
                capture_receipt->hud_menu_draw_valid
            ? 1
            : 0;
    out_receipt->opening_draw_ready =
        capture_receipt->render_view_valid &&
                capture_receipt->render_view.opening_door_route
            ? 1
            : 0;
    out_receipt->primitive_commands_ready =
        out_receipt->render_plan.primitive_command_count > 0 ? 1 : 0;
    for (i = 0; i < out_receipt->render_plan.asset_command_count &&
                i < CSB_V1_STARTUP_ASSET_COMMAND_CAP_PC34; ++i) {
        const CSB_V1_StartupAssetCommand_PC34 *cmd =
            &out_receipt->render_plan.asset_commands[i];
        if (!cmd->visible || cmd->asset_id <= 0) {
            continue;
        }
        if (cmd->kind == CSB_V1_STARTUP_ASSET_TITLE_REGION_PC34 ||
            cmd->kind == CSB_V1_STARTUP_ASSET_TITLE_SCALED_REGION_PC34) {
            ++title_asset_count;
        } else if (cmd->kind == CSB_V1_STARTUP_ASSET_CLOSED_LEFT_DOOR_PC34) {
            ++closed_left_count;
        } else if (cmd->kind == CSB_V1_STARTUP_ASSET_CLOSED_RIGHT_DOOR_PC34) {
            ++closed_right_count;
        }
    }
    out_receipt->title_asset_commands_ready =
        title_asset_count > 0 ? 1 : 0;
    out_receipt->closed_door_asset_commands_ready =
        closed_left_count > 0 && closed_right_count > 0 ? 1 : 0;
    for (i = 0; i < out_receipt->render_plan.render_command_count &&
                i < CSB_V1_STARTUP_RENDER_COMMAND_CAP_PC34; ++i) {
        if (out_receipt->render_plan.render_commands[i].kind ==
            CSB_V1_STARTUP_RENDER_COMMAND_OPENING_FRAME_IF_SURFACE_PC34) {
            ++opening_frame_command_count;
        }
    }
    out_receipt->opening_frame_command_ready =
        opening_frame_command_count > 0 ? 1 : 0;
    /* ReDMCSB TITLE.C F0437 lines 424-463 and ENTRANCE.C F0441/F0580/F0581
     * lines 620-943/1123-1165 own CSB startup title/HUD/opening draws. This
     * receipt is the M11-facing draw boundary: callers consume the CSB
     * capture's real-asset-gated render receipt instead of a title-only
     * planned copy. */
    return 1;
}

static int csb_v1_boot_startup_execute_host_view_render_plan_pc34(
    const CSB_V1_BootStartupHostViewReceipt_PC34 *host_view,
    const CSB_V1_StartupRenderExecutor_PC34 *executor)
{
    CSB_V1_StartupRenderPlan_PC34 render_plan;
    int i;

    if (!host_view || !host_view->valid ||
        !host_view->host_draw_package_ready ||
        !host_view->host_draw_uses_receipt_package ||
        !host_view->no_legacy_render_wrapper_ready || !executor) {
        return 0;
    }
    render_plan = host_view->render_draw.render_plan;
    /* The HUD receipt owns the entrance/utility draw and therefore consumes
     * the closed-door command below. Do not invoke it again through the
     * surface executor after that callback has been intentionally stripped. */
    if (host_view->hud_menu_draw_valid && host_view->hud_menu_draw.valid) {
        for (i = 0; i < render_plan.render_command_count &&
                    i < CSB_V1_STARTUP_RENDER_COMMAND_CAP_PC34; ++i) {
            if (render_plan.render_commands[i].kind ==
                CSB_V1_STARTUP_RENDER_COMMAND_DOORS_IF_SURFACE_PC34) {
                render_plan.render_commands[i].kind =
                    CSB_V1_STARTUP_RENDER_COMMAND_NONE_PC34;
            }
        }
    }
    /* ReDMCSB TITLE.C F0437 and ENTRANCE.C F0441/F0806 keep title,
     * utility, closed-door, and door-opening drawing inside the startup
     * host loop. This lets host code consume the packaged host-view receipt
     * directly instead of rebuilding capture/render-view decisions. */
    return csb_v1_startup_execute_render_plan_pc34(
        &render_plan,
        executor);
}

static int csb_v1_boot_startup_host_view_route_proof_ready_pc34(
    const CSB_V1_BootStartupHostViewReceipt_PC34 *host_view)
{
    const CSB_V1_BootStartupPackagedCaptureProof_PC34 *proof;

    if (!host_view || !host_view->capture_proof_valid ||
        !host_view->capture_proof.valid) {
        return 0;
    }
    proof = &host_view->capture_proof;
    switch (host_view->route) {
        case CSB_V1_BOOT_STARTUP_RENDER_ROUTE_TITLE_PC34:
            return proof->title_route ? 1 : 0;
        case CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_CLOSED_PC34:
            return proof->closed_door_menu_route || proof->utility_menu_route
                       ? 1
                       : 0;
        case CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_OPENING_FRAME_PC34:
            return proof->opening_door_route ? 1 : 0;
        case CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_CREDITS_PC34:
            return proof->credits_route ? 1 : 0;
        case CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_BLACK_PC34:
        case CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_OPENING_DELAY_PC34:
            return proof->boot_executor_route ? 1 : 0;
        case CSB_V1_BOOT_STARTUP_RENDER_ROUTE_NONE_PC34:
        default:
            return 0;
    }
}

static void csb_v1_boot_startup_host_view_finalize_draw_package_pc34(
    CSB_V1_BootStartupHostViewReceipt_PC34 *host_view)
{
    int route_proof_ready;

    if (!host_view) {
        return;
    }
    route_proof_ready =
        csb_v1_boot_startup_host_view_route_proof_ready_pc34(host_view);
    host_view->host_draw_package_ready =
        host_view->valid &&
                host_view->render_draw_valid &&
                host_view->render_draw.valid &&
                host_view->render_draw.render_plan_valid &&
                host_view->capture_proof_valid &&
                host_view->capture_proof.valid &&
                route_proof_ready &&
                (!host_view->hud_menu_draw_valid ||
                 host_view->readiness_valid)
            ? 1
            : 0;
    host_view->host_draw_uses_receipt_package =
        host_view->host_draw_package_ready &&
                host_view->render_draw.render_plan_valid &&
                host_view->capture_proof.render_plan_available
            ? 1
            : 0;
    host_view->no_legacy_render_wrapper_ready =
        host_view->host_draw_uses_receipt_package &&
                host_view->capture_proof.real_asset_matched &&
                !host_view->capture_proof.draw_fallback_text
            ? 1
            : 0;
}

int csb_v1_boot_startup_execute_host_view_receipt_pc34(
    const CSB_V1_BootStartupHostViewReceipt_PC34 *host_view,
    const CSB_V1_StartupRenderExecutor_PC34 *executor,
    CSB_V1_BootStartupHostViewDrawReceipt_PC34 *out_receipt)
{
    CSB_V1_StartupRenderExecutor_PC34 render_executor;
    CSB_V1_StartupRenderExecutor_PC34 hud_executor;
    int render_result = 0;
    int hud_result = 0;
    int render_draw_receipt_consumed = 0;
    int capture_proof_consumed = 0;
    int route_capture_proof_consumed = 0;
    int readiness_receipt_consumed = 0;

    if (out_receipt) {
        csb_v1_boot_startup_host_view_draw_receipt_init_pc34(out_receipt);
    }
    if (!host_view || !host_view->valid || !executor) {
        return 0;
    }
    render_draw_receipt_consumed =
        host_view->render_draw_valid && host_view->render_draw.valid ? 1 : 0;
    capture_proof_consumed =
        host_view->capture_proof_valid && host_view->capture_proof.valid ? 1 : 0;
    route_capture_proof_consumed =
        host_view->route == CSB_V1_BOOT_STARTUP_RENDER_ROUTE_TITLE_PC34
            ? host_view->capture_proof.title_route
            : host_view->route ==
                      CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_CLOSED_PC34
                  ? (host_view->capture_proof.closed_door_menu_route ||
                     host_view->capture_proof.utility_menu_route)
                  : host_view->route ==
                            CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_OPENING_FRAME_PC34
                        ? host_view->capture_proof.opening_door_route
                        : host_view->route ==
                                  CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_CREDITS_PC34
                              ? host_view->capture_proof.credits_route
                              : capture_proof_consumed;
    readiness_receipt_consumed =
        !host_view->hud_menu_draw_valid || host_view->readiness_valid ? 1 : 0;

    if (out_receipt) {
        out_receipt->host_view_valid = 1;
        out_receipt->render_draw_valid =
            host_view->render_draw_valid && host_view->render_draw.valid
                ? 1
                : 0;
        out_receipt->hud_menu_draw_valid =
            host_view->hud_menu_draw_valid && host_view->hud_menu_draw.valid
                ? 1
                : 0;
        out_receipt->route = host_view->route;
        out_receipt->surface =
            host_view->render_draw_valid && host_view->render_draw.valid
                ? host_view->render_draw.surface
                : CSB_V1_STARTUP_RENDER_NONE_PC34;
        out_receipt->hud_menu_kind = host_view->hud_menu_kind;
        out_receipt->real_asset_matched =
            host_view->capture_proof_valid &&
                    host_view->capture_proof.real_asset_matched
                ? 1
                : 0;
        out_receipt->suppress_legacy_utility_fallback =
            host_view->capture_proof_valid &&
                    host_view->capture_proof.suppress_legacy_utility_fallback
                ? 1
                : 0;
        out_receipt->title_asset_draw_ready =
            host_view->render_draw_valid &&
                    host_view->render_draw.title_draw_ready &&
                    host_view->capture_proof_valid &&
                    host_view->capture_proof.title_route &&
                    host_view->capture_proof.real_asset_matched
                ? 1
                : 0;
        out_receipt->closed_door_asset_draw_ready =
            host_view->render_draw_valid &&
                    host_view->render_draw.hud_menu_draw_ready &&
                    host_view->capture_proof_valid &&
                    host_view->capture_proof.closed_door_menu_route &&
                    host_view->capture_proof.real_asset_matched
                ? 1
                : 0;
        out_receipt->opening_frame_draw_ready =
            host_view->render_draw_valid &&
                    host_view->render_draw.opening_draw_ready &&
                    host_view->capture_proof_valid &&
                    host_view->capture_proof.opening_door_route &&
                    host_view->capture_proof.real_asset_matched
                ? 1
                : 0;
        out_receipt->primitive_commands_consumed =
            host_view->render_draw_valid &&
                    host_view->render_draw.primitive_commands_ready
                ? 1
                : 0;
        out_receipt->title_asset_commands_consumed =
            host_view->render_draw_valid &&
                    host_view->render_draw.title_asset_commands_ready
                ? 1
                : 0;
        out_receipt->closed_door_asset_commands_consumed =
            host_view->render_draw_valid &&
                    host_view->render_draw.closed_door_asset_commands_ready
                ? 1
                : 0;
        out_receipt->opening_frame_command_consumed =
            host_view->render_draw_valid &&
                    host_view->render_draw.opening_frame_command_ready
                ? 1
                : 0;
        out_receipt->fallback_text_suppressed =
            host_view->capture_proof_valid &&
                    host_view->capture_proof.real_asset_matched &&
                    (host_view->capture_proof.title_route ||
                     host_view->capture_proof.closed_door_menu_route ||
                     host_view->capture_proof.utility_menu_route ||
                     host_view->capture_proof.opening_door_route ||
                     host_view->capture_proof.credits_route)
                ? 1
                : 0;
        out_receipt->fallback_callbacks_stripped = 1;
        out_receipt->render_draw_receipt_consumed =
            render_draw_receipt_consumed;
        out_receipt->capture_proof_consumed = capture_proof_consumed;
        out_receipt->route_capture_proof_consumed =
            route_capture_proof_consumed;
        out_receipt->readiness_receipt_consumed = readiness_receipt_consumed;
        out_receipt->no_legacy_plan_fallback =
            render_draw_receipt_consumed && capture_proof_consumed &&
                    route_capture_proof_consumed &&
                    readiness_receipt_consumed &&
                    host_view->host_draw_package_ready &&
                    host_view->host_draw_uses_receipt_package &&
                    host_view->no_legacy_render_wrapper_ready
                ? 1
                : 0;
        out_receipt->source_evidence =
            host_view->render_draw.source_evidence;
    }
    if (!render_draw_receipt_consumed || !capture_proof_consumed ||
        !route_capture_proof_consumed ||
        !readiness_receipt_consumed ||
        !host_view->host_draw_package_ready ||
        !host_view->host_draw_uses_receipt_package ||
        !host_view->no_legacy_render_wrapper_ready) {
        return 0;
    }

    render_executor = *executor;
    hud_executor = *executor;
    /* ReDMCSB TITLE.C F0437 and ENTRANCE.C F0441/F0806 render CSB startup
     * from concrete title/HUD/door surfaces. The executor deliberately has
     * no text or door-fallback callback surface. */
    if (host_view->hud_menu_draw_valid && host_view->hud_menu_draw.valid) {
        render_executor.draw_closed_doors = NULL;
        render_executor.draw_utility_panel = NULL;
    }

    render_result = csb_v1_boot_startup_execute_host_view_render_plan_pc34(
        host_view,
        &render_executor);
    if (render_result) {
        if (out_receipt) {
            out_receipt->render_executed = 1;
        }
    }

    if (host_view->hud_menu_draw_valid && host_view->readiness_valid) {
        hud_result = csb_v1_boot_startup_execute_hud_menu_draw_receipt_pc34(
            &host_view->hud_menu_draw,
            &host_view->readiness,
            &hud_executor);
        if (out_receipt) {
            out_receipt->hud_menu_executed = hud_result;
        }
    }

    if (out_receipt) {
        out_receipt->valid =
            out_receipt->no_legacy_plan_fallback &&
                    (out_receipt->render_executed ||
                     out_receipt->hud_menu_executed)
                ? 1
                : 0;
        out_receipt->consumed_host_view_only = out_receipt->valid ? 1 : 0;
    }
    /* ReDMCSB TITLE.C F0437 lines 424-463, ENTRANCE.C F0441 lines 620-950
     * and F0580/F0581 lines 1123-1165 own the visible CSB boot transaction.
     * DUNVIEW.C door/wall tables around lines 150-240 keep door drawing
     * data-owned, so execution now requires render-draw, readiness, and
     * route-matched packaged capture receipts before any HUD/menu draw can
     * run. */
    return out_receipt ? out_receipt->valid : (render_result || hud_result > 0);
}

static int csb_v1_boot_startup_host_input_dispatch_from_gate_pc34(
    const CSB_V1_BootStartupInputGateReceipt_PC34 *gate_receipt,
    CSB_V1_BootStartupHostInputDispatchReceipt_PC34 *out_receipt);

int csb_v1_boot_startup_execute_host_ownership_receipt_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    int include_menu_input,
    int menu_input,
    const CSB_V1_StartupRenderExecutor_PC34 *executor,
    CSB_V1_BootStartupHostOwnershipReceipt_PC34 *out_receipt)
{
    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_host_ownership_receipt_init_pc34(out_receipt);
    if (!snapshot || !executor) {
        return 0;
    }
    if (!csb_v1_boot_startup_host_view_receipt_from_snapshot_pc34(
            snapshot,
            &out_receipt->host_view) ||
        !out_receipt->host_view.valid) {
        return 0;
    }
    out_receipt->snapshot_capture_valid = 1;
    out_receipt->host_view_valid = 1;
    out_receipt->route = out_receipt->host_view.route;
    out_receipt->hud_menu_kind = out_receipt->host_view.hud_menu_kind;
    out_receipt->capture_proof_valid =
        out_receipt->host_view.capture_proof_valid ? 1 : 0;
    if (out_receipt->host_view.capture_proof_valid) {
        const CSB_V1_BootStartupPackagedCaptureProof_PC34 *proof =
            &out_receipt->host_view.capture_proof;
        out_receipt->packaged_capture_hash = proof->packaged_capture_hash;
        out_receipt->real_asset_matched = proof->real_asset_matched ? 1 : 0;
        out_receipt->title_capture_ready =
            proof->title_capture_ready ? 1 : 0;
        out_receipt->hud_menu_capture_ready =
            proof->hud_menu_capture_ready ? 1 : 0;
        out_receipt->runtime_capture_ready =
            proof->runtime_capture_ready ? 1 : 0;
        out_receipt->packaged_visual_capture_ready =
            proof->real_asset_matched &&
                    (proof->title_capture_ready ||
                     proof->hud_menu_capture_ready ||
                     proof->runtime_capture_ready ||
                     proof->credits_route ||
                     proof->opening_door_route) &&
                    proof->packaged_capture_hash != 0u
                ? 1
                : 0;
        out_receipt->title_draw_ready = proof->title_route ? 1 : 0;
        out_receipt->closed_door_menu_draw_ready =
            proof->closed_door_menu_route &&
                    proof->hud_menu_draw_available
                ? 1
                : 0;
        out_receipt->utility_menu_draw_ready =
            proof->utility_menu_route && proof->hud_menu_draw_available
                ? 1
                : 0;
        out_receipt->opening_draw_ready =
            proof->opening_door_route && proof->draw_opening_frame
                ? 1
                : 0;
        out_receipt->suppress_legacy_utility_fallback =
            proof->suppress_legacy_utility_fallback ? 1 : 0;
    }

    if (csb_v1_boot_startup_execute_host_view_receipt_pc34(
            &out_receipt->host_view,
            executor,
            &out_receipt->host_draw)) {
        out_receipt->host_draw_valid = 1;
        out_receipt->render_executed =
            out_receipt->host_draw.render_executed ? 1 : 0;
        out_receipt->hud_menu_executed =
            out_receipt->host_draw.hud_menu_executed;
        out_receipt->draw_consumes_receipt_only =
            out_receipt->host_draw.consumed_host_view_only ? 1 : 0;
    }

    if (include_menu_input) {
        if (csb_v1_boot_startup_host_input_dispatch_firestaff_from_snapshot_pc34(
                snapshot,
                menu_input,
                &out_receipt->host_input)) {
            out_receipt->host_input_dispatch_valid = 1;
            out_receipt->host_input_blocked =
                out_receipt->host_input.host_input_blocked ? 1 : 0;
            out_receipt->startup_input_ready =
                out_receipt->host_input.startup_input_ready ? 1 : 0;
            out_receipt->should_dispatch_input =
                out_receipt->host_input.should_dispatch_input ? 1 : 0;
            out_receipt->should_ignore_input =
                out_receipt->host_input.should_ignore_input ? 1 : 0;
            out_receipt->input_redraws_hud_menu =
                out_receipt->host_input.input_render_valid &&
                        out_receipt->host_input.input_render
                            .startup_hud_draw_ready
                    ? 1
                    : 0;
            out_receipt->input_consumes_receipt_only =
                out_receipt->host_input.valid &&
                        out_receipt->host_input.input_render_valid
                    ? 1
                    : 0;
        }
    }

    out_receipt->host_route_wrappers_retired =
        out_receipt->host_view_valid &&
                out_receipt->host_draw_valid &&
                out_receipt->host_draw.consumed_host_view_only &&
                out_receipt->host_draw.fallback_callbacks_stripped &&
                (!include_menu_input ||
                 out_receipt->input_consumes_receipt_only ||
                 out_receipt->host_input_blocked ||
                 out_receipt->host_input_dispatch_valid)
            ? 1
            : 0;
    out_receipt->no_loose_render_plan_exports =
        out_receipt->host_route_wrappers_retired &&
                out_receipt->draw_consumes_receipt_only &&
                out_receipt->host_draw.fallback_text_suppressed &&
                (out_receipt->host_draw.render_executed ||
                 out_receipt->host_draw.hud_menu_executed) &&
                out_receipt->capture_proof_valid &&
                out_receipt->packaged_visual_capture_ready
            ? 1
            : 0;
    out_receipt->valid =
        out_receipt->host_view_valid &&
                out_receipt->capture_proof_valid &&
                out_receipt->packaged_visual_capture_ready &&
                out_receipt->host_draw_valid &&
                out_receipt->host_route_wrappers_retired &&
                out_receipt->no_loose_render_plan_exports &&
                (!include_menu_input ||
                 out_receipt->host_input_dispatch_valid)
            ? 1
            : 0;
    /* ReDMCSB TITLE.C F0437 plus ENTRANCE.C F0441/F0806 define one startup
     * ownership boundary: title/PRESENTS, closed-door HUD/menu, utility
     * menu, door-opening draw, and input dispatch all belong to the CSB
     * loop. This package is the M11-facing proof that host draw/input
     * consumed CSB receipts instead of falling back to compatibility helpers
     * built from loose render plans or raw startup facts. */
    return out_receipt->valid;
}

static int csb_v1_boot_startup_closed_door_menu_render_plan_from_view_receipt_pc34(
    const CSB_V1_BootStartupRenderViewReceipt_PC34 *receipt,
    CSB_V1_StartupRenderPlan_PC34 *out_plan)
{
    int i;
    int selected_seen = 0;
    if (!out_plan) {
        return 0;
    }
    memset(out_plan, 0, sizeof(*out_plan));
    if (!receipt || !receipt->valid || !receipt->render_plan_valid ||
        !receipt->closed_door_menu_route ||
        !receipt->hud_menu_receipt_ready ||
        receipt->closed_door_render_command_count <= 0 ||
        receipt->closed_door_menu_option_count <= 0) {
        return 0;
    }

    *out_plan = receipt->render_plan;
    out_plan->surface = CSB_V1_STARTUP_RENDER_ENTRANCE_CLOSED_PC34;
    out_plan->waiting_for_input = 1;
    out_plan->render_command_count =
        receipt->closed_door_render_command_count;
    out_plan->asset_command_count =
        receipt->closed_door_asset_command_count;
    out_plan->menu_option_count =
        receipt->closed_door_menu_option_count;
    /* ENTRANCE.C F0439 owns the C004/C002/C003 page. Prompt metadata stays
     * outside the raster plan, so host text cannot be reintroduced over the
     * real entrance surface. */
    out_plan->blink_prompt_visible = 0;
    out_plan->render_command_count = 0;
    out_plan->render_commands[out_plan->render_command_count++].kind =
        CSB_V1_STARTUP_RENDER_COMMAND_CLEAR_BLACK_PC34;
    out_plan->render_commands[out_plan->render_command_count++].kind =
        CSB_V1_STARTUP_RENDER_COMMAND_SURFACE_PC34;
    out_plan->render_commands[out_plan->render_command_count++].kind =
        CSB_V1_STARTUP_RENDER_COMMAND_DOORS_IF_SURFACE_PC34;
    out_plan->render_commands[out_plan->render_command_count++].kind =
        CSB_V1_STARTUP_RENDER_COMMAND_UTILITY_PANEL_IF_WAITING_PC34;

    /* ReDMCSB ENTRANCE.C F0441/F0806 lines 850-883 owns closed-door
     * waiting/menu state. Rebuild selected command and resume availability
     * from the CSB view receipt, and use an asset-only door command so
     * capture consumers cannot satisfy this route with the old no-asset
     * fallback text/door path. */
    for (i = 0; i < out_plan->menu_option_count &&
                i < CSB_V1_STARTUP_MENU_OPTION_CAP_PC34; ++i) {
        CSB_V1_StartupMenuOption_PC34 *option = &out_plan->menu_options[i];
        option->selected =
            option->command_id == receipt->closed_door_selected_command_id
                ? 1
                : 0;
        if (option->selected) {
            selected_seen = 1;
        }
        if (option->command_id ==
            CSB_V1_STARTUP_ENTRANCE_COMMAND_RESUME_PC34) {
            option->enabled = receipt->closed_door_resume_enabled ? 1 : 0;
            option->selected =
                receipt->closed_door_resume_option_selected ? 1 : option->selected;
            if (option->selected) {
                selected_seen = 1;
            }
        }
    }
    if (!selected_seen && out_plan->menu_option_count > 0) {
        out_plan->menu_options[0].selected = 1;
    }
    return 1;
}

static int csb_v1_boot_startup_utility_render_plan_from_view_receipt_pc34(
    const CSB_V1_BootStartupRenderViewReceipt_PC34 *receipt,
    CSB_V1_UtilRenderPlan *out_plan)
{
    int i;
    if (!out_plan) {
        return 0;
    }
    memset(out_plan, 0, sizeof(*out_plan));
    if (!receipt || !receipt->valid || !receipt->utility_menu_route ||
        !receipt->route_receipt.utility_plan_valid ||
        receipt->utility_menu_row_count <= 0) {
        return 0;
    }

    *out_plan = receipt->route_receipt.utility_plan;
    out_plan->menu_row_count = receipt->utility_menu_row_count;
    out_plan->preview_active = receipt->utility_preview_active ? 1 : 0;
    if (receipt->utility_prompt[0] != '\0') {
        out_plan->has_prompt_row = 1;
        snprintf(out_plan->prompt_row.text,
                 sizeof(out_plan->prompt_row.text),
                 "%s",
                 receipt->utility_prompt);
    }

    /* ReDMCSB ENTRANCE.C F0441/F0806 lines 850-883 and CSB utility
     * CEDTINC7/CEDTDATA strings own this startup menu surface. Re-apply
     * selected row, preview state, and prompt from the CSB render-view
     * receipt so HUD/menu callers do not infer them from host facts. */
    for (i = 0; i < out_plan->menu_row_count &&
                i < CSB_V1_UTIL_MENU_ROW_COUNT; ++i) {
        out_plan->menu_rows[i].selected =
            i == receipt->utility_selected_action_index ? 1 : 0;
    }
    return 1;
}

int csb_v1_boot_startup_hud_menu_draw_receipt_from_view_pc34(
    const CSB_V1_BootStartupRenderViewReceipt_PC34 *view,
    CSB_V1_BootStartupHudMenuDrawReceipt_PC34 *out_receipt)
{
    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_hud_menu_draw_receipt_init_pc34(out_receipt);
    if (!view || !view->valid || !view->route_receipt.valid) {
        return 0;
    }

    if (view->utility_menu_route) {
        if (!csb_v1_boot_startup_utility_render_plan_from_view_receipt_pc34(
                view,
                &out_receipt->utility_render_plan)) {
            return 0;
        }
        out_receipt->valid = 1;
        out_receipt->kind = CSB_V1_BOOT_STARTUP_HUD_MENU_UTILITY_PC34;
        out_receipt->route = view->route_receipt.route;
        out_receipt->startup_render_plan = view->render_plan;
        out_receipt->startup_render_plan_valid =
            view->render_plan_valid ? 1 : 0;
        out_receipt->utility_render_plan_valid = 1;
        out_receipt->draw_utility_panel = 1;
        out_receipt->option_count = view->utility_menu_row_count;
        out_receipt->selected_utility_action_index =
            view->utility_selected_action_index;
        snprintf(out_receipt->prompt,
                 sizeof(out_receipt->prompt),
                 "%s",
                 view->utility_prompt);
        /* ReDMCSB ENTRANCE.C F0441/F0806 lines 850-883 keeps the utility
         * overlay inside the startup wait loop. Publish a draw-ready receipt
         * so host render code can consume the CSB utility plan without
         * reinterpreting utility rows, preview state, or prompt text. */
        return 1;
    }

    if (view->closed_door_menu_route) {
        if (!csb_v1_boot_startup_closed_door_menu_render_plan_from_view_receipt_pc34(
                view,
                &out_receipt->startup_render_plan)) {
            return 0;
        }
        out_receipt->valid = 1;
        out_receipt->kind = CSB_V1_BOOT_STARTUP_HUD_MENU_ENTRANCE_PC34;
        out_receipt->route = view->route_receipt.route;
        out_receipt->startup_render_plan_valid = 1;
        out_receipt->draw_closed_doors = 1;
        out_receipt->draw_fallback_text = 0;
        out_receipt->suppress_legacy_utility_fallback =
            view->suppress_legacy_utility_fallback ? 1 : 0;
        out_receipt->option_count = view->closed_door_menu_option_count;
        out_receipt->selected_command_id =
            view->closed_door_selected_command_id;
        out_receipt->resume_enabled =
            view->closed_door_resume_enabled ? 1 : 0;
        out_receipt->resume_available =
            view->closed_door_resume_available ? 1 : 0;
        out_receipt->resume_option_visible =
            view->closed_door_resume_option_visible ? 1 : 0;
        out_receipt->resume_option_selected =
            view->closed_door_resume_option_selected ? 1 : 0;
        /* The closed-door page is C004 plus C002/C003. Do not turn command
         * metadata into a fallback host prompt; absent original text pixels
         * remain no-draw. */
        out_receipt->prompt[0] = '\0';
        /* ReDMCSB ENTRANCE.C F0441/F0806 lines 850-883 owns closed-door
         * command rows, Resume gating, and the prompt. This draw receipt is
         * the CSB-owned consumption boundary for the entrance HUD/menu; it
         * deliberately does not advertise the legacy fallback-text branch. */
        return 1;
    }

    return 0;
}

static int csb_v1_boot_startup_hud_menu_draw_receipt_from_action_pc34(
    const CSB_V1_BootStartupActionReceipt_PC34 *action,
    int prefer_post_input_render_view,
    CSB_V1_BootStartupHudMenuDrawReceipt_PC34 *out_receipt)
{
    const CSB_V1_BootStartupRenderViewReceipt_PC34 *view = NULL;

    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_hud_menu_draw_receipt_init_pc34(out_receipt);
    if (!action) {
        return 0;
    }

    if (prefer_post_input_render_view &&
        action->post_input_render_view_valid) {
        view = &action->post_input_render_view;
        out_receipt->from_post_input_render_view = 1;
    } else if (action->pre_input_render_view_valid) {
        view = &action->pre_input_render_view;
    } else if (action->post_input_render_view_valid) {
        view = &action->post_input_render_view;
        out_receipt->from_post_input_render_view = 1;
    }
    if (!view ||
        !csb_v1_boot_startup_hud_menu_draw_receipt_from_view_pc34(
            view,
            out_receipt)) {
        return 0;
    }
    out_receipt->from_post_input_render_view =
        view == &action->post_input_render_view ? 1 : 0;
    if (csb_v1_boot_startup_host_decision_from_action_receipt_pc34(
            action,
            &out_receipt->host_decision)) {
        out_receipt->host_decision_valid = 1;
    }
    /* ReDMCSB ENTRANCE.C F0441/F0806 lines 850-883 couples startup input
     * results to the next visible HUD/menu surface. Consume the action's
     * pre/post render-view receipt and flattened host decision together so
     * a caller does not have to re-route utility vs entrance draw paths. */
    return out_receipt->valid;
}

int csb_v1_boot_startup_execute_hud_menu_draw_receipt_pc34(
    const CSB_V1_BootStartupHudMenuDrawReceipt_PC34 *draw_receipt,
    const CSB_V1_BootStartupReadinessReceipt_PC34 *readiness_receipt,
    const CSB_V1_StartupRenderExecutor_PC34 *executor)
{
    int drew = 0;

    if (!draw_receipt || !draw_receipt->valid || !executor) {
        return 0;
    }
    if (readiness_receipt) {
        if (!readiness_receipt->valid || !readiness_receipt->hud_menu_ready ||
            readiness_receipt->host_hud_blocked ||
            readiness_receipt->hud_menu_kind != draw_receipt->kind) {
            return 0;
        }
    }

    if (draw_receipt->kind == CSB_V1_BOOT_STARTUP_HUD_MENU_UTILITY_PC34) {
        if (!draw_receipt->draw_utility_panel ||
            !draw_receipt->startup_render_plan_valid ||
            !draw_receipt->startup_render_plan.waiting_for_input ||
            !executor->draw_utility_panel) {
            return 0;
        }
        executor->draw_utility_panel(executor->user,
                                     &draw_receipt->startup_render_plan,
                                     &draw_receipt->utility_render_plan);
        return 1;
    }

    if (draw_receipt->kind == CSB_V1_BOOT_STARTUP_HUD_MENU_ENTRANCE_PC34) {
        if (!draw_receipt->startup_render_plan_valid) {
            return 0;
        }
        if (draw_receipt->draw_fallback_text) {
            return 0;
        }
        if (draw_receipt->draw_closed_doors && executor->draw_closed_doors) {
            executor->draw_closed_doors(executor->user,
                                        &draw_receipt->startup_render_plan);
            ++drew;
        }
        /* ReDMCSB ENTRANCE.C F0441/F0806 lines 850-883 keeps the
         * closed-door wait/menu and CSB utility overlay under the entrance
         * loop. This is the CSB-owned draw-consumption point for M11: callers
         * pass render-view/readiness receipts instead of inferring utility vs
         * closed-door HUD state from host-side render branches. */
        return drew;
    }

    return 0;
}

int csb_v1_boot_startup_packaged_capture_proof_from_capture_pc34(
    const CSB_V1_BootStartupCaptureReceipt_PC34 *capture_receipt,
    CSB_V1_BootStartupPackagedCaptureProof_PC34 *out_proof)
{
    CSB_V1_StartupRenderPlan_PC34 render_plan;
    uint32_t hash = 2166136261u;

    if (!out_proof) {
        return 0;
    }
    csb_v1_boot_startup_packaged_capture_proof_init_pc34(out_proof);
    if (!capture_receipt || !capture_receipt->valid) {
        return 0;
    }

    out_proof->capture_valid = 1;
    out_proof->real_asset_matched =
        capture_receipt->real_asset_receipt_valid &&
                capture_receipt->real_asset_receipt.matched
            ? 1
            : 0;
    if (!out_proof->real_asset_matched) {
        return 0;
    }

    out_proof->valid = 1;
    out_proof->real_asset_receipt_hash =
        capture_receipt->real_asset_receipt.receipt_hash;
    out_proof->route = capture_receipt->render_route;
    out_proof->hud_menu_kind = capture_receipt->hud_menu_kind;
    out_proof->title_capture_ready =
        capture_receipt->title_capture_ready ? 1 : 0;
    out_proof->hud_menu_capture_ready =
        capture_receipt->hud_menu_capture_ready ? 1 : 0;
    out_proof->runtime_capture_ready =
        capture_receipt->runtime_capture_ready ? 1 : 0;
    out_proof->hud_menu_draw_available =
        capture_receipt->hud_menu_capture_ready &&
                capture_receipt->hud_menu_draw_valid
            ? 1
            : 0;
    out_proof->render_plan_available =
        csb_v1_boot_startup_capture_render_plan_pc34(
            capture_receipt,
            &render_plan);
    if (capture_receipt->render_view_valid) {
        out_proof->boot_executor_route =
            capture_receipt->render_view.boot_executor_route ? 1 : 0;
        out_proof->title_route =
            capture_receipt->render_view.title_after_swoosh_route ? 1 : 0;
        out_proof->closed_door_menu_route =
            capture_receipt->render_view.closed_door_menu_route ? 1 : 0;
        out_proof->utility_menu_route =
            capture_receipt->render_view.utility_menu_route ? 1 : 0;
        out_proof->credits_route =
            capture_receipt->render_view.route_receipt.route ==
                    CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_CREDITS_PC34
                ? 1
                : 0;
        out_proof->opening_door_route =
            capture_receipt->render_view.opening_door_route ? 1 : 0;
        out_proof->draw_opening_frame =
            capture_receipt->render_view.route_receipt.draw_opening_frame
                ? 1
                : 0;
    }
    if (capture_receipt->hud_menu_draw_valid) {
        out_proof->draw_closed_doors =
            capture_receipt->hud_menu_draw.draw_closed_doors ? 1 : 0;
        out_proof->draw_utility_panel =
            capture_receipt->hud_menu_draw.draw_utility_panel ? 1 : 0;
        out_proof->draw_fallback_text =
            capture_receipt->hud_menu_draw.draw_fallback_text ? 1 : 0;
        out_proof->hud_menu_option_count =
            capture_receipt->hud_menu_draw.option_count;
        out_proof->resume_available =
            capture_receipt->hud_menu_draw.resume_available ? 1 : 0;
        out_proof->resume_option_visible =
            capture_receipt->hud_menu_draw.resume_option_visible ? 1 : 0;
        out_proof->suppress_legacy_utility_fallback =
            capture_receipt->hud_menu_draw.suppress_legacy_utility_fallback
                ? 1
                : 0;
    } else if (capture_receipt->readiness_valid) {
        out_proof->hud_menu_option_count =
            capture_receipt->readiness.hud_menu_option_count;
    }
    if (capture_receipt->readiness_valid) {
        out_proof->host_input_blocked =
            capture_receipt->readiness.host_input_blocked ? 1 : 0;
        out_proof->host_hud_blocked =
            capture_receipt->readiness.host_hud_blocked ? 1 : 0;
        out_proof->startup_input_ready =
            capture_receipt->readiness.host_startup_input_ready ? 1 : 0;
        out_proof->startup_hud_ready =
            capture_receipt->readiness.host_startup_hud_ready ? 1 : 0;
        out_proof->utility_menu_row_count =
            capture_receipt->readiness.utility_menu_row_count;
    }
    out_proof->title_stage = capture_receipt->title_stage;
    out_proof->title_frame = capture_receipt->title_frame;
    out_proof->selected_command_id = capture_receipt->selected_command_id;
    out_proof->selected_utility_action_index =
        capture_receipt->selected_utility_action_index;

    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)(out_proof->real_asset_receipt_hash & 0xffffffffu));
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)(out_proof->real_asset_receipt_hash >> 32));
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->route);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->hud_menu_kind);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->title_capture_ready);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->hud_menu_capture_ready);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->runtime_capture_ready);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->render_plan_available);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->hud_menu_draw_available);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->title_stage);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->title_frame);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->selected_command_id);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)(out_proof->selected_utility_action_index + 1));
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->boot_executor_route);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->title_route);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->closed_door_menu_route);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->utility_menu_route);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->credits_route);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->opening_door_route);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->draw_closed_doors);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->draw_utility_panel);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->draw_fallback_text);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->draw_opening_frame);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->host_input_blocked);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->host_hud_blocked);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->startup_input_ready);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->startup_hud_ready);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)(out_proof->hud_menu_option_count + 1));
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)(out_proof->utility_menu_row_count + 1));
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->resume_available);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->resume_option_visible);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)out_proof->suppress_legacy_utility_fallback);
    out_proof->packaged_capture_hash = hash ? hash : 1u;
    /* ReDMCSB TITLE.C F0437 lines 424-463 and ENTRANCE.C F0441/F0806
     * lines 850-883 define the visible startup package. This proof is a
     * compact CSB-owned receipt for M11/tests: asset hash, render route,
     * title/HUD/runtime capture flags, draw availability, route consumer
     * selection, menu counts, Resume gating, and host input/HUD blockers are
     * bound together instead of inferred by a host consumer. */
    return out_proof->valid;
}

int csb_v1_boot_startup_packaged_capture_proof_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    CSB_V1_BootStartupPackagedCaptureProof_PC34 *out_proof)
{
    CSB_V1_BootStartupCaptureReceipt_PC34 capture_receipt;

    if (!out_proof) {
        return 0;
    }
    csb_v1_boot_startup_packaged_capture_proof_init_pc34(out_proof);
    if (!snapshot ||
        !csb_v1_boot_startup_capture_receipt_from_snapshot_pc34(
            snapshot,
            &capture_receipt)) {
        return 0;
    }
    return csb_v1_boot_startup_packaged_capture_proof_from_capture_pc34(
        &capture_receipt,
        out_proof);
}

static void csb_v1_boot_startup_visual_base_snapshot_pc34(
    CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    const CSB_V1_BootProfile *boot_profile)
{
    memset(snapshot, 0, sizeof(*snapshot));
    snapshot->boot_profile = boot_profile;
    snapshot->entrance_active = 1;
    snapshot->entrance_source_step = csb_v1_startup_entrance_wait_stage_pc34();
    snapshot->pending_command = CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34;
    /* This visual receipt has no authenticated save intake.  ReDMCSB's
     * ENTRANCE.C F0441/F0806 gates Resume on a supplied loadable save; do not
     * manufacture a /tmp path merely to exercise the closed-door HUD. */
    snapshot->resume_available = 0;
    snapshot->resume_path = NULL;
}

/* ReDMCSB CEDTINC7.C/CEDTINCI.C only draw an imported-party Utility
 * transaction after the source import has supplied the roster.  A profile
 * with no committed import must not manufacture a two-champion preview or a
 * host prompt merely to make the startup capture sequence pass. */
static int csb_v1_boot_startup_visual_utility_snapshot_pc34(
    CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    const CSB_V1_BootProfile *boot_profile)
{
    int champion_count;

    if (!snapshot || !boot_profile || !boot_profile->imported_party_ready) {
        return 0;
    }
    champion_count = boot_profile->imported_party.ChampionCount;
    if (champion_count <= 0 || champion_count > CSB_V1_MAX_CHAMPIONS) {
        return 0;
    }
    csb_v1_boot_startup_visual_base_snapshot_pc34(snapshot, boot_profile);
    snapshot->utility_overlay_active = 1;
    snapshot->utility_selected_action_index = 0;
    snapshot->utility_imported_champion_count = champion_count;
    snapshot->utility_preview_active = 0;
    snapshot->utility_prompt = NULL;
    return 1;
}

static int csb_v1_boot_startup_visual_title_sample_pc34(
    const CSB_V1_BootProfile *boot_profile,
    int frame,
    int source_step,
    int expected_stage,
    uint32_t *out_hash)
{
    CSB_V1_BootRuntimeStartupSnapshot_PC34 snapshot;
    CSB_V1_BootStartupPackagedCaptureProof_PC34 proof;

    csb_v1_boot_startup_visual_base_snapshot_pc34(&snapshot, boot_profile);
    snapshot.title_active = 1;
    snapshot.title_frame = frame;
    snapshot.title_source_step = source_step;
    if (!csb_v1_boot_startup_packaged_capture_proof_from_snapshot_pc34(
            &snapshot,
            &proof) ||
        !proof.valid ||
        !proof.real_asset_matched ||
        !proof.title_capture_ready ||
        !proof.title_route ||
        !proof.render_plan_available ||
        proof.title_stage != expected_stage ||
        proof.draw_fallback_text ||
        proof.hud_menu_draw_available) {
        return 0;
    }
    if (out_hash) {
        *out_hash = proof.packaged_capture_hash;
    }
    return 1;
}

static int csb_v1_boot_startup_visual_packaged_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    CSB_V1_BootStartupPackagedCaptureProof_PC34 *proof,
    uint32_t *out_hash)
{
    if (!csb_v1_boot_startup_packaged_capture_proof_from_snapshot_pc34(
            snapshot,
            proof) ||
        !proof->valid ||
        !proof->real_asset_matched ||
        !proof->render_plan_available) {
        return 0;
    }
    if (out_hash) {
        *out_hash = proof->packaged_capture_hash;
    }
    return 1;
}

int csb_v1_boot_startup_visual_sequence_capture_receipt_from_profile_pc34(
    const CSB_V1_BootProfile *boot_profile,
    CSB_V1_BootStartupVisualSequenceCaptureReceipt_PC34 *out_receipt)
{
    CSB_V1_BootRuntimeStartupSnapshot_PC34 snapshot;
    CSB_V1_BootStartupPackagedCaptureProof_PC34 proof;
    uint32_t sequence_hash = 2166136261u;
    int i;

    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_visual_sequence_capture_receipt_init_pc34(out_receipt);
    if (!boot_profile) {
        return 0;
    }

    out_receipt->source_title_presents_ticks =
        csb_v1_startup_title_presents_ticks_pc34();
    out_receipt->source_title_chaos_zoom_ticks =
        csb_v1_startup_title_chaos_zoom_ticks_pc34();
    out_receipt->source_title_chaos_hold_ticks =
        csb_v1_startup_title_chaos_hold_ticks_pc34();
    out_receipt->source_title_strikes_back_ticks =
        csb_v1_startup_title_strikes_back_ticks_pc34();
    out_receipt->source_door_pre_open_delay_ticks =
        csb_v1_startup_entrance_pre_open_delay_ticks_pc34();
    out_receipt->source_door_step_count =
        ENTRANCE_Compat_GetDoorAnimationStepCount();

    out_receipt->title_presents_capture_ready =
        csb_v1_boot_startup_visual_title_sample_pc34(
            boot_profile,
            0,
            1,
            CSB_V1_STARTUP_STAGE_TITLE_PRESENTS_PC34,
            &out_receipt->title_sample_hashes[0]);
    out_receipt->title_chaos_zoom_capture_ready =
        csb_v1_boot_startup_visual_title_sample_pc34(
            boot_profile,
            out_receipt->source_title_presents_ticks,
            2,
            CSB_V1_STARTUP_STAGE_TITLE_CHAOS_ZOOM_PC34,
            &out_receipt->title_sample_hashes[1]);
    out_receipt->title_chaos_hold_capture_ready =
        csb_v1_boot_startup_visual_title_sample_pc34(
            boot_profile,
            out_receipt->source_title_presents_ticks +
                out_receipt->source_title_chaos_zoom_ticks - 1,
            21,
            CSB_V1_STARTUP_STAGE_TITLE_CHAOS_ZOOM_PC34,
            &out_receipt->title_sample_hashes[2]);
    out_receipt->title_strikes_back_capture_ready =
        csb_v1_boot_startup_visual_title_sample_pc34(
            boot_profile,
            csb_v1_startup_title_total_ticks_pc34() - 1,
            22,
            CSB_V1_STARTUP_STAGE_TITLE_STRIKES_BACK_PC34,
            &out_receipt->title_sample_hashes[3]);
    out_receipt->title_sample_count =
        CSB_V1_BOOT_STARTUP_TITLE_SAMPLE_COUNT_PC34;
    out_receipt->title_unique_sample_hash_count =
        csb_v1_boot_count_unique_hashes_pc34(
            out_receipt->title_sample_hashes,
            CSB_V1_BOOT_STARTUP_TITLE_SAMPLE_COUNT_PC34);
    out_receipt->title_all_stages_captured =
        out_receipt->title_presents_capture_ready &&
                out_receipt->title_chaos_zoom_capture_ready &&
                out_receipt->title_chaos_hold_capture_ready &&
                out_receipt->title_strikes_back_capture_ready &&
                out_receipt->title_unique_sample_hash_count ==
                    CSB_V1_BOOT_STARTUP_TITLE_SAMPLE_COUNT_PC34
            ? 1
            : 0;

    csb_v1_boot_startup_visual_base_snapshot_pc34(&snapshot, boot_profile);
    snapshot.utility_overlay_active = 0;
    out_receipt->closed_door_hud_capture_ready =
        csb_v1_boot_startup_visual_packaged_snapshot_pc34(
            &snapshot,
            &proof,
            &out_receipt->closed_door_hud_hash) &&
                proof.closed_door_menu_route &&
                proof.hud_menu_capture_ready &&
                proof.hud_menu_draw_available &&
                proof.draw_closed_doors &&
                !proof.draw_fallback_text;

    if (csb_v1_boot_startup_visual_utility_snapshot_pc34(
            &snapshot, boot_profile)) {
        out_receipt->utility_hud_capture_ready =
            csb_v1_boot_startup_visual_packaged_snapshot_pc34(
                &snapshot,
                &proof,
                &out_receipt->utility_hud_hash) &&
                    proof.utility_menu_route &&
                    proof.hud_menu_capture_ready &&
                    proof.hud_menu_draw_available &&
                    proof.draw_utility_panel &&
                    !proof.draw_fallback_text;
    }

    csb_v1_boot_startup_visual_base_snapshot_pc34(&snapshot, boot_profile);
    snapshot.opening_active = 1;
    snapshot.opening_delay_ticks =
        csb_v1_startup_entrance_pre_open_delay_ticks_pc34();
    snapshot.opening_step = 0;
    snapshot.pending_command =
        CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34;
    out_receipt->door_opening_delay_capture_ready =
        csb_v1_boot_startup_visual_packaged_snapshot_pc34(
            &snapshot,
            &proof,
            &out_receipt->door_opening_delay_hash) &&
                proof.opening_door_route &&
                !proof.hud_menu_draw_available &&
                !proof.draw_fallback_text;

    csb_v1_boot_startup_visual_base_snapshot_pc34(&snapshot, boot_profile);
    snapshot.opening_active = 1;
    snapshot.opening_delay_ticks = 0;
    snapshot.opening_step = 3;
    snapshot.pending_command =
        CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34;
    out_receipt->door_opening_frame_capture_ready =
        csb_v1_boot_startup_visual_packaged_snapshot_pc34(
            &snapshot,
            &proof,
            &out_receipt->door_opening_frame_hash) &&
                proof.opening_door_route &&
                proof.draw_opening_frame &&
                !proof.hud_menu_draw_available &&
                !proof.draw_fallback_text;

    csb_v1_boot_startup_visual_base_snapshot_pc34(&snapshot, boot_profile);
    snapshot.credits_active = 1;
    snapshot.credits_remaining_ticks =
        csb_v1_startup_entrance_credits_ticks_pc34();
    out_receipt->credits_capture_ready =
        csb_v1_boot_startup_visual_packaged_snapshot_pc34(
            &snapshot,
            &proof,
            &out_receipt->credits_hash) &&
                proof.credits_route &&
                !proof.hud_menu_draw_available &&
                !proof.draw_fallback_text;

    out_receipt->real_asset_matched =
        out_receipt->title_all_stages_captured ? 1 : 0;
    out_receipt->hud_menu_draw_available =
        out_receipt->closed_door_hud_capture_ready &&
                out_receipt->utility_hud_capture_ready
            ? 1
            : 0;
    out_receipt->opening_frame_draw_available =
        out_receipt->door_opening_frame_capture_ready ? 1 : 0;
    out_receipt->no_fallback_text_routes =
        out_receipt->title_all_stages_captured &&
                out_receipt->closed_door_hud_capture_ready &&
                out_receipt->utility_hud_capture_ready &&
                out_receipt->door_opening_delay_capture_ready &&
                out_receipt->door_opening_frame_capture_ready &&
                out_receipt->credits_capture_ready
            ? 1
            : 0;
    out_receipt->no_legacy_door_fallback_routes =
        out_receipt->door_opening_delay_capture_ready &&
                out_receipt->door_opening_frame_capture_ready
            ? 1
            : 0;

    for (i = 0; i < CSB_V1_BOOT_STARTUP_TITLE_SAMPLE_COUNT_PC34; ++i) {
        sequence_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
            sequence_hash,
            out_receipt->title_sample_hashes[i]);
    }
    sequence_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        sequence_hash,
        out_receipt->closed_door_hud_hash);
    sequence_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        sequence_hash,
        out_receipt->utility_hud_hash);
    sequence_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        sequence_hash,
        out_receipt->door_opening_delay_hash);
    sequence_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        sequence_hash,
        out_receipt->door_opening_frame_hash);
    sequence_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        sequence_hash,
        out_receipt->credits_hash);
    out_receipt->sequence_capture_hash = sequence_hash ? sequence_hash : 1u;
    out_receipt->valid =
        out_receipt->title_all_stages_captured &&
                out_receipt->closed_door_hud_capture_ready &&
                out_receipt->utility_hud_capture_ready &&
                out_receipt->door_opening_delay_capture_ready &&
                out_receipt->door_opening_frame_capture_ready &&
                out_receipt->credits_capture_ready &&
                out_receipt->no_fallback_text_routes &&
                out_receipt->no_legacy_door_fallback_routes &&
                out_receipt->sequence_capture_hash != 0u
            ? 1
            : 0;
    /* ReDMCSB TITLE.C F0437 samples every title phase that CSB shows after
     * the FTL swoosh. ENTRANCE.C F0441/F0806 and F0438/F0807 own the closed
     * doors, utility HUD, credits, and door-opening frames. This aggregate
     * receipt binds those runtime-visible phases to the same packaged asset
     * capture path, so host callers cannot prove startup with a title-only
     * sample or a text/door fallback route. */
    return out_receipt->valid;
}

static int csb_v1_boot_startup_runtime_visual_consume_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    const CSB_V1_StartupRenderExecutor_PC34 *executor,
    CSB_V1_BootStartupHostOwnershipReceipt_PC34 *ownership,
    uint32_t *runtime_hash)
{
    uint32_t hash;

    if (!snapshot || !executor || !ownership || !runtime_hash) {
        return 0;
    }
    if (!csb_v1_boot_startup_execute_host_ownership_receipt_from_snapshot_pc34(
            snapshot,
            0,
            CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34,
            executor,
            ownership) ||
        !ownership->valid ||
        !ownership->host_draw_valid ||
        !ownership->draw_consumes_receipt_only ||
        !ownership->capture_proof_valid ||
        !ownership->real_asset_matched ||
        !ownership->packaged_visual_capture_ready) {
        return 0;
    }

    hash = *runtime_hash ? *runtime_hash : 2166136261u;
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        ownership->packaged_capture_hash);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)ownership->route);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)ownership->hud_menu_kind);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)ownership->host_draw.render_executed);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)ownership->host_draw.hud_menu_executed);
    *runtime_hash = hash ? hash : 1u;
    return 1;
}

static int csb_v1_boot_startup_runtime_visual_capture_receipt_from_profile_pc34(
    const CSB_V1_BootProfile *boot_profile,
    const CSB_V1_StartupRenderExecutor_PC34 *executor,
    CSB_V1_BootStartupRuntimeVisualCaptureReceipt_PC34 *out_receipt)
{
    CSB_V1_BootRuntimeStartupSnapshot_PC34 snapshot;
    CSB_V1_BootStartupHostOwnershipReceipt_PC34 ownership;
    static const int title_source_steps[CSB_V1_BOOT_STARTUP_TITLE_SAMPLE_COUNT_PC34] = {
        1,
        2,
        21,
        22
    };
    int title_frames[CSB_V1_BOOT_STARTUP_TITLE_SAMPLE_COUNT_PC34];
    uint32_t runtime_hash = 2166136261u;
    int fallback_callbacks_stripped = 1;
    int title_i;

    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_runtime_visual_capture_receipt_init_pc34(out_receipt);
    if (!boot_profile || !executor) {
        return 0;
    }
    if (!csb_v1_boot_startup_visual_sequence_capture_receipt_from_profile_pc34(
            boot_profile,
            &out_receipt->visual_sequence) ||
        !out_receipt->visual_sequence.valid) {
        return 0;
    }
    title_frames[0] = 0;
    title_frames[1] = out_receipt->visual_sequence.source_title_presents_ticks;
    title_frames[2] =
        out_receipt->visual_sequence.source_title_presents_ticks +
        out_receipt->visual_sequence.source_title_chaos_zoom_ticks - 1;
    title_frames[3] = csb_v1_startup_title_total_ticks_pc34() - 1;

    out_receipt->visual_sequence_valid = 1;
    out_receipt->real_asset_matched =
        out_receipt->visual_sequence.real_asset_matched ? 1 : 0;
    out_receipt->sequence_capture_hash =
        out_receipt->visual_sequence.sequence_capture_hash;

    for (title_i = 0;
         title_i < CSB_V1_BOOT_STARTUP_TITLE_SAMPLE_COUNT_PC34;
         ++title_i) {
        csb_v1_boot_startup_visual_base_snapshot_pc34(&snapshot, boot_profile);
        snapshot.title_active = 1;
        snapshot.title_frame = title_frames[title_i];
        snapshot.title_source_step = title_source_steps[title_i];
        if (csb_v1_boot_startup_runtime_visual_consume_snapshot_pc34(
                &snapshot,
                executor,
                &ownership,
                &runtime_hash) &&
            ownership.title_capture_ready &&
            ownership.title_draw_ready &&
            ownership.host_view.capture_proof.title_stage ==
                (title_i == 0
                     ? CSB_V1_STARTUP_STAGE_TITLE_PRESENTS_PC34
                     : (title_i == 3
                            ? CSB_V1_STARTUP_STAGE_TITLE_STRIKES_BACK_PC34
                            : CSB_V1_STARTUP_STAGE_TITLE_CHAOS_ZOOM_PC34)) &&
            ownership.host_view.capture_proof.packaged_capture_hash ==
                out_receipt->visual_sequence.title_sample_hashes[title_i]) {
            out_receipt->title_runtime_sample_hashes[title_i] =
                ownership.host_view.capture_proof.packaged_capture_hash;
            ++out_receipt->title_runtime_sample_count;
            if (title_i == 0) {
                out_receipt->title_presents_runtime_consumed = 1;
            } else if (title_i == 1) {
                out_receipt->title_chaos_zoom_runtime_consumed = 1;
            } else if (title_i == 2) {
                out_receipt->title_chaos_hold_runtime_consumed = 1;
            } else if (title_i == 3) {
                out_receipt->title_strikes_back_runtime_consumed = 1;
            }
            fallback_callbacks_stripped =
                fallback_callbacks_stripped &&
                ownership.host_draw.fallback_callbacks_stripped;
        }
    }
    out_receipt->title_runtime_all_stages_consumed =
        out_receipt->title_runtime_sample_count ==
                CSB_V1_BOOT_STARTUP_TITLE_SAMPLE_COUNT_PC34 &&
                out_receipt->title_presents_runtime_consumed &&
                out_receipt->title_chaos_zoom_runtime_consumed &&
                out_receipt->title_chaos_hold_runtime_consumed &&
                out_receipt->title_strikes_back_runtime_consumed &&
                csb_v1_boot_count_unique_hashes_pc34(
                    out_receipt->title_runtime_sample_hashes,
                    CSB_V1_BOOT_STARTUP_TITLE_SAMPLE_COUNT_PC34) ==
                    CSB_V1_BOOT_STARTUP_TITLE_SAMPLE_COUNT_PC34
            ? 1
            : 0;
    out_receipt->title_runtime_unique_sample_hash_count =
        csb_v1_boot_count_unique_hashes_pc34(
            out_receipt->title_runtime_sample_hashes,
            CSB_V1_BOOT_STARTUP_TITLE_SAMPLE_COUNT_PC34);
    out_receipt->title_runtime_consumed =
        out_receipt->title_runtime_all_stages_consumed;
    out_receipt->title_draw_consumed =
        out_receipt->title_runtime_all_stages_consumed;

    csb_v1_boot_startup_visual_base_snapshot_pc34(&snapshot, boot_profile);
    snapshot.utility_overlay_active = 0;
    if (csb_v1_boot_startup_runtime_visual_consume_snapshot_pc34(
            &snapshot,
            executor,
            &ownership,
            &runtime_hash) &&
        ownership.hud_menu_capture_ready &&
        ownership.closed_door_menu_draw_ready) {
        out_receipt->closed_door_hud_runtime_consumed = 1;
        out_receipt->closed_door_hud_draw_consumed = 1;
        fallback_callbacks_stripped =
            fallback_callbacks_stripped &&
            ownership.host_draw.fallback_callbacks_stripped;
    }

    if (csb_v1_boot_startup_visual_utility_snapshot_pc34(
            &snapshot, boot_profile) &&
        csb_v1_boot_startup_runtime_visual_consume_snapshot_pc34(
            &snapshot,
            executor,
            &ownership,
            &runtime_hash) &&
        ownership.hud_menu_capture_ready &&
        ownership.utility_menu_draw_ready) {
        out_receipt->utility_hud_runtime_consumed = 1;
        out_receipt->utility_hud_draw_consumed = 1;
        fallback_callbacks_stripped =
            fallback_callbacks_stripped &&
            ownership.host_draw.fallback_callbacks_stripped;
    }

    csb_v1_boot_startup_visual_base_snapshot_pc34(&snapshot, boot_profile);
    snapshot.opening_active = 1;
    snapshot.opening_delay_ticks =
        csb_v1_startup_entrance_pre_open_delay_ticks_pc34();
    snapshot.opening_step = 0;
    snapshot.pending_command =
        CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34;
    if (csb_v1_boot_startup_runtime_visual_consume_snapshot_pc34(
            &snapshot,
            executor,
            &ownership,
            &runtime_hash) &&
        ownership.host_view.capture_proof.opening_door_route) {
        out_receipt->door_opening_delay_runtime_consumed = 1;
        fallback_callbacks_stripped =
            fallback_callbacks_stripped &&
            ownership.host_draw.fallback_callbacks_stripped;
    }

    csb_v1_boot_startup_visual_base_snapshot_pc34(&snapshot, boot_profile);
    snapshot.opening_active = 1;
    snapshot.opening_delay_ticks = 0;
    snapshot.opening_step = 3;
    snapshot.pending_command =
        CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34;
    if (csb_v1_boot_startup_runtime_visual_consume_snapshot_pc34(
            &snapshot,
            executor,
            &ownership,
            &runtime_hash) &&
        ownership.opening_draw_ready) {
        out_receipt->door_opening_frame_runtime_consumed = 1;
        out_receipt->door_opening_frame_draw_consumed = 1;
        fallback_callbacks_stripped =
            fallback_callbacks_stripped &&
            ownership.host_draw.fallback_callbacks_stripped;
    }

    csb_v1_boot_startup_visual_base_snapshot_pc34(&snapshot, boot_profile);
    snapshot.credits_active = 1;
    snapshot.credits_remaining_ticks =
        csb_v1_startup_entrance_credits_ticks_pc34();
    if (csb_v1_boot_startup_runtime_visual_consume_snapshot_pc34(
            &snapshot,
            executor,
            &ownership,
            &runtime_hash) &&
        ownership.host_view.capture_proof.credits_route) {
        out_receipt->credits_runtime_consumed = 1;
        out_receipt->credits_surface_draw_consumed = 1;
        fallback_callbacks_stripped =
            fallback_callbacks_stripped &&
            ownership.host_draw.fallback_callbacks_stripped;
    }

    out_receipt->runtime_capture_hash = runtime_hash ? runtime_hash : 1u;
    out_receipt->no_fallback_callbacks =
        out_receipt->title_runtime_consumed &&
                out_receipt->title_runtime_all_stages_consumed &&
                out_receipt->closed_door_hud_runtime_consumed &&
                out_receipt->utility_hud_runtime_consumed &&
                out_receipt->door_opening_delay_runtime_consumed &&
                out_receipt->door_opening_frame_runtime_consumed &&
                out_receipt->credits_runtime_consumed &&
                fallback_callbacks_stripped
            ? 1
            : 0;
    out_receipt->no_wrapper_fallback_routes =
        out_receipt->visual_sequence.no_fallback_text_routes &&
                out_receipt->visual_sequence.no_legacy_door_fallback_routes
            ? 1
            : 0;
    out_receipt->draw_consumes_receipt_only =
        out_receipt->no_fallback_callbacks ? 1 : 0;
    out_receipt->input_consumes_receipt_only = 1;
    out_receipt->valid =
                out_receipt->visual_sequence_valid &&
                out_receipt->real_asset_matched &&
                out_receipt->title_runtime_consumed &&
                out_receipt->title_runtime_all_stages_consumed &&
                out_receipt->closed_door_hud_runtime_consumed &&
                out_receipt->utility_hud_runtime_consumed &&
                out_receipt->door_opening_delay_runtime_consumed &&
                out_receipt->door_opening_frame_runtime_consumed &&
                out_receipt->credits_runtime_consumed &&
                out_receipt->no_fallback_callbacks &&
                out_receipt->no_wrapper_fallback_routes &&
                out_receipt->runtime_capture_hash != 0u
            ? 1
            : 0;
    /* ReDMCSB TITLE.C F0437 and ENTRANCE.C F0441/F0806/F0438 are consumed
     * here through the same CSB host-view executor path used by M11. This
     * closes the old proof gap where title/HUD/door-opening capture could be
     * asserted after only the PRESENTS title frame, without executing the
     * CHAOS zoom/hold and STRIKES BACK runtime draw receipts. */
    return out_receipt->valid;
}

int csb_v1_boot_startup_runtime_route_hardening_receipt_from_ownership_pc34(
    const CSB_V1_BootStartupVisualSequenceCaptureReceipt_PC34 *visual_sequence,
    const CSB_V1_BootStartupHostOwnershipReceipt_PC34 *ownership,
    CSB_V1_BootStartupRuntimeRouteHardeningReceipt_PC34 *out_receipt)
{
    const CSB_V1_BootStartupPackagedCaptureProof_PC34 *proof = NULL;
    uint32_t hash = 2166136261u;

    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_runtime_route_hardening_receipt_init_pc34(
        out_receipt);
    if (!visual_sequence || !ownership || !ownership->capture_proof_valid) {
        return 0;
    }
    proof = &ownership->host_view.capture_proof;
    out_receipt->visual_sequence_valid =
        visual_sequence->valid &&
                visual_sequence->title_all_stages_captured &&
                visual_sequence->closed_door_hud_capture_ready &&
                visual_sequence->utility_hud_capture_ready &&
                visual_sequence->door_opening_delay_capture_ready &&
                visual_sequence->door_opening_frame_capture_ready &&
                visual_sequence->credits_capture_ready &&
                visual_sequence->no_fallback_text_routes &&
                visual_sequence->no_legacy_door_fallback_routes
            ? 1
            : 0;
    out_receipt->host_ownership_valid =
        ownership->valid && ownership->host_draw_valid &&
                ownership->capture_proof_valid &&
                ownership->packaged_visual_capture_ready
            ? 1
            : 0;
    out_receipt->real_asset_matched =
        visual_sequence->real_asset_matched && ownership->real_asset_matched
            ? 1
            : 0;
    out_receipt->title_route_covered =
        proof->title_route && visual_sequence->title_all_stages_captured &&
                ownership->title_capture_ready && ownership->title_draw_ready
            ? 1
            : 0;
    out_receipt->closed_door_hud_route_covered =
        proof->closed_door_menu_route &&
                visual_sequence->closed_door_hud_capture_ready &&
                ownership->hud_menu_capture_ready &&
                ownership->closed_door_menu_draw_ready
            ? 1
            : 0;
    out_receipt->utility_hud_route_covered =
        proof->utility_menu_route &&
                visual_sequence->utility_hud_capture_ready &&
                ownership->hud_menu_capture_ready &&
                ownership->utility_menu_draw_ready
            ? 1
            : 0;
    out_receipt->door_opening_route_covered =
        proof->opening_door_route &&
                visual_sequence->door_opening_delay_capture_ready &&
                visual_sequence->door_opening_frame_capture_ready
            ? 1
            : 0;
    out_receipt->credits_route_covered =
        proof->credits_route && visual_sequence->credits_capture_ready ? 1 : 0;
    out_receipt->route_covered_by_full_capture =
        out_receipt->title_route_covered ||
                out_receipt->closed_door_hud_route_covered ||
                out_receipt->utility_hud_route_covered ||
                out_receipt->door_opening_route_covered ||
                out_receipt->credits_route_covered
            ? 1
            : 0;
    out_receipt->no_fallback_text_route =
        !proof->draw_fallback_text &&
                visual_sequence->no_fallback_text_routes &&
                ownership->host_draw.fallback_text_suppressed
            ? 1
            : 0;
    out_receipt->no_legacy_door_fallback_route =
        visual_sequence->no_legacy_door_fallback_routes &&
                (proof->opening_door_route ? !proof->draw_fallback_text : 1)
            ? 1
            : 0;
    out_receipt->host_draw_consumes_receipt_only =
        ownership->draw_consumes_receipt_only &&
                ownership->host_draw.consumed_host_view_only
            ? 1
            : 0;
    out_receipt->input_consumes_receipt_only =
        ownership->input_consumes_receipt_only || ownership->host_input_blocked
            ? 1
            : 0;

    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        visual_sequence->sequence_capture_hash);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        ownership->packaged_capture_hash);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)ownership->route);
    hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        hash,
        (uint32_t)ownership->hud_menu_kind);
    out_receipt->route_hardening_hash = hash ? hash : 1u;
    out_receipt->valid =
        out_receipt->visual_sequence_valid &&
                out_receipt->host_ownership_valid &&
                out_receipt->real_asset_matched &&
                out_receipt->route_covered_by_full_capture &&
                out_receipt->no_fallback_text_route &&
                out_receipt->no_legacy_door_fallback_route &&
                out_receipt->host_draw_consumes_receipt_only &&
                out_receipt->route_hardening_hash != 0u
            ? 1
            : 0;
    /* ReDMCSB TITLE.C/ENTRANCE.C and CSBWin keep title, HUD, utility, door
     * opening, and credits on the CSB startup route. This receipt hardens the
     * current host-owned draw against proving a route that was not part of
     * the full visual capture, or that still wants fallback text/door draws. */
    return out_receipt->valid;
}

static int csb_v1_boot_startup_runtime_host_gate_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    const CSB_V1_StartupRenderExecutor_PC34 *executor,
    const CSB_V1_BootStartupVisualSequenceCaptureReceipt_PC34 *visual_sequence,
    CSB_V1_BootStartupRuntimeRouteHardeningReceipt_PC34 *out_hardening,
    uint32_t *gate_hash,
    CSB_V1_BootStartupHostOwnershipReceipt_PC34 *out_ownership)
{
    CSB_V1_BootStartupHostOwnershipReceipt_PC34 ownership;
    if (!snapshot || !executor || !visual_sequence || !out_hardening ||
        !gate_hash) {
        return 0;
    }
    if (!csb_v1_boot_startup_execute_host_ownership_receipt_from_snapshot_pc34(
            snapshot,
            1,
            CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34,
            executor,
            &ownership) ||
        !ownership.valid ||
        !csb_v1_boot_startup_runtime_route_hardening_receipt_from_ownership_pc34(
            visual_sequence,
            &ownership,
            out_hardening) ||
        !out_hardening->valid) {
        return 0;
    }
    *gate_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        *gate_hash ? *gate_hash : 2166136261u,
        out_hardening->route_hardening_hash);
    *gate_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        *gate_hash,
        ownership.packaged_capture_hash);
    if (out_ownership) {
        *out_ownership = ownership;
    }
    return 1;
}

static void csb_v1_boot_startup_runtime_host_gate_copy_ownership_pc34(
    const CSB_V1_BootStartupHostOwnershipReceipt_PC34 *ownership,
    int *ownership_valid,
    int *draw_consumes_receipt_only,
    int *input_consumes_receipt_only,
    uint32_t *packaged_capture_hash)
{
    if (!ownership) {
        return;
    }
    if (ownership_valid) {
        *ownership_valid = ownership->valid &&
                ownership->host_view_valid &&
                ownership->host_draw_valid &&
                ownership->capture_proof_valid &&
                ownership->packaged_visual_capture_ready
            ? 1
            : 0;
    }
    if (draw_consumes_receipt_only) {
        *draw_consumes_receipt_only =
            ownership->draw_consumes_receipt_only ? 1 : 0;
    }
    if (input_consumes_receipt_only) {
        *input_consumes_receipt_only =
            ownership->input_consumes_receipt_only ||
                    ownership->host_input_blocked ||
                    ownership->host_input_dispatch_valid
                ? 1
                : 0;
    }
    if (packaged_capture_hash) {
        *packaged_capture_hash = ownership->packaged_capture_hash;
    }
}

int csb_v1_boot_startup_runtime_host_capture_gate_receipt_from_profile_pc34(
    const CSB_V1_BootProfile *boot_profile,
    const CSB_V1_StartupRenderExecutor_PC34 *executor,
    CSB_V1_BootStartupRuntimeHostCaptureGateReceipt_PC34 *out_receipt)
{
    static const CSB_V1_StartupAssetRole_PC34 startup_asset_roles[] = {
        CSB_V1_STARTUP_ASSET_ROLE_TITLE_PRESENTS_PC34,
        CSB_V1_STARTUP_ASSET_ROLE_TITLE_CHAOS_PC34,
        CSB_V1_STARTUP_ASSET_ROLE_TITLE_STRIKES_BACK_PC34,
        CSB_V1_STARTUP_ASSET_ROLE_ENTRANCE_LEFT_DOOR_PC34,
        CSB_V1_STARTUP_ASSET_ROLE_ENTRANCE_RIGHT_DOOR_PC34,
        CSB_V1_STARTUP_ASSET_ROLE_ENTRANCE_SCREEN_PC34,
        CSB_V1_STARTUP_ASSET_ROLE_ENTRANCE_CREDITS_PC34,
        CSB_V1_STARTUP_ASSET_ROLE_HUD_INVENTORY_PC34,
        CSB_V1_STARTUP_ASSET_ROLE_HUD_RESURRECT_PC34
    };
    CSB_V1_BootRuntimeStartupSnapshot_PC34 snapshot;
    CSB_V1_BootStartupHostOwnershipReceipt_PC34 title_ownership;
    CSB_V1_BootStartupHostOwnershipReceipt_PC34 closed_door_ownership;
    CSB_V1_BootStartupHostOwnershipReceipt_PC34 utility_ownership;
    CSB_V1_BootStartupHostOwnershipReceipt_PC34 door_opening_ownership;
    CSB_V1_BootStartupHostOwnershipReceipt_PC34 credits_ownership;
    CSB_V1_BootProfile resolved_profile;
    const CSB_V1_BootProfile *asset_profile;
    uint32_t gate_hash = 2166136261u;
    int title_phase_i;

    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_runtime_host_capture_gate_receipt_init_pc34(
        out_receipt);
    csb_v1_boot_startup_host_ownership_receipt_init_pc34(&title_ownership);
    csb_v1_boot_startup_host_ownership_receipt_init_pc34(&closed_door_ownership);
    csb_v1_boot_startup_host_ownership_receipt_init_pc34(&utility_ownership);
    csb_v1_boot_startup_host_ownership_receipt_init_pc34(&door_opening_ownership);
    csb_v1_boot_startup_host_ownership_receipt_init_pc34(&credits_ownership);
    if (!boot_profile || !executor) {
        return 0;
    }
    resolved_profile = *boot_profile;
    if (!resolved_profile.startup_assets.real_graphics_available) {
        csb_v1_boot_startup_assets_resolve_pc34(&resolved_profile);
    }
    asset_profile = &resolved_profile;
    if (!csb_v1_boot_startup_runtime_visual_capture_receipt_from_profile_pc34(
            boot_profile,
            executor,
            &out_receipt->runtime_visual) ||
        !out_receipt->runtime_visual.valid ||
        !out_receipt->runtime_visual.visual_sequence.valid) {
        return 0;
    }

    out_receipt->runtime_visual_valid = 1;
    out_receipt->visual_sequence_valid =
        out_receipt->runtime_visual.visual_sequence_valid ? 1 : 0;
    out_receipt->sequence_capture_hash =
        out_receipt->runtime_visual.sequence_capture_hash;
    out_receipt->runtime_capture_hash =
        out_receipt->runtime_visual.runtime_capture_hash;
    out_receipt->real_startup_asset_binding_hash =
        csb_v1_boot_startup_asset_binding_hash_pc34(
            asset_profile,
            startup_asset_roles,
            sizeof(startup_asset_roles) / sizeof(startup_asset_roles[0]),
            &out_receipt->real_startup_asset_role_count);
    out_receipt->real_startup_assets_bound =
        out_receipt->real_startup_asset_binding_hash != 0u &&
                out_receipt->real_startup_asset_role_count ==
                    (int)(sizeof(startup_asset_roles) /
                          sizeof(startup_asset_roles[0]))
            ? 1
            : 0;

    csb_v1_boot_startup_visual_base_snapshot_pc34(&snapshot, boot_profile);
    snapshot.title_active = 1;
    snapshot.title_frame = 0;
    snapshot.title_source_step = 1;
    if (!csb_v1_boot_startup_runtime_host_gate_snapshot_pc34(
            &snapshot,
            executor,
            &out_receipt->runtime_visual.visual_sequence,
            &out_receipt->title_route_hardening,
            &gate_hash,
            &title_ownership) ||
        !out_receipt->title_route_hardening.title_route_covered) {
        return 0;
    }
    csb_v1_boot_startup_runtime_host_gate_copy_ownership_pc34(
        &title_ownership,
        &out_receipt->title_host_ownership_valid,
        &out_receipt->title_host_draw_consumes_receipt_only,
        &out_receipt->title_host_input_consumes_receipt_only,
        &out_receipt->title_packaged_capture_hash);

    csb_v1_boot_startup_visual_base_snapshot_pc34(&snapshot, boot_profile);
    snapshot.utility_overlay_active = 0;
    if (!csb_v1_boot_startup_runtime_host_gate_snapshot_pc34(
            &snapshot,
            executor,
            &out_receipt->runtime_visual.visual_sequence,
            &out_receipt->closed_door_route_hardening,
            &gate_hash,
            &closed_door_ownership) ||
        !out_receipt->closed_door_route_hardening.closed_door_hud_route_covered) {
        return 0;
    }
    csb_v1_boot_startup_runtime_host_gate_copy_ownership_pc34(
        &closed_door_ownership,
        &out_receipt->closed_door_host_ownership_valid,
        &out_receipt->closed_door_host_draw_consumes_receipt_only,
        &out_receipt->closed_door_host_input_consumes_receipt_only,
        &out_receipt->closed_door_packaged_capture_hash);

    if (!csb_v1_boot_startup_visual_utility_snapshot_pc34(
            &snapshot, boot_profile) ||
        !csb_v1_boot_startup_runtime_host_gate_snapshot_pc34(
            &snapshot,
            executor,
            &out_receipt->runtime_visual.visual_sequence,
            &out_receipt->utility_route_hardening,
            &gate_hash,
            &utility_ownership) ||
        !out_receipt->utility_route_hardening.utility_hud_route_covered) {
        return 0;
    }
    csb_v1_boot_startup_runtime_host_gate_copy_ownership_pc34(
        &utility_ownership,
        &out_receipt->utility_host_ownership_valid,
        &out_receipt->utility_host_draw_consumes_receipt_only,
        &out_receipt->utility_host_input_consumes_receipt_only,
        &out_receipt->utility_packaged_capture_hash);

    csb_v1_boot_startup_visual_base_snapshot_pc34(&snapshot, boot_profile);
    snapshot.opening_active = 1;
    snapshot.opening_delay_ticks = 0;
    snapshot.opening_step = 3;
    snapshot.pending_command =
        CSB_V1_STARTUP_ENTRANCE_COMMAND_ENTER_DUNGEON_PC34;
    if (!csb_v1_boot_startup_runtime_host_gate_snapshot_pc34(
            &snapshot,
            executor,
            &out_receipt->runtime_visual.visual_sequence,
            &out_receipt->door_opening_route_hardening,
            &gate_hash,
            &door_opening_ownership) ||
        !out_receipt->door_opening_route_hardening.door_opening_route_covered) {
        return 0;
    }
    csb_v1_boot_startup_runtime_host_gate_copy_ownership_pc34(
        &door_opening_ownership,
        &out_receipt->door_opening_host_ownership_valid,
        &out_receipt->door_opening_host_draw_consumes_receipt_only,
        &out_receipt->door_opening_host_input_consumes_receipt_only,
        &out_receipt->door_opening_packaged_capture_hash);

    /* ReDMCSB: ENTRANCE.C F0806 loops credits as a startup draw route
     * (`M567_COMMAND_ENTRANCE_DRAW_CREDITS`) before load-dungeon handoff.
     * Treat credits like title/HUD/door: a release host gate must consume
     * the CSB-owned surface receipt, not a generic fallback text route. */
    csb_v1_boot_startup_visual_base_snapshot_pc34(&snapshot, boot_profile);
    snapshot.credits_active = 1;
    snapshot.credits_remaining_ticks =
        csb_v1_startup_entrance_credits_ticks_pc34();
    if (!csb_v1_boot_startup_runtime_host_gate_snapshot_pc34(
            &snapshot,
            executor,
            &out_receipt->runtime_visual.visual_sequence,
            &out_receipt->credits_route_hardening,
            &gate_hash,
            &credits_ownership) ||
        !out_receipt->credits_route_hardening.credits_route_covered) {
        return 0;
    }
    csb_v1_boot_startup_runtime_host_gate_copy_ownership_pc34(
        &credits_ownership,
        &out_receipt->credits_host_ownership_valid,
        &out_receipt->credits_host_draw_consumes_receipt_only,
        &out_receipt->credits_host_input_consumes_receipt_only,
        &out_receipt->credits_packaged_capture_hash);

    out_receipt->route_hardening_valid =
        out_receipt->title_route_hardening.valid &&
                out_receipt->closed_door_route_hardening.valid &&
                out_receipt->utility_route_hardening.valid &&
                out_receipt->door_opening_route_hardening.valid &&
                out_receipt->credits_route_hardening.valid
            ? 1
            : 0;
    out_receipt->title_runtime_captured =
        out_receipt->runtime_visual.title_runtime_consumed &&
                out_receipt->runtime_visual.title_draw_consumed
            ? 1
            : 0;
    out_receipt->title_runtime_unique_sample_hash_count =
        out_receipt->runtime_visual.title_runtime_unique_sample_hash_count;
    out_receipt->title_presents_runtime_captured =
        out_receipt->runtime_visual.title_presents_runtime_consumed;
    out_receipt->title_chaos_zoom_runtime_captured =
        out_receipt->runtime_visual.title_chaos_zoom_runtime_consumed;
    out_receipt->title_chaos_hold_runtime_captured =
        out_receipt->runtime_visual.title_chaos_hold_runtime_consumed;
    out_receipt->title_strikes_back_runtime_captured =
        out_receipt->runtime_visual.title_strikes_back_runtime_consumed;
    out_receipt->title_runtime_expected_phase_mask = 0x0f;
    out_receipt->title_runtime_phase_mask =
        (out_receipt->title_presents_runtime_captured ? 0x01 : 0) |
        (out_receipt->title_chaos_zoom_runtime_captured ? 0x02 : 0) |
        (out_receipt->title_chaos_hold_runtime_captured ? 0x04 : 0) |
        (out_receipt->title_strikes_back_runtime_captured ? 0x08 : 0);
    out_receipt->title_runtime_phase_route_complete =
        out_receipt->title_runtime_captured &&
                out_receipt->title_runtime_phase_mask ==
                    out_receipt->title_runtime_expected_phase_mask &&
                out_receipt->title_runtime_unique_sample_hash_count ==
                    CSB_V1_BOOT_STARTUP_TITLE_SAMPLE_COUNT_PC34
            ? 1
            : 0;
    out_receipt->title_runtime_phase_hash =
        csb_v1_boot_packaged_capture_hash_step_pc34(
            csb_v1_boot_packaged_capture_hash_step_pc34(
                csb_v1_boot_packaged_capture_hash_step_pc34(
                    (uint32_t)out_receipt->title_runtime_phase_mask,
                    (uint32_t)out_receipt->title_runtime_expected_phase_mask),
                (uint32_t)out_receipt->title_runtime_unique_sample_hash_count),
            (uint32_t)out_receipt->runtime_visual
                .title_runtime_sample_count);
    if (out_receipt->title_runtime_phase_hash == 0u) {
        out_receipt->title_runtime_phase_hash = 1u;
    }
    for (title_phase_i = 0;
         title_phase_i < CSB_V1_BOOT_STARTUP_TITLE_SAMPLE_COUNT_PC34;
         ++title_phase_i) {
        out_receipt->title_runtime_phase_hashes[title_phase_i] =
            out_receipt->runtime_visual
                .title_runtime_sample_hashes[title_phase_i];
    }
    out_receipt->title_runtime_phase_hash_count =
        csb_v1_boot_count_unique_hashes_pc34(
            out_receipt->title_runtime_phase_hashes,
            CSB_V1_BOOT_STARTUP_TITLE_SAMPLE_COUNT_PC34);
    out_receipt->closed_door_hud_runtime_captured =
        out_receipt->runtime_visual.closed_door_hud_runtime_consumed &&
                out_receipt->runtime_visual.closed_door_hud_draw_consumed
            ? 1
            : 0;
    out_receipt->utility_hud_runtime_captured =
        out_receipt->runtime_visual.utility_hud_runtime_consumed &&
                out_receipt->runtime_visual.utility_hud_draw_consumed
            ? 1
            : 0;
    out_receipt->door_opening_runtime_captured =
        out_receipt->runtime_visual.door_opening_delay_runtime_consumed &&
                out_receipt->runtime_visual
                    .door_opening_frame_runtime_consumed &&
                out_receipt->runtime_visual.door_opening_frame_draw_consumed
            ? 1
            : 0;
    out_receipt->credits_runtime_captured =
        out_receipt->runtime_visual.credits_runtime_consumed &&
                out_receipt->runtime_visual.credits_surface_draw_consumed
            ? 1
            : 0;
    out_receipt->all_runtime_routes_consumed =
        out_receipt->title_runtime_phase_route_complete &&
                out_receipt->closed_door_hud_runtime_captured &&
                out_receipt->utility_hud_runtime_captured &&
                out_receipt->door_opening_runtime_captured &&
                out_receipt->credits_runtime_captured
            ? 1
            : 0;
    out_receipt->draw_consumes_receipt_only =
        out_receipt->runtime_visual.draw_consumes_receipt_only &&
                out_receipt->title_route_hardening.host_draw_consumes_receipt_only &&
                out_receipt->closed_door_route_hardening.host_draw_consumes_receipt_only &&
                out_receipt->utility_route_hardening.host_draw_consumes_receipt_only &&
                out_receipt->door_opening_route_hardening.host_draw_consumes_receipt_only &&
                out_receipt->credits_route_hardening.host_draw_consumes_receipt_only &&
                out_receipt->title_host_draw_consumes_receipt_only &&
                out_receipt->closed_door_host_draw_consumes_receipt_only &&
                out_receipt->utility_host_draw_consumes_receipt_only &&
                out_receipt->door_opening_host_draw_consumes_receipt_only &&
                out_receipt->credits_host_draw_consumes_receipt_only
            ? 1
            : 0;
    out_receipt->input_consumes_receipt_only =
        out_receipt->runtime_visual_valid &&
                out_receipt->title_route_hardening.valid &&
                out_receipt->closed_door_route_hardening.valid &&
                out_receipt->utility_route_hardening.valid &&
                out_receipt->door_opening_route_hardening.valid &&
                out_receipt->credits_route_hardening.valid &&
                out_receipt->title_host_input_consumes_receipt_only &&
                out_receipt->closed_door_host_input_consumes_receipt_only &&
                out_receipt->utility_host_input_consumes_receipt_only &&
                out_receipt->door_opening_host_input_consumes_receipt_only &&
                out_receipt->credits_host_input_consumes_receipt_only
            ? 1
            : 0;
    out_receipt->no_fallback_callbacks =
        out_receipt->runtime_visual.no_fallback_callbacks ? 1 : 0;
    out_receipt->no_wrapper_fallback_routes =
        out_receipt->runtime_visual.no_wrapper_fallback_routes &&
                out_receipt->title_route_hardening.no_fallback_text_route &&
                out_receipt->closed_door_route_hardening.no_fallback_text_route &&
                out_receipt->utility_route_hardening.no_fallback_text_route &&
                out_receipt->credits_route_hardening.no_fallback_text_route &&
                out_receipt->door_opening_route_hardening
                    .no_legacy_door_fallback_route
            ? 1
            : 0;
    out_receipt->host_route_wrappers_retired =
        title_ownership.host_route_wrappers_retired &&
                closed_door_ownership.host_route_wrappers_retired &&
                utility_ownership.host_route_wrappers_retired &&
                door_opening_ownership.host_route_wrappers_retired &&
                credits_ownership.host_route_wrappers_retired
            ? 1
            : 0;
    out_receipt->no_loose_render_plan_exports =
        title_ownership.no_loose_render_plan_exports &&
                closed_door_ownership.no_loose_render_plan_exports &&
                utility_ownership.no_loose_render_plan_exports &&
                door_opening_ownership.no_loose_render_plan_exports &&
                credits_ownership.no_loose_render_plan_exports
            ? 1
            : 0;
    out_receipt->route_hardening_hash = gate_hash ? gate_hash : 1u;
    gate_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        gate_hash,
        out_receipt->sequence_capture_hash);
    gate_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        gate_hash,
        out_receipt->runtime_capture_hash);
    gate_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        gate_hash,
        out_receipt->route_hardening_hash);
    gate_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        gate_hash,
        (uint32_t)out_receipt->title_runtime_phase_mask);
    gate_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        gate_hash,
        (uint32_t)out_receipt->title_runtime_expected_phase_mask);
    gate_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        gate_hash,
        (uint32_t)out_receipt->title_runtime_phase_route_complete);
    gate_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        gate_hash,
        out_receipt->title_runtime_phase_hash);
    gate_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        gate_hash,
        (uint32_t)out_receipt->title_runtime_phase_hash_count);
    for (title_phase_i = 0;
         title_phase_i < CSB_V1_BOOT_STARTUP_TITLE_SAMPLE_COUNT_PC34;
         ++title_phase_i) {
        gate_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
            gate_hash,
            out_receipt->title_runtime_phase_hashes[title_phase_i]);
    }
    gate_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        gate_hash,
        out_receipt->real_startup_asset_binding_hash);
    gate_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        gate_hash,
        (uint32_t)out_receipt->real_startup_asset_role_count);
    gate_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        gate_hash,
        (uint32_t)out_receipt->host_route_wrappers_retired);
    gate_hash = csb_v1_boot_packaged_capture_hash_step_pc34(
        gate_hash,
        (uint32_t)out_receipt->no_loose_render_plan_exports);
    out_receipt->runtime_host_gate_hash = gate_hash ? gate_hash : 1u;
    out_receipt->valid =
        out_receipt->runtime_visual_valid &&
                out_receipt->visual_sequence_valid &&
                out_receipt->route_hardening_valid &&
                out_receipt->title_host_ownership_valid &&
                out_receipt->closed_door_host_ownership_valid &&
                out_receipt->utility_host_ownership_valid &&
                out_receipt->door_opening_host_ownership_valid &&
                out_receipt->credits_host_ownership_valid &&
                out_receipt->all_runtime_routes_consumed &&
                out_receipt->draw_consumes_receipt_only &&
                out_receipt->input_consumes_receipt_only &&
                out_receipt->no_fallback_callbacks &&
                out_receipt->no_wrapper_fallback_routes &&
                out_receipt->real_startup_assets_bound &&
                out_receipt->title_runtime_phase_hash_count ==
                    CSB_V1_BOOT_STARTUP_TITLE_SAMPLE_COUNT_PC34 &&
                out_receipt->host_route_wrappers_retired &&
                out_receipt->no_loose_render_plan_exports &&
                out_receipt->runtime_host_gate_hash != 0u
            ? 1
            : 0;
    /* ReDMCSB TITLE.C F0437 and ENTRANCE.C F0441/F0806/F0438 execute title,
     * HUD/menu, credits, and door-opening as one startup host path. CSBWin
     * keeps PRESENTS, CHAOS zoom/hold, and STRIKES BACK as runtime-visible
     * view states. This gate now requires every title phase bit plus the HUD
     * routes before M11 can treat CSB startup as captured. */
    return out_receipt->valid;
}

int csb_v1_boot_startup_host_view_receipt_from_capture_pc34(
    const CSB_V1_BootStartupCaptureReceipt_PC34 *capture_receipt,
    CSB_V1_BootStartupHostViewReceipt_PC34 *out_receipt)
{
    const CSB_V1_BootStartupHudMenuDrawReceipt_PC34 *hud = NULL;

    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_host_view_receipt_init_pc34(out_receipt);
    if (!capture_receipt || !capture_receipt->valid) {
        return 0;
    }

    out_receipt->valid = 1;
    if (capture_receipt->route_valid &&
        capture_receipt->route.presentation.valid) {
        snprintf(out_receipt->phase,
                 sizeof(out_receipt->phase),
                 "%s",
                 capture_receipt->route.presentation.phase);
        snprintf(out_receipt->animation,
                 sizeof(out_receipt->animation),
                 "%s",
                 capture_receipt->route.presentation.animation);
        out_receipt->startup_active =
            capture_receipt->route.presentation.startup_active ? 1 : 0;
        out_receipt->startup_frame =
            capture_receipt->route.presentation.startup_frame;
        out_receipt->animation_active =
            capture_receipt->route.presentation.animation_active ? 1 : 0;
        out_receipt->title_frame =
            capture_receipt->route.presentation.title_frame;
        out_receipt->title_frame_max =
            capture_receipt->route.presentation.title_frame_max;
        out_receipt->title_ready =
            capture_receipt->route.presentation.title_ready ? 1 : 0;
        out_receipt->route = (int)capture_receipt->route.route;
        out_receipt->special_palette = capture_receipt->route.special_palette;
    }

    if (capture_receipt->readiness_valid) {
        out_receipt->readiness_valid = 1;
        out_receipt->readiness = capture_receipt->readiness;
        snprintf(out_receipt->animation,
                 sizeof(out_receipt->animation),
                 "%s",
                 capture_receipt->readiness.animation);
        out_receipt->startup_active =
            capture_receipt->readiness.startup_active ? 1 : 0;
        out_receipt->title_frame = capture_receipt->readiness.title_frame;
        out_receipt->title_frame_max =
            capture_receipt->readiness.title_frame_max;
        out_receipt->title_ready =
            capture_receipt->readiness.title_ready ? 1 : 0;
        out_receipt->startup_input_ready =
            capture_receipt->startup_input_ready ? 1 : 0;
        out_receipt->startup_hud_menu_ready =
            capture_receipt->startup_hud_ready ? 1 : 0;
        out_receipt->startup_hud_runtime_ready =
            capture_receipt->readiness.host_runtime_hud_ready ? 1 : 0;
        out_receipt->hud_menu_kind = capture_receipt->hud_menu_kind;
        out_receipt->hud_menu_option_count =
            capture_receipt->readiness.hud_menu_option_count;
        out_receipt->selected_command_id =
            capture_receipt->selected_command_id;
        out_receipt->selected_utility_action_index =
            capture_receipt->selected_utility_action_index;
        out_receipt->runtime_handoff_ready =
            capture_receipt->readiness.runtime_handoff_ready ? 1 : 0;
        out_receipt->runtime_level_loaded =
            capture_receipt->readiness.runtime_level_loaded;
        out_receipt->runtime_map_index =
            capture_receipt->readiness.runtime_map_index;
        out_receipt->runtime_party_x =
            capture_receipt->readiness.runtime_party_x;
        out_receipt->runtime_party_y =
            capture_receipt->readiness.runtime_party_y;
        out_receipt->runtime_party_dir =
            capture_receipt->readiness.runtime_party_dir;
        out_receipt->runtime_champion_count =
            capture_receipt->readiness.runtime_champion_count;
        out_receipt->runtime_tick_count =
            capture_receipt->readiness.runtime_tick_count;
    }

    if (capture_receipt->hud_menu_capture_ready &&
        capture_receipt->hud_menu_draw_valid) {
        hud = &capture_receipt->hud_menu_draw;
        out_receipt->hud_menu_draw_valid = 1;
        out_receipt->hud_menu_draw = *hud;
        out_receipt->hud_menu_kind = hud->kind;
        out_receipt->readiness.hud_menu_kind = hud->kind;
        out_receipt->readiness.hud_menu_ready = 1;
        out_receipt->readiness.host_hud_blocked = 0;
        out_receipt->readiness.host_startup_hud_ready = 1;
        out_receipt->hud_menu_option_count = hud->option_count;
        out_receipt->selected_command_id = hud->selected_command_id;
        out_receipt->selected_utility_action_index =
            hud->selected_utility_action_index;
    }

    out_receipt->render_plan_valid =
        csb_v1_boot_startup_capture_render_plan_pc34(
            capture_receipt,
            &out_receipt->render_plan);
    out_receipt->render_draw_valid =
        csb_v1_boot_startup_render_draw_receipt_from_capture_pc34(
            capture_receipt,
            &out_receipt->render_draw);
    out_receipt->capture_proof_valid =
        csb_v1_boot_startup_packaged_capture_proof_from_capture_pc34(
            capture_receipt,
            &out_receipt->capture_proof);
    csb_v1_boot_startup_host_view_finalize_draw_package_pc34(out_receipt);
    /* ReDMCSB TITLE.C F0437 and ENTRANCE.C F0441/F0806 keep title,
     * input/HUD readiness, menu rows, and runtime handoff in one startup
     * loop. This host-view receipt is the CSB-owned consumer surface for
     * M11 boot probes and draw/input guards. */
    return 1;
}

int csb_v1_boot_startup_host_view_receipt_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    CSB_V1_BootStartupHostViewReceipt_PC34 *out_receipt)
{
    CSB_V1_BootStartupCaptureReceipt_PC34 capture_receipt;

    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_host_view_receipt_init_pc34(out_receipt);
    if (!snapshot ||
        !csb_v1_boot_startup_capture_receipt_from_snapshot_pc34(
            snapshot,
            &capture_receipt)) {
        return 0;
    }
    return csb_v1_boot_startup_host_view_receipt_from_capture_pc34(
        &capture_receipt,
        out_receipt);
}

int csb_v1_boot_startup_m11_presentation_receipt_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    CSB_V1_BootStartupM11PresentationReceipt_PC34 *out_receipt)
{
    CSB_V1_BootStartupHostViewReceipt_PC34 host_view;

    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_m11_presentation_receipt_init_pc34(out_receipt);
    if (!csb_v1_boot_startup_host_view_receipt_from_snapshot_pc34(
            snapshot,
            &host_view) ||
        !host_view.valid) {
        return 0;
    }

    out_receipt->route = host_view.route;
    out_receipt->startup_render_plan_valid = host_view.render_plan_valid;
    if (out_receipt->startup_render_plan_valid) {
        out_receipt->startup_render_plan = host_view.render_plan;
    }
    out_receipt->hud_menu_draw_valid = host_view.hud_menu_draw_valid;
    if (out_receipt->hud_menu_draw_valid) {
        out_receipt->hud_menu_draw = host_view.hud_menu_draw;
        out_receipt->utility_render_plan_valid =
            host_view.hud_menu_draw.utility_render_plan_valid ? 1 : 0;
        if (out_receipt->utility_render_plan_valid) {
            out_receipt->utility_render_plan =
                host_view.hud_menu_draw.utility_render_plan;
        }
    }
    out_receipt->readiness_valid = host_view.readiness_valid;
    if (out_receipt->readiness_valid) {
        out_receipt->readiness = host_view.readiness;
    }
    out_receipt->capture_proof_valid = host_view.capture_proof_valid;
    if (out_receipt->capture_proof_valid) {
        out_receipt->capture_proof = host_view.capture_proof;
    }
    out_receipt->host_view_valid = 1;
    out_receipt->host_draw_package_ready =
        host_view.host_draw_package_ready ? 1 : 0;
    out_receipt->host_draw_uses_receipt_package =
        host_view.host_draw_uses_receipt_package ? 1 : 0;
    out_receipt->no_legacy_render_wrapper_ready =
        host_view.no_legacy_render_wrapper_ready ? 1 : 0;
    out_receipt->legacy_plan_exports_inspection_only =
        out_receipt->host_draw_uses_receipt_package &&
                out_receipt->startup_render_plan_valid
            ? 1
            : 0;
    out_receipt->input_ready =
        host_view.startup_input_ready || host_view.readiness.host_runtime_input_ready;
    out_receipt->hud_ready =
        host_view.startup_hud_menu_ready || host_view.startup_hud_runtime_ready;
    out_receipt->runtime_ready = host_view.runtime_handoff_ready ? 1 : 0;
    out_receipt->selected_command_id = host_view.selected_command_id;
    out_receipt->selected_utility_action_index =
        host_view.selected_utility_action_index;
    out_receipt->source_evidence =
        "ReDMCSB TITLE.C F0437:424-463; ENTRANCE.C F0441/F0806:850-883; "
        "CSBWin Viewport.cpp startup HUD/menu presentation";
    out_receipt->valid = 1;

    /* The host consumes this immutable CSB transaction rather than adapting
     * separate render-plan, utility, HUD and capture compatibility facts. */
    return 1;
}

static int csb_v1_boot_startup_host_input_dispatch_from_gate_pc34(
    const CSB_V1_BootStartupInputGateReceipt_PC34 *gate_receipt,
    CSB_V1_BootStartupHostInputDispatchReceipt_PC34 *out_receipt)
{
    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_host_input_dispatch_receipt_init_pc34(out_receipt);
    if (!gate_receipt || !gate_receipt->valid) {
        return 0;
    }
    out_receipt->valid = 1;
    out_receipt->input_is_pointer = gate_receipt->input_is_pointer ? 1 : 0;
    out_receipt->pointer_button_relevant =
        gate_receipt->pointer_button_relevant ? 1 : 0;
    out_receipt->startup_active = gate_receipt->startup_active ? 1 : 0;
    out_receipt->startup_input_ready =
        gate_receipt->startup_input_ready ? 1 : 0;
    out_receipt->host_input_blocked =
        gate_receipt->host_input_blocked ? 1 : 0;
    out_receipt->should_dispatch_input =
        gate_receipt->should_dispatch_input ? 1 : 0;
    out_receipt->should_ignore_input =
        gate_receipt->should_ignore_input ? 1 : 0;
    out_receipt->input_render_valid =
        gate_receipt->input_render_valid ? 1 : 0;
    if (gate_receipt->input_render_valid) {
        out_receipt->input_render = gate_receipt->input_render;
    }
    /* ReDMCSB ENTRANCE.C F0441/F0806 owns whether startup input is ignored,
     * blocked by title, routed to utility, or dispatched to entrance. Keep
     * that dispatch decision in a CSB receipt for M11 keyboard/pointer paths. */
    return 1;
}

int csb_v1_boot_startup_host_input_dispatch_firestaff_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    int menu_input,
    CSB_V1_BootStartupHostInputDispatchReceipt_PC34 *out_receipt)
{
    CSB_V1_BootStartupInputGateReceipt_PC34 gate_receipt;

    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_host_input_dispatch_receipt_init_pc34(out_receipt);
    csb_v1_boot_startup_input_gate_receipt_init_pc34(&gate_receipt);
    if (!csb_v1_boot_runtime_execute_startup_firestaff_input_gate_from_snapshot_pc34(
            snapshot,
            menu_input,
            &gate_receipt)) {
        return 0;
    }
    /* ReDMCSB ENTRANCE.C F0441/F0806 keeps keyboard command dispatch inside
     * the startup loop. Expose that as the host receipt consumed by M11
     * instead of exporting the intermediate gate compatibility wrapper. */
    return csb_v1_boot_startup_host_input_dispatch_from_gate_pc34(
        &gate_receipt,
        out_receipt);
}

int csb_v1_boot_startup_host_input_dispatch_pointer_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    int x,
    int y,
    unsigned int button_mask,
    CSB_V1_BootStartupHostInputDispatchReceipt_PC34 *out_receipt)
{
    CSB_V1_BootStartupInputGateReceipt_PC34 gate_receipt;

    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_host_input_dispatch_receipt_init_pc34(out_receipt);
    csb_v1_boot_startup_input_gate_receipt_init_pc34(&gate_receipt);
    if (!csb_v1_boot_runtime_execute_startup_pointer_gate_from_snapshot_pc34(
            snapshot,
            x,
            y,
            button_mask,
            &gate_receipt)) {
        return 0;
    }
    /* CSBWin preserves the same entrance button boundary as ReDMCSB:
     * pointer handling resolves to a startup command before runtime play.
     * M11 therefore consumes the host dispatch receipt, not raw gate facts. */
    return csb_v1_boot_startup_host_input_dispatch_from_gate_pc34(
        &gate_receipt,
        out_receipt);
}

static int csb_v1_boot_startup_input_render_receipt_from_action_pc34(
    const CSB_V1_BootStartupActionReceipt_PC34 *action,
    CSB_V1_BootStartupInputRenderReceipt_PC34 *out_receipt)
{
    const CSB_V1_BootStartupReadinessReceipt_PC34 *draw_readiness = NULL;

    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_input_render_receipt_init_pc34(out_receipt);
    if (!action || (!action->pre_input_render_view_valid &&
                    !action->post_input_render_view_valid &&
                    !action->input_blocked_by_title &&
                    !action->handled)) {
        return 0;
    }

    out_receipt->valid = 1;
    out_receipt->action_valid = 1;
    out_receipt->action = *action;
    out_receipt->pre_input_readiness_valid =
        action->pre_input_render_view_valid &&
        csb_v1_boot_startup_readiness_receipt_from_view_pc34(
            &action->pre_input_render_view,
            &out_receipt->pre_input_readiness);
    out_receipt->post_input_readiness_valid =
        action->post_input_render_view_valid &&
        csb_v1_boot_startup_readiness_receipt_from_view_pc34(
            &action->post_input_render_view,
            &out_receipt->post_input_readiness);
    out_receipt->host_decision_valid =
        csb_v1_boot_startup_host_decision_from_action_receipt_pc34(
            action,
            &out_receipt->host_decision);
    out_receipt->hud_menu_draw_valid =
        csb_v1_boot_startup_hud_menu_draw_receipt_from_action_pc34(
            action,
            1,
            &out_receipt->hud_menu_draw);
    out_receipt->draw_from_post_input =
        out_receipt->hud_menu_draw_valid &&
                out_receipt->hud_menu_draw.from_post_input_render_view
            ? 1
            : 0;
    out_receipt->input_consumed =
        out_receipt->host_decision_valid &&
                out_receipt->host_decision.consumed_input
            ? 1
            : 0;
    out_receipt->startup_redraw =
        out_receipt->host_decision_valid &&
                out_receipt->host_decision.redraw_startup
            ? 1
            : 0;
    out_receipt->runtime_handoff_ready =
        out_receipt->post_input_readiness_valid &&
                out_receipt->post_input_readiness.runtime_handoff_ready
            ? 1
            : 0;
    out_receipt->return_to_launcher =
        out_receipt->host_decision_valid &&
                out_receipt->host_decision.return_to_launcher
            ? 1
            : 0;
    if (out_receipt->return_to_launcher) {
        out_receipt->hud_menu_draw_valid = 0;
        csb_v1_boot_startup_hud_menu_draw_receipt_init_pc34(
            &out_receipt->hud_menu_draw);
    }
    draw_readiness = out_receipt->draw_from_post_input
                         ? &out_receipt->post_input_readiness
                         : &out_receipt->pre_input_readiness;
    out_receipt->startup_hud_draw_ready =
        out_receipt->hud_menu_draw_valid &&
                ((out_receipt->draw_from_post_input &&
                  out_receipt->post_input_readiness_valid) ||
                 (!out_receipt->draw_from_post_input &&
                  out_receipt->pre_input_readiness_valid)) &&
                draw_readiness->hud_menu_ready &&
                !draw_readiness->host_hud_blocked
            ? 1
            : 0;
    /* ReDMCSB ENTRANCE.C F0441/F0806 lines 850-883 keeps input,
     * host decision, redraw, and HUD/menu readiness in one startup loop.
     * This receipt is the CSB-owned M11 handoff boundary, so callers no
     * longer combine action, decision, readiness, and HUD draw routes by
     * reinterpreting raw startup fields. */
    return 1;
}

static int csb_v1_boot_runtime_util_apply_pointer_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    int x,
    int y,
    CSB_V1_RuntimeUtilStartupHostActionReceipt_PC34 *out_receipt)
{
    CSB_V1_StartupHostFacts_PC34 facts;
    const CSB_V1_BootProfile *profile;

    if (!csb_v1_boot_startup_facts_from_snapshot_pc34(&facts, snapshot)) {
        csb_v1_runtime_util_startup_host_action_receipt_init_pc34(
            out_receipt);
        return 0;
    }
    if (out_receipt) {
        csb_v1_runtime_util_startup_host_action_receipt_init_pc34(
            out_receipt);
    }
    if (!out_receipt) {
        return 0;
    }
    profile = (const CSB_V1_BootProfile *)facts.boot_profile;
    {
        CSB_V1_UtilFlowContext ctx;
        CSB_V1_UtilFlowAction action;
        CSB_V1_UtilActionPlan plan;

        if (csb_v1_util_flow_build_from_runtime_profile_facts(
                facts.utility_selected_action_index,
                facts.utility_imported_champion_count,
                profile ? &profile->runtime : NULL,
                &ctx)) {
            action = csb_v1_util_flow_action_at_point(&ctx, x, y);
            if (action != CSB_V1_UTIL_ACTION_EXIT &&
                csb_v1_util_flow_plan_for_action(action, &plan) &&
                csb_v1_util_flow_apply_receipt_from_action_plan(
                    &plan,
                    &out_receipt->util_receipt)) {
                out_receipt->util_receipt.selected_action_index_changed = 1;
                out_receipt->util_receipt.selected_action_index = (int)action;
                if (!csb_v1_util_flow_state_receipt_from_apply_receipt(
                        &out_receipt->util_receipt,
                        &out_receipt->util_state_receipt)) {
                    return 0;
                }
                goto have_utility_pointer_receipt;
            }
        }
    }
    if (!csb_v1_util_flow_apply_point_with_state_from_runtime_profile_facts(
            facts.utility_selected_action_index,
            facts.utility_imported_champion_count,
            profile ? &profile->runtime : NULL,
            x,
            y,
            facts.utility_overlay_active,
            facts.credits_active,
            facts.opening_active,
            facts.utility_preview_active,
            &out_receipt->util_receipt,
            &out_receipt->util_state_receipt)) {
        CSB_V1_UtilFlowContext ctx;
        CSB_V1_UtilFlowAction action;
        CSB_V1_UtilActionPlan plan;

        if (!csb_v1_util_flow_build_from_runtime_profile_facts(
                facts.utility_selected_action_index,
                facts.utility_imported_champion_count,
                profile ? &profile->runtime : NULL,
                &ctx)) {
            return 0;
        }
        action = csb_v1_util_flow_action_at_point(&ctx, x, y);
        if (action == CSB_V1_UTIL_ACTION_EXIT ||
            !csb_v1_util_flow_plan_for_action(action, &plan) ||
            !csb_v1_util_flow_apply_receipt_from_action_plan(
                &plan,
                &out_receipt->util_receipt)) {
            return 0;
        }
        out_receipt->util_receipt.selected_action_index_changed = 1;
        out_receipt->util_receipt.selected_action_index = (int)action;
        if (!csb_v1_util_flow_state_receipt_from_apply_receipt(
                &out_receipt->util_receipt,
                &out_receipt->util_state_receipt)) {
            return 0;
        }
    }
have_utility_pointer_receipt:
    /* ReDMCSB ENTRANCE.C F0441/F0806 keeps utility-menu selection and
     * entrance-command execution in the same startup loop; keep the public
     * Firestaff boundary on the boot snapshot instead of runtime host-facts
     * wrappers. */
    if (out_receipt->util_receipt.result ==
        CSB_V1_UTIL_APPLY_ENTRANCE_COMMAND) {
        if (out_receipt->util_state_receipt.selected_action_index_changed) {
            facts.utility_selected_action_index =
                out_receipt->util_state_receipt.selected_action_index;
        }
        if (out_receipt->util_state_receipt.preview_active_changed) {
            facts.utility_preview_active =
                out_receipt->util_state_receipt.preview_active;
        }
        if (!csb_v1_boot_runtime_execute_startup_entrance_command_from_facts_pc34(
                &facts,
                out_receipt->util_receipt.entrance_command,
                &out_receipt->entrance_receipt)) {
            return 0;
        }
        out_receipt->entrance_receipt_valid =
            out_receipt->entrance_receipt.handled ? 1 : 0;
    }
    return 1;
}

static int csb_v1_boot_runtime_util_apply_firestaff_input_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    int menu_input,
    CSB_V1_RuntimeUtilStartupHostActionReceipt_PC34 *out_receipt)
{
    CSB_V1_StartupHostFacts_PC34 facts;
    const CSB_V1_BootProfile *profile;

    if (!csb_v1_boot_startup_facts_from_snapshot_pc34(&facts, snapshot)) {
        csb_v1_runtime_util_startup_host_action_receipt_init_pc34(
            out_receipt);
        return 0;
    }
    if (out_receipt) {
        csb_v1_runtime_util_startup_host_action_receipt_init_pc34(
            out_receipt);
    }
    if (!out_receipt) {
        return 0;
    }
    profile = (const CSB_V1_BootProfile *)facts.boot_profile;
    if (!csb_v1_util_flow_apply_firestaff_input_with_state_from_runtime_profile_facts(
            facts.utility_selected_action_index,
            facts.utility_imported_champion_count,
            profile ? &profile->runtime : NULL,
            menu_input,
            facts.utility_overlay_active,
            facts.credits_active,
            facts.opening_active,
            facts.utility_preview_active,
            &out_receipt->util_receipt,
            &out_receipt->util_state_receipt)) {
        return 0;
    }
    /* ReDMCSB ENTRANCE.C F0441/F0806: CSB startup input stays under the
     * entrance loop; M11 consumes the boot snapshot action receipt. */
    if (out_receipt->util_receipt.result ==
        CSB_V1_UTIL_APPLY_ENTRANCE_COMMAND) {
        if (out_receipt->util_state_receipt.selected_action_index_changed) {
            facts.utility_selected_action_index =
                out_receipt->util_state_receipt.selected_action_index;
        }
        if (out_receipt->util_state_receipt.preview_active_changed) {
            facts.utility_preview_active =
                out_receipt->util_state_receipt.preview_active;
        }
        if (!csb_v1_boot_runtime_execute_startup_entrance_command_from_facts_pc34(
                &facts,
                out_receipt->util_receipt.entrance_command,
                &out_receipt->entrance_receipt)) {
            return 0;
        }
        out_receipt->entrance_receipt_valid =
            out_receipt->entrance_receipt.handled ? 1 : 0;
    }
    return 1;
}

int csb_v1_boot_runtime_execute_startup_entrance_command_from_facts_pc34(
    const CSB_V1_StartupHostFacts_PC34 *facts,
    int command_id,
    CSB_V1_StartupEntranceHostActionReceipt_PC34 *out_receipt)
{
    CSB_V1_RuntimeStartupRuntimePlanReceipt_PC34 runtime_exec_receipt;
    CSB_V1_StartupRuntimeApplyReceipt_PC34 runtime_apply_receipt;
    CSB_V1_StartupEntranceInputOutcome_PC34 outcome;

    if (out_receipt) {
        csb_v1_startup_entrance_host_action_receipt_init_pc34(out_receipt);
    }
    if (!facts || !out_receipt) {
        return 0;
    }
    if (!csb_v1_startup_execute_entrance_command_from_host_facts_with_receipts_pc34(
            facts,
            command_id,
            out_receipt) ||
        !out_receipt->handled) {
        return 1;
    }
    if (out_receipt->command_receipt.pure_apply_result !=
        CSB_V1_STARTUP_ENTRANCE_APPLY_NOT_HANDLED_PC34) {
        return 1;
    }
    if (!out_receipt->command_receipt.requires_runtime_plan) {
        return 1;
    }
    if (!csb_v1_runtime_apply_startup_sequence_plan_from_boot_profile_facts_with_receipts_pc34(
            (void *)facts->boot_profile,
            &out_receipt->command_receipt.runtime_plan,
            facts->resume_available ? facts->resume_path : NULL,
            facts->title_active,
            facts->title_frame,
            facts->title_source_step,
            facts->entrance_active,
            facts->entrance_source_step,
            facts->entrance_dismissed,
            facts->credits_active,
            facts->credits_remaining_ticks,
            facts->opening_active,
            facts->opening_delay_ticks,
            facts->opening_step,
            facts->pending_command,
            &runtime_exec_receipt,
            &outcome,
            &runtime_apply_receipt,
            &out_receipt->state_receipt)) {
        out_receipt->handled = 0;
        return 0;
    }
    out_receipt->sync_profile_state =
        runtime_exec_receipt.sync_profile_state ? 1 : 0;
    return csb_v1_startup_host_receipt_from_runtime_apply_pc34(
        &runtime_apply_receipt,
        &outcome,
        &out_receipt->host_receipt);
}

static int csb_v1_boot_runtime_execute_startup_entrance_firestaff_input_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    int menu_input,
    CSB_V1_StartupEntranceHostActionReceipt_PC34 *out_receipt)
{
    CSB_V1_StartupHostFacts_PC34 facts;
    int command = CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34;

    if (!csb_v1_boot_startup_facts_from_snapshot_pc34(&facts, snapshot)) {
        csb_v1_startup_entrance_host_action_receipt_init_pc34(
            out_receipt);
        return 0;
    }
    if (!csb_v1_startup_entrance_command_for_firestaff_input_pc34(
            facts.credits_active,
            menu_input,
            &command)) {
        csb_v1_startup_entrance_host_action_receipt_init_pc34(
            out_receipt);
        return 1;
    }
    return csb_v1_boot_runtime_execute_startup_entrance_command_from_facts_pc34(
        &facts,
        command,
        out_receipt);
}

static int csb_v1_boot_runtime_execute_startup_entrance_pointer_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    int x,
    int y,
    unsigned int button_mask,
    CSB_V1_StartupEntranceHostActionReceipt_PC34 *out_receipt)
{
    CSB_V1_StartupHostFacts_PC34 facts;
    int command = CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34;

    if (!csb_v1_boot_startup_facts_from_snapshot_pc34(&facts, snapshot)) {
        csb_v1_startup_entrance_host_action_receipt_init_pc34(
            out_receipt);
        return 0;
    }
    /* F31 C696 owns the native entrance boxes, including the shifted
     * Japanese labels. Other editions retain their existing route. */
    const CSB_V1_BootProfile *profile = snapshot->boot_profile;
    int is_fmtowns = profile &&
        (profile->variant_id == CSB_V1_VARIANT_FMTOWNS_EN ||
         profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA);
    int hit = is_fmtowns
        ? csb_v1_startup_entrance_command_for_fmtowns_pointer_pc34(
              profile->fmtowns_layout696_bytes, profile->fmtowns_layout696_size,
              facts.credits_active, x, y, button_mask, &command)
        : csb_v1_startup_entrance_command_for_pointer_pc34(
              facts.credits_active, x, y, button_mask, &command);
    if (!hit) {
        csb_v1_startup_entrance_host_action_receipt_init_pc34(
            out_receipt);
        return 1;
    }
    return csb_v1_boot_runtime_execute_startup_entrance_command_from_facts_pc34(
        &facts,
        command,
        out_receipt);
}

void csb_v1_boot_startup_action_receipt_init_pc34(
    CSB_V1_BootStartupActionReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    csb_v1_boot_startup_presentation_route_receipt_init_pc34(
        &receipt->pre_input_route);
    csb_v1_boot_startup_render_view_receipt_init_pc34(
        &receipt->pre_input_render_view);
    csb_v1_boot_startup_render_view_receipt_init_pc34(
        &receipt->post_input_render_view);
    csb_v1_runtime_util_startup_host_action_receipt_init_pc34(
        &receipt->utility_receipt);
    csb_v1_startup_entrance_host_action_receipt_init_pc34(
        &receipt->entrance_receipt);
}

void csb_v1_boot_startup_presentation_route_receipt_init_pc34(
    CSB_V1_BootStartupPresentationRouteReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    receipt->special_palette = -1;
    csb_v1_startup_presentation_receipt_init_pc34(
        &receipt->presentation);
    csb_v1_boot_startup_hud_menu_state_init_pc34(
        &receipt->hud_menu_state);
}

void csb_v1_boot_startup_host_view_receipt_init_pc34(
    CSB_V1_BootStartupHostViewReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    snprintf(receipt->phase, sizeof(receipt->phase), "%s", "inactive");
    snprintf(receipt->animation, sizeof(receipt->animation), "%s", "none");
    receipt->title_frame = -1;
    receipt->title_frame_max = -1;
    receipt->title_ready = 1;
    receipt->route = CSB_V1_BOOT_STARTUP_RENDER_ROUTE_NONE_PC34;
    receipt->special_palette = -1;
    receipt->runtime_map_index = -1;
    receipt->runtime_party_x = -1;
    receipt->runtime_party_y = -1;
    receipt->runtime_party_dir = -1;
    receipt->runtime_champion_count = -1;
    receipt->selected_command_id =
        CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34;
    receipt->selected_utility_action_index = -1;
    csb_v1_boot_startup_readiness_receipt_init_pc34(
        &receipt->readiness);
    csb_v1_boot_startup_render_draw_receipt_init_pc34(
        &receipt->render_draw);
    csb_v1_boot_startup_hud_menu_draw_receipt_init_pc34(
        &receipt->hud_menu_draw);
    csb_v1_boot_startup_packaged_capture_proof_init_pc34(
        &receipt->capture_proof);
}

void csb_v1_boot_startup_m11_presentation_receipt_init_pc34(
    CSB_V1_BootStartupM11PresentationReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    receipt->route = CSB_V1_BOOT_STARTUP_RENDER_ROUTE_NONE_PC34;
    receipt->selected_command_id =
        CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34;
    receipt->selected_utility_action_index = -1;
    csb_v1_boot_startup_hud_menu_draw_receipt_init_pc34(
        &receipt->hud_menu_draw);
    csb_v1_boot_startup_readiness_receipt_init_pc34(&receipt->readiness);
    csb_v1_boot_startup_packaged_capture_proof_init_pc34(
        &receipt->capture_proof);
}

void csb_v1_boot_startup_host_view_draw_receipt_init_pc34(
    CSB_V1_BootStartupHostViewDrawReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    receipt->route = CSB_V1_BOOT_STARTUP_RENDER_ROUTE_NONE_PC34;
    receipt->surface = CSB_V1_STARTUP_RENDER_NONE_PC34;
    receipt->hud_menu_kind = CSB_V1_BOOT_STARTUP_HUD_MENU_NONE_PC34;
}

void csb_v1_boot_startup_render_draw_receipt_init_pc34(
    CSB_V1_BootStartupRenderDrawReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    receipt->route = CSB_V1_BOOT_STARTUP_RENDER_ROUTE_NONE_PC34;
    receipt->surface = CSB_V1_STARTUP_RENDER_NONE_PC34;
}

void csb_v1_boot_startup_host_input_dispatch_receipt_init_pc34(
    CSB_V1_BootStartupHostInputDispatchReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    csb_v1_boot_startup_input_render_receipt_init_pc34(
        &receipt->input_render);
}

void csb_v1_boot_startup_host_ownership_receipt_init_pc34(
    CSB_V1_BootStartupHostOwnershipReceipt_PC34 *receipt)
{
    if (!receipt) {
        return;
    }
    memset(receipt, 0, sizeof(*receipt));
    receipt->route = CSB_V1_BOOT_STARTUP_RENDER_ROUTE_NONE_PC34;
    receipt->hud_menu_kind = CSB_V1_BOOT_STARTUP_HUD_MENU_NONE_PC34;
    csb_v1_boot_startup_host_view_receipt_init_pc34(&receipt->host_view);
    csb_v1_boot_startup_host_view_draw_receipt_init_pc34(
        &receipt->host_draw);
    csb_v1_boot_startup_host_input_dispatch_receipt_init_pc34(
        &receipt->host_input);
}

static void csb_v1_boot_startup_hud_menu_state_init_pc34(
    CSB_V1_BootStartupHudMenuStateReceipt_PC34 *state)
{
    if (!state) {
        return;
    }
    memset(state, 0, sizeof(*state));
    state->selected_command_id = CSB_V1_STARTUP_ENTRANCE_COMMAND_NONE_PC34;
}

static CSB_V1_BootStartupRenderRouteKind_PC34
csb_v1_boot_startup_route_for_surface_pc34(
    CSB_V1_StartupRenderSurface_PC34 surface)
{
    switch (surface) {
        case CSB_V1_STARTUP_RENDER_TITLE_PC34:
            return CSB_V1_BOOT_STARTUP_RENDER_ROUTE_TITLE_PC34;
        case CSB_V1_STARTUP_RENDER_ENTRANCE_BLACK_PC34:
            return CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_BLACK_PC34;
        case CSB_V1_STARTUP_RENDER_ENTRANCE_CLOSED_PC34:
            return CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_CLOSED_PC34;
        case CSB_V1_STARTUP_RENDER_ENTRANCE_CREDITS_PC34:
            return CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_CREDITS_PC34;
        case CSB_V1_STARTUP_RENDER_ENTRANCE_OPENING_DELAY_PC34:
            return CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_OPENING_DELAY_PC34;
        case CSB_V1_STARTUP_RENDER_ENTRANCE_OPENING_FRAME_PC34:
            return CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_OPENING_FRAME_PC34;
        case CSB_V1_STARTUP_RENDER_NONE_PC34:
        default:
            return CSB_V1_BOOT_STARTUP_RENDER_ROUTE_NONE_PC34;
    }
}

static void csb_v1_boot_startup_hud_menu_from_presentation_pc34(
    const CSB_V1_StartupPresentationReceipt_PC34 *presentation,
    const CSB_V1_StartupHostFacts_PC34 *facts,
    CSB_V1_BootStartupHudMenuStateReceipt_PC34 *out_state)
{
    int i;
    /* ReDMCSB ENTRANCE.C F0441/F0806 lines 850-883 owns the entrance
     * wait/input loop; CSBWin/Viewport.cpp keeps CSB HUD/menu state as
     * viewport-owned presentation data. Export the selected startup menu
     * command here so runtime consumers do not reconstruct it. */
    if (!presentation || !out_state || !presentation->waiting_for_input ||
        presentation->menu_option_count <= 0) {
        return;
    }
    csb_v1_boot_startup_hud_menu_state_init_pc34(out_state);
    out_state->valid = 1;
    out_state->kind = CSB_V1_BOOT_STARTUP_HUD_MENU_ENTRANCE_PC34;
    out_state->option_count = presentation->menu_option_count;
    for (i = 0; i < presentation->render_plan.menu_option_count &&
                i < CSB_V1_STARTUP_MENU_OPTION_CAP_PC34; ++i) {
        const CSB_V1_StartupMenuOption_PC34 *option =
            &presentation->render_plan.menu_options[i];
        if (option->command_id ==
            CSB_V1_STARTUP_ENTRANCE_COMMAND_RESUME_PC34) {
            out_state->resume_enabled = option->enabled ? 1 : 0;
            out_state->resume_option_visible = 1;
        }
        if (option->selected) {
            out_state->selected_command_id = option->command_id;
        }
    }
    out_state->resume_option_selected =
        out_state->selected_command_id ==
            CSB_V1_STARTUP_ENTRANCE_COMMAND_RESUME_PC34
            ? 1
            : 0;
    /* ReDMCSB ENTRANCE.C F0441/F0806 lines 850-883 gates the RESUME
     * command inside the entrance wait loop; CSBWin SaveGame.cpp:927/1711/2111
     * keeps resume as a save-load gate. Carry the loadable path in this CSB
     * receipt so host render/input code does not infer it from menu text. */
    if (facts) {
        out_state->resume_available = facts->resume_available ? 1 : 0;
        snprintf(out_state->resume_path, sizeof(out_state->resume_path), "%s",
                 facts->resume_path ? facts->resume_path : "");
    }
    out_state->prompt[0] = '\0';
}

static void csb_v1_boot_startup_route_from_presentation_pc34(
    const CSB_V1_StartupPresentationReceipt_PC34 *presentation,
    const CSB_V1_StartupHostFacts_PC34 *facts,
    CSB_V1_BootStartupPresentationRouteReceipt_PC34 *out_receipt)
{
    if (!presentation || !out_receipt || !presentation->valid) {
        return;
    }
    out_receipt->valid = 1;
    out_receipt->presentation = *presentation;
    out_receipt->route = csb_v1_boot_startup_route_for_surface_pc34(
        presentation->render_plan.surface);
    out_receipt->special_palette = presentation->render_plan.special_palette;
    out_receipt->accepts_input = presentation->accepts_input;
    out_receipt->waiting_for_input = presentation->waiting_for_input;
    out_receipt->menu_option_count = presentation->menu_option_count;
    csb_v1_boot_startup_hud_menu_from_presentation_pc34(
        presentation,
        facts,
        &out_receipt->hud_menu_state);

    /* ReDMCSB TITLE.C F0437 lines 424-463 draws PRESENTS, CHAOS zoom,
     * and STRIKES BACK; ENTRANCE.C F0441/F0806 lines 409-447 and
     * 850-883 then own the entrance surface/wait loop; ENTRANCE.C
     * F0438/F0807 supplies the door-opening frame.  This receipt keeps
     * that route decision in CSB boot instead of letting host/HUD code
     * infer it from raw startup fields. */
    switch (out_receipt->route) {
        case CSB_V1_BOOT_STARTUP_RENDER_ROUTE_TITLE_PC34:
            out_receipt->draw_title = 1;
            break;
        case CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_CREDITS_PC34:
            out_receipt->draw_surface = 1;
            out_receipt->draw_fallback_text = 0;
            break;
        case CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_CLOSED_PC34:
            out_receipt->draw_surface = 1;
            out_receipt->draw_closed_doors = 1;
            out_receipt->draw_fallback_text = 0;
            out_receipt->hud_menu_visible =
                presentation->render_plan.waiting_for_input ? 1 : 0;
            break;
        case CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_OPENING_DELAY_PC34:
            out_receipt->draw_surface = 1;
            out_receipt->draw_closed_doors = 1;
            break;
        case CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_OPENING_FRAME_PC34:
            out_receipt->draw_surface = 1;
            out_receipt->draw_closed_doors = 1;
            out_receipt->draw_opening_frame = 1;
            break;
        case CSB_V1_BOOT_STARTUP_RENDER_ROUTE_ENTRANCE_BLACK_PC34:
        case CSB_V1_BOOT_STARTUP_RENDER_ROUTE_NONE_PC34:
        default:
            break;
    }
}

static int csb_v1_boot_startup_utility_receipt_handled_pc34(
    const CSB_V1_RuntimeUtilStartupHostActionReceipt_PC34 *receipt)
{
    if (!receipt) {
        return 0;
    }
    return receipt->entrance_receipt_valid ||
           receipt->util_receipt.result != CSB_V1_UTIL_APPLY_IGNORED ||
           receipt->util_state_receipt.selected_action_index_changed ||
           receipt->util_state_receipt.preview_active_changed;
}

static int csb_v1_boot_pointer_left_button_pressed_pc34(
    unsigned int button_mask)
{
    /* ReDMCSB ENTRANCE.C F0441/F0806 consumes a single left-button
     * decision in the entrance loop. Firestaff host code may pass the
     * compat route mask or SDL's button bit; normalize before dispatch. */
    return (button_mask & ENTRANCE_MOUSE_BUTTON_LEFT_COMPAT) ||
           (button_mask & 1u)
        ? 1
        : 0;
}

static int csb_v1_boot_startup_action_capture_pre_input_route_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    int menu_input,
    int input_is_pointer,
    int pointer_x,
    int pointer_y,
    unsigned int pointer_button_mask,
    CSB_V1_BootStartupActionReceipt_PC34 *receipt)
{
    int captured;

    if (!snapshot || !receipt) {
        return 0;
    }
    /* ReDMCSB ENTRANCE.C F0441/F0806 lines 850-883 dispatches input from
     * the same entrance wait loop that owns the visible screen. CSBWin keeps
     * that HUD/menu routing in the viewport layer, so every boot action
     * receipt captures the pre-input render route before utility/entrance
     * dispatch mutates startup state. */
    receipt->menu_input = menu_input;
    receipt->input_is_pointer = input_is_pointer ? 1 : 0;
    receipt->pointer_x = pointer_x;
    receipt->pointer_y = pointer_y;
    receipt->pointer_button_mask = pointer_button_mask;
    receipt->pointer_left_button =
        csb_v1_boot_pointer_left_button_pressed_pc34(pointer_button_mask);
    receipt->startup_input =
        csb_v1_startup_input_from_firestaff_menu_code_pc34(menu_input);
    receipt->entrance_command_id =
        csb_v1_startup_entrance_command_for_input_pc34(
            snapshot->credits_active,
            receipt->startup_input);
    captured = csb_v1_boot_startup_presentation_route_receipt_from_snapshot_pc34(
        snapshot,
        &receipt->pre_input_route);
    if (!captured) {
        return 0;
    }
    receipt->pre_input_render_view_valid =
        csb_v1_boot_startup_render_view_receipt_from_route_pc34(
            &receipt->pre_input_route,
            &receipt->pre_input_render_view);
    /* ReDMCSB ENTRANCE.C F0441/F0806 lines 850-883 maps input to C001/C200
     * startup commands only while the entrance wait loop accepts input.
     * TITLE.C F0437 keeps the post-FTL title/PRESENTS animation noninteractive.
     * Store the source input and command boundary with the render receipt so
     * host code does not re-run CSB input routing for title/menu decisions. */
    receipt->input_blocked_by_title =
        receipt->pre_input_render_view.title_after_swoosh_route &&
                !receipt->pre_input_route.accepts_input
            ? 1
            : 0;
    return captured;
}

static void csb_v1_boot_startup_snapshot_apply_command_state_pc34(
    CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    const CSB_V1_StartupCommandStateReceipt_PC34 *state)
{
    if (!snapshot || !state) {
        return;
    }
    snapshot->title_active = state->title_active;
    snapshot->title_frame = state->title_frame;
    snapshot->title_source_step = state->title_source_step;
    snapshot->entrance_active = state->entrance_active;
    snapshot->entrance_source_step = state->entrance_source_step;
    snapshot->entrance_dismissed = state->entrance_dismissed;
    snapshot->credits_active = state->credits_active;
    snapshot->credits_remaining_ticks = state->credits_remaining_ticks;
    snapshot->opening_active = state->opening_active;
    snapshot->opening_delay_ticks = state->opening_delay_ticks;
    snapshot->opening_step = state->opening_step;
    snapshot->pending_command = state->pending_command;
}

static void csb_v1_boot_startup_action_capture_host_receipt_pc34(
    CSB_V1_BootStartupActionReceipt_PC34 *receipt,
    const CSB_V1_StartupEntranceHostActionReceipt_PC34 *entrance)
{
    if (!receipt || !entrance || !entrance->handled) {
        return;
    }
    /* ReDMCSB ENTRANCE.C F0441/F0806 lines 850-883 leaves the startup
     * loop with C001/C200/C216 commands and source-visible host status.
     * CSBWin keeps that menu result at the viewport/input boundary. Flatten
     * the host receipt here so M11 can consume one CSB boot action receipt. */
    receipt->host_receipt_valid = 1;
    receipt->host_input_result = entrance->host_receipt.input_result;
    receipt->host_status_scope = entrance->host_receipt.status_scope;
    receipt->host_status = entrance->host_receipt.status;
    receipt->host_clear_import_preview =
        entrance->host_receipt.clear_import_preview ? 1 : 0;
    receipt->host_bonus_requested_changed =
        entrance->host_receipt.bonus_requested_changed ? 1 : 0;
    receipt->host_bonus_requested =
        entrance->host_receipt.bonus_requested ? 1 : 0;
}

static int csb_v1_boot_startup_action_capture_post_input_render_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    CSB_V1_BootStartupActionReceipt_PC34 *receipt)
{
    CSB_V1_BootRuntimeStartupSnapshot_PC34 post_snapshot;
    const CSB_V1_StartupEntranceHostActionReceipt_PC34 *entrance = NULL;
    const CSB_V1_UtilStateReceipt *util_state = NULL;

    if (!snapshot || !receipt || !receipt->handled) {
        return 0;
    }
    post_snapshot = *snapshot;
    if (receipt->kind == CSB_V1_BOOT_STARTUP_ACTION_UTILITY_PC34) {
        util_state = &receipt->utility_receipt.util_state_receipt;
        if (util_state->selected_action_index_changed) {
            post_snapshot.utility_selected_action_index =
                util_state->selected_action_index;
        }
        if (util_state->preview_active_changed) {
            post_snapshot.utility_preview_active = util_state->preview_active;
        }
        if (receipt->utility_receipt.entrance_receipt_valid) {
            entrance = &receipt->utility_receipt.entrance_receipt;
        }
    } else if (receipt->kind == CSB_V1_BOOT_STARTUP_ACTION_ENTRANCE_PC34) {
        entrance = &receipt->entrance_receipt;
    }
    if (entrance && entrance->handled) {
        csb_v1_boot_startup_action_capture_host_receipt_pc34(
            receipt,
            entrance);
        csb_v1_boot_startup_snapshot_apply_command_state_pc34(
            &post_snapshot,
            &entrance->state_receipt);
        /* ENTRANCE.C F0441/F0806 exits the Utility wait loop before it
         * begins the prison-door sequence.  The imported party belongs to
         * the runtime profile, but this transient overlay must not be
         * carried into the post-input opening/HUD receipt. */
        if (entrance->state_receipt.opening_active ||
            entrance->state_receipt.entrance_dismissed ||
            !entrance->state_receipt.entrance_active) {
            post_snapshot.utility_overlay_active = 0;
            post_snapshot.utility_preview_active = 0;
        }
        if (entrance->host_receipt.input_result ==
            CSB_V1_STARTUP_ENTRANCE_INPUT_RETURN_TO_LAUNCHER_PC34) {
            receipt->input_requests_launcher_return = 1;
            return 0;
        }
    }
    /* ReDMCSB ENTRANCE.C F0441/F0806 lines 850-883 routes keyboard/mouse
     * input inside the same entrance loop that redraws the closed doors,
     * credits, and opening sequence. CSBWin/Viewport.cpp keeps menu/HUD
     * drawing coupled to that state. Capture the post-input render route here
     * so M11 does not have to reinterpret utility or entrance receipts. */
    receipt->post_input_render_view_valid =
        csb_v1_boot_startup_render_view_receipt_from_snapshot_pc34(
            &post_snapshot,
            &receipt->post_input_render_view);
    receipt->input_stays_on_startup =
        receipt->post_input_render_view_valid &&
                receipt->post_input_render_view.route_receipt.valid
            ? 1
            : 0;
    return receipt->post_input_render_view_valid;
}

int csb_v1_boot_runtime_execute_startup_firestaff_input_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    int menu_input,
    CSB_V1_BootStartupActionReceipt_PC34 *out_receipt)
{
    CSB_V1_RuntimeUtilStartupHostActionReceipt_PC34 utility_receipt;
    CSB_V1_StartupEntranceHostActionReceipt_PC34 entrance_receipt;

    csb_v1_boot_startup_action_receipt_init_pc34(out_receipt);
    if (!snapshot || !out_receipt) {
        return 0;
    }
    if (!csb_v1_boot_startup_action_capture_pre_input_route_pc34(
            snapshot,
            menu_input,
            0,
            0,
            0,
            0U,
            out_receipt) ||
        !snapshot->entrance_active) {
        return 0;
    }
    if (csb_v1_boot_runtime_util_apply_firestaff_input_from_snapshot_pc34(
            snapshot,
            menu_input,
            &utility_receipt) &&
        csb_v1_boot_startup_utility_receipt_handled_pc34(
            &utility_receipt)) {
        out_receipt->kind = CSB_V1_BOOT_STARTUP_ACTION_UTILITY_PC34;
        out_receipt->handled = 1;
        out_receipt->input_routed_to_utility = 1;
        out_receipt->utility_receipt = utility_receipt;
        if (utility_receipt.entrance_receipt_valid) {
            out_receipt->entrance_command_id =
                utility_receipt.entrance_receipt.command_receipt.command_id;
        }
        (void)csb_v1_boot_startup_action_capture_post_input_render_pc34(
            snapshot,
            out_receipt);
        return 1;
    }
    if (!csb_v1_boot_startup_entrance_accepts_input_from_snapshot_pc34(
            snapshot)) {
        return 0;
    }
    if (!csb_v1_boot_runtime_execute_startup_entrance_firestaff_input_from_snapshot_pc34(
            snapshot,
            menu_input,
            &entrance_receipt)) {
        return 0;
    }
    if (!entrance_receipt.handled) {
        out_receipt->kind = CSB_V1_BOOT_STARTUP_ACTION_ENTRANCE_PC34;
        out_receipt->handled = 0;
        out_receipt->input_routed_to_entrance = 1;
        out_receipt->entrance_receipt = entrance_receipt;
        return 1;
    }
    out_receipt->kind = CSB_V1_BOOT_STARTUP_ACTION_ENTRANCE_PC34;
    out_receipt->handled = 1;
    out_receipt->input_routed_to_entrance = 1;
    out_receipt->entrance_receipt = entrance_receipt;
    out_receipt->entrance_command_id =
        entrance_receipt.command_receipt.command_id;
    (void)csb_v1_boot_startup_action_capture_post_input_render_pc34(
        snapshot,
        out_receipt);
    return 1;
}

static int csb_v1_boot_runtime_execute_startup_firestaff_input_render_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    int menu_input,
    CSB_V1_BootStartupInputRenderReceipt_PC34 *out_receipt)
{
    CSB_V1_BootStartupActionReceipt_PC34 action;

    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_action_receipt_init_pc34(&action);
    csb_v1_boot_startup_input_render_receipt_init_pc34(out_receipt);
    if (!csb_v1_boot_runtime_execute_startup_firestaff_input_from_snapshot_pc34(
            snapshot,
            menu_input,
            &action) &&
        !action.input_blocked_by_title) {
        return 0;
    }
    return csb_v1_boot_startup_input_render_receipt_from_action_pc34(
        &action,
        out_receipt);
}

static int csb_v1_boot_runtime_execute_startup_firestaff_input_gate_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    int menu_input,
    CSB_V1_BootStartupInputGateReceipt_PC34 *out_receipt)
{
    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_input_gate_receipt_init_pc34(out_receipt);
    if (!snapshot ||
        !csb_v1_boot_startup_readiness_receipt_from_snapshot_pc34(
            snapshot,
            &out_receipt->readiness)) {
        return 0;
    }
    out_receipt->valid = 1;
    out_receipt->startup_active =
        out_receipt->readiness.startup_active ? 1 : 0;
    out_receipt->startup_input_ready =
        out_receipt->readiness.host_startup_input_ready ? 1 : 0;
    out_receipt->host_input_blocked =
        out_receipt->readiness.host_input_blocked ? 1 : 0;
    out_receipt->should_dispatch_input =
        out_receipt->startup_active &&
                out_receipt->startup_input_ready &&
                !out_receipt->host_input_blocked
            ? 1
            : 0;
    out_receipt->should_ignore_input =
        out_receipt->startup_active &&
                (out_receipt->host_input_blocked ||
                 !out_receipt->startup_input_ready)
            ? 1
            : 0;
    if (out_receipt->should_dispatch_input ||
        out_receipt->host_input_blocked) {
        out_receipt->input_render_valid =
            csb_v1_boot_runtime_execute_startup_firestaff_input_render_from_snapshot_pc34(
                snapshot,
                menu_input,
                &out_receipt->input_render);
    }
    /* ReDMCSB TITLE.C F0437 lines 424-463 blocks title input until
     * ENTRANCE.C F0441/F0806 lines 850-883 reaches the menu/wait loop.
     * Keep M11's startup input gate and post-input render/HUD decision in
     * one CSB receipt beside the snapshot capture render executor. */
    return out_receipt->valid;
}

static int csb_v1_boot_startup_host_decision_from_action_receipt_pc34(
    const CSB_V1_BootStartupActionReceipt_PC34 *receipt,
    CSB_V1_BootStartupHostDecisionReceipt_PC34 *out_decision)
{
    if (!out_decision) {
        return 0;
    }
    csb_v1_boot_startup_host_decision_receipt_init_pc34(out_decision);
    if (!receipt || (!receipt->pre_input_route.valid &&
                     !receipt->pre_input_render_view_valid &&
                     !receipt->handled &&
                     !receipt->input_blocked_by_title)) {
        return 0;
    }

    out_decision->valid = 1;
    out_decision->menu_input = receipt->menu_input;
    out_decision->input_is_pointer = receipt->input_is_pointer;
    out_decision->pointer_left_button = receipt->pointer_left_button;
    out_decision->blocked_by_title = receipt->input_blocked_by_title;
    out_decision->routed_to_utility = receipt->input_routed_to_utility;
    out_decision->routed_to_entrance = receipt->input_routed_to_entrance;
    out_decision->consumed_input =
        receipt->handled || receipt->input_blocked_by_title ? 1 : 0;
    out_decision->stays_on_startup = receipt->input_stays_on_startup;
    out_decision->return_to_launcher =
        receipt->input_requests_launcher_return;
    out_decision->clear_import_preview = receipt->host_clear_import_preview;
    out_decision->bonus_requested_changed =
        receipt->host_bonus_requested_changed;
    out_decision->bonus_requested = receipt->host_bonus_requested;
    out_decision->entrance_command_id = receipt->entrance_command_id;
    out_decision->host_input_result = receipt->host_input_result;
    out_decision->status_scope = receipt->host_status_scope;
    out_decision->status = receipt->host_status;
    if (!out_decision->status && receipt->kind ==
                                      CSB_V1_BOOT_STARTUP_ACTION_UTILITY_PC34) {
        out_decision->status_scope = receipt->utility_receipt.util_receipt
                                         .status_scope;
        out_decision->status = receipt->utility_receipt.util_receipt.status;
    }
    out_decision->pre_render_route = receipt->pre_input_route.route;
    if (receipt->post_input_render_view_valid) {
        out_decision->post_render_route =
            receipt->post_input_render_view.route_receipt.route;
    }
    if (receipt->pre_input_render_view.utility_menu_route) {
        out_decision->utility_selected_action_index =
            receipt->pre_input_render_view.utility_selected_action_index;
    }
    if (receipt->post_input_render_view_valid &&
        receipt->post_input_render_view.utility_menu_route) {
        out_decision->utility_selected_action_index =
            receipt->post_input_render_view.utility_selected_action_index;
    }
    out_decision->redraw_startup =
        out_decision->stays_on_startup ||
                receipt->post_input_render_view_valid ||
                receipt->host_input_result ==
                    CSB_V1_STARTUP_ENTRANCE_INPUT_REDRAW_PC34 ||
                receipt->utility_receipt.util_receipt.result ==
                    CSB_V1_UTIL_APPLY_REDRAW
            ? 1
            : 0;
    if (receipt->host_input_result ==
        CSB_V1_STARTUP_ENTRANCE_INPUT_RETURN_TO_LAUNCHER_PC34) {
        out_decision->return_to_launcher = 1;
        out_decision->redraw_startup = 0;
        out_decision->stays_on_startup = 0;
    }

    /* ReDMCSB ENTRANCE.C F0441/F0806 lines 850-883 routes all startup
     * input through the CSB entrance loop. Flatten the M11-facing decision
     * here so host code can consume redraw/close/status/route facts without
     * reinterpreting utility and entrance receipts. */
    return 1;
}

int csb_v1_boot_runtime_execute_startup_pointer_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    int x,
    int y,
    unsigned int button_mask,
    CSB_V1_BootStartupActionReceipt_PC34 *out_receipt)
{
    CSB_V1_RuntimeUtilStartupHostActionReceipt_PC34 utility_receipt;
    CSB_V1_StartupEntranceHostActionReceipt_PC34 entrance_receipt;

    csb_v1_boot_startup_action_receipt_init_pc34(out_receipt);
    if (!snapshot || !out_receipt) {
        return 0;
    }
    if (!csb_v1_boot_startup_action_capture_pre_input_route_pc34(
            snapshot,
            0,
            1,
            x,
            y,
            button_mask,
            out_receipt) ||
        !snapshot->entrance_active) {
        return 0;
    }
    if (snapshot->utility_overlay_active &&
        csb_v1_boot_pointer_left_button_pressed_pc34(button_mask) &&
        csb_v1_boot_runtime_util_apply_pointer_from_snapshot_pc34(
            snapshot,
            x,
            y,
            &utility_receipt) &&
        csb_v1_boot_startup_utility_receipt_handled_pc34(
            &utility_receipt)) {
        out_receipt->kind = CSB_V1_BOOT_STARTUP_ACTION_UTILITY_PC34;
        out_receipt->handled = 1;
        out_receipt->input_routed_to_utility = 1;
        out_receipt->utility_receipt = utility_receipt;
        if (utility_receipt.entrance_receipt_valid) {
            out_receipt->entrance_command_id =
                utility_receipt.entrance_receipt.command_receipt.command_id;
        }
        (void)csb_v1_boot_startup_action_capture_post_input_render_pc34(
            snapshot,
            out_receipt);
        return 1;
    }
    if (!csb_v1_boot_startup_entrance_accepts_input_from_snapshot_pc34(
            snapshot)) {
        return 0;
    }
    if (!csb_v1_boot_runtime_execute_startup_entrance_pointer_from_snapshot_pc34(
            snapshot,
            x,
            y,
            button_mask,
            &entrance_receipt)) {
        return 0;
    }
    if (!entrance_receipt.handled) {
        out_receipt->kind = CSB_V1_BOOT_STARTUP_ACTION_ENTRANCE_PC34;
        out_receipt->handled = 0;
        out_receipt->input_routed_to_entrance = 1;
        out_receipt->entrance_receipt = entrance_receipt;
        return 1;
    }
    out_receipt->kind = CSB_V1_BOOT_STARTUP_ACTION_ENTRANCE_PC34;
    out_receipt->handled = 1;
    out_receipt->input_routed_to_entrance = 1;
    out_receipt->entrance_receipt = entrance_receipt;
    out_receipt->entrance_command_id =
        entrance_receipt.command_receipt.command_id;
    (void)csb_v1_boot_startup_action_capture_post_input_render_pc34(
        snapshot,
        out_receipt);
    return 1;
}

static int csb_v1_boot_runtime_execute_startup_pointer_render_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    int x,
    int y,
    unsigned int button_mask,
    CSB_V1_BootStartupInputRenderReceipt_PC34 *out_receipt)
{
    CSB_V1_BootStartupActionReceipt_PC34 action;

    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_action_receipt_init_pc34(&action);
    csb_v1_boot_startup_input_render_receipt_init_pc34(out_receipt);
    if (!csb_v1_boot_runtime_execute_startup_pointer_from_snapshot_pc34(
            snapshot,
            x,
            y,
            button_mask,
            &action) &&
        !action.input_blocked_by_title) {
        return 0;
    }
    return csb_v1_boot_startup_input_render_receipt_from_action_pc34(
        &action,
        out_receipt);
}

static int csb_v1_boot_runtime_execute_startup_pointer_gate_from_snapshot_pc34(
    const CSB_V1_BootRuntimeStartupSnapshot_PC34 *snapshot,
    int x,
    int y,
    unsigned int button_mask,
    CSB_V1_BootStartupInputGateReceipt_PC34 *out_receipt)
{
    if (!out_receipt) {
        return 0;
    }
    csb_v1_boot_startup_input_gate_receipt_init_pc34(out_receipt);
    if (!snapshot ||
        !csb_v1_boot_startup_readiness_receipt_from_snapshot_pc34(
            snapshot,
            &out_receipt->readiness)) {
        return 0;
    }
    out_receipt->valid = 1;
    out_receipt->input_is_pointer = 1;
    out_receipt->pointer_left_button =
        csb_v1_boot_pointer_left_button_pressed_pc34(button_mask);
    out_receipt->pointer_button_relevant =
        (button_mask & (ENTRANCE_MOUSE_BUTTON_LEFT_COMPAT |
                        ENTRANCE_MOUSE_BUTTON_BONUS_DUNGEON_COMPAT |
                        1u))
            ? 1
            : 0;
    out_receipt->startup_active =
        out_receipt->readiness.startup_active ? 1 : 0;
    out_receipt->startup_input_ready =
        out_receipt->readiness.host_startup_input_ready ? 1 : 0;
    out_receipt->host_input_blocked =
        out_receipt->readiness.host_input_blocked ? 1 : 0;
    out_receipt->should_dispatch_input =
        out_receipt->pointer_button_relevant &&
                out_receipt->startup_active &&
                out_receipt->startup_input_ready &&
                !out_receipt->host_input_blocked
            ? 1
            : 0;
    out_receipt->should_ignore_input =
        out_receipt->pointer_button_relevant &&
                out_receipt->startup_active &&
                (out_receipt->host_input_blocked ||
                 !out_receipt->startup_input_ready)
            ? 1
            : 0;
    if (out_receipt->should_dispatch_input ||
        (out_receipt->pointer_button_relevant &&
         out_receipt->host_input_blocked)) {
        out_receipt->input_render_valid =
            csb_v1_boot_runtime_execute_startup_pointer_render_from_snapshot_pc34(
                snapshot,
                x,
                y,
                button_mask,
                &out_receipt->input_render);
    }
    /* ReDMCSB ENTRANCE.C F0441/F0806 lines 850-883 owns mouse routing for
     * the utility/menu wait loop. M11 now receives one CSB gate receipt for
     * pointer relevance, title blocking, dispatch, and post-input HUD draw. */
    return out_receipt->valid;
}

int csb_v1_boot_runtime_save_game_to_path_pc34(
    const CSB_V1_BootProfile *profile,
    const char *path,
    uint32_t *out_game_time)
{
    int result;

    if (out_game_time) {
        *out_game_time = 0U;
    }
    if (!profile || !path) {
        return -1;
    }
    /* ReDMCSB LOADSAVE.C F0433: save is part of the CSB boot/runtime
     * lifecycle because GLOBAL_DATA and the loaded dungeon tables live
     * behind the boot profile. */
    result = csb_v1_runtime_save_game_to_path(&profile->runtime, path);
    if (out_game_time) {
        *out_game_time = profile->runtime.game_time;
    }
    return result;
}

int csb_v1_boot_runtime_load_game_from_path_pc34(
    CSB_V1_BootProfile *profile,
    const char *path,
    uint32_t *out_game_time)
{
    int result;

    if (out_game_time) {
        *out_game_time = 0U;
    }
    if (!profile || !path) {
        return -1;
    }
    /* ReDMCSB LOADSAVE.C F0435: load resumes the already verified CSB
     * boot profile rather than reconstructing state in the M11 host. */
    result = csb_v1_runtime_load_game_from_path(&profile->runtime, path);
    if (out_game_time) {
        *out_game_time = profile->runtime.game_time;
    }
    return result;
}

static uint32_t csb_v1_boot_original_save_fnv1a32(
    const unsigned char *bytes, size_t size)
{
    uint32_t hash = 2166136261u;
    size_t i;

    if (!bytes || size == 0u) return 0u;
    for (i = 0u; i < size; ++i) {
        hash = (hash ^ bytes[i]) * 16777619u;
    }
    return hash ? hash : 1u;
}

static uint32_t csb_v1_boot_original_save_file_fnv1a32(
    const char *path, size_t *out_size)
{
    unsigned char *bytes = NULL;
    size_t size = 0u;
    uint32_t hash;

    if (out_size) *out_size = 0u;
    if (!path || !path[0]) return 0u;
    /* Archive media remains an asset-loader path (`container::member`) for
     * its entire lifetime.  Receipt hashing must therefore use the same
     * in-memory read primitive as the native resume loader, never fopen(). */
    if (!asset_read_path_alloc(path, &bytes, &size) || !bytes || size == 0u) {
        free(bytes);
        return 0u;
    }
    hash = csb_v1_boot_original_save_fnv1a32(bytes, size);
    free(bytes);
    if (out_size) *out_size = size;
    return hash;
}

int csb_v1_boot_runtime_load_original_save_receipt_pc34(
    CSB_V1_BootProfile *profile, const char *path,
    CSB_V1_BootOriginalSaveRuntimeReceipt_PC34 *out_receipt)
{
    CSB_V1_BootOriginalSaveRuntimeReceipt_PC34 receipt;
    unsigned char raw_header[512];
    unsigned char *save_bytes = NULL;
    size_t save_size = 0u;
    uint32_t game_time = 0u;
    CSB_V1_CSBWinSaveProvenance_PC34 csbwin_provenance;

    if (!out_receipt) return 0;
    memset(out_receipt, 0, sizeof(*out_receipt));
    memset(&receipt, 0, sizeof(receipt));
    if (!profile || !path || !path[0] || !profile->assets_verified ||
        !profile->dungeon_verified ||
        !csb_v1_runtime_can_load_resume_path(path)) return 0;
    /* The original-save handoff must reject private decoder snapshots before
     * invoking the general runtime loader. That loader intentionally accepts
     * FSCR, and publishing it before rejecting provenance mutates the live
     * campaign on a failed F9. The bounded prefix read validates the header. */
    {
        uint32_t magic = 0u;
        if (csb_v1_load_game(path, &magic, (int)sizeof(magic), NULL) ==
                CSB_V1_LOAD_OK && magic == CSB_V1_RUNTIME_SAVE_MAGIC)
            return 0;
    }
    receipt.boot_profile_ready = 1;
    /* `native_csb_header_valid` predates the Atari/Amiga decoder and now
     * means the selected original container passed its source-owned shape
     * gate.  Do not use the private CSB header parser as provenance. */
    receipt.native_csb_header_valid = 1;
    /* The startup handoff may already have completed F0435 for this exact
     * original slot.  Receipt construction is observational in that case:
     * re-reading MINI.DAT can run a second native decoder transaction after
     * the live GAMEBLOCK is established.  Only load when the requested path
     * is not the current verified native source. */
    if (csb_v1_runtime_original_atari_save_source_path(&profile->runtime) &&
        strcmp(csb_v1_runtime_original_atari_save_source_path(&profile->runtime),
               path) == 0 &&
        csb_v1_runtime_original_atari_save_source_current(&profile->runtime)) {
        receipt.runtime_load_succeeded = 1;
        game_time = profile->runtime.game_time;
    } else {
        receipt.runtime_load_succeeded =
            csb_v1_boot_runtime_load_game_from_path_pc34(profile, path,
                                                          &game_time) ==
            CSB_V1_LOAD_OK;
    }
    if (!receipt.runtime_load_succeeded) return 0;
    receipt.runtime_dungeon_ready = profile->runtime.dungeon_handle != NULL;
    receipt.runtime_party_ready = profile->runtime.champion_count >= 0;
    memset(&csbwin_provenance, 0, sizeof(csbwin_provenance));
    receipt.csbwin_save_valid =
        csb_v1_runtime_get_csbwin_save_provenance(&profile->runtime,
                                                  &csbwin_provenance) == 0 &&
        strcmp(csbwin_provenance.source_path, path) == 0;
    if (!receipt.csbwin_save_valid &&
        !csb_v1_runtime_original_atari_save_source_current(
            &profile->runtime)) return 0;
    /* F0435 may have restored CSBGAMEx.BAK over an unreadable selected
     * original slot.  Hash the recovered source only after that transaction;
     * hashing the damaged pre-recovery bytes would make this receipt stale
     * immediately even though the runtime correctly owns the restored save. */
    if (!asset_read_path_alloc(path, &save_bytes, &save_size) || !save_bytes ||
        save_size < sizeof(raw_header)) {
        free(save_bytes);
        return 0;
    }
    memcpy(raw_header, save_bytes, sizeof(raw_header));
    free(save_bytes);
    receipt.runtime_current_level_after = profile->runtime.current_level;
    receipt.runtime_champion_count_after = profile->runtime.champion_count;
    receipt.runtime_game_time_after = game_time;
    if (receipt.csbwin_save_valid) {
        receipt.native_header_fnv1a =
            csb_v1_boot_original_save_file_fnv1a32(path, &receipt.source_size);
        if (receipt.native_header_fnv1a != csbwin_provenance.source_fnv1a ||
            receipt.source_size != csbwin_provenance.source_size) return 0;
    } else {
        receipt.native_header_fnv1a =
            csb_v1_boot_original_save_fnv1a32(raw_header, sizeof(raw_header));
        receipt.source_size = sizeof(raw_header);
    }
    memcpy(receipt.dungeon_md5, profile->dungeon_md5,
           sizeof(receipt.dungeon_md5));
    receipt.source_identity_hash =
        csb_v1_boot_original_save_fnv1a32(
            (const unsigned char *)receipt.dungeon_md5, 32u);
    receipt.source_identity_hash =
        (receipt.source_identity_hash ^ receipt.native_header_fnv1a) *
        16777619u;
    if (receipt.source_identity_hash == 0u) return 0;
    snprintf(receipt.save_path, sizeof(receipt.save_path), "%s", path);
    receipt.source_evidence = receipt.csbwin_save_valid
        ? "CSBWin SaveGame.cpp GAMEBLOCK + ReDMCSB LOADSAVE.C F0435"
        : "ReDMCSB LOADSAVE.C F0435";
    receipt.valid = receipt.runtime_dungeon_ready && receipt.runtime_party_ready &&
        receipt.native_header_fnv1a != 0u && receipt.dungeon_md5[0] != '\0' &&
        receipt.source_identity_hash != 0u;
    if (!receipt.valid) return 0;
    *out_receipt = receipt;
    return 1;
}

int csb_v1_boot_original_save_runtime_receipt_current_pc34(
    const CSB_V1_BootProfile *profile,
    const CSB_V1_BootOriginalSaveRuntimeReceipt_PC34 *receipt)
{
    unsigned char raw_header[512];
    unsigned char *save_bytes = NULL;
    size_t save_size = 0u;
    uint32_t source_identity_hash;

    if (!profile || !receipt || !receipt->valid || !receipt->save_path[0] ||
        !profile->assets_verified || !profile->dungeon_verified ||
        !profile->dungeon_md5[0] ||
        strcmp(profile->dungeon_md5, receipt->dungeon_md5) != 0 ||
        receipt->native_header_fnv1a == 0u ||
        receipt->source_identity_hash == 0u ||
        !(receipt->csbwin_save_valid
              ? csb_v1_boot_original_save_file_fnv1a32(
                    receipt->save_path, NULL) == receipt->native_header_fnv1a
              : csb_v1_runtime_original_atari_save_source_current(
                    &profile->runtime))) {
        return 0;
    }
    if (receipt->csbwin_save_valid) {
        size_t source_size = 0u;
        return csb_v1_boot_original_save_file_fnv1a32(
                   receipt->save_path, &source_size) ==
                   receipt->native_header_fnv1a &&
               source_size == receipt->source_size;
    }
    if (!asset_read_path_alloc(receipt->save_path, &save_bytes, &save_size) ||
        !save_bytes || save_size < sizeof(raw_header)) {
        free(save_bytes);
        return 0;
    }
    memcpy(raw_header, save_bytes, sizeof(raw_header));
    free(save_bytes);
    if (csb_v1_boot_original_save_fnv1a32(raw_header, sizeof(raw_header)) !=
            receipt->native_header_fnv1a) {
        return 0;
    }
    source_identity_hash = csb_v1_boot_original_save_fnv1a32(
        (const unsigned char *)receipt->dungeon_md5, 32u);
    source_identity_hash =
        (source_identity_hash ^ receipt->native_header_fnv1a) * 16777619u;
    return source_identity_hash != 0u &&
           source_identity_hash == receipt->source_identity_hash;
}

static void csb_v1_boot_copy_receipt_path_pc34(char *dst,
                                               size_t dst_size,
                                               const char *src)
{
    if (!dst || dst_size == 0u) {
        return;
    }
    snprintf(dst, dst_size, "%s", src ? src : "");
}

int csb_v1_boot_runtime_save_import_receipt_pc34(
    const CSB_V1_BootProfile *profile,
    const char *dm1_import_path,
    const char *resume_save_path,
    const char *csbwin_save_path,
    CSB_V1_BootRuntimeSaveImportReceipt_PC34 *out_receipt)
{
    CSB_V1_CSBWinSaveDiscoveryResult csbwin;
    CSB_V1_CSBWinDSASaveCorpusReceipt csbwin_dsa;
    int csbwin_rc;

    if (!out_receipt) {
        return 0;
    }
    memset(out_receipt, 0, sizeof(*out_receipt));
    out_receipt->csbwin_shape = CSB_V1_CSBWIN_SHAPE_COUNT;
    out_receipt->csbwin_file_kind = CSB_V1_CSBWIN_SAVE_FILE_NONE;
    out_receipt->csbwin_loader_code = CSB_SAVE_IMPORT_ERR_NULL;
    out_receipt->csbwin_decision_label = "no_csbwin_save_path";
    out_receipt->csbwin_dsa_decision_label = "no_csbwin_save_path";
    out_receipt->source_evidence =
        "ReDMCSB LOADSAVE.C F0433/F0435; ENTRANCE.C F0806; "
        "CSBWin CSBCode.cpp:421-422 csbgame.dat/csbgame.bak; "
        "CSBWin SaveGame.cpp:211-260/298-385 Extended Features DSA";
    if (!profile) {
        return 0;
    }

    out_receipt->boot_profile_ready =
        strcmp(profile->game_id, CSB_V1_BOOT_GAME_ID) == 0 &&
        profile->assets_verified &&
        profile->graphics_verified &&
        profile->dungeon_verified;
    out_receipt->runtime_ready =
        profile->state == CSB_V1_BOOT_STATE_RUNTIME_READY ? 1 : 0;
    out_receipt->save_root_bound = profile->save_root[0] != '\0';
    csb_v1_boot_copy_receipt_path_pc34(out_receipt->save_root,
                                       sizeof(out_receipt->save_root),
                                       profile->save_root);
    out_receipt->save_adapter_available = out_receipt->runtime_ready;
    out_receipt->load_adapter_available = out_receipt->runtime_ready;
    out_receipt->tick_adapter_available = out_receipt->runtime_ready;

    out_receipt->resume_path_present =
        resume_save_path && resume_save_path[0] != '\0';
    csb_v1_boot_copy_receipt_path_pc34(out_receipt->resume_path,
                                       sizeof(out_receipt->resume_path),
                                       resume_save_path);
    out_receipt->dm1_import_path_present =
        dm1_import_path && dm1_import_path[0] != '\0';
    csb_v1_boot_copy_receipt_path_pc34(out_receipt->dm1_import_path,
                                       sizeof(out_receipt->dm1_import_path),
                                       dm1_import_path);

    out_receipt->imported_party_ready = profile->imported_party_ready;
    out_receipt->cmp_import_attempted = profile->cmp_import_attempted;
    out_receipt->cmp_import_succeeded = profile->cmp_import_succeeded;
    out_receipt->cmp_imported_slot = profile->cmp_imported_slot;
    out_receipt->cmp_imported_champion_count =
        profile->cmp_imported_champion_count;

    out_receipt->csbwin_path_present =
        csbwin_save_path && csbwin_save_path[0] != '\0';
    csb_v1_boot_copy_receipt_path_pc34(out_receipt->csbwin_path,
                                       sizeof(out_receipt->csbwin_path),
                                       csbwin_save_path);
    if (out_receipt->csbwin_path_present) {
        memset(&csbwin, 0, sizeof(csbwin));
        csbwin_rc = csb_v1_csbwin_save_loader_boundary_classify_file(
            csbwin_save_path,
            0u,
            &csbwin);
        out_receipt->csbwin_file_kind = csbwin.file_kind;
        out_receipt->csbwin_filename_candidate =
            csbwin.filename_candidate ? 1 : 0;
        /* A compact roster header is useful only to the isolated importer
         * contract. ReDMCSB LOADSAVE.C F0435 / CSBWin SaveGame.cpp adopt
         * GAMEBLOCK state atomically, so boot may attempt a live handoff
         * only after the full verified 512-byte body is present. */
        out_receipt->csbwin_should_attempt_import =
            csbwin.xor512_body_valid ? 1 : 0;
        out_receipt->csbwin_loader_code = csbwin_rc;
        out_receipt->csbwin_contract_match =
            csbwin.loader.contract_match ? 1 : 0;
        out_receipt->csbwin_shape = csbwin.shape;
        out_receipt->csbwin_decision_label =
            csb_v1_csbwin_save_loader_boundary_decision_name(&csbwin);
        memset(&csbwin_dsa, 0, sizeof(csbwin_dsa));
        (void)csb_v1_csbwin_save_loader_boundary_dsa_corpus_receipt_file(
            csbwin_save_path,
            0u,
            &csbwin_dsa);
        out_receipt->csbwin_dsa_corpus_positive =
            csbwin_dsa.corpus_positive ? 1 : 0;
        out_receipt->csbwin_dsa_runtime_handoff_ready =
            csbwin_dsa.runtime_handoff_ready ? 1 : 0;
        out_receipt->csbwin_dsa_extended_tail_valid =
            csbwin_dsa.extended_tail_valid ? 1 : 0;
        out_receipt->csbwin_dsa_section_valid =
            csbwin_dsa.dsa_section_valid ? 1 : 0;
        out_receipt->csbwin_dsa_has_runtime_actions =
            csbwin_dsa.dsa_has_runtime_actions ? 1 : 0;
        out_receipt->csbwin_dsa_gameblock1_valid =
            csbwin_dsa.gameblock1_valid ? 1 : 0;
        out_receipt->csbwin_dsa_gameblock1_body_valid =
            csbwin_dsa.gameblock1_body_valid ? 1 : 0;
        out_receipt->csbwin_dsa_save_bytes_fnv1a =
            csbwin_dsa.save_bytes_fnv1a;
        out_receipt->csbwin_dsa_gameblock1_body_fnv1a =
            csbwin_dsa.gameblock1_body_fnv1a;
        out_receipt->csbwin_dsa_decision_label =
            csb_v1_csbwin_save_loader_boundary_dsa_corpus_decision_name(
                &csbwin_dsa);
    }

    /* LOADSAVE.C F0433/F0435 and the CSBWin CSBGAME filename surface are
     * now represented by this single boot-owned receipt.  Runtime consumers
     * can ask for save/load/import readiness without reconstructing paths or
     * poking the utility-flow internals. */
    out_receipt->valid =
        out_receipt->boot_profile_ready &&
        out_receipt->save_root_bound &&
        (out_receipt->runtime_ready ||
         out_receipt->dm1_import_path_present ||
         out_receipt->resume_path_present ||
         out_receipt->csbwin_path_present);
    return out_receipt->valid;
}

int csb_v1_boot_runtime_import_csbwin_save_from_path_pc34(
    CSB_V1_BootProfile *profile,
    const char *csbwin_save_path,
    CSB_V1_BootRuntimeSaveImportReceipt_PC34 *out_receipt)
{
    int result;

    if (!out_receipt) {
        return 0;
    }
    (void)csb_v1_boot_runtime_save_import_receipt_pc34(
        profile,
        NULL,
        NULL,
        csbwin_save_path,
        out_receipt);
    out_receipt->csbwin_runtime_load_code = CSB_V1_LOAD_ERR_UNREADABLE;
    if (!profile || !csbwin_save_path || csbwin_save_path[0] == '\0') {
        return 0;
    }
    out_receipt->csbwin_runtime_load_attempted =
        out_receipt->runtime_ready &&
        out_receipt->csbwin_path_present &&
        out_receipt->csbwin_should_attempt_import;
    if (!out_receipt->csbwin_runtime_load_attempted) {
        return 0;
    }

    /* ReDMCSB LOADSAVE.C F0435 owns the live load path. CSBWin
     * SaveGame.cpp lines 1707-1770 first opens CSBGAME.DAT, then the
     * .BAK fallback, and copies the decoded save block into runtime state.
     * Keep that policy under boot/runtime so utility and M11 callers do not
     * branch on legacy filenames after the CSB profile is verified. */
    result = csb_v1_runtime_load_game_from_path(&profile->runtime,
                                                csbwin_save_path);
    out_receipt->csbwin_runtime_load_code = result;
    out_receipt->csbwin_runtime_load_succeeded =
        result == CSB_V1_LOAD_OK ? 1 : 0;
    out_receipt->runtime_party_loaded_after =
        profile->runtime.party_state_valid ? 1 : 0;
    out_receipt->runtime_import_source_after =
        profile->runtime.party_state.ImportSource;
    out_receipt->runtime_champion_count_after =
        profile->runtime.party_state.ChampionCount;
    out_receipt->runtime_leader_index_after =
        profile->runtime.party_state.LeaderIndex;
    out_receipt->runtime_current_level_after = profile->runtime.current_level;
    out_receipt->runtime_game_time_after = profile->runtime.game_time;
    out_receipt->runtime_party_x_after = profile->runtime.party_x;
    out_receipt->runtime_party_y_after = profile->runtime.party_y;
    out_receipt->runtime_party_dir_after = profile->runtime.party_dir;
    out_receipt->valid =
        out_receipt->valid && out_receipt->csbwin_runtime_load_succeeded;
    return out_receipt->csbwin_runtime_load_succeeded;
}

int csb_v1_boot_runtime_dsa_save_handoff_receipt_pc34(
    const CSB_V1_BootRuntimeSaveImportReceipt_PC34 *save_import_receipt,
    CSB_V1_BootRuntimeDSASaveHandoffReceipt_PC34 *out_receipt)
{
    if (!out_receipt) {
        return 0;
    }
    memset(out_receipt, 0, sizeof(*out_receipt));
    out_receipt->decision_label = "missing_save_import_receipt";
    out_receipt->source_evidence =
        "CSBWin SaveGame.cpp:211-260/298-385 Extended Features DSA; "
        "ReDMCSB LOADSAVE.C F0435 runtime load handoff";
    if (!save_import_receipt) {
        return 0;
    }

    out_receipt->decision_label =
        save_import_receipt->csbwin_dsa_decision_label
            ? save_import_receipt->csbwin_dsa_decision_label
            : "missing_dsa_decision";
    out_receipt->save_import_receipt_consumed =
        save_import_receipt->valid ? 1 : 0;
    out_receipt->runtime_load_consumed =
        save_import_receipt->csbwin_runtime_load_succeeded ? 1 : 0;
    out_receipt->dsa_corpus_positive =
        save_import_receipt->csbwin_dsa_corpus_positive ? 1 : 0;
    out_receipt->dsa_runtime_handoff_ready =
        save_import_receipt->csbwin_dsa_runtime_handoff_ready ? 1 : 0;
    out_receipt->extended_tail_valid =
        save_import_receipt->csbwin_dsa_extended_tail_valid ? 1 : 0;
    out_receipt->dsa_section_valid =
        save_import_receipt->csbwin_dsa_section_valid ? 1 : 0;
    out_receipt->dsa_has_runtime_actions =
        save_import_receipt->csbwin_dsa_has_runtime_actions ? 1 : 0;
    out_receipt->gameblock1_valid =
        save_import_receipt->csbwin_dsa_gameblock1_valid ? 1 : 0;
    out_receipt->gameblock1_body_valid =
        save_import_receipt->csbwin_dsa_gameblock1_body_valid ? 1 : 0;
    out_receipt->save_bytes_fnv1a =
        save_import_receipt->csbwin_dsa_save_bytes_fnv1a;
    out_receipt->gameblock1_body_fnv1a =
        save_import_receipt->csbwin_dsa_gameblock1_body_fnv1a;
    out_receipt->runtime_party_loaded =
        save_import_receipt->runtime_party_loaded_after ? 1 : 0;
    out_receipt->runtime_import_source_after =
        save_import_receipt->runtime_import_source_after;
    out_receipt->runtime_champion_count_after =
        save_import_receipt->runtime_champion_count_after;
    out_receipt->runtime_current_level_after =
        save_import_receipt->runtime_current_level_after;
    out_receipt->runtime_game_time_after =
        save_import_receipt->runtime_game_time_after;

    out_receipt->valid =
        out_receipt->save_import_receipt_consumed &&
        out_receipt->runtime_load_consumed &&
        out_receipt->dsa_corpus_positive &&
        out_receipt->dsa_runtime_handoff_ready &&
        out_receipt->extended_tail_valid &&
        out_receipt->dsa_section_valid &&
        out_receipt->dsa_has_runtime_actions &&
        out_receipt->gameblock1_valid &&
        out_receipt->gameblock1_body_valid &&
        out_receipt->save_bytes_fnv1a != 0u &&
        out_receipt->gameblock1_body_fnv1a != 0u &&
        out_receipt->runtime_party_loaded &&
        out_receipt->runtime_import_source_after == CSB_SAVE_IMPORT_SOURCE &&
        out_receipt->runtime_champion_count_after > 0 &&
        out_receipt->runtime_champion_count_after <= CSB_V1_MAX_CHAMPIONS;
    return out_receipt->valid;
}

int csb_v1_boot_runtime_tick_pc34(
    CSB_V1_BootProfile *profile,
    uint32_t *out_game_time)
{
    int result;

    if (out_game_time) {
        *out_game_time = 0U;
    }
    if (!profile) {
        return 0;
    }
    /* ReDMCSB BASE.C/LOADSAVE.C keep the 55 ms CSB V1 tick under the
     * live game profile. M11 should only ask boot to advance it. */
    result = csb_v1_runtime_tick_v1(&profile->runtime);
    if (out_game_time) {
        *out_game_time = profile->runtime.game_time;
    }
    return result;
}

int csb_v1_boot_runtime_set_dungeon_view_palette_index_pc34(
    CSB_V1_BootProfile *profile, int palette_index)
{
    if (!profile) return -1;
    return csb_v1_runtime_set_dungeon_view_palette_index(
        &profile->runtime, palette_index);
}

int csb_v1_boot_runtime_object_icon_index_pc34(
    const CSB_V1_BootProfile *profile,
    unsigned short thing)
{
    if (!profile) {
        return -1;
    }
    /* ReDMCSB OBJECT.C F0031/F0033 object identity stays inside the
     * CSB runtime profile loaded by boot. M11 only asks for the result. */
    return csb_v1_runtime_object_icon_index_from_boot_profile_pc34(
        profile,
        thing);
}

int csb_v1_boot_runtime_object_action_set_index_pc34(
    const CSB_V1_BootProfile *profile,
    unsigned short thing)
{
    if (!profile) {
        return -1;
    }
    return csb_v1_runtime_object_action_set_index_from_boot_profile_pc34(
        profile,
        thing);
}

uint16_t csb_v1_boot_runtime_object_allowed_slots_pc34(
    const CSB_V1_BootProfile *profile,
    unsigned short thing)
{
    if (!profile) {
        return 0U;
    }
    /* ReDMCSB DATA.C G0311/CHAMPION.C inventory placement uses source
     * object-info masks owned by the CSB runtime. */
    return csb_v1_runtime_object_allowed_slots_from_boot_profile_pc34(
        profile,
        thing);
}

int csb_v1_boot_runtime_object_name_pc34(
    const CSB_V1_BootProfile *profile,
    unsigned short thing,
    char *out,
    size_t out_size)
{
    if (!profile) {
        if (out && out_size > 0U) {
            out[0] = '\0';
        }
        return 0;
    }
    return csb_v1_runtime_object_name_from_boot_profile_pc34(
        profile,
        thing,
        out,
        out_size);
}

int csb_v1_boot_runtime_read_container_slots_pc34(
    const CSB_V1_BootProfile *profile,
    unsigned short container_thing,
    unsigned short out_slots[8])
{
    if (!profile) {
        return -1;
    }
    /* ReDMCSB CHEST.C F0333/F0334 traverses and rewrites container thing
     * chains in the live dungeon tables; boot owns that runtime handle. */
    return csb_v1_runtime_read_container_slots_from_boot_profile_pc34(
        profile,
        container_thing,
        out_slots);
}

int csb_v1_boot_runtime_write_container_slots_pc34(
    CSB_V1_BootProfile *profile,
    unsigned short container_thing,
    const unsigned short slots[8])
{
    if (!profile) {
        return 0;
    }
    return csb_v1_runtime_write_container_slots_from_boot_profile_pc34(
        profile,
        container_thing,
        slots);
}

int csb_v1_boot_runtime_set_thing_next_pc34(
    CSB_V1_BootProfile *profile,
    unsigned short thing,
    unsigned short next_thing)
{
    if (!profile) {
        return 0;
    }
    return csb_v1_runtime_set_thing_next_from_boot_profile_pc34(
        profile,
        thing,
        next_thing);
}

int csb_v1_boot_runtime_write_inventory_slot_pc34(
    CSB_V1_BootProfile *profile,
    int champion_index,
    int csb_slot,
    unsigned short thing)
{
    if (!profile) {
        return 0;
    }
    /* ReDMCSB CHAMPION.C F0302 mutates champion slots in the runtime
     * party tables. Keep M11 writes behind the boot/runtime boundary. */
    return csb_v1_runtime_write_inventory_slot_from_boot_profile_pc34(
        profile,
        champion_index,
        csb_slot,
        thing);
}

int csb_v1_boot_runtime_write_leader_hand_pc34(
    CSB_V1_BootProfile *profile,
    unsigned short thing)
{
    if (!profile) {
        return 0;
    }
    return csb_v1_runtime_write_leader_hand_from_boot_profile_pc34(
        profile,
        thing);
}

int csb_v1_boot_runtime_write_champion_vitals_pc34(
    CSB_V1_BootProfile *profile,
    int champion_index,
    int current_health,
    int current_stamina,
    int current_mana)
{
    if (!profile) {
        return 0;
    }
    return csb_v1_runtime_write_champion_vitals_from_boot_profile_pc34(
        profile,
        champion_index,
        current_health,
        current_stamina,
        current_mana);
}

int csb_v1_boot_runtime_m11_mirror_receipt_pc34(
    const CSB_V1_BootProfile *profile,
    CSB_V1_RuntimeM11MirrorReceipt_PC34 *out_receipt)
{
    if (!profile) {
        csb_v1_runtime_m11_mirror_receipt_init_pc34(out_receipt);
        return 0;
    }
    /* ReDMCSB LOADSAVE.C F0435/CHAMPION.C globals are runtime-owned after
     * boot handoff. M11 should consume one boot-issued mirror receipt. */
    return csb_v1_runtime_m11_mirror_receipt_from_boot_profile_pc34(
        profile,
        out_receipt);
}

int csb_v1_boot_runtime_trigger_front_wall_ornament_click_pc34(
    CSB_V1_BootProfile *profile,
    unsigned short leader_hand_thing,
    unsigned short *out_leader_hand_thing)
{
    if (!profile) {
        if (out_leader_hand_thing) {
            *out_leader_hand_thing = leader_hand_thing;
        }
        return 0;
    }
    /* ReDMCSB MOVESENS.C F0276 lines 1737-1785: front-wall ornament clicks
     * enter the live CSB sensor path, so boot owns the runtime mutation. */
    return csb_v1_runtime_trigger_front_wall_ornament_click_from_boot_profile_pc34(
        profile,
        leader_hand_thing,
        out_leader_hand_thing);
}

int csb_v1_boot_runtime_trigger_front_door_button_click_pc34(
    CSB_V1_BootProfile *profile,
    unsigned short leader_hand_thing)
{
    return profile
        ? csb_v1_runtime_trigger_front_door_button_click_from_boot_profile_pc34(
              profile, leader_hand_thing)
        : 0;
}

int csb_v1_boot_runtime_grab_floor_object_pc34(
    CSB_V1_BootProfile *profile,
    int view_cell,
    unsigned short *out_thing)
{
    return profile
        ? csb_v1_runtime_grab_floor_object_for_view_cell_pc34(
              &profile->runtime, view_cell, out_thing)
        : 0;
}

int csb_v1_boot_set_imported_party(CSB_V1_BootProfile *profile,
                                   const CSB_V1_PartyState *party)
{
    if (!profile || !party) return -1;
    if (party->ChampionCount <= 0 ||
        party->ChampionCount > CSB_V1_MAX_CHAMPIONS) {
        return -1;
    }
    profile->imported_party = *party;
    profile->imported_party_ready = 1;
    return 0;
}

int csb_v1_boot_set_imported_party_from_cmp(CSB_V1_BootProfile *profile,
                                            const uint8_t *cmp_buf,
                                            size_t cmp_size)
{
    if (!profile || !cmp_buf) return -1;
    (void)cmp_size;
    /* ReDMCSB CEDT002/CEDT021 persists only a CMP portrait/name/title
     * record. It cannot establish the champion's stats, possessions or slot,
     * which instead come from the original DM save/import route. Do not turn
     * a portrait-only file into a synthetic live party member. */
    profile->cmp_import_attempted = 1;
    profile->cmp_import_succeeded = 0;
    profile->cmp_imported_slot = -1;
    return -1;
}

int csb_v1_boot_mark_imported_party_ready(CSB_V1_BootProfile *profile)
{
    if (!profile) return -1;
    profile->cmp_import_attempted = 1;
    if (profile->imported_party.ChampionCount <= 0 ||
        profile->imported_party.ChampionCount > CSB_V1_MAX_CHAMPIONS) {
        return -1;
    }
    profile->cmp_import_succeeded = 1;
    profile->cmp_imported_champion_count =
        profile->imported_party.ChampionCount;
    profile->imported_party_ready = 1;
    return 0;
}

void csb_v1_boot_reset_engine_version_to_dm1(void)
{
    csb_v1_engine_version_display_set_csb(0);
}

void csb_v1_boot_set_save_root(CSB_V1_BootProfile *profile, const char *save_dir)
{
    if (!profile) return;
    if (save_dir && save_dir[0] != '\0') {
        csb_v1_boot_copy(profile->save_root, sizeof(profile->save_root), save_dir);
    } else if (profile->asset_root[0] != '\0') {
        snprintf(profile->save_root, sizeof(profile->save_root),
                 "%s/../%s", profile->asset_root, CSB_V1_BOOT_SAVE_SUBDIR);
    } else {
        csb_v1_boot_copy(profile->save_root, sizeof(profile->save_root),
                         csb_v1_runtime_save_dir());
    }
}

int csb_v1_boot_profile_from_startup_real_receipt_pc34(
    const CSB_V1_StartupRealReceipt *receipt, CSB_V1_BootProfile *out_profile)
{
    CSB_V1_StartupRealReceipt proof;
    if (!receipt || !out_profile || !receipt->matched ||
        !receipt->assets_verified || !receipt->graphics_verified ||
        !receipt->dungeon_verified || !receipt->asset_root[0] ||
        !receipt->graphics_md5[0] || !receipt->dungeon_md5[0] ||
        receipt->receipt_hash == 0u) return 0;
    proof = *receipt;
    if (!csb_v1_startup_real_receipt_recompute_hash(&proof)) return 0;
    csb_v1_boot_profile_init(out_profile);
    if (csb_v1_boot_scan_assets(out_profile, receipt->asset_root) != 0 ||
        !out_profile->assets_verified || !out_profile->graphics_verified ||
        !out_profile->dungeon_verified ||
        strcmp(out_profile->graphics_md5, receipt->graphics_md5) != 0 ||
        strcmp(out_profile->dungeon_md5, receipt->dungeon_md5) != 0) {
        csb_v1_boot_cleanup(out_profile);
        return 0;
    }
    return 1;
}

static int csb_v1_boot_scan_assets_impl(CSB_V1_BootProfile *profile,
                                       const char *data_dir)
{
    char graphics_path[ASSET_PATH_MAX];
    char dungeon_path[ASSET_PATH_MAX];
    int graphics_match = -1;
    int dungeon_match = -1;
    const CSB_V1_VariantInfo *variant;
    const char *root;

    if (!profile) return -1;
    root = (data_dir && data_dir[0] != '\0') ? data_dir : ".";
    csb_v1_boot_copy(profile->asset_root, sizeof(profile->asset_root), root);
    /* A reused launcher profile must not carry stale CSB paths across scans.
     * ReDMCSB only enters the CSB load path after the current media probe has
     * selected CSB and found a dungeon to load.
     * Source: ReDMCSB ENTRANCE.C F0806 lines 409-441
     * Source: ReDMCSB LOADSAVE.C F0435 lines 1936-1944 */
    profile->assets_verified = 0;
    profile->graphics_verified = 0;
    profile->dungeon_verified = 0;
    profile->graphics_path[0] = '\0';
    profile->dungeon_path[0] = '\0';
    profile->graphics_md5[0] = '\0';
    profile->dungeon_md5[0] = '\0';
    csb_v1_boot_free_native_media(profile);
    free(profile->fmtowns_graphics_bytes);
    free(profile->fmtowns_dungeon_bytes);
    free(profile->fmtowns_executable_bytes);
    free(profile->fmtowns_mini_bytes);
    free(profile->fmtowns_title_bytes);
    free(profile->fmtowns_story_bytes);
    free(profile->fmtowns_ending_bytes);
    free(profile->fmtowns_switch_bytes);
    free(profile->fmtowns_utility_bytes);
    {
        uint16_t cleanup_index;
        for (cleanup_index = 0u;
             cleanup_index < profile->fmtowns_portrait_count;
             ++cleanup_index)
            free(profile->fmtowns_portrait_bytes[cleanup_index]);
    }
    profile->fmtowns_portrait_count = 0u;
    profile->fmtowns_graphics_bytes = NULL;
    profile->fmtowns_graphics_size = 0u;
    profile->fmtowns_dungeon_bytes = NULL;
    profile->fmtowns_dungeon_size = 0u;
    profile->fmtowns_executable_bytes = NULL;
    profile->fmtowns_executable_size = 0u;
    profile->fmtowns_mini_bytes = NULL;
    profile->fmtowns_mini_size = 0u;
    profile->fmtowns_title_bytes = NULL;
    profile->fmtowns_title_size = 0u;
    profile->fmtowns_story_bytes = NULL;
    profile->fmtowns_story_size = 0u;
    profile->fmtowns_ending_bytes = NULL;
    profile->fmtowns_ending_size = 0u;
    profile->fmtowns_switch_bytes = NULL;
    profile->fmtowns_switch_size = 0u;
    profile->fmtowns_utility_bytes = NULL;
    profile->fmtowns_utility_size = 0u;
    profile->graphics_kind = CSB_V1_ASSET_GFX_ARCHIVE_NONE;
    profile->variant_id = CSB_V1_VARIANT_UNKNOWN;
    csb_v1_boot_reset_csbgraphics(profile);

    /* A successful csb_v1_boot_enter_game() hands the verified DUNGEON.DAT
     * off to the runtime as profile->runtime.dungeon_handle and to the global
     * singleton via csb_v1_dungeon_set_current().  A follow-up rescan
     * (different data_dir, removed asset, launcher refresh) must not leave
     * that handoff alive: the runtime-owned handle would still point at the
     * previous heap allocation, the global singleton would still expose the
     * previous dungeon through csb_v1_dungeon_get_current(), and the next
     * enter_game() would either fail to replace the handle (when verification
     * fails) or silently keep serving the previous dungeon through the new
     * profile paths.  Release the handle and reset the singleton here, before
     * the rescan-driven profile fields are populated.  The full runtime
     * re-init still happens in csb_v1_boot_enter_game() on the next launch.
     * Source: ReDMCSB DUNGEON.C F0173/F0174 lines 2724-2755
     * Source: ReDMCSB LOADSAVE.C F0435 lines 1936-1944 */
    if (profile->runtime.dungeon_handle != NULL ||
        csb_v1_dungeon_get_current() != NULL) {
        csb_v1_dungeon_unload();
        free(profile->runtime.dungeon_handle);
        profile->runtime.dungeon_handle = NULL;
    }

    if (csb_v1_boot_scan_required_paths_fast(root,
                                             graphics_path,
                                             sizeof(graphics_path),
                                             &graphics_match,
                                             dungeon_path,
                                             sizeof(dungeon_path),
                                             &dungeon_match) ||
        csb_v1_boot_scan_required_paths(root,
                                        graphics_path,
                                        sizeof(graphics_path),
                                        &graphics_match,
                                        dungeon_path,
                                        sizeof(dungeon_path),
                                        &dungeon_match)) {
        profile->graphics_verified = 1;
        profile->dungeon_verified = 1;
    }
    if (profile->graphics_verified) {
        csb_v1_boot_copy(profile->graphics_path, sizeof(profile->graphics_path),
                         graphics_path);
        csb_v1_boot_copy(profile->graphics_md5, sizeof(profile->graphics_md5),
                         g_csb_boot_graphics_hashes[graphics_match]);
        profile->graphics_kind = csb_v1_boot_graphics_kind(graphics_path);
        profile->variant_id = g_csb_boot_graphics_variants[graphics_match];
        if (profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI) {
            char amigaTitlePath[ASSET_PATH_MAX];
            int samePackageTitle =
                csb_v1_boot_root_is_selected_amiga31_cache(root)
                    ? FSP_FindUniqueFileIgnoreCase(root, "TITL.DAT", amigaTitlePath,
                                                   sizeof(amigaTitlePath)) == 1
                    : csb_v1_boot_selected_amiga31_title_path(
                        graphics_path, amigaTitlePath, sizeof(amigaTitlePath));
            if (!samePackageTitle ||
                !asset_file_matches_md5(amigaTitlePath,
                                        "5b590ea3a6f5eed513b5678b01468ee4")) {
                /* The shared bytes are not an edition identity.  In
                 * particular they must never resurrect the nonexistent
                 * DOS/Windows CSB catalogue entry. */
                profile->graphics_verified = 0;
                profile->graphics_path[0] = '\0';
                profile->graphics_md5[0] = '\0';
                profile->graphics_kind = CSB_V1_ASSET_GFX_ARCHIVE_NONE;
                profile->variant_id = CSB_V1_VARIANT_UNKNOWN;
            }
        }
    }
    if (profile->dungeon_verified) {
        csb_v1_boot_copy(profile->dungeon_path, sizeof(profile->dungeon_path),
                         dungeon_path);
        csb_v1_boot_copy(profile->dungeon_md5, sizeof(profile->dungeon_md5),
                         g_csb_boot_dungeon_hashes[dungeon_match]);
    }

    if (profile->graphics_verified &&
        ((profile->variant_id == CSB_V1_VARIANT_AMIGA31_EN &&
          !csb_v1_amiga_english_package_ready(profile->graphics_path, "amiga31-en")) ||
         (profile->variant_id == CSB_V1_VARIANT_AMIGA35_EN &&
          !csb_v1_amiga_english_package_ready(profile->graphics_path, "amiga35-en")))) {
        profile->graphics_verified = 0;
    }
    profile->assets_verified = profile->graphics_verified && profile->dungeon_verified;
    if (profile->assets_verified &&
        !csb_v1_boot_load_native_runtime_pair_pc34(profile)) {
        profile->assets_verified = 0;
        profile->graphics_verified = 0;
        profile->dungeon_verified = 0;
    }
    /* SWSHSND.C G0746 is optional startup media. Its absence must not turn a
     * verified graphics/dungeon package into a synthetic sound route. */
    (void)csb_v1_boot_load_swoosh_source_pc34(profile);
    if (profile->variant_id == CSB_V1_VARIANT_UNKNOWN && profile->dungeon_verified) {
        profile->variant_id = CSB_V1_VARIANT_UNKNOWN;
    }
    variant = csb_v1_runtime_get_variant_info(profile->variant_id);
    csb_v1_boot_copy(profile->variant_label, sizeof(profile->variant_label),
                     variant->name);
    csb_v1_boot_copy(profile->media_ref, sizeof(profile->media_ref),
                     variant->media_ref);
    csb_v1_boot_copy(profile->version_id, sizeof(profile->version_id),
                     profile->graphics_md5[0] ? profile->graphics_md5 : "unknown");
    if (profile->save_root[0] == '\0') {
        csb_v1_boot_set_save_root(profile, NULL);
    }
    (void)csb_v1_boot_scan_csbgraphics(profile, NULL);
    csb_v1_boot_startup_assets_resolve_pc34(profile);
    if (profile->assets_verified) {
        profile->state = CSB_V1_BOOT_STATE_ASSETS_READY;
        return 0;
    }
    profile->state = CSB_V1_BOOT_STATE_PROFILE_READY;
    return -1;
}

static int csb_v1_boot_selected_atari_dungeon_path_pc34(
    const char *graphics_path, char *dungeon_path, size_t dungeon_path_size)
{
    const char *last_separator;
    const char *previous_separator = NULL;
    const char *cursor;
    size_t prefix_length;
    const char *entry;
    const char *slash;
    int written;

    if (!graphics_path || !graphics_path[0] || !dungeon_path ||
        dungeon_path_size == 0u) return 0;
    dungeon_path[0] = '\0';
    last_separator = NULL;
    for (cursor = graphics_path;
         (cursor = strstr(cursor, "::")) != NULL; cursor += 2) {
        previous_separator = last_separator;
        last_separator = cursor;
    }
    if (last_separator && previous_separator) {
        size_t disk_length = (size_t)(last_separator - previous_separator - 2);
        char disk_name[ASSET_PATH_MAX];
        if (disk_length == 0u || disk_length >= sizeof(disk_name)) return 0;
        memcpy(disk_name, previous_separator + 2, disk_length);
        disk_name[disk_length] = '\0';
        if (csb_v1_boot_has_suffix_pc34(disk_name, ".st") ||
            csb_v1_boot_has_suffix_pc34(disk_name, ".stx") ||
            csb_v1_boot_has_suffix_pc34(disk_name, ".msa")) {
            prefix_length = (size_t)(last_separator - graphics_path);
            if (prefix_length + sizeof("::DUNGEON.DAT") > dungeon_path_size)
                return 0;
            memcpy(dungeon_path, graphics_path, prefix_length);
            memcpy(dungeon_path + prefix_length, "::DUNGEON.DAT",
                   sizeof("::DUNGEON.DAT"));
            return 1;
        }
    }
    if (last_separator) {
        entry = last_separator + 2;
        slash = strrchr(entry, '/');
        prefix_length = slash
            ? (size_t)(slash + 1 - graphics_path)
            : (size_t)(last_separator + 2 - graphics_path);
    } else {
        slash = strrchr(graphics_path, '/');
#if defined(_WIN32)
        {
            const char *backslash = strrchr(graphics_path, '\\');
            if (backslash && (!slash || backslash > slash)) slash = backslash;
        }
#endif
        prefix_length = slash ? (size_t)(slash + 1 - graphics_path) : 0u;
    }
    written = snprintf(dungeon_path, dungeon_path_size, "%.*sDUNGEON.DAT",
                       (int)prefix_length, graphics_path);
    return written > 0 && (size_t)written < dungeon_path_size;
}

static int csb_v1_boot_scan_selected_graphics_pc34(
    CSB_V1_BootProfile *profile, const char *data_dir,
    const char *graphics_path, const char *graphics_md5)
{
    const CSB_V1_VariantInfo *variant;
    char dungeon_path[ASSET_PATH_MAX];
    const char *expected_dungeon_md5 = "6695d2acebce49f95db1d8f3a5c733de";
    int graphics_index;
    int dungeon_index;

    if (!profile || !data_dir || !graphics_path || !graphics_md5) return 0;
    for (graphics_index = 0;
         g_csb_boot_graphics_hashes[graphics_index] != NULL;
         ++graphics_index) {
        if (strcmp(g_csb_boot_graphics_hashes[graphics_index],
                   graphics_md5) == 0) break;
    }
    if (!g_csb_boot_graphics_hashes[graphics_index] ||
        (g_csb_boot_graphics_variants[graphics_index] !=
             CSB_V1_VARIANT_ST20_EN &&
         g_csb_boot_graphics_variants[graphics_index] !=
             CSB_V1_VARIANT_ST21_EN &&
         g_csb_boot_graphics_variants[graphics_index] != CSB_V1_VARIANT_AMIGA31_EN &&
         g_csb_boot_graphics_variants[graphics_index] != CSB_V1_VARIANT_AMIGA31_MULTI &&
         g_csb_boot_graphics_variants[graphics_index] != CSB_V1_VARIANT_AMIGA35_EN &&
         g_csb_boot_graphics_variants[graphics_index] != CSB_V1_VARIANT_AMIGA35_MULTI) ||
        !asset_file_matches_md5(graphics_path, graphics_md5)) return 0;
    variant = csb_v1_runtime_get_variant_info(
        g_csb_boot_graphics_variants[graphics_index]);
    if (!variant || !variant->md5_dungeon) return 0;
    if (variant->id == CSB_V1_VARIANT_AMIGA31_MULTI) {
        char title_path[ASSET_PATH_MAX];
        if (!csb_v1_boot_selected_amiga31_title_path(
                graphics_path, title_path, sizeof(title_path)) ||
            !asset_file_matches_md5(
                title_path, "5b590ea3a6f5eed513b5678b01468ee4") ||
            !csb_v1_amiga_selected_companion(
                graphics_path, "Dungeon.DAT", dungeon_path,
                sizeof(dungeon_path))) return 0;
    } else if (variant->id == CSB_V1_VARIANT_AMIGA31_EN ||
        variant->id == CSB_V1_VARIANT_AMIGA35_EN ||
        variant->id == CSB_V1_VARIANT_AMIGA35_MULTI) {
        const char *id = variant->id == CSB_V1_VARIANT_AMIGA31_EN
            ? "amiga31-en" : variant->id == CSB_V1_VARIANT_AMIGA35_EN
                ? "amiga35-en" : NULL;
        if ((id && !csb_v1_amiga_english_package_ready(graphics_path, id)) ||
            !csb_v1_amiga_selected_companion(graphics_path, "DUNGEON.DAT",
                dungeon_path, sizeof(dungeon_path))) return 0;
    } else if (!csb_v1_boot_selected_atari_dungeon_path_pc34(
            graphics_path, dungeon_path, sizeof(dungeon_path))) return 0;
    expected_dungeon_md5 = variant->md5_dungeon;
    for (dungeon_index = 0; g_csb_boot_dungeon_hashes[dungeon_index] != NULL;
         ++dungeon_index) {
        if (strcmp(g_csb_boot_dungeon_hashes[dungeon_index],
                   expected_dungeon_md5) == 0) break;
    }
    if (!g_csb_boot_dungeon_hashes[dungeon_index] ||
        !asset_file_matches_md5(dungeon_path, expected_dungeon_md5)) return 0;

    csb_v1_boot_copy(profile->asset_root, sizeof(profile->asset_root), data_dir);
    csb_v1_boot_copy(profile->graphics_path, sizeof(profile->graphics_path),
                     graphics_path);
    csb_v1_boot_copy(profile->dungeon_path, sizeof(profile->dungeon_path),
                     dungeon_path);
    csb_v1_boot_copy(profile->graphics_md5, sizeof(profile->graphics_md5),
                     graphics_md5);
    csb_v1_boot_copy(profile->dungeon_md5, sizeof(profile->dungeon_md5),
                     expected_dungeon_md5);
    profile->graphics_kind = csb_v1_boot_graphics_kind(graphics_path);
    profile->variant_id = g_csb_boot_graphics_variants[graphics_index];
    profile->graphics_verified = 1;
    profile->dungeon_verified = 1;
    profile->assets_verified =
        csb_v1_boot_load_native_runtime_pair_pc34(profile);
    if (!profile->assets_verified) {
        profile->graphics_verified = 0;
        profile->dungeon_verified = 0;
        return 0;
    }
    if (variant->id == CSB_V1_VARIANT_AMIGA31_EN ||
        variant->id == CSB_V1_VARIANT_AMIGA31_MULTI ||
        variant->id == CSB_V1_VARIANT_AMIGA35_EN ||
        variant->id == CSB_V1_VARIANT_AMIGA35_MULTI) {
        /* Keep the optional startup consumers from ordinary boot admission. */
        (void)csb_v1_boot_load_swoosh_source_pc34(profile);
        csb_v1_boot_startup_assets_resolve_pc34(profile);
    }
    csb_v1_boot_copy(profile->variant_label, sizeof(profile->variant_label), variant->name);
    csb_v1_boot_copy(profile->media_ref, sizeof(profile->media_ref), variant->media_ref);
    csb_v1_boot_copy(profile->version_id, sizeof(profile->version_id),
                     graphics_md5);
    profile->state = CSB_V1_BOOT_STATE_ASSETS_READY;
    return 1;
}

int csb_v1_boot_scan_assets(CSB_V1_BootProfile *profile, const char *data_dir)
{
    int result;

    /* A CSB boot checks many source-owned hash alternatives. Keep one
     * persistent-cache inventory open for the entire transaction so each
     * lookup does not reload, grow, and free the large cache independently. */
    asset_scan_cache_batch_begin();
    result = csb_v1_boot_scan_assets_impl(profile, data_dir);
    asset_scan_cache_batch_end();
    return result;
}

int csb_v1_boot_probe_available(const char *data_dir)
{
    CSB_V1_BootProfile profile;
    int available;
    csb_v1_boot_profile_init(&profile);
    available = csb_v1_boot_scan_assets(&profile, data_dir) == 0;
    /* A probe does not transfer ownership of the scanned native media. */
    csb_v1_boot_cleanup(&profile);
    return available;
}

static uint32_t csb_v1_boot_atari_os_random_seed(void)
{
    struct timespec now;
#if defined(__ANDROID__)
    if (clock_gettime(CLOCK_REALTIME, &now) == 0)
#else
    if (timespec_get(&now, TIME_UTC) == TIME_UTC)
#endif
        return (uint32_t)now.tv_sec ^ ((uint32_t)now.tv_nsec << 1);
    return (uint32_t)time(NULL);
}

int csb_v1_boot_enter_game(CSB_V1_BootProfile *profile)
{
    uint8_t f31_layout[10000];
    uint8_t *f31_layout_cache;
    CSB_V1_FmtownsItemDecodeReceipt f31_layout_receipt;
    CSB_V1_F31InventorySlotRectangle f31_rectangles[38];
    int f31_rectangle_index;
    if (!profile || !profile->assets_verified) return -1;
    /* The launcher may carry several game profiles at once.  Do not let an
     * aggregate READY bit alone hand a non-CSB or partial profile to the CSB
     * runtime: ReDMCSB enters the CSB dungeon only after the CSB entrance/media
     * path has selected C28_ENTRANCE_CSB and the load path has a dungeon header
     * to consume.
     * Source: ReDMCSB ENTRANCE.C F0806 lines 409-441
     * Source: ReDMCSB LOADSAVE.C F0435 lines 1936-1944 */
    if (strcmp(profile->game_id, CSB_V1_BOOT_GAME_ID) != 0 ||
        !profile->graphics_verified ||
        !profile->dungeon_verified ||
        profile->graphics_path[0] == '\0' ||
        profile->dungeon_path[0] == '\0') {
        return -1;
    }
    /* Explicit launch-to-runtime assumption gate.  This is the source-locked
     * boundary that catches DM1-shape defaults leaking into the CSB profile
     * (e.g. (11,29) HoC start, raw DM1 variant ordinal, non-CSB tick quantum).
     * The reason string is exposed via csb_v1_boot_last_assumption_reason()
     * so a misrouted profile can be attributed to a specific CSB invariant.
     * Source: ReDMCSB ENTRANCE.C F0806 lines 409-441
     * Source: ReDMCSB LOADSAVE.C F0435 lines 1940-1944
     * Source: csb_v1_runtime_pc34_compat.h CSB_V1_TICK_MS_NOMINAL */
    if (csb_v1_boot_assume_no_dm1_runtime(profile) != 0) {
        return -1;
    }
    if (profile->save_root[0] == '\0') {
        csb_v1_boot_set_save_root(profile, NULL);
    }
    profile->fmtowns_inventory_rectangles_valid = 0;
    if (profile->variant_id == CSB_V1_VARIANT_FMTOWNS_EN ||
        profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA) {
        /* Direct boot probes/CLI users can hand this API the authenticated
         * loose CD tree. M12 may already have staged the selected F31 into
         * bounded memory; when it has not, bind the same source-owned
         * CDATA/CJDATA files and companions here before validating C696. */
        if (!profile->fmtowns_graphics_bytes &&
            !csb_v1_boot_reselect_fmtowns_variant_pc34(
                profile, profile->asset_root, profile->variant_id)) {
            return -1;
        }
        /* F0641 loads C696 only after the selected F31 graphics package is
         * admitted. Preserve that exact ownership at the host boundary. */
        if (!profile->fmtowns_graphics_bytes ||
            !csb_v1_fmtowns_graphics_copy_raw_item(
                profile->fmtowns_graphics_bytes, profile->fmtowns_graphics_size,
                696u, f31_layout, sizeof(f31_layout), &f31_layout_receipt) ||
            !f31_layout_receipt.valid ||
            !csb_v1_media720_f0635_f31_inventory_rectangles(
                f31_layout, f31_layout_receipt.stream_byte_count, 0,
                f31_rectangles) ||
            !csb_v1_media720_f0635_f31_chest_rectangles(
                f31_layout, f31_layout_receipt.stream_byte_count, 0,
                f31_rectangles + 30)) {
            return -1;
        }
        f31_layout_cache = (uint8_t *)malloc(
            f31_layout_receipt.stream_byte_count);
        if (!f31_layout_cache) return -1;
        memcpy(f31_layout_cache, f31_layout,
               f31_layout_receipt.stream_byte_count);
        free(profile->fmtowns_layout696_bytes);
        profile->fmtowns_layout696_bytes = f31_layout_cache;
        profile->fmtowns_layout696_size =
            f31_layout_receipt.stream_byte_count;
        for (f31_rectangle_index = 0; f31_rectangle_index < 38;
             ++f31_rectangle_index) {
            profile->fmtowns_inventory_rectangle_x[f31_rectangle_index] =
                (int16_t)f31_rectangles[f31_rectangle_index].x;
            profile->fmtowns_inventory_rectangle_y[f31_rectangle_index] =
                (int16_t)f31_rectangles[f31_rectangle_index].y;
            profile->fmtowns_inventory_rectangle_width[f31_rectangle_index] =
                (int16_t)f31_rectangles[f31_rectangle_index].width;
            profile->fmtowns_inventory_rectangle_height[f31_rectangle_index] =
                (int16_t)f31_rectangles[f31_rectangle_index].height;
        }
        profile->fmtowns_inventory_rectangles_valid = 1;
    }
    /* Re-entering the CSB profile replaces the live dungeon context just as
     * ReDMCSB's global dungeon/map state is replaced when a new game is
     * loaded.  Clear the previous heap-owned runtime before csb_v1_runtime_init
     * overwrites its handle fields.
     * Source: ReDMCSB LOADSAVE.C F0435 lines 1936-1944
     * Source: ReDMCSB DUNGEON.C F0173/F0174 lines 2724-2755 */
    csb_v1_runtime_cleanup(&profile->runtime);
    csb_v1_runtime_init(&profile->runtime, profile->asset_root);
    /* ReDMCSB CEDTINC7.C / CEDTDATA.C owns the Utility Disk handoff.  The
     * selected core files may be in a private cache, so retain the M12
     * scanner-admitted originals root for its hash-only media lookup. */
    profile->runtime.utility_search_dir = profile->utility_search_root[0]
        ? profile->utility_search_root : profile->asset_root;
    profile->runtime.variant_id = profile->variant_id;
    if ((profile->variant_id == CSB_V1_VARIANT_FMTOWNS_EN &&
         !csb_v1_boot_bind_fmtowns_en_message_font(profile)) ||
        ((profile->variant_id == CSB_V1_VARIANT_AMIGA31_EN ||
          profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI ||
          profile->variant_id == CSB_V1_VARIANT_AMIGA35_EN ||
          profile->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI) &&
         !csb_v1_boot_bind_amiga_message_font(profile))) {
        csb_v1_runtime_cleanup(&profile->runtime);
        profile->state = CSB_V1_BOOT_STATE_ASSETS_READY;
        return -1;
    }
    /* ReDMCSB BASE.C:193-194 (MEDIA551 F31E/F31J) initializes
     * G0349 to 31459, not the PC/I34 zero default. Bind only at fresh
     * runtime creation; a later source save restore owns its saved seed. */
    if (profile->variant_id == CSB_V1_VARIANT_FMTOWNS_EN ||
        profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA) {
        profile->runtime.csbwin_random_seed = 31459u;
    } else if (profile->variant_id == CSB_V1_VARIANT_ST20_EN ||
               profile->variant_id == CSB_V1_VARIANT_ST21_EN) {
        /* ReDMCSB BASE.C:180 initializes S20/S21 G0349 from TOS Random(),
         * before the first F0027 draw. A fresh host clock value supplies
         * that OS-owned entropy; saved games restore their persisted G0349. */
        profile->runtime.csbwin_random_seed =
            csb_v1_boot_atari_os_random_seed();
    }
    profile->runtime.difficulty = CSB_V1_DIFFICULTY_UNBOUND;
    profile->runtime.save_dir = profile->save_root;
    profile->runtime.dungeon_path = profile->dungeon_path;
    profile->runtime.graphics_path = profile->graphics_path;
    profile->runtime.dungeon_asset.path = profile->dungeon_path;
    profile->runtime.dungeon_asset.kind = CSB_V1_ASSET_GFX_ARCHIVE_NONE;
    snprintf(profile->runtime.dungeon_package_md5,
             sizeof(profile->runtime.dungeon_package_md5), "%s",
             profile->dungeon_md5);
    snprintf(profile->runtime.dungeon_save_namespace,
             sizeof(profile->runtime.dungeon_save_namespace), "csb-%s",
             profile->dungeon_md5);
    profile->runtime.graphics_asset.path = profile->graphics_path;
    profile->runtime.graphics_asset.kind = profile->graphics_kind;
    /* Copy entrance/start map indices from the boot profile so the runtime
     * honours the source-locked new-game map selection.
     * Source: ReDMCSB ENTRANCE.C F0806 lines 409-441 (C255_MAP_INDEX_ENTRANCE)
     * Source: ReDMCSB LOADSAVE.C F0435 lines 1940-1944 (new-game map 0) */
    profile->runtime.entrance_map_index = profile->entrance_map_index;
    profile->runtime.start_map_index = profile->start_map_index;
    profile->runtime.state = CSB_STATE_TITLE;
    profile->runtime.chaos_magic.magic_initialized = 1;
    profile->runtime.chaos_magic.spell_grid_version = 0U;
    profile->runtime.chaos_magic.chaos_level = 0U;
    /* CSB shows engine version 2.1 on the title/dialog surface.
     * Flip the shared helper when a verified CSB boot profile
     * actually enters the CSB runtime, then reset it on cleanup.
     * Source: ReDMCSB CHANGE8_13; DIALOG.C:2014-2023. */
    csb_v1_engine_version_display_set_csb(1);
    profile->engine_version_displayed = 1;
    if (profile->imported_party_ready) {
        (void)csb_v1_runtime_set_party_state(&profile->runtime,
                                             &profile->imported_party);
    }
    if (profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI ||
        profile->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI) {
        /* A selected APPB language must own all three native text tables.
         * Fail before publishing a mixed-language runtime; the language
         * binding caller restores the previous world on failure. */
        if (!csb_v1_boot_load_object_names_m564(profile) ||
            !csb_v1_boot_load_action_names_c699(profile) ||
            !csb_v1_boot_load_amiga_language_texts(profile)) {
            csb_v1_runtime_cleanup(&profile->runtime);
            profile->state = CSB_V1_BOOT_STATE_ASSETS_READY;
            csb_v1_engine_version_display_set_csb(0);
            profile->engine_version_displayed = 0;
            return -1;
        }
    } else {
        (void)csb_v1_boot_load_object_names_m564(profile);
        (void)csb_v1_boot_load_action_names_c699(profile);
    }
    memset(&profile->atari_magic_spell_table, 0,
           sizeof(profile->atari_magic_spell_table));
    memset(&profile->amiga_magic_rune_cost_table, 0,
           sizeof(profile->amiga_magic_rune_cost_table));
    if (profile->variant_id == CSB_V1_VARIANT_ST20_EN ||
        profile->variant_id == CSB_V1_VARIANT_ST21_EN) {
        CSB_AtariStLoader loader;
        int opened;
        csb_atari_st_graphics_loader_init(&loader);
        opened = profile->media_graphics_bytes && profile->media_graphics_size
            ? csb_atari_st_graphics_loader_open_bytes(
                  &loader, profile->media_graphics_bytes,
                  profile->media_graphics_size)
            : csb_atari_st_graphics_loader_open(&loader, profile->graphics_path);
        if (opened)
            (void)csb_v1_atari_st_magic_spell_table_from_loader_pc34(
                &loader, &profile->atari_magic_spell_table);
        csb_atari_st_graphics_loader_close(&loader);
    } else {
        (void)csb_v1_boot_load_amiga_spell_table(profile);
    }

    /* Load the verified DUNGEON.DAT into the runtime so that the
     * dungeon-layer accessors (csb_v1_dungeon_get_current_level,
     * csb_v1_dungeon_get_square_type, ...) become live immediately
     * after launch — without a second hash search or a follow-up
     * csb_v1_runtime_boot() call from the game-view.
     *
     * The dungeon is heap-allocated and owned by the runtime profile
     * (dungeon_handle).  csb_v1_runtime_cleanup() / csb_v1_boot_cleanup()
     * are responsible for releasing it.
     *
     * A profile reaches RUNTIME_READY only after this source-format dungeon
     * is live.  Archive-backed data must have been materialized by M12 before
     * launch; reporting a successful CSB session with no dungeon, or with a
     * retired 16-bit test fixture, creates a synthetic gameplay route.
     *
     * Source: CSBWin/CSBCode.cpp:6800-6950 LoadDungeon
     * Source: ReDMCSB DUNGEON.C F0237 dungeon load entry
     * Source: ReDMCSB ENTRANCE.C F0806 lines 409-441 entrance micro-dungeon */
    {
        CSB_V1_DungeonData *dungeon =
            (CSB_V1_DungeonData *)calloc(1, sizeof(CSB_V1_DungeonData));
        if (dungeon &&
            (((profile->fmtowns_dungeon_bytes || profile->media_dungeon_bytes) &&
              profile->fmtowns_dungeon_size > 0u &&
              csb_v1_dungeon_load_source_bytes(
                  dungeon, profile->fmtowns_dungeon_bytes,
                  (int)profile->fmtowns_dungeon_size) == 0) ||
             (profile->media_dungeon_bytes && profile->media_dungeon_size > 0u &&
              csb_v1_dungeon_load_source_bytes(
                  dungeon, profile->media_dungeon_bytes,
                  (int)profile->media_dungeon_size) == 0) ||
             (!profile->fmtowns_dungeon_bytes &&
              !profile->media_dungeon_bytes &&
              csb_v1_dungeon_load_from_file(dungeon,
                                            profile->dungeon_path) == 0)) &&
            dungeon->square_bytes == 1 &&
            csb_v1_dungeon_initialize_new_game_sft_pc34(dungeon) == 0 &&
            csb_v1_dungeon_initialize_new_game_things_pc34(dungeon) == 0 &&
            csb_v1_dungeon_initial_party_pose_pc34(
                dungeon, &profile->runtime.current_level,
                &profile->runtime.party_x,
                &profile->runtime.party_y,
                &profile->runtime.party_dir)) {
            profile->runtime.dungeon_handle = dungeon;
            csb_v1_dungeon_set_current(dungeon);
            csb_v1_dungeon_set_current_level(profile->runtime.current_level);
            profile->runtime.difficulty =
                (CSB_V1_Difficulty)dungeon->map_difficulty[
                    profile->runtime.current_level];
            /* LOADSAVE.C F0435 promotes the decoded dungeon-header pose into
             * both runtime views before M11 can draw the first dungeon frame.
             * A fixed (5,5) would make the HUD and viewport disagree about
             * the real CSB start square. */
            profile->runtime.party_state.PartyMapX = profile->runtime.party_x;
            profile->runtime.party_state.PartyMapY = profile->runtime.party_y;
            profile->runtime.party_state.PartyDirection =
                (uint8_t)(profile->runtime.party_dir & 3);
            profile->default_party_x = (uint32_t)profile->runtime.party_x;
            profile->default_party_y = (uint32_t)profile->runtime.party_y;
            profile->default_party_dir = (uint32_t)profile->runtime.party_dir;
            /* ReDMCSB MAIN.C F003:200-231 calls F0195 after loading the current
             * map. Seed CSB's source C04 active-group pool and initial C37
             * events before the first playable frame. */
            if (csb_v1_runtime_f0195_group_add_all_active_groups(
                    &profile->runtime) < 0) {
                csb_v1_runtime_cleanup(&profile->runtime);
                profile->state = CSB_V1_BOOT_STATE_ASSETS_READY;
                csb_v1_engine_version_display_set_csb(0);
                profile->engine_version_displayed = 0;
                return -1;
            }
        } else {
            /* The loader retains its pre-source-lock 16-bit fixture reader
             * for isolated parser tests.  A booted CSB session may own only
             * a ReDMCSB DUNGEON_HEADER/MAP byte map with a decoded party
             * pose.  Source: ReDMCSB DUNGEON.C F0237; LOADSAVE.C F0435. */
            if (dungeon) {
                csb_v1_dungeon_free(dungeon);
                free(dungeon);
            }
            csb_v1_runtime_cleanup(&profile->runtime);
            profile->state = CSB_V1_BOOT_STATE_ASSETS_READY;
            csb_v1_engine_version_display_set_csb(0);
            profile->engine_version_displayed = 0;
            return -1;
        }
    }
    profile->state = CSB_V1_BOOT_STATE_RUNTIME_READY;
    return 0;
}

int csb_v1_boot_bind_fmtowns_switch_language(
    CSB_V1_BootProfile *profile, CSB_V1_VariantId variant)
{
    CSB_V1_BootProfile *candidate;
    const CSB_V1_VariantInfo *info;
    char root[sizeof(profile->asset_root)];
    char parent[sizeof(profile->asset_root)];
    const char *leaf;
    if (!profile ||
        (variant != CSB_V1_VARIANT_FMTOWNS_EN &&
         variant != CSB_V1_VARIANT_FMTOWNS_JA) ||
        (profile->variant_id != CSB_V1_VARIANT_FMTOWNS_EN &&
         profile->variant_id != CSB_V1_VARIANT_FMTOWNS_JA) ||
        profile->state != CSB_V1_BOOT_STATE_RUNTIME_READY ||
        !profile->asset_root[0]) return 0;
    if (profile->variant_id == variant) return 1;

    /* M12 can select a loose GRAPHICS.DAT rather than the disc root.
     * Resolve its original sibling tree before asking for the other language.
     * Archive selections retain their original archive path. */
    csb_v1_boot_copy(root, sizeof(root), profile->asset_root);
    if (FSP_FileExists(root) && !FSP_DirExists(root) &&
        !strstr(profile->graphics_path, "::") &&
        csb_v1_boot_has_suffix_pc34(profile->graphics_path, "GRAPHICS.DAT")) {
        const char *separator;
        if (!FSP_ParentDir(parent, sizeof(parent), profile->graphics_path))
            return 0;
        separator = strrchr(parent, '/');
#ifdef _WIN32
        {
            const char *backslash = strrchr(parent, '\\');
            if (backslash && (!separator || backslash > separator))
                separator = backslash;
        }
#endif
        leaf = separator ? separator + 1 : parent;
        if (strcmp(leaf, "CDATA") == 0 || strcmp(leaf, "CJDATA") == 0) {
            if (!FSP_ParentDir(root, sizeof(root), parent)) return 0;
        } else {
            csb_v1_boot_copy(root, sizeof(root), parent);
        }
    }
    candidate = (CSB_V1_BootProfile *)calloc(1u, sizeof(*candidate));
    if (!candidate) return 0;
    csb_v1_boot_profile_init(candidate);
    csb_v1_boot_copy(candidate->asset_root, sizeof(candidate->asset_root), root);
    csb_v1_boot_copy(candidate->save_root, sizeof(candidate->save_root),
                     profile->save_root);
    if (!csb_v1_boot_reselect_fmtowns_variant_pc34(candidate, root, variant)) {
        csb_v1_boot_cleanup(candidate);
        free(candidate);
        return 0;
    }
    info = csb_v1_runtime_get_variant_info(variant);
    csb_v1_boot_copy(candidate->variant_label, sizeof(candidate->variant_label),
                     info->name);
    csb_v1_boot_copy(candidate->media_ref, sizeof(candidate->media_ref),
                     info->media_ref);
    csb_v1_boot_copy(candidate->version_id, sizeof(candidate->version_id),
                     candidate->graphics_md5);
    candidate->state = CSB_V1_BOOT_STATE_ASSETS_READY;

    /* ReDMCSB SWITCH.C returns to AUTOEXEC before CHTWE/J or UTILE/J
     * initializes its own world. No live game may be switched here.
     * The runtime owns a global dungeon singleton, so release the old
     * runtime before initializing the new one and restore it on failure. */
    csb_v1_runtime_cleanup(&profile->runtime);
    if (csb_v1_boot_enter_game(candidate) != 0) {
        csb_v1_boot_cleanup(candidate);
        free(candidate);
        (void)csb_v1_boot_enter_game(profile);
        return 0;
    }
    csb_v1_boot_free_fmtowns_media(profile);
    csb_v1_boot_reset_csbgraphics(profile);
    *profile = *candidate;
    free(candidate);
    return 1;
}

static const char *csb_v1_boot_amiga_language_dungeon_md5(uint8_t index)
{
    static const char *const hashes[3] = {
        "6695d2acebce49f95db1d8f3a5c733de",
        "5ece6270669693f7f48bd2e1e350cdb6",
        "7926a41466c7113c082a8d766b2e5a16"
    };
    return index < 3u ? hashes[index] : NULL;
}

/* ReDMCSB MAINLIB.C:22 and FILENAME.C:84-104 select Dungeon[ F/G ].DAT
 * from the APPB parameter before LOADSAVE.C F0435. The host boot has already
 * initialized the English world to establish the startup owner. Re-enter
 * through the normal boot initializer while still at APPB, before gameplay
 * can mutate that world. Read and authenticate the exact retained bytes first.
 * The A33M original ADF contains these three dungeon members. */
int csb_v1_boot_bind_amiga_startup_language(CSB_V1_BootProfile *profile,
                                            uint8_t language_index)
{
    static const char *const names[3] = {
        "DUNGEON.DAT", "DUNGEONF.DAT", "DUNGEONG.DAT"
    };
    const char *hash = csb_v1_boot_amiga_language_dungeon_md5(language_index);
    char path[sizeof(profile->dungeon_path)];
    char old_path[sizeof(profile->dungeon_path)];
    char old_md5[sizeof(profile->dungeon_md5)];
    uint8_t *bytes = NULL, *old_bytes;
    size_t size = 0u, old_size;
    uint8_t old_language;

    if (!profile || language_index > 2u ||
        (profile->variant_id != CSB_V1_VARIANT_AMIGA31_MULTI &&
         profile->variant_id != CSB_V1_VARIANT_AMIGA35_MULTI) ||
        profile->state != CSB_V1_BOOT_STATE_RUNTIME_READY ||
        !profile->runtime.dungeon_handle ||
        !csb_v1_amiga_selected_companion(profile->graphics_path,
                                         names[language_index], path,
                                         sizeof(path)) ||
        !asset_read_path_alloc(path, &bytes, &size) || !bytes ||
        size == 0u || size > 16u * 1024u * 1024u ||
        !asset_memory_matches_md5(bytes, size, hash)) {
        free(bytes);
        return 0;
    }
    memcpy(old_path, profile->dungeon_path, sizeof(old_path));
    memcpy(old_md5, profile->dungeon_md5, sizeof(old_md5));
    old_bytes = profile->media_dungeon_bytes;
    old_size = profile->media_dungeon_size;
    csb_v1_boot_copy(profile->dungeon_path, sizeof(profile->dungeon_path), path);
    csb_v1_boot_copy(profile->dungeon_md5, sizeof(profile->dungeon_md5),
                     hash);
    profile->media_dungeon_bytes = bytes;
    profile->media_dungeon_size = size;
    /* F0608 resolves graphics during boot, so publish the selection before
     * reinitializing and restore it together with the old world on failure. */
    old_language = profile->amiga_language_index;
    profile->amiga_language_index = language_index;
    if (csb_v1_boot_enter_game(profile) != 0) {
        /* No selected world was published. Restore the original startup
         * owner so the selector remains usable after a failed rebind. */
        csb_v1_runtime_cleanup(&profile->runtime);
        memcpy(profile->dungeon_path, old_path, sizeof(old_path));
        memcpy(profile->dungeon_md5, old_md5, sizeof(old_md5));
        profile->media_dungeon_bytes = old_bytes;
        profile->media_dungeon_size = old_size;
        profile->amiga_language_index = old_language;
        free(bytes);
        (void)csb_v1_boot_enter_game(profile);
        return 0;
    }
    free(old_bytes);
    return 1;
}

void csb_v1_boot_cleanup(CSB_V1_BootProfile *profile)
{
    if (!profile) return;
    /* The boot profile owns the runtime handoff dungeon.  Release it through
     * the same runtime cleanup path used by csb_v1_runtime_boot() so the
     * singleton dungeon/map accessors do not retain a stale CSB context after
     * leaving the profile.
     * Source: ReDMCSB DUNGEON.C F0173/F0174 lines 2724-2755 */
    csb_v1_runtime_cleanup(&profile->runtime);
    csb_v1_boot_reset_csbgraphics(profile);
    csb_v1_boot_free_native_media(profile);
    free(profile->fmtowns_graphics_bytes);
    free(profile->fmtowns_dungeon_bytes);
    free(profile->fmtowns_executable_bytes);
    free(profile->fmtowns_mini_bytes);
    free(profile->fmtowns_title_bytes);
    free(profile->fmtowns_story_bytes);
    free(profile->fmtowns_ending_bytes);
    free(profile->fmtowns_switch_bytes);
    free(profile->fmtowns_utility_bytes);
    {
        uint16_t cleanup_index;
        for (cleanup_index = 0u;
             cleanup_index < profile->fmtowns_portrait_count;
             ++cleanup_index)
            free(profile->fmtowns_portrait_bytes[cleanup_index]);
    }
    profile->fmtowns_portrait_count = 0u;
    profile->fmtowns_graphics_bytes = NULL;
    profile->fmtowns_graphics_size = 0u;
    profile->fmtowns_dungeon_bytes = NULL;
    profile->fmtowns_dungeon_size = 0u;
    profile->fmtowns_executable_bytes = NULL;
    profile->fmtowns_executable_size = 0u;
    profile->fmtowns_mini_bytes = NULL;
    profile->fmtowns_mini_size = 0u;
    profile->fmtowns_title_bytes = NULL;
    profile->fmtowns_title_size = 0u;
    profile->fmtowns_story_bytes = NULL;
    profile->fmtowns_story_size = 0u;
    profile->fmtowns_ending_bytes = NULL;
    profile->fmtowns_ending_size = 0u;
    profile->fmtowns_switch_bytes = NULL;
    profile->fmtowns_switch_size = 0u;
    profile->fmtowns_utility_bytes = NULL;
    profile->fmtowns_utility_size = 0u;
    profile->state = CSB_V1_BOOT_STATE_PROFILE_READY;
    memset(&profile->runtime, 0, sizeof(profile->runtime));
    csb_v1_engine_version_display_set_csb(0);
    profile->engine_version_displayed = 0;
}

size_t csb_v1_boot_diagnostic_report(const CSB_V1_BootProfile *profile,
                                     char *buf,
                                     size_t buf_size)
{
    int n;
    const char *engine_version_str;
    if (!profile || !buf || buf_size == 0U) return 0U;
    engine_version_str = csb_v1_engine_version_display_get();
    n = snprintf(buf, buf_size,
                 "=== CSB V1 Boot Profile ===\n"
                 "state=%d verified=%s variant=%s media=%s\n"
                 "asset_root=%s\n"
                 "graphics=%s md5=%s\n"
                 "dungeon=%s md5=%s\n"
                 "save_root=%s tick_ms=%u entrance_map=%u start_map=%u\n"
                 "engine_version=%s flipped=%s\n"
                 "csbgraphics_scan attempted=%s result=%s plan=%s ready=%s planned=%u\n"
                 "cmp_import attempted=%s succeeded=%s slot=%d champions=%d\n"
                 "imported_party_ready=%s\n",
                 (int)profile->state,
                 profile->assets_verified ? "YES" : "NO",
                 profile->variant_label,
                 profile->media_ref,
                 profile->asset_root[0] ? profile->asset_root : "(unset)",
                 profile->graphics_path[0] ? profile->graphics_path : "(missing)",
                 profile->graphics_md5[0] ? profile->graphics_md5 : "(missing)",
                 profile->dungeon_path[0] ? profile->dungeon_path : "(missing)",
                 profile->dungeon_md5[0] ? profile->dungeon_md5 : "(missing)",
                 profile->save_root[0] ? profile->save_root : "(unset)",
                 (unsigned)profile->tick_ms,
                 (unsigned)profile->entrance_map_index,
                 (unsigned)profile->start_map_index,
                 engine_version_str ? engine_version_str : "(unset)",
                 profile->engine_version_displayed ? "YES" : "NO",
                 profile->csbgraphics_scan_attempted ? "YES" : "NO",
                 csb_v1_csbgraphics_dat_real_result_name(
                     profile->csbgraphics_scan_result),
                 csb_v1_csbgraphics_runtime_plan_result_name(
                     profile->csbgraphics_plan_result),
                 profile->csbgraphics_runtime_plan.ready ? "YES" : "NO",
                 (unsigned)profile->csbgraphics_runtime_plan.planned_count,
                 profile->cmp_import_attempted ? "YES" : "NO",
                 profile->cmp_import_succeeded ? "YES" : "NO",
                 profile->cmp_imported_slot,
                 profile->cmp_imported_champion_count,
                 profile->imported_party_ready ? "YES" : "NO");
    if (n < 0) return 0U;
    return (size_t)n < buf_size ? (size_t)n : buf_size - 1U;
}

void csb_v1_boot_print_summary(const CSB_V1_BootProfile *profile)
{
    if (!profile) {
        printf("CSB: no boot profile\n");
        return;
    }
    printf("CSB: %s assets=%s dungeon=%s graphics=%s\n",
           profile->variant_label,
           profile->assets_verified ? "READY" : "missing",
           profile->dungeon_verified ? "ok" : "missing",
           profile->graphics_verified ? "ok" : "missing");
}

/* ── CSB V1 boot profile -> M11 entry guard ─────────────────────
 *
 * The canonical CSB V1 media hash registry below mirrors the supported
 * graphics md5s and the one dungeon md5 the launcher scans for.
 * The gate hashes here MUST stay in sync with g_csb_boot_graphics_hashes
 * and g_csb_boot_dungeon_hashes above; the registry is the source of
 * truth that the M11 dispatch consults before activating a CSB launch.
 *
 * Source: ReDMCSB ENTRANCE.C F0806 lines 409-441 (CSB media class
 *   detection by hash, not by filename/path).
 * Source: ReDMCSB LOADSAVE.C F0435 lines 1936-1944 (new-game dungeon
 *   load is gated on a hash-known dungeon header). */
static const char *const g_csb_m11_entry_graphics_hashes[] = {
    "61fbfd56887c94adc26888a9491c6611", /* Amiga 3.1 Multilanguage    MEDIA37 */
    "21197b1d4994fd835c403d5a33dcac2b", /* Amiga 3.1 English          MEDIA37 */
    "ebf6a57af3f27782e358c0490bfd2f2e", /* Atari ST 2.0/2.1 English   MEDIA332 */
    "e0ce7ac5160ca5540e90cf09ab9fad49", /* Atari ST 2.x hard-disk     MEDIA332 */
    "291e1bc6803e3dc4b974c60117ca5d68", /* Amiga 3.5 English          MEDIA529 */
    "cefaddfdf5651df2c91f61b5611a8362", /* Amiga 3.5 Multilanguage    MEDIA529 */
    "405b757038eea3c263e60f240854d6de", /* FM Towns English            MEDIA669 */
    "761d6fc588b31aeaaa9caf3725e111b9", /* FM Towns Japanese           MEDIA687 */
    NULL
};

static const char *const g_csb_m11_entry_dungeon_hashes[] = {
    "6695d2acebce49f95db1d8f3a5c733de", /* shared CSB V1 DUNGEON.DAT  MEDIA278/332/529 */
    "83c56cf1b779e7460a55c9299ebeb04b", /* FM Towns English CDATA     MEDIA669 */
    "7ca51c17ef8bd542ca5f0273672ec1a5", /* FM Towns Japanese CJDATA   MEDIA687 */
    NULL
};

static int csb_v1_md5_is_canonical_graphics(const char *md5)
{
    size_t i;
    if (!md5 || md5[0] == '\0') return 0;
    for (i = 0U; g_csb_m11_entry_graphics_hashes[i] != NULL; ++i) {
        if (strcmp(md5, g_csb_m11_entry_graphics_hashes[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

static int csb_v1_md5_is_canonical_dungeon(const char *md5)
{
    size_t i;
    if (!md5 || md5[0] == '\0') return 0;
    for (i = 0U; g_csb_m11_entry_dungeon_hashes[i] != NULL; ++i) {
        if (strcmp(md5, g_csb_m11_entry_dungeon_hashes[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

static void csb_v1_boot_gate_set_reason(char *reason,
                                        size_t reason_size,
                                        const char *fmt,
                                        ...)
{
    if (!reason || reason_size == 0U) return;
    {
        va_list args;
        va_start(args, fmt);
        vsnprintf(reason, reason_size, fmt, args);
        va_end(args);
        reason[reason_size - 1U] = '\0';
    }
}

int csb_v1_boot_floor_ornament_ordinal_pc34(
    const CSB_V1_BootProfile *profile,
    int relative_forward,
    int relative_side)
{
    const CSB_V1_RuntimeProfile *runtime;
    const CSB_V1_DungeonData *dungeon;
    int map_x;
    int map_y;
    int raw_square;
    int element;
    int ordinal = 0;
    uint16_t thing;
    int guard = 0;

    if (!profile) return 0;
    runtime = &profile->runtime;
    dungeon = runtime->dungeon_handle;
    if (!dungeon || dungeon->square_bytes != 1 ||
        runtime->current_level < 0 ||
        runtime->current_level >= dungeon->level_count ||
        csb_v1_dungeon_f0150_get_relative_location_pc34(
            runtime->party_dir, relative_forward, relative_side,
            runtime->party_x, runtime->party_y, &map_x, &map_y) != 0) {
        return 0;
    }

    raw_square = csb_v1_dungeon_f0151_get_square_pc34(
        dungeon, runtime->current_level, map_x, map_y);
    if (raw_square < 0 || raw_square > 0xff) return 0;
    element = (raw_square >> 5) & 0x07;

    /* F0172 open fake walls fall through the corridor case, including
     * F0170 and the floor sensor scan. Closed fake walls bypass both.
     * Pits and teleporters reach the sensor scan;
     * stairs take T0172046 and explicitly bypass floor ornaments. */
    if (element == 6 && (raw_square & 0x04) != 0) element = 1;
    if (element != DUNGEON_ELEMENT_CORRIDOR &&
        element != DUNGEON_ELEMENT_PIT &&
        element != DUNGEON_ELEMENT_TELEPORTER) return 0;
    if (element == 1 && (raw_square & 0x08) != 0 &&
        dungeon->map_random_floor_ornament_count[runtime->current_level] > 0) {
        const int count =
            dungeon->map_random_floor_ornament_count[runtime->current_level];
        if (profile->variant_id == CSB_V1_VARIANT_AMIGA31_EN ||
            profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI ||
            profile->variant_id == CSB_V1_VARIANT_AMIGA35_EN ||
            profile->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI ||
            profile->variant_id == CSB_V1_VARIANT_ST20_EN ||
            profile->variant_id == CSB_V1_VARIANT_ST21_EN) {
            /* F0169 uses 16-bit unsigned int with Aztec C and Megamax C.
             * The F31 compatibility helper retains 32-bit intermediates. */
            unsigned index = csb_v1_f0169_native_index(
                (uint16_t)(2000 + map_x * 32 + map_y),
                (uint16_t)(3000 + (runtime->current_level << 6) +
                    dungeon->level_widths[runtime->current_level] +
                    dungeon->level_heights[runtime->current_level]),
                dungeon->ornament_random_seed, 1);
            ordinal = index < (unsigned)count ? (int)index + 1 : 0;
        } else {
            ordinal = csb_v1_viewport_f0170_random_floor_ornament_ordinal_pc34(
                1, runtime->current_level, map_x, map_y,
                dungeon->level_widths[runtime->current_level],
                dungeon->level_heights[runtime->current_level],
                dungeon->ornament_random_seed, count);
        }
    }

    /* F0172 walks only the compact SFT prefix through SENSOR, replacing the
     * random result unconditionally. Ordinal zero is an explicit suppressor. */
    {
        const int first_thing = csb_v1_dungeon_get_first_thing(
            dungeon, runtime->current_level, map_x, map_y);
        thing = first_thing < 0 ? THING_ENDOFLIST : (uint16_t)first_thing;
    }
    while (thing != THING_ENDOFLIST && thing != THING_NONE && guard++ < 64) {
        int thing_type = -1;
        int record_size = 0;
        const uint8_t *record = csb_v1_dungeon_get_thing_record(
            dungeon, thing, &thing_type, NULL, &record_size);
        if (!record) break;
        if (thing_type > THING_TYPE_SENSOR) break;
        if (thing_type == THING_TYPE_SENSOR) {
            if (record_size >= 6) {
                const uint16_t flags_word =
                    (uint16_t)record[4] | ((uint16_t)record[5] << 8);
                ordinal = (int)((flags_word >> 12) & 0x0fu);
            }
        }
        thing = csb_v1_dungeon_f0159_get_next_thing_pc34(dungeon, thing);
    }
    return ordinal;
}

int csb_v1_boot_floor_footprints_visible_pc34(
    const CSB_V1_BootProfile *profile,
    int relative_forward,
    int relative_side)
{
    const CSB_V1_RuntimeProfile *runtime;
    const CSB_V1_DungeonData *dungeon;
    const DM1_V1_NeedsScentListPc34Compat *scents;
    int map_x;
    int map_y;
    int raw_square;
    int element;
    int footprints_allowed = 0;
    int scent_ordinal;

    if (!profile) return 0;
    runtime = &profile->runtime;
    dungeon = runtime->dungeon_handle;
    if (!dungeon || dungeon->square_bytes != 1 ||
        runtime->current_level < 0 ||
        runtime->current_level >= dungeon->level_count ||
        csb_v1_dungeon_f0150_get_relative_location_pc34(
            runtime->party_dir, relative_forward, relative_side,
            runtime->party_x, runtime->party_y, &map_x, &map_y) != 0) {
        return 0;
    }

    raw_square = csb_v1_dungeon_f0151_get_square_pc34(
        dungeon, runtime->current_level, map_x, map_y);
    if (raw_square < 0 || raw_square > 0xff) return 0;
    element = (raw_square >> 5) & 0x07;
    switch (element) {
        case DUNGEON_ELEMENT_CORRIDOR:
        case DUNGEON_ELEMENT_TELEPORTER:
        case DUNGEON_ELEMENT_DOOR:
            footprints_allowed = 1;
            break;
        case DUNGEON_ELEMENT_PIT:
            /* F0172 allows footprints on closed pits (which render as
             * corridors) and on open imaginary pits only. */
            footprints_allowed = (raw_square & 0x08) == 0 ||
                                 (raw_square & 0x01) != 0;
            break;
        case DUNGEON_ELEMENT_FAKEWALL:
            /* ReDMCSB DUNGEON.C F0172:2654-2669 falls through the
             * corridor case for an open fake wall. T0172029 overwrites
             * the earlier bit-3 value with C1_TRUE before the scent test. */
            footprints_allowed = (raw_square & 0x04) != 0;
            break;
        default:
            footprints_allowed = 0;
            break;
    }
    if (!footprints_allowed) return 0;

    scents = &runtime->pc34_party_scents;
    if (scents->count > DM1_V1_NEEDS_SCENT_CAPACITY ||
        scents->firstScentIndex > scents->count ||
        scents->lastScentIndex > scents->count) return 0;
    scent_ordinal = DM1_V1_Needs_GetScentOrdinalPc34Compat(
        scents, (uint16_t)runtime->current_level,
        (uint16_t)map_x, (uint16_t)map_y);
    if (scent_ordinal <= 0) return 0;
    --scent_ordinal; /* F0315 returns one-based; G0407's window is zero-based. */
    return scent_ordinal >= (int)scents->firstScentIndex &&
           scent_ordinal < (int)scents->lastScentIndex;
}

int csb_v1_boot_graphics_dungeon_m11_entry_gate(const char *graphics_md5,
                                                const char *dungeon_md5,
                                                char *reason,
                                                size_t reason_size)
{
    if (!graphics_md5 || graphics_md5[0] == '\0') {
        csb_v1_boot_gate_set_reason(reason, reason_size,
            "CSB M11 entry guard: GRAPHICS md5 is empty "
            "(scanner did not record a matched graphics hash)");
        return 0;
    }
    if (!dungeon_md5 || dungeon_md5[0] == '\0') {
        csb_v1_boot_gate_set_reason(reason, reason_size,
            "CSB M11 entry guard: DUNGEON md5 is empty "
            "(scanner did not record a matched dungeon hash)");
        return 0;
    }
    if (!csb_v1_md5_is_canonical_graphics(graphics_md5)) {
        csb_v1_boot_gate_set_reason(reason, reason_size,
            "CSB M11 entry guard: GRAPHICS md5 %s is not in the canonical "
            "CSB V1 media registry (Atari ST 2.x / Amiga 3.x / FM Towns)",
            graphics_md5);
        return 0;
    }
    if (!csb_v1_md5_is_canonical_dungeon(dungeon_md5)) {
        csb_v1_boot_gate_set_reason(reason, reason_size,
            "CSB M11 entry guard: DUNGEON md5 %s is not in the canonical "
            "CSB V1 media registry",
            dungeon_md5);
        return 0;
    }
    csb_v1_boot_gate_set_reason(reason, reason_size,
        "CSB M11 entry guard: GRAPHICS=%s DUNGEON=%s accepted",
        graphics_md5, dungeon_md5);
    return 1;
}

int csb_v1_boot_profile_m11_entry_gate(const CSB_V1_BootProfile *profile,
                                       char *reason,
                                       size_t reason_size)
{
    char current_graphics_md5[33];
    char current_dungeon_md5[33];

    if (!profile) {
        csb_v1_boot_gate_set_reason(reason, reason_size,
            "CSB M11 entry guard: NULL boot profile "
            "(launcher did not initialize a CSB profile before dispatch)");
        return 0;
    }
    if (strcmp(profile->game_id, CSB_V1_BOOT_GAME_ID) != 0) {
        csb_v1_boot_gate_set_reason(reason, reason_size,
            "CSB M11 entry guard: profile game_id=%s != %s "
            "(foreign game reached the CSB entry path)",
            profile->game_id[0] ? profile->game_id : "(empty)",
            CSB_V1_BOOT_GAME_ID);
        return 0;
    }
    if (profile->state < CSB_V1_BOOT_STATE_ASSETS_READY) {
        csb_v1_boot_gate_set_reason(reason, reason_size,
            "CSB M11 entry guard: boot state=%d below ASSETS_READY "
            "(scanner did not record both required assets)",
            (int)profile->state);
        return 0;
    }
    if (!profile->assets_verified ||
        !profile->graphics_verified ||
        !profile->dungeon_verified) {
        csb_v1_boot_gate_set_reason(reason, reason_size,
            "CSB M11 entry guard: assets_verified=%d graphics_verified=%d "
            "dungeon_verified=%d (one or more required files missing)",
            profile->assets_verified,
            profile->graphics_verified,
            profile->dungeon_verified);
        return 0;
    }
    if (profile->graphics_path[0] == '\0' ||
        profile->dungeon_path[0] == '\0') {
        csb_v1_boot_gate_set_reason(reason, reason_size,
            "CSB M11 entry guard: empty asset path "
            "(graphics_path=%s dungeon_path=%s)",
            profile->graphics_path[0] ? profile->graphics_path : "(empty)",
            profile->dungeon_path[0] ? profile->dungeon_path : "(empty)");
        return 0;
    }
    /* The scanner's receipt is only valid for the bytes it inspected.
     * ReDMCSB ENTRANCE.C F0806 selects original media before rendering; do
     * the same at the M11 handoff so an in-place replacement cannot inherit
     * an earlier hash verdict and feed substitute pixels to the viewport. */
    current_graphics_md5[0] = '\0';
    current_dungeon_md5[0] = '\0';
    if (!profile->media_graphics_bytes &&
        (!asset_file_md5_hex(profile->graphics_path, current_graphics_md5) ||
         strcmp(current_graphics_md5, profile->graphics_md5) != 0)) {
        csb_v1_boot_gate_set_reason(reason, reason_size,
            "CSB M11 entry guard: GRAPHICS bytes changed after scan");
        return 0;
    }
    if (!profile->media_dungeon_bytes &&
        (!asset_file_md5_hex(profile->dungeon_path, current_dungeon_md5) ||
         strcmp(current_dungeon_md5, profile->dungeon_md5) != 0)) {
        csb_v1_boot_gate_set_reason(reason, reason_size,
            "CSB M11 entry guard: DUNGEON bytes changed after scan");
        return 0;
    }
    /* The multilingual Amiga variants retain the selected native dungeon
     * only after APPB. Keep these hashes out of the general discovery
     * registry so a standalone French/German dungeon cannot select an
     * unrelated edition. Check the exact retained bytes as well. */
    if ((profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI ||
         profile->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI) &&
        profile->amiga_language_index > 0u &&
        profile->amiga_language_index <= 2u &&
        csb_v1_md5_is_canonical_graphics(profile->graphics_md5) &&
        strcmp(profile->dungeon_md5, csb_v1_boot_amiga_language_dungeon_md5(
            profile->amiga_language_index)) == 0 &&
        asset_memory_matches_md5(profile->media_dungeon_bytes,
            profile->media_dungeon_size, profile->dungeon_md5)) {
        csb_v1_boot_gate_set_reason(reason, reason_size,
            "CSB M11 entry guard: authenticated Amiga language dungeon accepted");
        return 1;
    }
    return csb_v1_boot_graphics_dungeon_m11_entry_gate(
        profile->graphics_md5, profile->dungeon_md5, reason, reason_size);
}

const char *csb_v1_boot_source_evidence(void)
{
    return
        "ReDMCSB ENTRANCE.C F0806 lines 409-441: CSB entrance setup and C28_ENTRANCE_CSB palette\n"
        "ReDMCSB ENTRANCE.C F0806 lines 857-883: entrance waits then switches G0298_B_NewGame\n"
        "ReDMCSB LOADSAVE.C F0435 lines 1940-1944: new-game party location and map 0\n"
        "ReDMCSB BASE.C lines 36-39: G0298_B_NewGame boot/load mode storage\n";
}

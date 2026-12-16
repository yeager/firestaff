/* Authentic Atari media through the production F0115 per-square schedule. */
#include "csb_v1_atari_f0113_fluxcage_blit.h"
#include "csb_v1_atari_f0113_fluxcage_plan.h"
#include "csb_v1_boot.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v1_runtime_pc34_compat.h"
#include "m11_game_view.h"
#include "asset_loader_m11.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int M11_GameView_TestProbeCsbAtariF0115Pass(
    M11_GameViewState *, const CSB_V1_DungeonData *,
    const CSB_V1_RuntimeProfile *, uint8_t *, int, int, int, uint16_t,
    uint8_t, int, int, int, int);

static void put_le16(uint8_t *p, size_t offset, uint16_t value)
{
    p[offset] = (uint8_t)value;
    p[offset + 1u] = (uint8_t)(value >> 8);
}

static void init_fixture(CSB_V1_DungeonData *dungeon, uint8_t raw[150],
                         int linked)
{
    static const int sizes[16] = {
        4,6,4,8,16,4,4,4,4,8,4,256,0,0,8,4
    };
    const uint16_t thing = (uint16_t)(15u << 10);
    int offset = 78;
    int type;
    memset(dungeon, 0, sizeof(*dungeon));
    memset(raw, 0, 150u);
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 8;
    dungeon->level_heights[0] = 8;
    dungeon->level_offsets[0] = 86;
    dungeon->square_bytes = 1;
    dungeon->square_first_thing_base = 76;
    dungeon->square_first_thing_count = 1;
    dungeon->thing_type_counts[15] = 1;
    for (type = 0; type < 16; ++type) {
        dungeon->thing_data_bases[type] = offset;
        offset += dungeon->thing_type_counts[type] * sizes[type];
    }
    dungeon->raw_map_data_base = offset;
    dungeon->raw_size = 150;
    dungeon->raw_data = raw;
    put_le16(raw, 66u, 0u);
    put_le16(raw, 76u, linked ? thing : 0xfffeu);
    raw[86u + 3u * 8u] = linked ? 0x31u : 0x21u;
    /* C01_ELEMENT_CORRIDOR; bit 0x10 means a thing list is present. */
    put_le16(raw, (size_t)dungeon->thing_data_bases[15], THING_ENDOFLIST);
    raw[dungeon->thing_data_bases[15] + 2u] = 50u; /* C050 */
    raw[dungeon->thing_data_bases[15] + 3u] = 32u;
}

static int media_root_from_graphics(const char *graphics, char *out,
                                    size_t capacity)
{
    const char *suffix = strstr(graphics, "::GRAPHICS.DAT");
    size_t length;
    if (!suffix) return 0;
    length = (size_t)(suffix - graphics);
    while (length && graphics[length - 1u] != '/') --length;
    if (length <= 1u || length >= capacity) return 0;
    --length;
    memcpy(out, graphics, length);
    out[length] = '\0';
    return 1;
}

int main(void)
{
    const char *graphics_path = getenv("FIRESTAFF_CSB_ATARI_GRAPHICS");
    char media_root[1024];
    CSB_V1_BootProfile *boot = NULL;
    M11_GameViewState view;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[150];
    uint8_t actual[320u * 200u], expected[320u * 200u];
    CSB_V1_RuntimeProfile expected_runtime;
    CSB_V1_AtariF0113FluxcageInput input;
    CSB_V1_AtariF0113FluxcagePlan plan;
    CSB_V1_RuntimeProfile *runtime;
    const M11_AssetSlot *field;
    int last_unit, first_unit, written;
    int probe_result;
    int ok = 0;

    if (!graphics_path || !media_root_from_graphics(
            graphics_path, media_root, sizeof(media_root))) return 77;
    boot = (CSB_V1_BootProfile *)calloc(1u, sizeof(*boot));
    if (!boot) return 1;
    csb_v1_boot_profile_init(boot);
    if (csb_v1_boot_scan_assets(boot, media_root) != 0 ||
        csb_v1_boot_enter_game(boot) != 0 || !boot->graphics_verified ||
        !boot->graphics_path[0] ||
        (boot->variant_id != CSB_V1_VARIANT_ST20_EN &&
         boot->variant_id != CSB_V1_VARIANT_ST21_EN)) {
        fprintf(stderr, "FAIL: original Atari campaign media did not boot\n");
        goto cleanup_boot;
    }
    M11_GameView_Init(&view);
    if (!M11_AssetLoader_InitCsbAtariStFromFile(
            &view.assetLoader, boot->graphics_path)) {
        fprintf(stderr, "FAIL: authentic Atari GRAPHICS.DAT did not load\n");
        goto cleanup_view;
    }
    view.active = 1;
    view.assetsAvailable = 1;
    view.sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view.csbBootProfile = boot;
    view.csbStartupExpectedPackageIdentity = 1u;
    view.csbAtariStRuntimeHandoffComplete = 1u;
    runtime = &boot->runtime;
    runtime->current_level = 0;
    runtime->party_x = 3;
    runtime->party_y = 2;
    runtime->party_dir = 0;
    runtime->csbwin_random_seed = UINT32_C(0x13572468);
    runtime->csbwin_random_seed_valid = 1;
    memset(&runtime->explosions, 0, sizeof(runtime->explosions));
    runtime->explosions.count = 1;
    runtime->explosions.entries[0].slotIndex = 0;
    runtime->explosions.entries[0].explosionType = 50;
    runtime->explosions.entries[0].mapIndex = 0;
    runtime->explosions.entries[0].mapX = 3;
    runtime->explosions.entries[0].mapY = 0;
    runtime->explosions.entries[0].attack = 32;
    init_fixture(&dungeon, raw, 1);
    memset(&input, 0, sizeof(input));
    input.explosion_type = 50;
    input.view_square = 3; /* M603/D2C */
    input.door_front_view_pass = 2;
    if (csb_v1_atari_f0113_plan_fluxcage(&input, &plan) !=
            CSB_V1_ATARI_F0113_FLUXCAGE_DRAW_FIELD ||
        plan.graphic_index != 74 || plan.mask_graphic_index != -1) {
        fprintf(stderr, "FAIL: original MEDIA020 D2C F0113 plan rejected C050\n");
        goto cleanup_view;
    }
    field = M11_AssetLoader_Load(&view.assetLoader, 74u);
    if (!field || !field->loaded || !field->pixels) {
        fprintf(stderr, "FAIL: original C074 field graphic missing\n");
        goto cleanup_view;
    }
    expected_runtime = *runtime;
    /* Atari CMAIN u5026: F0027 (&31) precedes F0028 (&1). */
    first_unit = csb_v1_runtime_main_random_mask(&expected_runtime, 31);
    last_unit = plan.base_last_unit +
        csb_v1_runtime_main_random_bit(&expected_runtime);
    memset(actual, 0xee, sizeof(actual));
    memset(expected, 0xee, sizeof(expected));
    written = csb_v1_atari_f0113_blit_fluxcage(
        &plan, field->pixels, field->width, field->height, NULL, 0, 0,
        last_unit, first_unit, expected, 320, 200, 48, 33);
    probe_result = M11_GameView_TestProbeCsbAtariF0115Pass(
            &view, &dungeon, runtime, actual, 2, 0, 3, 0x3421u,
            121u, 3, 0, 1, 0x31);
    if (written <= 0 || probe_result < 0 ||
        memcmp(actual, expected, sizeof(actual)) != 0 ||
        runtime->csbwin_random_seed != expected_runtime.csbwin_random_seed) {
        fprintf(stderr, "FAIL: linked C050 F0115/F0113 written=%d result=%d rng=%08x expected=%08x pixels-match=%d\n",
                written, probe_result, runtime->csbwin_random_seed,
                expected_runtime.csbwin_random_seed,
                memcmp(actual, expected, sizeof(actual)) == 0);
        goto cleanup_view;
    }

    runtime->csbwin_random_seed = UINT32_C(0x13572468);
    init_fixture(&dungeon, raw, 0);
    memset(actual, 0xee, sizeof(actual));
    view.debugMovementTraceEnabled = 1;
    probe_result = M11_GameView_TestProbeCsbAtariF0115Pass(
            &view, &dungeon, runtime, actual, 2, 0, 3, 0x3421u,
            118u, 3, 0, 1, 0x21);
    view.debugMovementTraceEnabled = 0;
    if (probe_result < 0 ||
        runtime->csbwin_random_seed != UINT32_C(0x13572468)) {
        fprintf(stderr, "FAIL: detached C15 consumed F0113 RNG result=%d seed=%08x\n",
                probe_result, runtime->csbwin_random_seed);
        goto cleanup_view;
    }
    for (size_t i = 0; i < sizeof(actual); ++i) if (actual[i] != 0xeeu) {
        fprintf(stderr, "FAIL: detached C15 changed framebuffer\n");
        goto cleanup_view;
    }

    runtime->csbwin_random_seed = UINT32_C(0x13572468);
    init_fixture(&dungeon, raw, 1);
    memset(actual, 0xee, sizeof(actual));
    if (M11_GameView_TestProbeCsbAtariF0115Pass(
            &view, &dungeon, runtime, actual, 2, 0, 0, 0x3421u,
            115u, 3, 0, 1, 0x31) < 0 ||
        runtime->csbwin_random_seed != UINT32_C(0x13572468)) {
        fprintf(stderr, "FAIL: invisible D3C C050 consumed F0113 RNG\n");
        goto cleanup_view;
    }
    for (size_t i = 0; i < sizeof(actual); ++i) if (actual[i] != 0xeeu) {
        fprintf(stderr, "FAIL: invisible D3C C050 changed framebuffer\n");
        goto cleanup_view;
    }
    printf("PASS: original Atari C074 through live F0115/F0113; %d pixels, two source RNG draws; detached C15 and invisible D3C suppressed\n",
           written);
    ok = 1;

cleanup_view:
    view.csbBootProfile = NULL;
    view.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    view.active = 0;
    M11_GameView_Shutdown(&view);
cleanup_boot:
    csb_v1_boot_cleanup(boot);
    free(boot);
    return ok ? 0 : 1;
}

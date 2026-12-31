#include "csb_v1_atari_f0115_projectile_plan.h"
#include <errno.h>
#include "csb_v1_atari_f0115_explosion_plan.h"
#include "csb_v1_runtime_pc34_compat.h"
#include "csb_v1_graphics_atari_st_loader_pc34_compat.h"
#include "csb_v1_boot.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "m11_game_view.h"
#include "asset_loader_m11.h"
#include "memory_projectile_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Test-only bridge to the production CSB Atari F0115 C14 renderer. */
extern int M11_GameView_TestProbeCsbAtariF0115Projectile(
    M11_GameViewState *state,
    const CSB_V1_DungeonData *dungeon,
    const CSB_V1_RuntimeProfile *runtime,
    uint8_t *framebuffer,
    int framebuffer_width,
    int framebuffer_height,
    int forward,
    int side,
    int view_square,
    int view_cell);
extern int M11_GameView_TestProbeCsbAtariF0115Explosion(
    M11_GameViewState *state,
    const CSB_V1_DungeonData *dungeon,
    const CSB_V1_RuntimeProfile *runtime,
    uint8_t *framebuffer,
    int framebuffer_width,
    int framebuffer_height,
    int forward,
    int side,
    int view_square,
    int door_pass,
    uint16_t cell_order);

static void put_le16(uint8_t *bytes, size_t offset, uint16_t value)
{
    bytes[offset] = (uint8_t)value;
    bytes[offset + 1u] = (uint8_t)(value >> 8);
}

/* One original-layout map and one controlled, in-memory C14. The C558,
 * M613 image, palette, and all planner tables still come from original STX
 * media. This fixture isolates the absent stock-campaign projectile case. */
static void init_live_projectile_fixture(CSB_V1_DungeonData *dungeon,
                                         uint8_t raw[150], int linked)
{
    static const int record_sizes[16] = {
        4, 6, 4, 8, 16, 4, 4, 4, 4, 8, 4, 256, 0, 0, 8, 4
    };
    const uint16_t projectile_thing = (uint16_t)((2u << 14) | (14u << 10));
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
    dungeon->thing_type_counts[14] = 1;
    for (type = 0; type < 16; ++type) {
        dungeon->thing_data_bases[type] = offset;
        offset += dungeon->thing_type_counts[type] * record_sizes[type];
    }
    dungeon->raw_map_data_base = offset;
    dungeon->raw_size = 150;
    dungeon->raw_data = raw;
    /* ReDMCSB F0160 column-prefix counts: the only list is in column 3. */
    put_le16(raw, 66u, 0u);
    put_le16(raw, (size_t)dungeon->square_first_thing_base,
             linked ? projectile_thing : 0xfffeu);
    raw[dungeon->level_offsets[0] + 3 * 8] = 0x11u;
    raw[dungeon->thing_data_bases[14]] = 0xfeu;
    raw[dungeon->thing_data_bases[14] + 1] = 0xffu;
    put_le16(raw, (size_t)dungeon->thing_data_bases[14] + 2u, 0xff80u);
    raw[dungeon->thing_data_bases[14] + 4] = 255u;
    raw[dungeon->thing_data_bases[14] + 5] = 32u;
}

static int render_expected_projectile(uint8_t *framebuffer,
                                      const M11_AssetSlot *asset,
                                      const CSB_V1_AtariF0115ProjectilePlan *plan,
                                      const uint8_t *palette)
{
    const uint64_t x_step = ((uint64_t)asset->width << 16) /
        (unsigned int)plan->draw_width_pixels;
    const uint64_t y_step = ((uint64_t)asset->height << 16) /
        (unsigned int)plan->draw_height;
    const int left = 48 + plan->source_coordinate_x -
        plan->draw_byte_width + 1;
    const int top = 33 + plan->destination_center_y -
        (plan->draw_height >> 1) + ((plan->draw_height & 1) == 0);
    int changed = 0;
    int y;
    for (y = 0; y < plan->draw_height; ++y) {
        const int sample_y = plan->flip_vertical ? plan->draw_height - 1 - y : y;
        const unsigned int source_y = (unsigned int)(
            (y_step / 2u + 32767u + (uint64_t)sample_y * y_step) >> 16);
        const int dy = top + y;
        int x;
        if (dy < 33 || dy >= 169 || source_y >= asset->height) continue;
        for (x = 0; x < plan->draw_width_pixels; ++x) {
            const int sample_x = plan->flip_horizontal
                ? plan->draw_width_pixels - 1 - x : x;
            const unsigned int source_x = (unsigned int)(
                (x_step / 2u + 32767u + (uint64_t)sample_x * x_step) >> 16);
            const int dx = left + x;
            unsigned char color;
            if (dx < 48 || dx >= 272 || source_x >= asset->width) continue;
            color = asset->pixels[source_y * asset->width + source_x];
            if (palette) color = palette[color & 0x0fu];
            if (color == 10u) continue;
            framebuffer[(size_t)dy * 320u + (size_t)dx] = color;
            ++changed;
        }
    }
    return changed;
}

static void init_live_explosion_fixture(CSB_V1_DungeonData *dungeon,
                                        uint8_t raw[150], int linked,
                                        int explosion_type, int cell)
{
    static const int record_sizes[16] = {
        4, 6, 4, 8, 16, 4, 4, 4, 4, 8, 4, 256, 0, 0, 8, 4
    };
    const uint16_t explosion_thing = (uint16_t)(((unsigned)cell << 14) |
                                                 (15u << 10));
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
        offset += dungeon->thing_type_counts[type] * record_sizes[type];
    }
    dungeon->raw_map_data_base = offset;
    dungeon->raw_size = 150;
    dungeon->raw_data = raw;
    put_le16(raw, 66u, 0u);
    put_le16(raw, (size_t)dungeon->square_first_thing_base,
             linked ? explosion_thing : 0xfffeu);
    raw[dungeon->level_offsets[0] + 3 * 8] = 0x11u;
    put_le16(raw, (size_t)dungeon->thing_data_bases[15], 0xfffeu);
    raw[dungeon->thing_data_bases[15] + 2] = (uint8_t)explosion_type;
    raw[dungeon->thing_data_bases[15] + 3] = 32u;
}

static int render_expected_explosion(uint8_t *framebuffer,
                                     const M11_AssetSlot *asset,
                                     const CSB_V1_AtariF0115ExplosionPlan *plan)
{
    const int draw_width = plan->draw_byte_width * 2;
    const uint64_t x_ratio = ((uint64_t)asset->width << 16) /
        (unsigned int)draw_width;
    const uint64_t y_ratio = ((uint64_t)asset->height << 16) /
        (unsigned int)plan->draw_height;
    const int left = 48 + plan->center_x - plan->draw_byte_width + 1;
    const int top = 33 + plan->center_y - (plan->draw_height >> 1) +
        ((plan->draw_height & 1) == 0);
    int changed = 0;
    int y;
    for (y = 0; y < plan->draw_height; ++y) {
        const int sample_y = plan->flip_vertical ? plan->draw_height - 1 - y : y;
        const unsigned int sy = (unsigned int)(y_ratio / 2u + 32767u +
            (uint64_t)sample_y * y_ratio) >> 16;
        const int dy = top + y;
        int x;
        if (dy < 33 || dy >= 169 || sy >= asset->height) continue;
        for (x = 0; x < draw_width; ++x) {
            const int sample_x = plan->flip_horizontal ? draw_width - 1 - x : x;
            const unsigned int sx = (unsigned int)(x_ratio / 2u + 32767u +
                (uint64_t)sample_x * x_ratio) >> 16;
            const int dx = left + x;
            unsigned char color;
            if (dx < 48 || dx >= 272 || sx >= asset->width) continue;
            color = asset->pixels[(size_t)sy * asset->width + sx];
            if (plan->smoke_palette) {
                static const uint8_t smoke_palette[16] = {
                    0,1,2,3,4,5,12,1,8,9,10,11,12,13,14,15
                };
                color = smoke_palette[color & 0x0fu];
            }
            if (color == plan->transparent_color) continue;
            framebuffer[(size_t)dy * 320u + (size_t)dx] = color & 15u;
            ++changed;
        }
    }
    return changed;
}

static int check_live_explosion_type(M11_GameViewState *view,
                                     CSB_V1_BootProfile *boot,
                                     const uint8_t *c558,
                                     int explosion_type,
                                     int cell,
                                     int expected_graphic,
                                     int expected_aspect, int forward, int view_square)
{
    static const uint32_t seed = UINT32_C(0x13572468);
    CSB_V1_DungeonData dungeon;
    CSB_V1_AtariF0115ExplosionInput input;
    CSB_V1_AtariF0115ExplosionPlan plan;
    CSB_V1_RuntimeProfile expected_runtime;
    CSB_V1_RuntimeProfile *runtime = &boot->runtime;
    const M11_AssetSlot *asset;
    uint8_t raw[150];
    uint8_t actual[320u * 200u];
    uint8_t expected[320u * 200u];
    int expected_pixels;

    runtime->current_level = 0;
    runtime->party_x = 3;
    runtime->party_y = forward;
    runtime->party_dir = 0;
    runtime->projectiles.entries[0].reserved3 = 0;
    memset(&runtime->explosions, 0, sizeof(runtime->explosions));
    runtime->explosions.count = 1;
    runtime->explosions.entries[0].reserved0 = 1; /* active */
    runtime->explosions.entries[0].slotIndex = 0;
    runtime->explosions.entries[0].explosionType = explosion_type;
    runtime->explosions.entries[0].mapIndex = 0;
    runtime->explosions.entries[0].mapX = 3;
    runtime->explosions.entries[0].mapY = 0;
    runtime->explosions.entries[0].cell = cell;
    runtime->explosions.entries[0].centered = 0;
    runtime->explosions.entries[0].attack = 32;
    runtime->csbwin_random_seed = seed;
    runtime->csbwin_random_seed_valid = 1;
    init_live_explosion_fixture(&dungeon, raw, 1, explosion_type, cell);

    memset(&input, 0, sizeof(input));
    input.c558 = c558;
    input.c558_size = CSB_V1_ATARI_F0115_PROJECTILE_C558_SIZE;
    input.explosion_type = explosion_type;
    input.attack = 32;
    input.cell = cell;
    input.party_direction = 0;
    input.view_square = view_square;
    input.last_view_cell = forward == 4 ? 0 : 3;

    /* F0115 consumes the shared G0349 stream for vertical then horizontal
     * flips. Derive the oracle from an independent copy of the exact source
     * stream, then compare the runtime's post-draw state as part of the test. */
    expected_runtime = *runtime;
    input.flip_vertical = csb_v1_runtime_main_random_bit(&expected_runtime);
    input.flip_horizontal = csb_v1_runtime_main_random_bit(&expected_runtime);
    if (input.flip_vertical < 0 || input.flip_horizontal < 0 ||
        csb_v1_atari_f0115_plan_explosion(&input, &plan) !=
            CSB_V1_ATARI_F0115_EXPLOSION_SPRITE ||
        plan.graphic_index != expected_graphic ||
        plan.aspect_index != expected_aspect) {
        fprintf(stderr,
                "original C558/M614 rejected the live C%03d fixture\n",
                explosion_type);
        return 0;
    }
    memset(actual, 0x5a, sizeof(actual));
    view->csbAtariStRuntimeHandoffComplete = 1;
    if (M11_GameView_TestProbeCsbAtariF0115Explosion(
            view, &dungeon, runtime, actual, 320, 200, forward, 0, view_square, 0,
            forward == 4 ? 0x0001u : 0x4321u) != 1 ||
        runtime->csbwin_random_seed != expected_runtime.csbwin_random_seed) {
        fprintf(stderr, "live F0115 C15 draw or G0349 consumption mismatch\n");
        return 0;
    }
    asset = M11_AssetLoader_Load(&view->assetLoader,
                                 (unsigned int)plan.graphic_index);
    if (!asset || !asset->loaded || !asset->pixels ||
        asset->width != (unsigned short)(plan.source_byte_width * 2) ||
        asset->height != plan.source_height) {
        fprintf(stderr, "original M614 bitmap does not match G0211\n");
        return 0;
    }
    memset(expected, 0x5a, sizeof(expected));
    expected_pixels = render_expected_explosion(expected, asset, &plan);
    if (expected_pixels == 0 || memcmp(actual, expected, sizeof(actual)) != 0) {
        fprintf(stderr,
                "live F0115 C15 raster differs from original M614 plan "
                "(graphic=%d changed=%d)\n",
                plan.graphic_index, expected_pixels);
        return 0;
    }

    /* The runtime list owns the explosion: without a C15 record in the
     * square's list the picture and the two random draws are the same. */
    runtime->csbwin_random_seed = seed;
    init_live_explosion_fixture(&dungeon, raw, 0, explosion_type, cell);
    memset(actual, 0x5a, sizeof(actual));
    if (M11_GameView_TestProbeCsbAtariF0115Explosion(
            view, &dungeon, runtime, actual, 320, 200, forward, 0, view_square, 0,
            forward == 4 ? 0x0001u : 0x4321u) != 1 ||
        runtime->csbwin_random_seed != expected_runtime.csbwin_random_seed ||
        memcmp(actual, expected, sizeof(actual)) != 0) {
        fprintf(stderr, "explosion without a C15 record differs\n");
        return 0;
    }
    printf("PASS: original Atari M614 C%03d bitmap is rasterized by live F0115 (%d source pixels), with and without a C15 record\n",
           explosion_type, expected_pixels);
    return 1;
}

static int check_live_explosion(M11_GameViewState *view,
                                CSB_V1_BootProfile *boot,
                                const uint8_t *c558)
{
    /* C000 uses M614/G0211. C100 rebirth step one instead uses the C558
     * G0210 lightning aspect and the M613/G0228 depth projection. */
    return check_live_explosion_type(view, boot, c558, 0, 2, 348, 0, 3, 0) &&
           check_live_explosion_type(view, boot, c558, 100, 3, 326, 3, 3, 0) &&
           check_live_explosion_type(view, boot, c558, 0, 2, 348, 0, 4, -3);
}

static int check_original_media_live_projectile(const char *graphics_path,
                                                const uint8_t *c558)
{
    static const char suffix[] = "::GRAPHICS.DAT";
    CSB_V1_BootProfile *boot = NULL;
    M11_GameViewState *view = NULL;
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_AtariF0115ProjectileInput input;
    CSB_V1_AtariF0115ProjectilePlan plan;
    const M11_AssetSlot *asset;
    uint8_t raw[150];
    uint8_t actual[320u * 200u];
    uint8_t expected[320u * 200u];
    char stx_path[1024];
    const char *member;
    size_t stx_length;
    const uint8_t *palette = NULL;
    int expected_pixels;
    int ok = 0;

    if (!graphics_path || !c558 || !(member = strstr(graphics_path, suffix))) {
        fprintf(stderr, "missing original Atari STX path for live C14 probe\n");
        return 0;
    }
    stx_length = (size_t)(member - graphics_path);
    if (stx_length == 0u || stx_length >= sizeof(stx_path)) return 0;
    while (stx_length > 0u && graphics_path[stx_length - 1u] != '/')
        --stx_length;
    if (stx_length == 0u) return 0;
    --stx_length;
    memcpy(stx_path, graphics_path, stx_length);
    stx_path[stx_length] = '\0';

    boot = (CSB_V1_BootProfile *)calloc(1u, sizeof(*boot));
    view = (M11_GameViewState *)calloc(1u, sizeof(*view));
    if (!boot || !view) goto done;
    csb_v1_boot_profile_init(boot);
    if (csb_v1_boot_scan_assets(boot, stx_path) != 0 ||
        csb_v1_boot_enter_game(boot) != 0 || !boot->graphics_verified ||
        !boot->graphics_path[0]) {
        fprintf(stderr, "original Atari STX did not admit GRAPHICS.DAT\n");
        goto done;
    }
    M11_GameView_Init(view);
    if (!M11_AssetLoader_InitCsbAtariStFromFile(
            &view->assetLoader, boot->graphics_path)) goto done;
    view->active = 1;
    view->assetsAvailable = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = boot;
    view->csbStartupExpectedPackageIdentity = 1u;

    memset(&runtime, 0, sizeof(runtime));
    runtime.current_level = 0;
    runtime.party_x = 3;
    runtime.party_y = 3;
    runtime.party_dir = 0;
    runtime.projectiles.entries[0].slotIndex = 0;
    runtime.projectiles.entries[0].mapIndex = 0;
    runtime.projectiles.entries[0].mapX = 3;
    runtime.projectiles.entries[0].mapY = 0;
    runtime.projectiles.entries[0].cell = 2;
    runtime.projectiles.entries[0].direction = 0;
    runtime.projectiles.entries[0].kineticEnergy = 255;
    runtime.projectiles.entries[0].attack = 32;
    runtime.projectiles.entries[0].reserved3 = 1;
    /* The runtime list owns the projectile: C15 C0x80, a fireball. */
    runtime.projectiles.entries[0].projectileCategory =
        PROJECTILE_CATEGORY_MAGICAL;
    runtime.projectiles.entries[0].projectileSubtype = 0x80;
    init_live_projectile_fixture(&dungeon, raw, 1);

    memset(&input, 0, sizeof(input));
    input.c558 = c558;
    input.c558_size = CSB_V1_ATARI_F0115_PROJECTILE_C558_SIZE;
    input.f0142_selector = -11; /* authenticated C15 C10 fireball */
    input.view_square = 0;      /* D3C */
    input.view_cell = 2;        /* back-right, nonzero G0218 set 0 */
    input.projectile_direction = 0;
    input.party_direction = 0;
    input.map_x = 3;
    input.map_y = 0;
    input.kinetic_energy = 255;
    if (csb_v1_atari_f0115_plan_projectile(&input, &plan) !=
            CSB_V1_ATARI_F0115_PROJECTILE_DRAW_PROJECTILE ||
        plan.aspect_index != 10 || plan.native_graphic_index < 316) {
        fprintf(stderr, "original C558 rejected the C15 C10 live fixture\n");
        goto done_view;
    }
    memset(actual, 0x5a, sizeof(actual));
    if (M11_GameView_TestProbeCsbAtariF0115Projectile(
            view, &dungeon, &runtime, actual, 320, 200, 3, 0, 0, 2) != 0) {
        fprintf(stderr, "production F0115 rejected the source C14 fixture\n");
        goto done_view;
    }
    /* The production path installs the authenticated native source graphic
     * and initializes its platform palette on first use. Read those exact
     * admitted bytes only after that source binding has occurred. */
    asset = M11_AssetLoader_Load(
        &view->assetLoader, (unsigned int)plan.native_graphic_index);
    if (!asset || !asset->loaded || !asset->pixels ||
        asset->width != (unsigned short)(plan.source_byte_width * 2) ||
        asset->height != plan.source_height) {
        fprintf(stderr, "original M613 bitmap does not match C558 G0210\n");
        goto done_view;
    }
    if (plan.palette_change_index == 0) {
        palette = view->dm1NativeObjectPalettes;
    } else if (plan.palette_change_index == 1) {
        palette = view->dm1NativeObjectPalettes + 16;
    }
    memset(expected, 0x5a, sizeof(expected));
    expected_pixels = render_expected_projectile(
        expected, asset, &plan, palette);
    if (expected_pixels == 0) {
        fprintf(stderr, "original C558/M613 plan produced no pixels\n");
        goto done_view;
    }
    if (memcmp(actual, expected, sizeof(actual)) != 0) {
        fprintf(stderr,
                "live F0115 C14 raster differs from original M613 plan "
                "(graphic=%d changed=%d)\n",
                plan.native_graphic_index, expected_pixels);
        goto done_view;
    }

    /* Two C14s in the same cell are painted in square-chain order,
     * regardless of their runtime slot numbers. Use distinct source effects
     * so reversing the draws changes overlapping pixels. */
    {
        const uint16_t first = (uint16_t)((2u << 14) | (14u << 10) | 1u);
        const uint16_t second = (uint16_t)((2u << 14) | (14u << 10));
        struct ProjectileInstance_Compat *other = &runtime.projectiles.entries[1];
        dungeon.thing_type_counts[14] = 2;
        dungeon.raw_map_data_base = 94;
        dungeon.level_offsets[0] = 110;
        raw[110 + 3 * 8] = 0x11u;
        put_le16(raw, 76u, first);
        put_le16(raw, 78u, second);
        put_le16(raw, 80u, 0xff80u);
        put_le16(raw, 86u, second);
        put_le16(raw, 88u, 0xff81u);
        raw[90] = 255u;
        raw[91] = 32u;
        *other = runtime.projectiles.entries[0];
        other->slotIndex = 1;
        other->projectileSubtype = 0x81;
        memset(expected, 0x5a, sizeof(expected));
        runtime.projectiles.entries[0].reserved3 = 0;
        if (M11_GameView_TestProbeCsbAtariF0115Projectile(
                view, &dungeon, &runtime, expected, 320, 200, 3, 0, 0, 2) != 0)
            goto done_view;
        other->reserved3 = 0;
        runtime.projectiles.entries[0].reserved3 = 1;
        if (M11_GameView_TestProbeCsbAtariF0115Projectile(
                view, &dungeon, &runtime, expected, 320, 200, 3, 0, 0, 2) != 0)
            goto done_view;
        other->reserved3 = 1;
        memset(actual, 0x5a, sizeof(actual));
        if (M11_GameView_TestProbeCsbAtariF0115Projectile(
                view, &dungeon, &runtime, actual, 320, 200, 3, 0, 0, 2) != 0 ||
            memcmp(actual, expected, sizeof(actual)) != 0) {
            fprintf(stderr, "F0115 C14 raster does not follow square-chain order\n");
            goto done_view;
        }
        /* A thrown or cast thing usually has no C14 record in the dungeon.
         * The runtime list owns it, so slot 1 is still painted. */
        put_le16(raw, 76u, second);
        memset(actual, 0x5a, sizeof(actual));
        memset(expected, 0x5a, sizeof(expected));
        if (M11_GameView_TestProbeCsbAtariF0115Projectile(
                view, &dungeon, &runtime, actual, 320, 200, 3, 0, 0, 2) != 0)
            goto done_view;
        other->reserved3 = 0;
        if (M11_GameView_TestProbeCsbAtariF0115Projectile(
                view, &dungeon, &runtime, expected, 320, 200, 3, 0, 0, 2) != 0 ||
            memcmp(actual, expected, sizeof(actual)) == 0) {
            fprintf(stderr, "projectile without a C14 record was not painted\n");
            goto done_view;
        }
        init_live_projectile_fixture(&dungeon, raw, 1);
    }

    /* The picture does not depend on a C14 record in the square's list. */
    memset(expected, 0x5a, sizeof(expected));
    if (M11_GameView_TestProbeCsbAtariF0115Projectile(
            view, &dungeon, &runtime, expected, 320, 200, 3, 0, 0, 2) != 0)
        goto done_view;
    init_live_projectile_fixture(&dungeon, raw, 0);
    memset(actual, 0x5a, sizeof(actual));
    if (M11_GameView_TestProbeCsbAtariF0115Projectile(
            view, &dungeon, &runtime, actual, 320, 200, 3, 0, 0, 2) != 0 ||
        memcmp(actual, expected, sizeof(actual)) != 0) {
        fprintf(stderr, "projectile without a C14 record differs\n");
        goto done_view;
    }
    if (!check_live_explosion(view, boot, c558)) goto done_view;
    printf("PASS: original Atari C558/M613 C15 fireball is rasterized by live F0115 (%d source pixels), with and without a C14 record\n",
           expected_pixels);
    ok = 1;

done_view:
    /* The CD-audio callback runs on its own thread and reads this state. */
    M11_Audio_Shutdown(&view->audioState);
    if (view->assetLoader.initialized)
        M11_AssetLoader_Shutdown(&view->assetLoader);
    view->assetsAvailable = 0;
done:
    if (boot) csb_v1_boot_cleanup(boot);
    free(view);
    free(boot);
    return ok;
}

/* ReDMCSB DUNVIEW.C G20E MEDIA379 G0210_as_Graphic558_ProjectileAspects,
 * lines 1303-1318. Test expectations are source metadata, while the buffer
 * under test is always decoded from the installed original Atari GRAPHICS.DAT. */
static const uint8_t k_source_g0210[14u * 6u] = {
    0, 0, 32, 11, 0x00, 0x11, 3, 18, 16, 11, 0x00, 0x11,
    6, 36, 24, 47, 0x00, 0x10, 9, 54, 32, 15, 0x01, 0x12,
    11, 54, 32, 12, 0x00, 0x11, 14, 72, 24, 47, 0x00, 0x10,
    17, 90, 24, 47, 0x00, 0x10, 20, 108, 16, 11, 0x00, 0x11,
    23, 126, 48, 18, 0x00, 0x11, 26, 144, 8, 15, 0x00, 0x12,
    28, 156, 16, 28, 0x01, 0x03, 29, 156, 16, 11, 0x01, 0x03,
    30, 156, 16, 28, 0x01, 0x03, 31, 156, 16, 24, 0x01, 0x03
};

static int check_selector_resolution(void)
{
    static const struct {
        uint16_t source_slot;
        int weapon_ordinal;
        int object_aspect;
        int expected;
    } cases[] = {
        {0xff80u, 0, -1, -11}, /* C15 fireball -> C10 */
        {0xff81u, 0, -1, -13}, /* C15 slime -> C12 */
        {0xff82u, 0, -1, -4},  /* C15 lightning -> C03 */
        {0xff86u, 0, -1, -14}, /* C15 poison -> C13 */
        {0xff87u, 0, -1, -14},
        {0xff83u, 0, -1, -12}, /* other C15 explosion -> C11 */
        {0x1401u, 3, -1, -3},   /* C05 weapon with M066 ordinal */
        {0x1401u, 0, 20, 20},  /* weapon without M066 art -> G0237/F0141 */
        {0x1c01u, 0, 22, 22}   /* other slot -> G0237/F0141 */
    };
    size_t index;
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        int selector = 999;
        if (!csb_v1_atari_f0115_resolve_f0142_selector(
                cases[index].source_slot, cases[index].weapon_ordinal,
                cases[index].object_aspect, &selector) ||
            selector != cases[index].expected) {
            fprintf(stderr, "F0142 selector mismatch at case %zu: got %d\n",
                    index, selector);
            return 0;
        }
    }
    {
        static const struct {
            int subtype;
            int expected;
        } creature_cases[] = {
            {PROJECTILE_SUBTYPE_FIREBALL, -11},
            {PROJECTILE_SUBTYPE_SLIME, -13},
            {PROJECTILE_SUBTYPE_LIGHTNING_BOLT, -4},
            {PROJECTILE_SUBTYPE_HARM_NON_MATERIAL, -12},
            {PROJECTILE_SUBTYPE_OPEN_DOOR, -12},
            {PROJECTILE_SUBTYPE_POISON_BOLT, -14},
            {PROJECTILE_SUBTYPE_POISON_CLOUD, -14}
        };
        for (index = 0u;
             index < sizeof(creature_cases) / sizeof(creature_cases[0]);
             ++index) {
            int selector = 999;
            if (!csb_v1_atari_f0115_resolve_creature_projectile_selector(
                    creature_cases[index].subtype, &selector) ||
                selector != creature_cases[index].expected) {
                fprintf(stderr,
                        "F0207 creature projectile selector mismatch at case %zu: got %d\n",
                        index, selector);
                return 0;
            }
        }
        {
            int selector = 999;
            if (csb_v1_atari_f0115_resolve_creature_projectile_selector(
                    PROJECTILE_SUBTYPE_SMOKE, &selector)) {
                fprintf(stderr,
                        "F0207 accepted an unsupported creature projectile subtype\n");
                return 0;
            }
        }
    }
    {
        int selector = 999;
        if (csb_v1_atari_f0115_resolve_f0142_selector(
                0xffffu, 0, 0, &selector) ||
            csb_v1_atari_f0115_resolve_f0142_selector(
                0x1401u, 15, 0, &selector) ||
            csb_v1_atari_f0115_resolve_f0142_selector(
                0x1401u, 0, 85, &selector)) {
            fprintf(stderr, "F0142 accepted unavailable/invalid source state\n");
            return 0;
        }
    }
    return 1;
}

static int check_shared_g0349_random_mod_and_mask(void)
{
    CSB_V1_RuntimeProfile profile;
    uint32_t state1;
    uint32_t state2;
    int expected_mod;
    int expected_mask;
    memset(&profile, 0, sizeof(profile));
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0x12345678u;
    state1 = 0x12345678u * UINT32_C(0xbb40e62d) + UINT32_C(11);
    state2 = state1 * UINT32_C(0xbb40e62d) + UINT32_C(11);
    expected_mod = (int)((state1 >> 8) % 4u);
    expected_mask = (int)((state2 >> 8) & 63u);
    if (csb_v1_runtime_main_random_mod(&profile, 4) != expected_mod ||
        csb_v1_runtime_main_random_mask(&profile, 63) != expected_mask ||
        profile.csbwin_random_seed != state2) {
        fprintf(stderr, "M004/M003 did not consume exactly two shared G0349 draws\n");
        return 0;
    }
    profile.csbwin_random_seed_valid = 0;
    if (csb_v1_runtime_main_random_mod(&profile, 4) != -1 ||
        csb_v1_runtime_main_random_mask(&profile, 63) != -1) {
        fprintf(stderr, "M004/M003 accepted an unavailable G0349 stream\n");
        return 0;
    }
    return 1;
}

int main(void)
{
    const char *path = getenv("FIRESTAFF_CSB_ATARI_GRAPHICS");
    CSB_AtariStLoader loader;
    uint8_t c558[CSB_V1_ATARI_F0115_PROJECTILE_C558_SIZE];
    CSB_V1_AtariF0115ProjectileInput input;
    CSB_V1_AtariF0115ProjectilePlan plan;
    CSB_V1_AtariF0115ExplosionInput explosion_input;
    CSB_V1_AtariF0115ExplosionPlan explosion_plan;
    int result;

    if (!path || !path[0]) return 77;
    {
        /* CTest supplies the optional media path even on machines without
         * the game. Skip an absent outer file, but still fail on malformed
         * media or access errors. Virtual members follow the first ::. */
        const char *member = strstr(path, "::");
        size_t length = member ? (size_t)(member - path) : strlen(path);
        char *outer = malloc(length + 1);
        FILE *file;
        int error;
        if (!outer) return 1;
        memcpy(outer, path, length);
        outer[length] = '\0';
        errno = 0;
        file = fopen(outer, "rb");
        error = errno;
        free(outer);
        if (file) fclose(file);
        else if (error == ENOENT || error == ENOTDIR) return 77;
    }
    csb_atari_st_graphics_loader_init(&loader);
    if (!csb_atari_st_graphics_loader_open(&loader, path)) {
        fprintf(stderr, "cannot open original Atari GRAPHICS.DAT: %s\n", path);
        return 1;
    }
    if (csb_atari_st_graphics_loader_read_item(
            &loader, 558u, c558, sizeof(c558)) != (int)sizeof(c558)) {
        fprintf(stderr, "cannot decode original Atari GRAPHICS.DAT item 558\n");
        csb_atari_st_graphics_loader_close(&loader);
        return 2;
    }
    csb_atari_st_graphics_loader_close(&loader);
    if (memcmp(c558 + CSB_V1_ATARI_F0115_PROJECTILE_G0210_OFFSET,
               k_source_g0210, sizeof(k_source_g0210)) != 0 ||
        c558[CSB_V1_ATARI_F0115_PROJECTILE_G0215_OFFSET] != 13u ||
        c558[CSB_V1_ATARI_F0115_PROJECTILE_G0215_OFFSET + 6u] != 32u) {
        fprintf(stderr, "original C558 does not match ReDMCSB MEDIA020 G0210/G0215\n");
        return 3;
    }
    memset(&explosion_input, 0, sizeof(explosion_input));
    explosion_input.c558 = c558;
    explosion_input.c558_size = sizeof(c558);
    explosion_input.explosion_type = 100;
    explosion_input.party_direction = 2;
    explosion_input.last_view_cell = 1;
    explosion_input.cell = 3;
    {
        static const int expected[7][3] = {
            {112,53,15},{24,53,15},{194,53,15},{112,59,20},
            {15,59,20},{208,59,20},{112,70,32}
        };
        int square;
        for (square = 0; square < 7; ++square) {
            explosion_input.view_square = square;
            if (csb_v1_atari_f0115_plan_explosion(
                    &explosion_input, &explosion_plan) !=
                    CSB_V1_ATARI_F0115_EXPLOSION_SPRITE ||
                !explosion_plan.uses_projectile_bitmap ||
                explosion_plan.graphic_index != 326 ||
                explosion_plan.aspect_index != 3 ||
                explosion_plan.source_byte_width != 32 ||
                explosion_plan.source_height != 15 ||
                explosion_plan.scale_32 != expected[square][2] ||
                explosion_plan.center_x != expected[square][0] ||
                explosion_plan.center_y != expected[square][1]) {
                fprintf(stderr,
                        "authentic C100 lightning/G0228 plan mismatch at row %d\n",
                        square);
                return 10;
            }
        }
    }
    explosion_input.view_square = 6;
    explosion_input.cell = 2;
    if (csb_v1_atari_f0115_plan_explosion(
            &explosion_input, &explosion_plan) !=
            CSB_V1_ATARI_F0115_EXPLOSION_NOT_DRAWN) {
        fprintf(stderr, "C100 rebirth ignored its visible-cell gate\n");
        return 11;
    }
    explosion_input.cell = 3;
    explosion_input.view_square = 7;
    if (csb_v1_atari_f0115_plan_explosion(
            &explosion_input, &explosion_plan) !=
            CSB_V1_ATARI_F0115_EXPLOSION_NOT_DRAWN) {
        fprintf(stderr, "C100 rebirth drew beyond D1C\n");
        return 12;
    }
    if (!check_selector_resolution() ||
        !check_shared_g0349_random_mod_and_mask()) return 4;

    memset(&input, 0, sizeof(input));
    input.c558 = c558;
    input.c558_size = sizeof(c558);
    input.f0142_selector = -1; /* source C10 ordinal => G0210 index 0 */
    input.view_square = 0;     /* D3C */
    input.view_cell = 2;       /* back-right; D3C front cells have X=0 */
    input.projectile_direction = 0;
    input.party_direction = 0;
    input.map_x = 1;
    input.map_y = 1;
    input.kinetic_energy = 255;
    result = csb_v1_atari_f0115_plan_projectile(&input, &plan);
    if (result != CSB_V1_ATARI_F0115_PROJECTILE_DRAW_PROJECTILE ||
        plan.aspect_index != 0 || plan.source_coordinate_x != 125 ||
        plan.source_coordinate_y != 72 || plan.native_graphic_index != 317 ||
        plan.bitmap_delta != 1 || plan.source_scale_index != 1 ||
        plan.source_scale_32 != 16 || plan.source_byte_width != 32 ||
        plan.draw_byte_width != 16 || plan.draw_width_pixels != 32 ||
        plan.draw_height != 5 || plan.derived_bitmap_index != 289 ||
        plan.palette_change_index != 0 || plan.flip_horizontal ||
        plan.flip_vertical || plan.destination_center_y != 47) {
        fprintf(stderr, "authentic C10/D3C F0115 projectile plan mismatch: result=%d aspect=%d coord=%d,%d native=%d delta=%d scale=%d/%d dimensions=%d,%d,%d derived=%d palette=%d flip=%d,%d\n",
                result, plan.aspect_index, plan.source_coordinate_x,
                plan.source_coordinate_y, plan.native_graphic_index,
                plan.bitmap_delta, plan.source_scale_index,
                plan.source_scale_32, plan.draw_byte_width,
                plan.draw_width_pixels, plan.draw_height,
                plan.derived_bitmap_index, plan.palette_change_index,
                plan.flip_horizontal, plan.flip_vertical);
        return 5;
    }

    input.f0142_selector = -4; /* source C03 lightning ordinal */
    input.view_square = 9;     /* D0C */
    input.view_cell = 0;
    input.projectile_direction = 0;
    input.kinetic_energy = 255;
    result = csb_v1_atari_f0115_plan_projectile(&input, &plan);
    if (result != CSB_V1_ATARI_F0115_PROJECTILE_DRAW_PROJECTILE ||
        plan.aspect_index != 3 || plan.source_coordinate_x != 66 ||
        plan.source_scale_index != 6 || plan.source_scale_32 != 0 ||
        plan.native_graphic_index != 325 || plan.draw_byte_width != 32 ||
        plan.draw_width_pixels != 64 || plan.draw_height != 15 ||
        plan.palette_change_index != CSB_V1_ATARI_F0115_PROJECTILE_NO_PALETTE ||
        plan.derived_bitmap_index != -1) {
        fprintf(stderr, "authentic C03/D0C F0115 projectile plan mismatch\n");
        return 6;
    }

    input.f0142_selector = -4;
    input.view_square = 4; /* D2L */
    input.view_cell = 0;
    input.projectile_direction = 1;
    input.party_direction = 0;
    input.kinetic_energy = 100;
    result = csb_v1_atari_f0115_plan_projectile(&input, &plan);
    if (result != CSB_V1_ATARI_F0115_PROJECTILE_DRAW_PROJECTILE ||
        plan.source_coordinate_x != 10 || plan.bitmap_delta != 1 ||
        plan.native_graphic_index != 326 || plan.source_scale_index != 2 ||
        plan.source_scale_32 != 7 || plan.draw_byte_width != 7 ||
        plan.draw_width_pixels != 14 || plan.draw_height != 3 ||
        plan.palette_change_index != 1 || plan.flip_vertical ||
        !plan.flip_horizontal) { /* DUNVIEW.C:5767, M017_NEXT */
        fprintf(stderr, "authentic C03/D2L energy-scaled projectile plan mismatch\n");
        return 7;
    }

    input.f0142_selector = 12;
    input.view_square = 0;
    input.view_cell = 2;
    result = csb_v1_atari_f0115_plan_projectile(&input, &plan);
    if (result != CSB_V1_ATARI_F0115_PROJECTILE_DRAW_OBJECT ||
        !plan.uses_object_aspect || plan.object_aspect_index != 12 ||
        plan.source_coordinate_x != 125 || plan.destination_center_y != 47) {
        fprintf(stderr, "authentic positive F0142 object-as-projectile plan mismatch\n");
        return 8;
    }

    input.f0142_selector = -1;
    input.view_square = 1; /* D3L C00 has no projectile coordinate */
    input.view_cell = 0;
    if (csb_v1_atari_f0115_plan_projectile(&input, &plan) !=
        CSB_V1_ATARI_F0115_PROJECTILE_NOT_VISIBLE) {
        fprintf(stderr, "F0115 failed to suppress the authentic zero-X G0218 cell\n");
        return 9;
    }
    if (!check_original_media_live_projectile(path, c558)) return 13;
    puts("PASS: ReDMCSB MEDIA020 F0142/F0115 plans match original Atari C558");
    return 0;
}

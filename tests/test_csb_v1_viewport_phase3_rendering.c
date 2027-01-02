#include "dm1_v1_wall_ornament_pc34_compat.h"
#include "csb_v1_inscription_presentation.h"
#include "csb_v1_fmtowns_f0115_scale.h"
#include "csb_v1_viewport_surface_pc34_compat.h"
#include "csb_v1_csbwin_objdesc_022f.h"
#include "csb_v1_fmtowns_f0115_aspect.h"
#include "csb_v1_viewport_pc34_compat.h"
#include "dm1_v1_viewport_wall_ornament_ordinal_pc34_compat.h"
#include "csb_v1_viewport_d3l2_d3r2_f0115_thing_pass_pc34_compat.h"
#include "dm1_v1_projectile_explosion_render_pc34_compat.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include "firestaff/dm1/v1/G0164_pc34_compat.h"
#include "firestaff/dm1/v1/G0165_pc34_compat.h"
#include "firestaff/dm1/v1/G0166_pc34_compat.h"
#include "firestaff/dm1/v1/G0167_pc34_compat.h"
#include "firestaff/dm1/v1/G0168_pc34_compat.h"
#include "firestaff/dm1/v1/G0169_pc34_compat.h"
#include "firestaff/dm1/v1/G0170_pc34_compat.h"
#include "firestaff/dm1/v1/G0171_pc34_compat.h"
#include "firestaff/dm1/v1/G0172_pc34_compat.h"
#include "firestaff/dm1/v1/G0173_pc34_compat.h"
#include "firestaff/dm1/v1/G0174_pc34_compat.h"
#include "firestaff/dm1/v1/G0175_pc34_compat.h"
#include "firestaff/dm1/v1/G0176_pc34_compat.h"
#include "firestaff/dm1/v1/G0177_pc34_compat.h"
#include "firestaff/dm1/v1/G0178_pc34_compat.h"
#include "dm1_v1_viewport_wall_ornament_ordinal_provider_pc34_compat.h"
#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int passed;
static int failed;

int csb_v1_viewport_near_wall_d2_wall_bitmap_index(int view_square,
                                                   int use_flipped_wall_bitmaps);
int csb_v1_viewport_near_wall_d2_wall_zone(int view_square);
int csb_v1_viewport_near_wall_d2_wall_uses_flipped_blit(
    int view_square,
    int use_flipped_wall_bitmaps);

static void check_int(const char *label, int got, int want)
{
    if (got == want) {
        ++passed;
        printf("PASS %s == %d\n", label, want);
    } else {
        ++failed;
        printf("FAIL %s got=%d want=%d\n", label, got, want);
    }
}

static void check_true(const char *label, int value)
{
    check_int(label, value ? 1 : 0, 1);
}

static void put_fixture_square16(uint8_t *raw,
                                 int width,
                                 int height,
                                 int x,
                                 int y,
                                 uint16_t value)
{
    int offset = (x * height + y) * 2;
    (void)width;
    raw[offset] = (uint8_t)(value & 0xFFu);
    raw[offset + 1] = (uint8_t)(value >> 8);
}

static void write_fixture_u16(uint8_t *raw, int offset, uint16_t value)
{
    raw[offset] = (uint8_t)(value & 0xFFu);
    raw[offset + 1] = (uint8_t)(value >> 8);
}

typedef struct {
    int calls;
    int forward;
    int view_cell;
    int source_zone;
    int source_zone_row;
    int sprite_x;
    int sprite_y;
    int sprite_w;
    int sprite_h;
    int depth_index;
    int aspect_index;
    int relative_dir;
    int relative_cell;
    int graphic_index;
    int flip_flags;
    int is_smoke;
    int frame;
    int max_frames;
    int attack;
    int f31_native_scale;
    int f31_bitmap_flip;
    int d0c_pattern;
    int d0c_first_unit;
    int d0c_last_unit;
} TestRuntimeSpritePlacementCapture;

typedef struct {
    int object_sprite_calls;
    int object_icon_calls;
    int group_sprite_calls;
    int last_object_type;
    int last_object_subtype;
    int last_object_pile;
    int last_object_source_zone;
    int last_object_source_zone_row;
    int last_object_transparent_color;
    int last_object_uses_f0791_blit;
    int last_object_icon;
    int last_group_type;
    int last_group_direction;
} TestRuntimeThingDrawCapture;

typedef struct {
    uint8_t ceiling[DM1_VIEWPORT_WIDTH * DM1_PC34_VIEWPORT_CEILING_H];
    uint8_t floor[DM1_VIEWPORT_WIDTH * DM1_PC34_VIEWPORT_FLOOR_H];
    int ceiling_calls;
    int floor_calls;
} TestPc34ApertureProvider;

static int test_pc34_aperture_provider(void *user_data,
                                       int graphic_index,
                                       const uint8_t **out_pixels,
                                       int *out_width,
                                       int *out_height)
{
    TestPc34ApertureProvider *provider =
        (TestPc34ApertureProvider *)user_data;

    if (!provider || !out_pixels || !out_width || !out_height) return 0;
    if (graphic_index == -2) {
        ++provider->ceiling_calls;
        *out_pixels = provider->ceiling;
        *out_width = DM1_VIEWPORT_WIDTH;
        *out_height = DM1_PC34_VIEWPORT_CEILING_H;
        return 1;
    }
    if (graphic_index == -1) {
        ++provider->floor_calls;
        *out_pixels = provider->floor;
        *out_width = DM1_VIEWPORT_WIDTH;
        *out_height = DM1_PC34_VIEWPORT_FLOOR_H;
        return 1;
    }
    return 0;
}

static int test_projectile_sprite_drawer(
    void *user,
    const CSB_V1_ViewportRuntimeProjectileSpriteBlit *blit,
    uint8_t *screen_pixels,
    int screen_stride)
{
    TestRuntimeSpritePlacementCapture *capture =
        (TestRuntimeSpritePlacementCapture *)user;
    if (!blit || !screen_pixels || screen_stride <= 0) return 0;
    if (capture) {
        ++capture->calls;
        capture->forward = blit->forward;
        capture->view_cell = blit->view_cell;
        capture->source_zone = blit->source_zone;
        capture->source_zone_row = blit->source_zone_row;
        capture->sprite_x = blit->x;
        capture->sprite_y = blit->y;
        capture->sprite_w = blit->w;
        capture->sprite_h = blit->h;
        capture->aspect_index = blit->aspect_index;
        capture->relative_dir = blit->relative_dir;
        capture->relative_cell = blit->relative_cell;
        capture->graphic_index = blit->graphic_index;
        capture->flip_flags = blit->flip_flags;
    }
    screen_pixels[(DM1_VIEWPORT_SCREEN_Y + blit->viewport_y) *
                      screen_stride +
                  DM1_VIEWPORT_SCREEN_X + blit->viewport_x] = 0x05u;
    return 1;
}

static int test_explosion_sprite_drawer(
    void *user,
    const CSB_V1_ViewportRuntimeExplosionSpriteBlit *blit,
    uint8_t *screen_pixels,
    int screen_stride)
{
    TestRuntimeSpritePlacementCapture *capture =
        (TestRuntimeSpritePlacementCapture *)user;
    if (!blit || !screen_pixels || screen_stride <= 0) return 0;
    if (capture) {
        ++capture->calls;
        capture->forward = blit->forward;
        capture->view_cell = blit->view_cell;
        capture->source_zone = blit->source_zone;
        capture->source_zone_row = blit->source_zone_row;
        capture->sprite_x = blit->x;
        capture->sprite_y = blit->y;
        capture->sprite_w = blit->w;
        capture->sprite_h = blit->h;
        capture->depth_index = blit->depth_index;
        capture->aspect_index = blit->aspect_index;
        capture->graphic_index = blit->graphic_index;
        capture->is_smoke = blit->is_smoke;
        capture->frame = blit->frame;
        capture->max_frames = blit->max_frames;
        capture->attack = blit->attack;
        capture->f31_native_scale = blit->f31_native_scale;
        capture->f31_bitmap_flip = blit->f31_bitmap_flip;
        capture->d0c_pattern = blit->d0c_pattern;
        capture->d0c_first_unit = blit->d0c_first_unit;
        capture->d0c_last_unit = blit->d0c_last_unit;
    }
    screen_pixels[(DM1_VIEWPORT_SCREEN_Y + blit->viewport_y) *
                      screen_stride +
                  DM1_VIEWPORT_SCREEN_X + blit->viewport_x] = 0x0Bu;
    return 1;
}

static int test_object_sprite_drawer(
    void *user,
    const CSB_V1_ViewportRuntimeObjectSpriteBlit *blit,
    uint8_t *screen_pixels,
    int screen_stride)
{
    TestRuntimeThingDrawCapture *capture =
        (TestRuntimeThingDrawCapture *)user;

    if (!blit || !screen_pixels || screen_stride <= 0) return 0;
    if (capture) {
        ++capture->object_sprite_calls;
        capture->last_object_type = blit->thing_type;
        capture->last_object_subtype = blit->subtype_index;
        capture->last_object_pile = blit->pile_index;
        capture->last_object_source_zone = blit->source_zone;
        capture->last_object_source_zone_row = blit->source_zone_row;
        capture->last_object_transparent_color = blit->transparent_color;
        capture->last_object_uses_f0791_blit = blit->uses_f0791_blit;
    }
    screen_pixels[blit->viewport_y * screen_stride +
                  blit->viewport_x] = 0x21u;
    return 1;
}

static int test_object_icon_drawer(
    void *user,
    const CSB_V1_ViewportRuntimeObjectIconBlit *blit,
    uint8_t *screen_pixels,
    int screen_stride)
{
    TestRuntimeThingDrawCapture *capture =
        (TestRuntimeThingDrawCapture *)user;

    if (!blit || !screen_pixels || screen_stride <= 0) return 0;
    if (capture) {
        ++capture->object_icon_calls;
        capture->last_object_icon = blit->icon_index;
    }
    screen_pixels[blit->draw_y * screen_stride +
                  blit->draw_x] = 0x22u;
    return 1;
}

static int test_object_sprite_reject_drawer(
    void *user,
    const CSB_V1_ViewportRuntimeObjectSpriteBlit *blit,
    uint8_t *screen_pixels,
    int screen_stride)
{
    (void)user;
    (void)blit;
    (void)screen_pixels;
    (void)screen_stride;
    return 0;
}

static int test_group_sprite_drawer(
    void *user,
    const CSB_V1_ViewportRuntimeGroupSpriteBlit *blit,
    uint8_t *screen_pixels,
    int screen_stride)
{
    TestRuntimeThingDrawCapture *capture =
        (TestRuntimeThingDrawCapture *)user;

    if (!blit || !screen_pixels || screen_stride <= 0) return 0;
    if (capture) {
        ++capture->group_sprite_calls;
        capture->last_group_type = blit->creature_type;
        capture->last_group_direction = blit->direction;
    }
    screen_pixels[blit->y * screen_stride +
                  blit->x] = 0x23u;
    return 1;
}

/* A live M11 CSBgraphics route must not turn an unavailable native C584+
 * surface into the diagnostic magenta group marker. */
static int test_group_sprite_reject_drawer(
    void *user,
    const CSB_V1_ViewportRuntimeGroupSpriteBlit *blit,
    uint8_t *screen_pixels,
    int screen_stride)
{
    (void)user;
    (void)blit;
    (void)screen_pixels;
    (void)screen_stride;
    return 0;
}

static void test_config_defaults_and_setters(void)
{
    CSB_V1_ViewportConfig cfg;
    static const uint8_t grid[4] = { 0, 1, 2, 5 };

    csb_v1_viewport_init(&cfg);
    check_int("cfg.default_wall_set", cfg.wall_set_index, 0);
    check_int("cfg.default_custom_background", cfg.custom_background, 0);
    check_int("cfg.default_prison_door", cfg.prison_door_open, 0);
    check_int("cfg.default_stride", cfg.viewport_stride, 320);
    check_true("cfg.default_no_pixels", cfg.viewport_pixels == NULL);

    csb_v1_viewport_set_wall_set(&cfg, 3);
    csb_v1_viewport_set_custom_background(&cfg, 7);
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 2, 2);
    check_int("cfg.set_wall_set", cfg.wall_set_index, 3);
    check_int("cfg.set_custom_background", cfg.custom_background, 7);
    check_true("cfg.grid_ptr", cfg.dungeon_grid == grid);
    check_int("cfg.grid_width", cfg.dungeon_width, 2);
    check_int("cfg.grid_height", cfg.dungeon_height, 2);

    csb_v1_viewport_set_wall_set(NULL, 1);
    csb_v1_viewport_set_custom_background(NULL, 1);
    csb_v1_viewport_set_dungeon_grid(NULL, grid, 2, 2);
    csb_v1_viewport_render_frame(NULL, 0, 0, 0);
}

static void test_runtime_drawer_binding_and_count_helpers(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_ViewportRuntimeDrawerBinding binding;
    CSB_V1_ViewportRuntimeDrawCounts counts;
    TestRuntimeSpritePlacementCapture projectile_capture;
    TestRuntimeThingDrawCapture thing_capture;

    memset(&projectile_capture, 0, sizeof(projectile_capture));
    memset(&thing_capture, 0, sizeof(thing_capture));
    memset(&binding, 0, sizeof(binding));
    csb_v1_viewport_init(&cfg);

    binding.object_sprite_drawer = test_object_sprite_drawer;
    binding.object_sprite_user = &thing_capture;
    binding.object_sprite_drawer_source_bound = 1;
    binding.object_icon_drawer = test_object_icon_drawer;
    binding.object_icon_user = &thing_capture;
    binding.group_sprite_drawer = test_group_sprite_drawer;
    binding.group_sprite_user = &thing_capture;
    binding.projectile_sprite_drawer = test_projectile_sprite_drawer;
    binding.projectile_sprite_user = &projectile_capture;
    binding.explosion_sprite_drawer = test_explosion_sprite_drawer;
    binding.explosion_sprite_user = &projectile_capture;
    csb_v1_viewport_apply_runtime_drawer_binding(&cfg, &binding);

    check_true("runtime.binding.object_sprite",
               cfg.object_sprite_drawer == test_object_sprite_drawer);
    check_true("runtime.binding.object_sprite_user",
               cfg.object_sprite_user == &thing_capture);
    check_int("runtime.binding.object_source_bound",
              cfg.object_sprite_drawer_source_bound, 1);
    check_true("runtime.binding.object_icon",
               cfg.object_icon_drawer == test_object_icon_drawer);
    check_true("runtime.binding.group_sprite",
               cfg.group_sprite_drawer == test_group_sprite_drawer);
    check_true("runtime.binding.projectile_sprite",
               cfg.projectile_sprite_drawer == test_projectile_sprite_drawer);
    check_true("runtime.binding.explosion_sprite",
               cfg.explosion_sprite_drawer == test_explosion_sprite_drawer);

    cfg.runtime_object_sprite_drawn_count = 11;
    cfg.runtime_object_icon_drawn_count = 12;
    cfg.runtime_object_marker_drawn_count = 13;
    cfg.runtime_group_sprite_drawn_count = 14;
    cfg.runtime_group_marker_drawn_count = 15;
    cfg.runtime_projectile_sprite_drawn_count = 16;
    cfg.runtime_projectile_material_resolved_count = 17;
    cfg.runtime_projectile_marker_drawn_count = 18;
    cfg.runtime_explosion_sprite_drawn_count = 19;
    cfg.runtime_explosion_marker_drawn_count = 20;
    csb_v1_viewport_runtime_draw_counts_from_config(&cfg, &counts);

    check_int("runtime.counts.object_sprite",
              counts.object_sprite_drawn_count, 11);
    check_int("runtime.counts.object_icon",
              counts.object_icon_drawn_count, 12);
    check_int("runtime.counts.object_marker",
              counts.object_marker_drawn_count, 13);
    check_int("runtime.counts.group_sprite",
              counts.group_sprite_drawn_count, 14);
    check_int("runtime.counts.group_marker",
              counts.group_marker_drawn_count, 15);
    check_int("runtime.counts.projectile_sprite",
              counts.projectile_sprite_drawn_count, 16);
    check_int("runtime.counts.projectile_material",
              counts.projectile_material_resolved_count, 17);
    check_int("runtime.counts.projectile_marker",
              counts.projectile_marker_drawn_count, 18);
    check_int("runtime.counts.explosion_sprite",
              counts.explosion_sprite_drawn_count, 19);
    check_int("runtime.counts.explosion_marker",
              counts.explosion_marker_drawn_count, 20);

    csb_v1_viewport_apply_runtime_drawer_binding(&cfg, NULL);
    check_true("runtime.binding.clear_object",
               cfg.object_sprite_drawer == NULL &&
               cfg.object_sprite_user == NULL);
    check_true("runtime.binding.clear_projectile",
               cfg.projectile_sprite_drawer == NULL &&
               cfg.projectile_sprite_user == NULL);

    counts.object_sprite_drawn_count = 99;
    csb_v1_viewport_runtime_draw_counts_reset(&counts);
    check_int("runtime.counts.reset_object", counts.object_sprite_drawn_count, 0);
    csb_v1_viewport_runtime_draw_counts_from_config(NULL, &counts);
    check_int("runtime.counts.null_config", counts.explosion_marker_drawn_count, 0);
    csb_v1_viewport_apply_runtime_drawer_binding(NULL, &binding);
    csb_v1_viewport_runtime_draw_counts_reset(NULL);
    csb_v1_viewport_runtime_draw_counts_from_config(&cfg, NULL);
}

static void test_pc34_f0098_aperture_provider_binding(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_ViewportRuntimeDrawerBinding binding;
    TestPc34ApertureProvider provider;
    uint8_t screen[320 * 200];

    memset(&binding, 0, sizeof(binding));
    memset(&provider, 0, sizeof(provider));
    memset(screen, 0x5Au, sizeof(screen));
    memset(provider.ceiling, 0x21, sizeof(provider.ceiling));
    memset(provider.floor, 0x42, sizeof(provider.floor));

    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    binding.real_graphics_session = 1;
    binding.graphic_provider_callback = test_pc34_aperture_provider;
    binding.graphic_provider_user_data = &provider;
    csb_v1_viewport_apply_runtime_drawer_binding(&cfg, &binding);
    csb_v1_viewport_render_frame(&cfg, 0, 0, 0);

    check_int("f0098.pc34_provider.ceiling_calls", provider.ceiling_calls, 1);
    check_int("f0098.pc34_provider.floor_calls", provider.floor_calls, 1);
    check_int("f0098.pc34_provider.ceiling_first_pixel", screen[0], 0x21);
    check_int("f0098.pc34_provider.ceiling_last_pixel",
              screen[(DM1_PC34_VIEWPORT_CEILING_H - 1) * 320 +
                     DM1_VIEWPORT_WIDTH - 1], 0x21);
    check_int("f0098.pc34_provider.floor_first_pixel",
              screen[DM1_PC34_VIEWPORT_FLOOR_Y * 320], 0x42);
    check_int("f0098.pc34_provider.floor_last_pixel",
              screen[(DM1_VIEWPORT_HEIGHT - 1) * 320 +
                     DM1_VIEWPORT_WIDTH - 1], 0x42);

    csb_v1_viewport_apply_runtime_drawer_binding(&cfg, NULL);
    check_true("f0098.pc34_provider.clear_callback",
               cfg.graphic_provider_callback == NULL &&
               cfg.graphic_provider_user_data == NULL);
}

static void test_null_framebuffer_render_is_noop(void)
{
    CSB_V1_ViewportConfig cfg;

    csb_v1_viewport_init(&cfg);
    csb_v1_viewport_set_wall_set(&cfg, 4);
    csb_v1_viewport_set_custom_background(&cfg, 2);
    csb_v1_viewport_render_frame(&cfg, 1, 10, 20);

    check_int("noop.wall_set_preserved", cfg.wall_set_index, 4);
    check_int("noop.custom_background_preserved", cfg.custom_background, 2);
    check_true("noop.viewport_pixels_still_null", cfg.viewport_pixels == NULL);
}

static void test_real_session_blocks_synthetic_teleporter_field(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_ViewportRuntimeDrawerBinding binding;
    uint8_t screen[320 * 200];
    /* M034_SQUARE_TYPE(C05_ELEMENT_TELEPORTER) == 5. */
    uint8_t teleporter_grid[49];
    size_t i;

    memset(&binding, 0, sizeof(binding));
    memset(screen, 0, sizeof(screen));
    /* C05 type (0xa0) plus ReDMCSB M554 visible/open bits 0x04/0x08. */
    memset(teleporter_grid, 0xacu, sizeof(teleporter_grid));
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    csb_v1_viewport_set_dungeon_grid(&cfg, teleporter_grid, 7, 7);
    binding.real_graphics_session = 1;
    csb_v1_viewport_apply_runtime_drawer_binding(&cfg, &binding);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (i = 0u; i < sizeof(screen); ++i) {
        if (screen[i] == 0x1cu) {
            check_true("real.teleporter.no_synthetic_cyan", 0);
            return;
        }
    }
    check_true("real.teleporter.no_synthetic_cyan", 1);
}

static int s_test_real_field_provider_calls;
static int s_test_field_black_mode;

static int test_real_field_graphic_provider(void *user_data,
                                            int graphic_index,
                                            const uint8_t **out_pixels,
                                            int *out_width,
                                            int *out_height)
{
    static uint8_t field[32 * 32];
    static const uint8_t black_field[32 * 32] = {0};
    static uint8_t mask[32 * 32];
    static int initialized;
    (void)user_data;
    if (!out_pixels || !out_width || !out_height ||
        graphic_index < 70 || graphic_index > 77) {
        return 0;
    }
    if (s_test_field_black_mode == 2 && graphic_index == 76) return 0;
    ++s_test_real_field_provider_calls;
    if (!initialized) {
        memset(field, 0x2bu, sizeof(field));
        memset(mask, 1, sizeof(mask));
        initialized = 1;
    }
    *out_pixels = graphic_index >= 76
        ? (s_test_field_black_mode == 1 ? black_field : field) : mask;
    *out_width = 32;
    *out_height = 32;
    return 1;
}

static void test_real_session_draws_source_teleporter_field(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_ViewportRuntimeDrawerBinding binding;
    uint8_t screen[320 * 200];
    uint8_t teleporter_grid[49];
    uint32_t field_random_state = UINT32_C(0x12345678);
    size_t i;
    int source_pixels = 0;

    memset(&binding, 0, sizeof(binding));
    memset(screen, 0, sizeof(screen));
    memset(teleporter_grid, 0xacu, sizeof(teleporter_grid));
    s_test_real_field_provider_calls = 0;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.field_animation_tick = 7u;
    cfg.field_random_state = &field_random_state;
    csb_v1_viewport_set_dungeon_grid(&cfg, teleporter_grid, 7, 7);
    binding.real_graphics_session = 1;
    binding.graphic_provider_callback = test_real_field_graphic_provider;
    csb_v1_viewport_apply_runtime_drawer_binding(&cfg, &binding);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_true("real.teleporter.source.provider_called",
               s_test_real_field_provider_calls > 0);
    check_true("real.teleporter.source.f0113_random_stream_consumed",
               field_random_state != UINT32_C(0x12345678));
    for (i = 0u; i < sizeof(screen); ++i) {
        if (screen[i] == 0x2bu) ++source_pixels;
        if (screen[i] == 0x1cu) {
            check_true("real.teleporter.source.no_synthetic_cyan", 0);
            return;
        }
    }
    check_true("real.teleporter.source.pixels_drawn", source_pixels > 0);
    check_true("real.teleporter.source.no_synthetic_cyan", 1);
    {
        CSB_V1_RuntimeProfile runtime;
        uint8_t baseline[320 * 200];
        const uint32_t initial_random = UINT32_C(0x12345678);
        memset(&runtime, 0, sizeof(runtime));
        runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
        cfg.runtime_profile = &runtime;
        memset(baseline, 0x55, sizeof(baseline));
        cfg.viewport_pixels = baseline;
        field_random_state = initial_random;
        s_test_field_black_mode = 2;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        memset(screen, 0x55, sizeof(screen));
        cfg.viewport_pixels = screen;
        field_random_state = initial_random;
        s_test_field_black_mode = 1;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_true("real.teleporter.native_black_is_transparent",
                   memcmp(screen, baseline, sizeof(screen)) == 0);
        cfg.runtime_profile = NULL;
        memset(screen, 0x55, sizeof(screen));
        field_random_state = initial_random;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_true("real.teleporter.pc_black_is_opaque",
                   memcmp(screen, baseline, sizeof(screen)) != 0);
        s_test_field_black_mode = 0;
    }

}

static void test_native_party_fluxcage_field(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    struct ExplosionList_Compat explosions;
    uint8_t screen[320 * 200], baseline[320 * 200], grid[49];
    uint32_t random_state = UINT32_C(12345);
    uint32_t after_first = random_state * UINT32_C(0xbb40e62d) + UINT32_C(11);
    uint32_t after_second = after_first * UINT32_C(0xbb40e62d) + UINT32_C(11);
    memset(&runtime, 0, sizeof(runtime));
    memset(&explosions, 0, sizeof(explosions));
    memset(grid, 0x20, sizeof(grid));
    memset(baseline, 0x55, sizeof(baseline));
    memset(screen, 0x55, sizeof(screen));
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = baseline;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_real_field_graphic_provider;
    cfg.real_graphics_session = 1;
    cfg.runtime_explosions = &explosions;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_true("fluxcage.no_spurious_rng", random_state == UINT32_C(12345));
    explosions.entries[0].reserved0 = 1;
    explosions.entries[0].slotIndex = 0;
    explosions.entries[0].explosionType = C050_EXPLOSION_FLUXCAGE;
    explosions.entries[0].mapX = 3;
    explosions.entries[0].mapY = 3;
    cfg.viewport_pixels = screen;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_true("fluxcage.native_field_drawn",
               memcmp(screen, baseline, sizeof(screen)) != 0);
    check_true("fluxcage.two_source_random_steps", random_state == after_second);
    /* G0077 suppresses only fluxcages, before F0113 consumes field RNG. */
    {
        CSB_V1_ViewportRuntimeDrawerBinding binding = {0};
        binding.suppress_fluxcages_during_endgame = 1;
        binding.graphic_provider_callback = test_real_field_graphic_provider;
        csb_v1_viewport_apply_runtime_drawer_binding(&cfg, &binding);
        random_state = UINT32_C(12345);
        memset(screen, 0x55, sizeof(screen));
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_true("fluxcage.endgame_not_drawn",
                   memcmp(screen, baseline, sizeof(screen)) == 0);
        check_true("fluxcage.endgame_no_rng", random_state == UINT32_C(12345));
        csb_v1_viewport_apply_runtime_drawer_binding(&cfg, NULL);
        check_true("fluxcage.unbind_clears_suppression",
                   !cfg.suppress_fluxcages_during_endgame);
        cfg.graphic_provider_callback = test_real_field_graphic_provider;
    }
    explosions.entries[0].mapIndex = 1;
    random_state = UINT32_C(12345);
    memset(screen, 0x55, sizeof(screen));
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_true("fluxcage.other_level_not_drawn",
               memcmp(screen, baseline, sizeof(screen)) == 0);
    check_true("fluxcage.other_level_no_rng", random_state == UINT32_C(12345));
}

static int s_test_fluxcage_mask_open;

static int test_fluxcage_side_provider(void *user, int index,
                                       const uint8_t **pixels, int *width,
                                       int *height)
{
    static uint8_t field[32 * 32], mask[128 * 128], closed[128 * 128];
    static int initialized;
    (void)user;
    if (!pixels || !width || !height || (index != 75 && index != 77))
        return 0;
    if (!initialized) {
        memset(field, 3, sizeof(field));
        memset(mask, 15, sizeof(mask));
        initialized = 1;
    }
    *pixels = index == 77 ? field :
        (s_test_fluxcage_mask_open ? mask : closed);
    *width = *height = index == 77 ? 32 : 128;
    return 1;
}

static void test_native_d0_side_fluxcage_fields(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    struct ExplosionList_Compat explosions;
    uint8_t raw[49], grid[49], screen[320 * 200], baseline[320 * 200];
    uint32_t random_state = UINT32_C(12345), after_four = random_state;
    int i, left_changed = 0, right_changed = 0, outside_changed = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(&explosions, 0, sizeof(explosions));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    memset(baseline, 0x55, sizeof(baseline));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = baseline;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.runtime_explosions = &explosions;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_fluxcage_side_provider;
    cfg.real_graphics_session = 1;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    explosions.entries[0].reserved0 = 1;
    explosions.entries[0].slotIndex = 0;
    explosions.entries[0].explosionType = C050_EXPLOSION_FLUXCAGE;
    explosions.entries[0].mapX = 2;
    explosions.entries[0].mapY = 3;
    explosions.entries[1] = explosions.entries[0];
    explosions.entries[1].slotIndex = 1;
    explosions.entries[1].mapX = 4;
    cfg.viewport_pixels = screen;
    s_test_fluxcage_mask_open = 1;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (i = 0; i < 4; ++i)
        after_four = after_four * UINT32_C(0xbb40e62d) + UINT32_C(11);
    for (i = 0; i < 320 * 200; ++i) {
        if (screen[i] == baseline[i]) continue;
        if (i % 320 < 33) ++left_changed;
        else if (i % 320 >= 191 && i % 320 < 224) ++right_changed;
        else ++outside_changed;
    }
    check_true("fluxcage.d0_left", left_changed > 0);
    check_true("fluxcage.d0_right", right_changed > 0);
    check_true("fluxcage.d0_clipped", outside_changed == 0);
    check_true("fluxcage.d0_four_rng_steps", random_state == after_four);
    s_test_fluxcage_mask_open = 0;
    random_state = UINT32_C(12345);
    memset(screen, 0x55, sizeof(screen));
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_true("fluxcage.d0_mask_blocks", memcmp(screen, baseline, sizeof(screen)) == 0);
    raw[3 * 7 + 3] |= 0x10; /* Foreground list requires interleaved drawing. */
    random_state = UINT32_C(12345);
    s_test_fluxcage_mask_open = 1;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_true("fluxcage.d0_foreground_deferred", random_state == UINT32_C(12345));
}

/* F0125/F0126 draw a floor pit before F0115's fluxcage field.
 * Exercise both native sides through the production frame renderer. */
static void test_native_d0_pit_fluxcage_fields(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    struct ExplosionList_Compat explosions;
    uint8_t raw[49], grid[49], screen[320 * 200], baseline[320 * 200];
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(&explosions, 0, sizeof(explosions));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.runtime_explosions = &explosions;
    cfg.graphic_provider_callback = test_fluxcage_side_provider;
    cfg.real_graphics_session = 1;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    s_test_fluxcage_mask_open = 1;
    for (int side = 0; side < 2; ++side) {
        const int x = side ? 4 : 2;
        uint32_t random_state = UINT32_C(12345), expected = random_state;
        int changed = 0;
        memset(raw, 0x20, sizeof(raw));
        memset(grid, 0x20, sizeof(grid));
        raw[3 * 7 + x] = 0x48; /* open pit, no things */
        grid[3 * 7 + x] = 0x48;
        memset(baseline, 0x55, sizeof(baseline));
        memset(screen, 0x55, sizeof(screen));
        cfg.field_random_state = &random_state;
        cfg.viewport_pixels = baseline;
        explosions.entries[0].reserved0 = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        raw[3 * 7 + x] |= 0x10;
        explosions.entries[0].reserved0 = 1;
        explosions.entries[0].slotIndex = 0;
        explosions.entries[0].explosionType = C050_EXPLOSION_FLUXCAGE;
        explosions.entries[0].mapX = x;
        explosions.entries[0].mapY = 3;
        cfg.viewport_pixels = screen;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        for (int i = 0; i < 2; ++i)
            expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
        for (int i = 0; i < 320 * 200; ++i)
            if (screen[i] != baseline[i] &&
                (side ? (i % 320 >= 191 && i % 320 < 224) : i % 320 < 33))
                ++changed;
        check_true(side ? "fluxcage.pit_right" : "fluxcage.pit_left", changed > 0);
        check_true(side ? "fluxcage.pit_right_rng" : "fluxcage.pit_left_rng",
                   random_state == expected);
    }
}

static int test_teleporter_field_provider(void *user, int index,
                                          const uint8_t **pixels,
                                          int *width, int *height)
{
    static uint8_t field[32 * 32];
    (void)user;
    if (index != 76 || !pixels || !width || !height) return 0;
    memset(field, 4, sizeof(field));
    *pixels = field;
    *width = *height = 32;
    return 1;
}

static int test_teleporter_foreground_object(
    void *user, const CSB_V1_ViewportRuntimeObjectSpriteBlit *blit,
    uint8_t *screen, int stride)
{
    (void)blit;
    ++*(int *)user;
    screen[60 * stride + 5] = 9;
    return 1;
}

static void test_native_d0c_teleporter_after_things(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[256] = {0}, grid[49], screen[320 * 200];
    uint32_t random_state = UINT32_C(12345), expected = random_state;
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    dungeon.level_offsets[0] = 100;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.square_first_thing_base = 180;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
    memset(raw + 100, 0x20, 49);
    raw[100 + 3 * 7 + 3] = 0xbc;
    write_fixture_u16(raw, 180, (uint16_t)(THING_TYPE_WEAPON << 10));
    write_fixture_u16(raw, 0, THING_ENDOFLIST);
    write_fixture_u16(raw, 2, 8);
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_teleporter_field_provider;
    cfg.object_sprite_drawer_source_bound = 1;
    cfg.object_sprite_drawer = test_teleporter_foreground_object;
    cfg.object_sprite_user = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (int i = 0; i < 2; ++i)
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
    check_int("teleporter.d0c_object_once", calls, 1);
    check_int("teleporter.d0c_field_after_object", screen[60 * 320 + 5], 4);
    check_true("teleporter.d0c_rng_once", random_state == expected);
    for (int flags = 0; flags < 3; ++flags) {
        raw[100 + 3 * 7 + 3] = (uint8_t)(0xb0 | (flags * 4));
        calls = 0;
        memset(screen, 0x55, sizeof(screen));
        random_state = UINT32_C(12345);
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("teleporter.d0c_hidden_object_preserved", screen[60 * 320 + 5], 9);
        check_true("teleporter.d0c_hidden_no_rng", random_state == UINT32_C(12345));
    }
}

typedef struct {
    int calls;
    int saw_side_field;
} TestFluxForegroundReceipt;

static int test_fluxcage_foreground_object(
    void *user, const CSB_V1_ViewportRuntimeObjectSpriteBlit *blit,
    uint8_t *screen, int stride)
{
    TestFluxForegroundReceipt *receipt = user;
    (void)blit;
    ++receipt->calls;
    receipt->saw_side_field = screen[60 * stride + 5] == 3;
    screen[60 * stride + 5] = 9;
    return 1;
}

static int test_fluxcage_foreground_projectile(
    void *user, const CSB_V1_ViewportRuntimeProjectileSpriteBlit *blit,
    uint8_t *screen, int stride)
{
    (void)blit;
    return test_fluxcage_foreground_object(user, NULL, screen, stride);
}

static int test_fluxcage_foreground_explosion(
    void *user, const CSB_V1_ViewportRuntimeExplosionSpriteBlit *blit,
    uint8_t *screen, int stride)
{
    (void)blit;
    return test_fluxcage_foreground_object(user, NULL, screen, stride);
}

static void test_native_d0_fluxcage_before_party_object(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    struct ExplosionList_Compat explosions;
    TestFluxForegroundReceipt receipt = {0};
    uint8_t raw[256] = {0}, grid[49], screen[320 * 200];
    uint32_t random_state = UINT32_C(12345);
    uint32_t expected = random_state;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(&explosions, 0, sizeof(explosions));
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    dungeon.level_offsets[0] = 100;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.square_first_thing_base = 180;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
    memset(raw + 100, 0x20, 49);
    raw[100 + 3 * 7 + 3] |= 0x10;
    write_fixture_u16(raw, 180, (uint16_t)(THING_TYPE_WEAPON << 10));
    write_fixture_u16(raw, 0, THING_ENDOFLIST);
    write_fixture_u16(raw, 2, 8);
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    explosions.entries[0].reserved0 = 1;
    explosions.entries[0].slotIndex = 0;
    explosions.entries[0].explosionType = C050_EXPLOSION_FLUXCAGE;
    explosions.entries[0].mapX = 2;
    explosions.entries[0].mapY = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.runtime_explosions = &explosions;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_fluxcage_side_provider;
    cfg.object_sprite_drawer_source_bound = 1;
    cfg.object_sprite_drawer = test_fluxcage_foreground_object;
    cfg.object_sprite_user = &receipt;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    s_test_fluxcage_mask_open = 1;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (int i = 0; i < 2; ++i)
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
    check_int("fluxcage.d0c_object_once", receipt.calls, 1);
    check_true("fluxcage.d0c_object_after_field", receipt.saw_side_field);
    check_int("fluxcage.d0c_object_preserved", screen[60 * 320 + 5], 9);
    check_true("fluxcage.d0c_field_rng_once", random_state == expected);

    /* F0115 draws D0C projectiles and ordinary explosions after the
     * completed D0L/R fields. Test each independently with the same
     * overlapping framebuffer pixel as the object case above. */
    {
        struct ProjectileList_Compat projectiles;
        memset(&projectiles, 0, sizeof(projectiles));
        memset(&receipt, 0, sizeof(receipt));
        memset(screen, 0x55, sizeof(screen));
        random_state = UINT32_C(12345);
        cfg.object_sprite_drawer = NULL;
        cfg.runtime_projectiles = &projectiles;
        cfg.projectile_sprite_drawer = test_fluxcage_foreground_projectile;
        cfg.projectile_sprite_user = &receipt;
        projectiles.entries[0].reserved3 = 1;
        projectiles.entries[0].slotIndex = 0;
        projectiles.entries[0].mapX = projectiles.entries[0].mapY = 3;
        projectiles.entries[0].cell = 0;
        projectiles.entries[0].projectileSubtype = PROJECTILE_SUBTYPE_LIGHTNING_BOLT;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("fluxcage.d0c_projectile_once", receipt.calls, 1);
        check_true("fluxcage.d0c_projectile_after_field", receipt.saw_side_field);
        check_int("fluxcage.d0c_projectile_preserved", screen[60 * 320 + 5], 9);

        memset(&receipt, 0, sizeof(receipt));
        memset(screen, 0x55, sizeof(screen));
        random_state = UINT32_C(12345);
        cfg.runtime_projectiles = NULL;
        explosions.entries[1].reserved0 = 1;
        explosions.entries[1].slotIndex = 1;
        explosions.entries[1].mapX = explosions.entries[1].mapY = 3;
        explosions.entries[1].cell = EXPLOSION_CELL_CENTERED;
        explosions.entries[1].explosionType = C040_EXPLOSION_SMOKE;
        explosions.entries[1].attack = 96;
        cfg.explosion_sprite_drawer = test_fluxcage_foreground_explosion;
        cfg.explosion_sprite_user = &receipt;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("fluxcage.d0c_explosion_once", receipt.calls, 1);
        check_true("fluxcage.d0c_explosion_after_field", receipt.saw_side_field);
        check_int("fluxcage.d0c_explosion_preserved", screen[60 * 320 + 5], 9);
    }
}

typedef struct {
    int indices[8];
    int count;
} TestSideFluxFieldOrder;

static int test_side_flux_field_provider(void *user, int index,
                                         const uint8_t **pixels,
                                         int *width, int *height)
{
    TestSideFluxFieldOrder *order = user;
    static uint8_t teleporter[32 * 32], flux[32 * 32], mask[128 * 128];
    if (!pixels || !width || !height || !order ||
        (index != 76 && index != 77 && index != 75)) return 0;
    if (order->count < 8) order->indices[order->count++] = index;
    memset(teleporter, 4, sizeof(teleporter));
    memset(flux, 3, sizeof(flux));
    memset(mask, 15, sizeof(mask));
    *pixels = index == 76 ? teleporter : index == 77 ? flux : mask;
    *width = *height = index == 75 ? 128 : 32;
    return 1;
}

static void test_native_d0r_flux_before_party_teleporter(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    struct ExplosionList_Compat explosions;
    TestSideFluxFieldOrder order = {{0}, 0};
    uint8_t raw[49], grid[49], screen[320 * 200];
    uint32_t random_state = UINT32_C(12345), expected = random_state;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(&explosions, 0, sizeof(explosions));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    raw[3 * 7 + 3] = 0xac;
    raw[4 * 7 + 3] = 0x30;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    explosions.entries[0].reserved0 = 1;
    explosions.entries[0].slotIndex = 0;
    explosions.entries[0].explosionType = C050_EXPLOSION_FLUXCAGE;
    explosions.entries[0].mapX = 4;
    explosions.entries[0].mapY = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.runtime_explosions = &explosions;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_side_flux_field_provider;
    cfg.graphic_provider_user_data = &order;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (int i = 0; i < 4; ++i)
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
    check_int("fluxcage.d0r_then_teleporter_assets", order.count, 3);
    check_int("fluxcage.d0r_asset", order.indices[0], 77);
    check_int("fluxcage.d0r_mask", order.indices[1], 75);
    check_int("fluxcage.party_teleporter_asset", order.indices[2], 76);
    check_int("fluxcage.party_teleporter_over_field", screen[60 * 320 + 205], 4);
    check_true("fluxcage.d0r_then_teleporter_rng", random_state == expected);
}

static int test_side_teleporter_provider(void *user, int index,
                                         const uint8_t **pixels,
                                         int *width, int *height)
{
    static uint8_t field[32 * 32], mask[128 * 128];
    (void)user;
    if (!pixels || !width || !height || (index != 76 && index != 73 && index != 75))
        return 0;
    memset(field, 4, sizeof(field));
    memset(mask, 15, sizeof(mask));
    *pixels = index == 76 ? field : mask;
    *width = *height = index == 76 ? 32 : 128;
    return 1;
}

static int test_ceiling_pit_graphic(void *user, int index,
                                    const uint8_t **pixels, int *width, int *height)
{
    static uint8_t bitmap[170 * 4];
    (void)user;
    if (index != 69) return 0;
    memset(bitmap, 7, sizeof(bitmap));
    bitmap[1] = 10;
    *pixels = bitmap;
    *width = 170;
    *height = 4;
    return 1;
}

static int test_ceiling_pit_geometry(void *user, int graphic, int zone,
                                     int width, int height, int *x, int *y)
{
    int *calls = user;
    if (graphic != 69 || zone != 871 || width != 170 || height != 4) return 0;
    ++*calls;
    *x = 27;
    *y = 0;
    return 1;
}

static int test_side_ceiling_graphic(void *user, int index,
                                     const uint8_t **pixels, int *width, int *height)
{
    static uint8_t bitmap[16 * 4];
    (void)user;
    if (index != 68) return 0;
    memset(bitmap, 10, sizeof(bitmap));
    bitmap[0] = 5;
    bitmap[15] = 6;
    *pixels = bitmap;
    *width = 16;
    *height = 4;
    return 1;
}

static int test_side_ceiling_geometry(void *user, int graphic, int zone,
                                      int width, int height, int *x, int *y)
{
    int *calls = user;
    if (graphic != 68 || width != 16 || height != 4 ||
        (zone != 870 && zone != 872)) return 0;
    *calls |= zone == 870 ? 1 : 2;
    *x = zone == 870 ? 0 : 208;
    *y = 0;
    return 1;
}

static int test_d1c_ceiling_graphic(void *user, int index,
                                   const uint8_t **pixels, int *width, int *height)
{
    static uint8_t bitmap[140 * 9];
    (void)user;
    if (index != 67) return 0;
    memset(bitmap, 7, sizeof(bitmap));
    bitmap[1] = 10;
    *pixels = bitmap;
    *width = 140;
    *height = 9;
    return 1;
}

static int test_d1c_ceiling_geometry(void *user, int graphic, int zone,
                                      int width, int height, int *x, int *y)
{
    int *calls = user;
    if (graphic != 67 || zone != 868 || width != 140 || height != 9) return 0;
    ++*calls;
    *x = 42;
    *y = 8;
    return 1;
}

static int test_d2_side_ceiling_graphic(void *user, int index,
                                        const uint8_t **pixels, int *width, int *height)
{
    static uint8_t bitmap[70 * 5];
    (void)user;
    if (index != 64) return 0;
    memset(bitmap, 10, sizeof(bitmap));
    bitmap[0] = 5;
    bitmap[69] = 6;
    *pixels = bitmap;
    *width = 70;
    *height = 5;
    return 1;
}

static int test_d2_side_ceiling_geometry(void *user, int graphic, int zone,
                                         int width, int height, int *x, int *y)
{
    int *calls = user;
    if (graphic != 64 || width != 70 || height != 5 ||
        (zone != 864 && zone != 866)) return 0;
    *calls |= zone == 864 ? 1 : 2;
    *x = zone == 864 ? 0 : 154;
    *y = 19;
    return 1;
}

static int test_d2_side_ceiling_field_graphic(void *user, int index,
    const uint8_t **pixels, int *width, int *height)
{
    if (index == 64) return test_d2_side_ceiling_graphic(user, index, pixels, width, height);
    return test_side_teleporter_provider(user, index, pixels, width, height);
}

static void test_native_d2_side_ceiling_and_field(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[98], grid[49], aspects[49], screen[320 * 200];
    uint32_t random_state, expected;
    int calls;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(grid, 0x20, sizeof(grid));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_d2_side_ceiling_field_graphic;
    cfg.floor_pit_geometry_callback = test_d2_side_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    for (int side = 0; side < 2; ++side) {
        int col = side ? 4 : 2;
        memset(raw, 0x20, sizeof(raw));
        memset(aspects, 1, sizeof(aspects));
        memset(screen, 0x55, sizeof(screen));
        raw[col * 7 + 1] = 0xac;
        raw[49 + col * 7 + 1] = 0x48;
        aspects[1 * 7 + col] = 5;
        random_state = expected = UINT32_C(12345);
        calls = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        for (int i = 0; i < 2; ++i)
            expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
        check_int("ceiling.d2_side_field.geometry", calls, side ? 2 : 1);
        check_int("ceiling.d2_side_field.overlap", screen[19 * 320 + (side ? 223 : 0)], 4);
        check_int("ceiling.d2_side_field.pixel", screen[30 * 320 + (side ? 190 : 20)], 4);
        check_true("ceiling.d2_side_field.rng", random_state == expected);
    }
}

static void test_native_d2_paired_fields_ceiling(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[98], grid[49], aspects[49], screen[320 * 200];
    uint32_t random_state, expected;
    int calls;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(grid, 0x20, sizeof(grid));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_d2_side_ceiling_field_graphic;
    cfg.floor_pit_geometry_callback = test_d2_side_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    for (int side = 0; side < 2; ++side) {
        int col = side ? 4 : 2;
        memset(raw, 0x20, sizeof(raw));
        memset(aspects, 1, sizeof(aspects));
        memset(screen, 0x55, sizeof(screen));
        raw[2 * 7 + 1] = raw[4 * 7 + 1] = 0xac;
        raw[49 + col * 7 + 1] = 0x48;
        aspects[1 * 7 + 2] = aspects[1 * 7 + 4] = 5;
        random_state = expected = UINT32_C(12345);
        calls = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        for (int i = 0; i < 4; ++i)
            expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
        check_int("ceiling.d2_paired_fields.geometry", calls, side ? 2 : 1);
        check_int("ceiling.d2_paired_fields.overlap", screen[19 * 320 + (side ? 223 : 0)], 4);
        check_int("ceiling.d2_paired_fields.pixel", screen[30 * 320 + (side ? 190 : 20)], 4);
        check_int("ceiling.d2_paired_fields.left", screen[30 * 320 + 20], 4);
        check_int("ceiling.d2_paired_fields.right", screen[30 * 320 + 190], 4);
        check_true("ceiling.d2_paired_fields.rng", random_state == expected);
    }
}

static void test_native_d2_paired_fields_two_ceilings(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[98], grid[49], aspects[49], screen[320 * 200];
    uint32_t random_state, expected;
    int calls;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(grid, 0x20, sizeof(grid));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_d2_side_ceiling_field_graphic;
    cfg.floor_pit_geometry_callback = test_d2_side_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    memset(raw, 0x20, sizeof(raw));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    raw[2 * 7 + 1] = raw[4 * 7 + 1] = 0xac;
    raw[49 + 2 * 7 + 1] = raw[49 + 4 * 7 + 1] = 0x48;
    aspects[1 * 7 + 2] = aspects[1 * 7 + 4] = 5;
    random_state = expected = UINT32_C(12345);
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (int i = 0; i < 4; ++i)
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
    check_int("ceiling.d2_paired_ceilings.geometry", calls, 3);
    check_int("ceiling.d2_paired_ceilings.left_overlap", screen[19 * 320], 4);
    check_int("ceiling.d2_paired_ceilings.right_overlap", screen[19 * 320 + 223], 4);
    check_int("ceiling.d2_paired_ceilings.left", screen[30 * 320 + 20], 4);
    check_int("ceiling.d2_paired_ceilings.right", screen[30 * 320 + 190], 4);
    check_true("ceiling.d2_paired_ceilings.rng", random_state == expected);
}

static void test_native_d2_side_ceiling_pits(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[98], grid[49], screen[320 * 200];
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d2_side_ceiling_graphic;
    cfg.floor_pit_geometry_callback = test_d2_side_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    raw[49 + 2 * 7 + 1] = raw[49 + 4 * 7 + 1] = 0x48;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d2_sides.geometry", calls, 3);
    check_int("ceiling.d2_left.first", screen[19 * 320], 5);
    check_int("ceiling.d2_left.last", screen[19 * 320 + 69], 6);
    check_int("ceiling.d2_right.first_flipped", screen[19 * 320 + 154], 6);
    check_int("ceiling.d2_right.last_flipped", screen[19 * 320 + 223], 5);
    {
        const uint8_t corridors[] = {0x40, 0x48, 0x4c, 0xc4, 0xa8, 0xa0};
        for (size_t i = 0; i < sizeof(corridors); ++i) {
            raw[2 * 7 + 1] = raw[4 * 7 + 1] = corridors[i];
            calls = 0;
            csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
            check_int("ceiling.d2_sides.normalized", calls, 3);
            check_int("ceiling.d2_sides.normalized_left", screen[19 * 320], 5);
            check_int("ceiling.d2_sides.normalized_right", screen[19 * 320 + 154], 6);
        }
        raw[2 * 7 + 1] = 0xc0;
        raw[4 * 7 + 1] = 0xac;
        calls = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("ceiling.d2_sides.visible_field_keeps_other_squares", calls, 2);
        raw[4 * 7 + 1] = 0x20;
    }
    /* F0119/F0120 both route front and side stairs through F0112. */
    for (int orientation = 0; orientation <= 1; ++orientation) {
        raw[2 * 7 + 1] = raw[4 * 7 + 1] =
            (uint8_t)(0x60 | (orientation << 3));
        calls = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("ceiling.d2_side_stairs.include_both", calls, 3);
    }
    raw[2 * 7 + 1] = 0x00;
    raw[4 * 7 + 1] = 0x20;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d2_wall_keeps_other_squares", calls, 2);
}

static int test_d1_side_ceiling_graphic(void *user, int index,
                                        const uint8_t **pixels, int *width, int *height)
{
    static uint8_t bitmap[52 * 9];
    (void)user;
    if (index != 66) return 0;
    memset(bitmap, 10, sizeof(bitmap));
    bitmap[0] = 5;
    bitmap[51] = 6;
    *pixels = bitmap;
    *width = 52;
    *height = 9;
    return 1;
}

static int test_d1_side_ceiling_geometry(void *user, int graphic, int zone,
                                         int width, int height, int *x, int *y)
{
    int *calls = user;
    if (graphic != 66 || width != 52 || height != 9 ||
        (zone != 867 && zone != 869)) return 0;
    *calls |= zone == 867 ? 1 : 2;
    *x = zone == 867 ? 0 : 172;
    *y = 8;
    return 1;
}

static int test_amiga_background_graphic(void *user, int graphic,
    const uint8_t **pixels, int *width, int *height)
{
    static uint8_t floor[224 * 70], ceiling[224 * 29];
    uint8_t *bitmap;
    (void)user;
    if (graphic != -1 && graphic != -2) return 0;
    *width = 224;
    *height = graphic == -1 ? 70 : 29;
    bitmap = graphic == -1 ? floor : ceiling;
    *pixels = bitmap;
    memset(bitmap, 3, (size_t)*width * (size_t)*height);
    for (int y = 0; y < *height; ++y) {
        bitmap[y * 224] = 5;
        bitmap[y * 224 + 223] = 6;
    }
    return 1;
}

static int test_fmtowns_background_graphic(void *user, int graphic,
    const uint8_t **pixels, int *width, int *height)
{
    static uint8_t floor[224 * 97], ceiling[224 * 39];
    uint8_t *bitmap;
    (void)user;
    if (graphic != -1 && graphic != -2) return 0;
    *width = 224;
    *height = graphic == -1 ? 97 : 39;
    bitmap = graphic == -1 ? floor : ceiling;
    memset(bitmap, 3, (size_t)*width * (size_t)*height);
    for (int y = 0; y < *height; ++y) {
        bitmap[y * 224] = 5;
        bitmap[y * 224 + 223] = 6;
    }
    *pixels = bitmap;
    return 1;
}

static void test_native_fmtowns_background_parity(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    uint8_t grid[64], screen[320 * 200];
    memset(&runtime, 0, sizeof(runtime));
    memset(grid, 0x20, sizeof(grid));
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_fmtowns_background_graphic;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 8, 8);
    for (int variant = 0; variant < 2; ++variant) {
        runtime.variant_id = variant ? CSB_V1_VARIANT_FMTOWNS_JA :
                                       CSB_V1_VARIANT_FMTOWNS_EN;
        for (int parity = 0; parity < 2; ++parity) {
            memset(screen, 0x55, sizeof(screen));
            csb_v1_viewport_render_frame(&cfg, 0, 3 + parity, 3);
            check_int("background.f31.ceiling_left", screen[0], parity ? 6 : 5);
            check_int("background.f31.ceiling_right", screen[223], parity ? 5 : 6);
            check_int("background.f31.floor_left", screen[135 * 320], parity ? 6 : 5);
            check_int("background.f31.floor_right", screen[135 * 320 + 223], parity ? 5 : 6);
        }
    }
}

static int test_fmtowns_entrance_graphic(void *user_data, int graphic_index,
    const uint8_t **pixels, int *width, int *height)
{
    static uint8_t bitmap[224 * 136];
    (void)user_data;
    for (int i = 0; i < 224 * 136; ++i)
        bitmap[i] = (uint8_t)(1 + ((unsigned int)graphic_index + (unsigned int)i) % 15u);
    *pixels = bitmap;
    *width = 224;
    *height = 136;
    return 1;
}

/* ENTRANCE.C F0797 draws a corridor of its own, before any game is loaded.
 * It needs the wall places of the FM Towns edition all the same. */
static void test_fmtowns_entrance_geometry(void)
{
    static uint8_t screen[3][320 * 200];
    uint8_t grid[25] = {0};
    CSB_V1_RuntimeProfile runtime;
    memset(&runtime, 0, sizeof(runtime));
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    for (int y = 0; y < 5; ++y) grid[y * 5 + 2] = 0x20;
    grid[2 * 5 + 1] = 0x20;
    for (int i = 0; i < 3; ++i) {
        CSB_V1_ViewportConfig cfg;
        memset(screen[i], 0x55, sizeof(screen[i]));
        csb_v1_viewport_init(&cfg);
        cfg.viewport_pixels = screen[i];
        cfg.viewport_stride = 320;
        if (i == 0) cfg.runtime_profile = &runtime;
        cfg.fmtowns_geometry = i == 1;
        cfg.graphic_provider_callback = test_fmtowns_entrance_graphic;
        csb_v1_viewport_set_dungeon_grid(&cfg, grid, 5, 5);
        csb_v1_viewport_render_frame(&cfg, 2, 2, 0);
    }
    check_int("entrance.f31.same_as_runtime",
              memcmp(screen[0], screen[1], sizeof(screen[0])), 0);
    check_int("entrance.f31.not_pc",
              memcmp(screen[0], screen[2], sizeof(screen[0])) != 0, 1);
}

static void test_native_amiga_background_parity(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    uint8_t grid[64], screen[320 * 200];
    memset(&runtime, 0, sizeof(runtime));
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    runtime.variant_id = CSB_V1_VARIANT_AMIGA35_EN;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_amiga_background_graphic;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 8, 8);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("background.amiga.even_ceiling_left", screen[0], 6);
    check_int("background.amiga.even_floor_left", screen[135 * 320], 5);
    csb_v1_viewport_render_frame(&cfg, 0, 4, 3);
    check_int("background.amiga.odd_ceiling_left", screen[0], 5);
    check_int("background.amiga.odd_floor_left", screen[135 * 320], 6);
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("background.f31.even_ceiling", screen[0], 5);
    csb_v1_viewport_render_frame(&cfg, 0, 4, 3);
    check_int("background.f31.odd_floor", screen[135 * 320], 6);
}

static void test_native_d1_side_ceiling_pits(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[98], grid[49], screen[320 * 200];
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d1_side_ceiling_graphic;
    cfg.floor_pit_geometry_callback = test_d1_side_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    raw[49 + 2 * 7 + 2] = raw[49 + 4 * 7 + 2] = 0x48;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d1_sides.geometry", calls, 3);
    check_int("ceiling.d1_left.first", screen[8 * 320], 5);
    check_int("ceiling.d1_left.last", screen[8 * 320 + 51], 6);
    check_int("ceiling.d1_right.first_flipped", screen[8 * 320 + 172], 6);
    check_int("ceiling.d1_right.last_flipped", screen[8 * 320 + 223], 5);
    {
        const uint8_t corridors[] = {0x40, 0x48, 0x4c, 0xc4, 0xa8, 0xa0};
        for (size_t i = 0; i < sizeof(corridors); ++i) {
            raw[2 * 7 + 2] = raw[4 * 7 + 2] = corridors[i];
            calls = 0;
            csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
            check_int("ceiling.d1_sides.pit_or_corridor", calls, 3);
            check_int("ceiling.d1_sides.pit_or_corridor_left", screen[8 * 320], 5);
            check_int("ceiling.d1_sides.pit_or_corridor_right", screen[8 * 320 + 172], 6);
        }
        raw[2 * 7 + 2] = 0xc0;
        raw[4 * 7 + 2] = 0xac;
        calls = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("ceiling.d1_sides.visible_field_keeps_other_squares", calls, 2);
        raw[4 * 7 + 2] = 0x20;
    }
    /* F0122/F0123 fall through from side stairs to the side-door
     * label, which calls F0112 before F0115. Both stair axes reach it. */
    for (int orientation = 0; orientation <= 1; ++orientation) {
        raw[2 * 7 + 2] = raw[4 * 7 + 2] =
            (uint8_t)(0x60 | (orientation << 3));
        calls = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("ceiling.d1_side_stairs.include_both", calls, 3);
    }
    raw[4 * 7 + 2] = 0x20;
    raw[2 * 7 + 2] = 0x00;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d1_wall_keeps_other_squares", calls, 2);
}

static int test_d2c_ceiling_graphic(void *user, int index,
                                   const uint8_t **pixels, int *width, int *height)
{
    static uint8_t bitmap[90 * 5];
    (void)user;
    if (index != 65) return 0;
    memset(bitmap, 7, sizeof(bitmap));
    bitmap[1] = 10;
    *pixels = bitmap;
    *width = 90;
    *height = 5;
    return 1;
}

static int test_d2c_ceiling_geometry(void *user, int graphic, int zone,
                                      int width, int height, int *x, int *y)
{
    int *calls = user;
    if (graphic != 65 || zone != 865 || width != 90 || height != 5) return 0;
    ++*calls;
    *x = 67;
    *y = 19;
    return 1;
}

static int test_layered_ceiling_graphic(void *user, int index,
    const uint8_t **pixels, int *width, int *height)
{
    static const uint8_t distant[] = {7};
    static const uint8_t near[] = {9};
    (void)user;
    if (index != 65 && index != 67) return 0;
    *pixels = index == 65 ? distant : near;
    *width = *height = 1;
    return 1;
}

static int test_layered_ceiling_geometry(void *user, int graphic, int zone,
    int width, int height, int *x, int *y)
{
    int *sequence = user;
    if (width != 1 || height != 1 ||
        !((graphic == 65 && zone == 865) || (graphic == 67 && zone == 868)))
        return 0;
    *sequence = *sequence * 100 + graphic;
    *x = 67;
    *y = 19;
    return 1;
}

static void test_fmtowns_ceiling_square_order_without_inline_things(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[98], grid[49], screen[320 * 200];
    int sequence = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    /* Open pits on the upper map expose the D2C and D1C ceilings. */
    raw[49 + 3 * 7 + 1] = raw[49 + 3 * 7 + 2] = 0x48;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_layered_ceiling_graphic;
    cfg.floor_pit_geometry_callback = test_layered_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &sequence;
    /* Disable the separate inline thing pass without changing geometry. */
    cfg.runtime_overlay_source_required = 1;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.f31.square_order", sequence, 6567);
    check_int("ceiling.f31.near_over_distant", screen[19 * 320 + 67], 9);
}


static int test_d2c_ceiling_field_graphic(void *user, int index,
    const uint8_t **pixels, int *width, int *height)
{
    if (index == 65) return test_d2c_ceiling_graphic(user, index, pixels, width, height);
    return test_teleporter_field_provider(user, index, pixels, width, height);
}

static void test_native_d2c_ceiling_and_field(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[98], grid[49], aspects[49], screen[320 * 200];
    uint32_t random_state = UINT32_C(12345), expected = random_state;
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    raw[3 * 7 + 1] = 0xac;
    raw[49 + 3 * 7 + 1] = 0x48;
    aspects[1 * 7 + 3] = 5;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_d2c_ceiling_field_graphic;
    cfg.floor_pit_geometry_callback = test_d2c_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (int i = 0; i < 2; ++i)
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
    check_int("ceiling.d2c_field.geometry", calls, 1);
    check_int("ceiling.d2c_field.overlap", screen[19 * 320 + 100], 4);
    check_true("ceiling.d2c_field.rng", random_state == expected);
}

static void test_native_d2c_ceiling_pit(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[98], grid[49], screen[320 * 200];
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d2c_ceiling_graphic;
    cfg.floor_pit_geometry_callback = test_d2c_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    raw[49 + 3 * 7 + 1] = 0x48;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d2c.geometry", calls, 1);
    check_int("ceiling.d2c.pixel", screen[19 * 320 + 67], 7);
    check_true("ceiling.d2c.transparent", screen[19 * 320 + 68] != 10);
    raw[49 + 3 * 7 + 1] = 0x40;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d2c.closed", calls, 1);
    raw[49 + 3 * 7 + 1] = 0x48;
    {
        const uint8_t corridors[] = {0x40, 0x48, 0x4c, 0xc4, 0xa8, 0xa0};
        for (size_t i = 0; i < sizeof(corridors); ++i) {
            raw[3 * 7 + 1] = corridors[i];
            calls = 0;
            csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
            check_int("ceiling.d2c.normalized", calls, 1);
            check_int("ceiling.d2c.normalized_pixel", screen[19 * 320 + 67], 7);
        }
        raw[3 * 7 + 1] = 0xc0;
        calls = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("ceiling.d2c.closed_fakewall", calls, 0);
        raw[3 * 7 + 1] = 0xac;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("ceiling.d2c.visible_field_has_ceiling", calls, 1);
        raw[3 * 7 + 1] = 0x20;
        calls = 1;
    }
    /* F0121 jumps from STAIRS_FRONT to the F0112 tail.
     * STAIRS_SIDE and DOOR_FRONT do not reach that tail. */
    for (int dir = 0; dir < 4; ++dir) {
        static const int dx[4] = {0, 1, 0, -1};
        static const int dy[4] = {-1, 0, 1, 0};
        int target = (3 + 2 * dx[dir]) * 7 + 3 + 2 * dy[dir];
        memset(raw, 0x20, 49);
        memset(raw + 49, 0x20, 49);
        raw[49 + target] = 0x48;
        runtime.party_dir = dir;
        raw[target] = (uint8_t)(0x60 | (((dir & 1) ^ 1) << 3));
        calls = 0;
        csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
        check_int("ceiling.d2c.front_stairs_geometry", calls, 1);
        check_int("ceiling.d2c.front_stairs_pixel", screen[19 * 320 + 67], 7);
        raw[target] = (uint8_t)(0x60 | ((dir & 1) << 3));
        calls = 0;
        csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
        check_int("ceiling.d2c.side_stairs_excluded", calls, 0);
        raw[target] = (uint8_t)(0x80 | (((dir & 1) ^ 1) << 3));
        calls = 0;
        csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
        check_int("ceiling.d2c.front_door_excluded", calls, 0);
    }
    runtime.party_dir = 0;
    memset(raw, 0x20, 49);
    memset(raw + 49, 0x20, 49);
    raw[49 + 3 * 7 + 1] = 0x48;
    raw[3 * 7 + 3] |= 0x10;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d2c.foreground_keeps_ceiling", calls, 1);
}


static int test_d3c_floor_ordinal(void *user, int forward, int side)
{
    (void)user;
    return forward == 3 && side == 0 ? 1 : 0;
}

static int test_d3c_floor_graphic(void *user, int index,
                                  const uint8_t **pixels, int *width, int *height)
{
    static const uint8_t bitmap[2] = {7, 10};
    (void)user;
    if (index != 386) return 0;
    *pixels = bitmap;
    *width = 2;
    *height = 1;
    return 1;
}

static int test_d3c_floor_geometry(void *user, int graphic, int zone,
                                   int width, int height, int *x, int *y)
{
    int *calls = user;
    if (graphic != 386 || zone != 1503 || width != 2 || height != 1) return 0;
    ++*calls;
    *x = 42;
    *y = 120;
    return 1;
}

static int test_d2c_floor_ordinal(void *user, int forward, int side)
{
    (void)user;
    return forward == 2 && side == 0 ? 1 : 0;
}

static int test_d2c_floor_graphic(void *user, int index,
                                  const uint8_t **pixels, int *width, int *height)
{
    static const uint8_t bitmap[2] = {7, 10};
    (void)user;
    if (index != 388) return 0;
    *pixels = bitmap;
    *width = 2;
    *height = 1;
    return 1;
}

static int test_d2c_floor_geometry(void *user, int graphic, int zone,
                                   int width, int height, int *x, int *y)
{
    int *calls = user;
    if (graphic != 388 || zone != 1506 || width != 2 || height != 1) return 0;
    ++*calls;
    *x = 42;
    *y = 120;
    return 1;
}

static int test_d1c_floor_ordinal(void *user, int forward, int side)
{
    (void)user;
    return forward == 1 && side == 0 ? 1 : 0;
}

static int test_d1c_floor_graphic(void *user, int index,
                                  const uint8_t **pixels, int *width, int *height)
{
    static const uint8_t bitmap[2] = {7, 10};
    (void)user;
    if (index != 390) return 0;
    *pixels = bitmap;
    *width = 2;
    *height = 1;
    return 1;
}

static int test_d1c_floor_geometry(void *user, int graphic, int zone,
                                   int width, int height, int *x, int *y)
{
    int *calls = user;
    if (graphic != 390 || zone != 1509 || width != 2 || height != 1) return 0;
    ++*calls;
    *x = 42;
    *y = 120;
    return 1;
}

static int test_d2_side_floor_ordinal(void *user, int forward, int side)
{
    (void)user;
    return forward == 2 && (side == -1 || side == 1) ? 1 : 0;
}

static int test_d2_side_floor_graphic(void *user, int index,
                                       const uint8_t **pixels, int *width, int *height)
{
    static const uint8_t bitmap[2] = {7, 9};
    (void)user;
    if (index != 387) return 0;
    *pixels = bitmap;
    *width = 2;
    *height = 1;
    return 1;
}

static int test_d2_side_floor_geometry(void *user, int graphic, int zone,
                                       int width, int height, int *x, int *y)
{
    int *calls = user;
    if (graphic != 387 || (zone != 1505 && zone != 1507) ||
        width != 2 || height != 1) return 0;
    ++*calls;
    *x = zone == 1505 ? 42 : 52;
    *y = 120;
    return 1;
}

static void test_native_d2_side_door_floor_ornament(void)
{
    CSB_V1_ViewportConfig cfg;
    uint8_t grid[49], aspects[49], screen[320 * 200], indices[1] = {0};
    int calls = 0;
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    grid[1 * 7 + 2] = grid[1 * 7 + 4] = 0x88;
    aspects[1 * 7 + 2] = aspects[1 * 7 + 4] = 17;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.graphic_provider_callback = test_d2_side_floor_graphic;
    cfg.floor_ornament_geometry_callback = test_d2_side_floor_geometry;
    cfg.floor_ornament_geometry_user_data = &calls;
    cfg.floor_ornament_ordinal_callback = test_d2_side_floor_ordinal;
    cfg.floor_ornament_index_table = indices;
    cfg.floor_ornament_index_table_count = 1;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("floor.d1side.door.geometry", calls, 2);
    check_int("floor.d1side.left.pixel", screen[120 * 320 + 42], 7);
    check_int("floor.d1side.right.flipped_pixel", screen[120 * 320 + 52], 9);
    aspects[1 * 7 + 2] = aspects[1 * 7 + 4] = 0;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("floor.d1side.wall.no_floor", calls, 0);
}

static int test_d1_side_floor_ordinal(void *user, int forward, int side)
{
    (void)user;
    return forward == 1 && (side == -1 || side == 1) ? 1 : 0;
}

static int test_d1_side_floor_graphic(void *user, int index,
                                       const uint8_t **pixels, int *width, int *height)
{
    static const uint8_t bitmap[2] = {7, 9};
    (void)user;
    if (index != 389) return 0;
    *pixels = bitmap;
    *width = 2;
    *height = 1;
    return 1;
}

static int test_d1_side_floor_geometry(void *user, int graphic, int zone,
                                       int width, int height, int *x, int *y)
{
    int *calls = user;
    if (graphic != 389 || (zone != 1508 && zone != 1510) ||
        width != 2 || height != 1) return 0;
    ++*calls;
    *x = zone == 1508 ? 42 : 52;
    *y = 120;
    return 1;
}

static void test_native_d1_side_door_floor_ornament(void)
{
    CSB_V1_ViewportConfig cfg;
    uint8_t grid[49], aspects[49], screen[320 * 200], indices[1] = {0};
    int calls = 0;
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    grid[2 * 7 + 2] = grid[2 * 7 + 4] = 0x88;
    aspects[2 * 7 + 2] = aspects[2 * 7 + 4] = 17;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.graphic_provider_callback = test_d1_side_floor_graphic;
    cfg.floor_ornament_geometry_callback = test_d1_side_floor_geometry;
    cfg.floor_ornament_geometry_user_data = &calls;
    cfg.floor_ornament_ordinal_callback = test_d1_side_floor_ordinal;
    cfg.floor_ornament_index_table = indices;
    cfg.floor_ornament_index_table_count = 1;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("floor.d1side.door.geometry", calls, 2);
    check_int("floor.d1side.left.pixel", screen[120 * 320 + 42], 7);
    check_int("floor.d1side.right.flipped_pixel", screen[120 * 320 + 52], 9);
    aspects[2 * 7 + 2] = aspects[2 * 7 + 4] = 0;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("floor.d1side.wall.no_floor", calls, 0);
}

static void test_shared_door_floor_csb_gate(void)
{
    DM1_Viewport3DState vp;
    uint8_t grid[49], aspects[49], screen[320 * 200];
    int calls = 0;
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    grid[2 * 7 + 3] = 0x88;
    aspects[2 * 7 + 3] = 17;
    dm1_viewport_3d_init(&vp, screen, 320);
    vp.dungeon_grid = grid;
    vp.dungeon_aspect_grid = aspects;
    vp.dungeon_width = vp.dungeon_height = 7;
    vp.graphic_provider_callback = test_d1c_floor_graphic;
    vp.floor_ornament_geometry_callback = test_d1c_floor_geometry;
    vp.floor_ornament_geometry_user_data = &calls;
    vp.floor_ornament_indices[9] = 390;
    dm1_viewport_3d_draw_frame(&vp, 0, 3, 3);
    check_int("floor.shared.dm1.door.no_csb_geometry", calls, 0);
    vp.csb_native_door_floor_ornaments = true;
    dm1_viewport_3d_draw_frame(&vp, 0, 3, 3);
    check_int("floor.shared.csb.door.geometry", calls, 1);
}

static void test_native_d3c_door_floor_ornament(void)
{
    CSB_V1_ViewportConfig cfg;
    uint8_t grid[49], aspects[49], screen[320 * 200], indices[1] = {0};
    int calls = 0;
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    grid[0 * 7 + 3] = 0x88;
    aspects[0 * 7 + 3] = 17; /* C17 door front */
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.graphic_provider_callback = test_d3c_floor_graphic;
    cfg.floor_ornament_geometry_callback = test_d3c_floor_geometry;
    cfg.floor_ornament_geometry_user_data = &calls;
    cfg.floor_ornament_ordinal_callback = test_d3c_floor_ordinal;
    cfg.floor_ornament_index_table = indices;
    cfg.floor_ornament_index_table_count = 1;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("floor.d3c.door.geometry", calls, 1);
    check_int("floor.d3c.door.pixel", screen[120 * 320 + 42], 7);
    aspects[0 * 7 + 3] = 1;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("floor.d3c.corridor.geometry", calls, 1);
    aspects[0 * 7 + 3] = 0;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("floor.d3c.wall.no_floor", calls, 0);
}

static void test_native_d2c_door_floor_ornament(void)
{
    CSB_V1_ViewportConfig cfg;
    uint8_t grid[49], aspects[49], screen[320 * 200], indices[1] = {0};
    int calls = 0;
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    grid[1 * 7 + 3] = 0x88;
    aspects[1 * 7 + 3] = 17; /* C17 door front */
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.graphic_provider_callback = test_d2c_floor_graphic;
    cfg.floor_ornament_geometry_callback = test_d2c_floor_geometry;
    cfg.floor_ornament_geometry_user_data = &calls;
    cfg.floor_ornament_ordinal_callback = test_d2c_floor_ordinal;
    cfg.floor_ornament_index_table = indices;
    cfg.floor_ornament_index_table_count = 1;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("floor.d2c.door.geometry", calls, 1);
    check_int("floor.d2c.door.pixel", screen[120 * 320 + 42], 7);
    aspects[1 * 7 + 3] = 1;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("floor.d2c.corridor.geometry", calls, 1);
    aspects[1 * 7 + 3] = 0;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("floor.d2c.wall.no_floor", calls, 0);
}

static void test_native_d1c_door_floor_ornament(void)
{
    CSB_V1_ViewportConfig cfg;
    uint8_t grid[49], aspects[49], screen[320 * 200], indices[1] = {0};
    int calls = 0;
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    grid[2 * 7 + 3] = 0x88;
    aspects[2 * 7 + 3] = 17; /* C17 door front */
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.graphic_provider_callback = test_d1c_floor_graphic;
    cfg.floor_ornament_geometry_callback = test_d1c_floor_geometry;
    cfg.floor_ornament_geometry_user_data = &calls;
    cfg.floor_ornament_ordinal_callback = test_d1c_floor_ordinal;
    cfg.floor_ornament_index_table = indices;
    cfg.floor_ornament_index_table_count = 1;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("floor.d1c.door.geometry", calls, 1);
    check_int("floor.d1c.door.pixel", screen[120 * 320 + 42], 7);
    aspects[2 * 7 + 3] = 1;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("floor.d1c.corridor.geometry", calls, 1);
    aspects[2 * 7 + 3] = 0;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("floor.d1c.wall.no_floor", calls, 0);
}

static void test_native_d1c_ceiling_pit(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[98], grid[49], screen[320 * 200];
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d1c_ceiling_graphic;
    cfg.floor_pit_geometry_callback = test_d1c_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    raw[49 + 3 * 7 + 2] = 0x48;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d1c.geometry", calls, 1);
    check_int("ceiling.d1c.pixel", screen[8 * 320 + 42], 7);
    check_true("ceiling.d1c.transparent", screen[8 * 320 + 43] != 10);
    raw[49 + 3 * 7 + 2] = 0x40;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d1c.closed", calls, 1);
    raw[49 + 3 * 7 + 2] = 0x48;
    {
        /* Open pits also fall through to F0112, with either visibility. */
        const uint8_t corridors[] = {0x40, 0x48, 0x4c, 0xc4, 0xa8, 0xa0};
        for (size_t i = 0; i < sizeof(corridors); ++i) {
            raw[3 * 7 + 2] = corridors[i];
            calls = 0;
            csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
            check_int("ceiling.d1c.normalized_corridor", calls, 1);
            check_int("ceiling.d1c.normalized_pixel", screen[8 * 320 + 42], 7);
        }
        /* F0124 front stairs also reach F0112 after their floor
         * blit. A sideways stair is dispatched to a different case. */
        raw[3 * 7 + 2] = 0x68;
        calls = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("ceiling.d1c.front_stairs", calls, 1);
        check_int("ceiling.d1c.front_stairs_pixel", screen[8 * 320 + 42], 7);
        raw[3 * 7 + 2] = 0x60;
        calls = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("ceiling.d1c.side_stairs_deferred", calls, 0);
        raw[3 * 7 + 2] = 0xc0;
        calls = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("ceiling.d1c.closed_fakewall", calls, 0);
        raw[3 * 7 + 2] = 0xac;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("ceiling.d1c.visible_field_has_ceiling", calls, 1);
        raw[3 * 7 + 2] = 0x20;
        calls = 1;
    }
    raw[3 * 7 + 3] |= 0x10;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d1c.foreground_keeps_ceiling", calls, 2);
    /* The viewport can be asked to render a position different from the
     * runtime party. Never use the runtime's ceiling coordinates for it. */
    raw[3 * 7 + 2] = 0x20;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 4, 3);
    check_int("ceiling.d1c.other_view_position", calls, 0);
    /* F0124 has a front-door branch that jumps directly to F0115.
     * It has no side-door branch reaching F0112. */
    for (int orientation = 0; orientation <= 1; ++orientation) {
        raw[3 * 7 + 2] = (uint8_t)(0x80 | (orientation << 3));
        calls = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("ceiling.d1c.door_skips_ceiling", calls, 0);
    }
}

static void test_native_d0_side_ceiling_pits(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[98], grid[49], screen[320 * 200];
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_side_ceiling_graphic;
    cfg.floor_pit_geometry_callback = test_side_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    raw[49 + 2 * 7 + 3] = raw[49 + 4 * 7 + 3] = 0x48;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.sides.geometry", calls, 3);
    check_int("ceiling.left.first", screen[0], 5);
    check_int("ceiling.left.last", screen[15], 6);
    check_int("ceiling.right.first_flipped", screen[208], 6);
    check_int("ceiling.right.last_flipped", screen[223], 5);
    raw[2 * 7 + 3] = 0; /* wall returns before F0112 */
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.wall_skips_left", calls, 2);
    raw[2 * 7 + 3] = 0x60;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.side_stairs_returns_before_ceiling", calls, 2);
    raw[2 * 7 + 3] = 0x68;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.front_stairs_returns_before_ceiling", calls, 2);
    raw[2 * 7 + 3] = 0xc0;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.closed_fakewall_skips_left", calls, 2);
    raw[2 * 7 + 3] = 0xc4;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.open_fakewall_left", calls, 3);
    raw[2 * 7 + 3] = 0xa8;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.invisible_teleporter_left", calls, 3);
    raw[2 * 7 + 3] = 0xac;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.visible_teleporter_keeps_other_squares", calls, 3);

    /* F0125/F0126 draw F0112 for DOOR_SIDE, but neither front doors
     * nor either stairs orientation has a ceiling-pit call here.
     * F0172 classifies side doors when bit 3 equals direction parity. */
    {
        static const int right_x[4] = {1, 0, -1, 0};
        static const int right_y[4] = {0, 1, 0, -1};
        for (int dir = 0; dir < 4; ++dir) {
            for (int type = 3; type <= 4; ++type) {
                for (int orientation = 0; orientation <= 1; ++orientation) {
                    int left = (3 - right_x[dir]) * 7 + 3 - right_y[dir];
                    int right = (3 + right_x[dir]) * 7 + 3 + right_y[dir];
                    int expected = type == 4 && orientation == (dir & 1);
                    memset(raw, 0x20, 49);
                    memset(raw + 49, 0x20, 49);
                    raw[left] = raw[right] =
                        (uint8_t)((type << 5) | (orientation << 3));
                    raw[49 + left] = raw[49 + right] = 0x48;
                    memset(screen, 0x55, sizeof(screen));
                    runtime.party_dir = dir;
                    calls = 0;
                    csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
                    check_int("ceiling.d0_side_stairs_door_geometry",
                              calls, expected ? 3 : 0);
                    check_true("ceiling.d0_side_left_pixel",
                               (screen[0] == 5) == expected);
                    check_true("ceiling.d0_side_right_pixel",
                               (screen[223] == 5) == expected);
                }
            }
        }
    }
}

typedef struct {
    int indices[8], count, geometry;
} TestD0CeilingField;

static int test_d0_ceiling_field_graphic(void *user, int index,
    const uint8_t **pixels, int *width, int *height)
{
    TestD0CeilingField *r = user;
    if ((index == 68 || index == 76 || index == 73 || index == 75) && r->count < 8)
        r->indices[r->count++] = index;
    if (index == 68) return test_side_ceiling_graphic(NULL, index, pixels, width, height);
    return test_side_teleporter_provider(NULL, index, pixels, width, height);
}

static int test_d0_ceiling_field_geometry(void *user, int graphic, int zone,
    int width, int height, int *x, int *y)
{
    TestD0CeilingField *r = user;
    return test_side_ceiling_geometry(&r->geometry, graphic, zone, width, height, x, y);
}

/* A nearer D0R floor must cover an overlapping D0L ceiling.
 * The synthetic geometry deliberately places both bitmaps at one pixel. */
static int test_d0_overlap_graphic(void *user, int graphic,
    const uint8_t **pixels, int *width, int *height)
{
    static const uint8_t ceiling[] = {7};
    static const uint8_t floor[] = {9};
    (void)user;
    if (graphic == 68) *pixels = ceiling;
    else if (graphic == 56 || graphic == 62) *pixels = floor;
    else return 0;
    *width = *height = 1;
    return 1;
}

static int test_d0_overlap_geometry(void *user, int graphic, int zone,
    int width, int height, int *x, int *y)
{
    int *calls = user;
    if (!((graphic == 68 && zone == 870) ||
          ((graphic == 56 || graphic == 62) && zone == 863)) ||
        width != 1 || height != 1) return 0;
    *calls |= graphic == 68 ? 1 : 2;
    *x = 100;
    *y = 30;
    return 1;
}

static void test_native_d0_ceiling_before_nearer_floor(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime = {0};
    CSB_V1_DungeonData dungeon = {0};
    uint8_t raw[98], grid[49], screen[320 * 200];
    int calls = 0;
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    raw[49 + 2 * 7 + 3] = 0x48;
    raw[4 * 7 + 3] = 0x48;
    grid[3 * 7 + 4] = 0x48;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d0_overlap_graphic;
    cfg.floor_pit_geometry_callback = test_d0_overlap_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d0_overlap.passes", calls, 3);
    check_int("ceiling.d0_overlap.nearer_floor", screen[30 * 320 + 100], 9);
}

static void test_native_d0_ceiling_teleporter(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    TestD0CeilingField receipt;
    uint8_t raw[98], grid[49], screen[320 * 200];
    uint32_t random_state;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_d0_ceiling_field_graphic;
    cfg.graphic_provider_user_data = &receipt;
    cfg.floor_pit_geometry_callback = test_d0_ceiling_field_geometry;
    cfg.floor_pit_geometry_user_data = &receipt;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    for (int side = 0; side < 2; ++side) {
        int square = (side ? 4 : 2) * 7 + 3;
        memset(raw, 0x20, sizeof(raw));
        memset(screen, 0x55, sizeof(screen));
        memset(&receipt, 0, sizeof(receipt));
        random_state = UINT32_C(12345);
        raw[square] = 0xac;
        raw[49 + square] = 0x48;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("ceiling.field.geometry", receipt.geometry, side ? 2 : 1);
        check_int("ceiling.field.first_graphic", receipt.indices[0], 68);
        check_int("ceiling.field.second_graphic", receipt.indices[1], 76);
        check_int("ceiling.field.pixel", screen[60 * 320 + (side ? 205 : 5)], 4);
        check_true("ceiling.field.rng", random_state != UINT32_C(12345));
    }
}

static int test_d3c_stairs_graphic(void *user, int index,
                                  const uint8_t **pixels, int *width, int *height)
{
    static const uint8_t bitmap[2] = {7, 10};
    (void)user;
    if (index != 109 && index != 116) return 0;
    *pixels = bitmap;
    *width = 2;
    *height = 1;
    return 1;
}

static int test_d3c_stairs_geometry(void *user, int graphic, int zone,
                                   int width, int height, int *x, int *y)
{
    int *calls = user;
    if ((graphic != 109 || zone != 803) && (graphic != 116 || zone != 816))
        return 0;
    if (width != 2 || height != 1) return 0;
    ++*calls;
    *x = 80;
    *y = 70;
    return 1;
}

static void test_native_d3c_front_stairs(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    uint8_t grid[49], aspects[49], up[49] = {0}, screen[320 * 200];
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    grid[0 * 7 + 3] = 0x68;
    aspects[0 * 7 + 3] = 19;
    up[0 * 7 + 3] = 1;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d3c_stairs_graphic;
    cfg.floor_pit_geometry_callback = test_d3c_stairs_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    cfg.dungeon_stairs_up_grid = up;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("stairs.d3c.up.geometry", calls, 1);
    check_int("stairs.d3c.up.pixel", screen[70 * 320 + 80], 7);
    up[0 * 7 + 3] = 0;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("stairs.d3c.down.geometry", calls, 1);
    check_int("stairs.d3c.down.pixel", screen[70 * 320 + 80], 7);
    aspects[0 * 7 + 3] = 18;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("stairs.d3c.side.no_front", calls, 0);
}

/* ST20/ST21 F0096 and F0104/F0105, C696 G0110..G0139. The right
 * D3 view is a clipped, flipped copy of the left bitmap, not a rescale. */
static int test_atari_stairs_graphic(void *user, int index,
                                    const uint8_t **pixels, int *width, int *height)
{
    static uint8_t bitmap[80 * 46];
    int *requested = user;
    /* ST20/ST21 GRAPHICS.DAT M645..M633 contains one stair family.
     * The next index is a door bitmap, including on nonzero wall sets. */
    if (index != 90 && index != 97) return 0;
    memset(bitmap, 7, sizeof(bitmap));
    bitmap[0] = 4;
    bitmap[74] = 3;
    bitmap[73] = 10;
    *requested = index;
    *pixels = bitmap;
    *width = 80;
    *height = index == 90 ? 46 : 41;
    return 1;
}

static void test_csb_atari_native_d3_right_stairs(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    uint8_t grid[49], aspects[49], up[49] = {0}, screen[320 * 200];
    int requested = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    /* Direction north, D3R is the cell three ahead and one right. */
    grid[0 * 7 + 4] = 0x68;
    aspects[0 * 7 + 4] = 19;
    up[0 * 7 + 4] = 1;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_atari_stairs_graphic;
    cfg.graphic_provider_user_data = &requested;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    cfg.dungeon_stairs_up_grid = up;
    for (int wall_set = 0; wall_set < 4; ++wall_set) {
      cfg.wall_set_index = wall_set;
      for (int edition = 0; edition < 2; ++edition) {
        runtime.variant_id = edition ? CSB_V1_VARIANT_ST21_EN : CSB_V1_VARIANT_ST20_EN;
        for (int down = 0; down < 2; ++down) {
            int y = down ? 28 : 25;
            requested = 0;
            up[4] = (uint8_t)!down;
            memset(screen, 0x55, sizeof(screen));
            csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
            check_int("atari.stairs.d3r.graphic", requested, down ? 97 : 90);
            check_int("atari.stairs.d3r.first", screen[y * 320 + 149], 3);
            check_int("atari.stairs.d3r.transparent", screen[y * 320 + 150], 0x55);
            check_int("atari.stairs.d3r.last", screen[y * 320 + 223], 4);
        }
      }
    }
}

static int test_d0_side_stairs_graphic(void *user, int index,
                                      const uint8_t **pixels, int *width, int *height)
{
    static const uint8_t bitmap[2] = {7, 9};
    (void)user;
    if (index != 125) return 0;
    *pixels = bitmap;
    *width = 2;
    *height = 1;
    return 1;
}

static int test_d0_side_stairs_geometry(void *user, int graphic, int zone,
                                       int width, int height, int *x, int *y)
{
    int *calls = user;
    if (graphic != 125 || (zone != 832 && zone != 833) ||
        width != 2 || height != 1) return 0;
    ++*calls;
    *x = zone == 832 ? 80 : 90;
    *y = 100;
    return 1;
}

static void test_native_d0_side_stairs(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    uint8_t grid[49], aspects[49], up[49] = {0}, screen[320 * 200];
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    grid[3 * 7 + 2] = grid[3 * 7 + 4] = 0x60;
    aspects[3 * 7 + 2] = aspects[3 * 7 + 4] = 18;
    up[3 * 7 + 2] = up[3 * 7 + 4] = 1;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d0_side_stairs_graphic;
    cfg.floor_pit_geometry_callback = test_d0_side_stairs_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    cfg.dungeon_stairs_up_grid = up;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("stairs.d0side.up.geometry", calls, 2);
    check_int("stairs.d0side.left.pixel", screen[100 * 320 + 80], 7);
    check_int("stairs.d0side.right.flipped_pixel", screen[100 * 320 + 90], 9);
    up[3 * 7 + 2] = up[3 * 7 + 4] = 0;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("stairs.d0side.down.geometry", calls, 2);
    check_int("stairs.d0side.down.right.flipped_pixel", screen[100 * 320 + 90], 9);
}

static int test_d2_side_stairs_graphic(void *user, int index,
                                      const uint8_t **pixels, int *width, int *height)
{
    static const uint8_t bitmap[2] = {7, 9};
    (void)user;
    if (index != 122) return 0;
    *pixels = bitmap;
    *width = 2;
    *height = 1;
    return 1;
}

static int test_d2_side_stairs_geometry(void *user, int graphic, int zone,
                                       int width, int height, int *x, int *y)
{
    int *calls = user;
    if (graphic != 122 || (zone != 826 && zone != 827) ||
        width != 2 || height != 1) return 0;
    ++*calls;
    *x = zone == 826 ? 80 : 90;
    *y = 100;
    return 1;
}

static void test_native_d2_side_stairs(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    uint8_t grid[49], aspects[49], up[49] = {0}, screen[320 * 200];
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    grid[1 * 7 + 2] = grid[1 * 7 + 4] = 0x60;
    aspects[1 * 7 + 2] = aspects[1 * 7 + 4] = 18;
    up[1 * 7 + 2] = up[1 * 7 + 4] = 1;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d2_side_stairs_graphic;
    cfg.floor_pit_geometry_callback = test_d2_side_stairs_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    cfg.dungeon_stairs_up_grid = up;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("stairs.d1side.up.geometry", calls, 2);
    check_int("stairs.d1side.left.pixel", screen[100 * 320 + 80], 7);
    check_int("stairs.d1side.right.flipped_pixel", screen[100 * 320 + 90], 9);
    up[1 * 7 + 2] = up[1 * 7 + 4] = 0;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("stairs.d1side.down.geometry", calls, 2);
    check_int("stairs.d1side.down.right.flipped_pixel", screen[100 * 320 + 90], 9);
}

static int test_d1_side_stairs_graphic(void *user, int index,
                                      const uint8_t **pixels, int *width, int *height)
{
    static const uint8_t bitmap[2] = {7, 9};
    (void)user;
    if (index != 123 && index != 124) return 0;
    *pixels = bitmap;
    *width = 2;
    *height = 1;
    return 1;
}

static int test_d1_side_stairs_geometry(void *user, int graphic, int zone,
                                       int width, int height, int *x, int *y)
{
    int *calls = user;
    if (!((graphic == 123 && (zone == 828 || zone == 829)) ||
          (graphic == 124 && (zone == 830 || zone == 831))) ||
        width != 2 || height != 1) return 0;
    ++*calls;
    *x = (zone == 828 || zone == 830) ? 80 : 90;
    *y = 100;
    return 1;
}

static void test_native_d1_side_stairs(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    uint8_t grid[49], aspects[49], up[49] = {0}, screen[320 * 200];
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    grid[2 * 7 + 2] = grid[2 * 7 + 4] = 0x60;
    aspects[2 * 7 + 2] = aspects[2 * 7 + 4] = 18;
    up[2 * 7 + 2] = up[2 * 7 + 4] = 1;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d1_side_stairs_graphic;
    cfg.floor_pit_geometry_callback = test_d1_side_stairs_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    cfg.dungeon_stairs_up_grid = up;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("stairs.d1side.up.geometry", calls, 2);
    check_int("stairs.d1side.left.pixel", screen[100 * 320 + 80], 7);
    check_int("stairs.d1side.right.flipped_pixel", screen[100 * 320 + 90], 9);
    up[2 * 7 + 2] = up[2 * 7 + 4] = 0;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("stairs.d1side.down.geometry", calls, 2);
    check_int("stairs.d1side.down.right.flipped_pixel", screen[100 * 320 + 90], 9);
}

static int test_d3_side_stairs_graphic(void *user, int index,
                                      const uint8_t **pixels, int *width, int *height)
{
    static const uint8_t bitmap[2] = {7, 9};
    (void)user;
    if (index != 108 && index != 115) return 0;
    *pixels = bitmap;
    *width = 2;
    *height = 1;
    return 1;
}

static int test_d3_side_stairs_geometry(void *user, int graphic, int zone,
                                       int width, int height, int *x, int *y)
{
    int *calls = user;
    if (!((graphic == 108 && (zone == 802 || zone == 804)) ||
          (graphic == 115 && (zone == 815 || zone == 817))) ||
        width != 2 || height != 1) return 0;
    ++*calls;
    *x = (zone == 802 || zone == 815) ? 80 : 90;
    *y = 70;
    return 1;
}

static void test_native_d3_side_front_stairs(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    uint8_t grid[49], aspects[49], up[49] = {0}, screen[320 * 200];
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    grid[0 * 7 + 2] = grid[0 * 7 + 4] = 0x68;
    aspects[0 * 7 + 2] = aspects[0 * 7 + 4] = 19;
    up[0 * 7 + 2] = up[0 * 7 + 4] = 1;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d3_side_stairs_graphic;
    cfg.floor_pit_geometry_callback = test_d3_side_stairs_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    cfg.dungeon_stairs_up_grid = up;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("stairs.d3side.up.geometry", calls, 2);
    check_int("stairs.d3side.left.pixel", screen[70 * 320 + 80], 7);
    check_int("stairs.d3side.right.flipped_pixel", screen[70 * 320 + 90], 9);
    up[0 * 7 + 2] = up[0 * 7 + 4] = 0;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("stairs.d3side.down.geometry", calls, 2);
    check_int("stairs.d3side.down.right.flipped_pixel", screen[70 * 320 + 90], 9);
    aspects[0 * 7 + 2] = aspects[0 * 7 + 4] = 18;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("stairs.d3side.side.no_front", calls, 0);
}

typedef struct {
    int views[8];
    int count;
} TestD3WallFaces;

static int test_d3_wall_face(void *user, int x, int y, int view, int *lines)
{
    TestD3WallFaces *faces = user;
    (void)x;
    (void)y;
    *lines = 0;
    if (faces->count < 8) faces->views[faces->count++] = view;
    return -1;
}

static int test_d3_wall_no_graphic(void *user, int index,
                                   const uint8_t **pixels, int *width, int *height)
{
    (void)user;
    (void)index;
    (void)pixels;
    (void)width;
    (void)height;
    return 0;
}

static void test_native_d2_side_wall_front_faces(void)
{
    CSB_V1_ViewportConfig cfg;
    uint8_t grid[49], aspects[49], screen[320 * 200];
    TestD3WallFaces faces = {{0}, 0};
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    grid[1 * 7 + 2] = grid[1 * 7 + 4] = 0;
    aspects[1 * 7 + 2] = aspects[1 * 7 + 4] = 0;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.graphic_provider_callback = test_d3_wall_no_graphic;
    cfg.wall_aspect_callback = test_d3_wall_face;
    cfg.wall_aspect_user_data = &faces;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("wall.d2side.face_count", faces.count, 4);
    check_int("wall.d2left.side", faces.views[0], 7);
    check_int("wall.d2left.front", faces.views[1], 9);
    check_int("wall.d2right.side", faces.views[2], 8);
    check_int("wall.d2right.front", faces.views[3], 11);
}

static void test_native_d3_side_wall_front_faces(void)
{
    CSB_V1_ViewportConfig cfg;
    uint8_t grid[49], aspects[49], screen[320 * 200];
    TestD3WallFaces faces = {{0}, 0};
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    grid[2] = grid[4] = 0;
    aspects[2] = aspects[4] = 0;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.graphic_provider_callback = test_d3_wall_no_graphic;
    cfg.wall_aspect_callback = test_d3_wall_face;
    cfg.wall_aspect_user_data = &faces;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("wall.d3side.face_count", faces.count, 4);
    check_int("wall.d3left.side", faces.views[0], 2);
    check_int("wall.d3left.front", faces.views[1], 4);
    check_int("wall.d3right.side", faces.views[2], 3);
    check_int("wall.d3right.front", faces.views[3], 6);
}

static int test_d0c_stairs_graphic(void *user, int index,
                                   const uint8_t **pixels, int *width, int *height)
{
    /* ReDMCSB DUNVIEW.C:2517-2520,8251-8270 and DEFS.H:2447-2454
     * select C06/C13 from the native stair base (108 for wall set 0). */
    static uint8_t bitmap[32 * 2];
    (void)user;
    if (index != 114 && index != 121) return 0;
    memset(bitmap, 10, sizeof(bitmap));
    bitmap[0] = 5;
    bitmap[31] = 6;
    *pixels = bitmap;
    *width = 32;
    *height = 2;
    return 1;
}

static int test_d0c_stairs_geometry(void *user, int graphic, int zone,
                                    int width, int height, int *x, int *y)
{
    int *calls = user;
    if (width != 32 || height != 2 ||
        !((graphic == 114 && (zone == 811 || zone == 812)) ||
          (graphic == 121 && (zone == 824 || zone == 825)))) return 0;
    *calls |= (zone == 811 || zone == 824) ? 1 : 2;
    *x = (zone == 811 || zone == 824) ? 0 : 192;
    *y = graphic == 114 ? 58 : 76;
    return 1;
}

static void test_native_d0c_stairs(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[49], grid[49], aspects[49], stairs[49], screen[320 * 200];
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(stairs, 0, sizeof(stairs));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 1;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d0c_stairs_graphic;
    cfg.floor_pit_geometry_callback = test_d0c_stairs_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    cfg.dungeon_stairs_up_grid = stairs;
    aspects[3 * 7 + 3] = 19;
    stairs[3 * 7 + 3] = 1;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("stairs.d0c.up.geometry", calls, 3);
    check_int("stairs.d0c.up.left", screen[58 * 320], 5);
    check_int("stairs.d0c.up.right_flipped", screen[58 * 320 + 192], 6);
    calls = 0;
    stairs[3 * 7 + 3] = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("stairs.d0c.down.geometry", calls, 3);
    check_int("stairs.d0c.down.left", screen[76 * 320], 5);
    check_int("stairs.d0c.down.right_flipped", screen[76 * 320 + 192], 6);
}

/* DUNVIEW.C F0124 C00 with Event73Count_ThievesEye: C041 over the wall ahead.
 * Flesh (10) shows the view behind, gold (9) the wall, the rest is the rim. */
static int test_wall_hole_graphic(void *user, int index,
                                  const uint8_t **pixels,
                                  int *width, int *height)
{
    static uint8_t backdrop[224 * 136], wall[160 * 111], hole[96 * 95];
    (void)user;
    if (index == -1 || index == -2) {
        memset(backdrop, 3, sizeof(backdrop));
        *pixels = backdrop;
        *width = 224;
        *height = index == -1 ? 70 : 39;
        return 1;
    }
    if (index >= 86 && index <= 107) {
        memset(wall, 12, sizeof(wall));
        *pixels = wall;
        *width = 160;
        *height = 111;
        return 1;
    }
    if (index != 41) return 0;
    memset(hole, 10, sizeof(hole));
    hole[0] = 9;
    hole[1] = 4;
    *pixels = hole;
    *width = 96;
    *height = 95;
    return 1;
}

static void test_wall_hole_ahead(int variant)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[49], grid[49], aspects[49], screen[320 * 200];
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    dungeon.level_count = 1;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    runtime.variant_id = variant;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    raw[3 * 7 + 2] = 0;
    grid[2 * 7 + 3] = 0;
    aspects[2 * 7 + 3] = 0;
    for (int eye = 0; eye < 2; ++eye) {
        memset(screen, 0x55, sizeof(screen));
        csb_v1_viewport_init(&cfg);
        cfg.viewport_pixels = screen;
        cfg.viewport_stride = 320;
        cfg.runtime_profile = &runtime;
        cfg.graphic_provider_callback = test_wall_hole_graphic;
        cfg.event73_count_thieves_eye = eye;
        csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
        cfg.dungeon_aspect_grid = aspects;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("wall_hole.gold_shows_wall", screen[19 * 320 + 64], 12);
        check_int("wall_hole.rim", screen[19 * 320 + 65], eye ? 4 : 12);
        check_int("wall_hole.view_behind", screen[100 * 320 + 80], eye ? 3 : 12);
        check_int("wall_hole.wall_beside", screen[100 * 320 + 62], 12);
    }
}

static int test_ceiling_and_field_graphic(void *user, int index,
                                          const uint8_t **pixels,
                                          int *width, int *height)
{
    if (index == 69)
        return test_ceiling_pit_graphic(user, index, pixels, width, height);
    return test_teleporter_field_provider(user, index, pixels, width, height);
}

typedef struct {
    int calls;
    int saw_ceiling;
} TestCeilingObjectReceipt;

static int test_ceiling_foreground_object(
    void *user, const CSB_V1_ViewportRuntimeObjectSpriteBlit *blit,
    uint8_t *screen, int stride)
{
    TestCeilingObjectReceipt *receipt = user;
    (void)blit;
    ++receipt->calls;
    receipt->saw_ceiling = screen[(size_t)stride * 0 + 27] == 7;
    screen[(size_t)stride * 0 + 27] = 9;
    return 1;
}

static void test_native_d0c_ceiling_before_object(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[512] = {0}, grid[49], screen[320 * 200];
    TestCeilingObjectReceipt receipt = {0};
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw + 240, 0x20, 98);
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = 240 + i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_POTION] = 1;
    dungeon.thing_data_bases[THING_TYPE_POTION] = 200;
    write_fixture_u16(raw, 120, (uint16_t)(THING_TYPE_POTION << 10));
    write_fixture_u16(raw, 200, THING_ENDOFLIST);
    write_fixture_u16(raw, 202, 8);
    raw[240 + 3 * 7 + 3] = 0x30;
    raw[289 + 3 * 7 + 3] = 0x48;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_ceiling_pit_graphic;
    cfg.floor_pit_geometry_callback = test_ceiling_pit_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    cfg.object_sprite_drawer_source_bound = 1;
    cfg.object_sprite_drawer = test_ceiling_foreground_object;
    cfg.object_sprite_user = &receipt;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d0c.object_geometry", calls, 1);
    check_int("ceiling.d0c.object_once", receipt.calls, 1);
    check_int("ceiling.d0c.object_saw_ceiling", receipt.saw_ceiling, 1);
    check_int("ceiling.d0c.object_over_ceiling", screen[27], 9);
}

static int test_d2c_foreground_object(
    void *user, const CSB_V1_ViewportRuntimeObjectSpriteBlit *blit,
    uint8_t *screen, int stride)
{
    TestCeilingObjectReceipt *receipt = user;
    (void)blit;
    ++receipt->calls;
    receipt->saw_ceiling = screen[19 * stride + 67] == 7;
    screen[19 * stride + 67] = 9;
    return 1;
}

static int test_d2_ceiling_d1_floor_graphic(void *user, int graphic,
    const uint8_t **pixels, int *width, int *height)
{
    static const uint8_t ceiling[] = {7};
    static const uint8_t floor[] = {9};
    (void)user;
    if (graphic == 65) *pixels = ceiling;
    else if (graphic == 55 || graphic == 61 || graphic == 67) *pixels = floor;
    else return test_teleporter_field_provider(user, graphic, pixels, width, height);
    *width = *height = 1;
    return 1;
}

static int test_d2_ceiling_d1_floor_geometry(void *user, int graphic, int zone,
    int width, int height, int *x, int *y)
{
    int *calls = user;
    if (!((graphic == 65 && zone == 865) ||
          ((graphic == 55 || graphic == 61) && zone == 859) ||
          (graphic == 67 && zone == 868)) ||
        width != 1 || height != 1) return 0;
    *calls |= graphic == 65 ? 1 : 2;
    *x = 100;
    *y = 30;
    return 1;
}

static void test_native_d2_ceiling_before_d1_floor_without_things(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime = {0};
    CSB_V1_DungeonData dungeon = {0};
    uint8_t raw[98], grid[49], screen[320 * 200];
    int calls = 0;
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    raw[49 + 3 * 7 + 1] = 0x48; /* D2C ceiling */
    raw[3 * 7 + 2] = 0x48;      /* D1C floor */
    grid[2 * 7 + 3] = 0x48;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d2_ceiling_d1_floor_graphic;
    cfg.floor_pit_geometry_callback = test_d2_ceiling_d1_floor_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d2_before_d1_without_things.passes", calls, 3);
    check_int("ceiling.d2_before_d1_without_things.nearer_floor",
              screen[30 * 320 + 100], 9);
    /* Both ceilings overlap in this synthetic geometry. D1C is nearer. */
    raw[3 * 7 + 2] = 0x20;
    grid[2 * 7 + 3] = 0x20;
    raw[49 + 3 * 7 + 2] = 0x48;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d2_before_d1_without_things.two_ceilings", calls, 3);
    check_int("ceiling.d2_before_d1_without_things.nearer_ceiling",
              screen[30 * 320 + 100], 9);
    /* F0113 must also finish the D2C field before the D1C floor
     * and ceiling. The field covers the same synthetic pixel. */
    {
        uint32_t random_state = UINT32_C(12345), expected = random_state;
        uint8_t aspects[49];
        memset(aspects, 1, sizeof(aspects));
        aspects[1 * 7 + 3] = 5;
        aspects[2 * 7 + 3] = 2;
        cfg.dungeon_aspect_grid = aspects;
        cfg.field_random_state = &random_state;
        raw[3 * 7 + 1] = 0xac;
        grid[1 * 7 + 3] = 0xac;
        raw[3 * 7 + 2] = 0x48;
        grid[2 * 7 + 3] = 0x48;
        calls = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
        check_int("ceiling.d2_field_before_d1.floor", screen[30 * 320 + 100], 9);
        check_true("ceiling.d2_field_before_d1.rng_once", random_state == expected);
        raw[3 * 7 + 2] = grid[2 * 7 + 3] = 0x20;
        aspects[2 * 7 + 3] = 1;
        random_state = UINT32_C(12345);
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("ceiling.d2_field_before_d1.ceiling", screen[30 * 320 + 100], 9);
        check_true("ceiling.d2_field_before_d1.ceiling_rng_once", random_state == expected);
    }
}

static void test_native_d2c_ceiling_before_object(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[512] = {0}, grid[49], screen[320 * 200];
    TestCeilingObjectReceipt receipt = {0};
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw + 240, 0x20, 98);
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = 240 + i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_POTION] = 1;
    dungeon.thing_data_bases[THING_TYPE_POTION] = 200;
    write_fixture_u16(raw, 120, (uint16_t)(THING_TYPE_POTION << 10));
    write_fixture_u16(raw, 200, THING_ENDOFLIST);
    write_fixture_u16(raw, 202, 8);
    raw[240 + 3 * 7 + 1] = 0x30;
    raw[289 + 3 * 7 + 1] = 0x48;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d2c_ceiling_graphic;
    cfg.floor_pit_geometry_callback = test_d2c_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    cfg.object_sprite_drawer_source_bound = 1;
    cfg.object_sprite_drawer = test_d2c_foreground_object;
    cfg.object_sprite_user = &receipt;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d2c.object_object_geometry", calls, 1);
    check_int("ceiling.d2c.object_object_once", receipt.calls, 1);
    check_int("ceiling.d2c.object_object_saw_ceiling", receipt.saw_ceiling, 1);
    check_int("ceiling.d2c.object_object_over_ceiling", screen[19 * 320 + 67], 9);
}

static int test_d1_overlap_ceiling_geometry(void *user, int graphic, int zone,
    int width, int height, int *x, int *y)
{
    if (!test_d1c_ceiling_geometry(user, graphic, zone, width, height, x, y))
        return 0;
    *x = 67;
    *y = 19;
    return 1;
}

static void test_native_d2c_object_before_d1_ceiling(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[512] = {0}, grid[49], screen[320 * 200];
    TestCeilingObjectReceipt receipt = {0};
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw + 240, 0x20, 98);
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = 240 + i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_POTION] = 1;
    dungeon.thing_data_bases[THING_TYPE_POTION] = 200;
    write_fixture_u16(raw, 120, (uint16_t)(THING_TYPE_POTION << 10));
    write_fixture_u16(raw, 200, THING_ENDOFLIST);
    write_fixture_u16(raw, 202, 8);
    raw[240 + 3 * 7 + 1] = 0x30;
    raw[289 + 3 * 7 + 2] = 0x48;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d1c_ceiling_graphic;
    cfg.floor_pit_geometry_callback = test_d1_overlap_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    cfg.object_sprite_drawer_source_bound = 1;
    cfg.object_sprite_drawer = test_d2c_foreground_object;
    cfg.object_sprite_user = &receipt;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d2c_before_d1.object_once", receipt.calls, 1);
    check_int("ceiling.d2c_before_d1.object_saw_no_ceiling", receipt.saw_ceiling, 0);
    check_int("ceiling.d2c_before_d1.nearer_ceiling", screen[19 * 320 + 67], 7);
}

static void test_native_d3c_object_behind_d1_ceiling(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[512] = {0}, grid[49], screen[320 * 200];
    TestCeilingObjectReceipt receipt = {0};
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw + 240, 0x20, 98);
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = 240 + i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_POTION] = 1;
    dungeon.thing_data_bases[THING_TYPE_POTION] = 200;
    write_fixture_u16(raw, 120, (uint16_t)((3u << 14) | (THING_TYPE_POTION << 10)));
    write_fixture_u16(raw, 200, THING_ENDOFLIST);
    write_fixture_u16(raw, 202, 8);
    raw[240 + 3 * 7] = 0x30; /* D3C holds the potion, in the near row. */
    raw[289 + 3 * 7 + 2] = 0x48;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d1c_ceiling_graphic;
    cfg.floor_pit_geometry_callback = test_d1_overlap_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    cfg.object_sprite_drawer_source_bound = 1;
    cfg.object_sprite_drawer = test_d2c_foreground_object;
    cfg.object_sprite_user = &receipt;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    /* The things of D3 are drawn after all squares. F0128 paints D1C after
     * D3C, so the nearer pixel stays. */
    check_int("occlusion.d3c_object_behind_d1c.object_once", receipt.calls, 1);
    check_int("occlusion.d3c_object_behind_d1c.nearer_pixel_stays",
              screen[19 * 320 + 67], 7);
    check_true("occlusion.d3c_object_behind_d1c.released", cfg.occlusion == NULL);
}

/* F31 GRAPHICS.DAT C696, zones C3200 on: D1L, D2R and D3L2 of set 0. */
static void test_f31_side_creature_zones(void)
{
    static const int k[4][6] = {
        {1, -1, 0, 0, -54, 103}, {1, 1, 0, 2, 321, 119},
        {2, 1, 0, 0, 177, 83}, {3, -1, 1, 4, 49, 73}
    };
    for (int i = 0; i < 4; ++i) {
        CSB_V1_ViewportRuntimeGroupOverlayPlacement placement;
        check_true("creature.side_zone.visible",
                   csb_v1_viewport_runtime_group_overlay_slot_placement(
                       k[i][0], k[i][1], k[i][2], 0, k[i][3], &placement));
        check_int("creature.side_zone.x", placement.viewport_x, k[i][4]);
        check_int("creature.side_zone.y", placement.viewport_y, k[i][5]);
    }
}

static void test_native_d2c_pit_ceiling_before_object(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[512] = {0}, grid[49], screen[320 * 200];
    TestCeilingObjectReceipt receipt = {0};
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw + 240, 0x20, 98);
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = 240 + i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_POTION] = 1;
    dungeon.thing_data_bases[THING_TYPE_POTION] = 200;
    write_fixture_u16(raw, 120, (uint16_t)(THING_TYPE_POTION << 10));
    write_fixture_u16(raw, 200, THING_ENDOFLIST);
    write_fixture_u16(raw, 202, 8);
    raw[240 + 3 * 7 + 1] = 0x58;
    grid[3 * 7 + 1] = 0x58;
    raw[289 + 3 * 7 + 1] = 0x48;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d2c_ceiling_graphic;
    cfg.floor_pit_geometry_callback = test_d2c_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    cfg.object_sprite_drawer_source_bound = 1;
    cfg.object_sprite_drawer = test_d2c_foreground_object;
    cfg.object_sprite_user = &receipt;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d2c.pit_object_geometry", calls, 1);
    check_int("ceiling.d2c.pit_object_once", receipt.calls, 1);
    check_int("ceiling.d2c.pit_object_saw_ceiling", receipt.saw_ceiling, 1);
    check_int("ceiling.d2c.pit_object_over_ceiling", screen[19 * 320 + 67], 9);
}

static int test_d2c_sensor_graphic(void *user, int index,
    const uint8_t **pixels, int *width, int *height)
{
    static const uint8_t floor_pixels[2] = {6, 10};
    if (index != 388) return test_d2c_ceiling_graphic(user, index, pixels, width, height);
    *pixels = floor_pixels;
    *width = 2;
    *height = 1;
    return 1;
}

static int test_d2c_sensor_floor_geometry(void *user, int graphic, int zone,
    int width, int height, int *x, int *y)
{
    if (graphic != 388 || zone != 1506 || width != 2 || height != 1) return 0;
    ++*(int *)user;
    *x = 67;
    *y = 19;
    return 1;
}

static void test_native_d2c_sensor_ornament_ceiling(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[512] = {0}, grid[49], screen[320 * 200];
    int calls = 0, floor_calls = 0;
    uint8_t indices[1] = {0};
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw + 240, 0x20, 98);
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = 240 + i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_SENSOR] = 1;
    dungeon.thing_data_bases[THING_TYPE_SENSOR] = 200;
    write_fixture_u16(raw, 120, (uint16_t)(THING_TYPE_SENSOR << 10));
    write_fixture_u16(raw, 200, THING_ENDOFLIST);
    write_fixture_u16(raw, 202, 8);
    raw[240 + 3 * 7 + 1] = 0x58;
    grid[3 * 7 + 1] = 0x58;
    raw[289 + 3 * 7 + 1] = 0x48;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d2c_sensor_graphic;
    cfg.floor_ornament_ordinal_callback = test_d2c_floor_ordinal;
    cfg.floor_ornament_index_table = indices;
    cfg.floor_ornament_index_table_count = 1;
    cfg.floor_ornament_geometry_callback = test_d2c_sensor_floor_geometry;
    cfg.floor_ornament_geometry_user_data = &floor_calls;
    cfg.floor_pit_geometry_callback = test_d2c_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d2c.sensor_floor_geometry", floor_calls, 1);
    check_int("ceiling.d2c.sensor_geometry", calls, 1);
    check_int("ceiling.d2c.sensor_ceiling_over_ornament", screen[19 * 320 + 67], 7);
    /* Two sensors can occupy the same square. Their F0172 ordinal
     * is supplied through the same floor callback as the single sensor. */
    dungeon.thing_type_counts[THING_TYPE_SENSOR] = 2;
    write_fixture_u16(raw, 200, (uint16_t)((THING_TYPE_SENSOR << 10) | 1));
    write_fixture_u16(raw, 208, THING_ENDOFLIST);
    calls = floor_calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d2c.sensors_floor", floor_calls, 1);
    check_int("ceiling.d2c.sensors_ceiling", calls, 1);
    check_int("ceiling.d2c.sensors_pixel", screen[19 * 320 + 67], 7);
    /* A cyclic thing list must remain bounded. F0112 does not walk it. */
    write_fixture_u16(raw, 208, (uint16_t)((THING_TYPE_SENSOR << 10) | 1));
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d2c.sensors_cycle", calls, 1);
    /* F0172 skips text records before reading the sensor ordinal. */
    dungeon.thing_type_counts[THING_TYPE_TEXTSTRING] = 1;
    dungeon.thing_data_bases[THING_TYPE_TEXTSTRING] = 180;
    write_fixture_u16(raw, 120, (uint16_t)(THING_TYPE_TEXTSTRING << 10));
    write_fixture_u16(raw, 180, (uint16_t)(THING_TYPE_SENSOR << 10));
    write_fixture_u16(raw, 208, THING_ENDOFLIST);
    calls = floor_calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d2c.text_sensor_floor", floor_calls, 1);
    check_int("ceiling.d2c.text_sensor_ceiling", calls, 1);
    check_int("ceiling.d2c.text_sensor_pixel", screen[19 * 320 + 67], 7);
}

static void test_native_d2c_stairs_fakewall_ceiling_before_object(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[512] = {0}, grid[49], screen[320 * 200];
    TestCeilingObjectReceipt receipt = {0};
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw + 240, 0x20, 98);
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = 240 + i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_POTION] = 1;
    dungeon.thing_data_bases[THING_TYPE_POTION] = 200;
    write_fixture_u16(raw, 120, (uint16_t)(THING_TYPE_POTION << 10));
    write_fixture_u16(raw, 200, THING_ENDOFLIST);
    write_fixture_u16(raw, 202, 8);

    raw[289 + 3 * 7 + 1] = 0x48;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d2c_ceiling_graphic;
    cfg.floor_pit_geometry_callback = test_d2c_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    cfg.object_sprite_drawer_source_bound = 1;
    cfg.object_sprite_drawer = test_d2c_foreground_object;
    cfg.object_sprite_user = &receipt;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    /* F31 front stairs up/down and an open fakewall. A side stair
     * and a closed fakewall must remain excluded. */
    {
        static const uint8_t squares[] = {0x78, 0x7c, 0xd4, 0x70, 0xd0};
        for (size_t i = 0; i < sizeof(squares); ++i) {
            raw[240 + 3 * 7 + 1] = grid[3 * 7 + 1] = squares[i];
            calls = 0;
            memset(&receipt, 0, sizeof(receipt));
            csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
            check_int("ceiling.d2c.stairs_fakewall_geometry", calls, i < 3);
            if (i < 3) {
                check_int("ceiling.d2c.stairs_fakewall_saw_ceiling", receipt.saw_ceiling, 1);
                check_int("ceiling.d2c.stairs_fakewall_pixel", screen[19 * 320 + 67], 9);
            }
        }
    }
}

static void test_native_d2c_hidden_teleporter_ceiling_before_object(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[512] = {0}, grid[49], screen[320 * 200];
    TestCeilingObjectReceipt receipt = {0};
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw + 240, 0x20, 98);
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = 240 + i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_POTION] = 1;
    dungeon.thing_data_bases[THING_TYPE_POTION] = 200;
    write_fixture_u16(raw, 120, (uint16_t)(THING_TYPE_POTION << 10));
    write_fixture_u16(raw, 200, THING_ENDOFLIST);
    write_fixture_u16(raw, 202, 8);

    raw[289 + 3 * 7 + 1] = 0x48;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d2c_ceiling_graphic;
    cfg.floor_pit_geometry_callback = test_d2c_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    cfg.object_sprite_drawer_source_bound = 1;
    cfg.object_sprite_drawer = test_d2c_foreground_object;
    cfg.object_sprite_user = &receipt;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    /* F0172 normalizes closed or invisible teleporters to corridors.
     * F0121 also routes an open visible teleporter through F0112. */
    {
        static const uint8_t squares[] = {0xb0, 0xb4, 0xb8, 0xbc};
        for (size_t i = 0; i < sizeof(squares); ++i) {
            raw[240 + 3 * 7 + 1] = grid[3 * 7 + 1] = squares[i];
            calls = 0;
            memset(&receipt, 0, sizeof(receipt));
            csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
            check_int("ceiling.d2c.hidden_teleporter_geometry", calls, 1);
            if (i < 3) {
                check_int("ceiling.d2c.hidden_teleporter_saw_ceiling", receipt.saw_ceiling, 1);
                check_int("ceiling.d2c.hidden_teleporter_pixel", screen[19 * 320 + 67], 9);
            }
        }
    }
}

static void test_native_d2c_visible_teleporter_ceiling_before_object(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[512] = {0}, grid[49], screen[320 * 200];
    TestCeilingObjectReceipt receipt = {0};
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw + 240, 0x20, 98);
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = 240 + i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_POTION] = 1;
    dungeon.thing_data_bases[THING_TYPE_POTION] = 200;
    write_fixture_u16(raw, 120, (uint16_t)(THING_TYPE_POTION << 10));
    write_fixture_u16(raw, 200, THING_ENDOFLIST);
    write_fixture_u16(raw, 202, 8);

    raw[289 + 3 * 7 + 1] = 0x48;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    uint32_t random_state = UINT32_C(12345), expected = random_state;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_d2c_ceiling_field_graphic;
    cfg.floor_pit_geometry_callback = test_d2c_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    cfg.object_sprite_drawer_source_bound = 1;
    cfg.object_sprite_drawer = test_d2c_foreground_object;
    cfg.object_sprite_user = &receipt;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    /* F0121 draws the ceiling and things before its visible field. */
    {
        static const uint8_t squares[] = {0xbc};
        for (size_t i = 0; i < sizeof(squares); ++i) {
            raw[240 + 3 * 7 + 1] = grid[3 * 7 + 1] = squares[i];
            calls = 0;
            memset(&receipt, 0, sizeof(receipt));
            csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
            check_int("ceiling.d2c.visible_teleporter_geometry", calls, i == 0);
            if (i == 0) {
                check_int("ceiling.d2c.visible_teleporter_saw_ceiling", receipt.saw_ceiling, 1);
                check_int("ceiling.d2c.visible_teleporter_pixel", screen[19 * 320 + 67], 4);
                check_int("ceiling.d2c.visible_teleporter_field", screen[19 * 320 + 100], 4);
                for (int j = 0; j < 2; ++j)
                    expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
                check_true("ceiling.d2c.visible_teleporter_rng", random_state == expected);
            }
        }
    }
}

static void test_native_d2c_visible_teleporter_sensor(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[512] = {0}, grid[49], screen[320 * 200];
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw + 240, 0x20, 98);
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = 240 + i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_SENSOR] = 1;
    dungeon.thing_data_bases[THING_TYPE_SENSOR] = 200;
    write_fixture_u16(raw, 120, (uint16_t)(THING_TYPE_SENSOR << 10));
    write_fixture_u16(raw, 200, THING_ENDOFLIST);
    write_fixture_u16(raw, 202, 8);

    raw[289 + 3 * 7 + 1] = 0x48;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    uint32_t random_state = UINT32_C(12345), expected = random_state;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_d2c_ceiling_field_graphic;
    cfg.floor_pit_geometry_callback = test_d2c_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    /* F0121 draws the ceiling and things before its visible field. */
    {
        static const uint8_t squares[] = {0xbc};
        for (size_t i = 0; i < sizeof(squares); ++i) {
            raw[240 + 3 * 7 + 1] = grid[3 * 7 + 1] = squares[i];
            calls = 0;
            csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
            check_int("ceiling.d2c.teleporter_sensor_geometry", calls, i == 0);
            if (i == 0) {
                check_int("ceiling.d2c.teleporter_sensor_pixel", screen[19 * 320 + 67], 4);
                check_int("ceiling.d2c.teleporter_sensor_field", screen[19 * 320 + 100], 4);
                for (int j = 0; j < 2; ++j)
                    expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
                check_true("ceiling.d2c.teleporter_sensor_rng", random_state == expected);
            }
        }
    }
}

static int test_rebirth_wall_aspect(void *user, int x, int y, int wall, int *lines)
{
    (void)x; (void)y; (void)wall;
    if (lines) *lines = 0;
    return *(int *)user;
}

static void test_native_d2c_explosion_zones(void)
{
    CSB_V1_ViewportConfig cfg;
    uint32_t random_state = UINT32_C(12345);
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    struct ExplosionList_Compat explosions = {0};
    uint8_t raw[512] = {0}, grid[49], screen[320 * 200];
    TestRuntimeSpritePlacementCapture receipt = {0};
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw + 240, 0x20, 98);
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = 240 + i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_EXPLOSION] = 1;
    dungeon.thing_data_bases[THING_TYPE_EXPLOSION] = 200;
    write_fixture_u16(raw, 120, (uint16_t)(THING_TYPE_EXPLOSION << 10));
    write_fixture_u16(raw, 200, THING_ENDOFLIST);
    explosions.count = 1;
    explosions.entries[0].reserved0 = 1;
    explosions.entries[0].slotIndex = 0;
    explosions.entries[0].mapX = 3;
    explosions.entries[0].mapY = 1;
    explosions.entries[0].cell = 0;
    explosions.entries[0].explosionType = C040_EXPLOSION_SMOKE;
    explosions.entries[0].maxFrames = 5;
    raw[240 + 3 * 7 + 1] = 0x30;
    raw[289 + 3 * 7 + 1] = 0x48;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_d2c_ceiling_graphic;
    cfg.floor_pit_geometry_callback = test_d2c_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    cfg.runtime_explosions = &explosions;
    cfg.explosion_sprite_drawer = test_explosion_sprite_drawer;
    cfg.explosion_sprite_user = &receipt;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    for (int dir = 0; dir < 4; ++dir) {
        for (int cell = 0; cell < 4; ++cell) {
            runtime.party_dir = dir;
            csb_v1_viewport_runtime_map_from_relative(dir, 3, 3, 2, 0,
                &explosions.entries[0].mapX, &explosions.entries[0].mapY);
            explosions.entries[0].centered = 0;
            explosions.entries[0].cell = (cell + dir) & 3;
            memset(&receipt, 0, sizeof(receipt));
            csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
            /* Test placement via the public callback for D2C in all
             * orientations, independent of the fixture's map layout. */
            {
                CSB_V1_ViewportRuntimeExplosionOverlayPlacement placement;
                int mx, my;
                csb_v1_viewport_runtime_map_from_relative(dir, 3, 3, 2, 0, &mx, &my);
                check_int("explosion.d2c.placement",
                    csb_v1_viewport_runtime_explosion_overlay_placement(
                        dir, 3, 3, mx, my, (cell + dir) & 3, &placement), 1);
            }
            check_int("explosion.d2c.side_zone", receipt.source_zone,
                    (cell == 0 || cell == 3) ? 3047 : 3048);
        }
    }
    /* F0115 G0216[D2]=21, F0114 rounds down to even and bounds 4..32. */
    for (int j = 0; j < 5; ++j) {
        static const int attacks[] = {0, 48, 96, 160, 255};
        static const int scales[] = {4, 4, 6, 12, 20};
        runtime.party_dir = 0;
        explosions.entries[0].centered = 1;
        explosions.entries[0].cell = EXPLOSION_CELL_CENTERED;
        explosions.entries[0].mapX = 3;
        explosions.entries[0].mapY = 1;
        explosions.entries[0].attack = attacks[j];
        memset(&receipt, 0, sizeof(receipt));
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("explosion.d2c.native_scale", receipt.f31_native_scale, scales[j]);
    }
    for (unsigned int seed = 0; seed < 16; ++seed) {
        uint32_t expected = seed * UINT32_C(0x1020304) + 1;
        random_state = expected;
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
        int flip = (int)((expected >> 8) & 3u);
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
        memset(&receipt, 0, sizeof(receipt));
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("explosion.d2c.f31_bitmap_flip", receipt.f31_bitmap_flip, flip);
        check_true("explosion.d2c.f31_flip_rng", random_state == expected);
    }
    {
        static const int types[] = {C000_EXPLOSION_FIREBALL, 1,
            C006_EXPLOSION_POISON_BOLT, C007_EXPLOSION_POISON_CLOUD, C040_EXPLOSION_SMOKE};
        static const int graphics[] = {486, 487, 488, 488, 488};
        for (int i = 0; i < 5; ++i) {
            explosions.entries[0].explosionType = types[i];
            memset(&receipt, 0, sizeof(receipt));
            csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
            check_int("explosion.d2c.f31_native_graphic", receipt.graphic_index, graphics[i]);
        }
        explosions.entries[0].explosionType = C040_EXPLOSION_SMOKE;
    }
    for (int dir = 0; dir < 4; ++dir) {
        runtime.party_dir = dir;
        csb_v1_viewport_runtime_map_from_relative(dir, 3, 3, 1, 0,
            &explosions.entries[0].mapX, &explosions.entries[0].mapY);
        for (int cell = 0; cell < 4; ++cell) {
            explosions.entries[0].centered = 0;
            explosions.entries[0].cell = (cell + dir) & 3;
            explosions.entries[0].attack = 96;
            random_state = UINT32_C(12345);
            uint32_t expected = random_state * UINT32_C(0xbb40e62d) + UINT32_C(11);
            int flip = (int)((expected >> 8) & 3u);
            expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
            memset(&receipt, 0, sizeof(receipt));
            csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
            check_int("explosion.d1c.zone", receipt.source_zone, cell == 0 || cell == 3 ? 3053 : 3054);
            check_int("explosion.d1c.row", receipt.source_zone_row, 11);
            check_int("explosion.d1c.scale", receipt.f31_native_scale, 12);
            check_int("explosion.d1c.graphic", receipt.graphic_index, 488);
            check_int("explosion.d1c.flip", receipt.f31_bitmap_flip, flip);
            check_true("explosion.d1c.rng", random_state == expected);
        }
        explosions.entries[0].centered = 1;
        explosions.entries[0].cell = EXPLOSION_CELL_CENTERED;
        memset(&receipt, 0, sizeof(receipt));
        csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
        check_int("explosion.d1c.center_zone", receipt.source_zone, 3025);
    }
    runtime.party_dir = 0;
    explosions.entries[0].mapX = 3;
    explosions.entries[0].mapY = 1;
    for (int dir = 0; dir < 4; ++dir) {
        runtime.party_dir = dir;
        for (int side = -1; side <= 1; side += 2) {
            csb_v1_viewport_runtime_map_from_relative(dir, 3, 3, 1, side,
                &explosions.entries[0].mapX, &explosions.entries[0].mapY);
            for (int cell = 0; cell < 4; ++cell) {
                explosions.entries[0].centered = 0;
                explosions.entries[0].cell = (cell + dir) & 3;
                explosions.entries[0].attack = 96;
                random_state = UINT32_C(12345);
                memset(&receipt, 0, sizeof(receipt));
                csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
                int row = side < 0 ? 12 : 13;
                check_int("explosion.d1side.zone", receipt.source_zone,
                    3031 + 2 * row + ((cell == 0 || cell == 3) ? 0 : 1));
                check_int("explosion.d1side.row", receipt.source_zone_row, row);
                check_int("explosion.d1side.scale", receipt.f31_native_scale, 12);
                check_int("explosion.d1side.graphic", receipt.graphic_index, 488);
            }
            explosions.entries[0].centered = 1;
            explosions.entries[0].cell = EXPLOSION_CELL_CENTERED;
            memset(&receipt, 0, sizeof(receipt));
            csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
            check_int("explosion.d1side.center", receipt.source_zone, side < 0 ? 3026 : 3027);
        }
    }
    for (int dir = 0; dir < 4; ++dir) {
        runtime.party_dir = dir;
        for (int side = -1; side <= 1; side += 2) {
            csb_v1_viewport_runtime_map_from_relative(dir, 3, 3, 2, side,
                &explosions.entries[0].mapX, &explosions.entries[0].mapY);
            for (int cell = 0; cell < 4; ++cell) {
                explosions.entries[0].centered = 0;
                explosions.entries[0].cell = (cell + dir) & 3;
                explosions.entries[0].attack = 96;
                random_state = UINT32_C(12345);
                memset(&receipt, 0, sizeof(receipt));
                csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
                int row = side < 0 ? 9 : 10;
                check_int("explosion.d2side.zone", receipt.source_zone,
                    3031 + 2 * row + ((cell == 0 || cell == 3) ? 0 : 1));
                check_int("explosion.d2side.row", receipt.source_zone_row, row);
                check_int("explosion.d2side.scale", receipt.f31_native_scale, 6);
                check_int("explosion.d2side.graphic", receipt.graphic_index, 488);
            }
            explosions.entries[0].centered = 1;
            explosions.entries[0].cell = EXPLOSION_CELL_CENTERED;
            memset(&receipt, 0, sizeof(receipt));
            csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
            check_int("explosion.d2side.center", receipt.source_zone, side < 0 ? 3023 : 3024);
        }
    }
    /* F0115: G2034 D3C/L/R rows 3/4/5 and G0216[D3]=14.
     * Check both centered and each relative cell through the public renderer. */
    for (int dir = 0; dir < 4; ++dir) {
        runtime.party_dir = dir;
        for (int side = -1; side <= 1; ++side) {
            int row = side < 0 ? 4 : side > 0 ? 5 : 3;
            csb_v1_viewport_runtime_map_from_relative(dir, 3, 3, 3, side,
                &explosions.entries[0].mapX, &explosions.entries[0].mapY);
            for (int cell = 0; cell < 4; ++cell) {
                explosions.entries[0].centered = 0;
                explosions.entries[0].cell = (cell + dir) & 3;
                explosions.entries[0].attack = 96;
                random_state = UINT32_C(12345);
                uint32_t expected = random_state * UINT32_C(0xbb40e62d) + UINT32_C(11);
                int flip = (int)((expected >> 8) & 3u);
                expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
                memset(&receipt, 0, sizeof(receipt));
                csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
                check_int("explosion.d3.zone", receipt.source_zone,
                    3031 + 2 * row + ((cell == 0 || cell == 3) ? 0 : 1));
                check_int("explosion.d3.row", receipt.source_zone_row, row);
                check_int("explosion.d3.scale", receipt.f31_native_scale, 4);
                check_int("explosion.d3.graphic", receipt.graphic_index, 488);
                check_int("explosion.d3.flip", receipt.f31_bitmap_flip, flip);
                check_true("explosion.d3.rng", random_state == expected);
            }
            explosions.entries[0].centered = 1;
            explosions.entries[0].cell = EXPLOSION_CELL_CENTERED;
            memset(&receipt, 0, sizeof(receipt));
            csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
            check_int("explosion.d3.center", receipt.source_zone, 3014 + row);
        }
    }
    /* F0115 G2034 D3L2/R2 rows 6/7. Absolute thing cells
     * must be mapped relative to direction before selecting C3031. */
    for (int dir = 0; dir < 4; ++dir) {
        runtime.party_dir = dir;
        for (int side = -2; side <= 2; side += 4) {
            int row = side < 0 ? 6 : 7;
            csb_v1_viewport_runtime_map_from_relative(dir, 3, 3, 3, side,
                &explosions.entries[0].mapX, &explosions.entries[0].mapY);
            for (int cell = 0; cell < 4; ++cell) {
                explosions.entries[0].centered = 0;
                explosions.entries[0].cell = (cell + dir) & 3;
                explosions.entries[0].attack = 96;
                random_state = UINT32_C(12345);
                uint32_t expected = random_state * UINT32_C(0xbb40e62d) + UINT32_C(11);
                int flip = (int)((expected >> 8) & 3u);
                expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
                memset(&receipt, 0, sizeof(receipt));
                csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
                check_int("explosion.d3outer.zone", receipt.source_zone,
                    3031 + 2 * row + ((cell == 0 || cell == 3) ? 0 : 1));
                check_int("explosion.d3outer.row", receipt.source_zone_row, row);
                check_int("explosion.d3outer.scale", receipt.f31_native_scale, 4);
                check_int("explosion.d3outer.graphic", receipt.graphic_index, 488);
                check_int("explosion.d3outer.flip", receipt.f31_bitmap_flip, flip);
                check_true("explosion.d3outer.rng", random_state == expected);
            }
            explosions.entries[0].centered = 1;
            explosions.entries[0].cell = EXPLOSION_CELL_CENTERED;
            memset(&receipt, 0, sizeof(receipt));
            csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
            check_int("explosion.d3outer.center", receipt.source_zone, 3014 + row);
            check_int("explosion.d3outer.center_scale", receipt.f31_native_scale, 4);
        }
    }
    {
        int ordinal = 2; /* graphic 1, the alcove of G0192 */
        cfg.wall_aspect_callback = test_rebirth_wall_aspect;
        cfg.wall_aspect_user_data = &ordinal;
        for (int dir = 0; dir < 4; ++dir) {
            runtime.party_dir = dir;
            csb_v1_viewport_runtime_map_from_relative(dir, 3, 3, 1, 0,
                &explosions.entries[0].mapX, &explosions.entries[0].mapY);
            int offset = 240 + explosions.entries[0].mapX * 7 + explosions.entries[0].mapY;
            raw[offset] = 0;
            explosions.entries[0].centered = 0;
            for (int step = 1; step <= 2; ++step) {
              explosions.entries[0].explosionType = step == 1 ?
                  C100_EXPLOSION_REBIRTH_STEP1 : C101_EXPLOSION_REBIRTH_STEP2;
              for (int cell = 0; cell < 4; ++cell) {
                explosions.entries[0].cell = (cell + dir) & 3;
                random_state = UINT32_C(12345);
                uint32_t expected = random_state;
                if (cell == 2) expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
                memset(&receipt, 0, sizeof(receipt));
                csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
                check_int("explosion.rebirth.d1c.calls", receipt.calls, cell == 2);
                if (cell == 2) {
                    check_int("explosion.rebirth.d1c.zone", receipt.source_zone, step == 1 ? 3006 : 3013);
                    check_int("explosion.rebirth.d1c.scale", receipt.f31_native_scale, step == 1 ? 32 : 24);
                    check_int("explosion.rebirth.d1c.graphic", receipt.graphic_index, step == 1 ? 464 : 486);
                }
                check_true("explosion.rebirth.d1c.rng", random_state == expected);
            }
            }
            ordinal = 0;
            memset(&receipt, 0, sizeof(receipt));
            csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
            check_int("explosion.rebirth.d1c.no_alcove", receipt.calls, 0);
            /* PROJEXPL.C F0225 puts the fuse explosion into the wall ahead:
             * seen in an alcove, never on a plain wall. */
            explosions.entries[0].explosionType = DM1_EXPLOSION_HARM_NON_MATERIAL;
            explosions.entries[0].centered = 1;
            explosions.entries[0].cell = EXPLOSION_CELL_CENTERED;
            for (ordinal = 0; ordinal <= 2; ordinal += 2) {
                random_state = UINT32_C(12345);
                memset(&receipt, 0, sizeof(receipt));
                csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
                check_int("explosion.fuse.d1c.calls", receipt.calls, ordinal != 0);
                check_true("explosion.fuse.d1c.rng",
                    (random_state == UINT32_C(12345)) == (ordinal == 0));
                if (ordinal) check_int("explosion.fuse.d1c.zone", receipt.source_zone, 3014 + 11);
            }
            ordinal = 2;
            raw[offset] = 0x20;
        }
        cfg.wall_aspect_callback = NULL;
        cfg.wall_aspect_user_data = NULL;
        explosions.entries[0].explosionType = C040_EXPLOSION_SMOKE;
    }
    {
        int ordinal = 2;
        cfg.wall_aspect_callback = test_rebirth_wall_aspect;
        cfg.wall_aspect_user_data = &ordinal;
        for (int dir = 0; dir < 4; ++dir) {
            runtime.party_dir = dir;
            csb_v1_viewport_runtime_map_from_relative(dir, 3, 3, 2, 0,
                &explosions.entries[0].mapX, &explosions.entries[0].mapY);
            int offset = 240 + explosions.entries[0].mapX * 7 + explosions.entries[0].mapY;
            raw[offset] = 0;
            explosions.entries[0].centered = 0;
            for (int step = 1; step <= 2; ++step) {
              explosions.entries[0].explosionType = step == 1 ?
                  C100_EXPLOSION_REBIRTH_STEP1 : C101_EXPLOSION_REBIRTH_STEP2;
              for (int cell = 0; cell < 4; ++cell) {
                explosions.entries[0].cell = (cell + dir) & 3;
                random_state = UINT32_C(12345);
                uint32_t expected = random_state;
                if (cell == 2) expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
                memset(&receipt, 0, sizeof(receipt));
                csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
                check_int("explosion.rebirth.d2c.calls", receipt.calls, cell == 2);
                if (cell == 2) {
                    check_int("explosion.rebirth.d2c.zone", receipt.source_zone, step == 1 ? 3003 : 3010);
                    check_int("explosion.rebirth.d2c.scale", receipt.f31_native_scale, step == 1 ? 20 : 16);
                    check_int("explosion.rebirth.d2c.graphic", receipt.graphic_index, step == 1 ? 464 : 486);
                }
                check_true("explosion.rebirth.d2c.rng", random_state == expected);
            }
            }
            ordinal = 0;
            memset(&receipt, 0, sizeof(receipt));
            csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
            check_int("explosion.rebirth.d2c.no_alcove", receipt.calls, 0);
            ordinal = 2;
            raw[offset] = 0x20;
        }
        cfg.wall_aspect_callback = NULL;
        cfg.wall_aspect_user_data = NULL;
        explosions.entries[0].explosionType = C040_EXPLOSION_SMOKE;
    }
    {
        int ordinal = 2;
        cfg.wall_aspect_callback = test_rebirth_wall_aspect;
        cfg.wall_aspect_user_data = &ordinal;
        for (int dir = 0; dir < 4; ++dir) {
            runtime.party_dir = dir;
            csb_v1_viewport_runtime_map_from_relative(dir, 3, 3, 1, 0,
                &explosions.entries[0].mapX, &explosions.entries[0].mapY);
            int offset = 240 + explosions.entries[0].mapX * 7 + explosions.entries[0].mapY;
            raw[offset] = 0;
            explosions.entries[0].centered = 0;
            for (int step = 1; step <= 2; ++step) {
              explosions.entries[0].explosionType = step == 1 ?
                  C100_EXPLOSION_REBIRTH_STEP1 : C101_EXPLOSION_REBIRTH_STEP2;
              for (int cell = 0; cell < 4; ++cell) {
                explosions.entries[0].cell = (cell + dir) & 3;
                random_state = UINT32_C(12345);
                uint32_t expected = random_state;
                if (cell == 2) expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
                memset(&receipt, 0, sizeof(receipt));
                csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
                check_int("explosion.rebirth.d1c.calls", receipt.calls, cell == 2);
                if (cell == 2) {
                    check_int("explosion.rebirth.d1c.zone", receipt.source_zone, step == 1 ? 3006 : 3013);
                    check_int("explosion.rebirth.d1c.scale", receipt.f31_native_scale, step == 1 ? 32 : 24);
                    check_int("explosion.rebirth.d1c.graphic", receipt.graphic_index, step == 1 ? 464 : 486);
                }
                check_true("explosion.rebirth.d1c.rng", random_state == expected);
            }
            }
            ordinal = 0;
            memset(&receipt, 0, sizeof(receipt));
            csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
            check_int("explosion.rebirth.d1c.no_alcove", receipt.calls, 0);
            ordinal = 2;
            raw[offset] = 0x20;
        }
        cfg.wall_aspect_callback = NULL;
        cfg.wall_aspect_user_data = NULL;
        explosions.entries[0].explosionType = C040_EXPLOSION_SMOKE;
    }
    {
        int ordinal = 2;
        cfg.wall_aspect_callback = test_rebirth_wall_aspect;
        cfg.wall_aspect_user_data = &ordinal;
        /* G2029: an alcove beside the middle column has its own place. */
        for (int depth = 2; depth <= 3; ++depth)
        for (int side = -1; side <= 1; ++side)
        for (int dir = 0; dir < 4; ++dir) {
            const int row = (3 - depth) * 3 + (side < 0 ? 1 : side > 0 ? 2 : 0);
            runtime.party_dir = dir;
            csb_v1_viewport_runtime_map_from_relative(dir, 3, 3, depth, side,
                &explosions.entries[0].mapX, &explosions.entries[0].mapY);
            int offset = 240 + explosions.entries[0].mapX * 7 + explosions.entries[0].mapY;
            raw[offset] = 0;
            explosions.entries[0].centered = 0;
            for (int step = 1; step <= 2; ++step) {
              explosions.entries[0].explosionType = step == 1 ?
                  C100_EXPLOSION_REBIRTH_STEP1 : C101_EXPLOSION_REBIRTH_STEP2;
              for (int cell = 0; cell < 4; ++cell) {
                explosions.entries[0].cell = (cell + dir) & 3;
                random_state = UINT32_C(12345);
                uint32_t expected = random_state;
                if (cell == 2) expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
                memset(&receipt, 0, sizeof(receipt));
                csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
                check_int("explosion.rebirth.side.calls", receipt.calls, cell == 2);
                if (cell == 2) {
                    check_int("explosion.rebirth.side.zone", receipt.source_zone, step == 1 ? 3000 + row : 3007 + row);
                    check_int("explosion.rebirth.side.scale", receipt.f31_native_scale,
                              step == 1 ? (depth == 3 ? 15 : 20) : (depth == 3 ? 12 : 16));
                    check_int("explosion.rebirth.side.graphic", receipt.graphic_index, step == 1 ? 464 : 486);
                }
                check_true("explosion.rebirth.side.rng", random_state == expected);
            }
            }
            ordinal = 0;
            memset(&receipt, 0, sizeof(receipt));
            csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
            check_int("explosion.rebirth.side.no_alcove", receipt.calls, 0);
            ordinal = 2;
            raw[offset] = 0x20;
        }
        cfg.wall_aspect_callback = NULL;
        cfg.wall_aspect_user_data = NULL;
        explosions.entries[0].explosionType = C040_EXPLOSION_SMOKE;
    }
    /* F0115 G2034 maps D4C/L/R to rows 0/1/2; G0216[D4]=9.
     * D4 scans the entire thing list for explosions after the back-left pass. */
    for (int dir = 0; dir < 4; ++dir) {
        runtime.party_dir = dir;
        for (int side = -1; side <= 1; ++side) {
            int row = side < 0 ? 1 : side > 0 ? 2 : 0;
            csb_v1_viewport_runtime_map_from_relative(dir, 3, 3, 4, side,
                &explosions.entries[0].mapX, &explosions.entries[0].mapY);
            for (int cell = 0; cell < 4; ++cell) {
                explosions.entries[0].centered = 0;
                explosions.entries[0].cell = (cell + dir) & 3;
                explosions.entries[0].attack = 255;
                random_state = UINT32_C(12345);
                uint32_t expected = random_state * UINT32_C(0xbb40e62d) + UINT32_C(11);
                int flip = (int)((expected >> 8) & 3u);
                expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
                memset(&receipt, 0, sizeof(receipt));
                csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
                check_int("explosion.d4.zone", receipt.source_zone,
                    3031 + 2 * row + ((cell == 0 || cell == 3) ? 0 : 1));
                check_int("explosion.d4.row", receipt.source_zone_row, row);
                check_int("explosion.d4.scale", receipt.f31_native_scale, 8);
                check_int("explosion.d4.graphic", receipt.graphic_index, 488);
                check_int("explosion.d4.flip", receipt.f31_bitmap_flip, flip);
                check_true("explosion.d4.rng", random_state == expected);
            }
            explosions.entries[0].centered = 1;
            explosions.entries[0].cell = EXPLOSION_CELL_CENTERED;
            memset(&receipt, 0, sizeof(receipt));
            csb_v1_viewport_render_frame(&cfg, dir, 3, 3);
            check_int("explosion.d4.center", receipt.source_zone, 3014 + row);
            check_int("explosion.d4.center_scale", receipt.f31_native_scale, 8);
        }
    }
    runtime.party_dir = 0;
    explosions.entries[0].mapX = 3;
    explosions.entries[0].mapY = 1;
    explosions.entries[0].centered = 1;
    explosions.entries[0].cell = EXPLOSION_CELL_CENTERED;
    explosions.entries[0].attack = 255;
    runtime.variant_id = CSB_V1_VARIANT_ST20_EN;
    memset(&receipt, 0, sizeof(receipt));
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("explosion.d2c.non_fmtowns_scale", receipt.f31_native_scale, 0);
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_JA;
    memset(&receipt, 0, sizeof(receipt));
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("explosion.d2c.japanese_scale", receipt.f31_native_scale, 20);
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.party_dir = 0;
    explosions.entries[0].mapX = 3;
    explosions.entries[0].mapY = 1;
    explosions.entries[0].centered = 1;
    explosions.entries[0].cell = EXPLOSION_CELL_CENTERED;
    memset(&receipt, 0, sizeof(receipt));
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("explosion.d2c.center_zone", receipt.source_zone, 3022);
    check_int("explosion.d2c.row", receipt.source_zone_row, 8);
}

static int test_d2c_foreground_projectile(
    void *user, const CSB_V1_ViewportRuntimeProjectileSpriteBlit *blit,
    uint8_t *screen, int stride)
{
    TestCeilingObjectReceipt *receipt = user;
    if (blit->source_zone != 2922) return 0; /* G2028[D2C] is 5 */
    ++receipt->calls;
    receipt->saw_ceiling = screen[19 * stride + 67] == 7;
    screen[19 * stride + 67] = 9;
    return 1;
}

static void test_native_d2c_visible_teleporter_projectile(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[512] = {0}, grid[49], screen[320 * 200];
    struct ProjectileList_Compat projectiles = {0};
    TestCeilingObjectReceipt receipt = {0};
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw + 240, 0x20, 98);
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = 240 + i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_PROJECTILE] = 1;
    dungeon.thing_data_bases[THING_TYPE_PROJECTILE] = 200;
    write_fixture_u16(raw, 120, (uint16_t)(THING_TYPE_PROJECTILE << 10));
    write_fixture_u16(raw, 200, THING_ENDOFLIST);
    projectiles.count = 1;
    projectiles.entries[0].reserved3 = 1;
    projectiles.entries[0].slotIndex = 0;
    projectiles.entries[0].mapX = 3;
    projectiles.entries[0].mapY = 1;
    projectiles.entries[0].cell = 2;
    projectiles.entries[0].projectileSubtype = 0;
    projectiles.entries[0].reserved1 = THING_NONE;

    raw[289 + 3 * 7 + 1] = 0x48;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    uint32_t random_state = UINT32_C(12345), expected = random_state;
    cfg.field_random_state = &random_state;
    cfg.runtime_projectiles = &projectiles;
    cfg.projectile_sprite_drawer = test_d2c_foreground_projectile;
    cfg.projectile_sprite_user = &receipt;
    cfg.graphic_provider_callback = test_d2c_ceiling_field_graphic;
    cfg.floor_pit_geometry_callback = test_d2c_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    /* F0121 draws the ceiling and things before its visible field. */
    {
        static const uint8_t squares[] = {0xbc};
        for (size_t i = 0; i < sizeof(squares); ++i) {
            raw[240 + 3 * 7 + 1] = grid[3 * 7 + 1] = squares[i];
            calls = 0;
            memset(&receipt, 0, sizeof(receipt));
            csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
            check_int("ceiling.d2c.teleporter_projectile_geometry", calls, i == 0);
            if (i == 0) {
                check_int("ceiling.d2c.teleporter_projectile_once", receipt.calls, 1);
                check_int("ceiling.d2c.teleporter_projectile_saw_ceiling", receipt.saw_ceiling, 1);
                check_int("ceiling.d2c.teleporter_projectile_pixel", screen[19 * 320 + 67], 4);
                check_int("ceiling.d2c.teleporter_projectile_field", screen[19 * 320 + 100], 4);
                for (int j = 0; j < 2; ++j)
                    expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
                check_true("ceiling.d2c.teleporter_projectile_rng", random_state == expected);
            }
        }
    }
}

static int test_d2c_foreground_group(
    void *user, const CSB_V1_ViewportRuntimeGroupSpriteBlit *blit,
    uint8_t *screen, int stride)
{
    TestCeilingObjectReceipt *receipt = user;
    (void)blit;
    ++receipt->calls;
    receipt->saw_ceiling = screen[19 * stride + 67] == 7;
    screen[19 * stride + 67] = 9;
    return 1;
}

static void test_native_d2c_ceiling_before_group(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[512] = {0}, grid[49], screen[320 * 200];
    TestCeilingObjectReceipt receipt = {0};
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw + 240, 0x20, 98);
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = 240 + i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_GROUP] = 1;
    dungeon.thing_data_bases[THING_TYPE_GROUP] = 200;
    write_fixture_u16(raw, 120, (uint16_t)(THING_TYPE_GROUP << 10));
    write_fixture_u16(raw, 200, THING_ENDOFLIST);
    raw[204] = 6;
    raw[205] = 0x08;
    write_fixture_u16(raw, 210, 0);
    raw[240 + 3 * 7 + 1] = 0x30;
    raw[289 + 3 * 7 + 1] = 0x48;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d2c_ceiling_graphic;
    cfg.floor_pit_geometry_callback = test_d2c_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    cfg.group_sprite_drawer_source_bound = 1;
    cfg.group_sprite_drawer = test_d2c_foreground_group;
    cfg.group_sprite_user = &receipt;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d2c.group_geometry", calls, 1);
    check_int("ceiling.d2c.group_once", receipt.calls, 1);
    check_int("ceiling.d2c.group_saw_ceiling", receipt.saw_ceiling, 1);
    check_int("ceiling.d2c.group_over_ceiling", screen[19 * 320 + 67], 9);
}

static int test_d2c_foreground_explosion(
    void *user, const CSB_V1_ViewportRuntimeExplosionSpriteBlit *blit,
    uint8_t *screen, int stride)
{
    TestCeilingObjectReceipt *receipt = user;
    (void)blit;
    ++receipt->calls;
    receipt->saw_ceiling = screen[19 * stride + 67] == 7;
    screen[19 * stride + 67] = 9;
    return 1;
}

static void test_native_d2c_ceiling_before_explosion(void)
{
    CSB_V1_ViewportConfig cfg;
    uint32_t random_state = UINT32_C(12345);
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    struct ExplosionList_Compat explosions = {0};
    uint8_t raw[512] = {0}, grid[49], screen[320 * 200];
    TestCeilingObjectReceipt receipt = {0};
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw + 240, 0x20, 98);
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = 240 + i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_EXPLOSION] = 1;
    dungeon.thing_data_bases[THING_TYPE_EXPLOSION] = 200;
    write_fixture_u16(raw, 120, (uint16_t)(THING_TYPE_EXPLOSION << 10));
    write_fixture_u16(raw, 200, THING_ENDOFLIST);
    explosions.count = 1;
    explosions.entries[0].reserved0 = 1;
    explosions.entries[0].slotIndex = 0;
    explosions.entries[0].mapX = 3;
    explosions.entries[0].mapY = 1;
    explosions.entries[0].cell = EXPLOSION_CELL_CENTERED;
    explosions.entries[0].explosionType = C040_EXPLOSION_SMOKE;
    explosions.entries[0].maxFrames = 5;
    raw[240 + 3 * 7 + 1] = 0x30;
    raw[289 + 3 * 7 + 1] = 0x48;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_d2c_ceiling_graphic;
    cfg.floor_pit_geometry_callback = test_d2c_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    cfg.runtime_explosions = &explosions;
    cfg.explosion_sprite_drawer = test_d2c_foreground_explosion;
    cfg.explosion_sprite_user = &receipt;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d2c.explosion_geometry", calls, 1);
    check_int("ceiling.d2c.explosion_once", receipt.calls, 1);
    check_int("ceiling.d2c.explosion_saw_ceiling", receipt.saw_ceiling, 1);
    check_int("ceiling.d2c.explosion_over_ceiling", screen[19 * 320 + 67], 9);
}


static void test_native_d2c_ceiling_before_projectile(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    struct ProjectileList_Compat projectiles = {0};
    uint8_t raw[512] = {0}, grid[49], screen[320 * 200];
    TestCeilingObjectReceipt receipt = {0};
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw + 240, 0x20, 98);
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = 240 + i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_PROJECTILE] = 1;
    dungeon.thing_data_bases[THING_TYPE_PROJECTILE] = 200;
    write_fixture_u16(raw, 120, (uint16_t)(THING_TYPE_PROJECTILE << 10));
    write_fixture_u16(raw, 200, THING_ENDOFLIST);
    projectiles.count = 1;
    projectiles.entries[0].reserved3 = 1;
    projectiles.entries[0].slotIndex = 0;
    projectiles.entries[0].mapX = 3;
    projectiles.entries[0].mapY = 1;
    projectiles.entries[0].cell = 2;
    projectiles.entries[0].projectileSubtype = 0;
    projectiles.entries[0].reserved1 = THING_NONE;
    raw[240 + 3 * 7 + 1] = 0x30;
    raw[289 + 3 * 7 + 1] = 0x48;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d2c_ceiling_graphic;
    cfg.floor_pit_geometry_callback = test_d2c_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    cfg.runtime_projectiles = &projectiles;
    cfg.projectile_sprite_drawer = test_d2c_foreground_projectile;
    cfg.projectile_sprite_user = &receipt;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d2c.projectile_geometry", calls, 1);
    check_int("ceiling.d2c.projectile_once", receipt.calls, 1);
    check_int("ceiling.d2c.projectile_saw_ceiling", receipt.saw_ceiling, 1);
    check_int("ceiling.d2c.projectile_over_ceiling", screen[19 * 320 + 67], 9);
}

static void test_native_d0c_ceiling_pit(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[98], grid[49], screen[320 * 200], closed_pixel;
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_ceiling_pit_graphic;
    cfg.floor_pit_geometry_callback = test_ceiling_pit_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    raw[49 + 3 * 7 + 3] = 0x48;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d0c.geometry", calls, 1);
    check_int("ceiling.d0c.native_pixel", screen[27], 7);
    closed_pixel = screen[28];
    check_true("ceiling.d0c.transparent", closed_pixel != 10);
    raw[49 + 3 * 7 + 3] = 0x40;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d0c.closed_no_geometry", calls, 1);
    /* F0127 draws the upper ceiling after the current square's pit. */
    raw[3 * 7 + 3] = 0x48;
    grid[3 * 7 + 3] = 0x48;
    raw[49 + 3 * 7 + 3] = 0x48;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d0c.over_pit.geometry", calls, 1);
    check_int("ceiling.d0c.over_pit.pixel", screen[27], 7);
    raw[3 * 7 + 3] |= 0x10;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d0c.pit_with_things", calls, 1);
    /* F0127 draws the ceiling for both stair orientations. F0172
     * selects front when bit 3 differs from the facing parity. */
    raw[3 * 7 + 3] = 0x68;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d0c.front_stairs.geometry", calls, 1);
    check_int("ceiling.d0c.front_stairs.pixel", screen[27], 7);
    raw[3 * 7 + 3] = 0x60;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d0c.side_stairs.geometry", calls, 1);
    raw[3 * 7 + 3] = 0x78;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d0c.stairs_with_things", calls, 1);
    /* F0127 reaches F0112 for both fakewall states. A fakewall can
     * close while the party occupies this square. */
    raw[3 * 7 + 3] = 0xc4;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d0c.open_fakewall.geometry", calls, 1);
    check_int("ceiling.d0c.open_fakewall.pixel", screen[27], 7);
    raw[3 * 7 + 3] = 0xc0;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d0c.closed_fakewall.geometry", calls, 1);
    check_int("ceiling.d0c.closed_fakewall.pixel", screen[27], 7);
    /* F0127 draws F0112 before F0115 and the teleporter's F0113 field.
     * Closed/invisible teleporters become corridors in F0172. */
    raw[3 * 7 + 3] = 0xac;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d0c.teleporter.geometry", calls, 1);
    check_int("ceiling.d0c.teleporter.pixel", screen[27], 7);
    raw[3 * 7 + 3] = 0xa8;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d0c.closed_teleporter.geometry", calls, 1);
    raw[3 * 7 + 3] = 0xbc;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d0c.teleporter_with_things", calls, 1);
    /* F0172 normalizes a closed pit to corridor, regardless of its
     * invisible bit. The upper-map open pit remains visible. */
    for (int invisible = 0; invisible <= 1; ++invisible) {
        raw[3 * 7 + 3] = (uint8_t)(0x40 | (invisible ? 0x04 : 0));
        calls = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("ceiling.d0c.closed_pit.geometry", calls, 1);
        check_int("ceiling.d0c.closed_pit.pixel", screen[27], 7);
    }
    {
        uint32_t random_state = UINT32_C(12345);
        raw[3 * 7 + 3] = 0xac;
        cfg.graphic_provider_callback = test_ceiling_and_field_graphic;
        cfg.field_random_state = &random_state;
        calls = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("ceiling.d0c.field_after_ceiling.geometry", calls, 1);
        check_int("ceiling.d0c.field_after_ceiling.pixel", screen[27], 4);
        check_true("ceiling.d0c.field_after_ceiling.rng",
                   random_state != UINT32_C(12345));
    }
}

static int test_d0c_order_graphic(void *user, int index,
    const uint8_t **pixels, int *width, int *height)
{
    static uint8_t frame[32 * 123];
    static const uint8_t pit[] = {7};
    (void)user;
    if (index == 86) {
        memset(frame, 8, sizeof(frame));
        *pixels = frame;
        *width = 32;
        *height = 123;
    } else if (index == 56) {
        *pixels = pit;
        *width = *height = 1;
    } else return 0;
    return 1;
}

static int test_d0c_order_geometry(void *user, int graphic, int zone,
    int width, int height, int *x, int *y)
{
    (void)user;
    if (graphic != 56 || zone != 861 || width != 1 || height != 1) return 0;
    /* Deliberately overlap the D0C frame to expose the layer order. */
    *x = 96;
    *y = 19;
    return 1;
}

static void test_fmtowns_d0c_frame_after_side_pit(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime = {0};
    uint8_t grid[49], aspects[49], screen[320 * 200];
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    grid[3 * 7 + 3] = 0x90;
    aspects[3 * 7 + 3] = 16; /* C16 door side */
    grid[3 * 7 + 2] = 0x48;
    aspects[3 * 7 + 2] = 2;  /* D0L open pit */
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d0c_order_graphic;
    cfg.floor_pit_geometry_callback = test_d0c_order_geometry;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("fmtowns.d0c.frame_over_d0l_pit", screen[19 * 320 + 96], 8);
}

static void test_native_d0c_door_ceiling(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[400] = {0}, grid[49], screen[320 * 200];
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw + 240, 0x20, 98);
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = 240 + i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[0] = 1;
    dungeon.thing_data_bases[0] = 200;
    raw[200] = 0xfe; raw[201] = 0xff;
    raw[240 + 3 * 7 + 3] = 0x90; /* C16 door, door-only list */
    raw[289 + 3 * 7 + 3] = 0x48;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_ceiling_pit_graphic;
    cfg.floor_pit_geometry_callback = test_ceiling_pit_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d0c.door_only.geometry", calls, 1);
    check_int("ceiling.d0c.door_only.pixel", screen[27], 7);
    raw[200] = 0; raw[201] = 4; /* another thing follows the door */
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d0c.door_with_objects", calls, 1);
    raw[200] = 0xfe; raw[201] = 0xff;
    raw[240 + 3 * 7 + 3] = 0x98; /* C17 front door */
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d0c.front_door.geometry", calls, 1);
    check_int("ceiling.d0c.front_door.pixel", screen[27], 7);
    raw[200] = 0; raw[201] = 4;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("ceiling.d0c.front_door_with_objects", calls, 1);
}

static int test_side_teleporter_then_object(
    void *user, const CSB_V1_ViewportRuntimeObjectSpriteBlit *blit,
    uint8_t *screen, int stride)
{
    int *saw_field = user;
    (void)blit;
    *saw_field = screen[60 * stride + 5] == 4;
    screen[60 * stride + 5] = 9;
    return 1;
}

static void test_native_d0_side_teleporter_before_party_object(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[256] = {0}, grid[49], screen[320 * 200];
    uint32_t random_state = UINT32_C(12345), expected = random_state;
    int saw_field = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    dungeon.level_offsets[0] = 100;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.square_first_thing_base = 180;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
    memset(raw + 100, 0x20, 49);
    raw[100 + 2 * 7 + 3] = 0xac;
    raw[100 + 3 * 7 + 3] |= 0x10;
    write_fixture_u16(raw, 180, (uint16_t)(THING_TYPE_WEAPON << 10));
    write_fixture_u16(raw, 0, THING_ENDOFLIST);
    write_fixture_u16(raw, 2, 8);
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_side_teleporter_provider;
    cfg.object_sprite_drawer_source_bound = 1;
    cfg.object_sprite_drawer = test_side_teleporter_then_object;
    cfg.object_sprite_user = &saw_field;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (int i = 0; i < 2; ++i)
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
    check_true("teleporter.d0c_object_saw_side", saw_field);
    check_int("teleporter.d0c_object_preserved", screen[60 * 320 + 5], 9);
    check_true("teleporter.d0c_side_rng_once", random_state == expected);
}

/* F0125/F0126 return on a wall, but the opposite visible
 * teleporter still draws its field. Exercise both orientations. */
static void test_native_d0_wall_teleporter(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[49], grid[49], screen[320 * 200];
    uint32_t random_state;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_side_teleporter_provider;
    for (int side = -1; side <= 1; side += 2) {
        uint32_t expected = UINT32_C(12345);
        memset(raw, 0x20, sizeof(raw));
        memset(grid, 0x20, sizeof(grid));
        memset(screen, 0x55, sizeof(screen));
        raw[(side < 0 ? 2 : 4) * 7 + 3] = 0xac;
        raw[(side < 0 ? 4 : 2) * 7 + 3] = 0;
        grid[(side < 0 ? 4 : 2) * 7 + 3] = 0;
        random_state = expected;
        csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        for (int i = 0; i < 2; ++i)
            expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
        check_int("teleporter.d0.wall_opposite_field", screen[60 * 320 + (side < 0 ? 5 : 205)], 4);
        check_true("teleporter.d0.wall_field_rng_once", random_state == expected);
    }
}

static void test_native_empty_d0_side_teleporters(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[49], grid[49], screen[320 * 200];
    uint32_t random_state = UINT32_C(12345), expected = random_state;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    raw[2 * 7 + 3] = raw[4 * 7 + 3] = 0xac;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_side_teleporter_provider;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (int i = 0; i < 4; ++i)
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
    check_int("teleporter.d0l_field", screen[60 * 320 + 5], 4);
    check_int("teleporter.d0r_field", screen[60 * 320 + 205], 4);
    check_true("teleporter.d0_sides_rng", random_state == expected);
    raw[2 * 7 + 3] = 0xa8;
    random_state = UINT32_C(12345);
    memset(screen, 0x55, sizeof(screen));
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("teleporter.d0r_open_with_left_hidden", screen[60 * 320 + 205], 4);
    /* F0098 clears the native black band before the hidden field pass. */
    check_int("teleporter.d0l_hidden", screen[60 * 320 + 5], 0);
    raw[4 * 7 + 3] = 0xa8;
    random_state = UINT32_C(12345);
    memset(screen, 0x55, sizeof(screen));
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_true("teleporter.d0_hidden_no_rng", random_state == UINT32_C(12345));
}

typedef struct {
    int indices[8];
    int count;
} TestMixedFieldOrder;

static int test_mixed_field_provider(void *user, int index,
                                     const uint8_t **pixels,
                                     int *width, int *height)
{
    TestMixedFieldOrder *order = user;
    static uint8_t teleporter[32 * 32], flux[32 * 32], mask[128 * 128];
    if (!pixels || !width || !height || !order ||
        (index != 76 && index != 77 && index != 75)) return 0;
    if (order->count < 8) order->indices[order->count++] = index;
    memset(teleporter, 4, sizeof(teleporter));
    memset(flux, 3, sizeof(flux));
    memset(mask, 15, sizeof(mask));
    *pixels = index == 76 ? teleporter : index == 77 ? flux : mask;
    *width = *height = index == 75 ? 128 : 32;
    return 1;
}

static void test_native_d0_party_and_side_teleporters(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    TestMixedFieldOrder order = {{0}, 0};
    uint8_t raw[49], grid[49], screen[320 * 200];
    uint32_t random_state = UINT32_C(12345), expected = random_state;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    raw[2 * 7 + 3] = raw[3 * 7 + 3] = raw[4 * 7 + 3] = 0xac;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_mixed_field_provider;
    cfg.graphic_provider_user_data = &order;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (int i = 0; i < 6; ++i)
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
    check_int("party_side_fields.asset_count", order.count, 5);
    check_int("party_side_fields.left", order.indices[0], 76);
    check_int("party_side_fields.left_mask", order.indices[1], 75);
    check_int("party_side_fields.right", order.indices[2], 76);
    check_int("party_side_fields.right_mask", order.indices[3], 75);
    check_int("party_side_fields.party", order.indices[4], 76);
    check_true("party_side_fields.rng", random_state == expected);
}

static void test_native_mixed_d0_fields(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    struct ExplosionList_Compat explosions;
    TestMixedFieldOrder order = {{0}, 0};
    uint8_t raw[49], grid[49], screen[320 * 200];
    uint32_t random_state = UINT32_C(12345), expected = random_state;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(&explosions, 0, sizeof(explosions));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    raw[2 * 7 + 3] = 0x30;
    raw[4 * 7 + 3] = 0xac;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    explosions.entries[0].reserved0 = 1;
    explosions.entries[0].slotIndex = 0;
    explosions.entries[0].explosionType = C050_EXPLOSION_FLUXCAGE;
    explosions.entries[0].mapX = 2;
    explosions.entries[0].mapY = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.runtime_explosions = &explosions;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_mixed_field_provider;
    cfg.graphic_provider_user_data = &order;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (int i = 0; i < 4; ++i)
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
    check_int("mixed_fields.asset_count", order.count, 4);
    check_int("mixed_fields.left_flux", order.indices[0], 77);
    check_int("mixed_fields.left_mask", order.indices[1], 75);
    check_int("mixed_fields.right_teleporter", order.indices[2], 76);
    check_int("mixed_fields.right_mask", order.indices[3], 75);
    check_int("mixed_fields.left_pixel", screen[60 * 320 + 5], 3);
    check_int("mixed_fields.right_pixel", screen[60 * 320 + 205], 4);
    check_true("mixed_fields.rng_order", random_state == expected);
}

static void test_native_reverse_mixed_d0_fields(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    struct ExplosionList_Compat explosions;
    TestMixedFieldOrder order = {{0}, 0};
    uint8_t raw[49], grid[49], screen[320 * 200];
    uint32_t random_state = UINT32_C(12345), expected = random_state;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(&explosions, 0, sizeof(explosions));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    raw[2 * 7 + 3] = 0xac;
    raw[4 * 7 + 3] = 0x30;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    explosions.entries[0].reserved0 = 1;
    explosions.entries[0].slotIndex = 0;
    explosions.entries[0].explosionType = C050_EXPLOSION_FLUXCAGE;
    explosions.entries[0].mapX = 4;
    explosions.entries[0].mapY = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.runtime_explosions = &explosions;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_mixed_field_provider;
    cfg.graphic_provider_user_data = &order;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (int i = 0; i < 4; ++i)
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
    check_int("reverse_mixed_fields.asset_count", order.count, 4);
    check_int("reverse_mixed_fields.left_teleporter", order.indices[0], 76);
    check_int("reverse_mixed_fields.left_mask", order.indices[1], 75);
    check_int("reverse_mixed_fields.right_flux", order.indices[2], 77);
    check_int("reverse_mixed_fields.right_mask", order.indices[3], 75);
    check_int("reverse_mixed_fields.left_pixel", screen[60 * 320 + 5], 4);
    check_int("reverse_mixed_fields.right_pixel", screen[60 * 320 + 205], 3);
    check_true("reverse_mixed_fields.rng_order", random_state == expected);
}

static void test_runtime_projectile_and_explosion_overlays(void)
{
    CSB_V1_ViewportConfig cfg;
    struct ProjectileList_Compat projectiles;
    struct ExplosionList_Compat explosions;
    uint8_t framebuffer[320 * 200];
    int center_offset;

    memset(framebuffer, 0, sizeof(framebuffer));
    memset(&projectiles, 0, sizeof(projectiles));
    memset(&explosions, 0, sizeof(explosions));

    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = framebuffer;
    cfg.viewport_stride = 320;
    cfg.runtime_projectiles = &projectiles;
    cfg.runtime_explosions = NULL;

    projectiles.count = 1;
    projectiles.entries[0].slotIndex = 0;
    projectiles.entries[0].reserved3 = 1;
    projectiles.entries[0].mapIndex = 0;
    projectiles.entries[0].mapX = 1;
    projectiles.entries[0].mapY = 1;
    projectiles.entries[0].cell = 2;
    projectiles.entries[0].direction = 0;
    projectiles.entries[0].reserved1 = 0x1400;

    csb_v1_viewport_render_frame(&cfg, 0, 1, 2);
    center_offset = (DM1_VIEWPORT_SCREEN_Y + 88) * 320 + 112;
    check_int("runtime.projectile_overlay.unbound_no_draw",
              framebuffer[center_offset], 0);
    check_int("runtime.projectile_overlay.default_material_count",
              cfg.runtime_projectile_material_resolved_count, 0);
    check_int("runtime.projectile_overlay.default_no_draw_count",
              cfg.runtime_projectile_marker_drawn_count, 0);

    /* A live PC3.4 M11 session must not replace a missing F0115 projectile
     * bitmap with this data-free diagnostic marker. */
    memset(framebuffer, 0, sizeof(framebuffer));
    cfg.projectile_sprite_drawer_source_bound = 1;
    csb_v1_viewport_render_frame(&cfg, 0, 1, 2);
    check_int("runtime.projectile_overlay.source_bound_no_marker_pixel",
              framebuffer[center_offset], 0);
    check_int("runtime.projectile_overlay.source_bound_no_marker_count",
              cfg.runtime_projectile_marker_drawn_count, 0);
    cfg.projectile_sprite_drawer_source_bound = 0;

    {
        CSB_V1_RuntimeProfile runtime;
        CSB_V1_DungeonData dungeon;
        TestRuntimeThingDrawCapture icon_capture;
        uint8_t raw[16];
        uint16_t dagger = (uint16_t)((THING_TYPE_WEAPON << 10) | 0);
        int icon_offset = (DM1_VIEWPORT_SCREEN_Y + 88 - 8) * 320 +
                          (112 - 8);

        memset(&runtime, 0, sizeof(runtime));
        memset(&dungeon, 0, sizeof(dungeon));
        memset(&icon_capture, 0, sizeof(icon_capture));
        memset(raw, 0, sizeof(raw));
        dungeon.raw_data = raw;
        dungeon.raw_size = (int)sizeof(raw);
        dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
        dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
        write_fixture_u16(raw, 0, THING_ENDOFLIST);
        write_fixture_u16(raw, 2, 8u);
        runtime.dungeon_handle = &dungeon;
        projectiles.entries[0].reserved1 = dagger;

        memset(framebuffer, 0, sizeof(framebuffer));
        cfg.runtime_profile = &runtime;
        cfg.runtime_projectile_material_resolved_count = 0;
        cfg.runtime_projectile_marker_drawn_count = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 1, 2);
        check_int("runtime.projectile_overlay.runtime_material_no_icon_pixel",
                  framebuffer[icon_offset], 0);
        check_int("runtime.projectile_overlay.runtime_material_no_icon_calls",
                  icon_capture.object_icon_calls, 0);
        check_int("runtime.projectile_overlay.runtime_material_count",
                  cfg.runtime_projectile_material_resolved_count, 0);
        check_int("runtime.projectile_overlay.runtime_material_marker_count",
                  cfg.runtime_projectile_marker_drawn_count, 0);
        /* ReDMCSB DUNVIEW.C F0115 routes a positive projectile aspect through
         * T0115015's perspective native object bitmap, not the 16x16 icon
         * atlas. A source-bound M11 route must therefore no-draw while that
         * object projection is unbound. */
        memset(framebuffer, 0, sizeof(framebuffer));
        icon_capture.object_icon_calls = 0;
        cfg.runtime_projectile_material_resolved_count = 0;
        cfg.runtime_projectile_marker_drawn_count = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 1, 2);
        check_int("runtime.projectile_overlay.source_bound_object_no_icon_pixel",
                  framebuffer[icon_offset], 0);
        check_int("runtime.projectile_overlay.source_bound_object_no_icon_calls",
                  icon_capture.object_icon_calls, 0);
        check_int("runtime.projectile_overlay.source_bound_object_no_marker_count",
                  cfg.runtime_projectile_marker_drawn_count, 0);
        cfg.runtime_profile = NULL;
        projectiles.entries[0].reserved1 = 0x1400;
    }

    {
        TestRuntimeSpritePlacementCapture sprite_capture;
        memset(&sprite_capture, 0, sizeof(sprite_capture));
        memset(framebuffer, 0, sizeof(framebuffer));
        cfg.projectile_sprite_drawer = test_projectile_sprite_drawer;
        cfg.projectile_sprite_user = &sprite_capture;
        cfg.runtime_projectile_sprite_drawn_count = 0;
        cfg.runtime_projectile_material_resolved_count = 0;
        cfg.runtime_projectile_marker_drawn_count = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 1, 2);
        check_int("runtime.projectile_sprite.center",
                  framebuffer[(DM1_VIEWPORT_SCREEN_Y + 47) * 320 + 148], 0x05);
        check_int("runtime.projectile_sprite.calls", sprite_capture.calls, 1);
        check_int("runtime.projectile_sprite.forward",
                  sprite_capture.forward, 1);
        check_int("runtime.projectile_sprite.cell",
                  sprite_capture.view_cell, 2);
        check_int("runtime.projectile_sprite.source_zone",
                  sprite_capture.source_zone, 2934);
        check_int("runtime.projectile_sprite.source_row",
                  sprite_capture.source_zone_row, 8);
        check_int("runtime.projectile_sprite.rect_x",
                  sprite_capture.sprite_x, 0);
        check_int("runtime.projectile_sprite.rect_y",
                  sprite_capture.sprite_y, 33);
        check_int("runtime.projectile_sprite.rect_w",
                  sprite_capture.sprite_w, 224);
        check_int("runtime.projectile_sprite.rect_h",
                  sprite_capture.sprite_h, 136);
        check_int("runtime.projectile_sprite.aspect",
                  sprite_capture.aspect_index, 0);
        check_int("runtime.projectile_sprite.relative_dir",
                  sprite_capture.relative_dir, 0);
        check_int("runtime.projectile_sprite.relative_cell",
                  sprite_capture.relative_cell, 2);
        check_int("runtime.projectile_sprite.graphic_index",
                  sprite_capture.graphic_index,
                  dm1_v1_projectile_graphic_index(0, 0));
        check_int("runtime.projectile_sprite.flip_flags",
                  sprite_capture.flip_flags, 0);
        check_int("runtime.projectile_sprite.drawn_count",
                  cfg.runtime_projectile_sprite_drawn_count, 1);
        check_int("runtime.projectile_sprite.skips_material_count",
                  cfg.runtime_projectile_material_resolved_count, 0);
        check_int("runtime.projectile_sprite.skips_marker_count",
                  cfg.runtime_projectile_marker_drawn_count, 0);
        cfg.projectile_sprite_drawer = NULL;
        cfg.projectile_sprite_user = NULL;
    }

    memset(framebuffer, 0, sizeof(framebuffer));
    cfg.runtime_explosions = &explosions;
    explosions.count = 1;
    explosions.entries[0].slotIndex = 0;
    explosions.entries[0].reserved0 = 1;
    explosions.entries[0].mapIndex = 0;
    explosions.entries[0].mapX = 1;
    explosions.entries[0].mapY = 1;
    explosions.entries[0].cell = EXPLOSION_CELL_CENTERED;
    explosions.entries[0].explosionType = C040_EXPLOSION_SMOKE;
    explosions.entries[0].currentFrame = 2;
    explosions.entries[0].maxFrames = 5;
    explosions.entries[0].attack = 96;

    csb_v1_viewport_render_frame(&cfg, 0, 1, 2);
    /* A missing authenticated C15 explosion frame must not turn into a
     * host-coloured marker. The missing F0115 projectile perspective bitmap
     * is likewise no-draw, so the source page remains unchanged. */
    check_int("runtime.explosion_overlay.missing_source_preserves_page",
              framebuffer[center_offset], 0);
    check_int("runtime.explosion_overlay.missing_source_leaves_radius",
              framebuffer[center_offset - 2], 0);
    check_int("runtime.explosion_overlay.default_sprite_count",
              cfg.runtime_explosion_sprite_drawn_count, 0);
    check_int("runtime.explosion_overlay.default_marker_count",
              cfg.runtime_explosion_marker_drawn_count, 0);

    {
        TestRuntimeSpritePlacementCapture explosion_capture;
        memset(&explosion_capture, 0, sizeof(explosion_capture));
        memset(framebuffer, 0, sizeof(framebuffer));
        cfg.explosion_sprite_drawer = test_explosion_sprite_drawer;
        cfg.explosion_sprite_user = &explosion_capture;
        cfg.runtime_explosion_sprite_drawn_count = 0;
        cfg.runtime_explosion_marker_drawn_count = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 1, 2);
        check_int("runtime.explosion_sprite.center",
                  framebuffer[center_offset], 0x0B);
        check_int("runtime.explosion_sprite.calls", explosion_capture.calls, 1);
        check_int("runtime.explosion_sprite.forward",
                  explosion_capture.forward, 1);
        check_int("runtime.explosion_sprite.cell",
                  explosion_capture.view_cell, EXPLOSION_CELL_CENTERED);
        check_int("runtime.explosion_sprite.source_zone",
                  explosion_capture.source_zone, -1);
        check_int("runtime.explosion_sprite.source_row",
                  explosion_capture.source_zone_row, -1);
        check_int("runtime.explosion_sprite.depth",
                  explosion_capture.depth_index, 1);
        check_int("runtime.explosion_sprite.rect_x",
                  explosion_capture.sprite_x, 96);
        check_int("runtime.explosion_sprite.rect_y",
                  explosion_capture.sprite_y, 72);
        check_int("runtime.explosion_sprite.rect_w",
                  explosion_capture.sprite_w, 32);
        check_int("runtime.explosion_sprite.rect_h",
                  explosion_capture.sprite_h, 32);
        check_int("runtime.explosion_sprite.aspect",
                  explosion_capture.aspect_index,
                  DM1_EXPLOSION_ASPECT_SMOKE);
        check_int("runtime.explosion_sprite.graphic_index",
                  explosion_capture.graphic_index,
                  dm1_v1_explosion_aspect_to_graphic(
                      DM1_EXPLOSION_ASPECT_SMOKE));
        check_int("runtime.explosion_sprite.smoke",
                  explosion_capture.is_smoke, 1);
        check_int("runtime.explosion_sprite.frame",
                  explosion_capture.frame, 2);
        check_int("runtime.explosion_sprite.max_frames",
                  explosion_capture.max_frames, 5);
        check_int("runtime.explosion_sprite.attack",
                  explosion_capture.attack, 96);
        check_int("runtime.explosion_sprite.drawn_count",
                  cfg.runtime_explosion_sprite_drawn_count, 1);
        check_int("runtime.explosion_sprite.skips_marker_count",
                  cfg.runtime_explosion_marker_drawn_count, 0);
        cfg.explosion_sprite_drawer = NULL;
        cfg.explosion_sprite_user = NULL;
    }

    {
        TestRuntimeSpritePlacementCapture capture = {0};
        uint32_t random_state = UINT32_C(12345);
        uint32_t first = random_state * UINT32_C(0xbb40e62d) + UINT32_C(11);
        uint32_t second = first * UINT32_C(0xbb40e62d) + UINT32_C(11);
        explosions.entries[0].mapX = 1;
        explosions.entries[0].mapY = 2;
        cfg.explosion_sprite_drawer = test_explosion_sprite_drawer;
        cfg.explosion_sprite_user = &capture;
        cfg.field_random_state = NULL;
        csb_v1_viewport_render_frame(&cfg, 0, 1, 2);
        check_int("runtime.d0c.no_rng_no_draw", capture.calls, 0);
        cfg.field_random_state = &random_state;
        csb_v1_viewport_render_frame(&cfg, 0, 1, 2);
        check_int("runtime.d0c.calls", capture.calls, 1);
        check_int("runtime.d0c.pattern", capture.d0c_pattern, 1);
        check_int("runtime.d0c.graphic", capture.graphic_index,
            dm1_v1_explosion_pattern_graphic_index(C040_EXPLOSION_SMOKE, 96));
        check_int("runtime.d0c.last", capture.d0c_last_unit,
            87 + (int)((first >> 8) & 3u));
        check_int("runtime.d0c.first", capture.d0c_first_unit,
            (int)((second >> 8) & 63u));
        check_true("runtime.d0c.shared_rng", random_state == second);
        cfg.field_random_state = NULL;
        cfg.explosion_sprite_drawer = NULL;
        cfg.explosion_sprite_user = NULL;
    }

}

static void test_dsa_runtime_overlay_material_lifecycle(void)
{
    static const struct {
        const char *name;
        int map_y;
    } cases[] = {
        { "d1", 9 }, { "d2", 8 }, { "d3", 7 }
    };
    CSB_V1_ViewportConfig cfg;
    struct ProjectileList_Compat projectiles;
    struct ExplosionList_Compat explosions;
    uint8_t framebuffer[320 * 200];
    size_t i;

    memset(&projectiles, 0, sizeof(projectiles));
    memset(&explosions, 0, sizeof(explosions));
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = framebuffer;
    cfg.viewport_stride = 320;
    cfg.runtime_projectiles = &projectiles;
    cfg.runtime_explosions = &explosions;
    projectiles.count = 1;
    projectiles.entries[0].slotIndex = 0;
    projectiles.entries[0].reserved3 = 1;
    projectiles.entries[0].mapIndex = 0;
    projectiles.entries[0].mapX = 10;
    projectiles.entries[0].cell = 2;
    explosions.count = 1;
    explosions.entries[0].slotIndex = 0;
    explosions.entries[0].reserved0 = 1;
    explosions.entries[0].mapIndex = 0;
    explosions.entries[0].mapX = 10;
    explosions.entries[0].cell = EXPLOSION_CELL_CENTERED;
    explosions.entries[0].explosionType = C040_EXPLOSION_SMOKE;
    explosions.entries[0].maxFrames = 4;
    cfg.projectile_sprite_drawer = test_projectile_sprite_drawer;
    cfg.explosion_sprite_drawer = test_explosion_sprite_drawer;
    cfg.runtime_overlay_source_required = 1;

    for (i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        char id[96];
        TestRuntimeSpritePlacementCapture capture;

        memset(&capture, 0, sizeof(capture));
        memset(framebuffer, 0, sizeof(framebuffer));
        projectiles.entries[0].mapY = cases[i].map_y;
        explosions.entries[0].mapY = cases[i].map_y;
        cfg.projectile_sprite_user = &capture;
        cfg.explosion_sprite_user = &capture;
        cfg.runtime_overlay_source_admitted = 0;
        cfg.runtime_overlay_source_hash = 0u;
        csb_v1_viewport_render_frame(&cfg, 0, 10, 10);
        snprintf(id, sizeof(id), "dsa.overlay.%s.rejects_projectile", cases[i].name);
        check_int(id, cfg.runtime_projectile_sprite_drawn_count, 0);
        snprintf(id, sizeof(id), "dsa.overlay.%s.rejects_explosion", cases[i].name);
        check_int(id, cfg.runtime_explosion_sprite_drawn_count, 0);
        snprintf(id, sizeof(id), "dsa.overlay.%s.no_marker_fallback", cases[i].name);
        check_int(id, cfg.runtime_projectile_marker_drawn_count +
                      cfg.runtime_explosion_marker_drawn_count, 0);

        cfg.runtime_overlay_source_admitted = 1;
        cfg.runtime_overlay_source_hash = (uint32_t)(i + 1u);
        csb_v1_viewport_render_frame(&cfg, 0, 10, 10);
        snprintf(id, sizeof(id), "dsa.overlay.%s.admits_projectile", cases[i].name);
        check_int(id, cfg.runtime_projectile_sprite_drawn_count, 1);
        snprintf(id, sizeof(id), "dsa.overlay.%s.admits_explosion", cases[i].name);
        check_int(id, cfg.runtime_explosion_sprite_drawn_count, 1);
    }
}

static void test_csb_custom_background_slot_contracts(void)
{
    static const struct {
        int room_num;
        int relative_forward;
        int relative_side;
        const char *call_anchor;
    } expected[] = {
        { 0, 3, -2, "6919 room 0" },
        { 2, 3, -1, "6920 room 2" },
        { 1, 3, 2, "6940 room 1" },
        { 3, 3, 1, "6941 room 3" },
        { 4, 3, 0, "6961 room 4" },
        { 5, 2, -2, "6981 room 5" },
        { 7, 2, -1, "6982 room 7" },
        { 6, 2, 2, "7002 room 6" },
        { 8, 2, 1, "7003 room 8" },
        { 9, 2, 0, "7023 room 9" },
        { 10, 1, -1, "7043 room 10" },
        { 11, 1, 1, "7063 room 11" },
        { 12, 1, 0, "7081 room 12" },
        { 13, 0, -1, "7102 room 13" },
        { 14, 0, 1, "7122 room 14" },
        { 15, 0, 0, "7140 room 15" },
    };

    check_int("csb.custom_background_slots.count",
              (int)csb_v1_viewport_custom_background_slot_spec_count(),
              (int)(sizeof(expected) / sizeof(expected[0])));

    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        char id[128];
        const CSB_V1_ViewportCustomBackgroundSlotSpec *spec =
            csb_v1_viewport_get_custom_background_slot_spec(i);
        const CSB_V1_ViewportCustomBackgroundSlotSpec *by_room =
            csb_v1_viewport_get_custom_background_slot_spec_for_room(expected[i].room_num);

        snprintf(id, sizeof(id), "csb.custom_background_slots.%zu.present", i);
        check_true(id, spec != NULL);
        if (!spec) continue;

        snprintf(id, sizeof(id), "csb.custom_background_slots.%zu.room", i);
        check_int(id, spec->room_num, expected[i].room_num);
        snprintf(id, sizeof(id), "csb.custom_background_slots.%zu.by_room", i);
        check_true(id, by_room == spec);
        snprintf(id, sizeof(id), "csb.custom_background_slots.%zu.call_order", i);
        check_int(id, spec->call_order, (int)i);
        snprintf(id, sizeof(id), "csb.custom_background_slots.%zu.forward", i);
        check_int(id, spec->relative_forward, expected[i].relative_forward);
        snprintf(id, sizeof(id), "csb.custom_background_slots.%zu.side", i);
        check_int(id, spec->relative_side, expected[i].relative_side);
        snprintf(id, sizeof(id), "csb.custom_background_slots.%zu.before_cell", i);
        check_int(id, spec->applies_before_cell_draw, 1);
        snprintf(id, sizeof(id), "csb.custom_background_slots.%zu.mask_slots", i);
        check_int(id, spec->source_mask_slots, 3);
        snprintf(id, sizeof(id), "csb.custom_background_slots.%zu.bitmap_slots", i);
        check_int(id, spec->source_bitmap_slots, 3);
        snprintf(id, sizeof(id), "csb.custom_background_slots.%zu.large_min", i);
        check_int(id, spec->large_bitmap_min_bytes, 7840);
        snprintf(id, sizeof(id), "csb.custom_background_slots.%zu.middle_min", i);
        check_int(id, spec->middle_bitmap_min_bytes, 3248);
        snprintf(id, sizeof(id), "csb.custom_background_slots.%zu.near_min", i);
        check_int(id, spec->near_bitmap_min_bytes, 4144);
        snprintf(id, sizeof(id), "csb.custom_background_slots.%zu.function", i);
        check_true(id, strstr(spec->csbwin_function, "CustomBackgrounds") != NULL);
        snprintf(id, sizeof(id), "csb.custom_background_slots.%zu.redmcsb_floor", i);
        check_true(id, strstr(spec->source_lines, "DUNVIEW.C:8337-8339") != NULL);
        snprintf(id, sizeof(id), "csb.custom_background_slots.%zu.redmcsb_f0098", i);
        check_true(id, strstr(spec->source_lines, "2962-3002 F0098") != NULL);
        snprintf(id, sizeof(id), "csb.custom_background_slots.%zu.csbwin_relpos", i);
        check_true(id, strstr(spec->source_lines, "5317-5325 relpos") != NULL);
        snprintf(id, sizeof(id), "csb.custom_background_slots.%zu.csbwin_apply", i);
        check_true(id, strstr(spec->source_lines, "6567-6615 CustomBackgrounds") != NULL);
        snprintf(id, sizeof(id), "csb.custom_background_slots.%zu.call_anchor", i);
        check_true(id, strstr(spec->source_lines, expected[i].call_anchor) != NULL);
    }

    check_true("csb.custom_background_slots.out_of_range",
               csb_v1_viewport_get_custom_background_slot_spec(16) == NULL);
    check_true("csb.custom_background_slots.unknown_room",
               csb_v1_viewport_get_custom_background_slot_spec_for_room(16) == NULL);
}

static void test_csb_custom_background_bitmap_application_contracts(void)
{
    const size_t count = csb_v1_viewport_custom_background_slot_spec_count();

    /* ReDMCSB: DUNVIEW.C F0128 lines 8337-8339 and 8443 establish the
     * floor/ceiling baseline via F0098 lines 2962-3002. CSBWin:
     * Viewport.cpp lines 5317-5325 translate room slots, 5402-5412 selects
     * CSD/CSD-I34 background-library bitmaps, 6444-6470 composites through
     * ApplyBackground, and 6567-6615 gates the runtime skin/mask layers. */
    check_int("csb.custom_background_application.count",
              (int)csb_v1_viewport_custom_background_bitmap_application_spec_count(),
              (int)count);

    for (size_t i = 0; i < count; ++i) {
        char id[160];
        const CSB_V1_ViewportCustomBackgroundSlotSpec *slot =
            csb_v1_viewport_get_custom_background_slot_spec(i);
        const CSB_V1_ViewportCustomBackgroundBitmapApplicationSpec *app =
            csb_v1_viewport_get_custom_background_bitmap_application_spec(i);
        const CSB_V1_ViewportCustomBackgroundBitmapApplicationSpec *by_room =
            slot ? csb_v1_viewport_get_custom_background_bitmap_application_spec_for_room(
                       slot->room_num) :
                   NULL;

        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.present", i);
        check_true(id, app != NULL);
        if (!app || !slot) continue;

        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.matches_slot", i);
        check_true(id, app->room_slot == slot);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.by_room", i);
        check_true(id, by_room == app);

        for (int facing = 0; facing < 4; ++facing) {
            int got_x = 0;
            int got_y = 0;
            int want_x = 40;
            int want_y = 50;

            if (facing == 0) {
                want_x += slot->relative_side;
                want_y -= slot->relative_forward;
            } else if (facing == 1) {
                want_x += slot->relative_forward;
                want_y += slot->relative_side;
            } else if (facing == 2) {
                want_x -= slot->relative_side;
                want_y += slot->relative_forward;
            } else {
                want_x -= slot->relative_forward;
                want_y -= slot->relative_side;
            }

            snprintf(id, sizeof(id),
                     "csb.custom_background_application.%zu.facing%d.translate",
                     i, facing);
            check_true(id,
                       csb_v1_viewport_custom_background_translate_cell(
                           app, 40, 50, facing, &got_x, &got_y));
            snprintf(id, sizeof(id),
                     "csb.custom_background_application.%zu.facing%d.x",
                     i, facing);
            check_int(id, got_x, want_x);
            snprintf(id, sizeof(id),
                     "csb.custom_background_application.%zu.facing%d.y",
                     i, facing);
            check_int(id, got_y, want_y);
        }

        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.translation_gate", i);
        check_int(id, app->uses_csbwin_relative_translation, 1);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.bounds_gate", i);
        check_int(id, app->checks_map_bounds_before_skin_lookup, 1);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.default_skin", i);
        check_int(id, app->uses_cell_skin_before_default_skin, 1);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.skin_def_id", i);
        check_int(id, app->skin_def_background_graphic_id, 1);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.skin_min", i);
        check_int(id, app->skin_def_min_bytes, 18);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.large_idx", i);
        check_int(id, app->large_bitmap_skin_def_index, 0);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.large_mask_idx", i);
        check_int(id, app->large_mask_skin_def_index, 4);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.large_mask_min", i);
        check_int(id, app->large_mask_min_bytes, 64);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.large_bitmap_min", i);
        check_int(id, app->large_bitmap_min_bytes, slot->large_bitmap_min_bytes);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.middle_idx", i);
        check_int(id, app->middle_bitmap_skin_def_index, 2);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.middle_mask_idx", i);
        check_int(id, app->middle_mask_skin_def_index, 6);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.middle_mask_min", i);
        check_int(id, app->middle_mask_min_bytes, 64);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.middle_bitmap_min", i);
        check_int(id, app->middle_bitmap_min_bytes, slot->middle_bitmap_min_bytes);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.near_idx", i);
        check_int(id, app->near_bitmap_skin_def_index, 1);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.near_mask_idx", i);
        check_int(id, app->near_mask_skin_def_index, 5);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.near_mask_min", i);
        check_int(id, app->near_mask_min_bytes, 20);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.near_bitmap_min", i);
        check_int(id, app->near_bitmap_min_bytes, slot->near_bitmap_min_bytes);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.near_gate", i);
        check_int(id, app->applies_near_layer, slot->room_num < 5);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.near_limit", i);
        check_int(id, app->near_layer_room_num_limit, 5);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.csd_bitmap", i);
        check_int(id, app->selects_csd_i34_background_bitmap, 1);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.base_bitmap", i);
        check_int(id, app->selects_redmcsb_base_bitmap, 0);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.baseline", i);
        check_int(id, app->extends_redmcsb_floor_ceiling_baseline, 1);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.composite", i);
        check_int(id, app->applybackground_masked_composite, 1);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.function", i);
        check_true(id, strstr(app->csbwin_function, "CustomBackgrounds") != NULL);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.redmcsb_f0128", i);
        check_true(id, strstr(app->source_lines, "DUNVIEW.C:8337-8339,8443 F0128") != NULL);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.redmcsb_f0098", i);
        check_true(id, strstr(app->source_lines, "2962-3002 F0098") != NULL);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.csbwin_getbitmap", i);
        check_true(id, strstr(app->source_lines, "5402-5412 GetBitmap") != NULL);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.csd_i34", i);
        check_true(id, strstr(app->source_lines, "CSD/CSD-I34") != NULL);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.applybackground", i);
        check_true(id, strstr(app->source_lines, "6444-6470 ApplyBackground") != NULL);
        snprintf(id, sizeof(id), "csb.custom_background_application.%zu.runtime_apply", i);
        check_true(id, strstr(app->source_lines, "6567-6615 CustomBackgrounds") != NULL);
    }

    check_true("csb.custom_background_application.out_of_range",
               csb_v1_viewport_get_custom_background_bitmap_application_spec(count) == NULL);
    check_true("csb.custom_background_application.unknown_room",
               csb_v1_viewport_get_custom_background_bitmap_application_spec_for_room(16) == NULL);
    check_true("csb.custom_background_application.translate_null",
               !csb_v1_viewport_custom_background_translate_cell(NULL, 40, 50, 0, NULL, NULL));
}

static void test_csb_only_draw_order_and_coordinates(void)
{
    static const struct {
        size_t order_index;
        DM1_ViewSquareIndex square;
        int depth;
        int lateral;
        int north_x;
        int north_y;
        const char *fn;
        const char *line_anchor;
    } expected[] = {
        { 3, DM1_VIEW_SQUARE_D3L2, 3, -2, 8, 17, "F0676_DrawD3L2", "8478-8482" },
        { 4, DM1_VIEW_SQUARE_D3R2, 3,  2, 12, 17, "F0677_DrawD3R2", "8483-8486" },
        { 8, DM1_VIEW_SQUARE_D2L2, 2, -2, 8, 18, "F0678_DrawD2L2", "8500-8504" },
        { 9, DM1_VIEW_SQUARE_D2R2, 2,  2, 12, 18, "F0679_DrawD2R2", "8505-8508" },
    };

    check_int("csb.draw_order.count", (int)dm1_viewport_3d_draw_order_count(), 19);
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        const DM1_ViewportDrawStep *step =
            dm1_viewport_3d_get_draw_order_step(expected[i].order_index);
        int16_t x = 0;
        int16_t y = 0;
        char id[96];

        snprintf(id, sizeof(id), "csb.draw_order.%zu.present", i);
        check_true(id, step != NULL);
        if (!step) continue;

        snprintf(id, sizeof(id), "csb.draw_order.%zu.square", i);
        check_int(id, (int)step->square, (int)expected[i].square);
        snprintf(id, sizeof(id), "csb.draw_order.%zu.depth", i);
        check_int(id, step->rel_depth, expected[i].depth);
        snprintf(id, sizeof(id), "csb.draw_order.%zu.lateral", i);
        check_int(id, step->rel_lateral, expected[i].lateral);
        snprintf(id, sizeof(id), "csb.draw_order.%zu.function", i);
        check_true(id, strstr(step->redmcsb_function, expected[i].fn) != NULL);
        snprintf(id, sizeof(id), "csb.draw_order.%zu.source", i);
        check_true(id, strstr(step->source_lines, expected[i].line_anchor) != NULL);

        check_true("csb.relative.resolve",
                   dm1_viewport_3d_resolve_relative_map_xy(0, step->rel_depth,
                                                           step->rel_lateral,
                                                           10, 20, &x, &y));
        snprintf(id, sizeof(id), "csb.relative.%zu.north_x", i);
        check_int(id, x, expected[i].north_x);
        snprintf(id, sizeof(id), "csb.relative.%zu.north_y", i);
        check_int(id, y, expected[i].north_y);
    }

    check_int("csb.draw_order.d3l2_before_d3l",
              dm1_viewport_3d_get_draw_order_step(3)->square == DM1_VIEW_SQUARE_D3L2 &&
              dm1_viewport_3d_get_draw_order_step(5)->square == DM1_VIEW_SQUARE_D3L,
              1);
    check_int("csb.draw_order.d2l2_before_d2l",
              dm1_viewport_3d_get_draw_order_step(8)->square == DM1_VIEW_SQUARE_D2L2 &&
              dm1_viewport_3d_get_draw_order_step(10)->square == DM1_VIEW_SQUARE_D2L,
              1);
}

static void test_csb_frame_and_zone_contracts(void)
{
    static const struct {
        DM1_ViewSquareIndex square;
        int left;
        int right;
        int top;
        int bottom;
        int byte_width;
        int height;
        int blit_x;
        int zone;
        const char *function_name;
        const char *source_anchor;
    } expected[] = {
        { DM1_VIEW_SQUARE_D3L2, 0, 15, 25, 73, 8, 49, 0, DM1_PC34_ZONE_WALL_D3L2, "F0676_DrawD3L2", "6254-6260" },
        { DM1_VIEW_SQUARE_D3R2, 208, 223, 25, 73, 8, 49, 0, DM1_PC34_ZONE_WALL_D3R2, "F0677_DrawD3R2", "6321-6327" },
        { DM1_VIEW_SQUARE_D2L2, 0, 37, 20, 90, 36, 71, 30, DM1_PC34_ZONE_WALL_D2L2, "F0678_DrawD2L2", "6849-6858" },
        { DM1_VIEW_SQUARE_D2R2, 186, 223, 20, 90, 36, 71, 0, DM1_PC34_ZONE_WALL_D2R2, "F0679_DrawD2R2", "6880-6889" },
    };

    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        const DM1_WallFrame *frame =
            dm1_viewport_3d_get_wall_frame(expected[i].square);
        const DM1_ViewportWallDrawSpec *spec =
            dm1_viewport_3d_get_wall_draw_spec_for_square(expected[i].square);
        char id[96];

        snprintf(id, sizeof(id), "csb.frame.%zu.present", i);
        check_true(id, frame != NULL);
        snprintf(id, sizeof(id), "csb.wall_spec.%zu.present", i);
        check_true(id, spec != NULL);
        if (!frame || !spec) continue;

        snprintf(id, sizeof(id), "csb.frame.%zu.left", i);
        check_int(id, frame->left_x, expected[i].left);
        snprintf(id, sizeof(id), "csb.frame.%zu.right", i);
        check_int(id, frame->right_x, expected[i].right);
        snprintf(id, sizeof(id), "csb.frame.%zu.top", i);
        check_int(id, frame->top_y, expected[i].top);
        snprintf(id, sizeof(id), "csb.frame.%zu.bottom", i);
        check_int(id, frame->bottom_y, expected[i].bottom);
        snprintf(id, sizeof(id), "csb.frame.%zu.byte_width", i);
        check_int(id, frame->byte_width, expected[i].byte_width);
        snprintf(id, sizeof(id), "csb.frame.%zu.height", i);
        check_int(id, frame->height, expected[i].height);
        snprintf(id, sizeof(id), "csb.frame.%zu.blit_x", i);
        check_int(id, frame->blit_x, expected[i].blit_x);
        snprintf(id, sizeof(id), "csb.wall_spec.%zu.zone", i);
        check_int(id, spec->pc34_zone, expected[i].zone);
        snprintf(id, sizeof(id), "csb.wall_spec.%zu.function", i);
        check_true(id, strstr(spec->redmcsb_function, expected[i].function_name) != NULL);
        snprintf(id, sizeof(id), "csb.wall_spec.%zu.source", i);
        check_true(id, strstr(spec->source_lines, expected[i].source_anchor) != NULL);
    }
}

static void test_csb_f0678_f0679_d2_wall_bitmap_flip_contracts(void)
{
    static const struct {
        DM1_ViewSquareIndex square;
        int normal_bitmap;
        int flipped_bitmap;
        int zone;
        const char *function_name;
        const char *wall_branch_anchor;
        const char *return_anchor;
    } expected[] = {
        { DM1_VIEW_SQUARE_D2L2, 6, 5, 707, "F0678_DrawD2L2",
          "6848-6865", "returns without F0107" },
        { DM1_VIEW_SQUARE_D2R2, 5, 6, 708, "F0679_DrawD2R2",
          "6877-6896", "returns without F0107" },
    };

    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        const CSB_V1_ViewportWallOrnamentRouteSpec *ornament_route =
            csb_v1_viewport_get_wall_ornament_route_spec_for_square(
                (int)expected[i].square);
        const CSB_V1_ViewportFloorOrnamentRouteSpec *floor_route =
            csb_v1_viewport_get_floor_ornament_route_spec_for_square(
                (int)expected[i].square);
        const CSB_V1_ViewportThingPassOrderSpec *thing_order =
            csb_v1_viewport_get_thing_pass_order_spec_for_square(
                (int)expected[i].square);
        const CSB_V1_ViewportTeleporterFieldSpec *teleporter =
            csb_v1_viewport_get_teleporter_field_spec_for_square(
                (int)expected[i].square);
        char id[128];

        snprintf(id, sizeof(id), "csb.f0678_f0679_d2_wall_flip.%zu.ornament_route", i);
        check_true(id, ornament_route != NULL);
        snprintf(id, sizeof(id), "csb.f0678_f0679_d2_wall_flip.%zu.teleporter_route", i);
        check_true(id, teleporter != NULL);
        if (!ornament_route || !teleporter) continue;

        /* ReDMCSB: DUNVIEW.C F0678 lines 6848-6862 and F0679 lines
         * 6879-6893 draw only the D2L2/D2R2 wall bitmap, swapping
         * G2107[C06_WALL_D2L2] and G2107[C05_WALL_D2R2] when G0076 is
         * set, then returning before the teleporter F0113 cases at
         * lines 6863-6865 and 6894-6896. DEFS.H lines 3428-3429 define
         * C05/C06; DEFS.H lines 4047-4048 define C707/C708. */
        snprintf(id, sizeof(id), "csb.f0678_f0679_d2_wall_flip.%zu.normal_bitmap", i);
        check_int(id,
                  csb_v1_viewport_near_wall_d2_wall_bitmap_index(
                      (int)expected[i].square, 0),
                  expected[i].normal_bitmap);
        snprintf(id, sizeof(id), "csb.f0678_f0679_d2_wall_flip.%zu.flipped_bitmap", i);
        check_int(id,
                  csb_v1_viewport_near_wall_d2_wall_bitmap_index(
                      (int)expected[i].square, 1),
                  expected[i].flipped_bitmap);
        snprintf(id, sizeof(id), "csb.f0678_f0679_d2_wall_flip.%zu.zone", i);
        check_int(id, csb_v1_viewport_near_wall_d2_wall_zone((int)expected[i].square),
                  expected[i].zone);
        snprintf(id, sizeof(id), "csb.f0678_f0679_d2_wall_flip.%zu.normal_blitter", i);
        check_int(id,
                  csb_v1_viewport_near_wall_d2_wall_uses_flipped_blit(
                      (int)expected[i].square, 0),
                  0);
        snprintf(id, sizeof(id), "csb.f0678_f0679_d2_wall_flip.%zu.flipped_blitter", i);
        check_int(id,
                  csb_v1_viewport_near_wall_d2_wall_uses_flipped_blit(
                      (int)expected[i].square, 1),
                  1);
        snprintf(id, sizeof(id), "csb.f0678_f0679_d2_wall_flip.%zu.no_ornament", i);
        check_int(id, ornament_route->draws_wall_ornament, 0);
        snprintf(id, sizeof(id), "csb.f0678_f0679_d2_wall_flip.%zu.no_floor_route", i);
        check_true(id, floor_route == NULL);
        snprintf(id, sizeof(id), "csb.f0678_f0679_d2_wall_flip.%zu.no_thing_order", i);
        check_true(id, thing_order == NULL);
        snprintf(id, sizeof(id), "csb.f0678_f0679_d2_wall_flip.%zu.teleporter_separate", i);
        check_int(id, teleporter->after_thing_pass, 0);
        snprintf(id, sizeof(id), "csb.f0678_f0679_d2_wall_flip.%zu.function", i);
        check_true(id, strstr(ornament_route->redmcsb_function,
                              expected[i].function_name) != NULL);
        snprintf(id, sizeof(id), "csb.f0678_f0679_d2_wall_flip.%zu.source_wall_branch", i);
        check_true(id, strstr(ornament_route->source_lines,
                              expected[i].wall_branch_anchor) != NULL);
        snprintf(id, sizeof(id), "csb.f0678_f0679_d2_wall_flip.%zu.source_return", i);
        check_true(id, strstr(ornament_route->source_lines,
                              expected[i].return_anchor) != NULL);
    }

    check_int("csb.f0678_f0679_d2_wall_flip.unknown_bitmap",
              csb_v1_viewport_near_wall_d2_wall_bitmap_index(999, 0), -1);
    check_int("csb.f0678_f0679_d2_wall_flip.unknown_zone",
              csb_v1_viewport_near_wall_d2_wall_zone(999), -1);
    check_int("csb.f0678_f0679_d2_wall_flip.unknown_blitter",
              csb_v1_viewport_near_wall_d2_wall_uses_flipped_blit(999, 1), -1);
}

static void test_csb_wall_ornament_route_contracts(void)
{
    static const struct {
        DM1_ViewSquareIndex square;
        int zone;
        int draws_wall_ornament;
        int ornament_slot;
        int view_wall_index;
        const char *function_name;
        const char *source_anchor;
    } expected[] = {
        { DM1_VIEW_SQUARE_D3L2, DM1_PC34_ZONE_WALL_D3L2, 1, 1, 0, "F0676_DrawD3L2", "6254-6263" },
        { DM1_VIEW_SQUARE_D3R2, DM1_PC34_ZONE_WALL_D3R2, 1, 3, 1, "F0677_DrawD3R2", "6321-6330" },
        { DM1_VIEW_SQUARE_D2L2, DM1_PC34_ZONE_WALL_D2L2, 0, -1, -1, "F0678_DrawD2L2", "6848-6865" },
        { DM1_VIEW_SQUARE_D2R2, DM1_PC34_ZONE_WALL_D2R2, 0, -1, -1, "F0679_DrawD2R2", "6877-6896" },
    };

    check_int("csb.ornament_route.count",
              (int)csb_v1_viewport_wall_ornament_route_spec_count(),
              (int)(sizeof(expected) / sizeof(expected[0])));
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        const CSB_V1_ViewportWallOrnamentRouteSpec *spec =
            csb_v1_viewport_get_wall_ornament_route_spec_for_square((int)expected[i].square);
        char id[96];

        snprintf(id, sizeof(id), "csb.ornament_route.%zu.present", i);
        check_true(id, spec != NULL);
        if (!spec) continue;

        snprintf(id, sizeof(id), "csb.ornament_route.%zu.square", i);
        check_int(id, spec->view_square, (int)expected[i].square);
        snprintf(id, sizeof(id), "csb.ornament_route.%zu.zone", i);
        check_int(id, spec->wall_zone, expected[i].zone);
        snprintf(id, sizeof(id), "csb.ornament_route.%zu.draws", i);
        check_int(id, spec->draws_wall_ornament, expected[i].draws_wall_ornament);
        snprintf(id, sizeof(id), "csb.ornament_route.%zu.slot", i);
        check_int(id, spec->ornament_ordinal_slot, expected[i].ornament_slot);
        snprintf(id, sizeof(id), "csb.ornament_route.%zu.view_wall", i);
        check_int(id, spec->view_wall_index, expected[i].view_wall_index);
        snprintf(id, sizeof(id), "csb.ornament_route.%zu.function", i);
        check_true(id, strstr(spec->redmcsb_function, expected[i].function_name) != NULL);
        snprintf(id, sizeof(id), "csb.ornament_route.%zu.source", i);
        check_true(id, strstr(spec->source_lines, expected[i].source_anchor) != NULL);
    }

    check_true("csb.ornament_route.out_of_range",
               csb_v1_viewport_get_wall_ornament_route_spec(4) == NULL);
    check_true("csb.ornament_route.unknown_square",
               csb_v1_viewport_get_wall_ornament_route_spec_for_square(999) == NULL);
}

static void test_csb_f0107_wall_ornament_blit_contracts(void)
{
    static const struct {
        DM1_ViewSquareIndex square;
        int view_wall_index;
        int flip;
        int zone0;
        int zone3;
        const char *ordinal_slot;
        const char *function_name;
        const char *source_anchor;
    } expected[] = {
        { DM1_VIEW_SQUARE_D3L2, 0, 0, 1004, 1049,
          "M551_RIGHT_WALL_ORNAMENT_ORDINAL", "F0676_DrawD3L2", "6263 F0107" },
        { DM1_VIEW_SQUARE_D3R2, 1, 1, 1005, 1050,
          "M553_LEFT_WALL_ORNAMENT_ORDINAL", "F0677_DrawD3R2", "6330 F0107" },
    };

    check_int("csb.wall_ornament_blit.count",
              (int)csb_v1_viewport_wall_ornament_blit_spec_count(),
              (int)(sizeof(expected) / sizeof(expected[0])));
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        const CSB_V1_ViewportWallOrnamentBlitSpec *spec =
            csb_v1_viewport_get_wall_ornament_blit_spec_for_square((int)expected[i].square);
        const CSB_V1_ViewportWallOrnamentRouteSpec *route =
            csb_v1_viewport_get_wall_ornament_route_spec_for_square((int)expected[i].square);
        char id[96];

        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.present", i);
        check_true(id, spec != NULL);
        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.route_present", i);
        check_true(id, route != NULL);
        if (!spec || !route) continue;

        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.square", i);
        check_int(id, spec->view_square, (int)expected[i].square);
        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.route_draws", i);
        check_int(id, route->draws_wall_ornament, 1);
        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.view_wall", i);
        check_int(id, spec->view_wall_index, expected[i].view_wall_index);
        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.zero_skip", i);
        check_int(id, spec->ordinal_zero_skips_blit, 1);
        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.index_delta", i);
        check_int(id, spec->ordinal_to_index_delta, -1);
        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.native_increment", i);
        check_int(id, spec->native_bitmap_index_increment, 0);
        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.zone0", i);
        check_int(id, csb_v1_viewport_wall_ornament_blit_zone(spec, 0),
                  expected[i].zone0);
        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.zone3", i);
        check_int(id, csb_v1_viewport_wall_ornament_blit_zone(spec, 3),
                  expected[i].zone3);
        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.native", i);
        check_int(id, csb_v1_viewport_wall_ornament_native_bitmap_index(spec, 200),
                  200);
        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.scale_x", i);
        check_int(id, spec->scale_x, 30);
        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.scale_y", i);
        check_int(id, spec->scale_y, 14);
        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.flip", i);
        check_int(id, spec->horizontal_flip, expected[i].flip);
        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.transparent", i);
        check_int(id, spec->transparent_color, 10);
        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.scaled_bitmap", i);
        check_int(id, spec->uses_scaled_bitmap, 1);
        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.f0791", i);
        check_int(id, spec->uses_f0791_blit, 1);
        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.slot", i);
        check_true(id, strstr(spec->ornament_ordinal_slot,
                              expected[i].ordinal_slot) != NULL);
        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.function", i);
        check_true(id, strstr(spec->redmcsb_function, expected[i].function_name) != NULL);
        snprintf(id, sizeof(id), "csb.wall_ornament_blit.%zu.source", i);
        check_true(id, strstr(spec->source_lines, expected[i].source_anchor) != NULL &&
                       strstr(spec->source_lines, "3571 skips ordinal 0") != NULL &&
                       strstr(spec->source_lines, "3587 zone C1004") != NULL &&
                       strstr(spec->source_lines, "3824-3829 F0675") != NULL &&
                       strstr(spec->source_lines, "3921-3923 F0791") != NULL);
    }

    {
        const CSB_V1_ViewportWallOrnamentBlitSpec *left =
            csb_v1_viewport_get_wall_ornament_blit_spec_for_square((int)DM1_VIEW_SQUARE_D3L2);
        const CSB_V1_ViewportWallOrnamentBlitSpec *right =
            csb_v1_viewport_get_wall_ornament_blit_spec_for_square((int)DM1_VIEW_SQUARE_D3R2);
        const uint8_t left_src[6] = { 10, 11, 12, 13, 10, 14 };
        const uint8_t right_src[6] = { 21, 10, 22, 23, 24, 10 };
        uint8_t left_dst[6] = { 99, 99, 99, 99, 99, 99 };
        uint8_t right_dst[6] = { 77, 77, 77, 77, 77, 77 };

        check_int("csb.wall_ornament_blit.pixel_left.copied",
                  csb_v1_viewport_wall_ornament_blit_pixels(left, left_src, 3,
                                                            left_dst, 3, 3, 2),
                  4);
        check_int("csb.wall_ornament_blit.pixel_left.transparent0", left_dst[0], 99);
        check_int("csb.wall_ornament_blit.pixel_left.copy1", left_dst[1], 11);
        check_int("csb.wall_ornament_blit.pixel_left.copy2", left_dst[2], 12);
        check_int("csb.wall_ornament_blit.pixel_left.copy3", left_dst[3], 13);
        check_int("csb.wall_ornament_blit.pixel_left.transparent4", left_dst[4], 99);
        check_int("csb.wall_ornament_blit.pixel_left.copy5", left_dst[5], 14);

        check_int("csb.wall_ornament_blit.pixel_right.copied",
                  csb_v1_viewport_wall_ornament_blit_pixels(right, right_src, 3,
                                                            right_dst, 3, 3, 2),
                  4);
        check_int("csb.wall_ornament_blit.pixel_right.flip0", right_dst[0], 22);
        check_int("csb.wall_ornament_blit.pixel_right.transparent1", right_dst[1], 77);
        check_int("csb.wall_ornament_blit.pixel_right.flip2", right_dst[2], 21);
        check_int("csb.wall_ornament_blit.pixel_right.transparent3", right_dst[3], 77);
        check_int("csb.wall_ornament_blit.pixel_right.flip4", right_dst[4], 24);
        check_int("csb.wall_ornament_blit.pixel_right.flip5", right_dst[5], 23);
    }

    check_int("csb.wall_ornament_blit.zone_null",
              csb_v1_viewport_wall_ornament_blit_zone(NULL, 0), -1);
    check_int("csb.wall_ornament_blit.zone_bad_coord",
              csb_v1_viewport_wall_ornament_blit_zone(
                  csb_v1_viewport_get_wall_ornament_blit_spec(0), -1), -1);
    check_int("csb.wall_ornament_blit.native_null",
              csb_v1_viewport_wall_ornament_native_bitmap_index(NULL, 200), -1);
    check_int("csb.wall_ornament_blit.native_bad_base",
              csb_v1_viewport_wall_ornament_native_bitmap_index(
                  csb_v1_viewport_get_wall_ornament_blit_spec(0), -1), -1);
    check_int("csb.wall_ornament_blit.pixel_invalid",
              csb_v1_viewport_wall_ornament_blit_pixels(NULL, NULL, 0, NULL, 0, 0, 0), -1);
    check_true("csb.wall_ornament_blit.out_of_range",
               csb_v1_viewport_get_wall_ornament_blit_spec(2) == NULL);
    check_true("csb.wall_ornament_blit.unknown_square",
               csb_v1_viewport_get_wall_ornament_blit_spec_for_square(999) == NULL);
}

static void test_csb_f0107_wall_ornament_d3_side_effect_contracts(void)
{
    static const struct {
        DM1_ViewSquareIndex square;
        int view_wall_index;
        const char *function_name;
        const char *route_anchor;
        const char *defs_anchor;
    } expected[] = {
        { DM1_VIEW_SQUARE_D3L2, 0, "F0676_DrawD3L2", "6263 calls F0107", "DEFS.H:2696" },
        { DM1_VIEW_SQUARE_D3R2, 1, "F0677_DrawD3R2", "6330 calls F0107", "DEFS.H:2697" },
    };

    check_int("csb.wall_ornament_side_effect.count",
              (int)csb_v1_viewport_wall_ornament_side_effect_spec_count(),
              (int)(sizeof(expected) / sizeof(expected[0])));
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        const CSB_V1_ViewportWallOrnamentSideEffectSpec *spec =
            csb_v1_viewport_get_wall_ornament_side_effect_spec_for_square((int)expected[i].square);
        const CSB_V1_ViewportWallOrnamentBlitSpec *blit =
            csb_v1_viewport_get_wall_ornament_blit_spec_for_square((int)expected[i].square);
        char id[96];

        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.present", i);
        check_true(id, spec != NULL);
        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.blit_present", i);
        check_true(id, blit != NULL);
        if (!spec || !blit) continue;

        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.square", i);
        check_int(id, spec->view_square, (int)expected[i].square);
        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.view_wall", i);
        check_int(id, spec->view_wall_index, expected[i].view_wall_index);
        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.blit_view_wall_match", i);
        check_int(id, spec->view_wall_index, blit->view_wall_index);
        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.alcove_predicate", i);
        check_int(id, spec->evaluates_alcove_predicate, 1);
        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.no_facing_alcove", i);
        check_int(id, spec->updates_facing_alcove_state, 0);
        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.no_vi_altar", i);
        check_int(id, spec->updates_facing_vi_altar_state, 0);
        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.no_fountain", i);
        check_int(id, spec->updates_facing_fountain_state, 0);
        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.no_clickbox", i);
        check_int(id, spec->updates_wall_clickbox, 0);
        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.no_portrait", i);
        check_int(id, spec->draws_champion_portrait_overlay, 0);
        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.i34_d3_path", i);
        check_int(id, spec->uses_d3_i34_scaled_bitmap_path, 1);
        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.no_cache_slot", i);
        check_int(id, spec->derived_bitmap_cache_slot, -1);
        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.function", i);
        check_true(id, strstr(spec->redmcsb_function, expected[i].function_name) != NULL);

        /* ReDMCSB: DUNVIEW.C F0107 lines 3589 and 3608-3753
         * compute alcove status but keep facing/clickbox state inside the
         * D1 branch; 3817-3829 is the CSB/I34 D3 scaled-bitmap path, and
         * 3923-3928 is only the M587 D1C champion portrait overlay. */
        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.route_source", i);
        check_true(id, strstr(spec->source_lines, expected[i].route_anchor) != NULL);
        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.alcove_source", i);
        check_true(id, strstr(spec->source_lines, "3589 evaluates F0149") != NULL &&
                       strstr(spec->source_lines, "DUNGEON.C:1330-1347") != NULL);
        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.d1_state_source", i);
        check_true(id, strstr(spec->source_lines, "3608 gates D1-only") != NULL &&
                       strstr(spec->source_lines, "3726-3744") != NULL);
        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.scaled_path_source", i);
        check_true(id, strstr(spec->source_lines, "3817-3829") != NULL &&
                       strstr(spec->source_lines, "CM1_DERIVED_BITMAP_NONE") != NULL);
        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.portrait_source", i);
        check_true(id, strstr(spec->source_lines, "3923-3928") != NULL &&
                       strstr(spec->source_lines, "M587_VIEW_WALL_D1C_FRONT") != NULL);
        snprintf(id, sizeof(id), "csb.wall_ornament_side_effect.%zu.defs_source", i);
        check_true(id, strstr(spec->source_lines, expected[i].defs_anchor) != NULL);
    }

    check_true("csb.wall_ornament_side_effect.out_of_range",
               csb_v1_viewport_get_wall_ornament_side_effect_spec(2) == NULL);
    check_true("csb.wall_ornament_side_effect.unknown_square",
               csb_v1_viewport_get_wall_ornament_side_effect_spec_for_square(999) == NULL);
}

static void test_csb_f0107_wall_ornament_d1d2_path_contracts(void)
{
    static const struct {
        DM1_ViewSquareIndex square;
        int view_wall_index;
        int slot;
        int returns_alcove;
        int uses_d2_scaled;
        int uses_d1_native;
        int native_increment;
        int derived_increment;
        int scale;
        int flip;
        int state;
        int clickbox;
        int portrait;
        int zone0;
        int zone2;
        const char *function_name;
        const char *route_anchor;
        const char *defs_anchor;
    } expected[] = {
        { DM1_VIEW_SQUARE_D2L, 7, 1, 0, 1, 0, 0, 2, 21, 0, 0, 0, 0,
          1011, 1041, "F0119_DrawSquareD2L", "6968 side F0107", "DEFS.H:2703" },
        { DM1_VIEW_SQUARE_D2L, 9, 2, 1, 1, 0, 1, 3, 21, 0, 0, 0, 0,
          1013, 1043, "F0119_DrawSquareD2L", "6969 front F0107", "DEFS.H:2705" },
        { DM1_VIEW_SQUARE_D2R, 8, 3, 0, 1, 0, 0, 2, 21, 1, 0, 0, 0,
          1012, 1042, "F0120_DrawSquareD2R", "7119 side F0107", "DEFS.H:2704" },
        { DM1_VIEW_SQUARE_D2R, 11, 2, 1, 1, 0, 1, 3, 21, 0, 0, 0, 0,
          1015, 1045, "F0120_DrawSquareD2R", "7120 front F0107", "DEFS.H:2707" },
        { DM1_VIEW_SQUARE_D2C, 10, 2, 1, 1, 0, 1, 3, 21, 0, 0, 0, 0,
          1014, 1044, "F0121_DrawSquareD2C", "7308 front F0107", "DEFS.H:2706" },
        { DM1_VIEW_SQUARE_D1L, 12, 1, 0, 0, 1, 0, -1, 0, 0, 0, 0, 0,
          1016, 1046, "F0122_DrawSquareD1L", "7459 side F0107", "DEFS.H:2708" },
        { DM1_VIEW_SQUARE_D1R, 13, 3, 0, 0, 1, 0, -1, 0, 1, 0, 0, 0,
          1017, 1047, "F0123_DrawSquareD1R", "7627 side F0107", "DEFS.H:2709" },
        { DM1_VIEW_SQUARE_D1C, 14, 2, 1, 0, 1, 1, -1, 0, 0, 1, 1, 1,
          1018, 1048, "F0124_DrawSquareD1C", "7842 front F0107", "DEFS.H:2710" },
    };

    check_int("csb.wall_ornament_d1d2.count",
              (int)csb_v1_viewport_wall_ornament_d1d2_path_spec_count(),
              (int)(sizeof(expected) / sizeof(expected[0])));

    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        const CSB_V1_ViewportWallOrnamentD1D2PathSpec *spec =
            csb_v1_viewport_get_wall_ornament_d1d2_path_spec(i);
        char id[96];

        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.present", i);
        check_true(id, spec != NULL);
        if (!spec) continue;

        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.square", i);
        check_int(id, spec->view_square, (int)expected[i].square);
        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.view_wall", i);
        check_int(id, spec->view_wall_index, expected[i].view_wall_index);
        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.slot", i);
        check_int(id, spec->ornament_ordinal_slot, expected[i].slot);
        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.return", i);
        check_int(id, spec->returns_alcove_to_square_draw, expected[i].returns_alcove);
        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.d2_scaled", i);
        check_int(id, spec->uses_d2_scaled_bitmap_path, expected[i].uses_d2_scaled);
        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.d1_native", i);
        check_int(id, spec->uses_d1_native_bitmap_path, expected[i].uses_d1_native);
        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.native_inc", i);
        check_int(id, spec->native_bitmap_index_increment, expected[i].native_increment);
        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.derived_inc", i);
        check_int(id, spec->derived_bitmap_index_increment, expected[i].derived_increment);
        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.scale", i);
        check_int(id, spec->scale, expected[i].scale);
        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.flip", i);
        check_int(id, spec->horizontal_flip, expected[i].flip);
        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.d1_state", i);
        check_int(id, spec->updates_d1_front_state, expected[i].state);
        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.clickbox", i);
        check_int(id, spec->updates_wall_clickbox, expected[i].clickbox);
        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.portrait", i);
        check_int(id, spec->draws_champion_portrait_overlay, expected[i].portrait);
        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.zone0", i);
        check_int(id, csb_v1_viewport_wall_ornament_d1d2_path_zone(spec, 0),
                  expected[i].zone0);
        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.zone2", i);
        check_int(id, csb_v1_viewport_wall_ornament_d1d2_path_zone(spec, 2),
                  expected[i].zone2);
        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.function", i);
        check_true(id, strstr(spec->redmcsb_function, expected[i].function_name) != NULL);

        /* ReDMCSB: DUNVIEW.C F0107 lines 3571-3589 build the
         * ordinal->map-index and C1004 zone; lines 3817-3860 are the
         * D2 scaled path, lines 3608-3760 are the D1 native path, and
         * lines 3923-3928 are D1C-front-only clickbox/portrait work. */
        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.route_source", i);
        check_true(id, strstr(spec->source_lines, expected[i].route_anchor) != NULL);
        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.ordinal_source", i);
        check_true(id, strstr(spec->source_lines, "3571-3589") != NULL);
        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.zone_source", i);
        check_true(id, strstr(spec->source_lines, "COORD.C:921-1025") != NULL);
        snprintf(id, sizeof(id), "csb.wall_ornament_d1d2.%zu.defs_source", i);
        check_true(id, strstr(spec->source_lines, expected[i].defs_anchor) != NULL);
    }

    check_true("csb.wall_ornament_d1d2.out_of_range",
               csb_v1_viewport_get_wall_ornament_d1d2_path_spec(8) == NULL);
    check_int("csb.wall_ornament_d1d2.null_zone",
              csb_v1_viewport_wall_ornament_d1d2_path_zone(NULL, 0), -1);
    check_int("csb.wall_ornament_d1d2.bad_coord",
              csb_v1_viewport_wall_ornament_d1d2_path_zone(
                  csb_v1_viewport_get_wall_ornament_d1d2_path_spec(0), -1), -1);
}

static void test_csb_floor_ornament_route_contracts(void)
{
    static const struct {
        DM1_ViewSquareIndex square;
        int floor_view_index;
        int door_pass1;
        int door_pass2;
        int door_zone;
        const char *function_name;
        const char *floor_anchor;
        const char *door_anchor;
    } expected[] = {
        { DM1_VIEW_SQUARE_D3L2, 0, 0x0218, 0x0349, 3700,
          "F0676_DrawD3L2", "6270", "C3700_ZONE_DOOR_D3L2" },
        { DM1_VIEW_SQUARE_D3R2, 1, 0x0128, 0x0439, 3710,
          "F0677_DrawD3R2", "6337", "C3710_ZONE_DOOR_D3R2" },
    };

    check_int("csb.floor_ornament_route.count",
              (int)csb_v1_viewport_floor_ornament_route_spec_count(),
              (int)(sizeof(expected) / sizeof(expected[0])));
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        const CSB_V1_ViewportFloorOrnamentRouteSpec *spec =
            csb_v1_viewport_get_floor_ornament_route_spec_for_square((int)expected[i].square);
        char id[96];

        snprintf(id, sizeof(id), "csb.floor_ornament_route.%zu.present", i);
        check_true(id, spec != NULL);
        if (!spec) continue;

        snprintf(id, sizeof(id), "csb.floor_ornament_route.%zu.square", i);
        check_int(id, spec->view_square, (int)expected[i].square);
        snprintf(id, sizeof(id), "csb.floor_ornament_route.%zu.floor_view", i);
        check_int(id, spec->floor_view_index, expected[i].floor_view_index);
        snprintf(id, sizeof(id), "csb.floor_ornament_route.%zu.corridor", i);
        check_int(id, spec->draws_corridor_floor_ornament, 1);
        snprintf(id, sizeof(id), "csb.floor_ornament_route.%zu.pit_bug64", i);
        check_int(id, spec->draws_pit_floor_ornament, 1);
        snprintf(id, sizeof(id), "csb.floor_ornament_route.%zu.door_front", i);
        check_int(id, spec->draws_door_front_floor_ornament, 1);
        snprintf(id, sizeof(id), "csb.floor_ornament_route.%zu.door_pass1", i);
        check_int(id, spec->door_front_pass1_order, expected[i].door_pass1);
        snprintf(id, sizeof(id), "csb.floor_ornament_route.%zu.door_pass2", i);
        check_int(id, spec->door_front_pass2_order, expected[i].door_pass2);
        snprintf(id, sizeof(id), "csb.floor_ornament_route.%zu.door_zone", i);
        check_int(id, spec->door_zone, expected[i].door_zone);
        snprintf(id, sizeof(id), "csb.floor_ornament_route.%zu.function", i);
        check_true(id, strstr(spec->redmcsb_function, expected[i].function_name) != NULL);
        snprintf(id, sizeof(id), "csb.floor_ornament_route.%zu.floor_source", i);
        check_true(id, strstr(spec->source_lines, expected[i].floor_anchor) != NULL);
        snprintf(id, sizeof(id), "csb.floor_ornament_route.%zu.door_source", i);
        check_true(id, strstr(spec->source_lines, expected[i].door_anchor) != NULL);
        snprintf(id, sizeof(id), "csb.floor_ornament_route.%zu.f0108", i);
        check_true(id, strstr(spec->source_lines, "F0108") != NULL);
        snprintf(id, sizeof(id), "csb.floor_ornament_route.%zu.f0111", i);
        check_true(id, strstr(spec->source_lines, "F0111") != NULL);
    }

    check_true("csb.floor_ornament_route.out_of_range",
               csb_v1_viewport_get_floor_ornament_route_spec(2) == NULL);
    check_true("csb.floor_ornament_route.unknown_square",
               csb_v1_viewport_get_floor_ornament_route_spec_for_square(999) == NULL);
}

static void test_csb_f0108_floor_ornament_bitmap_blit_contracts(void)
{
    static const struct {
        DM1_ViewSquareIndex square;
        int floor_view_index;
        int zone_coordinate_set0;
        int flip;
        const char *function_name;
        const char *door_slot;
        const char *route_anchor;
    } expected[] = {
        { DM1_VIEW_SQUARE_D3L2, 0, 1500, 0,
          "F0676_DrawD3L2", "M552_FRONT_WALL_ORNAMENT_ORDINAL", "6270 F0108" },
        { DM1_VIEW_SQUARE_D3R2, 1, 1501, 1,
          "F0677_DrawD3R2", "M558_FLOOR_ORNAMENT_ORDINAL", "6337 F0108" },
    };

    check_int("csb.floor_ornament_blit.count",
              (int)csb_v1_viewport_floor_ornament_blit_spec_count(),
              (int)(sizeof(expected) / sizeof(expected[0])));
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        const CSB_V1_ViewportFloorOrnamentBlitSpec *spec =
            csb_v1_viewport_get_floor_ornament_blit_spec_for_square((int)expected[i].square);
        const CSB_V1_ViewportFloorOrnamentRouteSpec *route =
            csb_v1_viewport_get_floor_ornament_route_spec_for_square((int)expected[i].square);
        char id[96];

        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.present", i);
        check_true(id, spec != NULL);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.route_present", i);
        check_true(id, route != NULL);
        if (!spec || !route) continue;

        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.square", i);
        check_int(id, spec->view_square, (int)expected[i].square);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.floor_view", i);
        check_int(id, spec->floor_view_index, expected[i].floor_view_index);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.ordinal_zero", i);
        check_int(id, spec->ordinal_zero_skips_blit, 1);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.ordinal_delta", i);
        check_int(id, spec->ordinal_to_index_delta, -1);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.bitmap_increment", i);
        check_int(id, spec->native_bitmap_index_increment, 0);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.bitmap_index", i);
        check_int(id, csb_v1_viewport_floor_ornament_native_bitmap_index(spec, 42), 42);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.coord_set", i);
        check_int(id, spec->coordinate_set_index, 0);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.zone_base", i);
        check_int(id, spec->zone_base, 1500);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.coord_stride", i);
        check_int(id, spec->coordinate_set_stride, 11);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.zone_set0", i);
        check_int(id, csb_v1_viewport_floor_ornament_blit_zone(spec, 0),
                  expected[i].zone_coordinate_set0);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.flip", i);
        check_int(id, spec->horizontal_flip, expected[i].flip);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.transparent", i);
        check_int(id, spec->transparent_color, 10);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.door_slot", i);
        check_true(id, strstr(spec->door_front_ordinal_slot, expected[i].door_slot) != NULL);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.corridor_slot", i);
        check_true(id, strstr(spec->corridor_pit_ordinal_slot, "M558_FLOOR_ORNAMENT_ORDINAL") != NULL);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.route_corridor", i);
        check_int(id, route->draws_corridor_floor_ornament, 1);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.route_pit_bug64", i);
        check_int(id, route->draws_pit_floor_ornament, 1);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.route_door_front", i);
        check_int(id, route->draws_door_front_floor_ornament, 1);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.function", i);
        check_true(id, strstr(spec->redmcsb_function, expected[i].function_name) != NULL);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.route_anchor", i);
        check_true(id, strstr(spec->source_lines, expected[i].route_anchor) != NULL);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.f0108_source", i);
        check_true(id, strstr(spec->source_lines, "3965") != NULL &&
                       strstr(spec->source_lines, "3998 F0791") != NULL &&
                       strstr(spec->source_lines, "G0191") != NULL);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.coord_set_source", i);
        check_true(id, strstr(spec->source_lines, "G0195:1008-1017") != NULL);
        snprintf(id, sizeof(id), "csb.floor_ornament_blit.%zu.zone_source", i);
        check_true(id, strstr(spec->source_lines, "C1500") != NULL &&
                       strstr(spec->source_lines, "COORD.C:903-913") != NULL);
    }

    check_int("csb.floor_ornament_blit.null_zone",
              csb_v1_viewport_floor_ornament_blit_zone(NULL, 0), -1);
    check_int("csb.floor_ornament_blit.bad_zone",
              csb_v1_viewport_floor_ornament_blit_zone(
                  csb_v1_viewport_get_floor_ornament_blit_spec(0), -1), -1);
    check_int("csb.floor_ornament_blit.null_bitmap",
              csb_v1_viewport_floor_ornament_native_bitmap_index(NULL, 42), -1);
    check_int("csb.floor_ornament_blit.bad_bitmap",
              csb_v1_viewport_floor_ornament_native_bitmap_index(
                  csb_v1_viewport_get_floor_ornament_blit_spec(0), -1), -1);
    check_true("csb.floor_ornament_blit.out_of_range",
               csb_v1_viewport_get_floor_ornament_blit_spec(2) == NULL);
    check_true("csb.floor_ornament_blit.unknown_square",
               csb_v1_viewport_get_floor_ornament_blit_spec_for_square(999) == NULL);
}

static void test_csb_thing_pass_order_contracts(void)
{
    static const struct {
        DM1_ViewSquareIndex square;
        int floor_view_index;
        uint16_t rear_order;
        uint16_t front_order;
        uint16_t corridor_order;
        uint16_t side_order;
        unsigned char rear_cell0;
        unsigned char rear_cell1;
        unsigned char front_cell0;
        unsigned char front_cell1;
        unsigned char corridor_cell0;
        unsigned char corridor_cell3;
        unsigned char side_cell0;
        unsigned char side_cell2;
        int projectile_row;
        int projectile_zone2;
        int projectile_zone3;
        const char *function_name;
        const char *source_anchor;
    } expected[] = {
        { DM1_VIEW_SQUARE_D3L2, 0, 0x0218, 0x0349, 0x3421, 0x0321,
          1, 2, 4, 3, 1, 3, 1, 3, 3, 2914, 2915,
          "F0676_DrawD3L2", "6271 F0115" },
        { DM1_VIEW_SQUARE_D3R2, 1, 0x0128, 0x0439, 0x4312, 0x0412,
          2, 1, 3, 4, 2, 4, 2, 4, 4, 2918, 2919,
          "F0677_DrawD3R2", "6338 F0115" },
    };
    const DM1_ViewportThingLayerSpec *objects =
        dm1_viewport_3d_get_thing_layer_spec(DM1_VIEWPORT_THING_LAYER_OBJECTS);
    const DM1_ViewportThingLayerSpec *creatures =
        dm1_viewport_3d_get_thing_layer_spec(DM1_VIEWPORT_THING_LAYER_CREATURES);
    const DM1_ViewportThingLayerSpec *projectiles =
        dm1_viewport_3d_get_thing_layer_spec(DM1_VIEWPORT_THING_LAYER_PROJECTILES);
    const DM1_ViewportThingLayerSpec *explosions =
        dm1_viewport_3d_get_thing_layer_spec(DM1_VIEWPORT_THING_LAYER_EXPLOSIONS);

    check_int("csb.thing_pass_order.count",
              (int)csb_v1_viewport_thing_pass_order_spec_count(),
              (int)(sizeof(expected) / sizeof(expected[0])));
    check_true("csb.thing_pass_order.layer_objects", objects != NULL);
    check_true("csb.thing_pass_order.layer_creatures", creatures != NULL);
    check_true("csb.thing_pass_order.layer_projectiles", projectiles != NULL);
    check_true("csb.thing_pass_order.layer_explosions", explosions != NULL);

    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        const CSB_V1_ViewportThingPassOrderSpec *spec =
            csb_v1_viewport_get_thing_pass_order_spec_for_square((int)expected[i].square);
        const DM1_ViewportProjectileOcclusionSpec *projectile_spec =
            dm1_viewport_3d_get_projectile_occlusion_spec_for_square(expected[i].square);
        DM1_ViewportCellOrder rear;
        DM1_ViewportCellOrder front;
        DM1_ViewportCellOrder corridor;
        DM1_ViewportCellOrder side;
        char id[96];

        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.present", i);
        check_true(id, spec != NULL);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.projectile_present", i);
        check_true(id, projectile_spec != NULL);
        if (!spec) continue;

        rear = dm1_viewport_3d_decode_cell_order(spec->door_front_rear_cell_order);
        front = dm1_viewport_3d_decode_cell_order(spec->door_front_front_cell_order);
        corridor = dm1_viewport_3d_decode_cell_order(spec->corridor_cell_order);
        side = dm1_viewport_3d_decode_cell_order(spec->side_cell_order);

        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.square", i);
        check_int(id, spec->view_square, (int)expected[i].square);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.floor_view", i);
        check_int(id, spec->floor_view_index, expected[i].floor_view_index);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.seq_f0108", i);
        check_int(id, spec->door_front_floor_ornament_order, 0);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.seq_rear_f0115", i);
        check_int(id, spec->door_front_rear_f0115_order, 1);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.seq_f0111", i);
        check_int(id, spec->door_front_f0111_order, 2);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.seq_front_f0115", i);
        check_int(id, spec->door_front_front_f0115_order, 3);

        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.rear_order", i);
        check_int(id, spec->door_front_rear_cell_order, expected[i].rear_order);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.front_order", i);
        check_int(id, spec->door_front_front_cell_order, expected[i].front_order);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.corridor_order", i);
        check_int(id, spec->corridor_cell_order, expected[i].corridor_order);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.side_order", i);
        check_int(id, spec->side_cell_order, expected[i].side_order);

        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.rear_pass", i);
        check_int(id, rear.door_pass, 1);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.front_pass", i);
        check_int(id, front.door_pass, 2);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.rear_cell0", i);
        check_int(id, rear.cells[0], expected[i].rear_cell0);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.rear_cell1", i);
        check_int(id, rear.cells[1], expected[i].rear_cell1);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.front_cell0", i);
        check_int(id, front.cells[0], expected[i].front_cell0);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.front_cell1", i);
        check_int(id, front.cells[1], expected[i].front_cell1);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.corridor_count", i);
        check_int(id, corridor.cell_count, 4);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.corridor_cell0", i);
        check_int(id, corridor.cells[0], expected[i].corridor_cell0);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.corridor_cell3", i);
        check_int(id, corridor.cells[3], expected[i].corridor_cell3);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.side_count", i);
        check_int(id, side.cell_count, 3);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.side_cell0", i);
        check_int(id, side.cells[0], expected[i].side_cell0);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.side_cell2", i);
        check_int(id, side.cells[2], expected[i].side_cell2);

        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.layer_objects", i);
        check_int(id, spec->f0115_objects_layer_order, 0);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.layer_creatures", i);
        check_int(id, spec->f0115_creatures_layer_order, 1);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.layer_projectiles", i);
        check_int(id, spec->f0115_projectiles_layer_order, 2);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.projectile_row", i);
        check_int(id, spec->f0115_projectile_g2028_row, expected[i].projectile_row);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.projectile_zone_base", i);
        check_int(id, spec->f0115_projectile_zone_base, 2900);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.projectile_zone_stride", i);
        check_int(id, spec->f0115_projectile_zone_stride, 4);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.projectile_restart", i);
        check_int(id, spec->f0115_projectile_restarts_thing_list, 1);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.projectile_cell_match", i);
        check_int(id, spec->f0115_projectile_requires_cell_match, 1);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.projectile_depth3_gate", i);
        check_int(id, spec->f0115_projectile_suppresses_depth3_front_cells, 1);
        if (projectile_spec) {
            snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.projectile_dm1_row", i);
            check_int(id, projectile_spec->g2028_row, spec->f0115_projectile_g2028_row);
            snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.projectile_zone0_hidden", i);
            check_int(id, dm1_viewport_3d_projectile_zone_for_cell(projectile_spec, 0), -1);
            snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.projectile_zone1_hidden", i);
            check_int(id, dm1_viewport_3d_projectile_zone_for_cell(projectile_spec, 1), -1);
            snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.projectile_zone2", i);
            check_int(id, dm1_viewport_3d_projectile_zone_for_cell(projectile_spec, 2),
                      expected[i].projectile_zone2);
            snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.projectile_zone3", i);
            check_int(id, dm1_viewport_3d_projectile_zone_for_cell(projectile_spec, 3),
                      expected[i].projectile_zone3);
            snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.projectile_dm1_source", i);
            check_true(id, strstr(projectile_spec->source_lines, "5683") != NULL);
        }
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.layer_explosions", i);
        check_int(id, spec->f0115_explosions_layer_order, 3);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.explosions_after_cells", i);
        check_int(id, spec->f0115_explosions_after_all_cells, 1);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.function", i);
        check_true(id, strstr(spec->redmcsb_function, expected[i].function_name) != NULL);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.source", i);
        check_true(id, strstr(spec->source_lines, expected[i].source_anchor) != NULL);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.f0115_source", i);
        check_true(id, strstr(spec->source_lines, "F0115:4567-4581") != NULL);
        snprintf(id, sizeof(id), "csb.thing_pass_order.%zu.projectile_source", i);
        check_true(id, strstr(spec->source_lines, "5683 C2900 zone") != NULL &&
                       strstr(spec->source_lines, "5881-5883 blit") != NULL);
    }

    if (objects && creatures && projectiles && explosions) {
        check_int("csb.thing_pass_order.dm1_layer.objects", (int)objects->layer,
                  DM1_VIEWPORT_THING_LAYER_OBJECTS);
        check_int("csb.thing_pass_order.dm1_layer.creatures", (int)creatures->layer,
                  DM1_VIEWPORT_THING_LAYER_CREATURES);
        check_int("csb.thing_pass_order.dm1_layer.projectiles", (int)projectiles->layer,
                  DM1_VIEWPORT_THING_LAYER_PROJECTILES);
        check_int("csb.thing_pass_order.dm1_layer.explosions", (int)explosions->layer,
                  DM1_VIEWPORT_THING_LAYER_EXPLOSIONS);
        check_int("csb.thing_pass_order.dm1_layer.objects_per_cell",
                  objects->repeats_per_cell ? 1 : 0, 1);
        check_int("csb.thing_pass_order.dm1_layer.creatures_per_cell",
                  creatures->repeats_per_cell ? 1 : 0, 1);
        check_int("csb.thing_pass_order.dm1_layer.projectiles_per_cell",
                  projectiles->repeats_per_cell ? 1 : 0, 1);
        check_int("csb.thing_pass_order.dm1_layer.explosions_after_cells",
                  explosions->after_all_cells ? 1 : 0, 1);
    }

    check_true("csb.thing_pass_order.out_of_range",
               csb_v1_viewport_get_thing_pass_order_spec(2) == NULL);
    check_true("csb.thing_pass_order.unknown_square",
               csb_v1_viewport_get_thing_pass_order_spec_for_square(999) == NULL);
}

static void test_csb_object_visibility_filter_contracts(void)
{
    static const struct {
        DM1_ViewSquareIndex square;
        int redmcsb_index;
        int object_row;
        const char *function_name;
    } expected[] = {
        { DM1_VIEW_SQUARE_D3L2, 14, 3, "F0676_DrawD3L2" },
        { DM1_VIEW_SQUARE_D3R2, 15, 4, "F0677_DrawD3R2" },
    };

    check_int("csb.object_visibility.count",
              (int)csb_v1_viewport_object_visibility_spec_count(),
              (int)(sizeof(expected) / sizeof(expected[0])));
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        const CSB_V1_ViewportObjectVisibilitySpec *spec =
            csb_v1_viewport_get_object_visibility_spec_for_square((int)expected[i].square);
        char id[96];

        snprintf(id, sizeof(id), "csb.object_visibility.%zu.present", i);
        check_true(id, spec != NULL);
        if (!spec) continue;

        snprintf(id, sizeof(id), "csb.object_visibility.%zu.square", i);
        check_int(id, spec->view_square, (int)expected[i].square);
        snprintf(id, sizeof(id), "csb.object_visibility.%zu.redmcsb_index", i);
        check_int(id, spec->redmcsb_view_square_index, expected[i].redmcsb_index);
        snprintf(id, sizeof(id), "csb.object_visibility.%zu.depth", i);
        check_int(id, spec->view_depth, 3);
        snprintf(id, sizeof(id), "csb.object_visibility.%zu.row", i);
        check_int(id, spec->object_visibility_row, expected[i].object_row);
        snprintf(id, sizeof(id), "csb.object_visibility.%zu.type_gate", i);
        check_int(id, spec->requires_item_type_range, 1);
        snprintf(id, sizeof(id), "csb.object_visibility.%zu.cell_match", i);
        check_int(id, spec->requires_thing_cell_match, 1);
        snprintf(id, sizeof(id), "csb.object_visibility.%zu.depth3_gate", i);
        check_int(id, spec->suppresses_depth3_front_cells, 1);
        snprintf(id, sizeof(id), "csb.object_visibility.%zu.depth0_gate", i);
        check_int(id, spec->suppresses_depth0_back_cells, 0);
        snprintf(id, sizeof(id), "csb.object_visibility.%zu.first_cell", i);
        check_int(id, spec->first_visible_cell_ordinal, 3);
        snprintf(id, sizeof(id), "csb.object_visibility.%zu.last_cell", i);
        check_int(id, spec->last_visible_cell_ordinal, 4);

        snprintf(id, sizeof(id), "csb.object_visibility.%zu.cell1_hidden", i);
        check_int(id, csb_v1_viewport_object_visibility_allows_cell(spec, 1), 0);
        snprintf(id, sizeof(id), "csb.object_visibility.%zu.cell2_hidden", i);
        check_int(id, csb_v1_viewport_object_visibility_allows_cell(spec, 2), 0);
        snprintf(id, sizeof(id), "csb.object_visibility.%zu.cell3_visible", i);
        check_int(id, csb_v1_viewport_object_visibility_allows_cell(spec, 3), 1);
        snprintf(id, sizeof(id), "csb.object_visibility.%zu.cell4_visible", i);
        check_int(id, csb_v1_viewport_object_visibility_allows_cell(spec, 4), 1);

        snprintf(id, sizeof(id), "csb.object_visibility.%zu.function", i);
        check_true(id, strstr(spec->redmcsb_function, expected[i].function_name) != NULL);
        snprintf(id, sizeof(id), "csb.object_visibility.%zu.source_row", i);
        check_true(id, strstr(spec->source_lines, "G2028") != NULL);
        snprintf(id, sizeof(id), "csb.object_visibility.%zu.source_predicate", i);
        check_true(id, strstr(spec->source_lines, "4923 F0115") != NULL);
    }

    check_true("csb.object_visibility.null_helper",
               csb_v1_viewport_object_visibility_allows_cell(NULL, 3) == 0);
    check_true("csb.object_visibility.out_of_range",
               csb_v1_viewport_get_object_visibility_spec(2) == NULL);
    check_true("csb.object_visibility.unknown_square",
               csb_v1_viewport_get_object_visibility_spec_for_square(999) == NULL);
}

static void test_csb_f0115_d2_side_door_objects(void)
{
    /* ReDMCSB DUNVIEW.C F0119:6984 and F0120:7177 select
     * 0x0342 (cells 1,3,2) and 0x0431 (cells 0,2,3) for C16. */
    for (int side = -1; side <= 1; side += 2) {
        for (int cell = 0; cell < 4; ++cell) {
            CSB_V1_RuntimeProfile runtime;
            CSB_V1_DungeonData dungeon;
            CSB_V1_ViewportRuntimeThingOverlay overlays[8];
            uint8_t raw[160] = {0};
            int sx = 2 + side;
            uint16_t weapon = (uint16_t)((THING_TYPE_WEAPON << 10) | (cell << 14));
            size_t count;
            memset(&runtime, 0, sizeof(runtime));
            memset(&dungeon, 0, sizeof(dungeon));
            dungeon.level_count = 1;
            dungeon.level_widths[0] = 5;
            dungeon.level_heights[0] = 3;
            dungeon.level_offsets[0] = 96;
            dungeon.square_bytes = 1;
            dungeon.raw_map_data_base = 96;
            dungeon.square_first_thing_base = 120;
            dungeon.square_first_thing_count = 1;
            dungeon.raw_data = raw;
            dungeon.raw_size = sizeof(raw);
            dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
            dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
            raw[96 + sx * 3] = (uint8_t)((4u << 5) | 0x10u | 4u);
            write_fixture_u16(raw, 60 + sx * 2, 0u);
            write_fixture_u16(raw, 120, weapon);
            write_fixture_u16(raw, 0, THING_ENDOFLIST);
            write_fixture_u16(raw, 2, 8u);
            runtime.dungeon_handle = &dungeon;
            runtime.party_x = 2;
            runtime.party_y = 2;
            runtime.party_dir = 0;
            count = csb_v1_viewport_runtime_collect_thing_overlays(&runtime, overlays, 8);
            check_int("csb.f0115.d2_side_door.count", (int)count,
                      cell == (side < 0 ? 0 : 1) ? 0 : 1);
        }
    }
}

static void test_csb_f0115_d3_side_door_objects(void)
{
    /* ReDMCSB DUNVIEW.C F0116:6438 and F0117:6574 select
     * 0x0321 (cells 0,1,2) and 0x0412 (cells 1,0,3) for C16. */
    for (int side = -1; side <= 1; side += 2) {
        for (int cell = 0; cell < 4; ++cell) {
            CSB_V1_RuntimeProfile runtime;
            CSB_V1_DungeonData dungeon;
            CSB_V1_ViewportRuntimeThingOverlay overlays[8];
            uint8_t raw[160] = {0};
            int sx = 2 + side;
            uint16_t weapon = (uint16_t)((THING_TYPE_WEAPON << 10) | (cell << 14));
            size_t count;
            memset(&runtime, 0, sizeof(runtime));
            memset(&dungeon, 0, sizeof(dungeon));
            dungeon.level_count = 1;
            dungeon.level_widths[0] = 5;
            dungeon.level_heights[0] = 4;
            dungeon.level_offsets[0] = 96;
            dungeon.square_bytes = 1;
            dungeon.raw_map_data_base = 96;
            dungeon.square_first_thing_base = 120;
            dungeon.square_first_thing_count = 1;
            dungeon.raw_data = raw;
            dungeon.raw_size = sizeof(raw);
            dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
            dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
            raw[96 + sx * 4] = (uint8_t)((4u << 5) | 0x10u | 4u);
            write_fixture_u16(raw, 60 + sx * 2, 0u);
            write_fixture_u16(raw, 120, weapon);
            write_fixture_u16(raw, 0, THING_ENDOFLIST);
            write_fixture_u16(raw, 2, 8u);
            runtime.dungeon_handle = &dungeon;
            runtime.party_x = 2;
            runtime.party_y = 3;
            runtime.party_dir = 0;
            count = csb_v1_viewport_runtime_collect_thing_overlays(&runtime, overlays, 8);
            check_int("csb.f0115.d3_side_door.count", (int)count,
                      cell == (side < 0 ? 2 : 3) ? 1 : 0);
        }
    }
}

static void test_csb_f0115_front_door_object_passes(void)
{
    /* DUNVIEW.C F0116-0124: front doors split 0x0218 and 0x0349
     * around F0111, whatever the state of the door. Objects three squares
     * away show in the near row only, D1 side doors one cell of each row. */
    const int variants[] = {CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_AMIGA35_EN};
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v)
        for (int depth = 1; depth <= 3; ++depth)
            for (int side = -1; side <= 1; ++side)
                for (int state = 0; state <= 5; ++state) {
                    CSB_V1_RuntimeProfile runtime;
                    CSB_V1_DungeonData dungeon;
                    CSB_V1_ViewportRuntimeThingOverlay overlays[8];
                    uint8_t raw[256] = {0};
                    memset(&runtime, 0, sizeof(runtime));
                    memset(&dungeon, 0, sizeof(dungeon));
                    dungeon.level_count = 1;
                    dungeon.level_widths[0] = 7;
                    dungeon.level_heights[0] = 5;
                    dungeon.level_offsets[0] = 160;
                    dungeon.square_bytes = 1;
                    dungeon.raw_map_data_base = 160;
                    dungeon.square_first_thing_base = 200;
                    dungeon.square_first_thing_count = 1;
                    dungeon.raw_data = raw;
                    dungeon.raw_size = sizeof(raw);
                    dungeon.thing_type_counts[THING_TYPE_DOOR] = 1;
                    dungeon.thing_data_bases[THING_TYPE_DOOR] = 32;
                    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 4;
                    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
                    raw[160 + (3 + side) * 5 + 4 - depth] =
                        (uint8_t)((4u << 5) | 0x10u | 8u | state);
                    /* F0172 reads the door as the first thing. */
                    write_fixture_u16(raw, 200, (uint16_t)(THING_TYPE_DOOR << 10));
                    write_fixture_u16(raw, 32, (uint16_t)(THING_TYPE_WEAPON << 10));
                    for (int cell = 0; cell < 4; ++cell) {
                        uint16_t next = cell < 3 ? (uint16_t)(((cell + 1) << 14) |
                            (THING_TYPE_WEAPON << 10) | (cell + 1)) : THING_ENDOFLIST;
                        write_fixture_u16(raw, cell * 4, next);
                        write_fixture_u16(raw, cell * 4 + 2, 8u);
                    }
                    runtime.dungeon_handle = &dungeon;
                    runtime.variant_id = variants[v];
                    runtime.party_x = 3;
                    runtime.party_y = 4;
                    size_t count = csb_v1_viewport_runtime_collect_thing_overlays(&runtime, overlays, 8);
                    const int one = depth == 1 && side != 0;
                    const int back = depth == 3 ? 0 : one ? 1 : 2;
                    static const int cells[2][2][4] = {
                        {{0, 1, 3, 2}, {1, 0, 2, 3}}, {{1, 2}, {0, 3}}
                    };
                    const int *order = cells[one][side > 0] + (depth == 3 ? 2 : 0);
                    const int expected = back + (one ? 1 : 2);
                    check_int("csb.f0115.front_door.count", (int)count, expected);
                    if ((int)count != expected) continue;
                    for (int j = 0; j < expected; ++j) {
                        check_int("csb.f0115.front_door.cell",
                            overlays[j].object_info.relative_cell, order[j]);
                        check_int("csb.f0115.front_door.behind",
                            overlays[j].behind_door, j < back);
                    }
                }
}

static void test_csb_f0115_d1_side_element_order(void)
{
    /* DUNVIEW.C F0122/F0123 route pit, teleporter and corridor to
     * 0x0032/0x0041. Stairs join the same labels, and F0172 turns an
     * open fakewall into a corridor. */
    const int squares[] = {0x40, 0x48, 0x60, 0x64, 0x68, 0x6c, 0xa0, 0xac, 0xc4};
    const int variants[] = {CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_AMIGA35_EN,
                            CSB_V1_VARIANT_FMTOWNS_EN};
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v)
        for (unsigned k = 0; k < sizeof(squares) / sizeof(squares[0]); ++k)
            for (int side = -1; side <= 1; side += 2) {
                CSB_V1_RuntimeProfile runtime;
                CSB_V1_DungeonData dungeon;
                CSB_V1_ViewportRuntimeThingOverlay overlays[8];
                uint8_t raw[160] = {0};
                int sx = 2 + side;
                size_t count;
                memset(&runtime, 0, sizeof(runtime));
                memset(&dungeon, 0, sizeof(dungeon));
                dungeon.level_count = 1;
                dungeon.level_widths[0] = 5;
                dungeon.level_heights[0] = 4;
                dungeon.level_offsets[0] = 96;
                dungeon.square_bytes = 1;
                dungeon.raw_map_data_base = 96;
                dungeon.square_first_thing_base = 120;
                dungeon.square_first_thing_count = 1;
                dungeon.raw_data = raw;
                dungeon.raw_size = sizeof(raw);
                dungeon.thing_type_counts[THING_TYPE_WEAPON] = 4;
                dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
                raw[96 + sx * 4 + 1] = (uint8_t)(squares[k] | 0x10);
                write_fixture_u16(raw, 60 + sx * 2, 0);
                write_fixture_u16(raw, 120, (uint16_t)(THING_TYPE_WEAPON << 10));
                for (int cell = 0; cell < 4; ++cell) {
                    uint16_t next = cell < 3 ? (uint16_t)(((cell + 1) << 14) |
                        (THING_TYPE_WEAPON << 10) | (cell + 1)) : THING_ENDOFLIST;
                    write_fixture_u16(raw, cell * 4, next);
                    write_fixture_u16(raw, cell * 4 + 2, 8);
                }
                runtime.dungeon_handle = &dungeon;
                runtime.variant_id = variants[v];
                runtime.party_x = runtime.party_y = 2;
                count = csb_v1_viewport_runtime_collect_thing_overlays(&runtime, overlays, 8);
                check_int("csb.f0115.d1_side_element.count", (int)count, 2);
                if (count != 2) continue;
                check_int("csb.f0115.d1_side_element.first",
                    overlays[0].object_info.relative_cell, side < 0 ? 1 : 0);
                check_int("csb.f0115.d1_side_element.last",
                    overlays[1].object_info.relative_cell, side < 0 ? 2 : 3);
            }
}

static void test_csb_f0115_d2_d3_element_order(void)
{
    /* DUNVIEW.C F0116/17:6476/6618 and F0119/20:7018/7211
     * use 0x3421/0x4312. F0115 suppresses front cells at D3. */
    const int variants[] = {CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_AMIGA35_EN,
                            CSB_V1_VARIANT_FMTOWNS_EN};
    const int left_order[] = {0, 1, 3, 2};
    const int right_order[] = {1, 0, 2, 3};
    /* F0116/17 stairs-front, pit, teleporter and corridor join
     * 0x3421/0x4312. Side stairs join 0x0321/0x0412.
     * F0119/20 side stairs join 0x0342/0x0431, while front stairs
     * and the other open elements join 0x3421/0x4312.
     * F0172 maps open fakewalls to corridors. */
    const int squares[] = {0x40, 0x48, 0x60, 0x64, 0x68, 0x6c, 0xa0, 0xac, 0xc4};
    for (unsigned k = 0; k < sizeof(squares) / sizeof(squares[0]); ++k)
    for (int depth = 2; depth <= 3; ++depth)
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        for (int side = -1; side <= 1; side += 2) {
            CSB_V1_RuntimeProfile runtime;
            CSB_V1_DungeonData dungeon;
            CSB_V1_ViewportRuntimeThingOverlay overlays[8];
            uint8_t raw[160] = {0};
            int sx = 2 + side;
            size_t count;
            memset(&runtime, 0, sizeof(runtime));
            memset(&dungeon, 0, sizeof(dungeon));
            dungeon.level_count = 1;
            dungeon.level_widths[0] = 5;
            dungeon.level_heights[0] = 4;
            dungeon.level_offsets[0] = 96;
            dungeon.square_bytes = 1;
            dungeon.raw_map_data_base = 96;
            dungeon.square_first_thing_base = 120;
            dungeon.square_first_thing_count = 1;
            dungeon.raw_data = raw;
            dungeon.raw_size = sizeof(raw);
            dungeon.thing_type_counts[THING_TYPE_WEAPON] = 4;
            dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
            raw[96 + sx * 4] = (uint8_t)(squares[k] | 0x10u);
            write_fixture_u16(raw, 60 + sx * 2, 0u);
            for (int cell = 0; cell < 4; ++cell) {
                uint16_t next = cell ? (uint16_t)(((cell - 1) << 14) |
                    (THING_TYPE_WEAPON << 10) | (cell - 1)) : THING_ENDOFLIST;
                write_fixture_u16(raw, cell * 4, next);
                write_fixture_u16(raw, cell * 4 + 2, 8u);
            }
            write_fixture_u16(raw, 120, (uint16_t)((3u << 14) |
                (THING_TYPE_WEAPON << 10) | 3u));
            runtime.dungeon_handle = &dungeon;
            runtime.variant_id = variants[v];
            runtime.party_x = 2;
            runtime.party_y = depth;
            count = csb_v1_viewport_runtime_collect_thing_overlays(&runtime, overlays, 8);
            const int stairs_side = ((squares[k] >> 5) == 3) && !(squares[k] & 8);
            const int left_stairs[] = {1, 3, 2};
            const int right_stairs[] = {0, 2, 3};
            const int expected_count = depth == 2 ? (stairs_side ? 3 : 4)
                                                   : (stairs_side ? 1 : 2);
            check_int("csb.f0115.side_element.count", (int)count, expected_count);
            if ((int)count != expected_count) continue;
            for (int j = 0; j < expected_count; ++j) {
                int expected;
                if (stairs_side)
                    expected = depth == 2 ? (side < 0 ? left_stairs[j] : right_stairs[j])
                                          : (side < 0 ? 2 : 3);
                else {
                    const int index = depth == 2 ? j : j + 2;
                    expected = side < 0 ? left_order[index] : right_order[index];
                }
                check_int("csb.f0115.side_element.order",
                    overlays[j].object_info.relative_cell, expected);
            }
        }
    }
}

static void test_csb_f0115_d2_d3_corridor_order_other_editions(void)
{
    /* DUNVIEW.C F0116/17:6476/6618 and F0119/20:7018/7211
     * use 0x3421/0x4312. F0115 suppresses front cells at D3. */
    const int variants[] = {CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_AMIGA35_EN};
    const int left_order[] = {0, 1, 3, 2};
    const int right_order[] = {1, 0, 2, 3};
    for (int depth = 2; depth <= 3; ++depth)
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        for (int side = -1; side <= 1; side += 2) {
            CSB_V1_RuntimeProfile runtime;
            CSB_V1_DungeonData dungeon;
            CSB_V1_ViewportRuntimeThingOverlay overlays[8];
            uint8_t raw[160] = {0};
            int sx = 2 + side;
            size_t count;
            memset(&runtime, 0, sizeof(runtime));
            memset(&dungeon, 0, sizeof(dungeon));
            dungeon.level_count = 1;
            dungeon.level_widths[0] = 5;
            dungeon.level_heights[0] = 4;
            dungeon.level_offsets[0] = 96;
            dungeon.square_bytes = 1;
            dungeon.raw_map_data_base = 96;
            dungeon.square_first_thing_base = 120;
            dungeon.square_first_thing_count = 1;
            dungeon.raw_data = raw;
            dungeon.raw_size = sizeof(raw);
            dungeon.thing_type_counts[THING_TYPE_WEAPON] = 4;
            dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
            raw[96 + sx * 4] = (uint8_t)((1u << 5) | 0x10u);
            write_fixture_u16(raw, 60 + sx * 2, 0u);
            for (int cell = 0; cell < 4; ++cell) {
                uint16_t next = cell ? (uint16_t)(((cell - 1) << 14) |
                    (THING_TYPE_WEAPON << 10) | (cell - 1)) : THING_ENDOFLIST;
                write_fixture_u16(raw, cell * 4, next);
                write_fixture_u16(raw, cell * 4 + 2, 8u);
            }
            write_fixture_u16(raw, 120, (uint16_t)((3u << 14) |
                (THING_TYPE_WEAPON << 10) | 3u));
            runtime.dungeon_handle = &dungeon;
            runtime.variant_id = variants[v];
            runtime.party_x = 2;
            runtime.party_y = depth;
            count = csb_v1_viewport_runtime_collect_thing_overlays(&runtime, overlays, 8);
            const int expected_count = depth == 2 ? 4 : 2;
            check_int("csb.f0115.side_corridor.count", (int)count, expected_count);
            if ((int)count != expected_count) continue;
            for (int j = 0; j < expected_count; ++j) {
                const int index = depth == 2 ? j : j + 2;
                check_int("csb.f0115.side_corridor.order",
                    overlays[j].object_info.relative_cell,
                    side < 0 ? left_order[index] : right_order[index]);
            }
        }
    }
}

static void test_csb_f0172_fakewall_object_visibility(void)
{
    /* DUNGEON.C F0172:2646-2657 tests only FAKEWALL_OPEN to
     * classify the visual square. IMAGINARY permits movement in F0366
     * without changing the wall aspect or exposing floor objects. */
    const int flags[] = {0, 1, 4, 5};
    for (unsigned i = 0; i < sizeof(flags) / sizeof(flags[0]); ++i) {
        CSB_V1_RuntimeProfile runtime;
        CSB_V1_DungeonData dungeon;
        CSB_V1_ViewportRuntimeThingOverlay overlays[8];
        uint8_t raw[128] = {0};
        memset(&runtime, 0, sizeof(runtime));
        memset(&dungeon, 0, sizeof(dungeon));
        dungeon.level_count = 1;
        dungeon.level_widths[0] = 3;
        dungeon.level_heights[0] = 3;
        dungeon.level_offsets[0] = 96;
        dungeon.square_bytes = 1;
        dungeon.raw_map_data_base = 96;
        dungeon.square_first_thing_base = 112;
        dungeon.square_first_thing_count = 1;
        dungeon.raw_data = raw;
        dungeon.raw_size = sizeof(raw);
        dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
        dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
        raw[99] = (uint8_t)((6u << 5) | 0x10u | flags[i]);
        write_fixture_u16(raw, 62, 0u);
        write_fixture_u16(raw, 112, (uint16_t)(THING_TYPE_WEAPON << 10));
        write_fixture_u16(raw, 0, THING_ENDOFLIST);
        write_fixture_u16(raw, 2, 8u);
        runtime.dungeon_handle = &dungeon;
        runtime.party_x = 1;
        runtime.party_y = 1;
        runtime.party_dir = 0;
        runtime.variant_id = CSB_V1_VARIANT_AMIGA35_EN;
        check_int("csb.f0172.fakewall.object_visibility",
            (int)csb_v1_viewport_runtime_collect_thing_overlays(&runtime, overlays, 8),
            (flags[i] & 4) != 0);
    }
}

static void test_csb_f0115_d1_corridor_cells_other_editions(void)
{
    /* ReDMCSB DUNVIEW.C F0122:7523 / F0123:7691 select
     * 0x0032 / 0x0041 for corridor, independently of platform.
     * Each list contains one object in a different absolute cell. */
    const int variants[] = {CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_AMIGA35_EN};
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        for (int side = -1; side <= 1; side += 2) {
            for (int cell = 0; cell < 4; ++cell) {
                CSB_V1_RuntimeProfile runtime;
                CSB_V1_DungeonData dungeon;
                CSB_V1_ViewportRuntimeThingOverlay overlays[8];
                uint8_t raw[128] = {0};
                const int sx = 1 + side;
                const uint16_t weapon = (uint16_t)((THING_TYPE_WEAPON << 10) | (cell << 14));
                const int visible = side < 0 ? (cell == 1 || cell == 2)
                                             : (cell == 0 || cell == 3);
                memset(&runtime, 0, sizeof(runtime));
                memset(&dungeon, 0, sizeof(dungeon));
                dungeon.level_count = 1;
                dungeon.level_widths[0] = 3;
                dungeon.level_heights[0] = 3;
                dungeon.level_offsets[0] = 96;
                dungeon.square_bytes = 1;
                dungeon.raw_map_data_base = 96;
                dungeon.square_first_thing_base = 112;
                dungeon.square_first_thing_count = 1;
                dungeon.raw_data = raw;
                dungeon.raw_size = sizeof(raw);
                dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
                dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
                raw[96 + sx * 3] = (uint8_t)((1u << 5) | 0x10u);
                write_fixture_u16(raw, 60 + sx * 2, 0u);
                write_fixture_u16(raw, 112, weapon);
                write_fixture_u16(raw, 0, THING_ENDOFLIST);
                write_fixture_u16(raw, 2, 8u);
                runtime.dungeon_handle = &dungeon;
                runtime.variant_id = variants[v];
                runtime.party_x = 1;
                runtime.party_y = 1;
                runtime.party_dir = 0;
                check_int("csb.f0115.d1_corridor.other_edition",
                    (int)csb_v1_viewport_runtime_collect_thing_overlays(&runtime, overlays, 8),
                    visible);
            }
        }
    }
}

static void test_csb_f0115_closed_side_door_objects(void)
{
    /* ReDMCSB DUNVIEW.C F0122:7489 and F0123:7657 route
     * C16_DOOR_SIDE to F0115 with the two cells on the visible side.
     * Door closure affects the front view, and does not suppress these. */
    for (int side = -1; side <= 1; side += 2) {
        CSB_V1_RuntimeProfile runtime;
        CSB_V1_DungeonData dungeon;
        CSB_V1_ViewportRuntimeThingOverlay overlays[8];
        uint8_t raw[128] = {0};
        const int square_x = side < 0 ? 0 : 2;
        const uint16_t weapon = (uint16_t)(((side < 0 ? 1u : 0u) << 14) |
                                            (THING_TYPE_WEAPON << 10));
        size_t count;
        memset(&runtime, 0, sizeof(runtime));
        memset(&dungeon, 0, sizeof(dungeon));
        dungeon.level_count = 1;
        dungeon.level_widths[0] = 3;
        dungeon.level_heights[0] = 3;
        dungeon.level_offsets[0] = 66;
        dungeon.square_bytes = 1;
        dungeon.raw_map_data_base = 66;
        dungeon.square_first_thing_base = 80;
        dungeon.square_first_thing_count = 1;
        dungeon.raw_data = raw;
        dungeon.raw_size = sizeof(raw);
        dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
        dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
        raw[66 + square_x * 3] = (uint8_t)((4u << 5) | 0x10u | 4u);
        write_fixture_u16(raw, 60 + square_x * 2, 0u);
        write_fixture_u16(raw, 80, weapon);
        write_fixture_u16(raw, 0, THING_ENDOFLIST);
        write_fixture_u16(raw, 2, 8u);
        runtime.dungeon_handle = &dungeon;
        runtime.current_level = 0;
        runtime.party_x = 1;
        runtime.party_y = 1;
        runtime.party_dir = 0;
        count = csb_v1_viewport_runtime_collect_thing_overlays(&runtime, overlays, 8);
        check_int("csb.f0115.closed_side_door.count", (int)count, 1);
        if (count == 1) {
            check_int("csb.f0115.closed_side_door.side", overlays[0].side, side);
            check_int("csb.f0115.closed_side_door.forward", overlays[0].forward, 1);
        }
    }
}

static void test_csb_f0115_party_square_floor_objects(void)
{
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    CSB_V1_ViewportRuntimeThingOverlay overlays[8];
    uint8_t raw[128] = {0};
    const uint16_t first = (uint16_t)(THING_TYPE_WEAPON << 10);
    const uint16_t right = (uint16_t)((1u << 14) | first | 1u);
    const uint16_t back = (uint16_t)((2u << 14) | first | 2u);
    size_t count;

    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 4;
    dungeon.level_heights[0] = 3;
    dungeon.level_offsets[0] = 66;
    dungeon.square_bytes = 1;
    dungeon.raw_map_data_base = 66;
    dungeon.square_first_thing_base = 80;
    dungeon.square_first_thing_count = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 3;
    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
    raw[66] = (uint8_t)((1u << 5) | 0x10u);
    write_fixture_u16(raw, 80, first);
    write_fixture_u16(raw, 0, right);
    write_fixture_u16(raw, 2, 8u);
    write_fixture_u16(raw, 4, back);
    write_fixture_u16(raw, 6, 25u);
    write_fixture_u16(raw, 8, THING_ENDOFLIST);
    write_fixture_u16(raw, 10, 8u);
    runtime.dungeon_handle = &dungeon;

    count = csb_v1_viewport_runtime_collect_thing_overlays(
        &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
    /* F0127 calls F0115 with 0x0021: cells 0 and 1 only.
     * G2028[D0C]=11, so C2500 + 11*4 + cell selects C2544/2545. */
    check_int("csb.f0115.party.count", (int)count, 2);
    if (count < 2) return;
    check_int("csb.f0115.party.left", overlays[0].object_placement.source_zone,
              0x8000 | 2544);
    check_int("csb.f0115.party.right", overlays[1].object_placement.source_zone,
              0x8000 | 2545);
    check_int("csb.f0115.party.depth", overlays[0].object_placement.sprite_depth_index, 0);
}

static void test_csb_f0115_separate_cell_piles(void)
{
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    CSB_V1_ViewportRuntimeThingOverlay overlays[8];
    uint8_t raw[128] = {0};
    const uint16_t first = (uint16_t)(THING_TYPE_WEAPON << 10);
    const uint16_t other_cell = (uint16_t)((1u << 14) | first | 1u);
    size_t count;

    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 4;
    dungeon.level_heights[0] = 3;
    dungeon.level_offsets[0] = 66;
    dungeon.square_bytes = 1;
    dungeon.raw_map_data_base = 66;
    dungeon.square_first_thing_base = 80;
    dungeon.square_first_thing_count = 2;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 2;
    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
    raw[69] = (uint8_t)((1u << 5) | 0x10u);
    write_fixture_u16(raw, 80, first);
    write_fixture_u16(raw, 82, THING_ENDOFLIST);
    write_fixture_u16(raw, 0, other_cell);
    write_fixture_u16(raw, 2, 8u);
    write_fixture_u16(raw, 4, THING_ENDOFLIST);
    write_fixture_u16(raw, 6, 25u);
    runtime.dungeon_handle = &dungeon;
    runtime.party_dir = 1;

    count = csb_v1_viewport_runtime_collect_thing_overlays(
        &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
    check_int("csb.f0115.piles.count", (int)count, 2);
    if (count < 2) return;
    /* F0124 visits relative cell 0 before cell 3. With direction 1,
     * these correspond to absolute cells 1 and 0 respectively. */
    check_int("csb.f0115.piles.first_shift",
              overlays[0].object_placement.sprite_pile_index, 8);
    check_int("csb.f0115.piles.other_cell_shift",
              overlays[1].object_placement.sprite_pile_index, 0);
}

static void test_csb_f0115_native_object_graphic_mapping(void)
{
    /* ReDMCSB DUNGEON.C G0237 rows 2..22 and 127..179 select an
     * ObjectAspectIndex. DUNVIEW.C G0209 then adds its
     * FirstNativeBitmapRelativeIndex to M612 (498). These regressions cover
     * the previously shifted potion family and JUNK subtype 25, which are
     * visible both as floor objects and as F0142 positive projectile objects. */
    check_int("csb.f0115.native.potion.mon",
              csb_v1_viewport_f0115_object_native_graphic_pc34(
                  THING_TYPE_POTION, 0, 0), 566);
    check_int("csb.f0115.native.potion.ros",
              csb_v1_viewport_f0115_object_native_graphic_pc34(
                  THING_TYPE_POTION, 6, 0), 501);
    check_int("csb.f0115.native.potion.kath_bomb",
              csb_v1_viewport_f0115_object_native_graphic_pc34(
                  THING_TYPE_POTION, 16, 0), 567);
    check_int("csb.f0115.native.potion.empty_flask",
              csb_v1_viewport_f0115_object_native_graphic_pc34(
                  THING_TYPE_POTION, 20, 0), 579);
    check_int("csb.f0115.native.junk.subtype25",
              csb_v1_viewport_f0115_object_native_graphic_pc34(
                  THING_TYPE_JUNK, 25, 0), 575);
    /* F0115:4802-4808 selects C2548 (not C2500) for the alcove pass, and
     * F0115:4854-4860 increments a MASK0x0010 chest native bitmap.  This
     * guards the M11 runtime binding: a real CSB chest in an alcove is G499,
     * while the same chest on the floor is G498. */
    check_int("csb.f0115.native.chest.floor_source_zone",
              csb_v1_viewport_f0115_object_native_graphic_for_source_zone_pc34(
                  THING_TYPE_CONTAINER, 0, 2500), 498);
    check_int("csb.f0115.native.chest.alcove_source_zone",
              csb_v1_viewport_f0115_object_native_graphic_for_source_zone_pc34(
                  THING_TYPE_CONTAINER, 0, 2548), 499);
    check_int("csb.f0115.native.scroll.alcove_source_zone",
              csb_v1_viewport_f0115_object_native_graphic_for_source_zone_pc34(
                  THING_TYPE_SCROLL, 0, 2548), 500);
}

static void test_csb_f0115_native_floor_mirror(void)
{
    /* G2028 row 1 is left, row 2 is right, row 0 is center.
     * G0209 MEDIA720 marks native graphics 498, 562 and 578, while
     * adjacent 563 and 580 have no FLIP_ON_RIGHT bit. */
    check_int("csb.f0115.mirror.left", csb_v1_viewport_f0115_native_floor_mirror_pc34(
        562, 2504, 1, 1), 0);
    check_int("csb.f0115.mirror.right", csb_v1_viewport_f0115_native_floor_mirror_pc34(
        562, 2508, 2, 0), 1);
    check_int("csb.f0115.mirror.center.right", csb_v1_viewport_f0115_native_floor_mirror_pc34(
        578, 2501, 0, 1), 1);
    check_int("csb.f0115.mirror.center.left", csb_v1_viewport_f0115_native_floor_mirror_pc34(
        498, 2500, 0, 0), 0);
    check_int("csb.f0115.mirror.unflagged.563", csb_v1_viewport_f0115_native_floor_mirror_pc34(
        563, 2501, 0, 1), 0);
    check_int("csb.f0115.mirror.unflagged.580", csb_v1_viewport_f0115_native_floor_mirror_pc34(
        580, 2501, 0, 1), 0);
    check_int("csb.f0115.mirror.alcove.unknown", csb_v1_viewport_f0115_native_floor_mirror_pc34(
        498, 2548, 0, 1), -1);
}

static void test_csb_f0115_amiga_object_palette(void)
{
    static const uint8_t d2[16] = {
        0, 1, 2, 3, 4, 3, 6, 7, 5, 9, 10, 11, 12, 13, 14, 15
    };
    static const uint8_t d3[16] = {
        0, 12, 1, 3, 4, 3, 0, 6, 3, 9, 10, 11, 0, 2, 14, 13
    };
    static const uint8_t source[5] = {1, 5, 8, 10, 15};
    static const uint8_t expected[5] = {12, 3, 3, 255, 13};
    uint8_t output[5] = {255, 255, 255, 255, 255};
    const uint8_t *map = csb_v1_viewport_f0115_amiga_object_palette_pc34(3);
    check_true("csb.f0115.amiga.palette.native",
        !csb_v1_viewport_f0115_amiga_object_palette_pc34(-1) &&
        !csb_v1_viewport_f0115_amiga_object_palette_pc34(0));
    for (int i = 1; i <= 4; ++i) {
        const uint8_t *actual =
            csb_v1_viewport_f0115_amiga_object_palette_pc34(i);
        check_true("csb.f0115.amiga.palette.bucket",
                   actual && memcmp(actual, i <= 2 ? d2 : d3, 16u) == 0);
    }
    check_true("csb.f0115.amiga.palette.blitted_pixels",
        map && dm1_v1_f0129_blit_indexed_pc34(source, 5, 1, output,
            5, 1, 0, 0, 5, 1, map, 0, 10) &&
        memcmp(output, expected, sizeof(expected)) == 0);
}

static void test_csb_f0115_object_blit_contracts(void)
{
    static const struct {
        DM1_ViewSquareIndex square;
        int redmcsb_index;
        int object_row;
        int layout_cell3;
        int layout_cell4;
        int raw_cell3;
        int raw_cell4;
        const char *function_name;
    } expected[] = {
        { DM1_VIEW_SQUARE_D3L2, 14, 3, 2515, 2516, 35283, 35284,
          "F0676_DrawD3L2" },
        { DM1_VIEW_SQUARE_D3R2, 15, 4, 2519, 2520, 35287, 35288,
          "F0677_DrawD3R2" },
    };

    check_int("csb.object_blit.count",
              (int)csb_v1_viewport_object_blit_spec_count(),
              (int)(sizeof(expected) / sizeof(expected[0])));
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        const CSB_V1_ViewportObjectBlitSpec *spec =
            csb_v1_viewport_get_object_blit_spec_for_square((int)expected[i].square);
        const CSB_V1_ViewportObjectVisibilitySpec *visibility =
            csb_v1_viewport_get_object_visibility_spec_for_square((int)expected[i].square);
        const CSB_V1_ViewportThingPassOrderSpec *order =
            csb_v1_viewport_get_thing_pass_order_spec_for_square((int)expected[i].square);
        char id[96];

        snprintf(id, sizeof(id), "csb.object_blit.%zu.present", i);
        check_true(id, spec != NULL);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.visibility_present", i);
        check_true(id, visibility != NULL);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.order_present", i);
        check_true(id, order != NULL);
        if (!spec || !visibility || !order) continue;

        snprintf(id, sizeof(id), "csb.object_blit.%zu.square", i);
        check_int(id, spec->view_square, (int)expected[i].square);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.redmcsb_index", i);
        check_int(id, spec->redmcsb_view_square_index, expected[i].redmcsb_index);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.depth", i);
        check_int(id, spec->view_depth, 3);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.row", i);
        check_int(id, spec->object_visibility_row, expected[i].object_row);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.visibility_row_match", i);
        check_int(id, spec->object_visibility_row, visibility->object_visibility_row);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.after_floor", i);
        check_int(id, order->f0115_objects_layer_order, 0);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.zone_base", i);
        check_int(id, spec->object_zone_base, 2500);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.zone_stride", i);
        check_int(id, spec->object_zone_cell_stride, 4);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.shift_mask", i);
        check_int(id, spec->shifts_objects_and_creatures, 0x8000);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.shift_set", i);
        check_int(id, spec->shift_set_index, 5);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.pile_shift_step", i);
        check_int(id, spec->pile_shift_advances_per_object, 1);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.transparent", i);
        check_int(id, spec->transparent_color, 10);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.uses_f0791", i);
        check_int(id, spec->uses_f0791_blit, 1);

        snprintf(id, sizeof(id), "csb.object_blit.%zu.layout_cell3", i);
        check_int(id, csb_v1_viewport_object_blit_layout_zone(spec, 3),
                  expected[i].layout_cell3);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.layout_cell4", i);
        check_int(id, csb_v1_viewport_object_blit_layout_zone(spec, 4),
                  expected[i].layout_cell4);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.raw_cell3", i);
        check_int(id, csb_v1_viewport_object_blit_zone(spec, 3),
                  expected[i].raw_cell3);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.raw_cell4", i);
        check_int(id, csb_v1_viewport_object_blit_zone(spec, 4),
                  expected[i].raw_cell4);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.function", i);
        check_true(id, strstr(spec->redmcsb_function, expected[i].function_name) != NULL);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.source_predicate", i);
        check_true(id, strstr(spec->source_lines, "4923 F0115") != NULL);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.source_zone", i);
        check_true(id, strstr(spec->source_lines, "5071-5082 C2500_ZONE_") != NULL &&
                       strstr(spec->source_lines, "MASK0x8000") != NULL);
        snprintf(id, sizeof(id), "csb.object_blit.%zu.source_blit", i);
        check_true(id, strstr(spec->source_lines, "5109 F0791") != NULL &&
                       strstr(spec->source_lines, "COORD.C:1129-1193") != NULL);
    }

    check_int("csb.object_blit.null_layout",
              csb_v1_viewport_object_blit_layout_zone(NULL, 3), -1);
    check_int("csb.object_blit.bad_layout_cell",
              csb_v1_viewport_object_blit_layout_zone(
                  csb_v1_viewport_get_object_blit_spec(0), 5), -1);
    check_int("csb.object_blit.null_raw",
              csb_v1_viewport_object_blit_zone(NULL, 3), -1);
    check_true("csb.object_blit.out_of_range",
               csb_v1_viewport_get_object_blit_spec(2) == NULL);
    check_true("csb.object_blit.unknown_square",
               csb_v1_viewport_get_object_blit_spec_for_square(999) == NULL);
}

static void test_csb_f0115_projectile_blit_contracts(void)
{
    static const struct {
        DM1_ViewSquareIndex square;
        int redmcsb_index;
        int projectile_row;
        int zone_cell2;
        int zone_cell3;
        int zone_cell4;
        const char *function_name;
    } expected[] = {
        { DM1_VIEW_SQUARE_D3L2, 14, 3, 2914, 2915, 2916, "F0676_DrawD3L2" },
        { DM1_VIEW_SQUARE_D3R2, 15, 4, 2918, 2919, 2920, "F0677_DrawD3R2" },
    };

    check_int("csb.projectile_blit.count",
              (int)csb_v1_viewport_projectile_blit_spec_count(),
              (int)(sizeof(expected) / sizeof(expected[0])));
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        const CSB_V1_ViewportProjectileBlitSpec *spec =
            csb_v1_viewport_get_projectile_blit_spec_for_square((int)expected[i].square);
        const CSB_V1_ViewportThingPassOrderSpec *order =
            csb_v1_viewport_get_thing_pass_order_spec_for_square((int)expected[i].square);
        char id[96];

        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.present", i);
        check_true(id, spec != NULL);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.order_present", i);
        check_true(id, order != NULL);
        if (!spec || !order) continue;

        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.square", i);
        check_int(id, spec->view_square, (int)expected[i].square);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.redmcsb_index", i);
        check_int(id, spec->redmcsb_view_square_index, expected[i].redmcsb_index);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.depth", i);
        check_int(id, spec->view_depth, 3);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.row", i);
        check_int(id, spec->projectile_visibility_row, expected[i].projectile_row);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.order_row_match", i);
        check_int(id, spec->projectile_visibility_row, order->f0115_projectile_g2028_row);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.zone_base", i);
        check_int(id, spec->projectile_zone_base, 2900);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.zone_stride", i);
        check_int(id, spec->projectile_zone_cell_stride, 4);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.projectile_type", i);
        check_int(id, spec->requires_projectile_type, 1);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.cell_match", i);
        check_int(id, spec->requires_thing_cell_match, 1);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.restart", i);
        check_int(id, spec->restarts_thing_list, 1);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.front_suppression", i);
        check_int(id, spec->suppresses_depth3_front_cells, 1);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.d0_suppression", i);
        check_int(id, spec->suppresses_depth0_back_cells, 0);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.derived_none", i);
        check_int(id, spec->derived_bitmap_cache_slot_for_scaled_path, -1);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.transparent", i);
        check_int(id, spec->transparent_color, 10);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.uses_f0791", i);
        check_int(id, spec->uses_f0791_blit, 1);

        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.reject_cell0", i);
        check_int(id, csb_v1_viewport_projectile_blit_zone(spec, 0), -1);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.reject_cell1", i);
        check_int(id, csb_v1_viewport_projectile_blit_zone(spec, 1), -1);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.zone_cell2", i);
        check_int(id, csb_v1_viewport_projectile_blit_zone(spec, 2),
                  expected[i].zone_cell2);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.zone_cell3", i);
        check_int(id, csb_v1_viewport_projectile_blit_zone(spec, 3),
                  expected[i].zone_cell3);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.zone_cell4", i);
        check_int(id, csb_v1_viewport_projectile_blit_zone(spec, 4),
                  expected[i].zone_cell4);

        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.function", i);
        check_true(id, strstr(spec->redmcsb_function, expected[i].function_name) != NULL);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.source_zone", i);
        check_true(id, strstr(spec->source_lines, "5668-5683 F0115") != NULL &&
                       strstr(spec->source_lines, "C2900_ZONE_ + row*4 + ViewCell") != NULL);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.source_scale", i);
        check_true(id, strstr(spec->source_lines, "5710-5722") != NULL);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.source_blit", i);
        check_true(id, strstr(spec->source_lines, "5881-5882 F0791") != NULL &&
                       strstr(spec->source_lines, "C10 transparency") != NULL);
        snprintf(id, sizeof(id), "csb.projectile_blit.%zu.source_coord", i);
        check_true(id, strstr(spec->source_lines, "COORD.C:1194-1239") != NULL);
    }

    {
        CSB_V1_ViewportRuntimeProjectileOverlayPlacement placement;

        /* F0127/F0115: D0C orders view cells 0/1 only. G2028
         * maps D0C to 11; absolute thing cells rotate with party facing. */
        for (int direction = 0; direction < 4; ++direction) {
            for (int view_cell = 0; view_cell < 4; ++view_cell) {
                int visible = csb_v1_viewport_runtime_projectile_overlay_placement(
                    direction, 10, 10, 10, 10, (direction + view_cell) & 3,
                    &placement);
                check_int("csb.projectile_overlay.party.visible", visible,
                          view_cell < 2);
                if (visible && view_cell < 2) {
                    check_int("csb.projectile_overlay.party.zone",
                              placement.source_zone, 2944 + view_cell);
                    check_int("csb.projectile_overlay.party.row",
                              placement.source_zone_row, 11);
                    check_int("csb.projectile_overlay.party.x",
                              placement.viewport_x, view_cell == 0 ? 66 : 158);
                    check_int("csb.projectile_overlay.party.y",
                              placement.viewport_y, 47);
                }
            }
        }

        memset(&placement, 0, sizeof(placement));
        check_int("csb.projectile_overlay.d3l2_cell2.visible",
                  csb_v1_viewport_runtime_projectile_overlay_placement(
                      0, 10, 10, 8, 7, 2, &placement),
                  1);
        check_int("csb.projectile_overlay.d3l2_cell2.square",
                  placement.view_square, (int)DM1_VIEW_SQUARE_D3L2);
        check_int("csb.projectile_overlay.d3l2_cell2.zone",
                  placement.source_zone, 2914);
        check_int("csb.projectile_overlay.d3l2_cell2.x",
                  placement.viewport_x, 2);
        check_int("csb.projectile_overlay.d3l2_cell2.y",
                  placement.viewport_y, 47);
        check_int("csb.projectile_overlay.d3l2_cell2.source_row",
                  placement.source_zone_row, 3);
        check_int("csb.projectile_overlay.d3l2_cell2.sprite_x",
                  placement.sprite_x, 0);
        check_int("csb.projectile_overlay.d3l2_cell2.sprite_y",
                  placement.sprite_y, 33);
        check_int("csb.projectile_overlay.d3l2_cell2.sprite_w",
                  placement.sprite_w, 224);
        check_int("csb.projectile_overlay.d3l2_cell2.sprite_h",
                  placement.sprite_h, 136);
        check_int("csb.projectile_overlay.d3l2_cell2.aspect_default",
                  placement.sprite_aspect_index, -1);
        check_int("csb.projectile_overlay.d3l2_cell2.relative_dir_default",
                  placement.sprite_relative_dir, -1);
        check_int("csb.projectile_overlay.d3l2_cell2.relative_cell_default",
                  placement.sprite_relative_cell, -1);
        check_int("csb.projectile_overlay.d3l2_cell2.material_thing_default",
                  placement.material_thing, -1);
        check_int("csb.projectile_overlay.d3l2_cell2.material_icon_default",
                  placement.material_icon_index, -1);
        check_int("csb.projectile_overlay.d3l2_cell2.gfx_default",
                  placement.sprite_graphic_index, -1);
        check_int("csb.projectile_overlay.d3l2_cell2.flip_default",
                  placement.sprite_flip_flags, 0);
        check_int("csb.projectile_overlay.d3l2_cell2.derived_none",
                  placement.sprite_derived_bitmap_cache_slot, -1);
        check_int("csb.projectile_overlay.d3l2_cell2.transparent",
                  placement.sprite_transparent_color, 10);
        check_int("csb.projectile_overlay.d3l2_cell2.uses_f0791",
                  placement.sprite_uses_f0791_blit, 1);
        {
            struct ProjectileInstance_Compat projectile;
            CSB_V1_ViewportRuntimeProjectileSpriteBlit blit;
            memset(&projectile, 0, sizeof(projectile));
            projectile.projectileSubtype = PROJECTILE_SUBTYPE_LIGHTNING_BOLT;
            projectile.direction = 1;
            projectile.mapX = 8;
            projectile.mapY = 7;
            check_int("csb.projectile_overlay.d3l2_cell2.bind_sprite",
                      csb_v1_viewport_runtime_bind_projectile_sprite(
                          0, &projectile, &placement), 1);
            check_int("csb.projectile_overlay.d3l2_cell2.bind_aspect",
                      placement.sprite_aspect_index,
                      DM1_PROJ_ASPECT_LIGHTNING_BOLT);
            check_int("csb.projectile_overlay.d3l2_cell2.bind_rel_dir",
                      placement.sprite_relative_dir, 1);
            check_int("csb.projectile_overlay.d3l2_cell2.bind_rel_cell",
                      placement.sprite_relative_cell, 2);
            check_int("csb.projectile_overlay.d3l2_cell2.bind_gfx",
                      placement.sprite_graphic_index,
                      dm1_v1_projectile_graphic_index(
                          DM1_PROJ_ASPECT_LIGHTNING_BOLT, 1));
            check_int("csb.projectile_overlay.d3l2_cell2.bind_flip",
                      placement.sprite_flip_flags,
                      dm1_v1_projectile_flip_flags(
                          DM1_PROJ_ASPECT_LIGHTNING_BOLT, 1, 2, 8, 7));
            check_int("csb.projectile_overlay.d3l2_cell2.sprite_blit",
                      csb_v1_viewport_runtime_projectile_sprite_blit(
                          &placement, &blit), 1);
            check_int("csb.projectile_overlay.d3l2_cell2.blit_x",
                      blit.x, 0);
            check_int("csb.projectile_overlay.d3l2_cell2.blit_y",
                      blit.y, 33);
            check_int("csb.projectile_overlay.d3l2_cell2.blit_w",
                      blit.w, 224);
            check_int("csb.projectile_overlay.d3l2_cell2.blit_h",
                      blit.h, 136);
            check_int("csb.projectile_overlay.d3l2_cell2.blit_gfx",
                      blit.graphic_index,
                      placement.sprite_graphic_index);
            check_int("csb.projectile_overlay.d3l2_cell2.blit_forward",
                      blit.forward, 3);
            check_int("csb.projectile_overlay.d3l2_cell2.blit_rel_dir",
                      blit.relative_dir, 1);
            check_int("csb.projectile_overlay.d3l2_cell2.blit_rel_cell",
                      blit.relative_cell, 2);
            check_int("csb.projectile_overlay.d3l2_cell2.blit_flip",
                      blit.flip_flags, placement.sprite_flip_flags);
            check_int("csb.projectile_overlay.d3l2_cell2.blit_source_row",
                      blit.source_zone_row, 3);
            check_int("csb.projectile_overlay.d3l2_cell2.blit_derived_none",
                      blit.derived_bitmap_cache_slot, -1);
            check_int("csb.projectile_overlay.d3l2_cell2.blit_transparent",
                      blit.transparent_color, 10);
            check_int("csb.projectile_overlay.d3l2_cell2.blit_uses_f0791",
                      blit.uses_f0791_blit, 1);
        }

        memset(&placement, 0, sizeof(placement));
        check_int("csb.projectile_overlay.d3l2_cell3.visible",
                  csb_v1_viewport_runtime_projectile_overlay_placement(
                      0, 10, 10, 8, 7, 3, &placement),
                  1);
        check_int("csb.projectile_overlay.d3l2_cell3.zone",
                  placement.source_zone, 2915);
        check_int("csb.projectile_overlay.d3l2_cell3.x",
                  placement.viewport_x, -35);

        memset(&placement, 0, sizeof(placement));
        check_int("csb.projectile_overlay.d3r2_cell2.visible",
                  csb_v1_viewport_runtime_projectile_overlay_placement(
                      0, 10, 10, 12, 7, 2, &placement),
                  1);
        check_int("csb.projectile_overlay.d3r2_cell2.square",
                  placement.view_square, (int)DM1_VIEW_SQUARE_D3R2);
        check_int("csb.projectile_overlay.d3r2_cell2.zone",
                  placement.source_zone, 2918);
        check_int("csb.projectile_overlay.d3r2_cell2.x",
                  placement.viewport_x, 258);
        check_int("csb.projectile_overlay.d3r2_cell2.y",
                  placement.viewport_y, 47);

        memset(&placement, 0, sizeof(placement));
        check_int("csb.projectile_overlay.d3r2_cell3.visible",
                  csb_v1_viewport_runtime_projectile_overlay_placement(
                      0, 10, 10, 12, 7, 3, &placement),
                  1);
        check_int("csb.projectile_overlay.d3r2_cell3.zone",
                  placement.source_zone, 2919);
        check_int("csb.projectile_overlay.d3r2_cell3.x",
                  placement.viewport_x, 202);

        memset(&placement, 0, sizeof(placement));
        check_int("csb.projectile_overlay.d3l2_front_cell_hidden",
                  csb_v1_viewport_runtime_projectile_overlay_placement(
                      0, 10, 10, 8, 7, 1, &placement),
                  0);
        check_int("csb.projectile_overlay.d3l2_front_cell_zone",
                  placement.source_zone, -1);

        memset(&placement, 0, sizeof(placement));
        check_int("csb.projectile_overlay.d2c_visible",
                  csb_v1_viewport_runtime_projectile_overlay_placement(
                      0, 10, 10, 10, 8, 2, &placement),
                  1);
        check_int("csb.projectile_overlay.d2c_zone",
                  placement.source_zone, 2922);
        check_int("csb.projectile_overlay.d2c_x",
                  placement.viewport_x, 136);
        check_int("csb.projectile_overlay.d2c_y",
                  placement.viewport_y, 47);
        check_int("csb.projectile_overlay.d2c_source_row",
                  placement.source_zone_row, 5);
        check_int("csb.projectile_overlay.d2c_sprite_x",
                  placement.sprite_x, 0);
        check_int("csb.projectile_overlay.d2c_sprite_y",
                  placement.sprite_y, 33);
        check_int("csb.projectile_overlay.d2c_sprite_w",
                  placement.sprite_w, 224);
        check_int("csb.projectile_overlay.d2c_sprite_h",
                  placement.sprite_h, 136);
        for (int dir = 0; dir < 4; ++dir) {
            for (int cell = 0; cell < 4; ++cell) {
                int px, py;
                csb_v1_viewport_runtime_map_from_relative(
                    dir, 10, 10, 2, 0, &px, &py);
                check_int("csb.projectile_overlay.d2c_visible_all",
                    csb_v1_viewport_runtime_projectile_overlay_placement(
                        dir, 10, 10, px, py, (cell + dir) & 3, &placement), 1);
                check_int("csb.projectile_overlay.d2c_relative_zone",
                          placement.source_zone, 2920 + cell);
            }
        }
        /* G2028 rows of the C2900 zones for every square F0115 can show. */
        {
            static const struct { int forward, side, row; } squares[] = {
                {3,0,0},{3,-1,1},{3,1,2},{3,-2,3},{3,2,4},{2,0,5},
                {2,-1,6},{2,1,7},{1,0,8},{1,-1,9},{1,1,10},{0,0,11}
            };
            for (size_t sq = 0; sq < sizeof(squares) / sizeof(squares[0]); ++sq)
                for (int dir = 0; dir < 4; ++dir)
                    for (int cell = 0; cell < 4; ++cell) {
                        int px, py;
                        const int shown = squares[sq].forward == 3 ? cell > 1 :
                            squares[sq].forward == 0 ? cell < 2 : 1;
                        csb_v1_viewport_runtime_map_from_relative(
                            dir, 10, 10, squares[sq].forward,
                            squares[sq].side, &px, &py);
                        check_int("csb.projectile_overlay.all.visible",
                            csb_v1_viewport_runtime_projectile_overlay_placement(
                                dir, 10, 10, px, py, (cell + dir) & 3,
                                &placement), shown);
                        check_int("csb.projectile_overlay.all.zone",
                            placement.source_zone, shown
                                ? 2900 + squares[sq].row * 4 + cell : -1);
                    }
        }
        {
            int row = 99;
            int x = 0;
            int y = 0;
            int w = 0;
            int h = 0;
            check_int("csb.projectile_overlay.rect.helper",
                      csb_v1_viewport_runtime_projectile_sprite_rect(
                          2914, 2, 47, &row, &x, &y, &w, &h), 1);
            check_int("csb.projectile_overlay.rect.helper.row", row, 3);
            check_int("csb.projectile_overlay.rect.helper.x", x, 0);
            check_int("csb.projectile_overlay.rect.helper.y", y, 33);
            check_int("csb.projectile_overlay.rect.helper.w", w, 224);
            check_int("csb.projectile_overlay.rect.helper.h", h, 136);
        }
        {
            CSB_V1_RuntimeProfile runtime;
            CSB_V1_DungeonData dungeon;
            struct ProjectileInstance_Compat projectile;
            uint8_t raw[16];
            uint16_t dagger = (uint16_t)((THING_TYPE_ARMOUR << 10) | 0);

            memset(&runtime, 0, sizeof(runtime));
            memset(&dungeon, 0, sizeof(dungeon));
            memset(&projectile, 0, sizeof(projectile));
            memset(raw, 0, sizeof(raw));
            dungeon.raw_data = raw;
            dungeon.raw_size = (int)sizeof(raw);
            dungeon.thing_type_counts[THING_TYPE_ARMOUR] = 1;
            dungeon.thing_data_bases[THING_TYPE_ARMOUR] = 0;
            write_fixture_u16(raw, 0, THING_ENDOFLIST);
            write_fixture_u16(raw, 2, 8u);
            runtime.dungeon_handle = &dungeon;
            projectile.reserved1 = dagger;
            placement.material_thing = -1;
            placement.material_icon_index = -1;

            check_int("csb.projectile_overlay.material_bind",
                      csb_v1_viewport_runtime_bind_projectile_material(
                          &runtime, &projectile, &placement),
                      1);
            check_int("csb.projectile_overlay.material_bind_thing",
                      placement.material_thing, dagger);
            check_int("csb.projectile_overlay.material_bind_icon",
                      placement.material_icon_index, 84);
            check_int("csb.projectile_overlay.material_bind_object_aspect",
                      placement.material_object_aspect_index,
                      dm1_item_aspect_index(THING_TYPE_ARMOUR, 8));
            {
                CSB_V1_ViewportRuntimeProjectileObjectSpriteBlit object_blit;
                CSB_V1_ViewportRuntimeProjectileOverlayPlacement c2900_placement =
                    placement;
                /* ReDMCSB DUNVIEW.C F0115:5683,5896-5900: D3L2 row 3,
                 * view cell 2 selects C2900 zone 2914 before the positive
                 * F0142 branch re-enters T0115015. */
                c2900_placement.forward = 3;
                c2900_placement.side = -2;
                c2900_placement.view_cell = 2;
                c2900_placement.source_zone_row = 3;
                c2900_placement.source_zone = 2914;
                c2900_placement.visible = 1;
                check_int("csb.projectile_overlay.material_object_blit",
                          csb_v1_viewport_runtime_projectile_object_sprite_blit(
                              &c2900_placement, &object_blit),
                          1);
                check_int("csb.projectile_overlay.material_object_blit.graphic",
                          object_blit.graphic_index,
                          csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                              THING_TYPE_ARMOUR, 8));
                check_int("csb.projectile_overlay.material_object_blit.aspect",
                          object_blit.object_aspect_index,
                          dm1_item_aspect_index(THING_TYPE_ARMOUR, 8));
                check_int("csb.projectile_overlay.material_object_blit.row",
                          object_blit.source_zone_row,
                          3);
            }
            {
                /* DUNGEON.C F0142: a thrown dagger (weapon 8) has its own
                 * flight picture, G0210 aspect 1, not the arrow's. */
                CSB_V1_ViewportRuntimeProjectileOverlayPlacement weapon;
                memset(&weapon, 0, sizeof(weapon));
                weapon.sprite_relative_dir = weapon.sprite_relative_cell = -1;
                dungeon.thing_type_counts[THING_TYPE_ARMOUR] = 0;
                dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
                dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
                projectile.reserved1 = (int)(THING_TYPE_WEAPON << 10);
                check_int("csb.projectile_overlay.dagger_bind",
                          csb_v1_viewport_runtime_bind_projectile_material(
                              &runtime, &projectile, &weapon), 1);
                check_int("csb.projectile_overlay.dagger_not_object",
                          weapon.material_object_aspect_index, -1);
                check_int("csb.projectile_overlay.dagger_aspect",
                          weapon.sprite_aspect_index, 1);
                check_int("csb.projectile_overlay.dagger_graphic",
                          weapon.sprite_graphic_index,
                          dm1_v1_projectile_graphic_index(1, 0));
                projectile.reserved1 = dagger;
                dungeon.thing_type_counts[THING_TYPE_WEAPON] = 0;
                dungeon.thing_type_counts[THING_TYPE_ARMOUR] = 1;
            }
            {
                /* STARTUP2.C G0238 ends where G0237 starts; row 8 is the
                 * dagger, whose Attributes 0x0200 select aspect ordinal 2. */
                static uint8_t c559[CSB_V1_CSBWIN_OBJDESC_022F_DECODED_SIZE];
                unsigned int ordinal = 0;
                memset(c559, 0, sizeof(c559));
                c559[CSB_V1_CSBWIN_OBJDESC_022F_TABLE_OFFSET - (46 - 8) * 6 + 4] = 2;
                check_int("csb.atari.g0238.dagger",
                          csb_v1_csbwin_objdesc_022f_weapon_m066(
                              c559, sizeof(c559), 8u, &ordinal) &&
                              ordinal == 2u, 1);
            }
            /* DEFS.H:2389: M614 is 486 on the C696 media. */
            check_int("csb.media720.explosion_graphic",
                      csb_v1_fmtowns_f0115_explosion_graphic(0), 486);
            check_int("csb.media720.smoke_graphic",
                      csb_v1_fmtowns_f0115_explosion_graphic(3), 488);
            placement.material_thing = -1;
            placement.material_icon_index = -1;
            check_int("csb.projectile_overlay.material_bind_no_runtime",
                      csb_v1_viewport_runtime_bind_projectile_material(
                          NULL, &projectile, &placement),
                      0);
            check_int("csb.projectile_overlay.material_bind_no_runtime_thing",
                      placement.material_thing, dagger);
            check_int("csb.projectile_overlay.material_bind_no_runtime_icon",
                      placement.material_icon_index, -1);
        }
    }

    {
        const uint8_t source[6] = { 1, 10, 2, 3, 4, 5 };
        uint8_t destination[6] = { 88, 88, 88, 88, 88, 88 };
        const CSB_V1_ViewportProjectileBlitSpec *spec =
            csb_v1_viewport_get_projectile_blit_spec(0);

        /* ReDMCSB: DUNVIEW.C F0115 lines 5755-5762 and 5791-5802 set
         * horizontal/vertical flip bits; lines 5881-5882 forward them to
         * F0791 with C10 transparency for the PC34/I34 projectile blit. */
        check_int("csb.projectile_blit.synthetic_pixels",
                  csb_v1_viewport_projectile_blit_pixels(
                      spec, 0x0001 | 0x0002, source, 3, destination, 3, 3, 2),
                  5);
        check_int("csb.projectile_blit.synthetic_pixel_0", destination[0], 5);
        check_int("csb.projectile_blit.synthetic_pixel_1", destination[1], 4);
        check_int("csb.projectile_blit.synthetic_pixel_2", destination[2], 3);
        check_int("csb.projectile_blit.synthetic_pixel_3", destination[3], 2);
        check_int("csb.projectile_blit.synthetic_transparent", destination[4], 88);
        check_int("csb.projectile_blit.synthetic_pixel_5", destination[5], 1);
    }

    check_int("csb.projectile_blit.null_zone",
              csb_v1_viewport_projectile_blit_zone(NULL, 2), -1);
    check_int("csb.projectile_blit.bad_cell",
              csb_v1_viewport_projectile_blit_zone(
                  csb_v1_viewport_get_projectile_blit_spec(0), 5), -1);
    check_int("csb.projectile_blit.null_pixels",
              csb_v1_viewport_projectile_blit_pixels(NULL, 0, NULL, 0, NULL, 0, 0, 0), -1);
    check_int("csb.projectile_blit.bad_stride",
              csb_v1_viewport_projectile_blit_pixels(
                  csb_v1_viewport_get_projectile_blit_spec(0), 0,
                  (const uint8_t *)"x", 2, (uint8_t *)"x", 3, 3, 1), -1);
    check_true("csb.projectile_blit.out_of_range",
               csb_v1_viewport_get_projectile_blit_spec(2) == NULL);
    check_true("csb.projectile_blit.unknown_square",
               csb_v1_viewport_get_projectile_blit_spec_for_square(999) == NULL);
}

static void test_csb_creature_visibility_zone_contracts(void)
{
    static const struct {
        DM1_ViewSquareIndex square;
        int redmcsb_index;
        int creature_row;
        int zone_cell2;
        int zone_cell3;
        int coord1_cell4;
        const char *function_name;
    } expected[] = {
        { DM1_VIEW_SQUARE_D3L2, 14, 3, 35985, 35986, 36052, "F0676_DrawD3L2" },
        { DM1_VIEW_SQUARE_D3R2, 15, 4, 35990, 35991, 36057, "F0677_DrawD3R2" },
    };

    check_int("csb.creature_visibility.count",
              (int)csb_v1_viewport_creature_visibility_spec_count(),
              (int)(sizeof(expected) / sizeof(expected[0])));
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        const CSB_V1_ViewportCreatureVisibilitySpec *spec =
            csb_v1_viewport_get_creature_visibility_spec_for_square((int)expected[i].square);
        const CSB_V1_ViewportThingPassOrderSpec *order =
            csb_v1_viewport_get_thing_pass_order_spec_for_square((int)expected[i].square);
        char id[96];

        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.present", i);
        check_true(id, spec != NULL);
        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.order_present", i);
        check_true(id, order != NULL);
        if (!spec || !order) continue;

        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.square", i);
        check_int(id, spec->view_square, (int)expected[i].square);
        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.redmcsb_index", i);
        check_int(id, spec->redmcsb_view_square_index, expected[i].redmcsb_index);
        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.depth", i);
        check_int(id, spec->view_depth, 3);
        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.row", i);
        check_int(id, spec->creature_visibility_row, expected[i].creature_row);
        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.group_marker", i);
        check_int(id, spec->requires_group_marker, 1);
        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.reject_missing_row", i);
        check_int(id, spec->rejects_missing_creature_row, 1);
        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.zone_base", i);
        check_int(id, spec->creature_zone_base, 3200);
        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.coord_stride", i);
        check_int(id, spec->creature_coordinate_set_stride, 65);
        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.cell_stride", i);
        check_int(id, spec->creature_zone_cell_stride, 5);
        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.shift_mask", i);
        check_int(id, spec->shifts_objects_and_creatures, 0x8000);

        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.zone_cell2", i);
        check_int(id, csb_v1_viewport_creature_visibility_zone(spec, 0, 2),
                  expected[i].zone_cell2);
        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.zone_cell3", i);
        check_int(id, csb_v1_viewport_creature_visibility_zone(spec, 0, 3),
                  expected[i].zone_cell3);
        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.coord1_cell4", i);
        check_int(id, csb_v1_viewport_creature_visibility_zone(spec, 1, 4),
                  expected[i].coord1_cell4);

        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.after_objects", i);
        check_int(id, order->f0115_objects_layer_order < order->f0115_creatures_layer_order, 1);
        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.before_projectiles", i);
        check_int(id, order->f0115_creatures_layer_order < order->f0115_projectiles_layer_order, 1);
        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.function", i);
        check_true(id, strstr(spec->redmcsb_function, expected[i].function_name) != NULL);
        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.source_g2033", i);
        check_true(id, strstr(spec->source_lines, "G2033") != NULL);
        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.source_group", i);
        check_true(id, strstr(spec->source_lines, "4840-4842") != NULL);
        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.source_zone", i);
        check_true(id, strstr(spec->source_lines, "5615-5627 C3200_ZONE_") != NULL &&
                       strstr(spec->source_lines, "MASK0x8000") != NULL);
        snprintf(id, sizeof(id), "csb.creature_visibility.%zu.source_coord", i);
        check_true(id, strstr(spec->source_lines, "COORD.C:1248-1251") != NULL &&
                       strstr(spec->source_lines, "2074-2075") != NULL);
    }

    check_int("csb.creature_visibility.null_zone",
              csb_v1_viewport_creature_visibility_zone(NULL, 0, 2), -1);
    check_int("csb.creature_visibility.bad_coord",
              csb_v1_viewport_creature_visibility_zone(
                  csb_v1_viewport_get_creature_visibility_spec(0), -1, 2), -1);
    check_int("csb.creature_visibility.bad_cell",
              csb_v1_viewport_creature_visibility_zone(
                  csb_v1_viewport_get_creature_visibility_spec(0), 0, 5), -1);
    check_true("csb.creature_visibility.out_of_range",
               csb_v1_viewport_get_creature_visibility_spec(2) == NULL);
    check_true("csb.creature_visibility.unknown_square",
               csb_v1_viewport_get_creature_visibility_spec_for_square(999) == NULL);
}

static void test_csb_f0115_explosion_blit_contracts(void)
{
    static const struct {
        DM1_ViewSquareIndex square;
        int redmcsb_index;
        int explosion_row;
        int field_aspect;
        int field_zone;
        int rebirth_step1_zone;
        int rebirth_step2_zone;
        int centered_zone;
        int side_zone0;
        int side_zone1;
        const char *function_name;
    } expected[] = {
        { DM1_VIEW_SQUARE_D3L2, 14, 6, 0, 702, 3006, 3013, 3020, 3043, 3044,
          "F0676_DrawD3L2" },
        { DM1_VIEW_SQUARE_D3R2, 15, 7, 1, 703, 3007, 3014, 3021, 3045, 3046,
          "F0677_DrawD3R2" },
    };

    check_int("csb.explosion_blit.count",
              (int)csb_v1_viewport_explosion_blit_spec_count(),
              (int)(sizeof(expected) / sizeof(expected[0])));
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        const CSB_V1_ViewportExplosionBlitSpec *spec =
            csb_v1_viewport_get_explosion_blit_spec_for_square((int)expected[i].square);
        const CSB_V1_ViewportThingPassOrderSpec *order =
            csb_v1_viewport_get_thing_pass_order_spec_for_square((int)expected[i].square);
        char id[96];

        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.present", i);
        check_true(id, spec != NULL);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.order_present", i);
        check_true(id, order != NULL);
        if (!spec || !order) continue;

        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.square", i);
        check_int(id, spec->view_square, (int)expected[i].square);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.redmcsb_index", i);
        check_int(id, spec->redmcsb_view_square_index, expected[i].redmcsb_index);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.depth", i);
        check_int(id, spec->view_depth, 3);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.row", i);
        check_int(id, spec->explosion_row, expected[i].explosion_row);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.field_aspect", i);
        check_int(id, spec->field_aspect_index, expected[i].field_aspect);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.after_cells", i);
        check_int(id, spec->restarts_thing_list_after_cells, 1);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.order_after_cells", i);
        check_int(id, order->f0115_explosions_after_all_cells, 1);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.rebirth_cell_match", i);
        check_int(id, spec->rebirth_requires_visible_row_and_cell_match, 1);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.fluxcage_defers", i);
        check_int(id, spec->fluxcage_defers_to_field, 1);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.field_zone", i);
        check_int(id, spec->fluxcage_field_zone, expected[i].field_zone);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.step1_base", i);
        check_int(id, spec->rebirth_step1_zone_base, 3000);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.step2_base", i);
        check_int(id, spec->rebirth_step2_zone_base, 3007);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.centered_base", i);
        check_int(id, spec->centered_zone_base, 3014);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.side_base", i);
        check_int(id, spec->side_zone_base, 3031);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.side_stride", i);
        check_int(id, spec->side_zone_cell_stride, 2);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.transparent", i);
        check_int(id, spec->transparent_color, 10);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.uses_f0791", i);
        check_int(id, spec->uses_f0791_blit, 1);

        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.rebirth_step1_zone", i);
        check_int(id, csb_v1_viewport_explosion_rebirth_step1_zone(spec),
                  expected[i].rebirth_step1_zone);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.rebirth_step2_zone", i);
        check_int(id, csb_v1_viewport_explosion_rebirth_step2_zone(spec),
                  expected[i].rebirth_step2_zone);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.centered_zone", i);
        check_int(id, csb_v1_viewport_explosion_centered_zone(spec),
                  expected[i].centered_zone);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.side_zone0", i);
        check_int(id, csb_v1_viewport_explosion_side_zone(spec, 0),
                  expected[i].side_zone0);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.side_zone1", i);
        check_int(id, csb_v1_viewport_explosion_side_zone(spec, 1),
                  expected[i].side_zone1);

        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.function", i);
        check_true(id, strstr(spec->redmcsb_function, expected[i].function_name) != NULL);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.source_restart", i);
        check_true(id, strstr(spec->source_lines, "5915-5933") != NULL);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.source_rows", i);
        check_true(id, strstr(spec->source_lines, "5920-5924 G2034/G2035") != NULL);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.source_zones", i);
        check_true(id, strstr(spec->source_lines, "C3000") != NULL &&
                       strstr(spec->source_lines, "C3031") != NULL);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.source_blit", i);
        check_true(id, strstr(spec->source_lines, "6192-6193 F0791") != NULL);
        snprintf(id, sizeof(id), "csb.explosion_blit.%zu.source_fluxcage", i);
        check_true(id, strstr(spec->source_lines, "6202-6219 fluxcage") != NULL);
    }

    check_int("csb.explosion_blit.null_step1",
              csb_v1_viewport_explosion_rebirth_step1_zone(NULL), -1);
    check_int("csb.explosion_blit.null_step2",
              csb_v1_viewport_explosion_rebirth_step2_zone(NULL), -1);
    check_int("csb.explosion_blit.null_centered",
              csb_v1_viewport_explosion_centered_zone(NULL), -1);
    check_int("csb.explosion_blit.null_side",
              csb_v1_viewport_explosion_side_zone(NULL, 0), -1);
    check_int("csb.explosion_blit.bad_side_cell",
              csb_v1_viewport_explosion_side_zone(
                  csb_v1_viewport_get_explosion_blit_spec(0), 2), -1);
    check_true("csb.explosion_blit.out_of_range",
               csb_v1_viewport_get_explosion_blit_spec(2) == NULL);
    check_true("csb.explosion_blit.unknown_square",
               csb_v1_viewport_get_explosion_blit_spec_for_square(999) == NULL);
}

static void test_csb_teleporter_field_route_contracts(void)
{
    static const struct {
        DM1_ViewSquareIndex square;
        int redmcsb_index;
        int field_aspect;
        int field_zone;
        int has_floor_route;
        int has_thing_order;
        int after_thing_pass;
        const char *function_name;
        const char *route_anchor;
        const char *f0108_anchor;
        const char *f0115_anchor;
        const char *zone_anchor;
    } expected[] = {
        { DM1_VIEW_SQUARE_D3L2, 14, 0, 702, 1, 1, 1, "F0676_DrawD3L2",
          "6288-6290", "6284 F0108", "6286 F0115", "C702_ZONE_WALL_D3L2" },
        { DM1_VIEW_SQUARE_D3R2, 15, 1, 703, 1, 1, 1, "F0677_DrawD3R2",
          "6355-6357", "6351 F0108", "6353 F0115", "C703_ZONE_WALL_D3R2" },
        { DM1_VIEW_SQUARE_D2L2, 9, 5, 707, 0, 0, 0, "F0678_DrawD2L2",
          "6863-6865", "without F0108", "without F0115", "C707_ZONE_WALL_D2L2" },
        { DM1_VIEW_SQUARE_D2R2, 10, 6, 708, 0, 0, 0, "F0679_DrawD2R2",
          "6894-6896", "without F0108", "without F0115", "C708_ZONE_WALL_D2R2" },
    };

    check_int("csb.teleporter_field.count",
              (int)csb_v1_viewport_teleporter_field_spec_count(),
              (int)(sizeof(expected) / sizeof(expected[0])));
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        const CSB_V1_ViewportTeleporterFieldSpec *spec =
            csb_v1_viewport_get_teleporter_field_spec_for_square((int)expected[i].square);
        const CSB_V1_ViewportFloorOrnamentRouteSpec *floor_route =
            csb_v1_viewport_get_floor_ornament_route_spec_for_square((int)expected[i].square);
        const CSB_V1_ViewportThingPassOrderSpec *thing_order =
            csb_v1_viewport_get_thing_pass_order_spec_for_square((int)expected[i].square);
        char id[96];

        snprintf(id, sizeof(id), "csb.teleporter_field.%zu.present", i);
        check_true(id, spec != NULL);
        snprintf(id, sizeof(id), "csb.teleporter_field.%zu.floor_route_present", i);
        check_true(id, expected[i].has_floor_route ? floor_route != NULL : floor_route == NULL);
        snprintf(id, sizeof(id), "csb.teleporter_field.%zu.thing_order_present", i);
        check_true(id, expected[i].has_thing_order ? thing_order != NULL : thing_order == NULL);
        if (!spec) continue;

        snprintf(id, sizeof(id), "csb.teleporter_field.%zu.square", i);
        check_int(id, spec->view_square, (int)expected[i].square);
        snprintf(id, sizeof(id), "csb.teleporter_field.%zu.redmcsb_index", i);
        check_int(id, spec->redmcsb_view_square_index, expected[i].redmcsb_index);
        snprintf(id, sizeof(id), "csb.teleporter_field.%zu.teleporter_only", i);
        check_int(id, spec->draws_only_for_teleporter, 1);
        snprintf(id, sizeof(id), "csb.teleporter_field.%zu.after_thing_pass", i);
        check_int(id, spec->after_thing_pass, expected[i].after_thing_pass);
        snprintf(id, sizeof(id), "csb.teleporter_field.%zu.field_aspect", i);
        check_int(id, spec->field_aspect_index, expected[i].field_aspect);
        snprintf(id, sizeof(id), "csb.teleporter_field.%zu.field_zone", i);
        check_int(id, spec->field_zone, expected[i].field_zone);
        snprintf(id, sizeof(id), "csb.teleporter_field.%zu.uses_f0113", i);
        check_int(id, spec->uses_f0113_draw_field, 1);
        if (floor_route) {
            snprintf(id, sizeof(id), "csb.teleporter_field.%zu.floor_branch", i);
            check_int(id, floor_route->draws_corridor_floor_ornament, 1);
        }
        if (thing_order) {
            snprintf(id, sizeof(id), "csb.teleporter_field.%zu.thing_branch", i);
            check_int(id, thing_order->corridor_cell_order > 0, 1);
        }
        snprintf(id, sizeof(id), "csb.teleporter_field.%zu.function", i);
        check_true(id, strstr(spec->redmcsb_function, expected[i].function_name) != NULL);

        /* ReDMCSB: DUNVIEW.C F0676/F0677 lines 6288-6290 and 6355-6357
         * draw F0113 after D3L2/D3R2 F0108/F0115 work. F0678/F0679 lines
         * 6863-6865 and 6894-6896 draw D2L2/D2R2 teleporter fields with
         * no floor/thing pass. Line 377 supplies G2035; DEFS.H 4042-4048
         * supplies the C702/C703/C707/C708 wall zones. */
        snprintf(id, sizeof(id), "csb.teleporter_field.%zu.source_route", i);
        check_true(id, strstr(spec->source_lines, expected[i].route_anchor) != NULL);
        snprintf(id, sizeof(id), "csb.teleporter_field.%zu.source_f0108", i);
        check_true(id, strstr(spec->source_lines, expected[i].f0108_anchor) != NULL);
        snprintf(id, sizeof(id), "csb.teleporter_field.%zu.source_f0115", i);
        check_true(id, strstr(spec->source_lines, expected[i].f0115_anchor) != NULL);
        snprintf(id, sizeof(id), "csb.teleporter_field.%zu.source_g2035", i);
        check_true(id, strstr(spec->source_lines, "DUNVIEW.C:377 G2035") != NULL);
        snprintf(id, sizeof(id), "csb.teleporter_field.%zu.source_f0113", i);
        check_true(id, strstr(spec->source_lines, "4382-4409 F0113") != NULL);
        snprintf(id, sizeof(id), "csb.teleporter_field.%zu.source_zone", i);
        check_true(id, strstr(spec->source_lines, expected[i].zone_anchor) != NULL);
    }

    check_true("csb.teleporter_field.out_of_range",
               csb_v1_viewport_get_teleporter_field_spec(4) == NULL);
    check_true("csb.teleporter_field.unknown_square",
               csb_v1_viewport_get_teleporter_field_spec_for_square(999) == NULL);
}

static void test_csb_f31_d3_side_field_native_plan(void)
{
    for (int side = -1; side <= 1; side += 2) {
        DM1_FieldRenderPlanPc34 plan;
        DM1_FieldAssetBindingPc34 binding;
        check_int("csb.f31.field.found",
            dm1_viewport_3d_f31_field_plan_pc34(3, side, &plan), 1);
        check_int("csb.f31.field.x", plan.dstX, side < 0 ? 7 : 134);
        check_int("csb.f31.field.y", plan.dstY, 25);
        check_int("csb.f31.field.width", plan.dstW, 83);
        check_int("csb.f31.field.height", plan.dstH, 49);
        check_int("csb.f31.field.binding",
            dm1_v1_field_asset_binding_pc34(&plan, &binding), 1);
        check_int("csb.f31.field.graphic", binding.fieldGraphicIndex, 76);
        check_int("csb.f31.field.mask", binding.maskGraphicIndex, 71);
        check_int("csb.f31.field.flip", binding.maskFlip, side > 0);
    }
    {
        DM1_FieldRenderPlanPc34 plan;
        check_int("csb.f31.field.other_depth",
            dm1_viewport_3d_f31_field_plan_pc34(2, 1, &plan), 0);
        check_int("csb.f31.field.center",
            dm1_viewport_3d_f31_field_plan_pc34(3, 0, &plan), 0);
    }
}

/* Native Amiga door bitmaps have asymmetric edge markers to verify both
 * placement and horizontal reflection through the live viewport dispatcher. */
static int test_amiga_door_raster_provider(void *user, int index,
    const uint8_t **pixels, int *width, int *height)
{
    static uint8_t bitmap[102 * 94];
    (void)user;
    switch (index) {
        case 89: *width = 10; *height = 42; break;
        case 92: *width = 70; *height = 3; break;
        case 88: *width = 18; *height = 65; break;
        case 91: *width = 102; *height = 4; break;
        case 87: *width = 25; *height = 94; break;
        default: return 0;
    }
    memset(bitmap, 5, sizeof(bitmap));
    for (int y = 0; y < *height; ++y) {
        bitmap[y * *width] = 7;
        bitmap[y * *width + *width - 1] = 9;
    }
    *pixels = bitmap;
    return 1;
}

static void test_amiga_front_door_raster(void)
{
    static const struct {
        int row, left, right, y, width, top_x, top_y, top_pixel;
    } cases[] = {
        {0, 82, 132, 27, 10, -1, -1, 0},
        {1, 65, 141, 21, 18, 83, 21, 5},
        {2, 44, 155, 13, 25, 61, 12, 7}
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        CSB_V1_ViewportConfig cfg;
        uint8_t grid[49], aspects[49], screen[320 * 200];
        memset(grid, 0x20, sizeof(grid));
        memset(aspects, 1, sizeof(aspects));
        memset(screen, 0x55, sizeof(screen));
        grid[cases[i].row * 7 + 3] = 0x88;
        aspects[cases[i].row * 7 + 3] = 17;
        csb_v1_viewport_init(&cfg);
        cfg.viewport_pixels = screen;
        cfg.viewport_stride = 320;
        cfg.amiga_background_parity = 1;
        cfg.real_graphics_session = 1;
        cfg.graphic_provider_callback = test_amiga_door_raster_provider;
        csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
        cfg.dungeon_aspect_grid = aspects;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        int row = cases[i].y * 320;
        check_int("amiga.door.left.first", screen[row + cases[i].left], 7);
        check_int("amiga.door.left.last", screen[row + cases[i].left + cases[i].width - 1], 9);
        check_int("amiga.door.right.first", screen[row + cases[i].right], 9);
        check_int("amiga.door.right.last", screen[row + cases[i].right + cases[i].width - 1], 7);
        if (cases[i].top_x >= 0)
            check_int("amiga.door.top.pixel",
                      screen[cases[i].top_y * 320 + cases[i].top_x], cases[i].top_pixel);
    }
}

static void test_csb_f31_door_frame_native_origins(void)
{
    static const struct {
        const int *(*table)(void);
        int x, y;
    } cases[] = {
        {dm1_v1_g0164_table_pc34, 16, 27},
        {dm1_v1_g0165_table_pc34, 192, 26},
        {dm1_v1_g0166_table_pc34, 82, 27},
        {dm1_v1_g0167_table_pc34, 132, 27},
        {dm1_v1_g0168_table_pc34, 65, 21},
        {dm1_v1_g0169_table_pc34, 141, 21},
        {dm1_v1_g0170_table_pc34, 44, 13},
        {dm1_v1_g0171_table_pc34, 155, 13},
        {dm1_v1_g0172_table_pc34, 96, 0},
        {dm1_v1_g0173_table_pc34, 6, 22},
        {dm1_v1_g0174_table_pc34, 77, 21},
        {dm1_v1_g0175_table_pc34, 160, 22},
        {dm1_v1_g0176_table_pc34, 0, 14},
        {dm1_v1_g0177_table_pc34, 61, 12},
        {dm1_v1_g0178_table_pc34, 122, 14}
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        int x = -1, y = -1;
        check_int("csb.f31.frame.found",
            dm1_viewport_3d_f31_door_frame_origin_pc34(cases[i].table(), &x, &y), 1);
        check_int("csb.f31.frame.x", x, cases[i].x);
        check_int("csb.f31.frame.y", y, cases[i].y);
    }
}

static void test_csb_f31_side_door_native_zones(void)
{
    for (int right = 0; right < 2; ++right) {
        DM1_SideDoorBlitPc34 out[2];
        int x = right ? 150 : 30;
        check_int("csb.f31.side.open",
            csb_v1_viewport_f31_side_door_blits_pc34(right, 0, 0, 44, 38, out), 0);
        check_int("csb.f31.side.closed_count",
            csb_v1_viewport_f31_side_door_blits_pc34(right, 4, 0, 44, 38, out), 1);
        check_int("csb.f31.side.closed_src", out[0].srcX, right ? 0 : 1);
        check_int("csb.f31.side.closed_x", out[0].dstX, right ? 151 : 30);
        check_int("csb.f31.side.closed_width", out[0].width, 43);
        for (int state = 1; state <= 3; ++state) {
            check_int("csb.f31.side.vertical_count",
                csb_v1_viewport_f31_side_door_blits_pc34(right, state, 1, 44, 38, out), 1);
            check_int("csb.f31.side.vertical_src", out[0].srcY, 37 - 10 * state);
            check_int("csb.f31.side.vertical_y", out[0].dstY, 29);
            check_int("csb.f31.side.vertical_height", out[0].height, 10 * state + 1);
            check_int("csb.f31.side.horizontal_count",
                csb_v1_viewport_f31_side_door_blits_pc34(right, state, 0, 44, 38, out), 2);
            check_int("csb.f31.side.first_src", out[0].srcX, 43 - 6 * state);
            check_int("csb.f31.side.first_x", out[0].dstX, x);
            check_int("csb.f31.side.first_width", out[0].width, 6 * state + 1);
            check_int("csb.f31.side.second_src", out[1].srcX, 0);
            check_int("csb.f31.side.second_x", out[1].dstX, x + 48 - 6 * state);
            check_int("csb.f31.side.second_width", out[1].width, 6 * state - 4);
        }
    }
}

static void test_csb_f31_center_door_native_zones(void)
{
    /* F31 C696 C3790..99, C3760..69 and C3730..39. Expected
     * rectangles include F0635 parent clipping and F0111's source shift. */
    static const struct {
        int x, y, width, height, closed_y, closed_height, half_height;
        int vertical_src[3], vertical_height[3];
        int left_src[3], left_width[3], right_x[3], right_width[3];
    } cases[] = {
        {64, 15, 96, 88, 16, 86, 87, {65,43,21}, {23,45,67},
         {83,71,59}, {13,25,37}, {148,136,124}, {12,24,36}},
        {80, 24, 64, 61, 24, 59, 59, {44,29,14}, {17,32,47},
         {55,47,39}, {9,17,25}, {136,128,120}, {8,16,24}},
        {90, 29, 44, 38, 30, 38, 38, {27,17,7}, {11,21,31},
         {37,31,25}, {7,13,19}, {132,126,120}, {2,8,14}}
    };
    for (int depth = 0; depth < 3; ++depth) {
        DM1_CenterDoorBlitPc34 out[2];
        const int w = cases[depth].width, h = cases[depth].height;
        check_int("csb.f31.center.open",
            csb_v1_viewport_f31_center_door_blits_pc34(depth, 0, 0, w, h, out), 0);
        check_int("csb.f31.center.invalid_media",
            csb_v1_viewport_f31_center_door_blits_pc34(depth, 4, 0, w, h - 1, out), 0);
        for (int state = 4; state <= 5; ++state) {
            check_int("csb.f31.center.closed_count",
                csb_v1_viewport_f31_center_door_blits_pc34(depth, state, 0, w, h, out), 1);
            check_int("csb.f31.center.closed_y", out[0].dstY, cases[depth].closed_y);
            check_int("csb.f31.center.closed_height", out[0].height, cases[depth].closed_height);
        }
        for (int state = 1; state <= 3; ++state) {
            int s = state - 1;
            check_int("csb.f31.center.vertical_count",
                csb_v1_viewport_f31_center_door_blits_pc34(depth, state, 1, w, h, out), 1);
            check_int("csb.f31.center.vertical_src", out[0].srcY, cases[depth].vertical_src[s]);
            check_int("csb.f31.center.vertical_y", out[0].dstY, cases[depth].y);
            check_int("csb.f31.center.vertical_height", out[0].height, cases[depth].vertical_height[s]);
            check_int("csb.f31.center.horizontal_count",
                csb_v1_viewport_f31_center_door_blits_pc34(depth, state, 0, w, h, out), 2);
            check_int("csb.f31.center.left_src", out[0].srcX, cases[depth].left_src[s]);
            check_int("csb.f31.center.left_x", out[0].dstX, cases[depth].x);
            check_int("csb.f31.center.left_y", out[0].dstY, cases[depth].y);
            check_int("csb.f31.center.left_width", out[0].width, cases[depth].left_width[s]);
            check_int("csb.f31.center.left_height", out[0].height, cases[depth].half_height);
            check_int("csb.f31.center.right_src", out[1].srcX, 0);
            check_int("csb.f31.center.right_x", out[1].dstX, cases[depth].right_x[s]);
            check_int("csb.f31.center.right_width", out[1].width, cases[depth].right_width[s]);
        }
    }
}

static void test_csb_f0111_door_panel_blit_contracts(void)
{
    static const struct {
        DM1_ViewSquareIndex square;
        int zone;
        int parent_record;
        int dst_x;
        int vertical_state2_zone;
        int horizontal_state2_first_zone;
        int horizontal_state2_final_zone;
        const char *function_name;
        const char *zone_anchor;
    } expected[] = {
        { DM1_VIEW_SQUARE_D3L2, 3700, 129, 24, 3702, 3708, 20089,
          "F0676_DrawD3L2", "C3700_ZONE_DOOR_D3L2" },
        { DM1_VIEW_SQUARE_D3R2, 3710, 130, 88, 3712, 3718, 20099,
          "F0677_DrawD3R2", "C3710_ZONE_DOOR_D3R2" },
    };

    check_int("csb.door_panel_blit.count",
              (int)csb_v1_viewport_door_panel_blit_spec_count(),
              (int)(sizeof(expected) / sizeof(expected[0])));
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        const CSB_V1_ViewportDoorPanelBlitSpec *spec =
            csb_v1_viewport_get_door_panel_blit_spec_for_square((int)expected[i].square);
        const CSB_V1_ViewportThingPassOrderSpec *order =
            csb_v1_viewport_get_thing_pass_order_spec_for_square((int)expected[i].square);
        char id[96];

        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.present", i);
        check_true(id, spec != NULL);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.order_present", i);
        check_true(id, order != NULL);
        if (!spec || !order) continue;

        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.square", i);
        check_int(id, spec->view_square, (int)expected[i].square);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.zone", i);
        check_int(id, spec->door_zone_base, expected[i].zone);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.closed_record_type", i);
        check_int(id, spec->closed_record_type, 1);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.parent", i);
        check_int(id, spec->closed_parent_record, expected[i].parent_record);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.parent_x", i);
        check_int(id, spec->closed_parent_x, expected[i].dst_x);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.parent_y", i);
        check_int(id, spec->closed_parent_y, 28);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.clip_record", i);
        check_int(id, spec->clip_record, 126);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.native_width", i);
        check_int(id, spec->native_bitmap_width, 48);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.native_height", i);
        check_int(id, spec->native_bitmap_height, 41);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.clipped_width", i);
        check_int(id, spec->clipped_width, 48);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.clipped_height", i);
        check_int(id, spec->clipped_height, 40);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.dst_x", i);
        check_int(id, spec->closed_dst_x, expected[i].dst_x);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.dst_y", i);
        check_int(id, spec->closed_dst_y, 28);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.ornament_index", i);
        check_int(id, spec->door_ornament_index, 0);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.skip_open", i);
        check_int(id, spec->skips_open_state, 1);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.state_shift", i);
        check_int(id, spec->shifts_zone_by_state, 1);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.half1_offset", i);
        check_int(id, spec->horizontal_first_half_zone_offset, 6);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.half2_offset", i);
        check_int(id, spec->horizontal_second_half_zone_offset, 3);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.destroyed_state", i);
        check_int(id, spec->destroyed_state, 5);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.destroyed_mask", i);
        check_int(id, spec->destroyed_mask_ornament_ordinal, 15);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.destroyed_view_slot", i);
        check_int(id, spec->destroyed_mask_uses_view_ornament_index, 1);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.transparent", i);
        check_int(id, spec->transparent_color, 10);

        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.open_first_zone", i);
        check_int(id, csb_v1_viewport_door_panel_first_half_zone(spec, 0, 1), -1);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.open_final_zone", i);
        check_int(id, csb_v1_viewport_door_panel_final_zone(spec, 0, 1), -1);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.closed_final_zone", i);
        check_int(id, csb_v1_viewport_door_panel_final_zone(spec, 4, 0), expected[i].zone);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.destroyed_final_zone", i);
        check_int(id, csb_v1_viewport_door_panel_final_zone(spec, spec->destroyed_state, 1),
                  expected[i].zone);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.vertical_partial_first_zone", i);
        check_int(id, csb_v1_viewport_door_panel_first_half_zone(spec, 2, 0), -1);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.vertical_partial_final_zone", i);
        check_int(id, csb_v1_viewport_door_panel_final_zone(spec, 2, 0),
                  expected[i].vertical_state2_zone);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.horizontal_partial_first_zone", i);
        check_int(id, csb_v1_viewport_door_panel_first_half_zone(spec, 2, 1),
                  expected[i].horizontal_state2_first_zone);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.horizontal_partial_final_zone", i);
        check_int(id, csb_v1_viewport_door_panel_final_zone(spec, 2, 1),
                  expected[i].horizontal_state2_final_zone);

        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.order_before", i);
        check_int(id, order->door_front_rear_f0115_order < order->door_front_f0111_order, 1);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.order_after", i);
        check_int(id, order->door_front_f0111_order < order->door_front_front_f0115_order, 1);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.function", i);
        check_true(id, strstr(spec->redmcsb_function, expected[i].function_name) != NULL);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.zone_source", i);
        check_true(id, strstr(spec->source_lines, expected[i].zone_anchor) != NULL);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.f0111_source", i);
        check_true(id, strstr(spec->source_lines, "F0111:4248") != NULL &&
                       strstr(spec->source_lines, "4298-4321") != NULL &&
                       strstr(spec->source_lines, "4334 F0791") != NULL);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.destroyed_source", i);
        check_true(id, strstr(spec->source_lines, "4301-4302") != NULL &&
                       strstr(spec->source_lines, "C15 destroyed mask") != NULL);
        snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.coord_source", i);
        check_true(id, strstr(spec->source_lines, "COORD.C") != NULL);

        {
            uint8_t source[48 * 41];
            uint8_t destination[48 * 41];
            for (size_t j = 0; j < sizeof(source); ++j) source[j] = 10;
            for (size_t j = 0; j < sizeof(destination); ++j) destination[j] = 77;
            source[0] = 1;
            source[47] = 2;
            source[(39 * 48) + 0] = 3;
            source[(39 * 48) + 47] = 4;
            source[40 * 48] = 5;

            /* ReDMCSB: DUNVIEW.C F0111 lines 4248 and 4334, with
             * COORD.C lines 1556-1560. State 0 draws nothing; non-open
             * states blit the D3 48x41 source through the 48x40 panel clip
             * and preserve C10 transparent pixels in the destination. */
            snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.closed_pixels", i);
            check_int(id, csb_v1_viewport_door_panel_blit_pixels(
                          spec, 4, source, 48, destination, 48), 4);
            snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.pixel_0_0", i);
            check_int(id, destination[0], 1);
            snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.transparent_0_1", i);
            check_int(id, destination[1], 77);
            snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.pixel_47_0", i);
            check_int(id, destination[47], 2);
            snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.pixel_0_39", i);
            check_int(id, destination[39 * 48], 3);
            snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.pixel_47_39", i);
            check_int(id, destination[(39 * 48) + 47], 4);
            snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.clips_row40", i);
            check_int(id, destination[40 * 48], 77);

            for (size_t j = 0; j < sizeof(destination); ++j) destination[j] = 66;
            /* ReDMCSB: DUNVIEW.C F0111 lines 4301-4302 applies
             * C15_DOOR_ORNAMENT_DESTROYED_MASK to P0128_i_ViewDoorOrnamentIndex
             * for C5_DOOR_STATE_DESTROYED, then still reaches the final F0791
             * transparent blit at line 4334. */
            snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.destroyed_pixels", i);
            check_int(id, csb_v1_viewport_door_panel_blit_pixels(
                          spec, spec->destroyed_state, source, 48, destination, 48), 4);
            snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.destroyed_pixel_0_0", i);
            check_int(id, destination[0], 1);
            snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.destroyed_transparent", i);
            check_int(id, destination[1], 66);

            for (size_t j = 0; j < sizeof(destination); ++j) destination[j] = 88;
            snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.open_skips", i);
            check_int(id, csb_v1_viewport_door_panel_blit_pixels(
                          spec, 0, source, 48, destination, 48), 0);
            snprintf(id, sizeof(id), "csb.door_panel_blit.%zu.open_preserves", i);
            check_int(id, destination[0], 88);
        }
    }

    check_int("csb.door_panel_blit.null_pixels",
              csb_v1_viewport_door_panel_blit_pixels(NULL, 4, NULL, 0, NULL, 0), -1);
    check_int("csb.door_panel_blit.bad_source_stride",
              csb_v1_viewport_door_panel_blit_pixels(
                  csb_v1_viewport_get_door_panel_blit_spec(0), 4, (const uint8_t *)"x", 47,
                  (uint8_t *)"x", 48), -1);
    check_int("csb.door_panel_blit.null_first_zone",
              csb_v1_viewport_door_panel_first_half_zone(NULL, 2, 1), -1);
    check_int("csb.door_panel_blit.bad_first_zone_state",
              csb_v1_viewport_door_panel_first_half_zone(
                  csb_v1_viewport_get_door_panel_blit_spec(0), -1, 1), -1);
    check_int("csb.door_panel_blit.null_final_zone",
              csb_v1_viewport_door_panel_final_zone(NULL, 2, 1), -1);
    check_int("csb.door_panel_blit.bad_final_zone_state",
              csb_v1_viewport_door_panel_final_zone(
                  csb_v1_viewport_get_door_panel_blit_spec(0), -1, 1), -1);
    check_true("csb.door_panel_blit.out_of_range",
               csb_v1_viewport_get_door_panel_blit_spec(2) == NULL);
    check_true("csb.door_panel_blit.unknown_square",
               csb_v1_viewport_get_door_panel_blit_spec_for_square(999) == NULL);
}

static void test_csb_runtime_overlay_placement_contracts(void)
{
    CSB_V1_ViewportRuntimeObjectOverlayPlacement object_place;
    CSB_V1_ViewportRuntimeGroupOverlayPlacement group_place;
    CSB_V1_ViewportRuntimeExplosionOverlayPlacement explosion_place;
    CSB_V1_ViewportRuntimeObjectSpriteBlit object_sprite_blit;
    CSB_V1_ViewportRuntimeObjectIconBlit object_icon_blit;
    CSB_V1_ViewportRuntimeGroupSpriteBlit group_sprite_blit;
    int min_side = 99;
    int max_side = -99;
    int map_x = 0;
    int map_y = 0;

    check_int("csb.f0115_object_shift.direction0_cell0_pile0",
              csb_v1_viewport_f0115_object_shift_index(0, 0, 0), 0);
    check_int("csb.f0115_object_shift.direction3_cell0_pile0",
              csb_v1_viewport_f0115_object_shift_index(3, 0, 0), 8);
    check_int("csb.f0115_object_shift.direction3_cell0_pile1",
              csb_v1_viewport_f0115_object_shift_index(3, 0, 1), 9);
    check_int("csb.f0115_object_shift.direction1_cell3_wrap",
              csb_v1_viewport_f0115_object_shift_index(1, 3, 16), 0);
    check_int("csb.f0115_object_shift.invalid_direction",
              csb_v1_viewport_f0115_object_shift_index(4, 0, 0), -1);
    check_int("csb.f0115_object_shift.invalid_relative_cell",
              csb_v1_viewport_f0115_object_shift_index(0, 4, 0), -1);

    check_true("csb.runtime_overlay_scan.d1.range",
               csb_v1_viewport_runtime_overlay_side_range(
                   1, &min_side, &max_side) == 1);
    check_int("csb.runtime_overlay_scan.d1.min", min_side, -1);
    check_int("csb.runtime_overlay_scan.d1.max", max_side, 1);
    check_true("csb.runtime_overlay_scan.d2.range",
               csb_v1_viewport_runtime_overlay_side_range(
                   2, &min_side, &max_side) == 1);
    check_int("csb.runtime_overlay_scan.d2.min", min_side, -1);
    check_int("csb.runtime_overlay_scan.d2.max", max_side, 1);
    check_true("csb.runtime_overlay_scan.d3.range",
               csb_v1_viewport_runtime_overlay_side_range(
                   3, &min_side, &max_side) == 1);
    check_int("csb.runtime_overlay_scan.d3.min", min_side, -2);
    check_int("csb.runtime_overlay_scan.d3.max", max_side, 2);
    check_int("csb.runtime_overlay_scan.bad_forward",
              csb_v1_viewport_runtime_overlay_side_range(
                  4, &min_side, &max_side), 0);
    check_int("csb.runtime_overlay_scan.bad_min", min_side, 0);
    check_int("csb.runtime_overlay_scan.bad_max", max_side, -1);

    csb_v1_viewport_runtime_map_from_relative(0, 10, 10, 3, -2,
                                              &map_x, &map_y);
    check_int("csb.runtime_overlay_scan.map_north.x", map_x, 8);
    check_int("csb.runtime_overlay_scan.map_north.y", map_y, 7);
    csb_v1_viewport_runtime_map_from_relative(1, 10, 10, 3, -2,
                                              &map_x, &map_y);
    check_int("csb.runtime_overlay_scan.map_east.x", map_x, 13);
    check_int("csb.runtime_overlay_scan.map_east.y", map_y, 8);
    csb_v1_viewport_runtime_map_from_relative(2, 10, 10, 3, -2,
                                              &map_x, &map_y);
    check_int("csb.runtime_overlay_scan.map_south.x", map_x, 12);
    check_int("csb.runtime_overlay_scan.map_south.y", map_y, 13);
    csb_v1_viewport_runtime_map_from_relative(3, 10, 10, 3, -2,
                                              &map_x, &map_y);
    check_int("csb.runtime_overlay_scan.map_west.x", map_x, 7);
    check_int("csb.runtime_overlay_scan.map_west.y", map_y, 12);

    {
        uint8_t raw[8 * 8 * 2];
        CSB_V1_DungeonData dungeon;
        uint8_t viewport_grid[CSB_V1_MAX_SQUARE_SIZE * CSB_V1_MAX_SQUARE_SIZE];
        CSB_V1_ViewportRuntimeOverlayCell cells[16];
        size_t cell_count;
        int forward;
        int side;
        int thing_id = 17;

        memset(raw, 0, sizeof(raw));
        memset(&dungeon, 0, sizeof(dungeon));
        dungeon.level_count = 1;
        dungeon.level_widths[0] = 8;
        dungeon.level_heights[0] = 8;
        dungeon.level_offsets[0] = 0;
        dungeon.square_bytes = 2;
        dungeon.raw_data = raw;
        dungeon.raw_size = (int)sizeof(raw);
        put_fixture_square16(raw, 8, 8, 1, 1, 7);
        put_fixture_square16(raw, 8, 8, 7, 7, 3);
        memset(viewport_grid, 0x55, sizeof(viewport_grid));
        check_int("csb.viewport_grid.build.valid",
                  csb_v1_viewport_build_dungeon_grid(
                      &dungeon, 999, viewport_grid), 1);
        check_int("csb.viewport_grid.build.origin_wall",
                  viewport_grid[0], 0);
        check_int("csb.viewport_grid.build.square_1_1",
                  viewport_grid[1 * 32 + 1], 7);
        check_int("csb.viewport_grid.build.square_7_7",
                  viewport_grid[7 * 32 + 7], 3);
        check_int("csb.viewport_grid.build.out_of_bounds_wall",
                  viewport_grid[8 * 32 + 8], 0);
        memset(viewport_grid, 0x55, sizeof(viewport_grid));
        check_int("csb.viewport_grid.build.invalid",
                  csb_v1_viewport_build_dungeon_grid(
                      NULL, 0, viewport_grid), 0);
        check_int("csb.viewport_grid.build.invalid_zeroed",
                  viewport_grid[31 * 32 + 31], 0);

        memset(raw, 0, sizeof(raw));
        for (forward = 3; forward >= 1; --forward) {
            int side_min = 0;
            int side_max = -1;
            (void)csb_v1_viewport_runtime_overlay_side_range(
                forward, &side_min, &side_max);
            for (side = side_min; side <= side_max; ++side) {
                int sx = 0;
                int sy = 0;
                csb_v1_viewport_runtime_map_from_relative(
                    0, 4, 4, forward, side, &sx, &sy);
                put_fixture_square16(raw,
                                     8,
                                     8,
                                     sx,
                                     sy,
                                     (uint16_t)((thing_id++ << 5) | 1));
            }
        }

        cell_count = csb_v1_viewport_runtime_collect_overlay_cells(
            &dungeon, 0, 0, 4, 4, cells, sizeof(cells) / sizeof(cells[0]));
        check_int("csb.runtime_overlay_scan.collect.count",
                  (int)cell_count, 11);
        check_int("csb.runtime_overlay_scan.collect.first.forward",
                  cells[0].forward, 3);
        check_int("csb.runtime_overlay_scan.collect.first.side",
                  cells[0].side, -2);
        check_int("csb.runtime_overlay_scan.collect.first.x",
                  cells[0].map_x, 2);
        check_int("csb.runtime_overlay_scan.collect.first.y",
                  cells[0].map_y, 1);
        check_int("csb.runtime_overlay_scan.collect.first.thing",
                  cells[0].first_thing, 17);
        check_int("csb.runtime_overlay_scan.collect.last.forward",
                  cells[10].forward, 1);
        check_int("csb.runtime_overlay_scan.collect.last.side",
                  cells[10].side, 1);
        check_int("csb.runtime_overlay_scan.collect.last.x",
                  cells[10].map_x, 5);
        check_int("csb.runtime_overlay_scan.collect.last.y",
                  cells[10].map_y, 3);
        check_int("csb.runtime_overlay_scan.collect.last.thing",
                  cells[10].first_thing, 27);

        /* ReDMCSB Atari F0161 may return THING_PARTY for a square whose
         * present list has no floor Thing. This cell must survive collection
         * so F0115's Thing consumers can stop on the sentinel. */
        {
            uint8_t atari_raw[2048];
            memset(atari_raw, 0, sizeof(atari_raw));
            memset(&dungeon, 0, sizeof(dungeon));
            dungeon.level_count = 1;
            dungeon.level_widths[0] = 16;
            dungeon.level_heights[0] = 16;
            dungeon.level_offsets[0] = 1024;
            dungeon.square_bytes = 1;
            dungeon.raw_map_data_base = 1024;
            dungeon.square_first_thing_base = 1024 + 16 * 16;
            dungeon.square_first_thing_count = 1;
            dungeon.raw_data = atari_raw;
            dungeon.raw_size = (int)sizeof(atari_raw);
            /* Facing north from (8,8), forward 1/side 0 is (8,7). */
            atari_raw[1024 + 8 * 16 + 7] = (uint8_t)((1u << 5) | 0x10u);
            write_fixture_u16(atari_raw, 44 + 16 + 8 * 2, 0);
            write_fixture_u16(atari_raw, dungeon.square_first_thing_base,
                              THING_NONE);
            cell_count = csb_v1_viewport_runtime_collect_overlay_cells(
                &dungeon, 0, 0, 8, 8, cells,
                sizeof(cells) / sizeof(cells[0]));
            check_int("csb.runtime_overlay_scan.party_head_count",
                      (int)cell_count, 1);
            check_true("csb.runtime_overlay_scan.party_head_retained",
                       cells[0].map_x == 8 && cells[0].map_y == 7 &&
                       cells[0].first_thing == THING_NONE);
        }

        memset(&dungeon, 0, sizeof(dungeon));
        dungeon.level_count = 1;
        dungeon.level_widths[0] = 8;
        dungeon.level_heights[0] = 8;
        dungeon.level_offsets[0] = 0;
        dungeon.square_bytes = 2;
        dungeon.raw_map_data_base = 66;
        dungeon.raw_data = raw;
        dungeon.raw_size = (int)sizeof(raw);
        put_fixture_square16(raw, 8, 8, 4, 3, 0);
        cell_count = csb_v1_viewport_runtime_collect_overlay_cells(
            &dungeon, 0, 0, 4, 4, cells, sizeof(cells) / sizeof(cells[0]));
        check_int("csb.runtime_overlay_scan.collect.wall_filter_count",
                  (int)cell_count, 10);
        check_true("csb.runtime_overlay_scan.square_wall_reject",
                   !csb_v1_viewport_runtime_square_allows_thing_overlay(
                       &dungeon, 0, 4, 3));
    }

    {
        CSB_V1_RuntimeProfile runtime;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[128];
        CSB_V1_ViewportRuntimeThingOverlay overlays[8];
        size_t overlay_count;
        uint16_t group = (uint16_t)((THING_TYPE_GROUP << 10) | 0);
        uint16_t dagger = (uint16_t)((THING_TYPE_WEAPON << 10) | 0);
        uint16_t bow = (uint16_t)((THING_TYPE_WEAPON << 10) | 1);

        memset(&runtime, 0, sizeof(runtime));
        memset(&dungeon, 0, sizeof(dungeon));
        memset(raw, 0, sizeof(raw));
        dungeon.level_count = 1;
        dungeon.level_widths[0] = 4;
        dungeon.level_heights[0] = 3;
        dungeon.level_offsets[0] = 66;
        dungeon.square_bytes = 1;
        dungeon.raw_map_data_base = 66;
        dungeon.square_first_thing_base = 80;
        dungeon.square_first_thing_count = 2;
        dungeon.raw_data = raw;
        dungeon.raw_size = (int)sizeof(raw);
        dungeon.thing_type_counts[THING_TYPE_GROUP] = 1;
        dungeon.thing_type_counts[THING_TYPE_WEAPON] = 2;
        dungeon.thing_data_bases[THING_TYPE_GROUP] = 96;
        dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
        raw[69] = (uint8_t)((1u << 5) | 0x10u);
        write_fixture_u16(raw, 80, group);
        write_fixture_u16(raw, 82, THING_ENDOFLIST);
        write_fixture_u16(raw, 96, dagger);
        write_fixture_u16(raw, 98, THING_ENDOFLIST);
        raw[100] = 6u;
        raw[101] = 0x08u;
        write_fixture_u16(raw, 102, 80u);
        write_fixture_u16(raw, 104, 70u);
        write_fixture_u16(raw, 110, (uint16_t)(1u << 5));
        write_fixture_u16(raw, 0, bow);
        write_fixture_u16(raw, 2, 8u);
        write_fixture_u16(raw, 4, THING_ENDOFLIST);
        write_fixture_u16(raw, 6, 25u);
        runtime.dungeon_handle = &dungeon;
        runtime.current_level = 0;
        runtime.party_x = 0;
        runtime.party_y = 0;
        runtime.party_dir = 1;
        runtime.active_group_state_count = 1;
        runtime.active_group_state[0].valid = 1;
        runtime.active_group_state[0].group_thing = group;
        runtime.active_group_state[0].map_index = 0;
        runtime.active_group_state[0].map_x = 1;
        runtime.active_group_state[0].map_y = 0;
        runtime.active_group_state[0].cells = 0x08u;
        /* Per-creature runtime directions deliberately differ from raw C04
         * direction (0), matching ACTIVE_GROUP ownership in F0115. */
        runtime.active_group_state[0].directions = 0x0eu;

        overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
            &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
        check_int("csb.runtime_thing_overlay_plan.count",
                  (int)overlay_count, 4);
        check_int("csb.runtime_thing_overlay_plan.first_object",
                  overlays[1].kind, CSB_V1_VIEWPORT_RUNTIME_OVERLAY_OBJECT);
        check_int("csb.runtime_thing_overlay_plan.first_thing",
                  overlays[1].thing, dagger);
        check_int("csb.runtime_thing_overlay_plan.first_pile",
                  overlays[1].object_pile_index, 0);
        check_int("csb.runtime_thing_overlay_plan.first_object_type",
                  overlays[1].object_placement.sprite_thing_type,
                  THING_TYPE_WEAPON);
        check_int("csb.runtime_thing_overlay_plan.first_object_subtype",
                  overlays[1].object_placement.sprite_subtype_index, 8);
        check_int("csb.runtime_thing_overlay_plan.first_object_cell",
                  overlays[1].object_placement.sprite_relative_cell, 3);
        check_int("csb.runtime_thing_overlay_plan.first_object_draw_pile",
                  overlays[1].object_placement.sprite_pile_index, 0);
        check_int("csb.runtime_thing_overlay_plan.absolute_cell_shift_row",
                  overlays[1].object_placement.sprite_pile_index,
                  csb_v1_viewport_f0115_object_shift_index(
                      runtime.party_dir,
                      overlays[1].object_placement.sprite_relative_cell,
                      overlays[1].object_pile_index));
        check_int("csb.runtime_thing_overlay_plan.first_object_icon",
                  overlays[1].object_placement.icon_index, 32);
        check_int("csb.runtime_thing_overlay_plan.first_marker_x",
                  overlays[1].object_placement.marker_screen_x, 78);
        check_int("csb.runtime_thing_overlay_plan.second_object",
                  overlays[2].kind, CSB_V1_VIEWPORT_RUNTIME_OVERLAY_OBJECT);
        check_int("csb.runtime_thing_overlay_plan.second_thing",
                  overlays[2].thing, bow);
        check_int("csb.runtime_thing_overlay_plan.second_pile",
                  overlays[2].object_pile_index, 1);
        /* F0115 walks view cells 0, 1, 3, 2 and finds each member by its
         * absolute cell, view cell + party direction (F0176). The one in
         * the back row comes before the objects of view cell 3. */
        check_int("csb.runtime_thing_overlay_plan.first_group",
                  overlays[0].kind, CSB_V1_VIEWPORT_RUNTIME_OVERLAY_GROUP);
        check_int("csb.runtime_thing_overlay_plan.first_group_slot",
                  overlays[0].group_slot_index, 1);
        check_int("csb.runtime_thing_overlay_plan.first_group_cell",
                  overlays[0].group_cell, 1);
        check_int("csb.runtime_thing_overlay_plan.first_group_type",
                  overlays[0].group_placement.sprite_creature_type, 6);
        check_int("csb.runtime_thing_overlay_plan.first_group_direction",
                  overlays[0].group_placement.sprite_direction, 3);
        check_int("csb.runtime_thing_overlay_plan.first_group_side",
                  overlays[0].group_placement.sprite_relative_side, 0);
        check_int("csb.runtime_thing_overlay_plan.second_group",
                  overlays[3].kind, CSB_V1_VIEWPORT_RUNTIME_OVERLAY_GROUP);
        check_int("csb.runtime_thing_overlay_plan.second_group_slot",
                  overlays[3].group_slot_index, 0);
        check_int("csb.runtime_thing_overlay_plan.second_group_cell",
                  overlays[3].group_cell, 3);
        check_int("csb.runtime_thing_overlay_plan.second_group_direction",
                  overlays[3].group_placement.sprite_direction, 2);
        check_int("csb.runtime_thing_overlay_plan.group_marker_x",
                  overlays[3].group_placement.marker_screen_x, 76);
        /* F0121 draws D2C before F0124 draws D1C. A creature
         * at D2C must not overpaint the nearer objects at D1C. */
        raw[72] = (uint8_t)((1u << 5) | 0x10u);
        write_fixture_u16(raw, 62, 0u); /* column 1 first list */
        write_fixture_u16(raw, 64, 1u); /* column 2 first list */
        write_fixture_u16(raw, 80, dagger);
        write_fixture_u16(raw, 82, group);
        write_fixture_u16(raw, 96, THING_ENDOFLIST);
        runtime.active_group_state[0].map_x = 2;
        overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
            &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
        check_int("csb.f0115.depth_order.count", (int)overlay_count, 4);
        check_int("csb.f0115.depth_order.far_kind", overlays[0].kind,
                  CSB_V1_VIEWPORT_RUNTIME_OVERLAY_GROUP);
        check_int("csb.f0115.depth_order.far_forward", overlays[0].forward, 2);
        check_int("csb.f0115.depth_order.near_kind", overlays[2].kind,
                  CSB_V1_VIEWPORT_RUNTIME_OVERLAY_OBJECT);
        check_int("csb.f0115.depth_order.near_forward", overlays[2].forward, 1);
        /* F0124's 0x3421 processes view cells 0, 1, 3, 2
         * independently of the linked-list order. */
        raw[72] = 0;
        write_fixture_u16(raw, 64, 0u);
        write_fixture_u16(raw, 80, (uint16_t)(dagger | (3u << 14)));
        write_fixture_u16(raw, 0, (uint16_t)(bow | (1u << 14)));
        write_fixture_u16(raw, 4, THING_ENDOFLIST);
        overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
            &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
        check_int("csb.f0115.center_cell_order.count", (int)overlay_count, 2);
        check_int("csb.f0115.center_cell_order.first_cell",
                  overlays[0].object_info.relative_cell, 0);
        check_int("csb.f0115.center_cell_order.last_cell",
                  overlays[1].object_info.relative_cell, 2);
        /* F0116/F0117 open D3L/R use 0x3421/0x4312. The
         * linked-list order must not override the view-cell order. */
        const int saved_variant = runtime.variant_id;
        runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
        raw[69] = raw[72] = 0;
        runtime.party_y = 1;
        raw[75] = (uint8_t)((1u << 5) | 0x10u);
        write_fixture_u16(raw, 64, 0u);
        write_fixture_u16(raw, 80, (uint16_t)(dagger | (3u << 14)));
        write_fixture_u16(raw, 0, (uint16_t)(bow | (0u << 14)));
        write_fixture_u16(raw, 4, THING_ENDOFLIST);
        overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
            &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
        check_int("csb.f0116.open_d3l.count", (int)overlay_count, 2);
        check_int("csb.f0116.open_d3l.first_cell",
                  overlays[0].object_info.relative_cell, 3);
        check_int("csb.f0116.open_d3l.last_cell",
                  overlays[1].object_info.relative_cell, 2);
        raw[75] = 0;
        raw[77] = (uint8_t)((1u << 5) | 0x10u);
        write_fixture_u16(raw, 80, (uint16_t)(dagger | (0u << 14)));
        write_fixture_u16(raw, 0, (uint16_t)(bow | (3u << 14)));
        overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
            &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
        check_int("csb.f0117.open_d3r.count", (int)overlay_count, 2);
        check_int("csb.f0117.open_d3r.first_cell",
                  overlays[0].object_info.relative_cell, 2);
        check_int("csb.f0117.open_d3r.last_cell",
                  overlays[1].object_info.relative_cell, 3);
        raw[77] = 0;
        /* F0122/F0123 select the lane's two cells in 0x0032/0x0041 order. */
        raw[69] = (uint8_t)((1u << 5) | 0x10u);
        write_fixture_u16(raw, 60, 0u);
        write_fixture_u16(raw, 80, (uint16_t)(dagger | (3u << 14)));
        write_fixture_u16(raw, 0, (uint16_t)(bow | (2u << 14)));
        write_fixture_u16(raw, 4, THING_ENDOFLIST);
        overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
            &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
        check_int("csb.f0122.open_d1l.count", (int)overlay_count, 2);
        check_int("csb.f0122.open_d1l.first", overlays[0].object_info.relative_cell, 1);
        check_int("csb.f0122.open_d1l.last", overlays[1].object_info.relative_cell, 2);
        write_fixture_u16(raw, 80, dagger); /* off-lane relative cell 3 */
        write_fixture_u16(raw, 0, THING_ENDOFLIST);
        overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
            &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
        check_int("csb.f0122.off_lane", (int)overlay_count, 0);
        raw[69] = 0;
        raw[71] = (uint8_t)((1u << 5) | 0x10u);
        write_fixture_u16(raw, 60, 0u);
        write_fixture_u16(raw, 80, dagger);
        write_fixture_u16(raw, 0, (uint16_t)(bow | (1u << 14)));
        write_fixture_u16(raw, 4, THING_ENDOFLIST);
        overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
            &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
        check_int("csb.f0123.open_d1r.count", (int)overlay_count, 2);
        check_int("csb.f0123.open_d1r.first", overlays[0].object_info.relative_cell, 0);
        check_int("csb.f0123.open_d1r.last", overlays[1].object_info.relative_cell, 3);
        raw[71] = 0;
        /* F0119/F0120 open D2L/R process 0x3421/0x4312. */
        raw[72] = (uint8_t)((1u << 5) | 0x10u);
        write_fixture_u16(raw, 64, 0u);
        write_fixture_u16(raw, 80, (uint16_t)(dagger | (0u << 14)));
        write_fixture_u16(raw, 0, (uint16_t)(bow | (1u << 14)));
        write_fixture_u16(raw, 4, THING_ENDOFLIST);
        overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
            &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
        check_int("csb.f0119.open_d2l.count", (int)overlay_count, 2);
        check_int("csb.f0119.open_d2l.first", overlays[0].object_info.relative_cell, 0);
        check_int("csb.f0119.open_d2l.last", overlays[1].object_info.relative_cell, 3);
        raw[72] = 0;
        raw[74] = (uint8_t)((1u << 5) | 0x10u);
        write_fixture_u16(raw, 64, 0u);
        write_fixture_u16(raw, 80, dagger);
        write_fixture_u16(raw, 0, (uint16_t)(bow | (1u << 14)));
        overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
            &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
        check_int("csb.f0120.open_d2r.count", (int)overlay_count, 2);
        check_int("csb.f0120.open_d2r.first", overlays[0].object_info.relative_cell, 0);
        check_int("csb.f0120.open_d2r.last", overlays[1].object_info.relative_cell, 3);
        raw[74] = 0;
        /* G2028[14..15] and G2033[14..15] are 3 and 4: F0676/F0677 draw the
         * objects and creatures of D3L2/D3R2. */
        runtime.party_y = 2;
        raw[75] = (uint8_t)((1u << 5) | 0x10u);
        write_fixture_u16(raw, 64, 0u);
        write_fixture_u16(raw, 80, dagger);
        write_fixture_u16(raw, 0, THING_ENDOFLIST);
        overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
            &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
        check_int("csb.f0676.d3l2.objects", (int)overlay_count, 1);
        raw[75] = 0;
        runtime.party_y = 0;
        raw[77] = (uint8_t)((1u << 5) | 0x10u);
        overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
            &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
        check_int("csb.f0677.d3r2.objects", (int)overlay_count, 1);
        raw[77] = 0;
        /* F0115 G2033[D0C] is -1. A group on the party square
         * does not produce a creature pass, while objects still draw. */
        raw[66] = (uint8_t)((1u << 5) | 0x10u);
        write_fixture_u16(raw, 60, 0u);
        write_fixture_u16(raw, 80, group);
        write_fixture_u16(raw, 96, THING_ENDOFLIST);
        runtime.active_group_state[0].map_x = 0;
        runtime.active_group_state[0].map_y = 0;
        overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
            &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
        check_int("csb.f0115.f31.d0c.no_group", (int)overlay_count, 0);
        write_fixture_u16(raw, 96, (uint16_t)(dagger | (1u << 14)));
        write_fixture_u16(raw, 0, THING_ENDOFLIST);
        overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
            &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
        check_int("csb.f0115.f31.d0c.object_count", (int)overlay_count, 1);
        check_int("csb.f0115.f31.d0c.object_kind", overlays[0].kind,
                  CSB_V1_VIEWPORT_RUNTIME_OVERLAY_OBJECT);
        raw[66] = 0;
        runtime.variant_id = saved_variant;
        /* F0124 calls F0115 with 0x0218 before the door and
         * 0x0349 afterwards. The closed door covers the first pass; the second pass
         * draws view cells 3 and 2 over the door. */
        raw[72] = 0;
        write_fixture_u16(raw, 64, 0u);
        raw[69] = (uint8_t)((4u << 5) | 0x10u | 4u);
        write_fixture_u16(raw, 80, (uint16_t)(dagger | (3u << 14)));
        write_fixture_u16(raw, 0, (uint16_t)(bow | (1u << 14)));
        write_fixture_u16(raw, 4, THING_ENDOFLIST);
        overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
            &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
        check_int("csb.f0115.closed_door.count", (int)overlay_count, 2);
        check_int("csb.f0115.closed_door.back_cell",
                  overlays[0].object_placement.sprite_relative_cell, 0);
        check_int("csb.f0115.closed_door.back_behind", overlays[0].behind_door, 1);
        check_int("csb.f0115.closed_door.front_cell",
                  overlays[1].object_placement.sprite_relative_cell, 2);
        check_int("csb.f0115.closed_door.front_behind", overlays[1].behind_door, 0);
        check_int("csb.f0115.closed_door.front_thing", overlays[1].thing,
                  dagger | (3u << 14));
        /* A group in the doorway: the member in the back row before the
         * door, the one in the front row after it. */
        write_fixture_u16(raw, 80, group);
        write_fixture_u16(raw, 96, THING_ENDOFLIST);
        runtime.active_group_state[0].map_x = 1;
        runtime.active_group_state[0].map_y = 0;
        overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
            &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
        check_int("csb.f0115.closed_door.group_count", (int)overlay_count, 2);
        check_int("csb.f0115.closed_door.group_back", overlays[0].behind_door, 1);
        check_int("csb.f0115.closed_door.group_back_cell", overlays[0].group_cell, 1);
        check_int("csb.f0115.closed_door.group_front", overlays[1].behind_door, 0);
        check_int("csb.f0115.closed_door.group_front_cell", overlays[1].group_cell, 3);
        /* One creature in the middle stands before the door. */
        runtime.active_group_state[0].cells = 0xffu;
        overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
            &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
        check_int("csb.f0115.closed_door.centered_count", (int)overlay_count, 1);
        check_int("csb.f0115.closed_door.centered_front", overlays[0].behind_door, 0);
        runtime.active_group_state[0].cells = 0x08u;
        write_fixture_u16(raw, 80, (uint16_t)(dagger | (3u << 14)));
        raw[69] |= 8u; /* Side door for east-facing party. */
        overlay_count = csb_v1_viewport_runtime_collect_thing_overlays(
            &runtime, overlays, sizeof(overlays) / sizeof(overlays[0]));
        check_int("csb.f0115.side_door.no_overlay", (int)overlay_count, 0);
        check_int("csb.runtime_thing_overlay_plan.null_runtime",
                  (int)csb_v1_viewport_runtime_collect_thing_overlays(
                      NULL, overlays, sizeof(overlays) / sizeof(overlays[0])),
                  0);
    }

    memset(&object_place, 0, sizeof(object_place));
    check_true("csb.runtime_object_overlay.d1c.visible",
               csb_v1_viewport_runtime_object_overlay_placement(
                   1, 0, 0, &object_place) == 1);
    check_int("csb.runtime_object_overlay.d1c.row",
              object_place.object_row, 8);
    check_int("csb.runtime_object_overlay.d1c.sprite_type_default",
              object_place.sprite_thing_type, -1);
    check_int("csb.runtime_object_overlay.d1c.sprite_subtype_default",
              object_place.sprite_subtype_index, -1);
    check_int("csb.runtime_object_overlay.d1c.sprite_cell",
              object_place.sprite_relative_cell, 0);
    check_int("csb.runtime_object_overlay.d1c.sprite_pile",
              object_place.sprite_pile_index, 0);
    check_int("csb.runtime_object_overlay.d1c.icon_default",
              object_place.icon_index, -1);
    check_int("csb.runtime_object_overlay.d1c.sprite_vp_x",
              object_place.sprite_viewport_x, 0);
    check_int("csb.runtime_object_overlay.d1c.sprite_vp_y",
              object_place.sprite_viewport_y, DM1_VIEWPORT_SCREEN_Y);
    check_int("csb.runtime_object_overlay.d1c.sprite_vp_w",
              object_place.sprite_viewport_w, DM1_VIEWPORT_WIDTH);
    check_int("csb.runtime_object_overlay.d1c.sprite_vp_h",
              object_place.sprite_viewport_h, DM1_VIEWPORT_HEIGHT);
    check_int("csb.runtime_object_overlay.d1c.sprite_depth",
              object_place.sprite_depth_index, 1);
    check_int("csb.runtime_object_overlay.d1c.view_square",
              object_place.view_square, 3);
    check_int("csb.runtime_object_overlay.d1c.screen_x",
              object_place.screen_x, 83);
    check_int("csb.runtime_object_overlay.d1c.screen_y",
              object_place.screen_y, 132);
    check_int("csb.runtime_object_overlay.d1c.source_zone",
              object_place.used_source_zone, 1);
    check_int("csb.runtime_object_overlay.d1c.pile0.scale",
              object_place.object_scale_index, 1);
    check_int("csb.runtime_object_overlay.d1c.pile0.shift_x",
              object_place.pile_shift_x, 1);
    check_int("csb.runtime_object_overlay.d1c.pile0.shift_y",
              object_place.pile_shift_y, -2);
    check_int("csb.runtime_object_overlay.d1c.pile0.marker_x",
              object_place.marker_screen_x, 84);
    check_int("csb.runtime_object_overlay.d1c.pile0.marker_y",
              object_place.marker_screen_y, 130);
    check_int("csb.runtime_object_overlay.d1c.pile0.icon_x",
              object_place.icon_screen_x, 79);
    check_int("csb.runtime_object_overlay.d1c.pile0.icon_y",
              object_place.icon_screen_y, 130);
    check_int("csb.runtime_object_overlay.d1c.pile0.icon_draw_x",
              object_place.icon_draw_x, 71);
    check_int("csb.runtime_object_overlay.d1c.pile0.icon_draw_y",
              object_place.icon_draw_y, 122);
    object_place.sprite_thing_type = THING_TYPE_WEAPON;
    object_place.sprite_subtype_index = 8;
    object_place.icon_index = 32;
    check_int("csb.runtime_object_overlay.d1c.sprite_blit",
              csb_v1_viewport_runtime_object_sprite_blit(
                  &object_place, &object_sprite_blit), 1);
    check_int("csb.runtime_object_overlay.d1c.sprite_blit.type",
              object_sprite_blit.thing_type, THING_TYPE_WEAPON);
    check_int("csb.runtime_object_overlay.d1c.sprite_blit.subtype",
              object_sprite_blit.subtype_index, 8);
    check_int("csb.runtime_object_overlay.d1c.sprite_blit.cell",
              object_sprite_blit.relative_cell, 0);
    check_int("csb.runtime_object_overlay.d1c.sprite_blit.pile",
              object_sprite_blit.pile_index, 0);
    check_int("csb.runtime_object_overlay.d1c.sprite_blit.vx",
              object_sprite_blit.viewport_x, 0);
    check_int("csb.runtime_object_overlay.d1c.sprite_blit.vy",
              object_sprite_blit.viewport_y, DM1_VIEWPORT_SCREEN_Y);
    check_int("csb.runtime_object_overlay.d1c.sprite_blit.row",
              object_sprite_blit.source_zone_row, 8);
    check_int("csb.runtime_object_overlay.d1c.sprite_blit.transparent",
              object_sprite_blit.transparent_color, 10);
    check_int("csb.runtime_object_overlay.d1c.sprite_blit.uses_f0791",
              object_sprite_blit.uses_f0791_blit, 1);
    check_int("csb.runtime_object_overlay.d1c.icon_blit",
              csb_v1_viewport_runtime_object_icon_blit(
                  &object_place, &object_icon_blit), 1);
    check_int("csb.runtime_object_overlay.d1c.icon_blit.icon",
              object_icon_blit.icon_index, 32);
    check_int("csb.runtime_object_overlay.d1c.icon_blit.x",
              object_icon_blit.draw_x, 71);
    check_int("csb.runtime_object_overlay.d1c.icon_blit.y",
              object_icon_blit.draw_y, 122);
    check_int("csb.runtime_object_overlay.d1c.icon_blit.transparent",
              object_icon_blit.transparent_color, 0);
    memset(&object_place, 0, sizeof(object_place));
    check_true("csb.runtime_object_overlay.d3l2.cell3.visible",
               csb_v1_viewport_runtime_object_overlay_placement(
                   3, -2, 3, &object_place) == 1);
    check_int("csb.runtime_object_overlay.d3l2.cell3.zone",
              object_place.source_zone, 35283);
    object_place.sprite_thing_type = THING_TYPE_WEAPON;
    object_place.sprite_subtype_index = 8;
    check_int("csb.runtime_object_overlay.d3l2.cell3.sprite_blit",
              csb_v1_viewport_runtime_object_sprite_blit(
                  &object_place, &object_sprite_blit), 1);
    check_int("csb.runtime_object_overlay.d3l2.cell3.blit_zone",
              object_sprite_blit.source_zone, 35283);
    check_int("csb.runtime_object_overlay.d3l2.cell3.blit_row",
              object_sprite_blit.source_zone_row, 3);
    check_int("csb.runtime_object_overlay.d3l2.cell3.material_row",
              csb_v1_viewport_runtime_object_source_zone_row(
                  object_sprite_blit.source_zone,
                  object_sprite_blit.source_zone_row), 3);
    check_int("csb.runtime_object_overlay.c2500.material_row",
              csb_v1_viewport_runtime_object_source_zone_row(
                  0x8000 | 2532, -1), 8);
    check_int("csb.runtime_object_overlay.material_row_fallback",
              csb_v1_viewport_runtime_object_source_zone_row(-1, 6), 6);
    check_int("csb.runtime_object_overlay.material_row_non_c2500",
              csb_v1_viewport_runtime_object_source_zone_row(2914, 7), 7);
    for (int cell = 0; cell < 4; ++cell) {
        check_int("csb.f31.object_scale.d0", csb_v1_fmtowns_f0115_object_scale_index(0, cell), -1);
        check_int("csb.f31.object_scale.d1", csb_v1_fmtowns_f0115_object_scale_index(1, cell), cell < 2 ? 1 : -1);
        check_int("csb.f31.object_scale.d2", csb_v1_fmtowns_f0115_object_scale_index(2, cell), cell < 2 ? 3 : 1);
        check_int("csb.f31.object_scale.d3", csb_v1_fmtowns_f0115_object_scale_index(3, cell), 3);
    }
    /* F31 F0115:5018-5035 uses the native bitmap and shift
     * set zero for D1 back cells. */
    for (int cell = 2; cell <= 3; ++cell) {
        memset(&object_place, 0, sizeof(object_place));
        check_true("csb.f31.d1c.back.visible",
                   csb_v1_viewport_runtime_object_overlay_pile_placement(
                       1, 0, cell, 1, &object_place) == 1);
        check_int("csb.f31.d1c.back.scale", object_place.object_scale_index, 0);
        check_int("csb.f31.d1c.back.shift_set", object_place.shift_set, 0);
        check_int("csb.f31.d1c.back.shift_y", object_place.pile_shift_y, -2);
    }
    memset(&object_place, 0, sizeof(object_place));
    check_true("csb.runtime_object_overlay.d2c.pile1.visible",
               csb_v1_viewport_runtime_object_overlay_pile_placement(
                   2, 0, 0, 1, &object_place) == 1);
    check_int("csb.runtime_object_overlay.d2c.pile1.scale",
              object_place.object_scale_index, 3);
    check_int("csb.runtime_object_overlay.d2c.pile1.sprite_depth",
              object_place.sprite_depth_index, 2);
    check_int("csb.runtime_object_overlay.d2c.pile1.shift_set",
              object_place.shift_set, 2);
    check_int("csb.runtime_object_overlay.d2c.pile1.shift_x_index",
              object_place.shift_x_index, 0);
    check_int("csb.runtime_object_overlay.d2c.pile1.shift_y_index",
              object_place.shift_y_index, 6);
    check_int("csb.runtime_object_overlay.d2c.pile1.shift_x",
              object_place.pile_shift_x, 0);
    check_int("csb.runtime_object_overlay.d2c.pile1.shift_y",
              object_place.pile_shift_y, -1);
    check_int("csb.runtime_object_overlay.d2c.pile1.marker_x",
              object_place.marker_screen_x,
              object_place.screen_x + object_place.pile_shift_x);
    check_int("csb.runtime_object_overlay.d2c.pile1.marker_y",
              object_place.marker_screen_y,
              object_place.screen_y + object_place.pile_shift_y);
    check_int("csb.runtime_object_overlay.d2c.pile1.icon_x",
              object_place.icon_screen_x,
              object_place.marker_screen_x - 5);
    check_int("csb.runtime_object_overlay.d2c.pile1.icon_y",
              object_place.icon_screen_y,
              object_place.marker_screen_y);
    check_int("csb.runtime_object_overlay.d2c.pile1.icon_draw_x",
              object_place.icon_draw_x,
              object_place.icon_screen_x - 8);
    check_int("csb.runtime_object_overlay.d2c.pile1.icon_draw_y",
              object_place.icon_draw_y,
              object_place.icon_screen_y - 8);
    memset(&object_place, 0, sizeof(object_place));
    check_true("csb.runtime_object_overlay.d2c.front_cell.visible",
               csb_v1_viewport_runtime_object_overlay_placement(
                   2, 0, 2, &object_place) == 1);
    check_int("csb.runtime_object_overlay.d2c.front_cell.scale",
              object_place.object_scale_index, 1);
    check_int("csb.runtime_object_overlay.d2c.front_cell.depth",
              object_place.sprite_depth_index, 2);
    check_int("csb.runtime_object_overlay.d2c.front_cell.shift_set",
              object_place.shift_set, 1);

    memset(&object_place, 0, sizeof(object_place));
    check_int("csb.runtime_object_overlay.bad_cell.hidden",
              csb_v1_viewport_runtime_object_overlay_placement(
                  1, 0, 4, &object_place), 0);
    check_int("csb.runtime_object_overlay.bad_cell.zone",
              object_place.source_zone, -1);

    memset(&object_place, 0, sizeof(object_place));
    check_int("csb.runtime_object_overlay.bad_square.hidden",
              csb_v1_viewport_runtime_object_overlay_placement(
                  4, 0, 0, &object_place), 0);
    check_int("csb.runtime_object_overlay.bad_square.view_square",
              object_place.view_square, -1);

    memset(&group_place, 0, sizeof(group_place));
    check_true("csb.runtime_group_overlay.d1c.visible",
               csb_v1_viewport_runtime_group_overlay_placement(
                   1, 0, 0, &group_place) == 1);
    check_int("csb.runtime_group_overlay.d1c.view_square",
              group_place.view_square, 3);
    check_int("csb.runtime_group_overlay.d1c.screen_x",
              group_place.screen_x, 112);
    check_int("csb.runtime_group_overlay.d1c.screen_y",
              group_place.screen_y, 144);
    check_int("csb.runtime_group_overlay.d1c.source_zone",
              group_place.used_source_zone, 1);
    check_int("csb.runtime_group_overlay.d1c.depth",
              group_place.depth_index, 0);
    check_int("csb.runtime_group_overlay.d1c.sprite_type_default",
              group_place.sprite_creature_type, -1);
    check_int("csb.runtime_group_overlay.d1c.sprite_direction_default",
              group_place.sprite_direction, 0);
    check_int("csb.runtime_group_overlay.d1c.sprite_side",
              group_place.sprite_relative_side, 0);
    check_int("csb.runtime_group_overlay.d1c.sprite_w",
              group_place.sprite_w, 54);
    check_int("csb.runtime_group_overlay.d1c.sprite_h",
              group_place.sprite_h, 70);
    check_int("csb.runtime_group_overlay.d1c.sprite_x",
              group_place.sprite_x, 85);
    check_int("csb.runtime_group_overlay.d1c.sprite_y",
              group_place.sprite_y, 74);
    check_int("csb.runtime_group_overlay.d1c.marker_x",
              group_place.marker_screen_x, 112);
    check_int("csb.runtime_group_overlay.d1c.marker_y",
              group_place.marker_screen_y, 144);
    check_int("csb.runtime_group_overlay.d1c.material_coord",
              group_place.sprite_coordinate_set, 0);
    check_int("csb.runtime_group_overlay.d1c.material_zone",
              group_place.sprite_source_zone, -1);
    check_int("csb.runtime_group_overlay.d1c.material_shift",
              group_place.sprite_shift_mask, 0x8000);
    check_int("csb.runtime_group_overlay.d1c.material_transparent",
              group_place.sprite_transparent_color, 10);
    check_int("csb.runtime_group_overlay.d1c.material_f0791",
              group_place.sprite_uses_f0791_blit, 1);
    group_place.sprite_creature_type = 6;
    group_place.sprite_direction = 2;
    check_int("csb.runtime_group_overlay.d1c.sprite_blit",
              csb_v1_viewport_runtime_group_sprite_blit(
                  &group_place, &group_sprite_blit), 1);
    check_int("csb.runtime_group_overlay.d1c.sprite_blit.type",
              group_sprite_blit.creature_type, 6);
    check_int("csb.runtime_group_overlay.d1c.sprite_blit.direction",
              group_sprite_blit.direction, 2);
    check_int("csb.runtime_group_overlay.d1c.sprite_blit.side",
              group_sprite_blit.relative_side, 0);
    check_int("csb.runtime_group_overlay.d1c.sprite_blit.x",
              group_sprite_blit.x, 85);
    check_int("csb.runtime_group_overlay.d1c.sprite_blit.y",
              group_sprite_blit.y, 41);
    check_int("csb.runtime_group_overlay.d1c.sprite_blit.depth",
              group_sprite_blit.depth_index, 0);
    check_int("csb.runtime_group_overlay.d1c.sprite_blit.coord",
              group_sprite_blit.coordinate_set, 0);
    check_int("csb.runtime_group_overlay.d1c.sprite_blit.zone",
              group_sprite_blit.source_zone, -1);
    check_int("csb.runtime_group_overlay.d1c.sprite_blit.shift",
              group_sprite_blit.shift_mask, 0x8000);
    check_int("csb.runtime_group_overlay.d1c.sprite_blit.transparent",
              group_sprite_blit.transparent_color, 10);
    check_int("csb.runtime_group_overlay.d1c.sprite_blit.f0791",
              group_sprite_blit.uses_f0791_blit, 1);
    memset(&group_place, 0, sizeof(group_place));
    check_true("csb.runtime_group_overlay.d3l2.material_visible",
               csb_v1_viewport_runtime_group_overlay_placement(
                   3, -2, 0, &group_place) == 1);
    check_int("csb.runtime_group_overlay.d3l2.material_square",
              group_place.view_square, 14);
    check_int("csb.runtime_group_overlay.d3l2.material_zone",
              group_place.sprite_source_zone, 3215);
    check_int("csb.runtime_group_overlay.d3l2.material_shift",
              group_place.sprite_shift_mask, 0x8000);
    group_place.sprite_creature_type = 6;
    check_int("csb.runtime_group_overlay.d3l2.sprite_blit",
              csb_v1_viewport_runtime_group_sprite_blit(
                  &group_place, &group_sprite_blit), 1);
    check_int("csb.runtime_group_overlay.d3l2.sprite_blit.local_y",
              group_sprite_blit.y,
              group_place.sprite_y - DM1_VIEWPORT_SCREEN_Y);
    check_int("csb.runtime_group_overlay.d3l2.sprite_blit.zone",
              group_sprite_blit.source_zone, 3215);
    check_int("csb.runtime_group_overlay.d3l2.sprite_blit.coord",
              group_sprite_blit.coordinate_set, 0);
    check_int("csb.runtime_group_overlay.d3l2.sprite_blit.transparent",
              group_sprite_blit.transparent_color, 10);
    check_int("csb.runtime_group_overlay.d3l2.sprite_blit.f0791",
              group_sprite_blit.uses_f0791_blit, 1);
    check_int("csb.runtime_group_overlay.coord.giant_scorpion",
              csb_v1_viewport_runtime_creature_coordinate_set(0), 1);
    check_int("csb.runtime_group_overlay.coord.swamp_slime",
              csb_v1_viewport_runtime_creature_coordinate_set(1), 0);
    check_int("csb.runtime_group_overlay.coord.pain_rat",
              csb_v1_viewport_runtime_creature_coordinate_set(3), 2);
    check_int("csb.runtime_group_overlay.coord.invalid",
              csb_v1_viewport_runtime_creature_coordinate_set(99), 0);
    check_int("csb.runtime_group_overlay.transparent.giant_scorpion",
              csb_v1_viewport_runtime_creature_transparent_color(0), 13);
    check_int("csb.runtime_group_overlay.transparent.swamp_slime",
              csb_v1_viewport_runtime_creature_transparent_color(1), 11);
    check_int("csb.runtime_group_overlay.transparent.wizard_eye",
              csb_v1_viewport_runtime_creature_transparent_color(3), 4);
    check_int("csb.runtime_group_overlay.transparent.ruster",
              csb_v1_viewport_runtime_creature_transparent_color(5), 8);
    check_int("csb.runtime_group_overlay.transparent.invalid_fails_closed",
              csb_v1_viewport_runtime_creature_transparent_color(99), 10);
    memset(&group_place, 0, sizeof(group_place));
    check_true("csb.runtime_group_overlay.creature_wrapper.type0",
               csb_v1_viewport_runtime_group_overlay_creature_placement(
                   1, 0, 0, 1, 0, &group_place) == 1);
    check_int("csb.runtime_group_overlay.creature_wrapper.type0.coord",
              group_place.coordinate_set, 1);
    check_int("csb.runtime_group_overlay.creature_wrapper.type0.sprite_type",
              group_place.sprite_creature_type, 0);
    check_int("csb.runtime_group_overlay.creature_wrapper.type0.sprite_side",
              group_place.sprite_relative_side, 0);
    check_int("csb.runtime_group_overlay.creature_wrapper.type0.transparent",
              group_place.sprite_transparent_color, 13);
    check_int("csb.runtime_group_overlay.creature_wrapper.type0.sprite_x",
              group_place.sprite_x, 85);
    check_int("csb.runtime_group_overlay.creature_wrapper.type0.sprite_y",
              group_place.sprite_y, 82);

    memset(&group_place, 0, sizeof(group_place));
    check_true("csb.runtime_group_overlay.d1c.cell2.visible",
               csb_v1_viewport_runtime_group_overlay_slot_placement(
                   1, 0, 0, 2, 2, &group_place) == 1);
    check_int("csb.runtime_group_overlay.d1c.cell2.view_cell",
              group_place.view_cell, 2);
    check_int("csb.runtime_group_overlay.d1c.cell2.screen_x",
              group_place.screen_x, 148);
    check_int("csb.runtime_group_overlay.d1c.cell2.screen_y",
              group_place.screen_y, 152);
    check_int("csb.runtime_group_overlay.d1c.cell2.sprite_x",
              group_place.sprite_x, 121);
    check_int("csb.runtime_group_overlay.d1c.cell2.sprite_y",
              group_place.sprite_y, 82);
    check_int("csb.runtime_group_overlay.d1c.cell2.marker_x",
              group_place.marker_screen_x, 148);
    check_int("csb.runtime_group_overlay.d1c.cell2.marker_y",
              group_place.marker_screen_y, 152);

    memset(&group_place, 0, sizeof(group_place));
    check_int("csb.runtime_group_overlay.bad_coord.hidden",
              csb_v1_viewport_runtime_group_overlay_placement(
                  1, 0, 3, &group_place), 0);
    check_int("csb.runtime_group_overlay.bad_coord.zone",
              group_place.source_zone, -1);

    memset(&group_place, 0, sizeof(group_place));
    check_int("csb.runtime_group_overlay.bad_square.hidden",
              csb_v1_viewport_runtime_group_overlay_placement(
                  4, 0, 0, &group_place), 0);
    check_int("csb.runtime_group_overlay.bad_square.view_square",
              group_place.view_square, -1);

    memset(&explosion_place, 0, sizeof(explosion_place));
    check_true("csb.runtime_explosion_overlay.d3l2.center.visible",
               csb_v1_viewport_runtime_explosion_overlay_placement(
                   0, 10, 10, 8, 7, EXPLOSION_CELL_CENTERED,
                   &explosion_place) == 1);
    check_int("csb.runtime_explosion_overlay.d3l2.center.square",
              explosion_place.view_square, (int)DM1_VIEW_SQUARE_D3L2);
    check_int("csb.runtime_explosion_overlay.d3l2.center.zone",
              explosion_place.source_zone, 3020);
    check_int("csb.runtime_explosion_overlay.d3l2.center.source",
              explosion_place.used_source_zone, 1);
    check_int("csb.runtime_explosion_overlay.d3l2.center.x",
              explosion_place.viewport_x, 28);
    check_int("csb.runtime_explosion_overlay.d3l2.center.y",
              explosion_place.viewport_y, 52);
    check_int("csb.runtime_explosion_overlay.d3l2.center.depth",
              explosion_place.depth_index, 2);
    check_int("csb.runtime_explosion_overlay.d3l2.center.sprite_x",
              explosion_place.sprite_x, 0);
    check_int("csb.runtime_explosion_overlay.d3l2.center.sprite_y",
              explosion_place.sprite_y, 33);
    check_int("csb.runtime_explosion_overlay.d3l2.center.sprite_w",
              explosion_place.sprite_w, 224);
    check_int("csb.runtime_explosion_overlay.d3l2.center.sprite_h",
              explosion_place.sprite_h, 136);
    check_int("csb.runtime_explosion_overlay.d3l2.center.aspect_default",
              explosion_place.sprite_aspect_index, -1);
    check_int("csb.runtime_explosion_overlay.d3l2.center.gfx_default",
              explosion_place.sprite_graphic_index, -1);
    check_int("csb.runtime_explosion_overlay.d3l2.center.smoke_default",
              explosion_place.sprite_is_smoke, 0);
    check_int("csb.runtime_explosion_overlay.d3l2.center.transparent",
              explosion_place.sprite_transparent_color, 10);
    check_int("csb.runtime_explosion_overlay.d3l2.center.uses_f0791",
              explosion_place.sprite_uses_f0791_blit, 1);
    {
        struct ExplosionInstance_Compat explosion;
        CSB_V1_ViewportRuntimeExplosionSpriteBlit blit;
        memset(&explosion, 0, sizeof(explosion));
        explosion.explosionType = C007_EXPLOSION_POISON_CLOUD;
        explosion.currentFrame = 3;
        explosion.maxFrames = 6;
        explosion.attack = 128;
        check_int("csb.runtime_explosion_overlay.d3l2.center.bind_sprite",
                  csb_v1_viewport_runtime_bind_explosion_sprite(
                      &explosion, &explosion_place), 1);
        check_int("csb.runtime_explosion_overlay.d3l2.center.bind_aspect",
                  explosion_place.sprite_aspect_index,
                  DM1_EXPLOSION_ASPECT_POISON);
        check_int("csb.runtime_explosion_overlay.d3l2.center.bind_gfx",
                  explosion_place.sprite_graphic_index,
                  dm1_v1_explosion_aspect_to_graphic(
                      DM1_EXPLOSION_ASPECT_POISON));
        check_int("csb.runtime_explosion_overlay.d3l2.center.bind_smoke",
                  explosion_place.sprite_is_smoke, 0);
        check_int("csb.runtime_explosion_overlay.d3l2.center.bind_frame",
                  explosion_place.sprite_frame, 3);
        check_int("csb.runtime_explosion_overlay.d3l2.center.bind_max",
                  explosion_place.sprite_max_frames, 6);
        check_int("csb.runtime_explosion_overlay.d3l2.center.bind_attack",
                  explosion_place.sprite_attack, 128);
        check_int("csb.runtime_explosion_overlay.d3l2.center.sprite_blit",
                  csb_v1_viewport_runtime_explosion_sprite_blit(
                      &explosion_place, &blit), 1);
        check_int("csb.runtime_explosion_overlay.d3l2.center.blit_x",
                  blit.x, 0);
        check_int("csb.runtime_explosion_overlay.d3l2.center.blit_y",
                  blit.y, 0);
        check_int("csb.runtime_explosion_overlay.d3l2.center.blit_w",
                  blit.w, 224);
        check_int("csb.runtime_explosion_overlay.d3l2.center.blit_h",
                  blit.h, 136);
        check_int("csb.runtime_explosion_overlay.d3l2.center.blit_aspect",
                  blit.aspect_index, DM1_EXPLOSION_ASPECT_POISON);
        check_int("csb.runtime_explosion_overlay.d3l2.center.blit_gfx",
                  blit.graphic_index, explosion_place.sprite_graphic_index);
        check_int("csb.runtime_explosion_overlay.d3l2.center.blit_smoke",
                  blit.is_smoke, 0);
        check_int("csb.runtime_explosion_overlay.d3l2.center.blit_frame",
                  blit.frame, 3);
        check_int("csb.runtime_explosion_overlay.d3l2.center.blit_max",
                  blit.max_frames, 6);
        check_int("csb.runtime_explosion_overlay.d3l2.center.blit_attack",
                  blit.attack, 128);
        check_int("csb.runtime_explosion_overlay.d3l2.center.blit_depth",
                  blit.depth_index, 2);
        check_int("csb.runtime_explosion_overlay.d3l2.center.blit_transparent",
                  blit.transparent_color, 10);
        check_int("csb.runtime_explosion_overlay.d3l2.center.blit_uses_f0791",
                  blit.uses_f0791_blit, 1);
    }

    memset(&explosion_place, 0, sizeof(explosion_place));
    check_true("csb.runtime_explosion_overlay.d3r2.side1.visible",
               csb_v1_viewport_runtime_explosion_overlay_placement(
                   0, 10, 10, 12, 7, 1, &explosion_place) == 1);
    check_int("csb.runtime_explosion_overlay.d3r2.side1.square",
              explosion_place.view_square, (int)DM1_VIEW_SQUARE_D3R2);
    check_int("csb.runtime_explosion_overlay.d3r2.side1.zone",
              explosion_place.source_zone, 3046);
    check_int("csb.runtime_explosion_overlay.d3r2.side1.source",
              explosion_place.used_source_zone, 1);

    memset(&explosion_place, 0, sizeof(explosion_place));
    check_int("csb.runtime_explosion_overlay.d3l2.bad_cell.hidden",
              csb_v1_viewport_runtime_explosion_overlay_placement(
                  0, 10, 10, 8, 7, 3, &explosion_place), 0);
    check_int("csb.runtime_explosion_overlay.d3l2.bad_cell.zone",
              explosion_place.source_zone, -1);

    memset(&explosion_place, 0, sizeof(explosion_place));
    check_true("csb.runtime_explosion_overlay.d2c.generic.visible",
               csb_v1_viewport_runtime_explosion_overlay_placement(
                   0, 10, 10, 10, 8, EXPLOSION_CELL_CENTERED,
                   &explosion_place) == 1);
    check_int("csb.runtime_explosion_overlay.d2c.generic.square",
              explosion_place.view_square, -1);
    check_int("csb.runtime_explosion_overlay.d2c.generic.source",
              explosion_place.used_source_zone, 0);
    check_int("csb.runtime_explosion_overlay.d2c.generic.depth",
              explosion_place.depth_index, 2);
    check_int("csb.runtime_explosion_overlay.d2c.generic.sprite_x",
              explosion_place.sprite_x, 96);
    check_int("csb.runtime_explosion_overlay.d2c.generic.sprite_y",
              explosion_place.sprite_y, 87);
    check_int("csb.runtime_explosion_overlay.d2c.generic.sprite_w",
              explosion_place.sprite_w, 32);
    check_int("csb.runtime_explosion_overlay.d2c.generic.sprite_h",
              explosion_place.sprite_h, 32);
    {
        struct ExplosionInstance_Compat explosion;
        CSB_V1_ViewportRuntimeExplosionSpriteBlit blit;
        memset(&explosion, 0, sizeof(explosion));
        explosion.explosionType = C007_EXPLOSION_POISON_CLOUD;
        check_int("csb.explosion.local_generic.bind",
                  csb_v1_viewport_runtime_bind_explosion_sprite(
                      &explosion, &explosion_place), 1);
        check_int("csb.explosion.local_generic.blit",
                  csb_v1_viewport_runtime_explosion_sprite_blit(
                      &explosion_place, &blit), 1);
        check_int("csb.explosion.local_generic.x", blit.x, 96);
        check_int("csb.explosion.local_generic.y", blit.y, 54);
    }
    {
        int depth = 99;
        int x = 0;
        int y = 0;
        int w = 0;
        int h = 0;
        check_int("csb.runtime_explosion_overlay.rect.helper",
                  csb_v1_viewport_runtime_explosion_sprite_rect(
                      3, 3020, 28, 52, &depth, &x, &y, &w, &h), 1);
        check_int("csb.runtime_explosion_overlay.rect.helper.depth", depth, 2);
        check_int("csb.runtime_explosion_overlay.rect.helper.x", x, 0);
        check_int("csb.runtime_explosion_overlay.rect.helper.y", y, 33);
        check_int("csb.runtime_explosion_overlay.rect.helper.w", w, 224);
        check_int("csb.runtime_explosion_overlay.rect.helper.h", h, 136);
    }
}

static void test_csb_runtime_thing_pass_render_config(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128];
    uint8_t framebuffer[320 * 200];
    uint8_t dungeon_grid[32 * 32];
    TestRuntimeThingDrawCapture capture;
    uint16_t group = (uint16_t)((THING_TYPE_GROUP << 10) | 0);
    uint16_t dagger = (uint16_t)((THING_TYPE_WEAPON << 10) | 0);
    uint16_t bow = (uint16_t)((THING_TYPE_WEAPON << 10) | 1);

    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    memset(framebuffer, 0, sizeof(framebuffer));
    memset(dungeon_grid, 0, sizeof(dungeon_grid));
    memset(&capture, 0, sizeof(capture));

    dungeon.level_count = 1;
    dungeon.level_widths[0] = 4;
    dungeon.level_heights[0] = 3;
    dungeon.level_offsets[0] = 66;
    dungeon.square_bytes = 1;
    dungeon.raw_map_data_base = 66;
    dungeon.square_first_thing_base = 80;
    dungeon.square_first_thing_count = 2;
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);
    dungeon.thing_type_counts[THING_TYPE_GROUP] = 1;
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 2;
    dungeon.thing_data_bases[THING_TYPE_GROUP] = 96;
    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;

    raw[69] = (uint8_t)((1u << 5) | 0x10u);
    write_fixture_u16(raw, 80, group);
    write_fixture_u16(raw, 82, THING_ENDOFLIST);
    write_fixture_u16(raw, 96, dagger);
    write_fixture_u16(raw, 98, THING_ENDOFLIST);
    raw[100] = 6u;
    raw[101] = 0x08u;
    write_fixture_u16(raw, 102, 80u);
    write_fixture_u16(raw, 104, 70u);
    write_fixture_u16(raw, 110, (uint16_t)(1u << 5));
    write_fixture_u16(raw, 0, bow);
    write_fixture_u16(raw, 2, 8u);
    write_fixture_u16(raw, 4, THING_ENDOFLIST);
    write_fixture_u16(raw, 6, 25u);

    runtime.dungeon_handle = &dungeon;
    runtime.current_level = 0;
    runtime.party_x = 0;
    runtime.party_y = 0;
    runtime.party_dir = 1;

    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = framebuffer;
    cfg.viewport_stride = 320;
    cfg.dungeon_grid = dungeon_grid;
    cfg.dungeon_width = 32;
    cfg.dungeon_height = 32;
    cfg.runtime_profile = &runtime;
    cfg.object_sprite_drawer = test_object_sprite_drawer;
    cfg.object_sprite_user = &capture;
    cfg.object_icon_drawer = test_object_icon_drawer;
    cfg.object_icon_user = &capture;
    cfg.group_sprite_drawer = test_group_sprite_drawer;
    cfg.group_sprite_user = &capture;

    csb_v1_viewport_render_frame(&cfg, 1, 0, 0);
    check_int("csb.runtime_thing_pass.render.object_sprite_count",
              cfg.runtime_object_sprite_drawn_count, 2);
    check_int("csb.runtime_thing_pass.render.object_icon_count",
              cfg.runtime_object_icon_drawn_count, 0);
    check_int("csb.runtime_thing_pass.render.object_marker_count",
              cfg.runtime_object_marker_drawn_count, 0);
    check_int("csb.runtime_thing_pass.render.group_sprite_count",
              cfg.runtime_group_sprite_drawn_count, 2);
    check_int("csb.runtime_thing_pass.render.group_marker_count",
              cfg.runtime_group_marker_drawn_count, 0);
    check_int("csb.runtime_thing_pass.render.object_callback_calls",
              capture.object_sprite_calls, 2);
    check_int("csb.runtime_thing_pass.render.group_callback_calls",
              capture.group_sprite_calls, 2);
    check_int("csb.runtime_thing_pass.render.last_object_type",
              capture.last_object_type, THING_TYPE_WEAPON);
    check_int("csb.runtime_thing_pass.render.last_object_subtype",
              capture.last_object_subtype, 25);
    check_int("csb.runtime_thing_pass.render.last_object_pile",
              capture.last_object_pile, 1);
    check_int("csb.runtime_thing_pass.render.last_object_source_zone",
              capture.last_object_source_zone, -1);
    check_int("csb.runtime_thing_pass.render.last_object_source_row",
              capture.last_object_source_zone_row, 8);
    check_int("csb.runtime_thing_pass.render.last_object_transparent",
              capture.last_object_transparent_color, 10);
    check_int("csb.runtime_thing_pass.render.last_object_uses_f0791",
              capture.last_object_uses_f0791_blit, 1);
    check_int("csb.runtime_thing_pass.render.last_group_type",
              capture.last_group_type, 6);
    check_int("csb.runtime_thing_pass.render.last_group_direction",
              capture.last_group_direction, 0);

    memset(framebuffer, 0, sizeof(framebuffer));
    memset(&capture, 0, sizeof(capture));
    cfg.object_sprite_drawer = NULL;
    cfg.object_icon_drawer = NULL;
    cfg.group_sprite_drawer = NULL;
    csb_v1_viewport_render_frame(&cfg, 1, 0, 0);
    check_int("csb.runtime_thing_pass.render.fallback_object_sprites",
              cfg.runtime_object_sprite_drawn_count, 0);
    check_int("csb.runtime_thing_pass.render.unbound_object_no_draw",
              cfg.runtime_object_marker_drawn_count, 0);
    check_int("csb.runtime_thing_pass.render.fallback_group_sprites",
              cfg.runtime_group_sprite_drawn_count, 0);
    check_int("csb.runtime_thing_pass.render.unbound_group_no_draw",
              cfg.runtime_group_marker_drawn_count, 0);

    memset(framebuffer, 0, sizeof(framebuffer));
    cfg.group_sprite_drawer = test_group_sprite_reject_drawer;
    cfg.group_sprite_drawer_source_bound = 1;
    csb_v1_viewport_render_frame(&cfg, 1, 0, 0);
    check_int("csb.runtime_thing_pass.render.source_group_sprites_fail_closed",
              cfg.runtime_group_sprite_drawn_count, 0);
    check_int("csb.runtime_thing_pass.render.source_group_markers_suppressed",
              cfg.runtime_group_marker_drawn_count, 0);

    memset(framebuffer, 0, sizeof(framebuffer));
    cfg.object_sprite_drawer = test_object_sprite_reject_drawer;
    cfg.object_sprite_drawer_source_bound = 1;
    cfg.object_icon_drawer = test_object_icon_drawer;
    csb_v1_viewport_render_frame(&cfg, 1, 0, 0);
    check_int("csb.runtime_thing_pass.render.source_object_sprites_fail_closed",
              cfg.runtime_object_sprite_drawn_count, 0);
    check_int("csb.runtime_thing_pass.render.source_object_icons_suppressed",
              cfg.runtime_object_icon_drawn_count, 0);
    check_int("csb.runtime_thing_pass.render.source_object_markers_suppressed",
              cfg.runtime_object_marker_drawn_count, 0);
}

static void test_csb_d3l2_d3r2_thing_pass_route_binding_contracts(void)
{
    static const struct {
        DM1_ViewSquareIndex square;
        int redmcsb_index;
    } expected[] = {
        { DM1_VIEW_SQUARE_D3L2, 14 },
        { DM1_VIEW_SQUARE_D3R2, 15 },
    };

    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        char id[128];
        const CSB_V1_D3L2D3R2F0115ThingPassSpecPc34 *item =
            csb_v1_viewport_d3l2_d3r2_f0115_thing_pass_for_route_pc34(
                expected[i].redmcsb_index,
                CSB_V1_D3L2_D3R2_F0115_ROUTE_ITEM_PC34);
        const CSB_V1_D3L2D3R2F0115ThingPassSpecPc34 *projectile =
            csb_v1_viewport_d3l2_d3r2_f0115_thing_pass_for_route_pc34(
                expected[i].redmcsb_index,
                CSB_V1_D3L2_D3R2_F0115_ROUTE_PROJECTILE_PC34);
        const CSB_V1_D3L2D3R2F0115ThingPassSpecPc34 *creature =
            csb_v1_viewport_d3l2_d3r2_f0115_thing_pass_for_route_pc34(
                expected[i].redmcsb_index,
                CSB_V1_D3L2_D3R2_F0115_ROUTE_CREATURE_PC34);
        const CSB_V1_D3L2D3R2F0115ThingPassSpecPc34 *explosion =
            csb_v1_viewport_d3l2_d3r2_f0115_thing_pass_for_route_pc34(
                expected[i].redmcsb_index,
                CSB_V1_D3L2_D3R2_F0115_ROUTE_EXPLOSION_PC34);
        const CSB_V1_ViewportObjectBlitSpec *object_blit =
            csb_v1_viewport_get_object_blit_spec_for_square((int)expected[i].square);
        const CSB_V1_ViewportProjectileBlitSpec *projectile_blit =
            csb_v1_viewport_get_projectile_blit_spec_for_square((int)expected[i].square);
        const CSB_V1_ViewportCreatureVisibilitySpec *creature_visibility =
            csb_v1_viewport_get_creature_visibility_spec_for_square((int)expected[i].square);
        const CSB_V1_ViewportExplosionBlitSpec *explosion_blit =
            csb_v1_viewport_get_explosion_blit_spec_for_square((int)expected[i].square);

        snprintf(id, sizeof(id), "csb.d3_f0115_binding.%zu.item_present", i);
        check_true(id, item != NULL);
        snprintf(id, sizeof(id), "csb.d3_f0115_binding.%zu.projectile_present", i);
        check_true(id, projectile != NULL);
        snprintf(id, sizeof(id), "csb.d3_f0115_binding.%zu.creature_present", i);
        check_true(id, creature != NULL);
        snprintf(id, sizeof(id), "csb.d3_f0115_binding.%zu.explosion_present", i);
        check_true(id, explosion != NULL);
        if (!item || !projectile || !creature || !explosion ||
            !object_blit || !projectile_blit ||
            !creature_visibility || !explosion_blit) {
            continue;
        }

        snprintf(id, sizeof(id), "csb.d3_f0115_binding.%zu.item_layout_cell3", i);
        check_int(id,
                  csb_v1_viewport_object_blit_layout_zone(object_blit, 3),
                  csb_v1_viewport_d3l2_d3r2_f0115_item_layout_zone_pc34(item, 3));
        snprintf(id, sizeof(id), "csb.d3_f0115_binding.%zu.item_zone_cell4", i);
        check_int(id,
                  csb_v1_viewport_object_blit_zone(object_blit, 4),
                  csb_v1_viewport_d3l2_d3r2_f0115_item_zone_pc34(item, 4));
        snprintf(id, sizeof(id), "csb.d3_f0115_binding.%zu.projectile_cell2", i);
        check_int(id,
                  csb_v1_viewport_projectile_blit_zone(projectile_blit, 2),
                  csb_v1_viewport_d3l2_d3r2_f0115_projectile_zone_pc34(projectile, 2));
        snprintf(id, sizeof(id), "csb.d3_f0115_binding.%zu.projectile_front_hidden", i);
        check_int(id,
                  csb_v1_viewport_projectile_blit_zone(projectile_blit, 1),
                  csb_v1_viewport_d3l2_d3r2_f0115_projectile_zone_pc34(projectile, 1));
        snprintf(id, sizeof(id), "csb.d3_f0115_binding.%zu.creature_coord1_cell3", i);
        check_int(id,
                  csb_v1_viewport_creature_visibility_zone(creature_visibility, 1, 3),
                  csb_v1_viewport_d3l2_d3r2_f0115_creature_zone_pc34(creature, 1, 3));
        snprintf(id, sizeof(id), "csb.d3_f0115_binding.%zu.explosion_centered", i);
        check_int(id,
                  csb_v1_viewport_explosion_centered_zone(explosion_blit),
                  csb_v1_viewport_d3l2_d3r2_f0115_explosion_centered_zone_pc34(explosion));
        snprintf(id, sizeof(id), "csb.d3_f0115_binding.%zu.explosion_side1", i);
        check_int(id,
                  csb_v1_viewport_explosion_side_zone(explosion_blit, 1),
                  csb_v1_viewport_d3l2_d3r2_f0115_explosion_side_zone_pc34(explosion, 1));
    }
}

static void test_live_f0172_aspect_materialization(void)
{
    CSB_V1_DungeonData dungeon;
    uint8_t raw[4 * 3];
    uint8_t aspects[CSB_V1_MAX_SQUARE_SIZE * CSB_V1_MAX_SQUARE_SIZE];
    uint8_t stairs_up[CSB_V1_MAX_SQUARE_SIZE * CSB_V1_MAX_SQUARE_SIZE];
    uint8_t pit_invisible[CSB_V1_MAX_SQUARE_SIZE * CSB_V1_MAX_SQUARE_SIZE];

    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 4;
    dungeon.level_heights[0] = 3;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);

    /* PC 3.4 byte-map cells, stored column-major by F0151. */
    raw[1 * 3 + 1] = (uint8_t)((4u << 5) | 0x08u); /* north/south door */
    raw[2 * 3 + 1] = (uint8_t)((3u << 5) | 0x0cu); /* north/south stairs up */
    raw[3 * 3 + 1] = (uint8_t)((2u << 5) | 0x0cu); /* open, invisible pit */
    raw[0 * 3 + 2] = (uint8_t)(2u << 5);            /* closed pit */
    raw[0 * 3 + 0] = (uint8_t)((5u << 5) | 0x00u); /* closed, invisible */
    raw[1 * 3 + 0] = (uint8_t)((5u << 5) | 0x04u); /* closed, visible */
    raw[2 * 3 + 0] = (uint8_t)((5u << 5) | 0x08u); /* open, invisible */
    raw[3 * 3 + 0] = (uint8_t)((5u << 5) | 0x0cu); /* open, visible */
    raw[1 * 3 + 2] = (uint8_t)((6u << 5) | 0x08u); /* closed fake wall */
    raw[2 * 3 + 2] = (uint8_t)((6u << 5) | 0x0cu); /* open fake wall */

    check_int("csb.f0172.live_aspects.east",
              csb_v1_viewport_build_dungeon_aspect_grids_pc34(
                  &dungeon, 0, 1, aspects, stairs_up, pit_invisible), 1);
    check_int("csb.f0172.live_aspects.door_side",
              aspects[1 * 32 + 1], 16);
    check_int("csb.f0172.live_aspects.stairs_side",
              aspects[1 * 32 + 2], 18);
    check_int("csb.f0172.live_aspects.stairs_up",
              stairs_up[1 * 32 + 2], 1);
    check_int("csb.f0172.live_aspects.open_pit",
              aspects[1 * 32 + 3], 2);
    check_int("csb.f0172.live_aspects.invisible_pit",
              pit_invisible[1 * 32 + 3], 1);
    check_int("csb.f0172.live_aspects.closed_pit_corridor",
              aspects[2 * 32], 1);
    check_int("csb.f0172.teleporter.closed_hidden_corridor", aspects[0], 1);
    check_int("csb.f0172.teleporter.closed_visible_corridor", aspects[1], 1);
    check_int("csb.f0172.teleporter.open_hidden_corridor", aspects[2], 1);
    check_int("csb.f0172.teleporter.open_visible_field", aspects[3], 5);
    check_int("csb.f0172.fakewall.closed_wall", aspects[65], 0);
    check_int("csb.f0172.fakewall.open_corridor", aspects[66], 1);
    check_int("csb.f0172.live_aspects.north",
              csb_v1_viewport_build_dungeon_aspect_grids_pc34(
                  &dungeon, 0, 0, aspects, stairs_up, pit_invisible), 1);
    check_int("csb.f0172.live_aspects.door_front",
              aspects[1 * 32 + 1], 17);
    check_int("csb.f0172.live_aspects.stairs_front",
              aspects[1 * 32 + 2], 19);

    dungeon.square_bytes = 2;
    raw[0] = 6;
    raw[1] = 0;
    memset(aspects, 0x55, sizeof(aspects));
    check_int("csb.f0172.live_aspects.fixture_grid_compat",
              csb_v1_viewport_build_dungeon_aspect_grids_pc34(
                  &dungeon, 0, 0, aspects, stairs_up, pit_invisible), 1);
    check_int("csb.f0172.live_aspects.fixture_grid_unextended", aspects[0], 6);
}

static void test_live_closed_d3_door_resolution(void)
{
    CSB_V1_DungeonData dungeon;
    uint8_t raw[256];
    int graphic = 0;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 6;
    dungeon.level_heights[0] = 4;
    dungeon.level_offsets[0] = 100;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 72; /* 44-byte header + MAP.D + columns */
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[0] = 1;
    dungeon.thing_data_bases[0] = 180;
    dungeon.map_door_set0[0] = 1;
    dungeon.map_door_set1[0] = 3;
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);

    /* Facing east from (1,2), D3L2 is map (4,0).  C4 closed, bit 3 clear
     * means F0172 classifies it as a front door for eastward viewing. */
    raw[100 + 4 * 4] = (uint8_t)((4u << 5) | 0x10u | 4u);
    raw[72] = 0u;
    raw[73] = 0u;
    /* ReDMCSB DEFS.H DOOR.Type is DB0 bit 0: type 0 selects DoorSet0. */
    raw[182] = 0u;
    check_int("csb.live_d3_door.resolve.closed_type0",
              csb_v1_viewport_resolve_closed_d3_door_graphic_pc34(
                  &dungeon, 0, 1, 1, 2, -2, &graphic), 1);
    check_int("csb.live_d3_door.resolve.closed_type0_graphic", graphic, 249);

    /* DB0 bit 0 set selects MAP.D DoorSet1 = 3. */
    raw[182] = 1u;
    check_int("csb.live_d3_door.resolve.closed_type1",
              csb_v1_viewport_resolve_closed_d3_door_graphic_pc34(
                  &dungeon, 0, 1, 1, 2, -2, &graphic), 1);
    check_int("csb.live_d3_door.resolve.closed_type1_graphic", graphic, 255);
    raw[100 + 4 * 4] = (uint8_t)((4u << 5) | 0x10u | 3u);
    check_int("csb.live_d3_door.reject.partial",
              csb_v1_viewport_resolve_closed_d3_door_graphic_pc34(
                  &dungeon, 0, 1, 1, 2, -2, &graphic), 0);
    check_int("csb.live_d3_door.reject.partial_graphic", graphic, 0);
}

/* F0172 T0172029/T0172049 allows footprints on visible teleporters.
 * F0676/F0677 then call F0108 before F0113, even without an ornament. */
static int test_d3_teleporter_footprints(void *user, int forward, int side)
{
    (void)user;
    return forward == 3 && (side == -2 || side == 2) ? 0x8000 : 0;
}

static int test_d3_teleporter_graphic(void *user, int index,
                                      const uint8_t **pixels, int *width, int *height)
{
    static const uint8_t bitmap[2] = {7, 9};
    (void)user;
    if (index != 379) return 0;
    *pixels = bitmap;
    *width = 2;
    *height = 1;
    return 1;
}

static int test_d3_teleporter_geometry(void *user, int graphic, int zone,
                                       int width, int height, int *x, int *y)
{
    int *calls = user;
    if (graphic != 379 || (zone != 1500 && zone != 1501) ||
        width != 2 || height != 1) return 0;
    ++*calls;
    *x = zone == 1500 ? 42 : 52;
    *y = 120;
    return 1;
}

/* F0678/F0679 draw only the outer wall, without an F0107 pass. */
static int test_outer_wall_aspect(void *user, int x, int y, int view, int *lines)
{
    int *calls = user;
    (void)x; (void)y; (void)view;
    ++*calls;
    *lines = 0;
    return -1;
}

static int test_d3_parity_wall_graphic(void *user, int index,
                                       const uint8_t **pixels, int *width, int *height)
{
    static uint8_t left[64 * 51], right[64 * 51];
    (void)user;
    if (index != 105 && index != 106) return 0;
    memset(left, 9, sizeof(left));
    memset(right, 7, sizeof(right));
    *pixels = index == 106 ? left : right;
    *width = 64;
    *height = 51;
    return 1;
}

/* F0116/F0117 swap G2107[C12/C13] when G0076 is set. */
static int test_center_wall_opaque_graphic(void *user, int index,
                                           const uint8_t **pixels, int *width, int *height)
{
    static uint8_t bitmap[160 * 111];
    (void)user;
    if (index != 107 && index != 102 && index != 97) return 0;
    memset(bitmap, 10, sizeof(bitmap));
    *pixels = bitmap;
    *width = 160;
    *height = 111;
    return 1;
}

/* F0765 draws the center wall without transparency on F31. */
static void test_native_center_wall_opaque(void)
{
    CSB_V1_ViewportConfig cfg;
    uint8_t grid[49], aspects[49], screen[320 * 200];
    memset(grid, 0x20, sizeof(grid));
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.real_graphics_session = 1;
    cfg.graphic_provider_callback = test_center_wall_opaque_graphic;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    for (int depth = 1; depth <= 3; ++depth) {
        memset(aspects, 1, sizeof(aspects));
        memset(screen, 0x55, sizeof(screen));
        aspects[(3 - depth) * 7 + 3] = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        /* F0765 center frame starts at D1=(32,9), D2=(60,20),
         * D3=(74,25) in the shared viewport frame. */
        const int xs[3] = {32, 60, 74}, ys[3] = {9, 20, 25};
        check_int("csb.center.wall.opaque", screen[ys[depth-1]*320 + xs[depth-1]], 10);
    }
}

static int test_center_layout_graphic(void *user, int index,
    const uint8_t **pixels, int *width, int *height)
{
    static uint8_t bitmap[160 * 111];
    (void)user;
    if (index != 107 && index != 102 && index != 97) return 0;
    *width = index == 107 ? 70 : index == 102 ? 106 : 160;
    *height = index == 107 ? 49 : index == 102 ? 74 : 111;
    memset(bitmap, 7, sizeof(bitmap));
    bitmap[0] = 10;
    bitmap[1] = 8;
    *pixels = bitmap;
    return 1;
}

static int test_center_layout_geometry(void *user, int graphic, int zone,
    int width, int height, int *x, int *y)
{
    (void)user;
    (void)height;
    if (!((graphic == 107 && zone == 704) ||
          (graphic == 102 && zone == 709) ||
          (graphic == 97 && zone == 712))) return 0;
    *x = 112 - ((width + 1) >> 1);
    *y = zone == 704 ? 25 : zone == 709 ? 19 : 9;
    return 1;
}

static void test_native_center_wall_layout(void)
{
    CSB_V1_ViewportConfig cfg;
    uint8_t grid[49], aspects[49], screen[320 * 200];
    memset(grid, 0x20, sizeof(grid));
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.real_graphics_session = 1;
    cfg.graphic_provider_callback = test_center_layout_graphic;
    cfg.floor_pit_geometry_callback = test_center_layout_geometry;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    for (int party_y = 3; party_y <= 4; ++party_y) {
        for (int depth = 1; depth <= 3; ++depth) {
            int x = depth == 1 ? 32 : depth == 2 ? 59 : 77;
            int y = depth == 1 ? 9 : depth == 2 ? 19 : 25;
            memset(aspects, 1, sizeof(aspects));
            memset(screen, 0x55, sizeof(screen));
            aspects[(party_y - depth) * 7 + 3] = 0;
            csb_v1_viewport_render_frame(&cfg, 0, 3, party_y);
            check_int("csb.center.native_origin_opaque", screen[y * 320 + x], 10);
            check_int("csb.center.native_direction", screen[y * 320 + x + 1], 8);
        }
    }
}

/* MEDIA747 caches horizontally flipped center walls for odd party
 * parity. Exercise the real viewport with asymmetric native pixels. */
static void test_native_amiga_center_wall_parity(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    uint8_t grid[49], aspects[49], screen[320 * 200];
    memset(&runtime, 0, sizeof(runtime));
    memset(grid, 0x20, sizeof(grid));
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.real_graphics_session = 1;
    cfg.graphic_provider_callback = test_center_layout_graphic;
    cfg.floor_pit_geometry_callback = test_center_layout_geometry;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    for (int variant = 0; variant < 4; ++variant) {
        static const int variants[4] = {
            CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_AMIGA35_MULTI,
            CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA31_MULTI
        };
        runtime.variant_id = variants[variant];
        for (int parity = 0; parity < 2; ++parity) {
            for (int depth = 1; depth <= 3; ++depth) {
                int width = depth == 1 ? 160 : depth == 2 ? 106 : 70;
                int x = 112 - ((width + 1) >> 1);
                int y = depth == 1 ? 9 : depth == 2 ? 19 : 25;
                int party_y = 3 + parity;
                memset(aspects, 1, sizeof(aspects));
                memset(screen, 0x55, sizeof(screen));
                aspects[(party_y - depth) * 7 + 3] = 0;
                csb_v1_viewport_render_frame(&cfg, 0, 3, party_y);
                check_int("amiga.center.parity.left",
                    screen[y * 320 + x], parity ? 7 : 10);
                check_int("amiga.center.parity.right",
                    screen[y * 320 + x + width - 1], parity ? 10 : 7);
                check_int("amiga.center.parity.second",
                    screen[y * 320 + x + (parity ? width - 2 : 1)], 8);
            }
        }
    }
}

static int test_side_layout_graphic(void *user, int index,
    const uint8_t **pixels, int *width, int *height)
{
    static const uint8_t bitmap[8] = { 7, 10, 8, 9, 6, 5, 4, 3 };
    (void)user;
    if (index != 101 && index != 100 && index != 96 && index != 95) return 0;
    *pixels = bitmap;
    *width = 4;
    *height = 2;
    return 1;
}

static int test_side_layout_geometry(void *user, int graphic, int zone,
    int width, int height, int *x, int *y)
{
    (void)user;
    if (width != 4 || height != 2) return 0;
    if (!((graphic == 101 && zone == 710) ||
          (graphic == 100 && zone == 711) ||
          (graphic == 96 && zone == 713) ||
          (graphic == 95 && zone == 714))) return 0;
    *x = zone == 710 ? 30 : zone == 711 ? 160 : zone == 713 ? 45 : 165;
    *y = 75;
    return 1;
}

static void test_native_side_wall_layout(void)
{
    CSB_V1_ViewportConfig cfg;
    uint8_t grid[49], aspects[49], screen[320 * 200], background[320 * 200];
    memset(grid, 0x20, sizeof(grid));
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = background;
    cfg.viewport_stride = 320;
    cfg.real_graphics_session = 1;
    cfg.graphic_provider_callback = test_side_layout_graphic;
    cfg.floor_pit_geometry_callback = test_side_layout_geometry;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    for (int party_y = 3; party_y <= 4; ++party_y) {
        for (int depth = 1; depth <= 2; ++depth) {
            for (int right = 0; right <= 1; ++right) {
                int x = depth == 2 ? (right ? 160 : 30) : (right ? 165 : 45);
                memset(aspects, 1, sizeof(aspects));
                memset(background, 0x55, sizeof(background));
                csb_v1_viewport_render_frame(&cfg, 0, 3, party_y);
                memcpy(screen, background, sizeof(screen));
                cfg.viewport_pixels = screen;
                aspects[(party_y - depth) * 7 + (right ? 4 : 2)] = 0;
                csb_v1_viewport_render_frame(&cfg, 0, 3, party_y);
                check_int("csb.side.native_origin", screen[75 * 320 + x], 7);
                check_int("csb.side.native_direction", screen[75 * 320 + x + 2], 8);
                check_int("csb.side.transparent", screen[75 * 320 + x + 1],
                    background[75 * 320 + x + 1]);
                cfg.viewport_pixels = background;
            }
        }
    }
}

static int test_amiga_side_graphic(void *user, int index,
    const uint8_t **pixels, int *width, int *height)
{
    static uint8_t bitmap[4];
    (void)user;
    if (index < 93 || index > 106) return 0;
    bitmap[0] = (uint8_t)(index - 80);
    bitmap[1] = 10;
    bitmap[2] = (uint8_t)(index - 79);
    bitmap[3] = (uint8_t)(index - 78);
    *pixels = bitmap;
    *width = 4;
    *height = 1;
    return 1;
}

static int test_amiga_side_geometry(void *user, int graphic, int zone,
    int width, int height, int *x, int *y)
{
    static const int graphics[16] = {
        104, 103, 107, 106, 105, 99, 98, 102,
        101, 100, 97, 96, 95, -1, 94, 93
    };
    (void)user;
    if (zone < 702 || zone > 717 || graphics[zone - 702] != graphic ||
        width != 4 || height != 1) return 0;
    *x = (zone == 702 || zone == 705 || zone == 707 || zone == 710 ||
          zone == 713 || zone == 716) ? 20 : 180;
    *y = 60;
    return 1;
}

static void test_native_amiga_side_wall_parity(void)
{
    static const int depth[] = {0, 1, 2, 2, 3, 3};
    static const int side[] = {1, 1, 1, 2, 1, 2};
    static const int left_graphic[] = {94, 96, 101, 99, 106, 104};
    static const int right_graphic[] = {93, 95, 100, 98, 105, 103};
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    uint8_t grid[121], aspects[121], screen[320 * 200], background[320 * 200];
    memset(&runtime, 0, sizeof(runtime));
    memset(grid, 0x20, sizeof(grid));
    runtime.variant_id = CSB_V1_VARIANT_AMIGA35_EN;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.real_graphics_session = 1;
    cfg.graphic_provider_callback = test_amiga_side_graphic;
    cfg.floor_pit_geometry_callback = test_amiga_side_geometry;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 11, 11);
    cfg.dungeon_aspect_grid = aspects;
    for (int parity = 0; parity < 2; ++parity) {
        int party_y = 5 + parity;
        for (int n = 0; n < 6; ++n) for (int right = 0; right < 2; ++right) {
            int x = right ? 180 : 20;
            int material = (right != parity) ? right_graphic[n] : left_graphic[n];
            memset(aspects, 1, sizeof(aspects));
            memset(background, 0x55, sizeof(background));
            cfg.viewport_pixels = background;
            csb_v1_viewport_render_frame(&cfg, 0, 5, party_y);
            memcpy(screen, background, sizeof(screen));
            cfg.viewport_pixels = screen;
            aspects[(party_y - depth[n]) * 11 + 5 +
                    (right ? side[n] : -side[n])] = 0;
            csb_v1_viewport_render_frame(&cfg, 0, 5, party_y);
            check_int("amiga.side.first", screen[60 * 320 + x],
                      material - (parity ? 78 : 80));
            check_int("amiga.side.second", screen[60 * 320 + x + 1],
                      parity ? material - 79 : background[60 * 320 + x + 1]);
            check_int("amiga.side.last", screen[60 * 320 + x + 3],
                      material - (parity ? 80 : 78));
        }
    }
}

static int test_back_layout_graphic(void *user, int index,
    const uint8_t **pixels, int *width, int *height)
{
    static const uint8_t bitmap[8] = { 7, 10, 8, 9, 6, 5, 4, 3 };
    (void)user;
    if (index != 104 && index != 103 && index != 99 && index != 98) return 0;
    *pixels = bitmap;
    *width = 4;
    *height = 2;
    return 1;
}

static int test_back_layout_geometry(void *user, int graphic, int zone,
    int width, int height, int *x, int *y)
{
    (void)user;
    if (width != 4 || height != 2 ||
        !((graphic == 104 && zone == 702) || (graphic == 103 && zone == 703) ||
          (graphic == 99 && zone == 707) || (graphic == 98 && zone == 708)))
        return 0;
    *x = zone == 702 || zone == 707 ? 20 : 180;
    *y = zone == 702 || zone == 703 ? 30 : 60;
    return 1;
}

static void test_native_back_wall_layout(void)
{
    CSB_V1_ViewportConfig cfg;
    uint8_t grid[49], aspects[49], screen[320 * 200], background[320 * 200];
    memset(grid, 0x20, sizeof(grid));
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = background;
    cfg.viewport_stride = 320;
    cfg.real_graphics_session = 1;
    cfg.graphic_provider_callback = test_back_layout_graphic;
    cfg.floor_pit_geometry_callback = test_back_layout_geometry;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    for (int party_y = 3; party_y <= 4; ++party_y) {
        for (int depth = 2; depth <= 3; ++depth) {
            for (int right = 0; right <= 1; ++right) {
                int x = right ? 180 : 20, y = depth == 3 ? 30 : 60;
                memset(aspects, 1, sizeof(aspects));
                cfg.viewport_pixels = background;
                csb_v1_viewport_render_frame(&cfg, 0, 3, party_y);
                memcpy(screen, background, sizeof(screen));
                cfg.viewport_pixels = screen;
                aspects[(party_y - depth) * 7 + (right ? 5 : 1)] = 0;
                csb_v1_viewport_render_frame(&cfg, 0, 3, party_y);
                check_int("csb.back.wall.origin", screen[y * 320 + x], 7);
                check_int("csb.back.wall.direction", screen[y * 320 + x + 2], 8);
                check_int("csb.back.wall.transparent", screen[y * 320 + x + 1],
                    background[y * 320 + x + 1]);
            }
        }
    }
}

static int test_d0_wall_layout_graphic(void *user, int index,
    const uint8_t **pixels, int *width, int *height)
{
    static const uint8_t bitmap[8] = { 7, 10, 8, 9, 6, 5, 4, 3 };
    (void)user;
    if (index != 94 && index != 93) return 0;
    *pixels = bitmap;
    *width = 4;
    *height = 2;
    return 1;
}

static int test_d0_wall_layout_geometry(void *user, int graphic, int zone,
    int width, int height, int *x, int *y)
{
    (void)user;
    if (width != 4 || height != 2 ||
        !((graphic == 94 && zone == 716) ||
          (graphic == 93 && zone == 717))) return 0;
    *x = zone == 716 ? 0 : 220;
    *y = 10;
    return 1;
}

static int test_f31_wall_parity_graphic(void *user, int index,
    const uint8_t **pixels, int *width, int *height)
{
    static uint8_t bitmap[8];
    (void)user;
    if (index < 93 || index > 107) return 0;
    for (int y = 0; y < 2; ++y) {
        bitmap[y * 4] = (uint8_t)(index % 7 + 1);
        bitmap[y * 4 + 1] = 3;
        bitmap[y * 4 + 2] = 4;
        bitmap[y * 4 + 3] = 11;
    }
    *pixels = bitmap;
    *width = 4;
    *height = 2;
    return 1;
}

static int test_f31_wall_parity_geometry(void *user, int graphic, int zone,
    int width, int height, int *x, int *y)
{
    int expected;
    (void)user;
    if (width != 4 || height != 2) return 0;
    switch (zone) {
    case 702: expected = 104; *x = 10; break;
    case 703: expected = 103; *x = 200; break;
    case 707: expected = 99; *x = 10; break;
    case 708: expected = 98; *x = 200; break;
    case 710: expected = 101; *x = 10; break;
    case 711: expected = 100; *x = 200; break;
    case 713: expected = 96; *x = 10; break;
    case 714: expected = 95; *x = 200; break;
    case 716: expected = 94; *x = 10; break;
    case 717: expected = 93; *x = 200; break;
    case 704: expected = 107; *x = 100; break;
    case 709: expected = 102; *x = 100; break;
    case 712: expected = 97; *x = 100; break;
    default: return 0;
    }
    *y = 30;
    return graphic == expected;
}

static void test_f31_wall_parity_material(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    uint8_t grid[49], aspects[49], screen[320 * 200];
    memset(&runtime, 0, sizeof(runtime));
    memset(grid, 0x20, sizeof(grid));
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.real_graphics_session = 1;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_f31_wall_parity_graphic;
    cfg.floor_pit_geometry_callback = test_f31_wall_parity_geometry;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    for (int variant = 0; variant < 2; ++variant) {
        runtime.variant_id = variant ? CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
        for (int parity = 0; parity < 2; ++parity) {
            int party_y = 3 + parity;
            for (int depth = 0; depth <= 3; ++depth) {
                for (int side = -1; side <= 1; ++side) {
                    if (side == 0 ? depth == 0 : depth == 3) continue;
                    int graphic = side < 0 ? (int[]){94, 96, 101}[depth] :
                                  side > 0 ? (int[]){93, 95, 100}[depth] :
                                             (int[]){0, 97, 102, 107}[depth];
                    int opposite = side < 0 ? (int[]){93, 95, 100}[depth] :
                                   side > 0 ? (int[]){94, 96, 101}[depth] : graphic;
                    int x = side < 0 ? 10 : side > 0 ? 200 : 100;
                    memset(aspects, 1, sizeof(aspects));
                    memset(screen, 0x55, sizeof(screen));
                    aspects[(party_y - depth) * 7 + 3 + side] = 0;
                    csb_v1_viewport_render_frame(&cfg, 0, 3, party_y);
                    check_int("csb.f31.wall.parity_left", screen[30 * 320 + x],
                        parity ? 11 : graphic % 7 + 1);
                    check_int("csb.f31.wall.parity_right", screen[30 * 320 + x + 3],
                        parity ? opposite % 7 + 1 : 11);
                }
            }
            /* F0676-F0679 use C702/C703 and C707/C708.
             * Geometry remains bound to the destination zone's original
             * graphic even when the opposite bitmap supplies the pixels. */
            for (int depth = 2; depth <= 3; ++depth) {
                for (int side = -2; side <= 2; side += 4) {
                    int graphic = depth == 2 ? (side < 0 ? 99 : 98) :
                                               (side < 0 ? 104 : 103);
                    int opposite = depth == 2 ? (side < 0 ? 98 : 99) :
                                                (side < 0 ? 103 : 104);
                    int x = side < 0 ? 10 : 200;
                    memset(aspects, 1, sizeof(aspects));
                    memset(screen, 0x55, sizeof(screen));
                    aspects[(party_y - depth) * 7 + 3 + side] = 0;
                    csb_v1_viewport_render_frame(&cfg, 0, 3, party_y);
                    check_int("csb.f31.outer_wall.parity_left", screen[30 * 320 + x],
                        parity ? 11 : graphic % 7 + 1);
                    check_int("csb.f31.outer_wall.parity_right", screen[30 * 320 + x + 3],
                        parity ? opposite % 7 + 1 : 11);
                }
            }
        }
    }
}

static void test_native_d0_wall_layout(void)
{
    CSB_V1_ViewportConfig cfg;
    uint8_t grid[49], aspects[49], screen[320 * 200], background[320 * 200];
    memset(grid, 0x20, sizeof(grid));
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = background;
    cfg.viewport_stride = 320;
    cfg.real_graphics_session = 1;
    cfg.graphic_provider_callback = test_d0_wall_layout_graphic;
    cfg.floor_pit_geometry_callback = test_d0_wall_layout_geometry;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    for (int party_y = 3; party_y <= 4; ++party_y) {
        for (int right = 0; right <= 1; ++right) {
            int x = right ? 220 : 0;
            memset(aspects, 1, sizeof(aspects));
            cfg.viewport_pixels = background;
            csb_v1_viewport_render_frame(&cfg, 0, 3, party_y);
            memcpy(screen, background, sizeof(screen));
            cfg.viewport_pixels = screen;
            aspects[party_y * 7 + (right ? 4 : 2)] = 0;
            csb_v1_viewport_render_frame(&cfg, 0, 3, party_y);
            check_int("csb.d0.wall.origin", screen[10 * 320 + x], 7);
            check_int("csb.d0.wall.direction", screen[10 * 320 + x + 2], 8);
            check_int("csb.d0.wall.transparent", screen[10 * 320 + x + 1],
                background[10 * 320 + x + 1]);
        }
    }
}

static int test_d0_field_graphic(void *user, int index,
    const uint8_t **pixels, int *width, int *height)
{
    static uint8_t field[32 * 32], mask[33 * 136];
    (void)user;
    if (index != 75 && index != 76) return 0;
    memset(field, 6, sizeof(field));
    memset(mask, 15, sizeof(mask));
    *pixels = index == 76 ? field : mask;
    *width = index == 76 ? 32 : 33;
    *height = index == 76 ? 32 : 136;
    return 1;
}

static void test_native_d0_field(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    uint8_t grid[49], aspects[49], screen[320 * 200];
    uint32_t random_state;
    memset(&runtime, 0, sizeof(runtime));
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    memset(grid, 0x20, sizeof(grid));
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.real_graphics_session = 1;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_d0_field_graphic;
    cfg.field_random_state = &random_state;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    for (int lane = -1; lane <= 1; ++lane) {
        memset(aspects, 1, sizeof(aspects));
        memset(screen, 0x55, sizeof(screen));
        random_state = UINT32_C(0x12345678);
        aspects[3 * 7 + 3 + lane] = 5;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("csb.d0.field.pixel", screen[50 * 320 +
            (lane < 0 ? 10 : lane > 0 ? 200 : 100)], 6);
        check_int("csb.d0.field.random_used", random_state != UINT32_C(0x12345678), 1);
    }
}

static void test_native_d3_wall_parity(void)
{
    CSB_V1_ViewportConfig cfg;
    uint8_t grid[49], aspects[49], screen[320 * 200];
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.real_graphics_session = 1;
    cfg.graphic_provider_callback = test_d3_parity_wall_graphic;
    memset(grid, 0x20, sizeof(grid));
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    for (int party_y = 3; party_y <= 4; ++party_y) {
        memset(aspects, 1, sizeof(aspects));
        memset(screen, 0x55, sizeof(screen));
        aspects[(party_y - 3) * 7 + 2] = 0;
        aspects[(party_y - 3) * 7 + 4] = 0;
        csb_v1_viewport_render_frame(&cfg, 0, 3, party_y);
        check_int("csb.d3.wall.left_parity", screen[40 * 320 + 5], party_y == 3 ? 9 : 7);
        check_int("csb.d3.wall.right_parity", screen[40 * 320 + 180], party_y == 3 ? 7 : 9);
    }
}

/* F31 F0116/F0117 use G2107 C13/C12 at C705/C706.
 * F0128 installs the flipped opposite native bitmap on odd parity. */
static void test_fmtowns_d3_side_wall_parity(void)
{
    CSB_V1_ViewportConfig cfg;
    static CSB_V1_RuntimeProfile runtime;
    uint8_t grid[121], aspects[121], screen[320 * 200], background[320 * 200];
    memset(&runtime, 0, sizeof(runtime));
    memset(grid, 0x20, sizeof(grid));
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.real_graphics_session = 1;
    cfg.graphic_provider_callback = test_amiga_side_graphic;
    cfg.floor_pit_geometry_callback = test_amiga_side_geometry;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 11, 11);
    cfg.dungeon_aspect_grid = aspects;
    for (int parity = 0; parity < 2; ++parity) {
        int party_y = 5 + parity;
        for (int right = 0; right < 2; ++right) {
            int x = right ? 180 : 20;
            int material = (right != parity) ? 105 : 106;
            memset(aspects, 1, sizeof(aspects));
            memset(background, 0x55, sizeof(background));
            cfg.viewport_pixels = background;
            csb_v1_viewport_render_frame(&cfg, 0, 5, party_y);
            memcpy(screen, background, sizeof(screen));
            cfg.viewport_pixels = screen;
            aspects[(party_y - 3) * 11 + 5 + (right ? 1 : -1)] = 0;
            csb_v1_viewport_render_frame(&cfg, 0, 5, party_y);
            check_int("fmtowns.d3.side.first", screen[60 * 320 + x],
                      material - (parity ? 78 : 80));
            check_int("fmtowns.d3.side.second", screen[60 * 320 + x + 1],
                      parity ? material - 79 : background[60 * 320 + x + 1]);
            check_int("fmtowns.d3.side.last", screen[60 * 320 + x + 3],
                      material - (parity ? 80 : 78));
        }
    }
}

static void test_native_d2_outer_walls(void)
{
    CSB_V1_ViewportConfig cfg;
    uint8_t grid[49], aspects[49], screen[320 * 200];
    int calls = 0;
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    aspects[1 * 7 + 1] = aspects[1 * 7 + 5] = 0;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.graphic_provider_callback = test_d3_teleporter_graphic;
    cfg.wall_aspect_callback = test_outer_wall_aspect;
    cfg.wall_aspect_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("csb.d2.outer_wall.no_ornament", calls, 0);
}

static void test_native_d3_teleporter_footprints(void)
{
    CSB_V1_ViewportConfig cfg;
    uint8_t grid[49], aspects[49], screen[320 * 200], indices[1] = {0};
    int calls = 0;
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    aspects[0 * 7 + 1] = aspects[0 * 7 + 5] = 5;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.graphic_provider_callback = test_d3_teleporter_graphic;
    cfg.floor_ornament_geometry_callback = test_d3_teleporter_geometry;
    cfg.floor_ornament_geometry_user_data = &calls;
    cfg.floor_ornament_ordinal_callback = test_d3_teleporter_footprints;
    cfg.floor_ornament_index_table = indices;
    cfg.floor_ornament_index_table_count = 1;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("csb.d3.teleporter.footprints", calls, 2);
    check_int("csb.d3.teleporter.left_pixel", screen[120 * 320 + 42], 7);
    check_int("csb.d3.teleporter.right_pixel", screen[120 * 320 + 52], 9);
}

/* F0118:6825-6831 draws the visible D3C field in C704 after
 * the open-square route. A closed or invisible teleporter is a corridor. */
static void test_native_d3c_teleporter_field(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[49], grid[49], aspects[49], screen[320 * 200];
    uint32_t random_state = UINT32_C(12345), expected = random_state;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    aspects[3] = 5;
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    raw[0 * 7 + 3] = 0xac;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_teleporter_field_provider;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (int i = 0; i < 2; ++i)
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
    check_int("teleporter.d3c.field_pixel", screen[45 * 320 + 100], 4);
    check_true("teleporter.d3c.rng_once", random_state == expected);
    raw[3] = 0xa8;
    aspects[3] = 1;
    random_state = UINT32_C(12345);
    memset(screen, 0x55, sizeof(screen));
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    /* The hidden field leaves the F0098 black band unchanged. */
    check_int("teleporter.d3c.hidden_pixel", screen[45 * 320 + 100], 0);
    check_true("teleporter.d3c.hidden_rng", random_state == UINT32_C(12345));
}

/* F0121:7380-7386 draws the visible D2C field in C709 after
 * the open-square route. A closed or invisible teleporter is a corridor. */
static void test_native_d2c_teleporter_field(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[49], grid[49], aspects[49], screen[320 * 200];
    uint32_t random_state = UINT32_C(12345), expected = random_state;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    aspects[1 * 7 + 3] = 5;
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    raw[1 * 7 + 3] = 0xac;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_teleporter_field_provider;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (int i = 0; i < 2; ++i)
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
    check_int("teleporter.d2c.field_pixel", screen[30 * 320 + 100], 4);
    check_true("teleporter.d2c.rng_once", random_state == expected);
    raw[1 * 7 + 3] = 0xa8;
    aspects[1 * 7 + 3] = 1;
    random_state = UINT32_C(12345);
    memset(screen, 0x55, sizeof(screen));
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_true("teleporter.d2c.hidden_pixel", screen[30 * 320 + 100] != 4);
    check_true("teleporter.d2c.hidden_rng", random_state == UINT32_C(12345));
}

/* F0124:7942-7956 draws the visible D1C field in C712 after
 * the open-square route. A closed or invisible teleporter is a corridor. */
static int test_d1c_ceiling_field_graphic(void *user, int index,
    const uint8_t **pixels, int *width, int *height)
{
    if (index == 67) return test_d1c_ceiling_graphic(user, index, pixels, width, height);
    return test_teleporter_field_provider(user, index, pixels, width, height);
}

static void test_native_d1c_ceiling_and_field(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[98], grid[49], aspects[49], screen[320 * 200];
    uint32_t random_state = UINT32_C(12345), expected = random_state;
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 2;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (int i = 0; i < 2; ++i) {
        dungeon.level_widths[i] = dungeon.level_heights[i] = 7;
        dungeon.level_offsets[i] = i * 49;
    }
    dungeon.map_levels[0] = 1;
    dungeon.map_levels[1] = 0;
    raw[3 * 7 + 2] = 0xac;
    raw[49 + 3 * 7 + 2] = 0x48;
    aspects[2 * 7 + 3] = 5;
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_d1c_ceiling_field_graphic;
    cfg.floor_pit_geometry_callback = test_d1c_ceiling_geometry;
    cfg.floor_pit_geometry_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (int i = 0; i < 2; ++i)
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
    check_int("ceiling.d1c_field.geometry", calls, 1);
    check_int("ceiling.d1c_field.ceiling", screen[8 * 320 + 42], 7);
    check_int("ceiling.d1c_field.overlap", screen[9 * 320 + 100], 4);
    check_true("ceiling.d1c_field.rng", random_state == expected);
}

static void test_native_d1c_teleporter_field(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[49], grid[49], aspects[49], screen[320 * 200];
    uint32_t random_state = UINT32_C(12345), expected = random_state;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    aspects[2 * 7 + 3] = 5;
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    raw[2 * 7 + 3] = 0xac;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_teleporter_field_provider;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (int i = 0; i < 2; ++i)
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
    check_int("teleporter.d1c.field_pixel", screen[20 * 320 + 100], 4);
    check_true("teleporter.d1c.rng_once", random_state == expected);
    raw[2 * 7 + 3] = 0xa8;
    aspects[2 * 7 + 3] = 1;
    random_state = UINT32_C(12345);
    memset(screen, 0x55, sizeof(screen));
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_true("teleporter.d1c.hidden_pixel", screen[20 * 320 + 100] != 4);
    check_true("teleporter.d1c.hidden_rng", random_state == UINT32_C(12345));
}

static int test_d1_side_field_graphic(void *user, int index,
                                      const uint8_t **pixels, int *width, int *height)
{
    static uint8_t field[32 * 32], mask[128 * 128];
    (void)user;
    if (index != 76 && (index < 70 || index > 75)) return 0;
    memset(field, 4, sizeof(field));
    memset(mask, 15, sizeof(mask));
    *pixels = index == 76 ? field : mask;
    *width = *height = index == 76 ? 32 : 128;
    return 1;
}

/* F0122/F0123 use C713/C714 for visible D1L/D1R teleporters. */
static void test_native_d1_side_teleporter_fields(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[49], grid[49], aspects[49], screen[320 * 200];
    uint32_t random_state = UINT32_C(12345), expected = random_state;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    raw[2 * 7 + 2] = raw[2 * 7 + 4] = 0xac;
    aspects[2 * 7 + 2] = aspects[2 * 7 + 4] = 5;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_d1_side_field_graphic;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (int i = 0; i < 4; ++i)
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
    check_int("teleporter.d1l.field_pixel", screen[30 * 320 + 20], 4);
    check_int("teleporter.d1r.field_pixel", screen[30 * 320 + 190], 4);
    check_true("teleporter.d1_sides.rng", random_state == expected);
    aspects[2 * 7 + 2] = 1;
    random_state = UINT32_C(12345);
    memset(screen, 0x55, sizeof(screen));
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_true("teleporter.d1l.hidden", screen[30 * 320 + 20] != 4);
    check_int("teleporter.d1r.visible", screen[30 * 320 + 190], 4);
}

static int test_d2_side_field_graphic(void *user, int index,
                                      const uint8_t **pixels, int *width, int *height)
{
    static uint8_t field[32 * 32], mask[128 * 128];
    (void)user;
    if (index != 76 && (index < 70 || index > 75)) return 0;
    memset(field, 4, sizeof(field));
    memset(mask, 15, sizeof(mask));
    *pixels = index == 76 ? field : mask;
    *width = *height = index == 76 ? 32 : 128;
    return 1;
}

/* F0119/F0120 use C710/C711 for visible D1L/D1R teleporters. */
static void test_native_d2_side_teleporter_fields(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[49], grid[49], aspects[49], screen[320 * 200];
    uint32_t random_state = UINT32_C(12345), expected = random_state;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0x20, sizeof(raw));
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    raw[1 * 7 + 2] = raw[1 * 7 + 4] = 0xac;
    aspects[1 * 7 + 2] = aspects[1 * 7 + 4] = 5;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_d2_side_field_graphic;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (int i = 0; i < 4; ++i)
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
    check_int("teleporter.d2l.field_pixel", screen[30 * 320 + 20], 4);
    check_int("teleporter.d2r.field_pixel", screen[30 * 320 + 190], 4);
    check_true("teleporter.d2_sides.rng", random_state == expected);
    aspects[1 * 7 + 2] = 1;
    random_state = UINT32_C(12345);
    memset(screen, 0x55, sizeof(screen));
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_true("teleporter.d2l.hidden", screen[30 * 320 + 20] != 4);
    check_int("teleporter.d2r.visible", screen[30 * 320 + 190], 4);
}

/* F0124/F0115 draw the D1C thing before F0113 draws C712. */
static int test_d1c_interleave_object(void *user,
    const CSB_V1_ViewportRuntimeObjectSpriteBlit *blit, uint8_t *screen, int stride)
{
    int *calls = user;
    (void)blit;
    ++*calls;
    screen[20 * stride + 100] = 9;
    return 1;
}

static void test_native_d1c_field_after_object(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[256] = {0}, grid[49], aspects[49], screen[320 * 200];
    uint32_t random_state = UINT32_C(12345), expected = random_state;
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    dungeon.level_offsets[0] = 100;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.square_first_thing_base = 180;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
    memset(raw + 100, 0x20, 49);
    raw[100 + 3 * 7 + 2] = 0xbc; /* native squares are column-major */
    aspects[2 * 7 + 3] = 5;
    write_fixture_u16(raw, 180, (uint16_t)(THING_TYPE_WEAPON << 10));
    write_fixture_u16(raw, 0, THING_ENDOFLIST);
    write_fixture_u16(raw, 2, 8);
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_teleporter_field_provider;
    cfg.object_sprite_drawer_source_bound = 1;
    cfg.object_sprite_drawer = test_d1c_interleave_object;
    cfg.object_sprite_user = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (int i = 0; i < 2; ++i)
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
    check_int("teleporter.d1c.object_once", calls, 1);
    check_int("teleporter.d1c.field_after_object", screen[20 * 320 + 100], 4);
    check_true("teleporter.d1c.interleave_rng", random_state == expected);
}

static int test_d1_side_interleave_object(void *user,
    const CSB_V1_ViewportRuntimeObjectSpriteBlit *blit, uint8_t *screen, int stride)
{
    (void)blit;
    ++*(int *)user;
    screen[20 * stride + 5] = screen[20 * stride + 205] = 9;
    return 1;
}

static void test_native_d1_side_field_after_object(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[256] = {0}, grid[49], aspects[49], screen[320 * 200];
    uint32_t random_state = UINT32_C(12345), expected = random_state;
    int calls = 0;
    memset(&runtime, 0, sizeof(runtime));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    dungeon.level_offsets[0] = 100;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.square_first_thing_base = 180;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 0;
    memset(raw + 100, 0x20, 49);
    raw[100 + 2 * 7 + 2] = 0xbc;
    aspects[2 * 7 + 2] = 5;
    /* D1L uses the back-right/front-right cells (F0122, 0x0032). */
    write_fixture_u16(raw, 180, (uint16_t)((1 << 14) | (THING_TYPE_WEAPON << 10)));
    write_fixture_u16(raw, 0, THING_ENDOFLIST);
    write_fixture_u16(raw, 2, 8);
    runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    runtime.dungeon_handle = &dungeon;
    runtime.party_x = runtime.party_y = 3;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.field_random_state = &random_state;
    cfg.graphic_provider_callback = test_d2_side_field_graphic;
    cfg.object_sprite_drawer_source_bound = 1;
    cfg.object_sprite_drawer = test_d1_side_interleave_object;
    cfg.object_sprite_user = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    for (int i = 0; i < 2; ++i)
        expected = expected * UINT32_C(0xbb40e62d) + UINT32_C(11);
    check_int("teleporter.d1_side.object_once", calls, 1);
    check_int("teleporter.d1_side.field_after_object", screen[20 * 320 + 5], 4);
    check_true("teleporter.d1_side.interleave_rng", random_state == expected);
    write_fixture_u16(raw, 180, (uint16_t)(THING_TYPE_WEAPON << 10));
    raw[100 + 2 * 7 + 2] = 0x20;
    raw[100 + 4 * 7 + 2] = 0xbc;
    aspects[2 * 7 + 2] = 1;
    aspects[2 * 7 + 4] = 5;
    calls = 0;
    random_state = UINT32_C(12345);
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("teleporter.d1_side.right_object_once", calls, 1);
    check_int("teleporter.d1_side.right_field_after_object", screen[20 * 320 + 205], 4);
    check_true("teleporter.d1_side.right_rng", random_state == expected);
}

static void test_source_evidence(void)
{
    const char *e = csb_v1_viewport_source_evidence();

    check_true("evidence.f0676", e && strstr(e, "F0676") != NULL);
    check_true("evidence.f0677", e && strstr(e, "F0677") != NULL);
    check_true("evidence.f0678", e && strstr(e, "F0678") != NULL);
    check_true("evidence.f0679", e && strstr(e, "F0679") != NULL);
    check_true("evidence.f0128", e && strstr(e, "F0128") != NULL);
    check_true("evidence.f0107", e && strstr(e, "F0107") != NULL);
    check_true("evidence.f0108", e && strstr(e, "F0108") != NULL);
    check_true("evidence.f0111", e && strstr(e, "F0111") != NULL);
    check_true("evidence.f0115_layers", e && strstr(e, "F0115 draws objects") != NULL);
    check_true("evidence.f0115_projectiles", e && strstr(e, "C2900_ZONE_ + G2028") != NULL);
    check_true("evidence.f0115_projectile_flip",
               e && strstr(e, "MASK0x0001/MASK0x0002 flip flags") != NULL);
    check_true("evidence.f0115_object_filter", e && strstr(e, "F0115 filters weapon..junk") != NULL);
    check_true("evidence.f0115_object_blit", e && strstr(e, "C2500_ZONE_ | MASK0x8000") != NULL);
    check_true("evidence.f0115_object_coord", e && strstr(e, "COORD.C:1129-1193") != NULL);
    check_true("evidence.f0115_creatures", e && strstr(e, "G2033 and C3200_ZONE_") != NULL);
    check_true("evidence.f0115_creature_shift", e && strstr(e, "MASK0x8000_SHIFT_OBJECTS_AND_CREATURES") != NULL);
    check_true("evidence.f0115_explosions", e && strstr(e, "F0115 restarts for explosions") != NULL);
    check_true("evidence.f0115_explosion_zones", e && strstr(e, "C3000/C3007/C3014/C3031") != NULL);
    check_true("evidence.f0115_fluxcage", e && strstr(e, "fluxcage field deferral") != NULL);
    check_true("evidence.teleporter_fields",
               e && strstr(e, "draw teleporter fields through G2035") != NULL);
    check_true("evidence.f0678_f0679_d2_wall_bitmap_flip",
               e && strstr(e, "D2L2/D2R2 wall branches swap C06/C05") != NULL);
    check_true("evidence.d2_wall_bitmap_defs",
               e && strstr(e, "DEFS.H:3428-3429 C05_WALL_D2R2 / C06_WALL_D2L2") != NULL);
    check_true("evidence.f0107_wall_ornament_blit", e && strstr(e, "F0107 maps CSB/I34") != NULL);
    check_true("evidence.c1004_wall_ornament", e && strstr(e, "C1004_ZONE_WALL_ORNAMENT") != NULL);
    check_true("evidence.f0107_side_effects",
               e && strstr(e, "skips D1-only facing state") != NULL);
    check_true("evidence.f0107_d1d2_paths",
               e && strstr(e, "F0119-F0124 call F0107 for D2/D1") != NULL);
    check_true("evidence.f0107_d2_scaled",
               e && strstr(e, "D2 uses C21/G0199 derived scaled bitmaps") != NULL);
    check_true("evidence.f0107_d1_native",
               e && strstr(e, "D1 side uses native CM1_DERIVED_BITMAP_NONE") != NULL);
    check_true("evidence.d1d2_view_walls",
               e && strstr(e, "DEFS.H:2703-2710 M580..M587") != NULL);
    check_true("evidence.f0149_alcove",
               e && strstr(e, "F0149_DUNGEON_IsWallOrnamentAnAlcove") != NULL);
    check_true("evidence.f0108_bitmap_index", e && strstr(e, "G0191 native bitmap increment") != NULL);
    check_true("evidence.f0108_c1500", e && strstr(e, "C1500_ZONE_FLOOR_ORNAMENT") != NULL);
    check_true("evidence.f0108_g0195", e && strstr(e, "G0195 CSB/I34") != NULL);
    check_true("evidence.f0111_door_zone_records", e && strstr(e, "COORD.C:1548-1565") != NULL);
    check_true("evidence.f0111_destroyed_mask",
               e && strstr(e, "C15_DOOR_ORNAMENT_DESTROYED_MASK") != NULL);
    check_true("evidence.d3l2_view_wall", e && strstr(e, "C00_VIEW_WALL_D3L2_RIGHT") != NULL);
    check_true("evidence.d3r2_view_wall", e && strstr(e, "C01_VIEW_WALL_D3R2_LEFT") != NULL);
    check_true("evidence.custom_backgrounds", e && strstr(e, "CustomBackgrounds") != NULL);
    check_true("evidence.custom_backgrounds_redmcsb_floor",
               e && strstr(e, "8337-8339 F0128") != NULL);
    check_true("evidence.custom_backgrounds_redmcsb_f0098",
               e && strstr(e, "F0098 2962-3002") != NULL);
    check_true("evidence.custom_backgrounds_csbwin_relpos",
               e && strstr(e, "5317-5325 relposSid/relposFwd") != NULL);
    check_true("evidence.custom_backgrounds_csbwin_getbitmap",
               e && strstr(e, "5402-5412 GetBitmap CSD/CSD-I34") != NULL);
    check_true("evidence.custom_backgrounds_csbwin_applybackground",
               e && strstr(e, "6444-6470 ApplyBackground masked composite") != NULL);
    check_true("evidence.custom_backgrounds_csbwin_slots",
               e && strstr(e, "6919-7140 sixteen background room slots") != NULL);
}

/* F0107 renders the readable D1C inscription before foreground things. */
static int test_front_inscription_aspect(void *user, int x, int y, int wall,
                                         int *lines)
{
    (void)user; (void)x; (void)y;
    *lines = wall == DM1_V1_VIEW_WALL_D1C_FRONT_PC34 ? 2 : 0;
    return *lines ? -1 : 0;
}

static void test_front_inscription_layer(void *user, uint8_t *pixels,
                                          int stride, int width, int height)
{
    int *calls = (int *)user;
    if (pixels && stride >= width && width == 224 && height == 136) ++*calls;
}

static void test_front_inscription_paint(void *user, uint8_t *pixels,
    int stride, int width, int height)
{
    (void)user;
    for (int y = 0; y < height; ++y)
        memset(pixels + y * stride, 0xFE, (size_t)width);
}

static void test_native_front_inscription_layer(void)
{
    CSB_V1_ViewportConfig cfg;
    uint8_t grid[49], aspects[49], screen[320 * 200];
    int calls = 0;
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    grid[2 * 7 + 3] = 0;
    aspects[2 * 7 + 3] = 0;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.graphic_provider_callback = test_d3_wall_no_graphic;
    cfg.wall_aspect_callback = test_front_inscription_aspect;
    cfg.front_inscription_callback = test_front_inscription_layer;
    cfg.front_inscription_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("inscription.d1c.wall_layer", calls, 1);
    grid[2 * 7 + 3] = 0x20;
    aspects[2 * 7 + 3] = 1;
    calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("inscription.no_wall.no_layer", calls, 0);

    /* F0128 draws D0L after the D1C F0107 inscription. The nearer
     * opaque pixels must cover it, while transparent pixels preserve it. */
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    aspects[2 * 7 + 3] = 0;
    aspects[3 * 7 + 2] = 0;
    cfg.real_graphics_session = 1;
    cfg.graphic_provider_callback = test_d0_wall_layout_graphic;
    cfg.floor_pit_geometry_callback = test_d0_wall_layout_geometry;
    cfg.front_inscription_callback = test_front_inscription_paint;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("inscription.d0_wall.covers", screen[10 * 320], 7);
    check_int("inscription.d0_wall.transparent", screen[10 * 320 + 1], 0xFE);
}

static void test_f31_inscription_wall_patch(void)
{
    /* C735 is a top-left anchored zone in a synthetic layout. */
    uint8_t layout[16] = { 0x0d, 0xfc, 1, 0, 0xdf, 2, 0xdf, 2,
                           1, 0, 4, 0, 110, 0, 37, 0 };
    uint8_t wall[103 * 60], viewport[230 * 136];
    memset(wall, 2, sizeof(wall));
    memset(viewport, 7, sizeof(viewport));
    wall[28 * 103 + 90] = 3;
    wall[28 * 103 + 91] = 10;
    wall[53 * 103 + 93] = 4;
    check_int("inscription.patch.count", csb_v1_fmtowns_f0107_inscription_wall_patch(
        CSB_V1_VARIANT_FMTOWNS_EN, layout, sizeof(layout), wall, 100, 60, 103, viewport, 224, 136, 230), 103);
    check_int("inscription.patch.first", viewport[37 * 230 + 110], 3);
    check_int("inscription.patch.transparent", viewport[37 * 230 + 111], 7);
    check_int("inscription.patch.last", viewport[62 * 230 + 113], 4);
    check_int("inscription.patch.outside", viewport[37 * 230 + 109], 7);
    memset(viewport, 7, sizeof(viewport));
    check_int("inscription.patch.f31j.no-restore",
        csb_v1_fmtowns_f0107_inscription_wall_patch(
            CSB_V1_VARIANT_FMTOWNS_JA, layout, sizeof(layout),
            wall, 100, 60, 103, viewport, 224, 136, 230), 0);
    check_int("inscription.patch.f31j.preserved", viewport[37 * 230 + 110], 7);
    layout[12] = 222; layout[14] = 135;
    memset(viewport, 7, sizeof(viewport));
    check_int("inscription.patch.clip", csb_v1_fmtowns_f0107_inscription_wall_patch(
        CSB_V1_VARIANT_FMTOWNS_EN, layout, sizeof(layout), wall, 100, 60, 103, viewport, 224, 136, 230), 1);
    check_int("inscription.patch.clip.first", viewport[135 * 230 + 222], 3);
    check_int("inscription.patch.invalid", csb_v1_fmtowns_f0107_inscription_wall_patch(
        CSB_V1_VARIANT_FMTOWNS_EN, layout, sizeof(layout), wall, 93, 60, 103, viewport, 224, 136, 230), 0);
}

static int test_portrait_wall_aspect(void *user, int x, int y, int wall, int *lines)
{
    (void)user; (void)x; (void)y;
    *lines = 0;
    return wall == DM1_V1_VIEW_WALL_D1C_FRONT_PC34 ? 1 : 0;
}

static void test_portrait_wall_callback(void *user, uint8_t *pixels,
                                        int stride, int width, int height)
{
    int *calls = (int *)user;
    if (pixels && stride >= width && width == 224 && height == 136) ++*calls;
}

static void test_f31_wall_portrait(void)
{
    uint8_t layout[16] = { 0x0d, 0xfc, 1, 0, 0xe1, 2, 0xe1, 2,
                           1, 0, 4, 0, 80, 0, 29, 0 };
    uint8_t atlas[260 * 87], viewport[230 * 136];
    uint8_t raw[256], grid[49], aspects[49], screen[320 * 200];
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile runtime;
    CSB_V1_ViewportConfig cfg;
    int calls = 0;
    memset(atlas, 1, sizeof(atlas)); memset(viewport, 7, sizeof(viewport));
    atlas[58 * 260 + 32] = 3;
    atlas[86 * 260 + 63] = 4;
    check_int("portrait.blit.count", csb_v1_fmtowns_f0107_wall_portrait_blit(
        layout, sizeof(layout), 17, atlas, 256, 87, 260, viewport, 224, 136, 230), 2);
    check_int("portrait.blit.first", viewport[29 * 230 + 80], 3);
    check_int("portrait.blit.last", viewport[57 * 230 + 111], 4);
    check_int("portrait.blit.transparent", viewport[29 * 230 + 81], 7);
    check_int("portrait.blit.invalid", csb_v1_fmtowns_f0107_wall_portrait_blit(
        layout, sizeof(layout), 24, atlas, 256, 87, 260, viewport, 224, 136, 230), 0);
    memset(&dungeon, 0, sizeof(dungeon)); memset(&runtime, 0, sizeof(runtime));
    memset(raw, 0, sizeof(raw));
    dungeon.level_count = 1; dungeon.square_bytes = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 7;
    dungeon.level_offsets[0] = 100; dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.square_first_thing_base = 150; dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[THING_TYPE_SENSOR] = 170;
    dungeon.thing_type_counts[THING_TYPE_SENSOR] = 2;
    runtime.dungeon_handle = &dungeon; runtime.party_x = runtime.party_y = 3;
    raw[100 + 3 * 7 + 2] = 0x10;
    raw[150] = 0; raw[151] = 0x0c;
    raw[170] = 1; raw[171] = 0x4c;
    raw[172] = 127; raw[173] = 0;
    raw[178] = 0xfe; raw[179] = 0xff;
    raw[180] = (uint8_t)((17u << 7) | 127u); raw[181] = (uint8_t)(((17u << 7) | 127u) >> 8);
    check_int("portrait.sensor.last_any_face",
        csb_v1_fmtowns_front_wall_portrait_index(&runtime), 17);
    raw[180] = 0; raw[181] = 0;
    check_int("portrait.sensor.first",
        csb_v1_fmtowns_front_wall_portrait_index(&runtime), 0);
    raw[172] = 0;
    check_int("portrait.sensor.none",
        csb_v1_fmtowns_front_wall_portrait_index(&runtime), -1);
    /* F0172 MEDIA020 ignores the back face; MEDIA720 does not. Rotate
     * the same two C127 sensors through all four party directions. */
    for (int dir = 0; dir < 4; ++dir) {
        static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
        memset(raw + 100, 0, 49);
        raw[100 + (3 + dx[dir]) * 7 + 3 + dy[dir]] = 0x10;
        runtime.party_dir = dir;
        raw[150] = 0; raw[151] = (uint8_t)(0x0c | (((dir + 1) & 3) << 6));
        raw[170] = 1; raw[171] = (uint8_t)(0x0c | (dir << 6));
        raw[172] = 127; raw[173] = 0;
        raw[178] = 0xfe; raw[179] = 0xff;
        raw[180] = (uint8_t)((17u << 7) | 127u);
        raw[181] = (uint8_t)(((17u << 7) | 127u) >> 8);
        runtime.variant_id = CSB_V1_VARIANT_ST20_EN;
        check_int("portrait.st20.back_ignored", csb_v1_front_wall_portrait_index(&runtime), 0);
        runtime.variant_id = CSB_V1_VARIANT_ST21_EN;
        check_int("portrait.st21.back_ignored", csb_v1_front_wall_portrait_index(&runtime), 0);
        runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
        check_int("portrait.f31e.back_selected", csb_v1_fmtowns_front_wall_portrait_index(&runtime), 17);
        runtime.variant_id = CSB_V1_VARIANT_FMTOWNS_JA;
        check_int("portrait.f31j.back_selected", csb_v1_fmtowns_front_wall_portrait_index(&runtime), 17);
        runtime.variant_id = CSB_V1_VARIANT_ST21_EN;
        raw[171] = (uint8_t)(0x0c | (((dir + 3) & 3) << 6));
        check_int("portrait.st21.last_visible", csb_v1_front_wall_portrait_index(&runtime), 17);
    }
    memset(grid, 0x20, sizeof(grid)); memset(aspects, 1, sizeof(aspects));
    memset(screen, 0x55, sizeof(screen));
    grid[2 * 7 + 3] = 0; aspects[2 * 7 + 3] = 0;
    csb_v1_viewport_init(&cfg); cfg.viewport_pixels = screen; cfg.viewport_stride = 320;
    cfg.graphic_provider_callback = test_d3_wall_no_graphic;
    cfg.wall_aspect_callback = test_portrait_wall_aspect;
    cfg.front_wall_portrait_callback = test_portrait_wall_callback;
    cfg.front_wall_portrait_user_data = &calls;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7); cfg.dungeon_aspect_grid = aspects;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("portrait.wall.layer", calls, 1);
    grid[2 * 7 + 3] = 0x20; aspects[2 * 7 + 3] = 1; calls = 0;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("portrait.no_wall", calls, 0);
}

/* Native C696 records from both F31 editions, reduced to their parent chain. */
static void test_f31_native_wall_zone_geometry(void)
{
    static const uint8_t layout[] = { 0x0d, 0xfc, 0x04, 0x00, 0x03, 0x00, 0x04, 0x00, 0xc8, 0x02, 0xc8, 0x02, 0xdf, 0x02, 0xdf, 0x02, 0xe1, 0x02, 0xe1, 0x02, 0x09, 0x00, 0x00, 0x00, 0xe0, 0x00, 0x88, 0x00, 0x01, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0f, 0x00, 0x04, 0x00, 0x00, 0x00, 0x09, 0x00, 0x0f, 0x00, 0x04, 0x00, 0x00, 0x00, 0x41, 0x00, 0x0f, 0x00, 0x04, 0x00, 0x00, 0x00, 0x23, 0x00 };
    uint8_t wall[94 * 54], atlas[256 * 87], viewport[224 * 136];
    int x, y;
    check_int("native.zone.c712", csb_v1_media720_f0635_object_origin(
        layout, sizeof(layout), 712, 4, 26, 0, 0, &x, &y), 1);
    check_int("native.zone.c712.x", x, 110);
    check_int("native.zone.c712.y", y, 9);
    check_int("native.zone.c735", csb_v1_media720_f0635_object_origin(
        layout, sizeof(layout), 735, 4, 26, 0, 0, &x, &y), 1);
    check_int("native.zone.c735.x", x, 110);
    check_int("native.zone.c735.y", y, 65);
    check_int("native.zone.c737", csb_v1_media720_f0635_object_origin(
        layout, sizeof(layout), 737, 32, 29, 0, 0, &x, &y), 1);
    check_int("native.zone.c737.x", x, 96);
    check_int("native.zone.c737.y", y, 35);
    memset(wall, 10, sizeof(wall)); memset(atlas, 1, sizeof(atlas));
    memset(viewport, 7, sizeof(viewport));
    wall[28 * 94 + 90] = 3;
    atlas[58 * 256 + 32] = 4;
    check_int("native.zone.wall", csb_v1_fmtowns_f0107_inscription_wall_patch(
        CSB_V1_VARIANT_FMTOWNS_EN, layout, sizeof(layout), wall, 94, 54, 94, viewport, 224, 136, 224), 1);
    check_int("native.zone.wall.pixel", viewport[65 * 224 + 110], 3);
    check_int("native.zone.portrait", csb_v1_fmtowns_f0107_wall_portrait_blit(
        layout, sizeof(layout), 17, atlas, 256, 87, 256, viewport, 224, 136, 224), 1);
    check_int("native.zone.portrait.pixel", viewport[35 * 224 + 96], 4);
}

static void test_f31_scaled_bitmap_sampling(void)
{
    uint8_t source[15] = {1,2,3,4,5, 6,7,8,9,10, 11,12,13,14,15};
    uint8_t screen[320 * 136];
    uint8_t palette[16] = {0,1,2,3,4,5,12,1,8,9,10,11,12,13,14,15};
    memset(screen, 0x55, sizeof(screen));
    check_int("f31.sample.blit", csb_v1_fmtowns_f0115_blit_scaled(
        screen, 320, source, 5, 3, 10, 20, 3, 2, 10, NULL, 0), 1);
    /* Ratios 106 and 96 start at 53 and 48 respectively. */
    check_int("f31.sample.top.left", screen[20*320+10], 1);
    check_int("f31.sample.top.mid", screen[20*320+11], 3);
    check_int("f31.sample.top.right", screen[20*320+12], 5);
    check_int("f31.sample.bottom.left", screen[21*320+10], 11);
    check_int("f31.sample.bottom.mid", screen[21*320+11], 13);
    check_int("f31.sample.bottom.right", screen[21*320+12], 15);
    check_int("f31.sample.clip", csb_v1_fmtowns_f0115_blit_scaled(
        screen, 320, source, 5, 3, -1, -1, 3, 2, 13, NULL, 0), 1);
    check_int("f31.sample.clipped.transparent", screen[0], 0x55);
    check_int("f31.sample.clipped.visible", screen[1], 15);
    check_int("f31.sample.palette", csb_v1_fmtowns_f0115_blit_scaled(
        screen, 320, source + 5, 5, 1, 30, 20, 5, 1, 10, palette, 0), 1);
    check_int("f31.sample.smoke.six", screen[20*320+30], 12);
    check_int("f31.sample.smoke.seven", screen[20*320+31], 1);
    check_int("f31.sample.smoke.key", screen[20*320+34], 0x55);
    for (int flip = 0; flip < 4; ++flip) {
        memset(screen, 0x55, sizeof(screen));
        check_int("f31.flip.blit", csb_v1_fmtowns_f0115_blit_scaled(
            screen, 320, source, 5, 3, 10, 20, 3, 2, -1, NULL, flip), 1);
        check_int("f31.flip.first", screen[20*320+10],
                  (flip & 2) ? ((flip & 1) ? 15 : 11) : ((flip & 1) ? 5 : 1));
        check_int("f31.flip.last", screen[21*320+12],
                  (flip & 2) ? ((flip & 1) ? 1 : 5) : ((flip & 1) ? 11 : 15));
    }
}

typedef struct AlcoveDispatchFixture {
    int view, calls, pixel, map_x, map_y;
    int ordinal, geometry_set, legacy_calls;
} AlcoveDispatchFixture;

static int alcove_fixture_wall(void *user, int x, int y, int view, int *lines)
{
    AlcoveDispatchFixture *f = user;
    (void)x; (void)y;
    *lines = 0;
    return view == f->view ? f->ordinal : -1;
}

static int alcove_fixture_legacy(void *user, int x, int y)
{
    AlcoveDispatchFixture *f = user;
    (void)x; (void)y;
    ++f->legacy_calls;
    return 2;
}

static int alcove_fixture_graphic(void *user, int graphic,
    const uint8_t **pixels, int *width, int *height)
{
    static const uint8_t bitmap[2] = {7, 7};
    (void)user; (void)graphic;
    *pixels = bitmap; *width = 2; *height = 1;
    return 1;
}

static int alcove_fixture_geometry(void *user, int set, int view,
    int width, int height, int max_height, int *sx, int *sy,
    int *scale_x, int *scale_y, int *x, int *y)
{
    if (user) ((AlcoveDispatchFixture *)user)->geometry_set = set;
    (void)view; (void)width; (void)height;
    (void)max_height;
    *sx = *sy = 0; *scale_x = *scale_y = 32; *x = 100; *y = 40;
    return 1;
}

static void alcove_fixture_dispatch(void *user, int view, int x, int y,
                                     uint8_t *pixels, int stride)
{
    AlcoveDispatchFixture *f = user;
    ++f->calls; f->pixel = pixels[40 * stride + 100];
    f->map_x = x; f->map_y = y;
    check_int("alcove.dispatch.view", view, f->view);
}

static void test_csb_native_alcove_dispatch(void)
{
    static const int views[] = {4, 5, 6, 9, 10, 11, 14, 2, 7, 12};
    static const int mx[] = {2, 3, 4, 2, 3, 4, 3, 2, 2, 2};
    static const int my[] = {0, 0, 0, 1, 1, 1, 2, 0, 1, 2};
    const int globals[] = {1};
    uint8_t grid[49], aspects[49], screen[320 * 200];
    CSB_V1_ViewportConfig cfg;
    dm1_v1_wall_ornament_wire_current_map_alcove_list_pc34(0, globals, 1);
    memset(grid, 0x20, sizeof(grid)); memset(aspects, 0, sizeof(aspects));
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen; cfg.viewport_stride = 320;
    cfg.graphic_provider_callback = alcove_fixture_graphic;
    cfg.wall_aspect_callback = alcove_fixture_wall;
    cfg.wall_ornament_geometry_callback = alcove_fixture_geometry;
    cfg.alcove_objects_callback = alcove_fixture_dispatch;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    for (unsigned i = 0; i < sizeof(views) / sizeof(views[0]); ++i) {
        AlcoveDispatchFixture f = {0};
        /* Aspect ordinals are global index + 1, so 2 selects G0192[0]. */
        f.view = views[i]; f.ordinal = 2; f.geometry_set = -1;
        cfg.wall_aspect_user_data = &f;
        cfg.wall_ornament_geometry_user_data = &f;
        cfg.alcove_objects_user_data = &f;
        memset(screen, 0x55, sizeof(screen));
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("alcove.dispatch.count", f.calls, i < 7 ? 1 : 0);
        if (i < 7 && f.calls) {
            check_int("alcove.dispatch.after_ornament", f.pixel, i < 3 ? 6 : 7);
            check_int("alcove.dispatch.map_x", f.map_x, mx[i]);
            check_int("alcove.dispatch.map_y", f.map_y, my[i]);
        }
    }
    {
        AlcoveDispatchFixture f = {0};
        f.view = DM1_V1_VIEW_WALL_D1C_FRONT_PC34;
        f.geometry_set = -1;
        cfg.wall_aspect_user_data = &f;
        cfg.wall_ornament_geometry_user_data = &f;
        cfg.wall_ornament_ordinal_callback = alcove_fixture_legacy;
        cfg.wall_ornament_ordinal_user_data = &f;
        f.ordinal = -1; /* Readable D1C inscription owns the face. */
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("aspect.readable.no.legacy", f.legacy_calls, 0);
        check_int("aspect.readable.no.geometry", f.geometry_set, -1);
        f.ordinal = 0; /* Explicitly empty face. */
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("aspect.empty.no.legacy", f.legacy_calls, 0);
        check_int("aspect.empty.no.geometry", f.geometry_set, -1);
        f.ordinal = 1; /* Global 0 uses G0194 set 7 and is not an alcove. */
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("aspect.global0.set", f.geometry_set, 7);
        check_int("aspect.global0.no.alcove", f.calls, 0);
        f.ordinal = 2; /* Global 1 uses set 1 and is an alcove. */
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("aspect.global1.set", f.geometry_set, 1);
        check_int("aspect.global1.alcove", f.calls, 1);
        f.calls = 0;
        f.ordinal = 8; /* Global 7 selects native G0194 coordinate set 8. */
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("aspect.global.native.set8", f.geometry_set, 8);
        check_int("aspect.global.no.alcove", f.calls, 0);
        check_int("aspect.native.no.legacy", f.legacy_calls, 0);
    }
}

static void test_dm1_legacy_wall_ordinal_contract(void)
{
    unsigned short first = (unsigned short)(THING_TYPE_SENSOR << 10);
    struct DungeonSensor_Compat sensor = {0};
    struct DungeonThings_Compat things = {0};
    DM1_V1_WallOrnamentOrdinalProviderPc34 provider = {0};
    sensor.next = THING_ENDOFLIST;
    sensor.ornamentOrdinal = 3;
    things.squareFirstThings = &first;
    things.squareFirstThingCount = 1;
    things.sensors = &sensor;
    things.sensorCount = 1;
    provider.things = &things;
    provider.mapWidth = provider.mapHeight = 1;
    check_int("dm1.legacy.ordinal", dm1_v1_viewport_wall_ornament_ordinal_resolve_pc34(
        &provider, 0, 0), 3);
    sensor.ornamentOrdinal = 0;
    check_int("dm1.legacy.empty", dm1_v1_viewport_wall_ornament_ordinal_resolve_pc34(
        &provider, 0, 0), -1);
}

static void test_csb_native_alcove_click_bounds(void)
{
    CSB_V1_F0115AlcoveClickBounds b = {0};
    check_int("alcove.click.empty", csb_v1_viewport_f0115_alcove_click_add_pc34(
        &b, 224, 20, 2, 4), 0);
    check_int("alcove.click.first", csb_v1_viewport_f0115_alcove_click_add_pc34(
        &b, 100, 50, 5, 7), 1);
    check_int("alcove.click.first.x", b.x, 95);
    check_int("alcove.click.first.y", b.y, 46);
    check_int("alcove.click.first.w", b.w, 14);
    check_int("alcove.click.first.h", b.h, 11);
    check_int("alcove.click.union", csb_v1_viewport_f0115_alcove_click_add_pc34(
        &b, 110, 40, 4, 3), 1);
    check_int("alcove.click.union.x", b.x, 95);
    check_int("alcove.click.union.y", b.y, 40);
    check_int("alcove.click.union.w", b.w, 19);
    check_int("alcove.click.union.h", b.h, 17);
    b.valid = 0;
    check_int("alcove.click.clipped", csb_v1_viewport_f0115_alcove_click_add_pc34(
        &b, -3, 130, 9, 12), 1);
    check_int("alcove.click.clipped.x", b.x, -4);
    check_int("alcove.click.clipped.y", b.y, 126);
    check_int("alcove.click.clipped.w", b.w, 14);
    check_int("alcove.click.clipped.h", b.h, 11);
}

static void test_csb_native_alcove_plan(void)
{
    CSB_V1_F0115AlcovePlan p;
    check_int("alcove.plan.center", csb_v1_viewport_f0115_alcove_plan_pc34(
        498, 14, 0, 0, &p), 1);
    check_int("alcove.plan.center.graphic", p.graphic, 499);
    check_int("alcove.plan.center.zone", p.zone, 2554);
    check_int("alcove.plan.center.scale", p.scale_index, 0);
    check_int("alcove.plan.center.shift", p.shift_index, 2);
    check_int("alcove.plan.east", csb_v1_viewport_f0115_alcove_plan_pc34(
        498, 14, 1, 0, &p), 1);
    check_int("alcove.plan.east.shift", p.shift_index, 10);
    check_int("alcove.plan.east.wrap", csb_v1_viewport_f0115_alcove_plan_pc34(
        498, 14, 1, 4, &p), 1);
    check_int("alcove.plan.east.wrap.shift", p.shift_index, 2);
    check_int("alcove.plan.right", csb_v1_viewport_f0115_alcove_plan_pc34(
        498, 6, 1, 4, &p), 1);
    check_int("alcove.plan.right.graphic", p.graphic, 498);
    check_int("alcove.plan.right.zone", p.zone, 2550);
    check_int("alcove.plan.right.scale", p.scale_index, 4);
    check_int("alcove.plan.right.shift_wrap", p.shift_index, 2);
    check_int("alcove.plan.right.mirror", p.mirror, 1);
    check_int("alcove.plan.scroll", csb_v1_viewport_f0115_alcove_plan_pc34(
        500, 10, 2, 0, &p), 1);
    check_int("alcove.plan.scroll.graphic", p.graphic, 500);
    check_int("alcove.plan.scroll.zone", p.zone, 2558);
    check_int("alcove.plan.scroll.scale", p.scale_index, 2);
    /* Independent G2029 rows for MEDIA720 M600..M606. Wall slots are
     * D3L/C/R, D2L/C/R, D1C; the source square order is C/L/R. */
    {
        static const int wall_slots[7] = {4, 5, 6, 9, 10, 11, 14};
        static const int source_rows[7] = {1, 0, 2, 4, 3, 5, 6};
        for (int i = 0; i < 7; ++i) {
            for (int direction = 0; direction < 4; ++direction) {
                check_int("alcove.plan.source_row.valid",
                    csb_v1_viewport_f0115_alcove_plan_pc34(
                        498, wall_slots[i], direction, 0, &p), 1);
                check_int("alcove.plan.source_row.zone", p.zone,
                          2548 + source_rows[i]);
                check_int("alcove.plan.source_row.scale", p.scale_index,
                          i < 3 ? 4 : i < 6 ? 2 : 0);
            }
        }
    }
    check_int("alcove.plan.side_rejected", csb_v1_viewport_f0115_alcove_plan_pc34(
        498, 12, 0, 0, &p), 0);
    check_int("alcove.plan.invalid_rejected", csb_v1_viewport_f0115_alcove_plan_pc34(
        -1, 14, 0, 0, &p), 0);
    {
        /* Synthetic big-endian C696: C2548 is a type-0 bitmap anchor in
         * viewport C004. Exercise the actual zone selected for the scroll. */
        uint8_t layout[8 + 68 * 8] = {0};
        int x = 0, y = 0, offset = 8 + (2558 - 2500) * 8;
        (void)csb_v1_viewport_f0115_alcove_plan_pc34(500, 10, 2, 0, &p);
        layout[0] = 0xfc; layout[1] = 0x0d;
        layout[3] = 1;
        layout[4] = 2500 >> 8; layout[5] = 2500 & 255;
        layout[6] = 2567 >> 8; layout[7] = 2567 & 255;
        layout[offset + 3] = 4;
        layout[offset + 5] = 112; layout[offset + 7] = 68;
        check_int("alcove.geometry.native_zone",
            csb_v1_media720_f0635_amiga_object_origin(
                layout, sizeof(layout), p.zone, 20, 10, 3, -2, &x, &y), 1);
        check_int("alcove.geometry.x", x, 105);
        check_int("alcove.geometry.y", y, 61);
    }
}

typedef struct {
    int view;
    int graphic[15];
} TestF31D1WallMaterial;

static int test_f31_d1_wall_aspect(void *user, int x, int y, int view, int *lines)
{
    TestF31D1WallMaterial *r = user;
    (void)x; (void)y;
    r->view = view;
    if (lines) *lines = 0;
    return 2; /* global ornament 1 */
}

static int test_f31_d1_wall_provider(void *user, int index,
                                    const uint8_t **pixels, int *width, int *height)
{
    TestF31D1WallMaterial *r = user;
    (void)pixels; (void)width; (void)height;
    if (r->view >= 0 && r->view < 15 && (index == 261 || index == 262))
        r->graphic[r->view] = index;
    return 0;
}

static int test_f31_d1_wall_geometry(void *user, int set, int view,
    int width, int height, int max_height, int *sx, int *sy,
    int *scale_x, int *scale_y, int *x, int *y)
{
    (void)user; (void)set; (void)view; (void)width; (void)height;
    (void)max_height; (void)sx; (void)sy; (void)scale_x; (void)scale_y;
    (void)x; (void)y;
    return 0;
}

static void test_f31_d1_wall_material(void)
{
    CSB_V1_ViewportConfig cfg;
    CSB_V1_RuntimeProfile runtime = {0};
    TestF31D1WallMaterial receipt = {0};
    uint8_t grid[49], aspects[49], screen[320 * 200];
    memset(grid, 0x20, sizeof(grid));
    memset(aspects, 1, sizeof(aspects));
    memset(screen, 0, sizeof(screen));
    grid[2 * 7 + 2] = grid[2 * 7 + 3] = grid[2 * 7 + 4] = 0;
    aspects[2 * 7 + 2] = aspects[2 * 7 + 3] = aspects[2 * 7 + 4] = 0;
    csb_v1_viewport_init(&cfg);
    cfg.viewport_pixels = screen;
    cfg.viewport_stride = 320;
    cfg.runtime_profile = &runtime;
    cfg.graphic_provider_callback = test_f31_d1_wall_provider;
    cfg.graphic_provider_user_data = &receipt;
    cfg.wall_aspect_callback = test_f31_d1_wall_aspect;
    cfg.wall_aspect_user_data = &receipt;
    cfg.wall_ornament_geometry_callback = test_f31_d1_wall_geometry;
    csb_v1_viewport_set_dungeon_grid(&cfg, grid, 7, 7);
    cfg.dungeon_aspect_grid = aspects;
    for (int edition = 0; edition < 2; ++edition) {
        runtime.variant_id = edition ? CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
        memset(&receipt, 0, sizeof(receipt));
        receipt.view = -1;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        /* F31 item 261 is the side bitmap, 262 the front bitmap. */
        check_int("f31.d1l.side_bitmap", receipt.graphic[12], 261);
        check_int("f31.d1r.side_bitmap", receipt.graphic[13], 261);
        check_int("f31.d1c.front_bitmap", receipt.graphic[14], 262);
    }
    /* ReDMCSB DUNVIEW.C F0107, MEDIA720: A31/A35 use the same
     * native D1 side/front bitmap selection as F31. Scaling remains
     * platform-specific. */
    for (int edition = 0; edition < 4; ++edition) {
        static const int variants[4] = {
            CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
            CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_AMIGA35_MULTI
        };
        runtime.variant_id = variants[edition];
        memset(&receipt, 0, sizeof(receipt));
        receipt.view = -1;
        csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
        check_int("amiga.d1l.side_bitmap", receipt.graphic[12], 261);
        check_int("amiga.d1r.side_bitmap", receipt.graphic[13], 261);
        check_int("amiga.d1c.front_bitmap", receipt.graphic[14], 262);
    }
    cfg.runtime_profile = NULL;
    memset(&receipt, 0, sizeof(receipt));
    receipt.view = -1;
    csb_v1_viewport_render_frame(&cfg, 0, 3, 3);
    check_int("non_f31.d1l.front_bitmap", receipt.graphic[12], 262);
    check_int("non_f31.d1r.front_bitmap", receipt.graphic[13], 262);
    check_int("non_f31.d1c.front_bitmap", receipt.graphic[14], 262);
}

typedef struct {
    int count;
    int order[DM1_VP_VIEW_SQUARE_COUNT + 8];
} F31WallOrder;

static void record_f31_wall_order(void *user, DM1_ViewSquareIndex square,
                                  int depth, int side)
{
    F31WallOrder *order = user;
    (void)depth;
    (void)side;
    if (order->count < (int)(sizeof(order->order) / sizeof(order->order[0])))
        order->order[order->count++] = square;
}

static int f31_wall_order_index(const F31WallOrder *order, int square)
{
    for (int i = 0; i < order->count; ++i)
        if (order->order[i] == square) return i;
    return -1;
}

/* The Amiga and FM Towns editions of CSB share the MEDIA720 F0128. */
static void test_f31_extra_wall_order(int amiga)
{
    static uint8_t grid[16 * 16];
    static uint8_t pixels[224 * 136];
    DM1_Viewport3DState state = {0};
    F31WallOrder order = {0};
    state.viewport_pixels = pixels;
    state.viewport_stride = 224;
    state.dungeon_aspect_grid = grid;
    state.dungeon_width = state.dungeon_height = 16;
    state.source_graphics_required = true;
    state.csb_native_wall_front_ornaments = true;
    state.fmtowns_background_parity = !amiga;
    state.native_floor_ceiling_parity = amiga;
    state.pre_square_draw_callback = record_f31_wall_order;
    state.pre_square_draw_user_data = &order;
    dm1_viewport_3d_draw_frame(&state, 0, 8, 8);
    int l3 = f31_wall_order_index(&order, DM1_VIEW_SQUARE_D3L2);
    int r3 = f31_wall_order_index(&order, DM1_VIEW_SQUARE_D3R2);
    int c3 = f31_wall_order_index(&order, DM1_VIEW_SQUARE_D3C);
    int l2 = f31_wall_order_index(&order, DM1_VIEW_SQUARE_D2L2);
    int r2 = f31_wall_order_index(&order, DM1_VIEW_SQUARE_D2R2);
    int c2 = f31_wall_order_index(&order, DM1_VIEW_SQUARE_D2C);
    check_true("MEDIA720 outer walls precede their depth centers",
               l3 >= 0 && l3 < r3 && r3 < c3 &&
               c3 < l2 && l2 < r2 && r2 < c2);
    int occurrences = 0;
    for (int i = 0; i < order.count; ++i)
        if (order.order[i] == DM1_VIEW_SQUARE_D3R2) ++occurrences;
    check_int("MEDIA720 outer wall dispatched once", occurrences, 1);
    occurrences = 0;
    for (int i = 0; i < order.count; ++i)
        if (order.order[i] == DM1_VIEW_SQUARE_D3L2) ++occurrences;
    check_int("F31 left outer wall dispatched once", occurrences, 1);

    /* Non-wall D3L2/R2 elements use the same F0676/F0677 order. */
    memset(&order, 0, sizeof(order));
    state.dungeon_grid = grid;
    grid[5 * 16 + 6] = 19;  /* north-facing front stair */
    grid[5 * 16 + 10] = 19;
    dm1_viewport_3d_draw_frame(&state, 0, 8, 8);
    l3 = f31_wall_order_index(&order, DM1_VIEW_SQUARE_D3L2);
    r3 = f31_wall_order_index(&order, DM1_VIEW_SQUARE_D3R2);
    c3 = f31_wall_order_index(&order, DM1_VIEW_SQUARE_D3C);
    check_true("F31 outer stairs precede D3 center",
               l3 >= 0 && l3 < r3 && r3 < c3);
    occurrences = 0;
    for (int i = 0; i < order.count; ++i)
        if (order.order[i] == DM1_VIEW_SQUARE_D3R2) ++occurrences;
    check_int("F31 outer stair dispatched once", occurrences, 1);

    /* F0678/F0679 also dispatch visible teleporter fields before D2L/R. */
    memset(&order, 0, sizeof(order));
    grid[6 * 16 + 6] = 5;
    grid[6 * 16 + 10] = 5;
    dm1_viewport_3d_draw_frame(&state, 0, 8, 8);
    l2 = f31_wall_order_index(&order, DM1_VIEW_SQUARE_D2L2);
    r2 = f31_wall_order_index(&order, DM1_VIEW_SQUARE_D2R2);
    c2 = f31_wall_order_index(&order, DM1_VIEW_SQUARE_D2C);
    check_true("F31 outer fields precede D2 center",
               l2 >= 0 && l2 < r2 && r2 < c2);
    occurrences = 0;
    for (int i = 0; i < order.count; ++i)
        if (order.order[i] == DM1_VIEW_SQUARE_D2R2) ++occurrences;
    check_int("F31 outer field dispatched once", occurrences, 1);
}

int main(void)
{
    test_f31_extra_wall_order(0);
    test_f31_extra_wall_order(1);
    test_f31_d1_wall_material();
    test_f31_scaled_bitmap_sampling();
    test_f31_inscription_wall_patch();
    test_f31_wall_portrait();
    test_f31_native_wall_zone_geometry();
    test_native_front_inscription_layer();
    test_config_defaults_and_setters();
    test_native_mixed_d0_fields();
    test_native_d0_party_and_side_teleporters();
    test_native_reverse_mixed_d0_fields();
    test_native_d0r_flux_before_party_teleporter();
    test_runtime_drawer_binding_and_count_helpers();
    test_pc34_f0098_aperture_provider_binding();
    test_real_session_blocks_synthetic_teleporter_field();
    test_real_session_draws_source_teleporter_field();
    test_null_framebuffer_render_is_noop();
    test_native_party_fluxcage_field();
    test_native_d0_side_fluxcage_fields();
    test_native_d0_pit_fluxcage_fields();
    test_native_d2_side_ceiling_pits();
    test_native_d2_side_ceiling_and_field();
    test_native_d2_paired_fields_ceiling();
    test_native_d2_paired_fields_two_ceilings();
    test_native_amiga_background_parity();
    test_fmtowns_entrance_geometry();
    test_native_fmtowns_background_parity();
    test_native_d1_side_ceiling_pits();
    test_fmtowns_ceiling_square_order_without_inline_things();
    test_native_d2c_ceiling_pit();
    test_native_d2c_ceiling_and_field();
    test_shared_door_floor_csb_gate();
    test_native_d2_side_door_floor_ornament();
    test_native_d1_side_door_floor_ornament();
    test_native_d3_teleporter_footprints();
    test_native_d2_outer_walls();
    test_native_d3_wall_parity();
    test_fmtowns_d3_side_wall_parity();
    test_native_d0_field();
    test_f31_wall_parity_material();
    test_native_d0_wall_layout();
    test_native_back_wall_layout();
    test_native_side_wall_layout();
    test_native_amiga_side_wall_parity();
    test_native_center_wall_layout();
    test_native_amiga_center_wall_parity();
    test_native_center_wall_opaque();
    test_native_d3c_door_floor_ornament();
    test_native_d2c_door_floor_ornament();
    test_native_d1c_door_floor_ornament();
    test_native_d1c_ceiling_pit();
    test_native_d0_side_ceiling_pits();
    test_native_d0_ceiling_before_nearer_floor();
    test_native_d0_ceiling_teleporter();
    test_native_d3c_front_stairs();
    test_csb_atari_native_d3_right_stairs();
    /* ReDMCSB DUNVIEW.C:820 G0191 includes D1R as its eleventh entry. */
    {
        static const int expected[11] = {0, 0, 0, 1, 0, 2, 3, 2, 4, 5, 4};
        for (int i = 0; i < 11; ++i)
            check_int("floor_ornament.g0191.increment",
                csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(i),
                expected[i]);
        check_int("floor_ornament.g0191.out_of_range",
            csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(11), -1);
    }
    test_native_d0_side_stairs();
    test_native_d2_side_stairs();
    test_native_d1_side_stairs();
    test_native_d3_side_front_stairs();
    test_native_d2_side_wall_front_faces();
    test_native_d3_side_wall_front_faces();
    test_native_d0c_stairs();
    test_wall_hole_ahead(CSB_V1_VARIANT_FMTOWNS_EN);
    test_wall_hole_ahead(CSB_V1_VARIANT_AMIGA31_EN);
    test_native_d0c_ceiling_pit();
    test_native_d0c_ceiling_before_object();
    test_native_d2_ceiling_before_d1_floor_without_things();
    test_native_d2c_ceiling_before_object();
    test_native_d2c_object_before_d1_ceiling();
    test_native_d3c_object_behind_d1_ceiling();
    test_f31_side_creature_zones();
    test_native_d2c_pit_ceiling_before_object();
    test_native_d2c_sensor_ornament_ceiling();
    test_native_d2c_stairs_fakewall_ceiling_before_object();
    test_native_d2c_hidden_teleporter_ceiling_before_object();
    test_native_d2c_visible_teleporter_ceiling_before_object();
    test_native_d2c_visible_teleporter_sensor();
    test_native_d2c_visible_teleporter_projectile();
    test_native_d2c_ceiling_before_group();
    test_native_d2c_ceiling_before_explosion();
    test_native_d2c_explosion_zones();
    test_native_d2c_ceiling_before_projectile();
    test_fmtowns_d0c_frame_after_side_pit();
    test_native_d0c_door_ceiling();
    test_native_empty_d0_side_teleporters();
    test_native_d0_wall_teleporter();
    test_native_d0_side_teleporter_before_party_object();
    test_native_d1_side_teleporter_fields();
    test_native_d2_side_teleporter_fields();
    test_native_d1c_teleporter_field();
    test_native_d1c_ceiling_and_field();
    test_native_d2c_teleporter_field();
    test_native_d3c_teleporter_field();
    test_native_d0c_teleporter_after_things();
    test_native_d0_fluxcage_before_party_object();
    test_runtime_projectile_and_explosion_overlays();
    test_dsa_runtime_overlay_material_lifecycle();
    test_csb_custom_background_slot_contracts();
    test_csb_custom_background_bitmap_application_contracts();
    test_csb_only_draw_order_and_coordinates();
    test_csb_frame_and_zone_contracts();
    test_csb_f0678_f0679_d2_wall_bitmap_flip_contracts();
    test_csb_wall_ornament_route_contracts();
    test_csb_f0107_wall_ornament_blit_contracts();
    test_csb_f0107_wall_ornament_d3_side_effect_contracts();
    test_csb_f0107_wall_ornament_d1d2_path_contracts();
    test_csb_floor_ornament_route_contracts();
    test_csb_f0108_floor_ornament_bitmap_blit_contracts();
    test_csb_thing_pass_order_contracts();
    test_csb_object_visibility_filter_contracts();
    test_csb_f0115_native_object_graphic_mapping();
    test_csb_f0115_separate_cell_piles();
    test_csb_f0115_d2_side_door_objects();
    test_csb_f0115_d3_side_door_objects();
    test_csb_f0115_d1_side_element_order();
    test_csb_f0115_d2_d3_element_order();
    test_csb_f0115_d2_d3_corridor_order_other_editions();
    test_csb_f0115_front_door_object_passes();
    test_csb_f0172_fakewall_object_visibility();
    test_csb_f0115_d1_corridor_cells_other_editions();
    test_csb_f0115_closed_side_door_objects();
    test_csb_f0115_party_square_floor_objects();
    test_csb_f0115_native_floor_mirror();
    test_csb_f0115_object_blit_contracts();
    test_csb_native_alcove_click_bounds();
    test_csb_native_alcove_plan();
    test_csb_native_alcove_dispatch();
    test_dm1_legacy_wall_ordinal_contract();
    test_csb_f0115_amiga_object_palette();
    test_csb_f0115_projectile_blit_contracts();
    test_csb_creature_visibility_zone_contracts();
    test_csb_runtime_overlay_placement_contracts();
    test_live_f0172_aspect_materialization();
    test_live_closed_d3_door_resolution();
    test_csb_runtime_thing_pass_render_config();
    test_csb_d3l2_d3r2_thing_pass_route_binding_contracts();
    test_csb_f0115_explosion_blit_contracts();
    test_csb_teleporter_field_route_contracts();
    test_csb_f31_d3_side_field_native_plan();
    test_csb_f31_door_frame_native_origins();
    test_amiga_front_door_raster();
    test_csb_f31_side_door_native_zones();
    test_csb_f31_center_door_native_zones();
    test_csb_f0111_door_panel_blit_contracts();
    test_native_d1c_field_after_object();
    test_native_d1_side_field_after_object();
    test_source_evidence();

    printf("PASSED: %d\nFAILED: %d\n", passed, failed);
    return failed == 0 ? 0 : 1;
}

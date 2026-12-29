/* Export a native indexed viewport from an authenticated F31 save or the
 * original new-game start. This diagnostic does not advance the game clock. */
#include "csb_v1_boot.h"
#include "csb_v1_fmtowns_game.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_fmtowns_stairs.h"
#include "csb_v1_inscription_presentation.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct GraphicCache {
    CSB_V1_BootProfile *profile;
    uint8_t *pixels[700];
    int width[700], height[700];
    int unsupported;
} GraphicCache;

/* The diagnostic does not bind the live M11 inscription or alcove renderers.
 * Reject those frames instead of silently exporting incomplete images. */
static void unsupported_inscription(void *user, uint8_t *pixels,
                                    int stride, int width, int height)
{
    (void)pixels; (void)stride; (void)width; (void)height;
    ((GraphicCache *)user)->unsupported = 1;
}

static void unsupported_alcove(void *user, int wall, int x, int y,
                               uint8_t *pixels, int stride)
{
    (void)wall; (void)x; (void)y; (void)pixels; (void)stride;
    ((GraphicCache *)user)->unsupported = 1;
}

static int graphic(void *user, int index, const uint8_t **out, int *width, int *height)
{
    GraphicCache *cache = user;
    CSB_V1_DungeonData *dungeon = cache->profile->runtime.dungeon_handle;
    int level = cache->profile->runtime.current_level;
    int floor_set = dungeon->map_floor_set[level];
    int wall_set = dungeon->map_wall_set[level];
    unsigned native;
    /* F31 G0078/G0086 source families select the floor, ceiling and
     * forty-entry wall set for the loaded map. */
    if (floor_set < 0 || floor_set > 15 || wall_set < 0 || wall_set > 15) return 0;
    if (index == -1) native = 78u + (unsigned)floor_set * 2u;
    else if (index == -2) native = 79u + (unsigned)floor_set * 2u;
    else if (index >= 86 && index <= 92)
        native = 86u + (unsigned)wall_set * 40u + (unsigned)(index - 86);
    else if (index >= 93 && index <= 107)
        native = 93u + (unsigned)wall_set * 40u + (unsigned)(index - 93);
    else if (index >= 108 && index < 126) {
        if (!csb_v1_fmtowns_stairs_graphic_index(wall_set, index, &native)) return 0;
    } else if ((index >= 126 && index < 258) || index == 41 ||
               (index >= 49 && index <= 77) || (index >= 259 && index <= 453) ||
               index == 26) native = (unsigned)index;
    else return 0;
    if (native >= 700) return 0;
    if (!cache->pixels[native]) {
        CSB_V1_FmtownsItemDecodeReceipt receipt;
        uint8_t *pixels = malloc(224u * 136u);
        if (!pixels || !csb_v1_fmtowns_graphics_decode_item(
                cache->profile->fmtowns_graphics_bytes,
                cache->profile->fmtowns_graphics_size, native,
                pixels, 224u * 136u, &receipt)) {
            free(pixels);
            return 0;
        }
        cache->pixels[native] = pixels;
        cache->width[native] = receipt.width;
        cache->height[native] = receipt.height;
    }
    *out = cache->pixels[native];
    *width = cache->width[native];
    *height = cache->height[native];
    return 1;
}

/* Match M11's MEDIA720 F0104/F0105 and F0635 stair/pit placement.
 * ReDMCSB DUNVIEW.C F0094/F0128 selects the active wall set.
 * DUNVIEW.C:7983-8090 uses distinct front and side stair boxes. */
static int geometry(void *user, int graphic_index, int zone_index,
                    int bitmap_width, int bitmap_height, int *out_x, int *out_y)
{
    const CSB_V1_BootProfile *profile = ((GraphicCache *)user)->profile;
    const CSB_V1_DungeonData *dungeon = profile->runtime.dungeon_handle;
    int level = profile->runtime.current_level;
    int wall_set = dungeon && level >= 0 && level < dungeon->level_count
        ? dungeon->map_wall_set[level] : -1;
    return csb_v1_fmtowns_floor_pit_origin(profile->fmtowns_layout696_bytes,
        profile->fmtowns_layout696_size, wall_set, graphic_index, zone_index,
        bitmap_width, bitmap_height, out_x, out_y);
}

/* MEDIA720 F0108 resolves the native C696 floor ornament coordinates. */
static int floor_ornament_geometry(void *user, int index, int zone,
                                   int width, int height, int *x, int *y)
{
    GraphicCache *cache = user;
    return csb_v1_fmtowns_media720_floor_ornament_layout_origin(
        cache->profile->fmtowns_layout696_bytes,
        cache->profile->fmtowns_layout696_size, index, zone, width, height, x, y);
}

/* F0172 publishes the map-local ornament and independent footprint bit. */
static int floor_ornament_ordinal(void *user, int forward, int side)
{
    GraphicCache *cache = user;
    int ordinal = csb_v1_boot_floor_ornament_ordinal_pc34(cache->profile, forward, side);
    if (csb_v1_boot_floor_footprints_visible_pc34(cache->profile, forward, side))
        ordinal |= 0x8000;
    return ordinal;
}

/* F0107 draws C026 after the D1C ornament. Readable inscriptions return
 * before this overlay, matching the live M11 presentation boundary. */
static void front_portrait(void *user, uint8_t *pixels, int stride,
                           int width, int height)
{
    GraphicCache *cache = user;
    CSB_V1_VisibleInscriptionReceipt inscription;
    const uint8_t *atlas;
    int atlas_width, atlas_height;
    int index;
    if (csb_v1_visible_front_inscription_receipt(&cache->profile->runtime, &inscription))
        return;
    index = csb_v1_fmtowns_front_wall_portrait_index(&cache->profile->runtime);
    if (index < 0 || index >= 24) return;
    if (!graphic(cache, 26, &atlas, &atlas_width, &atlas_height)) {
        cache->unsupported = 1;
        return;
    }
    if (!csb_v1_fmtowns_f0107_wall_portrait_blit(
        cache->profile->fmtowns_layout696_bytes,
        cache->profile->fmtowns_layout696_size, index,
        atlas, atlas_width, atlas_height, atlas_width, pixels, width, height, stride))
        cache->unsupported = 1;
}

static int parse_coordinate(const char *text, int maximum)
{
    char *end;
    long value = strtol(text, &end, 10);
    return text[0] && !*end && value >= 0 && value <= maximum ? (int)value : -1;
}

/* Dispatch a bounded source command without advancing the game clock.
 * Reject turns or steps that hand off to another level or do not perform
 * the requested one-cell/one-quarter-turn change. */
static int dispatch_probe_command(CSB_V1_RuntimeProfile *runtime, char command,
                                  int observe_wall_blocks)
{
    static const int dx[] = {0, 1, 0, -1};
    static const int dy[] = {-1, 0, 1, 0};
    int x = runtime->party_x, y = runtime->party_y;
    int old_x = x, old_y = y;
    int dir = runtime->party_dir, level = runtime->current_level;
    int code, expected_dir = dir;
    if (dir < 0 || dir > 3) return 0;
    switch (command) {
    case 'F': code = DM1_V1_COMMAND_MOVE_FORWARD; x += dx[dir]; y += dy[dir]; break;
    case 'B': code = DM1_V1_COMMAND_MOVE_BACKWARD; x -= dx[dir]; y -= dy[dir]; break;
    case 'l': code = DM1_V1_COMMAND_MOVE_LEFT;
        x += dx[(dir + 3) & 3]; y += dy[(dir + 3) & 3]; break;
    case 'r': code = DM1_V1_COMMAND_MOVE_RIGHT;
        x += dx[(dir + 1) & 3]; y += dy[(dir + 1) & 3]; break;
    case 'L': code = DM1_V1_COMMAND_TURN_LEFT; expected_dir = (dir + 3) & 3; break;
    case 'R': code = DM1_V1_COMMAND_TURN_RIGHT; expected_dir = (dir + 1) & 3; break;
    default: return 0;
    }
    /* The observation mode also accepts a command against an authenticated
     * wall when the runtime leaves the party in its original pose. */
    int wall = observe_wall_blocks &&
        (command == 'F' || command == 'B' || command == 'l' || command == 'r') &&
        runtime->dungeon_handle &&
        csb_v1_dungeon_get_raw_square(runtime->dungeon_handle, level, x, y) >= 0 &&
        csb_v1_dungeon_get_square_type(runtime->dungeon_handle, level, x, y) == 0;
    if (csb_v1_runtime_enqueue_input_command(runtime, code, 267, 133) != 1 ||
        csb_v1_runtime_process_one_input_command(runtime, 0, 0, 0) != 1 ||
        runtime->current_level != level)
        return 0;
    if (wall)
        return runtime->party_dir == dir &&
            runtime->party_x == old_x && runtime->party_y == old_y;
    return runtime->party_dir == expected_dir &&
        runtime->party_x == x && runtime->party_y == y;
}

int main(int argc, char **argv)
{
    CSB_V1_BootStartupLaunch_PC34 launch = {0};
    CSB_V1_FmtownsGameHandoffReceipt game = {0};
    CSB_V1_FmtownsUserSaveReceipt receipt = {0};
    CSB_V1_FmtownsStartupState *state = calloc(1, sizeof(*state));
    CSB_V1_ViewportRuntimeDrawerBinding binding = {0};
    GraphicCache cache = {0};
    CSB_V1_VariantId variant;
    CSB_V1_FmtownsSwitchLanguage language;
    CSB_V1_BootProfile *profile;
    CSB_V1_DungeonData *dungeon;
    uint8_t frame[320 * 200] = {0};
    int vx, vy, result = 1;
    FILE *output = NULL;
    if ((argc != 5 && argc != 6 && argc != 7 && argc != 8 && argc != 9) ||
        (argc == 9 && strcmp(argv[3], "--new-game")) ||
        (argc == 6 && strcmp(argv[3], "--walk-forward") && strcmp(argv[3], "--route") &&
            strcmp(argv[3], "--route-observe")) ||
        (argc == 7 && (strcmp(argv[5], "--route") || argv[3][0] == '-')) ||
        (argc != 6 && (!strcmp(argv[3], "--walk-forward") || !strcmp(argv[3], "--route") ||
            !strcmp(argv[3], "--route-observe"))) ||
        (strcmp(argv[1], "en") && strcmp(argv[1], "ja"))) {
        fprintf(stderr, "Usage: %s en|ja DATA_DIR SAVE|--new-game|--walk-forward|--route|--route-observe OUTPUT [X Y DIR [LEVEL]|STEPS|FLRBlr|--route FLRBlr]\n", argv[0]);
        free(state);
        return 2;
    }
    variant = !strcmp(argv[1], "en") ? CSB_V1_VARIANT_FMTOWNS_EN : CSB_V1_VARIANT_FMTOWNS_JA;
    language = !strcmp(argv[1], "en") ? CSB_FMTOWNS_SWITCH_ENGLISH : CSB_FMTOWNS_SWITCH_JAPANESE;
    if (!state || !csb_v1_boot_startup_launch_alloc_with_variant_pc34(
            argv[2], NULL, NULL, NULL, NULL, variant, &launch)) goto done;
    profile = launch.profile;
    if (!csb_v1_boot_bind_fmtowns_switch_language(profile, variant)) goto done;
    /* The launch profile already owns the source-backed new-game pose and
     * dungeon. Only saved games need the additional authenticated handoff. */
    if (strcmp(argv[3], "--new-game") != 0 &&
        strcmp(argv[3], "--walk-forward") != 0 &&
        strcmp(argv[3], "--route") != 0 &&
        strcmp(argv[3], "--route-observe") != 0 &&
        (!csb_v1_fmtowns_game_handoff_open(profile, language, &game) ||
         !csb_v1_fmtowns_game_user_save_open(profile, &game, argv[3], &receipt) ||
         !csb_v1_fmtowns_game_load_user_save_state(&receipt, state) ||
         !csb_v1_fmtowns_game_apply_startup_state(state, &profile->runtime))) goto done;
    dungeon = profile->runtime.dungeon_handle;
    if (!dungeon) goto done;
    if (argc == 6 || argc == 7) {
        if (!strcmp(argv[3], "--walk-forward")) {
            int steps = parse_coordinate(argv[5], 32);
            if (steps < 0) goto done;
            for (int step = 0; step < steps; ++step)
                if (!dispatch_probe_command(&profile->runtime, 'F', 0)) goto done;
        } else {
            /* A saved route runs the same bounded commands after the
             * authenticated save handoff. No clock ticks are inserted.
             * Observation mode also checks unchanged poses at walls. */
            const char *commands = argv[argc == 7 ? 6 : 5];
            size_t length = strlen(commands);
            if (!length || length > 32 || strspn(commands, "FLRBlr") != length) goto done;
            for (size_t step = 0; step < length; ++step)
                if (!dispatch_probe_command(&profile->runtime, commands[step],
                        !strcmp(argv[3], "--route-observe"))) goto done;
        }
    }
    /* A camera override may select another source map. This does not
     * simulate a level transition or change a loaded save. */
    if (argc == 9) {
        int level = parse_coordinate(argv[8], dungeon->level_count - 1);
        if (level < 0) goto done;
        profile->runtime.current_level = level;
    }
    if (argc == 8 || argc == 9) {
        int x = parse_coordinate(argv[5], dungeon->level_widths[profile->runtime.current_level] - 1);
        int y = parse_coordinate(argv[6], dungeon->level_heights[profile->runtime.current_level] - 1);
        int dir = parse_coordinate(argv[7], 3);
        if (x < 0 || y < 0 || dir < 0 ||
            csb_v1_dungeon_get_square_type(dungeon, profile->runtime.current_level, x, y) == 0)
            goto done;
        profile->runtime.party_x = x;
        profile->runtime.party_y = y;
        profile->runtime.party_dir = dir;
    }
    csb_v1_dungeon_set_current(dungeon);
    csb_v1_dungeon_set_current_level(profile->runtime.current_level);
    cache.profile = profile;
    binding.real_graphics_session = 1;
    binding.graphic_provider_callback = graphic;
    binding.graphic_provider_user_data = &cache;
    binding.floor_pit_geometry_callback = geometry;
    binding.floor_pit_geometry_user_data = &cache;
    binding.floor_ornament_geometry_callback = floor_ornament_geometry;
    binding.floor_ornament_geometry_user_data = &cache;
    /* The boot renderer supplies the native F31 wall geometry and palette. */
    binding.floor_ornament_ordinal_callback = floor_ornament_ordinal;
    binding.floor_ornament_ordinal_user_data = &cache;
    binding.front_wall_portrait_callback = front_portrait;
    binding.front_wall_portrait_user_data = &cache;
    binding.front_inscription_callback = unsupported_inscription;
    binding.front_inscription_user_data = &cache;
    binding.alcove_objects_callback = unsupported_alcove;
    binding.alcove_objects_user_data = &cache;
    csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
    if (!csb_v1_boot_render_viewport_frame_pc34(profile, frame, 320, 200, &binding, NULL) ||
        cache.unsupported)
        goto done;
    output = fopen(argv[4], "wbx");
    if (!output) goto done;
    for (int row = 0; row < 136; ++row) {
        uint8_t indices[224];
        for (int col = 0; col < 224; ++col) {
            uint8_t pixel = frame[(vy + row) * 320 + vx + col];
            /* F31 door buttons use palette registers 0x10..0x1f while
             * other viewport draws use their 0..15 color slots. Export
             * both as slots in the active dungeon palette. */
            if (pixel > 0x1f) goto done;
            indices[col] = pixel & 0x0f;
        }
        if (fwrite(indices, 1, sizeof(indices), output) != sizeof(indices)) goto done;
    }
    if (fclose(output) != 0) { output = NULL; goto done; }
    output = NULL;
    printf("level=%d x=%d y=%d direction=%d\n", profile->runtime.current_level,
           profile->runtime.party_x, profile->runtime.party_y, profile->runtime.party_dir);
    result = 0;
done:
    if (output) fclose(output);
    for (int i = 0; i < 700; ++i) free(cache.pixels[i]);
    if (state) csb_v1_fmtowns_game_startup_state_free(state);
    free(state);
    csb_v1_boot_startup_launch_cleanup_pc34(&launch);
    if (result) fprintf(stderr, "Could not render the authenticated F31 viewport.\n");
    return result;
}

/* Opt-in CSB Modern panoramic pose inspection. Uses the loaded original
 * dungeon without editing squares or advancing the clock. Writes world-only
 * RGB PPM, without the live SDL HUD.
 *
 * Usage: csb_modern_wide_pose en|ja DATA_DIR --new-game|SAVE X Y DIR OUTPUT.ppm WIDTH HEIGHT
 * DIR is 0 north, 1 east, 2 south, 3 west. Coordinates use the loaded level.
 * Exit 3 means the wide renderer rejected the scene. The camera placement
 * does not establish movement reachability. Keep derived images outside Git.
 */
#include "csb_v1_boot.h"
#include "csb_v1_fmtowns_game.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_gl_viewport.h"
#include "csb_v22_source_projection.h"
#include "csb_v22_render_extent.h"

#include <SDL3/SDL.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int number(const char *text, int maximum)
{
    char *end = NULL;
    long value;
    if (!text || !*text || maximum < 0) return -1;
    errno = 0;
    value = strtol(text, &end, 10);
    if (errno || *end || value < 0 || value > maximum) return -1;
    return (int)value;
}

int main(int argc, char **argv)
{
    CSB_V1_BootStartupLaunch_PC34 launch = {0};
    CSB_V1_FmtownsGameHandoffReceipt game = {0};
    CSB_V1_FmtownsUserSaveReceipt receipt = {0};
    CSB_V1_FmtownsStartupState *saved = NULL;
    CSB_V22_GLViewport viewport = {0};
    CSB_V1_BootProfile *profile;
    CSB_V1_RuntimeProfile *runtime;
    CSB_V1_DungeonData *dungeon;
    CSB_V1_VariantId variant;
    CSB_V1_FmtownsSwitchLanguage language;
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    uint8_t palettes[256][3], *rgba=NULL, *row=NULL;
    float projection[16];
    int level, x, y, dir, light, quads = 0, result = 1, width, height;
    FILE *output = NULL;

    if (argc != 10 || (strcmp(argv[1], "en") && strcmp(argv[1], "ja"))) {
        fprintf(stderr, "Usage: %s en|ja DATA_DIR --new-game|SAVE X Y DIR OUTPUT.ppm WIDTH HEIGHT\n", argv[0]);
        return 2;
    }
    width=number(argv[8],8192); height=number(argv[9],4096);
    if (!csb_v22_render_extent_valid(width,height) ||
        (int64_t)width*5 < (int64_t)height*8 ||
        (int64_t)width*9 > (int64_t)height*32) {
        fprintf(stderr,"Unsupported wide extent.\n");
        return 2;
    }
    rgba=malloc((size_t)width*height*4);
    row=malloc((size_t)width*3);
    if (!rgba || !row) goto done;
    variant = !strcmp(argv[1], "en") ? CSB_V1_VARIANT_FMTOWNS_EN : CSB_V1_VARIANT_FMTOWNS_JA;
    language = !strcmp(argv[1], "en") ? CSB_FMTOWNS_SWITCH_ENGLISH : CSB_FMTOWNS_SWITCH_JAPANESE;
    if (!csb_v1_boot_startup_launch_alloc_with_variant_pc34(
            argv[2], NULL, NULL, NULL, NULL, variant, &launch) ||
        !launch.profile || !csb_v1_boot_bind_fmtowns_switch_language(launch.profile, variant)) {
        fprintf(stderr, "Original F31 media could not be verified.\n");
        goto done;
    }
    profile = launch.profile;
    runtime = &profile->runtime;
    if (strcmp(argv[3], "--new-game")) {
        saved = calloc(1, sizeof(*saved));
        if (!saved || !csb_v1_fmtowns_game_handoff_open(profile, language, &game) ||
            !csb_v1_fmtowns_game_user_save_open(profile, &game, argv[3], &receipt) ||
            !csb_v1_fmtowns_game_load_user_save_state(&receipt, saved) ||
            !csb_v1_fmtowns_game_apply_startup_state(saved, runtime)) {
            fprintf(stderr, "The selected F31 save could not be verified.\n");
            goto done;
        }
    }
    dungeon = runtime->dungeon_handle;
    level = runtime->current_level;
    if (!dungeon || level < 0 || level >= dungeon->level_count ||
        (x = number(argv[4], dungeon->level_widths[level] - 1)) < 0 ||
        (y = number(argv[5], dungeon->level_heights[level] - 1)) < 0 ||
        (dir = number(argv[6], 3)) < 0 ||
        csb_v1_dungeon_get_square_type(dungeon, level, x, y) == 0) {
        fprintf(stderr, "Invalid pose for the loaded level.\n");
        goto done;
    }
    light = runtime->dungeon_view_palette_index;
    if (!profile->fmtowns_executable_bytes ||
        !csb_v22_fmtowns_base_palette_rgb6(profile->fmtowns_executable_bytes,
            profile->fmtowns_executable_size, light, palettes) ||
        !csb_v22_source_projection(width, height, projection)) {
        fprintf(stderr, "Source palette or projection unavailable.\n");
        goto done;
    }
    /* Only the camera pose changes. No F0380 command or game tick is run. */
    runtime->party_x = x;
    runtime->party_y = y;
    runtime->party_dir = dir;
    csb_v1_dungeon_set_current(dungeon);
    csb_v1_dungeon_set_current_level(level);
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE) ||
        !(window = SDL_CreateWindow("CSB Modern pose probe", width, height,
                                     SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN)) ||
        !(context = SDL_GL_CreateContext(window))) {
        fprintf(stderr, "OpenGL context unavailable: %s\n", SDL_GetError());
        goto done;
    }
    if (!csb_v22_gl_viewport_open(&viewport, width, height, profile,
                                 (const uint8_t (*)[3])palettes)) {
        fprintf(stderr,"Cannot open the wide viewport: %s\n",SDL_GetError());
        goto done;
    }
    if (!csb_v22_gl_viewport_draw_wide_contents(&viewport, profile, runtime,
            (const uint8_t (*)[3])palettes, projection, rgba, (size_t)width*height*4,
            width * 4, &quads)) {
        fprintf(stderr, "REJECTED level=%d x=%d y=%d direction=%d reason=wide-renderer\n",
                level,x,y,dir);
        result=3; goto done;
    }
    output = fopen(argv[7], "wbx");
    if (!output || fprintf(output, "P6\n%d %d\n255\n", width, height) < 0) {
        fprintf(stderr, "Cannot create new output file.\n");
        goto done;
    }
    for (int r = 0; r < height; ++r) {
        for (int c = 0; c < width; ++c)
            memcpy(row + c * 3, rgba + ((size_t)r * width + c) * 4, 3);
        if (fwrite(row, 1, (size_t)width*3, output) != (size_t)width*3) goto done;
    }
    if (fclose(output)) { output = NULL; goto done; }
    output = NULL;
    printf("ACCEPTED level=%d x=%d y=%d direction=%d size=%dx%d quads=%d\n",
           level, x, y, dir, width, height, quads);
    result = 0;
done:
    if (output) fclose(output);
    if (context) {
        csb_v22_gl_viewport_close(&viewport);
        SDL_GL_DestroyContext(context);
    }
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    if (saved) csb_v1_fmtowns_game_startup_state_free(saved);
    free(row); free(rgba);
    free(saved);
    csb_v1_boot_startup_launch_cleanup_pc34(&launch);
    return result;
}

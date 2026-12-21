#include "nexus_v1_gameplay_capture_source.h"
#include "main_loop_m11.h"
#include "input_remap_m11.h"
#include "nexus_v1_hud_hit_rects.h"
#include "nexus_v1_launcher.h"
#include "nexus_v1_mechanics.h"
#include "nexus_v1_movement.h"
#include "nexus_v1_scene_camera.h"
#include "nexus_v1_scene_resources.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int keyboard_command(SDL_Scancode key)
{
    M12_MenuInput input = M11_NexusMovementInputFromScancode(key);
    if (input == M12_MENU_INPUT_NONE) {
        switch (M11_Input_ActionForScancode(key)) {
        case M11_ACTION_MOVE_FORWARD: input = M12_MENU_INPUT_UP; break;
        case M11_ACTION_MOVE_BACKWARD: input = M12_MENU_INPUT_DOWN; break;
        case M11_ACTION_TURN_LEFT: input = M12_MENU_INPUT_TURN_LEFT; break;
        case M11_ACTION_TURN_RIGHT: input = M12_MENU_INPUT_TURN_RIGHT; break;
        case M11_ACTION_STRAFE_LEFT: input = M12_MENU_INPUT_STRAFE_LEFT; break;
        case M11_ACTION_STRAFE_RIGHT: input = M12_MENU_INPUT_STRAFE_RIGHT; break;
        default: break;
        }
    }
    return M11_NexusMovementCommandFromInput(input);
}

static int verify_double_presses(void)
{
    Nexus_MechanicsState state;
    memset(&state, 0, sizeof(state));
    if (nexus_mechanics_saturn_press(&state, NEXUS_CMD_FORWARD, 0) != 0 ||
        nexus_mechanics_saturn_press(&state, NEXUS_CMD_FORWARD, 14) != 1 ||
        !state.saturn_dash) return 0;
    if (nexus_mechanics_saturn_press(&state, NEXUS_CMD_BACKWARD, 20) != 0 ||
        nexus_mechanics_saturn_press(&state, NEXUS_CMD_BACKWARD, 35) != 0 ||
        !state.saturn_dash ||
        nexus_mechanics_saturn_press(&state, NEXUS_CMD_BACKWARD, 36) != 1 ||
        state.saturn_dash) return 0;
    if (nexus_mechanics_saturn_press(&state, NEXUS_CMD_FORWARD, 40) != 0 ||
        nexus_mechanics_saturn_press(&state, NEXUS_CMD_TURN_LEFT, 41) != 0 ||
        nexus_mechanics_saturn_press(&state, NEXUS_CMD_FORWARD, 42) != 0 ||
        state.saturn_dash) return 0;
    if (nexus_mechanics_saturn_press(&state, NEXUS_CMD_STRAFE_LEFT, 43) != 0 ||
        nexus_mechanics_saturn_press(&state, NEXUS_CMD_FORWARD, 44) != 0 ||
        state.saturn_dash) return 0;
    return 1;
}

static int verify_controls(const Nexus_V1_Engine *engine)
{
    static const struct { int column, row, command; SDL_Scancode key; } controls[] = {
        {1, 0, NEXUS_CMD_FORWARD, SDL_SCANCODE_W},
        {1, 1, NEXUS_CMD_BACKWARD, SDL_SCANCODE_S},
        {0, 0, NEXUS_CMD_TURN_LEFT, SDL_SCANCODE_A},
        {2, 0, NEXUS_CMD_TURN_RIGHT, SDL_SCANCODE_D},
        {0, 1, NEXUS_CMD_STRAFE_LEFT, SDL_SCANCODE_LEFT},
        {2, 1, NEXUS_CMD_STRAFE_RIGHT, SDL_SCANCODE_RIGHT}
    };
    const Nexus_HitRect *pad;
    if (engine->hud_hit_rect_count != NEXUS_HIT_RECT_COUNT) return 0;
    pad = &engine->hud_hit_rects[NEXUS_HIT_MOVEMENT_PAD];
    M11_Input_SetDefaults();
    for (size_t i = 0; i < sizeof(controls) / sizeof(controls[0]); ++i) {
        int x = pad->x1 + (pad->x2 - pad->x1) * (2 * controls[i].column + 1) / 6;
        int y = pad->y1 + (pad->y2 - pad->y1) * (2 * controls[i].row + 1) / 4;
        M12_MenuInput input = M11_NexusMovementPadInputAt(
            x, y, pad->x1, pad->y1, pad->x2, pad->y2);
        if (M11_NexusMovementCommandFromInput(input) != controls[i].command ||
            keyboard_command(controls[i].key) != controls[i].command) return 0;
    }
    return M11_NexusMovementCommandFromInput(M12_MENU_INPUT_NONE) == NEXUS_CMD_NONE;
}

static int write_frame(const Nexus_V1_Engine *engine, const char *variable)
{
    const char *path = getenv(variable);
    FILE *file;
    if (!path || !*path) return 1;
    file = fopen(path, "wb");
    if (!file) return 0;
    for (size_t i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i) {
        uint32_t color = engine->viewport->source_scene->frame->rgba[i];
        unsigned char rgb[3] = {color >> 16, color >> 8, color};
        if (fwrite(rgb, 1, 3, file) != 3) { fclose(file); return 0; }
    }
    return fclose(file) == 0;
}

/* Test-only VDP1 ownership probe for a single source scanline. */
static int write_raster_row(Nexus_V1_Engine *engine)
{
    const char *path = getenv("FIRESTAFF_NEXUS_COLD_LAUNCH_RASTER_ROW_OUT");
    const char *row_text = getenv("FIRESTAFF_NEXUS_COLD_LAUNCH_RASTER_ROW");
    const Nexus_V1_SceneVdp1WordSurface *surface;
    const Nexus_V1_TitleSceneRenderWorkspace *workspace;
    const Nexus_V1_TitleSceneRenderInput *scene;
    char *end;
    long row;
    FILE *file;
    if (!path || !*path) return 1;
    if (!row_text || !*row_text || engine->champions.party_count != 0 ||
        !engine->viewport || !engine->viewport->source_scene ||
        !engine->viewport->source_scene->workspace) return 0;
    row = strtol(row_text, &end, 10);
    if (*end || row < 0 || row >= NEXUS_FB_H) return 0;
    surface = engine->viewport->source_scene->workspace->surface;
    workspace = engine->viewport->source_scene->workspace;
    scene = engine->viewport->source_scene->scene;
    if (!surface) return 0;
    file = fopen(path, "w");
    if (!file) return 0;
    fprintf(file, "x,y,word,owner\n");
    for (int x = 0; x < NEXUS_FB_W; ++x) {
        size_t index = (size_t)row * NEXUS_FB_W + (size_t)x;
        if (fprintf(file, "%d,%ld,%u,%u\n", x, row, (unsigned)surface->words[index],
                    (unsigned)surface->command_owner[index]) < 0) {
            fclose(file);
            return 0;
        }
    }
    if (fclose(file) != 0) return 0;
    {
        const Nexus_V1_ViewportSceneBinding *binding = engine->viewport->source_scene;
        size_t dm_size = binding->dm_size;
        const uint8_t *dm = binding->dm;
        int32_t matrix[12];
        char view_path[1024];
        int length = snprintf(view_path, sizeof(view_path), "%s.view", path);
        if (!dm) dm = nexus_v1_engine_scene_dm(engine, &dm_size);
        if (length < 0 || (size_t)length >= sizeof(view_path) ||
            !nexus_v1_scene_camera_transform(&binding->camera, dm, dm_size,
                                             binding->camera_parent, matrix)) return 0;
        file = fopen(view_path, "w");
        if (!file) return 0;
        for (size_t i = 0; i < 12; ++i) fprintf(file, "%d%s", matrix[i], i == 11 ? "\n" : ",");
        if (fclose(file) != 0) return 0;
    }
    if (scene && scene->raster && workspace->queue) {
        const Nexus_V1_SceneDrawQueue *queue = workspace->queue;
        size_t ordinal = scene->raster->command_index;
        char command_path[1024];
        int length = snprintf(command_path, sizeof(command_path), "%s.commands", path);
        if (length < 0 || (size_t)length >= sizeof(command_path)) return 0;
        file = fopen(command_path, "w");
        if (!file) return 0;
        fprintf(file, "ordinal,bucket,submission,node,face,pass,flat,corner0,corner1,corner2,corner3,"
                      "depth0,depth1,depth2,depth3,flags,mode,near,shift,buckets,descending\n");
        for (size_t b = 0; b < queue->bucket_count; ++b) {
            size_t bucket = scene->descending_buckets ? queue->bucket_count - 1 - b : b;
            int index = queue->heads[bucket];
            size_t visited = 0;
            while (index >= 0 && (size_t)index < queue->count && visited++ < queue->count) {
                const Nexus_V1_SceneQueuedFace *face = &queue->faces[index];
                fprintf(file, "%zu,%zu,%d,%u,%u,%u,%d,%u,%u,%u,%u,%d,%d,%d,%d,%u,%u,%d,%d,%zu,%d\n",
                        ordinal++, bucket, index, face->node_index, face->face_index,
                        face->submission_pass, face->flat,
                        face->flat ? 0u : face->texture.corners[0],
                        face->flat ? 0u : face->texture.corners[1],
                        face->flat ? 0u : face->texture.corners[2],
                        face->flat ? 0u : face->texture.corners[3],
                        face->camera_depths[0], face->camera_depths[1],
                        face->camera_depths[2], face->camera_depths[3],
                        ((unsigned)face->face.flags << 8) | face->face.raw_byte_9,
                        scene->depth_mode, engine->viewport->depth_history.valid
                            ? engine->viewport->depth_history.current : scene->near_depth,
                        engine->viewport->depth_history.valid
                            ? engine->viewport->depth_history.current_shift : scene->depth_shift,
                        queue->bucket_count, scene->descending_buckets);
                index = queue->links[index];
            }
        }
        if (fclose(file) != 0) return 0;
    }
    return 1;
}

int main(void)
{
    const char *capture = getenv("FIRESTAFF_NEXUS_COLD_GAME_DUMP_DIR");
    const char *retail = getenv("FIRESTAFF_NEXUS_COLD_GAME_RETAIL_DIR");
    Nexus_V1_GameplayCaptureSource *source;
    Nexus_V1_Engine *engine;
    Nexus_V1_DungeonStartReceipt start;
    Nexus_V1_SceneCamera before;
    int result = 1;
    if (!capture || !*capture || !retail || !*retail) return 77;
    source = nexus_v1_gameplay_capture_source_open(capture);
    if (!source) return 1;
    if (nexus_v1_launcher_init_with_debug(retail, 1) != 0 ||
        !(engine = nexus_v1_launcher_get_engine())) {
        fputs("Launcher initialization failed\n", stderr); goto done;
    }
    {
        const char *configured = getenv("FIRESTAFF_NEXUS_GAMEPLAY_CAPTURE_DIR");
        if ((!configured || strcmp(configured, capture)) &&
            !nexus_v1_launcher_set_gameplay_provider(
                nexus_v1_gameplay_capture_source_provide, source)) {
            fputs("Provider setup failed\n", stderr); goto done;
        }
    }
    if (!nexus_v1_launcher_start_retail_new_game(&start) ||
        !nexus_viewport_source_scene_ready(engine->viewport)) {
        fputs("Cold-boot scene installation failed\n", stderr); goto done;
    }
    if (getenv("FIRESTAFF_NEXUS_COLD_LAUNCH_COMMAND") && !strcmp(getenv("FIRESTAFF_NEXUS_COLD_LAUNCH_COMMAND"), "dash") && !engine->hud_dash_icon_bound) {
        fputs("Retail dash icon unavailable\n", stderr); goto done;
    }
    if (!verify_double_presses() || !verify_controls(engine)) {
        fputs("Nexus keyboard or mouse movement mapping failed\n", stderr); goto done;
    }
    if (engine->champions.party_count != 0 ||
        engine->viewport->source_scene->hud->party_count != 0) {
        fputs("Cold-boot scene unexpectedly contains party panels\n", stderr); goto done;
    }
    if (!write_frame(engine, "FIRESTAFF_NEXUS_COLD_LAUNCH_RGB_OUT")) goto done;
    {
        const char *count = getenv("FIRESTAFF_NEXUS_COLD_LAUNCH_STEPS");
        const char *input = getenv("FIRESTAFF_NEXUS_COLD_LAUNCH_COMMAND");
        int command = NEXUS_CMD_FORWARD;
        int view = 0;
        int view_release = 0;
        int dash = 0;
        int fast_turn = 0;
        int steps = count ? atoi(count) : 1;
        if (input && !strcmp(input, "backward")) command = NEXUS_CMD_BACKWARD;
        else if (input && !strcmp(input, "left")) command = NEXUS_CMD_TURN_LEFT;
        else if (input && !strcmp(input, "right")) command = NEXUS_CMD_TURN_RIGHT;
        else if (input && !strcmp(input, "strafe-left")) command = NEXUS_CMD_STRAFE_LEFT;
        else if (input && !strcmp(input, "strafe-right")) command = NEXUS_CMD_STRAFE_RIGHT;
        else if (input && !strcmp(input, "view-up")) view = -1;
        else if (input && !strcmp(input, "view-down")) view = 1;
        else if (input && !strcmp(input, "view-up-release")) {
            view = -1; view_release = 1;
        } else if (input && !strcmp(input, "view-down-release")) {
            view = 1; view_release = 1;
        }
        else if (input && !strcmp(input, "dash")) dash = 1;
        else if (input && !strcmp(input, "fast-left")) {
            command = NEXUS_CMD_TURN_LEFT; fast_turn = 1;
        } else if (input && !strcmp(input, "fast-right")) {
            command = NEXUS_CMD_TURN_RIGHT; fast_turn = 1;
        }
        else if (input && strcmp(input, "forward")) goto done;
        if (steps < 1 || steps > 89) goto done;
        for (int step = 0; step < steps; ++step) {
            before = engine->viewport->source_scene->camera;
            if (dash && (step == 0 || step == 2)) {
                if (nexus_mechanics_saturn_press(engine->mechanics, NEXUS_CMD_FORWARD,
                        step == 0 ? 0u : 4u) != (step == 2)) goto done;
            }
            if (fast_turn && (step == 0 || step == 2)) {
                if (nexus_mechanics_saturn_press(engine->mechanics, command,
                        step == 0 ? 0u : 4u) != (step == 2)) goto done;
            }
            if (view) {
                if (nexus_viewport_step_gameplay_view(engine->viewport,
                        view_release && step >= 20 ? 0 : view) < 0) goto done;
            } else if ((!fast_turn || step <= 2) &&
                       nexus_mechanics_push_command(engine->mechanics, command) != 0) goto done;
            if (!view) nexus_viewport_advance_scene_depth(engine->viewport);
            nexus_v1_tick(engine);
            /* A video-depth edge can invalidate the frame even when movement
             * collides and the dungeon tick has no pose change to redraw. */
            if (engine->viewport->source_scene_status == NEXUS_VIEWPORT_SCENE_WAITING)
                nexus_viewport_render(engine->viewport, engine);
            if (!nexus_viewport_source_scene_ready(engine->viewport)) {
                fprintf(stderr, "Cold viewport unavailable at step %d command %d status %s pose (%d,%d) heading %u\n",
                    step, command, nexus_viewport_gameplay_scene_status_name(engine->viewport->source_scene_status),
                    engine->game.party_x, engine->game.party_y, (unsigned)engine->game.saturn_live_heading);
                goto done;
            }
            if (view) {
                nexus_viewport_render(engine->viewport, engine);
                if (!nexus_viewport_source_scene_ready(engine->viewport)) goto done;
            }
            if (!memcmp(&before, &engine->viewport->source_scene->camera, sizeof(before)) &&
                !view && !fast_turn && !((command == NEXUS_CMD_BACKWARD || command == NEXUS_CMD_STRAFE_LEFT ||
                   command == NEXUS_CMD_STRAFE_RIGHT) &&
                  engine->mechanics->saturn_travel_status == NEXUS_SATURN_TRAVEL_COLLISION)) {
                fprintf(stderr, "Cold movement stopped at step %d command %d travel status %d square %d target (%d,%d)\n",
                    step, command, engine->mechanics->saturn_travel_status,
                    engine->mechanics->saturn_travel_square,
                    engine->mechanics->saturn_travel_x, engine->mechanics->saturn_travel_y);
                goto done;
            }
        }
        if (view) {
            nexus_viewport_render(engine->viewport, engine);
            if (!nexus_viewport_source_scene_ready(engine->viewport)) goto done;
        }
    }
    if (!write_frame(engine, "FIRESTAFF_NEXUS_COLD_LAUNCH_MOVED_RGB_OUT") ||
        !write_raster_row(engine)) goto done;
    {
        const char *path = getenv("FIRESTAFF_NEXUS_COLD_LAUNCH_DEPTH_OUT");
        if (path && *path) {
            const Nexus_V1_SceneDepthHistory *history = &engine->viewport->depth_history;
            FILE *file;
            if (!history->valid || !(file = fopen(path, "w"))) goto done;
            fprintf(file, "%d,%d\n", history->current, history->next);
            if (fclose(file)) goto done;
        }
    }
    {
        const char *path = getenv("FIRESTAFF_NEXUS_COLD_LAUNCH_SHIFT_OUT");
        if (path && *path) {
            const Nexus_V1_SceneDepthHistory *history = &engine->viewport->depth_history;
            FILE *file = fopen(path, "w");
            if (!file) goto done;
            fprintf(file, "%d,%d,%d,%d\n", history->current_shift, history->next_shift,
                engine->viewport->source_scene->scene_receipt.grid_near_depth,
                engine->viewport->source_scene->scene_receipt.grid_far_depth);
            if (fclose(file)) goto done;
        }
    }
    {
        const char *path = getenv("FIRESTAFF_NEXUS_COLD_LAUNCH_POSE_OUT");
        if (path && *path) {
            const Nexus_V1_SceneCamera *camera = &engine->viewport->source_scene->camera;
            FILE *file = fopen(path, "w");
            if (!file) goto done;
            fprintf(file, "{\"placement\":\"");
            for (size_t i = 0; i < 16; ++i)
                fprintf(file, "%02x", engine->game.saturn_live_placement[i]);
            fprintf(file, "\",\"heading\":%u,\"origin\":[%u,%u,%u],\"angles\":[%u,%u,%u]}",
                (unsigned)engine->game.saturn_live_heading,
                (unsigned)camera->origin_translation[0], (unsigned)camera->origin_translation[1],
                (unsigned)camera->origin_translation[2], (unsigned)camera->angles[0],
                (unsigned)camera->angles[1], (unsigned)camera->angles[2]);
            if (fclose(file)) goto done;
        }
    }
    if (nexus_v1_champion_recruit(&engine->champions, 0) < 0 ||
        !nexus_v1_champion_activate_new_game_party(&engine->champions)) {
        fputs("Champion activation failed\n", stderr); goto done;
    }
    before = engine->viewport->source_scene->camera;
    if (nexus_mechanics_push_command(engine->mechanics, NEXUS_CMD_FORWARD) != 0) goto done;
    nexus_v1_tick(engine);
    if (!nexus_viewport_source_scene_ready(engine->viewport) ||
        !memcmp(&before, &engine->viewport->source_scene->camera, sizeof(before))) {
        fputs("Post-recruitment movement did not update the viewport\n", stderr);
        goto done;
    }
    puts("PASS: cold-boot capture profile starts and moves through the native viewport");
    result = 0;
done:
    nexus_v1_launcher_shutdown();
    nexus_v1_gameplay_capture_source_close(source);
    return result;
}

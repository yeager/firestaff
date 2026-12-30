/* Authentic-media DM1 HoC stair torch interaction regression for Atari ST,
 * Amiga 2.0 and PC 3.4. This deliberately checks source ownership and runtime
 * transactions; platform-specific wall art assertions stay in their own
 * graphics-bound tests.
 * ReDMCSB source: CLIKVIEW.C:F0373 (78-129) transfers the pile-top Thing to
 * the leader hand; CLIKVIEW.C's C080 dispatch (406-438) routes the front-wall
 * hit to that path; CLIKMENU.C:F0364 (124-140) changes levels through stairs;
 * PANEL.C:F0337 (329-432) derives the dungeon palette from equipped torch
 * charge. */

#include "m11_game_view.h"
#include "main_loop_m11.h"
#include "render_sdl_m11.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"
#include "menu_startup_m12.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include "dm1_v1_inventory_slot_placement_pc34_compat.h"
#ifdef FIRESTAFF_HOC_TORCH_GL
#include "dm1_modern_gl.h"
#include "dm1_modern_backend_registry.h"
#include <SDL3/SDL.h>
#include <math.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

enum { kFrameW = 320, kFrameH = 200 };

#if defined(M11_DM1_TORCH_PC34)
static int set_probe_environment(const char *name, const char *value)
{
#ifdef _WIN32
    return _putenv_s(name, value) == 0;
#else
    return setenv(name, value, 1) == 0;
#endif
}
#endif

#ifdef FIRESTAFF_HOC_TORCH_GL
static int hocGpuCalls, hocGpuSuccess, hocForceFailure;
static unsigned hocDepthMismatch, hocReferenceMaterialMismatch;
static float hocMaxDepthError;
static int hocReferenceValid;

static int hoc_gpu_render(void *user, const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera, uint64_t revision, Dm1ModernFrame *frame)
{
    Dm1ModernGl *gl = (Dm1ModernGl *)user;
    (void)revision;
    ++hocGpuCalls;
    if (hocForceFailure) return 0;
    int uploaded = dm1_modern_gl_upload_materials(gl, scene);
    int ok = uploaded && dm1_modern_gl_render(gl, scene, camera, frame);
    if (!ok) fprintf(stderr, "HoC GPU backend upload=%d SDL=%s\n",
                     uploaded, SDL_GetError());
    if (ok && hocGpuCalls == 1) {
        size_t count = (size_t)frame->width * frame->height;
        Dm1ModernFrame reference = {frame->width, frame->height,
            calloc(count * 3u, sizeof(float)), calloc(count, sizeof(float)),
            calloc(count * 3u, sizeof(float)), calloc(count * 2u, sizeof(float)),
            calloc(count, sizeof(uint16_t))};
        if (reference.hdrRgb && reference.depth && reference.normalXyz &&
            reference.velocityXy && reference.materialId &&
            dm1_modern_scene_render(scene, camera, &reference)) {
            hocReferenceValid = 1;
            for (size_t i = 0; i < count; ++i) {
                float depthError = fabsf(reference.depth[i] - frame->depth[i]);
                hocReferenceMaterialMismatch +=
                    reference.materialId[i] != frame->materialId[i];
                hocDepthMismatch += depthError > 0.02f;
                if (depthError > hocMaxDepthError)
                    hocMaxDepthError = depthError;
            }
        }
        free(reference.hdrRgb);
        free(reference.depth);
        free(reference.normalXyz);
        free(reference.velocityXy);
        free(reference.materialId);
    }
    hocGpuSuccess += ok;
    return ok;
}

static int verify_pc34_hoc_modern_torch(M11_GameViewState *state,
    unsigned char *indexed)
{
    enum { W = 640, H = 400, VW = 448, VH = 272 };
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    Dm1ModernGl gl = {0};
    uint8_t rgb6[256][3];
    uint8_t *classic = calloc(W * H, 4u), *gpu = calloc(W * H, 4u);
    uint8_t *cpu = calloc(W * H, 4u), *failed = calloc(W * H, 4u);
    uint8_t *baseline = calloc(W * H, 4u);
    uint16_t *gpuIds = calloc(VW * VH, sizeof(uint16_t));
    uint16_t *cpuIds = calloc(VW * VH, sizeof(uint16_t));
    uint8_t sourceOwner[224u * 136u];
    const uint8_t *presented;
    unsigned hudMismatch = 0, idMismatch = 0, buttonPixels = 0;
    unsigned ownerMismatch = 0, ownerCount[4] = {0};
    unsigned long long gpuCpuError = 0, sourceError = 0, sourceGpuError = 0;
    int wrongTickDenied = 0;
    int width = 0, height = 0, ok = 0, oldMode = state->presentationMode;
    const M11_AssetSlot *button;
    uint8_t savedButton[16u * 19u], changed[320u * 200u];
    if (!classic || !gpu || !cpu || !failed || !baseline || !gpuIds || !cpuIds ||
        M11_Render_Init(W, H, M11_SCALE_2X) != M11_RENDER_OK ||
        !dm1_viewport_3d_build_pc34_indexed_palette_for_map(
            M11_GameView_GetDungeonPaletteIndex(state),
            &state->world.dungeon->maps[state->world.party.mapIndex], rgb6) ||
        M11_Render_SetIndexedPaletteRgb6(rgb6) != M11_RENDER_OK) goto done;
    state->presentationMode = M12_PRESENTATION_V22_MODERN;
    M11_GameView_Draw(state, indexed, 320, 200);
    button = M11_AssetLoader_Load(&state->assetLoader, 315u);
    if (!button || !button->pixels || button->width != 16u ||
        button->height != 19u) goto done;
    memcpy(savedButton, button->pixels, sizeof(savedButton));
    for (unsigned i = 0; i < sizeof(savedButton); ++i)
        if (button->pixels[i] != 10u) button->pixels[i] = 0u;
    M11_GameView_Draw(state, changed, 320, 200);
    memcpy(button->pixels, savedButton, sizeof(savedButton));
    for (unsigned i = 0; i < sizeof(changed); ++i)
        buttonPixels += changed[i] != indexed[i];
    M11_GameView_Draw(state, indexed, 320, 200);
    if (buttonPixels || !M11_Render_ExpandEpxIndexedRGBA(
            indexed, 320, 200, classic, W * 4) ||
        !M11_GameView_CopyDm1ModernStaticOwnership(state, sourceOwner,
            sizeof(sourceOwner))) goto done;
    /* The checks compare HUD bytes with the EPX expansion.
     * test_m11_dm1_modern_hud_real covers the smoothed HUD. */
    setenv("FIRESTAFF_MODERN_HUD_SMOOTH", "0", 1);
    setenv("FIRESTAFF_DM1_MODERN_TAA", "0", 1);
    setenv("FIRESTAFF_DM1_MODERN_EXPOSURE", "0", 1);
    setenv("FIRESTAFF_DM1_MODERN_GPU_PRESENT", "0", 1);
    setenv("FIRESTAFF_DM1_MODERN_GPU", "1", 1);
    unsetenv("FIRESTAFF_DM1_MODERN_HOC_TORCH_SIDE_DOOR");
    if (M11_MainLoop_TestPresentDm1ModernScene(state, indexed)) goto done;
    setenv("FIRESTAFF_DM1_MODERN_HOC_TORCH_SIDE_DOOR", "1", 1);
    if (!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
            SDL_GL_CONTEXT_PROFILE_CORE)) goto done;
    window = SDL_CreateWindow("HoC torch Modern trial", VW, VH,
        SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(context = SDL_GL_CreateContext(window)) ||
        !dm1_modern_gl_create(&gl, VW, VH)) goto done;
    dm1_modern_backend_register(hoc_gpu_render, &gl);
    if (!M11_MainLoop_TestPresentDm1ModernScene(state, indexed) ||
        !(presented = M11_Render_GetPresentedRGBA(&width, &height)) ||
        width != W || height != H || hocGpuCalls) goto done;
    memcpy(baseline, presented, W * H * 4u);
    setenv("FIRESTAFF_DM1_MODERN_HOC_TORCH_GPU", "1", 1);
    if (!SDL_GL_MakeCurrent(window, context)) goto done;
    if (!M11_MainLoop_TestPresentDm1ModernScene(state, indexed) ||
        !(presented = M11_Render_GetPresentedRGBA(&width, &height)) ||
        width != W || height != H ||
        !M11_MainLoop_TestCopyDm1ModernMaterialIds(gpuIds, VW * VH)) goto done;
    memcpy(gpu, presented, W * H * 4u);
    dm1_modern_backend_register(NULL, NULL);
    if (!M11_MainLoop_TestPresentDm1ModernScene(state, indexed) ||
        !(presented = M11_Render_GetPresentedRGBA(&width, &height)) ||
        width != W || height != H ||
        !M11_MainLoop_TestCopyDm1ModernMaterialIds(cpuIds, VW * VH)) goto done;
    memcpy(cpu, presented, W * H * 4u);
    hocForceFailure = 1;
    dm1_modern_backend_register(hoc_gpu_render, &gl);
    if (!M11_MainLoop_TestPresentDm1ModernScene(state, indexed) ||
        !(presented = M11_Render_GetPresentedRGBA(&width, &height)) ||
        width != W || height != H) goto done;
    memcpy(failed, presented, W * H * 4u);
    {
        uint32_t tick = state->world.gameTick;
        state->world.gameTick = tick + 1u;
        wrongTickDenied = !M11_MainLoop_TestPresentDm1ModernScene(state, indexed);
        state->world.gameTick = tick;
    }
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        size_t at = ((size_t)y * W + x) * 4u;
        if (x >= VW || y < 66 || y >= 66 + VH) {
            hudMismatch += memcmp(gpu + at, classic + at, 4u) != 0;
            hudMismatch += memcmp(cpu + at, classic + at, 4u) != 0;
        } else for (int c = 0; c < 3; ++c) {
            gpuCpuError += (unsigned)abs((int)gpu[at + c] - cpu[at + c]);
            sourceError += (unsigned)abs((int)cpu[at + c] - classic[at + c]);
            sourceGpuError += (unsigned)abs((int)gpu[at + c] - classic[at + c]);
        }
    }
    for (int y = 0; y < VH; ++y) for (int x = 0; x < VW; ++x) {
        size_t at = (size_t)y * VW + x;
        unsigned owner = sourceOwner[(size_t)(y / 2) * 224u + x / 2];
        idMismatch += gpuIds[at] != cpuIds[at];
        if (owner < 4u) {
            ++ownerCount[owner];
            if (owner) {
                unsigned material = owner == 1u ? 0u : owner == 2u ? 1u : 7u;
                ownerMismatch += gpuIds[at] != material ||
                    cpuIds[at] != material;
            }
        } else goto done;
    }
    printf("HOC_TORCH_MODERN light=%d palette=%d button_pixels=%u "
           "gpu_callbacks=%d gpu_success=%d ids=%u depth=%u max_depth=%.5f "
           "owners=%u,%u,%u,%u owner_mismatch=%u hud=%u "
           "gpu_cpu_MAE=%.3f source_cpu_MAE=%.3f source_gpu_MAE=%.3f "
           "fallback_exact=%d cpu_default_exact=%d wrong_tick_denied=%d\n",
           M11_GameView_GetLightLevel(state),
           M11_GameView_GetDungeonPaletteIndex(state), buttonPixels,
           hocGpuCalls, hocGpuSuccess, idMismatch, hocDepthMismatch,
           hocMaxDepthError, ownerCount[0], ownerCount[1], ownerCount[2],
           ownerCount[3], ownerMismatch, hudMismatch,
           (double)gpuCpuError / (VW * VH * 3u),
           (double)sourceError / (VW * VH * 3u),
           (double)sourceGpuError / (VW * VH * 3u),
           memcmp(failed, cpu, W * H * 4u) == 0,
           memcmp(baseline, cpu, W * H * 4u) == 0,
           wrongTickDenied);
    ok = hocGpuSuccess == 1 && hocGpuCalls == 2 &&
        hocReferenceValid && !hocReferenceMaterialMismatch &&
        !hocDepthMismatch && !idMismatch && !ownerMismatch && !hudMismatch &&
        ownerCount[1] && ownerCount[2] && ownerCount[3] &&
        gpuCpuError < (unsigned long long)VW * VH * 6u &&
        sourceGpuError <= sourceError + (unsigned long long)VW * VH * 3u / 10u &&
        memcmp(failed, cpu, W * H * 4u) == 0 &&
        memcmp(baseline, cpu, W * H * 4u) == 0 && wrongTickDenied;
    if (ok && getenv("FIRESTAFF_TEST_DM1_SOURCE_LUMINANCE_PROBE")) {
        unsigned long long errors[2][2]={{0}};
        setenv("FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP","1",1);
        setenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE","1",1);
        setenv("FIRESTAFF_DM1_MODERN_SOURCE_DETAIL","1",1);
        hocForceFailure=0;
        for(int backend=0;backend<2&&ok;backend++)for(int calibrated=0;calibrated<2&&ok;calibrated++){
            if(calibrated)setenv("FIRESTAFF_DM1_MODERN_SOURCE_LUMINANCE","1",1);
            else unsetenv("FIRESTAFF_DM1_MODERN_SOURCE_LUMINANCE");
            dm1_modern_backend_register(backend?hoc_gpu_render:NULL,backend?&gl:NULL);
            if(backend&&!SDL_GL_MakeCurrent(window,context)){ok=0;break;}
            if(!M11_MainLoop_TestPresentDm1ModernScene(state,indexed)||
               !(presented=M11_Render_GetPresentedRGBA(&width,&height))||
               width!=W||height!=H){ok=0;break;}
            for(int y=0;y<VH;y++)for(int x=0;x<VW;x++){
                size_t at=((size_t)(y+66)*W+x)*4u;
                for(int c=0;c<3;c++)
                    errors[backend][calibrated]+=(unsigned)abs((int)presented[at+c]-classic[at+c]);
            }
        }
        printf("HOC_SOURCE_LUMINANCE cpu_detail=%.3f cpu_calibrated=%.3f "
               "gpu_detail=%.3f gpu_calibrated=%.3f\n",
            (double)errors[0][0]/(VW*VH*3u),(double)errors[0][1]/(VW*VH*3u),
            (double)errors[1][0]/(VW*VH*3u),(double)errors[1][1]/(VW*VH*3u));
        ok=ok&&errors[0][1]<errors[0][0]&&errors[1][1]<errors[1][0];
        unsetenv("FIRESTAFF_DM1_MODERN_SOURCE_LUMINANCE");
        unsetenv("FIRESTAFF_DM1_MODERN_SOURCE_DETAIL");
        unsetenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE");
        unsetenv("FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP");
    }
done:
    state->presentationMode = oldMode;
    dm1_modern_backend_register(NULL, NULL);
    unsetenv("FIRESTAFF_DM1_MODERN_HOC_TORCH_SIDE_DOOR");
    unsetenv("FIRESTAFF_DM1_MODERN_HOC_TORCH_GPU");
    dm1_modern_gl_destroy(&gl);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    free(classic); free(gpu); free(cpu); free(failed); free(baseline);
    free(gpuIds); free(cpuIds);
    return ok;
}
#endif

/* Count direct live owners of this source record, ignoring packed cell bits.
 * This corpus torch is not inside a container or projectile. */
static int torch_owner_count(const M11_GameViewState *state, unsigned short torch)
{
    const unsigned short identity = torch & 0x3fffu;
    int owners = 0;
    unsigned short hand = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state);
    if (hand != THING_NONE && hand != THING_ENDOFLIST &&
        (hand & 0x3fffu) == identity) ++owners;
    for (int c = 0; c < CHAMPION_MAX_PARTY; ++c)
        for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot) {
            unsigned short thing = state->world.party.champions[c].inventory[slot];
            if (thing != THING_NONE && thing != THING_ENDOFLIST &&
                (thing & 0x3fffu) == identity) ++owners;
        }
    for (int m = 0; m < state->world.dungeon->header.mapCount; ++m)
        for (int x = 0; x < state->world.dungeon->maps[m].width; ++x)
            for (int y = 0; y < state->world.dungeon->maps[m].height; ++y) {
                unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                    state->world.dungeon, state->world.things, m, x, y);
                int guard = 0;
                while (thing != THING_NONE && thing != THING_ENDOFLIST && guard++ < 4096) {
                    if ((thing & 0x3fffu) == identity) ++owners;
                    thing = F0512_DUNGEON_GetThingNext_Compat(state->world.things, thing);
                }
                if (guard >= 4096) return -1;
            }
    return owners;
}

static int start_corpus(M11_GameViewState *state, const char *archive)
{
    M12_StartupMenuState menu;
    M12_StartupMenuInitOptions options;
    int version;
    int opened;
    memset(&options, 0, sizeof(options));
    options.skipScreenshotGalleryScan = 1;
    M12_StartupMenu_InitWithOptions(&menu, archive, "dm1", &options);
#if defined(M11_DM1_TORCH_AMIGA20)
    version = M12_AssetStatus_FindVersionIndex("dm1", "amiga20-en");
    if (version >= 0 && M12_AssetStatus_GetVersion(&menu.assetStatus,
            "dm1", (size_t)version)->matched)
        menu.gameOptions[0].architectureIndex = M12_ARCH_AMIGA;
#elif defined(M11_DM1_TORCH_FMTOWNS)
    version = M12_AssetStatus_FindVersionIndex("dm1", "fmtowns-en");
    if (version >= 0 && M12_AssetStatus_GetVersion(&menu.assetStatus,
            "dm1", (size_t)version)->matched)
        menu.gameOptions[0].architectureIndex = M12_ARCH_FM_TOWNS;
#elif defined(M11_DM1_TORCH_PC34)
    version = M12_AssetStatus_FindVersionIndex("dm1", "pc34-en");
    if (version >= 0 && M12_AssetStatus_GetVersion(&menu.assetStatus,
            "dm1", (size_t)version)->matched)
        menu.gameOptions[0].architectureIndex = M12_ARCH_PC;
#else
    version = M12_AssetStatus_FindVersionIndex("dm1", "st12-en");
    if (version >= 0 && M12_AssetStatus_GetVersion(&menu.assetStatus,
            "dm1", (size_t)version)->matched)
        menu.gameOptions[0].architectureIndex = M12_ARCH_ATARI_ST;
#endif
    if (version < 0 || !M12_AssetStatus_GetVersion(&menu.assetStatus,
            "dm1", (size_t)version)->matched) {
        M12_StartupMenu_Destroy(&menu);
        return 0;
    }
    menu.selectedIndex = menu.activatedIndex = 0;
    menu.launchRequested = 1;
    menu.gameOptions[0].versionIndex = version;
    menu.gameOptions[0].presentationModeIndex = M12_PRESENTATION_V1_ORIGINAL;
    opened = M11_GameView_OpenSelectedMenuEntry(state, &menu);
    M12_StartupMenu_Destroy(&menu);
    return opened;
}

static int find_source_champion(M11_GameViewState *state,
                                unsigned char *frame)
{
    const struct DungeonMapDesc_Compat *map = &state->world.dungeon->maps[0];
    static const int dx[4] = {0, 1, 0, -1};
    static const int dy[4] = {-1, 0, 1, 0};
    for (int y = 0; y < (int)map->height; ++y) {
        for (int x = 0; x < (int)map->width; ++x) {
            unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                state->world.dungeon, state->world.things, 0, x, y);
            int guard = 0;
            while (thing != THING_NONE && thing != THING_ENDOFLIST && guard++ < 64) {
                if (THING_GET_TYPE(thing) == THING_TYPE_SENSOR) {
                    const int si = THING_GET_INDEX(thing);
                    if (si >= 0 && si < state->world.things->sensorCount &&
                        state->world.things->sensors[si].sensorType == 127) {
                        const int d = (THING_GET_CELL(thing) + 2) & 3;
                        state->world.party.mapIndex = 0;
                        state->world.party.mapX = x - dx[d];
                        state->world.party.mapY = y - dy[d];
                        state->world.party.direction = d;
                        memset(frame, 0, kFrameW * kFrameH);
                        M11_GameView_Draw(state, frame, kFrameW, kFrameH);
                        if (M11_GameView_GetFrontMirrorOrdinal(state) >= 0 &&
                            M11_GameView_SelectFrontMirrorCandidate(state) &&
                            M11_GameView_ConfirmMirrorCandidate(state, 0) &&
                            state->world.party.championCount > 0 &&
                            state->world.party.activeChampionIndex >= 0)
                            return 1;
                    }
                }
                thing = F0512_DUNGEON_GetThingNext_Compat(state->world.things, thing);
            }
        }
    }
    return 0;
}

static unsigned short find_wall_torch(M11_GameViewState *state)
{
    unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        state->world.dungeon, state->world.things, 0, 3, 14);
    for (int guard = 0; thing != THING_NONE && thing != THING_ENDOFLIST && guard < 64; ++guard) {
        if (THING_GET_TYPE(thing) == THING_TYPE_WEAPON &&
            M11_GameView_GetObjectIconIndexForThing(state, thing) == 4)
            return thing;
        thing = F0512_DUNGEON_GetThingNext_Compat(state->world.things, thing);
    }
    return THING_NONE;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM1_DATA_DIR");
    M11_GameViewState state;
    unsigned char frame[kFrameW * kFrameH];
    unsigned short torch;
    struct stat st;
    int result = 1;

    if (!archive || !archive[0] || stat(archive, &st) != 0 || !S_ISREG(st.st_mode)) {
        puts("SKIP: authentic DM1 archive is not selected");
        return 77;
    }
    M11_GameView_Init(&state);
    if (!start_corpus(&state, archive)) {
        M11_GameView_Shutdown(&state);
        fputs("selected authentic DM1 platform archive did not open through M12 -> M11\n", stderr);
        return 1;
    }
    state.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    if (state.world.dungeon->header.mapCount < 2 ||
        state.world.dungeon->maps[0].width <= 3 ||
        state.world.dungeon->maps[0].height <= 15 ||
        ((state.world.dungeon->tiles[0].squareData[3 *
            (int)state.world.dungeon->maps[0].height + 14] &
            DUNGEON_SQUARE_MASK_TYPE) >> 5) != DUNGEON_ELEMENT_WALL ||
        ((state.world.dungeon->tiles[0].squareData[3 *
            (int)state.world.dungeon->maps[0].height + 15] &
            DUNGEON_SQUARE_MASK_TYPE) >> 5) != DUNGEON_ELEMENT_STAIRS ||
        !(torch = find_wall_torch(&state)) || torch != 0x5463u) {
        fputs("authentic HoC cell (3,14)/(3,15) lacks wall, stairs, or icon-4 torch Thing\n", stderr);
        goto done;
    }
    /* The original chain includes the storage and wall-ornament sensors. */
    {
        unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
            state.world.dungeon, state.world.things, 0, 3, 14);
        int saw_ornament_sensor = 0, saw_storage_sensor = 0;
        int saw_torch = 0, guard = 0;
        while (thing != THING_NONE && thing != THING_ENDOFLIST && guard++ < 64) {
            if (THING_GET_TYPE(thing) == THING_TYPE_SENSOR) {
                const int index = THING_GET_INDEX(thing);
                if (index >= 0 && index < state.world.things->sensorCount &&
                    index == 152 &&
                    state.world.things->sensors[index].sensorType == 0 &&
                    state.world.things->sensors[index].ornamentOrdinal == 7)
                    saw_ornament_sensor = 1;
                if (index >= 0 && index < state.world.things->sensorCount &&
                    index == 7 &&
                    state.world.things->sensors[index].sensorType == 13 &&
                    state.world.things->sensors[index].sensorData == 4 &&
                    state.world.things->sensors[index].ornamentOrdinal == 8)
                    saw_storage_sensor = 1;
            }
            saw_torch |= thing == torch;
            thing = F0512_DUNGEON_GetThingNext_Compat(state.world.things, thing);
        }
        if (!saw_ornament_sensor || !saw_storage_sensor || !saw_torch || guard >= 64) {
            fputs("authentic stair-wall Thing chain is incomplete or cyclic\n", stderr);
            goto done;
        }
    }
    if (!find_source_champion(&state, frame)) {
        fputs("could not admit an original C127 champion through the runtime mirror path\n", stderr);
        goto done;
    }
    /* ReDMCSB C080 handles the C05 wall target from the corridor immediately
     * east of the stair-wall cell. The shared source click zone is 112,82. */
    state.world.party.mapIndex = 0;
    state.world.party.mapX = 4;
    state.world.party.mapY = 14;
    state.world.party.direction = 3;
    memset(frame, 0, sizeof(frame));
    M11_GameView_Draw(&state, frame, kFrameW, kFrameH);
    if (M11_GameView_HandlePointerButton(&state,
            112, 82, DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) != torch) {
        fputs("native C080 wall click did not pick up the original HoC torch\n", stderr);
        goto done;
    }
    /* The mouse-hand reference has no spatial owner. Normalize its cell to
     * zero to prove F0275, not a stale pickup cell, owns wall insertion.
     * All source records/sensors remain the authentic corpus records. */
    if (!DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(&state, torch & 0x3fffu) ||
        torch_owner_count(&state, torch) != 1 ||
        M11_GameView_HandlePointerButton(&state, 112, 82,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) != THING_NONE ||
        find_wall_torch(&state) != torch || torch_owner_count(&state, torch) != 1) {
        fputs("C013 return did not restore the unique original torch to clicked wall cell 1\n", stderr);
        goto done;
    }
    M11_GameView_Draw(&state, frame, kFrameW, kFrameH);
    if (M11_GameView_HandlePointerButton(&state, 112, 82,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) != torch ||
        torch_owner_count(&state, torch) != 1) {
        fputs("C013 returned original torch cannot be recovered with a unique live owner\n", stderr);
        goto done;
    }
    puts("ok: C013 original torch returns to clicked cell 1 and is recovered with exactly one live owner");
    state.inventoryPanelActive = 1;
    state.dm1InventoryChampionOrdinal = state.world.party.activeChampionIndex + 1;
    {
        int x, y, w, h;
        if (!M11_GameView_GetV1InventorySourceSlotBoxZone(9, &x, &y, &w, &h) ||
            M11_GameView_HandlePointerButton(&state, x + w / 2,
                33 + y + h / 2, DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
            state.leaderHandObjectPresent ||
            state.world.party.champions[state.world.party.activeChampionIndex]
                .inventory[CHAMPION_SLOT_ACTION_HAND] != torch) {
            fputs("native C508 transaction did not equip the original torch\n", stderr);
            goto done;
        }
    }
    state.inventoryPanelActive = 0;
    state.dm1InventoryChampionOrdinal = 0;
    state.world.party.mapIndex = 0;
#if defined(M11_DM1_TORCH_PC34)
    /* Use the original PC34 Hall cells: (4,15) is the corridor east of the
     * stair at (3,15). Face east, then step backward onto the real stair, as
     * in the user-reported hang. This passes through the live M11 input and
     * movement pipeline with the authentic map and Thing data loaded above. */
    state.world.party.mapX = 4;
    state.world.party.mapY = 15;
    state.world.party.direction = 1;
    state.world.partyMapIndex = 0;
    if (((state.world.dungeon->tiles[0].squareData[4 *
             (int)state.world.dungeon->maps[0].height + 15] &
             DUNGEON_SQUARE_MASK_TYPE) >> 5) != DUNGEON_ELEMENT_CORRIDOR ||
        M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN) !=
            M11_GAME_INPUT_REDRAW ||
        state.world.party.mapIndex != 1 || state.world.partyMapIndex != 1 ||
        M11_GameView_GetLightLevel(&state) <= 0) {
        fprintf(stderr,
            "authentic PC34 backward step onto HoC stairs failed: map=%d partyMap=%d light=%d\n",
            state.world.party.mapIndex, state.world.partyMapIndex,
            M11_GameView_GetLightLevel(&state));
        goto done;
    }
    puts("ok: authentic PC34 backward input from the HoC corridor enters the original stair and next level");
#else
    state.world.party.mapX = 3;
    state.world.party.mapY = 15;
    if (M11_GameView_HandleInput(&state, M12_MENU_INPUT_USE_STAIRS) != M11_GAME_INPUT_REDRAW ||
        state.world.party.mapIndex != 1 || M11_GameView_GetLightLevel(&state) <= 0) {
        fprintf(stderr, "authentic stair descent did not retain torch light: map=%d light=%d\n",
            state.world.party.mapIndex, M11_GameView_GetLightLevel(&state));
        goto done;
    }
#endif
    printf("ok: authentic HoC wall torch Thing %u picked up, equipped, and carried through stairs with tick=%u light=%d palette=%d\n",
        (unsigned)torch, state.world.gameTick, M11_GameView_GetLightLevel(&state),
        M11_GameView_GetDungeonPaletteIndex(&state));
#if defined(M11_DM1_TORCH_PC34)
    if (getenv("FIRESTAFF_TEST_DM1_SOURCE_LOCAL_LIGHT_PROBE")) {
        static unsigned char baseline[640u * 400u * 4u];
        uint8_t palette[256][3];
        int width=0,height=0,changed=0,outside=0;
        const unsigned char *presented;
        state.presentationMode=M12_PRESENTATION_V22_MODERN;
        if (M11_Render_Init(640,400,M11_SCALE_2X)!=M11_RENDER_OK ||
            !dm1_viewport_3d_build_pc34_indexed_palette_for_map(
                M11_GameView_GetDungeonPaletteIndex(&state),
                &state.world.dungeon->maps[state.world.party.mapIndex],palette) ||
            M11_Render_SetIndexedPaletteRgb6(palette)!=M11_RENDER_OK ||
            !set_probe_environment("FIRESTAFF_DM1_MODERN_TAA","0") ||
            !set_probe_environment("FIRESTAFF_DM1_MODERN_SOURCE_LOCAL_LIGHT","0")) {
            fputs("FAIL: local light renderer or palette initialization\n",stderr);
            goto done;
        }
        /* Use a controlled corridor pose after the authentic torch pickup.
         * The carried torch and source light remain unchanged. */
        state.world.party.mapX=1;
        state.world.party.mapY=2;
        state.world.party.direction=3;
        state.world.party.champions[0].direction=3;
        state.world.newPartyMapIndex=state.world.party.mapIndex;
        (void)M11_GameView_AdvanceIdleTick(&state);
        M11_GameView_Draw(&state,frame,kFrameW,kFrameH);
        int admitted=M11_MainLoop_TestPresentDm1ModernScene(&state,frame);
        if (!admitted || !(presented=M11_Render_GetPresentedRGBA(&width,&height)) ||
            width!=640 || height!=400) {
            fprintf(stderr,"FAIL: local light baseline at (%d,%d) light=%d\n",
                state.world.party.mapX,state.world.party.mapY,
                M11_GameView_GetLightLevel(&state));
            goto done;
        }
        memcpy(baseline,presented,sizeof(baseline));
        if (!set_probe_environment("FIRESTAFF_DM1_MODERN_SOURCE_LOCAL_LIGHT","1") ||
            !M11_MainLoop_TestPresentDm1ModernScene(&state,frame) ||
            !(presented=M11_Render_GetPresentedRGBA(&width,&height))) {
            fputs("FAIL: local light presentation\n",stderr);
            goto done;
        }
        for(int y=0;y<400;y++)for(int x=0;x<640;x++) {
            size_t at=((size_t)y*640u+x)*4u;
            if(memcmp(baseline+at,presented+at,4u)) {
                if(x<448&&y>=66&&y<338)++changed;
                else ++outside;
            }
        }
        fprintf(stderr,"SOURCE_LOCAL_LIGHT level=%d changed=%d outside=%d\n",
            M11_GameView_GetLightLevel(&state),changed,outside);
        M11_Render_Shutdown();
        if(!changed||outside)goto done;
    }
#endif
#ifdef FIRESTAFF_HOC_TORCH_GL
    if (!verify_pc34_hoc_modern_torch(&state, frame)) goto done;
#endif
    result = 0;
done:
    M11_GameView_Shutdown(&state);
    return result;
}

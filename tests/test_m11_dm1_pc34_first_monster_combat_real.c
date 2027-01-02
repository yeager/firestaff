/* Original PC 3.4 HoC-to-first-monster action regression. */
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "dm1_pc34_physical_group_census_real.h"
#include "memory_champion_state_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_resurrection_pc34_compat.h"
#include "dm1_v1_floor_ornament_pc34_compat.h"
#include "dm1_v1_champion_panel_hud_pc34_compat.h"
#include "dm1_v1_layout_zones_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#include "asset_loader_m11.h"
#include "menu_input_m12.h"
#include "render_sdl_m11.h"
#include "main_loop_m11.h"
#include "screenshot_m11.h"
#include "dm1_modern_scene.h"
#include "dm1_modern_t447_item_probe.h"
#include "dm1_modern_t447_door_probe.h"
#include "dm1_modern_t447_wall_probe.h"
#include "dm1_v1_center_door_render_pc34_compat.h"
#ifdef FIRESTAFF_T447_GL
#include "dm1_modern_gl.h"
#include "dm1_modern_backend_registry.h"
#include <SDL3/SDL.h>
#include <stdlib.h>
static int mummyMeshGpuCalls, mummyMeshGpuSuccess, mummyMeshGpuScene;
static int mummyLuminanceGpuCalls;
static int mummyMeshGpuPresentCalls, mummyMeshGpuTemporalCalls;
static int mummy_mesh_gpu_render(void *user, const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera, uint64_t revision, Dm1ModernFrame *frame)
{
    Dm1ModernGl *gl = (Dm1ModernGl *)user;
    (void)revision;
    ++mummyMeshGpuCalls;
    for (int i = 0; i < scene->primitiveCount; ++i)
        mummyMeshGpuScene += scene->primitives[i].sourceMummyExtrusion != 0;
    if (getenv("FIRESTAFF_DM1_T447_MUMMY_MESH_FORCE_GPU_FAIL")) return 0;
    int ok = dm1_modern_gl_upload_materials(gl, scene) &&
        dm1_modern_gl_render(gl, scene, camera, frame);
    if (ok && getenv("FIRESTAFF_DM1_T447_MUMMY_MESH_REPEAT_GPU"))
        ok = dm1_modern_gl_render(gl, scene, camera, frame);
    mummyMeshGpuSuccess += ok;
    if(ok&&scene->sourceMummyLuminance)++mummyLuminanceGpuCalls;
    return ok;
}
static int mummy_mesh_gpu_present(void *user, const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera, uint8_t *rgba, int stride, float exposure,
    const Dm1ModernPostFx *post, float historyWeight, int cameraCut)
{
    Dm1ModernGl *gl = (Dm1ModernGl *)user;
    if (scene->sourceStaticHdrScale != 0.05f) return 0;
    ++mummyMeshGpuPresentCalls;
    if (historyWeight > 0.0f) ++mummyMeshGpuTemporalCalls;
    if (scene->primitiveContactShadowStrength > 0.0f && scene->primitiveCount > 0 &&
        !dm1_modern_gl_apply_contacts_hdr(gl, scene, camera)) return 0;
    dm1_modern_gl_set_motion_blur_quality(gl, post->motionBlurQuality);
    if (historyWeight > 0.0f) {
        if (!dm1_modern_gl_temporal_resolve(gl, historyWeight, cameraCut)) return 0;
    } else dm1_modern_gl_temporal_reset(gl);
    return dm1_modern_gl_present_bloom_rgba8(gl, rgba, stride, exposure,
        post->bloomStrength, post->bloomThreshold, post->motionBlurStrength,
        post->contactAoStrength, post->gaussianBloom);
}
#endif

#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

static unsigned int group_health_total(const struct DungeonGroup_Compat *group)
{
    unsigned int total = 0;
    unsigned int i;
    if (!group) return 0;
    for (i = 0; i <= group->count && i < 4u; ++i)
        total += group->health[i];
    return total;
}

static int expected_ai_state_for_group_behavior(unsigned char behavior)
{
    switch (behavior) {
        case DM1_BEHAVIOR_ATTACK: return AI_STATE_ATTACK;
        case DM1_BEHAVIOR_APPROACH: return AI_STATE_APPROACH;
        case DM1_BEHAVIOR_FLEE: return AI_STATE_FLEE;
        case DM1_BEHAVIOR_WANDER:
        default: return AI_STATE_WANDER;
    }
}

static int verify_saved_champion_hud_icons(M11_GameViewState *state)
{
    unsigned char framebuffer[320 * 200];
    const M11_AssetSlot *iconStrip;
    int slot;
    if (!state || state->world.party.championCount != CHAMPION_MAX_PARTY)
        return 0;
    iconStrip = M11_AssetLoader_Load(&state->assetLoader,
                                     DM1_GFX_CHAMPION_ICONS);
    if (!iconStrip || !iconStrip->loaded || !iconStrip->pixels ||
        iconStrip->width != DM1_CHAMPION_ICON_WIDTH * CHAMPION_MAX_PARTY ||
        iconStrip->height != DM1_CHAMPION_ICON_HEIGHT) {
        fputs("FAIL: authentic PC34 champion icon strip did not load\n", stderr);
        return 0;
    }
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(state, framebuffer, 320, 200);
    for (slot = 0; slot < CHAMPION_MAX_PARTY; ++slot) {
        const struct ChampionState_Compat *champion =
            &state->world.party.champions[slot];
        DM1_V1_LayoutZoneRectPc34 rect;
        DM1_ChampionPanel_IconBitmapModel model;
        unsigned int spritePixels = 0;
        unsigned int mismatches = 0;
        int x, y;
        if (!champion->present || champion->hp.current == 0 ||
            !dm1_v1_champion_icon_rect_pc34(slot, &rect) ||
            !DM1_ChampionPanel_BuildIconBitmapModel(
                slot, (int)champion->direction & 3,
                state->world.party.direction & 3,
                (int)state->world.magic.event71CountInvisibility, &model)) {
            fprintf(stderr,
                    "FAIL: authentic PC34 saved champion %d is not eligible for HUD icon rendering\n",
                    slot);
            return 0;
        }
        if (model.applyInvisibilityPalette || rect.w < model.width ||
            rect.h < model.height) {
            fprintf(stderr,
                    "FAIL: authentic PC34 saved champion %d has unsupported HUD comparison state\n",
                    slot);
            return 0;
        }
        for (y = 0; y < model.height; ++y) {
            for (x = 0; x < model.width; ++x) {
                const unsigned char source = iconStrip->pixels[
                    (model.sourceY + y) * iconStrip->width +
                    model.sourceX + x];
                const unsigned char expected = source == model.transparentColor
                    ? (unsigned char)model.fillColor : source;
                const unsigned char actual =
                    framebuffer[(rect.y + y) * 320 + rect.x + x];
                if (source != model.transparentColor) ++spritePixels;
                if (actual != expected) ++mismatches;
            }
        }
        if (spritePixels == 0 || mismatches != 0) {
            fprintf(stderr,
                    "FAIL: authentic PC34 saved champion %d HUD icon differs from GRAPHICS.DAT: sprite-pixels=%u mismatches=%u rect=%d,%d %dx%d\n",
                    slot, spritePixels, mismatches, rect.x, rect.y,
                    rect.w, rect.h);
            return 0;
        }
        printf("PASS: authentic PC34 saved champion %d HUD icon matches GRAPHICS.DAT (%u sprite pixels)\n",
               slot, spritePixels);
    }
    return 1;
}

typedef struct {
    uint64_t cursor;
    uint64_t dropped;
    unsigned int playerAttacks;
    unsigned int playerDamage;
    unsigned int monsterMoves;
    unsigned int monsterAttacks;
    unsigned int group169Attacks;
    unsigned int championDamage;
    unsigned int championHpLoss;
    unsigned int championHurtC20Queued;
    unsigned int championHurtC20Played;
    uint32_t championHurtC20DueTick;
    int championHurtC20Missing;
    int sequenceError;
} RuntimeEventAudit;

static int find_champion_hurt_c20(const struct GameWorld_Compat* world,
                                  int championIndex,
                                  struct TimelineEvent_Compat* found);

static void audit_champion_hurt_c20(M11_GameViewState* state,
                                    RuntimeEventAudit* audit,
                                    const unsigned short hpBefore[CHAMPION_MAX_PARTY])
{
    struct TimelineEvent_Compat event;
    if (!state || !audit || !hpBefore) return;
    if (state->world.party.champions[0].hp.current < hpBefore[0] &&
        !audit->championHurtC20Queued) {
        if (find_champion_hurt_c20(&state->world, 0, &event)) {
            audit->championHurtC20Queued = 1u;
            audit->championHurtC20DueTick = event.fireAtTick;
        } else {
            /* The live tick increments GameTime before the test wrapper
             * returns, so a correctly queued T+1 C20 may be due now or in
             * the next visible tick depending on the update boundary. */
            if (state->audioState.lastSoundIndex ==
                DM1_SND_CHAMPION_0_DAMAGED) {
                audit->championHurtC20Queued = 1u;
                audit->championHurtC20Played = 1u;
                audit->championHurtC20DueTick = state->world.gameTick;
            } else {
                audit->championHurtC20Missing = 1;
            }
        }
    }
    if (audit->championHurtC20Queued && !audit->championHurtC20Played &&
        state->world.gameTick >= audit->championHurtC20DueTick &&
        state->audioState.lastSoundIndex == DM1_SND_CHAMPION_0_DAMAGED) {
        audit->championHurtC20Played = 1u;
    }
}

static void collect_runtime_events(const struct GameWorld_Compat* world,
                                   RuntimeEventAudit* audit)
{
    DM1RuntimeEventReceipt_Compat events[DM1_RUNTIME_EVENT_RECEIPT_CAPACITY];
    uint64_t dropped = 0;
    size_t count;
    size_t i;
    if (!world || !audit) return;
    do {
        count = DM1_RuntimeEventReceiptsSince_Compat(
            world, &audit->cursor, events,
            sizeof(events) / sizeof(events[0]), &dropped);
        audit->dropped += dropped;
        for (i = 0; i < count; ++i) {
            const DM1RuntimeEventReceipt_Compat* event = &events[i];
            if (event->sequence != audit->cursor - count + i + 1u)
                audit->sequenceError = 1;
            switch (event->kind) {
            case DM1_RUNTIME_EVENT_PLAYER_ATTACK:
                ++audit->playerAttacks;
                if (event->damage > 0 && event->groupIndex == 169)
                    ++audit->playerDamage;
                break;
            case DM1_RUNTIME_EVENT_CREATURE_MOVED:
                ++audit->monsterMoves;
                break;
            case DM1_RUNTIME_EVENT_CREATURE_ATTACK:
                ++audit->monsterAttacks;
                if (event->groupIndex == 169) ++audit->group169Attacks;
                break;
            case DM1_RUNTIME_EVENT_CHAMPION_DAMAGED:
                ++audit->championDamage;
                if (event->damage > 0 && event->hpAfter < event->hpBefore)
                    ++audit->championHpLoss;
                break;
            default:
                break;
            }
        }
    } while (count == sizeof(events) / sizeof(events[0]));
}

static M11_GameInputResult audited_input(M11_GameViewState* state,
                                         M12_MenuInput input,
                                         RuntimeEventAudit* audit)
{
    unsigned short hpBefore[CHAMPION_MAX_PARTY];
    int i;
    for (i = 0; i < CHAMPION_MAX_PARTY; ++i)
        hpBefore[i] = state->world.party.champions[i].hp.current;
    M11_GameInputResult result = M11_GameView_HandleInput(state, input);
    audit_champion_hurt_c20(state, audit, hpBefore);
    collect_runtime_events(&state->world, audit);
    return result;
}

static M11_GameInputResult audited_pointer(M11_GameViewState* state,
                                          int x, int y, int buttonMask,
                                          RuntimeEventAudit* audit)
{
    unsigned short hpBefore[CHAMPION_MAX_PARTY];
    int i;
    for (i = 0; i < CHAMPION_MAX_PARTY; ++i)
        hpBefore[i] = state->world.party.champions[i].hp.current;
    M11_GameInputResult result = M11_GameView_HandlePointerButton(
        state, x, y, buttonMask);
    audit_champion_hurt_c20(state, audit, hpBefore);
    collect_runtime_events(&state->world, audit);
    return result;
}

static void audited_idle_tick(M11_GameViewState* state,
                              RuntimeEventAudit* audit)
{
    unsigned short hpBefore[CHAMPION_MAX_PARTY];
    int i;
    for (i = 0; i < CHAMPION_MAX_PARTY; ++i)
        hpBefore[i] = state->world.party.champions[i].hp.current;
    (void)M11_GameView_AdvanceIdleTick(state);
    audit_champion_hurt_c20(state, audit, hpBefore);
    collect_runtime_events(&state->world, audit);
}

static int find_champion_hurt_c20(const struct GameWorld_Compat* world,
                                  int championIndex,
                                  struct TimelineEvent_Compat* found)
{
    const int nativeIndex = 9 + championIndex;
    int priority = -1;
    const int semantic = DM1_AtariSoundReceipt(nativeIndex, &priority);
    int i;
    if (!world || championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY ||
        semantic < 0 || priority < 0) return 0;
    for (i = 0; i < world->timeline.count; ++i) {
        const struct TimelineEvent_Compat* event = &world->timeline.events[i];
        if (event->kind == TIMELINE_EVENT_PLAY_SOUND &&
            event->aux0 == semantic && event->aux1 == nativeIndex &&
            event->aux2 == DM1_EVENT_PLAY_SOUND &&
            event->aux3 == DM1_ATARI_C20_RECEIPT &&
            event->aux4 == priority && event->mapIndex == world->partyMapIndex &&
            event->mapX == world->party.mapX && event->mapY == world->party.mapY &&
            (event->fireAtTick == world->gameTick ||
             event->fireAtTick == world->gameTick + 1u)) {
            if (found) *found = *event;
            return 1;
        }
    }
    return 0;
}

static int verify_hoc_plate_changes_indexed_view(M11_GameViewState* state,
                                                  int relativeForward,
                                                  int partyX,
                                                  int expectedGraphicIndex)
{
    unsigned char framebuffer[320 * 200];
    unsigned char rendered[320 * 200];
    uint8_t palette[256][3];
    struct DungeonThings_Compat* things;
    unsigned short sensorThing;
    struct DungeonSensor_Compat* plateSensor = NULL;
    DM1_FloorOrnamentRenderPlanPc34 plan = {0};
    unsigned char savedOrdinal;
    int safety = 0;
    int mapX = -1, mapY = -1;
    int ordinal;
    int globalOrnamentIndex;
    if (!state || state->world.party.mapIndex != 0 ||
        state->world.party.mapX != partyX || state->world.party.mapY != 9 ||
        state->world.party.direction != 3) {
        if (state) {
            fprintf(stderr, "plate view pose map=%d party=(%d,%d,d%d)\n",
                    state->world.party.mapIndex, state->world.party.mapX,
                    state->world.party.mapY, state->world.party.direction);
        }
        return 0;
    }
    /* Probe the exact authentic plate square through normal viewport geometry. */
    if (!M11_GameView_ProbeViewportCellClass(state, relativeForward, 0,
            &mapX, &mapY, NULL, NULL, NULL, NULL, NULL) ||
        mapX != 6 || mapY != 9) {
        fprintf(stderr, "plate target probe at D%d=(%d,%d)\n",
                relativeForward, mapX, mapY);
        return 0;
    }
    ordinal = M11_GameView_GetFloorOrnamentOrdinal(
        state, relativeForward, 0);
    if (ordinal <= 0 || ordinal > 16) {
        fprintf(stderr, "plate target has invalid floor ornament ordinal: %d\n",
                ordinal);
        return 0;
    }
    globalOrnamentIndex = state->floorOrnamentIndices[0][ordinal - 1];
    if (globalOrnamentIndex != 1 ||
        !dm1_v1_floor_ornament_render_plan_pc34(
            relativeForward, 0, globalOrnamentIndex, &plan) ||
        plan.blit.graphicIndex != expectedGraphicIndex) {
        fprintf(stderr,
                "HoC plate selected unexpected material at D%dC (ordinal=%d global=%d graphic=%d expected=%d)\n",
                relativeForward, ordinal, globalOrnamentIndex,
                plan.blit.graphicIndex, expectedGraphicIndex);
        return 0;
    }
    {
        /* PC34 F0108 places the whole native bitmap by its C1502 zone; the
         * fixed G0206 rectangle above is the older MEDIA009 path. */
        const M11_AssetSlot* art = M11_AssetLoader_Load(
            &state->assetLoader, (unsigned int)expectedGraphicIndex);
        if (!art || !art->loaded ||
            !dm1_v1_floor_ornament_native_plan_pc34(
                relativeForward, 0, globalOrnamentIndex,
                art->width, art->height, 0, &plan)) {
            fputs("HoC plate native source zone unavailable\n", stderr);
            return 0;
        }
    }
    things = state->world.things;
    if (!things || !things->sensors) {
        fputs("plate sensor table missing\n", stderr);
        return 0;
    }
    sensorThing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        state->world.dungeon, things, 0, mapX, mapY);
    while (sensorThing != THING_ENDOFLIST && sensorThing != THING_NONE &&
           safety++ < 64) {
        if (THING_GET_TYPE(sensorThing) == THING_TYPE_SENSOR) {
            int index = THING_GET_INDEX(sensorThing);
            if (index >= 0 && index < things->sensorCount) {
                plateSensor = &things->sensors[index];
                break;
            }
        }
        sensorThing = F0512_DUNGEON_GetThingNext_Compat(things, sensorThing);
    }
    if (!plateSensor || plateSensor->ornamentOrdinal != ordinal) {
        fprintf(stderr,
                "plate sensor missing or ordinal mismatch (sensor=%d ordinal=%d)\n",
                plateSensor ? (int)plateSensor->ornamentOrdinal : -1, ordinal);
        return 0;
    }
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(state, framebuffer, 320, 200);
    memcpy(rendered, framebuffer, sizeof(rendered));
    /* Re-render the authentic world with only this sensor's ornament
     * suppressed to recover the original floor pixels beneath the plate. */
    savedOrdinal = plateSensor->ornamentOrdinal;
    plateSensor->ornamentOrdinal = 0;
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(state, framebuffer, 320, 200);
    plateSensor->ornamentOrdinal = savedOrdinal;
    {
        int x, y;
        unsigned int changed = 0;
        unsigned int outsideZone = 0;
        unsigned int lowContrast = 0;
        unsigned int minRgbDelta = 766u;
        int zoneLeft = plan.blit.dstX;
        int zoneRight = zoneLeft + plan.blit.width;
        int zoneTop = 33 + plan.blit.dstY;
        int zoneBottom = zoneTop + plan.blit.height;
        /* Ignore index-only changes that collapse to the same color. Every
         * source-zone pixel must differ visibly from the authentic PC34
         * palette-mapped floor with the sensor ornament suppressed. */
        if (!M11_Render_CopyIndexedPaletteRgb8(palette)) {
            fputs("PC34 indexed presentation palette is unavailable\n", stderr);
            return 0;
        }
        for (y = 33; y < 169; ++y) for (x = 0; x < 224; ++x) {
            size_t at = (size_t)y * 320u + (size_t)x;
            if (rendered[at] != framebuffer[at]) {
                unsigned int rgbDelta = 0;
                int channel;
                ++changed;
                if (x < zoneLeft || x >= zoneRight ||
                    y < zoneTop || y >= zoneBottom) {
                    ++outsideZone;
                }
                for (channel = 0; channel < 3; ++channel) {
                    int a = palette[rendered[at]][channel];
                    int b = palette[framebuffer[at]][channel];
                    rgbDelta += (unsigned int)(a > b ? a - b : b - a);
                }
                if (rgbDelta < minRgbDelta) minRgbDelta = rgbDelta;
                if (rgbDelta < 60u) ++lowContrast;
            }
        }
        if (changed == 0u || outsideZone != 0u || lowContrast != 0u) {
            fprintf(stderr,
                    "HoC plate RGB contribution invalid at D%dC: pixels=%u outside-zone=%u low-contrast=%u min-RGB-L1=%u\n",
                    relativeForward, changed, outsideZone, lowContrast,
                    minRgbDelta);
            return 0;
        }
        printf("PASS: authentic PC34 HoC pressure plate (6,9) selects GRAPHICS.DAT %04d and changes %u in-zone pixels at D%dC from (%d,9), minimum RGB-L1 contrast=%u\n",
               expectedGraphicIndex, changed, relativeForward, partyX,
               minRgbDelta);
    }
    return 1;
}

/* Fixture-only source-color pass after the Modern tone mapper. */
static unsigned int overlay_public_mummy_source_color(
    unsigned char* viewport, const unsigned char* sprite)
{
    enum { W = 448, SW = 64, SH = 82 };
    unsigned int written = 0;
    int sx, sy, dx, dy;
    for (sy = 0; sy < SH; ++sy) for (sx = 0; sx < SW; ++sx) {
        const unsigned char* source = sprite + ((size_t)sy * SW + sx) * 4u;
        if (!source[3]) continue;
        for (dy = 0; dy < 2; ++dy) for (dx = 0; dx < 2; ++dx) {
            unsigned char* target = viewport +
                ((size_t)((62 - 33 + sy) * 2 + dy) * W +
                 (size_t)((80 + sx) * 2 + dx)) * 4u;
            memcpy(target, source, 3u);
            target[3] = 255u;
            ++written;
        }
    }
    return written;
}

#ifdef FIRESTAFF_T447_GL
static int verify_t447_frame_gpu(const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera, const Dm1ModernFrame *cpu, int strict,
    const uint8_t *sourceOwnership)
{
    enum { W = 448, H = 272, N = W * H };
    Dm1ModernGl gl = {0};
    Dm1ModernFrame frame = {0};
    uint8_t *cpuLdr = NULL, *gpuLdr = NULL;
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    unsigned mismatches = 0, normalMismatch = 0, counts[4] = {0};
    double hdrError = 0.0;
    unsigned long long ldrError = 0;
    unsigned nonfinite = 0;
    unsigned sourceClassMismatch = 0;
    unsigned meshDepthChanged = 0, meshNormalChanged = 0;
    clock_t start;
    int ok = 0;
    int stage = 0;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
            SDL_GL_CONTEXT_PROFILE_CORE)) goto done;
    stage = 1;
    window = SDL_CreateWindow("T447 source frame fixture", W, H,
        SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(context = SDL_GL_CreateContext(window)) ||
        !dm1_modern_gl_create(&gl, W, H)) goto done;
    stage = 2;
    frame.width = W; frame.height = H;
    frame.hdrRgb = calloc((size_t)N * 3u, sizeof(float));
    frame.depth = calloc(N, sizeof(float));
    frame.normalXyz = calloc((size_t)N * 3u, sizeof(float));
    frame.velocityXy = calloc((size_t)N * 2u, sizeof(float));
    frame.materialId = calloc(N, sizeof(uint16_t));
    if (!frame.hdrRgb || !frame.depth || !frame.normalXyz ||
        !frame.velocityXy || !frame.materialId) goto done;
    stage = 21;
    if (!dm1_modern_gl_upload_materials(&gl, scene)) goto done;
    stage = 22;
    if (!dm1_modern_gl_render(&gl, scene, camera, &frame)) goto done;
    stage = 3;
    unsigned shirtPixels = strict == 2 && scene->primitives[1].sprite.width == 64 ?
                           638u * 4u : 441u * 4u;
    if(strict==2&&getenv("FIRESTAFF_DM1_PUBLIC_PROJECTILE_MOTION_GPU_PROBE")){
        unsigned pixels=0,wrong=0;
        for(int i=0;i<N;i++)if(frame.materialId[i]==15u){
            pixels++;
            wrong+=fabsf(frame.velocityXy[i*2u]-20.0f)>0.03f||
                   fabsf(frame.velocityXy[i*2u+1u])>0.03f;
        }
        printf("PUBLIC_PROJECTILE_MOTION_GL pixels=%u wrong=%u\n",pixels,wrong);
        if(pixels!=shirtPixels||wrong)goto done;
    }
    for (int i = 0; i < N; ++i) {
        uint16_t id = frame.materialId[i];
        uint16_t expected = cpu->materialId[i];
        int cpuWall = fabsf(cpu->normalXyz[i * 3 + 1]) < 0.5f;
        int gpuWall = fabsf(frame.normalXyz[i * 3 + 1]) < 0.5f;
        normalMismatch += cpuWall != gpuWall;
        if (id == 15) ++counts[0];
        if (id == 14) ++counts[1];
        if (id == 13) ++counts[2];
        if (id == 6) ++counts[3];
        if (scene->primitiveCount > 0 &&
            scene->primitives[0].sourceMummyExtrusion && id == 6) {
            meshDepthChanged += fabsf(frame.depth[i] - cpu->depth[i]) > 0.001f;
            meshNormalChanged += fabsf(frame.normalXyz[i * 3] -
                cpu->normalXyz[i * 3]) > 0.05f ||
                fabsf(frame.normalXyz[i * 3 + 2] -
                    cpu->normalXyz[i * 3 + 2]) > 0.05f;
        }
        if ((id == 15 || id == 14 || id == 13 || id == 6 ||
             expected == 15 || expected == 14 ||
             expected == 13 || expected == 6) && id != expected)
            ++mismatches;
        if (scene->sourceSurfaceOwner) {
            unsigned owner = scene->sourceSurfaceOwner[
                (size_t)(i / W / 2) * scene->sourceSurfaceOwnerStride +
                (size_t)(i % W / 2)];
            if (owner && expected != 2u && expected != 6u &&
                expected != 13u && expected != 14u && expected != 15u)
                sourceClassMismatch += id != (owner == 1u ? 0u :
                    owner == 2u ? 1u : 7u);
        }
        for (int channel = 0; channel < 3; ++channel) {
            float gpu = frame.hdrRgb[i * 3 + channel];
            float reference = cpu->hdrRgb[i * 3 + channel];
            if (!isfinite(gpu) || !isfinite(reference)) ++nonfinite;
            else hdrError += fabs((double)gpu - reference);
        }
    }
    if (sourceOwnership) {
        unsigned projectedMismatch = 0;
        if (!dm1_modern_scene_apply_source_static_ownership(
                &frame, sourceOwnership, 224u)) goto done;
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
            size_t at = (size_t)y * W + (size_t)x;
            uint8_t owner = sourceOwnership[(size_t)(y / 2) * 224u +
                                            (size_t)x / 2u];
            float expected = owner == 2 ? 1.0f : owner == 3 ? -1.0f : 0.0f;
            if (owner)
                projectedMismatch += frame.normalXyz[at * 3u + 1u] != expected;
        }
        printf("Modern GL same-frame source ownership normal mismatch=%u\n",
               projectedMismatch);
        if (projectedMismatch) goto done;
    }
    if (scene->sourceSurfaceOwner)
        printf("Modern GL source class mismatch=%u\n",
               sourceClassMismatch);
    if (sourceClassMismatch) goto done;
    cpuLdr = malloc((size_t)N * 4u);
    gpuLdr = malloc((size_t)N * 4u);
    if (!cpuLdr || !gpuLdr ||
        !dm1_modern_tonemap_rgba8(cpu, cpuLdr, W * 4, 1.0f) ||
        !dm1_modern_tonemap_rgba8(&frame, gpuLdr, W * 4, 1.0f)) goto done;
    for (int i = 0; i < N; ++i)
        for (int channel = 0; channel < 3; ++channel)
            ldrError += (unsigned)abs((int)cpuLdr[i * 4 + channel] -
                (int)gpuLdr[i * 4 + channel]);
    start = clock();
    for (int i = 0; i < 20; ++i)
        if (!dm1_modern_gl_render(&gl, scene, camera, &frame)) goto done;
    printf("Modern GL %s masks frame=%u button=%u item=%u "
           "mummy=%u mismatch=%u wall_normal_mismatch=%u "
           "hdr_MAE=%.4f ldr_MAE=%.3f nonfinite=%u "
           "warm_render_readback_ms=%.3f\n",
           strict ? "isolated" : "full-grid", counts[0], counts[1],
           counts[2], counts[3], mismatches, normalMismatch,
           hdrError / (N * 3.0),
           (double)ldrError / (N * 3.0), nonfinite,
           1000.0 * (double)(clock() - start) / (CLOCKS_PER_SEC * 20.0));
    if (scene->primitiveCount > 0 &&
        scene->primitives[0].sourceMummyExtrusion)
        printf("T447 Mummy mesh depth_changed=%u normal_changed=%u\n",
               meshDepthChanged, meshNormalChanged);
    ok = !nonfinite && (strict != 2 || (counts[0] == shirtPixels &&
        counts[1] == 240u && counts[2] == 0u &&
        counts[3] == 1880u * 4u && !mismatches)) &&
        (strict != 1 || (counts[0] == 4916u * 4u && counts[1] == 240u &&
        counts[2] == 16u && counts[3] == 1880u * 4u && !mismatches)) &&
        (strict != 3 || (counts[3] == 1880u * 4u && !mismatches)) &&
        (!scene->primitiveCount || !scene->primitives[0].sourceMummyExtrusion ||
         fabsf(camera->yawRadians - 1.570796327f) < 0.1f ||
         (meshDepthChanged && meshNormalChanged));
done:
    if (!ok) fprintf(stderr, "Modern GL diagnostic stage=%d: %s\n",
                     stage, SDL_GetError());
    dm1_modern_gl_destroy(&gl);
    free(frame.hdrRgb); free(frame.depth); free(frame.normalXyz);
    free(frame.velocityXy); free(frame.materialId);
    free(cpuLdr); free(gpuLdr);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    /* GameView still owns SDL audio; its shutdown must run before SDL_Quit. */
    return ok;
}
#endif

static int verify_retreat_mummy_mesh(const M11_GameViewState *state,
    const M11_Dm1CreatureHostPresentationReceipt *receipt,
    const uint8_t *sprite, unsigned width, unsigned height)
{
#ifdef FIRESTAFF_T447_GL
    enum { W = 448, H = 272, N = W * H };
    Dm1ModernScene *scene = malloc(sizeof(*scene));
    Dm1ModernFrame frame = {0};
    Dm1ModernPrimitive primitive;
    Dm1ModernCamera camera = {0};
    Dm1ModernTexture texture = {sprite, (int)width, (int)height, (int)width * 4};
    int facing = -1, ok = 0;
    if (!scene || !state || !receipt || !sprite || width != 64u ||
        height != 82u || receipt->destinationX != 47 ||
        receipt->destinationY != 62) goto done;
    for (int i = 0; i < state->world.creatureAICount; ++i)
        if (state->world.creatureAI[i].reserved0 == 169)
            facing = state->world.pc34ActiveGroupDirections[i] & 3;
    if (facing != 0) goto done;
    dm1_modern_scene_init(scene);
    for (int z = 0; z < DM1_MODERN_GRID_SIZE; ++z)
        for (int x = 0; x < DM1_MODERN_GRID_SIZE; ++x) {
            int solid = 0;
            if (getenv("FIRESTAFF_DM1_T448_PHYSICAL_WALL_DIAGNOSTIC") &&
                x < state->world.dungeon->maps[state->world.party.mapIndex].width &&
                z < state->world.dungeon->maps[state->world.party.mapIndex].height) {
                const struct DungeonMapDesc_Compat *map =
                    &state->world.dungeon->maps[state->world.party.mapIndex];
                unsigned char square = state->world.dungeon->tiles[
                    state->world.party.mapIndex].squareData[x * map->height + z];
                solid = ((square & DUNGEON_SQUARE_MASK_TYPE) >> 5) ==
                    DUNGEON_ELEMENT_WALL;
            }
            if (!dm1_modern_scene_set_cell(scene, x, z, solid, 0u)) goto done;
            scene->sourceClass[z][x] = solid ? 0u : 1u;
        }
    for (int c = 0; c < 3; ++c) scene->materials[6].baseColor[c] = 1.0f;
    camera.x = camera.previousX = 5.5f;
    camera.z = camera.previousZ = 0.5f;
    camera.yawRadians = camera.previousYawRadians = 1.570796327f;
    camera.fieldOfViewRadians = 1.10f;
    if (!dm1_modern_source_creature_from_pc34_rect(&camera, 1.0f,
            receipt->destinationX, receipt->destinationY,
            (int)width, (int)height, 10u, &texture, &primitive)) goto done;
    primitive.sourceMummyExtrusion = 1u;
    primitive.sourceMummyFacing = (uint8_t)facing;
    primitive.sourceMaskX = (int16_t)receipt->destinationX;
    primitive.sourceMaskY = (int16_t)receipt->destinationY;
    if (!dm1_modern_scene_add_primitive(scene, &primitive)) goto done;
    frame.width = W; frame.height = H;
    frame.hdrRgb = calloc((size_t)N * 3u, sizeof(float));
    frame.depth = calloc(N, sizeof(float));
    frame.normalXyz = calloc((size_t)N * 3u, sizeof(float));
    frame.velocityXy = calloc((size_t)N * 2u, sizeof(float));
    frame.materialId = calloc(N, sizeof(uint16_t));
    if (!frame.hdrRgb || !frame.depth || !frame.normalXyz ||
        !frame.velocityXy || !frame.materialId ||
        !dm1_modern_scene_render(scene, &camera, &frame)) goto done;
    if (getenv("FIRESTAFF_DM1_T448_PHYSICAL_WALL_DIAGNOSTIC")) {
        unsigned wall = 0, mummy = 0, other = 0;
        for (unsigned sy = 0; sy < height; ++sy)
            for (unsigned sx = 0; sx < width; ++sx) {
                if (!sprite[((size_t)sy * width + sx) * 4u + 3u]) continue;
                size_t at = ((size_t)(receipt->destinationY - 33 + (int)sy) *
                    2u) * W + (size_t)(receipt->destinationX + (int)sx) * 2u;
                if (frame.materialId[at] == 0u) ++wall;
                else if (frame.materialId[at] == 6u) ++mummy;
                else ++other;
            }
        printf("T448_PHYSICAL_WALL wall=%u mummy=%u other=%u\n",
            wall, mummy, other);
        ok = wall == 1880u && verify_t447_frame_gpu(
            scene, &camera, &frame, 0, NULL);
        goto done;
    }
    ok = verify_t447_frame_gpu(scene, &camera, &frame, 3, NULL);
    printf("PUBLIC_MUMMY_RETREAT_MESH facing=%d rect=(%d,%d,%u,%u) exact=%d\n",
           facing, receipt->destinationX, receipt->destinationY,
           width, height, ok);
done:
    free(frame.hdrRgb); free(frame.depth); free(frame.normalXyz);
    free(frame.velocityXy); free(frame.materialId); free(scene);
    return ok;
#else
    (void)state; (void)receipt; (void)sprite; (void)width; (void)height;
    return 0;
#endif
}

#ifdef FIRESTAFF_T447_GL
static int verify_t448_host_trial(M11_GameViewState *state,
    const unsigned char *indexed)
{
    enum { W = 640, H = 400, VW = 448, VH = 272, N = W * H };
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    Dm1ModernGl gl = {0};
    unsigned char *classic = calloc((size_t)N, 4u);
    unsigned char *gpu = calloc((size_t)N, 4u);
    unsigned char *cpu = calloc((size_t)N, 4u);
    unsigned char *failed = calloc((size_t)N, 4u);
    uint16_t *gpuIds = calloc((size_t)VW * VH, sizeof(uint16_t));
    uint16_t *cpuIds = calloc((size_t)VW * VH, sizeof(uint16_t));
    const unsigned char *presented;
    unsigned gpuCalls = 0, gpuSuccess = 0, gpuMesh = 0;
    unsigned hudChanged = 0, objectMismatch = 0, materialMismatch = 0;
    unsigned long long gpuCpuError = 0, sourceError = 0;
    int darkStatic = getenv("FIRESTAFF_DM1_MODERN_SOURCE_DARK_STATIC") &&
        strcmp(getenv("FIRESTAFF_DM1_MODERN_SOURCE_DARK_STATIC"), "1") == 0;
    int width = 0, height = 0, ok = 0, stage = 0;
    if (!classic || !gpu || !cpu || !failed || !gpuIds || !cpuIds ||
        !M11_Render_ExpandEpxIndexedRGBA(indexed, 320, 200,
            classic, W * 4)) goto done;
    if (!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
            SDL_GL_CONTEXT_PROFILE_CORE)) goto done;
    window = SDL_CreateWindow("T448 host GPU trial", VW, VH,
        SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(context = SDL_GL_CreateContext(window)) ||
        !dm1_modern_gl_create(&gl, VW, VH)) goto done;
    stage = 1;
    setenv("FIRESTAFF_DM1_MODERN_TAA", "0", 1);
    setenv("FIRESTAFF_DM1_MODERN_EXPOSURE", "0", 1);
    setenv("FIRESTAFF_DM1_MODERN_GPU_PRESENT", darkStatic ? "1" : "0", 1);
    mummyMeshGpuCalls = mummyMeshGpuSuccess = mummyMeshGpuScene = 0;
    mummyMeshGpuPresentCalls = 0;
    if (darkStatic) dm1_modern_backend_register_present(mummy_mesh_gpu_present, &gl);
    dm1_modern_backend_register(mummy_mesh_gpu_render, &gl);
    if (!M11_MainLoop_TestPresentDm1ModernScene(state, indexed) ||
        !(presented = M11_Render_GetPresentedRGBA(&width, &height)) ||
        width != W || height != H ||
        !M11_MainLoop_TestCopyDm1ModernMaterialIds(gpuIds,
            (size_t)VW * VH)) goto done;
    stage = 2;
    memcpy(gpu, presented, (size_t)N * 4u);
    gpuCalls = (unsigned)mummyMeshGpuCalls;
    gpuSuccess = (unsigned)mummyMeshGpuSuccess;
    gpuMesh = (unsigned)mummyMeshGpuScene;
    dm1_modern_backend_register_present(NULL, NULL);
    dm1_modern_backend_register(NULL, NULL);
    if (!M11_MainLoop_TestPresentDm1ModernScene(state, indexed) ||
        !(presented = M11_Render_GetPresentedRGBA(&width, &height)) ||
        width != W || height != H ||
        !M11_MainLoop_TestCopyDm1ModernMaterialIds(cpuIds,
            (size_t)VW * VH)) goto done;
    stage = 3;
    memcpy(cpu, presented, (size_t)N * 4u);
    dm1_modern_backend_register(mummy_mesh_gpu_render, &gl);
    setenv("FIRESTAFF_DM1_T447_MUMMY_MESH_FORCE_GPU_FAIL", "1", 1);
    int failurePresented = M11_MainLoop_TestPresentDm1ModernScene(state, indexed);
    unsetenv("FIRESTAFF_DM1_T447_MUMMY_MESH_FORCE_GPU_FAIL");
    if (!failurePresented ||
        !(presented = M11_Render_GetPresentedRGBA(&width, &height)) ||
        width != W || height != H) goto done;
    stage = 4;
    memcpy(failed, presented, (size_t)N * 4u);
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        size_t at = ((size_t)y * W + (size_t)x) * 4u;
        if (x >= VW || y < 66 || y >= 66 + VH) {
            hudChanged += memcmp(gpu + at, classic + at, 4u) != 0;
            hudChanged += memcmp(cpu + at, classic + at, 4u) != 0;
        } else for (int c = 0; c < 3; ++c) {
            gpuCpuError += (unsigned)abs((int)gpu[at + c] - cpu[at + c]);
            sourceError += (unsigned)abs((int)cpu[at + c] - classic[at + c]);
        }
    }
    for (int i = 0; i < VW * VH; ++i) {
        materialMismatch += gpuIds[i] != cpuIds[i];
        objectMismatch += (gpuIds[i] == 6u) != (cpuIds[i] == 6u);
    }
    printf("T448_HOST_TRIAL gpu=%u/%u mesh=%u hud=%u material=%u "
           "object=%u cpu_gpu_MAE=%.3f source_cpu_MAE=%.3f "
           "forced_cpu_exact=%d\n", gpuSuccess, gpuCalls, gpuMesh,
           hudChanged, materialMismatch, objectMismatch,
           (double)gpuCpuError / (VW * VH * 3u),
           (double)sourceError / (VW * VH * 3u),
           memcmp(failed, cpu, (size_t)N * 4u) == 0);
    ok = gpuCalls && gpuSuccess && gpuMesh && !hudChanged &&
        !materialMismatch && !objectMismatch &&
        gpuCpuError < (unsigned long long)VW * VH * 3u &&
        memcmp(failed, cpu, (size_t)N * 4u) == 0;
    if (getenv("FIRESTAFF_DM1_MODERN_SOURCE_DARK_STATIC") &&
        strcmp(getenv("FIRESTAFF_DM1_MODERN_SOURCE_DARK_STATIC"), "1") == 0)
        ok = ok && mummyMeshGpuPresentCalls == 1 &&
            sourceError < (unsigned long long)VW * VH * 3u * 11u;
done:
    if (!ok) fprintf(stderr, "T448 host trial stage=%d SDL=%s\n",
                     stage, SDL_GetError());
    dm1_modern_backend_register_present(NULL, NULL);
    dm1_modern_backend_register(NULL, NULL);
    unsetenv("FIRESTAFF_DM1_T447_MUMMY_MESH_FORCE_GPU_FAIL");
    dm1_modern_gl_destroy(&gl);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    free(classic); free(gpu); free(cpu); free(failed);
    free(gpuIds); free(cpuIds);
    return ok;
}
#endif

static int probe_t447_uncovered_item_graphics(M11_GameViewState *state,
    const int *x, const int *y, unsigned count)
{
    uint8_t *variant[2] = {malloc(320u * 200u), malloc(320u * 200u)};
    uint8_t *base = malloc(320u * 200u);
    uint8_t *restored = malloc(320u * 200u);
    static const unsigned graphics[2] = {526u, 527u};
    int ok = 0;
    if (!variant[0] || !variant[1] || !base || !restored || count != 7u)
        goto done;
    M11_GameView_Draw(state, base, 320, 200);
    for (unsigned which = 0; which < 2; ++which) {
        unsigned graphic = graphics[which];
        const M11_AssetSlot *slot = M11_AssetLoader_Load(
            &state->assetLoader, graphic);
        uint8_t *original;
        size_t bytes;
        unsigned changed = 0;
        if (!slot || !slot->pixels || !slot->width || !slot->height ||
            slot->width > 1024u || slot->height > 1024u) goto done;
        bytes = (size_t)slot->width * slot->height;
        original = malloc(bytes);
        if (!original) goto done;
        memcpy(original, slot->pixels, bytes);
        for (int pass = 0; pass < 2; ++pass) {
            for (size_t i = 0; i < bytes; ++i)
                slot->pixels[i] = original[i] == 10u ? 10u :
                    (pass ? 15u : 0u);
            M11_GameView_Draw(state, variant[pass], 320, 200);
        }
        for (unsigned i = 0; i < count; ++i)
            changed += variant[0][y[i] * 320 + x[i]] !=
                       variant[1][y[i] * 320 + x[i]];
        memcpy(slot->pixels, original, bytes);
        free(original);
        printf("T447 uncovered item graphic G%u owns %u/%u\n",
               graphic, changed, count);
        if (changed != (which == 0 ? 1u : 6u)) goto done;
    }
    M11_GameView_Draw(state, restored, 320, 200);
    ok = memcmp(base, restored, 320u * 200u) == 0;
done:
    free(variant[0]); free(variant[1]);
    free(base); free(restored);
    return ok;
}

typedef struct StaticWallSilhouette {
    unsigned tp, fp, fn;
} StaticWallSilhouette;

/* Test-only source silhouette: keep the ray depth and source Thing owners,
 * but classify source-owned background pixels in image space. ReDMCSB
 * DUNVIEW.C F0098/F0128 draws floor, ceiling, and fixed wall bitmaps in
 * source order; this is a projection experiment, not a live asset path. */
static int trial_source_static_silhouette(Dm1ModernFrame *frame,
    const uint8_t *wall, const uint8_t *floor, const uint8_t *ceiling,
    const uint16_t *objectOwners, unsigned *outClassified,
    unsigned *outMismatch, unsigned *outDepthChanged,
    unsigned *outObjectChanged)
{
    enum { W = 448, H = 272 };
    unsigned classified = 0, mismatch = 0, depthChanged = 0, objectChanged = 0;
    if (!frame || !wall || !floor || !ceiling || !outClassified ||
        !outMismatch || !outDepthChanged || !outObjectChanged) return 0;
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        size_t at = (size_t)y * W + x;
        size_t sourceAt = (size_t)(y / 2 + 33) * 320u + (size_t)x / 2u;
        float depth = frame->depth[at];
        uint16_t material = frame->materialId[at];
        int owner = objectOwners && (objectOwners[at] == 6 ||
            objectOwners[at] == 13 || objectOwners[at] == 14 ||
            objectOwners[at] == 15);
        int categories = !!wall[sourceAt] + !!floor[sourceAt] +
            !!ceiling[sourceAt];
        if (categories > 1) return 0;
        if (!owner && categories == 1) {
            float expected = floor[sourceAt] ? 1.0f :
                ceiling[sourceAt] ? -1.0f : 0.0f;
            frame->normalXyz[at * 3u + 1u] =
                expected;
            ++classified;
            mismatch += frame->normalXyz[at * 3u + 1u] != expected;
        }
        depthChanged += frame->depth[at] != depth;
        objectChanged += owner && frame->materialId[at] != material;
    }
    *outClassified = classified;
    *outMismatch = mismatch;
    *outDepthChanged = depthChanged;
    *outObjectChanged = objectChanged;
    return 1;
}

static int measure_wall_fov(const char *pose, Dm1ModernScene *scene,
    const Dm1ModernCamera *camera, Dm1ModernFrame *frame,
    const uint8_t *sourceWall, const uint16_t *ignoreOwners, float fov,
    StaticWallSilhouette *out)
{
    enum { W = 448, H = 272 };
    unsigned tp = 0, fp = 0, fn = 0;
    Dm1ModernCamera trial = *camera;
    trial.fieldOfViewRadians = fov;
    if (!dm1_modern_scene_render(scene, &trial, frame)) return 0;
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        size_t at = (size_t)y * W + x;
        int source = sourceWall[((y / 2) + 33) * 320 + x / 2] != 0;
        int modern = fabsf(frame->normalXyz[at * 3u + 1u]) < 0.5f &&
            frame->depth[at] > 0.0f;
        if (ignoreOwners && (ignoreOwners[at] == 6 ||
            ignoreOwners[at] == 13 || ignoreOwners[at] == 14 ||
            ignoreOwners[at] == 15)) continue;
        if (source && modern) ++tp;
        else if (modern) ++fp;
        else if (source) ++fn;
    }
    printf("STATIC_FOV pose=%s fov=%.2f wall_tp=%u fp=%u fn=%u IoU=%.4f\n",
           pose, fov, tp, fp, fn, (double)tp / (double)(tp + fp + fn));
    if (out) *out = (StaticWallSilhouette){tp, fp, fn};
    return 1;
}

static int verify_source_surface_shading(const char *pose,
    Dm1ModernScene *scene, const Dm1ModernCamera *camera,
    Dm1ModernFrame *frame, const uint8_t owner[224u * 136u])
{
    enum { W = 448, H = 272, N = W * H };
    float *depth = malloc((size_t)N * sizeof(float));
    uint16_t *ids = malloc((size_t)N * sizeof(uint16_t));
    unsigned classMismatch = 0, depthChanged = 0, objectChanged = 0;
    int ok = 0;
    if (!depth || !ids || !owner) goto done;
    memcpy(depth, frame->depth, (size_t)N * sizeof(float));
    memcpy(ids, frame->materialId, (size_t)N * sizeof(uint16_t));
    scene->sourceSurfaceOwner = owner;
    scene->sourceSurfaceOwnerStride = 224u;
    if (!dm1_modern_scene_render(scene, camera, frame)) goto done;
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        size_t at = (size_t)y * W + (size_t)x;
        unsigned source = owner[(size_t)(y / 2) * 224u + (size_t)(x / 2)];
        unsigned expected = source == 1u ? 0u : source == 2u ? 1u : 7u;
        depthChanged += depth[at] != frame->depth[at];
        if (ids[at] == 6u || ids[at] == 13u || ids[at] == 14u ||
            ids[at] == 15u) objectChanged += ids[at] != frame->materialId[at];
        else if (source && ids[at] <= 1u)
            classMismatch += frame->materialId[at] != expected;
    }
    printf("SOURCE_SURFACE pose=%s class_mismatch=%u depth_changed=%u "
           "object_changed=%u\n", pose, classMismatch, depthChanged,
           objectChanged);
    if (classMismatch || depthChanged || objectChanged) goto done;
#ifdef FIRESTAFF_T447_GL
    if (!verify_t447_frame_gpu(scene, camera, frame, 0, NULL)) goto done;
#endif
    ok = 1;
done:
    scene->sourceSurfaceOwner = NULL;
    scene->sourceSurfaceOwnerStride = 0;
    free(depth); free(ids);
    return ok;
}

static int measure_entrance_surface_color(const char *pose,
    M11_GameViewState *state, Dm1ModernScene *scene,
    Dm1ModernCamera *camera, Dm1ModernFrame *frame,
    const uint8_t owner[224u * 136u], unsigned sourceClass,
    unsigned materialId, const char *label)
{
    enum { W = 448, H = 272 };
    uint8_t indexed[320u * 200u], rgb[256][3];
    uint8_t *modern = malloc((size_t)W * H * 4u);
    float oldFov = camera->fieldOfViewRadians;
    float base[3];
    double sourceMean = 0.0;
    unsigned surfaceChannels = 0;
    double ceilingBaselineMae = 0.0;
    int ok = 0;
    if (!modern || !owner) goto done;
    M11_GameView_Draw(state, indexed, 320, 200);
    if (!M11_Render_CopyIndexedPaletteRgb8(rgb)) goto done;
    for (int c = 0; c < 3; ++c)
        base[c] = scene->materials[materialId].baseColor[c];
    camera->fieldOfViewRadians = 1.10f;
    scene->sourceSurfaceOwner = owner;
    scene->sourceSurfaceOwnerStride = 224u;
    for (int step = 0; step < (sourceClass == 3u ? 13 : 8); ++step) {
        float scale = step >= 7 ?
            fminf(1.5f, fmaxf(0.2f, (float)sourceMean / 100.0f)) :
            0.2f + 0.2f * step;
        scene->sourceCeilingBounce = step == 12 ?
            fminf(1.0f, fmaxf(0.0f, ((float)sourceMean - 100.0f) / 100.0f)) :
            step >= 8 ? (step - 7) * 0.3f : 0.0f;
        unsigned long long error = 0;
        unsigned long long sourceSum = 0, modernSum = 0;
        for (int c = 0; c < 3; ++c)
            scene->materials[materialId].baseColor[c] = base[c] * scale;
        if (!dm1_modern_scene_render(scene, camera, frame) ||
            !dm1_modern_tonemap_rgba8(frame, modern, W * 4, 1.0f))
            goto restore;
        surfaceChannels = 0;
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
            if (owner[(size_t)(y / 2) * 224u + (size_t)(x / 2)] != sourceClass)
                continue;
            size_t at = (size_t)y * W + (size_t)x;
            const uint8_t *source = rgb[indexed[
                (size_t)(y / 2 + 33) * 320u + (size_t)(x / 2)]];
            for (int c = 0; c < 3; ++c) {
                error += (unsigned)abs((int)source[c] -
                    (int)modern[at * 4u + (size_t)c]);
                sourceSum += source[c];
                modernSum += modern[at * 4u + (size_t)c];
                ++surfaceChannels;
            }
        }
        sourceMean = (double)sourceSum / surfaceChannels;
        if (sourceClass == 3u && step == 7)
            ceilingBaselineMae = (double)error / surfaceChannels;
        if (sourceClass == 3u && step == 12 &&
            (double)error / surfaceChannels >= ceilingBaselineMae)
            goto restore;
        printf("ENTRANCE_SURFACE class=%s pose=%s light=%d scale=%.2f "
               "bounce=%.2f RGB_MAE=%.3f "
               "source_mean=%.2f modern_mean=%.2f\n",
               label, pose, M11_GameView_GetDungeonPaletteIndex(state), scale,
               scene->sourceCeilingBounce,
               (double)error / surfaceChannels,
               sourceMean,
               (double)modernSum / surfaceChannels);
#ifdef FIRESTAFF_T447_GL
        if ((step == 7 || step == 10 || step == 12) &&
            !verify_t447_frame_gpu(scene, camera, frame, 0, NULL))
            goto restore;
#endif
    }
    ok = surfaceChannels != 0u;
restore:
    scene->sourceCeilingBounce = 0.0f;
    scene->sourceSurfaceOwner = NULL;
    scene->sourceSurfaceOwnerStride = 0;
    for (int c = 0; c < 3; ++c)
        scene->materials[materialId].baseColor[c] = base[c];
    camera->fieldOfViewRadians = oldFov;
done:
    free(modern);
    return ok;
}

static int measure_t447_full_grid(M11_GameViewState *state,
    Dm1ModernScene *scene, const Dm1ModernCamera *camera,
    Dm1ModernFrame *frame, uint8_t *modernRgba,
    const uint8_t *sourceFrame, const uint8_t rgb[256][3],
    const uint16_t *isolatedMask)
{
    enum { W = 448, H = 272 };
    const struct DungeonMapDesc_Compat *map = &state->world.dungeon->maps[1];
    const struct DungeonMapTiles_Compat *tiles = &state->world.dungeon->tiles[1];
    unsigned long long ownerRgb = 0, staticRgb = 0;
    unsigned long long sourceFloorSum = 0;
    unsigned long long sourceClassRgb[4] = {0};
    unsigned sourceClassChannels[4] = {0};
    unsigned ownerChannels = 0, staticChannels = 0, ownerMaskChanged = 0;
    Dm1ModernT447WallProbeResult wall = {0};
    uint8_t *wallMask = malloc(320u * 200u * 3u);
    uint8_t sourceOwner[224u * 136u];
    int sourceOwnerValid = 0;
    uint8_t *floorMask = wallMask ? wallMask + 320u * 200u : NULL;
    uint8_t *ceilingMask = floorMask ? floorMask + 320u * 200u : NULL;
    unsigned wallTp = 0, wallFp = 0, wallFn = 0;
    unsigned floorTp = 0, floorFp = 0, floorFn = 0;
    unsigned ceilTp = 0, ceilFp = 0, ceilFn = 0;
    unsigned fpBand[3][3] = {{0}}, fnBand[3][3] = {{0}};
    unsigned sourceUncovered = 0, sourceOverlap = 0;
    int uncoveredX[16] = {0}, uncoveredY[16] = {0};
    int firstUncoveredX = -1, firstUncoveredY = -1;
    if (!wallMask || !dm1_modern_t447_wall_probe(state, &wall,
            wallMask, floorMask, ceilingMask, 320u * 200u)) {
        free(wallMask); return 0;
    }
    if (getenv("FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP") &&
        strcmp(getenv("FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP"), "1") == 0) {
        unsigned staticMismatch = 0, objectCoverage = 0;
        if (!M11_GameView_CopyDm1ModernStaticOwnership(
                state, sourceOwner, sizeof(sourceOwner))) {
            free(wallMask); return 0;
        }
        sourceOwnerValid = 1;
        for (int sy = 0; sy < 136; ++sy) for (int sx = 0; sx < 224; ++sx) {
            size_t sourceAt = (size_t)(sy + 33) * 320u + (size_t)sx;
            uint16_t object = isolatedMask[((size_t)sy * 2u) * W +
                                           (size_t)sx * 2u];
            uint8_t expected = wallMask[sourceAt] ? 1u :
                floorMask[sourceAt] ? 2u :
                ceilingMask[sourceAt] ? 3u : 0u;
            staticMismatch += sourceOwner[(size_t)sy * 224u +
                                           (size_t)sx] != expected;
            objectCoverage += object == 6 || object == 13 ||
                object == 14 || object == 15;
        }
        printf("T447 same-frame ownership raw_mismatch=%u "
               "isolated_object_pixels=%u\n",
               staticMismatch, objectCoverage);
        if (staticMismatch || objectCoverage != 6860u) {
            free(wallMask); return 0;
        }
        {
            clock_t start = clock();
            for (int repeat = 0; repeat < 50; ++repeat)
                if (!M11_GameView_CopyDm1ModernStaticOwnership(
                        state, sourceOwner, sizeof(sourceOwner))) {
                    free(wallMask); return 0;
                }
            printf("T447 warm ownership copy ms=%.3f\n",
                   1000.0 * (double)(clock() - start) /
                       (CLOCKS_PER_SEC * 50.0));
        }
    }
    {
        uint8_t page[320u * 200u];
        clock_t start = clock();
        for (int repeat = 0; repeat < 20; ++repeat)
            M11_GameView_Draw(state, page, 320, 200);
        printf("T447 warm source draw ms=%.3f ownership=%d\n",
               1000.0 * (double)(clock() - start) /
                   (CLOCKS_PER_SEC * 20.0), sourceOwnerValid);
    }
    for (int z = 0; z < 32; ++z) for (int x = 0; x < 32; ++x) {
        int solid = 1, sourceClass = 0;
        if (x < map->width && z < map->height) {
            unsigned char square = tiles->squareData[x * map->height + z];
            unsigned element = (square & DUNGEON_SQUARE_MASK_TYPE) >> 5;
            sourceClass = element == DUNGEON_ELEMENT_PIT ?
                ((square & 0x08) ? 2 : 1) :
                element == DUNGEON_ELEMENT_STAIRS ? 3 :
                element == DUNGEON_ELEMENT_DOOR ?
                (((square & 7) == 0 || (square & 7) == 5) ? 1 : 4) :
                (element == DUNGEON_ELEMENT_CORRIDOR ||
                 element == DUNGEON_ELEMENT_TELEPORTER) ? 1 : 0;
            solid = sourceClass == 0 || sourceClass == 4;
        }
        if (!dm1_modern_scene_set_cell(scene, x, z, solid,
                sourceClass == 4 ? 3u : 0u)) {
            free(wallMask); return 0;
        }
        scene->sourceClass[z][x] = (uint8_t)sourceClass;
    }
    if (!dm1_modern_scene_render(scene, camera, frame) ||
        !dm1_modern_tonemap_rgba8(frame, modernRgba, W * 4, 1.0f)) {
        free(wallMask); return 0;
    }
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        size_t at = (size_t)y * W + x;
        int owner = isolatedMask[at] == 6 || isolatedMask[at] == 13 ||
            isolatedMask[at] == 14 || isolatedMask[at] == 15;
        int sourceWall = wallMask[((y / 2) + 33) * 320 + x / 2] != 0;
        int sourceFloor = floorMask[((y / 2) + 33) * 320 + x / 2] != 0;
        int sourceCeil = ceilingMask[((y / 2) + 33) * 320 + x / 2] != 0;
        int staticPixel = frame->materialId[at] != 6 &&
            frame->materialId[at] != 13 && frame->materialId[at] != 14 &&
            frame->materialId[at] != 15;
        int modernWall = fabsf(frame->normalXyz[at * 3u + 1u]) < 0.5f &&
            frame->depth[at] > 0.0f && staticPixel;
        int modernFloor = frame->normalXyz[at * 3u + 1u] > 0.5f && staticPixel;
        int modernCeil = frame->normalXyz[at * 3u + 1u] < -0.5f && staticPixel;
        const uint8_t *sourceRgb = rgb[sourceFrame[
            ((y / 2) + 33) * 320 + x / 2]];
        if (sourceOwnerValid && sourceOwner[(size_t)(y / 2) * 224u +
            (size_t)(x / 2)] == 2u)
            for (int c = 0; c < 3; ++c) sourceFloorSum += sourceRgb[c];
        ownerMaskChanged += owner && frame->materialId[at] != isolatedMask[at];
        if (sourceWall && modernWall) ++wallTp;
        else if (modernWall) {
            ++wallFp;
            ++fpBand[y < 91 ? 0 : y < 181 ? 1 : 2]
                    [x < 149 ? 0 : x < 299 ? 1 : 2];
        } else if (sourceWall) {
            ++wallFn;
            ++fnBand[y < 91 ? 0 : y < 181 ? 1 : 2]
                    [x < 149 ? 0 : x < 299 ? 1 : 2];
        }
        if (sourceFloor && modernFloor) ++floorTp;
        else if (modernFloor) ++floorFp;
        else if (sourceFloor) ++floorFn;
        if (sourceCeil && modernCeil) ++ceilTp;
        else if (modernCeil) ++ceilFp;
        else if (sourceCeil) ++ceilFn;
        for (int channel = 0; channel < 3; ++channel) {
            int delta = abs((int)sourceRgb[channel] -
                (int)modernRgba[at * 4u + (size_t)channel]);
            if (owner) { ownerRgb += (unsigned)delta; ++ownerChannels; }
            else { staticRgb += (unsigned)delta; ++staticChannels; }
            if (sourceOwnerValid) {
                unsigned sourceClass = sourceOwner[(size_t)(y / 2) * 224u +
                                                   (size_t)(x / 2)];
                sourceClassRgb[sourceClass] += (unsigned)delta;
                ++sourceClassChannels[sourceClass];
            }
        }
    }
    if (sourceOwnerValid) {
        printf("T447 floor source mean=%.2f light=%d\n",
               (double)sourceFloorSum / sourceClassChannels[2],
               M11_GameView_GetDungeonPaletteIndex(state));
        printf("T447 source-owner RGB MAE wall=%.3f floor=%.3f "
               "ceiling=%.3f nonstatic=%.3f\n",
               (double)sourceClassRgb[1] / sourceClassChannels[1],
               (double)sourceClassRgb[2] / sourceClassChannels[2],
               (double)sourceClassRgb[3] / sourceClassChannels[3],
               (double)sourceClassRgb[0] / sourceClassChannels[0]);
        for (int step = 0; step < 5; ++step) {
            float scale = 0.2f + 0.2f * step;
            unsigned long long error = 0;
            for (int c = 0; c < 3; ++c)
                scene->materials[1].baseColor[c] =
                    (c == 0 ? 0.28f : c == 1 ? 0.25f : 0.22f) * scale;
            if (!dm1_modern_scene_render(scene, camera, frame) ||
                !dm1_modern_tonemap_rgba8(frame, modernRgba, W * 4, 1.0f)) {
                free(wallMask); return 0;
            }
#ifdef FIRESTAFF_T447_GL
            if (step == 0 && !verify_t447_frame_gpu(scene, camera, frame,
                    0, NULL)) { free(wallMask); return 0; }
#endif
            for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
                if (sourceOwner[(size_t)(y / 2) * 224u + (size_t)(x / 2)] != 2u)
                    continue;
                size_t at = (size_t)y * W + (size_t)x;
                const uint8_t *sourceRgb = rgb[sourceFrame[
                    ((y / 2) + 33) * 320 + x / 2]];
                for (int c = 0; c < 3; ++c)
                    error += (unsigned)abs((int)sourceRgb[c] -
                        (int)modernRgba[at * 4u + (size_t)c]);
            }
            printf("T447 floor material scale=%.2f RGB_MAE=%.3f\n",
                   scale, (double)error / sourceClassChannels[2]);
        }
        scene->materials[1].baseColor[0] = 0.28f;
        scene->materials[1].baseColor[1] = 0.25f;
        scene->materials[1].baseColor[2] = 0.22f;
        scene->sourceSurfaceOwner = sourceOwner;
        scene->sourceSurfaceOwnerStride = 224u;
        for (int step = 0; step < 8; ++step) {
            float scale = step == 7 ? 1.5f : 0.2f + 0.2f * step;
            unsigned long long error = 0, sourceSum = 0;
            for (int c = 0; c < 3; ++c)
                scene->materials[0].baseColor[c] =
                    (c == 0 ? 0.46f : c == 1 ? 0.43f : 0.38f) * scale;
            if (!dm1_modern_scene_render(scene, camera, frame) ||
                !dm1_modern_tonemap_rgba8(frame, modernRgba, W * 4, 1.0f)) {
                free(wallMask); return 0;
            }
#ifdef FIRESTAFF_T447_GL
            if (step == 0 && !verify_t447_frame_gpu(scene, camera, frame,
                    0, NULL)) { free(wallMask); return 0; }
#endif
            for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
                if (sourceOwner[(size_t)(y / 2) * 224u + (size_t)(x / 2)] != 1u)
                    continue;
                size_t at = (size_t)y * W + (size_t)x;
                const uint8_t *sourceRgb = rgb[sourceFrame[
                    ((y / 2) + 33) * 320 + x / 2]];
                for (int c = 0; c < 3; ++c) {
                    error += (unsigned)abs((int)sourceRgb[c] -
                        (int)modernRgba[at * 4u + (size_t)c]);
                    sourceSum += sourceRgb[c];
                }
            }
            printf("T447 wall source_mean=%.2f scale=%.2f RGB_MAE=%.3f\n",
                   (double)sourceSum / sourceClassChannels[1], scale,
                   (double)error / sourceClassChannels[1]);
        }
        scene->materials[0].baseColor[0] = 0.46f;
        scene->materials[0].baseColor[1] = 0.43f;
        scene->materials[0].baseColor[2] = 0.38f;
        for (int step = 0; step < 8; ++step) {
            float scale = step == 7 ? 1.5f : 0.2f + 0.2f * step;
            unsigned long long error = 0, sourceSum = 0;
            for (int c = 0; c < 3; ++c)
                scene->materials[7].baseColor[c] =
                    (c == 0 ? 0.46f : c == 1 ? 0.43f : 0.38f) * scale;
            if (!dm1_modern_scene_render(scene, camera, frame) ||
                !dm1_modern_tonemap_rgba8(frame, modernRgba, W * 4, 1.0f)) {
                free(wallMask); return 0;
            }
#ifdef FIRESTAFF_T447_GL
            if (step == 0 && !verify_t447_frame_gpu(scene, camera, frame,
                    0, NULL)) { free(wallMask); return 0; }
#endif
            for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
                if (sourceOwner[(size_t)(y / 2) * 224u + (size_t)(x / 2)] != 3u)
                    continue;
                size_t at = (size_t)y * W + (size_t)x;
                const uint8_t *sourceRgb = rgb[sourceFrame[
                    ((y / 2) + 33) * 320 + x / 2]];
                for (int c = 0; c < 3; ++c) {
                    error += (unsigned)abs((int)sourceRgb[c] -
                        (int)modernRgba[at * 4u + (size_t)c]);
                    sourceSum += sourceRgb[c];
                }
            }
            printf("T447 ceiling source_mean=%.2f scale=%.2f RGB_MAE=%.3f\n",
                   (double)sourceSum / sourceClassChannels[3], scale,
                   (double)error / sourceClassChannels[3]);
        }
        scene->sourceSurfaceOwner = NULL;
        scene->sourceSurfaceOwnerStride = 0;
        scene->materials[0].baseColor[0] = 0.46f;
        scene->materials[0].baseColor[1] = 0.43f;
        scene->materials[0].baseColor[2] = 0.38f;
        scene->materials[7].baseColor[0] = 0.46f;
        scene->materials[7].baseColor[1] = 0.43f;
        scene->materials[7].baseColor[2] = 0.38f;
        if (!dm1_modern_scene_render(scene, camera, frame) ||
            !dm1_modern_tonemap_rgba8(frame, modernRgba, W * 4, 1.0f)) {
            free(wallMask); return 0;
        }
    }
    printf("T447 test-only full-grid viewport_MAE=%.3f owner_MAE=%.3f "
           "static_MAE=%.3f owner_mask_changed=%u "
           "full640x400_MAE_with_copied_HUD=%.3f HUD_changed=0\n",
           (double)(ownerRgb + staticRgb) /
               (double)(ownerChannels + staticChannels),
           (double)ownerRgb / ownerChannels,
           (double)staticRgb / staticChannels, ownerMaskChanged,
           (double)(ownerRgb + staticRgb) / (640.0 * 400.0 * 3.0));
    printf("T447 source wall set=%d loaded=%u final=%u doubled="
           "%u modern_tp=%u fp=%u fn=%u IoU=%.4f\n",
           wall.wallSet, wall.loadedGraphics, wall.finalOwned,
           wall.finalOwned * 4u, wallTp, wallFp, wallFn,
           (double)wallTp / (double)(wallTp + wallFp + wallFn));
    printf("T447 source floor set=%d floor=%u ceiling=%u "
           "floor_tp=%u fp=%u fn=%u IoU=%.4f "
           "ceiling_tp=%u fp=%u fn=%u IoU=%.4f\n",
           wall.floorSet, wall.floorOwned, wall.ceilingOwned,
           floorTp, floorFp, floorFn,
           (double)floorTp / (double)(floorTp + floorFp + floorFn),
           ceilTp, ceilFp, ceilFn,
           (double)ceilTp / (double)(ceilTp + ceilFp + ceilFn));
    for (int band = 0; band < 3; ++band)
        printf("T447 wall band y%d fp=%u,%u,%u fn=%u,%u,%u\n",
               band, fpBand[band][0], fpBand[band][1], fpBand[band][2],
               fnBand[band][0], fnBand[band][1], fnBand[band][2]);
    for (int sy = 33; sy < 169; ++sy) for (int sx = 0; sx < 224; ++sx) {
        size_t sourceAt = (size_t)sy * 320u + sx;
        uint16_t owner = isolatedMask[((sy - 33) * 2u) * W + sx * 2u];
        unsigned categories = wallMask[sourceAt] + floorMask[sourceAt] +
            ceilingMask[sourceAt] +
            (owner == 6 || owner == 13 || owner == 14 || owner == 15);
        if (!categories) {
            ++sourceUncovered;
            if (sourceUncovered <= 16u) {
                uncoveredX[sourceUncovered - 1u] = sx;
                uncoveredY[sourceUncovered - 1u] = sy;
            }
            if (sourceUncovered <= 12u)
                printf("T447 uncovered source pixel (%d,%d) index=%u\n",
                       sx, sy, sourceFrame[sourceAt]);
            if (firstUncoveredX < 0) {
                firstUncoveredX = sx; firstUncoveredY = sy;
            }
        } else if (categories > 1) ++sourceOverlap;
    }
    printf("T447 source static+objects uncovered=%u overlap=%u "
           "first_uncovered=(%d,%d)\n", sourceUncovered, sourceOverlap,
           firstUncoveredX, firstUncoveredY);
    {
        uint8_t *sourceRgba = malloc(640u * 400u * 4u);
        uint8_t *composed = malloc(640u * 400u * 4u);
        unsigned hudChanged = 0;
        if (!sourceRgba || !composed ||
            !M11_Render_ExpandEpxIndexedRGBA(sourceFrame, 320, 200,
                sourceRgba, 640 * 4)) {
            free(sourceRgba); free(composed); free(wallMask); return 0;
        }
        memcpy(composed, sourceRgba, 640u * 400u * 4u);
        for (int y = 0; y < 272; ++y)
            memcpy(composed + ((size_t)(66 + y) * 640u) * 4u,
                   modernRgba + (size_t)y * 448u * 4u, 448u * 4u);
        for (int y = 0; y < 400; ++y) for (int x = 0; x < 640; ++x) {
            size_t at = ((size_t)y * 640u + (size_t)x) * 4u;
            if (x < 448 && y >= 66 && y < 338) continue;
            hudChanged += memcmp(composed + at, sourceRgba + at, 4u) != 0;
        }
        printf("T447 full-frame source HUD changed=%u\n", hudChanged);
        free(sourceRgba); free(composed);
        if (hudChanged) { free(wallMask); return 0; }
    }
    if (wall.wallSet != 0 || wall.floorSet != 0 ||
        wall.finalOwned != 11497u || wall.floorOwned != 8257u ||
        wall.ceilingOwned != 3843u || sourceUncovered != 7u ||
        sourceOverlap != 0u || wallTp != 44488u || wallFp != 21868u ||
        wallFn != 1500u) { free(wallMask); return 0; }
    if (!probe_t447_uncovered_item_graphics(state, uncoveredX, uncoveredY,
            sourceUncovered)) { free(wallMask); return 0; }
    {
        int gpuOk = 1, fovOk;
        int primitiveCount = scene->primitiveCount;
        unsigned classified = 0, mismatch = 0, depthChanged = 0;
        unsigned objectChanged = 0;
        clock_t trialStart;
#ifdef FIRESTAFF_T447_GL
        gpuOk = verify_t447_frame_gpu(scene, camera, frame, 0,
                    sourceOwnerValid ? sourceOwner : NULL);
#endif
        if (sourceOwnerValid) {
            unsigned normalMismatch = 0;
            if (!dm1_modern_scene_apply_source_static_ownership(
                    frame, sourceOwner, 224u)) {
                free(wallMask); return 0;
            }
            for (int y = 0; y < 272; ++y) for (int x = 0; x < 448; ++x) {
                size_t at = (size_t)y * 448u + (size_t)x;
                uint8_t owner = sourceOwner[(size_t)(y / 2) * 224u +
                                            (size_t)x / 2u];
                float expected = owner == 2 ? 1.0f :
                    owner == 3 ? -1.0f : 0.0f;
                if (owner)
                    normalMismatch += frame->normalXyz[at * 3u + 1u] !=
                        expected;
            }
            printf("T447 Modern CPU same-frame source ownership "
                   "normal mismatch=%u\n", normalMismatch);
            if (normalMismatch) { free(wallMask); return 0; }
        }
        trialStart = clock();
        if (!trial_source_static_silhouette(frame, wallMask, floorMask,
                ceilingMask, isolatedMask, &classified, &mismatch,
                &depthChanged, &objectChanged) || classified != 94388u ||
            mismatch || depthChanged ||
            objectChanged) { free(wallMask); return 0; }
        printf("T447 test-only source silhouette classified=%u "
               "mismatch=%u depth_changed=%u object_changed=%u "
               "projection_ms=%.3f\n",
               classified, mismatch, depthChanged, objectChanged,
               1000.0 * (double)(clock() - trialStart) / CLOCKS_PER_SEC);
        if (sourceOwnerValid && !verify_source_surface_shading(
                "T447", scene, camera, frame, sourceOwner)) {
            free(wallMask); return 0;
        }
        scene->primitiveCount = 0;
        fovOk = measure_wall_fov("T447", scene, camera, frame,
                    wallMask, isolatedMask, 1.10f, NULL) &&
                measure_wall_fov("T447", scene, camera, frame,
                    wallMask, isolatedMask, 1.35f, NULL);
        scene->primitiveCount = primitiveCount;
        free(wallMask);
        return gpuOk && fovOk;
    }
}

static int measure_source_detail_pose(M11_GameViewState *state,
    Dm1ModernScene *scene,Dm1ModernCamera *camera,Dm1ModernFrame *frame,
    const uint8_t owner[224u*136u],const char *label)
{
    uint8_t indexed[320u*200u],palette[256][3];
    static uint8_t detail[224u*136u],luminance[224u*136u],rgba[448u*272u*4u];
    unsigned long long error[3]={0};
    unsigned channels=0;
    int ok=0;
    M11_GameView_Draw(state,indexed,320,200);
    if(!M11_Render_CopyIndexedPaletteRgb8(palette)||
       !dm1_modern_source_detail_build(detail,224,owner,224,
           indexed+33u*320u,320,palette)||
       !dm1_modern_source_luminance_build(luminance,224,owner,224,
           indexed+33u*320u,320,palette))return 0;
    scene->sourceSurfaceOwner=owner;scene->sourceSurfaceOwnerStride=224;
    for(int pass=0;pass<3;pass++){
        scene->sourceSurfaceDetail=pass?detail:NULL;
        scene->sourceSurfaceLuminance=pass==2?luminance:NULL;
        if(!dm1_modern_scene_render(scene,camera,frame)||
           !dm1_modern_tonemap_rgba8(frame,rgba,448*4,1.0f))goto done;
        for(int y=0;y<272;y++)for(int x=0;x<448;x++){
            if(!owner[(size_t)(y/2)*224u+(size_t)(x/2)])continue;
            size_t at=(size_t)y*448u+(size_t)x;
            const uint8_t *rgb=palette[indexed[(size_t)(y/2+33)*320u+
                                             (size_t)(x/2)]];
            for(int c=0;c<3;c++)
                error[pass]+=(unsigned)abs((int)rgb[c]-(int)rgba[at*4u+c]);
            if(!pass)channels+=3;
        }
    }
    printf("SOURCE_DETAIL_POSE %s baseline=%.3f detail=%.3f calibrated=%.3f channels=%u\n",
        label,channels?(double)error[0]/channels:0,
        channels?(double)error[1]/channels:0,
        channels?(double)error[2]/channels:0,channels);
    ok=channels!=0&&error[1]<error[0]&&error[2]<error[1];
done:
    scene->sourceSurfaceDetail=NULL;scene->sourceSurfaceLuminance=NULL;
    scene->sourceSurfaceOwner=NULL;
    scene->sourceSurfaceOwnerStride=0;
    return ok;
}

static int measure_source_detail_temporal(M11_GameViewState *state,
    Dm1ModernScene *scene,const Dm1ModernCamera *initial,Dm1ModernFrame *frame)
{
    enum { W=448,H=272,N=W*H };
    static uint8_t owner[224u*136u],detail[224u*136u],priorDetail[224u*136u];
    static uint8_t indexed[320u*200u],palette[256][3],raw[4u*N],
        resolved[4u*N],legacyRgba[4u*N];
    Dm1ModernCamera camera=*initial;
    Dm1ModernTemporalHistory history={0},legacy={0};
    float *scratch=calloc((size_t)N*3u,sizeof(float));
    float *rawHdr=calloc((size_t)N*3u,sizeof(float));
    unsigned long long rejected=0,rawError=0,resolvedError=0,legacyError=0,channels=0;
    int ok=0;
    history.width=W;history.height=H;
    history.hdrRgb=calloc((size_t)N*3u,sizeof(float));
    history.depth=calloc(N,sizeof(float));
    history.normalXyz=calloc((size_t)N*3u,sizeof(float));
    history.materialId=calloc(N,sizeof(uint16_t));
    legacy.width=W;legacy.height=H;
    legacy.hdrRgb=calloc((size_t)N*3u,sizeof(float));
    legacy.depth=calloc(N,sizeof(float));
    legacy.normalXyz=calloc((size_t)N*3u,sizeof(float));
    legacy.materialId=calloc(N,sizeof(uint16_t));
    if(!scratch||!rawHdr||!history.hdrRgb||!history.depth||!history.normalXyz||
       !history.materialId||!legacy.hdrRgb||!legacy.depth||!legacy.normalXyz||
       !legacy.materialId)goto done;
    scene->sourceSurfaceOwner=owner;scene->sourceSurfaceOwnerStride=224;
    scene->sourceSurfaceDetail=detail;
    camera.fieldOfViewRadians=1.10f;
    camera.previousX=camera.x;camera.previousZ=camera.z;
    camera.previousYawRadians=camera.yawRadians;
    for(unsigned tick=0;tick<8u;tick++){
        if(tick)(void)M11_GameView_AdvanceIdleTick(state);
        M11_GameView_Draw(state,indexed,320,200);
        if(!M11_Render_CopyIndexedPaletteRgb8(palette)||
           !M11_GameView_CopyDm1ModernStaticOwnership(state,owner,sizeof(owner))||
           !dm1_modern_source_detail_build(detail,224,owner,224,
               indexed+33u*320u,320,palette))goto done;
        dm1_modern_camera_advance_jitter(&camera,tick);
        if(!dm1_modern_scene_render(scene,&camera,frame)||
           !dm1_modern_tonemap_rgba8(frame,raw,W*4,1.0f))goto done;
        memcpy(rawHdr,frame->hdrRgb,(size_t)N*3u*sizeof(float));
        if(history.valid)for(int y=0;y<H;y++)for(int x=0;x<W;x++){
            size_t at=(size_t)y*W+x;
            unsigned mat=frame->materialId[at];
            float px=x-frame->velocityXy[at*2u],py=y-frame->velocityXy[at*2u+1u];
            if((mat!=0u&&mat!=1u&&mat!=7u)||px<0||py<0||px>W-1||py>H-1)
                continue;
            int bx=(int)floorf(px),by=(int)floorf(py);
            float fx=px-bx,fy=py-by;
            for(int dy=0;dy<2&&by+dy<H;dy++)for(int dx=0;dx<2&&bx+dx<W;dx++){
                size_t old=(size_t)(by+dy)*W+bx+dx;
                float weight=(dx?fx:1-fx)*(dy?fy:1-fy);
                float dot=0;
                if(weight<=0||history.materialId[old]!=mat)continue;
                for(int c=0;c<3;c++)
                    dot+=frame->normalXyz[at*3u+c]*history.normalXyz[old*3u+c];
                if(dot<=0.85f||fabsf(frame->depth[at]-history.depth[old])>=
                    0.1f+frame->depth[at]*0.05f)continue;
                rejected+=abs((int)detail[(size_t)(y/2)*224u+x/2]-
                    (int)priorDetail[(size_t)((by+dy)/2)*224u+(bx+dx)/2])>12;
            }
        }
        if(!dm1_modern_temporal_resolve_source_detail(frame,&history,scratch,
               0.85f,detail,priorDetail)||
           !dm1_modern_tonemap_rgba8(frame,resolved,W*4,1.0f))goto done;
        memcpy(frame->hdrRgb,rawHdr,(size_t)N*3u*sizeof(float));
        if(!dm1_modern_temporal_resolve(frame,&legacy,scratch,0.85f)||
           !dm1_modern_tonemap_rgba8(frame,legacyRgba,W*4,1.0f))goto done;
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){
            if(!owner[(size_t)(y/2)*224u+x/2])continue;
            size_t at=(size_t)y*W+x;
            const uint8_t *rgb=palette[indexed[(size_t)(y/2+33)*320u+x/2]];
            for(int c=0;c<3;c++){
                rawError+=abs((int)rgb[c]-(int)raw[at*4u+c]);
                resolvedError+=abs((int)rgb[c]-(int)resolved[at*4u+c]);
                legacyError+=abs((int)rgb[c]-(int)legacyRgba[at*4u+c]);
                channels++;
            }
        }
    }
    printf("SOURCE_DETAIL_TEMPORAL rejected_taps=%llu raw_MAE=%.3f resolved_MAE=%.3f legacy_MAE=%.3f channels=%llu\n",
        rejected,channels?(double)rawError/channels:0,
        channels?(double)resolvedError/channels:0,
        channels?(double)legacyError/channels:0,channels);
    ok=channels&&rejected;
done:
    scene->sourceSurfaceOwner=NULL;scene->sourceSurfaceOwnerStride=0;
    scene->sourceSurfaceDetail=NULL;
    free(scratch);free(rawHdr);free(history.hdrRgb);free(history.depth);
    free(history.normalXyz);free(history.materialId);
    free(legacy.hdrRgb);free(legacy.depth);free(legacy.normalXyz);free(legacy.materialId);
    return ok;
}

static int measure_entrance_static_pose(const char *archive, int bootstrap)
{
    enum { W = 448, H = 272, N = W * H };
    static M11_GameViewState state;
    Dm1ModernScene *scene = NULL;
    Dm1ModernFrame frame = {0};
    Dm1ModernCamera camera = {0};
    Dm1ModernT447WallProbeResult source = {0};
    StaticWallSilhouette baseline = {0}, wider = {0};
    uint8_t *masks = NULL;
    uint8_t sourceOwner[224u * 136u];
    int sourceOwnerValid = 0;
    const struct DungeonMapDesc_Compat *map;
    const struct DungeonMapTiles_Compat *tiles;
    int ok = 0;
    M11_GameView_Init(&state);
    if (!M11_GameView_StartDm1(&state, archive) ||
        state.world.party.mapIndex != 0 || state.world.party.mapX != 1 ||
        state.world.party.mapY != 3 || state.world.party.direction != 2 ||
        (!bootstrap &&
         (M11_GameView_HandleInput(&state, M12_MENU_INPUT_TURN_RIGHT) ==
              M11_GAME_INPUT_IGNORED || state.world.party.direction != 3)))
        goto done;
    scene = calloc(1, sizeof(*scene));
    masks = malloc(320u * 200u * 3u);
    frame.width = W; frame.height = H;
    frame.hdrRgb = calloc((size_t)N * 3u, sizeof(float));
    frame.depth = calloc(N, sizeof(float));
    frame.normalXyz = calloc((size_t)N * 3u, sizeof(float));
    frame.velocityXy = calloc((size_t)N * 2u, sizeof(float));
    frame.materialId = calloc(N, sizeof(uint16_t));
    if (!scene || !masks || !frame.hdrRgb || !frame.depth ||
        !frame.normalXyz || !frame.velocityXy || !frame.materialId)
        goto done;
    dm1_modern_scene_init(scene);
    map = &state.world.dungeon->maps[0];
    tiles = &state.world.dungeon->tiles[0];
    for (int z = 0; z < 32; ++z) for (int x = 0; x < 32; ++x) {
        int solid = 1, sourceClass = 0;
        if (x < map->width && z < map->height) {
            unsigned char square = tiles->squareData[x * map->height + z];
            unsigned element = (square & DUNGEON_SQUARE_MASK_TYPE) >> 5;
            sourceClass = element == DUNGEON_ELEMENT_PIT ?
                ((square & 0x08) ? 2 : 1) :
                element == DUNGEON_ELEMENT_STAIRS ? 3 :
                element == DUNGEON_ELEMENT_DOOR ?
                (((square & 7) == 0 || (square & 7) == 5) ? 1 : 4) :
                (element == DUNGEON_ELEMENT_CORRIDOR ||
                 element == DUNGEON_ELEMENT_TELEPORTER) ? 1 : 0;
            solid = sourceClass == 0 || sourceClass == 4;
        }
        if (!dm1_modern_scene_set_cell(scene, x, z, solid,
                sourceClass == 4 ? 3u : 0u)) goto done;
        scene->sourceClass[z][x] = (uint8_t)sourceClass;
    }
    if (!dm1_modern_t447_wall_probe(&state, &source, masks,
            masks + 320u * 200u, masks + 2u * 320u * 200u,
            320u * 200u)) goto done;
    if (getenv("FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP") &&
        strcmp(getenv("FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP"), "1") == 0) {
        unsigned mismatch = 0;
        if (!M11_GameView_CopyDm1ModernStaticOwnership(
                &state, sourceOwner, sizeof(sourceOwner))) goto done;
        sourceOwnerValid = 1;
        for (int sy = 0; sy < 136; ++sy) for (int sx = 0; sx < 224; ++sx) {
            size_t sourceAt = (size_t)(sy + 33) * 320u + (size_t)sx;
            uint8_t expected = masks[sourceAt] ? 1u :
                masks[320u * 200u + sourceAt] ? 2u : 3u;
            mismatch += sourceOwner[(size_t)sy * 224u + (size_t)sx] != expected;
        }
        printf("ENTRANCE same-frame ownership mismatch=%u\n", mismatch);
        if (mismatch) goto done;
    }
    {
        uint8_t page[320u * 200u];
        clock_t start = clock();
        for (int repeat = 0; repeat < 50; ++repeat)
            M11_GameView_Draw(&state, page, 320, 200);
        printf("ENTRANCE warm source draw ms=%.3f ownership=%d\n",
               1000.0 * (double)(clock() - start) /
                   (CLOCKS_PER_SEC * 50.0), sourceOwnerValid);
    }
    camera.x = camera.previousX = 1.5f;
    camera.z = camera.previousZ = 3.5f;
    camera.yawRadians = camera.previousYawRadians = bootstrap ?
        1.570796327f : 3.141592654f;
    printf("STATIC_ENTRANCE map0(1,3,%c) source wall=%u floor=%u ceiling=%u\n",
           bootstrap ? 'S' : 'W',
           source.finalOwned, source.floorOwned, source.ceilingOwned);
    if (source.wallSet != 0 || source.floorSet != 0 ||
        (bootstrap && (source.finalOwned != 16311u ||
         source.floorOwned != 9970u || source.ceilingOwned != 4183u)) ||
        (!bootstrap && (source.finalOwned != 24864u ||
         source.floorOwned != 3584u || source.ceilingOwned != 2016u)) ||
        source.finalOwned + source.floorOwned + source.ceilingOwned !=
            224u * 136u) goto done;
    if (!measure_wall_fov("entrance", scene, &camera, &frame, masks,
            NULL, 1.10f, &baseline) ||
        !measure_wall_fov("entrance", scene, &camera, &frame, masks,
            NULL, 1.35f, &wider) ||
        (!bootstrap && (baseline.tp != 99456u ||
         baseline.fp != 22400u || baseline.fn ||
         wider.tp != baseline.tp || wider.fp != baseline.fp || wider.fn)))
        goto done;
    camera.fieldOfViewRadians = 1.35f;
#ifdef FIRESTAFF_T447_GL
    if (!verify_t447_frame_gpu(scene, &camera, &frame, 0,
            sourceOwnerValid ? sourceOwner : NULL)) goto done;
#endif
    if (sourceOwnerValid) {
        unsigned normalMismatch = 0;
        if (!dm1_modern_scene_apply_source_static_ownership(
                &frame, sourceOwner, 224u)) goto done;
        for (int sy = 0; sy < H; ++sy) for (int sx = 0; sx < W; ++sx) {
            size_t at = (size_t)sy * W + (size_t)sx;
            uint8_t owner = sourceOwner[(size_t)(sy / 2) * 224u +
                                        (size_t)sx / 2u];
            float expected = owner == 2 ? 1.0f : owner == 3 ? -1.0f : 0.0f;
            normalMismatch += frame.normalXyz[at * 3u + 1u] != expected;
        }
        printf("Modern CPU same-frame source ownership normal mismatch=%u\n",
               normalMismatch);
        if (normalMismatch) goto done;
    }
    {
        uint8_t indexed[320u * 200u];
        uint8_t *sourceRgba = malloc(640u * 400u * 4u);
        uint8_t *composed = malloc(640u * 400u * 4u);
        uint8_t *modernRgba = malloc(448u * 272u * 4u);
        unsigned hudChanged = 0;
        if (!sourceRgba || !composed || !modernRgba) {
            free(sourceRgba); free(composed); free(modernRgba);
            goto done;
        }
        M11_GameView_Draw(&state, indexed, 320, 200);
        if (!M11_Render_ExpandEpxIndexedRGBA(indexed, 320, 200,
                sourceRgba, 640 * 4) ||
            !dm1_modern_tonemap_rgba8(&frame, modernRgba, 448 * 4, 1.0f)) {
            free(sourceRgba); free(composed); free(modernRgba);
            goto done;
        }
        memcpy(composed, sourceRgba, 640u * 400u * 4u);
        for (int y = 0; y < 272; ++y)
            memcpy(composed + ((size_t)(66 + y) * 640u) * 4u,
                   modernRgba + (size_t)y * 448u * 4u, 448u * 4u);
        for (int y = 0; y < 400; ++y) for (int x = 0; x < 640; ++x) {
            size_t at = ((size_t)y * 640u + (size_t)x) * 4u;
            if (x < 448 && y >= 66 && y < 338) continue;
            hudChanged += memcmp(composed + at, sourceRgba + at, 4u) != 0;
        }
        printf("ENTRANCE full-frame source HUD changed=%u\n", hudChanged);
        free(sourceRgba); free(composed); free(modernRgba);
        if (hudChanged) goto done;
    }
    {
        unsigned classified = 0, mismatch = 0, depthChanged = 0;
        unsigned objectChanged = 0;
        clock_t trialStart = clock();
        if (!trial_source_static_silhouette(&frame, masks,
                masks + 320u * 200u, masks + 2u * 320u * 200u,
                NULL, &classified, &mismatch, &depthChanged,
                &objectChanged) || classified != 448u * 272u || mismatch ||
            depthChanged || objectChanged)
            goto done;
        printf("ENTRANCE test-only source silhouette classified=%u "
               "mismatch=%u depth_changed=%u object_changed=%u "
               "projection_ms=%.3f\n",
               classified, mismatch, depthChanged, objectChanged,
               1000.0 * (double)(clock() - trialStart) / CLOCKS_PER_SEC);
    }
    if (sourceOwnerValid && !verify_source_surface_shading(
            bootstrap ? "bootstrap" : "entrance-west", scene, &camera,
            &frame, sourceOwner)) goto done;
    if (sourceOwnerValid && (!measure_entrance_surface_color(
            bootstrap ? "bootstrap" : "entrance-west", &state, scene,
            &camera, &frame, sourceOwner, 2u, 1u, "floor") ||
        !measure_entrance_surface_color(
            bootstrap ? "bootstrap" : "entrance-west", &state, scene,
            &camera, &frame, sourceOwner, 1u, 0u, "wall") ||
        !measure_entrance_surface_color(
            bootstrap ? "bootstrap" : "entrance-west", &state, scene,
            &camera, &frame, sourceOwner, 3u, 7u, "ceiling"))) goto done;
    if (sourceOwnerValid && getenv("FIRESTAFF_DM1_SOURCE_DETAIL_POSE_PROBE") &&
        !measure_source_detail_pose(&state,scene,&camera,&frame,sourceOwner,
            bootstrap?"bootstrap":"entrance-west")) goto done;
    if (sourceOwnerValid && getenv("FIRESTAFF_DM1_SOURCE_DETAIL_TEMPORAL_PROBE") &&
        !measure_source_detail_temporal(&state,scene,&camera,&frame)) goto done;
    ok = 1;
done:
    free(scene); free(masks);
    free(frame.hdrRgb); free(frame.depth); free(frame.normalXyz);
    free(frame.velocityXy); free(frame.materialId);
    M11_GameView_Shutdown(&state);
    return ok;
}

static int verify_public_mummy_modern_art_probe(M11_GameViewState* state)
{
    enum { W = 448, H = 272, SW = 64, SH = 82 };
    unsigned char sourceFrame[320u * 200u];
    unsigned char sprite[SW * SH * 4u];
    unsigned char buttonRgba[16u * 19u * 4u];
    unsigned char itemRgba[17u * 3u * 4u];
    unsigned char frameRgba[3][25u * 94u * 4u];
    uint8_t *frameOwned = NULL;
    uint8_t rgb[256][3];
    M11_Dm1CreatureHostPresentationReceipt receipt = {0};
    Dm1ModernTexture texture = {sprite, SW, SH, SW * 4};
    Dm1ModernCamera camera = {0};
    Dm1ModernPrimitive primitive = {0};
    Dm1ModernPrimitive buttonPrimitive = {0};
    Dm1ModernPrimitive itemPrimitive = {0};
    Dm1ModernPrimitive framePrimitive[3] = {{0}};
    Dm1ModernTexture frameTexture[3] = {{0}};
    Dm1ModernTexture buttonTexture = {buttonRgba, 16, 19, 16 * 4};
    Dm1ModernTexture itemTexture = {itemRgba, 17, 3, 17 * 4};
    const M11_AssetSlot* buttonAsset = NULL;
    Dm1ModernScene* scene = NULL;
    Dm1ModernFrame modern = {0};
    unsigned int spriteW = 0, spriteH = 0, sourceOpaque = 0;
    unsigned int sourceSurviving = 0, modernOpaque = 0, maskMismatch = 0;
    unsigned int buttonSourceOpaque = 0, buttonSourceSurviving = 0;
    unsigned int buttonModernOpaque = 0, buttonMaskMismatch = 0;
    unsigned int itemModernOpaque = 0, itemMaskMismatch = 0;
    unsigned int frameModernOpaque = 0, frameMaskMismatch = 0;
    unsigned int orderMismatch = 0;
    unsigned long long rgbError = 0;
    unsigned char* modernRgba = NULL;
    unsigned char* beforeOverlay = NULL;
    uint16_t* orderMask = NULL;
    unsigned int overlayMismatch = 0, outsideChanged = 0, overlayWritten = 0;
    double overlayMs = 0.0;
    clock_t start;
    int x, y, ok = 0;
    const int itemSceneProbe = getenv("FIRESTAFF_DM1_T447_ITEM_SCENE_PROBE") &&
        strcmp(getenv("FIRESTAFF_DM1_T447_ITEM_SCENE_PROBE"), "1") == 0;
    const int frameSceneProbe = getenv("FIRESTAFF_DM1_T447_FRAME_SCENE_PROBE") &&
        strcmp(getenv("FIRESTAFF_DM1_T447_FRAME_SCENE_PROBE"), "1") == 0;
    const int compositeProbe = itemSceneProbe || frameSceneProbe ||
        (getenv("FIRESTAFF_DM1_T447_MODERN_COMPOSITE_PROBE") &&
        strcmp(getenv("FIRESTAFF_DM1_T447_MODERN_COMPOSITE_PROBE"), "1") == 0);

    if (!state || state->world.gameTick != 447u ||
        state->world.party.mapIndex != 1 ||
        state->world.party.mapX != 6 || state->world.party.mapY != 0 ||
        state->world.party.direction != 2) return 0;
    memset(sourceFrame, 0, sizeof(sourceFrame));
    M11_GameView_Draw(state, sourceFrame, 320, 200);
    if (compositeProbe) {
        M11_Dm1FloorItemHostPresentationReceipt item = {0};
        M11_Dm1DoorHostPresentationReceipt door = {0};
        M11_Dm1WallSensorDrawFrameReceipt sensor = {0};
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&item);
        M11_GameView_GetDm1DoorHostPresentationReceipt(&door);
        M11_GameView_GetDm1WallSensorDrawFrameReceipt(&sensor);
        printf("T447 source guards item=%d graphic=%d changed=%d rect=%d,%d %dx%d "
               "door=%d blits=%d panel=%d sensor=%d/%d\n",
               item.valid, item.graphicsId, item.destinationPixelsChanged,
               item.destinationX, item.destinationY,
               item.destinationW, item.destinationH,
               door.valid, door.blitCount, door.panelVisible,
               sensor.valid, sensor.count);
        if (!item.valid || item.graphicsId != 500 ||
            item.destinationPixelsChanged != 1 ||
            item.destinationX != 110 || item.destinationY != 99 ||
            item.destinationW != 17 || item.destinationH != 3 ||
            !door.valid || door.blitCount != 3 || door.panelVisible ||
            !sensor.valid || sensor.count) goto done;
    }
    M11_GameView_GetDm1CreatureHostPresentationReceipt(&receipt);
    if (!receipt.valid || receipt.groupThing != 0x10a9u ||
        receipt.sourceMapIndex != 1 || receipt.sourceMapX != 6 ||
        receipt.sourceMapY != 1 || receipt.graphicsId != 613 ||
        receipt.destinationX != 80 || receipt.destinationY != 62 ||
        receipt.destinationW != SW || receipt.destinationH != SH ||
        !M11_GameView_CopyDm1CreatureProjectedRgba(
            state, sprite, sizeof(sprite), &spriteW, &spriteH) ||
        spriteW != SW || spriteH != SH ||
        !M11_Render_CopyIndexedPaletteRgb8(rgb)) goto done;
    for (y = 0; y < SH; ++y) for (x = 0; x < SW; ++x) {
        size_t at = ((size_t)y * SW + (size_t)x) * 4u;
        size_t frameAt = (size_t)(receipt.destinationY + y) * 320u +
            (size_t)(receipt.destinationX + x);
        if (!sprite[at + 3u]) continue;
        ++sourceOpaque;
        if (!memcmp(sprite + at, rgb[sourceFrame[frameAt]], 3u))
            ++sourceSurviving;
    }
    if (compositeProbe) {
        M11_Dm1FloorItemHostPresentationReceipt item = {0};
        int mummyCover = 0, itemZone = 0;
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&item);
        for (y = item.destinationY; y < item.destinationY + item.destinationH; ++y)
            for (x = item.destinationX; x < item.destinationX + item.destinationW; ++x) {
                int sx = x - receipt.destinationX, sy = y - receipt.destinationY;
                if (sx < 0 || sx >= SW || sy < 0 || sy >= SH) continue;
                ++itemZone;
                mummyCover += sprite[((size_t)sy * SW + sx) * 4u + 3u] != 0;
            }
        printf("T447 item zone mummy cover=%d/%d\n", mummyCover, itemZone);
        if (itemZone != 51 || mummyCover != 44) goto done;
    }
    scene = calloc(1, sizeof(*scene));
    if (!scene) goto done;
    dm1_modern_scene_init(scene);
    if (getenv("FIRESTAFF_DM1_T447_PARTY_LIGHT") &&
        strcmp(getenv("FIRESTAFF_DM1_T447_PARTY_LIGHT"), "1") == 0) {
        scene->pointLightPosition[0] = 6.5f;
        scene->pointLightPosition[1] = 0.15f;
        scene->pointLightPosition[2] = 0.5f;
        scene->pointLightColor[0] = 1.0f;
        scene->pointLightColor[1] = 0.83f;
        scene->pointLightColor[2] = 0.65f;
        scene->pointLightRadius = 3.0f;
        scene->pointLightIntensity = 5.0f;
    }
    if (getenv("FIRESTAFF_DM1_MODERN_CAMERA_KEY_LIGHT") &&
        strcmp(getenv("FIRESTAFF_DM1_MODERN_CAMERA_KEY_LIGHT"), "1") == 0) {
        float yaw = ((state->world.party.direction & 3) - 1) * 1.570796327f;
        float forwardX = cosf(yaw), forwardZ = sinf(yaw);
        scene->lightDirection[0] = -0.56f * forwardX + 0.35f * forwardZ;
        scene->lightDirection[2] = -0.56f * forwardZ - 0.35f * forwardX;
    }
    scene->materials[6].baseColor[0] = 1.0f;
    scene->materials[6].baseColor[1] = 1.0f;
    scene->materials[6].baseColor[2] = 1.0f;
    camera.x = 6.5f;
    camera.z = 0.5f;
    camera.yawRadians = 1.570796327f;
    camera.fieldOfViewRadians = 1.10f;
    if (!dm1_modern_source_creature_from_pc34_rect(
            &camera, 1.0f, receipt.destinationX, receipt.destinationY,
            SW, SH, 10, &texture, &primitive) ||
        !dm1_modern_scene_add_primitive(scene, &primitive)) goto done;
    if (getenv("FIRESTAFF_DM1_T447_MUMMY_MESH_PROBE")) {
        scene->primitives[0].sourceMummyExtrusion = 1u;
        scene->primitives[0].sourceMummyFacing = 0u;
        scene->primitives[0].sourceMaskX = (int16_t)receipt.destinationX;
        scene->primitives[0].sourceMaskY = (int16_t)receipt.destinationY;
    }
    if (compositeProbe) {
        unsigned short doorThing = F0511_DUNGEON_GetSquareFirstThing_Compat(
            state->world.dungeon, state->world.things, 1, 6, 1);
        const struct DungeonDoor_Compat* door;
        if (THING_GET_TYPE(doorThing) != THING_TYPE_DOOR ||
            THING_GET_INDEX(doorThing) >= (unsigned)state->world.things->doorCount ||
            state->world.dungeon->tiles[1].squareData[
                6 * state->world.dungeon->maps[1].height + 1] != 0x98u)
            goto done;
        door = &state->world.things->doors[THING_GET_INDEX(doorThing)];
        if (!door->button || !door->vertical || doorThing != 0x0014u)
            goto done;
        buttonAsset = M11_AssetLoader_Load(&state->assetLoader, 315);
        if (!buttonAsset || buttonAsset->width != 16 ||
            buttonAsset->height != 19) goto done;
        for (y = 0; y < 19; ++y) for (x = 0; x < 16; ++x) {
            unsigned index = buttonAsset->pixels[y * 16 + x] & 15u;
            size_t at = ((size_t)y * 16u + (size_t)x) * 4u;
            unsigned finalIndex = sourceFrame[(71 + y) * 320 + 163 + x];
            memcpy(buttonRgba + at, rgb[16u + index], 3u);
            buttonRgba[at + 3u] = index == 10u ? 0u : 255u;
            if (index != 10u) {
                ++buttonSourceOpaque;
                buttonSourceSurviving += finalIndex == 16u + index;
            }
        }
        if (!dm1_modern_source_creature_from_pc34_rect(&camera, 0.501f,
                163, 71, 16, 19, 0, &buttonTexture, &buttonPrimitive)) goto done;
        buttonPrimitive.kind = DM1_MODERN_ITEM;
        buttonPrimitive.materialId = 14;
        scene->materials[14].baseColor[0] = 1.0f;
        scene->materials[14].baseColor[1] = 1.0f;
        scene->materials[14].baseColor[2] = 1.0f;
        scene->materials[14].roughness = 1.0f;
        if (!dm1_modern_scene_add_primitive(scene, &buttonPrimitive)) goto done;
    }
    if (itemSceneProbe || frameSceneProbe) {
        M11_Dm1FloorItemHostPresentationReceipt item = {0};
        unsigned int itemW = 0, itemH = 0;
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&item);
        if (!item.valid || item.sourceThing != 0xdc1du ||
            item.sourceMapIndex != 1 || item.sourceMapX != 6 ||
            item.sourceMapY != 3 || item.sourceCell != 3 ||
            item.graphicsId != 500 || item.destinationX != 110 ||
            item.destinationY != 99 || item.destinationW != 17 ||
            item.destinationH != 3 ||
            !M11_GameView_CopyDm1FloorItemProjectedRgba(state, itemRgba,
                sizeof(itemRgba), &itemW, &itemH) ||
            itemW != 17u || itemH != 3u ||
            !dm1_modern_source_creature_from_pc34_rect(&camera, 3.0f,
                110, 99, 17, 3, 0, &itemTexture, &itemPrimitive)) goto done;
        itemPrimitive.kind = DM1_MODERN_ITEM;
        itemPrimitive.materialId = 13;
        scene->materials[13].baseColor[0] = 1.0f;
        scene->materials[13].baseColor[1] = 1.0f;
        scene->materials[13].baseColor[2] = 1.0f;
        scene->materials[13].roughness = 1.0f;
        if (!dm1_modern_scene_add_primitive(scene, &itemPrimitive)) goto done;
    }
    if (frameSceneProbe) {
        DM1_CenterDoorHostMaterialReceiptPc34 plan = {0};
        Dm1ModernT447DoorProbeResult door = {0};
        frameOwned = malloc(320u * 200u);
        if (!frameOwned ||
            !dm1_modern_t447_door_probe(state, &door, frameOwned, 320u * 200u) ||
            !dm1_v1_center_door_host_material_receipt_pc34(
                0, 0, 1, 248, &plan) || plan.frameCount != 3)
            goto done;
        scene->materials[15].baseColor[0] = 1.0f;
        scene->materials[15].baseColor[1] = 1.0f;
        scene->materials[15].baseColor[2] = 1.0f;
        scene->materials[15].roughness = 1.0f;
        for (int i = 0; i < 3; ++i) {
            const DM1_CenterDoorBlitPc34 *blit = &plan.blits[i];
            const M11_AssetSlot *asset = M11_AssetLoader_Load(
                &state->assetLoader, (unsigned)door.graphic[i]);
            if (!asset || !asset->pixels ||
                blit->graphicIndex != door.graphic[i] ||
                blit->width != door.width[i] ||
                blit->height != door.height[i] ||
                blit->srcX < 0 || blit->srcY < 0 ||
                blit->srcX + blit->width > asset->width ||
                blit->srcY + blit->height > asset->height)
                goto done;
            for (int fy = 0; fy < blit->height; ++fy)
                for (int fx = 0; fx < blit->width; ++fx) {
                    int sourceX = blit->srcX +
                        (i == 2 ? blit->width - 1 - fx : fx);
                    unsigned index = asset->pixels[
                        (blit->srcY + fy) * asset->width + sourceX] & 15u;
                    size_t at = ((size_t)fy * blit->width + fx) * 4u;
                    memcpy(frameRgba[i] + at, rgb[16u + index], 3u);
                    frameRgba[i][at + 3u] = index == 10u ? 0u : 255u;
                }
            frameTexture[i] = (Dm1ModernTexture){frameRgba[i],
                blit->width, blit->height, blit->width * 4};
            if (!dm1_modern_source_creature_from_pc34_rect(
                    &camera, 0.502f, door.x[i], door.y[i],
                    door.width[i], door.height[i], 0,
                    &frameTexture[i], &framePrimitive[i]))
                goto done;
            framePrimitive[i].kind = DM1_MODERN_ITEM;
            framePrimitive[i].materialId = 15;
            if (!dm1_modern_scene_add_primitive(scene, &framePrimitive[i]))
                goto done;
        }
    }
    modern.width = W;
    modern.height = H;
    modern.hdrRgb = calloc((size_t)W * H * 3u, sizeof(float));
    modern.depth = calloc((size_t)W * H, sizeof(float));
    modern.normalXyz = calloc((size_t)W * H * 3u, sizeof(float));
    modern.velocityXy = calloc((size_t)W * H * 2u, sizeof(float));
    modern.materialId = calloc((size_t)W * H, sizeof(unsigned short));
    if (!modern.hdrRgb || !modern.depth || !modern.normalXyz ||
        !modern.velocityXy || !modern.materialId ||
        !dm1_modern_scene_render(scene, &camera, &modern)) goto done;
    modernRgba = malloc((size_t)W * H * 4u);
    if (!modernRgba ||
        !dm1_modern_tonemap_rgba8(&modern, modernRgba, W * 4, 1.0f))
        goto done;
    for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
        int sourceX = x / 2 - receipt.destinationX;
        int sourceY = y / 2 + 33 - receipt.destinationY;
        int expected = sourceX >= 0 && sourceX < SW &&
            sourceY >= 0 && sourceY < SH &&
            sprite[((size_t)sourceY * SW + (size_t)sourceX) * 4u + 3u] != 0;
        int actual = modern.materialId[(size_t)y * W + (size_t)x] == 6;
        if (actual) ++modernOpaque;
        if (expected != actual) ++maskMismatch;
        if (expected) {
            size_t sourceAt = ((size_t)sourceY * SW + (size_t)sourceX) * 4u;
            size_t modernAt = ((size_t)y * W + (size_t)x) * 4u;
            int channel;
            for (channel = 0; channel < 3; ++channel)
                rgbError += (unsigned long long)abs(
                    (int)sprite[sourceAt + (size_t)channel] -
                    (int)modernRgba[modernAt + (size_t)channel]);
        }
        if (compositeProbe) {
            int buttonX = x / 2 - 163;
            int buttonY = y / 2 + 33 - 71;
            int buttonExpected = buttonX >= 0 && buttonX < 16 &&
                buttonY >= 0 && buttonY < 19 &&
                buttonRgba[((size_t)buttonY * 16u + buttonX) * 4u + 3u] != 0;
            int buttonActual = modern.materialId[(size_t)y * W + x] == 14;
            buttonModernOpaque += buttonActual;
            buttonMaskMismatch += buttonExpected != buttonActual;
        }
        if (itemSceneProbe || frameSceneProbe) {
            int itemX = x / 2 - 110;
            int itemY = y / 2 + 33 - 99;
            int itemAlpha = itemX >= 0 && itemX < 17 &&
                itemY >= 0 && itemY < 3 &&
                itemRgba[((size_t)itemY * 17u + itemX) * 4u + 3u] != 0;
            int expected = itemAlpha && !(
                sourceX >= 0 && sourceX < SW && sourceY >= 0 &&
                sourceY < SH &&
                sprite[((size_t)sourceY * SW + sourceX) * 4u + 3u] != 0);
            int actual = modern.materialId[(size_t)y * W + x] == 13;
            itemModernOpaque += actual;
            itemMaskMismatch += expected != actual;
        }
        if (frameSceneProbe) {
            int sx = x / 2, sy = y / 2 + 33;
            int expected = frameOwned[(size_t)sy * 320u + sx] != 0;
            int actual = modern.materialId[(size_t)y * W + x] == 15;
            frameModernOpaque += actual;
            frameMaskMismatch += expected != actual;
        }
    }
    if (compositeProbe) {
        Dm1ModernPrimitive swap;
        orderMask = malloc((size_t)W * H * sizeof(*orderMask));
        if (!orderMask || scene->primitiveCount !=
            (frameSceneProbe ? 6 : (itemSceneProbe ? 3 : 2))) goto done;
        memcpy(orderMask, modern.materialId, (size_t)W * H * sizeof(*orderMask));
        swap = scene->primitives[0];
        scene->primitives[0] = scene->primitives[scene->primitiveCount - 1];
        scene->primitives[scene->primitiveCount - 1] = swap;
        if (!dm1_modern_scene_render(scene, &camera, &modern)) goto done;
        for (x = 0; x < W * H; ++x)
            orderMismatch += orderMask[x] != modern.materialId[x];
        swap = scene->primitives[0];
        scene->primitives[0] = scene->primitives[scene->primitiveCount - 1];
        scene->primitives[scene->primitiveCount - 1] = swap;
    }
#ifdef FIRESTAFF_T447_GL
    if (frameSceneProbe && !verify_t447_frame_gpu(scene, &camera, &modern,
            1, NULL))
        goto done;
    if (frameSceneProbe && scene->primitives[0].sourceMummyExtrusion) {
        Dm1ModernCamera sideCamera = camera;
        sideCamera.yawRadians -= 0.25f;
        sideCamera.previousYawRadians = sideCamera.yawRadians;
        if (!dm1_modern_scene_render(scene, &sideCamera, &modern) ||
            !verify_t447_frame_gpu(scene, &sideCamera, &modern, 0, NULL) ||
            !dm1_modern_scene_render(scene, &camera, &modern)) goto done;
    }
#endif
    beforeOverlay = malloc((size_t)W * H * 4u);
    if (!beforeOverlay) goto done;
    memcpy(beforeOverlay, modernRgba, (size_t)W * H * 4u);
    start = clock();
    for (x = 0; x < 1000; ++x)
        overlayWritten = overlay_public_mummy_source_color(modernRgba, sprite);
    overlayMs = 1000.0 * (double)(clock() - start) /
        (CLOCKS_PER_SEC * 1000.0);
    for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
        int sourceX = x / 2 - receipt.destinationX;
        int sourceY = y / 2 + 33 - receipt.destinationY;
        int covered = sourceX >= 0 && sourceX < SW &&
            sourceY >= 0 && sourceY < SH &&
            sprite[((size_t)sourceY * SW + (size_t)sourceX) * 4u + 3u] != 0;
        size_t at = ((size_t)y * W + (size_t)x) * 4u;
        if (covered) {
            size_t sourceAt = ((size_t)sourceY * SW + sourceX) * 4u;
            if (memcmp(modernRgba + at, sprite + sourceAt, 3u) ||
                modernRgba[at + 3u] != 255u) ++overlayMismatch;
        } else if (memcmp(modernRgba + at, beforeOverlay + at, 4u))
            ++outsideChanged;
    }
    start = clock();
    for (x = 0; x < 20; ++x)
        if (!dm1_modern_scene_render(scene, &camera, &modern)) goto done;
    printf("PUBLIC_MUMMY_MODERN_ART tick=%u source=%u/%u modern=%u expected=%u "
           "mask_mismatch=%u sprite_rgb_mae=%.3f "
           "overlay_rgb_mismatch=%u outside_changed=%u overlay_written=%u "
           "overlay_ms=%.4f warm_cpu_ms=%.3f button_source=%u/%u "
           "button_modern=%u button_mask_mismatch=%u "
           "item_modern=%u item_mask_mismatch=%u frame_modern=%u "
           "frame_mask_mismatch=%u order_mismatch=%u "
           "button_overlap=0\n",
           state->world.gameTick, sourceSurviving, sourceOpaque,
           modernOpaque, sourceOpaque * 4u, maskMismatch,
           modernOpaque ? (double)rgbError / (modernOpaque * 3u) : 0.0,
           overlayMismatch, outsideChanged, overlayWritten, overlayMs,
           1000.0 * (double)(clock() - start) / (CLOCKS_PER_SEC * 20.0),
           buttonSourceSurviving, buttonSourceOpaque,
           buttonModernOpaque, buttonMaskMismatch,
           itemModernOpaque, itemMaskMismatch,
           frameModernOpaque, frameMaskMismatch, orderMismatch);
    /* F0110 G315's final button region x163..170 is disjoint from the
     * source Mummy rectangle x80..143; layering still needs its own art. */
    ok = sourceOpaque == 1880u && sourceSurviving == sourceOpaque &&
         modernOpaque == sourceOpaque * 4u && maskMismatch == 0u &&
         overlayWritten == modernOpaque && !overlayMismatch && !outsideChanged &&
         (!compositeProbe || (buttonSourceOpaque == 60u &&
             buttonSourceSurviving == buttonSourceOpaque &&
             buttonModernOpaque == 240u && buttonMaskMismatch == 0u &&
             orderMismatch == 0u)) &&
         (!(itemSceneProbe || frameSceneProbe) || (itemModernOpaque == 16u &&
             itemMaskMismatch == 0u)) &&
         (!frameSceneProbe || (frameModernOpaque == 4916u * 4u &&
             frameMaskMismatch == 0u)) &&
         receipt.destinationX + SW <= 163;
    if (frameSceneProbe && ok && !measure_t447_full_grid(state, scene,
            &camera, &modern, modernRgba, sourceFrame, rgb, orderMask))
        ok = 0;
done:
    free(frameOwned);
    free(modern.hdrRgb); free(modern.depth); free(modern.normalXyz);
    free(modern.velocityXy); free(modern.materialId);
    free(modernRgba); free(beforeOverlay); free(orderMask);
    free(scene);
    return ok;
}

static int verify_next_public_mummy_source_frame(
    M11_GameViewState* state, RuntimeEventAudit* audit)
{
    unsigned char frame[320u * 200u];
    unsigned char sprite[224u * 136u * 4u];
    unsigned char firstSprite[64u * 82u * 4u];
    uint8_t rgb[256][3];
    M11_Dm1CreatureHostPresentationReceipt first = {0}, current = {0};
    unsigned int width = 0, height = 0, opaque = 0, matching = 0, banked = 0;
    unsigned int firstW = 0, firstH = 0;
    int step, x, y, t448Exact = 0;
    if (!state || !audit || state->world.gameTick != 447u) return 0;
    memset(frame, 0, sizeof(frame));
    M11_GameView_Draw(state, frame, 320, 200);
    M11_GameView_GetDm1CreatureHostPresentationReceipt(&first);
    {
        M11_Dm1FloorItemHostPresentationReceipt item = {0};
        unsigned char itemRgba[224u * 136u * 4u];
        unsigned int itemW = 0, itemH = 0;
        int copied;
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&item);
        copied = M11_GameView_CopyDm1FloorItemProjectedRgba(
            state, itemRgba, sizeof(itemRgba), &itemW, &itemH);
        printf("PUBLIC_MUMMY_ITEM tick=%u valid=%d thing=0x%04x "
               "map=%d cell=(%d,%d,%d) graphic=%d rect=(%d,%d,%d,%d) "
               "copied=%d size=(%u,%u)\n",
               state->world.gameTick, item.valid, item.sourceThing,
               item.sourceMapIndex, item.sourceMapX, item.sourceMapY,
               item.sourceCell, item.graphicsId, item.destinationX,
               item.destinationY, item.destinationW, item.destinationH,
               copied, itemW, itemH);
    }
    printf("PUBLIC_MUMMY_FIRST_FRAME tick=%u valid=%d owner=0x%04x graphic=%d "
           "rect=(%d,%d,%d,%d) mirror=%d palette=%08x\n",
           state->world.gameTick, first.valid, first.groupThing,
           first.graphicsId, first.destinationX, first.destinationY,
           first.destinationW, first.destinationH, first.mirrored,
           first.paletteChecksum);
    if (!first.valid || first.groupThing != 0x10a9u ||
        first.graphicsId != 613 || first.destinationX != 80 ||
        first.destinationY != 62 || first.destinationW != 64 ||
        first.destinationH != 82 ||
        !M11_GameView_CopyDm1CreatureProjectedRgba(
            state, firstSprite, sizeof(firstSprite), &firstW, &firstH) ||
        firstW != 64u || firstH != 82u) return 0;
    for (step = 1; step <= 64; ++step) {
        audited_idle_tick(state, audit);
        if (state->partyDead || state->world.partyDead) break;
        memset(frame, 0, sizeof(frame));
        M11_GameView_Draw(state, frame, 320, 200);
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&current);
        if (step <= 8 || step % 8 == 0)
            printf("PUBLIC_MUMMY_STEP tick=%u step=%d valid=%d owner=0x%04x "
                   "graphic=%d rect=(%d,%d,%d,%d) mirror=%d palette=%08x\n",
                   state->world.gameTick, step, current.valid,
                   current.groupThing, current.graphicsId,
                   current.destinationX, current.destinationY,
                   current.destinationW, current.destinationH,
                   current.mirrored, current.paletteChecksum);
        if (!current.valid || current.groupThing != 0x10a9u) continue;
        if (step != 1 && current.graphicsId == first.graphicsId &&
            current.destinationX == first.destinationX &&
            current.destinationY == first.destinationY &&
            current.destinationW == first.destinationW &&
            current.destinationH == first.destinationH &&
            current.mirrored == first.mirrored &&
            current.paletteChecksum == first.paletteChecksum) continue;
        if (current.destinationX < 0 || current.destinationY < 0 ||
            current.destinationW < 1 || current.destinationH < 1 ||
            current.destinationX + current.destinationW > 320 ||
            current.destinationY + current.destinationH > 200 ||
            !M11_GameView_CopyDm1CreatureProjectedRgba(
                state, sprite, sizeof(sprite), &width, &height) ||
            width != (unsigned int)current.destinationW ||
            height != (unsigned int)current.destinationH ||
            !M11_Render_CopyIndexedPaletteRgb8(rgb)) return 0;
        for (y = 0; y < (int)height; ++y) for (x = 0; x < (int)width; ++x) {
            size_t source = ((size_t)y * width + (size_t)x) * 4u;
            size_t target =
                (size_t)(current.destinationY + y) * 320u +
                (size_t)(current.destinationX + x);
            if (!sprite[source + 3u]) continue;
            ++opaque;
            if (!memcmp(sprite + source, rgb[frame[target]], 3u)) ++matching;
            if ((frame[target] & 0x10u) != 0u) ++banked;
        }
        printf("PUBLIC_MUMMY_T448_OR_CHANGED tick=%u step=%d owner=0x%04x "
               "graphic=%d rect=(%d,%d,%u,%u) mirror=%d palette=%08x "
               "opaque=%u matching=%u bank16=%u\n",
               state->world.gameTick, step, current.groupThing,
               current.graphicsId, current.destinationX,
               current.destinationY, width, height, current.mirrored,
               current.paletteChecksum, opaque, matching, banked);
        if (!opaque || matching != opaque || banked != opaque) return 0;
        if (step == 1) {
            t448Exact = state->world.gameTick == 448u &&
                current.graphicsId == first.graphicsId &&
                current.destinationX == first.destinationX &&
                current.destinationY == first.destinationY &&
                current.destinationW == first.destinationW &&
                current.destinationH == first.destinationH &&
                current.mirrored == first.mirrored &&
                current.paletteChecksum == first.paletteChecksum &&
                width == firstW && height == firstH &&
                memcmp(sprite, firstSprite, width * height * 4u) == 0;
            continue;
        }
        return 1;
    }
    puts("PUBLIC_MUMMY_IDLE_METADATA no change within 64 idle ticks");
    return t448Exact;
}

static int probe_legal_mummy_retreat(M11_GameViewState* state,
                                    RuntimeEventAudit* audit)
{
    static const M12_MenuInput moves[] = {
        M12_MENU_INPUT_STRAFE_RIGHT
    };
    unsigned char frame[320u * 200u];
    M11_Dm1CreatureHostPresentationReceipt receipt = {0};
    int step, tick;
    for (step = 0; step < 1; ++step) {
        M11_GameInputResult result = audited_input(state, moves[step], audit);
        printf("PUBLIC_MUMMY_RETREAT move=%d result=%d party=(%d,%d,%d) tick=%u hp=%u\n",
               step, result, state->world.party.mapX, state->world.party.mapY,
               state->world.party.direction, state->world.gameTick,
               state->world.party.champions[0].hp.current);
        if (state->partyDead || state->world.partyDead) return 1;
    }
    if (getenv("FIRESTAFF_DM1_T448_HOST_REJECTION_PROBE") ||
        getenv("FIRESTAFF_DM1_T448_HOST_TRIAL")) {
        uint8_t paletteRgb6[256][3];
        state->presentationMode = M12_PRESENTATION_V22_MODERN;
        if (M11_Render_Init(448, 272, M11_SCALE_2X) != M11_RENDER_OK ||
            !dm1_viewport_3d_build_pc34_indexed_palette_for_map(
                M11_GameView_GetDungeonPaletteIndex(state),
                &state->world.dungeon->maps[state->world.party.mapIndex],
                paletteRgb6) ||
            M11_Render_SetIndexedPaletteRgb6(paletteRgb6) != M11_RENDER_OK)
            return 0;
    }
    for (tick = 0; tick <= 80; ++tick) {
        memset(frame, 0, sizeof(frame));
        M11_GameView_Draw(state, frame, 320, 200);
        M11_GameView_GetDm1CreatureHostPresentationReceipt(&receipt);
        if (tick < 5 || tick % 8 == 0 ||
            (receipt.valid && receipt.groupThing == 0x10a9u))
            printf("PUBLIC_MUMMY_RETREAT tick=%u party=(%d,%d,%d) hp=%u "
                   "valid=%d owner=0x%04x graphic=%d rect=(%d,%d,%d,%d)\n",
                   state->world.gameTick, state->world.party.mapX,
                   state->world.party.mapY, state->world.party.direction,
                   state->world.party.champions[0].hp.current, receipt.valid,
                   receipt.groupThing, receipt.graphicsId,
                   receipt.destinationX, receipt.destinationY,
                   receipt.destinationW, receipt.destinationH);
        if (receipt.valid && receipt.groupThing == 0x10a9u &&
            (receipt.graphicsId != 613 || receipt.destinationX != 80 ||
             receipt.destinationY != 62 || receipt.destinationW != 64 ||
             receipt.destinationH != 82)) {
            unsigned char sprite[224u * 136u * 4u];
            unsigned char postBlit[224u * 136u];
            M11_Dm1CreatureOverdrawStage stages[64];
            unsigned int stageCount, stage;
            uint8_t rgb[256][3];
            unsigned int width = 0, height = 0, opaque = 0, matching = 0;
            unsigned int postWidth = 0, postHeight = 0;
            unsigned int postMatch = 0, postFinalMatch = 0;
            unsigned int mismatchBank16 = 0, mismatchOtherBank = 0;
            int mismatchMinX = 320, mismatchMaxX = -1;
            int mismatchMinY = 200, mismatchMaxY = -1;
            int x, y;
            if (!M11_GameView_CopyDm1CreatureProjectedRgba(
                    state, sprite, sizeof(sprite), &width, &height) ||
                !M11_Render_CopyIndexedPaletteRgb8(rgb) ||
                !M11_GameView_CopyDm1CreaturePostBlitIndexed(
                    state, postBlit, sizeof(postBlit), &postWidth, &postHeight) ||
                width != postWidth || height != postHeight ||
                width != (unsigned int)receipt.destinationW ||
                height != (unsigned int)receipt.destinationH) return 0;
            for (y = 0; y < (int)height; ++y) for (x = 0; x < (int)width; ++x) {
                size_t source = ((size_t)y * width + (size_t)x) * 4u;
                size_t target = (size_t)(receipt.destinationY + y) * 320u +
                    (size_t)(receipt.destinationX + x);
                if (!sprite[source + 3u]) continue;
                ++opaque;
                if (!memcmp(sprite + source,
                        rgb[0x10u | (postBlit[(size_t)y * width + x] & 15u)],
                        3u)) ++postMatch;
                if (!memcmp(rgb[0x10u | (postBlit[(size_t)y * width + x] & 15u)],
                        rgb[frame[target]], 3u)) ++postFinalMatch;
                if (!memcmp(sprite + source, rgb[frame[target]], 3u)) ++matching;
                else {
                    int px = receipt.destinationX + x;
                    int py = receipt.destinationY + y;
                    if (frame[target] & 0x10u) ++mismatchBank16;
                    else ++mismatchOtherBank;
                    if (px < mismatchMinX) mismatchMinX = px;
                    if (px > mismatchMaxX) mismatchMaxX = px;
                    if (py < mismatchMinY) mismatchMinY = py;
                    if (py > mismatchMaxY) mismatchMaxY = py;
                }
            }
            stageCount = M11_GameView_CopyDm1CreatureOverdrawStages(
                state, stages, 64u);
            for (stage = 0; stage < stageCount; ++stage)
                printf("PUBLIC_MUMMY_RETREAT_OVERDRAW phase=%d square=%d changed=%u\n",
                       stages[stage].phase, stages[stage].square,
                       stages[stage].changedOpaquePixels);
            printf("PUBLIC_MUMMY_RETREAT_POST_BLIT source_match=%u final_match=%u\n",
                   postMatch, postFinalMatch);
            printf("PUBLIC_MUMMY_RETREAT_MISMATCH bank16=%u other=%u bbox=(%d,%d)..(%d,%d)\n",
                   mismatchBank16, mismatchOtherBank, mismatchMinX,
                   mismatchMinY, mismatchMaxX, mismatchMaxY);
            printf("PUBLIC_MUMMY_RETREAT_PARITY tick=%u graphic=%d "
                   "rect=(%d,%d,%u,%u) mirror=%d palette=%08x "
                   "opaque=%u matching=%u\n", state->world.gameTick,
                   receipt.graphicsId, receipt.destinationX,
                   receipt.destinationY, width, height, receipt.mirrored,
                   receipt.paletteChecksum, opaque, matching);
            if (getenv("FIRESTAFF_DM1_T448_HOST_TRIAL")) {
#ifdef FIRESTAFF_T447_GL
                return verify_t448_host_trial(state, frame);
#else
                return 0;
#endif
            }
            if (getenv("FIRESTAFF_DM1_T448_HOST_REJECTION_PROBE")) {
                int admitted;
                const M11_AssetSlot *button = M11_AssetLoader_Load(
                    &state->assetLoader, 315u);
                unsigned char changed[320u * 200u];
                unsigned char originalButton[16u * 19u];
                unsigned changedPixels = 0;
                if (!button || !button->pixels || button->width != 16u ||
                    button->height != 19u) return 0;
                memcpy(originalButton, button->pixels,
                    sizeof(originalButton));
                for (unsigned bi = 0; bi < sizeof(originalButton); ++bi)
                    if (button->pixels[bi] != 10u) button->pixels[bi] = 0u;
                M11_GameView_Draw(state, changed, 320, 200);
                memcpy(button->pixels, originalButton,
                    sizeof(originalButton));
                for (unsigned pi = 0; pi < sizeof(changed); ++pi)
                    changedPixels += frame[pi] != changed[pi];
                M11_GameView_Draw(state, frame, 320, 200);
                struct DungeonSensor_Compat *sensor =
                    &state->world.things->sensors[THING_GET_INDEX(0x8c03u)];
                unsigned char originalOrnament = sensor->ornamentOrdinal;
                unsigned sensorChangedPixels = 0;
                sensor->ornamentOrdinal = 0u;
                M11_GameView_Draw(state, changed, 320, 200);
                sensor->ornamentOrdinal = originalOrnament;
                for (unsigned pi = 0; pi < sizeof(changed); ++pi)
                    sensorChangedPixels += frame[pi] != changed[pi];
                M11_GameView_Draw(state, frame, 320, 200);
                unsigned nearbySensorCount = 0;
                unsigned nearbySensorChanged = 0;
                const struct DungeonMapDesc_Compat *map =
                    &state->world.dungeon->maps[state->world.party.mapIndex];
                for (int mz = 1; mz <= 5 && mz < map->height; ++mz)
                    for (int mx = 0; mx < map->width; ++mx) {
                        if (abs(mx - 5) > mz + 1) continue;
                        unsigned char square = state->world.dungeon->tiles[
                            state->world.party.mapIndex].squareData[
                                mx * map->height + mz];
                        if (((square & DUNGEON_SQUARE_MASK_TYPE) >> 5) !=
                            DUNGEON_ELEMENT_WALL) continue;
                        unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                            state->world.dungeon, state->world.things,
                            state->world.party.mapIndex, mx, mz);
                        for (int link = 0; link < 64 && thing != THING_NONE &&
                             thing != THING_ENDOFLIST; ++link) {
                            if (THING_GET_TYPE(thing) == THING_TYPE_SENSOR) {
                                struct DungeonSensor_Compat *nearby =
                                    &state->world.things->sensors[THING_GET_INDEX(thing)];
                                unsigned char saved = nearby->ornamentOrdinal;
                                unsigned different = 0;
                                nearby->ornamentOrdinal = saved == 0u ? 1u : 0u;
                                M11_GameView_Draw(state, changed, 320, 200);
                                nearby->ornamentOrdinal = saved;
                                for (unsigned pi = 0; pi < sizeof(changed); ++pi)
                                    different += frame[pi] != changed[pi];
                                ++nearbySensorCount;
                                nearbySensorChanged += different;
                                printf("T448_NEAR_SENSOR cell=(%d,%d) thing=%04x "
                                       "type=%u ornament=%u changed=%u\n",
                                       mx, mz, thing, nearby->sensorType,
                                       saved, different);
                            }
                            thing = F0512_DUNGEON_GetThingNext_Compat(
                                state->world.things, thing);
                        }
                    }
                M11_GameView_Draw(state, frame, 320, 200);
                struct DungeonWeapon_Compat *wallWeapon =
                    &state->world.things->weapons[THING_GET_INDEX(0x144cu)];
                unsigned char originalWeaponType = wallWeapon->type;
                unsigned weaponChangedPixels = 0;
                wallWeapon->type = originalWeaponType == 0u ? 1u : 0u;
                M11_GameView_Draw(state, changed, 320, 200);
                wallWeapon->type = originalWeaponType;
                for (unsigned pi = 0; pi < sizeof(changed); ++pi)
                    weaponChangedPixels += frame[pi] != changed[pi];
                M11_GameView_Draw(state, frame, 320, 200);
                unsigned char doorSquare = state->world.dungeon->tiles[
                    state->world.party.mapIndex].squareData[6 * map->height + 1];
                unsigned char weaponSquare = state->world.dungeon->tiles[
                    state->world.party.mapIndex].squareData[6 * map->height + 4];
                unsigned short doorThing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                    state->world.dungeon, state->world.things,
                    state->world.party.mapIndex, 6, 1);
                M11_Dm1WallSensorDrawFrameReceipt sensors = {0};
                M11_Dm1FloorItemHostPresentationReceipt alcove = {0};
                M11_GameView_GetDm1WallSensorDrawFrameReceipt(&sensors);
                M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&alcove);
                admitted = M11_MainLoop_TestPresentDm1ModernScene(state, frame);
                printf("T448_HOST_GUARD admitted=%d button_pixels=%u "
                       "sensor_pixels=%u nearby=%u/%u sensor_draws=%d "
                       "weapon_pixels=%u weapon_type=%u alcove=(%d,%04x) "
                       "door=(%02x,%04x)\n",
                       admitted, changedPixels, sensorChangedPixels,
                       nearbySensorCount, nearbySensorChanged,
                       sensors.count, weaponChangedPixels, originalWeaponType,
                       alcove.valid, alcove.sourceThing, doorSquare, doorThing);
                return !admitted && changedPixels == 0u &&
                    sensors.valid && !sensors.overflow && sensors.count == 0 &&
                    sensors.mapIndex == state->world.party.mapIndex &&
                    sensors.partyX == state->world.party.mapX &&
                    sensors.partyY == state->world.party.mapY &&
                    sensors.direction == state->world.party.direction &&
                    originalOrnament == 12u && sensorChangedPixels == 0u &&
                    nearbySensorCount == 4u && nearbySensorChanged == 0u &&
                    weaponSquare == 0x10u && originalWeaponType == 9u &&
                    weaponChangedPixels == 0u &&
                    (!alcove.valid || alcove.sourceThing != 0x144cu) &&
                    doorSquare == 0x98u && doorThing == 0x0014u &&
                    state->world.things->doors[THING_GET_INDEX(doorThing)].button &&
                    opaque == 1880u && matching == 970u;
            }
            if (getenv("FIRESTAFF_DM1_T448_WALL_WRITER_PROBE")) {
                unsigned char writers[224u * 136u];
                unsigned wallDifferent = 0, wallSame = 0, creature = 0;
                unsigned unknown = 0;
                if (!M11_GameView_CopyDm1CreatureWallWriters(
                        state, writers, sizeof(writers))) return 0;
                for (int sy = 0; sy < (int)height; ++sy)
                    for (int sx = 0; sx < (int)width; ++sx) {
                        size_t local = ((size_t)sy * width + (size_t)sx) * 4u;
                        size_t target = (size_t)(receipt.destinationY + sy) *
                            320u + (size_t)(receipt.destinationX + sx);
                        size_t owner = (size_t)(receipt.destinationY - 33 + sy) *
                            224u + (size_t)(receipt.destinationX + sx);
                        if (!sprite[local + 3u]) continue;
                        if (writers[owner] == 1u) {
                            if (memcmp(sprite + local, rgb[frame[target]], 3u))
                                ++wallDifferent;
                            else ++wallSame;
                        } else if (writers[owner] == 2u) ++creature;
                        else ++unknown;
                    }
                printf("T448_WALL_WRITERS wall_different=%u wall_same=%u "
                       "creature=%u unknown=%u\n", wallDifferent,
                       wallSame, creature, unknown);
                /* The later wall writes every opaque G613 pixel. Palette
                 * equality hides 970 writes in an RGB-only comparison. */
                return wallDifferent == 910u && wallSame == 970u &&
                    creature == 0u && unknown == 0u;
            }
            if (getenv("FIRESTAFF_DM1_MUMMY_MESH_RETREAT_GPU_PROBE")) {
                int rawOk = state->world.gameTick == 448u &&
                    state->world.party.mapX == 5 &&
                    state->world.party.mapY == 0 &&
                    state->world.party.direction == 2 &&
                    receipt.groupThing == 0x10a9u &&
                    receipt.graphicsId == 613 && !receipt.mirrored &&
                    opaque == 1880u && matching == 970u &&
                    postMatch == opaque && postFinalMatch == matching &&
                    verify_retreat_mummy_mesh(state, &receipt,
                        sprite, width, height);
                return rawOk;
            }
            return state->world.gameTick == 448u &&
                state->world.party.mapX == 5 && state->world.party.mapY == 0 &&
                state->world.party.direction == 2 &&
                receipt.sourceMapIndex == 1 && receipt.sourceMapX == 6 &&
                receipt.sourceMapY == 1 && receipt.graphicsId == 613 &&
                receipt.destinationX == 47 && receipt.destinationY == 62 &&
                width == 64u && height == 82u && !receipt.mirrored &&
                /* F0115 D1 copies all sixteen source indices directly. */
                receipt.paletteChecksum == 0xc8fff215u &&
                opaque == 1880u && postMatch == opaque &&
                postFinalMatch == 970u && matching == postFinalMatch &&
                mismatchBank16 == 910u && mismatchOtherBank == 0u &&
                mismatchMinX == 55 && mismatchMaxX == 103 &&
                mismatchMinY == 63 && mismatchMaxY == 143 &&
                stageCount == 1u && stages[0].phase == 4 &&
                stages[0].square == 15 &&
                stages[0].changedOpaquePixels == 1261u;
        }
        if (state->partyDead || state->world.partyDead) break;
        audited_idle_tick(state, audit);
    }
    return 1;
}

/* Match main_loop_m11.c's material and velocity diagnostics at the
 * lower-right sample of each 2x2 block. Verify the entire HUD separately. */
static size_t projectile_host_sample(int x, int y)
{
    return ((size_t)(y * 2 + 1) * 1280u + x * 2 + 1) * 4u;
}

static unsigned projectile_hud_changes(const uint8_t *host, const uint8_t *epx)
{
    unsigned changed = 0;
    for (int y = 0; y < 800; ++y)
        for (int x = 0; x < 1280; ++x)
            if (x >= 896 || y < 132 || y >= 676)
                changed += memcmp(host + ((size_t)y * 1280u + x) * 4u,
                    epx + ((size_t)(y / 2) * 640u + x / 2) * 4u, 4u) != 0;
    return changed;
}

static int verify_public_projectile_modern_scene(
    M11_GameViewState* state, const unsigned char* classic,
    const M11_Dm1ProjectileHostPresentationReceipt* projectile,
    const unsigned char* projectileRgba, unsigned int projectileW,
    unsigned int projectileH)
{
    enum { W = 448, H = 272, CW = 64, CH = 82 };
    unsigned char creatureRgba[CW * CH * 4u];
    unsigned char buttonRgba[16u * 19u * 4u];
    uint8_t rgb[256][3];
    M11_Dm1CreatureHostPresentationReceipt creature = {0};
    M11_Dm1FloorItemHostPresentationReceipt item = {0};
    const M11_AssetSlot* buttonAsset = NULL;
    Dm1ModernTexture projectileTexture = {
        projectileRgba, (int)projectileW, (int)projectileH,
        (int)projectileW * 4};
    Dm1ModernTexture creatureTexture = {creatureRgba, CW, CH, CW * 4};
    Dm1ModernTexture buttonTexture = {buttonRgba, 16, 19, 16 * 4};
    Dm1ModernCamera camera = {0};
    Dm1ModernPrimitive projectilePrimitive = {0}, creaturePrimitive = {0};
    Dm1ModernPrimitive buttonPrimitive = {0};
    Dm1ModernScene* scene = NULL;
    Dm1ModernFrame modern = {0};
    unsigned char* tonemapped = NULL;
    unsigned int cw = 0, ch = 0;
    unsigned int sourceOpaque = 0, sourceMatching = 0;
    unsigned int modernOpaque = 0, maskMismatch = 0, creatureMismatch = 0;
    unsigned int postToneMismatch = 0, overlap = 0;
    unsigned int buttonOpaque = 0, buttonMismatch = 0;
    unsigned int itemOpaque = 0;
    unsigned long long colorError = 0;
    clock_t start;
    int x, y, ok = 0;
    if (!state || !classic || !projectile || !projectileRgba ||
        !((projectileW == 64u && projectileH == 16u) ||
          (projectileW == 54u && projectileH == 13u)) ||
        !M11_Render_CopyIndexedPaletteRgb8(rgb)) return 0;
    M11_GameView_GetDm1CreatureHostPresentationReceipt(&creature);
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&item);
    if (!creature.valid || creature.groupThing != 0x10a9u ||
        creature.graphicsId != 613 || creature.destinationX != 80 ||
        creature.destinationY != 62 || creature.destinationW != CW ||
        creature.destinationH != CH ||
        !M11_GameView_CopyDm1CreatureProjectedRgba(state, creatureRgba,
            sizeof(creatureRgba), &cw, &ch) || cw != CW || ch != CH ||
        item.valid) return 0;
    /* DUNVIEW.C:4923 excludes the far half of D3C. The scroll is still
     * on (6,3), but its absolute cell 3 is relative cell 1 facing south. */
    unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
        state->world.dungeon, state->world.things, 1, 6, 3);
    for (int n = 0; n < 64 && thing != THING_NONE && thing != THING_ENDOFLIST &&
         thing != 0xdc1du; ++n)
        thing = F0512_DUNGEON_GetThingNext_Compat(state->world.things, thing);
    if (thing != 0xdc1du) return 0;
    buttonAsset = M11_AssetLoader_Load(&state->assetLoader, 315);
    if (!buttonAsset || buttonAsset->width != 16 ||
        buttonAsset->height != 19 || !buttonAsset->pixels) return 0;
    for (y = 0; y < 19; ++y) for (x = 0; x < 16; ++x) {
        unsigned index = buttonAsset->pixels[y * 16 + x] & 15u;
        size_t at = ((size_t)y * 16u + x) * 4u;
        memcpy(buttonRgba + at, rgb[16u + index], 3u);
        buttonRgba[at + 3u] = index == 10u ? 0u : 255u;
    }
    scene = calloc(1, sizeof(*scene));
    if (!scene) goto done;
    dm1_modern_scene_init(scene);
    scene->materials[6].baseColor[0] = 1.0f;
    scene->materials[6].baseColor[1] = 1.0f;
    scene->materials[6].baseColor[2] = 1.0f;
    scene->materials[15].baseColor[0] = 1.0f;
    scene->materials[15].baseColor[1] = 1.0f;
    scene->materials[15].baseColor[2] = 1.0f;
    for (x = 13; x <= 14; ++x) {
        scene->materials[x].baseColor[0] = 1.0f;
        scene->materials[x].baseColor[1] = 1.0f;
        scene->materials[x].baseColor[2] = 1.0f;
    }
    camera.x = 6.5f;
    camera.z = 0.5f;
    camera.yawRadians = 1.570796327f;
    camera.fieldOfViewRadians = 1.10f;
    if (!dm1_modern_source_creature_from_pc34_rect(&camera, 1.0f,
            creature.destinationX, creature.destinationY, CW, CH, 10,
            &creatureTexture, &creaturePrimitive) ||
        !dm1_modern_scene_add_primitive(scene, &creaturePrimitive) ||
        !dm1_modern_source_creature_from_pc34_rect(&camera, 0.25f,
            projectile->destinationX, projectile->destinationY,
            (int)projectileW, (int)projectileH, 0,
            &projectileTexture, &projectilePrimitive)) goto done;
    projectilePrimitive.kind = DM1_MODERN_ITEM;
    projectilePrimitive.materialId = 15;
    if (!dm1_modern_scene_add_primitive(scene, &projectilePrimitive)) goto done;
    if (!dm1_modern_source_creature_from_pc34_rect(&camera, 0.501f,
            163, 71, 16, 19, 0, &buttonTexture, &buttonPrimitive)) goto done;
    buttonPrimitive.kind = DM1_MODERN_ITEM;
    buttonPrimitive.materialId = 14;
    if (!dm1_modern_scene_add_primitive(scene, &buttonPrimitive)) goto done;
    modern.width = W;
    modern.height = H;
    modern.hdrRgb = calloc((size_t)W * H * 3u, sizeof(float));
    modern.depth = calloc((size_t)W * H, sizeof(float));
    modern.normalXyz = calloc((size_t)W * H * 3u, sizeof(float));
    modern.velocityXy = calloc((size_t)W * H * 2u, sizeof(float));
    modern.materialId = calloc((size_t)W * H, sizeof(uint16_t));
    tonemapped = malloc((size_t)W * H * 4u);
    if (!modern.hdrRgb || !modern.depth || !modern.normalXyz ||
        !modern.velocityXy || !modern.materialId || !tonemapped ||
        !dm1_modern_scene_render(scene, &camera, &modern) ||
        !dm1_modern_tonemap_rgba8(&modern, tonemapped, W * 4, 1.0f)) goto done;
    for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
        int px = x / 2 - projectile->destinationX;
        int py = y / 2 + 33 - projectile->destinationY;
        int cx = x / 2 - creature.destinationX;
        int cy = y / 2 + 33 - creature.destinationY;
        int projectileAlpha = px >= 0 && px < (int)projectileW &&
            py >= 0 && py < (int)projectileH &&
            projectileRgba[((size_t)py * projectileW + px) * 4u + 3u] != 0;
        int creatureAlpha = cx >= 0 && cx < CW && cy >= 0 && cy < CH &&
            creatureRgba[((size_t)cy * CW + cx) * 4u + 3u] != 0;
        int actualProjectile = modern.materialId[(size_t)y * W + x] == 15;
        int actualCreature = modern.materialId[(size_t)y * W + x] == 6;
        modernOpaque += actualProjectile;
        maskMismatch += projectileAlpha != actualProjectile;
        creatureMismatch += (creatureAlpha && !projectileAlpha) != actualCreature;
        overlap += projectileAlpha && creatureAlpha;
        {
            int bx = x / 2 - 163, by = y / 2 + 33 - 71;
            int buttonAlpha = bx >= 0 && bx < 16 && by >= 0 && by < 19 &&
                buttonRgba[((size_t)by * 16u + bx) * 4u + 3u] != 0;
            buttonOpaque += modern.materialId[(size_t)y * W + x] == 14;
            buttonMismatch += buttonAlpha !=
                (modern.materialId[(size_t)y * W + x] == 14);
            itemOpaque += modern.materialId[(size_t)y * W + x] == 13;
        }
        if (projectileAlpha) {
            size_t source = ((size_t)py * projectileW + px) * 4u;
            size_t target = ((size_t)y * W + x) * 4u;
            size_t classicAt = (size_t)(projectile->destinationY + py) * 320u +
                (size_t)(projectile->destinationX + px);
            int c;
            ++sourceOpaque;
            if (!memcmp(projectileRgba + source, rgb[classic[classicAt]], 3u))
                ++sourceMatching;
            for (c = 0; c < 3; ++c)
                colorError += (unsigned long long)abs(
                    (int)projectileRgba[source + (size_t)c] -
                    (int)tonemapped[target + (size_t)c]);
            memcpy(tonemapped + target, projectileRgba + source, 3u);
            postToneMismatch += memcmp(tonemapped + target,
                rgb[classic[classicAt]], 3u) != 0;
        }
    }
    start = clock();
    for (x = 0; x < 20; ++x)
        if (!dm1_modern_scene_render(scene, &camera, &modern)) goto done;
    printf("PUBLIC_PROJECTILE_MODERN source=%u/%u modern=%u expected=%u "
           "mask_mismatch=%u creature_mismatch=%u overlap=%u "
           "button=%u/%u item=%u "
           "tone_rgb_mae=%.3f post_tone_mismatch=%u warm_cpu_ms=%.3f\n",
           sourceMatching, sourceOpaque, modernOpaque, sourceOpaque,
           maskMismatch, creatureMismatch, overlap,
           buttonOpaque, buttonMismatch, itemOpaque,
           sourceOpaque ? (double)colorError / (sourceOpaque * 3u) : 0.0,
           postToneMismatch,
           1000.0 * (double)(clock() - start) / (CLOCKS_PER_SEC * 20.0));
    ok = sourceOpaque == (projectileW == 64u ? 638u : 441u) * 4u && sourceMatching == sourceOpaque &&
        modernOpaque == sourceOpaque && !maskMismatch && !creatureMismatch &&
        !postToneMismatch && buttonOpaque == 240u && !buttonMismatch &&
        itemOpaque == 0u;
    if(ok&&getenv("FIRESTAFF_DM1_PUBLIC_SPRITE_LUMINANCE_PROBE")){
        unsigned long long error[2][2]={{0}};
        unsigned channels[2]={0};
        int backends=1;
#ifdef FIRESTAFF_T447_GL
        Dm1ModernGl spriteGl={0};
        SDL_Window *spriteWindow=NULL;
        SDL_GLContext spriteContext=NULL;
        if(getenv("FIRESTAFF_DM1_PUBLIC_PROJECTILE_GL_PROBE")){
            if(!SDL_Init(SDL_INIT_VIDEO)||
               !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3)||
               !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3)||
               !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE)||
               !(spriteWindow=SDL_CreateWindow("Source sprite luminance",W,H,
                   SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN))||
               !(spriteContext=SDL_GL_CreateContext(spriteWindow))||
               !dm1_modern_gl_create(&spriteGl,W,H))ok=0;
            else backends=2;
        }
#endif
        for(int backend=0;backend<backends&&ok;backend++)
        for(int pass=0;pass<2&&ok;pass++){
            scene->primitives[1].sourceSpriteLuminance=(uint8_t)pass;
            int rendered;
#ifdef FIRESTAFF_T447_GL
            rendered=backend?dm1_modern_gl_render(&spriteGl,scene,&camera,&modern):
                dm1_modern_scene_render(scene,&camera,&modern);
#else
            rendered=dm1_modern_scene_render(scene,&camera,&modern);
#endif
            if(!rendered||
               !dm1_modern_tonemap_rgba8(&modern,tonemapped,W*4,1.0f)){ok=0;break;}
            for(int y=0;y<H;y++)for(int x=0;x<W;x++){
                size_t at=(size_t)y*W+x;
                int id=modern.materialId[at],sx,sy,sw,sh;
                const uint8_t *source;
                if(id==15){
                    sx=x/2-projectile->destinationX;
                    sy=y/2+33-projectile->destinationY;
                    sw=(int)projectileW;sh=(int)projectileH;source=projectileRgba;
                }else continue;
                if(sx<0||sy<0||sx>=sw||sy>=sh){ok=0;break;}
                size_t src=((size_t)sy*sw+sx)*4u;
                if(!source[src+3u]){ok=0;break;}
                for(int c=0;c<3;c++)
                    error[backend][pass]+=(unsigned)abs((int)tonemapped[at*4u+c]-source[src+c]);
                if(!pass)channels[backend]+=3;
            }
        }
        for(int backend=0;backend<backends;backend++){
            printf("PUBLIC_SPRITE_LUMINANCE backend=%s projectile=%.3f->%.3f channels=%u\n",
                   backend?"GL":"CPU",
                   channels[backend]?(double)error[backend][0]/channels[backend]:0,
                   channels[backend]?(double)error[backend][1]/channels[backend]:0,
                   channels[backend]);
            ok=ok&&channels[backend]&&error[backend][1]<error[backend][0];
        }
#ifdef FIRESTAFF_T447_GL
        if(spriteGl.state)dm1_modern_gl_destroy(&spriteGl);
        if(spriteContext)SDL_GL_DestroyContext(spriteContext);
        if(spriteWindow)SDL_DestroyWindow(spriteWindow);
#endif
    }
#ifdef FIRESTAFF_T447_GL
    if(ok&&getenv("FIRESTAFF_DM1_PUBLIC_PROJECTILE_MOTION_GPU_PROBE")){
        Dm1ModernPrimitive prior;
        camera.previousX=camera.x;camera.previousZ=camera.z;
        camera.previousYawRadians=camera.yawRadians;
        if(!dm1_modern_source_creature_from_pc34_rect(&camera,0.25f,
            projectile->destinationX-10,projectile->destinationY,
            (int)projectileW,(int)projectileH,0,&projectileTexture,&prior))ok=0;
        if(ok){
            scene->primitives[1].previousX=prior.x;
            scene->primitives[1].previousY=prior.y;
            scene->primitives[1].previousZ=prior.z;
            ok=dm1_modern_scene_render(scene,&camera,&modern);
        }
    }
    if (ok && getenv("FIRESTAFF_DM1_PUBLIC_PROJECTILE_GL_PROBE"))
        ok = verify_t447_frame_gpu(scene, &camera, &modern, 2, NULL);
#endif
done:
    free(modern.hdrRgb); free(modern.depth); free(modern.normalXyz);
    free(modern.velocityXy); free(modern.materialId); free(tonemapped);
    free(scene);
    return ok;
}

static int capture_t447_live_modern(M11_GameViewState *state,
    const char *captureDir)
{
    enum { SW = 320, SH = 200, W = 640, H = 400 };
    uint8_t indexed[SW * SH];
    uint8_t sourcePaletteRgb6[256][3];
    uint8_t owner[224u * 136u];
    uint8_t mummyRgba[64u * 82u * 4u];
    uint8_t *classic = NULL;
    const uint8_t *modern;
    unsigned long long staticError = 0, objectError = 0, mummyError = 0;
    unsigned long long wallError = 0;
    unsigned long long ceilingError = 0;
    unsigned long long floorError = 0;
    unsigned staticChannels = 0, objectChannels = 0, mummyChannels = 0;
    unsigned wallChannels = 0;
    unsigned ceilingChannels = 0;
    unsigned floorChannels = 0;
    unsigned hudChanged = 0;
    unsigned int mummyW = 0, mummyH = 0;
#ifdef FIRESTAFF_T447_GL
    Dm1ModernGl meshGl = {0};
    SDL_Window *meshWindow = NULL;
    SDL_GLContext meshContext = NULL;
    int meshHostProbe = getenv("FIRESTAFF_DM1_T447_MUMMY_MESH_HOST_PROBE") != NULL;
#endif
    int width = 0, height = 0, ok = 0, stage = 0;
    int oldMode;
    char imagePath[1024], classicPath[1024];
    if (!state || !captureDir || state->world.gameTick != 447u ||
        state->world.party.mapIndex != 1 || state->world.party.mapX != 6 ||
        state->world.party.mapY != 0 || state->world.party.direction != 2)
        return 0;
    oldMode = state->presentationMode;
    state->presentationMode = M12_PRESENTATION_V22_MODERN;
    if (M11_Render_Init(W, H, M11_SCALE_2X) != M11_RENDER_OK) goto done;
    if (!dm1_viewport_3d_build_pc34_indexed_palette_for_map(
            M11_GameView_GetDungeonPaletteIndex(state),
            &state->world.dungeon->maps[state->world.party.mapIndex],
            sourcePaletteRgb6) ||
        M11_Render_SetIndexedPaletteRgb6(sourcePaletteRgb6) != M11_RENDER_OK)
        goto done;
    M11_GameView_Draw(state, indexed, SW, SH);
    if (getenv("FIRESTAFF_DM1_CROSS_LANE_PROBE")) {
        static unsigned char floorMask[224u*136u],creatureMask[224u*136u];
        memset(floorMask,0,sizeof(floorMask));memset(creatureMask,0,sizeof(creatureMask));
        unsigned floorCount=M11_GameView_GetDm1FloorItemDrawCount();
        unsigned creatureCount=M11_GameView_GetDm1CreatureDrawCount();
        unsigned projectileCount=M11_GameView_GetDm1ProjectileDrawCount();
        unsigned floorLastSequence=0,creatureSequence=0;
        fprintf(stderr,"CROSS_LANE_T447 counts floor=%u creature=%u projectile=%u\n",
            floorCount,creatureCount,projectileCount);
        for(unsigned n=0;n<floorCount;n++) {
            M11_Dm1FloorItemHostPresentationReceipt r={0};
            static unsigned char pixels[224u*136u*4u];unsigned w=0,h=0;
            if(!M11_GameView_CopyDm1FloorItemDrawProjectedRgba(state,n,&r,pixels,
                sizeof(pixels),&w,&h))goto done;
            {
                if(r.drawSequence<=floorLastSequence)goto done;
                floorLastSequence=r.drawSequence;
                fprintf(stderr,"CROSS_LANE_T447 floor%u seq%u thing%04x rect%d,%d %ux%u\n",
                    n,r.drawSequence,r.sourceThing,r.destinationX,r.destinationY,w,h);
                for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)if(pixels[(y*w+x)*4u+3u])
                    floorMask[(size_t)(r.destinationY-33+(int)y)*224u+r.destinationX+x]=1u;
            }
        }
        for(unsigned n=0;n<creatureCount;n++) {
            M11_Dm1CreatureHostPresentationReceipt r={0};
            static unsigned char pixels[224u*136u*4u];unsigned w=0,h=0;
            if(!M11_GameView_CopyDm1CreatureDrawProjectedRgba(state,n,&r,pixels,
                sizeof(pixels),&w,&h))goto done;
            {
                creatureSequence=r.drawSequence;
                fprintf(stderr,"CROSS_LANE_T447 creature%u seq%u group%04x rect%d,%d %ux%u\n",
                    n,r.drawSequence,r.groupThing,r.destinationX,r.destinationY,w,h);
                for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)if(pixels[(y*w+x)*4u+3u])
                    creatureMask[(size_t)(r.destinationY-33+(int)y)*224u+r.destinationX+x]=1u;
            }
        }
        unsigned overlap=0;for(size_t at=0;at<sizeof(floorMask);at++)overlap+=floorMask[at]&&creatureMask[at];
        fprintf(stderr,"CROSS_LANE_T447 overlap=%u\n",overlap);
        if(floorCount!=4u||creatureCount!=1u||projectileCount||
           floorLastSequence!=4u||creatureSequence!=5u||overlap!=77u)
            goto done;
    }
    stage = 1;
    if (!M11_GameView_CopyDm1ModernStaticOwnership(
            state, owner, sizeof(owner)) ||
        !M11_GameView_CopyDm1CreatureProjectedRgba(state, mummyRgba,
            sizeof(mummyRgba), &mummyW, &mummyH) ||
        mummyW != 64u || mummyH != 82u) goto done;
    stage = 2;
    classic = malloc(W * H * 4u);
    if (!classic || !M11_Render_ExpandEpxIndexedRGBA(
            indexed, SW, SH, classic, W * 4) ||
        M11_Render_PresentRGBA(classic, W, H) != M11_RENDER_OK ||
        !M11_Screenshot_CapturePresentedRGBA(captureDir, classicPath,
            (int)sizeof(classicPath))) goto done;
#ifdef FIRESTAFF_T447_GL
    if (meshHostProbe) {
        if (!SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) ||
            !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3) ||
            !SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                SDL_GL_CONTEXT_PROFILE_CORE)) goto done;
        meshWindow = SDL_CreateWindow("T447 Mummy mesh host", 448, 272,
            SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
        if (!meshWindow || !(meshContext = SDL_GL_CreateContext(meshWindow)) ||
            !dm1_modern_gl_create(&meshGl, 448, 272)) goto done;
        mummyMeshGpuCalls = mummyMeshGpuSuccess = mummyMeshGpuScene = 0;
        mummyMeshGpuPresentCalls = 0;
        dm1_modern_backend_register(mummy_mesh_gpu_render, &meshGl);
        if (getenv("FIRESTAFF_DM1_MODERN_SOURCE_DARK_STATIC") &&
            strcmp(getenv("FIRESTAFF_DM1_MODERN_SOURCE_DARK_STATIC"), "1") == 0)
            dm1_modern_backend_register_present(mummy_mesh_gpu_present, &meshGl);
    }
#endif
    if(getenv("FIRESTAFF_DM1_MUMMY_SOURCE_LUMINANCE_PROBE"))
        unsetenv("FIRESTAFF_DM1_MODERN_MUMMY_SOURCE_LUMINANCE");
    if (!M11_MainLoop_TestPresentDm1ModernScene(state, indexed)) goto done;
#ifdef FIRESTAFF_T447_GL
    if (meshHostProbe) {
        uint16_t *ids = malloc(448u * 272u * sizeof(*ids));
        unsigned maskMismatch = 0;
        int forceFail = getenv("FIRESTAFF_DM1_T447_MUMMY_MESH_FORCE_GPU_FAIL") != NULL;
        printf("T447 Mummy mesh host GPU calls=%d success=%d mesh=%d\n",
               mummyMeshGpuCalls, mummyMeshGpuSuccess, mummyMeshGpuScene);
        if (!ids || !mummyMeshGpuCalls || !mummyMeshGpuScene ||
            (!forceFail && !mummyMeshGpuSuccess) ||
            (forceFail && mummyMeshGpuSuccess) ||
            (!forceFail && dm1_modern_backend_can_present() &&
             mummyMeshGpuPresentCalls != 1) ||
            !M11_MainLoop_TestCopyDm1ModernMaterialIds(ids, 448u * 272u)) {
            free(ids); goto done;
        }
        for (int y = 0; y < 272; ++y) for (int x = 0; x < 448; ++x) {
            int sx = x / 2 - 80, sy = y / 2 - 29;
            int source = sx >= 0 && sx < 64 && sy >= 0 && sy < 82 &&
                mummyRgba[((size_t)sy * 64u + (size_t)sx) * 4u + 3u] != 0;
            maskMismatch += (ids[(size_t)y * 448u + (size_t)x] == 6u) != source;
        }
        printf("T447 Mummy mesh host mask_mismatch=%u forced_fallback=%d\n",
               maskMismatch, forceFail);
        free(ids);
        if (maskMismatch) goto done;
    }
#endif
    stage = 3;
    modern = M11_Render_GetPresentedRGBA(&width, &height);
    if (!modern || width != W || height != H) goto done;
    stage = 4;
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        size_t at = ((size_t)y * W + (size_t)x) * 4u;
        if (x >= 448 || y < 66 || y >= 338) {
            hudChanged += memcmp(modern + at, classic + at, 4u) != 0;
            continue;
        }
        uint8_t sourceOwner = owner[(size_t)((y - 66) / 2) * 224u +
                                    (size_t)x / 2u];
        int mummyX = x / 2 - 80;
        int mummyY = y / 2 - 62;
        int mummyOpaque = mummyX >= 0 && mummyX < 64 &&
            mummyY >= 0 && mummyY < 82 &&
            mummyRgba[((size_t)mummyY * 64u + (size_t)mummyX) * 4u + 3u];
        for (int c = 0; c < 3; ++c) {
            unsigned delta = (unsigned)abs((int)modern[at + (size_t)c] -
                                           (int)classic[at + (size_t)c]);
            if (sourceOwner) { staticError += delta; ++staticChannels; }
            else { objectError += delta; ++objectChannels; }
            if (sourceOwner == 1u) { wallError += delta; ++wallChannels; }
            if (sourceOwner == 3u) { ceilingError += delta; ++ceilingChannels; }
            if (sourceOwner == 2u) { floorError += delta; ++floorChannels; }
            if (mummyOpaque) { mummyError += delta; ++mummyChannels; }
        }
    }
    if (!M11_Screenshot_CapturePresentedRGBA(captureDir, imagePath,
            (int)sizeof(imagePath))) goto done;
    stage = 5;
    printf("T447_SOURCE_LIGHT palette=%d amount=%d\n",
           M11_GameView_GetDungeonPaletteIndex(state),
           M11_GameView_GetLightLevel(state));
    printf("T447 LIVE_MODERN classic=%s capture=%s "
           "static_MAE=%.3f wall_MAE=%.3f floor_MAE=%.3f "
           "ceiling_MAE=%.3f "
           "object_MAE=%.3f mummy_MAE=%.3f "
           "outside_view_changed=%u static_channels=%u object_channels=%u\n",
           classicPath, imagePath, (double)staticError / staticChannels,
           (double)wallError / wallChannels,
           (double)floorError / floorChannels,
           (double)ceilingError / ceilingChannels,
           (double)objectError / objectChannels,
           (double)mummyError / mummyChannels, hudChanged,
           staticChannels, objectChannels);
    ok = hudChanged == 0u &&
        (!getenv("FIRESTAFF_DM1_T447_PARTY_LIGHT") ||
         strcmp(getenv("FIRESTAFF_DM1_T447_PARTY_LIGHT"), "1") != 0 ||
         (mummyChannels && (double)mummyError / mummyChannels < 25.0)) &&
        (!getenv("FIRESTAFF_DM1_MODERN_CAMERA_KEY_LIGHT") ||
         strcmp(getenv("FIRESTAFF_DM1_MODERN_CAMERA_KEY_LIGHT"), "1") != 0 ||
         (mummyChannels && staticChannels &&
          (double)mummyError / mummyChannels < 25.0 &&
          (double)staticError / staticChannels < 80.0)) &&
        (!getenv("FIRESTAFF_DM1_MODERN_MAP1_FLOOR_CALIBRATION") ||
         strcmp(getenv("FIRESTAFF_DM1_MODERN_MAP1_FLOOR_CALIBRATION"), "1") != 0 ||
         !getenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE") ||
         strcmp(getenv("FIRESTAFF_DM1_MODERN_SOURCE_SURFACE"), "1") != 0 ||
         (floorChannels && (double)floorError / floorChannels < 75.0));
    if (getenv("FIRESTAFF_DM1_MODERN_SOURCE_DARK_STATIC") &&
        strcmp(getenv("FIRESTAFF_DM1_MODERN_SOURCE_DARK_STATIC"), "1") == 0)
        ok = ok && staticChannels && mummyChannels &&
            (double)staticError / staticChannels < 12.0 &&
            (double)mummyError / mummyChannels < 30.0;
#ifdef FIRESTAFF_T447_GL
    if(ok&&meshHostProbe&&
       getenv("FIRESTAFF_DM1_MUMMY_SOURCE_LUMINANCE_PROBE")){
        unsigned long long error[3]={0};
        unsigned changed=0,channels=0;
        mummyLuminanceGpuCalls=0;
        setenv("FIRESTAFF_DM1_MODERN_MUMMY_SOURCE_LUMINANCE","1",1);
        for(int pass=0;pass<3&&ok;pass++){
            const uint8_t *rgba;
            if(pass==1){
                dm1_modern_backend_register_present(NULL,NULL);
                dm1_modern_backend_register(NULL,NULL);
                unsetenv("FIRESTAFF_DM1_MODERN_MUMMY_SOURCE_LUMINANCE");
            }else if(pass==2)
                setenv("FIRESTAFF_DM1_MODERN_MUMMY_SOURCE_LUMINANCE","1",1);
            if(pass==0&&!SDL_GL_MakeCurrent(meshWindow,meshContext)){ok=0;break;}
            if(!M11_MainLoop_TestPresentDm1ModernScene(state,indexed)||
               !(rgba=M11_Render_GetPresentedRGBA(&width,&height))||
               width!=W||height!=H){ok=0;break;}
            for(int y=0;y<H;y++)for(int x=0;x<W;x++){
                size_t at=((size_t)y*W+x)*4u;
                int mx=x/2-80,my=y/2-62;
                if(x>=448||y<66||y>=338){
                    changed+=memcmp(rgba+at,classic+at,4u)!=0;
                }else if(mx>=0&&mx<64&&my>=0&&my<82&&
                    mummyRgba[((size_t)my*64u+(size_t)mx)*4u+3u]){
                    for(int c=0;c<3;c++)
                        error[pass]+=(unsigned)abs((int)rgba[at+c]-classic[at+c]);
                    if(!pass)channels+=3;
                }
            }
        }
        printf("T447_MUMMY_LUMINANCE gpu_baseline=%.3f gpu_calibrated=%.3f "
               "cpu_baseline=%.3f cpu_calibrated=%.3f hud=%u gpu_calls=%d\n",
               channels?(double)mummyError/mummyChannels:0,
               channels?(double)error[0]/channels:0,
               channels?(double)error[1]/channels:0,
               channels?(double)error[2]/channels:0,changed,mummyLuminanceGpuCalls);
        ok=ok&&channels&&mummyChannels&&mummyLuminanceGpuCalls&&
            error[0]<mummyError&&error[2]<error[1]&&!changed;
        unsetenv("FIRESTAFF_DM1_MODERN_MUMMY_SOURCE_LUMINANCE");
        dm1_modern_backend_register(mummy_mesh_gpu_render,&meshGl);
        dm1_modern_backend_register_present(mummy_mesh_gpu_present,&meshGl);
    }
    if (ok && meshHostProbe &&
        getenv("FIRESTAFF_DM1_SOURCE_DETAIL_TEMPORAL_HOST_PROBE")) {
        int gpuFrames=0,cpuFrames=0,changedHud=0;
        mummyMeshGpuTemporalCalls=0;
        for(int pass=0;pass<2&&ok;pass++){
            if(pass){
                dm1_modern_backend_register_present(NULL,NULL);
                dm1_modern_backend_register(NULL,NULL);
            }
            for(int repeat=0;repeat<3&&ok;repeat++){
                const uint8_t *rgba;
                if(!pass&&!SDL_GL_MakeCurrent(meshWindow,meshContext)){ok=0;break;}
                if(!M11_MainLoop_TestPresentDm1ModernScene(state,indexed)||
                   !(rgba=M11_Render_GetPresentedRGBA(&width,&height))||
                   width!=W||height!=H){ok=0;break;}
                for(int y=0;y<H;y++)for(int x=0;x<W;x++){
                    if(x<448&&y>=66&&y<338)continue;
                    size_t at=((size_t)y*W+x)*4u;
                    changedHud+=memcmp(rgba+at,classic+at,4u)!=0;
                }
                if(pass)cpuFrames++;else gpuFrames++;
            }
        }
        printf("T447_SOURCE_DETAIL_TEMPORAL gpu_frames=%d cpu_frames=%d "
               "gpu_temporal=%d present_calls=%d hud_changes=%d\n",
               gpuFrames,cpuFrames,mummyMeshGpuTemporalCalls,mummyMeshGpuPresentCalls,changedHud);
        ok=ok&&gpuFrames==3&&cpuFrames==3&&mummyMeshGpuTemporalCalls==3&&
           !changedHud;
    }
#endif
done:
    if (!ok) fprintf(stderr, "T447 live Modern capture stage=%d\n", stage);
#ifdef FIRESTAFF_T447_GL
    if (meshHostProbe) {
        dm1_modern_backend_register_present(NULL, NULL);
        dm1_modern_backend_register(NULL, NULL);
        dm1_modern_gl_destroy(&meshGl);
        if (meshContext) SDL_GL_DestroyContext(meshContext);
        if (meshWindow) SDL_DestroyWindow(meshWindow);
    }
#endif
    free(classic);
    M11_Render_Shutdown();
    state->presentationMode = oldMode;
    return ok;
}

int main(void)
{
    /* These checks compare HUD bytes with the EPX expansion.
     * test_m11_dm1_modern_hud_real covers the smoothed HUD. */
    if (setenv("FIRESTAFF_MODERN_HUD_SMOOTH", "0", 1) != 0) return 1;
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    const char *originalSave = getenv("FIRESTAFF_DM1_PC34_ORIGINAL_SAVE");
    const char *shieldText = getenv("FIRESTAFF_TEST_PARTY_SHIELD");
    const int artProbe = getenv("FIRESTAFF_DM1_T447_MODERN_ART_PROBE") &&
        strcmp(getenv("FIRESTAFF_DM1_T447_MODERN_ART_PROBE"), "1") == 0;
    const int nextFrameAudit = getenv("FIRESTAFF_DM1_NEXT_MUMMY_FRAME_AUDIT") &&
        strcmp(getenv("FIRESTAFF_DM1_NEXT_MUMMY_FRAME_AUDIT"), "1") == 0;
    const int itemProbe = getenv("FIRESTAFF_DM1_T447_ITEM_PROBE") &&
        strcmp(getenv("FIRESTAFF_DM1_T447_ITEM_PROBE"), "1") == 0;
    const int doorProbe = getenv("FIRESTAFF_DM1_T447_DOOR_FRAME_PROBE") &&
        strcmp(getenv("FIRESTAFF_DM1_T447_DOOR_FRAME_PROBE"), "1") == 0;
    const int retreatProbe = getenv("FIRESTAFF_DM1_MUMMY_RETREAT_PROBE") &&
        strcmp(getenv("FIRESTAFF_DM1_MUMMY_RETREAT_PROBE"), "1") == 0;
    const int projectileProbe = getenv("FIRESTAFF_DM1_PUBLIC_PROJECTILE_PROBE") != NULL;
    const int diagnosticProbe = artProbe || nextFrameAudit || itemProbe || doorProbe || retreatProbe || projectileProbe;
    M11_GameViewState state;
    static const M12_MenuInput route_to_c127[] = {
        M12_MENU_INPUT_UP, M12_MENU_INPUT_UP, M12_MENU_INPUT_UP,
        M12_MENU_INPUT_UP, M12_MENU_INPUT_UP,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_UP,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_UP,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_DOWN, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_TURN_RIGHT, M12_MENU_INPUT_TURN_RIGHT
    };
    static const M12_MenuInput route_to_scroll[] = {
        M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN
    };
    size_t i;
    int tick;
    unsigned char actions[3];
    int clickX, clickY, clickW, clickH;
    uint32_t attackBeforeDoor;
    uint32_t attackAfterFirstEncounter;
    uint32_t encounterTickStart;
    unsigned short initialChampionHp;
    unsigned short hpAfterFirstEncounter;
    unsigned int naturalDamage;
    unsigned int monsterHpBeforePunch;
    unsigned int monsterHpAfterPunch;
    int repeatedGroup169Attacks = 0;
    RuntimeEventAudit eventAudit = {0};
    long partyShieldDefense = shieldText ? strtol(shieldText, NULL, 10) : 0;

    if (partyShieldDefense < 0 || partyShieldDefense > 100) {
        fputs("FAIL: test party shield must be between 0 and 100\n", stderr);
        return 2;
    }

    if (!archive || !archive[0]) {
        puts("SKIP: FIRESTAFF_DM1_PC34_ARCHIVE is not set");
        return 77;
    }
    if (getenv("FIRESTAFF_DM1_STATIC_ENTRANCE_PROBE") &&
        strcmp(getenv("FIRESTAFF_DM1_STATIC_ENTRANCE_PROBE"), "1") == 0)
        return measure_entrance_static_pose(archive, 0) ? 0 : 1;
    if (getenv("FIRESTAFF_DM1_STATIC_BOOTSTRAP_PROBE") &&
        strcmp(getenv("FIRESTAFF_DM1_STATIC_BOOTSTRAP_PROBE"), "1") == 0)
        return measure_entrance_static_pose(archive, 1) ? 0 : 1;
    {
        FILE *media = fopen(archive, "rb");
        if (!media) {
            puts("SKIP: original PC 3.4 archive is unavailable");
            return 77;
        }
        fclose(media);
    }
    /* When a real PC34 save is available, verify F0435 restores the saved
     * four-champion formation cells from each 319-byte C2 champion record.
     * The source writes Direction at byte 28 and Cell at byte 29; losing the
     * latter collapses the whole party into cell zero and breaks melee reach. */
    if (originalSave && originalSave[0]) {
        M11_GameViewState resumed;
        unsigned int formationCells = 0u;
        int slot;
        FILE *save = fopen(originalSave, "rb");
        if (!save) {
            fprintf(stderr, "FAIL: authentic PC34 save is unavailable: %s\n",
                    originalSave);
            return 1;
        }
        fclose(save);
        M11_GameView_Init(&resumed);
        if (!M11_GameView_StartDm1(&resumed, archive) ||
            !M11_GameView_LoadDm1SavePath(&resumed, originalSave, NULL) ||
            resumed.world.party.championCount != 4) {
            fprintf(stderr,
                    "FAIL: authentic PC34 save did not restore four champions (%s %s)\n",
                    resumed.lastAction, resumed.lastOutcome);
            M11_GameView_Shutdown(&resumed);
            return 1;
        }
        for (slot = 0; slot < resumed.world.party.championCount; ++slot) {
            const unsigned int cell = resumed.world.party.champions[slot].cell;
            if (cell > 3u || (formationCells & (1u << cell)) != 0u) {
                fprintf(stderr,
                        "FAIL: authentic PC34 save has invalid/duplicate champion cell %u at slot %d\n",
                        cell, slot);
                M11_GameView_Shutdown(&resumed);
                return 1;
            }
            formationCells |= 1u << cell;
        }
        if (formationCells != 0x0fu) {
            fprintf(stderr,
                    "FAIL: authentic PC34 save restored incomplete formation mask 0x%x\n",
                    formationCells);
            M11_GameView_Shutdown(&resumed);
            return 1;
        }
        if (!verify_saved_champion_hud_icons(&resumed)) {
            M11_GameView_Shutdown(&resumed);
            return 1;
        }
        {
            int active = 0;
            int group169AttackRestored = 0;
            for (slot = 0; slot < resumed.world.creatureAICount; ++slot) {
                const struct CreatureAIState_Compat *ai =
                    &resumed.world.creatureAI[slot];
                const int groupIndex = ai->reserved0;
                unsigned char behavior;
                if (groupIndex < 0 || groupIndex >=
                        resumed.world.things->groupCount) {
                    continue;
                }
                behavior = resumed.world.things->groups[groupIndex].behavior;
                if (ai->stateKind !=
                    expected_ai_state_for_group_behavior(behavior)) {
                    fprintf(stderr,
                            "FAIL: authentic PC34 save group %d behavior=%u "
                            "restored AI state=%d expected=%d\n",
                            groupIndex, (unsigned int)behavior, ai->stateKind,
                            expected_ai_state_for_group_behavior(behavior));
                    M11_GameView_Shutdown(&resumed);
                    return 1;
                }
                ++active;
                if (groupIndex == 169 &&
                    behavior == DM1_BEHAVIOR_ATTACK &&
                    ai->stateKind == AI_STATE_ATTACK) {
                    group169AttackRestored = 1;
                }
            }
            if (resumed.world.things->groupCount > 169 &&
                resumed.world.things->groups[169].behavior ==
                    DM1_BEHAVIOR_ATTACK && !group169AttackRestored) {
                fputs("FAIL: authentic save lost group 169's attack state\n",
                      stderr);
                M11_GameView_Shutdown(&resumed);
                return 1;
            }
            printf("PASS: authentic PC34 save restores source behavior for %d active monster groups\n",
                   active);
        }
        M11_GameView_Shutdown(&resumed);
        puts("PASS: authentic PC34 save restores all four source champion cells");
    }
    M11_GameView_Init(&state);
    if (!M11_GameView_StartDm1(&state, archive) || !state.world.dungeon ||
        !state.world.things || state.world.dungeon->header.mapCount < 1 ||
        state.world.things->scrollCount != 35 ||
        state.world.pc34F0306FirstOperandFirst != 0 ||
        state.world.dm1RebirthBonesPolicy != DM1_REBIRTH_BONES_RECLAIM ||
        !state.vblankTiming.pc34PitInputWait) {
        fputs("FAIL: canonical PC34 dungeon did not load\n", stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }

    /* Replay the same 28-command PC-3.4 keypad route as hoc_route in the
     * native CLI regression, using production runtime inputs. The direct M11
     * test advances five idle ticks after each input so one command completes
     * before the next; this is deterministic runtime pacing, not a claim that
     * the CLI script has identical tick timing. Start from the source
     * bootstrap pose; no save or pose is fabricated. */
    for (tick = 0; tick < 5; ++tick)
        audited_idle_tick(&state, &eventAudit);
    for (i = 0u; i < sizeof(route_to_c127) / sizeof(route_to_c127[0]); ++i) {
        M11_GameInputResult result =
            audited_input(&state, route_to_c127[i], &eventAudit);
        if (result == M11_GAME_INPUT_IGNORED) {
            fputs("FAIL: authentic PC34 Hall route input was ignored\n", stderr);
            M11_GameView_Shutdown(&state);
            return 1;
        }
        for (tick = 0; tick < 5; ++tick)
            audited_idle_tick(&state, &eventAudit);
    }
    if (audited_pointer(&state, 112, 83, M11_DM1_MOUSE_MASK_LEFT,
            &eventAudit) == M11_GAME_INPUT_IGNORED ||
        !state.candidateMirrorPanelActive ||
        state.candidateMirrorOrdinal != 5) {
        fputs("FAIL: source route did not open C127 ordinal 5\n", stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    if (audited_pointer(&state, 130, 115, M11_DM1_MOUSE_MASK_LEFT,
            &eventAudit) == M11_GAME_INPUT_IGNORED ||
        state.world.party.championCount != 1) {
        fputs("FAIL: C040 did not recruit the authentic C127 candidate\n", stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    initialChampionHp = state.world.party.champions[0].hp.current;
    for (i = 0u; i < sizeof(route_to_scroll) / sizeof(route_to_scroll[0]); ++i) {
        if (i == 13u) {
            if (audited_input(&state, M12_MENU_INPUT_TURN_LEFT, &eventAudit) ==
                    M11_GAME_INPUT_IGNORED) {
                fputs("FAIL: authentic route could not turn toward the Hall plate\n", stderr);
                M11_GameView_Shutdown(&state);
                return 1;
            }
            for (tick = 0; tick < 5; ++tick)
                audited_idle_tick(&state, &eventAudit);
            if (!diagnosticProbe && !verify_hoc_plate_changes_indexed_view(&state, 1, 7, 396)) {
                fputs("FAIL: authentic PC34 HoC plate did not change indexed pixels at D1C\n",
                      stderr);
                M11_GameView_Shutdown(&state);
                return 1;
            }
            if (audited_input(&state, M12_MENU_INPUT_DOWN, &eventAudit) ==
                    M11_GAME_INPUT_IGNORED) {
                fputs("FAIL: authentic route could not step back for the D2C plate view\n",
                      stderr);
                M11_GameView_Shutdown(&state);
                return 1;
            }
            for (tick = 0; tick < 5; ++tick)
                audited_idle_tick(&state, &eventAudit);
            if (!diagnosticProbe && !verify_hoc_plate_changes_indexed_view(&state, 2, 8, 394)) {
                fputs("FAIL: authentic PC34 HoC plate did not change indexed pixels at D2C\n",
                      stderr);
                M11_GameView_Shutdown(&state);
                return 1;
            }
            if (audited_input(&state, M12_MENU_INPUT_DOWN, &eventAudit) ==
                    M11_GAME_INPUT_IGNORED) {
                fputs("FAIL: authentic route could not step back for the D3C plate view\n",
                      stderr);
                M11_GameView_Shutdown(&state);
                return 1;
            }
            for (tick = 0; tick < 5; ++tick)
                audited_idle_tick(&state, &eventAudit);
            if (!diagnosticProbe && !verify_hoc_plate_changes_indexed_view(&state, 3, 9, 392)) {
                fputs("FAIL: authentic PC34 HoC plate did not change indexed pixels at D3C\n",
                      stderr);
                M11_GameView_Shutdown(&state);
                return 1;
            }
            if (audited_input(&state, M12_MENU_INPUT_UP, &eventAudit) ==
                    M11_GAME_INPUT_IGNORED) {
                fputs("FAIL: authentic route could not return from D3C to D2C\n",
                      stderr);
                M11_GameView_Shutdown(&state);
                return 1;
            }
            for (tick = 0; tick < 5; ++tick)
                audited_idle_tick(&state, &eventAudit);
            if (audited_input(&state, M12_MENU_INPUT_UP, &eventAudit) ==
                    M11_GAME_INPUT_IGNORED) {
                fputs("FAIL: authentic route could not return to the HoC plate approach\n",
                      stderr);
                M11_GameView_Shutdown(&state);
                return 1;
            }
            for (tick = 0; tick < 5; ++tick)
                audited_idle_tick(&state, &eventAudit);
            if (state.world.party.mapX != 7 || state.world.party.mapY != 9) {
                fputs("FAIL: authentic route did not return to the HoC plate approach\n",
                      stderr);
                M11_GameView_Shutdown(&state);
                return 1;
            }
            if (audited_input(&state, M12_MENU_INPUT_TURN_RIGHT, &eventAudit) ==
                    M11_GAME_INPUT_IGNORED) {
                fputs("FAIL: authentic route could not restore heading from the Hall plate\n", stderr);
                M11_GameView_Shutdown(&state);
                return 1;
            }
            for (tick = 0; tick < 5; ++tick)
                audited_idle_tick(&state, &eventAudit);
        }
        M11_GameInputResult result =
            audited_input(&state, route_to_scroll[i], &eventAudit);
        if (result == M11_GAME_INPUT_IGNORED) {
            fputs("FAIL: authentic Hall route to scroll was ignored\n", stderr);
            M11_GameView_Shutdown(&state);
            return 1;
        }
        for (tick = 0; tick < 5; ++tick)
            audited_idle_tick(&state, &eventAudit);
        /* The authentic PC34 Hall route steps on the C003 floor-party plate
         * at (6,9), which opens the door in (5,9). Reaching the next cell
         * through production movement verifies both F0276 activation and
         * the door transition without assigning the party pose in the test. */
        if (i == 13u &&
            (state.world.party.mapIndex != 0 ||
             state.world.party.mapX != 6 || state.world.party.mapY != 9)) {
            fputs("FAIL: authentic route did not activate the Hall floor plate at (6,9)\n",
                  stderr);
            M11_GameView_Shutdown(&state);
            return 1;
        }
        if (i == 14u &&
            (state.world.party.mapIndex != 0 ||
             state.world.party.mapX != 5 || state.world.party.mapY != 9)) {
            fputs("FAIL: authentic route did not pass through the opened Hall door at (5,9)\n",
                  stderr);
            M11_GameView_Shutdown(&state);
            return 1;
        }
    }
    if (state.world.party.mapIndex != 0 || state.world.party.mapX != 4 ||
        state.world.party.mapY != 15 || state.world.party.direction != 0) {
        fputs("FAIL: production movement did not reach authentic HoC (4,15)\n",
              stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }

    /* Continue the source route through the first pressure/door passage.
     * ReDMCSB COMMAND.C:2155 dispatches movement to CLIKMENU.C F0366;
     * CLIKVIEW.C:437 dispatches the visible front-cell C080 click. */
    {
        static const M12_MenuInput to_first_door[] = {
            M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_UP,
            M12_MENU_INPUT_STRAFE_RIGHT, M12_MENU_INPUT_STRAFE_RIGHT,
            M12_MENU_INPUT_STRAFE_RIGHT, M12_MENU_INPUT_TURN_RIGHT,
            M12_MENU_INPUT_TURN_RIGHT
        };
        for (i = 0; i < sizeof(to_first_door) / sizeof(to_first_door[0]); ++i) {
            if (audited_input(&state, to_first_door[i], &eventAudit) ==
                M11_GAME_INPUT_IGNORED) {
                fputs("FAIL: authentic first-door route input ignored\n", stderr);
                M11_GameView_Shutdown(&state);
                return 1;
            }
            for (tick = 0; tick < 5; ++tick)
                audited_idle_tick(&state, &eventAudit);
        }
    }
    /* Controlled in-memory spell state lets the same original group attack
     * exercise the live M11 body-shield snapshot layer. F0446 uses the same
     * 0..100 range for party ShieldDefense (ReDMCSB ENDGAME.C:805-812). */
    state.world.magic.partyShieldDefense =
        (unsigned short)partyShieldDefense;
    attackBeforeDoor = state.world.lifecycle.lastCreatureAttackTime;
    if (audited_pointer(&state, 167, 81, M11_DM1_MOUSE_MASK_LEFT,
            &eventAudit) == M11_GAME_INPUT_IGNORED) {
        fputs("FAIL: authentic first-door button click ignored\n", stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    for (tick = 0; tick < 30; ++tick)
        audited_idle_tick(&state, &eventAudit);
    if (audited_input(&state, M12_MENU_INPUT_UP, &eventAudit) ==
        M11_GAME_INPUT_IGNORED) {
        fputs("FAIL: first-door passage input ignored\n", stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    for (tick = 0; tick < 5; ++tick)
        audited_idle_tick(&state, &eventAudit);
    if (partyShieldDefense == 0) {
        /* The authentic group can emit a source attack that misses. Keep
         * advancing the real timeline until its ordinary attack lands. */
        for (tick = 0; tick < 1500 &&
             state.world.party.champions[0].hp.current >= initialChampionHp &&
             !state.partyDead && !state.world.partyDead; ++tick)
            audited_idle_tick(&state, &eventAudit);
        /* CHAMPION.C F0320 asks for the cry one tick later, so let that
         * tick run before checking that it was played. */
        for (tick = 0; tick < 2 && eventAudit.championHurtC20Queued &&
             !eventAudit.championHurtC20Played && !state.partyDead; ++tick)
            audited_idle_tick(&state, &eventAudit);
        if (!diagnosticProbe &&
            state.world.party.champions[0].hp.current < initialChampionHp &&
            (!eventAudit.championHurtC20Queued ||
             !eventAudit.championHurtC20Played ||
             eventAudit.championHurtC20Missing)) {
            fprintf(stderr,
                    "FAIL: authentic PC34 F0230 hurt cue mismatch (queued=%u played=%u missing=%d due=%u tick=%u last=%d)\n",
                    eventAudit.championHurtC20Queued,
                    eventAudit.championHurtC20Played,
                    eventAudit.championHurtC20Missing,
                    eventAudit.championHurtC20DueTick,
                    state.world.gameTick, state.audioState.lastSoundIndex);
            M11_GameView_Shutdown(&state);
            return 1;
        }
    }
    /* The shields can turn every blow, so wait for the blow itself. */
    for (tick = 0; tick < 1500 && !state.partyDead &&
         state.world.lifecycle.lastCreatureAttackTime == attackBeforeDoor; ++tick)
        audited_idle_tick(&state, &eventAudit);
    if (state.world.party.mapIndex != 1 || state.world.party.mapX != 6 ||
        state.world.party.mapY < 0 || state.world.party.mapY >=
            (int)state.world.dungeon->maps[1].height ||
        state.world.party.direction != 2 ||
        (partyShieldDefense == 0 &&
         state.world.party.champions[0].hp.current >= initialChampionHp) ||
        state.world.lifecycle.lastCreatureAttackTime == attackBeforeDoor ||
        state.world.things->groupCount <= 169 ||
        state.world.things->groups[169].health[0] == 0) {
        fputs("FAIL: authentic map-1 group did not naturally attack after arrival\n",
              stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    naturalDamage = state.world.party.champions[0].hp.current < initialChampionHp
        ? (unsigned int)(initialChampionHp -
                         state.world.party.champions[0].hp.current)
        : 0u;
    if (doorProbe) {
        Dm1ModernT447DoorProbeResult door = {0};
        int ok = dm1_modern_t447_door_probe(&state, &door, NULL, 0);
        printf("T447 source door frames valid=%d union-owned=%u\n",
               ok, door.unionOwned);
        for (int i = 0; i < 3; ++i)
            printf("  G%d rect=%d,%d %dx%d final-owned=%u\n",
                   door.graphic[i], door.x[i], door.y[i],
                   door.width[i], door.height[i], door.finalOwned[i]);
        M11_GameView_Shutdown(&state);
        return ok ? 0 : 1;
    }
    if (itemProbe) {
        Dm1ModernT447ItemProbeResult item = {0};
        int ok = dm1_modern_t447_item_probe(&state, &item);
        printf("T447 source item thing=%04x map1(%d,%d) cell%d "
               "opaque=%u final-owned=%u covered=%u mummy-covered=%u\n",
               item.sourceThing, item.sourceX, item.sourceY, item.sourceCell,
               item.projectedOpaque, item.finalOwned, item.finalCovered,
               item.mummyCovered);
        M11_GameView_Shutdown(&state);
        return ok ? 0 : 1;
    }
    if (nextFrameAudit) {
        int ok = verify_next_public_mummy_source_frame(&state, &eventAudit);
        M11_GameView_Shutdown(&state);
        return ok ? 0 : 1;
    }
    if (projectileProbe) {
        /* Natural damage can arrive before this fixed presentation sample.
         * Use normal idle updates, preserving the group's actual pose. */
        while (state.world.gameTick < 447u && !state.partyDead && !state.world.partyDead) {
            uint32_t before = state.world.gameTick;
            audited_idle_tick(&state, &eventAudit);
            if (state.world.gameTick != before + 1u) return 1;
        }
        unsigned char projectileFrame[320u * 200u];
        unsigned char staticBefore[224u * 136u];
        unsigned char staticAfter[224u * 136u];
        int compareStatic = getenv("FIRESTAFF_DM1_T448_PROJECTILE_SOURCE_PAGE") != NULL;
        int slot;
        if (compareStatic) {
            M11_GameView_Draw(&state, projectileFrame, 320, 200);
            if (!M11_GameView_CopyDm1ModernStaticOwnership(
                    &state, staticBefore, sizeof(staticBefore))) return 1;
        }
        printf("PUBLIC_PROJECTILE_SETUP tick=%u party=(%d,%d,%d) leaderHand=%04x\n",
               state.world.gameTick, state.world.party.mapX,
               state.world.party.mapY, state.world.party.direction,
               DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state));
        for (slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot)
            if (state.world.party.champions[0].inventory[slot] != THING_NONE)
                printf("PUBLIC_PROJECTILE_INVENTORY slot=%d thing=%04x\n",
                       slot, state.world.party.champions[0].inventory[slot]);
        {
            int box = M11_GameView_GetV1InventorySourceSlotBoxForChampionSlot(2);
            int x = 0, y = 0, w = 0, h = 0, index;
            M11_Dm1ProjectileHostPresentationReceipt projectileReceipt = {0};
            int projectileOk = 0;
            M11_GameView_Draw(&state, projectileFrame, 320, 200);
            (void)M11_GameView_HandlePointerButton(&state, 54, 14,
                M11_DM1_MOUSE_MASK_LEFT);
            (void)M11_GameView_HandlePointerButtonRelease(&state, 54, 14,
                M11_DM1_MOUSE_MASK_LEFT);
            printf("PUBLIC_PROJECTILE_INVENTORY_OPEN active=%d box=%d\n",
                   state.inventoryPanelActive, box);
            if (box >= 0 && M11_GameView_GetV1InventorySourceSlotBoxZone(
                    box, &x, &y, &w, &h)) {
                M11_GameView_Draw(&state, projectileFrame, 320, 200);
                (void)M11_GameView_HandlePointerButton(&state, x + w / 2,
                    33 + y + h / 2, M11_DM1_MOUSE_MASK_LEFT);
                (void)M11_GameView_HandlePointerButtonRelease(&state,
                    x + w / 2, 33 + y + h / 2, M11_DM1_MOUSE_MASK_LEFT);
            }
            printf("PUBLIC_PROJECTILE_PICK hand=%04x slot2=%04x\n",
                   DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state),
                   state.world.party.champions[0].inventory[2]);
            M11_GameView_Draw(&state, projectileFrame, 320, 200);
            (void)M11_GameView_HandlePointerButton(&state, 54, 14,
                M11_DM1_MOUSE_MASK_LEFT);
            (void)M11_GameView_HandlePointerButtonRelease(&state, 54, 14,
                M11_DM1_MOUSE_MASK_LEFT);
            M11_GameView_Draw(&state, projectileFrame, 320, 200);
            (void)M11_GameView_HandlePointerButton(&state, 80, 60,
                M11_DM1_MOUSE_MASK_LEFT);
            (void)M11_GameView_HandlePointerButtonRelease(&state, 80, 60,
                M11_DM1_MOUSE_MASK_LEFT);
            printf("PUBLIC_PROJECTILE_THROW tick=%u hand=%04x active=%d\n",
                   state.world.gameTick,
                   DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state),
                   state.world.projectiles.count);
            for (index = 0; index < PROJECTILE_LIST_CAPACITY; ++index)
                if (state.world.projectiles.entries[index].reserved3)
                    printf("PUBLIC_PROJECTILE_LIVE slot=%d map=%d cell=(%d,%d,%d) associated=%04x\n",
                           index, state.world.projectiles.entries[index].mapIndex,
                           state.world.projectiles.entries[index].mapX,
                           state.world.projectiles.entries[index].mapY,
                           state.world.projectiles.entries[index].cell,
                           (unsigned short)state.world.projectiles.entries[index].reserved1);
            M11_GameView_Draw(&state, projectileFrame, 320, 200);
            M11_GameView_GetDm1ProjectileHostPresentationReceipt(&projectileReceipt);
            if (compareStatic) {
                if (!M11_GameView_CopyDm1ModernStaticOwnership(
                        &state, staticAfter, sizeof(staticAfter))) return 1;
                if (memcmp(staticBefore, staticAfter, sizeof(staticBefore)) != 0) {
                    fputs("FAIL: T448 projectile changed source static ownership\n", stderr);
                    M11_GameView_Shutdown(&state);
                    return 1;
                }
                puts("PUBLIC_PROJECTILE_STATIC_CHANGED=0");
            }
            printf("PUBLIC_PROJECTILE_RECEIPT tick=%u valid=%d gfx=%d rect=(%d,%d,%d,%d)\n",
                   state.world.gameTick, projectileReceipt.valid,
                   projectileReceipt.graphicsId, projectileReceipt.destinationX,
                   projectileReceipt.destinationY, projectileReceipt.destinationW,
                   projectileReceipt.destinationH);
            {
                unsigned char rgba[224u * 136u * 4u];
                uint8_t palette[256][3];
                unsigned int width = 0, height = 0, opaque = 0, matching = 0;
                unsigned int checksum = 2166136261u;
                unsigned int rgbaChecksum = 2166136261u;
                int copied = M11_GameView_CopyDm1ProjectileProjectedRgba(
                    &state, rgba, sizeof(rgba), &width, &height);
                int px, py, i;
                if (copied && M11_Render_CopyIndexedPaletteRgb8(palette)) {
                    for (i = 0; i < (int)(width * height * 4u); ++i)
                        rgbaChecksum = (rgbaChecksum ^ rgba[i]) * 16777619u;
                    for (i = 16 * 3; i < 32 * 3; ++i)
                        checksum = (checksum ^ ((unsigned char*)palette)[i]) *
                            16777619u;
                    for (py = 0; py < (int)height; ++py)
                        for (px = 0; px < (int)width; ++px) {
                            size_t source = ((size_t)py * width + px) * 4u;
                            size_t target = (size_t)(projectileReceipt.destinationY + py) *
                                320u + (size_t)(projectileReceipt.destinationX + px);
                            if (!rgba[source + 3u]) continue;
                            ++opaque;
                            if (!memcmp(rgba + source,
                                    palette[projectileFrame[target]], 3u))
                                ++matching;
                        }
                }
                /* How long the fight took, and so the square the party ended
                 * on, depends on the random stream; the picture does not. */
                projectileOk = state.world.party.mapIndex == 1 &&
                    state.world.party.mapX == 6 && state.world.party.mapY <= 1 &&
                    state.world.party.direction == 2 &&
                    state.world.party.champions[0].inventory[2] == THING_NONE &&
                    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE &&
                    state.world.projectiles.entries[0].reserved3 &&
                    (unsigned short)state.world.projectiles.entries[0].reserved1 == 0x9827u &&
                    projectileReceipt.valid && projectileReceipt.projectileLane &&
                    projectileReceipt.sourceMapIndex == 1 &&
                    projectileReceipt.sourceMapX == 6 &&
                    projectileReceipt.sourceMapY == state.world.party.mapY &&
                    projectileReceipt.sourceProjectileSlot == 0 &&
                    projectileReceipt.objectMaterial == 1 &&
                    projectileReceipt.graphicsId == 523 &&
                    projectileReceipt.destinationX == 34 &&
                    projectileReceipt.destinationY == 65 &&
                    projectileReceipt.destinationW == 64 &&
                    projectileReceipt.destinationH == 16 &&
                    projectileReceipt.transparentColor == 10 &&
                    projectileReceipt.flipFlags == 0 && copied &&
                    width == 64u && height == 16u &&
                    opaque == 638u && matching == opaque &&
                    checksum == 0xa74b609bu && rgbaChecksum == 0x2e270053u;
                printf("PUBLIC_PROJECTILE_ART owner=%d:%d,%d slot=%d object=%d "
                       "flip=%d transparent=%d copied=%d size=(%u,%u) "
                       "opaque=%u matching=%u palette16=%08x rgba=%08x\n",
                       projectileReceipt.sourceMapIndex,
                       projectileReceipt.sourceMapX,
                       projectileReceipt.sourceMapY,
                       projectileReceipt.sourceProjectileSlot,
                       projectileReceipt.objectMaterial,
                       projectileReceipt.flipFlags,
                       projectileReceipt.transparentColor,
                       copied, width, height, opaque, matching, checksum, rgbaChecksum);
                if (projectileOk &&
                    getenv("FIRESTAFF_DM1_PUBLIC_PROJECTILE_MODERN_PROBE"))
                    projectileOk = verify_public_projectile_modern_scene(
                        &state, projectileFrame, &projectileReceipt,
                        rgba, width, height);
                if (projectileOk &&
                    getenv("FIRESTAFF_DM1_PUBLIC_PROJECTILE_HOST_PROBE")) {
                    static uint16_t hostIds[448u * 272u];
                    static uint8_t classicExpanded[640u * 400u * 4u];
                    uint8_t palette6[256][3];
                    unsigned int hostOpaque = 0, hostMismatch = 0;
                    unsigned int outsideChanged = 0;
                    unsigned int tickBefore = state.world.gameTick;
                    unsigned short thingBefore =
                        (unsigned short)state.world.projectiles.entries[0].reserved1;
                    int oldMode = state.presentationMode;
                    int presentedW = 0, presentedH = 0;
                    const uint8_t *presented = NULL;
                    if(getenv("FIRESTAFF_DM1_PUBLIC_PROJECTILE_MOTION_PROBE")){
                        setenv("FIRESTAFF_DM1_MODERN_SOURCE_PROJECTILE_MOTION","1",1);
                        setenv("FIRESTAFF_DM1_MODERN_TAA","0",1);
                    }
                    if(getenv("FIRESTAFF_DM1_PUBLIC_PROJECTILE_MOTION_TAA_PROBE")&&
                       !getenv("FIRESTAFF_DM1_MODERN_TAA"))
                        setenv("FIRESTAFF_DM1_MODERN_TAA","1",1);
                    state.presentationMode = M12_PRESENTATION_V22_MODERN;
                    /* Capture ownership in the same presentation mode. */
                    M11_GameView_Draw(&state,projectileFrame,320,200);
                    projectileOk = M11_Render_Init(640, 400, M11_SCALE_2X) == M11_RENDER_OK &&
                        dm1_viewport_3d_build_pc34_indexed_palette_for_map(
                            M11_GameView_GetDungeonPaletteIndex(&state),
                            &state.world.dungeon->maps[1], palette6) &&
                        M11_Render_SetIndexedPaletteRgb6(palette6) == M11_RENDER_OK &&
                        M11_Render_ExpandEpxIndexedRGBA(projectileFrame, 320, 200,
                            classicExpanded, 640 * 4) &&
                        M11_MainLoop_TestPresentDm1ModernScene(&state, projectileFrame) &&
                        M11_MainLoop_TestCopyDm1ModernMaterialIds(hostIds,
                            448u * 272u);
                    presented = M11_Render_GetPresentedRGBA(&presentedW, &presentedH);
                    projectileOk = projectileOk && presented &&
                        presentedW == 1280 && presentedH == 800 &&
                        state.world.gameTick == tickBefore &&
                        state.world.projectiles.entries[0].reserved3 &&
                        (unsigned short)state.world.projectiles.entries[0].reserved1 == thingBefore;
                    if (projectileOk) for (int yy = 0; yy < 272; ++yy)
                        for (int xx = 0; xx < 448; ++xx) {
                            int sx = xx / 2 - projectileReceipt.destinationX;
                            int sy = yy / 2 + 33 - projectileReceipt.destinationY;
                            int expected = sx >= 0 && sy >= 0 &&
                                sx < 64 && sy < 16 &&
                                rgba[((size_t)sy * 64u + (size_t)sx) * 4u + 3u] != 0;
                            int actual = hostIds[(size_t)yy * 448u + (size_t)xx] == 15u;
                            hostOpaque += actual;
                            hostMismatch += actual != expected;
                        }
                    if (projectileOk)
                        outsideChanged = projectile_hud_changes(presented, classicExpanded);
                    printf("PUBLIC_PROJECTILE_HOST modern=%u expected=%u mismatch=%u outside=%u\n",
                           hostOpaque, 638u * 4u, hostMismatch, outsideChanged);
                    projectileOk = projectileOk && hostOpaque == 638u * 4u &&
                        !hostMismatch && !outsideChanged;
                    state.presentationMode = oldMode;
                }
                if (!projectileOk) {
                    fputs("FAIL: public source projectile art receipt differs\n", stderr);
                    M11_GameView_Shutdown(&state);
                    return 1;
                }
                if (getenv("FIRESTAFF_DM1_PUBLIC_PROJECTILE_FOLLOWUP")) {
                    for (int step = 0; step < 3; ++step) {
                        M11_Dm1ProjectileHostPresentationReceipt next = {0};
                        (void)M11_GameView_AdvanceIdleTick(&state);
                        M11_GameView_Draw(&state, projectileFrame, 320, 200);
                        M11_GameView_GetDm1ProjectileHostPresentationReceipt(&next);
                        if (step == 1 &&
                            getenv("FIRESTAFF_DM1_PUBLIC_PROJECTILE_HOST_PROBE")) {
                            int oldMode = state.presentationMode;
                            state.presentationMode = M12_PRESENTATION_V22_MODERN;
                            int admitted = M11_MainLoop_TestPresentDm1ModernScene(
                                &state, projectileFrame);
                            state.presentationMode = oldMode;
                            printf("PUBLIC_PROJECTILE_RETIRED_HOST admitted=%d\n", admitted);
                            if (admitted) return 1;
                        }
                        if (step == 0) {
                            M11_Dm1CreatureHostPresentationReceipt nextMummy = {0};
                            M11_GameView_GetDm1CreatureHostPresentationReceipt(&nextMummy);
                            printf("PUBLIC_PROJECTILE_NEXT_MUMMY valid=%d thing=%04x gfx=%d rect=(%d,%d,%d,%d)\n",
                                nextMummy.valid, nextMummy.groupThing, nextMummy.graphicsId,
                                nextMummy.destinationX, nextMummy.destinationY,
                                nextMummy.destinationW, nextMummy.destinationH);
                        }
                        if (step == 0) {
                            uint8_t owner449[224u * 136u];
                            uint8_t rgba449[54u * 13u * 4u];
                            unsigned int rw = 0, rh = 0, hash = 2166136261u;
                            int page = M11_GameView_CopyDm1ModernStaticOwnership(
                                &state, owner449, sizeof(owner449));
                            int copy = M11_GameView_CopyDm1ProjectileProjectedRgba(
                                &state, rgba449, sizeof(rgba449), &rw, &rh);
                            unsigned int opaque449 = 0, final449 = 0;
                            if (copy) for (unsigned int at = 0; at < rw * rh * 4u; ++at)
                                hash = (hash ^ rgba449[at]) * 16777619u;
                            if (copy) for (unsigned int yy = 0; yy < rh; ++yy)
                                for (unsigned int xx = 0; xx < rw; ++xx) {
                                    size_t source = ((size_t)yy * rw + xx) * 4u;
                                    size_t target = (size_t)(next.destinationY + (int)yy) * 320u +
                                        (size_t)(next.destinationX + (int)xx);
                                    if (!rgba449[source + 3u]) continue;
                                    ++opaque449;
                                    if (!memcmp(rgba449 + source,
                                            palette[projectileFrame[target]], 3u)) ++final449;
                                }
                            printf("PUBLIC_PROJECTILE_NEXT_SOURCE page=%d same=%d copy=%d size=%u,%u rgba=%08x final=%u/%u\n",
                                page, page && memcmp(staticBefore, owner449,
                                    sizeof(owner449)) == 0, copy, rw, rh, hash,
                                final449, opaque449);
                            printf("PUBLIC_PROJECTILE_NEXT_RECEIPT valid=%d lane=%d map=%d,%d,%d slot=%d object=%d gfx=%d rect=%d,%d,%d,%d transparent=%d flip=%d active=%d\n",
                                next.valid, next.projectileLane, next.sourceMapIndex,
                                next.sourceMapX, next.sourceMapY, next.sourceProjectileSlot,
                                next.objectMaterial, next.graphicsId,
                                next.destinationX, next.destinationY,
                                next.destinationW, next.destinationH,
                                next.transparentColor, next.flipFlags,
                                state.world.projectiles.entries[0].reserved3);
                            if (!page || memcmp(staticBefore, owner449,
                                    sizeof(owner449)) != 0 || !copy ||
                                rw != 54u || rh != 13u ||
                                hash != 0xd4fa3552u || final449 != 441u ||
                                opaque449 != 441u || !next.valid ||
                                !next.projectileLane || next.sourceMapIndex != 1 ||
                                next.sourceMapX != 6 || next.sourceMapY != 1 ||
                                next.sourceProjectileSlot != 0 ||
                                next.objectMaterial != 1 || next.graphicsId != 523 ||
                                next.destinationX != 49 || next.destinationY != 68 ||
                                next.destinationW != 54 || next.destinationH != 13 ||
                                next.transparentColor != 10 || next.flipFlags ||
                                !state.world.projectiles.entries[0].reserved3 ||
                                (unsigned short)state.world.projectiles.entries[0].reserved1 != 0x9827u)
                                return 1;
                            if (getenv("FIRESTAFF_DM1_PUBLIC_PROJECTILE_MODERN_PROBE") &&
                                !verify_public_projectile_modern_scene(&state,
                                    projectileFrame, &next, rgba449, rw, rh)) return 1;
                            printf("PUBLIC_PROJECTILE_NEXT_PARTY map=%d pose=%d,%d,%d tick=%u source=%s\n",
                                state.world.party.mapIndex, state.world.party.mapX,
                                state.world.party.mapY, state.world.party.direction,
                                state.world.gameTick, state.sourceId);
                            if (getenv("FIRESTAFF_DM1_PUBLIC_PROJECTILE_HOST_PROBE")) {
                                static uint16_t ids449[448u * 272u];
                                static uint8_t classic449[640u * 400u * 4u];
                                uint8_t palette6[256][3];
                                unsigned int count449 = 0, mismatch449 = 0, outside449 = 0;
                                unsigned int tick449 = state.world.gameTick;
                                int oldMode = state.presentationMode;
                                int presentW = 0, presentH = 0;
                                const uint8_t *presented449 = NULL;
                                int spriteProbe=getenv("FIRESTAFF_DM1_PUBLIC_SPRITE_LUMINANCE_HOST_PROBE")!=NULL;
                                if(spriteProbe){
                                    unsetenv("FIRESTAFF_DM1_MODERN_SOURCE_SPRITE_LUMINANCE");
                                    setenv("FIRESTAFF_DM1_MODERN_TAA","0",1);
                                    setenv("FIRESTAFF_DM1_MODERN_EXPOSURE","0",1);
                                }
                                state.presentationMode = M12_PRESENTATION_V22_MODERN;
                                M11_GameView_Draw(&state,projectileFrame,320,200);
                                int hostOk = dm1_viewport_3d_build_pc34_indexed_palette_for_map(
                                        M11_GameView_GetDungeonPaletteIndex(&state),
                                        &state.world.dungeon->maps[1], palette6) &&
                                    M11_Render_SetIndexedPaletteRgb6(palette6) == M11_RENDER_OK &&
                                    M11_Render_ExpandEpxIndexedRGBA(projectileFrame,
                                        320, 200, classic449, 640 * 4) &&
                                    M11_MainLoop_TestPresentDm1ModernScene(&state, projectileFrame) &&
                                    M11_MainLoop_TestCopyDm1ModernMaterialIds(ids449,
                                        448u * 272u);
                                presented449 = M11_Render_GetPresentedRGBA(&presentW, &presentH);
                                hostOk = hostOk && presented449 &&
                                    presentW == 1280 && presentH == 800 &&
                                    state.world.gameTick == tick449 &&
                                    state.world.projectiles.entries[0].reserved3 &&
                                    (unsigned short)state.world.projectiles.entries[0].reserved1 == 0x9827u;
                                if (hostOk) for (int yy = 0; yy < 272; ++yy)
                                    for (int xx = 0; xx < 448; ++xx) {
                                        int sx = xx / 2 - next.destinationX;
                                        int sy = yy / 2 + 33 - next.destinationY;
                                        int expected = sx >= 0 && sy >= 0 &&
                                            sx < 54 && sy < 13 &&
                                            rgba449[((size_t)sy * 54u + (size_t)sx) * 4u + 3u] != 0;
                                        int actual = ids449[(size_t)yy * 448u + (size_t)xx] == 15u;
                                        count449 += actual;
                                        mismatch449 += expected != actual;
                                    }
                                if (hostOk)
                                    outside449 = projectile_hud_changes(presented449, classic449);
                                printf("PUBLIC_PROJECTILE_NEXT_HOST valid=%d mask=%u mismatch=%u outside=%u\n",
                                    hostOk, count449, mismatch449, outside449);
                                if(hostOk&&getenv("FIRESTAFF_DM1_PUBLIC_PROJECTILE_MOTION_TAA_PROBE")){
                                    unsigned long long error=0,laneError[3]={0};
                                    unsigned channels=0,laneChannels[3]={0};
                                    for(int y=0;y<272;y++)for(int x=0;x<448;x++){
                                        int sy=y/2+33-next.destinationY;
                                        int oldX=x/2-projectileReceipt.destinationX;
                                        int newX=x/2-next.destinationX;
                                        int oldY=y/2+33-projectileReceipt.destinationY;
                                        int oldOwned=oldY>=0&&oldY<16&&oldX>=0&&oldX<64&&rgba[
                                            ((size_t)oldY*64u+oldX)*4u+3u];
                                        int newOwned=sy>=0&&sy<13&&newX>=0&&newX<54&&rgba449[
                                            ((size_t)sy*54u+newX)*4u+3u];
                                        if(!oldOwned&&!newOwned)continue;
                                        size_t at=((size_t)(y+66)*640u+x)*4u;
                                        int lane=newOwned?(oldOwned?0:1):2;
                                        for(int c=0;c<3;c++){
                                            unsigned delta=(unsigned)abs((int)presented449[projectile_host_sample(x,y+66)+c]-classic449[at+c]);
                                            error+=delta;laneError[lane]+=delta;
                                        }
                                        laneChannels[lane]+=3;
                                        channels+=3;
                                    }
                                    printf("PUBLIC_PROJECTILE_MOTION_TAA union_MAE=%.3f channels=%u\n",
                                        channels?(double)error/channels:0,channels);
                                    printf("PUBLIC_PROJECTILE_MOTION_TAA overlap=%.3f leading=%.3f trailing=%.3f\n",
                                        laneChannels[0]?(double)laneError[0]/laneChannels[0]:0,
                                        laneChannels[1]?(double)laneError[1]/laneChannels[1]:0,
                                        laneChannels[2]?(double)laneError[2]/laneChannels[2]:0);
                                    hostOk=hostOk&&channels>0;
                                }
                                if(hostOk&&getenv("FIRESTAFF_DM1_PUBLIC_PROJECTILE_MOTION_PROBE")){
                                    static float motion[448u*272u*2u];
                                    double vx[2]={0},vy[2]={0},error[2]={0};
                                    unsigned count=0;
                                    for(int pass=0;pass<2&&hostOk;pass++){
                                        if(pass){
                                            unsetenv("FIRESTAFF_DM1_MODERN_SOURCE_PROJECTILE_MOTION");
                                            hostOk=M11_MainLoop_TestPresentDm1ModernScene(&state,projectileFrame);
                                        }
                                        hostOk=hostOk&&M11_MainLoop_TestCopyDm1ModernVelocity(
                                            motion,448u*272u*2u);
                                        if(!hostOk)break;
                                        for(size_t p=0;p<448u*272u;p++)if(ids449[p]==15u){
                                            vx[pass]+=motion[p*2u];vy[pass]+=motion[p*2u+1u];
                                            /* The new C2900 size invalidates rigid-motion history. */
                                            error[pass]+=fabsf(motion[p*2u])+
                                                         fabsf(motion[p*2u+1u]);
                                            if(!pass)count++;
                                        }
                                    }
                                    printf("PUBLIC_PROJECTILE_MOTION pixels=%u enabled=(%.3f,%.3f) "
                                           "disabled=(%.3f,%.3f) error=%.5f,%.5f\n",count,
                                        count?vx[0]/count:0,count?vy[0]/count:0,
                                        count?vx[1]/count:0,count?vy[1]/count:0,
                                        count?error[0]/count:0,count?error[1]/count:0);
                                    hostOk=hostOk&&count==1764u&&error[0]/count<0.02&&error[1]/count<0.02;
                                }
                                if(hostOk&&spriteProbe){
                                    static uint16_t priorIds[448u*272u];
                                    unsigned long long error[2]={0};
                                    unsigned channels=0,changed=0,hud=0;
                                    memcpy(priorIds,ids449,sizeof(priorIds));
                                    for(int pass=0;pass<2&&hostOk;pass++){
                                        if(pass){
                                            setenv("FIRESTAFF_DM1_MODERN_SOURCE_SPRITE_LUMINANCE","1",1);
                                            hostOk=M11_MainLoop_TestPresentDm1ModernScene(&state,projectileFrame)&&
                                                M11_MainLoop_TestCopyDm1ModernMaterialIds(ids449,448u*272u);
                                            presented449=M11_Render_GetPresentedRGBA(&presentW,&presentH);
                                            hostOk=hostOk&&presented449&&presentW==1280&&presentH==800;
                                        }
                                        if(!hostOk)break;
                                        hud+=projectile_hud_changes(presented449,classic449);
                                        for(int y=66;y<338;y++)for(int x=0;x<448;x++){
                                            size_t at=((size_t)y*640u+x)*4u;
                                            size_t p=(size_t)(y-66)*448u+x;
                                            if(pass)changed+=ids449[p]!=priorIds[p];
                                            if(ids449[p]!=15u)continue;
                                            for(int c=0;c<3;c++)
                                                error[pass]+=(unsigned)abs((int)presented449[projectile_host_sample(x,y)+c]-classic449[at+c]);
                                            if(!pass)channels+=3;
                                        }
                                    }
                                    printf("PUBLIC_SPRITE_LUMINANCE_HOST baseline=%.3f calibrated=%.3f "
                                           "channels=%u id_changes=%u hud=%u\n",
                                        channels?(double)error[0]/channels:0,
                                        channels?(double)error[1]/channels:0,channels,changed,hud);
                                    hostOk=hostOk&&channels&&error[1]<error[0]&&!changed&&!hud;
                                    unsetenv("FIRESTAFF_DM1_MODERN_SOURCE_SPRITE_LUMINANCE");
                                }
                                state.presentationMode = oldMode;
                                if (!hostOk || count449 != 441u * 4u ||
                                    mismatch449 || outside449) return 1;
                            }
                        }
                        printf("PUBLIC_PROJECTILE_NEXT step=%d tick=%u valid=%d owner=%d:%d,%d slot=%d gfx=%d rect=(%d,%d,%d,%d) c14=%d,%d,%d associated=%04x\n",
                            step, state.world.gameTick, next.valid,
                            next.sourceMapIndex, next.sourceMapX, next.sourceMapY,
                            next.sourceProjectileSlot, next.graphicsId,
                            next.destinationX, next.destinationY,
                            next.destinationW, next.destinationH,
                            state.world.projectiles.entries[0].mapIndex,
                            state.world.projectiles.entries[0].mapX,
                            state.world.projectiles.entries[0].mapY,
                            (unsigned short)state.world.projectiles.entries[0].reserved1);
                    }
                }
            }
        }
        M11_GameView_Shutdown(&state);
        return 0;
    }
    if (retreatProbe) {
        int ok = probe_legal_mummy_retreat(&state, &eventAudit);
        M11_GameView_Shutdown(&state);
        return ok ? 0 : 1;
    }
    if (artProbe) {
        const char *captureDir = getenv("FIRESTAFF_DM1_T447_LIVE_CAPTURE_DIR");
        if (captureDir && captureDir[0] &&
            !capture_t447_live_modern(&state, captureDir)) {
            fputs("FAIL: public T447 live Modern capture was unavailable\n",
                  stderr);
            M11_GameView_Shutdown(&state);
            return 1;
        }
        int ok = verify_public_mummy_modern_art_probe(&state);
        M11_GameView_Shutdown(&state);
        return ok ? 0 : 1;
    }
    /* Compare the authenticated baseline damage before shielding subsequent
     * retries, so a source miss cannot kill the party during PUNCH coverage. */
    state.world.magic.partyShieldDefense = 100u;
    {
        int group169Active = 0;
        int group169StateKind = -1;
        int group169X = -1;
        int group169Y = -1;
        for (i = 0; i < (size_t)state.world.creatureAICount; ++i) {
            const struct CreatureAIState_Compat* ai = &state.world.creatureAI[i];
            if (ai->reserved0 == 169 && ai->groupMapIndex == 1) {
                group169Active = 1;
                group169StateKind = ai->stateKind;
                group169X = ai->groupMapX;
                group169Y = ai->groupMapY;
                break;
            }
        }
        if (!group169Active || state.world.pc34ActiveGroupSourceCount <= 0 ||
            group169StateKind != AI_STATE_ATTACK ||
            state.world.things->groups[169].behavior != DM1_BEHAVIOR_ATTACK) {
            fputs("FAIL: original group #169 did not enter natural attack behavior\n",
                  stderr);
            M11_GameView_Shutdown(&state);
            return 1;
        }
        if (!dm1_real_group_owner_census(state.world.dungeon, state.world.things,
                169, 1, group169X, group169Y)) {
            fputs("FAIL: original group #169 physical/raw/typed owner disagrees with active coordinates\n",
                  stderr);
            M11_GameView_Shutdown(&state);
            return 1;
        }
        if (abs(group169X - state.world.party.mapX) +
                abs(group169Y - state.world.party.mapY) > 1) {
            fputs("FAIL: original group #169 did not approach the party\n",
                  stderr);
            M11_GameView_Shutdown(&state);
            return 1;
        }
        if (group169X != state.world.party.mapX ||
            group169Y != state.world.party.mapY + 1) {
            fputs("FAIL: original group #169 is not in the party's forward cell\n",
                  stderr);
            M11_GameView_Shutdown(&state);
            return 1;
        }
    }
    {
        const int32_t ninjaXpBefore =
            state.world.lifecycle.champions[0].skills20[1].experience;
        const int32_t fightXpBefore =
            state.world.lifecycle.champions[0].skills20[9].experience;
        const int32_t ninjaXpStart = ninjaXpBefore;
        const int32_t fightXpStart = fightXpBefore;
        monsterHpBeforePunch = group_health_total(
            &state.world.things->groups[169]);
        monsterHpAfterPunch = monsterHpBeforePunch;
        /* ReDMCSB MENU.C:803-840, F0391 selects an action-list row and
         * dispatches F0407 before clearing the acting champion. PUNCH uses
         * source randomness and can miss, so retry through the ordinary
         * cooldown/action-menu path until the original group takes damage. */
        for (int punchAttempt = 0;
             punchAttempt < 24 && monsterHpAfterPunch >= monsterHpBeforePunch;
             ++punchAttempt) {
            int waitGuard = 0;
            while (state.actionDisabledTicks[0] > 0 && waitGuard++ < 256)
                audited_idle_tick(&state, &eventAudit);
            if (state.actionDisabledTicks[0] > 0 ||
                !M11_GameView_GetV1ActionIconCellZone(0,
                    &clickX, &clickY, &clickW, &clickH) ||
                audited_pointer(&state,
                    clickX + clickW / 2, clickY + clickH / 2,
                    M11_DM1_MOUSE_MASK_LEFT, &eventAudit) == M11_GAME_INPUT_IGNORED ||
                state.actingChampionOrdinal != 1 ||
                !M11_GameView_GetActingActionIndices(&state, actions) ||
                actions[0] != 6 || actions[1] != 7 || actions[2] != 8 ||
                !M11_GameView_GetV1ActionMenuRowZone(0,
                    &clickX, &clickY, &clickW, &clickH) ||
                audited_pointer(&state,
                    clickX + clickW / 2, clickY + clickH / 2,
                    M11_DM1_MOUSE_MASK_LEFT, &eventAudit) == M11_GAME_INPUT_IGNORED) {
                fputs("FAIL: ordinary pointer route could not repeat first-monster PUNCH\n",
                      stderr);
                M11_GameView_Shutdown(&state);
                return 1;
            }
            for (tick = 0; tick < 5; ++tick)
                audited_idle_tick(&state, &eventAudit);
            monsterHpAfterPunch = group_health_total(
                &state.world.things->groups[169]);
        }
        /* PUNCH awards 8 base experience to skill 9 (FIGHT) and mirrors it
         * to skill 1 (NINJA), even on an ordinary miss. */
        if (state.world.lifecycle.champions[0].skills20[1].experience <= ninjaXpStart ||
            state.world.lifecycle.champions[0].skills20[9].experience <= fightXpStart ||
            state.world.lifecycle.champions[0].skills20[1].experience - ninjaXpStart !=
                state.world.lifecycle.champions[0].skills20[9].experience - fightXpStart) {
            fputs("FAIL: live PUNCH did not award matching Ninja/Fight XP\n", stderr);
            M11_GameView_Shutdown(&state);
            return 1;
        }
        if (monsterHpAfterPunch >= monsterHpBeforePunch) {
            fprintf(stderr,
                    "FAIL: authentic PC34 PUNCH missed all %d source retries against group #169 (%u HP)\n",
                    24, monsterHpBeforePunch);
            M11_GameView_Shutdown(&state);
            return 1;
        }
    }
    {
        struct ChampionState_Compat saved = state.world.party.champions[0];
        struct ChampionState_Compat *champ =
            &state.world.party.champions[0];
        int feetIcon;
        int expectedMaxLoad;
        int withStaleCache;
        int withFreshCache;

        /* F0309 feeds F0312 from live stamina, wounds and footwear. Exercise
         * the real loaded HoC champion after changing those source fields,
         * and ensure neither the M11 cache nor an F0312 call relies on its
         * previous maxLoad value. */
        champ->stamina.current = champ->stamina.maximum / 4u;
        champ->wounds = (unsigned short)(champ->wounds | (1u << 4));
        feetIcon = dm1_v1_dungeon_get_object_icon_index_pc34(
            state.world.things, champ->inventory[CHAMPION_SLOT_FEET],
            state.world.party.direction);
        champ->maxLoad = 1u;
        withStaleCache = F0312_CHAMPION_HandStrengthBaseline_Compat(
            &state.world, champ, 0, 80);
        expectedMaxLoad = F0309_CHAMPION_GetMaximumLoadForSource_Compat(
            champ, feetIcon, state.world.pc34F0306FirstOperandFirst);
        champ->maxLoad = (unsigned short)expectedMaxLoad;
        withFreshCache = F0312_CHAMPION_HandStrengthBaseline_Compat(
            &state.world, champ, 0, 80);
        if (withStaleCache != withFreshCache) {
            fputs("FAIL: F0312 used stale maxLoad after live stat changes\n",
                  stderr);
            M11_GameView_Shutdown(&state);
            return 1;
        }
        champ->maxLoad = 1u;
        audited_idle_tick(&state, &eventAudit);
        expectedMaxLoad = F0309_CHAMPION_GetMaximumLoadForSource_Compat(
            champ, dm1_v1_dungeon_get_object_icon_index_pc34(
                state.world.things, champ->inventory[CHAMPION_SLOT_FEET],
                state.world.party.direction),
            state.world.pc34F0306FirstOperandFirst);
        if ((int)champ->maxLoad != expectedMaxLoad) {
            fputs("FAIL: DM1 PC34 did not refresh cached F0309 maxLoad\n",
                  stderr);
            M11_GameView_Shutdown(&state);
            return 1;
        }
        *champ = saved;
    }
    /* F0207 attacks once when the source creature enters its attack
     * animation. ReDMCSB GROUP.C:2344 then clears the C38 attack latch so the
     * per-creature timeline can attack again. Prove the recurrence while the
     * original group is still alive, after exercising the player's action
     * path. A full shield keeps this long source-time probe from ending the
     * run through champion death. */
    if (state.world.things->groups[169].health[0] == 0) {
        fputs("FAIL: first monster died before the repeated-attack probe\n",
              stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    attackAfterFirstEncounter = state.world.lifecycle.lastCreatureAttackTime;
    encounterTickStart = state.world.gameTick;
    hpAfterFirstEncounter = state.world.party.champions[0].hp.current;
    state.world.magic.partyShieldDefense = 100u;
    for (tick = 0; tick < 1500; ++tick) {
        int emissionIndex;
        if (state.partyDead || state.world.partyDead) break;
        audited_idle_tick(&state, &eventAudit);
        for (emissionIndex = 0;
             emissionIndex < state.lastTickResult.emissionCount;
             ++emissionIndex) {
            const struct TickEmission_Compat *emission =
                &state.lastTickResult.emissions[emissionIndex];
            if (emission->kind == EMIT_CREATURE_ATTACK &&
                emission->payload[0] == 169) {
                ++repeatedGroup169Attacks;
            }
        }
    }
    if (state.world.lifecycle.lastCreatureAttackTime <=
            attackAfterFirstEncounter || repeatedGroup169Attacks == 0) {
        fprintf(stderr,
            "FAIL: source group #169 did not attack again in 21 seconds "
            "(attacks=%d group=%u hp=%u->%u gameTick=%u->%u "
            "attackTick=%u->%u)\n",
            repeatedGroup169Attacks,
            (unsigned int)state.world.things->groups[169].health[0],
            (unsigned int)hpAfterFirstEncounter,
            (unsigned int)state.world.party.champions[0].hp.current,
            (unsigned int)encounterTickStart,
            (unsigned int)state.world.gameTick,
            (unsigned int)attackAfterFirstEncounter,
            (unsigned int)state.world.lifecycle.lastCreatureAttackTime);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    if (eventAudit.dropped != 0 || eventAudit.sequenceError ||
        eventAudit.playerAttacks == 0 || eventAudit.playerDamage == 0 ||
        eventAudit.monsterMoves == 0 || eventAudit.monsterAttacks == 0 ||
        eventAudit.group169Attacks == 0 ||
        (naturalDamage > 0 && eventAudit.championHpLoss == 0) ||
        (naturalDamage > 0 &&
         (!eventAudit.championHurtC20Queued ||
          !eventAudit.championHurtC20Played ||
          eventAudit.championHurtC20Missing))) {
        fprintf(stderr,
            "FAIL: authentic PC34 debug receipts missed runtime events "
            "(dropped=%llu sequenceError=%d player=%u playerDamage=%u "
            "monsterMove=%u monsterAttack=%u group169=%u championDamage=%u "
            "championHpLoss=%u naturalDamage=%u hurtC20=%u/%u missing=%d)\n",
            (unsigned long long)eventAudit.dropped, eventAudit.sequenceError,
            eventAudit.playerAttacks, eventAudit.playerDamage,
            eventAudit.monsterMoves, eventAudit.monsterAttacks,
            eventAudit.group169Attacks, eventAudit.championDamage,
            eventAudit.championHpLoss, naturalDamage,
            eventAudit.championHurtC20Queued,
            eventAudit.championHurtC20Played,
            eventAudit.championHurtC20Missing);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    M11_GameView_Shutdown(&state);
    printf("PASS: authentic PC34 combat and debug receipts "
           "player=%u playerDamage=%u monsterMoves=%u monsterAttacks=%u "
           "group169Attacks=%u championHpLoss=%u naturalDamage=%u "
           "hurtC20=%u/%u "
           "partyShield=%ld\n",
           eventAudit.playerAttacks, eventAudit.playerDamage,
           eventAudit.monsterMoves, eventAudit.monsterAttacks,
           eventAudit.group169Attacks, eventAudit.championHpLoss,
           naturalDamage, eventAudit.championHurtC20Queued,
           eventAudit.championHurtC20Played, partyShieldDefense);
    return 0;
}

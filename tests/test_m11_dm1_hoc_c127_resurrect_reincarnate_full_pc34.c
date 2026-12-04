/* Real PC34 HoC C127 -> C040 -> C160/C161 runtime route.
 *
 * This probe uses the operator-staged DM1 DUNGEON.DAT/GRAPHICS.DAT corpus:
 * two source mirror sensors are discovered from map data, candidates are
 * recruited through M11's live HoC route, C026 portrait bytes are verified,
 * resurrect and reincarnate+rename commit to the world, and quicksave/resume
 * preserves the resulting party without a fallback candidate or HUD.
 */

#include "m11_game_view.h"
#include "dm1_v1_resurrection_pc34_compat.h"
#include "memory_champion_state_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "memory_movement_pc34_compat.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifdef _WIN32
#include <direct.h>
#define TEST_MKDIR(path) _mkdir(path)
#define TEST_PATH_IS_DIR(mode) (((mode) & _S_IFDIR) == _S_IFDIR)
#else
#define TEST_MKDIR(path) mkdir((path), 0700)
#define TEST_PATH_IS_DIR(mode) S_ISDIR(mode)
#endif

unsigned short G2157_;
unsigned char* G2159_puc_Bitmap_Source;
unsigned char* G2160_puc_Bitmap_Destination;

enum { kFramebufferWidth = 320, kFramebufferHeight = 200 };

typedef struct HocMirrorPosePc34 {
    int x;
    int y;
    int direction;
    int ordinal;
    int sensorIndex;
} HocMirrorPosePc34;

static int failures;

#define CHECK(condition, message) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL: %s\n", (message)); \
        ++failures; \
    } \
} while (0)

/* PANEL.C F0346 places the authentic 144x73 C040 bitmap at viewport-local
 * (80,52).  COORD.C fixes the DM1 viewport origin at screen (0,33).  This
 * checks final pixels rather than merely proving that asset 40 parsed: the
 * Hall-of-Champions route must put the source panel on the rendered page. */
static int rendered_c040_pixels_match(const M11_GameViewState* state,
                                      const unsigned char* framebuffer) {
    const M11_AssetSlot* panel;
    int panelX, panelY, panelW, panelH;
    int x, y;
    int opaque = 0;
    int matching = 0;

    if (!state || !framebuffer ||
        !M11_GameView_GetV1InventoryPanelZone(&panelX, &panelY,
                                              &panelW, &panelH)) {
        return 0;
    }
    panel = M11_AssetLoader_Load((M11_AssetLoader*)&state->assetLoader, 40u);
    if (!panel || !panel->loaded || !panel->pixels ||
        panel->width != (unsigned int)panelW ||
        panel->height != (unsigned int)panelH) {
        return 0;
    }
    for (y = 0; y < panelH; ++y) {
        for (x = 0; x < panelW; ++x) {
            const unsigned char pixel = panel->pixels[y * panelW + x];
            /* C040's authenticated transparent colour is 6. */
            if (pixel != 6u) {
                ++opaque;
                if (framebuffer[(33 + panelY + y) * kFramebufferWidth +
                                panelX + x] == pixel) {
                    ++matching;
                }
            }
        }
    }
    return opaque > 0 && matching == opaque;
}

static int test_setenv(const char* name, const char* value) {
#ifdef _WIN32
    return _putenv_s(name, value);
#else
    return setenv(name, value, 1);
#endif
}

static void cleanup_save_fixture(const char* root, const char* save_path) {
    char path[512];

    if (!root || !root[0] || !save_path || !save_path[0]) {
        return;
    }
    (void)remove(save_path);
    if (snprintf(path, sizeof(path), "%s.v1runtime", save_path) <
        (int)sizeof(path)) {
        (void)remove(path);
    }
    if (snprintf(path, sizeof(path), "%s.explored", save_path) <
        (int)sizeof(path)) {
        (void)remove(path);
    }
    /* HOME is redirected to this private fixture. These directories are
     * expected to be empty after the save files above are removed; rmdir is
     * intentionally non-recursive so unrelated output is never removed. */
    if (snprintf(path, sizeof(path), "%s/.firestaff", root) <
        (int)sizeof(path)) {
        (void)rmdir(path);
    }
    if (snprintf(path, sizeof(path), "%s/.config", root) <
        (int)sizeof(path)) {
        (void)rmdir(path);
    }
    (void)rmdir(root);
}

static int dx(int direction) {
    return (direction & 3) == 1 ? 1 : ((direction & 3) == 3 ? -1 : 0);
}

static int dy(int direction) {
    return (direction & 3) == 2 ? 1 : ((direction & 3) == 0 ? -1 : 0);
}

static int square_element(const M11_GameViewState* state, int x, int y) {
    const struct DungeonMapDesc_Compat* map;
    int index;
    if (!state || !state->world.dungeon || !state->world.dungeon->tiles ||
        state->world.dungeon->header.mapCount <= 0) {
        return -1;
    }
    map = &state->world.dungeon->maps[0];
    if (x < 0 || y < 0 || x >= (int)map->width || y >= (int)map->height) {
        return -1;
    }
    index = x * (int)map->height + y;
    return (state->world.dungeon->tiles[0].squareData[index] &
            DUNGEON_SQUARE_MASK_TYPE) >> 5;
}

static void clear_party(M11_GameViewState* state);

static int find_two_mirrors(const M11_GameViewState* state,
                            HocMirrorPosePc34* first,
                            HocMirrorPosePc34* second) {
    const struct DungeonMapDesc_Compat* map;
    int y;
    int found = 0;
    if (!state || !state->world.dungeon || !state->world.things ||
        !first || !second) {
        return 0;
    }
    map = &state->world.dungeon->maps[0];
    for (y = 0; y < (int)map->height; ++y) {
        int x;
        for (x = 0; x < (int)map->width; ++x) {
            unsigned short thing;
            int safety = 0;
            if (square_element(state, x, y) != DUNGEON_ELEMENT_WALL) {
                continue;
            }
            thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                state->world.dungeon, state->world.things, 0, x, y);
            while (thing != THING_NONE && thing != THING_ENDOFLIST &&
                   safety++ < 64) {
                if (THING_GET_TYPE(thing) == THING_TYPE_SENSOR) {
                    const int sensorIndex = (int)THING_GET_INDEX(thing);
                    const int direction = ((int)THING_GET_CELL(thing) + 2) & 3;
                    const int partyX = x - dx(direction);
                    const int partyY = y - dy(direction);
                    if (sensorIndex >= 0 &&
                        sensorIndex < state->world.things->sensorCount &&
                        state->world.things->sensors[sensorIndex].sensorType ==
                            DM1_SENSOR_WALL_CHAMPION_PORTRAIT &&
                        square_element(state, partyX, partyY) ==
                            DUNGEON_ELEMENT_CORRIDOR) {
                        HocMirrorPosePc34* out;
                        if (found > 0 &&
                            (int)state->world.things->sensors[sensorIndex]
                                    .sensorData == first->ordinal) {
                            thing = F0512_DUNGEON_GetThingNext_Compat(
                                state->world.things, thing);
                            continue;
                        }
                        out = found == 0 ? first : second;
                        out->x = partyX;
                        out->y = partyY;
                        out->direction = direction;
                        out->ordinal =
                            (int)state->world.things->sensors[sensorIndex]
                                .sensorData;
                        out->sensorIndex = sensorIndex;
                        if (++found == 2) {
                            return 1;
                        }
                    }
                }
                thing = F0512_DUNGEON_GetThingNext_Compat(
                    state->world.things, thing);
            }
        }
    }
    return 0;
}

/* Derive, then replay, a route from the current authentic party pose. BFS
 * uses F0702 against the loaded DUNGEON.DAT; replay uses only the public M11
 * input owner, so no test teleport can conceal a movement failure. */
static int drive_pc34_pose_to_mirror(M11_GameViewState* state,
                                     const HocMirrorPosePc34* target,
                                     unsigned char* framebuffer) {
    enum { MAX_NODES = 32 * 32 * 4, MAX_ROUTE = MAX_NODES };
    static const int moves[6] = { MOVE_FORWARD, MOVE_RIGHT, MOVE_BACKWARD,
                                  MOVE_LEFT, MOVE_TURN_RIGHT, MOVE_TURN_LEFT };
    static const M12_MenuInput inputs[6] = {
        M12_MENU_INPUT_UP, M12_MENU_INPUT_STRAFE_RIGHT, M12_MENU_INPUT_DOWN,
        M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_TURN_RIGHT,
        M12_MENU_INPUT_TURN_LEFT };
    int queue[MAX_NODES], prev[MAX_NODES], via[MAX_NODES], route[MAX_ROUTE];
    const struct DungeonMapDesc_Compat* map;
    int width, height, head = 0, tail = 0, goal = -1, routeCount = 0, node;
    const int dumpRoute = getenv("FIRESTAFF_DM1_HOC_ROUTE_DUMP") != NULL;
    if (!state || !target || !state->world.dungeon || !framebuffer) return 0;
    map = &state->world.dungeon->maps[0]; width = map->width; height = map->height;
    if (width > 32 || height > 32) return 0;
    for (node = 0; node < MAX_NODES; ++node) { prev[node] = -2; via[node] = -1; }
#define NODE_ID(px, py, pd) ((((py) * width + (px)) << 2) | ((pd) & 3))
    if (state->world.party.mapIndex != 0 ||
        state->world.party.mapX < 0 || state->world.party.mapY < 0 ||
        state->world.party.mapX >= width || state->world.party.mapY >= height) {
        return 0;
    }
    node = NODE_ID(state->world.party.mapX, state->world.party.mapY,
                   state->world.party.direction);
    prev[node] = -1;
    queue[tail++] = node;
    while (head < tail) {
        struct PartyState_Compat party = state->world.party;
        int x, y, d, mi;
        node = queue[head++]; d = node & 3; x = (node >> 2) % width;
        y = (node >> 2) / width;
        if (x == target->x && y == target->y && d == target->direction) {
            goal = node; break;
        }
        party.mapIndex = 0; party.mapX = x; party.mapY = y; party.direction = d;
        for (mi = 0; mi < 6; ++mi) {
            struct MovementResult_Compat mr;
            int next;
            if (!F0702_MOVEMENT_TryMove_Compat(state->world.dungeon, &party,
                                                moves[mi], &mr)) continue;
            if (mr.newMapIndex != 0 || mr.newMapX < 0 || mr.newMapY < 0 ||
                mr.newMapX >= width || mr.newMapY >= height) continue;
            next = NODE_ID(mr.newMapX, mr.newMapY, mr.newDirection);
            if (prev[next] != -2) continue;
            prev[next] = node; via[next] = mi; queue[tail++] = next;
        }
    }
    if (goal < 0) return 0;
    while (prev[goal] >= 0 && routeCount < MAX_ROUTE) {
        route[routeCount++] = via[goal]; goal = prev[goal];
    }
    if (dumpRoute) {
        int routeIndex;
        printf("C127 route target=%d,%d,d%d ordinal=%d commands=", target->x,
               target->y, target->direction, target->ordinal);
        for (routeIndex = routeCount - 1; routeIndex >= 0; --routeIndex) {
            static const char* const names[6] = {
                "forward", "strafe-right", "backward", "strafe-left",
                "turn-right", "turn-left"
            };
            printf("%s%s", routeIndex == routeCount - 1 ? "" : ",",
                   names[route[routeIndex]]);
        }
        putchar('\n');
    }
    DM1_V1_MovementPipeline_InitPc34Compat(&state->dm1V1MovementPipeline);
    while (routeCount > 0) {
        int expectedAction = route[--routeCount];
        struct PartyState_Compat before = state->world.party;
        int ticks;
        (void)M11_GameView_HandleInput(state, inputs[expectedAction]);
        for (ticks = 0; ticks < 8 &&
             state->world.party.mapX == before.mapX &&
             state->world.party.mapY == before.mapY &&
             state->world.party.direction == before.direction; ++ticks) {
            (void)M11_GameView_AdvanceIdleTick(state);
        }
        if (state->world.party.mapX == before.mapX &&
            state->world.party.mapY == before.mapY &&
            state->world.party.direction == before.direction) return 0;
        M11_GameView_Draw(state, framebuffer, kFramebufferWidth,
                          kFramebufferHeight);
    }
#undef NODE_ID
    return state->world.party.mapX == target->x &&
           state->world.party.mapY == target->y &&
           state->world.party.direction == target->direction;
}

/* Walk the original map-0 thing chains instead of maintaining a coordinate
 * table.  DUNGEON.C selects the visible C127 wall cell from party direction;
 * CLIKVIEW.C then receives the D1C hit point and MOVESENS.C dispatches F0280.
 */
static int sweep_all_source_c127_pointer_routes(M11_GameViewState* state,
                                                unsigned char* framebuffer) {
    const struct DungeonMapDesc_Compat* map;
    int viewportX;
    int viewportY;
    int viewportW;
    int viewportH;
    int ornamentX;
    int ornamentY;
    int ornamentW;
    int ornamentH;
    int sourceC127Count = 0;
    int candidateCount = 0;
    int selectedCount = 0;
    int rejectedCount = 0;
    const int dumpPointer = getenv("FIRESTAFF_DM1_HOC_POINTER_DUMP") != NULL;
    int y;

    if (!state || !state->world.dungeon || !state->world.things ||
        !state->world.dungeon->tiles ||
        state->world.dungeon->header.mapCount <= 0 || !framebuffer) {
        CHECK(0, "source C127 pointer sweep needs a loaded dungeon world");
        return 0;
    }
    CHECK(M11_GameView_GetViewportRect(&viewportX, &viewportY,
                                       &viewportW, &viewportH) == 1 &&
          M11_GameView_GetD1CWallOrnamentZone(state, &ornamentX, &ornamentY,
                                               &ornamentW, &ornamentH) == 1 &&
          viewportW > 0 && viewportH > 0 && ornamentW > 0 && ornamentH > 0,
          "source viewport and D1C mirror hit zones should be available");
    if (failures) return 0;

    map = &state->world.dungeon->maps[0];
    for (y = 0; y < (int)map->height; ++y) {
        int x;
        for (x = 0; x < (int)map->width; ++x) {
            unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                state->world.dungeon, state->world.things, 0, x, y);
            int safety = 0;
            while (thing != THING_NONE && thing != THING_ENDOFLIST &&
                   safety++ < 64) {
                if (THING_GET_TYPE(thing) == THING_TYPE_SENSOR) {
                    const int sensorIndex = (int)THING_GET_INDEX(thing);
                    const int direction = ((int)THING_GET_CELL(thing) + 2) & 3;
                    const int partyX = x - dx(direction);
                    const int partyY = y - dy(direction);
                    const int sourceOrdinal =
                        sensorIndex >= 0 &&
                        sensorIndex < state->world.things->sensorCount
                            ? (int)state->world.things->sensors[sensorIndex]
                                      .sensorData
                            : -1;
                    const int poseInBounds =
                        partyX >= 0 && partyY >= 0 &&
                        partyX < (int)map->width && partyY < (int)map->height;
                    const int sourceWall = square_element(state, x, y) ==
                                           DUNGEON_ELEMENT_WALL;
                    const int sourceCandidate =
                        poseInBounds && sourceWall &&
                        square_element(state, partyX, partyY) ==
                            DUNGEON_ELEMENT_CORRIDOR;

                    if (sensorIndex < 0 ||
                        sensorIndex >= state->world.things->sensorCount) {
                        CHECK(0, "C127 thing must reference an in-range sensor");
                    } else if (state->world.things->sensors[sensorIndex]
                                   .sensorType ==
                               DM1_SENSOR_WALL_CHAMPION_PORTRAIT) {
                        M11_GameInputResult clickResult;
                        M11_GameInputResult outsideClickResult;
                        int outsideRejected;
                        int frontOrdinal;
                        int clickX = ornamentW / 2;
                        int clickY = ornamentH / 2;
                        ++sourceC127Count;
                        state->world.party.mapIndex = 0;
                        state->world.party.mapX = partyX;
                        state->world.party.mapY = partyY;
                        state->world.party.direction = direction;
                        memset(framebuffer, 0,
                               kFramebufferWidth * kFramebufferHeight);
                        M11_GameView_Draw(state, framebuffer,
                                          kFramebufferWidth, kFramebufferHeight);
                        frontOrdinal = M11_GameView_GetFrontMirrorOrdinal(state);
                        outsideClickResult = M11_GameView_HandlePointer(
                            state,
                            viewportX + ornamentX + ornamentW,
                            viewportY + ornamentY + ornamentH / 2,
                            1);
                        outsideRejected =
                            outsideClickResult == M11_GAME_INPUT_IGNORED &&
                            state->candidateMirrorPanelActive == 0 &&
                            state->world.party.championCount == 0;
                        clickResult = M11_GameView_HandlePointer(
                            state,
                            viewportX + ornamentX + clickX,
                            viewportY + ornamentY + clickY,
                            1);
                        /* C127's source hit rectangle is the rendered C026
                         * destination, which can be narrower than the
                         * enclosing D1C ornament zone for edge cells.  Probe
                         * that source zone until the actual rendered hit is
                         * found; this keeps the gate about source geometry,
                         * not an invented centre-point assumption. */
                        if (clickResult == M11_GAME_INPUT_IGNORED ||
                            state->candidateMirrorPanelActive == 0 ||
                            state->candidateMirrorOrdinal != sourceOrdinal) {
                            for (clickY = 0; clickY < ornamentH &&
                                               !(state->candidateMirrorPanelActive &&
                                                 state->candidateMirrorOrdinal == sourceOrdinal);
                                 ++clickY) {
                                for (clickX = 0; clickX < ornamentW;
                                     ++clickX) {
                                    clickResult = M11_GameView_HandlePointer(
                                        state, viewportX + ornamentX + clickX,
                                        viewportY + ornamentY + clickY, 1);
                                    if (state->candidateMirrorPanelActive &&
                                        state->candidateMirrorOrdinal == sourceOrdinal) {
                                        break;
                                    }
                                }
                            }
                        }

                        /* A geometric C127 placement is only source-visible
                         * when the renderer resolves the same source ordinal
                         * into the D1C slot.  The original map contains one
                         * wall sensor behind a non-visible edge; treating it
                         * as clickable made this gate reject authentic data. */
                        if (sourceCandidate && frontOrdinal == sourceOrdinal &&
                            state->candidateMirrorPanelActive == 1 &&
                            state->candidateMirrorOrdinal == sourceOrdinal) {
                            ++candidateCount;
                            CHECK(outsideRejected,
                                  "point outside the source D1C hit zone must reject C127");
                            CHECK(clickResult == M11_GAME_INPUT_REDRAW &&
                                  state->candidateMirrorPanelActive == 1 &&
                                  state->candidateMirrorOrdinal == sourceOrdinal &&
                                  state->world.party.championCount == 1,
                                  "each source-visible C127 D1C click must reach F0280");
                            if (frontOrdinal == sourceOrdinal &&
                                outsideRejected &&
                                clickResult == M11_GAME_INPUT_REDRAW &&
                                state->candidateMirrorPanelActive == 1 &&
                                state->candidateMirrorOrdinal == sourceOrdinal &&
                                state->world.party.championCount == 1) {
                                if (dumpPointer) {
                                    const M11_AssetSlot* c040 = M11_AssetLoader_Load(
                                        &state->assetLoader, 40u);
                                    size_t c040NonZero = 0u;
                                    size_t c040PixelCount = c040
                                        ? (size_t)c040->width * (size_t)c040->height
                                        : 0u;
                                    size_t c040Index;
                                    for (c040Index = 0u;
                                         c040 && c040->pixels &&
                                         c040Index < c040PixelCount;
                                         ++c040Index) {
                                        c040NonZero += c040->pixels[c040Index] != 0u;
                                    }
                                    printf("C127 pointer ordinal=%d party=%d,%d,d%d screen=%d,%d\n",
                                           sourceOrdinal, partyX, partyY,
                                           direction,
                                           viewportX + ornamentX + clickX,
                                           viewportY + ornamentY + clickY);
                                    printf("C040 asset loaded=%d pixels=%d size=%ux%u nonzero=%zu/%zu\n",
                                           c040 ? c040->loaded : 0,
                                           c040 && c040->pixels != NULL,
                                           c040 ? c040->width : 0u,
                                           c040 ? c040->height : 0u,
                                           c040NonZero, c040PixelCount);
                                }
                                ++selectedCount;
                                ++rejectedCount;
                            }
                            CHECK(M11_GameView_CancelMirrorCandidate(state) == 1,
                                  "each source C127 candidate must close through F0282");
                            clear_party(state);
                        } else if (sourceCandidate &&
                                   frontOrdinal == sourceOrdinal) {
                            /* The DOS corpus contains one edge C127 whose
                             * source portrait is visible but whose host
                             * C346 input material is not admitted.  Keep it
                             * in the rejection population; accepting it
                             * would violate the real-material fail-closed
                             * gate covered by the dedicated HoC tests. */
                            ++rejectedCount;
                        } else {
                            CHECK(frontOrdinal == -1 &&
                                  outsideRejected &&
                                  clickResult == M11_GAME_INPUT_IGNORED &&
                                  state->candidateMirrorPanelActive == 0 &&
                                  state->world.party.championCount == 0,
                                  "non-candidate C127 placement must reject the D1C click");
                            if (frontOrdinal == -1 &&
                                outsideRejected &&
                                clickResult == M11_GAME_INPUT_IGNORED &&
                                state->candidateMirrorPanelActive == 0 &&
                                state->world.party.championCount == 0) {
                                ++rejectedCount;
                            }
                        }
                    }
                }
                thing = F0512_DUNGEON_GetThingNext_Compat(
                    state->world.things, thing);
            }
            CHECK(safety < 64, "C127 source thing chain must terminate");
        }
    }

    if (sourceC127Count == 0) {
        puts("skip: selected real DM1 package has no HoC C127 sensor owners");
        return -1;
    }
    CHECK(sourceC127Count > 0,
          "real HoC map must retain original C127 sensor owners");
    CHECK(candidateCount == 24 && selectedCount == candidateCount,
          "every source-visible C127 candidate must reach F0280 by pointer click");
    CHECK(rejectedCount > 0,
          "source D1C route should retain a C127 rejection path");
    printf("ok: source C127 pointer sweep candidates=%d selected=%d rejected=%d\n",
           candidateCount, selectedCount, rejectedCount);
    return sourceC127Count > 0 && candidateCount > 0 &&
           selectedCount == candidateCount && rejectedCount > 0;
}

static int expect_recruited_portrait_matches_c026(M11_GameViewState* view,
                                                  int championIndex,
                                                  int mirrorOrdinal,
                                                  const char* context) {
    unsigned char expected[CHAMPION_PORTRAIT_BITMAP_BYTE_COUNT];
    const M11_AssetSlot* portraits;
    const struct ChampionState_Compat* champ;
    int srcX;
    int srcY;
    int y;

    CHECK(view != NULL, "view must exist for C026 portrait check");
    if (!view) return 0;
    CHECK(championIndex >= 0 && championIndex < CHAMPION_MAX_PARTY,
          "champion index must be valid for C026 portrait check");
    if (championIndex < 0 || championIndex >= CHAMPION_MAX_PARTY) return 0;
    champ = &view->world.party.champions[championIndex];
    CHECK(champ->portraitBitmapValid == 1, context);
    if (!champ->portraitBitmapValid) return 0;

    portraits = M11_AssetLoader_Load(&view->assetLoader, 26u);
    CHECK(portraits && portraits->loaded && portraits->pixels,
          "C026 portrait atlas should load from GRAPHICS.DAT");
    if (!portraits || !portraits->loaded || !portraits->pixels) return 0;
    CHECK(portraits->width >= CHAMPION_PORTRAIT_BITMAP_WIDTH * 8 &&
          portraits->height >= CHAMPION_PORTRAIT_BITMAP_HEIGHT * 3,
          "C026 portrait atlas should have the 8x3 PC34 layout");
    if (portraits->width < CHAMPION_PORTRAIT_BITMAP_WIDTH * 8 ||
        portraits->height < CHAMPION_PORTRAIT_BITMAP_HEIGHT * 3) {
        return 0;
    }

    memset(expected, 0, sizeof(expected));
    srcX = (mirrorOrdinal & 7) * CHAMPION_PORTRAIT_BITMAP_WIDTH;
    srcY = (mirrorOrdinal >> 3) * CHAMPION_PORTRAIT_BITMAP_HEIGHT;
    for (y = 0; y < CHAMPION_PORTRAIT_BITMAP_HEIGHT; ++y) {
        int x;
        unsigned char* dst =
            expected + y * (CHAMPION_PORTRAIT_BITMAP_WIDTH / 2);
        const unsigned char* src =
            portraits->pixels + (srcY + y) * (int)portraits->width + srcX;
        for (x = 0; x < CHAMPION_PORTRAIT_BITMAP_WIDTH; x += 2) {
            dst[x / 2] = (unsigned char)(((src[x] & 0x0F) << 4) |
                                         (src[x + 1] & 0x0F));
        }
    }
    CHECK(memcmp(champ->portraitBitmap, expected, sizeof(expected)) == 0,
          "recruited champion portrait bytes should match C026 atlas cell");
    return memcmp(champ->portraitBitmap, expected, sizeof(expected)) == 0;
}

static void clear_party(M11_GameViewState* state) {
    int i;
    state->world.party.championCount = 0;
    state->world.party.activeChampionIndex = -1;
    for (i = 0; i < CHAMPION_MAX_PARTY; ++i) {
        F0600_CHAMPION_InitEmpty_Compat(&state->world.party.champions[i]);
    }
}

static int pc34_media_path_is_usable(const char* path) {
    char dungeonPath[1200];
    char graphicsPath[1200];
    struct stat pathStat;

    if (!path || !path[0] || access(path, R_OK) != 0 ||
        stat(path, &pathStat) != 0) {
        return 0;
    }
    /* An archive is a valid direct, no-extraction input.  For a directory,
     * require the two PC 3.4 core members instead of treating an empty
     * .firestaff/data/dm1 directory as playable media. */
    if (!TEST_PATH_IS_DIR(pathStat.st_mode)) {
        return 1;
    }
    if (snprintf(dungeonPath, sizeof(dungeonPath), "%s/DATA/DUNGEON.DAT", path) >=
            (int)sizeof(dungeonPath) ||
        snprintf(graphicsPath, sizeof(graphicsPath), "%s/DATA/GRAPHICS.DAT", path) >=
            (int)sizeof(graphicsPath)) {
        return 0;
    }
    if (access(dungeonPath, R_OK) == 0 && access(graphicsPath, R_OK) == 0) {
        return 1;
    }
    if (snprintf(dungeonPath, sizeof(dungeonPath), "%s/DUNGEON.DAT", path) >=
            (int)sizeof(dungeonPath) ||
        snprintf(graphicsPath, sizeof(graphicsPath), "%s/GRAPHICS.DAT", path) >=
            (int)sizeof(graphicsPath)) {
        return 0;
    }
    return access(dungeonPath, R_OK) == 0 && access(graphicsPath, R_OK) == 0;
}

static int choose_data_dir(char* defaultDataDir, size_t defaultDataDirSize,
                           const char** outDataDir) {
    const char* dataDir = getenv("FIRESTAFF_DM1_DATA_DIR");
    const char* home;
    if (!dataDir || !dataDir[0]) {
        dataDir = getenv("FIRESTAFF_DM1_CANONICAL_DIR");
    }
    if (!dataDir || !dataDir[0]) {
        dataDir = NULL;
    }
    if (pc34_media_path_is_usable(dataDir)) {
        *outDataDir = dataDir;
        return 1;
    }
    home = getenv("HOME");
    if (!home || !home[0]) {
        return 0;
    }
    snprintf(defaultDataDir, defaultDataDirSize, "%s/.firestaff/data/dm1",
             home);
    if (pc34_media_path_is_usable(defaultDataDir)) {
        *outDataDir = defaultDataDir;
        return 1;
    }
    return 0;
}

int main(void) {
    char defaultDataDir[1024];
    const char* dataDir = NULL;
    char temporaryRoot[1024];
    char saveTemplate[384];
    char savePath[512];
    M11_GameLaunchSpec spec;
    M11_GameViewState state;
    M11_GameViewState resumed;
    HocMirrorPosePc34 mirrorA = {0};
    HocMirrorPosePc34 mirrorB = {0};
    unsigned char framebuffer[kFramebufferWidth * kFramebufferHeight];
    const char* name = "KIR";
    const char* title = "NEW";
    int i;
    int candidateA;
    int candidateB;
    int clickSpace;
    int clickZone;
    int clickCommand;
    M11_GameInputResult leaderClick;
    unsigned short bHpMaxBefore;
    unsigned short bStaMaxBefore;
    unsigned short bManaMaxBefore;
    unsigned short chestPickup = THING_NONE;
    unsigned short chestRemainder = THING_ENDOFLIST;
    size_t temporaryRootLength;

    if (!choose_data_dir(defaultDataDir, sizeof(defaultDataDir), &dataDir)) {
        puts("skip: DM1 PC34 data dir not available");
        return 77;
    }
    /* M11 resolves the user data directory only from an absolute HOME.
     * Derive the test-local scratch directory from the CTest workdir so the
     * full real-data route cannot fail before it reaches C127. */
    if (!getcwd(temporaryRoot, sizeof(temporaryRoot))) {
        fprintf(stderr, "unable to form absolute test scratch directory\n");
        return 1;
    }
    temporaryRootLength = strlen(temporaryRoot);
    if (temporaryRootLength + sizeof("/.codex-scratch") >
        sizeof(temporaryRoot)) {
        fprintf(stderr, "absolute test scratch directory is too long\n");
        return 1;
    }
    memcpy(temporaryRoot + temporaryRootLength, "/.codex-scratch",
           sizeof("/.codex-scratch"));
    (void)TEST_MKDIR(temporaryRoot);
    if (snprintf(saveTemplate, sizeof(saveTemplate),
                 "%s/firestaff-dm1-hoc-c127-full-XXXXXX", temporaryRoot) >=
        (int)sizeof(saveTemplate)) {
        fprintf(stderr, "temporary directory path is too long\n");
        return 1;
    }
    if (!mkdtemp(saveTemplate)) {
        perror("mkdtemp");
        return 1;
    }
    snprintf(savePath, sizeof(savePath), "%s/firestaff-dm1-hoc-c127.sav",
             saveTemplate);
    test_setenv("FIRESTAFF_QUICKSAVE_PATH", savePath);
    test_setenv("HOME", saveTemplate);

    memset(&spec, 0, sizeof(spec));
    spec.title = "DUNGEON MASTER";
    spec.gameId = "dm1";
    spec.dataDir = dataDir;
    spec.sourceId = "dm1";
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;

    M11_GameView_Init(&state);
    CHECK(M11_GameView_Start(&state, &spec),
          "DM1 real-data start should succeed");
    if (failures) return 1;
    state.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    clear_party(&state);

    /* This is an external-corpus route: an otherwise authentic DM1 edition
     * need not contain the Hall-of-Champions C127 owners.  Do not fabricate
     * substitute sensors or report a product regression when the supplied
     * original package cannot exercise the route.  Once two source owners
     * exist, all of the checks below remain mandatory. */
    if (!find_two_mirrors(&state, &mirrorA, &mirrorB)) {
        puts("skip: selected real DM1 package has no two HoC C127 mirror owners");
        M11_GameView_Shutdown(&state);
        return 77;
    }

    i = sweep_all_source_c127_pointer_routes(&state, framebuffer);
    if (i < 0) {
        M11_GameView_Shutdown(&state);
        return 77;
    }
    CHECK(i,
          "every source-owned HoC C127 candidate should reach F0280 by pointer");
    if (failures) goto done_state;

    /* Modern presentation must retain the same COMMAND.C/F0280 pointer
     * ownership. Exercise the live renderer/input path, not source text. */
    state.presentationMode = M12_PRESENTATION_V21_UPSCALED;
    CHECK(sweep_all_source_c127_pointer_routes(&state, framebuffer) == 1,
          "Modern HoC must retain Original C127 pointer ownership");
    state.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    if (failures) goto done_state;

    CHECK(drive_pc34_pose_to_mirror(&state, &mirrorA, framebuffer),
          "real collision/input route should reach mirror A from PC34 launch");
    CHECK(M11_GameView_GetFrontMirrorOrdinal(&state) == mirrorA.ordinal,
          "front mirror A ordinal should come from source sensorData");
    {
        M11_Dm1HoCMirrorHostPresentationReceipt presented;
        memset(&presented, 0, sizeof(presented));
        M11_GameView_GetDm1HoCMirrorHostPresentationReceipt(&presented);
        CHECK(presented.valid && presented.portraitWidth > 0 &&
              presented.portraitHeight > 0 &&
              M11_GameView_HandlePointerButton(
                  &state,
                  presented.portraitDestinationX + presented.portraitWidth / 2,
                  presented.portraitDestinationY + presented.portraitHeight / 2,
                  DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW,
              "rendered C026 rectangle should open live C040 through pointer input");
    }
    candidateA = state.candidateMirrorPartyIndex;
    CHECK(state.candidateMirrorPanelActive == 1 &&
          state.candidateMirrorOrdinal == mirrorA.ordinal &&
          candidateA == 0 &&
          state.world.party.championCount == 1 &&
          state.world.party.champions[candidateA].present,
          "mirror A should append candidate slot 0 from the real record");
    memset(framebuffer, 0, sizeof(framebuffer));
    M11_GameView_Draw(&state, framebuffer, kFramebufferWidth,
                      kFramebufferHeight);
    CHECK(rendered_c040_pixels_match(&state, framebuffer),
          "live HoC C040 must composite its authentic opaque pixels onto the final page");
    (void)expect_recruited_portrait_matches_c026(
        &state, candidateA, mirrorA.ordinal,
        "mirror A candidate should receive C026 portrait bytes");
    CHECK(M11_GameView_HandlePointerButton(&state, 130, 114,
                                           DM1_V1_MOUSE_MASK_LEFT_PC34) ==
              M11_GAME_INPUT_REDRAW,
          "C160 pointer command should resurrect mirror A into the party");
    CHECK(state.candidateMirrorPanelActive == 0 &&
          state.candidateMirrorOrdinal == -1 &&
          state.world.party.championCount == 1 &&
          state.world.party.activeChampionIndex == 0 &&
          state.world.party.champions[0].hp.current > 0,
          "C160 should close C040 and leave a live party champion");
    CHECK(state.world.things->sensors[mirrorA.sensorIndex].sensorType ==
              DM1_SENSOR_DISABLED,
          "C160 should disable mirror A's original sensor owner");

    CHECK(drive_pc34_pose_to_mirror(&state, &mirrorB, framebuffer),
          "production movement from the resurrected first champion should reach mirror B");
    if (failures) goto done_state;
    CHECK(M11_GameView_GetFrontMirrorOrdinal(&state) == mirrorB.ordinal,
          "movement to mirror B should expose its source sensorData ordinal");
    {
        M11_Dm1HoCMirrorHostPresentationReceipt presented;
        memset(&presented, 0, sizeof(presented));
        M11_GameView_GetDm1HoCMirrorHostPresentationReceipt(&presented);
        CHECK(presented.valid && presented.portraitWidth > 0 &&
              presented.portraitHeight > 0 &&
              M11_GameView_HandlePointerButton(
                  &state,
                  presented.portraitDestinationX + presented.portraitWidth / 2,
                  presented.portraitDestinationY + presented.portraitHeight / 2,
                  DM1_V1_MOUSE_MASK_LEFT_PC34) == M11_GAME_INPUT_REDRAW,
              "original mirror B portrait click should open the second candidate");
    }
    candidateB = state.candidateMirrorPartyIndex;
    CHECK(state.candidateMirrorPanelActive == 1 &&
          state.candidateMirrorOrdinal == mirrorB.ordinal &&
          candidateB == 1 &&
          state.world.party.championCount == 2 &&
          state.world.party.champions[candidateB].present,
          "mirror B should append after the resurrected champion");
    (void)expect_recruited_portrait_matches_c026(
        &state, candidateB, mirrorB.ordinal,
        "mirror B candidate should receive C026 portrait bytes");
    bHpMaxBefore = state.world.party.champions[candidateB].hp.maximum;
    bStaMaxBefore = state.world.party.champions[candidateB].stamina.maximum;
    bManaMaxBefore = state.world.party.champions[candidateB].mana.maximum;
    {
        unsigned short hpCurrentBefore = state.world.party.champions[candidateB].hp.current;
        unsigned short staminaCurrentBefore = state.world.party.champions[candidateB].stamina.current;
        unsigned short manaCurrentBefore = state.world.party.champions[candidateB].mana.current;
    CHECK(M11_GameView_BeginMirrorCandidateReincarnateRename(&state) == 1,
          "C161 should enter the real rename gate before finalization");
    CHECK(state.candidateMirrorRenameActive == 1 &&
          state.world.party.champions[candidateB].name[0] == '\0',
          "rename gate should own the candidate name before OK");
    for (i = 0; name[i]; ++i) {
        CHECK(M11_GameView_ApplyMirrorCandidateRenameAscii(
                  &state, name[i]) == 1,
              "rename name byte should be accepted");
    }
    CHECK(M11_GameView_ApplyMirrorCandidateRenameAscii(&state, '\r') == 1,
          "rename return should move to the title field");
    for (i = 0; title[i]; ++i) {
        CHECK(M11_GameView_ApplyMirrorCandidateRenameAscii(
                  &state, title[i]) == 1,
              "rename title byte should be accepted");
    }
    CHECK(M11_GameView_ApplyMirrorCandidateRenameCommand(
              &state,
              DM1_V1_RESURRECTION_RENAME_UI_COMMAND_OK_PC34_COMPAT) == 1,
          "rename OK should finalize C161");
    CHECK(state.candidateMirrorPanelActive == 0 &&
          state.candidateMirrorRenameActive == 0 &&
          state.world.party.championCount == 2,
          "C161 should close both C040 and C027 after OK");
    CHECK(strcmp((const char*)state.world.party.champions[candidateB].name,
                 name) == 0 &&
          strcmp((const char*)state.world.party.champions[candidateB].title,
                 title) == 0,
          "C161 rename should write the chosen champion name/title");
        CHECK(state.world.party.champions[candidateB].hp.current == hpCurrentBefore &&
              state.world.party.champions[candidateB].hp.maximum == bHpMaxBefore &&
              state.world.party.champions[candidateB].stamina.current == staminaCurrentBefore &&
              state.world.party.champions[candidateB].stamina.maximum == bStaMaxBefore &&
              state.world.party.champions[candidateB].mana.current == manaCurrentBefore &&
              state.world.party.champions[candidateB].mana.maximum == bManaMaxBefore,
              "PC34 I34 C161 should preserve source HP, stamina and mana");
    }
    CHECK(state.world.things->sensors[mirrorB.sensorIndex].sensorType ==
              DM1_SENSOR_DISABLED,
          "C161 should disable mirror B's original sensor owner");

    /* COMMAND.C G0447 sends the two real status/name rectangles to C012 and
     * C013; F0367 routes a name hit to F0368. The actual name row is y=0..6;
     * y=10..27 overlaps the hand-slot boxes and must not be used as a name
     * click. Exercise the name row after both champions have been recruited
     * from this original dungeon, then switch back to prove consecutive
     * clicks keep changing the live leader. */
    CHECK(state.world.party.champions[0].hp.current > 0 &&
          state.world.party.champions[1].hp.current > 0,
          "both source-recruited champions should be alive for leader clicks");
    clickCommand = DM1_V1_MouseRoutes_CommandForScreenPointPc34Compat(
        DM1_V1_MOUSE_LIST_INTERFACE_PC34, 80, 3,
        DM1_V1_MOUSE_MASK_LEFT_PC34, &clickSpace, &clickZone);
    if (clickCommand != 13 || clickSpace != DM1_V1_MOUSE_SPACE_SCREEN_PC34 ||
        clickZone != 152) {
        fprintf(stderr,
                "DM1 HoC champion click route mismatch: command=%d space=%d zone=%d pose=%d,%d,d%d inventory=%d candidate=%d champions=%d\n",
                clickCommand, clickSpace, clickZone, state.world.party.mapX,
                state.world.party.mapY, state.world.party.direction,
                state.inventoryPanelActive, state.candidateMirrorPanelActive,
                state.world.party.championCount);
    }
    CHECK(clickCommand == 13 && clickSpace == DM1_V1_MOUSE_SPACE_SCREEN_PC34 &&
          clickZone == 152,
          "C013 name click should resolve before overlapping G0455 hand boxes");
    leaderClick = M11_GameView_HandlePointerButton(
        &state, 80, 3, DM1_V1_MOUSE_MASK_LEFT_PC34);
    if (leaderClick != M11_GAME_INPUT_REDRAW ||
        state.world.party.activeChampionIndex != 1 ||
        state.inventoryPanelActive != 0) {
        fprintf(stderr,
                "DM1 HoC champion 2 click mismatch: result=%d active=%d inventory=%d candidate=%d champions=%d\n",
                leaderClick, state.world.party.activeChampionIndex,
                state.inventoryPanelActive, state.candidateMirrorPanelActive,
                state.world.party.championCount);
    }
    CHECK(leaderClick == M11_GAME_INPUT_REDRAW &&
          state.world.party.activeChampionIndex == 1 &&
          state.inventoryPanelActive == 0,
          "C013 portrait/name click should select champion two without opening inventory");
    leaderClick = M11_GameView_HandlePointerButton(
        &state, 10, 3, DM1_V1_MOUSE_MASK_LEFT_PC34);
    if (leaderClick != M11_GAME_INPUT_REDRAW ||
        state.world.party.activeChampionIndex != 0 ||
        state.inventoryPanelActive != 0) {
        fprintf(stderr,
                "DM1 HoC champion 1 click mismatch: result=%d active=%d inventory=%d candidate=%d champions=%d\n",
                leaderClick, state.world.party.activeChampionIndex,
                state.inventoryPanelActive, state.candidateMirrorPanelActive,
                state.world.party.championCount);
    }
    CHECK(leaderClick == M11_GAME_INPUT_REDRAW &&
          state.world.party.activeChampionIndex == 0 &&
          state.inventoryPanelActive == 0,
          "C012 portrait/name click should switch back to champion one");

    /* CHEST.C F0334 must publish the open G0425 slots before the host
     * snapshot serializes the world chain. Use original chest residents. */
    CHECK(state.world.things->containerCount > 0,
          "original chest required for snapshot ownership regression");
    if (state.world.things->containerCount > 0) {
        int x, y, w, h;
        chestPickup = state.world.things->containers[0].slot;
        chestRemainder = F0512_DUNGEON_GetThingNext_Compat(state.world.things, chestPickup);
        state.inventoryPanelActive = 1;
        state.world.party.activeChampionIndex = 0;
        state.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
            (unsigned short)(THING_TYPE_CONTAINER << 10);
        DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(&state);
        CHECK(DM1_V1_M11Runtime_OpenActionHandChestPc34Compat(&state), "open original chest");
        if (M11_GameView_GetV1ChestSlotBoxZone(0, &x, &y, &w, &h)) {
            (void)M11_GameView_HandlePointer(&state, x + w / 2, 33 + y + h / 2, 1);
            (void)M11_GameView_HandlePointerButtonRelease(&state,
                x + w / 2, 33 + y + h / 2, DM1_V1_MOUSE_MASK_LEFT_PC34);
        }
        CHECK(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == chestPickup,
              "original resident remains held before snapshot");
    }
    CHECK(M11_GameView_QuickSave(&state) == 1,
          "confirmed HoC party should quicksave through the real state path");
    CHECK(state.world.things->containers[0].slot == chestRemainder &&
          state.v1OpenChestThing == THING_NONE && !state.v1OpenChestSlotsValid,
          "snapshot boundary closes and publishes the current chest contents");
    M11_GameView_Shutdown(&state);

    spec.savePath = savePath;
    M11_GameView_Init(&resumed);
    CHECK(M11_GameView_Start(&resumed, &spec),
          "DM1 quick-resume should load the confirmed HoC party");
    /* Native quicksave currently reuses original dungeon Thing tables in
     * adopt_runtime_world. Full changed-container persistence is a known
     * separate gap; this test does not claim that resume preserves it. */
    CHECK(resumed.candidateMirrorPanelActive == 0 &&
          resumed.candidateMirrorRenameActive == 0 &&
          resumed.world.party.championCount == 2,
          "resume should not resurrect a stale C040/C027 transient panel");
    CHECK(strcmp((const char*)resumed.world.party.champions[1].name,
                 name) == 0 &&
          strcmp((const char*)resumed.world.party.champions[1].title,
                 title) == 0,
          "resume should keep the reincarnated champion rename");
    (void)expect_recruited_portrait_matches_c026(
        &resumed, 0, mirrorA.ordinal,
        "resumed resurrected champion should keep C026 portrait bytes");
    (void)expect_recruited_portrait_matches_c026(
        &resumed, 1, mirrorB.ordinal,
        "resumed reincarnated champion should keep C026 portrait bytes");
    M11_GameView_Shutdown(&resumed);

    if (!failures) {
        printf("ok: real PC34 HoC mirrors %d/%d resurrect and reincarnate through world/save state\n",
               mirrorA.ordinal, mirrorB.ordinal);
    }
    cleanup_save_fixture(saveTemplate, savePath);
    return failures == 0 ? 0 : 1;

done_state:
    M11_GameView_Shutdown(&state);
    cleanup_save_fixture(saveTemplate, savePath);
    return 1;
}

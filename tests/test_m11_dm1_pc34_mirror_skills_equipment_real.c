/* Authentic PC34 C127 recruitment, C162 cancellation, and C161 acceptance.
 * ReDMCSB REVIVE.C F0280:234-270 decodes seven clamped stats and the sixteen
 * hidden-skill nibbles; F0280:295-351 stages wall possessions; F0282:745-783
 * cancels without unlinking, while F0282:789-791 unlinks on acceptance.
 * Original media is hash-pinned by the normal DM1 launcher fixture. */
#include "m11_game_view.h"
#include "render_sdl_m11.h"
#include "dm1_v1_skill_experience_pc34_compat.h"
#include "dm1_v1_throw_shoot_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "memory_combat_pc34_compat.h"
#include "memory_timeline_pc34_compat.h"
#include "firestaff/dm1/v1/slot_masks_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static unsigned char frame[320 * 200];
static int failures;
#define CHECK(c, msg) do { if (!(c)) { fprintf(stderr, "FAIL: %s\n", msg); ++failures; } } while (0)
#define REQUIRE(c, msg) do { if (!(c)) { fprintf(stderr, "FAIL: %s\n", msg); goto done; } } while (0)

static void idle(M11_GameViewState *s, int n)
{
    while (n-- > 0) (void)M11_GameView_AdvanceIdleTick(s);
}
static int input(M11_GameViewState *s, M12_MenuInput i)
{
    int r = M11_GameView_HandleInput(s, i);
    idle(s, 5);
    return r != M11_GAME_INPUT_IGNORED;
}
static int click(M11_GameViewState *s, int x, int y)
{
    M11_GameView_Draw(s, frame, 320, 200);
    return M11_GameView_HandlePointerButton(s, x, y, M11_DM1_MOUSE_MASK_LEFT) !=
        M11_GAME_INPUT_IGNORED;
}
static int chain_has(M11_GameViewState *s, int map, int x, int y,
                     unsigned short wanted)
{
    unsigned short t = F0511_DUNGEON_GetSquareFirstThing_Compat(
        s->world.dungeon, s->world.things, map, x, y);
    for (int guard = 0; guard < 4096 && t != THING_NONE && t != THING_ENDOFLIST;
         ++guard) {
        if (t == wanted) return 1;
        t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t);
    }
    return 0;
}
static int party_owners(const M11_GameViewState *s, unsigned short wanted)
{
    int count = 0;
    for (int c = 0; c < s->world.party.championCount; ++c)
        for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot)
            count += s->world.party.champions[c].inventory[slot] == wanted;
    return count;
}
static int candidate_slot(const struct ChampionState_Compat *champ,
                          unsigned short wanted)
{
    for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot)
        if (champ->inventory[slot] == wanted) return slot;
    return -1;
}
static int set_approach_pose(M11_GameViewState *s, int x, int y, int direction)
{
    if (!s || !s->world.dungeon || s->world.dungeon->header.mapCount <= 0 ||
        x < 0 || y < 0 || x >= s->world.dungeon->maps[0].width ||
        y >= s->world.dungeon->maps[0].height) return 0;
    s->world.party.mapIndex = 0;
    s->world.party.mapX = x;
    s->world.party.mapY = y;
    s->world.party.direction = direction;
    s->world.partyMapIndex = 0;
    s->world.newPartyMapIndex = 0;
    return 1;
}
static int open_source_mirror(M11_GameViewState *s, int x, int y, int direction,
                              int ordinal)
{
    M11_Dm1HoCMirrorHostPresentationReceipt receipt;
    struct RngState_Compat expectedRng;
    int expectedCell, expectedFood, expectedWater;
    if (!set_approach_pose(s, x, y, direction)) return 0;
    idle(s, 5);
    M11_GameView_Draw(s, frame, 320, 200);
    if (M11_GameView_GetFrontMirrorOrdinal(s) != ordinal) return 0;
    memset(&receipt, 0, sizeof(receipt));
    M11_GameView_GetDm1HoCMirrorHostPresentationReceipt(&receipt);
    if (!receipt.valid || receipt.renderIndex != ordinal) return 0;
    expectedRng = s->world.masterRng;
    expectedFood = 1500 + F0732_COMBAT_RngRandom_Compat(&expectedRng, 256);
    expectedWater = 1500 + F0732_COMBAT_RngRandom_Compat(&expectedRng, 256);
    expectedCell = direction & 3; /* front-wall viewCell is zero */
    for (int attempt = 0; attempt < 4; ++attempt) {
        int used = 0;
        for (int prior = 0; prior < s->world.party.championCount; ++prior)
            used |= s->world.party.champions[prior].cell == expectedCell;
        if (!used) break;
        expectedCell = (expectedCell + 1) & 3;
    }
    if (M11_GameView_HandlePointerButton(
            s, receipt.portraitDestinationX + receipt.portraitWidth / 2,
            receipt.portraitDestinationY + receipt.portraitHeight / 2,
            M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_IGNORED ||
        !s->candidateMirrorPanelActive || s->candidateMirrorOrdinal != ordinal)
        return 0;
    return s->world.masterRng.seed == expectedRng.seed &&
        s->world.party.champions[0].cell == expectedCell &&
        s->world.party.champions[0].food == expectedFood &&
        s->world.party.champions[0].water == expectedWater &&
        s->world.lifecycle.champions[0].food == expectedFood &&
        s->world.lifecycle.champions[0].water == expectedWater;
}
static int expected_xp(unsigned char nibble)
{
    unsigned exponent = (unsigned)(nibble - 'A');
    return exponent == 0 ? 0 : (int)(125UL << exponent);
}
/* RGB FNV-1a of the complete original English DOSBox-X Hall viewport.
 * These two positions put a mirror and a grate on opposite D1 walls. */
static int hall_side_view(int rightWall, uint32_t expected)
{
    M11_Dm1WallOrnamentHostPresentationReceipt wall;
    unsigned char palette[256][3];
    uint32_t hash = 2166136261u;
    M11_GameView_GetDm1WallOrnamentHostPresentationReceipt(&wall);
    if (!wall.valid || wall.globalOrnamentIndex != (rightWall ? 34 : 43) ||
        wall.viewWallIndex != (rightWall ? 11 : 10) ||
        wall.graphicIndex != (rightWall ? 327 : 345) || wall.flipHorizontal != rightWall ||
        wall.destinationX != (rightWall ? 161 : 41) || wall.destinationY != (rightWall ? 118 : 64) ||
        wall.width != 16 || wall.height != (rightWall ? 19 : 35) ||
        !M11_Render_CopyIndexedPaletteRgb8(palette)) return 0;
    for (int y = 33; y < 169; y++) for (int x = 0; x < 224; x++) {
        const unsigned char *rgb = palette[frame[y * 320 + x]];
        for (int c = 0; c < 3; c++) hash = (hash ^ rgb[c]) * 16777619u;
    }
    return hash == expected;
}

/* ReDMCSB DUNVIEW.C G2027/G2028:372-373, F0115:4807-4811,
 * 5004-5007,5030-5039. Use CHANI's real sandals. The same D1 item
 * must keep its scale when the party steps sideways. The untrimmed
 * type 7 origins include transparent edges (COORD.C:2355-2357). */
static int sandals_draw(M11_GameViewState *s, int row, int scale, int w, int h,
                        int x, int y)
{
    M11_Dm1FloorItemHostPresentationReceipt r;
    M11_GameView_Draw(s, frame, 320, 200);
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
    return M11_GameView_GetDm1FloorItemDrawCount() == 1 && r.valid &&
        r.floorItemLane && r.graphicsId == 554 && (r.sourceThing & 0x3fff) == 0x1828 &&
        r.sourceZone == 2500 && r.sourceZoneRow == row &&
        r.assetWidth == 44 && r.assetHeight == 16 && r.destinationX == x && r.destinationY == y &&
        r.sourceScaleUnits == scale && r.destinationW == w && r.destinationH == h;
}

/* DOSBox-X PC34 English Hall deltas from tools/dm1_measure_pc34_spell.py.
 * ReDMCSB DUNVIEW.C F0115:5668-5721,5896-5900 uses C2900 for spells and
 * thrown objects. Compare absolute screen coordinates and RGB. The clean
 * view behind G523 is black, so keep its black folds in the opacity count
 * and omit them only from the DOS delta checksum. */
static int hall_projectile_draw(M11_GameViewState *s, int graphic, int row,
                                unsigned samples, uint32_t expected,
                                unsigned expectedOpaque, int scale)
{
    M11_Dm1ProjectileHostPresentationReceipt r;
    unsigned char rgba[64 * 16 * 4], palette[256][3];
    unsigned w, h, count = 0, opaque = 0;
    uint32_t hash = 2166136261u;
    M11_GameView_Draw(s, frame, 320, 200);
    if (!M11_Render_CopyIndexedPaletteRgb8(palette) ||
        M11_GameView_GetDm1ProjectileDrawCount() != 1 ||
        !M11_GameView_CopyDm1ProjectileDrawProjectedRgba(
            s, 0, &r, rgba, sizeof(rgba), &w, &h) ||
        !r.valid || r.graphicsId != graphic || r.sourceZoneRow != row ||
        r.destinationX < 0 || r.destinationY < 33 ||
        r.destinationX + (int)w > 224 || r.destinationY + (int)h > 169)
        return 0;
    for (unsigned y = 0; y < h; ++y) {
        for (unsigned x = 0; x < w; ++x) {
            const unsigned char *p = rgba + 4 * (y * w + x);
            if (!p[3]) continue;
            unsigned index = frame[(r.destinationY + y) * 320 + r.destinationX + x];
            if (p[3] != 255 || index < 16 || index > 31 ||
                memcmp(palette[index], p, 3)) return 0;
            ++opaque;
            if (graphic == 523 && !(p[0] | p[1] | p[2])) continue;
            hash = (hash ^ (r.destinationX + x)) * 16777619u;
            hash = (hash ^ (r.destinationY + y)) * 16777619u;
            for (int c = 0; c < 3; ++c) hash = (hash ^ p[c]) * 16777619u;
            ++count;
        }
    }
    if (opaque != expectedOpaque || (graphic == 523 &&
        (!r.objectMaterial || r.scaleUnits != scale))) return 0;
    if (count != samples || hash != expected) {
        fprintf(stderr, "G%d row %d got %u pixels %08x, expected %u %08x\n",
                graphic, row, count, (unsigned)hash, samples, (unsigned)expected);
        return 0;
    }
    return 1;
}

static int hall_spell_draw(M11_GameViewState *s, int graphic, int row,
                           unsigned samples, uint32_t expected)
{
    return hall_projectile_draw(s, graphic, row, samples, expected, samples, 0);
}

static int hall_shirt_draw(M11_GameViewState *s, int right, unsigned step)
{
    static const struct {
        unsigned row, scale, opaque, changed;
        uint32_t leftHash, rightHash;
    } shots[] = {
        {11, 32, 638, 613, 0xc96920cfu, 0x4ff26a3bu},
        { 8, 27, 441, 420, 0xbc5e3d76u, 0x466e6ec6u},
        { 8, 21, 267, 254, 0xfb04a19cu, 0x2eaa7172u},
        { 5, 18, 202, 194, 0x88d31626u, 0xe6de6546u},
        { 5, 14, 123, 109, 0x87973f95u, 0xb3b3d092u},
        { 0, 12,  92,  81, 0x541e6aeeu, 0xf1f54908u}
    };
    if (step >= sizeof(shots) / sizeof(shots[0])) return 0;
    uint32_t hash = right ? shots[step].rightHash : shots[step].leftHash;
    return hash && hall_projectile_draw(s, 523, shots[step].row, shots[step].changed,
                                        hash, shots[step].opaque, shots[step].scale);
}

static const M12_MenuInput route[] = {
    M12_MENU_INPUT_UP, M12_MENU_INPUT_UP, M12_MENU_INPUT_UP, M12_MENU_INPUT_UP,
    M12_MENU_INPUT_UP, M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
    M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN,
    M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN, M12_MENU_INPUT_DOWN,
    M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_UP,
    M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_UP,
    M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
    M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_STRAFE_LEFT,
    M12_MENU_INPUT_STRAFE_LEFT, M12_MENU_INPUT_DOWN, M12_MENU_INPUT_STRAFE_LEFT,
    M12_MENU_INPUT_TURN_RIGHT, M12_MENU_INPUT_TURN_RIGHT
};

static int hall_spell_entry(M11_GameViewState *s, const char *archive, int rightCaster)
{
    M11_GameView_Shutdown(s);
    M11_GameView_Init(s);
    REQUIRE(M11_GameView_StartDm1(s, archive), "start Hall spell route");
    idle(s, 5);
    for (size_t j = 0; j < sizeof(route) / sizeof(route[0]); ++j)
        REQUIRE(input(s, route[j]), "walk to CHANI before casting");
    REQUIRE(click(s, 112, 83) && click(s, 130, 115) &&
            input(s, M12_MENU_INPUT_TURN_RIGHT) &&
            input(s, M12_MENU_INPUT_TURN_RIGHT) &&
            s->world.party.mapIndex == 0 && s->world.party.mapX == 14 &&
            s->world.party.mapY == 3 && s->world.party.direction == 2,
            "face south along CHANI's corridor");
    if (rightCaster) {
        /* IO.C F0070:2353 moves the champion to the right icon. */
        (void)M11_GameView_HandlePointerMove(s, 290, 6);
        REQUIRE(click(s, 290, 6) && s->dm1HeldChampionIconOrdinal == 1 &&
                M11_GameView_HandlePointerMove(s, 311, 6) != M11_GAME_INPUT_IGNORED &&
                M11_GameView_HandlePointerButtonRelease(s, 311, 6, M11_DM1_MOUSE_MASK_LEFT)
                    != M11_GAME_INPUT_IGNORED &&
                !s->dm1HeldChampionIconOrdinal && s->world.party.champions[0].cell == 3,
                "move CHANI to the front right through formation input");
        (void)M11_GameView_HandlePointerMove(s, 225, 32);
        idle(s, 5);
    }
    return 1;
done:
    return 0;
}

static int hall_lift_shirt(M11_GameViewState *s)
{
    REQUIRE(click(s, 54, 14) && s->inventoryPanelActive && click(s, 42, 87) &&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == 0x9827,
            "lift CHANI's silk shirt");
    (void)M11_GameView_HandlePointerButtonRelease(s, 42, 87, M11_DM1_MOUSE_MASK_LEFT);
    (void)M11_GameView_PollDm1SourceCommands(s);
    REQUIRE(!s->v1InventoryDragActive && click(s, 54, 14) &&
            !s->inventoryPanelActive, "close the panel with the shirt in hand");
    return 1;
done:
    return 0;
}

static int hall_throw_shirt(M11_GameViewState *s, int right)
{
    /* F0375/F0329. The throw zone selects the flight cell,
     * while G0312 still tracks south, regardless of CHANI's slot. */
    REQUIRE(hall_lift_shirt(s) && click(s, right ? 142 : 80, right ? 70 : 60) &&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE &&
            !party_owners(s, 0x9827) && s->world.projectiles.count == 1 &&
            s->world.things->projectiles[0].slot == 0x9827 &&
            s->world.projectiles.entries[0].cell == (right ? 3 : 2),
            "throw CHANI's silk shirt along the corridor");
    return 1;
done:
    return 0;
}

/* DOSBox-X Hall at (14,3,S) then (15,3,S) after a left strafe.
 * F0115:5668-5686,5896-5900 uses C2900 even when a wide G523 still
 * reaches the screen from a cell that entirely clips a G482 spell. */
static int hall_shirt_corridor(M11_GameViewState *s, const char *archive, int modern)
{
    static const struct {
        unsigned row, scale, opaque, changed;
        uint32_t hash;
    } side[2][5] = {
        {{10,27,290,281,0x04777c3du}, {10,21,267,254,0x0d02836cu},
         { 7,18,202,194,0x5b9401e8u}, { 7,14,123,109,0xc6bdc0c2u},
         { 2,12, 92, 81,0xe6e22137u}},
        {{0}, {0}, {7,18,23,22,0x1bdd1e38u}, {7,14,102,89,0x3912fa76u},
         {2,12,92,81,0x2a7ec3d5u}}
    };
    for (int lane = 0; lane < 3; ++lane) {
        int right = lane != 1;
        REQUIRE(hall_spell_entry(s, archive, 0) && hall_lift_shirt(s),
                "prepare a Hall shirt throw");
        if (modern) s->presentationMode = M12_PRESENTATION_V22_MODERN;
        /* Use the recorded centre throw's seed in every lane to hold
         * flight duration constant. The strafe consumes the first step. */
        s->world.masterRng.seed = 0x4fe388f2u;
        REQUIRE(click(s, right ? 142 : 80, right ? 70 : 60) &&
                s->world.masterRng.seed == 0xd4c73897u &&
                s->world.projectiles.entries[0].kineticEnergy == 46 &&
                hall_shirt_draw(s, right, 0), "match the G523 launch");
        if (lane)
            REQUIRE(M11_GameView_HandleInput(s, M12_MENU_INPUT_STRAFE_LEFT) !=
                    M11_GAME_INPUT_IGNORED && s->world.party.mapX == 15 &&
                    s->world.party.mapY == 3, "strafe into the adjacent corridor");
        for (int step = 1; step <= 5; ++step) {
            if (!lane || step > 1) idle(s, 1);
            const struct ProjectileInstance_Compat *live = &s->world.projectiles.entries[0];
            REQUIRE(live->reserved3 && live->mapX == 14 && live->mapY == 4 + (step - 1) / 2 &&
                    live->cell == (step & 1 ? 1 - right : 2 + right),
                    "the shirt stays in its original flight lane");
            if (!lane) {
                REQUIRE(hall_shirt_draw(s, 1, step), "match right throw through D3C");
            } else if (lane == 2 && step <= 2) {
                /* DUNVIEW.C:7691 passes 0x0041 for D1R. */
                M11_GameView_Draw(s, frame, 320, 200);
                REQUIRE(!M11_GameView_GetDm1ProjectileDrawCount() &&
                        !M11_GameView_GetDm1ProjectileDrawOverflow(),
                        "D1R excludes both outer cells");
            } else {
                int i = lane - 1, k = step - 1;
                REQUIRE(hall_projectile_draw(s, 523, side[i][k].row, side[i][k].changed,
                        side[i][k].hash, side[i][k].opaque, side[i][k].scale),
                        "match the clipped Hall shirt position and palette");
            }
        }
    }
    return 1;
done:
    return 0;
}

/* Compare the complete indexed viewport against its pre-throw frame.
 * Black folds and floor texels can share a colour, so hash only RGB
 * changes, just like tools/dm1_measure_pc34_spell.py on the DOS captures. */
static int hall_shirt_landing(const unsigned char *empty, unsigned trial,
                              unsigned short thing)
{
    static const struct {
        int row, scale, x, y, w, h;
        unsigned changed;
        uint32_t hash;
    } floor[] = {
        {5, 18, 69, 111, 36, 9, 197, 0x7cc687b7u},
        {5, 14, 81, 104, 28, 7, 119, 0x66348d4eu},
        {0, 12, 85,  97, 24, 6,  85, 0x6f03426bu}
    };
    unsigned char palette[256][3];
    M11_Dm1FloorItemHostPresentationReceipt r;
    unsigned count = 0;
    uint32_t hash = 2166136261u;
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
    if (trial >= sizeof(floor) / sizeof(floor[0]) ||
        !M11_Render_CopyIndexedPaletteRgb8(palette) ||
        M11_GameView_GetDm1FloorItemDrawCount() != 1 || !r.valid ||
        !r.floorItemLane || r.graphicsId != 523 || r.sourceThing != thing ||
        r.sourceZone != 2500 || r.sourceZoneRow != floor[trial].row ||
        r.sourceScaleUnits != floor[trial].scale ||
        r.destinationX != floor[trial].x || r.destinationY != floor[trial].y ||
        r.destinationW != floor[trial].w || r.destinationH != floor[trial].h)
        return 0;
    for (unsigned y = 33; y < 169; ++y)
        for (unsigned x = 0; x < 224; ++x) {
            unsigned at = y * 320 + x;
            const unsigned char *rgb = palette[frame[at]];
            if (!memcmp(rgb, palette[empty[at]], 3)) continue;
            hash = (hash ^ x) * 16777619u;
            hash = (hash ^ y) * 16777619u;
            for (int c = 0; c < 3; ++c) hash = (hash ^ rgb[c]) * 16777619u;
            ++count;
        }
    if (count != floor[trial].changed || hash != floor[trial].hash)
        fprintf(stderr, "G523 floor trial %u got %u pixels %08x\n", trial, count, hash);
    return count == floor[trial].changed && hash == floor[trial].hash;
}

/* The DOS clock seeds G0349 (STARTUP1.C:373). Match only the value just
 * before each throw. The champion, inventory, C14, timeline and pickups
 * all come from real Hall inputs. See DM1_PC34_HALL_SPELL_PROJECTION.md. */
static int hall_replay_shirt_flights(M11_GameViewState *s, const char *archive, int native, int modern)
{
    static const struct {
        uint32_t before, after;
        unsigned short held, landed;
        int energy, updates, y;
    } trials[] = {
        {0x702a9546u, 0x678f28fbu, 0x9827, 0x5827, 25, 4, 5},
        {0xa128c16du, 0x5703cd4eu, 0x5827, 0x9827, 39, 5, 5},
        {0x3c8749fcu, 0xff3de929u, 0x9827, 0x5827, 43, 6, 6}
    };
    REQUIRE(hall_spell_entry(s, archive, 0) && hall_lift_shirt(s),
            "prepare the three DOSBox-X left throws");
    if (modern) s->presentationMode = M12_PRESENTATION_V22_MODERN;
    /* Exercise the native event pool separately, without discarding any
     * queued commands or importing an emulator save. */
    if (native)
        REQUIRE(!s->world.timeline.count &&
                F0730_TIMELINE_InitNativePC34_Compat(&s->world.timeline, s->world.gameTick, 128),
                "initialize the empty native PC34 timeline control");
    for (unsigned i = 0; i < sizeof(trials) / sizeof(trials[0]); ++i) {
        if (i) {
            /* The second landing is in the farther half of D2C. */
            for (unsigned n = 0; n < i; ++n)
                REQUIRE(input(s, M12_MENU_INPUT_UP), "approach the landed shirt");
            REQUIRE(click(s, i == 1 ? 70 : 62, i == 1 ? 140 : 155),
                    "retrieve the shirt from the floor");
            for (unsigned n = 0; n < i; ++n)
                REQUIRE(input(s, M12_MENU_INPUT_DOWN), "return to CHANI's corridor");
        }
        REQUIRE(s->world.party.mapIndex == 0 && s->world.party.mapX == 14 &&
                s->world.party.mapY == 3 && s->world.party.direction == 2 &&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == trials[i].held,
                "same shirt and pose as retail before throwing");
        unsigned char empty[sizeof(frame)];
        M11_GameView_Draw(s, empty, 320, 200);
        REQUIRE(!M11_GameView_GetDm1FloorItemDrawCount(), "empty floor before the throw");
        s->world.masterRng.seed = trials[i].before;
        REQUIRE(click(s, 80, 60) && s->world.masterRng.seed == trials[i].after &&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE,
                "F0312 and F0328 consume the three observed RNG draws");
        /* PROJEXPL.C F0219:688-715. C48 moves without spending energy.
         * C49 subsequently retires at or below StepEnergy before moving. */
        const struct ProjectileInstance_Compat *live = &s->world.projectiles.entries[0];
        const struct DungeonProjectile_Compat *c14 = &s->world.things->projectiles[0];
        for (int step = 0; step < trials[i].updates; ++step) {
            int spent = step > 0 ? 10 * (step - 1) : 0;
            if (native) {
                struct DM1_Event_V1 event;
                struct TimelineEvent_Compat payload;
                /* EVENT.B = cell-qualified projectile 0x3800.
                 * EVENT.C packs X, Y, south and step energy 10. */
                REQUIRE(F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,
                            c14->eventIndex, &event, &payload) &&
                        event.type == (step ? 49 : 48) && !event.priority &&
                        event.b_mapX == 0 && event.b_mapY == (step & 1 ? 0x78 : 0xb8) &&
                        event.c_cell == (14 | (live->mapY << 5)) && event.c_effect == 0xa8,
                        "match the C48/C49 projectile event and packed motion");
            }
            REQUIRE(!s->world.pc34NativeTimelineFault && s->world.projectiles.count == 1 &&
                    live->reserved3 && live->firstMoveGraceFlag == (step == 0) &&
                    live->mapX == 14 && live->mapY == 3 + (step + 1) / 2 &&
                    live->cell == (step & 1 ? 1 : 2) && live->direction == 2 &&
                    live->stepEnergy == 10 && live->kineticEnergy == trials[i].energy - spent &&
                    live->attack == 40 - spent && c14->slot == trials[i].held &&
                    c14->kineticEnergy == live->kineticEnergy && c14->attack == live->attack &&
                    hall_shirt_draw(s, 0, (unsigned)step),
                    "match C48/C49 half-cell motion, energy and retail G523 pixels");
            idle(s, 1);
        }
        M11_GameView_Draw(s, frame, 320, 200);
        REQUIRE(!s->world.pc34NativeTimelineFault && !s->world.projectiles.count &&
                !live->reserved3 && c14->next == THING_NONE &&
                c14->attack == 40 - 10 * (trials[i].updates - 2) &&
                c14->kineticEnergy == trials[i].energy - 10 * (trials[i].updates - 2) &&
                !M11_GameView_GetDm1ProjectileDrawCount() &&
                chain_has(s, 0, 14, trials[i].y, trials[i].landed),
                "retire the C14 on the observed update and transfer the shirt to its floor cell");
        /* The D3C chain starts with corridor text 0x0814, whose index
         * also appears in the mirror catalog. F0172 skips that text. */
        REQUIRE(hall_shirt_landing(empty, i, trials[i].landed),
                "match the DOSBox-X D2C near, D2C far and D3C near floor pixels");
    }
    return 1;
done:
    return 0;
}

/* CHAMPION.C F0326:2065-2069 and F0328:2189-2193, GAMELOOP.C:150-155
 * and COMMAND.C F0380:2096-2106. Launch consumes the first of four
 * ticks. Queue retries must not advance another tick. */
static int hall_projectile_wait(M11_GameViewState *s, const char *archive,
                                int modern, int mouse, int throwing)
{
    REQUIRE(hall_spell_entry(s, archive, !throwing), "prepare CHANI's forward-step control");
    if (modern) s->presentationMode = M12_PRESENTATION_V22_MODERN;
    if (throwing) {
        REQUIRE(hall_throw_shirt(s, 1), "throw CHANI's shirt before stepping");
    } else {
        REQUIRE(click(s, 236, 52) && click(s, 292, 52) && click(s, 250, 52) && click(s, 250, 68),
                "cast Lo Des Ew before stepping in its direction");
    }
    uint32_t start = s->world.gameTick;
    const struct Dm1V1MovementPipelinePc34Compat *pipeline = &s->dm1V1MovementPipeline;
    REQUIRE(s->world.lastProjectileDisabledMovementDirection == 2 &&
            pipeline->lastProjectileDisabledMovementDirection == 2,
            "both movement clocks use the actual southward shot direction");
    if (mouse) (void)click(s, 275, 134);
    else (void)M11_GameView_HandleInput(s, M12_MENU_INPUT_UP);
    for (int wait = 3; wait > 0; --wait) {
        for (int poll = 0; poll < 2; ++poll) {
            (void)M11_GameView_PollDm1SourceCommands(s);
            REQUIRE(pipeline->commandQueue.count == 1 && s->world.party.mapY == 3 &&
                    s->world.gameTick == start + 3u - (unsigned)wait &&
                    pipeline->projectileDisabledMovementTicks == wait &&
                    s->world.projectileDisabledMovementTicks == wait,
                    "forward command waits without advancing on polling");
        }
        if (throwing)
            REQUIRE(hall_shirt_draw(s, 1, 3 - wait),
                    "silk shirt matches the DOS launch and both D1C views");
        idle(s, 1);
    }
    REQUIRE(!pipeline->projectileDisabledMovementTicks && !s->world.projectileDisabledMovementTicks &&
            s->world.party.mapY == 3 && pipeline->commandQueue.count == 1 &&
            (throwing ? hall_shirt_draw(s, 1, 3)
                      : hall_spell_draw(s, 483, 5, 3, 0xeaefa52bu)),
            "last stationary DOS frame precedes the step");
    if (throwing) {
        const struct ProjectileInstance_Compat *flight = &s->world.projectiles.entries[0];
        REQUIRE(flight->reserved3 && flight->mapX == 14 && flight->mapY == 5 &&
                flight->cell == 0 && s->world.things->projectiles[0].slot == 0x9827,
                "shirt travels to D2C while the party waits");
    }
    (void)M11_GameView_PollDm1SourceCommands(s);
    REQUIRE(!pipeline->commandQueue.count && s->world.gameTick == start + 4 &&
            s->world.party.mapX == 14 && s->world.party.mapY == 4 &&
            (throwing || hall_spell_draw(s, 483, 8, 3, 0x97a125f7u)),
            "one queued forward step reaches the first moved DOS frame");
    (void)M11_GameView_PollDm1SourceCommands(s);
    REQUIRE(s->world.gameTick == start + 4 && s->world.party.mapY == 4,
            "another poll cannot replay the step");
    return 1;
done:
    return 0;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    struct stat st;
    M11_GameViewState state;
    int result = 1;
    if (!archive || stat(archive, &st)) {
        puts("SKIP authentic PC34 archive missing");
        return 77;
    }
    M11_GameView_Init(&state);
    REQUIRE(M11_GameView_StartDm1(&state, archive), "start original PC34 DM1");
    idle(&state, 5);
    for (size_t i = 0; i < sizeof(route) / sizeof(route[0]); ++i)
        REQUIRE(input(&state, route[i]), "normal HoC movement input");
    REQUIRE(click(&state, 112, 83) && state.candidateMirrorOrdinal == 5 &&
            state.candidateMirrorPanelActive, "visible CHANI C127 pointer recruitment");
    REQUIRE(state.world.party.championCount == 1, "candidate appended to party");
    CHECK(state.world.party.activeChampionIndex == 0 &&
          state.dm1SpellCasting.magicCasterIndex == 0 &&
          state.spellPanelOpen,
          "F0280 selects the first candidate as leader and magic caster");
    {
        struct ChampionState_Compat *champ = &state.world.party.champions[0];
        struct ChampionLifecycleState_Compat *life = &state.world.lifecycle.champions[0];
        int baseXp[DM1_BASE_SKILL_COUNT] = {0, 0, 0, 0};
        for (int i = 0; i < DM1_TOTAL_SKILL_COUNT; ++i) {
            int xp = i < DM1_BASE_SKILL_COUNT
                ? 0 : expected_xp(champ->mirrorInventoryText[i - DM1_BASE_SKILL_COUNT]);
            if (i >= DM1_BASE_SKILL_COUNT) {
                baseXp[(i - DM1_BASE_SKILL_COUNT) / 4] += xp;
                CHECK(life->skills20[i].experience == xp,
                      "hidden skill XP must come from the 16 source skill characters");
            }
        }
        for (int i = 0; i < DM1_BASE_SKILL_COUNT; ++i)
            CHECK(life->skills20[i].experience == baseXp[i] &&
                  (int)champ->skillExperience[i] == baseXp[i],
                  "four base skills must sum their source hidden skills");
        CHECK(life->maxMana == champ->mana.maximum && champ->mana.maximum > 0,
              "lifecycle maximum mana must match the source mirror record");
        for (int stat = 0; stat < LIFECYCLE_STAT_COUNT; ++stat) {
            CHECK(life->statistics[stat][LIFECYCLE_STAT_MINIMUM] == 30,
                  "PC34 MEDIA722 minimum statistic is 30");
            CHECK(life->statistics[stat][LIFECYCLE_STAT_CURRENT] >= 30 &&
                  life->statistics[stat][LIFECYCLE_STAT_MAXIMUM] >= 30,
                  "PC34 MEDIA722 clamps source current/maximum statistics to 30");
        }
        {
            int itemIds[2] = {0x9826, 0x9827};
            for (int item = 0; item < 2; ++item) {
                unsigned short thing = (unsigned short)itemIds[item];
                int host = candidate_slot(champ, thing);
                unsigned allowed = dm1_v1_dungeon_get_object_allowed_slots_pc34(
                    state.world.things, thing);
                int bodySlotValid = 0;
                const int bodyMasks[4] = {
                    DM1_V1_SLOT_MASKS_HEAD, DM1_V1_SLOT_MASKS_TORSO,
                    DM1_V1_SLOT_MASKS_LEGS, DM1_V1_SLOT_MASKS_FEET
                };
                for (int body = 2; body <= 5; ++body) {
                    int sourceBox = body + 8;
                    int mapped = M11_GameView_GetV1ChampionSlotForInventorySourceSlotBox(sourceBox);
                    bodySlotValid |= mapped == host &&
                        (allowed & (unsigned)bodyMasks[body - 2]);
                }
                CHECK(host >= 0 && bodySlotValid,
                      "authentic source armour staged into a source-allowed body slot");
            }
        }
        CHECK(chain_has(&state, 0, 14, 2, 0x9826) &&
              chain_has(&state, 0, 14, 2, 0x9827),
              "staged source armour remains wall-owned until C160/C161");
        {
            int expectedLoad = 0;
            int feetIcon = dm1_v1_dungeon_get_object_icon_index_pc34(
                state.world.things,
                champ->inventory[CHAMPION_SLOT_FEET], state.world.party.direction);
            int weightsValid = 1;
            for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot) {
                int weight = 0;
                if (champ->inventory[slot] != THING_NONE &&
                    !dm1_v1_dungeon_get_object_weight_f0140_pc34(
                        state.world.things, champ->inventory[slot], &weight))
                    weightsValid = 0;
                expectedLoad += weight;
            }
            CHECK(weightsValid && champ->load == (unsigned short)expectedLoad,
                  "staged source equipment contributes its exact F0140 carried weight");
            CHECK(champ->maxLoad == F0309_CHAMPION_GetMaximumLoadForSource_Compat(
                      champ, feetIcon, state.world.pc34F0306FirstOperandFirst),
                  "candidate maximum load is refreshed after MEDIA722 stat clamp and gear staging");
        }
    }
    CHECK(M11_GameView_CancelMirrorCandidate(&state), "C162 cancel candidate");
    CHECK(state.world.party.championCount == 0 &&
          state.world.lifecycle.champions[0].maxMana == 0 &&
          chain_has(&state, 0, 14, 2, 0x9826) &&
          chain_has(&state, 0, 14, 2, 0x9827),
          "C162 restores the staged items to their unchanged wall ownership");

    REQUIRE(click(&state, 112, 83) && state.candidateMirrorOrdinal == 5,
            "reopen the same source mirror after cancel");
    REQUIRE(M11_GameView_BeginMirrorCandidateReincarnateRename(&state),
            "begin normal C161 rename");
    REQUIRE(M11_GameView_ApplyMirrorCandidateRenameAscii(&state, 'C') &&
            M11_GameView_ApplyMirrorCandidateRenameAscii(&state, 'H') &&
            M11_GameView_ApplyMirrorCandidateRenameAscii(&state, 'A') &&
            M11_GameView_ApplyMirrorCandidateRenameAscii(&state, 'N') &&
            M11_GameView_ApplyMirrorCandidateRenameAscii(&state, 'I') &&
            M11_GameView_ApplyMirrorCandidateRenameAscii(&state, '\r'),
            "complete C161 name/title through the rename UI model");
    {
        struct ChampionState_Compat *champ = &state.world.party.champions[0];
        struct ChampionLifecycleState_Compat *life = &state.world.lifecycle.champions[0];
        struct RngState_Compat expectedRng = state.world.masterRng;
        unsigned short hpCurrent = champ->hp.current, hpMaximum = champ->hp.maximum;
        unsigned short staminaCurrent = champ->stamina.current, staminaMaximum = champ->stamina.maximum;
        unsigned short manaCurrent = champ->mana.current, manaMaximum = champ->mana.maximum;
        unsigned char expectedStats[LIFECYCLE_STAT_COUNT][3];
        memcpy(expectedStats, life->statistics, sizeof(expectedStats));
        for (int draw = 0; draw < 12; ++draw) {
            int statistic = F0732_COMBAT_RngRandom_Compat(&expectedRng, LIFECYCLE_STAT_COUNT);
            ++expectedStats[statistic][LIFECYCLE_STAT_CURRENT];
            ++expectedStats[statistic][LIFECYCLE_STAT_MAXIMUM];
        }
        REQUIRE(M11_GameView_ApplyMirrorCandidateRenameCommand(
                    &state, DM1_V1_RESURRECTION_RENAME_UI_COMMAND_OK_PC34_COMPAT),
                "accept PC34 C161 rename");
        CHECK(champ->hp.current == hpCurrent && champ->hp.maximum == hpMaximum &&
              champ->stamina.current == staminaCurrent && champ->stamina.maximum == staminaMaximum &&
              champ->mana.current == manaCurrent && champ->mana.maximum == manaMaximum,
              "PC34 C161 preserves candidate HP, stamina and mana");
        CHECK(state.world.masterRng.seed == expectedRng.seed,
              "PC34 C161 advances the authentic world RNG with exactly twelve RANDOM(7) calls");
        for (int stat = 0; stat < LIFECYCLE_STAT_COUNT; ++stat)
            CHECK(!memcmp(life->statistics[stat], expectedStats[stat], sizeof(expectedStats[stat])),
                  "PC34 C161 increments the source-selected current and maximum in all seven stats");
        for (int attr = 0; attr < CHAMPION_ATTR_COUNT; ++attr)
            CHECK(champ->attributes[attr] == expectedStats[attr + 1][LIFECYCLE_STAT_CURRENT] &&
                  champ->attributeMaximums[attr] == expectedStats[attr + 1][LIFECYCLE_STAT_MAXIMUM],
                  "PC34 C161 publishes six public stats from the seven-stat lifecycle state");
    }
    REQUIRE(state.world.party.championCount == 1 &&
            !state.candidateMirrorPanelActive && !state.candidateMirrorRenameActive,
            "C161 commits candidate to party");
    for (int i = 0; i < LIFECYCLE_SKILL_COUNT; ++i)
        CHECK(state.world.lifecycle.champions[0].skills20[i].experience == 0 &&
              state.world.lifecycle.champions[0].skills20[i].temporaryExperience == 0,
              "C161 clears all twenty lifecycle skill records");
    CHECK(!chain_has(&state, 0, 14, 2, 0x9826) &&
          !chain_has(&state, 0, 14, 2, 0x9827) &&
          party_owners(&state, 0x9826) == 1 && party_owners(&state, 0x9827) == 1,
          "C161 transfers each unique source item from wall to party exactly once");

    /* F0280:188-195 source-text cases from actual map-0 approaches. These
     * controlled approach poses supplement CHANI's natural movement route;
     * portrait selection and C160/C161 still use normal M11 pointer/UI flow. */
    M11_GameView_Shutdown(&state);
    M11_GameView_Init(&state);
    REQUIRE(M11_GameView_StartDm1(&state, archive), "restart original PC34 for HALK C160");
    REQUIRE(open_source_mirror(&state, 7, 9, 0, 1),
            "controlled authentic HALK approach opens C127 ordinal 1");
    REQUIRE(state.world.lifecycle.champions[0].maxMana == 0 &&
            state.world.party.champions[0].mana.maximum == 0 &&
            state.world.party.champions[0].mana.current == 0,
            "HALK's actual party-square text supplies zero mana before C160");
    REQUIRE(M11_GameView_ConfirmMirrorCandidate(&state, 0), "HALK C160 acceptance");
    CHECK(state.world.party.champions[0].mana.maximum == 0 &&
          state.world.party.champions[0].mana.current == 0 &&
          state.world.lifecycle.champions[0].maxMana == 0,
          "HALK C160 preserves legitimate zero mana instead of catalog repair");

    M11_GameView_Shutdown(&state);
    M11_GameView_Init(&state);
    REQUIRE(M11_GameView_StartDm1(&state, archive), "restart original PC34 for HALK C161");
    REQUIRE(open_source_mirror(&state, 7, 9, 0, 1),
            "controlled authentic HALK approach opens C127 ordinal 1 for C161");
    REQUIRE(state.world.lifecycle.champions[0].maxMana == 0 &&
            state.world.party.champions[0].mana.maximum == 0,
            "HALK C161 candidate starts with source zero mana");
    REQUIRE(M11_GameView_BeginMirrorCandidateReincarnateRename(&state) &&
            M11_GameView_ApplyMirrorCandidateRenameAscii(&state, 'H') &&
            M11_GameView_ApplyMirrorCandidateRenameAscii(&state, 'A') &&
            M11_GameView_ApplyMirrorCandidateRenameAscii(&state, 'L') &&
            M11_GameView_ApplyMirrorCandidateRenameAscii(&state, 'K') &&
            M11_GameView_ApplyMirrorCandidateRenameAscii(&state, '\r') &&
            M11_GameView_ApplyMirrorCandidateRenameAscii(&state, 'T') &&
            M11_GameView_ApplyMirrorCandidateRenameAscii(&state, 'S') &&
            M11_GameView_ApplyMirrorCandidateRenameAscii(&state, 'T') &&
            M11_GameView_ApplyMirrorCandidateRenameCommand(
                &state, DM1_V1_RESURRECTION_RENAME_UI_COMMAND_OK_PC34_COMPAT),
            "HALK C161 rename and acceptance UI");
    CHECK(state.world.party.champions[0].mana.maximum == 0 &&
          state.world.party.champions[0].mana.current == 0 &&
          state.world.lifecycle.champions[0].maxMana == 0,
          "HALK C161 preserves legitimate zero mana instead of catalog repair");

    M11_GameView_Shutdown(&state);
    M11_GameView_Init(&state);
    REQUIRE(M11_GameView_StartDm1(&state, archive), "restart original PC34 for BORIS clamp");
    REQUIRE(open_source_mirror(&state, 14, 6, 2, 7),
            "controlled authentic BORIS approach opens C127 ordinal 7");
    {
        struct ChampionState_Compat *champ = &state.world.party.champions[0];
        struct ChampionLifecycleState_Compat *life = &state.world.lifecycle.champions[0];
        unsigned rawLuck = (unsigned)(champ->mirrorSkillsText[0] - 'A') * 16u +
                           (unsigned)(champ->mirrorSkillsText[1] - 'A');
        int rabbitFootStaged = 0;
        for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot) {
            unsigned short item = champ->inventory[slot];
            if (item != THING_NONE &&
                dm1_v1_dungeon_get_object_icon_index_pc34(
                    state.world.things, item, state.world.party.direction) == 137)
                rabbitFootStaged = 1;
        }
        CHECK(rawLuck == 25 && life->statistics[LIFECYCLE_STAT_LUCK]
                                  [LIFECYCLE_STAT_MINIMUM] ==
                                  (rabbitFootStaged ? 40 : 30) &&
              life->statistics[LIFECYCLE_STAT_LUCK]
                  [LIFECYCLE_STAT_CURRENT] == (rabbitFootStaged ? 40 : 30) &&
              life->statistics[LIFECYCLE_STAT_LUCK]
                  [LIFECYCLE_STAT_MAXIMUM] == (rabbitFootStaged ? 40 : 30),
              "BORIS source Luck 25 clamps to 30 before any authentic Rabbit's Foot bonus");
    }
    REQUIRE(M11_GameView_ConfirmMirrorCandidate(&state, 0), "accept Boris for retained-drink probe");
    {
        /* Controlled approach to an unchanged original floor potion. This
         * isolates PANEL.C F0349:1938-1942 / CHAMDRAW.C F0296:1215-1223
         * cursor refresh; it does not claim a natural campaign route. */
        unsigned short potion = THING_NONE;
        int map = -1, px = -1, py = -1;
        for (int m = 0; m < state.world.dungeon->header.mapCount && potion == THING_NONE; ++m)
            for (int x = 0; x < state.world.dungeon->maps[m].width && potion == THING_NONE; ++x)
                for (int y = 0; y < state.world.dungeon->maps[m].height && potion == THING_NONE; ++y) {
                    unsigned short t = F0513_DUNGEON_GetSquareFirstObject_Compat(
                        state.world.dungeon, state.world.things, m, x, y);
                    if (t != THING_NONE && t != THING_ENDOFLIST &&
                        THING_GET_TYPE(t) == THING_TYPE_POTION &&
                        (int)THING_GET_INDEX(t) < state.world.things->potionCount &&
                        state.world.things->potions[THING_GET_INDEX(t)].type == 7) {
                        potion = t; map = m; px = x; py = y;
                    }
                }
        REQUIRE(potion != THING_NONE, "original KU potion is a source square's first object");
        unsigned power = state.world.things->potions[THING_GET_INDEX(potion)].power;
        unsigned strength = state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH];
        state.world.party.mapIndex = map;
        state.world.party.mapX = px;
        state.world.party.mapY = py;
        state.world.party.direction = 0;
        state.world.partyMapIndex = map;
        state.world.newPartyMapIndex = map;
        REQUIRE(M11_GameView_HandleInput(&state, M12_MENU_INPUT_PICKUP_ITEM) == M11_GAME_INPUT_REDRAW &&
                    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == potion,
                "normal pickup transfers the unchanged original KU potion");
        REQUIRE(DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(&state) >= 0 &&
                    DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(&state) != 195 &&
                    DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(&state) ==
                        M11_GameView_GetObjectIconIndexForThing(&state, potion),
                "original filled potion has a filled cursor icon");
        if (!state.inventoryPanelActive)
            REQUIRE(click(&state, 54, 14), "open Boris inventory for original KU potion");
        REQUIRE(state.inventoryPanelActive && state.dm1InventoryChampionOrdinal == 1,
                "original KU recipient owns the inventory panel");
        REQUIRE(click(&state, 64, 54), "normal inventory mouth consumes the original KU potion");
        CHECK(state.world.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH] ==
                    strength + power / 35 + 5 &&
                  state.world.things->potions[THING_GET_INDEX(potion)].type == 20 &&
                  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == potion,
              "source KU effect retains the same original empty flask");
        CHECK(DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(&state) == 195,
              "retained empty flask refreshes the mouse cursor immediately");
        /* F0296 also updates the C008/C009 waterskin icons when the last
         * charge is drunk. Preserve the emptied potion before approaching
         * the unchanged original HoC waterskin. */
        int stowed = 0;
        for (int box = 21; box < 38 && !stowed; ++box) {
            int slot = M11_GameView_GetV1ChampionSlotForInventorySourceSlotBox(box);
            int x, y, w, h;
            if (slot < 0 || state.world.party.champions[0].inventory[slot] != THING_NONE)
                continue;
            if (M11_GameView_GetV1InventorySourceSlotBoxZone(box, &x, &y, &w, &h) &&
                click(&state, x + w / 2, 33 + y + h / 2) &&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE)
                stowed = 1;
        }
        REQUIRE(stowed && click(&state, 54, 14) && !state.inventoryPanelActive,
                "normal inventory stores the retained flask before waterskin pickup");
        /* CLIKVIEW.C F0377:419-431 MEDIA720 permits an empty-handed
         * leader to drink directly, then retains the wall-sensor touch.
         * Use Boris's unmodified recruitment water, not a seeded value. */
        {
            int savedMap = state.world.party.mapIndex;
            int savedPartyMap = state.world.partyMapIndex;
            int savedNewMap = state.world.newPartyMapIndex;
            int savedX = state.world.party.mapX, savedY = state.world.party.mapY;
            int savedDirection = state.world.party.direction;
            unsigned short waterBefore = state.world.party.champions[0].water;
            unsigned short foodBefore = state.world.party.champions[0].food;
            unsigned short hpBefore = state.world.party.champions[0].hp.current;
            unsigned short loadBefore = state.world.party.champions[0].load;
            int fx, fy, fw, fh;
            REQUIRE(waterBefore < 2048 &&
                        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE,
                    "original leader starts below full water with an empty hand");
            state.world.party.mapIndex = state.world.partyMapIndex = state.world.newPartyMapIndex = 1;
            state.world.party.mapX = 18;
            state.world.party.mapY = 26;
            state.world.party.direction = 0;
            M11_GameView_Draw(&state, frame, 320, 200);
            /* F0172 reads a one-based sensor ornament ordinal; F0174's
             * current-map table is indexed by ordinal minus one. Resolve
             * the actual south-facing sensor, not a presumed table slot. */
            unsigned short wallThing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                state.world.dungeon, state.world.things, 1, 18, 25);
            int sourceFountain = 0;
            for (int guard = 0; guard < 64 && wallThing != THING_NONE &&
                 wallThing != THING_ENDOFLIST; ++guard) {
                int index = THING_GET_INDEX(wallThing);
                if (THING_GET_TYPE(wallThing) == THING_TYPE_SENSOR &&
                    THING_GET_CELL(wallThing) == 2 &&
                    index < state.world.things->sensorCount) {
                    int ordinal = state.world.things->sensors[index].ornamentOrdinal;
                    if (ordinal > 0 && ordinal <= 16 &&
                        ordinal <= state.world.dungeon->maps[1].wallOrnamentCount &&
                        state.ornamentCacheSourceValid[1] &&
                        state.wallOrnamentIndices[1][ordinal - 1] == 35)
                        sourceFountain = 1;
                }
                wallThing = F0512_DUNGEON_GetThingNext_Compat(state.world.things, wallThing);
            }
            REQUIRE(sourceFountain &&
                        M11_GameView_GetD1CWallOrnamentZone(&state, &fx, &fy, &fw, &fh),
                    "unchanged original fountain exposes its source ornament and wall zone");
            REQUIRE(click(&state, fx + fw / 2, 33 + fy + fh / 2),
                    "ordinary empty-hand wall pointer drinks directly from PC34 fountain");
            CHECK(state.world.party.champions[0].water == 2048 &&
                      state.world.party.champions[0].food == foodBefore &&
                      state.world.party.champions[0].hp.current == hpBefore &&
                      state.world.party.champions[0].load == loadBefore &&
                      DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE,
                  "MEDIA720 direct fountain drink fills only leader water and retains empty hand");
            state.world.party.mapIndex = savedMap;
            state.world.partyMapIndex = savedPartyMap;
            state.world.newPartyMapIndex = savedNewMap;
            state.world.party.mapX = savedX;
            state.world.party.mapY = savedY;
            state.world.party.direction = savedDirection;
        }
        REQUIRE(set_approach_pose(&state, 4, 15, 0), "controlled original HoC waterskin approach");
        unsigned short skin = F0513_DUNGEON_GetSquareFirstObject_Compat(
            state.world.dungeon, state.world.things, 0, 4, 15);
        REQUIRE(skin != THING_NONE && skin != THING_ENDOFLIST &&
                    THING_GET_TYPE(skin) == THING_TYPE_JUNK &&
                    state.world.things->junks[THING_GET_INDEX(skin)].chargeCount == 3,
                "unchanged original HoC water is a charged waterskin");
        REQUIRE(M11_GameView_HandleInput(&state, M12_MENU_INPUT_PICKUP_ITEM) == M11_GAME_INPUT_REDRAW &&
                    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == skin &&
                    click(&state, 54, 14) && state.inventoryPanelActive,
                "normal pickup and inventory input expose the original waterskin");
        for (int remaining = 2; remaining >= 0; --remaining) {
            REQUIRE(click(&state, 64, 54) &&
                        state.world.things->junks[THING_GET_INDEX(skin)].chargeCount == remaining &&
                        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == skin,
                    "mouth input consumes exactly one original waterskin charge");
            CHECK(DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(&state) ==
                        M11_GameView_GetObjectIconIndexForThing(&state, skin),
                  "retained waterskin cursor follows its current source charge");
        }
        /* Original map1 fountain: C004 sensor10 at (18,25), south wall
         * face, local ornament3/global35 (G0193). Controlled approach only;
         * reaching this room naturally requires further campaign locks. */
        REQUIRE(click(&state, 54, 14) && !state.inventoryPanelActive,
                "close inventory before original fountain interaction");
        state.world.party.mapIndex = state.world.partyMapIndex = state.world.newPartyMapIndex = 1;
        state.world.party.mapX = 18;
        state.world.party.mapY = 26;
        state.world.party.direction = 0;
        M11_GameView_Draw(&state, frame, 320, 200);
        int fx, fy, fw, fh, weightBefore, weightAfter;
        unsigned char *skinRaw = state.world.things->rawThingData[THING_TYPE_JUNK] +
                                THING_GET_INDEX(skin) * 4;
        unsigned short loadBefore = state.world.party.champions[0].load;
        REQUIRE(dm1_v1_dungeon_get_object_weight_f0140_pc34(state.world.things, skin, &weightBefore) &&
                    M11_GameView_GetD1CWallOrnamentZone(&state, &fx, &fy, &fw, &fh),
                "original fountain provides its source wall hitbox and item weight");
        REQUIRE(click(&state, fx + fw / 2, 33 + fy + fh / 2),
                "ordinary wall pointer fills the original empty waterskin");
        CHECK(state.world.things->junks[THING_GET_INDEX(skin)].chargeCount == 3 &&
                  (skinRaw[3] >> 6) == 3,
              "fountain commits full waterskin charges to decoded and canonical records");
        CHECK(dm1_v1_dungeon_get_object_weight_f0140_pc34(state.world.things, skin, &weightAfter) &&
                  weightAfter == weightBefore + 6 &&
                  state.world.party.champions[0].load == loadBefore + 6,
              "fountain updates the real F0140 waterskin weight and leader load");
        CHECK(DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(&state) ==
                  M11_GameView_GetObjectIconIndexForThing(&state, skin),
              "fountain refreshes the full waterskin cursor");
        REQUIRE(click(&state, 54, 14) && state.inventoryPanelActive && click(&state, 64, 54),
                "waterskin filled at the original fountain is actually drinkable");
        CHECK(state.world.things->junks[THING_GET_INDEX(skin)].chargeCount == 2 &&
                  (skinRaw[3] >> 6) == 2,
              "drinking the fountain fill consumes exactly one canonical charge");
        stowed = 0;
        for (int box = 21; box < 38 && !stowed; ++box) {
            int slot = M11_GameView_GetV1ChampionSlotForInventorySourceSlotBox(box);
            int x, y, w, h;
            if (slot < 0 || state.world.party.champions[0].inventory[slot] != THING_NONE)
                continue;
            if (M11_GameView_GetV1InventorySourceSlotBoxZone(box, &x, &y, &w, &h) &&
                click(&state, x + w / 2, 33 + y + h / 2) &&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE)
                stowed = 1;
        }
        int flaskSlot = candidate_slot(&state.world.party.champions[0], potion);
        int flaskBox = M11_GameView_GetV1InventorySourceSlotBoxForChampionSlot(flaskSlot);
        int ix, iy, iw, ih;
        REQUIRE(stowed && flaskSlot >= 0 &&
                    M11_GameView_GetV1InventorySourceSlotBoxZone(flaskBox, &ix, &iy, &iw, &ih) &&
                    click(&state, ix + iw / 2, 33 + iy + ih / 2) &&
                    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == potion &&
                    click(&state, 54, 14) && !state.inventoryPanelActive,
                "inventory input preserves the waterskin and retrieves the same original empty flask");
        unsigned char *potionRaw = state.world.things->rawThingData[THING_TYPE_POTION] +
                                  THING_GET_INDEX(potion) * 4;
        unsigned char preservedPower = potionRaw[2], preservedFlags = potionRaw[3] & 0x80u;
        loadBefore = state.world.party.champions[0].load;
        M11_GameView_Draw(&state, frame, 320, 200);
        REQUIRE(M11_GameView_GetD1CWallOrnamentZone(&state, &fx, &fy, &fw, &fh) &&
                    click(&state, fx + fw / 2, 33 + fy + fh / 2),
                "ordinary fountain wall input fills the original empty flask");
        CHECK(state.world.things->potions[THING_GET_INDEX(potion)].type == 15 &&
                  (potionRaw[3] & 0x7fu) == 15 && potionRaw[2] == preservedPower &&
                  (potionRaw[3] & 0x80u) == preservedFlags &&
                  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == potion,
              "fountain commits water-flask type while preserving power, flags and identity");
        CHECK(state.world.party.champions[0].load == loadBefore + 2 &&
                  DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(&state) == 163,
              "filled water flask updates leader load and source cursor icon");
        REQUIRE(click(&state, 54, 14) && state.inventoryPanelActive && click(&state, 64, 54),
                "the fountain-filled original water flask is actually drinkable");
        CHECK(state.world.things->potions[THING_GET_INDEX(potion)].type == 20 &&
                  (potionRaw[3] & 0x7fu) == 20 &&
                  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == potion &&
                  DM1_V1_M11Runtime_GetLeaderHandObjectIconIndexPc34Compat(&state) == 195,
              "drinking fountain water retains the same canonical empty flask and cursor");
    }
    /* Repeat the original DOSBox-X Hall route with a fresh inventory. */
    M11_GameView_Shutdown(&state);
    M11_GameView_Init(&state);
    REQUIRE(M11_GameView_StartDm1(&state, archive), "restart CHANI Hall route");
    idle(&state, 5);
    for (size_t i = 0; i < sizeof(route) / sizeof(route[0]); ++i)
        REQUIRE(input(&state, route[i]), "walk to CHANI");
    REQUIRE(click(&state, 112, 83) && click(&state, 130, 115) &&
            input(&state, M12_MENU_INPUT_TURN_RIGHT) &&
            input(&state, M12_MENU_INPUT_TURN_RIGHT) &&
            click(&state, 52, 14) && state.inventoryPanelActive &&
            click(&state, 42, 127), "resurrect CHANI and lift her sandals");
    M11_GameView_Draw(&state, frame, 320, 200);
    REQUIRE(M11_GameView_HandlePointerButton(&state, 112, 83, M11_DM1_MOUSE_MASK_RIGHT) !=
            M11_GAME_INPUT_IGNORED && !state.inventoryPanelActive,
            "return to the Hall");
    M11_GameView_HandlePointerButtonRelease(&state, 112, 83, M11_DM1_MOUSE_MASK_RIGHT);
    REQUIRE(click(&state, 120, 133) && sandals_draw(&state, 8, 27, 37, 13, 133, 133) &&
            input(&state, M12_MENU_INPUT_STRAFE_RIGHT) && sandals_draw(&state, 9, 27, 37, 13, -12, 132) &&
            input(&state, M12_MENU_INPUT_STRAFE_LEFT) && sandals_draw(&state, 8, 27, 37, 13, 133, 133),
            "near D1C and D1L use G2030[0] including the clipped left lane");
    REQUIRE(click(&state, 151, 139) && input(&state, M12_MENU_INPUT_UP) &&
            input(&state, M12_MENU_INPUT_UP) && click(&state, 78, 157) &&
            sandals_draw(&state, 11, 32, 44, 16, 46, 148), "D0C keeps the native bitmap");
    REQUIRE(input(&state, M12_MENU_INPUT_DOWN) && sandals_draw(&state, 8, 21, 29, 10, 69, 121) &&
            input(&state, M12_MENU_INPUT_DOWN) && sandals_draw(&state, 5, 14, 19, 7, 85, 104) &&
            input(&state, M12_MENU_INPUT_UP) && input(&state, M12_MENU_INPUT_STRAFE_LEFT) &&
            sandals_draw(&state, 10, 21, 29, 10, 186, 121),
            "far D1C and D1R use G2030[1], D2C uses G2030[3]");
    /* F0115:4837 starts odd absolute cells at G0217[8]. Check
     * both side lanes and click the five columns uncovered on the
     * left of the old D0C rectangle. No injected Things or poses. */
    REQUIRE(hall_spell_entry(&state, archive, 0) && click(&state, 54, 14) &&
            click(&state, 42, 127), "take CHANI's sandals for the opposite lane");
    M11_GameView_HandlePointerButtonRelease(&state, 42, 127, M11_DM1_MOUSE_MASK_LEFT);
    M11_GameView_PollDm1SourceCommands(&state);
    REQUIRE(click(&state, 54, 14) && click(&state, 72, 133) &&
            sandals_draw(&state, 8, 27, 37, 13, 54, 133) &&
            input(&state, M12_MENU_INPUT_STRAFE_LEFT) &&
            sandals_draw(&state, 10, 27, 37, 13, 198, 132) &&
            hall_side_view(0, 0x0c518fe3u) &&
            input(&state, M12_MENU_INPUT_STRAFE_RIGHT) && click(&state, 74, 139) &&
            input(&state, M12_MENU_INPUT_UP) && input(&state, M12_MENU_INPUT_UP) &&
            click(&state, 145, 157) && sandals_draw(&state, 11, 32, 44, 16, 133, 148),
            "odd-cell D1C, clipped D1R and D0C match DOSBox-X");
    REQUIRE(input(&state, M12_MENU_INPUT_DOWN) && sandals_draw(&state, 8, 21, 29, 10, 124, 121) &&
            input(&state, M12_MENU_INPUT_DOWN) && sandals_draw(&state, 5, 14, 19, 7, 120, 104) &&
            input(&state, M12_MENU_INPUT_UP) && input(&state, M12_MENU_INPUT_STRAFE_RIGHT) &&
            sandals_draw(&state, 9, 21, 29, 10, 7, 121) &&
            hall_side_view(1, 0x376d76efu) &&
            input(&state, M12_MENU_INPUT_STRAFE_LEFT) && input(&state, M12_MENU_INPUT_UP) &&
            click(&state, 135, 157) && state.leaderHandObjectPresent,
            "odd-cell D1C, D2C and D1L match DOSBox-X and restore the pickup target");
    REQUIRE(click(&state, 54, 14) && click(&state, 42, 127), "put back the sandals");
    M11_GameView_HandlePointerButtonRelease(&state, 42, 127, M11_DM1_MOUSE_MASK_LEFT);
    M11_GameView_PollDm1SourceCommands(&state);
    REQUIRE(click(&state, 42, 87), "take the shirt");
    M11_GameView_HandlePointerButtonRelease(&state, 42, 87, M11_DM1_MOUSE_MASK_LEFT);
    M11_GameView_PollDm1SourceCommands(&state);
    REQUIRE(click(&state, 54, 14) && click(&state, 145, 157), "place the right shirt");
    M11_Dm1FloorItemHostPresentationReceipt drop;
    M11_GameView_Draw(&state, frame, 320, 200);
    M11_GameView_GetDm1FloorItemHostPresentationReceipt(&drop);
    REQUIRE(drop.valid && drop.sourceThing == 0xd827 && drop.graphicsId == 523 &&
            drop.destinationX == 123 && drop.destinationY == 148 &&
            click(&state, 128, 156) && click(&state, 78, 157) &&
            click(&state, 54, 14) && click(&state, 42, 127), "move shirt left and take sandals");
    M11_GameView_HandlePointerButtonRelease(&state, 42, 127, M11_DM1_MOUSE_MASK_LEFT);
    M11_GameView_PollDm1SourceCommands(&state);
    REQUIRE(click(&state, 54, 14), "close CHANI's inventory");
    for (int same = 0; same < 2; ++same) {
        REQUIRE(click(&state, same ? 78 : 145, 157), "place sandals beside or on the shirt");
        M11_GameView_Draw(&state, frame, 320, 200);
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&drop);
        REQUIRE(M11_GameView_GetDm1FloorItemDrawCount() == 2 && drop.valid &&
                drop.sourceThing == (same ? 0x9828 : 0xd828) && drop.graphicsId == 554 &&
                drop.destinationX == (same ? 44 : 133) && drop.destinationY == (same ? 149 : 148),
                "only an earlier draw in the same absolute cell advances the pile");
        if (!same) REQUIRE(click(&state, 135, 157) && state.leaderHandObjectPresent,
                           "restore the right pickup target beside the shirt");
    }
    /* Start each cast with the original champion's mana. No coordinate,
     * skill, projectile or RNG setup. The first idle update after CAST
     * enters D1. A direct strafe also advances that first update. */
    static const struct {
        int graphic, side, rightCaster;
        unsigned pixels[6];
        uint32_t digest[6];
    } casts[] = {
        {483, 0, 0, {7, 3, 3, 3, 2, 2},
         {0x4a0ebee7u, 0x65a2ac43u, 0x0d7f3dc2u, 0xed50773bu, 0xe55f38c6u, 0x4788aafeu}},
        {482, 0, 0, {87, 58, 30, 21, 16, 9},
         {0x3304e3f5u, 0x5d7cfaa2u, 0xa47f10f1u, 0x34bc385bu, 0x955c9b6au, 0x571a7b4fu}},
        {483, 0, 1, {7, 3, 3, 3, 2, 2},
         {0x71d6f90bu, 0x5063653bu, 0x97a125f7u, 0xeaefa52bu, 0xe9ff45dcu, 0xdaf04c96u}},
        {482, 0, 1, {87, 58, 30, 21, 16, 9},
         {0x2312ff89u, 0xd9969ba2u, 0xa77e1d3fu, 0xb7af278bu, 0x2c513b6au, 0x377fc341u}},
        /* Strafe immediately after CAST. The first draw is D1R. */
        {483, 1, 0, {0, 3, 3, 3, 2, 2},
         {0, 0x38bb53d3u, 0xb5f6a7d0u, 0xa40e980eu, 0xf85e52ceu, 0xb630eb76u}},
        /* The first G482 crosses the right edge. x=224 is outside C007. */
        {482, 1, 0, {0, 57, 30, 21, 16, 9},
         {0, 0xc712bfe1u, 0x86803aa1u, 0xe17d72d8u, 0x40ce4c4eu, 0x8d126458u}},
        /* D1R skips cells 1/2. C2930 centres at x=236, past the edge. */
        {482, 1, 1, {0, 0, 0, 0, 16, 9}, {0, 0, 0, 0, 0x48bccec6u, 0xfc74424eu}},
        {483, 1, 1, {0, 0, 0, 0, 2, 2}, {0, 0, 0, 0, 0x20b9f246u, 0x544dbc66u}}
    };
    for (size_t i = 0; i < sizeof(casts) / sizeof(casts[0]); ++i) {
        int fire = casts[i].graphic == 482;
        REQUIRE(hall_spell_entry(&state, archive, casts[i].rightCaster), "prepare Hall spell route");
        REQUIRE(click(&state, 236, 52) && click(&state, fire ? 278 : 292, 52) &&
                click(&state, fire ? 278 : 250, 52) && click(&state, 250, 68),
                "cast Lo Ful Ir or Lo Des Ew through the rune panel");
        if (casts[i].side) {
            REQUIRE(M11_GameView_HandleInput(&state, M12_MENU_INPUT_STRAFE_LEFT) !=
                    M11_GAME_INPUT_IGNORED && state.world.party.mapX == 15 &&
                    !state.world.projectileDisabledMovementTicks &&
                    !state.dm1V1MovementPipeline.projectileDisabledMovementTicks,
                    "successful strafe at launch clears both projectile locks");
        }
        for (int k = casts[i].side; k < 6; ++k) {
            static const int rows[] = {11, 8, 8, 5, 5, 0};
            if (k > casts[i].side) idle(&state, 1);
            if (!casts[i].pixels[k]) {
                const struct ProjectileInstance_Compat *live = &state.world.projectiles.entries[0];
                M11_GameView_Draw(&state, frame, 320, 200);
                REQUIRE(live->reserved3 && live->mapX == 14 && live->mapY == 4 + (k - 1) / 2 &&
                        live->cell == (k & 1 ? 0 : 3) &&
                        !M11_GameView_GetDm1ProjectileDrawCount() &&
                        !M11_GameView_GetDm1ProjectileDrawOverflow(),
                        "outer shot remains live while outside the right edge");
                continue;
            }
            REQUIRE(hall_spell_draw(&state, casts[i].graphic,
                                    rows[k] + 2 * casts[i].side,
                                    casts[i].pixels[k], casts[i].digest[k]),
                    "spell screen position, footprint and RGB match DOSBox-X");
        }
    }
    /* Back up during flight to expose the excluded half of D3C while
     * the C14 remains live. DUNVIEW.C F0115:5672 skips cells 0 and 1. */
    REQUIRE(hall_spell_entry(&state, archive, 1) && input(&state, M12_MENU_INPUT_UP) &&
            click(&state, 236, 52) && click(&state, 292, 52) && click(&state, 250, 52) &&
            click(&state, 250, 68), "cast Lo Des Ew one step farther south");
    idle(&state, 1);
    REQUIRE(M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN) != M11_GAME_INPUT_IGNORED &&
            state.world.party.mapY == 3 && hall_spell_draw(&state, 483, 5, 2, 0xe9ff45dcu),
            "backstep places the live shot at the far D2C anchor");
    idle(&state, 1);
    REQUIRE(hall_spell_draw(&state, 483, 0, 2, 0xdaf04c96u),
            "D3C draws the nearer half of the same shot");
    idle(&state, 1);
    M11_GameView_Draw(&state, frame, 320, 200);
    const struct ProjectileInstance_Compat *flight = &state.world.projectiles.entries[0];
    REQUIRE(flight->reserved3 && flight->mapX == 14 && flight->mapY == 6 &&
            flight->cell == 3 && !M11_GameView_GetDm1ProjectileDrawCount() &&
            !M11_GameView_GetDm1ProjectileDrawOverflow(),
            "D3C suppresses the farther half without losing the live C14");
    REQUIRE(hall_spell_entry(&state, archive, 0) && hall_throw_shirt(&state, 0),
            "throw left without moving forward");
    for (unsigned step = 0; step < 5; ++step) {
        if (step) idle(&state, 1);
        REQUIRE(hall_shirt_draw(&state, 0, step),
                "left throw matches DOS through both halves of D2C");
    }
    for (int modern = 0; modern <= 1; ++modern)
        REQUIRE(hall_shirt_corridor(&state, archive, modern),
                "check the right half of D3C and both flight cells in the side corridor");
    for (int modern = 0; modern <= 1; ++modern)
        for (int mouse = 0; mouse <= 1; ++mouse) {
            REQUIRE(hall_projectile_wait(&state, archive, modern, mouse, 0),
                    "keyboard and pointer forward steps respect the PC34 cast delay");
            REQUIRE(hall_projectile_wait(&state, archive, modern, mouse, 1),
                    "keyboard and pointer forward steps respect the PC34 throw delay");
        }
    for (int native = 0; native <= 1; ++native)
        for (int modern = 0; modern <= 1; ++modern)
            REQUIRE(hall_replay_shirt_flights(&state, archive, native, modern),
                    "match all three recorded DOSBox-X launch and landing sequences");
    result = failures ? 1 : 0;
    if (!failures) puts("PASS PC34 source mirrors, zero-mana C160/C161, MEDIA722 clamp, skills and equipment");
done:
    M11_GameView_Shutdown(&state);
    return result;
}

/* Authentic Amiga/Towns F0280/F0282 policy. Controlled original mirror poses;
 * no source records, vitals, item statistics or RNG seeds are fabricated.
 * REVIVE.C F0280:174-270/295-351; F0282:789-835. */
#include "m11_game_view.h"
#include "memory_combat_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "menu_startup_m12.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
static unsigned char frame[320 * 200];
static int click(M11_GameViewState *s, int x, int y)
{
    M11_GameView_Draw(s, frame, 320, 200);
    return M11_GameView_HandlePointerButton(s, x, y, M11_DM1_MOUSE_MASK_LEFT) !=
           M11_GAME_INPUT_IGNORED;
}
static int start(M11_GameViewState *s, const char *archive, const char *version)
{
    M12_StartupMenuState menu;
    M12_StartupMenuInitOptions options = {0};
    options.skipScreenshotGalleryScan = 1;
    M12_StartupMenu_InitWithOptions(&menu, archive, "dm1", &options);
    int v = M12_AssetStatus_FindVersionIndex("dm1", version), ok = 0;
    const int diagnostics = getenv("FIRESTAFF_DM1_MIRROR_DIAGNOSTICS") != NULL;
    if (diagnostics) {
        const M12_AssetVersionStatus *status =
            v >= 0 ? M12_AssetStatus_GetVersion(&menu.assetStatus, "dm1", (size_t)v) : NULL;
        fprintf(stderr, "mirror-start version=%s index=%d matched=%d path=%s md5=%s expected=%s\n",
                version, v, status ? status->matched : 0,
                status ? status->matchedPath : "",
                status ? status->matchedMd5 : "",
                v >= 0 ? M12_AssetStatus_GetVersionSourceMd5("dm1", (size_t)v) : "");
    }
    if (v >= 0 && M12_AssetStatus_GetVersion(&menu.assetStatus, "dm1", v)->matched) {
        menu.selectedIndex = menu.activatedIndex = 0;
        menu.launchRequested = 1;
        menu.gameOptions[0].architectureIndex =
            (strncmp(version, "fmtowns-", 8) == 0 ? M12_ARCH_FM_TOWNS : M12_ARCH_AMIGA);
        menu.gameOptions[0].versionIndex = v;
        menu.gameOptions[0].presentationModeIndex = M12_PRESENTATION_V1_ORIGINAL;
        int opened = M11_GameView_OpenSelectedMenuEntry(s, &menu);
        int hash_matches = strcmp(s->bootAssetMd5,
                                  M12_AssetStatus_GetVersionSourceMd5("dm1", v)) == 0;
        if (diagnostics)
            fprintf(stderr, "mirror-launch opened=%d boot_md5=%s expected=%s hash_matches=%d\n",
                    opened, s->bootAssetMd5,
                    M12_AssetStatus_GetVersionSourceMd5("dm1", (size_t)v), hash_matches);
        ok = opened && hash_matches;
    }
    M12_StartupMenu_Destroy(&menu);
    return ok;
}
static int source(M11_GameViewState *s, const char *name, struct ChampionState_Compat *out,
                  int *ordinal)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    for (int x = 0; x < s->world.dungeon->maps[0].width; ++x)
        for (int y = 0; y < s->world.dungeon->maps[0].height; ++y) {
            unsigned short t = F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,
                                                                        s->world.things, 0, x, y);
            for (int g = 0; g < 4096 && t != THING_NONE && t != THING_ENDOFLIST; ++g) {
                if (THING_GET_TYPE(t) == 3 &&
                    s->world.things->sensors[THING_GET_INDEX(t)].sensorType == 127) {
                    int c = THING_GET_CELL(t), X = x + dx[c], Y = y + dy[c];
                    if (X >= 0 && Y >= 0 && X < s->world.dungeon->maps[0].width &&
                        Y < s->world.dungeon->maps[0].height) {
                        unsigned short q = F0511_DUNGEON_GetSquareFirstThing_Compat(
                            s->world.dungeon, s->world.things, 0, X, Y);
                        for (int h = 0; h < 4096 && q != THING_NONE && q != THING_ENDOFLIST; ++h) {
                            if (THING_GET_TYPE(q) == 2 &&
                                F0607_CHAMPION_ParseMirrorTextString_Compat(
                                    s->world.things, THING_GET_INDEX(q), out) &&
                                memcmp(out->name, name, strlen(name)) == 0 &&
                                out->name[strlen(name)] == ' ') {
                                s->world.party.mapIndex = 0;
                                s->world.party.mapX = X;
                                s->world.party.mapY = Y;
                                s->world.party.direction = (c + 2) & 3;
                                s->world.partyMapIndex = 0;
                                s->world.newPartyMapIndex = 0;
                                *ordinal = s->world.things->sensors[THING_GET_INDEX(t)].sensorData;
                                return 1;
                            }
                            q = F0512_DUNGEON_GetThingNext_Compat(s->world.things, q);
                        }
                    }
                }
                t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t);
            }
        }
    return 0;
}
static int square_has_foot(const M11_GameViewState *s, int x, int y)
{
    unsigned short t =
        F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon, s->world.things, 0, x, y);
    for (int guard = 0; guard < 4096 && t != THING_NONE && t != THING_ENDOFLIST; ++guard) {
        if ((t & 0x3fff) == 0x2803)
            return 1;
        t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t);
    }
    return 0;
}
static int open(M11_GameViewState *s, int ordinal)
{
    /* Amiga/Towns uses its native mirror renderer, not the PC34 material receipt.
     * CLIKVIEW C080's verified front-wall portrait hit remains (112,83). */
    return M11_GameView_GetFrontMirrorOrdinal(s) == ordinal && click(s, 112, 83) &&
           s->candidateMirrorPanelActive;
}
static int take_original_chest(M11_GameViewState *s)
{
    const int diagnostics = getenv("FIRESTAFF_DM1_CHEST_DIAGNOSTICS") != NULL;
    for (int m = 0; m < s->world.dungeon->header.mapCount; ++m)
        for (int x = 0; x < s->world.dungeon->maps[m].width; ++x)
            for (int y = 0; y < s->world.dungeon->maps[m].height; ++y) {
                unsigned char square =
                    s->world.dungeon->tiles[m].squareData[x * s->world.dungeon->maps[m].height + y];
                if ((square >> 5) != 1)
                    continue;
                unsigned short t = F0511_DUNGEON_GetSquareFirstThing_Compat(
                                   s->world.dungeon, s->world.things, m, x, y),
                               chest = THING_NONE;
                int items = 0;
                for (int g = 0; g < 4096 && t != THING_NONE && t != THING_ENDOFLIST; ++g) {
                    if (THING_GET_TYPE(t) >= 4)
                        ++items;
                    if (THING_GET_TYPE(t) == 9)
                        chest = t;
                    t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t);
                }
                if (chest == THING_NONE || items != 1)
                    continue;
                unsigned short content = s->world.things->containers[THING_GET_INDEX(chest)].slot;
                int contentCount = 0;
                while (content != THING_NONE && content != THING_ENDOFLIST && contentCount < 8) {
                    ++contentCount;
                    content = F0512_DUNGEON_GetThingNext_Compat(s->world.things, content);
                }
                if (contentCount >= 8)
                    continue;
                if (diagnostics)
                    fprintf(stderr,
                            "chest-candidate map=%d pos=%d,%d square=%02x element=%u thing=%04x type=%u cell=%u items=%d contentCount=%d dims=%u,%u\n",
                            m, x, y, square, (square >> 5) & 7, chest,
                            THING_GET_TYPE(chest), THING_GET_CELL(chest), items,
                            contentCount, s->world.dungeon->maps[m].width,
                            s->world.dungeon->maps[m].height);
                s->world.party.mapIndex = m;
                s->world.partyMapIndex = m;
                s->world.newPartyMapIndex = m;
                s->world.party.mapX = x;
                s->world.party.mapY = y;
                s->world.party.direction = THING_GET_CELL(chest);
                M11_GameView_Draw(s, frame, 320, 200);
                M11_Dm1FloorItemHostPresentationReceipt r;
                M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
                if (diagnostics)
                    fprintf(stderr,
                            "chest-receipt valid=%d lane=%d gfx=%d trans=%d blit=%d zone=%d row=%d dest=%d,%d %dx%d asset=%dx%d changed=%d party=%d,%d dir=%d\n",
                            r.valid, r.floorItemLane, r.graphicsId, r.transparentColor,
                            r.usesF0791Blit, r.sourceZone, r.sourceZoneRow,
                            r.destinationX, r.destinationY, r.destinationW,
                            r.destinationH, r.assetWidth, r.assetHeight,
                            r.destinationPixelsChanged, s->world.party.mapX,
                            s->world.party.mapY, s->world.party.direction);
                if (diagnostics && (!r.valid || !r.floorItemLane))
                    fprintf(stderr,
                            "chest-receipt hashes before=%08x after=%08x sourceScale=%d mirrored=%d\n",
                            r.destinationBeforeFNV1a, r.destinationAfterFNV1a,
                            r.sourceScaleIndex, r.sourceMirrored);
                if (!r.valid || !r.floorItemLane) {
                    if (diagnostics)
                        fprintf(stderr, "chest-not-clicked hand=%04x\n",
                                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s));
                    return 0;
                }
                int clicked = click(s, r.destinationX + r.destinationW / 2,
                                    r.destinationY + r.destinationH / 2);
                unsigned short hand =
                    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
                if (diagnostics)
                    fprintf(stderr, "chest-click result=%d hand=%04x target=%04x\n",
                            clicked, hand, chest);
                return clicked && hand == chest;
            }
    return 0;
}
/* CLIKVIEW.C F0377:419-423 permits bare-hand drinking only for MEDIA720.
 * This controlled pose uses the original map1 fountain, not a fabricated
 * wall or resource value. Recruitment supplied the water precondition. */
static int bare_hand_fountain(M11_GameViewState *s, int late)
{
    const int map = s->world.party.mapIndex, x = s->world.party.mapX,
              y = s->world.party.mapY, direction = s->world.party.direction;
    const int partyMap = s->world.partyMapIndex, newMap = s->world.newPartyMapIndex;
    const struct ChampionState_Compat before = s->world.party.champions[0];
    if (before.water >= 2048 ||
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) != THING_NONE)
        return 0;
    s->world.party.mapIndex = s->world.partyMapIndex = s->world.newPartyMapIndex = 1;
    s->world.party.mapX = 18;
    s->world.party.mapY = 26;
    s->world.party.direction = 0;
    M11_GameView_Draw(s, frame, 320, 200);
    int fx, fy, fw, fh, sourceFountain = 0;
    unsigned short t = F0511_DUNGEON_GetSquareFirstThing_Compat(
        s->world.dungeon, s->world.things, 1, 18, 25);
    for (int guard = 0; guard < 4096 && t != THING_NONE && t != THING_ENDOFLIST; ++guard) {
        if (THING_GET_TYPE(t) == THING_TYPE_SENSOR && THING_GET_CELL(t) == 2) {
            int ordinal = s->world.things->sensors[THING_GET_INDEX(t)].ornamentOrdinal;
            if (getenv("FIRESTAFF_DM1_CHEST_DIAGNOSTICS"))
                fprintf(stderr, "fountain sensor=%u ordinal=%d cache=%d global=%d\n",
                        THING_GET_INDEX(t), ordinal, s->ornamentCacheLoaded[1],
                        ordinal > 0 && ordinal <= 16 ? s->wallOrnamentIndices[1][ordinal - 1] : -1);
            if (ordinal > 0 && ordinal <= 16 && s->ornamentCacheLoaded[1] &&
                s->ornamentCacheSourceValid[1] &&
                s->wallOrnamentIndices[1][ordinal - 1] == 35)
                sourceFountain = 1;
        }
        t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t);
    }
    int zone = M11_GameView_GetD1CWallOrnamentZone(s, &fx, &fy, &fw, &fh);
    int ok = sourceFountain && zone;
    if (ok) {
        (void)click(s, fx + fw / 2, 33 + fy + fh / 2);
        const struct ChampionState_Compat *after = &s->world.party.champions[0];
        ok = after->water == (late ? 2048 : before.water) &&
             after->food == before.food && after->load == before.load &&
             after->hp.current == before.hp.current &&
             DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE;
    }
    if (!ok)
        fprintf(stderr, "fountain path=%s rawOffset=%ld fileSize=%ld cacheValid=%d\n",
                s->dungeonPath, s->world.dungeon->rawMapDataFileOffset,
                s->world.dungeon->fileSize, s->ornamentCacheSourceValid[1]);
    if (!ok)
        fprintf(stderr, "fountain source=%d zone=%d late=%d water=%d->%d food=%d->%d load=%u->%u hp=%d->%d hand=%04x\n",
                sourceFountain, zone, late, before.water, s->world.party.champions[0].water,
                before.food, s->world.party.champions[0].food,
                before.load, s->world.party.champions[0].load,
                before.hp.current, s->world.party.champions[0].hp.current,
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s));
    s->world.party.mapIndex = map;
    s->world.partyMapIndex = partyMap;
    s->world.newPartyMapIndex = newMap;
    s->world.party.mapX = x;
    s->world.party.mapY = y;
    s->world.party.direction = direction;
    return ok;
}
static int slot_click(M11_GameViewState *s, int box)
{
    int x, y, w, h;
    return (box >= 38 ? M11_GameView_GetV1ChestSlotBoxZone(box - 38, &x, &y, &w, &h)
                      : M11_GameView_GetV1InventorySourceSlotBoxZone(box, &x, &y, &w, &h)) &&
           click(s, x + w / 2, 33 + y + h / 2);
}
static int direct_owners(const M11_GameViewState *state, unsigned short key)
{
    const unsigned short identity = key & 0x3fffu;
    int owners = 0;
    unsigned short hand = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(state);
    if (hand != THING_NONE && hand != THING_ENDOFLIST && (hand & 0x3fffu) == identity)
        ++owners;
    for (int c = 0; c < CHAMPION_MAX_PARTY; ++c)
        for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot) {
            unsigned short thing = state->world.party.champions[c].inventory[slot];
            if (thing != THING_NONE && thing != THING_ENDOFLIST && (thing & 0x3fffu) == identity)
                ++owners;
        }
    for (int m = 0; m < state->world.dungeon->header.mapCount; ++m)
        for (int x = 0; x < state->world.dungeon->maps[m].width; ++x)
            for (int y = 0; y < state->world.dungeon->maps[m].height; ++y) {
                unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                    state->world.dungeon, state->world.things, m, x, y);
                int guard = 0;
                while (thing != THING_NONE && thing != THING_ENDOFLIST && guard++ < 4096) {
                    if ((thing & 0x3fffu) == identity)
                        ++owners;
                    thing = F0512_DUNGEON_GetThingNext_Compat(state->world.things, thing);
                }
                if (guard >= 4096)
                    return -1;
            }
    return owners;
}

static int locate_group(const M11_GameViewState *state, int wanted, int *outX, int *outY,
                        unsigned *outCells)
{
    for (int map = 0; map < state->world.dungeon->header.mapCount; ++map)
        for (int x = 0; x < state->world.dungeon->maps[map].width; ++x)
            for (int y = 0; y < state->world.dungeon->maps[map].height; ++y) {
                unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                    state->world.dungeon, state->world.things, map, x, y);
                int guard = 0;
                while (thing != THING_NONE && thing != THING_ENDOFLIST && guard++ < 4096) {
                    if (THING_GET_TYPE(thing) == THING_TYPE_GROUP &&
                        (int)THING_GET_INDEX(thing) == wanted) {
                        if (outX)
                            *outX = x;
                        if (outY)
                            *outY = y;
                        if (outCells)
                            *outCells = state->world.things->groups[wanted].cells;
                        return map;
                    }
                    thing = F0512_DUNGEON_GetThingNext_Compat(state->world.things, thing);
                }
            }
    return -1;
}

#define REQUIRE(x, msg)                                                                            \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            fprintf(stderr, "FAIL %s\n", msg);                                                     \
            goto done;                                                                             \
        }                                                                                          \
    } while (0)
int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM1_MIRROR_ARCHIVE");
    const char *version = getenv("FIRESTAFF_DM1_MIRROR_VERSION");
    struct stat st;
    if (!archive || stat(archive, &st)) {
        puts("SKIP authentic Amiga/Towns archive missing");
        return 77;
    }
    if (!version)
        version = "amiga20-en";
    const int baseLuck = strcmp(version, "amiga36-multi") == 0 ? 30 : 25;
    const int luckMinimum = strcmp(version, "amiga36-multi") == 0 ? 30 : 10;
    M11_GameViewState state;
    struct ChampionState_Compat raw;
    int ord, result = 1;
    M11_GameView_Init(&state);
    REQUIRE(start(&state, archive, version), "M12 pinned Amiga/Towns startup");
    if (getenv("FIRESTAFF_DM1_MIRROR_STARTUP_ONLY")) {
        puts("PASS authentic Amiga/Towns archive admission and pinned boot identity");
        result = 0;
        goto done;
    }
    REQUIRE(source(&state, "BORIS", &raw, &ord), "original Boris approach text");
    static const int stepX[4] = {0, 1, 0, -1}, stepY[4] = {-1, 0, 1, 0};
    int wallX = state.world.party.mapX + stepX[state.world.party.direction];
    int wallY = state.world.party.mapY + stepY[state.world.party.direction];
    REQUIRE(square_has_foot(&state, wallX, wallY),
            "original Boris foot starts on its exact mirror wall");
    struct RngState_Compat expected = state.world.masterRng;
    int food = 1500 + F0732_COMBAT_RngRandom_Compat(&expected, 256),
        water = 1500 + F0732_COMBAT_RngRandom_Compat(&expected, 256);
    REQUIRE(open(&state, ord), "original Boris portrait input");
    REQUIRE(state.world.masterRng.seed == expected.seed &&
                state.world.party.champions[0].food == food &&
                state.world.party.champions[0].water == water,
            "source two food/water RNG draws");
    REQUIRE(state.world.party.champions[0].cell == state.world.party.direction,
            "first source champion cell");
    REQUIRE(state.world.lifecycle.champions[0]
                        .statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT] == baseLuck + 10 &&
                state.world.lifecycle.champions[0]
                        .statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MINIMUM] ==
                    luckMinimum + 10,
            "edition raw/clamped Luck plus original Rabbit foot, correct minimum");
    for (int i = 0; i < 16; ++i) {
        int n = raw.mirrorInventoryText[i] - 'A';
        REQUIRE(state.world.lifecycle.champions[0].skills20[i + 4].experience ==
                    (n ? 125UL << n : 0),
                "source hidden skills20");
    }
    for (int base = 0; base < 4; ++base) {
        unsigned long sum = 0;
        for (int hidden = 0; hidden < 4; ++hidden) {
            int n = raw.mirrorInventoryText[base * 4 + hidden] - 'A';
            sum += n ? 125UL << n : 0;
        }
        REQUIRE(state.world.lifecycle.champions[0].skills20[base].experience == sum,
                "base skill is exact sum of four hidden skills");
    }
    REQUIRE(M11_GameView_CancelMirrorCandidate(&state) && state.world.party.championCount == 0 &&
                direct_owners(&state, 0x2803) == 1,
            "cancel returns original foot to wall-only ownership");
    REQUIRE(square_has_foot(&state, wallX, wallY) &&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE,
            "cancel leaves exact wall owner and empty hand");
    REQUIRE(source(&state, "BORIS", &raw, &ord) && open(&state, ord) &&
                M11_GameView_ConfirmMirrorCandidate(&state, 0),
            "reopen and accept original Boris");
    REQUIRE(state.world.lifecycle.champions[0]
                    .statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT] == baseLuck + 10,
            "accepted Boris retains raw statistics");
    REQUIRE(direct_owners(&state, 0x2803) == 1,
            "accepted original foot has one floor/party/hand owner");
    REQUIRE(!square_has_foot(&state, wallX, wallY),
            "accept removes original foot from the exact mirror wall");
    REQUIRE(bare_hand_fountain(&state, strcmp(version, "amiga36-multi") == 0),
            "source fountain bare-hand edition policy preserves other champion state");
    /* Controlled pose at a real floor chest, then genuine pickup/slot
     * clicks. CHAMPION.C F0299:343-344 excludes MEDIA278 chest slots. */
    REQUIRE(take_original_chest(&state), "pointer pickup of original floor chest");
    REQUIRE(click(&state, 54, 14) && state.inventoryPanelActive && slot_click(&state, 9),
            "equip original chest in action hand");
    REQUIRE(state.v1OpenChestThing != THING_NONE && state.v1OpenChestSlotsValid,
            "actual chest panel owner");
    if (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) != THING_NONE)
        REQUIRE(slot_click(&state, 37), "store any outgoing original action-hand object");
    int footSlot = -1, empty = -1;
    for (int i = 0; i < CHAMPION_SLOT_COUNT; ++i)
        if (state.world.party.champions[0].inventory[i] == 0x2803)
            footSlot = i;
    REQUIRE(footSlot >= 0, "accepted original Rabbit's Foot slot");
    int footBox = M11_GameView_GetV1InventorySourceSlotBoxForChampionSlot(footSlot);
    for (int i = 0; i < 8; ++i)
        if (state.v1OpenChestSlots[i] == THING_NONE) {
            empty = i;
            break;
        }
    REQUIRE(empty >= 0 && slot_click(&state, footBox), "take original foot into leader hand");
    REQUIRE(state.world.lifecycle.champions[0]
                    .statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT] == baseLuck,
            "Amiga/Towns unequip restores raw Luck25");
    REQUIRE(slot_click(&state, 38 + empty) && state.v1OpenChestSlots[empty] == 0x2803,
            "put original foot in original chest");
    REQUIRE(direct_owners(&state, 0x2803) == 0 &&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == THING_NONE,
            "foot now owned only by live chest slot");
    REQUIRE(state.world.lifecycle.champions[0]
                    .statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT] == baseLuck,
            "MEDIA278 Rabbit's Foot does not apply in chest");
    unsigned short chest = state.v1OpenChestThing;
    REQUIRE(slot_click(&state, 9) &&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == chest,
            "pointer removes action-hand chest and commits F0334");
    unsigned short content = state.world.things->containers[THING_GET_INDEX(chest)].slot;
    int persistedFeet = 0;
    for (int guard = 0; guard < 4096 && content != THING_NONE && content != THING_ENDOFLIST;
         ++guard) {
        persistedFeet += (content & 0x3fff) == 0x2803;
        content = F0512_DUNGEON_GetThingNext_Compat(state.world.things, content);
    }
    REQUIRE(persistedFeet == 1 && direct_owners(&state, 0x2803) == 0,
            "canonical original container chain has exactly one foot after close");
    REQUIRE(slot_click(&state, 9) && state.v1OpenChestSlotsValid,
            "pointer reequips chest and reopens original contents");
    empty = -1;
    for (int i = 0; i < 8; ++i)
        if (state.v1OpenChestSlots[i] == 0x2803)
            empty = i;
    REQUIRE(empty >= 0 && slot_click(&state, 38 + empty) &&
                state.v1OpenChestSlots[empty] == THING_NONE,
            "remove persisted original foot from reopened chest");
    REQUIRE(direct_owners(&state, 0x2803) == 1 &&
                DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&state) == 0x2803,
            "foot transferred back to unique leader hand");
    REQUIRE(state.world.lifecycle.champions[0]
                    .statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT] == baseLuck,
            "MEDIA278 chest removal leaves Luck unchanged");
    REQUIRE(slot_click(&state, footBox) &&
                state.world.lifecycle.champions[0]
                        .statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT] == baseLuck + 10,
            "return original foot to inventory");
    M11_GameView_Shutdown(&state);
    M11_GameView_Init(&state);
    REQUIRE(start(&state, archive, version), "restart original Amiga/Towns for zero mana");
    REQUIRE(source(&state, "HALK", &raw, &ord) && raw.mana.current == 0 && open(&state, ord),
            "Halk genuine zero-mana candidate");
    REQUIRE(state.world.party.champions[0].mana.current == 0 &&
                state.world.party.champions[0].mana.maximum == 0,
            "Amiga/Towns zero mana preserved");
    unsigned short hp = state.world.party.champions[0].hp.maximum,
                   sta = state.world.party.champions[0].stamina.maximum;
    REQUIRE(M11_GameView_BeginMirrorCandidateReincarnateRename(&state) &&
                M11_GameView_ApplyMirrorCandidateRenameAscii(&state, 'H') &&
                M11_GameView_ApplyMirrorCandidateRenameAscii(&state, '\r'),
            "Amiga/Towns C161 rename");
    expected = state.world.masterRng;
    unsigned char stats[LIFECYCLE_STAT_COUNT][3];
    memcpy(stats, state.world.lifecycle.champions[0].statistics, sizeof(stats));
    for (int i = 0; i < 12; ++i) {
        int j = F0732_COMBAT_RngRandom_Compat(&expected, 7);
        ++stats[j][LIFECYCLE_STAT_CURRENT];
        ++stats[j][LIFECYCLE_STAT_MAXIMUM];
    }
    REQUIRE(M11_GameView_ApplyMirrorCandidateRenameCommand(
                &state, DM1_V1_RESURRECTION_RENAME_UI_COMMAND_OK_PC34_COMPAT),
            "accept Amiga/Towns C161");
    REQUIRE(state.world.party.champions[0].hp.maximum == hp &&
                state.world.party.champions[0].stamina.maximum == sta &&
                state.world.party.champions[0].mana.maximum == 0,
            "Amiga/Towns C161 does not apply CSB vital-halving");
    REQUIRE(state.world.masterRng.seed == expected.seed &&
                memcmp(stats, state.world.lifecycle.champions[0].statistics, sizeof(stats)) == 0,
            "Amiga/Towns C161 exact12 RNG/stat increments");
    for (int i = 0; i < 20; ++i)
        REQUIRE(state.world.lifecycle.champions[0].skills20[i].experience == 0,
                "C161 clears all skills");
    puts("PASS authentic Amiga/Towns source-policy recruitment/cancel/accept/C161");
    result = 0;
done:
    M11_GameView_Shutdown(&state);
    return result;
}

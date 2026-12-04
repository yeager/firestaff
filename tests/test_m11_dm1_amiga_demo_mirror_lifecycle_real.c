/* Original Amiga A20ED playable demo. Controlled source mirror approach
 * poses, actual M12-pinned graphics/DemoDun.dat and original starter items.
 * REVIVE.C F0280:174-270/295-351 MEDIA029; F0282:789-835;
 * CHAMPION.C F0299:343-344 MEDIA278 excludes Rabbit's Foot chest slots. */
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
                version, v, status ? status->matched : 0, status ? status->matchedPath : "",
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
        int hash_matches =
            strcmp(s->bootAssetMd5, M12_AssetStatus_GetVersionSourceMd5("dm1", v)) == 0;
        if (diagnostics)
            fprintf(stderr, "mirror-launch opened=%d boot_md5=%s expected=%s hash_matches=%d\n",
                    opened, s->bootAssetMd5, M12_AssetStatus_GetVersionSourceMd5("dm1", (size_t)v),
                    hash_matches);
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
static int open(M11_GameViewState *s, int ordinal)
{
    /* Amiga/Towns uses its native mirror renderer, not the PC34 material receipt.
     * CLIKVIEW C080's verified front-wall portrait hit remains (112,83). */
    return M11_GameView_GetFrontMirrorOrdinal(s) == ordinal && click(s, 112, 83) &&
           s->candidateMirrorPanelActive;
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
static int raw_stat(const struct ChampionState_Compat *raw, int stat)
{
    return (raw->mirrorSkillsText[2 * stat] - 'A') * 16 + raw->mirrorSkillsText[2 * stat + 1] - 'A';
}
static int source_items(M11_GameViewState *s, unsigned short *items, int *wx, int *wy)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    int dir = s->world.party.direction;
    *wx = s->world.party.mapX + dx[dir];
    *wy = s->world.party.mapY + dy[dir];
    unsigned short t =
        F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon, s->world.things, 0, *wx, *wy);
    int n = 0;
    for (int guard = 0; guard < 4096 && t != THING_NONE && t != THING_ENDOFLIST; ++guard) {
        int type = THING_GET_TYPE(t);
        if (type >= 5 && type <= 10 && THING_GET_CELL(t) == ((dir + 2) & 3)) {
            if (n >= 30)
                return -1;
            items[n++] = t;
        }
        t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t);
    }
    return n;
}
static int wall_has(M11_GameViewState *s, int x, int y, unsigned short wanted)
{
    unsigned short t =
        F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon, s->world.things, 0, x, y);
    for (int guard = 0; guard < 4096 && t != THING_NONE && t != THING_ENDOFLIST; ++guard) {
        if (t == wanted)
            return 1;
        t = F0512_DUNGEON_GetThingNext_Compat(s->world.things, t);
    }
    return 0;
}
int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM1_AMIGA_DEMO_ARCHIVE");
    struct stat st;
    if (!archive || stat(archive, &st)) {
        puts("SKIP authentic Amiga demo archive missing");
        return 77;
    }
    M11_GameViewState state;
    int result = 1;
    M11_GameView_Init(&state);
    REQUIRE(start(&state, archive, "amiga-demo-en"), "M12 pinned original demo startup");
    REQUIRE(state.world.dungeon->header.mapCount == 1 && state.world.dungeon->maps[0].width == 13 &&
                state.world.dungeon->maps[0].height == 15,
            "original demo dungeon shape");
    const char *names[] = {"HALK", "SYRA", "IAIDO"};
    const int ordinals[] = {1, 2, 14};
    for (int hero = 0; hero < 3; ++hero) {
        struct ChampionState_Compat raw;
        F0600_CHAMPION_InitEmpty_Compat(&raw);
        int ordinal, wx, wy;
        unsigned short items[30];
        REQUIRE(source(&state, names[hero], &raw, &ordinal) && ordinal == ordinals[hero],
                "actual demo approach text and C127 ordinal");
        int itemCount = source_items(&state, items, &wx, &wy);
        REQUIRE(itemCount > 0, "actual demo wall starter equipment");
        for (int i = 0; i < itemCount; ++i)
            REQUIRE(direct_owners(&state, items[i]) == 1 && wall_has(&state, wx, wy, items[i]),
                    "starter object initially belongs to original wall");
        int expectedCell = state.world.party.direction;
        for (int attempt = 0; attempt < 4; ++attempt) {
            int used = 0;
            for (int i = 0; i < hero; ++i)
                used |= state.world.party.champions[i].cell == expectedCell;
            if (!used)
                break;
            expectedCell = (expectedCell + 1) & 3;
        }
        struct RngState_Compat expected = state.world.masterRng;
        int food = 1500 + F0732_COMBAT_RngRandom_Compat(&expected, 256),
            water = 1500 + F0732_COMBAT_RngRandom_Compat(&expected, 256);
        REQUIRE(open(&state, ordinal), "actual demo portrait pointer input");
        struct ChampionState_Compat *c = &state.world.party.champions[hero];
        struct ChampionLifecycleState_Compat *life = &state.world.lifecycle.champions[hero];
        REQUIRE(state.world.masterRng.seed == expected.seed && c->food == food &&
                    c->water == water && life->food == food && life->water == water,
                "source food/water consume exact two RNG draws");
        REQUIRE(c->cell == expectedCell, "source first unused directional champion cell");
        /* HALK/SYRA/IAIDO's original starter equipment has no F0299 stat bonus.
         * Compare all seven current/max raw values and source minima independently. */
        for (int stat = 0; stat < 7; ++stat)
            REQUIRE(life->statistics[stat][LIFECYCLE_STAT_CURRENT] == raw_stat(&raw, stat) &&
                        life->statistics[stat][LIFECYCLE_STAT_MAXIMUM] == raw_stat(&raw, stat) &&
                        life->statistics[stat][LIFECYCLE_STAT_MINIMUM] == (stat ? 30 : 10),
                    "demo raw seven statistics and Luck minimum10");
        for (int i = 0; i < 16; ++i) {
            int n = raw.mirrorInventoryText[i] - 'A';
            REQUIRE(life->skills20[i + 4].experience == (n ? 125UL << n : 0),
                    "demo source hidden skills");
        }
        REQUIRE(M11_GameView_CancelMirrorCandidate(&state) &&
                    state.world.party.championCount == hero,
                "demo C162 cancels only tentative candidate");
        for (int i = 0; i < itemCount; ++i)
            REQUIRE(direct_owners(&state, items[i]) == 1 && wall_has(&state, wx, wy, items[i]),
                    "cancel preserves exact original wall ownership");
        REQUIRE(open(&state, ordinal), "reopen original demo portrait");
        if (hero == 0) {
            REQUIRE(raw.mana.current == 0 && c->mana.current == 0 && c->mana.maximum == 0,
                    "HALK genuine zero mana");
            unsigned short hp = c->hp.maximum, sta = c->stamina.maximum;
            unsigned char stats[7][3];
            memcpy(stats, life->statistics, sizeof(stats));
            REQUIRE(M11_GameView_BeginMirrorCandidateReincarnateRename(&state) &&
                        M11_GameView_ApplyMirrorCandidateRenameAscii(&state, 'H') &&
                        M11_GameView_ApplyMirrorCandidateRenameAscii(&state, '\r'),
                    "demo C161 rename input");
            expected = state.world.masterRng;
            for (int i = 0; i < 12; ++i) {
                int stat = F0732_COMBAT_RngRandom_Compat(&expected, 7);
                ++stats[stat][LIFECYCLE_STAT_CURRENT];
                ++stats[stat][LIFECYCLE_STAT_MAXIMUM];
            }
            REQUIRE(M11_GameView_ApplyMirrorCandidateRenameCommand(
                        &state, DM1_V1_RESURRECTION_RENAME_UI_COMMAND_OK_PC34_COMPAT),
                    "demo C161 acceptance");
            REQUIRE(c->hp.maximum == hp && c->stamina.maximum == sta && c->mana.maximum == 0 &&
                        c->mana.current == 0,
                    "demo C161 preserves vitals and zero mana");
            REQUIRE(state.world.masterRng.seed == expected.seed &&
                        memcmp(stats, life->statistics, sizeof(stats)) == 0,
                    "demo C161 exact12 RNG/stat increments");
            for (int i = 0; i < 20; ++i)
                REQUIRE(life->skills20[i].experience == 0, "demo C161 clears all20 skills");
        } else
            REQUIRE(M11_GameView_ConfirmMirrorCandidate(&state, 0),
                    "demo C160 accepts source candidate");
        for (int i = 0; i < itemCount; ++i)
            REQUIRE(direct_owners(&state, items[i]) == 1 && !wall_has(&state, wx, wy, items[i]),
                    "accept transfers unique original item from wall to party");
    }
    puts("PASS original A20ED demo HALK/SYRA/IAIDO source lifecycle");
    result = 0;
done:
    M11_GameView_Shutdown(&state);
    return result;
}

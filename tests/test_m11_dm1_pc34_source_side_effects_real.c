/* Original PC34 English dungeon: the six 2026-12-30 source audit fixes at
 * real squares and with real objects. Party poses are controlled; dungeon
 * records, creatures and graphics are the original ones.
 * CHAMPION.C F0299-F0302, MENU.C F0407 + MOVESENS.C F0267,
 * CLIKVIEW.C F0373/F0377. */
#include "m11_game_view.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#define REQUIRE(c, m) do { if (!(c)) { fprintf(stderr, "FAIL %d: %s\n", __LINE__, m); return 0; } } while (0)
static unsigned char frame[320 * 200];
static M11_GameViewState s;
static const char *archive;
static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
#define HERO s.world.party.champions[0]
#define LEADER DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&s)

static void click(int x, int y)
{
    M11_GameView_Draw(&s, frame, 320, 200);
    (void)M11_GameView_HandlePointerButton(&s, x, y, M11_DM1_MOUSE_MASK_LEFT);
    (void)M11_GameView_HandlePointerButtonRelease(&s, x, y, M11_DM1_MOUSE_MASK_LEFT);
    for (int i = 0; i < 4; ++i) (void)M11_GameView_PollDm1SourceCommands(&s);
}
static unsigned char square(int m, int x, int y)
{
    const struct DungeonMapDesc_Compat *map = &s.world.dungeon->maps[m];
    if (x < 0 || y < 0 || x >= map->width || y >= map->height) return 0;
    return s.world.dungeon->tiles[m].squareData[x * map->height + y];
}
static int plain_floor(int m, int x, int y)
{
    return (square(m, x, y) >> 5) == DUNGEON_ELEMENT_CORRIDOR &&
        !(square(m, x, y) & DUNGEON_SQUARE_MASK_THING_LIST);
}
/* A fresh game with Boris recruited at the original mirror. */
static int start(void)
{
    M11_GameView_Shutdown(&s);
    M11_GameView_Init(&s);
    REQUIRE(M11_GameView_StartDm1(&s, archive), "startup");
    s.world.party.mapIndex = s.world.partyMapIndex = s.world.newPartyMapIndex = 0;
    s.world.party.mapX = 14; s.world.party.mapY = 6; s.world.party.direction = 2;
    click(112, 83);
    click(130, 115);
    REQUIRE(s.world.party.championCount == 1, "recruit Boris");
    s.world.newPartyMapIndex = -1;
    return 1;
}
static int pose(int m, int x, int y, int d)
{
    struct TickResult_Compat r;
    memset(&r, 0, sizeof(r));
    s.world.party.mapX = x; s.world.party.mapY = y;
    (void)F0284_CHAMPION_SetPartyDirection_Compat(&s.world.party, d);
    s.world.party.mapIndex = m;
    if (m != s.world.partyMapIndex &&
        !F0003_WORLD_TransitionPartyMapWithResult_Compat(&s.world, m, &r)) return 0;
    s.world.newPartyMapIndex = -1;
    return 1;
}
static unsigned short original_weapon(int firstIcon, int lastIcon)
{
    for (int m = 0; m < s.world.dungeon->header.mapCount; ++m)
        for (int x = 0; x < s.world.dungeon->maps[m].width; ++x)
            for (int y = 0; y < s.world.dungeon->maps[m].height; ++y) {
                unsigned short t = F0511_DUNGEON_GetSquareFirstThing_Compat(
                    s.world.dungeon, s.world.things, m, x, y);
                for (int guard = 0; t != THING_NONE && t != THING_ENDOFLIST && guard < 64;
                     ++guard, t = F0512_DUNGEON_GetThingNext_Compat(s.world.things, t)) {
                    int icon;
                    if (THING_GET_TYPE(t) != THING_TYPE_WEAPON) continue;
                    icon = dm1_v1_dungeon_get_object_icon_index_pc34(s.world.things, t, 0);
                    if (icon < firstIcon || icon > lastIcon) continue;
                    if (!F0515_DUNGEON_UnlinkThingFromList_Compat(s.world.dungeon,
                            s.world.things, t, THING_ENDOFLIST, m, x, y)) return THING_NONE;
                    return (unsigned short)(t & 0x3fffu);
                }
            }
    return THING_NONE;
}
static int staff(void)
{
    unsigned short t;
    int base;
    REQUIRE(start(), "game");
    t = original_weapon(58, 66);
    REQUIRE(t != THING_NONE, "original staff or wand");
    base = HERO.mana.maximum;
    REQUIRE(DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(&s, t), "hold it");
    click(32, 18);
    REQUIRE((HERO.inventory[CHAMPION_SLOT_ACTION_HAND] & 0x3fffu) == t, "status hand takes it");
    REQUIRE(HERO.mana.maximum > base, "mana bonus");
    printf("staff %04x mana %d to %d\n", t, base, HERO.mana.maximum);
    click(32, 18);
    REQUIRE((LEADER & 0x3fffu) == t && HERO.mana.maximum == base, "bonus leaves with it");
    click(32, 18);
    REQUIRE(HERO.mana.maximum > base && M11_GameView_DropItem(&s) &&
            HERO.mana.maximum == base, "drop key removes bonus");
    return 1;
}
static int rope(void)
{
    int tried = 0;
    REQUIRE(start(), "game");
    for (int m = 1; m < s.world.dungeon->header.mapCount; ++m)
        for (int x = 0; x < s.world.dungeon->maps[m].width; ++x)
            for (int y = 0; y < s.world.dungeon->maps[m].height; ++y)
                for (int d = 0; d < 4; ++d) {
                    int px = x - dx[d], py = y - dy[d], hp;
                    unsigned char sq = square(m, x, y);
                    if ((sq >> 5) != DUNGEON_ELEMENT_PIT || !(sq & 8) ||
                        !plain_floor(m, px, py) || tried >= 6) continue;
                    if (tried && !start()) return 0;
                    REQUIRE(pose(m, px, py, d), "stand at the pit");
                    hp = HERO.hp.current;
                    ++tried;
                    REQUIRE(M11_GameView_TriggerNonMeleeActionByIndex(&s, 0,
                        DM1_ACTION_CLIMB_DOWN), "climb down");
                    printf("rope map %d (%d,%d) to map %d (%d,%d), %d active groups\n",
                        m, px, py, s.world.party.mapIndex, s.world.party.mapX,
                        s.world.party.mapY, s.world.creatureAICount);
                    REQUIRE(s.world.party.mapIndex != m &&
                        s.world.partyMapIndex == s.world.party.mapIndex &&
                        s.world.newPartyMapIndex == -1, "entered the level below");
                    REQUIRE(!s.world.pc34NativeTimelineFault && s.world.creatureAICount > 0,
                        "creatures on the new level are active");
                    for (int g = 0; g < s.world.creatureAICount; ++g)
                        REQUIRE(s.world.creatureAI[g].groupMapIndex == s.world.party.mapIndex,
                            "no active group is left from the level above");
                    REQUIRE(HERO.hp.current >= hp, "no fall damage");
                    for (int i = 0; i < 20; ++i) (void)M11_GameView_AdvanceIdleTick(&s);
                    REQUIRE(!s.world.pc34NativeTimelineFault, "time continues");
                    x = s.world.dungeon->maps[m].width; /* next level */
                    y = s.world.dungeon->maps[m].height;
                    break;
                }
    REQUIRE(tried > 1, "original pits");
    return 1;
}
/* The stairs key leaves the same world as turning on the stairs
 * (CLIKMENU.C F0365:167-170), at every original stairs square. */
static int stairs_key(void)
{
    int checked = 0;
    REQUIRE(start(), "game");
    for (int m = 0; m < s.world.dungeon->header.mapCount; ++m)
        for (int x = 0; x < s.world.dungeon->maps[m].width; ++x)
            for (int y = 0; y < s.world.dungeon->maps[m].height; ++y) {
                struct PartyState_Compat party[2];
                uint32_t hash[2] = {0, 0};
                if ((square(m, x, y) >> 5) != DUNGEON_ELEMENT_STAIRS || checked >= 4) continue;
                for (int turn = 0; turn < 2; ++turn) {
                    if (!start()) return 0;
                    REQUIRE(pose(m, x, y, 0), "stand on the stairs");
                    REQUIRE(M11_GameView_HandleInput(&s, turn ? M12_MENU_INPUT_TURN_LEFT
                        : M12_MENU_INPUT_USE_STAIRS) == M11_GAME_INPUT_REDRAW, "stairs input");
                    party[turn] = s.world.party;
                    REQUIRE(s.world.party.mapIndex != m && !s.world.pc34NativeTimelineFault &&
                        s.world.partyMapIndex == s.world.party.mapIndex, "changed level");
                    REQUIRE(F0891_ORCH_WorldHash_Compat(&s.world, &hash[turn]), "hash");
                }
                printf("stairs map %d (%d,%d) to map %d (%d,%d)\n", m, x, y,
                    party[0].mapIndex, party[0].mapX, party[0].mapY);
                REQUIRE(hash[0] == hash[1] && party[0].mapX == party[1].mapX &&
                    party[0].mapY == party[1].mapY && party[0].direction == party[1].direction,
                    "same world as turning");
                ++checked;
                x = s.world.dungeon->maps[m].width; /* next level */
                break;
            }
    REQUIRE(checked > 1, "original stairs");
    return 1;
}
static int illusory_wall(void)
{
    int tried = 0;
    REQUIRE(start(), "game");
    for (int m = 0; m < s.world.dungeon->header.mapCount; ++m)
        for (int x = 0; x < s.world.dungeon->maps[m].width; ++x)
            for (int y = 0; y < s.world.dungeon->maps[m].height; ++y)
                for (int d = 0; d < 4; ++d) {
                    unsigned char sq = square(m, x, y);
                    unsigned short t;
                    int before, imaginary = sq & 1;
                    if ((sq >> 5) != DUNGEON_ELEMENT_FAKEWALL || (sq & 4) ||
                        !plain_floor(m, x - dx[d], y - dy[d]) || tried >= 4) continue;
                    if (tried && !start()) return 0;
                    ++tried;
                    REQUIRE(pose(m, x - dx[d], y - dy[d], d), "face the wall");
                    t = original_weapon(4, 53);
                    REQUIRE(t != THING_NONE &&
                        DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(&s, t), "hold an item");
                    before = s.world.projectiles.count;
                    click(100, 80);
                    printf("fake wall map %d (%d,%d) illusory %d thrown %d\n", m, x, y,
                        imaginary, LEADER == THING_NONE);
                    REQUIRE((LEADER == THING_NONE) == imaginary, "only an illusory wall lets it through");
                    REQUIRE(s.world.projectiles.count == before + imaginary, "projectile");
                    x = s.world.dungeon->maps[m].width;
                    y = s.world.dungeon->maps[m].height;
                    break;
                }
    REQUIRE(tried > 0, "original fake walls");
    return 1;
}
/* Drop a real item at a real creature's feet, then click the drawn item. */
static int pickup(int underCreature)
{
    REQUIRE(start(), "game");
    for (int m = 1; m < s.world.dungeon->header.mapCount; ++m) {
        if (!pose(m, 0, 0, 0)) continue;
        for (int g = 0; g < s.world.creatureAICount; ++g) {
            const struct CreatureAIState_Compat *ai = &s.world.creatureAI[g];
            unsigned short group = (unsigned short)((THING_TYPE_GROUP << 10) | ai->reserved0);
            unsigned short attributes, item, raw;
            unsigned cells;
            int gx = ai->groupMapX, gy = ai->groupMapY;
            if (!dm1_v1_dungeon_get_creature_attributes_f0144_pc34(s.world.things, group, &attributes) ||
                F0264_DM1_MOVE_IsLevitating_Compat(THING_TYPE_GROUP, attributes) ||
                (square(m, gx, gy) >> 5) != DUNGEON_ELEMENT_CORRIDOR) continue;
            cells = (unsigned)ai->groupCells & 0xffu;
            for (int d = 0; d < 4; ++d)
                for (int view = 2; view < 4; ++view) {
                    M11_Dm1F0115FloorItemRuntimeCaptureReceipt r;
                    int cell = (d + view) & 3;
                    if (!plain_floor(m, gx - dx[d], gy - dy[d]) ||
                        s.world.things->groups[ai->reserved0].count != 0 ||
                        (cells != 0xff && (int)(cells & 3) != cell)) continue;
                    if (!pose(m, gx - dx[d], gy - dy[d], d)) continue;
                    item = original_weapon(4, 53);
                    REQUIRE(item != THING_NONE, "original item");
                    raw = (unsigned short)(item | (cell << 14));
                    if (!underCreature)
                        REQUIRE(F0515_DUNGEON_UnlinkThingFromList_Compat(s.world.dungeon,
                            s.world.things, group, THING_ENDOFLIST, m, gx, gy), "remove creature");
                    REQUIRE(F0514_DUNGEON_LinkThingToList_Compat(s.world.dungeon,
                        s.world.things, raw, THING_ENDOFLIST, m, gx, gy), "place item");
                    M11_GameView_Draw(&s, frame, 320, 200);
                    memset(&r, 0, sizeof(r));
                    M11_GameView_GetDm1F0115FloorItemRuntimeCaptureReceipt(&r);
                    REQUIRE(r.valid && r.presentation.floorItemLane, "item is drawn");
                    click(r.presentation.destinationX + r.presentation.destinationW / 2,
                          r.presentation.destinationY + r.presentation.destinationH / 2);
                    printf("pickup map %d creature type %d present %d taken %d\n", m,
                        ai->creatureType, underCreature, LEADER != THING_NONE);
                    REQUIRE((LEADER == THING_NONE) == underCreature,
                        "a creature on the cell protects the item");
                    return 1;
                }
        }
    }
    REQUIRE(0, "original single ground creature with open floor before it");
}
/* REVIVE.C F0280/F0282 around the original champion mirrors: the movement
 * clock starts on acceptance, C162 leaves an empty party without a caster and
 * a second mirror closes the acting champion's menu. */
static int mirrors(void)
{
    unsigned int clock;
    int second = 0;
    M11_GameView_Shutdown(&s);
    M11_GameView_Init(&s);
    REQUIRE(M11_GameView_StartDm1(&s, archive), "startup");
    REQUIRE(pose(0, 14, 6, 2), "face Boris");
    for (int i = 0; i < 6; ++i) (void)M11_GameView_AdvanceIdleTick(&s);
    clock = s.lastPartyMovementTick;
    REQUIRE(clock != s.world.gameTick, "time has passed");
    click(112, 83);
    REQUIRE(s.candidateMirrorPanelActive && s.lastPartyMovementTick == clock,
        "opening a mirror keeps the movement clock");
    REQUIRE(M11_GameView_CancelMirrorCandidate(&s) && !s.world.party.championCount &&
        s.world.party.activeChampionIndex == -1 && !s.spellPanelOpen &&
        s.lastPartyMovementTick == clock, "cancel leaves no leader or caster");
    click(112, 83);
    for (int i = 0; i < 3; ++i) (void)M11_GameView_AdvanceIdleTick(&s);
    click(130, 115);
    REQUIRE(s.world.party.championCount == 1 && !s.candidateMirrorPanelActive &&
        s.lastPartyMovementTick + 1 >= s.world.gameTick, "acceptance starts the clock");
    for (int x = 1; x < s.world.dungeon->maps[0].width && !second; ++x)
        for (int y = 1; y < s.world.dungeon->maps[0].height && !second; ++y)
            for (int d = 0; d < 4 && !second; ++d) {
                if ((square(0, x, y) >> 5) != DUNGEON_ELEMENT_CORRIDOR || (x == 14 && y == 6) ||
                    (square(0, x + dx[d], y + dy[d]) >> 5) != DUNGEON_ELEMENT_WALL ||
                    !pose(0, x, y, d)) continue;
                M11_GameView_Draw(&s, frame, 320, 200);
                REQUIRE(M11_GameView_SetActingChampion(&s, 0) && s.actingChampionOrdinal == 1,
                    "Boris acts");
                if (!M11_GameView_SelectFrontMirrorCandidate(&s)) continue;
                second = 1;
                printf("second mirror (%d,%d) direction %d\n", x, y, d);
            }
    REQUIRE(second && s.world.party.championCount == 2 && !s.actingChampionOrdinal,
        "the second mirror closes the action menu");
    REQUIRE(M11_GameView_CancelMirrorCandidate(&s) && s.world.party.championCount == 1 &&
        !s.actingChampionOrdinal && s.world.party.activeChampionIndex == 0 &&
        s.spellPanelOpen, "cancel keeps leader and caster, menu stays closed");
    return 1;
}
int main(void)
{
    struct stat st;
    int ok = 1;
    archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    if (!archive || stat(archive, &st)) return 77;
    M11_GameView_Init(&s);
    ok &= staff(); ok &= rope(); ok &= stairs_key(); ok &= illusory_wall();
    ok &= pickup(1); ok &= pickup(0);
    ok &= mirrors();
    M11_GameView_Shutdown(&s);
    if (!ok) return 1;
    puts("PASS original PC34 dungeon: staff, rope, stairs key, illusory wall, creature pickup and mirrors");
    return 0;
}

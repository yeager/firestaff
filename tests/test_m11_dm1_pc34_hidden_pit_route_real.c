/* Authentic PC34 map-11 hidden-pit route through production M11 movement.
 * The party is recruited from the original Hall mirror, then relocated to a
 * controlled map-11 start pose. The fixture does not patch dungeon tiles or
 * Thing records; production sensor/movement code owns their live mutations. */
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "memory_sensor_execution_pc34_compat.h"
#include "dm1_v1_floor_pit_pc34_compat.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"
#include "dm1_v1_location_after_level_change_f0154_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>

static void idle(M11_GameViewState* state, int count)
{
    int i;
    for (i = 0; i < count; ++i) (void)M11_GameView_AdvanceIdleTick(state);
}

static int input(M11_GameViewState* state, M12_MenuInput command)
{
    if (M11_GameView_HandleInput(state, command) == M11_GAME_INPUT_IGNORED)
        return 0;
    idle(state, 5);
    return 1;
}

static int recruit_original_hall_champion(M11_GameViewState* state)
{
    static const M12_MenuInput route[] = {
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
    size_t i;
    idle(state, 5);
    for (i = 0; i < sizeof(route) / sizeof(route[0]); ++i)
        if (!input(state, route[i])) return 0;
    if (M11_GameView_HandlePointerButton(state, 112, 83,
            M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_IGNORED ||
        !state->candidateMirrorPanelActive || state->candidateMirrorOrdinal != 5)
        return 0;
    if (M11_GameView_HandlePointerButton(state, 130, 115,
            M11_DM1_MOUSE_MASK_LEFT) == M11_GAME_INPUT_IGNORED ||
        state->world.party.championCount != 1)
        return 0;
    return 1;
}

static int set_controlled_pose(M11_GameViewState* state, int map, int x, int y,
                               int direction)
{
    if (!state || !state->world.dungeon || map < 0 ||
        map >= (int)state->world.dungeon->header.mapCount ||
        x < 0 || y < 0 || x >= state->world.dungeon->maps[map].width ||
        y >= state->world.dungeon->maps[map].height) return 0;
    state->world.party.mapIndex = map;
    state->world.party.mapX = x;
    state->world.party.mapY = y;
    state->world.party.direction = direction;
    state->world.partyMapIndex = map;
    state->world.newPartyMapIndex = map;
    return 1;
}

static int expected_fall_destination(const struct DungeonDatState_Compat* dungeon,
                                     int* outMap, int* outX, int* outY)
{
    DM1_V1_DungeonMapDescriptorF0154Pc34 maps[DUNGEON_MAX_MAPS];
    int x = 10;
    int y = 26;
    int map = -1;
    int i;
    if (!dungeon || !outMap || !outX || !outY ||
        dungeon->header.mapCount > DUNGEON_MAX_MAPS) return 0;
    for (i = 0; i < (int)dungeon->header.mapCount; ++i) {
        maps[i].sourceLevel = dungeon->maps[i].level;
        maps[i].offsetMapX = dungeon->maps[i].offsetMapX;
        maps[i].offsetMapY = dungeon->maps[i].offsetMapY;
        maps[i].width = dungeon->maps[i].width;
        maps[i].height = dungeon->maps[i].height;
    }
    /* ReDMCSB DUNGEON.C F0154:1508-1557 joins the +1 level map by global
     * OffsetMapX/Y coordinates, then rebases to the destination map. */
    if (!F0154_DUNGEON_GetLocationAfterLevelChange(
            maps, dungeon->header.mapCount, 11, 1, &x, &y, &map)) return 0;
    *outMap = map;
    *outX = x;
    *outY = y;
    return 1;
}

int main(void)
{
    const char* archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    M11_GameViewState state;
    struct DungeonMapTiles_Compat* map11;
    unsigned char pitBefore[4];
    unsigned short hpBefore;
    int expectedMap, expectedX, expectedY;
    struct SensorOnSquare_Compat sensors[SENSOR_ENUM_CAPACITY];
    int sensorCount;
    unsigned int sensorTargets = 0;
    int i;

    if (!archive || !archive[0]) {
        puts("SKIP: FIRESTAFF_DM1_PC34_ARCHIVE is not selected");
        return 77;
    }
    {
        FILE* media = fopen(archive, "rb");
        if (!media) {
            puts("SKIP: original PC34 archive is unavailable");
            return 77;
        }
        fclose(media);
    }
    M11_GameView_Init(&state);
    if (!M11_GameView_StartDm1(&state, archive) || !state.world.dungeon ||
        !state.world.things || state.world.dungeon->header.mapCount <= 11 ||
        !state.world.dungeon->tilesLoaded) {
        fputs("authenticated PC34 campaign map 11 did not load\n", stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    if (!expected_fall_destination(state.world.dungeon,
                                   &expectedMap, &expectedX, &expectedY) ||
        expectedMap != 12 || expectedX != 5 || expectedY != 16) {
        fputs("ReDMCSB F0154 source-offset join for level-11 pit drifted\n", stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    if (!recruit_original_hall_champion(&state)) {
        fputs("original Hall route did not recruit its source champion\n", stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }

    /* ReDMCSB DEFS.H:1025-1027 defines imaginary/invisible/open pit bits.
     * MOVESENS.C F0273:1210-1230 walks the raw square Thing chain;
     * F0276:1553-1689 admits the authentic C003 party sensor. F0267:538-606
     * resolves open non-imaginary pits, applies 20 damage, and transitions
     * down one level. PC34 raw map flags: pit type plus 0x04 marks the dormant
     * hidden pit; C003 TOGGLE sensors open it by adding 0x08. This controlled
     * start pose is a test seam, not a claim that the campaign route to level
     * 11 has been played end-to-end. */
    map11 = &state.world.dungeon->tiles[11];
    for (i = 0; i < 4; ++i) {
        const int offset = (10 * state.world.dungeon->maps[11].height) + 26 + i;
        pitBefore[i] = map11->squareData[offset];
        if (((pitBefore[i] & DUNGEON_SQUARE_MASK_TYPE) >> 5) !=
                DUNGEON_ELEMENT_PIT || pitBefore[i] != 0x44) {
            fputs("authentic level-11 dormant hidden-pit raw square drifted\n", stderr);
            M11_GameView_Shutdown(&state);
            return 1;
        }
    }
    sensorCount = F0717_SENSOR_EnumerateOnSquare_Compat(
        state.world.dungeon, state.world.things, 11, 12, 25, sensors);
    if (sensorCount != 4) {
        fprintf(stderr, "level-11 source plate sensor count %d (expected 4)\n",
                sensorCount);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    for (i = 0; i < sensorCount; ++i) {
        const struct DungeonSensor_Compat* sensor =
            &state.world.things->sensors[sensors[i].sensorIndex];
        if (sensors[i].sensorType != DM1_SENSOR_FLOOR_PARTY ||
            sensors[i].targetMapX != 10 || sensors[i].targetMapY < 26 ||
            sensors[i].targetMapY > 29 ||
            sensor->effect != DM1_EFFECT_TOGGLE) {
            fputs("authentic source plate does not toggle its hidden-pit target\n", stderr);
            M11_GameView_Shutdown(&state);
            return 1;
        }
        sensorTargets |= 1u << (sensors[i].targetMapY - 26);
    }
    if (sensorTargets != 0x0fu) {
        fputs("authentic source plate target set is incomplete\n", stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    if (!set_controlled_pose(&state, 11, 12, 24, 2)) {
        fputs("could not establish controlled approach pose\n", stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    hpBefore = state.world.party.champions[0].hp.current;
    if (!input(&state, M12_MENU_INPUT_UP)) {
        fputs("ordinary input did not step onto the authentic C003 plate\n", stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    if (state.world.party.mapIndex != 11 || state.world.party.mapX != 12 ||
        state.world.party.mapY != 25 || state.world.party.direction != 2) {
        fputs("ordinary input did not land on the authentic C003 plate square\n", stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    for (i = 0; i < 4; ++i) {
        const unsigned char opened = map11->squareData[
            (10 * state.world.dungeon->maps[11].height) + 26 + i];
        if (opened != 0x4c || !dm1_v1_floor_pit_square_uses_invisible_pc34(opened)) {
            fprintf(stderr, "C003 did not open/classify hidden pit %d: raw=0x%02x\n",
                    i, opened);
            M11_GameView_Shutdown(&state);
            return 1;
        }
    }

    /* From the authentic plate, take the production corridor to hidden pit
     * (10,26): forward one tile, then right twice while facing south. */
    if (!input(&state, M12_MENU_INPUT_UP) ||
        !input(&state, M12_MENU_INPUT_STRAFE_RIGHT) ||
        !input(&state, M12_MENU_INPUT_STRAFE_RIGHT)) {
        fputs("ordinary movement route to the opened hidden pit was rejected\n", stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    printf("hidden-pit fall result: map=%d pose=(%d,%d) hp=%u->%u\n",
           state.world.party.mapIndex, state.world.party.mapX,
           state.world.party.mapY, hpBefore,
           (unsigned)state.world.party.champions[0].hp.current);
    if (state.world.party.mapIndex != expectedMap ||
        state.world.party.mapX != expectedX || state.world.party.mapY != expectedY) {
        fputs("F0267 pit fall missed the F0154 source-offset destination\n", stderr);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    if ((int)hpBefore - (int)state.world.party.champions[0].hp.current != 20) {
        fprintf(stderr, "F0267 pit damage was %d HP (expected 20)\n",
                (int)hpBefore - (int)state.world.party.champions[0].hp.current);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    for (i = 0; i < 4; ++i) {
        const unsigned char unchanged = map11->squareData[
            (10 * state.world.dungeon->maps[11].height) + 26 + i];
        if (unchanged != 0x4c || !dm1_v1_floor_pit_square_uses_invisible_pc34(unchanged)) {
            fputs("opened hidden-pit source bytes changed during the fall\n", stderr);
            M11_GameView_Shutdown(&state);
            return 1;
        }
    }
    M11_GameView_Shutdown(&state);
    puts("PASS: authentic PC34 C003 opens invisible pits; ordinary M11 movement falls through with damage");
    return 0;
}

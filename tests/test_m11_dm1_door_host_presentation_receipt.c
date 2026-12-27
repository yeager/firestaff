#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char* archivePath = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    M11_GameViewState state;
    M11_Dm1DoorHostPresentationReceipt receipt;
    unsigned char framebuffer[320 * 200];

    if (!archivePath || !archivePath[0]) {
        puts("skip: FIRESTAFF_DM1_PC34_ARCHIVE is not set");
        return 77;
    }
    M11_GameView_Init(&state);
    if (!M11_GameView_StartDm1(&state, archivePath)) {
        fprintf(stderr, "could not start DM1 from PC34 archive: %s\n", archivePath);
        M11_GameView_Shutdown(&state);
        return 1;
    }
    {
        /* Original PC34 map0 C008 at party square (1,3) targets the split
         * door (1,2). ReDMCSB MOVESENS.C F0276:1710-1714 requires party
         * possession of sensor data 27; DEFS.H C027 is the Firestaff. */
        const int map = 0, x = 1, y = 2;
        const int h = state.world.dungeon->maps[map].height;
        unsigned short doorThing = F0511_DUNGEON_GetSquareFirstThing_Compat(
            state.world.dungeon, state.world.things, map, x, y);
        unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
            state.world.dungeon, state.world.things, map, 1, 3);
        int possessionSensor = 0;
        if (state.world.dungeon->tiles[map].squareData[x*h+y] != 0x9cu ||
            doorThing != 0x006bu ||
            state.world.things->doors[doorThing & 0x3ffu].vertical != 0 ||
            state.world.things->doors[doorThing & 0x3ffu].button != 0 ||
            state.world.things->doors[doorThing & 0x3ffu].ornamentOrdinal != 1) {
            fputs("original PC34 map0 split door changed\n", stderr);
            M11_GameView_Shutdown(&state);
            return 1;
        }
        for (int link = 0; link < 16 && thing != THING_ENDOFLIST &&
             thing != THING_NONE; ++link) {
            if (((thing >> 10) & 15u) == THING_TYPE_SENSOR) {
                const struct DungeonSensor_Compat* sensor =
                    &state.world.things->sensors[thing & 0x3ffu];
                possessionSensor |= thing == 0x0e12u &&
                    sensor->sensorType == 8 && sensor->sensorData == 27 &&
                    sensor->targetMapX == 1 && sensor->targetMapY == 2 &&
                    sensor->effect == 0;
            }
            thing = F0512_DUNGEON_GetThingNext_Compat(state.world.things, thing);
        }
        if (!possessionSensor) {
            fputs("original PC34 split door possession sensor changed\n", stderr);
            M11_GameView_Shutdown(&state);
            return 1;
        }
    }
    memset(framebuffer, 0, sizeof(framebuffer));
    if (!M11_GameView_ProbeDrawDm1CenterDoorHostReceipt(
            &state, framebuffer, 320, 200)) {
        fprintf(stderr, "real PC34 center-door material draw failed\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }
    memset(&receipt, 0, sizeof(receipt));
    M11_GameView_GetDm1DoorHostPresentationReceipt(&receipt);
    if (!receipt.valid || receipt.depthIndex != 0 || receipt.doorState != 4 ||
        !receipt.panelVisible || receipt.frameCount != 3 || receipt.blitCount != 4 ||
        receipt.graphicsId[0] != 91 || receipt.graphicsId[1] != 87 ||
        receipt.graphicsId[2] != 87 || receipt.graphicsId[3] != 248 ||
        receipt.width[3] != 96 || receipt.height[3] != 86) {
        fprintf(stderr, "real PC34 center-door receipt incomplete\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }
    M11_GameView_Shutdown(&state);
    puts("ok: real PC34 F0111 center-door material uses mounted dungeon wallset");
    return 0;
}

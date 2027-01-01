#include "m11_game_view.h"

#include <stdio.h>
#include <string.h>

static int check_pc34_bones_name(M11_GameViewState *state)
{
    struct DungeonThings_Compat things;
    unsigned char junk[4] = {0, 0, 5, 0x80};
    unsigned short thing = (unsigned short)(THING_TYPE_JUNK << 10);
    char name[64];
    int ok = 0;

    memset(&things, 0, sizeof(things));
    things.loaded = 1;
    things.rawThingData[THING_TYPE_JUNK] = junk;
    things.thingCounts[THING_TYPE_JUNK] = 1;
    state->world.things = &things;
    strcpy(state->sourceId, "dm1");
    strcpy(state->bootAssetMd5, "fa6b1aa29e191418713bf2cda93d962e");
    state->dm1ObjectNameTableValid = 1;
    strcpy(state->dm1ObjectNames[147], "BONES");
    memcpy(state->world.party.champions[2].name, "ALEX", 5);
    memcpy(state->world.party.champions[3].name, "12345678", 8);

    /* F0034 uses the junk charge as the champion index and inserts no space. */
    if (!DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(state, thing) ||
        !DM1_V1_M11Runtime_GetLeaderHandObjectNamePc34Compat(state, name, sizeof(name)) ||
        strcmp(name, "ALEXBONES") != 0) goto done;
    junk[3] = 0xc0;
    if (!DM1_V1_M11Runtime_GetLeaderHandObjectNamePc34Compat(state, name, sizeof(name)) ||
        strcmp(name, "12345678BONES") != 0) goto done;
    if (!DM1_V1_M11Runtime_GetLeaderHandObjectNamePc34Compat(state, name, 5) ||
        strcmp(name, "1234") != 0) goto done;
    state->dm1ObjectNameTableValid = 0;
    if (DM1_V1_M11Runtime_GetLeaderHandObjectNamePc34Compat(state, name, sizeof(name)) ||
        name[0] != '\0') goto done;
    state->dm1ObjectNameTableValid = 1;
    strcpy(state->bootAssetMd5, "other-edition");
    if (!DM1_V1_M11Runtime_GetLeaderHandObjectNamePc34Compat(state, name, sizeof(name)) ||
        strcmp(name, "12345678BONES") != 0) goto done;
    /* Atari ST 1.2 English puts a space between them. */
    strcpy(state->bootAssetMd5, "9ce2eaf7a9e78620e3f17594437caffa");
    if (!DM1_V1_M11Runtime_GetLeaderHandObjectNamePc34Compat(state, name, sizeof(name)) ||
        strcmp(name, "12345678 BONES") != 0) goto done;
    ok = 1;
done:
    state->world.things = NULL;
    return ok;
}

int main(void)
{
    M11_GameViewState state;
    char name[64];
    unsigned short weapon = (unsigned short)(5u << 10); /* PC34 weapon type. */

    M11_GameView_Init(&state);
    state.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    if (!DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(&state, weapon)) {
        fprintf(stderr, "failed to seed DM1 leader hand\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }
    state.active = 1;
    if (M11_GameView_HandlePointerMove(&state, 120, 80) !=
            M11_GAME_INPUT_REDRAW) {
        fprintf(stderr, "held DM1 object did not invalidate the cursor frame\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }
    memset(name, 'X', sizeof(name));
    name[sizeof(name) - 1] = '\0';
    if (DM1_V1_M11Runtime_GetLeaderHandObjectNamePc34Compat(
            &state, name, (int)sizeof(name)) != 0 || name[0] != '\0') {
        fprintf(stderr, "DM1 name fallback escaped without M564\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }
    if (!check_pc34_bones_name(&state)) {
        fprintf(stderr, "DM1 PC34 F0034 champion bones name mismatch\n");
        M11_GameView_Shutdown(&state);
        return 1;
    }
    M11_GameView_Shutdown(&state);
    puts("ok: dm1 source item names fail closed without M564");
    return 0;
}

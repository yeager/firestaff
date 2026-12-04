/* Controlled source-unit, NOT original-media evidence. Antagonistic pending
 * damage cannot be created naturally inside the original HoC C040 modal.
 * MENU.C F0390:751-754 gates on G0299 party candidate ordinal, not portrait0. */
#include "m11_game_view.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include <stdio.h>
#include <string.h>
#define CHECK(c,m) do {if(!(c)){fprintf(stderr,"FAIL %s\n",m);goto cleanup;}}while(0)
int main(void)
{
    M11_GameViewState s;
    int result=1;
    struct DungeonDatState_Compat dungeon={0};
    struct DungeonMapDesc_Compat map={0};
    struct DungeonMapTiles_Compat tile={0};
    struct DungeonThings_Compat things={0};
    unsigned char square=0x20;
    M11_GameView_Init(&s);
    map.width=map.height=1;dungeon.loaded=1;dungeon.header.mapCount=1;dungeon.maps=&map;
    tile.squareData=&square;tile.squareCount=1;dungeon.tiles=&tile;dungeon.tilesLoaded=1;things.loaded=1;
    s.active=1;s.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;snprintf(s.sourceId,sizeof(s.sourceId),"dm1");
    s.world.dungeon=&dungeon;s.world.things=&things;s.world.party.mapIndex=0;s.world.partyMapIndex=0;
    s.world.newPartyMapIndex=0;s.world.party.championCount=2;s.world.party.activeChampionIndex=0;
    for(int i=0;i<2;i++) {
        struct ChampionState_Compat *c=&s.world.party.champions[i];
        c->present=1;c->hp.current=c->hp.maximum=100;c->stamina.current=c->stamina.maximum=500;
        c->direction=0;c->directionMaximumDamageReceived=2;c->maximumDamageReceived=(unsigned char)(5+i);
        for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++)c->inventory[slot]=THING_NONE;
    }
    s.candidateMirrorPanelActive=1;s.candidateMirrorOrdinal=0;s.candidateMirrorPartyIndex=0;
    CHECK(M11_GameView_AdvanceIdleTick(&s)!=M11_GAME_INPUT_IGNORED&&s.world.gameTick==1,
        "ordinary M11 idle reaches the live non-cadence F0390 adapter");
    CHECK(s.world.party.champions[0].maximumDamageReceived==5&&s.world.party.champions[1].maximumDamageReceived==6&&
        s.world.party.champions[1].direction==0&&s.world.party.champions[1].directionMaximumDamageReceived==2,
        "portrait0 still owns party candidate1: no pending maximum is cleared or direction consumed");
    /* Controlled fixture transition, not a claimed original cancellation. */
    s.candidateMirrorPanelActive=0;s.candidateMirrorOrdinal=-1;s.candidateMirrorPartyIndex=-1;
    CHECK(M11_GameView_AdvanceIdleTick(&s)!=M11_GAME_INPUT_IGNORED&&s.world.gameTick==2,
        "a later real idle exercises the same adapter without the modal gate");
    CHECK(s.world.party.champions[0].direction==0&&s.world.party.champions[1].direction==2&&
        s.world.party.champions[0].maximumDamageReceived==0&&s.world.party.champions[1].maximumDamageReceived==0,
        "the ungated control consumes maxima and turns only the non-leader exactly once");
    puts("PASS controlled M11 candidate-party gate with portrait0 and ungated positive control");
    result=0;
cleanup:
    /* Release the owned audio registration before this stack state expires;
     * the stack-backed world fixture is deliberately not passed to Free. */
    M11_Audio_Shutdown(&s.audioState);
    return result;
}

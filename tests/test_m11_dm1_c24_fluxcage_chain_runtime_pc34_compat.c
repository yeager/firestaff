/* Source-only synthetic owner regression, no original-media parity claim.
 * PROJEXPL.C F0224:977-994 appends every cage; TIMELINE.C:1906-1916
 * expires its exact Thing even when ordinary list topology later changes. */
#define main unused_action_fixture_main
#include "test_m11_action_stamina_runtime_pc34_compat.c"
#undef main
#include "dm1_v1_viewport_runtime_materialization_pc34_compat.h"

static int check_c24(int condition,const char* label)
{
    if(!condition) fprintf(stderr,"FAIL: %s\n",label);
    return condition;
}
int main(void)
{
    static M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[1];
    struct DungeonMapTiles_Compat tiles[1];
    struct DungeonThings_Compat things;
    struct DungeonExplosion_Compat cages[2];
    struct DungeonWeapon_Compat rock;
    unsigned char squares[25],raw[8],rawRock[4]={0xfe,0xff,30,0};
    unsigned short heads[26],columns[5];
    struct TimelineEvent_Compat owners[2];
    int count=0,guard=0,ok=1;
    seed_state(&state,100,41);
    attach_fluxcage_c15_source_fixture(&state,&dungeon,maps,tiles,squares,heads,
                                      columns,&things,cages,raw,5,5);
    state.world.party.mapIndex=state.world.partyMapIndex=0;
    state.world.party.mapX=state.world.party.mapY=2;
    state.world.party.direction=state.world.party.champions[0].direction=0;
    ok &= check_c24(M11_GameView_TriggerNonMeleeActionByIndex(&state,0,DM1_ACTION_FLUXCAGE),
                    "first public FLUXCAGE creates native C15/C24");
    while(state.actionDisabledTicks[0] && guard++<64)
        (void)M11_GameView_AdvanceIdleTick(&state);
    ok &= check_c24(M11_GameView_TriggerNonMeleeActionByIndex(&state,0,DM1_ACTION_FLUXCAGE),
                    "second public FLUXCAGE appends a distinct native C15/C24");
    for(int i=0;i<state.world.timeline.count;++i)
        if(state.world.timeline.events[i].kind==TIMELINE_EVENT_REMOVE_FLUXCAGE && count<2)
            owners[count++]=state.world.timeline.events[i];
    ok &= check_c24(count==2 && owners[0].aux2!=owners[1].aux2 &&
                    owners[0].fireAtTick<owners[1].fireAtTick &&
                    owners[0].aux3!=0 && owners[1].aux3!=0,
                    "two public cages retain distinct real timed Thing owners");
    if(!ok) { close_fixture_audio(); return 1; }
    memset(&rock,0,sizeof(rock));rock.next=THING_ENDOFLIST;rock.type=30;
    things.weapons=&rock;things.weaponCount=things.thingCounts[THING_TYPE_WEAPON]=1;
    things.rawThingData[THING_TYPE_WEAPON]=rawRock;
    dungeon.header.thingCounts[THING_TYPE_WEAPON]=1;
    ok &= check_c24(F0514_DUNGEON_LinkThingToList_Compat(&dungeon,&things,
                        THING_TYPE_WEAPON<<10,THING_NONE,0,2,1),
                    "ordinary real Rock append mutates only the cage chain topology");
    ok &= check_c24(cages[0].next==(unsigned short)owners[1].aux2 &&
                    cages[1].next==(THING_TYPE_WEAPON<<10),
                    "both earlier native C15 Next fields actually changed after publication");
    for(int n=0;n<2;++n) {
        unsigned char changed[4];
        memcpy(changed,raw+n*4,4);
        ok &= check_c24(dm1_v1_c24_fluxcage_owner_fingerprint_pc34(changed,4)==(uint32_t)owners[n].aux3 &&
                        dm1_v1_c15_layout_fingerprint_pc34(changed,4)!=(uint32_t)owners[n].aux3,
                        "only C24 owner receipt ignores Next; static raw-layout fingerprint still changes");
        changed[3]^=1;
        ok &= check_c24(dm1_v1_c24_fluxcage_owner_fingerprint_pc34(changed,4)!=(uint32_t)owners[n].aux3,
                        "C24 owner receipt retains Attack identity");
        changed[0]=changed[1]=0xff;
        ok &= check_c24(dm1_v1_c24_fluxcage_owner_fingerprint_pc34(changed,4)==0,
                        "freed C15 cannot furnish a live C24 owner receipt");
    }
    for(int n=0;n<2;++n) {
        int found=0;
        for(int i=0;i<state.world.timeline.count;++i)
            if(state.world.timeline.events[i].kind==TIMELINE_EVENT_REMOVE_FLUXCAGE &&
               state.world.timeline.events[i].aux2==owners[n].aux2) {
                ++found;
                ok &= check_c24(memcmp(&owners[n],&state.world.timeline.events[i],sizeof(owners[n]))==0,
                                "append preserves the exact original C24 identity/deadline receipt");
            }
        ok &= check_c24(found==1,"one original continuation remains for each cage");
    }
    ok &= check_c24(dm1_v1_viewport_runtime_fluxcage_source_bound_pc34(
                        &dungeon,&things,&state.world.explosions,0,2,1),
                    "linked native cages remain visible after legitimate Next changes");
    {
        int size=F0899_WORLD_SerializedSize_Compat(&state.world),written=0;
        unsigned char* snapshot=size>0?malloc((size_t)size):NULL;
        ok &= check_c24(snapshot && F0897_WORLD_Serialize_Compat(
                            &state.world,snapshot,size,&written) && written==size,
                        "native snapshot accepts both exact C24 owners after legitimate Next changes");
        free(snapshot);
    }
    guard=0;
    while(state.world.gameTick<=owners[0].fireAtTick && guard++<150)
        (void)M11_GameView_AdvanceIdleTick(&state);
    ok &= check_c24(cages[0].next==THING_NONE && raw[0]==0xff && raw[1]==0xff &&
                    !state.world.explosions.entries[owners[0].aux0].reserved0 &&
                    cages[1].next==(THING_TYPE_WEAPON<<10) &&
                    F0511_DUNGEON_GetSquareFirstThing_Compat(&dungeon,&things,0,2,1)==owners[1].aux2,
                    "first C24 frees its native owner after legitimate append, preserving later cage and Rock");
    ok &= check_c24(dm1_v1_viewport_runtime_fluxcage_source_bound_pc34(
                        &dungeon,&things,&state.world.explosions,0,2,1),
                    "later native cage stays visible when the earlier runtime slot becomes a hole");
    guard=0;
    while(state.world.gameTick<=owners[1].fireAtTick && guard++<150)
        (void)M11_GameView_AdvanceIdleTick(&state);
    ok &= check_c24(cages[1].next==THING_NONE && raw[4]==0xff && raw[5]==0xff &&
                    !state.world.explosions.entries[owners[1].aux0].reserved0 &&
                    F0511_DUNGEON_GetSquareFirstThing_Compat(&dungeon,&things,0,2,1)==(THING_TYPE_WEAPON<<10) &&
                    rock.next==THING_ENDOFLIST && !state.world.gameWon,
                    "second C24 frees only its native cage, preserving ordinary owner before GameWon");
    ok &= check_c24(!dm1_v1_viewport_runtime_fluxcage_source_bound_pc34(
                        &dungeon,&things,&state.world.explosions,0,2,1),
                    "expired cages leave no source-bound viewport cage");
    if(!ok) {
        fprintf(stderr,"C24 RED GT%u GameWon%d heads%04x rawNext=%04x/%04x typedNext=%04x/%04x live=%d/%d originalDue=%u/%u receipts=%08x/%08x currentRawFp=%08x/%08x\n",
                (unsigned)state.world.gameTick,state.world.gameWon,
                F0511_DUNGEON_GetSquareFirstThing_Compat(&dungeon,&things,0,2,1),
                read_u16_le_for_test(raw),read_u16_le_for_test(raw+4),cages[0].next,cages[1].next,
                state.world.explosions.entries[owners[0].aux0].reserved0,
                state.world.explosions.entries[owners[1].aux0].reserved0,
                (unsigned)owners[0].fireAtTick,(unsigned)owners[1].fireAtTick,
                (unsigned)owners[0].aux3,(unsigned)owners[1].aux3,
                (unsigned)dm1_v1_c15_layout_fingerprint_pc34(raw,4),
                (unsigned)dm1_v1_c15_layout_fingerprint_pc34(raw+4,4));
    }
    close_fixture_audio();
    return ok?0:1;
}

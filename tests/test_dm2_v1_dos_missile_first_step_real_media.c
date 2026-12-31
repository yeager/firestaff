#include "dm2_v1_boot.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_creature.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Loading numbers the records anew, so the target is looked up. */
static int16_t target;

static int run_case(uint8_t initial_energy)
{
    const char *archive=getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save=getenv("FIRESTAFF_DM2_SKSAVE3_BAK");
    DM2_V1_BootStartupLaunch launch={0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_SourceTimer timer={0};
    DM2_V1_G1MissileTimerReceipt after={0};
    DM2_V1_SkprojectAppendRecordReceipt append={0};
    DM2_V1_RuntimeCreatureRecordReceipt creature_before={0};
    DM2_V1_RuntimeCreatureRecordReceipt creature_after={0};
    DM2_V1_RuntimeMissileImpactReceipt impact={0};
    const DM2_V1_DungeonData *dungeon=NULL;
    const DM2_V1_RecordPoolSet *pools=NULL;
    const DM2_V1_AssetLoader *loader=NULL;
    uint8_t *record,*raw;
    int16_t handle;
    int ok=0,stage=0;
#define REQUIRE(x) do { if (!(x)) goto done; } while (0)
    if (!archive || !save) return 77;
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive,&launch) &&
        launch.profile && dm2_v1_boot_prepare_sksave_resume_path(&launch,save));
    candidate=(DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    REQUIRE(candidate && dm2_v1_game_load_runtime_session_candidate_change_current_map_to(candidate,34) &&
        (target = dm2_v1_get_creature_at(&candidate->record_pools,
            &candidate->dungeon, 34, 4, 5)) >= 0 &&
        !DM2_V1_RECORD_HANDLE_IS_NONE(target) &&
        dm2_v1_dungeon_get_square_type(&candidate->dungeon,34,5,5)==1 &&
        dm2_v1_dungeon_get_square_type(&candidate->dungeon,34,6,5)==1);
    stage=1;
    handle=dm2_v1_record_pool_alloc_new_record(&candidate->record_pools,14u);
    REQUIRE(handle!=DM2_V1_RECORD_HANDLE_NULL &&
        handle!=DM2_V1_RECORD_HANDLE_END);
    handle=(int16_t)(((uint16_t)handle&0x3fffu)|(1u<<14));
    REQUIRE((record=dm2_v1_record_pool_address_mut(
        &candidate->record_pools,handle)));
    memset(record,0,8);
    record[0]=0xfe;record[1]=0xff;record[2]=0x80;record[3]=0xff;
    record[4]=initial_energy;record[5]=initial_energy;
    record[6]=0x84;record[7]=3; /* timer slot 900, which is free */
    raw=(uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
        &candidate->dungeon,(uint16_t)handle,NULL,NULL,NULL);
    REQUIRE(raw);
    memcpy(raw,record,8);
    REQUIRE(dm2_v1_skproject_append_record_to(&candidate->dungeon,
        (uint16_t)handle,NULL,34,4,5,&append) && append.valid);
    memcpy(record,raw,2);
    {
        uint8_t *creature_pool=dm2_v1_record_pool_address_mut(
            &candidate->record_pools,target);
        const uint8_t *creature_raw=dm2_v1_dungeon_get_thing_record(
            &candidate->dungeon,target,NULL,NULL,NULL);
        REQUIRE(creature_pool && creature_raw);
        memcpy(creature_pool,creature_raw,2);
    }
    REQUIRE(dm2_v1_boot_commit_sksave_resume_session(launch.profile));
    stage=2;
    /* Beside the creature, so that it stays where it is. */
    dm2_v1_runtime_set_position(34,4,4,2);
    timer.ticks_and_map=(34u<<24)|(uint32_t)(dm2_v1_runtime_get_tick_count()+1);
    timer.type=0x1d;timer.value_a=handle;
    REQUIRE(dm2_v1_runtime_creature_record_receipt(target,&creature_before));
    timer.value_b=(int16_t)(4u|(5u<<5)|(1u<<10)|(8u<<12));
    REQUIRE(dm2_v1_runtime_enqueue_source_timer(&timer,900u)==DM2_V1_SOURCE_TIMER_OK);
    dm2_v1_runtime_tick();
    stage=3;
    REQUIRE(dm2_v1_runtime_live_missile_selector_context(&dungeon,&pools,&loader));
    for(int dir=0;dir<4;++dir) {
        int next=((uint16_t)handle&0x3fffu)|(dir<<14);
        if(dm2_v1_runtime_live_missile_timer_receipt(next,&after)) break;
    }
    if(!after.valid){DM2_V1_ProceedTimersReceipt p={0};dm2_v1_runtime_last_proceed_timers_receipt(&p);
        fprintf(stderr,"diagnostic dispatch=%u reject=%u type=%u/%u raw=%d roots=%x/%x energy=%u impact=%d\n",p.dispatched_count,p.handler_rejected_count,p.type_dispatched_tally[0x1d],p.type_rejected_tally[0x1d],raw!=NULL,
            dm2_v1_dungeon_get_first_thing(dungeon,34,4,5),dm2_v1_dungeon_get_first_thing(dungeon,34,5,5),
            record[4],dm2_v1_runtime_last_missile_impact_receipt(&impact));}
    REQUIRE(after.valid && after.timer_type==0x1e &&
        after.map_index==34 && after.map_x==5 && after.map_y==5 &&
        dm2_v1_record_pool_address(pools,(int16_t)after.value)[4]==initial_energy &&
        dm2_v1_record_pool_address(pools,(int16_t)after.value)[5]==initial_energy &&
        dm2_v1_get_creature_at(pools,dungeon,34,4,5)==target &&
        dm2_v1_runtime_creature_record_receipt(target,&creature_after) &&
        creature_after.hp==creature_before.hp &&
        creature_after.pending_damage==creature_before.pending_damage &&
        (!dm2_v1_runtime_last_missile_impact_receipt(&impact) || !impact.valid));
    stage=4;
    dm2_v1_runtime_tick();
    memset(&after,0,sizeof(after));
    for(int dir=0;dir<4;++dir) {
        int next=((uint16_t)handle&0x3fffu)|(dir<<14);
        if(dm2_v1_runtime_live_missile_timer_receipt(next,&after)) break;
    }
    if (initial_energy == 8) {
        REQUIRE(!after.valid &&
            (uint16_t)dm2_v1_dungeon_get_first_thing(dungeon,34,5,5) ==
                (uint16_t)DM2_V1_RECORD_HANDLE_END);
    } else {
        /* It entered in the near quarter, so this step only crosses the
         * tile (sktimprc.cpp:566-590 and 737-765). */
        REQUIRE(after.valid && after.timer_type==0x1e &&
            after.map_index==34 && after.map_x==5 && after.map_y==5 &&
            (((after.value>>14)&3)==1 || ((after.value>>14)&3)==2) &&
            dm2_v1_record_pool_address(pools,(int16_t)after.value)[4]==1 &&
            dm2_v1_record_pool_address(pools,(int16_t)after.value)[5]==1);
    }
    ok=1;
done:
    if(!ok) fprintf(stderr,"FAIL: first-step energy=%u stage=%d\n",
        initial_energy,stage);
    dm2_v1_boot_startup_launch_cleanup(&launch);
    if(ok) printf("PASS: type-0x1D first step retains energy %u\n",
        initial_energy);
    return ok?0:1;
#undef REQUIRE
}

int main(void)
{
    int result = run_case(9);
    if (result != 0) return result;
    return run_case(8);
}

#include "dm1_v1_sound_pc34_compat.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define REQUIRE(x) do{if(!(x)){fprintf(stderr,"FAIL line%d %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
 DM1_SoundSystem s;DM1_Sound_Init(&s);DM1_PendingSound p={-1,0};
 DM1_Pc34SoundRequest r={31,3,12,9,4,7,19};DM1_Pc34SoundPlan out;
 REQUIRE(DM1_Sound_PlanPrioritizedPc34(&r,NULL,0,&p,&out)&&out.decision==DM1_PC34_SOUND_OFF_MAP);
 REQUIRE(DM1_Sound_CommitPrioritizedPc34(&r,NULL,0,&p,&out)&&p.pendingSoundIndex==-1);
 r=(DM1_Pc34SoundRequest){29,4,28,15,4,7,19};
 REQUIRE(DM1_Sound_PlanPrioritizedPc34(&r,s.soundData,35,&p,&out)&&out.distance==25&&out.decision==DM1_PC34_SOUND_TOO_FAR);
 REQUIRE(DM1_Sound_CommitPrioritizedPc34(&r,s.soundData,35,&p,&out)&&p.pendingSoundIndex==-1);
 /* Actual G0060 walk31 row: Loud0/Soft4, priority27. */
 REQUIRE(s.soundData[31].loudDistance==0&&s.soundData[31].softDistance==4);
 r=(DM1_Pc34SoundRequest){31,4,7,19,4,7,19};
 REQUIRE(DM1_Sound_PlanPrioritizedPc34(&r,s.soundData,35,&p,&out)&&out.volume==3&&out.decision==DM1_PC34_SOUND_REPLACED);
 REQUIRE(DM1_Sound_CommitPrioritizedPc34(&r,s.soundData,35,&p,&out)&&p.pendingSoundIndex==31&&p.pendingSoundVolume==3);
 REQUIRE(DM1_Sound_PlanPrioritizedPc34(&r,s.soundData,35,&p,&out)&&out.decision==DM1_PC34_SOUND_KEPT);
 r.x=11;
 REQUIRE(DM1_Sound_PlanPrioritizedPc34(&r,s.soundData,35,&p,&out)&&out.distance==4&&out.volume==-1&&out.decision==DM1_PC34_SOUND_KEPT);
 r.x=12;REQUIRE(DM1_Sound_PlanPrioritizedPc34(&r,s.soundData,35,&p,&out)&&out.decision==DM1_PC34_SOUND_TOO_FAR);
 p=(DM1_PendingSound){-1,0};r.x=11;
 REQUIRE(DM1_Sound_PlanPrioritizedPc34(&r,s.soundData,35,&p,&out)&&out.decision==DM1_PC34_SOUND_REPLACED&&out.after.pendingSoundVolume==-1);
 REQUIRE(DM1_Sound_CommitPrioritizedPc34(&r,s.soundData,35,&p,&out));
 /* BUZZ row priority70 beats walk31 at equal source volume3. */
 r=(DM1_Pc34SoundRequest){14,4,7,19,4,7,19};p=(DM1_PendingSound){31,3};
 REQUIRE(DM1_Sound_PlanPrioritizedPc34(&r,s.soundData,35,&p,&out)&&out.decision==DM1_PC34_SOUND_REPLACED&&out.volume==3);
 REQUIRE(DM1_Sound_CommitPrioritizedPc34(&r,s.soundData,35,&p,&out)&&p.pendingSoundIndex==14);
 r.index=31;REQUIRE(DM1_Sound_PlanPrioritizedPc34(&r,s.soundData,35,&p,&out)&&out.decision==DM1_PC34_SOUND_KEPT);
 r.index=14;REQUIRE(DM1_Sound_PlanPrioritizedPc34(&r,s.soundData,35,&p,&out)&&out.decision==DM1_PC34_SOUND_KEPT);
 /* Planning does not mutate live pending state; stale commit must fail. */
 p=(DM1_PendingSound){-1,0};REQUIRE(DM1_Sound_PlanPrioritizedPc34(&r,s.soundData,35,&p,&out)&&p.pendingSoundIndex==-1);
 p.pendingSoundIndex=31;DM1_PendingSound before=p;
 REQUIRE(!DM1_Sound_CommitPrioritizedPc34(&r,s.soundData,35,&p,&out)&&!memcmp(&before,&p,sizeof(p)));
 DM1_SoundData disabled[35];memcpy(disabled,s.soundData,sizeof(disabled));disabled[14].graphicIndex=-1;
 REQUIRE(DM1_Sound_PlanPrioritizedPc34(&r,disabled,35,&p,&out)&&out.decision==DM1_PC34_SOUND_DISABLED);
 r.index=-1;REQUIRE(DM1_Sound_PlanPrioritizedPc34(&r,NULL,0,&p,&out)&&out.decision==DM1_PC34_SOUND_NO_REQUEST);
 r.index=35;REQUIRE(!DM1_Sound_PlanPrioritizedPc34(&r,s.soundData,35,&p,&out));
 r.index=14;p.pendingSoundIndex=35;REQUIRE(!DM1_Sound_PlanPrioritizedPc34(&r,s.soundData,35,&p,&out));
 r.map=3;REQUIRE(DM1_Sound_PlanPrioritizedPc34(&r,NULL,0,&p,&out)&&out.decision==DM1_PC34_SOUND_OFF_MAP);
 puts("PASS source I34E mode1: observed offmap/far reject, near/range boundaries, volume, priority/ties, stale commit");return 0;
}

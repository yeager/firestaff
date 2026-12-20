#include "csb_v1_f31_input_owner.h"
#include "csb_v1_f0070_champion_formation_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
/* Test driver for the production queue gate and shared queue. */
static struct Dm1V1InputQueueProcessResultPc34Compat process_one(
    struct Dm1V1InputCommandQueuePc34Compat *q,int dir,int disabled,int projectile,int projectile_dir)
{
    struct Dm1V1InputQueueProcessResultPc34Compat r={0};
    if(CsbF31PrepareDispatch(q,dir,disabled,projectile,projectile_dir))
        r=DM1_V1_InputCommandQueue_ProcessOnePc34Compat(q,dir,disabled,projectile,projectile_dir);
    return r;
}
#define CHECK(v) do { if(!(v)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#v);return 1;} } while(0)
static int run(CSB_V1_VariantId variant)
{
 struct Dm1V1InputCommandQueuePc34Compat q;
 struct Dm1V1InputQueueProcessResultPc34Compat r;
 CsbF31ChampionBound b={0};
 CsbV1F0070ChampionFormationStatePc34 f={0};
 CsbV1F0070ChampionFormationReceiptPc34 receipt;
 f.champion_count=2; f.cell[0]=0; f.cell[1]=1;
 DM1_V1_InputCommandQueue_InitPc34Compat(&q);
 CHECK(csb_v1_f0070_champion_formation_click_pc34(&f,0,&receipt) && receipt.picked_up);
 b.armed=f.held_icon_ordinal!=0;
 CHECK(!CsbF31Move(&b,&q,274,0) && b.armed);
 CHECK(!CsbF31Move(&b,&q,319,28) && b.armed);
 CHECK(CsbF31EnqueueCommand(&q,3,0,0));
 CHECK(CsbF31Move(&b,&q,273,5) && !b.armed && f.held_icon_ordinal==1);
 CHECK(!CsbF31Move(&b,&q,273,5) && q.count==2);
 r=process_one(&q,0,1,0,0);
 CHECK(r.movementDisabledGate && !r.dequeued && q.count==2);
 r=process_one(&q,0,0,0,0);
 CHECK(r.dequeued && r.command==3 && f.held_icon_ordinal==1);
 r=process_one(&q,0,0,0,0);
 CHECK(r.dequeued && r.command==129);
 CHECK(csb_v1_f0070_champion_formation_click_pc34(&f,(int)f.held_icon_ordinal-1,&receipt));
 CHECK(receipt.released && !f.held_icon_ordinal && f.cell[0]==0 && f.cell[1]==1);
 CHECK(CsbF31EnqueueCommand(&q,1,0,0));
 CHECK(CsbF31EnqueueCommand(&q,2,0,0));
 CHECK(CsbF31EnqueueCommand(&q,3,0,0));
 CHECK(CsbF31EnqueueCommand(&q,4,0,0));
 CHECK(!CsbF31EnqueueCommand(&q,5,0,0) && q.count==4);
 b.armed=1; q.locked=1;
 CHECK(!CsbF31Move(&b,&q,300,29) && !b.armed && q.pendingClickPresent);
 r=process_one(&q,0,1,0,0);
 CHECK(r.dequeued && r.command==1 && q.count==4 && !q.pendingClickPresent);
 CHECK(q.commands[3].command==129);
 DM1_V1_InputCommandQueue_InitPc34Compat(&q);
 CHECK(CsbF31EnqueueCommand(&q,3,0,0));
 CHECK(CsbF31EnqueueCommand(&q,1,0,0));
 CHECK(CsbF31EnqueueCommand(&q,2,0,0));
 CHECK(CsbF31EnqueueCommand(&q,4,0,0));
 b.armed=1;q.locked=1;
 CHECK(!CsbF31Move(&b,&q,273,5));
 r=process_one(&q,0,1,0,0);
 CHECK(r.movementDisabledGate && !r.dequeued && q.count==4 && !q.pendingClickPresent);
 CHECK(q.commands[3].command==129 && q.commands[3].x==0 && q.commands[3].y==0);
 b.armed=1;
 CHECK(CsbF31Move(&b,&q,300,29) && q.count==4 && q.commands[3].command==129);

 DM1_V1_InputCommandQueue_InitPc34Compat(&q);
 q.locked=1;
 CHECK(CsbF31EnqueueChampionMouse(&q,125,290,5));
 CHECK(CsbF31EnqueueChampionMouse(&q,126,310,5));
 CHECK(q.pendingClickPresent && q.pendingClickX==310 && q.pendingClickCommand==0);
 r=process_one(&q,0,0,0,0);
 CHECK(!r.dequeued && q.count==1 && q.commands[0].command==126);
 r=process_one(&q,0,0,0,0);
 CHECK(r.dequeued && r.command==126);
 DM1_V1_InputCommandQueue_InitPc34Compat(&q);
 CHECK(CsbF31EnqueueCommand(&q,3,7,8));
 b.armed=1; q.locked=1;
 CHECK(!CsbF31Move(&b,&q,273,5) && q.pendingClickPresent);
 r=process_one(&q,0,0,0,0);
 CHECK(r.dequeued && r.command==3 && q.count==1 && q.commands[0].command==129);
 CsbF31DiscardInputResolved(&q,NULL,NULL);
 CHECK(q.count==1 && q.commands[0].command==129 && q.commands[0].x==273);
 r=process_one(&q,0,0,0,0);
 CHECK(r.dequeued && r.command==129);
 DM1_V1_InputCommandQueue_InitPc34Compat(&q);
 CHECK(CsbF31EnqueueCommand(&q,3,7,8));
 CHECK(CsbF31EnqueueCommand(&q,129,9,10));
 CHECK(CsbF31EnqueueCommand(&q,254,11,12));
 CsbF31DiscardInputResolved(&q,NULL,NULL);
 CHECK(q.count==1 && q.commands[0].command==129 && q.commands[0].x==9);
 /* F0314 installs G0447 before F0357/F0360 reclassifies the raw click. */
 CSB_V1_RuntimeProfile *runtime=calloc(1,sizeof(*runtime));
 CHECK(runtime);
 runtime->variant_id=variant;
 runtime->csbwin_party_sleeping=1;
 struct Dm1V1InputCommandQueuePc34Compat *rq=&runtime->input_command_queue;
 DM1_V1_InputCommandQueue_InitPc34Compat(rq);
 CHECK(CsbF31EnqueueCommand(rq,129,273,5));
 rq->locked=1;
 CHECK(CsbF31EnqueueChampionMouse(rq,126,310,5));
 struct Dm1V1QueuedCommandPc34Compat resolved={0};
 CHECK(!CsbF31ResolveChampionMouse(runtime,310,5,DM1_V1_BUTTON_LEFT,&resolved));
 CHECK(csb_v1_runtime_wake_f0314_pc34(runtime,NULL,NULL));
 CHECK(!runtime->csbwin_party_sleeping && rq->count==2);
 CHECK(rq->commands[0].command==129 && rq->commands[1].command==126);
 free(runtime);
 b.armed=0;
 CHECK(!b.armed && !CsbF31Move(&b,&q,273,5));
 puts("PASS F31 prototype: bound, FIFO, gate, release, full and locked replay");
 return 0;
}

int main(void)
{
 if(run(CSB_V1_VARIANT_FMTOWNS_EN))return 1;
 if(run(CSB_V1_VARIANT_FMTOWNS_JA))return 1;
 return 0;
}

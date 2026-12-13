/* Source FIFO, ordinary desktop adaptation and fixed CSB V1 disk contract.
 * This test needs no assets, clock manipulation or gameplay callbacks. */
#include "dm1_v1_input_command_queue_pc34_compat.h"
#include "../src/csb/csb_v1_legacy_input_queue_v1.h"
#include <stdio.h>
#include <string.h>
#define CHECK(c) do { if(!(c)){fprintf(stderr,"typed queue line %d\n",__LINE__);return 1;} } while(0)
static int activeParent;
static int resolve(void *user,int x,int y,int buttons,struct Dm1V1QueuedCommandPc34Compat *out)
{
    int *calls=user;
    ++*calls;
    if(x!=17 || y!=23 || buttons!=DM1_V1_BUTTON_LEFT)return 0;
    out->command=activeParent;
    return activeParent!=0;
}
static struct Dm1V1InputQueueProcessResultPc34Compat take(struct Dm1V1InputCommandQueuePc34Compat *q,int gate)
{
    return DM1_V1_InputCommandQueue_ProcessOnePc34Compat(q,0,gate,0,0);
}
int main(void)
{
    struct Dm1V1InputCommandQueuePc34Compat q,loaded;
    struct Dm1V1QueuedCommandPc34Compat head;
    struct Dm1V1InputQueueProcessResultPc34Compat result;
    struct Dm1V1DesktopDragMetadataPc34Compat drag={0};
    CSB_V1_LegacyInputQueueV1 disk,again;
    int calls=0;
    DM1_V1_InputCommandQueue_InitPc34Compat(&q);
    CHECK(!DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(&q,0,0,0));
    /* A malformed bare NONE is not a successful source dequeue. */
    q.count=1;
    result=take(&q,0);CHECK(!result.dequeued&&q.count==1);
    DM1_V1_InputCommandQueue_InitPc34Compat(&q);
    memset(&q.commands[0],0xa5,sizeof(q.commands[0]));
    CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(&q,3,1,2));
    {
        unsigned char zeroDesktop[sizeof(struct Dm1V1DesktopDragMetadataPc34Compat)]={0};
        CHECK(!q.commands[0].hostGameplayPresent&&!q.commands[0].hostGameplayKind&&
            !q.commands[0].hostGameplayInput&&
            !memcmp(&q.commands[0].desktop,&zeroDesktop,sizeof(zeroDesktop)));
    }
    CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(&q,1,3,4));
    CHECK(DM1_V1_InputCommandQueue_EnqueueMouseCommandPc34Compat(&q,80,112,83,DM1_V1_BUTTON_LEFT));
    result=take(&q,1);CHECK(!result.dequeued && q.count==3);
    CHECK(DM1_V1_InputCommandQueue_PeekPc34Compat(&q,&head)&&head.command==3);
    result=take(&q,0);CHECK(result.dequeued&&result.command==3);
    result=take(&q,0);CHECK(result.dequeued&&result.command==1);
    result=take(&q,0);CHECK(result.dequeued&&result.command==80&&q.count==0);
    CHECK(DM1_V1_InputCommandQueue_EnqueueHostGameplayPc34Compat(&q,17));
    result=take(&q,0);CHECK(result.dequeued&&result.command==0&&q.count==0);
    /* Slot zero has a real presence bit; the optional drop is ordinary. */
    drag.kind=DM1_V1_DESKTOP_DRAG_RELEASE_PC34;drag.downSerial=1;
    drag.destinationPresent=1;drag.destinationParent=28;drag.destinationSlotBox=0;
    for(int i=0;i<5;i++)CHECK(DM1_V1_InputCommandQueue_EnqueueHostGameplayPc34Compat(&q,i+1));
    CHECK(!DM1_V1_InputCommandQueue_EnqueueHostDropPc34Compat(&q,1,2,&drag));
    CHECK(DM1_V1_InputCommandQueue_EnqueueMouseCommandPc34Compat(&q,254,1,2,DM1_V1_BUTTON_LEFT_UP));
    CHECK(DM1_V1_InputCommandQueue_EnqueueMouseCommandPc34Compat(&q,129,3,4,DM1_V1_BUTTON_LEFT_UP));
    CHECK(q.count==7);
    F0357_COMMAND_DiscardAllInput(&q);
    CHECK(q.count==2&&q.commands[0].command==254&&q.commands[1].command==129);
    CHECK(!q.commands[0].hostGameplayPresent&&!q.commands[0].desktop.kind);
    /* Locked ingress has no accepted parent. F0360 uses the NEW active
     * list after discard; an already accepted parent's identity is fixed. */
    DM1_V1_InputCommandQueue_InitPc34Compat(&q);
    CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(&q,80,112,83));
    activeParent=81;q.locked=1;
    CHECK(DM1_V1_InputCommandQueue_StorePendingMousePc34Compat(&q,17,23,DM1_V1_BUTTON_LEFT,NULL));
    activeParent=148;
    F0357_COMMAND_DiscardAllInputWithPendingResolverPc34Compat(&q,resolve,&calls);
    CHECK(calls==1&&!q.pendingClickPresent&&!q.locked&&q.pendingReplayCount==1);
    CHECK(q.count==1&&q.commands[0].command==148&&q.commands[0].x==17&&q.commands[0].y==23);
    activeParent=80;
    CHECK(q.commands[0].command==148);
    /* The disk image remains exactly the historical 120-byte alignment-4
     * source queue. Borrowed host and desktop identities never persist. */
    DM1_V1_InputCommandQueue_InitPc34Compat(&q);
    CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(&q,3,11,12));
    CHECK(DM1_V1_InputCommandQueue_EnqueueHostGameplayPc34Compat(&q,19));
    CHECK(DM1_V1_InputCommandQueue_EnqueueMouseCommandPc34Compat(&q,254,21,22,DM1_V1_BUTTON_LEFT_UP));
    q.commands[0].desktop.downSerial=77;q.desktopCommittedDownSerial=77;
    q.pendingReplayCount=8;q.droppedFullCount=9;
    csb_v1_input_queue_export_legacy_v1(&q,&disk);
    CHECK(sizeof(disk)==120&&disk.count==2&&disk.commands[0].command==3&&disk.commands[1].command==254);
    memset(&loaded,0xa5,sizeof(loaded));csb_v1_input_queue_import_legacy_v1(&disk,&loaded);
    CHECK(loaded.count==2&&!loaded.desktopCommittedDownSerial&&!loaded.commands[0].desktop.downSerial);
    CHECK(!loaded.commands[0].hostGameplayPresent&&loaded.commands[1].x==21&&loaded.commands[1].y==22);
    csb_v1_input_queue_export_legacy_v1(&loaded,&again);
    CHECK(!memcmp(&disk,&again,sizeof(disk)));
    /* Independently lay out the old image as thirty native 32-bit words:
     * 7*(command,x,y), then all nine historical scalar fields. Inactive
     * records and the pending source command are part of the old bytes. */
    {
        int32_t expected[30];
        unsigned char zeroDesktop[sizeof(struct Dm1V1DesktopDragMetadataPc34Compat)]={0};
        for(int i=0;i<7;i++){
            expected[3*i]=10+i;expected[3*i+1]=100+i;expected[3*i+2]=200+i;
        }
        expected[21]=3;expected[22]=1;expected[23]=1;
        expected[24]=17;expected[25]=23;expected[26]=DM1_V1_BUTTON_LEFT;
        expected[27]=80;expected[28]=9;expected[29]=10;
        memcpy(&disk,expected,sizeof(expected));
        memset(&loaded,0xa5,sizeof(loaded));
        csb_v1_input_queue_import_legacy_v1(&disk,&loaded);
        CHECK(loaded.count==3&&loaded.locked==1&&loaded.pendingClickPresent==1&&
            loaded.pendingClickX==17&&loaded.pendingClickY==23&&
            loaded.pendingClickButtons==DM1_V1_BUTTON_LEFT&&loaded.pendingClickCommand==80&&
            loaded.pendingReplayCount==9&&loaded.droppedFullCount==10);
        for(int i=0;i<7;i++)CHECK(loaded.commands[i].command==10+i&&
            loaded.commands[i].x==100+i&&loaded.commands[i].y==200+i&&
            !loaded.commands[i].hostGameplayPresent&&!loaded.commands[i].hostGameplayKind&&
            !loaded.commands[i].hostGameplayInput&&
            !memcmp(&loaded.commands[i].desktop,&zeroDesktop,sizeof(zeroDesktop)));
        CHECK(!memcmp(&loaded.pendingClickDesktop,&zeroDesktop,sizeof(zeroDesktop))&&
            !loaded.desktopSerialCounter&&!loaded.desktopAcceptedDownSerial&&
            !loaded.desktopCommittedDownSerial&&!loaded.desktopCommittedSourceSlotBox&&
            !loaded.desktopCommittedInventoryPanelActive&&!loaded.desktopCommittedInventoryChampionIndex&&
            !loaded.desktopCommittedChestThing&&!loaded.desktopCommittedHeldThing&&
            !loaded.desktopAcceptedFormationSerial&&!loaded.desktopCommittedFormationSerial&&
            !loaded.desktopCommittedFormationIconOrdinal);
        csb_v1_input_queue_export_legacy_v1(&loaded,&again);
        CHECK(!memcmp(&again,expected,sizeof(expected)));
    }
    puts("typed queue/source release/pending replay/CSB V1 wire PASS");
    return 0;
}

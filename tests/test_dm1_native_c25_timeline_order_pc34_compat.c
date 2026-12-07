/* Source comparator unit inputs, not fabricated physical ownership proof.
 * Actual producers, dispatch and C14 lifetime are tested separately in M11. */
#include "memory_timeline_pc34_compat.h"
#include "dm1_v1_event_timer_pc34_compat.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);return 1;}}while(0)
static struct TimelineEvent_Compat reaction(void)
{
    struct TimelineEvent_Compat e;memset(&e,0,sizeof(e));e.kind=TIMELINE_EVENT_CREATURE_REACTION;
    e.fireAtTick=42;e.aux2=37;e.aux4=0x100|TIMELINE_AUX4_SOURCE_PRIORITY_VALID|200;e.aux0=37;return e;
}
static struct TimelineEvent_Compat explosion(int id,int priority)
{
    struct TimelineEvent_Compat e;memset(&e,0,sizeof(e));e.kind=TIMELINE_EVENT_EXPLOSION_ADVANCE;
    e.fireAtTick=42;e.aux0=id;e.aux1=3;
    (void)dm1_v1_c25_owner_receipt_pack_pc34((15<<10)|id,priority,&e.aux4);return e;
}
int main(void)
{
    struct TimelineQueue_Compat q;struct TimelineEvent_Compat c37=reaction(),c25=explosion(1,0),other=explosion(2,255);
    CHECK(F0720_TIMELINE_Init_Compat(&q,41));
    CHECK(F0721_TIMELINE_Schedule_Compat(&q,&c25)&&F0721_TIMELINE_Schedule_Compat(&q,&c37));
    CHECK(q.events[0].kind==TIMELINE_EVENT_CREATURE_REACTION&&q.events[1].kind==TIMELINE_EVENT_EXPLOSION_ADVANCE);
    CHECK(F0720_TIMELINE_Init_Compat(&q,41));
    CHECK(F0721_TIMELINE_Schedule_Compat(&q,&c37)&&F0721_TIMELINE_Schedule_Compat(&q,&c25));
    CHECK(q.events[0].aux0==37&&q.events[1].aux0==1);
    CHECK(F0721_TIMELINE_Schedule_Compat(&q,&other));
    CHECK(q.events[0].aux0==37&&q.events[1].aux0==2&&q.events[2].aux0==1);
    /* Equal native keys retain insertion order; C15 index is not EVENT index. */
    other=explosion(3,255);CHECK(F0721_TIMELINE_Schedule_Compat(&q,&other));
    CHECK(q.events[1].aux0==2&&q.events[2].aux0==3);
    /* Unknown C14 schema stays in its own existing slot. */
    struct TimelineEvent_Compat c14;memset(&c14,0,sizeof(c14));c14.kind=TIMELINE_EVENT_PROJECTILE_MOVE;c14.fireAtTick=42;c14.aux0=99;
    CHECK(F0720_TIMELINE_Init_Compat(&q,41));
    CHECK(F0721_TIMELINE_Schedule_Compat(&q,&c25)&&F0721_TIMELINE_Schedule_Compat(&q,&c14)&&F0721_TIMELINE_Schedule_Compat(&q,&c37));
    CHECK(q.events[0].aux0==37&&q.events[1].aux0==99&&q.events[2].aux0==1);
    /* A legacy priority or generic reaction flag does not authenticate C25. */
    const int legacy[]={0,255,TIMELINE_AUX4_SOURCE_PRIORITY_VALID|255,0x02000000,0x01fffe00,0x01380000};
    for(unsigned i=0;i<sizeof(legacy)/sizeof(legacy[0]);i++){
        struct TimelineEvent_Compat unknown=c25;unknown.aux4=legacy[i];
        CHECK(F0720_TIMELINE_Init_Compat(&q,41));
        CHECK(F0721_TIMELINE_Schedule_Compat(&q,&unknown)&&F0721_TIMELINE_Schedule_Compat(&q,&c37));
        CHECK(q.events[0].kind==TIMELINE_EVENT_EXPLOSION_ADVANCE&&q.events[1].kind==TIMELINE_EVENT_CREATURE_REACTION);
    }
    /* All native cell/index bits are admitted only through the real receipt. */
    for(int cell=0;cell<4;cell++){
        int receipt=0;unsigned short thing=0;unsigned char priority=0;
        CHECK(dm1_v1_c25_owner_receipt_pack_pc34((unsigned short)((cell<<14)|(15<<10)|1021),255,&receipt));
        CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(receipt,&thing,&priority)&&THING_GET_CELL(thing)==(unsigned)cell&&THING_GET_INDEX(thing)==1021&&priority==255);
    }
    puts("PASS explicit native C25 type/priority; unknown/equal keys stable");return 0;
}

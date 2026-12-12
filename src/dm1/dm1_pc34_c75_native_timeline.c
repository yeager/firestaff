#include "dm1_pc34_c75_native_timeline.h"
#include "dm1_v1_event_timer_pc34_compat.h"
#include "memory_timeline_pc34_compat.h"
#include <string.h>
int DM1_PC34_C75PackNew(int champion,uint16_t attack,uint32_t now,int map,
    struct DM1_Event_V1* source,struct TimelineEvent_Compat* payload)
{
    if(!source||!payload||champion<0||champion>=4||map<0||map>255||
       now>UINT32_C(0xffffff)-36u)return 0;
    memset(source,0,sizeof(*source));memset(payload,0,sizeof(*payload));
    source->type=DM1_EVENT_POISON_CHAMPION;source->priority=(unsigned char)champion;
    source->map_time=DM1_MAP_TIME_MAKE(map,now+36u);
    source->b_mapX=(unsigned char)attack;source->b_mapY=(unsigned char)(attack>>8);
    payload->kind=TIMELINE_EVENT_STATUS_TIMEOUT;payload->fireAtTick=now+36u;
    payload->mapIndex=map;payload->aux0=payload->aux2=DM1_EVENT_POISON_CHAMPION;
    payload->aux1=attack;payload->aux4=champion;return 1;
}
int DM1_PC34_C75BindingMatches(const struct DM1_Event_V1* source,
    const struct TimelineEvent_Compat* payload)
{
    if(!source||!payload||source->type!=DM1_EVENT_POISON_CHAMPION||source->priority>=4||
       payload->kind!=TIMELINE_EVENT_STATUS_TIMEOUT||
       payload->aux0!=DM1_EVENT_POISON_CHAMPION||payload->aux2!=DM1_EVENT_POISON_CHAMPION||
       payload->aux4!=source->priority||payload->aux1<0||payload->aux1>65535||
       payload->mapIndex!=DM1_MAP_TIME_MAP(source->map_time)||
       payload->fireAtTick!=DM1_MAP_TIME_TIME(source->map_time)||
       payload->mapX||payload->mapY||payload->cell||payload->aux3)return 0;
    /* Existing C bytes are unowned; never normalize them on validation. */
    return (unsigned)payload->aux1==
        ((unsigned)source->b_mapX|((unsigned)source->b_mapY<<8));
}

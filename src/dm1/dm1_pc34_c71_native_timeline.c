/* ReDMCSB 2021 DEFS.H:867 (unsigned byte); MENU.C F0412:1923,
 * 1950-1964,1991-1992; TIMELINE.C F0261:1953-1964. */
#include "dm1_pc34_c71_native_timeline.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include <string.h>
int DM1_PC34_C71WorldMatches(const struct GameWorld_Compat* world)
{
 return world&&world->magic.event71CountInvisibility>=0&&world->magic.event71CountInvisibility<=255&&
  world->lifecycle.status.invisibilityCount==world->magic.event71CountInvisibility&&
  world->party.championCount>=0&&world->party.championCount<=CHAMPION_MAX_PARTY;
}
int DM1_PC34_C71PackNew(int ordinal,uint32_t now,int map,
 struct DM1_Event_V1* source,struct TimelineEvent_Compat* payload)
{
 if(!source||!payload||ordinal<1||ordinal>6||map<0||map>255||now>0xffffffu)return 0;
 unsigned ticks=(unsigned)(ordinal+1)<<5;
 if(ticks>0xffffffu-now)return 0;
 /* F0412 initializes Priority0 but leaves local B/C unused. Fresh zero
  * B/C is defined port policy, not a claim about original stack bytes. */
 memset(source,0,sizeof(*source));memset(payload,0,sizeof(*payload));
 source->type=DM1_EVENT_INVISIBILITY;source->map_time=DM1_MAP_TIME_MAKE(map,now+ticks);
 payload->kind=TIMELINE_EVENT_STATUS_TIMEOUT;payload->fireAtTick=now+ticks;payload->mapIndex=map;
 payload->aux0=payload->aux2=DM1_EVENT_INVISIBILITY;return 1;
}
int DM1_PC34_C71BindingMatches(const struct DM1_Event_V1* source,
 const struct TimelineEvent_Compat* payload)
{
 return source&&payload&&source->type==DM1_EVENT_INVISIBILITY&&
  payload->kind==TIMELINE_EVENT_STATUS_TIMEOUT&&payload->aux0==DM1_EVENT_INVISIBILITY&&
  payload->aux2==DM1_EVENT_INVISIBILITY&&payload->aux1==(int)(source->b_mapX|((unsigned)source->b_mapY<<8))&&
  payload->aux3==(int)(source->c_cell|((unsigned)source->c_effect<<8))&&payload->aux4==source->priority&&
  !payload->mapX&&!payload->mapY&&!payload->cell&&
  payload->mapIndex==DM1_MAP_TIME_MAP(source->map_time)&&payload->fireAtTick==DM1_MAP_TIME_TIME(source->map_time);
}

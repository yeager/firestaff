/* ReDMCSB 2021 MENU.C F0407:1540-1547, F0412:1767-1772,
 * 1922-1924,1945-1949,1965-1992; TIMELINE.C F0261:1972-1983. */
#include "dm1_pc34_c73_c74_native_timeline.h"
#include "dm1_pc34_c72_native_timeline.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include <string.h>
int DM1_PC34_C73C74WorldMatches(const struct GameWorld_Compat* world)
{
 return world&&world->magic.event73CountThievesEye>=0&&world->magic.event73CountThievesEye<=255&&
  world->lifecycle.status.thievesEyeCount==world->magic.event73CountThievesEye&&
  world->magic.partyShieldDefense>=-32768&&world->magic.partyShieldDefense<=32767&&
  world->lifecycle.status.partyShieldDefense==world->magic.partyShieldDefense;
}
int DM1_PC34_C73SpellTicks(int ordinal)
{
 if(ordinal<1||ordinal>6)return 0;
 int power=(ordinal+1)*2;return power*power;
}
static int status_new(int type,int ticks,uint32_t now,int map,struct DM1_Event_V1* source,struct TimelineEvent_Compat* payload)
{
 if(!source||!payload||ticks<=0||now>0xffffffu||map<0||map>255||(uint32_t)ticks>0xffffffu-now)return 0;
 memset(source,0,sizeof(*source));memset(payload,0,sizeof(*payload));
 source->type=(uint8_t)type;source->map_time=DM1_MAP_TIME_MAKE(map,now+(uint32_t)ticks);
 payload->kind=TIMELINE_EVENT_STATUS_TIMEOUT;payload->fireAtTick=now+(uint32_t)ticks;
 payload->mapIndex=map;payload->aux0=payload->aux2=type;
 /* Both fresh producers leave unused stack B/C undefined in the original.
  * Fresh unused bytes are explicitly zero here, not stack-byte parity. */
 return 1;
}
int DM1_PC34_C73PackNew(int ticks,uint32_t now,int map,struct DM1_Event_V1* source,struct TimelineEvent_Compat* payload)
{return status_new(DM1_EVENT_THIEVES_EYE,ticks,now,map,source,payload);}
int DM1_PC34_C74Plan(int ordinal,int old,int* delta,int* ticks,int* after)
{
 if(!delta||!ticks||!after||ordinal<1||ordinal>6||old<-32768||old>32767)return 0;
 int power=(ordinal+1)*4;*delta=old>50?power>>2:power;*ticks=power*power;
 return DM1_PC34_C72Subtract(old,-*delta,after);
}
int DM1_PC34_C74PackNew(int delta,int ticks,uint32_t now,int map,struct DM1_Event_V1* source,struct TimelineEvent_Compat* payload)
{
 if(delta<1||delta>32767||!status_new(DM1_EVENT_PARTY_SHIELD,ticks,now,map,source,payload))return 0;
 source->b_mapX=(uint8_t)delta;source->b_mapY=(uint8_t)((unsigned)delta>>8);payload->aux1=delta;return 1;
}
int DM1_PC34_C73C74BindingMatches(const struct DM1_Event_V1* source,const struct TimelineEvent_Compat* payload)
{
 if(!source||!payload||(source->type!=DM1_EVENT_THIEVES_EYE&&source->type!=DM1_EVENT_PARTY_SHIELD))return 0;
 unsigned bits=source->b_mapX|((unsigned)source->b_mapY<<8);
 int b=source->type==DM1_EVENT_PARTY_SHIELD&&bits>=32768u?(int)bits-65536:(int)bits;
 return payload->kind==TIMELINE_EVENT_STATUS_TIMEOUT&&payload->aux0==source->type&&payload->aux2==source->type&&
  payload->aux1==b&&payload->aux3==(int)(source->c_cell|((unsigned)source->c_effect<<8))&&payload->aux4==source->priority&&
  !payload->mapX&&!payload->mapY&&!payload->cell&&payload->mapIndex==DM1_MAP_TIME_MAP(source->map_time)&&
  payload->fireAtTick==DM1_MAP_TIME_TIME(source->map_time);
}

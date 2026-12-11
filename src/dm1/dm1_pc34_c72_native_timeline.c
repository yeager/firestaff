/* ReDMCSB 2021 PANEL.C F0346:1858,1878-1890; TIMELINE.C F0261:1966-1971.
 * I34E/I34M use signed16 champion ShieldDefense (DEFS.H:693). */
#include "dm1_pc34_c72_native_timeline.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include <string.h>
int DM1_PC34_C72HasShieldBorder(int party,int champion)
{
 return party>0||champion!=0;
}
int DM1_PC34_C72AppliedDefense(int power,int old)
{
 if(power<0||power>255||old<-32768||old>32767)return 0;
 int delta=power/25+8;delta+=delta>>1;
 return old>50?delta>>2:delta;
}
int DM1_PC34_C72Subtract(int old,int delta,int* result)
{
 if(!result||old<-32768||old>32767||delta<-32768||delta>32767)return 0;
 unsigned value=((unsigned)old-(unsigned)delta)&65535u;
 *result=value>=32768u?(int)value-65536:(int)value;return 1;
}
int DM1_PC34_C72PackNew(int champion,int defense,uint32_t now,int map,
 struct DM1_Event_V1* source,struct TimelineEvent_Compat* payload)
{
 if(!source||!payload||champion<0||champion>=CHAMPION_MAX_PARTY||defense<1||defense>32767||
  now>0xffffffu||map<0||map>255)return 0;
 uint32_t delay=(uint32_t)defense*(uint32_t)defense;
 if(delay>0xffffffu-now)return 0;
 memset(source,0,sizeof(*source));memset(payload,0,sizeof(*payload));
 source->type=DM1_EVENT_CHAMPION_SHIELD;source->priority=(uint8_t)champion;
 source->map_time=DM1_MAP_TIME_MAKE(map,now+delay);
 source->b_mapX=(uint8_t)defense;source->b_mapY=(uint8_t)((unsigned)defense>>8);
 /* Fresh unused C=0 is explicit port policy, not original stack bytes. */
 payload->kind=TIMELINE_EVENT_STATUS_TIMEOUT;payload->fireAtTick=now+delay;payload->mapIndex=map;
 payload->aux0=payload->aux2=DM1_EVENT_CHAMPION_SHIELD;payload->aux1=defense;payload->aux4=champion;return 1;
}
int DM1_PC34_C72BindingMatches(const struct DM1_Event_V1* source,
 const struct TimelineEvent_Compat* payload)
{
 if(!source||!payload)return 0;
 unsigned bits=source->b_mapX|((unsigned)source->b_mapY<<8);
 int defense=bits>=32768u?(int)bits-65536:(int)bits;
 return source->type==DM1_EVENT_CHAMPION_SHIELD&&source->priority<CHAMPION_MAX_PARTY&&
  payload->kind==TIMELINE_EVENT_STATUS_TIMEOUT&&payload->aux0==DM1_EVENT_CHAMPION_SHIELD&&
  payload->aux2==DM1_EVENT_CHAMPION_SHIELD&&payload->aux1==defense&&payload->aux4==source->priority&&
  payload->aux3==(int)(source->c_cell|((unsigned)source->c_effect<<8))&&
  !payload->mapX&&!payload->mapY&&!payload->cell&&
  payload->mapIndex==DM1_MAP_TIME_MAP(source->map_time)&&payload->fireAtTick==DM1_MAP_TIME_TIME(source->map_time);
}
int DM1_PC34_C72OwnerMatches(const struct GameWorld_Compat* world,const struct DM1_Event_V1* source)
{
 return world&&source&&source->type==DM1_EVENT_CHAMPION_SHIELD&&world->magic.partyShieldDefense>=-32768&&world->magic.partyShieldDefense<=32767&&
  world->lifecycle.status.partyShieldDefense==world->magic.partyShieldDefense&&
  source->priority<CHAMPION_MAX_PARTY&&world->party.championCount>=0&&
  world->party.championCount<=CHAMPION_MAX_PARTY&&source->priority<world->party.championCount&&
  world->party.champions[source->priority].present;
}

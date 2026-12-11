/* ReDMCSB 2021 MENU.C F0404:1135-1140;
 * TIMELINE.C F0257:1747-1765, F0261:1948-1951. */
#include "dm1_pc34_c70_native_timeline.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "firestaff/dm1/v1/light_power_to_light_amount_pc34_compat.h"
#include <string.h>
static int power_valid(int power){return power>=-15&&power<=15;}
int DM1_PC34_C70PackNew(int power,int ticks,uint32_t now,int map,
    struct DM1_Event_V1* source,struct TimelineEvent_Compat* payload)
{
 if(!source||!payload||!power_valid(power)||ticks<0||ticks>32767||
  map<0||map>255||now>0xffffffu||(uint32_t)ticks>0xffffffu-now)return 0;
 memset(source,0,sizeof(*source));memset(payload,0,sizeof(*payload));
 unsigned word=((unsigned)power&0xffffu);
 source->type=DM1_EVENT_LIGHT;source->map_time=DM1_MAP_TIME_MAKE(map,now+(uint32_t)ticks);
 source->b_mapX=(unsigned char)word;source->b_mapY=(unsigned char)(word>>8);
 payload->kind=TIMELINE_EVENT_MAGIC_LIGHT_DECAY;payload->fireAtTick=now+(uint32_t)ticks;
 payload->mapIndex=map;payload->aux0=power;payload->aux1=DM1_EVENT_LIGHT;
 return 1;
}
int DM1_PC34_C70BindingMatches(const struct DM1_Event_V1* source,
    const struct TimelineEvent_Compat* payload)
{
 if(!source||!payload)return 0;
 unsigned word=source->b_mapX|((unsigned)source->b_mapY<<8);
 int power=word>=32768u?(int)word-65536:(int)word;
 return source->type==DM1_EVENT_LIGHT&&payload->kind==TIMELINE_EVENT_MAGIC_LIGHT_DECAY&&
  power_valid(power)&&payload->aux0==power&&payload->aux1==DM1_EVENT_LIGHT&&
  payload->aux2==source->priority&&payload->aux3==(int)(source->c_cell|((unsigned)source->c_effect<<8))&&
  !payload->aux4&&!payload->mapX&&!payload->mapY&&!payload->cell&&
  payload->mapIndex==DM1_MAP_TIME_MAP(source->map_time)&&
  payload->fireAtTick==DM1_MAP_TIME_TIME(source->map_time);
}
int DM1_PC34_C70Plan(int power,int current,int* amount,int* weaker)
{
 if(!amount||!weaker||!power_valid(power)||current<-32768||current>32767)return 0;
 int magnitude=power<0?-power:power,delta=0;
 *weaker=0;
 if(magnitude) {
  delta=dm1_v1_light_power_to_light_amount_pc34(magnitude)-dm1_v1_light_power_to_light_amount_pc34(magnitude-1);
  if(power<0)delta=-delta;
  *weaker=power<0?-(magnitude-1):magnitude-1;
 }
 /* MagicalLightAmount is a source signed16 field: preserve wrap, no clamp. */
 unsigned word=(unsigned)(current+delta)&65535u;
 *amount=word>=32768u?(int)word-65536:(int)word;
 return 1;
}

int DM1_PC34_C70SpellParameters(int type,int ordinal,int* power,int* ticks)
{
 if(!power||!ticks||ordinal<1||ordinal>6)return 0;
 int strength=(ordinal+1)<<2;
 if(type==0){*power=-((strength>>1)-1);*ticks=10000+((strength-8)<<9);return 1;}
 if(type==1){*power=strength>>2;*ticks=98;return 1;}
 if(type==5){*power=-((strength>>2)+1);*ticks=2000+((strength-3)<<7);return 1;}
 return 0;
}

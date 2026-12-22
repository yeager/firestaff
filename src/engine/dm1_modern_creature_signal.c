#include "dm1_modern_creature_signal.h"

#include <string.h>

#include "dm1_v1_creature_render_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"

/* ReDMCSB DEFS.H:572-586 defines ACTIVE_GROUP GroupThingIndex and Aspect[4];
 * DEFS.H:603-606 names FLIP_BITMAP and IS_ATTACKING. GROUP.C:187-308
 * F0179_GROUP_GetCreatureAspectUpdateTime publishes those bits and schedules
 * its next source event; GROUP.C:374-390 F0182_GROUP_StopAttacking clears
 * the attack bit. This query observes the already-published Aspect only. */

int dm1_modern_creature_signal_read(const struct GameWorld_Compat *world,
                                    int groupIndex,int creatureSlot,
                                    Dm1ModernCreatureSignal *output){
 const struct DungeonThings_Compat *things;
 const struct DungeonGroup_Compat *group;
 const unsigned char *raw;
 int i;
 uint8_t aspect;
 if(!output)return 0;
 memset(output,0,sizeof(*output));
 if(!world||!world->things||groupIndex<0||creatureSlot<0||creatureSlot>=4||
    world->creatureAICount<0||
    world->creatureAICount>DM1_PC34_ACTIVE_GROUP_CAPACITY)return 0;
 things=world->things;
 if(!things->groups||!things->rawThingData[THING_TYPE_GROUP]||
    groupIndex>=things->groupCount||groupIndex>=things->thingCounts[THING_TYPE_GROUP])
  return 0;
 group=&things->groups[groupIndex];
 if(group->next==THING_NONE||group->count>3||
    group->creatureType>=DM1_CREATURE_TYPE_COUNT||
    creatureSlot>group->count||!group->health[creatureSlot])return 0;
 raw=things->rawThingData[THING_TYPE_GROUP]+(size_t)groupIndex*16;
 if((uint16_t)(raw[0]|((uint16_t)raw[1]<<8))!=group->next)return 0;
 for(i=0;i<world->creatureAICount;i++){
  const struct CreatureAIState_Compat *active=&world->creatureAI[i];
  if(active->reserved0!=groupIndex||active->groupMapIndex!=world->partyMapIndex||
     active->creatureType!=group->creatureType)continue;
  aspect=active->aspect[creatureSlot];
  output->gameTick=world->gameTick;
  output->groupThing=(uint16_t)((THING_TYPE_GROUP<<10)|groupIndex);
  output->creatureType=group->creatureType;
  output->creatureSlot=(uint8_t)creatureSlot;
  output->aspect=aspect;
  output->attacking=(aspect&DM1_CREATURE_ASPECT_IS_ATTACKING)!=0;
  output->flipBitmap=(aspect&DM1_CREATURE_ASPECT_FLIP_BITMAP)!=0;
  output->horizontalOffset=aspect&DM1_CREATURE_ASPECT_HMASK;
  output->verticalOffset=(aspect&DM1_CREATURE_ASPECT_VMASK)>>DM1_CREATURE_ASPECT_VSHIFT;
  return 1;
 }
 return 0;
}

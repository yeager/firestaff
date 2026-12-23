#include "dm1_modern_creature_signal.h"
#include "memory_tick_orchestrator_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if(!(expr)) { \
 fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#expr);return 1; \
} } while(0)

int main(void){
 struct GameWorld_Compat *world=calloc(1,sizeof(*world));
 struct DungeonThings_Compat things={0};
 struct DungeonGroup_Compat group={0};
 unsigned char raw[16]={0};
 Dm1ModernCreatureSignal signal={0};
 CHECK(world!=NULL);
 world->things=&things;world->partyMapIndex=2;world->gameTick=412;
 world->creatureAICount=1;
 world->creatureAI[0].reserved0=0;
 world->creatureAI[0].creatureType=0; /* ReDMCSB Giant Scorpion. */
 world->creatureAI[0].groupMapIndex=2;
 world->creatureAI[0].aspect[1]=0xD5; /* Attack, flipped, vertical 2, horizontal 5. */
 things.groups=&group;things.groupCount=1;
 things.thingCounts[THING_TYPE_GROUP]=1;
 things.rawThingData[THING_TYPE_GROUP]=raw;
 group.next=0xfffe;group.creatureType=0;group.count=1;group.health[1]=40;
 raw[0]=0xfe;raw[1]=0xff;
 CHECK(dm1_modern_creature_signal_read(world,0,1,&signal));
 CHECK(signal.groupThing==(THING_TYPE_GROUP<<10)&&signal.creatureType==0&&
       signal.creatureSlot==1&&signal.gameTick==412&&signal.aspect==0xD5);
 CHECK(signal.attacking==1&&signal.flipBitmap==1&&
       signal.horizontalOffset==5&&signal.verticalOffset==2);
 CHECK(!dm1_modern_creature_signal_read(world,0,2,&signal));
 CHECK(signal.aspect==0&&signal.attacking==0);
 group.health[1]=0;
 CHECK(!dm1_modern_creature_signal_read(world,0,1,&signal));
 group.health[1]=40;raw[0]=0xfd;
 CHECK(!dm1_modern_creature_signal_read(world,0,1,&signal));
 raw[0]=0xfe;world->creatureAI[0].reserved0=1;
 CHECK(!dm1_modern_creature_signal_read(world,0,1,&signal));
 world->creatureAI[0].reserved0=0;world->partyMapIndex=3;
 CHECK(!dm1_modern_creature_signal_read(world,0,1,&signal));
 free(world);
 return 0;
}

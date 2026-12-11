#ifndef FIRESTAFF_DM1_PC34_C71_NATIVE_TIMELINE_H
#define FIRESTAFF_DM1_PC34_C71_NATIVE_TIMELINE_H
#include <stdint.h>
struct GameWorld_Compat;
struct DM1_Event_V1;
struct TimelineEvent_Compat;
/* Source CHAMPION.Attributes redraw requests, not champion statistics.
 * Captured by the real frontend consumer; never serialized as game state. */
typedef struct DM1_PC34_C71RedrawReceipt {
 uint32_t sequence,sourceTick;
 uint8_t iconChampionMask,inventoryChampionOrdinal,oldCount,newCount;
} DM1_PC34_C71RedrawReceipt;
/* Observation of an actual native F0209 visibility call; never admission
 * authority and never an input/test flag. Kept apart from combat receipt ring. */
typedef struct DM1_PC34_C71VisibilityReceipt {
 uint64_t sequence;
 uint32_t sourceTick,rngBefore,rngAfter;
 int32_t eventType,groupIndex,invisibilityCount,distance,fromX,fromY,toX,toY;
} DM1_PC34_C71VisibilityReceipt;
int DM1_PC34_C71WorldMatches(const struct GameWorld_Compat* world);
int DM1_PC34_C71PackNew(int ordinal,uint32_t now,int map,
 struct DM1_Event_V1* source,struct TimelineEvent_Compat* payload);
int DM1_PC34_C71BindingMatches(const struct DM1_Event_V1* source,
 const struct TimelineEvent_Compat* payload);
#endif

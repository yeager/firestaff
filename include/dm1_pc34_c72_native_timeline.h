#ifndef FIRESTAFF_DM1_PC34_C72_NATIVE_TIMELINE_H
#define FIRESTAFF_DM1_PC34_C72_NATIVE_TIMELINE_H
#include <stdint.h>
struct GameWorld_Compat;
struct DM1_Event_V1;
struct TimelineEvent_Compat;
/* Actual F0346/F0261 STATUS_BOX owner, never CHAMPION statistics flags. */
typedef struct DM1_PC34_C72StatusRedrawReceipt {
 uint32_t sequence,sourceTick;
 uint8_t championMask;
 int16_t championShieldDefense,partyShieldDefense;
} DM1_PC34_C72StatusRedrawReceipt;
int DM1_PC34_C72HasShieldBorder(int partyDefense,int championDefense);
int DM1_PC34_C72AppliedDefense(int potionPower,int oldDefense);
int DM1_PC34_C72Subtract(int oldDefense,int delta,int* result);
int DM1_PC34_C72PackNew(int champion,int defense,uint32_t now,int map,
 struct DM1_Event_V1* source,struct TimelineEvent_Compat* payload);
int DM1_PC34_C72BindingMatches(const struct DM1_Event_V1* source,
 const struct TimelineEvent_Compat* payload);
int DM1_PC34_C72OwnerMatches(const struct GameWorld_Compat* world,
 const struct DM1_Event_V1* source);
int DM1_PC34_C72CanPublish(const struct GameWorld_Compat* world,int champion,int defense);
int DM1_PC34_C72PublishApplied(struct GameWorld_Compat* world,int champion,int defense);
#endif

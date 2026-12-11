#ifndef FIRESTAFF_DM1_PC34_C73_C74_NATIVE_TIMELINE_H
#define FIRESTAFF_DM1_PC34_C73_C74_NATIVE_TIMELINE_H
#include <stdint.h>
struct GameWorld_Compat;struct DM1_Event_V1;struct TimelineEvent_Compat;struct TickResult_Compat;
typedef struct DM1_PC34_C74StatusRedrawReceipt {
 uint32_t sequence,sourceTick;uint8_t championMask;int16_t partyShieldDefense;
} DM1_PC34_C74StatusRedrawReceipt;
int DM1_PC34_C73C74WorldMatches(const struct GameWorld_Compat* world);
int DM1_PC34_C73PackNew(int ticks,uint32_t now,int map,struct DM1_Event_V1* source,struct TimelineEvent_Compat* payload);
int DM1_PC34_C73SpellTicks(int ordinal);
int DM1_PC34_C74Plan(int ordinal,int oldDefense,int* delta,int* ticks,int* afterDefense);
int DM1_PC34_C74PackNew(int delta,int ticks,uint32_t now,int map,struct DM1_Event_V1* source,struct TimelineEvent_Compat* payload);
int DM1_PC34_C73C74BindingMatches(const struct DM1_Event_V1* source,const struct TimelineEvent_Compat* payload);
int DM1_PC34_C73CanCast(const struct GameWorld_Compat* world,int ordinal,int champion,int disabledTicks);
int DM1_PC34_C73CanWindow(const struct GameWorld_Compat* world,int ticks,int champion,int disabledTicks);
int DM1_PC34_C73CreateSpell(struct GameWorld_Compat* world,int ordinal);
int DM1_PC34_C73CreateWindow(struct GameWorld_Compat* world,int ticks);
int DM1_PC34_C74CanCast(const struct GameWorld_Compat* world,int ordinal,int champion,int disabledTicks);
int DM1_PC34_C74CreateShield(struct GameWorld_Compat* world,int ordinal,struct TickResult_Compat* result);
#endif

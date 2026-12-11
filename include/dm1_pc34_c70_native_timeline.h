#ifndef FIRESTAFF_DM1_PC34_C70_NATIVE_TIMELINE_H
#define FIRESTAFF_DM1_PC34_C70_NATIVE_TIMELINE_H
#include <stdint.h>
struct DM1_Event_V1;
struct TimelineEvent_Compat;
/* F0404/F0257 fresh local EVENT: unused C=0 is an explicit port policy,
 * not a claim about original uninitialized stack bytes. */
int DM1_PC34_C70PackNew(int power,int ticks,uint32_t now,int partyMap,
    struct DM1_Event_V1* source,struct TimelineEvent_Compat* payload);
/* Current EVENT retains opaque Priority/C in aux2/aux3. B is signed16. */
int DM1_PC34_C70BindingMatches(const struct DM1_Event_V1* source,
    const struct TimelineEvent_Compat* payload);
/* F0412 OTHER Light(0), Darkness(1), MagicTorch(5), without RNG/costs. */
int DM1_PC34_C70SpellParameters(int type,int ordinal,int* power,int* ticks);
int DM1_PC34_C70Plan(int power,int currentAmount,int* newAmount,int* weakerPower);
#endif

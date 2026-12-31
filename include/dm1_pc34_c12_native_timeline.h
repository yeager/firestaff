#ifndef FIRESTAFF_DM1_PC34_C12_NATIVE_TIMELINE_H
#define FIRESTAFF_DM1_PC34_C12_NATIVE_TIMELINE_H

struct GameWorld_Compat;
struct DM1_Event_V1;
struct TimelineEvent_Compat;

/* Constructed native PC34 runtime ownership, never an original-save field. */
int DM1_PC34_C12_Validate(const struct GameWorld_Compat *world);
int DM1_PC34_C12_HasState(const struct GameWorld_Compat *world);
void DM1_PC34_C12_Bind(struct GameWorld_Compat *world);
void DM1_PC34_C12_Clear(struct GameWorld_Compat *world);
int DM1_PC34_C12_Schedule(struct GameWorld_Compat *world, int championIndex);
/* Called only after the actual heap pop, with its copied source EVENT. */
int DM1_PC34_C12_Consume(struct GameWorld_Compat *world, int physical,
    const struct DM1_Event_V1 *source, const struct TimelineEvent_Compat *payload);

#endif

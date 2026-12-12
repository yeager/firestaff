#ifndef FIRESTAFF_DM1_PC34_C75_NATIVE_TIMELINE_H
#define FIRESTAFF_DM1_PC34_C75_NATIVE_TIMELINE_H
#include <stdint.h>
struct DM1_Event_V1;
struct TimelineEvent_Compat;
struct GameWorld_Compat;
/* CHAMPION.C F0322: Priority owns champion; B.Attack is unsigned16, not
 * coordinates. C is unowned. Fresh zero C is a port initialization policy. */
int DM1_PC34_C75PackNew(int champion, uint16_t attack, uint32_t now, int map,
    struct DM1_Event_V1* source, struct TimelineEvent_Compat* payload);
int DM1_PC34_C75BindingMatches(const struct DM1_Event_V1* source,
    const struct TimelineEvent_Compat* payload);
/* Native F0323 removes physical source owners without compacting C14 slots.
 * Failure is terminal; compact callers keep their existing separate owner. */
int DM1_PC34_C75CancelChampion(struct GameWorld_Compat* world, int champion);
#endif

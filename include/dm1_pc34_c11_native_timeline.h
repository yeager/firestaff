#ifndef FIRESTAFF_DM1_PC34_C11_NATIVE_TIMELINE_H
#define FIRESTAFF_DM1_PC34_C11_NATIVE_TIMELINE_H

struct GameWorld_Compat;

/* Native PC 3.4 C11 action-lock lifecycle. These entry points reject the
 * legacy compact timeline backend rather than silently falling back. */
int DM1_PC34_C11_Schedule(
    struct GameWorld_Compat *world, int championIndex, int ticks);
int DM1_PC34_C11_MarkActionHand(
    struct GameWorld_Compat *world, int championIndex);
int DM1_PC34_C11_ClearRemovedOwner(
    struct GameWorld_Compat *world, int championIndex);

#endif

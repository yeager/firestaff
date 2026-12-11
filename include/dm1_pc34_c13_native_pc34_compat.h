#ifndef DM1_PC34_C13_NATIVE_PC34_COMPAT_H
#define DM1_PC34_C13_NATIVE_PC34_COMPAT_H
#include "memory_tick_orchestrator_pc34_compat.h"
/* I34E CLIKVIEW F0374 / TIMELINE F0255 / REVIVE F0283. These APIs
 * require an explicitly selected native PC34 runtime, not a save receipt. */
int DM1_PC34_C13ProfileFromGraphicsMd5(const char* graphicsMd5);
int DM1_PC34_C13Census(const struct GameWorld_Compat*);
int DM1_PC34_C13SourceMatches(const struct GameWorld_Compat*,
    const struct DM1_Event_V1*, const struct TimelineEvent_Compat*);
int DM1_PC34_C13Revive(struct GameWorld_Compat*, int championIndex);
int DM1_PC34_C13ScheduleAfterBonesDrop(struct GameWorld_Compat*,
    unsigned short bones, int mapIndex, int mapX, int mapY, int cell);
#endif

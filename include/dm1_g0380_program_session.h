#ifndef DM1_G0380_PROGRAM_SESSION_H
#define DM1_G0380_PROGRAM_SESSION_H
#include "memory_tick_orchestrator_pc34_compat.h"
/* GROUP.C:15 is executable BSS, not a save-owned Type/pointer. F0209:1997
 * stores the entire native Thing including cells. Capture only that numeric
 * value and its authenticated write phase across same-program F0435. */
typedef struct DM1G0380ProgramSessionReceipt {
    uint16_t numericThing;
    uint8_t phase;
    uint8_t carry;
} DM1G0380ProgramSessionReceipt;
int dm1_g0380_program_session_capture(const struct GameWorld_Compat *world,
    int dm1SourceKind,const char *sourceId,DM1G0380ProgramSessionReceipt *out);
/* Non-fallible after successful capture. Never deserialize this receipt,
 * and never validate against old/new allocated pools: stale numeric identity
 * must be interpreted against the newly adopted pools by F0139's reader. */
void dm1_g0380_program_session_apply(struct GameWorld_Compat *world,
    const DM1G0380ProgramSessionReceipt *receipt);
#endif

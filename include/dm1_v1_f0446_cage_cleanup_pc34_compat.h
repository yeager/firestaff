#ifndef FIRESTAFF_DM1_V1_F0446_CAGE_CLEANUP_PC34_COMPAT_H
#define FIRESTAFF_DM1_V1_F0446_CAGE_CLEANUP_PC34_COMPAT_H
#include "memory_tick_orchestrator_pc34_compat.h"
/* MEDIA233 corrected both-square cleanup is admitted only for these
 * verified I34E/I34M programs; early ST MEDIA001 has distinct BUG0_59. */
int dm1_v1_f0446_source_program_admitted_pc34(const char *graphicsMd5);
/* ENDGAME.C:853-875: native C050 on exactly party/Chaos squares is unlinked
 * then freed by Next=NONE; payload bytes stay unchanged. Runtime mirrors
 * retire by coordinates/type, never by assuming native index==runtime slot.
 * Does not touch timeline, projectile EventIndex, RNG, time or GameWon.
 * Missing mirrors are permitted: the physical native record is authoritative.
 * Invalid native chains/raw-decoded records fail before any mutation. */
int dm1_v1_f0446_remove_cages_pc34(struct GameWorld_Compat *world,
    int mapIndex,int partyX,int partyY,int chaosX,int chaosY);
#endif

#ifndef FIRESTAFF_DM1_V1_F0225_NATIVE_INPUT_PC34_COMPAT_H
#define FIRESTAFF_DM1_V1_F0225_NATIVE_INPUT_PC34_COMPAT_H
#include "memory_dungeon_dat_pc34_compat.h"
typedef struct {
    unsigned short chaosThing; /* THING_NONE if F0222 found no Lord Chaos. */
    int nativeCages[4];        /* W, E, N, S; real F0221 C15 owners. */
    int sourceAllowed[4];     /* F0223 elements, independent of occupancy. */
} DM1_F0225NativeInputPc34;
/* Read-only native F0222/F0221/F0223 inputs after the caller's real HNM255.
 * Invalid compact/raw/typed ownership is API failure, never trapped Chaos.
 * Neighbors outside the map are denied walls, as original F0151.
 * No dense fixture fallback, arbitrary 64-link cap, RNG draw or mutation. */
int DM1_F0225_ReadNativeInputPc34(const struct DungeonDatState_Compat *d,
    const struct DungeonThings_Compat *t,int map,int x,int y,
    DM1_F0225NativeInputPc34 *out);
/* World-aware read-only entry: only native party-map C04 byte5 uses
 * authenticated ACTIVE source-slot ownership. Legacy/off-map stay strict. */
struct GameWorld_Compat;
int DM1_F0225_ReadNativeInputForWorldPc34(const struct GameWorld_Compat *world,
    int map,int x,int y,DM1_F0225NativeInputPc34 *out);
#endif

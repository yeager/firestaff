/* Source-only draft: requires the stage5 World header; not compiled yet. */
#include "dm1_g0380_program_session.h"
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "CHECK failed at %d: %s\n", __LINE__, #x); return 1; } } while (0)
#include <string.h>
static struct GameWorld_Compat oldWorld, newWorld;
int main(void)
{
    DM1G0380ProgramSessionReceipt r;
    memset(&oldWorld,0,sizeof(oldWorld));
    memset(&newWorld,0,sizeof(newWorld));
    oldWorld.pc34F0209CurrentGroupPhase=DM1_G0380_PHASE_BOOT_ZERO;
    CHECK(dm1_g0380_program_session_capture(&oldWorld,1,"dm1",&r));
    newWorld.pc34F0209CurrentGroupThing=0x9002;
    newWorld.pc34F0209CurrentGroupPhase=DM1_G0380_PHASE_PARTY_1997;
    dm1_g0380_program_session_apply(&newWorld,&r);
    CHECK(newWorld.pc34F0209CurrentGroupThing==0);
    CHECK(newWorld.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_BOOT_ZERO);
    oldWorld.pc34F0209CurrentGroupThing=0x9001; /* C04 index1, cell2 */
    oldWorld.pc34F0209CurrentGroupPhase=DM1_G0380_PHASE_PARTY_1997;
    CHECK(dm1_g0380_program_session_capture(&oldWorld,1,"dm1",&r));
    /* Old pools may now be freed; receipt contains no pool/type pointer. */
    memset(&oldWorld,0,sizeof(oldWorld));
    dm1_g0380_program_session_apply(&newWorld,&r);
    CHECK(newWorld.pc34F0209CurrentGroupThing==0x9001);
    CHECK(newWorld.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_PARTY_1997);
    /* A stale index is retained, not silently rebound to a different Thing. */
    CHECK(newWorld.pc34F0209CurrentGroupThing==r.numericThing);
    CHECK(dm1_g0380_program_session_capture(&newWorld,1,"csb",&r));
    CHECK(!r.carry);
    newWorld.pc34F0209CurrentGroupThing=0;
    newWorld.pc34F0209CurrentGroupPhase=DM1_G0380_PHASE_BOOT_ZERO;
    dm1_g0380_program_session_apply(&newWorld,&r);
    CHECK(newWorld.pc34F0209CurrentGroupThing==0);
    oldWorld.pc34F0209CurrentGroupPhase=DM1_G0380_PHASE_BOOT_ZERO;
    oldWorld.pc34F0209CurrentGroupThing=0x1001;
    CHECK(!dm1_g0380_program_session_capture(&oldWorld,1,"dm1",&r));
    oldWorld.pc34F0209CurrentGroupPhase=DM1_G0380_PHASE_PARTY_1997;
    oldWorld.pc34F0209CurrentGroupThing=0x1401; /* weapon, not C04 */
    CHECK(!dm1_g0380_program_session_capture(&oldWorld,1,"dm1",&r));
    oldWorld.pc34F0209CurrentGroupPhase=DM1_G0380_PHASE_UNBOUND;
    CHECK(!dm1_g0380_program_session_capture(&oldWorld,1,"dm1",&r));
    CHECK(dm1_g0380_program_session_capture(NULL,0,"dm1",&r)&&!r.carry);
    return 0;
}

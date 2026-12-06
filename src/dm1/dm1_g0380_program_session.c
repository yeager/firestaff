#include "dm1_g0380_program_session.h"
#include <string.h>
int dm1_g0380_program_session_capture(const struct GameWorld_Compat *world,
    int dm1SourceKind,const char *sourceId,DM1G0380ProgramSessionReceipt *out)
{
    if(!out)return 0;
    memset(out,0,sizeof(*out));
    /* BUILTIN_CATALOG is shared with CSB. Kind alone is not DM1 scope. */
    if(!dm1SourceKind||!sourceId||strcmp(sourceId,"dm1"))return 1;
    if(!world)return 0;
    if(world->pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_BOOT_ZERO){
        if(world->pc34F0209CurrentGroupThing!=0)return 0;
    }else if(world->pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_PARTY_1997){
        if(THING_GET_TYPE(world->pc34F0209CurrentGroupThing)!=THING_TYPE_GROUP)return 0;
    }else return 0;
    out->numericThing=world->pc34F0209CurrentGroupThing;
    out->phase=world->pc34F0209CurrentGroupPhase;
    out->carry=1;
    return 1;
}
void dm1_g0380_program_session_apply(struct GameWorld_Compat *world,
    const DM1G0380ProgramSessionReceipt *receipt)
{
    if(!world||!receipt||!receipt->carry)return;
    world->pc34F0209CurrentGroupThing=receipt->numericThing;
    world->pc34F0209CurrentGroupPhase=receipt->phase;
}

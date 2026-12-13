#ifndef FIRESTAFF_CSB_V1_LEGACY_INPUT_QUEUE_V1_H
#define FIRESTAFF_CSB_V1_LEGACY_INPUT_QUEUE_V1_H
#include "dm1_v1_input_command_queue_pc34_compat.h"
#include <stdint.h>
#include <stddef.h>
/* Freeze only the existing SaveImageV1 disk layout. Runtime host/UI
 * identities must never become part of this historically native image. */
typedef struct { int32_t command, x, y; } CSB_V1_LegacyQueuedCommandV1;
typedef struct {
    CSB_V1_LegacyQueuedCommandV1 commands[7];
    uint32_t count;
    int32_t locked;
    int32_t pendingClickPresent;
    int32_t pendingClickX;
    int32_t pendingClickY;
    int32_t pendingClickButtons;
    int32_t pendingClickCommand;
    uint32_t pendingReplayCount;
    uint32_t droppedFullCount;
} CSB_V1_LegacyInputQueueV1;
_Static_assert(sizeof(CSB_V1_LegacyQueuedCommandV1)==12,"legacy command wire size");
_Static_assert(sizeof(CSB_V1_LegacyInputQueueV1)==120,"legacy queue wire size");
_Static_assert(_Alignof(CSB_V1_LegacyInputQueueV1)==4,"legacy queue wire alignment");
_Static_assert(offsetof(CSB_V1_LegacyInputQueueV1,count)==84,"legacy count offset");
_Static_assert(offsetof(CSB_V1_LegacyInputQueueV1,droppedFullCount)==116,"legacy tail offset");
static inline void csb_v1_input_queue_export_legacy_v1(
    const struct Dm1V1InputCommandQueuePc34Compat *runtime, CSB_V1_LegacyInputQueueV1 *disk)
{
    /* Explicit source fields only. An optional host adapter is not a
     * serializable CSB command; borrowed desktop proofs are not saved. */
    unsigned n=0;
    for(unsigned i=0;i<7;i++){
        disk->commands[i].command=runtime->commands[i].hostGameplayPresent?0:runtime->commands[i].command;
        disk->commands[i].x=runtime->commands[i].hostGameplayPresent?0:runtime->commands[i].x;
        disk->commands[i].y=runtime->commands[i].hostGameplayPresent?0:runtime->commands[i].y;
    }
    for(unsigned i=0;i<runtime->count&&i<7;i++){
        if(runtime->commands[i].hostGameplayPresent)continue;
        disk->commands[n].command=runtime->commands[i].command;
        disk->commands[n].x=runtime->commands[i].x;
        disk->commands[n++].y=runtime->commands[i].y;
    }
    disk->count=n;disk->locked=runtime->locked;
    disk->pendingClickPresent=runtime->pendingClickPresent;
    disk->pendingClickX=runtime->pendingClickX;disk->pendingClickY=runtime->pendingClickY;
    disk->pendingClickButtons=runtime->pendingClickButtons;disk->pendingClickCommand=runtime->pendingClickCommand;
    disk->pendingReplayCount=runtime->pendingReplayCount;disk->droppedFullCount=runtime->droppedFullCount;
}
static inline void csb_v1_input_queue_import_legacy_v1(
    const CSB_V1_LegacyInputQueueV1 *disk, struct Dm1V1InputCommandQueuePc34Compat *runtime)
{
    DM1_V1_InputCommandQueue_InitPc34Compat(runtime);
    for(unsigned i=0;i<7;i++){
        runtime->commands[i].command=disk->commands[i].command;
        runtime->commands[i].x=disk->commands[i].x;runtime->commands[i].y=disk->commands[i].y;
    }
    runtime->count=disk->count;runtime->locked=disk->locked;
    runtime->pendingClickPresent=disk->pendingClickPresent;
    runtime->pendingClickX=disk->pendingClickX;runtime->pendingClickY=disk->pendingClickY;
    runtime->pendingClickButtons=disk->pendingClickButtons;runtime->pendingClickCommand=disk->pendingClickCommand;
    runtime->pendingReplayCount=disk->pendingReplayCount;runtime->droppedFullCount=disk->droppedFullCount;
}
#endif

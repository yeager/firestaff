#ifndef DM1_SOURCE_RELEASE_FIXTURE_H
#define DM1_SOURCE_RELEASE_FIXTURE_H
#include "m11_game_view.h"
#include <stdio.h>
/* The public release already consumes ONE accepted source/adapter post.
 * Complete only its exact remaining C254; never drain an unknown queue. */
static int dm1_test_release_pointer_checked(M11_GameViewState *state,
    int x,int y,int buttonMask,unsigned expectedOriginalRemaining,
    M11_GameInputResult *outPublicResult)
{
    if(!outPublicResult)return 0;
    *outPublicResult=M11_GAME_INPUT_IGNORED;
#ifdef DM1_V1_TYPED_COMMAND_METADATA_PC34_COMPAT
    const int usesQueue=M11_GameView_UsesDm1SourceCommandQueue(state);
    /* The optional desktop-drop post is produced only by Original's exact
     * presentation owner. Modern may retain cleanup ownership, but emits
     * only C254, consumed synchronously by the public release call. */
    const unsigned expectedRemaining=state->presentationMode==M12_PRESENTATION_V1_ORIGINAL &&
        !state->showDebugHUD ? expectedOriginalRemaining : 0;
    struct Dm1V1InputCommandQueuePc34Compat *q=&state->dm1V1MovementPipeline.commandQueue;
    const unsigned beforeCount=q->count;
    const uint32_t tick=state->world.gameTick,rng=state->world.masterRng.seed;
    M11_GameInputResult result=M11_GAME_INPUT_IGNORED;
    const char *failure=NULL;
    unsigned postCount=beforeCount;
    if(usesQueue && (q->count || q->pendingClickPresent || q->locked)) {
        failure="nonempty-before-release";goto failed;
    }
    result=M11_GameView_HandlePointerButtonRelease(state,x,y,buttonMask);
    *outPublicResult=result;
    postCount=q->count;
    if(usesQueue) {
        if(expectedRemaining>1 || q->count!=expectedRemaining ||
           (expectedRemaining && (q->commands[0].command!=254 || q->commands[0].hostGameplayPresent))) {
            failure="unexpected-post-release-queue";goto failed;
        }
        if(state->world.gameTick!=tick || state->world.masterRng.seed!=rng) {
            failure="release-advanced-source-time-or-rng";goto failed;
        }
        if(expectedRemaining) {
            (void)M11_GameView_PollDm1SourceCommands(state);
            if(q->count || state->world.gameTick!=tick || state->world.masterRng.seed!=rng) {
                failure="remaining-cleanup-not-consumed-exactly";goto failed;
            }
        }
    }
    /* A legitimate unchecked Modern no-op still owes these invariants. */
    if(state->world.gameTick!=tick || state->world.masterRng.seed!=rng) {
        failure="release-advanced-source-time-or-rng";goto failed;
    }
    if(state->v1InventoryDragActive) {
        failure="desktop-owner-not-cleared";goto failed;
    }
    return 1;
failed:
    /* The original caller's pixel/hand/hold oracles remain unchanged. */
    fprintf(stderr,"SOURCE_RELEASE_FIXTURE reason=%s rc%d mode%d debug%d before%u post%u now%u expectedRemaining%u eye%d hidden%d ignore%d accepted%llu committed%llu GT%u\n",
        failure,(int)result,(int)state->presentationMode,state->showDebugHUD,beforeCount,
        postCount,q->count,expectedRemaining,
        state->v1EyePressActive,state->dm1SourcePointerHidden,state->dm1IgnoreMouseMovements,
        q->desktopAcceptedDownSerial,q->desktopCommittedDownSerial,state->world.gameTick);
    return 0;
#else
    (void)expectedOriginalRemaining;
    *outPublicResult=M11_GameView_HandlePointerButtonRelease(state,x,y,buttonMask);
    return 1;
#endif
}
/* Existing successful-action callers retain the actual public return value;
 * protocol failure is never translated into an accepted action. */
static M11_GameInputResult dm1_test_release_pointer(M11_GameViewState *state,
    int x,int y,int buttonMask,unsigned expectedOriginalRemaining)
{
    M11_GameInputResult publicResult;
    return dm1_test_release_pointer_checked(state,x,y,buttonMask,
        expectedOriginalRemaining,&publicResult)?publicResult:M11_GAME_INPUT_IGNORED;
}
#endif

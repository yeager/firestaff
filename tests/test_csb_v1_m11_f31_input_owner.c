#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include "csb_v1_character_pc34_compat.h"
#include "dm1_v1_input_command_queue_pc34_compat.h"

static int run(CSB_V1_VariantId variant)
{
    M11_GameViewState *s=calloc(1,sizeof(*s));
    CSB_V1_BootProfile *p=calloc(1,sizeof(*p));
    CSB_V1_PartyState party;
    int failures=0;
    if(!s || !p) {free(s);free(p);return 1;}
    csb_v1_runtime_init(&p->runtime,NULL);
    csb_v1_character_init_default(&party);
    party.ChampionCount=2;
    party.LeaderIndex=0;
    party.PartyDirection=0;
    party.Champions[0].CurrentHealth=100;
    party.Champions[1].CurrentHealth=100;
    party.Champions[0].Cell=0;
    party.Champions[1].Cell=1;
    if(csb_v1_runtime_set_party_state(&p->runtime,&party)!=0) {
        free(s);free(p);return 1;
    }
    p->variant_id=variant;
    p->runtime.variant_id=variant;
    s->active=1;
    s->sourceKind=M11_GAME_SOURCE_CSB_BOOT;
    strcpy(s->sourceId,"csb");
    s->csbBootProfile=p;
    struct Dm1V1InputCommandQueuePc34Compat *q=&p->runtime.input_command_queue;
#define CHECK(x) do { if(!(x)) {fprintf(stderr,"F31 %d line %d: %s\n",(int)variant,__LINE__,#x); ++failures;} } while(0)
    (void)M11_GameView_HandlePointerButton(s,290,5,DM1_V1_MOUSE_MASK_LEFT_PC34);
    CHECK(s->csbFmtownsHeldChampionIconOrdinal==1);
    CHECK(s->csbFmtownsChampionBoundArmed);
    (void)M11_GameView_HandlePointerMove(s,300,10);
    CHECK(s->csbFmtownsHeldChampionIconOrdinal==1);
    CHECK(!q->count);
    (void)M11_GameView_HandlePointerMove(s,273,5);
    CHECK(!s->csbFmtownsHeldChampionIconOrdinal);
    CHECK(!s->csbFmtownsChampionBoundArmed);
    CHECK(!q->count);
    (void)M11_GameView_HandlePointerButton(s,310,5,DM1_V1_MOUSE_MASK_LEFT_PC34);
    CHECK(s->csbFmtownsHeldChampionIconOrdinal==2);
    CHECK(s->csbFmtownsChampionBoundArmed);
    /* A queued C129 survives F0357; F0456 releases directly. */
    CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(q,147,0,0));
    CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(q,3,7,8));
    CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(q,129,273,5));
    q->locked=1;
    CHECK(DM1_V1_InputCommandQueue_StorePendingMousePc34Compat(q,310,5,DM1_V1_BUTTON_LEFT,NULL));
    /* A locked queue cannot accept the keyboard command. Unlock before
     * F0361; F0380 resolves the pending click before dispatching C147. */
    q->locked=0;
    (void)M11_GameView_HandleInput(s,M12_MENU_INPUT_FREEZE_TOGGLE);
    CHECK(s->csbGameFrozen);
    CHECK(!s->csbFmtownsHeldChampionIconOrdinal);
    CHECK(!s->csbFmtownsChampionBoundArmed);
    CHECK(q->count==1 && q->commands[0].command==129);
    CHECK(!q->pendingClickPresent && !q->locked);
    (void)M11_GameView_HandleInput(s,M12_MENU_INPUT_FREEZE_TOGGLE);
    CHECK(s->csbGameFrozen && q->count==1 && q->commands[0].command==148);
    (void)M11_GameView_AdvanceIdleTick(s);
    CHECK(!s->csbGameFrozen && !q->count);
    /* With the queue drained, the next click picks up immediately and
     * the following click completes the formation transaction. */
    (void)M11_GameView_HandlePointerButton(s,290,5,DM1_V1_MOUSE_MASK_LEFT_PC34);
    CHECK(s->csbFmtownsHeldChampionIconOrdinal==1 && !q->count);
    (void)M11_GameView_HandlePointerButton(s,310,5,DM1_V1_MOUSE_MASK_LEFT_PC34);
    CHECK(!s->csbFmtownsHeldChampionIconOrdinal && !q->count);
    /* A blocked movement owns F0380 before C140. */
    DM1_V1_InputCommandQueue_InitPc34Compat(q);
    CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(q,3,7,8));
    s->world.disabledMovementTicks=2;
    (void)M11_GameView_HandleInput(s,M12_MENU_INPUT_DISK_MENU);
    CHECK(!s->csbDiskMenuActive);
    CHECK(q->count==2 && q->commands[0].command==3 && q->commands[1].command==140);
    /* F0424 replaces the normal lists on entry and restores them on exit. */
    DM1_V1_InputCommandQueue_InitPc34Compat(q);
    CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(q,140,0,0));
    CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(q,129,273,5));
    q->locked=1;
    CHECK(DM1_V1_InputCommandQueue_StorePendingMousePc34Compat(q,310,5,DM1_V1_BUTTON_LEFT,NULL));
    q->locked=0;
    (void)M11_GameView_HandleInput(s,M12_MENU_INPUT_DISK_MENU);
    CHECK(s->csbDiskMenuActive);
    CHECK(q->count==1 && q->commands[0].command==129);
    CHECK(!q->pendingClickPresent && !q->locked);
    q->locked=1;
    CHECK(DM1_V1_InputCommandQueue_StorePendingMousePc34Compat(q,310,5,DM1_V1_BUTTON_LEFT,NULL));
    (void)M11_GameView_DismissDialogOverlay(s);
    CHECK(!s->csbDiskMenuActive);
    CHECK(q->count==2 && q->commands[0].command==129 && q->commands[1].command==126);
    /* G0460 accepts Esc while resting. G0461 then owns Esc alone.
     * Neither frozen nor resting idle may strand a queued modal command. */
    DM1_V1_InputCommandQueue_InitPc34Compat(q);
    s->world.disabledMovementTicks=0;
    (void)M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE);
    CHECK(s->resting && p->runtime.csbwin_party_sleeping);
    CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(q,129,273,5));
    (void)M11_GameView_HandleInput(s,M12_MENU_INPUT_FREEZE_TOGGLE);
    CHECK(s->resting && !s->csbGameFrozen && q->count==1 && q->commands[0].command==147);
    unsigned int tick=s->world.gameTick;
    (void)M11_GameView_AdvanceIdleTick(s);
    CHECK(s->resting && s->csbGameFrozen && !q->count && s->world.gameTick==tick);
    (void)M11_GameView_HandleInput(s,M12_MENU_INPUT_ACCEPT);
    CHECK(s->resting && s->csbGameFrozen && !q->count);
    (void)M11_GameView_HandleInput(s,M12_MENU_INPUT_FREEZE_TOGGLE);
    CHECK(s->resting && !s->csbGameFrozen);
    CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(q,129,273,5));
    (void)M11_GameView_HandleInput(s,M12_MENU_INPUT_ACCEPT);
    CHECK(s->resting && q->count==1 && q->commands[0].command==146);
    (void)M11_GameView_AdvanceIdleTick(s);
    if(s->resting || p->runtime.csbwin_party_sleeping || q->count)
        fprintf(stderr,"wake diagnostic: resting=%d sleeping=%d count=%u head=%d dispatch=%u\n",
            s->resting,p->runtime.csbwin_party_sleeping,q->count,
            q->count ? q->commands[0].command : 0,p->runtime.input_dispatch_count);
    CHECK(!s->resting && !p->runtime.csbwin_party_sleeping && !q->count);
#undef CHECK
    free(s);free(p);
    return failures;
}
int main(void)
{
    return !!(run(CSB_V1_VARIANT_FMTOWNS_EN)+run(CSB_V1_VARIANT_FMTOWNS_JA));
}

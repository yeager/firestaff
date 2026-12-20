#ifndef CSB_V1_F31_INPUT_OWNER_H
#define CSB_V1_F31_INPUT_OWNER_H
#include "dm1_v1_input_command_queue_pc34_compat.h"
#include "csb_v1_runtime_pc34_compat.h"
#include <string.h>
typedef struct { int armed; } CsbF31ChampionBound;

/* ReDMCSB IO.C:2554 (arm), 1229 (C33), 3340-3344 (bound consumed),
 * COMMAND.C:1632-1634 (C129), :2169-2171 (dispatch).
 * F31 uses M529=4, unlike the PC34 queue's reserved release slots.
 */
static inline int CsbF31EnqueueCommand(struct Dm1V1InputCommandQueuePc34Compat *q,
                         int command, int x, int y)
{
    if (!q || q->locked || q->count >= 4u) return 0;
    return DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(q,command,x,y);
}
/* F0359 saves the raw mouse event while locked. The pending slot is
 * last-writer-wins and F0360 resolves it after unlock. */
/* F0360 re-evaluates the raw click after the active input lists change.
 * This resolver owns the F31 G0447 champion cells only. Other raw
 * coordinates are outside the contract of EnqueueChampionMouse. */
static inline int CsbF31ResolveChampionMouse(void *user, int x, int y, int buttons,
    struct Dm1V1QueuedCommandPc34Compat *out)
{
    const CSB_V1_RuntimeProfile *profile=(const CSB_V1_RuntimeProfile *)user;
    int icon=-1;
    if(!out || !profile || profile->csbwin_party_sleeping ||
       buttons!=DM1_V1_BUTTON_LEFT || y<0 || y>28) return 0;
    if(x>=281 && x<=299 && y<=13) icon=0;
    else if(x>=301 && x<=319 && y<=13) icon=1;
    else if(x>=301 && x<=319 && y>=15) icon=2;
    else if(x>=281 && x<=299 && y>=15) icon=3;
    if(icon<0) return 0;
    out->command=125+icon; out->x=x; out->y=y;
    memset(&out->desktop,0,sizeof(out->desktop));
    return 1;
}
static inline int CsbF31EnqueueChampionMouse(
    struct Dm1V1InputCommandQueuePc34Compat *q, int command, int x, int y)
{
    if(!q || command<125 || command>128) return 0;
    if(q->locked)
        return DM1_V1_InputCommandQueue_StorePendingMousePc34Compat(
            q,x,y,DM1_V1_BUTTON_LEFT,NULL);
    return CsbF31EnqueueCommand(q,command,x,y);
}
static inline int CsbF31Move(CsbF31ChampionBound *b,
    struct Dm1V1InputCommandQueuePc34Compat *q, int x, int y)
{
    if (!b || !q || !b->armed) return 0;
    if (x>=274 && x<=319 && y>=0 && y<=28) return 0;
    b->armed=0; /* the driver clears the bound before callback, even if full. */
    if(q->locked) {
        DM1_V1_InputCommandQueue_StorePendingMousePc34Compat(q,x,y,33,NULL);
        q->pendingClickCommand=DM1_V1_COMMAND_RELEASE_CHAMPION_ICON;
        return 0;
    }
    if(q->count==4u) {
        /* MEDIA510 replaces only the last command, preserving its X/Y. */
        q->commands[3].command=DM1_V1_COMMAND_RELEASE_CHAMPION_ICON;
        return 1;
    }
    return CsbF31EnqueueCommand(q,DM1_V1_COMMAND_RELEASE_CHAMPION_ICON,x,y);
}
static inline void CsbF31ReplayPending(struct Dm1V1InputCommandQueuePc34Compat *q,
    const struct Dm1V1InputCommandQueuePc34Compat *pending,
    Dm1V1PendingMouseResolverPc34Compat resolver, void *user)
{
    if(pending->pendingClickPresent) {
        q->pendingClickPresent=1;
        q->pendingClickX=pending->pendingClickX;
        q->pendingClickY=pending->pendingClickY;
        q->pendingClickButtons=pending->pendingClickButtons;
        q->pendingClickCommand=pending->pendingClickCommand;
        q->pendingClickDesktop=pending->pendingClickDesktop;
        DM1_V1_InputCommandQueue_ResolvePendingMousePc34Compat(q,resolver,user);
        if(!q->pendingClickPresent) return;
        if(q->count<4u)
            DM1_V1_InputCommandQueue_ProcessPendingWithResolverPc34Compat(q,resolver,user);
        else {
            if(pending->pendingClickCommand==DM1_V1_COMMAND_RELEASE_CHAMPION_ICON)
                q->commands[3].command=DM1_V1_COMMAND_RELEASE_CHAMPION_ICON;
            q->pendingClickPresent=0;
            q->pendingClickCommand=0;
            q->pendingReplayCount++;
            memset(&q->pendingClickDesktop,0,sizeof(q->pendingClickDesktop));
        }
    }
}
static inline void CsbF31DiscardInputResolved(
    struct Dm1V1InputCommandQueuePc34Compat *q,
    Dm1V1PendingMouseResolverPc34Compat resolver, void *user)
{
    struct Dm1V1InputCommandQueuePc34Compat pending;
    unsigned int read,write=0;
    if(!q || q->count>4u) return;
    pending=*q;
    q->pendingClickPresent=0;
    /* F0357 MEDIA622 retains C129, not the later C254. */
    for(read=0;read<q->count;read++)
        if(q->commands[read].command==DM1_V1_COMMAND_RELEASE_CHAMPION_ICON)
            q->commands[write++]=q->commands[read];
    q->count=write;
    F0357_COMMAND_DiscardAllInputWithPendingResolverPc34Compat(q,NULL,NULL);
    CsbF31ReplayPending(q,&pending,resolver,user);
}
static inline int CsbF31PrepareDispatch(struct Dm1V1InputCommandQueuePc34Compat *q,
    int dir, int disabled, int projectile_disabled, int projectile_dir)
{
    int command, target;
    if(!q || q->count>4u) return 0;
    if(q->count!=4u || !q->pendingClickPresent) return 1;
    command=q->commands[0].command;
    target=(dir+command-DM1_V1_COMMAND_MOVE_FORWARD)&3;
    if(command<DM1_V1_COMMAND_MOVE_FORWARD || command>DM1_V1_COMMAND_MOVE_LEFT ||
       !(disabled || (projectile_disabled && projectile_dir==target)))
        return 1; /* A dequeue frees a slot before F0360. */
    /* F0380's gate leaves the ring full, but still invokes F0360.
     * Replay C33 with MEDIA510's full-ring replacement before returning. */
    if(q->pendingClickCommand==DM1_V1_COMMAND_RELEASE_CHAMPION_ICON)
        q->commands[3].command=DM1_V1_COMMAND_RELEASE_CHAMPION_ICON;
    q->pendingClickPresent=0;
    q->pendingClickCommand=0;
    q->pendingReplayCount++;
    memset(&q->pendingClickDesktop,0,sizeof(q->pendingClickDesktop));
    return 1;
}

#endif

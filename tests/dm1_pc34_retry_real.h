/* Scripted play without help loses hard fights now and then, as players do.
 * A player saves first and loads again after a loss. dm1retry_checkpoint()
 * does the same with a child process: the child plays on from an exact copy
 * of the game, and when it fails the parent plays the same stretch once more
 * after `wait` more ticks. The wait changes the original's random
 * numbers; nothing else is touched. Runs without help use it, and others
 * when FIRESTAFF_TEST_DM1_RETRY_LIMIT is set. */
#ifndef DM1_PC34_RETRY_REAL_H
#define DM1_PC34_RETRY_REAL_H
#ifndef _WIN32
#include <errno.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#ifndef MAP_ANONYMOUS
#define MAP_ANONYMOUS MAP_ANON
#endif
#endif

static int dm1retry_active(void)
{
    return getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")||getenv("FIRESTAFF_TEST_DM1_RETRY_LIMIT");
}

/* A copied process must not own an audio device: its lock can be held by a
 * thread that the copy does not have. Sounds are still counted without one. */
static void dm1retry_no_audio_device(void)
{
#ifndef _WIN32
    if(dm1retry_active())setenv("SDL_AUDIODRIVER","none",1);
#endif
}

static int dm1retry_checkpoint(M11_GameViewState *s,const char *place,int attempts,int wait)
{
    static int *left;
    static int depth;
    if(!dm1retry_active())return 0;
#ifndef _WIN32
    if(!left) {
        const char *limit=getenv("FIRESTAFF_TEST_DM1_RETRY_LIMIT");
        left=mmap(NULL,sizeof(*left),PROT_READ|PROT_WRITE,MAP_SHARED|MAP_ANONYMOUS,-1,0);
        if(left==MAP_FAILED){left=NULL;return 0;}
        *left=limit?atoi(limit):200;
    }
    for(int attempt=0;attempt<attempts;attempt++) {
        int status=0;
        fflush(NULL);
        pid_t child=fork();
        if(child<0)return 0;
        if(!child) {
            depth++;
            fprintf(stderr,"CHECKPOINT %d %s attempt %d tick%u HP%d/%d/%d\n",depth,place,attempt,s->world.gameTick,
                s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
            for(int i=0;i<attempt*wait;i++)(void)M11_GameView_AdvanceIdleTick(s);
            return attempt;
        }
        while(waitpid(child,&status,0)<0)if(errno!=EINTR)_exit(1);
        if(WIFEXITED(status)&&(WEXITSTATUS(status)==0||WEXITSTATUS(status)==77))_exit(WEXITSTATUS(status));
        if(--*left<0)break;
        fprintf(stderr,"CHECKPOINT %d %s attempt %d lost, tries left %d\n",depth+1,place,attempt,*left);
    }
    fflush(NULL);
    _exit(1);
#else
    (void)s;(void)place;(void)attempts;(void)wait;(void)depth;(void)left;
    return 0;
#endif
}
#endif

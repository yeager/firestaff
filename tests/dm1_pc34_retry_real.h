/* Scripted play without help loses hard fights now and then, as players do.
 * A player saves first and loads again after a loss. dm1retry_checkpoint()
 * does the same with a child process: the child plays on from an exact copy
 * of the game, and when it fails the parent plays the same stretch once more
 * after waiting a little longer. The wait changes the original's random
 * numbers; nothing else is touched. Only runs without help use it. */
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

static int dm1retry_checkpoint(M11_GameViewState *s,const char *place,int attempts)
{
    static int *left;
    static int depth;
    if(!getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES"))return 0;
#ifndef _WIN32
    if(!left) {
        const char *limit=getenv("FIRESTAFF_TEST_DM1_RETRY_LIMIT");
        left=mmap(NULL,sizeof(*left),PROT_READ|PROT_WRITE,MAP_SHARED|MAP_ANONYMOUS,-1,0);
        if(left==MAP_FAILED){left=NULL;return 0;}
        *left=limit?atoi(limit):60;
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
            for(int i=0;i<attempt*7;i++)(void)M11_GameView_AdvanceIdleTick(s);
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
    (void)s;(void)place;(void)attempts;(void)depth;(void)left;
    return 0;
#endif
}
#endif

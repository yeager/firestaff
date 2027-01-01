/* Scripted play without help loses hard fights now and then, as players do.
 * A player saves first and loads again after a loss. dm1retry_checkpoint()
 * does the same with a child process: the child plays on from an exact copy
 * of the game, and when it fails the parent plays the same stretch once more
 * after `wait` more ticks. The wait changes the original's random
 * numbers; nothing else is touched. After many losses without getting
 * further it goes back to an older save, 4, 8, 16, 32 and 64 saves in turn,
 * and counts its progress from there. Runs without help use it, and others
 * when FIRESTAFF_TEST_DM1_RETRY_LIMIT is set. FIRESTAFF_TEST_DM1_RETRY_PATH,
 * a list such as 0,3,1, names the try to begin with at each save, so that a
 * later run can follow an earlier one without its losses. */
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

static int dm1retry_first_try(int save,int attempts)
{
    const char *path=getenv("FIRESTAFF_TEST_DM1_RETRY_PATH");
    while(path&&save-->0)if((path=strchr(path,','))!=NULL)path++;
    return path&&attempts>0?(int)(strtoul(path,NULL,10)%(unsigned)attempts):0;
}

static int dm1retry_checkpoint(M11_GameViewState *s,const char *place,int attempts,int wait)
{
    /* Shared by all copies: tries left, the furthest save since the last time
     * it went back, the losses since it was reached, the save to go back to
     * (0: none), how far back, and the furthest save of all. */
    static int *shared;
    static int depth;
    if(!dm1retry_active())return 0;
#ifndef _WIN32
    if(!shared) {
        const char *limit=getenv("FIRESTAFF_TEST_DM1_RETRY_LIMIT");
        shared=mmap(NULL,6*sizeof(*shared),PROT_READ|PROT_WRITE,MAP_SHARED|MAP_ANONYMOUS,-1,0);
        if(shared==MAP_FAILED){shared=NULL;return 0;}
        shared[0]=limit?atoi(limit):200;
        shared[4]=4;
    }
    for(int tries=0;tries<attempts;tries++) {
        const int attempt=(dm1retry_first_try(depth,attempts)+tries)%attempts;
        int status=0;
        fflush(NULL);
        pid_t child=fork();
        if(child<0)return 0;
        if(!child) {
            depth++;
            fprintf(stderr,"CHECKPOINT %d %s attempt %d tick%u HP%d/%d/%d\n",depth,place,attempt,s->world.gameTick,
                s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
            /* Every 25th save as an original PC 3.4 file, to try elsewhere. */
            if(getenv("FIRESTAFF_TEST_DM1_RETRY_EXPORT")&&depth%25==0&&!attempt) {
                char path[512],from[520];
                snprintf(path,sizeof(path),"%s/%03d.sav",getenv("FIRESTAFF_TEST_DM1_RETRY_EXPORT"),depth);
                snprintf(from,sizeof(from),"%s.fs",path);
                setenv("FIRESTAFF_QUICKSAVE_PATH",from,1);
                if(M11_GameView_QuickSave(s))
                    (void)M11_GameView_ExportQuickSaveAsDM1PC34(from,path);
            }
            for(int i=0;i<attempt*wait;i++)(void)M11_GameView_AdvanceIdleTick(s);
            return attempt;
        }
        while(waitpid(child,&status,0)<0)if(errno!=EINTR)_exit(1);
        if(WIFEXITED(status)&&(WEXITSTATUS(status)==0||WEXITSTATUS(status)==77))_exit(WEXITSTATUS(status));
        if(shared[3]) {
            if(depth+1>shared[3])break;
            shared[3]=0;
            continue;
        }
        if(--shared[0]<0)break;
        fprintf(stderr,"CHECKPOINT %d %s attempt %d lost, tries left %d\n",depth+1,place,attempt,shared[0]);
        if(depth+1>shared[1]) {
            shared[1]=depth+1;shared[2]=0;
            if(shared[1]>shared[5]){shared[5]=shared[1];shared[4]=4;}
        }
        else if(++shared[2]>=40&&shared[1]>shared[4]) {
            shared[3]=shared[1]-shared[4];
            fprintf(stderr,"CHECKPOINT back from %d to %d\n",shared[1],shared[3]);
            shared[1]=shared[3];
            shared[2]=0;
            shared[4]=shared[4]<64?shared[4]*2:4;
            if(depth+1>shared[3])break;
            shared[3]=0;
        }
    }
    fflush(NULL);
    _exit(1);
#else
    (void)s;(void)place;(void)attempts;(void)wait;(void)depth;(void)shared;
    return 0;
#endif
}
#endif

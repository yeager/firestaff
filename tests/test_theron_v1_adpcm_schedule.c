#include "theron_v1_adpcm_schedule.h"
#include "theron_v1_adpcm_media.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Quotient/remainder reference for both short and long clock intervals. */
static TheronV1AdpcmAdvanceResult reference_advance(
    TheronV1AdpcmSchedule *s,uint64_t ticks)
{
    uint64_t denominator=THERON_V1_MASTER_HZ_NUM;
    uint64_t numerator=(uint64_t)s->rate*THERON_V1_MASTER_HZ_DEN;
    uint64_t whole=ticks/denominator,rem=ticks%denominator;
    uint32_t room=THERON_V1_ADPCM_PENDING_MAX-s->pending;
    if (whole>UINT64_MAX/numerator) return THERON_V1_ADPCM_ADVANCE_OVERFLOW;
    uint64_t frames=whole*numerator,tail=rem*numerator+s->phase;
    uint64_t extra=tail/denominator;
    if (extra>UINT64_MAX-frames) return THERON_V1_ADPCM_ADVANCE_OVERFLOW;
    if (frames>room || extra>room-frames) return THERON_V1_ADPCM_ADVANCE_QUEUE_FULL;
    s->pending+=(uint32_t)(frames+extra);
    s->phase=tail%denominator;
    return THERON_V1_ADPCM_ADVANCE_OK;
}

static void check_advance_equivalence(void)
{
    const uint32_t rates[]={1,44100,48000,INT32_MAX};
    const uint64_t ticks[]={0,1,3,7,23,450,THERON_V1_MASTER_HZ_NUM-1,
        THERON_V1_MASTER_HZ_NUM,THERON_V1_MASTER_HZ_NUM+1,UINT64_MAX};
    const uint64_t phases[]={0,123456789,THERON_V1_MASTER_HZ_NUM-1};
    const uint32_t pending[]={0,THERON_V1_ADPCM_PENDING_MAX-1,
        THERON_V1_ADPCM_PENDING_MAX};
    for (unsigned r=0;r<sizeof rates/sizeof rates[0];r++)
    for (unsigned t=0;t<sizeof ticks/sizeof ticks[0];t++)
    for (unsigned p=0;p<sizeof phases/sizeof phases[0];p++)
    for (unsigned q=0;q<sizeof pending/sizeof pending[0];q++) {
        TheronV1AdpcmSchedule actual={0},expected={0};
        assert(theron_v1_adpcm_schedule_init(&actual,rates[r]));
        actual.phase=phases[p]; actual.pending=pending[q]; expected=actual;
        TheronV1AdpcmAdvanceResult a=theron_v1_adpcm_schedule_advance(&actual,ticks[t]);
        TheronV1AdpcmAdvanceResult b=reference_advance(&expected,ticks[t]);
        assert(a==b && actual.phase==expected.phase && actual.pending==expected.pending);
    }
}

static size_t drain(TheronV1AdpcmSchedule *s)
{
    int16_t pcm[THERON_V1_ADPCM_MIX_MAX*2];
    size_t total=0;
    while (s->pending) {
        memset(pcm,0,sizeof pcm);
        size_t n=theron_v1_adpcm_schedule_mix(s,pcm,THERON_V1_ADPCM_MIX_MAX);
        assert(n && n<=THERON_V1_ADPCM_MIX_MAX);
        total+=n;
    }
    return total;
}
static void clock_test(void)
{
    check_advance_equivalence();
    TheronV1AdpcmSchedule s={0};
    assert(theron_v1_adpcm_schedule_advance(&s,1)==THERON_V1_ADPCM_ADVANCE_INVALID);
    assert(!theron_v1_adpcm_schedule_init(&s,0));
    assert(theron_v1_adpcm_schedule_init(&s,48000));
    size_t total=0;
    for (unsigned i=0;i<1000;++i) {
        assert(theron_v1_adpcm_schedule_advance(&s,100000)==THERON_V1_ADPCM_ADVANCE_OK);
        assert(theron_v1_adpcm_schedule_advance(&s,136250)==THERON_V1_ADPCM_ADVANCE_OK);
        total+=drain(&s);
    }
    /* 236250000 master ticks = exactly 11 seconds. */
    assert(total==528000 && !s.phase && !s.pending);
    assert(theron_v1_adpcm_schedule_advance(&s,1)==THERON_V1_ADPCM_ADVANCE_OK);
    uint64_t phase=s.phase;
    assert(theron_v1_adpcm_schedule_advance(&s,UINT64_MAX)==THERON_V1_ADPCM_ADVANCE_QUEUE_FULL);
    assert(s.phase==phase && !s.pending);
    assert(theron_v1_adpcm_schedule_advance(&s,1000000)==THERON_V1_ADPCM_ADVANCE_OK);
    uint32_t pending=s.pending; phase=s.phase;
    assert(theron_v1_adpcm_schedule_advance(&s,1000000)==THERON_V1_ADPCM_ADVANCE_QUEUE_FULL);
    assert(s.pending==pending && s.phase==phase);
    TheronV1AdDispatchResult result=THERON_V1_AD_DISPATCH_BUSY;
    assert(!theron_v1_adpcm_schedule_dispatch(&s,THERON_V1_AUDIO_AD_STOP,
        NULL,NULL,NULL,NULL,&result) && result==THERON_V1_AD_DISPATCH_BUSY);
    TheronV1AdpcmStatReads reads={1,0,0x20,0};
    TheronV1AdpcmStatRegisters regs={0};
    assert(theron_v1_adpcm_schedule_dispatch(&s,THERON_V1_AUDIO_AD_STAT,
        NULL,NULL,&reads,&regs,&result));
    assert(result==THERON_V1_AD_DISPATCH_OK && regs.a==32 && regs.x==1);
    assert(drain(&s)==pending);
    assert(theron_v1_adpcm_schedule_init(&s,INT32_MAX));
    assert(theron_v1_adpcm_schedule_advance(&s,1)==THERON_V1_ADPCM_ADVANCE_OK);
    assert(theron_v1_adpcm_schedule_advance(&s,UINT64_MAX)==THERON_V1_ADPCM_ADVANCE_OVERFLOW);
}
static Theron_V1_AdpcmDevice devices[2];
static int region(const char *path,bool jp)
{
    if (!path) return 77;
    size_t size=jp?8102640u:8104992u;
    FILE *f=fopen(path,"rb"); if(!f) return 1;
    uint8_t *raw=malloc(size); assert(raw);
    assert(fread(raw,1,size,f)==size && fgetc(f)==EOF); fclose(f);
    Theron_V1_AdpcmMedia *m=theron_v1_adpcm_media_open(raw,size,
        jp?THERON_TRACK02_MD5_JP_BIN:THERON_TRACK02_MD5_US_BIN);
    free(raw); assert(m);
    TheronV1AdpcmSchedule s[2];
    const uint8_t zp[8]={8,0,0,0,0,0,0,0};
    for (unsigned i=0;i<2;++i) {
        theron_v1_adpcm_init(&devices[i]);
        assert(theron_v1_adpcm_media_load(m,&devices[i],
            (jp?3590u:3234u)+1626u,32,0,8));
        assert(theron_v1_adpcm_schedule_init(&s[i],48000));
        TheronV1AdDispatchResult r;
        assert(theron_v1_adpcm_schedule_dispatch(&s[i],THERON_V1_AUDIO_AD_PLAY,
            zp,&devices[i],NULL,NULL,&r) && r==THERON_V1_AD_DISPATCH_OK);
    }
    /* Split the same elapsed interval differently; compare actual decoded
     * audio, including the silent tail after the short source window. */
    assert(theron_v1_adpcm_schedule_advance(&s[0],250000)==THERON_V1_ADPCM_ADVANCE_OK);
    assert(theron_v1_adpcm_schedule_advance(&s[1],100000)==THERON_V1_ADPCM_ADVANCE_OK);
    assert(theron_v1_adpcm_schedule_advance(&s[1],150000)==THERON_V1_ADPCM_ADVANCE_OK);
    assert(s[0].pending==s[1].pending && s[0].phase==s[1].phase);
    int16_t a[1200]={0}, b[1200]={0};
    size_t offsets[2]={0};
    while (s[0].pending || s[1].pending) {
        size_t n=theron_v1_adpcm_schedule_mix(&s[0],a+2*offsets[0],256);
        size_t k=theron_v1_adpcm_schedule_mix(&s[1],b+2*offsets[1],37);
        offsets[0]+=n; offsets[1]+=k;
        assert(offsets[0]<=600 && offsets[1]<=600);
    }
    assert(offsets[0]==offsets[1] && !memcmp(a,b,offsets[0]*2*sizeof *a));
    bool audible=false;
    for(size_t j=0;j<offsets[0]*2;++j) if(a[j]) audible=true;
    assert(audible);
    TheronV1AdDispatchResult r;
    for (unsigned i=0;i<2;++i)
        assert(theron_v1_adpcm_schedule_dispatch(&s[i],THERON_V1_AUDIO_AD_STOP,
            NULL,&devices[i],NULL,NULL,&r) && r==THERON_V1_AD_DISPATCH_OK);
    theron_v1_adpcm_media_close(m); return 0;
}
int main(void)
{
    clock_test();
    int jp=region(getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),true);
    int us=region(getenv("FIRESTAFF_THERON_TRACK02_RAW"),false);
    if(jp==1 || us==1) return 1;
    if(jp==77 && us==77) return 77;
    puts("Master-clock ADPCM scheduling passed"); return 0;
}

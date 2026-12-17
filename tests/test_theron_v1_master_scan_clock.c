#include "theron_v1_master_scan_clock.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    TheronV1MasterScanClock *clock;
    uint64_t lines[16],ticks[16];
    unsigned count;
} Probe;

static void boundary(void *context,uint64_t line,uint64_t tick)
{
    Probe *p=context;
    assert(p->count<16);
    assert(p->clock->advancing && p->clock->phase==0);
    assert(p->clock->completed_lines==line && p->clock->elapsed_master==tick);
    assert(!theron_v1_master_scan_advance(p->clock,1,0,NULL,NULL));
    p->lines[p->count]=line;
    p->ticks[p->count++]=tick;
}

static void unchanged(const TheronV1MasterScanClock *a,const TheronV1MasterScanClock *b)
{
    assert(a->completed_lines==b->completed_lines && a->elapsed_master==b->elapsed_master &&
        a->phase==b->phase && a->initialized==b->initialized && a->advancing==b->advancing);
}

int main(void)
{
    TheronV1MasterScanClock c={0},before,other={0};
    Probe p={.clock=&c};
    assert(!theron_v1_master_scan_advance(&c,1,0,NULL,NULL));
    assert(!theron_v1_master_scan_init(&c,1365,0));
    assert(!c.initialized);
    assert(theron_v1_master_scan_init(&c,1362,7));
    assert(theron_v1_master_scan_advance_cpu(&c,1,THERON_CPU_CLOCK_HIGH,1,boundary,&p));
    assert(p.count==1 && p.lines[0]==8 && p.ticks[0]==3 && c.phase==0);
    assert(theron_v1_master_scan_advance_cpu(&c,228,THERON_CPU_CLOCK_LOW,2,boundary,&p));
    assert(p.count==3 && p.ticks[1]==1368 && p.ticks[2]==2733 &&
        c.completed_lines==10 && c.phase==6 && c.elapsed_master==2739);
    before=c;
    assert(!theron_v1_master_scan_advance(&c,1365,0,boundary,&p));
    unchanged(&c,&before);
    assert(!theron_v1_master_scan_advance(&c,1365,1,NULL,NULL));
    unchanged(&c,&before);
    assert(!theron_v1_master_scan_advance_cpu(&c,UINT64_MAX,THERON_CPU_CLOCK_LOW,1,boundary,&p));
    assert(!theron_v1_master_scan_advance_cpu(&c,0,(TheronV1CpuClockSpeed)9,0,NULL,NULL));
    unchanged(&c,&before);
    assert(p.count==3);
    assert(theron_v1_master_scan_init(&c,1364,UINT64_MAX));
    before=c;
    assert(!theron_v1_master_scan_advance(&c,1,1,boundary,&p));
    unchanged(&c,&before);
    assert(theron_v1_master_scan_advance(&c,0,0,NULL,NULL));
    assert(theron_v1_master_scan_init(&c,0,0));
    c.elapsed_master=UINT64_MAX-2; /* Exercise the counter overflow guard. */
    before=c;
    assert(!theron_v1_master_scan_advance(&c,3,1,boundary,&p));
    unchanged(&c,&before);
    /* Arbitrary phases and split advances agree with direct arithmetic. */
    for (unsigned phase=0;phase<1365;++phase) {
        assert(theron_v1_master_scan_init(&c,(uint16_t)phase,20));
        assert(theron_v1_master_scan_init(&other,(uint16_t)phase,20));
        Probe split={.clock=&c}, whole={.clock=&other};
        assert(theron_v1_master_scan_advance_cpu(&c,19,THERON_CPU_CLOCK_LOW,4,boundary,&split));
        assert(theron_v1_master_scan_advance_cpu(&c,843,THERON_CPU_CLOCK_HIGH,4,boundary,&split));
        assert(theron_v1_master_scan_advance(&other,19u*12u+843u*3u,4,boundary,&whole));
        unchanged(&c,&other);
        assert(split.count==whole.count);
        for (unsigned i=0;i<split.count;++i)
            assert(split.lines[i]==whole.lines[i] && split.ticks[i]==whole.ticks[i]);
        assert(c.phase==(phase+19u*12u+843u*3u)%1365u);
    }
    puts("PASS: master scan clock boundaries and overflow");
    return 0;
}

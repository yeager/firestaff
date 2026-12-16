#include "theron_v1_host_scan_frame.h"
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdlib.h>

typedef struct {
    TheronV1VdcDisplayClock *clock;
    unsigned lines, samples, commits, sat, next_line;
    int phase;
    bool acknowledge_sample, stop;
    uint8_t *switch_control;
} Probe;

static bool observe(void *opaque, TheronV1HostScanEvent event,
                    unsigned line, int flags)
{
    Probe *p=opaque;
    uint8_t status;
    if (p->stop) return false;
    switch (event) {
    case THERON_HOST_SCAN_BEFORE_LINE:
        assert(p->phase==0 && flags==0);
        if (p->switch_control) {
            unsigned expected=p->next_line<263u?p->next_line:p->next_line-262u;
            assert(line==expected);
            if (line==262u) *p->switch_control=0;
        } else assert(line==p->next_line);
        ++p->lines; p->phase=1; break;
    case THERON_HOST_SCAN_LINE_STARTED:
        assert(p->phase==1);
        p->phase=(flags & THERON_V1_SCAN_VBLANK)?2:4; break;
    case THERON_HOST_SCAN_VBLANK_SAMPLED:
        assert(p->phase==2 && !p->clock->irq_asserted);
        ++p->samples;
        if (p->acknowledge_sample) {
            assert(theron_v1_vdc_display_status_read(p->clock,&status));
            assert(status==0x20);
        }
        p->phase=3; break;
    case THERON_HOST_SCAN_VBLANK_COMMITTED:
        assert(p->phase==3 && p->clock->irq_asserted==!p->acknowledge_sample);
        ++p->commits;
        if (!p->acknowledge_sample) {
            assert(theron_v1_vdc_display_status_read(p->clock,&status));
            assert(status==0x20);
        }
        p->phase=4; break;
    case THERON_HOST_SCAN_BEFORE_LINE_END:
        assert(p->phase==4);
        p->phase=0; ++p->next_line; break;
    case THERON_HOST_SCAN_SAT_IRQ:
        assert(p->phase==0 && (flags & THERON_V1_SCAN_SAT_IRQ));
        ++p->sat;
        assert(theron_v1_vdc_display_status_read(p->clock,&status));
        assert(status & 8u);
        break;
    default: assert(false);
    }
    return true;
}

typedef struct { uint8_t control; unsigned lines; } WrapProbe;

static bool avoid_wrap(void *opaque, TheronV1HostScanEvent event,
                       unsigned line, int flags)
{
    WrapProbe *probe=opaque;
    (void)flags;
    if (event==THERON_HOST_SCAN_BEFORE_LINE) {
        ++probe->lines;
        if (line==261u) probe->control=4;
        if (line==262u) probe->control=0;
    }
    return true;
}

typedef struct {
    unsigned events;
    unsigned long long digest;
} EventDigest;

static bool digest_event(void *opaque, TheronV1HostScanEvent event,
                         unsigned line, int flags)
{
    EventDigest *d=opaque;
    d->digest=d->digest*1099511628211ull +
        (unsigned)event*65536u + line*16u + (unsigned)flags;
    ++d->events;
    return true;
}

static bool stop_after_start(void *opaque, TheronV1HostScanEvent event,
                             unsigned line, int flags)
{
    (void)opaque; (void)line; (void)flags;
    return event!=THERON_HOST_SCAN_LINE_STARTED;
}

static void test_incremental(void)
{
    Theron_V1_VdcDevice *a=calloc(1,sizeof *a), *b=calloc(1,sizeof *b);
    assert(a && b);
    theron_v1_vdc_device_init(a);
    theron_v1_vdc_device_init(b);
    a->ports.registers[5]=b->ports.registers[5]=8;
    a->ports.registers[0x0c]=b->ports.registers[0x0c]=0x2302;
    a->ports.registers[0x0d]=b->ports.registers[0x0d]=0x00c7;
    a->ports.registers[0x0e]=b->ports.registers[0x0e]=0x00e2;
    a->ports.registers[15]=b->ports.registers[15]=1;
    a->sat_dma.pending=b->sat_dma.pending=true;
    TheronV1VdcDisplayClock full={0}, stepped={0};
    EventDigest x={0}, y={0};
    uint8_t control=0;
    assert(theron_v1_host_scan_line(&stepped,&control,digest_event,&y)==
        THERON_HOST_SCAN_STEP_INVALID);
    assert(theron_v1_host_scan_frame(&full,a,&control,digest_event,&x));
    assert(theron_v1_vdc_display_frame_begin(&stepped,b));
    assert(theron_v1_host_scan_line(&stepped,NULL,digest_event,&y)==
        THERON_HOST_SCAN_STEP_INVALID);
    unsigned lines=0;
    TheronV1HostScanStep step;
    do {
        step=theron_v1_host_scan_line(&stepped,&control,digest_event,&y);
        ++lines;
        assert(lines<=263 && step!=THERON_HOST_SCAN_STEP_INVALID);
    } while (step==THERON_HOST_SCAN_STEP_MORE);
    assert(step==THERON_HOST_SCAN_STEP_WRAPPED && lines==262);
    assert(x.events==y.events && x.digest==y.digest);
    assert(full.status==stepped.status && full.irq_asserted==stepped.irq_asserted);
    assert(full.scan.line==stepped.scan.line &&
        full.scan.display_counter==stepped.scan.display_counter &&
        a->sat_dma.scanlines_to_completion==b->sat_dma.scanlines_to_completion);
    assert(theron_v1_host_scan_line(&stepped,&control,digest_event,&y)==
        THERON_HOST_SCAN_STEP_INVALID);
    assert(theron_v1_vdc_display_frame_begin(&stepped,b));
    assert(theron_v1_host_scan_line(&stepped,&control,stop_after_start,NULL)==
        THERON_HOST_SCAN_STEP_INVALID);
    assert(stepped.scan.active && stepped.scan.line_started);
    assert(theron_v1_host_scan_line(&stepped,&control,digest_event,&y)==
        THERON_HOST_SCAN_STEP_INVALID);
    free(a); free(b);
}

int main(void)
{
    test_incremental();
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    assert(vdc);
    theron_v1_vdc_device_init(vdc);
    vdc->ports.registers[5]=8;
    /* Timing registers from the authenticated cold JP display.
     * The interrupt enables below are controlled test stimuli. */
    vdc->ports.registers[0x0c]=0x2302;
    vdc->ports.registers[0x0d]=0x00c7;
    vdc->ports.registers[0x0e]=0x00e2;
    vdc->ports.registers[15]=1;
    vdc->sat_dma.pending=true;
    TheronV1VdcDisplayClock clock={0};
    Probe probe={.clock=&clock};
    uint8_t control=0;
    assert(!theron_v1_host_scan_frame(&clock,vdc,NULL,observe,&probe));
    assert(!clock.device);
    assert(theron_v1_host_scan_frame(&clock,vdc,&control,observe,&probe));
    assert(probe.lines==262 && probe.samples==1 && probe.commits==1 && probe.sat==1);
    assert(!clock.scan.active && !clock.scan.line && !clock.irq_asserted);
    probe=(Probe){.clock=&clock,.acknowledge_sample=true};
    control=4;
    assert(theron_v1_host_scan_frame(&clock,vdc,&control,observe,&probe));
    assert(probe.lines==263 && probe.samples==1 && probe.commits==1 && !probe.sat);
    probe=(Probe){.clock=&clock,.switch_control=&control};
    assert(theron_v1_host_scan_frame(&clock,vdc,&control,observe,&probe));
    assert(probe.lines==524 && probe.samples==1 && probe.commits==1);
    probe=(Probe){.clock=&clock,.stop=true};
    assert(!theron_v1_host_scan_frame(&clock,vdc,&control,observe,&probe));
    assert(clock.scan.active); /* No implicit rollback after callback failure. */
    assert(!theron_v1_host_scan_frame(&clock,vdc,&control,observe,&probe));
    TheronV1VdcDisplayClock bounded={0};
    WrapProbe wrap={0};
    assert(!theron_v1_host_scan_frame(&bounded,vdc,&wrap.control,avoid_wrap,&wrap));
    assert(wrap.lines==524 && bounded.scan.active);
    free(vdc);
    return 0;
}

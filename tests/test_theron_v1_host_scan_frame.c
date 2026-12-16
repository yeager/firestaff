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
} Probe;

static bool observe(void *opaque, TheronV1HostScanEvent event,
                    unsigned line, int flags)
{
    Probe *p=opaque;
    uint8_t status;
    if (p->stop) return false;
    switch (event) {
    case THERON_HOST_SCAN_BEFORE_LINE:
        assert(p->phase==0 && line==p->next_line && flags==0);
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

int main(void)
{
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    assert(vdc);
    theron_v1_vdc_device_init(vdc);
    vdc->ports.registers[5]=8;
    /* A complete display period avoids repeating VBlank within a frame. */
    vdc->ports.registers[0x0c]=0x1002;
    vdc->ports.registers[0x0d]=199;
    vdc->ports.registers[0x0e]=42;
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
    probe=(Probe){.clock=&clock,.stop=true};
    assert(!theron_v1_host_scan_frame(&clock,vdc,&control,observe,&probe));
    assert(clock.scan.active); /* No implicit rollback after callback failure. */
    assert(!theron_v1_host_scan_frame(&clock,vdc,&control,observe,&probe));
    free(vdc);
    return 0;
}

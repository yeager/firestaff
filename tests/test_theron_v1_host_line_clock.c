#include "theron_v1_host_line_clock.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    TheronV1HostLineClock *owner;
    unsigned started, before, ended, blank, fail_line;
    bool fail, reenter;
} Probe;

static bool event(void *context,TheronV1HostScanEvent event,unsigned line,int flags)
{
    Probe *p=context;
    assert(p->owner->busy && p->owner->master.phase==0);
    if (p->reenter) {
        uint64_t consumed=123;
        assert(theron_v1_host_line_clock_advance(p->owner,1,1,&consumed)==
            THERON_HOST_LINE_CLOCK_INVALID && consumed==0);
        assert(!theron_v1_host_line_clock_next_frame(p->owner));
        p->reenter=false;
    }
    if (event==THERON_HOST_SCAN_BEFORE_LINE) {
        assert(line==p->before++);
    } else if (event==THERON_HOST_SCAN_LINE_STARTED) {
        assert(line==p->started++);
    } else if (event==THERON_HOST_SCAN_VBLANK_SAMPLED) {
        assert(flags&THERON_V1_SCAN_VBLANK);
        ++p->blank;
        if (p->fail && line==p->fail_line) return false;
    } else if (event==THERON_HOST_SCAN_BEFORE_LINE_END) {
        assert(line==p->ended++);
    }
    return true;
}

typedef struct {
    TheronV1HostLineClock *line;
    unsigned sampled, committed, ended;
    bool ack;
} BlankProbe;

static bool blank_event(void *opaque,TheronV1HostScanEvent event,unsigned row,int flags)
{
    BlankProbe *p=opaque;
    TheronV1VdcDisplayClock *d=p->line->display;
    if (row!=6u) return true;
    if (event==THERON_HOST_SCAN_VBLANK_SAMPLED) {
        assert((flags&THERON_V1_SCAN_VBLANK) && p->line->master.phase==234);
        assert(d->vblank_phase==2 && (d->status&0x20u) && !d->irq_asserted);
        ++p->sampled;
        if (p->ack) {
            uint8_t status=0;
            assert(theron_v1_vdc_display_status_read(d,&status) && (status&0x20u));
        }
    } else if (event==THERON_HOST_SCAN_VBLANK_COMMITTED) {
        assert(p->line->master.phase==240 && !d->vblank_phase);
        assert(d->irq_asserted==!p->ack);
        ++p->committed;
    } else if (event==THERON_HOST_SCAN_BEFORE_LINE_END) {
        assert(p->line->master.phase==0);
        ++p->ended;
    }
    return true;
}

static void blank_phases(bool ack)
{
    Theron_V1_VdcDevice *v=calloc(1,sizeof *v);
    assert(v);
    theron_v1_vdc_device_init(v);
    v->ports.registers[0x0a]=0x0503;
    v->ports.registers[0x0b]=0x0327;
    v->ports.registers[0x0c]=0x0202;
    v->ports.registers[0x0d]=1;
    v->ports.registers[0x0e]=16;
    /* Enable VBlank only immediately before the sample. */
    TheronV1VdcDisplayClock d={0};
    TheronV1HostLineClock l={0};
    uint8_t control=5;
    BlankProbe p={.line=&l,.ack=ack};
    assert(theron_v1_vdc_display_frame_begin(&d,v));
    assert(theron_v1_host_line_clock_bind(&l,&d,&control,0,0,blank_event,&p));
    l.draw_phase_enabled=true;
    uint64_t used=0;
    assert(theron_v1_host_line_clock_advance(&l,7u*1365u+233u,8,&used)==
        THERON_HOST_LINE_CLOCK_ADVANCED && used==7u*1365u+233u);
    assert(d.vblank_phase==1 && d.scan.line_started && !d.status && !d.irq_asserted);
    v->ports.registers[5]=8;
    assert(theron_v1_host_line_clock_advance(&l,1,1,&used)==
        THERON_HOST_LINE_CLOCK_ADVANCED && p.sampled==1 && !p.committed);
    assert(theron_v1_host_line_clock_advance(&l,5,1,&used)==
        THERON_HOST_LINE_CLOCK_ADVANCED && !p.committed);
    assert(theron_v1_host_line_clock_advance(&l,1,1,&used)==
        THERON_HOST_LINE_CLOCK_ADVANCED && p.committed==1 && !p.ended);
    assert(theron_v1_host_line_clock_advance(&l,1125,1,&used)==
        THERON_HOST_LINE_CLOCK_ADVANCED && p.ended==1);
    free(v);
}

int main(void)
{
    blank_phases(false); blank_phases(true);
    Theron_V1_VdcDevice *device=calloc(1,sizeof *device);
    assert(device);
    theron_v1_vdc_device_init(device);
    device->ports.registers[0x0c]=0x0202;
    device->ports.registers[0x0d]=239;
    device->ports.registers[0x0e]=16;
    TheronV1VdcDisplayClock display={0};
    TheronV1HostLineClock owner={0};
    uint8_t vce=0;
    Probe p={.owner=&owner,.reenter=true};
    uint64_t used=999;
    assert(!theron_v1_host_line_clock_bind(&owner,&display,&vce,0,0,event,&p));
    assert(theron_v1_vdc_display_frame_begin(&display,device));
    assert(theron_v1_host_line_clock_bind(&owner,&display,&vce,1360,0,event,&p));
    assert(theron_v1_host_line_clock_advance(&owner,5,0,&used)==
        THERON_HOST_LINE_CLOCK_INVALID && !used && owner.master.phase==1360);
    TheronV1HucTimer timer={0};
    theron_v1_huc_timer_init(&timer);
    assert(theron_v1_host_line_clock_attach_timer(&owner,&timer));
    assert(!theron_v1_host_line_clock_attach_timer(&owner,&timer));
    assert(theron_v1_huc_timer_write(&timer,0,0));
    assert(theron_v1_huc_timer_write(&timer,1,1));
    assert(theron_v1_host_line_clock_advance_cpu(&owner,1,THERON_CPU_CLOCK_HIGH,0,&used)==
        THERON_HOST_LINE_CLOCK_ADVANCED && used==3 && !p.before && owner.master.phase==1363);
    assert(theron_v1_host_line_clock_advance(&owner,2,1,&used)==
        THERON_HOST_LINE_CLOCK_ADVANCED && used==2 && p.before==1 && p.started==1 && p.ended==1);
    assert(timer.divider==3067);
    uint64_t until_wrap=261u*1365u;
    assert(theron_v1_host_line_clock_advance(&owner,until_wrap+7,262,&used)==
        THERON_HOST_LINE_CLOCK_FRAME && used==until_wrap);
    assert(theron_v1_huc_timer_pending(&timer));
    assert(owner.between_frames && owner.master.completed_lines==262 && p.before==262 &&
        p.started==262 && p.ended==262 && p.blank==1);
    assert(theron_v1_host_line_clock_advance(&owner,7,0,&used)==
        THERON_HOST_LINE_CLOCK_INVALID && !used);
    assert(theron_v1_host_line_clock_next_frame(&owner));
    p.before=p.started=p.ended=0;
    assert(theron_v1_host_line_clock_advance(&owner,7,0,&used)==
        THERON_HOST_LINE_CLOCK_ADVANCED && used==7 && owner.master.phase==7);
    p.fail=true; p.fail_line=244;
    assert(theron_v1_host_line_clock_advance(&owner,246u*1365u,246,&used)==
        THERON_HOST_LINE_CLOCK_FAILED && used==245u*1365u-7u);
    assert(owner.faulted && !owner.busy && display.vblank_phase==2);
    assert(theron_v1_host_line_clock_advance(&owner,1,1,&used)==
        THERON_HOST_LINE_CLOCK_INVALID && !used);
    assert(!theron_v1_host_line_clock_next_frame(&owner));
    free(device);
    puts("PASS: host line clock frame, failure and reentrancy");
    return 0;
}

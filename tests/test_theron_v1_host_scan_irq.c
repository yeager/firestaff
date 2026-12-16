#include "theron_v1_host_scan_frame.h"
#include "theron_v1_scene_host_irq.h"
#include "theron_v1_host_pad_adapter.h"
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdlib.h>

typedef struct {
    TheronV1VdcDisplayClock video;
    TheronV1SceneHostIrq host;
    TheronV1SceneLiveIrq irq;
    TheronV1SceneClock clock;
    Theron_V1_CddaSequence sequence;
    TheronV1SceneSpriteIrq sprites;
    TheronV1SceneJoypadIrq pad;
    bool cpu_enabled;
    uint8_t held;
    unsigned accepted, masked;
} Host;

/* CPU acceptance and the source status read are explicit callback events.
 * The busy and sprite gates are supplied live test state. */
static bool scan_event(void *opaque, TheronV1HostScanEvent event,
                       unsigned line, int flags)
{
    Host *h=opaque;
    (void)line;
    (void)flags;
    if (event!=THERON_HOST_SCAN_VBLANK_COMMITTED) return true;
    TheronV1SceneHostIrqResult accepted=theron_v1_scene_host_irq_accept(
        &h->host,&h->video,h->cpu_enabled);
    if (!h->cpu_enabled) {
        assert(accepted==THERON_HOST_IRQ_MASKED);
        ++h->masked;
        return true;
    }
    assert(accepted==THERON_HOST_IRQ_ACCEPTED);
    ++h->accepted;
    uint8_t status=0;
    TheronV1SceneLiveIrqResult route;
    assert(theron_v1_scene_host_irq_read_dispatch(&h->host,&h->irq,&h->clock,
        &h->sequence,&h->sprites,&h->pad,1,NULL,&status,&route));
    assert(status==0x20 && route==THERON_LIVE_IRQ_POLL_PAD);
    assert(theron_v1_host_irq_sample_pad(&h->irq,h->held)==THERON_LIVE_IRQ_DONE);
    assert(h->pad.input_28b8==h->held);
    return true;
}

int main(void)
{
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    assert(vdc);
    theron_v1_vdc_device_init(vdc);
    vdc->ports.registers[5]=8;
    vdc->ports.registers[0x0c]=0x2302;
    vdc->ports.registers[0x0d]=0x00c7;
    vdc->ports.registers[0x0e]=0x00e2;
    Host h={.sequence={1,2,1},.clock={.timer_28b7=255}};
    h.sprites.gate_2922=1;
    uint8_t control=4;
    assert(theron_v1_host_scan_frame(&h.video,vdc,&control,scan_event,&h));
    assert(h.masked==1 && !h.accepted && h.video.irq_asserted &&
           h.clock.timer_28b7==255);
    h.cpu_enabled=true;
    h.held=THERON_PAD_UP|THERON_PAD_LEFT;
    assert(theron_v1_host_scan_frame(&h.video,vdc,&control,scan_event,&h));
    assert(h.accepted==1 && !h.video.irq_asserted && !h.clock.timer_28b7 &&
        h.pad.input_28b8==(THERON_PAD_UP|THERON_PAD_LEFT));
    h.held=0;
    assert(theron_v1_host_scan_frame(&h.video,vdc,&control,scan_event,&h));
    assert(h.accepted==2 && h.clock.timer_28b7==1 && !h.irq.stage &&
        !h.pad.input_28b8);
    free(vdc);
    return 0;
}

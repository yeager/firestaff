#include "theron_v1_scene_host_irq.h"
#include <assert.h>
#include <stdio.h>

static Theron_V1_VdcDevice vdc;
static TheronV1VdcDisplayClock video;
static TheronV1SceneClock clock_state;
static Theron_V1_CddaSequence sequence;
static TheronV1SceneSpriteIrq sprites;
static TheronV1SceneJoypadIrq pad;
static TheronV1SceneLiveIrq irq;
static TheronV1SceneHostIrq host;

static void reset(void)
{
    video = (TheronV1VdcDisplayClock){0};
    clock_state = (TheronV1SceneClock){0};
    sequence = (Theron_V1_CddaSequence){1,2,1};
    sprites = (TheronV1SceneSpriteIrq){0};
    pad = (TheronV1SceneJoypadIrq){0};
    irq = (TheronV1SceneLiveIrq){0};
    host = (TheronV1SceneHostIrq){0};
    theron_v1_vdc_device_init(&vdc);
    vdc.ports.registers[5] = 8; /* VBlank interrupt enabled */
    assert(theron_v1_vdc_display_frame_begin(&video,&vdc));
}

static void vblank(void)
{
    assert(theron_v1_vdc_display_line_begin(&video) == THERON_V1_SCAN_NONE);
    assert(theron_v1_vdc_display_line_end(&video,0) == THERON_V1_SCAN_NONE);
    assert(theron_v1_vdc_display_line_begin(&video) & THERON_V1_SCAN_VBLANK);
    assert(theron_v1_vdc_display_vblank_sample(&video));
    assert(!video.irq_asserted && (video.status & 0x20));
    assert(theron_v1_vdc_display_vblank_commit(&video));
    assert(video.irq_asserted);
}

static bool dispatch(uint8_t *status, TheronV1SceneLiveIrqResult *route)
{
    return theron_v1_scene_host_irq_read_dispatch(&host,&irq,&clock_state,
        &sequence,&sprites,&pad,1,NULL,status,route);
}

static void cpu_samples(void)
{
    /* Every mask, source combination, IRQ1 pulse and I-bit state. */
    for (unsigned p=0;p<256;p++)
    for (unsigned mask=0;mask<8;mask++)
    for (unsigned pending=0;pending<8;pending++)
    for (unsigned pulse=0;pulse<2;pulse++) {
        TheronV1CpuIrqSample sample={(uint8_t)p,(uint8_t)mask,
            (uint16_t)(pending|(pulse?0x200u:0u))};
        uint16_t expected=0;
        if (!(p&4u)) {
            if ((pending&mask&4u)!=0) expected=0xfffa;
            else if ((mask&2u) && ((pending&2u)||pulse)) expected=0xfff8;
            else if ((pending&mask&1u)!=0) expected=0xfff6;
        }
        assert(theron_v1_cpu_irq_vector(sample)==expected);
    }
    reset();
    TheronV1CpuIrqSample sample={0,7,0};
    assert(theron_v1_scene_host_irq_accept_cpu(&host,&video,sample)==THERON_HOST_IRQ_IDLE);
    vblank();
    sample.previous_p=4;
    assert(theron_v1_scene_host_irq_accept_cpu(&host,&video,sample)==THERON_HOST_IRQ_MASKED);
    assert(video.irq_asserted && !host.accepted);
    sample.previous_p=0; sample.pending=4;
    assert(theron_v1_scene_host_irq_accept_cpu(&host,&video,sample)==THERON_HOST_IRQ_DEFERRED);
    assert(video.irq_asserted && !host.accepted);
    sample.pending=1; sample.mask_delay=1;
    assert(theron_v1_scene_host_irq_accept_cpu(&host,&video,sample)==THERON_HOST_IRQ_DEFERRED);
    assert(video.irq_asserted && !host.accepted);
    sample.pending=0; sample.mask_delay=0;
    assert(theron_v1_scene_host_irq_accept_cpu(&host,&video,sample)==THERON_HOST_IRQ_MASKED);
    sample.mask_delay=3;
    assert(theron_v1_scene_host_irq_accept_cpu(&host,&video,sample)==THERON_HOST_IRQ_ACCEPTED);
    assert(video.irq_asserted && video.status==0x20 && host.accepted==&video);
}

int main(void)
{
    cpu_samples();
    uint8_t status = 0xff;
    TheronV1SceneLiveIrqResult route = THERON_LIVE_IRQ_INVALID;
    reset();
    assert(theron_v1_scene_host_irq_accept(&host,&video,true) == THERON_HOST_IRQ_IDLE);
    assert(!dispatch(&status,&route) && status == 0xff);
    vblank();
    assert(theron_v1_scene_host_irq_accept(&host,&video,false) == THERON_HOST_IRQ_MASKED);
    assert(video.irq_asserted && video.status == 0x20 && !host.accepted);
    assert(theron_v1_scene_host_irq_accept(&host,&video,true) == THERON_HOST_IRQ_ACCEPTED);
    assert(video.irq_asserted && video.status == 0x20); /* no early read */
    assert(theron_v1_scene_host_irq_accept(&host,&video,true) == THERON_HOST_IRQ_INVALID);
    assert(!theron_v1_scene_host_irq_read_dispatch(&host,&irq,&clock_state,
        &sequence,&sprites,&pad,1,NULL,NULL,&route));
    assert(host.accepted && video.irq_asserted);
    TheronV1SceneLiveDisplay wrong = {0};
    assert(!theron_v1_scene_host_irq_read_dispatch(&host,&irq,&clock_state,
        &sequence,&sprites,&pad,1,&wrong,&status,&route));
    assert(dispatch(&status,&route) && status == 0x20);
    assert(route == THERON_LIVE_IRQ_POLL_PAD && !host.accepted);
    assert(!video.irq_asserted && !video.status && clock_state.timer_28b7 == 0);
    assert(!dispatch(&status,&route));
    assert(theron_v1_scene_live_irq_pad(&irq,15,14) == THERON_LIVE_IRQ_CALL_CC4D);
    assert(clock_state.timer_28b7 == 1);
    assert(theron_v1_scene_live_irq_after_cc4d(&irq) == THERON_LIVE_IRQ_DONE);
    assert(theron_v1_vdc_display_line_end(&video,0) == THERON_V1_SCAN_NONE);

    /* A second IRQ can be latched while CPU masking prevents acceptance. */
    reset();
    vdc.ports.registers[0x0f] = 1;
    vdc.sat_dma.pending = true;
    vblank();
    assert(theron_v1_vdc_display_line_end(&video,0) == THERON_V1_SCAN_NONE);
    assert(theron_v1_vdc_display_line_begin(&video) == THERON_V1_SCAN_NONE);
    assert(theron_v1_vdc_display_line_end(&video,0) & THERON_V1_SCAN_SAT_IRQ);
    assert(video.status == 0x28 && vdc.sat_dma.irq_pending);
    assert(theron_v1_scene_host_irq_accept(&host,&video,false) == THERON_HOST_IRQ_MASKED);
    assert(theron_v1_scene_host_irq_accept(&host,&video,true) == THERON_HOST_IRQ_ACCEPTED);
    assert(dispatch(&status,&route) && status == 0x28);
    assert(!vdc.sat_dma.irq_pending && !video.irq_asserted);
    assert(theron_v1_scene_live_irq_pad(&irq,15,0) == THERON_LIVE_IRQ_RESET_E000);
    assert(clock_state.timer_28b7 == 0);

    /* Source status is read at the instruction, even if an intervening
     * caller-owned read acknowledged the line after CPU acceptance. */
    reset(); vblank();
    assert(theron_v1_scene_host_irq_accept(&host,&video,true) == THERON_HOST_IRQ_ACCEPTED);
    assert(theron_v1_vdc_display_status_read(&video,&status) && status == 0x20);
    assert(dispatch(&status,&route) && status == 0);
    assert(route == THERON_LIVE_IRQ_POLL_PAD);
    puts("PASS: VDC IRQ acceptance, live acknowledgement, masking and continuations");
    return 0;
}

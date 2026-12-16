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

int main(void)
{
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

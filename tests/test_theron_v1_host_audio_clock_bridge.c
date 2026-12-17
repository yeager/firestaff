#include "theron_v1_host_audio_clock_bridge.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    TheronV1HostAudioClockBridge *bridge;
    bool reenter, fail;
} Probe;
static bool callback(void *context,TheronV1HostScanEvent event,unsigned line,int flags)
{
    Probe *p=context;
    (void)flags;
    if (p->reenter) {
        uint64_t used=99;
        assert(theron_v1_host_audio_clock_advance(p->bridge,1,1,&used)==
            THERON_V1_CLOCK_BRIDGE_INVALID && !used);
        assert(!theron_v1_host_audio_clock_next_frame(p->bridge));
        p->reenter=false;
    }
    return !(p->fail && event==THERON_HOST_SCAN_VBLANK_SAMPLED && line==244);
}
static void check_audio(const TheronV1AdpcmSchedule *s,uint64_t ticks)
{
    uint64_t scaled=ticks*(uint64_t)s->rate*THERON_V1_MASTER_HZ_DEN;
    assert(s->pending==scaled/THERON_V1_MASTER_HZ_NUM);
    assert(s->phase==scaled%THERON_V1_MASTER_HZ_NUM);
}
int main(void)
{
    Theron_V1_VdcDevice *d=calloc(1,sizeof *d); assert(d);
    theron_v1_vdc_device_init(d);
    d->ports.registers[0x0c]=0x0202;
    d->ports.registers[0x0d]=239;
    d->ports.registers[0x0e]=16;
    TheronV1VdcDisplayClock display={0};
    TheronV1HostLineClock line={0};
    TheronV1AdpcmSchedule audio={0};
    TheronV1HostAudioClockBridge bridge={0};
    uint8_t vce=0;
    Probe p={.bridge=&bridge,.reenter=true};
    assert(!theron_v1_host_audio_clock_bind(&bridge,&line,&audio));
    assert(theron_v1_vdc_display_frame_begin(&display,d));
    assert(theron_v1_host_line_clock_bind(&line,&display,&vce,0,0,callback,&p));
    assert(theron_v1_adpcm_schedule_init(&audio,48000));
    assert(theron_v1_host_audio_clock_bind(&bridge,&line,&audio));
    uint64_t used=99;
    assert(theron_v1_host_audio_clock_advance(&bridge,1365,0,&used)==
        THERON_V1_CLOCK_BRIDGE_INVALID && !used);
    check_audio(&audio,0);
    uint64_t frame=262u*1365u;
    assert(theron_v1_host_audio_clock_advance(&bridge,frame+7,263,&used)==
        THERON_V1_CLOCK_BRIDGE_FRAME && used==frame);
    check_audio(&audio,frame);
    assert(!p.reenter && line.between_frames);
    assert(theron_v1_host_audio_clock_advance(&bridge,7,0,&used)==
        THERON_V1_CLOCK_BRIDGE_INVALID && !used);
    assert(theron_v1_host_audio_clock_next_frame(&bridge));
    assert(theron_v1_host_audio_clock_advance(&bridge,7,0,&used)==
        THERON_V1_CLOCK_BRIDGE_ADVANCED && used==7);
    check_audio(&audio,frame+7);
    uint64_t elapsed=line.master.elapsed_master, phase=audio.phase;
    uint32_t pending=audio.pending;
    assert(theron_v1_host_audio_clock_advance(&bridge,2000000,2000,&used)==
        THERON_V1_CLOCK_BRIDGE_BACKPRESSURE && !used);
    assert(line.master.elapsed_master==elapsed && audio.phase==phase &&
        audio.pending==pending);
    int16_t pcm[THERON_V1_ADPCM_MIX_MAX*2]={0};
    while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,pcm,
        THERON_V1_ADPCM_MIX_MAX));
    /* Continue from the second frame. Failure occurs after the VBlank line
     * boundary has consumed time, even though the callback rejects it. */
    uint64_t start_phase=audio.phase;
    p.fail=true;
    assert(theron_v1_host_audio_clock_advance(&bridge,246u*1365u,246,&used)==
        THERON_V1_CLOCK_BRIDGE_FAILED);
    assert(used==245u*1365u-7u && line.faulted && bridge.faulted);
    uint64_t scaled=start_phase+used*48000u*THERON_V1_MASTER_HZ_DEN;
    assert(audio.pending==scaled/THERON_V1_MASTER_HZ_NUM);
    assert(audio.phase==scaled%THERON_V1_MASTER_HZ_NUM);
    assert(!theron_v1_host_audio_clock_next_frame(&bridge));
    assert(theron_v1_host_audio_clock_advance(&bridge,1,1,&used)==
        THERON_V1_CLOCK_BRIDGE_INVALID && !used);
    free(d);
    puts("Host line/audio clock bridge passed");
    return 0;
}

#include "theron_v1_scene_vblank_wait.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_scene_vblank_wait_source_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneVblankWaitSource *out)
{
    static const uint8_t wait_code[]={0x08,0x58,0xad,0xb7,0x28,0xcd,0xb7,0x28,0xf0,0xfb,0x28,0x60};
    static const uint8_t tick_code[]={0xee,0xb7,0x28};
    bool jp=scene_media_jp(md5);
    uint8_t bytes[sizeof wait_code];
    size_t base=jp?0x81800u:0x82000u;
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0x4526u:0x452cu)&8191u),
            bytes,sizeof wait_code) || memcmp(bytes,wait_code,sizeof wait_code) ||
        !scene_media_copy_user(track,size,md5,base+((jp?0x4349u:0x434cu)&8191u),
            bytes,sizeof tick_code) || memcmp(bytes,tick_code,sizeof tick_code)) return false;
    *out=(TheronV1SceneVblankWaitSource){true,jp};
    return true;
}

enum { IDLE, SAMPLE, POLL, DONE };
TheronV1SceneVblankWaitResult theron_v1_scene_vblank_wait_enter(
    const TheronV1SceneVblankWaitSource *source,TheronV1SceneVblankWait *wait,
    bool *irq_enabled)
{
    if (!source || !source->ready || !wait || !irq_enabled ||
        (wait->phase!=IDLE && wait->phase!=DONE)) return THERON_VBLANK_WAIT_INVALID;
    *wait=(TheronV1SceneVblankWait){.phase=SAMPLE,.saved_irq_enabled=*irq_enabled};
    *irq_enabled=true;
    return THERON_VBLANK_WAIT_SAMPLE;
}

TheronV1SceneVblankWaitResult theron_v1_scene_vblank_wait_sample(
    const TheronV1SceneVblankWaitSource *source,TheronV1SceneVblankWait *wait,
    const TheronV1SceneClock *clock)
{
    if (!source || !source->ready || !wait || !clock || clock->irq.stage ||
        wait->phase!=SAMPLE) return THERON_VBLANK_WAIT_INVALID;
    wait->first=wait->last=clock->timer_28b7;
    wait->phase=POLL;
    return THERON_VBLANK_WAIT_PENDING;
}

TheronV1SceneVblankWaitResult theron_v1_scene_vblank_wait_poll(
    const TheronV1SceneVblankWaitSource *source,TheronV1SceneVblankWait *wait,
    const TheronV1SceneClock *clock,bool *irq_enabled)
{
    if (!source || !source->ready || !wait || !clock || !irq_enabled ||
        clock->irq.stage || wait->phase!=POLL || !*irq_enabled)
        return THERON_VBLANK_WAIT_INVALID;
    wait->last=clock->timer_28b7;
    if (wait->first==wait->last) return THERON_VBLANK_WAIT_PENDING;
    *irq_enabled=wait->saved_irq_enabled;
    wait->phase=DONE;
    return THERON_VBLANK_WAIT_DONE;
}

size_t theron_v1_scene_vblank_wait_skip_equal(
    const TheronV1SceneVblankWaitSource *source,
    const TheronV1SceneVblankWait *wait,const TheronV1SceneClock *clock,
    TheronV1SceneWaitCpu *cpu,size_t cycles)
{
    if (!source || !source->ready || !wait || wait->phase!=POLL ||
        !clock || clock->irq.stage || !cpu ||
        cpu->pc!=(source->jp?0x452bu:0x4531u) ||
        (cpu->p&0x24u) || cpu->a!=wait->first ||
        clock->timer_28b7!=wait->first || cycles<9u)
        return 0;
    /* CMP equal sets C/Z and clears N. Taken BEQ returns to CMP. */
    cpu->p=(uint8_t)((cpu->p&~0x82u)|0x03u);
    return cycles-(cycles%9u);
}

size_t theron_v1_scene_vblank_wait_advance(
    const TheronV1SceneVblankWaitSource *source,
    const TheronV1SceneVblankWait *wait,const TheronV1SceneClock *clock,
    const TheronV1VdcDisplayClock *video,TheronV1SceneWaitCpu *cpu,
    TheronV1SceneWaitHorizon *h)
{
    if (!video || !video->device || !video->scan.active ||
        !video->scan.line_started || video->vblank_phase || video->status ||
        video->irq_asserted || video->device->dma.running ||
        video->device->dma.irq_pending || video->device->sat_dma.irq_pending ||
        !h || !h->valid || !h->high_speed || h->cpu_pending || h->sampled_irq ||
        h->master_phase>=1365u || h->other_event_cycles==0u)
        return 0;
    /* High speed is three master clocks per CPU cycle. Stop strictly
     * before the next physical line edge and the external event. */
    size_t limit=(1364u-h->master_phase)/3u;
    if (limit>=h->other_event_cycles) limit=h->other_event_cycles-1u;
    size_t used=theron_v1_scene_vblank_wait_skip_equal(source,wait,clock,cpu,limit);
    h->master_phase+=(unsigned)(used*3u);
    h->other_event_cycles-=used;
    return used;
}

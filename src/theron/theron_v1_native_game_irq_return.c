#include "theron_v1_native_game_irq_return.h"
#include "theron_v1_scene_media_internal.h"

static const uint8_t code[]={0x68,0x53,0x40,0x68,0x53,8,0xfa,0x7a,0x68,0x40};
static uint16_t start(bool jp) { return jp ? 0x434fu : 0x4352u; }
bool theron_v1_native_game_irq_return_source(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeGameIrqReturnSource *out)
{
    bool jp=scene_media_jp(md5);
    uint8_t actual[sizeof code];
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,n,md5) ||
        !scene_media_copy_user(track,n,md5,(jp?0x81800u:0x82000u)+
            (start(jp)&8191u),actual,sizeof actual) || memcmp(code,actual,sizeof code))
        return false;
    *out=(TheronV1NativeGameIrqReturnSource){true,jp}; return true;
}
bool theron_v1_native_game_irq_return_begin(TheronV1NativeGameIrqReturn *o,
    const TheronV1NativeGameIrqReturnSource *s,TheronV1SceneColdHost *h,
    TheronV1HostAudioClockBridge *audio,TheronV1CpuClockSpeed speed)
{
    if (!o || !s || !s->ready || !h || !h->bound || !h->bus.bound ||
        !audio || !audio->line || !audio->audio || audio->busy || audio->faulted ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW) ||
        h->cpu.pc!=start(s->jp) || (h->cpu.p&0x24u)!=4u ||
        h->bus.mpr[0]!=0xffu || h->bus.mpr[1]!=0xf8u) return false;
    uint8_t v;
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(start(s->jp)+i),&v)
            || v!=code[i]) return false;
    *o=(TheronV1NativeGameIrqReturn){.host=h,.audio=audio,.speed=speed,.jp=s->jp,.active=true};
    return true;
}
static bool pull(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|++c->sp),v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
TheronV1NativeGameIrqReturnResult theron_v1_native_game_irq_return_step(
    TheronV1NativeGameIrqReturn *o,uint64_t budget)
{
    if (!o || !o->active || o->faulted || !o->host || !o->audio ||
        !o->host->bound || !o->host->bus.bound) return THERON_GAME_IRQ_RETURN_ERROR;
    if (o->audio->line->between_frames) return THERON_GAME_IRQ_RETURN_FRAME;
    if (o->remaining_master) {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
            o->audio,o->remaining_master,budget,&used);
        o->remaining_master-=used;
        if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_GAME_IRQ_RETURN_FRAME;
        if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fail;
        if (o->remaining_master) return THERON_GAME_IRQ_RETURN_STEP;
    }
    if (o->returned) return THERON_GAME_IRQ_RETURN_DONE;
    uint64_t ratio=o->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
    if (!theron_v1_host_line_clock_can_advance(o->audio->line,7u*ratio,budget)) goto fail;
    TheronV1AdpcmSchedule probe=*o->audio->audio;
    if (theron_v1_adpcm_schedule_advance(&probe,7u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
        goto fail;
    TheronV1ColdCpu c=o->host->cpu;
    TheronV1SceneColdMappedBus *b=&o->host->bus;
    uint16_t off=(uint16_t)(c.pc-start(o->jp));
    uint8_t v,lo,hi; unsigned n;
    switch (off) {
    case 0: case 3: case 8:
        if (!pull(b,&c,&c.a)) goto fail;
        nz(&c,c.a); c.pc++; n=4; break;
    case 1: case 4:
        if (!theron_v1_scene_cold_bus_set_mpr(b,off==1?6u:3u,c.a)) goto fail;
        c.pc+=2; n=5; break;
    case 6: case 7:
        if (!pull(b,&c,&v)) goto fail;
        if (off==6) c.x=v; else c.y=v;
        nz(&c,v); c.pc++; n=4; break;
    case 9:
        if (!pull(b,&c,&c.p) || !pull(b,&c,&lo) || !pull(b,&c,&hi)) goto fail;
        c.pc=(uint16_t)(lo|((uint16_t)hi<<8)); n=7; o->returned=true; break;
    default: goto fail;
    }
    o->host->cpu=c; o->remaining_master=n*ratio;
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        o->audio,o->remaining_master,budget,&used);
    o->remaining_master-=used;
    if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_GAME_IRQ_RETURN_FRAME;
    if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fail;
    return THERON_GAME_IRQ_RETURN_STEP;
fail:
    o->faulted=true; return THERON_GAME_IRQ_RETURN_ERROR;
}

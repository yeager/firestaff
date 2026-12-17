#include "theron_v1_native_game_display_call.h"
#include "theron_v1_scene_media_internal.h"

static uint16_t start(bool jp) { return jp ? 0x42e9u : 0x42ecu; }
static void code_for(bool jp,uint8_t code[9])
{
    uint8_t bytes[]={0xa9,5,0x20,(uint8_t)(jp?5:0x0b),0x45,0x20,0xed,0xd6,0xa5};
    memcpy(code,bytes,sizeof bytes);
}
bool theron_v1_native_game_display_source(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeGameDisplaySource *out)
{
    bool jp=scene_media_jp(md5);
    uint8_t code[9],actual[9];
    code_for(jp,code);
    /* The ninth byte is the following LDA zero-page opcode. */
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,n,md5) ||
        !scene_media_copy_user(track,n,md5,(jp?0x81800u:0x82000u)+
            (start(jp)&8191u),actual,sizeof actual) || memcmp(code,actual,sizeof code))
        return false;
    TheronV1NativeGameMapSource map={0};
    if (!theron_v1_native_game_map_source(track,n,md5,&map)) return false;
    *out=(TheronV1NativeGameDisplaySource){map,true,jp}; return true;
}
bool theron_v1_native_game_display_begin(TheronV1NativeGameDisplayCall *o,
    const TheronV1NativeGameDisplaySource *s,TheronV1SceneColdHost *h,
    TheronV1HostAudioClockBridge *audio,TheronV1CpuClockSpeed speed)
{
    if (!o || !s || !s->ready || !s->map.ready || s->map.jp!=s->jp ||
        !h || !h->bound || !h->bus.bound || !audio || !audio->line || !audio->audio ||
        audio->busy || audio->faulted || h->cpu.pc!=start(s->jp) ||
        (h->cpu.p&0x24u)!=4u ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW)) return false;
    uint8_t code[9],v; code_for(s->jp,code);
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(start(s->jp)+i),&v)
            || v!=code[i]) return false;
    *o=(TheronV1NativeGameDisplayCall){.host=h,.audio=audio,.source=*s,
        .speed=speed,.active=true};
    return true;
}
static bool jsr(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t target)
{
    uint16_t ret=(uint16_t)(c->pc+2u);
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),(uint8_t)(ret>>8)))
        return false;
    --c->sp;
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),(uint8_t)ret))
        return false;
    --c->sp; c->pc=target; return true;
}
TheronV1NativeGameDisplayResult theron_v1_native_game_display_step(
    TheronV1NativeGameDisplayCall *o,uint64_t budget)
{
    if (!o || !o->active || o->faulted || !o->host || !o->audio ||
        !o->host->bound || !o->host->bus.bound) return THERON_GAME_DISPLAY_ERROR;
    if (o->audio->line->between_frames) return THERON_GAME_DISPLAY_FRAME;
    if (o->remaining_master) {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
            o->audio,o->remaining_master,budget,&used);
        o->remaining_master-=used;
        if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_GAME_DISPLAY_FRAME;
        if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fail;
        if (o->remaining_master) return THERON_GAME_DISPLAY_STEP;
    }
    if (o->phase==4) return THERON_GAME_DISPLAY_BOUNDARY;
    if (o->phase==2) {
        if (!o->map.active && !theron_v1_native_game_map_begin(&o->map,
            &o->source.map,o->host,o->audio,o->speed)) goto fail;
        TheronV1NativeGameMapResult r=theron_v1_native_game_map_step(&o->map,budget);
        if (r==THERON_GAME_MAP_ERROR) goto fail;
        if (r==THERON_GAME_MAP_FRAME) return THERON_GAME_DISPLAY_FRAME;
        if (r==THERON_GAME_MAP_RETURN) {
            if (o->host->cpu.pc!=(uint16_t)(start(o->source.jp)+5u)) goto fail;
            o->phase=3;
        }
        return THERON_GAME_DISPLAY_STEP;
    }
    uint64_t ratio=o->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
    if (!theron_v1_host_line_clock_can_advance(o->audio->line,7u*ratio,budget)) goto fail;
    TheronV1AdpcmSchedule probe=*o->audio->audio;
    if (theron_v1_adpcm_schedule_advance(&probe,7u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
        goto fail;
    TheronV1ColdCpu c=o->host->cpu;
    unsigned cycles;
    if (o->phase==0 && c.pc==start(o->source.jp)) {
        c.a=5; c.p=(uint8_t)((c.p&~0x82u)|0u); c.pc+=2; cycles=2; o->phase=1;
    } else if (o->phase==1 && c.pc==(uint16_t)(start(o->source.jp)+2u)) {
        if (!jsr(&o->host->bus,&c,o->source.jp?0x4505u:0x450bu)) goto fail;
        cycles=7; o->phase=2;
    } else if (o->phase==3 && c.pc==(uint16_t)(start(o->source.jp)+5u)) {
        if (!jsr(&o->host->bus,&c,0xd6edu)) goto fail;
        cycles=7; o->phase=4;
    } else goto fail;
    o->host->cpu=c; o->remaining_master=cycles*ratio;
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        o->audio,o->remaining_master,budget,&used);
    o->remaining_master-=used;
    if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_GAME_DISPLAY_FRAME;
    if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fail;
    return THERON_GAME_DISPLAY_STEP;
fail:
    o->faulted=true; return THERON_GAME_DISPLAY_ERROR;
}

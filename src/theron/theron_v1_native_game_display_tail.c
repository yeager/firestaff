#include "theron_v1_native_game_display_tail.h"
#include "theron_v1_scene_media_internal.h"

enum { LENGTH=0x55 };
static uint16_t start(bool jp) { return jp ? 0x42f1u : 0x42f4u; }
static uint32_t checksum(const uint8_t *p,size_t n)
{
    uint32_t h=2166136261u;
    while (n--) { h^=*p++; h*=16777619u; }
    return h;
}
bool theron_v1_native_game_display_tail_source(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeGameDisplayTailSource *out)
{
    bool jp=scene_media_jp(md5);
    uint8_t code[LENGTH];
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,n,md5) ||
        !scene_media_copy_user(track,n,md5,(jp?0x81800u:0x82000u)+
            (start(jp)&8191u),code,sizeof code) ||
        memcmp(code,(uint8_t[]){0xa5,5,0xf0,0x4f},4) ||
        code[LENGTH-2]!=3 || code[LENGTH-1]!=2) return false;
    *out=(TheronV1NativeGameDisplayTailSource){checksum(code,sizeof code),true,jp};
    return true;
}
bool theron_v1_native_game_display_tail_begin(TheronV1NativeGameDisplayTail *o,
    const TheronV1NativeGameDisplayTailSource *s,TheronV1SceneColdHost *h,
    TheronV1HostAudioClockBridge *audio,TheronV1CpuClockSpeed speed)
{
    if (!o || !s || !s->ready || !h || !h->bound || !h->bus.bound ||
        !audio || !audio->line || !audio->audio || audio->busy || audio->faulted ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW) ||
        h->cpu.pc!=start(s->jp) || (h->cpu.p&0x2cu)!=4u ||
        h->bus.mpr[0]!=0xffu || h->bus.mpr[1]!=0xf8u) return false;
    uint8_t code[LENGTH];
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(start(s->jp)+i),&code[i]))
            return false;
    if (checksum(code,sizeof code)!=s->checksum) return false;
    *o=(TheronV1NativeGameDisplayTail){.host=h,.audio=audio,.speed=speed,.jp=s->jp,.active=true};
    return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=(unsigned)c->a+v+(c->p&1u);
    uint8_t a=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
        ((~(c->a^v)&(c->a^a)&0x80u)?0x40u:0u));
    c->a=a; nz(c,a);
}
TheronV1NativeGameDisplayTailResult theron_v1_native_game_display_tail_step(
    TheronV1NativeGameDisplayTail *o,uint64_t budget)
{
    if (!o || !o->active || o->faulted || !o->host || !o->audio ||
        !o->host->bound || !o->host->bus.bound) return THERON_GAME_DISPLAY_TAIL_ERROR;
    if (o->audio->line->between_frames) return THERON_GAME_DISPLAY_TAIL_FRAME;
    if (o->remaining_master) {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
            o->audio,o->remaining_master,budget,&used);
        o->remaining_master-=used;
        if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_GAME_DISPLAY_TAIL_FRAME;
        if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fail;
        if (o->remaining_master) return THERON_GAME_DISPLAY_TAIL_STEP;
    }
    uint16_t first=start(o->jp),end=(uint16_t)(first+LENGTH);
    TheronV1ColdCpu c=o->host->cpu;
    if (c.pc==end) return THERON_GAME_DISPLAY_TAIL_BOUNDARY;
    if (c.pc<first || c.pc>=end) goto fail;
    uint64_t ratio=o->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
    if (!theron_v1_host_line_clock_can_advance(o->audio->line,8u*ratio,budget)) goto fail;
    TheronV1AdpcmSchedule probe=*o->audio->audio;
    if (theron_v1_adpcm_schedule_advance(&probe,8u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
        goto fail;
    TheronV1SceneColdMappedBus *b=&o->host->bus;
    uint8_t op,arg=0,lo=0,hi=0,v=0;
    uint16_t a=0;
    unsigned n=0;
    if (!theron_v1_scene_cold_bus_read(b,c.pc,&op)) goto fail;
    switch (op) {
    case 0xa5: case 0x64: case 0x0f:
        if (!theron_v1_scene_cold_bus_read(b,c.pc+1u,&arg)) goto fail;
        a=(uint16_t)(0x2000u|arg);
        if (op==0xa5) {
            if (!theron_v1_scene_cold_bus_read(b,a,&c.a)) goto fail;
            nz(&c,c.a); c.pc+=2; n=4;
        } else if (op==0x64) {
            if (!theron_v1_scene_cold_bus_write(b,a,0)) goto fail;
            c.pc+=2; n=4;
        } else {
            if (!theron_v1_scene_cold_bus_read(b,a,&v) ||
                !theron_v1_scene_cold_bus_read(b,c.pc+2u,&lo)) goto fail;
            c.pc=(uint16_t)(c.pc+3u+((v&1u)?0:(int8_t)lo)); n=(v&1u)?6:8;
        }
        break;
    case 0xa2: case 0xa0: case 0x69: case 0xf0:
    case 0x03: case 0x13: case 0x23:
        if (!theron_v1_scene_cold_bus_read(b,c.pc+1u,&arg)) goto fail;
        if (op==0xa2) { c.x=arg; nz(&c,c.x); c.pc+=2; n=2; }
        else if (op==0xa0) { c.y=arg; nz(&c,c.y); c.pc+=2; n=2; }
        else if (op==0x69) { adc(&c,arg); c.pc+=2; n=2; }
        else if (op==0xf0) { c.pc=(uint16_t)(c.pc+2u+((c.p&2u)?(int8_t)arg:0)); n=(c.p&2u)?4:2; }
        else {
            if (!theron_v1_scene_cold_bus_write(b,op==0x03?0u:op==0x13?2u:3u,arg)) goto fail;
            c.pc+=2; n=4;
        }
        break;
    case 0x8d: case 0x8e: case 0x8c:
        if (!theron_v1_scene_cold_bus_read(b,c.pc+1u,&lo) ||
            !theron_v1_scene_cold_bus_read(b,c.pc+2u,&hi)) goto fail;
        a=(uint16_t)(lo|((uint16_t)hi<<8));
        if (!theron_v1_scene_cold_bus_write(b,a,op==0x8d?c.a:op==0x8e?c.x:c.y)) goto fail;
        c.pc+=3; n=5; break;
    case 0x8a: c.a=c.x; nz(&c,c.a); c.pc++; n=2; break;
    case 0x98: c.a=c.y; nz(&c,c.a); c.pc++; n=2; break;
    case 0xaa: c.x=c.a; nz(&c,c.x); c.pc++; n=2; break;
    case 0xa8: c.y=c.a; nz(&c,c.y); c.pc++; n=2; break;
    case 0x18: c.p&=(uint8_t)~1u; c.pc++; n=2; break;
    case 0x82: c.x=0; c.pc++; n=2; break;
    case 0xc2: c.y=0; c.pc++; n=2; break;
    default: goto fail;
    }
    o->host->cpu=c; o->remaining_master=n*ratio;
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        o->audio,o->remaining_master,budget,&used);
    o->remaining_master-=used;
    if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_GAME_DISPLAY_TAIL_FRAME;
    if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fail;
    return THERON_GAME_DISPLAY_TAIL_STEP;
fail:
    o->faulted=true; return THERON_GAME_DISPLAY_TAIL_ERROR;
}

#include "theron_v1_native_game_raster.h"
#include "theron_v1_scene_media_internal.h"

static uint16_t start(bool jp) { return jp ? 0x42cau : 0x42cdu; }
static size_t code_for(bool jp,uint8_t code[31])
{
    uint8_t lo=(uint8_t)(jp ? 0xbau : 0xbdu);
    uint8_t bytes[]={0x43,0x08,0x48,0x43,0x40,0x48,
        0xad,lo,0x42,0xf0,0x03,0xce,lo,0x42,
        0xad,(uint8_t)(lo+1u),0x42,0xf0,0x03,0xce,(uint8_t)(lo+1u),0x42,
        0xa5,0x08,0xf0,0x03,0x4c,(uint8_t)(jp ? 0x46u : 0x49u),0x43,
        0x44,0x70};
    memcpy(code,bytes,sizeof bytes);
    return sizeof bytes;
}
bool theron_v1_native_game_raster_source(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeGameRasterSource *out)
{
    uint8_t code[31],actual[31];
    bool jp=scene_media_jp(md5);
    size_t len=code_for(jp,code);
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,n,md5) ||
        !scene_media_copy_user(track,n,md5,(jp ? 0x81800u : 0x82000u)+
            (start(jp)&8191u),actual,len) || memcmp(code,actual,len))
        return false;
    *out=(TheronV1NativeGameRasterSource){true,jp};
    return true;
}
bool theron_v1_native_game_raster_begin(TheronV1NativeGameRaster *r,
    const TheronV1NativeGameRasterSource *s,TheronV1SceneColdHost *h,
    TheronV1HostAudioClockBridge *audio,TheronV1CpuClockSpeed speed)
{
    if (!r || !s || !s->ready || !h || !h->bound || !h->bus.bound ||
        !audio || !audio->line || !audio->audio || audio->faulted || audio->busy ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW) ||
        h->cpu.pc!=start(s->jp) || (h->cpu.p&0x24u)!=4u) return false;
    uint8_t code[31],v;
    size_t len=code_for(s->jp,code);
    for (size_t i=0;i<len;i++)
        if (!theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(start(s->jp)+i),&v)
            || v!=code[i]) return false;
    *r=(TheronV1NativeGameRaster){.host=h,.audio=audio,.source=*s,
        .speed=speed,.active=true};
    return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{
    c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u));
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp;
    return true;
}
TheronV1NativeGameRasterResult theron_v1_native_game_raster_step(
    TheronV1NativeGameRaster *r,uint64_t budget)
{
    if (!r || !r->active || r->faulted || !r->host || !r->audio ||
        !r->host->bound || !r->host->bus.bound) return THERON_GAME_RASTER_ERROR;
    if (r->audio->line->between_frames) return THERON_GAME_RASTER_FRAME;
    if (r->remaining_master) {
        uint64_t used=0;
        TheronV1HostAudioClockResult a=theron_v1_host_audio_clock_advance(
            r->audio,r->remaining_master,budget,&used);
        r->remaining_master-=used;
        if (a==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_GAME_RASTER_FRAME;
        if (a!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fail;
        if (r->remaining_master) return THERON_GAME_RASTER_STEP;
    }
    if (r->boundary) return THERON_GAME_RASTER_BOUNDARY;
    uint64_t ratio=r->speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
    if (!theron_v1_host_line_clock_can_advance(r->audio->line,8u*ratio,budget)) goto fail;
    TheronV1AdpcmSchedule probe=*r->audio->audio;
    if (theron_v1_adpcm_schedule_advance(&probe,8u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
        goto fail;
    TheronV1ColdCpu c=r->host->cpu;
    TheronV1SceneColdMappedBus *b=&r->host->bus;
    uint16_t off=(uint16_t)(c.pc-start(r->source.jp));
    uint16_t counter=r->source.jp ? 0x42bau : 0x42bdu;
    uint8_t v=0;
    unsigned cycles=0;
    switch (off) {
    case 0: c.a=b->mpr[3]; c.pc+=2; cycles=4; break;
    case 2: if (!push(b,&c,c.a)) goto fail; c.pc++; cycles=3; break;
    case 3: c.a=b->mpr[6]; c.pc+=2; cycles=4; break;
    case 5: if (!push(b,&c,c.a)) goto fail; c.pc++; cycles=3; break;
    case 6: case 14:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(counter+(off==14)),&c.a)) goto fail;
        nz(&c,c.a); c.pc+=3; cycles=5; break;
    case 9: case 17:
        if (c.p&2u) { c.pc+=5; cycles=4; }
        else { c.pc+=2; cycles=2; }
        break;
    case 11: case 19: {
        uint16_t a=(uint16_t)(counter+(off==19));
        if (!theron_v1_scene_cold_bus_read(b,a,&v)) goto fail;
        v--;
        if (!theron_v1_scene_cold_bus_write(b,a,v)) goto fail;
        nz(&c,v); c.pc+=3; cycles=7; break;
    }
    case 22:
        if (!theron_v1_scene_cold_bus_read(b,0x2008,&c.a)) goto fail;
        nz(&c,c.a); c.pc+=2; cycles=4; break;
    case 24:
        if (c.p&2u) { c.pc+=5; cycles=4; }
        else { c.pc+=2; cycles=2; }
        break;
    case 26: c.pc=r->source.jp ? 0x4346u : 0x4349u; cycles=4; r->boundary=true; break;
    case 29: {
        uint16_t ret=(uint16_t)(c.pc+1u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) goto fail;
        c.pc=r->source.jp ? 0x4359u : 0x435cu; cycles=8; r->boundary=true; break;
    }
    default: goto fail;
    }
    r->host->cpu=c;
    r->remaining_master=cycles*ratio;
    uint64_t used=0;
    TheronV1HostAudioClockResult a=theron_v1_host_audio_clock_advance(
        r->audio,r->remaining_master,budget,&used);
    r->remaining_master-=used;
    if (a==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_GAME_RASTER_FRAME;
    if (a!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fail;
    return THERON_GAME_RASTER_STEP;
fail:
    r->faulted=true;
    return THERON_GAME_RASTER_ERROR;
}

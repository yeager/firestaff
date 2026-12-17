#include "theron_v1_native_game_palette.h"
#include "theron_v1_scene_media_internal.h"

static const uint8_t code[]={
    0xa6,0xd3,0xf0,0x1c,0x64,0xd3,0xa5,0xd1,0x8d,2,4,
    0xa5,0xd2,0x8d,3,4,0xc2,0xb1,0xcf,0x8d,4,4,0xc8,
    0xb1,0xcf,0x8d,5,4,0xc8,0xca,0xd0,0xf1,0x60};
static uint16_t start(bool jp) { return jp ? 0x4359u : 0x435cu; }
bool theron_v1_native_game_palette_source(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeGamePaletteSource *out)
{
    bool jp=scene_media_jp(md5);
    uint8_t actual[sizeof code];
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,n,md5) ||
        !scene_media_copy_user(track,n,md5,(jp?0x81800u:0x82000u)+
            (start(jp)&8191u),actual,sizeof actual) || memcmp(code,actual,sizeof code))
        return false;
    *out=(TheronV1NativeGamePaletteSource){true,jp};
    return true;
}
bool theron_v1_native_game_palette_begin(TheronV1NativeGamePalette *p,
    const TheronV1NativeGamePaletteSource *s,TheronV1SceneColdHost *host,
    TheronV1HostAudioClockBridge *audio,TheronV1CpuClockSpeed speed)
{
    if (!p || !s || !s->ready || !host || !host->bound || !host->bus.bound ||
        !audio || !audio->line || !audio->audio || audio->busy || audio->faulted ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW) ||
        host->cpu.pc!=start(s->jp) || (host->cpu.p&0x24u)!=4u) return false;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(start(s->jp)+i),&v)
            || v!=code[i]) return false;
    uint8_t sp=host->cpu.sp;
    if (!theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),&lo) ||
        !theron_v1_scene_cold_bus_read(&host->bus,(uint16_t)(0x2100u|(uint8_t)(sp+2u)),&hi) ||
        (uint16_t)(lo|((uint16_t)hi<<8))!=(s->jp?0x42e8u:0x42ebu)) return false;
    *p=(TheronV1NativeGamePalette){.host=host,.audio=audio,.speed=speed,.jp=s->jp,.active=true};
    return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static bool read_zp(TheronV1SceneColdMappedBus *b,uint8_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2000u|a),v); }
static bool write_zp(TheronV1SceneColdMappedBus *b,uint8_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|a),v); }
static bool indirect(TheronV1SceneColdMappedBus *b,uint8_t y,uint8_t *v)
{
    uint8_t lo,hi;
    if (!read_zp(b,0xcf,&lo) || !read_zp(b,0xd0,&hi)) return false;
    return theron_v1_scene_cold_bus_read(b,(uint16_t)((lo|((uint16_t)hi<<8))+y),v);
}
TheronV1NativeGamePaletteResult theron_v1_native_game_palette_step(
    TheronV1NativeGamePalette *p,uint64_t budget)
{
    if (!p || !p->active || p->faulted || !p->host || !p->audio ||
        !p->host->bound || !p->host->bus.bound) return THERON_GAME_PALETTE_ERROR;
    if (p->audio->line->between_frames) return THERON_GAME_PALETTE_FRAME;
    if (p->remaining_master) {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
            p->audio,p->remaining_master,budget,&used);
        p->remaining_master-=used;
        if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_GAME_PALETTE_FRAME;
        if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fail;
        if (p->remaining_master) return THERON_GAME_PALETTE_STEP;
    }
    if (p->returned) return THERON_GAME_PALETTE_RETURN;
    uint64_t ratio=p->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
    if (!theron_v1_host_line_clock_can_advance(p->audio->line,7u*ratio,budget)) goto fail;
    TheronV1AdpcmSchedule probe=*p->audio->audio;
    if (theron_v1_adpcm_schedule_advance(&probe,7u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
        goto fail;
    TheronV1ColdCpu c=p->host->cpu;
    TheronV1SceneColdMappedBus *b=&p->host->bus;
    uint16_t off=(uint16_t)(c.pc-start(p->jp));
    uint8_t v=0;
    unsigned n=0;
    switch (off) {
    case 0: if (!read_zp(b,0xd3,&c.x)) goto fail; nz(&c,c.x); c.pc+=2; n=4; break;
    case 2: if (c.p&2u) { c.pc+=30; n=4; } else { c.pc+=2; n=2; } break;
    case 4: if (!write_zp(b,0xd3,0)) goto fail; c.pc+=2; n=4; break;
    case 6: case 11:
        if (!read_zp(b,off==6?0xd1:0xd2,&c.a)) goto fail;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 8: case 13: case 19: case 25:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x0400u+
            (off==8?2u:off==13?3u:off==19?4u:5u)),c.a)) goto fail;
        c.pc+=3; n=5; break;
    case 16: c.y=0; c.pc++; n=2; break;
    case 17: case 23:
        if (!indirect(b,c.y,&c.a)) goto fail;
        nz(&c,c.a); c.pc+=2; n=7; break;
    case 22: case 28: c.y++; nz(&c,c.y); c.pc++; n=2; break;
    case 29: c.x--; nz(&c,c.x); c.pc++; n=2; break;
    case 30: if (!(c.p&2u)) { c.pc-=13; n=4; } else { c.pc+=2; n=2; } break;
    case 32: {
        uint8_t lo,hi;
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|++c.sp),&lo) ||
            !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|++c.sp),&hi)) goto fail;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; p->returned=true; break;
    }
    default: goto fail;
    }
    (void)v;
    p->host->cpu=c;
    p->remaining_master=n*ratio;
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        p->audio,p->remaining_master,budget,&used);
    p->remaining_master-=used;
    if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_GAME_PALETTE_FRAME;
    if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fail;
    return THERON_GAME_PALETTE_STEP;
fail:
    p->faulted=true;
    return THERON_GAME_PALETTE_ERROR;
}

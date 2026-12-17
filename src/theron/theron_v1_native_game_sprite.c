#include "theron_v1_native_game_sprite.h"
#include "theron_v1_scene_media_internal.h"

enum { FIRST=0xd64d, ENTRY=0xd6ed, END=0xd70c, LENGTH=END-FIRST };
static uint32_t checksum(const uint8_t *p,size_t n)
{
    uint32_t h=2166136261u;
    while (n--) { h^=*p++; h*=16777619u; }
    return h;
}
bool theron_v1_native_game_sprite_source(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeGameSpriteSource *out)
{
    bool jp=scene_media_jp(md5);
    uint8_t code[LENGTH];
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,n,md5) ||
        !scene_media_copy_user(track,n,md5,(jp?0x81800u:0x82000u)+5u*8192u+
            (FIRST&8191u),code,sizeof code)) return false;
    static const uint8_t entry[]={0xad,0x26,0x29,0xd0,8,0xad,0x27,0x29,0xf0,0x14,0x4c,0x57,0xd6};
    if (memcmp(code+(ENTRY-FIRST),entry,sizeof entry) || code[LENGTH-1]!=0x60) return false;
    *out=(TheronV1NativeGameSpriteSource){checksum(code,sizeof code),true,jp};
    return true;
}
bool theron_v1_native_game_sprite_begin(TheronV1NativeGameSprite *o,
    const TheronV1NativeGameSpriteSource *s,TheronV1SceneColdHost *h,
    TheronV1HostAudioClockBridge *audio,TheronV1CpuClockSpeed speed)
{
    if (!o || !s || !s->ready || !h || !h->bound || !h->bus.bound ||
        !audio || !audio->line || !audio->audio || audio->busy || audio->faulted ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW) ||
        h->cpu.pc!=ENTRY || (h->cpu.p&0x2cu)!=4u || h->bus.mpr[0]!=0xffu ||
        h->bus.mpr[1]!=0xf8u || h->bus.mpr[6]!=0x6du) return false;
    uint8_t code[LENGTH],lo,hi,sp=h->cpu.sp;
    for (unsigned i=0;i<sizeof code;i++)
        if (!theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(FIRST+i),&code[i])) return false;
    if (checksum(code,sizeof code)!=s->checksum ||
        !theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(0x2100u|(uint8_t)(sp+1u)),&lo) ||
        !theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(0x2100u|(uint8_t)(sp+2u)),&hi) ||
        (uint16_t)(lo|((uint16_t)hi<<8))!=(s->jp?0x42f0u:0x42f3u)) return false;
    *o=(TheronV1NativeGameSprite){.host=h,.audio=audio,.speed=speed,.active=true};
    return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void compare(TheronV1ColdCpu *c,uint8_t a,uint8_t b)
{ c->p=(uint8_t)((c->p&~1u)|(a>=b?1u:0u)); nz(c,(uint8_t)(a-b)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=(unsigned)c->a+v+(c->p&1u);
    uint8_t a=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
        ((~(c->a^v)&(c->a^a)&0x80u)?0x40u:0u));
    c->a=a; nz(c,a);
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pull(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|++c->sp),v); }
static bool call(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint16_t target,uint16_t ret)
{
    if (!push(b,c,(uint8_t)(ret>>8)) || !push(b,c,(uint8_t)ret)) return false;
    c->pc=target; return true;
}
TheronV1NativeGameSpriteResult theron_v1_native_game_sprite_step(
    TheronV1NativeGameSprite *o,uint64_t budget)
{
    if (!o || !o->active || o->faulted || !o->host || !o->audio ||
        !o->host->bound || !o->host->bus.bound) return THERON_GAME_SPRITE_ERROR;
    if (o->audio->line->between_frames) return THERON_GAME_SPRITE_FRAME;
    if (o->remaining_master) {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
            o->audio,o->remaining_master,budget,&used);
        o->remaining_master-=used;
        if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_GAME_SPRITE_FRAME;
        if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fail;
        if (o->remaining_master) return THERON_GAME_SPRITE_STEP;
    }
    if (o->returned) return THERON_GAME_SPRITE_RETURN;
    uint64_t ratio=o->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
    if (!theron_v1_host_line_clock_can_advance(o->audio->line,8u*ratio,budget)) goto fail;
    TheronV1AdpcmSchedule probe=*o->audio->audio;
    if (theron_v1_adpcm_schedule_advance(&probe,8u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
        goto fail;
    TheronV1ColdCpu c=o->host->cpu;
    TheronV1SceneColdMappedBus *b=&o->host->bus;
    uint8_t op,arg=0,lo=0,hi=0,v=0;
    uint16_t a=0;
    unsigned n=0;
    if (c.pc<FIRST || c.pc>=END || !theron_v1_scene_cold_bus_read(b,c.pc,&op)) goto fail;
    switch (op) {
    case 0x03: case 0x13: case 0x23:
        if (!theron_v1_scene_cold_bus_read(b,c.pc+1u,&arg) ||
            !theron_v1_scene_cold_bus_write(b,op==0x03?0u:op==0x13?2u:3u,arg)) goto fail;
        c.pc+=2; n=4; break;
    case 0x82: c.x=0; c.pc++; n=2; break;
    case 0x62: c.a=0; c.pc++; n=2; break;
    case 0xad: case 0xbd: case 0x8d: case 0x9d: case 0x9c: case 0x20: case 0x4c:
        if (!theron_v1_scene_cold_bus_read(b,c.pc+1u,&lo) ||
            !theron_v1_scene_cold_bus_read(b,c.pc+2u,&hi)) goto fail;
        a=(uint16_t)(lo|((uint16_t)hi<<8));
        if (op==0xbd || op==0x9d) a=(uint16_t)(a+c.x);
        if (op==0xad || op==0xbd) {
            if (!theron_v1_scene_cold_bus_read(b,a,&c.a)) goto fail;
            nz(&c,c.a); c.pc+=3; n=5;
        } else if (op==0x8d || op==0x9d || op==0x9c) {
            if (!theron_v1_scene_cold_bus_write(b,a,op==0x9c?0:c.a)) goto fail;
            c.pc+=3; n=5;
        } else if (op==0x20) {
            if (!call(b,&c,a,(uint16_t)(c.pc+2u))) goto fail;
            ++o->depth; n=7;
        } else { c.pc=a; n=4; }
        break;
    case 0xa9: case 0x29: case 0x09: case 0xc9: case 0xe0: case 0x69:
    case 0xd0: case 0xf0: case 0x80: case 0x44:
        if (!theron_v1_scene_cold_bus_read(b,c.pc+1u,&arg)) goto fail;
        if (op==0xd0 || op==0xf0 || op==0x80 || op==0x44) {
            bool taken=op==0x80 || op==0x44 || (op==0xd0?!(c.p&2u):(c.p&2u)!=0);
            uint16_t next=(uint16_t)(c.pc+2u);
            uint16_t dest=(uint16_t)(next+(int8_t)arg);
            if (op==0x44) {
                if (!call(b,&c,dest,(uint16_t)(c.pc+1u))) goto fail;
                ++o->depth; n=8;
            } else { c.pc=taken?dest:next; n=taken?4u:2u; }
        } else {
            if (op==0xa9) { c.a=arg; nz(&c,c.a); }
            else if (op==0x29) { c.a&=arg; nz(&c,c.a); }
            else if (op==0x09) { c.a|=arg; nz(&c,c.a); }
            else if (op==0xc9) compare(&c,c.a,arg);
            else if (op==0xe0) compare(&c,c.x,arg);
            else adc(&c,arg);
            c.pc+=2; n=2;
        }
        break;
    case 0x18: c.p&=(uint8_t)~1u; c.pc++; n=2; break;
    case 0xe8: c.x++; nz(&c,c.x); c.pc++; n=2; break;
    case 0x8a: c.a=c.x; nz(&c,c.a); c.pc++; n=2; break;
    case 0x0a:
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); c.pc++; n=2; break;
    case 0x60:
        if (!pull(b,&c,&lo) || !pull(b,&c,&hi)) goto fail;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7;
        if (o->depth) --o->depth; else o->returned=true;
        break;
    default: goto fail;
    }
    (void)v;
    o->host->cpu=c; o->remaining_master=n*ratio;
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
        o->audio,o->remaining_master,budget,&used);
    o->remaining_master-=used;
    if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_GAME_SPRITE_FRAME;
    if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fail;
    return THERON_GAME_SPRITE_STEP;
fail:
    o->faulted=true; return THERON_GAME_SPRITE_ERROR;
}

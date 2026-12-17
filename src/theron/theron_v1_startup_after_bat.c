#include "theron_v1_startup_after_bat.h"
#include "theron_v1_scene_media_internal.h"

#define AFTER_TAG UINT32_C(0x41424154)
#define START 0x41acu
static uint32_t fingerprint(const uint8_t *p,size_t n)
{
    uint32_t h=UINT32_C(2166136261);
    while(n--) h=(h^*p++)*UINT32_C(16777619);
    return h;
}

bool theron_v1_startup_after_bat_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1StartupAfterBatSource *out)
{
    bool jp=scene_media_jp(md5);
    bool us=md5 && (!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5));
    if (!out || (!jp && !us) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5)) return false;
    TheronV1StartupAfterBatSource s={.tag=AFTER_TAG,.jp=jp};
    size_t n=jp?0x37u:0x3au;
    if (!scene_media_copy_user(track,size,md5,(jp?0x81800u:0x82000u)+
            (START&8191u),s.code,n) ||
        fingerprint(s.code,n)!=(jp?UINT32_C(0x8b462d8b):UINT32_C(0x9fc120ac)))
        return false;
    memcpy(s.track02_md5,md5,33u);
    *out=s;
    return true;
}

TheronV1StartupAfterBatResult theron_v1_startup_after_bat_step(
    const TheronV1StartupAfterBatSource *s,const Theron_V1_StartupDisplay *display,
    TheronV1SystemIrq1Cpu *cpu,const uint8_t mpr[8],
    const TheronV1HostCpuIrqBus *bus,TheronV1StartupAfterBatCall *call)
{
    if (!s || s->tag!=AFTER_TAG || !display || !cpu || !mpr || !bus ||
        !bus->peek || !bus->write || !call || mpr[2]!=0x68u ||
        display->phase!=THERON_STARTUP_DISPLAY_READY ||
        !memchr(s->track02_md5,0,sizeof s->track02_md5) ||
        !memchr(display->track02_md5,0,sizeof display->track02_md5) ||
        strcmp(s->track02_md5,display->track02_md5)) return THERON_AFTER_BAT_INVALID;
    uint16_t pc=cpu->core.pc;
    uint16_t end=s->jp?0x41deu:0x41e1u;
    if (pc<START || pc>end) return THERON_AFTER_BAT_INVALID;
    /* Admit only source instruction boundaries. */
    switch(pc) {
    case 0x41ac: case 0x41ae: case 0x41b0: case 0x41b3: case 0x41b5:
    case 0x41b7: case 0x41ba: case 0x41bd: case 0x41c0: case 0x41c2:
    case 0x41c5: case 0x41c7: case 0x41c9: case 0x41cc: case 0x41cf:
    case 0x41d2: case 0x41d5: case 0x41d8: case 0x41db: break;
    case 0x41de: break;
    case 0x41e1: if (s->jp) return THERON_AFTER_BAT_INVALID; break;
    default: return THERON_AFTER_BAT_INVALID;
    }
    unsigned offset=pc-START;
    uint8_t op=s->code[offset];
    unsigned len=(op==0x9cu || op==0x8du || op==0x20u)?3u:2u;
    if (pc==end) len=5u; /* JSR and inline descriptor */
    for(unsigned i=0;i<len;++i)
        if (bus->peek(bus->context,(uint16_t)(pc+i))!=s->code[offset+i])
            return THERON_AFTER_BAT_INVALID;
    if (pc==end) {
        if (op!=0x20u || bus->peek(bus->context,0x2000u)!=0x68u)
            return THERON_AFTER_BAT_INVALID;
        *call=(TheronV1StartupAfterBatCall){0xd5fau,0x6du,mpr[6]};
        return THERON_AFTER_BAT_FAR_CALL;
    }
    uint8_t v=s->code[offset+1u];
    switch(op) {
    case 0x64: bus->write(bus->context,(uint16_t)(0x2000u|v),0); break;
    case 0x9c: bus->write(bus->context,(uint16_t)(v|((uint16_t)s->code[offset+2u]<<8)),0); break;
    case 0x85: bus->write(bus->context,(uint16_t)(0x2000u|v),cpu->a); break;
    case 0x8d: bus->write(bus->context,(uint16_t)(v|((uint16_t)s->code[offset+2u]<<8)),cpu->a); break;
    case 0xa9:
        cpu->a=v;
        cpu->core.p=(uint8_t)((cpu->core.p&~0x82u)|(v&0x80u)|(v?0u:2u));
        break;
    default: return THERON_AFTER_BAT_INVALID;
    }
    cpu->core.pc=(uint16_t)(pc+len);
    return THERON_AFTER_BAT_STEP;
}

#include "theron_v1_native_scene_flag_map.h"
#include "theron_v1_scene_media_internal.h"

#define TAG UINT32_C(0x464d4150)
/* Track 02 JP $43AB..$43C4, US $43AE..$43C7. BBR0 timing follows
 * Mednafen 1.32.1 src/pce/huc6280_ops.inc LD_ZP and huc6280.cpp BBRi/JR.
 * See docs/source-lock/theron-disassembly/theron-jp-43ab-zero-page-flag-helper-20261026.md. */
static const uint8_t code[]={
    0xa9,0x00,0x0f,0x06,0x02,0xa9,0x02,0x85,0x07,0x60,
    0xa9,0x02,0x0f,0x06,0x02,0xa9,0x00,0x85,0x07,0x60,
    0xad,0xa1,0x27,0x85,0x07,0x60
};
_Static_assert(sizeof code==26,"flag map source length");
bool theron_v1_native_scene_flag_map_read(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeSceneFlagMapSource *out)
{
    if (!track || !md5 || !out ||
        !theron_v1_track02_raw_bytes_match_md5(track,n,md5)) return false;
    bool jp=scene_media_jp(md5);
    bool us=!strcmp(md5,THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5);
    if (!jp && !us) return false;
    TheronV1NativeSceneFlagMapSource s={.pc=jp ? 0x43abu : 0x43aeu};
    if (!scene_media_copy_user(track,n,md5,(jp ? 0x81800u : 0x82000u)+
            (s.pc&0x1fffu),s.code,sizeof s.code) ||
        memcmp(s.code,code,sizeof code)) return false;
    s.tag=TAG; *out=s; return true;
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
TheronV1NativeSceneFlagMapResult theron_v1_native_scene_flag_map_step(
    const TheronV1NativeSceneFlagMapSource *s,TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || b->mpr[2]!=0x68u) return THERON_NATIVE_FLAG_MAP_INVALID;
    uint8_t v,lo,hi;
    for (unsigned i=0;i<sizeof code;i++)
        if (!rd(b,(uint16_t)(s->pc+i),&v) || v!=code[i])
            return THERON_NATIVE_FLAG_MAP_INVALID;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    bool returned=false;
#define REQ(x) do { if (!(x)) return THERON_NATIVE_FLAG_MAP_INVALID; } while (0)
    switch ((uint16_t)(c.pc-s->pc)) {
    case 0: case 5: case 10: case 15:
        c.a=(uint8_t)(((c.pc-s->pc)==5 || (c.pc-s->pc)==10) ? 2 : 0);
        nz(&c,c.a); c.pc+=2; n=2; break;
    case 2: case 12:
        REQ(rd(b,0x2006,&v));
        c.pc+=(v&1u) ? 3u : 5u; n=(v&1u) ? 6u : 8u; break;
    case 7: case 17: case 23:
        REQ(theron_v1_scene_cold_bus_write(b,0x2007,c.a)); c.pc+=2; n=4; break;
    case 20:
        REQ(rd(b,0x27a1,&c.a)); nz(&c,c.a); c.pc+=3; n=5; break;
    case 9: case 19: case 25:
        ++c.sp; REQ(rd(b,(uint16_t)(0x2100u|c.sp),&lo));
        ++c.sp; REQ(rd(b,(uint16_t)(0x2100u|c.sp),&hi));
        c.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); n=7; returned=true; break;
    default: return THERON_NATIVE_FLAG_MAP_INVALID;
    }
#undef REQ
    *cpu=c; *cycles=n;
    return returned ? THERON_NATIVE_FLAG_MAP_RETURN : THERON_NATIVE_FLAG_MAP_STEP;
}

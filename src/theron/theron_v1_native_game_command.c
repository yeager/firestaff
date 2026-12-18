#include "theron_v1_native_game_command.h"
#include "theron_v1_scene_media_internal.h"

static const uint8_t dispatch[]={0x20,0xb0,0xd3};
static const uint8_t jump[]={0x4c,0x87,0xcd};
static const uint8_t store[]={0x85,0xbb};
static const uint8_t copy[]={0x73,0xb4,0x20,0x40,0x20,0x02,0x00};

static bool media(const uint8_t *track,size_t n,const char *md5,
    unsigned bank,unsigned pc,const uint8_t *expected,size_t len)
{
    uint8_t actual[16];
    size_t off=(scene_media_jp(md5)?0x81800u:0x82000u)+
        (bank-0x68u)*8192u+(pc&8191u);
    return len<=sizeof actual && scene_media_copy_user(track,n,md5,off,actual,len) &&
        !memcmp(actual,expected,len);
}
bool theron_v1_native_game_command_source(const uint8_t *track,size_t n,const char *md5)
{
    if (!track || !md5 ||
        (!scene_media_jp(md5) && strcmp(md5,THERON_TRACK02_MD5_US_BIN) &&
         !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,n,md5)) return false;
    const uint8_t far[]={0x20,scene_media_jp(md5)?0x3a:0x40,0x45,0x09,0x87,0x3d,
        0x85,0xbb};
    return media(track,n,md5,0x6d,0xd395,dispatch,sizeof dispatch) &&
        media(track,n,md5,0x6d,0xd3cb,jump,sizeof jump) &&
        media(track,n,md5,0x6d,0xcd87,far,sizeof far) &&
        media(track,n,md5,0x6d,0xcd8d,store,sizeof store) &&
        media(track,n,md5,0x6e,0xc1fc,copy,sizeof copy);
}

bool theron_v1_native_game_command_owns(const TheronV1SceneColdMappedBus *b,uint16_t pc)
{
    if (!b || !b->bound || b->mpr[1]!=0xf8u) return false;
    return (b->mpr[6]==0x6du && (pc==0xd395u || pc==0xd3cbu ||
        pc==0xcd87u || pc==0xcd8du)) || (b->mpr[6]==0x6eu && pc==0xc1fcu);
}
static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static bool bytes(TheronV1SceneColdMappedBus *b,uint16_t pc,const uint8_t *p,size_t n)
{
    uint8_t v;
    for (size_t i=0;i<n;++i) if (!rd(b,(uint16_t)(pc+i),&v) || v!=p[i]) return false;
    return true;
}
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }

bool theron_v1_native_game_command_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    if (!cpu || !cycles || (cpu->p&0x28u) ||
        !theron_v1_native_game_command_owns(b,cpu->pc)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    if (c.pc==0xd395u || c.pc==0xcd87u) {
        const uint8_t far[]={0x20,jp?0x3a:0x40,0x45};
        /* Leave the inline far descriptor for the actual trampoline. */
        bool valid=c.pc==0xd395u ? bytes(b,c.pc,dispatch,sizeof dispatch) :
            bytes(b,c.pc,far,sizeof far);
        uint8_t lo,hi;
        if (!valid || !rd(b,(uint16_t)(c.pc+1u),&lo) ||
            !rd(b,(uint16_t)(c.pc+2u),&hi)) return false;
        uint16_t ret=(uint16_t)(c.pc+2u);
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) return false;
        c.pc=(uint16_t)(lo|((unsigned)hi<<8)); n=7;
    } else if (c.pc==0xd3cbu) {
        if (!bytes(b,c.pc,jump,sizeof jump)) return false;
        c.pc=0xcd87u; n=4;
    } else if (c.pc==0xcd8du) {
        if (!bytes(b,c.pc,store,sizeof store) || !wr(b,0x20bbu,c.a)) return false;
        c.pc+=2u; n=4;
    } else {
        if (!bytes(b,c.pc,copy,sizeof copy)) return false;
        uint8_t y,a,x,v;
        /* TII temporarily pushes Y/A/X, then restores them. */
        if (!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) return false;
        for (unsigned i=0;i<2u;++i)
            if (!rd(b,(uint16_t)(0x20b4u+i),&v) ||
                !wr(b,(uint16_t)(0x2040u+i),v)) return false;
        if (!pop(b,&c,&x) || !pop(b,&c,&a) || !pop(b,&c,&y)) return false;
        c.x=x; c.a=a; c.y=y; c.pc+=7u; n=29;
    }
    *cpu=c; *cycles=n; return true;
}

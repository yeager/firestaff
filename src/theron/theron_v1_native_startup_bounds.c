#include "theron_v1_native_startup_bounds.h"
#include "theron_v1_scene_media_internal.h"

#define BOUNDS_TAG UINT32_C(0x424e4431)

bool theron_v1_native_startup_bounds_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1NativeStartupBoundsSource *out)
{
    if (!out || !md5 || !theron_v1_track02_raw_bytes_match_md5(track,size,md5))
        return false;
    bool jp=scene_media_jp(md5);
    if (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5))
        return false;
    size_t base=jp?0x81800u:0x82000u;
    unsigned entry=jp?0x4245u:0x4248u,caller=jp?0xcbf7u:0xcc0au;
    TheronV1NativeStartupBoundsSource s={.jp=jp,.tag=BOUNDS_TAG};
    if (!scene_media_copy_user(track,size,md5,base+(entry&8191u),s.code,sizeof s.code) ||
        !scene_media_copy_user(track,size,md5,base+2u*8192u+(caller&8191u),s.call,sizeof s.call) ||
        s.code[0]!=0xad || s.code[1]!=0x7c || s.code[2]!=0x26 ||
        s.code[0x0b]!=0x60 || s.code[sizeof s.code-1u]!=0x60 ||
        s.call[0]!=0x20 || s.call[1]!=(uint8_t)entry || s.call[2]!=(uint8_t)(entry>>8))
        return false;
    *out=s;
    return true;
}

static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void compare(TheronV1ColdCpu *c,uint8_t a,uint8_t v)
{
    c->p=(uint8_t)((c->p&~1u)|(a>=v)); nz(c,(uint8_t)(a-v));
}
static void add(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=c->a+v+(c->p&1u);
    uint8_t r=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u)|
        ((~(c->a^v)&(c->a^r)&0x80u)?0x40u:0u));
    c->a=r; nz(c,r);
}
bool theron_v1_native_startup_outer_raw(TheronV1SceneColdMappedBus *b,bool jp,
    uint16_t *raw)
{
    uint8_t low,v;
    if(!b || !b->bound || !raw || !theron_v1_scene_cold_bus_read(b,0x21f9,&low))
        return false;
    bool alternate=jp && low==0x24u;
    if(low!=(alternate?0x24u:(jp?0x21u:0x27u))) return false;
    uint16_t wrapper=alternate?0x45e0u:jp?0x45ddu:0x45e3u;
    const uint8_t outer[]={jp?0x77:0x7d,0x45,low,0x46,0x69,
                           jp?0x04:0x07,0x42,0x3f,0x40};
    for(unsigned i=0;i<sizeof outer;i++)
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21f7u+i),&v) ||
           v!=outer[i]) return false;
    if(alternate) {
        const uint8_t entry[]={0x20,(uint8_t)wrapper,0x45};
        for(unsigned i=0;i<sizeof entry;i++)
            if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4200u+i),&v) ||
               v!=entry[i]) return false;
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(wrapper+0x42u),&v) || v!=0x20u)
            return false;
    }
    *raw=(uint16_t)(0x4600u|low);
    return true;
}

/* The wrapper's JSR return address moves with the JP $45E0 variant.
 * Authenticate the pair, including both inline calls, before using that frame. */
static bool outer_frame(TheronV1SceneColdMappedBus *b,bool jp,bool pair)
{
    uint8_t low,v;
    if(!theron_v1_scene_cold_bus_read(b,0x21f9,&low)) return false;
    bool alternate=jp && low==0x24u;
    if(low!=(alternate?0x24u:(jp?0x21u:0x27u))) return false;
    const uint8_t bytes[]={jp?0x77:0x7d,0x45,low,0x46,0x69,
                           jp?0x04:0x07,0x42,0x3f,0x40};
    for(unsigned i=0;i<sizeof bytes;i++)
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21f7u+i),&v) ||
           v!=bytes[i]) return false;
    if(pair || alternate) {
        uint8_t wrapper=alternate?0xe0u:(jp?0xddu:0xe3u);
        uint16_t target=jp?0xcbbau:0xcbcdu;
        const unsigned offsets[]={6u,80u,87u};
        for(unsigned i=0;i<sizeof offsets/sizeof offsets[0];i++)
            if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(target+offsets[i]),&v) ||
               v!=wrapper) return false;
        if(jp) {
            const uint8_t entry[]={0x20,wrapper,0x45};
            for(unsigned i=0;i<sizeof entry;i++)
                if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4200u+i),&v) ||
                   v!=entry[i]) return false;
            const uint8_t head[]={0x85,0xd8,0x84,0xd9,0x68,0x7a};
            for(unsigned i=0;i<sizeof head;i++)
                if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4500u+wrapper+i),&v) ||
                   v!=head[i]) return false;
            if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4500u+wrapper+0x42u),&v) ||
               v!=0x20u) return false;
        }
    }
    return true;
}
bool theron_v1_native_startup_bounds_far_pair(
    TheronV1SceneColdMappedBus *b,bool jp,uint16_t *wrapper_pc)
{
    uint8_t low;
    if(!b || !b->bound || !wrapper_pc || !outer_frame(b,jp,true) ||
       !theron_v1_scene_cold_bus_read(b,0x21f9,&low)) return false;
    *wrapper_pc=jp?(low==0x24u?0x45e0u:0x45ddu):0x45e3u;
    return true;
}
static bool frame(TheronV1SceneColdMappedBus *b,bool jp)
{
    uint8_t lo,hi;
    return theron_v1_scene_cold_bus_read(b,0x21f5,&lo) &&
        theron_v1_scene_cold_bus_read(b,0x21f6,&hi) &&
        lo==(jp?0xf9u:0x0cu) && hi==(jp?0xcbu:0xccu) && outer_frame(b,jp,false);
}
bool theron_v1_native_startup_bounds_step(const TheronV1NativeStartupBoundsSource *s,
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!s || s->tag!=BOUNDS_TAG || !b || !b->bound || !cpu || !cycles ||
        (cpu->p&0x28u) || cpu->sp!=0xf4u || b->mpr[0]!=0xffu ||
        b->mpr[1]!=0xf8u || b->mpr[2]!=0x68u || b->mpr[6]!=0x6au || b->mpr[7]!=0 ||
        !frame(b,s->jp)) return false;
    uint16_t base=s->jp?0x4245u:0x4248u, caller=s->jp?0xcbf7u:0xcc0au;
    unsigned off=(uint16_t)(cpu->pc-base);
    /* Only instruction boundaries in the authenticated routine are owned. */
    static const uint8_t boundaries[]={
        0x00,0x03,0x05,0x07,0x09,0x0b,0x0c,0x0d,0x0e,0x11,0x14,0x17,
        0x1a,0x1d,0x20,0x21,0x22,0x24,0x25,0x26,0x27,0x29,0x2b,0x2c,
        0x2d,0x30,0x33,0x36,0x37,0x38,0x39,0x3a,0x3b,0x3d,0x3f,0x40,
        0x41,0x44,0x47,0x4a,0x4d,0x50,0x53,0x56,0x59,0x5c,0x5f,0x62,
        0x65,0x66,0x67,0x68,0x69,0x6a,0x6c,0x6e};
    bool boundary=false;
    for (unsigned i=0;i<sizeof boundaries;i++) if (off==boundaries[i]) boundary=true;
    if (!boundary || off>=sizeof s->code) return false;
    uint8_t v;
    for (unsigned i=0;i<sizeof s->call;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(caller+i),&v) || v!=s->call[i])
            return false;
    uint8_t op=s->code[off];
    unsigned len=(op==0xad || op==0xbd || op==0x99)?3u:
        (op==0xf0 || op==0x29 || op==0xc9 || op==0x90 || op==0x69 || op==0xe0)?2u:1u;
    if (len>sizeof s->code-off) return false;
    for (unsigned i=0;i<len;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(cpu->pc+i),&v) || v!=s->code[off+i])
            return false;
    TheronV1ColdCpu c=*cpu;
    uint16_t a=len==3u?(uint16_t)(s->code[off+1u]|((uint16_t)s->code[off+2u]<<8)):0;
    uint8_t imm=len==2u?s->code[off+1u]:0;
    unsigned n;
    switch (op) {
    case 0xad: case 0xbd:
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(a+(op==0xbd?c.x:0)),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x99:
        if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(a+c.y),c.a)) return false;
        c.pc+=3; n=5; break;
    case 0xf0: case 0x90: {
        bool take=op==0xf0 ? (c.p&2u)!=0 : (c.p&1u)==0;
        c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)imm:0)); n=take?4:2; break;
    }
    case 0x29: c.a&=imm; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xc9: compare(&c,c.a,imm); c.pc+=2; n=2; break;
    case 0xe0: compare(&c,c.x,imm); c.pc+=2; n=2; break;
    case 0x82: c.x=0; ++c.pc; n=2; break;
    case 0xc2: c.y=0; ++c.pc; n=2; break;
    case 0x98: c.a=c.y; nz(&c,c.a); ++c.pc; n=2; break;
    case 0x18: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0x69: add(&c,imm); c.pc+=2; n=2; break;
    case 0xa8: c.y=c.a; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xe8: ++c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xc8: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0x60:
        c.sp=(uint8_t)(c.sp+2u);
        c.pc=(uint16_t)((s->jp?0xcbf9u:0xcc0cu)+1u); n=7; break;
    default: return false;
    }
    *cpu=c; *cycles=n;
    return true;
}

static bool live_source(TheronV1SceneColdMappedBus *b,bool jp,
                        TheronV1NativeStartupBoundsSource *s)
{
    if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
       b->mpr[2]!=0x68 || b->mpr[6]!=0x6a || b->mpr[7]!=0) return false;
    *s=(TheronV1NativeStartupBoundsSource){.jp=jp,.tag=BOUNDS_TAG};
    uint16_t base=jp?0x4245u:0x4248u,call=jp?0xcbf7u:0xcc0au;
    uint32_t hash=UINT32_C(2166136261);
    for(unsigned i=0;i<sizeof s->code;i++) {
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&s->code[i])) return false;
        hash=(hash^s->code[i])*UINT32_C(16777619);
    }
    if(hash!=(jp?UINT32_C(0x2ab3a6ba):UINT32_C(0x03c9504c))) return false;
    const uint8_t before[]={0xad,jp?0xfb:0xfc,0x2e,0xf0,0x03};
    uint8_t v;
    for(unsigned i=0;i<sizeof before;i++)
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(call-5u+i),&v) || v!=before[i])
            return false;
    for(unsigned i=0;i<sizeof s->call;i++)
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(call+i),&s->call[i])) return false;
    return s->call[0]==0x20 && s->call[1]==(uint8_t)base && s->call[2]==(uint8_t)(base>>8);
}

bool theron_v1_native_startup_bounds_live_owns(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *cpu,bool jp)
{
    if(!b || !b->bound || !cpu || (cpu->p&0x28u) || b->mpr[0]!=0xff ||
       b->mpr[1]!=0xf8 || b->mpr[2]!=0x68 || b->mpr[6]!=0x6a || b->mpr[7]!=0)
        return false;
    uint16_t call=jp?0xcbf7u:0xcc0au;
    unsigned post=(uint16_t)(cpu->pc-(call+3u));
    bool post_pc=post==0u || post==2u || post==3u || post==6u ||
                 post==8u || post==10u || post==12u || post==14u;
    if((cpu->pc==call || post_pc) && cpu->sp==0xf6u) {
        return outer_frame(b,jp,true);
    }
    uint16_t base=jp?0x4245u:0x4248u;
    return cpu->sp==0xf4u && cpu->pc>=base && cpu->pc<=base+0x6eu &&
        frame(b,jp) && outer_frame(b,jp,true);
}

bool theron_v1_native_startup_bounds_live_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,bool jp,unsigned *cycles)
{
    if(cycles) *cycles=0;
    TheronV1NativeStartupBoundsSource s;
    if(!cycles || !theron_v1_native_startup_bounds_live_owns(b,cpu,jp) ||
       !live_source(b,jp,&s)) return false;
    uint16_t call=jp?0xcbf7u:0xcc0au,post=(uint16_t)(call+3u);
    if(cpu->pc>=post && cpu->pc<=post+14u) {
        /* Authenticate the post-RTS instructions and both following inline
         * call descriptors. Stop before either far JSR. */
        const uint8_t tail[]={0xa5,0xba,0x1a,0x8d,jp?0xf9:0xfa,0x2d,
            0xe6,0xda,0xa5,0xda,0xc9,0x01,0xd0,0x08,0x82,
            0x20,jp?0xdd:0xe3,0x45,0x02,0xaf,0x80,0x0d,
            0x20,jp?0xdd:0xe3,0x45,jp?0xe0:0xee,0x6d};
        uint8_t v,first;
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(post+16u),&first) ||
           (first!=(jp?0xddu:0xe3u) && !(jp && first==0xe0u))) return false;
        /* The seventh JP dungeon uses $45E0 for both calls. */
        for(unsigned i=0;i<sizeof tail;i++) {
            uint8_t expected=(jp && first==0xe0u && (i==16u || i==23u)) ?
                0xe0u : tail[i];
            if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(post+i),&v) || v!=expected)
                return false;
        }
        TheronV1ColdCpu c=*cpu;
        unsigned n;
        switch((uint16_t)(c.pc-post)) {
        case 0:
            if(!theron_v1_scene_cold_bus_read(b,0x20ba,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 2: ++c.a; nz(&c,c.a); ++c.pc; n=2; break;
        case 3:
            if(!theron_v1_scene_cold_bus_write(b,jp?0x2df9:0x2dfa,c.a)) return false;
            c.pc+=3; n=5; break;
        case 6:
            if(!theron_v1_scene_cold_bus_read(b,0x20da,&v)) return false;
            ++v;
            if(!theron_v1_scene_cold_bus_write(b,0x20da,v)) return false;
            nz(&c,v); c.pc+=2; n=6; break;
        case 8:
            if(!theron_v1_scene_cold_bus_read(b,0x20da,&c.a)) return false;
            nz(&c,c.a); c.pc+=2; n=4; break;
        case 10: compare(&c,c.a,1); c.pc+=2; n=2; break;
        case 12:
            if(!(c.p&2u)) { c.pc+=10; n=4; }
            else { c.pc+=2; n=2; }
            break;
        case 14: c.x=0; ++c.pc; n=2; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    if(cpu->pc==call) {
        if(cpu->p&2u) return false; /* preceding BEQ skips the JSR */
        uint16_t raw=jp?0xcbf9u:0xcc0cu;
        if(!theron_v1_scene_cold_bus_write(b,0x21f6u,(uint8_t)(raw>>8)) ||
           !theron_v1_scene_cold_bus_write(b,0x21f5u,(uint8_t)raw)) return false;
        cpu->sp=0xf4u; cpu->pc=jp?0x4245u:0x4248u; *cycles=7;
        return true;
    }
    return theron_v1_native_startup_bounds_step(&s,b,cpu,cycles);
}

bool theron_v1_native_startup_target_code_bind(
    TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *cpu,bool jp,
    uint8_t *code,size_t size)
{
    if(!b || !b->bound || !cpu || !code || size!=91u || (cpu->p&0x28u) ||
       cpu->sp!=0xf6u || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
       b->mpr[2]!=0x68 || b->mpr[6]!=0x6a || b->mpr[7]!=0) return false;
    uint16_t base=jp?0xcbbau:0xcbcdu;
    if(cpu->pc<base || cpu->pc>=base+size) return false;
    uint8_t v,first;
    if(!outer_frame(b,jp,true)) return false;
    if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+6u),&first) ||
       (first!=code[6] && !(jp && first==0xe0u))) return false;
    bool alternate=jp && first==0xe0u;
    uint8_t us_descriptor=0;
    if(!jp && !theron_v1_scene_cold_bus_read(b,(uint16_t)(base+47u),&us_descriptor))
        return false;
    bool us_third=!jp && us_descriptor==0xa5u;
    static const unsigned offsets[]={6,15,30,37,45,52,80,87};
    static const uint8_t values[]={0xe0,0x37,0x0f,0x7c,0xe0,0xe0,0xe0,0xe0};
    for(unsigned i=0;i<size;i++) {
        uint8_t expected=us_third && i==47u ? 0xa5u : code[i];
        if(alternate) for(unsigned j=0;j<sizeof offsets/sizeof offsets[0];j++)
            if(i==offsets[j]) expected=values[j];
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(base+i),&v) || v!=expected)
            return false;
    }
    if(alternate) for(unsigned j=0;j<sizeof offsets/sizeof offsets[0];j++)
        code[offsets[j]]=values[j];
    if(us_third) code[47]=0xa5u; /* third US dungeon's inline target */
    return true;
}

#include "theron_v1_system_irq1_dispatch.h"
#include "theron_v1_scene_media_internal.h"

bool theron_v1_system_irq1_source_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SystemIrq1Source *out)
{
    static const uint8_t code[]={0x48,0x5a,0xda,0xad,0,0,0x29,4};
    bool jp=scene_media_jp(md5);
    uint8_t bytes[sizeof code];
    if (!track || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(track,size,md5) ||
        !scene_media_copy_user(track,size,md5,(jp?0x81800u:0x82000u)+
            ((jp?0x42bcu:0x42bfu)&8191u),bytes,sizeof bytes) ||
        memcmp(bytes,code,sizeof code)) return false;
    *out=(TheronV1SystemIrq1Source){true,jp};
    return true;
}

static bool valid(const TheronV1SystemIrq1Source *s,
    const TheronV1SceneHostIrq *host,const TheronV1SystemIrq1Cpu *cpu,
    const TheronV1HostCpuIrqBus *bus)
{
    return s && s->ready && host && host->accepted && host->accepted->device &&
        cpu && (cpu->core.p&0x24u)==4u && bus && bus->advance && bus->read &&
        bus->peek && bus->write && bus->last_cycle;
}
static bool bytes_at(const TheronV1HostCpuIrqBus *b,uint16_t a,
    const uint8_t *bytes,size_t n)
{
    for (size_t i=0;i<n;i++)
        if (b->peek(b->context,(uint16_t)(a+i))!=bytes[i]) return false;
    return true;
}
static void finish(const TheronV1HostCpuIrqBus *b,uint8_t p,unsigned cycles)
{
    b->advance(b->context,cycles-1u);
    (void)b->last_cycle(b->context,p);
}
static void push(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,
    uint8_t value)
{
    b->write(b->context,(uint16_t)(0x2100u|c->core.sp),value);
    c->core.sp--;
}
static void push_reg(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,
    uint8_t value)
{
    finish(b,c->core.p,3);
    push(c,b,value);
    c->core.pc++;
}

TheronV1SystemIrq1Route theron_v1_system_irq1_enter(
    const TheronV1SystemIrq1Source *s,const TheronV1SceneHostIrq *host,
    TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b)
{
    static const uint8_t code[]={0x9f,0xf5,0xfa,0x48,0xda,0x5a};
    if (!valid(s,host,c,b) || c->core.pc!=0xe870u ||
        !bytes_at(b,0xe870u,code,sizeof code)) return THERON_SYSTEM_IRQ1_INVALID;
    b->advance(b->context,3);
    uint8_t f5=b->read(b->context,0x20f5u);
    b->advance(b->context,(f5&2u)?4u:2u);
    (void)b->last_cycle(b->context,c->core.p);
    c->core.pc=(f5&2u)?0xe86du:0xe873u;
    if (f5&2u) return THERON_SYSTEM_IRQ1_OTHER_VECTOR;
    push_reg(c,b,c->a); push_reg(c,b,c->x); push_reg(c,b,c->y);
    return THERON_SYSTEM_IRQ1_WORK;
}

TheronV1SystemIrq1Route theron_v1_system_irq1_work_prefix(
    const TheronV1SystemIrq1Source *s,const TheronV1SceneHostIrq *host,
    TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b)
{
    static const uint8_t code[]={0xad,0x00,0x00,0x85,0xf6,0x5f,0xf6,0x3b};
    if (!valid(s,host,c,b) || c->core.pc!=0xe876u ||
        !bytes_at(b,0xe876u,code,sizeof code)) return THERON_SYSTEM_IRQ1_INVALID;
    finish(b,c->core.p,5);
    c->a=b->read(b->context,0x0000u);
    c->core.p=(uint8_t)((c->core.p&~0x82u)|(c->a&0x80u)|(c->a?0u:2u));
    c->core.pc=0xe879u;
    finish(b,c->core.p,4);
    b->write(b->context,0x20f6u,c->a);
    c->core.pc=0xe87bu;
    b->advance(b->context,3);
    uint8_t f6=b->read(b->context,0x20f6u);
    b->advance(b->context,(f6&0x20u)?2u:4u);
    (void)b->last_cycle(b->context,c->core.p);
    c->core.pc=(f6&0x20u)?0xe87eu:0xe8b9u;
    return (f6&0x20u)?THERON_SYSTEM_IRQ1_DEVICE_WORK:THERON_SYSTEM_IRQ1_CONTINUE;
}

TheronV1SystemIrq1Route theron_v1_system_irq1_dispatch(
    const TheronV1SystemIrq1Source *s,const TheronV1SceneHostIrq *host,
    TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b)
{
    static const uint8_t code[]={0x4f,0xf5,0x02,0x44,0xb1};
    static const uint8_t jump[]={0x6c,0x08,0x22};
    static const uint8_t game[]={0x48,0x5a,0xda,0xad,0,0,0x29,4};
    if (!valid(s,host,c,b) || c->core.pc!=0xe8b4u ||
        !bytes_at(b,0xe8b4u,code,sizeof code)) return THERON_SYSTEM_IRQ1_INVALID;
    uint8_t f5=b->peek(b->context,0x20f5u);
    uint16_t target=(uint16_t)(b->peek(b->context,0x2208u)|
                            ((uint16_t)b->peek(b->context,0x2209u)<<8));
    uint16_t expected=s->jp?0x42bcu:0x42bfu;
    if ((f5&0x10u) && (target!=expected ||
        !bytes_at(b,0xe86au,jump,sizeof jump) ||
        !bytes_at(b,target,game,sizeof game))) return THERON_SYSTEM_IRQ1_INVALID;
    b->advance(b->context,3);
    f5=b->read(b->context,0x20f5u);
    b->advance(b->context,(f5&0x10u)?2u:4u);
    (void)b->last_cycle(b->context,c->core.p);
    if (!(f5&0x10u)) {
        c->core.pc=0xe8b9u;
        return THERON_SYSTEM_IRQ1_CONTINUE;
    }
    /* Caller guarantees stable source RAM/mapping during this fragment. */
    finish(b,c->core.p,8);
    push(c,b,0xe8u); push(c,b,0xb8u);
    c->core.pc=0xe86au;
    finish(b,c->core.p,7);
    uint8_t lo=b->read(b->context,0x2208u);
    uint8_t hi=b->read(b->context,0x2209u);
    c->core.pc=(uint16_t)(lo|((uint16_t)hi<<8));
    push_reg(c,b,c->a); push_reg(c,b,c->y); push_reg(c,b,c->x);
    return THERON_SYSTEM_IRQ1_GAME_STATUS;
}

#include "theron_v1_host_pad_irq.h"
#include "theron_v1_scene_media_internal.h"

static const uint8_t pad_code[]={
  0xa9,1,0x8d,0,0x10,0xa9,3,0x8d,0,0x10,0xa9,1,0x8d,0,0x10,
  0x48,0x68,0xad,0,0x10,0x0a,0x0a,0x0a,0x0a,0x8d,0xb8,0x28,
  0xa9,0,0x8d,0,0x10,0x48,0x68,0xad,0,0x10,0x29,0x0f,
  0x0d,0xb8,0x28,0x49,0xff,0x8d,0xb8,0x28,0xc9,0x0f,
  0xd0,3,0x4c,0,0xe0,0x60};
bool theron_v1_host_pad_source_read(const uint8_t *t,size_t n,const char *md5,
    TheronV1HostPadSource *out)
{
    bool jp=scene_media_jp(md5);
    uint8_t bytes[sizeof pad_code],call[3],restore[4];
    static const uint8_t restore_code[]={0xfa,0x7a,0x68,0x40};
    uint16_t pc=jp?0x44b0:0x44b6;
    size_t base=jp?0x81800u:0x82000u;
    if (!t || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(t,n,md5) ||
        !scene_media_copy_user(t,n,md5,base+(pc&8191u),bytes,sizeof bytes) ||
        memcmp(bytes,pad_code,sizeof bytes) ||
        !scene_media_copy_user(t,n,md5,base+((jp?0x4346u:0x4349u)&8191u),call,3) ||
        !scene_media_copy_user(t,n,md5,base+((jp?0x42c6u:0x42c9u)&8191u),restore,4) ||
        memcmp(restore,restore_code,4) || call[0]!=0x20 || call[1]!=(uint8_t)pc || call[2]!=(uint8_t)(pc>>8)) return false;
    *out=(TheronV1HostPadSource){true,jp};
    return true;
}
static void finish(const TheronV1HostCpuIrqBus *b,uint8_t p,unsigned n)
{
    b->advance(b->context,n-1u); (void)b->last_cycle(b->context,p);
}
static void nz(TheronV1SystemIrq1Cpu *c,uint8_t v)
{
    c->core.p=(uint8_t)((c->core.p&~0x82u)|(v&0x80u)|(v?0u:2u));
}
static void push(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b)
{
    finish(b,c->core.p,3);
    b->write(b->context,(uint16_t)(0x2100u|c->core.sp),c->a); c->core.sp--;
}
static void pull(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b)
{
    finish(b,c->core.p,4); c->core.sp++;
    c->a=b->read(b->context,(uint16_t)(0x2100u|c->core.sp)); nz(c,c->a);
}
static void imm(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,uint8_t a)
{
    finish(b,c->core.p,2); c->a=a; nz(c,a);
}
static void store(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,uint16_t a)
{
    finish(b,c->core.p,5); b->write(b->context,a,c->a);
}
static uint8_t load(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,uint16_t a)
{
    finish(b,c->core.p,5); c->a=b->read(b->context,a); nz(c,c->a); return c->a;
}
TheronV1HostPadRoute theron_v1_host_pad_irq(const TheronV1HostPadSource *s,
    TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,TheronV1HostPadResult *out)
{
    if (!s || !s->ready || !c || !b || !b->advance || !b->read ||
        !b->peek || !b->write || !b->last_cycle || !out ||
        (c->core.p&0x24u)!=4u || c->core.pc!=(s->jp?0x44b0u:0x44b6u))
        return THERON_HOST_PAD_INVALID;
    uint16_t ret=s->jp?0x4348u:0x434bu;
    for (size_t i=0;i<sizeof pad_code;i++)
        if (b->peek(b->context,(uint16_t)(c->core.pc+i))!=pad_code[i])
            return THERON_HOST_PAD_INVALID;
    if (b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(c->core.sp+1u)))!=(uint8_t)ret ||
        b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(c->core.sp+2u)))!=(uint8_t)(ret>>8))
        return THERON_HOST_PAD_INVALID;
    imm(c,b,1); store(c,b,0x1000); imm(c,b,3); store(c,b,0x1000);
    imm(c,b,1); store(c,b,0x1000); push(c,b); pull(c,b);
    uint8_t first=load(c,b,0x1000);
    for (unsigned i=0;i<4;i++) {
        finish(b,c->core.p,2);
        c->core.p=(uint8_t)((c->core.p&~1u)|(c->a>>7));
        c->a=(uint8_t)(c->a<<1); nz(c,c->a);
    }
    store(c,b,0x28b8);
    imm(c,b,0); store(c,b,0x1000); push(c,b); pull(c,b);
    uint8_t second=load(c,b,0x1000);
    finish(b,c->core.p,2); c->a&=15u; nz(c,c->a);
    finish(b,c->core.p,5); c->a|=b->read(b->context,0x28b8); nz(c,c->a);
    finish(b,c->core.p,2); c->a^=255u; nz(c,c->a);
    uint8_t latched=c->a; store(c,b,0x28b8);
    finish(b,c->core.p,2);
    uint8_t diff=(uint8_t)(c->a-15u);
    c->core.p=(uint8_t)((c->core.p&~1u)|(c->a>=15u?1u:0u)); nz(c,diff);
    bool reset=c->a==15u;
    finish(b,c->core.p,reset?2u:4u);
    *out=(TheronV1HostPadResult){first,second,latched};
    if (reset) {
        finish(b,c->core.p,4); c->core.pc=0xe000u; return THERON_HOST_PAD_RESET;
    }
    finish(b,c->core.p,7);
    c->core.sp++; uint8_t lo=b->read(b->context,(uint16_t)(0x2100u|c->core.sp));
    c->core.sp++; uint8_t hi=b->read(b->context,(uint16_t)(0x2100u|c->core.sp));
    c->core.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
    return THERON_HOST_PAD_RETURN;
}

bool theron_v1_host_game_irq_restore(const TheronV1HostPadSource *s,
    TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,TheronV1CpuIrqSample *sample)
{
    static const uint8_t code[]={0xfa,0x7a,0x68,0x40};
    uint16_t pc=s && s->jp?0x42c6u:0x42c9u;
    if (!s || !s->ready || !c || !b || !b->advance || !b->read ||
        !b->peek || !b->write || !b->last_cycle || !sample ||
        (c->core.p&0x24u)!=4u || c->core.pc!=pc) return false;
    for (size_t i=0;i<sizeof code;i++)
        if (b->peek(b->context,(uint16_t)(pc+i))!=code[i]) return false;
    uint8_t *regs[]={&c->x,&c->y,&c->a};
    for (unsigned i=0;i<3;i++) {
        finish(b,c->core.p,4); c->core.sp++;
        *regs[i]=b->read(b->context,(uint16_t)(0x2100u|c->core.sp));
        nz(c,*regs[i]); c->core.pc++;
    }
    return theron_v1_host_cpu_rti(&c->core,b,sample);
}

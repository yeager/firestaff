#include "theron_v1_host_irq_tail.h"
#include "theron_v1_scene_media_internal.h"

static const uint8_t gate_code[]={0xad,0x22,0x29,0xf0,0x04,0xee,0x27,0x29,0x60,0xad,0x0d,0x29};
bool theron_v1_host_irq_tail_source_read(const uint8_t *t,size_t n,const char *md5,
    TheronV1HostIrqTailSource *out)
{
    bool jp=scene_media_jp(md5);
    uint8_t tail[6],gate[sizeof gate_code];
    size_t base=jp?0x81800u:0x82000u;
    uint8_t expected[]={0xee,0xb7,0x28,0x20,jp?0x01:0x07,0x47};
    if (!t || !md5 || !out ||
        (!jp && strcmp(md5,THERON_TRACK02_MD5_US_BIN) && !scene_media_us_iso(md5)) ||
        !theron_v1_track02_raw_bytes_match_md5(t,n,md5) ||
        !scene_media_copy_user(t,n,md5,base+((jp?0x4349u:0x434cu)&8191u),tail,sizeof tail) ||
        !scene_media_copy_user(t,n,md5,base+((jp?0x4701u:0x4707u)&8191u),gate,sizeof gate) ||
        memcmp(tail,expected,sizeof tail) || memcmp(gate,gate_code,sizeof gate)) return false;
    *out=(TheronV1HostIrqTailSource){true,jp};
    return true;
}
static bool matches(const TheronV1HostCpuIrqBus *b,uint16_t a,const uint8_t *v,size_t n)
{
    for (size_t i=0;i<n;i++) if (b->peek(b->context,(uint16_t)(a+i))!=v[i]) return false;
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
static uint8_t increment(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,uint16_t a)
{
    finish(b,c->core.p,7);
    uint8_t v=(uint8_t)(b->read(b->context,a)+1u);
    b->write(b->context,a,v); nz(c,v); return v;
}
TheronV1HostIrqTailRoute theron_v1_host_irq_tail(
    const TheronV1HostIrqTailSource *s,TheronV1SystemIrq1Cpu *c,
    const TheronV1HostCpuIrqBus *b,TheronV1SceneClock *clock,TheronV1SceneSpriteIrq *sprites)
{
    if (!s || !s->ready || !c || !b || !b->advance || !b->read || !b->peek ||
        !b->write || !b->last_cycle || !clock || !sprites || clock->irq.stage!=2 ||
        (c->core.p&0x24u)!=4u) return THERON_IRQ_TAIL_INVALID;
    uint16_t pc=s->jp?0x4349u:0x434cu, target=s->jp?0x4701u:0x4707u;
    uint8_t tail[]={0xee,0xb7,0x28,0x20,(uint8_t)target,0x47};
    uint8_t gate=b->peek(b->context,0x2922);
    if (c->core.pc!=pc || !matches(b,pc,tail,sizeof tail) ||
        !matches(b,target,gate_code,sizeof gate_code) ||
        b->peek(b->context,0x28b7)!=clock->timer_28b7 || gate!=sprites->gate_2922 ||
        (gate && b->peek(b->context,0x2927)!=sprites->partial_2927)) return THERON_IRQ_TAIL_INVALID;
    (void)increment(c,b,0x28b7);
    /* Stage 2 and timer were checked before the live write. */
    (void)theron_v1_scene_clock_irq_finish(clock);
    c->core.pc=(uint16_t)(pc+3u);
    finish(b,c->core.p,7);
    uint16_t ret=(uint16_t)(pc+5u);
    b->write(b->context,(uint16_t)(0x2100u|c->core.sp),(uint8_t)(ret>>8)); c->core.sp--;
    b->write(b->context,(uint16_t)(0x2100u|c->core.sp),(uint8_t)ret); c->core.sp--;
    c->core.pc=target;
    finish(b,c->core.p,5); c->a=b->read(b->context,0x2922); nz(c,c->a);
    finish(b,c->core.p,c->a?2u:4u);
    c->core.pc=(uint16_t)(target+(c->a?5u:9u));
    if (!c->a) return THERON_IRQ_TAIL_JOYPAD_CONTINUE;
    sprites->partial_2927=increment(c,b,0x2927);
    c->core.pc++;
    finish(b,c->core.p,7);
    c->core.sp++; uint8_t lo=b->read(b->context,(uint16_t)(0x2100u|c->core.sp));
    c->core.sp++; uint8_t hi=b->read(b->context,(uint16_t)(0x2100u|c->core.sp));
    c->core.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
    return THERON_IRQ_TAIL_GATE_RETURN;
}

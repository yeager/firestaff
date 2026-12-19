#include "theron_v1_startup_wait.h"
#include "theron_v1_scene_media_internal.h"
#define WAIT_TAG UINT32_C(0x57535431)
bool theron_v1_startup_wait_source_read(const uint8_t *raw,size_t size,
    const char *md5,TheronV1StartupWaitSource *out)
{
    TheronV1StartupWaitSource s={.tag=WAIT_TAG};
    if(!out || !theron_v1_scene_vblank_wait_source_read(raw,size,md5,&s.wait)) return false;
    *out=s; return true;
}
static void nz(TheronV1SystemIrq1Cpu *c,uint8_t v)
{
    c->core.p=(uint8_t)((c->core.p&~0x82u)|(v&0x80u)|(v?0u:2u));
}
static void push(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b,uint8_t v)
{
    b->write(b->context,(uint16_t)(0x2100u|c->core.sp),v); --c->core.sp;
}
static uint8_t pull(TheronV1SystemIrq1Cpu *c,const TheronV1HostCpuIrqBus *b)
{
    ++c->core.sp; return b->read(b->context,(uint16_t)(0x2100u|c->core.sp));
}
TheronV1StartupWaitResult theron_v1_startup_wait_step(
    const TheronV1StartupWaitSource *s,TheronV1StartupWait *st,TheronV1SystemIrq1Cpu *c,
    const uint8_t mpr[8],const TheronV1HostCpuIrqBus *b,const TheronV1SceneClock *clock,
    TheronV1VdcDisplayClock *video,TheronV1SceneHostIrq *host,
    const TheronV1SceneWaitHardware *hw,uint16_t *vector)
{
    static const uint8_t code[]={0x08,0x58,0xad,0xb7,0x28,0xcd,0xb7,0x28,0xf0,0xfb,0x28,0x60};
    if(!s || s->tag!=WAIT_TAG || !s->wait.ready || !st || !c || !mpr ||
       mpr[2]!=0x68u || mpr[6]!=0x6du || (c->core.p&0x20u) ||
       !b || !b->peek || !b->read || !b->write || !clock || !video || !video->device ||
       !host || !hw || !hw->advance || !hw->last_cycle || !vector)
        return THERON_START_WAIT_INVALID;
    uint16_t base=s->wait.jp?0x4526u:0x452cu;
    if((!st->active && (st->next_pc || c->core.pc!=base)) ||
       (st->active && st->next_pc!=c->core.pc)) return THERON_START_WAIT_INVALID;
    unsigned off=(uint16_t)(c->core.pc-base);
    if(off>=sizeof code) return THERON_START_WAIT_INVALID;
    for(unsigned i=0;i<sizeof code;++i)
        if(b->peek(b->context,(uint16_t)(base+i))!=code[i]) return THERON_START_WAIT_INVALID;
    switch(off) {
    case 0: {
        uint8_t sp=c->core.sp;
        uint16_t ret=b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(sp+1u)));
        ret|=(uint16_t)b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(sp+2u)))<<8u;
        bool bat=ret==(s->wait.jp?0xd87au:0xd8b5u) ||
                 ret==(s->wait.jp?0xd893u:0xd8ceu);
        if(ret!=0xd636u && ret!=0xd648u && !bat) return THERON_START_WAIT_INVALID;
        if(bat && (b->peek(b->context,(uint16_t)(ret-2u))!=0x20u ||
                   b->peek(b->context,(uint16_t)(ret-1u))!=(uint8_t)base ||
                   b->peek(b->context,ret)!=(uint8_t)(base>>8u)))
            return THERON_START_WAIT_INVALID;
        st->return_pc=(uint16_t)(ret+1u);
        c->core.p&=(uint8_t)~0x20u; push(c,b,(uint8_t)(c->core.p|0x10u));
        c->core.pc++; break; }
    case 1: {
        bool enabled=!(c->core.p&4u);
        if(theron_v1_scene_vblank_wait_enter(&s->wait,&st->wait,&enabled)!=THERON_VBLANK_WAIT_SAMPLE)
            return THERON_START_WAIT_INVALID;
        c->core.p&=(uint8_t)~4u; c->core.pc++; break;
    }
    case 2:
        if(clock->irq.stage || b->peek(b->context,0x28b7u)!=clock->timer_28b7)
            return THERON_START_WAIT_INVALID;
        if(theron_v1_scene_vblank_wait_sample(&s->wait,&st->wait,clock)!=THERON_VBLANK_WAIT_PENDING)
            return THERON_START_WAIT_INVALID;
        c->a=b->read(b->context,0x28b7u); nz(c,c->a); c->core.pc+=3; break;
    case 5: case 8: {
        TheronV1SceneWaitCpu cpu={c->core.pc,c->a,c->core.p};
        TheronV1SceneWaitStep r=theron_v1_scene_vblank_wait_step(&s->wait,&st->wait,
            clock,video,host,&cpu,hw,vector);
        if(r==THERON_WAIT_STEP_INVALID) return THERON_START_WAIT_INVALID;
        c->core.pc=cpu.pc; c->core.p=cpu.p;
        st->next_pc=c->core.pc;
        if(r==THERON_WAIT_STEP_VDC_IRQ) return THERON_START_WAIT_VDC_IRQ;
        if(r==THERON_WAIT_STEP_OTHER_IRQ) return THERON_START_WAIT_OTHER_IRQ;
        return THERON_START_WAIT_STEP;
    }
    case 10: c->core.p=pull(c,b); c->core.pc++; break;
    case 11: {
        uint8_t sp=c->core.sp;
        uint16_t ret_expected=(uint16_t)(st->return_pc-1u);
        bool valid=st->return_pc==0xd637u || st->return_pc==0xd649u ||
            st->return_pc==(s->wait.jp?0xd87bu:0xd8b6u) ||
            st->return_pc==(s->wait.jp?0xd894u:0xd8cfu);
        if(!valid ||
           b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(sp+1u)))!=(uint8_t)ret_expected ||
           b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(sp+2u)))!=(uint8_t)(ret_expected>>8u))
            return THERON_START_WAIT_INVALID;
        uint16_t ret=pull(c,b); ret|=(uint16_t)pull(c,b)<<8u;
        c->core.pc=(uint16_t)(ret+1u); *st=(TheronV1StartupWait){0};
        return THERON_START_WAIT_RETURN;
    }
    default: return THERON_START_WAIT_INVALID;
    }
    st->next_pc=c->core.pc; st->active=true; return THERON_START_WAIT_STEP;
}

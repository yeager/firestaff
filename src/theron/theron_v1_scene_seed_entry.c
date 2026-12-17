#include "theron_v1_scene_seed_entry.h"

static bool valid_source(const TheronV1SceneStartupSource *source)
{
    return source && source->tag==UINT32_C(0x53544754) &&
        (source->region==1u || source->region==2u);
}

static uint8_t nz(uint8_t p,uint8_t a)
{
    return (uint8_t)((p&~0x82u)|(a&0x80u)|(a?0u:2u));
}

static uint8_t adc_flags(uint8_t p,uint8_t a,uint8_t b,unsigned carry)
{
    unsigned sum=(unsigned)a+b+carry;
    uint8_t result=(uint8_t)sum;
    return nz((uint8_t)((p&~0x41u)|(sum>>8u)|
        ((~(a^b)&(a^result)&0x80u)?0x40u:0u)),result);
}

bool theron_v1_scene_seed_entry_first(const TheronV1SceneStartupSource *source,
    TheronV1SceneClock *clock,TheronV1SceneSeedCpu *cpu)
{
    if (!valid_source(source) || !clock || !cpu || clock->irq.stage ||
        clock->phase!=THERON_SCENE_CLOCK_IDLE || (cpu->p&0x28u) ||
        cpu->pc!=(source->region==1u?0x464au:0x4650u)) return false;
    uint8_t first=clock->timer_28b7;
    uint8_t shifted=(uint8_t)(first<<1u);
    unsigned carry=first>>7u;
    if (!theron_v1_scene_clock_seed_first(clock)) return false;
    cpu->p=adc_flags(cpu->p,shifted,0x42u,carry);
    cpu->a=clock->rng.state_28b9;
    cpu->pc=(uint16_t)(cpu->pc+9u);
    return true;
}

bool theron_v1_scene_seed_entry_to_4190(const TheronV1SceneStartupSource *source,
    const TheronV1SceneVblankWaitSource *timer,TheronV1SceneClock *clock,
    TheronV1SceneSeedCpu *cpu,TheronV1SceneStartupWait *wait,
    TheronV1SceneStartupWaitRam *ram)
{
    if (!valid_source(source) || !timer || !timer->ready ||
        timer->jp!=(source->region==1u) || !clock || !cpu || !wait || !ram ||
        clock->irq.stage || clock->phase!=THERON_SCENE_CLOCK_SEED_SECOND ||
        wait->phase || (cpu->p&0x28u) ||
        cpu->pc!=(source->region==1u?0x4653u:0x4659u)) return false;
    unsigned first_sum=(unsigned)(uint8_t)(clock->seed_first<<1u)+
        0x42u+(clock->seed_first>>7u);
    if (cpu->a!=(uint8_t)first_sum ||
        (cpu->p&1u)!=(first_sum>>8u) ||
        clock->rng.state_28b9!=(uint8_t)first_sum) return false;
    TheronV1SceneClock next=*clock;
    TheronV1SceneStartupWait next_wait=*wait;
    TheronV1SceneStartupWaitRam next_ram=*ram;
    uint8_t second=next.timer_28b7;
    if (!theron_v1_scene_clock_seed_second(&next) ||
        theron_v1_scene_startup_wait_begin(source,timer,&next_wait,&next,
            &next_ram)!=THERON_STARTUP_CALL_4190) return false;
    uint8_t p=adc_flags(cpu->p,second,0x64u,first_sum>>8u);
    cpu->a=next.rng.state_28ba;
    cpu->p=nz(p,cpu->a); /* EOR #$4D preserves C/V. */
    cpu->pc=0x4190u;
    *clock=next; *wait=next_wait; *ram=next_ram;
    return true;
}

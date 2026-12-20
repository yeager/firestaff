#ifndef THERON_V1_STARTUP_OBJECT_FRAME_H
#define THERON_V1_STARTUP_OBJECT_FRAME_H
#include "theron_v1_system_irq1_dispatch.h"

/* Offsets count bytes above SP, with the HuC6280's 8-bit stack wrap. */
static inline uint8_t startup_object_byte(const TheronV1HostCpuIrqBus *b,
    uint8_t sp,unsigned n)
{
    return b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(sp+n)));
}
static inline bool startup_object_pair(const TheronV1HostCpuIrqBus *b,
    uint8_t sp,unsigned n,uint16_t v)
{
    return startup_object_byte(b,sp,n)==(uint8_t)v &&
        startup_object_byte(b,sp,n+1u)==(uint8_t)(v>>8);
}
/* Validate the caller's frame, below an adjusted far return. Kind 0
 * starts at the inline-copy return, kind 1 at the $D678 JSR return,
 * and kind 2 at the X saved by PHX. */
static inline bool startup_object_parent(const TheronV1HostCpuIrqBus *b,
    bool jp,uint8_t sp,unsigned n,unsigned kind)
{
    uint16_t trampoline=jp?0x4577u:0x457du;
    uint16_t outer=jp?0x4621u:0x4627u;
    if (kind==0u) {
        if (!startup_object_pair(b,sp,n,trampoline)) return false;
        n+=2;
    } else {
        unsigned root=n+(kind==1u?2u:1u);
        if (kind!=1u && kind!=2u) return false;
        bool cf57=startup_object_pair(b,sp,root+3u,0xcf5bu);
        if (kind==1u && !startup_object_pair(b,sp,n,
                cf57?(jp?0xd665u:0xd678u):(jp?0xd678u:0xd68bu)))
            return false;
        n=root;
        if ((uint8_t)(sp+n)!=0xebu) return false;
        if (!startup_object_pair(b,sp,n,outer) ||
            startup_object_byte(b,sp,n+2u)!=0x6du ||
            !startup_object_pair(b,sp,n+3u,cf57?0xcf5bu:0xcf31u) ||
            !startup_object_pair(b,sp,n+5u,trampoline)) return false;
        n+=7;
    }
    return startup_object_pair(b,sp,n,outer) &&
        startup_object_byte(b,sp,n+2u)==0x6au &&
        startup_object_pair(b,sp,n+3u,jp?0xcc0du:0xcc20u) &&
        startup_object_pair(b,sp,n+5u,trampoline) &&
        startup_object_pair(b,sp,n+7u,outer) &&
        startup_object_byte(b,sp,n+9u)==0x69u &&
        startup_object_pair(b,sp,n+10u,jp?0x4204u:0x4207u) &&
        startup_object_pair(b,sp,n+12u,0x403fu);
}
/* The selected $D663/$D676 frame below the saved X. */
static inline bool startup_object_selected_parent(const TheronV1HostCpuIrqBus *b,
    bool jp,uint8_t sp,unsigned n)
{
    uint16_t t=jp?0x4577u:0x457du, o=jp?0x4621u:0x4627u;
    return startup_object_pair(b,sp,n,jp?0xd81du:0xd830u) &&
        startup_object_pair(b,sp,n+2u,t) &&
        startup_object_pair(b,sp,n+4u,jp?0xcc94u:0xcca7u) &&
        startup_object_pair(b,sp,n+6u,t) &&
        startup_object_pair(b,sp,n+8u,o) &&
        startup_object_byte(b,sp,n+10u)==0x69u &&
        startup_object_pair(b,sp,n+11u,jp?0x4204u:0x4207u) &&
        startup_object_pair(b,sp,n+13u,0x403fu);
}
/* $D304 is called with saved X above the first inline-copy return. */
static inline bool startup_object_direction_parent(const TheronV1HostCpuIrqBus *b,
    bool jp,uint8_t sp,unsigned n)
{
    if (!startup_object_pair(b,sp,n,jp?0x4621u:0x4627u) ||
        startup_object_byte(b,sp,n+2u)!=0x6au ||
        !startup_object_pair(b,sp,n+3u,jp?0xd699u:0xd6acu)) return false;
    if (startup_object_pair(b,sp,n+5u,jp?0xd81du:0xd830u))
        return startup_object_selected_parent(b,jp,sp,n+5u);
    return startup_object_parent(b,jp,sp,n+5u,2u);
}
/* Low-JP $D75E retains two saved X bytes under the inline-copy frame.
 * The caller's SP is $DB before its JSR to the far gateway. */
static inline bool startup_object_low_lookup_parent(
    const TheronV1HostCpuIrqBus *b,uint8_t sp)
{
    static const uint8_t outer[]={0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
        0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
    if (sp!=0xdbu || !startup_object_pair(b,sp,2u,0x4577u) ||
        !startup_object_pair(b,sp,4u,0x4621u) ||
        startup_object_byte(b,sp,6u)!=0x6cu ||
        !startup_object_pair(b,sp,7u,0xd308u) ||
        !startup_object_pair(b,sp,10u,0x4577u) ||
        !startup_object_pair(b,sp,12u,0x4621u) ||
        startup_object_byte(b,sp,14u)!=0x6au ||
        !startup_object_pair(b,sp,15u,0xd699u) ||
        !startup_object_pair(b,sp,18u,0xdb5du)) return false;
    for(unsigned i=0;i<sizeof outer;i++)
        if(startup_object_byte(b,sp,20u+i)!=outer[i]) return false;
    return true;
}
/* $D75E follows the pointer transfer with Y saved above the
 * $453A inline return and the $D304 far frame. */
static inline bool startup_object_lookup_parent(const TheronV1HostCpuIrqBus *b,
    bool jp,uint8_t sp)
{
    return startup_object_pair(b,sp,2u,jp?0x4577u:0x457du) &&
        startup_object_pair(b,sp,4u,jp?0x4621u:0x4627u) &&
        startup_object_byte(b,sp,6u)==0x6cu &&
        startup_object_pair(b,sp,7u,0xd308u) &&
        startup_object_pair(b,sp,10u,jp?0x4577u:0x457du) &&
        startup_object_direction_parent(b,jp,sp,12u);
}
#endif

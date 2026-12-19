#ifndef THERON_V1_STARTUP_REFERENCE_FAR_FRAME_H
#define THERON_V1_STARTUP_REFERENCE_FAR_FRAME_H
#include "theron_v1_system_irq1_dispatch.h"
static inline bool theron_v1_startup_reference_far_frame(
    const TheronV1HostCpuIrqBus *b,uint8_t sp,unsigned depth,bool jp)
{
    const uint8_t frame[]={
        jp?0x77:0x7d,0x45,jp?0x94:0xa7,0xcc,jp?0x77:0x7d,0x45,
        jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
    if (!b || !b->peek || b->peek(b->context,0x4036u)!=(jp?0x4au:0x50u))
        return false;
    for (unsigned i=0;i<sizeof frame;i++)
        if (b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(sp+depth+1u+i)))!=frame[i])
            return false;
    return true;
}
/* The selected slot has a different JSR return from the reference gateway. */
static inline bool theron_v1_startup_selected_slot_far_frame(
    const TheronV1HostCpuIrqBus *b,uint8_t sp,unsigned depth,bool jp)
{
    const uint8_t frame[]={
        jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
        jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
    if (!b || !b->peek || b->peek(b->context,0x4036u)!=(jp?0x4au:0x50u))
        return false;
    for (unsigned i=0;i<sizeof frame;i++)
        if (b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(sp+depth+1u+i)))!=frame[i])
            return false;
    return true;
}
#endif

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
/* Admission after the selected slot's $CE02/$CE15 far wrapper.
 * The far JSR and its saved bank precede the selected reference frame. */
static inline bool theron_v1_startup_selected_cf02_callee(
    const TheronV1HostCpuIrqBus *b,const uint8_t mpr[8],uint8_t sp,bool jp)
{
    if (!b || !b->peek || !mpr || sp!=0xedu || mpr[0]!=0xffu ||
        mpr[1]!=0xf8u || mpr[2]!=0x68u || mpr[3]<0x68u ||
        mpr[3]>0x87u || mpr[6]!=0x6du || mpr[7]!=0u) return false;
    const uint8_t top[]={jp?0x21:0x27,0x46,0x6a,jp?0x06:0x19,0xce};
    for (unsigned i=0;i<sizeof top;i++)
        if (b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(sp+1u+i)))!=top[i])
            return false;
    return theron_v1_startup_selected_slot_far_frame(b,sp,5u,jp);
}
/* The selected $6B:C7C6 body calls the zero-selector gateway with a
 * reverse trampoline still on the stack. */
static inline bool theron_v1_startup_selected_c7_frame(
    const TheronV1HostCpuIrqBus *b,uint8_t sp,unsigned depth,bool jp)
{
    const uint8_t top[]={jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,
                         jp?0x0b:0x1e,0xce};
    if (!b || !b->peek) return false;
    for (unsigned i=0;i<sizeof top;i++)
        if (b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(sp+depth+1u+i)))!=top[i])
            return false;
    return theron_v1_startup_selected_slot_far_frame(b,sp,depth+7u,jp);
}
/* The outline consumes its inline JSR and restores the selected C7
 * caller frame before jumping past the $FF terminator. */
static inline bool theron_v1_startup_selected_outline_return_frame(
    const TheronV1HostCpuIrqBus *b,uint8_t sp,bool jp)
{
    if (!b || !b->peek || sp!=0xe6u) return false;
    const uint8_t top[]={jp?0x21:0x27,0x46,0x6b,jp?0xe9:0xf7,0xc7};
    for (unsigned i=0;i<sizeof top;i++)
        if (b->peek(b->context,(uint16_t)(0x2100u|(uint8_t)(sp+1u+i)))!=top[i])
            return false;
    const uint8_t code[]={0xff,0xa9,0x01,0x20,jp?0x05:0x0b,0x45};
    uint16_t pc=jp?0x494au:0x4950u;
    for (unsigned i=0;i<sizeof code;i++)
        if (b->peek(b->context,(uint16_t)(pc+i))!=code[i]) return false;
    return theron_v1_startup_selected_c7_frame(b,sp,5u,jp);
}
#endif

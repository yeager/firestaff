#ifndef THERON_V1_SYSCARD_CD_CONTEXT_H
#define THERON_V1_SYSCARD_CD_CONTEXT_H
#include "theron_v1_scene_cold_mapped_bus.h"
#include "theron_v1_native_save_manager.h"

/* The stage selector can map a four-bank CD RAM window. The caller must
 * additionally validate the source instructions and all JSR frames. */
static inline bool theron_v1_syscard_cd_stage_bank(const TheronV1SceneColdMappedBus *b)
{
    if (!b || b->mpr[2]!=0x80) return false;
    if (b->mpr[3]==0x68) return true;
    unsigned first=b->mpr[3];
    return first>=0x6c && first<=0x84 && (first&3u)==0 &&
        b->mpr[4]==first+1u && b->mpr[5]==first+2u && b->mpr[6]==first+3u;
}
/* $36BC invokes AD_TRANS while the stage descriptor owns the stack. */
static inline bool theron_v1_syscard_ad_frame(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned off,uint16_t raw)
{
    uint8_t lo,hi;
    return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+1u)),&lo) &&
        theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|(uint8_t)(sp+off+2u)),&hi) &&
        (uint16_t)(lo|((uint16_t)hi<<8))==raw;
}
/* Reset's second $E009 call executes in the mixed loaded-game window.
 * The arguments are mutable during the service; validate them at entry only.
 * Check the actual call instruction as well as the live return frame. */
static inline bool theron_v1_syscard_cd_reset_call(TheronV1SceneColdMappedBus *b)
{
    uint8_t op,lo,hi;
    return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
        b->mpr[2]==0x80 && b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
        b->mpr[5]==0x6a && b->mpr[6]==0x6b && b->mpr[7]==0 &&
        theron_v1_scene_cold_bus_read(b,0x4090,&op) && op==0x20 &&
        theron_v1_scene_cold_bus_read(b,0x4091,&lo) && lo==0x09 &&
        theron_v1_scene_cold_bus_read(b,0x4092,&hi) && hi==0xe0;
}
static inline bool theron_v1_syscard_cd_reset_context(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned off)
{
    return theron_v1_syscard_cd_reset_call(b) &&
        theron_v1_syscard_ad_frame(b,sp,off,0x4092);
}
/* Each stage-3 inline descriptor follows a four-bank TAM window.
 * The caller and its six inline bytes are verified in main RAM. */
static inline bool theron_v1_stage3_descriptor_source(
    TheronV1SceneColdMappedBus *b,unsigned *slot)
{
    if (!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[6]!=0x6b || b->mpr[7]!=0 || b->mpr[2]<0x68 ||
        b->mpr[2]>0x84 || ((b->mpr[2]-0x68u)&3u)) return false;
    unsigned n=(b->mpr[2]-0x68u)/4u;
    if (b->mpr[3]!=b->mpr[2]+1u || b->mpr[4]!=b->mpr[2]+2u ||
        b->mpr[5]!=b->mpr[2]+3u) return false;
    uint16_t caller=(uint16_t)(0x38adu+17u*n);
    const uint8_t expected[]={0x20,0xe0,0x39,(uint8_t)(0x23u+0x10u*n),
        0,1,0,0x40,0x10};
    uint8_t v;
    for (unsigned i=0;i<sizeof expected;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(caller+i),&v) ||
            v!=expected[i]) return false;
    if (n) {
        const uint8_t prefix[]={0xa9,(uint8_t)(4u*n),0x18,0x65,0,
            0x20,0x9c,0x39};
        for (unsigned i=0;i<sizeof prefix;i++)
            if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(caller-8u+i),&v) ||
                v!=prefix[i]) return false;
    }
    if (!theron_v1_scene_cold_bus_read(b,0x3a04,&v) || v!=0x20 ||
        !theron_v1_scene_cold_bus_read(b,0x3a05,&v) || v!=0x09 ||
        !theron_v1_scene_cold_bus_read(b,0x3a06,&v) || v!=0xe0) return false;
    if (slot) *slot=n;
    return true;
}
static inline bool theron_v1_syscard_cd_inline_source(TheronV1SceneColdMappedBus *b)
{ return theron_v1_stage3_descriptor_source(b,NULL); }
/* Post-save startup's second descriptor enters $E009 inside a BSR.
 * Its executing code is the $80 copy, with $81..$84 mapped above it. */
static inline bool theron_v1_syscard_cd_save_boot_context(
    TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    if (!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x80 || b->mpr[3]!=0x81 || b->mpr[4]!=0x82 ||
        b->mpr[5]!=0x83 || b->mpr[6]!=0x84 || b->mpr[7]!=0) return false;
    for(unsigned recovery=0;recovery<2;recovery++) {
        uint16_t base=recovery ? 0x4019u : 0x4015u;
        uint16_t loop=base+142u;
        uint8_t v;
        const uint8_t call[]={0x20,0x09,0xe0};
        const uint8_t branch[]={0x44,0x3d};
        if(!theron_v1_syscard_ad_frame(b,sp,off,(uint16_t)(loop+38u)) ||
           !theron_v1_syscard_ad_frame(b,sp,off+2u,(uint16_t)(base+80u))) continue;
        bool valid=true;
        for(unsigned i=0;i<sizeof call;i++)
            valid=valid && theron_v1_scene_cold_bus_read(b,(uint16_t)(loop+36u+i),&v) && v==call[i];
        for(unsigned i=0;i<sizeof branch;i++)
            valid=valid && theron_v1_scene_cold_bus_read(b,(uint16_t)(base+79u+i),&v) && v==branch[i];
        if(valid) return true;
    }
    return false;
}
/* The CD service has popped its JSR frame and returned to CMP #0.
 * The BSR return remains on the stack. */
static inline bool theron_v1_syscard_cd_save_boot_return(
    TheronV1SceneColdMappedBus *b,uint8_t sp,uint16_t pc)
{
    if (!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x80 || b->mpr[3]!=0x81 || b->mpr[4]!=0x82 ||
        b->mpr[5]!=0x83 || b->mpr[6]!=0x84 || b->mpr[7]!=0) return false;
    for(unsigned recovery=0;recovery<2;recovery++) {
        uint16_t base=recovery ? 0x4019u : 0x4015u;
        uint16_t loop=base+142u;
        uint8_t v;
        const uint8_t code[]={0x20,0x09,0xe0,0xc9,0x00,0xd0,0xd5,0x60};
        if(pc!=loop+39u || !theron_v1_syscard_ad_frame(b,sp,0,(uint16_t)(base+80u)))
            continue;
        bool valid=true;
        for(unsigned i=0;i<sizeof code;i++)
            valid=valid && theron_v1_scene_cold_bus_read(b,(uint16_t)(loop+36u+i),&v) &&
                v==code[i];
        if(valid) return true;
    }
    return false;
}
/* The first post-save descriptor enters CD_EXEC directly, outside the
 * retry BSR. The code at $4000 may be replaced by the transfer itself. */
static inline bool theron_v1_syscard_cd_save_exec_frame(
    TheronV1SceneColdMappedBus *b,uint8_t sp,unsigned off)
{
    return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
        b->mpr[2]==0x80 && b->mpr[3]==0x81 && b->mpr[4]==0x82 &&
        b->mpr[5]==0x83 && b->mpr[6]==0x84 && b->mpr[7]==0 &&
        (theron_v1_syscard_ad_frame(b,sp,off,0x40a0) ||
         theron_v1_syscard_ad_frame(b,sp,off,0x40a4));
}
static inline bool theron_v1_syscard_cd_service_context(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned off)
{
    return theron_v1_syscard_cd_save_boot_context(b,sp,off) ||
        theron_v1_native_save_manager_cd_context(b,sp,off) ||
        theron_v1_syscard_cd_reset_context(b,sp,off) ||
        (theron_v1_syscard_cd_inline_source(b) &&
         theron_v1_syscard_ad_frame(b,sp,off,0x3a06));
}
static inline bool theron_v1_syscard_ad_outer(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned off)
{
    uint8_t op,lo,hi;
    /* Stage three's reset caller executes $3839 in main RAM after the
     * original sector transfer. Its saved A/Y sit below the JSR frame. */
    if (b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
        b->mpr[2]==0x80 && b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
        b->mpr[5]==0x6a && b->mpr[6]==0x6b && b->mpr[7]==0 &&
        theron_v1_syscard_ad_frame(b,sp,off,0x383b) &&
        theron_v1_scene_cold_bus_read(b,0x3839,&op) && op==0x20 &&
        theron_v1_scene_cold_bus_read(b,0x383a,&lo) && lo==0x33 &&
        theron_v1_scene_cold_bus_read(b,0x383b,&hi) && hi==0xe0)
        return true;
    /* The next descriptor invokes the same service with its own frame. */
    if (b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
        b->mpr[2]==0x80 && b->mpr[3]==0x81 && b->mpr[4]==0x69 &&
        b->mpr[5]==0x6a && b->mpr[6]==0x6b && b->mpr[7]==0 &&
        theron_v1_syscard_ad_frame(b,sp,off,0x3856) &&
        theron_v1_scene_cold_bus_read(b,0x3854,&op) && op==0x20 &&
        theron_v1_scene_cold_bus_read(b,0x3855,&lo) && lo==0x33 &&
        theron_v1_scene_cold_bus_read(b,0x3856,&hi) && hi==0xe0)
        return true;
    return b && b->mpr[2]==0x80 &&
        ((b->mpr[3]==0x81 && b->mpr[4]==0x79 && b->mpr[5]==0x7a && b->mpr[6]==0x7b) ||
         (theron_v1_syscard_cd_stage_bank(b) && b->mpr[3]!=0x68) ||
         /* The panel returns through the mixed CD RAM window. Its outer
          * stage frames distinguish it from the contiguous bank case. */
         (b->mpr[3]==0x81 && b->mpr[4]==0x69 && b->mpr[5]==0x6a && b->mpr[6]==0x6b &&
          theron_v1_syscard_ad_frame(b,sp,off+12u,0x42bc) &&
          theron_v1_syscard_ad_frame(b,sp,off+14u,0x429c))) &&
        theron_v1_syscard_ad_frame(b,sp,off,0x36be) &&
        theron_v1_syscard_ad_frame(b,sp,off+2u,0x3141) &&
        theron_v1_syscard_ad_frame(b,sp,off+6u,0x3117) &&
        theron_v1_syscard_ad_frame(b,sp,off+8u,0x4f64) &&
        theron_v1_syscard_ad_frame(b,sp,off+10u,0x49b1) &&
        theron_v1_scene_cold_bus_read(b,0x36bc,&op) && op==0x20 &&
        theron_v1_scene_cold_bus_read(b,0x36bd,&lo) && lo==0x33 &&
        theron_v1_scene_cold_bus_read(b,0x36be,&hi) && hi==0xe0;
}
static inline bool theron_v1_syscard_ad_child(TheronV1SceneColdMappedBus *b,
    uint8_t sp,unsigned off,uint16_t raw)
{
    return theron_v1_syscard_ad_frame(b,sp,off,raw) &&
        theron_v1_syscard_ad_outer(b,sp,off+2u);
}
#endif

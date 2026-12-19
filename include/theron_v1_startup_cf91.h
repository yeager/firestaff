#ifndef THERON_V1_STARTUP_CF91_H
#define THERON_V1_STARTUP_CF91_H
#include "theron_v1_scene_cold_host.h"

/* $6E:$CF91 is called through the selected-scene far trampoline.
 * Its reverse frame remains on the stack during the inline helper. */
static inline bool theron_v1_startup_cf91_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
    const uint8_t frame[]={jp?0x21:0x27,0x46,0x6a,
        jp?0x3d:0x50,jp?0xd8:0xd8,jp?0x77:0x7d,0x45,jp?0x94:0xa7,0xcc,
        jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
        jp?0x04:0x07,0x42,0x3f,0x40};
    uint8_t v;
    if (!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
        b->mpr[2]!=0x68 || b->mpr[3]<0x68 || b->mpr[3]>0x87 ||
        b->mpr[6]!=0x6e || b->mpr[7]!=0 ||
        !theron_v1_scene_cold_bus_read(b,0x4036,&v) || v!=(jp?0x4a:0x50))
        return false;
    for (unsigned i=0;i<sizeof frame;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21eeu+i),&v) ||
            v!=frame[i]) return false;
    return true;
}
/* The selected pointer reader recursively calls the same builder. */
static inline bool theron_v1_startup_cf91_nested_frame(TheronV1SceneColdMappedBus *b,bool jp)
{
    const uint8_t expected[]={jp?0xc9:0xce,0x51};
    const uint8_t outer[]={jp?0xc7:0xcc,0x52,0xbf,0xcf};
    uint8_t v;
    if (!theron_v1_startup_cf91_frame(b,jp) ||
        !theron_v1_scene_cold_bus_read(b,0x21e7,&v) || v!=3) return false;
    for (unsigned i=0;i<sizeof expected;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21e4u+i),&v) || v!=expected[i]) return false;
    for (unsigned i=0;i<sizeof outer;i++)
        if (!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21e8u+i),&v) || v!=outer[i]) return false;
    return true;
}
/* Selected $6A scene after the $6B:CDE0 far return. Executes the
 * $58E4 range predicate and returns to the caller's BEQ. Stops at the next
 * external call or the taken branch. Each call executes one instruction. */
bool theron_v1_startup_selected_range_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool jp,unsigned *cycles);
/* Execute the bounded $CF91 inline-copy and type-test prefix. The caller
 * routes each instruction with its returned cycle count. Stops at $CFA6. */
bool theron_v1_startup_cf91_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool jp,unsigned *cycles);
/* Classify the returned type through the first external JSR or fallback
 * at $CFC8. Each successful call executes one source instruction. */
bool theron_v1_startup_cf91_classify_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool jp,unsigned *cycles);
/* Enter $5142/$5147 from $CFBA or $51C5/$51CA from the
 * $52C3/$52C8 wrapper at $CFBD. Stops at the next external JSR.
 * The caller owns clocking and routes that JSR separately. */
bool theron_v1_startup_cf91_lookup_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool jp,unsigned *cycles);
/* Execute the $CFC8 fallback classifier until $D060/$D064 or the
 * external JSR at $D047. Resume at $D04A after that call returns. */
bool theron_v1_startup_cf91_fallback_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool jp,unsigned *cycles);
/* Own the $D047 JSR and its $58FB/$58FD range predicate through RTS
 * to $D04A. The selected-scene caller frame remains live. */
bool theron_v1_startup_cf91_range_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool jp,unsigned *cycles);
/* Execute the selected-scene post-classifier from $D060/$D064.
 * Stops before external JSRs $D097/$D0A4. Resume after their RTS;
 * the final $D0A7 RTS returns to the far trampoline. */
bool theron_v1_startup_cf91_post_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool jp,unsigned *cycles);
/* Selected $5142/$5147 builder JSR through the MPR3 mapper to PLX. */
bool theron_v1_startup_cf91_builder_map_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool jp,unsigned *cycles);
/* Selected builder prefix and post-product continuation. The product
 * and second mapper are separate handoffs. */
bool theron_v1_startup_cf91_project_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool jp,unsigned *cycles);
/* Selected second classifier call and pointer reader, stopping at its
 * recursive builder call or the next classifier branch. */
bool theron_v1_startup_cf91_secondary_step(TheronV1SceneColdMappedBus *,
    TheronV1ColdCpu *,bool jp,unsigned *cycles);
#endif

#include "theron_v1_native_save_boot.h"

/* Track 02, user LBA $3C3 or $3C7+4*n, loaded at $4000.
 * Both editions share these entry instructions. Only the six actual
 * slot identities are accepted. */
static bool bytes(TheronV1SceneColdMappedBus *b,uint16_t at,
    const uint8_t *expected,unsigned len)
{
    for(unsigned i=0;i<len;i++) {
        uint8_t v;
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(at+i),&v) || v!=expected[i])
            return false;
    }
    return true;
}
static void nz(TheronV1ColdCpu *c)
{
    c->p=(uint8_t)((c->p&~0x82u)|(c->a&0x80u)|(c->a==0 ? 2u : 0u));
}
/* -2 is invalid, -1 is the fixed recovery entry, 0..5 are slot entries. */
static int entry(TheronV1SceneColdMappedBus *b)
{
    static const uint8_t fixed[]={0x64,0x00,0x73,0x00,0x20,0x01,0x20,0x0f,0x00,
        0xa9,0x08,0x8d,0x00,0x27,0x62,0x20,0x2d,0xe0};
    if(bytes(b,0x4000,fixed,sizeof fixed)) return -1;
    uint8_t slot;
    if(!theron_v1_scene_cold_bus_read(b,0x4006,&slot) || slot>5) return -2;
    uint8_t code[]={0xa9,0x09,0x8d,0x00,0x27,0xa9,slot,0x8d,0x01,0x27,
                    0x62,0x20,0x2d,0xe0};
    return bytes(b,0x4000,code,sizeof code) ? slot : -2;
}
bool theron_v1_native_save_boot_psg_caller(TheronV1SceneColdMappedBus *b,uint16_t raw)
{
    if(!b || !b->bound || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
       b->mpr[2]<0x68 || b->mpr[2]>0x87 || b->mpr[7]!=0) return false;
    int slot=entry(b);
    if(slot==-2 || raw!=(slot==-1 ? 0x4018u : 0x4014u)) return false;
    static const uint8_t suffix[]={0xa9,0x01,0x85,0xff,0x20,0xd8,0xe0};
    return bytes(b,(uint16_t)(raw-6u),suffix,sizeof suffix);
}
TheronV1SaveBootResult theron_v1_native_save_boot_step(
    TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if(!b || !b->bound || !cpu || !cycles || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
       b->mpr[2]<0x68 || b->mpr[2]>0x87 || b->mpr[6]!=0x6d || b->mpr[7]!=0 ||
       (cpu->p&0x28u)) return THERON_SAVE_BOOT_INVALID;
    int kind=entry(b);
    if(kind==-2) return THERON_SAVE_BOOT_INVALID;
    uint8_t slot=kind<0 ? 0xffu : (uint8_t)kind;
    TheronV1ColdCpu c=*cpu;
    unsigned n;
    TheronV1SaveBootResult r=THERON_SAVE_BOOT_STEP;
    if(c.pc==(slot==0xff ? 0x4012u : 0x400eu) ||
       c.pc==(slot==0xff ? 0x4014u : 0x4010u) ||
       c.pc==(slot==0xff ? 0x4016u : 0x4012u)) {
        uint16_t base=slot==0xff ? 0x4012u : 0x400eu;
        if(!theron_v1_native_save_boot_psg_caller(b,(uint16_t)(base+6u)))
            return THERON_SAVE_BOOT_INVALID;
        if(c.pc==base) { c.a=1; nz(&c); c.pc+=2; n=2; }
        else if(c.pc==base+2u) {
            if(!theron_v1_scene_cold_bus_write(b,0x20ffu,c.a)) return THERON_SAVE_BOOT_INVALID;
            c.pc+=2; n=4;
        } else {
            uint16_t raw=(uint16_t)(c.pc+2u);
            if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(raw>>8)))
                return THERON_SAVE_BOOT_INVALID;
            --c.sp;
            if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),(uint8_t)raw))
                return THERON_SAVE_BOOT_INVALID;
            --c.sp; c.pc=0xe0d8; *cpu=c; *cycles=7; return THERON_SAVE_BOOT_PSG;
        }
        *cpu=c; *cycles=n; return r;
    }
    if(slot==0xff) {
        switch(c.pc) {
        case 0x4000:
            if(!theron_v1_scene_cold_bus_write(b,0x2000,0)) return THERON_SAVE_BOOT_INVALID;
            c.pc=0x4002; n=4; break;
        case 0x4002: *cycles=0; return THERON_SAVE_BOOT_TII;
        case 0x4009: c.a=8; nz(&c); c.pc=0x400b; n=2; break;
        case 0x400b:
            if(!theron_v1_scene_cold_bus_write(b,0x2700,c.a)) return THERON_SAVE_BOOT_INVALID;
            c.pc=0x400e; n=5; break;
        case 0x400e: c.a=0; c.pc=0x400f; n=2; break;
        case 0x400f: goto fade;
        default: return THERON_SAVE_BOOT_INVALID;
        }
    } else {
        switch(c.pc) {
        case 0x4000: c.a=9; nz(&c); c.pc=0x4002; n=2; break;
        case 0x4002:
            if(!theron_v1_scene_cold_bus_write(b,0x2700,c.a)) return THERON_SAVE_BOOT_INVALID;
            c.pc=0x4005; n=5; break;
        case 0x4005: c.a=slot; nz(&c); c.pc=0x4007; n=2; break;
        case 0x4007:
            if(!theron_v1_scene_cold_bus_write(b,0x2701,c.a)) return THERON_SAVE_BOOT_INVALID;
            c.pc=0x400a; n=5; break;
        case 0x400a: c.a=0; c.pc=0x400b; n=2; break;
        case 0x400b: goto fade;
        default: return THERON_SAVE_BOOT_INVALID;
        }
    }
    *cpu=c; *cycles=n; return r;
fade:
    {
        uint16_t raw=(uint16_t)(c.pc+2u);
        if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(raw>>8)))
            return THERON_SAVE_BOOT_INVALID;
        c.sp--;
        if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),(uint8_t)raw))
            return THERON_SAVE_BOOT_INVALID;
        c.sp--; c.pc=0xe02d; *cpu=c; *cycles=7;
        return THERON_SAVE_BOOT_FADE;
    }
}

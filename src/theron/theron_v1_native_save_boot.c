#include "theron_v1_native_save_boot.h"
#include "theron_v1_syscard_cd_context.h"
#include <string.h>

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
/* The recovery wrapper adds a real JSR frame between the loaded
 * entry and BM_READ. Check the original caller and its live descriptor. */
bool theron_v1_native_save_boot_bm_caller(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *cpu)
{
    if(!b || !b->bound || !cpu || (cpu->pc!=0xe04e && cpu->pc!=0xe054) || cpu->sp!=0xf9 ||
       (cpu->p&0x28u) || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 ||
       b->mpr[2]<0x68 || b->mpr[2]>0x87 || b->mpr[6]!=0x6d || b->mpr[7]!=0)
        return false;
    int slot=entry(b);
    if(slot==-2) return false;
    uint16_t base=slot==-1 ? 0x4019 : 0x4015;
    uint16_t wrapper=slot==-1 ? 0x40e1 : 0x40dd;
    uint16_t target=slot==-1 ? 0x4141 : 0x413d;
    bool deleting=cpu->pc==0xe054u;
    const uint8_t call[]={0x20,0x4e,0xe0,0xc9,0x00,0xf0,0x0d};
    const uint8_t cleanup[]={0xa9,slot==-1 ? 0xaa : 0xa6,0x85,0xf8,
        0xa9,0x41,0x85,0xf9,0x20,0x54,0xe0,0x38,0x60};
    const uint8_t wrap[]={0x20,(uint8_t)target,0x41,0xb0,0x01,0x60};
    if(!bytes(b,base+50u,(const uint8_t[]){0x20,(uint8_t)wrapper,0x40},3) ||
       !bytes(b,wrapper,wrap,sizeof wrap) || !bytes(b,target+32u,call,sizeof call) ||
       (deleting && !bytes(b,target+39u,cleanup,sizeof cleanup)))
        return false;
    const uint16_t raw[]={target+(deleting ? 49u : 34u),wrapper+2u,base+52u};
    for(unsigned i=0;i<3;i++) {
        uint8_t lo,hi;
        if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21fau+2u*i),&lo) ||
           !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x21fbu+2u*i),&hi) ||
           (uint16_t)(lo|((unsigned)hi<<8))!=raw[i]) return false;
    }
    uint8_t seed[35]={0xa9,0,0x85,0xf8,0xa9,0x41,0x85,0xf9,
        0xa9,0,0x85,0xfa,0xa9,0,0x85,0xfb,0xa9,0,0x85,0xfc,
        0xa9,1,0x85,0xfd,0xa9,0,0x85,0xfe,0xa9,0,0x85,0xff,
        0x20,0x4e,0xe0};
    for(unsigned region=0;region<2;region++) {
        seed[1]=slot==-1 ? 0xaa : 0xa6;
        seed[9]=(uint8_t)((region ? 0x13 : 0x52)+(slot==-1 ? 4 : 0));
        seed[13]=region ? 0x53 : 0x50;
        seed[17]=region ? 0x99 : 0x93;
        if(!bytes(b,target,seed,sizeof seed)) continue;
        for(unsigned i=0;i<8;i++) {
            uint8_t v,expected=deleting && i<2u ? (i ? 0x41u : cleanup[1]) : seed[4u*i+1u];
            if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x20f8u+i),&v) ||
               v!=expected) return false;
        }
        return true;
    }
    return false;
}
/* The native System Card service exposes the authenticated $FFF5
 * constant without requiring a BIOS image at runtime. */
static bool save_boot_system_bank(TheronV1SceneColdMappedBus *b,uint8_t *bank)
{
    if(!b || !bank) return false;
    if(b->storage.system_rom) {
        if(!theron_v1_scene_cold_bus_read(b,0xfff5,bank) || *bank!=0x80u)
            return false;
    } else *bank=0x80u;
    return true;
}
/* $FFF5 supplies the destination MPR bank. The transfer copies the
 * source's own entry bytes into that CD RAM bank, with region-independent
 * opcodes and a recovery-dependent length. */
bool theron_v1_native_save_boot_tii(TheronV1SceneColdMappedBus *b,
    const TheronV1ColdCpu *cpu,unsigned *length)
{
    uint8_t bank;
    if(!b || !b->bound || !cpu || !length || (cpu->p&0x28u) || cpu->sp!=0xffu ||
       b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]<0x68 ||
       b->mpr[2]>0x87 || b->mpr[6]!=0x6d || b->mpr[7]!=0 ||
       !save_boot_system_bank(b,&bank) || bank!=b->mpr[3] ||
       bank<0x68 || bank>0x87) return false;
    int slot=entry(b);
    if(slot==-2) return false;
    uint16_t base=slot==-1 ? 0x4019u : 0x4015u;
    const uint8_t code[]={0xad,0xf5,0xff,0x53,0x08,0x73,0x00,0x40,0x00,0x60,
                          slot==-1 ? 0xe1 : 0xdd,0x00};
    if(cpu->pc!=base+58u || !bytes(b,base+53u,code,sizeof code)) return false;
    *length=slot==-1 ? 0xe1u : 0xddu;
    return true;
}
/* The TII duplicates this entry into the bank selected by $FFF5. TAM
 * switches the executing page to the copy. Each subsequent TAM maps one
 * more consecutive CD RAM bank. */
bool theron_v1_native_save_boot_map(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool *done)
{
    uint8_t bank;
    if(!b || !b->bound || !cpu || !cycles || !done || (cpu->p&0x28u) ||
       cpu->sp!=0xff || b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[7]!=0 ||
       !save_boot_system_bank(b,&bank) || bank<0x68 || bank>0x83)
        return false;
    int slot=entry(b);
    if(slot==-2) return false;
    uint16_t base=slot==-1 ? 0x4019u : 0x4015u;
    static const uint8_t code[]={0x53,0x04,0x1a,0x53,0x08,0x1a,0x53,0x10,
        0x1a,0x53,0x20,0x1a,0x53,0x40,0x44,0x3d,0x80,0x12};
    if(!bytes(b,base+65u,code,sizeof code)) return false;
    unsigned off=(uint16_t)(cpu->pc-base);
    static const unsigned offsets[]={65,67,68,70,71,73,74,76,77};
    static const unsigned incs[]={0,0,1,1,2,2,3,3,4};
    unsigned i=0;
    while(i<sizeof offsets/sizeof offsets[0] && off!=offsets[i]) ++i;
    if(i==sizeof offsets/sizeof offsets[0] || cpu->a!=(uint8_t)(bank+incs[i]) ||
       b->mpr[2]<(i ? bank : 0x68) || b->mpr[2]>(i ? bank : 0x87) ||
       b->mpr[3]!=(uint8_t)(bank+(i>=3u)) ||
       (i>=5u && b->mpr[4]!=(uint8_t)(bank+2u)) ||
       (i>=7u && b->mpr[5]!=(uint8_t)(bank+3u)) || b->mpr[6]!=0x6d)
        return false;
    if(i==0) {
        /* Validate the actual destination before redirecting instruction fetch.
         * The bytes through the BSR and its fallthrough must match. */
        for(unsigned j=0;j<0x6bu;j++) {
            uint8_t src,dst;
            if(!theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4000u+j),&src) ||
               !theron_v1_scene_cold_bus_read(b,(uint16_t)(0x6000u+j),&dst) || src!=dst)
                return false;
        }
    }
    TheronV1ColdCpu c=*cpu;
    if(i&1u) { ++c.a; nz(&c); ++c.pc; *cycles=2; }
    else {
        unsigned page=i/2u+2u;
        b->mpr[page]=c.a; c.pc+=2; *cycles=5;
    }
    *done=i==8u; *cpu=c; return true;
}
/* The second descriptor is read into $3000 after the copied entry maps
 * four consecutive banks. The BSR and JSR frames remain on the live stack. */
bool theron_v1_native_save_boot_cd(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,bool *service)
{
    const uint8_t bank=0x80; /* System Card 3 $FFF5. */
    if(!b || !b->bound || !cpu || !cycles || !service || (cpu->p&0x28u) ||
       b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[7]!=0 ||
       bank>0x83 ||
       bank<0x68 || b->mpr[2]!=bank || b->mpr[3]!=bank+1u ||
       b->mpr[4]!=bank+2u || b->mpr[5]!=bank+3u || b->mpr[6]!=bank+4u)
        return false;
    int slot=entry(b);
    if(slot==-2) return false;
    uint16_t base=slot==-1 ? 0x4019u : 0x4015u;
    bool first=cpu->pc>=base+101u && cpu->pc<=base+137u;
    uint16_t loop=base+(first ? 101u : 142u);
    uint8_t bsr[]={0x44,0x3d,0x80,0x12};
    uint16_t table=(uint16_t)((slot==-1 ? 0x40dau : 0x40d6u)-(first ? 7u : 0u));
    uint8_t code[]={0x82,0xbd,(uint8_t)table,0x40,0x85,0xfc,0xe8,
        0xbd,(uint8_t)table,0x40,0x85,0xfe,0xe8,
        0xbd,(uint8_t)table,0x40,0x85,0xfd,0xe8,
        0xbd,(uint8_t)table,0x40,0x85,0xf8,0xa9,0,0x85,0xfa,
        0xa9,first ? 0x40 : 0x30,0x85,0xfb,0xa9,1,0x85,0xff,0x20,first ? 0x0f : 0x09,0xe0};
    if(!bytes(b,base+79u,bsr,sizeof bsr) || !bytes(b,loop,code,sizeof code))
        return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0;
    bool call=false;
    if(c.pc==base+79u) {
        if(c.sp!=0xff) return false;
        uint16_t raw=base+80u;
        if(!theron_v1_scene_cold_bus_write(b,0x21ff,(uint8_t)(raw>>8)) ||
           !theron_v1_scene_cold_bus_write(b,0x21fe,(uint8_t)raw)) return false;
        c.sp=0xfd; c.pc=loop; n=8;
    } else {
        static const unsigned offsets[]={0,1,4,6,7,10,12,13,16,18,19,22,24,26,28,30,32,34,36};
        unsigned off=(uint16_t)(c.pc-loop), i=0;
        while(i<sizeof offsets/sizeof offsets[0] && off!=offsets[i]) ++i;
        uint8_t lo,hi;
        if(i==sizeof offsets/sizeof offsets[0] || c.sp!=(first ? 0xff : 0xfd) ||
           (!first && (!theron_v1_scene_cold_bus_read(b,0x21fe,&lo) ||
           !theron_v1_scene_cold_bus_read(b,0x21ff,&hi) ||
           (uint16_t)(lo|((unsigned)hi<<8))!=base+80u))) return false;
        switch(off) {
        case 0: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags. */
        case 1: case 7: case 13: case 19:
            if(c.x>3 || !theron_v1_scene_cold_bus_read(b,(uint16_t)(table+c.x),&c.a))
                return false;
            nz(&c); c.pc+=3; n=5; break;
        case 4: case 10: case 16: case 22: case 26: case 30: case 34: {
            uint8_t zp=code[off+1u];
            if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2000u|zp),c.a))
                return false;
            c.pc+=2; n=4; break;
        }
        case 6: case 12: case 18:
            ++c.x;
            c.p=(uint8_t)((c.p&~0x82u)|(c.x&0x80u)|(c.x==0 ? 2u : 0u));
            ++c.pc; n=2; break;
        case 24: case 28: case 32:
            c.a=code[off+1u]; nz(&c); c.pc+=2; n=2; break;
        case 36: {
            uint16_t raw=loop+38u;
            if(!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c.sp),(uint8_t)(raw>>8)) ||
               !theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),(uint8_t)raw)) return false;
            c.sp-=2; c.pc=first ? 0xe00f : 0xe009; n=7; call=true; break;
        }
        default: return false;
        }
    }
    *cpu=c; *cycles=n; *service=call; return true;
}
bool theron_v1_native_save_boot_cd_return(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles,unsigned *next)
{
    if(!b || !cpu || !cycles || !next || (cpu->p&0x28u) ||
       b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]!=0x80 ||
       b->mpr[3]!=0x81 || b->mpr[4]!=0x82 || b->mpr[5]!=0x83 ||
       b->mpr[6]!=0x84 || b->mpr[7]!=0) return false;
    int slot=entry(b);
    if(slot==-2) return false;
    uint16_t base=slot==-1 ? 0x4019u : 0x4015u, loop=base+142u;
    const uint8_t suffix[]={0xc9,0x00,0xd0,0xd5,0x60};
    const uint8_t branch[]={0x44,0x3d,0x80,0x12};
    if(!bytes(b,loop+39u,suffix,sizeof suffix) ||
       !bytes(b,base+79u,branch,sizeof branch)) return false;
    TheronV1ColdCpu c=*cpu;
    unsigned n=0,result=0;
    if(c.pc==base+81u) {
        if(c.sp!=0xff) return false;
        c.pc=base+101u; n=4; result=2;
    } else {
        uint8_t lo,hi;
        if(c.sp!=0xfd || !theron_v1_scene_cold_bus_read(b,0x21fe,&lo) ||
           !theron_v1_scene_cold_bus_read(b,0x21ff,&hi) ||
           (uint16_t)(lo|((unsigned)hi<<8))!=base+80u) return false;
        if(c.pc==loop+39u) {
            if(!theron_v1_syscard_cd_save_boot_return(b,c.sp,c.pc)) return false;
            c.p=(uint8_t)((c.p&~0x83u)|1u|(c.a&0x80u)|(c.a==0 ? 2u : 0u));
            c.pc+=2; n=2;
        } else if(c.pc==loop+41u) {
            if(c.p&2u) { c.pc+=2; n=2; }
            else { c.pc=loop; n=4; result=1; }
        } else if(c.pc==loop+43u) {
            c.sp=0xff; c.pc=base+81u; n=7;
        } else return false;
    }
    *cpu=c; *cycles=n; *next=result; return true;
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

/* The loaded slot and recovery entries differ by four bytes. The entire
 * following sequence is common to both original programs. */
bool theron_v1_native_save_boot_post_step(TheronV1SceneColdMappedBus *b,
    TheronV1ColdCpu *cpu,unsigned *cycles)
{
    static const uint8_t code[]={
        0x78,0x64,0xf5,0x58,0x78,0xa5,0xf3,0x29,0x3f,0x85,0xf3,
        0x03,0x05,0x8d,0x02,0x00,0xa5,0xf4,0x8d,0x03,0x00,0x58,
        0x82,0xa0,0x02,0x9c,0x02,0x04,0x9c,0x03,0x04,
        0x9c,0x04,0x04,0x9c,0x05,0x04,0xca,0xd0,0xf7,0x88,0xd0,0xf4,
        0x20,0x5a,0xe0,0xe0,0x03,0x90,0x03
    };
    if(!b || !b->bound || !cpu || !cycles || (cpu->p&0x28u) ||
       b->mpr[0]!=0xff || b->mpr[1]!=0xf8 || b->mpr[2]<0x68 ||
       b->mpr[2]>0x87 || b->mpr[6]!=0x6d || b->mpr[7]!=0)
        return false;
    int slot=entry(b);
    if(slot==-2) return false;
    uint16_t base=slot==-1 ? 0x4019u : 0x4015u;
    const uint8_t next[]={0x20,slot==-1 ? 0xe1 : 0xdd,0x40};
    if(!bytes(b,base,code,sizeof code) || !bytes(b,base+50u,next,sizeof next))
        return false;
    if(b->storage.system_rom) {
        static const uint8_t vector[]={0x4c,0x2d,0xf0};
        static const uint8_t body[]={0xae,0xc2,0xfe,0xac,0xc3,0xfe,0x60};
        if(memcmp(b->storage.system_rom+0x5a,vector,sizeof vector) ||
           memcmp(b->storage.system_rom+0x102d,body,sizeof body) ||
           b->storage.system_rom[0x1ec2]!=3 || b->storage.system_rom[0x1ec3]!=0)
            return false;
    }
    TheronV1ColdCpu c=*cpu;
    unsigned off=(uint16_t)(c.pc-base),n=0;
    if(c.pc==0xe05a || c.pc==0xf02d || c.pc==0xf030 || c.pc==0xf033) {
        uint8_t lo,hi;
        if(c.sp!=0xfdu ||
           !theron_v1_scene_cold_bus_read(b,0x21fe,&lo) ||
           !theron_v1_scene_cold_bus_read(b,0x21ff,&hi) ||
           (uint16_t)(lo|((unsigned)hi<<8))!=base+45u) return false;
        switch(c.pc) {
        case 0xe05a: c.pc=0xf02d; n=4; break;
        case 0xf02d:
            c.x=3; c.p&=(uint8_t)~0x82u;
            c.pc=0xf030; n=5; break;
        case 0xf030:
            c.y=0; c.p=(uint8_t)((c.p&~0x82u)|2u); c.pc=0xf033; n=5; break;
        case 0xf033:
            c.sp=0xff; c.pc=base+46u; n=7; break;
        }
        *cpu=c; *cycles=n; return true;
    }
#define R(a,v) theron_v1_scene_cold_bus_read(b,(a),&(v))
#define W(a,v) theron_v1_scene_cold_bus_write(b,(a),(v))
    uint16_t target=slot==-1 ? 0x4141u : 0x413du;
    uint16_t wrapper=slot==-1 ? 0x40e1u : 0x40ddu;
    const uint8_t wrap_code[]={0x20,(uint8_t)target,0x41,0xb0,0x01,0x60};
    /* The failed read returns through BCS to the original menu
     * reinitialization. $E069 sets the VDC increment mode for A=$01. */
    if(c.pc==0xe069u || (c.pc>=0xe267u && c.pc<=0xe291u)) {
        uint8_t lo,hi,v;
        const uint8_t caller[]={0xa9,0x01,0x20,0x69,0xe0};
        const uint8_t vector[]={0x4c,0x67,0xe2};
        const uint8_t body[]={0x29,0x07,0x0a,0x0a,0x0a,0x0a,0xa8,
            0xa9,0x8f,0x80,0x05,0x29,0x8f,0xa8,0xa9,0x70,0x2d,0x42,
            0x22,0x8d,0x42,0x22,0x98,0x0d,0x42,0x22,0x8d,0x42,0x22,
            0xa9,0x09,0x85,0xf7,0x8d,0x00,0x00,0xad,0x42,0x22,
            0x8d,0x02,0x00,0x60};
        if(c.sp!=0xfbu || !bytes(b,wrapper+6u,caller,sizeof caller) ||
           !R(0x21fc,lo) || !R(0x21fd,hi) ||
           (uint16_t)(lo|((unsigned)hi<<8))!=wrapper+10u ||
           !R(0x21fe,lo) || !R(0x21ff,hi) ||
           (uint16_t)(lo|((unsigned)hi<<8))!=base+52u ||
           (b->storage.system_rom && (memcmp(b->storage.system_rom+0x69,vector,sizeof vector) ||
            memcmp(b->storage.system_rom+0x267,body,sizeof body)))) return false;
        switch(c.pc) {
        case 0xe069: c.pc=0xe267; n=4; break;
        case 0xe267: c.a&=7u; nz(&c); c.pc=0xe269; n=2; break;
        case 0xe269: case 0xe26a: case 0xe26b: case 0xe26c:
            c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1;
            nz(&c); ++c.pc; n=2; break;
        case 0xe26d: c.y=c.a; nz(&c); ++c.pc; n=2; break;
        case 0xe26e: c.a=0x8f; nz(&c); c.pc=0xe270; n=2; break;
        case 0xe270: c.pc=0xe277; n=4; break;
        case 0xe277: if(!R(0x2242,v)) return false;
            c.a&=v; nz(&c); c.pc=0xe27a; n=5; break;
        case 0xe27a: case 0xe281:
            if(!W(0x2242,c.a)) return false;
            c.pc=c.pc==0xe27a ? 0xe27d : 0xe284; n=5; break;
        case 0xe27d: c.a=c.y; nz(&c); ++c.pc; n=2; break;
        case 0xe27e: if(!R(0x2242,v)) return false;
            c.a|=v; nz(&c); c.pc=0xe281; n=5; break;
        case 0xe284: c.a=9; nz(&c); c.pc=0xe286; n=2; break;
        case 0xe286: if(!W(0x20f7,c.a)) return false; c.pc=0xe288; n=4; break;
        case 0xe288: if(!W(0,c.a)) return false; c.pc=0xe28b; n=6; break;
        case 0xe28b: if(!R(0x2242,c.a)) return false;
            nz(&c); c.pc=0xe28e; n=5; break;
        case 0xe28e: if(!W(2,c.a)) return false; c.pc=0xe291; n=6; break;
        case 0xe291: c.sp=0xfdu; c.pc=wrapper+11u; n=7; break;
        default: return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    if(c.pc>=wrapper && c.pc<=wrapper+10u) {
        uint8_t lo,hi;
        if(!bytes(b,wrapper,wrap_code,sizeof wrap_code)) return false;
        if(c.pc==wrapper+6u || c.pc==wrapper+8u) {
            const uint8_t mode[]={0xa9,0x01,0x20,0x69,0xe0};
            if(c.sp!=0xfdu || !bytes(b,wrapper+6u,mode,sizeof mode) ||
               !R(0x21fe,lo) || !R(0x21ff,hi) ||
               (uint16_t)(lo|((unsigned)hi<<8))!=base+52u) return false;
            if(c.pc==wrapper+6u) { c.a=1; nz(&c); c.pc+=2; n=2; }
            else {
                uint16_t raw=wrapper+10u;
                if(!W(0x21fd,(uint8_t)(raw>>8)) || !W(0x21fc,(uint8_t)raw)) return false;
                c.sp=0xfbu; c.pc=0xe069; n=7;
            }
        } else if(c.pc==wrapper) {
            if(c.sp!=0xfdu || !R(0x21fe,lo) || !R(0x21ff,hi) ||
               (uint16_t)(lo|((unsigned)hi<<8))!=base+52u) return false;
            uint16_t raw=wrapper+2u;
            if(!W(0x21fd,(uint8_t)(raw>>8)) || !W(0x21fc,(uint8_t)raw)) return false;
            c.sp=0xfbu; c.pc=target; n=7;
        } else {
            if(c.sp!=0xfdu || !R(0x21fe,lo) || !R(0x21ff,hi) ||
               (uint16_t)(lo|((unsigned)hi<<8))!=base+52u) return false;
            if(c.pc==wrapper+3u) {
                c.pc=(uint16_t)(wrapper+((c.p&1u)?6u:5u)); n=(c.p&1u)?4u:2u;
            } else if(c.pc==wrapper+5u) {
                c.sp=0xffu; c.pc=base+53u; n=7;
            } else return false;
        }
        *cpu=c; *cycles=n; return true;
    }
    if(c.pc>=target && c.pc<=target+55u) {
        uint8_t lo,hi;
        if(c.sp!=0xfbu || !R(0x21fc,lo) || !R(0x21fd,hi) ||
           (uint16_t)(lo|((unsigned)hi<<8))!=wrapper+2u ||
           !R(0x21fe,lo) || !R(0x21ff,hi) ||
           (uint16_t)(lo|((unsigned)hi<<8))!=base+52u) return false;
        if(c.pc>target+32u) {
            const uint8_t suffix[]={0xc9,0x00,0xf0,0x0d,0xa9,
                slot==-1 ? 0xaa : 0xa6,0x85,0xf8,0xa9,0x41,0x85,0xf9,
                0x20,0x54,0xe0,0x38,0x60,0x18,0x60};
            if(!bytes(b,target+35u,suffix,sizeof suffix)) return false;
            switch(c.pc-target) {
            case 35: c.p=(uint8_t)((c.p&~0x83u)|1u|(c.a&0x80u)|(c.a==0 ? 2u : 0u));
                c.pc+=2; n=2; break;
            case 37: c.pc=(uint16_t)(target+((c.p&2u)?52u:39u));
                n=(c.p&2u)?4u:2u; break;
            case 39: c.a=suffix[5]; nz(&c); c.pc+=2; n=2; break;
            case 41: if(!W(0x20f8,c.a)) return false; c.pc+=2; n=4; break;
            case 43: c.a=0x41; nz(&c); c.pc+=2; n=2; break;
            case 45: if(!W(0x20f9,c.a)) return false; c.pc+=2; n=4; break;
            case 47: {
                uint16_t raw=target+49u;
                if(!W(0x21fb,(uint8_t)(raw>>8)) || !W(0x21fa,(uint8_t)raw)) return false;
                c.sp=0xf9u; c.pc=0xe054u; n=7; break;
            }
            case 50: c.p|=1u; ++c.pc; n=2; break;
            case 51: c.sp=0xfdu; c.pc=wrapper+3u; n=7; break;
            case 52: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
            case 53: c.sp=0xfdu; c.pc=wrapper+3u; n=7; break;
            default: return false;
            }
            *cpu=c; *cycles=n; return true;
        }
        uint8_t seed[35]={0xa9,0,0x85,0xf8,0xa9,0x41,0x85,0xf9,
            0xa9,0,0x85,0xfa,0xa9,0,0x85,0xfb,0xa9,0,0x85,0xfc,
            0xa9,1,0x85,0xfd,0xa9,0,0x85,0xfe,0xa9,0,0x85,0xff,
            0x20,0x4e,0xe0};
        bool valid=false;
        for(unsigned region=0;region<2;region++) {
            seed[1]=slot==-1 ? 0xaa : 0xa6;
            seed[9]=(uint8_t)((region ? 0x13 : 0x52)+(slot==-1 ? 4 : 0));
            seed[13]=region ? 0x53 : 0x50;
            seed[17]=region ? 0x99 : 0x93;
            if(bytes(b,target,seed,sizeof seed)) { valid=true; break; }
        }
        if(!valid) return false;
        unsigned d=c.pc-target;
        if(d<32u && d%4u==0u) {
            c.a=seed[d+1u]; nz(&c); c.pc+=2; n=2;
        } else if(d<32u && d%4u==2u) {
            if(!W((uint16_t)(0x20f8u+d/4u),c.a)) return false;
            c.pc+=2; n=4;
        } else if(d==32u) {
            uint16_t raw=target+34u;
            if(!W(0x21fb,(uint8_t)(raw>>8)) || !W(0x21fa,(uint8_t)raw)) return false;
            c.sp=0xf9u; c.pc=0xe04e; n=7;
        } else return false;
        *cpu=c; *cycles=n; return true;
    }
    if(off==53u || off==56u) {
        const uint8_t tail[]={0xad,0xf5,0xff,0x53,0x08,0x73,0x00,0x40,0x00,0x60,
            slot==-1 ? 0xe1 : 0xdd,0x00};
        if(c.sp!=0xffu || !bytes(b,base+53u,tail,sizeof tail)) return false;
        if(off==53u) {
            if(!save_boot_system_bank(b,&c.a)) return false;
            nz(&c); c.pc+=3; n=5;
        } else {
            b->mpr[3]=c.a; c.pc+=2; n=5;
        }
        *cpu=c; *cycles=n; return true;
    }
    switch(off) {
    case 0: case 4: c.p|=4u; ++c.pc; n=2; break;
    case 1: if(!W(0x20f5,0)) return false; c.pc+=2; n=4; break;
    case 3: case 21: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
    case 5: case 16:
        if(!R(off==5 ? 0x20f3 : 0x20f4,c.a)) return false;
        nz(&c); c.pc+=2; n=4; break;
    case 7: c.a&=0x3fu; nz(&c); c.pc+=2; n=2; break;
    case 9: if(!W(0x20f3,c.a)) return false; c.pc+=2; n=4; break;
    case 11: if(!W(0,5)) return false; c.pc+=2; n=4; break;
    case 13: case 18:
        if(!W(off==13 ? 2 : 3,c.a)) return false;
        c.pc+=3; n=6; break;
    case 22: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags. */
    case 23: c.y=2; c.p&=(uint8_t)~0x82u;
        c.pc+=2; n=2; break;
    case 25: case 28: case 31: case 34:
        if(!W((uint16_t)(0x0402u+(off-25u)/3u),0)) return false;
        c.pc+=3; n=6; break;
    case 37:
        --c.x; c.p=(uint8_t)((c.p&~0x82u)|(c.x&0x80u)|(c.x==0 ? 2u : 0u));
        ++c.pc; n=2; break;
    case 38: case 41:
        if(!(c.p&2u)) { c.pc=(uint16_t)(c.pc+2u+(off==38 ? -9 : -12)); n=4; }
        else { c.pc+=2; n=2; }
        break;
    case 40:
        --c.y; c.p=(uint8_t)((c.p&~0x82u)|(c.y&0x80u)|(c.y==0 ? 2u : 0u));
        ++c.pc; n=2; break;
    case 43: {
        if(c.sp!=0xffu) return false;
        uint16_t raw=base+45u;
        if(!W(0x21ff,(uint8_t)(raw>>8)) || !W(0x21fe,(uint8_t)raw)) return false;
        c.sp=0xfdu; c.pc=0xe05a; n=7; break;
    }
    case 46:
        c.p=(uint8_t)((c.p&~0x83u)|(c.x>=3u ? 1u : 0u)|
            (((uint8_t)(c.x-3u))&0x80u)|(c.x==3u ? 2u : 0u));
        c.pc+=2; n=2; break;
    case 48:
        if(!(c.p&1u)) { c.pc+=5; n=4; } else { c.pc+=2; n=2; }
        break;
    case 50: {
        if(c.sp!=0xffu) return false;
        uint16_t raw=base+52u;
        if(!W(0x21ff,(uint8_t)(raw>>8)) || !W(0x21fe,(uint8_t)raw)) return false;
        c.sp=0xfdu; c.pc=wrapper; n=7; break;
    }
    default: return false; /* The alternate branch has a separate owner. */
    }
#undef R
#undef W
    *cpu=c; *cycles=n; return true;
}

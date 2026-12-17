#include "theron_v1_native_power_machine.h"
#include "theron_v1_host_physical_pad.h"
#include "theron_v1_host_pad_adapter.h"
#include "theron_v1_syscard_cd_init.h"
#include "theron_v1_syscard_cd_read_prefix.h"
#include "theron_v1_syscard_cd_hw_prefix.h"
#include "theron_v1_syscard_cd_select.h"
#include "theron_v1_syscard_cd_handshake.h"
#include "theron_v1_syscard_cd_input.h"
#include "theron_v1_syscard_cd_finish.h"
#include "theron_v1_syscard_cd_recovery.h"
#include "theron_v1_syscard_cd_command.h"


enum { POWER_RESET, POWER_IRQ1, POWER_TIMER, POWER_CD, POWER_RESTORE, POWER_BOOT_CD, POWER_BOOT_CHECK, POWER_BOOT_GAMECHECK };

/* Run the same source-checked CD_READ instruction owners used by the
 * loaded stage. The cold selector supplies its own live caller frame. */
static bool cold_cd_step(TheronV1NativePowerMachine *m,unsigned *cycles)
{
    TheronV1NativePowerOn *o=m->owner;
    TheronV1ColdCpu *c=&o->cpu;
    for (;;) {
        switch (m->cold_cd_phase) {
        case 0:
            if (c->pc==0xec05u) { m->cold_cd_phase=10; continue; }
            /* fall through */
        case 1: {
            TheronV1CdCommandResult r=theron_v1_syscard_cd_command_step(&o->bus,c,cycles);
            if (r==THERON_CD_COMMAND_READY) { m->cold_cd_phase=2; continue; }
            if (r!=THERON_CD_COMMAND_STEP) return false;
            m->cold_cd_phase=1; return true;
        }
        case 2: {
            TheronV1CdReadPrefixResult r=theron_v1_syscard_cd_read_prefix_step(&o->bus,c,cycles);
            if (r==THERON_CD_READ_PREFIX_HARDWARE) { m->cold_cd_phase=3; continue; }
            return r==THERON_CD_READ_PREFIX_STEP;
        }
        case 3: {
            TheronV1CdHwPrefixResult r=theron_v1_syscard_cd_hw_prefix_step(&o->bus,c,cycles);
            if (r==THERON_CD_HW_PREFIX_BOUNDARY) { m->cold_cd_phase=4; continue; }
            return r==THERON_CD_HW_PREFIX_STEP;
        }
        case 4: {
            TheronV1CdSelectResult r=theron_v1_syscard_cd_select_step(&o->bus,c,cycles);
            if (r==THERON_CD_SELECT_BOUNDARY) {
                m->cold_cd_phase=c->pc==0xe908u ? 3 : 5; continue;
            }
            return r==THERON_CD_SELECT_STEP;
        }
        case 5: {
            TheronV1CdHandshakeResult r=theron_v1_syscard_cd_handshake_step(&o->bus,c,cycles);
            if (r==THERON_CD_HANDSHAKE_BOUNDARY) {
                m->cold_cd_phase=c->pc==0xec51u ? 6 : 4; continue;
            }
            return r==THERON_CD_HANDSHAKE_STEP;
        }
        case 6: {
            TheronV1CdInputResult r=theron_v1_syscard_cd_input_step(&o->bus,c,cycles);
            if (r==THERON_CD_INPUT_BOUNDARY) { m->cold_cd_phase=7; continue; }
            return r==THERON_CD_INPUT_STEP;
        }
        case 7: {
            TheronV1CdFinishResult r=theron_v1_syscard_cd_finish_step(&o->bus,c,cycles);
            if (r==THERON_CD_FINISH_BOUNDARY) { m->cold_cd_phase=9; continue; }
            if (r==THERON_CD_FINISH_RETURN) m->cold_cd_phase=8;
            return r==THERON_CD_FINISH_STEP || r==THERON_CD_FINISH_RETURN;
        }
        case 8:
            if (c->pc==0x2ccau) {
                m->phase=POWER_BOOT_GAMECHECK; m->cold_cd_phase=0; *cycles=0; return true;
            }
            if (c->pc!=0xe1a4u) return false;
            if (!theron_v1_cd_media_read_sector(o->line.cd->media,0,m->boot_sector)) return false;
            m->boot_sector_ready=true;
            m->phase=POWER_BOOT_CHECK; m->cold_cd_phase=0; *cycles=0; return true;
        case 9: {
            TheronV1CdRecoveryResult r=theron_v1_syscard_cd_recovery_step(&o->bus,c,cycles);
            if (r==THERON_CD_RECOVERY_RESUME) { m->cold_cd_phase=7; continue; }
            if (r==THERON_CD_RECOVERY_BOUNDARY && c->pc==0xec0bu) {
                m->cold_cd_phase=10; continue;
            }
            return r==THERON_CD_RECOVERY_STEP;
        }
        case 10: {
            TheronV1CdInitResult r=theron_v1_syscard_cd_init_step(&o->bus,c,cycles);
            if (r==THERON_CD_INIT_READY) { m->cold_cd_phase=1; continue; }
            return r==THERON_CD_INIT_STEP;
        }
        default: return false;
        }
    }
}

/* $E1A4 compares the first $04D5 bytes of the freshly read sector
 * against System Card bank $1F:$DAE1. For the authenticated Track 02
 * identities, those reference bytes equal sector zero of the disc. Use
 * that immutable media projection without requiring firmware at runtime.
 * The following $004A bytes are checked against zero by the source itself. */
static bool boot_read(TheronV1NativePowerOn *o,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(&o->bus,a,v); }
static bool boot_write(TheronV1NativePowerOn *o,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(&o->bus,a,v); }
static void boot_nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static bool boot_pointer(TheronV1NativePowerOn *o,uint8_t zp,uint16_t *value)
{
    uint8_t lo,hi;
    if (!boot_read(o,0x2000u|zp,&lo) || !boot_read(o,0x2000u|(uint8_t)(zp+1u),&hi))
        return false;
    *value=(uint16_t)(lo|((uint16_t)hi<<8)); return true;
}
static bool boot_check_step(TheronV1NativePowerMachine *m,unsigned *cycles)
{
    TheronV1NativePowerOn *o=m->owner;
    TheronV1ColdCpu c=o->cpu;
    uint8_t v,z=0;
    uint16_t a,ref;
    unsigned n=0;
    if (o->bus.mpr[1]!=0xf8u || o->bus.mpr[7]!=0) return false;
    switch (c.pc) {
    case 0xe1a4: case 0xe1ac: case 0xe1b0: case 0xe1b4:
    case 0xe1b8: case 0xe1bc: case 0xe1e0: case 0xe1e4:
        c.a=c.pc==0xe1a4 ? 0x1f : c.pc==0xe1ac ? 0x28 :
            c.pc==0xe1b0 ? 0xe1 : c.pc==0xe1b4 ? 0xda :
            c.pc==0xe1b8 ? 0xd5 : c.pc==0xe1bc ? 4 :
            c.pc==0xe1e0 ? 0x4a : 0;
        boot_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xe1a6:
        if (!theron_v1_scene_cold_bus_set_mpr(&o->bus,6,c.a)) return false;
        c.pc+=2; n=5; break;
    case 0xe1a8: c.a=0; boot_nz(&c,0); c.pc+=2; n=2; break;
    case 0xe1aa: case 0xe1ae: case 0xe1b2: case 0xe1b6:
    case 0xe1ba: case 0xe1be: case 0xe1e2: case 0xe1e6:
        z=c.pc==0xe1aa ? 0xec : c.pc==0xe1ae ? 0xed :
            c.pc==0xe1b2 ? 0xee : c.pc==0xe1b6 ? 0xef :
            c.pc==0xe1be || c.pc==0xe1e6 ? 0xfd : 0xfc;
        if (!boot_write(o,0x2000u|z,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xe1c0: case 0xe1e8:
        if (!boot_pointer(o,0xec,&a) || !boot_read(o,a,&c.a)) return false;
        boot_nz(&c,c.a); c.pc+=2; n=7; break;
    case 0xe1c2:
        if (!m->boot_sector_ready || !boot_pointer(o,0xee,&ref) ||
            ref<0xdae1u || ref>=0xdfb6u || o->bus.mpr[6]!=0x1fu) return false;
        v=m->boot_sector[ref-0xdae1u];
        c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u));
        boot_nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=7; break;
    case 0xe209: case 0x2b26: return false;
    default: break;
    }
    if (!n) {
        switch (c.pc) {
        case 0xe1c4: case 0xe1ea:
            if (c.p&2u) { c.pc+=2; n=2; }
            else { c.pc=0xe209; n=4; } break;
        case 0xe1c6: case 0xe1ca: case 0xe1cc: case 0xe1d0:
        case 0xe1ec: case 0xe1f0: case 0xe1f2: case 0xe1f6:
        case 0xe1d8: case 0xe1d6: case 0xe1fc: case 0xe1fe:
            z=c.pc==0xe1c6 || c.pc==0xe1ec ? 0xec :
                c.pc==0xe1ca || c.pc==0xe1f0 ? 0xed :
                c.pc==0xe1cc || c.pc==0xe1f2 ? 0xee :
                c.pc==0xe1d0 || c.pc==0xe1f6 ? 0xef :
                c.pc==0xe1d6 || c.pc==0xe1fc ? 0xfd : 0xfc;
            if (!boot_read(o,0x2000u|z,&v)) return false;
            v=(uint8_t)(v+((c.pc==0xe1d8 || c.pc==0xe1d6 || c.pc==0xe1d4 ||
                c.pc==0xe1fe || c.pc==0xe1fc || c.pc==0xe1fa) ? -1 : 1));
            if (!boot_write(o,0x2000u|z,v)) return false;
            boot_nz(&c,v); c.pc+=2; n=6; break;
        case 0xe1c8: case 0xe1ce: case 0xe1d4:
        case 0xe1ee: case 0xe1f4: case 0xe1fa:
            if (!(c.p&2u)) { c.pc+=4; n=4; } else { c.pc+=2; n=2; } break;
        case 0xe1d2: case 0xe1f8: case 0xe1da: case 0xe200:
            if (!boot_read(o,0x20fc,&c.a)) return false;
            boot_nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xe1dc: case 0xe202:
            if (!boot_read(o,0x20fd,&v)) return false;
            c.a|=v; boot_nz(&c,c.a); c.pc+=2; n=4; break;
        case 0xe1de: case 0xe204:
            if (c.p&2u) { c.pc+=2; n=2; }
            else { c.pc=c.pc==0xe1de ? 0xe1c0 : 0xe1e8; n=4; } break;
        case 0xe206:
            if (!boot_write(o,0x2100u|c.sp,0xe2)) return false;
            c.sp--;
            if (!boot_write(o,0x2100u|c.sp,0x08)) return false;
            c.sp--; c.pc=0x2b26; n=7; break;
        default: return false;
        }
    }
    o->cpu=c; *cycles=n; return true;
}

/* $2B26 is entered from the verified first-sector code. The comparison
 * against bank $1F:$DFB6 uses its authenticated sector-one projection.
 * The source's remaining instructions operate on the live mapped bus. */
static bool boot_gamecheck_step(TheronV1NativePowerMachine *m,unsigned *cycles)
{
    TheronV1NativePowerOn *o=m->owner;
    TheronV1ColdCpu c=o->cpu;
    uint8_t v,z=0;
    uint16_t a,ref;
    unsigned n=0;
    if (o->bus.mpr[1]!=0xf8u ||
        (c.pc<=0x2b42u && o->bus.mpr[6]!=0x1fu) || o->bus.mpr[7]!=0)
        return false;
    switch (c.pc) {
    case 0x2b26: c.y=0; c.pc++; n=2; break; /* CLY leaves flags intact. */
    case 0x2b27: c.x=0x4a; boot_nz(&c,c.x); c.pc+=2; n=2; break;
    case 0x2b29: case 0x2b2d: case 0x2b31: case 0x2b35:
        c.a=c.pc==0x2b29 ? 0x20 : c.pc==0x2b2d ? 0x30 :
            c.pc==0x2b31 ? 0xb6 : 0xdf;
        boot_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x2b2b: case 0x2b2f: case 0x2b33: case 0x2b37:
        z=c.pc==0x2b2b ? 0xfa : c.pc==0x2b2f ? 0xfb :
            c.pc==0x2b33 ? 0xfc : 0xfd;
        if (!boot_write(o,0x2000u|z,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x2b39:
        if (!boot_pointer(o,0xfa,&a) || !boot_read(o,(uint16_t)(a+c.y),&c.a))
            return false;
        boot_nz(&c,c.a); c.pc+=2; n=7; break;
    case 0x2b3b:
        if (!m->boot_sector_ready || !boot_pointer(o,0xfc,&ref)) return false;
        a=(uint16_t)(ref+c.y);
        if (a<0xdfb6u || a>=0xe000u) return false;
        v=m->boot_sector[0x20u+(a-0xdfb6u)];
        c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u));
        boot_nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=7; break;
    case 0x2b3d:
        if (c.p&2u) { c.pc=0x2b40; n=4; }
        else { c.pc=0x2b3f; n=2; } break;
    case 0x2b3f: {
        uint8_t lo,hi;
        if (!boot_read(o,0x2100u|++c.sp,&lo) || !boot_read(o,0x2100u|++c.sp,&hi))
            return false;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); n=7; break;
    }
    case 0x2b40: ++c.y; boot_nz(&c,c.y); c.pc++; n=2; break;
    case 0x2b41: --c.x; boot_nz(&c,c.x); c.pc++; n=2; break;
    case 0x2b42:
        if (c.p&2u) { c.pc=0x2b44; n=2; }
        else { c.pc=0x2b39; n=4; } break;
    case 0x2b44:
        if (!boot_read(o,0x300d,&c.a)) return false;
        boot_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x2b47:
        if (c.p&2u) { c.pc=0x2b49; n=2; }
        else { c.pc=0x2b4b; n=4; } break;
    case 0x2b49: c.a=0x60; boot_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x2b4b:
        if (!boot_write(o,0x2000,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x2b4d:
        if (!boot_read(o,0x2000,&v)) return false;
        if (v&1u) { c.pc=0x2b52; n=8; }
        else { c.pc=0x2b50; n=6; } break;
    case 0x2b50: c.pc=0x2bc8; n=4; break;
    case 0x2bc8: c.pc=0x2bfc; n=4; break;
    case 0x2bfc: case 0x2c43: case 0x2c46: {
        if (!boot_read(o,0x2000,&v)) return false;
        bool branch=c.pc==0x2bfc ? !(v&2u) :
            c.pc==0x2c43 ? (v&0x20u)!=0 : !(v&1u);
        uint16_t target=c.pc==0x2bfc ? 0x2c43 :
            c.pc==0x2c43 ? 0x2c4c : 0x2c4c;
        c.pc=branch ? target : (uint16_t)(c.pc+3u);
        n=branch ? 8 : 6; break;
    }
    case 0x2c4c: c.a=0xff; boot_nz(&c,c.a); c.pc=0x2c4e; n=2; break;
    case 0x2c4e: case 0x2c52: case 0x2c5b: case 0x2c64:
    case 0x2c6d: case 0x2c76: case 0x2c7f: {
        unsigned page=c.pc==0x2c4e ? 0 : c.pc==0x2c52 ? 1 :
            c.pc==0x2c5b ? 2 : c.pc==0x2c64 ? 3 :
            c.pc==0x2c6d ? 4 : c.pc==0x2c76 ? 5 : 6;
        if (!theron_v1_scene_cold_bus_set_mpr(&o->bus,page,c.a)) return false;
        c.pc+=2; n=5; break;
    }
    case 0x2c50: c.a=0xf8; boot_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x2c54: case 0x2c5d: case 0x2c66: case 0x2c6f: case 0x2c78:
        a=(uint16_t)(0x3008u+(c.pc==0x2c54 ? 0u : c.pc==0x2c5d ? 1u :
            c.pc==0x2c66 ? 2u : c.pc==0x2c6f ? 3u : 4u));
        if (!boot_read(o,a,&c.a)) return false;
        boot_nz(&c,c.a); c.pc+=3; n=5; break;
    case 0x2c57: case 0x2c60: case 0x2c69: case 0x2c72: case 0x2c7b:
        c.p&=(uint8_t)~1u; c.pc++; n=2; break;
    case 0x2c58: case 0x2c61: case 0x2c6a: case 0x2c73: case 0x2c7c: {
        /* $FFF5 in System Card bank zero is $80. This is the CD RAM
         * bank base; the offline verifier checks the source byte. */
        const unsigned bank_base=0x80u;
        if (c.p&8u) return false;
        unsigned sum=(unsigned)c.a+bank_base+(c.p&1u);
        uint8_t before=c.a;
        c.a=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
            ((~(before^bank_base)&(before^c.a)&0x80u) ? 0x40u : 0u));
        boot_nz(&c,c.a); c.pc+=3; n=5; break;
    }
    case 0x2c81:
        /* TII $3000,$2001,$0008 is a single interrupt-atomic instruction. */
        for (unsigned j=0;j<8;j++) {
            if (!boot_read(o,(uint16_t)(0x3000u+j),&v) ||
                !boot_write(o,(uint16_t)(0x2001u+j),v)) return false;
        }
        c.pc+=7; n=65; break;
    case 0x2c88:
        if (!boot_read(o,0x2004,&c.a)) return false;
        boot_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x2c8a:
        c.pc=(c.p&2u) ? 0x2c8c : 0x2c9b;
        n=(c.p&2u) ? 2 : 4; break;
    case 0x2c9b: case 0x2cc0: {
        uint16_t src=c.pc==0x2c9b ? 0x2001u : 0x2005u;
        uint16_t dst=c.pc==0x2c9b ? 0x20fcu : 0x20fau;
        unsigned count=c.pc==0x2c9b ? 3u : 2u;
        for (unsigned j=0;j<count;j++) {
            if (!boot_read(o,(uint16_t)(src+j),&v) ||
                !boot_write(o,(uint16_t)(dst+j),v)) return false;
        }
        c.pc+=7; n=17+6*count; break;
    }
    case 0x2ca2: case 0x2cac: case 0x2cb0:
        c.a=c.pc==0x2ca2 ? 1 : c.pc==0x2cac ? 0xff : 0x2f;
        boot_nz(&c,c.a); c.pc+=2; n=2; break;
    case 0x2ca4: case 0x2ca8: case 0x2caa:
        z=c.pc==0x2ca4 ? 0xff : c.pc==0x2ca8 ? 0xf8 : 0xf9;
        if (!boot_write(o,0x2000u|z,c.pc==0x2caa ? 0 : c.a)) return false;
        c.pc+=2; n=4; break;
    case 0x2ca6:
        if (!boot_read(o,0x2004,&c.a)) return false;
        boot_nz(&c,c.a); c.pc+=2; n=4; break;
    case 0x2cae:
        if (!boot_read(o,0x2005,&v)) return false;
        c.p=(uint8_t)((c.p&~1u)|(c.a>=v ? 1u : 0u));
        boot_nz(&c,(uint8_t)(c.a-v)); c.pc+=2; n=4; break;
    case 0x2cb2: {
        if (!boot_read(o,0x2006,&v) || (c.p&8u)) return false;
        uint8_t before=c.a;
        unsigned diff=(unsigned)c.a-v-((c.p&1u) ? 0u : 1u);
        c.a=(uint8_t)diff;
        c.p=(uint8_t)((c.p&~0x41u)|(diff<=255u ? 1u : 0u)|
            (((before^c.a)&(before^v)&0x80u) ? 0x40u : 0u));
        boot_nz(&c,c.a); c.pc+=2; n=4; break;
    }
    case 0x2cb4:
        c.pc=(c.p&1u) ? 0x2cb6 : 0x2cc0;
        n=(c.p&1u) ? 2 : 4; break;
    case 0x2cc7:
        if (!boot_write(o,0x2100u|c.sp,0x2c)) return false;
        c.sp--;
        if (!boot_write(o,0x2100u|c.sp,0xc9)) return false;
        c.sp--; c.pc=0xe009; n=7; break;
    case 0xe009: c.pc=0xec05; n=4; break; /* System Card CD_READ entry. */
    case 0x2cca: {
        uint8_t before=c.a;
        c.p=(uint8_t)((c.p&~1u)|1u);
        boot_nz(&c,before); c.pc+=2; n=2; break;
    }
    case 0x2ccc:
        c.pc=(c.p&2u) ? 0x2cce : 0x2cd4;
        n=(c.p&2u) ? 2 : 4; break;
    case 0x2cce: c.x=0xff; boot_nz(&c,c.x); c.pc+=2; n=2; break;
    case 0x2cd0: c.sp=c.x; c.pc++; n=2; break;
    case 0x2cd1: {
        uint8_t lo,hi;
        if (!boot_read(o,0x2007,&lo) || !boot_read(o,0x2008,&hi)) return false;
        c.pc=(uint16_t)(lo|((uint16_t)hi<<8)); n=7; break;
    }
    case 0x4000:
        /* Verify the live loaded STZ $00 before entering the game. */
        if (!boot_read(o,0x4000,&v) || v!=0x64 ||
            !boot_read(o,0x4001,&v) || v!=0 ||
            !boot_write(o,0x2000,0)) return false;
        c.pc+=2; n=4; break;
    default: return false;
    }
    o->cpu=c; *cycles=n; return true;
}

bool theron_v1_native_power_machine_bind(TheronV1NativePowerMachine *m,
    TheronV1NativePowerOn *owner)
{
    if (!m || !owner || !owner->bound || owner->handed_off ||
        owner->reset.faulted) return false;
    *m=(TheronV1NativePowerMachine){.owner=owner,.bound=true};
    return true;
}

bool theron_v1_native_power_machine_enable_direct_start(TheronV1NativePowerMachine *m)
{
    if (!m || !m->bound || !m->owner || m->owner->cpu.pc!=0xe0f3u ||
        m->sample_due || m->direct_start) return false;
    m->direct_start=true;
    return true;
}

bool theron_v1_native_power_machine_next_frame(TheronV1NativePowerMachine *m)
{
    return m && m->bound && m->owner && !m->owner->handed_off && !m->boundary && !m->owner->scanout.active &&
        theron_v1_native_reset_timed_next_frame(&m->owner->reset);
}

TheronV1PowerMachineResult theron_v1_native_power_machine_step(
    TheronV1NativePowerMachine *m,uint64_t budget)
{
    if (!m || !m->bound || !m->owner || !m->owner->bound || m->owner->handed_off)
        return THERON_POWER_MACHINE_INVALID;
    if (m->boundary) return THERON_POWER_MACHINE_BOUNDARY;
    TheronV1NativePowerOn *o=m->owner;
    if (o->line.between_frames) return THERON_POWER_MACHINE_FRAME;
    /* $C8C4 is the firmware title poll after the splash. $E118 is
     * reached after the physical Run edge has been accepted. */
    if (m->direct_start && !o->reset.pending_master && !m->splash_remaining &&
        !m->splash_phase && m->phase==POWER_RESET) {
        if (!m->direct_start_phase && o->cpu.pc==0xc8c4u) {
            uint8_t held=(uint8_t)(o->pad.held|THERON_PAD_RUN);
            if (!theron_v1_host_physical_pad_publish(&o->pad,held,true))
                return THERON_POWER_MACHINE_FAILED;
            m->direct_start_phase=1;
        } else if (m->direct_start_phase==1 && o->cpu.pc==0xe118u) {
            uint8_t held=(uint8_t)(o->pad.held&~THERON_PAD_RUN);
            if (!theron_v1_host_physical_pad_publish(&o->pad,held,true))
                return THERON_POWER_MACHINE_FAILED;
            m->direct_start_phase=2;
        }
    }

    if (m->phase==POWER_IRQ1) {
        int r=theron_v1_native_reset_irq1_step(o,&m->irq,budget);
        if (r<0) return THERON_POWER_MACHINE_FAILED;
        if (!r) return o->line.between_frames ? THERON_POWER_MACHINE_FRAME : THERON_POWER_MACHINE_STEP;
        if (o->cpu.pc!=0xe8e2u || m->irq.dispatched) {
            m->boundary=true; return THERON_POWER_MACHINE_BOUNDARY;
        }
        m->phase=POWER_RESTORE;
    }
    if (m->phase==POWER_TIMER || m->phase==POWER_CD) {
        if (m->irq.remaining_master) {
            uint64_t used=0;
            TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
                &o->audio,m->irq.remaining_master,budget,&used);
            if (used>m->irq.remaining_master) return THERON_POWER_MACHINE_FAILED;
            m->irq.remaining_master-=used;
            if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_POWER_MACHINE_FRAME;
            if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) return THERON_POWER_MACHINE_FAILED;
            return THERON_POWER_MACHINE_STEP;
        }
        if (o->cpu.pc==(m->phase==POWER_TIMER ? 0xe6cbu : 0xe73eu)) m->phase=POWER_RESTORE;
        else {
            if (m->phase==POWER_CD && !m->restore_remaining) {
                TheronV1CpuIrqSample nested;
                if (!theron_v1_native_power_on_irq_sample(o,m->previous_p,&nested))
                    return THERON_POWER_MACHINE_FAILED;
                uint16_t vector=theron_v1_cpu_irq_vector(nested);
                if (vector) {
                    if (m->irq_depth>=4 || (vector!=0xfff8u && vector!=0xfffau && vector!=0xfff6u)) {
                        m->boundary=true; return THERON_POWER_MACHINE_BOUNDARY;
                    }
                    unsigned d=m->irq_depth++;
                    m->irq_parent[d].phase=m->interrupted_phase;
                    m->irq_parent[d].pc=o->reset.reset.irq_pc;
                    m->irq_parent[d].vector=m->vector;
                    m->irq_parent[d].shadow=m->splash_irq_shadow;
                    o->reset.reset.irq_pc=o->cpu.pc;
                    m->irq=(TheronV1NativeResetIrqEntry){0};
                    if (!theron_v1_native_reset_irq_enter(o,nested,&m->irq,budget))
                        return THERON_POWER_MACHINE_FAILED;
                    m->interrupted_phase=POWER_CD;
                    m->vector=vector;
                    m->splash_irq_shadow=false;
                    m->phase=vector==0xfffau ? POWER_TIMER :
                        vector==0xfff6u ? POWER_CD : POWER_IRQ1;
                    m->previous_p=o->cpu.p;
                    return o->line.between_frames ? THERON_POWER_MACHINE_FRAME : THERON_POWER_MACHINE_STEP;
                }
            }
            uint8_t prior_p=m->previous_p;
            if (!m->restore_remaining) m->previous_p=o->cpu.p;
            TheronV1PowerTimerResult r=m->phase==POWER_TIMER ?
                theron_v1_native_power_on_timer_irq_step(o,&m->restore_remaining,budget) :
                theron_v1_native_reset_irq2_cd_step(o,&m->restore_remaining,budget,prior_p);
            if (r==THERON_POWER_TIMER_FRAME) return THERON_POWER_MACHINE_FRAME;
            if (r==THERON_POWER_TIMER_STEP) return THERON_POWER_MACHINE_STEP;
            if (r==THERON_POWER_TIMER_BOUNDARY) {
                m->boundary=true; return THERON_POWER_MACHINE_BOUNDARY;
            }
            return THERON_POWER_MACHINE_FAILED;
        }
    }
    if (m->phase==POWER_RESTORE) {
        TheronV1PowerRestoreResult r=theron_v1_native_power_on_irq_restore(
            o,&m->restore_remaining,budget);
        if (r==THERON_POWER_RESTORE_FRAME) return THERON_POWER_MACHINE_FRAME;
        if (r==THERON_POWER_RESTORE_STEP) return THERON_POWER_MACHINE_STEP;
        if (r!=THERON_POWER_RESTORE_READY) return THERON_POWER_MACHINE_FAILED;
        bool shadow=m->splash_irq_shadow;
        m->phase=m->interrupted_phase;
        if (m->irq_depth) {
            unsigned d=--m->irq_depth;
            o->reset.reset.irq_pc=m->irq_parent[d].pc;
            o->reset.reset.irq_window=true;
            m->interrupted_phase=m->irq_parent[d].phase;
            m->vector=m->irq_parent[d].vector;
            m->splash_irq_shadow=m->irq_parent[d].shadow;
            m->sample_due=false;
            m->previous_p=o->cpu.p;
            return THERON_POWER_MACHINE_STEP;
        }
        m->splash_irq_shadow=false;
        m->vector=0;
        m->sample_due=false;
        m->irq=(TheronV1NativeResetIrqEntry){0};
        if (shadow) return THERON_POWER_MACHINE_STEP;
    }
    if (m->phase!=POWER_RESET && m->phase!=POWER_BOOT_CD && m->phase!=POWER_BOOT_CHECK && m->phase!=POWER_BOOT_GAMECHECK) return THERON_POWER_MACHINE_INVALID;
    /* Splash instructions use the same clock, IRQ controller and live VDC
     * as the rest of reset. Finish any instruction before sampling IRQs. */
    if (m->splash_remaining) {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
            &o->audio,m->splash_remaining,budget,&used);
        if (used>m->splash_remaining) return THERON_POWER_MACHINE_FAILED;
        m->splash_remaining-=used;
        if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_POWER_MACHINE_FRAME;
        if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) return THERON_POWER_MACHINE_FAILED;
        return THERON_POWER_MACHINE_STEP;
    }
    if ((m->sample_due || o->reset.reset.irq_window) && !o->reset.pending_master) {
        TheronV1CpuIrqSample sample;
        if (!theron_v1_native_power_on_irq_sample(o,m->sample_due ? m->previous_p : o->cpu.p,&sample))
            return THERON_POWER_MACHINE_FAILED;
        m->sample_due=false;
        m->vector=theron_v1_cpu_irq_vector(sample);

        /* IRQ1's non-dispatching source path saves A at $E873 before
         * reading it, and restores A/P with PLA/RTI. The opaque tags
         * remain live across that round trip. Other vectors or the
         * $E86D indirect dispatch can expose the saved values. */
        bool opaque_irq=m->vector && (m->splash_phase==1 || m->splash_phase==4) &&
            (m->splash_opaque.a_unknown || m->splash_opaque.nz_unknown);
        if (opaque_irq) {
            uint8_t flags;
            if (m->vector!=0xfff8u ||
                !theron_v1_scene_cold_bus_read(&o->bus,0x20f5,&flags) || (flags&2u)) {
                m->boundary=true; return THERON_POWER_MACHINE_BOUNDARY;
            }
        }
        if (m->vector && !o->reset.reset.irq_window &&
            !theron_v1_native_reset_irq_suspend(&o->reset.reset))
            return THERON_POWER_MACHINE_FAILED;
        if (m->vector) {
            if (m->vector!=0xfff8u && m->vector!=0xfffau && m->vector!=0xfff6u) {
                m->boundary=true; return THERON_POWER_MACHINE_BOUNDARY;
            }
            if (!theron_v1_native_reset_irq_enter(o,sample,&m->irq,budget))
                return THERON_POWER_MACHINE_BLOCKED;
            m->splash_irq_shadow=opaque_irq;
            m->interrupted_phase=m->phase;
            m->previous_p=o->cpu.p;
            m->phase=m->vector==0xfffau ? POWER_TIMER :
                m->vector==0xfff6u ? POWER_CD : POWER_IRQ1;
            return o->line.between_frames ? THERON_POWER_MACHINE_FRAME : THERON_POWER_MACHINE_STEP;
        }
        if (o->reset.reset.irq_window && !theron_v1_native_reset_irq_resume(&o->reset.reset,sample))
            return THERON_POWER_MACHINE_FAILED;
    }
    if (m->phase==POWER_BOOT_GAMECHECK && o->cpu.pc==0xec05u) {
        m->phase=POWER_BOOT_CD; m->cold_cd_phase=0;
        return THERON_POWER_MACHINE_STEP;
    }
    if (m->phase==POWER_BOOT_CHECK && o->cpu.pc==0x2b26u) {
        if (!theron_v1_cd_media_read_sector(o->line.cd->media,1,m->boot_sector))
            return THERON_POWER_MACHINE_FAILED;
        m->phase=POWER_BOOT_GAMECHECK;
        return THERON_POWER_MACHINE_STEP;
    }
    if (m->phase==POWER_BOOT_CHECK || m->phase==POWER_BOOT_GAMECHECK) {
        if (o->cpu.pc==0xe209u || o->cpu.pc==0x2b52u || o->cpu.pc==0x2c8cu ||
            o->cpu.pc==0x2cb6u || o->cpu.pc==0x2cd4u || o->cpu.pc==0x4002u ||
            o->cpu.pc==0x2c49u || o->cpu.pc==0x2bffu) {
            m->boundary=true; return THERON_POWER_MACHINE_BOUNDARY;
        }
        uint64_t ratio=o->reset.speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
        uint64_t max_cycles=o->cpu.pc==0x2c81u ? 65u :
            o->cpu.pc==0x2c9bu ? 35u : o->cpu.pc==0x2cc0u ? 29u : 8u;
        if (!theron_v1_host_line_clock_can_advance(&o->line,max_cycles*ratio,budget))
            return THERON_POWER_MACHINE_BLOCKED;
        TheronV1AdpcmSchedule probe=*o->audio.audio;
        if (theron_v1_adpcm_schedule_advance(&probe,max_cycles*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
            return THERON_POWER_MACHINE_BLOCKED;
        unsigned cycles=0;
        m->previous_p=o->cpu.p;
        bool ok=m->phase==POWER_BOOT_CHECK ? boot_check_step(m,&cycles) :
            boot_gamecheck_step(m,&cycles);
        if (!ok || cycles>max_cycles) return THERON_POWER_MACHINE_FAILED;
        m->splash_remaining=cycles*ratio;
        m->sample_due=true;
        return THERON_POWER_MACHINE_STEP;
    }
    if (m->phase==POWER_BOOT_CD) {
        uint64_t ratio=o->reset.speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
        uint64_t ticks=8u*ratio;
        if (!theron_v1_host_line_clock_can_advance(&o->line,ticks,budget))
            return THERON_POWER_MACHINE_BLOCKED;
        TheronV1AdpcmSchedule probe=*o->audio.audio;
        if (theron_v1_adpcm_schedule_advance(&probe,ticks)!=THERON_V1_ADPCM_ADVANCE_OK)
            return THERON_POWER_MACHINE_BLOCKED;
        unsigned cycles=0;
        m->previous_p=o->cpu.p;
        if (!cold_cd_step(m,&cycles) || cycles>8u) return THERON_POWER_MACHINE_FAILED;
        if (cycles) {
            m->splash_remaining=cycles*ratio;
            m->sample_due=true;
        }
        return THERON_POWER_MACHINE_STEP;
    }
    if (o->cpu.pc==0xec05u && !o->reset.pending_master) {
        m->phase=POWER_BOOT_CD; m->cold_cd_phase=0;
        return THERON_POWER_MACHINE_STEP;
    }
    if (m->splash_phase) {
        if (m->splash_phase==3) {
            /* $CBEC and its caller resume in the reset executor. */
            m->splash_phase=0;
        } else if (m->splash_phase==5) {
            /* Resume the caller of the completed UI table. */
            m->splash_phase=0;
        }
        if (m->splash_phase) {
        TheronV1CpuIrqSample idle={0};
        unsigned maximum=o->cpu.pc==0xcceb ? 17u+6u*0x2000u : 8u;
        uint64_t ticks=(uint64_t)maximum*(o->reset.speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
        if (!theron_v1_host_line_clock_can_advance(&o->line,ticks,budget))
            return THERON_POWER_MACHINE_BLOCKED;
        TheronV1AdpcmSchedule probe=*o->audio.audio;
        if (theron_v1_adpcm_schedule_advance(&probe,ticks)!=THERON_V1_ADPCM_ADVANCE_OK)
            return THERON_POWER_MACHINE_BLOCKED;
        unsigned cycles=0;
        m->previous_p=o->cpu.p;
        if (m->splash_phase==1) {
            TheronV1ResetSplashLoopResult r=theron_v1_native_reset_splash_loop_step(
                &o->bus,&o->cpu,o->line.display->device,&m->splash_opaque,idle,&cycles);
            if (r==THERON_SPLASH_LOOP_DONE) {
                m->splash_phase=2; return THERON_POWER_MACHINE_STEP;
            }
            if (r!=THERON_SPLASH_LOOP_STEP) return THERON_POWER_MACHINE_FAILED;
        } else if (m->splash_phase==4) {
            TheronV1ResetUiResult r=theron_v1_native_reset_ui_step(
                &o->bus,&o->cpu,o->line.display->device,&m->splash_opaque,&cycles);
            if (r==THERON_RESET_UI_INVALID) return THERON_POWER_MACHINE_FAILED;
            if (r==THERON_RESET_UI_RETURN) m->splash_phase=5;
        } else {
            TheronV1ResetSplashTailResult r=theron_v1_native_reset_splash_tail_step(
                &o->bus,&o->cpu,o->line.display->device,&cycles);
            if (r==THERON_RESET_SPLASH_INVALID) return THERON_POWER_MACHINE_FAILED;
            if (r==THERON_RESET_SPLASH_RETURN) m->splash_phase=3;
        }
        m->splash_remaining=(uint64_t)cycles*(o->reset.speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
        m->sample_due=true;
        return THERON_POWER_MACHINE_STEP;
        }
    }
    bool issuing=!o->reset.pending_master;
    if (issuing) m->previous_p=o->cpu.p;
    TheronV1NativeResetTimedResult r=o->reset.pending_master ?
        theron_v1_native_reset_timed_drain(&o->reset,budget) :
        theron_v1_native_reset_timed_step(&o->reset,budget);
    if (issuing && (r==THERON_RESET_TIMED_STEP || r==THERON_RESET_TIMED_IRQ ||
                    r==THERON_RESET_TIMED_FRAME)) m->sample_due=true;
    switch (r) {
    case THERON_RESET_TIMED_STEP: case THERON_RESET_TIMED_IRQ:
        return THERON_POWER_MACHINE_STEP;
    case THERON_RESET_TIMED_FRAME: return THERON_POWER_MACHINE_FRAME;
    case THERON_RESET_TIMED_BOUNDARY:
        if (o->cpu.pc==0xccbd) {
            m->splash_phase=1; return THERON_POWER_MACHINE_STEP;
        }
        if (o->cpu.pc==0xc950 || o->cpu.pc==0xc922 || o->cpu.pc==0xc96a) {
            m->splash_phase=4; return THERON_POWER_MACHINE_STEP;
        }
        m->boundary=true; return THERON_POWER_MACHINE_BOUNDARY;
    case THERON_RESET_TIMED_BLOCKED: case THERON_RESET_TIMED_BACKPRESSURE:
        return THERON_POWER_MACHINE_BLOCKED;
    default: return THERON_POWER_MACHINE_FAILED;
    }
}

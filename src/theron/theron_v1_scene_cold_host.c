#include "theron_v1_scene_cold_host.h"
#include "theron_v1_scene_cold_boot_init.h"
#include "theron_v1_scene_cold_boot_call.h"

static unsigned bank_at(const TheronV1SceneColdMappedBus *b, uint16_t a)
{
    return b->mpr[a>>13];
}

static bool readable(const TheronV1SceneColdMappedBus *b, uint16_t a)
{
    unsigned bank=bank_at(b,a);
    return bank<0x40u || (bank>=0x68u && bank<=0x87u) ||
        bank==0xf7u || (bank>=0xf8u && bank<=0xfbu);
}

static bool writable(const TheronV1SceneColdMappedBus *b, uint16_t a)
{
    unsigned bank=bank_at(b,a);
    return (bank>=0x68u && bank<=0x87u) || (bank>=0xf8u && bank<=0xfbu);
}

static bool read_bytes(TheronV1SceneColdMappedBus *b, uint16_t a, uint8_t *p, size_t n)
{
    for (size_t i=0;i<n;++i) {
        uint16_t at=(uint16_t)(a+i);
        if (!readable(b,at) || !theron_v1_scene_cold_bus_read(b,at,p+i)) return false;
    }
    return true;
}

/* Source windows are checked before each instruction, including operands.
 * A changed mapping or self-modified instruction cannot silently select an
 * unverified operation. Only the instruction starts in these windows execute. */
static bool code_valid(TheronV1SceneColdMappedBus *b, uint16_t pc)
{
    uint8_t code[36], other[12], op;
    TheronV1SceneColdBootInit init;
    TheronV1SceneColdCallEntry entry;
    TheronV1SceneColdBootRoute route;
    TheronV1SceneCold4179Result finish;
    TheronV1SceneColdClearTransfer transfer;
    TheronV1SceneColdParameters parameters;
    if (pc>=0x40fau && pc<0x411eu) {
        static const uint16_t starts[]={0x40fa,0x40fd,0x4100,0x4102,0x4105,0x4107,
            0x410a,0x410c,0x410f,0x4111,0x4114,0x4116,0x4119,0x411b};
        bool found=false;
        for (size_t i=0;i<sizeof starts/sizeof starts[0];++i) found|=pc==starts[i];
        return found && read_bytes(b,0x40fa,code,36) &&
            theron_v1_scene_cold_boot_init(code,36,&init);
    }
    if (pc==0x411eu || pc==0x413fu) {
        static const uint8_t jsr[]={0x20,0xd1,0x42};
        return pc==0x413fu ? read_bytes(b,0x4121,code,4) &&
            read_bytes(b,0x413f,other,4) &&
            theron_v1_scene_cold_boot_route(code,4,other,4,true,false,&route) :
            read_bytes(b,pc,code,3) && code[0]==jsr[0] &&
            code[1]==jsr[1] && code[2]==jsr[2];
    }
    if (pc==0x4121u || pc==0x4123u)
        return read_bytes(b,0x4121,code,4) && read_bytes(b,0x413f,other,4) &&
            theron_v1_scene_cold_boot_route(code,4,other,4,true,false,&route);
    if (pc>=0x42d1u && pc<=0x42edu) {
        static const uint16_t starts[]={0x42d1,0x42d4,0x42d6,0x42d8,0x42da,0x42dc,
            0x42de,0x42e0,0x42e3,0x42e5,0x42e7,0x42e9,0x42ec,0x42ed};
        bool found=false;
        for (size_t i=0;i<sizeof starts/sizeof starts[0];++i) found|=pc==starts[i];
        return found && read_bytes(b,0x42d1,code,29) &&
            theron_v1_scene_cold_call_entry(code,29,&entry);
    }
    if (pc==0x4179u || pc==0x417cu || pc==0x417eu || pc==0x4512u ||
        pc==0x4515u || pc==0x4517u || pc==0x4519u || pc==0x451bu ||
        pc==0x451du) {
        return read_bytes(b,0x4179,code,8) && read_bytes(b,0x4512,other,12) &&
            read_bytes(b,0x41ab,&op,1) &&
            theron_v1_scene_cold_4179_finish(code,8,other,12,op,0,0,false,&finish);
    }
    if (pc==0x4181u)
        return read_bytes(b,pc,code,7) && theron_v1_scene_cold_clear_transfer(code,7,&transfer);
    if (pc>=0x4188u && pc<=0x41a8u && ((pc-0x4188u)%2u)==0u) {
        return read_bytes(b,0x4188,code,35) &&
            theron_v1_scene_cold_parameters(code,35,&parameters);
    }
    return false;
}

static void nz(TheronV1ColdCpu *c,uint8_t v)
{
    c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u));
}

static bool stack_push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    uint16_t a=(uint16_t)(0x2100u|c->sp);
    if (!writable(b,a) || !theron_v1_scene_cold_bus_write(b,a,v)) return false;
    --c->sp;
    return true;
}

static bool stack_pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    uint16_t a=(uint16_t)(0x2100u|(uint8_t)(c->sp+1u));
    if (!readable(b,a) || !theron_v1_scene_cold_bus_read(b,a,v)) return false;
    ++c->sp;
    return true;
}

bool theron_v1_scene_cold_host_bind(TheronV1SceneColdHost *host,
    const TheronV1SceneColdMappedBus *bus,const TheronV1ColdCpu *cpu)
{
    if (!host || !bus || !bus->bound || !cpu || cpu->pc!=0x40fau ||
        (cpu->p&0x20u)) return false;
    TheronV1SceneColdHost h={0};
    h.bus=*bus;
    h.cpu=*cpu;
    h.bound=true;
    *host=h;
    return true;
}

TheronV1ColdHostResult theron_v1_scene_cold_host_step(TheronV1SceneColdHost *h)
{
    if (!h || !h->bound) return THERON_COLD_HOST_INVALID;
    if (h->waiting) return THERON_COLD_HOST_EXTERNAL;
    uint16_t pc=h->cpu.pc;
    if (pc==0x4125u || pc==0x42eeu || pc==0x41abu) return THERON_COLD_HOST_BOUNDARY;
    uint8_t bytes[3]={0};
    if (!code_valid(&h->bus,pc) || !read_bytes(&h->bus,pc,bytes,3))
        return THERON_COLD_HOST_INVALID;
    TheronV1ColdCpu c=h->cpu;
    uint16_t addr=(uint16_t)(bytes[1]|((uint16_t)bytes[2]<<8));
    uint8_t v;
    /* Each case names source instruction sites, after code_valid has
     * verified the live instruction window. This is a bounded native
     * translation of these blocks, not a general opcode dispatcher. */
    switch (pc) {
    case 0x40fa: case 0x40fd: case 0x42d1: case 0x417e: /* STZ abs */
    case 0x4102: case 0x4107: case 0x410c: case 0x4111:
    case 0x4116: case 0x411b: case 0x42e9: /* STA abs */
        if (!writable(&h->bus,addr) ||
            !theron_v1_scene_cold_bus_write(&h->bus,addr,(pc==0x40fau || pc==0x40fdu || pc==0x42d1u || pc==0x417eu) ? 0 : c.a))
            return THERON_COLD_HOST_INVALID;
        c.pc=(uint16_t)(pc+3u);
        break;
    case 0x4100: case 0x4105: case 0x410a: case 0x410f:
    case 0x4114: case 0x4119: case 0x42d4: case 0x42d8: case 0x42dc:
    case 0x4188: case 0x418c: case 0x4190: case 0x4194:
    case 0x4198: case 0x419c: case 0x41a0: case 0x41a4: /* LDA # */
        c.a=bytes[1]; nz(&c,c.a); c.pc=(uint16_t)(pc+2u); break;
    case 0x42e7: case 0x4515: case 0x4519: /* LDA direct page */
        if (!read_bytes(&h->bus,(uint16_t)(0x2000u|bytes[1]),&c.a,1))
            return THERON_COLD_HOST_INVALID;
        nz(&c,c.a); c.pc=(uint16_t)(pc+2u); break;
    case 0x42d6: case 0x42da: case 0x42de: /* STA direct page */
    case 0x418a: case 0x418e: case 0x4192: case 0x4196:
    case 0x419a: case 0x419e: case 0x41a2: case 0x41a6:
        addr=(uint16_t)(0x2000u|bytes[1]);
        if (!writable(&h->bus,addr) || !theron_v1_scene_cold_bus_write(&h->bus,addr,c.a))
            return THERON_COLD_HOST_INVALID;
        c.pc=(uint16_t)(pc+2u); break;
    case 0x42e3: case 0x4517: { /* CMP # */
        uint8_t r=(uint8_t)(c.a-bytes[1]);
        c.p=(uint8_t)((c.p&~1u)|(c.a>=bytes[1] ? 1u : 0u));
        nz(&c,r); c.pc=(uint16_t)(pc+2u); break;
    }
    case 0x451b: { /* SBC # */
        if (c.p&0x28u) return THERON_COLD_HOST_INVALID;
        unsigned borrow=(c.p&1u) ? 0u : 1u;
        int diff=(int)c.a-(int)bytes[1]-(int)borrow;
        uint8_t r=(uint8_t)diff;
        bool overflow=(((c.a^bytes[1])&(c.a^r)&0x80u)!=0);
        c.p=(uint8_t)((c.p&~0x41u)|(diff>=0 ? 1u : 0u)|(overflow ? 0x40u : 0u));
        c.a=r; nz(&c,r); c.pc=(uint16_t)(pc+2u); break;
    }
    case 0x42ec: c.p&=(uint8_t)~1u; c.pc=(uint16_t)(pc+1u); break; /* CLC */
    case 0x4121: case 0x4123: case 0x42e5: case 0x417c: {
        /* BCS, BEQ, BEQ and BMI respectively. */
        bool take=pc==0x4121u ? (c.p&1u)!=0 :
            (pc==0x4123u || pc==0x42e5u) ? (c.p&2u)!=0 : (c.p&0x80u)!=0;
        c.pc=(uint16_t)(pc+2u+(take ? (int8_t)bytes[1] : 0)); break;
    }
    case 0x411e: case 0x413f: case 0x42e0: case 0x4179:
    case 0x4512: case 0x41a8: { /* JSR */
        uint8_t sp=c.sp;
        uint16_t ret=(uint16_t)(pc+2u);
        if (!writable(&h->bus,(uint16_t)(0x2100u|sp)) ||
            !writable(&h->bus,(uint16_t)(0x2100u|(uint8_t)(sp-1u))) ||
            !stack_push(&h->bus,&c,(uint8_t)(ret>>8)) ||
            !stack_push(&h->bus,&c,(uint8_t)ret)) return THERON_COLD_HOST_INVALID;
        c.pc=addr;
        if (addr==0xe057u || addr==0xe04bu || addr==0xe051u) {
            h->external_target=addr; h->external_resume=(uint16_t)(pc+3u);
            h->external_sp=sp; h->waiting=true;
        }
        break;
    }
    case 0x42ed: case 0x451d: { /* RTS */
        uint8_t lo,hi;
        if (!stack_pop(&h->bus,&c,&lo) || !stack_pop(&h->bus,&c,&hi))
            return THERON_COLD_HOST_INVALID;
        c.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); break;
    }
    case 0x4181: { /* TII */
        uint8_t tii[7];
        TheronV1SceneColdClearTransfer t;
        if (!read_bytes(&h->bus,pc,tii,7) ||
            !theron_v1_scene_cold_clear_transfer(tii,7,&t)) return THERON_COLD_HOST_INVALID;
        for (unsigned i=0;i<t.length;++i)
            if (!readable(&h->bus,(uint16_t)(t.source+i)) ||
                !writable(&h->bus,(uint16_t)(t.destination+i))) return THERON_COLD_HOST_INVALID;
        /* HuC6280 block moves save Y/A/X on the mapped stack and
         * restore X/A/Y after the forward transfer. Preserve those writes. */
        for (unsigned i=0;i<3u;++i)
            if (!writable(&h->bus,(uint16_t)(0x2100u|(uint8_t)(c.sp-i))))
                return THERON_COLD_HOST_INVALID;
        if (!stack_push(&h->bus,&c,c.y) || !stack_push(&h->bus,&c,c.a) ||
            !stack_push(&h->bus,&c,c.x)) return THERON_COLD_HOST_INVALID;
        for (unsigned i=0;i<t.length;++i)
            if (!theron_v1_scene_cold_bus_read(&h->bus,(uint16_t)(t.source+i),&v) ||
                !theron_v1_scene_cold_bus_write(&h->bus,(uint16_t)(t.destination+i),v))
                return THERON_COLD_HOST_INVALID;
        if (!stack_pop(&h->bus,&c,&c.x) || !stack_pop(&h->bus,&c,&c.a) ||
            !stack_pop(&h->bus,&c,&c.y)) return THERON_COLD_HOST_INVALID;
        c.pc=t.next_pc; break;
    }
    default: return THERON_COLD_HOST_INVALID;
    }
    h->cpu=c;
    return h->waiting ? THERON_COLD_HOST_EXTERNAL : THERON_COLD_HOST_STEP;
}

/* Base cycles for the validated source sites. Branches include the
 * taken penalty and TII includes its fixed 408-byte transfer. */
static unsigned instruction_cycles(uint16_t pc,uint8_t p)
{
    switch (pc) {
    case 0x4100: case 0x4105: case 0x410a: case 0x410f:
    case 0x4114: case 0x4119: case 0x42d4: case 0x42d8: case 0x42dc:
    case 0x4188: case 0x418c: case 0x4190: case 0x4194:
    case 0x4198: case 0x419c: case 0x41a0: case 0x41a4:
    case 0x42e3: case 0x4517: case 0x451b: case 0x42ec: return 2u;
    case 0x42e7: case 0x4515: case 0x4519:
    case 0x42d6: case 0x42da: case 0x42de: case 0x418a: case 0x418e:
    case 0x4192: case 0x4196: case 0x419a: case 0x419e:
    case 0x41a2: case 0x41a6: return 4u;
    case 0x40fa: case 0x40fd: case 0x42d1: case 0x417e:
    case 0x4102: case 0x4107: case 0x410c: case 0x4111:
    case 0x4116: case 0x411b: case 0x42e9: return 5u;
    case 0x411e: case 0x413f: case 0x42e0: case 0x4179:
    case 0x4512: case 0x41a8: case 0x42ed: case 0x451d: return 7u;
    case 0x4121: return (p&1u) ? 4u : 2u;
    case 0x4123: case 0x42e5: return (p&2u) ? 4u : 2u;
    case 0x417c: return (p&0x80u) ? 4u : 2u;
    case 0x4181: return 17u+6u*408u;
    default: return 0u;
    }
}

bool theron_v1_scene_cold_host_cycles(TheronV1SceneColdHost *host,unsigned *cycles)
{
    if (!host || !host->bound || !cycles) return false;
    *cycles=0;
    uint16_t pc=host->cpu.pc;
    if (host->waiting || pc==0x4125u || pc==0x42eeu || pc==0x41abu) return true;
    if (!code_valid(&host->bus,pc)) return false;
    unsigned count=instruction_cycles(pc,host->cpu.p);
    if (!count) return false;
    *cycles=count;
    return true;
}

TheronV1ColdHostResult theron_v1_scene_cold_host_step_timed(
    TheronV1SceneColdHost *host,TheronV1ColdAdvance advance,void *context)
{
    unsigned cycles;
    if (!advance || !theron_v1_scene_cold_host_cycles(host,&cycles))
        return THERON_COLD_HOST_INVALID;
    TheronV1ColdHostResult result=theron_v1_scene_cold_host_step(host);
    if (cycles && (result==THERON_COLD_HOST_STEP || result==THERON_COLD_HOST_EXTERNAL))
        advance(context,cycles);
    return result;
}

bool theron_v1_scene_cold_host_resume(TheronV1SceneColdHost *h,
    const TheronV1ColdCpu *returned)
{
    if (!h || !h->bound || !h->waiting || !returned ||
        returned->pc!=h->external_resume || returned->sp!=h->external_sp ||
        (returned->p&0x20u)) return false;
    h->cpu=*returned;
    h->waiting=false;
    h->external_target=0;
    h->external_resume=0;
    return true;
}

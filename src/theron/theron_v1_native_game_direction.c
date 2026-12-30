#include "theron_v1_native_game_direction.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_scene_direction_zero.h"

bool theron_v1_native_game_direction_source(const uint8_t *track,size_t n,
    const char *md5,TheronV1NativeGameDirectionSource *out)
{
    TheronV1SceneDirectionZeroSource source;
    if (!out || !theron_v1_scene_direction_zero_read(track,n,md5,&source) ||
        !theron_v1_native_game_command_source(track,n,md5)) return false;
    *out=(TheronV1NativeGameDirectionSource){true,source.jp};
    return true;
}
static uint16_t entry(bool jp) { return jp?0xd26bu:0xd279u; }
static uint16_t mapper(bool jp) { return jp?0x44e7u:0x44edu; }
static bool read8(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool write8(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static uint32_t hash_byte(uint32_t h,uint8_t v)
{ return (h^v)*UINT32_C(16777619); }
bool theron_v1_native_game_direction_begin(TheronV1NativeGameDirection *o,
    const TheronV1NativeGameDirectionSource *s,TheronV1SceneColdHost *h,
    TheronV1HostAudioClockBridge *audio,TheronV1CpuClockSpeed speed)
{
    static const uint8_t map[]={0x08,0x48,0x18,0x65,0,0x53,0x08,0x68,0x28,0x60};
    if (!o || !s || !s->ready || !h || !h->bound || !h->bus.bound ||
        !audio || !audio->line || !audio->audio || audio->busy || audio->faulted ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW) ||
        h->cpu.pc!=entry(s->jp) || (h->cpu.p&0x2cu)!=0x04u || h->bus.mpr[1]!=0xf8u)
        return false;
    /* This owner is entered only by the joypad JSR. The raw return
     * address remains on the live stack until the direction routine returns. */
    uint16_t ret=s->jp?0x471fu:0x4725u, target=entry(s->jp);
    uint8_t v,lo,hi;
    if (!read8(&h->bus,(uint16_t)(0x2100u|(uint8_t)(h->cpu.sp+1u)),&lo) ||
        !read8(&h->bus,(uint16_t)(0x2100u|(uint8_t)(h->cpu.sp+2u)),&hi) ||
        (uint16_t)(lo|((uint16_t)hi<<8))!=ret ||
        !read8(&h->bus,(uint16_t)(ret-2u),&v) || v!=0x20u ||
        !read8(&h->bus,(uint16_t)(ret-1u),&lo) ||
        !read8(&h->bus,ret,&hi) || (uint16_t)(lo|((uint16_t)hi<<8))!=target)
        return false;
    uint32_t hash=UINT32_C(2166136261);
    for (unsigned i=0;i<142;i++) {
        if (!read8(&h->bus,(uint16_t)(entry(s->jp)+i),&v)) return false;
        hash=hash_byte(hash,v);
    }
    if (hash!=(s->jp?UINT32_C(0x39ded82d):UINT32_C(0xb2258351))) return false;
    for (unsigned i=0;i<sizeof map;i++)
        if (!read8(&h->bus,(uint16_t)(mapper(s->jp)+i),&v) || v!=map[i]) return false;
    /* $D5C1/$D5CF and $D2F9/$D307 are in the same authenticated
     * bank. Validate their live bytes before allowing the display call. */
    const uint16_t starts[]={s->jp?0xd5c1u:0xd5cfu,s->jp?0xd2f9u:0xd307u};
    const unsigned lengths[]={85u,25u};
    const uint32_t hashes[]={s->jp?UINT32_C(0x798299f7):UINT32_C(0xe3ecfc95),
        s->jp?UINT32_C(0xb932d20e):UINT32_C(0x65f68766)};
    for (unsigned j=0;j<2;j++) {
        hash=UINT32_C(2166136261);
        for (unsigned i=0;i<lengths[j];i++) {
            if (!read8(&h->bus,(uint16_t)(starts[j]+i),&v)) return false;
            hash=hash_byte(hash,v);
        }
        if (hash!=hashes[j]) return false;
    }
    const uint16_t sub_starts[]={s->jp?0xd312u:0xd320u,s->jp?0xd440u:0xd44eu};
    const unsigned sub_lengths[]={22u,45u};
    const uint32_t sub_hashes[]={s->jp?UINT32_C(0x5564a0e5):UINT32_C(0x3e319e0a),
        s->jp?UINT32_C(0x6fbb5a95):UINT32_C(0x7c7af76b)};
    for (unsigned j=0;j<2;j++) {
        hash=UINT32_C(2166136261);
        for (unsigned i=0;i<sub_lengths[j];i++) {
            if (!read8(&h->bus,(uint16_t)(sub_starts[j]+i),&v)) return false;
            hash=hash_byte(hash,v);
        }
        if (hash!=sub_hashes[j]) return false;
    }
    const uint16_t callee_starts[]={s->jp?0xd4ecu:0xd4fau,s->jp?0xd588u:0xd596u};
    const unsigned callee_lengths[]={41u,31u};
    const uint32_t callee_hashes[]={s->jp?UINT32_C(0xa14c1094):UINT32_C(0x8ffd6852),
        s->jp?UINT32_C(0x9e13620f):UINT32_C(0x02d0b0e5)};
    for (unsigned j=0;j<2;j++) {
        hash=UINT32_C(2166136261);
        for (unsigned i=0;i<callee_lengths[j];i++) {
            if (!read8(&h->bus,(uint16_t)(callee_starts[j]+i),&v)) return false;
            hash=hash_byte(hash,v);
        }
        if (hash!=callee_hashes[j]) return false;
    }
    const uint16_t post_starts[]={s->jp?0xd328u:0xd336u,s->jp?0xd353u:0xd361u};
    const unsigned post_lengths[]={43u,105u};
    const uint32_t post_hashes[]={s->jp?UINT32_C(0x642ebbbf):UINT32_C(0x15119add),
        s->jp?UINT32_C(0xa9c795b8):UINT32_C(0x0632f4ad)};
    for (unsigned j=0;j<2;j++) {
        hash=UINT32_C(2166136261);
        for (unsigned i=0;i<post_lengths[j];i++) {
            if (!read8(&h->bus,(uint16_t)(post_starts[j]+i),&v)) return false;
            hash=hash_byte(hash,v);
        }
        if (hash!=post_hashes[j]) return false;
    }
    hash=UINT32_C(2166136261);
    for (unsigned i=0;i<39u;i++) {
        if (!read8(&h->bus,(uint16_t)((s->jp?0xd419u:0xd427u)+i),&v))
            return false;
        hash=hash_byte(hash,v);
    }
    if (hash!=(s->jp?UINT32_C(0x28b05381):UINT32_C(0xd39a00b3))) return false;
    hash=UINT32_C(2166136261);
    for (unsigned i=0;i<12u;i++) {
        if (!read8(&h->bus,(uint16_t)((s->jp?0xd3bcu:0xd3cau)+i),&v))
            return false;
        hash=hash_byte(hash,v);
    }
    if (hash!=(s->jp?UINT32_C(0x5f0fa07c):UINT32_C(0x4af19394))) return false;
    hash=UINT32_C(2166136261);
    for (unsigned i=0;i<21u;i++) {
        if (!read8(&h->bus,(uint16_t)((s->jp?0xd479u:0xd487u)+i),&v))
            return false;
        hash=hash_byte(hash,v);
    }
    if (hash!=(s->jp?UINT32_C(0x808c3ca5):UINT32_C(0x54b42873))) return false;
    const uint16_t search_starts[]={s->jp?0xd48eu:0xd49cu,s->jp?0xd4e9u:0xd4f7u};
    const unsigned search_lengths[]={21u,3u};
    const uint32_t search_hashes[]={s->jp?UINT32_C(0x9ab3cae8):UINT32_C(0x8ed64a46),
        UINT32_C(0x727eeaad)};
    for (unsigned j=0;j<2;j++) {
        hash=UINT32_C(2166136261);
        for (unsigned i=0;i<search_lengths[j];i++) {
            if (!read8(&h->bus,(uint16_t)(search_starts[j]+i),&v)) return false;
            hash=hash_byte(hash,v);
        }
        if (hash!=search_hashes[j]) return false;
    }
    hash=UINT32_C(2166136261);
    for (unsigned i=0;i<25u;i++) {
        if (!read8(&h->bus,(uint16_t)((s->jp?0xd4a3u:0xd4b1u)+i),&v))
            return false;
        hash=hash_byte(hash,v);
    }
    if (hash!=(s->jp?UINT32_C(0x461f9e3a):UINT32_C(0x42392fd4))) return false;
    hash=UINT32_C(2166136261);
    for (unsigned i=0;i<45u;i++) {
        if (!read8(&h->bus,(uint16_t)((s->jp?0xd4bcu:0xd4cau)+i),&v))
            return false;
        hash=hash_byte(hash,v);
    }
    if (hash!=(s->jp?UINT32_C(0x68cf3cb2):UINT32_C(0x64e5a84c))) return false;
    hash=UINT32_C(2166136261);
    for (unsigned i=0;i<82u;i++) {
        if (!read8(&h->bus,(uint16_t)((s->jp?0xd3c8u:0xd3d6u)+i),&v))
            return false;
        hash=hash_byte(hash,v);
    }
    if (hash!=(s->jp?UINT32_C(0x21c90236):UINT32_C(0x2017e7ee))) return false;
    hash=UINT32_C(2166136261);
    for (unsigned i=0;i<115u;i++) {
        if (!read8(&h->bus,(uint16_t)((s->jp?0xd515u:0xd523u)+i),&v))
            return false;
        hash=hash_byte(hash,v);
    }
    if (hash!=(s->jp?UINT32_C(0x1044f807):UINT32_C(0x3e4f5373))) return false;
    /* The post-RTS caller lives in bank 68, including region-specific
     * shadow operands. Authenticate it before accepting the direction call. */
    hash=UINT32_C(2166136261);
    for (unsigned i=0;i<94u;i++) {
        if (!read8(&h->bus,(uint16_t)((s->jp?0x4720u:0x4726u)+i),&v))
            return false;
        hash=hash_byte(hash,v);
    }
    if (hash!=(s->jp?UINT32_C(0x23ac58a3):UINT32_C(0x2e419367))) return false;
    static const uint8_t caller_map[]={0x08,0x48,0x18,0x65,0,0x53,0x40,0x68,0x28,0x60};
    for (unsigned i=0;i<sizeof caller_map;i++)
        if (!read8(&h->bus,(uint16_t)((s->jp?0x4505u:0x450bu)+i),&v) ||
            v!=caller_map[i]) return false;
    *o=(TheronV1NativeGameDirection){.host=h,.audio=audio,.speed=speed,.jp=s->jp,
        .active=true,.mpr0=h->bus.mpr[0],.mpr1=h->bus.mpr[1],
        .mpr2=h->bus.mpr[2],.mpr6=h->bus.mpr[6],.entry_sp=h->cpu.sp};
    return true;
}
static bool source_instruction(TheronV1SceneColdMappedBus *b,uint16_t pc,
    uint8_t opcode,uint8_t lo,uint8_t hi,unsigned size)
{
    uint8_t v;
    return read8(b,pc,&v) && v==opcode &&
        (size<2u || (read8(b,(uint16_t)(pc+1u),&v) && v==lo)) &&
        (size<3u || (read8(b,(uint16_t)(pc+2u),&v) && v==hi));
}
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v?0u:2u)); }
static void adc(TheronV1ColdCpu *c,uint8_t v)
{
    unsigned sum=(unsigned)c->a+v+(c->p&1u); uint8_t result=(uint8_t)sum;
    c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
        ((~(c->a^v)&(c->a^result)&0x80u)?0x40u:0u));
    c->a=result; nz(c,result);
}
static void cmp(TheronV1ColdCpu *c,uint8_t a,uint8_t v)
{ c->p=(uint8_t)((c->p&~1u)|(a>=v)); nz(c,(uint8_t)(a-v)); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!write8(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }
static bool pull(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return read8(b,(uint16_t)(0x2100u|c->sp),v); }

/* Validate the real nested call frames before entering $D312 or handing
 * off $D4EC. The saved byte between frames is the caller's mode. */
static bool direction_frame(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,
    unsigned delta,bool check)
{
    uint8_t bytes[12];
    unsigned n=check?12u:10u;
    for (unsigned i=0;i<n;i++)
        if (!read8(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+i+1u)),&bytes[i]))
            return false;
    unsigned off=check?2u:0u;
    uint16_t inner=(uint16_t)(bytes[off]|((uint16_t)bytes[off+1u]<<8));
    uint16_t caller=(uint16_t)(bytes[off+3u]|((uint16_t)bytes[off+4u]<<8));
    uint16_t outer=(uint16_t)(bytes[off+5u]|((uint16_t)bytes[off+6u]<<8));
    uint16_t root=(uint16_t)(bytes[off+7u]|((uint16_t)bytes[off+8u]<<8));
    if (check && (uint16_t)(bytes[0]|((uint16_t)bytes[1]<<8))!=
        (uint16_t)(0xd327u+delta)) return false;
    if (inner==(uint16_t)(0xd2feu+delta) && caller==(uint16_t)(0xd27du+delta) &&
        outer==(uint16_t)(delta?0x4725u:0x471fu)) return true;
    return
        inner==(uint16_t)(0xd2feu+delta) && caller==(uint16_t)(0xd614u+delta) &&
        (outer==(uint16_t)(0xd2e9u+delta) ||
         (outer==(uint16_t)(0xd5e4u+delta) && root==(uint16_t)(0xd2e9u+delta)));
}

/* The post-collision action helper is called by BSR $D3F9.
 * Its caller retains the full direction frame below that return. */
static bool post_frame(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,
    unsigned delta)
{
    uint8_t lo,hi;
    if (!read8(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&lo) ||
        !read8(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&hi)) return false;
    uint16_t raw=(uint16_t)(lo|((uint16_t)hi<<8));
    if (raw!=(uint16_t)(0xd3e0u+delta) && raw!=(uint16_t)(0xd3f0u+delta))
        return false;
    TheronV1ColdCpu outer=*c;
    outer.sp=(uint8_t)(outer.sp+2u);
    return direction_frame(b,&outer,delta,false);
}

/* $D479 also accepts $D40B's call with saved X and the $D3F9
 * BSR frame below it. Preserve the actual suspended direction frame. */
static bool collision_frame(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,
    unsigned delta)
{
    uint8_t lo,hi;
    if (!read8(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&lo) ||
        !read8(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&hi)) return false;
    uint16_t raw=(uint16_t)(lo|((uint16_t)hi<<8));
    if (raw==(uint16_t)(0xd40du+delta)) {
        TheronV1ColdCpu outer=*c;
        outer.sp=(uint8_t)(outer.sp+3u);
        return post_frame(b,&outer,delta);
    }
    if (raw==(uint16_t)(0xd3b7u+delta) || raw==(uint16_t)(0xd3c5u+delta)) {
        TheronV1ColdCpu outer=*c;
        outer.sp=(uint8_t)(outer.sp+2u);
        return direction_frame(b,&outer,delta,false);
    }
    return direction_frame(b,c,delta,false);
}

/* $D4EC can be called from the initial $D312 path or from either
 * direction handler. Validate each actual return chain before executing it. */
static bool check_frame(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,
    unsigned delta)
{
    if (direction_frame(b,c,delta,true) || collision_frame(b,c,delta)) return true;
    uint8_t lo,hi;
    if (!read8(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&lo) ||
        !read8(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&hi)) return false;
    uint16_t raw=(uint16_t)(lo|((uint16_t)hi<<8));
    TheronV1ColdCpu outer=*c;
    outer.sp=(uint8_t)(outer.sp+2u);
    if (raw==(uint16_t)(0xd48du+delta) || raw==(uint16_t)(0xd4a2u+delta))
        return collision_frame(b,&outer,delta);
    if (raw==(uint16_t)(0xd4bbu+delta)) {
        outer.sp=(uint8_t)(outer.sp+1u); /* saved A below the return */
        return collision_frame(b,&outer,delta);
    }
    if (raw!=(uint16_t)(0xd3beu+delta) && raw!=(uint16_t)(0xd396u+delta) &&
        raw!=(uint16_t)(0xd3eeu+delta))
        return false;
    return direction_frame(b,&outer,delta,false);
}

static bool stack_return(TheronV1SceneColdMappedBus *b,const TheronV1ColdCpu *c,
    uint16_t *raw)
{
    uint8_t lo,hi;
    if (!read8(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+1u)),&lo) ||
        !read8(b,(uint16_t)(0x2100u|(uint8_t)(c->sp+2u)),&hi)) return false;
    *raw=(uint16_t)(lo|((uint16_t)hi<<8));
    return true;
}

/* The joypad prefix can reach the caller without calling $D279.
 * Authenticate the actual IRQ frame and the same caller bytes used by
 * the direction-return path. entry_sp describes the hypothetical inner
 * frame depth used by the shared caller owner, without pushing a frame. */
bool theron_v1_native_game_direction_begin_post(TheronV1NativeGameDirection *o,
    const TheronV1NativeGameDirectionSource *s,TheronV1SceneColdHost *h,
    TheronV1HostAudioClockBridge *audio,TheronV1CpuClockSpeed speed)
{
    if (!o || !s || !s->ready || !h || !h->bound || !h->bus.bound ||
        !audio || !audio->line || !audio->audio || audio->busy || audio->faulted ||
        (speed!=THERON_CPU_CLOCK_HIGH && speed!=THERON_CPU_CLOCK_LOW) ||
        h->cpu.pc!=(s->jp?0x4728u:0x472eu) || (h->cpu.p&0x2cu)!=4u ||
        h->bus.mpr[0]!=0xffu || h->bus.mpr[1]!=0xf8u || h->bus.mpr[2]!=0x68u ||
        (h->bus.mpr[6]!=0x6du &&
         (s->jp || h->bus.mpr[6]!=0x69u || h->bus.mpr[3]<0x68u ||
          h->bus.mpr[3]>0x87u))) return false;
    /* The US idle joy path may interrupt the scene owner with bank $69.
     * The IRQ saves MPR6 then MPR3 immediately after its JSR frame. */
    if (h->bus.mpr[6]==0x69u) {
        uint8_t saved6,saved3;
        if (!read8(&h->bus,(uint16_t)(0x2100u|(uint8_t)(h->cpu.sp+3u)),&saved6) ||
            !read8(&h->bus,(uint16_t)(0x2100u|(uint8_t)(h->cpu.sp+4u)),&saved3) ||
            saved6!=0x69u || saved3!=h->bus.mpr[3]) return false;
    }
    uint16_t raw;
    if (!stack_return(&h->bus,&h->cpu,&raw) || raw!=(s->jp?0x434eu:0x4351u) ||
        !source_instruction(&h->bus,(uint16_t)(raw-2u),0x20u,
            s->jp?0x01u:0x07u,0x47u,3u)) return false;
    uint32_t hash=UINT32_C(2166136261);
    uint8_t v;
    for (unsigned i=0;i<94u;i++) {
        if (!read8(&h->bus,(uint16_t)((s->jp?0x4720u:0x4726u)+i),&v))
            return false;
        hash=hash_byte(hash,v);
    }
    if (hash!=(s->jp?UINT32_C(0x23ac58a3):UINT32_C(0x2e419367))) return false;
    static const uint8_t mapper_code[]={0x08,0x48,0x18,0x65,0,0x53,0x40,0x68,0x28,0x60};
    for (unsigned i=0;i<sizeof mapper_code;i++)
        if (!read8(&h->bus,(uint16_t)((s->jp?0x4505u:0x450bu)+i),&v) ||
            v!=mapper_code[i]) return false;
    *o=(TheronV1NativeGameDirection){.host=h,.audio=audio,.speed=speed,.jp=s->jp,
        .active=true,.caller_active=true,.mpr0=h->bus.mpr[0],.mpr1=h->bus.mpr[1],
        .mpr2=h->bus.mpr[2],.mpr6=h->bus.mpr[6],.entry_sp=(uint8_t)(h->cpu.sp-2u)};
    return true;
}
/* Resume the input consumer's RTS only for its authenticated IRQ caller.
 * The live stack and mapped JSR remain authoritative. */
bool theron_v1_native_game_direction_continue_irq_return(TheronV1NativeGameDirection *o)
{
    if (!o || !o->active || !o->caller_active || o->irq_return_active ||
        o->faulted || o->remaining_master || !o->host) return false;
    TheronV1SceneColdMappedBus *b=&o->host->bus;
    const TheronV1ColdCpu *c=&o->host->cpu;
    uint16_t raw;
    if (c->pc!=(o->jp?0x477du:0x4783u) ||
        c->sp!=(uint8_t)(o->entry_sp+2u) ||
        b->mpr[0]!=o->mpr0 || b->mpr[1]!=o->mpr1 ||
        b->mpr[2]!=o->mpr2 || b->mpr[6]!=(o->caller_mapped?o->caller_mpr6:o->mpr6) ||
        !stack_return(b,c,&raw) || raw!=(o->jp?0x434eu:0x4351u) ||
        !source_instruction(b,c->pc,0x60u,0,0,1u) ||
        !source_instruction(b,(uint16_t)(raw-2u),0x20u,
            o->jp?0x01u:0x07u,0x47u,3u)) return false;
    o->irq_return_active=true;
    return true;
}

/* Transfer ownership after the direction RTS and its clock time have
 * completed. The caller resumes at its original BRA with the popped frame
 * still in stack RAM. A second transfer is rejected. */
bool theron_v1_native_game_direction_continue_caller(TheronV1NativeGameDirection *o)
{
    if (!o || !o->active || !o->boundary || o->caller_active || o->faulted ||
        o->remaining_master || !o->host) return false;
    TheronV1SceneColdMappedBus *b=&o->host->bus;
    TheronV1ColdCpu c=o->host->cpu;
    uint16_t raw=o->jp?0x471fu:0x4725u;
    uint8_t low,high;
    if (b->mpr[0]!=o->mpr0 || b->mpr[1]!=o->mpr1 ||
        b->mpr[2]!=o->mpr2 || b->mpr[6]!=o->mpr6 ||
        c.pc!=(uint16_t)(raw+1u) || c.sp!=(uint8_t)(o->entry_sp+2u) ||
        !read8(b,(uint16_t)(0x2100u|(uint8_t)(c.sp-1u)),&low) ||
        !read8(b,(uint16_t)(0x2100u|c.sp),&high) ||
        (uint16_t)(low|((uint16_t)high<<8))!=raw ||
        !source_instruction(b,c.pc,0x80u,0x06u,0,2u)) return false;
    o->boundary=false;
    o->caller_active=true;
    return true;
}

/* The mapped $CC4D entry is a JSR, with the caller's raw return
 * address still on the hardware stack. Authenticate the live bank before
 * transferring to this bounded pending-input owner. */
bool theron_v1_native_game_direction_continue_pending(TheronV1NativeGameDirection *o)
{
    if (!o || !o->active || !o->caller_active || !o->caller_mapped ||
        o->pending_active || o->faulted || o->remaining_master || !o->host) return false;
    TheronV1SceneColdMappedBus *b=&o->host->bus;
    TheronV1ColdCpu c=o->host->cpu;
    uint16_t raw;
    if (c.pc!=0xcc4du || c.sp!=o->entry_sp || (c.p&0x2cu)!=4u ||
        b->mpr[0]!=o->mpr0 || b->mpr[1]!=o->mpr1 || b->mpr[2]!=o->mpr2 ||
        b->mpr[6]!=o->caller_mpr6 || !stack_return(b,&c,&raw) ||
        raw!=(o->jp?0x4774u:0x477au)) return false;
    uint32_t hash=UINT32_C(2166136261);
    for (unsigned i=0;i<0x33u;i++) {
        uint8_t v;
        if (!read8(b,(uint16_t)(0xcc4du+i),&v)) return false;
        hash=hash_byte(hash,v);
    }
    if (hash!=(o->jp?UINT32_C(0xd5c3e498):UINT32_C(0x0f0bbc58))) return false;
    o->pending_active=true;
    return true;
}

/* $CC80 receives the same live JSR frame as $CC4D. The source
 * compares the queue pointers before choosing a direction or stationary
 * update. The two update bodies remain separate handoffs. */
bool theron_v1_native_game_direction_continue_queue(TheronV1NativeGameDirection *o)
{
    if (!o || !o->active || !o->caller_active || !o->pending_active ||
        o->queue_active || o->faulted || o->remaining_master || !o->host) return false;
    TheronV1SceneColdMappedBus *b=&o->host->bus;
    TheronV1ColdCpu c=o->host->cpu;
    uint16_t raw;
    if (c.pc!=0xcc80u || c.sp!=o->entry_sp || (c.p&0x2cu)!=4u ||
        b->mpr[0]!=o->mpr0 || b->mpr[1]!=o->mpr1 || b->mpr[2]!=o->mpr2 ||
        b->mpr[6]!=o->caller_mpr6 || !stack_return(b,&c,&raw) ||
        raw!=(o->jp?0x4774u:0x477au)) return false;
    uint32_t hash=UINT32_C(2166136261);
    for (unsigned i=0;i<12u;i++) {
        uint8_t v;
        if (!read8(b,(uint16_t)(0xcc80u+i),&v)) return false;
        hash=hash_byte(hash,v);
    }
    if (hash!=UINT32_C(0x366735b0)) return false;
    o->pending_active=false;
    o->queue_active=true;
    return true;
}

/* The unequal queue selects $CC8C or $CC9E. Retain the live
 * caller frame and authenticate the complete rendering body. */
bool theron_v1_native_game_direction_continue_render(TheronV1NativeGameDirection *o)
{
    if (!o || !o->active || !o->queue_active || o->render_active ||
        o->faulted || o->remaining_master || !o->host) return false;
    TheronV1SceneColdMappedBus *b=&o->host->bus;
    TheronV1ColdCpu c=o->host->cpu;
    uint16_t raw;
    if ((c.pc!=0xcc8cu && c.pc!=0xcc9eu) || c.sp!=o->entry_sp ||
        (c.p&0x2cu)!=4u || b->mpr[0]!=o->mpr0 || b->mpr[1]!=o->mpr1 ||
        b->mpr[2]!=o->mpr2 || b->mpr[6]!=o->caller_mpr6 ||
        !stack_return(b,&c,&raw) || raw!=(o->jp?0x4774u:0x477au)) return false;
    uint32_t hash=UINT32_C(2166136261);
    for (unsigned i=0;i<0x63u;i++) {
        uint8_t v;
        if (!read8(b,(uint16_t)(0xcc8cu+i),&v)) return false;
        hash=hash_byte(hash,v);
    }
    if (hash!=(o->jp?UINT32_C(0x524c963f):UINT32_C(0xb8ea2f95))) return false;
    o->render_active=true;
    return true;
}

/* The in-range selector calls the original divide helper with A=9,
 * X=$C7>>2 and Y=0. Its scratch bytes and flags remain live. */
bool theron_v1_native_game_direction_continue_divide(TheronV1NativeGameDirection *o)
{
    if (!o || !o->active || !o->render_active || !o->queue_active ||
        o->divide_active || o->faulted || o->remaining_master || !o->host) return false;
    TheronV1SceneColdMappedBus *b=&o->host->bus;
    TheronV1ColdCpu c=o->host->cpu;
    uint16_t raw;
    uint8_t lo,hi;
    if (c.pc!=(o->jp?0x5a74u:0x5a76u) || c.sp!=(uint8_t)(o->entry_sp-4u) ||
        c.a!=9u || c.x>=36u || c.y!=0 || (c.p&0x2cu)!=4u ||
        b->mpr[0]!=o->mpr0 || b->mpr[1]!=o->mpr1 || b->mpr[2]!=o->mpr2 ||
        b->mpr[6]!=o->caller_mpr6 || !stack_return(b,&c,&raw) || raw!=0xccc5u ||
        !read8(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+5u)),&lo) ||
        !read8(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+6u)),&hi) ||
        (uint16_t)(lo|((uint16_t)hi<<8))!=(o->jp?0x4774u:0x477au))
        return false;
    uint32_t hash=UINT32_C(2166136261);
    for (unsigned i=0;i<73u;i++) {
        uint8_t v;
        if (!read8(b,(uint16_t)(c.pc+i),&v)) return false;
        hash=hash_byte(hash,v);
    }
    if (hash!=UINT32_C(0x79b015c8)) return false;
    o->divide_active=true;
    return true;
}

/* Execute source-translated direction instructions against the live bus.
 * The caller resumes after RTS and master-clock advancement is resumable. */
TheronV1NativeGameDirectionResult theron_v1_native_game_direction_step(
    TheronV1NativeGameDirection *o,uint64_t budget)
{
    if (!o || !o->active || o->faulted || !o->host || !o->audio ||
        !o->host->bound || !o->host->bus.bound) return THERON_GAME_DIRECTION_ERROR;
    TheronV1SceneColdMappedBus *b=&o->host->bus;
    if (b->mpr[0]!=o->mpr0 || b->mpr[1]!=o->mpr1 ||
        b->mpr[2]!=o->mpr2 || b->mpr[6]!=(o->caller_mapped?o->caller_mpr6:o->mpr6) ||
        (o->render_mapped && b->mpr[3]!=o->render_mpr3)) goto fail;
    if (o->audio->line->between_frames) return THERON_GAME_DIRECTION_FRAME;
    if (o->remaining_master) {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
            o->audio,o->remaining_master,budget,&used);
        o->remaining_master-=used;
        if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_GAME_DIRECTION_FRAME;
        if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fail;
        if (o->remaining_master) return THERON_GAME_DIRECTION_STEP;
    }
    TheronV1ColdCpu c=o->host->cpu;
    /* The caller owns the next instruction. The RTS and its clock time
     * have completed before exposing this boundary. */
    if (o->boundary) {
        uint16_t raw=o->jp?0x471fu:0x4725u;
        uint8_t low,high;
        if (c.pc!=(uint16_t)(raw+1u) || c.sp!=(uint8_t)(o->entry_sp+2u) ||
            !read8(b,(uint16_t)(0x2100u|((uint8_t)(c.sp-1u))),&low) ||
            !read8(b,(uint16_t)(0x2100u|c.sp),&high) ||
            (uint16_t)(low|((uint16_t)high<<8))!=raw ||
            !source_instruction(b,c.pc,0x80u,0x06u,0,2u)) goto fail;
        return THERON_GAME_DIRECTION_RETURN;
    }
    if (o->irq_return_active && c.pc==(o->jp?0x434fu:0x4352u)) {
        if (c.sp!=(uint8_t)(o->entry_sp+4u)) goto fail;
        return THERON_GAME_DIRECTION_IRQ_RETURN;
    }
    if (o->caller_active) {
        uint16_t ret=o->jp?0x4774u:0x477au,raw;
        if (c.pc==0xcc4du && !o->pending_active) {
            if (c.sp!=o->entry_sp || !stack_return(b,&c,&raw) || raw!=ret)
                goto fail;
            return THERON_GAME_DIRECTION_CALLER_CALL;
        }
        if (o->pending_active && c.pc==0xcc80u) {
            if (c.sp!=o->entry_sp || !stack_return(b,&c,&raw) || raw!=ret ||
                !source_instruction(b,c.pc,0xaeu,0x09u,0x29u,3u)) goto fail;
            return THERON_GAME_DIRECTION_PENDING_QUEUE;
        }
        if (o->queue_active && !o->render_active && (c.pc==0xcc8cu || c.pc==0xcc9eu)) {
            if (c.sp!=o->entry_sp || !stack_return(b,&c,&raw) || raw!=ret)
                goto fail;
            return c.pc==0xcc8cu ? THERON_GAME_DIRECTION_QUEUE_DIRECTION :
                THERON_GAME_DIRECTION_QUEUE_STILL;
        }
        if (o->render_active && !o->divide_active && c.pc==(o->jp?0x5a74u:0x5a76u)) {
            if (c.sp!=(uint8_t)(o->entry_sp-4u) || !stack_return(b,&c,&raw) ||
                raw!=0xccc5u) goto fail;
            return THERON_GAME_DIRECTION_RENDER_DIVIDE;
        }
        if (!o->irq_return_active && c.pc==(o->jp?0x477du:0x4783u)) {
            if (c.sp!=(uint8_t)(o->entry_sp+2u) ||
                !source_instruction(b,c.pc,0x60u,0,0,1u)) goto fail;
            return THERON_GAME_DIRECTION_CALLER_RETURN;
        }
    }
    unsigned off=(uint16_t)(c.pc-entry(o->jp));
    unsigned moff=(uint16_t)(c.pc-(o->caller_active && !o->render_active?
        (o->jp?0x4505u:0x450bu):mapper(o->jp)));
    unsigned delta=o->jp?0u:14u;
    if (c.pc==(uint16_t)(0xd312u+delta) && !direction_frame(b,&c,delta,false))
        goto fail;
    if (c.pc==(uint16_t)(0xd4ecu+delta) || c.pc==(uint16_t)(0xd515u+delta)) {
        if (!check_frame(b,&c,delta)) goto fail;
    }
    if (c.pc==(uint16_t)(0xd419u+delta) || c.pc==(uint16_t)(0xd3f9u+delta) ||
        c.pc==(uint16_t)(0xd417u+delta) || c.pc==(uint16_t)(0xd407u+delta)) {
        uint16_t raw;
        if (!stack_return(b,&c,&raw)) goto fail;
        if (raw==(uint16_t)(0xd3e0u+delta) || raw==(uint16_t)(0xd3f0u+delta)) {
            TheronV1ColdCpu outer=c;
            outer.sp=(uint8_t)(outer.sp+2u);
            if (!direction_frame(b,&outer,delta,false)) goto fail;
        } else if (c.pc!=(uint16_t)(0xd419u+delta) ||
                   !direction_frame(b,&c,delta,false)) goto fail;
    }
    if (c.pc==(uint16_t)(0xd479u+delta) || c.pc==(uint16_t)(0xd48eu+delta) ||
        c.pc==(uint16_t)(0xd4a3u+delta) || c.pc==(uint16_t)(0xd4e9u+delta) ||
        c.pc==(uint16_t)(0xd4ebu+delta)) {
        if (!collision_frame(b,&c,delta)) goto fail;
    }
    if (c.pc==(uint16_t)(0xd4b6u+delta) || c.pc==(uint16_t)(0xd4bcu+delta) ||
        c.pc==(uint16_t)(0xd4c7u+delta) || c.pc==(uint16_t)(0xd4d2u+delta) ||
        c.pc==(uint16_t)(0xd4deu+delta)) {
        TheronV1ColdCpu outer=c;
        outer.sp=(uint8_t)(outer.sp+1u); /* saved A from $D4AE/$D4C8 */
        if (!collision_frame(b,&outer,delta)) goto fail;
    }
    if (c.pc==(uint16_t)(0xd4e6u+delta) && !collision_frame(b,&c,delta))
        goto fail;
    if (c.pc==(uint16_t)(0xd3c8u+delta) && !direction_frame(b,&c,delta,false))
        goto fail;
    if ((c.pc==(uint16_t)(0xd407u+delta) || c.pc==(uint16_t)(0xd411u+delta) ||
         c.pc==(uint16_t)(0xd414u+delta) || c.pc==(uint16_t)(0xd416u+delta)) &&
        !post_frame(b,&c,delta)) goto fail;
    if (c.pc==(uint16_t)(0xd40eu+delta) || c.pc==(uint16_t)(0xd410u+delta) ||
        c.pc==(uint16_t)(0xd413u+delta)) {
        TheronV1ColdCpu outer=c;
        outer.sp=(uint8_t)(outer.sp+1u); /* saved X from $D407 */
        if (!post_frame(b,&outer,delta)) goto fail;
    }
    if (c.pc==(uint16_t)(0xd408u+delta) || c.pc==(uint16_t)(0xd40bu+delta)) {
        uint8_t saved;
        TheronV1ColdCpu outer=c;
        if (!read8(b,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&saved) || saved!=c.x)
            goto fail;
        outer.sp=(uint8_t)(outer.sp+1u);
        if (!post_frame(b,&outer,delta)) goto fail;
    }
    if (c.pc==(uint16_t)(0xd328u+delta) || c.pc==(uint16_t)(0xd3bcu+delta) ||
        c.pc==(uint16_t)(0xd3abu+delta) || c.pc==(uint16_t)(0xd41au+delta) ||
        c.pc==(uint16_t)(0xd388u+delta) || c.pc==(uint16_t)(0xd3bfu+delta) ||
        c.pc==(uint16_t)(0xd397u+delta) || c.pc==(uint16_t)(0xd43au+delta)) {
        if (!direction_frame(b,&c,delta,false)) goto fail;
    }
    if (c.pc==(uint16_t)(0xd588u+delta) || c.pc==(uint16_t)(0xd5a6u+delta)) {
        uint16_t raw;
        if (!stack_return(b,&c,&raw)) goto fail;
        TheronV1ColdCpu outer=c;
        outer.sp=(uint8_t)(outer.sp+2u);
        if (raw==(uint16_t)(0xd506u+delta)) {
            if (!check_frame(b,&outer,delta)) goto fail;
        } else if (raw==(uint16_t)(0xd531u+delta)) {
            if (!check_frame(b,&outer,delta)) goto fail;
        } else if (raw==(uint16_t)(0xd439u+delta)) {
            if (!direction_frame(b,&outer,delta,false)) goto fail;
        } else goto fail;
    }
    if ((c.pc==(uint16_t)(0xd514u+delta) || c.pc==(uint16_t)(0xd580u+delta) ||
         c.pc==(uint16_t)(0xd587u+delta)) && !check_frame(b,&c,delta))
        goto fail;
    if (c.pc==(uint16_t)(0xd2f8u+delta)) {
        uint16_t raw;
        if (c.sp!=o->entry_sp || !stack_return(b,&c,&raw) ||
            raw!=(o->jp?0x471fu:0x4725u) ||
            !source_instruction(b,(uint16_t)(raw+1u),0x80u,0x06u,0,2u)) goto fail;
    }
    unsigned display_off=(uint16_t)(c.pc-(0xd5c1u+delta));
    unsigned refresh_off=(uint16_t)(c.pc-(0xd2f9u+delta));
    unsigned sub_off=(uint16_t)(c.pc-(0xd312u+delta));
    unsigned reset_off=(uint16_t)(c.pc-(0xd440u+delta));
    unsigned callee_off=(uint16_t)(c.pc-(0xd4ecu+delta));
    unsigned helper_off=(uint16_t)(c.pc-(0xd588u+delta));
    unsigned post_off=(uint16_t)(c.pc-(0xd328u+delta));
    unsigned search_tail=(uint16_t)(c.pc-(0xd4bcu+delta));
    unsigned search_more=(uint16_t)(c.pc-(0xd4a3u+delta));
    unsigned search_off=(uint16_t)(c.pc-(0xd48eu+delta));
    unsigned search_end=(uint16_t)(c.pc-(0xd4e9u+delta));
    unsigned collision_off=(uint16_t)(c.pc-(0xd479u+delta));
    unsigned handler_off=(uint16_t)(c.pc-(0xd3bcu+delta));
    unsigned mode_off=(uint16_t)(c.pc-(0xd419u+delta));
    unsigned dispatch_off=(uint16_t)(c.pc-(0xd3c8u+delta));
    unsigned table_off=(uint16_t)(c.pc-(0xd515u+delta));
    unsigned caller_off=(uint16_t)(c.pc-(o->jp?0x4720u:0x4726u));
    unsigned pending_off=(uint16_t)(c.pc-0xcc4du);
    if (caller_off<94u && !o->caller_active) goto fail;
    if (pending_off<0x33u && !o->pending_active) goto fail;
    unsigned queue_off=(uint16_t)(c.pc-0xcc80u);
    unsigned divide_off=(uint16_t)(c.pc-(o->jp?0x5a74u:0x5a76u));
    if (divide_off<73u && !o->divide_active) goto fail;
    unsigned render_off=(uint16_t)(c.pc-0xcc8cu);
    if (render_off<0x63u && !o->render_active && !(o->queue_active && c.pc==0xcceeu)) goto fail;
    if ((queue_off<12u || c.pc==0xcceeu) && !o->queue_active) goto fail;
    if (!(o->divide_active && divide_off<73u) &&
        !(o->render_active && render_off<0x63u) &&
        !(o->queue_active && (queue_off<12u || c.pc==0xcceeu)) &&
        pending_off>=0x33u && caller_off>=94u && table_off>=115u && dispatch_off>=82u && off>0x8du && moff>=10u && post_off>=148u && handler_off>=12u &&
        collision_off>=21u && search_off>=21u && search_more>=25u && search_tail>=45u && search_end>=3u &&
        mode_off>=39u && display_off>=85u && refresh_off>=25u &&
        sub_off>=22u && reset_off>=45u && callee_off>=41u && helper_off>=31u)
        goto fail;
    if (c.p&0x28u) goto fail;
    uint64_t ratio=o->speed==THERON_CPU_CLOCK_HIGH?3u:12u;
    if (!theron_v1_host_line_clock_can_advance(o->audio->line,7u*ratio,budget)) goto fail;
    TheronV1AdpcmSchedule probe=*o->audio->audio;
    if (theron_v1_adpcm_schedule_advance(&probe,7u*ratio)!=THERON_V1_ADPCM_ADVANCE_OK)
        goto fail;
    uint8_t v=0; unsigned cycles=0;
    /* Source-translated dispatch. Each label is an authenticated instruction
     * boundary in the original regional listing. No opcode is decoded.
     * Operands are pinned here and checked against the live mapped bytes. */
    uint16_t key=c.pc;
    if (o->divide_active && divide_off<73u) key=(uint16_t)(0x5a74u+divide_off);
    else if (o->render_active && render_off<0x63u) key=c.pc;
    else if (o->queue_active && (queue_off<12u || c.pc==0xcceeu)) key=c.pc;
    else if (o->pending_active && pending_off<0x33u) key=c.pc;
    else if (o->caller_active && !o->render_active && moff<10u) key=(uint16_t)(key-(o->jp?0x1eu:0x24u));
    else if (!o->jp) {
        if (o->caller_active && caller_off<94u) key=(uint16_t)(key-6u);
        else if (key>=0x44edu && key<0x44f7u) key=(uint16_t)(key-6u);
        else key=(uint16_t)(key-14u);
    }
    uint8_t op=0,lo=0,hi=0;
    uint16_t addr=0;
    switch (key) {
    case 0x5a74u: /* cmp #0x00 */
        op=0xc9u; lo=0x00u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0x5a76u: /* beq 0x5aba */
        op=0xf0u; lo=0x42u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0x5a78u: /* sty 0x0d */
        op=0x84u; lo=0x0du; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_84;
    case 0x5a7au: /* ldy #0xff */
        op=0xa0u; lo=0xffu; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a0;
    case 0x5a7cu: /* sty 0x13 */
        op=0x84u; lo=0x13u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_84;
    case 0x5a7eu: /* CLY */
        op=0xc2u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c2;
    case 0x5a7fu: /* cmp 0x0d */
        op=0xc5u; lo=0x0du; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c5;
    case 0x5a81u: /* bcc 0x5a85 */
        op=0x90u; lo=0x02u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_90;
    case 0x5a83u: /* bne 0x5a8b */
        op=0xd0u; lo=0x06u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0x5a85u: /* iny  */
        op=0xc8u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c8;
    case 0x5a86u: /* asl a */
        op=0x0au; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_0a;
    case 0x5a87u: /* asl 0x13 */
        op=0x06u; lo=0x13u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_06;
    case 0x5a89u: /* bra 0x5a7f */
        op=0x80u; lo=0xf4u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_80;
    case 0x5a8bu: /* sta 0x11 */
        op=0x85u; lo=0x11u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0x5a8du: /* phy  */
        op=0x5au; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_5a;
    case 0x5a8eu: /* tya  */
        op=0x98u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_98;
    case 0x5a8fu: /* clc  */
        op=0x18u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_18;
    case 0x5a90u: /* adc #0x08 */
        op=0x69u; lo=0x08u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_69;
    case 0x5a92u: /* tay  */
        op=0xa8u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a8;
    case 0x5a93u: /* lda 0x0d */
        op=0xa5u; lo=0x0du; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a5;
    case 0x5a95u: /* SAX */
        op=0x22u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_22;
    case 0x5a96u: /* asl a */
        op=0x0au; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_0a;
    case 0x5a97u: /* SAX */
        op=0x22u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_22;
    case 0x5a98u: /* rol a */
        op=0x2au; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_2a;
    case 0x5a99u: /* bcs 0x5a9f */
        op=0xb0u; lo=0x04u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b0;
    case 0x5a9bu: /* cmp 0x11 */
        op=0xc5u; lo=0x11u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c5;
    case 0x5a9du: /* bcc 0x5aa2 */
        op=0x90u; lo=0x03u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_90;
    case 0x5a9fu: /* sbc 0x11 */
        op=0xe5u; lo=0x11u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_e5;
    case 0x5aa1u: /* inx  */
        op=0xe8u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_e8;
    case 0x5aa2u: /* dey  */
        op=0x88u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_88;
    case 0x5aa3u: /* bne 0x5a95 */
        op=0xd0u; lo=0xf0u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0x5aa5u: /* sta 0x0d */
        op=0x85u; lo=0x0du; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0x5aa7u: /* and 0x13 */
        op=0x25u; lo=0x13u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_25;
    case 0x5aa9u: /* ply  */
        op=0x7au; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_7a;
    case 0x5aaau: /* beq 0x5ab0 */
        op=0xf0u; lo=0x04u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0x5aacu: /* lsr a */
        op=0x4au; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4a;
    case 0x5aadu: /* dey  */
        op=0x88u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_88;
    case 0x5aaeu: /* bne 0x5aac */
        op=0xd0u; lo=0xfcu; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0x5ab0u: /* sta 0x0b */
        op=0x85u; lo=0x0bu; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0x5ab2u: /* lda 0x13 */
        op=0xa5u; lo=0x13u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a5;
    case 0x5ab4u: /* eor #0xff */
        op=0x49u; lo=0xffu; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_49;
    case 0x5ab6u: /* and 0x0d */
        op=0x25u; lo=0x0du; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_25;
    case 0x5ab8u: /* tay  */
        op=0xa8u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a8;
    case 0x5ab9u: /* rts  */
        op=0x60u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_60;
    case 0x5abau: /* tax  */
        op=0xaau; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_aa;
    case 0x5abbu: /* tay  */
        op=0xa8u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a8;
    case 0x5abcu: /* rts  */
        op=0x60u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_60;
    case 0xcc8cu: /* lsr a */
        op=0x4au; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4a;
    case 0xcc8du: /* lsr a */
        op=0x4au; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4a;
    case 0xcc8eu: /* lsr a */
        op=0x4au; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4a;
    case 0xcc8fu: /* lsr a */
        op=0x4au; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4a;
    case 0xcc90u: /* tay  */
        op=0xa8u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a8;
    case 0xcc91u: /* lda #0x03 */
        op=0xa9u; lo=0x03u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a9;
    case 0xcc93u: /* jsr 0x44e7 */
        op=0x20u; lo=(o->jp?0xe7u:0xedu); hi=0x44u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_20;
    case 0xcc96u: /* lda 0x7a10, y */
        op=0xb9u; lo=(o->jp?0x10u:0x1eu); hi=0x7au;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b9;
    case 0xcc99u: /* sta 0x2904, x */
        op=0x9du; lo=0x04u; hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_9d;
    case 0xcc9cu: /* bra 0xcce5 */
        op=0x80u; lo=0x47u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_80;
    case 0xcc9eu: /* ldy #0x53 */
        op=0xa0u; lo=0x53u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a0;
    case 0xcca0u: /* lda 0xcb */
        op=0xa5u; lo=0xcbu; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a5;
    case 0xcca2u: /* cmp #0x04 */
        op=0xc9u; lo=0x04u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xcca4u: /* beq 0xccac */
        op=0xf0u; lo=0x06u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xcca6u: /* ldy #0x54 */
        op=0xa0u; lo=0x54u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a0;
    case 0xcca8u: /* cmp #0x08 */
        op=0xc9u; lo=0x08u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xccaau: /* bne 0xccd1 */
        op=0xd0u; lo=0x25u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0xccacu: /* phy  */
        op=0x5au; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_5a;
    case 0xccadu: /* lda 0xc9 */
        op=0xa5u; lo=0xc9u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a5;
    case 0xccafu: /* lsr a */
        op=0x4au; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4a;
    case 0xccb0u: /* lsr a */
        op=0x4au; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4a;
    case 0xccb1u: /* lsr a */
        op=0x4au; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4a;
    case 0xccb2u: /* cmp #0x04 */
        op=0xc9u; lo=0x04u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xccb4u: /* bcs 0xccce */
        op=0xb0u; lo=0x18u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b0;
    case 0xccb6u: /* lda 0xc7 */
        op=0xa5u; lo=0xc7u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a5;
    case 0xccb8u: /* lsr a */
        op=0x4au; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4a;
    case 0xccb9u: /* lsr a */
        op=0x4au; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4a;
    case 0xccbau: /* cmp #0x24 */
        op=0xc9u; lo=0x24u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xccbcu: /* bcs 0xccce */
        op=0xb0u; lo=0x10u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b0;
    case 0xccbeu: /* phx  */
        op=0xdau; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_da;
    case 0xccbfu: /* tax  */
        op=0xaau; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_aa;
    case 0xccc0u: /* CLY */
        op=0xc2u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c2;
    case 0xccc1u: /* lda #0x09 */
        op=0xa9u; lo=0x09u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a9;
    case 0xccc3u: /* jsr 0x5a74 */
        op=0x20u; lo=(o->jp?0x74u:0x76u); hi=0x5au;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_20;
    case 0xccc6u: /* txa  */
        op=0x8au; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8a;
    case 0xccc7u: /* clc  */
        op=0x18u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_18;
    case 0xccc8u: /* adc #0x07 */
        op=0x69u; lo=0x07u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_69;
    case 0xcccau: /* plx  */
        op=0xfau; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_fa;
    case 0xcccbu: /* ply  */
        op=0x7au; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_7a;
    case 0xccccu: /* bra 0xccd8 */
        op=0x80u; lo=0x0au; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_80;
    case 0xccceu: /* pla  */
        op=0x68u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_68;
    case 0xcccfu: /* bra 0xccd8 */
        op=0x80u; lo=0x07u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_80;
    case 0xccd1u: /* and #0x01 */
        op=0x29u; lo=0x01u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_29;
    case 0xccd3u: /* beq 0xccee */
        op=0xf0u; lo=0x19u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xccd5u: /* lda 0x2911 */
        op=0xadu; lo=0x11u; hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xccd8u: /* sta 0x2904, x */
        op=0x9du; lo=0x04u; hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_9d;
    case 0xccdbu: /* lda 0xc7 */
        op=0xa5u; lo=0xc7u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a5;
    case 0xccddu: /* sta 0x28fc, x */
        op=0x9du; lo=0xfcu; hi=0x28u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_9d;
    case 0xcce0u: /* lda 0xc9 */
        op=0xa5u; lo=0xc9u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a5;
    case 0xcce2u: /* sta 0x2900, x */
        op=0x9du; lo=0x00u; hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_9d;
    case 0xcce5u: /* inx  */
        op=0xe8u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_e8;
    case 0xcce6u: /* cpx #0x04 */
        op=0xe0u; lo=0x04u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_e0;
    case 0xcce8u: /* bcc 0xcceb */
        op=0x90u; lo=0x01u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_90;
    case 0xcceau: /* CLX */
        op=0x82u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_82;
    case 0xccebu: /* stx 0x2909 */
        op=0x8eu; lo=0x09u; hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8e;
    case 0xcceeu: /* rts  */
        op=0x60u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_60;
    case 0xcc80u:
        op=0xaeu; lo=0x09u; hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=0x2909u; goto translated_ad;
    case 0xcc83u:
        op=0xecu; lo=0x08u; hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=0x2908u; goto translated_ec;
    case 0xcc86u:
        op=0xf0u; lo=0x66u;
        if (!source_instruction(b,c.pc,op,lo,0,2u)) goto fail;
        goto translated_f0;
    case 0xcc88u:
        op=0xa5u; lo=0xcdu;
        if (!source_instruction(b,c.pc,op,lo,0,2u)) goto fail;
        goto translated_a5;
    case 0xcc8au:
        op=0xf0u; lo=0x12u;
        if (!source_instruction(b,c.pc,op,lo,0,2u)) goto fail;
        goto translated_f0;
    case 0xcc4du: /* lda 0x2e06 */
        op=0xadu; lo=(o->jp?0x06u:0x07u); hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xcc50u: /* beq 0xcc80 */
        op=0xf0u; lo=0x2eu; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xcc52u: /* lda 0xcb */
        op=0xa5u; lo=0xcbu; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a5;
    case 0xcc54u: /* and #0x01 */
        op=0x29u; lo=0x01u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_29;
    case 0xcc56u: /* bne 0xcc7f */
        op=0xd0u; lo=0x27u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0xcc58u: /* lda 0x2e02 */
        op=0xadu; lo=(o->jp?0x02u:0x03u); hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xcc5bu: /* beq 0xcc62 */
        op=0xf0u; lo=0x05u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xcc5du: /* inc 0x2e03 */
        op=0xeeu; lo=(o->jp?0x03u:0x04u); hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ee;
    case 0xcc60u: /* bra 0xcc6a */
        op=0x80u; lo=0x08u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_80;
    case 0xcc62u: /* lda 0x2e04 */
        op=0xadu; lo=(o->jp?0x04u:0x05u); hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xcc65u: /* beq 0xcc7f */
        op=0xf0u; lo=0x18u; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xcc67u: /* inc 0x2e05 */
        op=0xeeu; lo=(o->jp?0x05u:0x06u); hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ee;
    case 0xcc6au: /* inc 0x2922 */
        op=0xeeu; lo=0x22u; hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ee;
    case 0xcc6du: /* inc 0x2923 */
        op=0xeeu; lo=0x23u; hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ee;
    case 0xcc70u: /* lda 0x2e06 */
        op=0xadu; lo=(o->jp?0x06u:0x07u); hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xcc73u: /* sta 0x2e7a */
        op=0x8du; lo=(o->jp?0x7au:0x7bu); hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xcc76u: /* lda 0x2e07 */
        op=0xadu; lo=(o->jp?0x07u:0x08u); hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xcc79u: /* sta 0x2e3a */
        op=0x8du; lo=(o->jp?0x3au:0x3bu); hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xcc7cu: /* stz 0x2e06 */
        op=0x9cu; lo=(o->jp?0x06u:0x07u); hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_9c;
    case 0xcc7fu: /* rts  */
        op=0x60u; lo=0; hi=0;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_60;
    case 0x4720u: /* bra 0x4728 */
        op=0x80u; lo=0x06u; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_80;
    case 0x4722u: /* stz 0x2920 */
        op=0x9cu; lo=0x20u; hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_9c;
    case 0x4725u: /* stz 0x2921 */
        op=0x9cu; lo=0x21u; hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_9c;
    case 0x4728u: /* lda 0x28b8 */
        op=0xadu; lo=0xb8u; hi=0x28u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0x472bu: /* and #0x02 */
        op=0x29u; lo=0x02u; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_29;
    case 0x472du: /* beq 0x4742 */
        op=0xf0u; lo=0x13u; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0x472fu: /* lda 0x28b8 */
        op=0xadu; lo=0xb8u; hi=0x28u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0x4732u: /* and #0xf0 */
        op=0x29u; lo=0xf0u; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_29;
    case 0x4734u: /* beq 0x4742 */
        op=0xf0u; lo=0x0cu; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0x4736u: /* sta 0xcd */
        op=0x85u; lo=0xcdu; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0x4738u: /* lda 0x290c */
        op=0xadu; lo=0x0cu; hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0x473bu: /* bne 0x4775 */
        op=0xd0u; lo=0x38u; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0x473du: /* inc 0x290c */
        op=0xeeu; lo=0x0cu; hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ee;
    case 0x4740u: /* bra 0x475c */
        op=0x80u; lo=0x1au; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_80;
    case 0x4742u: /* stz 0x290c */
        op=0x9cu; lo=0x0cu; hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_9c;
    case 0x4745u: /* stz 0xcd */
        op=0x64u; lo=0xcdu; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_64;
    case 0x4747u: /* lda 0x291d */
        op=0xadu; lo=0x1du; hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0x474au: /* and #0x0d */
        op=0x29u; lo=0x0du; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_29;
    case 0x474cu: /* sta 0xc5 */
        op=0x85u; lo=0xc5u; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0x474eu: /* lda 0x28b8 */
        op=0xadu; lo=0xb8u; hi=0x28u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0x4751u: /* and #0x0d */
        op=0x29u; lo=0x0du; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_29;
    case 0x4753u: /* ldx 0x2e06 */
        op=0xaeu; lo=(o->jp?0x06u:0x07u); hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ae;
    case 0x4756u: /* bne 0x475c */
        op=0xd0u; lo=0x04u; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0x4758u: /* cmp 0xc5 */
        op=0xc5u; lo=0xc5u; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c5;
    case 0x475au: /* beq 0x4775 */
        op=0xf0u; lo=0x19u; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0x475cu: /* sta 0xcb */
        op=0x85u; lo=0xcbu; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0x475eu: /* lda 0x2eba */
        op=0xadu; lo=(o->jp?0xbau:0xbbu); hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0x4761u: /* lsr a */
        op=0x4au; lo=0x00u; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4a;
    case 0x4762u: /* lda 0x2e3a */
        op=0xadu; lo=(o->jp?0x3au:0x3bu); hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0x4765u: /* ror a */
        op=0x6au; lo=0x00u; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_6a;
    case 0x4766u: /* sta 0xc7 */
        op=0x85u; lo=0xc7u; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0x4768u: /* lda 0x2e7a */
        op=0xadu; lo=(o->jp?0x7au:0x7bu); hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0x476bu: /* sta 0xc9 */
        op=0x85u; lo=0xc9u; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0x476du: /* lda #0x05 */
        op=0xa9u; lo=0x05u; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a9;
    case 0x476fu: /* jsr 0x4505 */
        op=0x20u; lo=(o->jp?0x05u:0x0bu); hi=0x45u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_20;
    case 0x4772u: /* jsr 0xcc4d */
        op=0x20u; lo=0x4du; hi=0xccu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_20;
    case 0x4775u: /* lda 0x28b8 */
        op=0xadu; lo=0xb8u; hi=0x28u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0x4778u: /* and #0x0d */
        op=0x29u; lo=0x0du; hi=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_29;
    case 0x477du: /* rts (US $4783) */
        if (!o->caller_active || c.sp!=(uint8_t)(o->entry_sp+2u) ||
            !source_instruction(b,c.pc,0x60u,0,0,1u)) goto fail;
        goto translated_60;
    case 0x477au: /* sta 0x291d */
        op=0x8du; lo=0x1du; hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xd515u:
        op=0x0au;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_0a;
    case 0xd516u:
        op=0xaau;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_aa;
    case 0xd517u:
        op=0xbdu;
        lo=(o->jp ? 0xceu : 0xdcu);
        hi=0x77u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_bd;
    case 0xd51au:
        op=0x85u;
        lo=0xc5u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0xd51cu:
        op=0xbdu;
        lo=(o->jp ? 0xcfu : 0xddu);
        hi=0x77u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_bd;
    case 0xd51fu:
        op=0x85u;
        lo=0xc6u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0xd521u:
        op=0xa0u;
        lo=0x01u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a0;
    case 0xd523u:
        op=0xb1u;
        lo=0xc5u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b1;
    case 0xd525u:
        op=0x85u;
        lo=0xc7u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0xd527u:
        op=0xc8u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c8;
    case 0xd528u:
        op=0xb1u;
        lo=0xc5u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b1;
    case 0xd52au:
        op=0xc9u;
        lo=0xfeu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xd52cu:
        op=0xd0u;
        lo=0x06u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0xd52eu:
        op=0xa2u;
        lo=0x0cu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a2;
    case 0xd530u:
        op=0x44u;
        lo=0x56u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_44;
    case 0xd532u:
        op=0xa0u;
        lo=0x02u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a0;
    case 0xd534u:
        op=0x85u;
        lo=0xc8u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0xd536u:
        op=0xaeu;
        lo=0x0eu;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ae;
    case 0xd539u:
        op=0xc8u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c8;
    case 0xd53au:
        op=0xb1u;
        lo=0xc5u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b1;
    case 0xd53cu:
        op=0x85u;
        lo=0xc9u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0xd53eu:
        op=0xc8u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c8;
    case 0xd53fu:
        op=0xb1u;
        lo=0xc5u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b1;
    case 0xd541u:
        op=0x85u;
        lo=0xcau;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0xd543u:
        op=0xc8u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c8;
    case 0xd544u:
        op=0xb1u;
        lo=0xc5u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b1;
    case 0xd546u:
        op=0xf0u;
        lo=0x3fu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xd548u:
        op=0xc9u;
        lo=0xffu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xd54au:
        op=0xf0u;
        lo=0xedu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xd54cu:
        op=0xe0u;
        lo=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_e0;
    case 0xd54eu:
        op=0xd0u;
        lo=0x31u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0xd550u:
        op=0xc8u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c8;
    case 0xd551u:
        op=0xc8u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c8;
    case 0xd552u:
        op=0xb1u;
        lo=0xc5u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b1;
    case 0xd554u:
        op=0x30u;
        lo=0x31u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_30;
    case 0xd556u:
        op=0x48u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_48;
    case 0xd557u:
        op=0x88u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_88;
    case 0xd558u:
        op=0xb1u;
        lo=0xc5u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b1;
    case 0xd55au:
        op=0x85u;
        lo=0xcdu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0xd55cu:
        op=0x0au;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_0a;
    case 0xd55du:
        op=0x8du;
        lo=(o->jp ? 0x3au : 0x3bu);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xd560u:
        op=0x08u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_08;
    case 0xd561u:
        op=0xadu;
        lo=(o->jp ? 0xbau : 0xbbu);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xd564u:
        op=0x4au;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4a;
    case 0xd565u:
        op=0x28u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_28;
    case 0xd566u:
        op=0x2au;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_2a;
    case 0xd567u:
        op=0x8du;
        lo=(o->jp ? 0xbau : 0xbbu);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xd56au:
        op=0x88u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_88;
    case 0xd56bu:
        op=0xb1u;
        lo=0xc5u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b1;
    case 0xd56du:
        op=0x8du;
        lo=0x11u;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xd570u:
        op=0x68u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_68;
    case 0xd571u:
        op=0xc9u;
        lo=0x40u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xd573u:
        op=0x08u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_08;
    case 0xd574u:
        op=0x0au;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_0a;
    case 0xd575u:
        op=0x28u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_28;
    case 0xd576u:
        op=0x6au;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_6a;
    case 0xd577u:
        op=0xc2u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c2;
    case 0xd578u:
        op=0x18u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_18;
    case 0xd579u:
        op=0x71u;
        lo=0xc5u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_71;
    case 0xd57bu:
        op=0x8du;
        lo=(o->jp ? 0x7au : 0x7bu);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xd57eu:
        op=0xa9u;
        lo=0x01u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a9;
    case 0xd580u:
        op=0x60u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_60;
    case 0xd581u:
        op=0xc8u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c8;
    case 0xd582u:
        op=0xc8u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c8;
    case 0xd583u:
        op=0xc8u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c8;
    case 0xd584u:
        op=0xcau;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ca;
    case 0xd585u:
        op=0x80u;
        lo=0xbdu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_80;
    case 0xd587u:
        op=0x60u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_60;

    case 0xd40eu:
        op=0xd0u; lo=0x03u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        goto translated_d0;
    case 0xd410u:
    case 0xd413u:
        op=0xfau;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        goto translated_fa;
    case 0xd411u:
        op=0x80u; lo=0xe6u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        goto translated_80;
    case 0xd414u:
        op=0xa9u; lo=0x01u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        goto translated_a9;
    case 0xd416u:
        op=0x60u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        goto translated_60;
    case 0xd407u:
        op=0xdau;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        goto translated_da;
    case 0xd408u:
        op=0x8du; lo=0x0du; hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xd40bu:
        op=0x20u; lo=(o->jp ? 0x79u : 0x87u); hi=0xd4u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_20;
    case 0xd3c8u:
        op=0x73u;
        lo=0x0du;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_73;
    case 0xd3cfu:
        op=0xadu;
        lo=0xb8u;
        hi=0x28u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xd3d2u:
        op=0x4au;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4a;
    case 0xd3d3u:
        op=0x4au;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4a;
    case 0xd3d4u:
        op=0x4au;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4a;
    case 0xd3d5u:
        op=0x4au;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4a;
    case 0xd3d6u:
        op=0xaau;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_aa;
    case 0xd3d7u:
        op=0xbcu;
        lo=(o->jp ? 0x16u : 0x24u);
        hi=0xd6u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_bc;
    case 0xd3dau:
        op=0x30u;
        lo=0x07u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_30;
    case 0xd3dcu:
        op=0xbeu;
        lo=(o->jp ? 0x71u : 0x7fu);
        hi=0xd4u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_be;
    case 0xd3dfu:
        op=0x44u;
        lo=0x18u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_44;
    case 0xd3e1u:
        op=0xd0u;
        lo=0x36u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0xd3e3u:
        op=0xa2u;
        lo=0x03u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a2;
    case 0xd3e5u:
        op=0x73u;
        lo=0x0fu;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_73;
    case 0xd3ecu:
        op=0x20u;
        lo=(o->jp ? 0xecu : 0xfau);
        hi=0xd4u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_20;
    case 0xd3efu:
        op=0x44u;
        lo=0x08u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_44;
    case 0xd3f1u:
        op=0xd0u;
        lo=0x26u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0xd3f3u:
        op=0xcau;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ca;
    case 0xd3f4u:
        op=0x10u;
        lo=0xefu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_10;
    case 0xd3f6u:
        op=0x4cu;
        lo=(o->jp ? 0x1au : 0x28u);
        hi=0xd4u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4c;
    case 0xd3f9u:
        op=0xbcu;
        lo=(o->jp ? 0x6du : 0x7bu);
        hi=0xd4u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_bc;
    case 0xd3fcu:
        op=0xb9u;
        lo=0xc7u;
        hi=0x20u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b9;
    case 0xd3ffu:
        op=0xc9u;
        lo=0xffu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xd401u:
        op=0xf0u;
        lo=0x14u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xd403u:
        op=0xc9u;
        lo=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xd405u:
        op=0xf0u;
        lo=0x10u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;

    case 0xd26bu:
    case 0xd417u:
    case 0xd5d6u:
    case 0xd5f0u:
    case 0xd440u:
    case 0xd462u:
    case 0xd4f9u:
        op=0xa9u;
        lo=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a9;
    case 0xd26du:
    case 0xd282u:
    case 0xd511u:
        op=0x8du;
        lo=0x11u;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xd270u:
        op=0xa9u;
        lo=0x03u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a9;
    case 0xd272u:
        op=0x20u;
        lo=(o->jp ? 0xe7u : 0xedu);
        hi=0x44u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_20;
    case 0xd275u:
        op=0xaeu;
        lo=0x0du;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ae;
    case 0xd278u:
        op=0xe0u;
        lo=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_e0;
    case 0xd27au:
    case 0xd358u:
        op=0xf0u;
        lo=0x04u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xd27cu:
        op=0x44u;
        lo=0x7bu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_44;
    case 0xd27eu:
        op=0x80u;
        lo=0x6au;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_80;
    case 0xd280u:
    case 0xd50fu:
        op=0xa9u;
        lo=0x50u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a9;
    case 0xd285u:
    case 0xd5dbu:
    case 0xd328u:
    case 0xd32fu:
    case 0xd353u:
    case 0xd35eu:
    case 0xd372u:
    case 0xd37eu:
        op=0xadu;
        lo=0xb8u;
        hi=0x28u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xd288u:
    case 0xd289u:
    case 0xd28au:
    case 0xd28bu:
    case 0xd5c4u:
        op=0x4au;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4a;
    case 0xd28cu:
    case 0xd297u:
        op=0xaau;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_aa;
    case 0xd28du:
        op=0xbdu;
        lo=(o->jp ? 0x16u : 0x24u);
        hi=0xd6u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_bd;
    case 0xd290u:
        op=0x30u;
        lo=0x5du;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_30;
    case 0xd292u:
    case 0xd299u:
    case 0xd2bdu:
    case 0xd2ddu:
    case 0x44e9u:
        op=0x18u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_18;
    case 0xd293u:
        op=0x6du;
        lo=0x20u;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_6d;
    case 0xd296u:
        op=0x0au;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_0a;
    case 0xd298u:
        op=0xc2u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c2;
    case 0xd29au:
        op=0xbdu;
        lo=(o->jp ? 0x26u : 0x34u);
        hi=0xd6u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_bd;
    case 0xd29du:
        op=0x6du;
        lo=0x1eu;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_6d;
    case 0xd2a0u:
        op=0x8du;
        lo=0x1eu;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xd2a3u:
        op=0xbdu;
        lo=(o->jp ? 0x27u : 0x35u);
        hi=0xd6u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_bd;
    case 0xd2a6u:
        op=0x10u;
        lo=0x01u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_10;
    case 0xd2a8u:
        op=0xc8u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c8;
    case 0xd2a9u:
        op=0x6du;
        lo=(o->jp ? 0x3au : 0x3bu);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_6d;
    case 0xd2acu:
    case 0xd5d3u:
    case 0xd469u:
        op=0x8du;
        lo=(o->jp ? 0x3au : 0x3bu);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xd2afu:
        op=0x98u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_98;
    case 0xd2b0u:
        op=0x6du;
        lo=(o->jp ? 0xbau : 0xbbu);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_6d;
    case 0xd2b3u:
    case 0xd421u:
    case 0xd457u:
        op=0x29u;
        lo=0x01u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_29;
    case 0xd2b5u:
        op=0x09u;
        lo=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_09;
    case 0xd2b7u:
    case 0xd5d8u:
    case 0xd5f2u:
    case 0xd464u:
        op=0x8du;
        lo=(o->jp ? 0xbau : 0xbbu);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xd2bau:
        op=0xbdu;
        lo=(o->jp ? 0x66u : 0x74u);
        hi=0xd6u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_bd;
    case 0xd2beu:
        op=0x6du;
        lo=0x1fu;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_6d;
    case 0xd2c1u:
        op=0x8du;
        lo=0x1fu;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xd2c4u:
        op=0xbdu;
        lo=(o->jp ? 0x67u : 0x75u);
        hi=0xd6u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_bd;
    case 0xd2c7u:
        op=0x6du;
        lo=(o->jp ? 0x7au : 0x7bu);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_6d;
    case 0xd2cau:
    case 0xd606u:
    case 0xd60cu:
    case 0xd451u:
        op=0x8du;
        lo=(o->jp ? 0x7au : 0x7bu);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xd2cdu:
        op=0xeeu;
        lo=0x21u;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ee;
    case 0xd2d0u:
        op=0xadu;
        lo=0x21u;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xd2d3u:
        op=0xc9u;
        lo=0x07u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xd2d5u:
        op=0x90u;
        lo=0x10u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_90;
    case 0xd2d7u:
    case 0xd2efu:
        op=0x9cu;
        lo=0x21u;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_9c;
    case 0xd2dau:
        op=0xadu;
        lo=0x20u;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xd2deu:
        op=0x69u;
        lo=0x08u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_69;
    case 0xd2e0u:
        op=0xc9u;
        lo=0x20u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xd2e2u:
    case 0xd341u:
        op=0xb0u;
        lo=0x03u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b0;
    case 0xd2e4u:
        op=0x8du;
        lo=0x20u;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xd2e7u:
        op=0x20u;
        lo=(o->jp ? 0xc1u : 0xcfu);
        hi=0xd5u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_20;
    case 0xd2eau:
        op=0xeeu;
        lo=0x27u;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ee;
    case 0xd2edu:
    case 0xd35cu:
        op=0x80u;
        lo=0x09u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_80;
    case 0xd2f2u:
    case 0xd60fu:
        op=0x9cu;
        lo=0x12u;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_9c;
    case 0xd2f5u:
    case 0xd346u:
    case 0xd445u:
        op=0x9cu;
        lo=0x20u;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_9c;
    case 0xd2f8u:
    case 0xd5ecu:
    case 0xd609u:
    case 0xd615u:
    case 0xd311u:
    case 0xd419u:
    case 0xd46cu:
    case 0xd514u:
    case 0xd5a6u:
    case 0x44f0u:
        op=0x60u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_60;
    case 0xd5c1u:
    case 0xd41eu:
    case 0xd454u:
        op=0xadu;
        lo=(o->jp ? 0xbau : 0xbbu);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xd5c5u:
    case 0xd45bu:
        op=0xadu;
        lo=(o->jp ? 0x3au : 0x3bu);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xd5c8u:
        op=0x6au;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_6a;
    case 0xd5c9u:
        op=0xc9u;
        lo=0x6fu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xd5cbu:
        op=0x90u;
        lo=0x28u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_90;
    case 0xd5cdu:
        op=0xc9u;
        lo=0xd0u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xd5cfu:
        op=0xb0u;
        lo=0x1cu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b0;
    case 0xd5d1u:
    case 0xd467u:
        op=0xa9u;
        lo=0xdeu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a9;
    case 0xd5deu:
        op=0x29u;
        lo=0xa0u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_29;
    case 0xd5e0u:
        op=0x8du;
        lo=0xb8u;
        hi=0x28u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xd5e3u:
        op=0x44u;
        lo=0x2au;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_44;
    case 0xd5e5u:
    case 0xd2f9u:
    case 0xd38du:
    case 0xd4ecu:
        op=0xadu;
        lo=0x0du;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xd5e8u:
    case 0xd36bu:
    case 0xd390u:
        op=0xc9u;
        lo=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xd5eau:
        op=0xf0u;
        lo=0x09u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xd5edu:
    case 0xd3b2u:
        op=0x9cu;
        lo=(o->jp ? 0x3au : 0x3bu);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_9c;
    case 0xd5f5u:
    case 0xd448u:
    case 0xd588u:
        op=0xadu;
        lo=(o->jp ? 0x7au : 0x7bu);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xd5f8u:
    case 0xd44bu:
        op=0xc9u;
        lo=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xd5fau:
        op=0x90u;
        lo=0x0eu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_90;
    case 0xd5fcu:
        op=0xc9u;
        lo=0xb6u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xd5feu:
        op=0x90u;
        lo=0x15u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_90;
    case 0xd600u:
        op=0xc9u;
        lo=0xe2u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xd602u:
        op=0xb0u;
        lo=0x06u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b0;
    case 0xd604u:
        op=0xa9u;
        lo=0xb6u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a9;
    case 0xd60au:
    case 0xd44fu:
        op=0xa9u;
        lo=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a9;
    case 0xd612u:
        op=0x20u;
        lo=(o->jp ? 0xf9u : 0x07u);
        hi=(o->jp ? 0xd2u : 0xd3u);
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_20;
    case 0xd2fcu:
    case 0x44e8u:
        op=0x48u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_48;
    case 0xd2fdu:
        op=0x44u;
        lo=0x13u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_44;
    case 0xd2ffu:
        op=0x7au;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_7a;
    case 0xd300u:
        op=0xb9u;
        lo=(o->jp ? 0xf4u : 0x02u);
        hi=(o->jp ? 0x77u : 0x78u);
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b9;
    case 0xd303u:
        op=0xacu;
        lo=0x0du;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ac;
    case 0xd306u:
        op=0xd9u;
        lo=(o->jp ? 0xf4u : 0x02u);
        hi=(o->jp ? 0x77u : 0x78u);
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d9;
    case 0xd309u:
        op=0xf0u;
        lo=0x06u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xd30bu:
        op=0xeeu;
        lo=0x22u;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ee;
    case 0xd30eu:
        op=0xeeu;
        lo=0x23u;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ee;
    case 0xd312u:
        op=0xadu;
        lo=(o->jp ? 0x02u : 0x03u);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xd315u:
        op=0x0du;
        lo=(o->jp ? 0x04u : 0x05u);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_0d;
    case 0xd318u:
        op=0x0du;
        lo=0x25u;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_0d;
    case 0xd31bu:
        op=0xd0u;
        lo=0xf4u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0xd31du:
        op=0xadu;
        lo=(o->jp ? 0xfau : 0xfbu);
        hi=0x2du;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xd320u:
        op=0xf0u;
        lo=0x03u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xd322u:
        op=0x4cu;
        lo=(o->jp ? 0x40u : 0x4eu);
        hi=0xd4u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4c;
    case 0xd325u:
    case 0xd394u:
    case 0xd3bcu:
        op=0x20u;
        lo=(o->jp ? 0xecu : 0xfau);
        hi=0xd4u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_20;
    case 0xd32bu:
        op=0x29u;
        lo=0x0fu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_29;
    case 0xd32du:
        op=0xd0u;
        lo=0x14u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0xd332u:
        op=0x29u;
        lo=0xf0u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_29;
    case 0xd334u:
        op=0xcdu;
        lo=0x12u;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_cd;
    case 0xd337u:
        op=0xd0u;
        lo=0x0du;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0xd339u:
        op=0xeeu;
        lo=0x20u;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ee;
    case 0xd33cu:
        op=0xaeu;
        lo=0x20u;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ae;
    case 0xd33fu:
        op=0xe0u;
        lo=0x0cu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_e0;
    case 0xd343u:
        op=0x4cu;
        lo=(o->jp ? 0xbcu : 0xcau);
        hi=0xd3u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4c;
    case 0xd349u:
        op=0x8du;
        lo=0x12u;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xd34cu:
        op=0x73u;
        lo=0x0du;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_73;
    case 0xd356u:
        op=0x29u;
        lo=0x40u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_29;
    case 0xd35au:
        op=0xa5u;
        lo=0xcau;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a5;
    case 0xd361u:
        op=0x29u;
        lo=0x10u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_29;
    case 0xd363u:
    case 0xd392u:
    case 0xd4efu:
        op=0xf0u;
        lo=0x0du;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xd365u:
        op=0xa5u;
        lo=0xc9u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a5;
    case 0xd367u:
    case 0xd58bu:
        op=0xc9u;
        lo=0xffu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xd369u:
        op=0xf0u;
        lo=0x51u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xd36du:
        op=0xd0u;
        lo=0x3cu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0xd36fu:
        op=0x4cu;
        lo=(o->jp ? 0x1au : 0x28u);
        hi=0xd4u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4c;
    case 0xd375u:
        op=0x29u;
        lo=0x80u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_29;
    case 0xd377u:
        op=0xf0u;
        lo=0x05u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xd379u:
        op=0xceu;
        lo=0x0eu;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ce;
    case 0xd37cu:
        op=0x80u;
        lo=0x0au;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_80;
    case 0xd381u:
        op=0x29u;
        lo=0x20u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_29;
    case 0xd383u:
        op=0xf0u;
        lo=0x37u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xd385u:
        op=0xeeu;
        lo=0x0eu;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ee;
    case 0xd388u:
        op=0xadu;
        lo=0x0eu;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xd38bu:
        op=0x85u;
        lo=0xcbu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0xd397u:
        op=0x30u;
        lo=0xd9u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_30;
    case 0xd399u:
        op=0xd0u;
        lo=0x7eu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0xd39bu:
        op=0xadu;
        lo=0x10u;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xd39eu:
        op=0x8du;
        lo=0x0eu;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xd3a1u:
        op=0xa5u;
        lo=0xc7u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a5;
    case 0xd3a3u:
        op=0xa6u;
        lo=0xcbu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a6;
    case 0xd3a5u:
        op=0x30u;
        lo=0xc0u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_30;
    case 0xd3a7u:
        op=0xa5u;
        lo=0xc8u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a5;
    case 0xd3a9u:
        op=0x80u;
        lo=0xbcu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_80;
    case 0xd3abu:
    case 0xd43au:
    case 0xd442u:
    case 0xd4fbu:
        op=0x8du;
        lo=0x0du;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xd3aeu:
        op=0xc9u;
        lo=0x05u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xd3b0u:
        op=0xd0u;
        lo=0x03u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0xd3b5u:
    case 0xd3c3u:
        op=0x20u;
        lo=(o->jp ? 0x79u : 0x87u);
        hi=0xd4u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_20;
    case 0xd3b8u:
        op=0xd0u;
        lo=0x5fu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0xd3bau:
        op=0x80u;
        lo=0x0cu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_80;
    case 0xd3bfu:
        op=0xf0u;
        lo=0x59u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xd3c1u:
        op=0x10u;
        lo=0x56u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_10;
    case 0xd3c6u:
        op=0xd0u;
        lo=0x51u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0xd41au:
        op=0xa5u;
        lo=0xdbu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a5;
    case 0xd41cu:
        op=0xf0u;
        lo=0x22u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xd423u:
        op=0xd0u;
        lo=0x10u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0xd425u:
        op=0xaeu;
        lo=(o->jp ? 0x3au : 0x3bu);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ae;
    case 0xd428u:
        op=0xe0u;
        lo=0xdeu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_e0;
    case 0xd42au:
        op=0xb0u;
        lo=0x09u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b0;
    case 0xd42cu:
        op=0xa9u;
        lo=0x0du;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a9;
    case 0xd42eu:
        op=0xe0u;
        lo=0xaau;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_e0;
    case 0xd430u:
        op=0xb0u;
        lo=0x08u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b0;
    case 0xd432u:
        op=0x1au;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_1a;
    case 0xd433u:
        op=0x80u;
        lo=0x05u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_80;
    case 0xd435u:
        op=0xa2u;
        lo=0x18u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a2;
    case 0xd437u:
    case 0xd504u:
        op=0x20u;
        lo=(o->jp ? 0x88u : 0x96u);
        hi=0xd5u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_20;
    case 0xd43du:
        op=0x4cu;
        lo=(o->jp ? 0x79u : 0x87u);
        hi=0xd4u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4c;
    case 0xd44du:
        op=0xb0u;
        lo=0x05u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b0;
    case 0xd459u:
        op=0xd0u;
        lo=0x07u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0xd45eu:
        op=0xc9u;
        lo=0xdeu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xd460u:
        op=0x90u;
        lo=0x0au;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_90;
    case 0xd4f1u:
        op=0xc9u;
        lo=0x0du;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c9;
    case 0xd4f3u:
        op=0x90u;
        lo=0x20u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_90;
    case 0xd4f5u:
        op=0xa6u;
        lo=0xdbu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a6;
    case 0xd4f7u:
        op=0xd0u;
        lo=0x1cu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0xd4feu:
        op=0xa9u;
        lo=0x02u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a9;
    case 0xd500u:
        op=0x85u;
        lo=0xc9u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0xd502u:
        op=0xa2u;
        lo=0x0cu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a2;
    case 0xd507u:
        op=0x85u;
        lo=0xc8u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0xd509u:
        op=0xa9u;
        lo=0xffu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a9;
    case 0xd50bu:
        op=0x85u;
        lo=0xc7u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0xd50du:
        op=0x85u;
        lo=0xcau;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0xd58du:
        op=0xf0u;
        lo=0x17u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xd58fu:
        op=0xddu;
        lo=(o->jp ? 0xa8u : 0xb6u);
        hi=0xd5u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_dd;
    case 0xd592u:
        op=0x90u;
        lo=0x04u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_90;
    case 0xd594u:
    case 0xd595u:
        op=0xcau;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ca;
    case 0xd596u:
        op=0x80u;
        lo=0xf7u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_80;
    case 0xd598u:
        op=0xbdu;
        lo=(o->jp ? 0xa7u : 0xb5u);
        hi=0xd5u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_bd;
    case 0xd59bu:
        op=0x10u;
        lo=0x09u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_10;
    case 0xd59du:
        op=0x29u;
        lo=0x7fu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_29;
    case 0xd59fu:
        op=0xacu;
        lo=(o->jp ? 0x1cu : 0x1du);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ac;
    case 0xd5a2u:
        op=0xd0u;
        lo=0x02u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_d0;
    case 0xd5a4u:
        op=0xa9u;
        lo=0x06u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a9;
    case 0x44e7u:
        op=0x08u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_08;
    case 0x44eau:
        op=0x65u;
        lo=0x00u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_65;
    case 0x44ecu:
        op=0x53u;
        lo=0x08u;
        if (o->caller_active && !o->render_active) lo=0x40u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_53;
    case 0x44eeu:
        op=0x68u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_68;
    case 0x44efu:
        op=0x28u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_28;
    case 0xd479u:
        op=0xadu;
        lo=(o->jp ? 0xbau : 0xbbu);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xd47cu:
        op=0x4au;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4a;
    case 0xd47du:
        op=0xadu;
        lo=(o->jp ? 0x3au : 0x3bu);
        hi=0x2eu;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ad;
    case 0xd480u:
        op=0x6au;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_6a;
    case 0xd481u:
        op=0x85u;
        lo=0xceu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_85;
    case 0xd483u:
        op=0xa9u;
        lo=0xffu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a9;
    case 0xd485u:
        op=0x8du;
        lo=0x0eu;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xd488u:
        op=0xeeu;
        lo=0x0eu;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ee;
    case 0xd48bu:
        op=0x20u;
        lo=(o->jp ? 0xecu : 0xfau);
        hi=0xd4u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_20;
    case 0xd48eu:
        op=0x30u;
        lo=0xf8u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_30;
    case 0xd490u:
        op=0xf0u;
        lo=0x59u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xd492u:
        op=0xa5u;
        lo=0xcdu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a5;
    case 0xd494u:
        op=0xc5u;
        lo=0xceu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c5;
    case 0xd496u:
        op=0xb0u;
        lo=0x51u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b0;
    case 0xd498u:
        op=0xa9u;
        lo=0x14u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a9;
    case 0xd49au:
        op=0x8du;
        lo=0x0eu;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_8d;
    case 0xd49du:
        op=0xceu;
        lo=0x0eu;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ce;
    case 0xd4a0u:
        op=0x20u;
        lo=(o->jp ? 0xecu : 0xfau);
        hi=0xd4u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_20;
    case 0xd4e9u:
        op=0xa9u;
        lo=0x01u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a9;
    case 0xd4ebu:
        op=0x60u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_60;
    case 0xd4a3u:
        op=0xf0u;
        lo=0xf8u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xd4a5u:
        op=0x30u;
        lo=0xf6u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_30;
    case 0xd4a7u:
        op=0xa5u;
        lo=0xcdu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a5;
    case 0xd4a9u:
        op=0x38u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_38;
    case 0xd4aau:
        op=0xe5u;
        lo=0xceu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_e5;
    case 0xd4acu:
        op=0x90u;
        lo=0x3bu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_90;
    case 0xd4aeu:
        op=0x48u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_48;
    case 0xd4afu:
        op=0x73u;
        lo=0x0du;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_73;
    case 0xd4b6u:
        op=0xceu;
        lo=0x0eu;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_ce;
    case 0xd4b9u:
        op=0x20u;
        lo=(o->jp ? 0xecu : 0xfau);
        hi=0xd4u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_20;
    case 0xd4bcu:
        op=0x30u;
        lo=0xf8u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_30;
    case 0xd4beu:
        op=0xf0u;
        lo=0x1eu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_f0;
    case 0xd4c0u:
        op=0xa5u;
        lo=0xcdu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_a5;
    case 0xd4c2u:
        op=0x38u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_38;
    case 0xd4c3u:
        op=0xe5u;
        lo=0xceu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_e5;
    case 0xd4c5u:
        op=0x90u;
        lo=0x0bu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_90;
    case 0xd4c7u:
        op=0xfau;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_fa;
    case 0xd4c8u:
        op=0x48u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_48;
    case 0xd4c9u:
        op=0x73u;
        lo=0x0du;
        hi=0x29u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_73;
    case 0xd4d0u:
        op=0x80u;
        lo=0xe4u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_80;
    case 0xd4d2u:
        op=0xfau;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_fa;
    case 0xd4d3u:
        op=0x86u;
        lo=0xceu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_86;
    case 0xd4d5u:
        op=0x49u;
        lo=0xffu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_49;
    case 0xd4d7u:
        op=0x1au;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_1a;
    case 0xd4d8u:
        op=0xc5u;
        lo=0xceu;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_c5;
    case 0xd4dau:
        op=0x90u;
        lo=0x0du;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_90;
    case 0xd4dcu:
        op=0xb0u;
        lo=0x01u;
        if (!source_instruction(b,c.pc,op,lo,hi,2u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_b0;
    case 0xd4deu:
        op=0x68u;
        if (!source_instruction(b,c.pc,op,lo,hi,1u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_68;
    case 0xd4dfu:
        op=0x73u;
        lo=0xcbu;
        hi=0x20u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_73;
    case 0xd4e6u:
        op=0x4cu;
        lo=(o->jp ? 0xecu : 0xfau);
        hi=0xd4u;
        if (!source_instruction(b,c.pc,op,lo,hi,3u)) goto fail;
        addr=(uint16_t)(lo|((uint16_t)hi<<8)); goto translated_4c;
    default: goto fail;
    }
    translated_84:
        if (!write8(b,(uint16_t)(0x2000u|lo),c.y)) goto fail;
        c.pc+=2; cycles=4; goto executed;
    translated_06: {
        uint16_t a=(uint16_t)(0x2000u|lo);
        if (!read8(b,a,&v)) goto fail;
        c.p=(uint8_t)((c.p&~1u)|(v>>7)); v<<=1;
        if (!write8(b,a,v)) goto fail;
        nz(&c,v); c.pc+=2; cycles=6; goto executed;
    }
    translated_25:
        if (!read8(b,(uint16_t)(0x2000u|lo),&v)) goto fail;
        c.a&=v; nz(&c,c.a); c.pc+=2; cycles=4; goto executed;
    translated_22:
        v=c.a; c.a=c.x; c.x=v; ++c.pc; cycles=3; goto executed;
    translated_a8: c.y=c.a; nz(&c,c.y); ++c.pc; cycles=2; goto executed;
    translated_8a: c.a=c.x; nz(&c,c.a); ++c.pc; cycles=2; goto executed;
    translated_5a:
        if (!push(b,&c,c.y)) goto fail;
        ++c.pc; cycles=3; goto executed;
    translated_9d:
        if (!write8(b,(uint16_t)(addr+c.x),c.a)) goto fail;
        c.pc+=3; cycles=5; goto executed;
    translated_8e:
        if (!write8(b,addr,c.x)) goto fail;
        c.pc+=3; cycles=5; goto executed;
    translated_e8: ++c.x; nz(&c,c.x); ++c.pc; cycles=2; goto executed;
    translated_82: c.x=0; ++c.pc; cycles=2; goto executed;
    translated_da:
        if (!push(b,&c,c.x)) goto fail;
        ++c.pc; cycles=3; goto executed;
    translated_fa:
        if (!pull(b,&c,&c.x)) goto fail;
        nz(&c,c.x); ++c.pc; cycles=4; goto executed;
    translated_86:
        if (!write8(b,(uint16_t)(0x2000u|lo),c.x)) goto fail;
        c.pc+=2; cycles=4; goto executed;
    translated_49: c.a^=lo; nz(&c,c.a); c.pc+=2; cycles=2; goto executed;
    translated_38: c.p|=1u; ++c.pc; cycles=2; goto executed;
    translated_e5: {
        if (!read8(b,(uint16_t)(0x2000u|lo),&v)) goto fail;
        unsigned borrow=(c.p&1u)?0u:1u;
        uint8_t old=c.a, result=(uint8_t)(old-v-borrow);
        c.p=(uint8_t)((c.p&~0x41u)|((unsigned)old>=(unsigned)v+borrow?1u:0u)|
            (((old^v)&(old^result)&0x80u)?0x40u:0u));
        c.a=result; nz(&c,c.a); c.pc+=2; cycles=4; goto executed;
    }
    translated_1a: ++c.a; nz(&c,c.a); ++c.pc; cycles=2; goto executed;
    translated_a5:
        if (!read8(b,(uint16_t)(0x2000u|lo),&c.a)) goto fail;
        nz(&c,c.a); c.pc+=2; cycles=4; goto executed;
    translated_73: {
        /* $D34C/$D35A is TII $290D,$290F,$0002. The source and
         * destination are distinct bytes in the fixed work RAM mapping. */
        bool search=c.pc==(uint16_t)(0xd4afu+delta) ||
            c.pc==(uint16_t)(0xd4c9u+delta);
        bool restore=c.pc==(uint16_t)(0xd4dfu+delta);
        bool post_save=c.pc==(uint16_t)(0xd3c8u+delta);
        bool post_restore=c.pc==(uint16_t)(0xd3e5u+delta);
        if (!search && !restore && !post_save && !post_restore &&
            c.pc!=(uint16_t)(0xd34cu+delta)) goto fail;
        uint8_t bytes[6];
        const uint8_t args[]={post_restore?0x0fu:restore?0xcbu:0x0du,
            restore?0x20u:0x29u,post_save?0x0fu:(restore || post_restore)?0x0du:search?0xcbu:0x0fu,
            search?0x20u:0x29u,2,0};
        for (unsigned i=0;i<6;i++)
            if (!read8(b,(uint16_t)(c.pc+1u+i),&bytes[i]) || bytes[i]!=args[i])
                goto fail;
        /* HuC6280 block transfer temporarily saves Y, A and X on the
         * hardware stack. The restored registers leave those bytes in RAM. */
        if (!push(b,&c,c.y) || !push(b,&c,c.a) || !push(b,&c,c.x)) goto fail;
        for (unsigned i=0;i<2;i++)
            if (!read8(b,(uint16_t)((post_restore?0x290fu:restore?0x20cbu:0x290du)+i),&v) ||
                !write8(b,(uint16_t)((post_restore?0x290du:restore?0x290du:search?0x20cbu:0x290fu)+i),v))
                goto fail;
        if (!pull(b,&c,&c.x) || !pull(b,&c,&c.a) || !pull(b,&c,&c.y)) goto fail;
        c.pc+=7; cycles=29; goto executed;
    }
    translated_ec:
        if (!read8(b,addr,&v)) goto fail;
        cmp(&c,c.x,v); c.pc+=3; cycles=5; goto executed;
    translated_c5:
        if (!read8(b,(uint16_t)(0x2000u|lo),&v)) goto fail;
        cmp(&c,c.a,v); c.pc+=2; cycles=4; goto executed;
    translated_cd:
        if (!read8(b,addr,&v)) goto fail;
        cmp(&c,c.a,v); c.pc+=3; cycles=5; goto executed;
    translated_ce:
        if (!read8(b,addr,&v) || !write8(b,addr,--v)) goto fail;
        nz(&c,v); c.pc+=3; cycles=7; goto executed;
    translated_a2: c.x=lo; nz(&c,c.x); c.pc+=2; cycles=2; goto executed;
    translated_a6:
        if (!read8(b,(uint16_t)(0x2000u|lo),&c.x)) goto fail;
        nz(&c,c.x); c.pc+=2; cycles=4; goto executed;
    translated_85:
        if (!write8(b,(uint16_t)(0x2000u|lo),c.a)) goto fail;
        c.pc+=2; cycles=4; goto executed;
    translated_dd:
        if (!read8(b,(uint16_t)(addr+c.x),&v)) goto fail;
        cmp(&c,c.a,v); c.pc+=3; cycles=5; goto executed;
    translated_ca: --c.x; nz(&c,c.x); ++c.pc; cycles=2; goto executed;
    translated_a9: c.a=lo; nz(&c,c.a); c.pc+=2; cycles=2; goto executed;
    translated_ad: translated_ae: translated_bd:
        if (!read8(b,(uint16_t)(addr+(op==0xbd?c.x:0u)),&v)) goto fail;
        if (op==0xae) c.x=v; else c.a=v;
        nz(&c,v); c.pc+=3; cycles=5; goto executed;
    translated_64:
        if (!write8(b,(uint16_t)(0x2000u|lo),0)) goto fail;
        c.pc+=2; cycles=4; goto executed;
    translated_8d: translated_9c:
        if (!write8(b,addr,op==0x8d?c.a:0)) goto fail;
        c.pc+=3; cycles=5; goto executed;
    translated_6d: translated_65:
        if (!read8(b,op==0x65?(uint16_t)(0x2000u|lo):addr,&v)) goto fail;
        adc(&c,v); c.pc+=op==0x65?2u:3u; cycles=op==0x65?4u:5u; goto executed;
    translated_69: adc(&c,lo); c.pc+=2; cycles=2; goto executed;
    translated_c9: cmp(&c,c.a,lo); c.pc+=2; cycles=2; goto executed;
    translated_e0: cmp(&c,c.x,lo); c.pc+=2; cycles=2; goto executed;
    translated_29: c.a&=lo; nz(&c,c.a); c.pc+=2; cycles=2; goto executed;
    translated_0d:
        if (!read8(b,addr,&v)) goto fail;
        c.a|=v; nz(&c,c.a); c.pc+=3; cycles=5; goto executed;
    translated_bc: translated_be:
        if (!read8(b,(uint16_t)(addr+(op==0xbcu?c.x:c.y)),&v)) goto fail;
        if (op==0xbcu) c.y=v; else c.x=v;
        nz(&c,v); c.pc+=3; cycles=5; goto executed;
    translated_b9: translated_ac: translated_d9:
        if (!read8(b,(uint16_t)(addr+(op==0xac?0u:c.y)),&v)) goto fail;
        if (op==0xb9) { c.a=v; nz(&c,c.a); }
        else if (op==0xac) { c.y=v; nz(&c,c.y); }
        else cmp(&c,c.a,v);
        c.pc+=3; cycles=5; goto executed;
    translated_4c: c.pc=addr; cycles=4; goto executed;
    translated_7a:
        if (!pull(b,&c,&c.y)) goto fail;
        nz(&c,c.y); ++c.pc; cycles=4; goto executed;
    translated_09: c.a|=lo; nz(&c,c.a); c.pc+=2; cycles=2; goto executed;
    translated_6a: {
        uint8_t carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a=(uint8_t)((c.a>>1)|(carry<<7));
        nz(&c,c.a); ++c.pc; cycles=2; goto executed;
    }
    translated_a0: c.y=lo; nz(&c,c.y); c.pc+=2; cycles=2; goto executed;
    translated_b1: translated_71: {
        uint8_t low,high;
        if (!read8(b,(uint16_t)(0x2000u|lo),&low) ||
            !read8(b,(uint16_t)(0x2000u|(uint8_t)(lo+1u)),&high) ||
            !read8(b,(uint16_t)((low|((uint16_t)high<<8))+c.y),&v)) goto fail;
        if (op==0xb1u) { c.a=v; nz(&c,c.a); } else adc(&c,v);
        c.pc+=2; cycles=7; goto executed;
    }
    translated_2a: {
        uint8_t carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)((c.a<<1)|carry);
        nz(&c,c.a); ++c.pc; cycles=2; goto executed;
    }
    translated_88: --c.y; nz(&c,c.y); ++c.pc; cycles=2; goto executed;
    translated_4a: c.p=(uint8_t)((c.p&~1u)|(c.a&1u)); c.a>>=1; nz(&c,c.a); ++c.pc; cycles=2; goto executed;
    translated_0a: c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a<<=1; nz(&c,c.a); ++c.pc; cycles=2; goto executed;
    translated_18: c.p&=(uint8_t)~1u; ++c.pc; cycles=2; goto executed;
    translated_aa: c.x=c.a; nz(&c,c.x); ++c.pc; cycles=2; goto executed;
    translated_c2: c.y=0; ++c.pc; cycles=2; goto executed;
    translated_c8: ++c.y; nz(&c,c.y); ++c.pc; cycles=2; goto executed;
    translated_98: c.a=c.y; nz(&c,c.a); ++c.pc; cycles=2; goto executed;
    translated_ee:
        if (!read8(b,addr,&v) || !write8(b,addr,++v)) goto fail;
        nz(&c,v); c.pc+=3; cycles=7; goto executed;
    translated_10: translated_30: translated_90: translated_b0: translated_d0: translated_f0: translated_80: {
        bool take=op==0x10?!(c.p&0x80u):op==0x30?(c.p&0x80u)!=0:
            op==0x90?!(c.p&1u):op==0xb0?(c.p&1u)!=0:
            op==0xd0?!(c.p&2u):op==0xf0?(c.p&2u)!=0:true;
        c.pc=(uint16_t)(c.pc+2u+(take?(int8_t)lo:0)); cycles=take?4u:2u; goto executed;
    }
    translated_20: translated_44: {
        uint16_t ret=(uint16_t)(c.pc+(op==0x20?2u:1u));
        if (!push(b,&c,(uint8_t)(ret>>8)) || !push(b,&c,(uint8_t)ret)) goto fail;
        c.pc=op==0x20?addr:(uint16_t)(c.pc+2u+(int8_t)lo);
        cycles=op==0x20?7u:8u; goto executed;
    }
    translated_08: translated_48:
        if (!push(b,&c,op==0x08?(uint8_t)(c.p|0x10u):c.a)) goto fail;
        ++c.pc; cycles=3; goto executed;
    translated_68: translated_28:
        if (!pull(b,&c,&v)) goto fail;
        if (op==0x68) { c.a=v; nz(&c,v); } else c.p=v;
        ++c.pc; cycles=4; goto executed;
    translated_53:
        if (o->render_active) {
            if (lo!=8u || !theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) goto fail;
            o->render_mapped=true; o->render_mpr3=c.a;
        } else if (o->caller_active) {
            if (lo!=0x40u || !theron_v1_scene_cold_bus_set_mpr(b,6,c.a)) goto fail;
            o->caller_mapped=true; o->caller_mpr6=c.a;
        } else if (lo!=8u || !theron_v1_scene_cold_bus_set_mpr(b,3,c.a)) goto fail;
        c.pc+=2; cycles=5; goto executed;
    translated_60: {
        uint8_t high;
        if (!pull(b,&c,&lo) || !pull(b,&c,&high)) goto fail;
        uint16_t raw=(uint16_t)(lo|((uint16_t)high<<8));
        if (c.pc==(o->jp?0x477du:0x4783u) && o->caller_active) {
            if (raw!=(o->jp?0x434eu:0x4351u) ||
                c.sp!=(uint8_t)(o->entry_sp+4u)) goto fail;
        } else if (c.pc==(uint16_t)(0xd2f8u+delta)) {
            if (raw!=(o->jp?0x471fu:0x4725u)) goto fail;
            o->boundary=true;
        } else if (o->divide_active &&
                   c.pc==(o->jp?0x5ab9u:0x5abbu)) {
            if (raw!=0xccc5u || c.sp!=(uint8_t)(o->entry_sp-2u)) goto fail;
            o->divide_active=false;
        } else if (c.pc==0xcceeu && o->queue_active) {
            if (raw!=(o->jp?0x4774u:0x477au) ||
                c.sp!=(uint8_t)(o->entry_sp+2u)) goto fail;
            o->queue_active=false; o->render_active=false;
        } else if (c.pc==0xcc7fu && o->pending_active) {
            if (raw!=(o->jp?0x4774u:0x477au) ||
                c.sp!=(uint8_t)(o->entry_sp+2u)) goto fail;
            o->pending_active=false;
        } else if (moff==9u) {
            uint16_t expected=o->render_active?0xcc95u:
                o->caller_active?(o->jp?0x4771u:0x4777u):
                (uint16_t)(entry(o->jp)+9u);
            if (raw!=expected) goto fail;
        } else if (c.pc==(uint16_t)(0xd4ebu+delta)) {
            if (raw!=(uint16_t)(0xd2feu+delta) && raw!=(uint16_t)(0xd3b7u+delta) &&
                raw!=(uint16_t)(0xd3c5u+delta) && raw!=(uint16_t)(0xd40du+delta))
                goto fail;
        } else if (c.pc==(uint16_t)(0xd416u+delta)) {
            if (raw!=(uint16_t)(0xd3e0u+delta) && raw!=(uint16_t)(0xd3f0u+delta))
                goto fail;
        } else if (c.pc==(uint16_t)(0xd419u+delta)) {
            if (raw!=(uint16_t)(0xd2feu+delta) && raw!=(uint16_t)(0xd3e0u+delta) &&
                raw!=(uint16_t)(0xd3f0u+delta)) goto fail;
        } else if (c.pc==(uint16_t)(0xd5a6u+delta)) {
            if (raw!=(uint16_t)(0xd506u+delta) && raw!=(uint16_t)(0xd439u+delta) &&
                raw!=(uint16_t)(0xd531u+delta))
                goto fail;
        } else if (c.pc==(uint16_t)(0xd514u+delta) ||
                   c.pc==(uint16_t)(0xd580u+delta) || c.pc==(uint16_t)(0xd587u+delta)) {
            if (raw!=(uint16_t)(0xd327u+delta) && raw!=(uint16_t)(0xd3beu+delta) &&
                raw!=(uint16_t)(0xd396u+delta) && raw!=(uint16_t)(0xd48du+delta) &&
                raw!=(uint16_t)(0xd4a2u+delta) && raw!=(uint16_t)(0xd4bbu+delta) &&
                raw!=(uint16_t)(0xd2feu+delta) && raw!=(uint16_t)(0xd3b7u+delta) &&
                raw!=(uint16_t)(0xd3c5u+delta) && raw!=(uint16_t)(0xd3eeu+delta))
                goto fail;
        } else if (c.pc==(uint16_t)(0xd46cu+delta)) {
            if (raw!=(uint16_t)(0xd2feu+delta)) goto fail;
        } else if (c.pc==(uint16_t)(0xd311u+delta)) {
            if (raw!=(uint16_t)(0xd2feu+delta) &&
                raw!=(uint16_t)(0xd614u+delta) && raw!=(uint16_t)(0xd27du+delta)) goto fail;
        } else if (c.pc==(uint16_t)(0xd615u+delta)) {
            if (raw!=(uint16_t)(0xd2e9u+delta) &&
                raw!=(uint16_t)(0xd5e4u+delta)) goto fail;
        } else if (c.pc==(uint16_t)(0xd5ecu+delta) ||
                   c.pc==(uint16_t)(0xd609u+delta)) {
            if (raw!=(uint16_t)(0xd2e9u+delta)) goto fail;
        } else goto fail;
        c.pc=(uint16_t)(raw+1u); cycles=7; goto executed;
    }
executed:
    o->host->cpu=c; o->remaining_master=cycles*ratio;
    {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(
            o->audio,o->remaining_master,budget,&used);
        o->remaining_master-=used;
        if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_GAME_DIRECTION_FRAME;
        if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED) goto fail;
    }
    return THERON_GAME_DIRECTION_STEP;
fail:
    o->faulted=true; return THERON_GAME_DIRECTION_ERROR;
}

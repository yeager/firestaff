#include "theron_v1_scene_cold_service.h"
#include "theron_v1_syscard_bm_read_empty.h"
#include "theron_v1_syscard_bm_write.h"

#include <string.h>

static bool rd(TheronV1SceneColdHost *h, uint16_t a, uint8_t *v)
{ return theron_v1_scene_cold_bus_read(&h->bus,a,v); }
static bool wr(TheronV1SceneColdHost *h, uint16_t a, uint8_t v)
{ return theron_v1_scene_cold_bus_write(&h->bus,a,v); }
static bool push(TheronV1SceneColdHost *h, TheronV1ColdCpu *c, uint8_t v)
{
    if (!wr(h,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp;
    return true;
}
static bool pop(TheronV1SceneColdHost *h, TheronV1ColdCpu *c, uint8_t *v)
{
    ++c->sp;
    return rd(h,(uint16_t)(0x2100u|c->sp),v);
}
static void nz(TheronV1ColdCpu *c, uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v==0 ? 2u : 0u)); }
static TheronColdServiceResult fail(TheronV1ColdService *s)
{ s->phase=THERON_COLD_SERVICE_ERROR; return s->phase; }

static TheronColdServiceResult service_begin(TheronV1ColdService *s,
    TheronV1SceneColdHost *h, TheronColdServiceSpeed speed, void *context,
    const TheronV1BmPrefix *prefix)
{
    uint8_t lo,hi,cr,sel;
    const TheronV1ColdCpu *initial=prefix ? &prefix->initial : h ? &h->cpu : NULL;
    if (!s || s->host || !h || !speed || !h->bound || !h->waiting ||
        !h->bus.bound || !h->bus.storage.read_other || !h->bus.storage.write_other ||
        h->bus.backup_enabled || h->bus.mpr[0]!=0xff || h->bus.mpr[1]!=0xf8 ||
        !initial || initial->pc!=h->external_target || (initial->p&0x28u) ||
        (h->external_target!=0xe057u && h->external_target!=0xe04bu && h->external_target!=0xe051u) ||
        initial->sp!=(uint8_t)(h->external_sp-2u)) return THERON_COLD_SERVICE_UNSUPPORTED;
    if (!rd(h,(uint16_t)(0x2100u|(uint8_t)(initial->sp+1u)),&lo) ||
        !rd(h,(uint16_t)(0x2100u|(uint8_t)(initial->sp+2u)),&hi) ||
        (uint16_t)((lo|((uint16_t)hi<<8))+1u)!=h->external_resume ||
        !rd(h,0x20f3u,&cr) || !rd(h,0x20f7u,&sel))
        return THERON_COLD_SERVICE_UNSUPPORTED;
    /* Preflight live backup storage while its mapped window is disabled.
     * BM_FILES only takes the empty first-entry branch. BM_FREE uses
     * the same header and subtracts the source's 18-byte overhead. */
    const uint8_t *b=h->bus.storage.backup_ram;
    bool writing=h->external_target==0xe051u;
    if (prefix) {
        uint8_t v;
        if (writing || !prefix->bound || !prefix->ready || prefix->draining ||
            prefix->faulted || prefix->bus!=&h->bus || prefix->startup_target!=h->external_target ||
            h->cpu.pc!=0xfc78 || h->cpu.sp!=(uint8_t)(initial->sp-5u) ||
            !(h->cpu.p&4u) || h->bus.mpr[4]!=0xf7) return THERON_COLD_SERVICE_UNSUPPORTED;
        for (unsigned i=0;i<8;i++)
            if (!rd(h,(uint16_t)(0x22b5u+i),&v) || v!=prefix->mpr[i] ||
                h->bus.mpr[i]!=(i==4 ? 0xf7 : prefix->mpr[i]))
                return THERON_COLD_SERVICE_UNSUPPORTED;
        const uint8_t expected[]={initial->a,0x33,0xfc,
            h->external_target==0xe057u ? 0x74 : 0xba,
            h->external_target==0xe057u ? 0xfa : 0xf8};
        for (unsigned i=0;i<sizeof expected;i++)
            if (!rd(h,(uint16_t)(0x2100u|(uint8_t)(h->cpu.sp+1u+i)),&v) || v!=expected[i])
                return THERON_COLD_SERVICE_UNSUPPORTED;
    } else if (h->cpu.pc!=h->external_target) return THERON_COLD_SERVICE_UNSUPPORTED;
    if (writing && !theron_v1_syscard_bm_write_supported(0xe051u,&h->bus))
        return THERON_COLD_SERVICE_UNSUPPORTED;
    if (!writing && (!b || h->bus.storage.backup_size<2048u || memcmp(b,"HUBM",4) ||
        b[6]!=0x10 || b[7]!=0x80 || b[0x10] || b[0x11]))
        return THERON_COLD_SERVICE_UNSUPPORTED;
    unsigned end=writing ? 0u : (unsigned)b[4]|((unsigned)b[5]<<8);
    if (!writing && (end<0x8022u || end>0x8800u)) return THERON_COLD_SERVICE_UNSUPPORTED;

    *s=(TheronV1ColdService){.host=h,.speed=speed,.context=context,
        .phase=THERON_COLD_SERVICE_ERROR};
    TheronV1ColdCpu c=h->cpu;
    uint8_t a=initial->a, v;
    if (writing) {
        /* $F955 JSR $FC32, $FC32 BSR $FC49, then PHA.
         * The helper owns the mapped memory effects and MPR restoration.
         * Clock changes do not advance time here. */
        const uint8_t frame[]={0xf9u,0x57u,0xfcu,0x33u,c.a};
        for (unsigned i=0;i<sizeof frame;i++) if (!push(h,&c,frame[i])) return fail(s);
        if (!speed(context,false)) return fail(s);
        c.p|=4u;
        TheronV1BmWriteHandoff handoff;
        if (theron_v1_syscard_bm_write_begin(0xe051u,&h->bus,&handoff)!=THERON_V1_BM_WRITE_WAIT)
            return fail(s);
        const uint8_t inner[]={c.a,0x33u,0xfcu};
        for (unsigned i=0;i<sizeof inner;i++)
            if (!pop(h,&c,&v) || v!=inner[i]) return fail(s);
        s->bm_signature_unwind=handoff.unwind_signature_failure;
        if (s->bm_signature_unwind) {
            /* $FC42 BSR $FC7F leaves the $F957 frame underneath. */
            if (!push(h,&c,0xfcu) || !push(h,&c,0x43u)) return fail(s);
        } else {
            if (!pop(h,&c,&v) || v!=0x57u || !pop(h,&c,&v) || v!=0xf9u)
                return fail(s);
            c.y=3;
        }
        c.x=handoff.return_x;
        c.p=(uint8_t)((c.p&~handoff.flags_mask)|handoff.flags_bits);
        c.a=handoff.saved_a;
        if (!push(h,&c,c.a) || !speed(context,true) || !wr(h,0x0000u,5) ||
            !wr(h,0x0002u,(uint8_t)(cr|8u))) return fail(s);
        c.a=(uint8_t)(cr|8u); nz(&c,c.a); c.pc=0xfcb8u;
        h->cpu=c; s->phase=THERON_COLD_SERVICE_HIGH; return s->phase;
    }
    uint16_t jsrret=h->external_target==0xe057u ? 0xfa74u : 0xf8bau;
    /* JSR FC32, BSR FC49, PHA and their returns. Stack is live RAM. */
    if (!prefix) {
        if (!push(h,&c,(uint8_t)(jsrret>>8)) || !push(h,&c,(uint8_t)jsrret) ||
            !push(h,&c,0xfcu) || !push(h,&c,0x33u) || !push(h,&c,a)) return fail(s);
        uint8_t saved[8];
        memcpy(saved,h->bus.mpr,sizeof saved);
        for (unsigned i=0;i<8;i++)
            if (!wr(h,(uint16_t)(0x22b5u+i),saved[i])) return fail(s);
        if (!theron_v1_scene_cold_bus_set_mpr(&h->bus,4,0xf7u) ||
            !speed(context,false)) return fail(s);
        c.p|=4u;
    }
    c.a=0x80; nz(&c,c.a);
    if (!wr(h,0x1807u,0x80u) || !theron_v1_scene_cold_bus_set_backup(&h->bus,true) ||
        !pop(h,&c,&v) || v!=a) return fail(s);
    for (int i=3;i>=0;--i) {
        if (!rd(h,(uint16_t)(0x8000+i),&v) || v!=(uint8_t)"HUBM"[i]) return fail(s);
    }
    const uint8_t nested[]={0x33u,0xfcu,(uint8_t)jsrret,(uint8_t)(jsrret>>8)};
    for (unsigned i=0;i<sizeof nested;i++)
        if (!pop(h,&c,&v) || v!=nested[i]) return fail(s);
    c.x=0xffu;
    if (h->external_target==0xe057u) {
        if (!wr(h,0x20f0u,0x10u) || !wr(h,0x20f1u,0x80u) ||
            !rd(h,0x20f8u,&v) || !wr(h,0x22b3u,v) ||
            !wr(h,0x20f8u,0)) return fail(s);
        c.y=1; c.a=1;
    } else {
        unsigned free_bytes=end-0x8010u-0x12u;
        if (!wr(h,0x20fcu,(uint8_t)free_bytes) ||
            !wr(h,0x20fdu,(uint8_t)(free_bytes>>8))) return fail(s);
        c.a=0;
    }
    if (h->external_target==0xe04bu) c.p&=(uint8_t)~0x40u;
    c.p|=1u;
    nz(&c,c.a);
    /* FC7F PHA, restore all MPRs, lock backup, CSH, set VDC CR. */
    if (!push(h,&c,c.a)) return fail(s);
    for (unsigned i=0;i<8;i++) {
        if (!rd(h,(uint16_t)(0x22b5u+i),&v) ||
            !theron_v1_scene_cold_bus_set_mpr(&h->bus,i,v)) return fail(s);
    }
    if (!rd(h,0x1803u,&v) || !theron_v1_scene_cold_bus_set_backup(&h->bus,false) ||
        !speed(context,true) || !wr(h,0x0000u,5) ||
        !wr(h,0x0002u,(uint8_t)(cr|8u))) return fail(s);
    c.a=(uint8_t)(cr|8u); nz(&c,c.a); c.pc=0xfcb8u;
    h->cpu=c;
    s->phase=THERON_COLD_SERVICE_HIGH;
    return s->phase;
}

TheronColdServiceResult theron_v1_cold_service_begin(TheronV1ColdService *s,
    TheronV1SceneColdHost *h,TheronColdServiceSpeed speed,void *context)
{ return service_begin(s,h,speed,context,NULL); }

TheronColdServiceResult theron_v1_cold_service_after_prefix(TheronV1ColdService *s,
    TheronV1SceneColdHost *h,const TheronV1BmPrefix *prefix,
    TheronColdServiceSpeed speed,void *context)
{
    if (!prefix || !prefix->startup_target) return THERON_COLD_SERVICE_UNSUPPORTED;
    return service_begin(s,h,speed,context,prefix);
}

TheronColdServiceResult theron_v1_cold_service_poll(TheronV1ColdService *s)
{
    uint8_t status,cr,sel,lo,hi;
    if (!s || !s->host ||
        (s->phase!=THERON_COLD_SERVICE_HIGH && s->phase!=THERON_COLD_SERVICE_LOW))
        return THERON_COLD_SERVICE_ERROR;
    TheronV1SceneColdHost *h=s->host;
    if (!h->bound || !h->waiting ||
        h->cpu.pc!=(s->phase==THERON_COLD_SERVICE_HIGH ? 0xfcb8u : 0xfcbfu) ||
        !rd(h,0x0000u,&status)) return fail(s);
    h->cpu.a=(uint8_t)(status&0x20u); nz(&h->cpu,h->cpu.a);
    if (s->phase==THERON_COLD_SERVICE_HIGH) {
        if (!(status&0x20u)) { s->phase=THERON_COLD_SERVICE_LOW; h->cpu.pc=0xfcbfu; }
        return s->phase;
    }
    if (!(status&0x20u)) return s->phase;
    if (!rd(h,0x20f3u,&cr) || !wr(h,0x0002u,cr) ||
        !rd(h,0x20f7u,&sel) || !wr(h,0x0000u,sel) ||
        !pop(h,&h->cpu,&h->cpu.a)) return fail(s);
    nz(&h->cpu,h->cpu.a); h->cpu.p&=(uint8_t)~4u;
    if (s->bm_signature_unwind) {
        /* RTS to $FC44, discard $F957, LDA #$FF, RTS. */
        if (!pop(h,&h->cpu,&lo) || !pop(h,&h->cpu,&hi) ||
            lo!=0x43u || hi!=0xfcu ||
            !pop(h,&h->cpu,&lo) || !pop(h,&h->cpu,&hi) ||
            lo!=(h->external_target==0xe057u ? 0x74u :
                h->external_target==0xe04bu ? 0xbau : 0x57u) ||
            hi!=(h->external_target==0xe057u ? 0xfau :
                h->external_target==0xe04bu ? 0xf8u : 0xf9u)) return fail(s);
        h->cpu.a=0xffu; nz(&h->cpu,h->cpu.a);
    }
    if (!pop(h,&h->cpu,&lo) || !pop(h,&h->cpu,&hi)) return fail(s);
    h->cpu.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
    TheronV1ColdCpu returned=h->cpu;
    if (!theron_v1_scene_cold_host_resume(h,&returned)) return fail(s);
    s->phase=THERON_COLD_SERVICE_RETURNED;
    return s->phase;
}

TheronColdServiceResult theron_v1_cold_service_wait_step(TheronV1ColdService *s,
    unsigned *cycles)
{
    if (!s || !s->host || !cycles ||
        (s->phase!=THERON_COLD_SERVICE_HIGH && s->phase!=THERON_COLD_SERVICE_LOW))
        return THERON_COLD_SERVICE_ERROR;
    TheronV1SceneColdHost *h=s->host;
    if (!h->bound || !h->waiting) return fail(s);
    TheronV1ColdCpu c=h->cpu;
    uint8_t lo,hi;
    unsigned n;
    switch (c.pc) {
    case 0xfcb8: case 0xfcbf:
        if (!rd(h,0,&c.a)) return fail(s);
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xfcbb: case 0xfcc2:
        c.a&=0x20u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xfcbd:
        c.pc=(c.p&2u) ? 0xfcbf : 0xfcb8; n=(c.p&2u) ? 2 : 4;
        if (c.p&2u) s->phase=THERON_COLD_SERVICE_LOW;
        break;
    case 0xfcc4:
        c.pc=(c.p&2u) ? 0xfcbf : 0xfcc6; n=(c.p&2u) ? 4 : 2; break;
    case 0xfcc6:
        if (!rd(h,0x20f3,&c.a)) return fail(s);
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xfcc8:
        if (!wr(h,2,c.a)) return fail(s);
        c.pc+=3; n=5; break;
    case 0xfccb:
        if (!rd(h,0x20f7,&c.a)) return fail(s);
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xfccd:
        if (!wr(h,0,c.a)) return fail(s);
        c.pc+=3; n=5; break;
    case 0xfcd0:
        if (!pop(h,&c,&c.a)) return fail(s);
        nz(&c,c.a); ++c.pc; n=4; break;
    case 0xfcd1: c.p&=(uint8_t)~4u; ++c.pc; n=2; break;
    case 0xfcd2:
        if (s->bm_signature_unwind) {
            if (!pop(h,&c,&lo) || !pop(h,&c,&hi) || lo!=0x43 || hi!=0xfc)
                return fail(s);
            c.pc=0xfc44; n=7; break;
        }
        if (!pop(h,&c,&lo) || !pop(h,&c,&hi)) return fail(s);
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u);
        if (!theron_v1_scene_cold_host_resume(h,&c)) return fail(s);
        *cycles=7; s->phase=THERON_COLD_SERVICE_RETURNED; return s->phase;
    case 0xfc44: case 0xfc45:
        if (!pop(h,&c,&lo)) return fail(s);
        c.a=lo; nz(&c,c.a); ++c.pc; n=4; break;
    case 0xfc46: c.a=0xff; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xfc48:
        if (!pop(h,&c,&lo) || !pop(h,&c,&hi)) return fail(s);
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u);
        if (!theron_v1_scene_cold_host_resume(h,&c)) return fail(s);
        *cycles=7; s->phase=THERON_COLD_SERVICE_RETURNED; return s->phase;
    default: return fail(s);
    }
    h->cpu=c; *cycles=n; return s->phase;
}

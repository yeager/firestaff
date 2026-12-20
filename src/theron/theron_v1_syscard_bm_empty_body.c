#include "theron_v1_syscard_bm_empty_body.h"

static bool rd(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t *v)
{ return theron_v1_scene_cold_bus_read(b,a,v); }
static bool wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ return theron_v1_scene_cold_bus_write(b,a,v); }
static void nz(TheronV1ColdCpu *c,uint8_t v)
{ c->p=(uint8_t)((c->p&~0x82u)|(v&0x80u)|(v ? 0u : 2u)); }
static void cmp(TheronV1ColdCpu *c,uint8_t v)
{
    uint8_t d=(uint8_t)(c->a-v);
    c->p=(uint8_t)((c->p&~1u)|(c->a>=v ? 1u : 0u)); nz(c,d);
}
static void sbc(TheronV1ColdCpu *c,uint8_t v)
{
    int d=(int)c->a-(int)v-((c->p&1u)?0:1);
    uint8_t r=(uint8_t)d;
    c->p=(uint8_t)((c->p&~0x41u)|(d>=0 ? 1u : 0u)|
        (((c->a^v)&(c->a^r)&0x80u) ? 0x40u : 0u));
    c->a=r; nz(c,r);
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{ ++c->sp; return rd(b,(uint16_t)(0x2100u|c->sp),v); }
static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{ if (!wr(b,(uint16_t)(0x2100u|c->sp),v)) return false; --c->sp; return true; }

bool theron_v1_syscard_bm_empty_body_begin(TheronV1BmEmptyBody *s,
    const TheronV1BmPrefix *p,TheronV1SceneColdHost *h)
{
    if (!s || s->host || !p || !p->bound || !p->ready || p->draining ||
        p->faulted || (p->startup_target!=0xe057 && p->startup_target!=0xe04b && p->startup_target!=0xe051 && p->startup_target!=0xe048) ||
        !h || !h->bound || !h->waiting || p->bus!=&h->bus ||
        h->cpu.pc!=0xfc78 || !(h->cpu.p&4u) ||
        h->cpu.sp!=(uint8_t)(p->initial.sp-(p->startup_target==0xe048 ? 3u : 5u)) ||
        h->bus.mpr[4]!=0xf7 || p->speed!=THERON_CPU_CLOCK_LOW) return false;
    *s=(TheronV1BmEmptyBody){.host=h,.pc=0xfc78,.speed=p->speed,.bound=true};
    return true;
}

/* Stage-two read/delete may encounter an unformatted physical backup.
 * Execute the signature failure with the live stack and mapped window. */
bool theron_v1_syscard_bm_cold_body_begin(TheronV1BmEmptyBody *s,
    const TheronV1BmPrefix *p,TheronV1SceneColdHost *h)
{
    if (!s || s->host || !p || !p->bound || !p->ready || p->draining ||
        p->faulted || p->startup_target || !h || !h->bound || p->bus!=&h->bus ||
        h->cpu.pc!=0xfc78 || !(h->cpu.p&4u) || h->cpu.sp!=(uint8_t)(p->initial.sp-5u) ||
        h->bus.mpr[4]!=0xf7 || p->speed!=THERON_CPU_CLOCK_LOW) return false;
    *s=(TheronV1BmEmptyBody){.host=h,.pc=0xfc78,.speed=p->speed,.bound=true};
    return true;
}

/* Source paths are bounded to the validated HUBM empty first entry.
 * Each operation uses the live bus, stack and MPRs. */
static bool execute(TheronV1BmEmptyBody *s,TheronColdServiceSpeed speed,
    void *context,unsigned *cycles)
{
    TheronV1SceneColdMappedBus *b=&s->host->bus;
    TheronV1ColdCpu c=s->host->cpu;
    uint8_t v,lo,hi;
    unsigned n=0;
    uint16_t pc=c.pc;
    if (pc>=0xfc80 && pc<=0xfca6 && (pc-0xfc80)%5u<=3u) {
        unsigned index=(pc-0xfc80)/5u, off=(pc-0xfc80)%5u;
        if (index>=8) return false;
        if (!off) {
            if (!rd(b,(uint16_t)(0x22b5u+index),&c.a)) return false;
            nz(&c,c.a); c.pc+=3; n=5;
        } else if (off==3) {
            b->mpr[index]=c.a; c.pc+=2; n=5;
        } else return false;
    } else switch (pc) {
    case 0xfc78: c.a=0x80; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xfc7a:
        if (!wr(b,0x1807,c.a) || !theron_v1_scene_cold_bus_set_backup(b,true)) return false;
        c.pc+=3; n=5; break;
    case 0xfc7d: case 0xfcd0:
        if (!pop(b,&c,&c.a)) return false;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 0xfc7e: case 0xfc41:
        if (!pop(b,&c,&lo) || !pop(b,&c,&hi)) return false;
        c.pc=(uint16_t)(((uint16_t)hi<<8|lo)+1u); n=7; break;
    case 0xfc34: c.x=3; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0xfc36:
        if (!rd(b,(uint16_t)(0x8000u+c.x),&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xfc39: {
        static const uint8_t signature[]={'H','U','B','M'};
        if (c.x>3) return false;
        cmp(&c,signature[c.x]); c.pc+=3; n=5; break;
    }
    case 0xfc3c:
        if (!(c.p&2u)) { c.pc=0xfc42; n=4; s->signature_unwind=true; }
        else { c.pc+=2; n=2; }
        break;
    case 0xfc42:
        if (!push(b,&c,0xfc) || !push(b,&c,0x43)) return false;
        c.pc=0xfc7f; n=8; break;
    case 0xfc3e: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xfc3f: c.pc=(c.p&0x80u) ? 0xfc41 : 0xfc36; n=(c.p&0x80u)?2:4; break;
    /* $E048 BM_FORMAT, after its confirmation and live mapping prefix.
     * The source probes by writing and reading each byte. The physical
     * 2 KiB window returns $FF at $8800, terminating the probe. */
    case 0xf867: c.a=0x80; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xf869: case 0xf86b:
        if (!wr(b,pc==0xf869 ? 0x20edu : 0x20ecu,pc==0xf869 ? c.a : 0)) return false;
        c.pc+=2; n=4; break;
    case 0xf86d: c.x=0x20; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0xf86f: c.y=0; ++c.pc; n=2; break; /* CLY */
    case 0xf870: c.a=0; ++c.pc; n=2; break; /* CLA */
    case 0xf871: case 0xf873: {
        uint8_t lo,hi;
        if (!rd(b,0x20ec,&lo) || !rd(b,0x20ed,&hi)) return false;
        uint16_t at=(uint16_t)(((uint16_t)hi<<8|lo)+c.y);
        if (pc==0xf871) {
            if (!wr(b,at,c.a)) return false;
        } else {
            if (!rd(b,at,&v)) return false;
            cmp(&c,v);
        }
        c.pc+=2; n=7; break;
    }
    case 0xf875: c.pc=(c.p&2u) ? 0xf877 : 0xf87f; n=(c.p&2u) ? 2 : 4; break;
    case 0xf877: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xf878: c.pc=(c.p&2u) ? 0xf87a : 0xf871; n=(c.p&2u) ? 2 : 4; break;
    case 0xf87a:
        if (!rd(b,0x20ed,&v)) return false;
        ++v; if (!wr(b,0x20ed,v)) return false;
        nz(&c,v); c.pc+=2; n=6; break;
    case 0xf87c: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xf87d: c.pc=(c.p&2u) ? 0xf87f : 0xf86f; n=(c.p&2u) ? 2 : 4; break;
    case 0xf87f:
        if (!wr(b,0x8004,c.y)) return false;
        c.pc+=3; n=5; break;
    case 0xf882:
        if (!rd(b,0x20ed,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xf884:
        if (!wr(b,0x8005,c.a)) return false;
        c.pc+=3; n=5; break;
    case 0xf887: c.x=3; nz(&c,c.x); c.pc+=2; n=2; break;
    case 0xf889: {
        static const uint8_t signature[]={'H','U','B','M'};
        if (c.x>3) return false;
        c.a=signature[c.x]; nz(&c,c.a); c.pc+=3; n=5; break;
    }
    case 0xf88c:
        if (!wr(b,(uint16_t)(0x8000u+c.x),c.a)) return false;
        c.pc+=3; n=5; break;
    case 0xf88f: --c.x; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xf890: c.pc=(c.p&0x80u) ? 0xf892 : 0xf889; n=(c.p&0x80u) ? 2 : 4; break;
    case 0xf892: case 0xf897:
        c.a=pc==0xf892 ? 0x10 : 0x80; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xf894: case 0xf899: case 0xf89c: case 0xf89f:
        if (!wr(b,pc==0xf894 ? 0x8006 : pc==0xf899 ? 0x8007 :
            pc==0xf89c ? 0x8010 : 0x8011,pc>=0xf89c ? 0 : c.a)) return false;
        c.pc+=3; n=5; break;
    case 0xf8a2: c.a=0; ++c.pc; n=2; break;
    case 0xf8a3: c.pc=0xfc7f; n=4; break;
    case 0xfa75: c.a=0x10; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xfa77: case 0xfa7b:
        if (!wr(b,pc==0xfa77 ? 0x20f0 : 0x20f1,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xfa79: c.a=0x80; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xfa7d:
        if (!rd(b,0x20f8,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xfa7f:
        if (!wr(b,0x22b3,c.a)) return false;
        c.pc+=3; n=5; break;
    case 0xfa82:
        if (!wr(b,0x20f8,0)) return false;
        c.pc+=2; n=4; break;
    case 0xfa84: c.y=1; nz(&c,c.y); c.pc+=2; n=2; break;
    case 0xfa86: case 0xfa88: {
        if (!rd(b,0x20f0,&lo) || !rd(b,0x20f1,&hi) ||
            !rd(b,(uint16_t)(((uint16_t)hi<<8|lo)+(pc==0xfa88 ? c.y : 0u)),&v))
            return false;
        c.a=pc==0xfa86 ? v : (uint8_t)(c.a|v);
        nz(&c,c.a); c.pc+=2; n=7; break;
    }
    case 0xfa8a:
        if (c.p&2u) { c.pc=0xfadd; n=4; }
        else { c.pc=0xfa8c; n=2; }
        break;
    /* $FA8C..FAA2 skips one validated directory record. The $FF startup
     * request cannot select a record in a valid physical directory. */
    case 0xfa8c: case 0xfa8e: {
        uint16_t at=pc==0xfa8c ? 0x20f8u : 0x22b3u;
        if (!rd(b,at,&v)) return false;
        v=pc==0xfa8c ? (uint8_t)(v+1u) : (uint8_t)(v-1u);
        if (!wr(b,at,v)) return false;
        nz(&c,v); c.pc+=pc==0xfa8c ? 2 : 3; n=pc==0xfa8c ? 6 : 7; break;
    }
    case 0xfa91:
        if (c.p&2u) { c.pc=0xfaa4; n=4; }
        else { c.pc+=2; n=2; }
        break;
    case 0xfa93: case 0xfa96: {
        uint8_t low,high;
        if (!rd(b,0x20f0,&low) || !rd(b,0x20f1,&high) ||
            !rd(b,(uint16_t)(((uint16_t)high<<8|low)+(pc==0xfa93 ? c.y : 0u)),&c.a))
            return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    }
    case 0xfa95: if (!push(b,&c,c.a)) return false; ++c.pc; n=3; break;
    case 0xfa98: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xfa99: case 0xfa9e: {
        if (!rd(b,pc==0xfa99 ? 0x20f0u : 0x20f1u,&v)) return false;
        unsigned sum=(unsigned)c.a+v+(c.p&1u);
        uint8_t result=(uint8_t)sum;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
            (((~(c.a^v)&(c.a^result)&0x80u)!=0) ? 0x40u : 0u));
        c.a=result; nz(&c,c.a); c.pc+=2; n=4; break;
    }
    case 0xfa9b: case 0xfaa0:
        if (!wr(b,pc==0xfa9b ? 0x20f0u : 0x20f1u,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xfa9d: if (!pop(b,&c,&c.a)) return false; nz(&c,c.a); ++c.pc; n=4; break;
    case 0xfaa2: c.pc=0xfa86; n=4; break;
    case 0xfaa4: case 0xfaaa: {
        uint8_t low,high;
        if (!rd(b,0x20f0,&low) || !rd(b,0x20f1,&high) ||
            !rd(b,(uint16_t)(((uint16_t)high<<8|low)+(pc==0xfaaa ? c.y : 0u)),&c.a))
            return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    }
    case 0xfaa6: c.p|=1u; ++c.pc; n=2; break;
    case 0xfaa7: case 0xfaac:
        sbc(&c,pc==0xfaa7 ? 0x10 : 0); c.pc+=2; n=2; break;
    case 0xfaa9: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xfaae: case 0xfaaf:
        if (!push(b,&c,pc==0xfaae ? c.a : c.x)) return false;
        ++c.pc; n=3; break;
    case 0xfab0: case 0xfab7: case 0xfabd: case 0xfac1:
    case 0xfd7b: case 0xfd8e:
        if (!rd(b,pc==0xfab0 ? 0x20f0 : pc==0xfab7 ? 0x20f1 :
            pc==0xfabd ? 0x20fa : pc==0xfac1 ? 0x20fb : 0x20ef,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xfab2: c.p&=(uint8_t)~1u; ++c.pc; n=2; break;
    case 0xfab3: case 0xfab9: {
        unsigned sum=(unsigned)c.a+(pc==0xfab3 ? 4u : 0u)+(c.p&1u);
        uint8_t value=(uint8_t)sum, operand=pc==0xfab3 ? 4u : 0u;
        c.p=(uint8_t)((c.p&~0x41u)|(sum>255u ? 1u : 0u)|
            (((~(c.a^operand)&(c.a^value)&0x80u)!=0) ? 0x40u : 0u));
        c.a=value; nz(&c,c.a); c.pc+=2; n=2; break;
    }
    case 0xfab5: case 0xfabb: case 0xfabf: case 0xfac3:
        if (!wr(b,pc==0xfab5 ? 0x20f0 : pc==0xfabb ? 0x20f1 :
            pc==0xfabf ? 0x20ee : 0x20ef,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xfac5:
        if (!push(b,&c,0xfa) || !push(b,&c,0xc7)) return false;
        c.pc=0xfd7b; n=7; break;
    case 0xfd7d: case 0xfd7e: case 0xfd7f: case 0xfd80: {
        uint8_t carry=c.p&1u;
        c.p=(uint8_t)((c.p&~1u)|(c.a>>7)); c.a=(uint8_t)((c.a<<1)|carry);
        nz(&c,c.a); ++c.pc; n=2; break;
    }
    case 0xfd81: case 0xfd90:
        c.a&=pc==0xfd81 ? 7u : 0x1fu; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xfd83: c.x=c.a; nz(&c,c.x); ++c.pc; n=2; break;
    case 0xfd84: case 0xfd89:
        if (c.x>6 || !rd(b,(uint16_t)((pc==0xfd84 ? 0x22b5u : 0x22b6u)+c.x),&c.a))
            return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xfd87: b->mpr[5]=c.a; c.pc+=2; n=5; break;
    case 0xfd8c: b->mpr[6]=c.a; c.pc+=2; n=5; break;
    case 0xfd92: c.a|=0xa0u; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xfd94: if (!wr(b,0x20ef,c.a)) return false; c.pc+=2; n=4; break;
    case 0xfd96: {
        uint8_t low,high;
        if (!pop(b,&c,&low) || !pop(b,&c,&high) || low!=0xc7 || high!=0xfa)
            return false;
        c.pc=0xfac8; n=7; break;
    }
    case 0xfac8: c.x=0; ++c.pc; n=2; break; /* CLX preserves flags. */
    case 0xfac9: {
        uint8_t low,high;
        if (!rd(b,0x20f0,&low) || !rd(b,0x20f1,&high) ||
            !rd(b,(uint16_t)(((uint16_t)high<<8|low)+c.y),&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=7; break;
    }
    case 0xfacb: case 0xfad3: case 0xfad7: {
        uint8_t low,high;
        if (!rd(b,0x20ee,&low) || !rd(b,0x20ef,&high) ||
            !wr(b,(uint16_t)(((uint16_t)high<<8|low)+c.y),c.a)) return false;
        c.pc+=2; n=7; break;
    }
    case 0xfacd: case 0xfad5: ++c.y; nz(&c,c.y); ++c.pc; n=2; break;
    case 0xface:
        c.p=(uint8_t)((c.p&~0x83u)|(c.y>=12 ? 1u : 0u)|
            ((uint8_t)(c.y-12u)&0x80u)|(c.y==12 ? 2u : 0u));
        c.pc+=2; n=2; break;
    case 0xfad0:
        if (!(c.p&1u)) { c.pc=0xfac9; n=4; } else { c.pc+=2; n=2; }
        break;
    case 0xfad2: case 0xfad6:
        if (!pop(b,&c,&c.a)) return false;
        nz(&c,c.a); ++c.pc; n=4; break;
    case 0xfad9: c.a=0; ++c.pc; n=2; break; /* CLA preserves flags. */
    case 0xfada: c.pc=0xfc7f; n=4; break;
    case 0xfadd: c.a=1; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xfadf: c.pc=0xfc7f; n=4; break;
    case 0xf8bb: case 0xf8c4: {
        uint16_t a=pc==0xf8bb ? 0x8004 : 0x8005;
        if (!rd(b,a,&c.a)) return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    }
    case 0xf8be: case 0xf8ce: c.p|=1u; ++c.pc; n=2; break;
    case 0xf8bf: case 0xf8c7:
        if (!rd(b,pc==0xf8bf ? 0x8006 : 0x8007,&v)) return false;
        sbc(&c,v); c.pc+=3; n=5; break;
    case 0xf8c2: case 0xf8ca: case 0xf8d1: case 0xf8d7:
        if (!wr(b,(pc==0xf8c2 || pc==0xf8d1) ? 0x20fc : 0x20fd,c.a)) return false;
        c.pc+=2; n=4; break;
    case 0xf8cc: case 0xf8d3:
        if (!rd(b,pc==0xf8cc ? 0x20fc : 0x20fd,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xf8cf: case 0xf8d5: sbc(&c,pc==0xf8cf ? 0x12 : 0); c.pc+=2; n=2; break;
    case 0xf8d9:
        c.pc=(c.p&0x80u) ? 0xf8db : 0xf8df;
        n=(c.p&0x80u) ? 2 : 4; break;
    case 0xf8db: case 0xf8dd:
        if (!wr(b,pc==0xf8db ? 0x20fc : 0x20fd,0)) return false;
        c.pc+=2; n=4; break;
    case 0xf8df: c.a=0; ++c.pc; n=2; break; /* CLA */
    case 0xf8e0: c.pc=0xfc7f; n=4; break;
    case 0xfc7f:
        if (!push(b,&c,c.a)) return false;
        ++c.pc; n=3; break;
    case 0xfca8:
        if (!rd(b,0x1803,&c.a) || !theron_v1_scene_cold_bus_set_backup(b,false))
            return false;
        nz(&c,c.a); c.pc+=3; n=5; break;
    case 0xfcab:
        if (!speed(context,true)) return false;
        s->speed=THERON_CPU_CLOCK_HIGH; ++c.pc; n=3; break;
    case 0xfcac: c.a=5; nz(&c,c.a); c.pc+=2; n=2; break;
    case 0xfcae: case 0xfcb5:
        if (!wr(b,pc==0xfcae ? 0 : 2,c.a)) return false;
        c.pc+=3; n=5; break;
    case 0xfcb1:
        if (!rd(b,0x20f3,&c.a)) return false;
        nz(&c,c.a); c.pc+=2; n=4; break;
    case 0xfcb3: c.a|=8u; nz(&c,c.a); c.pc+=2; n=2; break;
    default: return false;
    }
    s->host->cpu=c; s->pc=c.pc; *cycles=n; return true;
}

TheronV1BmBodyResult theron_v1_syscard_bm_empty_body_step(TheronV1BmEmptyBody *s,
    TheronV1HostAudioClockBridge *audio,TheronColdServiceSpeed speed,void *context,uint64_t budget)
{
    if (!s || !s->bound || s->faulted || !s->host || !speed || !audio ||
        !audio->line || !audio->audio || s->host->cpu.pc!=s->pc ||
        !(s->host->cpu.p&4u)) return THERON_BM_BODY_ERROR;
    if (audio->line->between_frames) return THERON_BM_BODY_FRAME;
    if (s->remaining) {
        uint64_t used=0;
        TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(audio,s->remaining,budget,&used);
        if (used>s->remaining) goto fault;
        s->remaining-=used;
        if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_BM_BODY_FRAME;
        if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED || s->remaining) goto fault;
        return THERON_BM_BODY_STEP;
    }
    if (s->pc==0xfcb8) return THERON_BM_BODY_READY;
    if (s->pc==0xf958 || s->pc==0xfa1d) return THERON_BM_BODY_WRITE;
    if (s->pc==0xf8e6) return THERON_BM_BODY_READ;
    uint64_t max=7u*(s->speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u);
    if (!theron_v1_host_line_clock_can_advance(audio->line,max,budget)) goto fault;
    TheronV1AdpcmSchedule probe=*audio->audio;
    if (theron_v1_adpcm_schedule_advance(&probe,max)!=THERON_V1_ADPCM_ADVANCE_OK) goto fault;
    unsigned cycles;
    unsigned ratio=s->speed==THERON_CPU_CLOCK_HIGH ? 3u : 12u;
    if (!execute(s,speed,context,&cycles)) goto fault;
    s->remaining=(uint64_t)cycles*ratio;
    uint64_t used=0;
    TheronV1HostAudioClockResult r=theron_v1_host_audio_clock_advance(audio,s->remaining,budget,&used);
    if (used>s->remaining) goto fault;
    s->remaining-=used;
    if (r==THERON_V1_CLOCK_BRIDGE_FRAME) return THERON_BM_BODY_FRAME;
    if (r!=THERON_V1_CLOCK_BRIDGE_ADVANCED || s->remaining) goto fault;
    return THERON_BM_BODY_STEP;
fault:
    s->faulted=true; return THERON_BM_BODY_ERROR;
}

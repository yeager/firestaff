#include "theron_v1_scene_open_scan.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t ram[8192],stack[256],sp,bank;
    uint16_t pc;
    uint8_t a,x,y;
    bool z,c;
} Cpu;
static void push(Cpu *c,uint8_t v) { c->stack[c->sp--]=v; }
static uint8_t pop(Cpu *c) { return c->stack[++c->sp]; }
static void jsr(Cpu *c,uint16_t target)
{ push(c,(uint8_t)(c->pc>>8)); push(c,(uint8_t)c->pc); c->pc=target; }
static void ret(Cpu *c)
{ uint8_t lo=pop(c); c->pc=(uint16_t)(lo|((unsigned)pop(c)<<8)); }
static uint8_t fetch(Cpu *c,const uint8_t *code)
{ assert(c->pc>=0x4000 && c->pc<0x6000); return code[c->pc++-0x4000u]; }
static void nz(Cpu *c,uint8_t v) { c->z=!v; }
static void reference(Cpu *c,const uint8_t *code,unsigned shift)
{
    for (unsigned count=0;count<256u;++count) {
        if (c->pc==0x5803u+shift || c->pc==0x55cbu+shift ||
            c->pc==0x560du+shift) return;
        uint8_t op=fetch(c,code),v,k;
        switch (op) {
        case 0xa5: k=fetch(c,code); c->a=c->ram[k]; nz(c,c->a); break;
        case 0xa9: c->a=fetch(c,code); nz(c,c->a); break;
        case 0x48: push(c,c->a); break;
        case 0x68: c->a=pop(c); nz(c,c->a); break;
        case 0xda: push(c,c->x); break;
        case 0xfa: c->x=pop(c); nz(c,c->x); break;
        case 0x1a: ++c->a; nz(c,c->a); break;
        case 0x3a: --c->a; nz(c,c->a); break;
        case 0xe6: k=fetch(c,code); ++c->ram[k]; nz(c,c->ram[k]); break;
        case 0x85: k=fetch(c,code); c->ram[k]=c->a; break;
        case 0xc9: v=fetch(c,code); c->z=c->a==v; c->c=c->a>=v; break;
        case 0x29: c->a&=fetch(c,code); nz(c,c->a); break;
        case 0x4a: c->c=c->a&1u; c->a>>=1; nz(c,c->a); break;
        case 0xf0: case 0xd0: case 0x90: {
            int8_t delta=(int8_t)fetch(c,code);
            if ((op==0xf0 && c->z) || (op==0xd0 && !c->z) ||
                (op==0x90 && !c->c)) c->pc=(uint16_t)(c->pc+delta);
            break;
        }
        case 0x20: {
            unsigned lo=fetch(c,code),hi=fetch(c,code);
            uint16_t target=(uint16_t)(lo|(hi<<8));
            if (target==0x44e7u+(shift ? 6u : 0u)) {
                c->bank=(uint8_t)(c->ram[0]+c->a);
            } else jsr(c,target);
            break;
        }
        case 0x44: {
            int8_t delta=(int8_t)fetch(c,code);
            jsr(c,(uint16_t)(c->pc+delta)); break;
        }
        case 0x60: ret(c); break;
        default: fprintf(stderr,"opcode %02x at %04x\n",op,c->pc-1); abort();
        }
    }
    abort();
}
/* Controlled external $5803 effects exercise resumed live predicates.
 * This stub is applied identically to both sides of the comparison. */
static uint8_t external(Cpu *c,unsigned n)
{
    uint8_t value=(uint8_t)(c->x+c->ram[0x3f]+n);
    c->ram[0x43]^=0x5a;
    if (n==1u) c->ram[0xb6]^=0x80;
    c->bank=(uint8_t)(c->bank+1u);
    return value;
}
static void map(void *ctx,unsigned n,uint8_t bank)
{ assert(n==3); ((Cpu *)ctx)->bank=bank; }
static void exhaustive(const TheronV1SceneOpenScanSource *s,const uint8_t *code)
{
    unsigned shift=s->jp ? 0u : 2u;
    Cpu a,b;
    for (unsigned mask=0;mask<8;++mask) for (unsigned high=0;high<256;++high)
    for (unsigned variant=0;variant<4;++variant) {
        memset(&a,0,sizeof a);
        a.pc=(uint16_t)(0x55b1u+shift); a.sp=0xff;
        a.ram[0]=0x68; a.ram[0x3f]=(uint8_t)variant;
        a.ram[0x43]=(uint8_t)(variant==3 ? 255u : variant);
        a.ram[0x36]=(uint8_t)(variant==3 ? 0xfeu : 7u);
        a.ram[0x37]=(uint8_t)high;
        a.ram[0xb8]=(uint8_t)(mask&1u);
        a.ram[0xb7]=(uint8_t)(mask&2u);
        a.ram[0xb6]=(uint8_t)(mask&4u);
        b=a;
        TheronV1BitmapBlockBus bus={&b,NULL,NULL,NULL};
        TheronV1SceneOpenScan state={0}; TheronV1SceneOpenScanCall call={0};
        TheronV1SceneOpenScanRoute r=theron_v1_scene_open_scan_begin(s,b.pc,b.ram,
            sizeof b.ram,&bus,map,false,&state,&call);
        for (unsigned n=1;n<5;++n) {
            reference(&a,code,shift);
            assert(a.pc==call.next_pc && a.a==call.a && a.bank==b.bank);
            assert(!memcmp(a.ram,b.ram,sizeof a.ram));
            if (r!=THERON_OPEN_SCAN_CALL_5803) {
                assert((r==THERON_OPEN_SCAN_DRAW_ITEM && a.pc==0x55cbu+shift) ||
                    (r==THERON_OPEN_SCAN_STOP_ITEM && a.pc==0x560du+shift));
                break;
            }
            assert(a.x==call.x && state.pending);
            b.x=call.x;
            uint8_t av=external(&a,n),bv=external(&b,n);
            assert(av==bv); a.a=av; ret(&a);
            r=theron_v1_scene_open_scan_resume(s,b.ram,sizeof b.ram,bv,false,&state,&call);
            assert(n<4);
        }
    }
}
static const char *field(const char *l,const char *k)
{ const char *p=strstr(l,k); assert(p); return p+strlen(k); }
static unsigned num(const char *l,const char *k)
{ unsigned v; assert(sscanf(field(l,k),"%x",&v)==1); return v; }
static unsigned nib(char c)
{ if (c>='0' && c<='9') return (unsigned)(c-'0'); assert(c>='a' && c<='f'); return (unsigned)(c-'a'+10); }
static void unpack(const char *p,uint8_t *out)
{ for (unsigned i=0;i<8192;++i) out[i]=(uint8_t)(16*nib(p[2*i])+nib(p[2*i+1])); }
static void trace(const TheronV1SceneOpenScanSource *s,const char *path)
{
    FILE *f=fopen(path,"r"); assert(f);
    char line[20000]; Cpu c={0}; unsigned calls=0;
    TheronV1SceneOpenScan state={0}; TheronV1SceneOpenScanCall call={0};
    TheronV1SceneOpenScanRoute r=THERON_OPEN_SCAN_INVALID;
    bool active=false;
    while (fgets(line,sizeof line,f)) {
        if (strncmp(line,"snap ",5)) continue;
        unsigned pc=num(line,"pc=");
        if (!s->jp) {
            assert(num(line,"mpr0=")==0xff && num(line,"mpr1=")==0xf8 &&
                num(line,"mpr2=")==0x68 && num(line,"mpr5=")==0x70 &&
                num(line,"mpr7=")==0x00);
        }
        if (pc==(s->jp ? 0x55b1u : 0x55b3u)) {
            unpack(field(line,"ram="),c.ram); c.bank=(uint8_t)num(line,"m3=");
            TheronV1BitmapBlockBus bus={&c,NULL,NULL,NULL};
            active=true;
            r=theron_v1_scene_open_scan_begin(s,(uint16_t)pc,c.ram,sizeof c.ram,
                &bus,map,false,&state,&call);
        } else if (active && (pc==(s->jp ? 0x5803u : 0x5805u) ||
            pc==(s->jp ? 0x55cbu : 0x55cdu) || pc==(s->jp ? 0x560du : 0x560fu))) {
            if (call.next_pc!=pc || call.a!=num(line,"a=")) fprintf(stderr,"open pc=%04x expected=%04x A=%02x got=%02x route=%d\n",pc,call.next_pc,num(line,"a="),call.a,r);
            assert(call.next_pc==pc && call.a==num(line,"a="));
            uint8_t expected[8192]; unpack(field(line,"ram="),expected);
            memcpy(expected+0x100,c.ram+0x100,0x100);
            assert(!memcmp(expected,c.ram,sizeof expected));
            assert(c.bank==num(line,"m3="));
            assert(r==(pc==(s->jp ? 0x55cbu : 0x55cdu) ? THERON_OPEN_SCAN_DRAW_ITEM :
                                     THERON_OPEN_SCAN_STOP_ITEM));
            ++calls; active=false;
        }
    }
    assert(calls==(s->jp ? 3u : 2u)); fclose(f);
}
static int run(const char *path,const char *md5,bool check_trace)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); assert(data);
    assert(fread(data,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1SceneOpenScanSource source,save;
    assert(theron_v1_scene_open_scan_read(data,(size_t)n,md5,&source));
    save=source; data[0]^=1;
    assert(!theron_v1_scene_open_scan_read(data,(size_t)n,md5,&source));
    assert(!memcmp(&source,&save,sizeof source)); data[0]^=1;
    uint8_t code[8192]; size_t base=source.jp ? 0x81800u : 0x82000u;
    assert(scene_media_copy_user(data,(size_t)n,md5,base,code,sizeof code));
    exhaustive(&source,code);
    if (check_trace) trace(&source,getenv(source.jp ? "FIRESTAFF_THERON_OPEN_SCAN_TRACE" :
        "FIRESTAFF_THERON_US_OPEN_SCAN_TRACE"));
    free(data); return 0;
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned n=0;
    for (unsigned i=0;i<4;++i) if (paths[i]) {
        if (run(paths[i],ids[i],((i==0 && getenv("FIRESTAFF_THERON_OPEN_SCAN_TRACE")) ||
            (i>=2 && getenv("FIRESTAFF_THERON_US_OPEN_SCAN_TRACE"))))) return 1;
        ++n;
    }
    if (!n) return 77;
    puts("PASS: source open scan"); return 0;
}

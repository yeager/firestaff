#include "theron_v1_scene_project_arithmetic.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t ram[8192],a,x,y,stack[256],sp;
    bool c,z;
} Cpu;
static uint8_t fetch(const uint8_t *code,uint16_t *pc)
{ assert(*pc>=0x4000 && *pc<0x6000); return code[(*pc)++-0x4000u]; }
static uint16_t word(const uint8_t *code,uint16_t *pc)
{ unsigned lo=fetch(code,pc); return (uint16_t)(lo|((unsigned)fetch(code,pc)<<8)); }
static void push(Cpu *c,uint8_t v) { c->stack[c->sp--]=v; }
static uint8_t pop(Cpu *c) { return c->stack[++c->sp]; }
static unsigned index_ram(uint16_t a)
{ assert(a>=0x2000 && a<0x4000); return a-0x2000u; }
static void nz(Cpu *c,uint8_t v) { c->z=!v; }
static void reference(Cpu *c,const uint8_t *code,unsigned shift)
{
    uint16_t pc=(uint16_t)(0x570du+shift);
    unsigned depth=0;
    for (unsigned count=0;count<20000u;++count) {
        uint16_t at=pc;
        uint8_t op=fetch(code,&pc),k,v;
        unsigned n;
        switch(op) {
        case 0x73: {
            unsigned src=index_ram(word(code,&pc)),dst=index_ram(word(code,&pc));
            unsigned len=word(code,&pc);
            assert(src+len<=8192 && dst+len<=8192);
            for (unsigned i=0;i<len;++i) c->ram[dst+i]=c->ram[src+i];
            break;
        }
        case 0x20: {
            uint16_t dest=word(code,&pc),ret=(uint16_t)(pc-1);
            push(c,(uint8_t)(ret>>8)); push(c,(uint8_t)ret); ++depth;
            pc=dest; break;
        }
        case 0x60:
            if (!depth) return;
            k=pop(c); pc=(uint16_t)((k|((unsigned)pop(c)<<8))+1u); --depth; break;
        case 0xa6: k=fetch(code,&pc); c->x=c->ram[k]; nz(c,c->x); break;
        case 0xa5: k=fetch(code,&pc); c->a=c->ram[k]; nz(c,c->a); break;
        case 0xad: k=(uint8_t)index_ram(word(code,&pc)); c->a=c->ram[k]; nz(c,c->a); break;
        case 0xa0: c->y=fetch(code,&pc); nz(c,c->y); break;
        case 0xa9: c->a=fetch(code,&pc); nz(c,c->a); break;
        case 0x85: k=fetch(code,&pc); c->ram[k]=c->a; break;
        case 0x86: k=fetch(code,&pc); c->ram[k]=c->x; break;
        case 0x84: k=fetch(code,&pc); c->ram[k]=c->y; break;
        case 0x64: k=fetch(code,&pc); c->ram[k]=0; break;
        case 0x82: c->x=0; nz(c,c->x); break;
        case 0xc2: c->y=0; nz(c,c->y); break;
        case 0x05: c->a|=c->ram[fetch(code,&pc)]; nz(c,c->a); break;
        case 0x25: c->a&=c->ram[fetch(code,&pc)]; nz(c,c->a); break;
        case 0x49: c->a^=fetch(code,&pc); nz(c,c->a); break;
        case 0x18: c->c=false; break;
        case 0x38: c->c=true; break;
        case 0x65: k=fetch(code,&pc); n=c->a+c->ram[k]+c->c;
            c->a=(uint8_t)n; c->c=n>255; nz(c,c->a); break;
        case 0x69: v=fetch(code,&pc); n=c->a+v+c->c;
            c->a=(uint8_t)n; c->c=n>255; nz(c,c->a); break;
        case 0xe5: k=fetch(code,&pc); n=(unsigned)c->a+255u-c->ram[k]+c->c;
            c->a=(uint8_t)n; c->c=n>255; nz(c,c->a); break;
        case 0xc5: k=fetch(code,&pc); c->c=c->a>=c->ram[k];
            c->z=c->a==c->ram[k]; break;
        case 0xc9: v=fetch(code,&pc); c->c=c->a>=v; c->z=c->a==v; break;
        case 0x46: k=fetch(code,&pc); c->c=c->ram[k]&1u;
            c->ram[k]>>=1; nz(c,c->ram[k]); break;
        case 0x66: k=fetch(code,&pc); v=c->ram[k]; c->ram[k]=(uint8_t)((v>>1)|(c->c<<7));
            c->c=v&1u; nz(c,c->ram[k]); break;
        case 0x06: k=fetch(code,&pc); c->c=c->ram[k]&128u;
            c->ram[k]<<=1; nz(c,c->ram[k]); break;
        case 0x26: k=fetch(code,&pc); v=c->ram[k]; c->ram[k]=(uint8_t)((v<<1)|c->c);
            c->c=v&128u; nz(c,c->ram[k]); break;
        case 0x0a: c->c=c->a&128u; c->a<<=1; nz(c,c->a); break;
        case 0x4a: c->c=c->a&1u; c->a>>=1; nz(c,c->a); break;
        case 0x2a: v=c->a; c->a=(uint8_t)((v<<1)|c->c); c->c=v&128u; nz(c,c->a); break;
        case 0xe6: k=fetch(code,&pc); ++c->ram[k]; nz(c,c->ram[k]); break;
        case 0xc8: ++c->y; nz(c,c->y); break;
        case 0xe8: ++c->x; nz(c,c->x); break;
        case 0x88: --c->y; nz(c,c->y); break;
        case 0xaa: c->x=c->a; nz(c,c->x); break;
        case 0xa8: c->y=c->a; nz(c,c->y); break;
        case 0x8a: c->a=c->x; nz(c,c->a); break;
        case 0x98: c->a=c->y; nz(c,c->a); break;
        case 0x22: v=c->a; c->a=c->x; c->x=v; break;
        case 0x5a: push(c,c->y); break;
        case 0x7a: c->y=pop(c); nz(c,c->y); break;
        case 0xf0: case 0xd0: case 0x90: case 0xb0: case 0x80: {
            int8_t d=(int8_t)fetch(code,&pc);
            if ((op==0xf0 && c->z) || (op==0xd0 && !c->z) ||
                (op==0x90 && !c->c) || (op==0xb0 && c->c) || op==0x80)
                pc=(uint16_t)(pc+d);
            break;
        }
        default: fprintf(stderr,"opcode %02x at %04x\n",op,at); abort();
        }
    }
    abort();
}
static int run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); if (!f || fseek(f,0,SEEK_END)) return 1;
    long n=ftell(f); if (n<=0 || fseek(f,0,SEEK_SET)) return 1;
    uint8_t *data=malloc((size_t)n); assert(data);
    assert(fread(data,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1SceneProjectArithmeticSource source,save;
    assert(theron_v1_scene_project_arithmetic_read(data,(size_t)n,md5,&source));
    save=source; data[0]^=1;
    assert(!theron_v1_scene_project_arithmetic_read(data,(size_t)n,md5,&source));
    assert(!memcmp(&source,&save,sizeof source)); data[0]^=1;
    uint8_t code[8192];
    assert(scene_media_copy_user(data,(size_t)n,md5,source.jp?0x81800u:0x82000u,
        code,sizeof code));
    Cpu a,b;
    uint32_t seed=0x5c42e19bu;
    for (unsigned i=0;i<4096;++i) {
        for (unsigned j=0;j<sizeof a.ram;++j) {
            seed=seed*1664525u+1013904223u; a.ram[j]=(uint8_t)(seed>>24);
        }
        /* Include zero, one, maximal and boundary divisors and operands. */
        static const uint8_t edge[]={0,1,2,3,7,15,30,63,127,128,254,255};
        if (i<sizeof edge*256u) a.ram[0xba]=edge[i/256u];
        if (i<256) { a.ram[0xb8]=(uint8_t)i; a.ram[0xb9]=0; }
        a.a=(uint8_t)i; a.x=(uint8_t)(i>>3); a.y=(uint8_t)(i>>5);
        a.c=(i&1u)!=0; a.z=(i&2u)!=0; a.sp=255;
        b=a;
        TheronV1SceneProjectArithmeticResult out;
        assert(theron_v1_scene_project_arithmetic(&source,b.ram,sizeof b.ram,false,&out));
        reference(&a,code,source.jp?0u:2u);
        if (out.a!=a.a || out.x!=a.x || out.y!=a.y || memcmp(a.ram,b.ram,sizeof a.ram)) {
            fprintf(stderr,"case %u AXY source=%02x/%02x/%02x native=%02x/%02x/%02x\n",
                i,a.a,a.x,a.y,out.a,out.x,out.y);
            for (unsigned j=0;j<sizeof a.ram;++j) if (a.ram[j]!=b.ram[j])
                fprintf(stderr,"$%02x source=%02x native=%02x\n",j,a.ram[j],b.ram[j]);
            abort();
        }
    }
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
        if (run(paths[i],ids[i])) return 1;
        ++n;
    }
    if (!n) return 77;
    puts("PASS: source project arithmetic"); return 0;
}

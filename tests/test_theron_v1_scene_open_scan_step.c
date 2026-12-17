#include "theron_v1_scene_open_scan_step.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t ram[8192],a,x,y,bank;
    const uint8_t *window;
} Cpu;
static uint8_t read_bus(void *ctx,uint16_t address)
{
    Cpu *c=ctx; assert(address>=0x6000 && address<0x8000);
    return c->window[address-0x6000u];
}
static uint8_t fetch(const uint8_t *code,uint16_t *pc)
{ assert(*pc>=0x4000 && *pc<0x6000); return code[(*pc)++-0x4000u]; }
/* Execute only the authenticated $5803/$5B0D instructions. */
static void reference(Cpu *c,const uint8_t *code,unsigned shift)
{
    uint16_t pc=(uint16_t)(0x5803u+shift),ret=0;
    bool z=false,carry=false;
    for (unsigned n=0;n<200;++n) {
        if (pc==0x5814u+shift) return;
        uint8_t op=fetch(code,&pc),k,v;
        switch (op) {
        case 0xa5: k=fetch(code,&pc); c->a=c->ram[k]; z=!c->a; break;
        case 0xa8: c->y=c->a; z=!c->y; break;
        case 0xf0: case 0xd0: case 0x90: {
            int8_t d=(int8_t)fetch(code,&pc);
            if ((op==0xf0 && z) || (op==0xd0 && !z) ||
                (op==0x90 && !carry)) pc=(uint16_t)(pc+d);
            break;
        }
        case 0x29: c->a&=fetch(code,&pc); z=!c->a; break;
        case 0x1a: ++c->a; z=!c->a; break;
        case 0x20: {
            unsigned lo=fetch(code,&pc),hi=fetch(code,&pc);
            assert(!ret && (lo|(hi<<8))==0x5b0du+shift);
            ret=pc; pc=(uint16_t)(lo|(hi<<8)); break;
        }
        case 0x60: assert(ret); pc=ret; ret=0; break;
        case 0x86: k=fetch(code,&pc); c->ram[k]=c->x; break;
        case 0x64: k=fetch(code,&pc); c->ram[k]=0; break;
        case 0x82: c->x=0; z=true; break;
        case 0xc2: c->y=0; z=true; break;
        case 0x4a: carry=c->a&1u; c->a>>=1; z=!c->a; break;
        case 0x85: k=fetch(code,&pc); c->ram[k]=c->a; break;
        case 0x8a: c->a=c->x; z=!c->a; break;
        case 0x18: carry=false; break;
        case 0x65: {
            k=fetch(code,&pc); unsigned sum=c->a+c->ram[k]+carry;
            c->a=(uint8_t)sum; carry=sum>255u; z=!c->a; break;
        }
        case 0xaa: c->x=c->a; z=!c->x; break;
        case 0x98: c->a=c->y; z=!c->a; break;
        case 0x06:
            k=fetch(code,&pc); carry=c->ram[k]&0x80u;
            c->ram[k]<<=1; z=!c->ram[k]; break;
        case 0x26:
            k=fetch(code,&pc); v=c->ram[k]; c->ram[k]=(uint8_t)((v<<1)|carry);
            carry=v&0x80u; z=!c->ram[k]; break;
        case 0xa6: k=fetch(code,&pc); c->x=c->ram[k]; z=!c->x; break;
        case 0xbd: {
            unsigned lo=fetch(code,&pc),hi=fetch(code,&pc);
            c->a=read_bus(c,(uint16_t)((lo|(hi<<8))+c->x)); z=!c->a; break;
        }
        case 0xa2: c->x=fetch(code,&pc); z=!c->x; break;
        default: fprintf(stderr,"opcode %02x at %04x\n",op,pc-1); abort();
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
    TheronV1SceneOpenScanStepSource source,save;
    assert(theron_v1_scene_open_scan_step_read(data,(size_t)n,md5,&source));
    save=source; data[0]^=1;
    assert(!theron_v1_scene_open_scan_step_read(data,(size_t)n,md5,&source));
    assert(!memcmp(&source,&save,sizeof source)); data[0]^=1;
    uint8_t code[8192],table[8192]; size_t base=source.jp ? 0x81800u : 0x82000u;
    assert(scene_media_copy_user(data,(size_t)n,md5,base,code,sizeof code));
    assert(scene_media_copy_user(data,(size_t)n,md5,base+8192u*12u,table,sizeof table));
    Cpu a={0},b={0}; a.window=b.window=table;
    for (unsigned x=0;x<256;++x) for (unsigned dir=0;dir<4;++dir)
    for (unsigned index=0;index<256;++index) {
        a.ram[0x3f]=b.ram[0x3f]=(uint8_t)dir;
        a.ram[0x29]=b.ram[0x29]=(uint8_t)index;
        a.ram[0x14]=b.ram[0x14]=0xa5;
        a.ram[0x15]=b.ram[0x15]=0xa5;
        a.ram[0x43]=b.ram[0x43]=0xa5;
        a.ram[0xc4]=b.ram[0xc4]=0xa5;
        a.x=(uint8_t)x; a.a=a.y=0x5a;
        TheronV1SceneOpenScanCall call={(uint16_t)(source.jp?0x5803:0x5805),0x5a,(uint8_t)x};
        TheronV1BitmapBlockBus bus={&b,read_bus,NULL,NULL};
        TheronV1SceneOpenScanStep result={0};
        assert(theron_v1_scene_open_scan_step(&source,&call,b.ram,sizeof b.ram,
            &bus,false,&result));
        reference(&a,code,source.jp?0u:2u);
        assert(result.next_pc==(source.jp?0x5764:0x5766) &&
            result.a==a.a && result.x==a.x && result.y==a.y &&
            !memcmp(a.ram,b.ram,sizeof a.ram));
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
    puts("PASS: source open scan step"); return 0;
}

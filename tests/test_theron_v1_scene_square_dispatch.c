#include "theron_v1_scene_square_dispatch.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Independent instruction interpreter for the source dispatch only. Stops
 * before any external routine. Code bytes come from the authenticated media. */
static uint16_t interpret(const uint8_t *code,uint16_t shift,uint8_t *ram,
    uint8_t tile)
{
    uint16_t pc=(uint16_t)(0x5553u+shift);
    uint8_t a=tile&0xe0u,x=tile,y=0;
    bool z=false;
    const uint16_t stops[]={0x55b1,0x5678,0x568d,0x56d1,0x56ed,0x5705};
    for (unsigned count=0;count<128u;++count) {
        for (unsigned i=0;i<sizeof stops/sizeof stops[0];++i)
            if (pc==stops[i]+shift) return pc;
        assert(pc>=0x5553u+shift && pc<0x5705u+shift);
        uint8_t op=code[pc++-0x4000u],v,k;
        switch (op) {
        case 0xa5: k=code[pc++-0x4000u]; a=ram[k]; z=!a; break;
        case 0xa9: a=code[pc++-0x4000u]; z=!a; break;
        case 0xa2: x=code[pc++-0x4000u]; z=!x; break;
        case 0x29: a&=code[pc++-0x4000u]; z=!a; break;
        case 0xc9: z=a==code[pc++-0x4000u]; break;
        case 0xaa: x=a; z=!x; break;
        case 0xa8: y=a; z=!y; break;
        case 0x85: k=code[pc++-0x4000u]; ram[k]=a; break;
        case 0x86: k=code[pc++-0x4000u]; ram[k]=x; break;
        case 0x84: k=code[pc++-0x4000u]; ram[k]=y; break;
        case 0x64: k=code[pc++-0x4000u]; ram[k]=0; break;
        case 0x9c: {
            unsigned lo=code[pc++-0x4000u],hi=code[pc++-0x4000u];
            unsigned addr=lo|(hi<<8); assert(addr>=0x2000 && addr<0x4000);
            ram[addr-0x2000u]=0; break;
        }
        case 0x83:
            v=code[pc++-0x4000u]; k=code[pc++-0x4000u];
            z=!(v&ram[k]); break;
        case 0xf0: case 0xd0: case 0x80: {
            int8_t delta=(int8_t)code[pc++-0x4000u];
            if (op==0x80 || (op==0xf0 ? z : !z)) pc=(uint16_t)(pc+delta);
            break;
        }
        case 0x4c: {
            unsigned lo=code[pc++-0x4000u],hi=code[pc++-0x4000u];
            pc=(uint16_t)(lo|(hi<<8)); break;
        }
        default: fprintf(stderr,"unexpected opcode %02x at %04x\n",op,pc-1); abort();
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
    TheronV1SceneSquareDispatchSource source,save;
    assert(theron_v1_scene_square_dispatch_read(data,(size_t)n,md5,&source));
    save=source; data[0]^=1;
    assert(!theron_v1_scene_square_dispatch_read(data,(size_t)n,md5,&source));
    assert(!memcmp(&source,&save,sizeof source)); data[0]^=1;
    uint8_t code[8192]={0},a[8192],b[8192];
    size_t base=source.jp ? 0x81800u : 0x82000u;
    assert(scene_media_copy_user(data,(size_t)n,md5,base,code,sizeof code));
    unsigned shift=source.jp ? 0u : 2u;
    /* Exercise every tile and direction byte against the actual regional
     * instructions. These are control-flow inputs, not game data fixtures. */
    memset(a,0xa5,sizeof a); memset(b,0xa5,sizeof b);
    for (unsigned tile=0;tile<256u;++tile) for (unsigned dir=0;dir<256u;++dir) {
        memset(a,0xa5,0x800); memset(b,0xa5,0x800);
        a[0x3f]=b[0x3f]=(uint8_t)dir;
        a[0x47]=b[0x47]=(uint8_t)(tile&0xe0u);
        a[0x48]=b[0x48]=(uint8_t)(tile&0x1fu);
        a[0xb9]=b[0xb9]=(uint8_t)(((tile>>3)^dir)&1u);
        TheronV1SceneSquareScanResult scan={(uint8_t)tile,0,
            (uint16_t)((tile&0xe0u ? 0x5629u : 0x555au)+shift)};
        uint16_t expected=interpret(code,(uint16_t)shift,b,(uint8_t)tile),next=0;
        assert(theron_v1_scene_square_dispatch(&source,&scan,a,sizeof a,false,&next));
        if (next!=expected || memcmp(a,b,sizeof a)) {
            fprintf(stderr,"tile=%02x dir=%02x next=%04x expected=%04x\n",
                tile,dir,next,expected); abort();
        }
        next=0x1234; scan.next_pc^=1;
        assert(!theron_v1_scene_square_dispatch(&source,&scan,a,sizeof a,false,&next));
        assert(next==0x1234 && !memcmp(a,b,sizeof a));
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
    puts("PASS: source scene square dispatch"); return 0;
}

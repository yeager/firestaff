#include "theron_v1_scene_open_project.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t ram[8192],a,x,y; bool c,z; } Cpu;
static uint8_t fetch(const uint8_t *code,uint16_t *pc)
{ assert(*pc>=0x4000 && *pc<0x6000); return code[(*pc)++-0x4000u]; }
/* Execute only the regional $5768..$57BE or $57C3..$57CA source.
 * The $570D call is a boundary and is never simulated here. */
static void reference(Cpu *c,const uint8_t *code,uint16_t pc,uint16_t stop)
{
    for (unsigned n=0;n<200;++n) {
        if (pc==stop) return;
        uint8_t op=fetch(code,&pc),k,v;
        switch (op) {
        case 0x86: k=fetch(code,&pc); c->ram[k]=c->x; break;
        case 0x64: k=fetch(code,&pc); c->ram[k]=0; break;
        case 0xa5: k=fetch(code,&pc); c->a=c->ram[k]; c->z=!c->a; break;
        case 0xa9: c->a=fetch(code,&pc); c->z=!c->a; break;
        case 0x0a: c->c=c->a&0x80u; c->a<<=1; c->z=!c->a; break;
        case 0x26:
            k=fetch(code,&pc); v=c->ram[k]; c->ram[k]=(uint8_t)((v<<1)|c->c);
            c->c=v&0x80u; c->z=!c->ram[k]; break;
        case 0x18: c->c=false; break;
        case 0x65: {
            k=fetch(code,&pc); unsigned sum=c->a+c->ram[k]+c->c;
            c->a=(uint8_t)sum; c->c=sum>255u; c->z=!c->a; break;
        }
        case 0x69: {
            v=fetch(code,&pc); unsigned sum=c->a+v+c->c;
            c->a=(uint8_t)sum; c->c=sum>255u; c->z=!c->a; break;
        }
        case 0x90: {
            int8_t d=(int8_t)fetch(code,&pc); if (!c->c) pc=(uint16_t)(pc+d); break;
        }
        case 0xe6: k=fetch(code,&pc); ++c->ram[k]; c->z=!c->ram[k]; break;
        case 0x85: k=fetch(code,&pc); c->ram[k]=c->a; break;
        case 0xc5:
            k=fetch(code,&pc); c->c=c->a>=c->ram[k]; c->z=c->a==c->ram[k]; break;
        case 0x1a: ++c->a; c->z=!c->a; break;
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
    TheronV1SceneOpenProjectSource source,save;
    assert(theron_v1_scene_open_project_read(data,(size_t)n,md5,&source));
    TheronV1SceneProjectArithmeticSource arithmetic;
    assert(theron_v1_scene_project_arithmetic_read(data,(size_t)n,md5,&arithmetic));
    save=source; data[0]^=1;
    assert(!theron_v1_scene_open_project_read(data,(size_t)n,md5,&source));
    assert(!memcmp(&source,&save,sizeof source)); data[0]^=1;
    uint8_t code[8192]; unsigned shift=source.jp ? 0u : 2u;
    assert(scene_media_copy_user(data,(size_t)n,md5,
        source.jp ? 0x81800u : 0x82000u,code,sizeof code));
    Cpu a={0},b={0};
    for (unsigned x=0;x<256;++x) for (unsigned y=0;y<256;++y)
    for (unsigned variant=0;variant<4;++variant) {
        a.ram[0x42]=b.ram[0x42]=(uint8_t)x;
        a.ram[0x43]=b.ram[0x43]=(uint8_t)y;
        a.ram[0x29]=b.ram[0x29]=(uint8_t)(x^y^(variant*85u));
        a.ram[0x2d]=b.ram[0x2d]=(uint8_t)(x+y+variant);
        a.ram[0x2e]=b.ram[0x2e]=(uint8_t)(3u*x-y-variant);
        a.ram[0xbb]=b.ram[0xbb]=(uint8_t)(x+variant);
        a.a=b.a=(uint8_t)(y+variant); a.x=b.x=(uint8_t)x;
        a.y=b.y=(uint8_t)y;
        TheronV1SceneOpenScanStep step={(uint16_t)(0x5764u+shift),a.a,a.x,a.y};
        TheronV1SceneOpenProject state={0}; TheronV1SceneOpenProjectCall call={0};
        assert(theron_v1_scene_open_project_begin(&source,&step,&state,&call));
        assert(call.pc==step.next_pc && call.a==a.a && call.x==a.x && call.y==a.y);
        assert(theron_v1_scene_open_project_after_save(&source,&state,b.ram,
            sizeof b.ram,b.a,b.x,b.y,false,&call));
        reference(&a,code,(uint16_t)(0x5768u+shift),(uint16_t)(0x57c0u+shift));
        assert(b.ram[0xbb]==(uint8_t)(y+variant));
        assert(call.pc==0x570du+shift && call.a==a.a && call.x==a.x && call.y==a.y);
        if (memcmp(a.ram,b.ram,sizeof a.ram)) {
            fprintf(stderr,"x=%u y=%u variant=%u\n",x,y,variant);
            for (unsigned i=0;i<8192;++i) if (a.ram[i]!=b.ram[i])
                fprintf(stderr,"$%04x source=%02x native=%02x\n",i,a.ram[i],b.ram[i]);
            abort();
        }
        if (x==0 && y<32u) {
            uint8_t composed[8192],separate[8192];
            memcpy(composed,b.ram,sizeof composed);
            memcpy(separate,b.ram,sizeof separate);
            TheronV1SceneOpenProject combined=state,split=state;
            TheronV1SceneOpenProjectCall c1,c2;
            TheronV1SceneProjectArithmeticResult result;
            assert(!theron_v1_scene_open_project_resolve(&source,&arithmetic,&combined,
                composed,sizeof composed,true,&c1));
            assert(!memcmp(composed,b.ram,sizeof composed) && combined.phase==state.phase);
            assert(theron_v1_scene_project_arithmetic(&arithmetic,separate,sizeof separate,false,&result));
            assert(theron_v1_scene_open_project_finish(&source,&split,separate,sizeof separate,result.a,&c2));
            assert(theron_v1_scene_open_project_resolve(&source,&arithmetic,&combined,
                composed,sizeof composed,false,&c1));
            assert(c1.pc==c2.pc && c1.a==c2.a && combined.phase==split.phase);
            assert(!memcmp(composed,separate,sizeof composed));
        }
        /* Control $570D's return and $BB independently at the test boundary. */
        a.a=b.a=(uint8_t)(y+variant*64u);
        a.ram[0xbb]=b.ram[0xbb]=(uint8_t)(x+variant*31u);
        assert(theron_v1_scene_open_project_finish(&source,&state,b.ram,
            sizeof b.ram,b.a,&call));
        reference(&a,code,(uint16_t)(0x57c3u+shift),(uint16_t)(0x57cau+shift));
        assert(call.pc==0x57cau+shift && call.a==a.a);
        assert(!memcmp(a.ram,b.ram,sizeof a.ram));
        assert(!theron_v1_scene_open_project_finish(&source,&state,b.ram,
            sizeof b.ram,b.a,&call));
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
    puts("PASS: source open project"); return 0;
}

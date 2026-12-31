/* Differential instruction-boundary check against the prior mapper owner.
 * The source window comes from the authenticated JP Track 02 image. */
#include "theron_v1_lift_mapper.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool push(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t v)
{
    if (!theron_v1_scene_cold_bus_write(b,(uint16_t)(0x2100u|c->sp),v)) return false;
    --c->sp; return true;
}
static bool pop(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,uint8_t *v)
{
    ++c->sp;
    return theron_v1_scene_cold_bus_read(b,(uint16_t)(0x2100u|c->sp),v);
}
static bool reference(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c,unsigned *cycles)
{
    unsigned second=c->pc>=0x44f1u, off=c->pc-(second?0x44f1u:0x44e7u);
    uint8_t v=0,lo=0,hi=0;
    switch(off) {
    case 0: if(!push(b,c,(uint8_t)(c->p|0x10u))) return false; ++c->pc; *cycles=3; break;
    case 1: if(!push(b,c,c->a)) return false; ++c->pc; *cycles=3; break;
    case 2: c->p&=(uint8_t)~1u; ++c->pc; *cycles=2; break;
    case 3: {
        if(!theron_v1_scene_cold_bus_read(b,0x2000,&v)) return false;
        uint8_t a=c->a; unsigned sum=a+v+(c->p&1u); c->a=(uint8_t)sum;
        c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|((~(a^v)&(a^c->a)&0x80u)?0x40u:0u));
        c->p=(uint8_t)((c->p&~0x82u)|(c->a&0x80u)|(c->a?0u:2u));
        c->pc+=2; *cycles=4; break;
    }
    case 5: if(!theron_v1_scene_cold_bus_set_mpr(b,second?4:3,c->a)) return false;
        c->pc+=2; *cycles=5; break;
    case 7: if(!pop(b,c,&c->a)) return false;
        c->p=(uint8_t)((c->p&~0x82u)|(c->a&0x80u)|(c->a?0u:2u));
        ++c->pc; *cycles=4; break;
    case 8: if(!pop(b,c,&c->p)) return false; c->p&=(uint8_t)~0x10u;
        ++c->pc; *cycles=4; break;
    case 9: if(!pop(b,c,&lo) || !pop(b,c,&hi)) return false;
        c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); *cycles=7; break;
    default: return false;
    }
    return true;
}
int main(int argc,char **argv)
{
    if(argc!=2) return 2;
    FILE *f=fopen(argv[1],"rb"); assert(f);
    static uint8_t ram[2][8192], cd[2][262144], bram[2][2048];
    assert(fseek(f,0x11800,SEEK_SET)==0);
    for(unsigned i=0;i<2;i++) {
        assert(fread(cd[i],1,8192,f)==8192);
        if(!i) assert(fseek(f,0x11800,SEEK_SET)==0);
    }
    fclose(f);
    for(unsigned sample=0;sample<256;sample++) for(unsigned second=0;second<2;second++) {
        TheronV1SceneColdMappedBus b[2];
        TheronV1ColdCpu c[2];
        for(unsigned i=0;i<2;i++) {
            memset(ram[i],0,sizeof ram[i]); memset(bram[i],0,sizeof bram[i]);
            ram[i][0]=(uint8_t)(sample^0x5a);
            ram[i][0x1ea]=0x0e; ram[i][0x1eb]=0xcd;
            TheronV1SceneColdBusStorage storage={.main_ram=ram[i],.main_size=sizeof ram[i],
                .cd_ram=cd[i],.cd_size=sizeof cd[i],.backup_ram=bram[i],.backup_size=sizeof bram[i]};
            const uint8_t mpr[]={0xff,0xf8,0x68,0x77,0x79,0x69,0x69,0};
            assert(theron_v1_scene_cold_bus_bind(&b[i],&storage,mpr,false));
            c[i]=(TheronV1ColdCpu){.pc=second?0x44f1:0x44e7,.a=(uint8_t)sample,
                .x=(uint8_t)(sample^0x55),.y=(uint8_t)(sample^0xaa),
                .p=(uint8_t)(sample&0xc7),.sp=0xe9};
        }
        unsigned steps=0;
        while(c[0].pc!=0xcd0fu) {
            unsigned n[2]={0};
            assert(steps++<8);
            assert(theron_v1_lift_mapper_step(&b[0],&c[0],&n[0]));
            assert(reference(&b[1],&c[1],&n[1]));
            assert(n[0]==n[1] && c[0].pc==c[1].pc && c[0].sp==c[1].sp &&
                c[0].a==c[1].a && c[0].x==c[1].x && c[0].y==c[1].y && c[0].p==c[1].p);
            assert(!memcmp(ram[0],ram[1],sizeof ram[0]) && !memcmp(b[0].mpr,b[1].mpr,8));
        }
        assert(steps==8 && b[0].mpr[second?4:3]==(uint8_t)(sample+(sample^0x5a)));
        TheronV1ColdCpu before=c[0]; unsigned n=0;
        assert(!theron_v1_lift_mapper_step(&b[0],&c[0],&n) && c[0].pc==before.pc);
    }
    return 0;
}

#include "theron_v1_syscard_psg_dispatch.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_psg.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Exercise the source owner and the production PSG register model together.
 * The event clock is the native owner's instruction boundary, in CPU cycles.
 * These are constructed entry states, not captured game execution. */
typedef struct {
    TheronV1Psg psg;
    struct { uint32_t address; uint8_t value; unsigned cycle; } events[32];
    unsigned count,cycle;
} Ports;
static bool port(void *ctx,uint32_t address,uint8_t value)
{
    Ports *p=ctx;
    assert(p->count<32);
    p->events[p->count].address=address;
    p->events[p->count].value=value;
    p->events[p->count++].cycle=p->cycle;
    if (address>=0x1fe800 && address<=0x1febff)
        return theron_v1_psg_write(&p->psg,(uint16_t)(address-0x1fe800),value);
    return address==0x1fec01 && value==0;
}
int main(void)
{
    static uint8_t ram[8192],cd[262144],backup[2048];
    static uint8_t rom[262144];
    bool have_rom=false;
    const char *path=getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
    if (path) {
        FILE *f=fopen(path,"rb"); assert(f);
        assert(!fseek(f,512,SEEK_SET) && fread(rom,1,sizeof rom,f)==sizeof rom);
        assert(fgetc(f)==EOF && !fclose(f)); have_rom=true;
    }
    uint8_t m[8]={255,248,128,129,105,106,107,0};
    for (unsigned k=0;k<5;k++) {
        memset(ram,0,sizeof ram); memset(cd,0,sizeof cd);
        /* Original $4018/$403F JSR $E0D8 bytes. */
        cd[24*8192+0x3a]=0x20; cd[24*8192+0x3b]=0xd8; cd[24*8192+0x3c]=0xe0;
        cd[24*8192+0x41]=0x20; cd[24*8192+0x42]=0xd8; cd[24*8192+0x43]=0xe0;
        bool ten=k==0, initialize=k<4;
        ram[0xff]=ten?0x10:1;
        ram[0xe7]=k==2?1:k==4?0x81:0;
        ram[0x2df]=k==3?2:k==2?1:0;
        memset(ram+0x47c,0x55,6); memset(ram+0x607,0x55,6);
        ram[0x1fe]=ten?0x3c:0x43; ram[0x1ff]=0x40;
        Ports p={0}; theron_v1_psg_init(&p.psg);
        assert(theron_v1_psg_write(&p.psg,1,0xff));
        for (unsigned ch=0;ch<6;ch++) {
            assert(theron_v1_psg_write(&p.psg,0,(uint8_t)ch));
            assert(theron_v1_psg_write(&p.psg,5,0xff));
            assert(theron_v1_psg_write(&p.psg,4,0xdf));
            assert(theron_v1_psg_write(&p.psg,6,31));
        }
        int16_t l,r; theron_v1_psg_sample(&p.psg,&l,&r); assert(l!=0 && r!=0);
        TheronV1SceneColdBusStorage s={ram,sizeof ram,cd,sizeof cd,backup,sizeof backup,0,0,0,port,&p};
        if (have_rom) { s.system_rom=rom; s.rom_size=sizeof rom; }
        TheronV1SceneColdMappedBus b;
        assert(theron_v1_scene_cold_bus_bind(&b,&s,m,false));
        TheronV1ColdCpu c={.pc=0xe0d8,.sp=0xfd,.a=ten?0x10:1,.x=0xff,.y=0x22,.p=0};
        unsigned n=0,steps=0; TheronV1PsgDispatchResult result;
        if (have_rom) {
            rom[0x4221]^=1u;
            assert(theron_v1_native_loaded_entry_step(&b,&c,&n)==THERON_LOADED_ENTRY_INVALID);
            assert(c.pc==0xe0d8 && c.sp==0xfd && !p.count);
            rom[0x4221]^=1u;
        }
        do {
            if (k<4u) {
                assert(theron_v1_native_loaded_entry_step(&b,&c,&n)==THERON_LOADED_ENTRY_STEP);
                result=(c.pc==0x403d || c.pc==0x4044) ?
                    THERON_PSG_DISPATCH_RETURN : THERON_PSG_DISPATCH_STEP;
            } else result=theron_v1_syscard_psg_dispatch_step(&b,&c,&n);
            assert(result>=0 && n>0);
            p.cycle+=n;
        } while (result==THERON_PSG_DISPATCH_STEP && ++steps<500);
        assert(result==THERON_PSG_DISPATCH_RETURN && c.pc==(ten?0x403d:0x4044));
        assert(c.sp==0xff && c.x==0xff && c.y==0x22 && b.mpr[6]==0x6b);
        assert(p.count==(initialize?12u:0u)+(k==1 || k==3?1u:0u));
        if (initialize) {
            for (unsigned i=0;i<6;i++) {
                unsigned j=2*i;
                assert(p.events[j].address==0x1fe800 && p.events[j].value==5-i);
                assert(p.events[j+1].address==0x1fe804 && p.events[j+1].value==0);
                assert(p.events[j+1].cycle==p.events[j].cycle+5);
                assert(p.psg.channel[i].control==0);
                assert(ram[0x47c+i]==(k==2?0x55:0));
                assert(ram[0x607+i]==(k==0 || k==1?0x55:0));
            }
            assert(p.psg.selected==0 && ram[0x2ed]==0 && ram[0x2de]==0xc0);
            theron_v1_psg_sample(&p.psg,&l,&r); assert(l==0 && r==0);
        } else {
            for (unsigned ch=0;ch<6;ch++) assert(p.psg.channel[ch].control==0xdf);
            theron_v1_psg_sample(&p.psg,&l,&r); assert(l!=0 && r!=0);
        }
        if (k==1 || k==3) assert(p.events[12].address==0x1fec01 && p.events[12].value==0);
    }
    puts("PSG dispatch register effects passed");
    return 0;
}

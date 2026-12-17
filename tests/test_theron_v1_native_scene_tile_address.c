#include "theron_v1_native_scene_tile_address.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { unsigned n; uint32_t port[8]; uint8_t value[8]; } Ports;
static bool port_write(void *ctx,uint32_t a,uint8_t v)
{
    Ports *p=ctx; assert(p->n<8); p->port[p->n]=a; p->value[p->n++]=v; return true;
}
static void run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneTileAddressSource s,save;
    assert(theron_v1_native_scene_tile_address_read(track,(size_t)len,md5,&s));
    save=s; track[0]^=1;
    assert(!theron_v1_native_scene_tile_address_read(track,(size_t)len,md5,&s));
    assert(!memcmp(&s,&save,sizeof s)); free(track);
    static uint8_t ram[8192],cd[262144],backup[2048];
    for (unsigned shared=0;shared<2;++shared) for (unsigned flip=0;flip<2;++flip)
    for (unsigned rows=0;rows<=7;++rows) for (unsigned masked=0;masked<2;++masked) {
        memset(ram,0,sizeof ram); memset(cd,0,sizeof cd); memset(backup,0,sizeof backup);
        memcpy(cd+8192u+0x6b2u,s.code,sizeof s.code);
        memcpy(cd+(s.map3_pc&0x1fffu),s.map3,sizeof s.map3);
        memcpy(cd+(s.map5_pc&0x1fffu),s.map5,sizeof s.map5);
        cd[0x11d]=0xab; cd[0x11e]=0xcd;
        ram[0]=0x68; ram[0x27]=(uint8_t)flip; ram[0x24]=(uint8_t)rows;
        ram[0x9b]=(uint8_t)masked; ram[0x9f]=0x0c;
        ram[0x21]=0x70; ram[0x22]=0x12; ram[0x92]=0x05;
        ram[0x1e0]=shared ? 5 : 0;
        if (shared) { ram[0x1df]=0x34; ram[0x1de]=0x22; ram[0x1dd]=1; }
        Ports ports={0};
        TheronV1SceneColdBusStorage st={.main_ram=ram,.main_size=sizeof ram,
            .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup,
            .write_other=port_write,.other_context=&ports};
        uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x75,0x70,0x69,0};
        TheronV1SceneColdMappedBus bus;
        assert(theron_v1_scene_cold_bus_bind(&bus,&st,mpr,false));
        TheronV1ColdCpu cpu={.pc=0xc6b2,.sp=shared?0xdc:0xdf,.y=4};
        unsigned steps=0,cycles=0;
        TheronV1NativeTileAddressResult r=THERON_NATIVE_TILE_ADDRESS_STEP;
        while (r==THERON_NATIVE_TILE_ADDRESS_STEP && steps++<2000)
            r=theron_v1_native_scene_tile_address_step(&s,&bus,&cpu,&cycles);
        assert(r==THERON_NATIVE_TILE_ADDRESS_TRANSFER && cpu.pc==0xc70d && cpu.sp==0xe0);
        assert(ram[0x20]==(shared?5:4) && bus.mpr[3]==(shared?0x74:0x74));
        if (shared) assert(ram[0xa0]==0x34 && ram[0xa1]==0x22);
        assert(bus.mpr[5]==(uint8_t)(0x68+(flip?9:1)));
        assert(ports.n==7);
        static const uint32_t pa[]={0x1fe000,0x1fe002,0x1fe003,0x1fe000,0x1fe002,0x1fe003,0x1fe000};
        static const uint8_t pv[]={1,0x75,0x12,0,0x75,0x12,2};
        assert(!memcmp(ports.port,pa,sizeof pa) && !memcmp(ports.value,pv,sizeof pv));
        assert(ram[0x99]==0x7d && ram[0x9a]==0x12);
        if (rows) {
            assert(ram[0x9b]&1);
            for (unsigned x=1;x<=rows;++x)
                assert(ram[0x61+x]==0 && ram[0x69+x]==0 && ram[0x71+x]==0 &&
                    ram[0x79+x]==0 && ram[0x81+x]==0xff);
            if (!masked) for (unsigned i=0;i<8;++i) assert(ram[0x82+i]==(i<rows ? 0xff : (i&1?0xcd:0xab)));
        }
    }
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_RAW")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_US_BIN};
    unsigned n=0;
    for (unsigned i=0;i<2;++i) if (paths[i]) { run(paths[i],ids[i]); ++n; }
    if (!n) return 77;
    puts("PASS: native scene tile address"); return 0;
}

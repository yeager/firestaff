#include "theron_v1_native_scene_tile_planes.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t rd(TheronV1SceneColdMappedBus *b,uint16_t a)
{ uint8_t v=0; assert(theron_v1_scene_cold_bus_read(b,a,&v)); return v; }
static void wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(b,a,v)); }
/* Independent source-level projection of the five plane transfers. */
static void reference(TheronV1SceneColdMappedBus *b,uint8_t y)
{
    uint8_t control=rd(b,0x209d),flag=rd(b,0x209e);
    uint16_t base=(uint16_t)(rd(b,0x20a0)|((unsigned)rd(b,0x20a1)<<8));
    static const unsigned masks[]={16,1,2,4,8},dst[]={0x2082,0x2062,0x206a,0x2072,0x207a};
    static const unsigned patch[]={0xc65e,0xc673,0xc686,0xc699,0xc6ac};
    if ((control&16u) && !(flag&64u)) wr(b,0x209b,1);
    for (unsigned i=0;i<5;++i) if ((control&masks[i]) &&
        (i!=0 || !(flag&64u))) {
        bool literal=flag&1u; flag>>=1; wr(b,0x209e,flag);
        uint16_t address;
        if (literal) {
            address=(uint16_t)(base+y); wr(b,0x2015,(uint8_t)(address>>8)); y+=8;
        } else {
            uint8_t lo=rd(b,(uint16_t)(base+y++)); wr(b,0x2014,lo);
            uint8_t hi=rd(b,(uint16_t)(base+y++));
            assert(theron_v1_scene_cold_bus_set_mpr(b,5,(uint8_t)(rd(b,0x2000)+10+(hi&3))));
            address=(uint16_t)(((uint16_t)(uint8_t)(lo+0xa0)<<8)|(hi&0xfc));
        }
        wr(b,patch[i],(uint8_t)address); wr(b,patch[i]+1,(uint8_t)(address>>8));
        for (unsigned j=0;j<8;++j) wr(b,(uint16_t)(dst[i]+j),rd(b,(uint16_t)(address+j)));
    }
}
static void run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneTilePlanesSource s,save;
    assert(theron_v1_native_scene_tile_planes_read(track,(size_t)len,md5,&s));
    save=s; track[0]^=1;
    assert(!theron_v1_native_scene_tile_planes_read(track,(size_t)len,md5,&s));
    assert(!memcmp(&s,&save,sizeof s)); free(track);
    static uint8_t ram[8192],cd[262144],backup[2048],rr[8192],rc[262144],rb[2048];
    const uint8_t flags[]={0,1,2,3,7,0x15,0x40,0xff};
    for (unsigned control=0;control<32;++control) for (unsigned j=0;j<sizeof flags;++j) {
        memset(ram,0,sizeof ram); memset(backup,0,sizeof backup);
        for (unsigned i=0;i<sizeof cd;++i) cd[i]=(uint8_t)((i*13u)%0x20u);
        memcpy(cd+8192u+0x64du,s.planes,sizeof s.planes);
        memcpy(cd+8192u+0x5e1u,s.helper,sizeof s.helper);
        memcpy(cd+(s.map3_pc&0x1fffu),s.map3,sizeof s.map3);
        memcpy(cd+(s.map5_pc&0x1fffu),s.map5,sizeof s.map5);
        ram[0]=0x68; ram[0x9d]=(uint8_t)control; ram[0x9e]=flags[j];
        ram[0xa0]=0; ram[0xa1]=0xa0;
        memcpy(rr,ram,sizeof ram); memcpy(rc,cd,sizeof cd); memcpy(rb,backup,sizeof backup);
        TheronV1SceneColdBusStorage st={.main_ram=ram,.main_size=sizeof ram,
            .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup};
        TheronV1SceneColdBusStorage rst={.main_ram=rr,.main_size=sizeof rr,
            .cd_ram=rc,.cd_size=sizeof rc,.backup_ram=rb,.backup_size=sizeof rb};
        uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x75,0x70,0x69,0};
        TheronV1SceneColdMappedBus bus,ref;
        assert(theron_v1_scene_cold_bus_bind(&bus,&st,mpr,false));
        assert(theron_v1_scene_cold_bus_bind(&ref,&rst,mpr,false));
        reference(&ref,1);
        TheronV1ColdCpu cpu={.pc=0xc64d,.a=1,.y=1,.sp=0xe0};
        unsigned steps=0,cycles=0;
        TheronV1NativeTilePlanesResult r=THERON_NATIVE_TILE_PLANES_STEP;
        while (r==THERON_NATIVE_TILE_PLANES_STEP && steps++<1000)
            r=theron_v1_native_scene_tile_planes_step(&s,&bus,&cpu,&cycles);
        assert(r==THERON_NATIVE_TILE_PLANES_READY && cpu.pc==0xc6b2 && cpu.sp==0xdf);
        assert(bus.mpr[5]==ref.mpr[5]);
        assert(ram[0x9b]==rr[0x9b] && ram[0x9e]==rr[0x9e]);
        assert(!memcmp(ram+0x62,rr+0x62,0x28) && !memcmp(ram+0x82,rr+0x82,8));
        assert(!memcmp(cd+8192u+0x64du,rc+8192u+0x64du,sizeof s.planes));
    }
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_RAW")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_US_BIN};
    unsigned n=0;
    for (unsigned i=0;i<2;++i) if (paths[i]) { run(paths[i],ids[i]); ++n; }
    if (!n) return 77;
    puts("PASS: native scene tile planes"); return 0;
}

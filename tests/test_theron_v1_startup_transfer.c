#include "theron_v1_startup_transfer.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const char *path,const char *md5,unsigned sector)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(track,(size_t)len,md5));
    assert((size_t)len>=((size_t)sector+1u)*2352u);
    const uint8_t *data=track+(size_t)sector*2352u+16u;
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    memcpy(ram+0x1800,data,2048);
    /* Seed the test's source bytes from the authenticated sector. */
    memcpy(ram+0x1e,data+0x1e,8);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x84,0x85,0x86,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Real outer JSR frame, followed by the helper's own BSR/JSR frames. */
    ram[0x1fa]=0x40; ram[0x1fb]=0x48;
    TheronV1ColdCpu cpu={.pc=0x383e,.sp=0xf9,.p=0x10,.a=1,.x=3,.y=2};
    unsigned cycles=0,services=0,steps=0;
    for (;steps<100;steps++) {
        TheronV1StartupTransferResult r=theron_v1_startup_transfer_step(&bus,&cpu,&cycles);
        assert(r!=THERON_STARTUP_TRANSFER_INVALID);
        if (r==THERON_STARTUP_TRANSFER_CD) {
            assert(cpu.pc==0xe009 && cycles==0);
            assert(ram[0x1f8]==0x42 && ram[0x1f9]==0x38);
            assert(!memcmp(ram+0xf8,ram+0x1e,8));
            /* Stub only the external service's return contract. */
            cpu.sp++; uint8_t lo=ram[0x100u+cpu.sp];
            cpu.sp++; uint8_t hi=ram[0x100u+cpu.sp];
            cpu.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
            cpu.a=services++ ? 0 : 1;
        } else if (r==THERON_STARTUP_TRANSFER_RETURN) break;
    }
    assert(steps<100 && services==2 && cpu.pc==0x4841 && cpu.sp==0xfb);
    assert(ram[0x1837]==0x1e && ram[0x1838]==0x20);
    ram[0x183e]^=1; cpu.pc=0x383e;
    assert(theron_v1_startup_transfer_step(&bus,&cpu,&cycles)==THERON_STARTUP_TRANSFER_INVALID);
    free(cd); free(track);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) check(jp,THERON_TRACK02_MD5_JP_BIN,0x4c4);
    if (us) check(us,THERON_TRACK02_MD5_US_BIN,0x4c5);
    puts("PASS: authentic startup transfer retry and return");
    return 0;
}

#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void check(const char *path, const char *md5, unsigned sector, bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long size=ftell(f); assert(size>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)size); assert(raw);
    assert(fread(raw,1,(size_t)size,f)==(size_t)size); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)size,md5));
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    unsigned bank=(0x80u-0x68u)*8192u;
    for (unsigned i=0;i<8192;i++) {
        size_t pos=(size_t)(sector+0x3e7u+i/2048u)*2352u+16u+i%2048u;
        assert(pos<(size_t)size); cd[bank+i]=raw[pos];
    }
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Live caller frames observed at the first regional helper invocation. */
    const uint8_t frames[]={0x15,0x43,0xbc,0x42,0x9c,0x42,0x60,0x4d};
    for (unsigned i=0;i<sizeof frames;i++) ram[0x1f8+i]=frames[i];
    assert(theron_v1_scene_cold_bus_write(&bus,0x4fd9,0x00));
    assert(theron_v1_scene_cold_bus_write(&bus,0x4fda,0x22));
    ram[0x200]=0; ram[0x201]=0;
    TheronV1ColdCpu cpu={.pc=jp ? 0x5729 : 0x56af,.sp=0xf7,.p=2,.a=0,.x=0,.y=2};
    unsigned cycles=0;
    for (unsigned i=0;i<100 && cpu.pc!=(jp ? 0x574e : 0x56d4);i++) {
        if (theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)!=THERON_LOADED_ENTRY_STEP) {
            fprintf(stderr,"regional helper rejected %04x sp=%02x (%s)\n",cpu.pc,cpu.sp,jp?"JP":"US");
            abort();
        }
        assert(cycles);
    }
    assert(cpu.pc==(jp ? 0x574e : 0x56d4) && cpu.sp==0xf7 && (cpu.p&2u));
    assert(ram[0x0c]==0 && ram[0x0d]==0x22);
    ram[0x1f8]^=1;
    cpu.pc=jp ? 0x5729 : 0x56af;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
    free(cd); free(raw);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    check(jp,THERON_TRACK02_MD5_JP_BIN,224,true);
    check(us,THERON_TRACK02_MD5_US_BIN,225,false);
    puts("PASS JP/US $4313 regional helper, nested copy, word test and caller guard");
    return 0;
}

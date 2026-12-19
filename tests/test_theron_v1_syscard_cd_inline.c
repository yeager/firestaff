#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_syscard_cd_context.h"
#include "theron_v1_syscard_cd_read_prefix.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The wait writes the VDC select/data ports. Record these bus writes. */
static bool wait_vdc_write(void *ctx,uint32_t address,uint8_t value)
{
    unsigned *count=ctx;
    assert((address>>13)==0xff && (address&0x1fffu)<=2);
    (void)value; ++*count; return true;
}
/* The original track supplies the mapped stage bytes. Only CPU stack and
 * mapping state are constructed here. No game bytes are stored in the test. */
static void run(const char *path,const char *md5,size_t offset)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && len<=9000000 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw);
    assert(fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(raw,(size_t)len,md5));
    assert(offset+0x20b<=(size_t)len);
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,262144); assert(cd);
    memcpy(ram+0x1800,raw+offset,0x20b); free(raw);
    unsigned writes=0;
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,262144,
        backup,sizeof backup,NULL,0,NULL,wait_vdc_write,&writes};
    TheronV1SceneColdMappedBus bus;
    const uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6b,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* $3A06 is the JSR $E009 return. Saved pointer bytes may vary. */
    ram[0x1fa]=6; ram[0x1fb]=0x3a; ram[0x1fc]=0x17; ram[0x1fd]=0x31;
    ram[0xff]=1;
    assert(theron_v1_syscard_cd_service_context(&bus,0xf9,0));
    ram[0x1fc]^=0x5a; ram[0x1fd]^=0xa5;
    assert(theron_v1_syscard_cd_service_context(&bus,0xf9,0));
    ram[0x1f8]=0xc8; ram[0x1f9]=0xec;
    TheronV1ColdCpu cpu={.pc=0xe900,.sp=0xf7};
    unsigned cycles=99;
    assert(theron_v1_syscard_cd_read_prefix_step(&bus,&cpu,&cycles)==
        THERON_CD_READ_PREFIX_HARDWARE && cycles==0);
    ram[0x1fa]^=1;
    assert(!theron_v1_syscard_cd_service_context(&bus,0xf7,2));
    assert(theron_v1_syscard_cd_read_prefix_step(&bus,&cpu,&cycles)==
        THERON_CD_READ_PREFIX_INVALID);
    ram[0x1fa]^=1;
    ram[0x1a04]^=1;
    assert(!theron_v1_syscard_cd_service_context(&bus,0xf9,0));
    ram[0x1a04]^=1; ram[0x18ad]^=1;
    assert(!theron_v1_syscard_cd_service_context(&bus,0xf9,0));
    ram[0x18ad]^=1; bus.mpr[6]^=1;
    assert(!theron_v1_syscard_cd_service_context(&bus,0xf9,0));
    bus.mpr[6]^=1;
    /* Each source descriptor has a distinct bank window and return
     * address. Preserve arbitrary saved pointer bytes across the service. */
    for (unsigned slot=0;slot<8;slot++) {
        unsigned bank=0x68u+4u*slot;
        for (unsigned j=0;j<4;j++) bus.mpr[2+j]=(uint8_t)(bank+j);
        uint16_t caller=(uint16_t)(0x38adu+17u*slot);
        uint16_t raw=(uint16_t)(caller+2u);
        ram[1]=(uint8_t)(0x34u+slot); ram[2]=(uint8_t)(0x12u+slot);
        ram[0x1fd]=(uint8_t)raw; ram[0x1fe]=(uint8_t)(raw>>8);
        TheronV1ColdCpu entry={.pc=0x39e0,.sp=0xfc};
        ram[0x1a04]^=1;
        assert(theron_v1_native_loaded_entry_step(&bus,&entry,&cycles)==
            THERON_LOADED_ENTRY_INVALID);
        ram[0x1a04]^=1;
        unsigned steps=0;
        while (entry.pc!=0xe009 && steps++<100)
            assert(theron_v1_native_loaded_entry_step(&bus,&entry,&cycles)==
                THERON_LOADED_ENTRY_STEP);
        assert(entry.pc==0xe009);
        assert(theron_v1_syscard_cd_service_context(&bus,entry.sp,0));
        /* A caller from another window cannot borrow this context. */
        bus.mpr[2]^=4u;
        assert(!theron_v1_syscard_cd_service_context(&bus,entry.sp,0));
        bus.mpr[2]^=4u;
        ram[0x1800u+caller-0x3800u]^=1u;
        assert(!theron_v1_syscard_cd_service_context(&bus,entry.sp,0));
        ram[0x1800u+caller-0x3800u]^=1u;
        entry.sp=(uint8_t)(entry.sp+2u); entry.pc=0x3a07;
        steps=0;
        while (entry.pc!=(uint16_t)(caller+9u) && steps++<100)
            assert(theron_v1_native_loaded_entry_step(&bus,&entry,&cycles)==
                THERON_LOADED_ENTRY_STEP);
        assert(entry.pc==(uint16_t)(caller+9u) &&
            ram[1]==(uint8_t)(0x34u+slot) && ram[2]==(uint8_t)(0x12u+slot) &&
            entry.sp==0xfe);
    }
    /* Both stage-three video flags and VBlank waits share BIOS entry
     * points with startup. Exercise their actual source and nested frames. */
    for (unsigned j=0;j<4;j++) bus.mpr[2+j]=(uint8_t)(0x84u+j);
    for (unsigned which=0;which<2;which++) {
        uint16_t pc=which ? 0x395e : 0x3958;
        uint16_t ret=(uint16_t)(pc+2u);
        TheronV1ColdCpu c={.pc=pc,.sp=0xfe,.p=4};
        ram[0xf3]=0xff;
        const uint16_t flag_pc[]={which ? 0xe093 : 0xe08d,
            which ? 0xe3eb : 0xe3e5,which ? 0xe3ed : 0xe3e7,
            which ? 0x3961 : 0x395b};
        for (unsigned i=0;i<sizeof flag_pc/sizeof *flag_pc;i++) {
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(c.pc==flag_pc[i]);
        }
        assert(c.sp==0xfe && ram[0xf3]==(which ? 0xbf : 0x7f));
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        assert(c.pc==0xe07b && c.sp==0xfc);
        ram[0xf5]=0; ram[0xf3]=0; ram[0x241]=0x23;
        bool nested=false;
        for (unsigned i=0;i<40 && c.pc!=pc+6u;i++) {
            if (c.pc==0xe3cf) {
                nested=true;
                ram[0x1fb]^=1; TheronV1ColdCpu bad=c;
                assert(theron_v1_native_loaded_entry_step(&bus,&bad,&cycles)==THERON_LOADED_ENTRY_INVALID);
                ram[0x1fb]^=1;
            }
            if (c.pc==0xe3c1) ram[0x241]++;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
        }
        assert(nested && c.pc==ret+4u && c.sp==0xfe);
        assert(writes==2u*(which+1u));
    }
    /* The mode BIOS entry also has callers outside this stage. */
    TheronV1ColdCpu mode={.pc=0x3964,.sp=0xfe,.p=4};
    assert(theron_v1_native_loaded_entry_step(&bus,&mode,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(mode.pc==0x3966 && mode.a==5);
    assert(theron_v1_native_loaded_entry_step(&bus,&mode,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(mode.pc==0xe069 && mode.sp==0xfc);
    ram[0x1fd]^=1; TheronV1ColdCpu bad_mode=mode;
    assert(theron_v1_native_loaded_entry_step(&bus,&bad_mode,&cycles)==THERON_LOADED_ENTRY_INVALID);
    ram[0x1fd]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&mode,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(mode.pc==0xe267 && cycles==4);
    /* The existing startup wait uses the same BIOS vector with its own
     * return frame and mapping. */
    bus.mpr[2]=0x80; bus.mpr[3]=0x81; bus.mpr[4]=0x84;
    bus.mpr[5]=0x85; bus.mpr[6]=0x86;
    ram[0x1fd]=0x49; ram[0x1fe]=0x80;
    TheronV1ColdCpu startup={.pc=0xe07b,.sp=0xfc};
    assert(theron_v1_native_loaded_entry_step(&bus,&startup,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(startup.pc==0xe3b5 && cycles==4);
    free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (!jp && !us) return 77;
    if (jp) run(jp,THERON_TRACK02_MD5_JP_BIN,0x81c70u);
    if (us) run(us,THERON_TRACK02_MD5_US_BIN,0x825a0u);
    puts("PASS: authentic inline CD caller and nested frame guards");
    return 0;
}

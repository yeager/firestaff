#include "theron_v1_native_scene_far_call.h"
#include "theron_v1_native_scene_clip_entry.h"
#include "theron_v1_native_scene_clip_mapper.h"
#include "theron_v1_native_scene_clip_descriptor.h"
#include "theron_v1_native_scene_clip_bounds.h"
#include "theron_v1_native_scene_draw_prefix.h"
#include "theron_v1_native_scene_clip_finish.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Copy the mapped CD RAM window from the authenticated original track.
 * JP uses a 2048-byte ISO with a 224-sector pregap; US uses raw sectors. */
static bool copy_cd_window(const uint8_t *track,size_t len,const char *md5,
    uint8_t *cd,size_t size)
{
    if (!strcmp(md5,THERON_TRACK02_MD5_JP_ISO)) {
        const size_t offset=0x81800u-224u*2048u;
        if (offset>len || size>len-offset) return false;
        memcpy(cd,track+offset,size);
        return true;
    }
    const size_t user=!strcmp(md5,THERON_TRACK02_MD5_JP_BIN) ? 0x81800u : 0x82000u;
    const size_t raw=(user/2048u)*2352u+16u+user%2048u;
    size_t written=0;
    return theron_v1_track02_copy_raw_user_data_range(track,len,md5,raw,
        size,cd,size,&written)==THERON_TRACK02_SIGNAL_OK;
}
static void run(const char *path,const char *md5,uint8_t saved_mpr5)
{
    bool jp=strcmp(md5,THERON_TRACK02_MD5_JP_ISO)==0 ||
        strcmp(md5,THERON_TRACK02_MD5_JP_BIN)==0;
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track && fread(track,1,len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneFarCallSource far;
    TheronV1NativeSceneClipEntrySource entry;
    TheronV1NativeSceneClipMapperSource map;
    TheronV1NativeSceneClipDescriptorSource desc;
    TheronV1NativeSceneClipBoundsSource bounds;
    TheronV1NativeSceneDrawPrefixSource draw;
    TheronV1NativeSceneClipFinishSource finish;
    assert(theron_v1_native_scene_far_call_read(track,len,md5,&far));
    assert(theron_v1_native_scene_clip_entry_read(track,len,md5,&entry));
    assert(theron_v1_native_scene_clip_mapper_read(track,len,md5,&map));
    assert(theron_v1_native_scene_clip_descriptor_read(track,len,md5,&desc));
    assert(theron_v1_native_scene_clip_bounds_read(track,len,md5,&bounds));
    assert(theron_v1_native_scene_draw_prefix_read(track,len,md5,&draw));
    assert(theron_v1_native_scene_clip_finish_read(track,len,md5,&finish));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    assert(copy_cd_window(track,(size_t)len,md5,cd,262144));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x76,0x86,saved_mpr5,0x69,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Explicit test-only startup register/stack fixture, not a live save. */
    ram[0]=0x68;
    ram[0x1fc]=jp?0xe8:0xeb; ram[0x1fd]=0x41;
    ram[0x1fe]=0x3f; ram[0x1ff]=0x40;
    TheronV1ColdCpu cpu={.pc=0x4167,.sp=0xfb,.a=0x0a,.p=0};
    /* The mapped caller and dispatcher must match the authenticated track.
     * Reject a corrupt operand or bank before the JSR changes the stack. */
    unsigned cycles=0;
    cd[0x16a]^=1;
    assert(theron_v1_native_scene_far_call_step(&far,&bus,&cpu,&cycles)==THERON_NATIVE_FAR_INVALID);
    assert(cpu.pc==0x4167 && cpu.sp==0xfb && cycles==0);
    cd[0x16a]^=1;
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,6,0x68));
    assert(theron_v1_native_scene_far_call_step(&far,&bus,&cpu,&cycles)==THERON_NATIVE_FAR_INVALID);
    assert(cpu.pc==0x4167 && cpu.sp==0xfb && cycles==0);
    assert(theron_v1_scene_cold_bus_set_mpr(&bus,6,0x69));
    unsigned phase=11,count=0; uint8_t far_sp=0; bool returned=false;
    for (;count<10000;count++) {
        if (phase==11) {
            TheronV1NativeSceneFarCallResult r=theron_v1_native_scene_far_call_step(&far,&bus,&cpu,&cycles);
            assert(r!=THERON_NATIVE_FAR_INVALID);
            if (r==THERON_NATIVE_FAR_DESCRIPTOR) { assert(cpu.pc==0xc39e); far_sp=(uint8_t)(cpu.sp+2); phase=12; }
            assert(r!=THERON_NATIVE_FAR_DRAW);
            if (r==THERON_NATIVE_FAR_RETURN) {
                assert(cpu.pc==0x416e && cpu.sp==0xfb && bus.mpr[5]==saved_mpr5);
                assert(bus.mpr[3]==0x69 && bus.mpr[4]==0x6a && bus.mpr[6]==0x69);
                assert(ram[0x1fc]==(jp?0xe8:0xeb) && ram[0x1fd]==0x41);
                assert(ram[0x1fe]==0x3f && ram[0x1ff]==0x40);
                returned=true; break;
            }
        } else if (phase==12) {
            int r=theron_v1_native_scene_clip_entry_step(&entry,&bus,&cpu,&cycles);
            assert(r>=0); if (r==THERON_NATIVE_CLIP_ENTRY_MAPPER) phase=13;
        } else if (phase==13) {
            int r=theron_v1_native_scene_clip_mapper_step(&map,&bus,&cpu,&cycles);
            assert(r>=0); if (r==THERON_NATIVE_CLIP_MAPPER_DONE) phase=15;
        } else if (phase==15) {
            int r=theron_v1_native_scene_clip_descriptor_step(&desc,&bus,&cpu,&cycles);
            assert(r>=0); if (r==THERON_NATIVE_CLIP_DESCRIPTOR_RETURN) { assert(cpu.pc==0xc3a8); phase=16; }
        } else if (phase==16) {
            int r=theron_v1_native_scene_clip_bounds_step(&bounds,&bus,&cpu,&cycles);
            assert(r>=0);
            if (r==THERON_NATIVE_CLIP_BOUNDS_CONTINUE) phase=17;
            if (r==THERON_NATIVE_CLIP_BOUNDS_RETURN) { assert(cpu.pc==0xc1e5 && cpu.sp==far_sp); phase=11; }
        } else if (phase==17) {
            int r=theron_v1_native_scene_draw_prefix_step(&draw,&bus,&cpu,&cycles);
            assert(r>=0);
            if (r==THERON_NATIVE_DRAW_PREFIX_CLIP_CALL) phase=18;
            if (r==THERON_NATIVE_DRAW_PREFIX_RETURN) { assert(cpu.pc==0xc1e5 && cpu.sp==far_sp); phase=11; }
        } else {
            int r=theron_v1_native_scene_clip_finish_step(&finish,&bus,&cpu,&cycles);
            assert(r>=0);
            if (r==THERON_NATIVE_CLIP_FINISH_REJECT || r==THERON_NATIVE_CLIP_FINISH_DRAW) {
                assert(cpu.pc==0xc1e5 && cpu.sp==far_sp); phase=11;
            }
        }
        assert(cycles);
    }
    assert(returned && count<10000);
    printf("%s MPR5=%02x: %u steps, returned to %04x\n",jp?"JP":"US",saved_mpr5,count,cpu.pc);
    free(track); free(ram); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    /* Different saved banks exercise startup's preservation of MPR5.
     * CPU/stack are test-only; executable bytes come from the original track. */
    if (jp) { run(jp,THERON_TRACK02_MD5_JP_BIN,0x87); run(jp,THERON_TRACK02_MD5_JP_BIN,0x86); }
    if (us) { run(us,THERON_TRACK02_MD5_US_BIN,0x87); run(us,THERON_TRACK02_MD5_US_BIN,0x86); }
    return 0;
}

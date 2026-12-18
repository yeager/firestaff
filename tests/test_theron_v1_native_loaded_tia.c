#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Stage instructions and source bytes come from the supplied original Track
 * 02. The stack, transfer operands and clock alignment are controlled inputs. */
typedef struct {
    TheronV1HostLineClock *line;
    uint64_t first, previous;
    unsigned count,ratio;
    const uint8_t *expected;
} Writes;

static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
static bool write_vdc(void *ctx,uint32_t address,uint8_t value)
{
    Writes *w=ctx;
    assert(address==0x1fe002u+(w->count&1u));
    assert(value==w->expected[w->count]);
    uint64_t now=w->line->master.elapsed_master;
    if (!w->count) w->first=now;
    else assert(now-w->previous==7u*w->ratio);
    w->previous=now; ++w->count; return true;
}
static uint8_t sector_byte(const uint8_t *track,size_t n,size_t pos)
{
    size_t off=(pos/2048u)*2352u+16u+pos%2048u;
    assert(off<n); return track[off];
}
static void put_frame(uint8_t *ram,uint8_t sp,unsigned off,uint16_t value)
{
    ram[0x100u+((sp+off+1u)&255u)]=(uint8_t)value;
    ram[0x100u+((sp+off+2u)&255u)]=(uint8_t)(value>>8);
}
static void check(const char *path,bool jp,unsigned len,unsigned ratio)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long size=ftell(f); assert(size>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)size); assert(track);
    assert(fread(track,1,(size_t)size,f)==(size_t)size); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(track,(size_t)size,
        jp ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    assert(ram && cd && vdc);
    size_t base=jp ? 0x25e800u : 0x25f000u;
    for (unsigned a=0x3000;a<0x4000;a++)
        ram[a&8191u]=sector_byte(track,(size_t)size,base+a);
    size_t start=((jp ? 224u : 225u)+0x3e7u)*2048u;
    for (unsigned j=0;j<len;j++)
        cd[20u*8192u+j]=sector_byte(track,(size_t)size,start+j);
    free(track);
    ram[0x172f]=0; ram[0x1730]=0x60;
    ram[0x1733]=(uint8_t)len; ram[0x1734]=(uint8_t)(len>>8);
    ram[0x1b82]=0x7c; ram[0x1b83]=0x7d; ram[0x1b84]=0x7e; ram[0x1b85]=0x7f;
    uint8_t sp=0xe0;
    put_frame(ram,sp,0,0x3671); put_frame(ram,sp,2,0x3141);
    ram[0x100u+((sp+5u)&255u)]=0x80;
    put_frame(ram,sp,6,0x3117); put_frame(ram,sp,8,0x4f64);
    put_frame(ram,sp,10,0x4a38); put_frame(ram,sp,12,0x42bc);
    put_frame(ram,sp,14,0x429c); put_frame(ram,sp,16,0x2468);
    put_frame(ram,sp,18,0x401d);
    uint8_t mpr[]={0xff,0xf8,0x80,0x7c,0x7d,0x7e,0x7f,0};
    TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
    TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
    uint8_t control=0;
    Writes writes={.line=&line,.expected=cd+20u*8192u,.ratio=ratio};
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,
        NULL,0,NULL,write_vdc,&writes};
    TheronV1SceneColdMappedBus bus={0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    theron_v1_vdc_device_init(vdc);
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
    assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
    /* Place a frame boundary inside the instruction. */
    uint64_t used=0,pre=262u*1365u-(ratio==3u ? 75u : 23u*ratio);
    assert(theron_v1_host_audio_clock_advance(&clock,pre,1000,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
    assert(used==pre);
    TheronV1ColdCpu cpu={0x372e,0x55,0x12,0x34,1,sp};
    TheronV1NativeLoadedTia tia={0};
    /* Reject changed code, invalid frames and device-backed sources before
     * touching the clock, stack or VDC. */
    ram[0x172e]^=1;
    assert(!theron_v1_native_loaded_tia_begin(&tia,&bus,&cpu,ratio));
    ram[0x172e]^=1;
    ram[0x1e1]^=1;
    assert(!theron_v1_native_loaded_tia_begin(&tia,&bus,&cpu,ratio));
    ram[0x1e1]^=1;
    ram[0x172f]=2; ram[0x1730]=0;
    assert(!theron_v1_native_loaded_tia_begin(&tia,&bus,&cpu,ratio));
    ram[0x172f]=0; ram[0x1730]=0x60;
    assert(!tia.active && !writes.count && line.master.elapsed_master==pre && cpu.sp==sp);
    assert(theron_v1_native_loaded_tia_begin(&tia,&bus,&cpu,ratio));
    TheronV1NativeLoadedTia started;
    memcpy(&started,&tia,sizeof tia);
    assert(!theron_v1_native_loaded_tia_begin(&tia,&bus,&cpu,ratio));
    assert(!memcmp(&tia,&started,sizeof tia));
    TheronV1NativeLoadedTia invalid=tia;
    invalid.phase=3;
    assert(theron_v1_native_loaded_tia_step(&invalid,&bus,&cpu,&clock,32)==THERON_NATIVE_TIA_ERROR);
    assert(line.master.elapsed_master==pre && !writes.count && cpu.sp==sp);
    cpu.x^=1;
    assert(theron_v1_native_loaded_tia_step(&tia,&bus,&cpu,&clock,32)==THERON_NATIVE_TIA_ERROR);
    assert(line.master.elapsed_master==pre && !writes.count);
    cpu.x^=1;
    if (len==2u) {
        /* An undrained full queue fails before any device or CPU effect. */
        TheronV1AdpcmSchedule saved=audio;
        audio.pending=THERON_V1_ADPCM_PENDING_MAX;
        audio.phase=THERON_V1_MASTER_HZ_NUM-
            (uint64_t)audio.rate*THERON_V1_MASTER_HZ_DEN*2u;
        uint64_t before=line.master.elapsed_master;
        assert(theron_v1_native_loaded_tia_step(&tia,&bus,&cpu,&clock,32)==THERON_NATIVE_TIA_ERROR);
        assert(line.master.elapsed_master==before && !writes.count && cpu.sp==sp);
        audio=saved;
    }
    unsigned frames=0;
    while (tia.active) {
        TheronV1NativeTiaResult r=theron_v1_native_loaded_tia_step(&tia,&bus,&cpu,&clock,32);
        assert(r!=THERON_NATIVE_TIA_ERROR);
        if (r==THERON_NATIVE_TIA_FRAME) {
            assert(cpu.pc==0x372e && tia.active);
            ++frames; assert(theron_v1_host_audio_clock_next_frame(&clock));
            int16_t samples[512];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,samples,256)>0);
        }
    }
    assert(frames && writes.count==len && cpu.pc==0x3735 && cpu.sp==sp);
    assert(cpu.a==0x55 && cpu.x==0x12 && cpu.y==0x34 && cpu.p==1);
    assert(writes.first==pre+24u*ratio && line.master.elapsed_master==pre+(17u+7u*len)*ratio);
    printf("%s %u bytes at ratio %u: %u frames, exact bus timestamps and final state\n",jp?"JP":"US",len,ratio,frames);
    if (len==2u) {
        /* A source alias of the saved X/A/Y slots must see the values
         * pushed after 17 cycles, rather than the old RAM contents. */
        ram[0x172f]=0xde; ram[0x1730]=0x21;
        ram[0x1733]=3; ram[0x1734]=0;
        ram[0x1de]=0xee; ram[0x1df]=0xee; ram[0x1e0]=0xee;
        writes=(Writes){.line=&line,.expected=ram+0x1de,.ratio=ratio};
        cpu=(TheronV1ColdCpu){0x372e,0x55,0x12,0x34,1,sp};
        tia=(TheronV1NativeLoadedTia){0};
        uint64_t before=line.master.elapsed_master;
        assert(theron_v1_native_loaded_tia_begin(&tia,&bus,&cpu,ratio));
        while (tia.active) {
            TheronV1NativeTiaResult r=theron_v1_native_loaded_tia_step(&tia,&bus,&cpu,&clock,32);
            assert(r!=THERON_NATIVE_TIA_ERROR);
            if (r==THERON_NATIVE_TIA_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(writes.count==3 && writes.first==before+24u*ratio && cpu.sp==sp);
        assert(ram[0x1de]==0x12 && ram[0x1df]==0x55 && ram[0x1e0]==0x34);
    }
    free(ram); free(cd); free(vdc);
}
int main(int argc,char **argv)
{
    const char *jp=argc==3 ? argv[1] : getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=argc==3 ? argv[2] : getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if (!us && argc!=3) us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    for (unsigned i=0;i<4;i++) {
        unsigned len=(i&1u) ? 0x6000u : 2u,ratio=(i&2u) ? 12u : 3u;
        check(jp,true,len,ratio);
        check(us,false,len,ratio);
    }
    return 0;
}

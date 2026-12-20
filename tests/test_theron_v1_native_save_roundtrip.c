#if defined(__APPLE__)
#define _DARWIN_C_SOURCE 1
#endif
#define _POSIX_C_SOURCE 200809L
#include <unistd.h>
#include "theron_v1_native_bm_coordinator.h"
#include "theron_v1_native_save_manager.h"
#include "theron_v1_native_bram_file.h"
#include "theron_v1_syscard_bm_write.h"
#include "theron_v1_syscard_cd_context.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t ram[8192],cd[THERON_COLD_BUS_CD_BYTES],initial[8192],backup[2048];
static void load(const char *p,uint8_t *b,size_t n)
{
    FILE *f=fopen(p,"rb"); assert(f && fread(b,1,n,f)==n && fgetc(f)==EOF); fclose(f);
}
/* JP is read from the original raw Track 02. US uses the captured
 * resident page. Both are authenticated before execution. */
static void load_page(const char *path,bool jp)
{
    uint8_t *page=cd+5u*8192u;
    if (!jp) load(path,page,8192);
    else {
        FILE *f=fopen(path,"rb"); assert(f);
        for(unsigned sector=0;sector<4;sector++) {
            long at=(long)(0x8b800u/2048u+sector)*2352L+16L;
            assert(!fseek(f,at,SEEK_SET) && fread(page+sector*2048u,1,2048,f)==2048);
        }
        fclose(f);
    }
}
static uint32_t fnv(const uint8_t *p,size_t n)
{ uint32_t h=2166136261u; while(n--) h=(h^*p++)*16777619u; return h; }
static TheronV1SceneColdMappedBus *live_bus;
static TheronV1ColdCpu read_cpu;
static uint8_t read_ram[8192], committed[2048];
static unsigned real_calls;
static bool cb_speed(void *ctx,bool high) { (void)ctx; (void)high; return true; }
static bool cb_scan(void *ctx,TheronV1HostScanEvent e,unsigned line,int event)
{ (void)ctx; (void)e; (void)line; (void)event; return true; }
static unsigned status_reads;
static void service(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
    theron_v1_vdc_device_init(vdc);
    TheronV1VdcDisplayClock video={0}; TheronV1HostLineClock line={0};
    TheronV1AdpcmSchedule audio={0}; TheronV1HostAudioClockBridge clock={0};
    uint8_t control=0;
    assert(theron_v1_vdc_display_frame_begin(&video,vdc));
    assert(theron_v1_host_line_clock_bind(&line,&video,&control,0,0,cb_scan,NULL));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
    TheronV1SceneColdHost host={.bus=*b,.cpu=*c,.bound=true};
    TheronV1ColdStage2Timed stage={.host=&host,.audio=&clock,.bound=true,.service_wait=true};
    TheronV1NativeBmCoordinator coord={0};
    assert(theron_v1_native_bm_begin(&coord,&stage,false,THERON_CPU_CLOCK_HIGH));
    TheronV1NativeBmResult result=THERON_NATIVE_BM_STEP;
    TheronV1CpuIrqSample idle={0};
    unsigned steps=0;
    while ((result==THERON_NATIVE_BM_STEP || result==THERON_NATIVE_BM_FRAME) && steps++<200000) {
        if (result==THERON_NATIVE_BM_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        result=theron_v1_native_bm_step(&coord,idle,cb_speed,NULL,20);
        int16_t mix[THERON_V1_ADPCM_MIX_MAX*2u];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,mix,THERON_V1_ADPCM_MIX_MAX));
    }
    if (result!=THERON_NATIVE_BM_WAIT) fprintf(stderr,"service result=%d pc=%04x\n",result,host.cpu.pc);
    assert(result==THERON_NATIVE_BM_WAIT);
    status_reads=0;
    TheronV1BmReadResult q;
    do { q=theron_v1_syscard_bm_read_empty_poll(&stage.bm_read,&host.cpu); }
    while (q==THERON_BM_READ_HIGH || q==THERON_BM_READ_LOW);
    assert(q==THERON_BM_READ_RETURNED);
    *b=host.bus; *c=host.cpu;
    free(vdc);
}
static void real_return(TheronV1ColdCpu *c,uint16_t raw,uint8_t expected)
{
    if (!real_calls++) {
        assert(c->pc==0xe04e && !expected);
        read_cpu=*c; memcpy(read_ram,ram,sizeof ram);
        service(live_bus,c);
        assert(c->a==0);
    } else {
        assert(c->pc==0xe051 && expected==0);
        service(live_bus,c);
        assert(c->a==0 && !live_bus->backup_enabled && !memcmp(committed,backup,2048));
        char dir[4096],path[4096];
        int n=snprintf(dir,sizeof dir,"%s/theron-save-XXXXXX",getenv("FIRESTAFF_TEST_SCRATCH_ROOT"));
        assert(n>0 && (size_t)n<sizeof dir && mkdtemp(dir));
        n=snprintf(path,sizeof path,"%s/backup.bram",dir);
        assert(n>0 && (size_t)n<sizeof path);
        assert(theron_v1_native_bram_store(path,committed));
        uint8_t loaded[2048]; bool exists=false;
        assert(theron_v1_native_bram_load(path,loaded,&exists) && exists);
        assert(!memcmp(loaded,committed,2048)); assert(!unlink(path) && !rmdir(dir));
        uint8_t post_ram[8192], expected_body[0x86];
        memcpy(post_ram,ram,sizeof ram);
        /* This test uses slot 1 in both regions. */
        memcpy(expected_body,loaded+32u,sizeof expected_body);
        TheronV1ColdCpu post=*c;
        memset(backup,0,sizeof backup); memcpy(backup,loaded,sizeof backup);
        memcpy(ram,read_ram,sizeof ram); *c=read_cpu;
        service(live_bus,c);
        assert(!c->a && !memcmp(ram+0x67c,expected_body,sizeof expected_body));
        memcpy(ram,post_ram,sizeof ram); *c=post;
    }
    assert(c->pc==(uint16_t)(raw+1u));
}
/* HuC6280 instruction timings for the authenticated path. */
static unsigned expected_cycles(uint8_t op,uint16_t pc,uint16_t next)
{
    switch(op) {
    case 0xad: case 0xae: case 0xac: case 0xbd: case 0xb9:
    case 0x8d: case 0x9d: case 0x9c: case 0x0d: return 5;
    case 0x85: case 0x64: case 0x86: case 0x84: case 0x4c: return 4;
    case 0x48: return 3;
    case 0x68: return 4;
    case 0x20: return 7;
    case 0xf0: case 0x90: return next==(uint16_t)(pc+2u) ? 2 : 4;
    default: return 2;
    }
}
static bool bram_read(void *ctx,uint32_t a,uint8_t *v)
{
    (void)ctx;
    if(a==0x1fe000u) { *v=status_reads++==1u ? 0u : 0x20u; return true; }
    if(a!=0x1ff803u) return false;
    *v=0; return true;
}
static bool bram_write(void *ctx,uint32_t a,uint8_t v)
{ (void)ctx; (void)a; (void)v; return true; }
static void run(const char *page,const char *memory,unsigned ordinal,unsigned slot,bool failed,bool jp)
{
    load_page(page,jp); load(memory,initial,8192);
    assert(fnv(cd+5u*8192u,8192)==(jp ? 0xe90b6a21u : 0xdaf6d922u));
    assert(fnv(initial,8192)==0xe56c4c43u);
    memcpy(ram,initial,sizeof ram);
    /* Vary only the bounded source inputs for the original branches. */
    ram[0x67c]=(uint8_t)ordinal; ram[jp?0xdfc:0xdfd]=0; cd[jp?0x2b5:0x2b8]=(uint8_t)slot;
    uint8_t before[8192]; memcpy(before,ram,sizeof before);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup,
        .read_other=bram_read,.write_other=bram_write};
    uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x6b,0x6d,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    unsigned delta=jp ? 0x1b2u : 0u;
    live_bus=&bus; real_calls=0;
    load(getenv(jp ? "FIRESTAFF_THERON_BRAM_RESTART_JP" : "FIRESTAFF_THERON_BRAM_RESTART_US"),backup,sizeof backup);
    assert(theron_v1_native_bram_game_valid(backup));
    assert(theron_v1_scene_cold_bus_track_backup(&bus,committed,sizeof committed));
    TheronV1ColdCpu cpu={.pc=(uint16_t)(0xde21u-delta),.sp=0xff};
    unsigned calls=0,steps=0,total=0;
    for (;steps<3000;steps++) {
        unsigned n=0; uint16_t pc=cpu.pc;
        TheronV1SaveManagerResult r=theron_v1_native_save_manager_step(&bus,&cpu,&n);
        if(!n || r==THERON_SAVE_MANAGER_INVALID || r==THERON_SAVE_MANAGER_BOUNDARY)
            fprintf(stderr,"serializer step=%u pc=%04x next=%04x r=%d n=%u x=%02x y=%02x a=%02x p=%02x sp=%02x ordinal=%u slot=%u failed=%d\n",steps,pc,cpu.pc,r,n,cpu.x,cpu.y,cpu.a,cpu.p,cpu.sp,ordinal,slot,failed);
        assert(n && r!=THERON_SAVE_MANAGER_INVALID && r!=THERON_SAVE_MANAGER_BOUNDARY);
        uint8_t op=cd[5u*8192u+(pc-0xc000u)];
        assert(n==expected_cycles(op,pc,cpu.pc));
        total+=n;
        if (r==THERON_SAVE_MANAGER_CALL) {
            assert(n==7);
            unsigned offset=(slot-1u)*0x88u;
            if (calls<2) assert(ram[0xf8]==(jp?0x4d:0xff) && ram[0xf9]==(jp?0xdc:0xdd) &&
                ram[0xfa]==0x7c && ram[0xfb]==0x26 && ram[0xfc]==0x86 &&
                ram[0xfd]==0 && ram[0xfe]==(uint8_t)offset &&
                ram[0xff]==(uint8_t)(offset>>8));
            if (calls++==0) {
                /* LDY $42B5; LDA $DC46,Y / $DC49,Y
                 * (JP addresses, US +$1B2) selects the original table. */
                unsigned table=5u*8192u+((0xddf8u-delta)-0xc000u);
                assert(cd[jp?0x2b5u:0x2b8u]==slot);
                assert(ram[0xfe]==cd[table+slot] && ram[0xff]==cd[table+3u+slot]);
                assert(pc+delta==0xde69 && cpu.pc==0xe04e);
                real_return(&cpu,(uint16_t)(0xde6bu-delta),failed ? 1 : 0);
            } else if (calls==2) {
                assert(pc+delta==0xdef8 && cpu.pc==0xe051 && cpu.sp==0xfd);
                assert(ram[0x67c]==(uint8_t)((failed ? 0u : ordinal)|(1u<<ordinal)));
                for(unsigned i=0;i<6;i++) {
                    unsigned j=i/2u*16u;
                    assert(ram[0x67d+i]==before[(i&1u ? 0x984u : 0x980u)+j-(jp?1u:0u)]);
                }
                for(unsigned i=0;i<7;i++) assert(ram[0x683+i]==before[0xa10u+4u*i-(jp?1u:0u)]);
                const unsigned base[]={0xa2c,0xa7c,0xacc,0xb1c,0xb6c,0xbbc};
                for(unsigned col=0;col<6;col++) for(unsigned i=0;i<20;i++)
                    assert(ram[0x68a+20u*col+i]==before[base[col]+4u*i-(jp?1u:0u)]);
                real_return(&cpu,(uint16_t)(0xdefau-delta),0);
            } else {
                assert(calls==3 && pc+delta==0xdf26 && cpu.pc==0xe009 && cpu.sp==0xfc);
                assert(ram[0xf8]==4 && ram[0xfa]==0 && ram[0xfb]==0x40 &&
                    ram[0xfc]==0 && ram[0xfd]==3 && ram[0xfe]==(uint8_t)(0xc7+4u*ordinal) && ram[0xff]==1);
                assert(theron_v1_native_save_manager_cd_request(&bus,cpu.sp));
                assert(theron_v1_syscard_cd_service_context(&bus,cpu.sp,0));
                assert(theron_v1_syscard_cd_service_context(&bus,(uint8_t)(cpu.sp-2u),2));
                /* Neither a forged return nor a changed call can claim BIOS ownership. */
                ram[0x1fdu]^=1;
                assert(!theron_v1_native_save_manager_cd_request(&bus,cpu.sp));
                ram[0x1fdu]^=1;
                cd[5u*8192u+((0xdf26u-delta)-0xc000u)]^=1;
                assert(!theron_v1_syscard_cd_service_context(&bus,cpu.sp,0));
                cd[5u*8192u+((0xdf26u-delta)-0xc000u)]^=1;
                bus.mpr[6]=0x6c;
                assert(!theron_v1_native_save_manager_cd_request(&bus,cpu.sp));
                bus.mpr[6]=0x6d;
                ram[0xf8]^=1;
                assert(!theron_v1_native_save_manager_cd_request(&bus,cpu.sp));
                ram[0xf8]^=1;
                /* The next CD load is outside this BRAM regression. */
                assert(total>1000); return;
            }
        }
    }
    assert(!"instruction limit");
}

int main(void)
{
#ifdef _WIN32
    return 77;
#else
    const char *p=getenv("FIRESTAFF_THERON_SAVE_MANAGER_PAGE");
    const char *m=getenv("FIRESTAFF_THERON_AKUTUBA_MAIN_RAM");
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    if (!p || !m || !jp || !getenv("FIRESTAFF_THERON_BRAM_RESTART_JP") || !getenv("FIRESTAFF_THERON_BRAM_RESTART_US") ||
        !getenv("FIRESTAFF_TEST_SCRATCH_ROOT")) return 77;
    run(p,m,0,1,false,false);
    run(jp,m,0,1,false,true);
    puts("PASS: original serializer, timed BM read/write and cold BRAM reopen");
    return 0;
#endif
}

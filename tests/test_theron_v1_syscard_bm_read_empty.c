#include "theron_v1_native_bm_coordinator.h"
#include "theron_v1_cold_stage2_entry.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
typedef struct {
    unsigned reads,writes,speeds;
    bool high[2],irq_io;
    TheronV1VdcDisplayClock *video;
} Probe;
static bool read_io(void *p,uint32_t a,uint8_t *v)
{
    Probe *q=p;
    if (q->irq_io && a==0x1fe000)
        return theron_v1_vdc_display_status_read(q->video,v);
    static const uint8_t status[]={0x20,0,0,0x20};
    if (a==0x1ff803) { *v=0; return true; }
    if (a!=0x1fe000 || q->reads>=sizeof status) return false;
    *v=status[q->reads++]; return true;
}
static bool write_io(void *p,uint32_t a,uint8_t v)
{
    Probe *q=p;
    if (q->irq_io && a>=0x1fe000 && a<=0x1fe003) {
        (void)theron_v1_vdc_device_write(q->video->device,(uint8_t)(a&3u),v,NULL);
        return true;
    }
    static const uint32_t addr[]={0x1ff807,0x1fe000,0x1fe002,0x1fe002,0x1fe000};
    if (q->writes>=5 || a!=addr[q->writes]) return false;
    if ((q->writes==0 && v!=0x80) || (q->writes==1 && v!=5)) return false;
    ++q->writes; return true;
}
static bool speed(void *p,bool high)
{
    Probe *q=p;
    if (q->speeds>=2) return false;
    q->high[q->speeds++]=high; return true;
}
static bool scan(void *p,TheronV1HostScanEvent e,unsigned line,int event)
{ (void)p; (void)e; (void)line; (void)event; return true; }
static bool run(const char *path,const char *md5,const char *bram,unsigned timed)
{
    FILE *f=fopen(path,"rb"); uint8_t *track=NULL,*main=NULL,*cd=NULL;
    uint8_t backup[2048]={0}; bool ok=false;
    CHECK(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); CHECK(len>0 && !fseek(f,0,SEEK_SET));
    track=malloc((size_t)len); main=calloc(1,8192); cd=calloc(1,262144);
    CHECK(track && main && cd && fread(track,1,(size_t)len,f)==(size_t)len);
    fclose(f); f=NULL;
    TheronV1SceneColdBootstrap boot;
    CHECK(theron_v1_scene_cold_bootstrap_read(track,(size_t)len,md5,&boot));
    memcpy(cd+24u*8192u,boot.bytes,sizeof boot.bytes);
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    /* Formatted empty directory is a controlled hardware fixture. */
    memcpy(backup,"HUBM",4); backup[4]=0; backup[5]=0x88;
    backup[6]=0x10; backup[7]=0x80;
    Probe q={0};
    TheronV1SceneColdBusStorage storage={main,8192,cd,262144,backup,2048,
        NULL,0,read_io,write_io,&q};
    TheronV1SceneColdMappedBus bus;
    CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    if (!timed) {
        /* $7E0B/$7E09 calls $E051 after preparing the nonempty
         * panel request. Use the original first-record bytes as data. */
        bool jp=!strcmp(md5,THERON_TRACK02_MD5_JP_BIN) ||
                !strcmp(md5,THERON_TRACK02_MD5_JP_ISO);
        CHECK(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x81));
        CHECK(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x69));
        CHECK(theron_v1_scene_cold_bus_set_mpr(&bus,5,0x6a));
        CHECK(theron_v1_scene_cold_bus_set_mpr(&bus,6,0x6b));
        const uint16_t frames[]={jp ? 0x7e0d : 0x7e0b,0x432a,0x856d,0x42bc,0x429c,0x4d60};
        TheronV1ColdCpu panel={0xe051,1,0,0,0,0xf3};
        for (unsigned j=0;j<sizeof frames/sizeof *frames;j++) {
            main[0x100u|(uint8_t)(panel.sp+1u+2u*j)]=(uint8_t)frames[j];
            main[0x100u|(uint8_t)(panel.sp+2u+2u*j)]=(uint8_t)(frames[j]>>8);
        }
        const uint8_t zp[]={jp ? 0x74 : 0x72,0x7c,jp ? 0x4b : 0x49,0x7e,1,0,0x98,1};
        memcpy(main+0xf8,zp,sizeof zp);
        for (unsigned j=0;j<12;j++)
            CHECK(theron_v1_scene_cold_bus_write(&bus,(uint16_t)(0x7c00u+zp[0]+j),boot.bytes[0x1ac+j]));
        CHECK(theron_v1_scene_cold_bus_write(&bus,(uint16_t)(0x7e00u+zp[2]),boot.bytes[0xec5]));
        /* Seed the existing first slot from the authentic source. The
         * request writes its final byte at offset $0198. */
        const unsigned size=0x1a9u;
        backup[6]=0xb9; backup[7]=0x81;
        backup[16]=(uint8_t)size; backup[17]=(uint8_t)(size>>8);
        memcpy(backup+20,boot.bytes+0x1ac,12);
        memcpy(backup+32,boot.bytes+0xec5,0x199);
        unsigned sum=0;
        for (unsigned j=4;j<size;j++) sum+=backup[16+j];
        backup[18]=(uint8_t)(0u-sum); backup[19]=(uint8_t)((0u-sum)>>8);
        TheronV1BmPrefix prefix={0};
        CHECK(theron_v1_syscard_bm_prefix_begin(&prefix,&bus,&panel,false,THERON_CPU_CLOCK_HIGH));
        main[0x100u|(uint8_t)(panel.sp+5u)]^=1;
        prefix=(TheronV1BmPrefix){0};
        CHECK(!theron_v1_syscard_bm_prefix_begin(&prefix,&bus,&panel,false,THERON_CPU_CLOCK_HIGH));
        memset(main,0,8192);
        memset(backup+16,0,2048u-16u); backup[6]=0x10; backup[7]=0x80;
        CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    }
    main[0x1ff]=0x40; main[0x1fe]=0x4f;
    main[0xf3]=0x27; main[0xf7]=3;
    TheronV1ColdCpu cpu={0x40e3,0x12,3,0,3,0xfd};
    unsigned cycles;
    for (unsigned i=0;i<32 && cpu.pc!=0xe04e;i++)
        CHECK(theron_v1_cold_stage2_entry_step(&bus,&cpu,&cycles)==THERON_STAGE2_ENTRY_STEP);
    CHECK(cpu.pc==0xe04e);
    TheronV1ColdCpu entry=cpu;
    TheronV1BmReadEmpty service={0};
    if (timed>=5 && timed<=8) {
        /* Source-defined call frames for stage-two and loaded-game BM
         * read/delete. A blank physical backup takes the failed HUBM
         * signature unwind before any directory data is accessed. */
        bool game=timed>=7, deleting=(timed&1u)==0;
        bool jp=!strcmp(md5,THERON_TRACK02_MD5_JP_BIN) ||
                !strcmp(md5,THERON_TRACK02_MD5_JP_ISO);
        memset(backup,0,sizeof backup);
        cpu.pc=deleting ? 0xe054u : 0xe04eu;
        if (game) {
            CHECK(theron_v1_scene_cold_bus_set_mpr(&bus,3,0x81));
            CHECK(theron_v1_scene_cold_bus_set_mpr(&bus,4,0x69));
            const uint16_t frames[]={deleting ? (jp ? 0x7d0fu : 0x7d0du) :
                (jp ? 0x7d00u : 0x7cfeu),jp ? 0x7e3eu : 0x7e3cu,
                0x432a,0xba6c,0x42bc,0x429c,0x4d60};
            for (unsigned i=0;i<sizeof frames/sizeof frames[0];i++) {
                main[0x100u|(uint8_t)(cpu.sp+1u+2u*i)]=(uint8_t)frames[i];
                main[0x100u|(uint8_t)(cpu.sp+2u+2u*i)]=(uint8_t)(frames[i]>>8);
            }
            main[0xf8]=jp ? 0x74 : 0x72;
            main[0xf9]=0x7c;
            main[0xfa]=jp ? 0x4b : 0x49;
            main[0xfb]=0x7e;
            main[0xfc]=0x88; main[0xfd]=0;
        } else if (deleting) {
            main[0x100u|(uint8_t)(cpu.sp+1u)]=0x74;
            main[0x100u|(uint8_t)(cpu.sp+2u)]=0x41;
        }
        TheronV1ColdCpu initial=cpu;
        uint8_t initial_mpr[8]; memcpy(initial_mpr,bus.mpr,8);
        Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); CHECK(vdc);
        theron_v1_vdc_device_init(vdc);
        TheronV1VdcDisplayClock video={0};
        TheronV1HostLineClock line={0};
        TheronV1AdpcmSchedule audio={0};
        TheronV1HostAudioClockBridge bridge={0};
        uint8_t control=0;
        CHECK(theron_v1_vdc_display_frame_begin(&video,vdc));
        CHECK(theron_v1_host_line_clock_bind(&line,&video,&control,0,0,scan,NULL));
        CHECK(theron_v1_adpcm_schedule_init(&audio,44100));
        CHECK(theron_v1_host_audio_clock_bind(&bridge,&line,&audio));
        TheronV1SceneColdHost host={.bus=bus,.cpu=cpu,.bound=true};
        TheronV1ColdStage2Timed stage={.host=&host,.audio=&bridge,
                                      .bound=true,.service_wait=true};
        TheronV1NativeBmCoordinator coord={0};
        CHECK(theron_v1_native_bm_begin(&coord,&stage,deleting,THERON_CPU_CLOCK_HIGH));
        TheronV1CpuIrqSample idle={0};
        TheronV1NativeBmResult result=THERON_NATIVE_BM_STEP;
        unsigned steps=0;
        while (result==THERON_NATIVE_BM_STEP && steps++<200)
            result=theron_v1_native_bm_step(&coord,idle,speed,&q,20);
        CHECK(result==THERON_NATIVE_BM_WAIT && stage.bm_read.signature_unwind &&
              stage.bm_read.deleting==deleting);
        cpu=host.cpu; service=stage.bm_read;
        CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_HIGH);
        CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_LOW);
        CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_LOW);
        CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_RETURNED);
        uint16_t resume=game ? (deleting ? (jp ? 0x7d10u : 0x7d0eu) :
            (jp ? 0x7d01u : 0x7cffu)) : (deleting ? 0x4175u : 0x4166u);
        CHECK(cpu.pc==resume && cpu.sp==(uint8_t)(initial.sp+2u) &&
              cpu.a==0xff && (cpu.p&0x80) && !(cpu.p&4) &&
              !memcmp(host.bus.mpr,initial_mpr,8) && !host.bus.backup_enabled);
        for (unsigned i=0;i<sizeof backup;i++) CHECK(!backup[i]);
        free(vdc); ok=true; goto done;
    }
    if (timed==4) {
        bool jp=!strcmp(md5,THERON_TRACK02_MD5_JP_BIN) ||
                !strcmp(md5,THERON_TRACK02_MD5_JP_ISO);
        const char *path=getenv(jp ? "FIRESTAFF_THERON_BRAM_RESTART_JP" :
                                    "FIRESTAFF_THERON_BRAM_RESTART_US");
        if (!path) { ok=true; goto done; }
        f=fopen(path,"rb"); CHECK(f);
        CHECK(fread(backup,1,sizeof backup,f)==sizeof backup && fgetc(f)==EOF);
        fclose(f); f=NULL;
        uint8_t original[2048]; memcpy(original,backup,sizeof original);
        Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); CHECK(vdc);
        theron_v1_vdc_device_init(vdc);
        TheronV1VdcDisplayClock video={0};
        TheronV1HostLineClock line={0};
        TheronV1AdpcmSchedule audio={0};
        TheronV1HostAudioClockBridge bridge={0};
        uint8_t control=0;
        CHECK(theron_v1_vdc_display_frame_begin(&video,vdc));
        CHECK(theron_v1_host_line_clock_bind(&line,&video,&control,0,0,scan,NULL));
        CHECK(theron_v1_adpcm_schedule_init(&audio,44100));
        CHECK(theron_v1_host_audio_clock_bind(&bridge,&line,&audio));
        TheronV1SceneColdHost host={.bus=bus,.cpu=cpu,.bound=true};
        TheronV1ColdStage2Timed stage={.host=&host,.audio=&bridge,
                                      .bound=true,.service_wait=true};
        uint8_t dest_lo,dest_hi;
        CHECK(theron_v1_scene_cold_bus_read(&host.bus,0x20fa,&dest_lo) &&
              theron_v1_scene_cold_bus_read(&host.bus,0x20fb,&dest_hi));
        TheronV1NativeBmCoordinator coord={0};
        CHECK(theron_v1_native_bm_begin(&coord,&stage,false,THERON_CPU_CLOCK_HIGH));
        TheronV1CpuIrqSample idle={0};
        TheronV1NativeBmResult result=THERON_NATIVE_BM_STEP;
        unsigned steps=0;
        while ((result==THERON_NATIVE_BM_STEP || result==THERON_NATIVE_BM_FRAME) && steps++<200000) {
            if (result==THERON_NATIVE_BM_FRAME) CHECK(theron_v1_host_audio_clock_next_frame(&bridge));
            result=theron_v1_native_bm_step(&coord,idle,speed,&q,20);
        }
        if (result!=THERON_NATIVE_BM_WAIT)
            fprintf(stderr,"restart result=%d pc=%04x steps=%u\n",result,host.cpu.pc,steps);
        CHECK(result==THERON_NATIVE_BM_WAIT && !stage.bm_read.signature_unwind);
        CHECK(!memcmp(backup,original,sizeof backup));
        cpu=host.cpu; service=stage.bm_read;
        CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_HIGH);
        CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_LOW);
        CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_LOW);
        CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_RETURNED);
        CHECK(cpu.a==0 && cpu.pc==0x4166 && !memcmp(host.bus.mpr,mpr,8));
        CHECK(original[16]==0xa9 && original[17]==0x01);
        unsigned dest=(unsigned)dest_lo|((unsigned)dest_hi<<8);
        for (unsigned i=0;i<0x199u;i++) {
            uint8_t value;
            CHECK(theron_v1_scene_cold_bus_read(&host.bus,(uint16_t)(dest+i),&value));
            CHECK(value==original[32u+i]);
        }
        /* Resume the actual stage-two caller after a successful BM_READ.
         * The saved outer JSR frame must survive the service and be consumed
         * only by the caller's RTS. */
        CHECK(theron_v1_cold_stage2_entry_resume(&host.bus,&entry,&cpu));
        CHECK(entry.pc==0x4166 && entry.a==0 && entry.sp==(uint8_t)(cpu.sp));
        unsigned caller_cycles;
        CHECK(theron_v1_cold_stage2_entry_step(&host.bus,&entry,&caller_cycles)==THERON_STAGE2_ENTRY_STEP);
        CHECK(entry.pc==0x4168 && (entry.p&3u)==3u && caller_cycles==2);
        CHECK(theron_v1_cold_stage2_entry_step(&host.bus,&entry,&caller_cycles)==THERON_STAGE2_ENTRY_STEP);
        CHECK(entry.pc==0x4177 && caller_cycles==4);
        CHECK(theron_v1_cold_stage2_entry_step(&host.bus,&entry,&caller_cycles)==THERON_STAGE2_ENTRY_STEP);
        CHECK(entry.pc==0x4178 && !(entry.p&1u) && caller_cycles==2);
        CHECK(theron_v1_cold_stage2_entry_step(&host.bus,&entry,&caller_cycles)==THERON_STAGE2_ENTRY_STEP);
        CHECK(entry.pc==0x40e6 && entry.sp==(uint8_t)(cpu.sp+2u) &&
              !(entry.p&1u) && caller_cycles==7 && !memcmp(host.bus.mpr,mpr,8));
        /* Exercise the timed panel write with bytes from the original
         * record, then restore its last byte. The reference file is read
         * only and the modified backup exists only on this test bus. */
        CHECK(theron_v1_scene_cold_bus_set_mpr(&host.bus,3,0x81));
        CHECK(theron_v1_scene_cold_bus_set_mpr(&host.bus,4,0x69));
        CHECK(theron_v1_scene_cold_bus_set_mpr(&host.bus,5,0x6a));
        CHECK(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6b));
        unsigned name=jp ? 0x7c74u : 0x7c72u;
        unsigned data=jp ? 0x7e4bu : 0x7e49u;
        for (unsigned i=0;i<12u;i++)
            CHECK(theron_v1_scene_cold_bus_write(&host.bus,(uint16_t)(name+i),original[20u+i]));
        uint8_t last=original[32u+0x198u], other=last;
        for (unsigned i=0;i<sizeof original && other==last;i++) other=original[i];
        CHECK(other!=last);
        for (unsigned pass=0;pass<4u;pass++) {
            bool startup=pass>=2u;
            uint8_t value=(pass&1u) ? last : other;
            CHECK(theron_v1_scene_cold_bus_write(&host.bus,(uint16_t)data,value));
            const uint8_t zp[]={jp ? 0x74 : 0x72,0x7c,
                jp ? 0x4b : 0x49,0x7e,1,0,0x98,1};
            memcpy(main+0xf8,zp,sizeof zp);
            host.cpu=(TheronV1ColdCpu){0xe051,1,0,0,0,0xf3};
            const uint16_t frames[]={jp ? 0x7e0d : 0x7e0b,0x432a,0x856d,
                                     0x42bc,0x429c,0x4d60};
            for (unsigned i=0;i<sizeof frames/sizeof frames[0];i++) {
                main[0x100u|(uint8_t)(host.cpu.sp+1u+2u*i)]=(uint8_t)frames[i];
                main[0x100u|(uint8_t)(host.cpu.sp+2u+2u*i)]=(uint8_t)(frames[i]>>8);
            }
            stage.bm_read=(TheronV1BmReadEmpty){0};
            stage.bm_active=false; stage.service_wait=true;
            coord=(TheronV1NativeBmCoordinator){0}; q=(Probe){0};
            if (startup) {
                host.waiting=true; host.external_target=0xe051;
                host.external_resume=jp ? 0x7e0e : 0x7e0c;
                host.external_sp=(uint8_t)(host.cpu.sp+2u);
                stage.startup_call_active=true;
                CHECK(theron_v1_native_startup_bm_begin(&coord,&stage,THERON_CPU_CLOCK_HIGH));
            } else CHECK(theron_v1_native_bm_begin(&coord,&stage,false,THERON_CPU_CLOCK_HIGH));
            result=THERON_NATIVE_BM_STEP; steps=0;
            while ((result==THERON_NATIVE_BM_STEP || result==THERON_NATIVE_BM_FRAME) && steps++<200000) {
                if (result==THERON_NATIVE_BM_FRAME)
                    CHECK(theron_v1_host_audio_clock_next_frame(&bridge));
                result=theron_v1_native_bm_step(&coord,idle,speed,&q,20);
                /* Consume elapsed audio as the frontend does between frames. */
                int16_t mix[THERON_V1_ADPCM_MIX_MAX*2u]={0};
                while (audio.pending) CHECK(theron_v1_adpcm_schedule_mix(&audio,mix,
                    THERON_V1_ADPCM_MIX_MAX)>0);
            }
            CHECK(result==THERON_NATIVE_BM_WAIT);
            if (startup) {
                CHECK(stage.startup_service_active && !stage.startup_service.bm_signature_unwind);
                TheronV1ColdStage2TimedResult wait=THERON_STAGE2_TIMED_STEP;
                uint8_t previous=0;
                while ((wait==THERON_STAGE2_TIMED_STEP || wait==THERON_STAGE2_TIMED_FRAME) && steps++<200000) {
                    if (wait==THERON_STAGE2_TIMED_FRAME)
                        CHECK(theron_v1_host_audio_clock_next_frame(&bridge));
                    wait=theron_v1_cold_stage2_timed_startup_wait_step(&stage,
                        THERON_CPU_CLOCK_HIGH,20,&previous);
                }
                CHECK(wait==THERON_STAGE2_TIMED_READY && !host.waiting &&
                    !stage.startup_service_active && !stage.service_wait);
            } else {
                CHECK(!stage.bm_read.signature_unwind);
                CHECK(theron_v1_syscard_bm_read_empty_poll(&stage.bm_read,&host.cpu)==THERON_BM_READ_HIGH);
                CHECK(theron_v1_syscard_bm_read_empty_poll(&stage.bm_read,&host.cpu)==THERON_BM_READ_LOW);
                CHECK(theron_v1_syscard_bm_read_empty_poll(&stage.bm_read,&host.cpu)==THERON_BM_READ_LOW);
                CHECK(theron_v1_syscard_bm_read_empty_poll(&stage.bm_read,&host.cpu)==THERON_BM_READ_RETURNED);
            }
            CHECK(host.cpu.a==0 && host.cpu.pc==(jp ? 0x7e0eu : 0x7e0cu));
            CHECK(backup[32u+0x198u]==value);
            for (unsigned i=0;i<sizeof backup;i++)
                if (i!=18u && i!=19u && i!=32u+0x198u) CHECK(backup[i]==original[i]);
        }
        CHECK(!memcmp(backup,original,sizeof backup));
        printf("PASS: timed native BM_READ original %s %s\n",
            jp ? "JP" : "US", md5);
        free(vdc); ok=true; goto done;
    }
    if (timed==3) {
        /* Source caller $42E0 JSR $E057, with a blank physical backup. */
        memset(backup,0,sizeof backup);
        Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
        CHECK(vdc);
        theron_v1_vdc_device_init(vdc);
        TheronV1VdcDisplayClock video={0};
        TheronV1HostLineClock line={0};
        TheronV1AdpcmSchedule audio={0};
        TheronV1HostAudioClockBridge bridge={0};
        uint8_t control=0;
        CHECK(theron_v1_vdc_display_frame_begin(&video,vdc));
        CHECK(theron_v1_host_line_clock_bind(&line,&video,&control,0,0,scan,NULL));
        CHECK(theron_v1_adpcm_schedule_init(&audio,44100));
        CHECK(theron_v1_host_audio_clock_bind(&bridge,&line,&audio));
        cpu.pc=0xe057;
        main[0x100u|(uint8_t)(cpu.sp+1u)]=0xe2;
        main[0x100u|(uint8_t)(cpu.sp+2u)]=0x42;
        TheronV1SceneColdHost host={.bus=bus,.cpu=cpu,.bound=true,.waiting=true,
            .external_target=0xe057,.external_resume=0x42e3,.external_sp=(uint8_t)(cpu.sp+2u)};
        TheronV1ColdStage2Timed stage={.host=&host,.audio=&bridge,
            .bound=true,.service_wait=true,.startup_call_active=true};
        TheronV1NativeBmCoordinator coord={0};
        CHECK(theron_v1_native_startup_bm_begin(&coord,&stage,THERON_CPU_CLOCK_HIGH));
        TheronV1NativeBmResult result=THERON_NATIVE_BM_STEP;
        TheronV1CpuIrqSample idle={0};
        unsigned steps=0;
        while (result==THERON_NATIVE_BM_STEP && steps++<200)
            result=theron_v1_native_bm_step(&coord,idle,speed,&q,20);
        CHECK(result==THERON_NATIVE_BM_WAIT && stage.startup_service.bm_signature_unwind);
        TheronV1ColdStage2TimedResult wait=THERON_STAGE2_TIMED_STEP;
        uint8_t previous=0;
        while (wait==THERON_STAGE2_TIMED_STEP && steps++<1000)
            wait=theron_v1_cold_stage2_timed_startup_wait_step(&stage,
                THERON_CPU_CLOCK_HIGH,20,&previous);
        CHECK(wait==THERON_STAGE2_TIMED_READY && !host.waiting &&
            host.cpu.pc==0x42e3 && host.cpu.a==0xff && !(host.cpu.p&4) &&
            host.cpu.sp==(uint8_t)(cpu.sp+2u) && !memcmp(host.bus.mpr,mpr,8));
        for (unsigned i=0;i<sizeof backup;i++) CHECK(!backup[i]);
        free(vdc); ok=true; goto done;
    }
    if (timed==2) {
        memset(backup,0,sizeof backup);
        Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
        CHECK(vdc);
        theron_v1_vdc_device_init(vdc);
        TheronV1VdcDisplayClock video={0};
        TheronV1HostLineClock line={0};
        TheronV1AdpcmSchedule audio={0};
        TheronV1HostAudioClockBridge bridge={0};
        uint8_t control=0;
        CHECK(theron_v1_vdc_display_frame_begin(&video,vdc));
        CHECK(theron_v1_host_line_clock_bind(&line,&video,&control,0,0,scan,NULL));
        CHECK(theron_v1_adpcm_schedule_init(&audio,44100));
        CHECK(theron_v1_host_audio_clock_bind(&bridge,&line,&audio));
        TheronV1SceneColdHost host={.bus=bus,.cpu=cpu,.bound=true};
        TheronV1ColdStage2Timed stage={.host=&host,.audio=&bridge,
                                      .bound=true,.service_wait=true};
        TheronV1NativeBmCoordinator coord={0};
        CHECK(theron_v1_native_bm_begin(&coord,&stage,false,THERON_CPU_CLOCK_HIGH));
        TheronV1NativeBmResult result=THERON_NATIVE_BM_STEP;
        TheronV1CpuIrqSample idle={0};
        unsigned steps=0;
        while (result==THERON_NATIVE_BM_STEP && steps++<200)
            result=theron_v1_native_bm_step(&coord,idle,speed,&q,20);
        CHECK(result==THERON_NATIVE_BM_WAIT && stage.bm_read.signature_unwind);
        CHECK(host.cpu.pc==0xfcb8 && !host.bus.backup_enabled &&
            !memcmp(host.bus.mpr,mpr,8));
        cpu=host.cpu; service=stage.bm_read; bus=host.bus;
        free(vdc);
        CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_HIGH);
        CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_LOW);
        CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_LOW);
        CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_RETURNED);
        CHECK(cpu.pc==0x4166 && cpu.sp==(uint8_t)(entry.sp+2) &&
            cpu.a==0xff && (cpu.p&0x80) && !(cpu.p&4));
        for (unsigned i=0;i<sizeof backup;i++) CHECK(!backup[i]);
        CHECK(theron_v1_cold_stage2_entry_resume(&bus,&entry,&cpu));
        ok=true; goto done;
    }
    if (bram) {
        f=fopen(bram,"rb"); CHECK(f);
        uint8_t saved[2048]; CHECK(fread(saved,1,sizeof saved,f)==sizeof saved && fgetc(f)==EOF);
        fclose(f); f=NULL;
        uint8_t empty[2048]; memcpy(empty,backup,sizeof empty); memcpy(backup,saved,sizeof saved);
        CHECK(theron_v1_syscard_bm_read_empty_begin(&service,&bus,&cpu,speed,&q)==THERON_BM_READ_UNSUPPORTED);
        CHECK(cpu.pc==entry.pc && !q.speeds && !q.writes && !memcmp(backup,saved,sizeof saved));
        memcpy(backup,empty,sizeof empty);
    }
    backup[16]=1;
    CHECK(theron_v1_syscard_bm_read_empty_begin(&service,&bus,&cpu,speed,&q)==THERON_BM_READ_UNSUPPORTED);
    CHECK(cpu.pc==entry.pc && !q.speeds && !q.writes);
    backup[16]=0;
    if (timed) {
        Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
        CHECK(vdc);
        theron_v1_vdc_device_init(vdc);
        TheronV1VdcDisplayClock video={0};
        TheronV1HostLineClock line={0};
        TheronV1AdpcmSchedule audio={0};
        TheronV1HostAudioClockBridge bridge={0};
        uint8_t control=0;
        CHECK(theron_v1_vdc_display_frame_begin(&video,vdc));
        CHECK(theron_v1_host_line_clock_bind(&line,&video,&control,0,0,scan,NULL));
        CHECK(theron_v1_adpcm_schedule_init(&audio,44100));
        CHECK(theron_v1_host_audio_clock_bind(&bridge,&line,&audio));
        TheronV1SceneColdHost host={.bus=bus,.cpu=cpu,.bound=true};
        TheronV1ColdStage2Timed stage={.host=&host,.audio=&bridge,
                                      .bound=true,.service_wait=true};
        TheronV1NativeBmCoordinator coord={0};
        CHECK(theron_v1_native_bm_begin(&coord,&stage,false,THERON_CPU_CLOCK_HIGH));
        TheronV1CpuIrqSample idle={0};
        unsigned steps=0;
        while (host.cpu.pc!=0xfc77 && steps++<40)
            CHECK(theron_v1_native_bm_step(&coord,idle,speed,&q,20)==THERON_NATIVE_BM_STEP);
        CHECK(host.cpu.pc==0xfc77 && q.speeds==1);
        /* Exercise the live System Card IRQ1 path before SEI. */
        host.bus.storage.main_ram[0xf5]=0x20;
        video.status=0x20; video.irq_asserted=true;
        q.irq_io=true; q.video=&video;
        TheronV1ColdCpu interrupted=host.cpu;
        TheronV1CpuIrqSample irq={.previous_p=0,.mask_delay=2,.pending=2};
        CHECK(theron_v1_native_bm_step(&coord,irq,speed,&q,20)==THERON_NATIVE_BM_STEP);
        CHECK(coord.irq_active && host.cpu.pc==0xe870);
        steps=0;
        while (coord.irq_active && steps++<100)
            CHECK(theron_v1_native_bm_step(&coord,idle,speed,&q,20)==THERON_NATIVE_BM_STEP);
        CHECK(!coord.irq_active && !video.irq_asserted &&
            host.cpu.pc==interrupted.pc && host.cpu.sp==interrupted.sp &&
            host.cpu.p==interrupted.p);
        q.irq_io=false;
        CHECK(theron_v1_native_bm_step(&coord,idle,speed,&q,20)==THERON_NATIVE_BM_STEP);
        CHECK(host.cpu.pc==0xfc78 && (host.cpu.p&4));
        /* The delayed SEI sample can still select a higher-priority source.
         * This test checks the external handoff and restoration guard. */
        TheronV1CpuIrqSample timer={.previous_p=0,.mask_delay=4,.pending=4};
        CHECK(theron_v1_native_bm_step(&coord,timer,speed,&q,20)==THERON_NATIVE_BM_IRQ_EXTERNAL);
        host.cpu.pc++;
        CHECK(!theron_v1_native_bm_irq_resume(&coord,THERON_CPU_CLOCK_LOW));
        host.cpu.pc--;
        CHECK(theron_v1_native_bm_irq_resume(&coord,THERON_CPU_CLOCK_LOW));
        idle.previous_p=4;
        CHECK(theron_v1_native_bm_step(&coord,idle,speed,&q,20)==THERON_NATIVE_BM_WAIT);
        CHECK(stage.bm_active && !coord.active);
        bus=host.bus; cpu=host.cpu; service=stage.bm_read;
        free(vdc);
    } else {
        CHECK(theron_v1_syscard_bm_read_empty_begin(&service,&bus,&cpu,speed,&q)==THERON_BM_READ_HIGH);
    }

    CHECK(cpu.pc==0xfcb8 && cpu.sp==(uint8_t)(entry.sp-1) && !bus.backup_enabled);
    CHECK(!memcmp(bus.mpr,mpr,8) && !memcmp(main+0x2b5,mpr,8));
    CHECK(main[0xee]==0xac && main[0xef]==0xa1 && main[0xf0]==0x10 && main[0xf1]==0x80);
    CHECK(q.speeds==2 && !q.high[0] && q.high[1]);
    CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_HIGH);
    CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_LOW);
    CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_LOW);
    CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_RETURNED);
    CHECK(cpu.pc==0x4166 && cpu.sp==(uint8_t)(entry.sp+2) && cpu.a==1 &&
        cpu.x==2 && cpu.y==1 && (cpu.p&1) && !(cpu.p&4) && q.writes==5);
    CHECK(theron_v1_cold_stage2_entry_resume(&bus,&entry,&cpu));
    for (unsigned i=0;i<8 && entry.pc!=0x4172;i++)
        CHECK(theron_v1_cold_stage2_entry_step(&bus,&entry,&cycles)==THERON_STAGE2_ENTRY_STEP);
    CHECK(entry.pc==0x4172); /* Missing record leads to the game's delete/create path. */
    CHECK(theron_v1_syscard_bm_read_empty_poll(&service,&cpu)==THERON_BM_READ_ERROR);
    ok=true;
done:
    if (f) fclose(f);
    free(track); free(main); free(cd); return ok;
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),
        getenv("FIRESTAFF_THERON_TRACK02_RAW"),getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned n=0;
    for (unsigned i=0;i<4;i++) if (paths[i]) {
        for (unsigned mode=0;mode<9;mode++)
            if (!run(paths[i],ids[i],getenv(i<2 ? "FIRESTAFF_THERON_BRAM_JP" : "FIRESTAFF_THERON_BRAM_US"),mode)) return 1;
        ++n;
    }
    if (!n) return 77;
    puts("PASS: cold empty BM_READ and source caller continuation"); return 0;
}

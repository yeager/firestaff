#include "theron_v1_native_reset_timed.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

static bool read_io(void *p,uint32_t a,uint8_t *v)
{
    if (a<0x1fe000 || a>0x1fffff) return false;
    *v=((uint8_t *)p)[a-0x1fe000]; return true;
}
static bool write_io(void *p,uint32_t a,uint8_t v)
{
    if (a<0x1fe000 || a>0x1fffff) return false;
    ((uint8_t *)p)[a-0x1fe000]=v; return true;
}
static bool scan(void *p,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)p; (void)event; (void)line; (void)flags; return true; }
int main(void)
{
    uint8_t main_ram[8192]={0},backup[2048]={0},io[8192]={0},mpr[8]={0};
    uint8_t *cd=calloc(1,262144); assert(cd);
    io[0x1803]=0x10; io[0x1807]=0x5a;
    TheronV1SceneColdBusStorage storage={main_ram,sizeof main_ram,cd,262144,
        backup,sizeof backup,NULL,0,read_io,write_io,io};
    TheronV1SceneColdMappedBus bus={0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
    theron_v1_vdc_device_init(vdc);
    TheronV1VdcDisplayClock display={0};
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    uint8_t control=0;
    for (unsigned i=0;i<230;i++)
        assert(theron_v1_host_scan_line(&display,&control,scan,NULL)==THERON_HOST_SCAN_STEP_MORE);
    TheronV1HostLineClock line={0};
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,1360,230,scan,NULL));
    TheronV1AdpcmSchedule audio={0};
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    TheronV1HostAudioClockBridge clock={0};
    assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
    TheronV1ColdCpu cpu={0};
    TheronV1NativeResetTimed timed={0};
    assert(theron_v1_native_reset_timed_bind(&timed,&bus,&cpu,&clock,THERON_CPU_CLOCK_LOW));
    unsigned frames=0,irq=0;
    for (unsigned i=0;i<60000;i++) {
        if (cpu.pc==0xe3c1) main_ram[0x241]++;
        TheronV1NativeResetTimedResult r=theron_v1_native_reset_timed_step(&timed,200);
        if (r==THERON_RESET_TIMED_FRAME) {
            frames++;
            assert(theron_v1_native_reset_timed_next_frame(&timed));
            r=theron_v1_native_reset_timed_drain(&timed,200);
            if (r==THERON_RESET_TIMED_STEP) continue;
        }
        if (r==THERON_RESET_TIMED_IRQ) {
            TheronV1CpuIrqSample sample={.previous_p=cpu.p,.mask_delay=7};
            assert(theron_v1_native_reset_irq_resume(&timed.reset,sample));
            irq++; continue;
        }
        if (r==THERON_RESET_TIMED_BOUNDARY) {
            assert(cpu.pc==0xccbd && timed.speed==THERON_CPU_CLOCK_HIGH);
            assert(frames && irq==2 && line.master.elapsed_master>100000);
            free(vdc); free(cd); return 0;
        }
        assert(r==THERON_RESET_TIMED_STEP);
    }
    assert(0);
}

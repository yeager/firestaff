/* Exercise the actual bridge transition after a completed far wrapper.
 * The far owner is stubbed here so this routing test needs no media. */
#define theron_v1_startup_far_entry_step test_far_entry_step
#include "../src/theron/theron_v1_native_boot_bridge.c"
#undef theron_v1_startup_far_entry_step
#include <assert.h>

static uint16_t selected_target;
TheronV1StartupFarResult test_far_entry_step(
    const TheronV1StartupFarSource *s, TheronV1StartupFarEntry *state,
    TheronV1SystemIrq1Cpu *cpu, uint8_t mpr[8], const TheronV1HostCpuIrqBus *bus)
{
    (void)s; (void)state; (void)mpr; (void)bus;
    cpu->core.pc=selected_target;
    return THERON_START_FAR_CALLEE;
}

int main(void)
{
    const uint16_t targets[]={0xd3d7,0xd4e4};
    for (unsigned region=0;region<2;region++)
        for (unsigned target=0;target<2;target++) {
            TheronV1NativeBootBridge b={0};
            TheronV1SceneColdHost host={0};
            b.stage.stage2.host=&host;
            b.startup_ready=true;
            b.startup_phase=START_FAR;
            b.startup_nested_far=true;
            b.startup_far_source.jp=region==0;
            b.speed=THERON_CPU_CLOCK_HIGH;
            host.cpu.pc=region==0?0xcbb5:0xcbc8;
            selected_target=targets[target];
            TheronV1BootBridgeResult result=THERON_BOOT_BRIDGE_ERROR;
            assert(step_startup_scene(&b,&result));
            assert(result==THERON_BOOT_BRIDGE_STEP);
            assert(b.startup_phase==START_IDLE);
            assert(host.cpu.pc==selected_target && b.remaining==21);
        }
    return 0;
}

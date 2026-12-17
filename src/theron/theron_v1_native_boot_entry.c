#include "theron_v1_native_boot_entry.h"
#include "theron_v1_syscard_cd_exec.h"

/* System Card 3 bytes at $EC02 are 6C 82 22 (JMP ($2282)).
 * The authenticated Track 02 bootstrap begins 64 00 (STZ $00).
 * The JP cold trace target_follow rows at $4000/$4002 record
 * A=00 X=FF Y=FF SP=FF and MPR=FF F8 80 81 82 83 84 00.
 * Status is preserved from the live CPU through JMP and STZ. */
static bool loaded(const TheronV1NativeBootTransport *t)
{
    return t && t->drive && t->bus && t->receipt && t->receipt->ready &&
        !t->active && !t->failed && t->written==sizeof t->receipt->bytes &&
        t->drive->bound && !t->drive->unsupported && t->drive->phase==THERON_CD_BUS_FREE;
}
static bool entry_mapping(const TheronV1SceneColdMappedBus *b)
{
    return b && b->bound && b->mpr[0]==0xff && b->mpr[1]==0xf8 &&
        b->mpr[2]==0x80 && b->mpr[3]==0x81 && b->mpr[4]==0x82 &&
        b->mpr[5]==0x83 && b->mpr[6]==0x84 && b->mpr[7]==0;
}
TheronV1NativeBootEntryResult theron_v1_native_boot_entry_step(
    const TheronV1NativeBootTransport *t,TheronV1ColdCpu *cpu,unsigned *cycles)
{
    if (!loaded(t) || !entry_mapping(t->bus) || !cpu || !cycles ||
        (cpu->p&0x28u)) return THERON_BOOT_ENTRY_INVALID;
    if (cpu->pc==0xec02) {
        TheronV1CdExecResult r=theron_v1_syscard_cd_exec_step(t->bus,cpu,cycles);
        return r==THERON_CD_EXEC_JUMP ? THERON_BOOT_ENTRY_JUMP : THERON_BOOT_ENTRY_INVALID;
    }
    if (cpu->pc==0x4000) {
        uint8_t op,zp;
        if (!theron_v1_scene_cold_bus_read(t->bus,0x4000,&op) ||
            !theron_v1_scene_cold_bus_read(t->bus,0x4001,&zp) ||
            op!=0x64 || zp!=0 || t->receipt->bytes[0]!=op ||
            t->receipt->bytes[1]!=zp ||
            !theron_v1_scene_cold_bus_write(t->bus,(uint16_t)(0x2000u|zp),0))
            return THERON_BOOT_ENTRY_INVALID;
        cpu->pc=0x4002; *cycles=4; return THERON_BOOT_ENTRY_STEP;
    }
    if (cpu->pc==0x4002) {
        *cycles=0; return THERON_BOOT_ENTRY_READY;
    }
    return THERON_BOOT_ENTRY_INVALID;
}
bool theron_v1_native_boot_stage2_handoff(TheronV1NativeColdStage2 *out,
    const Theron_V1_BootProfile *profile,const TheronV1NativeBootTransport *t,
    const TheronV1ColdCpu *cpu,const TheronV1SceneColdBusStorage *raw,
    const TheronV1ScenePhysicalPad *pad,TheronV1HostAudioClockBridge *clock,
    TheronV1VcePalettePorts *vce,uint8_t *control,TheronColdServiceSpeed changed,
    void *context,TheronV1CpuClockSpeed speed)
{
    if (!loaded(t) || !entry_mapping(t->bus) || !cpu || cpu->pc!=0x4002 ||
        !clock || !clock->line || clock->line->cd!=t->drive ||
        !profile || t->receipt!=theron_v1_boot_cold_bootstrap(profile)) return false;
    return theron_v1_native_stage2_handoff(out,profile,t->bus,cpu,raw,pad,clock,
        vce,control,changed,context,speed);
}

bool theron_v1_native_boot_power_handoff(TheronV1NativeColdStage2 *out,
    const Theron_V1_BootProfile *profile,const TheronV1NativeBootTransport *t,
    TheronV1NativePowerOn *power,TheronColdServiceSpeed changed,void *context,
    TheronV1CpuClockSpeed speed)
{
    if (!loaded(t) || !power || t->bus!=&power->bus ||
        t->drive!=power->line.cd || !entry_mapping(t->bus) ||
        !profile || t->receipt!=theron_v1_boot_cold_bootstrap(profile))
        return false;
    return theron_v1_native_power_on_stage2_handoff(power,out,profile,
        changed,context,speed);
}
